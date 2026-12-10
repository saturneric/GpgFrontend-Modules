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

#include <QNetworkReply>

#include "KeyServerProbeRules.h"

namespace {

constexpr int kNoError = QNetworkReply::NoError;
constexpr int kHostNotFound = QNetworkReply::HostNotFoundError;

auto Hkp(int status, const QByteArray& body, const QString& type = {})
    -> ProbeVerdict {
  return ClassifyHkpProbe(kNoError, status, type, body);
}

auto Vks(int status, const QByteArray& body, const QString& type = {})
    -> ProbeVerdict {
  return ClassifyVksProbe(kNoError, status, type, body);
}

auto Html() -> QByteArray {
  return "<!DOCTYPE html>\n<html><head><title>404</title></head></html>";
}

// A page long enough to be a document and not a one-line note.
auto LongText() -> QByteArray { return QByteArray(600, 'x'); }

const auto kArmored =
    QByteArray("-----BEGIN PGP PUBLIC KEY BLOCK-----\n\nxjMEZ...\n");

}  // namespace

TEST(KeyServerProbeRulesTest, NoAnswerAtAllIsUnreachable) {
  EXPECT_EQ(ClassifyHkpProbe(kHostNotFound, 0, {}, {}),
            ProbeVerdict::kUnreachable);
  EXPECT_EQ(ClassifyVksProbe(kHostNotFound, 0, {}, {}),
            ProbeVerdict::kUnreachable);
}

TEST(KeyServerProbeRulesTest, AnHkpIndexConforms) {
  EXPECT_EQ(Hkp(200, "info:1:0\n"), ProbeVerdict::kConforms);
  EXPECT_EQ(Hkp(200, "info: 1:2\npub:ABCD:22:256:1:2:\n"),
            ProbeVerdict::kConforms);
  EXPECT_EQ(Hkp(200, "pub:ABCD:1:2048:1::\n"), ProbeVerdict::kConforms);
  EXPECT_EQ(Hkp(200, "\r\n"), ProbeVerdict::kConforms);
}

TEST(KeyServerProbeRulesTest, AnHkpNotFoundNoteConforms) {
  EXPECT_EQ(Hkp(404, "No keys found"), ProbeVerdict::kConforms);
  EXPECT_EQ(Hkp(404, "Not Found", "text/html"), ProbeVerdict::kConforms);
  EXPECT_EQ(Hkp(501, "Not implemented"), ProbeVerdict::kConforms);
}

TEST(KeyServerProbeRulesTest, AWebsiteIsNotAnHkpServer) {
  EXPECT_EQ(Hkp(200, "Welcome to our site"), ProbeVerdict::kNotAKeyServer);
  EXPECT_EQ(Hkp(404, Html()), ProbeVerdict::kNotAKeyServer);
  EXPECT_EQ(Hkp(404, LongText()), ProbeVerdict::kNotAKeyServer);
  EXPECT_EQ(Hkp(500, "error"), ProbeVerdict::kNotAKeyServer);
  // A captive portal answers 200 with its login page for any URL.
  EXPECT_EQ(Hkp(200, Html(), "text/html"), ProbeVerdict::kNotAKeyServer);
  EXPECT_EQ(Hkp(200, "<!-- portal -->\n" + LongText(), "Text/HTML"),
            ProbeVerdict::kNotAKeyServer);
}

TEST(KeyServerProbeRulesTest, OnlyTheHeadOfAnHkpAnswerIsRead) {
  EXPECT_EQ(Hkp(200, QByteArray(5000, 'x') + "\npub:ABCD:1:2048:1::\n"),
            ProbeVerdict::kNotAKeyServer);
  EXPECT_EQ(Hkp(200, QByteArray(100, 'x') + "\npub:ABCD:1:2048:1::\n"),
            ProbeVerdict::kConforms);
}

TEST(KeyServerProbeRulesTest, AVksKeyOrJsonErrorConforms) {
  EXPECT_EQ(Vks(200, kArmored), ProbeVerdict::kConforms);
  EXPECT_EQ(Vks(404, R"({"code":404,"message":"not found"})",
                "Application/JSON; charset=utf-8"),
            ProbeVerdict::kConforms);
  EXPECT_EQ(Vks(400, R"({"code":400})"), ProbeVerdict::kConforms);
  EXPECT_EQ(Vks(404, "No key found"), ProbeVerdict::kConforms);
}

// keys.openpgp.org labels its one-line "No key found for fingerprint" note
// text/html; the body, not the header, decides.
TEST(KeyServerProbeRulesTest, AMislabelledOneLineNoteStillConforms) {
  const QByteArray note = "No key found for fingerprint 0000";
  EXPECT_EQ(Vks(404, note, "text/html; charset=utf-8"),
            ProbeVerdict::kConforms);
  EXPECT_EQ(Hkp(404, note, "text/html"), ProbeVerdict::kConforms);
}

TEST(KeyServerProbeRulesTest, AWebsiteIsNotAVksServer) {
  EXPECT_EQ(Vks(200, "hello"), ProbeVerdict::kNotAKeyServer);
  EXPECT_EQ(Vks(200, Html(), "text/html"), ProbeVerdict::kNotAKeyServer);
  EXPECT_EQ(Vks(404, Html()), ProbeVerdict::kNotAKeyServer);
  EXPECT_EQ(Vks(404, LongText(), "text/html"), ProbeVerdict::kNotAKeyServer);
  EXPECT_EQ(Vks(404, LongText()), ProbeVerdict::kNotAKeyServer);
  // Only a 404 may say "not found" in plain text; a 400 must be JSON.
  EXPECT_EQ(Vks(400, "Bad request"), ProbeVerdict::kNotAKeyServer);
  EXPECT_EQ(Vks(500, R"({"code":500})"), ProbeVerdict::kNotAKeyServer);
}
