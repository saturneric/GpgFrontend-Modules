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

/**
 * @file The Mailbox's glyphs: one outline set, drawn alike on a 24 px grid
 * with a 2 px stroke (resource/lfs/icons/mail, rendered from the SVGs beside
 * them). Neutral glyphs are blue; good, caveat and bad carry their colour,
 * which the views tint to the theme's where they have a tone to say.
 *
 * Only these in the Mailbox, the message tabs and the Send dialog: a glyph
 * from another set, or from the desktop's icon theme, is drawn in another
 * hand and at another size.
 */

constexpr auto kEMailIconArchive = ":/icons/mail/archive.png";
constexpr auto kEMailIconAttachment = ":/icons/mail/attachment.png";
constexpr auto kEMailIconBad = ":/icons/mail/bad.png";
constexpr auto kEMailIconCaveat = ":/icons/mail/caveat.png";
constexpr auto kEMailIconCode = ":/icons/mail/code.png";
constexpr auto kEMailIconDecryptable = ":/icons/mail/decryptable.png";
constexpr auto kEMailIconDownload = ":/icons/mail/download.png";
constexpr auto kEMailIconDrafts = ":/icons/mail/drafts.png";
constexpr auto kEMailIconEncrypted = ":/icons/mail/encrypted.png";
constexpr auto kEMailIconEnvelope = ":/icons/mail/envelope.png";
constexpr auto kEMailIconFile = ":/icons/mail/file.png";
constexpr auto kEMailIconFilter = ":/icons/mail/filter.png";
constexpr auto kEMailIconFlag = ":/icons/mail/flag.png";
constexpr auto kEMailIconFolder = ":/icons/mail/folder.png";
constexpr auto kEMailIconForward = ":/icons/mail/forward.png";
constexpr auto kEMailIconGood = ":/icons/mail/good.png";
constexpr auto kEMailIconInbox = ":/icons/mail/inbox.png";
constexpr auto kEMailIconInfo = ":/icons/mail/info.png";
constexpr auto kEMailIconKey = ":/icons/mail/key.png";
constexpr auto kEMailIconMore = ":/icons/mail/more.png";
constexpr auto kEMailIconOpenTab = ":/icons/mail/open-tab.png";
constexpr auto kEMailIconOpened = ":/icons/mail/opened.png";
constexpr auto kEMailIconReadOnly = ":/icons/mail/read-only.png";
constexpr auto kEMailIconRefresh = ":/icons/mail/refresh.png";
constexpr auto kEMailIconRemove = ":/icons/mail/remove.png";
constexpr auto kEMailIconReplied = ":/icons/mail/replied.png";
/// The same arrow: the mark says it was done, the command does it.
constexpr auto kEMailIconReply = kEMailIconReplied;
constexpr auto kEMailIconReplyAll = ":/icons/mail/reply-all.png";
constexpr auto kEMailIconSave = ":/icons/mail/save.png";
constexpr auto kEMailIconSaveAll = ":/icons/mail/save-all.png";
constexpr auto kEMailIconSavedSearch = ":/icons/mail/saved-search.png";
constexpr auto kEMailIconSearch = ":/icons/mail/search.png";
constexpr auto kEMailIconSend = ":/icons/mail/send.png";
constexpr auto kEMailIconSigned = ":/icons/mail/signed.png";
constexpr auto kEMailIconStop = ":/icons/mail/stop.png";
constexpr auto kEMailIconTrash = ":/icons/mail/trash.png";
constexpr auto kEMailIconUnlock = ":/icons/mail/unlock.png";
constexpr auto kEMailIconWrite = ":/icons/mail/write.png";
