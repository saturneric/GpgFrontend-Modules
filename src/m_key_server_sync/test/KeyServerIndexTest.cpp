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

#include "KeyServerIndex.h"

TEST(KeyServerIndexTest, EachPubLineOpensAKeyAndItsUidsFollow) {
  const auto keys = ParseHkpIndex(
      "info:1:2\n"
      "pub:0123456789ABCDEF:1:3072:1700000000:1900000000:\n"
      "uid:Alice%20%3Calice%40example.org%3E:1700000000::\n"
      "uid:Alice%20Work:1700000001::r\n"
      "pub:FEDCBA9876543210:19:256:1600000000::re\n"
      "uid:Bob:1600000000::\n");

  ASSERT_EQ(keys.size(), 2);
  const auto& alice = keys[0];
  EXPECT_EQ(alice.keyid, "0123456789ABCDEF");
  EXPECT_EQ(alice.algorithm, "1");
  EXPECT_EQ(alice.algorithm_desc, "RSA");
  EXPECT_EQ(alice.key_size, "3072");
  EXPECT_EQ(alice.key_size_desc, "3072 bits");
  EXPECT_EQ(alice.creation_date, "1700000000");
  EXPECT_EQ(alice.expiration_date, "1900000000");
  EXPECT_EQ(alice.flags_desc, "Valid");
  ASSERT_EQ(alice.uids.size(), 2);
  EXPECT_EQ(alice.uids[0].uid, "Alice <alice@example.org>");
  EXPECT_EQ(alice.uids[0].flags_desc, "Valid");
  EXPECT_EQ(alice.uids[1].uid, "Alice Work");
  EXPECT_EQ(alice.uids[1].flags_desc, "Revoked");

  const auto& bob = keys[1];
  EXPECT_EQ(bob.keyid, "FEDCBA9876543210");
  EXPECT_EQ(bob.algorithm_desc, "ECDSA");
  EXPECT_EQ(bob.key_size_desc, "NIST P-256");
  EXPECT_EQ(bob.flags, "re");
  EXPECT_EQ(bob.flags_desc, "Revoked, Expired");
  ASSERT_EQ(bob.uids.size(), 1);
  EXPECT_EQ(bob.uids[0].uid, "Bob");
}

TEST(KeyServerIndexTest, NothingBeforeTheFirstKeyIsKept) {
  EXPECT_TRUE(ParseHkpIndex({}).isEmpty());
  EXPECT_TRUE(ParseHkpIndex("info:1:0\n").isEmpty());
  EXPECT_TRUE(ParseHkpIndex("uid:Nobody:1::\n").isEmpty());
}

TEST(KeyServerIndexTest, AlgorithmsAndSizesAreDescribed) {
  const auto keys = ParseHkpIndex(
      "pub:A:27:0:1::\n"
      "pub:B:28:456:1::\n"
      "pub:C:99:2048:1::d\n"
      "pub:D:18:cv25519:1::\n");

  ASSERT_EQ(keys.size(), 4);
  EXPECT_EQ(keys[0].algorithm_desc, "Ed25519");
  EXPECT_EQ(keys[0].key_size_desc, "-");  // not "0 bits"
  EXPECT_EQ(keys[1].algorithm_desc, "Ed448");
  EXPECT_EQ(keys[1].key_size_desc, "456 bits");
  EXPECT_EQ(keys[2].algorithm_desc, "Unknown (99)");
  EXPECT_EQ(keys[2].flags_desc, "Disabled");
  EXPECT_EQ(keys[3].algorithm_desc, "ECDH");
  EXPECT_EQ(keys[3].key_size_desc, "Curve25519");
}

TEST(KeyServerIndexTest, EdDsaSizesNameTheirCurve) {
  const auto keys = ParseHkpIndex(
      "pub:A:22:256:1::\n"
      "pub:B:22:255:1::\n"
      "pub:C:22:456:1::\n"
      "pub:D:22:448:1::\n"
      "pub:E:19:256:1::\n");

  ASSERT_EQ(keys.size(), 5);
  EXPECT_EQ(keys[0].key_size_desc, "Ed25519");  // not "NIST P-256"
  EXPECT_EQ(keys[1].key_size_desc, "Ed25519");
  EXPECT_EQ(keys[2].key_size_desc, "Ed448");
  EXPECT_EQ(keys[3].key_size_desc, "Ed448");
  EXPECT_EQ(keys[4].key_size_desc, "NIST P-256");
}

TEST(KeyServerIndexTest, AShortPubLineKeepsItsKeyAndAnEmptyIdDropsIt) {
  const auto keys = ParseHkpIndex(
      "pub:0123456789ABCDEF:1\n"
      "uid:Short:1::\n"
      "pub::1:3072:1::\n"
      "uid:No%20Id:1::\n"
      "pub\n"
      "uid:Bare:1::\n"
      "pub:FEDCBA9876543210:1:3072:1::\n"
      "uid:Full:1::\n");

  ASSERT_EQ(keys.size(), 2);
  EXPECT_EQ(keys[0].keyid, "0123456789ABCDEF");
  EXPECT_EQ(keys[0].algorithm_desc, "RSA");
  EXPECT_EQ(keys[0].key_size_desc, "-");
  EXPECT_TRUE(keys[0].flags.isEmpty());
  ASSERT_EQ(keys[0].uids.size(), 1);
  EXPECT_EQ(keys[0].uids[0].uid, "Short");

  EXPECT_EQ(keys[1].keyid, "FEDCBA9876543210");
  ASSERT_EQ(keys[1].uids.size(), 1);
  EXPECT_EQ(keys[1].uids[0].uid, "Full");
}
