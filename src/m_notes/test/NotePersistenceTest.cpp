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

#include <QElapsedTimer>
#include <QTimer>
#include <ctime>

#include "NotePersistence.h"

using namespace gf::notes;
using namespace Qt::StringLiterals;

namespace {

/// Runs nothing: records each started job, finished by the test, in any order.
struct Harness {
  QList<Job> started;
  QList<std::pair<Job, bool>> done;
  NotePersistence p{
      [this](const Job& j) { started.append(j); },
      [this](const Job& j, bool ok, const QString&) { done.append({j, ok}); }};

  auto Snap(quint64 gen, ProtectionConfig readers = {}) -> Snapshot {
    return {gen, std::move(readers), nullptr};
  }
  auto Last() -> const Job& { return started.last(); }
  void Finish(bool ok = true) { p.Finished(started.last().id, ok); }
  /// Encrypt at @p gen, then save that revision to @p to.
  void Commit(quint64 gen, const QString& to) {
    p.Revise(Snap(gen), u"rev-%1"_s.arg(gen));
    p.Save(to);
  }
};

}  // namespace

TEST(NotePersistenceTest, EditsDuringASaveStayDirty) {
  Harness h;
  h.p.Edited(1, 0);
  h.Commit(1, "a.textpack.gpg");
  ASSERT_EQ(h.Last().kind, JobKind::kREVISION);
  h.Finish();
  ASSERT_EQ(h.Last().kind, JobKind::kSAVE);
  h.p.Edited(2, 100);  // while the save runs
  h.Finish();
  EXPECT_FALSE(h.p.IsClean()) << "2 is newer than what was saved";
  EXPECT_EQ(h.p.SavedGen(), 1U);
}

TEST(NotePersistenceTest, JobsRunInTheOrderAsked) {
  Harness h;
  h.p.Edited(1, 0);
  h.Commit(1, "a");
  h.p.SavePlain(h.Snap(1), "b.textpack");
  EXPECT_EQ(h.Last().kind, JobKind::kREVISION);
  h.Finish();
  EXPECT_EQ(h.Last().kind, JobKind::kSAVE);
  h.Finish();
  EXPECT_EQ(h.Last().kind, JobKind::kSAVE_PLAIN);
}

TEST(NotePersistenceTest, AnEncryptRunningIsNotASaveInFlight) {
  Harness h;
  h.p.Edited(1, 0);
  h.p.Revise(h.Snap(1), "r1");
  EXPECT_TRUE(h.p.Busy());
  EXPECT_TRUE(h.p.RevisionPending());
  EXPECT_FALSE(h.p.SaveInFlight()) << "a Save asked now must not be dropped";

  // Asked while the Encrypt runs: queued behind it, and writes what it made.
  h.p.Save("dest");
  EXPECT_TRUE(h.p.SaveInFlight());
  h.Finish();  // the revision
  EXPECT_FALSE(h.p.RevisionPending());
  ASSERT_EQ(h.Last().kind, JobKind::kSAVE);
  EXPECT_EQ(h.Last().source, u"r1"_s);
  h.Finish();
  EXPECT_FALSE(h.p.SaveInFlight());
  EXPECT_TRUE(h.p.IsClean());
}

TEST(NotePersistenceTest, APlainSaveQueuedIsASaveInFlight) {
  Harness h;
  h.p.Edited(1, 0);
  h.p.Revise(h.Snap(1), "r1");
  h.p.SavePlain(h.Snap(1), "a.textpack");
  EXPECT_TRUE(h.p.SaveInFlight()) << "queued counts as well as running";
}

TEST(NotePersistenceTest, AFailedSaveChangesNothing) {
  Harness h;
  h.p.Opened(5, false);
  h.p.Edited(6, 0);
  h.Commit(6, "a");
  h.Finish();       // revision
  h.Finish(false);  // the move fails
  EXPECT_FALSE(h.p.IsClean());
  EXPECT_EQ(h.p.SavedGen(), 5U);
  EXPECT_TRUE(h.p.Revision().exists) << "still there to try again";
}

TEST(NotePersistenceTest, CompletionOrderCannotMarkNewerEditsClean) {
  Harness h;
  h.p.Edited(2, 1);
  h.Commit(2, "a");
  h.p.Edited(3, 2);
  h.Finish();  // revision 2
  h.Finish();  // save 2
  EXPECT_FALSE(h.p.IsClean());
  EXPECT_EQ(h.p.SavedGen(), 2U);
}

TEST(NotePersistenceTest, TheRecoveryRecordFollowsEditsButNotEveryKeystroke) {
  Harness h;
  EXPECT_FALSE(h.p.CaptureDue(0));
  h.p.Edited(1, 0);
  EXPECT_FALSE(h.p.CaptureDue(1999));
  EXPECT_TRUE(h.p.CaptureDue(2000)) << "2 s after the last edit";
  h.p.Captured(1);
  EXPECT_FALSE(h.p.CaptureDue(5000));

  Harness busy;
  for (int i = 1; i <= 12; ++i) {
    busy.p.Edited(i, (i - 1) * 1000);  // typing every second
    if ((i - 1) * 1000 < 10000) {
      EXPECT_FALSE(busy.p.CaptureDue((i - 1) * 1000)) << i;
    }
  }
  EXPECT_TRUE(busy.p.CaptureDue(10000)) << "10 s since the first edit";
}

TEST(NotePersistenceTest, SavingWritesTheLatestRevisionAndKeepsIt) {
  Harness h;
  h.p.Edited(1, 0);
  h.p.Revise(h.Snap(1), "r1");
  h.Finish();
  EXPECT_TRUE(h.p.RevisionCurrent());
  EXPECT_FALSE(h.p.IsClean()) << "a revision is not on disk yet";

  h.p.Edited(2, 10);
  EXPECT_FALSE(h.p.RevisionCurrent()) << "edited after the Encrypt";
  h.p.Revise(h.Snap(2), "r2");
  h.Finish();
  h.p.Save("dest");
  ASSERT_EQ(h.Last().kind, JobKind::kSAVE);
  EXPECT_EQ(h.Last().source, "r2") << "the latest one";
  EXPECT_EQ(h.Last().snapshot.edit_gen, 2U);
  h.Finish();
  EXPECT_TRUE(h.p.IsClean());
  EXPECT_TRUE(h.p.Revision().exists) << "still the note's encrypted snapshot";
  EXPECT_TRUE(h.p.RevisionCurrent());
}

TEST(NotePersistenceTest, SavingWithoutARevisionFailsAndChangesNothing) {
  Harness h;
  h.p.Edited(1, 0);
  h.p.Save("dest");
  EXPECT_TRUE(h.started.isEmpty()) << "nothing to move: nothing runs";
  ASSERT_EQ(h.done.size(), 1);
  EXPECT_FALSE(h.done.last().second);
  EXPECT_FALSE(h.p.IsClean());
}

TEST(NotePersistenceTest, SavingAnOutdatedRevisionLeavesNewerEditsUnsaved) {
  Harness h;
  h.p.Opened(1, true);
  h.p.Edited(2, 0);
  h.p.Revise(h.Snap(2), "r2");
  h.Finish();
  h.p.Edited(3, 10);
  EXPECT_FALSE(h.p.RevisionCurrent());
  h.p.Save("a.textpack.gpg");
  EXPECT_EQ(h.Last().snapshot.edit_gen, 2U);
  h.Finish();
  EXPECT_EQ(h.p.SavedGen(), 2U);
  EXPECT_FALSE(h.p.IsClean()) << "3 is in no file";
  EXPECT_FALSE(h.p.RevisionCurrent()) << "still outdated";
}

TEST(NotePersistenceTest, ARevisionKeepsTheReadersItWasMadeFor) {
  Harness h;
  auto alice = ProtectionConfig::ForCheckedKeys({u"AAAA"_s});
  h.p.Edited(1, 0);
  h.p.Revise(h.Snap(1, alice), "r1");
  h.Finish();
  EXPECT_EQ(h.p.Revision().readers, alice);
  h.p.Save("a.textpack.gpg");
  EXPECT_EQ(h.Last().snapshot.readers, alice);
}

TEST(NotePersistenceTest, AFailedRevisionKeepsThePreviousOne) {
  Harness h;
  h.p.Edited(1, 0);
  h.p.Revise(h.Snap(1), "r1");
  h.Finish();
  h.p.Edited(2, 10);
  h.p.Revise(h.Snap(2), "r2");
  h.Finish(false);
  EXPECT_EQ(h.p.Revision().path, u"r1"_s);
  EXPECT_FALSE(h.p.RevisionCurrent()) << "and its freshness, outdated";
}

TEST(NotePersistenceTest, TakingOffTheEncryptionDropsEvenARevisionInFlight) {
  Harness h;
  h.p.Edited(1, 0);
  h.p.Revise(h.Snap(1), "r1");
  h.Finish();
  h.p.Revise(h.Snap(1), "r2");  // running
  h.p.Save("a.textpack.gpg");   // queued behind it
  EXPECT_EQ(h.p.DropRevision(), u"r1"_s);
  EXPECT_FALSE(h.p.Revision().exists);
  h.Finish();  // r2 ends after the drop
  EXPECT_FALSE(h.p.Revision().exists) << "not revived by a late result";
  EXPECT_EQ(h.started.size(), 2) << "the save behind it was dropped";
  EXPECT_EQ(h.p.DropRevision(), QString()) << "nothing left to remove";
}

TEST(NotePersistenceTest, ANoteNeverEncryptedIsSavedAsItIs) {
  Harness h;
  h.p.Edited(1, 0);
  h.p.SavePlain(h.Snap(1), "n.textpack");
  ASSERT_EQ(h.Last().kind, JobKind::kSAVE_PLAIN);
  EXPECT_EQ(h.Last().snapshot.edit_gen, 1U);
  h.p.Edited(2, 10);
  h.Finish();
  EXPECT_FALSE(h.p.IsClean()) << "edited while saving";
  EXPECT_EQ(h.p.SavedGen(), 1U);
  EXPECT_FALSE(h.p.Revision().exists);
}

TEST(NotePersistenceTest, SaveIsDueWhenTheFileIsNotInTheFormNowWanted) {
  Harness h;
  h.p.Opened(1, true);  // a plain TextPack
  EXPECT_TRUE(h.p.IsClean());
  EXPECT_TRUE(h.p.WrittenIsCurrent());

  h.p.Revise(h.Snap(1), "r1");  // encrypted, not one edit since
  h.Finish();
  EXPECT_TRUE(h.p.IsClean()) << "the text is all in the file";
  EXPECT_FALSE(h.p.WrittenIsCurrent()) << "but not encrypted";
  h.p.Save("a.textpack.gpg");
  h.Finish();
  EXPECT_TRUE(h.p.WrittenIsCurrent());

  h.p.DropRevision();
  EXPECT_FALSE(h.p.WrittenIsCurrent()) << "the file is still encrypted";
  h.p.SavePlain(h.Snap(1), "a.textpack");
  h.Finish();
  EXPECT_TRUE(h.p.WrittenIsCurrent());
}

TEST(NotePersistenceTest, ADecryptedNoteIsCleanButSavedAgainAsPlain) {
  Harness h;
  h.p.Opened(0, false);  // a .textpack.gpg, decrypted to be edited
  EXPECT_TRUE(h.p.IsClean()) << "closing it loses nothing";
  EXPECT_FALSE(h.p.WrittenIsCurrent()) << "Save writes a plain TextPack";
}

TEST(NotePersistenceTest, AnUntouchedNewNoteClosesWithoutAsking) {
  Harness h;
  EXPECT_FALSE(h.p.IsClean()) << "it has no file yet";
  EXPECT_FALSE(h.p.HasUnsavedWork()) << "but nothing would be lost";
  h.p.Edited(1, 0);
  EXPECT_TRUE(h.p.HasUnsavedWork());
}

TEST(NotePersistenceTest, ANewNoteEncryptedButNeverSavedHasUnsavedWork) {
  Harness h;
  h.p.Revise(h.Snap(0), u"rev-0"_s);
  h.Finish();
  EXPECT_TRUE(h.p.HasUnsavedWork()) << "the encrypted version is not saved";
}

TEST(NotePersistenceTest, AnOpenedNoteHasUnsavedWorkOnlyAfterAnEdit) {
  Harness h;
  h.p.Opened(0, true);
  EXPECT_FALSE(h.p.HasUnsavedWork());
  h.p.Edited(1, 0);
  EXPECT_TRUE(h.p.HasUnsavedWork());
}

TEST(NotePersistenceTest, ALostEditorLeavesTheLastSnapshotToSave) {
  Harness h;
  h.p.Opened(0, true);
  h.p.Edited(3, 0);
  h.p.Captured(3);
  h.p.Edited(5, 100);  // never captured: gone with the editor
  h.p.Lost(3);
  EXPECT_TRUE(h.p.HasUnsavedWork()) << "the snapshot is not on disk yet";
  EXPECT_FALSE(h.p.CaptureDue(20000));
  h.p.SavePlain(h.Snap(3), "a.textpack");
  h.Finish();
  EXPECT_TRUE(h.p.IsClean()) << "what is left of the note is saved";
}

TEST(NotePersistenceTest, ALostEditorKeepsASavedFileNewerThanTheSnapshot) {
  Harness h;
  h.p.Edited(2, 0);
  h.p.Captured(2);
  h.p.Edited(4, 10);
  h.p.SavePlain(h.Snap(4), "a.textpack");
  h.Finish();
  h.p.Lost(2);
  EXPECT_FALSE(h.p.HasUnsavedWork()) << "the file holds more than the snapshot";
  EXPECT_EQ(h.p.EditGen(), 4U);
}

TEST(NotePersistenceTest, WaitingSleepsUntilTheWorkIsDone) {
  bool done = false;
  QTimer::singleShot(300, [&done] { done = true; });
  QElapsedTimer wall;
  wall.start();
  const auto cpu_before = std::clock();
  WaitUntil([&done] { return done; }, 5000);
  const auto cpu_ms = (std::clock() - cpu_before) * 1000 / CLOCKS_PER_SEC;
  EXPECT_TRUE(done);
  EXPECT_GE(wall.elapsed(), 250);
  EXPECT_LT(cpu_ms, wall.elapsed() / 2) << "it spun instead of sleeping";
}

TEST(NotePersistenceTest, WaitingGivesUpAtTheLimit) {
  QElapsedTimer wall;
  wall.start();
  WaitUntil([] { return false; }, 300);
  EXPECT_GE(wall.elapsed(), 300);
  EXPECT_LT(wall.elapsed(), 2000);
}

TEST(NotePersistenceTest, AnEncryptedNoteJustOpenedHasNothingToSave) {
  Harness h;
  h.p.Opened(0, false);
  EXPECT_TRUE(h.p.OpenedUnchanged()) << "the file holds the text already";
  h.p.Edited(1, 0);
  EXPECT_FALSE(h.p.OpenedUnchanged()) << "an edit is something to save";

  Harness plain;
  plain.p.Opened(0, true);
  EXPECT_FALSE(plain.p.OpenedUnchanged()) << "a plain file is written as is";

  // Encrypted, then saved, then the encryption taken off: Save writes a
  // plain copy, as asked.
  Harness removed;
  removed.p.Opened(0, false);
  removed.Commit(0, "a.textpack.gpg");
  removed.Finish();
  EXPECT_FALSE(removed.p.OpenedUnchanged()) << "an Encrypt is a change";
  removed.Finish();
  (void)removed.p.DropRevision();
  EXPECT_FALSE(removed.p.OpenedUnchanged());
}

TEST(NotePersistenceTest, ASaveBehindAFailedEncryptIsNotWrittenFromTheOldOne) {
  Harness h;
  h.p.Edited(1, 0);
  h.Commit(1, u"a.textpack.gpg"_s);
  h.Finish();  // r1
  h.Finish();  // saved
  h.p.Edited(2, 10);
  h.p.Revise(h.Snap(2), u"r2"_s);  // running
  h.p.Save(u"a.textpack.gpg"_s);   // for r2
  h.Finish(false);
  EXPECT_EQ(h.started.size(), 3) << "the save never ran on r1";
  ASSERT_EQ(h.done.size(), 4);
  EXPECT_EQ(h.done.last().first.kind, JobKind::kSAVE);
  EXPECT_FALSE(h.done.last().second);
  EXPECT_TRUE(h.done.last().first.dropped);
  EXPECT_EQ(h.p.Revision().path, u"rev-1"_s);
  EXPECT_TRUE(h.p.HasUnsavedWork());
  // A Save asked now writes what there is, said as the older version.
  h.p.Save(u"a.textpack.gpg"_s);
  EXPECT_EQ(h.Last().source, u"rev-1"_s);
}

TEST(NotePersistenceTest, TakingOffTheEncryptionReportsWhatItDropped) {
  Harness h;
  h.p.Edited(1, 0);
  h.p.SavePlain(h.Snap(1), u"a.textpack"_s);  // running
  h.p.Revise(h.Snap(1), u"r1"_s);             // queued behind it
  h.p.Save(u"a.textpack.gpg"_s);              // and this
  h.p.DropRevision();
  ASSERT_EQ(h.done.size(), 2) << "both told, so nothing waits on them";
  EXPECT_EQ(h.done[0].first.kind, JobKind::kREVISION);
  EXPECT_EQ(h.done[1].first.kind, JobKind::kSAVE);
  EXPECT_TRUE(h.done[0].first.dropped && h.done[1].first.dropped);
  EXPECT_FALSE(h.done[0].second || h.done[1].second);
  h.Finish();
  EXPECT_FALSE(h.p.Busy());
}

TEST(NotePersistenceTest, ASavedNoteEncryptedSinceHasUnsavedWork) {
  Harness h;
  h.p.Edited(1, 0);
  h.p.SavePlain(h.Snap(1), u"a.textpack"_s);
  h.Finish();
  EXPECT_FALSE(h.p.HasUnsavedWork());
  // Encrypt: the file on disk is still the plain one.
  h.p.Revise(h.Snap(1), u"r1"_s);
  h.Finish();
  EXPECT_TRUE(h.p.HasUnsavedWork());
  h.p.Save(u"a.textpack.gpg"_s);
  h.Finish();
  EXPECT_FALSE(h.p.HasUnsavedWork());
}
