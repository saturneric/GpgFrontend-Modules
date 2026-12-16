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

#include <QDialog>
#include <QList>

#include "EMailAccountModel.h"
#include "EMailImapWorker.h"
#include "EMailOutgoing.h"
#include "EMailSmtpWorker.h"
#include "EMailTabRegistry.h"

class QComboBox;
class QFrame;
class QLabel;
class QProgressBar;
class QPushButton;
class QPlainTextEdit;
class QThread;
class QTimer;
class QToolButton;

class EMailStatusDot;

/**
 * @brief Confirms a message, submits it, and reports precisely what happened.
 *
 * One surface. What is about to be sent stays on screen while it is sent and
 * after it has been, because that is exactly the context a result needs: the
 * result block appears beneath the summary rather than replacing it.
 *
 * Reporting the result honestly is the reason this dialog exists at all -- an
 * SMTP 250 means the outgoing server took responsibility for the message and
 * nothing more, and this is where that distinction is kept rather than
 * flattened into "Sent".
 */
class EMailSendDialog : public QDialog {
  Q_OBJECT

 public:
  EMailSendDialog(EMailOutgoingMessage message, QWidget* parent = nullptr);
  ~EMailSendDialog() override;

  static auto HasUsableAccount() -> bool;

  /// What to tidy up in the mailbox once the message has gone: the draft it
  /// was saved as, and the message it answers. Done only when it is sent
  /// from the account both belong to; either may be invalid.
  void SetFollowUps(const EMailMailboxRef& draft,
                    const EMailMailboxRef& answered);
  /// Sends with @p account_id unless an account's address is the sender's.
  void PreferAccount(const QString& account_id);

 signals:
  /// Sent without anything to read: the window closes by itself, and this
  /// says what became of the message ("Sent at 10:42 · copy in Sent").
  void SignalSent(const QString& note);

 private slots:
  void slot_send();
  void slot_stop_confirming();
  void slot_stop_sending();
  void handle_sent(quint64 seq, const EMailSendReceipt& receipt);
  void handle_sent_saved(quint64 seq, MailSentSaveOutcome outcome,
                         const QString& folder, const MailError& error);
  void handle_confirm_failed(quint64 seq, const MailError& error);
  void slot_copy_evidence();
  void slot_account_changed();
  void slot_toggle_details();

 private:
  void build_ui();
  auto build_header() -> QWidget*;
  auto build_summary() -> QWidget*;
  auto build_account_block(QWidget* parent) -> QWidget*;
  /// As tall as what it holds. Before sending it follows the account line;
  /// afterwards it only grows, so the window never jumps under the cursor.
  void fit_to_content();
  auto build_result_block() -> QFrame*;

  void start_smtp_worker();
  void stop_workers();
  /// File a copy in Sent, after the send is already reported as done.
  void begin_sent_copy();
  /// Removes the draft and marks the original answered; see SetFollowUps.
  void begin_follow_ups();
  void refresh_result();
  /// Re-reads the selected account and says, before anything is sent, whether
  /// it can send at all.
  void refresh_account_state();
  /// Closes the dialog only on positive evidence, and only if the user has
  /// not touched it. See the definition for why nothing else qualifies.
  void maybe_auto_close();
  void cancel_auto_close();
  /// The account the message is from, when one matches its sender.
  [[nodiscard]] auto sender_account() const -> int;
  [[nodiscard]] auto evidence_text() const -> QString;

 protected:
  void mousePressEvent(QMouseEvent* event) override;
  void keyPressEvent(QKeyEvent* event) override;

  /**
   * @brief Refuses to throw away a submission's verdict.
   *
   * While a submission is in flight this window is the only thing that will
   * ever learn what happened to it. The title bar's close button reaches
   * here (Esc and Cancel reach reject()), and closing mid-submit used to
   * discard the receipt silently -- including an ambiguous one, which is
   * precisely the outcome a user must be told about, because resending after it
   * delivers twice.
   */
  void closeEvent(QCloseEvent* event) override;

 public slots:
  /// Esc and the Cancel/Close button: the same guard as closeEvent().
  void reject() override;

 private:
  /// Asks before a submission in flight is abandoned.
  /// @return true when the window may close
  auto confirm_abandon() -> bool;

 private:
  EMailOutgoingMessage message_;
  EMailMailboxRef follow_draft_;
  EMailMailboxRef follow_answered_;
  QList<MailAccountConfig> accounts_;
  EMailSendReceipt receipt_;

  /// Where filing the copy got to. Deliberately separate from the send
  /// itself: stopping this must never read as having cancelled the submission,
  /// and failing at it never means the message did not go out.
  /// Where the submission itself has got to. Distinct from ConfirmState,
  /// which tracks only the Sent-folder copy that follows a successful send.
  enum class SubmitState : uint8_t {
    kNOT_STARTED,
    kSUBMITTING,  ///< bytes may be on the wire; the outcome is not yet known
    kFINISHED,    ///< a receipt arrived and has been shown
  };
  SubmitState submit_state_{SubmitState::kNOT_STARTED};

  /// Set when the user closed the window while a submission was still in
  /// flight, having been told the outcome would be unknown.
  bool abandoned_mid_submit_{false};

  enum class ConfirmState : uint8_t {
    kNOT_STARTED,
    kCHECKING,
    kCONFIRMED,    ///< a copy is in Sent -- filed by us or by the server
    kUNAVAILABLE,  ///< could not be done; confirm_note_ says why
    kSTOPPED,
  };
  ConfirmState confirm_state_{ConfirmState::kNOT_STARTED};
  QString sent_folder_;
  /// Whether the copy in Sent was the server's doing rather than ours. Both
  /// are a copy in Sent; only one of them is something this program did.
  bool already_filed_by_server_{false};
  /// Why the check could not be made, when it could not. Five different
  /// things reach kUNAVAILABLE and only one of them is "no Sent folder", so
  /// the state alone cannot say what happened.
  QString confirm_note_;

  EMailSmtpWorker* smtp_worker_{};
  QThread* smtp_thread_{};
  EMailImapWorker* imap_worker_{};
  QThread* imap_thread_{};

  quint64 seq_{0};

  QLabel* subtitle_label_{};
  QComboBox* account_combo_{};
  QLabel* account_detail_label_{};
  QProgressBar* progress_{};
  QTimer* progress_timer_{};
  QPushButton* send_button_{};
  QPushButton* close_button_{};

  QFrame* result_block_{};
  EMailStatusDot* accepted_dot_{};
  EMailStatusDot* sent_copy_dot_{};
  QLabel* accepted_label_{};
  QLabel* sent_copy_label_{};
  QToolButton* stop_confirm_button_{};
  QToolButton* stop_send_button_{};
  QToolButton* details_button_{};
  QToolButton* copy_evidence_button_{};
  QPlainTextEdit* evidence_view_{};

  /// True once the details pane has been opened for the user rather than by
  /// them, so a later refresh does not keep re-opening what they closed.
  bool details_auto_opened_{false};

  /// Set the moment the user touches anything once the message is on its
  /// way. An automatic close is a convenience for someone who has walked
  /// away, never something that takes the window out from under a hand that
  /// is using it.
  bool user_interacted_{false};
  bool closing_{false};
  /// The account, named, when there is only one to choose.
  QLabel* account_name_{};
};
