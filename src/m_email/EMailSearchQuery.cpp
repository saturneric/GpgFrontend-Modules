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

#include "EMailSearchQuery.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

#include "EMailImapWorker.h"

using namespace Qt::StringLiterals;

namespace {

/// The line split into tokens: whitespace separates, double quotes group,
/// and a quoted value may follow a key ("from:\"Bob Smith\"").
auto Tokenize(const QString& text) -> QStringList {
  QStringList tokens;
  QString current;
  bool quoted = false;
  bool any = false;
  for (const auto ch : text) {
    if (ch == '"') {
      quoted = !quoted;
      any = true;
      continue;
    }
    if (!quoted && ch.isSpace()) {
      if (any) tokens.append(current);
      current.clear();
      any = false;
      continue;
    }
    current.append(ch);
    any = true;
  }
  if (any) tokens.append(current);
  return tokens;
}

/// "500", "20k", "2M": bytes; 0 when it is not a size.
auto ParseSize(const QString& value) -> qint64 {
  auto v = value.trimmed().toLower();
  qint64 scale = 1;
  if (v.endsWith('k')) {
    scale = 1024;
    v.chop(1);
  } else if (v.endsWith('m')) {
    scale = 1024LL * 1024;
    v.chop(1);
  }
  bool ok = false;
  const auto n = v.toLongLong(&ok);
  return ok && n > 0 ? n * scale : 0;
}

/// Quoted when it holds a space, so ToText() parses back to the same terms.
auto Quote(const QString& value) -> QString {
  return value.contains(' ') ? u"\""_s + value + u"\""_s : value;
}

auto ContainsAll(const QString& haystack, const QStringList& needles) -> bool {
  for (const auto& n : needles) {
    if (!haystack.contains(n, Qt::CaseInsensitive)) return false;
  }
  return true;
}

}  // namespace

auto EMailSearchQuery::Parse(const QString& text) -> EMailSearchQuery {
  EMailSearchQuery q;
  for (const auto& token : Tokenize(text)) {
    const auto colon = token.indexOf(':');
    if (colon <= 0) {
      q.words.append(token);
      continue;
    }
    const auto key = token.left(colon).toLower();
    const auto value = token.mid(colon + 1);
    const auto lower = value.toLower();

    bool understood = !value.isEmpty();
    if (key == u"from"_s) {
      q.from.append(value);
    } else if (key == u"to"_s) {
      q.to.append(value);
    } else if (key == u"subject"_s) {
      q.subject.append(value);
    } else if (key == u"body"_s) {
      q.body.append(value);
    } else if (key == u"before"_s || key == u"after"_s) {
      const auto date = QDate::fromString(value, Qt::ISODate);
      understood = date.isValid();
      if (understood) (key == u"before"_s ? q.before : q.after) = date;
    } else if (key == u"larger"_s) {
      q.larger = ParseSize(value);
      understood = q.larger > 0;
    } else if (key == u"is"_s) {
      if (lower == u"read"_s || lower == u"unread"_s) {
        q.seen = lower == u"read"_s;
      } else if (lower == u"flagged"_s || lower == u"unflagged"_s) {
        q.flagged = lower == u"flagged"_s;
      } else if (lower == u"signed"_s) {
        q.is_signed = true;
      } else if (lower == u"encrypted"_s) {
        q.is_encrypted = true;
      } else if (lower == u"verified"_s) {
        q.verified = true;
      } else {
        understood = false;
      }
    } else if (key == u"has"_s &&
               (lower == u"attachment"_s || lower == u"attachments"_s)) {
      q.has_attachment = true;
    } else if (key == u"can"_s && lower == u"decrypt"_s) {
      q.can_decrypt = true;
    } else if (key == u"key"_s && lower == u"missing"_s) {
      q.key_missing = true;
    } else {
      understood = false;
    }

    if (!understood) {
      // "re:" in a subject, or a URL: searched for as it was typed.
      q.unknown.append(token);
      q.words.append(token);
    }
  }
  return q;
}

auto EMailSearchQuery::IsEmpty() const -> bool {
  return words.isEmpty() && from.isEmpty() && to.isEmpty() &&
         subject.isEmpty() && body.isEmpty() && !before.isValid() &&
         !after.isValid() && !seen.has_value() && !flagged.has_value() &&
         !is_signed && !is_encrypted && !has_attachment && larger == 0 &&
         !NeedsChecks();
}

auto EMailSearchQuery::NeedsUtf8() const -> bool {
  for (const auto* list : {&words, &from, &to, &subject, &body}) {
    for (const auto& term : *list) {
      for (const auto ch : term) {
        if (ch.unicode() > 0x7E) return true;
      }
    }
  }
  return false;
}

auto EMailSearchQuery::Matches(const EMailMessageSummary& row) const -> bool {
  for (const auto& word : words) {
    if (!row.subject.contains(word, Qt::CaseInsensitive) &&
        !row.from.contains(word, Qt::CaseInsensitive)) {
      return false;
    }
  }
  if (!ContainsAll(row.from, from)) return false;
  if (!to.isEmpty() && !ContainsAll((row.to + row.cc).join(u"\n"_s), to)) {
    return false;
  }
  if (!ContainsAll(row.subject, subject)) return false;

  const auto day = row.date.date();
  if (before.isValid() && !(day.isValid() && day < before)) return false;
  if (after.isValid() && !(day.isValid() && day >= after)) return false;
  if (seen.has_value() && row.seen != *seen) return false;
  if (flagged.has_value() && row.flagged != *flagged) return false;
  if (WantsSigned() && row.protection != EMailListedProtection::kSIGNED) {
    return false;
  }
  if (WantsEncrypted() && row.protection != EMailListedProtection::kENCRYPTED) {
    return false;
  }
  if (has_attachment && row.structure.attachments.isEmpty()) return false;
  if (larger > 0 && row.size <= larger) return false;
  return true;
}

auto EMailSearchQuery::MatchesCheck(const EMailRowCheck& check) const -> bool {
  using S = EMailRowCheck::State;
  if (can_decrypt && check.state != S::kCAN_DECRYPT) return false;
  if (key_missing && check.state != S::kKEY_MISSING) return false;
  if (verified && check.state != S::kGOOD) return false;
  return true;
}

auto EMailSearchQuery::ToText() const -> QString {
  QStringList out;
  for (const auto& w : words) {
    if (!unknown.contains(w)) out.append(Quote(w));
  }
  out.append(unknown);
  const auto keyed = [&out](const char* key, const QStringList& values) {
    for (const auto& v : values) {
      out.append(QString::fromLatin1(key) + u":"_s + Quote(v));
    }
  };
  keyed("from", from);
  keyed("to", to);
  keyed("subject", subject);
  keyed("body", body);
  if (after.isValid()) out.append(u"after:"_s + after.toString(Qt::ISODate));
  if (before.isValid()) {
    out.append(u"before:"_s + before.toString(Qt::ISODate));
  }
  if (seen.has_value()) out.append(*seen ? u"is:read"_s : u"is:unread"_s);
  if (flagged.has_value()) {
    out.append(*flagged ? u"is:flagged"_s : u"is:unflagged"_s);
  }
  if (is_signed) out.append(u"is:signed"_s);
  if (is_encrypted) out.append(u"is:encrypted"_s);
  if (has_attachment) out.append(u"has:attachment"_s);
  if (larger > 0) out.append(u"larger:"_s + QString::number(larger));
  if (can_decrypt) out.append(u"can:decrypt"_s);
  if (key_missing) out.append(u"key:missing"_s);
  if (verified) out.append(u"is:verified"_s);
  return out.join(' ');
}

auto EncodeSavedSearches(const QList<EMailSavedSearch>& searches)
    -> QByteArray {
  QJsonArray array;
  for (const auto& search : searches) {
    QJsonObject object{{u"name"_s, search.name},
                       {u"account"_s, search.account_id},
                       {u"folder"_s, search.folder},
                       {u"query"_s, search.query}};
    if (search.all_folders) object.insert(u"scope"_s, u"all"_s);
    array.append(object);
  }
  return QJsonDocument(array).toJson(QJsonDocument::Compact);
}

auto DecodeSavedSearches(const QByteArray& stored) -> QList<EMailSavedSearch> {
  QList<EMailSavedSearch> searches;
  const auto document = QJsonDocument::fromJson(stored);
  for (const auto& value : document.array()) {
    const auto object = value.toObject();
    EMailSavedSearch search{object.value(u"name"_s).toString(),
                            object.value(u"account"_s).toString(),
                            object.value(u"folder"_s).toString(),
                            object.value(u"query"_s).toString(),
                            object.value(u"scope"_s).toString() == u"all"_s};
    if (search.name.isEmpty() || search.account_id.isEmpty() ||
        (search.folder.isEmpty() && !search.all_folders) ||
        search.query.trimmed().isEmpty()) {
      continue;
    }
    searches.append(search);
  }
  return searches;
}
