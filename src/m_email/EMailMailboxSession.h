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
#include <QList>
#include <QObject>
#include <QSet>
#include <QString>
#include <functional>

#include "EMailAccountModel.h"
#include "EMailImapWorker.h"
#include "EMailMailboxCache.h"
#include "EMailSearchQuery.h"
#include "EMailTabRegistry.h"

class QThread;
class QTimer;

/**
 * @brief Puts @p folders in the order the folder list shows them.
 *
 * The Inbox, then Drafts, Sent, Archive and Trash, then the rest by path,
 * ignoring case. Servers list folders in no particular order, and one that
 * changes between visits makes every folder hard to find.
 */
void EMailSortFolders(QList<EMailFolderInfo>& folders);

/**
 * @brief How the Mailbox's background checks read what they fetch.
 *
 * Given by the session's owner, so the session moves bytes and decides what
 * to fetch while the keyring and the engine stay outside it.
 */
struct EMailMessageChecker {
  /// The keys a detached signature names, as the keyring knows them. Called
  /// on a pool thread.
  std::function<QList<EMailEncRecipient>(const QByteArray&)> signers;
  /// The keys the head of a ciphertext is encrypted to. Called on a pool
  /// thread.
  std::function<QList<EMailEncRecipient>(const QByteArray&)> recipients;
  /// Verifies a whole message and calls @p done, on the session's thread,
  /// with the verdict. May work elsewhere in between.
  std::function<void(const QByteArray& raw,
                     std::function<void(const EMailRowCheck&)> done)>
      verify;
};

/**
 * @brief One account's mailbox as the Mailbox shows it: no widgets.
 *
 * Owns one IMAP worker on a thread of its own for as long as it lives, and
 * holds what is on screen: the folders, the folder being read, one page of
 * envelopes and where that page sits. Message bytes are never kept here; a
 * fetch hands them over and forgets them.
 *
 * Requests of different kinds do not supersede each other. A listing, a
 * download, a flag write and a check for new mail each carry their own
 * sequence number, so reading a message while its folder reloads does not
 * throw either answer away. A newer request of the SAME kind does: its older
 * answer would describe something no longer asked about.
 *
 * What it writes to the server is \Seen and \Flagged, through
 * EMailImapWorker::SetFlags; the moves the user asks for, through
 * EMailImapWorker::MoveMessages; deletions for good from the Trash, through
 * EMailImapWorker::DeleteMessages; and the folders the user creates, renames
 * or deletes; nothing else.
 *
 * A search may cover every folder of the account. Its rows come from many
 * folders, and their UIDs may repeat, so the session numbers them itself:
 * a row's `uid` is then the session's id for it, and RefOf() names the
 * message. Every call taking a uid takes these ids alike.
 *
 * With a checker set, it also finds out in the background what the listed
 * signed and encrypted messages are: one small request at a time, and only
 * while nothing the user asked for is waiting. A signature part is read
 * first; the message itself is downloaded and verified only when the key
 * that signed it is in the keyring. No key is ever looked up anywhere else.
 *
 * What it found, and the pages and folders it listed, go to the account's
 * EMailMailboxCache: opening the account again shows the last folders and
 * rows before the server has answered, and a message verified once is not
 * downloaded to be verified again.
 */
class EMailMailboxSession : public QObject {
  Q_OBJECT

 public:
  explicit EMailMailboxSession(QObject* parent = nullptr);
  ~EMailMailboxSession() override;

  /**
   * @brief Connects to @p account and opens @p folder, or its inbox.
   *
   * Whatever was open is forgotten first. @p password is used for this
   * connection and not kept. The folders and the page the cache holds are
   * shown at once, provisional, until the server has answered.
   */
  void Open(const MailAccountConfig& account, EMailSecretPtr password,
            const QString& folder = {});
  /**
   * @brief Connects again to the open account, at the open folder, after its
   * link was lost.
   *
   * The folders and rows on screen stay until the server answers. Another
   * account, or a search, is opened afresh as Open() would.
   */
  void Reconnect(const MailAccountConfig& account, EMailSecretPtr password);
  /// Disconnects and forgets the account, its folders and its rows. What is
  /// shown goes to the cache first.
  void Close();
  /// As Close(), for an account that was removed: nothing of it is written
  /// to the cache, whose entries went with the account.
  void Discard();

  [[nodiscard]] auto AccountId() const -> const QString& { return account_id_; }
  /// Whether the account is open and its connection still usable. False once
  /// a request reported the connection lost: only Open() brings it back.
  [[nodiscard]] auto Connected() const -> bool {
    return link_up_ && !folders_.isEmpty() && !link_lost_;
  }
  [[nodiscard]] auto Folders() const -> const QList<EMailFolderInfo>& {
    return folders_;
  }
  [[nodiscard]] auto Folder() const -> const QString& { return folder_; }
  /// The UIDVALIDITY the current folder's rows were read under; 0: unknown.
  [[nodiscard]] auto UidValidity() const -> quint32 {
    return validators_.uid_validity;
  }
  [[nodiscard]] auto Rows() const -> const QList<EMailMessageSummary>& {
    return rows_;
  }
  /// The row with @p uid on this page, or nullptr.
  [[nodiscard]] auto Row(quint64 uid) const -> const EMailMessageSummary*;
  /// Whether the rows are a cached page the server has not confirmed yet.
  [[nodiscard]] auto Provisional() const -> bool { return provisional_; }
  /// Whether the server has answered this connection yet. Before it has, the
  /// folders and rows on screen are the cache's.
  [[nodiscard]] auto LinkUp() const -> bool { return link_up_; }
  [[nodiscard]] auto Searching() const -> bool { return searching_; }
  /// The rows are a search of every folder; see the class comment.
  [[nodiscard]] auto SearchesAllFolders() const -> bool { return all_folders_; }
  /// Where the row @p uid is: its folder, its real UID and the folder's
  /// UIDVALIDITY (0: unknown).
  [[nodiscard]] auto RefOf(quint64 uid) const -> EMailMailboxRef;
  /// A search hit the cap; there are more matches than are shown.
  [[nodiscard]] auto SearchCapped() const -> bool { return capped_; }
  [[nodiscard]] auto PageIndex() const -> int { return page_index_; }
  /// Messages older than this page.
  [[nodiscard]] auto Remaining() const -> int { return remaining_; }
  [[nodiscard]] auto Busy() const -> bool { return listing_seq_ != 0; }

  void SelectFolder(const QString& path);
  /// Searches the folder, or every folder of the account when
  /// @p all_folders; an empty @p query goes back to the folder's listing.
  void Search(const QString& query, bool all_folders = false);
  void NextPage();
  void PreviousPage();
  /// Reads the newest page of the folder again, leaving a search.
  void Reload();
  /// Stops the listing in flight.
  void CancelListing();

  /**
   * @brief Asks the server, quietly, whether the folder has changed.
   *
   * One STATUS. When it has, the newest page is listed again without the
   * busy state, so the list does not blink; on a later page or during a
   * search nothing is listed, since the user is not looking at the newest
   * mail. Does nothing while a listing is in flight.
   *
   * Every few checks the other folders are counted again too, in the
   * background, so their unread counts do not go stale.
   */
  void CheckForNew();

  /**
   * @brief Downloads message @p uid of the current folder.
   *
   * Cancels a download still in flight. Bodies are peeked: this never marks
   * the message read.
   *
   * @return the request's number, which SignalFetched() repeats
   */
  auto Fetch(quint64 uid) -> quint64;

  /**
   * @brief Sets or clears @p flag on @p uids in the current folder.
   *
   * Only \Seen and \Flagged; any other flag is refused.
   *
   * The rows change at once; a write the server refuses puts them back and
   * says so through SignalFlagWriteFailed(). Rows already in the asked state
   * are not written.
   */
  void SetFlags(const QList<quint64>& uids, EMailFlag flag, bool on);

  /**
   * @brief Marks every message in @p folder read, on the server too.
   *
   * \Seen, written to the whole folder at once: what is listed of it shows
   * read at once, a refusal puts it back, and the folder is counted again.
   */
  void MarkFolderRead(const QString& folder);

  /**
   * @brief Moves @p uids of the folder listed to @p target, another folder of
   *        the account.
   *
   * Gone from the list at once; should the server refuse, the folder is
   * listed again. Both folders are counted again.
   *
   * @return false when nothing was asked: a move or deletion is on its way,
   *         or the list is a search of every folder
   */
  auto MoveMessages(const QList<quint64>& uids, const QString& target) -> bool;

  /// Whether messages listed now may be deleted for good: the folder is the
  /// account's Trash, read on this connection under a known UIDVALIDITY.
  [[nodiscard]] auto CanDeleteForever() const -> bool;
  /// The account's Trash, as the server names it; empty without one.
  [[nodiscard]] auto TrashFolder() const -> QString;

  /**
   * @brief Deletes @p uids of the Trash for good.
   *
   * Only while CanDeleteForever(). Gone from the list at once; should the
   * server refuse, the folder is listed again.
   *
   * @return false when nothing was asked
   */
  auto DeleteMessages(const QList<quint64>& uids) -> bool;

  /**
   * @brief Asks the server what emptying the Trash would delete.
   *
   * Answered by SignalReadyToEmpty() with the count; nothing is deleted
   * until EmptyCounted() names that answer, and then only those messages.
   *
   * @return false when nothing was asked
   */
  auto CountTrashForEmptying() -> bool;
  /// Deletes what the last SignalReadyToEmpty() counted, and nothing else.
  auto EmptyCounted() -> bool;
  /// Forgets what the last SignalReadyToEmpty() counted.
  void CancelEmpty();

  /// Whether a folder change may be asked now: connected, with no other on
  /// its way.
  [[nodiscard]] auto CanEditFolders() const -> bool;
  /**
   * @brief Creates the folder @p name inside @p parent (empty: at the top),
   *        then lists the folders again.
   *
   * @return false when nothing was asked: another folder change is on its
   *         way, or not connected
   */
  auto CreateFolder(const QString& parent, const QString& name) -> bool;
  /// Renames @p path to @p name in the same parent; see CreateFolder().
  auto RenameFolder(const QString& path, const QString& name) -> bool;
  /// Deletes @p path, should the server find it empty; see CreateFolder().
  auto DeleteFolder(const QString& path) -> bool;

  /// Where the page starts in the folder, counted from 1, and the total.
  [[nodiscard]] auto PageFirst() const -> int;
  [[nodiscard]] auto Total() const -> int;

  /// Starts the background checks; an empty checker stops them.
  void SetChecker(EMailMessageChecker checker);
  /// What is known about @p uid in the current folder.
  [[nodiscard]] auto CheckOf(quint64 uid) const -> EMailRowCheck;
  /// Records what was found out about @p uid some other way.
  void SetCheck(quint64 uid, const EMailRowCheck& check);
  /**
   * @brief Checks @p uids of the current folder before any other row.
   *
   * The user asked: a signed message is downloaded and verified even when it
   * is larger than a background check would download. A verdict already
   * found stands; what depends on the keys is asked again.
   */
  void CheckNow(const QList<quint64>& uids);
  /// Whether @p uid is waiting for, or in, a check CheckNow() asked for.
  [[nodiscard]] auto CheckQueued(quint64 uid) const -> bool;

  /// What the Mailbox calls @p folder: "Inbox", its display name, or its
  /// path.
  [[nodiscard]] static auto FolderNameOf(const EMailFolderInfo& folder)
      -> QString;
  /// FolderNameOf() the account's folder at @p path; the path when unknown.
  [[nodiscard]] auto FolderName(const QString& path) const -> QString;
  /// The folder at @p path named with every folder above it, "Archive/2025":
  /// where it is said without the folder tree beside it, a bare "2025" says
  /// nothing about where that is.
  [[nodiscard]] auto FolderPathName(const QString& path) const -> QString;

  /// Unread messages in @p folder, as the server last said; -1: not known.
  [[nodiscard]] auto UnseenOf(const QString& folder) const -> int;
  /// Asks the server again how many messages are unread in @p folder.
  void RecountFolder(const QString& folder);
  /**
   * @brief Forgets every answer that depends on which keys are here.
   *
   * For a key imported, deleted or a profile switched: a missing key may be
   * there now, and a message encrypted to nobody here may be readable.
   * Verdicts go as well: a key revoked or deleted makes a good signature no
   * longer one, so each is found again, downloading the message once more.
   */
  void RecheckKeys();
  /// Forgets what the cache holds about this account, then lists again.
  void ForgetCache();

 signals:
  /// A listing started or finished; @p what says which, for a status line.
  void SignalBusy(bool busy, const QString& what);
  void SignalFoldersChanged();
  /// The page was replaced: other rows, or the same rows confirmed.
  void SignalRowsChanged();
  /// Only the flags of @p uids changed; the rows stay where they are.
  void SignalRowsUpdated(const QList<quint64>& uids);
  void SignalFetched(quint64 request, quint64 uid, const QByteArray& raw);
  void SignalFetchProgress(quint64 request, qint64 current, qint64 total);
  void SignalFetchFailed(quint64 request, const MailError& error);
  /// Connecting or listing failed.
  void SignalFailed(const MailError& error);
  void SignalFlagWriteFailed(const MailError& error);
  /// @p count messages went to @p target.
  void SignalMoved(int count, const QString& target);
  void SignalMoveFailed(const MailError& error);
  /// @p count messages of @p folder were deleted for good.
  void SignalDeleted(int count, const QString& folder);
  void SignalDeleteFailed(const MailError& error);
  /// Emptying @p folder would delete @p count messages; see EmptyCounted().
  void SignalReadyToEmpty(const QString& folder, int count);
  /// A folder was created, renamed or deleted; @p note says which, for a
  /// status line.
  void SignalFolderEdited(const QString& note);
  /// The server renamed @p from, and every folder inside it, to @p to;
  /// emitted before SignalFolderEdited().
  void SignalFolderRenamed(const QString& from, const QString& to);
  void SignalFolderEditFailed(const MailError& error);
  /// UnseenOf() changed for some folder.
  void SignalFolderCountsChanged();
  /// A background check found @p check about @p uid in the current folder.
  void SignalRowChecked(quint64 uid, const EMailRowCheck& check);

 private:
  /// A flag write the server has not answered yet, and how to undo it.
  struct PendingFlags {
    QString folder;
    QList<quint64> uids;
    EMailFlag flag{EMailFlag::kSEEN};
    bool on{false};
    /// The whole folder, whose answer names no UIDs either way.
    bool whole_folder{false};
  };

  /// Where a row is, for a session id or a UID of the current folder.
  struct Place {
    QString folder;
    quint64 uid{0};
    quint32 uid_validity{0};
  };
  [[nodiscard]] auto place_of(quint64 uid) const -> Place;
  /// Back to rows of one folder: the session's ids name nothing any more.
  void leave_all_folders();
  /// Searches the next folder of a search of every folder, or finishes it.
  void search_next_folder();
  void finish_all_folders();

  void start_worker();
  void stop_worker();
  /// Stops the worker and forgets every request in flight, keeping what is
  /// shown: the account, its folders and rows.
  void forget_requests();
  auto next_seq() -> quint64 { return ++seq_; }
  /// Stops request @p seq on the worker, unless something asked before it is
  /// still waiting: the token would stop that too.
  void cancel_superseded(quint64 seq);
  /// Starts a listing request, superseding the one in flight.
  auto begin_listing(const QString& what, bool quiet = false) -> quint64;
  void end_listing();
  void request_page(bool reset, bool quiet = false);
  /// The account's cache; only while an account is open.
  auto cache() -> EMailMailboxCache& {
    return EMailMailboxCache::Of(account_id_);
  }
  /// Writes the cache a moment later, once a burst of changes is over.
  void save_cache_later();
  /// Keeps the page on screen in the cache.
  void remember_folder();
  /// Forgets the page kept of @p folder: it is out of date.
  void forget_page(const QString& folder);
  /// Shows @p page of folder_ provisional: drawn as the cache's until the
  /// server says whether it still holds.
  void show_cached_page(const EMailCachedPage& page);
  /// Shows the folders and the start folder's page the cache holds, before
  /// the server has answered.
  void seed_from_cache();
  /// Takes what the cache knows about the rows shown into checks_.
  void adopt_cached_answers();
  /// Sets @p folder's unread count; whether it changed.
  auto note_unseen(const QString& folder, int unseen) -> bool;
  /// Replaces the rows and their index by uid.
  void set_rows(QList<EMailMessageSummary> rows);
  void apply_flags(const QString& folder, const QList<quint64>& uids,
                   EMailFlag flag, bool on);

  void handle_connected(quint64 seq);
  void handle_folders(quint64 seq, const QList<EMailFolderInfo>& folders);
  void handle_status(quint64 seq, const QString& folder,
                     const EMailFolderValidators& validators);
  void handle_messages(quint64 seq, const EMailMessagePage& page);
  void handle_fetched(quint64 seq, const QByteArray& raw);
  void handle_fetch_progress(quint64 seq, qint64 current, qint64 total);
  void handle_flags_set(quint64 seq, const QString& folder,
                        const QList<quint64>& uids, EMailFlag flag, bool on);
  void handle_moved(quint64 seq, const QString& folder,
                    const QList<quint64>& uids, const QString& target);
  void handle_deleted(quint64 seq, const QString& folder,
                      const QList<quint64>& uids);
  void handle_folder_uids(quint64 seq, const QString& folder,
                          const QList<quint64>& uids, quint32 uid_validity);
  /// A folder change was answered: the folders are listed again, and
  /// @p open is the folder to show then (empty: the one shown, if it is
  /// still there).
  void finish_folder_edit(quint64 seq, const QString& note,
                          const QString& open);
  /// Lists the folders again, then opens @p open (empty: the folder shown,
  /// if it is still there).
  void relist_folders(const QString& open);
  /// Takes @p uids of the current folder off the list, as a move or a
  /// deletion does before the server has answered.
  auto take_rows(const QList<quint64>& uids) -> QList<quint64>;
  void handle_failed(quint64 seq, const MailError& error);
  void handle_part(quint64 seq, const QByteArray& bytes);
  /// What the part of the check on its way names: its recipients when
  /// @p ciphertext, else its signers.
  void handle_sniffed(bool ciphertext, const QList<EMailEncRecipient>& keys);

  /// What a background check is doing.
  enum class CheckStage : uint8_t {
    kSIGNATURE,   ///< reading the detached signature
    kMESSAGE,     ///< downloading the message to verify it
    kVERIFYING,   ///< the checker is verifying it
    kSNIFFING,    ///< the checker is reading the keys a part names
    kCIPHERTEXT,  ///< reading the head of the ciphertext
  };

  /// Names one message for the life of its UID: account, folder,
  /// UIDVALIDITY and UID.
  [[nodiscard]] auto check_key(quint64 uid) const -> QString;
  /// Whether nothing the user asked for is waiting, so a check may run.
  [[nodiscard]] auto idle_for_checks() const -> bool;
  /// Starts the next check, when one is due and nothing else is waiting.
  void pump_checks();
  void finish_check(const EMailRowCheck& check);
  /// Steps aside for a request of the user's: a download in progress is
  /// stopped and asked again later.
  void yield_check();

  EMailImapWorker* worker_{};
  QThread* thread_{};

  quint64 seq_{0};
  /// The listing in flight (connect, folders, STATUS, page, search); 0: none.
  quint64 listing_seq_{0};
  /// Whether that listing is a quiet one, started by CheckForNew().
  bool listing_quiet_{false};
  quint64 fetch_seq_{0};
  quint64 fetch_uid_{0};
  /// A STATUS asked by CheckForNew(); its answer may start a quiet listing.
  quint64 poll_seq_{0};
  /// Checks for new mail since the other folders were last counted.
  int polls_since_count_{0};
  /// The folders counted, as listed: those every few checks count again.
  QList<QString> counted_;
  QHash<quint64, PendingFlags> flag_writes_;

  EMailMessageChecker checker_;
  /// Every answer found, by check_key(); kept while the session lives.
  QHash<QString, EMailRowCheck> checks_;
  /// What CheckNow() asked for and has not been answered, by check_key().
  QSet<QString> forced_;
  /// The answers in checks_ taken from the cache, by check_key(): they hold
  /// only while the row still looks like the message they were found for.
  QSet<QString> adopted_;
  /// A search of every folder: the rows' places by id, and while it runs,
  /// what it asks, the folders left, what each found and their UIDVALIDITY.
  bool all_folders_{false};
  QHash<quint64, Place> places_;
  EMailSearchQuery all_query_;
  QStringList all_queue_;
  QString all_folder_;
  int all_total_{0};
  int all_failed_{0};
  bool all_capped_{false};
  MailError all_error_;
  QList<EMailMessageSummary> all_hits_;
  QHash<QString, quint32> all_validity_;

  /// Unread counts by folder, and the folders still to be counted.
  QHash<QString, int> unseen_;
  QList<QString> count_queue_;
  quint64 count_seq_{0};
  /// The move or deletion on its way, and where from. One at a time: each
  /// takes rows off the list before the server has answered.
  quint64 move_seq_{0};
  QString move_from_;
  /// That request deletes for good rather than moves.
  bool move_deletes_{false};
  /// What emptying the Trash was asked to count, and what it counted.
  quint64 empty_seq_{0};
  QString empty_folder_;
  QList<quint64> empty_uids_;
  quint32 empty_validity_{0};
  /// The folder change on its way; 0: none.
  quint64 folder_seq_{0};
  /// The background request on the wire; 0: none.
  quint64 check_seq_{0};
  quint64 check_uid_{0};
  QString check_key_;
  /// The row being checked, as it was listed: what its answer is kept by.
  EMailMessageSummary check_row_;
  CheckStage check_stage_{CheckStage::kSIGNATURE};
  /// Rises whenever answers in flight stop being wanted.
  quint64 check_generation_{0};

  QString account_id_;
  QString wanted_folder_;
  QList<EMailFolderInfo> folders_;
  QString folder_;
  QList<EMailMessageSummary> rows_;
  /// Where each row is in rows_, by its uid.
  QHash<quint64, int> row_index_;
  /// Where each page begins, as the position to page back from; index 0 is
  /// the newest page. IMAP pages backwards, so going back to a page means
  /// remembering where it started.
  QList<quint64> page_starts_{0};
  int page_index_{0};
  int remaining_{0};
  bool searching_{false};
  bool capped_{false};
  bool provisional_{false};
  /// A request reported the connection gone; see Connected().
  bool link_lost_{false};
  /// The server answered the current Connect. Reconnect() keeps the folders
  /// on screen before it does.
  bool link_up_{false};
  /// What the rows were read under; compared with a STATUS.
  EMailFolderValidators validators_;
  /// The rows came from the disk: older than this run, so a STATUS that
  /// cannot see flag changes does not confirm them.
  bool page_from_disk_{false};
  /// The folder the account opened on; its newest page is kept on disk.
  QString start_folder_;
  QTimer* save_timer_{};
};
