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

#include "NoteCrypto.h"

using namespace gf::notes;

TEST(NoteCryptoTest, AnErrorIsReadWithoutItsSource) {
  // GnuPG's errors carry the source that made them in the top bits: gpgme
  // for a bad passphrase, pinentry for a cancel.
  constexpr uint32_t kSourceGpgme = 7U << 24;
  constexpr uint32_t kSourcePinentry = 5U << 24;
  EXPECT_EQ(CryptoErrorOf(kSourceGpgme | 11U), CryptoError::kBAD_PASSPHRASE);
  EXPECT_EQ(CryptoErrorOf(kSourcePinentry | 99U), CryptoError::kCANCELED);
  EXPECT_EQ(CryptoErrorOf(kSourceGpgme | 17U), CryptoError::kNO_SECKEY);
  EXPECT_EQ(CryptoErrorOf(kSourceGpgme | 79U), CryptoError::kINV_DATA);
  EXPECT_EQ(CryptoErrorOf(kSourceGpgme | 177U), CryptoError::kNO_PASSPHRASE);
  // The rPGP engine's codes have no source at all.
  EXPECT_EQ(CryptoErrorOf(11U), CryptoError::kBAD_PASSPHRASE);
  EXPECT_EQ(CryptoErrorOf(0U), CryptoError::kNONE);
}
