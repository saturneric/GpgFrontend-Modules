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
#include <QJsonObject>
#include <QList>
#include <QPair>
#include <QString>
#include <optional>

/**
 * @brief One Autocrypt header: the key a sender offers with a message.
 *
 * Autocrypt Level 1, section 2.1. Read only so the user can choose to import
 * the key that signed a message, or the sender's key; nothing is imported or
 * remembered on its own.
 */
struct EMailAutocrypt {
  QString addr;  ///< lower case
  bool prefer_mutual{false};
  QByteArray keydata;  ///< the binary key, base64 already decoded
};

/**
 * @brief Parses the value of one Autocrypt header.
 *
 * Invalid, and so nullopt, when addr or keydata is missing or repeated, when
 * keydata is not base64, or when an attribute this does not know is critical
 * (its name does not start with an underscore), as the specification says.
 */
auto ParseAutocryptHeader(const QString& value)
    -> std::optional<EMailAutocrypt>;

/**
 * @brief The key the sender offers in the headers @p fields, if any.
 *
 * Only a header whose addr is @p from_address counts, and only when there is
 * exactly one such header: a message carrying two is treated as carrying
 * none, as the specification says.
 */
auto FindAutocryptKey(const QList<QPair<QString, QString>>& fields,
                      const QString& from_address)
    -> std::optional<EMailAutocrypt>;

/**
 * @brief The fingerprint of the one certificate an Autocrypt header's keydata
 *        holds, when it is fit to import as @p addr's own key; empty when it
 *        is not.
 *
 * @p inspected is the keydata as the Host's packet inspector describes it
 * (GFPgpInspectData). Fit means what Autocrypt describes and nothing more:
 * binary, read without an error, one primary key that comes first, nothing
 * secret, and at least one User ID, every one of which names @p addr. A key
 * of another version than 4 or 6 is not offered. The header is all that ties
 * the key to the sender, so a blob carrying another key, or a User ID for
 * another address, is not imported in part: it is not offered at all.
 */
auto AutocryptCertificate(const QJsonObject& inspected, const QString& addr)
    -> QString;

/**
 * @brief @p keydata as an armored public key block (RFC 9580, section 6.2).
 *
 * The form the Host's filtered import reads: the binary keydata of an
 * Autocrypt header is not.
 */
auto AutocryptArmored(const QByteArray& keydata) -> QByteArray;

/// Which key a message's card offers to import.
enum class EMailKeyOffer : uint8_t {
  kNONE,
  /// The key that signed it, from what the message carries; checked against
  /// the signature on import.
  kSIGNER,
  /// The sender's Autocrypt key. Nothing in the message shows it is theirs.
  kSENDER,
};

/**
 * @brief What the card offers to import.
 *
 * The signer's key whenever one is missing and the message carries any key:
 * the signature decides whether it is the right one. Otherwise, when nothing
 * names a signer, the sender's Autocrypt key, if their address has no key
 * here yet; it is offered as unverified, since nothing ties it to them.
 *
 * @param signer_missing a signer is named whose key is not here
 * @param has_signers any signer is named at all
 * @param carries_keys the message carries any key, attached or in a header
 * @param has_autocrypt_key the sender's own Autocrypt header has one
 * @param sender_has_key the keyring has a key for the sender's address
 */
auto ChooseKeyOffer(bool signer_missing, bool has_signers, bool carries_keys,
                    bool has_autocrypt_key, bool sender_has_key)
    -> EMailKeyOffer;
