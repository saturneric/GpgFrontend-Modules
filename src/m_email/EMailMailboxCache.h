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

#include <QHash>
#include <QJsonObject>
#include <QList>
#include <QString>
#include <QStringList>
#include <array>
#include <functional>
#include <optional>

#include "EMailImapWorker.h"

/**
 * @brief Where the Mailbox's cache keeps what it keeps on disk.
 *
 * Text values by key. The module hands in the host's durable store, which is
 * encrypted with the profile; a test hands in a QHash. Without one, nothing
 * reaches the disk and the cache lives in memory only.
 */
struct EMailMailboxCacheStore {
  /// The value under the key; empty when there is none.
  std::function<QString(const QString&)> load;
  std::function<void(const QString&, const QString&)> save;
  std::function<void(const QString&)> remove;

  [[nodiscard]] auto IsSet() const -> bool { return load && save && remove; }
};

/**
 * @brief One folder's page as the Mailbox shows it, and the folder state it
 *        was read under.
 */
struct EMailCachedPage {
  QList<EMailMessageSummary> rows;
  QList<quint64> page_starts{0};
  int page_index{0};
  int remaining{0};
  EMailFolderValidators validators;
  /// Read back from the disk: older than anything this run has seen, so its
  /// flags are confirmed only by a server that reports flag changes.
  bool from_disk{false};
};

/**
 * @brief What the Mailbox remembers about one account, between views and
 *        between runs.
 *
 * Two tiers, chosen by what an answer costs to find again and by whether it
 * can go stale while the application is closed:
 *
 * | kept                                   | where              |
 * | -------------------------------------- | ------------------ |
 * | a verdict: good, bad, with a caveat    | disk               |
 * | the folders, their unread counts and   | disk               |
 * | how far each was read                  |                    |
 * | the newest page of the start folder    | disk               |
 * | the pages of the other folders         | memory, this run   |
 * | which keys a message names (a key      | memory, this run   |
 * | missing, can or cannot be decrypted)   |                    |
 *
 * A verdict costs downloading the whole message and verifying it; the rest is
 * one small request away. An answer about the keyring may change while the
 * application is closed, so only the run that found it trusts it. Nothing of a
 * message's body is ever kept.
 *
 * Answers are found by where the server keeps the message: its folder,
 * UIDVALIDITY and UID, numbers the server gives and the sender cannot choose.
 * Everything a listing says about a message, its Message-ID included, is the
 * sender's to write, so none of it can name the message a verdict was found
 * for. A message that moves, or that the server numbers anew, is verified
 * again; two copies of one message each keep their own. The size, the date,
 * the sender and the size of the signature have to agree as well.
 *
 * A verdict is only as good as the keyring it was found with. When that
 * changes, every verdict of every account is forgotten, on disk as well: the
 * store keeps a mark of the keyring, and a verdict kept under another is read
 * as nothing.
 *
 * One per account for the life of the module, owned here; never deleted, so
 * a reference stays valid. Only ever touched on the GUI thread.
 */
class EMailMailboxCache {
 public:
  /// Disk keys of verdicts per account. Each verdict rewrites one bucket, and
  /// the host reads every one at start, so neither one nor thousands.
  static constexpr int kVerdictBuckets = 64;

  /// How much is kept per account, past which the least recently used go.
  struct Limits {
    int verdicts{50000};
    int key_answers{50000};
    int pages{64};
  };

  /// The cache of @p account_id; made, empty, on first use.
  static auto Of(const QString& account_id) -> EMailMailboxCache&;
  /// Where the disk tier is kept from now on.
  static void SetStore(EMailMailboxCacheStore store);
  static void SetLimits(Limits limits);
  /// Everything kept about @p account_id, in memory and on disk.
  static void ForgetAccount(const QString& account_id);
  /// Every answer of every account, in memory and on disk: a key was
  /// imported, deleted or changed, or the key database switched, and what was
  /// found with the old keyring may no longer be true.
  static void KeyringChanged();
  /// Forgets every account in memory and drops the store and the limits;
  /// for tests.
  static void ResetAll();

  /// Whether an answer of @p state goes to the disk, or to memory only.
  static auto KeptOnDisk(EMailRowCheck::State state) -> bool;
  static auto KeptInMemory(EMailRowCheck::State state) -> bool;

  /// What was found about @p row before, when it is the same message at the
  /// same @p place: a key the server's numbers alone make, never anything the
  /// message says. An empty @p place has no answer.
  auto Answer(const QString& place, const EMailMessageSummary& row)
      -> std::optional<EMailRowCheck>;
  /// Keeps @p check about @p row at @p place, in the tier its state belongs
  /// to. A state worth keeping nowhere changes nothing.
  void PutAnswer(const QString& place, const EMailMessageSummary& row,
                 const EMailRowCheck& check);
  /// Forgets what is known about the keys the message at @p place names, to
  /// ask again.
  void DropKeyAnswer(const QString& place);
  void ForgetKeyAnswers();

  [[nodiscard]] auto Folders() -> QList<EMailFolderInfo>;
  [[nodiscard]] auto Unseen() -> QHash<QString, int>;
  void PutFolders(const QList<EMailFolderInfo>& folders);
  void PutUnseen(const QString& folder, int unseen);
  /// How far @p folder was read, as EMailEncodeVisitMark() wrote it.
  [[nodiscard]] auto VisitMark(const QString& folder) -> QString;
  void PutVisitMark(const QString& folder, const QString& mark);
  /// Whether any visit mark is kept: an account that has none may still have
  /// them in the settings an older build wrote.
  [[nodiscard]] auto HasVisitMarks() -> bool;

  /// The page kept of @p folder: this run's, else the disk's.
  [[nodiscard]] auto Page(const QString& folder)
      -> std::optional<EMailCachedPage>;
  /// Keeps @p page of @p folder for this run; on disk as well when @p start,
  /// the folder the Mailbox opens on, and the page is its newest.
  void PutPage(const QString& folder, EMailCachedPage page, bool start);
  /// Forgets the page of @p folder, here and on disk.
  void DropPage(const QString& folder);

  /// Writes what changed to the store.
  void Save();
  [[nodiscard]] auto Dirty() const -> bool;

 private:
  explicit EMailMailboxCache(QString account_id);

  /// What a message looked like when an answer was found about it.
  struct Facts {
    qint64 size{0};
    qint64 date{0};
    QString from;
    qint64 signature_size{0};
    auto operator==(const Facts& o) const -> bool {
      return size == o.size && date == o.date && from == o.from &&
             signature_size == o.signature_size;
    }
    auto operator!=(const Facts& o) const -> bool { return !(*this == o); }
  };
  struct Entry {
    EMailRowCheck check;
    Facts facts;
    qint64 used{0};  ///< seconds since the epoch
  };
  struct Bucket {
    bool loaded{false};
    bool dirty{false};
    QHash<QString, Entry> entries;
  };
  struct FolderData {
    bool loaded{false};
    bool dirty{false};
    QList<EMailFolderInfo> folders;
    QHash<QString, int> unseen;
    QHash<QString, QString> visits;
  };
  struct StartPage {
    bool loaded{false};
    bool dirty{false};
    QString folder;
    std::optional<EMailCachedPage> page;
    /// What the store holds, so the same page is not written twice.
    QString stored;
  };

  static auto facts_of(const EMailMessageSummary& row) -> Facts;
  /// The key of @p name under this account.
  [[nodiscard]] auto key(const QString& name) const -> QString;
  [[nodiscard]] auto bucket_key(int index) const -> QString;
  auto bucket(int index) -> Bucket&;
  auto folder_data() -> FolderData&;
  auto start_page() -> StartPage&;
  /// Drops the least recently used past @p cap, a tenth at a time, never
  /// @p keep.
  static void trim(QHash<QString, Entry>& entries, int cap,
                   const QString& keep);
  void clear_all();
  /// Every verdict and key answer, here and, at the next Save(), on disk.
  void forget_answers();

  QString account_id_;
  QString prefix_;
  std::array<Bucket, kVerdictBuckets> buckets_;
  QHash<QString, Entry> key_answers_;
  FolderData folders_;
  QHash<QString, EMailCachedPage> pages_;
  /// Most recently kept last.
  QStringList page_order_;
  StartPage start_;
};

/// @p page as the disk keeps it, and back; a value it cannot read is nullopt.
auto EMailCachedPageToJson(const EMailCachedPage& page) -> QJsonObject;
auto EMailCachedPageFromJson(const QJsonObject& json)
    -> std::optional<EMailCachedPage>;
