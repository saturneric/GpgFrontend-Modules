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
#include <QAction>
#include <QActionGroup>
#include <QApplication>
#include <QCborArray>
#include <QCborMap>
#include <QClipboard>
#include <QDrag>
#include <QEvent>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QLocale>
#include <QMenu>
#include <QMessageBox>
#include <QMimeData>
#include <QPointer>
#include <QProgressBar>
#include <QPushButton>
#include <QScopedValueRollback>
#include <QShortcut>
#include <QStackedWidget>
#include <QStyleOptionToolButton>
#include <QStylePainter>
#include <QTimer>
#include <QToolButton>
#include <QTreeView>
#include <QVBoxLayout>
#include <algorithm>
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
#include "EMailOutgoing.h"
#include "EMailPageView.h"
#include "EMailSendDialog.h"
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
    drag->setPixmap(QIcon(kEMailIconEnvelope).pixmap(32));
    drag->exec(Qt::CopyAction);
  }
};

/// How long a selection rests before its message is downloaded, so moving
/// through the list with the keyboard does not fetch every row passed.
constexpr int kSelectDelayMs = 250;
/// How often an open Mailbox asks whether its folder has changed.
constexpr int kPollIntervalMs = 2 * 60 * 1000;
/// How long a dropped connection waits before it is opened again unasked.
constexpr int kReconnectDelayMs = 3000;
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
/// A message opened to read replaces the one opened before it.
constexpr auto kOneReadingTabSetting = "mailbox/one_reading_tab";
constexpr auto kSavedSearchesSetting = "mailbox/saved_searches";
/// The user's choices, 0 for leaving it to the width: see LayoutChoice.
constexpr auto kListLayoutSetting = "mailbox/list_layout";
constexpr auto kCardPlaceSetting = "mailbox/card_place";
constexpr auto kFoldersHiddenSetting = "mailbox/folders_hidden";
/// How far each folder had been read: {"account": {"folder": "v:uid"}}.
/// Where older builds kept it; it is in the account's cache now.
constexpr auto kVisitedSetting = "mailbox/visited";
/// Coming back to the window asks for new mail at most this often.
constexpr qint64 kActivationPollMs = 30 * 1000;

/// The card's width beside the list, until the user moves it.
constexpr int kCardWidth = 320;
constexpr int kFoldersWidth = 188;

/// A layout the width decides, or one the user fixed.
enum LayoutChoice : uint8_t { kAUTOMATIC = 0, kFIRST = 1, kSECOND = 2 };
/// Until the user picks another in View: the messages as a table, the card
/// under it.
constexpr int kDefaultListChoice = kSECOND;
constexpr int kDefaultCardChoice = kSECOND;

using Model = EMailMessageModel;

/// Every Mailbox page alive, for news about the keyring.
auto LiveMailboxes() -> QList<QPointer<EMailMailboxView>>& {
  static QList<QPointer<EMailMailboxView>> views;
  return views;
}

auto AccountLabel(const MailAccountConfig& account) -> QString {
  return account.Label().isEmpty() ? account.imap.host : account.Label();
}

/// Radio marks for one filling of @p menu; dropped when it is filled again.
auto ChoiceGroup(QMenu* menu) -> QActionGroup* {
  auto* group = new QActionGroup(menu);
  QObject::connect(menu, &QMenu::aboutToShow, group, &QObject::deleteLater);
  return group;
}

/// How far @p folder of @p account was read. The account's cache keeps it,
/// encrypted and gone with the account; what an older build left in the
/// settings is moved there the first time it is asked for.
auto VisitMarkOf(const QString& account, const QString& folder) -> QString {
  auto& cache = EMailMailboxCache::Of(account);
  if (!cache.HasVisitMarks()) {
    auto stored = EMailViewSetting(kVisitedSetting, {}).toMap();
    if (stored.contains(account)) {
      const auto marks = stored.take(account).toMap();
      for (auto it = marks.cbegin(); it != marks.cend(); ++it) {
        cache.PutVisitMark(it.key(), it.value().toString());
      }
      cache.Save();
      SetEMailViewSetting(kVisitedSetting, stored);
    }
  }
  return cache.VisitMark(folder);
}

}  // namespace

/// The account the Mailbox shows, above its folders: the name, the address
/// under it in the muted colour, and an arrow for the menu that switches.
class EMailAccountHeader : public QToolButton {
 public:
  explicit EMailAccountHeader(QWidget* parent) : QToolButton(parent) {
    setAutoRaise(true);
    setPopupMode(QToolButton::InstantPopup);
    setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Fixed);
  }

  void SetAccount(const QString& name, const QString& address) {
    name_ = name;
    address_ = address;
    updateGeometry();
    update();
  }

  [[nodiscard]] auto sizeHint() const -> QSize override {
    int height = QFontMetrics(name_font()).height();
    if (!address_.isEmpty()) height += fontMetrics().height();
    return {kFoldersWidth, height + (2 * kPadding)};
  }

  [[nodiscard]] auto minimumSizeHint() const -> QSize override {
    return {0, sizeHint().height()};
  }

 protected:
  void paintEvent(QPaintEvent* /*event*/) override {
    QStylePainter painter(this);
    QStyleOptionToolButton option;
    initStyleOption(&option);
    // The panel only: the style's own menu arrow sits in a corner.
    option.text.clear();
    option.icon = QIcon();
    option.features &= ~QStyleOptionToolButton::HasMenu;
    painter.drawComplexControl(QStyle::CC_ToolButton, option);

    const auto direction = layoutDirection();
    const auto box = rect().adjusted(kPadding, kPadding, -kPadding, -kPadding);
    QStyleOption arrow;
    arrow.initFrom(this);
    arrow.rect = QStyle::visualRect(
        direction, rect(),
        QRect(box.right() - kArrow + 1, box.center().y() - (kArrow / 2), kArrow,
              kArrow));
    painter.drawPrimitive(QStyle::PE_IndicatorArrowDown, arrow);

    const int width = std::max(0, box.width() - kArrow - kPadding);
    const auto align =
        QStyle::visualAlignment(direction, Qt::AlignLeft | Qt::AlignVCenter);
    const auto line = [&](const QString& text, const QFont& font,
                          const QColor& color, int top) {
      const QFontMetrics metrics(font);
      painter.setFont(font);
      painter.setPen(color);
      painter.drawText(
          QStyle::visualRect(direction, rect(),
                             QRect(box.left(), top, width, metrics.height())),
          static_cast<int>(align),
          metrics.elidedText(text, Qt::ElideRight, width));
      return metrics.height();
    };
    const int top =
        box.top() + line(name_, name_font(),
                         palette().color(QPalette::ButtonText), box.top());
    if (!address_.isEmpty()) {
      line(address_, font(), gf::ui::MutedColor(this), top);
    }
  }

 private:
  static constexpr int kPadding = 4;
  static constexpr int kArrow = 8;

  [[nodiscard]] auto name_font() const -> QFont {
    auto bold = font();
    bold.setBold(true);
    return bold;
  }

  QString name_;
  QString address_;
};

void EMailMailboxNotifyKeyringChanged() {
  // The keyring is refreshed on a worker thread; the views live on this one.
  QMetaObject::invokeMethod(
      qApp,
      []() {
        // Whether or not a Mailbox is open: what was found with the old
        // keyring is asked again on the next visit.
        EMailMailboxCache::KeyringChanged();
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

void EMailMailboxNotifySent(const QString& account_id, const QString& note) {
  auto& views = LiveMailboxes();
  views.removeAll(QPointer<EMailMailboxView>());
  for (const auto& view : views) view->NotifySent(account_id, note);
}

void EMailMailboxNotifyAccountsChanged() {
  auto& views = LiveMailboxes();
  views.removeAll(QPointer<EMailMailboxView>());
  for (const auto& view : views) view->NotifyAccountsChanged();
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
            // After the listing, not after the folders that start the next
            // one straight away; and not after one that failed with the link,
            // as connecting again also ends by clearing the strip.
            if (!busy && !held_status_.isEmpty()) {
              QTimer::singleShot(0, this, [this]() {
                if (busy_ || !session_->Connected()) return;
                set_status(std::exchange(held_status_, {}));
              });
            }
            refresh_list_notice();
            if (!busy) apply_pending_show();
          });
  connect(session_, &EMailMailboxSession::SignalFoldersChanged, this, [this]() {
    // Connected again: the next drop may be retried unasked too. Not for the
    // folders the cache shows while connecting.
    if (session_->Connected()) reconnect_spent_ = false;
    refresh_folders();
  });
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
            // Only a lost link is followed by a listing, connecting again.
            if (error.connection_lost) held_status_ = status_label_->text();
          });
  connect(session_, &EMailMailboxSession::SignalMoved, this,
          [this](int count, const QString& target) {
            set_status(tr("Moved %Ln message(s) to %1.", nullptr, count)
                           .arg(folder_name(target)));
          });
  connect(session_, &EMailMailboxSession::SignalMoveFailed, this,
          [this](const MailError& error) {
            retake_selection_ = taken_uids_;
            set_status(error.copied_not_removed
                           ? tr("Copied, but not removed from this folder: %1")
                                 .arg(EMailWhyRefused(error))
                           : tr("Nothing was moved: %1")
                                 .arg(EMailWhyRefused(error)));
            // The folder is listed again, to show what is still there.
            held_status_ = status_label_->text();
          });
  connect(session_, &EMailMailboxSession::SignalDeleted, this,
          [this](int count, const QString& folder) {
            if (count == 0) {
              set_status(
                  tr("Nothing was deleted: %1 changed on the server since it "
                     "was listed.")
                      .arg(folder_name(folder)));
              held_status_ = status_label_->text();
              return;
            }
            set_status(tr("Deleted %Ln message(s) for good.", nullptr, count));
            // Said again once the folder, listed again, is shown.
            if (busy_) held_status_ = status_label_->text();
          });
  connect(
      session_, &EMailMailboxSession::SignalDeleteFailed, this,
      [this](const MailError& error) {
        retake_selection_ = taken_uids_;
        set_status(tr("Nothing was deleted: %1").arg(EMailWhyRefused(error)));
        held_status_ = status_label_->text();
      });
  connect(session_, &EMailMailboxSession::SignalReadyToEmpty, this,
          &EMailMailboxView::confirm_empty);
  connect(session_, &EMailMailboxSession::SignalFolderRenamed, this,
          &EMailMailboxView::follow_renamed_folder);
  connect(session_, &EMailMailboxSession::SignalFolderEdited, this,
          [this](const QString& note) {
            set_status(note);
            held_status_ = status_label_->text();
          });
  connect(session_, &EMailMailboxSession::SignalFolderEditFailed, this,
          [this](const MailError& error) {
            // A lost link leaves open whether the server made the change;
            // connecting again lists the folders as they are, and the
            // reconnect advice would be stale by then.
            set_status(error.connection_lost
                           ? tr("The connection was lost before the server "
                                "answered. The folder list shows what the "
                                "server holds once connected again.")
                           : EMailReasonText(error));
            // The folders are listed again after a refusal, or on
            // connecting again; the reason outlasts that listing.
            held_status_ = status_label_->text();
          });

  load_accounts();
  refresh_pager();
}

EMailMailboxView::~EMailMailboxView() {
  if (layout_save_timer_ != nullptr && layout_save_timer_->isActive()) {
    save_layout();
  }
  end_visit();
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
  // No margins of its own: the lines between the panes run to the edges, and
  // each part keeps its own distance from them.
  layout->setContentsMargins(0, 0, 0, 0);
  layout->setSpacing(0);
  layout->addWidget(build_toolbar());
  layout->addWidget(build_error_bar());
  top_rule_ = EMailRule(mailbox_page_);
  layout->addWidget(top_rule_);

  // The folders beside everything else; the list and the card side by side
  // or one above the other, as the width allows (update_layout()).
  splitter_ = new EMailSplitter(Qt::Horizontal, mailbox_page_);
  splitter_->setChildrenCollapsible(false);

  // The account on top of its folders, so it is clear whose mail this is.
  folder_pane_ = new QWidget(splitter_);
  folder_pane_->setMinimumWidth(148);
  auto* pane_layout = new QVBoxLayout(folder_pane_);
  pane_layout->setContentsMargins(0, 0, 0, 0);
  pane_layout->setSpacing(0);
  account_header_ = new EMailAccountHeader(folder_pane_);
  account_header_->setToolTip(tr("The account whose mail is shown"));
  account_menu_ = new QMenu(account_header_);
  connect(account_menu_, &QMenu::aboutToShow, this, [this]() {
    account_menu_->clear();
    fill_account_menu(account_menu_);
  });
  account_header_->setMenu(account_menu_);
  // The tree below fills the pane up to the lines; only the header, a button,
  // stands clear of them.
  auto* header_row = new QHBoxLayout;
  header_row->setContentsMargins(4, 4, 4, 4);
  header_row->addWidget(account_header_);
  pane_layout->addLayout(header_row);

  folder_tree_ = new EMailFolderTree(folder_pane_);
  pane_layout->addWidget(folder_tree_, 1);
  connect(folder_tree_, &EMailFolderTree::SignalFolderChosen, this,
          &EMailMailboxView::folder_chosen);
  connect(folder_tree_, &EMailFolderTree::SignalSavedSearchChosen, this,
          &EMailMailboxView::run_saved_search);
  connect(folder_tree_, &EMailFolderTree::SignalRemoveSavedSearch, this,
          &EMailMailboxView::remove_saved_search);
  connect(folder_tree_, &EMailFolderTree::SignalMarkFolderRead, this,
          &EMailMailboxView::mark_folder_read);
  connect(folder_tree_, &EMailFolderTree::SignalSearchFolder, this,
          &EMailMailboxView::search_folder);
  connect(folder_tree_, &EMailFolderTree::SignalNewFolder, this,
          &EMailMailboxView::new_folder);
  connect(folder_tree_, &EMailFolderTree::SignalRenameFolder, this,
          &EMailMailboxView::rename_folder);
  connect(folder_tree_, &EMailFolderTree::SignalDeleteFolder, this,
          &EMailMailboxView::delete_folder);
  connect(folder_tree_, &EMailFolderTree::SignalEmptyTrash, this,
          [this](const QString&) { empty_trash(); });
  splitter_->addWidget(folder_pane_);

  inner_splitter_ = new EMailSplitter(Qt::Horizontal, splitter_);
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
  build_actions();

  list_notice_ = EMailEmptyNotice(list_side);
  list_notice_->setVisible(false);
  list_layout->addWidget(list_notice_, 1);
  inner_splitter_->addWidget(list_side);
  inner_splitter_->addWidget(build_details_pane());
  inner_splitter_->setStretchFactor(0, 1);
  inner_splitter_->setStretchFactor(1, 0);

  const auto saved = EMailViewSetting(kFoldersSplitSetting, {}).toByteArray();
  if (saved.isEmpty() || !splitter_->RestoreLayout(saved)) {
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
  bottom_rule_ = EMailRule(mailbox_page_);
  layout->addWidget(bottom_rule_);

  // Counts on the left, what is happening in the middle, and the page at
  // the right: IMAP pages backwards from a position, and one page held at a
  // time keeps memory flat.
  auto* status = new QHBoxLayout;
  status->setContentsMargins(8, 4, 8, 6);
  status->setSpacing(8);
  counts_label_ = new QLabel(mailbox_page_);
  counts_label_->setTextFormat(Qt::PlainText);
  counts_label_->setToolTip(
      tr("Messages listed, and how many of them are selected or verified; "
         "the unread count is the folder's. Messages hidden by the filter "
         "are not counted."));
  EMailMakeSecondary(counts_label_);
  counts_label_->setTextInteractionFlags(Qt::LinksAccessibleByMouse |
                                         Qt::LinksAccessibleByKeyboard);
  connect(counts_label_, &QLabel::linkActivated, this,
          [this](const QString& token) { set_search_token(token, true); });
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

  // F5 alone: the platform's Refresh is Ctrl+R on some desktops, which
  // answers a message here as it does in the message's tab.
  auto* refresh_key = new QShortcut(QKeySequence(Qt::Key_F5), this);
  refresh_key->setContext(Qt::WidgetWithChildrenShortcut);
  connect(refresh_key, &QShortcut::activated, this,
          &EMailMailboxView::refresh_or_stop);
  auto* find_key = new QShortcut(QKeySequence::Find, this);
  find_key->setContext(Qt::WidgetWithChildrenShortcut);
  connect(find_key, &QShortcut::activated, this, [this]() {
    search_edit_->setFocus(Qt::ShortcutFocusReason);
    search_edit_->selectAll();
  });
  // Escape in the search box drops the filter and goes back to the list.
  auto* escape_key = new QShortcut(QKeySequence(Qt::Key_Escape), search_edit_);
  escape_key->setContext(Qt::WidgetShortcut);
  connect(escape_key, &QShortcut::activated, this, [this]() {
    search_edit_->clear();
    message_view_->setFocus(Qt::ShortcutFocusReason);
  });

  apply_colors();
}

auto EMailMailboxView::build_error_bar() -> QWidget* {
  // A plain line, as notices are elsewhere: an icon, what went wrong, and
  // the way to try again. Nothing modal: the account is not the window's.
  error_bar_ = new QWidget(mailbox_page_);
  auto* row = new QHBoxLayout(error_bar_);
  row->setContentsMargins(10, 0, 10, 6);
  row->setSpacing(6);
  error_icon_ = new QLabel(error_bar_);
  const auto extent = EMailIconExtent(this);
  error_icon_->setPixmap(QIcon(kEMailIconCaveat).pixmap(extent, extent));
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
  const auto link = [this](const QString& text) {
    auto* label = new QLabel(
        u"<a href=\"go\">%1</a>"_s.arg(text.toHtmlEscaped()), error_bar_);
    label->setTextFormat(Qt::RichText);
    label->setTextInteractionFlags(Qt::LinksAccessibleByMouse |
                                   Qt::LinksAccessibleByKeyboard);
    return label;
  };
  error_details_ = link(tr("Details"));
  connect(error_details_, &QLabel::linkActivated, this, [this]() {
    QMessageBox::information(this, error_text_->text(), error_details_text_);
  });
  // Where the account's password and server are set.
  error_settings_ = link(tr("Settings..."));
  connect(error_settings_, &QLabel::linkActivated, this,
          []() { Commands().Invoke<gf::cmd::host::AppOpenSettings>({}); });
  row->addWidget(error_icon_, 0, Qt::AlignTop);
  row->addWidget(error_text_, 1);
  row->addWidget(error_details_, 0, Qt::AlignTop);
  row->addWidget(error_settings_, 0, Qt::AlignTop);
  row->addWidget(retry, 0, Qt::AlignTop);
  error_bar_->setVisible(false);
  return error_bar_;
}

auto EMailMailboxView::build_toolbar() -> QWidget* {
  auto* bar = new QWidget(mailbox_page_);
  auto* row = new QHBoxLayout(bar);
  row->setContentsMargins(8, 6, 8, 6);

  // Hides the folder list; with it hidden, names the folder and lists the
  // folders in its menu.
  folders_button_ = new QToolButton(bar);
  folders_button_->setIcon(QIcon(kEMailIconFolder));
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
    // The account header is hidden with the list.
    folders_menu_->addSection(tr("Mail Accounts"));
    fill_account_menu(folders_menu_);
  });
  connect(folders_button_, &QToolButton::clicked, this, [this]() {
    if (folders_shown_) {
      set_folders_hidden(true);
    } else {
      folders_button_->showMenu();
    }
  });

  search_edit_ = new QLineEdit(bar);
  search_edit_->setMinimumWidth(120);
  search_edit_->setToolTip(
      tr("Words match the subject or the sender. Narrow it down with "
         "from:, to:, subject:, body:, before: and after: (YYYY-MM-DD), "
         "is:read, is:unread, is:flagged, is:unflagged, is:signed, "
         "is:encrypted, has:attachment and larger: (such as 2M). Typing "
         "filters the messages already listed; Enter asks the server, which "
         "also searches body:. Escape clears it."));
  search_edit_->setClearButtonEnabled(true);
  search_edit_->addAction(QIcon(kEMailIconSearch), QLineEdit::LeadingPosition);
  // Common terms to tick, rather than to remember how to type.
  filter_menu_ = new QMenu(search_edit_);
  connect(filter_menu_, &QMenu::aboutToShow, this, [this]() {
    filter_menu_->clear();
    fill_filter_menu(filter_menu_);
  });
  auto* filter = search_edit_->addAction(QIcon(kEMailIconFilter),
                                         QLineEdit::TrailingPosition);
  filter->setToolTip(tr("Show Only..."));
  connect(filter, &QAction::triggered, this, [this]() {
    filter_menu_->popup(
        search_edit_->mapToGlobal(search_edit_->rect().bottomRight()) -
        QPoint(filter_menu_->sizeHint().width(), 0));
  });
  connect(search_edit_, &QLineEdit::returnPressed, this, [this]() {
    filter_timer_->stop();
    proxy_->SetQuery(EMailSearchQuery::Parse(search_edit_->text()));
    clear_details();
    session_->Search(search_edit_->text(), scope_all_folders());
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

  write_button_ = new QPushButton(QIcon(kEMailIconWrite), tr("Write"), bar);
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
  });
  more_button_ = new QToolButton(bar);
  more_button_->setIcon(QIcon(kEMailIconMore));
  more_button_->setAutoRaise(true);
  more_button_->setPopupMode(QToolButton::InstantPopup);
  more_button_->setMenu(more_menu_);
  more_button_->setToolTip(tr("More"));
  more_button_->setAccessibleName(more_button_->toolTip());

  // One icon size across the bar, whatever each button's own default.
  const auto extent = EMailButtonIconExtent(this);
  for (auto* button : std::initializer_list<QAbstractButton*>{
           folders_button_, write_button_, refresh_button_, more_button_}) {
    button->setIconSize(QSize(extent, extent));
  }

  row->addWidget(folders_button_);
  row->addWidget(search_edit_, 1);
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
  connect(card_, &EMailMessageCard::SignalDeriveRequested, this,
          &EMailMailboxView::derive);
  connect(card_, &EMailMessageCard::SignalSendRequested, this,
          &EMailMailboxView::send_draft);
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
  empty_icon_->setPixmap(EMailTintedPixmap(QIcon(kEMailIconInbox), 48, tint));

  for (auto* label : {empty_text_, list_notice_, details_notice_, page_label_,
                      counts_label_, status_label_}) {
    EMailMakeMuted(label);
  }
  EMailPaintRule(top_rule_);
  EMailPaintRule(bottom_rule_);
  EMailPaintTreeHeader(message_view_);
  delegate_->ClearCache();
  gf::ui::SetLabelColor(error_text_, EMailToneColor(this, EMailTone::kWARN));
}

void EMailMailboxView::changeEvent(QEvent* event) {
  QWidget::changeEvent(event);
  if (gf::ui::IsRestyle(event)) apply_colors();
  // Back at the window after a while: a good moment to look for new mail.
  if (event->type() == QEvent::ActivationChange && isActiveWindow() &&
      isVisible() &&
      (!activation_poll_.isValid() ||
       activation_poll_.elapsed() >= kActivationPollMs)) {
    activation_poll_.start();
    session_->CheckForNew();
  }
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
    folder_pane_->setVisible(show_folders);
  }
  sync_folders_button();

  // The card beside the list or under it, for the width the two share.
  int area = page_width;
  if (folders_shown_) area -= folder_pane_->width() + splitter_->handleWidth();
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
  if (saved.isEmpty() || !inner_splitter_->RestoreLayout(saved) ||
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
  // The account header is hidden with the list: the button names it.
  if (account_index_ >= 0 && account_index_ < accounts_.size()) {
    name = EMailWherePath(accounts_.at(account_index_).ShownName(), name);
  }
  folders_button_->setText(EMailMenuText(
      folders_button_->fontMetrics().elidedText(name, Qt::ElideRight, 220)));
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
  auto* one_tab = menu->addAction(tr("Reuse One Tab for Reading"));
  one_tab->setCheckable(true);
  one_tab->setChecked(EMailViewSetting(kOneReadingTabSetting, true).toBool());
  connect(one_tab, &QAction::toggled, this,
          [](bool on) { SetEMailViewSetting(kOneReadingTabSetting, on); });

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
  const auto index = account_index_;
  if (index >= 0 && index < accounts_.size() &&
      (failed_.contains(accounts_.at(index).id) || !session_->Connected())) {
    const auto& id = accounts_.at(index).id;
    // A connection that dropped comes back where it was, not at the inbox,
    // and what was listed stays on screen meanwhile.
    const bool same = session_->AccountId() == id;
    unusable_.remove(id);
    failed_.remove(id);
    refresh_account_availability();
    open_selected_account_at(same ? session_->Folder() : QString(), same);
    return;
  }
  // The search and the message on show stay: Refresh asks again, it does
  // not start over.
  const auto query = search_edit_->text();
  if (session_->Searching() && !query.trimmed().isEmpty()) {
    clear_details();
    session_->Search(query, scope_all_folders());
    return;
  }
  session_->Reload();
}

void EMailMailboxView::sync_refresh_button() {
  if (busy_) {
    refresh_button_->setIcon(QIcon(kEMailIconStop));
    refresh_button_->setToolTip(tr("Stop"));
  } else {
    refresh_button_->setIcon(QIcon(kEMailIconRefresh));
    refresh_button_->setToolTip(
        tr("Check for New Mail (%1)")
            .arg(QKeySequence(Qt::Key_F5).toString(QKeySequence::NativeText)));
  }
  // Icon only: a screen reader says what the tooltip says.
  refresh_button_->setAccessibleName(refresh_button_->toolTip());
}

// ---------------------------------------------------------------- accounts

void EMailMailboxView::load_accounts() {
  accounts_ = EMailAccountStore::ImapAccounts();
  main_stack_->setCurrentWidget(accounts_.isEmpty() ? empty_page_
                                                    : mailbox_page_);
  // Turning the stack is neither a resize nor a show: the first account added
  // here would keep the page's initial table until the window was resized.
  if (main_stack_->currentWidget() == mailbox_page_) {
    QTimer::singleShot(0, this, [this]() { update_layout(); });
  }

  refresh_account_availability();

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
  // None can be opened: the first says why.
  if (start < 0 && !accounts_.isEmpty()) start = 0;
  account_index_ = start;
  sync_account_header();
}

void EMailMailboxView::refresh_account_availability() {
  for (const auto& account : accounts_) {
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
    if (!unusable_.contains(account.id) && !reason.isEmpty()) {
      unusable_.insert(account.id, reason);
    }
  }
}

void EMailMailboxView::choose_account(int index) {
  if (index == account_index_ || index < 0 || index >= accounts_.size()) {
    return;
  }
  account_index_ = index;
  sync_account_header();
  sync_folders_button();
  open_selected_account();
}

void EMailMailboxView::sync_account_header() {
  if (account_index_ < 0 || account_index_ >= accounts_.size()) {
    account_header_->SetAccount({}, {});
    account_header_->setAccessibleName({});
    return;
  }
  const auto& account = accounts_.at(account_index_);
  account_header_->SetAccount(account.ShownName(), account.ShownAddress());
  account_header_->setAccessibleName(AccountLabel(account));
}

void EMailMailboxView::fill_account_menu(QMenu* menu) {
  auto* group = ChoiceGroup(menu);
  for (int i = 0; i < accounts_.size(); ++i) {
    const auto& account = accounts_.at(i);
    // Why an account cannot be opened; one that failed may be tried again.
    const auto reason = unusable_.value(account.id);
    auto text = AccountLabel(account);
    if (!reason.isEmpty()) text = QString("%1: %2").arg(text, reason);
    auto* action = menu->addAction(EMailMenuText(text));
    action->setCheckable(true);
    action->setChecked(i == account_index_);
    action->setEnabled(reason.isEmpty() || failed_.contains(account.id));
    group->addAction(action);
    connect(action, &QAction::triggered, this,
            [this, i]() { choose_account(i); });
  }
  menu->addSeparator();
  connect(menu->addAction(tr("Add Account...")), &QAction::triggered, this,
          &EMailMailboxView::add_account);
  connect(menu->addAction(tr("Settings...")), &QAction::triggered, this,
          []() { Commands().Invoke<gf::cmd::host::AppOpenSettings>({}); });
  auto* forget = menu->addAction(tr("Clear Cached Mail"));
  forget->setToolTip(
      tr("Forget the folders, messages and signature checks kept for this "
         "account. They are read from the server again."));
  forget->setEnabled(!session_->AccountId().isEmpty());
  connect(forget, &QAction::triggered, this, [this]() {
    // How far each folder was read goes too; this visit's is not written
    // back over it.
    visit_folder_.clear();
    session_->ForgetCache();
    set_status(tr("The cached mail of this account was cleared."));
  });
}

void EMailMailboxView::open_selected_account() {
  open_selected_account_at({});
}

void EMailMailboxView::open_selected_account_at(const QString& folder,
                                                bool again) {
  // Connecting the same account again keeps a message read in full on the
  // card. One still coming, or lost with the link, is fetched again once the
  // folder is listed, or the row stays selected beside an empty card.
  if (!again || shown_.isEmpty()) {
    if (const auto uid = selected_uid(); again && uid != 0 && !pending_show_) {
      pending_show_ = session_->RefOf(uid);
    }
    clear_details();
  }
  // Another account, or this one opened afresh: what failed before is old.
  if (!again) held_status_.clear();
  poll_timer_->stop();

  const auto index = account_index_;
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
  if (again) {
    session_->Reconnect(account, std::move(password));
  } else {
    session_->Open(account, std::move(password), folder);
  }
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
      password && !password->IsEmpty() &&
      !EMailCredentialStore::Save(account.id, *password)) {
    QMessageBox::warning(
        this, tr("Password Not Saved"),
        tr("The password for %1 could not be stored, so the account cannot "
           "sign in. Enter it again in Settings, under Mail Accounts.")
            .arg(account.ShownName()));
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

  // "Mailbox (3)": the Inbox, wherever the Mailbox is looking.
  int inbox_unread = -1;
  for (const auto& folder : session_->Folders()) {
    if (folder.is_inbox) inbox_unread = session_->UnseenOf(folder.path);
  }
  const auto note =
      inbox_unread > 0 ? EMailCompactCount(inbox_unread) : QString();
  if (note != title_note_) {
    title_note_ = note;
    SetTitleNote(note);
  }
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

void EMailMailboxView::mark_folder_read(const QString& path) {
  session_->MarkFolderRead(path);
  set_status(tr("Every message in %1 is marked read.").arg(folder_name(path)));
}

void EMailMailboxView::search_folder(const QString& path) {
  if (path != session_->Folder() || session_->SearchesAllFolders()) {
    folder_chosen(path);
    folder_tree_->SetCurrentFolder(path);
  }
  set_search_scope(false);
  search_edit_->setFocus(Qt::OtherFocusReason);
  search_edit_->selectAll();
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
    search_edit_->setText(search.query);
    search_all_folders_ = search.all_folders;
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
  bool retaken = false;
  if (same_listing) {
    keep = selected_uid() != 0 ? selected_uid() : shown_uid_;
    also_selected = selected_uids();
    // A move or deletion the server refused: the rows it took come back,
    // and with them the selection the user made.
    if (!retake_selection_.isEmpty()) {
      keep = retake_selection_.front();
      also_selected = retake_selection_;
      retaken = true;
    }
  }
  retake_selection_.clear();
  if (!same_listing) {
    model_listing_ = listing;
    batch_all_.clear();
    batch_waiting_.clear();
  }

  track_visit();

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
    if (!all_folders &&
        EMailIsNewSince(visit_entry_, session_->UidValidity(), row.uid)) {
      table.fresh.insert(row.uid);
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
  // The card follows the selection made again, as it follows a click.
  if (retaken && selected_uid() != shown_uid_) selection_changed();

  refresh_pager();
  refresh_list_notice();
  refresh_counts();
  sync_message_actions();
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
  apply_pending_show(true);
}

void EMailMailboxView::track_visit() {
  if (session_->SearchesAllFolders()) return;
  const auto& account = session_->AccountId();
  const auto& folder = session_->Folder();
  if (account.isEmpty() || folder.isEmpty()) return;
  if (account != visit_account_ || folder != visit_folder_) {
    end_visit();
    visit_account_ = account;
    visit_folder_ = folder;
    visit_entry_ = EMailDecodeVisitMark(VisitMarkOf(account, folder));
  }
  // Only what the server has confirmed was seen on this visit.
  if (session_->Provisional()) return;
  const auto validity = session_->UidValidity();
  if (validity == 0) return;
  if (validity != visit_validity_) {
    visit_validity_ = validity;
    visit_high_ = 0;
  }
  for (const auto& row : session_->Rows()) {
    visit_high_ = qMax(visit_high_, row.uid);
  }
}

void EMailMailboxView::end_visit() {
  if (visit_folder_.isEmpty()) return;
  const auto after =
      EMailVisitAfter(visit_entry_, visit_validity_, visit_high_);
  if (after.uid_validity != visit_entry_.uid_validity ||
      after.uid != visit_entry_.uid) {
    auto& cache = EMailMailboxCache::Of(visit_account_);
    cache.PutVisitMark(visit_folder_, EMailEncodeVisitMark(after));
    cache.Save();
  }
  visit_account_.clear();
  visit_folder_.clear();
  visit_entry_ = {};
  visit_validity_ = 0;
  visit_high_ = 0;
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
  sync_message_actions();
}

void EMailMailboxView::refresh_pager() {
  const bool paging = !session_->Searching() && !session_->Rows().isEmpty();
  previous_button_->setVisible(paging);
  next_button_->setVisible(paging);
  page_label_->setVisible(paging);
  previous_button_->setEnabled(session_->PageIndex() > 0);
  next_button_->setEnabled(session_->Remaining() > 0);
  // Grouped as the folder list groups its counts: "1-50 of 20,000".
  const QLocale locale;
  const auto first = session_->PageFirst();
  const auto last = first + static_cast<int>(session_->Rows().size()) - 1;
  page_label_->setText(paging ? tr("%1-%2 of %3")
                                    .arg(locale.toString(first),
                                         locale.toString(last),
                                         locale.toString(session_->Total()))
                              : QString());
}

void EMailMailboxView::refresh_list_notice() {
  const bool empty = session_->Rows().isEmpty();
  const bool filtered_out = !empty && proxy_->rowCount({}) == 0;
  message_view_->setVisible(!empty && !filtered_out);
  list_notice_->setVisible(empty || filtered_out);
  if (filtered_out) {
    // A filter for what is waiting that finds nothing: the work is done.
    const auto asked = EMailSearchQuery::Parse(search_edit_->text()).ToText();
    if (asked == u"is:unread"_s) {
      list_notice_->setText(tr("Nothing left to read on this page."));
    } else if (asked == u"can:decrypt"_s) {
      list_notice_->setText(tr("Nothing to decrypt on this page."));
    } else {
      list_notice_->setText(
          tr("No message listed matches. Press Enter to ask the server."));
    }
    return;
  }
  if (!empty) return;
  QString text;
  if (session_->Busy()) {
    text = tr("Loading...");
  } else if (!session_->Connected() || !error_bar_->isHidden()) {
    // Nothing was read, so nothing is known about what is there.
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
  if (const auto fresh = model_->NewCount(); fresh > 0) {
    segments.append(tr("%1 new").arg(fresh));
  }
  counts_links_.clear();
  if (const auto waiting = model_->ToDecryptCount(); waiting > 0) {
    // Clicked, the list shows just those.
    counts_links_.insert(static_cast<int>(segments.size()), u"can:decrypt"_s);
    segments.append(tr("%1 to decrypt").arg(waiting));
  }
  // The folder's, as the server counts it, when the rows are the folder's;
  // a search counts what it found.
  int unread = model_->UnreadCount();
  if (!session_->Searching()) {
    if (const auto folder_unread = session_->UnseenOf(session_->Folder());
        folder_unread >= 0) {
      unread = folder_unread;
    }
  }
  if (unread > 0) {
    segments.append(tr("%1 unread").arg(QLocale().toString(unread)));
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
  const auto fitted = EMailFitSegments(
      counts_segments_, separator, room - 16, [&metrics](const QString& text) {
        return metrics.horizontalAdvance(text) + 1;
      });
  if (counts_links_.isEmpty()) {
    counts_label_->setTextFormat(Qt::PlainText);
    counts_label_->setText(fitted);
    return;
  }
  // The segments kept, whole (EMailFitSegments), some of them links.
  const auto kept =
      fitted.isEmpty() ? 0 : static_cast<int>(fitted.count(separator)) + 1;
  QStringList html;
  for (int i = 0; i < kept && i < counts_segments_.size(); ++i) {
    const auto text = counts_segments_.at(i).toHtmlEscaped();
    html.append(counts_links_.contains(i) ? u"<a href=\"%1\">%2</a>"_s.arg(
                                                counts_links_.value(i), text)
                                          : text);
  }
  counts_label_->setTextFormat(Qt::RichText);
  counts_label_->setText(html.join(separator.toHtmlEscaped()));
}

void EMailMailboxView::restore_table() {
  folders_hidden_ = EMailViewSetting(kFoldersHiddenSetting, false).toBool();
  list_choice_ = qBound(
      0, EMailViewSetting(kListLayoutSetting, kDefaultListChoice).toInt(), 2);
  card_choice_ = qBound(
      0, EMailViewSetting(kCardPlaceSetting, kDefaultCardChoice).toInt(), 2);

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
    // The subject is what the eye reads; the rest is kept short.
    header->setSectionResizeMode(QHeaderView::Interactive);
    header->resizeSection(Model::kCORRESPONDENT, 150);
    header->resizeSection(Model::kDATE, 95);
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
  if (account_index_ != index) {
    // Opens the account; the rest follows once its folders are listed.
    choose_account(index);
    return;
  }
  if (!session_->Connected()) {
    // Its connection was lost, or is still being made to open another
    // folder, which would be shown when it is: connect again, at this one.
    open_selected_account_at(message.folder);
    return;
  }
  apply_pending_show(true);
}

void EMailMailboxView::NotifyChanged(const QString& account_id,
                                     const QString& folder) {
  if (account_id != session_->AccountId() || folder != session_->Folder() ||
      session_->Searching()) {
    return;
  }
  session_->Reload();
}

void EMailMailboxView::NotifySent(const QString& account_id,
                                  const QString& note) {
  if (account_id == session_->AccountId()) set_status(note);
}

void EMailMailboxView::NotifyAccountsChanged() {
  const auto open_id = session_->AccountId();
  std::optional<MailAccountConfig> before;
  for (const auto& account : accounts_) {
    if (account.id == open_id) before = account;
  }

  // What was missing or failed may be fixed now, as after Add Account.
  unusable_.clear();
  failed_.clear();
  load_accounts();
  if (!opened_once_) return;

  std::optional<MailAccountConfig> after;
  for (const auto& account : accounts_) {
    if (account.id == open_id) after = account;
  }
  if (!open_id.isEmpty() && !after) {
    // Removed, its cache entries with it: the session must not write them
    // back. Only no longer receiving: what it showed is kept as ever.
    const auto stored = EMailAccountStore::Load();
    const bool removed =
        std::none_of(stored.cbegin(), stored.cend(),
                     [&open_id](const MailAccountConfig& account) {
                       return account.id == open_id;
                     });
    if (removed) {
      session_->Discard();
    } else {
      session_->Close();
    }
    open_selected_account();
    return;
  }
  // Another server, port or user name: the link open now is to the old one.
  if (before && after && before->imap.ToJson() != after->imap.ToJson()) {
    open_selected_account();
  }
}

void EMailMailboxView::apply_pending_show(bool rows_listed) {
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
  // The folders are listed, and the busy state ends, before the folder's
  // rows are: a message looked for then is never found.
  if (!rows_listed || session_->Busy() || session_->Provisional()) return;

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

auto EMailMailboxView::special_folder(bool trash) const -> QString {
  for (const auto& info : session_->Folders()) {
    if (!info.selectable) continue;
    if (trash ? info.is_trash : info.is_archive) return info.path;
  }
  return {};
}

void EMailMailboxView::move_selected(bool trash) {
  move_selected_to(special_folder(trash));
}

auto EMailMailboxView::row_after(const QList<quint64>& uids) const -> quint64 {
  // The message after the last one taken, in the list as it is shown, is
  // the one to go on with.
  quint64 next = 0;
  bool passed = false;
  for (auto at = proxy_->index(0, 0); at.isValid();
       at = message_view_->indexBelow(at)) {
    const auto uid = at.data(EMailMessageModel::kUidRole).toULongLong();
    if (uids.contains(uid)) {
      passed = true;
      next = 0;
    } else if (passed && next == 0) {
      next = uid;
    }
  }
  return next;
}

void EMailMailboxView::move_selected_to(const QString& target) {
  const auto uids = selected_uids();
  if (target.isEmpty() || uids.isEmpty() || target == session_->Folder()) {
    return;
  }
  const auto next = row_after(uids);
  taken_uids_ = uids;
  if (!session_->MoveMessages(uids, target)) {
    set_status(tr("Wait for the last move to finish."));
    return;
  }
  // Shown as well as selected: a selection the card does not describe looks
  // like one it failed to open. With no row after them, nothing is: the
  // rows leave the list without telling the selection, which would keep
  // describing them.
  select_after_taking(next);
}

void EMailMailboxView::fill_move_menu(QMenu* menu) {
  const bool movable =
      !selected_uids().isEmpty() && !session_->SearchesAllFolders();
  for (const auto& folder : session_->Folders()) {
    if (!folder.selectable || folder.path == session_->Folder()) continue;
    const auto path = folder.path;
    auto* action = menu->addAction(EMailMenuText(folder_name(path)));
    action->setEnabled(movable);
    connect(action, &QAction::triggered, this,
            [this, path]() { move_selected_to(path); });
  }
  menu->setEnabled(movable && !menu->isEmpty());
}

auto EMailMailboxView::confirm_deletion(const QString& title,
                                        const QString& text,
                                        const QString& button) -> bool {
  QMessageBox box(QMessageBox::Warning, title, text, QMessageBox::Cancel, this);
  box.setInformativeText(tr("This cannot be undone."));
  auto* accept = box.addButton(button, QMessageBox::DestructiveRole);
  box.setDefaultButton(QMessageBox::Cancel);
  box.setEscapeButton(QMessageBox::Cancel);
  box.exec();
  return box.clickedButton() == accept;
}

void EMailMailboxView::delete_selected() {
  const auto uids = selected_uids();
  if (uids.isEmpty() || !session_->CanDeleteForever()) return;
  const auto count = static_cast<int>(uids.size());
  if (!confirm_deletion(
          tr("Delete Permanently"),
          tr("Delete %Ln message(s) in %1 for good?", nullptr, count)
              .arg(folder_name(session_->Folder())),
          tr("Delete"))) {
    return;
  }
  const auto next = row_after(uids);
  taken_uids_ = uids;
  // Asked again: the folder may have been left, or listed anew, while the
  // question was on screen.
  if (!session_->DeleteMessages(uids)) {
    set_status(
        tr("Nothing was deleted: wait for the last change to finish, "
           "and try again."));
    return;
  }
  select_after_taking(next);
}

void EMailMailboxView::select_after_taking(quint64 next) {
  if (next != 0) {
    select_uid(next);
  } else {
    message_view_->selectionModel()->clearSelection();
  }
  selection_changed();
}

void EMailMailboxView::empty_trash() {
  if (!session_->CountTrashForEmptying()) {
    set_status(
        tr("The Trash cannot be emptied now. Wait for the last change "
           "to finish, and try again."));
    return;
  }
  set_status(tr("Counting the messages in the Trash..."));
}

void EMailMailboxView::confirm_empty(const QString& folder, int count) {
  if (count == 0) {
    session_->CancelEmpty();
    set_status(tr("The Trash is empty."));
    return;
  }
  // Counted: the question takes over from "Counting...".
  set_status({});
  if (!confirm_deletion(
          tr("Empty Trash"),
          tr("Delete the %Ln message(s) in %1 for good?", nullptr, count)
              .arg(folder_name(folder)),
          tr("Empty Trash"))) {
    session_->CancelEmpty();
    return;
  }
  // Exactly the messages counted; any that arrived since stay.
  if (!session_->EmptyCounted()) {
    set_status(
        tr("Nothing was deleted: wait for the last change to finish, "
           "and try again."));
  }
}

void EMailMailboxView::say_folders_busy() {
  set_status(
      tr("The folders cannot be changed now. Wait for the last "
         "change to finish, and try again."));
}

void EMailMailboxView::new_folder(const QString& parent) {
  // Said before the name is typed, not after.
  if (!session_->CanEditFolders()) {
    say_folders_busy();
    return;
  }
  QStringList existing;
  QChar separator;
  for (const auto& folder : session_->Folders()) {
    existing.append(folder.path);
    if (separator.isNull()) separator = folder.separator;
  }
  EMailFolderNameDialog dialog(parent, where_text(parent), existing, this);
  dialog.SetSeparator(separator);
  if (dialog.exec() != QDialog::Accepted) return;
  if (!session_->CreateFolder(parent, dialog.Name())) {
    say_folders_busy();
  }
}

void EMailMailboxView::rename_folder(const QString& path) {
  if (!session_->CanEditFolders()) {
    say_folders_busy();
    return;
  }
  QStringList existing;
  QString current = EMailFolderPathLeaf(path);
  QChar separator;
  for (const auto& folder : session_->Folders()) {
    existing.append(folder.path);
    if (separator.isNull()) separator = folder.separator;
    if (folder.path == path && !folder.display_name.isEmpty()) {
      current = folder.display_name;
    }
  }
  const auto slash = path.lastIndexOf(u'/');
  const auto parent = slash < 0 ? QString() : path.left(slash);
  EMailFolderNameDialog dialog(path, current, where_text(parent), existing,
                               this);
  dialog.SetSeparator(separator);
  if (dialog.exec() != QDialog::Accepted) return;
  const auto name = dialog.Name();
  if (!session_->RenameFolder(path, name)) {
    say_folders_busy();
  }
}

void EMailMailboxView::delete_folder(const QString& path) {
  if (!session_->CanEditFolders()) {
    say_folders_busy();
    return;
  }
  if (!confirm_deletion(
          tr("Delete Folder"),
          tr("Delete the folder %1?\n\nOnly an empty folder is deleted: the "
             "server is asked first, and a folder that still holds messages "
             "or other folders is kept.")
              .arg(folder_name(path)),
          tr("Delete Folder"))) {
    return;
  }
  if (!session_->DeleteFolder(path)) {
    say_folders_busy();
  }
}

void EMailMailboxView::follow_renamed_folder(const QString& from,
                                             const QString& to) {
  if (from.isEmpty() || to.isEmpty()) return;
  folder_tree_->FollowRename(from, to);
  bool changed = false;
  for (auto& search : saved_searches_) {
    if (search.account_id != session_->AccountId()) continue;
    if (search.folder == from) {
      search.folder = to;
      changed = true;
    } else if (search.folder.startsWith(from + u'/')) {
      search.folder = to + search.folder.mid(from.size());
      changed = true;
    }
  }
  if (!changed) return;
  SetEMailViewSetting(kSavedSearchesSetting,
                      EncodeSavedSearches(saved_searches_));
  refresh_folders();
}

auto EMailMailboxView::folder_name(const QString& folder) const -> QString {
  return session_->FolderPathName(folder);
}

auto EMailMailboxView::scope_all_folders() const -> bool {
  return search_all_folders_;
}

void EMailMailboxView::set_search_scope(bool all_folders) {
  if (search_all_folders_ == all_folders) return;
  search_all_folders_ = all_folders;
  sync_search_placeholder();
  // A search already listed is asked again in the scope now chosen.
  if (session_->Searching() && !search_edit_->text().trimmed().isEmpty()) {
    clear_details();
    session_->Search(search_edit_->text(), scope_all_folders());
  }
}

void EMailMailboxView::sync_search_placeholder() {
  search_edit_->setPlaceholderText(
      scope_all_folders()
          ? tr("Filter what is listed, or press Enter to search all folders")
          : tr("Filter this page, or press Enter to search the folder"));
}

void EMailMailboxView::fill_filter_menu(QMenu* menu) {
  const auto query = EMailSearchQuery::Parse(search_edit_->text());
  const auto add = [this, menu](const QString& text, bool checked,
                                const QString& token,
                                const QString& opposite = {}) {
    auto* action = menu->addAction(text);
    action->setCheckable(true);
    action->setChecked(checked);
    connect(action, &QAction::toggled, this, [this, token, opposite](bool on) {
      set_search_token(token, on, opposite);
    });
  };
  add(tr("Unread"), query.seen == false, u"is:unread"_s, u"is:read"_s);
  add(tr("Flagged"), query.flagged == true, u"is:flagged"_s, u"is:unflagged"_s);
  menu->addSeparator();
  add(tr("Encrypted to Me"), query.can_decrypt, u"can:decrypt"_s);
  add(tr("Signed"), query.is_signed, u"is:signed"_s);
  add(tr("Signer's Key Missing"), query.key_missing, u"key:missing"_s);
  add(tr("Has Attachments"), query.has_attachment, u"has:attachment"_s);

  // Where Enter searches; the box's placeholder says it too.
  menu->addSection(tr("Search In"));
  auto* scope = ChoiceGroup(menu);
  for (const bool all : {false, true}) {
    auto* action = menu->addAction(all ? tr("All Folders") : tr("This Folder"));
    action->setCheckable(true);
    action->setChecked(scope_all_folders() == all);
    scope->addAction(action);
    connect(action, &QAction::triggered, this,
            [this, all]() { set_search_scope(all); });
  }
  menu->addSeparator();
  auto* save = menu->addAction(tr("Save This Search..."));
  save->setToolTip(tr("Keep the search typed above among the folders."));
  save->setEnabled(!search_edit_->text().trimmed().isEmpty() &&
                   session_->Connected());
  connect(save, &QAction::triggered, this, &EMailMailboxView::save_search);
}

void EMailMailboxView::set_search_token(const QString& token, bool on,
                                        const QString& opposite) {
  // Word by word, so the rest of what was typed stays as it was.
  auto words = search_edit_->text().split(u' ', Qt::SkipEmptyParts);
  const auto drop = [&words](const QString& word) {
    words.removeIf([&word](const QString& w) {
      return w.compare(word, Qt::CaseInsensitive) == 0;
    });
  };
  drop(token);
  if (!opposite.isEmpty()) drop(opposite);
  if (on) words.append(token);
  search_edit_->setText(words.join(u' '));
  message_view_->setFocus(Qt::OtherFocusReason);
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
    case MailErrorCategory::kNO_SIGN_IN:
      reason = tr("the server does not take a password");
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
  // A link that dropped while nobody was looking (the computer slept, a
  // router forgot the connection, the server restarted) is opened again once
  // on its own; asking the user is for the second failure in a row.
  if (error.connection_lost && !reconnect_spent_ && isVisible()) {
    reconnect_spent_ = true;
    set_status(tr("The connection was lost. Connecting again..."));
    QTimer::singleShot(kReconnectDelayMs, this, [this]() {
      if (!session_->Connected() && !busy_) refresh_or_stop();
    });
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
  error_details_text_ = details;
  error_details_->setVisible(!details.isEmpty());
  // What is wrong with the account itself is put right in Settings.
  error_settings_->setVisible(!reason.isEmpty());
  error_bar_->setVisible(true);
  // The list under it no longer claims the folder is empty.
  refresh_list_notice();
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
  sync_message_actions();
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
  card_->SetDraft(in_drafts(session_->RefOf(row->uid).folder));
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
  if (derive_when_fetched_ == uid) {
    derive_when_fetched_ = 0;
    derive_from_shown(derive_mode_);
  }
  if (send_when_fetched_ == uid) {
    send_when_fetched_ = 0;
    send_shown_draft();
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
  derive_when_fetched_ = 0;
  send_when_fetched_ = 0;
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
      return EMailWherePath(account.ShownName(), name);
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
  origin.arrived_encrypted = true;
  origin.decrypted_from = ref;
  origin.verification = std::exchange(decrypted_verification_, {});
  // The tab gets the message decrypted and cannot see whom it was encrypted
  // to; an answer from it starts from those keys.
  if (card_ != nullptr) {
    origin.message_keys = ReplyKeysOf(GFGpgCurrentChannel(GFModuleSdkContext()),
                                      card_->Recipients());
  }

  // One tab per message, as Open in a Tab keeps it: decrypting the same
  // message again shows the tab it is already in.
  const auto key = ref.Key();
  const QPointer<EMailMailboxView> self(this);
  auto open = [self, key, origin](QByteArray bytes) {
    auto reading = origin;
    if (self) reading.reading = self->replace_reading_tab();
    if (!reading.message_id.isEmpty()) {
      EMailTabRegistry::Instance()->Expect(reading);
    }
    EMailOpenAsTab(bytes, self.data(), [self, key, reading](qint64 document) {
      if (!self) return;
      self->decrypted_tabs_.insert(key, document);
      self->opened_reading_tab(reading.reading, document);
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

void EMailMailboxView::build_actions() {
  // On the list only: a letter typed into the search box stays a letter.
  const auto add = [this](QAction* action, const QList<QKeySequence>& keys) {
    action->setShortcuts(keys);
    action->setShortcutContext(Qt::WidgetShortcut);
    message_view_->addAction(action);
  };

  open_action_ = new QAction(QIcon(kEMailIconOpenTab), tr("Open in Tab"), this);
  add(open_action_,
      {QKeySequence(Qt::Key_Return), QKeySequence(Qt::Key_Enter)});
  connect(open_action_, &QAction::triggered, this,
          &EMailMailboxView::open_in_tab);

  seen_action_ = new QAction(tr("Mark as Read"), this);
  add(seen_action_, {QKeySequence(Qt::Key_M)});
  connect(seen_action_, &QAction::triggered, this,
          &EMailMailboxView::toggle_seen);

  flag_action_ = new QAction(QIcon(kEMailIconFlag), tr("Flag"), this);
  add(flag_action_, {QKeySequence(Qt::Key_S)});
  connect(flag_action_, &QAction::triggered, this,
          &EMailMailboxView::toggle_flagged);

  next_unread_action_ = new QAction(tr("Next Unread"), this);
  add(next_unread_action_, {QKeySequence(Qt::Key_N)});
  connect(next_unread_action_, &QAction::triggered, this,
          &EMailMailboxView::next_unread);

  // Only to the folders the server itself names: nothing is guessed.
  trash_action_ =
      new QAction(QIcon(kEMailIconTrash), tr("Move to Trash"), this);
  add(trash_action_, {QKeySequence(QKeySequence::Delete)});
  connect(trash_action_, &QAction::triggered, this,
          [this]() { move_selected(true); });
  archive_action_ = new QAction(QIcon(kEMailIconArchive), tr("Archive"), this);
  add(archive_action_, {QKeySequence(Qt::Key_E)});
  connect(archive_action_, &QAction::triggered, this,
          [this]() { move_selected(false); });
  // Only in the Trash, where Move to Trash is off and Delete reaches this
  // instead; always asked first.
  delete_action_ = new QAction(tr("Delete Permanently..."), this);
  add(delete_action_, {QKeySequence(Qt::SHIFT | Qt::Key_Delete),
                       QKeySequence(QKeySequence::Delete)});
  connect(delete_action_, &QAction::triggered, this,
          &EMailMailboxView::delete_selected);

  // The same keys as in an e-mail tab; anywhere in the Mailbox, as the
  // card's links are.
  const auto add_derive = [this](const QString& text, const QKeySequence& key,
                                 EMailReplyMode mode) {
    auto* action = new QAction(text, this);
    action->setShortcut(key);
    action->setShortcutContext(Qt::WidgetWithChildrenShortcut);
    addAction(action);
    connect(action, &QAction::triggered, this,
            [this, mode]() { derive(static_cast<int>(mode)); });
    return action;
  };
  reply_action_ = add_derive(tr("Reply"), QKeySequence(Qt::CTRL | Qt::Key_R),
                             EMailReplyMode::kREPLY);
  reply_all_action_ = add_derive(tr("Reply All"),
                                 QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_R),
                                 EMailReplyMode::kREPLY_ALL);
  forward_action_ =
      add_derive(tr("Forward"), QKeySequence(Qt::CTRL | Qt::Key_L),
                 EMailReplyMode::kFORWARD);

  send_draft_action_ = new QAction(QIcon(kEMailIconSend), tr("Send..."), this);
  connect(send_draft_action_, &QAction::triggered, this,
          &EMailMailboxView::send_draft);

  sync_message_actions();
}

void EMailMailboxView::sync_message_actions() {
  if (open_action_ == nullptr) return;
  QList<bool> seen;
  QList<bool> flagged;
  const auto uids = selected_uids();
  for (const auto uid : uids) {
    if (const auto* row = session_->Row(uid); row != nullptr) {
      seen.append(row->seen);
      flagged.append(row->flagged);
    }
  }
  const bool any = !seen.isEmpty();
  seen_action_->setText(!any || EMailBatchToggleTarget(seen)
                            ? tr("Mark as Read")
                            : tr("Mark as Unread"));
  seen_action_->setEnabled(any);
  flag_action_->setText(!any || EMailBatchToggleTarget(flagged) ? tr("Flag")
                                                                : tr("Unflag"));
  flag_action_->setEnabled(any);

  const auto* row = selected_row();
  open_action_->setEnabled(uids.size() == 1 && row != nullptr &&
                           !row->TooLarge());
  const bool answerable = uids.size() == 1 && row != nullptr &&
                          !row->TooLarge() &&
                          !in_drafts(session_->RefOf(row->uid).folder);
  reply_action_->setEnabled(answerable);
  reply_all_action_->setEnabled(answerable);
  forward_action_->setEnabled(answerable);
  send_draft_action_->setEnabled(uids.size() == 1 && row != nullptr &&
                                 !row->TooLarge() &&
                                 in_drafts(session_->RefOf(row->uid).folder));
  const bool movable = any && !session_->SearchesAllFolders();
  for (auto* action : {trash_action_, archive_action_}) {
    const auto target = special_folder(action == trash_action_);
    action->setVisible(!target.isEmpty());
    action->setEnabled(movable && !target.isEmpty() &&
                       target != session_->Folder());
  }
  // Never on together with Move to Trash: both answer Delete. In the Trash
  // that one is off, being where it would move to.
  const bool deletable = any && session_->CanDeleteForever();
  delete_action_->setVisible(deletable);
  delete_action_->setEnabled(deletable && !trash_action_->isEnabled());
  next_unread_action_->setEnabled(!session_->Rows().isEmpty());
}

void EMailMailboxView::fill_message_menu(QMenu* menu) {
  sync_message_actions();
  const auto uids = selected_uids();
  const auto* row = selected_row();
  if (row == nullptr && !uids.isEmpty()) row = session_->Row(uids.first());
  const bool one = row != nullptr && uids.size() <= 1;

  menu->addAction(open_action_);
  // A draft is sent, anything else answered.
  if (send_draft_action_->isEnabled()) {
    menu->addAction(send_draft_action_);
  } else {
    menu->addAction(reply_action_);
    menu->addAction(reply_all_action_);
    menu->addAction(forward_action_);
  }
  menu->addSeparator();
  menu->addAction(seen_action_);
  menu->addAction(flag_action_);
  menu->addAction(next_unread_action_);
  menu->addSeparator();
  if (archive_action_->isVisible()) menu->addAction(archive_action_);
  if (trash_action_->isVisible()) menu->addAction(trash_action_);
  fill_move_menu(menu->addMenu(tr("Move To")));

  menu->addSeparator();
  auto* copy_subject = menu->addAction(tr("Copy Subject"));
  copy_subject->setEnabled(one && !row->subject.isEmpty());
  auto* copy_sender = menu->addAction(tr("Copy Sender"));
  copy_sender->setEnabled(one && !row->from.isEmpty());
  auto* copy_id = menu->addAction(tr("Copy Message-ID"));
  copy_id->setEnabled(one && !row->message_id.isEmpty());
  if (row != nullptr) {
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

  // What cannot be undone comes last.
  if (delete_action_->isVisible()) {
    menu->addSeparator();
    menu->addAction(delete_action_);
  }
}

void EMailMailboxView::toggle_seen() {
  QList<bool> states;
  const auto uids = selected_uids();
  for (const auto uid : uids) {
    if (const auto* row = session_->Row(uid); row != nullptr) {
      states.append(row->seen);
    }
  }
  if (states.isEmpty()) return;
  session_->SetFlags(uids, EMailFlag::kSEEN, EMailBatchToggleTarget(states));
}

void EMailMailboxView::toggle_flagged() {
  QList<bool> states;
  const auto uids = selected_uids();
  for (const auto uid : uids) {
    if (const auto* row = session_->Row(uid); row != nullptr) {
      states.append(row->flagged);
    }
  }
  if (states.isEmpty()) return;
  session_->SetFlags(uids, EMailFlag::kFLAGGED, EMailBatchToggleTarget(states));
}

void EMailMailboxView::next_unread() {
  // Top to bottom as the list shows it, threads opened.
  QList<QModelIndex> order;
  QList<bool> unread;
  for (auto at = proxy_->index(0, 0); at.isValid();
       at = message_view_->indexBelow(at)) {
    order.append(at);
    const auto* row = session_->Row(at.data(Model::kUidRole).toULongLong());
    unread.append(row != nullptr && !row->seen);
  }
  const auto current = message_view_->currentIndex();
  const auto from = static_cast<int>(
      order.indexOf(current.isValid() ? current.siblingAtColumn(0) : current));
  const auto next = EMailNextUnread(unread, from);
  if (next < 0) {
    set_status(session_->Remaining() > 0
                   ? tr("No other unread message on this page.")
                   : tr("No other unread message."));
    return;
  }
  message_view_->selectionModel()->setCurrentIndex(
      order.at(next),
      QItemSelectionModel::ClearAndSelect | QItemSelectionModel::Rows);
  message_view_->scrollTo(order.at(next));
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
    auto reading = origin;
    if (self) reading.reading = self->replace_reading_tab();
    EMailTabRegistry::Instance()->Expect(reading);
    EMailOpenAsTab(bytes, self, [self, ref, reading](qint64 document) {
      EMailTabRegistry::Instance()->BindDocument(ref, document);
      if (self) self->opened_reading_tab(reading.reading, document);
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

void EMailMailboxView::derive(int mode) {
  const auto* row = selected_row();
  if (row == nullptr || selected_uids().size() > 1) return;
  if (row->TooLarge()) {
    set_status(tr("This message is too large for this application to open."));
    return;
  }
  if (row->uid == shown_uid_ && !shown_.isEmpty()) {
    derive_from_shown(mode);
    return;
  }
  // Not here yet: download it now, and answer it when it arrives.
  const auto uid = row->uid;
  if (uid != shown_uid_ || fetch_request_ == 0) {
    select_timer_->stop();
    show_selected();
  }
  derive_when_fetched_ = uid;
  derive_mode_ = mode;
}

void EMailMailboxView::derive_from_shown(int mode) {
  const auto how = static_cast<EMailReplyMode>(mode);
  const auto* row = session_->Row(shown_uid_);
  if (shown_.isEmpty() || row == nullptr) return;
  const auto ref = shown_ref();
  if (in_drafts(ref.folder)) return;

  EMailMetaData source;
  bool readable = false;
  if (!ReadForReply(shown_, source, readable)) {
    set_status(tr("This message could not be read."));
    return;
  }
  const bool encrypted = !readable;
  // Encrypted: the text is in a tab it was decrypted to, if one is open. That
  // tab holds this very message, not one that merely shares its Message-ID.
  if (encrypted) {
    const auto tabs = EMailTabRegistry::Instance()->TabsFor(ref);
    for (auto* tab : tabs) {
      const auto* view = qobject_cast<EMailPageView*>(tab);
      const auto* message = view != nullptr ? view->ReadableMessage() : nullptr;
      if (message != nullptr) {
        source = *message;
        readable = true;
        break;
      }
    }
  }
  if (!readable && how == EMailReplyMode::kFORWARD) {
    set_status(tr("Decrypt it first (%1), then forward it.")
                   .arg(QKeySequence(Qt::CTRL | Qt::Key_D)
                            .toString(QKeySequence::NativeText)));
    return;
  }

  std::optional<EMailTabOrigin> compose(EMailTabOrigin{});
  compose->account_id = ref.account_id;
  if (how != EMailReplyMode::kFORWARD) {
    compose->reply_to = ref;
    compose->reply_where = where_text(ref.folder);
  }
  compose->answers_encrypted = encrypted;
  // As from a tab: the keys it was encrypted to choose the address the
  // answer is from, and with a good signature, the keys it is encrypted to.
  if (how != EMailReplyMode::kFORWARD && card_ != nullptr) {
    const auto channel = GFGpgCurrentChannel(GFModuleSdkContext());
    EMailVerificationResult checked;
    if (!DecodeVerificationPayload(card_->VerificationPayload(), checked)) {
      checked = {};
    }
    compose->answer_keys =
        AnswerKeysOf(channel, ReplyKeysOf(channel, card_->Recipients()),
                     checked.signatures, source.from);
  }
  EMailOpenDerived(source, how, compose, readable, this);
  if (!readable) {
    set_status(tr("Nothing is quoted: the message is still encrypted."));
  }
}

void EMailMailboxView::send_draft() {
  const auto* row = selected_row();
  if (row == nullptr || selected_uids().size() > 1) return;
  if (!in_drafts(session_->RefOf(row->uid).folder) || row->TooLarge()) return;
  if (row->uid == shown_uid_ && !shown_.isEmpty()) {
    send_shown_draft();
    return;
  }
  const auto uid = row->uid;
  if (uid != shown_uid_ || fetch_request_ == 0) {
    select_timer_->stop();
    show_selected();
  }
  send_when_fetched_ = uid;
}

void EMailMailboxView::send_shown_draft() {
  if (shown_.isEmpty()) return;
  const auto ref = shown_ref();
  if (!in_drafts(ref.folder)) return;

  EMailOutgoingMessage message;
  switch (FreezeDraft(shown_, message)) {
    case EMailFreezeResult::kOK:
      break;
    case EMailFreezeResult::kNO_SENDER:
    case EMailFreezeResult::kNO_RECIPIENT:
      set_status(
          tr("This draft needs a sender and at least one recipient "
             "before it can be sent. Open it in a tab to finish it."));
      return;
    case EMailFreezeResult::kSERIALIZE_FAILED:
      set_status(tr("This draft could not be read."));
      return;
  }

  // What it answers, when a tab holding this very draft knows: sending it
  // marks that one answered, and an answer to encrypted mail is looked at as
  // the tab's Send would. A draft that answers encrypted mail was saved here
  // only encrypted, so with no tab open it goes out as it was saved.
  EMailMailboxRef answered;
  bool answers_encrypted = false;
  auto* registry = EMailTabRegistry::Instance();
  for (auto* tab : registry->TabsFor(ref)) {
    const auto* view = qobject_cast<const EMailPageView*>(tab);
    if (view != nullptr && view->KeepsEncrypted()) answers_encrypted = true;
    const auto origin = registry->OriginOf(tab);
    if (origin && origin->reply_to.IsValid()) answered = origin->reply_to;
  }

  // The same last look the tab's Send gives, at the bytes that would go out.
  if (!EMailConfirmSend(this, CheckBeforeSend(message.eml, message.blind_rcpt,
                                              answers_encrypted))) {
    return;
  }
  auto* dialog = new EMailSendDialog(message, window());
  dialog->setAttribute(Qt::WA_DeleteOnClose);
  dialog->SetFollowUps(ref, answered);
  dialog->PreferAccount(ref.account_id);
  dialog->show();
}

auto EMailMailboxView::replace_reading_tab() -> quint64 {
  // Numbered across every Mailbox: the registry knows tabs by it.
  static quint64 next_reading = 0;
  const bool one_tab = EMailViewSetting(kOneReadingTabSetting, true).toBool();
  auto* registry = EMailTabRegistry::Instance();
  auto* previous = registry->ReadingTab(reading_);
  if (one_tab && previous != nullptr && reading_document_ != 0 &&
      !registry->Kept(previous)) {
    // Not edited, answered or saved, so closing it asks nothing.
    Commands().Invoke<gf::cmd::host::DocumentClose>(
        {{reading_document_, 0, u"email"_s}});
  }
  reading_ = 0;
  reading_document_ = 0;
  // Off: every tab stays, and none offers to.
  return one_tab ? ++next_reading : 0;
}

void EMailMailboxView::opened_reading_tab(quint64 reading, qint64 document) {
  if (document == 0) return;
  reading_ = reading;
  reading_document_ = document;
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
