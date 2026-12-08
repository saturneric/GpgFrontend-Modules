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

#include <QByteArray>
#include <QDate>
#include <QList>
#include <QMetaType>
#include <QString>
#include <QStringList>
#include <optional>

struct EMailMessageSummary;
struct EMailRowCheck;

/**
 * @brief What the Mailbox's search box asks for, parsed.
 *
 * One line of words and `key:value` tokens, ANDed together:
 *
 * | token                          | matches                               |
 * | ------------------------------ | ------------------------------------- |
 * | plain word or "quoted phrase"  | the subject or the sender             |
 * | `from:` `to:` `subject:`       | that field (`to:` also reads Cc)      |
 * | `body:`                        | the text, on the server only          |
 * | `before:` `after:` YYYY-MM-DD  | the date, `after:` including that day |
 * | `is:read` `is:unread`          | \Seen                                 |
 * | `is:flagged` `is:unflagged`    | \Flagged                              |
 * | `is:signed` `is:encrypted`     | the PGP/MIME shape                    |
 * | `has:attachment`               | an attachment                         |
 * | `larger:` 500, 20k, 2M         | the size in bytes                     |
 * | `can:decrypt`                  | encrypted to a secret key here        |
 * | `key:missing`                  | signed by a key not in the keyring    |
 * | `is:verified`                  | a good signature                      |
 *
 * The last three are what the Mailbox found out itself (EMailRowCheck), so
 * only the rows already checked match them. The server is asked for the
 * nearest it knows: encrypted, or signed, mail.
 * Keys are case-insensitive. A token this does not understand is searched
 * for as a word, and listed in @ref unknown so the user can be told.
 *
 * Pure: no vmime, no widgets. The IMAP worker maps it to SEARCH keys; a list
 * of rows already loaded is filtered with Matches().
 */
struct EMailSearchQuery {
  QStringList words;
  QStringList from;
  QStringList to;
  QStringList subject;
  QStringList body;
  QDate before;  ///< invalid: unset; matches dates strictly before it
  QDate after;   ///< invalid: unset; matches that day and later
  std::optional<bool> seen;
  std::optional<bool> flagged;
  bool is_signed{false};
  bool is_encrypted{false};
  bool has_attachment{false};
  qint64 larger{0};  ///< 0: unset; matches sizes above it
  /// What the Mailbox's own checks found; see MatchesCheck().
  bool can_decrypt{false};
  bool key_missing{false};
  bool verified{false};
  /// Tokens that looked like `key:value` with a key this does not know.
  QStringList unknown;

  static auto Parse(const QString& text) -> EMailSearchQuery;

  [[nodiscard]] auto IsEmpty() const -> bool;

  /// Any term outside ASCII: the server has to be told the charset.
  [[nodiscard]] auto NeedsUtf8() const -> bool;

  /**
   * @brief Whether a row already loaded matches.
   *
   * `body:` cannot be checked without the text and is left out: rows come
   * from a server search that has applied it already.
   */
  [[nodiscard]] auto Matches(const EMailMessageSummary& row) const -> bool;

  /// Whether it asks about what the Mailbox's checks found.
  [[nodiscard]] auto NeedsChecks() const -> bool {
    return can_decrypt || key_missing || verified;
  }
  /// Whether a row the checks found @p check about matches those terms.
  [[nodiscard]] auto MatchesCheck(const EMailRowCheck& check) const -> bool;
  /// Whether the server is asked for encrypted, or signed, mail: what it
  /// can search for of these terms.
  [[nodiscard]] auto WantsEncrypted() const -> bool {
    return is_encrypted || can_decrypt;
  }
  [[nodiscard]] auto WantsSigned() const -> bool {
    return is_signed || key_missing || verified;
  }

  /// The query written back as one line, keys lower case; parses to itself.
  [[nodiscard]] auto ToText() const -> QString;
};
Q_DECLARE_METATYPE(EMailSearchQuery)

/// A search the user kept: shown among the folders, it runs @ref query in
/// @ref folder of @ref account_id again, or in all of its folders.
struct EMailSavedSearch {
  QString name;
  QString account_id;
  /// The folder it was saved in; it names no scope when @ref all_folders.
  QString folder;
  QString query;
  bool all_folders{false};
};

/// The saved searches as the setting stores them: a JSON array.
auto EncodeSavedSearches(const QList<EMailSavedSearch>& searches) -> QByteArray;
/// Reads them back; an entry missing a field is left out.
auto DecodeSavedSearches(const QByteArray& stored) -> QList<EMailSavedSearch>;
