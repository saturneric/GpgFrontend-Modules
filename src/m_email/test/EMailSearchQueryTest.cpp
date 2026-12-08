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

#include <gtest/gtest.h>

#include "EMailImapWorker.h"
#include "EMailSearchQuery.h"

/**
 * @file EMailSearchQueryTest.cpp
 * @brief The Mailbox's search line: what it parses to, and which loaded rows
 *        it keeps.
 */

namespace {

auto Row() -> EMailMessageSummary {
  EMailMessageSummary r;
  r.subject = "Quarterly report";
  r.from = "Alice Example <alice@example.org>";
  r.to = {"Bob <bob@example.org>"};
  r.cc = {"carol@example.org"};
  r.date = QDateTime(QDate(2026, 3, 15), QTime(12, 0));
  r.size = 30 * 1024;
  return r;
}

}  // namespace

TEST(EMailSearchQueryTest, PlainWordsAndQuotedPhrasesAreWords) {
  const auto q = EMailSearchQuery::Parse(R"(report "Alice Example")");
  EXPECT_EQ(q.words, (QStringList{"report", "Alice Example"}));
  EXPECT_TRUE(q.unknown.isEmpty());
  EXPECT_TRUE(q.Matches(Row()));
  EXPECT_FALSE(EMailSearchQuery::Parse("invoice").Matches(Row()));
}

TEST(EMailSearchQueryTest, KeysNameTheirFieldAndAreCaseInsensitive) {
  const auto q = EMailSearchQuery::Parse(
      R"(FROM:alice to:"carol@" Subject:quarterly body:totals)");
  EXPECT_EQ(q.from, QStringList{"alice"});
  EXPECT_EQ(q.to, QStringList{"carol@"});
  EXPECT_EQ(q.subject, QStringList{"quarterly"});
  EXPECT_EQ(q.body, QStringList{"totals"});
  // body: is the server's to apply; the rest holds for this row.
  EXPECT_TRUE(q.Matches(Row()));
  EXPECT_FALSE(EMailSearchQuery::Parse("from:bob").Matches(Row()));
}

TEST(EMailSearchQueryTest, DatesBoundTheDayEitherSide) {
  EXPECT_TRUE(EMailSearchQuery::Parse("after:2026-03-15").Matches(Row()));
  EXPECT_FALSE(EMailSearchQuery::Parse("after:2026-03-16").Matches(Row()));
  EXPECT_TRUE(EMailSearchQuery::Parse("before:2026-03-16").Matches(Row()));
  EXPECT_FALSE(EMailSearchQuery::Parse("before:2026-03-15").Matches(Row()));
  // Not a date: searched for as typed, and reported.
  const auto q = EMailSearchQuery::Parse("before:soon");
  EXPECT_FALSE(q.before.isValid());
  EXPECT_EQ(q.unknown, QStringList{"before:soon"});
}

TEST(EMailSearchQueryTest, FlagsShapeAndSizeNarrow) {
  auto row = Row();
  row.flagged = true;
  row.protection = EMailListedProtection::kSIGNED;
  EXPECT_TRUE(
      EMailSearchQuery::Parse("is:unread is:flagged is:signed larger:20k")
          .Matches(row));
  EXPECT_FALSE(EMailSearchQuery::Parse("is:read").Matches(row));
  EXPECT_FALSE(EMailSearchQuery::Parse("is:encrypted").Matches(row));
  EXPECT_FALSE(EMailSearchQuery::Parse("larger:1M").Matches(row));
  EXPECT_FALSE(EMailSearchQuery::Parse("has:attachment").Matches(row));
  EMailPartInfo pdf;
  pdf.name = "a.pdf";
  row.structure.attachments.append(pdf);
  EXPECT_TRUE(EMailSearchQuery::Parse("has:attachment").Matches(row));
}

TEST(EMailSearchQueryTest, AnUnknownKeyIsAWordNotAnError) {
  const auto q = EMailSearchQuery::Parse("re:report is:sideways");
  EXPECT_EQ(q.unknown, (QStringList{"re:report", "is:sideways"}));
  EXPECT_EQ(q.words, (QStringList{"re:report", "is:sideways"}));
  EXPECT_FALSE(q.IsEmpty());
}

TEST(EMailSearchQueryTest, TheTextParsesBackToTheSameQuery) {
  const auto text =
      R"(word "two words" from:alice to:"Bob B" after:2026-01-01 is:unread )"
      R"(is:flagged is:encrypted has:attachment larger:2048)";
  const auto q = EMailSearchQuery::Parse(text);
  const auto again = EMailSearchQuery::Parse(q.ToText());
  EXPECT_EQ(again.ToText(), q.ToText());
  EXPECT_EQ(again.words, q.words);
  EXPECT_EQ(again.to, QStringList{"Bob B"});
  EXPECT_EQ(again.larger, 2048);
}

TEST(EMailSearchQueryTest, EmptyAndUtf8AreToldApart) {
  EXPECT_TRUE(EMailSearchQuery::Parse("   ").IsEmpty());
  EXPECT_FALSE(EMailSearchQuery::Parse("café").IsEmpty());
  EXPECT_TRUE(EMailSearchQuery::Parse("café").NeedsUtf8());
  EXPECT_FALSE(EMailSearchQuery::Parse("cafe from:x").NeedsUtf8());
}

TEST(EMailSearchQueryTest, SavedSearchesSurviveTheSetting) {
  const QList<EMailSavedSearch> searches = {
      {"Signed by Alice", "acct", "INBOX", "from:alice is:signed"},
      {"Café", "acct", "Work/Café", "subject:café"},
  };
  const auto back = DecodeSavedSearches(EncodeSavedSearches(searches));
  ASSERT_EQ(back.size(), 2);
  EXPECT_EQ(back.at(1).name, "Café");
  EXPECT_EQ(back.at(1).folder, "Work/Café");
  EXPECT_EQ(back.at(0).query, "from:alice is:signed");
}

TEST(EMailSearchQueryTest, ASavedSearchOfEveryFolderKeepsItsScope) {
  const QList<EMailSavedSearch> searches = {
      {"Everywhere", "acct", "", "is:signed", true},
      {"Here", "acct", "INBOX", "is:signed", false},
  };
  const auto back = DecodeSavedSearches(EncodeSavedSearches(searches));
  ASSERT_EQ(back.size(), 2);
  EXPECT_TRUE(back.at(0).all_folders);
  EXPECT_TRUE(back.at(0).folder.isEmpty());
  EXPECT_FALSE(back.at(1).all_folders);

  // Without a folder, only a search of every folder makes sense.
  EXPECT_TRUE(DecodeSavedSearches(R"([{"name":"x","account":"a","query":"q"}])")
                  .isEmpty());
  // An older entry, from before the scope, is a folder's.
  const auto old = DecodeSavedSearches(
      R"([{"name":"x","account":"a","folder":"INBOX","query":"q"}])");
  ASSERT_EQ(old.size(), 1);
  EXPECT_FALSE(old.front().all_folders);
}

TEST(EMailSearchQueryTest, ASavedSearchMissingAFieldIsLeftOut) {
  const auto back = DecodeSavedSearches(
      R"([{"name":"x","account":"a","folder":"INBOX","query":" "},)"
      R"({"name":"y","account":"a","folder":"INBOX","query":"is:unread"},)"
      R"(3, {"name":"z"}])");
  ASSERT_EQ(back.size(), 1);
  EXPECT_EQ(back.front().name, "y");
  EXPECT_TRUE(DecodeSavedSearches("not json").isEmpty());
}

TEST(EMailSearchQueryTest, WhatTheChecksFoundCanBeAskedFor) {
  const auto q = EMailSearchQuery::Parse("can:decrypt KEY:Missing is:verified");
  EXPECT_TRUE(q.can_decrypt);
  EXPECT_TRUE(q.key_missing);
  EXPECT_TRUE(q.verified);
  EXPECT_TRUE(q.unknown.isEmpty());
  EXPECT_FALSE(q.IsEmpty());
  EXPECT_TRUE(q.NeedsChecks());
  EXPECT_EQ(EMailSearchQuery::Parse(q.ToText()).ToText(), q.ToText())
      << q.ToText().toStdString();

  // The server is asked for what it can find of them.
  EXPECT_TRUE(EMailSearchQuery::Parse("can:decrypt").WantsEncrypted());
  EXPECT_FALSE(EMailSearchQuery::Parse("can:decrypt").WantsSigned());
  EXPECT_TRUE(EMailSearchQuery::Parse("key:missing").WantsSigned());
  EXPECT_TRUE(EMailSearchQuery::Parse("is:verified").WantsSigned());
  EXPECT_FALSE(EMailSearchQuery::Parse("is:unread").NeedsChecks());
}

TEST(EMailSearchQueryTest, ACheckMatchesOnlyWhatWasFound) {
  using S = EMailRowCheck::State;
  const auto decrypt = EMailSearchQuery::Parse("can:decrypt");
  EXPECT_TRUE(decrypt.MatchesCheck({S::kCAN_DECRYPT, {}}));
  EXPECT_FALSE(decrypt.MatchesCheck({S::kNO_SECRET, {}}));
  EXPECT_FALSE(decrypt.MatchesCheck({})) << "not checked yet";
  EXPECT_TRUE(EMailSearchQuery::Parse("key:missing")
                  .MatchesCheck({S::kKEY_MISSING, {}}));
  EXPECT_FALSE(
      EMailSearchQuery::Parse("is:verified").MatchesCheck({S::kBAD, {}}));
  EXPECT_TRUE(EMailSearchQuery::Parse("from:alice").MatchesCheck({}))
      << "a query that asks nothing of the checks";
}
