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
#include <QString>
#include <QStringList>
#include <functional>
#include <optional>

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
 * @brief Another address one account sends as.
 *
 * The same login and server, a different From: an alias the provider lets the
 * account send under. It may sign with a key of its own.
 */
struct MailAlias {
  QString address;
  /// Empty means the account's display name.
  QString display_name;
  /// As MailAccountConfig::default_key_fpr, for this address.
  QString default_key_fpr;

  [[nodiscard]] auto operator==(const MailAlias& other) const -> bool {
    return address == other.address && display_name == other.display_name &&
           default_key_fpr == other.default_key_fpr;
  }
  [[nodiscard]] auto operator!=(const MailAlias& other) const -> bool {
    return !(*this == other);
  }

  [[nodiscard]] auto ToJson() const -> QJsonObject;
  static auto FromJson(const QJsonObject& json) -> MailAlias;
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

  /// The other addresses this account sends as, in the order shown.
  QList<MailAlias> aliases;

  /// Also encrypt every message sent from this account to its own key, so
  /// the Sent copy and saved drafts stay readable. Off unless chosen.
  bool encrypt_to_self{false};

  /// Folder to look in for a Sent copy, when the server does not advertise one
  /// via RFC 6154 SPECIAL-USE. Empty means "discover it", which is the normal
  /// case; this exists because discovery genuinely fails on some servers.
  QString sent_folder_override;

  [[nodiscard]] auto Label() const -> QString;
  /// What the Mailbox calls the account above its folders: the name, or
  /// else the address, or else the IMAP server.
  [[nodiscard]] auto ShownName() const -> QString;
  /// The line under ShownName(): the address, unless the name already is it.
  [[nodiscard]] auto ShownAddress() const -> QString;
  /// Whether @p mail is this account's address or one of its aliases, in
  /// any case.
  [[nodiscard]] auto OwnsAddress(const QString& mail) const -> bool;

  /// Whether this account is coherent enough to be used at all.
  [[nodiscard]] auto IsUsable() const -> bool;

  [[nodiscard]] auto ToJson() const -> QJsonObject;
  static auto FromJson(const QJsonObject& json) -> MailAccountConfig;
};

/**
 * @brief Tidies a list of aliases as typed.
 *
 * Trimmed; an address that is not plausible, repeats an earlier alias, or is
 * the account's own @p primary is dropped.
 */
auto MailCleanAliases(const QList<MailAlias>& aliases, const QString& primary)
    -> QList<MailAlias>;

// ------------------------------------------------------------- identities
//
// Who a message is from, decided by keys. Everything here is pure: the key
// database is reached through a MailKeyring the caller fills, so the rules
// can be tested with a fake one, and they are answered for the key database
// in use at the moment they are asked -- a stored key is only a fingerprint,
// and the user may switch databases at any time.

/// A key's usability as the key database reports it, worst last. The same
/// numbers as the SDK's GF_KEY_* (checked where both are seen), kept here so
/// these rules stay free of the SDK.
enum MailKeyUsability : int {
  kMAIL_KEY_USABLE = 0,
  kMAIL_KEY_EXPIRING_SOON = 1,
  kMAIL_KEY_EXPIRED = 2,
  kMAIL_KEY_REVOKED = 3,
  kMAIL_KEY_DISABLED = 4,
};

/// One key as the key database reports it, about the key as a whole.
struct MailKeyFacts {
  QString fingerprint;  ///< the primary key's
  QString key_id;       ///< the primary key's
  QString uid;          ///< primary UID, "Name (Comment) <email>"
  /// A MailKeyUsability.
  int usability = kMAIL_KEY_USABLE;
  bool can_encrypt = false;
  bool has_secret = false;
  /// The key, or the subkey a lookup named, can sign on this computer now.
  bool sign_usable = false;
  /// Found by address: that address is on a revoked user ID of this key.
  bool uid_revoked = false;
  /// When the key expires, in seconds since the epoch; 0 means never.
  qint64 expires_at = 0;
};

/// What the rules may ask the key database in use.
struct MailKeyring {
  /// The key a key ID, fingerprint or `SUBFPR!` names, or nothing.
  std::function<std::optional<MailKeyFacts>(const QString& spec)> key_of;
  /// Every key with a user ID whose address is @p email.
  std::function<QList<MailKeyFacts>(const QString& email)> keys_for;
  /// Every address on a key whose secret is held, lower case.
  QStringList secret_addresses;
};

/// Why a key cannot sign here; kNONE when it can.
enum class MailKeyProblem : uint8_t {
  kNONE,
  kNOT_HERE,  ///< not in this key database
  kEXPIRED,
  kREVOKED,
  kDISABLED,
  kCANNOT_SIGN,  ///< no part of it that may sign
  kNO_SECRET,    ///< only the public half is here
};

/// Whether the key @p spec names can sign here, and if not why not.
auto MailSigningKeyProblem(const MailKeyring& keyring, const QString& spec)
    -> MailKeyProblem;

/// @p problem in a few words, to follow "key not usable: ".
auto MailKeyProblemText(MailKeyProblem problem) -> QString;

/// What an identity has to sign with, in the key database in use.
enum class MailKeyState : uint8_t {
  kOK,        ///< a key that can sign here
  kUNUSABLE,  ///< its chosen key cannot sign here; nothing else is offered
  kNONE,      ///< no key chosen and none found for the address
};

/// One address someone can send as.
struct MailIdentity {
  enum class Source : uint8_t {
    kPRIMARY,  ///< the account's own address
    kALIAS,    ///< an alias in the account's settings
    kKEY_UID,  ///< another address on the account's key
    kTYPED,    ///< typed by hand; no account owns it
  };

  QString account_id;  ///< empty for kTYPED
  QString address;
  QString display_name;
  Source source = Source::kPRIMARY;
  /// Its account also encrypts what it sends to the sender's own key.
  bool encrypt_to_self = false;

  QString key;     ///< signing key spec to offer; empty unless kOK
  QString key_id;  ///< its primary key ID; empty unless kOK
  MailKeyState key_state = MailKeyState::kNONE;
  /// For kUNUSABLE: the key that was chosen, and why it cannot sign.
  QString unusable_key;
  MailKeyProblem problem = MailKeyProblem::kNONE;

  /// "Name <address>", or the bare address.
  [[nodiscard]] auto Label() const -> QString;
};

/**
 * @brief Every address the enabled accounts send as.
 *
 * The default account first, then the others in their order; within one, its
 * own address, then its aliases, then the other addresses on its key (only
 * when that key can sign here, and only addresses no account or alias claims
 * already).
 */
auto MailIdentities(const QList<MailAccountConfig>& accounts,
                    const QString& default_id, const MailKeyring& keyring)
    -> QList<MailIdentity>;

/**
 * @brief The identity a tab sends as.
 *
 * From names it when it is one of @p identities. Typed and unknown, it is an
 * identity of its own, with the address's only usable signing key if there is
 * exactly one. Empty, it is the origin account's own address, then the default
 * account's.
 */
auto MailTabIdentity(const QList<MailIdentity>& identities, const QString& from,
                     const QString& origin_id, const QString& default_id,
                     const MailKeyring& keyring) -> std::optional<MailIdentity>;

/// Whether @p key (any spec) is one of @p identity's own keys.
auto MailKeyBelongsTo(const MailIdentity& identity, const QString& key,
                      const MailKeyring& keyring) -> bool;

/// What a Sign or Encrypt fills into an envelope left empty.
struct MailGuessedEnvelope {
  /// Whoever the message is from now, given or guessed.
  std::optional<MailIdentity> sender;
  QString from;    ///< to write; empty when From stays as it is
  QStringList to;  ///< to write; empty when To stays as it is
};

/**
 * @brief Fills an empty From and an empty To from the keys an operation uses.
 *
 * The signing key says who sends and the encryption keys who receives. Only
 * an empty field is filled, To only when Cc is empty too, and only with an
 * answer that is clear: an ambiguous one leaves the field for the user. The
 * keys of every identity of the sending account (its aliases and the other
 * addresses on its key) are the user's own and never name an addressee.
 *
 * @param current_from the From as it stands, possibly empty
 * @param has_recipients whether To or Cc already name anyone
 * @param signer the signing key spec, or empty
 * @param encrypt_keys the encryption key specs, possibly none
 */
auto MailGuessEnvelope(const QList<MailIdentity>& identities,
                       const QString& default_id, const QString& current_from,
                       bool has_recipients, const QString& signer,
                       const QStringList& encrypt_keys,
                       const MailKeyring& keyring) -> MailGuessedEnvelope;

/// The key to also encrypt to for @p identity, and why there is none.
struct MailSelfKey {
  QString key_id;  ///< primary key ID; empty when there is none
  MailKeyProblem problem = MailKeyProblem::kNONE;
};

/**
 * @brief The sender's own key, for Encrypt to self.
 *
 * The identity's signing key when it can encrypt; else the address's only key
 * that can encrypt; else, for an alias or another address on the key, the
 * one its account's own address would use (from @p identities). Always one
 * whose secret is here, or it would make nothing readable. An identity whose
 * chosen key cannot be used here gets none, as for signing.
 */
auto MailSelfEncryptKey(const MailIdentity& identity,
                        const QList<MailIdentity>& identities,
                        const MailKeyring& keyring) -> MailSelfKey;

/// The user's own addresses for an answer to a message: the identities
/// whose key the message was encrypted to, and the rest.
struct MailReplyAddresses {
  QStringList reading;
  QStringList others;
  /// Every one, those that could read the message first.
  [[nodiscard]] auto All() const -> QStringList { return reading + others; }
};

/**
 * @brief The user's own addresses for an answer to a message.
 *
 * Every identity's label, in identity order, split by whether its key the
 * message was encrypted to: a message reached through a list or a blind
 * copy is then answered from the address that could read it.
 *
 * @param own_fprs the message's recipient keys whose secret is held here
 */
auto MailReplyOwnAddresses(const QList<MailIdentity>& identities,
                           const QStringList& own_fprs,
                           const MailKeyring& keyring) -> MailReplyAddresses;

/// What the keys of a Sign or Encrypt say about the envelope it went into.
/// Information for the user; nothing here stops an operation.
struct MailEnvelopeCheck {
  /// The signing key carries no user ID for From's address: recipients will
  /// see the signer and the sender disagree.
  bool signer_not_from = false;
  /// To and Cc addresses none of the encryption keys is for: they cannot
  /// read the message.
  QStringList unreadable;
  /// Encryption keys for nobody in To or Cc and not the sender's own: a
  /// wrong key, or a blind recipient whose key ID every reader can see.
  QList<MailKeyFacts> unaddressed;

  [[nodiscard]] auto IsEmpty() const -> bool {
    return !signer_not_from && unreadable.isEmpty() && unaddressed.isEmpty();
  }
};

/**
 * @brief Checks an envelope against the keys an operation used.
 *
 * @param from the message's From, possibly empty
 * @param recipients its To and Cc entries
 * @param signer the signing key spec, or empty
 * @param encrypt_keys the keys it is encrypted to, possibly none
 * @param sender who the message is from, for telling own keys apart
 * @param self_key the key Encrypt to self added (MailSelfEncryptKey()), which
 *        is the sender's own too, or empty
 */
auto MailCheckEnvelope(const QString& from, const QStringList& recipients,
                       const QString& signer, const QStringList& encrypt_keys,
                       const std::optional<MailIdentity>& sender,
                       const MailKeyring& keyring, const QString& self_key = {})
    -> MailEnvelopeCheck;

/// What is worth knowing about the keys of the address a tab sends as.
struct MailIdentityHealth {
  /// The signing key expires within the warning window: when, else nothing.
  std::optional<QDateTime> expires_soon;
  /// Encrypt to self is on, and no key of this address can be encrypted to.
  bool self_unreadable = false;
};

/// The window in which a signing key's coming expiry is pointed out.
constexpr qint64 kMailKeyExpiryWarningDays = 30;

/**
 * @brief Checks the keys of the address a tab sends as.
 *
 * @param now the time to judge expiry against
 */
auto MailCheckIdentity(const MailIdentity& identity,
                       const QList<MailIdentity>& identities,
                       const MailKeyring& keyring, const QDateTime& now)
    -> MailIdentityHealth;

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
