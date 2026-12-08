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

using namespace Qt::StringLiterals;

namespace {

/// Larger than any key a message header could sensibly carry; a header past
/// it is not read at all.
constexpr qsizetype kMaxKeydataChars = qsizetype{256} * 1024;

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

auto ChooseKeyOffer(bool signer_missing, bool has_signers, bool carries_keys,
                    bool has_autocrypt_key, bool sender_has_key)
    -> EMailKeyOffer {
  if (signer_missing && carries_keys) return EMailKeyOffer::kSIGNER;
  if (!has_signers && has_autocrypt_key && !sender_has_key) {
    return EMailKeyOffer::kSENDER;
  }
  return EMailKeyOffer::kNONE;
}
