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

#include "EMailAccountSetup.h"

using namespace Qt::StringLiterals;

// The Add Account wizard's decisions and the settings page's validation,
// checked without a widget.

namespace {

auto Account(const QString& id, const QString& address) -> MailAccountConfig {
  MailAccountConfig account;
  account.id = id;
  account.address = address;
  account.imap.enabled = true;
  account.imap.host = u"imap.example.org"_s;
  account.smtp.enabled = true;
  account.smtp.host = u"smtp.example.org"_s;
  return account;
}

TEST(EMailAccountSetupTest, TheDomainIsTakenAfterTheLastAt) {
  EXPECT_EQ(MailDomainOf(u"  Alice@Example.ORG "_s), u"example.org"_s);
  EXPECT_EQ(MailDomainOf(u"\"a@b\"@example.org"_s), u"example.org"_s);
  EXPECT_TRUE(MailDomainOf(u"no-at-sign"_s).isEmpty());
}

TEST(EMailAccountSetupTest, AKnownProviderIsMatchedWhateverTheCase) {
  const auto gmail = MailPresetForAddress(u"someone@GMail.com"_s);
  ASSERT_TRUE(gmail.has_value());
  EXPECT_EQ(gmail->imap.host, u"imap.gmail.com"_s);
  EXPECT_EQ(gmail->imap.tls, MailTlsMode::kIMPLICIT);
  EXPECT_EQ(gmail->smtp.host, u"smtp.gmail.com"_s);
  EXPECT_EQ(gmail->imap.source, MailServerSource::kPRESET);
  EXPECT_EQ(gmail->note, MailProviderNote::kAPP_PASSWORD);
  EXPECT_EQ(gmail->provider, u"Gmail"_s);

  // Every alias of a provider leads to the same servers.
  const auto googlemail = MailPresetForAddress(u"someone@googlemail.com"_s);
  ASSERT_TRUE(googlemail.has_value());
  EXPECT_EQ(googlemail->imap.host, gmail->imap.host);
}

TEST(EMailAccountSetupTest, ASubdomainOfAProviderIsNotThatProvider) {
  EXPECT_FALSE(MailPresetForAddress(u"a@corp.outlook.com"_s).has_value());
  EXPECT_FALSE(MailPresetForAddress(u"a@gmail.com.example"_s).has_value());
  EXPECT_FALSE(MailPresetForAddress(u"not an address"_s).has_value());
}

TEST(EMailAccountSetupTest, EveryPresetUsesTheServersPolicyPorts) {
  // A preset can only name a connection type, never a port, so a provider on
  // other ports would be a suggestion that can never connect.
  for (const auto& address :
       {u"a@gmail.com"_s, u"a@outlook.com"_s, u"a@icloud.com"_s,
        u"a@yahoo.com"_s, u"a@fastmail.com"_s, u"a@mailbox.org"_s,
        u"a@posteo.de"_s, u"a@gmx.de"_s, u"a@web.de"_s, u"a@zoho.com"_s}) {
    const auto preset = MailPresetForAddress(address);
    ASSERT_TRUE(preset.has_value()) << address.toStdString();
    EXPECT_NE(preset->imap.tls, MailTlsMode::kNONE);
    EXPECT_NE(preset->smtp.tls, MailTlsMode::kNONE);
    EXPECT_FALSE(MailHostAllowsCleartext(preset->imap.host));
  }
}

TEST(EMailAccountSetupTest, APatternPresetIsExactlyTheConventionalNames) {
  // Listed only so the address needs no DNS check: a pattern that produced
  // anything other than the guess would be a spelled-out preset in disguise.
  int patterns = 0;
  for (const auto& domain : MailPresetDomains()) {
    if (!MailPresetIsPattern(domain)) continue;
    ++patterns;
    const auto preset = MailPresetForAddress(u"a@"_s + domain);
    const auto guess = MailGuessServers(domain);
    ASSERT_TRUE(preset.has_value()) << domain.toStdString();
    EXPECT_EQ(preset->imap.host, guess.imap.host) << domain.toStdString();
    EXPECT_EQ(preset->smtp.host, guess.smtp.host) << domain.toStdString();
    EXPECT_EQ(preset->imap.tls, guess.imap.tls) << domain.toStdString();
    EXPECT_EQ(preset->smtp.tls, guess.smtp.tls) << domain.toStdString();
  }
  EXPECT_GT(patterns, 0);
}

TEST(EMailAccountSetupTest, ASpelledOutPresetIsNotTheConventionalNames) {
  // One that is should be written as a pattern, so the two cannot drift.
  for (const auto& domain : MailPresetDomains()) {
    if (MailPresetIsPattern(domain)) continue;
    const auto preset = MailPresetForAddress(u"a@"_s + domain);
    const auto guess = MailGuessServers(domain);
    ASSERT_TRUE(preset.has_value()) << domain.toStdString();
    const auto same = preset->imap.host == guess.imap.host &&
                      preset->smtp.host == guess.smtp.host &&
                      preset->imap.tls == guess.imap.tls &&
                      preset->smtp.tls == guess.smtp.tls;
    EXPECT_FALSE(same) << domain.toStdString();
  }
}

TEST(EMailAccountSetupTest, OnlyAnUnlistedDomainNeedsADnsCheck) {
  EXPECT_FALSE(MailNeedsDnsLookup(u"a@gmail.com"_s));
  EXPECT_FALSE(MailNeedsDnsLookup(u"a@outlook.com"_s));
  EXPECT_TRUE(MailNeedsDnsLookup(u"a@example.org"_s));
  // Nothing to ask about yet.
  EXPECT_FALSE(MailNeedsDnsLookup(u"a@localhost"_s));
  EXPECT_FALSE(MailNeedsDnsLookup(u"no address"_s));
}

TEST(EMailAccountSetupTest, AProviderIsKnownByItsPasswordRules) {
  const auto gmail = MailProviderInfoFor(u"a@gmail.com"_s);
  ASSERT_TRUE(gmail.has_value());
  EXPECT_EQ(gmail->name, u"Gmail"_s);
  EXPECT_EQ(gmail->note, MailProviderNote::kAPP_PASSWORD);
  EXPECT_FALSE(MailProviderInfoFor(u"a@example.org"_s).has_value());
}

TEST(EMailAccountSetupTest, TheDnsCheckAsksForTheConventionalNamesInOrder) {
  EXPECT_EQ(MailHostCandidates(u"Example.org"_s, true),
            (QStringList{u"imap.example.org"_s, u"mail.example.org"_s}));
  EXPECT_EQ(MailHostCandidates(u"example.org"_s, false),
            (QStringList{u"smtp.example.org"_s, u"mail.example.org"_s}));
  EXPECT_TRUE(MailHostCandidates({}, true).isEmpty());
}

TEST(EMailAccountSetupTest, TheFirstNameThatExistsIsUsed) {
  // imap.example.org exists, so it wins over mail.; for sending only mail.
  // exists, so that is used.
  const auto found = MailServersFromResolved(
      u"example.org"_s, {u"mail.example.org"_s, u"IMAP.example.org"_s});
  EXPECT_EQ(found.imap.host, u"imap.example.org"_s);
  EXPECT_EQ(found.imap.source, MailServerSource::kRESOLVED);
  EXPECT_EQ(found.imap.tls, MailTlsMode::kIMPLICIT);
  EXPECT_EQ(found.smtp.host, u"mail.example.org"_s);
}

TEST(EMailAccountSetupTest, NoNameThatExistsLeavesTheTransportOpen) {
  const auto found = MailServersFromResolved(u"example.org"_s, {});
  EXPECT_FALSE(found.imap.IsKnown());
  EXPECT_FALSE(found.smtp.IsKnown());

  // And the guess fills it, marked as a guess.
  const auto merged =
      MailMergeSuggestions(found, MailGuessServers(u"example.org"_s));
  EXPECT_EQ(merged.imap.source, MailServerSource::kGUESS);
}

TEST(EMailAccountSetupTest, TheGuessIsImapAndSmtpUnderTheDomain) {
  const auto guess = MailGuessServers(u"Example.org"_s);
  EXPECT_EQ(guess.imap.host, u"imap.example.org"_s);
  EXPECT_EQ(guess.smtp.host, u"smtp.example.org"_s);
  EXPECT_EQ(guess.imap.tls, MailTlsMode::kIMPLICIT);
  EXPECT_EQ(guess.smtp.tls, MailTlsMode::kIMPLICIT);
  EXPECT_EQ(guess.imap.source, MailServerSource::kGUESS);

  EXPECT_FALSE(MailGuessServers({}).imap.IsKnown());
}

TEST(EMailAccountSetupTest, SrvPrefersLowPriorityThenHighWeight) {
  const auto suggestion = MailServersFromSrv(
      {
          {u"_imaps._tcp"_s, u"b.example.org."_s, 993, 20, 0},
          {u"_imaps._tcp"_s, u"a.example.org."_s, 993, 10, 5},
          {u"_imaps._tcp"_s, u"c.example.org."_s, 993, 10, 50},
      },
      u"example.org"_s);
  EXPECT_EQ(suggestion.imap.host, u"c.example.org"_s);
  EXPECT_EQ(suggestion.imap.tls, MailTlsMode::kIMPLICIT);
  EXPECT_EQ(suggestion.imap.source, MailServerSource::kDNS);
  EXPECT_FALSE(suggestion.smtp.IsKnown());
}

TEST(EMailAccountSetupTest, SrvPrefersTlsFromTheFirstByteOverStarttls) {
  const auto suggestion = MailServersFromSrv({
      {u"_imap._tcp"_s, u"plain.example.org"_s, 143, 0, 0},
      {u"_imaps._tcp"_s, u"tls.example.org"_s, 993, 50, 0},
      {u"_submission._tcp"_s, u"587.example.org"_s, 587, 0, 0},
  });
  EXPECT_EQ(suggestion.imap.host, u"tls.example.org"_s);

  // Only STARTTLS on offer for sending: that is what is suggested.
  EXPECT_EQ(suggestion.smtp.host, u"587.example.org"_s);
  EXPECT_EQ(suggestion.smtp.tls, MailTlsMode::kSTARTTLS);
}

TEST(EMailAccountSetupTest, SrvNeverSuggestsADeclinedService) {
  // "." is the domain saying it does not offer the service at all.
  const auto suggestion = MailServersFromSrv({
      {u"_imaps._tcp"_s, u"."_s, 0, 0, 0},
      {u"_imap._tcp"_s, u"imap.example.org"_s, 143, 0, 0},
      {u"_submissions._tcp"_s, u"."_s, 0, 0, 0},
  });
  EXPECT_EQ(suggestion.imap.host, u"imap.example.org"_s);
  EXPECT_EQ(suggestion.imap.tls, MailTlsMode::kSTARTTLS);
  EXPECT_FALSE(suggestion.smtp.IsKnown());
}

TEST(EMailAccountSetupTest, SrvOnAnotherPortIsNotSuggested) {
  // The port is policy here and cannot be configured, so a server on a
  // different one could never be reached.
  const auto suggestion = MailServersFromSrv({
      {u"_imaps._tcp"_s, u"odd.example.org"_s, 1993, 0, 0},
      {u"_submissions._tcp"_s, u"smtp.example.org"_s, 465, 0, 0},
  });
  EXPECT_FALSE(suggestion.imap.IsKnown());
  EXPECT_EQ(suggestion.smtp.host, u"smtp.example.org"_s);
}

TEST(EMailAccountSetupTest, ASrvTargetOutsideTheDomainIsMarkedAsSuch) {
  // RFC 6186 section 6: plain DNS proves nothing, so a target in another
  // domain must be confirmed by the user rather than called "published".
  const auto suggestion = MailServersFromSrv(
      {{u"_imaps._tcp"_s, u"imap.provider.net."_s, 993, 0, 0},
       {u"_submissions._tcp"_s, u"smtp.example.org"_s, 465, 0, 0}},
      u"example.org"_s);
  EXPECT_EQ(suggestion.imap.host, u"imap.provider.net"_s);
  EXPECT_EQ(suggestion.imap.source, MailServerSource::kDNS_ELSEWHERE);
  EXPECT_EQ(suggestion.smtp.source, MailServerSource::kDNS);

  // A look-alike is not inside the domain.
  EXPECT_EQ(
      MailServersFromSrv({{u"_imaps._tcp"_s, u"evilexample.org"_s, 993, 0, 0}},
                         u"example.org"_s)
          .imap.source,
      MailServerSource::kDNS_ELSEWHERE);
}

TEST(EMailAccountSetupTest, AMergeFillsOnlyWhatIsMissing) {
  const auto dns = MailServersFromSrv(
      {{u"_imaps._tcp"_s, u"mx.example.org"_s, 993, 0, 0}}, u"example.org"_s);
  const auto merged =
      MailMergeSuggestions(dns, MailGuessServers(u"example.org"_s));
  EXPECT_EQ(merged.imap.host, u"mx.example.org"_s);
  EXPECT_EQ(merged.imap.source, MailServerSource::kDNS);
  EXPECT_EQ(merged.smtp.host, u"smtp.example.org"_s);
  EXPECT_EQ(merged.smtp.source, MailServerSource::kGUESS);
}

TEST(EMailAccountSetupTest, ANewAccountLogsInWithItsAddress) {
  const auto servers = MailGuessServers(u"example.org"_s);
  const auto account =
      MailNewAccount(u"id1"_s, u" Alice "_s, u" alice@example.org "_s, servers,
                     MailAccountUsage::kBOTH);
  EXPECT_EQ(account.id, u"id1"_s);
  EXPECT_EQ(account.display_name, u"Alice"_s);
  EXPECT_EQ(account.address, u"alice@example.org"_s);
  EXPECT_EQ(account.imap.username, u"alice@example.org"_s);
  EXPECT_EQ(account.smtp.username, u"alice@example.org"_s);
  EXPECT_TRUE(account.imap.enabled);
  EXPECT_TRUE(account.smtp.enabled);
  EXPECT_TRUE(account.IsUsable());
}

TEST(EMailAccountSetupTest, UsageTurnsTheOtherDirectionOff) {
  const auto servers = MailGuessServers(u"example.org"_s);
  const auto receive = MailNewAccount({}, {}, u"a@example.org"_s, servers,
                                      MailAccountUsage::kRECEIVE_ONLY);
  EXPECT_TRUE(receive.imap.enabled);
  EXPECT_FALSE(receive.smtp.enabled);

  const auto send = MailNewAccount({}, {}, u"a@example.org"_s, servers,
                                   MailAccountUsage::kSEND_ONLY);
  EXPECT_FALSE(send.imap.enabled);
  EXPECT_TRUE(send.smtp.enabled);
}

TEST(EMailAccountSetupTest, AUserNameThatWasTheAddressFollowsIt) {
  auto account = Account(u"1"_s, u"new@example.org"_s);
  account.imap.username = u"Old@Example.org"_s;
  account.smtp.username = u"someone-else"_s;

  MailFollowAddress(account, u"old@example.org"_s);
  EXPECT_EQ(account.imap.username, u"new@example.org"_s);
  EXPECT_EQ(account.smtp.username, u"someone-else"_s);
}

TEST(EMailAccountSetupTest, AnEmptyUserNameStaysEmpty) {
  // Empty means "do not authenticate" for SMTP, which is the user's choice.
  auto account = Account(u"1"_s, u"new@example.org"_s);
  MailFollowAddress(account, {});
  EXPECT_TRUE(account.imap.username.isEmpty());
  EXPECT_TRUE(account.smtp.username.isEmpty());
}

TEST(EMailAccountSetupTest, ADisabledAccountIsNotUsableButKeepsItsSettings) {
  auto account = Account(u"1"_s, u"a@example.org"_s);
  ASSERT_TRUE(account.IsUsable());

  account.enabled = false;
  EXPECT_FALSE(account.IsUsable());

  const auto back = MailAccountConfig::FromJson(account.ToJson());
  EXPECT_FALSE(back.enabled);
  EXPECT_EQ(back.imap.host, account.imap.host);
}

TEST(EMailAccountSetupTest, AnAccountStoredBeforeDisablingExistedIsEnabled) {
  auto json = Account(u"1"_s, u"a@example.org"_s).ToJson();
  json.remove(u"enabled"_s);
  EXPECT_TRUE(MailAccountConfig::FromJson(json).enabled);
}

// Sign and Encrypt and Sign offer the signing key of the account a message
// goes out from, ticked; it is kept with the account.
TEST(EMailAccountSetupTest, TheSenderAccountNamesItsSigningKey) {
  auto work = Account(u"1"_s, u"Alice@Work.example"_s);
  work.default_key_fpr = u"AAAA1111"_s;
  auto home = Account(u"2"_s, u"alice@home.example"_s);
  home.default_key_fpr = u"BBBB2222"_s;
  const QList<MailAccountConfig> accounts{work, home};

  EXPECT_EQ(MailSignerForSender(accounts, u"alice@work.example"_s),
            u"AAAA1111"_s);
  EXPECT_EQ(MailSignerForSender(accounts, u" alice@home.example "_s),
            u"BBBB2222"_s);
  EXPECT_TRUE(MailSignerForSender(accounts, u"bob@work.example"_s).isEmpty());
  EXPECT_TRUE(MailSignerForSender(accounts, QString()).isEmpty());

  // A disabled account chooses nothing.
  auto off = accounts;
  off[0].enabled = false;
  EXPECT_TRUE(MailSignerForSender(off, u"alice@work.example"_s).isEmpty());

  const auto back = MailAccountConfig::FromJson(work.ToJson());
  EXPECT_EQ(back.default_key_fpr, u"AAAA1111"_s);
}

TEST(EMailAccountSetupTest, AProblemFreeAccountHasNoProblems) {
  EXPECT_TRUE(
      MailAccountProblems(Account(u"1"_s, u"a@example.org"_s), {}).isEmpty());
}

TEST(EMailAccountSetupTest, ProblemsAreSaidInOrder) {
  auto account = Account(u"1"_s, {});
  account.imap.host.clear();
  const auto problems = MailAccountProblems(account, {});
  ASSERT_EQ(problems.size(), 2);
  EXPECT_EQ(problems.at(0), MailAccountProblem::kNO_ADDRESS);
  EXPECT_EQ(problems.at(1), MailAccountProblem::kRECEIVE_WITHOUT_SERVER);

  account.address = u"not an address"_s;
  account.imap.enabled = false;
  account.smtp.enabled = false;
  const auto again = MailAccountProblems(account, {});
  EXPECT_TRUE(again.contains(MailAccountProblem::kBAD_ADDRESS));
  EXPECT_TRUE(again.contains(MailAccountProblem::kNOTHING_ENABLED));
}

TEST(EMailAccountSetupTest, ADuplicateAddressIsFoundButNotItself) {
  const auto mine = Account(u"1"_s, u"A@example.org"_s);
  const auto other = Account(u"2"_s, u"a@EXAMPLE.org"_s);

  // The list the settings page holds includes the account being checked.
  EXPECT_TRUE(MailAccountProblems(mine, {mine}).isEmpty());
  EXPECT_EQ(MailAccountProblems(mine, {mine, other}),
            QList<MailAccountProblem>{MailAccountProblem::kDUPLICATE_ADDRESS});
}

// SMTP signs in only over TLS, loopback included: a cleartext relay works
// only without a user name, so one with a user name is said to fail.
TEST(EMailAccountSetupTest, SigningInToSendWithoutTlsIsAProblem) {
  auto account = Account(u"1"_s, u"a@example.org"_s);
  account.smtp.host = u"127.0.0.1"_s;
  account.smtp.tls = MailTlsMode::kNONE;
  account.smtp.username = u"a@example.org"_s;
  EXPECT_EQ(
      MailAccountProblems(account, {}),
      QList<MailAccountProblem>{MailAccountProblem::kSEND_SIGN_IN_WITHOUT_TLS});

  MailSetupState state;
  state.account = account;
  EXPECT_FALSE(MailSetupCanAdvance(MailSetupStep::kSERVERS, state));

  // A relay that takes mail without signing in.
  account.smtp.username.clear();
  EXPECT_TRUE(MailAccountProblems(account, {}).isEmpty());

  // Receiving still logs in over a cleartext loopback link.
  account.imap.host = u"127.0.0.1"_s;
  account.imap.tls = MailTlsMode::kNONE;
  account.imap.username = u"a@example.org"_s;
  EXPECT_TRUE(MailAccountProblems(account, {}).isEmpty());
}

TEST(EMailAccountSetupTest, TheAccountStepNeedsAnAddressAndAPassword) {
  MailSetupState state;
  state.account = Account(u"new"_s, u"a@example.org"_s);
  EXPECT_FALSE(MailSetupCanAdvance(MailSetupStep::kACCOUNT, state));

  state.has_password = true;
  EXPECT_TRUE(MailSetupCanAdvance(MailSetupStep::kACCOUNT, state));

  state.account.address = u"a@"_s;
  EXPECT_FALSE(MailSetupCanAdvance(MailSetupStep::kACCOUNT, state));

  // An address another account already has is refused before any lookup.
  state.account.address = u"a@example.org"_s;
  state.others = {Account(u"old"_s, u"A@example.org"_s)};
  EXPECT_FALSE(MailSetupCanAdvance(MailSetupStep::kACCOUNT, state));
}

TEST(EMailAccountSetupTest, TheServersStepNeedsAServerForEachDirectionUsed) {
  MailSetupState state;
  state.account = Account(u"new"_s, u"a@example.org"_s);
  EXPECT_TRUE(MailSetupCanAdvance(MailSetupStep::kSERVERS, state));

  state.account.smtp.host.clear();
  EXPECT_FALSE(MailSetupCanAdvance(MailSetupStep::kSERVERS, state));

  state.account.smtp.enabled = false;
  EXPECT_TRUE(MailSetupCanAdvance(MailSetupStep::kSERVERS, state));

  state.account.imap.enabled = false;
  EXPECT_FALSE(MailSetupCanAdvance(MailSetupStep::kSERVERS, state));
}

TEST(EMailAccountSetupTest, AServerInAnotherDomainIsRecognisedFirst) {
  // RFC 6186 section 6: the check would send the password there, so a DNS
  // answer pointing outside the domain is confirmed before the step is left.
  MailSetupState state;
  state.account = Account(u"new"_s, u"a@example.org"_s);
  state.suggestion = MailServersFromSrv(
      {{u"_imaps._tcp"_s, u"imap.attacker.net"_s, 993, 0, 0},
       {u"_submissions._tcp"_s, u"smtp.example.org"_s, 465, 0, 0}},
      u"example.org"_s);
  state.account.imap.host = u"imap.attacker.net"_s;
  EXPECT_EQ(MailServersToConfirm(state.account, state.suggestion),
            QStringList{u"imap.attacker.net"_s});
  EXPECT_FALSE(MailSetupCanAdvance(MailSetupStep::kSERVERS, state));

  state.servers_confirmed = true;
  EXPECT_TRUE(MailSetupCanAdvance(MailSetupStep::kSERVERS, state));

  // Not when the direction is not used, or the user typed another host.
  state.servers_confirmed = false;
  state.account.imap.enabled = false;
  EXPECT_TRUE(MailServersToConfirm(state.account, state.suggestion).isEmpty());
  EXPECT_TRUE(MailSetupCanAdvance(MailSetupStep::kSERVERS, state));
  state.account.imap.enabled = true;
  state.account.imap.host = u"imap.example.org"_s;
  EXPECT_TRUE(MailSetupCanAdvance(MailSetupStep::kSERVERS, state));

  // The same host in another case is still the one DNS named.
  state.account.imap.host = u" IMAP.Attacker.NET "_s;
  EXPECT_FALSE(MailSetupCanAdvance(MailSetupStep::kSERVERS, state));
}

TEST(EMailAccountSetupTest, TheCheckStepWaitsThenNeedsSuccessOrConsent) {
  MailSetupState state;
  state.account = Account(u"new"_s, u"a@example.org"_s);
  EXPECT_FALSE(MailSetupCanAdvance(MailSetupStep::kCHECK, state));

  state.imap_check = MailCheckState::kPASSED;
  state.smtp_check = MailCheckState::kRUNNING;
  EXPECT_FALSE(MailSetupCanAdvance(MailSetupStep::kCHECK, state));

  // Consent does not cut a running test short.
  state.accept_unverified = true;
  EXPECT_FALSE(MailSetupCanAdvance(MailSetupStep::kCHECK, state));

  state.smtp_check = MailCheckState::kFAILED;
  EXPECT_TRUE(MailSetupCanAdvance(MailSetupStep::kCHECK, state));

  state.accept_unverified = false;
  EXPECT_FALSE(MailSetupCanAdvance(MailSetupStep::kCHECK, state));

  state.smtp_check = MailCheckState::kPASSED;
  EXPECT_TRUE(MailSetupCanAdvance(MailSetupStep::kCHECK, state));
  EXPECT_TRUE(MailSetupChecksPassed(state));
}

TEST(EMailAccountSetupTest, AStoppedCheckIsNeverAPass) {
  MailSetupState state;
  state.account = Account(u"new"_s, u"a@example.org"_s);
  state.imap_check = MailCheckState::kPASSED;
  state.smtp_check = MailCheckState::kSTOPPED;
  EXPECT_FALSE(MailSetupChecksPassed(state));
  EXPECT_FALSE(MailSetupCanAdvance(MailSetupStep::kCHECK, state));

  // Only the user's explicit choice lets it through, as for a failure.
  state.accept_unverified = true;
  EXPECT_TRUE(MailSetupCanAdvance(MailSetupStep::kCHECK, state));
}

// A certificate trusted for receiving is not asked about again for sending
// when one host serves both; another host, or one already pinned, is asked.
TEST(EMailAccountSetupTest, APinCarriesOverOnlyToTheSameUnpinnedHost) {
  EXPECT_TRUE(
      MailPinCarriesOver(u"mail.example.org"_s, u"Mail.Example.org "_s, {}));
  EXPECT_FALSE(
      MailPinCarriesOver(u"imap.example.org"_s, u"smtp.example.org"_s, {}));
  EXPECT_FALSE(MailPinCarriesOver(u"mail.example.org"_s, u"mail.example.org"_s,
                                  u"ab12"_s));
  EXPECT_FALSE(MailPinCarriesOver({}, {}, {}));
}

TEST(EMailAccountSetupTest, ADirectionNotUsedNeedsNoCheck) {
  MailSetupState state;
  state.account = Account(u"new"_s, u"a@example.org"_s);
  state.account.smtp.enabled = false;
  state.imap_check = MailCheckState::kPASSED;
  EXPECT_TRUE(MailSetupChecksPassed(state));
  EXPECT_TRUE(MailSetupCanAdvance(MailSetupStep::kCHECK, state));
}

// ------------------------------------------------------------- identities

/// A key database the rules can ask, made of a few known keys.
struct FakeKey {
  MailKeyFacts facts;
  QStringList emails;          ///< every user ID's address
  QStringList revoked_emails;  ///< addresses on revoked user IDs
  QString signing_subkey;      ///< a subkey fingerprint that signs, if any
};

class FakeKeyring {
 public:
  void Add(const QString& fpr, const QString& uid, QStringList emails,
           bool secret, int usability = 0, bool can_encrypt = true) {
    FakeKey key;
    key.facts.fingerprint = fpr;
    key.facts.key_id = fpr.right(16);
    key.facts.uid = uid;
    key.facts.usability = usability;
    key.facts.can_encrypt = can_encrypt;
    key.facts.has_secret = secret;
    key.facts.sign_usable = secret && usability < 2;
    key.emails = std::move(emails);
    keys_.append(key);
  }

  void RevokeUid(const QString& fpr, const QString& email) {
    for (auto& key : keys_) {
      if (key.facts.fingerprint == fpr) key.revoked_emails.append(email);
    }
  }

  void SetExpiry(const QString& fpr, qint64 expires_at) {
    for (auto& key : keys_) {
      if (key.facts.fingerprint == fpr) key.facts.expires_at = expires_at;
    }
  }

  void AddSigningSubkey(const QString& fpr, const QString& sub) {
    for (auto& key : keys_) {
      if (key.facts.fingerprint == fpr) key.signing_subkey = sub;
    }
  }

  [[nodiscard]] auto Ring() const -> MailKeyring {
    MailKeyring ring;
    const auto keys = keys_;
    ring.key_of = [keys](const QString& spec) -> std::optional<MailKeyFacts> {
      auto wanted = spec.trimmed().toUpper();
      if (wanted.endsWith(u'!')) wanted.chop(1);
      for (const auto& key : keys) {
        if (key.facts.fingerprint == wanted || key.facts.key_id == wanted ||
            (!key.signing_subkey.isEmpty() && key.signing_subkey == wanted)) {
          return key.facts;
        }
      }
      return std::nullopt;
    };
    ring.keys_for = [keys](const QString& email) {
      QList<MailKeyFacts> out;
      for (const auto& key : keys) {
        if (!key.emails.contains(email, Qt::CaseInsensitive)) continue;
        auto facts = key.facts;
        facts.uid_revoked = key.revoked_emails.contains(email);
        out.append(facts);
      }
      return out;
    };
    for (const auto& key : keys) {
      if (!key.facts.has_secret) continue;
      for (const auto& email : key.emails) {
        if (!ring.secret_addresses.contains(email)) {
          ring.secret_addresses.append(email);
        }
      }
    }
    return ring;
  }

 private:
  QList<FakeKey> keys_;
};

const QString kAlice = QString(40, u'A');
const QString kList = QString(40, u'C');
const QString kBob = QString(40, u'B');
const QString kCarol = QString(40, u'D');
const QString kOld = QString(40, u'E');

/// Alice's key carries her work and home addresses; the list alias has a
/// key of its own; Bob and Carol are other people.
auto StandardRing() -> FakeKeyring {
  FakeKeyring ring;
  ring.Add(kAlice, u"Alice Doe (work) <alice@work.example>"_s,
           {u"alice@work.example"_s, u"alice@home.example"_s}, true);
  ring.Add(kList, u"Alice Lists <lists@work.example>"_s,
           {u"lists@work.example"_s}, true);
  ring.Add(kBob, u"Bob <bob@example.org>"_s, {u"bob@example.org"_s}, false);
  ring.Add(kCarol, u"Carol <carol@example.org>"_s, {u"carol@example.org"_s},
           false);
  ring.Add(kOld, u"Alice <old@work.example>"_s, {u"old@work.example"_s}, true,
           2);
  return ring;
}

auto WorkAccount() -> MailAccountConfig {
  auto work = Account(u"work"_s, u"alice@work.example"_s);
  work.display_name = u"Alice Doe"_s;
  work.default_key_fpr = kAlice;
  MailAlias lists;
  lists.address = u"lists@work.example"_s;
  lists.default_key_fpr = kList;
  MailAlias plain;
  plain.address = u"a.doe@work.example"_s;
  plain.display_name = u"A. Doe"_s;
  work.aliases = {lists, plain};
  return work;
}

auto FindIdentity(const QList<MailIdentity>& identities, const QString& address)
    -> std::optional<MailIdentity> {
  for (const auto& identity : identities) {
    if (identity.address == address) return identity;
  }
  return std::nullopt;
}

TEST(EMailIdentityTest, AliasesAndEncryptToSelfSurviveTheirSettings) {
  auto work = WorkAccount();
  work.encrypt_to_self = true;
  const auto back = MailAccountConfig::FromJson(work.ToJson());
  ASSERT_EQ(back.aliases.size(), 2);
  EXPECT_EQ(back.aliases[0].address, u"lists@work.example"_s);
  EXPECT_EQ(back.aliases[0].default_key_fpr, kList);
  EXPECT_EQ(back.aliases[1].display_name, u"A. Doe"_s);
  EXPECT_TRUE(back.encrypt_to_self);

  // Settings written before either existed.
  auto old = work.ToJson();
  old.remove(u"aliases"_s);
  old.remove(u"encrypt_to_self"_s);
  const auto plain = MailAccountConfig::FromJson(old);
  EXPECT_TRUE(plain.aliases.isEmpty());
  EXPECT_FALSE(plain.encrypt_to_self);
  EXPECT_EQ(plain.default_key_fpr, kAlice);
}

TEST(EMailIdentityTest, AliasesAreTidiedAndOwned) {
  MailAlias spaced;
  spaced.address = u"  b@work.example "_s;
  MailAlias again;
  again.address = u"B@Work.Example"_s;
  MailAlias own;
  own.address = u"alice@work.example"_s;
  MailAlias named;
  named.address = u"Bee <c@work.example>"_s;
  MailAlias empty;
  const auto clean = MailCleanAliases({spaced, again, own, named, empty},
                                      u"alice@work.example"_s);
  ASSERT_EQ(clean.size(), 1);
  EXPECT_EQ(clean[0].address, u"b@work.example"_s);

  const auto work = WorkAccount();
  EXPECT_TRUE(work.OwnsAddress(u"LISTS@work.example"_s));
  EXPECT_TRUE(work.OwnsAddress(u"alice@work.example"_s));
  EXPECT_FALSE(work.OwnsAddress(u"bob@example.org"_s));
}

TEST(EMailIdentityTest, AKeyThatCannotSignSaysWhy) {
  auto ring = StandardRing();
  ring.Add(QString(40, u'F'), u"Gone <gone@x.example>"_s, {}, true, 3);
  const auto keys = ring.Ring();
  EXPECT_EQ(MailSigningKeyProblem(keys, kAlice), MailKeyProblem::kNONE);
  EXPECT_EQ(MailSigningKeyProblem(keys, kAlice.right(16)),
            MailKeyProblem::kNONE);
  EXPECT_EQ(MailSigningKeyProblem(keys, QString(40, u'9')),
            MailKeyProblem::kNOT_HERE);
  EXPECT_EQ(MailSigningKeyProblem(keys, kOld), MailKeyProblem::kEXPIRED);
  EXPECT_EQ(MailSigningKeyProblem(keys, QString(40, u'F')),
            MailKeyProblem::kREVOKED);
  EXPECT_EQ(MailSigningKeyProblem(keys, kBob), MailKeyProblem::kNO_SECRET);

  ring.AddSigningSubkey(kAlice, QString(40, u'1'));
  EXPECT_EQ(MailSigningKeyProblem(ring.Ring(), QString(40, u'1') + u'!'),
            MailKeyProblem::kNONE);
}

TEST(EMailIdentityTest, EveryAddressAnAccountSendsAsIsListed) {
  auto home = Account(u"home"_s, u"me@home.example"_s);
  auto work = WorkAccount();
  work.encrypt_to_self = true;
  auto off = Account(u"off"_s, u"off@x.example"_s);
  off.enabled = false;
  const auto ring = StandardRing().Ring();

  // The default account first, whatever the stored order.
  const auto identities = MailIdentities({home, work, off}, u"work"_s, ring);
  QStringList order;
  for (const auto& identity : identities) order.append(identity.address);
  EXPECT_EQ(order,
            (QStringList{u"alice@work.example"_s, u"lists@work.example"_s,
                         u"a.doe@work.example"_s, u"alice@home.example"_s,
                         u"me@home.example"_s}));

  const auto primary = FindIdentity(identities, u"alice@work.example"_s);
  ASSERT_TRUE(primary.has_value());
  EXPECT_EQ(primary->source, MailIdentity::Source::kPRIMARY);
  EXPECT_EQ(primary->key_state, MailKeyState::kOK);
  EXPECT_EQ(primary->key, kAlice);
  EXPECT_EQ(primary->Label(), u"Alice Doe <alice@work.example>"_s);

  // An alias signs with its own key.
  const auto lists = FindIdentity(identities, u"lists@work.example"_s);
  ASSERT_TRUE(lists.has_value());
  EXPECT_EQ(lists->source, MailIdentity::Source::kALIAS);
  EXPECT_EQ(lists->key, kList);
  EXPECT_EQ(lists->display_name, u"Alice Doe"_s);

  // An alias without one, which the account key does not carry: no key of
  // its own address, so the account key.
  const auto plain = FindIdentity(identities, u"a.doe@work.example"_s);
  ASSERT_TRUE(plain.has_value());
  EXPECT_EQ(plain->key, kAlice);
  EXPECT_EQ(plain->Label(), u"A. Doe <a.doe@work.example>"_s);

  // The other address on the account's key.
  const auto from_key = FindIdentity(identities, u"alice@home.example"_s);
  ASSERT_TRUE(from_key.has_value());
  EXPECT_EQ(from_key->source, MailIdentity::Source::kKEY_UID);
  EXPECT_EQ(from_key->account_id, u"work"_s);
  EXPECT_EQ(from_key->key, kAlice);

  // No chosen key and none for the address.
  const auto bare = FindIdentity(identities, u"me@home.example"_s);
  ASSERT_TRUE(bare.has_value());
  EXPECT_EQ(bare->key_state, MailKeyState::kNONE);
  EXPECT_TRUE(bare->key.isEmpty());

  // Encrypt to self is the account's, so every address it sends as has it.
  for (const auto& identity : identities) {
    EXPECT_EQ(identity.encrypt_to_self, identity.account_id == u"work"_s)
        << identity.address.toStdString();
  }

  EXPECT_FALSE(FindIdentity(identities, u"off@x.example"_s).has_value());
}

TEST(EMailIdentityTest, AnAddressAlreadyClaimedIsNotRepeatedFromTheKey) {
  auto work = WorkAccount();
  MailAlias home;
  home.address = u"alice@home.example"_s;
  work.aliases.append(home);
  const auto identities =
      MailIdentities({work}, u"work"_s, StandardRing().Ring());
  int count = 0;
  for (const auto& identity : identities) {
    if (identity.address == u"alice@home.example"_s) {
      ++count;
      EXPECT_EQ(identity.source, MailIdentity::Source::kALIAS);
      // The account key carries it, so it signs with that.
      EXPECT_EQ(identity.key, kAlice);
    }
  }
  EXPECT_EQ(count, 1);
}

TEST(EMailIdentityTest, AnAddressWithOneKeyOfItsOwnSignsWithIt) {
  auto me = Account(u"me"_s, u"lists@work.example"_s);
  const auto identities = MailIdentities({me}, u"me"_s, StandardRing().Ring());
  ASSERT_FALSE(identities.isEmpty());
  EXPECT_EQ(identities[0].key_state, MailKeyState::kOK);
  EXPECT_EQ(identities[0].key, kList);

  // Two usable keys for the address: which one is not a guess to make.
  auto ring = StandardRing();
  ring.Add(QString(40, u'7'), u"Lists <lists@work.example>"_s,
           {u"lists@work.example"_s}, true);
  const auto two = MailIdentities({me}, u"me"_s, ring.Ring());
  EXPECT_EQ(two[0].key_state, MailKeyState::kNONE);

  // A revoked user ID no longer binds the address.
  auto revoked = StandardRing();
  revoked.RevokeUid(kList, u"lists@work.example"_s);
  EXPECT_EQ(MailIdentities({me}, u"me"_s, revoked.Ring())[0].key_state,
            MailKeyState::kNONE);
}

TEST(EMailIdentityTest, AChosenKeyThatCannotSignHereIsReportedNotReplaced) {
  auto work = WorkAccount();
  // Another key database: Alice's key is not in it, but one key for her
  // address is. It is not used in its place.
  FakeKeyring other;
  other.Add(QString(40, u'8'), u"Alice <alice@work.example>"_s,
            {u"alice@work.example"_s}, true);
  const auto here = MailIdentities({work}, u"work"_s, other.Ring());
  const auto primary = FindIdentity(here, u"alice@work.example"_s);
  ASSERT_TRUE(primary.has_value());
  EXPECT_EQ(primary->key_state, MailKeyState::kUNUSABLE);
  EXPECT_EQ(primary->problem, MailKeyProblem::kNOT_HERE);
  EXPECT_EQ(primary->unusable_key, kAlice);
  EXPECT_TRUE(primary->key.isEmpty());

  // The same account in the database that holds the key.
  const auto there =
      FindIdentity(MailIdentities({work}, u"work"_s, StandardRing().Ring()),
                   u"alice@work.example"_s);
  ASSERT_TRUE(there.has_value());
  EXPECT_EQ(there->key_state, MailKeyState::kOK);

  // Expired, and only the public half.
  work.default_key_fpr = kOld;
  EXPECT_EQ(MailIdentities({work}, u"work"_s, StandardRing().Ring())[0].problem,
            MailKeyProblem::kEXPIRED);
  work.default_key_fpr = kBob;
  EXPECT_EQ(MailIdentities({work}, u"work"_s, StandardRing().Ring())[0].problem,
            MailKeyProblem::kNO_SECRET);
}

TEST(EMailIdentityTest, TheTabSendsAsWhatFromSays) {
  auto home = Account(u"home"_s, u"me@home.example"_s);
  const auto ring = StandardRing().Ring();
  const auto identities =
      MailIdentities({WorkAccount(), home}, u"work"_s, ring);

  const auto alias = MailTabIdentity(
      identities, u"Whoever <LISTS@work.example>"_s, {}, u"work"_s, ring);
  ASSERT_TRUE(alias.has_value());
  EXPECT_EQ(alias->key, kList);

  // Empty: the account the tab came from, else the default one.
  const auto origin =
      MailTabIdentity(identities, {}, u"home"_s, u"work"_s, ring);
  ASSERT_TRUE(origin.has_value());
  EXPECT_EQ(origin->address, u"me@home.example"_s);
  const auto fallback = MailTabIdentity(identities, {}, {}, u"work"_s, ring);
  ASSERT_TRUE(fallback.has_value());
  EXPECT_EQ(fallback->address, u"alice@work.example"_s);
  const auto gone =
      MailTabIdentity(identities, {}, u"deleted"_s, u"work"_s, ring);
  ASSERT_TRUE(gone.has_value());
  EXPECT_EQ(gone->address, u"alice@work.example"_s);

  // Typed and unknown: its own identity, with no account, and the only key
  // for the address -- never another account's.
  const auto typed = MailTabIdentity(identities, u"Bob <bob@example.org>"_s,
                                     u"work"_s, u"work"_s, ring);
  ASSERT_TRUE(typed.has_value());
  EXPECT_EQ(typed->source, MailIdentity::Source::kTYPED);
  EXPECT_TRUE(typed->account_id.isEmpty());
  EXPECT_EQ(typed->key_state, MailKeyState::kNONE);
  EXPECT_EQ(typed->Label(), u"Bob <bob@example.org>"_s);

  EXPECT_FALSE(MailTabIdentity({}, {}, {}, {}, ring).has_value());
}

TEST(EMailIdentityTest, TheSignerSaysWhoSends) {
  auto home = Account(u"home"_s, u"me@home.example"_s);
  const auto ring = StandardRing().Ring();
  const auto identities =
      MailIdentities({WorkAccount(), home}, u"home"_s, ring);

  // The alias whose own key it is, not the account it belongs to.
  auto guess =
      MailGuessEnvelope(identities, u"home"_s, {}, false, kList, {}, ring);
  EXPECT_EQ(guess.from, u"Alice Doe <lists@work.example>"_s);
  EXPECT_TRUE(guess.to.isEmpty()) << "signing alone never addresses anyone";

  // Alice's key, by key ID: her own address over the alias and the address
  // that is only on the key.
  guess = MailGuessEnvelope(identities, u"home"_s, {}, false, kAlice.right(16),
                            {}, ring);
  EXPECT_EQ(guess.from, u"Alice Doe <alice@work.example>"_s);

  // A key no account knows: its own address, without the comment.
  auto other = StandardRing();
  other.Add(QString(40, u'6'), u"Eve (laptop) <eve@x.example>"_s,
            {u"eve@x.example"_s}, true);
  guess = MailGuessEnvelope(identities, u"home"_s, {}, false, QString(40, u'6'),
                            {}, other.Ring());
  EXPECT_EQ(guess.from, u"Eve <eve@x.example>"_s);

  // One whose user ID has no address leaves From alone.
  other.Add(QString(40, u'5'), u"Nameless"_s, {}, true);
  guess = MailGuessEnvelope(identities, u"home"_s, {}, false, QString(40, u'5'),
                            {}, other.Ring());
  EXPECT_TRUE(guess.from.isEmpty());

  // A From the user wrote is kept.
  guess = MailGuessEnvelope(identities, u"home"_s, u"me@home.example"_s, false,
                            kList, {}, ring);
  EXPECT_TRUE(guess.from.isEmpty());
  ASSERT_TRUE(guess.sender.has_value());
  EXPECT_EQ(guess.sender->address, u"me@home.example"_s);
}

TEST(EMailIdentityTest, TheEncryptionKeysSayWhoReceives) {
  const auto ring = StandardRing().Ring();
  const auto identities = MailIdentities({WorkAccount()}, u"work"_s, ring);

  // Own key among them: it says who sends, and is not a recipient. Bob is
  // named once for two of his keys' worth of mentions.
  auto guess = MailGuessEnvelope(identities, u"work"_s, {}, false, {},
                                 {kBob, kAlice, kCarol, kBob.right(16)}, ring);
  EXPECT_EQ(guess.from, u"Alice Doe <alice@work.example>"_s);
  EXPECT_EQ(guess.to, (QStringList{u"Bob <bob@example.org>"_s,
                                   u"Carol <carol@example.org>"_s}));

  // No own key: the default account sends.
  guess = MailGuessEnvelope(identities, u"work"_s, {}, false, {}, {kBob}, ring);
  EXPECT_EQ(guess.from, u"Alice Doe <alice@work.example>"_s);
  EXPECT_EQ(guess.to, QStringList{u"Bob <bob@example.org>"_s});

  // Recipients already named: To is left alone.
  guess = MailGuessEnvelope(identities, u"work"_s, {}, true, {}, {kBob}, ring);
  EXPECT_TRUE(guess.to.isEmpty());

  // Encrypted only to the sender: a note to self.
  guess = MailGuessEnvelope(identities, u"work"_s, {}, false, kAlice, {kAlice},
                            ring);
  EXPECT_EQ(guess.to, QStringList{u"Alice Doe <alice@work.example>"_s});

  // The signer is never a recipient, even when it is not the sender's key.
  guess = MailGuessEnvelope(identities, u"work"_s, u"alice@work.example"_s,
                            false, kList, {kList, kBob}, ring);
  EXPECT_EQ(guess.to, QStringList{u"Bob <bob@example.org>"_s});
}

// An alias's key, or one on another address of the account, is as much the
// sender's as the account's own: like a single own key, it names nobody.
TEST(EMailIdentityTest, EveryIdentityOfTheSendingAccountIsOwn) {
  const auto ring = StandardRing().Ring();
  const auto identities = MailIdentities({WorkAccount()}, u"work"_s, ring);
  const auto from = u"Alice Doe <alice@work.example>"_s;

  // Only the alias's key: a note to self, as with the account's own key.
  auto guess =
      MailGuessEnvelope(identities, u"work"_s, from, false, {}, {kList}, ring);
  EXPECT_EQ(guess.to, QStringList{u"Alice Doe <alice@work.example>"_s});

  // With Bob's: Bob alone, the alias's key left out.
  guess = MailGuessEnvelope(identities, u"work"_s, from, false, {},
                            {kList, kBob}, ring);
  EXPECT_EQ(guess.to, QStringList{u"Bob <bob@example.org>"_s});

  // Sent from the alias, the account's own key is left out the same way.
  guess = MailGuessEnvelope(identities, u"work"_s, u"lists@work.example"_s,
                            false, {}, {kAlice, kBob}, ring);
  EXPECT_EQ(guess.to, QStringList{u"Bob <bob@example.org>"_s});

  // Another account's key is still somebody to address.
  auto other = Account(u"home"_s, u"carol@example.org"_s);
  other.default_key_fpr = kCarol;
  const auto both = MailIdentities({WorkAccount(), other}, u"work"_s, ring);
  guess = MailGuessEnvelope(both, u"work"_s, from, false, {}, {kCarol}, ring);
  EXPECT_EQ(guess.to, QStringList{u"Carol <carol@example.org>"_s});
}

// A ticked key group reaches the module as its members' key IDs, the way the
// host expands it, and possibly beside a member ticked on its own as well.
TEST(EMailIdentityTest, AKeyGroupFillsToFromItsMembers) {
  const auto ring = StandardRing().Ring();
  const auto identities = MailIdentities({WorkAccount()}, u"work"_s, ring);

  // Bob and Carol: both named, in the group's order.
  auto guess = MailGuessEnvelope(identities, u"work"_s, {}, false, {},
                                 {kBob.right(16), kCarol.right(16)}, ring);
  EXPECT_EQ(guess.from, u"Alice Doe <alice@work.example>"_s);
  EXPECT_EQ(guess.to, (QStringList{u"Bob <bob@example.org>"_s,
                                   u"Carol <carol@example.org>"_s}));

  // A group holding the sender's own key, plus Bob ticked on his own too:
  // the own key is left out and Bob is named once.
  guess =
      MailGuessEnvelope(identities, u"work"_s, u"alice@work.example"_s, false,
                        {}, {kAlice.right(16), kBob.right(16), kBob}, ring);
  EXPECT_EQ(guess.to, QStringList{u"Bob <bob@example.org>"_s});

  // Members this database cannot name say nothing: To stays empty.
  guess =
      MailGuessEnvelope(identities, u"work"_s, u"alice@work.example"_s, false,
                        {}, {QString(16, u'7'), QString(16, u'8')}, ring);
  EXPECT_TRUE(guess.to.isEmpty());

  // Encrypt to self adds nothing when the group already holds the own key:
  // the member arrives as a key ID and still counts as the sender's.
  const auto alice = FindIdentity(identities, u"alice@work.example"_s);
  ASSERT_TRUE(alice.has_value());
  EXPECT_TRUE(MailKeyBelongsTo(*alice, kAlice.right(16), ring));
}

TEST(EMailIdentityTest, AnotherPersonsKeyClaimingMyAddressIsNotMine) {
  auto ring = StandardRing();
  ring.Add(QString(40, u'4'), u"Mallory <alice@work.example>"_s,
           {u"alice@work.example"_s}, false);
  const auto keys = ring.Ring();
  const auto identities = MailIdentities({WorkAccount()}, u"work"_s, keys);
  const auto guess = MailGuessEnvelope(identities, u"work"_s, {}, false, {},
                                       {QString(40, u'4')}, keys);
  EXPECT_EQ(guess.to, QStringList{u"Mallory <alice@work.example>"_s});
}

TEST(EMailIdentityTest, WithNoAccountTheOneOwnSigningKeySends) {
  auto ring = StandardRing();
  const auto keys = ring.Ring();
  auto guess = MailGuessEnvelope({}, {}, {}, false, {}, {kBob, kList}, keys);
  EXPECT_EQ(guess.from, u"Alice Lists <lists@work.example>"_s);
  EXPECT_EQ(guess.to, QStringList{u"Bob <bob@example.org>"_s});

  // Two own keys: which one sends is not clear.
  guess = MailGuessEnvelope({}, {}, {}, false, {}, {kBob, kList, kAlice}, keys);
  EXPECT_TRUE(guess.from.isEmpty());

  // An own key that cannot sign is not someone who sends mail.
  guess = MailGuessEnvelope({}, {}, {}, false, {}, {kBob, kOld}, keys);
  EXPECT_TRUE(guess.from.isEmpty());
}

TEST(EMailIdentityTest, EncryptToSelfUsesAKeyThatCanBeReadHere) {
  const auto ring = StandardRing().Ring();
  const auto identities = MailIdentities({WorkAccount()}, u"work"_s, ring);
  const auto primary = FindIdentity(identities, u"alice@work.example"_s);
  ASSERT_TRUE(primary.has_value());
  EXPECT_EQ(MailSelfEncryptKey(*primary, identities, ring).key_id,
            kAlice.right(16));

  // A signing-only key: the address's one key that can encrypt instead.
  auto signing_only = StandardRing();
  signing_only.Add(QString(40, u'3'), u"Me <me@x.example>"_s,
                   {u"me@x.example"_s}, true, 0, false);
  signing_only.Add(QString(40, u'2'), u"Me <me@x.example>"_s,
                   {u"me@x.example"_s}, true, 0, true);
  auto me = Account(u"me"_s, u"me@x.example"_s);
  me.default_key_fpr = QString(40, u'3');
  const auto mine = MailIdentities({me}, u"me"_s, signing_only.Ring()).front();
  EXPECT_EQ(MailSelfEncryptKey(mine, {}, signing_only.Ring()).key_id,
            QString(40, u'2').right(16));

  // A chosen key that cannot be used here: none, as for signing.
  FakeKeyring empty;
  const auto unusable =
      MailIdentities({WorkAccount()}, u"work"_s, empty.Ring()).front();
  const auto none = MailSelfEncryptKey(unusable, {}, empty.Ring());
  EXPECT_TRUE(none.key_id.isEmpty());
  EXPECT_EQ(none.problem, MailKeyProblem::kNOT_HERE);

  // Only someone else's public key for the address: never used.
  FakeKeyring theirs;
  theirs.Add(QString(40, u'1'), u"Me <me@x.example>"_s, {u"me@x.example"_s},
             false);
  auto bare = Account(u"me"_s, u"me@x.example"_s);
  const auto plain = MailIdentities({bare}, u"me"_s, theirs.Ring()).front();
  EXPECT_TRUE(MailSelfEncryptKey(plain, {}, theirs.Ring()).key_id.isEmpty());
}

TEST(EMailIdentityTest, AnAliasWithASigningOnlyKeyEncryptsToTheAccountsKey) {
  auto keys = StandardRing();
  const auto signer = QString(40, u'5');
  keys.Add(signer, u"Signer <signer@work.example>"_s,
           {u"signer@work.example"_s}, true, 0, false);
  auto work = WorkAccount();
  work.encrypt_to_self = true;
  MailAlias alias;
  alias.address = u"news@work.example"_s;
  alias.default_key_fpr = signer;
  work.aliases.append(alias);
  const auto ring = keys.Ring();
  const auto identities = MailIdentities({work}, u"work"_s, ring);
  const auto news = FindIdentity(identities, u"news@work.example"_s);
  ASSERT_TRUE(news.has_value());

  // Its own key cannot be encrypted to, and no key carries its address: the
  // account's own key reads the copy.
  EXPECT_EQ(MailSelfEncryptKey(*news, identities, ring).key_id,
            kAlice.right(16));
  const auto now = QDateTime::fromSecsSinceEpoch(1'800'000'000);
  EXPECT_FALSE(MailCheckIdentity(*news, identities, ring, now).self_unreadable);

  // Without its account to fall back on, none.
  EXPECT_TRUE(MailSelfEncryptKey(*news, {}, ring).key_id.isEmpty());
  EXPECT_TRUE(MailCheckIdentity(*news, {}, ring, now).self_unreadable);
}

TEST(EMailIdentityTest, AReplyComesFromTheAddressThatCouldReadIt) {
  const auto ring = StandardRing().Ring();
  auto home = Account(u"home"_s, u"me@home.example"_s);
  const auto identities =
      MailIdentities({home, WorkAccount()}, u"home"_s, ring);

  // Default order when the message names none of the keys.
  const auto plain = MailReplyOwnAddresses(identities, {}, ring).All();
  ASSERT_FALSE(plain.isEmpty());
  EXPECT_EQ(plain.front(), u"me@home.example"_s);

  // Encrypted to the list alias's key: that alias answers first.
  const auto list_split = MailReplyOwnAddresses(identities, {kList}, ring);
  EXPECT_EQ(list_split.reading,
            QStringList{u"Alice Doe <lists@work.example>"_s});
  const auto to_list = list_split.All();
  // An alias without a name of its own goes by the account's.
  EXPECT_EQ(to_list.front(), u"Alice Doe <lists@work.example>"_s);
  EXPECT_EQ(to_list.size(), plain.size());

  // Encrypted to Alice's key: her addresses come first, the account's own
  // before the others on her key.
  const auto to_alice = MailReplyOwnAddresses(identities, {kAlice}, ring).All();
  EXPECT_EQ(to_alice.front(), u"Alice Doe <alice@work.example>"_s);
  EXPECT_TRUE(to_alice.indexOf(u"me@home.example"_s) >
              to_alice.indexOf(u"Alice Doe <alice@home.example>"_s));
}

TEST(EMailIdentityTest, EnvelopeCheckFindsWhatTheKeysDisagreeWith) {
  const auto ring = StandardRing().Ring();
  const auto identities = MailIdentities({WorkAccount()}, u"work"_s, ring);
  const auto alice = FindIdentity(identities, u"alice@work.example"_s);
  ASSERT_TRUE(alice.has_value());
  const auto from = u"Alice Doe <alice@work.example>"_s;

  // Everything in agreement, including the sender's own key: nothing to say.
  auto check = MailCheckEnvelope(from, {u"Bob <bob@example.org>"_s},
                                 kAlice.right(16), {kBob, kAlice}, alice, ring);
  EXPECT_TRUE(check.IsEmpty());

  // A key carrying any of the sender's addresses but not From's own.
  check = MailCheckEnvelope(from, {}, kList, {}, alice, ring);
  EXPECT_TRUE(check.signer_not_from);
  // A signing subkey stands for its key.
  auto with_sub = StandardRing();
  with_sub.AddSigningSubkey(kAlice, QString(40, u'9'));
  check = MailCheckEnvelope(from, {}, QString(40, u'9') + u"!"_s, {}, alice,
                            with_sub.Ring());
  EXPECT_FALSE(check.signer_not_from);
  // A signer this database does not know is left to the signing itself.
  check = MailCheckEnvelope(from, {}, QString(40, u'7'), {}, alice, ring);
  EXPECT_FALSE(check.signer_not_from);

  // Carol is addressed but no key of hers was chosen; Bob's key was, but
  // Bob is not addressed.
  check = MailCheckEnvelope(from, {u"Carol <carol@example.org>"_s}, {},
                            {kBob, kAlice}, alice, ring);
  EXPECT_EQ(check.unreadable, QStringList{u"Carol <carol@example.org>"_s});
  ASSERT_EQ(check.unaddressed.size(), 1);
  EXPECT_EQ(check.unaddressed.front().fingerprint, kBob);

  // The key Encrypt to self added for an alias is the account's, not the
  // alias's: still not someone the message forgot to address.
  const auto lists = FindIdentity(identities, u"lists@work.example"_s);
  ASSERT_TRUE(lists.has_value());
  check = MailCheckEnvelope(u"lists@work.example"_s, {u"bob@example.org"_s}, {},
                            {kBob, kAlice}, lists, ring);
  ASSERT_EQ(check.unaddressed.size(), 1);
  EXPECT_EQ(check.unaddressed.front().fingerprint, kAlice);
  check = MailCheckEnvelope(u"lists@work.example"_s, {u"bob@example.org"_s}, {},
                            {kBob, kAlice}, lists, ring, kAlice.right(16));
  EXPECT_TRUE(check.IsEmpty());

  // A key whose user ID for the address is revoked does not count.
  auto revoked = StandardRing();
  revoked.RevokeUid(kBob, u"bob@example.org"_s);
  check = MailCheckEnvelope(from, {u"bob@example.org"_s}, {}, {kBob}, alice,
                            revoked.Ring());
  EXPECT_EQ(check.unreadable, QStringList{u"bob@example.org"_s});

  // Sign only: the recipients are not checked against any key.
  check = MailCheckEnvelope(from, {u"carol@example.org"_s}, kAlice, {}, alice,
                            ring);
  EXPECT_TRUE(check.IsEmpty());

  // A key group arrives as its members' key IDs: Bob, addressed, counts as
  // chosen; Carol, a member nobody addressed, is named; the sender's own key
  // in the group is not.
  check = MailCheckEnvelope(
      from, {u"Bob <bob@example.org>"_s}, {},
      {kBob.right(16), kCarol.right(16), kAlice.right(16)}, alice, ring);
  EXPECT_TRUE(check.unreadable.isEmpty());
  ASSERT_EQ(check.unaddressed.size(), 1);
  EXPECT_EQ(check.unaddressed.front().fingerprint, kCarol);
}

TEST(EMailIdentityTest, IdentityHealthWarnsBeforeTheKeyExpires) {
  const auto now = QDateTime::fromSecsSinceEpoch(1'800'000'000);
  const qint64 day = 24 * 60 * 60;
  auto keys = StandardRing();
  keys.SetExpiry(kAlice, now.toSecsSinceEpoch() + (10 * day));
  auto ring = keys.Ring();
  auto alice = FindIdentity(MailIdentities({WorkAccount()}, u"work"_s, ring),
                            u"alice@work.example"_s);
  ASSERT_TRUE(alice.has_value());
  auto health = MailCheckIdentity(*alice, {}, ring, now);
  ASSERT_TRUE(health.expires_soon.has_value());
  EXPECT_EQ(health.expires_soon->toSecsSinceEpoch(),
            now.toSecsSinceEpoch() + (10 * day));
  EXPECT_FALSE(health.self_unreadable);

  // Further away than the window, or never: nothing.
  keys.SetExpiry(kAlice, now.toSecsSinceEpoch() + (60 * day));
  ring = keys.Ring();
  EXPECT_FALSE(MailCheckIdentity(*alice, {}, ring, now).expires_soon);
  keys.SetExpiry(kAlice, 0);
  ring = keys.Ring();
  EXPECT_FALSE(MailCheckIdentity(*alice, {}, ring, now).expires_soon);
}

TEST(EMailIdentityTest, IdentityHealthWarnsWhenOwnCopyCannotBeRead) {
  const auto now = QDateTime::fromSecsSinceEpoch(1'800'000'000);
  // A signing-only key and no other key of the address that can encrypt.
  FakeKeyring keys;
  keys.Add(QString(40, u'3'), u"Me <me@x.example>"_s, {u"me@x.example"_s}, true,
           0, false);
  auto me = Account(u"me"_s, u"me@x.example"_s);
  me.default_key_fpr = QString(40, u'3');
  me.encrypt_to_self = true;
  const auto ring = keys.Ring();
  const auto mine = MailIdentities({me}, u"me"_s, ring).front();
  EXPECT_TRUE(mine.encrypt_to_self);
  EXPECT_TRUE(MailCheckIdentity(mine, {}, ring, now).self_unreadable);
  // Off in the account: not a concern.
  me.encrypt_to_self = false;
  const auto off = MailIdentities({me}, u"me"_s, ring).front();
  EXPECT_FALSE(MailCheckIdentity(off, {}, ring, now).self_unreadable);

  // An unusable key is reported as that already, not twice.
  FakeKeyring empty;
  auto work = WorkAccount();
  work.encrypt_to_self = true;
  const auto unusable = MailIdentities({work}, u"work"_s, empty.Ring()).front();
  EXPECT_FALSE(
      MailCheckIdentity(unusable, {}, empty.Ring(), now).self_unreadable);
}

}  // namespace
