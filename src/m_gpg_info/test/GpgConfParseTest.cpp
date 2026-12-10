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

#include "GpgConfParse.h"

// Captured from gpgconf 2.4 on Linux, trimmed.

TEST(GpgConfParseTest, ComponentsAreNameDescriptionAndPath) {
  const auto components = ParseGpgConfComponents(
      "gpg:OpenPGP:/usr/bin/gpg\n"
      "gpg-agent:Private Keys:/usr/bin/gpg-agent\n"
      "not a component line\n"
      "a:b:c:d\n"
      "\n");
  ASSERT_EQ(components.size(), 2);
  EXPECT_EQ(components[0].name, "gpg");
  EXPECT_EQ(components[0].desc, "OpenPGP");
  EXPECT_EQ(components[0].path, "/usr/bin/gpg");
  EXPECT_EQ(components[1].name, "gpg-agent");
  EXPECT_EQ(components[1].desc, "Private Keys");
}

TEST(GpgConfParseTest, DirsAreNameAndValue) {
  const auto dirs = ParseGpgConfDirs(
      "sysconfdir:/etc/gnupg\n"
      "homedir:/home/u/.gnupg\n"
      "agent-socket:/run/user/1000/gnupg/S.gpg-agent\n"
      "three:fields:here\n");
  ASSERT_EQ(dirs.size(), 3);
  EXPECT_EQ(dirs[1].first, "homedir");
  EXPECT_EQ(dirs[1].second, "/home/u/.gnupg");
}

// gpgconf escapes ':' and '%' in every field, on every platform, not only
// the colon of a Windows drive.
TEST(GpgConfParseTest, PathsAreUnescapedEverywhere) {
  const auto components = ParseGpgConfComponents(
      "gpg:OpenPGP%3a signing:/home/u/100%25keys/bin/gpg\n"
      "gpgsm:S/MIME:C%3a\\Program Files\\GnuPG\\bin\\gpgsm.exe\n");
  ASSERT_EQ(components.size(), 2);
  EXPECT_EQ(components[0].desc, "OpenPGP: signing");
  EXPECT_EQ(components[0].path, "/home/u/100%keys/bin/gpg");
  EXPECT_EQ(components[1].path, "C:\\Program Files\\GnuPG\\bin\\gpgsm.exe");

  const auto dirs = ParseGpgConfDirs("homedir:/home/u/100%25keys%3aold\n");
  ASSERT_EQ(dirs.size(), 1);
  EXPECT_EQ(dirs[0].second, "/home/u/100%keys:old");
}

TEST(GpgConfParseTest, OptionsFallUnderTheGroupListedBeforeThem) {
  const auto options = ParseGpgConfOptions(
      "Monitor:1:0:Options controlling the diagnostic output::::::\n"
      "verbose:16:0:verbose:0:0::::\n"
      "Keyserver:1:0:Configuration for Keyservers::::::\n"
      "keyserver:0:0:use keyserver at URL:1:1::::\"hkps%3a//x\n"
      "too:few:fields\n");
  ASSERT_EQ(options.size(), 4);
  EXPECT_EQ(options[0].name, "Monitor");
  EXPECT_TRUE(options[0].group.isEmpty()) << "a group is not in itself";
  EXPECT_EQ(options[1].name, "verbose");
  EXPECT_EQ(options[1].group, "Monitor");
  EXPECT_EQ(options[1].flags, "16");
  EXPECT_EQ(options[3].name, "keyserver");
  EXPECT_EQ(options[3].group, "Keyserver");
  EXPECT_EQ(options[3].description, "use keyserver at URL");
  EXPECT_EQ(options[3].value, "hkps://x");
}

// What the Options tab shows: no escapes, and no '"' that only marks a string.
TEST(GpgConfParseTest, OptionFieldsAreUnescaped) {
  const auto options = ParseGpgConfOptions(
      "keyserver:0:0:use keyserver at URL%3a 100%25 sure:1:1:URL:"
      "\"hkps%3a//keys.openpgp.org:\"hkps%3a//a:\"hkps%3a//b\n"
      "verbose:16:0:verbose:0:0::5::7\n");
  ASSERT_EQ(options.size(), 2);
  EXPECT_EQ(options[0].description, "use keyserver at URL: 100% sure");
  EXPECT_EQ(options[0].argname, "URL");
  EXPECT_EQ(options[0].default_value, "hkps://keys.openpgp.org");
  EXPECT_EQ(options[0].argdef, "hkps://a");
  EXPECT_EQ(options[0].value, "hkps://b");
  // A number has no quote to take off.
  EXPECT_EQ(options[1].default_value, "5");
  EXPECT_EQ(options[1].value, "7");
}

TEST(GpgConfParseTest, NothingIsReadFromNothing) {
  EXPECT_TRUE(ParseGpgConfComponents({}).isEmpty());
  EXPECT_TRUE(ParseGpgConfDirs({}).isEmpty());
  EXPECT_TRUE(ParseGpgConfOptions({}).isEmpty());
}
