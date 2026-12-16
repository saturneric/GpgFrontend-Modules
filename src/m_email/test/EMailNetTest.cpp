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
 * @file Transport tests that need a server to talk to.
 *
 * The rest of the e-mail tests are pure: they reason about bytes and policy
 * with no socket in sight. These cannot be, because what they check is what
 * the application PUTS ON THE WIRE -- that folders are opened read-only, that
 * bodies are peeked rather than read, and that a wrong password is actually
 * refused. None of that is observable from a return value, which is precisely
 * how sending mail unauthenticated went unnoticed for as long as it did.
 *
 * Both fake servers run on loopback. For IMAP that means cleartext, which the
 * policy permits for loopback and nowhere else. SMTP has to be encrypted --
 * the client refuses to authenticate over anything else, which is the whole
 * point -- so that server serves implicit TLS with a self-signed certificate
 * the test trusts by pinning its fingerprint.
 */

#include <gtest/gtest.h>
#include <openssl/evp.h>
#include <openssl/pem.h>
#include <openssl/x509.h>
#include <openssl/x509v3.h>

#include <QCoreApplication>
#include <QElapsedTimer>
#include <QMutex>
#include <QMutexLocker>
#include <QThread>
#include <atomic>
#include <chrono>
#include <optional>
#include <thread>
#include <vmime/net/imap/IMAPUtils.hpp>
#include <vmime/word.hpp>

#include "EMailFakeImapServer.h"
#include "EMailFakeSmtpServer.h"
#include "EMailImapWorker.h"
#include "EMailSmtpWorker.h"
#include "EMailTlsSetup.h"

// The fake system certificate verifier, in EMailSdkStubs.cpp.
namespace harness {
extern std::atomic<int> SystemTlsVerdict;
extern std::atomic<int> SystemTlsCalls;
extern QMutex SystemTlsMutex;
extern QByteArray SystemTlsLeaf;
extern QString SystemTlsHost;
}  // namespace harness

namespace {

/// Runs one server on its own thread for the duration of a scope.
///
/// The worker blocks its own thread inside vmime's socket calls, so a server
/// sharing that thread would deadlock waiting for a client that is waiting
/// for it.
template <typename Server>
class ServerThread {
 public:
  explicit ServerThread(Server* server) : server_(server) {
    server_->moveToThread(&thread_);
    thread_.start();
  }

  ~ServerThread() {
    thread_.quit();
    thread_.wait(5000);
  }

 private:
  Server* server_;
  QThread thread_;
};

auto ImapAccount(quint16 port) -> MailAccountConfig {
  MailAccountConfig account;
  account.id = "test";
  account.address = "me@example.org";
  account.imap.enabled = true;
  account.imap.host = "127.0.0.1";
  account.imap.port = port;
  account.imap.tls = MailTlsMode::kNONE;
  account.imap.username = "user";
  return account;
}

auto SentAuthCommand(const QStringList& commands) -> bool {
  for (const auto& command : commands) {
    if (command.startsWith("AUTH", Qt::CaseInsensitive)) return true;
  }
  return false;
}

/// One SMTP connection test against a server configured for the occasion.
struct SmtpAttempt {
  bool accepted{};
  MailError error;
  QStringList commands;
  QString seen_username;
  QString seen_password;
};

auto TrySmtp(const QStringList& mechanisms, const QString& password,
             bool secure = true) -> SmtpAttempt {
  FakeSmtpServer server;
  server.mechanisms = mechanisms;
  server.use_tls = secure;
  if (!server.listen(QHostAddress::LocalHost, 0)) return {};

  ServerThread<FakeSmtpServer> running(&server);

  MailAccountConfig account;
  account.id = "test";
  account.address = "me@example.org";
  account.smtp.enabled = true;
  account.smtp.host = "127.0.0.1";
  account.smtp.port = server.serverPort();
  account.smtp.tls = secure ? MailTlsMode::kIMPLICIT : MailTlsMode::kNONE;
  account.smtp.username = "user";
  // Self-signed, which is exactly the case a pin exists for.
  account.smtp.pinned_cert_sha256 = FakeSmtpServer::Fingerprint();

  EMailSmtpWorker worker;
  SmtpAttempt attempt;
  QObject::connect(&worker, &EMailSmtpWorker::SignalFinished, &worker,
                   [&attempt](quint64, const EMailSendReceipt& receipt) {
                     attempt.accepted = receipt.accepted;
                     attempt.error = receipt.error;
                   });

  worker.TestConnection(1, account, EMailSecret::CopyFrom(password));

  attempt.commands = server.Commands();
  attempt.seen_username = server.seen_username;
  attempt.seen_password = server.seen_password;
  return attempt;
}

/// The outcome of a real submission against the fake server.
struct SubmitAttempt {
  bool finished{false};
  EMailSendReceipt receipt;
  QStringList commands;
  bool body_complete{false};
};

/// Submits a small message and returns what the worker reported.
///
/// @param after_body what the server does at the one moment that matters --
///        once the body is fully received and the client is waiting for 250
/// @param cancel_at_body cancel the operation as soon as the body is on the
///        wire, i.e. exactly when the outcome stops being knowable
auto Submit(FakeSmtpServer::AfterBody after_body, bool cancel_at_body = false,
            bool cancel_immediately = false) -> SubmitAttempt {
  FakeSmtpServer server;
  server.after_body = after_body;
  if (!server.listen(QHostAddress::LocalHost, 0)) return {};

  ServerThread<FakeSmtpServer> running(&server);

  MailAccountConfig account;
  account.id = "test";
  account.address = "me@example.org";
  account.smtp.enabled = true;
  account.smtp.host = "127.0.0.1";
  account.smtp.port = server.serverPort();
  account.smtp.tls = MailTlsMode::kIMPLICIT;
  account.smtp.username = "user";
  account.smtp.pinned_cert_sha256 = FakeSmtpServer::Fingerprint();

  EMailOutgoingMessage message;
  message.envelope_from = "me@example.org";
  message.envelope_rcpt = QStringList{"you@example.org"};
  message.message_id = "test-message-id@example.org";
  message.eml =
      "From: me@example.org\r\n"
      "To: you@example.org\r\n"
      "Subject: submission\r\n"
      "Message-ID: <test-message-id@example.org>\r\n"
      "\r\n"
      "body\r\n";

  EMailSmtpWorker worker;
  SubmitAttempt attempt;
  QObject::connect(&worker, &EMailSmtpWorker::SignalFinished, &worker,
                   [&attempt](quint64, const EMailSendReceipt& receipt) {
                     attempt.finished = true;
                     attempt.receipt = receipt;
                   });

  // Aimed at the very operation about to be submitted, and issued BEFORE it
  // starts -- the case a token that cleared itself at slot entry used to lose.
  if (cancel_immediately) worker.Token()->Cancel(1);

  // Watches for the body to land and cancels at that instant. A thread rather
  // than a timer because Submit() blocks this one inside vmime.
  std::thread canceller;
  std::atomic<bool> stop_watching{false};
  if (cancel_at_body) {
    canceller = std::thread([&server, &worker, &stop_watching]() {
      while (!stop_watching.load()) {
        if (server.BodyComplete()) {
          worker.Token()->Cancel(1);
          return;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
      }
    });
  }

  worker.Submit(1, account, EMailSecret::CopyFrom("correct-horse"), message);

  stop_watching.store(true);
  if (canceller.joinable()) canceller.join();

  attempt.commands = server.Commands();
  attempt.body_complete = server.BodyComplete();
  return attempt;
}

}  // namespace

// ---------------------------------------------------------------------------
// SMTP authentication
// ---------------------------------------------------------------------------

TEST(EMailSmtpNetTest, AWrongPasswordIsRefused) {
  // The regression this file exists for. vmime treats SMTP authentication as
  // optional and defaults it off, so connect() used to return success without
  // sending any AUTH command at all -- and every password, including no
  // password, was reported as a working account.
  const auto attempt = TrySmtp({"PLAIN", "LOGIN"}, "wrong-password");

  ASSERT_FALSE(attempt.commands.isEmpty()) << "the server was never reached";
  EXPECT_TRUE(SentAuthCommand(attempt.commands))
      << "no AUTH command was sent, so nothing was actually verified";
  EXPECT_FALSE(attempt.accepted);
  EXPECT_EQ(attempt.error.category, MailErrorCategory::kAUTH);
}

TEST(EMailSmtpNetTest, TheRightPasswordIsAccepted) {
  const auto attempt = TrySmtp({"PLAIN", "LOGIN"}, "correct-horse");

  EXPECT_TRUE(attempt.accepted);
  EXPECT_EQ(attempt.seen_username, "user");
  EXPECT_EQ(attempt.seen_password, "correct-horse");
}

TEST(EMailSmtpNetTest, APlainOnlyServerAuthenticates) {
  EXPECT_TRUE(TrySmtp({"PLAIN"}, "correct-horse").accepted);
}

TEST(EMailSmtpNetTest, ALoginOnlyServerAuthenticates) {
  // LOGIN-only servers are common enough that falling back to it matters.
  const auto attempt = TrySmtp({"LOGIN"}, "correct-horse");

  EXPECT_TRUE(attempt.accepted);
  EXPECT_EQ(attempt.seen_password, "correct-horse");
}

TEST(EMailSmtpNetTest, APasswordIsNeverOfferedAsAnOAuthToken) {
  // vmime knows XOAUTH2 and would rank it first, but what we hold is a
  // password, and XOAUTH2 would hand it over as a bearer token.
  const auto attempt = TrySmtp({"XOAUTH2", "PLAIN"}, "correct-horse");

  EXPECT_TRUE(attempt.accepted);
  EXPECT_TRUE(
      attempt.commands.filter("AUTH XOAUTH2", Qt::CaseInsensitive).isEmpty());
  EXPECT_FALSE(
      attempt.commands.filter("AUTH PLAIN", Qt::CaseInsensitive).isEmpty());
}

TEST(EMailSmtpNetTest, AnOAuthOnlyServerGetsNoPassword) {
  const auto attempt = TrySmtp({"XOAUTH2"}, "correct-horse");

  EXPECT_FALSE(attempt.accepted);
  EXPECT_FALSE(SentAuthCommand(attempt.commands));
  EXPECT_TRUE(attempt.seen_password.isEmpty());
  // Not "the password was refused": the server was never asked.
  EXPECT_EQ(attempt.error.category, MailErrorCategory::kNO_SIGN_IN);
}

TEST(EMailSmtpNetTest, NoCredentialIsSentOverACleartextLink) {
  // Loopback may be spoken to in the clear, but that is not licence to hand a
  // password to it. Encoding is not encryption.
  const auto attempt = TrySmtp({"PLAIN", "LOGIN"}, "correct-horse", false);

  ASSERT_FALSE(attempt.commands.isEmpty());
  EXPECT_TRUE(attempt.seen_password.isEmpty());
  EXPECT_TRUE(attempt.seen_username.isEmpty());
  // Said as what it is, not as a password the server refused.
  EXPECT_EQ(attempt.error.category, MailErrorCategory::kTLS_REQUIRED);
}

// ---------------------------------------------------------------------------
// SMTP submission: what may be claimed about a message, and when
//
// There is exactly one moment that matters. Before the body is fully written
// nothing was delivered and saying so is safe. After it, the server may
// already have queued the message, and NOTHING -- not a timeout, not a dropped
// socket, not the user pressing Stop -- can tell the difference. Reporting any
// of those as a clean failure is what produces a duplicate, because the user
// sends again.
// ---------------------------------------------------------------------------

TEST(EMailSmtpNetTest, AnAcceptedSubmissionIsReportedAsAccepted) {
  const auto attempt = Submit(FakeSmtpServer::AfterBody::kAccept);

  ASSERT_TRUE(attempt.finished);
  EXPECT_TRUE(attempt.receipt.accepted);
  EXPECT_FALSE(attempt.receipt.ambiguous)
      << "a clean 250 is not an ambiguous outcome";
  EXPECT_TRUE(attempt.body_complete);
}

TEST(EMailSmtpNetTest, ADroppedConnectionAfterTheBodyIsAmbiguous) {
  const auto attempt = Submit(FakeSmtpServer::AfterBody::kDropConnection);

  ASSERT_TRUE(attempt.finished);
  ASSERT_TRUE(attempt.body_complete) << "the body never reached the server";
  EXPECT_FALSE(attempt.receipt.accepted);
  EXPECT_TRUE(attempt.receipt.ambiguous)
      << "the message may have been queued; claiming failure invites a "
         "duplicate";
  EXPECT_EQ(attempt.receipt.error.category, MailErrorCategory::kSMTP_AMBIGUOUS);
}

TEST(EMailSmtpNetTest, ACancelAfterTheBodyIsAmbiguousNotACleanStop) {
  // The case the classifier used to get wrong: cancellation was checked before
  // the stage was, so stopping a submission whose body was already on the wire
  // was reported as "Stopped" -- a clean not-sent -- and the user resent it.
  const auto attempt =
      Submit(FakeSmtpServer::AfterBody::kStall, /*cancel_at_body=*/true);

  ASSERT_TRUE(attempt.finished);
  ASSERT_TRUE(attempt.body_complete);
  EXPECT_FALSE(attempt.receipt.accepted);
  EXPECT_TRUE(attempt.receipt.ambiguous)
      << "a user cancel after DATA was written was reported as a clean stop";
  EXPECT_NE(attempt.receipt.error.category, MailErrorCategory::kCANCELLED);
}

TEST(EMailSmtpNetTest, AStalledServerAfterTheBodyIsAmbiguous) {
  // Same instant, reached by a hung server rather than by the user. Cancelled
  // here only to keep the test bounded -- the 60 s timeout would say the same.
  const auto attempt =
      Submit(FakeSmtpServer::AfterBody::kStall, /*cancel_at_body=*/true);

  ASSERT_TRUE(attempt.finished);
  EXPECT_EQ(attempt.receipt.error.category, MailErrorCategory::kSMTP_AMBIGUOUS);
}

TEST(EMailSmtpNetTest, ACancelBeforeAnythingIsSentIsACleanStop) {
  // The other side of the rule. Nothing was written, so there is nothing to be
  // ambiguous about, and the user is told plainly that it stopped.
  const auto attempt = Submit(FakeSmtpServer::AfterBody::kAccept,
                              /*cancel_at_body=*/false,
                              /*cancel_immediately=*/true);

  ASSERT_TRUE(attempt.finished);
  EXPECT_FALSE(attempt.receipt.accepted);
  EXPECT_FALSE(attempt.receipt.ambiguous)
      << "nothing was on the wire, so the outcome is not in doubt";
  EXPECT_FALSE(attempt.body_complete);
}

TEST(EMailSmtpNetTest, AnAmbiguousOutcomeIsNeverMarkedRetryable) {
  // Whatever else happens, nothing may invite an automatic resend after the
  // body is on the wire.
  for (const auto after : {FakeSmtpServer::AfterBody::kDropConnection,
                           FakeSmtpServer::AfterBody::kStall}) {
    const auto attempt = Submit(
        after, /*cancel_at_body=*/after == FakeSmtpServer::AfterBody::kStall);
    ASSERT_TRUE(attempt.finished);
    if (attempt.receipt.ambiguous) {
      EXPECT_FALSE(attempt.receipt.error.transient)
          << "an ambiguous outcome was marked retryable";
    }
  }
}

// ---------------------------------------------------------------------------
// IMAP: the invariants, asserted on the wire rather than on the API
// ---------------------------------------------------------------------------

class EMailImapNetTest : public ::testing::Test {
 protected:
  void SetUp() override {
    ASSERT_TRUE(server_.listen(QHostAddress::LocalHost, 0));
    running_ = std::make_unique<ServerThread<FakeImapServer>>(&server_);

    QObject::connect(
        &worker_, &EMailImapWorker::SignalFailed, &worker_,
        [this](quint64, const MailError& error) { last_error_ = error; });
    QObject::connect(&worker_, &EMailImapWorker::SignalConnected, &worker_,
                     [this](quint64) { connected_ = true; });
    QObject::connect(&worker_, &EMailImapWorker::SignalFolders, &worker_,
                     [this](quint64, const QList<EMailFolderInfo>& folders) {
                       folders_ = folders;
                     });
    QObject::connect(
        &worker_, &EMailImapWorker::SignalMessages, &worker_,
        [this](quint64, const EMailMessagePage& page) { page_ = page; });
    QObject::connect(&worker_, &EMailImapWorker::SignalFolderStatus, &worker_,
                     [this](quint64, const QString& folder,
                            const EMailFolderValidators& validators) {
                       status_folder_ = folder;
                       validators_ = validators;
                     });

    worker_.Connect(1, ImapAccount(server_.serverPort()),
                    EMailSecret::CopyFrom("password"));
    ASSERT_TRUE(connected_) << last_error_.title.toStdString();
  }

  void TearDown() override {
    worker_.Disconnect();
    running_.reset();
  }

  FakeImapServer server_;
  std::unique_ptr<ServerThread<FakeImapServer>> running_;
  EMailImapWorker worker_;
  MailError last_error_;
  bool connected_{false};
  QList<EMailFolderInfo> folders_;
  EMailMessagePage page_;
  QString status_folder_;
  EMailFolderValidators validators_;
};

// The cheap probe: one STATUS, no SELECT, no envelope fetch. This is what lets
// a reopened picker reuse the listing it already has instead of paying for the
// same page of headers again.
TEST_F(EMailImapNetTest, AFolderStatusIsReadWithoutFetchingAnything) {
  worker_.FolderStatus(2, "INBOX");

  EXPECT_EQ(status_folder_, QString("INBOX"));
  ASSERT_TRUE(validators_.known);
  EXPECT_EQ(validators_.uid_validity, 1U);
  // The point of the probe: asked with STATUS, and nothing was selected or
  // fetched to answer it.
  bool asked_status = false;
  for (const auto& command : server_.Commands()) {
    if (command.contains("STATUS")) asked_status = true;
    EXPECT_FALSE(command.contains("FETCH")) << command.toStdString();
  }
  EXPECT_TRUE(asked_status);
  EXPECT_TRUE(page_.rows.isEmpty());
}

// A listing carries the state it was read under, so a later visit has
// something to compare against. Without this the cache could only ever be
// checked by fetching it again, which is the cost being avoided.
TEST_F(EMailImapNetTest, AListingReportsTheFolderStateItWasReadUnder) {
  worker_.ListMessages(2, "INBOX", 0, 50, 0);

  ASSERT_FALSE(page_.rows.isEmpty());
  ASSERT_TRUE(page_.validators.known);
  EXPECT_EQ(page_.validators.uid_validity, 1U);
}

// Another client expunged mail after the previous page was read, so the cursor
// names a message number past the last one. Real servers refuse such a range;
// the page is the newest that still exists, not a failure.
TEST_F(EMailImapNetTest, AStaleCursorPastTheEndListsWhatIsLeft) {
  server_.search_uids = {1, 2, 3};
  server_.strict_ranges = true;

  worker_.ListMessages(2, "INBOX", 10, 50, 0);

  EXPECT_EQ(page_.rows.size(), 3);
  EXPECT_TRUE(last_error_.title.isEmpty()) << last_error_.title.toStdString();
}

// Another client expunged the newest message while this connection had the
// folder selected. The next page is built from the count after the expunge,
// not from the one this connection saw when it selected the folder.
TEST_F(EMailImapNetTest, AnExpungeByAnotherClientIsSeenBeforeTheNextPage) {
  server_.search_uids = {1, 2, 3};
  worker_.ListMessages(2, "INBOX", 0, 50, 0);
  ASSERT_EQ(page_.rows.size(), 3);

  server_.search_uids = {1, 2};
  server_.expunge_on_noop = {3};
  server_.strict_ranges = true;
  worker_.ListMessages(3, "INBOX", 0, 50, 0);

  EXPECT_EQ(page_.rows.size(), 2);
  EXPECT_TRUE(last_error_.title.isEmpty()) << last_error_.title.toStdString();
}

// A row read before the folder was re-created names a UID that may belong to
// another message now: its body is not fetched under the old envelope.
TEST_F(EMailImapNetTest, AFetchFromARecreatedFolderReadsNothing) {
  QByteArray fetched;
  QObject::connect(
      &worker_, &EMailImapWorker::SignalMessageFetched, &worker_,
      [&fetched](quint64, const QByteArray& raw) { fetched = raw; });

  worker_.FetchMessage(2, "INBOX", 1, 99);

  EXPECT_TRUE(fetched.isEmpty());
  EXPECT_EQ(last_error_.category, MailErrorCategory::kFOLDER);

  worker_.FetchMessage(3, "INBOX", 1, 1);
  EXPECT_FALSE(fetched.isEmpty()) << last_error_.title.toStdString();
}

// A server that says BYE and closes the TLS session cleanly (Dovecot, when
// the open mailbox is deleted by another client) is not waited on until the
// read times out: the request fails at once, with the link reported lost.
TEST(EMailImapTlsNetTest, AByeAndCloseIsNotWaitedOn) {
  FakeImapServer server;
  server.use_tls = true;
  server.bye_on_body_fetch = true;
  ASSERT_TRUE(server.listen(QHostAddress::LocalHost, 0));
  ServerThread<FakeImapServer> running(&server);

  auto account = ImapAccount(server.serverPort());
  account.imap.tls = MailTlsMode::kIMPLICIT;
  account.imap.pinned_cert_sha256 = FakeSmtpServer::Fingerprint();

  EMailImapWorker worker;
  MailError error;
  bool connected = false;
  QObject::connect(&worker, &EMailImapWorker::SignalFailed, &worker,
                   [&error](quint64, const MailError& e) { error = e; });
  QObject::connect(&worker, &EMailImapWorker::SignalConnected, &worker,
                   [&connected](quint64) { connected = true; });
  worker.Connect(1, account, EMailSecret::CopyFrom("password"));
  ASSERT_TRUE(connected) << error.title.toStdString();

  QElapsedTimer timer;
  timer.start();
  worker.FetchMessage(2, "INBOX", 1, 0);

  EXPECT_TRUE(error.connection_lost) << error.title.toStdString();
  EXPECT_LT(timer.elapsed(), 10000);
  worker.Disconnect();
}

// Mail sent without a Date header has no date in the list, not 1970.
TEST_F(EMailImapNetTest, AMessageWithoutADateIsListedWithout) {
  server_.search_uids = {1, 2};
  server_.undated = {2};
  worker_.ListMessages(2, "INBOX", 0, 50, 0);

  ASSERT_EQ(page_.rows.size(), 2) << last_error_.title.toStdString();
  for (const auto& row : page_.rows) {
    EXPECT_EQ(row.date.isValid(), row.uid == 1) << row.uid;
  }
}

// A message the server lists without its UID cannot be opened or written
// to: it is left out, and the rest of the page is listed.
TEST_F(EMailImapNetTest, AMessageListedWithoutItsUidIsLeftOut) {
  server_.search_uids = {1, 2, 3};
  server_.without_uid = {2};
  worker_.ListMessages(2, "INBOX", 0, 50, 0);

  QList<quint64> uids;
  for (const auto& row : page_.rows) uids.append(row.uid);
  EXPECT_EQ(uids, (QList<quint64>{3, 1})) << last_error_.title.toStdString();
}

// Every message that cannot be read costs a new login. A page the server
// describes badly throughout costs a few, not one per message.
TEST_F(EMailImapNetTest, APageThatCannotBeReadCostsAFewLogins) {
  server_.search_uids.clear();
  for (int uid = 1; uid <= 20; ++uid) {
    server_.search_uids.append(uid);
    server_.unreadable_listing.insert(uid);
  }
  server_.ResetCommands();
  worker_.ListMessages(2, "INBOX", 0, 50, 0);

  EXPECT_EQ(page_.rows.size(), 20) << last_error_.title.toStdString();
  int logins = 0;
  for (const auto& command : server_.Commands()) {
    if (command.contains(" LOGIN ")) ++logins;
  }
  EXPECT_GE(logins, 2) << "the reopen after the failed page is a login";
  EXPECT_LE(logins, 6);
}

// A server that accepts the connection and then says nothing (a hung TLS
// handshake, a greeting that never comes) is let go of the moment the user
// stops: closing the Mailbox or switching accounts waits on this worker.
TEST(EMailImapSilentServerTest, AStopEndsAConnectThatHearsNothing) {
  for (const auto tls : {MailTlsMode::kIMPLICIT, MailTlsMode::kNONE}) {
    QTcpServer silent;
    ASSERT_TRUE(silent.listen(QHostAddress::LocalHost, 0));
    auto account = ImapAccount(silent.serverPort());
    account.imap.tls = tls;

    EMailImapWorker worker;
    MailError error;
    QObject::connect(&worker, &EMailImapWorker::SignalFailed, &worker,
                     [&error](quint64, const MailError& e) { error = e; });
    std::thread stopper([&worker]() {
      std::this_thread::sleep_for(std::chrono::milliseconds(300));
      worker.Token()->CancelAll();
    });

    QElapsedTimer timer;
    timer.start();
    worker.Connect(1, account, EMailSecret::CopyFrom("password"));
    const auto elapsed = timer.elapsed();
    stopper.join();

    EXPECT_EQ(error.category, MailErrorCategory::kCANCELLED)
        << error.title.toStdString();
    EXPECT_LT(elapsed, 2000)
        << (tls == MailTlsMode::kNONE ? "cleartext" : "tls");
  }
}

// The comparison that decides whether cached rows may be shown as current.
TEST_F(EMailImapNetTest, AnUnchangedFolderVouchesForItsCachedListing) {
  worker_.ListMessages(2, "INBOX", 0, 50, 0);
  const auto listed = page_.validators;
  ASSERT_TRUE(listed.known);

  worker_.FolderStatus(3, "INBOX");
  EXPECT_TRUE(validators_.SameAs(listed));
}

// UIDVALIDITY is the one that must never be merged past: when it changes, the
// UIDs already held do not name the same messages any more, so the cached rows
// are not stale but wrong.
TEST_F(EMailImapNetTest, ARecreatedMailboxInvalidatesTheWholeCache) {
  worker_.ListMessages(2, "INBOX", 0, 50, 0);
  const auto listed = page_.validators;
  ASSERT_TRUE(listed.known);

  server_.uid_validity = 99;
  worker_.FolderStatus(3, "INBOX");

  ASSERT_TRUE(validators_.known);
  EXPECT_FALSE(validators_.SameAs(listed));
}

// A server that will not answer is not an error the user should see: it simply
// means nothing can be reused, and the caller lists the folder as before.
TEST_F(EMailImapNetTest, AnUnknownFolderReportsNothingRatherThanFailing) {
  worker_.FolderStatus(2, "No Such Folder");

  EXPECT_FALSE(validators_.known);
  EXPECT_NE(last_error_.category, MailErrorCategory::kCANCELLED);
}

TEST(EMailFolderValidatorsTest, AnUnknownSideNeverVouchesForAnything) {
  EMailFolderValidators known;
  known.known = true;
  known.uid_validity = 1;
  known.uid_next = 2;
  known.message_count = 1;

  // Two unknowns are not "the same": they are two absences of an answer.
  EXPECT_FALSE(EMailFolderValidators{}.SameAs(EMailFolderValidators{}));
  EXPECT_FALSE(known.SameAs({}));
  EXPECT_FALSE(EMailFolderValidators{}.SameAs(known));
  EXPECT_TRUE(known.SameAs(known));
}

TEST(EMailFolderValidatorsTest, NewMailAndExpungesAreBothNoticed) {
  EMailFolderValidators before;
  before.known = true;
  before.uid_validity = 1;
  before.uid_next = 10;
  before.message_count = 9;

  // Mail arrived: UIDNEXT moved even if the count happens to match again.
  auto arrived = before;
  arrived.uid_next = 11;
  EXPECT_FALSE(before.SameAs(arrived));

  // Mail was expunged: the count fell while UIDNEXT stood still.
  auto expunged = before;
  expunged.message_count = 8;
  EXPECT_FALSE(before.SameAs(expunged));
}

// Without CONDSTORE, a message read or marked unread in another client moves
// only the unread count; the rows show it, so the page is not reusable.
TEST(EMailFolderValidatorsTest, MailReadElsewhereIsNoticed) {
  EMailFolderValidators before;
  before.known = true;
  before.uid_validity = 1;
  before.uid_next = 10;
  before.message_count = 9;
  before.unseen = 3;

  auto read = before;
  read.unseen = 2;
  EXPECT_FALSE(before.SameAs(read));
}

// CONDSTORE is optional. A server that does not offer it reports 0, and that
// must read as "no opinion" rather than as a change -- otherwise the cache
// could never be reused against such a server at all.
TEST(EMailFolderValidatorsTest, AMissingModSeqIsNotTreatedAsAChange) {
  EMailFolderValidators with_modseq;
  with_modseq.known = true;
  with_modseq.uid_validity = 1;
  with_modseq.uid_next = 5;
  with_modseq.message_count = 4;
  with_modseq.highest_mod_seq = 4242;

  auto without = with_modseq;
  without.highest_mod_seq = 0;
  EXPECT_TRUE(with_modseq.SameAs(without));

  // But when BOTH report one, a flag changed elsewhere is caught -- which none
  // of the other fields can see.
  auto moved = with_modseq;
  moved.highest_mod_seq = 4243;
  EXPECT_FALSE(with_modseq.SameAs(moved));
}

// A cancellation applies to the operation it was aimed at, not to the session.
// Pressing Stop used to leave the token set forever -- the only Reset() in the
// module was in Connect() -- so every later request failed as kCANCELLED and
// the browser silently went dead until the account was switched.
TEST_F(EMailImapNetTest, ACancelledOperationDoesNotPoisonTheSession) {
  // Aimed at request 2 specifically, and issued before it runs.
  worker_.Token()->Cancel(2);
  worker_.ListMessages(2, "INBOX", 0, 50, 0);
  EXPECT_EQ(last_error_.category, MailErrorCategory::kCANCELLED);

  page_ = {};
  last_error_ = {};
  worker_.ListMessages(3, "INBOX", 0, 50, 0);

  EXPECT_NE(last_error_.category, MailErrorCategory::kCANCELLED);
  EXPECT_FALSE(page_.rows.isEmpty());
}

// A shielded exchange is seen through whatever a stop says, until teardown;
// the next operation is stoppable again.
TEST(EMailCancelTokenTest, AShieldHoldsUntilTheNextOperation) {
  EMailCancelToken token;
  token.Begin(4);
  token.Shield();
  token.Cancel(4);
  EXPECT_FALSE(token.IsCancelled());

  token.Begin(5);
  token.Cancel(5);
  EXPECT_TRUE(token.IsCancelled());

  token.Begin(6);
  token.Shield();
  token.CancelAll();
  EXPECT_TRUE(token.IsCancelled()) << "teardown still stops it";
}

TEST_F(EMailImapNetTest, AStopBeforeARequestStartsStillStopsIt) {
  // The request is cancelled while it is still queued -- nothing has begun.
  // The old token cleared itself at slot entry, so this stop was silently
  // discarded and the request ran to its full timeout.
  worker_.Token()->Cancel(5);
  worker_.ListMessages(5, "INBOX", 0, 50, 0);

  EXPECT_EQ(last_error_.category, MailErrorCategory::kCANCELLED);
  EXPECT_TRUE(page_.rows.isEmpty()) << "a stopped request still fetched rows";
}

TEST_F(EMailImapNetTest, AStopDoesNotReachPastTheRequestItNamed) {
  worker_.Token()->Cancel(5);

  // A LATER request is untouched, even though the stop has never been cleared
  // by anything.
  worker_.ListMessages(6, "INBOX", 0, 50, 0);

  EXPECT_NE(last_error_.category, MailErrorCategory::kCANCELLED);
  EXPECT_FALSE(page_.rows.isEmpty());
}

TEST_F(EMailImapNetTest, AStopWhileIdleDoesNotCostTheNextRequest) {
  // Nothing is running, so this names an operation that has already finished.
  worker_.Token()->Cancel(1);

  worker_.ListMessages(2, "INBOX", 0, 50, 0);

  EXPECT_NE(last_error_.category, MailErrorCategory::kCANCELLED)
      << "a stop pressed while idle was charged to the next request";
  EXPECT_FALSE(page_.rows.isEmpty());
}

TEST_F(EMailImapNetTest, FoldersAreOpenedReadOnly) {
  worker_.ListFolders(2);
  worker_.ListMessages(3, "INBOX", 0, 50, 0);

  bool examined = false;
  bool selected = false;
  for (const auto& command : server_.Commands()) {
    const auto verb = command.section(' ', 1, 1).toUpper();
    if (verb == "EXAMINE") examined = true;
    if (verb == "SELECT") selected = true;
  }

  EXPECT_TRUE(examined);
  // Read-only is an invariant, not a setting: SELECT would make writing a
  // flag possible, and possible is enough to eventually happen.
  EXPECT_FALSE(selected);
}

// Browsing a mailbox changes nothing in it. Only SetFlags writes a flag, and
// only when the user asked for one.
TEST_F(EMailImapNetTest, ListingAndFetchingNeverWriteAFlag) {
  worker_.ListFolders(2);
  worker_.ListMessages(3, "INBOX", 0, 50, 0);
  worker_.FetchMessage(4, "INBOX", 1);

  for (const auto& command : server_.Commands()) {
    EXPECT_FALSE(command.contains("STORE", Qt::CaseInsensitive))
        << command.toStdString();
  }
}

// What the server says about each message comes back on its row, so a mailbox
// can show unread and flagged mail without fetching anything more.
TEST_F(EMailImapNetTest, AListedRowCarriesItsFlags) {
  server_.search_uids = {1, 2};
  server_.flags[1] = {"\\Seen", "\\Flagged", "\\Answered"};

  worker_.ListMessages(2, "INBOX", 0, 50, 0);

  ASSERT_EQ(page_.rows.size(), 2);
  for (const auto& row : page_.rows) {
    if (row.uid == 1) {
      EXPECT_TRUE(row.seen);
      EXPECT_TRUE(row.flagged);
      EXPECT_TRUE(row.answered);
    } else {
      EXPECT_FALSE(row.seen);
      EXPECT_FALSE(row.flagged);
      EXPECT_FALSE(row.answered);
    }
  }
}

// PGP/MIME is recognised from the listed header alone: no body is downloaded
// to mark a row, and S/MIME, which shares multipart/signed, is not mistaken
// for something this application can check.
TEST_F(EMailImapNetTest, AListedRowSaysWhetherItIsPgpMime) {
  server_.search_uids = {1, 2, 3, 4};
  server_.content_types[1] =
      "multipart/encrypted; protocol=\"application/pgp-encrypted\"; "
      "boundary=\"b\"";
  server_.content_types[2] =
      "multipart/signed; micalg=pgp-sha256; "
      "protocol=\"application/pgp-signature\"; boundary=\"b\"";
  server_.content_types[3] =
      "multipart/signed; protocol=\"application/pkcs7-signature\"; "
      "boundary=\"b\"";

  worker_.ListMessages(2, "INBOX", 0, 50, 0);

  ASSERT_EQ(page_.rows.size(), 4);
  QHash<quint64, EMailListedProtection> by_uid;
  for (const auto& row : page_.rows) by_uid.insert(row.uid, row.protection);
  EXPECT_EQ(by_uid.value(1), EMailListedProtection::kENCRYPTED);
  EXPECT_EQ(by_uid.value(2), EMailListedProtection::kSIGNED);
  EXPECT_EQ(by_uid.value(3), EMailListedProtection::kNONE);
  EXPECT_EQ(by_uid.value(4), EMailListedProtection::kNONE);

  for (const auto& command : server_.Commands()) {
    EXPECT_FALSE(command.contains("BODY.PEEK[]", Qt::CaseInsensitive))
        << "a body was downloaded to mark a row";
  }
}

namespace {

/// The STORE lines among @p commands.
auto StoreCommands(const QStringList& commands) -> QStringList {
  QStringList stores;
  for (const auto& command : commands) {
    if (command.contains(" STORE ", Qt::CaseInsensitive)) stores << command;
  }
  return stores;
}

}  // namespace

// Marking a message read adds \Seen and nothing else. FLAGS (replace) would
// wipe \Answered and any keyword another client set.
TEST_F(EMailImapNetTest, AFlagWriteStoresOnlyTheNamedFlag) {
  server_.search_uids = {1, 2};
  server_.flags[1] = {"\\Answered"};
  bool done = false;
  QObject::connect(&worker_, &EMailImapWorker::SignalFlagsSet, &worker_,
                   [&done](quint64, const QString&, const QList<quint64>&,
                           EMailFlag, bool) { done = true; });

  worker_.SetFlags(2, "INBOX", {1, 2}, EMailFlag::kSEEN, true);

  ASSERT_TRUE(done) << last_error_.title.toStdString();
  const auto stores = StoreCommands(server_.Commands());
  ASSERT_EQ(stores.size(), 1) << "one STORE for the whole set";
  EXPECT_TRUE(stores.front().contains("+FLAGS", Qt::CaseInsensitive))
      << stores.front().toStdString();
  EXPECT_TRUE(stores.front().contains("\\Seen"));
  EXPECT_FALSE(stores.front().contains("\\Flagged"));
  EXPECT_FALSE(stores.front().contains("\\Deleted"));

  EXPECT_TRUE(server_.flags.value(1).contains("\\Answered"));
  EXPECT_TRUE(server_.flags.value(1).contains("\\Seen"));
  EXPECT_TRUE(server_.flags.value(2).contains("\\Seen"));
}

TEST_F(EMailImapNetTest, ClearingAFlagLeavesTheOthers) {
  server_.flags[1] = {"\\Seen", "\\Flagged"};

  worker_.SetFlags(2, "INBOX", {1}, EMailFlag::kFLAGGED, false);

  const auto stores = StoreCommands(server_.Commands());
  ASSERT_EQ(stores.size(), 1);
  EXPECT_TRUE(stores.front().contains("-FLAGS", Qt::CaseInsensitive));
  EXPECT_EQ(server_.flags.value(1), QStringList{"\\Seen"});
}

// Closing the writable folder must not be the CLOSE command, which expunges
// every message another client has marked \Deleted.
TEST_F(EMailImapNetTest, AFlagWriteNeverExpunges) {
  worker_.SetFlags(2, "INBOX", {1}, EMailFlag::kSEEN, true);

  for (const auto& command : server_.Commands()) {
    const auto verb = command.section(' ', 1, 1).toUpper();
    EXPECT_NE(verb, "CLOSE");
    EXPECT_NE(verb, "EXPUNGE");
    EXPECT_FALSE(command.contains("EXPUNGE", Qt::CaseInsensitive));
  }
}

// A write is made on the store's connection: the folder being read stays
// open, read only, for the next listing, which sees what the write left
// behind without a login of its own.
TEST_F(EMailImapNetTest, TheNextListingKeepsItsReadOnlyFolder) {
  worker_.ListMessages(2, "INBOX", 0, 50, 0);
  worker_.SetFlags(3, "INBOX", {1}, EMailFlag::kSEEN, true);

  server_.ResetCommands();
  worker_.ListMessages(4, "INBOX", 0, 50, 0);

  for (const auto& command : server_.Commands()) {
    const auto verb = command.section(' ', 1, 1).toUpper();
    EXPECT_NE(verb, "SELECT") << "a listing used a writable folder";
    EXPECT_NE(verb, "LOGIN") << "a listing opened the folder again";
  }
  ASSERT_FALSE(page_.rows.isEmpty());
  EXPECT_TRUE(page_.rows.front().seen);
}

// Counting the folder being read lets the server report what other
// connections changed first: a flag write is made on one of those, and
// Dovecot answers STATUS on the selected folder from what this one has seen.
TEST_F(EMailImapNetTest, CountingTheFolderBeingReadCatchesUpFirst) {
  worker_.ListMessages(2, "INBOX", 0, 50, 0);
  server_.ResetCommands();

  worker_.FolderStatus(3, "INBOX");

  QStringList verbs;
  for (const auto& command : server_.Commands()) {
    verbs.append(command.section(' ', 1, 1).toUpper());
  }
  const auto noop = verbs.indexOf("NOOP");
  ASSERT_GE(noop, 0) << verbs.join(' ').toStdString();
  EXPECT_LT(noop, verbs.indexOf("STATUS")) << verbs.join(' ').toStdString();
  EXPECT_TRUE(validators_.known);
}

// Nothing to change opens nothing.
TEST_F(EMailImapNetTest, AnEmptyFlagWriteTouchesNoFolder) {
  bool done = false;
  QObject::connect(&worker_, &EMailImapWorker::SignalFlagsSet, &worker_,
                   [&done](quint64, const QString&, const QList<quint64>&,
                           EMailFlag, bool) { done = true; });

  worker_.SetFlags(2, "INBOX", {}, EMailFlag::kSEEN, true);

  EXPECT_TRUE(done);
  for (const auto& command : server_.Commands()) {
    const auto verb = command.section(' ', 1, 1).toUpper();
    EXPECT_NE(verb, "SELECT");
    EXPECT_NE(verb, "EXAMINE");
  }
}

TEST_F(EMailImapNetTest, TheBodyFetchPeeksSoNothingIsMarkedRead) {
  worker_.ListFolders(2);
  worker_.FetchMessage(3, "INBOX", 1);

  bool peeked = false;
  bool read_without_peeking = false;
  for (const auto& command : server_.Commands()) {
    if (command.contains("BODY.PEEK[]", Qt::CaseInsensitive)) peeked = true;
    if (command.contains("BODY[]", Qt::CaseInsensitive)) {
      read_without_peeking = true;
    }
  }

  EXPECT_TRUE(peeked);
  EXPECT_FALSE(read_without_peeking);
}

TEST_F(EMailImapNetTest, FetchedBytesAreTheMessageItself) {
  QByteArray fetched;
  QObject::connect(
      &worker_, &EMailImapWorker::SignalMessageFetched, &worker_,
      [&fetched](quint64, const QByteArray& raw) { fetched = raw; });

  worker_.ListFolders(2);
  worker_.FetchMessage(3, "INBOX", 1);

  // Byte preservation is what lets an imported PGP/MIME signature still
  // verify, so this compares octets rather than parsed fields.
  EXPECT_EQ(fetched, server_.message_body);
}

TEST_F(EMailImapNetTest, AListedFolderCanStillBeOpened) {
  // vmime refuses to open a folder while ANY other live folder object shares
  // its path, so holding the result of a recursive LIST once made every
  // listed folder unopenable.
  worker_.ListFolders(2);

  last_error_ = {};
  worker_.ListMessages(3, "INBOX", 0, 50, 0);
  EXPECT_NE(last_error_.category, MailErrorCategory::kFOLDER);
  EXPECT_FALSE(last_error_.IsError());

  last_error_ = {};
  worker_.ListMessages(4, "Sent Mail", 0, 50, 0);
  EXPECT_FALSE(last_error_.IsError());

  last_error_ = {};
  worker_.ListMessages(5, "INBOX", 0, 50, 0);
  EXPECT_FALSE(last_error_.IsError()) << "switching back to a folder failed";
}

TEST_F(EMailImapNetTest, DownloadingAMessageReportsProgress) {
  // A download is the one operation whose size is known in advance, so it is
  // the one that can show a real fraction rather than a marquee. Without a
  // progress channel the window can only say "Downloading..." and hope.
  QList<QPair<qint64, qint64>> reports;
  QObject::connect(&worker_, &EMailImapWorker::SignalFetchProgress, &worker_,
                   [&reports](quint64, qint64 current, qint64 total) {
                     reports.append({current, total});
                   });

  worker_.ListFolders(2);
  worker_.FetchMessage(3, "INBOX", 1);

  ASSERT_FALSE(reports.isEmpty()) << "the download reported no progress";

  // It must end having accounted for the whole message, and never claim to
  // have moved more bytes than there are.
  const auto last = reports.last();
  EXPECT_GT(last.second, 0);
  EXPECT_LE(last.first, last.second);
  EXPECT_EQ(last.first, static_cast<qint64>(server_.message_body.size()));
}

TEST_F(EMailImapNetTest, ProgressDoesNotFloodTheGuiThread) {
  // Every progress report is a queued event delivered to the window. A large
  // message must not turn one download into tens of thousands of them: the
  // GUI would spend its time draining the queue instead of drawing, which
  // looks exactly like a hang that never recovers.
  QByteArray big =
      "From: someone@example.org\r\nSubject: Big\r\n"
      "Content-Type: text/html\r\n\r\n<html><body>";
  big += QByteArray(600 * 1024, 'x');
  big += "</body></html>\r\n";
  server_.message_body = big;

  int reports = 0;
  QObject::connect(&worker_, &EMailImapWorker::SignalFetchProgress, &worker_,
                   [&reports](quint64, qint64, qint64) { ++reports; });

  worker_.ListFolders(2);
  worker_.FetchMessage(3, "INBOX", 1);

  EXPECT_GT(reports, 0) << "a 600 KiB download reported nothing";
  EXPECT_LT(reports, 300)
      << "a single download produced " << reports
      << " progress events; that floods the window's event queue";
}

TEST_F(EMailImapNetTest, SubjectsAndSendersAreDecodedForDisplay) {
  // A listing shows what the server put in the ENVELOPE, and real mail puts
  // RFC 2047 encoded-words there. Re-emitting the field in its wire form gives
  // the user "=?utf-8?Q?Caf=C3=A9?=" where the subject should be.
  EMailMessagePage page;
  QObject::connect(&worker_, &EMailImapWorker::SignalMessages, &worker_,
                   [&page](quint64, const EMailMessagePage& p) { page = p; });

  worker_.ListFolders(2);
  worker_.ListMessages(3, "INBOX", 0, 50, 0);

  ASSERT_FALSE(page.rows.isEmpty()) << last_error_.title.toStdString();
  EXPECT_EQ(page.rows.first().subject, QString::fromUtf8("Café résumé"));
  EXPECT_FALSE(page.rows.first().subject.contains("=?"));

  // The display name in an address is encoded the same way and needs the same
  // treatment, while the address itself must stay exactly as it arrived.
  EXPECT_TRUE(page.rows.first().from.contains(QString::fromUtf8("Björn")));
  EXPECT_TRUE(page.rows.first().from.contains("someone@example.org"));
}

TEST_F(EMailImapNetTest, TheSentFolderComesFromSpecialUse) {
  worker_.ListFolders(2);

  bool resolved = false;
  QString folder;
  QObject::connect(&worker_, &EMailImapWorker::SignalSentLookup, &worker_,
                   [&](quint64, bool r, bool, const QString& f) {
                     resolved = r;
                     folder = f;
                   });

  worker_.FindInSentFolder(3, "abc123@example.org");

  EXPECT_TRUE(resolved);
  // Resolved from the \Sent attribute, never guessed from the name.
  EXPECT_EQ(folder, "Sent Mail");
}

TEST_F(EMailImapNetTest, TheSentSearchMatchesTheWholeMessageId) {
  // HEADER search is a substring match, so a bare id also matched a longer
  // one ending in it, and a message was taken as filed when it was not.
  worker_.ListFolders(2);
  server_.ResetCommands();
  worker_.FindInSentFolder(3, "abc123@example.org");

  bool bracketed = false;
  for (const auto& command : server_.Commands()) {
    if (command.contains("SEARCH", Qt::CaseInsensitive) &&
        command.contains("\"<abc123@example.org>\"")) {
      bracketed = true;
    }
  }
  EXPECT_TRUE(bracketed) << server_.Commands().join("\n").toStdString();
}

/// The bytes a send would hand to SaveToSentFolder.
auto SentCopyEml() -> QByteArray {
  return "From: me@example.org\r\n"
         "To: someone@example.org\r\n"
         "Subject: Filed\r\n"
         "Message-ID: <filed-1@example.org>\r\n"
         "\r\n"
         "body text\r\n";
}

TEST_F(EMailImapNetTest, ASentMessageIsAppendedToTheSentFolder) {
  worker_.ListFolders(2);
  // Nothing is filed yet, which is the normal case: most servers do not keep
  // a copy of what they send for you.
  server_.search_finds = false;

  MailSentSaveOutcome outcome{};
  QString folder;
  QObject::connect(
      &worker_, &EMailImapWorker::SignalSentSaved, &worker_,
      [&](quint64, MailSentSaveOutcome o, const QString& f, const MailError&) {
        outcome = o;
        folder = f;
      });

  worker_.SaveToSentFolder(3, "filed-1@example.org", SentCopyEml());

  EXPECT_EQ(outcome, MailSentSaveOutcome::kSAVED);
  EXPECT_EQ(folder, "Sent Mail");
  EXPECT_TRUE(server_.appended);
  EXPECT_EQ(server_.appended_mailbox, "Sent Mail");

  // Byte for byte. These octets may be exactly what a signature covers, so a
  // copy that has been parsed and re-rendered is a copy that no longer
  // verifies.
  EXPECT_EQ(server_.appended_data, SentCopyEml());
}

TEST_F(EMailImapNetTest, TheFiledCopyIsMarkedSeen) {
  worker_.ListFolders(2);
  server_.search_finds = false;

  worker_.SaveToSentFolder(3, "filed-1@example.org", SentCopyEml());

  // A message the user just sent has been read by definition. Leaving it
  // unread puts an unread badge on a folder nobody reads.
  EXPECT_TRUE(server_.appended_flags.contains("\\Seen"));
}

TEST_F(EMailImapNetTest, AnAlreadyFiledMessageIsNotAppendedTwice) {
  worker_.ListFolders(2);
  // A server that files its own copy -- Gmail does. Appending here would leave
  // the user two copies to tidy up by hand.
  server_.search_finds = true;

  MailSentSaveOutcome outcome{};
  QObject::connect(&worker_, &EMailImapWorker::SignalSentSaved, &worker_,
                   [&](quint64, MailSentSaveOutcome o, const QString&,
                       const MailError&) { outcome = o; });

  worker_.SaveToSentFolder(3, "filed-1@example.org", SentCopyEml());

  EXPECT_EQ(outcome, MailSentSaveOutcome::kALREADY_THERE);
  EXPECT_FALSE(server_.appended);
}

TEST_F(EMailImapNetTest, AMessageWithNoIdIsFiledButReportedUnverified) {
  worker_.ListFolders(2);
  server_.search_finds = false;

  MailSentSaveOutcome outcome{};
  QObject::connect(&worker_, &EMailImapWorker::SignalSentSaved, &worker_,
                   [&](quint64, MailSentSaveOutcome o, const QString&,
                       const MailError&) { outcome = o; });

  worker_.SaveToSentFolder(3, {}, SentCopyEml());

  // The copy is written, because that is what the user wanted. It cannot be
  // looked up afterwards, and saying it was confirmed would be a claim we
  // never checked.
  EXPECT_TRUE(server_.appended);
  EXPECT_EQ(outcome, MailSentSaveOutcome::kSAVED_UNVERIFIED);
}

TEST_F(EMailImapNetTest, AFailureAfterTheAppendIsNotAFailureToFile) {
  worker_.ListFolders(2);
  server_.search_finds = false;
  // The copy is accepted, then the read-back and the close are refused.
  server_.refuse_after_append = true;

  MailSentSaveOutcome outcome{};
  QObject::connect(&worker_, &EMailImapWorker::SignalSentSaved, &worker_,
                   [&](quint64, MailSentSaveOutcome o, const QString&,
                       const MailError&) { outcome = o; });

  worker_.SaveToSentFolder(3, "filed-1@example.org", SentCopyEml());

  // Filed, only not confirmed: "failed" would have the user file it again.
  EXPECT_TRUE(server_.appended);
  EXPECT_EQ(outcome, MailSentSaveOutcome::kSAVED_UNVERIFIED);
}

TEST_F(EMailImapNetTest, FilingACopyIsTheOnlyThingOpenedForWriting) {
  worker_.ListFolders(2);
  worker_.ListMessages(3, "INBOX", 0, 50, 0);
  worker_.FetchMessage(4, "INBOX", 1);
  server_.search_finds = false;
  worker_.SaveToSentFolder(5, "filed-1@example.org", SentCopyEml());

  // Reading opens folders with EXAMINE, which the server cannot let a client
  // write through. Exactly one SELECT is expected, and it belongs to the
  // append. (SetFlags is the other writer; its own tests cover it.)
  int selects = 0;
  for (const auto& command : server_.Commands()) {
    if (command.section(' ', 1, 1).toUpper() == "SELECT") ++selects;
  }
  EXPECT_EQ(selects, 1);
}

// ---------------------------------------------------------------------------
// Drafts: the one place the mailbox deletes, and then one message only
// ---------------------------------------------------------------------------

/// The bytes a "Save Draft to Mailbox" would hand to SaveDraft.
auto DraftEml() -> QByteArray {
  return "From: me@example.org\r\n"
         "To: someone@example.org\r\n"
         "Subject: Not finished\r\n"
         "Message-ID: <draft-1@example.org>\r\n"
         "\r\n"
         "half a thought\r\n";
}

/// Every command that removes a message for good, or could.
auto ExpungingCommands(const QStringList& commands) -> QStringList {
  QStringList out;
  for (const auto& command : commands) {
    const auto verb = command.section(' ', 1, 1).toUpper();
    if (verb == "CLOSE" || verb == "EXPUNGE" ||
        command.contains("EXPUNGE", Qt::CaseInsensitive)) {
      out.append(command);
    }
  }
  return out;
}

class EMailDraftNetTest : public EMailImapNetTest {
 protected:
  void SetUp() override {
    server_.list_drafts = true;
    EMailImapNetTest::SetUp();
    QObject::connect(&worker_, &EMailImapWorker::SignalDraftSaved, &worker_,
                     [this](quint64, const EMailDraftSaved& saved) {
                       saved_ = saved;
                       done_ = true;
                     });
    QObject::connect(&worker_, &EMailImapWorker::SignalDraftRemoved, &worker_,
                     [this](quint64, EMailDraftSaved::Replaced how) {
                       removed_ = how;
                       done_ = true;
                     });
  }

  std::optional<EMailDraftSaved> saved_;
  std::optional<EMailDraftSaved::Replaced> removed_;
  bool done_{false};
};

TEST_F(EMailDraftNetTest, ADraftIsAppendedToDraftsAsItIs) {
  // Its first save: no copy in Drafts has its Message-ID yet.
  server_.search_uids = {};
  worker_.SaveDraft(2, DraftEml(), "draft-1@example.org", {}, 0, 0);

  ASSERT_TRUE(saved_) << last_error_.title.toStdString();
  EXPECT_EQ(saved_->folder, "Drafts");
  EXPECT_EQ(saved_->uid, 2U) << "from APPENDUID";
  EXPECT_EQ(saved_->uid_validity, 1U);
  EXPECT_EQ(saved_->replaced, EMailDraftSaved::Replaced::kNONE);
  EXPECT_EQ(server_.appended_mailbox, "Drafts");
  EXPECT_EQ(server_.appended_data, DraftEml());
  EXPECT_TRUE(server_.appended_flags.contains("\\Draft"));
  EXPECT_TRUE(server_.appended_flags.contains("\\Seen"));
  EXPECT_TRUE(ExpungingCommands(server_.Commands()).isEmpty());
}

// A Sent folder set by hand used to skip the one LIST the Drafts lookup
// relied on, so such an account could not save a draft at all.
TEST_F(EMailDraftNetTest, ASentFolderSetByHandStillFindsDrafts) {
  worker_.Disconnect();
  connected_ = false;
  auto account = ImapAccount(server_.serverPort());
  account.sent_folder_override = "Sent Mail";
  worker_.Connect(9, account, EMailSecret::CopyFrom("password"));
  ASSERT_TRUE(connected_) << last_error_.title.toStdString();

  worker_.SaveDraft(10, DraftEml(), "draft-1@example.org", {}, 0, 0);

  ASSERT_TRUE(saved_) << last_error_.title.toStdString();
  EXPECT_EQ(saved_->folder, "Drafts");
}

TEST_F(EMailDraftNetTest, WithoutAppendUidTheDraftIsFoundByItsMessageId) {
  server_.append_uid = 0;
  server_.search_uids = {7};

  worker_.SaveDraft(2, DraftEml(), "draft-1@example.org", {}, 0, 0);

  ASSERT_TRUE(saved_) << last_error_.title.toStdString();
  EXPECT_EQ(saved_->uid, 7U);
  bool searched = false;
  for (const auto& command : server_.Commands()) {
    if (command.contains("SEARCH", Qt::CaseInsensitive) &&
        command.contains("draft-1@example.org")) {
      searched = true;
    }
  }
  EXPECT_TRUE(searched) << server_.Commands().join("\n").toStdString();
}

TEST_F(EMailDraftNetTest, AnAccountWithoutDraftsSavesNothing) {
  // Rebuilt without the Drafts folder.
  worker_.Disconnect();
  server_.list_drafts = false;
  connected_ = false;
  worker_.Connect(3, ImapAccount(server_.serverPort()),
                  EMailSecret::CopyFrom("password"));
  ASSERT_TRUE(connected_);

  worker_.SaveDraft(4, DraftEml(), "draft-1@example.org", {}, 0, 0);

  EXPECT_FALSE(saved_);
  EXPECT_FALSE(server_.appended);
  EXPECT_FALSE(last_error_.title.isEmpty());
}

// The replaced draft goes by UID EXPUNGE of its own UID, and nothing else
// is ever expunged: a CLOSE or a plain EXPUNGE would also remove what other
// mail programs have marked \Deleted in the folder.
TEST_F(EMailDraftNetTest, ASavedDraftReplacesOnlyTheOneBefore) {
  server_.uidplus = true;
  server_.append_uid = 9;

  worker_.SaveDraft(2, DraftEml(), "draft-1@example.org", "Drafts", 5, 1);

  ASSERT_TRUE(saved_) << last_error_.title.toStdString();
  EXPECT_EQ(saved_->uid, 9U);
  EXPECT_EQ(saved_->replaced, EMailDraftSaved::Replaced::kREMOVED);
  EXPECT_TRUE(server_.flags.value(5).contains("\\Deleted"));
  EXPECT_FALSE(server_.flags.value(9).contains("\\Deleted"));

  const auto expunges = ExpungingCommands(server_.Commands());
  ASSERT_EQ(expunges.size(), 1) << expunges.join("\n").toStdString();
  EXPECT_EQ(expunges.front().section(' ', 1), "UID EXPUNGE 5");
}

// A tab restored after a restart has forgotten the UID it saved under; the
// draft's Message-ID still finds the copy, and saving again replaces it.
TEST_F(EMailDraftNetTest, ADraftSavedAgainWithoutItsUidReplacesTheCopy) {
  server_.uidplus = true;
  server_.append_uid = 9;
  server_.search_uids = {5};

  worker_.SaveDraft(2, DraftEml(), "draft-1@example.org", {}, 0, 0);

  ASSERT_TRUE(saved_) << last_error_.title.toStdString();
  EXPECT_EQ(saved_->uid, 9U);
  EXPECT_EQ(saved_->replaced, EMailDraftSaved::Replaced::kREMOVED);
  EXPECT_TRUE(server_.flags.value(5).contains("\\Deleted"));
  EXPECT_FALSE(server_.flags.value(9).contains("\\Deleted"));
  const auto expunges = ExpungingCommands(server_.Commands());
  ASSERT_EQ(expunges.size(), 1) << expunges.join("\n").toStdString();
  EXPECT_EQ(expunges.front().section(' ', 1), "UID EXPUNGE 5");
}

TEST_F(EMailDraftNetTest, WithoutUidPlusTheOldDraftIsOnlyMarkedDeleted) {
  server_.append_uid = 9;

  worker_.SaveDraft(2, DraftEml(), "draft-1@example.org", "Drafts", 5, 1);

  ASSERT_TRUE(saved_) << last_error_.title.toStdString();
  EXPECT_EQ(saved_->replaced, EMailDraftSaved::Replaced::kMARKED_DELETED);
  EXPECT_TRUE(server_.flags.value(5).contains("\\Deleted"));
  EXPECT_TRUE(ExpungingCommands(server_.Commands()).isEmpty())
      << server_.Commands().join("\n").toStdString();
}

TEST_F(EMailDraftNetTest, ARecreatedDraftsFolderKeepsTheOldUid) {
  server_.uidplus = true;
  server_.uid_validity = 2;

  worker_.SaveDraft(2, DraftEml(), "draft-1@example.org", "Drafts", 5, 1);

  ASSERT_TRUE(saved_) << last_error_.title.toStdString();
  EXPECT_EQ(saved_->replaced, EMailDraftSaved::Replaced::kKEPT);
  EXPECT_FALSE(server_.flags.value(5).contains("\\Deleted"));
  EXPECT_TRUE(StoreCommands(server_.Commands()).isEmpty());
  EXPECT_TRUE(ExpungingCommands(server_.Commands()).isEmpty());
}

TEST_F(EMailDraftNetTest, ARemovedDraftIsExpungedAlone) {
  server_.uidplus = true;

  worker_.RemoveDraft(2, "Drafts", 5, 1);

  ASSERT_TRUE(removed_) << last_error_.title.toStdString();
  EXPECT_EQ(*removed_, EMailDraftSaved::Replaced::kREMOVED);
  EXPECT_FALSE(server_.appended);
  const auto expunges = ExpungingCommands(server_.Commands());
  ASSERT_EQ(expunges.size(), 1);
  EXPECT_EQ(expunges.front().section(' ', 1), "UID EXPUNGE 5");
}

/**
 * @brief A main of our own, because Qt's socket layer needs an application.
 *
 * gtest_main would do, except that QTcpSocket and QThread require a
 * QCoreApplication to exist before either is touched -- without one the first
 * connection never completes and the suite hangs on a timeout rather than
 * failing with a reason.
 */
auto main(int argc, char** argv) -> int {
  QCoreApplication app(argc, argv);
  ::testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}

// A search used to fetch its results one UID at a time -- a full server round
// trip per row, fifty of them for a full page -- while the plain listing
// beside it had always fetched its whole range in one go. On anything but a
// local server that is the difference between a search feeling instant and
// feeling broken.
//
// Asserted as "the cost does not grow with the answer" rather than as an exact
// command count: how many round trips a batched fetch takes is vmime's
// business, but it must be the same number for one result as for five.
TEST_F(EMailImapNetTest, ASearchCostsTheSameWhateverItFinds) {
  const auto fetches_for = [this](const QList<int>& uids) {
    server_.ResetCommands();
    server_.search_uids = uids;
    worker_.SearchMessages(2, "INBOX", EMailSearchQuery::Parse("report"), 50);

    int fetches = 0;
    for (const auto& command : server_.Commands()) {
      auto verb = command.section(' ', 1, 1).toUpper();
      if (verb == "UID") verb = command.section(' ', 2, 2).toUpper();
      if (verb == "FETCH") fetches++;
    }
    return fetches;
  };

  const auto one = fetches_for({1});
  const auto five = fetches_for({1, 2, 3, 4, 5});

  EXPECT_GT(one, 0);
  EXPECT_EQ(one, five) << "round trips must not grow with the result count";
}

// Every match comes back, not just the first.
TEST_F(EMailImapNetTest, ASearchReturnsEveryMatchItFetched) {
  server_.search_uids = {1, 2, 3, 4, 5};

  worker_.SearchMessages(2, "INBOX", EMailSearchQuery::Parse("report"), 50);

  ASSERT_TRUE(last_error_.title.isEmpty()) << last_error_.title.toStdString();
  EXPECT_EQ(page_.rows.size(), 5);
}

// The order the search asked for is the order the user sees. A server is free
// to answer a batched fetch in whatever order suits it, so the rows are put
// back into the requested order rather than taken as they arrive.
TEST_F(EMailImapNetTest, SearchResultsAreNewestFirst) {
  server_.search_uids = {1, 2, 3, 4, 5};

  worker_.SearchMessages(2, "INBOX", EMailSearchQuery::Parse("report"), 50);
  ASSERT_EQ(page_.rows.size(), 5);

  QList<quint64> seen;
  seen.reserve(page_.rows.size());
  for (const auto& row : page_.rows) seen.append(row.uid);

  auto sorted = seen;
  std::sort(sorted.begin(), sorted.end(), std::greater<>());
  EXPECT_EQ(seen, sorted);
}

// Every term of a structured query reaches the server as its own key.
TEST_F(EMailImapNetTest, AStructuredSearchSendsOneKeyPerTerm) {
  server_.ResetCommands();
  worker_.SearchMessages(2, "INBOX",
                         EMailSearchQuery::Parse(
                             "from:alice is:unread is:signed after:2026-01-02"),
                         50);
  QString search;
  for (const auto& command : server_.Commands()) {
    if (command.contains("SEARCH")) search = command;
  }
  EXPECT_TRUE(search.contains("FROM \"alice\"")) << search.toStdString();
  EXPECT_TRUE(search.contains("UNSEEN"));
  EXPECT_TRUE(search.contains("SENTSINCE 2-Jan-2026"));
  EXPECT_TRUE(search.contains("HEADER Content-Type \"multipart/signed\""));
  EXPECT_FALSE(search.contains("CHARSET")) << "ASCII needs no charset";
}

// Text outside ASCII goes with the charset that makes it meaningful.
TEST_F(EMailImapNetTest, ANonAsciiSearchNamesItsCharset) {
  server_.ResetCommands();
  worker_.SearchMessages(2, "INBOX", EMailSearchQuery::Parse("café"), 50);
  QString search;
  for (const auto& command : server_.Commands()) {
    if (command.contains("SEARCH")) search = command;
  }
  EXPECT_TRUE(search.contains("CHARSET UTF-8", Qt::CaseInsensitive))
      << search.toStdString();
  EXPECT_TRUE(search.contains("café"));
  EXPECT_TRUE(last_error_.title.isEmpty()) << last_error_.title.toStdString();
}

// --- identity, not position -------------------------------------------------
//
// A sequence number is where a message sits in the folder right now; a UID is
// which message it is. Rows carried the sequence number in their uid field and
// a fetch addressed by it, so an expunge by another client renumbered
// everything after it and the row the user clicked and the message that came
// back were two different messages, with nothing to say so.

TEST_F(EMailImapNetTest, ARowCarriesTheRealUidNotItsPosition) {
  server_.search_uids = {7};
  worker_.ListFolders(2);
  worker_.ListMessages(3, "INBOX", 0, 50, 0);

  ASSERT_FALSE(page_.rows.isEmpty());
  for (const auto& row : page_.rows) {
    // The fake answers each FETCH with "UID <n>" for the number asked about,
    // so uid and seq agree here -- what matters is that the UID came from the
    // server's UID field and is recorded as its own thing.
    EXPECT_NE(row.uid, 0U);
    EXPECT_NE(row.seq, 0U);
  }
}

TEST_F(EMailImapNetTest, AMessageIsFetchedByUid) {
  worker_.ListFolders(2);
  server_.ResetCommands();
  worker_.FetchMessage(3, "INBOX", 1);

  bool by_uid = false;
  for (const auto& command : server_.Commands()) {
    if (command.contains("BODY.PEEK[]", Qt::CaseInsensitive) ||
        command.contains("BODY[]", Qt::CaseInsensitive)) {
      by_uid =
          command.section(' ', 1, 1).compare("UID", Qt::CaseInsensitive) == 0;
    }
  }

  EXPECT_TRUE(by_uid)
      << "the body fetch addressed a position rather than a message";
}

// --- the server's own account of the size is not a bound --------------------

TEST_F(EMailImapNetTest, AMessageLargerThanItClaimedIsCutOff) {
  // The size check before a fetch reads RFC822.SIZE, which is what the SERVER
  // says. This fake reports 120 bytes and then sends megabytes, which is all
  // it takes: the receiving stream had no bound of its own, and the only
  // timeout in the way is reset by every read.
  server_.message_body = QByteArray(4 * 1024 * 1024, 'A');

  worker_.ListFolders(2);
  last_error_ = {};
  bool fetched = false;
  QObject::connect(&worker_, &EMailImapWorker::SignalMessageFetched, &worker_,
                   [&fetched](quint64, const QByteArray&) { fetched = true; });

  worker_.FetchMessage(3, "INBOX", 1);

  EXPECT_FALSE(fetched) << "an over-long body was accepted in full";
  EXPECT_FALSE(last_error_.title.isEmpty())
      << "the refusal has to reach the user";
}

TEST_F(EMailImapNetTest, AnOrdinaryMessageIsStillFetchedWhole) {
  // The bound must not cost the ordinary case.
  QByteArray fetched;
  QObject::connect(
      &worker_, &EMailImapWorker::SignalMessageFetched, &worker_,
      [&fetched](quint64, const QByteArray& raw) { fetched = raw; });

  worker_.ListFolders(2);
  worker_.FetchMessage(3, "INBOX", 1);

  EXPECT_EQ(fetched, server_.message_body);
}

// --- structure, threads and partial fetches ----------------------------------

namespace {

/// A multipart/signed message: a text part and its detached signature.
constexpr const char* kSignedStructure =
    R"((("text" "plain" ("charset" "utf-8") NIL NIL "7bit" 12 1 NIL NIL NIL NIL))"
    R"(("application" "pgp-signature" ("name" "signature.asc") NIL NIL "7bit" )"
    R"(300 NIL ("attachment" ("filename" "signature.asc")) NIL NIL) "signed" )"
    R"(("protocol" "application/pgp-signature" "micalg" "pgp-sha256") NIL NIL )"
    R"(NIL))";

}  // namespace

// A row names its parts and what they make it, so a mailbox can tell signed
// mail apart and later fetch only the signature.
TEST_F(EMailImapNetTest, AListingReadsTheStructureAndTheThread) {
  server_.body_structures.insert(1, kSignedStructure);
  server_.references.insert(1, "<a@example.org> <b@example.org>");
  worker_.ListMessages(2, "INBOX", 0, 50, 0);

  ASSERT_EQ(page_.rows.size(), 1);
  const auto& row = page_.rows.first();
  EXPECT_EQ(row.protection, EMailListedProtection::kSIGNED);
  EXPECT_EQ(row.structure.signature_section, QString("2"));
  EXPECT_EQ(row.structure.signature_size, 300);
  EXPECT_TRUE(row.structure.attachments.isEmpty())
      << "a signature is not an attachment";
  EXPECT_EQ(row.references, (QStringList{"a@example.org", "b@example.org"}));
  EXPECT_EQ(row.to, QStringList{"M <me@example.org>"});

  bool asked_structure = false;
  for (const auto& command : server_.Commands()) {
    if (command.contains("BODYSTRUCTURE")) asked_structure = true;
    EXPECT_FALSE(command.contains("BODY.PEEK[]") || command.contains("BODY[]"))
        << "a listing downloads no body: " << command.toStdString();
  }
  EXPECT_TRUE(asked_structure);
}

// A Content-Type the sender got wrong reaches the client empty (Dovecot sends
// "" ""): it is text/plain, not an attachment (RFC 2045, 5.2).
TEST_F(EMailImapNetTest, AnUnreadableContentTypeIsPlainText) {
  server_.body_structures.insert(
      1, R"(("" "" NIL NIL NIL "7bit" 9 NIL NIL NIL NIL))");
  worker_.ListMessages(2, "INBOX", 0, 50, 0);

  ASSERT_EQ(page_.rows.size(), 1);
  const auto& row = page_.rows.first();
  EXPECT_TRUE(row.structure.attachments.isEmpty());
  ASSERT_FALSE(row.parts.isEmpty());
  EXPECT_EQ(row.parts.first().mime_type, QString("text/plain"));
}

// One part, a bounded range of it, read-only and without marking it read.
TEST_F(EMailImapNetTest, OnePartIsFetchedWithoutTheRestOfTheMessage) {
  server_.body_structures.insert(1, kSignedStructure);
  server_.parts.insert("2.MIME",
                       "Content-Type: application/pgp-signature\r\n\r\n");
  server_.parts.insert("2", "-----BEGIN PGP SIGNATURE-----\r\nabc\r\n");
  QByteArray fetched;
  QObject::connect(
      &worker_, &EMailImapWorker::SignalPartFetched, &worker_,
      [&fetched](quint64, const QByteArray& bytes) { fetched = bytes; });

  worker_.ListFolders(2);
  server_.ResetCommands();
  worker_.FetchPart(3, "INBOX", 1, "2", 0, 4096);

  // The part's own header first, which names its transfer encoding.
  EXPECT_EQ(fetched, server_.parts.value("2.MIME") + server_.parts.value("2"));
  bool peeked = false;
  for (const auto& command : server_.Commands()) {
    if (command.contains("BODY.PEEK[2]<0.")) peeked = true;
    EXPECT_FALSE(command.contains("BODY.PEEK[]") || command.contains("BODY[]"))
        << "the whole message was asked for: " << command.toStdString();
    EXPECT_FALSE(command.contains("SELECT")) << "opened for writing";
  }
  EXPECT_TRUE(peeked);
}

// The head of a whole message, header first: how a header is read without
// the body.
TEST_F(EMailImapNetTest, TheHeadOfAMessageIsFetchedByItself) {
  QByteArray fetched;
  QObject::connect(
      &worker_, &EMailImapWorker::SignalPartFetched, &worker_,
      [&fetched](quint64, const QByteArray& bytes) { fetched = bytes; });

  worker_.ListFolders(2);
  worker_.FetchPart(3, "INBOX", 1, {}, 0, 16);

  EXPECT_EQ(fetched, server_.message_body.left(16));
}

TEST_F(EMailImapNetTest, ADraftsFolderIsRecognisedBySpecialUse) {
  server_.list_drafts = true;
  worker_.ListFolders(2);

  bool drafts = false;
  for (const auto& folder : folders_) {
    if (folder.is_drafts) drafts = folder.path == "Drafts";
  }
  EXPECT_TRUE(drafts);
}

// --- what may be put inside an IMAP quoted string ---------------------------

// A folder name beyond the BMP goes back to the server as the surrogate pair
// it was listed with; a replacement character named a folder that did not
// exist, so "📬 Emoji" could be listed but never opened.
TEST(EMailImapQuotingTest, AFolderNameBeyondTheBmpRoundTrips) {
  const vmime::word name("\xF0\x9F\x93\xAC Emoji", vmime::charsets::UTF_8);
  const auto encoded = vmime::net::imap::IMAPUtils::toModifiedUTF7('.', name);
  EXPECT_EQ(encoded, "&2D3c7A- Emoji");
  EXPECT_EQ(
      vmime::net::imap::IMAPUtils::fromModifiedUTF7(encoded).getConvertedText(
          vmime::charsets::UTF_8),
      "\xF0\x9F\x93\xAC Emoji");
}

TEST(EMailImapQuotingTest, OrdinaryTextPassesThrough) {
  const auto quoted = ImapQuotable("invoice");
  ASSERT_TRUE(quoted.has_value());
  EXPECT_EQ(*quoted, "invoice");
}

TEST(EMailImapQuotingTest, AQuoteIsEscapedRatherThanEndingTheString) {
  // Unescaped, `a" BODY "b` turns SUBJECT "a" BODY "b" into two search terms.
  const auto quoted = ImapQuotable(R"(a" BODY "b)");
  ASSERT_TRUE(quoted.has_value());
  EXPECT_EQ(*quoted, R"(a\" BODY \"b)");
}

TEST(EMailImapQuotingTest, ABackslashIsEscapedToo) {
  const auto quoted = ImapQuotable(R"(back\slash)");
  ASSERT_TRUE(quoted.has_value());
  EXPECT_EQ(*quoted, R"(back\\slash)");
}

TEST(EMailImapQuotingTest, LineBreaksAreRefusedNotEscaped) {
  // A CRLF ends the COMMAND. There is no escaping that makes it safe, so the
  // only correct answer is to refuse to send it.
  EXPECT_FALSE(ImapQuotable("a\r\nA001 LOGOUT").has_value());
  EXPECT_FALSE(ImapQuotable("a\nb").has_value());
  EXPECT_FALSE(ImapQuotable("a\rb").has_value());
}

TEST(EMailImapQuotingTest, ControlCharactersAreRefused) {
  EXPECT_FALSE(ImapQuotable(QString("a") + QChar(0x00) + "b").has_value());
  EXPECT_FALSE(ImapQuotable(QString("a") + QChar(0x7F)).has_value());
}

TEST(EMailImapQuotingTest, NonAsciiIsRefusedBecauseAQuotedStringIs7Bit) {
  // Sending 8-bit bytes without a CHARSET argument -- which vmime cannot emit
  // -- is a protocol violation servers may reject outright. Refusing is
  // honest; silently sending something the server may misread is not.
  EXPECT_FALSE(ImapQuotable(QString::fromUtf8("caf\xC3\xA9")).has_value());
}

TEST(EMailImapQuotingTest, AnEmptyStringIsStillQuotable) {
  const auto quoted = ImapQuotable("");
  ASSERT_TRUE(quoted.has_value());
  EXPECT_TRUE(quoted->empty());
}

TEST(EMailImapQuotingTest, AHostileMessageIdCannotReachTheCommand) {
  // The one that is not about typing. A Message-ID is read out of message
  // bytes on the byte-preserving send path, so it is chosen by whoever wrote
  // that message.
  EXPECT_FALSE(ImapQuotable("x@y\r\nA001 DELETE \"INBOX\"").has_value());

  const auto quoted = ImapQuotable(R"(x"@y)");
  ASSERT_TRUE(quoted.has_value());
  EXPECT_EQ(*quoted, R"(x\"@y)");
}

// --- the certificate belongs to the connection that saw it ------------------
//
// What a verifier observed used to go into one process-global slot that every
// verification in the process wrote to. Two connections in flight -- a
// settings-page probe and a mailbox browser, which is an ordinary thing to
// have at once -- overwrote each other, so the "trust this certificate?"
// question could show one server's fingerprint and pin it to another account.

namespace {

/// One SMTP connection test with the pin under the test's control.
auto TrySmtpWithPin(const QString& pin) -> SmtpAttempt {
  FakeSmtpServer server;
  server.mechanisms = QStringList{"PLAIN"};
  server.use_tls = true;
  if (!server.listen(QHostAddress::LocalHost, 0)) return {};

  ServerThread<FakeSmtpServer> running(&server);

  MailAccountConfig account;
  account.id = "test";
  account.address = "me@example.org";
  account.smtp.enabled = true;
  account.smtp.host = "127.0.0.1";
  account.smtp.port = server.serverPort();
  account.smtp.tls = MailTlsMode::kIMPLICIT;
  account.smtp.username = "user";
  account.smtp.pinned_cert_sha256 = pin;

  EMailSmtpWorker worker;
  SmtpAttempt attempt;
  QObject::connect(&worker, &EMailSmtpWorker::SignalFinished, &worker,
                   [&attempt](quint64, const EMailSendReceipt& receipt) {
                     attempt.accepted = receipt.accepted;
                     attempt.error = receipt.error;
                   });

  // The password the fake accepts, so that anything this test reports is
  // about the certificate and not about the credentials.
  worker.TestConnection(1, account, EMailSecret::CopyFrom("correct-horse"));
  attempt.commands = server.Commands();
  return attempt;
}

}  // namespace

TEST(EMailSmtpNetTest, AnUntrustedCertificateIsRefusedAndNamed) {
  // No pin, and the fake is self-signed: no authority vouches for it.
  const auto attempt = TrySmtpWithPin({});

  EXPECT_FALSE(attempt.accepted);
  ASSERT_TRUE(attempt.error.IsError());
  EXPECT_TRUE(attempt.error.IsPinnable())
      << "an untrusted chain is exactly the case a pin exists for";

  // And it names the certificate THIS connection was offered, which is what
  // makes offering a pin for it honest.
  EXPECT_EQ(attempt.error.cert_fingerprint, FakeSmtpServer::Fingerprint());
  EXPECT_FALSE(attempt.error.cert_summary.isEmpty());
}

TEST(EMailSmtpNetTest, AWrongPinDoesNotExcuseAnUntrustedCertificate) {
  // A pin is a way to trust ONE certificate, not a way to stop checking.
  const auto attempt = TrySmtpWithPin(QString(64, 'a'));

  EXPECT_FALSE(attempt.accepted);
  ASSERT_TRUE(attempt.error.IsError());

  // The fingerprint reported is the server's own, not the one that was asked
  // for -- otherwise the dialog would offer to pin a certificate nobody sent.
  EXPECT_EQ(attempt.error.cert_fingerprint, FakeSmtpServer::Fingerprint());
  EXPECT_NE(attempt.error.cert_fingerprint, QString(64, 'a'));
}

TEST(EMailSmtpNetTest, TheRightPinIsStillAccepted) {
  // The change must not have broken the case that works.
  const auto attempt = TrySmtpWithPin(FakeSmtpServer::Fingerprint());
  EXPECT_TRUE(attempt.accepted) << attempt.error.title.toStdString();
}

TEST(EMailSmtpNetTest, TwoConnectionsDoNotShareOneCertificateSlot) {
  // The actual defect. Both run against their own server, and each error has
  // to describe the server it came from. With a process-global slot the second
  // attempt's verification overwrote the first's before it was ever read.
  const auto untrusted = TrySmtpWithPin({});
  const auto trusted = TrySmtpWithPin(FakeSmtpServer::Fingerprint());

  EXPECT_FALSE(untrusted.accepted);
  EXPECT_TRUE(trusted.accepted) << trusted.error.title.toStdString();

  // The successful one carries no certificate to pin, and the failed one still
  // carries its own.
  EXPECT_TRUE(trusted.error.cert_fingerprint.isEmpty());
  EXPECT_EQ(untrusted.error.cert_fingerprint, FakeSmtpServer::Fingerprint());
}

// --- the Host judges the chain, the module the name and the pin ------------
//
// vmime's own verifier compared issuer and subject NAMES along the chain and
// never checked the leaf's signature, and matched hosts by an unanchored
// suffix comparison. The chain is now the Host's decision (GFSDKTls.h; its
// signature, expiry and purpose checks are tested in PlatformTlsTrustTest).
// What is left here, and tested below against a fake Host, is what the
// module adds: the RFC 6125 name check on a Host's yes, the pin, and keeping
// each of the Host's answers. The tests stand up a throwaway PKI at run time
// and present real chains to the client.

namespace {

using KeyPtr = std::shared_ptr<EVP_PKEY>;
using CertPtr = std::shared_ptr<X509>;

auto NewKey() -> KeyPtr {
  return {EVP_PKEY_Q_keygen(nullptr, nullptr, "EC", "P-256"), EVP_PKEY_free};
}

/// What a test certificate says about itself.
struct CertSpec {
  QString cn;
  /// subjectAltName entries in OpenSSL's syntax, e.g. "DNS:localhost".
  QString san;
  bool ca{false};
  /// Validity window relative to now, in days.
  int from_days{-1};
  int to_days{30};
};

auto Leaf(const QString& cn, const QString& san, int from_days = -1,
          int to_days = 30) -> CertSpec {
  return CertSpec{cn, san, false, from_days, to_days};
}

auto Ca(const QString& cn) -> CertSpec { return CertSpec{cn, {}, true}; }

void AddExtension(X509* cert, X509V3_CTX* ctx, int nid, const char* value) {
  X509_EXTENSION* ext = X509V3_EXT_conf_nid(nullptr, ctx, nid, value);
  ASSERT_NE(ext, nullptr) << value;
  X509_add_ext(cert, ext, -1);
  X509_EXTENSION_free(ext);
}

/**
 * @brief Make a certificate for @p subject_key.
 *
 * @param issuer whose NAME goes in the issuer field; null for self-issued
 * @param signer the key that actually signs it. Normally the issuer's; a
 *   different key is how a forgery is made.
 */
auto Issue(const CertSpec& spec, EVP_PKEY* subject_key, X509* issuer,
           EVP_PKEY* signer) -> CertPtr {
  static long serial = 1;
  CertPtr cert(X509_new(), X509_free);
  X509_set_version(cert.get(), 2);
  ASN1_INTEGER_set(X509_get_serialNumber(cert.get()), serial++);
  X509_gmtime_adj(X509_getm_notBefore(cert.get()), spec.from_days * 86400L);
  X509_gmtime_adj(X509_getm_notAfter(cert.get()), spec.to_days * 86400L);
  X509_set_pubkey(cert.get(), subject_key);

  X509_NAME* name = X509_get_subject_name(cert.get());
  const auto cn = spec.cn.toUtf8();
  X509_NAME_add_entry_by_txt(
      name, "CN", MBSTRING_UTF8,
      reinterpret_cast<const unsigned char*>(cn.constData()), -1, -1, 0);
  X509_set_issuer_name(
      cert.get(), issuer != nullptr ? X509_get_subject_name(issuer) : name);

  X509V3_CTX ctx;
  X509V3_set_ctx_nodb(&ctx);
  X509V3_set_ctx(&ctx, issuer != nullptr ? issuer : cert.get(), cert.get(),
                 nullptr, nullptr, 0);
  if (spec.ca) {
    AddExtension(cert.get(), &ctx, NID_basic_constraints, "critical,CA:TRUE");
    AddExtension(cert.get(), &ctx, NID_key_usage,
                 "critical,keyCertSign,cRLSign");
  } else {
    AddExtension(cert.get(), &ctx, NID_basic_constraints, "critical,CA:FALSE");
    AddExtension(cert.get(), &ctx, NID_ext_key_usage, "serverAuth");
  }
  if (!spec.san.isEmpty()) {
    AddExtension(cert.get(), &ctx, NID_subject_alt_name,
                 spec.san.toUtf8().constData());
  }

  X509_sign(cert.get(), signer, EVP_sha256());
  return cert;
}

auto ToQt(X509* cert) -> QSslCertificate {
  BIO* bio = BIO_new(BIO_s_mem());
  PEM_write_bio_X509(bio, cert);
  char* data = nullptr;
  const long size = BIO_get_mem_data(bio, &data);
  QSslCertificate out(QByteArray(data, static_cast<qsizetype>(size)),
                      QSsl::Pem);
  BIO_free(bio);
  return out;
}

auto KeyPem(EVP_PKEY* key) -> QByteArray {
  BIO* bio = BIO_new(BIO_s_mem());
  PEM_write_bio_PrivateKey(bio, key, nullptr, nullptr, 0, nullptr, nullptr);
  char* data = nullptr;
  const long size = BIO_get_mem_data(bio, &data);
  QByteArray out(data, static_cast<qsizetype>(size));
  BIO_free(bio);
  return out;
}

auto Sha256(const QSslCertificate& cert) -> QString {
  return QString::fromLatin1(cert.digest(QCryptographicHash::Sha256).toHex())
      .toLower();
}

/// A root and an intermediate under it, the root being the only one trusted.
class EMailTlsChainTest : public ::testing::Test {
 protected:
  void SetUp() override {
    root_key_ = NewKey();
    root_ = Issue(Ca("GpgFrontend Test Root"), root_key_.get(), nullptr,
                  root_key_.get());
    inter_key_ = NewKey();
    inter_ = Issue(Ca("GpgFrontend Test Intermediate"), inter_key_.get(),
                   root_.get(), root_key_.get());
    leaf_key_ = NewKey();
  }

  // The fake Host answers "no verifier" unless a test says otherwise.
  void TearDown() override {
    harness::SystemTlsVerdict = GF_TLS_VERDICT_UNAVAILABLE;
    harness::SystemTlsCalls = 0;
  }

  /// Connect to a server presenting @p chain (leaf first, its key leaf_key_).
  auto Connect(const QList<QSslCertificate>& chain, const QString& host,
               const QString& pin = {}) -> SmtpAttempt {
    FakeSmtpServer server;
    server.mechanisms = QStringList{"PLAIN"};
    server.local_chain = chain;
    server.local_key_pem = KeyPem(leaf_key_.get());
    if (!server.listen(QHostAddress::LocalHost, 0)) return {};

    ServerThread<FakeSmtpServer> running(&server);

    MailAccountConfig account;
    account.id = "test";
    account.address = "me@example.org";
    account.smtp.enabled = true;
    account.smtp.host = host;
    account.smtp.port = server.serverPort();
    account.smtp.tls = MailTlsMode::kIMPLICIT;
    account.smtp.username = "user";
    account.smtp.pinned_cert_sha256 = pin;

    EMailSmtpWorker worker;
    SmtpAttempt attempt;
    QObject::connect(&worker, &EMailSmtpWorker::SignalFinished, &worker,
                     [&attempt](quint64, const EMailSendReceipt& receipt) {
                       attempt.accepted = receipt.accepted;
                       attempt.error = receipt.error;
                     });
    worker.TestConnection(1, account, EMailSecret::CopyFrom("correct-horse"));
    attempt.commands = server.Commands();
    attempt.seen_password = server.seen_password;
    return attempt;
  }

  /// A leaf issued by the intermediate, presented with it.
  auto IssuedChain(const CertSpec& spec) -> QList<QSslCertificate> {
    auto leaf = Issue(spec, leaf_key_.get(), inter_.get(), inter_key_.get());
    return {ToQt(leaf.get()), ToQt(inter_.get())};
  }

  KeyPtr root_key_, inter_key_, leaf_key_;
  CertPtr root_, inter_;
};

}  // namespace

TEST_F(EMailTlsChainTest, APinDoesNotExcuseAWrongHost) {
  // Self-signed, pinned, and for another host: the pin makes the leaf
  // trusted, and nothing more.
  auto self = Issue(Leaf("mail.example.org", "DNS:mail.example.org"),
                    leaf_key_.get(), nullptr, leaf_key_.get());
  const auto leaf = ToQt(self.get());
  const auto attempt = Connect({leaf}, "127.0.0.1", Sha256(leaf));
  EXPECT_FALSE(attempt.accepted);
  EXPECT_EQ(attempt.error.category, MailErrorCategory::kTLS_HOSTNAME);
}

TEST_F(EMailTlsChainTest, APinDoesNotExcuseAnExpiredLeaf) {
  auto self = Issue(Leaf("mail", "IP:127.0.0.1", -30, -1), leaf_key_.get(),
                    nullptr, leaf_key_.get());
  const auto leaf = ToQt(self.get());
  const auto attempt = Connect({leaf}, "127.0.0.1", Sha256(leaf));
  EXPECT_FALSE(attempt.accepted);
  EXPECT_EQ(attempt.error.category, MailErrorCategory::kTLS_EXPIRED);
}

TEST_F(EMailTlsChainTest, APinnedSelfSignedLeafIsAccepted) {
  auto self = Issue(Leaf("mail", "IP:127.0.0.1"), leaf_key_.get(), nullptr,
                    leaf_key_.get());
  const auto leaf = ToQt(self.get());
  const auto attempt = Connect({leaf}, "127.0.0.1", Sha256(leaf));
  EXPECT_TRUE(attempt.accepted) << attempt.error.title.toStdString();
}

// --- the Host's answer is final ----------------------------------------------
//
// The Host asks the system's verifier on Windows and macOS, because it knows
// what a copy of its roots cannot: roots loaded on demand, "never trust"
// settings, an authority distrusted from a date on. These tests stand in a
// fake Host and check what the module does with each answer.

namespace {

class EMailSystemTrustTest : public EMailTlsChainTest {
 protected:
  static void SystemSays(int verdict) {
    harness::SystemTlsVerdict = verdict;
    harness::SystemTlsCalls = 0;
  }

  /// A self-signed leaf no root of the module's own vouches for.
  auto SelfSigned(const CertSpec& spec) -> QSslCertificate {
    auto self = Issue(spec, leaf_key_.get(), nullptr, leaf_key_.get());
    return ToQt(self.get());
  }
};

}  // namespace

TEST_F(EMailSystemTrustTest, TheSystemIsAskedAboutWhatTheServerSent) {
  SystemSays(GF_TLS_VERDICT_TRUSTED);
  const auto chain = IssuedChain(Leaf("mail", "IP:127.0.0.1"));
  const auto attempt = Connect(chain, "127.0.0.1");

  EXPECT_TRUE(attempt.accepted) << attempt.error.title.toStdString();
  EXPECT_EQ(harness::SystemTlsCalls.load(), 1);
  QMutexLocker lock(&harness::SystemTlsMutex);
  EXPECT_EQ(harness::SystemTlsLeaf, chain.front().toDer());
  EXPECT_EQ(harness::SystemTlsHost, "127.0.0.1");
}

TEST_F(EMailSystemTrustTest, AHostYesIsEnough) {
  // The module keeps no roots of its own: the Host vouching for the chain is
  // what makes it trusted.
  SystemSays(GF_TLS_VERDICT_TRUSTED);
  const auto attempt =
      Connect({SelfSigned(Leaf("mail", "IP:127.0.0.1"))}, "127.0.0.1");
  EXPECT_TRUE(attempt.accepted) << attempt.error.title.toStdString();
}

TEST_F(EMailSystemTrustTest, AHostYesForAnotherHostIsRefused) {
  // Both checks must agree on the name, so a host matches the same way on
  // every platform.
  SystemSays(GF_TLS_VERDICT_TRUSTED);
  const auto attempt =
      Connect(IssuedChain(Leaf("mail.example.org", "DNS:mail.example.org")),
              "127.0.0.1");
  EXPECT_FALSE(attempt.accepted);
  EXPECT_EQ(attempt.error.category, MailErrorCategory::kTLS_HOSTNAME);
  EXPECT_TRUE(attempt.seen_password.isEmpty());
}

TEST_F(EMailSystemTrustTest, AHostYesForALookAlikeNameIsRefused) {
  // vmime compared names right to left until either ran out, so a
  // certificate for "xlocalhost" matched "localhost" (and "agmx.net" matched
  // "gmx.net").
  SystemSays(GF_TLS_VERDICT_TRUSTED);
  const auto attempt =
      Connect(IssuedChain(Leaf("xlocalhost", "DNS:xlocalhost")), "localhost");
  EXPECT_FALSE(attempt.accepted);
  EXPECT_EQ(attempt.error.category, MailErrorCategory::kTLS_HOSTNAME);
}

TEST_F(EMailSystemTrustTest, TheCommonNameIsIgnoredWhenTheSanNamesAHost) {
  SystemSays(GF_TLS_VERDICT_TRUSTED);
  const auto attempt = Connect(
      IssuedChain(Leaf("localhost", "DNS:mail.example.org")), "localhost");
  EXPECT_FALSE(attempt.accepted);
  EXPECT_EQ(attempt.error.category, MailErrorCategory::kTLS_HOSTNAME);
}

TEST_F(EMailSystemTrustTest, AnUntrustedChainMayBePinned) {
  // The one refusal a user may answer, by trusting this exact certificate.
  SystemSays(GF_TLS_VERDICT_NOT_TRUSTED);
  const auto attempt =
      Connect(IssuedChain(Leaf("mail", "IP:127.0.0.1")), "127.0.0.1");

  EXPECT_FALSE(attempt.accepted);
  EXPECT_EQ(attempt.error.category, MailErrorCategory::kTLS_UNTRUSTED);
  EXPECT_TRUE(attempt.error.IsPinnable());
  EXPECT_FALSE(attempt.error.cert_fingerprint.isEmpty());
  EXPECT_TRUE(attempt.seen_password.isEmpty());
}

TEST_F(EMailSystemTrustTest, ADistrustedCertificateCannotBePinned) {
  SystemSays(GF_TLS_VERDICT_DISTRUSTED);
  const auto attempt =
      Connect(IssuedChain(Leaf("mail", "IP:127.0.0.1")), "127.0.0.1");

  EXPECT_FALSE(attempt.accepted);
  EXPECT_EQ(attempt.error.category, MailErrorCategory::kTLS_HANDSHAKE);
  EXPECT_FALSE(attempt.error.IsPinnable());
  EXPECT_TRUE(attempt.seen_password.isEmpty());
}

TEST_F(EMailSystemTrustTest, DatesAndNamesKeepTheirMeaning) {
  const auto chain = IssuedChain(Leaf("mail", "IP:127.0.0.1"));

  SystemSays(GF_TLS_VERDICT_EXPIRED);
  EXPECT_EQ(Connect(chain, "127.0.0.1").error.category,
            MailErrorCategory::kTLS_EXPIRED);

  SystemSays(GF_TLS_VERDICT_NOT_YET_VALID);
  EXPECT_EQ(Connect(chain, "127.0.0.1").error.category,
            MailErrorCategory::kTLS_EXPIRED);

  SystemSays(GF_TLS_VERDICT_NAME_MISMATCH);
  EXPECT_EQ(Connect(chain, "127.0.0.1").error.category,
            MailErrorCategory::kTLS_HOSTNAME);
}

TEST_F(EMailSystemTrustTest, APinIsNotSecondGuessedByTheSystem) {
  // A pin exists for a certificate no authority vouches for, which the system
  // would refuse by definition. The pinned path still checks dates and name.
  SystemSays(GF_TLS_VERDICT_NOT_TRUSTED);
  const auto leaf = SelfSigned(Leaf("mail", "IP:127.0.0.1"));
  const auto attempt = Connect({leaf}, "127.0.0.1", Sha256(leaf));

  EXPECT_TRUE(attempt.accepted) << attempt.error.title.toStdString();
  EXPECT_EQ(harness::SystemTlsCalls.load(), 0);
}

TEST_F(EMailSystemTrustTest, AHostWithoutAVerifierTrustsNothing) {
  // No answer is a refusal. The module checking the system roots itself
  // would bypass what the system knows.
  SystemSays(GF_TLS_VERDICT_UNAVAILABLE);
  const auto attempt =
      Connect(IssuedChain(Leaf("mail", "IP:127.0.0.1")), "127.0.0.1");

  EXPECT_FALSE(attempt.accepted);
  EXPECT_EQ(attempt.error.category, MailErrorCategory::kTLS_UNTRUSTED);
  EXPECT_TRUE(attempt.error.IsPinnable());
  EXPECT_TRUE(attempt.seen_password.isEmpty());
}
