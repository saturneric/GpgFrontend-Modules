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

#include "EMailTlsSetup.h"

#include <openssl/err.h>
#include <openssl/x509.h>
#include <openssl/x509_vfy.h>
#include <openssl/x509v3.h>

#include <QDate>
#include <QMutex>
#include <QMutexLocker>
#include <QSslCertificate>
#include <QSslConfiguration>
#include <vmime/net/tls/TLSSecuredConnectionInfos.hpp>
#include <vmime/security/cert/certificateExpiredException.hpp>
#include <vmime/security/cert/certificateNotTrustedException.hpp>
#include <vmime/security/cert/certificateNotYetValidException.hpp>
#include <vmime/security/cert/certificateVerifier.hpp>
#include <vmime/security/cert/serverIdentityException.hpp>
#include <vmime/security/cert/unsupportedCertificateTypeException.hpp>

#include "GFModule.h"
#include "GFModuleTr.h"

namespace cert = vmime::security::cert;

namespace {

Q_GLOBAL_STATIC(QMutex, tls_mutex)

struct X509Deleter {
  void operator()(X509* x) const { X509_free(x); }
};
struct X509StackDeleter {
  void operator()(STACK_OF(X509) * s) const { sk_X509_pop_free(s, X509_free); }
};
struct X509StoreCtxDeleter {
  void operator()(X509_STORE_CTX* c) const { X509_STORE_CTX_free(c); }
};

using X509Ptr = std::unique_ptr<X509, X509Deleter>;
using X509StackPtr = std::unique_ptr<STACK_OF(X509), X509StackDeleter>;
using X509StoreCtxPtr = std::unique_ptr<X509_STORE_CTX, X509StoreCtxDeleter>;
using X509StorePtr = std::shared_ptr<X509_STORE>;

auto X509FromDer(const QByteArray& der) -> X509Ptr {
  if (der.isEmpty()) return nullptr;
  const auto* bytes = reinterpret_cast<const unsigned char*>(der.constData());
  return X509Ptr(d2i_X509(nullptr, &bytes, static_cast<long>(der.size())));
}

/// An OpenSSL copy of a certificate vmime handed us, made from its DER
/// encoding so that nothing here depends on vmime's private OpenSSL class.
auto X509FromVmime(const vmime::shared_ptr<cert::X509Certificate>& certificate)
    -> X509Ptr {
  if (!certificate) return nullptr;
  const auto der = certificate->getEncoded();
  return X509FromDer(QByteArray(reinterpret_cast<const char*>(der.data()),
                                static_cast<qsizetype>(der.size())));
}

auto BuildStore(const QList<QSslCertificate>& anchors) -> X509StorePtr {
  X509StorePtr store(X509_STORE_new(), X509_STORE_free);
  if (!store) return nullptr;

  int added = 0;
  for (const auto& anchor : anchors) {
    auto x509 = X509FromDer(anchor.toDer());
    // X509_STORE_add_cert takes its own reference; ours is released here.
    if (x509 && X509_STORE_add_cert(store.get(), x509.get()) == 1) ++added;
  }
  // A duplicate in the system list leaves an entry on the error queue that
  // would otherwise be blamed on the next, unrelated, OpenSSL call.
  ERR_clear_error();

  FLOG_DEBUG("loaded %1 root certificates for mail TLS", added);
  return store;
}

/// Set when a test replaced the system roots; see SetTrustAnchorsForTesting.
auto TestAnchors() -> X509StorePtr& {
  static X509StorePtr store;
  return store;
}

/// The trust store, built once per process. Turning the system trust store
/// into OpenSSL certificates costs real time -- there are typically well over
/// a hundred -- and it cannot change while we are running. A populated
/// X509_STORE is safe to verify against from several threads at once.
auto RootStore() -> X509StorePtr {
  static X509StorePtr system;

  QMutexLocker locker(tls_mutex());
  if (TestAnchors()) return TestAnchors();
  if (system) return system;

  // Qt's system store is the only source that works on all three platforms:
  // the Windows and macOS stores have no file to read, and a bundled CA list
  // would make us responsible for distrust events we cannot react to quickly.
  const auto system_certs = QSslConfiguration::systemCaCertificates();
  if (system_certs.isEmpty()) {
    LOG_ERROR("system certificate store is empty; mail TLS will fail closed");
  }
  system = BuildStore(system_certs);
  return system;
}

/// Lowercase hex SHA-256 of a certificate's DER encoding.
auto FingerprintOf(const vmime::shared_ptr<cert::X509Certificate>& certificate)
    -> QString {
  if (!certificate) return {};

  // vmime hands back the fingerprint ALREADY FORMATTED, as the ASCII text
  // "AB:CD:EF:..." rather than as the raw digest bytes
  // (X509Certificate_OpenSSL.cpp:571-592). Hex-encoding that a second time --
  // which is what this used to do -- produced a string twice the right length
  // that matched nothing and meant nothing, so no pin could ever apply and
  // the fingerprint shown to the user was not the certificate's.
  const auto digest =
      certificate->getFingerprint(cert::X509Certificate::DIGEST_SHA256);
  QByteArray bytes;
  for (const auto byte : digest) bytes.append(static_cast<char>(byte));
  return QString::fromLatin1(bytes).remove(':').trimmed().toLower();
}

/// Whether @p leaf is valid for @p host, by OpenSSL's RFC 6125 matcher: an IP
/// address must match an IP SAN, a name must match a DNS SAN exactly or by a
/// whole-label wildcard, and the subject CN is consulted only when the
/// certificate carries no DNS SAN at all.
auto NamesHost(X509* leaf, const std::string& host) -> bool {
  if (leaf == nullptr || host.empty()) return false;
  const int ip = X509_check_ip_asc(leaf, host.c_str(), 0);
  if (ip != -2) return ip == 1;
  return X509_check_host(leaf, host.data(), host.size(),
                         X509_CHECK_FLAG_NO_PARTIAL_WILDCARDS, nullptr) == 1;
}

/**
 * @brief Run OpenSSL's chain verification of @p leaf against @p store.
 *
 * Every link is checked by signature, not by comparing issuer and subject
 * names, and the reference identity is checked with the same matcher a
 * browser would use. vmime's own verifier did neither: it accepted a leaf
 * whose issuer NAME matched a real certificate in the chain whatever key had
 * signed it, and matched host names by an unanchored suffix comparison.
 *
 * @param partial accept a chain that ends at any certificate in @p store
 *   rather than only at a self-signed root; used for a pinned leaf, which is
 *   its own trust anchor
 * @return an X509_V_ERR_* code, X509_V_OK when the chain verified
 */
auto VerifyAgainst(X509_STORE* store, X509* leaf, STACK_OF(X509) * untrusted,
                   const std::string& host, bool partial) -> int {
  X509StoreCtxPtr ctx(X509_STORE_CTX_new());
  if (!ctx || X509_STORE_CTX_init(ctx.get(), store, leaf, untrusted) != 1) {
    ERR_clear_error();
    return X509_V_ERR_UNSPECIFIED;
  }

  // Purpose and trust settings of a TLS client checking a server.
  X509_STORE_CTX_set_default(ctx.get(), "ssl_server");

  auto* param = X509_STORE_CTX_get0_param(ctx.get());
  if (partial) X509_VERIFY_PARAM_set_flags(param, X509_V_FLAG_PARTIAL_CHAIN);

  // The reference identity is the name the user typed, never one derived
  // from the connection; an IP literal is matched as an address.
  X509_VERIFY_PARAM_set_hostflags(param, X509_CHECK_FLAG_NO_PARTIAL_WILDCARDS);
  if (X509_VERIFY_PARAM_set1_ip_asc(param, host.c_str()) != 1) {
    ERR_clear_error();
    if (X509_VERIFY_PARAM_set1_host(param, host.data(), host.size()) != 1) {
      ERR_clear_error();
      return X509_V_ERR_HOSTNAME_MISMATCH;
    }
  }

  const int ok = X509_verify_cert(ctx.get());
  const int error = X509_STORE_CTX_get_error(ctx.get());
  ERR_clear_error();
  if (ok == 1) return X509_V_OK;
  return error == X509_V_OK ? X509_V_ERR_UNSPECIFIED : error;
}

/// Raise the vmime exception the error classifier (EMailNetError.cpp) maps
/// to the right message for @p error. Anything that is not about dates or the
/// host name is "not trusted", which is the one case a pin can answer.
[[noreturn]] void ThrowFor(
    int error, const vmime::shared_ptr<cert::X509Certificate>& leaf) {
  switch (error) {
    case X509_V_ERR_CERT_HAS_EXPIRED: {
      cert::certificateExpiredException ex;
      ex.setCertificate(leaf);
      throw ex;
    }
    case X509_V_ERR_CERT_NOT_YET_VALID: {
      cert::certificateNotYetValidException ex;
      ex.setCertificate(leaf);
      throw ex;
    }
    case X509_V_ERR_HOSTNAME_MISMATCH:
    case X509_V_ERR_IP_ADDRESS_MISMATCH: {
      cert::serverIdentityException ex;
      ex.setCertificate(leaf);
      throw ex;
    }
    default: {
      cert::certificateNotTrustedException ex;
      ex.setCertificate(leaf);
      throw ex;
    }
  }
}

/**
 * @brief The application's verifier: OpenSSL's chain verification, plus a
 * memory of what was offered, plus the user's pin.
 *
 * It replaces vmime's defaultCertificateVerifier outright rather than
 * extending it. That class checked each link of the chain by comparing names,
 * not signatures, so a leaf signed by anyone, carrying a real intermediate's
 * name as its issuer and sent along with that real intermediate, verified --
 * a complete man in the middle for every IMAP and SMTP password. Its host
 * name check was an unanchored suffix match that also consulted the CN when
 * SANs were present. Here the chain is built and every signature checked by
 * X509_verify_cert, and the name by X509_check_host.
 *
 * A pin is an explicit override for one leaf, typically a self-signed or
 * privately-issued certificate that no system root vouches for. It does NOT
 * relax anything else: the pinned leaf becomes its own trust anchor and goes
 * through the same verification, so a pinned certificate that has expired,
 * is not yet valid, or names another host still fails. That is what keeps a
 * pin from becoming "ignore TLS errors".
 *
 * Covered by EMailNetTest: a CA-issued chain is accepted, a forged leaf with
 * a copied issuer name, a look-alike or wrong host name and an expired leaf
 * are refused, an untrusted chain with no pin is refused, a wrong pin does
 * not rescue it, the right one is accepted, and a pin does not excuse a
 * wrong host name.
 */
class RememberingVerifier : public cert::certificateVerifier {
 public:
  /// @param pin lowercase hex SHA-256 of the one certificate this transport
  ///   trusts beyond the system roots, or empty for "system roots only".
  /// @param seen where to record what this connection was offered. Owned by
  ///   the caller and shared with it, so what is recorded belongs to THIS
  ///   connection and cannot be overwritten by another one.
  RememberingVerifier(QString pin, EMailTlsSetup::SeenCertificatePtr seen)
      : pin_(std::move(pin)), seen_(std::move(seen)) {}

  void verify(const vmime::shared_ptr<cert::certificateChain>& chain,
              const vmime::string& hostname) override {
    if (!chain || chain->getCount() == 0) {
      throw cert::certificateNotTrustedException();
    }

    const auto type = chain->getAt(0)->getType();
    auto leaf = vmime::dynamicCast<cert::X509Certificate>(chain->getAt(0));
    if (type != "X.509" || !leaf) {
      throw cert::unsupportedCertificateTypeException(type);
    }

    auto leaf_x509 = X509FromVmime(leaf);
    if (!leaf_x509) throw cert::unsupportedCertificateTypeException(type);

    remember(leaf, leaf_x509.get(), hostname);

    // An empty reference identity would switch the host check off.
    if (hostname.empty()) ThrowFor(X509_V_ERR_HOSTNAME_MISMATCH, leaf);

    // The pinned path: the leaf the user chose to trust is its own anchor.
    if (!pin_.isEmpty() && FingerprintOf(leaf) == pin_) {
      X509StorePtr pinned(X509_STORE_new(), X509_STORE_free);
      if (!pinned || X509_STORE_add_cert(pinned.get(), leaf_x509.get()) != 1) {
        ERR_clear_error();
        ThrowFor(X509_V_ERR_UNSPECIFIED, leaf);
      }
      const int error =
          VerifyAgainst(pinned.get(), leaf_x509.get(), nullptr, hostname, true);
      if (error != X509_V_OK) ThrowFor(error, leaf);
      return;
    }

    // Everything after the leaf is only a hint for building the path: none
    // of it is trusted for being sent, and each link is checked by signature.
    X509StackPtr untrusted(sk_X509_new_null());
    if (!untrusted) ThrowFor(X509_V_ERR_UNSPECIFIED, leaf);
    for (size_t i = 1; i < chain->getCount(); ++i) {
      auto x509 = X509FromVmime(
          vmime::dynamicCast<cert::X509Certificate>(chain->getAt(i)));
      if (x509 && sk_X509_push(untrusted.get(), x509.get()) > 0) {
        static_cast<void>(x509.release());
      }
    }

    const auto store = RootStore();
    if (!store) ThrowFor(X509_V_ERR_UNSPECIFIED, leaf);

    const int error = VerifyAgainst(store.get(), leaf_x509.get(),
                                    untrusted.get(), hostname, false);
    if (error != X509_V_OK) ThrowFor(error, leaf);
  }

 private:
  QString pin_;

  void remember(const vmime::shared_ptr<cert::X509Certificate>& leaf,
                X509* leaf_x509, const vmime::string& hostname) {
    if (!seen_) return;

    // The issuer alone is a poor basis for a decision: for an interception
    // certificate it is whatever the attacker's CA calls itself, and it says
    // nothing about WHICH host the certificate claims to be. So whether the
    // certificate is valid for the host being connected to is recorded
    // alongside, along with the validity window.
    const auto issuer =
        QString::fromStdString(leaf->getIssuerString()).trimmed();
    const auto host = QString::fromStdString(hostname);
    const bool names_host = NamesHost(leaf_x509, hostname);

    const auto format = [](const vmime::datetime& d) {
      return QDate(d.getYear(), d.getMonth(), d.getDay()).toString(Qt::ISODate);
    };

    QStringList lines;
    lines << GTrC::tr("Issued by: %1").arg(issuer);
    lines << (names_host ? GTrC::tr("Valid for: %1").arg(host)
                         : GTrC::tr("NOT valid for %1: it names a different "
                                    "host")
                               .arg(host));
    lines << GTrC::tr("Valid from %1 to %2")
                 .arg(format(leaf->getActivationDate()))
                 .arg(format(leaf->getExpirationDate()));

    seen_->fingerprint = FingerprintOf(leaf);
    seen_->summary = lines.join('\n');
  }

  EMailTlsSetup::SeenCertificatePtr seen_;
};

}  // namespace

namespace EMailTlsSetup {

auto ProtocolName(bool imap, MailTlsMode mode) -> QString {
  // Implicit TLS is a different vmime protocol; STARTTLS is the plain protocol
  // plus a property. kNONE is the plain protocol with that property off, and
  // is only ever reached for a loopback host.
  if (mode == MailTlsMode::kIMPLICIT) return imap ? "imaps" : "smtps";
  return imap ? "imap" : "smtp";
}

auto Apply(const vmime::shared_ptr<vmime::net::session>& session,
           const vmime::shared_ptr<vmime::net::service>& service,
           const QString& prefix, const MailTransportConfig& config, bool imap)
    -> SeenCertificatePtr {
  auto seen = std::make_shared<SeenCertificate>();
  if (!session || !service) return seen;

  auto& properties = session->getProperties();

  // The second load-bearing line of this file, and for a long time a missing
  // one. vmime treats SMTP authentication as OPTIONAL and defaults
  // "options.need-authentication" to false (SMTPServiceInfos.cpp:58). With it
  // false, SMTPConnection::connect() sets m_authenticated = true and returns
  // WITHOUT SENDING ANY AUTH COMMAND at all -- so every password verified,
  // every password was accepted, and mail was submitted unauthenticated.
  //
  // IMAP has no such property and authenticates unconditionally, which is why
  // this is asked for only on the SMTP side.
  //
  // IMAP logs in with its own LOGIN command instead of SASL, which every
  // server speaks unless it forbids cleartext logins outright. vmime would
  // try SASL first and stop there, failing servers that announce no AUTH=
  // mechanism at all.
  if (imap) {
    properties.setProperty(QString("%1.options.sasl").arg(prefix).toStdString(),
                           false);
  }

  if (!imap && !config.username.isEmpty()) {
    properties.setProperty(
        QString("%1.options.need-authentication").arg(prefix).toStdString(),
        true);
  }

  const auto tls_key = QString("%1.connection.tls").arg(prefix).toStdString();
  const auto required_key =
      QString("%1.connection.tls.required").arg(prefix).toStdString();

  if (config.tls == MailTlsMode::kNONE) {
    // Only ever reached for loopback; the caller has already refused this for
    // any other host.
    properties.setProperty(tls_key, false);
    properties.setProperty(required_key, false);
    // vmime refuses IMAP LOGIN on an unsecured link unless this is set. The
    // loopback rule above is the gate here, and SecureAuthenticator checks it
    // again before handing out the password.
    if (imap) {
      properties.setProperty(
          QString("%1.auth.allow-plaintext").arg(prefix).toStdString(), true);
    }
    return seen;
  }

  properties.setProperty(tls_key, true);

  // The load-bearing line of this whole file. vmime defaults this to false,
  // and with it false a server that refuses STARTTLS gets a cleartext session
  // that then carries the password. Setting it makes that failure fatal.
  properties.setProperty(required_key, true);

  service->setCertificateVerifier(
      vmime::make_shared<RememberingVerifier>(config.pinned_cert_sha256, seen));
  return seen;
}

void SetTrustAnchorsForTesting(const QList<QSslCertificate>& anchors) {
  auto store = anchors.isEmpty() ? nullptr : BuildStore(anchors);
  QMutexLocker locker(tls_mutex());
  TestAnchors() = std::move(store);
}

auto IsSecured(const vmime::shared_ptr<vmime::net::service>& service) -> bool {
  if (!service) return false;

  auto infos = service->getConnectionInfos();
  if (!infos) return false;

  // vmime says "this link is encrypted" by the concrete type of the infos
  // object rather than with a flag, so this is the only honest way to ask.
  return vmime::dynamicCast<const vmime::net::tls::TLSSecuredConnectionInfos>(
             infos) != nullptr;
}

SecureAuthenticator::SecureAuthenticator(QString username,
                                         EMailSecretPtr password,
                                         bool allow_cleartext)
    : username_(std::move(username)),
      password_(std::move(password)),
      allow_cleartext_(allow_cleartext) {}

auto SecureAuthenticator::getUsername() const -> vmime::string {
  return username_.toStdString();
}

auto SecureAuthenticator::getPassword() const -> vmime::string {
  if (!allow_cleartext_) {
    auto service = getService().lock();
    if (!IsSecured(service)) {
      LOG_ERROR("refusing to send mail password over an unencrypted link");
      throw vmime::exceptions::authentication_error(
          "refusing to authenticate over an unencrypted connection");
    }
  }
  // A copy vmime owns and goes on to copy again while encoding AUTH.
  // Neither is ours to erase; see EMailSecret.
  return password_ ? password_->StdStringCopy() : std::string();
}

auto SecureAuthenticator::getAcceptableMechanisms(
    const std::vector<vmime::shared_ptr<vmime::security::sasl::SASLMechanism>>&
        available,
    const vmime::shared_ptr<
        vmime::security::sasl::SASLMechanism>& /*suggested*/) const
    -> std::vector<vmime::shared_ptr<vmime::security::sasl::SASLMechanism>> {
  // SASL is used for SMTP only (IMAP keeps its LOGIN command), and SMTP never
  // authenticates over a cleartext link, loopback included. vmime used to
  // refuse that itself; its SASL path does not, so offer nothing to pick.
  std::vector<vmime::shared_ptr<vmime::security::sasl::SASLMechanism>> result;
  if (!IsSecured(getService().lock())) return result;

  // PLAIN first: one round trip, and the one RFC 4954 servers are sure to
  // have. LOGIN after it for the servers that offer nothing else.
  for (const auto* name : {"PLAIN", "LOGIN"}) {
    for (const auto& mech : available) {
      if (mech && mech->getName() == name) result.push_back(mech);
    }
  }
  return result;
}

}  // namespace EMailTlsSetup
