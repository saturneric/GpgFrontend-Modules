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

#include "NoteModel.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QRegularExpression>
#include <QSet>

#include "GFModuleTr.h"

using namespace Qt::StringLiterals;

namespace gf::notes {

namespace {

auto IsPlatformJunk(const QString& path) -> bool {
  // Finder's AppleDouble files: metadata of the archive, not of the note.
  if (path.startsWith(u"__MACOSX/"_s)) return true;
  const auto name = path.section(u'/', -1);
  return name.startsWith(u"._"_s) || name == u".DS_Store"_s;
}

/// The bundle folder the pack's files sit in: its one top-level folder
/// (whatever it is called), or "" for files at the root.
auto PackRoot(const QList<PackEntry>& entries) -> QString {
  QSet<QString> tops;
  for (const auto& e : entries) {
    if (IsPlatformJunk(e.path)) continue;
    const auto top = e.path.section(u'/', 0, 0);
    tops.insert(e.path.contains(u'/') ? top + u"/"_s : top);
  }
  if (tops.size() == 1 && tops.cbegin()->endsWith(u'/')) return *tops.cbegin();
  return {};
}

enum class EntryKind { kINFO, kBODY, kASSET, kOTHER };

/// What a file is, by its path inside the bundle. Reading and writing ask
/// this one place: a note that reads must also save.
auto KindOf(const QString& rel) -> EntryKind {
  if (rel == u"info.json"_s) return EntryKind::kINFO;
  if (!rel.contains(u'/') && rel.startsWith(u"text."_s)) {
    return EntryKind::kBODY;
  }
  if (rel.startsWith(u"assets/"_s)) return EntryKind::kASSET;
  return EntryKind::kOTHER;
}

/// The most one file of @p kind may hold.
auto LimitOf(EntryKind kind, const Budgets& budgets) -> qint64 {
  switch (kind) {
    case EntryKind::kINFO:
      return budgets.max_info_bytes;
    case EntryKind::kBODY:
      return budgets.max_body_bytes;
    case EntryKind::kASSET:
      return budgets.max_asset_bytes;
    case EntryKind::kOTHER:
      break;
  }
  return budgets.max_total_bytes;
}

}  // namespace

auto Note::App() const -> QJsonObject {
  return info.value(QLatin1StringView(kAppKey)).toObject();
}

void Note::MergeApp(const QJsonObject& fields) {
  auto app = App();
  for (auto it = fields.begin(); it != fields.end(); ++it) {
    if (it.value().isUndefined() || it.value().isNull()) {
      app.remove(it.key());
    } else {
      app.insert(it.key(), it.value());
    }
  }
  info.insert(QLatin1StringView(kAppKey), app);
}

auto ReadPack(const QList<PackEntry>& entries, const Budgets& budgets,
              QString* why) -> std::optional<Note> {
  auto fail = [why](const QString& reason) -> std::optional<Note> {
    if (why != nullptr) *why = reason;
    return std::nullopt;
  };

  QList<PackEntry> files;
  for (const auto& e : entries) {
    if (!e.directory && !IsPlatformJunk(e.path)) files.append(e);
  }
  if (files.size() > budgets.max_entries)
    return fail(GTrC::tr("too many entries"));

  // Root layout, or exactly one top-level folder.
  const auto root = PackRoot(entries);

  Note note;
  note.root = root;
  QStringList bodies;
  bool have_info = false;
  qint64 total = 0;
  for (const auto& e : files) {
    if (!e.path.startsWith(root))
      return fail(GTrC::tr("more than one top-level item"));
    const auto rel = e.path.mid(root.size());
    total += e.data.size();
    if (total > budgets.max_total_bytes)
      return fail(GTrC::tr("the note is too large"));

    const auto kind = KindOf(rel);
    if (e.data.size() > LimitOf(kind, budgets)) {
      switch (kind) {
        case EntryKind::kINFO:
          return fail(GTrC::tr("info.json is too large"));
        case EntryKind::kBODY:
          return fail(GTrC::tr("the text is too large"));
        case EntryKind::kASSET:
          return fail(GTrC::tr("an asset is too large"));
        case EntryKind::kOTHER:
          return fail(GTrC::tr("the note is too large"));
      }
    }

    if (kind == EntryKind::kINFO) {
      QJsonParseError err{};
      const auto doc = QJsonDocument::fromJson(e.data, &err);
      if (err.error != QJsonParseError::NoError || !doc.isObject()) {
        return fail(GTrC::tr("info.json is not a JSON object"));
      }
      note.info = doc.object();
      have_info = true;
    } else if (kind == EntryKind::kBODY) {
      bodies.append(rel);
      note.body_name = rel;
      note.markdown = e.data;
    } else if (kind == EntryKind::kASSET) {
      note.assets.insert(rel, e.data);
    } else {
      note.preserved.append({rel, e.data, false});
    }
  }

  if (!have_info) return fail(GTrC::tr("no info.json"));
  const auto version = note.info.value(u"version"_s).toInt(0);
  if (version != 1 && version != 2)
    return fail(GTrC::tr("unknown TextBundle version"));
  if (bodies.size() != 1) return fail(GTrC::tr("not exactly one text.* body"));
  if (note.body_name != u"text.markdown"_s && note.body_name != u"text.md"_s) {
    return fail(GTrC::tr("the body is not Markdown"));
  }
  // TextBundle's text is UTF-8. Anything else would come back from the
  // editor with its bytes replaced: refused, never silently rewritten.
  if (!QUtf8StringView(note.markdown).isValidUtf8()) {
    return fail(GTrC::tr("the text is not UTF-8"));
  }
  return note;
}

auto WritePack(const Note& note, const QString& bundle_name,
               const QStringList& drop_assets) -> QList<PackEntry> {
  const auto root = bundle_name + u".textbundle/"_s;
  auto info = note.info;
  info.insert(u"version"_s, 2);
  info.insert(u"type"_s, u"net.daringfireball.markdown"_s);
  // A saved note is not a hand-off between apps.
  info.insert(u"transient"_s, false);
  info.insert(u"creatorIdentifier"_s, QLatin1StringView(kAppKey));

  QList<PackEntry> out;
  out.append({root, {}, true});
  out.append({root + u"info.json"_s,
              QJsonDocument(info).toJson(QJsonDocument::Indented), false});
  out.append({root + note.body_name, note.markdown, false});
  bool any_asset = false;
  for (auto it = note.assets.cbegin(); it != note.assets.cend(); ++it) {
    if (drop_assets.contains(it.key())) continue;
    if (!any_asset) out.append({root + u"assets/"_s, {}, true});
    any_asset = true;
    out.append({root + it.key(), it.value(), false});
  }
  for (const auto& e : note.preserved) {
    out.append({root + e.path, e.data, e.directory});
  }
  return out;
}

auto CheckBudgets(const QList<PackEntry>& entries, const Budgets& budgets)
    -> std::optional<QString> {
  const auto root = PackRoot(entries);
  qint64 files = 0;
  qint64 total = 0;
  for (const auto& e : entries) {
    if (e.directory || IsPlatformJunk(e.path)) continue;
    ++files;
    total += e.data.size();
    const auto name = e.path.section(u'/', -1);
    // As ReadPack sees it; a file outside the root it refuses anyway.
    const auto limit = LimitOf(KindOf(e.path.mid(root.size())), budgets);
    if (e.data.size() > limit) {
      return GTrC::tr("%1 is %2 MiB, over its %3 MiB limit")
          .arg(name)
          .arg(e.data.size() / (1024 * 1024))
          .arg(limit / (1024 * 1024));
    }
  }
  if (files > budgets.max_entries) return GTrC::tr("too many files");
  if (total > budgets.max_total_bytes) {
    return GTrC::tr("the note is %1 MiB, over its %2 MiB limit")
        .arg(total / (1024 * 1024))
        .arg(budgets.max_total_bytes / (1024 * 1024));
  }
  return std::nullopt;
}

auto BundleNameFor(const QString& title) -> QString {
  static const QRegularExpression kUnsafe(u"[\\\\/:*?\"<>|\\x00-\\x1f]"_s);
  auto name = title;
  name.replace(kUnsafe, u"_"_s);
  name = StripNoteSuffix(name.trimmed());
  while (name.startsWith(u'.')) name.remove(0, 1);
  return name.isEmpty() ? u"Note"_s : name.left(100);
}

auto MissingAssets(const Note& note, const QStringList& referenced)
    -> QStringList {
  QStringList missing;
  for (const auto& a : referenced) {
    if (!note.assets.contains(a) && !missing.contains(a)) missing << a;
  }
  return missing;
}

auto StripNoteSuffix(const QString& name) -> QString {
  auto result = name;
  for (bool chopped = true; chopped;) {
    chopped = false;
    for (const auto* suffix : {kNoteSuffix, kPlainNoteSuffix}) {
      const auto s = QString::fromLatin1(suffix);
      if (result.size() > s.size() && result.endsWith(s, Qt::CaseInsensitive)) {
        result.chop(s.size());
        chopped = true;
      }
    }
  }
  return result;
}

auto WithNoteSuffix(const QString& path, const QString& suffix) -> QString {
  return StripNoteSuffix(path) + suffix;
}

auto FrontMatterLength(const QByteArray& markdown) -> qsizetype {
  static const QRegularExpression kFront(
      u"\\A---\\r?\\n([\\s\\S]*?)\\r?\\n(---|\\.\\.\\.)\\r?\\n?"_s);
  // A mapping key, bare or quoted, then a colon that ends it.
  static const QRegularExpression kKey(
      uR"(\A(?:[A-Za-z0-9_][\w .-]*+|"[^"]*"|'[^']*')\s*:(?:\s|\z))"_s);
  // What else a YAML block holds: an indented or list continuation, a
  // comment, a blank line.
  static const QRegularExpression kMore(uR"(\A(?:\s|-(?:\s|\z)|#|\z))"_s);
  const auto m = kFront.match(QString::fromUtf8(markdown));
  if (!m.hasMatch()) return 0;
  const auto lines = m.captured(1).split(u'\n');
  if (!kKey.match(lines.first()).hasMatch()) return 0;
  for (const auto& line : lines) {
    if (!kKey.match(line).hasMatch() && !kMore.match(line).hasMatch()) return 0;
  }
  return m.captured(0).toUtf8().size();
}

namespace {

constexpr auto kRecoveryFormat = "gpgfrontend-note-recovery";

}  // namespace

auto RecoveryToJson(const RecoveryRecord& record, const QStringList& drop)
    -> QByteArray {
  const auto& n = record.note;
  QJsonObject assets;
  for (auto it = n.assets.cbegin(); it != n.assets.cend(); ++it) {
    if (drop.contains(it.key())) continue;
    assets.insert(it.key(), QString::fromLatin1(it.value().toBase64()));
  }
  QJsonArray preserved;
  for (const auto& e : n.preserved) {
    preserved.append(
        QJsonObject{{u"path"_s, e.path},
                    {u"data"_s, QString::fromLatin1(e.data.toBase64())},
                    {u"directory"_s, e.directory}});
  }
  QJsonObject json{
      {u"format"_s, QLatin1String(kRecoveryFormat)},
      {u"version"_s, 1},
      {u"path"_s, record.path},
      {u"plain"_s, record.plain},
      {u"root"_s, n.root},
      {u"body_name"_s, n.body_name},
      {u"markdown"_s, QString::fromUtf8(n.markdown)},
      {u"info"_s, n.info},
      {u"assets"_s, assets},
      {u"preserved"_s, preserved},
  };
  if (record.encrypted_for.has_value()) {
    json.insert(
        u"encrypted_for"_s,
        QJsonObject{{u"passphrase"_s, record.encrypted_for->passphrase},
                    {u"recipients"_s, QJsonArray::fromStringList(
                                          record.encrypted_for->recipients)}});
  }
  return QJsonDocument(json).toJson(QJsonDocument::Compact);
}

auto IsSafeEntryName(const QString& name) -> bool {
  if (name.isEmpty() || name.startsWith(u'/') || name.contains(u'\\')) {
    return false;
  }
  for (const auto c : name) {
    if (c.unicode() < 0x20 || c.unicode() == 0x7f) return false;
  }
  for (const auto& part : name.split(u'/')) {
    if (part.isEmpty() || part == u"."_s || part == u".."_s) return false;
  }
  return true;
}

auto RecoveryFromJson(const QByteArray& bytes)
    -> std::optional<RecoveryRecord> {
  const auto json = QJsonDocument::fromJson(bytes).object();
  if (json.value(u"format"_s).toString() != QLatin1String(kRecoveryFormat) ||
      json.value(u"version"_s).toInt() != 1) {
    return std::nullopt;
  }
  RecoveryRecord record;
  auto& note = record.note;
  // A root is a folder name and a slash, as ReadPack() leaves it.
  note.root = json.value(u"root"_s).toString();
  if (!note.root.isEmpty() &&
      (!note.root.endsWith(u'/') || !IsSafeEntryName(note.root.chopped(1)))) {
    return std::nullopt;
  }
  note.body_name = json.value(u"body_name"_s).toString(note.body_name);
  if (note.body_name != u"text.markdown"_s && note.body_name != u"text.md"_s) {
    return std::nullopt;
  }
  note.markdown = json.value(u"markdown"_s).toString().toUtf8();
  note.info = json.value(u"info"_s).toObject();
  const auto assets = json.value(u"assets"_s).toObject();
  for (auto it = assets.begin(); it != assets.end(); ++it) {
    if (!it.key().startsWith(u"assets/"_s) || !IsSafeEntryName(it.key())) {
      return std::nullopt;
    }
    note.assets.insert(
        it.key(), QByteArray::fromBase64(it.value().toString().toLatin1()));
  }
  for (const auto& v : json.value(u"preserved"_s).toArray()) {
    const auto o = v.toObject();
    const auto path = o.value(u"path"_s).toString();
    const bool directory = o.value(u"directory"_s).toBool();
    // A folder's name may end in its slash.
    if (!IsSafeEntryName(directory && path.endsWith(u'/') ? path.chopped(1)
                                                          : path)) {
      return std::nullopt;
    }
    note.preserved.append(
        {path, QByteArray::fromBase64(o.value(u"data"_s).toString().toLatin1()),
         directory});
  }
  record.path = json.value(u"path"_s).toString();
  record.plain = json.value(u"plain"_s).toBool();
  if (const auto e = json.value(u"encrypted_for"_s); e.isObject()) {
    ProtectionConfig readers;
    readers.passphrase = e[u"passphrase"_s].toBool();
    for (const auto& v : e[u"recipients"_s].toArray()) {
      readers.recipients << v.toString();
    }
    readers.Normalise();
    record.encrypted_for = readers;
  }
  return record;
}

}  // namespace gf::notes
