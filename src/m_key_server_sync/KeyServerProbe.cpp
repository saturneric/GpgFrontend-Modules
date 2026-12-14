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

#include "KeyServerProbe.h"

#include <QCoreApplication>
#include <QNetworkAccessManager>
#include <QNetworkRequest>

#include "GFModule.h"
#include "GFModuleTr.h"

namespace {

/// A handle that cannot belong to any key, so a conforming server is guaranteed
/// to take its "no such key" path rather than returning something real.
constexpr auto kAbsentHandle = "0000000000000000000000000000000000000000";

/// Shorter than a real lookup's 15s: this runs while the user waits on a
/// dialog.
constexpr int kProbeTimeoutMs = 8000;

}  // namespace

KeyServerProber::KeyServerProber(QObject* parent)
    : QObject(parent), manager_(new QNetworkAccessManager(this)) {}

void KeyServerProber::Probe(const QString& url) {
  result_ = Result{};
  result_.url = url;
  transport_error_.clear();
  outstanding_ = 2;

  send(url, true);
  send(url, false);
}

void KeyServerProber::send(const QString& url, bool is_hkp) {
  const auto target =
      is_hkp ? QString("%1/pks/lookup?op=index&options=mr&search=0x%2")
                   .arg(url, kAbsentHandle)
             : QString("%1/vks/v1/by-fingerprint/%2").arg(url, kAbsentHandle);

  QNetworkRequest request{QUrl(target)};
  request.setHeader(QNetworkRequest::UserAgentHeader,
                    QString::fromUtf8(GFAppUserAgent(GFModuleSdkContext())));
  request.setTransferTimeout(kProbeTimeoutMs);
  request.setAttribute(QNetworkRequest::RedirectPolicyAttribute,
                       QNetworkRequest::NoLessSafeRedirectPolicy);

  auto* reply = manager_->get(request);
  connect(reply, &QNetworkReply::finished, this, [this, reply, is_hkp]() {
    const auto status =
        reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
    const auto content_type =
        reply->header(QNetworkRequest::ContentTypeHeader).toString();
    const auto body = reply->read(kMaxInspectedBodySize);
    if (status == 0 && reply->error() != QNetworkReply::NoError &&
        transport_error_.isEmpty()) {
      transport_error_ = reply->errorString();
    }

    FLOG_DEBUG("key server probe reply, hkp: %1, status: %2, error: %3",
               static_cast<int>(is_hkp), status,
               static_cast<int>(reply->error()));

    settle(is_hkp, is_hkp ? ClassifyHkpProbe(static_cast<int>(reply->error()),
                                             status, content_type, body)
                          : ClassifyVksProbe(static_cast<int>(reply->error()),
                                             status, content_type, body));
    reply->deleteLater();
  });
}

void KeyServerProber::settle(bool is_hkp, ProbeVerdict verdict) {
  if (is_hkp) {
    hkp_verdict_ = verdict;
    result_.hkp = verdict == ProbeVerdict::kConforms;
  } else {
    vks_verdict_ = verdict;
    result_.vks = verdict == ProbeVerdict::kConforms;
  }

  if (--outstanding_ > 0) return;

  if (!result_.Conforms()) {
    // Say which of the two things went wrong. Being unreachable is worth
    // separating from answering wrongly: one is worth retrying later, the other
    // means the address is not a key server at all.
    const auto unreachable = hkp_verdict_ == ProbeVerdict::kUnreachable &&
                             vks_verdict_ == ProbeVerdict::kUnreachable;
    result_.detail =
        unreachable ? GTrC::tr("The server could not be reached.")
                    : GTrC::tr(
                          "The server responded, but not as a key server: it "
                          "supports neither the HKP nor the VKS interface.");
    if (unreachable && !transport_error_.isEmpty()) {
      result_.detail += QStringLiteral("\n") + transport_error_;
    }
  }

  emit SignalProbeFinished(result_);
}

namespace {
constexpr auto kTooLargeProperty = "gf_reply_too_large";
}  // namespace

void CapReply(QNetworkReply* reply, qint64 max_bytes) {
  QObject::connect(reply, &QNetworkReply::downloadProgress, reply,
                   [reply, max_bytes](qint64 received, qint64 /*total*/) {
                     if (received <= max_bytes || reply->isFinished()) return;
                     reply->setProperty(kTooLargeProperty, true);
                     reply->abort();
                   });
}

auto ReplyTooLarge(const QNetworkReply* reply) -> bool {
  return reply->property(kTooLargeProperty).toBool();
}
