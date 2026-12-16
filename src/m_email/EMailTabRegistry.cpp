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

#include "EMailTabRegistry.h"

#include <QCoreApplication>
#include <QJsonArray>

namespace {

/// "<id@host>" and "id@host" are the same Message-ID.
auto BareMessageId(const QString& id) -> QString {
  auto bare = id.trimmed();
  if (bare.startsWith(u'<')) bare.remove(0, 1);
  if (bare.endsWith(u'>')) bare.chop(1);
  return bare.trimmed();
}

auto RefToJson(const EMailMailboxRef& ref) -> QJsonObject {
  if (!ref.IsValid()) return {};
  return {{"account", ref.account_id},
          {"folder", ref.folder},
          {"uid", QString::number(ref.uid)},
          {"uid_validity", static_cast<qint64>(ref.uid_validity)}};
}

auto RefFromJson(const QJsonValue& value) -> EMailMailboxRef {
  const auto json = value.toObject();
  EMailMailboxRef ref;
  ref.account_id = json.value("account").toString();
  ref.folder = json.value("folder").toString();
  ref.uid = json.value("uid").toString().toULongLong();
  ref.uid_validity =
      static_cast<quint32>(json.value("uid_validity").toInteger());
  return ref;
}

auto StringsOf(const QJsonValue& value) -> QStringList {
  QStringList strings;
  for (const auto& item : value.toArray()) {
    if (item.isString()) strings.append(item.toString());
  }
  return strings;
}

}  // namespace

auto EMailReplyKeysToJson(const EMailReplyKeys& keys) -> QJsonObject {
  if (keys.IsEmpty()) return {};
  return {{"own", QJsonArray::fromStringList(keys.own_fprs)},
          {"recipients", QJsonArray::fromStringList(keys.recipient_fprs)},
          {"signer", keys.signer_fpr}};
}

auto EMailReplyKeysFromJson(const QJsonObject& json) -> EMailReplyKeys {
  EMailReplyKeys keys;
  keys.own_fprs = StringsOf(json.value("own"));
  keys.recipient_fprs = StringsOf(json.value("recipients"));
  keys.signer_fpr = json.value("signer").toString();
  return keys;
}

auto EMailTabOriginToJson(const EMailTabOrigin& origin) -> QJsonObject {
  return {{"message", RefToJson(origin.message)},
          {"message_id", origin.message_id},
          {"is_draft", origin.is_draft},
          {"account", origin.account_id},
          {"reply_to", RefToJson(origin.reply_to)},
          {"where", origin.where},
          {"reply_where", origin.reply_where},
          {"arrived_encrypted", origin.arrived_encrypted},
          {"decrypted_from", RefToJson(origin.decrypted_from)},
          {"answers_encrypted", origin.answers_encrypted},
          {"message_keys", EMailReplyKeysToJson(origin.message_keys)},
          {"answer_keys", EMailReplyKeysToJson(origin.answer_keys)}};
}

auto EMailTabOriginFromJson(const QJsonObject& json) -> EMailTabOrigin {
  EMailTabOrigin origin;
  origin.message = RefFromJson(json.value("message"));
  origin.message_id = json.value("message_id").toString();
  // Only a draft the mailbox really holds may be replaced.
  origin.is_draft = json.value("is_draft").toBool() && origin.message.IsValid();
  origin.account_id = json.value("account").toString();
  origin.reply_to = RefFromJson(json.value("reply_to"));
  origin.where = json.value("where").toString();
  origin.reply_where = json.value("reply_where").toString();
  origin.arrived_encrypted = json.value("arrived_encrypted").toBool();
  origin.decrypted_from = RefFromJson(json.value("decrypted_from"));
  origin.answers_encrypted = json.value("answers_encrypted").toBool();
  origin.message_keys =
      EMailReplyKeysFromJson(json.value("message_keys").toObject());
  origin.answer_keys =
      EMailReplyKeysFromJson(json.value("answer_keys").toObject());
  return origin;
}

auto EMailWherePath(const QString& account, const QString& folder) -> QString {
  if (account.isEmpty()) return folder;
  if (folder.isEmpty()) return account;
  return QString("%1 \u203A %2").arg(account, folder);
}

auto EMailMailboxRef::Key() const -> QString {
  return account_id + u'\n' + folder + u'\n' + QString::number(uid_validity) +
         u'\n' + QString::number(uid);
}

EMailTabRegistry::EMailTabRegistry(QObject* parent) : QObject(parent) {}

auto EMailTabRegistry::Instance() -> EMailTabRegistry* {
  // Parented to the application, so it goes with it.
  static QPointer<EMailTabRegistry> instance;
  if (instance.isNull()) {
    instance = new EMailTabRegistry(QCoreApplication::instance());
  }
  return instance;
}

void EMailTabRegistry::Expect(const EMailTabOrigin& origin) {
  prune();
  expected_.append({origin, QDateTime::currentDateTimeUtc()});
}

auto EMailTabRegistry::Claim(QObject* tab, const QString& message_id)
    -> std::optional<EMailTabOrigin> {
  if (tab == nullptr) return std::nullopt;
  prune();
  // A tab loads again after every change the Host makes to its document;
  // it is still the same tab, holding the same message.
  for (const auto& entry : entries_) {
    if (entry.tab == tab) return entry.origin;
  }

  const auto id = BareMessageId(message_id);
  for (int i = 0; i < expected_.size(); ++i) {
    const auto& wanted = expected_.at(i).origin;
    const auto wanted_id = BareMessageId(wanted.message_id);
    if (wanted_id != id) continue;
    auto origin = wanted;
    expected_.removeAt(i);
    entries_.append({tab, origin, 0, false});
    watch(tab);
    emit SignalChanged();
    return origin;
  }
  return std::nullopt;
}

void EMailTabRegistry::BindDocument(const EMailMailboxRef& message,
                                    qint64 document) {
  if (!message.IsValid() || document == 0) return;
  for (auto& entry : entries_) {
    if (entry.origin.message == message && entry.document == 0) {
      entry.document = document;
      return;
    }
  }
}

void EMailTabRegistry::SetOrigin(QObject* tab,
                                 const std::optional<EMailTabOrigin>& origin) {
  if (tab == nullptr) return;
  for (int i = 0; i < entries_.size(); ++i) {
    if (entries_.at(i).tab != tab) continue;
    if (origin) {
      entries_[i].origin = *origin;
    } else {
      entries_.removeAt(i);
    }
    emit SignalChanged();
    return;
  }
  if (!origin) return;
  entries_.append({tab, *origin, 0, false});
  watch(tab);
  emit SignalChanged();
}

auto EMailTabRegistry::OriginOf(const QObject* tab) const
    -> std::optional<EMailTabOrigin> {
  for (const auto& entry : entries_) {
    if (entry.tab == tab) return entry.origin;
  }
  return std::nullopt;
}

void EMailTabRegistry::ForgetDraft(const EMailMailboxRef& draft) {
  if (!draft.IsValid()) return;
  bool changed = false;
  for (auto& entry : entries_) {
    if (!entry.origin.is_draft || entry.origin.message != draft) continue;
    entry.origin.message = {};
    entry.origin.is_draft = false;
    entry.origin.where.clear();
    changed = true;
  }
  if (changed) emit SignalChanged();
}

auto EMailTabRegistry::DocumentOf(const EMailMailboxRef& message) const
    -> qint64 {
  for (const auto& entry : entries_) {
    if (!entry.tab.isNull() && entry.origin.message == message) {
      return entry.document;
    }
  }
  return 0;
}

auto EMailTabRegistry::ReadingTab(quint64 reading) const -> QObject* {
  if (reading == 0) return nullptr;
  for (const auto& entry : entries_) {
    if (!entry.tab.isNull() && entry.origin.reading == reading) {
      return entry.tab.data();
    }
  }
  return nullptr;
}

void EMailTabRegistry::Keep(QObject* tab) {
  for (auto& entry : entries_) {
    if (entry.tab != tab || entry.kept) continue;
    entry.kept = true;
    emit SignalChanged();
    return;
  }
}

auto EMailTabRegistry::Kept(const QObject* tab) const -> bool {
  for (const auto& entry : entries_) {
    if (entry.tab == tab) return entry.kept;
  }
  return false;
}

auto EMailTabRegistry::TabsFor(const EMailMailboxRef& message) const
    -> QList<QObject*> {
  QList<QObject*> tabs;
  if (!message.IsValid()) return tabs;
  for (const auto& entry : entries_) {
    if (entry.tab.isNull()) continue;
    if (entry.origin.message == message ||
        entry.origin.decrypted_from == message) {
      tabs.append(entry.tab.data());
    }
  }
  return tabs;
}

auto EMailTabRegistry::InTabs(const QString& account_id,
                              const QString& folder) const -> QSet<quint64> {
  QSet<quint64> uids;
  for (const auto& entry : entries_) {
    const auto& message = entry.origin.message;
    if (entry.tab.isNull() || !message.IsValid()) continue;
    if (message.account_id == account_id && message.folder == folder) {
      uids.insert(message.uid);
    }
  }
  return uids;
}

void EMailTabRegistry::Reset() {
  entries_.clear();
  expected_.clear();
}

void EMailTabRegistry::watch(QObject* tab) {
  connect(tab, &QObject::destroyed, this, [this, tab]() {
    // Compared by address only: the object is already being destroyed.
    for (int i = 0; i < entries_.size(); ++i) {
      if (entries_.at(i).tab.isNull() || entries_.at(i).tab == tab) {
        entries_.removeAt(i--);
      }
    }
    emit SignalChanged();
  });
}

void EMailTabRegistry::prune() {
  const auto now = QDateTime::currentDateTimeUtc();
  for (int i = 0; i < expected_.size(); ++i) {
    if (expected_.at(i).since.msecsTo(now) > kExpectMs) expected_.removeAt(i--);
  }
}
