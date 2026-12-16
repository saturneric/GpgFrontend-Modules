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

#include "EMailAccountModel.h"

#include <QCoreApplication>
#include <QHostAddress>
#include <QJsonArray>
#include <algorithm>

#include "EMailHelper.h"

namespace {

constexpr auto kTlsImplicit = "implicit";
constexpr auto kTlsStartTls = "starttls";
constexpr auto kTlsNone = "none";

}  // namespace

auto MailTlsModeToString(MailTlsMode mode) -> QString {
  switch (mode) {
    case MailTlsMode::kIMPLICIT:
      return kTlsImplicit;
    case MailTlsMode::kSTARTTLS:
      return kTlsStartTls;
    case MailTlsMode::kNONE:
      return kTlsNone;
  }
  return kTlsImplicit;
}

auto MailTlsModeFromString(const QString& s) -> MailTlsMode {
  const auto v = s.trimmed().toLower();
  if (v == kTlsStartTls) return MailTlsMode::kSTARTTLS;
  if (v == kTlsNone) return MailTlsMode::kNONE;

  // Anything unrecognised reads as the safest mode rather than the nearest
  // one. A typo, a truncated file or a value from a newer build must not be
  // able to quietly downgrade a connection.
  return MailTlsMode::kIMPLICIT;
}

auto MailHostAllowsCleartext(const QString& host) -> bool {
  const auto h = host.trimmed().toLower();
  if (h.isEmpty()) return false;
  if (h == "localhost" || h == "localhost.localdomain") return true;

  // Judged as an address rather than by string prefix: "127.0.0.1.example.com"
  // is a remote host that merely looks local, and matching on text would hand
  // it a cleartext session.
  QHostAddress address(h);
  if (address.isNull()) return false;
  return address.isLoopback();
}

auto MailDefaultPort(bool imap, MailTlsMode mode) -> quint16 {
  switch (mode) {
    case MailTlsMode::kIMPLICIT:
      return imap ? 993 : 465;
    case MailTlsMode::kSTARTTLS:
      return imap ? 143 : 587;
    case MailTlsMode::kNONE:
      return imap ? 143 : 25;
  }
  return 0;
}

auto MailAllowedPageSizes() -> QList<int> { return {25, 50, 100, 200}; }

auto MailClampPageSize(int requested) -> int {
  const auto allowed = MailAllowedPageSizes();
  if (allowed.contains(requested)) return requested;

  // Snap down rather than to the nearest: a value between two steps is more
  // likely a guess than a demand, and the cheaper page is the safer answer.
  int best = allowed.first();
  for (const auto size : allowed) {
    if (size <= requested) best = size;
  }
  return best;
}

auto MailTransportConfig::ToJson() const -> QJsonObject {
  return QJsonObject{
      {"enabled", enabled},
      {"host", host},
      {"tls", MailTlsModeToString(tls)},
      {"username", username},
      {"pinned_cert_sha256", pinned_cert_sha256},
  };
}

auto MailTransportConfig::FromJson(const QJsonObject& json)
    -> MailTransportConfig {
  MailTransportConfig config;
  config.enabled = json.value("enabled").toBool();
  config.host = json.value("host").toString().trimmed();
  config.tls = MailTlsModeFromString(json.value("tls").toString());
  config.username = json.value("username").toString();
  config.pinned_cert_sha256 =
      json.value("pinned_cert_sha256").toString().toLower();

  // A port is deliberately neither written nor read back: it is policy, not
  // configuration. An account stored by an earlier build may still carry one,
  // and ignoring it here is what retires the override.

  // A stored cleartext mode is re-checked against the host rather than
  // trusted. The file may predate the policy, or have been edited by hand;
  // either way a remote host must not come back cleartext.
  if (config.tls == MailTlsMode::kNONE &&
      !MailHostAllowsCleartext(config.host)) {
    config.tls = MailTlsMode::kIMPLICIT;
  }

  return config;
}

auto MailAccountConfig::Label() const -> QString {
  if (!display_name.trimmed().isEmpty() && !address.trimmed().isEmpty()) {
    return QString("%1 <%2>").arg(display_name.trimmed(), address.trimmed());
  }
  if (!address.trimmed().isEmpty()) return address.trimmed();
  if (!display_name.trimmed().isEmpty()) return display_name.trimmed();
  return {};
}

auto MailAccountConfig::ShownName() const -> QString {
  if (const auto name = display_name.trimmed(); !name.isEmpty()) return name;
  if (const auto mail = address.trimmed(); !mail.isEmpty()) return mail;
  return imap.host;
}

auto MailAccountConfig::ShownAddress() const -> QString {
  const auto mail = address.trimmed();
  return mail == ShownName() ? QString() : mail;
}

auto MailAccountConfig::OwnsAddress(const QString& mail) const -> bool {
  const auto wanted = mail.trimmed();
  if (wanted.isEmpty()) return false;
  if (address.trimmed().compare(wanted, Qt::CaseInsensitive) == 0) return true;
  return std::any_of(aliases.begin(), aliases.end(), [&](const auto& alias) {
    return alias.address.trimmed().compare(wanted, Qt::CaseInsensitive) == 0;
  });
}

auto MailAccountConfig::IsUsable() const -> bool {
  if (!enabled) return false;
  if (address.trimmed().isEmpty()) return false;
  if (!imap.enabled && !smtp.enabled) return false;
  if (imap.enabled && imap.host.isEmpty()) return false;
  if (smtp.enabled && smtp.host.isEmpty()) return false;
  return true;
}

auto MailAccountConfig::ToJson() const -> QJsonObject {
  // No password and no secret of any kind: the credential lives in the
  // credential store under `id`, and this object is what gets written to
  // ordinary settings, logged, and exported.
  return QJsonObject{
      {"id", id},
      {"enabled", enabled},
      {"display_name", display_name},
      {"address", address},
      {"reply_to", reply_to},
      {"default_key_fpr", default_key_fpr},
      {"aliases",
       [this]() {
         QJsonArray list;
         for (const auto& alias : aliases) list.append(alias.ToJson());
         return list;
       }()},
      {"encrypt_to_self", encrypt_to_self},
      {"imap", imap.ToJson()},
      {"smtp", smtp.ToJson()},
      {"sent_folder_override", sent_folder_override},
  };
}

auto MailAccountConfig::FromJson(const QJsonObject& json) -> MailAccountConfig {
  MailAccountConfig config;
  config.id = json.value("id").toString();
  // Absent in lists written before accounts could be disabled, and every one
  // of those accounts was in use.
  config.enabled = json.value("enabled").toBool(true);
  config.display_name = json.value("display_name").toString();
  config.address = json.value("address").toString().trimmed();
  config.reply_to = json.value("reply_to").toString().trimmed();
  config.default_key_fpr = json.value("default_key_fpr").toString();
  // Both absent in lists written before aliases and Encrypt to self.
  QList<MailAlias> aliases;
  for (const auto& entry : json.value("aliases").toArray()) {
    aliases.append(MailAlias::FromJson(entry.toObject()));
  }
  config.aliases = MailCleanAliases(aliases, config.address);
  config.encrypt_to_self = json.value("encrypt_to_self").toBool(false);
  config.imap = MailTransportConfig::FromJson(json.value("imap").toObject());
  config.smtp = MailTransportConfig::FromJson(json.value("smtp").toObject());
  config.sent_folder_override =
      json.value("sent_folder_override").toString().trimmed();
  return config;
}

auto MailAlias::ToJson() const -> QJsonObject {
  return QJsonObject{
      {"address", address},
      {"display_name", display_name},
      {"default_key_fpr", default_key_fpr},
  };
}

auto MailAlias::FromJson(const QJsonObject& json) -> MailAlias {
  MailAlias alias;
  alias.address = json.value("address").toString().trimmed();
  alias.display_name = json.value("display_name").toString().trimmed();
  alias.default_key_fpr = json.value("default_key_fpr").toString().trimmed();
  return alias;
}

auto MailSignerForSender(const QList<MailAccountConfig>& accounts,
                         const QString& from_address) -> QString {
  const auto from = from_address.trimmed();
  if (from.isEmpty()) return {};
  for (const auto& account : accounts) {
    if (!account.enabled) continue;
    if (account.address.trimmed().compare(from, Qt::CaseInsensitive) != 0) {
      continue;
    }
    return account.default_key_fpr;
  }
  return {};
}

auto MailCleanAliases(const QList<MailAlias>& aliases, const QString& primary)
    -> QList<MailAlias> {
  QList<MailAlias> out;
  QStringList seen{primary.trimmed().toLower()};
  for (auto alias : aliases) {
    alias.address = alias.address.trimmed();
    alias.display_name = alias.display_name.trimmed();
    alias.default_key_fpr = alias.default_key_fpr.trimmed();
    // A bare address only; the name has its own field.
    if (alias.address.isEmpty() ||
        AddressOfUid(alias.address) != alias.address.toLower()) {
      continue;
    }
    const auto key = alias.address.toLower();
    if (seen.contains(key)) continue;
    seen.append(key);
    out.append(alias);
  }
  return out;
}

namespace {

/// A key spec reduced to what identifies the key: no `!`, no spaces, upper.
auto NormalizedSpec(const QString& spec) -> QString {
  QString out;
  for (const auto c : spec) {
    if (!c.isSpace() && c != u'!') out.append(c.toUpper());
  }
  return out;
}

/// Whether two specs are the same string, as far as a key spec goes. Whether
/// a key ID and a fingerprint name the same key is the key database's to say.
auto SameSpec(const QString& a, const QString& b) -> bool {
  if (a.trimmed().isEmpty() || b.trimmed().isEmpty()) return false;
  return NormalizedSpec(a) == NormalizedSpec(b);
}

auto SameKeyId(const QString& a, const QString& b) -> bool {
  return !a.isEmpty() && a.compare(b, Qt::CaseInsensitive) == 0;
}

auto KeyOf(const MailKeyring& keyring, const QString& spec)
    -> std::optional<MailKeyFacts> {
  if (!keyring.key_of || spec.trimmed().isEmpty()) return std::nullopt;
  return keyring.key_of(spec);
}

auto KeysFor(const MailKeyring& keyring, const QString& email)
    -> QList<MailKeyFacts> {
  if (!keyring.keys_for || email.isEmpty()) return {};
  return keyring.keys_for(email);
}

/// A key still bound to the address it was found by, and not unusable.
auto BoundAndLive(const MailKeyFacts& key) -> bool {
  return !key.uid_revoked && key.usability < kMAIL_KEY_EXPIRED;
}

/// Whether the key with primary @p key_id has a live user ID for @p email.
auto CarriesAddress(const MailKeyring& keyring, const QString& key_id,
                    const QString& email) -> bool {
  const auto keys = KeysFor(keyring, email);
  return std::any_of(keys.begin(), keys.end(), [&](const auto& key) {
    return !key.uid_revoked && SameKeyId(key.key_id, key_id);
  });
}

/// The address's only key that can sign here, or nothing when there are none
/// or several: which of several the person signs with is not a guess to make.
auto OnlySigningKeyFor(const MailKeyring& keyring, const QString& email)
    -> std::optional<MailKeyFacts> {
  std::optional<MailKeyFacts> found;
  for (const auto& key : KeysFor(keyring, email)) {
    if (!BoundAndLive(key) || !key.sign_usable || !key.has_secret) continue;
    if (found.has_value()) return std::nullopt;
    found = key;
  }
  return found;
}

/// As OnlySigningKeyFor, for a key that can encrypt and be read here.
auto OnlyEncryptingKeyFor(const MailKeyring& keyring, const QString& email)
    -> std::optional<MailKeyFacts> {
  std::optional<MailKeyFacts> found;
  for (const auto& key : KeysFor(keyring, email)) {
    if (!BoundAndLive(key) || !key.can_encrypt || !key.has_secret) continue;
    if (found.has_value()) return std::nullopt;
    found = key;
  }
  return found;
}

void SetKey(MailIdentity& identity, const QString& spec,
            const QString& key_id) {
  identity.key = spec;
  identity.key_id = key_id;
  identity.key_state = MailKeyState::kOK;
  identity.unusable_key.clear();
  identity.problem = MailKeyProblem::kNONE;
}

/**
 * The identity's key, by the first rule that answers:
 *  1. its own chosen key, which is used or reported, never replaced;
 *  2. an alias or key address without one: the account's key, if it carries
 *     this address;
 *  3. the address's only key that can sign here;
 *  4. an alias: the account's key;
 *  5. none.
 */
void ResolveKey(MailIdentity& identity, const QString& chosen,
                const MailIdentity* account_identity,
                const MailKeyring& keyring) {
  if (!chosen.trimmed().isEmpty()) {
    const auto problem = MailSigningKeyProblem(keyring, chosen);
    if (problem == MailKeyProblem::kNONE) {
      const auto facts = KeyOf(keyring, chosen);
      SetKey(identity, chosen.trimmed(), facts ? facts->key_id : QString());
    } else {
      identity.key.clear();
      identity.key_id.clear();
      identity.key_state = MailKeyState::kUNUSABLE;
      identity.unusable_key = chosen.trimmed();
      identity.problem = problem;
    }
    return;
  }

  const bool account_key_ok = account_identity != nullptr &&
                              account_identity->key_state == MailKeyState::kOK;

  if (account_key_ok && identity.source != MailIdentity::Source::kPRIMARY &&
      CarriesAddress(keyring, account_identity->key_id, identity.address)) {
    SetKey(identity, account_identity->key, account_identity->key_id);
    return;
  }

  if (const auto only = OnlySigningKeyFor(keyring, identity.address)) {
    SetKey(identity, only->fingerprint, only->key_id);
    return;
  }

  if (account_key_ok && identity.source == MailIdentity::Source::kALIAS) {
    SetKey(identity, account_identity->key, account_identity->key_id);
    return;
  }

  identity.key_state = MailKeyState::kNONE;
}

auto SourceRank(MailIdentity::Source source) -> int {
  return static_cast<int>(source);
}

/// "Name <address>" from a UID, its comment left out.
auto IdentityOfUid(const QString& uid) -> std::optional<MailIdentity> {
  const auto email = AddressOfUid(uid);
  if (email.isEmpty()) return std::nullopt;
  MailIdentity identity;
  identity.source = MailIdentity::Source::kTYPED;
  identity.address = email;
  QString name;
  QString unused;
  if (ParseEmailString(uid, name, unused)) {
    // A key's UID may carry a comment, which is no part of a name.
    if (const auto paren = name.indexOf(u'('); paren >= 0) {
      name = name.left(paren).trimmed();
    }
    if (!name.contains(u'@')) identity.display_name = name;
  }
  return identity;
}

/// The default account's own address, else the first account's.
auto DefaultIdentity(const QList<MailIdentity>& identities,
                     const QString& default_id) -> std::optional<MailIdentity> {
  for (const auto& identity : identities) {
    if (identity.source == MailIdentity::Source::kPRIMARY &&
        identity.account_id == default_id) {
      return identity;
    }
  }
  for (const auto& identity : identities) {
    if (identity.source == MailIdentity::Source::kPRIMARY) return identity;
  }
  return std::nullopt;
}

/// Of the identities @p belongs picks, the one preferred: its own key
/// exactly first, then own address over alias over key address, then the
/// earlier, which puts the default account first.
auto Preferred(const QList<MailIdentity>& identities,
               const std::function<bool(const MailIdentity&)>& belongs,
               const std::function<bool(const MailIdentity&)>& exact)
    -> std::optional<MailIdentity> {
  std::optional<MailIdentity> best;
  int best_rank = 0;
  for (const auto& identity : identities) {
    if (!belongs(identity)) continue;
    const int rank =
        (exact && exact(identity) ? 0 : 10) + SourceRank(identity.source);
    if (!best.has_value() || rank < best_rank) {
      best = identity;
      best_rank = rank;
    }
  }
  return best;
}

}  // namespace

auto MailIdentity::Label() const -> QString {
  const auto name = display_name.trimmed();
  return name.isEmpty() ? address : QString("%1 <%2>").arg(name, address);
}

auto MailSigningKeyProblem(const MailKeyring& keyring, const QString& spec)
    -> MailKeyProblem {
  const auto facts = KeyOf(keyring, spec);
  if (!facts.has_value()) return MailKeyProblem::kNOT_HERE;
  if (facts->usability == kMAIL_KEY_REVOKED) return MailKeyProblem::kREVOKED;
  if (facts->usability == kMAIL_KEY_EXPIRED) return MailKeyProblem::kEXPIRED;
  if (facts->usability == kMAIL_KEY_DISABLED) return MailKeyProblem::kDISABLED;
  if (!facts->has_secret) return MailKeyProblem::kNO_SECRET;
  if (!facts->sign_usable) return MailKeyProblem::kCANNOT_SIGN;
  return MailKeyProblem::kNONE;
}

auto MailKeyProblemText(MailKeyProblem problem) -> QString {
  switch (problem) {
    case MailKeyProblem::kNONE:
      return {};
    case MailKeyProblem::kNOT_HERE:
      return QCoreApplication::translate("EMailModule",
                                         "not in this key database");
    case MailKeyProblem::kEXPIRED:
      return QCoreApplication::translate("EMailModule", "expired");
    case MailKeyProblem::kREVOKED:
      return QCoreApplication::translate("EMailModule", "revoked");
    case MailKeyProblem::kDISABLED:
      return QCoreApplication::translate("EMailModule", "disabled");
    case MailKeyProblem::kCANNOT_SIGN:
      return QCoreApplication::translate("EMailModule", "cannot sign");
    case MailKeyProblem::kNO_SECRET:
      return QCoreApplication::translate("EMailModule", "no secret key");
  }
  return {};
}

auto MailIdentities(const QList<MailAccountConfig>& accounts,
                    const QString& default_id, const MailKeyring& keyring)
    -> QList<MailIdentity> {
  // The default account first; the rest keep their order.
  QList<const MailAccountConfig*> ordered;
  for (const auto& account : accounts) {
    if (!account.enabled || account.address.trimmed().isEmpty()) continue;
    if (account.id == default_id) {
      ordered.prepend(&account);
    } else {
      ordered.append(&account);
    }
  }

  // Every address an account or alias claims, so the addresses found on a
  // key never repeat one.
  QStringList claimed;
  for (const auto* account : ordered) {
    claimed.append(account->address.trimmed().toLower());
    for (const auto& alias : account->aliases) {
      claimed.append(alias.address.trimmed().toLower());
    }
  }

  QList<MailIdentity> out;
  QStringList taken;
  const auto add = [&](MailIdentity identity) {
    const auto key = identity.address.toLower();
    if (key.isEmpty() || taken.contains(key)) return;
    taken.append(key);
    out.append(std::move(identity));
  };

  for (const auto* account : ordered) {
    MailIdentity primary;
    primary.account_id = account->id;
    primary.address = account->address.trimmed();
    primary.display_name = account->display_name.trimmed();
    primary.source = MailIdentity::Source::kPRIMARY;
    primary.encrypt_to_self = account->encrypt_to_self;
    ResolveKey(primary, account->default_key_fpr, nullptr, keyring);
    add(primary);

    for (const auto& alias : account->aliases) {
      MailIdentity identity;
      identity.account_id = account->id;
      identity.address = alias.address.trimmed();
      identity.display_name = alias.display_name.isEmpty()
                                  ? primary.display_name
                                  : alias.display_name;
      identity.source = MailIdentity::Source::kALIAS;
      identity.encrypt_to_self = account->encrypt_to_self;
      ResolveKey(identity, alias.default_key_fpr, &primary, keyring);
      add(identity);
    }

    if (primary.key_state != MailKeyState::kOK) continue;
    for (const auto& address : keyring.secret_addresses) {
      const auto email = address.trimmed().toLower();
      if (email.isEmpty() || claimed.contains(email)) continue;
      if (!CarriesAddress(keyring, primary.key_id, email)) continue;
      MailIdentity identity;
      identity.account_id = account->id;
      identity.address = email;
      identity.display_name = primary.display_name;
      identity.source = MailIdentity::Source::kKEY_UID;
      identity.encrypt_to_self = account->encrypt_to_self;
      ResolveKey(identity, {}, &primary, keyring);
      add(identity);
    }
  }
  return out;
}

auto MailTabIdentity(const QList<MailIdentity>& identities, const QString& from,
                     const QString& origin_id, const QString& default_id,
                     const MailKeyring& keyring)
    -> std::optional<MailIdentity> {
  if (!from.trimmed().isEmpty()) {
    const auto email = AddressOfUid(from);
    if (email.isEmpty()) return std::nullopt;

    // The origin account's, when two accounts claim the same address.
    std::optional<MailIdentity> match;
    for (const auto& identity : identities) {
      if (identity.address.compare(email, Qt::CaseInsensitive) != 0) continue;
      if (!match.has_value() || identity.account_id == origin_id) {
        match = identity;
      }
    }
    if (match.has_value()) return match;

    auto typed = IdentityOfUid(from.contains(u'<') ? from : email);
    if (!typed.has_value()) return std::nullopt;
    ResolveKey(*typed, {}, nullptr, keyring);
    return typed;
  }

  if (!origin_id.isEmpty()) {
    for (const auto& identity : identities) {
      if (identity.source == MailIdentity::Source::kPRIMARY &&
          identity.account_id == origin_id) {
        return identity;
      }
    }
  }
  return DefaultIdentity(identities, default_id);
}

auto MailKeyBelongsTo(const MailIdentity& identity, const QString& key,
                      const MailKeyring& keyring) -> bool {
  if (key.trimmed().isEmpty()) return false;
  if (SameSpec(identity.key, key) || SameSpec(identity.unusable_key, key)) {
    return true;
  }

  const auto facts = KeyOf(keyring, key);
  if (!facts.has_value()) return false;
  if (SameKeyId(identity.key_id, facts->key_id)) return true;

  // Any key of mine carrying the address. Someone else's public key that
  // merely claims it is not mine.
  const auto keys = KeysFor(keyring, identity.address);
  return std::any_of(keys.begin(), keys.end(), [&](const auto& candidate) {
    return candidate.has_secret && !candidate.uid_revoked &&
           SameKeyId(candidate.key_id, facts->key_id);
  });
}

auto MailGuessEnvelope(const QList<MailIdentity>& identities,
                       const QString& default_id, const QString& current_from,
                       bool has_recipients, const QString& signer,
                       const QStringList& encrypt_keys,
                       const MailKeyring& keyring) -> MailGuessedEnvelope {
  MailGuessedEnvelope out;
  const auto signer_facts = KeyOf(keyring, signer);

  if (!current_from.trimmed().isEmpty()) {
    // Given: kept as it is, and only read to know whose keys are whose.
    out.sender =
        MailTabIdentity(identities, current_from, {}, default_id, keyring);
  } else if (!signer.trimmed().isEmpty()) {
    out.sender = Preferred(
        identities,
        [&](const auto& identity) {
          return MailKeyBelongsTo(identity, signer, keyring);
        },
        [&](const auto& identity) {
          return SameSpec(identity.key, signer) ||
                 (signer_facts.has_value() &&
                  SameKeyId(identity.key_id, signer_facts->key_id));
        });
    if (!out.sender.has_value() && signer_facts.has_value()) {
      out.sender = IdentityOfUid(signer_facts->uid);
    }
  } else if (!identities.isEmpty()) {
    out.sender = Preferred(
        identities,
        [&](const auto& identity) {
          return std::any_of(encrypt_keys.begin(), encrypt_keys.end(),
                             [&](const auto& key) {
                               return MailKeyBelongsTo(identity, key, keyring);
                             });
        },
        {});
    if (!out.sender.has_value()) {
      out.sender = DefaultIdentity(identities, default_id);
    }
  } else {
    // No accounts: the one key among the recipients that is the user's own
    // and can sign, which is what a sender has.
    std::optional<MailIdentity> own;
    for (const auto& key : encrypt_keys) {
      const auto facts = KeyOf(keyring, key);
      if (!facts.has_value() || !facts->has_secret || !facts->sign_usable) {
        continue;
      }
      auto identity = IdentityOfUid(facts->uid);
      if (!identity.has_value()) continue;
      if (own.has_value() &&
          own->address.compare(identity->address, Qt::CaseInsensitive) != 0) {
        own.reset();
        break;
      }
      own = identity;
    }
    out.sender = own;
  }

  if (current_from.trimmed().isEmpty() && out.sender.has_value()) {
    out.from = out.sender->Label();
  }

  if (has_recipients || encrypt_keys.isEmpty()) return out;

  // Every identity of the sending account is the user's: a key of an alias,
  // or of another address on the account's key, is never an addressee.
  const auto is_own = [&](const QString& key) {
    if (!out.sender.has_value()) return false;
    if (MailKeyBelongsTo(*out.sender, key, keyring)) return true;
    const auto& account = out.sender->account_id;
    if (account.isEmpty()) return false;
    return std::any_of(identities.cbegin(), identities.cend(),
                       [&](const MailIdentity& identity) {
                         return identity.account_id == account &&
                                MailKeyBelongsTo(identity, key, keyring);
                       });
  };

  QStringList seen;
  int own_keys = 0;
  for (const auto& key : encrypt_keys) {
    const auto facts = KeyOf(keyring, key);
    if (!facts.has_value()) continue;
    const bool is_signer = signer_facts.has_value() &&
                           SameKeyId(signer_facts->key_id, facts->key_id);
    if (is_signer || is_own(key)) {
      ++own_keys;
      continue;
    }
    const auto recipient = IdentityOfUid(facts->uid);
    if (!recipient.has_value()) continue;
    if (seen.contains(recipient->address)) continue;
    seen.append(recipient->address);
    out.to.append(recipient->Label());
  }

  // Encrypted only to the sender's own keys: a note to self.
  if (out.to.isEmpty() && own_keys > 0 && seen.isEmpty() &&
      out.sender.has_value()) {
    out.to.append(out.sender->Label());
  }
  return out;
}

namespace {

/// MailSelfEncryptKey() for the identity's own address and key alone.
auto SelfEncryptKeyOf(const MailIdentity& identity, const MailKeyring& keyring)
    -> MailSelfKey {
  if (identity.key_state == MailKeyState::kUNUSABLE) {
    return {{}, identity.problem};
  }
  if (identity.key_state == MailKeyState::kOK) {
    const auto facts = KeyOf(keyring, identity.key);
    if (facts.has_value() && facts->can_encrypt && facts->has_secret &&
        facts->usability < kMAIL_KEY_EXPIRED) {
      return {facts->key_id, MailKeyProblem::kNONE};
    }
  }
  if (const auto only = OnlyEncryptingKeyFor(keyring, identity.address)) {
    return {only->key_id, MailKeyProblem::kNONE};
  }
  return {{}, MailKeyProblem::kNOT_HERE};
}

}  // namespace

auto MailSelfEncryptKey(const MailIdentity& identity,
                        const QList<MailIdentity>& identities,
                        const MailKeyring& keyring) -> MailSelfKey {
  const auto own = SelfEncryptKeyOf(identity, keyring);
  if (!own.key_id.isEmpty() || own.problem != MailKeyProblem::kNOT_HERE ||
      (identity.source != MailIdentity::Source::kALIAS &&
       identity.source != MailIdentity::Source::kKEY_UID)) {
    return own;
  }
  // An alias signing with a key that cannot encrypt, or on no key at all,
  // is still the account's: the account's own key reads its copy.
  const auto primary = std::find_if(
      identities.cbegin(), identities.cend(), [&](const MailIdentity& other) {
        return other.source == MailIdentity::Source::kPRIMARY &&
               other.account_id == identity.account_id;
      });
  if (primary == identities.cend()) return own;
  const auto account = SelfEncryptKeyOf(*primary, keyring);
  return account.key_id.isEmpty() ? own : account;
}

auto MailReplyOwnAddresses(const QList<MailIdentity>& identities,
                           const QStringList& own_fprs,
                           const MailKeyring& keyring) -> MailReplyAddresses {
  MailReplyAddresses out;
  for (const auto& identity : identities) {
    const bool reads = std::any_of(
        own_fprs.cbegin(), own_fprs.cend(), [&](const QString& fpr) {
          return MailKeyBelongsTo(identity, fpr, keyring);
        });
    (reads ? out.reading : out.others).append(identity.Label());
  }
  return out;
}

auto MailCheckEnvelope(const QString& from, const QStringList& recipients,
                       const QString& signer, const QStringList& encrypt_keys,
                       const std::optional<MailIdentity>& sender,
                       const MailKeyring& keyring, const QString& self_key)
    -> MailEnvelopeCheck {
  MailEnvelopeCheck out;

  // Fingerprints of the keys each address can be read with.
  const auto live_keys_of = [&](const QString& address) {
    QStringList fprs;
    for (const auto& key : KeysFor(keyring, address)) {
      if (!key.uid_revoked) fprs.append(key.fingerprint.toUpper());
    }
    return fprs;
  };

  const auto from_address = AddressOfUid(from);
  if (!from_address.isEmpty() && !signer.trimmed().isEmpty()) {
    // A signer this database does not know fails to sign at all; that says
    // enough on its own.
    if (const auto facts = KeyOf(keyring, signer)) {
      out.signer_not_from =
          !live_keys_of(from_address).contains(facts->fingerprint.toUpper());
    }
  }

  if (encrypt_keys.isEmpty()) return out;

  QList<MailKeyFacts> chosen;
  QStringList chosen_fprs;
  for (const auto& key : encrypt_keys) {
    const auto facts = KeyOf(keyring, key);
    if (!facts.has_value()) continue;
    const auto fpr = facts->fingerprint.toUpper();
    if (chosen_fprs.contains(fpr)) continue;
    chosen_fprs.append(fpr);
    chosen.append(*facts);
  }

  QStringList addressed_fprs;
  QStringList seen;
  for (const auto& entry : recipients) {
    const auto address = AddressOfUid(entry);
    if (address.isEmpty() || seen.contains(address)) continue;
    seen.append(address);
    const auto fprs = live_keys_of(address);
    addressed_fprs += fprs;
    const bool readable = std::any_of(
        fprs.cbegin(), fprs.cend(),
        [&](const QString& fpr) { return chosen_fprs.contains(fpr); });
    if (!readable) out.unreadable.append(entry.trimmed());
  }

  const auto self =
      self_key.isEmpty() ? std::nullopt : KeyOf(keyring, self_key);
  for (const auto& facts : chosen) {
    if (addressed_fprs.contains(facts.fingerprint.toUpper())) continue;
    if (sender.has_value() &&
        MailKeyBelongsTo(*sender, facts.fingerprint, keyring)) {
      continue;
    }
    if (self.has_value() && self->fingerprint == facts.fingerprint) continue;
    out.unaddressed.append(facts);
  }
  return out;
}

auto MailCheckIdentity(const MailIdentity& identity,
                       const QList<MailIdentity>& identities,
                       const MailKeyring& keyring, const QDateTime& now)
    -> MailIdentityHealth {
  MailIdentityHealth out;
  if (identity.key_state == MailKeyState::kOK) {
    if (const auto facts = KeyOf(keyring, identity.key);
        facts.has_value() && facts->expires_at > 0) {
      const auto expires = QDateTime::fromSecsSinceEpoch(facts->expires_at);
      if (expires > now &&
          now.secsTo(expires) <= kMailKeyExpiryWarningDays * 24 * 60 * 60) {
        out.expires_soon = expires;
      }
    }
  }
  // An unusable key is reported as such already; this is about a sender who
  // can sign but would not be able to read their own copy.
  if (identity.encrypt_to_self &&
      identity.key_state != MailKeyState::kUNUSABLE) {
    out.self_unreadable =
        MailSelfEncryptKey(identity, identities, keyring).key_id.isEmpty();
  }
  return out;
}
