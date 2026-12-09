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
 * disk, what the keys said in memory only, nothing taken for a message at
 * another place on the server, and nothing kept past a keyring change.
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

  /// Where the server keeps the message the test calls @p id, as the session
  /// names it: account, folder, UIDVALIDITY and UID.
  static auto Place(const QString& id, const QString& folder = "INBOX")
      -> QString {
    return QString(kAccount) + "\n" + folder + "\n9\n" + id;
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
  Cache().PutAnswer(Place("a@x"), Row("a@x"), {S::kGOOD, "Alice"});
  Restart();
  const auto answer = Cache().Answer(Place("a@x"), Row("a@x"));
  ASSERT_TRUE(answer.has_value());
  EXPECT_EQ(answer->state, S::kGOOD);
  EXPECT_EQ(answer->detail, QString("Alice"));
}

// Everything a listing says is the sender's to write: a forgery that copies
// a genuine message's Message-ID, date, sender and sizes, but sits at another
// place on the server, gets nothing of the genuine one's verdict, and what is
// found about it leaves the genuine one's alone.
TEST_F(EMailMailboxCacheTest, AForgeryAtAnotherPlaceGetsNothing) {
  Cache().PutAnswer(Place("1"), Row("a@x"), {S::kGOOD, "Alice"});

  EXPECT_FALSE(Cache().Answer(Place("2"), Row("a@x")).has_value());
  EXPECT_FALSE(Cache().Answer(Place("1", "Junk"), Row("a@x")).has_value());
  EXPECT_FALSE(Cache().Answer({}, Row("a@x")).has_value());

  Cache().PutAnswer(Place("2"), Row("a@x"), {S::kBAD, {}});
  Cache().PutAnswer(Place("3"), Row("a@x"), {S::kKEY_MISSING, {}});
  Restart();
  const auto genuine = Cache().Answer(Place("1"), Row("a@x"));
  ASSERT_TRUE(genuine.has_value());
  EXPECT_EQ(genuine->state, S::kGOOD);
  EXPECT_EQ(genuine->detail, QString("Alice"));
  EXPECT_EQ(Cache().Answer(Place("2"), Row("a@x"))->state, S::kBAD);
}

// Two copies of one message, a list copy and the one in Sent, keep a verdict
// each instead of taking each other's place.
TEST_F(EMailMailboxCacheTest, TwoCopiesKeepAVerdictEach) {
  Cache().PutAnswer(Place("7"), Row("a@x", 1000), {S::kGOOD, {}});
  Cache().PutAnswer(Place("7", "Sent"), Row("a@x", 1200), {S::kGOOD, {}});
  EXPECT_TRUE(Cache().Answer(Place("7"), Row("a@x", 1000)).has_value());
  EXPECT_TRUE(Cache().Answer(Place("7", "Sent"), Row("a@x", 1200)).has_value());
}

// At the same place, the facts the listing gives for free have to agree too.
TEST_F(EMailMailboxCacheTest, AnAnswerNeedsTheSameMessage) {
  Cache().PutAnswer(Place("a@x"), Row("a@x"), {S::kGOOD, {}});

  auto size = Row("a@x", 1001);
  EXPECT_FALSE(Cache().Answer(Place("a@x"), size).has_value());
  auto date = Row("a@x");
  date.date = date.date.addSecs(60);
  EXPECT_FALSE(Cache().Answer(Place("a@x"), date).has_value());
  auto from = Row("a@x");
  from.from = "Mallory <alice@example.org>";
  EXPECT_FALSE(Cache().Answer(Place("a@x"), from).has_value());
  auto signature = Row("a@x");
  signature.structure.signature_size = 301;
  EXPECT_FALSE(Cache().Answer(Place("a@x"), signature).has_value());

  EXPECT_TRUE(Cache().Answer(Place("a@x"), Row("a@x")).has_value());
}

TEST_F(EMailMailboxCacheTest, AnswersGoWhereTheirStateBelongs) {
  Cache().PutAnswer(Place("good@x"), Row("good@x"), {S::kGOOD, {}});
  Cache().PutAnswer(Place("caveat@x"), Row("caveat@x"),
                    {S::kCAVEAT, "expired"});
  Cache().PutAnswer(Place("missing@x"), Row("missing@x"),
                    {S::kKEY_MISSING, "0123"});
  Cache().PutAnswer(Place("secret@x"), Row("secret@x"), {S::kCAN_DECRYPT, {}});
  Cache().PutAnswer(Place("error@x"), Row("error@x"), {S::kERROR, {}});
  Cache().PutAnswer(Place("pending@x"), Row("pending@x"), {S::kPENDING, {}});

  // In this run, every answer worth keeping is there.
  EXPECT_EQ(Cache().Answer(Place("missing@x"), Row("missing@x"))->state,
            S::kKEY_MISSING);
  EXPECT_EQ(Cache().Answer(Place("secret@x"), Row("secret@x"))->state,
            S::kCAN_DECRYPT);
  EXPECT_FALSE(Cache().Answer(Place("error@x"), Row("error@x")).has_value());
  EXPECT_FALSE(
      Cache().Answer(Place("pending@x"), Row("pending@x")).has_value());

  // In the next, only the verdicts.
  Restart();
  EXPECT_EQ(Cache().Answer(Place("good@x"), Row("good@x"))->state, S::kGOOD);
  EXPECT_EQ(Cache().Answer(Place("caveat@x"), Row("caveat@x"))->detail,
            QString("expired"));
  EXPECT_FALSE(
      Cache().Answer(Place("missing@x"), Row("missing@x")).has_value());
  EXPECT_FALSE(Cache().Answer(Place("secret@x"), Row("secret@x")).has_value());
}

// A good signature by a key since revoked or deleted is no longer one: a
// keyring change takes every verdict along, in this run and the next.
TEST_F(EMailMailboxCacheTest, AKeyringChangeForgetsTheVerdicts) {
  Cache().PutAnswer(Place("good@x"), Row("good@x"), {S::kGOOD, {}});
  Cache().PutAnswer(Place("missing@x"), Row("missing@x"),
                    {S::kKEY_MISSING, {}});
  Cache().Save();
  EMailMailboxCache::KeyringChanged();
  EXPECT_FALSE(Cache().Answer(Place("good@x"), Row("good@x")).has_value());
  EXPECT_FALSE(
      Cache().Answer(Place("missing@x"), Row("missing@x")).has_value());
  Restart();
  EXPECT_FALSE(Cache().Answer(Place("good@x"), Row("good@x")).has_value());

  // A verdict found after the change is kept as before.
  Cache().PutAnswer(Place("good@x"), Row("good@x"), {S::kGOOD, {}});
  Restart();
  EXPECT_TRUE(Cache().Answer(Place("good@x"), Row("good@x")).has_value());
}

// An account not opened in the run the keyring changed in finds nothing of
// what it kept before.
TEST_F(EMailMailboxCacheTest, AKeyringChangeReachesEveryAccount) {
  auto& other = EMailMailboxCache::Of("account-2");
  other.PutAnswer(Place("a@x"), Row("a@x"), {S::kGOOD, {}});
  other.Save();
  EMailMailboxCache::ResetAll();
  UseDisk();

  Cache().PutAnswer(Place("b@x"), Row("b@x"), {S::kGOOD, {}});
  EMailMailboxCache::KeyringChanged();
  Restart();
  EXPECT_FALSE(EMailMailboxCache::Of("account-2")
                   .Answer(Place("a@x"), Row("a@x"))
                   .has_value());
}

TEST_F(EMailMailboxCacheTest, AVerdictRewritesOneKey) {
  Cache().PutAnswer(Place("a@x"), Row("a@x"), {S::kGOOD, {}});
  Cache().Save();
  writes_ = 0;
  written_.clear();
  Cache().PutAnswer(Place("b@x"), Row("b@x"), {S::kGOOD, {}});
  Cache().Save();
  EXPECT_EQ(writes_, 1) << written_.join(", ").toStdString();
  // The same verdict again writes nothing.
  Cache().PutAnswer(Place("b@x"), Row("b@x"), {S::kGOOD, {}});
  Cache().Save();
  EXPECT_EQ(writes_, 1);
}

TEST_F(EMailMailboxCacheTest, ABucketKeepsItsShareAndTheNewest) {
  // Two per bucket.
  EMailMailboxCache::SetLimits({2 * EMailMailboxCache::kVerdictBuckets, 10, 4});
  // Places that land in one bucket, found as the cache finds them.
  const auto sha256 = [](const QString& text) {
    return QCryptographicHash::hash(text.toUtf8(), QCryptographicHash::Sha256);
  };
  QStringList same;
  int first = -1;
  for (int i = 0; same.size() < 4; ++i) {
    const auto id = QString("m%1@x").arg(i);
    const auto kept = QString::fromLatin1(sha256(Place(id)).toHex().left(32));
    const int b = static_cast<quint8>(sha256(kept).at(0)) %
                  EMailMailboxCache::kVerdictBuckets;
    if (first < 0) first = b;
    if (b == first) same.append(id);
  }
  for (const auto& id : same)
    Cache().PutAnswer(Place(id), Row(id), {S::kGOOD, {}});
  int kept = 0;
  for (const auto& id : same)
    kept += Cache().Answer(Place(id), Row(id)) ? 1 : 0;
  EXPECT_LE(kept, 2);
  EXPECT_TRUE(Cache().Answer(Place(same.last()), Row(same.last())).has_value());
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
  Cache().PutAnswer(Place("a@x"), Row("a@x"), {S::kGOOD, {}});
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
  EXPECT_FALSE(Cache().Answer(Place("a@x"), Row("a@x")).has_value());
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
  Cache().PutAnswer(Place("a@x"), Row("a@x"), {S::kGOOD, {}});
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
  Cache().PutAnswer(Place("a@x"), Row("a@x"), {S::kGOOD, {}});
  Cache().PutAnswer(Place("b@x"), Row("b@x"), {S::kKEY_MISSING, {}});
  Cache().Save();
  ASSERT_FALSE(disk_.isEmpty());

  EMailMailboxCache::ForgetAccount(kAccount);
  // The keyring's mark is every account's, not this one's.
  EXPECT_EQ(disk_.keys(), QStringList{"mailbox/keyring"});
  EXPECT_FALSE(Cache().Answer(Place("a@x"), Row("a@x")).has_value());
  EXPECT_FALSE(Cache().Answer(Place("b@x"), Row("b@x")).has_value());
  EXPECT_FALSE(Cache().Page("INBOX").has_value());
  EXPECT_TRUE(Cache().Folders().isEmpty());
  Cache().Save();
  EXPECT_EQ(disk_.keys(), QStringList{"mailbox/keyring"})
      << "nothing written back";
}

}  // namespace
