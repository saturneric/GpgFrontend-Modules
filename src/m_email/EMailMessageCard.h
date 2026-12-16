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

#include <QScrollArea>
#include <optional>

#include "EMailAutocrypt.h"
#include "EMailImapWorker.h"
#include "EMailModel.h"

class QFormLayout;
class QLabel;
class QProgressBar;
class QPushButton;
class QVBoxLayout;

/**
 * @brief What the Mailbox says about the selected message: facts, no body.
 *
 * Filled at once from the listing -- the envelope, the attachments the
 * structure names, the protection it claims -- and completed when the
 * message has been downloaded: who signed it and whether that key is here,
 * which keys it is encrypted to and whether one of them is the user's.
 *
 * It keeps no message text. From the download it takes only public material:
 * the detached signatures, the head of the ciphertext and any key the sender
 * offers, so the keyring can be asked again when it changes.
 */
class EMailMessageCard : public QScrollArea {
  Q_OBJECT

 public:
  explicit EMailMessageCard(QWidget* parent = nullptr);

  /// Describes @p row, kept in @p where ("Inbox · account").
  void ShowRow(const EMailMessageSummary& row, const QString& where);
  /// The message is being downloaded; @p percent below 0: unknown.
  void SetDownloading(int percent);
  /// The message will not be downloaded, and why.
  void SetUnavailable(const QString& reason);
  /**
   * @brief Reads @p raw for what the card says about it; keeps none of its
   *        text.
   *
   * Read off the GUI thread: SignalRead() says when the card knows, and
   * nothing that depends on the download (Signed(), RowCheck(),
   * CryptoOperations()) answers before.
   */
  void SetMessage(const QByteArray& raw);
  /// A verification of the message is running.
  void SetChecking(bool checking);
  /// The verification's outcome, as EncodeVerificationPayload() wrote it.
  void SetVerification(const QByteArray& payload);
  void SetInTab(bool in_tab);
  /// The message is a draft: it is sent, not answered.
  void SetDraft(bool draft);
  /// Asks the keyring again who the signers and recipients are, off the GUI
  /// thread; SignalKeysRefreshed() says when it has answered.
  void RefreshKeys();
  void Clear();

  /// GF_CRYPTO_OP_* bits that read the downloaded message; 0 before that.
  [[nodiscard]] auto CryptoOperations() const -> uint32_t;
  /// The downloaded message carries a signature worth verifying.
  [[nodiscard]] auto Signed() const -> bool;
  /// What the list should say about the message, from what the card knows.
  [[nodiscard]] auto RowCheck() const -> EMailRowCheck;
  /// What checking the message found, encoded; empty when not checked.
  [[nodiscard]] auto VerificationPayload() const -> QByteArray;
  /// The keys the shown message is encrypted to, as its packets name them.
  [[nodiscard]] auto Recipients() const -> const QList<EMailEncRecipient>& {
    return recipients_;
  }

 signals:
  /// SetMessage() has read the message.
  void SignalRead();
  void SignalKeysRefreshed();
  void SignalOpenRequested();
  /// Reply, Reply All or Forward was clicked: an EMailReplyMode, as an int.
  void SignalDeriveRequested(int mode);
  /// Send... was clicked, on a draft.
  void SignalSendRequested();
  void SignalShowKey(const QString& key);

 protected:
  void changeEvent(QEvent* event) override;

 private:
  void apply_colors();
  void refresh_protection();
  void refresh_signers();
  void refresh_recipients();
  void refresh_footer();
  /// The line pointing at the Operations menu, naming Decrypt's key when
  /// the message can be decrypted here.
  void refresh_hint();
  void import_offered_key();
  [[nodiscard]] auto key_offer() const -> EMailKeyOffer;
  auto add_key_row(QVBoxLayout* layout, const QString& name, const QString& key,
                   const QString& note, bool link) -> QWidget*;

  // From the listing.
  std::optional<EMailMessageSummary> row_;
  // From the download: public material only.
  bool downloaded_{false};
  /// The download is being read; see SetMessage().
  bool reading_{false};
  /// Rises with every message shown, so a late reading is dropped.
  quint64 generation_{0};
  /// The latest RefreshKeys().
  quint64 keys_request_{0};
  EMailSecurityState security_{EMailSecurityState::kPLAIN};
  QList<QByteArray> signatures_;
  QByteArray ciphertext_head_;
  QList<QByteArray> offered_keys_;
  /// The sender's Autocrypt key, when their own header carries one.
  QByteArray autocrypt_key_;
  /// The fingerprint of the one certificate in @ref autocrypt_key_, when it
  /// is fit to offer as the sender's own; empty otherwise.
  QString autocrypt_fpr_;
  /// The keyring has a key for the sender's address.
  bool sender_has_key_{false};
  QList<EMailEncRecipient> signers_;
  QList<EMailEncRecipient> recipients_;
  std::optional<EMailVerificationResult> verification_;
  bool checking_{false};
  bool in_tab_{false};
  bool draft_{false};
  int percent_{-2};  ///< -2: not downloading
  QString unavailable_;
  QString import_note_;

  QWidget* body_{};
  /// Captions and other quiet text, recoloured when the theme changes.
  QList<QLabel*> captions_;
  QLabel* subject_{};
  QFormLayout* envelope_{};
  QLabel* from_{};
  QLabel* to_{};
  QLabel* cc_{};
  QLabel* date_{};
  QLabel* where_{};

  QLabel* status_icon_{};
  QLabel* status_text_{};
  QWidget* keys_box_{};
  QVBoxLayout* keys_layout_{};
  QPushButton* import_button_{};
  QLabel* import_label_{};

  QLabel* attachments_heading_{};
  QLabel* attachments_{};

  QLabel* derive_links_{};
  QLabel* open_link_{};
  QProgressBar* progress_{};
  QLabel* note_{};
  QLabel* hint_{};
};
