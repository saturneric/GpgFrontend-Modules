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
 * @file The short IMAP jobs an e-mail tab asks for: saving a draft, and the
 * tidying up after a send.
 */

#include <gtest/gtest.h>

#include <QCoreApplication>
#include <QElapsedTimer>
#include <QTcpServer>
#include <QThread>
#include <optional>

#include "EMailFakeImapServer.h"
#include "EMailMailboxTask.h"

namespace {

class TaskServerThread {
 public:
  explicit TaskServerThread(FakeImapServer* server) {
    server->moveToThread(&thread_);
    thread_.start();
  }
  ~TaskServerThread() {
    thread_.quit();
    thread_.wait(5000);
  }

 private:
  QThread thread_;
};

template <typename F>
auto WaitUntil(F done, int ms = 5000) -> bool {
  QElapsedTimer timer;
  timer.start();
  while (!done() && timer.elapsed() < ms) {
    QCoreApplication::processEvents(QEventLoop::AllEvents, 20);
  }
  return done();
}

class EMailMailboxTaskTest : public ::testing::Test {
 protected:
  static void SetUpTestSuite() {
    qRegisterMetaType<MailAccountConfig>("MailAccountConfig");
    qRegisterMetaType<EMailSecretPtr>("EMailSecretPtr");
    qRegisterMetaType<MailError>("MailError");
    qRegisterMetaType<EMailFlag>("EMailFlag");
    qRegisterMetaType<QList<quint64>>("QList<quint64>");
    qRegisterMetaType<EMailDraftSaved>("EMailDraftSaved");
    qRegisterMetaType<EMailDraftSaved::Replaced>("EMailDraftSaved::Replaced");
  }

  void SetUp() override {
    server_.list_drafts = true;
    ASSERT_TRUE(server_.listen(QHostAddress::LocalHost, 0));
    running_ = std::make_unique<TaskServerThread>(&server_);

    account_.id = "acct";
    account_.address = "me@example.org";
    account_.imap.enabled = true;
    account_.imap.host = "127.0.0.1";
    account_.imap.port = server_.serverPort();
    account_.imap.tls = MailTlsMode::kNONE;
    account_.imap.username = "user";
  }

  void TearDown() override { running_.reset(); }

  auto Done() -> EMailMailboxTask::Done {
    return [this](const EMailMailboxTask::Result& r) { result_ = r; };
  }

  FakeImapServer server_;
  std::unique_ptr<TaskServerThread> running_;
  MailAccountConfig account_;
  QObject receiver_;
  std::optional<EMailMailboxTask::Result> result_;
};

TEST_F(EMailMailboxTaskTest, ADraftIsSavedAndTheOldOneReplaced) {
  server_.uidplus = true;
  server_.append_uid = 6;

  EMailMailboxTask::SaveDraft(account_, EMailSecret::CopyFrom("password"),
                              "Subject: x\r\n\r\nbody\r\n", "d@example.org",
                              {"acct", "Drafts", 3, 1}, &receiver_, Done());

  ASSERT_TRUE(WaitUntil([this] { return result_.has_value(); }));
  EXPECT_TRUE(result_->ok) << result_->error.title.toStdString();
  EXPECT_EQ(result_->saved.uid, 6U);
  EXPECT_EQ(result_->saved.replaced, EMailDraftSaved::Replaced::kREMOVED);
  EXPECT_EQ(server_.Commands().filter("UID EXPUNGE 3").size(), 1);
  EXPECT_EQ(server_.Commands().filter("EXPUNGE").size(), 1);
  EXPECT_TRUE(server_.Commands().filter("LOGOUT").size() >= 1);
}

TEST_F(EMailMailboxTaskTest, ADraftOfAnotherAccountIsNotReplaced) {
  server_.uidplus = true;
  // This account's Drafts holds no copy with its Message-ID either.
  server_.search_uids = {};

  EMailMailboxTask::SaveDraft(account_, EMailSecret::CopyFrom("password"),
                              "Subject: x\r\n\r\nbody\r\n", "d@example.org",
                              {"other", "Drafts", 3, 1}, &receiver_, Done());

  ASSERT_TRUE(WaitUntil([this] { return result_.has_value(); }));
  EXPECT_TRUE(result_->ok);
  EXPECT_EQ(result_->saved.replaced, EMailDraftSaved::Replaced::kNONE);
  EXPECT_TRUE(server_.Commands().filter("STORE").isEmpty());
}

TEST_F(EMailMailboxTaskTest, AfterASendTheDraftGoesAndTheOriginalIsAnswered) {
  server_.uidplus = true;

  EMailMailboxTask::AfterSend(account_, EMailSecret::CopyFrom("password"),
                              {"acct", "Drafts", 3, 1}, {"acct", "INBOX", 2, 1},
                              &receiver_, Done());

  ASSERT_TRUE(WaitUntil([this] { return result_.has_value(); }));
  EXPECT_TRUE(result_->ok) << result_->error.title.toStdString();
  EXPECT_EQ(result_->removed, EMailDraftSaved::Replaced::kREMOVED);
  EXPECT_TRUE(result_->answered);
  EXPECT_TRUE(server_.flags.value(2).contains("\\Answered"));
  EXPECT_FALSE(server_.appended);
}

TEST_F(EMailMailboxTaskTest, ARecreatedFolderIsNotMarkedAnswered) {
  server_.uid_validity = 5;

  EMailMailboxTask::AfterSend(account_, EMailSecret::CopyFrom("password"), {},
                              {"acct", "INBOX", 2, 1}, &receiver_, Done());

  ASSERT_TRUE(WaitUntil([this] { return result_.has_value(); }));
  EXPECT_TRUE(result_->ok);
  EXPECT_FALSE(result_->answered);
  EXPECT_FALSE(server_.flags.value(2).contains("\\Answered"));
}

TEST_F(EMailMailboxTaskTest, NoPasswordIsAnAnswerNotAHang) {
  EMailMailboxTask::SaveDraft(account_, EMailSecret::CopyFrom(QString()),
                              "Subject: x\r\n\r\n", {}, {}, &receiver_, Done());

  ASSERT_TRUE(WaitUntil([this] { return result_.has_value(); }));
  EXPECT_FALSE(result_->ok);
  EXPECT_FALSE(server_.appended);
}

TEST_F(EMailMailboxTaskTest, AGoneReceiverIsNotCalled) {
  bool called = false;
  {
    QObject receiver;
    EMailMailboxTask::SaveDraft(
        account_, EMailSecret::CopyFrom("password"), "Subject: x\r\n\r\n", {},
        {}, &receiver,
        [&called](const EMailMailboxTask::Result&) { called = true; });
  }
  // The draft is still saved: the job outlives the tab that asked for it.
  ASSERT_TRUE(WaitUntil([this] { return server_.appended; }));
  WaitUntil([] { return false; }, 300);
  EXPECT_FALSE(called);
}

// At the module's unload a task still waiting on a server is stopped, not
// left on the wire while the application goes away, and says it was stopped.
TEST_F(EMailMailboxTaskTest, AnUnloadStopsATaskStillOnTheWire) {
  QTcpServer silent;
  ASSERT_TRUE(silent.listen(QHostAddress::LocalHost, 0));
  account_.imap.port = silent.serverPort();

  EMailMailboxTask::SaveDraft(account_, EMailSecret::CopyFrom("password"),
                              "Subject: x\r\n\r\n", {}, {}, &receiver_, Done());
  ASSERT_TRUE(WaitUntil([&silent] { return silent.hasPendingConnections(); }));

  QElapsedTimer timer;
  timer.start();
  EMailMailboxTask::StopAll();
  EXPECT_LT(timer.elapsed(), 2000);

  ASSERT_TRUE(WaitUntil([this] { return result_.has_value(); }));
  EXPECT_FALSE(result_->ok);
  EXPECT_EQ(result_->error.category, MailErrorCategory::kCANCELLED)
      << result_->error.title.toStdString();
}

}  // namespace
