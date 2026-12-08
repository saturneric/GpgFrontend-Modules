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

#include "EMailMailboxView.h"

#include <GFSDKGpg.h>
#include <GFSDKUI.h>

#include <GFSDKHostCommands.hpp>
#include <QActionGroup>
#include <QApplication>
#include <QCborArray>
#include <QCborMap>
#include <QClipboard>
#include <QComboBox>
#include <QDrag>
#include <QEvent>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QMessageBox>
#include <QMimeData>
#include <QPointer>
#include <QProgressBar>
#include <QPushButton>
#include <QScopedValueRollback>
#include <QShortcut>
#include <QSplitter>
#include <QStackedWidget>
#include <QStandardItemModel>
#include <QTimer>
#include <QToolButton>
#include <QTreeView>
#include <QVBoxLayout>
#include <utility>

#include "EMailAccountStore.h"
#include "EMailAccountWizard.h"
#include "EMailBasicGpgOpera.h"
#include "EMailCredentialStore.h"
#include "EMailFolderTree.h"
#include "EMailHelper.h"
#include "EMailMailboxDelegates.h"
#include "EMailMailboxSession.h"
#include "EMailMessageCard.h"
#include "EMailMessageModel.h"
#include "EMailModule.h"
#include "EMailVerificationPayload.h"
#include "EMailViewLayout.h"
#include "EMailViewStyle.h"

using namespace Qt::StringLiterals;

namespace {

/// The message table. A row is dragged out as a file, by content, to the
/// File Page: see GF_UI_MIME_NAMED_FILES.
class MailboxTable : public QTreeView {
 public:
  using QTreeView::QTreeView;
  /// What a drag carries; null: nothing to drag now.
  std::function<QMimeData*()> drag_data;

 protected:
  void startDrag(Qt::DropActions /*supported*/) override {
    auto* mime = drag_data ? drag_data() : nullptr;
    if (mime == nullptr) return;
    auto* drag = new QDrag(this);
    drag->setMimeData(mime);
    drag->setPixmap(QIcon(":/icons/email.png").pixmap(32));
    drag->exec(Qt::CopyAction);
  }
};

/// How long a selection rests before its message is downloaded, so moving
/// through the list with the keyboard does not fetch every row passed.
constexpr int kSelectDelayMs = 250;
/// How often an open Mailbox asks whether its folder has changed.
constexpr int kPollIntervalMs = 2 * 60 * 1000;
/// How long the filter waits for typing to pause.
constexpr int kFilterDelayMs = 150;
/// A drag of a splitter or a column is stored once it stops, not on every
/// step: each store writes the settings file.
constexpr int kLayoutSaveDelayMs = 500;

constexpr auto kAccountSetting = "mailbox/account";
/// The folder list's width beside the rest.
constexpr auto kFoldersSplitSetting = "mailbox/splitter_folders";
/// The list and the card, side by side and one above the other.
constexpr auto kCardRightSplitSetting = "mailbox/splitter_right";
constexpr auto kCardBelowSplitSetting = "mailbox/splitter_below";
/// The table's columns: widths, order, which are shown.
constexpr auto kTableSetting = "mailbox/table";
/// The column sorted by and its order, in either layout.
constexpr auto kSortSetting = "mailbox/sort";
constexpr auto kThreadsSetting = "mailbox/threads";
constexpr auto kSavedSearchesSetting = "mailbox/saved_searches";
/// The user's choices, 0 for leaving it to the width: see LayoutChoice.
constexpr auto kListLayoutSetting = "mailbox/list_layout";
constexpr auto kCardPlaceSetting = "mailbox/card_place";
constexpr auto kFoldersHiddenSetting = "mailbox/folders_hidden";

/// The card's width beside the list, until the user moves it.
constexpr int kCardWidth = 320;
constexpr int kFoldersWidth = 180;

/// A layout the width decides, or one the user fixed.
enum LayoutChoice : uint8_t { kAUTOMATIC = 0, kFIRST = 1, kSECOND = 2 };

using Model = EMailMessageModel;

/// Every Mailbox page alive, for news about the keyring.
auto LiveMailboxes() -> QList<QPointer<EMailMailboxView>>& {
  static QList<QPointer<EMailMailboxView>> views;
  return views;
}

auto AccountLabel(const MailAccountConfig& account) -> QString {
  return account.Label().isEmpty() ? account.imap.host : account.Label();
}

}  // namespace

void EMailMailboxNotifyKeyringChanged() {
  // The keyring is refreshed on a worker thread; the views live on this one.
  QMetaObject::invokeMethod(
      qApp,
      []() {
        auto& views = LiveMailboxes();
        views.removeAll(QPointer<EMailMailboxView>());
        for (const auto& view : views) {
          if (!view.isNull()) view->NotifyKeyringChanged();
        }
      },
      Qt::QueuedConnection);
}

void EMailMailboxShowMessage(const EMailMailboxRef& message) {
  EMailOpenMailboxPage();
  auto& views = LiveMailboxes();
  views.removeAll(QPointer<EMailMailboxView>());
  if (!views.isEmpty()) views.last()->ShowMessage(message);
}

void EMailMailboxNotifyChanged(const QString& account_id,
                               const QString& folder) {
  auto& views = LiveMailboxes();
  views.removeAll(QPointer<EMailMailboxView>());
  for (const auto& view : views) view->NotifyChanged(account_id, folder);
}

EMailMailboxView::EMailMailboxView(QWidget* parent) : QWidget(parent) {
  LiveMailboxes().append(this);
  saved_searches_ = DecodeSavedSearches(
      EMailViewSetting(kSavedSearchesSetting, {}).toByteArray());
  session_ = new EMailMailboxSession(this);

  select_timer_ = new QTimer(this);
  select_timer_->setSingleShot(true);
  select_timer_->setInterval(kSelectDelayMs);
  connect(select_timer_, &QTimer::timeout, this,
          &EMailMailboxView::show_selected);

  layout_save_timer_ = new QTimer(this);
  layout_save_timer_->setSingleShot(true);
  layout_save_timer_->setInterval(kLayoutSaveDelayMs);
  connect(layout_save_timer_, &QTimer::timeout, this,
          &EMailMailboxView::save_layout);

  filter_timer_ = new QTimer(this);
  filter_timer_->setSingleShot(true);
  filter_timer_->setInterval(kFilterDelayMs);
  connect(filter_timer_, &QTimer::timeout, this, [this]() {
    proxy_->SetQuery(EMailSearchQuery::Parse(search_edit_->text()));
    if (model_->Threaded()) message_view_->expandAll();
    refresh_list_notice();
    refresh_counts();
  });

  // Only while this page exists: closing the Mailbox ends every check.
  poll_timer_ = new QTimer(this);
  poll_timer_->setInterval(kPollIntervalMs);
  connect(poll_timer_, &QTimer::timeout, session_,
          &EMailMailboxSession::CheckForNew);

  build_ui();

  // The background checks read with this keyring and this engine; the
  // session decides what to fetch and when.
  EMailMessageChecker checker;
  checker.signers = [](const QByteArray& signature) {
    return SniffSignatureKeys(GFGpgCurrentChannel(GFModuleSdkContext()),
                              signature);
  };
  checker.recipients = [](const QByteArray& ciphertext) {
    return SniffCiphertextKeys(GFGpgCurrentChannel(GFModuleSdkContext()),
                               ciphertext);
  };
  checker.verify = [this](const QByteArray& raw,
                          std::function<void(const EMailRowCheck&)> done) {
    VerifyEMLMessageAsync(
        raw, this,
        [done = std::move(done)](
            const std::optional<EMailVerificationResult>& result) {
          done(result ? EMailRowCheckFor(*result)
                      : EMailRowCheck{EMailRowCheck::State::kERROR, {}});
        });
  };
  session_->SetChecker(checker);
  connect(session_, &EMailMailboxSession::SignalRowChecked, this,
          [this](quint64 uid, const EMailRowCheck& check) {
            model_->SetCheck(uid, check);
            refresh_counts();
            if (batch_waiting_.contains(uid) && !session_->CheckQueued(uid) &&
                check.state != EMailRowCheck::State::kPENDING) {
              batch_waiting_.remove(uid);
              if (batch_waiting_.isEmpty()) report_batch();
            }
          });

  connect(session_, &EMailMailboxSession::SignalBusy, this,
          [this](bool busy, const QString& what) {
            busy_ = busy;
            busy_bar_->setVisible(busy);
            sync_refresh_button();
            if (busy) error_bar_->setVisible(false);
            set_status(what);
            refresh_list_notice();
            if (!busy) apply_pending_show();
          });
  connect(session_, &EMailMailboxSession::SignalFoldersChanged, this,
          &EMailMailboxView::refresh_folders);
  connect(session_, &EMailMailboxSession::SignalFolderCountsChanged, this,
          &EMailMailboxView::refresh_folder_counts);
  connect(EMailTabRegistry::Instance(), &EMailTabRegistry::SignalChanged, this,
          &EMailMailboxView::sync_tab_marks);
  connect(session_, &EMailMailboxSession::SignalRowsChanged, this,
          &EMailMailboxView::refresh_rows);
  connect(session_, &EMailMailboxSession::SignalRowsUpdated, this,
          &EMailMailboxView::refresh_row_items);
  connect(session_, &EMailMailboxSession::SignalFetched, this,
          &EMailMailboxView::show_message);
  connect(session_, &EMailMailboxSession::SignalFetchProgress, this,
          [this](quint64 request, qint64 current, qint64 total) {
            if (request != fetch_request_ || total <= 0) return;
            card_->SetDownloading(static_cast<int>(
                qBound(qint64{0}, current * 100 / total, qint64{100})));
          });
  connect(session_, &EMailMailboxSession::SignalFetchFailed, this,
          [this](quint64 request, const MailError& error) {
            if (request != fetch_request_) return;
            fetch_request_ = 0;
            card_->SetUnavailable(
                error.category == MailErrorCategory::kCANCELLED ? tr("Stopped.")
                                                                : error.title);
          });
  connect(session_, &EMailMailboxSession::SignalFailed, this,
          &EMailMailboxView::show_error);
  connect(session_, &EMailMailboxSession::SignalFlagWriteFailed, this,
          [this](const MailError& error) {
            set_status(
                tr("The server did not take the change: %1").arg(error.title));
          });

  load_accounts();
  refresh_pager();
}

EMailMailboxView::~EMailMailboxView() {
  if (layout_save_timer_ != nullptr && layout_save_timer_->isActive()) {
    save_layout();
  }
  // Before the session goes, so nothing it still answers reaches details
  // that are being destroyed.
  WipeContent();
}

void EMailMailboxView::build_ui() {
  auto* outer = new QVBoxLayout(this);
  outer->setContentsMargins(0, 0, 0, 0);
  outer->setSpacing(0);

  main_stack_ = new QStackedWidget(this);
  empty_page_ = build_empty_state();
  main_stack_->addWidget(empty_page_);

  mailbox_page_ = new QWidget(main_stack_);
  auto* layout = new QVBoxLayout(mailbox_page_);
  layout->setContentsMargins(8, 6, 8, 6);
  layout->setSpacing(6);
  layout->addWidget(build_toolbar());
  layout->addWidget(build_error_bar());

  // The folders beside everything else; the list and the card side by side
  // or one above the other, as the width allows (update_layout()).
  splitter_ = new QSplitter(Qt::Horizontal, mailbox_page_);
  splitter_->setChildrenCollapsible(false);

  folder_tree_ = new EMailFolderTree(splitter_);
  folder_tree_->setMinimumWidth(140);
  connect(folder_tree_, &EMailFolderTree::SignalFolderChosen, this,
          &EMailMailboxView::folder_chosen);
  connect(folder_tree_, &EMailFolderTree::SignalSavedSearchChosen, this,
          &EMailMailboxView::run_saved_search);
  connect(folder_tree_, &EMailFolderTree::SignalRemoveSavedSearch, this,
          &EMailMailboxView::remove_saved_search);
  splitter_->addWidget(folder_tree_);

  inner_splitter_ = new QSplitter(Qt::Horizontal, splitter_);
  inner_splitter_->setChildrenCollapsible(false);
  splitter_->addWidget(inner_splitter_);
  splitter_->setStretchFactor(0, 0);
  splitter_->setStretchFactor(1, 1);

  auto* list_side = new QWidget(inner_splitter_);
  auto* list_layout = new QVBoxLayout(list_side);
  list_layout->setContentsMargins(0, 0, 0, 0);
  list_layout->setSpacing(4);

  model_ = new EMailMessageModel(this);
  proxy_ = new EMailMailboxProxy(this);
  proxy_->setSourceModel(model_);

  auto* table = new MailboxTable(list_side);
  // The message on show, as the server has it, and only that one: the rest
  // are not downloaded. Nothing is written to disk unless it is dropped.
  table->drag_data = [this]() -> QMimeData* {
    const auto uids = selected_uids();
    if (uids.size() != 1 || uids.front() != shown_uid_ || shown_.isEmpty()) {
      set_status(uids.size() > 1
                     ? tr("Drag one message at a time.")
                     : tr("Wait until the message has been downloaded, then "
                          "drag it."));
      return nullptr;
    }
    const auto* row = session_->Row(shown_uid_);
    QCborArray files;
    files.append(QCborMap{
        {u"name"_s,
         SuggestedEMailFileName(row != nullptr ? row->subject : QString())},
        {u"data"_s, shown_}});
    auto* mime = new QMimeData;
    mime->setData(QStringLiteral(GF_UI_MIME_NAMED_FILES),
                  files.toCborValue().toCbor());
    return mime;
  };
  message_view_ = table;
  message_view_->setDragEnabled(true);
  message_view_->setDragDropMode(QAbstractItemView::DragOnly);
  message_view_->setModel(proxy_);
  delegate_ = new EMailMailboxDelegate(message_view_);
  message_view_->setItemDelegate(delegate_);
  message_view_->setSelectionMode(QAbstractItemView::ExtendedSelection);
  message_view_->setSelectionBehavior(QAbstractItemView::SelectRows);
  message_view_->setEditTriggers(QAbstractItemView::NoEditTriggers);
  message_view_->setUniformRowHeights(true);
  message_view_->setRootIsDecorated(false);
  // A reply's indent in the column that is always shown, not in the narrow
  // status column, which two lines hide.
  message_view_->setTreePosition(Model::kSUBJECT);
  message_view_->setAllColumnsShowFocus(true);
  message_view_->setSortingEnabled(true);
  message_view_->setMinimumWidth(240);
  message_view_->setMinimumHeight(120);
  message_view_->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
  message_view_->setContextMenuPolicy(Qt::CustomContextMenu);
  EMailPolishTree(message_view_);

  auto* header = message_view_->header();
  header->setSectionsMovable(true);
  header->setStretchLastSection(false);
  header->setMinimumSectionSize(24);
  header->setContextMenuPolicy(Qt::CustomContextMenu);
  connect(header, &QHeaderView::customContextMenuRequested, this,
          [this, header](const QPoint& pos) {
            QMenu menu(this);
            fill_show_menu(&menu);
            menu.exec(header->mapToGlobal(pos));
          });

  // A click changes both the current row and the selection: one answer.
  connect(message_view_->selectionModel(),
          &QItemSelectionModel::currentRowChanged, this,
          &EMailMailboxView::schedule_selection_changed);
  connect(message_view_->selectionModel(),
          &QItemSelectionModel::selectionChanged, this,
          &EMailMailboxView::schedule_selection_changed);
  // Double-click or Enter, as the platform activates an item.
  connect(message_view_, &QTreeView::activated, this,
          &EMailMailboxView::open_in_tab);
  connect(message_view_, &QTreeView::customContextMenuRequested, this,
          [this](const QPoint& pos) {
            const auto at = message_view_->indexAt(pos);
            if (!at.isValid()) return;
            // A right click on a row outside the selection selects it; one
            // inside keeps the selection, so the menu acts on all of it.
            auto* selection = message_view_->selectionModel();
            if (!selection->isRowSelected(at.row(), at.parent())) {
              selection->setCurrentIndex(at,
                                         QItemSelectionModel::ClearAndSelect |
                                             QItemSelectionModel::Rows);
            }
            QMenu menu(this);
            fill_message_menu(&menu);
            menu.exec(message_view_->viewport()->mapToGlobal(pos));
          });
  list_layout->addWidget(message_view_, 1);

  list_notice_ = EMailEmptyNotice(list_side);
  list_notice_->setVisible(false);
  list_layout->addWidget(list_notice_, 1);
  inner_splitter_->addWidget(list_side);
  inner_splitter_->addWidget(build_details_pane());
  inner_splitter_->setStretchFactor(0, 1);
  inner_splitter_->setStretchFactor(1, 0);

  const auto saved = EMailViewSetting(kFoldersSplitSetting, {}).toByteArray();
  if (saved.isEmpty() || !splitter_->restoreState(saved)) {
    splitter_->setSizes({kFoldersWidth, 900});
  }
  connect(splitter_, &QSplitter::splitterMoved, this, [this]() {
    if (folder_tree_->isVisible()) schedule_layout_save(kSAVE_FOLDERS);
    update_layout();
  });
  connect(inner_splitter_, &QSplitter::splitterMoved, this, [this]() {
    schedule_layout_save(kSAVE_CARD);
    update_layout();
  });
  layout->addWidget(splitter_, 1);

  // Counts on the left, what is happening in the middle, and the page at
  // the right: IMAP pages backwards from a position, and one page held at a
  // time keeps memory flat.
  auto* status = new QHBoxLayout;
  status->setSpacing(8);
  counts_label_ = new QLabel(mailbox_page_);
  counts_label_->setTextFormat(Qt::PlainText);
  counts_label_->setToolTip(
      tr("Messages listed, and how many of them are selected or verified; "
         "the unread count is the folder's. Messages hidden by the filter "
         "are not counted."));
  EMailMakeSecondary(counts_label_);
  status_label_ = new QLabel(mailbox_page_);
  status_label_->setTextFormat(Qt::PlainText);
  status_label_->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
  status_label_->setMinimumWidth(0);
  status_label_->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
  EMailMakeSecondary(status_label_);
  busy_bar_ = new QProgressBar(mailbox_page_);
  busy_bar_->setRange(0, 0);
  busy_bar_->setTextVisible(false);
  busy_bar_->setFixedSize(80, 6);
  busy_bar_->setVisible(false);

  previous_button_ = new QToolButton(mailbox_page_);
  previous_button_->setArrowType(Qt::LeftArrow);
  previous_button_->setAutoRaise(true);
  previous_button_->setToolTip(tr("Newer messages"));
  previous_button_->setAccessibleName(previous_button_->toolTip());
  next_button_ = new QToolButton(mailbox_page_);
  next_button_->setArrowType(Qt::RightArrow);
  next_button_->setAutoRaise(true);
  next_button_->setToolTip(tr("Older messages"));
  next_button_->setAccessibleName(next_button_->toolTip());
  page_label_ = new QLabel(mailbox_page_);
  EMailMakeSecondary(page_label_);
  connect(previous_button_, &QToolButton::clicked, this, [this]() {
    clear_details();
    session_->PreviousPage();
  });
  connect(next_button_, &QToolButton::clicked, this, [this]() {
    clear_details();
    session_->NextPage();
  });

  status->addWidget(counts_label_);
  status->addWidget(status_label_, 1);
  status->addWidget(busy_bar_);
  status->addWidget(previous_button_);
  status->addWidget(page_label_);
  status->addWidget(next_button_);
  layout->addLayout(status);

  main_stack_->addWidget(mailbox_page_);
  outer->addWidget(main_stack_);

  restore_table();

  auto* refresh_key = new QShortcut(QKeySequence::Refresh, this);
  refresh_key->setContext(Qt::WidgetWithChildrenShortcut);
  connect(refresh_key, &QShortcut::activated, this,
          &EMailMailboxView::refresh_or_stop);
  auto* find_key = new QShortcut(QKeySequence::Find, this);
  find_key->setContext(Qt::WidgetWithChildrenShortcut);
  connect(find_key, &QShortcut::activated, this, [this]() {
    search_edit_->setFocus(Qt::ShortcutFocusReason);
    search_edit_->selectAll();
  });

  apply_colors();
}

auto EMailMailboxView::build_error_bar() -> QWidget* {
  // A plain line, as notices are elsewhere: an icon, what went wrong, and
  // the way to try again. Nothing modal: the account is not the window's.
  error_bar_ = new QWidget(mailbox_page_);
  auto* row = new QHBoxLayout(error_bar_);
  row->setContentsMargins(2, 0, 2, 0);
  row->setSpacing(6);
  error_icon_ = new QLabel(error_bar_);
  error_icon_->setPixmap(QIcon(":/icons/warning.png").pixmap(16, 16));
  error_text_ = new QLabel(error_bar_);
  error_text_->setTextFormat(Qt::PlainText);
  error_text_->setWordWrap(true);
  error_text_->setTextInteractionFlags(Qt::TextSelectableByMouse);
  auto* retry = new QLabel(
      u"<a href=\"retry\">%1</a>"_s.arg(tr("Try Again").toHtmlEscaped()),
      error_bar_);
  retry->setTextFormat(Qt::RichText);
  retry->setTextInteractionFlags(Qt::LinksAccessibleByMouse |
                                 Qt::LinksAccessibleByKeyboard);
  connect(retry, &QLabel::linkActivated, this,
          &EMailMailboxView::refresh_or_stop);
  row->addWidget(error_icon_, 0, Qt::AlignTop);
  row->addWidget(error_text_, 1);
  row->addWidget(retry, 0, Qt::AlignTop);
  error_bar_->setVisible(false);
  return error_bar_;
}

auto EMailMailboxView::build_toolbar() -> QWidget* {
  auto* bar = new QWidget(mailbox_page_);
  auto* row = new QHBoxLayout(bar);
  row->setContentsMargins(0, 0, 0, 0);

  // Hides the folder list; with it hidden, names the folder and lists the
  // folders in its menu.
  folders_button_ = new QToolButton(bar);
  folders_button_->setIcon(QIcon(":/icons/folder.png"));
  folders_button_->setAutoRaise(true);
  folders_button_->setToolButtonStyle(Qt::ToolButtonIconOnly);
  folders_menu_ = new QMenu(folders_button_);
  connect(folders_menu_, &QMenu::aboutToShow, this, [this]() {
    folders_menu_->clear();
    auto* show = folders_menu_->addAction(tr("Show the Folder List"));
    const bool fits =
        EMailMailboxFoldersFit(mailbox_page_->width(), folders_shown_);
    show->setEnabled(fits);
    if (!fits) show->setToolTip(tr("The Mailbox is too narrow for it."));
    connect(show, &QAction::triggered, this,
            [this]() { set_folders_hidden(false); });
    folders_menu_->addSeparator();
    folder_tree_->FillMenu(folders_menu_);
  });
  connect(folders_button_, &QToolButton::clicked, this, [this]() {
    if (folders_shown_) {
      set_folders_hidden(true);
    } else {
      folders_button_->showMenu();
    }
  });

  account_combo_ = new QComboBox(bar);
  account_combo_->setMinimumWidth(140);
  account_combo_->setSizeAdjustPolicy(
      QComboBox::AdjustToMinimumContentsLengthWithIcon);
  account_combo_->setMinimumContentsLength(14);
  account_combo_->setToolTip(tr("The account whose mail is shown"));
  connect(account_combo_, &QComboBox::currentIndexChanged, this,
          &EMailMailboxView::open_selected_account);

  search_edit_ = new QLineEdit(bar);
  search_edit_->setMinimumWidth(120);
  search_edit_->setToolTip(
      tr("Words match the subject or the sender. Narrow it down with "
         "from:, to:, subject:, body:, before: and after: (YYYY-MM-DD), "
         "is:unread, is:flagged, is:signed, is:encrypted, has:attachment "
         "and larger: (such as 2M). Typing filters the messages already "
         "listed; Enter asks the server, which also searches body:."));
  search_edit_->setClearButtonEnabled(true);
  search_edit_->addAction(QIcon(":/icons/search.png"),
                          QLineEdit::LeadingPosition);
  connect(search_edit_, &QLineEdit::returnPressed, this, [this]() {
    filter_timer_->stop();
    proxy_->SetQuery(EMailSearchQuery::Parse(search_edit_->text()));
    clear_details();
    session_->Search(search_edit_->text(), scope_all_folders());
  });

  scope_combo_ = new QComboBox(bar);
  scope_combo_->addItem(tr("This Folder"));
  scope_combo_->addItem(tr("All Folders"));
  scope_combo_->setToolTip(
      tr("Where Enter searches: the folder shown, or every folder of the "
         "account"));
  scope_combo_->setSizeAdjustPolicy(QComboBox::AdjustToContents);
  connect(scope_combo_, &QComboBox::currentIndexChanged, this, [this]() {
    sync_search_placeholder();
    // A search already listed is asked again in the scope now chosen.
    if (session_->Searching() && !search_edit_->text().trimmed().isEmpty()) {
      clear_details();
      session_->Search(search_edit_->text(), scope_all_folders());
    }
  });
  sync_search_placeholder();
  // Typing filters what is listed; clearing the box goes back to the
  // folder, as the clear button promises.
  connect(search_edit_, &QLineEdit::textChanged, this,
          [this](const QString& text) {
            filter_timer_->start();
            if (text.isEmpty() && session_->Searching()) {
              clear_details();
              session_->Reload();
            }
          });

  write_button_ = new QPushButton(QIcon(":/icons/email.png"), tr("Write"), bar);
  write_button_->setToolTip(tr("Write a new message in a tab of its own"));
  connect(write_button_, &QPushButton::clicked, this,
          &EMailMailboxView::write_message);

  refresh_button_ = new QToolButton(bar);
  refresh_button_->setAutoRaise(true);
  connect(refresh_button_, &QToolButton::clicked, this,
          &EMailMailboxView::refresh_or_stop);
  sync_refresh_button();

  // What the list's right click offers, for the selected message, then how
  // the Mailbox is laid out.
  more_menu_ = new QMenu(bar);
  connect(more_menu_, &QMenu::aboutToShow, this, [this]() {
    more_menu_->clear();
    fill_message_menu(more_menu_);
    more_menu_->addSeparator();
    fill_view_menu(more_menu_->addMenu(tr("View")));
    auto* save = more_menu_->addAction(tr("Save This Search..."));
    save->setToolTip(tr("Keep the search typed above among the folders."));
    save->setEnabled(!search_edit_->text().trimmed().isEmpty() &&
                     session_->Connected());
    connect(save, &QAction::triggered, this, &EMailMailboxView::save_search);
  });
  more_button_ = new QToolButton(bar);
  more_button_->setText(QStringLiteral("⋯"));
  more_button_->setAutoRaise(true);
  more_button_->setPopupMode(QToolButton::InstantPopup);
  more_button_->setMenu(more_menu_);
  more_button_->setToolTip(tr("More"));
  more_button_->setAccessibleName(more_button_->toolTip());

  row->addWidget(folders_button_);
  row->addWidget(account_combo_);
  row->addWidget(search_edit_, 1);
  row->addWidget(scope_combo_);
  row->addWidget(write_button_);
  row->addWidget(refresh_button_);
  row->addWidget(more_button_);
  return bar;
}

auto EMailMailboxView::build_empty_state() -> QWidget* {
  auto* page = new QWidget(this);
  auto* layout = new QVBoxLayout(page);
  layout->addStretch(1);

  empty_icon_ = new QLabel(page);
  empty_icon_->setAlignment(Qt::AlignCenter);
  layout->addWidget(empty_icon_);

  empty_text_ =
      new QLabel(tr("Add a mail account to read your mail here."), page);
  empty_text_->setAlignment(Qt::AlignCenter);
  empty_text_->setWordWrap(true);
  empty_text_->setMaximumWidth(420);
  // Centred by stretches rather than by an alignment flag, which would size
  // a wrapped label by its one-line width and cut its lines off.
  auto* text_row = new QHBoxLayout;
  text_row->addStretch(1);
  text_row->addWidget(empty_text_, 4);
  text_row->addStretch(1);
  layout->addLayout(text_row);

  auto* add = new QPushButton(tr("Add Account..."), page);
  add->setDefault(true);
  connect(add, &QPushButton::clicked, this, &EMailMailboxView::add_account);
  layout->addSpacing(8);
  layout->addWidget(add, 0, Qt::AlignHCenter);
  layout->addStretch(2);
  return page;
}

auto EMailMailboxView::build_details_pane() -> QWidget* {
  details_stack_ = new QStackedWidget(splitter_);
  details_stack_->setMinimumWidth(280);

  details_notice_page_ = new QWidget(details_stack_);
  auto* notice_layout = new QVBoxLayout(details_notice_page_);
  notice_layout->addStretch(1);
  details_notice_ = EMailEmptyNotice(details_notice_page_);
  notice_layout->addWidget(details_notice_);
  notice_layout->addStretch(2);
  details_stack_->addWidget(details_notice_page_);

  card_ = new EMailMessageCard(details_stack_);
  connect(card_, &EMailMessageCard::SignalRead, this,
          &EMailMailboxView::message_read);
  connect(card_, &EMailMessageCard::SignalKeysRefreshed, this,
          &EMailMailboxView::sync_shown_check);
  connect(card_, &EMailMessageCard::SignalOpenRequested, this,
          &EMailMailboxView::open_in_tab);
  connect(card_, &EMailMessageCard::SignalShowKey, this,
          [this](const QString& key) {
            Commands().Invoke<gf::cmd::host::KeysShowDetails>({-1, key});
          });
  details_stack_->addWidget(card_);

  show_details_notice(tr("Select a message to see what it is."));
  return details_stack_;
}

void EMailMailboxView::apply_colors() {
  auto tint = gf::ui::MutedColor(this);
  tint.setAlpha(140);
  empty_icon_->setPixmap(EMailTintedPixmap(
      QIcon::fromTheme("mail-unread", QIcon(":/icons/inbox.png")), 48, tint));

  for (auto* label : {empty_text_, list_notice_, details_notice_, page_label_,
                      counts_label_, status_label_}) {
    EMailMakeMuted(label);
  }
  EMailPaintTreeHeader(message_view_);
  delegate_->ClearCache();
  gf::ui::SetLabelColor(error_text_, EMailToneColor(this, EMailTone::kWARN));
}

void EMailMailboxView::changeEvent(QEvent* event) {
  QWidget::changeEvent(event);
  if (gf::ui::IsRestyle(event)) apply_colors();
}

void EMailMailboxView::showEvent(QShowEvent* event) {
  QWidget::showEvent(event);
  update_layout();
  // Coming back to the tab is a good moment to look for new mail.
  session_->CheckForNew();
}

void EMailMailboxView::resizeEvent(QResizeEvent* event) {
  QWidget::resizeEvent(event);
  update_layout();
  fit_counts();
}

// ------------------------------------------------------------------ layout

void EMailMailboxView::update_layout() {
  if (applying_layout_ || !isVisible() ||
      main_stack_->currentWidget() != mailbox_page_) {
    return;
  }
  const QScopedValueRollback guard(applying_layout_, true);

  // The folders, unless hidden or there is no room for them.
  const auto page_width = splitter_->width();
  const bool show_folders =
      !folders_hidden_ && EMailMailboxFoldersFit(page_width, folders_shown_);
  if (show_folders != folders_shown_) {
    folders_shown_ = show_folders;
    folder_tree_->setVisible(show_folders);
  }
  sync_folders_button();

  // The card beside the list or under it, for the width the two share.
  int area = page_width;
  if (folders_shown_) area -= folder_tree_->width() + splitter_->handleWidth();
  auto place = card_place_;
  switch (static_cast<LayoutChoice>(card_choice_)) {
    case kFIRST:
      place = EMailMailboxCardPlace::kRIGHT;
      break;
    case kSECOND:
      place = EMailMailboxCardPlace::kBELOW;
      break;
    case kAUTOMATIC:
      place = EMailMailboxCardPlaceFor(area, card_place_);
      break;
  }
  apply_card_place(place);

  // Two lines or a table, for the width the list has.
  int list_width = area;
  if (card_place_ == EMailMailboxCardPlace::kRIGHT) {
    const auto sizes = inner_splitter_->sizes();
    const int card =
        sizes.size() == 2 && sizes.at(1) > 0 ? sizes.at(1) : kCardWidth;
    list_width = area - card - inner_splitter_->handleWidth();
  }
  auto mode = list_mode_;
  switch (static_cast<LayoutChoice>(list_choice_)) {
    case kFIRST:
      mode = EMailMailboxListMode::kTWO_LINE;
      break;
    case kSECOND:
      mode = EMailMailboxListMode::kTABLE;
      break;
    case kAUTOMATIC:
      mode = EMailMailboxListModeFor(list_width, list_mode_);
      break;
  }
  apply_list_mode(mode);
}

void EMailMailboxView::apply_card_place(EMailMailboxCardPlace place) {
  const auto orientation =
      place == EMailMailboxCardPlace::kRIGHT ? Qt::Horizontal : Qt::Vertical;
  if (layout_applied_ && inner_splitter_->orientation() == orientation) return;
  // What was dragged is stored under the arrangement it was dragged in.
  save_layout();
  card_place_ = place;

  // Each arrangement keeps its own sizes; restoring the state also turns
  // the splitter.
  const auto* key = place == EMailMailboxCardPlace::kRIGHT
                        ? kCardRightSplitSetting
                        : kCardBelowSplitSetting;
  const auto saved = EMailViewSetting(key, {}).toByteArray();
  if (saved.isEmpty() || !inner_splitter_->restoreState(saved) ||
      inner_splitter_->orientation() != orientation) {
    inner_splitter_->setOrientation(orientation);
    if (place == EMailMailboxCardPlace::kRIGHT) {
      const int total = qMax(inner_splitter_->width(), kCardWidth * 2);
      inner_splitter_->setSizes({total - kCardWidth, kCardWidth});
    } else {
      const int total = qMax(inner_splitter_->height(), 300);
      inner_splitter_->setSizes({total * 3 / 5, total * 2 / 5});
    }
  }
  details_stack_->setMinimumWidth(place == EMailMailboxCardPlace::kRIGHT ? 260
                                                                         : 0);
  details_stack_->setMinimumHeight(place == EMailMailboxCardPlace::kBELOW ? 120
                                                                          : 0);
}

void EMailMailboxView::apply_list_mode(EMailMailboxListMode mode) {
  if (layout_applied_ && mode == list_mode_) return;
  // The table's columns, before two lines hide them.
  save_layout();
  layout_applied_ = true;
  list_mode_ = mode;

  const bool two_line = mode == EMailMailboxListMode::kTWO_LINE;
  delegate_->SetTwoLine(two_line);
  auto* header = message_view_->header();
  {
    const QScopedValueRollback guard(applying_columns_, true);
    if (two_line) {
      // One column, drawn whole by the delegate; the sort stays as it was.
      header->hide();
      for (int column = 0; column < Model::kCOLUMN_COUNT; ++column) {
        header->setSectionHidden(column, column != Model::kSUBJECT);
      }
      header->setSectionResizeMode(Model::kSUBJECT, QHeaderView::Stretch);
    } else {
      restore_columns();
      header->show();
    }
  }
  // The rows are another height now.
  message_view_->doItemsLayout();
  message_view_->viewport()->update();
}

void EMailMailboxView::schedule_layout_save(int what) {
  layout_unsaved_ |= what;
  layout_save_timer_->start();
}

void EMailMailboxView::save_layout() {
  layout_save_timer_->stop();
  const auto what = std::exchange(layout_unsaved_, 0);
  if ((what & kSAVE_FOLDERS) != 0) {
    SetEMailViewSetting(kFoldersSplitSetting, splitter_->saveState());
  }
  if ((what & kSAVE_CARD) != 0) {
    SetEMailViewSetting(card_place_ == EMailMailboxCardPlace::kRIGHT
                            ? kCardRightSplitSetting
                            : kCardBelowSplitSetting,
                        inner_splitter_->saveState());
  }
  if ((what & kSAVE_TABLE) != 0 && list_mode_ == EMailMailboxListMode::kTABLE) {
    SetEMailViewSetting(kTableSetting, message_view_->header()->saveState());
  }
}

void EMailMailboxView::set_folders_hidden(bool hidden) {
  folders_hidden_ = hidden;
  SetEMailViewSetting(kFoldersHiddenSetting, hidden);
  update_layout();
}

void EMailMailboxView::sync_folders_button() {
  if (folders_shown_) {
    folders_button_->setPopupMode(QToolButton::DelayedPopup);
    folders_button_->setMenu(nullptr);
    folders_button_->setToolButtonStyle(Qt::ToolButtonIconOnly);
    folders_button_->setToolTip(tr("Hide the folder list"));
    folders_button_->setAccessibleName(folders_button_->toolTip());
    return;
  }
  // The folder list is hidden: the button stands in for it.
  folders_button_->setMenu(folders_menu_);
  folders_button_->setPopupMode(QToolButton::InstantPopup);
  folders_button_->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
  QString name;
  if (session_->SearchesAllFolders()) {
    name = tr("All Folders");
  } else if (!session_->Folder().isEmpty()) {
    name = folder_name(session_->Folder());
  }
  folders_button_->setText(
      folders_button_->fontMetrics().elidedText(name, Qt::ElideRight, 160));
  folders_button_->setToolTip(tr("Choose a folder"));
  folders_button_->setAccessibleName(folders_button_->toolTip());
}

void EMailMailboxView::fill_view_menu(QMenu* menu) {
  const auto choice = [this, menu](const QString& title, int current,
                                   const std::array<QString, 3>& names,
                                   const std::function<void(int)>& set) {
    menu->addSection(title);
    auto* group = new QActionGroup(menu);
    for (int i = 0; i < static_cast<int>(names.size()); ++i) {
      auto* action = menu->addAction(names.at(i));
      action->setCheckable(true);
      action->setChecked(current == i);
      group->addAction(action);
      connect(action, &QAction::triggered, this, [set, i]() { set(i); });
    }
  };
  choice(tr("Messages"), list_choice_,
         {tr("Fit the Width"), tr("Two Lines Each"), tr("Table")},
         [this](int value) {
           list_choice_ = value;
           SetEMailViewSetting(kListLayoutSetting, value);
           update_layout();
         });
  choice(tr("Message Card"), card_choice_,
         {tr("Fit the Width"), tr("Beside the List"), tr("Below the List")},
         [this](int value) {
           card_choice_ = value;
           SetEMailViewSetting(kCardPlaceSetting, value);
           update_layout();
         });

  menu->addSeparator();
  auto* folders = menu->addAction(tr("Folder List"));
  folders->setCheckable(true);
  folders->setChecked(!folders_hidden_);
  connect(folders, &QAction::toggled, this,
          [this](bool on) { set_folders_hidden(!on); });
  auto* threads = menu->addAction(tr("Group Replies into Threads"));
  threads->setCheckable(true);
  threads->setChecked(model_->Threaded());
  connect(threads, &QAction::toggled, this, &EMailMailboxView::set_threaded);

  if (list_mode_ == EMailMailboxListMode::kTABLE) {
    fill_show_menu(menu->addMenu(tr("Columns")));
  } else {
    fill_sort_menu(menu->addMenu(tr("Sort By")));
  }
}

void EMailMailboxView::fill_sort_menu(QMenu* menu) {
  auto* header = message_view_->header();
  auto* group = new QActionGroup(menu);
  const auto add = [this, menu, header, group](int column,
                                               const QString& title) {
    auto* action = menu->addAction(title);
    action->setCheckable(true);
    action->setChecked(header->sortIndicatorSection() == column);
    group->addAction(action);
    connect(action, &QAction::triggered, this, [this, column]() {
      // Newest, largest, most assured first; names from A.
      const bool text =
          column == Model::kCORRESPONDENT || column == Model::kSUBJECT;
      message_view_->sortByColumn(
          column, text ? Qt::AscendingOrder : Qt::DescendingOrder);
    });
  };
  add(Model::kDATE, tr("Date"));
  add(Model::kCORRESPONDENT,
      model_->ShowRecipients() ? tr("Recipients") : tr("Sender"));
  add(Model::kSUBJECT, tr("Subject"));
  add(Model::kSIZE, tr("Size"));
  add(Model::kPROTECTION, tr("OpenPGP"));
  menu->addSeparator();
  auto* reverse = menu->addAction(tr("Reverse Order"));
  connect(reverse, &QAction::triggered, this, [this, header]() {
    message_view_->sortByColumn(
        header->sortIndicatorSection(),
        header->sortIndicatorOrder() == Qt::AscendingOrder
            ? Qt::DescendingOrder
            : Qt::AscendingOrder);
  });
}

void EMailMailboxView::refresh_or_stop() {
  if (busy_) {
    session_->CancelListing();
    return;
  }
  error_bar_->setVisible(false);
  // Refresh is also how an account that failed comes back: the reason it
  // failed described one attempt, not the account.
  const auto index = account_combo_->currentIndex();
  if (index >= 0 && index < accounts_.size() &&
      (failed_.contains(accounts_.at(index).id) || !session_->Connected())) {
    const auto& id = accounts_.at(index).id;
    // A connection that dropped comes back where it was, not at the inbox.
    const auto folder =
        session_->AccountId() == id ? session_->Folder() : QString();
    unusable_.remove(id);
    failed_.remove(id);
    refresh_account_availability();
    open_selected_account_at(folder);
    return;
  }
  clear_details();
  search_edit_->clear();
  session_->Reload();
}

void EMailMailboxView::sync_refresh_button() {
  if (busy_) {
    refresh_button_->setIcon(QIcon(":/icons/button_cancel.png"));
    refresh_button_->setToolTip(tr("Stop"));
  } else {
    refresh_button_->setIcon(
        QIcon::fromTheme("view-refresh", QIcon(":/icons/refresh.png")));
    refresh_button_->setToolTip(tr("Check for new messages"));
  }
  // Icon only: a screen reader says what the tooltip says.
  refresh_button_->setAccessibleName(refresh_button_->toolTip());
}

// ---------------------------------------------------------------- accounts

void EMailMailboxView::load_accounts() {
  accounts_ = EMailAccountStore::ImapAccounts();
  main_stack_->setCurrentWidget(accounts_.isEmpty() ? empty_page_
                                                    : mailbox_page_);

  const QSignalBlocker blocker(account_combo_);
  account_combo_->clear();
  for (const auto& account : accounts_) {
    account_combo_->addItem(AccountLabel(account));
  }
  refresh_account_availability();
  account_combo_->setVisible(accounts_.size() > 1);

  // Where the user was last time; the default account is a statement about
  // sending, and is only the fallback.
  const auto remembered = EMailViewSetting(kAccountSetting, {}).toString();
  const auto preferred = EMailAccountStore::DefaultAccount().id;
  int start = -1;
  for (int i = 0; i < accounts_.size(); ++i) {
    if (unusable_.contains(accounts_.at(i).id)) continue;
    if (start < 0) start = i;
    if (accounts_.at(i).id == remembered) {
      start = i;
      break;
    }
    if (remembered.isEmpty() && accounts_.at(i).id == preferred) start = i;
  }
  if (start >= 0) account_combo_->setCurrentIndex(start);
}

void EMailMailboxView::refresh_account_availability() {
  auto* model = qobject_cast<QStandardItemModel*>(account_combo_->model());
  for (int i = 0; i < accounts_.size(); ++i) {
    const auto& account = accounts_.at(i);
    // Local configuration and the credential store only; nothing here
    // reaches the network.
    QString reason;
    if (account.imap.host.isEmpty()) {
      reason = tr("no server is configured");
    } else if (account.imap.username.isEmpty()) {
      reason = tr("no username is configured");
    } else if (!EMailCredentialStore::Has(account.id)) {
      reason = tr("no password is stored");
    }
    // A real failure outranks what is merely missing.
    if (unusable_.contains(account.id)) {
      reason = unusable_.value(account.id);
    } else if (!reason.isEmpty()) {
      unusable_.insert(account.id, reason);
    }

    const auto usable = reason.isEmpty();
    const auto retryable = !usable && failed_.contains(account.id);
    account_combo_->setItemText(
        i, usable ? AccountLabel(account)
                  : QString("%1: %2").arg(AccountLabel(account), reason));
    if (model != nullptr && model->item(i) != nullptr) {
      model->item(i)->setEnabled(usable || retryable);
    }
  }
}

void EMailMailboxView::open_selected_account() {
  open_selected_account_at({});
}

void EMailMailboxView::open_selected_account_at(const QString& folder) {
  clear_details();
  poll_timer_->stop();

  const auto index = account_combo_->currentIndex();
  if (index < 0 || index >= accounts_.size()) {
    session_->Close();
    set_status(accounts_.isEmpty()
                   ? QString()
                   : tr("No account can be opened. Check Settings, under "
                        "Mail Accounts."));
    return;
  }
  const auto& account = accounts_.at(index);
  if (unusable_.contains(account.id)) {
    session_->Close();
    set_status(tr("This account cannot be opened: %1.")
                   .arg(unusable_.value(account.id)));
    return;
  }

  // No prompt: a password is configuration, set in Settings.
  auto password = EMailCredentialStore::Load(account.id);
  if (!password || password->IsEmpty()) {
    unusable_.insert(account.id, tr("no password is stored"));
    refresh_account_availability();
    session_->Close();
    set_status(
        tr("No password is stored for this account. Set one in "
           "Settings, under Mail Accounts, then use Refresh."));
    return;
  }

  SetEMailViewSetting(kAccountSetting, account.id);
  session_->Open(account, std::move(password), folder);
  poll_timer_->start();
}

void EMailMailboxView::add_account() {
  // Saved at once: unlike the settings page, there is no Apply to wait for.
  const auto loaded = EMailAccountStore::LoadChecked();
  if (!loaded.MayStore()) {
    QMessageBox::warning(
        this, tr("Mail Accounts"),
        tr("The stored mail accounts could not be read by this version, so "
           "it will not change them. Use Settings, under Mail Accounts."));
    return;
  }

  EMailAccountWizard wizard(EMailAccountStore::NewAccountId(), loaded.accounts,
                            this, true);
  if (wizard.exec() != QDialog::Accepted) return;

  auto accounts = loaded.accounts;
  const auto account = wizard.Account();
  accounts.append(account);
  auto default_id = EMailAccountStore::StoredDefaultId();
  if (default_id.isEmpty() || wizard.MakeDefault()) default_id = account.id;
  EMailAccountStore::Store(accounts, default_id);
  if (const auto password = wizard.Password();
      password && !password->IsEmpty()) {
    EMailCredentialStore::Save(account.id, *password);
  }
  SetEMailViewSetting(kAccountSetting, account.id);

  unusable_.clear();
  failed_.clear();
  load_accounts();
  open_selected_account();
}

// ------------------------------------------------------------------- lists

void EMailMailboxView::refresh_folders() {
  // The searches kept for this account, after its folders.
  QList<EMailFolderTreeSearch> searches;
  for (int i = 0; i < saved_searches_.size(); ++i) {
    const auto& search = saved_searches_.at(i);
    if (search.account_id != session_->AccountId()) continue;
    searches.append(
        {i, search.name,
         search.all_folders
             ? tr("%1, in all folders").arg(search.query)
             : tr("%1, in %2").arg(search.query, folder_name(search.folder))});
  }
  folder_tree_->SetFolders(session_->AccountId(), session_->Folders(),
                           session_->Folder(), searches);
  refresh_folder_counts();
  sync_folders_button();
  apply_pending_show();
}

void EMailMailboxView::refresh_folder_counts() {
  folder_tree_->SetCounts(
      [this](const QString& path) { return session_->UnseenOf(path); });
  refresh_counts();
}

void EMailMailboxView::sync_folder_selection() {
  // A saved search stays selected while its results are shown.
  if (session_->Searching() && folder_tree_->CurrentSavedSearch() >= 0) return;
  // Rows from every folder are in none of them: no folder is current, so
  // choosing any one goes back to it.
  folder_tree_->SetCurrentFolder(
      session_->SearchesAllFolders() ? QString() : session_->Folder());
  sync_folders_button();
}

void EMailMailboxView::folder_chosen(const QString& path) {
  search_edit_->clear();
  clear_details();
  session_->SelectFolder(path);
  sync_folders_button();
}

void EMailMailboxView::save_search() {
  const auto query = search_edit_->text().trimmed();
  if (query.isEmpty() || session_->AccountId().isEmpty()) return;
  bool ok = false;
  const auto name = QInputDialog::getText(
      this, tr("Save Search"),
      scope_all_folders()
          ? tr("Name it. It is kept for this account, and searches all of its "
               "folders.")
          : tr("Name it. It is kept for this account, and runs in the folder "
               "it was saved in."),
      QLineEdit::Normal, query, &ok);
  if (!ok || name.trimmed().isEmpty()) return;
  saved_searches_.append({name.trimmed(), session_->AccountId(),
                          session_->Folder(), query, scope_all_folders()});
  SetEMailViewSetting(kSavedSearchesSetting,
                      EncodeSavedSearches(saved_searches_));
  refresh_folders();
}

void EMailMailboxView::run_saved_search(int index) {
  if (index < 0 || index >= saved_searches_.size()) return;
  const auto search = saved_searches_.at(index);
  clear_details();
  if (!search.all_folders) session_->SelectFolder(search.folder);
  {
    // The server is asked; the rows it answers are the ones shown.
    const QSignalBlocker text_blocker(search_edit_);
    const QSignalBlocker scope_blocker(scope_combo_);
    search_edit_->setText(search.query);
    scope_combo_->setCurrentIndex(search.all_folders ? 1 : 0);
    sync_search_placeholder();
  }
  proxy_->SetQuery({});
  session_->Search(search.query, search.all_folders);
}

void EMailMailboxView::remove_saved_search(int index) {
  if (index < 0 || index >= saved_searches_.size()) return;
  saved_searches_.removeAt(index);
  SetEMailViewSetting(kSavedSearchesSetting,
                      EncodeSavedSearches(saved_searches_));
  refresh_folders();
}

void EMailMailboxView::refresh_rows() {
  // The folder list follows the session, which may have chosen the folder.
  const bool all_folders = session_->SearchesAllFolders();
  bool recipients = false;
  QHash<QString, QString> names;
  for (const auto& folder : session_->Folders()) {
    if (folder.path == session_->Folder() && !all_folders) {
      recipients = folder.is_sent || folder.is_drafts;
    }
    // Beside rows from every folder, a folder is named with its parents.
    names.insert(folder.path, session_->FolderPathName(folder.path));
  }
  sync_folder_selection();

  // A row's id names a message within one listing only: what was found out
  // about the rows of another folder, or of an earlier search of every
  // folder, does not carry over.
  const auto listing = all_folders ? u"\n"_s : session_->Folder();
  const bool same_listing = model_listing_ == listing && !all_folders;
  // The user's selection, which may have moved on from the message shown.
  quint64 keep = 0;
  QList<quint64> also_selected;
  if (same_listing) {
    keep = selected_uid() != 0 ? selected_uid() : shown_uid_;
    also_selected = selected_uids();
  }
  if (!same_listing) {
    model_listing_ = listing;
    batch_all_.clear();
    batch_waiting_.clear();
  }

  // What the background checks found holds for the rows listed again; the
  // card's own answer about the message on show stays with it.
  EMailMessageListing table;
  table.rows = session_->Rows();
  table.dimmed = session_->Provisional();
  table.recipients = recipients;
  table.folder_names = names;
  for (const auto& row : table.rows) {
    auto check = session_->CheckOf(row.uid);
    if (same_listing && row.uid == shown_uid_ &&
        check.state == EMailRowCheck::State::kUNKNOWN) {
      check = model_->Check(row.uid);
    }
    if (check.state != EMailRowCheck::State::kUNKNOWN) {
      table.checks.insert(row.uid, check);
    }
  }
  // A search of every folder says where each row is: a column of the
  // table, or before the date on two lines.
  delegate_->SetShowFolder(all_folders);
  if (list_mode_ == EMailMailboxListMode::kTABLE) {
    const QScopedValueRollback guard(applying_columns_, true);
    message_view_->setColumnHidden(Model::kFOLDER, !all_folders);
  }
  {
    const QScopedValueRollback guard(restoring_selection_, true);
    model_->SetListing(std::move(table));
    if (model_->Threaded()) message_view_->expandAll();
  }
  sync_tab_marks();

  // The selection stays when the page around it reloads.
  select_uid(keep);
  if (also_selected.size() > 1) {
    const QScopedValueRollback guard(restoring_selection_, true);
    for (const auto uid : also_selected) {
      const auto at = proxy_->mapFromSource(model_->IndexOf(uid));
      if (!at.isValid()) continue;
      message_view_->selectionModel()->select(
          at, QItemSelectionModel::Select | QItemSelectionModel::Rows);
    }
  }
  if (selected_uid() == 0 && shown_uid_ != 0) clear_details();

  refresh_pager();
  refresh_list_notice();
  refresh_counts();
  if (!session_->Provisional() && !session_->Busy()) {
    const auto matches = static_cast<int>(session_->Rows().size());
    QString status;
    if (all_folders) {
      status =
          session_->SearchCapped()
              ? tr("Showing the newest %1 matches in all folders.").arg(matches)
              : tr("%n match(es) in all folders.", nullptr, matches);
    } else if (session_->Searching()) {
      status = session_->SearchCapped()
                   ? tr("Showing the first %1 matches.").arg(matches)
                   : tr("%n match(es) on the server.", nullptr, matches);
    }
    set_status(status);
  }
  apply_pending_show();
}

void EMailMailboxView::refresh_row_items(const QList<quint64>& uids) {
  QList<EMailMessageSummary> rows;
  for (const auto uid : uids) {
    if (const auto* row = session_->Row(uid); row != nullptr) {
      rows.append(*row);
    }
  }
  model_->UpdateRows(uids.isEmpty() ? session_->Rows() : rows);
  refresh_counts();
}

void EMailMailboxView::refresh_pager() {
  const bool paging = !session_->Searching() && !session_->Rows().isEmpty();
  previous_button_->setVisible(paging);
  next_button_->setVisible(paging);
  page_label_->setVisible(paging);
  previous_button_->setEnabled(session_->PageIndex() > 0);
  next_button_->setEnabled(session_->Remaining() > 0);
  page_label_->setText(
      paging ? tr("%1-%2 of %3")
                   .arg(session_->PageFirst())
                   .arg(session_->PageFirst() +
                        static_cast<int>(session_->Rows().size()) - 1)
                   .arg(session_->Total())
             : QString());
}

void EMailMailboxView::refresh_list_notice() {
  const bool empty = session_->Rows().isEmpty();
  const bool filtered_out = !empty && proxy_->rowCount({}) == 0;
  message_view_->setVisible(!empty && !filtered_out);
  list_notice_->setVisible(empty || filtered_out);
  if (filtered_out) {
    list_notice_->setText(
        tr("No message listed matches. Press Enter to ask the server."));
    return;
  }
  if (!empty) return;
  QString text;
  if (session_->Busy()) {
    text = tr("Loading...");
  } else if (!session_->Connected()) {
    text.clear();
  } else if (session_->SearchesAllFolders()) {
    text = tr("No message in any folder matches that search.");
  } else if (session_->Searching()) {
    text = tr("No message in this folder matches that search.");
  } else {
    text = tr("This folder is empty.");
  }
  list_notice_->setText(text);
}

void EMailMailboxView::refresh_counts() {
  const auto total = model_->RowCount();
  if (total == 0) {
    counts_segments_.clear();
    counts_label_->clear();
    return;
  }
  QStringList segments;
  const auto visible = proxy_->VisibleCount();
  segments.append(visible == total
                      ? tr("%n message(s)", nullptr, total)
                      : tr("%1 of %n message(s)", nullptr, total).arg(visible));
  const auto selected =
      message_view_->selectionModel()->selectedRows(Model::kSTATUS).size();
  if (selected > 1) segments.append(tr("%1 selected").arg(selected));
  if (const auto unread = model_->UnreadCount(); unread > 0) {
    segments.append(tr("%1 unread").arg(unread));
  }
  if (const auto verified = model_->VerifiedCount(); verified > 0) {
    segments.append(tr("%1 verified").arg(verified));
  }
  counts_segments_ = segments;
  fit_counts();
}

void EMailMailboxView::fit_counts() {
  // What the rest of the strip needs; whatever is happening in the middle
  // gives way first, then the least important counts, whole.
  int room = mailbox_page_->contentsRect().width();
  for (QWidget* widget : std::initializer_list<QWidget*>{
           busy_bar_, previous_button_, page_label_, next_button_}) {
    if (widget->isVisible()) room -= widget->sizeHint().width() + 8;
  }
  const QFontMetrics metrics(counts_label_->font());
  const auto separator = u"  ·  "_s;
  counts_label_->setText(EMailFitSegments(
      counts_segments_, separator, room - 16,
      [&metrics](const QString& text) {
        return metrics.horizontalAdvance(text) + 1;
      }));
}

void EMailMailboxView::restore_table() {
  folders_hidden_ = EMailViewSetting(kFoldersHiddenSetting, false).toBool();
  list_choice_ = qBound(0, EMailViewSetting(kListLayoutSetting, 0).toInt(), 2);
  card_choice_ = qBound(0, EMailViewSetting(kCardPlaceSetting, 0).toInt(), 2);

  restore_columns();
  // Sorting is the view's, in either layout.
  const auto sort = EMailViewSetting(kSortSetting, {}).toList();
  if (sort.size() == 2) {
    message_view_->sortByColumn(
        qBound(0, sort.at(0).toInt(), Model::kCOLUMN_COUNT - 1),
        sort.at(1).toInt() == Qt::AscendingOrder ? Qt::AscendingOrder
                                                 : Qt::DescendingOrder);
  } else {
    message_view_->sortByColumn(Model::kDATE, Qt::DescendingOrder);
  }

  auto* header = message_view_->header();
  // The table's columns are kept only while it is a table: two lines hide
  // all but one.
  const auto save = [this]() {
    if (applying_columns_ || list_mode_ != EMailMailboxListMode::kTABLE) {
      return;
    }
    schedule_layout_save(kSAVE_TABLE);
  };
  connect(header, &QHeaderView::sectionResized, this, save);
  connect(header, &QHeaderView::sectionMoved, this, save);
  connect(header, &QHeaderView::sortIndicatorChanged, this,
          [this, save](int column, Qt::SortOrder order) {
            SetEMailViewSetting(kSortSetting,
                                QVariantList{column, static_cast<int>(order)});
            save();
          });

  set_threaded(EMailViewSetting(kThreadsSetting, false).toBool());
}

void EMailMailboxView::restore_columns() {
  auto* header = message_view_->header();
  const auto sort_column = header->sortIndicatorSection();
  const auto sort_order = header->sortIndicatorOrder();
  const auto saved = EMailViewSetting(kTableSetting, {}).toByteArray();
  if (saved.isEmpty() || !header->restoreState(saved)) {
    for (int column = 0; column < Model::kCOLUMN_COUNT; ++column) {
      header->setSectionHidden(column, column == Model::kSIZE);
    }
    header->setSectionResizeMode(QHeaderView::Interactive);
    header->resizeSection(Model::kCORRESPONDENT, 180);
    header->resizeSection(Model::kDATE, 110);
    header->resizeSection(Model::kSIZE, 70);
    header->resizeSection(Model::kFOLDER, 120);
  }
  // Whatever was stored: the subject takes what is left, and the marks
  // are as wide as their glyphs.
  header->setSectionResizeMode(Model::kSUBJECT, QHeaderView::Stretch);
  for (const int column :
       {static_cast<int>(Model::kSTATUS), static_cast<int>(Model::kPROTECTION),
        static_cast<int>(Model::kATTACHMENT)}) {
    header->setSectionResizeMode(column, QHeaderView::Fixed);
  }
  header->resizeSection(Model::kSTATUS, 48);
  header->resizeSection(Model::kPROTECTION, 28);
  header->resizeSection(Model::kATTACHMENT, 28);
  header->setSectionHidden(Model::kSUBJECT, false);
  // A search of every folder says where each message is.
  header->setSectionHidden(Model::kFOLDER, !session_->SearchesAllFolders());
  if (sort_column >= 0) header->setSortIndicator(sort_column, sort_order);
}

void EMailMailboxView::fill_show_menu(QMenu* menu) {
  auto* header = message_view_->header();
  const auto add = [this, menu, header](int column, const QString& title) {
    auto* action = menu->addAction(title);
    action->setCheckable(true);
    action->setChecked(!header->isSectionHidden(column));
    connect(action, &QAction::toggled, this, [this, header, column](bool on) {
      header->setSectionHidden(column, !on);
      SetEMailViewSetting(kTableSetting, header->saveState());
    });
  };
  add(Model::kSTATUS, tr("Status"));
  add(Model::kCORRESPONDENT,
      model_->ShowRecipients() ? tr("Recipients") : tr("Sender"));
  add(Model::kDATE, tr("Date"));
  add(Model::kSIZE, tr("Size"));
  add(Model::kPROTECTION, tr("OpenPGP"));
  add(Model::kATTACHMENT, tr("Attachments"));
}

void EMailMailboxView::set_threaded(bool threaded) {
  const auto keep = shown_uid_ != 0 ? shown_uid_ : selected_uid();
  {
    const QScopedValueRollback guard(restoring_selection_, true);
    model_->SetThreaded(threaded);
    message_view_->setRootIsDecorated(threaded);
    if (threaded) message_view_->expandAll();
  }
  SetEMailViewSetting(kThreadsSetting, threaded);
  select_uid(keep);
  refresh_counts();
}

void EMailMailboxView::select_uid(quint64 uid) {
  const QScopedValueRollback guard(restoring_selection_, true);
  auto* selection = message_view_->selectionModel();
  const auto at = proxy_->mapFromSource(model_->IndexOf(uid));
  if (uid == 0 || !at.isValid()) {
    selection->clear();
    return;
  }
  selection->setCurrentIndex(
      at, QItemSelectionModel::ClearAndSelect | QItemSelectionModel::Rows);
  message_view_->scrollTo(at);
}

void EMailMailboxView::sync_tab_marks() {
  auto* registry = EMailTabRegistry::Instance();
  QSet<quint64> uids;
  if (session_->SearchesAllFolders()) {
    // Each row in its own folder, under its server UID.
    QHash<QString, QSet<quint64>> by_folder;
    for (const auto& row : session_->Rows()) {
      const auto ref = session_->RefOf(row.uid);
      if (!by_folder.contains(ref.folder)) {
        by_folder.insert(ref.folder,
                         registry->InTabs(ref.account_id, ref.folder));
      }
      if (by_folder.value(ref.folder).contains(ref.uid)) uids.insert(row.uid);
    }
  } else {
    uids = registry->InTabs(session_->AccountId(), session_->Folder());
  }
  model_->SetInTabs(uids);
  if (shown_uid_ != 0) card_->SetInTab(uids.contains(shown_uid_));
}

void EMailMailboxView::ShowMessage(const EMailMailboxRef& message) {
  int index = -1;
  for (int i = 0; i < accounts_.size(); ++i) {
    if (accounts_.at(i).id == message.account_id) index = i;
  }
  if (index < 0 || !message.IsValid()) {
    set_status(tr("The account this message is in is no longer set up."));
    return;
  }
  pending_show_ = message;
  // The filter could hide it.
  if (!search_edit_->text().isEmpty()) search_edit_->clear();
  if (account_combo_->currentIndex() != index) {
    // Opens the account; the rest follows once its folders are listed.
    account_combo_->setCurrentIndex(index);
    return;
  }
  if (!session_->Connected() && !session_->Busy()) {
    // Its connection was lost: connect again, and show it once listed.
    open_selected_account_at(message.folder);
    return;
  }
  apply_pending_show();
}

void EMailMailboxView::NotifyChanged(const QString& account_id,
                                     const QString& folder) {
  if (account_id != session_->AccountId() || folder != session_->Folder() ||
      session_->Searching()) {
    return;
  }
  session_->Reload();
}

void EMailMailboxView::apply_pending_show() {
  if (!pending_show_ || !session_->Connected()) return;
  if (pending_show_->account_id != session_->AccountId()) return;

  const auto& wanted = *pending_show_;
  if (session_->Folder() != wanted.folder) {
    for (const auto& folder : session_->Folders()) {
      if (folder.path != wanted.folder) continue;
      clear_details();
      session_->SelectFolder(folder.path);
      return;
    }
    pending_show_.reset();
    set_status(tr("The folder this message was in is no longer there."));
    return;
  }
  if (session_->Busy()) return;

  const auto uid = wanted.uid;
  const bool recreated = wanted.uid_validity != 0 &&
                         session_->UidValidity() != 0 &&
                         wanted.uid_validity != session_->UidValidity();
  pending_show_.reset();
  if (recreated || session_->Row(uid) == nullptr) {
    set_status(recreated ? tr("The folder was re-created on the server, so "
                              "this message cannot be found by its place.")
                         : tr("The message is not on this page of the "
                              "folder."));
    return;
  }
  // Selected by the view itself, so shown here: a user's click would have
  // shown it through selection_changed().
  select_uid(uid);
  show_selected();
  selection_changed();
  message_view_->setFocus();
}

auto EMailMailboxView::shown_ref() const -> EMailMailboxRef {
  return session_->RefOf(shown_uid_);
}

auto EMailMailboxView::in_drafts(const QString& folder) const -> bool {
  for (const auto& info : session_->Folders()) {
    if (info.path == folder) return info.is_drafts;
  }
  return false;
}

auto EMailMailboxView::folder_name(const QString& folder) const -> QString {
  return session_->FolderPathName(folder);
}

auto EMailMailboxView::scope_all_folders() const -> bool {
  return scope_combo_ != nullptr && scope_combo_->currentIndex() == 1;
}

void EMailMailboxView::sync_search_placeholder() {
  search_edit_->setPlaceholderText(
      scope_all_folders()
          ? tr("Filter what is listed, or press Enter to search all folders")
          : tr("Filter this page, or press Enter to search the folder"));
}

void EMailMailboxView::set_status(const QString& text) {
  status_label_->setText(text);
  // Where the strip is too narrow for it, it can still be read.
  status_label_->setToolTip(text);
}

void EMailMailboxView::show_error(const MailError& error) {
  // A failure that retrying cannot fix marks the account; a transient one
  // does not, since the account is fine and the network was not.
  const auto id = session_->AccountId();
  QString reason;
  switch (error.category) {
    case MailErrorCategory::kAUTH:
      reason = tr("the password was refused");
      break;
    case MailErrorCategory::kDNS:
      reason = tr("the server was not found");
      break;
    case MailErrorCategory::kTLS_HANDSHAKE:
    case MailErrorCategory::kTLS_EXPIRED:
    case MailErrorCategory::kTLS_HOSTNAME:
    case MailErrorCategory::kTLS_REQUIRED:
      reason = tr("the secure connection was refused");
      break;
    default:
      break;
  }
  if (!reason.isEmpty() && !id.isEmpty()) {
    unusable_.insert(id, reason);
    failed_.insert(id);
    refresh_account_availability();
  }

  if (error.category == MailErrorCategory::kCANCELLED) {
    set_status(tr("Stopped."));
    return;
  }
  set_status({});
  // Said above the list, where the answer was to be, with the details for
  // those who want them.
  error_text_->setText(error.title);
  auto details = error.detail;
  if (!error.protocol_detail.isEmpty()) {
    if (!details.isEmpty()) details += u"\n\n"_s;
    details += error.protocol_detail;
  }
  error_text_->setToolTip(EMailPlainTip(details));
  error_bar_->setVisible(true);
}

// ----------------------------------------------------------------- details

auto EMailMailboxView::selected_uid() const -> quint64 {
  auto* selection = message_view_->selectionModel();
  const auto current = selection->currentIndex();
  if (!current.isValid() ||
      !selection->isRowSelected(current.row(), current.parent())) {
    return 0;
  }
  return current.data(Model::kUidRole).toULongLong();
}

auto EMailMailboxView::selected_row() const -> const EMailMessageSummary* {
  return session_->Row(selected_uid());
}

auto EMailMailboxView::selected_uids() const -> QList<quint64> {
  QList<quint64> uids;
  for (const auto& index :
       message_view_->selectionModel()->selectedRows(Model::kSTATUS)) {
    uids.append(index.data(Model::kUidRole).toULongLong());
  }
  return uids;
}

void EMailMailboxView::schedule_selection_changed() {
  if (restoring_selection_ || selection_queued_) return;
  selection_queued_ = true;
  QTimer::singleShot(0, this, [this]() {
    selection_queued_ = false;
    selection_changed();
  });
}

void EMailMailboxView::selection_changed() {
  if (restoring_selection_) return;
  refresh_counts();
  // One message or several: the Operations menu offers different things.
  NotifyOpsChanged();
  const int selected = static_cast<int>(
      message_view_->selectionModel()->selectedRows(Model::kSTATUS).size());
  if (selected > 1) {
    // Several messages: there is no one message to describe.
    if (shown_uid_ != 0 || fetch_request_ != 0) clear_details();
    select_timer_->stop();
    show_details_notice(tr("%n message(s) selected.", nullptr, selected));
    return;
  }
  const auto uid = selected_uid();
  if (uid != 0 && uid == shown_uid_) return;
  // The card still describes the message left until the next one is shown;
  // the Status Panel and the Operations menu are about the selection.
  if (shown_uid_ != 0) NotifySubjectChanged();
  select_timer_->start();
}

void EMailMailboxView::show_selected() {
  const auto* row = selected_row();
  if (row == nullptr) {
    clear_details();
    return;
  }
  if (row->uid == shown_uid_ && (!shown_.isEmpty() || fetch_request_ != 0)) {
    return;
  }

  clear_details();
  shown_uid_ = row->uid;
  // What the listing says is shown at once; the rest follows the download.
  card_->ShowRow(*row, where_text(session_->RefOf(row->uid).folder));
  card_->SetInTab(
      model_->IndexOf(row->uid).data(EMailMessageModel::kInTabRole).toBool());
  details_stack_->setCurrentWidget(card_);
  if (row->TooLarge()) {
    card_->SetUnavailable(
        tr("This message is too large for this application to open."));
    return;
  }

  card_->SetDownloading(-1);
  fetch_request_ = session_->Fetch(row->uid);
}

void EMailMailboxView::show_message(quint64 request, quint64 uid,
                                    const QByteArray& raw) {
  if (request != fetch_request_ || uid != shown_uid_) return;
  fetch_request_ = 0;
  if (raw.isEmpty()) {
    card_->SetUnavailable(tr("That message came back empty."));
    return;
  }

  shown_ = raw;
  // The card reads it off this thread; message_read() goes on from there.
  card_->SetMessage(shown_);

  // Asked to open before it had arrived.
  if (open_when_fetched_ == uid) {
    open_when_fetched_ = 0;
    open_shown_in_tab();
  }
}

void EMailMailboxView::message_read() {
  if (shown_.isEmpty()) return;
  sync_shown_check();
  // The Operations menu now has something to work on.
  NotifyOpsChanged();
  // Signatures are checked as they are shown, for the card and the table.
  if (card_->Signed()) verify_shown();
}

void EMailMailboxView::show_details_notice(const QString& text) {
  details_notice_->setText(text);
  details_stack_->setCurrentWidget(details_notice_page_);
}

void EMailMailboxView::clear_details() {
  select_timer_->stop();
  open_when_fetched_ = 0;
  const bool had_subject = !shown_.isEmpty() || shown_uid_ != 0;

  // Only the message on screen is kept: what was shown before, and what was
  // decrypted from it, goes before the next one is fetched.
  // A check of the card's that will not be answered now is not left showing.
  if (shown_uid_ != 0 &&
      model_->Check(shown_uid_).state == EMailRowCheck::State::kPENDING) {
    model_->SetCheck(shown_uid_, session_->CheckOf(shown_uid_));
  }
  card_->Clear();
  if (!shown_.isEmpty()) shown_.fill('\0');
  shown_.clear();
  shown_uid_ = 0;
  fetch_request_ = 0;
  ++token_;
  show_details_notice(tr("Select a message to see what it is."));

  // A report in the Status Panel was about the message that has gone.
  if (had_subject) NotifySubjectChanged();
}

void EMailMailboxView::mark_shown_seen() {
  if (shown_uid_ == 0) return;
  const auto* row = session_->Row(shown_uid_);
  if (row != nullptr && !row->seen) {
    session_->SetFlags({shown_uid_}, EMailFlag::kSEEN, true);
  }
}

void EMailMailboxView::verify_shown() {
  if (shown_.isEmpty()) return;
  card_->SetChecking(true);
  sync_shown_check();
  // The answer is for the badge only; the Status Panel stays the
  // Operations menu's.
  // Only the latest: one asked before a key was imported may finish after.
  const auto request = ++verify_request_;
  VerifyEMLMessageAsync(
      shown_, this,
      [this, token = token_,
       request](const std::optional<EMailVerificationResult>& result) {
        if (token != token_ || request != verify_request_) return;
        card_->SetVerification(result ? EncodeVerificationPayload(*result)
                                      : QByteArray());
        sync_shown_check();
      });
}

void EMailMailboxView::sync_shown_check() {
  using S = EMailRowCheck::State;
  if (shown_uid_ == 0) return;
  const auto check = card_->RowCheck();
  // The card knowing nothing yet says nothing against the background's
  // answer; its checking shows only where there is no answer.
  if (check.state == S::kUNKNOWN) return;
  if (check.state == S::kPENDING) {
    if (session_->CheckOf(shown_uid_).state == S::kUNKNOWN) {
      model_->SetCheck(shown_uid_, check);
    }
    return;
  }
  session_->SetCheck(shown_uid_, check);
  model_->SetCheck(shown_uid_, check);
  refresh_counts();
}

auto EMailMailboxView::where_text(const QString& folder) const -> QString {
  const auto name = folder_name(folder);
  for (const auto& account : accounts_) {
    if (account.id == session_->AccountId()) {
      return u"%1  ·  %2"_s.arg(name, AccountLabel(account));
    }
  }
  return name;
}

void EMailMailboxView::NotifyKeyringChanged() {
  // A key imported, or a profile switched: who signed and who can decrypt
  // are questions about the keyring, and are asked again.
  session_->RecheckKeys();
  if (shown_.isEmpty()) return;
  // The answer comes back through SignalKeysRefreshed.
  card_->RefreshKeys();
  if (card_->Signed()) verify_shown();
}

// ---------------------------------------------------------- page interface

void EMailMailboxView::Opened(const QCborMap& /*args*/) {
  // Opened again: showEvent() looks for new mail.
  if (opened_once_) return;
  opened_once_ = true;
  open_selected_account();
}

void EMailMailboxView::WipeContent() { clear_details(); }

auto EMailMailboxView::CryptoOperations() const -> std::optional<uint32_t> {
  const auto selected = selected_uids();
  if (selected.size() > 1) {
    // Several messages: only Verify, which is carried out here, on each.
    for (const auto uid : selected) {
      const auto* row = session_->Row(uid);
      if (row != nullptr && row->protection == EMailListedProtection::kSIGNED) {
        return GF_CRYPTO_OP_VERIFY;
      }
    }
    return 0U;
  }
  if (shown_.isEmpty() || selected_uid() != shown_uid_) return std::nullopt;
  return card_->CryptoOperations();
}

auto EMailMailboxView::CryptoSubject() const -> std::optional<Subject> {
  // Not the message the selection has just left.
  if (shown_.isEmpty() || selected_uid() != shown_uid_) return std::nullopt;
  return Subject{shown_, token_};
}

void EMailMailboxView::ApplyOutput(quint64 token, const QByteArray& bytes) {
  // About a message no longer on screen, or the failure echo: an operation
  // that did not work hands the input back unchanged.
  if (token != token_ || bytes.isEmpty() || bytes == shown_) return;

  // Read in a tab of its own, like every message; the Mailbox keeps showing
  // what was received, and the server's copy is not touched. The operation
  // hands it back under its envelope already; putting it there again changes
  // nothing and keeps an older answer readable. The tab opens before the Host
  // writes its report, so the report is shown beside it.
  //
  //
  // The Host hands over the verification, when there is one, right after
  // this, so the tab opens on the next turn of the event loop, with it.
  if (!decrypted_pending_.isEmpty()) decrypted_pending_.fill('\0');
  decrypted_pending_ = DecryptedUnderEnvelope(shown_, bytes);
  decrypted_verification_.clear();
  mark_shown_seen();
  QTimer::singleShot(0, this, &EMailMailboxView::open_decrypted);
}

void EMailMailboxView::open_decrypted() {
  if (decrypted_pending_.isEmpty()) return;
  auto decrypted = std::exchange(decrypted_pending_, {});

  // Linked to its account and folder for the origin line, Reply and the
  // verdict, but not as the message the folder holds: that is the received
  // copy, which Open in a Tab shows.
  const auto ref = shown_ref();
  const auto* row = session_->Row(shown_uid_);
  EMailTabOrigin origin;
  origin.message_id = row != nullptr ? row->message_id : QString();
  origin.account_id = ref.account_id;
  origin.where = where_text(ref.folder);
  origin.verification = std::exchange(decrypted_verification_, {});

  // One tab per message, as Open in a Tab keeps it: decrypting the same
  // message again shows the tab it is already in.
  const auto key = ref.Key();
  const QPointer<EMailMailboxView> self(this);
  auto open = [self, key, origin](QByteArray bytes) {
    if (!origin.message_id.isEmpty()) {
      EMailTabRegistry::Instance()->Expect(origin);
    }
    EMailOpenAsTab(bytes, self.data(), [self, key](qint64 document) {
      if (self) self->decrypted_tabs_.insert(key, document);
    });
    bytes.fill('\0');
  };

  const auto document = decrypted_tabs_.value(key);
  if (document == 0) {
    open(std::move(decrypted));
    return;
  }
  EMailFocusTab(document, this,
                [open, decrypted = std::move(decrypted)](bool shown) mutable {
                  // Closed since: open it again.
                  if (!shown) open(decrypted);
                  decrypted.fill('\0');
                });
}

auto EMailMailboxView::CryptoRequested(uint32_t op) -> bool {
  const auto selected = selected_uids();
  if (op != GF_CRYPTO_OP_VERIFY || selected.size() < 2) return false;

  QList<quint64> signed_uids;
  for (const auto uid : selected) {
    const auto* row = session_->Row(uid);
    if (row != nullptr && row->protection == EMailListedProtection::kSIGNED) {
      signed_uids.append(uid);
    }
  }
  if (signed_uids.isEmpty()) {
    set_status(tr("None of the selected messages is signed."));
    return true;
  }

  batch_all_ = signed_uids;
  batch_waiting_ = QSet<quint64>(signed_uids.cbegin(), signed_uids.cend());
  session_->CheckNow(signed_uids);
  // Those already answered are not asked again.
  for (const auto uid : signed_uids) {
    if (!session_->CheckQueued(uid)) batch_waiting_.remove(uid);
  }
  if (batch_waiting_.isEmpty()) {
    report_batch();
  } else {
    const int waiting = static_cast<int>(batch_waiting_.size());
    set_status(tr("Verifying %n message(s)...", nullptr, waiting));
  }
  return true;
}

void EMailMailboxView::report_batch() {
  using S = EMailRowCheck::State;
  int good = 0;
  int bad = 0;
  int missing = 0;
  int other = 0;
  for (const auto uid : batch_all_) {
    switch (session_->CheckOf(uid).state) {
      case S::kGOOD:
        ++good;
        break;
      case S::kBAD:
        ++bad;
        break;
      case S::kKEY_MISSING:
        ++missing;
        break;
      default:
        ++other;
        break;
    }
  }
  QStringList parts;
  if (good > 0) parts << tr("%n with a good signature", nullptr, good);
  if (bad > 0) parts << tr("%n with a bad signature", nullptr, bad);
  if (missing > 0) {
    parts << tr("%n whose signer's key is missing", nullptr, missing);
  }
  if (other > 0) parts << tr("%n with a caveat or not checked", nullptr, other);
  const int verified = static_cast<int>(batch_all_.size());
  set_status(tr("Verified %n signed message(s): %1.", nullptr, verified)
                 .arg(parts.join(u", "_s)));
  batch_all_.clear();
}

void EMailMailboxView::ApplyVerification(quint64 token,
                                         const QByteArray& json) {
  if (token != token_) return;
  // About the decryption on its way to a tab: the tab starts from it too.
  if (!decrypted_pending_.isEmpty()) decrypted_verification_ = json;
  card_->SetVerification(json);
  sync_shown_check();
}

// ----------------------------------------------------------------- actions

void EMailMailboxView::fill_message_menu(QMenu* menu) {
  const auto uids = selected_uids();
  const auto* row = selected_row();
  if (row == nullptr && !uids.isEmpty()) row = session_->Row(uids.first());
  const bool any = row != nullptr;
  const bool one = any && uids.size() <= 1;

  auto* seen = menu->addAction(any && !row->seen ? tr("Mark as Read")
                                                 : tr("Mark as Unread"));
  seen->setEnabled(any);
  connect(seen, &QAction::triggered, this, &EMailMailboxView::toggle_seen);

  auto* flag =
      menu->addAction(QIcon(":/icons/flag.png"),
                      any && row->flagged ? tr("Remove Flag") : tr("Flag"));
  flag->setEnabled(any);
  connect(flag, &QAction::triggered, this, &EMailMailboxView::toggle_flagged);

  menu->addSeparator();
  auto* open = menu->addAction(QIcon(":/icons/email-open.png"), tr("Open"));
  open->setShortcut(QKeySequence(Qt::Key_Return));
  open->setEnabled(one && !row->TooLarge());
  connect(open, &QAction::triggered, this, &EMailMailboxView::open_in_tab);

  menu->addSeparator();
  auto* copy_subject = menu->addAction(tr("Copy Subject"));
  copy_subject->setEnabled(one && !row->subject.isEmpty());
  auto* copy_sender = menu->addAction(tr("Copy Sender"));
  copy_sender->setEnabled(one && !row->from.isEmpty());
  auto* copy_id = menu->addAction(tr("Copy Message-ID"));
  copy_id->setEnabled(one && !row->message_id.isEmpty());
  if (any) {
    const auto subject = row->subject;
    const auto from = row->from;
    const auto message_id = row->message_id;
    connect(copy_subject, &QAction::triggered, this,
            [subject]() { QApplication::clipboard()->setText(subject); });
    connect(copy_sender, &QAction::triggered, this,
            [from]() { QApplication::clipboard()->setText(from); });
    connect(copy_id, &QAction::triggered, this,
            [message_id]() { QApplication::clipboard()->setText(message_id); });
  }
}

void EMailMailboxView::toggle_seen() {
  // The selection follows the row the menu was opened on.
  const auto uids = selected_uids();
  const auto* row = selected_row();
  if (row == nullptr && !uids.isEmpty()) row = session_->Row(uids.first());
  if (row == nullptr) return;
  session_->SetFlags(uids, EMailFlag::kSEEN, !row->seen);
}

void EMailMailboxView::toggle_flagged() {
  const auto uids = selected_uids();
  const auto* row = selected_row();
  if (row == nullptr && !uids.isEmpty()) row = session_->Row(uids.first());
  if (row == nullptr) return;
  session_->SetFlags(uids, EMailFlag::kFLAGGED, !row->flagged);
}

void EMailMailboxView::open_in_tab() {
  const auto* row = selected_row();
  if (row == nullptr) return;
  if (row->TooLarge()) {
    set_status(tr("This message is too large for this application to open."));
    return;
  }
  if (row->uid == shown_uid_ && !shown_.isEmpty()) {
    open_shown_in_tab();
    return;
  }

  // Not here yet: download it now rather than after the selection's pause,
  // and open it when it arrives.
  const auto uid = row->uid;
  if (uid != shown_uid_ || fetch_request_ == 0) {
    select_timer_->stop();
    show_selected();
  }
  open_when_fetched_ = uid;
}

void EMailMailboxView::open_shown_in_tab() {
  if (shown_.isEmpty()) return;

  // One tab per message: opening it again shows the tab it is already in.
  auto* registry = EMailTabRegistry::Instance();
  const auto ref = shown_ref();
  const auto* row = session_->Row(shown_uid_);

  EMailTabOrigin origin;
  origin.message = ref;
  origin.message_id = row != nullptr ? row->message_id : QString();
  origin.is_draft = in_drafts(ref.folder);
  origin.account_id = ref.account_id;
  origin.where = where_text(ref.folder);
  origin.verification = card_->VerificationPayload();

  const QPointer<EMailMailboxView> self(this);
  const auto bytes = shown_;
  auto open = [self, ref, origin, bytes]() {
    EMailTabRegistry::Instance()->Expect(origin);
    EMailOpenAsTab(bytes, self, [ref](qint64 document) {
      EMailTabRegistry::Instance()->BindDocument(ref, document);
    });
  };

  mark_shown_seen();
  const auto document = registry->DocumentOf(ref);
  if (document == 0) {
    open();
    return;
  }
  EMailFocusTab(document, this, [open](bool shown) {
    // Closed since: open it again.
    if (!shown) open();
  });
}

void EMailMailboxView::write_message() {
  // Written with the account on show: Save Draft puts it in its Drafts.
  if (!session_->AccountId().isEmpty()) {
    EMailTabOrigin origin;
    origin.account_id = session_->AccountId();
    EMailTabRegistry::Instance()->Expect(origin);
  }
  Commands().Invoke<gf::cmd::host::DocumentNew>(
      {u"email"_s, u"untitled.eml"_s});
}
