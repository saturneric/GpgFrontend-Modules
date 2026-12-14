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

#include "EMailAutocrypt.h"

#include <QCryptographicHash>
#include <QJsonArray>

#include "EMailHelper.h"

using namespace Qt::StringLiterals;

namespace {

/// Larger than any key a message header could sensibly carry; a header past
/// it is not read at all.
constexpr qsizetype kMaxKeydataChars = qsizetype{256} * 1024;

constexpr int kTagSecretKey = 5;
constexpr int kTagPublicKey = 6;
constexpr int kTagSecretSubkey = 7;
constexpr int kTagUserId = 13;

/// The body of @p packet as the inspector frames it; empty when it holds
/// fewer octets than the packet has, or reports an error.
auto PacketBody(const QJsonObject& packet) -> QByteArray {
  if (packet.value(u"error"_s).isString()) return {};
  if (packet.value(u"rawTruncated"_s).toBool()) return {};
  const auto raw =
      QByteArray::fromHex(packet.value(u"raw"_s).toString().toLatin1());
  const auto header = packet.value(u"headerLength"_s).toInteger(-1);
  if (header <= 0 || header >= raw.size()) return {};
  return raw.mid(header);
}

/// The fingerprint of the public key packet body @p key, version 4 or 6
/// (RFC 9580, section 5.5.4); empty for another version.
auto Fingerprint(const QByteArray& key) -> QString {
  QCryptographicHash::Algorithm algorithm = QCryptographicHash::Sha1;
  QByteArray prefix;
  const auto length = static_cast<quint64>(key.size());
  if (key.at(0) == 4 && length <= 0xFFFF) {
    prefix.append(static_cast<char>(0x99));
    prefix.append(static_cast<char>((length >> 8) & 0xFF));
    prefix.append(static_cast<char>(length & 0xFF));
  } else if (key.at(0) == 6 && length <= 0xFFFFFFFF) {
    algorithm = QCryptographicHash::Sha256;
    prefix.append(static_cast<char>(0x9B));
    for (const int shift : {24, 16, 8, 0}) {
      prefix.append(static_cast<char>((length >> shift) & 0xFF));
    }
  } else {
    return {};
  }
  QCryptographicHash hash(algorithm);
  hash.addData(prefix);
  hash.addData(key);
  return QString::fromLatin1(hash.result().toHex().toUpper());
}

/// The armor checksum of @p data (RFC 9580, section 6.1).
auto Crc24(const QByteArray& data) -> quint32 {
  constexpr quint32 kInit = 0xB704CE;
  constexpr quint32 kPoly = 0x1864CFB;
  quint32 crc = kInit;
  for (const auto byte : data) {
    crc ^= static_cast<quint32>(static_cast<quint8>(byte)) << 16;
    for (int i = 0; i < 8; ++i) {
      crc <<= 1;
      if ((crc & 0x1000000) != 0) crc ^= kPoly;
    }
  }
  return crc & 0xFFFFFF;
}

}  // namespace

auto ParseAutocryptHeader(const QString& value)
    -> std::optional<EMailAutocrypt> {
  EMailAutocrypt out;
  bool have_addr = false;
  bool have_key = false;

  for (const auto& raw : value.split(u';')) {
    const auto attribute = raw.trimmed();
    if (attribute.isEmpty()) continue;
    const auto eq = attribute.indexOf(u'=');
    if (eq <= 0) return std::nullopt;
    const auto name = attribute.left(eq).trimmed().toLower();
    const auto text = attribute.mid(eq + 1).trimmed();

    if (name == u"addr"_s) {
      if (have_addr || text.isEmpty()) return std::nullopt;
      out.addr = text.toLower();
      have_addr = true;
    } else if (name == u"prefer-encrypt"_s) {
      out.prefer_mutual = text.compare(u"mutual"_s, Qt::CaseInsensitive) == 0;
    } else if (name == u"keydata"_s) {
      if (have_key || text.size() > kMaxKeydataChars) return std::nullopt;
      // Folded across lines: every space is whitespace from the folding.
      QString compact;
      compact.reserve(text.size());
      for (const auto c : text) {
        if (!c.isSpace()) compact.append(c);
      }
      const auto decoded = QByteArray::fromBase64Encoding(
          compact.toLatin1(), QByteArray::AbortOnBase64DecodingErrors);
      if (!decoded || decoded.decoded.isEmpty()) return std::nullopt;
      out.keydata = decoded.decoded;
      have_key = true;
    } else if (!name.startsWith(u'_')) {
      // A critical attribute this does not understand: the whole header is
      // to be ignored.
      return std::nullopt;
    }
  }

  if (!have_addr || !have_key) return std::nullopt;
  return out;
}

auto FindAutocryptKey(const QList<QPair<QString, QString>>& fields,
                      const QString& from_address)
    -> std::optional<EMailAutocrypt> {
  const auto from = from_address.trimmed().toLower();
  if (from.isEmpty()) return std::nullopt;

  std::optional<EMailAutocrypt> found;
  for (const auto& [name, value] : fields) {
    if (name.compare(u"Autocrypt"_s, Qt::CaseInsensitive) != 0) continue;
    auto header = ParseAutocryptHeader(value);
    if (!header || header->addr != from) continue;
    if (found) return std::nullopt;
    found = std::move(header);
  }
  return found;
}

auto AutocryptCertificate(const QJsonObject& inspected, const QString& addr)
    -> QString {
  const auto want = addr.trimmed().toLower();
  if (want.isEmpty()) return {};
  if (inspected.value(u"format"_s).toString() != u"binary"_s) return {};
  if (!inspected.value(u"errors"_s).toArray().isEmpty()) return {};
  const auto blocks = inspected.value(u"blocks"_s).toArray();
  if (blocks.size() != 1) return {};
  const auto block = blocks.first().toObject();
  if (block.value(u"error"_s).isString()) return {};

  QByteArray primary;
  int uids = 0;
  const auto packets = block.value(u"packets"_s).toArray();
  for (qsizetype i = 0; i < packets.size(); ++i) {
    const auto packet = packets.at(i).toObject();
    if (packet.value(u"error"_s).isString()) return {};
    const auto tag = packet.value(u"tag"_s).toInt(-1);
    // A certificate starts with its primary key, and there is one.
    if ((i == 0) != (tag == kTagPublicKey)) return {};
    switch (tag) {
      case kTagSecretKey:
      case kTagSecretSubkey:
        return {};
      case kTagPublicKey:
        primary = PacketBody(packet);
        if (primary.isEmpty()) return {};
        break;
      case kTagUserId: {
        const auto uid = PacketBody(packet);
        if (uid.isEmpty() || AddressOfUid(QString::fromUtf8(uid)) != want) {
          return {};
        }
        ++uids;
        break;
      }
      default:
        break;
    }
  }
  if (primary.isEmpty() || uids == 0) return {};
  return Fingerprint(primary);
}

auto AutocryptArmored(const QByteArray& keydata) -> QByteArray {
  constexpr qsizetype kLine = 64;
  QByteArray out = "-----BEGIN PGP PUBLIC KEY BLOCK-----\n\n";
  const auto base64 = keydata.toBase64();
  for (qsizetype i = 0; i < base64.size(); i += kLine) {
    out += base64.mid(i, kLine) + '\n';
  }
  const auto crc = Crc24(keydata);
  QByteArray sum;
  sum.append(static_cast<char>((crc >> 16) & 0xFF));
  sum.append(static_cast<char>((crc >> 8) & 0xFF));
  sum.append(static_cast<char>(crc & 0xFF));
  out += '=' + sum.toBase64() + '\n';
  out += "-----END PGP PUBLIC KEY BLOCK-----\n";
  return out;
}

auto ChooseKeyOffer(bool signer_missing, bool has_signers, bool carries_keys,
                    bool has_autocrypt_key, bool sender_has_key)
    -> EMailKeyOffer {
  if (signer_missing && carries_keys) return EMailKeyOffer::kSIGNER;
  if (!has_signers && has_autocrypt_key && !sender_has_key) {
    return EMailKeyOffer::kSENDER;
  }
  return EMailKeyOffer::kNONE;
}
