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

/**
 * @file The Mailbox's session, driving the real worker on its own thread
 * against the fake IMAP server, as the Mailbox does.
 *
 * What it checks is what the user would see go wrong: a flag shown before the
 * server took it and never put back, a message marked read because it was
 * downloaded, a folder listed again although nothing changed in it.
 */

#include <gtest/gtest.h>

#include <QCoreApplication>
#include <QElapsedTimer>
#include <QHash>
#include <QRegularExpression>
#include <QSet>
#include <QThread>
#include <algorithm>
#include <atomic>
#include <functional>
#include <memory>
#include <optional>

#include "EMailFakeImapServer.h"
#include "EMailMailboxCache.h"
#include "EMailMailboxSession.h"

namespace {

class ServerThread {
 public:
  explicit ServerThread(FakeImapServer* server) {
    server->moveToThread(&thread_);
    thread_.start();
  }
  ~ServerThread() {
    thread_.quit();
    thread_.wait(5000);
  }

 private:
  QThread thread_;
};

template <typename F>
auto WaitFor(F done, int ms = 5000) -> bool {
  QElapsedTimer timer;
  timer.start();
  while (!done() && timer.elapsed() < ms) {
    QCoreApplication::processEvents(QEventLoop::AllEvents, 20);
  }
  return done();
}

auto CountVerb(const QStringList& commands, const QString& verb) -> int {
  int n = 0;
  for (const auto& command : commands) {
    auto word = command.section(' ', 1, 1).toUpper();
    if (word == "UID") word = command.section(' ', 2, 2).toUpper();
    if (word == verb) ++n;
  }
  return n;
}

class EMailMailboxSessionTest : public ::testing::Test {
 protected:
  static void SetUpTestSuite() {
    // Queued across the worker's thread, as in the module.
    qRegisterMetaType<MailAccountConfig>("MailAccountConfig");
    qRegisterMetaType<EMailSecretPtr>("EMailSecretPtr");
    qRegisterMetaType<MailError>("MailError");
    qRegisterMetaType<EMailFolderInfo>("EMailFolderInfo");
    qRegisterMetaType<QList<EMailFolderInfo>>("QList<EMailFolderInfo>");
    qRegisterMetaType<EMailMessagePage>("EMailMessagePage");
    qRegisterMetaType<EMailFolderValidators>("EMailFolderValidators");
    qRegisterMetaType<EMailFlag>("EMailFlag");
    qRegisterMetaType<EMailSearchQuery>("EMailSearchQuery");
    qRegisterMetaType<QList<quint64>>("QList<quint64>");
  }

  void SetUp() override {
    // Every test is a fresh run with an empty disk: the cache is the
    // module's, and would carry one test's pages into the next.
    EMailMailboxCache::ResetAll();
    UseDisk();
    ASSERT_TRUE(server_.listen(QHostAddress::LocalHost, 0));
    running_ = std::make_unique<ServerThread>(&server_);
  }

  void TearDown() override {
    session_.reset();
    running_.reset();
    EMailMailboxCache::ResetAll();
  }

  /// The cache's disk is disk_.
  void UseDisk() {
    EMailMailboxCache::SetStore(
        {[this](const QString& key) { return disk_.value(key); },
         [this](const QString& key, const QString& value) {
           disk_.insert(key, value);
         },
         [this](const QString& key) { disk_.remove(key); }});
  }

  /// The application quits and starts again: what the session showed is
  /// saved as it goes, the memory is gone, the disk stays.
  void Restart() {
    session_.reset();
    EMailMailboxCache::ResetAll();
    UseDisk();
  }

  [[nodiscard]] auto Account() const -> MailAccountConfig {
    MailAccountConfig account;
    account.id = "test";
    account.address = "me@example.org";
    account.imap.enabled = true;
    account.imap.host = "127.0.0.1";
    account.imap.port = server_.serverPort();
    account.imap.tls = MailTlsMode::kNONE;
    account.imap.username = "user";
    return account;
  }

  /// Opens the account and waits for its first page.
  void Open() {
    session_ = std::make_unique<EMailMailboxSession>();
    QObject::connect(session_.get(), &EMailMailboxSession::SignalFailed,
                     session_.get(),
                     [this](const MailError& error) { failed_ = error; });
    session_->Open(Account(), EMailSecret::CopyFrom("password"));
    ASSERT_TRUE(WaitFor([this] {
      return !session_->Busy() && !session_->Rows().isEmpty();
    })) << failed_.title.toStdString();
  }

  /// Waits for the worker to finish everything asked of it so far: a
  /// listing asked now is answered only after them.
  void Settle() {
    session_->Reload();
    ASSERT_TRUE(WaitFor([this] { return !session_->Busy(); }));
  }

  /// Message 1 is signed, its signature in section 2; message 2 is plain.
  void ServeASignedMessage() {
    server_.search_uids = {1, 2};
    server_.body_structures.insert(
        1,
        R"((("text" "plain" ("charset" "utf-8") NIL NIL "7bit" 12 1 NIL NIL )"
        R"(NIL NIL)("application" "pgp-signature" NIL NIL NIL "7bit" 300 NIL )"
        R"(NIL NIL NIL) "signed" ("protocol" "application/pgp-signature") )"
        R"(NIL NIL NIL))");
    server_.parts.insert("2.MIME",
                         "Content-Type: application/pgp-signature\r\n\r\n");
    server_.parts.insert("2", "-----BEGIN PGP SIGNATURE-----\r\nabc\r\n");
  }

  /// A checker whose keyring holds the signing key when @p key_here, and
  /// whose engine says every signature is good.
  void Check(bool* key_here, int* verified) {
    EMailMessageChecker checker;
    checker.signers = [this, key_here](const QByteArray& signature) {
      EXPECT_TRUE(signature.startsWith("-----BEGIN PGP SIGNATURE-----"));
      EMailEncRecipient signer;
      signer.key_id = "0123456789ABCDEF";
      signer.key_found = *key_here;
      signer.uid = "Alice <alice@example.org>";
      // Counted last: a test that waits for the count may return at once,
      // and *key_here lives on its stack.
      ++sniffed_;
      return QList<EMailEncRecipient>{signer};
    };
    checker.recipients = [](const QByteArray&) {
      return QList<EMailEncRecipient>{};
    };
    checker.verify =
        [verified](const QByteArray&,
                   const std::function<void(const EMailRowCheck&)>& done) {
          ++*verified;
          done({EMailRowCheck::State::kGOOD, "Alice"});
        };
    session_->SetChecker(checker);
  }

  [[nodiscard]] auto StateOf(quint64 uid) const -> EMailRowCheck::State {
    return session_->CheckOf(uid).state;
  }

  FakeImapServer server_;
  std::unique_ptr<ServerThread> running_;
  std::unique_ptr<EMailMailboxSession> session_;
  MailError failed_;
  QHash<QString, QString> disk_;
  /// Signatures read for their keys; a pool thread counts them.
  std::atomic<int> sniffed_{0};
};

}  // namespace

TEST_F(EMailMailboxSessionTest, OpeningShowsTheInboxFirstAndItsMessages) {
  server_.search_uids = {1, 2, 3};
  server_.flags[2] = {"\\Seen"};
  server_.content_types[3] =
      "multipart/encrypted; protocol=\"application/pgp-encrypted\"; "
      "boundary=\"x\"";
  Open();

  ASSERT_FALSE(session_->Folders().isEmpty());
  EXPECT_TRUE(session_->Folders().front().is_inbox);
  EXPECT_EQ(session_->Folder(), "INBOX");
  ASSERT_EQ(session_->Rows().size(), 3);
  ASSERT_NE(session_->Row(2), nullptr);
  EXPECT_TRUE(session_->Row(2)->seen);
  EXPECT_FALSE(session_->Row(1)->seen);
  EXPECT_EQ(session_->Row(3)->protection, EMailListedProtection::kENCRYPTED);
  EXPECT_FALSE(session_->Provisional());
}

// Reading is a download, and a download is peeked: only the Mailbox's own
// explicit write may mark a message read.
TEST_F(EMailMailboxSessionTest, DownloadingAMessageDoesNotMarkItRead) {
  Open();
  QByteArray fetched;
  quint64 fetched_uid = 0;
  QObject::connect(session_.get(), &EMailMailboxSession::SignalFetched,
                   session_.get(),
                   [&](quint64, quint64 uid, const QByteArray& raw) {
                     fetched_uid = uid;
                     fetched = raw;
                   });

  const auto request = session_->Fetch(1);
  EXPECT_NE(request, 0U);
  ASSERT_TRUE(WaitFor([&] { return !fetched.isEmpty(); }));
  EXPECT_EQ(fetched, server_.message_body);
  EXPECT_EQ(fetched_uid, 1U);
  EXPECT_EQ(CountVerb(server_.Commands(), "STORE"), 0);
  EXPECT_FALSE(session_->Row(1)->seen);
}

TEST_F(EMailMailboxSessionTest, MarkingReadShowsAtOnceAndReachesTheServer) {
  server_.search_uids = {1, 2};
  Open();
  QList<quint64> updated;
  QObject::connect(session_.get(), &EMailMailboxSession::SignalRowsUpdated,
                   session_.get(),
                   [&](const QList<quint64>& uids) { updated += uids; });

  session_->SetFlags({2}, EMailFlag::kSEEN, true);
  EXPECT_TRUE(session_->Row(2)->seen) << "shown before the server answers";
  EXPECT_EQ(updated, QList<quint64>{2});

  ASSERT_TRUE(
      WaitFor([this] { return server_.flags.value(2).contains("\\Seen"); }));
  EXPECT_FALSE(server_.flags.value(1).contains("\\Seen"));

  Settle();
  EXPECT_TRUE(session_->Row(2)->seen) << "and still so when listed again";
}

TEST_F(EMailMailboxSessionTest, AFlagAlreadyAsAskedIsNotWrittenAgain) {
  server_.flags[1] = {"\\Flagged"};
  Open();

  session_->SetFlags({1}, EMailFlag::kFLAGGED, true);
  Settle();
  EXPECT_EQ(CountVerb(server_.Commands(), "STORE"), 0);
}

// Marking a message, which opening an unread one does, is written on the
// connections already open, and the folder is not opened again afterwards.
TEST_F(EMailMailboxSessionTest, AFlagWriteNeedsNoNewLogin) {
  Open();
  server_.ResetCommands();

  session_->SetFlags({1}, EMailFlag::kFLAGGED, true);
  Settle();
  const auto commands = server_.Commands();
  EXPECT_EQ(CountVerb(commands, "STORE"), 1);
  EXPECT_EQ(CountVerb(commands, "LOGIN"), 0)
      << commands.join("\n").toStdString();
}

TEST_F(EMailMailboxSessionTest, ARefusedFlagWriteIsPutBack) {
  server_.refuse_store = true;
  Open();
  bool refused = false;
  QObject::connect(session_.get(), &EMailMailboxSession::SignalFlagWriteFailed,
                   session_.get(),
                   [&refused](const MailError&) { refused = true; });

  session_->SetFlags({1}, EMailFlag::kFLAGGED, true);
  EXPECT_TRUE(session_->Row(1)->flagged);
  ASSERT_TRUE(WaitFor([&refused] { return refused; }));
  EXPECT_FALSE(session_->Row(1)->flagged)
      << "the row says what the server holds";
}

// A check for new mail is one STATUS; only a folder that changed is listed
// again.
TEST_F(EMailMailboxSessionTest, ACheckListsAgainOnlyWhenTheFolderChanged) {
  Open();
  server_.ResetCommands();
  session_->CheckForNew();
  ASSERT_TRUE(
      WaitFor([this] { return CountVerb(server_.Commands(), "STATUS") >= 1; }));
  // Long enough for a listing that should not happen to have started.
  WaitFor([] { return false; }, 300);
  EXPECT_EQ(CountVerb(server_.Commands(), "FETCH"), 0)
      << server_.Commands().join(" | ").toStdString();

  server_.search_uids = {1, 2};
  session_->CheckForNew();
  ASSERT_TRUE(WaitFor([this] { return session_->Rows().size() == 2; }));
  EXPECT_FALSE(session_->Busy()) << "quietly, without a busy state";
}

// Back to a folder already read: its page is shown at once, and the server
// asked with one STATUS whether it still holds.
TEST_F(EMailMailboxSessionTest, ReturningToAFolderReusesItsPage) {
  Open();
  session_->SelectFolder("Sent Mail");
  ASSERT_TRUE(WaitFor([this] {
    return !session_->Busy() && session_->Folder() == "Sent Mail";
  }));

  server_.ResetCommands();
  session_->SelectFolder("INBOX");
  EXPECT_TRUE(session_->Provisional()) << "drawn as unconfirmed";
  EXPECT_FALSE(session_->Rows().isEmpty());
  ASSERT_TRUE(WaitFor([this] { return !session_->Busy(); }));
  EXPECT_FALSE(session_->Provisional());
  EXPECT_EQ(CountVerb(server_.Commands(), "FETCH"), 0);
}

// Stop ends the listing at once, and takes nothing asked before it along:
// the flag written just before stays written.
TEST_F(EMailMailboxSessionTest, StoppingAListingKeepsAnEarlierFlagWrite) {
  server_.search_uids = {1, 2};
  Open();
  session_->SetFlags({2}, EMailFlag::kSEEN, true);
  session_->Reload();
  ASSERT_TRUE(session_->Busy());
  session_->CancelListing();
  EXPECT_FALSE(session_->Busy());

  ASSERT_TRUE(
      WaitFor([this] { return server_.flags.value(2).contains("\\Seen"); }));
  EXPECT_TRUE(session_->Row(2)->seen);
}

// The rows of the folder left are not shown as the next one's: a row is
// named by its place, and the place has changed.
TEST_F(EMailMailboxSessionTest, AnotherFolderStartsWithNoRows) {
  Open();
  session_->SelectFolder("Sent Mail");
  EXPECT_TRUE(session_->Rows().isEmpty());
  EXPECT_TRUE(session_->Busy());
  ASSERT_TRUE(WaitFor([this] { return !session_->Busy(); }));
}

TEST_F(EMailMailboxSessionTest, ClosingForgetsTheAccount) {
  Open();
  session_->Close();
  EXPECT_TRUE(session_->AccountId().isEmpty());
  EXPECT_TRUE(session_->Folders().isEmpty());
  EXPECT_TRUE(session_->Rows().isEmpty());
  EXPECT_FALSE(session_->Busy());
  EXPECT_EQ(session_->Fetch(1), 0U) << "nothing open to fetch from";
}

// A server that went away leaves the session disconnected, saying so, rather
// than connected to a store that can only fail again; opening the account once
// more brings it back at the folder it was in.
TEST_F(EMailMailboxSessionTest, ALostConnectionIsReportedAndOpeningAgainWorks) {
  Open();
  ASSERT_TRUE(session_->Connected());
  const auto folder = session_->Folder();

  server_.DropAll();
  session_->Reload();
  ASSERT_TRUE(WaitFor([this] { return !session_->Busy(); }));
  EXPECT_TRUE(failed_.connection_lost) << failed_.title.toStdString();
  EXPECT_EQ(failed_.category, MailErrorCategory::kCONNECT);
  EXPECT_FALSE(session_->Connected());

  // Asking the same worker again is answered the same way, not as our bug.
  failed_ = {};
  session_->Reload();
  ASSERT_TRUE(WaitFor([this] { return !session_->Busy(); }));
  EXPECT_NE(failed_.category, MailErrorCategory::kINTERNAL);

  failed_ = {};
  session_->Open(Account(), EMailSecret::CopyFrom("password"), folder);
  ASSERT_TRUE(WaitFor([this] {
    return !session_->Busy() && !session_->Rows().isEmpty();
  })) << failed_.title.toStdString();
  EXPECT_TRUE(session_->Connected());
  EXPECT_EQ(session_->Folder(), folder);
}

// The pager counts what the server has, not pages times their size: another
// client's expunge shows as a smaller folder on the next reload.
TEST_F(EMailMailboxSessionTest, ThePagerCountsWhatTheServerHasNow) {
  server_.search_uids = {1, 2, 3};
  Open();
  EXPECT_EQ(session_->Total(), 3);
  EXPECT_EQ(session_->PageFirst(), 1);

  server_.search_uids = {1, 2};
  server_.expunge_on_noop = {3};
  server_.strict_ranges = true;
  Settle();

  EXPECT_EQ(session_->Rows().size(), 2) << failed_.title.toStdString();
  EXPECT_EQ(session_->Total(), 2);
  EXPECT_EQ(session_->PageFirst(), 1);
}

// A server that drops idle connections (a NAT timeout, an autologout) is found
// by the next poll. It used to be swallowed: the account looked connected,
// every later poll failed the same way, and the list silently froze.
TEST_F(EMailMailboxSessionTest, APollOnADroppedConnectionSaysSo) {
  Open();
  failed_ = {};

  server_.DropAll();
  session_->CheckForNew();

  ASSERT_TRUE(WaitFor([this] { return failed_.connection_lost; }))
      << failed_.title.toStdString();
  EXPECT_FALSE(session_->Connected());
}

// A message asked for on a dropped connection says so to the account as well
// as on the card: the link is gone for every later request too.
TEST_F(EMailMailboxSessionTest, AFetchOnADroppedConnectionSaysSo) {
  Open();
  failed_ = {};

  server_.DropAll();
  session_->Fetch(1);

  ASSERT_TRUE(WaitFor([this] { return failed_.connection_lost; }))
      << failed_.title.toStdString();
  EXPECT_FALSE(session_->Connected());
}

// Connecting again after a drop keeps the folders and rows on screen until
// the server answers: a slow server must not show an empty mailbox meanwhile.
TEST_F(EMailMailboxSessionTest, ConnectingAgainKeepsWhatIsListed) {
  Open();
  const auto listed = session_->Rows().size();
  server_.DropAll();
  session_->CheckForNew();
  ASSERT_TRUE(WaitFor([this] { return failed_.connection_lost; }));
  failed_ = {};
  server_.ResetCommands();

  session_->Reconnect(Account(), EMailSecret::CopyFrom("password"));
  EXPECT_EQ(session_->Rows().size(), listed);
  EXPECT_FALSE(session_->Folders().isEmpty());
  EXPECT_FALSE(session_->Connected());
  EXPECT_TRUE(session_->Busy());

  ASSERT_TRUE(WaitFor([this] { return !session_->Busy(); }))
      << failed_.title.toStdString();
  EXPECT_TRUE(session_->Connected());
  EXPECT_EQ(session_->Rows().size(), listed);
  EXPECT_EQ(CountVerb(server_.Commands(), "LOGIN"), 2)
      << server_.Commands().join('\n').toStdString();
}

// A move on a dropped connection says so once: the folder is listed again by
// connecting again, not on the link that is gone, which would only fail a
// second time and say so over the reconnect.
TEST_F(EMailMailboxSessionTest, AMoveOnADroppedConnectionFailsOnce) {
  server_.search_uids = {1, 2, 3};
  server_.move = true;
  server_.list_trash = true;
  Open();
  ASSERT_TRUE(WaitFor([this] { return session_->Rows().size() == 3; }));
  int failures = 0;
  bool move_failed = false;
  QObject scope;
  QObject::connect(session_.get(), &EMailMailboxSession::SignalFailed, &scope,
                   [&failures](const MailError&) { ++failures; });
  QObject::connect(session_.get(), &EMailMailboxSession::SignalMoveFailed,
                   &scope,
                   [&move_failed](const MailError&) { move_failed = true; });

  server_.DropAll();
  ASSERT_TRUE(session_->MoveMessages({2}, "Trash"));
  ASSERT_TRUE(WaitFor([&move_failed] { return move_failed; }));
  WaitFor([] { return false; }, 300);

  EXPECT_EQ(failures, 1);
  EXPECT_FALSE(session_->Busy()) << "nothing listed on the dead link";
}

// Said without the folder tree beside it, a folder is named with the folders
// above it: "2025" alone does not say where that is.
TEST_F(EMailMailboxSessionTest, ANestedFolderIsNamedWithItsParents) {
  server_.nested_folders = true;
  Open();
  EXPECT_EQ(session_->FolderPathName("Archive/2025"), QString("Archive/2025"));
  EXPECT_EQ(session_->FolderPathName("Archive"), QString("Archive"));
  EXPECT_EQ(session_->FolderPathName("INBOX"), session_->FolderName("INBOX"));
  EXPECT_EQ(session_->FolderName("Archive/2025"), QString("2025"));
}

// One message the server describes in a way that cannot be read costs only
// its own row its details: the rest of the page is listed as before.
TEST_F(EMailMailboxSessionTest, AnUnreadableMessageKeepsTheRestOfThePage) {
  server_.search_uids = {1, 2, 3};
  server_.unreadable_listing = {2};
  server_.sizes[2] = 777;
  Open();

  ASSERT_EQ(session_->Rows().size(), 3) << failed_.title.toStdString();
  EXPECT_FALSE(failed_.IsError()) << failed_.title.toStdString();
  QHash<quint64, EMailMessageSummary> by_uid;
  for (const auto& row : session_->Rows()) by_uid.insert(row.uid, row);
  ASSERT_TRUE(by_uid.contains(2));
  EXPECT_EQ(by_uid.value(2).size, 777) << "what identifies it is still read";
  EXPECT_TRUE(by_uid.value(2).from.isEmpty());
  EXPECT_FALSE(by_uid.value(2).subject.isEmpty());
  EXPECT_FALSE(by_uid.value(1).from.isEmpty()) << "its neighbours in full";
  EXPECT_FALSE(by_uid.value(3).from.isEmpty());
  EXPECT_TRUE(session_->Connected());
}

// --- background checks ------------------------------------------------------

// A signed message whose key is here is verified without being asked, and
// reading it for that marks nothing read.
TEST_F(EMailMailboxSessionTest, ASignedMessageWithItsKeyHereIsVerified) {
  ServeASignedMessage();
  Open();
  bool key_here = true;
  int verified = 0;
  QList<quint64> checked;
  QObject::connect(
      session_.get(), &EMailMailboxSession::SignalRowChecked, session_.get(),
      [&checked](quint64 uid, const EMailRowCheck&) { checked.append(uid); });
  Check(&key_here, &verified);

  ASSERT_TRUE(
      WaitFor([this] { return StateOf(1) == EMailRowCheck::State::kGOOD; }));
  EXPECT_EQ(verified, 1);
  EXPECT_EQ(session_->CheckOf(1).detail, QString("Alice"));
  EXPECT_EQ(StateOf(2), EMailRowCheck::State::kUNKNOWN) << "plain: no check";
  EXPECT_TRUE(checked.contains(1));
  EXPECT_FALSE(checked.contains(2));
  EXPECT_EQ(CountVerb(server_.Commands(), "STORE"), 0);
  EXPECT_FALSE(server_.flags.value(1).contains("\\Seen"));
}

// A search of every folder: the same UID in two folders is two rows, each
// read, flagged and fetched in its own folder.
TEST_F(EMailMailboxSessionTest, ASearchOfEveryFolderKeepsEachRowInItsFolder) {
  Open();
  server_.ResetCommands();

  session_->Search("hello", true);
  ASSERT_TRUE(WaitFor([this] {
    return !session_->Busy() && session_->Rows().size() == 2;
  })) << failed_.title.toStdString();
  ASSERT_TRUE(session_->SearchesAllFolders());

  QSet<QString> folders;
  QSet<quint64> ids;
  for (const auto& row : session_->Rows()) {
    const auto ref = session_->RefOf(row.uid);
    folders.insert(ref.folder);
    ids.insert(row.uid);
    EXPECT_EQ(row.folder, ref.folder);
    EXPECT_EQ(ref.uid, 1U) << "the server's UID, whatever the row's id";
    EXPECT_EQ(ref.uid_validity, 1U);
    EXPECT_EQ(ref.account_id, "test");
  }
  EXPECT_EQ(folders, (QSet<QString>{"INBOX", "Sent Mail"}));
  EXPECT_EQ(ids.size(), 2) << "one id per row";
  EXPECT_EQ(CountVerb(server_.Commands(), "SEARCH"), 2);

  // Marked read where it is: Sent, not the inbox.
  quint64 sent = 0;
  for (const auto& row : session_->Rows()) {
    if (row.folder == "Sent Mail") sent = row.uid;
  }
  server_.ResetCommands();
  session_->SetFlags({sent}, EMailFlag::kSEEN, true);
  ASSERT_TRUE(
      WaitFor([this] { return CountVerb(server_.Commands(), "STORE") == 1; }));
  const auto commands = server_.Commands();
  QString opened;
  for (const auto& command : commands) {
    const auto verb = command.section(' ', 1, 1).toUpper();
    if (verb == "SELECT") opened = command;
    if (command.contains(" STORE ", Qt::CaseInsensitive)) break;
  }
  EXPECT_TRUE(opened.contains("Sent Mail")) << opened.toStdString();
  EXPECT_TRUE(session_->Row(sent)->seen);

  // Downloaded from there too.
  server_.ResetCommands();
  QByteArray fetched;
  QObject::connect(session_.get(), &EMailMailboxSession::SignalFetched,
                   session_.get(),
                   [&](quint64, quint64 uid, const QByteArray& raw) {
                     if (uid == sent) fetched = raw;
                   });
  session_->Fetch(sent);
  ASSERT_TRUE(WaitFor([&] { return !fetched.isEmpty(); }));
  EXPECT_TRUE(server_.Commands().join(" | ").contains("EXAMINE \"Sent Mail\""))
      << server_.Commands().join("\n").toStdString();

  // Back to the folder: its own UIDs again.
  session_->Reload();
  EXPECT_FALSE(session_->SearchesAllFolders());
  ASSERT_TRUE(WaitFor(
      [this] { return !session_->Busy() && !session_->Rows().isEmpty(); }));
  EXPECT_EQ(session_->RefOf(session_->Rows().front().uid).folder,
            session_->Folder());
}

// Each folder's unread count is asked once the first page is listed, one
// STATUS per folder, and again for a folder whose read marks were changed.
TEST_F(EMailMailboxSessionTest, EveryFolderIsCountedAfterTheFirstPage) {
  server_.unseen.insert("INBOX", 3);
  server_.unseen.insert("Sent Mail", 1);
  Open();

  ASSERT_TRUE(WaitFor([this] {
    return session_->UnseenOf("INBOX") == 3 &&
           session_->UnseenOf("Sent Mail") == 1;
  })) << server_.Commands().join("\n").toStdString();
  const auto commands = server_.Commands();
  int sent_status = -1;
  int first_fetch = -1;
  for (int i = 0; i < commands.size(); ++i) {
    if (sent_status < 0 && commands.at(i).contains("STATUS \"Sent Mail\"")) {
      sent_status = i;
    }
    if (first_fetch < 0 && commands.at(i).contains(" FETCH ")) first_fetch = i;
  }
  EXPECT_LT(first_fetch, sent_status) << "the user's page comes first";
  // The listing's own STATUS counted the inbox; only Sent is asked.
  EXPECT_EQ(CountVerb(commands, "STATUS"), 2);

  server_.unseen.insert("INBOX", 2);
  session_->SetFlags({1}, EMailFlag::kSEEN, true);
  EXPECT_TRUE(WaitFor([this] { return session_->UnseenOf("INBOX") == 2; }));
}

// A folder the server will not count is passed over: the counts after it and
// the background checks still run.
TEST_F(EMailMailboxSessionTest,
       AFolderThatCannotBeCountedDoesNotStopTheChecks) {
  ServeASignedMessage();
  server_.refuse_status.insert("Sent Mail");
  Open();
  bool key_here = true;
  int verified = 0;
  Check(&key_here, &verified);

  EXPECT_TRUE(WaitFor([this] {
    return StateOf(1) == EMailRowCheck::State::kGOOD;
  })) << server_.Commands().join("\n").toStdString();
  EXPECT_EQ(session_->UnseenOf("Sent Mail"), -1);
}

// A check for new mail that finds nothing lets the checks waiting on it go
// on.
TEST_F(EMailMailboxSessionTest, AnUnchangedFolderLetsTheChecksGoOn) {
  ServeASignedMessage();
  Open();
  session_->CheckForNew();
  bool key_here = true;
  int verified = 0;
  Check(&key_here, &verified);

  EXPECT_TRUE(WaitFor([this] {
    return StateOf(1) == EMailRowCheck::State::kGOOD;
  })) << server_.Commands().join("\n").toStdString();
}

// Too large to download unasked; asked for, it is verified all the same.
TEST_F(EMailMailboxSessionTest, AskingChecksAMessageTooLargeToCheckUnasked) {
  ServeASignedMessage();
  server_.sizes.insert(1, kMailAutoVerifyMaxSize + 1);
  Open();
  bool key_here = true;
  int verified = 0;
  Check(&key_here, &verified);

  ASSERT_TRUE(WaitFor([this] {
    return StateOf(1) == EMailRowCheck::State::kUNKNOWN &&
           !session_->CheckOf(1).detail.isEmpty();
  }));
  EXPECT_EQ(verified, 0);
  EXPECT_FALSE(session_->CheckQueued(1));

  QList<quint64> answered;
  QObject::connect(session_.get(), &EMailMailboxSession::SignalRowChecked,
                   session_.get(), [&](quint64 uid, const EMailRowCheck& c) {
                     if (c.state != EMailRowCheck::State::kPENDING &&
                         !session_->CheckQueued(uid)) {
                       answered.append(uid);
                     }
                   });
  session_->CheckNow({1, 2});

  ASSERT_TRUE(
      WaitFor([this] { return StateOf(1) == EMailRowCheck::State::kGOOD; }));
  EXPECT_EQ(verified, 1);
  EXPECT_FALSE(session_->CheckQueued(1));
  // The plain one has nothing to check, and says so at once.
  EXPECT_FALSE(session_->CheckQueued(2));
  EXPECT_TRUE(answered.contains(1));
  EXPECT_TRUE(answered.contains(2));

  // A verdict stands: asking again downloads nothing.
  session_->CheckNow({1});
  EXPECT_FALSE(session_->CheckQueued(1));
  EXPECT_EQ(verified, 1);
}

// The key is not here: that is the answer, and the message itself is never
// downloaded for it.
TEST_F(EMailMailboxSessionTest, AMissingKeyIsAnAnswerWithoutADownload) {
  ServeASignedMessage();
  Open();
  bool key_here = false;
  int verified = 0;
  server_.ResetCommands();
  Check(&key_here, &verified);

  ASSERT_TRUE(WaitFor(
      [this] { return StateOf(1) == EMailRowCheck::State::kKEY_MISSING; }));
  EXPECT_EQ(session_->CheckOf(1).detail, QString("0123456789ABCDEF"));
  EXPECT_EQ(verified, 0);
  const auto commands = server_.Commands().join(" | ");
  EXPECT_TRUE(commands.contains("BODY.PEEK[2]")) << commands.toStdString();
  EXPECT_FALSE(commands.contains("BODY.PEEK[]")) << commands.toStdString();

  // The key arrives: the message is checked again, and now verified.
  key_here = true;
  session_->RecheckKeys();
  ASSERT_TRUE(
      WaitFor([this] { return StateOf(1) == EMailRowCheck::State::kGOOD; }));
  EXPECT_EQ(verified, 1);
}

// The user's download is not held behind the background: a check still
// verifying leaves the connection free.
TEST_F(EMailMailboxSessionTest, TheUsersDownloadComesBeforeTheChecks) {
  ServeASignedMessage();
  Open();
  bool key_here = true;
  std::function<void(const EMailRowCheck&)> pending;
  EMailMessageChecker checker;
  checker.signers = [&key_here](const QByteArray&) {
    EMailEncRecipient signer;
    signer.key_id = "0123456789ABCDEF";
    signer.key_found = key_here;
    return QList<EMailEncRecipient>{signer};
  };
  checker.recipients = [](const QByteArray&) {
    return QList<EMailEncRecipient>{};
  };
  checker.verify = [&pending](const QByteArray&,
                              std::function<void(const EMailRowCheck&)> done) {
    pending = std::move(done);
  };
  session_->SetChecker(checker);
  ASSERT_TRUE(WaitFor([&pending] { return static_cast<bool>(pending); }));

  QByteArray fetched;
  QObject::connect(
      session_.get(), &EMailMailboxSession::SignalFetched, session_.get(),
      [&fetched](quint64, quint64, const QByteArray& raw) { fetched = raw; });
  session_->Fetch(2);
  ASSERT_TRUE(WaitFor([&fetched] { return !fetched.isEmpty(); }));
  EXPECT_EQ(StateOf(1), EMailRowCheck::State::kPENDING);

  pending({EMailRowCheck::State::kBAD, {}});
  ASSERT_TRUE(
      WaitFor([this] { return StateOf(1) == EMailRowCheck::State::kBAD; }));
}

// A verdict is kept by the server's numbers, which the sender cannot choose:
// once the server numbers its folder anew, a UID may name another message,
// and the one there is verified again.
TEST_F(EMailMailboxSessionTest, AChangedUidValidityVerifiesAgain) {
  ServeASignedMessage();
  Open();
  bool key_here = true;
  int verified = 0;
  Check(&key_here, &verified);
  ASSERT_TRUE(
      WaitFor([this] { return StateOf(1) == EMailRowCheck::State::kGOOD; }));

  server_.uid_validity = 7;
  session_->Reload();
  ASSERT_TRUE(WaitFor(
      [this] { return !session_->Busy() && session_->UidValidity() == 7; }));
  ASSERT_TRUE(WaitFor([&verified] { return verified == 2; }));
  ASSERT_TRUE(
      WaitFor([this] { return StateOf(1) == EMailRowCheck::State::kGOOD; }));
}

// A verdict found with the old keyring is not kept past a change of it: the
// signer's key may have been revoked or deleted.
TEST_F(EMailMailboxSessionTest, AKeyringChangeVerifiesAgain) {
  ServeASignedMessage();
  Open();
  bool key_here = true;
  int verified = 0;
  Check(&key_here, &verified);
  ASSERT_TRUE(
      WaitFor([this] { return StateOf(1) == EMailRowCheck::State::kGOOD; }));
  ASSERT_EQ(verified, 1);

  EMailMailboxCache::KeyringChanged();
  session_->RecheckKeys();
  ASSERT_TRUE(WaitFor([&verified] { return verified == 2; }));
  ASSERT_TRUE(
      WaitFor([this] { return StateOf(1) == EMailRowCheck::State::kGOOD; }));

  // Nor in the next run.
  EMailMailboxCache::KeyringChanged();
  Restart();
  Open();
  Check(&key_here, &verified);
  ASSERT_TRUE(WaitFor([&verified] { return verified == 3; }));
}

// The next run shows the folders and the inbox's rows before the server has
// said anything, and a verdict found in an earlier run is not found again.
TEST_F(EMailMailboxSessionTest, TheNextRunStartsFromWhatWasSeen) {
  ServeASignedMessage();
  Open();
  bool key_here = true;
  int verified = 0;
  Check(&key_here, &verified);
  ASSERT_TRUE(
      WaitFor([this] { return StateOf(1) == EMailRowCheck::State::kGOOD; }));
  ASSERT_EQ(verified, 1);
  Restart();

  session_ = std::make_unique<EMailMailboxSession>();
  session_->Open(Account(), EMailSecret::CopyFrom("password"));
  // Nothing has been answered yet: this is the cache.
  EXPECT_FALSE(session_->LinkUp());
  EXPECT_FALSE(session_->Folders().isEmpty());
  EXPECT_EQ(session_->Folder(), QString("INBOX"));
  ASSERT_EQ(session_->Rows().size(), 2);
  EXPECT_TRUE(session_->Provisional()) << "drawn as unconfirmed";
  EXPECT_EQ(StateOf(1), EMailRowCheck::State::kGOOD);

  Check(&key_here, &verified);
  ASSERT_TRUE(WaitFor(
      [this] { return !session_->Busy() && !session_->Provisional(); }));
  WaitFor([] { return false; }, 300);
  EXPECT_EQ(StateOf(1), EMailRowCheck::State::kGOOD);
  EXPECT_EQ(verified, 1) << "not downloaded to be verified again";
}

// Clearing the cache starts over: the listed messages are verified again, and
// nothing of the earlier run is found by the next one.
TEST_F(EMailMailboxSessionTest, ClearingTheCacheVerifiesAgain) {
  ServeASignedMessage();
  Open();
  bool key_here = true;
  int verified = 0;
  Check(&key_here, &verified);
  ASSERT_TRUE(
      WaitFor([this] { return StateOf(1) == EMailRowCheck::State::kGOOD; }));
  ASSERT_EQ(verified, 1);

  session_->ForgetCache();
  ASSERT_TRUE(WaitFor([&verified] { return verified == 2; }));
  EXPECT_EQ(StateOf(1), EMailRowCheck::State::kGOOD);
  Restart();

  session_ = std::make_unique<EMailMailboxSession>();
  session_->Open(Account(), EMailSecret::CopyFrom("password"));
  EXPECT_FALSE(session_->LinkUp());
  EXPECT_EQ(StateOf(1), EMailRowCheck::State::kGOOD)
      << "the verdict found after the clearing is kept";
}

// The same Message-ID on a message that is not the same is no reason to
// believe its verdict.
TEST_F(EMailMailboxSessionTest, AReusedMessageIdIsVerifiedAgain) {
  ServeASignedMessage();
  Open();
  bool key_here = true;
  int verified = 0;
  Check(&key_here, &verified);
  ASSERT_TRUE(
      WaitFor([this] { return StateOf(1) == EMailRowCheck::State::kGOOD; }));
  Restart();

  server_.sizes.insert(1, 4096);
  Open();
  Check(&key_here, &verified);
  ASSERT_TRUE(WaitFor([&verified] { return verified == 2; }));
  EXPECT_EQ(StateOf(1), EMailRowCheck::State::kGOOD);
}

// A page kept in this run is confirmed with one STATUS when the account is
// opened again; one from an earlier run is listed again, as nothing here can
// tell whether its flags changed meanwhile.
TEST_F(EMailMailboxSessionTest, OnlyAPageFromAnEarlierRunIsListedAgain) {
  Open();
  session_.reset();
  server_.ResetCommands();
  Open();
  EXPECT_EQ(CountVerb(server_.Commands(), "FETCH"), 0)
      << server_.Commands().join(" | ").toStdString();
  EXPECT_GE(CountVerb(server_.Commands(), "STATUS"), 1);

  Restart();
  server_.ResetCommands();
  Open();
  ASSERT_TRUE(WaitFor([this] {
    return !session_->Provisional() &&
           CountVerb(server_.Commands(), "FETCH") >= 1;
  })) << server_.Commands().join(" | ").toStdString();
}

// Clicking a folder while connecting does not take the place of the
// connection's own listing: the folder opens once the server has answered.
TEST_F(EMailMailboxSessionTest, AFolderChosenWhileConnectingOpensAfter) {
  Open();
  Restart();
  session_ = std::make_unique<EMailMailboxSession>();
  session_->Open(Account(), EMailSecret::CopyFrom("password"));
  ASSERT_FALSE(session_->LinkUp());
  session_->SelectFolder("Sent Mail");
  EXPECT_EQ(session_->Folder(), QString("Sent Mail"));
  ASSERT_TRUE(WaitFor([this] {
    return session_->Connected() && !session_->Busy() &&
           !session_->Rows().isEmpty();
  }));
  EXPECT_EQ(session_->Folder(), QString("Sent Mail"));
}

// What the keys said is kept for the run, and asked again once the keyring
// changes or the application starts again: either may have changed it.
TEST_F(EMailMailboxSessionTest, AnAnswerAboutTheKeysLastsTheRunOnly) {
  ServeASignedMessage();
  Open();
  bool key_here = false;
  int verified = 0;
  Check(&key_here, &verified);
  ASSERT_TRUE(WaitFor(
      [this] { return StateOf(1) == EMailRowCheck::State::kKEY_MISSING; }));
  ASSERT_EQ(sniffed_, 1);

  session_.reset();
  Open();
  Check(&key_here, &verified);
  EXPECT_EQ(StateOf(1), EMailRowCheck::State::kKEY_MISSING);
  WaitFor([] { return false; }, 300);
  EXPECT_EQ(sniffed_, 1) << "not read again in the same run";

  EMailMailboxCache::KeyringChanged();
  session_.reset();
  Open();
  Check(&key_here, &verified);
  ASSERT_TRUE(WaitFor([this] { return sniffed_ == 2; }));

  Restart();
  Open();
  Check(&key_here, &verified);
  ASSERT_TRUE(WaitFor([this] { return sniffed_ == 3; }));
  EXPECT_EQ(verified, 0);
}

TEST_F(EMailMailboxSessionTest, MarkingAFolderReadIsOneWriteAndACount) {
  server_.search_uids = {1, 2, 3};
  server_.unseen.insert("INBOX", 3);
  Open();
  ASSERT_TRUE(WaitFor([this] { return session_->UnseenOf("INBOX") == 3; }));
  server_.ResetCommands();
  server_.unseen.insert("INBOX", 0);

  session_->MarkFolderRead("INBOX");
  for (const auto& row : session_->Rows()) {
    EXPECT_TRUE(row.seen) << "shown read before the server answers";
  }
  EXPECT_EQ(session_->UnseenOf("INBOX"), 0);

  ASSERT_TRUE(WaitFor([this] {
    return server_.flags.value(1).contains("\\Seen") &&
           server_.flags.value(3).contains("\\Seen");
  }));
  Settle();
  const auto commands = server_.Commands();
  EXPECT_EQ(CountVerb(commands, "STORE"), 1);
  EXPECT_TRUE(commands.filter("STORE 1:* +FLAGS").size() == 1)
      << commands.join("\n").toStdString();
  EXPECT_GE(CountVerb(commands, "STATUS"), 1) << "the folder is counted again";
}

TEST_F(EMailMailboxSessionTest, AMoveIsOneMoveWhenTheServerHasIt) {
  server_.search_uids = {1, 2, 3};
  server_.move = true;
  server_.uidplus = true;
  server_.list_trash = true;
  Open();
  ASSERT_TRUE(WaitFor([this] { return session_->Rows().size() == 3; }));
  server_.ResetCommands();

  int moved = -1;
  QObject scope;
  QObject::connect(session_.get(), &EMailMailboxSession::SignalMoved, &scope,
                   [&moved](int count, const QString&) { moved = count; });
  ASSERT_TRUE(session_->MoveMessages({2}, "Trash"));
  EXPECT_EQ(session_->Row(2), nullptr) << "gone from the list at once";
  EXPECT_EQ(session_->Rows().size(), 2);
  EXPECT_EQ(session_->PageFirst(), 1) << "and from the pager";
  EXPECT_EQ(session_->Total(), 2);
  // One at a time.
  EXPECT_FALSE(session_->MoveMessages({1}, "Trash"));

  ASSERT_TRUE(WaitFor([&moved] { return moved == 1; }));
  Settle();
  const auto commands = server_.Commands();
  EXPECT_EQ(commands.filter("UID MOVE 2 Trash").size() +
                commands.filter("UID MOVE 2 \"Trash\"").size(),
            1)
      << commands.join("\n").toStdString();
  EXPECT_EQ(CountVerb(commands, "EXPUNGE"), 0);
  EXPECT_EQ(CountVerb(commands, "COPY"), 0);
  // On the connections already open: a login per move adds up against a
  // server's limit on them.
  EXPECT_EQ(CountVerb(commands, "LOGIN"), 0)
      << commands.join("\n").toStdString();
}

TEST_F(EMailMailboxSessionTest, WithoutMoveOnlyTheMovedAreExpunged) {
  server_.search_uids = {1, 2, 3};
  server_.uidplus = true;
  server_.list_trash = true;
  Open();
  ASSERT_TRUE(WaitFor([this] { return session_->Rows().size() == 3; }));
  server_.ResetCommands();

  int moved = -1;
  QObject scope;
  QObject::connect(session_.get(), &EMailMailboxSession::SignalMoved, &scope,
                   [&moved](int count, const QString&) { moved = count; });
  ASSERT_TRUE(session_->MoveMessages({1, 3}, "Archive"));
  ASSERT_TRUE(WaitFor([&moved] { return moved == 2; }));
  Settle();
  const auto commands = server_.Commands();
  EXPECT_EQ(CountVerb(commands, "COPY"), 1)
      << commands.join("\n").toStdString();
  // Sorted and folded, as every UID set is (EMailUidSetText).
  EXPECT_EQ(commands.filter("UID EXPUNGE 1,3").size(), 1)
      << commands.join("\n").toStdString();
  EXPECT_EQ(commands.filter("+FLAGS.SILENT (\\Deleted)").size(), 1);
  // Never the CLOSE or plain EXPUNGE that would take others with them.
  EXPECT_EQ(commands.filter(QRegularExpression(" EXPUNGE$")).size(), 0);
  EXPECT_EQ(CountVerb(commands, "CLOSE"), 0);
}

// Without MOVE, a failure after the COPY leaves the messages in both
// folders: that is not "nothing was moved", which invites a second copy.
TEST_F(EMailMailboxSessionTest, ARefusedStoreAfterTheCopyIsNotNothingMoved) {
  server_.search_uids = {1, 2, 3};
  server_.uidplus = true;
  server_.list_trash = true;
  Open();
  ASSERT_TRUE(WaitFor([this] { return session_->Rows().size() == 3; }));
  server_.refuse_store = true;
  server_.ResetCommands();

  std::optional<MailError> failed;
  QObject scope;
  QObject::connect(session_.get(), &EMailMailboxSession::SignalMoveFailed,
                   &scope, [&failed](const MailError& e) { failed = e; });
  ASSERT_TRUE(session_->MoveMessages({2}, "Trash"));
  ASSERT_TRUE(WaitFor([&failed] { return failed.has_value(); }));
  EXPECT_TRUE(failed->copied_not_removed);
  const auto commands = server_.Commands();
  EXPECT_EQ(CountVerb(commands, "COPY"), 1)
      << commands.join("\n").toStdString();
  EXPECT_EQ(CountVerb(commands, "EXPUNGE"), 0)
      << commands.join("\n").toStdString();
}

TEST_F(EMailMailboxSessionTest, ARefusedExpungeLeavesNothingMarkedDeleted) {
  server_.search_uids = {1, 2, 3};
  server_.uidplus = true;
  server_.list_trash = true;
  Open();
  ASSERT_TRUE(WaitFor([this] { return session_->Rows().size() == 3; }));
  server_.refuse_expunge = true;
  server_.ResetCommands();

  std::optional<MailError> failed;
  QObject scope;
  QObject::connect(session_.get(), &EMailMailboxSession::SignalMoveFailed,
                   &scope, [&failed](const MailError& e) { failed = e; });
  ASSERT_TRUE(session_->MoveMessages({2}, "Trash"));
  ASSERT_TRUE(WaitFor([&failed] { return failed.has_value(); }));
  EXPECT_TRUE(failed->copied_not_removed);
  // Marked \Deleted and left so, it would vanish at the next expunge by any
  // client, though the user was told it is still here.
  Settle();
  EXPECT_FALSE(server_.flags.value(2).contains("\\Deleted"))
      << server_.Commands().join("\n").toStdString();
}

TEST_F(EMailMailboxSessionTest, AServerThatCannotMoveIsNotAsked) {
  server_.search_uids = {1, 2, 3};
  server_.list_trash = true;
  Open();
  ASSERT_TRUE(WaitFor([this] { return session_->Rows().size() == 3; }));
  server_.ResetCommands();

  bool failed = false;
  QObject scope;
  QObject::connect(session_.get(), &EMailMailboxSession::SignalMoveFailed,
                   &scope, [&failed](const MailError&) { failed = true; });
  ASSERT_TRUE(session_->MoveMessages({2}, "Trash"));
  ASSERT_TRUE(WaitFor([&failed] { return failed; }));
  // Listed again: it is still there.
  ASSERT_TRUE(WaitFor([this] { return session_->Row(2) != nullptr; }));
  const auto commands = server_.Commands();
  EXPECT_EQ(CountVerb(commands, "COPY"), 0);
  EXPECT_EQ(CountVerb(commands, "MOVE"), 0);
  EXPECT_EQ(CountVerb(commands, "EXPUNGE"), 0);
}

// ------------------------------------------------- deleting and folders

namespace {

/// The commands whose verb (after UID) is @p verb.
auto WithVerb(const QStringList& commands, const QString& verb) -> QStringList {
  QStringList out;
  for (const auto& command : commands) {
    auto word = command.section(' ', 1, 1).toUpper();
    if (word == "UID") word = command.section(' ', 2, 2).toUpper();
    if (word == verb) out.append(command);
  }
  return out;
}

}  // namespace

class EMailMailboxManageTest : public EMailMailboxSessionTest {
 protected:
  /// Opens the account at its Trash, holding messages 1 to 3.
  void OpenTrash() {
    server_.search_uids = {1, 2, 3};
    server_.uidplus = true;
    server_.move = true;
    server_.list_trash = true;
    Open();
    session_->SelectFolder("Trash");
    ASSERT_TRUE(WaitFor([this] {
      return session_->Folder() == "Trash" && !session_->Busy() &&
             session_->Rows().size() == 3 && !session_->Provisional();
    }));
    server_.ResetCommands();
  }

  /// Waits for the folders to be listed again after a folder change.
  auto FolderEdit(const std::function<bool()>& ask) -> QString {
    QString note;
    MailError error;
    bool answered = false;
    QObject scope;
    QObject::connect(session_.get(), &EMailMailboxSession::SignalFolderEdited,
                     &scope, [&](const QString& text) {
                       note = text;
                       answered = true;
                     });
    QObject::connect(session_.get(),
                     &EMailMailboxSession::SignalFolderEditFailed, &scope,
                     [&](const MailError& e) {
                       error = e;
                       answered = true;
                     });
    EXPECT_TRUE(ask());
    EXPECT_TRUE(WaitFor([&answered] { return answered; }));
    EXPECT_TRUE(WaitFor([this] { return !session_->Busy(); }));
    return note.isEmpty() ? QStringLiteral("failed: ") + error.detail : note;
  }

  [[nodiscard]] auto HasFolder(const QString& path) const -> bool {
    for (const auto& folder : session_->Folders()) {
      if (folder.path == path) return true;
    }
    return false;
  }
};

TEST(EMailUidSetChunksTest, EachPartFitsAndTogetherTheyAreAll) {
  EXPECT_TRUE(EMailUidSetChunks({}).isEmpty());
  EXPECT_TRUE(EMailUidSetChunks({0}).isEmpty());
  // Runs stay whole: "1:1000" is short however many it names.
  QList<quint64> run;
  for (quint64 uid = 1; uid <= 1000; ++uid) run.append(uid);
  ASSERT_EQ(EMailUidSetChunks(run, 10).size(), 1);

  QList<quint64> scattered;
  for (quint64 uid = 1; uid < 6000; uid += 2) scattered.append(uid);
  const auto parts = EMailUidSetChunks(scattered, 100);
  ASSERT_GT(parts.size(), 1);
  QList<quint64> joined;
  for (const auto& part : parts) {
    EXPECT_LE(EMailUidSetText(part).size(), 100U);
    joined += part;
  }
  EXPECT_EQ(joined, scattered);
}

TEST(EMailUidSetTextTest, SortsFoldsRunsAndDropsZero) {
  EXPECT_EQ(EMailUidSetText({}), "");
  EXPECT_EQ(EMailUidSetText({0}), "");
  EXPECT_EQ(EMailUidSetText({7}), "7");
  EXPECT_EQ(EMailUidSetText({3, 1, 2, 2, 7, 0, 9, 8}), "1:3,7:9");
  EXPECT_EQ(EMailUidSetText({10, 5}), "5,10");
}

TEST(EMailFolderNameTest, RefusesWhatWouldMakeAnotherFolder) {
  EXPECT_TRUE(EMailFolderNameProblem("Projects").isEmpty());
  EXPECT_TRUE(EMailFolderNameProblem("Rechnungen 2026", u'.').isEmpty());
  EXPECT_FALSE(EMailFolderNameProblem("  ").isEmpty());
  EXPECT_FALSE(EMailFolderNameProblem("a/b").isEmpty());
  EXPECT_FALSE(EMailFolderNameProblem("a.b", u'.').isEmpty());
  EXPECT_FALSE(EMailFolderNameProblem("a\nb").isEmpty());
  EXPECT_FALSE(EMailFolderNameProblem("all*").isEmpty());
}

TEST(EMailCheckFolderNameTest, AnswersAsTheNameIsTyped) {
  using S = EMailFolderNameStatus;
  const QStringList folders{"INBOX", "Archive", "Archive/2025", "Projects"};
  const auto status = [&folders](const QString& name, const QString& parent,
                                 const QString& original = {}) {
    return EMailCheckFolderName(name, parent, folders, original).first;
  };

  EXPECT_EQ(status("", {}), S::kEMPTY);
  EXPECT_EQ(status("   ", {}), S::kEMPTY);
  EXPECT_EQ(status("a/b", {}), S::kINVALID);
  EXPECT_FALSE(EMailCheckFolderName("a*", {}, folders).second.isEmpty())
      << "an invalid name says why";
  EXPECT_EQ(status("Projects", {}), S::kALREADY_EXISTS);
  EXPECT_EQ(status(" Projects ", {}), S::kALREADY_EXISTS) << "trimmed";
  EXPECT_EQ(status("2025", "Archive"), S::kALREADY_EXISTS);
  EXPECT_EQ(status("Projects", "Archive"), S::kOK) << "another parent";
  EXPECT_EQ(status("inbox", {}), S::kALREADY_EXISTS) << "INBOX in any case";
  EXPECT_EQ(status("inbox", "Archive"), S::kOK);
  EXPECT_EQ(status("2026", "Archive"), S::kOK);
  // The server's separator, when known, is refused as it is typed.
  EXPECT_EQ(EMailCheckFolderName("v2.2", {}, folders, {}, u'.').first,
            S::kINVALID);
  EXPECT_EQ(status("v2.2", {}), S::kOK) << "unknown separator";

  // A parent's path holds its names escaped; the new name joins it as one.
  const QStringList escaped{"INBOX", "INBOX/a%2Fb", "INBOX/a%2Fb/c"};
  EXPECT_EQ(EMailCheckFolderName("c", "INBOX/a%2Fb", escaped).first,
            S::kALREADY_EXISTS);
  EXPECT_EQ(EMailCheckFolderName("d", "INBOX/a%2Fb", escaped).first, S::kOK);
  EXPECT_EQ(
      EMailCheckFolderName("c", "INBOX/a%2Fb", escaped, "INBOX/a%2Fb/c").first,
      S::kUNCHANGED);

  // Renaming.
  EXPECT_EQ(status("Projects", {}, "Projects"), S::kUNCHANGED);
  EXPECT_EQ(status("projects", {}, "Projects"), S::kOK) << "re-cased";
  EXPECT_EQ(status("Archive", {}, "Projects"), S::kALREADY_EXISTS);
  EXPECT_EQ(status("2024", "Archive", "Archive/2025"), S::kOK);
}

TEST(EMailFolderLockedTest, TheInboxAndSpecialFoldersStay) {
  EMailFolderInfo folder;
  folder.path = "Projects";
  EXPECT_TRUE(EMailFolderLockedReason(folder).isEmpty());
  folder.path = "inbox";
  EXPECT_FALSE(EMailFolderLockedReason(folder).isEmpty());
  folder.path = "Trash";
  folder.is_trash = true;
  EXPECT_FALSE(EMailFolderLockedReason(folder).isEmpty());
}

TEST_F(EMailMailboxManageTest, DeletingFromTheTrashExpungesThoseAlone) {
  OpenTrash();
  ASSERT_TRUE(session_->CanDeleteForever());

  int deleted = -1;
  QObject scope;
  QObject::connect(session_.get(), &EMailMailboxSession::SignalDeleted, &scope,
                   [&deleted](int count, const QString&) { deleted = count; });
  ASSERT_TRUE(session_->DeleteMessages({1, 3}));
  EXPECT_EQ(session_->Row(1), nullptr) << "gone from the list at once";
  EXPECT_EQ(session_->Rows().size(), 1);
  // One at a time.
  EXPECT_FALSE(session_->DeleteMessages({2}));
  ASSERT_TRUE(WaitFor([&deleted] { return deleted == 2; }));
  Settle();

  const auto commands = server_.Commands();
  EXPECT_EQ(commands.filter("UID STORE 1,3 +FLAGS.SILENT (\\Deleted)").size(),
            1)
      << commands.join("\n").toStdString();
  EXPECT_EQ(commands.filter("UID EXPUNGE 1,3").size(), 1);
  // Never the CLOSE or plain EXPUNGE that would take others with them.
  EXPECT_EQ(commands.filter(QRegularExpression(" EXPUNGE$")).size(), 0);
  EXPECT_EQ(CountVerb(commands, "CLOSE"), 0);
}

TEST_F(EMailMailboxManageTest, NothingIsDeletedOutsideTheTrash) {
  server_.search_uids = {1, 2, 3};
  server_.uidplus = true;
  server_.list_trash = true;
  Open();
  ASSERT_TRUE(WaitFor([this] { return !session_->Provisional(); }));
  EXPECT_FALSE(session_->CanDeleteForever());
  EXPECT_FALSE(session_->DeleteMessages({1}));
  EXPECT_EQ(session_->Rows().size(), 3);
  Settle();
  EXPECT_EQ(CountVerb(server_.Commands(), "EXPUNGE"), 0);
}

TEST_F(EMailMailboxManageTest, TheWorkerRefusesToDeleteOutsideTheTrash) {
  // Whatever the session lets through: the worker asks the server which
  // folder is the Trash, and deletes nowhere else.
  OpenTrash();
  EMailImapWorker worker;
  MailError failed;
  bool deleted = false;
  QObject::connect(&worker, &EMailImapWorker::SignalFailed,
                   [&failed](quint64, const MailError& e) { failed = e; });
  QObject::connect(&worker, &EMailImapWorker::SignalDeleted,
                   [&deleted]() { deleted = true; });
  worker.Connect(1, Account(), EMailSecret::CopyFrom("password"));
  server_.ResetCommands();
  worker.DeleteMessages(2, "INBOX", {1}, 1);
  worker.DeleteMessages(3, "Trash", {1}, 0);
  worker.Disconnect();
  EXPECT_FALSE(deleted);
  EXPECT_TRUE(failed.IsError());
  EXPECT_EQ(CountVerb(server_.Commands(), "STORE"), 0);
  EXPECT_EQ(CountVerb(server_.Commands(), "EXPUNGE"), 0);
}

TEST_F(EMailMailboxManageTest, WithoutUidplusNothingIsDeleted) {
  OpenTrash();
  server_.uidplus = false;
  // The capability is read when connecting.
  session_->Reconnect(Account(), EMailSecret::CopyFrom("password"));
  ASSERT_TRUE(WaitFor([this] {
    return !session_->Busy() && session_->Connected() &&
           session_->CanDeleteForever();
  }));
  server_.ResetCommands();

  bool failed = false;
  QObject scope;
  QObject::connect(session_.get(), &EMailMailboxSession::SignalDeleteFailed,
                   &scope, [&failed](const MailError&) { failed = true; });
  ASSERT_TRUE(session_->DeleteMessages({2}));
  ASSERT_TRUE(WaitFor([&failed] { return failed; }));
  // Listed again: it is still there.
  ASSERT_TRUE(WaitFor([this] { return session_->Row(2) != nullptr; }));
  EXPECT_EQ(CountVerb(server_.Commands(), "STORE"), 0);
  EXPECT_EQ(CountVerb(server_.Commands(), "EXPUNGE"), 0);
}

TEST_F(EMailMailboxManageTest, ARecreatedTrashDeletesNothing) {
  OpenTrash();
  server_.uid_validity = 2;

  int deleted = -1;
  QObject scope;
  QObject::connect(session_.get(), &EMailMailboxSession::SignalDeleted, &scope,
                   [&deleted](int count, const QString&) { deleted = count; });
  ASSERT_TRUE(session_->DeleteMessages({2}));
  ASSERT_TRUE(WaitFor([&deleted] { return deleted == 0; }));
  EXPECT_EQ(CountVerb(server_.Commands(), "STORE"), 0);
  EXPECT_EQ(CountVerb(server_.Commands(), "EXPUNGE"), 0);
}

TEST_F(EMailMailboxManageTest, AFailedExpungeTakesTheMarkOffAgain) {
  OpenTrash();
  server_.refuse_expunge = true;

  bool failed = false;
  QObject scope;
  QObject::connect(session_.get(), &EMailMailboxSession::SignalDeleteFailed,
                   &scope, [&failed](const MailError&) { failed = true; });
  ASSERT_TRUE(session_->DeleteMessages({2}));
  ASSERT_TRUE(WaitFor([&failed] { return failed; }));
  ASSERT_TRUE(WaitFor([this] { return session_->Row(2) != nullptr; }));

  const auto stores = WithVerb(server_.Commands(), "STORE");
  ASSERT_EQ(stores.size(), 2) << stores.join("\n").toStdString();
  EXPECT_TRUE(stores.at(0).contains("+FLAGS.SILENT (\\Deleted)"));
  EXPECT_TRUE(stores.at(1).contains("-FLAGS.SILENT (\\Deleted)"));
  EXPECT_FALSE(server_.flags.value(2).contains("\\Deleted"));
}

TEST_F(EMailMailboxManageTest, EmptyingTheTrashDeletesOnlyWhatWasCounted) {
  OpenTrash();
  session_->SelectFolder("INBOX");
  ASSERT_TRUE(WaitFor([this] { return !session_->Busy(); }));

  int counted = -1;
  int deleted = -1;
  QObject scope;
  QObject::connect(session_.get(), &EMailMailboxSession::SignalReadyToEmpty,
                   &scope, [&counted](const QString& folder, int count) {
                     EXPECT_EQ(folder, "Trash");
                     counted = count;
                   });
  QObject::connect(session_.get(), &EMailMailboxSession::SignalDeleted, &scope,
                   [&deleted](int count, const QString&) { deleted = count; });
  server_.ResetCommands();
  ASSERT_TRUE(session_->CountTrashForEmptying());
  ASSERT_TRUE(WaitFor([&counted] { return counted == 3; }));
  // Counted on the connection already logged in, not on a folder opened
  // for it: that cost a login, and reopening the Inbox afterwards another.
  EXPECT_TRUE(WithVerb(server_.Commands(), "LOGIN").isEmpty())
      << server_.Commands().join("\n").toStdString();

  // Mail arrives while the question is on screen.
  server_.search_uids = {1, 2, 3, 4};
  server_.ResetCommands();
  ASSERT_TRUE(session_->EmptyCounted());
  ASSERT_TRUE(WaitFor([&deleted] { return deleted == 3; }));
  const auto commands = server_.Commands();
  EXPECT_EQ(commands.filter("UID EXPUNGE 1:3").size(), 1)
      << commands.join("\n").toStdString();
  EXPECT_EQ(commands.filter(QRegularExpression(" EXPUNGE$")).size(), 0);
  // What was counted is spent.
  EXPECT_FALSE(session_->EmptyCounted());
}

// Battle test: counting what emptying the Trash would delete cost a login
// (a folder opened for it), and emptying the Trash shown left the rest of
// its page off the list: "1-1 of 71" over one row, without the mail that
// arrived while the question was on screen.
TEST_F(EMailMailboxManageTest, EmptyingTheTrashShownListsWhatIsLeft) {
  QList<int> many;
  for (int uid = 1; uid <= 60; ++uid) many.append(uid);
  server_.search_uids = many;
  server_.uidplus = true;
  server_.move = true;
  server_.list_trash = true;
  Open();
  session_->SelectFolder("Trash");
  ASSERT_TRUE(WaitFor([this] {
    return session_->Folder() == "Trash" && !session_->Busy() &&
           !session_->Rows().isEmpty() && !session_->Provisional();
  }));
  const auto shown = session_->Rows().size();
  ASSERT_LT(shown, 60);
  server_.ResetCommands();

  int counted = -1;
  int deleted = -1;
  QObject scope;
  QObject::connect(session_.get(), &EMailMailboxSession::SignalReadyToEmpty,
                   &scope,
                   [&counted](const QString&, int count) { counted = count; });
  QObject::connect(session_.get(), &EMailMailboxSession::SignalDeleted, &scope,
                   [&deleted](int count, const QString&) { deleted = count; });
  ASSERT_TRUE(session_->CountTrashForEmptying());
  ASSERT_TRUE(WaitFor([&counted] { return counted == 60; }));
  EXPECT_TRUE(WithVerb(server_.Commands(), "LOGIN").isEmpty())
      << server_.Commands().join("\n").toStdString();

  // What the server holds once the 60 are gone: two that arrived since
  // (the fake numbers its messages from 1).
  server_.search_uids = {1, 2};
  ASSERT_TRUE(session_->EmptyCounted());
  ASSERT_TRUE(WaitFor([&deleted] { return deleted == 60; }));
  ASSERT_TRUE(WaitFor(
      [this] { return !session_->Busy() && session_->Rows().size() == 2; }));
  EXPECT_EQ(session_->Total(), 2);
}

// Battle test: a Trash of thousands of scattered UIDs (mail deleted here
// and there over months) made one UID STORE line longer than the server
// takes (Dovecot: 64 KiB), and nothing was deleted.
TEST_F(EMailMailboxManageTest, EmptyingAScatteredTrashGoesInParts) {
  OpenTrash();
  QList<int> scattered;
  for (int uid = 1; uid < 6000; uid += 2) scattered.append(uid);
  server_.search_uids = scattered;
  server_.max_line = 8192;

  int counted = -1;
  int deleted = -1;
  QObject scope;
  QObject::connect(session_.get(), &EMailMailboxSession::SignalReadyToEmpty,
                   &scope,
                   [&counted](const QString&, int count) { counted = count; });
  QObject::connect(session_.get(), &EMailMailboxSession::SignalDeleted, &scope,
                   [&deleted](int count, const QString&) { deleted = count; });
  QObject::connect(session_.get(), &EMailMailboxSession::SignalDeleteFailed,
                   &scope, [](const MailError& e) {
                     ADD_FAILURE() << e.title.toStdString() << " "
                                   << e.protocol_detail.toStdString();
                   });
  ASSERT_TRUE(session_->CountTrashForEmptying());
  ASSERT_TRUE(WaitFor([&counted] { return counted == 3000; }));
  server_.ResetCommands();
  ASSERT_TRUE(session_->EmptyCounted());
  ASSERT_TRUE(WaitFor([&deleted] { return deleted == 3000; }));
  const auto expunges = server_.Commands().filter(" UID EXPUNGE ");
  EXPECT_GT(expunges.size(), 1);
  for (const auto& line : server_.Commands()) EXPECT_LE(line.size(), 8192);
}

TEST_F(EMailMailboxManageTest, ACancelledEmptyingDeletesNothing) {
  OpenTrash();
  int counted = -1;
  QObject scope;
  QObject::connect(session_.get(), &EMailMailboxSession::SignalReadyToEmpty,
                   &scope,
                   [&counted](const QString&, int count) { counted = count; });
  ASSERT_TRUE(session_->CountTrashForEmptying());
  ASSERT_TRUE(WaitFor([&counted] { return counted == 3; }));
  session_->CancelEmpty();
  EXPECT_FALSE(session_->EmptyCounted());
  Settle();
  EXPECT_EQ(CountVerb(server_.Commands(), "STORE"), 0);
  EXPECT_EQ(session_->Rows().size(), 3);
}

TEST_F(EMailMailboxManageTest, AMessageMovesToAnyFolder) {
  server_.search_uids = {1, 2};
  server_.move = true;
  server_.extra_folders = {"Projects"};
  Open();
  ASSERT_TRUE(WaitFor([this] { return HasFolder("Projects"); }));
  server_.ResetCommands();

  int moved = -1;
  QObject scope;
  QObject::connect(session_.get(), &EMailMailboxSession::SignalMoved, &scope,
                   [&moved](int count, const QString&) { moved = count; });
  ASSERT_TRUE(session_->MoveMessages({1}, "Projects"));
  ASSERT_TRUE(WaitFor([&moved] { return moved == 1; }));
  EXPECT_EQ(WithVerb(server_.Commands(), "MOVE").size(), 1);
}

// Battle test: another mail program deleted the folder the messages were
// moved to. The server's TRYCREATE is told as that, not as a failed search,
// and the folders are listed again so the gone one leaves the list.
// Battle test: a server with neither MOVE nor UIDPLUS. Nothing is copied or
// marked, and the reason names the server, as it stands alone after
// "Nothing was moved:".
TEST_F(EMailMailboxManageTest, WithoutMoveOrUidplusNothingIsMoved) {
  server_.search_uids = {1, 2};
  server_.extra_folders = {"Projects"};
  Open();
  ASSERT_TRUE(WaitFor([this] { return HasFolder("Projects"); }));
  server_.ResetCommands();

  MailError failure;
  QObject scope;
  QObject::connect(session_.get(), &EMailMailboxSession::SignalMoveFailed,
                   &scope, [&failure](const MailError& e) { failure = e; });
  ASSERT_TRUE(session_->MoveMessages({1}, "Projects"));
  ASSERT_TRUE(WaitFor([&failure] { return failure.IsError(); }));
  EXPECT_TRUE(EMailWhyRefused(failure).startsWith("The server"))
      << EMailWhyRefused(failure).toStdString();
  ASSERT_TRUE(WaitFor([this] { return session_->Rows().size() == 2; }));
  EXPECT_EQ(CountVerb(server_.Commands(), "COPY"), 0);
  EXPECT_EQ(CountVerb(server_.Commands(), "STORE"), 0);
  EXPECT_EQ(CountVerb(server_.Commands(), "EXPUNGE"), 0);
}

// Battle test: without SPECIAL-USE a folder named "Trash" is only a name.
// Nothing in it is deleted for good, and it is never emptied.
TEST_F(EMailMailboxManageTest, ATrashKnownOnlyByNameIsNeverEmptied) {
  server_.search_uids = {1, 2};
  server_.uidplus = true;
  server_.extra_folders = {"Trash"};
  Open();
  ASSERT_TRUE(WaitFor([this] { return HasFolder("Trash"); }));
  session_->SelectFolder("Trash");
  ASSERT_TRUE(WaitFor([this] {
    return session_->Folder() == "Trash" && !session_->Busy() &&
           !session_->Provisional();
  }));
  server_.ResetCommands();
  EXPECT_FALSE(session_->CanDeleteForever());
  EXPECT_FALSE(session_->DeleteMessages({1}));
  EXPECT_FALSE(session_->CountTrashForEmptying());
  Settle();
  EXPECT_EQ(CountVerb(server_.Commands(), "STORE"), 0);
  EXPECT_EQ(CountVerb(server_.Commands(), "EXPUNGE"), 0);
}

TEST_F(EMailMailboxManageTest, AMoveToAFolderGoneSaysSoAndListsFoldersAgain) {
  server_.search_uids = {1, 2};
  server_.move = true;
  server_.extra_folders = {"Projects"};
  Open();
  ASSERT_TRUE(WaitFor([this] { return HasFolder("Projects"); }));
  server_.missing_mailboxes = {"Projects"};
  server_.extra_folders.clear();
  server_.ResetCommands();

  MailError failure;
  QObject scope;
  QObject::connect(session_.get(), &EMailMailboxSession::SignalMoveFailed,
                   &scope, [&failure](const MailError& e) { failure = e; });
  ASSERT_TRUE(session_->MoveMessages({1}, "Projects"));
  ASSERT_TRUE(WaitFor([&failure] { return failure.IsError(); }));
  EXPECT_TRUE(failure.folder_missing);
  EXPECT_EQ(failure.title, QString("The messages could not be moved"));
  EXPECT_FALSE(failure.detail.isEmpty());
  EXPECT_TRUE(failure.protocol_detail.contains("TRYCREATE"))
      << failure.protocol_detail.toStdString();

  ASSERT_TRUE(WaitFor([this] {
    return !session_->Busy() && !HasFolder("Projects") &&
           session_->Rows().size() == 2;
  }));
  EXPECT_FALSE(WithVerb(server_.Commands(), "LIST").isEmpty());
}

TEST(EMailReasonTextTest, OneLineOfSentences) {
  MailError error;
  error.title = "The folder could not be renamed";
  EXPECT_EQ(EMailReasonText(error),
            QString("The folder could not be renamed."));
  error.detail = "A folder with this name is already there.";
  EXPECT_EQ(EMailReasonText(error),
            QString("The folder could not be renamed. A folder with this name "
                    "is already there."));
  error.title = "The folder was not renamed.";
  EXPECT_EQ(EMailReasonText(error),
            QString("The folder was not renamed. A folder with this name is "
                    "already there."));
}

TEST(EMailReasonTextTest, ARefusalSaysWhyALostLinkSaysWhatHappened) {
  MailError refused;
  refused.category = MailErrorCategory::kFOLDER;
  refused.title = "The messages could not be moved";
  refused.detail = "The folder is no longer on the server.";
  EXPECT_EQ(EMailWhyRefused(refused), refused.detail);
  refused.detail.clear();
  EXPECT_EQ(EMailWhyRefused(refused), refused.title);
  const auto lost = MailConnectionLostError(MailError{});
  EXPECT_EQ(EMailWhyRefused(lost), lost.title);
}

TEST_F(EMailMailboxManageTest, AFolderIsCreatedRenamedAndDeleted) {
  server_.extra_folders = {"Projects"};
  server_.messages_in.insert("Projects", 0);
  server_.messages_in.insert("Old", 0);
  Open();
  ASSERT_TRUE(WaitFor([this] { return HasFolder("Projects"); }));

  const auto created =
      FolderEdit([this] { return session_->CreateFolder({}, "Old"); });
  EXPECT_TRUE(created.startsWith("Created")) << created.toStdString();
  EXPECT_TRUE(HasFolder("Old"));

  // The folder being read keeps being read under its new name.
  session_->SelectFolder("Old");
  ASSERT_TRUE(WaitFor(
      [this] { return session_->Folder() == "Old" && !session_->Busy(); }));
  EMailMailboxCache::Of("test").PutVisitMark("Old", "9:3");
  // The view follows the rename the server made, not the one it asked for:
  // an answer dropped by an account switch leaves nothing behind to follow.
  QStringList followed;
  QObject scope;
  QObject::connect(session_.get(), &EMailMailboxSession::SignalFolderRenamed,
                   &scope, [&followed](const QString& from, const QString& to) {
                     followed = {from, to};
                   });
  const auto renamed =
      FolderEdit([this] { return session_->RenameFolder("Old", "Kept"); });
  EXPECT_EQ(renamed, QString("Renamed Old to Kept."));
  EXPECT_EQ(followed, QStringList({"Old", "Kept"}));
  // How far it was read goes with it.
  EXPECT_EQ(EMailMailboxCache::Of("test").VisitMark("Kept"), QString("9:3"));
  EXPECT_TRUE(EMailMailboxCache::Of("test").VisitMark("Old").isEmpty());
  EXPECT_TRUE(HasFolder("Kept"));
  EXPECT_FALSE(HasFolder("Old"));
  EXPECT_EQ(session_->Folder(), "Kept");

  server_.messages_in.insert("Kept", 0);
  const auto deleted =
      FolderEdit([this] { return session_->DeleteFolder("Kept"); });
  EXPECT_TRUE(deleted.startsWith("Deleted")) << deleted.toStdString();
  EXPECT_TRUE(EMailMailboxCache::Of("test").VisitMark("Kept").isEmpty());
  EXPECT_FALSE(HasFolder("Kept"));
  EXPECT_EQ(session_->Folder(), "INBOX") << "back to the Inbox";
}

// Battle test: a folder named with '\', '~' or "+-" was listed under a
// mangled name (vmime decoded modified UTF-7 as standard UTF-7), so it could
// be created but never opened.
TEST_F(EMailMailboxManageTest, AFolderNamedWithBackslashOrPlusOpens) {
  server_.extra_folders = {"x+-y ~z"};
  server_.messages_in.insert("x+-y ~z", 0);
  Open();
  ASSERT_TRUE(WaitFor([this] { return HasFolder("x+-y ~z"); }));
  // The dialogs refuse the server's separator as the name is typed.
  EXPECT_EQ(session_->Folders().value(0).separator, QChar(u'/'));

  const QString name = R"(a\b C++)";
  const auto created =
      FolderEdit([this, name] { return session_->CreateFolder({}, name); });
  EXPECT_TRUE(created.startsWith("Created")) << created.toStdString();
  ASSERT_TRUE(HasFolder(name));

  bool failed = false;
  QObject scope;
  QObject::connect(session_.get(), &EMailMailboxSession::SignalFailed, &scope,
                   [&failed](const MailError&) { failed = true; });
  server_.ResetCommands();
  session_->SelectFolder(name);
  ASSERT_TRUE(WaitFor([this, name] {
    return session_->Folder() == name && !session_->Busy();
  }));
  EXPECT_FALSE(failed);
  bool named = false;
  for (const auto& line : server_.Commands()) {
    if (line.contains(R"("a\\b C++")")) named = true;
  }
  EXPECT_TRUE(named) << server_.Commands().join('\n').toStdString();
}

// Battle test: another client created the folder after it was listed. The
// refusal is shown and the folders are listed again, so the taken name
// appears.
TEST_F(EMailMailboxManageTest, ANameTakenSinceListingIsRefusedAndShown) {
  Open();
  ASSERT_TRUE(WaitFor([this] { return HasFolder("INBOX"); }));
  server_.extra_folders = {"Taken"};

  const auto created =
      FolderEdit([this] { return session_->CreateFolder({}, "Taken"); });
  EXPECT_TRUE(created.startsWith("failed")) << created.toStdString();
  EXPECT_TRUE(WaitFor([this] { return HasFolder("Taken"); }));
  EXPECT_EQ(WithVerb(server_.Commands(), "CREATE").size(), 0);
}

TEST_F(EMailMailboxManageTest, OnlyAnEmptyOrdinaryFolderIsDeleted) {
  server_.list_trash = true;
  server_.extra_folders = {"Full", "Parent", "Parent/Child"};
  server_.messages_in.insert("Full", 4);
  server_.messages_in.insert("Parent", 0);
  Open();
  ASSERT_TRUE(WaitFor([this] { return HasFolder("Full"); }));
  server_.ResetCommands();

  for (const auto* path : {"Full", "Parent", "Trash", "INBOX"}) {
    const auto note = FolderEdit([this, path] {
      return session_->DeleteFolder(QString::fromUtf8(path));
    });
    EXPECT_TRUE(note.startsWith("failed")) << path;
  }
  EXPECT_EQ(CountVerb(server_.Commands(), "DELETE"), 0)
      << server_.Commands().join("\n").toStdString();
  EXPECT_TRUE(HasFolder("Full"));
  EXPECT_TRUE(HasFolder("Parent"));
}

TEST_F(EMailMailboxManageTest, TheInboxIsNotRenamed) {
  Open();
  const auto note =
      FolderEdit([this] { return session_->RenameFolder("INBOX", "Other"); });
  EXPECT_TRUE(note.startsWith("failed")) << note.toStdString();
  EXPECT_EQ(CountVerb(server_.Commands(), "RENAME"), 0);
}

// A folder whose name holds "/" or "%" has it escaped in its path. Moving
// into it, creating inside it, renaming and deleting name the server's own
// mailbox, not the escaped text and not another folder.
TEST_F(EMailMailboxManageTest, AFolderNamedWithASlashOrPercentIsManaged) {
  const QString slashed = QStringLiteral("INBOX/a%2Fb");
  const QString percent = QStringLiteral("INBOX/50%25");
  server_.delimiter = ".";
  server_.search_uids = {1, 2};
  server_.move = true;
  server_.extra_folders = {"INBOX.a/b", "INBOX.50%"};
  for (const auto* mailbox :
       {"INBOX.a/b", "INBOX.a/b.c", "INBOX.a/b.d", "INBOX.Half"}) {
    server_.messages_in.insert(mailbox, 0);
  }
  Open();
  ASSERT_TRUE(
      WaitFor([&, this] { return HasFolder(slashed) && HasFolder(percent); }));
  server_.ResetCommands();

  const auto sent = [this](const QString& verb) {
    return WithVerb(server_.Commands(), verb).join(" | ");
  };

  int moved = -1;
  QObject scope;
  QObject::connect(session_.get(), &EMailMailboxSession::SignalMoved, &scope,
                   [&moved](int count, const QString&) { moved = count; });
  ASSERT_TRUE(session_->MoveMessages({1}, slashed));
  ASSERT_TRUE(WaitFor([&moved] { return moved == 1; }));
  EXPECT_TRUE(sent("MOVE").contains("INBOX.a/b")) << sent("MOVE").toStdString();

  auto note =
      FolderEdit([&, this] { return session_->CreateFolder(slashed, "c"); });
  EXPECT_TRUE(note.startsWith("Created")) << note.toStdString();
  EXPECT_TRUE(sent("CREATE").contains("INBOX.a/b.c"))
      << sent("CREATE").toStdString();
  EXPECT_TRUE(HasFolder(slashed + "/c"));

  note = FolderEdit(
      [&, this] { return session_->RenameFolder(slashed + "/c", "d"); });
  EXPECT_FALSE(note.startsWith("failed")) << note.toStdString();
  EXPECT_TRUE(sent("RENAME").contains("INBOX.a/b.c"));
  EXPECT_TRUE(sent("RENAME").contains("INBOX.a/b.d"))
      << sent("RENAME").toStdString();
  EXPECT_TRUE(HasFolder(slashed + "/d"));
  EXPECT_FALSE(HasFolder(slashed + "/c"));

  note =
      FolderEdit([&, this] { return session_->RenameFolder(percent, "Half"); });
  EXPECT_FALSE(note.startsWith("failed")) << note.toStdString();
  EXPECT_TRUE(sent("RENAME").contains("INBOX.50%"));
  EXPECT_TRUE(sent("RENAME").contains("INBOX.Half"))
      << sent("RENAME").toStdString();
  EXPECT_TRUE(HasFolder("INBOX/Half"));
  EXPECT_FALSE(HasFolder(percent));

  // Whether it is empty is asked of the folder itself.
  for (const auto& path : {slashed + "/d", slashed}) {
    note = FolderEdit([&, this] { return session_->DeleteFolder(path); });
    EXPECT_TRUE(note.startsWith("Deleted")) << note.toStdString();
    EXPECT_FALSE(HasFolder(path)) << path.toStdString();
  }
  EXPECT_TRUE(sent("DELETE").contains("INBOX.a/b.d"));
  EXPECT_EQ(CountVerb(server_.Commands(), "DELETE"), 2)
      << sent("DELETE").toStdString();
  const auto all = server_.Commands().join(" | ");
  EXPECT_FALSE(all.contains("%2F")) << all.toStdString();
  EXPECT_FALSE(all.contains("%25")) << all.toStdString();
}

// On a server whose delimiter is '.', "a/b" is one name. Joined with '/'
// and split on it again, it named the mailbox "INBOX.a.b": a different one,
// which a write meant for it would reach. Its '/' is escaped in the path,
// so it is listed under its own name and opens itself.
TEST_F(EMailMailboxSessionTest, AFolderNameWithASlashIsNotTakenForAnother) {
  server_.delimiter = ".";
  server_.more_folders = {"INBOX.a", "INBOX.a.b", "INBOX.a/b"};
  Open();
  ASSERT_TRUE(WaitFor([this] { return !session_->Folders().isEmpty(); }));

  QMap<QString, QString> named;
  for (const auto& folder : session_->Folders()) {
    if (folder.path.startsWith(QStringLiteral("INBOX/a/")) ||
        folder.path.startsWith(QStringLiteral("INBOX/a%"))) {
      named.insert(folder.path, folder.display_name);
    }
  }
  EXPECT_EQ(named.value(QStringLiteral("INBOX/a/b")), QStringLiteral("b"));
  EXPECT_EQ(named.value(QStringLiteral("INBOX/a%2Fb")), QStringLiteral("a/b"));
  EXPECT_EQ(named.size(), 2);
  EXPECT_EQ(session_->FolderPathName(QStringLiteral("INBOX/a%2Fb")),
            QStringLiteral("Inbox/a/b"));

  server_.ResetCommands();
  session_->SelectFolder(QStringLiteral("INBOX/a%2Fb"));
  ASSERT_TRUE(WaitFor([this] {
    return !session_->Busy() &&
           session_->Folder() == QStringLiteral("INBOX/a%2Fb");
  }));
  const auto commands = server_.Commands().join(" | ");
  // Quoted or not, as the client likes: the one name, not "INBOX.a.b".
  static const QRegularExpression kOpened(
      QStringLiteral(R"(EXAMINE "?INBOX\.a/b"?( |$))"));
  static const QRegularExpression kOther(
      QStringLiteral(R"(EXAMINE "?INBOX\.a\.b"?( |$))"));
  EXPECT_TRUE(commands.contains(kOpened)) << commands.toStdString();
  EXPECT_FALSE(commands.contains(kOther)) << commands.toStdString();
}

TEST_F(EMailMailboxSessionTest, TheServersTrashAndArchiveAreKnown) {
  server_.list_trash = true;
  Open();
  ASSERT_TRUE(WaitFor([this] { return !session_->Folders().isEmpty(); }));
  bool trash = false;
  bool archive = false;
  for (const auto& folder : session_->Folders()) {
    if (folder.is_trash) trash = folder.path == "Trash";
    if (folder.is_archive) archive = folder.path == "Archive";
  }
  EXPECT_TRUE(trash);
  EXPECT_TRUE(archive);
}

TEST_F(EMailMailboxSessionTest, EveryFewChecksTheOtherFoldersAreCountedAgain) {
  server_.unseen.insert("Sent Mail", 1);
  Open();
  ASSERT_TRUE(WaitFor([this] { return session_->UnseenOf("Sent Mail") == 1; }));
  server_.unseen.insert("Sent Mail", 4);

  for (int i = 0; i < 5; ++i) {
    session_->CheckForNew();
    Settle();
  }
  EXPECT_TRUE(WaitFor([this] { return session_->UnseenOf("Sent Mail") == 4; }))
      << server_.Commands().join("\n").toStdString();
}

// An account removed in Settings while its Mailbox is open: what the session
// held is not written back after the account's cache entries were removed.
TEST_F(EMailMailboxSessionTest, ARemovedAccountWritesNothingBack) {
  Open();
  Settle();
  EMailMailboxCache::ForgetAccount("test");
  auto left = disk_.keys();

  session_->Discard();
  // Longer than the session's delayed save.
  WaitFor([] { return false; }, 1300);
  auto now = disk_.keys();
  std::sort(left.begin(), left.end());
  std::sort(now.begin(), now.end());
  EXPECT_EQ(now.join(' ').toStdString(), left.join(' ').toStdString());
  EXPECT_TRUE(session_->AccountId().isEmpty());
}

// A message read on another client changes no field but the unread count on a
// server without CONDSTORE: the newest page is listed again for it.
TEST_F(EMailMailboxSessionTest, MailReadElsewhereIsListedAgain) {
  server_.search_uids = {1, 2};
  server_.unseen.insert("INBOX", 2);
  Open();
  ASSERT_TRUE(WaitFor([this] { return session_->UnseenOf("INBOX") == 2; }));
  Settle();
  server_.ResetCommands();
  server_.flags[1] = {"\\Seen"};
  server_.unseen.insert("INBOX", 1);

  session_->CheckForNew();
  ASSERT_TRUE(WaitFor([this] { return session_->Row(1)->seen; }))
      << server_.Commands().join("\n").toStdString();
  EXPECT_FALSE(session_->Row(2)->seen);
}

// The folder was re-created between listing and moving: nothing was moved,
// and the rows taken off the list come back with the reason.
TEST_F(EMailMailboxSessionTest, AMoveIntoARecreatedFolderSaysSoAndListsAgain) {
  server_.search_uids = {1, 2, 3};
  server_.move = true;
  server_.list_trash = true;
  Open();
  ASSERT_TRUE(WaitFor([this] { return session_->Rows().size() == 3; }));

  int moved = -1;
  MailError failed;
  QObject scope;
  QObject::connect(session_.get(), &EMailMailboxSession::SignalMoved, &scope,
                   [&moved](int count, const QString&) { moved = count; });
  QObject::connect(session_.get(), &EMailMailboxSession::SignalMoveFailed,
                   &scope, [&failed](const MailError& e) { failed = e; });

  server_.uid_validity = 7;
  ASSERT_TRUE(session_->MoveMessages({2}, "Trash"));
  ASSERT_TRUE(WaitFor(
      [&failed] { return failed.category == MailErrorCategory::kFOLDER; }));
  EXPECT_EQ(moved, -1) << "no \"Moved 0 messages\"";
  ASSERT_TRUE(WaitFor([this] { return session_->Row(2) != nullptr; }));
  EXPECT_EQ(server_.Commands().filter(" MOVE ").size(), 0);
}

TEST_F(EMailMailboxSessionTest, AFlagWriteToARecreatedFolderIsPutBack) {
  Open();
  MailError failed;
  QObject scope;
  QObject::connect(session_.get(), &EMailMailboxSession::SignalFlagWriteFailed,
                   &scope, [&failed](const MailError& e) { failed = e; });

  server_.uid_validity = 7;
  session_->SetFlags({1}, EMailFlag::kFLAGGED, true);
  EXPECT_TRUE(session_->Row(1)->flagged);
  ASSERT_TRUE(WaitFor(
      [&failed] { return failed.category == MailErrorCategory::kFOLDER; }));
  ASSERT_TRUE(WaitFor([this] {
    return session_->Row(1) != nullptr && !session_->Row(1)->flagged;
  }));
  EXPECT_EQ(CountVerb(server_.Commands(), "STORE"), 0);
}

// A background check waits for a move still on the wire, and moving on to
// another message stops only the check's own download, never the move.
TEST_F(EMailMailboxSessionTest, ACheckNeverStopsAMoveOnTheWire) {
  ServeASignedMessage();
  server_.search_uids = {1, 2, 3};
  server_.move = true;
  server_.list_trash = true;
  Open();
  ASSERT_TRUE(WaitFor([this] { return session_->Rows().size() == 3; }));

  // The key lookup is held until the move has been sent. Shared: the pool
  // thread may still look at it once this body has returned.
  const auto release = std::make_shared<std::atomic<bool>>(false);
  const std::unique_ptr<void, std::function<void(void*)>> let_go(
      release.get(), [release](void*) { *release = true; });
  EMailMessageChecker checker;
  checker.signers = [this, release](const QByteArray&) {
    ++sniffed_;
    while (!*release) QThread::msleep(5);
    EMailEncRecipient signer;
    signer.key_id = "0123456789ABCDEF";
    signer.key_found = true;
    return QList<EMailEncRecipient>{signer};
  };
  checker.recipients = [](const QByteArray&) {
    return QList<EMailEncRecipient>{};
  };
  checker.verify = [](const QByteArray&,
                      const std::function<void(const EMailRowCheck&)>& done) {
    done({EMailRowCheck::State::kGOOD, "Alice"});
  };
  session_->SetChecker(checker);
  ASSERT_TRUE(WaitFor([this] { return sniffed_ == 1; }));

  int moved = -1;
  QObject scope;
  QObject::connect(session_.get(), &EMailMailboxSession::SignalMoved, &scope,
                   [&moved](int count, const QString&) { moved = count; });
  server_.SetDelay("MOVE", 1000);
  ASSERT_TRUE(session_->MoveMessages({3}, "Trash"));
  ASSERT_TRUE(WaitFor(
      [this] { return server_.Commands().filter(" MOVE ").size() == 1; }));
  *release = true;
  // The key lookup's answer comes back to the session.
  WaitFor([] { return false; }, 200);

  session_->Fetch(2);
  EXPECT_TRUE(WaitFor([&moved] { return moved == 1; }, 4000));
  server_.ClearDelays();
}

// A stop that lands on a STATUS sent on the account's own connection does not
// cost that connection: the next write goes through.
TEST_F(EMailMailboxSessionTest, StoppingACheckOfAnotherFolderKeepsTheLink) {
  Open();
  session_->SelectFolder("Sent Mail");
  ASSERT_TRUE(WaitFor([this] {
    return !session_->Busy() && session_->Folder() == "Sent Mail";
  }));
  // The other folders' counts are done.
  WaitFor([] { return false; }, 300);

  bool write_failed = false;
  QObject scope;
  QObject::connect(session_.get(), &EMailMailboxSession::SignalFlagWriteFailed,
                   &scope,
                   [&write_failed](const MailError&) { write_failed = true; });

  server_.ResetCommands();
  server_.SetDelay("STATUS", 800);
  session_->SelectFolder("INBOX");
  ASSERT_TRUE(session_->Busy()) << "the cached page is being checked";
  ASSERT_TRUE(
      WaitFor([this] { return CountVerb(server_.Commands(), "STATUS") >= 1; }));
  session_->CancelListing();
  server_.ClearDelays();
  WaitFor([] { return false; }, 1000);

  failed_ = {};
  session_->SetFlags({1}, EMailFlag::kFLAGGED, true);
  EXPECT_TRUE(WaitFor([this] {
    return server_.flags.value(1).contains("\\Flagged");
  })) << server_.Commands().join("\n").toStdString();
  WaitFor([] { return false; }, 300);
  EXPECT_FALSE(write_failed);
  EXPECT_TRUE(failed_.title.isEmpty()) << failed_.title.toStdString();
}

// Servers list folders in no particular order, and Dovecot's changes from one
// visit to the next: the list is always shown the same way.
TEST(EMailSortFoldersTest, TheInboxAndSpecialFoldersComeFirstThenByName) {
  const auto folder = [](const QString& path) {
    EMailFolderInfo info;
    info.path = path;
    return info;
  };
  QList<EMailFolderInfo> folders{
      folder("zeta"), folder("Trash"), folder("Bulk"),   folder("INBOX"),
      folder("Sent"), folder("alpha"), folder("Drafts"), folder("Archive")};
  folders[1].is_trash = true;
  folders[3].is_inbox = true;
  folders[4].is_sent = true;
  folders[6].is_drafts = true;
  folders[7].is_archive = true;

  EMailSortFolders(folders);

  QStringList order;
  for (const auto& info : folders) order.append(info.path);
  EXPECT_EQ(order, (QStringList{"INBOX", "Drafts", "Sent", "Archive", "Trash",
                                "alpha", "Bulk", "zeta"}));
}
