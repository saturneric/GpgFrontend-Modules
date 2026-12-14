/**
 * Copyright (C) 2021-2026 Saturneric <eric@bktus.com>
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

#include "KeyServerRouting.h"

using KeyServerList::Capability;

namespace {

auto Entry(const QString& url, bool hkp, bool vks, bool verified)
    -> KeyServerEntry {
  KeyServerEntry entry;
  entry.url = url;
  entry.hkp = hkp;
  entry.vks = vks;
  entry.verified = verified;
  return entry;
}

const auto kVks = QStringLiteral("https://vks.example");
const auto kHkp = QStringLiteral("https://hkp.example");
const auto kNew = QStringLiteral("https://new.example");

}  // namespace

TEST(KeyServerRoutingTest, TheStoredDefaultCountsOnlyWhenListed) {
  const QList<KeyServerEntry> entries{Entry(kVks, false, true, true),
                                      Entry(kHkp, true, false, true)};
  EXPECT_EQ(KeyServerList::ResolveDefaultUrlIn(entries, kHkp), kHkp);
  EXPECT_EQ(KeyServerList::ResolveDefaultUrlIn(entries, kNew), kVks);
  EXPECT_EQ(KeyServerList::ResolveDefaultUrlIn(entries, {}), kVks);
  EXPECT_EQ(KeyServerList::ResolveDefaultUrlIn({}, kHkp),
            KeyServerList::kBuiltInDefaultServer);
}

TEST(KeyServerRoutingTest,
     ASearchStaysOnTheDefaultUnlessItIsKnownNotToSpeakHkp) {
  const QList<KeyServerEntry> entries{Entry(kVks, false, true, true),
                                      Entry(kHkp, true, false, true),
                                      Entry(kNew, false, false, false)};
  EXPECT_EQ(KeyServerList::UrlForIn(entries, kVks, Capability::kAny), kVks);
  // The default is known not to answer HKP: the first server that does.
  EXPECT_EQ(KeyServerList::UrlForIn(entries, kVks, Capability::kHKP), kHkp);
  EXPECT_EQ(KeyServerList::UrlForIn(entries, kHkp, Capability::kHKP), kHkp);
  // Never probed: still the user's choice.
  EXPECT_EQ(KeyServerList::UrlForIn(entries, kNew, Capability::kHKP), kNew);
}

TEST(KeyServerRoutingTest, ASearchFallsBackToAnUnprobedServerThenTheDefault) {
  const QList<KeyServerEntry> unprobed{Entry(kVks, false, true, true),
                                       Entry(kNew, false, false, false)};
  EXPECT_EQ(KeyServerList::UrlForIn(unprobed, kVks, Capability::kHKP), kNew);

  const QList<KeyServerEntry> none{Entry(kVks, false, true, true)};
  EXPECT_EQ(KeyServerList::UrlForIn(none, kVks, Capability::kHKP), kVks);
}

TEST(KeyServerRoutingTest, PublishAndRefreshNeverLeaveTheDefault) {
  const QList<KeyServerEntry> entries{Entry(kVks, true, true, true),
                                      Entry(kHkp, true, false, true),
                                      Entry(kNew, false, false, false)};

  auto route = KeyServerList::SyncRouteIn(entries, kVks);
  EXPECT_EQ(route.url, kVks);
  EXPECT_TRUE(route.vks);  // VKS preferred where the server has it

  route = KeyServerList::SyncRouteIn(entries, kHkp);
  EXPECT_EQ(route.url, kHkp);
  EXPECT_FALSE(route.vks);

  route = KeyServerList::SyncRouteIn(entries, kNew);
  EXPECT_EQ(route.url, kNew);
  EXPECT_TRUE(route.vks);  // nothing known: the better protocol first

  route = KeyServerList::SyncRouteIn({}, KeyServerList::kBuiltInDefaultServer);
  EXPECT_EQ(route.url, KeyServerList::kBuiltInDefaultServer);
  EXPECT_TRUE(route.vks);
}
