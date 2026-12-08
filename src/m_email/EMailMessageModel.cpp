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

#include "EMailMessageModel.h"

#include <QLocale>
#include <QRegularExpression>

#include "EMailHelper.h"

using namespace Qt::StringLiterals;

namespace {

/// A Message-ID as a key: no angle brackets, no surrounding space.
auto IdKey(QString id) -> QString {
  id = id.trimmed();
  if (id.startsWith(u'<')) id.remove(0, 1);
  if (id.endsWith(u'>')) id.chop(1);
  return id;
}

/// The subject a thread is sorted by: without "Re:" and "Fwd:" in front.
auto BareSubject(const QString& subject) -> QString {
  static const QRegularExpression kPrefix(
      uR"(^\s*((re|fw|fwd|aw|wg|sv|vs)(\[\d+\])?\s*:\s*)+)"_s,
      QRegularExpression::CaseInsensitiveOption);
  auto bare = subject;
  bare.remove(kPrefix);
  return bare.trimmed().toCaseFolded();
}

/// The order the protection column sorts in: most assured first when
/// descending.
auto ProtectionRank(EMailListedProtection protection,
                    EMailRowCheck::State state) -> int {
  using S = EMailRowCheck::State;
  switch (protection) {
    case EMailListedProtection::kNONE:
    case EMailListedProtection::kINLINE:
      return 0;
    case EMailListedProtection::kENCRYPTED:
      return state == S::kCAN_DECRYPT ? 6 : 5;
    case EMailListedProtection::kSIGNED:
      break;
  }
  switch (state) {
    case S::kGOOD:
      return 4;
    case S::kBAD:
      return 1;
    case S::kKEY_MISSING:
    case S::kCAVEAT:
    case S::kERROR:
      return 2;
    default:
      return 3;
  }
}

}  // namespace

EMailMessageModel::EMailMessageModel(QObject* parent)
    : QAbstractItemModel(parent) {}

auto EMailMessageModel::ShortName(const QString& mailbox) -> QString {
  QString name;
  QString address;
  if (ParseEmailString(mailbox, name, address)) {
    name.remove(u'"');
    name = name.trimmed();
    return name.isEmpty() ? address : name;
  }
  return mailbox.trimmed();
}

void EMailMessageModel::SetRows(const QList<EMailMessageSummary>& rows,
                                bool dimmed) {
  beginResetModel();
  rows_ = rows;
  dimmed_ = dimmed;
  by_uid_.clear();
  for (int i = 0; i < rows_.size(); ++i) by_uid_.insert(rows_.at(i).uid, i);
  // What was learned about a message still listed stays with it; what was
  // learned about one that has gone is dropped with it.
  for (auto it = checks_.begin(); it != checks_.end();) {
    it = by_uid_.contains(it.key()) ? std::next(it) : checks_.erase(it);
  }
  rebuild_tree();
  endResetModel();
}

void EMailMessageModel::SetListing(EMailMessageListing listing) {
  beginResetModel();
  rows_ = std::move(listing.rows);
  dimmed_ = listing.dimmed;
  recipients_ = listing.recipients;
  folder_names_ = std::move(listing.folder_names);
  checks_ = std::move(listing.checks);
  fresh_ = std::move(listing.fresh);
  by_uid_.clear();
  by_uid_.reserve(rows_.size());
  for (int i = 0; i < rows_.size(); ++i) by_uid_.insert(rows_.at(i).uid, i);
  for (auto it = checks_.begin(); it != checks_.end();) {
    it = by_uid_.contains(it.key()) ? std::next(it) : checks_.erase(it);
  }
  for (auto it = fresh_.begin(); it != fresh_.end();) {
    it = by_uid_.contains(*it) ? std::next(it) : fresh_.erase(it);
  }
  rebuild_tree();
  endResetModel();
  emit headerDataChanged(Qt::Horizontal, kCORRESPONDENT, kCORRESPONDENT);
}

void EMailMessageModel::UpdateRows(const QList<EMailMessageSummary>& rows) {
  for (const auto& updated : rows) {
    const auto it = by_uid_.constFind(updated.uid);
    if (it == by_uid_.constEnd()) continue;
    auto& row = rows_[it.value()];
    row.seen = updated.seen;
    row.flagged = updated.flagged;
    row.answered = updated.answered;
    emit_row_changed(it.value());
  }
}

void EMailMessageModel::SetThreaded(bool threaded) {
  if (threaded == threaded_) return;
  beginResetModel();
  threaded_ = threaded;
  rebuild_tree();
  endResetModel();
}

void EMailMessageModel::SetFolderNames(const QHash<QString, QString>& names) {
  if (names == folder_names_) return;
  folder_names_ = names;
  // Rows sit under different parents when threaded: one row at a time.
  for (int row = 0; row < rows_.size(); ++row) emit_row_changed(row);
}

void EMailMessageModel::SetShowRecipients(bool recipients) {
  if (recipients == recipients_) return;
  recipients_ = recipients;
  emit headerDataChanged(Qt::Horizontal, kCORRESPONDENT, kCORRESPONDENT);
  if (!rows_.isEmpty()) {
    // Every row's text in that column changes; a reset is simplest.
    beginResetModel();
    compute_sort_texts();
    endResetModel();
  }
}

void EMailMessageModel::SetCheck(quint64 uid, const EMailRowCheck& check) {
  const auto it = by_uid_.constFind(uid);
  if (it == by_uid_.constEnd()) return;
  checks_.insert(uid, check);
  emit_row_changed(it.value());
}

auto EMailMessageModel::Check(quint64 uid) const -> EMailRowCheck {
  return checks_.value(uid);
}

void EMailMessageModel::ClearChecks() {
  if (checks_.isEmpty()) return;
  const auto uids = checks_.keys();
  checks_.clear();
  for (const auto uid : uids) {
    if (by_uid_.contains(uid)) emit_row_changed(by_uid_.value(uid));
  }
}

void EMailMessageModel::SetInTabs(const QSet<quint64>& uids) {
  if (uids == in_tab_) return;
  const auto changed = (uids - in_tab_) + (in_tab_ - uids);
  in_tab_ = uids;
  for (const auto uid : changed) {
    if (by_uid_.contains(uid)) emit_row_changed(by_uid_.value(uid));
  }
}

auto EMailMessageModel::Row(const QModelIndex& index) const
    -> const EMailMessageSummary* {
  if (!index.isValid() || index.model() != this) return nullptr;
  const auto row = static_cast<int>(index.internalId()) - 1;
  if (row < 0 || row >= rows_.size()) return nullptr;
  return &rows_.at(row);
}

auto EMailMessageModel::IndexOf(quint64 uid) const -> QModelIndex {
  const auto it = by_uid_.constFind(uid);
  return it == by_uid_.constEnd() ? QModelIndex() : make_index(it.value(), 0);
}

auto EMailMessageModel::UnreadCount() const -> int {
  return static_cast<int>(
      std::count_if(rows_.cbegin(), rows_.cend(),
                    [](const EMailMessageSummary& row) { return !row.seen; }));
}

auto EMailMessageModel::ToDecryptCount() const -> int {
  int count = 0;
  for (auto it = checks_.cbegin(); it != checks_.cend(); ++it) {
    if (it.value().state != EMailRowCheck::State::kCAN_DECRYPT) continue;
    const auto row = by_uid_.constFind(it.key());
    if (row != by_uid_.constEnd() && !rows_.at(row.value()).seen) ++count;
  }
  return count;
}

auto EMailMessageModel::VerifiedCount() const -> int {
  int count = 0;
  for (const auto& check : checks_) {
    if (check.state == EMailRowCheck::State::kGOOD) ++count;
  }
  return count;
}

void EMailMessageModel::rebuild_tree() {
  const auto n = static_cast<int>(rows_.size());
  parent_ = QList<int>(n, -1);
  children_ = QList<QList<int>>(n);
  position_ = QList<int>(n, 0);
  roots_.clear();

  if (threaded_) {
    QHash<QString, int> by_id;
    for (int i = 0; i < n; ++i) {
      const auto key = IdKey(rows_.at(i).message_id);
      if (!key.isEmpty() && !by_id.contains(key)) by_id.insert(key, i);
    }
    // Whether @p ancestor is reached walking up from @p row: an edge that
    // would close a loop is never added, whatever the headers claim.
    const auto reaches = [this](int row, int ancestor) {
      for (int at = row; at >= 0; at = parent_.at(at)) {
        if (at == ancestor) return true;
      }
      return false;
    };
    for (int i = 0; i < n; ++i) {
      const auto& row = rows_.at(i);
      QStringList candidates{row.in_reply_to};
      for (auto it = row.references.crbegin(); it != row.references.crend();
           ++it) {
        candidates.append(*it);
      }
      for (const auto& candidate : candidates) {
        const auto parent = by_id.value(IdKey(candidate), -1);
        if (parent < 0 || parent == i) continue;
        if (!reaches(parent, i)) parent_[i] = parent;
        break;
      }
    }
  }

  for (int i = 0; i < n; ++i) {
    auto& siblings = parent_.at(i) < 0 ? roots_ : children_[parent_.at(i)];
    position_[i] = static_cast<int>(siblings.size());
    siblings.append(i);
  }
  compute_thread_dates();
  compute_sort_texts();
}

void EMailMessageModel::compute_sort_texts() {
  correspondent_keys_.clear();
  subject_keys_.clear();
  correspondent_keys_.reserve(rows_.size());
  subject_keys_.reserve(rows_.size());
  for (int row = 0; row < rows_.size(); ++row) {
    correspondent_keys_.append(
        display(row, kCORRESPONDENT).toString().toCaseFolded());
    subject_keys_.append(BareSubject(rows_.at(row).subject));
  }
}

void EMailMessageModel::compute_thread_dates() {
  thread_dates_ = QList<QDateTime>(rows_.size());
  if (!threaded_) return;
  for (const auto root : roots_) {
    auto latest = rows_.at(root).date;
    QList<int> pending = children_.at(root);
    while (!pending.isEmpty()) {
      const auto at = pending.takeLast();
      const auto& date = rows_.at(at).date;
      if (date.isValid() && (!latest.isValid() || date > latest)) {
        latest = date;
      }
      pending.append(children_.at(at));
    }
    thread_dates_[root] = latest;
  }
}

auto EMailMessageModel::make_index(int row, int column) const -> QModelIndex {
  return createIndex(position_.at(row), column, static_cast<quintptr>(row) + 1);
}

void EMailMessageModel::emit_row_changed(int row) {
  emit dataChanged(make_index(row, 0), make_index(row, kCOLUMN_COUNT - 1));
}

auto EMailMessageModel::index(int row, int column,
                              const QModelIndex& parent) const -> QModelIndex {
  if (column < 0 || column >= kCOLUMN_COUNT || row < 0) return {};
  if (!parent.isValid()) {
    if (row >= roots_.size()) return {};
    return make_index(roots_.at(row), column);
  }
  const auto at = static_cast<int>(parent.internalId()) - 1;
  if (at < 0 || at >= children_.size() || row >= children_.at(at).size()) {
    return {};
  }
  return make_index(children_.at(at).at(row), column);
}

auto EMailMessageModel::parent(const QModelIndex& child) const -> QModelIndex {
  if (!child.isValid()) return {};
  const auto at = static_cast<int>(child.internalId()) - 1;
  if (at < 0 || at >= parent_.size() || parent_.at(at) < 0) return {};
  return make_index(parent_.at(at), 0);
}

auto EMailMessageModel::rowCount(const QModelIndex& parent) const -> int {
  if (!parent.isValid()) return static_cast<int>(roots_.size());
  if (parent.column() != 0) return 0;
  const auto at = static_cast<int>(parent.internalId()) - 1;
  if (at < 0 || at >= children_.size()) return 0;
  return static_cast<int>(children_.at(at).size());
}

auto EMailMessageModel::columnCount(const QModelIndex& /*parent*/) const
    -> int {
  return kCOLUMN_COUNT;
}

auto EMailMessageModel::flags(const QModelIndex& index) const -> Qt::ItemFlags {
  if (!index.isValid()) return Qt::NoItemFlags;
  Qt::ItemFlags flags = Qt::ItemIsSelectable | Qt::ItemIsEnabled;
  if (!threaded_) flags |= Qt::ItemNeverHasChildren;
  return flags;
}

auto EMailMessageModel::headerData(int section, Qt::Orientation orientation,
                                   int role) const -> QVariant {
  if (orientation != Qt::Horizontal) return {};
  if (role == Qt::DisplayRole) {
    switch (section) {
      case kSTATUS:
      case kATTACHMENT:
        return QString();
      case kCORRESPONDENT:
        return recipients_ ? tr("To") : tr("From");
      case kSUBJECT:
        return tr("Subject");
      case kDATE:
        return tr("Date");
      case kSIZE:
        return tr("Size");
      case kPROTECTION:
        return tr("OpenPGP");
      case kFOLDER:
        return tr("Folder");
      default:
        return {};
    }
  }
  if (role == Qt::ToolTipRole || role == Qt::AccessibleTextRole) {
    switch (section) {
      case kSTATUS:
        return tr("Unread, flagged, answered or open in a tab");
      case kATTACHMENT:
        return tr("Attachments");
      case kPROTECTION:
        return tr(
            "Whether the message is signed or encrypted, and what "
            "checking it found");
      default:
        return {};
    }
  }
  return {};
}

auto EMailMessageModel::data(const QModelIndex& index, int role) const
    -> QVariant {
  const auto* summary = Row(index);
  if (summary == nullptr) return {};
  const auto row = static_cast<int>(index.internalId()) - 1;
  const auto column = index.column();

  switch (role) {
    case Qt::DisplayRole:
      return display(row, column);
    case Qt::ToolTipRole:
      return tool_tip(row, column);
    case Qt::TextAlignmentRole:
      if (column == kSIZE) {
        return QVariant::fromValue(Qt::AlignRight | Qt::AlignVCenter);
      }
      return {};
    case kSortRole:
      return sort_key(row, column);
    case kUidRole:
      return summary->uid;
    case kUnreadRole:
      return !summary->seen;
    case kFlaggedRole:
      return summary->flagged;
    case kAnsweredRole:
      return summary->answered;
    case kDimmedRole:
      return dimmed_;
    case kProtectionRole:
      return static_cast<int>(summary->protection);
    case kCheckRole:
      return static_cast<int>(checks_.value(summary->uid).state);
    case kAttachmentRole:
      return !summary->structure.attachments.isEmpty();
    case kInTabRole:
      return in_tab_.contains(summary->uid);
    case kNewRole:
      return fresh_.contains(summary->uid);
    default:
      return {};
  }
}

auto EMailMessageModel::display(int row, int column) const -> QVariant {
  const auto& summary = rows_.at(row);
  switch (column) {
    case kCORRESPONDENT: {
      if (recipients_) {
        QStringList names;
        for (const auto& to : summary.to) names.append(ShortName(to));
        return names.isEmpty() ? tr("(no recipient)") : names.join(u", "_s);
      }
      return summary.from.isEmpty() ? tr("Unknown sender")
                                    : ShortName(summary.from);
    }
    case kSUBJECT:
      return summary.subject.isEmpty() ? tr("(no subject)") : summary.subject;
    case kDATE: {
      if (!summary.date.isValid()) return QString();
      const auto local = summary.date.toLocalTime();
      // Today's mail by its time; older mail by its date.
      if (local.date() == QDate::currentDate()) {
        return QLocale().toString(local.time(), QLocale::ShortFormat);
      }
      return QLocale().toString(local.date(), QLocale::ShortFormat);
    }
    case kSIZE:
      return QLocale().formattedDataSize(summary.size, 1,
                                         QLocale::DataSizeTraditionalFormat);
    case kPROTECTION:
      return protection_text(row);
    case kFOLDER:
      return folder_names_.value(summary.folder, summary.folder);
    default:
      return QString();
  }
}

auto EMailMessageModel::protection_text(int row) const -> QString {
  using S = EMailRowCheck::State;
  const auto& summary = rows_.at(row);
  const auto state = checks_.value(summary.uid).state;
  switch (summary.protection) {
    case EMailListedProtection::kNONE:
    case EMailListedProtection::kINLINE:
      return {};
    case EMailListedProtection::kENCRYPTED:
      switch (state) {
        case S::kCAN_DECRYPT:
          return tr("Encrypted to you");
        case S::kNO_SECRET:
          return tr("Encrypted, no key");
        default:
          return tr("Encrypted");
      }
    case EMailListedProtection::kSIGNED:
      break;
  }
  switch (state) {
    case S::kPENDING:
      return tr("Checking...");
    case S::kKEY_MISSING:
      return tr("Signer key missing");
    case S::kGOOD:
      return tr("Verified");
    case S::kBAD:
      return tr("Bad signature");
    case S::kCAVEAT:
      return checks_.value(summary.uid).detail.isEmpty()
                 ? tr("Signed, with a caveat")
                 : checks_.value(summary.uid).detail;
    case S::kERROR:
      return tr("Not checked");
    default:
      return tr("Signed");
  }
}

auto EMailMessageModel::sort_key(int row, int column) const -> QVariant {
  const auto& summary = rows_.at(row);
  switch (column) {
    case kSTATUS:
      return (summary.seen ? 0 : 4) + (summary.flagged ? 2 : 0) +
             (summary.answered ? 1 : 0);
    case kCORRESPONDENT:
      return correspondent_keys_.at(row);
    case kSUBJECT:
      return subject_keys_.at(row);
    case kDATE:
      // A thread sorts by its newest message, so a new reply brings the
      // conversation up rather than leaving it where it started.
      return threaded_ && parent_.at(row) < 0 ? thread_dates_.at(row)
                                              : summary.date;
    case kSIZE:
      return summary.size;
    case kPROTECTION:
      return ProtectionRank(summary.protection,
                            checks_.value(summary.uid).state);
    case kATTACHMENT:
      return static_cast<int>(summary.structure.attachments.size());
    case kFOLDER:
      return display(row, column).toString().toCaseFolded();
    default:
      return {};
  }
}

auto EMailMessageModel::tool_tip(int row, int column) const -> QVariant {
  const auto& summary = rows_.at(row);
  switch (column) {
    case kSTATUS: {
      QStringList marks;
      if (!summary.seen) marks << tr("Unread");
      if (summary.flagged) marks << tr("Flagged");
      if (summary.answered) marks << tr("Answered");
      if (in_tab_.contains(summary.uid)) marks << tr("Open in a tab");
      return marks.join(u" · "_s);
    }
    case kCORRESPONDENT:
      return recipients_ ? (summary.to + summary.cc).join(u"\n"_s)
                         : summary.from;
    case kSUBJECT:
      return summary.subject;
    case kDATE:
      return summary.date.isValid()
                 ? QLocale().toString(summary.date.toLocalTime(),
                                      QLocale::LongFormat)
                 : QString();
    case kSIZE:
      return QLocale().toString(summary.size);
    case kPROTECTION: {
      using S = EMailRowCheck::State;
      const auto check = checks_.value(summary.uid);
      const auto text = protection_text(row);
      // A caveat is its own text already.
      return check.detail.isEmpty() || check.state == S::kCAVEAT
                 ? text
                 : u"%1: %2"_s.arg(text, check.detail);
    }
    case kATTACHMENT: {
      QStringList names;
      for (const auto& part : summary.structure.attachments) {
        names.append(part.name.isEmpty() ? part.mime_type : part.name);
      }
      return names.join(u"\n"_s);
    }
    case kFOLDER:
      return summary.folder;
    default:
      return {};
  }
}

// ------------------------------------------------------------------- proxy

EMailMessageFilterProxy::EMailMessageFilterProxy(QObject* parent)
    : QSortFilterProxyModel(parent) {
  setSortRole(EMailMessageModel::kSortRole);
  setDynamicSortFilter(true);
  // A reply that matches keeps the thread above it visible.
  setRecursiveFilteringEnabled(true);
}

auto EMailMessageFilterProxy::lessThan(const QModelIndex& left,
                                       const QModelIndex& right) const -> bool {
  const auto a = left.data(sortRole());
  const auto b = right.data(sortRole());
  if (QVariant::compare(a, b) != QPartialOrdering::Equivalent) {
    return QSortFilterProxyModel::lessThan(left, right);
  }
  // A batch sent at once (a newsletter, a mailing) carries one date. Kept in
  // the order it was listed in, the newest page would read from its oldest
  // message down.
  return left.data(EMailMessageModel::kUidRole).toULongLong() <
         right.data(EMailMessageModel::kUidRole).toULongLong();
}

void EMailMessageFilterProxy::SetQuery(const EMailSearchQuery& query) {
  beginFilterChange();
  query_ = query;
  endFilterChange(Direction::Rows);
}

auto EMailMessageFilterProxy::VisibleCount() const -> int {
  return count_under({});
}

auto EMailMessageFilterProxy::count_under(const QModelIndex& parent) const
    -> int {
  const auto rows = rowCount(parent);
  int count = rows;
  for (int i = 0; i < rows; ++i) {
    const auto child = index(i, 0, parent);
    if (hasChildren(child)) count += count_under(child);
  }
  return count;
}

auto EMailMessageFilterProxy::filterAcceptsRow(
    int source_row, const QModelIndex& source_parent) const -> bool {
  if (query_.IsEmpty()) return true;
  auto* model = qobject_cast<EMailMessageModel*>(sourceModel());
  if (model == nullptr) return true;
  const auto* row = model->Row(model->index(source_row, 0, source_parent));
  if (row == nullptr || !query_.Matches(*row)) return false;
  // What the checks have found so far; more rows join as they are checked.
  return !query_.NeedsChecks() || query_.MatchesCheck(model->Check(row->uid));
}
