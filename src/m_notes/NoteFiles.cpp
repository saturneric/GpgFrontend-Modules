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

#include "NoteFiles.h"

#include <QFile>
#include <QFileInfo>
#include <QSaveFile>

#include "GFModuleTr.h"

using namespace Qt::StringLiterals;

namespace gf::notes {

namespace {

auto WriteWhole(const QString& path, const QByteArray& bytes, QString* why)
    -> bool {
  auto fail = [why](const QString& w) {
    if (why != nullptr) *why = w;
    return false;
  };
  const QFileInfo info(path);
  if (info.isSymLink())
    return fail(GTrC::tr("the destination is a symbolic link"));
  if (info.exists() && !info.isFile())
    return fail(GTrC::tr("the destination is not a file"));

  QSaveFile file(path);
  // Never written in place: a failure must leave the old file whole.
  file.setDirectWriteFallback(false);
  if (!file.open(QIODevice::WriteOnly)) return fail(file.errorString());
  file.setPermissions(QFileDevice::ReadOwner | QFileDevice::WriteOwner);
  if (file.write(bytes) != bytes.size()) {
    const auto error = file.errorString();
    file.cancelWriting();
    return fail(error);
  }
  if (!file.commit()) return fail(file.errorString());
  return true;
}

}  // namespace

auto WriteNoteFile(const QString& path, const EncryptedPackage& package,
                   QString* why) -> bool {
  return WriteWhole(path, package.Bytes(), why);
}

auto WriteNoteFile(const QString& path, const PlainTextPack& pack, QString* why)
    -> bool {
  return WriteWhole(path, pack.Bytes(), why);
}

auto ReadNoteFile(const QString& path, qint64 max_bytes, QByteArray* out,
                  QString* why) -> bool {
  auto fail = [why](const QString& w) {
    if (why != nullptr) *why = w;
    return false;
  };
  const QFileInfo info(path);
  if (info.isSymLink()) return fail(GTrC::tr("the file is a symbolic link"));
  if (!info.isFile()) return fail(GTrC::tr("not a file"));
  if (info.size() > max_bytes) return fail(GTrC::tr("the file is too large"));
  QFile file(path);
  if (!file.open(QIODevice::ReadOnly)) return fail(file.errorString());
  // Bounded by the read itself: the file may have grown since it was looked
  // at.
  auto bytes = file.read(max_bytes + 1);
  if (bytes.size() > max_bytes) return fail(GTrC::tr("the file is too large"));
  if (file.error() != QFileDevice::NoError) return fail(file.errorString());
  *out = std::move(bytes);
  return true;
}

auto StampOf(const QString& path) -> FileStamp {
  const QFileInfo info(path);
  // A link is never written through, so it counts as the file being there.
  if (!info.exists() && !info.isSymLink()) return {};
  return {true, info.size(), info.lastModified().toMSecsSinceEpoch()};
}

auto ChangedOnDisk(const FileStamp& seen, const FileStamp& now) -> bool {
  return now.exists && now != seen;
}

auto SuffixLandsOnExistingFile(const QString& chosen,
                               const QString& destination) -> bool {
  if (destination == chosen) return false;
  const QFileInfo info(destination);
  return info.exists() || info.isSymLink();
}

auto PlainSaveDropsEncryption(const QString& path, bool plain_file) -> bool {
  return !path.isEmpty() && !plain_file;
}

}  // namespace gf::notes
