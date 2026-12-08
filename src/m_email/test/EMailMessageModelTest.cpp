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

#include <QTimeZone>

#include "EMailMessageModel.h"

/**
 * @file EMailMessageModelTest.cpp
 * @brief The Mailbox's table: columns, threads, the instant filter and the
 *        sorting, without a widget.
 */

namespace {

auto Message(quint64 uid, const QString& id, const QString& subject,
             const QDateTime& date) -> EMailMessageSummary {
  EMailMessageSummary r;
  r.uid = uid;
  r.message_id = id;
  r.subject = subject;
  r.from = QStringLiteral("Alice Example <alice@example.org>");
  r.to = {QStringLiteral("\"Bob B.\" <bob@example.org>"),
          QStringLiteral("carol@example.org")};
  r.date = date;
  r.size = static_cast<qint64>(uid) * 1000;
  r.seen = true;
  return r;
}

auto Day(int d) -> QDateTime {
  return QDateTime(QDate(2026, 3, d), QTime(9, 0), QTimeZone::UTC);
}

/// A conversation: 1 <- 2 <- 3, a stranger 4, and 5 replying to a message
/// that is not on the page.
auto Conversation() -> QList<EMailMessageSummary> {
  auto a = Message(1, "<a@x>", "Plan", Day(1));
  auto b = Message(2, "<b@x>", "Re: Plan", Day(2));
  b.in_reply_to = "a@x";
  b.references = {"a@x"};
  auto c = Message(3, "<c@x>", "Re: Re: Plan", Day(9));
  c.references = {"a@x", "b@x"};  // no In-Reply-To: the chain decides
  auto d = Message(4, "<d@x>", "Lunch", Day(5));
  auto e = Message(5, "<e@x>", "Re: Old", Day(3));
  e.in_reply_to = "gone@x";
  return {a, b, c, d, e};
}

auto UidAt(const QAbstractItemModel& model, int row,
           const QModelIndex& parent = {}) -> quint64 {
  return model.index(row, 0, parent)
      .data(EMailMessageModel::kUidRole)
      .toULongLong();
}

}  // namespace

TEST(EMailMessageModelTest, FlatRowsKeepTheServerOrderAndHaveNoChildren) {
  EMailMessageModel model;
  model.SetRows(Conversation(), false);
  ASSERT_EQ(model.rowCount({}), 5);
  EXPECT_EQ(model.columnCount({}), EMailMessageModel::kCOLUMN_COUNT);
  for (int i = 0; i < 5; ++i) {
    EXPECT_EQ(UidAt(model, i), static_cast<quint64>(i + 1));
    EXPECT_EQ(model.rowCount(model.index(i, 0, {})), 0);
    EXPECT_FALSE(model.parent(model.index(i, 2, {})).isValid());
  }
}

TEST(EMailMessageModelTest, ThreadsFollowInReplyToThenTheReferencesChain) {
  EMailMessageModel model;
  model.SetRows(Conversation(), false);
  model.SetThreaded(true);

  // 1 heads 2, which heads 3; 4 and 5 stand alone, 5's parent not loaded.
  ASSERT_EQ(model.rowCount({}), 3);
  EXPECT_EQ(UidAt(model, 0), 1U);
  EXPECT_EQ(UidAt(model, 1), 4U);
  EXPECT_EQ(UidAt(model, 2), 5U);

  const auto root = model.index(0, 0, {});
  ASSERT_EQ(model.rowCount(root), 1);
  const auto reply = model.index(0, 0, root);
  EXPECT_EQ(reply.data(EMailMessageModel::kUidRole).toULongLong(), 2U);
  EXPECT_EQ(model.parent(reply), root);
  ASSERT_EQ(model.rowCount(reply), 1);
  const auto second = model.index(0, 3, reply);
  EXPECT_EQ(second.data(EMailMessageModel::kUidRole).toULongLong(), 3U);
  EXPECT_EQ(model.parent(second).data(EMailMessageModel::kUidRole), 2U);

  // Back to flat, nothing is left nested.
  model.SetThreaded(false);
  EXPECT_EQ(model.rowCount({}), 5);
}

TEST(EMailMessageModelTest, HeadersThatPointInACircleDoNotLoop) {
  auto a = Message(1, "<a@x>", "A", Day(1));
  a.in_reply_to = "b@x";
  auto b = Message(2, "<b@x>", "B", Day(2));
  b.in_reply_to = "a@x";
  auto self = Message(3, "<s@x>", "Self", Day(3));
  self.in_reply_to = "s@x";

  EMailMessageModel model;
  model.SetThreaded(true);
  model.SetRows({a, b, self}, false);
  // One of the two is the root; the message naming itself is its own root.
  ASSERT_EQ(model.rowCount({}), 2);
  EXPECT_EQ(model.rowCount(model.index(0, 0, {})), 1);
  EXPECT_EQ(UidAt(model, 1), 3U);
  EXPECT_EQ(model.rowCount(model.index(1, 0, {})), 0);
}

TEST(EMailMessageModelTest, AThreadSortsByItsNewestMessage) {
  EMailMessageModel model;
  model.SetRows(Conversation(), false);
  model.SetThreaded(true);
  EMailMessageFilterProxy proxy;
  proxy.setSourceModel(&model);
  proxy.sort(EMailMessageModel::kDATE, Qt::DescendingOrder);

  // Thread 1 started on day 1 but its last reply is day 9: it comes first.
  EXPECT_EQ(UidAt(proxy, 0), 1U);
  EXPECT_EQ(UidAt(proxy, 1), 4U);
  EXPECT_EQ(UidAt(proxy, 2), 5U);
}

// Messages sent at the same moment (a mailing) list newest first, by the
// order the server received them in, like the rest of the list.
TEST(EMailMessageModelTest, TheSameDateSortsByArrival) {
  EMailMessageModel model;
  model.SetRows(
      {Message(7, "<a@x>", "A", Day(1)), Message(8, "<b@x>", "B", Day(1)),
       Message(9, "<c@x>", "C", Day(1))},
      false);
  EMailMessageFilterProxy proxy;
  proxy.setSourceModel(&model);
  proxy.sort(EMailMessageModel::kDATE, Qt::DescendingOrder);
  EXPECT_EQ(UidAt(proxy, 0), 9U);
  EXPECT_EQ(UidAt(proxy, 2), 7U);
}

TEST(EMailMessageModelTest, SubjectsSortWithoutTheirReplyPrefixes) {
  auto a = Message(1, "<a@x>", "Re: banana", Day(1));
  auto b = Message(2, "<b@x>", "apple", Day(2));
  auto c = Message(3, "<c@x>", "FWD: Re: cherry", Day(3));
  EMailMessageModel model;
  model.SetRows({a, b, c}, false);
  EMailMessageFilterProxy proxy;
  proxy.setSourceModel(&model);
  proxy.sort(EMailMessageModel::kSUBJECT, Qt::AscendingOrder);
  EXPECT_EQ(UidAt(proxy, 0), 2U);
  EXPECT_EQ(UidAt(proxy, 1), 1U);
  EXPECT_EQ(UidAt(proxy, 2), 3U);

  proxy.sort(EMailMessageModel::kSIZE, Qt::DescendingOrder);
  EXPECT_EQ(UidAt(proxy, 0), 3U);
}

TEST(EMailMessageModelTest, TheFilterKeepsTheThreadAboveAMatchingReply) {
  EMailMessageModel model;
  auto rows = Conversation();
  rows[2].subject = "Re: Re: Plan, with the budget";
  model.SetRows(rows, false);
  model.SetThreaded(true);
  EMailMessageFilterProxy proxy;
  proxy.setSourceModel(&model);

  proxy.SetQuery(EMailSearchQuery::Parse("budget"));
  ASSERT_EQ(proxy.rowCount({}), 1);
  EXPECT_EQ(UidAt(proxy, 0), 1U);
  EXPECT_EQ(proxy.VisibleCount(), 3);

  proxy.SetQuery(EMailSearchQuery::Parse("lunch"));
  EXPECT_EQ(proxy.VisibleCount(), 1);
  EXPECT_EQ(UidAt(proxy, 0), 4U);

  proxy.SetQuery({});
  EXPECT_EQ(proxy.VisibleCount(), 5);
}

TEST(EMailMessageModelTest, TheCorrespondentIsTheSenderOrTheRecipients) {
  EMailMessageModel model;
  model.SetRows({Message(1, "<a@x>", "x", Day(1))}, false);
  const auto cell = [&model]() {
    return model.index(0, EMailMessageModel::kCORRESPONDENT, {})
        .data(Qt::DisplayRole)
        .toString();
  };
  EXPECT_EQ(cell(), QStringLiteral("Alice Example"));
  EXPECT_EQ(model.headerData(EMailMessageModel::kCORRESPONDENT, Qt::Horizontal,
                             Qt::DisplayRole),
            QStringLiteral("From"));

  int header = 0;
  QObject::connect(&model, &QAbstractItemModel::headerDataChanged,
                   [&header]() { ++header; });
  model.SetShowRecipients(true);
  EXPECT_EQ(header, 1);
  EXPECT_EQ(cell(), QStringLiteral("Bob B., carol@example.org"));
  EXPECT_EQ(model.headerData(EMailMessageModel::kCORRESPONDENT, Qt::Horizontal,
                             Qt::DisplayRole),
            QStringLiteral("To"));
}

TEST(EMailMessageModelTest, TheFolderColumnNamesWhereEachRowIs) {
  EMailMessageModel model;
  auto inbox = Message(1, "<a@x>", "x", Day(1));
  inbox.folder = QStringLiteral("INBOX");
  auto sent = Message(2, "<b@x>", "y", Day(2));
  sent.folder = QStringLiteral("Work/Sent");
  model.SetRows({inbox, sent}, false);
  const auto cell = [&model](int row, int role) {
    return model.index(row, EMailMessageModel::kFOLDER, {}).data(role);
  };
  // Unnamed, a folder shows its path.
  EXPECT_EQ(cell(1, Qt::DisplayRole).toString(), QStringLiteral("Work/Sent"));

  int changed = 0;
  QObject::connect(&model, &QAbstractItemModel::dataChanged,
                   [&changed]() { ++changed; });
  model.SetFolderNames({{QStringLiteral("INBOX"), QStringLiteral("Inbox")},
                        {QStringLiteral("Work/Sent"), QStringLiteral("Sent")}});
  EXPECT_EQ(changed, 2);
  EXPECT_EQ(cell(0, Qt::DisplayRole).toString(), QStringLiteral("Inbox"));
  EXPECT_EQ(cell(1, Qt::DisplayRole).toString(), QStringLiteral("Sent"));
  EXPECT_EQ(cell(1, Qt::ToolTipRole).toString(), QStringLiteral("Work/Sent"));
  EXPECT_EQ(cell(1, EMailMessageModel::kSortRole).toString(),
            QStringLiteral("sent"));
  EXPECT_EQ(model.headerData(EMailMessageModel::kFOLDER, Qt::Horizontal,
                             Qt::DisplayRole),
            QStringLiteral("Folder"));

  // The same names again change nothing.
  model.SetFolderNames({{QStringLiteral("INBOX"), QStringLiteral("Inbox")},
                        {QStringLiteral("Work/Sent"), QStringLiteral("Sent")}});
  EXPECT_EQ(changed, 2);
}

TEST(EMailMessageModelTest, FlagUpdatesChangeOneRowInPlace) {
  EMailMessageModel model;
  model.SetRows(Conversation(), false);
  EXPECT_EQ(model.UnreadCount(), 0);

  QList<QModelIndex> changed;
  int reset = 0;
  QObject::connect(&model, &QAbstractItemModel::dataChanged,
                   [&changed](const QModelIndex& top) { changed.append(top); });
  QObject::connect(&model, &QAbstractItemModel::modelReset,
                   [&reset]() { ++reset; });
  auto updated = Conversation().at(3);
  updated.seen = false;
  updated.flagged = true;
  model.UpdateRows({updated});

  EXPECT_EQ(reset, 0);
  ASSERT_EQ(changed.size(), 1);
  const auto top = changed.at(0);
  EXPECT_EQ(top.data(EMailMessageModel::kUidRole).toULongLong(), 4U);
  EXPECT_TRUE(top.data(EMailMessageModel::kUnreadRole).toBool());
  EXPECT_TRUE(top.data(EMailMessageModel::kFlaggedRole).toBool());
  EXPECT_EQ(model.UnreadCount(), 1);
}

TEST(EMailMessageModelTest, ChecksStayWithTheirMessageAcrossAReload) {
  auto rows = Conversation();
  rows[0].protection = EMailListedProtection::kSIGNED;
  rows[1].protection = EMailListedProtection::kSIGNED;
  rows[3].protection = EMailListedProtection::kENCRYPTED;
  EMailMessageModel model;
  model.SetRows(rows, false);

  const auto text = [&model](quint64 uid) {
    const auto at = model.IndexOf(uid);
    return model.index(at.row(), EMailMessageModel::kPROTECTION, at.parent())
        .data(Qt::DisplayRole)
        .toString();
  };
  EXPECT_EQ(text(1), QStringLiteral("Signed"));
  EXPECT_EQ(text(3), QString());
  EXPECT_EQ(text(4), QStringLiteral("Encrypted"));

  model.SetCheck(1, {EMailRowCheck::State::kGOOD, QStringLiteral("Alice")});
  model.SetCheck(
      2, {EMailRowCheck::State::kKEY_MISSING, QStringLiteral("0x1234ABCD")});
  model.SetCheck(4, {EMailRowCheck::State::kCAN_DECRYPT, {}});
  EXPECT_EQ(text(1), QStringLiteral("Verified"));
  EXPECT_EQ(text(2), QStringLiteral("Signer key missing"));
  EXPECT_EQ(text(4), QStringLiteral("Encrypted to you"));
  EXPECT_EQ(model.VerifiedCount(), 1);

  // Message 2 is gone from the next page; 1 is still there.
  rows.removeAt(1);
  model.SetRows(rows, false);
  EXPECT_EQ(text(1), QStringLiteral("Verified"));
  EXPECT_EQ(model.Check(2).state, EMailRowCheck::State::kUNKNOWN);

  model.ClearChecks();
  EXPECT_EQ(text(1), QStringLiteral("Signed"));
  EXPECT_EQ(model.VerifiedCount(), 0);
}

// A listing replaces everything in one reset: rows, recipients, folder
// names, and the checks, kept only for the rows still listed.
TEST(EMailMessageModelTest, AListingIsTakenInOneReset) {
  EMailMessageModel model;
  model.SetRows(Conversation(), false);
  model.SetCheck(1, {EMailRowCheck::State::kGOOD, QStringLiteral("Alice")});

  int resets = 0;
  int headers = 0;
  QObject::connect(&model, &QAbstractItemModel::modelReset,
                   [&resets]() { ++resets; });
  QObject::connect(&model, &QAbstractItemModel::headerDataChanged,
                   [&headers]() { ++headers; });

  auto sent = Message(7, "<g@x>", "Report", Day(4));
  sent.folder = QStringLiteral("Work/Sent");
  EMailMessageListing listing;
  listing.rows = {sent};
  listing.dimmed = true;
  listing.recipients = true;
  listing.folder_names = {
      {QStringLiteral("Work/Sent"), QStringLiteral("Sent")}};
  listing.checks = {
      {7, {EMailRowCheck::State::kCAN_DECRYPT, {}}},
      {1, {EMailRowCheck::State::kGOOD, QStringLiteral("Alice")}},
  };
  model.SetListing(std::move(listing));

  EXPECT_EQ(resets, 1);
  EXPECT_EQ(headers, 1);
  ASSERT_EQ(model.rowCount({}), 1);
  const auto at = model.IndexOf(7);
  EXPECT_TRUE(at.data(EMailMessageModel::kDimmedRole).toBool());
  EXPECT_EQ(model.index(0, EMailMessageModel::kCORRESPONDENT, {})
                .data(Qt::DisplayRole)
                .toString(),
            QStringLiteral("Bob B., carol@example.org"));
  EXPECT_EQ(model.headerData(EMailMessageModel::kCORRESPONDENT, Qt::Horizontal,
                             Qt::DisplayRole),
            QStringLiteral("To"));
  EXPECT_EQ(model.index(0, EMailMessageModel::kFOLDER, {})
                .data(Qt::DisplayRole)
                .toString(),
            QStringLiteral("Sent"));
  EXPECT_EQ(model.Check(7).state, EMailRowCheck::State::kCAN_DECRYPT);
  EXPECT_EQ(model.Check(1).state, EMailRowCheck::State::kUNKNOWN)
      << "a check for a row no longer listed goes";
}

// The correspondent sorts by what the column shows: the sender, or the
// recipients once the column names them.
TEST(EMailMessageModelTest, TheCorrespondentSortsByWhatItShows) {
  auto a = Message(1, "<a@x>", "x", Day(1));
  a.from = QStringLiteral("Zoe <zoe@example.org>");
  a.to = {QStringLiteral("anna@example.org")};
  auto b = Message(2, "<b@x>", "y", Day(2));
  b.from = QStringLiteral("Adam <adam@example.org>");
  b.to = {QStringLiteral("yves@example.org")};
  EMailMessageModel model;
  model.SetRows({a, b}, false);
  EMailMessageFilterProxy proxy;
  proxy.setSourceModel(&model);
  proxy.sort(EMailMessageModel::kCORRESPONDENT, Qt::AscendingOrder);
  EXPECT_EQ(UidAt(proxy, 0), 2U);

  model.SetShowRecipients(true);
  proxy.sort(EMailMessageModel::kCORRESPONDENT, Qt::AscendingOrder);
  EXPECT_EQ(UidAt(proxy, 0), 1U);
}

TEST(EMailMessageModelTest, ADimmedPageAndAnOpenTabAreRoles) {
  EMailMessageModel model;
  model.SetRows(Conversation(), true);
  EXPECT_TRUE(
      model.index(0, 0, {}).data(EMailMessageModel::kDimmedRole).toBool());
  model.SetInTabs({2});
  EXPECT_TRUE(model.IndexOf(2).data(EMailMessageModel::kInTabRole).toBool());
  EXPECT_FALSE(model.IndexOf(1).data(EMailMessageModel::kInTabRole).toBool());
  model.SetInTabs({1});
  EXPECT_FALSE(model.IndexOf(2).data(EMailMessageModel::kInTabRole).toBool());
  EXPECT_TRUE(model.IndexOf(1).data(EMailMessageModel::kInTabRole).toBool());
  EXPECT_FALSE(model.IndexOf(99).isValid());
}

TEST(EMailMessageModelTest, NewMailIsARoleAndACount) {
  EMailMessageModel model;
  EMailMessageListing listing;
  listing.rows = Conversation();
  listing.fresh = {1, 99};
  model.SetListing(listing);
  EXPECT_TRUE(model.IndexOf(1).data(EMailMessageModel::kNewRole).toBool());
  EXPECT_FALSE(model.IndexOf(2).data(EMailMessageModel::kNewRole).toBool());
  EXPECT_EQ(model.NewCount(), 1) << "a UID not listed is not counted";
}

TEST(EMailMessageModelTest, TheFilterTakesWhatTheChecksFound) {
  auto rows = Conversation();
  for (auto& row : rows) row.protection = EMailListedProtection::kENCRYPTED;
  EMailMessageModel model;
  model.SetRows(rows, false);
  EMailMessageFilterProxy proxy;
  proxy.setSourceModel(&model);
  proxy.SetQuery(EMailSearchQuery::Parse("can:decrypt"));
  EXPECT_EQ(proxy.VisibleCount(), 0) << "nothing checked yet";

  model.SetCheck(rows.at(1).uid, {EMailRowCheck::State::kCAN_DECRYPT, {}});
  model.SetCheck(rows.at(0).uid, {EMailRowCheck::State::kNO_SECRET, {}});
  EXPECT_EQ(proxy.VisibleCount(), 1) << "a row joins once it is checked";
  EXPECT_EQ(model.ToDecryptCount(), rows.at(1).seen ? 0 : 1);
}
