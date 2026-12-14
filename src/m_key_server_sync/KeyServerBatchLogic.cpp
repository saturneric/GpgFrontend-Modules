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

#include "KeyServerBatchLogic.h"

#include <QCoreApplication>
#include <QJsonArray>
#include <QSet>
#include <QUrl>

#include "GFModuleTr.h"

using namespace Qt::StringLiterals;

namespace KeyServerBatchLogic {

namespace {

/// The failures, one per line, under the headline.
auto WithFailures(QString headline, const QStringList& failures) -> QString {
  if (failures.isEmpty()) return headline;
  headline += u"\n\n"_s;
  headline += GTrC::tr("Failed:");
  for (const auto& f : failures) headline += u"\n"_s + f;
  return headline;
}

}  // namespace

auto NormaliseServerUrl(const QString& typed) -> QString {
  auto url = typed.trimmed();
  if (url.isEmpty()) return url;
  if (!url.contains(u"://"_s)) {
    url.prepend(u"https://"_s);
  } else if (url.startsWith(u"hkps://"_s, Qt::CaseInsensitive)) {
    url = u"https://"_s + url.mid(7);
  }
  while (url.endsWith(u'/')) url.chop(1);
  return url;
}

auto IsPlainHttpServer(const QString& url) -> bool {
  return QUrl(url).scheme().compare(u"http"_s, Qt::CaseInsensitive) == 0;
}

auto Normalise(const std::optional<BatchKey>& key,
               const std::optional<QList<BatchKey>>& keys) -> QList<BatchKey> {
  QList<BatchKey> all;
  if (key.has_value()) all.append(*key);
  if (keys.has_value()) all.append(*keys);

  QList<BatchKey> out;
  QSet<QString> seen;
  for (const auto& k : all) {
    const auto fpr = k.fingerprint.trimmed().toUpper();
    if (fpr.isEmpty() || seen.contains(fpr)) continue;
    seen.insert(fpr);
    out.append(k);
  }
  return out;
}

auto JoinForImport(const QList<QByteArray>& blocks) -> QByteArray {
  QByteArray out;
  for (const auto& b : blocks) {
    if (b.trimmed().isEmpty()) continue;
    out.append(b);
    if (!b.endsWith('\n')) out.append('\n');
  }
  return out;
}

auto NotFoundText() -> QString {
  return GTrC::tr("The key server does not have this key.");
}

auto IsNotFound(const QString& error) -> bool {
  return error == NotFoundText();
}

auto PublishedText(const QString& host, bool vks, std::optional<int> confirmed)
    -> QString {
  if (!vks) {
    return GTrC::tr("The public key has been published on %1.").arg(host);
  }
  if (confirmed.has_value() && *confirmed == 0) {
    return GTrC::tr(
               "%1 has this public key, but none of its email addresses "
               "has been confirmed there, so the key cannot be found by an "
               "address.")
        .arg(host);
  }
  if (confirmed.has_value()) {
    const int count = *confirmed;
    return GTrC::tr(
               "%1 has this public key with %n confirmed email address(es), "
               "by which the key can be found.",
               nullptr, count)
        .arg(host);
  }
  return GTrC::tr(
             "%1 has this public key. It shows the email addresses in a "
             "key only after each one has been confirmed, so whether "
             "the key can be found by its addresses is not known here.")
      .arg(host);
}

auto UserIdCountIn(const QJsonObject& inspected) -> std::optional<int> {
  constexpr int kUserIdTag = 13;
  if (!inspected.value(u"errors"_s).toArray().isEmpty()) return std::nullopt;
  const auto blocks = inspected.value(u"blocks"_s).toArray();
  if (blocks.isEmpty()) return std::nullopt;
  int count = 0;
  for (const auto& block : blocks) {
    for (const auto& packet : block.toObject().value(u"packets"_s).toArray()) {
      if (packet.toObject().value(u"tag"_s).toInt(-1) == kUserIdTag) ++count;
    }
  }
  return count;
}

auto RefreshSummary(int fetched, int total, const QStringList& failures)
    -> QString {
  return WithFailures(GTrC::tr("%1 of %2 keys were fetched from the key "
                               "server.")
                          .arg(fetched)
                          .arg(total),
                      failures);
}

auto PublishSummary(int published, int total, const QString& host,
                    const QStringList& failures) -> QString {
  return WithFailures(GTrC::tr("%1 of %2 keys were published to the key "
                               "server %3.")
                          .arg(published)
                          .arg(total)
                          .arg(host),
                      failures);
}

auto InterruptedSummary(int handled, int total) -> QString {
  return GTrC::tr("The key databases were changed while this was running, so "
                  "it was stopped after %1 of %2 keys. Nothing fetched was "
                  "imported. Please start it again.")
      .arg(handled)
      .arg(total);
}

auto LooksLikePublicKey(const QByteArray& data) -> bool {
  if (data.contains("-----BEGIN PGP PUBLIC KEY BLOCK-----")) return true;
  if (data.isEmpty()) return false;
  // Binary: the first packet is a public key (tag 6), new or old format.
  const auto first = static_cast<quint8>(data.at(0));
  if ((first & 0x80) == 0) return false;
  const int tag = (first & 0x40) != 0 ? (first & 0x3f) : ((first >> 2) & 0x0f);
  return tag == 6;
}

auto NotAKeyText() -> QString {
  return GTrC::tr("The key server's reply was not a key.");
}

}  // namespace KeyServerBatchLogic
