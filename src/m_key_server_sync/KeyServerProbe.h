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

#include <QNetworkReply>
#include <QObject>
#include <QString>

#include "KeyServerProbeRules.h"

class QNetworkAccessManager;

/**
 * @brief Stop @p reply once it has brought more than @p max_bytes.
 *
 * A reply is otherwise buffered whole, however much the server sends. One
 * stopped this way finishes with an error, and ReplyTooLarge() says why.
 */
void CapReply(QNetworkReply* reply, qint64 max_bytes);

/// Whether CapReply() stopped @p reply.
auto ReplyTooLarge(const QNetworkReply* reply) -> bool;

/**
 * @brief Ask a URL whether it speaks the key server protocols.
 *
 * Sends the HKP and VKS probes together and reports once both have settled, so
 * the caller learns everything about a server from a single round trip.
 */
class KeyServerProber : public QObject {
  Q_OBJECT

 public:
  struct Result {
    QString url;
    bool hkp{false};
    bool vks{false};
    QString detail;  ///< why it failed, empty when either protocol answered

    [[nodiscard]] auto Conforms() const -> bool { return hkp || vks; }
  };

  explicit KeyServerProber(QObject* parent = nullptr);

  /**
   * @brief Probe @p url. Emits SignalProbeFinished exactly once.
   *
   * @param url the key server base URL
   */
  void Probe(const QString& url);

 signals:
  void SignalProbeFinished(const KeyServerProber::Result& result);

 private:
  /**
   * @brief Record one protocol's verdict and report when both are in.
   */
  void settle(bool is_hkp, ProbeVerdict verdict);

  void send(const QString& url, bool is_hkp);

  QNetworkAccessManager* manager_;
  Result result_;
  ProbeVerdict hkp_verdict_{ProbeVerdict::kUnreachable};
  ProbeVerdict vks_verdict_{ProbeVerdict::kUnreachable};
  /// Why the first reply that never reached HTTP failed, in Qt's words: a
  /// certificate, a name lookup, a refused connection, the timeout.
  QString transport_error_;
  int outstanding_{0};
};
