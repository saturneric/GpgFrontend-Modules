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

// The account list's store, against the harness's settings file: the one
// guard against losing accounts (a list it cannot read, or one a newer
// build wrote, is neither read nor written over), the default it keeps,
// and the account it offers first.

#include <gtest/gtest.h>

#include <array>

#include "EMailAccountStore.h"
#include "EMailCredentialStore.h"
#include "GFModule.h"

using namespace Qt::StringLiterals;

// What the harness saw stored, in EMailSdkStubs.cpp.
namespace harness {
extern bool LastSaveUsedSecureValue;
}  // namespace harness

namespace {

using EMailAccountStore::LoadOutcome;

constexpr std::array<const char*, 3> kKeys = {"schema_version", "accounts",
                                              "default_account"};

void Put(const char* key, const QVariant& value) {
  gf::sdk::SetSetting(GFModuleSdkContext(), GF_SETTING_MODULE, key, value);
}

auto Get(const char* key) -> QVariant {
  return gf::sdk::Setting(GFModuleSdkContext(), GF_SETTING_MODULE, key);
}

/// An account with an id; usable unless @p usable is false (no address).
auto Account(const QString& id, bool enabled = true, bool usable = true)
    -> MailAccountConfig {
  MailAccountConfig account;
  account.id = id;
  account.enabled = enabled;
  if (usable) account.address = id + u"@example.test"_s;
  account.smtp.enabled = true;
  account.smtp.host = u"smtp.example.test"_s;
  return account;
}

auto Ids(const QList<MailAccountConfig>& accounts) -> QStringList {
  QStringList ids;
  for (const auto& account : accounts) ids << account.id;
  return ids;
}

class EMailAccountStoreTest : public ::testing::Test {
 protected:
  void SetUp() override { Clear(); }
  void TearDown() override { Clear(); }

  static void Clear() {
    for (const auto* key : kKeys) {
      gf::sdk::RemoveSetting(GFModuleSdkContext(), GF_SETTING_MODULE, key);
    }
  }
};

TEST_F(EMailAccountStoreTest, AProfileWithoutAccountsReadsEmptyAndMayStore) {
  const auto result = EMailAccountStore::LoadChecked();
  EXPECT_EQ(result.outcome, LoadOutcome::kOK);
  EXPECT_TRUE(result.accounts.isEmpty());
  EXPECT_TRUE(result.MayStore());

  // A blank value is no list either, not a corrupt one.
  Put("accounts", u"  "_s);
  EXPECT_EQ(EMailAccountStore::LoadChecked().outcome, LoadOutcome::kOK);
}

TEST_F(EMailAccountStoreTest, AccountsAreStoredInOrderAndOnlyWithAnId) {
  EMailAccountStore::Store({Account(u"b"_s), Account({}), Account(u"a"_s)},
                           u"a"_s);
  const auto result = EMailAccountStore::LoadChecked();
  EXPECT_EQ(result.outcome, LoadOutcome::kOK);
  EXPECT_EQ(Ids(result.accounts), (QStringList{u"b"_s, u"a"_s}));
  EXPECT_EQ(EMailAccountStore::StoredDefaultId(), u"a"_s);
  EXPECT_EQ(Get("schema_version").toInt(), 1);
}

TEST_F(EMailAccountStoreTest,
       AListANewerBuildWroteIsNeitherReadNorWrittenOver) {
  EMailAccountStore::Store({Account(u"a"_s)}, u"a"_s);
  Put("schema_version", 2);
  const auto stored = Get("accounts");

  const auto result = EMailAccountStore::LoadChecked();
  EXPECT_EQ(result.outcome, LoadOutcome::kNEWER);
  EXPECT_TRUE(result.accounts.isEmpty());
  EXPECT_FALSE(result.MayStore());
  EXPECT_TRUE(EMailAccountStore::Load().isEmpty());

  // A caller that stores anyway changes nothing.
  EMailAccountStore::Store({Account(u"b"_s)}, u"b"_s);
  EXPECT_EQ(Get("accounts"), stored);
  EXPECT_EQ(Get("schema_version").toInt(), 2);
  EXPECT_EQ(EMailAccountStore::StoredDefaultId(), u"a"_s);
}

TEST_F(EMailAccountStoreTest, AListThatDoesNotParseIsUnreadableNotEmpty) {
  for (const auto& raw : {u"[{\"id\": \"a\""_s, u"{\"id\": \"a\"}"_s}) {
    Put("schema_version", 1);
    Put("accounts", raw);
    const auto result = EMailAccountStore::LoadChecked();
    EXPECT_EQ(result.outcome, LoadOutcome::kUNREADABLE) << raw.toStdString();
    EXPECT_FALSE(result.MayStore()) << raw.toStdString();
  }
}

TEST_F(EMailAccountStoreTest, ADefaultNoLongerListedFallsBackToTheFirst) {
  EMailAccountStore::Store({Account(u"a"_s), Account(u"b"_s)}, u"gone"_s);
  EXPECT_EQ(EMailAccountStore::StoredDefaultId(), u"a"_s);
  EMailAccountStore::Store({}, u"a"_s);
  EXPECT_TRUE(EMailAccountStore::StoredDefaultId().isEmpty());
}

TEST_F(EMailAccountStoreTest, TheAccountOfferedFirstIsNeverADisabledOne) {
  // The stored default, while it is enabled.
  EMailAccountStore::Store({Account(u"a"_s), Account(u"b"_s)}, u"b"_s);
  EXPECT_EQ(EMailAccountStore::DefaultAccount().id, u"b"_s);

  // A disabled default: the first usable account.
  EMailAccountStore::Store(
      {Account(u"a"_s, true, false), Account(u"b"_s, false), Account(u"c"_s)},
      u"b"_s);
  EXPECT_EQ(EMailAccountStore::DefaultAccount().id, u"c"_s);

  // None usable: the first enabled one.
  EMailAccountStore::Store(
      {Account(u"a"_s, false), Account(u"b"_s, true, false)}, u"a"_s);
  EXPECT_EQ(EMailAccountStore::DefaultAccount().id, u"b"_s);

  // None enabled: none at all.
  EMailAccountStore::Store({Account(u"a"_s, false)}, u"a"_s);
  EXPECT_TRUE(EMailAccountStore::DefaultAccount().id.isEmpty());
}

TEST(EMailCredentialStoreTest, AnAccountWithoutAnIdHasNoCredential) {
  const auto secret = EMailSecret::CopyFrom(u"hunter2"_s);
  harness::LastSaveUsedSecureValue = false;
  EXPECT_FALSE(EMailCredentialStore::Save({}, *secret));
  EXPECT_FALSE(harness::LastSaveUsedSecureValue);
  EXPECT_TRUE(EMailCredentialStore::Load({})->IsEmpty());
  EXPECT_FALSE(EMailCredentialStore::Has({}));
  EMailCredentialStore::Remove({});
}

TEST(EMailCredentialStoreTest, APasswordGoesToTheSecureDurableStore) {
  const auto secret = EMailSecret::CopyFrom(u"hunter2"_s);
  harness::LastSaveUsedSecureValue = false;
  EXPECT_TRUE(EMailCredentialStore::Save(u"account-id"_s, *secret));
  EXPECT_TRUE(harness::LastSaveUsedSecureValue);
}

TEST(EMailCredentialStoreTest, OnlyAProtectedKeyStoresSilently) {
  // The harness's Host reports a key in the system keychain.
  EXPECT_EQ(EMailCredentialStore::CurrentProtection(),
            EMailCredentialStore::ProtectionLevel::kKEYCHAIN);
  EXPECT_TRUE(EMailCredentialStore::MayPersistSilently());
}

}  // namespace
