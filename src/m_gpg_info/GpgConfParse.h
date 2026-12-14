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

#include <QList>
#include <QPair>
#include <QString>

#include "GpgInfo.h"

/**
 * @file GpgConfParse.h
 * @brief What gpgconf prints, read line by line.
 *
 * Free of every SDK symbol, so a plain gtest binary checks it; the module
 * stores what comes out.
 */

/// One line of `gpgconf --list-components`: name:description:path.
struct GpgConfComponent {
  QString name;
  QString desc;
  QString path;
};

auto ParseGpgConfComponents(const QString &out) -> QList<GpgConfComponent>;

/// The lines of `gpgconf --list-dirs`: name:value.
auto ParseGpgConfDirs(const QString &out) -> QList<QPair<QString, QString>>;

/// The options of `gpgconf --list-options <component>`, each under the group
/// line (flags "1") listed before it.
auto ParseGpgConfOptions(const QString &out) -> QList<GpgOptionsInfo>;
