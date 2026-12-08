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
 * @file What the Mailbox keeps about an account, and where: a verdict on
 * disk, what the keys said in memory only, and nothing taken for a message
 * that merely shares another's Message-ID.
 */

#include <gtest/gtest.h>

#include <QCryptographicHash>
#include <QHash>

#include "EMailMailboxCache.h"

namespace {

using S = EMailRowCheck::State;

class EMailMailboxCacheTest : public ::testing::Test {
 protected:
  void SetUp() override {
    EMailMailboxCache::ResetAll();
    UseDisk();
  }
  void TearDown() override { EMailMailboxCache::ResetAll(); }

  void UseDisk() {
    EMailMailboxCache::SetStore(
        {[this](const QString& key) { return disk_.value(key); },
         [this](const QString& key, const QString& value) {
           ++writes_;
           written_.append(key);
           disk_.insert(key, value);
         },
         [this](const QString& key) { disk_.remove(key); }});
  }

  /// The application starts again: memory gone, disk kept.
  void Restart() {
    EMailMailboxCache::Of(kAccount).Save();
    EMailMailboxCache::ResetAll();
    UseDisk();
  }

  static auto Cache() -> EMailMailboxCache& {
    return EMailMailboxCache::Of(kAccount);
  }

  static auto Row(const QString& id, qint64 size = 1000)
      -> EMailMessageSummary {
    EMailMessageSummary row;
    row.uid = 7;
    row.seq = 3;
    row.message_id = "<" + id + ">";
    row.subject = "Hello";
    row.from = "Alice <alice@example.org>";
    row.date = QDateTime::fromString("2026-12-01T10:00:00+01:00", Qt::ISODate);
    row.size = size;
    row.structure.protection = EMailListedProtection::kSIGNED;
    row.structure.signature_section = "2";
    row.structure.signature_size = 300;
    return row;
  }

  static constexpr auto kAccount = "account-1";
  QHash<QString, QString> disk_;
  int writes_{0};
  QStringList written_;
};

TEST_F(EMailMailboxCacheTest, AVerdictIsFoundInTheNextRun) {
  Cache().PutAnswer(Row("a@x"), {S::kGOOD, "Alice"});
  Restart();
  const auto answer = Cache().Answer(Row("a@x"));
  ASSERT_TRUE(answer.has_value());
  EXPECT_EQ(answer->state, S::kGOOD);
  EXPECT_EQ(answer->detail, QString("Alice"));
}

TEST_F(EMailMailboxCacheTest, BracketsAndSpacesDoNotMakeAnotherMessage) {
  Cache().PutAnswer(Row("a@x"), {S::kBAD, {}});
  auto row = Row("a@x");
  row.message_id = "  a@x ";
  ASSERT_TRUE(Cache().Answer(row).has_value());
}

// Each fact the listing gives for free has to agree: a forged message
// reusing a genuine one's ID gets nothing of the genuine one's.
TEST_F(EMailMailboxCacheTest, AnAnswerNeedsTheSameMessage) {
  Cache().PutAnswer(Row("a@x"), {S::kGOOD, {}});

  auto size = Row("a@x", 1001);
  EXPECT_FALSE(Cache().Answer(size).has_value());
  auto date = Row("a@x");
  date.date = date.date.addSecs(60);
  EXPECT_FALSE(Cache().Answer(date).has_value());
  auto from = Row("a@x");
  from.from = "Mallory <alice@example.org>";
  EXPECT_FALSE(Cache().Answer(from).has_value());
  auto signature = Row("a@x");
  signature.structure.signature_size = 301;
  EXPECT_FALSE(Cache().Answer(signature).has_value());
  auto none = Row("a@x");
  none.message_id.clear();
  EXPECT_FALSE(Cache().Answer(none).has_value());

  EXPECT_TRUE(Cache().Answer(Row("a@x")).has_value());
}

TEST_F(EMailMailboxCacheTest, AnswersGoWhereTheirStateBelongs) {
  Cache().PutAnswer(Row("good@x"), {S::kGOOD, {}});
  Cache().PutAnswer(Row("caveat@x"), {S::kCAVEAT, "expired"});
  Cache().PutAnswer(Row("missing@x"), {S::kKEY_MISSING, "0123"});
  Cache().PutAnswer(Row("secret@x"), {S::kCAN_DECRYPT, {}});
  Cache().PutAnswer(Row("error@x"), {S::kERROR, {}});
  Cache().PutAnswer(Row("pending@x"), {S::kPENDING, {}});

  // In this run, every answer worth keeping is there.
  EXPECT_EQ(Cache().Answer(Row("missing@x"))->state, S::kKEY_MISSING);
  EXPECT_EQ(Cache().Answer(Row("secret@x"))->state, S::kCAN_DECRYPT);
  EXPECT_FALSE(Cache().Answer(Row("error@x")).has_value());
  EXPECT_FALSE(Cache().Answer(Row("pending@x")).has_value());

  // In the next, only the verdicts.
  Restart();
  EXPECT_EQ(Cache().Answer(Row("good@x"))->state, S::kGOOD);
  EXPECT_EQ(Cache().Answer(Row("caveat@x"))->detail, QString("expired"));
  EXPECT_FALSE(Cache().Answer(Row("missing@x")).has_value());
  EXPECT_FALSE(Cache().Answer(Row("secret@x")).has_value());
}

TEST_F(EMailMailboxCacheTest, AKeyringChangeKeepsTheVerdicts) {
  Cache().PutAnswer(Row("good@x"), {S::kGOOD, {}});
  Cache().PutAnswer(Row("missing@x"), {S::kKEY_MISSING, {}});
  EMailMailboxCache::ForgetKeyAnswersEverywhere();
  EXPECT_TRUE(Cache().Answer(Row("good@x")).has_value());
  EXPECT_FALSE(Cache().Answer(Row("missing@x")).has_value());
}

TEST_F(EMailMailboxCacheTest, AVerdictRewritesOneKey) {
  Cache().PutAnswer(Row("a@x"), {S::kGOOD, {}});
  Cache().Save();
  writes_ = 0;
  written_.clear();
  Cache().PutAnswer(Row("b@x"), {S::kGOOD, {}});
  Cache().Save();
  EXPECT_EQ(writes_, 1) << written_.join(", ").toStdString();
  // The same verdict again writes nothing.
  Cache().PutAnswer(Row("b@x"), {S::kGOOD, {}});
  Cache().Save();
  EXPECT_EQ(writes_, 1);
}

TEST_F(EMailMailboxCacheTest, ABucketKeepsItsShareAndTheNewest) {
  // Two per bucket.
  EMailMailboxCache::SetLimits({2 * EMailMailboxCache::kVerdictBuckets, 10, 4});
  // Message-IDs that land in one bucket, found as the cache finds them.
  QStringList same;
  int first = -1;
  for (int i = 0; same.size() < 4; ++i) {
    const auto id = QString("m%1@x").arg(i);
    const int b =
        static_cast<quint8>(
            QCryptographicHash::hash(id.toUtf8(), QCryptographicHash::Sha256)
                .at(0)) %
        EMailMailboxCache::kVerdictBuckets;
    if (first < 0) first = b;
    if (b == first) same.append(id);
  }
  for (const auto& id : same) Cache().PutAnswer(Row(id), {S::kGOOD, {}});
  int kept = 0;
  for (const auto& id : same) kept += Cache().Answer(Row(id)) ? 1 : 0;
  EXPECT_LE(kept, 2);
  EXPECT_TRUE(Cache().Answer(Row(same.last())).has_value());
}

TEST_F(EMailMailboxCacheTest, OnlyTheStartFolderPageReachesTheDisk) {
  EMailCachedPage page;
  auto row = Row("a@x");
  row.seen = true;
  row.flagged = true;
  row.to = {"Bob <bob@example.org>"};
  row.references = {"r1@x", "r2@x"};
  row.parts = {{"1", "text/plain", "", 12, 1, false},
               {"2", "application/pgp-signature", "sig.asc", 300, 1, true}};
  row.structure.attachments = {row.parts.at(1)};
  row.structure.offers_key = true;
  page.rows = {row};
  page.remaining = 41;
  page.validators.known = true;
  page.validators.uid_validity = 9;
  page.validators.uid_next = 77;
  page.validators.message_count = 42;
  page.validators.highest_mod_seq = 1ULL << 60;

  Cache().PutPage("INBOX", page, true);
  Cache().PutPage("Archive", page, false);
  EXPECT_FALSE(Cache().Page("INBOX")->from_disk) << "this run's";
  Restart();

  EXPECT_FALSE(Cache().Page("Archive").has_value()) << "memory only";
  const auto back = Cache().Page("INBOX");
  ASSERT_TRUE(back.has_value());
  EXPECT_TRUE(back->from_disk);
  EXPECT_EQ(back->remaining, 41);
  EXPECT_EQ(back->validators.uid_validity, 9U);
  EXPECT_EQ(back->validators.highest_mod_seq, 1ULL << 60);
  ASSERT_EQ(back->rows.size(), 1);
  const auto& r = back->rows.front();
  EXPECT_EQ(r.uid, 7U);
  EXPECT_EQ(r.seq, 3U);
  EXPECT_EQ(r.message_id, row.message_id);
  EXPECT_EQ(r.date, row.date);
  EXPECT_EQ(r.date.offsetFromUtc(), 3600);
  EXPECT_TRUE(r.seen);
  EXPECT_TRUE(r.flagged);
  EXPECT_FALSE(r.answered);
  EXPECT_EQ(r.to, row.to);
  EXPECT_EQ(r.references, row.references);
  ASSERT_EQ(r.parts.size(), 2);
  EXPECT_EQ(r.parts.at(1).name, QString("sig.asc"));
  EXPECT_TRUE(r.parts.at(1).attachment);
  EXPECT_EQ(r.structure.protection, EMailListedProtection::kSIGNED);
  EXPECT_EQ(r.structure.signature_size, 300);
  EXPECT_TRUE(r.structure.offers_key);
  EXPECT_EQ(r.structure.attachments.size(), 1);
}

TEST_F(EMailMailboxCacheTest, ADroppedStartPageLeavesTheDisk) {
  EMailCachedPage page;
  page.rows = {Row("a@x")};
  Cache().PutPage("INBOX", page, true);
  Cache().DropPage("INBOX");
  Restart();
  EXPECT_FALSE(Cache().Page("INBOX").has_value());
}

TEST_F(EMailMailboxCacheTest, PagesPastTheCapGoOldestFirst) {
  EMailMailboxCache::SetLimits({100, 100, 2});
  EMailCachedPage page;
  page.rows = {Row("a@x")};
  Cache().PutPage("A", page, false);
  Cache().PutPage("B", page, false);
  Cache().PutPage("C", page, false);
  EXPECT_FALSE(Cache().Page("A").has_value());
  EXPECT_TRUE(Cache().Page("B").has_value());
  EXPECT_TRUE(Cache().Page("C").has_value());
}

TEST_F(EMailMailboxCacheTest, FoldersCountsAndVisitsComeBack) {
  EMailFolderInfo inbox;
  inbox.path = "INBOX";
  inbox.is_inbox = true;
  EMailFolderInfo sent;
  sent.path = "Sent";
  sent.display_name = "Sent";
  sent.is_sent = true;
  Cache().PutFolders({inbox, sent});
  Cache().PutUnseen("INBOX", 5);
  Cache().PutVisitMark("INBOX", "9:120");
  Cache().PutVisitMark("Sent", "9:4");
  Restart();

  const auto folders = Cache().Folders();
  ASSERT_EQ(folders.size(), 2);
  EXPECT_TRUE(folders.at(0).is_inbox);
  EXPECT_TRUE(folders.at(1).is_sent);
  EXPECT_EQ(folders.at(1).display_name, QString("Sent"));
  EXPECT_EQ(Cache().Unseen().value("INBOX"), 5);
  EXPECT_EQ(Cache().VisitMark("INBOX"), QString("9:120"));

  // A folder gone from the server takes what was said about it along.
  Cache().PutFolders({inbox});
  EXPECT_TRUE(Cache().VisitMark("Sent").isEmpty());
  EXPECT_FALSE(Cache().VisitMark("INBOX").isEmpty());
}

TEST_F(EMailMailboxCacheTest, WhatCannotBeReadIsNothing) {
  Cache().PutAnswer(Row("a@x"), {S::kGOOD, {}});
  EMailCachedPage page;
  page.rows = {Row("a@x")};
  Cache().PutPage("INBOX", page, true);
  Cache().Save();
  ASSERT_FALSE(disk_.isEmpty());
  // Damaged, and written by another format.
  for (auto it = disk_.begin(); it != disk_.end(); ++it) {
    it.value() = it.key().endsWith("start_page")
                     ? R"({"v":99,"folder":"INBOX"})"
                     : "{not json";
  }
  EMailMailboxCache::ResetAll();
  UseDisk();
  EXPECT_FALSE(Cache().Answer(Row("a@x")).has_value());
  EXPECT_FALSE(Cache().Page("INBOX").has_value());
  EXPECT_TRUE(Cache().Folders().isEmpty());
}

// Neither the account's id nor a folder's path becomes part of a key: a path
// can hold "..", and a key must stay where it was put.
TEST_F(EMailMailboxCacheTest, KeysNameNeitherAccountNorFolder) {
  EMailFolderInfo odd;
  odd.path = "../../etc";
  Cache().PutFolders({odd});
  EMailCachedPage page;
  page.rows = {Row("a@x")};
  Cache().PutPage(odd.path, page, true);
  Cache().PutAnswer(Row("a@x"), {S::kGOOD, {}});
  Cache().Save();
  ASSERT_FALSE(disk_.isEmpty());
  for (const auto& key : disk_.keys()) {
    EXPECT_TRUE(key.startsWith("mailbox/")) << key.toStdString();
    EXPECT_FALSE(key.contains("..")) << key.toStdString();
    EXPECT_FALSE(key.contains(kAccount)) << key.toStdString();
  }
}

TEST_F(EMailMailboxCacheTest, ForgettingAnAccountLeavesNothing) {
  EMailFolderInfo inbox;
  inbox.path = "INBOX";
  Cache().PutFolders({inbox});
  EMailCachedPage page;
  page.rows = {Row("a@x")};
  Cache().PutPage("INBOX", page, true);
  Cache().PutAnswer(Row("a@x"), {S::kGOOD, {}});
  Cache().PutAnswer(Row("b@x"), {S::kKEY_MISSING, {}});
  Cache().Save();
  ASSERT_FALSE(disk_.isEmpty());

  EMailMailboxCache::ForgetAccount(kAccount);
  EXPECT_TRUE(disk_.isEmpty());
  EXPECT_FALSE(Cache().Answer(Row("a@x")).has_value());
  EXPECT_FALSE(Cache().Answer(Row("b@x")).has_value());
  EXPECT_FALSE(Cache().Page("INBOX").has_value());
  EXPECT_TRUE(Cache().Folders().isEmpty());
  Cache().Save();
  EXPECT_TRUE(disk_.isEmpty()) << "nothing written back";
}

}  // namespace
