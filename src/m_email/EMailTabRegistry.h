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

#include <QDateTime>
#include <QJsonObject>
#include <QList>
#include <QObject>
#include <QPointer>
#include <QSet>
#include <QString>
#include <optional>

#include "EMailViewLayout.h"

/**
 * @brief One message as a mailbox has it: account, folder and UID.
 *
 * A UID names a message only together with its folder's UIDVALIDITY: when
 * the server re-creates the folder, the same number names another message.
 */
struct EMailMailboxRef {
  QString account_id;
  QString folder;
  quint64 uid{0};
  quint32 uid_validity{0};

  [[nodiscard]] auto IsValid() const -> bool {
    return !account_id.isEmpty() && !folder.isEmpty() && uid != 0;
  }
  /// Account, folder, UIDVALIDITY and UID: one key per message.
  [[nodiscard]] auto Key() const -> QString;
  auto operator==(const EMailMailboxRef& o) const -> bool {
    return account_id == o.account_id && folder == o.folder && uid == o.uid &&
           uid_validity == o.uid_validity;
  }
  auto operator!=(const EMailMailboxRef& o) const -> bool {
    return !(*this == o);
  }
};

/// Where a message is in the Mailbox, as a path: "Alice › Inbox". Either
/// part may be empty.
auto EMailWherePath(const QString& account, const QString& folder) -> QString;

/**
 * @brief Where the message in an e-mail tab came from, and what it answers.
 *
 * The link between a tab and the Mailbox. A message opened from a folder
 * knows its place there; a draft saved to the mailbox knows the copy it may
 * replace; a reply knows the message it answers, so sending it can mark that
 * one answered. A tab opened from a file has none of this.
 */
struct EMailTabOrigin {
  /// The message the tab holds, as the mailbox has it; invalid for a new one.
  EMailMailboxRef message;
  /// Its Message-ID; the tab that loads a message with another one is not it.
  QString message_id;
  /// @ref message is a draft this tab may replace or remove.
  bool is_draft{false};
  /// The account the message is read from or written with.
  QString account_id;
  /// The message this one answers, when it is a reply.
  EMailMailboxRef reply_to;
  /// "Alice › Inbox" (EMailWherePath), for the tab's origin line.
  QString where;
  /// The same, for @ref reply_to.
  QString reply_where;
  /// The message arrived encrypted; the tab may show it decrypted.
  bool arrived_encrypted{false};
  /// The received message this tab shows decrypted, as the mailbox has it.
  /// @ref message stays invalid: the folder holds the encrypted copy.
  EMailMailboxRef decrypted_from;
  /// This new message answers or forwards one that arrived encrypted, so
  /// sending it unencrypted is stopped for a word first.
  bool answers_encrypted{false};
  /// Opened by the Mailbox to read a message, numbered: the next message it
  /// opens may replace it. 0 for any other tab.
  quint64 reading{0};
  /// What the Mailbox already found checking the message, as an encoded
  /// verification payload: the tab starts from it rather than from "not
  /// checked". Empty when nothing was checked. Taken by the tab that claims
  /// the origin, and only if it describes the very bytes that tab loaded.
  QByteArray verification;
  /// The keys the message the tab shows was encrypted to, when the tab is
  /// given it already decrypted and cannot read them from its own bytes.
  EMailReplyKeys message_keys;
  /// For an answer: the keys of the message it answers, which choose its
  /// sender and the keys it is encrypted to.
  EMailReplyKeys answer_keys;
  /// A Reply, Reply All or Forward, not yet shown: its first show sets the
  /// Key ToolBox ticks (EMailAnswerTicks). Not kept beyond this run: a tab
  /// restored after a restart has been shown already.
  bool answers{false};
};

/// @p keys as JSON, for the recovery cache; empty keys give an empty object.
auto EMailReplyKeysToJson(const EMailReplyKeys& keys) -> QJsonObject;
auto EMailReplyKeysFromJson(const QJsonObject& json) -> EMailReplyKeys;

/// What of @p origin lasts beyond this run, for the host's recovery cache:
/// where the message is and what it answers. Not the one-shot parts
/// (@ref EMailTabOrigin::reading, @ref EMailTabOrigin::verification).
auto EMailTabOriginToJson(const EMailTabOrigin& origin) -> QJsonObject;
/// The origin @ref EMailTabOriginToJson wrote; missing fields stay empty.
auto EMailTabOriginFromJson(const QJsonObject& json) -> EMailTabOrigin;

/**
 * @brief Which tab holds which mailbox message. GUI thread only.
 *
 * The Mailbox says what it is about to open with Expect(); the e-mail tab
 * that then loads that message claims it with Claim(); the document id the
 * Host gives the tab is added with BindDocument(). A tab that closes drops out
 * on its own. Nothing here is kept on disk; a tab the host restores after a
 * restart sets its origin again (EMailTabOriginFromJson).
 */
class EMailTabRegistry : public QObject {
  Q_OBJECT

 public:
  /// How long an expected origin waits for its tab.
  static constexpr qint64 kExpectMs = 10000;

  static auto Instance() -> EMailTabRegistry*;

  /// The next tab to load a message with @p origin's Message-ID comes from
  /// @p origin. Without one, it is a new message, and the next tab to load a
  /// message without a Message-ID is it.
  void Expect(const EMailTabOrigin& origin);
  /// Called by a tab as it loads a message with @p message_id. The origin it
  /// had already, or the expected one that matches, or none.
  auto Claim(QObject* tab, const QString& message_id)
      -> std::optional<EMailTabOrigin>;
  /// The tab holding @p message became document @p document.
  void BindDocument(const EMailMailboxRef& message, qint64 document);
  /// Replaces what @p tab is known to come from; @p origin nullopt forgets it.
  void SetOrigin(QObject* tab, const std::optional<EMailTabOrigin>& origin);
  [[nodiscard]] auto OriginOf(const QObject* tab) const
      -> std::optional<EMailTabOrigin>;
  /// The draft @p draft is gone from the server: no tab holds it any more.
  void ForgetDraft(const EMailMailboxRef& draft);

  /// The document of a tab holding @p message; 0 when none is known.
  [[nodiscard]] auto DocumentOf(const EMailMailboxRef& message) const -> qint64;
  /// The tabs holding @p message, as received or decrypted from it, in the
  /// order they were opened. Found by where the server keeps it, never by its
  /// Message-ID: the sender chose that, and another message may carry it.
  [[nodiscard]] auto TabsFor(const EMailMailboxRef& message) const
      -> QList<QObject*>;
  /// The tab opened to read as @p reading (EMailTabOrigin::reading);
  /// nullptr before it has loaded and after it has closed.
  [[nodiscard]] auto ReadingTab(quint64 reading) const -> QObject*;
  /// @p tab stays open when the Mailbox opens the next message to read:
  /// it was edited, answered, saved, or the user asked.
  void Keep(QObject* tab);
  [[nodiscard]] auto Kept(const QObject* tab) const -> bool;

  /// The UIDs of @p folder that are open in a tab.
  [[nodiscard]] auto InTabs(const QString& account_id,
                            const QString& folder) const -> QSet<quint64>;

  /// For tests: forgets every tab and expectation.
  void Reset();

 signals:
  /// A tab came, went, or now holds another message.
  void SignalChanged();

 private:
  explicit EMailTabRegistry(QObject* parent = nullptr);

  struct Entry {
    QPointer<QObject> tab;
    EMailTabOrigin origin;
    qint64 document{0};
    bool kept{false};
  };
  struct Expected {
    EMailTabOrigin origin;
    QDateTime since;
  };

  void watch(QObject* tab);
  void prune();

  QList<Entry> entries_;
  QList<Expected> expected_;
};
