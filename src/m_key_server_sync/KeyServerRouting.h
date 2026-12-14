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

#pragma once

#include <QList>
#include <QString>

#include "KeyServerList.h"

/**
 * @file KeyServerRouting.h
 * @brief Which configured server an operation goes to, decided over a list
 * of entries and the stored default alone: no settings and no SDK, so it can
 * be tested on its own. KeyServerList reads the settings and calls these.
 */

namespace KeyServerList {

/// The server used when nothing usable is configured.
inline constexpr auto kBuiltInDefaultServer = "https://keys.openpgp.org";

/**
 * @brief @p stored when it names one of @p entries; otherwise the first
 * entry, or the built-in server when there are none.
 */
auto ResolveDefaultUrlIn(const QList<KeyServerEntry>& entries,
                         const QString& stored) -> QString;

/**
 * @brief UrlFor() over @p entries, with @p default_url already resolved.
 */
auto UrlForIn(const QList<KeyServerEntry>& entries, const QString& default_url,
              Capability capability) -> QString;

/**
 * @brief SyncRoute() over @p entries, with @p default_url already resolved.
 */
auto SyncRouteIn(const QList<KeyServerEntry>& entries,
                 const QString& default_url) -> Route;

}  // namespace KeyServerList
