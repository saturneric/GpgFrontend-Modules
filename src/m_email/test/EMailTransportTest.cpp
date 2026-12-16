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

#include <QCoreApplication>
#include <QJsonDocument>
#include <QSet>
#include <memory>
#include <vmime/exception.hpp>
#include <vmime/net/smtp/SMTPExceptions.hpp>
#include <vmime/security/cert/certificateExpiredException.hpp>
#include <vmime/security/cert/certificateNotTrustedException.hpp>
#include <vmime/security/cert/serverIdentityException.hpp>

#include "EMailAccountModel.h"
#include "EMailAuthNotAttempted.h"
#include "EMailCertificateDistrusted.h"
#include "EMailHelper.h"
#include "EMailNetError.h"
#include "EMailOutgoing.h"

using namespace Qt::StringLiterals;

// ---------------------------------------------------------------------------
// Account model: ports, cleartext policy, page sizes
// ---------------------------------------------------------------------------

TEST(EMailAccountModelTest, SecurityChoiceImpliesTheWellKnownPort) {
  EXPECT_EQ(MailDefaultPort(true, MailTlsMode::kIMPLICIT), 993);
  EXPECT_EQ(MailDefaultPort(true, MailTlsMode::kSTARTTLS), 143);
  EXPECT_EQ(MailDefaultPort(false, MailTlsMode::kIMPLICIT), 465);
  EXPECT_EQ(MailDefaultPort(false, MailTlsMode::kSTARTTLS), 587);
}

TEST(EMailAccountModelTest, ThePortFollowsTheSecurityChoiceAndNothingElse) {
  // There is no port field any more: a port is policy. What matters is that
  // changing the connection kind changes the port, so a port number can never
  // be the thing that decides whether a session is encrypted.
  MailTransportConfig config;
  config.tls = MailTlsMode::kSTARTTLS;
  EXPECT_EQ(config.EffectivePort(true), 143);
  EXPECT_EQ(config.EffectivePort(false), 587);

  config.tls = MailTlsMode::kIMPLICIT;
  EXPECT_EQ(config.EffectivePort(true), 993);
  EXPECT_EQ(config.EffectivePort(false), 465);
}

TEST(EMailAccountModelTest, AStoredPortOverrideIsIgnoredAndNeverWrittenBack) {
  // Accounts written by an earlier build may still carry one. Reading it back
  // must retire it rather than keep a hidden override alive that no part of
  // the interface can show or change.
  const QJsonObject json{{"enabled", true},
                         {"host", "mail.example.org"},
                         {"tls", "starttls"},
                         {"port", 1143},
                         {"username", "someone"}};

  const auto config = MailTransportConfig::FromJson(json);
  EXPECT_EQ(config.EffectivePort(true), 143);
  EXPECT_FALSE(config.ToJson().contains("port"));
}

TEST(EMailAccountModelTest, OnlyLoopbackMayBeSpokenToInTheClear) {
  EXPECT_TRUE(MailHostAllowsCleartext("localhost"));
  EXPECT_TRUE(MailHostAllowsCleartext("127.0.0.1"));
  EXPECT_TRUE(MailHostAllowsCleartext("::1"));

  EXPECT_FALSE(MailHostAllowsCleartext("mail.example.org"));
  EXPECT_FALSE(MailHostAllowsCleartext("192.168.1.10"));
  EXPECT_FALSE(MailHostAllowsCleartext(""));
}

TEST(EMailAccountModelTest, AHostThatMerelyLooksLocalIsStillRemote) {
  // Matching on text rather than parsing the address would hand this one a
  // cleartext session, which is exactly the trick this guards against.
  EXPECT_FALSE(MailHostAllowsCleartext("127.0.0.1.example.org"));
  EXPECT_FALSE(MailHostAllowsCleartext("localhost.example.org"));
  EXPECT_FALSE(MailHostAllowsCleartext("notlocalhost"));
}

TEST(EMailAccountModelTest, AStoredCleartextModeIsRefusedForARemoteHost) {
  // Simulates a settings file edited by hand, or written before the policy
  // existed. Reading it back must not produce a cleartext remote transport.
  QJsonObject json{{"enabled", true},
                   {"host", "mail.example.org"},
                   {"tls", "none"},
                   {"username", "someone"}};

  const auto config = MailTransportConfig::FromJson(json);
  EXPECT_NE(config.tls, MailTlsMode::kNONE);
}

TEST(EMailAccountModelTest, AStoredCleartextModeSurvivesForLoopback) {
  QJsonObject json{{"enabled", true},
                   {"host", "127.0.0.1"},
                   {"tls", "none"},
                   {"username", "someone"}};

  EXPECT_EQ(MailTransportConfig::FromJson(json).tls, MailTlsMode::kNONE);
}

TEST(EMailAccountModelTest, AnUnrecognisedSecurityValueReadsAsTheSafestOne) {
  EXPECT_EQ(MailTlsModeFromString("startls"), MailTlsMode::kIMPLICIT);
  EXPECT_EQ(MailTlsModeFromString(""), MailTlsMode::kIMPLICIT);
  EXPECT_EQ(MailTlsModeFromString("plaintext"), MailTlsMode::kIMPLICIT);
}

TEST(EMailAccountModelTest, PageSizesAreClampedToTheOfferedSet) {
  // No longer configurable either, but the worker still clamps whatever it is
  // handed, so a caller cannot ask a server for an unbounded page.
  EXPECT_EQ(MailClampPageSize(25), 25);
  EXPECT_EQ(MailClampPageSize(200), 200);

  EXPECT_EQ(MailClampPageSize(75), 50);
  EXPECT_EQ(MailClampPageSize(1), 25);
  EXPECT_EQ(MailClampPageSize(100000), 200);
  EXPECT_EQ(MailClampPageSize(-5), 25);
}

TEST(EMailAccountModelTest, AStoredPageSizeIsIgnored) {
  const QJsonObject json{
      {"address", "someone@example.org"},
      {"page_size", 175},
      {"imap", QJsonObject{{"enabled", true}, {"host", "mail.example.org"}}}};

  EXPECT_FALSE(
      MailAccountConfig::FromJson(json).ToJson().contains("page_size"));
}

TEST(EMailAccountModelTest, SerializedAccountsNeverCarryASecret) {
  MailAccountConfig account;
  account.id = "an-id";
  account.address = "someone@example.org";
  account.imap.enabled = true;
  account.imap.host = "imap.example.org";
  account.imap.username = "someone";

  const auto json = account.ToJson();

  // Checked by key rather than by substring: "remember_password" is a boolean
  // preference and belongs here, while a key that actually holds a secret does
  // not. The account record goes into ordinary settings, gets logged and may
  // be exported, so the distinction has to be exact.
  const QStringList forbidden{"password", "secret", "token", "credential",
                              "passphrase"};
  for (const auto& key : json.keys()) {
    EXPECT_FALSE(forbidden.contains(key.toLower()))
        << "account JSON carries a secret-bearing key: " << key.toStdString();
  }

  for (const auto& transport :
       {json.value("imap").toObject(), json.value("smtp").toObject()}) {
    for (const auto& key : transport.keys()) {
      EXPECT_FALSE(forbidden.contains(key.toLower()))
          << "transport JSON carries a secret-bearing key: "
          << key.toStdString();
    }
  }

  // The value side: the account holds a reference, never the secret itself.
  EXPECT_TRUE(json.contains("id"));
}

TEST(EMailAccountModelTest, AnAccountNeedsAnAddressAndOneTransport) {
  MailAccountConfig account;
  EXPECT_FALSE(account.IsUsable());

  account.address = "someone@example.org";
  EXPECT_FALSE(account.IsUsable());

  account.imap.enabled = true;
  EXPECT_FALSE(account.IsUsable());  // no host yet

  account.imap.host = "imap.example.org";
  EXPECT_TRUE(account.IsUsable());
}

TEST(EMailAccountModelTest, EitherTransportAloneIsEnough) {
  MailAccountConfig smtp_only;
  smtp_only.address = "someone@example.org";
  smtp_only.smtp.enabled = true;
  smtp_only.smtp.host = "smtp.example.org";

  // Neither protocol may be required merely because the other is configured.
  EXPECT_TRUE(smtp_only.IsUsable());
  EXPECT_FALSE(smtp_only.imap.enabled);
}

// ---------------------------------------------------------------------------
// Envelope construction and BCC
// ---------------------------------------------------------------------------

TEST(EMailOutgoingTest, AddressesAreReducedToAddrSpec) {
  EXPECT_EQ(MailAddressOnly("Someone <a@example.org>"), "a@example.org");
  EXPECT_EQ(MailAddressOnly("  a@example.org "), "a@example.org");
  EXPECT_EQ(MailAddressOnly(""), "");
}

TEST(EMailOutgoingTest, RecipientsAreDeduplicatedCaseInsensitively) {
  const auto result =
      MailDedupeAddresses({"A@example.org", "a@example.org",
                           "Someone <A@EXAMPLE.ORG>", "b@example.org"});

  ASSERT_EQ(result.size(), 2);
  EXPECT_EQ(result.at(0), "A@example.org");
  EXPECT_EQ(result.at(1), "b@example.org");
}

TEST(EMailOutgoingTest, BccReachesTheEnvelopeButNeverTheMessage) {
  EMailMetaData meta;
  meta.from = "Sender <sender@example.org>";
  meta.to = {"to@example.org"};
  meta.cc = {"cc@example.org"};
  meta.subject = "Hello";

  EMailComposeState compose;
  compose.bcc = {"blind@example.org"};

  EMailOutgoingMessage out;
  ASSERT_EQ(FreezeOutgoing(meta, compose, "body", {}, {}, out),
            EMailFreezeResult::kOK);

  EXPECT_TRUE(out.envelope_rcpt.contains("blind@example.org"));
  EXPECT_TRUE(out.blind_rcpt.contains("blind@example.org"));

  // The whole point of BCC: it must not be derivable from the bytes anyone
  // receives.
  const auto text = QString::fromUtf8(out.eml).toLower();
  EXPECT_FALSE(text.contains("bcc:"));
  EXPECT_FALSE(text.contains("blind@example.org"));
}

TEST(EMailOutgoingTest, ABlindRecipientWhoIsAlsoVisibleIsNotReportedAsBlind) {
  EMailMetaData meta;
  meta.from = "sender@example.org";
  meta.to = {"both@example.org"};

  EMailComposeState compose;
  compose.bcc = {"both@example.org"};

  EMailOutgoingMessage out;
  ASSERT_EQ(FreezeOutgoing(meta, compose, "body", {}, {}, out),
            EMailFreezeResult::kOK);

  // One copy, and describing them as blind would be wrong -- everyone can see
  // them in To.
  EXPECT_EQ(out.envelope_rcpt.size(), 1);
  EXPECT_TRUE(out.blind_rcpt.isEmpty());
}

TEST(EMailOutgoingTest, ABlindOnlyMessageStillHasAnEnvelope) {
  EMailMetaData meta;
  meta.from = "sender@example.org";

  EMailComposeState compose;
  compose.bcc = {"blind@example.org"};

  EMailOutgoingMessage out;
  ASSERT_EQ(FreezeOutgoing(meta, compose, "body", {}, {}, out),
            EMailFreezeResult::kOK);
  EXPECT_EQ(out.envelope_rcpt.size(), 1);
}

TEST(EMailOutgoingTest, ASenderAndARecipientAreBothRequired) {
  EMailMetaData meta;
  EMailComposeState compose;
  EMailOutgoingMessage out;

  EXPECT_EQ(FreezeOutgoing(meta, compose, "body", {}, {}, out),
            EMailFreezeResult::kNO_SENDER);

  meta.from = "sender@example.org";
  EXPECT_EQ(FreezeOutgoing(meta, compose, "body", {}, {}, out),
            EMailFreezeResult::kNO_RECIPIENT);
}

// ---------------------------------------------------------------------------
// Message-ID
// ---------------------------------------------------------------------------

TEST(EMailOutgoingTest, AFrozenMessageCarriesAStableMessageId) {
  EMailMetaData meta;
  meta.from = "sender@example.org";
  meta.to = {"to@example.org"};

  EMailOutgoingMessage out;
  ASSERT_EQ(FreezeOutgoing(meta, {}, "body", {}, {}, out),
            EMailFreezeResult::kOK);

  ASSERT_FALSE(out.message_id.isEmpty());

  // The identifier we keep has to be the one actually written into the bytes,
  // or a later Sent-folder search looks for something that was never sent.
  EXPECT_EQ(MailExtractMessageId(out.eml), out.message_id);
}

TEST(EMailOutgoingTest, TheMessageIdUsesTheSenderDomainAndNotTheHostname) {
  const auto id = MailGenerateMessageId("Someone <user@example.org>");
  EXPECT_TRUE(id.endsWith("@example.org"));
}

TEST(EMailOutgoingTest, AnAlreadySerializedMessageIsReusedByteForByte) {
  const QByteArray original =
      "From: sender@example.org\r\n"
      "To: to@example.org\r\n"
      "Message-ID: <kept@example.org>\r\n"
      "Subject: Signed\r\n"
      "\r\n"
      "body\r\n";

  EMailMetaData meta;
  meta.from = "sender@example.org";
  meta.to = {"to@example.org"};

  EMailOutgoingMessage out;
  ASSERT_EQ(FreezeOutgoing(meta, {}, "ignored", {}, original, out),
            EMailFreezeResult::kOK);

  // Byte preservation: a PGP/MIME signature covers exactly these octets, so
  // re-serializing would invalidate it.
  EXPECT_EQ(out.eml, original);
  EXPECT_EQ(out.message_id, "kept@example.org");
}

TEST(EMailOutgoingTest, AReusedMessageLosesItsBccHeaderAndNothingElse) {
  // A loaded message that carries a Bcc header is reused as it is, so the
  // header used to go out to every recipient. It is the top-level header, so
  // no signature covers it and removing it voids nothing.
  const QByteArray head =
      "From: sender@example.org\r\n"
      "To: to@example.org\r\n";
  const QByteArray tail =
      "Message-ID: <kept@example.org>\r\n"
      "Subject: Signed\r\n"
      "\r\n"
      "Bcc: this line is body text, not a header\r\n";
  const QByteArray original = head +
                              "Bcc: hidden@example.org,\r\n"
                              "\tother@example.org\r\n"
                              "resent-bcc: also@example.org\r\n" +
                              tail;

  EMailMetaData meta;
  meta.from = "sender@example.org";
  meta.to = {"to@example.org"};
  EMailComposeState compose;
  compose.bcc = {"hidden@example.org", "other@example.org"};

  EMailOutgoingMessage out;
  ASSERT_EQ(FreezeOutgoing(meta, compose, "ignored", {}, original, out),
            EMailFreezeResult::kOK);

  EXPECT_EQ(out.eml, head + tail);
  EXPECT_EQ(out.message_id, "kept@example.org");
  EXPECT_TRUE(out.envelope_rcpt.contains("hidden@example.org"));
}

TEST(EMailOutgoingTest, AReusedMessageGoesOutWithCrlfLineEndings) {
  const QByteArray original =
      "From: sender@example.org\n"
      "To: to@example.org\n"
      "\n"
      "body\r\n"
      "more\n";
  EMailMetaData meta;
  meta.from = "sender@example.org";
  meta.to = {"to@example.org"};

  EMailOutgoingMessage out;
  ASSERT_EQ(FreezeOutgoing(meta, {}, "ignored", {}, original, out),
            EMailFreezeResult::kOK);
  EXPECT_EQ(out.eml, QByteArray("From: sender@example.org\r\n"
                                "To: to@example.org\r\n"
                                "\r\n"
                                "body\r\n"
                                "more\r\n"));
}

TEST(EMailOutgoingTest, AFrozenMessageSaysWhetherItIsProtected) {
  EMailMetaData meta;
  meta.from = "sender@example.org";
  meta.to = {"to@example.org"};

  EMailOutgoingMessage out;
  ASSERT_EQ(FreezeOutgoing(meta, {}, "body", {}, {}, out),
            EMailFreezeResult::kOK);
  EXPECT_FALSE(out.encrypted);
  EXPECT_FALSE(out.is_signed);

  const QByteArray encrypted =
      "From: sender@example.org\r\n"
      "To: to@example.org\r\n"
      "Content-Type: multipart/encrypted;\r\n"
      " protocol=\"application/pgp-encrypted\"; boundary=\"b\"\r\n"
      "\r\n"
      "--b--\r\n";
  ASSERT_EQ(FreezeOutgoing(meta, {}, "ignored", {}, encrypted, out),
            EMailFreezeResult::kOK);
  EXPECT_TRUE(out.encrypted);
  EXPECT_EQ(MailTopLevelType("Subject: x\r\n\r\nbody"), "text/plain");
}

TEST(EMailOutgoingTest, ABareLfHeaderEndsAtItsFirstBlankLine) {
  const QByteArray original =
      "From: sender@example.org\n"
      "Bcc: hidden@example.org\n"
      "\n"
      "> Message-ID: <quoted@example.org>\n";
  EXPECT_EQ(MailStripBlindCopyHeaders(original),
            QByteArray("From: sender@example.org\n\n"
                       "> Message-ID: <quoted@example.org>\n"));
  EXPECT_TRUE(MailExtractMessageId("From: a@example.org\n\n"
                                   "Message-ID: <body@example.org>\n")
                  .isEmpty());
}

TEST(EMailOutgoingTest, SendingAnEncryptedMessageWithBlindRecipientsAsksFirst) {
  // An encrypted message names every recipient key ID, so a blind recipient
  // whose key was used is visible to all. That is asked about before sending.
  const QByteArray encrypted =
      "From: a@example.org\r\n"
      "To: b@example.org\r\n"
      "MIME-Version: 1.0\r\n"
      "Content-Type: multipart/encrypted; "
      "protocol=\"application/pgp-encrypted\"; boundary=\"b\"\r\n"
      "\r\n"
      "--b\r\n"
      "Content-Type: application/pgp-encrypted\r\n"
      "\r\n"
      "Version: 1\r\n"
      "--b\r\n"
      "Content-Type: application/octet-stream\r\n"
      "\r\n"
      "-----BEGIN PGP MESSAGE-----\r\n"
      "-----END PGP MESSAGE-----\r\n"
      "--b--\r\n";

  EXPECT_TRUE(
      CheckBeforeSend(encrypted, {"hidden@example.org"}).needs_confirmation);
  EXPECT_FALSE(CheckBeforeSend(encrypted, {}).needs_confirmation);
}

TEST(EMailOutgoingTest, ThePlainBlindRecipientNoteDoesNotStopASend) {
  const QByteArray plain =
      "From: a@example.org\r\n"
      "To: b@example.org\r\n"
      "MIME-Version: 1.0\r\n"
      "Content-Type: text/plain\r\n"
      "\r\n"
      "hi\r\n";
  EXPECT_FALSE(
      CheckBeforeSend(plain, {"hidden@example.org"}).needs_confirmation);
}

TEST(EMailOutgoingTest, AnUnencryptedAnswerToEncryptedMailAsksFirst) {
  const QByteArray plain =
      "From: a@example.org\r\n"
      "To: b@example.org\r\n"
      "MIME-Version: 1.0\r\n"
      "Content-Type: text/plain\r\n"
      "\r\n"
      "> the secret plan\r\n";
  const QByteArray encrypted =
      "From: a@example.org\r\n"
      "To: b@example.org\r\n"
      "MIME-Version: 1.0\r\n"
      "Content-Type: multipart/encrypted; "
      "protocol=\"application/pgp-encrypted\"; boundary=\"b\"\r\n"
      "\r\n"
      "--b\r\n"
      "Content-Type: application/pgp-encrypted\r\n"
      "\r\n"
      "Version: 1\r\n"
      "--b\r\n"
      "Content-Type: application/octet-stream\r\n"
      "\r\n"
      "-----BEGIN PGP MESSAGE-----\r\n"
      "-----END PGP MESSAGE-----\r\n"
      "--b--\r\n";
  const QByteArray inline_encrypted =
      "From: a@example.org\r\n"
      "To: b@example.org\r\n"
      "Content-Type: text/plain\r\n"
      "\r\n"
      "-----BEGIN PGP MESSAGE-----\r\n"
      "-----END PGP MESSAGE-----\r\n";

  const auto check = CheckBeforeSend(plain, {}, true);
  EXPECT_TRUE(check.needs_confirmation);
  ASSERT_EQ(check.risks.size(), 1);
  EXPECT_TRUE(check.risks.first().contains("Not encrypted"));

  EXPECT_FALSE(CheckBeforeSend(encrypted, {}, true).needs_confirmation);
  EXPECT_FALSE(CheckBeforeSend(inline_encrypted, {}, true).needs_confirmation);
  // A message that answers nothing encrypted is not stopped.
  EXPECT_FALSE(CheckBeforeSend(plain, {}).needs_confirmation);
}

// What decides whether a draft that has to stay private may be kept on the
// server: the message as a whole is a ciphertext, nothing less.
TEST(EMailOutgoingTest, OnlyAWhollyEncryptedDraftMayBeKeptOnTheServer) {
  const QByteArray pgp_mime =
      "From: a@example.org\r\n"
      "To: b@example.org\r\n"
      "MIME-Version: 1.0\r\n"
      "Content-Type: multipart/encrypted; "
      "protocol=\"application/pgp-encrypted\"; boundary=\"b\"\r\n"
      "\r\n"
      "--b\r\n"
      "Content-Type: application/pgp-encrypted\r\n"
      "\r\n"
      "Version: 1\r\n"
      "--b\r\n"
      "Content-Type: application/octet-stream\r\n"
      "\r\n"
      "-----BEGIN PGP MESSAGE-----\r\n"
      "-----END PGP MESSAGE-----\r\n"
      "--b--\r\n";
  const QByteArray inline_encrypted =
      "From: a@example.org\r\n"
      "To: b@example.org\r\n"
      "Content-Type: text/plain\r\n"
      "\r\n"
      "-----BEGIN PGP MESSAGE-----\r\n"
      "-----END PGP MESSAGE-----\r\n";
  const QByteArray plain =
      "From: a@example.org\r\n"
      "To: b@example.org\r\n"
      "Content-Type: text/plain\r\n"
      "\r\n"
      "> the secret plan\r\n";
  // A quoted ciphertext under plain text is not a ciphertext.
  const QByteArray quoting =
      "From: a@example.org\r\n"
      "To: b@example.org\r\n"
      "Content-Type: text/plain\r\n"
      "\r\n"
      "> the secret plan\r\n"
      "-----BEGIN PGP MESSAGE-----\r\n"
      "-----END PGP MESSAGE-----\r\n";
  // An encrypted part beside a plain one.
  const QByteArray mixed =
      "From: a@example.org\r\n"
      "To: b@example.org\r\n"
      "MIME-Version: 1.0\r\n"
      "Content-Type: multipart/mixed; boundary=\"m\"\r\n"
      "\r\n"
      "--m\r\n"
      "Content-Type: text/plain\r\n"
      "\r\n"
      "> the secret plan\r\n"
      "--m\r\n"
      "Content-Type: application/pgp-encrypted\r\n"
      "\r\n"
      "-----BEGIN PGP MESSAGE-----\r\n"
      "-----END PGP MESSAGE-----\r\n"
      "--m--\r\n";

  EXPECT_TRUE(IsWhollyEncrypted(pgp_mime));
  EXPECT_TRUE(IsWhollyEncrypted(inline_encrypted));
  EXPECT_FALSE(IsWhollyEncrypted(plain));
  EXPECT_FALSE(IsWhollyEncrypted(quoting));
  EXPECT_FALSE(IsWhollyEncrypted(mixed));
  EXPECT_FALSE(IsWhollyEncrypted({}));
  EXPECT_FALSE(IsWhollyEncrypted("not a message at all"));
}

// A message too large or with too many parts to be read back is not sent as
// if the check had found nothing: it was never looked at.
TEST(EMailOutgoingTest, AMessageThatCannotBeCheckedAsksFirst) {
  QByteArray many =
      "From: a@example.org\r\n"
      "To: b@example.org\r\n"
      "MIME-Version: 1.0\r\n"
      "Content-Type: multipart/mixed; boundary=\"b\"\r\n"
      "\r\n";
  for (int i = 0; i < 100; ++i) {
    many += "--b\r\nContent-Type: text/plain\r\n\r\npart\r\n";
  }
  many += "--b--\r\n";

  for (const bool answers_encrypted : {false, true}) {
    const auto check = CheckBeforeSend(many, {}, answers_encrypted);
    EXPECT_TRUE(check.needs_confirmation);
    ASSERT_EQ(check.risks.size(), 1);
    EXPECT_TRUE(check.risks.first().contains("Not checked"));
  }
  EXPECT_TRUE(CheckBeforeSend("not a message at all", {}).needs_confirmation);
  // Saving to a file is not held up by it.
  EXPECT_FALSE(CheckBeforeExport(many).needs_confirmation);
}

TEST(EMailOutgoingTest, ADraftGoesOutAsItIsWithANewDateAndOneMessageId) {
  const QByteArray body =
      "--s\r\n"
      "Content-Type: text/plain\r\n"
      "\r\n"
      "signed text\r\n"
      "--s\r\n"
      "Content-Type: application/pgp-signature\r\n"
      "\r\n"
      "-----BEGIN PGP SIGNATURE-----\r\n"
      "-----END PGP SIGNATURE-----\r\n"
      "--s--\r\n";
  const QByteArray draft =
      "From: Me <me@example.org>\r\n"
      "To: Alice <alice@example.org>\r\n"
      "Bcc: hidden@example.org\r\n"
      "Subject: Plans\r\n"
      "Date: Mon, 1 Jan 2024 10:00:00 +0000\r\n"
      "MIME-Version: 1.0\r\n"
      "Content-Type: multipart/signed; micalg=pgp-sha256;\r\n"
      " protocol=\"application/pgp-signature\"; boundary=\"s\"\r\n"
      "\r\n" +
      body;

  EMailOutgoingMessage out;
  ASSERT_EQ(FreezeDraft(draft, out), EMailFreezeResult::kOK);
  // The signed part is not touched.
  EXPECT_TRUE(out.eml.endsWith("\r\n\r\n" + body)) << out.eml.constData();
  EXPECT_TRUE(out.is_signed);
  EXPECT_EQ(out.subject, QString("Plans"));
  // A new date, once; the old one is gone.
  EXPECT_FALSE(out.eml.contains("Mon, 1 Jan 2024")) << out.eml.constData();
  EXPECT_EQ(out.eml.count("\r\nDate: "), 1) << out.eml.constData();
  // A Message-ID, minted once and read back from the bytes.
  ASSERT_FALSE(out.message_id.isEmpty());
  EXPECT_EQ(MailExtractMessageId(out.eml), out.message_id);
  EXPECT_TRUE(out.message_id.endsWith("@example.org"));
  // Bcc goes in the envelope, never in the message.
  EXPECT_FALSE(out.eml.contains("hidden@")) << out.eml.constData();
  EXPECT_TRUE(out.envelope_rcpt.contains("hidden@example.org"));
  EXPECT_EQ(out.blind_rcpt, QStringList{"hidden@example.org"});
  EXPECT_EQ(out.envelope_from, QString("me@example.org"));

  // A draft that has its Message-ID already keeps it.
  const QByteArray with_id =
      "From: me@example.org\r\n"
      "To: alice@example.org\r\n"
      "Message-ID: <kept@example.org>\r\n"
      "\r\n"
      "hi\n";
  ASSERT_EQ(FreezeDraft(with_id, out), EMailFreezeResult::kOK);
  EXPECT_EQ(out.message_id, QString("kept@example.org"));
  EXPECT_EQ(out.eml.count("Message-ID:"), 1);
  EXPECT_TRUE(out.eml.endsWith("\r\n\r\nhi\r\n")) << out.eml.constData();
}

TEST(EMailOutgoingTest, AnUnfinishedDraftIsNotSent) {
  EMailOutgoingMessage out;
  EXPECT_EQ(FreezeDraft("From: me@example.org\r\n\r\nhi\r\n", out),
            EMailFreezeResult::kNO_RECIPIENT);
  EXPECT_EQ(FreezeDraft("To: alice@example.org\r\n\r\nhi\r\n", out),
            EMailFreezeResult::kNO_SENDER);
}

TEST(EMailOutgoingTest, NoMessageIdIsInjectedIntoAnExistingMessage) {
  const QByteArray original =
      "From: sender@example.org\r\n"
      "To: to@example.org\r\n"
      "\r\n"
      "body\r\n";

  EMailMetaData meta;
  meta.from = "sender@example.org";
  meta.to = {"to@example.org"};

  EMailOutgoingMessage out;
  ASSERT_EQ(FreezeOutgoing(meta, {}, "ignored", {}, original, out),
            EMailFreezeResult::kOK);

  // Adding one would change signed bytes. Confirmation is simply unavailable,
  // which is reported rather than worked around.
  EXPECT_EQ(out.eml, original);
  EXPECT_TRUE(out.message_id.isEmpty());
}

TEST(EMailOutgoingTest, MessageIdIsReadFromTheHeaderBlockOnly) {
  const QByteArray message =
      "From: a@example.org\r\n"
      "Message-ID: <real@example.org>\r\n"
      "\r\n"
      "Message-ID: <quoted@example.org>\r\n";

  EXPECT_EQ(MailExtractMessageId(message), "real@example.org");
}

TEST(EMailOutgoingTest, BuildMimeEmlMintsNoIdentityOfItsOwn) {
  EMailMetaData meta;
  meta.from = "sender@example.org";
  meta.to = {"to@example.org"};

  // Called for every draft save and reserialization, so inventing an
  // identifier here would give one message many identities.
  QByteArray eml;
  ASSERT_EQ(BuildMimeEML(meta, "body", {}, eml), 0);
  EXPECT_TRUE(MailExtractMessageId(eml).isEmpty());
}

TEST(EMailOutgoingTest, ASuppliedMessageIdIsWrittenIntoTheBytes) {
  // The load-bearing half of composing an identity early. A message that gets
  // encrypted or signed is frozen into octets that must never be touched
  // again, so its identifier has to be INSIDE them before that happens -- it
  // can never be added afterwards without breaking the signature.
  EMailMetaData meta;
  meta.from = "sender@example.org";
  meta.to = {"to@example.org"};
  meta.message_id = "composed-early@example.org";

  QByteArray eml;
  ASSERT_EQ(BuildMimeEML(meta, "body", {}, eml), 0);
  EXPECT_EQ(MailExtractMessageId(eml), "composed-early@example.org");
}

TEST(EMailOutgoingTest, AProtectedMessageKeepsTheIdentityItWasBuiltWith) {
  // What the send path sees for an encrypted message: bytes it must not
  // rebuild, carrying an identifier minted back when the message was still
  // plain text. Reading it back is what makes a Sent-folder copy findable.
  const QByteArray protectedd =
      "From: sender@example.org\r\n"
      "To: to@example.org\r\n"
      "Message-ID: <composed-early@example.org>\r\n"
      "Content-Type: multipart/encrypted; "
      "protocol=\"application/pgp-encrypted\"; boundary=\"b\"\r\n"
      "\r\n"
      "--b\r\n"
      "Content-Type: application/pgp-encrypted\r\n"
      "\r\n"
      "Version: 1\r\n"
      "--b--\r\n";

  EMailMetaData meta;
  meta.from = "sender@example.org";
  meta.to = {"to@example.org"};

  EMailOutgoingMessage out;
  ASSERT_EQ(FreezeOutgoing(meta, {}, "ignored", {}, protectedd, out),
            EMailFreezeResult::kOK);

  EXPECT_EQ(out.eml, protectedd);
  EXPECT_EQ(out.message_id, "composed-early@example.org");
}

// ---------------------------------------------------------------------------
// Whether an address is plausible enough to offer Send for
// ---------------------------------------------------------------------------

TEST(EMailOutgoingTest, OrdinaryAddressesAreAccepted) {
  EXPECT_TRUE(MailIsPlausibleAddress("a@example.org"));
  EXPECT_TRUE(MailIsPlausibleAddress("Someone <a@example.org>"));
  EXPECT_TRUE(MailIsPlausibleAddress("first.last+tag@mail.example.co.uk"));
  EXPECT_TRUE(MailIsPlausibleAddress("  a@example.org  "));
}

TEST(EMailOutgoingTest, UnambiguouslyBrokenAddressesAreRejected) {
  EXPECT_FALSE(MailIsPlausibleAddress(""));
  EXPECT_FALSE(MailIsPlausibleAddress("   "));
  EXPECT_FALSE(MailIsPlausibleAddress("no-at-sign"));
  EXPECT_FALSE(MailIsPlausibleAddress("@example.org"));
  EXPECT_FALSE(MailIsPlausibleAddress("a@"));
  EXPECT_FALSE(MailIsPlausibleAddress("a b@example.org"));
  EXPECT_FALSE(MailIsPlausibleAddress("a@example..org"));
  EXPECT_FALSE(MailIsPlausibleAddress("a@.org"));
  EXPECT_FALSE(MailIsPlausibleAddress("a@example."));
}

TEST(EMailOutgoingTest, ADotlessDomainIsRejected) {
  // Legal in principle, and never what anyone means: it addresses a host on
  // the local network rather than a correspondent.
  EXPECT_FALSE(MailIsPlausibleAddress("a@localhost"));
}

TEST(EMailOutgoingTest, PlausibilityIsNotStrictValidation) {
  // Deliberately permissive. This gates a Send button, so rejecting a real
  // address means refusing to send mail that would have arrived -- a worse
  // failure than letting an odd-looking one through to the server.
  EXPECT_TRUE(MailIsPlausibleAddress("!#$%&'*+-/=?^_`{|}~@example.org"));
  EXPECT_TRUE(MailIsPlausibleAddress("a@xn--bcher-kva.example"));
}

// ---------------------------------------------------------------------------
// When stored bytes may be submitted verbatim
// ---------------------------------------------------------------------------

TEST(EMailOutgoingTest, BytesWeSerializedOurselvesAreNeverReusedVerbatim) {
  // The regression this rule exists for: a draft saved by the workspace is
  // clean and non-empty exactly like a loaded message. Treating the two alike
  // sent drafts out with no Message-ID, which is the one handle a Sent-folder
  // check can search on.
  EXPECT_FALSE(MailShouldReuseSource(false, false, false, false));
  EXPECT_FALSE(MailShouldReuseSource(false, true, false, false));
  // Not even under forensic: those bytes still carry nothing to preserve.
  EXPECT_FALSE(MailShouldReuseSource(false, false, true, false));
}

TEST(EMailOutgoingTest, AnUneditedLoadedMessageIsSubmittedAsItArrived) {
  // A signature may cover exactly these octets, so rebuilding would void it.
  EXPECT_TRUE(MailShouldReuseSource(true, false, false, false));
}

TEST(EMailOutgoingTest, EditingALoadedMessageGivesItAnIdentityOfItsOwn) {
  // The original signature is void the moment it is edited, so there is
  // nothing left to preserve and the message needs its own Message-ID.
  EXPECT_FALSE(MailShouldReuseSource(true, true, false, false));
}

TEST(EMailOutgoingTest, AForensicDocumentIsHandedOverEvenWhenTheViewIsDirty) {
  // Forensic outranks dirty: an inspected document goes out as it was loaded,
  // whatever else has happened to the view.
  EXPECT_TRUE(MailShouldReuseSource(true, true, true, false));
}

TEST(EMailOutgoingTest, ThereIsNothingToReuseWhenNoBytesAreStored) {
  EXPECT_FALSE(MailShouldReuseSource(true, false, false, true));
  EXPECT_FALSE(MailShouldReuseSource(true, false, true, true));
}

TEST(EMailOutgoingTest, ASavedMessageIsCrlfButAForensicOneIsKeptAsLoaded) {
  const QByteArray mixed = "Subject: x\r\n\r\nline one\nline two\r\n";
  EXPECT_EQ(MailBytesToSave(mixed, false),
            QByteArray("Subject: x\r\n\r\nline one\r\nline two\r\n"));
  EXPECT_EQ(MailBytesToSave(mixed, true), mixed);
}

// ---------------------------------------------------------------------------
// Summary fields for the send confirmation
// ---------------------------------------------------------------------------

TEST(EMailOutgoingTest, AFrozenMessageCarriesWhatTheConfirmationShows) {
  EMailMetaData meta;
  meta.from = "sender@example.org";
  meta.to = {"to@example.org"};
  meta.subject = "Quarterly report";

  QList<EMailAttachment> attachments;
  attachments.append(EMailAttachment{.filename = "a.txt",
                                     .mime_type = "text/plain",
                                     .disposition = "attachment",
                                     .data = "one"});
  attachments.append(EMailAttachment{.filename = "b.txt",
                                     .mime_type = "text/plain",
                                     .disposition = "attachment",
                                     .data = "two"});

  EMailOutgoingMessage out;
  ASSERT_EQ(FreezeOutgoing(meta, {}, "body", attachments, {}, out),
            EMailFreezeResult::kOK);

  EXPECT_EQ(out.subject, "Quarterly report");
  EXPECT_EQ(out.attachment_count, 2);
}

TEST(EMailOutgoingTest, AnExistingMessagesSubjectIsReadBackOutOfItsBytes) {
  const QByteArray original =
      "From: sender@example.org\r\n"
      "To: to@example.org\r\n"
      "Subject: Signed and sealed\r\n"
      "\r\n"
      "body\r\n";

  EMailMetaData meta;
  meta.from = "sender@example.org";
  meta.to = {"to@example.org"};
  // Deliberately disagrees with the bytes. What is shown must describe what is
  // actually going out, not what the workspace happens to hold.
  meta.subject = "Something else entirely";

  EMailOutgoingMessage out;
  ASSERT_EQ(FreezeOutgoing(meta, {}, "ignored", {}, original, out),
            EMailFreezeResult::kOK);

  EXPECT_EQ(out.subject, "Signed and sealed");
  // Counting would mean walking a MIME tree these bytes exist to avoid
  // touching, so it is left blank rather than guessed.
  EXPECT_EQ(out.attachment_count, 0);
}

TEST(EMailOutgoingTest, AnEncodedSubjectIsDecodedBeforeItIsShown) {
  const QByteArray original =
      "From: sender@example.org\r\n"
      "To: to@example.org\r\n"
      "Subject: =?utf-8?B?w4RwZmVs?=\r\n"
      "\r\n"
      "body\r\n";

  EMailMetaData meta;
  meta.from = "sender@example.org";
  meta.to = {"to@example.org"};

  EMailOutgoingMessage out;
  ASSERT_EQ(FreezeOutgoing(meta, {}, "ignored", {}, original, out),
            EMailFreezeResult::kOK);

  // Showing "=?utf-8?B?..." to someone about to send would be worse than
  // showing nothing at all.
  EXPECT_EQ(out.subject, QString::fromUtf8("\xc3\x84pfel"));
}

TEST(EMailOutgoingTest, AFoldedSubjectIsUnfoldedRatherThanTruncated) {
  const QByteArray original =
      "From: sender@example.org\r\n"
      "To: to@example.org\r\n"
      "Subject: A rather long subject line\r\n"
      " that the sender folded\r\n"
      "\r\n"
      "body\r\n";

  EMailMetaData meta;
  meta.from = "sender@example.org";
  meta.to = {"to@example.org"};

  EMailOutgoingMessage out;
  ASSERT_EQ(FreezeOutgoing(meta, {}, "ignored", {}, original, out),
            EMailFreezeResult::kOK);

  EXPECT_EQ(out.subject, "A rather long subject line that the sender folded");
}

TEST(EMailOutgoingTest, SubjectIsReadFromTheHeaderBlockOnly) {
  // The quoted reply below the blank line is full of lines that look exactly
  // like headers, and none of them describe THIS message.
  const QByteArray original =
      "From: sender@example.org\r\n"
      "To: to@example.org\r\n"
      "\r\n"
      "On Monday you wrote:\r\n"
      "Subject: the one being quoted\r\n";

  EMailMetaData meta;
  meta.from = "sender@example.org";
  meta.to = {"to@example.org"};

  EMailOutgoingMessage out;
  ASSERT_EQ(FreezeOutgoing(meta, {}, "ignored", {}, original, out),
            EMailFreezeResult::kOK);

  EXPECT_TRUE(out.subject.isEmpty());
}

// ---------------------------------------------------------------------------
// Sent-folder resolution
// ---------------------------------------------------------------------------

TEST(EMailOutgoingTest, AnExplicitSentFolderOutranksDiscovery) {
  EXPECT_GT(RankSentCandidate("Anything", false, true),
            RankSentCandidate("Sent", true, false));
}

TEST(EMailOutgoingTest, SpecialUseOutranksAName) {
  EXPECT_GT(RankSentCandidate("Archive", true, false),
            RankSentCandidate("Sent", false, false));
}

TEST(EMailOutgoingTest, AnUnrelatedFolderIsNeverACandidate) {
  EXPECT_EQ(RankSentCandidate("Inbox", false, false), 0);
  EXPECT_EQ(RankSentCandidate("Projects/2026", false, false), 0);
}

// ---------------------------------------------------------------------------
// Error classification
// ---------------------------------------------------------------------------

TEST(EMailNetErrorTest, ACancelledOperationIsNotAServerFault) {
  vmime::exceptions::operation_timed_out e;
  const auto error = ClassifyVmimeException(e, MailStage::kFETCH, true);

  EXPECT_EQ(error.category, MailErrorCategory::kCANCELLED);
}

TEST(EMailNetErrorTest, ATimeoutIsReportedAsATimeout) {
  vmime::exceptions::operation_timed_out e;
  const auto error = ClassifyVmimeException(e, MailStage::kFETCH, false);

  EXPECT_EQ(error.category, MailErrorCategory::kTIMEOUT);
}

TEST(EMailNetErrorTest, DnsAndConnectFailuresAreToldApart) {
  vmime::exceptions::connection_error dns("Cannot resolve address.");
  vmime::exceptions::connection_error refused("Error while connecting socket.");

  EXPECT_EQ(ClassifyVmimeException(dns, MailStage::kCONNECT, false).category,
            MailErrorCategory::kDNS);
  EXPECT_EQ(
      ClassifyVmimeException(refused, MailStage::kCONNECT, false).category,
      MailErrorCategory::kCONNECT);
}

TEST(EMailNetErrorTest, CertificateFailuresKeepTheirDistinctCauses) {
  vmime::security::cert::certificateNotTrustedException untrusted;
  vmime::security::cert::certificateExpiredException expired;
  vmime::security::cert::serverIdentityException identity;

  EXPECT_EQ(ClassifyVmimeException(untrusted, MailStage::kTLS, false).category,
            MailErrorCategory::kTLS_UNTRUSTED);
  EXPECT_EQ(ClassifyVmimeException(expired, MailStage::kTLS, false).category,
            MailErrorCategory::kTLS_EXPIRED);
  EXPECT_EQ(ClassifyVmimeException(identity, MailStage::kTLS, false).category,
            MailErrorCategory::kTLS_HOSTNAME);
}

TEST(EMailNetErrorTest, OnlyAnUntrustedChainMayBePinned) {
  vmime::security::cert::certificateNotTrustedException untrusted;
  vmime::security::cert::certificateExpiredException expired;
  vmime::security::cert::serverIdentityException identity;

  // A pin says "trust this one certificate", not "ignore TLS". Offering it for
  // an expired certificate or the wrong hostname would turn it into the
  // latter.
  EXPECT_TRUE(
      ClassifyVmimeException(untrusted, MailStage::kTLS, false).IsPinnable());
  EXPECT_FALSE(
      ClassifyVmimeException(expired, MailStage::kTLS, false).IsPinnable());
  EXPECT_FALSE(
      ClassifyVmimeException(identity, MailStage::kTLS, false).IsPinnable());
}

TEST(EMailNetErrorTest, ACertificateTheSystemDistrustsCannotBePinned) {
  // Revoked, or "never trust": the system knows it is bad, so trusting this
  // one certificate is not an answer the dialog may offer.
  const CertificateDistrustedException distrusted;
  const auto error = ClassifyVmimeException(distrusted, MailStage::kTLS, false);
  EXPECT_EQ(error.category, MailErrorCategory::kTLS_HANDSHAKE);
  EXPECT_FALSE(error.IsPinnable());
  EXPECT_FALSE(error.title.isEmpty());

  // vmime passes exceptions on as clones; the copy has to keep its type.
  const std::unique_ptr<vmime::exception> copy(distrusted.clone());
  ASSERT_NE(dynamic_cast<CertificateDistrustedException*>(copy.get()), nullptr);
  EXPECT_EQ(ClassifyVmimeException(*copy, MailStage::kTLS, false).title,
            error.title);
}

TEST(EMailNetErrorTest, AuthenticationFailureIsItsOwnCategory) {
  vmime::exceptions::authentication_error e("nope");
  EXPECT_EQ(ClassifyVmimeException(e, MailStage::kAUTH, false).category,
            MailErrorCategory::kAUTH);
}

TEST(EMailNetErrorTest, SmtpRejectionsAreAttributedToTheRightStage) {
  using vmime::net::smtp::SMTPCommandError;
  vmime::net::smtp::SMTPResponse::enhancedStatusCode code;

  SMTPCommandError sender("MAIL FROM:<a@example.org>", "550 no", 550, code);
  SMTPCommandError recipient("RCPT TO:<b@example.org>", "550 no", 550, code);
  SMTPCommandError data("DATA", "552 too big", 552, code);

  EXPECT_EQ(ClassifyVmimeException(sender, MailStage::kSUBMIT_ENVELOPE, false)
                .category,
            MailErrorCategory::kSMTP_SENDER_REJECTED);
  EXPECT_EQ(
      ClassifyVmimeException(recipient, MailStage::kSUBMIT_ENVELOPE, false)
          .category,
      MailErrorCategory::kSMTP_RECIPIENT_REJECTED);
  EXPECT_EQ(
      ClassifyVmimeException(data, MailStage::kSUBMIT_BODY, false).category,
      MailErrorCategory::kSMTP_DATA_REJECTED);
}

TEST(EMailNetErrorTest, ARejectedRecipientIsNamedAndSaysNobodyGotIt) {
  using vmime::net::smtp::SMTPCommandError;
  vmime::net::smtp::SMTPResponse::enhancedStatusCode code;
  SMTPCommandError recipient("RCPT TO:<bad@example.org>", "550 no", 550, code);

  const auto error =
      ClassifyVmimeException(recipient, MailStage::kSUBMIT_ENVELOPE, false);

  EXPECT_TRUE(error.title.contains("bad@example.org"));
  // vmime abandons the whole submission at the first bad recipient, so
  // implying the others were delivered would be wrong.
  EXPECT_TRUE(error.detail.contains("not sent to anyone"));
}

TEST(EMailNetErrorTest, AFourHundredSeriesRejectionIsTransient) {
  using vmime::net::smtp::SMTPCommandError;
  vmime::net::smtp::SMTPResponse::enhancedStatusCode code;

  SMTPCommandError busy("MAIL FROM:<a@example.org>", "451 later", 451, code);
  SMTPCommandError refused("MAIL FROM:<a@example.org>", "550 never", 550, code);

  EXPECT_TRUE(ClassifyVmimeException(busy, MailStage::kSUBMIT_ENVELOPE, false)
                  .transient);
  EXPECT_FALSE(
      ClassifyVmimeException(refused, MailStage::kSUBMIT_ENVELOPE, false)
          .transient);
}

TEST(EMailNetErrorTest, ALostConnectionAfterTheBodyIsAmbiguousNotAFailure) {
  vmime::exceptions::socket_exception e;

  // Before the body is on the wire, nothing was delivered and saying so is
  // safe.
  EXPECT_EQ(ClassifyVmimeException(e, MailStage::kSUBMIT_BODY, false).category,
            MailErrorCategory::kCONNECT);

  // After it, the server may or may not have taken the message. Claiming
  // either outcome would be a guess, and claiming failure invites a resend
  // that delivers twice.
  EXPECT_EQ(ClassifyVmimeException(e, MailStage::kSUBMIT_FINAL, false).category,
            MailErrorCategory::kSMTP_AMBIGUOUS);
}

// --- cancellation after the body is on the wire -----------------------------
//
// Stopping a submission is a request, not a fact about what the server did.
// Once DATA has been fully written the outcome is unknown no matter WHY the
// connection ended -- a timeout, a dropped socket, or the user pressing Esc
// are all the same to the server, which may already have queued the message.
// Reporting a deliberate stop as a clean "not sent" invites a resend that
// delivers twice, which is the one outcome the ambiguity machinery exists to
// prevent.

TEST(EMailNetErrorTest, ACancelBeforeTheBodyIsCommittedIsACleanStop) {
  vmime::exceptions::operation_timed_out e;

  for (const auto stage : {MailStage::kCONNECT, MailStage::kTLS,
                           MailStage::kAUTH, MailStage::kSUBMIT_ENVELOPE,
                           MailStage::kSUBMIT_BODY}) {
    const auto error = ClassifyVmimeException(e, stage, true);
    EXPECT_EQ(error.category, MailErrorCategory::kCANCELLED)
        << "stage " << static_cast<int>(stage);
  }
}

TEST(EMailNetErrorTest, ACancelAfterTheBodyIsWrittenIsAmbiguousNotAStop) {
  vmime::exceptions::operation_timed_out e;

  const auto error = ClassifyVmimeException(e, MailStage::kSUBMIT_FINAL, true);
  EXPECT_EQ(error.category, MailErrorCategory::kSMTP_AMBIGUOUS)
      << "a cancel after DATA was written was reported as a clean stop";
  EXPECT_FALSE(error.transient)
      << "an ambiguous outcome must never invite an automatic resend";
}

TEST(EMailNetErrorTest, ADroppedSocketAfterTheBodyIsAmbiguousEvenWhenCancelled) {
  // The same rule, reached by the other exception type: what ended the
  // connection does not change what the server may already have done.
  vmime::exceptions::socket_exception e;

  EXPECT_EQ(ClassifyVmimeException(e, MailStage::kSUBMIT_FINAL, true).category,
            MailErrorCategory::kSMTP_AMBIGUOUS);
}

TEST(EMailNetErrorTest, AmbiguityOutranksCancellationForEveryExceptionType) {
  // Whatever vmime throws, the stage decides. A future edit that adds a new
  // exception branch above the ambiguity check has to fail here.
  vmime::exceptions::operation_timed_out timed_out;
  vmime::exceptions::socket_exception socket;
  vmime::exceptions::connection_error connection;

  for (const vmime::exception* e :
       {static_cast<const vmime::exception*>(&timed_out),
        static_cast<const vmime::exception*>(&socket),
        static_cast<const vmime::exception*>(&connection)}) {
    EXPECT_EQ(
        ClassifyVmimeException(*e, MailStage::kSUBMIT_FINAL, true).category,
        MailErrorCategory::kSMTP_AMBIGUOUS);
  }
}

TEST(EMailNetErrorTest, AnAmbiguousOutcomeIsNotMarkedRetryable) {
  vmime::exceptions::socket_exception e;
  const auto error = ClassifyVmimeException(e, MailStage::kSUBMIT_FINAL, false);

  EXPECT_FALSE(error.transient);
}

TEST(EMailNetErrorTest, ARefusedStartTlsIsAPolicyFailureNotAGenericOne) {
  const auto error = MailTlsRequiredError("mail.example.org");

  EXPECT_EQ(error.category, MailErrorCategory::kTLS_REQUIRED);
  EXPECT_TRUE(error.title.contains("mail.example.org"));
  // The reassurance that matters most after this failure.
  EXPECT_TRUE(error.detail.contains("never sent"));
}

// Sign-in this side would not attempt is not a password the server refused:
// telling the user to check it sends them after the wrong thing.
TEST(EMailNetErrorTest, ASignInNotAttemptedIsNotAWrongPassword) {
  const AuthNotAttemptedException cleartext(
      AuthNotAttemptedException::Reason::kCLEARTEXT);
  const AuthNotAttemptedException no_mechanism(
      AuthNotAttemptedException::Reason::kNO_MECHANISM);
  const vmime::exceptions::plaintext_authentication_not_allowed plaintext;
  const vmime::exceptions::authentication_error none_known(
      "No SASL mechanism available.");
  const vmime::exceptions::authentication_error refused("535 bad password");

  const auto classify = [](const vmime::exception& e) {
    return ClassifyVmimeException(e, MailStage::kAUTH, false);
  };
  EXPECT_EQ(classify(cleartext).category, MailErrorCategory::kTLS_REQUIRED);
  EXPECT_TRUE(classify(cleartext).detail.contains("never sent"));
  EXPECT_EQ(classify(plaintext).category, MailErrorCategory::kTLS_REQUIRED);
  EXPECT_EQ(classify(no_mechanism).category, MailErrorCategory::kNO_SIGN_IN);
  EXPECT_TRUE(classify(no_mechanism).detail.contains("never sent"));
  EXPECT_EQ(classify(none_known).category, MailErrorCategory::kNO_SIGN_IN);
  EXPECT_EQ(classify(refused).category, MailErrorCategory::kAUTH);

  // Its type survives the copy vmime makes when it chains an exception.
  const std::unique_ptr<vmime::exception> copy(no_mechanism.clone());
  EXPECT_EQ(classify(*copy).category, MailErrorCategory::kNO_SIGN_IN);
}

TEST(EMailNetErrorTest, NothingCollapsesIntoAGenericNetworkError) {
  // Every category a user can hit must be distinguishable from every other:
  // that is the whole reason the taxonomy exists.
  vmime::exceptions::connection_error dns("Cannot resolve address.");
  vmime::exceptions::authentication_error auth("no");
  vmime::exceptions::folder_not_found folder;
  vmime::security::cert::certificateNotTrustedException cert;
  vmime::exceptions::socket_exception socket;

  QList<MailErrorCategory> seen{
      ClassifyVmimeException(dns, MailStage::kCONNECT, false).category,
      ClassifyVmimeException(auth, MailStage::kAUTH, false).category,
      ClassifyVmimeException(folder, MailStage::kFOLDER, false).category,
      ClassifyVmimeException(cert, MailStage::kTLS, false).category,
      ClassifyVmimeException(socket, MailStage::kSUBMIT_FINAL, false).category,
  };

  for (const auto category : seen) {
    EXPECT_NE(category, MailErrorCategory::kNONE);
  }
  EXPECT_EQ(QSet<MailErrorCategory>(seen.begin(), seen.end()).size(),
            seen.size());
}

TEST(EMailNetErrorTest, AuthCredentialsNeverReachTheProtocolDetail) {
  using vmime::net::smtp::SMTPCommandError;
  vmime::net::smtp::SMTPResponse::enhancedStatusCode code;

  // vmime puts the literal command line into the exception, and for AUTH that
  // line contains the base64 of the password.
  SMTPCommandError e("AUTH PLAIN AHVzZXIAc2VjcmV0", "535 bad", 535, code);
  const auto error = ClassifyVmimeException(e, MailStage::kAUTH, false);

  EXPECT_FALSE(error.protocol_detail.contains("AHVzZXIAc2VjcmV0"));
}

// ---------------------------------------------------------------------------
// Message size policy
// ---------------------------------------------------------------------------

TEST(EMailAccountModelTest, TheSizeCeilingIsOneSharedPolicyValue) {
  // Applied identically to opening a file and to fetching over IMAP, so the
  // two can never disagree about what is too big.
  EXPECT_GT(kMailMaxMessageSize, 0);
  EXPECT_GE(kMailMaxMessageSize, 32LL * 1024 * 1024);
}

// The list label. Empty for an account with neither a name nor an address,
// which the settings page shows as "Untitled account" -- so all four branches
// matter to what the user reads.
TEST(EMailAccountModelTest, AnAccountsLabelPrefersBothNameAndAddress) {
  MailAccountConfig account;

  account.display_name = "Eric";
  account.address = "eric@example.org";
  EXPECT_EQ(account.Label(), QString("Eric <eric@example.org>"));

  account.display_name.clear();
  EXPECT_EQ(account.Label(), QString("eric@example.org"));

  account.display_name = "Eric";
  account.address.clear();
  EXPECT_EQ(account.Label(), QString("Eric"));

  account.display_name.clear();
  EXPECT_TRUE(account.Label().isEmpty());
}

TEST(EMailAccountModelTest, AnAccountsLabelIgnoresSurroundingSpace) {
  MailAccountConfig account;
  account.display_name = "  Eric  ";
  account.address = "  eric@example.org  ";
  EXPECT_EQ(account.Label(), QString("Eric <eric@example.org>"));
}

// The send dialog picks the account whose address the message is from, and
// warns when none is: the comparison ignores case and surrounding space, and
// an account without an address owns none.
TEST(EMailAccountModelTest, AnAccountOwnsOnlyItsOwnAddress) {
  MailAccountConfig account;
  EXPECT_FALSE(account.OwnsAddress("eric@example.org"));
  EXPECT_FALSE(account.OwnsAddress({}));

  account.address = " Eric@Example.org ";
  EXPECT_TRUE(account.OwnsAddress("eric@example.org"));
  EXPECT_TRUE(account.OwnsAddress(" ERIC@example.ORG"));
  EXPECT_FALSE(account.OwnsAddress("eric@example.com"));
  EXPECT_FALSE(account.OwnsAddress({}));
}

// The Mailbox names the account above its folders in bold, with the address
// under it; neither line repeats the other, and a bare account still has a
// name.
TEST(EMailAccountModelTest, TheMailboxNamesTheAccountOnTwoLines) {
  MailAccountConfig account;
  account.display_name = "  Eric  ";
  account.address = " eric@example.org ";
  account.imap.host = "imap.example.org";
  EXPECT_EQ(account.ShownName(), QString("Eric"));
  EXPECT_EQ(account.ShownAddress(), QString("eric@example.org"));

  account.display_name.clear();
  EXPECT_EQ(account.ShownName(), QString("eric@example.org"));
  EXPECT_TRUE(account.ShownAddress().isEmpty());

  account.address.clear();
  EXPECT_EQ(account.ShownName(), QString("imap.example.org"));
  EXPECT_TRUE(account.ShownAddress().isEmpty());
}

// A pinned certificate is the one piece of trust configuration a user can
// establish by hand, so it has to survive being written and read back. It was
// persisted and honoured long before anything could set it; these pin the
// round trip now that the settings page can.
TEST(EMailAccountModelTest, APinnedCertificateSurvivesARoundTrip) {
  MailTransportConfig config;
  config.enabled = true;
  config.host = "mail.example.org";
  config.tls = MailTlsMode::kIMPLICIT;
  config.pinned_cert_sha256 =
      "aabbccddeeff00112233445566778899aabbccddeeff001122334455667788990";

  const auto back = MailTransportConfig::FromJson(config.ToJson());
  EXPECT_EQ(back.pinned_cert_sha256, config.pinned_cert_sha256);
}

TEST(EMailAccountModelTest, APinnedCertificateIsComparedInOneCase) {
  // A fingerprint read back in a different case than it was compared against
  // would silently never match, and the account would stay unreachable with
  // the pin apparently set.
  MailTransportConfig config;
  config.host = "mail.example.org";
  config.pinned_cert_sha256 = "AABBCCDDEEFF00112233445566778899";

  const auto back = MailTransportConfig::FromJson(config.ToJson());
  EXPECT_EQ(back.pinned_cert_sha256,
            QString("aabbccddeeff00112233445566778899"));
}

TEST(EMailAccountModelTest, AnAccountWithNoPinSaysSoRatherThanGuessing) {
  MailTransportConfig config;
  config.host = "mail.example.org";

  const auto back = MailTransportConfig::FromJson(config.ToJson());
  EXPECT_TRUE(back.pinned_cert_sha256.isEmpty());
}

// ------------------------------------------------- envelope filled from keys

TEST(EMailFillEmptyEnvelopeTest, OnlyWhatIsMissingIsWritten) {
  const QByteArray eml =
      "Subject: Hi\r\nMIME-Version: 1.0\r\n\r\nbody line\r\nFrom: not a "
      "header\r\n";
  const auto filled = MailFillEmptyEnvelope(
      eml, u"Alice Doe <alice@work.example>"_s,
      {u"Bob <bob@example.org>"_s, u"carol@example.org"_s},
      u"id@work.example"_s);

  vmime::shared_ptr<vmime::message> parsed;
  ASSERT_TRUE(CheckIfEMLMessage(filled, parsed));
  EMailMetaData meta;
  GetEMLMetaData(parsed, meta);
  EXPECT_EQ(meta.from, u"Alice Doe <alice@work.example>"_s);
  EXPECT_EQ(meta.to,
            (QStringList{u"Bob <bob@example.org>"_s, u"carol@example.org"_s}));
  EXPECT_EQ(MailExtractMessageId(filled), u"id@work.example"_s);
  EXPECT_EQ(MailExtractSubject(filled), u"Hi"_s);

  // The body is the same bytes, including a line that looks like a header.
  const auto body = eml.mid(eml.indexOf("\r\n\r\n"));
  EXPECT_TRUE(filled.endsWith(body));
}

TEST(EMailFillEmptyEnvelopeTest, WhatTheMessageSaysIsKept) {
  const QByteArray eml =
      "From: me@home.example\r\nCc: dave@example.org\r\nMessage-ID: "
      "<kept@home.example>\r\n\r\nhi\r\n";
  EXPECT_EQ(MailFillEmptyEnvelope(eml, u"other@x.example"_s,
                                  {u"bob@example.org"_s}, u"new@x"_s),
            eml);

  // An empty group names nobody on purpose: no To is invented over it.
  const QByteArray blind =
      "To: undisclosed-recipients:;\r\nSubject: s\r\n\r\nhi\r\n";
  EXPECT_EQ(MailFillEmptyEnvelope(blind, {}, {u"bob@example.org"_s}, {}),
            blind);
}

TEST(EMailFillEmptyEnvelopeTest, ABlankFieldIsReplacedAndNamesAreEncoded) {
  const QByteArray eml = "From: \r\nTo:\r\nSubject: s\r\n\r\nhi\r\n";
  const auto filled = MailFillEmptyEnvelope(
      eml, u"Jürgen Weiß <j@example.de>"_s, {u"bob@example.org"_s}, {});
  EXPECT_EQ(filled.count("From:"), 1);
  EXPECT_EQ(filled.count("\nTo:") + (filled.startsWith("To:") ? 1 : 0), 1);
  EXPECT_TRUE(filled.contains("=?")) << "a non-ASCII name is encoded";

  vmime::shared_ptr<vmime::message> parsed;
  ASSERT_TRUE(CheckIfEMLMessage(filled, parsed));
  EMailMetaData meta;
  GetEMLMetaData(parsed, meta);
  EXPECT_EQ(meta.from, u"Jürgen Weiß <j@example.de>"_s);
  EXPECT_EQ(meta.to, QStringList{u"bob@example.org"_s});
}

TEST(EMailFillEmptyEnvelopeTest, NamesWithCommasAndQuotesSurviveALongList) {
  // Names as key UIDs carry them: a comma, quotes, non-ASCII. Twenty of them
  // make the field fold, and every one must parse back as its own mailbox.
  QStringList to{u"Doe, John <doe@example.org>"_s,
                 u"Zoë \"Z\" Müller <zoe@example.org>"_s};
  for (int i = 0; i < 18; ++i) {
    to.append(u"Person %1, Team <p%1@example.org>"_s.arg(i));
  }
  const QByteArray eml = "Subject: s\r\n\r\nhi\r\n";
  const auto filled = MailFillEmptyEnvelope(eml, u"me@x.example"_s, to, {});

  const auto header = filled.left(filled.indexOf("\r\n\r\n"));
  for (const auto& line : header.split('\n')) {
    EXPECT_LE(line.size(), 998) << "no header line is over the limit";
  }

  vmime::shared_ptr<vmime::message> parsed;
  ASSERT_TRUE(CheckIfEMLMessage(filled, parsed));
  EMailMetaData meta;
  GetEMLMetaData(parsed, meta);
  ASSERT_EQ(meta.to.size(), to.size());
  EXPECT_EQ(MailAddressOnly(meta.to.at(0)), u"doe@example.org"_s);
  EXPECT_EQ(MailAddressOnly(meta.to.at(1)), u"zoe@example.org"_s);
  EXPECT_EQ(MailAddressOnly(meta.to.last()), u"p17@example.org"_s);
}

TEST(EMailFillEmptyEnvelopeTest, AMessageWithBareLineEndsKeepsThem) {
  const QByteArray eml = "Subject: s\n\nhi\n";
  const auto filled = MailFillEmptyEnvelope(eml, u"me@x.example"_s, {}, {});
  EXPECT_FALSE(filled.contains("\r\n"));
  EXPECT_TRUE(filled.contains("From: me@x.example\n"));
}

TEST(EMailFillEmptyEnvelopeTest, ABlindOnlyMessageSaysNobodyIsNamed) {
  const QByteArray eml = "From: me@x.example\r\nSubject: s\r\n\r\nhi\r\n";
  const auto marked = MailMarkBlindOnly(eml);
  EXPECT_TRUE(marked.contains("To: undisclosed-recipients:;\r\n"));

  // It parses back to no address, so nobody is listed or sent to by it.
  vmime::shared_ptr<vmime::message> parsed;
  ASSERT_TRUE(CheckIfEMLMessage(marked, parsed));
  EMailMetaData meta;
  GetEMLMetaData(parsed, meta);
  EXPECT_TRUE(meta.to.isEmpty());

  // Already addressed, or already marked: unchanged.
  EXPECT_EQ(MailMarkBlindOnly(marked), marked);
  const QByteArray cc = "Cc: a@b.example\r\n\r\nhi\r\n";
  EXPECT_EQ(MailMarkBlindOnly(cc), cc);
}
