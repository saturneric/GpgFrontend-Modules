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

#include <QByteArray>
#include <QDateTime>
#include <QList>
#include <QMetaType>
#include <QObject>
#include <QString>
#include <optional>
#include <string>

#include "EMailAccountModel.h"
#include "EMailCancelToken.h"
#include "EMailModel.h"
#include "EMailNetError.h"
#include "EMailSearchQuery.h"
#include "EMailSecret.h"

/**
 * @brief One folder, as far as a picker needs to know.
 */
struct EMailFolderInfo {
  QString path;          ///< server path, the handle for everything else
  QString display_name;  ///< last component, for showing
  bool selectable{true};
  bool is_sent{false};  ///< advertised \Sent via RFC 6154 SPECIAL-USE
  bool is_inbox{false};
  bool is_drafts{false};  ///< advertised \Drafts via SPECIAL-USE
  bool is_trash{false};   ///< advertised \Trash via SPECIAL-USE
  bool is_archive{false};  ///< advertised \Archive via SPECIAL-USE
};
Q_DECLARE_METATYPE(EMailFolderInfo)

/**
 * @brief What a folder looked like, in the terms IMAP can compare cheaply.
 *
 * Read with STATUS, which needs no folder open and fetches no envelope, so
 * asking "has anything changed here" costs one round trip rather than a page
 * of headers.
 *
 * @ref uid_validity is the one that matters most: when a server changes it,
 * every UID previously handed out for that mailbox means something else, so a
 * cache keyed on those UIDs is not stale but WRONG, and must be dropped whole
 * rather than merged.
 */
struct EMailFolderValidators {
  /// Whether the server answered at all. A false here is not an error the user
  /// needs to see: it simply means nothing can be reused and the listing is
  /// fetched the ordinary way.
  bool known{false};

  quint32 uid_validity{0};
  quint32 uid_next{0};       ///< rises when mail arrives
  quint64 message_count{0};  ///< falls when mail is expunged
  /// Messages without \Seen. Moves when mail is read or marked unread in
  /// another client, which the rows show: without CONDSTORE it is the only
  /// field that sees that.
  quint64 unseen{0};

  /// Rises on any change INCLUDING a flag change, so it also catches a
  /// message flagged in another client. Only servers advertising CONDSTORE
  /// report it; 0 means "not offered", and is then left out of the comparison
  /// rather than treated as a change.
  quint64 highest_mod_seq{0};

  /// Every field above agreeing is what makes a cached listing reusable.
  [[nodiscard]] auto SameAs(const EMailFolderValidators& other) const -> bool {
    if (!known || !other.known) return false;
    if (uid_validity != other.uid_validity) return false;
    if (uid_next != other.uid_next) return false;
    if (message_count != other.message_count) return false;
    if (unseen != other.unseen) return false;
    // Compared only when both sides have it; a server that stopped offering
    // CONDSTORE must not invalidate everything it ever cached.
    if (highest_mod_seq != 0 && other.highest_mod_seq != 0 &&
        highest_mod_seq != other.highest_mod_seq) {
      return false;
    }
    return true;
  }
};
Q_DECLARE_METATYPE(EMailFolderValidators)

/**
 * @brief @p text as the body of an IMAP quoted string, or nothing at all.
 *
 * vmime writes a search keyword between two quote characters and does nothing
 * else with it (IMAPSearchAttributes.cpp) -- it neither escapes nor rejects.
 * A quote in the text therefore ends the string early and what follows is read
 * as more of the command; a CRLF ends the command outright and what follows
 * becomes a new one.
 *
 * That is not only about text the user typed. Send-and-confirm looks a message
 * up by its Message-ID, and on the byte-preserving path that value is read out
 * of a message loaded from elsewhere, so it is chosen by whoever wrote it.
 *
 * Non-ASCII is refused rather than escaped unless @p utf8: 8-bit bytes are
 * only meaningful in a SEARCH that names CHARSET UTF-8, so only a search may
 * ask for them, and only when it does name it.
 *
 * @return the escaped body, or nullopt when it cannot be sent safely
 */
auto ImapQuotable(const QString& text, bool utf8 = false)
    -> std::optional<std::string>;

/**
 * @brief One row of the message list.
 *
 * Everything here comes from an envelope fetch, the FLAGS and BODYSTRUCTURE
 * beside it and a few named header fields. There is deliberately no body: the
 * structure names the parts and their sizes without downloading any of them.
 */
struct EMailMessageSummary {
  /// The message's IMAP UID: its IDENTITY, stable for the life of the mailbox.
  ///
  /// This is what a fetch addresses. It used to be overwritten with the
  /// sequence number, which is a POSITION and changes whenever anything is
  /// expunged -- so a message deleted by another client while this list was on
  /// screen renumbered everything after it, and clicking a row downloaded a
  /// different message than the one it named.
  quint64 uid{0};

  /// The message's position in the folder at the moment it was listed.
  ///
  /// A cursor, and only that: it is what the next page is asked to come
  /// before, because a UID range cannot express "the newest N before this
  /// one" without enumerating every UID below it. It is NEVER used to address
  /// a message -- if it has gone stale, a page boundary shifts and a row may
  /// repeat or be missed, which is a listing annoyance rather than the wrong
  /// message being opened.
  quint64 seq{0};

  /// The folder the row was listed from. Filled in by the Mailbox session:
  /// a search of every folder puts rows of many folders side by side.
  QString folder;

  QString message_id;
  QString subject;
  QString from;
  QStringList to;  ///< "Name <address>" each
  QStringList cc;
  QDateTime date;
  qint64 size{0};

  /// The thread this message answers: In-Reply-To, and the References chain
  /// oldest first, each a Message-ID without brackets.
  QString in_reply_to;
  QStringList references;

  /// The BODYSTRUCTURE, flattened in document order, and what it says.
  QList<EMailPartInfo> parts;
  EMailListedStructure structure;

  /// The server's flags as they were when the row was listed. Only ever
  /// written by an explicit EMailImapWorker::SetFlags; listing and fetching
  /// leave them as they found them.
  bool seen{false};
  bool flagged{false};
  bool answered{false};

  /// What the top-level Content-Type claims, or else a PGP/MIME part nested
  /// below it. A hint for the row marker only; see EMailListedProtection.
  EMailListedProtection protection{EMailListedProtection::kNONE};

  /// Whether the message is larger than this application will open. Decided
  /// from the listed size, so an oversized message is refused without ever
  /// being downloaded.
  [[nodiscard]] auto TooLarge() const -> bool {
    return size > kMailMaxMessageSize;
  }
};
Q_DECLARE_METATYPE(EMailMessageSummary)

/**
 * @brief A page of message rows, and whether there are more behind it.
 */
struct EMailMessagePage {
  QList<EMailMessageSummary> rows;
  /// Rows still available further back, ignoring the session cap.
  int remaining{0};
  /// True when the session cap stopped the load rather than the mailbox
  /// running out. The picker says so and asks the user to search.
  bool capped{false};

  /// What the folder looked like as these rows were read, so a later visit can
  /// ask whether it still looks that way. Captured here rather than by a
  /// separate STATUS because the folder is already open at this point.
  EMailFolderValidators validators;
};
Q_DECLARE_METATYPE(EMailMessagePage)

/**
 * @brief The flags a user may change from a mailbox. Nothing else.
 *
 * Deliberately not vmime's bit set: \Deleted cannot be expressed here, so no
 * caller can ever ask this worker to mark a message for removal.
 */
enum class EMailFlag : uint8_t {
  kSEEN,      ///< \Seen: read
  kFLAGGED,   ///< \Flagged: marked for attention
  kANSWERED,  ///< \Answered: replied to, set once a reply has been sent
};
Q_DECLARE_METATYPE(EMailFlag)

/**
 * @brief Where a draft was saved, and what became of the one it replaces.
 */
struct EMailDraftSaved {
  /// What happened to the earlier draft the save was asked to replace.
  enum class Replaced : uint8_t {
    kNONE,            ///< there was none
    kREMOVED,         ///< deleted and expunged, that message alone
    kMARKED_DELETED,  ///< marked \Deleted: the server cannot expunge one
                      ///< message alone (no UIDPLUS), so it is left for the
                      ///< user's mail program to tidy up
    kKEPT,            ///< left as it was: the folder's UIDVALIDITY changed,
                      ///< so its UID may name another message now, or
                      ///< removing it failed
  };

  QString folder;
  /// 0 when the server did not say and the message could not be found.
  quint64 uid{0};
  quint32 uid_validity{0};
  Replaced replaced{Replaced::kNONE};
};
Q_DECLARE_METATYPE(EMailDraftSaved)
Q_DECLARE_METATYPE(EMailDraftSaved::Replaced)

/**
 * @brief What became of the attempt to put a sent message in Sent.
 *
 * Five answers rather than a bool, because "we could not check" and "it is not
 * there" are different facts, and because a copy the SERVER filed and a copy
 * WE filed are both fine but not the same event. None of these says anything
 * about whether the message was sent: that was settled over SMTP before any
 * of this ran, and nothing here may cast doubt on it.
 */
enum class MailSentSaveOutcome : uint8_t {
  kALREADY_THERE,     ///< the server had filed a copy itself; nothing appended
  kSAVED,             ///< appended by us, and found afterwards
  kSAVED_UNVERIFIED,  ///< appended, and we cannot prove it: no Message-ID,
                      ///< or the session failed after the append
  kUNRESOLVED,        ///< no Sent folder could be identified
  kFAILED,            ///< the append itself failed; see the error
};
Q_DECLARE_METATYPE(MailSentSaveOutcome)

/**
 * @brief Owns an IMAP session, on its own thread.
 *
 * The only file besides the SMTP worker that includes vmime's networking. It
 * exists on a dedicated thread and every vmime object it owns is created
 * inside one of its slots, so the whole graph has a single thread's affinity
 * from birth -- which matters because none of it is thread-safe and an
 * IMAP connection is a stateful, strictly sequential thing.
 *
 * Commands in, values out. No vmime type ever crosses a signal.
 *
 * Four behaviours here are invariants rather than options, and must stay that
 * way: listing and fetching open folders read-only, fetches use PEEK, nothing
 * about a mailbox is persisted, and nothing is deleted, moved or expunged
 * but what the writes below name.
 *
 * These operations write, each scoped to what the user asked for and
 * nothing more: SaveToSentFolder files a copy of a message just sent;
 * SetFlags changes \Seen, \Flagged or \Answered on the messages named;
 * SaveDraft puts a draft in the Drafts folder; and SaveDraft and RemoveDraft
 * delete ONE draft, the one the caller's own tab saved earlier, by its UID
 * and only under the UIDVALIDITY it was saved under; MoveMessages moves the
 * messages the user named to Trash or Archive. Those are the exceptions to
 * "nothing is deleted": what leaves a folder is expunged with UID EXPUNGE
 * (RFC 4315), which removes those messages alone, or moved with UID MOVE
 * (RFC 6851), and never with EXPUNGE or CLOSE, which would remove every
 * message anyone had marked \Deleted. All of
 * them open their folder read-write on a handle that is never cached, so
 * whatever reads next opens its own, read-only, as it always did.
 */
class EMailImapWorker : public QObject {
  Q_OBJECT

 public:
  explicit EMailImapWorker(QObject* parent = nullptr);
  ~EMailImapWorker() override;

 public slots:
  /**
   * @brief Open a session. @p password is wiped by this call.
   *
   * Emits SignalConnected or SignalFailed.
   */
  void Connect(quint64 seq, const MailAccountConfig& account,
               EMailSecretPtr password);

  /// List every selectable folder. Emits SignalFolders or SignalFailed.
  void ListFolders(quint64 seq);

  /**
   * @brief Fetch one page of the newest messages in @p folder.
   *
   * @param before_seq page backwards from this SEQUENCE number, or 0 for the
   *   newest page. A cursor into a list that can change under it; see
   *   EMailMessageSummary::seq.
   * @param page_size rows to fetch; clamped
   * @param retained how many rows the picker already holds, for the cap
   */
  void ListMessages(quint64 seq, const QString& folder, quint64 before_seq,
                    int page_size, int retained);

  /**
   * @brief Search @p folder, bounded the same way a listing is.
   *
   * The query is constrained server-side, with CHARSET UTF-8 when a term needs
   * it; an over-large match set is truncated and reported as narrowed rather
   * than silently trimmed. `has:attachment`, which IMAP cannot express, is
   * applied to the rows fetched.
   */
  void SearchMessages(quint64 seq, const QString& folder,
                      const EMailSearchQuery& query, int page_size);

  /**
   * @brief Report @p folder's STATUS, for deciding whether a cache still holds.
   *
   * Never fails loudly: a server that will not answer, or a folder that has
   * gone, emits an EMailFolderValidators with `known` false, which the caller
   * reads as "fetch it the ordinary way". Asking whether a shortcut is
   * available must not be able to break the path that does not take it.
   */
  void FolderStatus(quint64 seq, const QString& folder);

  /// Fetch one complete message, byte-exact and without setting \Seen.
  /// A nonzero @p uid_validity is the one @p uid was read under: when the
  /// folder has been re-created since, nothing is fetched (see FolderChanged).
  void FetchMessage(quint64 seq, const QString& folder, quint64 uid,
                    quint32 uid_validity = 0);

  /**
   * @brief Fetch at most @p length octets of one part, from @p offset.
   *
   * Read-only and with PEEK, like FetchMessage. @p section is an IMAP section
   * from EMailPartInfo: what comes back is that part's own MIME header, which
   * names its transfer encoding, then its body, and the range counts across
   * both. Empty @p section is the whole message, header first -- whose head
   * is how a header is read without the body. @p length is capped at
   * kMailMaxPartFetch. @p uid_validity as for FetchMessage. Emits
   * SignalPartFetched or SignalFailed.
   */
  void FetchPart(quint64 seq, const QString& folder, quint64 uid,
                 const QString& section, qint64 offset, qint64 length,
                 quint32 uid_validity = 0);

  /**
   * @brief Look for @p message_id in the account's Sent folder.
   *
   * Used only by Send & Confirm. Emits SignalSentLookup.
   */
  void FindInSentFolder(quint64 seq, const QString& message_id);

  /**
   * @brief Put a just-sent message in the account's Sent folder.
   *
   * One of the writes listed in the class comment, each an exception to the
   * read-only invariant. It runs after the message has already been accepted
   * over SMTP, so nothing it does or fails to do changes whether the message
   * was sent.
   *
   * Checks before it writes: a server that filed its own copy -- Gmail does,
   * most do not -- must not end up with two. That check needs a Message-ID, so
   * a message carrying none is appended without one and reported as
   * kSAVED_UNVERIFIED rather than silently risking a duplicate quietly.
   *
   * @p eml is appended byte for byte, through the stream overload, so a
   * signature over those octets survives being filed.
   *
   * Emits SignalSentSaved.
   */
  void SaveToSentFolder(quint64 seq, const QString& message_id,
                        const QByteArray& eml);

  /**
   * @brief Set or clear one flag on the messages @p uids in @p folder.
   *
   * The only way this worker ever changes a message, and only in the ways
   * EMailFlag can name. Opens the folder read-write for this call alone and
   * closes it without expunging.
   *
   * UIDs that no longer exist are not an error: IMAP ignores them, and a
   * message deleted by another client since it was listed simply has nothing
   * left to mark.
   *
   * When @p uid_validity is not 0 and the folder's is another, nothing is
   * changed: SignalFlagsSet reports no UIDs.
   *
   * Emits SignalFlagsSet or SignalFailed.
   */
  void SetFlags(quint64 seq, const QString& folder, const QList<quint64>& uids,
                EMailFlag flag, bool on, quint32 uid_validity = 0);

  /**
   * @brief Marks every message in @p folder read, in one STORE of 1:*.
   *
   * \Seen and nothing else, as SetFlags writes it; for a folder the user
   * has caught up with. When @p uid_validity is not 0 and the folder's is
   * another, nothing is changed.
   *
   * Emits SignalFlagsSet, naming no UIDs, or SignalFailed.
   */
  void MarkFolderSeen(quint64 seq, const QString& folder,
                      quint32 uid_validity = 0);

  /**
   * @brief Puts @p eml in the account's Drafts folder, \Draft and \Seen.
   *
   * When @p replace_uid is set, the draft saved before it under that UID in
   * @p replace_folder is deleted afterwards, as RemoveDraft would, so the
   * folder holds one copy of the draft rather than one per save.
   *
   * Emits SignalDraftSaved or SignalFailed.
   */
  void SaveDraft(quint64 seq, const QByteArray& eml, const QString& message_id,
                 const QString& replace_folder, quint64 replace_uid,
                 quint32 replace_uid_validity);

  /**
   * @brief Deletes the one draft @p uid in @p folder, as saved under
   *        @p uid_validity; for a draft that has just been sent.
   *
   * Emits SignalDraftRemoved or SignalFailed.
   */
  void RemoveDraft(quint64 seq, const QString& folder, quint64 uid,
                   quint32 uid_validity);

  /**
   * @brief Moves @p uids of @p folder to @p target, as the server's MOVE
   *        does, or by COPY, \Deleted and UID EXPUNGE of exactly those
   *        messages.
   *
   * For the account's own Trash or Archive. A server with neither MOVE nor
   * UIDPLUS is not asked: expunging there would remove every message anyone
   * has marked \Deleted. When @p uid_validity is not 0 and the folder's is
   * another, nothing is moved.
   *
   * Emits SignalMoved, naming the UIDs moved, or SignalFailed.
   */
  void MoveMessages(quint64 seq, const QString& folder,
                    const QList<quint64>& uids, const QString& target,
                    quint32 uid_validity);

  /// Close the session and release every vmime object, on this thread.
  void Disconnect();

 signals:
  void SignalConnected(quint64 seq);
  void SignalFolders(quint64 seq, const QList<EMailFolderInfo>& folders);
  void SignalMessages(quint64 seq, const EMailMessagePage& page);
  void SignalMessageFetched(quint64 seq, const QByteArray& raw_eml);
  /// What FetchPart read, possibly less than asked for: a part may be shorter.
  void SignalPartFetched(quint64 seq, const QByteArray& bytes);
  void SignalFolderStatus(quint64 seq, const QString& folder,
                          const EMailFolderValidators& validators);

  /**
   * @brief How much of a message body has arrived.
   *
   * Emitted only while fetching one message, which is the one operation here
   * whose length is known in advance: the listing already reported the size.
   * Everything else IMAP does reports completion and nothing in between, so
   * this is deliberately not a general progress channel.
   *
   * @param total may be 0 if the server never said, in which case the caller
   *   should fall back to an indeterminate indicator rather than inventing a
   *   denominator.
   */
  void SignalFetchProgress(quint64 seq, qint64 current, qint64 total);

  /**
   * @brief Result of a Sent-folder lookup.
   *
   * @param found whether a copy carrying the Message-ID was there
   * @param folder the folder that was searched, empty when none was resolved
   * @param resolved whether a Sent folder could be identified at all --
   *                 which is a different answer from "not found"
   */
  void SignalSentLookup(quint64 seq, bool resolved, bool found,
                        const QString& folder);

  /**
   * @brief Result of filing a copy in Sent.
   *
   * @param folder the folder written to, empty when none was resolved
   * @param error meaningful only for MailSentSaveOutcome::kFAILED
   */
  void SignalSentSaved(quint64 seq, MailSentSaveOutcome outcome,
                       const QString& folder, const MailError& error);

  /// The flag change the server accepted, echoing what was asked.
  void SignalFlagsSet(quint64 seq, const QString& folder,
                      const QList<quint64>& uids, EMailFlag flag, bool on);

  void SignalFailed(quint64 seq, const MailError& error);
  void SignalDraftSaved(quint64 seq, const EMailDraftSaved& saved);
  void SignalDraftRemoved(quint64 seq, EMailDraftSaved::Replaced how);
  /// The messages moved to @p target; none when the folder had changed.
  void SignalMoved(quint64 seq, const QString& folder,
                   const QList<quint64>& uids, const QString& target);

 public:
  /// The token that stops whatever is running. Held by the controller, set
  /// from the GUI thread while this worker is blocked.
  [[nodiscard]] auto Token() const -> EMailCancelTokenPtr { return token_; }

 private:
  /// SetFlags and MarkFolderSeen: @p uids, or every message when
  /// @p whole_folder.
  void write_flags(quint64 seq, const QString& folder_path,
                   const QList<quint64>& uids, bool whole_folder,
                   EMailFlag flag, bool on, quint32 uid_validity);
  /**
   * @brief Open a folder so it can be written to, once.
   *
   * The deliberate exception to the read-only rule below, and scoped to it:
   * called only to APPEND (SaveToSentFolder, SaveDraft), never cached, and
   * the folder it returns is closed -- without expunging -- as soon as the
   * write is done. Flags, moves and deletions are written on the store's own
   * connection instead, which costs no login. Nothing else may use it.
   *
   * Releases the cached read-only folder first -- vmime refuses to open a path
   * that another live folder object already holds.
   */
  auto OpenFolderForWrite(const QString& path)
      -> vmime::shared_ptr<vmime::net::folder>;

  /// The Drafts folder: the one advertised \Drafts, else one named Drafts.
  auto ResolveDraftsFolder() -> QString;

  /// Deletes the draft @p uid of @p path; see EMailDraftSaved::Replaced.
  auto delete_draft(const QString& path, quint64 uid, quint32 uid_validity)
      -> EMailDraftSaved::Replaced;

  /**
   * @brief Open a folder for reading and nothing else.
   *
   * Read-only is not a preference: a folder opened this way cannot have its
   * flags written even by a bug, so the "importing never marks a message read"
   * rule is enforced by the server rather than by our own care.
   *
   * Reuses the currently open folder when the path matches, because reopening
   * costs a round trip per page.
   */
  auto OpenFolderReadOnly(const QString& path)
      -> vmime::shared_ptr<vmime::net::folder>;

  /**
   * @brief Lets go of the cached read-only folder, and its connection.
   *
   * After a request on it failed, a cancel above all, its connection may be
   * in the middle of a response: the next request opens the folder afresh.
   */
  void forget_folder();

  /**
   * @brief Answers @p seq with @p error, after a request on the connection.
   *
   * When the connection did not survive the failure it is closed here and the
   * error replaced by MailConnectionLostError(): asking a dead store again
   * only fails differently, and used to read as our own bug.
   */
  void fail(quint64 seq, MailError error);

  /// What @p e means at @p stage, told apart from a stop the user asked for.
  [[nodiscard]] auto classify(const vmime::exception& e, MailStage stage) const
      -> MailError;

  /// Whether the connection is unusable after a request failed with @p error.
  [[nodiscard]] auto connection_gone(const MailError& error) const -> bool;

  /**
   * @brief Work out which folder holds sent mail.
   *
   * In order: the account's explicit override, then a folder the server
   * advertises as \Sent through RFC 6154 SPECIAL-USE. There is deliberately
   * no third step guessing at the name "Sent" -- a wrong guess would report a
   * copy that is not there, or miss one that is.
   *
   * @return the folder path, or empty when it could not be determined
   */
  auto ResolveSentFolder() -> QString;

  /// Lists every folder once per connection, for the Sent and Drafts lookups.
  /// False when there is no connection or the LIST failed.
  auto fill_folder_cache() -> bool;

  struct Impl;
  Impl* impl_;
  EMailCancelTokenPtr token_;
};

/**
 * @brief Stop a mail worker thread, or let it go.
 *
 * The one stop sequence every mail window uses. Asks the thread's event loop
 * to quit (a thread without one is unaffected), then waits a bounded time.
 * Deliberately never terminate(): killing a thread inside OpenSSL or
 * getaddrinfo corrupts process state. A thread that does not come back is
 * detached -- unparented so no owner's destructor reaches ~QThread on a
 * running thread, which is fatal -- and deletes itself if it ever finishes.
 *
 * Cancel the worker's token first: that is what unblocks a socket call, and
 * quit() alone only reaches an event loop the thread may not be in.
 *
 * @param what names the thread in the log if it has to be left running
 */
void StopMailWorkerThread(QThread* thread, const char* what);
