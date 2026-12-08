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

namespace {

/// "<id@host>" and "id@host" are the same Message-ID.
auto BareMessageId(const QString& id) -> QString {
  auto bare = id.trimmed();
  if (bare.startsWith(u'<')) bare.remove(0, 1);
  if (bare.endsWith(u'>')) bare.chop(1);
  return bare.trimmed();
}

}  // namespace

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

auto EMailTabRegistry::TabsWith(const QString& account_id,
                                const QString& message_id) const
    -> QList<QObject*> {
  QList<QObject*> tabs;
  const auto id = BareMessageId(message_id);
  if (id.isEmpty()) return tabs;
  for (const auto& entry : entries_) {
    if (entry.tab.isNull() || entry.origin.account_id != account_id) continue;
    if (BareMessageId(entry.origin.message_id) == id) {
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
