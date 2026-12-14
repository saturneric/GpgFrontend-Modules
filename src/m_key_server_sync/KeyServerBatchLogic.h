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
#include <QString>
#include <QStringList>
#include <optional>

/**
 * @file KeyServerBatchLogic.h
 * @brief The decisions a batch of key-server operations makes, without the
 * network or the SDK, so they can be tested on their own.
 */
namespace KeyServerBatchLogic {

/// One key a batch acts on: the part of the Host's key reference it needs.
struct BatchKey {
  qint64 channel = 0;
  QString key_id;
  QString fingerprint;
};

/**
 * @brief The keys a command was given, as one list.
 *
 * A command is given either one key (the key details dialog) or a selection
 * (a key list). Both together are merged; a key named twice, by fingerprint,
 * is acted on once, in the order it was first named. Keys without a
 * fingerprint are dropped: there is nothing to fetch or publish them by.
 */
auto Normalise(const std::optional<BatchKey>& key,
               const std::optional<QList<BatchKey>>& keys) -> QList<BatchKey>;

/**
 * @brief Several fetched key blocks as one import payload.
 *
 * One import means one dialog for the whole batch. Each block ends in a
 * newline so the next one's armor header starts on a line of its own; empty
 * blocks are skipped.
 */
auto JoinForImport(const QList<QByteArray>& blocks) -> QByteArray;

/// The most a key server's reply is read to: far past any real key or search
/// result, and a bound on what a server (or something posing as one, such
/// as a captive portal) can make this hold.
inline constexpr qint64 kMaxReplyBytes = 16LL * 1024 * 1024;

/**
 * @brief Whether a lookup's reply is an OpenPGP public key at all.
 *
 * A key server answers with an armored key block (or, rarely, binary
 * packets). Anything else with a 200 -- a captive portal's login page, an
 * error page -- is not a key, and must neither be imported, cached, nor
 * taken to mean the key is published.
 */
auto LooksLikePublicKey(const QByteArray& data) -> bool;

/**
 * @brief A key server address as typed, made what it means.
 *
 * A bare host is https: guessing http would downgrade it without asking.
 * hkps:// is the https it stands for. Trailing slashes go. The settings page
 * and the search dialog both read an address through this, so a typed one
 * means the same in either.
 */
auto NormaliseServerUrl(const QString& typed) -> QString;

/// Whether @p url goes over plain HTTP, where anyone on the network can see
/// and change what is looked up or published.
auto IsPlainHttpServer(const QString& url) -> bool;

/// What a lookup failure says when the reply was not a key.
auto NotAKeyText() -> QString;

/// What a lookup failure says when the server simply does not have the key:
/// not an error, and never the transport's own wording.
auto NotFoundText() -> QString;

/// Whether @p error is NotFoundText().
auto IsNotFound(const QString& error) -> bool;

/**
 * @brief What Check Publication Status says when @p host had the key.
 *
 * A VKS server such as keys.openpgp.org hands a key out by fingerprint
 * before any of its email addresses is confirmed, with the addresses taken
 * out: having the key says nothing about whether anyone can find it by
 * address, so it is not called published there. @p confirmed is the number
 * of User IDs in the copy the server handed out, which on such a server are
 * the confirmed addresses; without it the text says that is not known.
 */
auto PublishedText(const QString& host, bool vks,
                   std::optional<int> confirmed = std::nullopt) -> QString;

/**
 * @brief The User IDs in the keys @p inspected describes: the JSON
 *        GFPgpInspectData gives for a server's answer.
 *
 * nullopt when the answer was not read as OpenPGP data without errors.
 */
auto UserIdCountIn(const QJsonObject& inspected) -> std::optional<int>;

/// What a finished refresh says, e.g. "3 of 4 keys fetched" plus failures.
auto RefreshSummary(int fetched, int total, const QStringList& failures)
    -> QString;

/// What a finished publish says, e.g. "2 of 2 keys published" plus failures.
auto PublishSummary(int published, int total, const QString& host,
                    const QStringList& failures) -> QString;

/// What a batch says when the key databases were reloaded under it: it was
/// stopped after @p handled of @p total keys, and nothing it fetched was
/// imported, since the database it was started on is no longer the one in use.
auto InterruptedSummary(int handled, int total) -> QString;

}  // namespace KeyServerBatchLogic
