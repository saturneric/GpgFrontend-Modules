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

#include "EMailMessageCard.h"

#include <GFSDKGpg.h>
#include <GFSDKGpgList.h>
#include <GFSDKPgp.h>

#include <GFSDKBuffer.hpp>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QJsonDocument>
#include <QKeySequence>
#include <QLabel>
#include <QLocale>
#include <QPointer>
#include <QProgressBar>
#include <QPushButton>
#include <QThreadPool>
#include <QVBoxLayout>
#include <functional>

#include "EMailAutocrypt.h"
#include "EMailBasicGpgOpera.h"
#include "EMailHelper.h"
#include "EMailVerificationPayload.h"
#include "EMailViewLayout.h"
#include "EMailViewStyle.h"

using namespace Qt::StringLiterals;

namespace {

/// Enough of a detached signature, and of the start of a ciphertext, to name
/// the keys involved; nothing past it is kept.
constexpr qsizetype kMaxKeyMaterialHead = qsizetype{64} * 1024;
/// A key offered with the message, attached or in its Autocrypt header.
constexpr qsizetype kMaxOfferedKey = qsizetype{1024} * 1024;
/// Recipients named in the envelope before "and N more".
constexpr int kMaxListedAddresses = 4;

/// A key ID or fingerprint in groups of four, as keys are written elsewhere.
auto GroupedKey(const QString& key) -> QString {
  QString out;
  for (int i = 0; i < key.size(); i += 4) {
    if (!out.isEmpty()) out.append(u' ');
    out.append(key.mid(i, 4));
  }
  return out.toUpper();
}

auto ToneOf(EMailBadgeTone tone) -> EMailTone {
  switch (tone) {
    case EMailBadgeTone::kGOOD:
      return EMailTone::kGOOD;
    case EMailBadgeTone::kWARN:
      return EMailTone::kWARN;
    case EMailBadgeTone::kDANGER:
      return EMailTone::kDANGER;
    case EMailBadgeTone::kMUTED:
      break;
  }
  return EMailTone::kMUTED;
}

void ClearLayout(QLayout* layout) {
  while (auto* item = layout->takeAt(0)) {
    if (auto* widget = item->widget(); widget != nullptr) widget->deleteLater();
    if (auto* inner = item->layout(); inner != nullptr) ClearLayout(inner);
    delete item;
  }
}

/// What the card takes from a downloaded message: public material only.
struct CardMaterial {
  EMailSecurityState security{EMailSecurityState::kPLAIN};
  QList<QByteArray> signatures;
  QByteArray ciphertext_head;
  QList<QByteArray> offered_keys;
  /// The sender's own Autocrypt key, also first in offered_keys.
  QByteArray autocrypt_key;
};

/// Reads @p raw for the card. Off the GUI thread: the whole MIME tree is
/// parsed, and its text wiped before it goes.
auto ReadCardMaterial(const QByteArray& raw, const QString& from)
    -> CardMaterial {
  CardMaterial material;
  vmime::shared_ptr<vmime::message> parsed;
  EMailPart root;
  QList<EMailSignatureRegion> regions;
  if (!CheckIfEMLMessage(raw, parsed) ||
      ParseMimeTree(parsed, raw, root, regions) != 0) {
    return material;
  }
  material.security = ClassifyOpenPGPStructure(root, regions);

  std::function<void(const EMailPart&)> collect = [&](const EMailPart& part) {
    if (part.content_type == u"application/pgp-signature"_s &&
        !part.data.isEmpty()) {
      material.signatures.append(part.data.left(kMaxKeyMaterialHead));
    }
    if (part.is_openpgp_key && !part.data.isEmpty() &&
        part.data.size() <= kMaxOfferedKey) {
      material.offered_keys.append(part.data);
    }
    for (const auto& child : part.children) collect(child);
  };
  collect(root);
  if (const auto* ciphertext = FindEncryptedCiphertextPart(root);
      ciphertext != nullptr) {
    material.ciphertext_head = ciphertext->data.left(kMaxKeyMaterialHead);
  }
  // The sender's Autocrypt key first: it is the one the sender chose.
  if (auto offered = FindAutocryptKey(root.header_fields, AddressOfUid(from));
      offered && offered->keydata.size() <= kMaxOfferedKey) {
    material.offered_keys.prepend(offered->keydata);
    material.autocrypt_key = offered->keydata;
  }

  // The tree holds the message's text; it goes now.
  std::function<void(EMailPart&)> wipe = [&](EMailPart& part) {
    if (!part.data.isEmpty()) part.data.fill('\0');
    for (auto& child : part.children) wipe(child);
  };
  wipe(root);
  return material;
}

/// The fingerprint of the sender's own certificate in their Autocrypt
/// @p keydata, when it is fit to offer; see AutocryptCertificate(). Asks the
/// Host to frame the packets, so off the GUI thread too.
auto SenderCertificate(const QByteArray& keydata, const QString& from)
    -> QString {
  if (keydata.isEmpty()) return {};
  auto* ctx = GFModuleSdkContext();
  auto in = GFBuf::Copy(ctx, keydata);
  GFBuf json(ctx);
  if (GFPgpInspectData(ctx, in.View(), json.Out()) != 0) return {};
  return AutocryptCertificate(
      QJsonDocument::fromJson(json.UnwipeableCopy()).object(),
      AddressOfUid(from));
}

/// Who signed and who can decrypt, as the keyring says now. Asks the
/// engine, so off the GUI thread too.
auto SniffKeys(const QList<QByteArray>& signatures,
               const QByteArray& ciphertext_head)
    -> std::pair<QList<EMailEncRecipient>, QList<EMailEncRecipient>> {
  const auto channel = GFGpgCurrentChannel(GFModuleSdkContext());
  QList<EMailEncRecipient> signers;
  QSet<QString> seen;
  for (const auto& signature : signatures) {
    for (const auto& signer : SniffSignatureKeys(channel, signature)) {
      if (seen.contains(signer.key_id)) continue;
      seen.insert(signer.key_id);
      signers.append(signer);
    }
  }
  return {signers, SniffCiphertextKeys(channel, ciphertext_head)};
}

/// Whether the keyring has a key for the address in @p from. Asks the engine.
auto SenderHasKey(const QString& from) -> bool {
  const auto address = AddressOfUid(from);
  if (address.isEmpty()) return false;
  auto* ctx = GFModuleSdkContext();
  GFGpgKeyBriefListRef briefs = nullptr;
  bool found = false;
  if (GFGpgFindKeys(ctx, GFGpgCurrentChannel(ctx), address.toUtf8().constData(),
                    &briefs) == 0) {
    found = GFGpgKeyBriefCount(ctx, briefs) > 0;
  }
  GFGpgKeyBriefRelease(ctx, briefs);
  return found;
}

auto AddressList(const QStringList& addresses) -> QString {
  if (addresses.size() <= kMaxListedAddresses) return addresses.join(u", "_s);
  // A plain variable as the count: lupdate drops a file's strings for less.
  const int more = static_cast<int>(addresses.size()) - kMaxListedAddresses;
  return QCoreApplication::translate("EMailMessageCard", "%1 and %n more",
                                     nullptr, more)
      .arg(addresses.mid(0, kMaxListedAddresses).join(u", "_s));
}

}  // namespace

EMailMessageCard::EMailMessageCard(QWidget* parent) : QScrollArea(parent) {
  setWidgetResizable(true);
  setFrameShape(QFrame::NoFrame);
  setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);

  body_ = new QWidget(this);
  // Exactly as wide as what is seen. A value that cannot wrap -- one long
  // word -- is then cut on its own line, rather than widening the whole card
  // and pushing every other line out of view with it.
  body_->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
  auto* layout = new QVBoxLayout(body_);
  layout->setSizeConstraint(QLayout::SetNoConstraint);
  layout->setContentsMargins(12, 8, 12, 12);
  layout->setSpacing(10);

  const auto caption = [this](const QString& text) {
    auto* label = new QLabel(text, body_);
    captions_.append(label);
    return label;
  };
  const auto value = [this]() {
    auto* label = new QLabel(body_);
    label->setTextFormat(Qt::PlainText);
    label->setWordWrap(true);
    label->setTextInteractionFlags(Qt::TextSelectableByMouse);
    return label;
  };

  subject_ = value();
  EMailMakeTitle(subject_);
  layout->addWidget(subject_);

  envelope_ = new QFormLayout;
  envelope_->setContentsMargins(0, 0, 0, 0);
  envelope_->setHorizontalSpacing(10);
  envelope_->setVerticalSpacing(4);
  envelope_->setLabelAlignment(Qt::AlignLeft | Qt::AlignTop);
  envelope_->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
  // Narrow, as under the list of a small window: a value goes below its
  // caption rather than into a sliver beside it.
  envelope_->setRowWrapPolicy(QFormLayout::WrapLongRows);
  from_ = value();
  to_ = value();
  cc_ = value();
  date_ = value();
  where_ = value();
  envelope_->addRow(caption(tr("From")), from_);
  envelope_->addRow(caption(tr("To")), to_);
  envelope_->addRow(caption(tr("Cc")), cc_);
  envelope_->addRow(caption(tr("Date")), date_);
  envelope_->addRow(caption(tr("In")), where_);
  layout->addLayout(envelope_);

  layout->addWidget(EMailRule(body_));

  // What protects it, and with which keys.
  auto* status = new QHBoxLayout;
  status->setSpacing(6);
  status_icon_ = new QLabel(body_);
  status_icon_->setFixedSize(EMailIconExtent(this), EMailIconExtent(this));
  status_text_ = value();
  auto font = status_text_->font();
  font.setBold(true);
  status_text_->setFont(font);
  status->addWidget(status_icon_, 0, Qt::AlignTop);
  status->addWidget(status_text_, 1);
  layout->addLayout(status);

  keys_box_ = new QWidget(body_);
  keys_layout_ = new QVBoxLayout(keys_box_);
  keys_layout_->setContentsMargins(22, 0, 0, 0);
  keys_layout_->setSpacing(6);
  layout->addWidget(keys_box_);

  import_button_ = new QPushButton(tr("Import the Signer's Key"), body_);
  import_button_->setIcon(QIcon(kEMailIconKey));
  import_button_->setToolTip(
      tr("Imports the key that signed this message from the copy the "
         "message carries. Only that key is imported, and nothing is looked "
         "up online."));
  connect(import_button_, &QPushButton::clicked, this,
          &EMailMessageCard::import_offered_key);
  auto* import_row = new QHBoxLayout;
  import_row->setContentsMargins(22, 0, 0, 0);
  import_row->addWidget(import_button_);
  import_row->addStretch(1);
  layout->addLayout(import_row);
  import_label_ = value();
  import_label_->setContentsMargins(22, 0, 0, 0);
  captions_.append(import_label_);
  layout->addWidget(import_label_);

  attachments_heading_ = caption({});
  layout->addWidget(attachments_heading_);
  attachments_ = value();
  layout->addWidget(attachments_);

  layout->addWidget(EMailRule(body_));

  derive_links_ = new QLabel(body_);
  derive_links_->setTextFormat(Qt::RichText);
  derive_links_->setTextInteractionFlags(Qt::LinksAccessibleByMouse |
                                         Qt::LinksAccessibleByKeyboard);
  connect(derive_links_, &QLabel::linkActivated, this,
          [this](const QString& link) {
            if (link == u"send"_s) {
              emit SignalSendRequested();
              return;
            }
            auto mode = EMailReplyMode::kFORWARD;
            if (link == u"reply"_s) {
              mode = EMailReplyMode::kREPLY;
            } else if (link == u"reply-all"_s) {
              mode = EMailReplyMode::kREPLY_ALL;
            }
            emit SignalDeriveRequested(static_cast<int>(mode));
          });
  layout->addWidget(derive_links_);

  open_link_ = new QLabel(body_);
  open_link_->setTextFormat(Qt::RichText);
  open_link_->setTextInteractionFlags(Qt::LinksAccessibleByMouse |
                                      Qt::LinksAccessibleByKeyboard);
  connect(open_link_, &QLabel::linkActivated, this,
          &EMailMessageCard::SignalOpenRequested);
  layout->addWidget(open_link_);

  progress_ = new QProgressBar(body_);
  progress_->setTextVisible(false);
  progress_->setFixedSize(140, 6);
  layout->addWidget(progress_);
  note_ = value();
  captions_.append(note_);
  layout->addWidget(note_);

  hint_ = value();
  hint_->setText(tr("Verify and Decrypt are in the Operations menu."));
  EMailMakeSecondary(hint_);
  captions_.append(hint_);
  layout->addWidget(hint_);
  layout->addStretch(1);

  setWidget(body_);
  apply_colors();
  Clear();
}

void EMailMessageCard::changeEvent(QEvent* event) {
  QScrollArea::changeEvent(event);
  if (gf::ui::IsRestyle(event)) apply_colors();
}

void EMailMessageCard::apply_colors() {
  for (auto* label : captions_) EMailMakeMuted(label);
  for (auto* rule : body_->findChildren<QFrame*>()) {
    if (rule->frameShape() == QFrame::HLine) EMailPaintRule(rule);
  }
  if (row_) refresh_protection();
}

// ------------------------------------------------------------------- input

void EMailMessageCard::Clear() {
  // Whatever is still being read is about another message.
  ++generation_;
  row_.reset();
  downloaded_ = false;
  reading_ = false;
  security_ = EMailSecurityState::kPLAIN;
  signatures_.clear();
  ciphertext_head_.clear();
  offered_keys_.clear();
  autocrypt_key_.clear();
  autocrypt_fpr_.clear();
  sender_has_key_ = false;
  signers_.clear();
  recipients_.clear();
  verification_.reset();
  checking_ = false;
  in_tab_ = false;
  draft_ = false;
  percent_ = -2;
  unavailable_.clear();
  import_note_.clear();
  import_button_->setEnabled(true);
  body_->setVisible(false);
}

void EMailMessageCard::ShowRow(const EMailMessageSummary& row,
                               const QString& where) {
  Clear();
  row_ = row;
  body_->setVisible(true);

  subject_->setText(row.subject.isEmpty() ? tr("(no subject)") : row.subject);
  from_->setText(row.from.isEmpty() ? tr("Unknown sender") : row.from);
  to_->setText(AddressList(row.to));
  to_->setToolTip(EMailPlainTip(row.to.join(u"\n"_s)));
  cc_->setText(AddressList(row.cc));
  cc_->setToolTip(EMailPlainTip(row.cc.join(u"\n"_s)));
  envelope_->setRowVisible(to_, !row.to.isEmpty());
  envelope_->setRowVisible(cc_, !row.cc.isEmpty());
  date_->setText(row.date.isValid() ? QLocale().toString(row.date.toLocalTime(),
                                                         QLocale::LongFormat)
                                    : tr("No date"));
  where_->setText(where.isEmpty() ? gf::sdk::HumanSize(row.size)
                                  : u"%1  ·  %2"_s.arg(
                                        where, gf::sdk::HumanSize(row.size)));

  const auto& attachments = row.structure.attachments;
  attachments_heading_->setVisible(!attachments.isEmpty());
  attachments_->setVisible(!attachments.isEmpty());
  const int attachment_count = static_cast<int>(attachments.size());
  attachments_heading_->setText(
      tr("%n attachment(s)", nullptr, attachment_count));
  QStringList lines;
  for (const auto& part : attachments) {
    lines.append(
        u"%1  ·  %2"_s.arg(part.name.isEmpty() ? part.mime_type : part.name,
                           gf::sdk::HumanSize(part.size)));
  }
  attachments_->setText(lines.join(u"\n"_s));

  refresh_protection();
}

void EMailMessageCard::SetDownloading(int percent) {
  percent_ = percent;
  unavailable_.clear();
  refresh_footer();
}

void EMailMessageCard::SetUnavailable(const QString& reason) {
  percent_ = -2;
  unavailable_ = reason;
  refresh_footer();
}

void EMailMessageCard::SetMessage(const QByteArray& raw) {
  if (!row_) return;
  percent_ = -2;
  unavailable_.clear();
  import_note_.clear();
  verification_.reset();
  reading_ = true;
  refresh_footer();

  const auto generation = ++generation_;
  const QPointer<EMailMessageCard> self(this);
  const auto from = row_->from;
  QThreadPool::globalInstance()->start([self, generation, raw, from]() {
    auto material = ReadCardMaterial(raw, from);
    auto keys = SniffKeys(material.signatures, material.ciphertext_head);
    auto sender_key = SenderCertificate(material.autocrypt_key, from);
    const bool sender_has_key = !sender_key.isEmpty() && SenderHasKey(from);
    QMetaObject::invokeMethod(
        QCoreApplication::instance(),
        [self, generation, material = std::move(material),
         keys = std::move(keys), sender_key = std::move(sender_key),
         sender_has_key]() {
          if (self.isNull() || generation != self->generation_) return;
          self->downloaded_ = true;
          self->reading_ = false;
          self->security_ = material.security;
          self->signatures_ = material.signatures;
          self->ciphertext_head_ = material.ciphertext_head;
          self->offered_keys_ = material.offered_keys;
          self->autocrypt_key_ = material.autocrypt_key;
          self->autocrypt_fpr_ = sender_key;
          self->sender_has_key_ = sender_has_key;
          self->signers_ = keys.first;
          self->recipients_ = keys.second;
          self->refresh_protection();
          emit self->SignalRead();
        },
        Qt::QueuedConnection);
  });
}

void EMailMessageCard::SetChecking(bool checking) {
  checking_ = checking;
  refresh_protection();
}

void EMailMessageCard::SetVerification(const QByteArray& payload) {
  checking_ = false;
  EMailVerificationResult result;
  if (!payload.isEmpty() && DecodeVerificationPayload(payload, result)) {
    verification_ = result;
  }
  refresh_protection();
}

auto EMailMessageCard::VerificationPayload() const -> QByteArray {
  return verification_ ? EncodeVerificationPayload(*verification_)
                       : QByteArray();
}

void EMailMessageCard::SetInTab(bool in_tab) {
  in_tab_ = in_tab;
  refresh_footer();
}

void EMailMessageCard::SetDraft(bool draft) {
  draft_ = draft;
  refresh_footer();
}

void EMailMessageCard::RefreshKeys() {
  if (!downloaded_) return;
  const auto generation = generation_;
  // Only the latest: one asked before a key was imported may finish after.
  const auto request = ++keys_request_;
  const QPointer<EMailMessageCard> self(this);
  const auto from = row_ ? row_->from : QString();
  const bool ask_sender = !autocrypt_fpr_.isEmpty();
  QThreadPool::globalInstance()->start([self, generation, request,
                                        signatures = signatures_,
                                        head = ciphertext_head_, from,
                                        ask_sender]() {
    auto keys = SniffKeys(signatures, head);
    const bool sender_has_key = ask_sender && SenderHasKey(from);
    QMetaObject::invokeMethod(
        QCoreApplication::instance(),
        [self, generation, request, keys = std::move(keys), sender_has_key]() {
          if (self.isNull() || generation != self->generation_ ||
              request != self->keys_request_) {
            return;
          }
          self->signers_ = keys.first;
          self->recipients_ = keys.second;
          self->sender_has_key_ = sender_has_key;
          self->refresh_protection();
          emit self->SignalKeysRefreshed();
        },
        Qt::QueuedConnection);
  });
}

auto EMailMessageCard::Signed() const -> bool {
  return downloaded_ && security_ == EMailSecurityState::kSIGNED;
}

auto EMailMessageCard::RowCheck() const -> EMailRowCheck {
  using S = EMailRowCheck::State;
  if (verification_) return EMailRowCheckFor(*verification_);
  if (checking_) return {S::kPENDING, {}};
  if (!downloaded_ || recipients_.isEmpty()) return {};
  switch (DescribeDecryptCapability(recipients_).verdict) {
    case EMailDecryptVerdict::kCAN_OPEN:
      return {S::kCAN_DECRYPT, {}};
    case EMailDecryptVerdict::kCANNOT_OPEN:
      return {S::kNO_SECRET, {}};
    case EMailDecryptVerdict::kUNKNOWN:
      break;
  }
  return {};
}

auto EMailMessageCard::CryptoOperations() const -> uint32_t {
  // The reading half of what an e-mail tab offers. Nothing that produces a
  // message: the Mailbox shows what was received, and changes none of it.
  if (!downloaded_) return 0;
  switch (security_) {
    case EMailSecurityState::kSIGNED:
      return GF_CRYPTO_OP_VERIFY;
    case EMailSecurityState::kENCRYPTED:
    case EMailSecurityState::kSIGNED_ENCRYPTED:
      // Not offered when the card already says it cannot work: every
      // recipient is named and none of the keys is the user's.
      if (DescribeDecryptCapability(recipients_).verdict ==
          EMailDecryptVerdict::kCANNOT_OPEN) {
        return 0;
      }
      return GF_CRYPTO_OP_DECRYPT | GF_CRYPTO_OP_DECRYPT_VERIFY;
    case EMailSecurityState::kMALFORMED_PGP:
      // Offered so the refusal can say what is wrong.
      return GF_CRYPTO_OP_VERIFY | GF_CRYPTO_OP_DECRYPT;
    case EMailSecurityState::kPLAIN:
      break;
  }
  return 0;
}

// ---------------------------------------------------------------- painting

void EMailMessageCard::refresh_protection() {
  if (!row_) return;

  // What is known, in order: a verdict, then the downloaded structure, then
  // what the listing claims.
  auto badge = EMailBadgeState::kNOT_PROTECTED;
  bool encrypted = false;
  if (verification_) {
    badge = verification_->overall;
  } else if (downloaded_) {
    switch (security_) {
      case EMailSecurityState::kSIGNED:
        badge = EMailBadgeState::kSIGNED_UNVERIFIED;
        break;
      case EMailSecurityState::kENCRYPTED:
      case EMailSecurityState::kSIGNED_ENCRYPTED:
        badge = EMailBadgeState::kENCRYPTED_ONLY;
        encrypted = true;
        break;
      case EMailSecurityState::kMALFORMED_PGP:
        badge = EMailBadgeState::kMALFORMED;
        break;
      case EMailSecurityState::kPLAIN:
        break;
    }
  } else if (row_->protection == EMailListedProtection::kSIGNED) {
    badge = EMailBadgeState::kSIGNED_UNVERIFIED;
  } else if (row_->protection == EMailListedProtection::kENCRYPTED) {
    badge = EMailBadgeState::kENCRYPTED_ONLY;
    encrypted = true;
  }

  const auto status = EMailSecurityStatus(badge, false);
  auto text = status.text;
  if (checking_ && !verification_) {
    text = tr("%1, checking...").arg(status.text);
  }
  status_text_->setText(text);
  gf::ui::SetLabelColor(status_text_,
                        EMailToneColor(this, ToneOf(ToneForBadge(badge))));
  const auto extent = EMailIconExtent(this);
  status_icon_->setPixmap(QIcon(status.icon).pixmap(extent, extent));

  ClearLayout(keys_layout_);
  refresh_signers();
  if (encrypted) refresh_recipients();
  keys_box_->setVisible(keys_layout_->count() > 0);

  const auto offer = key_offer();
  if (offer == EMailKeyOffer::kSENDER) {
    import_button_->setText(tr("Import the Sender's Key"));
    import_button_->setToolTip(
        tr("Imports the key the sender's Autocrypt header carries. Nothing "
           "is looked up online."));
  } else {
    import_button_->setText(tr("Import the Signer's Key"));
    import_button_->setToolTip(
        tr("Imports the key that signed this message from the copy the "
           "message carries. Only that key is imported, and nothing is looked "
           "up online."));
  }
  import_button_->setVisible(offer != EMailKeyOffer::kNONE);
  auto note = import_note_;
  if (note.isEmpty() && offer == EMailKeyOffer::kSENDER) {
    note = tr("The message carries its sender's key, unverified: nothing in "
              "it shows the key is really theirs.");
  }
  import_label_->setText(note);
  import_label_->setVisible(!note.isEmpty());

  refresh_footer();
  refresh_hint();
}

auto EMailMessageCard::add_key_row(QVBoxLayout* layout, const QString& name,
                                   const QString& key, const QString& note,
                                   bool link) -> QWidget* {
  auto* row = new QWidget(keys_box_);
  auto* lines = new QVBoxLayout(row);
  lines->setContentsMargins(0, 0, 0, 0);
  lines->setSpacing(0);

  auto* name_label = new QLabel(name, row);
  name_label->setTextFormat(Qt::PlainText);
  name_label->setWordWrap(true);
  name_label->setTextInteractionFlags(Qt::TextSelectableByMouse);
  lines->addWidget(name_label);

  // One label, so the fingerprint and the link wrap like the words they are
  // instead of holding the whole card as wide as a fingerprint.
  auto text = (note.isEmpty() ? GroupedKey(key)
                              : u"%1  ·  %2"_s.arg(GroupedKey(key), note))
                  .toHtmlEscaped();
  if (link) {
    text += u"&nbsp;&nbsp; <a href=\"key\">%1</a>"_s.arg(
        tr("Key Details").toHtmlEscaped().replace(u' ', u"&nbsp;"_s));
  }
  auto* key_label = new QLabel(text, row);
  key_label->setTextFormat(Qt::RichText);
  key_label->setWordWrap(true);
  key_label->setTextInteractionFlags(Qt::TextSelectableByMouse |
                                     Qt::LinksAccessibleByMouse |
                                     Qt::LinksAccessibleByKeyboard);
  EMailMakeSecondary(key_label);
  if (link) {
    connect(key_label, &QLabel::linkActivated, this,
            [this, key]() { emit SignalShowKey(key); });
  }
  lines->addWidget(key_label);
  layout->addWidget(row);
  return row;
}

void EMailMessageCard::refresh_signers() {
  if (signers_.isEmpty()) return;
  for (const auto& signer : signers_) {
    const auto name = !signer.uid.isEmpty() ? signer.uid : tr("Unknown key");
    const auto key =
        !signer.fingerprint.isEmpty() ? signer.fingerprint : signer.key_id;
    QString note;
    if (signer.has_secret) {
      note = tr("your key");
    } else if (!signer.key_found) {
      note = offered_keys_.isEmpty()
                 ? tr("not in your keyring, and not in the message")
                 : tr("not in your keyring");
    }
    add_key_row(keys_layout_, tr("Signed by %1").arg(name), key, note,
                signer.key_found);
  }
}

void EMailMessageCard::refresh_recipients() {
  if (recipients_.isEmpty()) return;
  for (const auto& recipient : recipients_) {
    QString name;
    if (recipient.hidden) {
      name = tr("A hidden recipient");
    } else {
      name = !recipient.uid.isEmpty() ? recipient.uid : tr("Unknown key");
    }
    QString note;
    if (recipient.has_secret) {
      note = tr("your key");
    } else if (!recipient.key_found && !recipient.hidden) {
      note = tr("not in your keyring");
    }
    add_key_row(keys_layout_, tr("Encrypted to %1").arg(name),
                recipient.hidden ? QString() : recipient.key_id, note,
                recipient.key_found);
  }

  const auto capability = DescribeDecryptCapability(recipients_);
  QString text;
  auto tone = EMailTone::kMUTED;
  if (capability.verdict == EMailDecryptVerdict::kCAN_OPEN) {
    text = tr("You can decrypt it here.");
    tone = EMailTone::kGOOD;
  } else if (capability.verdict == EMailDecryptVerdict::kCANNOT_OPEN) {
    text = tr("None of these keys is yours, so it cannot be decrypted here.");
  }
  if (text.isEmpty()) return;
  auto* line = new QLabel(text, keys_box_);
  line->setTextFormat(Qt::PlainText);
  line->setWordWrap(true);
  gf::ui::SetLabelColor(line, EMailToneColor(this, tone));
  keys_layout_->addWidget(line);
}

void EMailMessageCard::refresh_footer() {
  if (!row_) return;
  QString open;
  if (in_tab_) {
    open = tr("It is open in a tab. <a href=\"open\">Show Tab</a>");
  } else if (!row_->TooLarge()) {
    open = u"<a href=\"open\">%1</a>"_s.arg(tr("Open in Tab").toHtmlEscaped());
  }
  open_link_->setText(open);
  open_link_->setVisible(!open.isEmpty());

  // What is done with it: a draft is sent, anything else answered.
  QString derive;
  const auto link = [](const QString& href, const QString& text) {
    return u"<a href=\"%1\">%2</a>"_s.arg(href, text.toHtmlEscaped());
  };
  if (row_->TooLarge() || !unavailable_.isEmpty()) {
    // Nothing can be done with it here.
  } else if (draft_) {
    derive = link(u"send"_s, tr("Send..."));
  } else {
    derive = QStringList{link(u"reply"_s, tr("Reply")),
                         link(u"reply-all"_s, tr("Reply All")),
                         link(u"forward"_s, tr("Forward"))}
                 .join(u"  ·  "_s);
  }
  derive_links_->setText(derive);
  derive_links_->setVisible(!derive.isEmpty());

  progress_->setVisible(percent_ != -2);
  if (percent_ < 0) {
    progress_->setRange(0, 0);
  } else {
    progress_->setRange(0, 100);
    progress_->setValue(percent_);
  }

  QString note = unavailable_;
  if (note.isEmpty() && percent_ != -2) {
    note = tr("Downloading the message...");
  } else if (note.isEmpty() && reading_) {
    note = tr("Reading the message...");
  }
  note_->setText(note);
  note_->setVisible(!note.isEmpty());
  refresh_hint();
}

void EMailMessageCard::refresh_hint() {
  const auto ops = CryptoOperations();
  hint_->setVisible(ops != 0);
  if (RowCheck().state == EMailRowCheck::State::kCAN_DECRYPT) {
    // The quickest way there: the Host's Decrypt, which is Ctrl+D
    // (MainWindowUI.cpp, decrypt_act_). The page's subject is this message.
    hint_->setText(tr("Press %1 to decrypt it (Operations menu).")
                       .arg(QKeySequence(Qt::CTRL | Qt::Key_D)
                                .toString(QKeySequence::NativeText)));
    return;
  }
  hint_->setText(tr("Verify and Decrypt are in the Operations menu."));
}

auto EMailMessageCard::key_offer() const -> EMailKeyOffer {
  bool missing = false;
  for (const auto& signer : signers_) missing |= !signer.key_found;
  return ChooseKeyOffer(missing, !signers_.isEmpty(), !offered_keys_.isEmpty(),
                        !autocrypt_fpr_.isEmpty(), sender_has_key_);
}

void EMailMessageCard::import_offered_key() {
  if (key_offer() == EMailKeyOffer::kSENDER) {
    // Only the one certificate that was looked at, and found to be the
    // sender's address alone, even should the bytes hold more.
    auto* ctx = GFModuleSdkContext();
    auto in = GFBuf::Copy(ctx, AutocryptArmored(autocrypt_key_));
    const auto wanted = autocrypt_fpr_.toUtf8();
    int dropped = 0;
    if (GFGpgImportKeysMatching(ctx, GFGpgCurrentChannel(ctx), in.View(),
                                wanted.constData(), &dropped) == 0) {
      import_note_ =
          tr("Importing the sender's key. It is unverified: compare its "
             "fingerprint with them before you rely on it.");
      import_button_->setEnabled(false);
    } else {
      import_note_ = tr("The key could not be imported.");
    }
    refresh_protection();
    return;
  }

  QStringList wanted;
  for (const auto& signer : signers_) {
    if (!signer.key_found) wanted.append(signer.key_id);
  }
  if (wanted.isEmpty() || offered_keys_.isEmpty()) return;

  // Only the key that signed is taken from what the message carries: a
  // message may attach any key at all.
  auto* ctx = GFModuleSdkContext();
  const auto names = wanted.join(u'\n').toUtf8();
  for (const auto& offered : offered_keys_) {
    auto in = GFBuf::Copy(ctx, offered);
    int dropped = 0;
    const auto ret = GFGpgImportKeysMatching(
        ctx, GFGpgCurrentChannel(ctx), in.View(), names.constData(), &dropped);
    if (ret == 0) {
      import_note_ =
          tr("Importing the key. The signature is checked again once it is "
             "in your keyring.");
      import_button_->setEnabled(false);
      refresh_protection();
      return;
    }
    if (ret != -2) {
      import_note_ = tr("The key could not be imported.");
      refresh_protection();
      return;
    }
  }
  import_note_ =
      tr("The key this message carries is not the one that signed it, so "
         "nothing was imported.");
  refresh_protection();
}
