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

#include <functional>

#include "EMailAccountModel.h"
#include "EMailHelper.h"
#include "GFModule.h"

class QWidget;

/// The pre-save look at a message, asked of the user when there is
/// something worth saying. false: they chose not to write the file.
auto EMailConfirmExport(QWidget* parent, const EMailExportCheck& check)
    -> bool;

/// The same look before a message is handed to the send dialog. false: they
/// chose not to send it.
auto EMailConfirmSend(QWidget* parent, const EMailExportCheck& check) -> bool;

/// Opens @p raw as an e-mail tab of its own, as a file would be. Must run on
/// the GUI thread; the tab is open when this returns. @p on_opened, if given,
/// is told on @p receiver's thread which document it became (0: none).
/// @return whether the Host took the request
auto EMailOpenAsTab(const QByteArray& raw, QObject* receiver = nullptr,
                    std::function<void(qint64)> on_opened = {}) -> bool;

/// Opens the Mailbox page, or brings it to the front. GUI thread.
void EMailOpenMailboxPage();

/// Brings the tab of @p document_id to the front. @p on_done is told, on
/// @p receiver's thread, whether it could: false once that tab is closed.
void EMailFocusTab(qint64 document_id, QObject* receiver,
                   std::function<void(bool)> on_done);

/// The addresses the accounts send as, with their keys checked in one key
/// database: how a tab and an operation see who may send.
struct EMailSenders {
  QString default_id;  ///< the default account's
  MailKeyring keyring;
  QList<MailIdentity> identities;  ///< MailIdentities() of the accounts
};

/// EMailSenders for the accounts as stored now and the key database behind
/// @p channel, which is asked each question when it is asked.
auto EMailLoadSenders(int channel) -> EMailSenders;
