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

#include "NotePersistence.h"

#include <QCoreApplication>
#include <QDeadlineTimer>
#include <QTimer>
#include <algorithm>

namespace gf::notes {

NotePersistence::NotePersistence(Run run, Done done)
    : run_(std::move(run)), done_(std::move(done)) {}

void NotePersistence::Edited(quint64 gen, qint64 now) {
  last_edit_ = now;
  if (gen <= edit_gen_ && gen != 0) return;
  edit_gen_ = gen;
  if (uncaptured_since_ < 0) uncaptured_since_ = now;
}

void NotePersistence::Opened(quint64 gen, bool plain_file) {
  edit_gen_ = gen;
  has_saved_ = true;
  saved_gen_ = gen;
  written_plain_ = plain_file;
  written_revision_.clear();
  captured_gen_ = gen;
  uncaptured_since_ = -1;
}

void NotePersistence::Captured(quint64 gen) {
  captured_gen_ = std::max(captured_gen_, gen);
  if (edit_gen_ <= captured_gen_) uncaptured_since_ = -1;
}

void NotePersistence::Lost(quint64 gen) {
  edit_gen_ = std::max(gen, has_saved_ ? saved_gen_ : 0);
  captured_gen_ = edit_gen_;
  uncaptured_since_ = -1;
}

auto NotePersistence::Revise(Snapshot snapshot, const QString& path)
    -> quint64 {
  Job job;
  job.id = next_id_++;
  job.kind = JobKind::kREVISION;
  job.snapshot = std::move(snapshot);
  job.destination = path;
  job.epoch = epoch_;
  enqueue(job);
  return job.id;
}

auto NotePersistence::Save(const QString& destination) -> quint64 {
  Job job;
  job.id = next_id_++;
  job.kind = JobKind::kSAVE;
  job.destination = destination;
  enqueue(job);
  return job.id;
}

auto NotePersistence::SavePlain(Snapshot snapshot, const QString& destination)
    -> quint64 {
  Job job;
  job.id = next_id_++;
  job.kind = JobKind::kSAVE_PLAIN;
  job.snapshot = std::move(snapshot);
  job.destination = destination;
  enqueue(job);
  return job.id;
}

auto NotePersistence::DropRevision() -> QString {
  ++epoch_;
  const auto path = revision_.exists ? revision_.path : QString();
  revision_ = {};
  // A save not started yet would find nothing to move; it is dropped too.
  // Both are reported, so whoever waits on them hears.
  drop_queued(
      [](const Job& j) {
        return j.kind == JobKind::kREVISION || j.kind == JobKind::kSAVE;
      },
      QStringLiteral("the encryption was taken off first"));
  return path;
}

void NotePersistence::CancelQueued() { queue_.clear(); }

void NotePersistence::drop_queued(const std::function<bool(const Job&)>& which,
                                  const QString& why) {
  QList<Job> dropped;
  for (auto it = queue_.begin(); it != queue_.end();) {
    if (which(*it)) {
      dropped.append(*it);
      it = queue_.erase(it);
    } else {
      ++it;
    }
  }
  for (auto& job : dropped) {
    job.dropped = true;
    if (done_) done_(job, false, why);
  }
}

void NotePersistence::enqueue(Job job) {
  queue_.append(std::move(job));
  pump();
}

void NotePersistence::pump() {
  while (!running_.has_value() && !queue_.isEmpty()) {
    auto job = queue_.takeFirst();
    if (job.kind == JobKind::kSAVE) {
      // The revision as it is now: one made just before this is the one.
      if (!revision_.exists) {
        if (done_)
          done_(job, false, QStringLiteral("there is no revision to save"));
        continue;
      }
      job.source = revision_.path;
      job.snapshot = {revision_.edit_gen, revision_.readers, nullptr};
    }
    running_ = job;
    run_(job);
    return;  // Finished() continues the queue
  }
}

void NotePersistence::Finished(quint64 id, bool ok, const QString& why) {
  if (!running_.has_value() || running_->id != id) return;
  const auto job = *running_;
  running_.reset();

  if (ok) {
    if (job.kind == JobKind::kREVISION) {
      // Made before the encryption was taken off: it is not wanted.
      if (job.epoch == epoch_) {
        revision_ = {true, job.snapshot.edit_gen, job.snapshot.readers,
                     job.destination};
      }
    } else {
      has_saved_ = true;
      saved_gen_ = job.snapshot.edit_gen;
      written_plain_ = job.kind == JobKind::kSAVE_PLAIN;
      written_revision_ = job.kind == JobKind::kSAVE ? job.source : QString();
    }
  }
  if (done_) done_(job, ok, why);
  // A Save asked after this Encrypt was for its version: never the older
  // one instead.
  if (!ok && job.kind == JobKind::kREVISION && job.epoch == epoch_) {
    drop_queued([](const Job& j) { return j.kind == JobKind::kSAVE; },
                QStringLiteral("the encryption it was to save failed"));
  }
  pump();
}

namespace {

auto AnyOf(const std::optional<Job>& running, const QList<Job>& queue,
           const std::function<bool(JobKind)>& kind) -> bool {
  if (running.has_value() && kind(running->kind)) return true;
  return std::any_of(queue.begin(), queue.end(),
                     [&kind](const Job& j) { return kind(j.kind); });
}

}  // namespace

auto NotePersistence::SaveInFlight() const -> bool {
  return AnyOf(running_, queue_, [](JobKind k) {
    return k == JobKind::kSAVE || k == JobKind::kSAVE_PLAIN;
  });
}

auto NotePersistence::RevisionPending() const -> bool {
  return AnyOf(running_, queue_,
               [](JobKind k) { return k == JobKind::kREVISION; });
}

auto NotePersistence::CaptureDue(qint64 now) const -> bool {
  if (uncaptured_since_ < 0 || edit_gen_ <= captured_gen_) return false;
  return now - last_edit_ >= kCaptureDebounceMs ||
         now - uncaptured_since_ >= kCaptureMaxLatencyMs;
}

void WaitUntil(const std::function<bool()>& ready, qint64 limit_ms) {
  if (ready()) return;
  // Wakes the wait at least this often, for the deadline; anything that
  // finishes the work posts an event, which wakes it sooner.
  QTimer wake;
  wake.start(100);
  const QDeadlineTimer deadline(limit_ms);
  while (!ready() && !deadline.hasExpired()) {
    QCoreApplication::processEvents(QEventLoop::WaitForMoreEvents);
  }
}

}  // namespace gf::notes
