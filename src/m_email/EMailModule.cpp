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

#include "EMailModule.h"

#include <GFSDKBuildInfo.h>
#include <GFSDKLog.h>

#include "EMailAccountSettingsPage.h"
#include "EMailAccountStore.h"
#include "EMailMailboxCache.h"
#include "EMailMailboxTask.h"
#include "EMailMailboxView.h"
#include "EMailSecret.h"
#include "EMailSendDialog.h"
#include "GFModuleIdentity.h"
#include "GFSDKHostCommands.hpp"

// qt
#include <QApplication>
#include <QCoreApplication>
#include <QCryptographicHash>
#include <QFileDialog>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QMainWindow>
#include <QMenu>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSaveFile>
#include <QStandardPaths>
#include <QString>
#include <QTextDocument>
#include <QThread>

#include "EMailPageView.h"

// vmime
// The test target defines this on the command line; the module build does
// not, so it is set here and guarded rather than assumed either way.
#ifndef VMIME_STATIC
#define VMIME_STATIC
#endif
#include <algorithm>
#include <functional>
#include <vmime/vmime.hpp>

// vmime extend
#include <vmime/contentTypeField.hpp>

#include "GFModule.h"
#include "GFSDKHostCommands.hpp"

//
#include "EMailBasicGpgOpera.h"
#include "EMailHelper.h"
#include "EMailOutgoing.h"
#include "EMailVerificationPayload.h"
#include "GFModuleTr.h"

using namespace Qt::StringLiterals;

auto EMailLoadSenders(int channel) -> EMailSenders {
  // Read when asked: an operation runs on its own channel, which need not be
  // the key database a tab was opened in.
  EMailSenders senders;
  senders.default_id = EMailAccountStore::DefaultAccount().id;
  senders.keyring = LiveKeyring(channel);
  senders.identities = MailIdentities(EMailAccountStore::Load(),
                                      senders.default_id, senders.keyring);
  return senders;
}

namespace {

// Build one Info Board card object (title/status/fields) in the JSON shape the
// UI's decode_info_board_cards() expects. Empty values are dropped so the card
// stays compact, matching how the native operations render.
auto MakeCardJson(const QString& title, const QString& status,
                  const QList<QPair<QString, QString>>& fields) -> QJsonObject {
  QList<EMailCardField> card_fields;
  for (const auto& f : fields) card_fields.append({f.first, f.second});
  return MakeEMailCardJson(title, status, card_fields);
}

// Structured E-Mail header card from parsed metadata.
auto BuildEMailHeaderCard(const EMailMetaData& m) -> QJsonObject {
  return MakeCardJson(
      QApplication::translate("EMailModule", "E-Mail"), "neutral",
      {{QApplication::translate("EMailModule", "From"), m.from},
       {QApplication::translate("EMailModule", "To"), m.to.join("; ")},
       {QApplication::translate("EMailModule", "Subject"), m.subject},
       {QApplication::translate("EMailModule", "CC"), m.cc.join("; ")},
       {QApplication::translate("EMailModule", "BCC"), m.bcc_header.join("; ")},
       {QApplication::translate("EMailModule", "Date"),
        m.datetime.isValid() ? QLocale().toString(m.datetime) : QString()}});
}

// Structured OpenPGP/MIME metadata card from parsed metadata.
auto BuildOpenPGPMetaCard(const EMailMetaData& m) -> QJsonObject {
  return MakeCardJson(
      QApplication::translate("EMailModule", "OpenPGP"), "neutral",
      // Two different things, kept apart on purpose: the first is a digest we
      // computed over the bytes the signature covers, the second is only what
      // the message declares about the signature's hash algorithm.
      {{QApplication::translate("EMailModule",
                                "Digest of Signed MIME Entity (SHA-256)"),
        m.signed_entity_digest},
       {QApplication::translate("EMailModule",
                                "Declared Signature Hash (micalg)"),
        m.micalg}});
}

// Build "Encryption Recipient" cards from the selected recipient keys. The
// encrypt result itself does not carry recipient identities for every engine
// (GnuPG reports none), but the module always knows which keys it encrypted to,
// so resolve each to its primary UID here -- mirroring the native operation's
// recipient card.
// The address a key stands for, as "Name <email>".
auto AddressOfKey(int channel, const QString& key_id) -> QString {
  const auto uid = gf::sdk::PrimaryUid(GFModuleSdkContext(), channel, key_id);
  return uid.has_value() ? uid->Address() : QString();
}

// A message after the keys have had their say about its envelope.
struct KeyedEnvelope {
  QByteArray eml;                             ///< the bytes to operate on
  vmime::shared_ptr<vmime::message> message;  ///< parsed from eml
  std::optional<MailIdentity> sender;
  bool filled = false;  ///< From or To was written
};

// Fills an empty From and an empty To from the keys the operation uses, and
// gives a message that names a sender a Message-ID, before anything is signed
// or encrypted: the protected headers then say what the outer ones say, and an
// identity cannot be given to a message once it is sealed.
//
// Only an empty field is written, and only with an answer that is clear; the
// rules are MailGuessEnvelope's. The new bytes are parsed again, because the
// operations slice the message by byte offset.
auto FillEnvelopeFromKeys(const EMailSenders& senders, const QByteArray& eml,
                          const vmime::shared_ptr<vmime::message>& message,
                          const QString& sign_key,
                          const QStringList& encrypt_keys) -> KeyedEnvelope {
  KeyedEnvelope out{eml, message, std::nullopt, false};

  EMailMetaData before;
  if (GetEMLMetaData(out.message, before) != 0) return out;

  const auto guess =
      MailGuessEnvelope(senders.identities, senders.default_id, before.from,
                        !before.to.isEmpty() || !before.cc.isEmpty(), sign_key,
                        encrypt_keys, senders.keyring);
  out.sender = guess.sender;

  const auto from_address =
      AddressOfUid(guess.from.isEmpty() ? before.from : guess.from);
  const auto rewritten = MailFillEmptyEnvelope(
      eml, guess.from, guess.to,
      from_address.isEmpty() ? QString() : MailGenerateMessageId(from_address));
  if (rewritten == eml) return out;

  vmime::shared_ptr<vmime::message> reparsed;
  if (!CheckIfEMLMessage(rewritten, reparsed)) {
    LOG_WARN("the envelope filled from the keys did not parse; left as it was");
    return out;
  }
  EMailMetaData after;
  if (GetEMLMetaData(reparsed, after) != 0) return out;

  out.eml = rewritten;
  out.message = reparsed;
  out.filled = after.from != before.from || after.to != before.to;
  return out;
}

// Text typed straight into the raw source, and handed to an operation without
// going through the message view first, is not a message yet. It becomes one
// as the view would make it, the whole text as the body and an empty envelope,
// which FillEnvelopeFromKeys() then fills from the keys: From, To and the
// Message-ID, protected inside like any other message's. A message is taken as
// it is.
auto MessageOfDocument(const QByteArray& body_data, QByteArray& eml,
                       vmime::shared_ptr<vmime::message>& message) -> bool {
  eml = body_data;
  if (CheckIfEMLMessage(eml, message)) return true;
  if (BuildPlainTextEML(EMailMetaData{}, body_data, eml) != kSUCCESS) {
    return false;
  }
  return CheckIfEMLMessage(eml, message);
}

// Encrypt to self: when the sender's account asks for it, the sender's own key
// joins the recipients, so the sent copy and the draft stay readable. Nothing
// is added when a recipient key is the sender's already, and a sender whose
// key cannot be used here gets none: the card says why.
auto AddSelfKey(const EMailSenders& senders,
                const std::optional<MailIdentity>& sender,
                QStringList& encrypt_keys) -> QJsonArray {
  if (!sender.has_value() || !sender->encrypt_to_self) return {};
  for (const auto& key : encrypt_keys) {
    if (MailKeyBelongsTo(*sender, key, senders.keyring)) return {};
  }

  const auto address_label = QApplication::translate("EMailModule", "Address");
  const auto self =
      MailSelfEncryptKey(*sender, senders.identities, senders.keyring);
  if (!self.key_id.isEmpty()) {
    encrypt_keys.append(self.key_id);
    return {MakeCardJson(
        QApplication::translate("EMailModule", "Also encrypted to your key"),
        "ok",
        {{address_label, sender->address},
         {QApplication::translate("EMailModule", "Key ID"), self.key_id}})};
  }

  const auto reason =
      sender->key_state == MailKeyState::kUNUSABLE
          ? QApplication::translate("EMailModule", "key not usable: %1")
                .arg(MailKeyProblemText(self.problem))
          : QApplication::translate("EMailModule",
                                    "no key of yours for it can encrypt here");
  return {MakeCardJson(
      QApplication::translate("EMailModule", "Not encrypted to your own key"),
      "warn",
      {{address_label, sender->address},
       {QApplication::translate("EMailModule", "Reason"), reason}})};
}

// What the keys of an operation still say about the envelope once they have
// filled what they could: a signer that is not From, an addressee who cannot
// read the message, a key for nobody addressed. One card, only when there is
// something to say; it stops nothing.
auto EnvelopeCheckCards(const EMailSenders& senders,
                        const std::optional<MailIdentity>& sender,
                        const EMailMetaData& meta_data, const QString& sign_key,
                        const QStringList& encrypt_keys) -> QJsonArray {
  // The key Encrypt to self added is the sender's, whoever it names.
  QString self_key;
  if (sender.has_value() && sender->encrypt_to_self) {
    self_key =
        MailSelfEncryptKey(*sender, senders.identities, senders.keyring).key_id;
  }
  const auto check =
      MailCheckEnvelope(meta_data.from, meta_data.to + meta_data.cc, sign_key,
                        encrypt_keys, sender, senders.keyring, self_key);
  if (check.IsEmpty()) return {};

  QList<QPair<QString, QString>> fields;
  if (check.signer_not_from) {
    fields.append(
        {QApplication::translate("EMailModule", "Signing Key"),
         QApplication::translate("EMailModule",
                                 "It has no user ID for the From address %1")
             .arg(AddressOfUid(meta_data.from))});
  }
  if (!check.unreadable.isEmpty()) {
    fields.append({QApplication::translate("EMailModule", "Cannot Read It"),
                   check.unreadable.join(", ")});
  }
  if (!check.unaddressed.isEmpty()) {
    QStringList keys;
    for (const auto& facts : check.unaddressed) {
      keys.append(facts.uid.isEmpty()
                      ? facts.key_id
                      : QString("%1 (%2)").arg(facts.uid, facts.key_id));
    }
    // Not "not addressed": a blind recipient is, but Bcc never reaches the
    // bytes an operation reads, so the card says only what it can know.
    fields.append({QApplication::translate("EMailModule", "Not in To or Cc"),
                   keys.join(", ")});
    fields.append(
        {QApplication::translate("EMailModule", "Note"),
         QApplication::translate(
             "EMailModule",
             "Every reader can see the key IDs a message is encrypted to.")});
  }
  return {MakeCardJson(QApplication::translate("EMailModule", "Worth Checking"),
                       "warn", fields)};
}

// The same check for a message: its envelope is read from the bytes the
// operation used.
auto EnvelopeCheckCards(const EMailSenders& senders, const KeyedEnvelope& keyed,
                        const QString& sign_key,
                        const QStringList& encrypt_keys) -> QJsonArray {
  EMailMetaData meta_data;
  auto message = keyed.message;
  if (GetEMLMetaData(message, meta_data) != 0) return {};
  return EnvelopeCheckCards(senders, keyed.sender, meta_data, sign_key,
                            encrypt_keys);
}

// The cards that come before the crypto ones for a composed message: the
// envelope when the keys filled it in, the recipients, encrypt to self, and
// what is worth checking.
auto ComposedCards(const KeyedEnvelope& keyed, const QJsonArray& recipients,
                   const QJsonArray& self_cards, const QJsonArray& check_cards)
    -> QJsonArray {
  QJsonArray cards;
  if (keyed.filled) {
    EMailMetaData meta_data;
    auto message = keyed.message;
    if (GetEMLMetaData(message, meta_data) == 0) {
      cards.append(BuildEMailHeaderCard(meta_data));
    }
  }
  for (const auto& card : recipients) cards.append(card);
  for (const auto& card : self_cards) cards.append(card);
  for (const auto& card : check_cards) cards.append(card);
  return cards;
}

auto BuildRecipientCards(int channel, const QStringList& encrypt_keys)
    -> QJsonArray {
  QJsonArray cards;
  for (const auto& key_id : encrypt_keys) {
    if (key_id.isEmpty()) continue;

    const auto recipient = AddressOfKey(channel, key_id);

    cards.append(MakeCardJson(
        QApplication::translate("EMailModule", "Encryption Recipient"), "ok",
        {{QApplication::translate("EMailModule", "Recipient"), recipient},
         {QApplication::translate("EMailModule", "Key ID"), key_id}}));
  }
  return cards;
}

// The metadata cards for a message that was read rather than composed.
auto BuildReadMetaCards(const EMailMetaData& m, bool with_openpgp)
    -> QJsonArray {
  QJsonArray cards{BuildEMailHeaderCard(m)};
  if (with_openpgp) cards.append(BuildOpenPGPMetaCard(m));
  // The board renders a limited number of cards, so only spend one on
  // attachments when there is something to list.
  if (!m.attachments.isEmpty()) cards.append(BuildAttachmentCard(m));
  return cards;
}

// Concatenate two crypto card JSON arrays (as returned by GFAnalyse*Result)
// into one, for combined operations like Encrypt+Sign and Decrypt+Verify.
auto MergeCardArrays(const QString& a, const QString& b) -> QString {
  QJsonArray merged;
  for (const auto& s : {a, b}) {
    if (s.isEmpty()) continue;
    const auto doc = QJsonDocument::fromJson(s.toUtf8());
    if (doc.isArray()) {
      for (const auto& v : doc.array()) merged.append(v);
    }
  }
  return QString::fromUtf8(
      QJsonDocument(merged).toJson(QJsonDocument::Compact));
}

// Assemble the `result_cards` payload the UI decodes: the module's own metadata
// cards followed by the crypto-analysis cards produced by the SDK (which reuses
// the same converter the native operations use). `crypto_cards_json` is the
// JSON array string returned via the GFAnalyse*Result `cards` out-param.
/// The envelope, as the first section of a Markdown report.
auto EnvelopeMarkdown(const EMailMetaData& meta_data) -> QString {
  QString email_info;
  email_info.append("# E-Mail Information\n\n");
  email_info.append(QString("- %1: %2\n")
                        .arg(QApplication::translate("EMailModule", "From"))
                        .arg(meta_data.from));
  email_info.append(QString("- %1: %2\n")
                        .arg(QApplication::translate("EMailModule", "To"))
                        .arg(meta_data.to.join("; ")));
  email_info.append(QString("- %1: %2\n")
                        .arg(QApplication::translate("EMailModule", "Subject"))
                        .arg(meta_data.subject));
  email_info.append(QString("- %1: %2\n")
                        .arg(QApplication::translate("EMailModule", "CC"))
                        .arg(meta_data.cc.join("; ")));
  email_info.append(QString("- %1: %2\n")
                        .arg(QApplication::translate("EMailModule", "BCC"))
                        .arg(meta_data.bcc_header.join("; ")));
  email_info.append(QString("- %1: %2\n")
                        .arg(QApplication::translate("EMailModule", "Date"))
                        .arg(QLocale().toString(meta_data.datetime)));

  email_info.append("\n");
  return email_info;
}

/// What the engine's per-key details on the board are about. Said by the
/// caller: it used to be guessed by looking for "Decrypt" in the translated
/// operation name, so "Decrypt and Verify" titled its SIGNERS "RECIPIENT", and
/// a translation that worded things differently guessed differently again.
enum class EMailDetailsKind : uint8_t { kDETAILS, kRECIPIENT, kSIGNER };

auto BuildResultCardsParam(
    const QString& operation, const QJsonArray& meta_cards,
    const QString& crypto_cards_json, const QByteArray& info_json = {},
    const QString& description = {},
    EMailDetailsKind details_kind = EMailDetailsKind::kDETAILS) -> QString {
  QJsonArray cards = meta_cards;
  if (!crypto_cards_json.isEmpty()) {
    const auto doc = QJsonDocument::fromJson(crypto_cards_json.toUtf8());
    if (doc.isArray()) {
      for (const auto& v : doc.array()) cards.append(v);
    }
  }

  QJsonObject obj{{"operation", operation}};

  // The structured analysis, if the caller had one. Without it the Info Board
  // has no description to show and falls back to "<operation> failed. See the
  // details for more information." -- which is how a failed e-mail decrypt came
  // to say less than the same failure on plain text, where the native path
  // hands over exactly these fields.
  //
  // Read from the JSON rather than from the rendered report: the Info Board
  // never parses report text, and neither does this.
  if (!info_json.isEmpty()) {
    const auto info = QJsonDocument::fromJson(info_json).object();

    // "Decrypt E-Mail · GnuPG v2.4.7" -- the engine belongs in the heading,
    // because which engine produced a verdict is part of the verdict.
    const auto engine = info.value("engine").toString();
    if (!engine.isEmpty()) {
      obj["operation"] = QString("%1 · %2").arg(operation, engine);
    }

    const auto description = info.value("description").toString();
    if (!description.isEmpty()) obj.insert("description", description);

    const auto details = info.value("details").toArray();
    if (!details.isEmpty()) {
      // The same titles the native path uses, so one failure does not get two
      // different names depending on which door the user came in through.
      QString title = QApplication::translate("EMailModule", "DETAILS");
      if (details_kind == EMailDetailsKind::kRECIPIENT) {
        title = QApplication::translate("EMailModule", "RECIPIENT");
      } else if (details_kind == EMailDetailsKind::kSIGNER) {
        title = QApplication::translate("EMailModule", "SIGNER");
      }

      obj.insert("details_title", title);
      obj.insert("details_items", details);
    }
  }

  // The caller's own account of the outcome wins over the engine's. It is
  // written from the ONE aggregated verdict -- the same one the badge quotes --
  // so the board names the actual reason rather than telling the user to go and
  // find it in the details.
  if (!description.isEmpty()) obj["description"] = description;

  // A payload with neither cards nor a description has nothing the board could
  // render, so the caller falls back to the plain-text path.
  if (cards.isEmpty() && !obj.contains("description")) return {};

  obj.insert("cards", cards);
  return QString::fromUtf8(QJsonDocument(obj).toJson(QJsonDocument::Compact));
}

}  // namespace

/// Identifier of the settings page this module owns.
namespace {
auto OpenRawAsEMailDocument(const QByteArray& raw, const QString& title,
                            QObject* receiver,
                            std::function<void(qint64)> on_opened) -> bool;
auto OpenRawAsEMailTab(const QByteArray& raw, const QString& title) -> bool;
auto TitleForImported(const QByteArray& raw) -> QString;
}  // namespace

auto OnActivate() -> GFResult {
  LOG_INFO("email module registering");

  // The MIME code carries no SDK symbol of its own so it can be unit-tested
  // without a module host; this is what gives it a logger at runtime.
  SetMimeLogSink([](const QString& m) { MLogDebug(m); });
  // These cross thread boundaries as queued signal arguments, so Qt has to
  // know how to copy them before the first connection is made.
  qRegisterMetaType<MailAccountConfig>("MailAccountConfig");
  // Shared rather than copied: a queued connection copies its arguments, and
  // copying the pointer is not copying the password. See EMailSecret.
  qRegisterMetaType<EMailSecretPtr>("EMailSecretPtr");
  qRegisterMetaType<MailError>("MailError");
  qRegisterMetaType<EMailFolderInfo>("EMailFolderInfo");
  qRegisterMetaType<QList<EMailFolderInfo>>("QList<EMailFolderInfo>");
  qRegisterMetaType<EMailMessageSummary>("EMailMessageSummary");
  qRegisterMetaType<EMailMessagePage>("EMailMessagePage");
  qRegisterMetaType<EMailFolderValidators>("EMailFolderValidators");
  qRegisterMetaType<EMailFlag>("EMailFlag");
  qRegisterMetaType<EMailDraftSaved>("EMailDraftSaved");
  qRegisterMetaType<EMailDraftSaved::Replaced>("EMailDraftSaved::Replaced");
  qRegisterMetaType<EMailSearchQuery>("EMailSearchQuery");
  qRegisterMetaType<QList<quint64>>("QList<quint64>");
  qRegisterMetaType<EMailOutgoingMessage>("EMailOutgoingMessage");
  qRegisterMetaType<EMailSendReceipt>("EMailSendReceipt");
  // Crosses a thread boundary as a queued signal argument, so it has to be
  // known to the metatype system by name before the first one is emitted.
  qRegisterMetaType<MailSentSaveOutcome>("MailSentSaveOutcome");

  // vmime's platform handler is assigned lazily with no synchronisation, so
  // two worker threads racing their first connection could construct it twice.
  // Touching it once here, on the thread that loads the module, settles it
  // before any worker exists.
  vmime::platform::getHandler();

  // What the Mailbox keeps between runs goes to the host's durable cache,
  // encrypted with the profile.
  EMailMailboxCache::SetStore(
      {[](const QString& key) {
         return gf::sdk::CacheText(GFModuleSdkContext(), GF_STORE_DURABLE, key);
       },
       [](const QString& key, const QString& value) {
         gf::sdk::SetCacheText(GFModuleSdkContext(), GF_STORE_DURABLE, key,
                               value);
       },
       [](const QString& key) {
         gf::sdk::RemoveCache(GFModuleSdkContext(), GF_STORE_DURABLE, key);
       }});

  // The module's own widgets, which ui/main.lua mounts: the message view of
  // an e-mail document (one per tab; the Host owns the page, its document
  // and the raw source beside it), the mail accounts settings page, and the
  // Mailbox page. Presentation is untranslated: the Host
  // translates it when shown, after the module translators are installed.
  const bool editor = gf::ui::RegisterNativeWidgetFactory<EMailPageView>(
      "editor",
      {GTrC::Noop("E-Mail"), "", "eml",
       GTrC::Noop("E-Mail Message (*.eml);;All Files (*)"), ":/icons/email.png",
       0, 0},
      [](const QCborMap& /*args*/) { return new EMailPageView(); });
  const bool settings = gf::ui::RegisterNativeWidget<EMailAccountSettingsPage>(
      "settings",
      {GTrC::Noop("Mail Accounts"),
       GTrC::Noop("mail,email,imap,smtp,account,send"), "", "", "", 0, 0},
      [](const QCborMap& /*args*/) { return new EMailAccountSettingsPage(); });
  // The Mailbox: a page in the main window's tabs, one per profile.
  const bool mailbox = gf::ui::RegisterNativeWidget<EMailMailboxView>(
      "mailbox",
      {GTrC::Noop("Mailbox"), GTrC::Noop("mail,email,inbox,imap,read"), "", "",
       ":/icons/inbox.png", 0, 0},
      [](const QCborMap& /*args*/) { return new EMailMailboxView(); });

  return editor && settings && mailbox
             ? GFResult::Ok()
             : GFResult::Fail("the mail widgets were not registered");
}

auto OnUnload() -> void {
  LOG_INFO("email module unregistering");
  // A draft still being saved, or tidied after a send, is stopped here rather
  // than left on the wire while the application goes away.
  EMailMailboxTask::StopAll();
}

namespace {

/**
 * @brief Runs @p fn on the GUI thread and waits for it.
 *
 * Module event handlers do NOT run on the GUI thread -- they run on the
 * module task runner (see ModuleManager) -- and a QWidget may only be
 * created, shown or read from the thread that owns it. Every widget touch in
 * this file goes through here.
 *
 * Already-on-the-GUI-thread is handled rather than assumed away, because the
 * same helpers are called from inside blocks that have already hopped over.
 * A blocking queued connection to oneself is a deadlock, not a no-op.
 */
void RunOnGui(const std::function<void()>& fn) {
  auto* app = QCoreApplication::instance();
  if (app == nullptr || QThread::currentThread() == app->thread()) {
    fn();
    return;
  }
  QMetaObject::invokeMethod(app, fn, Qt::BlockingQueuedConnection);
}

// The preflight dialog: what the user should know before this message leaves.
//
// Shown only when there is something to say, and it never refuses the save --
// the decision is the user's, and a check that blocks gets worked around
// rather than read. Returns false when the user chooses not to write the file.
//
// The decision itself is CheckBeforeExport(), which parses and inspects the
// message and knows nothing about widgets. Only the asking lives here, and
// only that part goes to the GUI thread: parsing a message the user just
// composed is not work the GUI thread should be doing.
auto ConfirmExport(QWidget* parent, const EMailExportCheck& check, bool sending)
    -> bool {
  if (!check.needs_confirmation) return true;

  bool accepted = false;
  RunOnGui([&]() {
    QMessageBox box(parent);
    box.setIcon(QMessageBox::Warning);
    box.setWindowTitle(
        sending
            ? QApplication::translate("EMailModule", "Check before sending")
            : QApplication::translate("EMailModule", "Check before exporting"));
    box.setText(
        sending
            ? QApplication::translate("EMailModule",
                                      "Something about this message is worth "
                                      "checking before you send it.")
            : QApplication::translate("EMailModule",
                                      "Something about this message is worth "
                                      "checking before you save it."));
    box.setInformativeText(check.risks.join("\n\n"));
    if (!check.notes.isEmpty()) {
      box.setDetailedText(check.notes.join("\n\n"));
    }
    QAbstractButton* proceed =
        sending
            ? static_cast<QAbstractButton*>(box.addButton(
                  QApplication::translate("EMailModule", "Continue to Send"),
                  QMessageBox::AcceptRole))
            : box.addButton(QMessageBox::Save);
    box.addButton(QMessageBox::Cancel);
    box.setDefaultButton(QMessageBox::Cancel);

    box.exec();
    accepted = box.clickedButton() == proceed;
  });
  return accepted;
}

}  // namespace

auto EMailConfirmExport(QWidget* parent, const EMailExportCheck& check)
    -> bool {
  return ConfirmExport(parent, check, false);
}

auto EMailConfirmSend(QWidget* parent, const EMailExportCheck& check) -> bool {
  return ConfirmExport(parent, check, true);
}

namespace {

auto ErrorHelper(int ret, const QString& err) -> QString {
  // Plain sentences: the report shows this as the reason, word for word, and
  // nothing there renders markup.
  if (ret == -2) {
    return QApplication::translate(
               "EMailModule",
               "This message is not laid out the way an OpenPGP e-mail must "
               "be (RFC 3156), so it cannot be processed. %1")
        .arg(err)
        .trimmed();
  }
  return QApplication::translate(
             "EMailModule",
             "The e-mail operation could not be completed. %1 (code %2)")
      .arg(err)
      .arg(ret)
      .simplified();
}

/// Answers a step that failed before GnuPG could explain it: the document
/// unchanged, and the module's own account of why.
void AnswerModuleFailure(const GFEvent& event, const QString& unchanged,
                         int ret, const QString& error) {
  event.Answer().Ok({{"data", unchanged},
                     {"result_status", QString::number(-1)},
                     {"result", ErrorHelper(ret, error)}});
}

/// Answers a step GnuPG refused. The analysis cards travel with it: a failure
/// is the outcome that most needs explaining, not the one to explain least.
void AnswerGpgFailure(const GFEvent& event, const QString& unchanged,
                      int result_status, const QString& result_detail,
                      const QString& operation, const QString& result_cards,
                      const QByteArray& info_json,
                      EMailDetailsKind details_kind) {
  event.Answer().Ok(
      {{"data", unchanged},
       {"result_status", QString::number(result_status)},
       {"result", result_detail},
       {"result_cards", BuildResultCardsParam(operation, {}, result_cards,
                                              info_json, {}, details_kind)}});
}

}  // namespace

auto OnKeyDatabaseRefreshDone(const GFEvent& event) -> GFEventResult {
  // A verification that reported a missing key stops
  // being true once that key is imported; open messages
  // work their signatures out again rather than keeping
  // the stale verdict.
  EMailNotifyKeyringChanged();
  EMailMailboxNotifyKeyringChanged();
  return GFEventResult::Ok();
}

namespace {

/**
 * @brief Open @p raw as a new e-mail tab, exactly as a file would be.
 *
 * The only thing the IMAP side is allowed to do with what it fetched. Nothing
 * about the account, folder or UID comes with it, so an imported message is
 * indistinguishable from the same bytes opened from disk -- which is the whole
 * point of treating IMAP as a file picker.
 *
 * Must run on the GUI thread.
 */
auto OpenRawAsEMailDocument(const QByteArray& raw, const QString& title,
                            QObject* receiver,
                            std::function<void(qint64)> on_opened) -> bool {
  // Bytes, as a Blob: the Host records which line endings the message
  // arrived with, and a PGP/MIME signature covers the exact octets.
  const gf::cmd::host::DocumentOpen::Args args{
      u"email"_s,
      title,
      QString(),
      gf::cmd::MakeBlob(raw.constData(), static_cast<size_t>(raw.size())),
      false,
      false};
  if (!on_opened) {
    return Commands().Invoke<gf::cmd::host::DocumentOpen>(args).Ok();
  }
  return Commands()
      .Invoke<gf::cmd::host::DocumentOpen>(
          args, receiver,
          [on_opened = std::move(on_opened)](
              const gf::cmd::Outcome<gf::cmd::host::DocumentOpen::Result>& r) {
            on_opened(r.Ok() ? r.value.document_id : 0);
          })
      .Ok();
}

auto OpenRawAsEMailTab(const QByteArray& raw, const QString& title) -> bool {
  return OpenRawAsEMailDocument(raw, title, nullptr, {});
}

/// A tab title for an imported message: its subject, or a neutral fallback.
///
/// Sanitized, because this title also becomes the suggested file name when the
/// tab is saved, and the subject is written by whoever sent the message -- a
/// subject containing a path separator would otherwise produce a name that
/// resolves somewhere else entirely.
auto TitleForImported(const QByteArray& raw) -> QString {
  vmime::shared_ptr<vmime::message> parsed;
  if (CheckIfEMLMessage(raw, parsed)) {
    EMailMetaData meta;
    GetEMLMetaData(parsed, meta);
    const auto subject = meta.subject.trimmed();
    if (!subject.isEmpty()) return SuggestedEMailFileName(subject);
  }
  return "imported.eml";
}

}  // namespace

auto EMailOpenAsTab(const QByteArray& raw, QObject* receiver,
                    std::function<void(qint64)> on_opened) -> bool {
  return OpenRawAsEMailDocument(raw, TitleForImported(raw), receiver,
                                std::move(on_opened));
}

void EMailOpenMailboxPage() {
  Commands().Invoke<gf::cmd::host::ViewOpen>(
      {gf::cmd::ViewRef{QStringLiteral(GF_MODULE_ID ".mailbox")}});
}

void EMailFocusTab(qint64 document_id, QObject* receiver,
                   std::function<void(bool)> on_done) {
  const auto ticket = Commands().Invoke<gf::cmd::host::DocumentFocus>(
      {{document_id, 0, u"email"_s}}, receiver,
      [on_done](const gf::cmd::Outcome<gf::cmd::Unit>& r) { on_done(r.Ok()); });
  if (!ticket.Ok()) on_done(false);
}

namespace {

/// What the status board should make of a verification.
///
/// Derived from the ONE aggregated verdict, never from a second question put
/// to the engine: the board saying "success" while the badge beside it says
/// "bad signature" is the whole reason this path was unified.
auto ReportStatusFor(EMailBadgeState overall) -> int {
  switch (overall) {
    case EMailBadgeState::kSIGNED_GOOD:
      return 1;

    case EMailBadgeState::kSIGNED_BAD:
    case EMailBadgeState::kSIGNED_UNAUTHORIZED_KEY:
    case EMailBadgeState::kSIGNED_ERROR:
    case EMailBadgeState::kMALFORMED:
      return -1;

    case EMailBadgeState::kSIGNED_PARTIAL:
    case EMailBadgeState::kSIGNED_EXPIRED:
    case EMailBadgeState::kSIGNED_UNKNOWN_KEY:
    case EMailBadgeState::kSIGNED_MISMATCH:
    case EMailBadgeState::kSIGNED_UNVERIFIED:
    case EMailBadgeState::kNOT_PROTECTED:
    case EMailBadgeState::kENCRYPTED_ONLY:
      // Checked, with something worth saying about it. Not a failure: the
      // operation did what was asked, and the report says what it found.
      return 0;
  }
  return 0;
}

/// Why the verification came out the way it did, in one sentence.
///
/// The status board used to say only "completed with warnings -- please review
/// the details", which tells the user that something is wrong and makes them go
/// looking for what. Every outcome below has a specific, knowable cause, and
/// the board is where it belongs: it is the surface that announces the result.
///
/// Written from the aggregated verdict, the same one the badge and the
/// attachment list quote, so the card and the message surface cannot end up
/// describing the outcome differently.
auto ReportDescriptionFor(const EMailVerificationResult& result) -> QString {
  // Every string below is a literal at the translate() call, never routed
  // through a helper taking a const char*: lupdate reads the call site, and a
  // variable there makes it skip the string -- silently, and for the whole
  // file. See the notes on lupdate in the translation tooling.

  // Said wherever it applies, because it is the one cause that looks exactly
  // like a forgery and is not one -- and the one no amount of key importing
  // will fix.
  const auto rewritten =
      result.meta.signed_entity_non_canonical
          ? QApplication::translate(
                "EMailModule",
                " The bytes the signature covers were rewritten after it was "
                "made: their line endings are no longer CRLF. This is "
                "usually caused by a program that changed them while saving "
                "or copying the message. Checking the signature requires "
                "the original bytes.")
          : QString();

  switch (result.overall) {
    case EMailBadgeState::kSIGNED_GOOD:
      return QApplication::translate(
          "EMailModule",
          "The signature is valid, and the key that made it speaks for the "
          "address this message says it is from.");

    case EMailBadgeState::kSIGNED_PARTIAL:
      return QApplication::translate(
          "EMailModule",
          "The signatures that were checked are valid, but this message also "
          "carries parts no signature covers. Those parts could have been "
          "added or changed by anyone in the path, and the text shown may be "
          "one of them. See the Security tab for which parts are signed.");

    case EMailBadgeState::kSIGNED_MISMATCH:
      return QApplication::translate(
          "EMailModule",
          "The signature itself is valid, but the key that made it does not "
          "speak for the address this message says it is from. That is what a "
          "signature moved from another message looks like, so it is worth "
          "checking who the signer is before trusting the contents.");

    case EMailBadgeState::kSIGNED_UNKNOWN_KEY:
      return QApplication::translate(
          "EMailModule",
          "The key that made this signature is not in your keyring, so nothing "
          "here can say whether the signature is genuine. Import the sender's "
          "key and verify again.");

    case EMailBadgeState::kSIGNED_EXPIRED:
      return QApplication::translate(
          "EMailModule",
          "The signature was made with a key that has expired, or the "
          "signature itself has. It may still be genuine; what cannot be "
          "confirmed is that the key was valid at the time it was used.");

    case EMailBadgeState::kSIGNED_BAD:
      return QApplication::translate(
                 "EMailModule",
                 "The signature does not match the bytes it covers. Either the "
                 "message was changed after it was signed, or the signature "
                 "was not made for this message.") +
             rewritten;

    case EMailBadgeState::kSIGNED_UNAUTHORIZED_KEY:
      return QApplication::translate(
                 "EMailModule",
                 "The signature matches the bytes it covers, but it was made "
                 "with a key the sender's certificate does not authorize to "
                 "sign. It cannot be relied on as the sender's signature.") +
             rewritten;

    case EMailBadgeState::kSIGNED_ERROR:
      return QApplication::translate(
                 "EMailModule",
                 "The check could not be completed, so nothing is known about "
                 "this signature either way. This is not a statement that the "
                 "signature is bad.") +
             rewritten;

    case EMailBadgeState::kMALFORMED:
      return QApplication::translate(
          "EMailModule",
          "This message claims to carry an OpenPGP signature, but its "
          "structure does not hold up well enough to check one.");

    case EMailBadgeState::kENCRYPTED_ONLY:
      return QApplication::translate(
          "EMailModule",
          "The signatures in this message cover the encrypted data rather "
          "than the content you read. They confirm who encrypted the "
          "message, but say nothing about who wrote what is inside it.");

    case EMailBadgeState::kSIGNED_UNVERIFIED:
      if (!result.verdicts.isEmpty()) {
        return QApplication::translate(
            "EMailModule",
            "Not every signed part of this message was checked, so it cannot "
            "be called verified. A message with this many signatures is "
            "unusual.");
      }
      break;
    case EMailBadgeState::kNOT_PROTECTED:
      break;
  }

  return QApplication::translate(
      "EMailModule", "There was no signature in this message to check.");
}

auto DoVerifyEMLData(int channel, const QByteArray& data, const GFEvent& event,
                     QString& error_string, EMailVerificationResult& result,
                     const QString& shown_from = {}) -> int {
  auto ret = VerifyEMLMessage(channel, data, result, error_string, shown_from);
  if (ret != kSUCCESS) {
    event.Answer().Ok({{"result_status", QString::number(-1)},
                       {"result", ErrorHelper(ret, error_string)}});
    return ret;
  }
  return kSUCCESS;
}
}  // namespace

auto OnEditTabTypeEmailOpVerify(const GFEvent& event) -> GFEventResult {
  if (event.Str("channel").isEmpty())
    return GFEventResult::Bad("channel is empty");
  if (event.Str("data").isEmpty()) return GFEventResult::Bad("data is empty");

  auto channel = event.Str("channel").toInt();
  auto data = QByteArray::fromBase64(QString(event.Str("data")).toLatin1());

  QString error_string;
  EMailVerificationResult result;
  if (DoVerifyEMLData(channel, data, event, error_string, result) != kSUCCESS) {
    return GFEventResult::Deferred();
  }

  const auto& meta_data = result.meta;
  const auto result_status = ReportStatusFor(result.overall);

  QString email_info = EnvelopeMarkdown(meta_data);

  email_info.append("# OpenPGP Information\n\n");

  email_info.append(
      QString("- %1: %2\n")
          .arg(QApplication::translate(
              "EMailModule", "Digest of Signed MIME Entity (SHA-256)"))
          .arg(meta_data.signed_entity_digest));
  email_info.append(QString("- %1: %2\n")
                        .arg(QApplication::translate(
                            "EMailModule", "Declared Signature Hash (micalg)"))
                        .arg(meta_data.micalg));

  // Without this, a message whose line endings were rewritten after
  // signing reads exactly like a forged one, and the user has no way to
  // tell the difference or to know that importing a key cannot help.
  if (meta_data.signed_entity_non_canonical) {
    email_info.append(QString("- %1\n").arg(QApplication::translate(
        "EMailModule",
        "**Note**: the signed part is not in canonical form, "
        "because its line endings are not CRLF. Something rewrote "
        "this message after it was signed, which is usually a "
        "program that changed line endings while saving or "
        "copying it. A signature cannot verify against these "
        "bytes, and importing the sender's key will not change "
        "that.")));
  }

  email_info.append("\n");

  email_info.append("#" + result.report_detail + "\n");

  const auto result_cards_param = BuildResultCardsParam(
      QApplication::translate("EMailModule", "Verify E-Mail"),
      BuildReadMetaCards(meta_data, true), result.report_cards,
      result.report_info_json, ReportDescriptionFor(result),
      EMailDetailsKind::kSIGNER);

  // callback
  event.Answer().Ok({{"result_status", QString::number(result_status)},
                     {"result", email_info},
                     {"result_cards", result_cards_param},
                     {"verification", EncodeVerificationPayload(result)}});
  return GFEventResult::Deferred();
}

namespace {

auto DoDecryptEMLData(int channel, const QByteArray& data, const GFEvent& event,
                      int& result_status, QString& result_detail,
                      QString& result_cards, QByteArray& eml_data,
                      EMailMetaData& meta_data, QByteArray& decrypt_info_json,
                      QString* verify_capsule_id = nullptr,
                      uint32_t* engine_error = nullptr) -> int {
  uint32_t err;
  QString capsule_id;
  auto ret = DecryptEMLData(channel, data, meta_data, eml_data, err, capsule_id,
                            verify_capsule_id);
  if (engine_error != nullptr) *engine_error = err;

  if (ret == kFAILED || ret == kEML_FAILED) {
    AnswerModuleFailure(event, data, ret, QString::fromUtf8(eml_data));
    return ret;
  }

  // The Info variant, because the recipient cross-check needs the structured
  // recipients rather than the rendered report. The capsule is consumed by
  // whichever analyse call touches it, so everything has to come from this one.
  const auto analysis = gf::sdk::AnalyseResult(
      GFModuleSdkContext(), channel, GF_GPG_ANALYSE_DECRYPT, err, capsule_id);
  result_status = analysis.status;
  result_detail = analysis.report;
  result_cards = analysis.cards;
  decrypt_info_json = analysis.info_json.toUtf8();

  if (ret == kGPG_FAILED) {
    AnswerGpgFailure(event, data, result_status, result_detail,
                     QApplication::translate("EMailModule", "Decrypt E-Mail"),
                     result_cards, decrypt_info_json,
                     EMailDetailsKind::kRECIPIENT);
    return ret;
  }

  if (ret != kSUCCESS) {
    AnswerModuleFailure(event, data, ret, QString::fromUtf8(eml_data));
    return ret;
  }

  return 0;
}

}  // namespace

auto OnEditTabTypeEmailOpDecrypt(const GFEvent& event) -> GFEventResult {
  if (event.Str("channel").isEmpty())
    return GFEventResult::Bad("channel is empty");
  if (event.Str("data").isEmpty()) return GFEventResult::Bad("data is empty");

  auto channel = event.Str("channel").toInt();
  auto data = QByteArray::fromBase64(QString(event.Str("data")).toLatin1());

  QByteArray eml_data;
  int result_status = 0;
  QString result_detail;
  QString result_cards;
  EMailMetaData meta_data;
  QByteArray decrypt_info_json;
  if (DoDecryptEMLData(channel, data, event, result_status, result_detail,
                       result_cards, eml_data, meta_data,
                       decrypt_info_json) != kSUCCESS) {
    return GFEventResult::Deferred();
  }

  QString email_info = EnvelopeMarkdown(meta_data);

  email_info.append("# OpenPGP Information\n\n");
  email_info.append("#" + result_detail + "\n");

  auto decrypt_meta_cards = BuildReadMetaCards(meta_data, false);
  const auto recipient_card =
      BuildRecipientCheckCard(meta_data, decrypt_info_json);
  if (!recipient_card.isEmpty()) decrypt_meta_cards.append(recipient_card);

  const auto result_cards_param = BuildResultCardsParam(
      QApplication::translate("EMailModule", "Decrypt E-Mail"),
      decrypt_meta_cards, result_cards);

  // The plaintext under the envelope it arrived in: the bare entity has no
  // From, To or Subject, and a tab holding one reads as an unsent draft.
  event.Answer().Ok({{"data", DecryptedUnderEnvelope(data, eml_data)},
                     {"result_status", QString::number(result_status)},
                     {"result", email_info},
                     {"result_cards", result_cards_param}});
  return GFEventResult::Deferred();
}

namespace {

auto DoSignEMLData(int channel, const QString& sign_key,
                   vmime::shared_ptr<vmime::message>& message,
                   const QByteArray& body_data, const GFEvent& event,
                   int& result_status, QString& result_detail,
                   QString& result_cards, QByteArray& eml_data) -> int {
  EMailMetaData meta_data;
  auto ret = GetEMLMetaData(message, meta_data);

  if (ret != 0) {
    event.Answer().Fail("Get MetaData From EML Data Failed");
    return -1;
  }

  uint32_t err;
  QString capsule_id;
  ret = SignEMLData(channel, sign_key, message, eml_data, err, capsule_id);

  if (ret == kFAILED || ret == kEML_FAILED) {
    AnswerModuleFailure(event, body_data, ret, QString::fromUtf8(eml_data));
    return ret;
  }

  QByteArray info_json;
  // The Info variant, not the plain one: the structured description
  // and details are what let a FAILURE explain itself, and without
  // them the board can only fall back to "<operation> failed."
  const auto analysis = gf::sdk::AnalyseResult(
      GFModuleSdkContext(), channel, GF_GPG_ANALYSE_SIGN, err, capsule_id);
  result_status = analysis.status;
  result_detail = analysis.report;
  result_cards = analysis.cards;
  info_json = analysis.info_json.toUtf8();

  if (ret == kGPG_FAILED) {
    AnswerGpgFailure(event, body_data, result_status, result_detail,
                     QApplication::translate("EMailModule", "Sign E-Mail"),
                     result_cards, info_json, EMailDetailsKind::kSIGNER);
    return ret;
  }

  if (ret != kSUCCESS) {
    AnswerModuleFailure(event, body_data, ret, QString::fromUtf8(eml_data));
    return ret;
  }

  return kSUCCESS;
}

auto DoSignPlainText(int channel, const QString& sign_key,
                     const EMailMetaData& meta_data,
                     const QByteArray& body_data, const GFEvent& event,
                     int& result_status, QString& result_detail,
                     QString& result_cards, QByteArray& eml_data) -> int {
  uint32_t err;
  QString capsule_id;

  auto ret = SignPlainText(channel, sign_key, meta_data, body_data, eml_data,
                           err, capsule_id);
  if (ret == kFAILED || ret == kEML_FAILED) {
    AnswerModuleFailure(event, body_data, ret, QString::fromUtf8(eml_data));
    return ret;
  }

  QByteArray info_json;
  // The Info variant, not the plain one: the structured description
  // and details are what let a FAILURE explain itself, and without
  // them the board can only fall back to "<operation> failed."
  const auto analysis = gf::sdk::AnalyseResult(
      GFModuleSdkContext(), channel, GF_GPG_ANALYSE_SIGN, err, capsule_id);
  result_status = analysis.status;
  result_detail = analysis.report;
  result_cards = analysis.cards;
  info_json = analysis.info_json.toUtf8();

  if (ret == kGPG_FAILED) {
    AnswerGpgFailure(event, body_data, result_status, result_detail,
                     QApplication::translate("EMailModule", "Sign E-Mail"),
                     result_cards, info_json, EMailDetailsKind::kSIGNER);
    return ret;
  }

  if (ret != kSUCCESS) {
    AnswerModuleFailure(event, body_data, ret, QString::fromUtf8(eml_data));
    return ret;
  }

  return kSUCCESS;
}

}  // namespace

auto OnEditTabTypeEmailOpSign(const GFEvent& event) -> GFEventResult {
  if (event.Str("body_data").isEmpty())
    return GFEventResult::Bad("body_data is empty");
  if (event.Str("channel").isEmpty())
    return GFEventResult::Bad("channel is empty");
  if (event.Str("sign_key").isEmpty())
    return GFEventResult::Bad("sign_key is empty");

  auto channel = event.Str("channel").toInt();
  auto sign_key = event.Str("sign_key");

  FLOG_DEBUG("eml sign key: %1", sign_key);

  auto body_data =
      QByteArray::fromBase64(QString(event.Str("body_data")).toLatin1());

  const auto senders = EMailLoadSenders(channel);

  // Text typed straight into the raw source is made a message first, so it
  // takes the one path every message takes.
  QByteArray eml;
  vmime::shared_ptr<vmime::message> message;
  if (!MessageOfDocument(body_data, eml, message)) {
    return GFEventResult::Bad("body_data cannot be read as a message");
  }
  auto keyed = FillEnvelopeFromKeys(senders, eml, message, sign_key, {});
  const auto check_cards = EnvelopeCheckCards(senders, keyed, sign_key, {});

  int result_status = 0;
  QString result_detail;
  QString result_cards;
  QByteArray eml_data;
  // The body bytes only answer a failure, so they are the user's own.
  if (DoSignEMLData(channel, sign_key, keyed.message, body_data, event,
                    result_status, result_detail, result_cards,
                    eml_data) != kSUCCESS) {
    return GFEventResult::Deferred();
  }

  event.Answer().Ok(
      {{"data", eml_data},
       {"result_status", QString::number(result_status)},
       {"result", result_detail},
       {"result_cards",
        BuildResultCardsParam(
            QApplication::translate("EMailModule", "Sign E-Mail"),
            ComposedCards(keyed, {}, {}, check_cards), result_cards)}});
  return GFEventResult::Deferred();
}

namespace {

// @p unchanged is what a failure gives back as the document: the message as
// the user left it, not the bytes the envelope was filled into.
auto DoEncryptEMLData(int channel, const QStringList& encrypt_keys,
                      const vmime::shared_ptr<vmime::message>& message,
                      const QByteArray& body_data, const QByteArray& unchanged,
                      const GFEvent& event, int& result_status,
                      QString& result_detail, QString& result_cards,
                      QByteArray& eml_data) -> int {
  uint32_t err;
  QString capsule_id;
  auto ret = EncryptEMLData(channel, encrypt_keys, message, body_data, eml_data,
                            err, capsule_id);

  if (ret == kFAILED || ret == kEML_FAILED) {
    AnswerModuleFailure(event, DocumentUnchangedOnFailure(unchanged), ret,
                        QString::fromUtf8(eml_data));
    return ret;
  }

  QByteArray info_json;
  // The Info variant, not the plain one: the structured description
  // and details are what let a FAILURE explain itself, and without
  // them the board can only fall back to "<operation> failed."
  const auto analysis = gf::sdk::AnalyseResult(
      GFModuleSdkContext(), channel, GF_GPG_ANALYSE_ENCRYPT, err, capsule_id);
  result_status = analysis.status;
  result_detail = analysis.report;
  result_cards = analysis.cards;
  info_json = analysis.info_json.toUtf8();

  if (ret == kGPG_FAILED) {
    AnswerGpgFailure(event, DocumentUnchangedOnFailure(unchanged),
                     result_status, result_detail,
                     QApplication::translate("EMailModule", "Encrypt E-Mail"),
                     result_cards, info_json, EMailDetailsKind::kDETAILS);
    return ret;
  }

  return kSUCCESS;
}

auto DoEncryptPlainText(int channel, const QStringList& encrypt_keys,
                        const EMailMetaData& meta_data,
                        const QByteArray& body_data, const GFEvent& event,
                        int& result_status, QString& result_detail,
                        QString& result_cards, QByteArray& eml_data) -> int {
  uint32_t err;
  QString capsule_id;
  QByteArray plain_text_eml_data;
  auto ret = BuildPlainTextEML(meta_data, body_data, plain_text_eml_data);

  // The builder's error is in its own output, not in eml_data.
  if (ret != kSUCCESS) {
    AnswerModuleFailure(event, DocumentUnchangedOnFailure(body_data), ret,
                        QString::fromUtf8(plain_text_eml_data));
    return ret;
  }

  ret = EncryptPlainText(channel, encrypt_keys, meta_data, plain_text_eml_data,
                         eml_data, err, capsule_id);

  if (ret == kFAILED || ret == kEML_FAILED) {
    AnswerModuleFailure(event, DocumentUnchangedOnFailure(body_data), ret,
                        QString::fromUtf8(eml_data));
    return ret;
  }

  QByteArray info_json;
  // The Info variant, not the plain one: the structured description
  // and details are what let a FAILURE explain itself, and without
  // them the board can only fall back to "<operation> failed."
  const auto analysis = gf::sdk::AnalyseResult(
      GFModuleSdkContext(), channel, GF_GPG_ANALYSE_ENCRYPT, err, capsule_id);
  result_status = analysis.status;
  result_detail = analysis.report;
  result_cards = analysis.cards;
  info_json = analysis.info_json.toUtf8();

  if (ret == kGPG_FAILED) {
    AnswerGpgFailure(event, DocumentUnchangedOnFailure(body_data),
                     result_status, result_detail,
                     QApplication::translate("EMailModule", "Encrypt E-Mail"),
                     result_cards, info_json, EMailDetailsKind::kDETAILS);
    return ret;
  }

  return kSUCCESS;
}
}  // namespace

auto OnEditTabTypeEmailOpEncrypt(const GFEvent& event) -> GFEventResult {
  if (event.Str("body_data").isEmpty())
    return GFEventResult::Bad("body_data is empty");
  if (event.Str("channel").isEmpty())
    return GFEventResult::Bad("channel is empty");
  if (event.Str("encrypt_keys").isEmpty())
    return GFEventResult::Bad("encrypt_keys is empty");

  auto channel = event.Str("channel").toInt();
  auto encrypt_keys = event.Str("encrypt_keys").split(';');

  FLOG_DEBUG("eml encrypt keys: %1", encrypt_keys.join(';'));

  auto body_data =
      QByteArray::fromBase64(QString(event.Str("body_data")).toLatin1());

  const auto senders = EMailLoadSenders(channel);

  // Text typed straight into the raw source is made a message first, so it
  // takes the one path every message takes.
  QByteArray eml;
  vmime::shared_ptr<vmime::message> message;
  if (!MessageOfDocument(body_data, eml, message)) {
    return GFEventResult::Bad("body_data cannot be read as a message");
  }
  auto keyed = FillEnvelopeFromKeys(senders, eml, message, {}, encrypt_keys);
  // The self key has a card of its own; the recipient cards list only
  // the keys the user chose, so it is not shown twice.
  const auto chosen_keys = encrypt_keys;
  const auto self_cards = AddSelfKey(senders, keyed.sender, encrypt_keys);
  const auto check_cards = EnvelopeCheckCards(senders, keyed, {}, encrypt_keys);

  QByteArray eml_data;
  int result_status = 0;
  QString result_detail;
  QString result_cards;
  if (DoEncryptEMLData(channel, encrypt_keys, keyed.message, keyed.eml,
                       body_data, event, result_status, result_detail,
                       result_cards, eml_data) != kSUCCESS) {
    return GFEventResult::Deferred();
  }

  event.Answer().Ok(
      {{"data", eml_data},
       {"result", result_detail},
       {"result_status", QString::number(result_status)},
       {"result_cards",
        BuildResultCardsParam(
            QApplication::translate("EMailModule", "Encrypt E-Mail"),
            ComposedCards(keyed, BuildRecipientCards(channel, chosen_keys),
                          self_cards, check_cards),
            result_cards)}});
  return GFEventResult::Deferred();
}

namespace {

/// The second half of encrypt-and-sign: encrypts the signed message the
/// sign step left in @p eml_data, and folds the two results into one.
// @p unchanged is what a failure gives back as the document: what the user
// wrote, not the signed message @p body_data becomes here.
auto EncryptSignedEML(int channel, const QStringList& encrypt_keys,
                      QByteArray& body_data, const QByteArray& unchanged,
                      const GFEvent& event, int& result_status,
                      QString& result_detail, QString& result_cards,
                      const QString& sign_cards, QByteArray& eml_data) -> int {
  // UTF-8, not Latin-1: these are the bytes the signature was just taken
  // over, and they are about to be re-parsed and encrypted. Latin-1 collapses
  // every two-byte sequence to one byte and replaces anything above U+00FF, so
  // the recipient would verify a different message than the one that was
  // signed. The module converts through UTF-8 everywhere else -- Q_SC, QDUP
  // and UDUP are all UTF-8 -- and corpus fixture 18 pins it.
  body_data = eml_data;
  eml_data.clear();

  int t_result_status = 0;
  QString t_result_detail;
  QString encrypt_cards;

  vmime::shared_ptr<vmime::message> signed_message;
  bool r = CheckIfEMLMessage(body_data, signed_message);
  if (!r) {
    event.Answer().Fail("Parse Signed Message Failed");
    return -1;
  }

  auto ret = DoEncryptEMLData(channel, encrypt_keys, signed_message, body_data,
                              unchanged, event, t_result_status,
                              t_result_detail, encrypt_cards, eml_data);

  // The callee has already reported every failure of its own through CB, and
  // leaves t_result_status untouched on the earliest of those paths.
  // Aggregating there would read an uninitialised value and overwrite a status
  // that has already been sent.
  if (ret != kSUCCESS) return ret;

  result_status = WorseStatus(t_result_status, result_status);
  result_detail = t_result_detail + "\n\n" + result_detail;
  result_cards = MergeCardArrays(encrypt_cards, sign_cards);
  return ret;
}

auto DoEncryptSignEMLData(int channel, const QStringList& encrypt_keys,
                          const QString& sign_key,
                          vmime::shared_ptr<vmime::message>& message,
                          QByteArray& body_data, const GFEvent& event,
                          int& result_status, QString& result_detail,
                          QString& result_cards, QByteArray& eml_data) -> int {
  const auto unchanged = body_data;
  QString sign_cards;
  if (DoSignEMLData(channel, sign_key, message, body_data, event, result_status,
                    result_detail, sign_cards, eml_data) != kSUCCESS) {
    return -1;
  }

  return EncryptSignedEML(channel, encrypt_keys, body_data, unchanged, event,
                          result_status, result_detail, result_cards,
                          sign_cards, eml_data);
}

}  // namespace

auto OnEditTabTypeEmailOpEncryptSign(const GFEvent& event) -> GFEventResult {
  if (event.Str("body_data").isEmpty())
    return GFEventResult::Bad("body_data is empty");
  if (event.Str("channel").isEmpty())
    return GFEventResult::Bad("channel is empty");
  if (event.Str("encrypt_keys").isEmpty())
    return GFEventResult::Bad("encrypt_keys is empty");
  if (event.Str("sign_key").isEmpty())
    return GFEventResult::Bad("sign_key is empty");

  auto channel = event.Str("channel").toInt();
  auto sign_key = event.Str("sign_key");
  auto encrypt_keys = event.Str("encrypt_keys").split(';');

  FLOG_DEBUG("eml encrypt keys: %1", encrypt_keys.join(';'));

  auto body_data =
      QByteArray::fromBase64(QString(event.Str("body_data")).toLatin1());

  const auto senders = EMailLoadSenders(channel);

  // Text typed straight into the raw source is made a message first, so it
  // takes the one path every message takes.
  QByteArray eml;
  vmime::shared_ptr<vmime::message> message;
  if (!MessageOfDocument(body_data, eml, message)) {
    return GFEventResult::Bad("body_data cannot be read as a message");
  }
  auto keyed =
      FillEnvelopeFromKeys(senders, eml, message, sign_key, encrypt_keys);
  // The self key has a card of its own; the recipient cards list only
  // the keys the user chose, so it is not shown twice.
  const auto chosen_keys = encrypt_keys;
  const auto self_cards = AddSelfKey(senders, keyed.sender, encrypt_keys);
  const auto check_cards =
      EnvelopeCheckCards(senders, keyed, sign_key, encrypt_keys);

  QByteArray eml_data;
  int result_status = 0;
  QString result_detail;
  QString result_cards;
  // The signing step answers a failure with these bytes, so they are the
  // user's own; the filled message it signs is keyed.message.
  if (DoEncryptSignEMLData(channel, encrypt_keys, sign_key, keyed.message,
                           body_data, event, result_status, result_detail,
                           result_cards, eml_data) != kSUCCESS) {
    return GFEventResult::Deferred();
  }
  event.Answer().Ok(
      {{"data", eml_data},
       {"result", result_detail},
       {"result_status", QString::number(result_status)},
       {"result_cards",
        BuildResultCardsParam(
            QApplication::translate("EMailModule", "Encrypt and Sign E-Mail"),
            ComposedCards(keyed, BuildRecipientCards(channel, chosen_keys),
                          self_cards, check_cards),
            result_cards)}});
  return GFEventResult::Deferred();
}

namespace {

auto DoDecryptVerifyEMLData(int channel, const QByteArray& data,
                            const GFEvent& event, int& result_status,
                            QString& result_detail, QString& result_cards,
                            QByteArray& eml_data, QString& error_string,
                            EMailMetaData& meta_data,
                            QByteArray& decrypt_info_json,
                            EMailPostDecryptPlan& plan,
                            EMailVerificationResult& verification) -> int {
  QString decrypt_cards;
  QString verify_capsule_id;
  uint32_t engine_error = 0;
  if (DoDecryptEMLData(channel, data, event, result_status, result_detail,
                       decrypt_cards, eml_data, meta_data, decrypt_info_json,
                       &verify_capsule_id, &engine_error) != kSUCCESS) {
    return -1;
  }

  // Judged as it will be shown: under its envelope. The signed part inside is
  // the same bytes either way, and the verification then describes the very
  // document the tab holds, offsets and digest included.
  eml_data = DecryptedUnderEnvelope(data, eml_data);

  // The decrypt has succeeded and the plaintext is in hand. Whether there is
  // anything to VERIFY is a separate question, and answering it "no" must not
  // cost the user the plaintext they have just paid a passphrase for.
  //
  // VerifyEMLData() refuses any message whose outermost layer is not
  // multipart/signed, and that refusal used to be treated as a failure of the
  // whole operation: the callback carried no data, so the host -- which writes
  // the editor only when data is present -- discarded the plaintext and showed
  // an RFC 3156 lecture instead. An encrypted message that is not signed is
  // the ordinary case, not a fault.
  plan = PlanVerifyAfterDecrypt(eml_data);

  // No multipart/signed inside, but the engine may have found a signature
  // made inside the encryption itself, as most mail programs send.
  if (plan != EMailPostDecryptPlan::kVERIFY && !verify_capsule_id.isEmpty()) {
    const auto analysis = gf::sdk::AnalyseResult(
        GFModuleSdkContext(), channel, GF_GPG_ANALYSE_VERIFY, engine_error,
        verify_capsule_id);
    if (BuildEmbeddedVerification(eml_data, analysis.info_json.toUtf8(),
                                  meta_data.from, verification)) {
      verification.report_status = analysis.status;
      verification.report_detail = analysis.report;
      verification.report_cards = analysis.cards;
      verification.report_info_json = analysis.info_json.toUtf8();
      plan = EMailPostDecryptPlan::kVERIFY;
      result_status =
          WorseStatus(ReportStatusFor(verification.overall), result_status);
      result_detail = verification.report_detail + "\n" + result_detail;
      result_cards = MergeCardArrays(verification.report_cards, decrypt_cards);
      return kSUCCESS;
    }
  }

  if (plan != EMailPostDecryptPlan::kVERIFY) {
    result_cards = decrypt_cards;
    const auto note =
        plan == EMailPostDecryptPlan::kNOT_SIGNED
            ? QApplication::translate(
                  "EMailModule",
                  "This message is not signed, so there is no signature to "
                  "check. It was decrypted successfully.")
            : QApplication::translate(
                  "EMailModule",
                  "The decrypted content is not a MIME message, so there is no "
                  "signature to check. It was decrypted successfully.");
    result_detail = note + "\n" + result_detail;
    return kSUCCESS;
  }

  // Filled by the verify alone, not by the decrypt. Both walk the same
  // plaintext and ExtractParts() only ever appends, so sharing one metadata
  // object listed every attachment twice.
  //
  // UTF-8, not Latin-1: this is the decrypted plaintext and the signature
  // inside it is checked against these exact bytes. See DoEncryptSignEMLData.
  //
  // The outer From goes along: when the plaintext names no sender, that is
  // the one the message is shown under, so it is the one to check against.
  if (const auto ret = VerifyEMLMessage(channel, eml_data, verification,
                                        error_string, meta_data.from);
      ret != kSUCCESS) {
    // A signed layer that cannot be checked is said, as a verify would say
    // it; it is no reason to lose what was just decrypted.
    plan = EMailPostDecryptPlan::kVERIFY_REFUSED;
    verification = {};
    result_status = WorseStatus(-1, result_status);
    result_detail = ErrorHelper(ret, error_string) + "\n" + result_detail;
    result_cards = decrypt_cards;
    return kSUCCESS;
  }

  MergeVerifiedMetaData(meta_data, verification.meta);

  result_status =
      WorseStatus(ReportStatusFor(verification.overall), result_status);
  result_detail = verification.report_detail + "\n" + result_detail;
  result_cards = MergeCardArrays(verification.report_cards, decrypt_cards);

  return kSUCCESS;
}
}  // namespace

auto OnEditTabTypeEmailOpDecryptVerify(const GFEvent& event) -> GFEventResult {
  if (event.Str("channel").isEmpty())
    return GFEventResult::Bad("channel is empty");
  if (event.Str("data").isEmpty()) return GFEventResult::Bad("data is empty");

  auto channel = event.Str("channel").toInt();
  auto data = QByteArray::fromBase64(QString(event.Str("data")).toLatin1());

  QByteArray eml_data;
  EMailMetaData meta_data;
  QString error_string;
  int result_status = 0;
  QString result_detail;
  QString result_cards;

  QByteArray decrypt_info_json;
  auto plan = EMailPostDecryptPlan::kVERIFY;
  EMailVerificationResult verification;
  if (DoDecryptVerifyEMLData(channel, data, event, result_status, result_detail,
                             result_cards, eml_data, error_string, meta_data,
                             decrypt_info_json, plan,
                             verification) != kSUCCESS) {
    return GFEventResult::Deferred();
  }
  const bool verified = plan == EMailPostDecryptPlan::kVERIFY;

  QString email_info = EnvelopeMarkdown(meta_data);

  email_info.append("# OpenPGP Information\n\n");

  // Only when something actually verified. An unsigned message has no
  // signed entity and no declared hash, and printing those labels with
  // nothing after them reads as a missing answer rather than as the
  // absence of a question.
  if (plan == EMailPostDecryptPlan::kVERIFY_REFUSED) {
    email_info.append(QString("- %1\n").arg(QApplication::translate(
        "EMailModule",
        "This message was decrypted, but its signature could not be checked, "
        "so nothing here says who sent it.")));
  } else if (!verified) {
    email_info.append(QString("- %1\n").arg(QApplication::translate(
        "EMailModule",
        "This message was decrypted. It carries no signature, so nothing "
        "here says who sent it.")));
  } else if (meta_data.signed_entity_digest.isEmpty()) {
    // Signed inside the encryption: there is no signed MIME entity to name.
    email_info.append(QString("- %1\n").arg(QApplication::translate(
        "EMailModule",
        "The signature was made inside the encryption and covers the whole "
        "message.")));
  } else {
    email_info.append(
        QString("- %1: %2\n")
            .arg(QApplication::translate(
                "EMailModule", "Digest of Signed MIME Entity (SHA-256)"))
            .arg(meta_data.signed_entity_digest));
    email_info.append(
        QString("- %1: %2\n")
            .arg(QApplication::translate("EMailModule",
                                         "Declared Signature Hash (micalg)"))
            .arg(meta_data.micalg));
  }

  // Without this, a message whose line endings were rewritten after
  // signing reads exactly like a forged one, and the user has no way to
  // tell the difference or to know that importing a key cannot help.
  if (meta_data.signed_entity_non_canonical) {
    email_info.append(QString("- %1\n").arg(QApplication::translate(
        "EMailModule",
        "**Note**: the signed part is not in canonical form, "
        "because its line endings are not CRLF. Something rewrote "
        "this message after it was signed, which is usually a "
        "program that changed line endings while saving or "
        "copying it. A signature cannot verify against these "
        "bytes, and importing the sender's key will not change "
        "that.")));
  }

  email_info.append("\n");

  email_info.append("#" + result_detail + "\n");

  auto dv_meta_cards = BuildReadMetaCards(meta_data, verified);
  const auto dv_recipient_card =
      BuildRecipientCheckCard(meta_data, decrypt_info_json);
  if (!dv_recipient_card.isEmpty()) dv_meta_cards.append(dv_recipient_card);

  // The same reason the Verify board gives, when a verification actually
  // happened. A message that carried no signature is not a verification
  // outcome at all, and the note above already says so.
  const auto result_cards_param = BuildResultCardsParam(
      QApplication::translate("EMailModule", "Decrypt and Verify E-Mail"),
      dv_meta_cards, result_cards, verification.report_info_json,
      verified ? ReportDescriptionFor(verification) : QString(),
      EMailDetailsKind::kSIGNER);

  // The verification goes along when there was one, exactly as Verify sends
  // it, so the message surface's badge can quote the same answer the board
  // shows instead of reading "not checked" beside a verified board. It
  // describes the decrypted bytes, which are what the page then holds.
  QMap<QString, QString> answer{
      // Already under its envelope: the verification describes these bytes.
      {"data", eml_data},
      {"result_status", QString::number(result_status)},
      {"result", email_info},
      {"result_cards", result_cards_param}};
  if (verified) {
    answer.insert("verification", EncodeVerificationPayload(verification));
  }
  event.Answer().Ok(answer);
  return GFEventResult::Deferred();
}

namespace {

/// Spelled unqualified: lupdate misreads `gf::cmd::Meta kMeta{` in a class
/// body and warns about an unknown namespace.
using CommandMeta = gf::cmd::Meta;

/// File > Workspace > Mail Editor: an empty message, in a tab of its own.
struct NewMessage {
  static constexpr CommandMeta kMeta{
      GF_MODULE_ID ".new_message",
      GTrC::Noop("Mail Editor"),
      GTrC::Noop("Open a new text editor for email."),
      "",
      0,
      gf::cmd::kNeedsGuiThread};
  using Args = gf::cmd::Unit;
  using Result = gf::cmd::Unit;
};

auto DoNewMessage(const gf::cmd::CommandContext& /*ctx*/,
                  const gf::cmd::Unit& /*args*/)
    -> gf::cmd::Outcome<gf::cmd::Unit> {
  Commands().Invoke<gf::cmd::host::DocumentNew>(
      {u"email"_s, u"untitled.eml"_s});
  return gf::cmd::Outcome<gf::cmd::Unit>::Success({});
}

/// File > Workspace > Mailbox.
struct OpenMailbox {
  static constexpr CommandMeta kMeta{
      GF_MODULE_ID ".open_mailbox",
      GTrC::Noop("Mailbox"),
      GTrC::Noop("Read the mail of your accounts in a tab."),
      "",
      0,
      gf::cmd::kNeedsGuiThread};
  using Args = gf::cmd::Unit;
  using Result = gf::cmd::Unit;
};

auto DoOpenMailbox(const gf::cmd::CommandContext& /*ctx*/,
                   const gf::cmd::Unit& /*args*/)
    -> gf::cmd::Outcome<gf::cmd::Unit> {
  // Opened with or without an account: without one, the page offers to add
  // it, which is where someone looking for their mail expects to be asked.
  EMailOpenMailboxPage();
  return gf::cmd::Outcome<gf::cmd::Unit>::Success({});
}

}  // namespace

// The module's whole framework surface.
// The crypto operations stay events: the Host hands the module an e-mail
// document's bytes and takes the result back, which is data, not UI.
constexpr std::array<GFEventBinding, 8> kEvents = {{
    {"EDIT_TAB_TYPE_EMAIL_OP_DECRYPT", &OnEditTabTypeEmailOpDecrypt},
    {"EDIT_TAB_TYPE_EMAIL_OP_DECRYPT_VERIFY",
     &OnEditTabTypeEmailOpDecryptVerify},
    {"EDIT_TAB_TYPE_EMAIL_OP_ENCRYPT", &OnEditTabTypeEmailOpEncrypt},
    {"EDIT_TAB_TYPE_EMAIL_OP_ENCRYPT_SIGN", &OnEditTabTypeEmailOpEncryptSign},
    {"EDIT_TAB_TYPE_EMAIL_OP_SIGN", &OnEditTabTypeEmailOpSign},
    {"EDIT_TAB_TYPE_EMAIL_OP_VERIFY", &OnEditTabTypeEmailOpVerify},
    {"KEY_DATABASE_REFRESH_DONE", &OnKeyDatabaseRefreshDone},
    // A new set of key databases is a new keyring as far as an open message
    // is concerned: its verdict is worked out again against the one in use.
    {"KEY_DATABASES_RELOADED", &OnKeyDatabaseRefreshDone},
}};

const std::array<gf::cmd::Binding, 2> kCommands = {
    gf::cmd::Bind<NewMessage, &DoNewMessage>(),
    gf::cmd::Bind<OpenMailbox, &DoOpenMailbox>(),
};

const GFModuleHooks kHooks = {
    sizeof(GFModuleHooks),
    GF_MODULE_ID,
    GF_MODULE_VERSION,
    GF_MODULE_TRANSLATION_CONTEXT,
    &OnActivate,
    nullptr,  // the Host withdraws the commands, widgets and script itself
    &OnUnload,
    kEvents.data(),
    kEvents.size(),
    kCommands.data(),
    kCommands.size(),
};

extern "C" GF_MODULE_EXPORT auto GFModuleGetApi(uint32_t abi)
    -> const GFModuleApi* {
  return GFModuleRuntimeGetApi(abi, &kHooks);
}
