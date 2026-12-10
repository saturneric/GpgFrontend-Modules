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

#include "PGPInspectModel.h"

#include <QCoreApplication>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <algorithm>
#include <array>
#include <initializer_list>

#include "GFModuleTr.h"
#include "PGPPacketNames.h"

using namespace Qt::StringLiterals;

namespace {

auto ParseFields(const QJsonValue& value) -> QList<PGPInspectField> {
  QList<PGPInspectField> fields;
  for (const auto& entry : value.toArray()) {
    const auto object = entry.toObject();
    // A row with neither half says nothing; dropping it keeps the detail
    // table from growing blank lines out of a malformed document.
    if (!object.contains("label") && !object.contains("value")) continue;
    fields.push_back({object.value("label").toString(),
                      object.value("value").toString(),
                      {}});
  }
  return fields;
}

auto ParsePacket(const QJsonObject& object) -> PGPInspectPacket {
  PGPInspectPacket packet;
  packet.tag = object.value("tag").toInt(-1);
  packet.offset = static_cast<qint64>(object.value("offset").toDouble());
  packet.header_version = object.value("headerVersion").toString();
  packet.header_length =
      static_cast<qint64>(object.value("headerLength").toDouble());
  packet.body_length =
      static_cast<qint64>(object.value("bodyLength").toDouble());
  packet.length_type = object.value("lengthType").toString();
  packet.raw = QByteArray::fromHex(object.value("raw").toString().toLatin1());
  packet.raw_truncated = object.value("rawTruncated").toBool();
  packet.error = object.value("error").toString();

  for (const auto& child : object.value("children").toArray()) {
    packet.children.push_back(ParsePacket(child.toObject()));
  }
  return packet;
}

auto ParseBlock(const QJsonObject& object) -> PGPInspectBlock {
  PGPInspectBlock block;
  block.kind = object.value("kind").toString();
  block.offset = static_cast<qint64>(object.value("offset").toDouble());
  block.error = object.value("error").toString();

  if (object.value("armor").isObject()) {
    const auto armor = object.value("armor").toObject();
    block.has_armor = true;
    block.armor.block_type = armor.value("blockType").toString();
    block.armor.headers = ParseFields(armor.value("headers"));
    block.armor.crc24 = armor.value("crc24").toString();
  }

  if (object.value("cleartext").isObject()) {
    const auto cleartext = object.value("cleartext").toObject();
    block.has_cleartext = true;
    block.cleartext_text_size =
        static_cast<qint64>(cleartext.value("textSize").toDouble());
    block.cleartext_headers = ParseFields(cleartext.value("headers"));
  }

  for (const auto& packet : object.value("packets").toArray()) {
    block.packets.push_back(ParsePacket(packet.toObject()));
  }
  return block;
}

void DecodePackets(QList<PGPInspectPacket>& packets) {
  for (auto& packet : packets) {
    DecodePackets(packet.children);
    // Past the walk's document budget a packet carries framing only; that
    // is a cap the summary line reports, not a defect in this packet.
    if (!packet.raw.isEmpty()) {
      packet.decoded = PGPDecodePacket(packet.raw, packet.WireLength());
    }

    // The decompressed stream ends where its last packet does.
    if (packet.tag == 8 && !packet.children.isEmpty()) {
      const auto& last = packet.children.last();
      packet.decoded.overview.push_back(
          {QStringLiteral("Decompressed Size"),
           QStringLiteral("%1 bytes").arg(last.offset + last.WireLength()),
           {}});
    }
  }
}

auto CountPackets(const QList<PGPInspectPacket>& packets) -> int {
  int count = 0;
  for (const auto& packet : packets) {
    count += 1 + CountPackets(packet.children);
  }
  return count;
}

}  // namespace

auto PGPInspectDocument::PacketCount() const -> int {
  int count = 0;
  for (const auto& block : blocks) count += CountPackets(block.packets);
  return count;
}

auto ParsePGPInspectDocument(const QByteArray& json) -> PGPInspectDocument {
  PGPInspectDocument document;

  QJsonParseError error{};
  const auto parsed = QJsonDocument::fromJson(json, &error);
  if (error.error != QJsonParseError::NoError) {
    document.parse_error = error.errorString();
    return document;
  }
  if (!parsed.isObject()) {
    document.parse_error = GTrC::tr("The inspector returned no data.");
    return document;
  }

  const auto object = parsed.object();
  document.valid = true;
  document.format = object.value("format").toString();
  document.size = static_cast<qint64>(object.value("size").toDouble());

  for (const auto& note : object.value("errors").toArray()) {
    document.errors.append(note.toString());
  }
  for (const auto& block : object.value("blocks").toArray()) {
    document.blocks.push_back(ParseBlock(block.toObject()));
  }
  return document;
}

void PGPInspectDecode(PGPInspectDocument& document) {
  for (auto& block : document.blocks) DecodePackets(block.packets);
}

auto PGPInspectHasStructure(const PGPInspectDocument& document) -> bool {
  return document.valid && document.PacketCount() > 0;
}

auto PGPInspectPacketSummary(const PGPInspectPacket& packet,
                             const QString& index) -> QString {
  // The index to find and name it by ("#2.3") and what it is. Version, tag
  // number, offset and framing stay in the Overview tab.
  return QString("#%1  %2").arg(index, PGPTagName(packet.tag));
}

auto PGPInspectPacketIndex(const QString& parent, int position) -> QString {
  return parent.isEmpty() ? QString::number(position)
                          : QString("%1.%2").arg(parent).arg(position);
}

auto PGPInspectBlockSummary(const PGPInspectBlock& block, int index)
    -> QString {
  QString kind;
  if (block.kind == "cleartext"_L1) {
    kind = GTrC::tr("Cleartext Signed Message");
  } else if (block.has_armor) {
    kind = block.armor.block_type;
  } else {
    kind = GTrC::tr("Binary Data");
  }

  // Counted through locals: a function call inside a translate() %n
  // argument makes lupdate silently skip every string in the file.
  const int total = CountPackets(block.packets);
  const auto nested = total != block.packets.size();
  const auto count =
      nested ? GTrC::tr("%n packet(s) including nested", nullptr, total)
             : GTrC::tr("%n packet(s)", nullptr, total);
  return GTrC::tr("Block %1: %2 (%3)").arg(index).arg(kind, count);
}

auto PGPInspectStructureCache::HasStructure(const QByteArray& bytes,
                                            const Probe& probe) -> bool {
  const std::pair<size_t, qsizetype> key{qHash(bytes), bytes.size()};
  if (key_ == key) return answer_;
  answer_ = probe(bytes);
  key_ = key;
  return answer_;
}

auto PGPInspectLooksLikeOpenPgp(const QByteArray& head) -> bool {
  if (head.contains("-----BEGIN PGP ")) return true;
  if (head.isEmpty()) return false;

  const auto ctb = static_cast<quint8>(head.at(0));
  if ((ctb & 0x80U) == 0) return false;
  const bool new_format = (ctb & 0x40U) != 0;
  const int tag = new_format ? (ctb & 0x3FU) : ((ctb >> 2U) & 0x0FU);

  // Where the body starts. A partial length is only for the data packets.
  qsizetype header = 0;
  bool partial = false;
  if (new_format) {
    if (head.size() < 2) return false;
    const auto first = static_cast<quint8>(head.at(1));
    if (first < 192) {
      header = 2;
    } else if (first < 224) {
      header = 3;
    } else if (first == 255) {
      header = 6;
    } else {
      header = 2;
      partial = true;
    }
  } else {
    constexpr std::array<qsizetype, 4> kOldHeader = {2, 3, 5, 1};
    header = kOldHeader.at(ctb & 0x03U);
  }
  const auto data_packet =
      tag == 8 || tag == 9 || tag == 11 || tag == 18 || tag == 20;
  if (partial && !data_packet) return false;
  // Symmetrically encrypted data is ciphertext from its first octet.
  if (tag == 9) return true;
  if (head.size() <= header) return false;

  const auto first_octet = static_cast<quint8>(head.at(header));
  const auto one_of = [first_octet](std::initializer_list<int> allowed) {
    return std::find(allowed.begin(), allowed.end(), first_octet) !=
           allowed.end();
  };
  switch (tag) {
    case 1:  // public-key encrypted session key
    case 4:  // one-pass signature
      return one_of({3, 6});
    case 2:  // signature
    case 5:  // secret key
    case 6:  // public key
      return one_of({3, 4, 5, 6});
    case 3:  // symmetric-key encrypted session key
      return one_of({4, 5, 6});
    case 8:  // compressed data: the algorithm
      return one_of({0, 1, 2, 3});
    case 11:  // literal data: the format
      return one_of({'b', 't', 'u', 'l', '1', 'm'});
    case 18:  // symmetrically encrypted and integrity protected data
      return one_of({1, 2});
    case 10:  // marker: always the three octets "PGP" (RFC 9580, 5.8)
      return head.mid(header, 3) == "PGP";
    case 20:  // OCB encrypted data
      return one_of({1});
    default:
      return false;
  }
}

auto PGPInspectFormatText(const QString& kind) -> QString {
  if (kind == "armored"_L1) return GTrC::tr("Armored");
  if (kind == "binary"_L1) return GTrC::tr("Binary");
  if (kind == "cleartext"_L1) return GTrC::tr("Cleartext signed");
  return kind;
}

auto PGPInspectChecksumText(const QString& crc24) -> QString {
  if (crc24 == "ok"_L1) return GTrC::tr("Matches");
  if (crc24 == "mismatch"_L1) return GTrC::tr("Does not match");
  if (crc24 == "absent"_L1) return GTrC::tr("None");
  return crc24;
}

namespace {

auto IsHexDigit(QChar c) -> bool {
  return (c >= u'0' && c <= u'9') || (c >= u'A' && c <= u'F') ||
         (c >= u'a' && c <= u'f');
}

/// @p text without the spaces and line breaks that only lay it out.
auto Compact(const QString& text) -> QString {
  QString out;
  out.reserve(text.size());
  for (const auto c : text) {
    if (!c.isSpace()) out += c;
  }
  return out;
}

}  // namespace

auto PGPInspectDisplayValue(const QString& value) -> QString {
  constexpr qsizetype kMinDigits = 32;
  constexpr qsizetype kGroup = 4;
  constexpr qsizetype kOneLineGroups = 10;
  constexpr qsizetype kLineGroups = 8;
  if (value.size() < kMinDigits || value.size() % 2 != 0) return value;
  if (!std::all_of(value.cbegin(), value.cend(), IsHexDigit)) return value;

  const auto groups = (value.size() + kGroup - 1) / kGroup;
  QString out;
  out.reserve(value.size() + groups);
  for (qsizetype g = 0; g < groups; ++g) {
    if (g > 0) {
      out += (groups > kOneLineGroups && g % kLineGroups == 0) ? u'\n' : u' ';
    }
    out += value.mid(g * kGroup, kGroup);
  }
  return out;
}

auto PGPInspectIsHexValue(const QString& value) -> bool {
  constexpr int kMinDigits = 8;
  int digits = 0;
  for (const auto c : value) {
    if (IsHexDigit(c)) {
      ++digits;
    } else if (c != u' ' && c != u'\n') {
      return false;
    }
  }
  return digits >= kMinDigits;
}

auto PGPInspectMatches(const QString& text, const QString& needle) -> bool {
  if (needle.isEmpty()) return true;
  if (text.contains(needle, Qt::CaseInsensitive)) return true;
  const auto bare = Compact(needle);
  return !bare.isEmpty() && Compact(text).contains(bare, Qt::CaseInsensitive);
}

auto PGPInspectPlainToolTip(const QString& text) -> QString {
  if (text.isEmpty()) return {};
  return u"<p style='white-space:pre-wrap'>%1</p>"_s.arg(text.toHtmlEscaped());
}
