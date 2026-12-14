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

#include "EMailSecret.h"

#include <QByteArray>
#include <QString>

#include "GFModule.h"

void EMailSecret::Wipe() {
  if (!buf_) return;
  // Release wipes too; zeroing first erases the bytes even if a release
  // were ever to be deferred.
  buf_.Zeroize();
  buf_.Reset();
}

auto EMailSecret::StdStringCopy() const -> std::string {
  const auto* data = buf_ ? buf_.Data() : nullptr;
  if (data == nullptr) return {};
  return {data, buf_.Size()};
}

auto EMailSecret::AdoptBuffer(GFSDKContext* ctx, GFBufferRef source)
    -> std::shared_ptr<EMailSecret> {
  auto secret = std::make_shared<EMailSecret>();
  if (source != nullptr) secret->buf_ = GFBuf(ctx, source);
  return secret;
}

auto EMailSecret::CopyFrom(const QString& text)
    -> std::shared_ptr<EMailSecret> {
  auto secret = std::make_shared<EMailSecret>();

  // A freshly built temporary, so its buffer is unshared and overwriting it
  // reaches the bytes rather than detaching a copy -- which is exactly the
  // distinction this class exists to make. The QString the caller holds is
  // still beyond reach; that is theirs to let go of quickly.
  auto utf8 = text.toUtf8();
  secret->buf_ = GFBuf::Copy(GFModuleSdkContext(), utf8);
  gf::sdk::WipeIfDetached(utf8);
  return secret;
}
