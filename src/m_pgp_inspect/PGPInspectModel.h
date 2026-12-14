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
#include <QList>
#include <QString>
#include <QStringList>
#include <functional>
#include <optional>
#include <utility>

#include "PGPPacketDecoder.h"

/**
 * @file PGPInspectModel.h
 * @brief The inspector's document, and the JSON that carries it.
 *
 * Deliberately free of every SDK and widget symbol. The parsing is the part
 * with rules worth checking -- absent fields, malformed documents, the name
 * tables -- and keeping it here is what lets a plain gtest binary check them
 * without a GUI thread or a loaded host. The dialog stays a dumb view over
 * what comes out.
 */

/// A packet, and whatever is nested inside it.
struct PGPInspectPacket {
  /// The numeric packet type ID; -1 when the document did not say.
  int tag = -1;
  qint64 offset = 0;
  /// "old" or "new".
  QString header_version;
  qint64 header_length = 0;
  qint64 body_length = 0;
  /// "fixed", "partial" or "indeterminate".
  QString length_type;
  /// The packet's wire octets from its CTB on, as far as the walk handed
  /// them over; see @ref raw_truncated.
  QByteArray raw;
  /// Set when @ref raw holds fewer octets than the packet has on the wire.
  bool raw_truncated = false;
  QList<PGPInspectPacket> children;
  /// What the walk found wrong with the framing, empty when nothing.
  QString error;
  /// What @ref raw says. Filled by PGPInspectDecode(), not by the parse:
  /// the menu probe parses a document on every opening and needs none of it.
  PGPDecodedPacket decoded;

  /// The octets on the wire: header plus body.
  [[nodiscard]] auto WireLength() const -> qint64 {
    return header_length + body_length;
  }

  [[nodiscard]] auto Malformed() const -> bool {
    return !error.isEmpty() || !decoded.error.isEmpty();
  }
};

/// The armor envelope of a block.
struct PGPInspectArmor {
  QString block_type;
  QList<PGPInspectField> headers;
  /// "ok", "mismatch" or "absent".
  QString crc24;
};

/// One armor block, or the whole input when it carries none.
struct PGPInspectBlock {
  /// "binary", "armored" or "cleartext".
  QString kind;
  qint64 offset = 0;
  bool has_armor = false;
  PGPInspectArmor armor;
  bool has_cleartext = false;
  qint64 cleartext_text_size = 0;
  QList<PGPInspectField> cleartext_headers;
  QList<PGPInspectPacket> packets;
  QString error;
};

/// What an inspected input turned out to be.
struct PGPInspectDocument {
  /// False when the JSON could not be read at all; see @ref parse_error.
  bool valid = false;
  QString format;
  qint64 size = 0;
  QList<PGPInspectBlock> blocks;
  QStringList errors;
  QString parse_error;

  /// Every packet in the document, containers before their contents.
  [[nodiscard]] auto PacketCount() const -> int;
};

/**
 * @brief Read the inspector's JSON document.
 *
 * Never throws and never returns a half-built document: anything it cannot
 * read leaves @ref PGPInspectDocument::valid false with a reason, and a field
 * that is merely missing takes its default rather than invalidating the rest.
 */
auto ParsePGPInspectDocument(const QByteArray& json) -> PGPInspectDocument;

/**
 * @brief Decode every packet's octets, nested ones included.
 *
 * A compressed packet also gains its decompressed size, which only the
 * walk's children know.
 */
void PGPInspectDecode(PGPInspectDocument& document);

/**
 * @brief The line a packet gets in the structure tree: "#2.1  Signature".
 *
 * Its position and type; everything else about it is in the dialog's tabs.
 *
 * @param index its dotted position, from PGPInspectPacketIndex()
 */
auto PGPInspectPacketSummary(const PGPInspectPacket& packet,
                             const QString& index) -> QString;

/// The dotted position of a packet: "3" at the top, "3.1" for the first
/// packet inside it.
auto PGPInspectPacketIndex(const QString& parent, int position) -> QString;

/// The line a block gets in the structure tree: its number, its armor type
/// (or what it is when it has none), and how many packets it holds. The
/// count includes nested packets, and says so when there are any.
auto PGPInspectBlockSummary(const PGPInspectBlock& block, int index) -> QString;

/**
 * @brief Whether a document holds a structure worth opening a window for.
 *
 * A valid document with no packets in it is the ordinary answer for plain
 * text, a half-written note, or anything else that simply is not OpenPGP --
 * so it is what the menu entry is greyed out on. The distinction matters:
 * "this is not OpenPGP" is a finding, and offering to display it would make
 * the user open a window to be told nothing.
 */
auto PGPInspectHasStructure(const PGPInspectDocument& document) -> bool;

/// How many leading octets of a file PGPInspectLooksLikeOpenPgp() reads:
/// room for a comment or a mail's headers before an armor block.
constexpr qsizetype kPGPInspectProbeSize = 4096;

/**
 * @brief Whether a file that starts with @p head looks like OpenPGP data.
 *
 * For the file browser's menu, which asks on every right-click, so it reads
 * no more than kPGPInspectProbeSize octets and parses nothing: an armor
 * header, or a first packet header whose type can start a message, key or
 * signature and whose first body octet is a version (or format) that type
 * has, or a Marker packet, which may come first and is skipped. A PNG, a
 * JPEG or a Java class file starts with an octet that frames as a packet;
 * the version check is what tells them apart.
 */
auto PGPInspectLooksLikeOpenPgp(const QByteArray& head) -> bool;

/**
 * @brief One "is there a structure" answer per content, for the menu.
 *
 * The menu asks on every opening, and a tab changes far less often than
 * that: the probe runs again only once the octets differ from the last ones
 * asked about. Keyed on a hash and the size, so none of the content is kept.
 */
class PGPInspectStructureCache {
 public:
  using Probe = std::function<bool(const QByteArray&)>;

  /// @p probe's answer for @p bytes, from the last call when they match it.
  auto HasStructure(const QByteArray& bytes, const Probe& probe) -> bool;

 private:
  std::optional<std::pair<size_t, qsizetype>> key_;
  bool answer_ = false;
};

/// What the input as a whole is, for the line under the window:
/// "Armored", "Binary", "Cleartext signed". An unknown kind is returned as
/// it came.
auto PGPInspectFormatText(const QString& kind) -> QString;

/// The armor checksum's state ("ok", "mismatch", "absent") in words.
auto PGPInspectChecksumText(const QString& crc24) -> QString;

/**
 * @brief A field value as the tabs show it.
 *
 * The decoder spells fingerprints, salts and other digests as one run of hex,
 * as sq and the RFC do. Shown, a run of 32 digits or more is set in groups of
 * four, the way GpgFrontend shows a fingerprint: on one line up to ten groups,
 * else eight groups to a line. Anything else is returned unchanged.
 */
auto PGPInspectDisplayValue(const QString& value) -> QString;

/// Whether @p value is hex material (eight digits or more, nothing but hex
/// digits and the spaces and line breaks that group them), which the tabs
/// set in a fixed-width font so its columns line up.
auto PGPInspectIsHexValue(const QString& value) -> bool;

/**
 * @brief Whether @p text matches what the reader searched for.
 *
 * Case-insensitive, and blind to spaces and line breaks as well, so a
 * fingerprint pasted in one piece finds the grouped one, and a grouped one
 * finds the bare value the search index holds.
 */
auto PGPInspectMatches(const QString& text, const QString& needle) -> bool;

/// @p text as a tooltip that is shown as written: a tooltip that looks like
/// HTML is rendered as HTML, and packet contents (file names, user IDs,
/// notations) are the sender's to choose.
auto PGPInspectPlainToolTip(const QString& text) -> QString;
