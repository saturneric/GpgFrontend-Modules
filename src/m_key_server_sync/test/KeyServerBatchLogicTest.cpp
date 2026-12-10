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

#include <QJsonDocument>

#include "KeyServerBatchLogic.h"

using KeyServerBatchLogic::BatchKey;

namespace {

auto Key(const QString& fpr, qint64 channel = 0) -> BatchKey {
  return {channel, fpr.right(16), fpr};
}

}  // namespace

TEST(KeyServerBatchLogicTest, OneKeyOrASelectionBecomeOneList) {
  const auto one = KeyServerBatchLogic::Normalise(Key("AAAA"), std::nullopt);
  ASSERT_EQ(one.size(), 1);
  EXPECT_EQ(one.front().fingerprint, "AAAA");

  const auto many = KeyServerBatchLogic::Normalise(
      std::nullopt, QList<BatchKey>{Key("AAAA"), Key("BBBB")});
  ASSERT_EQ(many.size(), 2);
  EXPECT_EQ(many[1].fingerprint, "BBBB");

  EXPECT_TRUE(
      KeyServerBatchLogic::Normalise(std::nullopt, std::nullopt).isEmpty());
}

TEST(KeyServerBatchLogicTest, AKeyNamedTwiceIsActedOnOnceInFirstOrder) {
  // Case and surrounding space do not make a fingerprint a different key.
  const auto keys = KeyServerBatchLogic::Normalise(
      Key("bbbb"), QList<BatchKey>{Key("AAAA"), Key(" BBBB "), Key("AAAA")});
  ASSERT_EQ(keys.size(), 2);
  EXPECT_EQ(keys[0].fingerprint, "bbbb");
  EXPECT_EQ(keys[1].fingerprint, "AAAA");
}

TEST(KeyServerBatchLogicTest, AKeyWithoutAFingerprintIsDropped) {
  const auto keys = KeyServerBatchLogic::Normalise(
      std::nullopt, QList<BatchKey>{Key(""), Key("  "), Key("CCCC")});
  ASSERT_EQ(keys.size(), 1);
  EXPECT_EQ(keys.front().fingerprint, "CCCC");
}

TEST(KeyServerBatchLogicTest, BlocksJoinIntoOneImportOnSeparateLines) {
  const QByteArray a =
      "-----BEGIN PGP PUBLIC KEY BLOCK-----\nA\n"
      "-----END PGP PUBLIC KEY BLOCK-----";
  const QByteArray b =
      "-----BEGIN PGP PUBLIC KEY BLOCK-----\nB\n"
      "-----END PGP PUBLIC KEY BLOCK-----\n";
  const auto joined = KeyServerBatchLogic::JoinForImport({a, "", "  \n", b});
  EXPECT_EQ(joined, a + "\n" + b);
  EXPECT_TRUE(KeyServerBatchLogic::JoinForImport({}).isEmpty());
}

TEST(KeyServerBatchLogicTest, SummariesCountAndListFailures) {
  const auto clean = KeyServerBatchLogic::RefreshSummary(3, 3, {});
  EXPECT_TRUE(clean.contains("3 of 3"));
  EXPECT_FALSE(clean.contains("Failed"));

  const auto partial =
      KeyServerBatchLogic::RefreshSummary(1, 2, {"BBBB: not found"});
  EXPECT_TRUE(partial.contains("1 of 2"));
  EXPECT_TRUE(partial.contains("BBBB: not found"));

  const auto published =
      KeyServerBatchLogic::PublishSummary(2, 2, "keys.openpgp.org", {});
  EXPECT_TRUE(published.contains("2 of 2"));
  EXPECT_TRUE(published.contains("keys.openpgp.org"));
}

// keys.openpgp.org hands out a key whose addresses were never confirmed,
// without them: that it has the key does not make the key findable.
TEST(KeyServerBatchLogicTest, AVksServerHavingTheKeyIsNotCalledPublished) {
  const auto hkp =
      KeyServerBatchLogic::PublishedText("keys.example.org", false);
  EXPECT_TRUE(hkp.contains("published on keys.example.org"));

  const auto vks = KeyServerBatchLogic::PublishedText("keys.openpgp.org", true);
  EXPECT_TRUE(vks.contains("keys.openpgp.org"));
  EXPECT_FALSE(vks.contains("published"));
  EXPECT_TRUE(vks.contains("confirmed"));
}

// The copy a VKS server hands out holds only the confirmed addresses: how
// many it holds is what can be said about finding the key by address.
TEST(KeyServerBatchLogicTest, AVksAnswerSaysHowManyAddressesAreConfirmed) {
  const auto none =
      KeyServerBatchLogic::PublishedText("keys.openpgp.org", true, 0);
  EXPECT_TRUE(none.contains("none of its email addresses")) << none.toStdString();
  EXPECT_FALSE(none.contains("published"));

  const auto two =
      KeyServerBatchLogic::PublishedText("keys.openpgp.org", true, 2);
  EXPECT_TRUE(two.contains("keys.openpgp.org"));
  EXPECT_TRUE(two.contains("2 confirmed")) << two.toStdString();

  // HKP serves what it was given: the count changes nothing there.
  EXPECT_EQ(KeyServerBatchLogic::PublishedText("keys.example.org", false, 0),
            KeyServerBatchLogic::PublishedText("keys.example.org", false));
}

TEST(KeyServerBatchLogicTest, UserIdsAreCountedAcrossTheInspectedBlocks) {
  const auto doc = [](const char* json) {
    return QJsonDocument::fromJson(QByteArray(json)).object();
  };
  EXPECT_EQ(KeyServerBatchLogic::UserIdCountIn(doc(
                R"({"errors":[],"blocks":[{"packets":[{"tag":6},{"tag":13},)"
                R"({"tag":2},{"tag":14},{"tag":2}]},{"packets":[{"tag":6},)"
                R"({"tag":13}]}]})")),
            2);
  EXPECT_EQ(KeyServerBatchLogic::UserIdCountIn(
                doc(R"({"errors":[],"blocks":[{"packets":[{"tag":6}]}]})")),
            0);
  EXPECT_EQ(KeyServerBatchLogic::UserIdCountIn(
                doc(R"({"errors":["not OpenPGP"],"blocks":[]})")),
            std::nullopt);
  EXPECT_EQ(KeyServerBatchLogic::UserIdCountIn(doc(R"({"blocks":[]})")),
            std::nullopt);
}

TEST(KeyServerBatchLogicTest, AnInterruptedBatchSaysHowFarItGot) {
  const auto text = KeyServerBatchLogic::InterruptedSummary(2, 5);
  EXPECT_TRUE(text.contains("2 of 5"));
  EXPECT_TRUE(text.contains("Nothing fetched was imported"));
}

// "The server does not have this key" is an answer, told apart from a real
// failure by the caller, and never shown in the transport's own wording.
TEST(KeyServerBatchLogicTest, NotFoundIsItsOwnPlainAnswer) {
  EXPECT_TRUE(
      KeyServerBatchLogic::IsNotFound(KeyServerBatchLogic::NotFoundText()));
  EXPECT_FALSE(KeyServerBatchLogic::IsNotFound(
      "Error transferring https://keys.openpgp.org/vks/v1/by-fingerprint/X - "
      "server replied: "));
  EXPECT_FALSE(KeyServerBatchLogic::NotFoundText().contains("http"));
}

TEST(KeyServerBatchLogicTest, OnlyAKeyIsAKey) {
  using KeyServerBatchLogic::LooksLikePublicKey;
  EXPECT_TRUE(LooksLikePublicKey(
      "-----BEGIN PGP PUBLIC KEY BLOCK-----\n\nxjMEZ...\n-----END PGP "
      "PUBLIC KEY BLOCK-----\n"));
  // Binary: a public key packet first, new format (0xc6) or old (0x99).
  EXPECT_TRUE(LooksLikePublicKey(QByteArray::fromHex("c633045f")));
  EXPECT_TRUE(LooksLikePublicKey(QByteArray::fromHex("99010d04")));
  // A captive portal's page, an empty answer, or another packet first:
  // not a key, so never imported, cached, or taken for "published".
  EXPECT_FALSE(LooksLikePublicKey(
      "<!DOCTYPE html><html><body>Please log in</body></html>"));
  EXPECT_FALSE(LooksLikePublicKey({}));
  EXPECT_FALSE(LooksLikePublicKey(QByteArray::fromHex("c20b")));
}

TEST(KeyServerBatchLogicTest, ATypedServerAddressIsReadAsItIsMeant) {
  using KeyServerBatchLogic::IsPlainHttpServer;
  using KeyServerBatchLogic::NormaliseServerUrl;
  // A bare host is https, never a silent http.
  EXPECT_EQ(NormaliseServerUrl(" keys.example.org/ "),
            "https://keys.example.org");
  // hkps:// is the https it stands for.
  EXPECT_EQ(NormaliseServerUrl("HKPS://keys.example.org"),
            "https://keys.example.org");
  EXPECT_EQ(NormaliseServerUrl("https://keys.example.org//"),
            "https://keys.example.org");
  EXPECT_TRUE(NormaliseServerUrl("  ").isEmpty());

  // Plain HTTP is said to be, whatever the case it is typed in.
  EXPECT_TRUE(IsPlainHttpServer(NormaliseServerUrl("http://keys.example.org")));
  EXPECT_TRUE(IsPlainHttpServer("HTTP://keys.example.org"));
  EXPECT_FALSE(IsPlainHttpServer(NormaliseServerUrl("keys.example.org")));
  EXPECT_FALSE(
      IsPlainHttpServer(NormaliseServerUrl("hkps://keys.example.org")));
}
