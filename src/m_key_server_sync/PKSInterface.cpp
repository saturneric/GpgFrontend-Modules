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
#include "KeyServerProbe.h"

namespace {

auto GetAlgorithmName(const QString& algo_id) -> QString {
  // Code points 25-28 arrived with RFC 9580 and are what v6 keys use; 35-41 are
  // the post-quantum algorithms this application can already generate. Without
  // them every modern key found on a keyserver reads as "Unknown (27)".
  static const QMap<QString, QString> algo_map = {
      {"1", "RSA"},
      {"2", "RSA (Encrypt-Only)"},
      {"3", "RSA (Sign-Only)"},
      {"16", "ElGamal (Encrypt-Only)"},
      {"17", "DSA"},
      {"18", "ECDH"},
      {"19", "ECDSA"},
      {"20", "ElGamal"},
      {"22", "EdDSA"},
      {"23", "AEDH"},
      {"24", "AEDSA"},
      {"25", "X25519"},
      {"26", "X448"},
      {"27", "Ed25519"},
      {"28", "Ed448"},
      {"35", "ML-KEM-768 + X25519"},
      {"36", "ML-KEM-1024 + X448"},
      {"37", "ML-DSA-65 + Ed25519"},
      {"38", "ML-DSA-87 + Ed448"},
      {"39", "SLH-DSA-SHAKE-128s"},
      {"40", "SLH-DSA-SHAKE-128f"},
      {"41", "SLH-DSA-SHAKE-256s"}};

  return algo_map.value(algo_id, GTrC::tr("Unknown (%1)").arg(algo_id));
}

auto GetKeySizeDescription(const QString& algo_id, const QString& key_size)
    -> QString {
  // For ECC algorithms, show curve instead of size
  if (algo_id == "18" || algo_id == "19" || algo_id == "22") {
    static const QMap<QString, QString> curve_map = {
        {"256", "NIST P-256"},      {"384", "NIST P-384"},
        {"521", "NIST P-521"},      {"255", "Curve25519"},
        {"448", "Curve448"},        {"nistp256", "NIST P-256"},
        {"nistp384", "NIST P-384"}, {"nistp521", "NIST P-521"},
        {"cv25519", "Curve25519"},  {"ed25519", "Ed25519"}};

    const auto curve = curve_map.constFind(key_size);
    if (curve != curve_map.constEnd()) return curve.value();
  }

  // Algorithms that fix their parameters in the algorithm ID are reported
  // inconsistently: keys.openpgp.org gives Ed448 its real 456, others send 0.
  // Show a real figure when there is one, and a dash rather than "0 bits" --
  // which reads as a broken key -- when there is not.
  bool ok = false;
  const auto bits = key_size.toInt(&ok);
  if (!ok || bits <= 0) return "-";

  return GTrC::tr("%1 bits").arg(bits);
}

auto GetFlagsDescription(const QString& flags) -> QString {
  QStringList descriptions;

  if (flags.contains('r')) descriptions << GTrC::tr("Revoked");
  if (flags.contains('d')) descriptions << GTrC::tr("Disabled");
  if (flags.contains('e')) descriptions << GTrC::tr("Expired");

  return descriptions.isEmpty() ? GTrC::tr("Valid")
                                : descriptions.join(GTrC::tr(", "));
}

auto Parse(const QByteArray& response) -> QList<KeyServerKeyInfo> {
  QList<KeyServerKeyInfo> keys;

  QString response_str = QString::fromUtf8(response);
  QStringList lines = response_str.split('\n', Qt::SkipEmptyParts);

  KeyServerKeyInfo current_key;
  bool has_current_key = false;

  for (const auto& line : lines) {
    if (line.startsWith("info:")) {
      // Info line, ignore for now
      continue;
    } else if (line.startsWith("pub:")) {
      // Save previous key if exists
      if (has_current_key) {
        keys.append(current_key);
      }

      // Parse public key line:
      // pub:keyid:algo:keylen:creationdate:expirationdate:flags
      QStringList parts = line.split(':');
      current_key = KeyServerKeyInfo();
      current_key.uids.clear();

      if (parts.size() >= 7) {
        current_key.keyid = parts[1];
        current_key.algorithm = parts[2];
        current_key.key_size = parts[3];
        current_key.creation_date = parts[4];
        current_key.expiration_date = parts[5];
        current_key.flags = parts[6];

        // Add human-readable descriptions
        current_key.algorithm_desc = GetAlgorithmName(parts[2]);
        current_key.key_size_desc = GetKeySizeDescription(parts[2], parts[3]);
        current_key.flags_desc = GetFlagsDescription(parts[6]);
      }
      has_current_key = true;

    } else if (line.startsWith("uid:")) {
      // Parse UID line: uid:escaped uid
      // string:creationdate:expirationdate:flags
      if (has_current_key) {
        QStringList parts = line.split(':');
        KeyServerUID uid;

        if (parts.size() >= 5) {
          // Decode URL-encoded UID
          uid.uid = QUrl::fromPercentEncoding(parts[1].toUtf8());
          uid.creation_date = parts[2];
          uid.expiration_date = parts[3];
          uid.flags = parts[4];

          // Add human-readable descriptions
          uid.flags_desc = GetFlagsDescription(parts[4]);

          current_key.uids.append(uid);
        }
      }
    }
  }

  // Add last key
  if (has_current_key) {
    keys.append(current_key);
  }

  FLOG_DEBUG("parsed %1 keys from keyserver response", keys.size());

  return keys;
}
}  // namespace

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

  // Parse the response
  auto parsed_keys = Parse(buffer);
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
