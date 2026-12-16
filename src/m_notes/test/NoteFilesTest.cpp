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

#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <QThread>

#ifdef Q_OS_UNIX
#include <sys/resource.h>

#include <csignal>
#endif

#include "NoteFiles.h"

using namespace Qt::StringLiterals;
using namespace gf::notes;

TEST(NoteFilesTest, AWriteReplacesTheFileWholeAndOwnerOnly) {
  QTemporaryDir dir;
  const auto path = dir.filePath(u"n.textpack.gpg"_s);
  ASSERT_TRUE(
      WriteNoteFile(path, EncryptedPackage::FromCiphertext("one"), nullptr));
  ASSERT_TRUE(
      WriteNoteFile(path, EncryptedPackage::FromCiphertext("two"), nullptr));
  QByteArray back;
  ASSERT_TRUE(ReadNoteFile(path, 1024, &back, nullptr));
  EXPECT_EQ(back, "two");
  const auto perms = QFile::permissions(path);
  EXPECT_FALSE(perms & (QFileDevice::ReadGroup | QFileDevice::ReadOther));
  EXPECT_EQ(QDir(dir.path()).entryList(QDir::Files).size(), 1)
      << "no temporary left";
}

TEST(NoteFilesTest, ASymbolicLinkIsNotFollowed) {
  QTemporaryDir dir;
  const auto target = dir.filePath(u"elsewhere"_s);
  QFile(target).open(QIODevice::WriteOnly);
  const auto link = dir.filePath(u"n.textpack.gpg"_s);
  ASSERT_TRUE(QFile::link(target, link));
  QString why;
  EXPECT_FALSE(
      WriteNoteFile(link, EncryptedPackage::FromCiphertext("x"), &why));
  QByteArray back;
  EXPECT_FALSE(ReadNoteFile(link, 1024, &back, &why));
  QFile t(target);
  t.open(QIODevice::ReadOnly);
  EXPECT_TRUE(t.readAll().isEmpty()) << "the link's target is untouched";
}

TEST(NoteFilesTest, AFailedWriteLeavesTheOldFile) {
  QTemporaryDir dir;
  const auto path = dir.filePath(u"n.textpack.gpg"_s);
  ASSERT_TRUE(
      WriteNoteFile(path, EncryptedPackage::FromCiphertext("old"), nullptr));
  // A directory that refuses new files: the temporary cannot be made.
  QFile::setPermissions(dir.path(),
                        QFileDevice::ReadOwner | QFileDevice::ExeOwner);
  // Root (as in the CI containers) ignores directory permissions, so the
  // write could not fail here: skip rather than test nothing.
  QFile probe(dir.filePath(u"probe"_s));
  if (probe.open(QIODevice::WriteOnly)) {
    probe.close();
    probe.remove();
    QFile::setPermissions(dir.path(), QFileDevice::ReadOwner |
                                          QFileDevice::WriteOwner |
                                          QFileDevice::ExeOwner);
    GTEST_SKIP() << "the read-only directory still accepts new files";
  }
  QString why;
  EXPECT_FALSE(
      WriteNoteFile(path, EncryptedPackage::FromCiphertext("new"), &why));
  QFile::setPermissions(dir.path(), QFileDevice::ReadOwner |
                                        QFileDevice::WriteOwner |
                                        QFileDevice::ExeOwner);
  QByteArray back;
  ASSERT_TRUE(ReadNoteFile(path, 1024, &back, nullptr));
  EXPECT_EQ(back, "old");
  EXPECT_EQ(QDir(dir.path()).entryList(QDir::Files).size(), 1);
}

TEST(NoteFilesTest, OversizedFilesAreNotRead) {
  QTemporaryDir dir;
  const auto path = dir.filePath(u"n"_s);
  ASSERT_TRUE(WriteNoteFile(
      path, EncryptedPackage::FromCiphertext(QByteArray(100, 'x')), nullptr));
  QByteArray back;
  EXPECT_FALSE(ReadNoteFile(path, 99, &back, nullptr));
}

TEST(NoteFilesTest, AnUnencryptedNoteIsWrittenTheSameCarefulWay) {
  QTemporaryDir dir;
  const auto path = dir.filePath(u"n.textpack"_s);
  ASSERT_TRUE(
      WriteNoteFile(path, PlainTextPack::FromUnencryptedNote("PK.."), nullptr));
  QByteArray back;
  ASSERT_TRUE(ReadNoteFile(path, 1024, &back, nullptr));
  EXPECT_EQ(back, "PK..");
  EXPECT_FALSE(QFile::permissions(path) &
               (QFileDevice::ReadGroup | QFileDevice::ReadOther));

  const auto link = dir.filePath(u"l.textpack"_s);
  ASSERT_TRUE(QFile::link(path, link));
  EXPECT_FALSE(
      WriteNoteFile(link, PlainTextPack::FromUnencryptedNote("x"), nullptr));
}

TEST(NoteFilesTest, TheReadItselfStopsAtTheLimit) {
  // The size is checked by the read itself, not only by a look before it,
  // so a file that grows in between is still refused.
  QTemporaryDir dir;
  const auto path = dir.filePath(u"n"_s);
  ASSERT_TRUE(WriteNoteFile(
      path, EncryptedPackage::FromCiphertext(QByteArray(100, 'x')), nullptr));
  QByteArray back;
  EXPECT_TRUE(ReadNoteFile(path, 100, &back, nullptr));
  EXPECT_EQ(back.size(), 100);
  back.clear();
  EXPECT_FALSE(ReadNoteFile(path, 99, &back, nullptr));
  EXPECT_TRUE(back.isEmpty());
}

TEST(NoteFilesTest, APlainSaveOfAnEncryptedNoteAsksFirst) {
  // A new note, or one whose file is a plain TextPack: nothing to lose.
  EXPECT_FALSE(PlainSaveDropsEncryption({}, false));
  EXPECT_FALSE(PlainSaveDropsEncryption(u"/n/a.textpack"_s, true));
  // Opened from an encrypted file, or recovered from one: asked.
  EXPECT_TRUE(PlainSaveDropsEncryption(u"/n/a.textpack.gpg"_s, false));
}

TEST(NoteFilesTest, AFullDiskLeavesTheOldFile) {
#ifdef Q_OS_UNIX
  QTemporaryDir dir;
  const auto path = dir.filePath(u"n.textpack.gpg"_s);
  ASSERT_TRUE(
      WriteNoteFile(path, EncryptedPackage::FromCiphertext("old"), nullptr));
  // A file size limit fails the write part way, as a full disk does.
  rlimit before{};
  ASSERT_EQ(getrlimit(RLIMIT_FSIZE, &before), 0);
  auto* const was = std::signal(SIGXFSZ, SIG_IGN);
  rlimit small = before;
  small.rlim_cur = 4096;
  ASSERT_EQ(setrlimit(RLIMIT_FSIZE, &small), 0);
  QString why;
  const bool ok = WriteNoteFile(
      path, EncryptedPackage::FromCiphertext(QByteArray(64 * 1024, 'n')), &why);
  setrlimit(RLIMIT_FSIZE, &before);
  std::signal(SIGXFSZ, was);
  EXPECT_FALSE(ok);
  EXPECT_FALSE(why.isEmpty());
  QByteArray back;
  ASSERT_TRUE(ReadNoteFile(path, 1024, &back, nullptr));
  EXPECT_EQ(back, "old");
  EXPECT_EQ(QDir(dir.path()).entryList(QDir::Files).size(), 1)
      << "no temporary left";
#else
  GTEST_SKIP() << "no file size limit to fill the disk with";
#endif
}

TEST(NoteFilesTest, AnotherProgramsWriteIsNoticed) {
  QTemporaryDir dir;
  const auto path = dir.filePath(u"n.textpack.gpg"_s);
  EXPECT_FALSE(StampOf(path).exists);
  ASSERT_TRUE(
      WriteNoteFile(path, EncryptedPackage::FromCiphertext("one"), nullptr));
  const auto seen = StampOf(path);
  EXPECT_TRUE(seen.exists);
  EXPECT_FALSE(ChangedOnDisk(seen, StampOf(path)));

  // Same size, later time.
  QThread::msleep(20);
  {
    QFile f(path);
    ASSERT_TRUE(f.open(QIODevice::WriteOnly));
    f.write("two");
  }
  EXPECT_TRUE(ChangedOnDisk(seen, StampOf(path)));
  // Deleted meanwhile: nothing to lose.
  QFile::remove(path);
  EXPECT_FALSE(ChangedOnDisk(seen, StampOf(path)));
  // A file where the note had none (never read here) is someone else's.
  ASSERT_TRUE(
      WriteNoteFile(path, EncryptedPackage::FromCiphertext("x"), nullptr));
  EXPECT_TRUE(ChangedOnDisk(FileStamp{}, StampOf(path)));
}

TEST(NoteFilesTest, TheSuffixAddedOverAnExistingFileIsAskedAbout) {
  QTemporaryDir dir;
  const auto typed = dir.filePath(u"Diary"_s);
  const auto destination = dir.filePath(u"Diary.textpack.gpg"_s);
  // Nothing there yet.
  EXPECT_FALSE(SuffixLandsOnExistingFile(typed, destination));
  ASSERT_TRUE(WriteNoteFile(destination, EncryptedPackage::FromCiphertext("x"),
                            nullptr));
  EXPECT_TRUE(SuffixLandsOnExistingFile(typed, destination));
  // The dialog already asked about the name it returned.
  EXPECT_FALSE(SuffixLandsOnExistingFile(destination, destination));
  // A link there counts, even one pointing nowhere.
  const auto link = dir.filePath(u"Gone.textpack.gpg"_s);
  ASSERT_TRUE(QFile::link(dir.filePath(u"nowhere"_s), link));
  EXPECT_TRUE(SuffixLandsOnExistingFile(dir.filePath(u"Gone"_s), link));
}
