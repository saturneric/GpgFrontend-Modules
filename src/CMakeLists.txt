# Copyright (C) 2021-2024 Saturneric <eric@bktus.com>
#
# This file is part of GpgFrontend.
#
# GpgFrontend is free software: you can redistribute it and/or modify
# it under the terms of the GNU General Public License as published by
# the Free Software Foundation, either version 3 of the License, or
# (at your option) any later version.
#
# GpgFrontend is distributed in the hope that it will be useful,
# but WITHOUT ANY WARRANTY; without even the implied warranty of
# MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
# GNU General Public License for more details.
#
# You should have received a copy of the GNU General Public License
# along with GpgFrontend. If not, see <https://www.gnu.org/licenses/>.
#
# The initial version of the source code is inherited from
# the gpg4usb project, which is under GPL-3.0-or-later.
#
# All the source code of GpgFrontend was modified and released by
# Saturneric <eric@bktus.com> starting on May 12, 2021.
#
# SPDX-License-Identifier: GPL-3.0-or-later

# modules
add_subdirectory(m_key_server_sync)
add_subdirectory(m_email)

# No network and no GnuPG: an inspector reads bytes and nothing else, so it is
# fine in the sandboxed build too.
add_subdirectory(m_pgp_inspect)
add_subdirectory(m_notes)

# Local only: tokens are made and read in memory, so the sandbox keeps it.
add_subdirectory(m_im)

if(GPGFRONTEND_MODULES_WEB_ENGINE)
  add_subdirectory(m_web_engine)
endif()

# Updates come from the App Store or Flathub; these builds have no update
# check (PrivacyPolicy.md 4.1).
if(NOT GPGFRONTEND_BUILD_FLAVOR MATCHES "^(sandbox|flatpak)$")
  add_subdirectory(m_ver_check)
endif()

# GnuPG-only, so it follows the engine: the flavors without GnuPG (the App
# Store build) offer nothing GnuPG-specific. Flatpak ships its own GnuPG, so it
# keeps it.
if(GF_ENGINE_GNUPG)
  add_subdirectory(m_gpg_info)
endif()