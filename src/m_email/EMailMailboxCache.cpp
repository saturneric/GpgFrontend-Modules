/**
 * Copyright (C) 2021-2024 Saturneric <eric@bktus.com>
 *
 * This file is part of GpgFrontend.
 *
 * GpgFrontend is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * GpgFrontend is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with GpgFrontend. If not, see <https://www.gnu.org/licenses/>.
 *
 * The initial version of the source code is inherited from
 * the gpg4usb project, which is under GPL-3.0-or-later.
 *
 * All the source code of GpgFrontend was modified and released by
 * Saturneric <eric@bktus.com> starting on May 12, 2021.
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 */

#include "EMailMailboxCache.h"

#include <QCryptographicHash>
#include <QDateTime>
#include <QJsonArray>
#include <QJsonDocument>
#include <QSet>
#include <QUuid>
#include <algorithm>
#include <memory>

using namespace Qt::StringLiterals;

namespace {

/// What every value on disk carries. Another one, older or newer, is read as
/// nothing: a cache is rebuilt, never migrated.
constexpr int kFormat = 1;

/// A verdict found again is marked used at most once a day, so reading the
/// cache does not rewrite it.
constexpr qint64 kTouchSeconds = 24LL * 3600;

/// Where the mark of the keyring the verdicts were found with is kept. One
/// for every account: a keyring change is about all of them.
constexpr auto kKeyringKey = "mailbox/keyring";

struct Registry {
  QHash<QString, std::shared_ptr<EMailMailboxCache>> caches;
  EMailMailboxCacheStore store;
  EMailMailboxCache::Limits limits;
  /// The keyring mark; empty until first asked for.
  QString keyring;
};

auto TheRegistry() -> Registry& {
  static Registry registry;
  return registry;
}

auto Now() -> qint64 { return QDateTime::currentSecsSinceEpoch(); }

auto Sha256(const QString& text) -> QByteArray {
  return QCryptographicHash::hash(text.toUtf8(), QCryptographicHash::Sha256);
}

/// What an answer is kept under: a digest of its place, so no folder path
/// is written out with it.
auto PlaceId(const QString& place) -> QString {
  if (place.isEmpty()) return {};
  return QString::fromLatin1(Sha256(place).toHex().left(32));
}

auto BucketOf(const QString& id) -> int {
  return static_cast<int>(static_cast<quint8>(Sha256(id).at(0)) %
                          EMailMailboxCache::kVerdictBuckets);
}

auto Load(const QString& key) -> QJsonObject {
  const auto& store = TheRegistry().store;
  if (!store.IsSet()) return {};
  const auto text = store.load(key);
  if (text.isEmpty()) return {};
  const auto document = QJsonDocument::fromJson(text.toUtf8());
  if (!document.isObject()) return {};
  auto object = document.object();
  if (object.value(u"v"_s).toInt() != kFormat) return {};
  return object;
}

/// Writes @p object under @p key, or removes the key when @p object is
/// empty.
void Store(const QString& key, QJsonObject object) {
  const auto& store = TheRegistry().store;
  if (!store.IsSet()) return;
  if (object.isEmpty()) {
    store.remove(key);
    return;
  }
  object.insert(u"v"_s, kFormat);
  store.save(key, QString::fromUtf8(
                      QJsonDocument(object).toJson(QJsonDocument::Compact)));
}

/// A new keyring mark, kept from now on: every verdict on disk was found with
/// another one.
void NewKeyringMark() {
  auto& registry = TheRegistry();
  registry.keyring = QUuid::createUuid().toString(QUuid::WithoutBraces);
  Store(QString::fromLatin1(kKeyringKey), {{u"t"_s, registry.keyring}});
}

/// The mark of the keyring the verdicts on disk were found with.
auto KeyringMark() -> QString {
  auto& registry = TheRegistry();
  if (registry.keyring.isEmpty()) {
    registry.keyring =
        Load(QString::fromLatin1(kKeyringKey)).value(u"t"_s).toString();
  }
  if (registry.keyring.isEmpty()) NewKeyringMark();
  return registry.keyring;
}

auto Text(const QString& text) -> QString {
  return QString::fromUtf8(QJsonDocument(QJsonObject{{u"t"_s, text}})
                               .toJson(QJsonDocument::Compact));
}

auto ToStrings(const QJsonValue& value) -> QStringList {
  QStringList out;
  for (const auto item : value.toArray()) out.append(item.toString());
  return out;
}

auto FromStrings(const QStringList& list) -> QJsonArray {
  return QJsonArray::fromStringList(list);
}

/// 64-bit numbers as text: JSON numbers are doubles, exact only to 2^53.
auto Big(quint64 value) -> QJsonValue { return QString::number(value); }
auto Big(const QJsonValue& value) -> quint64 {
  return value.toString().toULongLong();
}

auto PartToJson(const EMailPartInfo& part) -> QJsonArray {
  return {part.section, part.mime_type,
          part.name,    static_cast<double>(part.size),
          part.depth,   part.attachment};
}

auto PartFromJson(const QJsonValue& value) -> EMailPartInfo {
  const auto array = value.toArray();
  EMailPartInfo part;
  part.section = array.at(0).toString();
  part.mime_type = array.at(1).toString();
  part.name = array.at(2).toString();
  part.size = static_cast<qint64>(array.at(3).toDouble());
  part.depth = array.at(4).toInt();
  part.attachment = array.at(5).toBool();
  return part;
}

auto PartsToJson(const QList<EMailPartInfo>& parts) -> QJsonArray {
  QJsonArray array;
  for (const auto& part : parts) array.append(PartToJson(part));
  return array;
}

auto PartsFromJson(const QJsonValue& value) -> QList<EMailPartInfo> {
  QList<EMailPartInfo> parts;
  for (const auto item : value.toArray()) parts.append(PartFromJson(item));
  return parts;
}

auto Protection(int value) -> EMailListedProtection {
  if (value < 0 || value > static_cast<int>(EMailListedProtection::kINLINE)) {
    return EMailListedProtection::kNONE;
  }
  return static_cast<EMailListedProtection>(value);
}

auto RowToJson(const EMailMessageSummary& row) -> QJsonObject {
  const auto& s = row.structure;
  QJsonObject structure{
      {u"pr"_s, static_cast<int>(s.protection)},
      {u"ss"_s, s.signature_section},
      {u"sz"_s, static_cast<double>(s.signature_size)},
      {u"es"_s, s.encrypted_section},
      {u"ez"_s, static_cast<double>(s.encrypted_size)},
      {u"a"_s, PartsToJson(s.attachments)},
      {u"k"_s, s.offers_key},
  };
  return {
      {u"u"_s, Big(row.uid)},
      {u"q"_s, Big(row.seq)},
      {u"m"_s, row.message_id},
      {u"s"_s, row.subject},
      {u"f"_s, row.from},
      {u"t"_s, FromStrings(row.to)},
      {u"c"_s, FromStrings(row.cc)},
      {u"d"_s,
       row.date.isValid() ? row.date.toString(Qt::ISODateWithMs) : QString()},
      {u"z"_s, static_cast<double>(row.size)},
      {u"i"_s, row.in_reply_to},
      {u"r"_s, FromStrings(row.references)},
      {u"p"_s, PartsToJson(row.parts)},
      {u"st"_s, structure},
      {u"fl"_s,
       (row.seen ? 1 : 0) | (row.flagged ? 2 : 0) | (row.answered ? 4 : 0)},
      {u"pr"_s, static_cast<int>(row.protection)},
  };
}

auto RowFromJson(const QJsonObject& json) -> EMailMessageSummary {
  EMailMessageSummary row;
  row.uid = Big(json.value(u"u"_s));
  row.seq = Big(json.value(u"q"_s));
  row.message_id = json.value(u"m"_s).toString();
  row.subject = json.value(u"s"_s).toString();
  row.from = json.value(u"f"_s).toString();
  row.to = ToStrings(json.value(u"t"_s));
  row.cc = ToStrings(json.value(u"c"_s));
  const auto date = json.value(u"d"_s).toString();
  if (!date.isEmpty())
    row.date = QDateTime::fromString(date, Qt::ISODateWithMs);
  row.size = static_cast<qint64>(json.value(u"z"_s).toDouble());
  row.in_reply_to = json.value(u"i"_s).toString();
  row.references = ToStrings(json.value(u"r"_s));
  row.parts = PartsFromJson(json.value(u"p"_s));
  const auto s = json.value(u"st"_s).toObject();
  row.structure.protection = Protection(s.value(u"pr"_s).toInt());
  row.structure.signature_section = s.value(u"ss"_s).toString();
  row.structure.signature_size =
      static_cast<qint64>(s.value(u"sz"_s).toDouble());
  row.structure.encrypted_section = s.value(u"es"_s).toString();
  row.structure.encrypted_size =
      static_cast<qint64>(s.value(u"ez"_s).toDouble());
  row.structure.attachments = PartsFromJson(s.value(u"a"_s));
  row.structure.offers_key = s.value(u"k"_s).toBool();
  const auto flags = json.value(u"fl"_s).toInt();
  row.seen = (flags & 1) != 0;
  row.flagged = (flags & 2) != 0;
  row.answered = (flags & 4) != 0;
  row.protection = Protection(json.value(u"pr"_s).toInt());
  return row;
}

auto ValidatorsToJson(const EMailFolderValidators& v) -> QJsonObject {
  return {{u"k"_s, v.known},          {u"uv"_s, Big(v.uid_validity)},
          {u"un"_s, Big(v.uid_next)}, {u"mc"_s, Big(v.message_count)},
          {u"us"_s, Big(v.unseen)},   {u"hm"_s, Big(v.highest_mod_seq)}};
}

auto ValidatorsFromJson(const QJsonObject& json) -> EMailFolderValidators {
  EMailFolderValidators v;
  v.known = json.value(u"k"_s).toBool();
  v.uid_validity = static_cast<quint32>(Big(json.value(u"uv"_s)));
  v.uid_next = static_cast<quint32>(Big(json.value(u"un"_s)));
  v.message_count = Big(json.value(u"mc"_s));
  v.unseen = Big(json.value(u"us"_s));
  v.highest_mod_seq = Big(json.value(u"hm"_s));
  return v;
}

auto State(int value) -> std::optional<EMailRowCheck::State> {
  if (value < 0 || value > static_cast<int>(EMailRowCheck::State::kNO_SECRET)) {
    return std::nullopt;
  }
  return static_cast<EMailRowCheck::State>(value);
}

auto FolderToJson(const EMailFolderInfo& folder) -> QJsonArray {
  const int flags = (folder.selectable ? 1 : 0) | (folder.is_sent ? 2 : 0) |
                    (folder.is_inbox ? 4 : 0) | (folder.is_drafts ? 8 : 0) |
                    (folder.is_trash ? 16 : 0) | (folder.is_archive ? 32 : 0);
  return {folder.path, folder.display_name, flags};
}

auto FolderFromJson(const QJsonValue& value) -> EMailFolderInfo {
  const auto array = value.toArray();
  EMailFolderInfo folder;
  folder.path = array.at(0).toString();
  folder.display_name = array.at(1).toString();
  const auto flags = array.at(2).toInt();
  folder.selectable = (flags & 1) != 0;
  folder.is_sent = (flags & 2) != 0;
  folder.is_inbox = (flags & 4) != 0;
  folder.is_drafts = (flags & 8) != 0;
  folder.is_trash = (flags & 16) != 0;
  folder.is_archive = (flags & 32) != 0;
  return folder;
}

auto FoldersToJson(const QList<EMailFolderInfo>& folders) -> QJsonArray {
  QJsonArray array;
  for (const auto& folder : folders) array.append(FolderToJson(folder));
  return array;
}

}  // namespace

auto EMailCachedPageToJson(const EMailCachedPage& page) -> QJsonObject {
  QJsonArray rows;
  for (const auto& row : page.rows) rows.append(RowToJson(row));
  return {{u"rows"_s, rows},
          {u"rem"_s, page.remaining},
          {u"val"_s, ValidatorsToJson(page.validators)}};
}

auto EMailCachedPageFromJson(const QJsonObject& json)
    -> std::optional<EMailCachedPage> {
  if (!json.value(u"rows"_s).isArray()) return std::nullopt;
  EMailCachedPage page;
  for (const auto item : json.value(u"rows"_s).toArray()) {
    if (!item.isObject()) return std::nullopt;
    auto row = RowFromJson(item.toObject());
    if (row.uid == 0) return std::nullopt;
    page.rows.append(row);
  }
  page.remaining = std::max(0, json.value(u"rem"_s).toInt());
  page.validators = ValidatorsFromJson(json.value(u"val"_s).toObject());
  return page;
}

// ------------------------------------------------------------- the registry

auto EMailMailboxCache::Of(const QString& account_id) -> EMailMailboxCache& {
  auto& caches = TheRegistry().caches;
  auto it = caches.find(account_id);
  if (it == caches.end()) {
    it = caches.insert(account_id, std::shared_ptr<EMailMailboxCache>(
                                       new EMailMailboxCache(account_id)));
  }
  return **it;
}

void EMailMailboxCache::SetStore(EMailMailboxCacheStore store) {
  TheRegistry().store = std::move(store);
}

void EMailMailboxCache::SetLimits(Limits limits) {
  TheRegistry().limits = limits;
}

void EMailMailboxCache::ForgetAccount(const QString& account_id) {
  if (account_id.isEmpty()) return;
  Of(account_id).clear_all();
}

void EMailMailboxCache::KeyringChanged() {
  // The accounts not opened in this run as well: what they keep on disk was
  // found with the old mark.
  NewKeyringMark();
  for (const auto& cache : std::as_const(TheRegistry().caches)) {
    cache->forget_answers();
  }
}

void EMailMailboxCache::ResetAll() {
  auto& registry = TheRegistry();
  registry.caches.clear();
  registry.store = {};
  registry.limits = {};
  registry.keyring.clear();
}

auto EMailMailboxCache::KeptOnDisk(EMailRowCheck::State state) -> bool {
  using S = EMailRowCheck::State;
  return state == S::kGOOD || state == S::kBAD || state == S::kCAVEAT;
}

auto EMailMailboxCache::KeptInMemory(EMailRowCheck::State state) -> bool {
  using S = EMailRowCheck::State;
  return state == S::kKEY_MISSING || state == S::kCAN_DECRYPT ||
         state == S::kNO_SECRET;
}

// ------------------------------------------------------------------ answers

EMailMailboxCache::EMailMailboxCache(QString account_id)
    : account_id_(std::move(account_id)),
      prefix_(u"mailbox/%1/"_s.arg(
          QString::fromLatin1(Sha256(account_id_).toHex().left(16)))) {}

auto EMailMailboxCache::facts_of(const EMailMessageSummary& row) -> Facts {
  return {row.size, row.date.isValid() ? row.date.toSecsSinceEpoch() : 0,
          row.from.trimmed().toLower(), row.structure.signature_size};
}

auto EMailMailboxCache::key(const QString& name) const -> QString {
  return prefix_ + name;
}

auto EMailMailboxCache::bucket_key(int index) const -> QString {
  return key(u"checks/%1"_s.arg(index, 2, 16, QChar(u'0')));
}

auto EMailMailboxCache::bucket(int index) -> Bucket& {
  auto& b = buckets_.at(index);
  if (b.loaded) return b;
  b.loaded = true;
  const auto stored = Load(bucket_key(index));
  // Found with another keyring: nothing of it holds now.
  if (stored.value(u"k"_s).toString() != KeyringMark()) return b;
  const auto json = stored.value(u"e"_s).toObject();
  for (auto it = json.begin(); it != json.end(); ++it) {
    const auto array = it.value().toArray();
    const auto state = State(array.at(0).toInt(-1));
    if (!state || !KeptOnDisk(*state) || it.key().isEmpty()) continue;
    Entry entry;
    entry.check = {*state, array.at(1).toString()};
    entry.facts = {static_cast<qint64>(array.at(2).toDouble()),
                   static_cast<qint64>(array.at(3).toDouble()),
                   array.at(4).toString(),
                   static_cast<qint64>(array.at(5).toDouble())};
    entry.used = static_cast<qint64>(array.at(6).toDouble());
    b.entries.insert(it.key(), entry);
  }
  return b;
}

auto EMailMailboxCache::Answer(const QString& place,
                               const EMailMessageSummary& row)
    -> std::optional<EMailRowCheck> {
  const auto id = PlaceId(place);
  if (id.isEmpty()) return std::nullopt;
  const auto facts = facts_of(row);

  // A verdict first: it is what a download found, and outranks what the keys
  // alone said.
  auto& b = bucket(BucketOf(id));
  auto it = b.entries.find(id);
  if (it != b.entries.end() && it->facts == facts) {
    const auto now = Now();
    if (now - it->used > kTouchSeconds) {
      it->used = now;
      b.dirty = true;
    }
    return it->check;
  }
  const auto answer = key_answers_.constFind(id);
  if (answer != key_answers_.constEnd() && answer->facts == facts) {
    return answer->check;
  }
  return std::nullopt;
}

void EMailMailboxCache::PutAnswer(const QString& place,
                                  const EMailMessageSummary& row,
                                  const EMailRowCheck& check) {
  const auto id = PlaceId(place);
  if (id.isEmpty()) return;
  const Entry entry{check, facts_of(row), Now()};
  const auto& limits = TheRegistry().limits;

  if (KeptOnDisk(check.state)) {
    auto& b = bucket(BucketOf(id));
    const auto it = b.entries.constFind(id);
    if (it != b.entries.constEnd() && it->facts == entry.facts &&
        it->check.state == check.state && it->check.detail == check.detail) {
      return;
    }
    b.entries.insert(id, entry);
    // Spread evenly, so each bucket holds its share.
    trim(b.entries,
         std::max(1, (limits.verdicts + kVerdictBuckets - 1) / kVerdictBuckets),
         id);
    b.dirty = true;
    key_answers_.remove(id);
    return;
  }
  if (KeptInMemory(check.state)) {
    key_answers_.insert(id, entry);
    trim(key_answers_, std::max(1, limits.key_answers), id);
  }
}

void EMailMailboxCache::DropKeyAnswer(const QString& place) {
  key_answers_.remove(PlaceId(place));
}

void EMailMailboxCache::ForgetKeyAnswers() { key_answers_.clear(); }

void EMailMailboxCache::forget_answers() {
  for (auto& b : buckets_) {
    // A bucket not read yet may still be on disk under the old mark: taken
    // off as well, so what no longer holds is not kept either.
    const bool dirty = !b.loaded || !b.entries.isEmpty() || b.dirty;
    b = {true, dirty, {}};
  }
  key_answers_.clear();
}

void EMailMailboxCache::trim(QHash<QString, Entry>& entries, int cap,
                             const QString& keep) {
  if (entries.size() <= cap) return;
  // A tenth more than needed, so a full cache does not sort on every answer.
  const auto drop = entries.size() - cap + (cap / 10);
  QList<std::pair<qint64, QString>> by_use;
  by_use.reserve(entries.size());
  for (auto it = entries.cbegin(); it != entries.cend(); ++it) {
    // Never the answer just kept: it is the newest, whatever the clock says.
    if (it.key() != keep) by_use.append({it->used, it.key()});
  }
  std::sort(by_use.begin(), by_use.end());
  for (qsizetype i = 0; i < drop && i < by_use.size(); ++i) {
    entries.remove(by_use.at(i).second);
  }
}

// ------------------------------------------------------------------ folders

auto EMailMailboxCache::folder_data() -> FolderData& {
  if (folders_.loaded) return folders_;
  folders_.loaded = true;
  const auto json = Load(key(u"folders"_s));
  for (const auto item : json.value(u"f"_s).toArray()) {
    auto folder = FolderFromJson(item);
    if (!folder.path.isEmpty()) folders_.folders.append(folder);
  }
  const auto unseen = json.value(u"u"_s).toObject();
  for (auto it = unseen.begin(); it != unseen.end(); ++it) {
    folders_.unseen.insert(it.key(), it.value().toInt());
  }
  const auto visits = json.value(u"vi"_s).toObject();
  for (auto it = visits.begin(); it != visits.end(); ++it) {
    folders_.visits.insert(it.key(), it.value().toString());
  }
  return folders_;
}

auto EMailMailboxCache::Folders() -> QList<EMailFolderInfo> {
  return folder_data().folders;
}

auto EMailMailboxCache::Unseen() -> QHash<QString, int> {
  return folder_data().unseen;
}

void EMailMailboxCache::PutFolders(const QList<EMailFolderInfo>& folders) {
  auto& data = folder_data();
  if (FoldersToJson(data.folders) == FoldersToJson(folders)) return;
  data.folders = folders;
  // What is said about a folder that is gone goes with it.
  QSet<QString> paths;
  for (const auto& folder : folders) paths.insert(folder.path);
  for (auto it = data.unseen.begin(); it != data.unseen.end();) {
    it = paths.contains(it.key()) ? std::next(it) : data.unseen.erase(it);
  }
  for (auto it = data.visits.begin(); it != data.visits.end();) {
    it = paths.contains(it.key()) ? std::next(it) : data.visits.erase(it);
  }
  data.dirty = true;
}

void EMailMailboxCache::PutUnseen(const QString& folder, int unseen) {
  if (folder.isEmpty()) return;
  auto& data = folder_data();
  const auto it = data.unseen.constFind(folder);
  if (it != data.unseen.constEnd() && *it == unseen) return;
  data.unseen.insert(folder, unseen);
  data.dirty = true;
}

auto EMailMailboxCache::VisitMark(const QString& folder) -> QString {
  return folder_data().visits.value(folder);
}

void EMailMailboxCache::PutVisitMark(const QString& folder,
                                     const QString& mark) {
  if (folder.isEmpty()) return;
  auto& data = folder_data();
  if (data.visits.value(folder) == mark) return;
  if (mark.isEmpty()) {
    data.visits.remove(folder);
  } else {
    data.visits.insert(folder, mark);
  }
  data.dirty = true;
}

auto EMailMailboxCache::HasVisitMarks() -> bool {
  return !folder_data().visits.isEmpty();
}

// -------------------------------------------------------------------- pages

auto EMailMailboxCache::start_page() -> StartPage& {
  if (start_.loaded) return start_;
  start_.loaded = true;
  const auto json = Load(key(u"start_page"_s));
  start_.folder = json.value(u"folder"_s).toString();
  start_.page = EMailCachedPageFromJson(json.value(u"page"_s).toObject());
  if (start_.folder.isEmpty() || !start_.page) {
    start_.folder.clear();
    start_.page.reset();
  } else {
    start_.page->from_disk = true;
    start_.stored =
        Text(start_.folder) +
        QString::fromUtf8(QJsonDocument(EMailCachedPageToJson(*start_.page))
                              .toJson(QJsonDocument::Compact));
  }
  return start_;
}

auto EMailMailboxCache::Page(const QString& folder)
    -> std::optional<EMailCachedPage> {
  if (folder.isEmpty()) return std::nullopt;
  const auto it = pages_.constFind(folder);
  if (it != pages_.constEnd()) return *it;
  const auto& start = start_page();
  if (start.page && start.folder == folder) return start.page;
  return std::nullopt;
}

void EMailMailboxCache::PutPage(const QString& folder, EMailCachedPage page,
                                bool start) {
  if (folder.isEmpty()) return;
  page.from_disk = false;
  for (auto& row : page.rows) row.folder = folder;
  pages_.insert(folder, page);
  page_order_.removeAll(folder);
  page_order_.append(folder);
  const auto cap = std::max(1, TheRegistry().limits.pages);
  while (page_order_.size() > cap) pages_.remove(page_order_.takeFirst());

  // The disk keeps the newest page of one folder only: what the Mailbox shows
  // first after a restart.
  if (!start || page.page_index != 0 || page.rows.isEmpty()) return;
  auto& s = start_page();
  const auto stored =
      Text(folder) +
      QString::fromUtf8(QJsonDocument(EMailCachedPageToJson(page))
                            .toJson(QJsonDocument::Compact));
  if (stored == s.stored && s.folder == folder) return;
  s.folder = folder;
  s.page = page;
  s.stored = stored;
  s.dirty = true;
}

void EMailMailboxCache::DropPage(const QString& folder) {
  pages_.remove(folder);
  page_order_.removeAll(folder);
  auto& s = start_page();
  if (s.folder != folder || !s.page) return;
  s.page.reset();
  s.stored.clear();
  s.dirty = true;
}

// --------------------------------------------------------------------- disk

auto EMailMailboxCache::Dirty() const -> bool {
  if (folders_.dirty || start_.dirty) return true;
  return std::any_of(buckets_.cbegin(), buckets_.cend(),
                     [](const Bucket& b) { return b.dirty; });
}

void EMailMailboxCache::Save() {
  for (int i = 0; i < kVerdictBuckets; ++i) {
    auto& b = buckets_.at(i);
    if (!b.dirty) continue;
    b.dirty = false;
    QJsonObject entries;
    for (auto it = b.entries.cbegin(); it != b.entries.cend(); ++it) {
      const auto& e = it.value();
      entries.insert(it.key(),
                     QJsonArray{static_cast<int>(e.check.state), e.check.detail,
                                static_cast<double>(e.facts.size),
                                static_cast<double>(e.facts.date), e.facts.from,
                                static_cast<double>(e.facts.signature_size),
                                static_cast<double>(e.used)});
    }
    Store(bucket_key(i),
          entries.isEmpty()
              ? QJsonObject{}
              : QJsonObject{{u"e"_s, entries}, {u"k"_s, KeyringMark()}});
  }

  if (folders_.dirty) {
    folders_.dirty = false;
    QJsonObject unseen;
    for (auto it = folders_.unseen.cbegin(); it != folders_.unseen.cend();
         ++it) {
      unseen.insert(it.key(), it.value());
    }
    QJsonObject visits;
    for (auto it = folders_.visits.cbegin(); it != folders_.visits.cend();
         ++it) {
      visits.insert(it.key(), it.value());
    }
    QJsonObject json;
    if (!folders_.folders.isEmpty()) {
      json.insert(u"f"_s, FoldersToJson(folders_.folders));
    }
    if (!unseen.isEmpty()) json.insert(u"u"_s, unseen);
    if (!visits.isEmpty()) json.insert(u"vi"_s, visits);
    Store(key(u"folders"_s), json);
  }

  if (start_.dirty) {
    start_.dirty = false;
    Store(key(u"start_page"_s),
          start_.page
              ? QJsonObject{{u"folder"_s, start_.folder},
                            {u"page"_s, EMailCachedPageToJson(*start_.page)}}
              : QJsonObject{});
  }
}

void EMailMailboxCache::clear_all() {
  const auto& store = TheRegistry().store;
  if (store.IsSet()) {
    for (int i = 0; i < kVerdictBuckets; ++i) store.remove(bucket_key(i));
    store.remove(key(u"folders"_s));
    store.remove(key(u"start_page"_s));
  }
  // Loaded and empty: nothing comes back from a store that held it.
  for (auto& b : buckets_) b = {true, false, {}};
  key_answers_.clear();
  folders_ = {};
  folders_.loaded = true;
  pages_.clear();
  page_order_.clear();
  start_ = {};
  start_.loaded = true;
}
