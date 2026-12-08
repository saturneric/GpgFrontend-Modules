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

#include <GFModule.h>

#include <QHash>
#include <QSet>
#include <QWidget>
#include <optional>

#include "EMailAccountModel.h"
#include "EMailImapWorker.h"
#include "EMailSearchQuery.h"
#include "EMailTabRegistry.h"
#include "EMailViewLayout.h"

class EMailFolderTree;
class EMailMailboxDelegate;
class EMailMailboxProxy;
class EMailMailboxSession;
class EMailMessageCard;
class EMailMessageModel;
class QComboBox;
class QLabel;
class QLineEdit;
class QMenu;
class QModelIndex;
class QProgressBar;
class QPushButton;
class QSplitter;
class QStackedWidget;
class QTimer;
class QToolButton;
class QTreeView;

/// Tells every open Mailbox the keyring changed. Any thread.
void EMailMailboxNotifyKeyringChanged();

/// Opens the Mailbox and selects @p message in it. GUI thread.
void EMailMailboxShowMessage(const EMailMailboxRef& message);

/// Something was written to @p folder of @p account_id (a draft saved or
/// removed, a flag set): a Mailbox showing it lists it again. GUI thread.
void EMailMailboxNotifyChanged(const QString& account_id,
                               const QString& folder);

/**
 * @brief The Mailbox: one account's folders, a list of its messages and a
 *        card describing the selected one.
 *
 * Built to find mail, not to read it. The list is laid out for the width it
 * has: two lines a message when narrow, a table sorting by any column when
 * wide, the card beside it or below it, the folders shown or behind a
 * button. It groups replies into threads and filters as the search box is
 * typed; Enter asks the server. Reading happens in a tab of its own.
 *
 * A page in the main window's tabs. It reads mail and marks it read or
 * flagged, and that is all it changes on the server: nothing is deleted or
 * moved. It talks to the network only while it is open, through one session
 * that goes with it.
 *
 * It runs no crypto operation of its own and offers none. The message it
 * shows is the page's subject: the Host's Operations menu and toolbar decrypt
 * or verify it, and the result comes back here to be shown, never written to
 * the server. A signed message is verified when shown, for the badge only.
 */
class EMailMailboxView : public QWidget, public gf::ui::PageWidget {
  Q_OBJECT

 public:
  explicit EMailMailboxView(QWidget* parent = nullptr);
  ~EMailMailboxView() override;

  /// The keyring changed: what was said about keys may no longer hold.
  void NotifyKeyringChanged();
  /// Selects @p message, switching account and folder to it.
  void ShowMessage(const EMailMailboxRef& message);
  /// @p folder of @p account_id changed on the server.
  void NotifyChanged(const QString& account_id, const QString& folder);

  void Opened(const QCborMap& args) override;
  void WipeContent() override;
  [[nodiscard]] auto CryptoOperations() const
      -> std::optional<uint32_t> override;
  [[nodiscard]] auto CryptoSubject() const -> std::optional<Subject> override;
  void ApplyOutput(quint64 token, const QByteArray& bytes) override;
  void ApplyVerification(quint64 token, const QByteArray& json) override;
  /// Verify with several messages selected: they are checked here, first.
  auto CryptoRequested(uint32_t op) -> bool override;

 protected:
  void changeEvent(QEvent* event) override;
  void showEvent(QShowEvent* event) override;
  void resizeEvent(QResizeEvent* event) override;

 private:
  void build_ui();
  auto build_toolbar() -> QWidget*;
  /// The line above the list saying what failed.
  auto build_error_bar() -> QWidget*;
  auto build_empty_state() -> QWidget*;
  auto build_details_pane() -> QWidget*;
  void apply_colors();

  void load_accounts();
  void refresh_account_availability();
  void open_selected_account();
  /// Opens the selected account at @p folder, or its inbox when empty.
  void open_selected_account_at(const QString& folder);
  void add_account();

  /// Lays the Mailbox out for the width it has: folders shown or not, the
  /// card beside or below the list, the list as two lines or a table.
  void update_layout();
  /// Shows as many of the counts as the status strip has room for.
  void fit_counts();
  void apply_card_place(EMailMailboxCardPlace place);
  void apply_list_mode(EMailMailboxListMode mode);
  void set_folders_hidden(bool hidden);
  /// What a drag changed, stored once the drag stops.
  enum LayoutPart : uint8_t {
    kSAVE_FOLDERS = 1,
    kSAVE_CARD = 2,
    kSAVE_TABLE = 4,
  };
  void schedule_layout_save(int what);
  void save_layout();
  /// The folder button: a toggle beside the list, or the folder's name and
  /// a menu of folders when the list is hidden.
  void sync_folders_button();
  void fill_view_menu(QMenu* menu);
  void fill_sort_menu(QMenu* menu);
  /// Refresh, or Stop while a listing runs.
  void refresh_or_stop();
  void sync_refresh_button();

  void refresh_folders();
  /// The unread counts beside the folders.
  void refresh_folder_counts();
  /// Selects the folder the session is in, unless a saved search is shown.
  void sync_folder_selection();
  void folder_chosen(const QString& path);
  void save_search();
  void run_saved_search(int index);
  void remove_saved_search(int index);
  void refresh_rows();
  void refresh_row_items(const QList<quint64>& uids);
  void refresh_pager();
  void refresh_list_notice();
  void refresh_counts();
  void set_status(const QString& text);

  /// The table's columns, threads and sorting, from the settings.
  void restore_table();
  /// The table's columns as stored, or as they start out.
  void restore_columns();
  void fill_show_menu(QMenu* menu);
  void set_threaded(bool threaded);
  /// Selects the row with @p uid without starting a download.
  void select_uid(quint64 uid);
  /// Marks the rows whose message is open in a tab.
  void sync_tab_marks();
  /// Says in the status line what a Verify of several found.
  void report_batch();
  /// Moves on to the message ShowMessage() asked for, once it can.
  void apply_pending_show();
  /// The shown message as a mailbox reference.
  [[nodiscard]] auto shown_ref() const -> EMailMailboxRef;
  /// Whether @p folder is the account's Drafts.
  [[nodiscard]] auto in_drafts(const QString& folder) const -> bool;
  /// What the folder list calls @p folder.
  [[nodiscard]] auto folder_name(const QString& folder) const -> QString;
  /// Whether the scope beside the search box says every folder.
  [[nodiscard]] auto scope_all_folders() const -> bool;
  void sync_search_placeholder();

  /// Answers a change of the selection once the event that made it is done.
  void schedule_selection_changed();
  void selection_changed();
  void show_selected();
  void show_message(quint64 request, quint64 uid, const QByteArray& raw);
  /// The card has read the message on show.
  void message_read();
  void show_details_notice(const QString& text);
  void clear_details();
  /// Marks the message on show read, once it is opened in a tab.
  void mark_shown_seen();
  void verify_shown();
  /// Takes what the card now knows about the shown message into the table.
  void sync_shown_check();
  /// "Inbox · account", for the card.
  [[nodiscard]] auto where_text(const QString& folder) const -> QString;
  void open_decrypted();

  /// The menu the list's right click and the ⋯ button both open.
  void fill_message_menu(QMenu* menu);
  void toggle_seen();
  void toggle_flagged();
  void open_in_tab();
  void open_shown_in_tab();
  void write_message();
  void show_error(const MailError& error);

  /// The current row: the one the details describe.
  [[nodiscard]] auto selected_uid() const -> quint64;
  [[nodiscard]] auto selected_row() const -> const EMailMessageSummary*;
  /// Every selected row, in table order.
  [[nodiscard]] auto selected_uids() const -> QList<quint64>;

  EMailMailboxSession* session_{};
  QList<MailAccountConfig> accounts_;
  /// Accounts that cannot be opened, and why.
  QHash<QString, QString> unusable_;
  /// Of those, the ones that failed rather than being incomplete: Refresh
  /// tries them again.
  QSet<QString> failed_;

  /// The selected message as it was downloaded: what the details describe,
  /// what a tab opens, and the subject the Host's operations work on.
  QByteArray shown_;
  /// The tab each message was last decrypted into, by EMailMailboxRef::Key():
  /// decrypting it again shows that tab rather than opening another.
  QHash<QString, qint64> decrypted_tabs_;
  /// A decryption waiting for its tab, which opens once the Host has also
  /// handed over the verification that goes with it, so the tab starts from
  /// that verdict. Wiped once the tab has its copy.
  QByteArray decrypted_pending_;
  /// That verification, as EncodeVerificationPayload() wrote it.
  QByteArray decrypted_verification_;
  /// Every count the status strip would show, most important first.
  QStringList counts_segments_;
  quint64 shown_uid_{0};
  /// Names the message on screen; a result asked under another is stale.
  quint64 token_{0};
  /// The latest verification of the message on show.
  quint64 verify_request_{0};
  quint64 fetch_request_{0};
  /// The message to open in a tab as soon as it has been downloaded.
  quint64 open_when_fetched_{0};
  /// The messages a Verify of several asked for, and those not answered.
  QList<quint64> batch_all_;
  QSet<quint64> batch_waiting_;
  /// Every saved search, of every account, as stored.
  QList<EMailSavedSearch> saved_searches_;
  /// The message ShowMessage() is on its way to.
  std::optional<EMailMailboxRef> pending_show_;
  bool opened_once_{false};

  QStackedWidget* main_stack_{};
  QWidget* empty_page_{};
  QLabel* empty_icon_{};
  QLabel* empty_text_{};
  QWidget* mailbox_page_{};

  QComboBox* account_combo_{};
  QLineEdit* search_edit_{};
  /// This folder or every folder, for the search Enter starts.
  QComboBox* scope_combo_{};
  QPushButton* write_button_{};
  QToolButton* refresh_button_{};
  /// Hides the folder list, or stands in for it.
  QToolButton* folders_button_{};
  QMenu* folders_menu_{};
  QToolButton* more_button_{};
  QMenu* more_menu_{};

  /// The folders, and everything else.
  QSplitter* splitter_{};
  /// The list and the card, turned as the width says.
  QSplitter* inner_splitter_{};
  /// The account's folders, as a tree, and the searches kept for it.
  EMailFolderTree* folder_tree_{};
  EMailMessageModel* model_{};
  EMailMailboxProxy* proxy_{};
  QTreeView* message_view_{};
  EMailMailboxDelegate* delegate_{};

  /// The layout in place, and what the user chose: 0 is the width's choice.
  EMailMailboxListMode list_mode_{EMailMailboxListMode::kTWO_LINE};
  EMailMailboxCardPlace card_place_{EMailMailboxCardPlace::kRIGHT};
  int list_choice_{0};
  int card_choice_{0};
  bool folders_hidden_{false};
  bool folders_shown_{true};
  bool layout_applied_{false};
  bool applying_layout_{false};
  /// Set while columns are hidden for two lines, so that is not stored.
  bool applying_columns_{false};
  /// A listing the user waits on is running: Refresh is Stop.
  bool busy_{false};

  QWidget* error_bar_{};
  QLabel* error_icon_{};
  QLabel* error_text_{};
  /// The listing the table's rows and checks belong to: a folder, or a
  /// search of every folder, whose rows are numbered afresh.
  QString model_listing_;
  /// Set while the view selects a row itself, so that is not taken for the
  /// user choosing one.
  bool restoring_selection_{false};
  bool selection_queued_{false};
  QLabel* list_notice_{};
  QToolButton* previous_button_{};
  QToolButton* next_button_{};
  QLabel* page_label_{};
  QLabel* counts_label_{};

  QStackedWidget* details_stack_{};
  QLabel* details_notice_{};
  QWidget* details_notice_page_{};
  EMailMessageCard* card_{};

  QLabel* status_label_{};
  QProgressBar* busy_bar_{};

  QTimer* select_timer_{};
  QTimer* filter_timer_{};
  QTimer* layout_save_timer_{};
  /// LayoutPart bits not yet stored.
  int layout_unsaved_{0};
  QTimer* poll_timer_{};
};
