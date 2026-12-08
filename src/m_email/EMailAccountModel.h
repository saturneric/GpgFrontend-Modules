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

#include <QJsonObject>
#include <QList>
#include <QString>
#include <QStringList>

/**
 * @brief How a transport reaches its server.
 *
 * Deliberately three values and not a free-form "port + a checkbox". The
 * security of the connection is the thing being chosen; the port follows from
 * it. A port number never implies a security level -- 143 means STARTTLS on
 * 143, not cleartext on 143.
 */
enum class MailTlsMode : uint8_t {
  kIMPLICIT = 0,  ///< TLS from the first byte (993 / 465)
  kSTARTTLS,      ///< negotiate on the cleartext port (143 / 587)
  kNONE,          ///< cleartext; only ever legal for a loopback host
};

auto MailTlsModeToString(MailTlsMode mode) -> QString;
auto MailTlsModeFromString(const QString& s) -> MailTlsMode;

/**
 * @brief Whether a host may legally be spoken to in the clear.
 *
 * The whole of the plaintext policy, in one function, so it cannot drift
 * between the settings page and the transports. Only loopback qualifies, and
 * there is deliberately no override for anything else: an override that exists
 * is eventually used to work around a certificate problem it was never meant
 * to solve.
 *
 * @param host hostname or literal address as the user typed it
 * @return true when kNONE is a permissible choice for @p host
 */
auto MailHostAllowsCleartext(const QString& host) -> bool;

/**
 * @brief The port a transport uses when the user has not overridden it.
 *
 * @param imap true for IMAP, false for SMTP
 * @param mode the chosen security
 * @return the well-known port, or 0 when @p mode has none
 */
auto MailDefaultPort(bool imap, MailTlsMode mode) -> quint16;

/**
 * @brief One transport of an account.
 *
 * IMAP and SMTP are configured independently and either may be absent: an
 * account is a grouping for the user's convenience, not a claim that both
 * protocols exist. Nothing may require one because the other is present.
 */
struct MailTransportConfig {
  bool enabled{false};
  QString host;
  /// Not configurable and not persisted. The port follows from @ref tls as a
  /// matter of policy, which is what MailDefaultPort expresses: a port number
  /// must never be able to imply a security level. This field exists only so
  /// a test can reach a fake server on an ephemeral loopback port; 0, its
  /// value everywhere else, means "use the policy port".
  quint16 port{0};
  MailTlsMode tls{MailTlsMode::kIMPLICIT};
  QString username;

  /// Fingerprint of the one certificate the user chose to trust for this
  /// transport, lowercase hex, empty when none. A pin is not "ignore TLS
  /// errors": it excuses an untrusted or self-signed chain and nothing else,
  /// so expiry and hostname mismatch still fail with one in place.
  QString pinned_cert_sha256;

  [[nodiscard]] auto EffectivePort(bool imap) const -> quint16 {
    return port != 0 ? port : MailDefaultPort(imap, tls);
  }

  [[nodiscard]] auto ToJson() const -> QJsonObject;
  static auto FromJson(const QJsonObject& json) -> MailTransportConfig;
};

/**
 * @brief A configured mail account.
 *
 * Holds no password. @ref secret_ref names an entry in the credential store;
 * the secret itself never appears in this struct, is never serialized with it,
 * and so cannot leak through a settings export or a log line that prints one
 * of these.
 */
struct MailAccountConfig {
  /// Stable identity of the account, minted once. Also the credential key, so
  /// it must not change when the user renames or re-hosts the account.
  QString id;

  /// Whether the account is in use. A disabled one keeps everything it was
  /// set up with, password included, and is simply not offered anywhere --
  /// for sending, for fetching, or as a sender -- until it is enabled again.
  bool enabled{true};

  QString display_name;
  QString address;
  QString reply_to;
  /// Fingerprint of the key to offer by default when signing from this
  /// identity, or of a subkey followed by "!" to sign with that subkey only.
  /// Advisory: the user can always choose another.
  QString default_key_fpr;

  MailTransportConfig imap;
  MailTransportConfig smtp;

  /// Folder to look in for a Sent copy, when the server does not advertise one
  /// via RFC 6154 SPECIAL-USE. Empty means "discover it", which is the normal
  /// case; this exists because discovery genuinely fails on some servers.
  QString sent_folder_override;

  /// Rows per page in the message picker. Clamped to the allowed set on read,

  [[nodiscard]] auto Label() const -> QString;
  /// What the Mailbox calls the account above its folders: the name, or
  /// else the address, or else the IMAP server.
  [[nodiscard]] auto ShownName() const -> QString;
  /// The line under ShownName(): the address, unless the name already is it.
  [[nodiscard]] auto ShownAddress() const -> QString;
  /// Whether @p mail is this account's address, in any case.
  [[nodiscard]] auto OwnsAddress(const QString& mail) const -> bool;

  /// Whether this account is coherent enough to be used at all.
  [[nodiscard]] auto IsUsable() const -> bool;

  [[nodiscard]] auto ToJson() const -> QJsonObject;
  static auto FromJson(const QJsonObject& json) -> MailAccountConfig;
};

/**
 * @brief The signing key of the account a message is sent from.
 *
 * The first enabled account whose address is @p from_address, compared
 * without regard to case. A disabled account is not offered anywhere, so it
 * does not choose a key either.
 *
 * @param from_address the bare address, without a display name
 * @return that account's signing key fingerprint, or empty
 */
auto MailSignerForSender(const QList<MailAccountConfig>& accounts,
                         const QString& from_address) -> QString;

/// The page sizes the picker offers. Small, fixed, and the only listing knob.
auto MailAllowedPageSizes() -> QList<int>;

/// Nearest allowed page size to @p requested.
auto MailClampPageSize(int requested) -> int;

/**
 * @brief Most rows one picker session will ever retain.
 *
 * A ceiling on the session, not on the mailbox: on reaching it the picker stops
 * loading and asks the user to narrow with a search, rather than growing until
 * something gives.
 */
constexpr int kMailMaxRetainedRows = 1000;

/// Rows loaded before the user asks for more.
constexpr int kMailDefaultPageSize = 50;

/**
 * @brief Largest message this application will load, encoded.
 *
 * One number, applied identically to opening a file and to fetching over IMAP,
 * so the two can never disagree about what is too big. It is a limit on the
 * *encoded* message: base64 inflates an attachment by about 4/3, so this admits
 * roughly three quarters of its value in actual attachment bytes.
 */
constexpr qint64 kMailMaxMessageSize = 64LL * 1024 * 1024;

/// Most octets one partial fetch reads: a signature part, the head of a
/// ciphertext or of a message. Never a whole message.
constexpr qint64 kMailMaxPartFetch = 1024LL * 1024;

/// The Mailbox's background checks: how much of a signature or ciphertext is
/// read to name its keys, and the largest message verified unasked.
constexpr qint64 kMailCheckSignatureBytes = 64LL * 1024;
constexpr qint64 kMailCheckCiphertextBytes = 16LL * 1024;
constexpr qint64 kMailAutoVerifyMaxSize = 1024LL * 1024;
/// A search of every folder shows at most this many messages, newest first,
/// and the folders it searches are at most kMailSearchMaxFolders.
constexpr int kMailSearchAllFoldersMax = 200;
constexpr int kMailSearchMaxFolders = 64;
