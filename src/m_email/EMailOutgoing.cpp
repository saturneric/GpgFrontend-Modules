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

#include "EMailOutgoing.h"

#include <QDateTime>
#include <QRegularExpression>
#include <QUuid>
#include <algorithm>

#include "EMailHelper.h"

using namespace Qt::StringLiterals;

namespace {

/// Candidate names for a sent-mail folder, lowercased. Only ever consulted
/// when the user named the folder explicitly -- never as a guess of its own.
auto SentFolderNames() -> QStringList {
  return {"sent", "sent items", "sent messages", "sent mail", "outbox"};
}

/// Where the header block of @p eml ends: the first empty line, whichever
/// line ending the message uses. A message saved by another program may well
/// use bare LF, and looking for CRLFCRLF alone then searched the whole body.
auto HeaderBlockEnd(const QByteArray& eml) -> qsizetype {
  if (eml.startsWith("\r\n") || eml.startsWith('\n')) return 0;
  const auto crlf = eml.indexOf("\r\n\r\n");
  const auto lf = eml.indexOf("\n\n");
  if (crlf < 0) return lf >= 0 ? lf : eml.size();
  if (lf < 0) return crlf;
  // "\r\n\r\n" contains no "\n\n", so whichever comes first is the end.
  return qMin(crlf, lf);
}

}  // namespace

auto MailAddressOnly(const QString& mailbox) -> QString {
  const auto text = mailbox.trimmed();
  if (text.isEmpty()) return {};

  const auto open = text.lastIndexOf('<');
  const auto close = text.lastIndexOf('>');
  if (open >= 0 && close > open) {
    return text.mid(open + 1, close - open - 1).trimmed();
  }
  return text;
}

auto MailIsPlausibleAddress(const QString& mailbox) -> bool {
  const auto address = MailAddressOnly(mailbox);
  if (address.isEmpty()) return false;

  // Whitespace anywhere in the addr-spec. Quoted local parts may legally
  // contain a space, but nobody types one, and letting it through means the
  // envelope carries something the server will reject.
  if (address.contains(QRegularExpression(R"(\s)"))) return false;

  const auto at = address.lastIndexOf('@');
  if (at <= 0 || at == address.size() - 1) return false;

  const auto domain = address.mid(at + 1);
  // A dotless domain is legal in principle and never right in practice: it
  // means a host on the local network, not a correspondent.
  if (!domain.contains('.')) return false;
  if (domain.startsWith('.') || domain.endsWith('.')) return false;
  if (domain.contains("..")) return false;

  return true;
}

auto MailDedupeAddresses(const QStringList& addresses) -> QStringList {
  QStringList result;
  QStringList seen;

  for (const auto& entry : addresses) {
    const auto address = MailAddressOnly(entry);
    if (address.isEmpty()) continue;

    // Compared case-insensitively as a whole. The local part is technically
    // case-sensitive, but no real deployment treats it that way, and sending
    // someone two copies is the worse error of the two.
    const auto key = address.toLower();
    if (seen.contains(key)) continue;

    seen.append(key);
    result.append(address);
  }
  return result;
}

auto MailGenerateMessageId(const QString& sender) -> QString {
  auto domain = MailAddressOnly(sender).section('@', 1).trimmed();
  if (domain.isEmpty()) domain = "localhost";

  const auto left = QUuid::createUuid().toString(QUuid::WithoutBraces);
  return QString("%1@%2").arg(left, domain);
}

auto MailExtractMessageId(const QByteArray& eml) -> QString {
  // Read out of the header block only. Scanning the whole message would match
  // a References line in a quoted reply further down.
  const auto header = QString::fromUtf8(eml.left(HeaderBlockEnd(eml)));

  static const QRegularExpression pattern(
      R"(^Message-ID:\s*<([^>]+)>)", QRegularExpression::CaseInsensitiveOption |
                                         QRegularExpression::MultilineOption);

  const auto match = pattern.match(header);
  return match.hasMatch() ? match.captured(1).trimmed() : QString();
}

auto MailExtractSubject(const QByteArray& eml) -> QString {
  // Same window as MailExtractMessageId, for the same reason: below the blank
  // line, a quoted reply is full of lines that begin "Subject:".
  auto header = QString::fromUtf8(eml.left(HeaderBlockEnd(eml)));

  // Unfolded first. A long or non-ASCII subject is almost always split across
  // continuation lines, and matching before unfolding would silently return
  // only its first fragment.
  static const QRegularExpression folding(R"(\r?\n[ \t]+)");
  header.replace(folding, " ");

  static const QRegularExpression pattern(
      R"(^Subject:[ \t]*(.*)$)", QRegularExpression::CaseInsensitiveOption |
                                     QRegularExpression::MultilineOption);

  const auto match = pattern.match(header);
  if (!match.hasMatch()) return {};

  const auto raw = match.captured(1).trimmed();
  if (raw.isEmpty()) return {};

  // Decoded through vmime rather than by hand: a subject is routinely RFC 2047
  // encoded, and showing "=?utf-8?B?..." to a user about to send it would be
  // worse than showing nothing.
  auto decoded = vmime::text::decodeAndUnfold(raw.toStdString());
  if (!decoded) return raw;

  return Q_SC(decoded->getConvertedText(vmime::charsets::UTF_8));
}

namespace {

/// @p eml without the top-level header fields named @p names, and with
/// @p extra added at the end of its header. The body is not touched.
auto RewriteTopHeader(const QByteArray& eml, const QList<QByteArray>& names,
                      const QByteArray& extra) -> QByteArray {
  const auto end = HeaderBlockEnd(eml);

  QByteArray out;
  out.reserve(eml.size());

  bool dropping = false;
  qsizetype pos = 0;
  while (pos < end) {
    auto next = eml.indexOf('\n', pos);
    next = next < 0 ? eml.size() : next + 1;
    const auto line = QByteArrayView(eml).sliced(pos, next - pos);

    // A line starting with white space continues the field above it, and
    // goes wherever that field went.
    const bool continuation =
        !line.isEmpty() && (line.front() == ' ' || line.front() == '\t');
    if (!continuation) {
      const auto colon = line.indexOf(':');
      const auto name =
          colon > 0 ? line.first(colon).trimmed() : QByteArrayView();
      dropping = std::any_of(
          names.cbegin(), names.cend(), [&name](const QByteArray& dropped) {
            return name.compare(dropped, Qt::CaseInsensitive) == 0;
          });
    }
    if (!dropping) out.append(line);
    pos = next;
  }
  out.append(extra);

  // From the blank line on: the line loop stops at the first line that
  // starts at or after the end of the header block.
  out.append(QByteArrayView(eml).sliced(pos));
  return out;
}

/// The envelope of @p meta, with @p bcc as blind recipients.
auto FillEnvelope(const EMailMetaData& meta, const QStringList& bcc,
                  EMailOutgoingMessage& out) -> EMailFreezeResult {
  out.envelope_from = MailAddressOnly(meta.from);
  if (out.envelope_from.isEmpty()) return EMailFreezeResult::kNO_SENDER;

  // The envelope is built here, from compose state the message itself never
  // sees. This is the only place Bcc is allowed to appear.
  QStringList recipients;
  recipients += meta.to;
  recipients += meta.cc;
  recipients += bcc;

  out.envelope_rcpt = MailDedupeAddresses(recipients);
  if (out.envelope_rcpt.isEmpty()) return EMailFreezeResult::kNO_RECIPIENT;

  // Which of the blind recipients are genuinely blind: one who also appears in
  // To or Cc is visible to everyone, and calling them blind would misdescribe
  // what the user is about to do.
  const auto visible = MailDedupeAddresses(meta.to + meta.cc);
  for (const auto& address : MailDedupeAddresses(bcc)) {
    if (!visible.contains(address, Qt::CaseInsensitive)) {
      out.blind_rcpt.append(address);
    }
  }
  return EMailFreezeResult::kOK;
}

/// What is read out of bytes about to be submitted as they are.
void DescribeVerbatim(EMailOutgoingMessage& out) {
  // CRLF line endings: SMTP carries nothing else; a message saved with bare
  // LF went out as it was and was refused by servers that check. A signature
  // is unaffected: RFC 3156 signs the CRLF form, which is what every verifier
  // hashes.
  out.eml.replace("\r\n", "\n");
  out.eml.replace("\n", "\r\n");
  out.message_id = MailExtractMessageId(out.eml);
  // Read out of the bytes, not taken from the workspace: what is shown must
  // describe what is actually going out. The attachment count stays 0 --
  // counting would mean walking a MIME tree these bytes exist to avoid
  // touching, and an honest blank beats a number from the wrong message.
  out.subject = MailExtractSubject(out.eml);
  const auto type = MailTopLevelType(out.eml);
  out.encrypted = type == "multipart/encrypted";
  out.is_signed = type == "multipart/signed";
}

}  // namespace

auto MailStripBlindCopyHeaders(const QByteArray& eml) -> QByteArray {
  return RewriteTopHeader(eml, {"Bcc", "Resent-Bcc"}, {});
}

auto FreezeDraft(const QByteArray& raw, EMailOutgoingMessage& out)
    -> EMailFreezeResult {
  out = {};
  vmime::shared_ptr<vmime::message> parsed;
  if (!CheckIfEMLMessage(raw, parsed)) {
    return EMailFreezeResult::kSERIALIZE_FAILED;
  }
  EMailMetaData meta;
  GetEMLMetaData(parsed, meta);
  const auto envelope = FillEnvelope(meta, meta.bcc_header, out);
  if (envelope != EMailFreezeResult::kOK) return envelope;

  // Only the top-level header changes, which no OpenPGP signature covers:
  // the date is when it is sent, and a Message-ID is minted once, here, so
  // the copy in Sent can be found by it.
  QByteArray extra =
      "Date: " +
      QDateTime::currentDateTime().toString(Qt::RFC2822Date).toUtf8() + "\r\n";
  if (MailExtractMessageId(raw).isEmpty()) {
    extra += "Message-ID: <" +
             MailGenerateMessageId(out.envelope_from).toUtf8() + ">\r\n";
  }
  out.eml = RewriteTopHeader(raw, {"Bcc", "Resent-Bcc", "Date"}, extra);
  DescribeVerbatim(out);
  return EMailFreezeResult::kOK;
}

namespace {

/// Whether the first top-level field @p name is missing or says nothing.
auto TopHeaderBlank(const QByteArray& eml, const QString& name) -> bool {
  const auto fields = SplitRawHeaderFields(eml.left(HeaderBlockEnd(eml)));
  const auto field = std::find_if(
      fields.cbegin(), fields.cend(), [&](const EMailRawHeaderField& f) {
        return f.name.compare(name, Qt::CaseInsensitive) == 0;
      });
  return field == fields.cend() || field->value.trimmed().isEmpty();
}

/// The header lines for @p fields, generated by vmime so that names are
/// encoded and long lines folded, ending each with @p eol.
auto GeneratedFields(const QString& from, const QStringList& to,
                     const QByteArray& eol) -> QByteArray {
  vmime::header header;
  if (!from.isEmpty()) header.From()->setValue(*MailboxOfText(from));
  if (!to.isEmpty()) {
    vmime::addressList list;
    for (const auto& recipient : to)
      list.appendAddress(MailboxOfText(recipient));
    header.To()->setValue(list);
  }
  auto out = QByteArray::fromStdString(header.generate());
  if (eol != "\r\n") out.replace("\r\n", eol);
  if (!out.isEmpty() && !out.endsWith(eol)) out.append(eol);
  return out;
}

/// The line ending the header of @p eml uses.
auto HeaderEol(const QByteArray& eml) -> QByteArray {
  const auto first = eml.indexOf('\n');
  return first > 0 && eml.at(first - 1) == '\r' ? "\r\n" : "\n";
}

}  // namespace

auto MailFillEmptyEnvelope(const QByteArray& eml, const QString& from,
                           const QStringList& to, const QString& message_id)
    -> QByteArray {
  const bool write_from =
      !from.trimmed().isEmpty() && TopHeaderBlank(eml, u"From"_s);
  const bool write_to = !to.isEmpty() && TopHeaderBlank(eml, u"To"_s) &&
                        TopHeaderBlank(eml, u"Cc"_s);
  const bool write_id =
      !message_id.trimmed().isEmpty() && MailExtractMessageId(eml).isEmpty();
  if (!write_from && !write_to && !write_id) return eml;

  const auto eol = HeaderEol(eml);
  QList<QByteArray> drop;
  if (write_from) drop.append("From");
  if (write_to) drop.append("To");
  if (write_id) drop.append("Message-ID");

  auto extra = GeneratedFields(write_from ? from : QString(),
                               write_to ? to : QStringList(), eol);
  if (write_id) {
    extra += "Message-ID: <" + message_id.trimmed().toUtf8() + ">" + eol;
  }
  return RewriteTopHeader(eml, drop, extra);
}

auto MailMarkBlindOnly(const QByteArray& eml) -> QByteArray {
  if (!TopHeaderBlank(eml, u"To"_s) || !TopHeaderBlank(eml, u"Cc"_s))
    return eml;
  const auto eol = HeaderEol(eml);
  return RewriteTopHeader(eml, {"To"}, "To: undisclosed-recipients:;" + eol);
}

auto MailTopLevelType(const QByteArray& eml) -> QString {
  auto header = QString::fromUtf8(eml.left(HeaderBlockEnd(eml)));
  static const QRegularExpression folding(R"(\r?\n[ \t]+)");
  header.replace(folding, " ");

  static const QRegularExpression pattern(
      R"(^Content-Type:[ \t]*([^;\s]+))",
      QRegularExpression::CaseInsensitiveOption |
          QRegularExpression::MultilineOption);
  const auto match = pattern.match(header);
  return match.hasMatch() ? match.captured(1).trimmed().toLower()
                          : QStringLiteral("text/plain");
}

auto MailBytesToSave(const QByteArray& bytes, bool forensic) -> QByteArray {
  if (forensic) return bytes;
  // Normalised to LF first: the document may already hold CRLF, and
  // expanding every "\n" then makes CRCRLF.
  auto text = bytes;
  text.replace("\r\n", "\n");
  text.replace("\n", "\r\n");
  return text;
}

auto MailShouldReuseSource(bool source_is_original, bool dirty, bool forensic,
                           bool source_empty) -> bool {
  if (source_empty) return false;

  // Never, for bytes this program produced. A draft saved by the workspace is
  // clean and non-empty exactly like a loaded message, and treating the two
  // alike is what sent drafts out with no Message-ID.
  if (!source_is_original) return false;

  // Forensic outranks dirty: an inspected document is handed over as it was
  // loaded whatever else has happened to the view.
  return forensic || !dirty;
}

auto RankSentCandidate(const QString& name, bool special_use, bool is_override)
    -> int {
  // An explicit choice outranks anything discovered: the user is answering the
  // exact question discovery was trying to guess at.
  if (is_override) return 120;
  if (special_use) return 100;
  if (SentFolderNames().contains(name.trimmed().toLower())) return 80;
  return 0;
}

auto FreezeOutgoing(const EMailMetaData& meta, const EMailComposeState& compose,
                    const QByteArray& body,
                    const QList<EMailAttachment>& attachments,
                    const QByteArray& existing_source,
                    EMailOutgoingMessage& out) -> EMailFreezeResult {
  out = {};
  const auto envelope = FillEnvelope(meta, compose.bcc, out);
  if (envelope != EMailFreezeResult::kOK) return envelope;

  if (!existing_source.isEmpty()) {
    // Byte preservation. These bytes may carry a signature computed over
    // exactly these octets, so they are submitted as they are -- no rebuild,
    // and no Message-ID injected, because either would break it.
    //
    // Except for a Bcc field. It sits in the top-level header, which no
    // OpenPGP signature covers, and leaving it there tells every recipient
    // who was blind-copied. Its addresses are already in the envelope: the
    // view shows a loaded Bcc header in the Bcc field, which is compose
    // state.
    //
    // And with CRLF line endings; see DescribeVerbatim().
    out.eml = MailStripBlindCopyHeaders(existing_source);
    DescribeVerbatim(out);
    return EMailFreezeResult::kOK;
  }

  auto pinned = meta;
  if (pinned.message_id.trimmed().isEmpty()) {
    pinned.message_id = MailGenerateMessageId(out.envelope_from);
  }

  QByteArray eml;
  if (BuildMimeEML(pinned, body, attachments, eml) != 0) {
    return EMailFreezeResult::kSERIALIZE_FAILED;
  }

  out.eml = eml;
  out.subject = pinned.subject;
  out.attachment_count = static_cast<int>(attachments.size());

  // Read back out of the bytes rather than trusted from the input: what was
  // actually written is what the recipient's server will index and what a
  // Sent-folder search has to match.
  out.message_id = MailExtractMessageId(out.eml);
  return EMailFreezeResult::kOK;
}
