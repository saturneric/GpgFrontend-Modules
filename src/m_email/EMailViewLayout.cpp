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

#include "EMailViewLayout.h"

#include <QCoreApplication>
#include <QLocale>
#include <algorithm>

#include "EMailAccountModel.h"
#include "EMailIcons.h"
#include "EMailModel.h"

using namespace Qt::StringLiterals;

auto EMailClampDetailsSize(int width, int height) -> std::pair<int, int> {
  const auto wanted_width = width > 0 ? width : kEMailDetailsDefaultWidth;
  const auto wanted_height = height > 0 ? height : kEMailDetailsDefaultHeight;

  // Only a lower bound. There is no sensible upper one here: the window may
  // legitimately be as large as whatever screen it is opening on, and this
  // function does not know what that is.
  return {std::max(wanted_width, kEMailDetailsMinWidth),
          std::max(wanted_height, kEMailDetailsMinHeight)};
}

auto EMailClampDetailsTab(int persisted, int count) -> int {
  if (count <= 0) return 0;
  return std::clamp(persisted, 0, count - 1);
}

auto EMailShouldCompactActions(int surface_width, bool currently_compact)
    -> bool {
  // Hysteresis: without it the labels flicker on and off while a window edge
  // is being dragged across the threshold.
  return currently_compact ? surface_width < kEMailRoomyActionsWidth
                           : surface_width < kEMailCompactActionsWidth;
}

auto EMailNeedsSecurityRefresh(bool details_visible, bool security_current)
    -> bool {
  return details_visible && security_current;
}

auto EMailAttachmentBar(const EMailAttachmentBarInput& in)
    -> EMailAttachmentBarState {
  EMailAttachmentBarState s;
  const bool any = in.count > 0;

  s.section_visible = any;
  s.toggle_visible = any;
  s.list_visible = any && in.expanded;

  const auto targets = in.count == 1 ? 1 : (s.list_visible ? in.selected : 0);

  s.show_open = any;
  s.show_save = any;
  s.show_save_all = any;
  // Changing the parts is a mode, not a selection: a read-only message has
  // no Attach or Remove to offer, not even greyed out.
  s.show_attach = in.editable;
  s.show_remove = in.editable && any;

  s.can_open = targets == 1;
  s.can_save = targets > 0;
  s.can_save_all = any;
  s.can_attach = in.editable;
  s.can_remove = in.editable && targets > 0;
  return s;
}

auto EMailActionBar(const EMailActionBarInput& in) -> EMailActionBarState {
  EMailActionBarState s;
  const bool received = in.is_message && !in.draft;
  s.reply_visible = received;
  s.send_visible = !received;
  s.attach_visible = !received && in.editable;
  s.attachments_menu_visible = in.attachments > 0;

  s.more_details = true;
  s.more_reply = in.is_message && in.draft;
  s.more_send = received;
  // Offered only where it changes something, and always while it is on so it
  // can be turned off again.
  s.more_read_only = received && (in.read_only_offered || in.read_only);
  s.read_only_label = in.read_only;
  return s;
}

auto EMailSecurityStatus(EMailBadgeState badge, bool encrypted)
    -> EMailStatusLabel {
  // Translated under the view's own context, spelled out at every call so
  // lupdate sees each one: these are the view's strings, moved here only so
  // they can be checked.
  const QString warning = kEMailIconCaveat;
  const QString signature = kEMailIconSigned;

  switch (badge) {
    case EMailBadgeState::kENCRYPTED_ONLY:
      return {QCoreApplication::translate("EMailPageView", "Encrypted"),
              kEMailIconEncrypted};
    case EMailBadgeState::kSIGNED_UNVERIFIED:
      // What is actually known at this point: the message CARRIES a
      // signature. Whether it is any good is a separate question that has
      // not been asked yet, and the wording must not answer it.
      return {encrypted
                  ? QCoreApplication::translate(
                        "EMailPageView", "Encrypted, signature not checked")
                  : QCoreApplication::translate("EMailPageView",
                                                "Signature not checked"),
              signature};
    case EMailBadgeState::kSIGNED_GOOD:
      return {encrypted ? QCoreApplication::translate(
                              "EMailPageView", "Encrypted, signature verified")
                        : QCoreApplication::translate("EMailPageView",
                                                      "Signature verified"),
              kEMailIconGood};
    case EMailBadgeState::kSIGNED_PARTIAL:
      return {
          QCoreApplication::translate("EMailPageView", "Only partly signed"),
          warning};
    case EMailBadgeState::kSIGNED_MISMATCH:
      return {QCoreApplication::translate("EMailPageView",
                                          "Signed by a different address"),
              warning};
    case EMailBadgeState::kSIGNED_EXPIRED:
      return {QCoreApplication::translate("EMailPageView",
                                          "Signature or key expired"),
              warning};
    case EMailBadgeState::kSIGNED_UNKNOWN_KEY:
      return {QCoreApplication::translate("EMailPageView",
                                          "Signed by an unknown key"),
              warning};
    case EMailBadgeState::kSIGNED_BAD:
      return {QCoreApplication::translate("EMailPageView", "Bad signature"),
              kEMailIconBad};
    case EMailBadgeState::kSIGNED_UNAUTHORIZED_KEY:
      return {QCoreApplication::translate("EMailPageView",
                                          "Signing key not authorized"),
              warning};
    case EMailBadgeState::kSIGNED_ERROR:
      // Not the same claim as a bad signature, and not the same as one nobody
      // has looked at. The check was made and could not produce an answer,
      // which is the one outcome trying again might change.
      return {QCoreApplication::translate("EMailPageView",
                                          "Signature could not be checked"),
              warning};
    case EMailBadgeState::kMALFORMED:
      return {QCoreApplication::translate("EMailPageView",
                                          "Malformed OpenPGP structure"),
              warning};
    case EMailBadgeState::kNOT_PROTECTED:
      // Stated plainly and quietly. An unprotected message is the ordinary
      // case, not a fault, and painting it as a warning would train the user
      // to ignore the one that matters.
      break;
  }
  return {
      QCoreApplication::translate("EMailPageView", "Not signed or encrypted"),
      kEMailIconEnvelope};
}

auto EMailRowCheckFor(const EMailVerificationResult& result) -> EMailRowCheck {
  using S = EMailRowCheck::State;
  if (result.state != EMailVerifyState::kVERIFIED) return {S::kERROR, {}};

  // Who signed, as the first signature names it: its UID when the key is
  // known, else the key itself.
  QString signer;
  QString key;
  for (const auto& signature : result.signatures) {
    if (signer.isEmpty()) signer = signature.uid;
    if (key.isEmpty()) key = signature.fingerprint;
  }

  switch (result.overall) {
    case EMailBadgeState::kSIGNED_GOOD:
      return {S::kGOOD, signer.isEmpty() ? key : signer};
    case EMailBadgeState::kSIGNED_UNKNOWN_KEY:
      return {S::kKEY_MISSING, key};
    case EMailBadgeState::kSIGNED_BAD:
      return {S::kBAD, signer};
    case EMailBadgeState::kSIGNED_ERROR:
      return {S::kERROR, {}};
    case EMailBadgeState::kSIGNED_UNVERIFIED:
    case EMailBadgeState::kNOT_PROTECTED:
    case EMailBadgeState::kENCRYPTED_ONLY:
      return {S::kUNKNOWN, {}};
    default:
      return {S::kCAVEAT, EMailSecurityStatus(result.overall, false).text};
  }
}

auto EMailAttachmentTargets(int count, const QList<int>& selected_rows,
                            bool list_visible) -> QList<int> {
  if (count == 1) return {0};
  if (!list_visible) return {};
  QList<int> rows;
  for (const auto row : selected_rows) {
    if (row >= 0 && row < count && !rows.contains(row)) rows.append(row);
  }
  return rows;
}

namespace {

void AddOnce(QStringList& list, const QString& fpr) {
  if (!list.contains(fpr, Qt::CaseInsensitive)) list.append(fpr);
}

/// Each address once, with its keys that can be encrypted to: able to
/// encrypt, not expired, revoked or disabled, and carrying the address on a
/// user ID that is not revoked.
auto UsableKeysByAddress(const QList<EMailAddressKeys>& addresses)
    -> QList<std::pair<QString, QStringList>> {
  QList<std::pair<QString, QStringList>> usable_by_address;
  QStringList seen;
  for (const auto& entry : addresses) {
    const auto address = entry.address.trimmed();
    if (address.isEmpty() || seen.contains(address, Qt::CaseInsensitive)) {
      continue;
    }
    seen.append(address);

    QStringList usable;
    for (const auto& key : entry.keys) {
      if (key.fingerprint.isEmpty() || !key.can_encrypt || key.uid_revoked ||
          key.usability >= kMAIL_KEY_EXPIRED) {
        continue;
      }
      AddOnce(usable, key.fingerprint);
    }
    usable_by_address.append({address, usable});
  }
  return usable_by_address;
}

}  // namespace

auto EMailPickRecipientKeys(const QList<EMailAddressKeys>& addresses)
    -> EMailKeyPick {
  const auto usable_by_address = UsableKeysByAddress(addresses);

  EMailKeyPick pick;
  for (const auto& [address, usable] : usable_by_address) {
    if (usable.isEmpty()) pick.missing.append(address);
    if (usable.size() == 1) AddOnce(pick.fingerprints, usable.front());
  }

  // Then the addresses with several. One already reached through a key
  // ticked for another address can read the message as it is, so it is not
  // asked about.
  for (const auto& [address, usable] : usable_by_address) {
    if (usable.size() < 2) continue;
    const bool covered =
        std::any_of(usable.begin(), usable.end(), [&](const QString& fpr) {
          return pick.fingerprints.contains(fpr, Qt::CaseInsensitive);
        });
    if (covered) continue;
    for (const auto& fpr : usable) AddOnce(pick.ambiguous_offer, fpr);
  }
  return pick;
}

auto EMailPickReplyKeys(const QList<EMailAddressKeys>& addresses,
                        const EMailReplyKeys& original) -> QStringList {
  const auto own = [&](const QString& fpr) {
    return original.own_fprs.contains(fpr, Qt::CaseInsensitive);
  };

  QStringList ticked;
  for (auto [address, usable] : UsableKeysByAddress(addresses)) {
    // The user's own keys are never an answer's recipients.
    usable.erase(std::remove_if(usable.begin(), usable.end(), own),
                 usable.end());

    QString chosen;
    if (!original.signer_fpr.isEmpty() &&
        usable.contains(original.signer_fpr, Qt::CaseInsensitive)) {
      chosen = original.signer_fpr;
    } else {
      QStringList encrypted_to;
      for (const auto& fpr : usable) {
        if (original.recipient_fprs.contains(fpr, Qt::CaseInsensitive)) {
          encrypted_to.append(fpr);
        }
      }
      if (encrypted_to.size() == 1) {
        chosen = encrypted_to.front();
      } else if (encrypted_to.isEmpty() && usable.size() == 1) {
        chosen = usable.front();
      }
    }
    if (!chosen.isEmpty()) AddOnce(ticked, chosen);
  }
  return ticked;
}

auto EMailAnswerTicks(bool answers, const QList<EMailAddressKeys>& addresses,
                      const EMailReplyKeys& original)
    -> std::optional<QStringList> {
  if (!answers) return std::nullopt;
  return EMailPickReplyKeys(addresses, original);
}

auto EMailMailboxListModeFor(int list_width, EMailMailboxListMode current)
    -> EMailMailboxListMode {
  const auto threshold = current == EMailMailboxListMode::kTABLE
                             ? kEMailMailboxTableKeepWidth
                             : kEMailMailboxTableWidth;
  return list_width >= threshold ? EMailMailboxListMode::kTABLE
                                 : EMailMailboxListMode::kTWO_LINE;
}

auto EMailMailboxCardPlaceFor(int area_width, EMailMailboxCardPlace current)
    -> EMailMailboxCardPlace {
  const auto threshold = current == EMailMailboxCardPlace::kRIGHT
                             ? kEMailMailboxCardRightKeepWidth
                             : kEMailMailboxCardRightWidth;
  return area_width >= threshold ? EMailMailboxCardPlace::kRIGHT
                                 : EMailMailboxCardPlace::kBELOW;
}

auto EMailMailboxFoldersFit(int page_width, bool currently_shown) -> bool {
  return page_width >= (currently_shown ? kEMailMailboxFoldersKeepWidth
                                        : kEMailMailboxFoldersWidth);
}

auto EMailFitSegments(const QStringList& segments, const QString& separator,
                      int room,
                      const std::function<int(const QString&)>& measure)
    -> QString {
  auto shown = segments;
  while (shown.size() > 1 && measure(shown.join(separator)) > room) {
    shown.removeLast();
  }
  return shown.join(separator);
}

auto EMailCompactCount(int count) -> QString {
  if (count <= 0) return {};
  const QLocale locale;
  if (count < 10000) return locale.toString(count);
  if (count < 1000000) {
    return QStringLiteral("%1k").arg(locale.toString(count / 1000));
  }
  return QStringLiteral("%1M").arg(
      locale.toString(static_cast<double>(count) / 1e6, 'f', 1));
}

auto EMailBatchToggleTarget(const QList<bool>& states) -> bool {
  return std::any_of(states.begin(), states.end(), [](bool on) { return !on; });
}

auto EMailNextUnread(const QList<bool>& unread, int current) -> int {
  const auto count = static_cast<int>(unread.size());
  if (count == 0) return -1;
  const int start = current < 0 || current >= count ? -1 : current;
  for (int step = 1; step <= count; ++step) {
    const int at = (start + step) % count;
    if (at == start) break;
    if (unread.at(at)) return at;
  }
  return -1;
}

auto EMailIsNewSince(const EMailVisitMark& mark, quint32 uid_validity,
                     quint64 uid) -> bool {
  return mark.uid_validity != 0 && mark.uid_validity == uid_validity &&
         uid > mark.uid;
}

auto EMailVisitAfter(const EMailVisitMark& mark, quint32 uid_validity,
                     quint64 highest) -> EMailVisitMark {
  if (uid_validity == 0 || highest == 0) return mark;
  if (mark.uid_validity != uid_validity) return {uid_validity, highest};
  return {uid_validity, qMax(mark.uid, highest)};
}

auto EMailEncodeVisitMark(const EMailVisitMark& mark) -> QString {
  if (mark.uid_validity == 0) return {};
  return QStringLiteral("%1:%2").arg(mark.uid_validity).arg(mark.uid);
}

auto EMailDecodeVisitMark(const QString& stored) -> EMailVisitMark {
  const auto parts = stored.split(u':');
  if (parts.size() != 2) return {};
  bool validity_ok = false;
  bool uid_ok = false;
  const auto validity = parts.at(0).toUInt(&validity_ok);
  const auto uid = parts.at(1).toULongLong(&uid_ok);
  if (!validity_ok || !uid_ok || validity == 0) return {};
  return {validity, uid};
}
