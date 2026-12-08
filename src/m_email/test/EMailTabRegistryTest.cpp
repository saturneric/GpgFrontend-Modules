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
 * @file Which tab holds which mailbox message: claimed on load, dropped when
 * the tab goes.
 */

#include <gtest/gtest.h>

#include <QObject>
#include <memory>

#include "EMailTabRegistry.h"

namespace {

auto InboxMessage(quint64 uid) -> EMailTabOrigin {
  EMailTabOrigin origin;
  origin.message = {"acct", "INBOX", uid, 7};
  origin.message_id = "<m" + QString::number(uid) + "@example.org>";
  origin.account_id = "acct";
  origin.where = "Inbox";
  return origin;
}

class EMailTabRegistryTest : public ::testing::Test {
 protected:
  void SetUp() override { registry_->Reset(); }
  void TearDown() override { registry_->Reset(); }

  EMailTabRegistry* registry_ = EMailTabRegistry::Instance();
};

TEST_F(EMailTabRegistryTest, TheTabLoadingTheExpectedMessageClaimsIt) {
  registry_->Expect(InboxMessage(4));
  QObject tab;

  const auto origin = registry_->Claim(&tab, "m4@example.org");

  ASSERT_TRUE(origin);
  EXPECT_EQ(origin->message.uid, 4U);
  EXPECT_EQ(registry_->InTabs("acct", "INBOX"), QSet<quint64>{4});
  EXPECT_TRUE(registry_->InTabs("acct", "Sent").isEmpty());
}

TEST_F(EMailTabRegistryTest, AnotherMessageDoesNotClaimIt) {
  registry_->Expect(InboxMessage(4));
  QObject file_tab;
  QObject tab;

  // A file opened meanwhile, with a message of its own.
  EXPECT_FALSE(registry_->Claim(&file_tab, "<other@example.org>"));
  EXPECT_TRUE(registry_->Claim(&tab, "<m4@example.org>"));
  EXPECT_FALSE(registry_->OriginOf(&file_tab));
}

TEST_F(EMailTabRegistryTest, AReloadKeepsTheOrigin) {
  registry_->Expect(InboxMessage(4));
  QObject tab;
  ASSERT_TRUE(registry_->Claim(&tab, "m4@example.org"));

  // Decrypted in place: the same tab loads other bytes.
  const auto again = registry_->Claim(&tab, QString());
  ASSERT_TRUE(again);
  EXPECT_EQ(again->message.uid, 4U);
}

TEST_F(EMailTabRegistryTest, ANewMessageClaimsAnOriginWithoutAnId) {
  EMailTabOrigin compose;
  compose.account_id = "acct";
  compose.reply_to = {"acct", "INBOX", 4, 7};
  registry_->Expect(compose);
  QObject tab;

  const auto origin = registry_->Claim(&tab, QString());

  ASSERT_TRUE(origin);
  EXPECT_FALSE(origin->message.IsValid());
  EXPECT_EQ(origin->reply_to.uid, 4U);
  // Not a message of the folder: nothing is marked open there.
  EXPECT_TRUE(registry_->InTabs("acct", "INBOX").isEmpty());
}

TEST_F(EMailTabRegistryTest, AClosedTabDropsOut) {
  registry_->Expect(InboxMessage(4));
  auto tab = std::make_unique<QObject>();
  ASSERT_TRUE(registry_->Claim(tab.get(), "m4@example.org"));
  registry_->BindDocument(InboxMessage(4).message, 12);
  EXPECT_EQ(registry_->DocumentOf(InboxMessage(4).message), 12);

  int changes = 0;
  // Ends with the test: the registry outlives it, and a later test's change
  // must not write to this one's stack.
  QObject scope;
  QObject::connect(registry_, &EMailTabRegistry::SignalChanged, &scope,
                   [&changes]() { ++changes; });
  tab.reset();

  EXPECT_GE(changes, 1);
  EXPECT_TRUE(registry_->InTabs("acct", "INBOX").isEmpty());
  EXPECT_EQ(registry_->DocumentOf(InboxMessage(4).message), 0);
}

TEST_F(EMailTabRegistryTest, ASentDraftIsForgotten) {
  auto draft = InboxMessage(9);
  draft.message.folder = "Drafts";
  draft.is_draft = true;
  QObject tab;
  registry_->SetOrigin(&tab, draft);
  EXPECT_EQ(registry_->InTabs("acct", "Drafts"), QSet<quint64>{9});

  registry_->ForgetDraft(draft.message);

  const auto origin = registry_->OriginOf(&tab);
  ASSERT_TRUE(origin);
  EXPECT_FALSE(origin->is_draft);
  EXPECT_FALSE(origin->message.IsValid());
  EXPECT_EQ(origin->account_id, "acct");
  EXPECT_TRUE(registry_->InTabs("acct", "Drafts").isEmpty());
}

}  // namespace
