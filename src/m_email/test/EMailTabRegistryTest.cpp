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

// The tab's strip reads "Mailbox › Alice › Inbox"; a part not known is left
// out, not shown as an empty step.
TEST(EMailWherePathTest, TheAccountComesBeforeTheFolder) {
  EXPECT_EQ(EMailWherePath("Alice", "Inbox"), QString("Alice \u203A Inbox"));
  EXPECT_EQ(EMailWherePath("Alice", {}), QString("Alice"));
  EXPECT_EQ(EMailWherePath({}, "Inbox"), QString("Inbox"));
  EXPECT_TRUE(EMailWherePath({}, {}).isEmpty());
}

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

TEST_F(EMailTabRegistryTest, EveryTabWithAMessageIsFound) {
  // Opened as received, and decrypted to a tab of its own.
  registry_->Expect(InboxMessage(4));
  QObject received;
  ASSERT_TRUE(registry_->Claim(&received, "<m4@example.org>"));
  EMailTabOrigin decrypted;
  decrypted.message_id = "<m4@example.org>";
  decrypted.account_id = "acct";
  decrypted.decrypted_from = InboxMessage(4).message;
  registry_->Expect(decrypted);
  QObject plain;
  ASSERT_TRUE(registry_->Claim(&plain, "m4@example.org"));

  const auto at = InboxMessage(4).message;
  EXPECT_EQ(registry_->TabsFor(at), (QList<QObject*>{&received, &plain}));
  auto other = at;
  other.account_id = "other";
  EXPECT_TRUE(registry_->TabsFor(other).isEmpty());
  EXPECT_TRUE(registry_->TabsFor(InboxMessage(5).message).isEmpty());
  EXPECT_TRUE(registry_->TabsFor({}).isEmpty());
}

// Another message that says it has the same Message-ID, in the same account,
// is not the one a tab holds: the sender chose the ID.
TEST_F(EMailTabRegistryTest, ASharedMessageIdFindsNoOtherTab) {
  auto mallory = InboxMessage(4);
  mallory.decrypted_from = mallory.message;
  mallory.message = {};
  registry_->Expect(mallory);
  QObject decrypted;
  ASSERT_TRUE(registry_->Claim(&decrypted, "<m4@example.org>"));

  // Alice's message, listed with the very same Message-ID at UID 5.
  EXPECT_TRUE(registry_->TabsFor(InboxMessage(5).message).isEmpty());
  // Nor the same UID under another UIDVALIDITY, or in another folder.
  auto renumbered = InboxMessage(4).message;
  renumbered.uid_validity = 8;
  EXPECT_TRUE(registry_->TabsFor(renumbered).isEmpty());
  auto archived = InboxMessage(4).message;
  archived.folder = "Archive";
  EXPECT_TRUE(registry_->TabsFor(archived).isEmpty());
  EXPECT_EQ(registry_->TabsFor(InboxMessage(4).message),
            QList<QObject*>{&decrypted});
}

TEST_F(EMailTabRegistryTest, AReadingTabIsFoundUntilItCloses) {
  auto origin = InboxMessage(4);
  origin.reading = 3;
  registry_->Expect(origin);
  auto tab = std::make_unique<QObject>();
  ASSERT_TRUE(registry_->Claim(tab.get(), "m4@example.org"));

  EXPECT_EQ(registry_->ReadingTab(3), tab.get());
  EXPECT_EQ(registry_->ReadingTab(4), nullptr);
  // 0 is any other tab, never a reading one.
  EXPECT_EQ(registry_->ReadingTab(0), nullptr);

  tab.reset();
  EXPECT_EQ(registry_->ReadingTab(3), nullptr);
}

TEST_F(EMailTabRegistryTest, AKeptTabStaysKeptAndSaysSoOnce) {
  registry_->Expect(InboxMessage(4));
  QObject tab;
  QObject other;
  ASSERT_TRUE(registry_->Claim(&tab, "m4@example.org"));
  EXPECT_FALSE(registry_->Kept(&tab));

  int changes = 0;
  QObject scope;
  QObject::connect(registry_, &EMailTabRegistry::SignalChanged, &scope,
                   [&changes]() { ++changes; });
  registry_->Keep(&tab);
  registry_->Keep(&tab);
  // A tab the registry does not know is not kept by asking.
  registry_->Keep(&other);

  EXPECT_TRUE(registry_->Kept(&tab));
  EXPECT_FALSE(registry_->Kept(&other));
  EXPECT_EQ(changes, 1);

  // A new origin, as after saving a draft, does not undo it.
  auto saved = InboxMessage(4);
  saved.is_draft = true;
  registry_->SetOrigin(&tab, saved);
  EXPECT_TRUE(registry_->Kept(&tab));
}

// What a restored tab gets back after a restart: where it is in the
// Mailbox and what it answers, but not the one-shot parts.
TEST(EMailTabOriginJsonTest, AnOriginSurvivesTheRecoveryCache) {
  EMailTabOrigin origin;
  origin.message = {"acc-1", "Drafts", 42, 7};
  origin.message_id = "<d@example.org>";
  origin.is_draft = true;
  origin.account_id = "acc-1";
  origin.reply_to = {"acc-1", "INBOX", 9007199254740993ULL, 4000000000U};
  origin.where = EMailWherePath("Alice", "Drafts");
  origin.reply_where = EMailWherePath("Alice", "Inbox");
  origin.answers_encrypted = true;
  origin.answer_keys.recipient_fprs = {"BBBB"};
  origin.answer_keys.signer_fpr = "BBBB";
  origin.message_keys.own_fprs = {"AAAA"};
  origin.reading = 3;
  origin.verification = "checked";

  const auto back = EMailTabOriginFromJson(EMailTabOriginToJson(origin));
  EXPECT_EQ(back.message, origin.message);
  EXPECT_EQ(back.message_id, origin.message_id);
  EXPECT_TRUE(back.is_draft);
  EXPECT_EQ(back.account_id, origin.account_id);
  // A UID past 2^53 and a UIDVALIDITY past 2^31 are not rounded.
  EXPECT_EQ(back.reply_to, origin.reply_to);
  EXPECT_EQ(back.where, origin.where);
  EXPECT_EQ(back.reply_where, origin.reply_where);
  EXPECT_FALSE(back.arrived_encrypted);
  EXPECT_FALSE(back.decrypted_from.IsValid());
  EXPECT_TRUE(back.answers_encrypted);
  EXPECT_EQ(back.answer_keys.recipient_fprs, QStringList{"BBBB"});
  EXPECT_EQ(back.answer_keys.signer_fpr, "BBBB");
  EXPECT_EQ(back.message_keys.own_fprs, QStringList{"AAAA"});
  EXPECT_EQ(back.reading, 0U);
  EXPECT_TRUE(back.verification.isEmpty());
}

TEST(EMailTabOriginJsonTest, ADraftFlagWithoutTheMessageIsDropped) {
  QJsonObject json{{"is_draft", true}, {"account", "acc-1"}};
  const auto origin = EMailTabOriginFromJson(json);
  EXPECT_FALSE(origin.is_draft);
  EXPECT_EQ(origin.account_id, "acc-1");
  EXPECT_TRUE(EMailTabOriginFromJson({}).message_id.isEmpty());
}

}  // namespace
