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

#pragma once

#include <cstdint>

// The test targets define this on the command line; the module build does
// not, so it is set here and guarded rather than assumed either way.
#ifndef VMIME_STATIC
#define VMIME_STATIC
#endif
#include <vmime/exception.hpp>

/**
 * @brief Sign-in stopped on this side, before any password was sent.
 *
 * vmime calls every sign-in failure an authentication_error, a server
 * refusing the password among them. These are this module's own refusals,
 * and have their own type so that they are never reported as a wrong
 * password. Raised by SecureAuthenticator (EMailTlsSetup.cpp), named by the
 * classifier (EMailNetError.cpp). Header-only, like
 * EMailCertificateDistrusted.h, so that the classifier's own tests need no
 * TLS code to link.
 */
class AuthNotAttemptedException
    : public vmime::exceptions::authentication_error {
 public:
  enum class Reason : uint8_t {
    kCLEARTEXT,     ///< the connection is not encrypted
    kNO_MECHANISM,  ///< the server offers no way to sign in with a password
  };

  explicit AuthNotAttemptedException(Reason reason)
      : authentication_error(
            reason == Reason::kCLEARTEXT
                ? "refusing to authenticate over an unencrypted connection"
                : "the server offers neither PLAIN nor LOGIN"),
        reason_(reason) {}

  [[nodiscard]] auto Why() const -> Reason { return reason_; }

  // vmime copies exceptions it chains through clone(), and the classifier
  // tells them apart by type, so the copy must keep it.
  [[nodiscard]] auto clone() const -> vmime::exception* override {
    return new AuthNotAttemptedException(*this);
  }

 private:
  Reason reason_;
};
