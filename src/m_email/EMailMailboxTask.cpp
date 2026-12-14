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

#include "EMailMailboxTask.h"

#include <QDeadlineTimer>
#include <QMutex>
#include <QThread>

#include "GFModule.h"

namespace {

/// The tasks whose thread runs, for StopAll. Its lock is also held while a
/// task hands its worker a step, so a step is never handed to a worker that
/// StopAll has let go with its thread.
struct LiveTasks {
  QMutex lock;
  QSet<EMailMailboxTask*> tasks;
};

auto Live() -> LiveTasks& {
  static LiveTasks live;
  return live;
}

}  // namespace

void EMailMailboxTask::SaveDraft(const MailAccountConfig& account,
                                 EMailSecretPtr password, const QByteArray& eml,
                                 const QString& message_id,
                                 const EMailMailboxRef& replace,
                                 QObject* receiver, Done done) {
  auto* task = new EMailMailboxTask(account, std::move(password), receiver,
                                    std::move(done));
  task->steps_ = {Step::kSAVE};
  task->eml_ = eml;
  task->message_id_ = message_id;
  // Only a draft of this same account can be replaced.
  if (replace.IsValid() && replace.account_id == account.id) {
    task->replace_ = replace;
  }
  task->start();
}

void EMailMailboxTask::AfterSend(const MailAccountConfig& account,
                                 EMailSecretPtr password,
                                 const EMailMailboxRef& draft,
                                 const EMailMailboxRef& answered,
                                 QObject* receiver, Done done) {
  auto* task = new EMailMailboxTask(account, std::move(password), receiver,
                                    std::move(done));
  if (draft.IsValid() && draft.account_id == account.id) {
    task->replace_ = draft;
    task->steps_.append(Step::kREMOVE);
  }
  if (answered.IsValid() && answered.account_id == account.id) {
    task->answered_ = answered;
    task->steps_.append(Step::kANSWER);
  }
  task->start();
}

EMailMailboxTask::EMailMailboxTask(const MailAccountConfig& account,
                                   EMailSecretPtr password, QObject* receiver,
                                   Done done)
    : account_(account),
      password_(std::move(password)),
      receiver_(receiver),
      done_(std::move(done)) {}

EMailMailboxTask::~EMailMailboxTask() {
  {
    QMutexLocker locker(&Live().lock);
    Live().tasks.remove(this);
  }
  // The step on the wire is let finish, for a bounded time, like every
  // other mail thread: a server that hangs must not hang the application.
  if (thread_ != nullptr) {
    StopMailWorkerThread(thread_, "mailbox task IMAP worker thread");
  }
}

void EMailMailboxTask::start() {
  if (steps_.isEmpty() || !account_.imap.enabled || !password_ ||
      password_->IsEmpty()) {
    result_.ok = steps_.isEmpty();
    if (!result_.ok) {
      result_.error.category = MailErrorCategory::kAUTH;
      result_.error.title = tr("The account's mailbox cannot be opened.");
    }
    // Answered later, like every other outcome.
    QMetaObject::invokeMethod(this, &EMailMailboxTask::finish,
                              Qt::QueuedConnection);
    return;
  }

  thread_ = new QThread(this);
  worker_ = new EMailImapWorker;
  worker_->moveToThread(thread_);
  connect(thread_, &QThread::finished, worker_, &QObject::deleteLater);

  connect(worker_, &EMailImapWorker::SignalConnected, this,
          [this](quint64 seq) {
            if (seq != seq_) return;
            connected_ = true;
            next();
          });
  connect(worker_, &EMailImapWorker::SignalDraftSaved, this,
          [this](quint64 seq, const EMailDraftSaved& saved) {
            if (seq != seq_) return;
            result_.saved = saved;
            next();
          });
  connect(worker_, &EMailImapWorker::SignalDraftRemoved, this,
          [this](quint64 seq, EMailDraftSaved::Replaced how) {
            if (seq != seq_) return;
            result_.removed = how;
            next();
          });
  connect(worker_, &EMailImapWorker::SignalFlagsSet, this,
          [this](quint64 seq, const QString&, const QList<quint64>& uids,
                 EMailFlag, bool) {
            if (seq != seq_) return;
            result_.answered = !uids.isEmpty();
            next();
          });
  connect(worker_, &EMailImapWorker::SignalFailed, this,
          [this](quint64 seq, const MailError& error) {
            if (seq != seq_) return;
            failed_ = true;
            result_.error = error;
            // Without a connection nothing else can be done; a step that
            // failed leaves the others to be tried.
            if (!connected_) steps_.clear();
            next();
          });
  thread_->start();
  token_ = worker_->Token();

  QMutexLocker locker(&Live().lock);
  Live().tasks.insert(this);
  const auto seq = ++seq_;
  QMetaObject::invokeMethod(
      worker_,
      [worker = worker_, seq, account = account_, password = password_]() {
        worker->Connect(seq, account, password);
      },
      Qt::QueuedConnection);
  password_.reset();
}

void EMailMailboxTask::next() {
  QMutexLocker locker(&Live().lock);
  if (abandoned_) return;
  if (steps_.isEmpty()) {
    result_.ok = !failed_;
    connect(thread_, &QThread::finished, this, &EMailMailboxTask::finish);
    // On the worker's thread, after everything asked of it: the logout
    // first, then the end of its event loop.
    QMetaObject::invokeMethod(
        worker_,
        [worker = worker_]() {
          worker->Disconnect();
          QThread::currentThread()->quit();
        },
        Qt::QueuedConnection);
    return;
  }

  const auto step = steps_.takeFirst();
  const auto seq = ++seq_;
  auto* worker = worker_;
  switch (step) {
    case Step::kSAVE:
      QMetaObject::invokeMethod(
          worker,
          [worker, seq, eml = eml_, id = message_id_, old = replace_]() {
            worker->SaveDraft(seq, eml, id, old.folder, old.uid,
                              old.uid_validity);
          },
          Qt::QueuedConnection);
      break;
    case Step::kREMOVE:
      QMetaObject::invokeMethod(
          worker,
          [worker, seq, old = replace_]() {
            worker->RemoveDraft(seq, old.folder, old.uid, old.uid_validity);
          },
          Qt::QueuedConnection);
      break;
    case Step::kANSWER:
      QMetaObject::invokeMethod(
          worker,
          [worker, seq, answered = answered_]() {
            worker->SetFlags(seq, answered.folder, {answered.uid},
                             EMailFlag::kANSWERED, true, answered.uid_validity);
          },
          Qt::QueuedConnection);
      break;
  }
}

void EMailMailboxTask::StopAll() {
  auto& live = Live();
  QMutexLocker locker(&live.lock);
  for (auto* task : std::as_const(live.tasks)) {
    task->abandoned_ = true;
    task->token_->CancelAll();
    task->thread_->quit();
  }
  QDeadlineTimer deadline(5000);
  for (auto* task : std::as_const(live.tasks)) {
    if (!task->thread_->wait(deadline)) {
      LOG_ERROR("a mailbox task's IMAP thread did not stop");
    }
    QMetaObject::invokeMethod(task, &EMailMailboxTask::finish,
                              Qt::QueuedConnection);
  }
}

void EMailMailboxTask::finish() {
  // Once: a task StopAll let go may also have been ending by itself.
  if (finished_) return;
  finished_ = true;
  {
    QMutexLocker locker(&Live().lock);
    if (abandoned_ && result_.error.title.isEmpty()) {
      result_.error = MailCancelledError();
    }
  }
  // Released, not wiped: a draft goes to the server as plaintext, and copies
  // of it have already gone to the worker and to vmime, so overwriting this
  // one (which the caller may share) would erase nothing.
  eml_.clear();
  if (done_ && (receiver_ != nullptr)) done_(result_);
  deleteLater();
}
