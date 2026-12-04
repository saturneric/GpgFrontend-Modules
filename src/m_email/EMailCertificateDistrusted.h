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

// The test targets define this on the command line; the module build does
// not, so it is set here and guarded rather than assumed either way.
#ifndef VMIME_STATIC
#define VMIME_STATIC
#endif
#include <vmime/security/cert/certificateException.hpp>

/**
 * @brief The system refused a certificate it knows to be bad: revoked, or
 * marked "never trust" by the user, an administrator or the system vendor.
 *
 * Its own type, so that it is never mistaken for "not trusted", the one
 * certificate failure a user may answer by pinning the certificate. Raised by
 * the verifier (EMailTlsSetup.cpp), named by the classifier
 * (EMailNetError.cpp). Header-only, so that the classifier's own tests need
 * no TLS code to link.
 */
class CertificateDistrustedException
    : public vmime::security::cert::certificateException {
 public:
  CertificateDistrustedException()
      : certificateException(
            "The certificate is revoked or distrusted by the system.") {}

  // vmime copies exceptions it chains through clone(), and the classifier
  // tells them apart by type, so the copy must keep it.
  [[nodiscard]] auto clone() const -> vmime::exception* override {
    return new CertificateDistrustedException(*this);
  }
};
