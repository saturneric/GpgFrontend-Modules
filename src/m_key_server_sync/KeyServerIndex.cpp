/**
 * Copyright (C) 2021-2026 Saturneric <eric@bktus.com>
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

#include "KeyServerIndex.h"

#include <QMap>
#include <QStringList>
#include <QUrl>

#include "GFModuleTr.h"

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
  // EdDSA has two curves, which servers give as their size (255 or 256 for
  // Ed25519, 448, 456 or 457 for Ed448); its 256 is not NIST P-256.
  if (algo_id == "22") {
    static const QMap<QString, QString> eddsa_map = {
        {"255", "Ed25519"}, {"256", "Ed25519"}, {"ed25519", "Ed25519"},
        {"448", "Ed448"},   {"456", "Ed448"},   {"457", "Ed448"},
        {"ed448", "Ed448"}};

    const auto curve = eddsa_map.constFind(key_size);
    if (curve != eddsa_map.constEnd()) return curve.value();
  }

  // For ECDH and ECDSA, show the curve instead of the size
  if (algo_id == "18" || algo_id == "19") {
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

}  // namespace

auto ParseHkpIndex(const QByteArray& response) -> QList<KeyServerKeyInfo> {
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
      // Only the key ID is required; the fields after it are optional, and
      // servers leave trailing ones out.
      QStringList parts = line.split(':');
      current_key = KeyServerKeyInfo();
      current_key.uids.clear();

      // A key without an ID cannot be fetched: it and its uids are skipped.
      has_current_key = parts.size() >= 2 && !parts[1].trimmed().isEmpty();
      if (!has_current_key) continue;

      while (parts.size() < 7) parts.append(QString{});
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

  return keys;
}
