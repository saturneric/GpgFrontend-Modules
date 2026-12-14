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

#include "GpgConfParse.h"

namespace {

/// A field as gpgconf prints it: on every platform its ':' and '%' come
/// percent-escaped, as "%3a" and "%25".
auto GpgConfField(const QString &field) -> QString {
  return QString::fromUtf8(QByteArray::fromPercentEncoding(field.toUtf8()));
}

/// An option's default or value. A string's comes after one '"' that only
/// says it is a string; there is no closing one.
auto GpgConfValue(QString field) -> QString {
  if (field.startsWith('"')) field.remove(0, 1);
  return GpgConfField(field);
}

}  // namespace

auto ParseGpgConfComponents(const QString &out) -> QList<GpgConfComponent> {
  QList<GpgConfComponent> components;
  for (const auto &line : out.split("\n")) {
    const auto fields = line.split(":");
    if (fields.size() != 3) continue;
    components.append({fields[0].trimmed(), GpgConfField(fields[1].trimmed()),
                       GpgConfField(fields[2].trimmed())});
  }
  return components;
}

auto ParseGpgConfDirs(const QString &out) -> QList<QPair<QString, QString>> {
  QList<QPair<QString, QString>> dirs;
  for (const auto &line : out.split("\n")) {
    const auto fields = line.split(":");
    if (fields.size() != 2) continue;
    dirs.append({fields[0].trimmed(), GpgConfField(fields[1].trimmed())});
  }
  return dirs;
}

auto ParseGpgConfOptions(const QString &out) -> QList<GpgOptionsInfo> {
  QList<GpgOptionsInfo> options;
  // gpgconf lists a group line, then the options under it: only here, in
  // its own order, can an option be put under its group.
  QString group;
  for (const auto &line : out.split("\n")) {
    // name:flags:level:description:type:alt-type:argname:default:argdef:value
    const auto fields = line.split(":");
    if (fields.size() < 10) continue;

    GpgOptionsInfo info;
    info.name = fields[0].trimmed();
    info.flags = fields[1].trimmed();
    info.level = fields[2].trimmed();
    info.description = GpgConfField(fields[3].trimmed());
    info.type = fields[4].trimmed();
    info.alt_type = fields[5].trimmed();
    info.argname = GpgConfField(fields[6].trimmed());
    info.default_value = GpgConfValue(fields[7].trimmed());
    info.argdef = GpgConfValue(fields[8].trimmed());
    info.value = GpgConfValue(fields[9].trimmed());
    if (info.flags == "1") {
      group = info.name;
    } else {
      info.group = group;
    }
    options.append(info);
  }
  return options;
}
