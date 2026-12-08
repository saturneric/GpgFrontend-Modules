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

#pragma once

#include <QAbstractItemModel>
#include <QHash>
#include <QList>
#include <QSet>
#include <QSortFilterProxyModel>

#include "EMailImapWorker.h"
#include "EMailSearchQuery.h"

/// Everything a listing shows, so the list is replaced in one reset.
struct EMailMessageListing {
  QList<EMailMessageSummary> rows;
  /// A cached page the server has not confirmed yet.
  bool dimmed{false};
  /// Sent and Drafts: the correspondent column names the recipients.
  bool recipients{false};
  /// What the folder column calls each folder path.
  QHash<QString, QString> folder_names;
  /// What is known about the rows, by uid; replaces every earlier check.
  QHash<quint64, EMailRowCheck> checks;
  /// The rows that came in since the folder was last visited.
  QSet<quint64> fresh;
};

/**
 * @brief The Mailbox's list: one page of envelopes, flat or as threads,
 *        drawn as two-line rows or as a table.
 *
 * Qt Core only, so it can be tested without widgets: icons and fonts are the
 * view's business and are drawn from the roles below.
 *
 * Threads are built from the rows that are loaded, by In-Reply-To and then
 * the References chain, newest first. A reply whose parent is not on the page
 * is a thread of its own; nothing is fetched to complete a thread.
 */
class EMailMessageModel : public QAbstractItemModel {
  Q_OBJECT

 public:
  enum Column : uint8_t {
    kSTATUS = 0,
    kCORRESPONDENT,
    kSUBJECT,
    kDATE,
    kSIZE,
    kPROTECTION,
    kATTACHMENT,
    /// Where the message is; shown for a search of every folder.
    kFOLDER,
    kCOLUMN_COUNT,
  };

  static constexpr int kUidRole = Qt::UserRole + 1;
  /// What the proxy sorts by: a date, a number or folded text.
  static constexpr int kSortRole = Qt::UserRole + 2;
  static constexpr int kUnreadRole = Qt::UserRole + 3;
  static constexpr int kFlaggedRole = Qt::UserRole + 4;
  static constexpr int kAnsweredRole = Qt::UserRole + 5;
  /// The rows are a cached page the server has not confirmed yet.
  static constexpr int kDimmedRole = Qt::UserRole + 6;
  /// EMailListedProtection, as an int.
  static constexpr int kProtectionRole = Qt::UserRole + 7;
  /// EMailRowCheck::State, as an int.
  static constexpr int kCheckRole = Qt::UserRole + 8;
  static constexpr int kAttachmentRole = Qt::UserRole + 9;
  /// The message is open in a tab of its own.
  static constexpr int kInTabRole = Qt::UserRole + 10;
  /// The message came in since the folder was last visited.
  static constexpr int kNewRole = Qt::UserRole + 11;

  explicit EMailMessageModel(QObject* parent = nullptr);

  /// Replaces every row. Checks and tab marks of UIDs still listed stay.
  void SetRows(const QList<EMailMessageSummary>& rows, bool dimmed);
  /// Replaces the rows, how they are named and what is known about them, in
  /// one reset. Tab marks stay.
  void SetListing(EMailMessageListing listing);
  /// Takes the flags of @p rows whose UID is listed; the order stays.
  void UpdateRows(const QList<EMailMessageSummary>& rows);

  void SetThreaded(bool threaded);
  [[nodiscard]] auto Threaded() const -> bool { return threaded_; }

  /// Sent and Drafts: the correspondent column names the recipients.
  void SetShowRecipients(bool recipients);
  [[nodiscard]] auto ShowRecipients() const -> bool { return recipients_; }

  /// What the folder column calls each folder path; a path not named here
  /// shows as it is.
  void SetFolderNames(const QHash<QString, QString>& names);

  void SetCheck(quint64 uid, const EMailRowCheck& check);
  [[nodiscard]] auto Check(quint64 uid) const -> EMailRowCheck;
  /// Forgets every check, as when the folder or its UIDVALIDITY changes.
  void ClearChecks();

  /// The messages open in a tab of their own; replaces the earlier set.
  void SetInTabs(const QSet<quint64>& uids);

  /// The row @p index stands for, in any column; nullptr when none.
  [[nodiscard]] auto Row(const QModelIndex& index) const
      -> const EMailMessageSummary*;
  /// The first column of the row with @p uid; invalid when not listed.
  [[nodiscard]] auto IndexOf(quint64 uid) const -> QModelIndex;

  [[nodiscard]] auto RowCount() const -> int {
    return static_cast<int>(rows_.size());
  }
  [[nodiscard]] auto UnreadCount() const -> int;
  /// Rows whose signature was found good.
  [[nodiscard]] auto VerifiedCount() const -> int;
  /// Unread rows the checks found can be decrypted here: what is waiting.
  [[nodiscard]] auto ToDecryptCount() const -> int;
  /// Rows that came in since the last visit.
  [[nodiscard]] auto NewCount() const -> int {
    return static_cast<int>(fresh_.size());
  }

  // QAbstractItemModel
  [[nodiscard]] auto index(int row, int column, const QModelIndex& parent) const
      -> QModelIndex override;
  [[nodiscard]] auto parent(const QModelIndex& child) const
      -> QModelIndex override;
  [[nodiscard]] auto rowCount(const QModelIndex& parent) const -> int override;
  [[nodiscard]] auto columnCount(const QModelIndex& parent) const
      -> int override;
  [[nodiscard]] auto data(const QModelIndex& index, int role) const
      -> QVariant override;
  [[nodiscard]] auto headerData(int section, Qt::Orientation orientation,
                                int role) const -> QVariant override;
  [[nodiscard]] auto flags(const QModelIndex& index) const
      -> Qt::ItemFlags override;

  /// The name part of "Name <address>", or the address when there is none.
  static auto ShortName(const QString& mailbox) -> QString;

 private:
  void rebuild_tree();
  /// The newest date in the thread each row heads, for sorting threads.
  void compute_thread_dates();
  /// What the correspondent and subject columns sort by: built once, not on
  /// every comparison.
  void compute_sort_texts();
  [[nodiscard]] auto make_index(int row, int column) const -> QModelIndex;
  [[nodiscard]] auto display(int row, int column) const -> QVariant;
  [[nodiscard]] auto sort_key(int row, int column) const -> QVariant;
  [[nodiscard]] auto tool_tip(int row, int column) const -> QVariant;
  [[nodiscard]] auto protection_text(int row) const -> QString;
  void emit_row_changed(int row);

  QList<EMailMessageSummary> rows_;
  QHash<quint64, int> by_uid_;
  /// For each row: its parent row (-1: a root), its children, and where it
  /// sits among its siblings.
  QList<int> parent_;
  QList<QList<int>> children_;
  QList<int> position_;
  QList<int> roots_;
  /// For each row heading a thread: the newest date in it.
  QList<QDateTime> thread_dates_;
  /// For each row: its correspondent and subject as they sort.
  QList<QString> correspondent_keys_;
  QList<QString> subject_keys_;

  QHash<quint64, EMailRowCheck> checks_;
  QSet<quint64> in_tab_;
  QSet<quint64> fresh_;
  QHash<QString, QString> folder_names_;
  bool dimmed_{false};
  bool threaded_{false};
  bool recipients_{false};
};

/**
 * @brief The instant filter over the rows already loaded, and the sorting.
 *
 * The search box filters here as it is typed; pressing Enter asks the server.
 * A thread is kept when any message in it matches.
 */
class EMailMessageFilterProxy : public QSortFilterProxyModel {
  Q_OBJECT

 public:
  explicit EMailMessageFilterProxy(QObject* parent = nullptr);

  void SetQuery(const EMailSearchQuery& query);

  /// Rows the filter lets through, threads counted message by message.
  [[nodiscard]] auto VisibleCount() const -> int;

 protected:
  [[nodiscard]] auto filterAcceptsRow(int source_row,
                                      const QModelIndex& source_parent) const
      -> bool override;
  /// Equal keys go by UID, the order the server received them in.
  [[nodiscard]] auto lessThan(const QModelIndex& left,
                              const QModelIndex& right) const -> bool override;

 private:
  [[nodiscard]] auto count_under(const QModelIndex& parent) const -> int;

  EMailSearchQuery query_;
};
