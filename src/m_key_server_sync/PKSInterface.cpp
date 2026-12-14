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

#include "PKSInterface.h"

#include "GFModule.h"
#include "GFModuleTr.h"
#include "KeyServerBatchLogic.h"
#include "KeyServerIndex.h"
#include "KeyServerProbe.h"

PKSInterface::PKSInterface(QObject* parent, QNetworkAccessManager* manager)
    : QObject(parent),
      manager_(manager != nullptr ? manager : new QNetworkAccessManager(this)) {
}

auto PKSInterface::Search(const QString& url, const QString& type,
                          const QString& value) -> void {
  // Never the value itself: an address or a key the user looks for.
  FLOG_DEBUG("searching keyserver %1 for type %2", url, type);

  // Fingerprints and key IDs must be looked up as a hex handle prefixed with
  // 0x; free-text (email) is percent-encoded as-is. Always use the keyserver
  // the user selected rather than a hard-coded host.
  QString search_param;
  if (type == "fpr" || type == "keyid") {
    auto handle = value;
    if (handle.startsWith("0x", Qt::CaseInsensitive)) handle = handle.mid(2);
    search_param = "0x" + QString::fromLatin1(QUrl::toPercentEncoding(handle));
  } else {
    search_param = QUrl::toPercentEncoding(value);
  }

  QUrl url_from_remote =
      url + "/pks/lookup?search=" + search_param + "&op=index&options=mr";

  FLOG_DEBUG("SSL supported: %1", QSslSocket::supportsSsl());

  auto request = QNetworkRequest(url_from_remote);
  // set timeout and user agent
  request.setHeader(QNetworkRequest::UserAgentHeader,
                    GFAppUserAgent(GFModuleSdkContext()));
  request.setTransferTimeout(15000);  // 15 seconds

  reply_ = manager_->get(request);
  CapReply(reply_, KeyServerBatchLogic::kMaxReplyBytes);
  connect(reply_, &QNetworkReply::finished, this,
          &PKSInterface::dealing_reply_from_server);
}

void PKSInterface::dealing_reply_from_server() {
  QByteArray buffer;
  QNetworkReply::NetworkError network_reply = reply_->error();
  if (network_reply == QNetworkReply::NoError) {
    buffer = reply_->read(KeyServerBatchLogic::kMaxReplyBytes);
  }
  const auto error_string = ReplyTooLarge(reply_)
                                ? GTrC::tr(
                                      "The key server's reply was too "
                                      "large.")
                                : reply_->errorString();

  // The size only: the reply names keys and addresses.
  FLOG_DEBUG("reply from key server: %1, err string: %2, size: %3",
             static_cast<int>(network_reply), error_string, buffer.size());

  auto parsed_keys = ParseHkpIndex(buffer);
  FLOG_DEBUG("parsed %1 keys from keyserver response", parsed_keys.size());
  emit SignalKeyServerSearchResultParsed(network_reply, error_string,
                                         parsed_keys);
}

void PKSInterface::LookupKeyById(const QString& url, const QString& keyid) {
  FLOG_DEBUG("looking up keyid %1 from keyserver %2", keyid, url);

  // The handle may be a key ID or a full v4/v6 fingerprint; either way HKP
  // wants exactly one 0x prefix.
  auto handle = keyid.trimmed();
  if (handle.startsWith("0x", Qt::CaseInsensitive)) handle = handle.mid(2);

  QUrl url_from_remote = url + "/pks/lookup?search=0x" +
                         QString::fromLatin1(QUrl::toPercentEncoding(handle)) +
                         "&op=get&options=mr";

  auto request = QNetworkRequest(url_from_remote);
  request.setHeader(QNetworkRequest::UserAgentHeader,
                    GFAppUserAgent(GFModuleSdkContext()));
  request.setTransferTimeout(15000);

  auto* reply = manager_->get(request);
  CapReply(reply, KeyServerBatchLogic::kMaxReplyBytes);
  connect(reply, &QNetworkReply::finished, this, [this, reply]() {
    QByteArray buffer;
    QNetworkReply::NetworkError network_reply = reply->error();

    if (network_reply == QNetworkReply::NoError) {
      buffer = reply->read(KeyServerBatchLogic::kMaxReplyBytes);
    }
    const auto error_string =
        ReplyTooLarge(reply) ? GTrC::tr("The key server's reply was too large.")
                             : reply->errorString();

    FLOG_DEBUG("key lookup reply from server: %1, err string: %2",
               static_cast<int>(network_reply), error_string);

    emit SignalKeyServerKeyLookupResult(network_reply, error_string, buffer);
    reply->deleteLater();
  });
}

void PKSInterface::UploadKey(const QString& url, const QByteArray& key_data) {
  QUrl req_url(url + "/pks/add");

  // Form-encoded: every octet but the unreserved ones escaped, '%' and '&'
  // included, so the key reaches the server exactly as it was armored.
  QByteArray post_data;
  const auto data = QUrl::toPercentEncoding(QString::fromLatin1(key_data));

  QNetworkRequest request(req_url);
  request.setHeader(QNetworkRequest::UserAgentHeader,
                    GFAppUserAgent(GFModuleSdkContext()));
  request.setHeader(QNetworkRequest::ContentTypeHeader,
                    "application/x-www-form-urlencoded");
  // Like every other request here: an upload that never answers would leave
  // the event that asked for it waiting for ever.
  request.setTransferTimeout(15000);

  post_data.append("keytext").append("=").append(data);

  // Send Post Data
  QNetworkReply* reply = manager_->post(request, post_data);
  CapReply(reply, KeyServerBatchLogic::kMaxReplyBytes);

  connect(reply, &QNetworkReply::finished, this, [this, reply]() {
    QNetworkReply::NetworkError network_reply = reply->error();

    FLOG_DEBUG("key upload reply from server: %1, err string: %2",
               static_cast<int>(network_reply), reply->errorString());

    emit SignalKeyServerKeyUploadResult(network_reply, reply->errorString());
    reply->deleteLater();
  });
}
