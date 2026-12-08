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

#include <QObject>
#include <QPointer>
#include <functional>

#include "EMailAccountModel.h"
#include "EMailImapWorker.h"
#include "EMailNetError.h"
#include "EMailSecret.h"
#include "EMailTabRegistry.h"

class QThread;

/**
 * @brief A short IMAP job on behalf of an e-mail tab: a connection of its
 *        own, one or two steps, and gone.
 *
 * Saving a draft and tidying up after a send are asked from a tab, not from
 * the Mailbox, and must finish even if the tab or the send dialog closes
 * first, so they do not borrow either one's connection.
 */
class EMailMailboxTask : public QObject {
  Q_OBJECT

 public:
  struct Result {
    /// Every step was done. The steps of AfterSend are independent, so one
    /// may fail while the other is done.
    bool ok{false};
    EMailDraftSaved saved;
    /// What became of the draft AfterSend was to remove.
    EMailDraftSaved::Replaced removed{EMailDraftSaved::Replaced::kNONE};
    bool answered{false};
    MailError error;
  };
  using Done = std::function<void(const Result&)>;

  /**
   * @brief Appends @p eml to the account's Drafts folder.
   *
   * When @p replace names a draft saved before, that one is removed. See
   * EMailImapWorker::SaveDraft for what "removed" may mean.
   */
  static void SaveDraft(const MailAccountConfig& account,
                        EMailSecretPtr password, const QByteArray& eml,
                        const QString& message_id,
                        const EMailMailboxRef& replace, QObject* receiver,
                        Done done);

  /**
   * @brief After a send: removes @p draft and marks @p answered answered.
   *
   * Either may be invalid, and is then skipped. @p answered is only marked
   * while its folder's UIDVALIDITY is the one it was read under.
   */
  static void AfterSend(const MailAccountConfig& account,
                        EMailSecretPtr password, const EMailMailboxRef& draft,
                        const EMailMailboxRef& answered, QObject* receiver,
                        Done done);

  /**
   * @brief Stops every task still running, for the module's unload.
   *
   * Callable from any thread: it only cancels the tasks' connections and
   * waits, for a bounded time, for their threads to end. A task stopped so
   * answers "Stopped" once the GUI thread's event loop runs again; at
   * shutdown it never does, and nothing is left on the wire meanwhile.
   */
  static void StopAll();

 private:
  enum class Step : uint8_t { kSAVE, kREMOVE, kANSWER };

  EMailMailboxTask(const MailAccountConfig& account, EMailSecretPtr password,
                   QObject* receiver, Done done);
  ~EMailMailboxTask() override;

  void start();
  void next();
  void finish();

  MailAccountConfig account_;
  EMailSecretPtr password_;
  QPointer<QObject> receiver_;
  Done done_;

  QList<Step> steps_;
  QByteArray eml_;
  QString message_id_;
  EMailMailboxRef replace_;
  EMailMailboxRef answered_;

  QThread* thread_{};
  EMailImapWorker* worker_{};
  /// The worker's, kept apart: the worker goes with its thread.
  EMailCancelTokenPtr token_;
  /// Set by StopAll, under the live tasks' lock: the worker is gone or
  /// going, and nothing more may be handed to it.
  bool abandoned_{false};
  bool finished_{false};
  quint64 seq_{0};
  Result result_;
  bool connected_{false};
  bool failed_{false};
};
