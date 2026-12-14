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

#include "EMailFolderTree.h"

#include <GFModule.h>

#include <QApplication>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QMouseEvent>
#include <QPushButton>
#include <QScopedValueRollback>
#include <QTimer>
#include <QTreeWidgetItemIterator>
#include <QVBoxLayout>

#include "EMailHelper.h"
#include "EMailMailboxDelegates.h"
#include "EMailViewLayout.h"
#include "EMailViewStyle.h"

using namespace Qt::StringLiterals;

namespace {

/// The folders left expanded, by account: {"account": ["path", ...]}.
constexpr auto kExpandedSetting = "mailbox/expanded";

/// A folder item's path; a saved search item's index.
constexpr int kFolderPathRole = Qt::UserRole + 1;
constexpr int kSavedSearchRole = Qt::UserRole + 2;
/// How long the arrow keys rest on a folder before it is opened.
constexpr int kKeyboardChooseDelayMs = 250;

auto StoredExpanded() -> QVariantMap {
  return EMailViewSetting(kExpandedSetting, {}).toMap();
}

}  // namespace

EMailFolderTree::EMailFolderTree(QWidget* parent) : QTreeWidget(parent) {
  setFrameShape(QFrame::NoFrame);
  setSelectionMode(QAbstractItemView::SingleSelection);
  setHeaderHidden(true);
  setColumnCount(2);
  setIndentation(12);
  setUniformRowHeights(true);
  setContextMenuPolicy(Qt::CustomContextMenu);
  header()->setStretchLastSection(false);
  header()->setSectionResizeMode(0, QHeaderView::Stretch);
  header()->setSectionResizeMode(1, QHeaderView::ResizeToContents);

  // A click opens the folder at once; the arrow keys wait for a pause, so
  // passing over folders does not list each of them.
  choose_timer_ = new QTimer(this);
  choose_timer_->setSingleShot(true);
  choose_timer_->setInterval(kKeyboardChooseDelayMs);
  connect(choose_timer_, &QTimer::timeout, this,
          [this]() { item_chosen(currentItem()); });
  connect(this, &QTreeWidget::currentItemChanged, this,
          [this](QTreeWidgetItem* item) {
            if (rebuilding_) return;
            if (QApplication::mouseButtons() != Qt::NoButton) {
              choose_timer_->stop();
              item_chosen(item);
              return;
            }
            choose_timer_->start();
          });
  connect(this, &QTreeWidget::customContextMenuRequested, this,
          &EMailFolderTree::context_menu);
  connect(this, &QTreeWidget::itemExpanded, this,
          &EMailFolderTree::remember_expanded);
  connect(this, &QTreeWidget::itemCollapsed, this,
          &EMailFolderTree::remember_expanded);
}

void EMailFolderTree::SetFolders(const QString& account_id,
                                 const QList<EMailFolderInfo>& folders,
                                 const QString& current,
                                 const QList<EMailFolderTreeSearch>& searches) {
  if (account_id != account_id_) {
    account_id_ = account_id;
    expanded_.clear();
    for (const auto& path : StoredExpanded().value(account_id).toStringList()) {
      expanded_.insert(path);
    }
  }
  folders_ = folders;
  current_ = current;
  searches_ = searches;
  rebuild();
}

void EMailFolderTree::rebuild() {
  choose_timer_->stop();
  const QScopedValueRollback guard(rebuilding_, true);
  const QSignalBlocker blocker(this);
  clear();
  const auto selected = palette().color(QPalette::HighlightedText);
  const auto folder_icon = EMailSelectableIcon(kEMailIconFolder, selected);

  // Nested as the server names them: "Work/Projects" under "Work", which
  // the server may list or not.
  QHash<QString, QTreeWidgetItem*> nodes;
  const auto node_for = [&](const QString& path) -> QTreeWidgetItem* {
    if (auto* found = nodes.value(path); found != nullptr) return found;
    const auto cut = path.lastIndexOf(u'/');
    auto* parent = cut > 0 ? nodes.value(path.left(cut)) : nullptr;
    auto* item = parent != nullptr ? new QTreeWidgetItem(parent)
                                   : new QTreeWidgetItem(this);
    item->setText(0, EMailFolderPathLeaf(path));
    item->setIcon(0, folder_icon);
    item->setData(0, kFolderPathRole, path);
    // Not a folder of its own until the listing says so.
    item->setFlags(Qt::ItemIsEnabled);
    nodes.insert(path, item);
    return item;
  };

  QTreeWidgetItem* current = nullptr;
  for (const auto& folder : folders_) {
    const auto parts = folder.path.split(u'/', Qt::SkipEmptyParts);
    QString prefix;
    for (int i = 0; i + 1 < parts.size(); ++i) {
      if (i > 0) prefix += u'/';
      prefix += parts.at(i);
      node_for(prefix);
    }
    auto* item = node_for(folder.path);
    item->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable);
    item->setToolTip(
        0, EMailPlainTip(EMailFolderPathSplit(folder.path).join(u'/')));
    if (!folder.display_name.isEmpty()) item->setText(0, folder.display_name);
    // Every folder has an icon, so the names line up.
    if (folder.is_inbox) {
      item->setText(0, tr("Inbox"));
      item->setIcon(0, EMailSelectableIcon(kEMailIconInbox, selected));
    } else if (folder.is_drafts) {
      item->setIcon(0, EMailSelectableIcon(kEMailIconDrafts, selected));
    } else if (folder.is_sent) {
      item->setIcon(0, EMailSelectableIcon(kEMailIconSend, selected));
    } else if (folder.is_archive) {
      item->setIcon(0, EMailSelectableIcon(kEMailIconArchive, selected));
    } else if (folder.is_trash) {
      item->setIcon(0, EMailSelectableIcon(kEMailIconTrash, selected));
    }
    if (folder.path == current_) current = item;
  }

  // The searches kept for this account, after its folders.
  if (!searches_.isEmpty()) {
    auto* heading = new QTreeWidgetItem(this);
    heading->setText(0, tr("Saved Searches"));
    heading->setFlags(Qt::ItemIsEnabled);
    const auto search_icon =
        EMailSelectableIcon(kEMailIconSavedSearch, selected);
    for (const auto& search : searches_) {
      auto* item = new QTreeWidgetItem(heading);
      item->setText(0, search.name);
      item->setIcon(0, search_icon);
      item->setToolTip(0, EMailPlainTip(search.tip));
      item->setData(0, kSavedSearchRole, search.index);
    }
    heading->setExpanded(true);
  }

  // What was left open, and always the way to the folder being read.
  for (auto it = nodes.cbegin(); it != nodes.cend(); ++it) {
    if (expanded_.contains(it.key())) it.value()->setExpanded(true);
  }
  for (auto* above = current != nullptr ? current->parent() : nullptr;
       above != nullptr; above = above->parent()) {
    above->setExpanded(true);
  }
  if (current != nullptr) setCurrentItem(current);
  if (unseen_) SetCounts(unseen_);
}

void EMailFolderTree::SetCounts(
    const std::function<int(const QString&)>& unseen) {
  unseen_ = unseen;
  if (!unseen_) return;
  QTreeWidgetItemIterator it(this);
  for (; *it != nullptr; ++it) {
    auto* item = *it;
    if ((item->flags() & Qt::ItemIsSelectable) == 0) continue;
    const auto path = item->data(0, kFolderPathRole).toString();
    if (path.isEmpty()) continue;
    const auto count = unseen_(path);
    item->setText(1, EMailCompactCount(count));
    item->setTextAlignment(1, Qt::AlignRight | Qt::AlignVCenter);
    item->setToolTip(1,
                     count > 0 ? tr("%n unread", nullptr, count) : QString());
    auto font = item->font(0);
    font.setBold(count > 0);
    item->setFont(0, font);
  }
}

void EMailFolderTree::SetCurrentFolder(const QString& path) {
  choose_timer_->stop();
  current_ = path;
  const QScopedValueRollback guard(rebuilding_, true);
  const QSignalBlocker blocker(this);
  if (path.isEmpty()) {
    setCurrentItem(nullptr);
    clearSelection();
    return;
  }
  QTreeWidgetItemIterator it(this);
  for (; *it != nullptr; ++it) {
    if ((*it)->data(0, kFolderPathRole).toString() != path ||
        ((*it)->flags() & Qt::ItemIsSelectable) == 0) {
      continue;
    }
    for (auto* above = (*it)->parent(); above != nullptr;
         above = above->parent()) {
      above->setExpanded(true);
    }
    if (currentItem() != *it) setCurrentItem(*it);
    return;
  }
}

auto EMailFolderTree::CurrentSavedSearch() const -> int {
  const auto* item = currentItem();
  if (item == nullptr) return -1;
  const auto search = item->data(0, kSavedSearchRole);
  return search.isValid() ? search.toInt() : -1;
}

void EMailFolderTree::item_chosen(QTreeWidgetItem* item) {
  if (item == nullptr) return;
  if (const auto search = item->data(0, kSavedSearchRole); search.isValid()) {
    emit SignalSavedSearchChosen(search.toInt());
    return;
  }
  if ((item->flags() & Qt::ItemIsSelectable) == 0) return;
  const auto path = item->data(0, kFolderPathRole).toString();
  if (path.isEmpty()) return;
  current_ = path;
  emit SignalFolderChosen(path);
}

auto EMailFolderTree::folder_at(const QString& path) const
    -> const EMailFolderInfo* {
  for (const auto& folder : folders_) {
    if (folder.path == path) return &folder;
  }
  return nullptr;
}

void EMailFolderTree::mousePressEvent(QMouseEvent* event) {
  // Making the folder under a right click current would open it: renaming
  // or deleting another folder would first list it, and leave the folder
  // being read. The menu comes from the context menu event all the same.
  if (event->button() == Qt::RightButton) {
    event->ignore();
    return;
  }
  QTreeWidget::mousePressEvent(event);
}

void EMailFolderTree::context_menu(const QPoint& pos) {
  auto* item = itemAt(pos);
  QMenu menu(this);
  // Below the folders: a folder at the top.
  if (item == nullptr) {
    if (account_id_.isEmpty()) return;
    connect(menu.addAction(tr("New Folder...")), &QAction::triggered, this,
            [this]() { emit SignalNewFolder({}); });
    menu.exec(viewport()->mapToGlobal(pos));
    return;
  }
  if (const auto search = item->data(0, kSavedSearchRole); search.isValid()) {
    connect(menu.addAction(tr("Remove Saved Search")), &QAction::triggered,
            this, [this, index = search.toInt()]() {
              emit SignalRemoveSavedSearch(index);
            });
  } else {
    const auto path = item->data(0, kFolderPathRole).toString();
    if (path.isEmpty()) return;
    // A folder that only holds folders: one more can go inside it, and
    // nothing else is done to it from here.
    if ((item->flags() & Qt::ItemIsSelectable) == 0) {
      connect(menu.addAction(tr("New Folder...")), &QAction::triggered, this,
              [this, path]() { emit SignalNewFolder(path); });
      menu.exec(viewport()->mapToGlobal(pos));
      return;
    }
    auto* read = menu.addAction(tr("Mark All as Read"));
    // Unknown counts as possibly unread: the server has the last word.
    read->setEnabled(!unseen_ || unseen_(path) != 0);
    connect(read, &QAction::triggered, this,
            [this, path]() { emit SignalMarkFolderRead(path); });
    connect(menu.addAction(QIcon(kEMailIconSearch), tr("Search This Folder")),
            &QAction::triggered, this,
            [this, path]() { emit SignalSearchFolder(path); });

    const auto* folder = folder_at(path);
    menu.addSeparator();
    connect(menu.addAction(tr("New Folder...")), &QAction::triggered, this,
            [this, path]() { emit SignalNewFolder(path); });
    const auto locked =
        folder != nullptr ? EMailFolderLockedReason(*folder) : QString();
    auto* rename = menu.addAction(tr("Rename..."));
    rename->setEnabled(folder != nullptr && locked.isEmpty());
    connect(rename, &QAction::triggered, this,
            [this, path]() { emit SignalRenameFolder(path); });

    // What deletes comes last, after a separator.
    menu.addSeparator();
    if (folder != nullptr && folder->is_trash) {
      connect(menu.addAction(tr("Empty Trash...")), &QAction::triggered, this,
              [this, path]() { emit SignalEmptyTrash(path); });
    }
    auto* remove = menu.addAction(tr("Delete Folder..."));
    // The server is asked again before anything is deleted; this only spares
    // asking it what is plain from here.
    remove->setEnabled(folder != nullptr && locked.isEmpty() &&
                       item->childCount() == 0);
    connect(remove, &QAction::triggered, this,
            [this, path]() { emit SignalDeleteFolder(path); });
    // Why an entry is off; menus hide tooltips unless asked.
    menu.setToolTipsVisible(true);
    if (!locked.isEmpty()) {
      rename->setToolTip(locked);
      remove->setToolTip(locked);
    } else if (item->childCount() != 0) {
      remove->setToolTip(
          tr("It holds other folders. Delete or move those first."));
    }
  }
  menu.exec(viewport()->mapToGlobal(pos));
}

void EMailFolderTree::remember_expanded() {
  if (rebuilding_ || account_id_.isEmpty()) return;
  expanded_.clear();
  QTreeWidgetItemIterator it(this);
  for (; *it != nullptr; ++it) {
    const auto path = (*it)->data(0, kFolderPathRole).toString();
    if (!path.isEmpty() && (*it)->isExpanded()) expanded_.insert(path);
  }

  auto stored = StoredExpanded();
  stored.insert(account_id_, QStringList(expanded_.cbegin(), expanded_.cend()));
  SetEMailViewSetting(kExpandedSetting, stored);
}

void EMailFolderTree::FollowRename(const QString& from, const QString& to) {
  if (account_id_.isEmpty() || from.isEmpty() || to.isEmpty()) return;
  const auto inside = from + u'/';
  QSet<QString> renamed;
  for (const auto& path : std::as_const(expanded_)) {
    if (path == from || path.startsWith(inside)) {
      renamed.insert(to + path.mid(from.size()));
    } else {
      renamed.insert(path);
    }
  }
  if (renamed == expanded_) return;
  expanded_ = renamed;
  auto stored = StoredExpanded();
  stored.insert(account_id_, QStringList(expanded_.cbegin(), expanded_.cend()));
  SetEMailViewSetting(kExpandedSetting, stored);
}

void EMailFolderTree::FillMenu(QMenu* menu) {
  for (int i = 0; i < topLevelItemCount(); ++i) {
    add_to_menu(menu, topLevelItem(i));
  }
}

void EMailFolderTree::add_to_menu(QMenu* menu, QTreeWidgetItem* item) {
  const bool selectable = (item->flags() & Qt::ItemIsSelectable) != 0;
  const auto add_entry = [this, item](QMenu* to) {
    auto* action = to->addAction(item->icon(0), EMailMenuText(item->text(0)));
    const auto path = item->data(0, kFolderPathRole).toString();
    const auto search = item->data(0, kSavedSearchRole);
    action->setCheckable(true);
    action->setChecked(item == currentItem());
    if (search.isValid()) {
      connect(action, &QAction::triggered, this,
              [this, index = search.toInt()]() {
                emit SignalSavedSearchChosen(index);
              });
    } else {
      connect(action, &QAction::triggered, this, [this, path]() {
        SetCurrentFolder(path);
        emit SignalFolderChosen(path);
      });
    }
    if (!item->text(1).isEmpty()) {
      action->setText(
          EMailMenuText(u"%1  (%2)"_s.arg(item->text(0), item->text(1))));
    }
  };
  if (item->childCount() == 0) {
    if (selectable) add_entry(menu);
    return;
  }
  auto* sub = menu->addMenu(item->icon(0), EMailMenuText(item->text(0)));
  if (selectable) {
    add_entry(sub);
    sub->addSeparator();
  }
  for (int i = 0; i < item->childCount(); ++i) add_to_menu(sub, item->child(i));
}

void EMailFolderTree::changeEvent(QEvent* event) {
  QTreeWidget::changeEvent(event);
  // The icons are tinted in the selection's colours.
  if (gf::ui::IsRestyle(event)) rebuild();
}

// ------------------------------------------------------- the name dialog

EMailFolderNameDialog::EMailFolderNameDialog(const QString& parent_path,
                                             const QString& location,
                                             const QStringList& existing_paths,
                                             QWidget* parent)
    : QDialog(parent),
      parent_path_(parent_path),
      existing_paths_(existing_paths) {
  init_ui(location, {});
}

EMailFolderNameDialog::EMailFolderNameDialog(const QString& path,
                                             const QString& current_name,
                                             const QString& location,
                                             const QStringList& existing_paths,
                                             QWidget* parent)
    : QDialog(parent), original_path_(path), existing_paths_(existing_paths) {
  const auto slash = path.lastIndexOf(u'/');
  parent_path_ = slash < 0 ? QString() : path.left(slash);
  init_ui(location, current_name);
}

void EMailFolderNameDialog::init_ui(const QString& location,
                                    const QString& current_name) {
  const bool renaming = !original_path_.isEmpty();
  setModal(true);
  setWindowTitle(renaming ? tr("Rename Folder") : tr("New Folder"));
  resize(460, 180);

  auto* root_layout = new QVBoxLayout(this);
  root_layout->setContentsMargins(18, 18, 18, 18);
  root_layout->setSpacing(12);

  auto* title_label = new QLabel(
      renaming ? tr("Rename this folder") : tr("Create a new folder"), this);
  auto title_font = title_label->font();
  title_font.setBold(true);
  title_font.setPointSize(title_font.pointSize() + 1);
  title_label->setFont(title_font);

  // Folder and account names come from the server: never rich text.
  auto* location_label = new QLabel(tr("Location: %1").arg(location), this);
  location_label->setTextFormat(Qt::PlainText);
  location_label->setTextInteractionFlags(Qt::TextSelectableByMouse);
  location_label->setWordWrap(true);

  name_edit_ = new QLineEdit(this);
  name_edit_->setClearButtonEnabled(true);
  name_edit_->setPlaceholderText(tr("Folder name"));

  hint_label_ = new QLabel(this);
  hint_label_->setWordWrap(true);
  hint_label_->setTextFormat(Qt::PlainText);
  hint_label_->setAlignment(Qt::AlignLeft | Qt::AlignTop);
  // Room for two lines from the start: a hint that wraps while typing must
  // not squeeze the rows above it, or make the dialog jump.
  hint_label_->setMinimumHeight(hint_label_->fontMetrics().lineSpacing() * 2);

  auto* form_layout = new QFormLayout();
  form_layout->setLabelAlignment(Qt::AlignRight | Qt::AlignVCenter);
  form_layout->addRow(tr("Name:"), name_edit_);

  button_box_ = new QDialogButtonBox(
      QDialogButtonBox::Ok | QDialogButtonBox::Cancel, Qt::Horizontal, this);
  button_box_->button(QDialogButtonBox::Ok)
      ->setText(renaming ? tr("Rename") : tr("Create"));

  root_layout->addWidget(title_label);
  root_layout->addWidget(location_label);
  root_layout->addLayout(form_layout);
  root_layout->addWidget(hint_label_);
  root_layout->addStretch();
  root_layout->addWidget(button_box_);

  connect(name_edit_, &QLineEdit::textChanged, this,
          &EMailFolderNameDialog::update_state);
  connect(button_box_, &QDialogButtonBox::accepted, this, &QDialog::accept);
  connect(button_box_, &QDialogButtonBox::rejected, this, &QDialog::reject);

  name_edit_->setText(current_name);
  update_state();
  name_edit_->setFocus();
  // The first keystroke replaces the name.
  name_edit_->selectAll();
}

auto EMailFolderNameDialog::Name() const -> QString {
  return name_edit_->text().trimmed();
}

void EMailFolderNameDialog::SetSeparator(QChar separator) {
  separator_ = separator;
  update_state();
}

void EMailFolderNameDialog::update_state() {
  using S = EMailFolderNameStatus;
  const bool renaming = !original_path_.isEmpty();
  const auto [status, problem] =
      EMailCheckFolderName(name_edit_->text(), parent_path_, existing_paths_,
                           original_path_, separator_);

  QString message;
  switch (status) {
    case S::kEMPTY:
      message = tr("Enter a folder name.");
      break;
    case S::kINVALID:
      message = problem;
      break;
    case S::kUNCHANGED:
      message = tr("Enter a name different from the current one.");
      break;
    case S::kALREADY_EXISTS:
      message = tr("A folder with this name is already there.");
      break;
    case S::kOK:
      message = renaming
                    ? tr("Renamed on the mail server, with the folders in it.")
                    : tr("The folder will be created on the mail server.");
      break;
  }

  button_box_->button(QDialogButtonBox::Ok)->setEnabled(status == S::kOK);
  hint_label_->setText(message);
  // A screen reader on the name box hears why Create is off.
  name_edit_->setAccessibleDescription(message);
  // An empty box, or the name as it was, is not a mistake yet.
  hint_is_problem_ = status == S::kINVALID || status == S::kALREADY_EXISTS;
  apply_hint_tone();
}

void EMailFolderNameDialog::apply_hint_tone() {
  auto palette = hint_label_->palette();
  palette.setColor(QPalette::WindowText,
                   EMailToneColor(this, hint_is_problem_ ? EMailTone::kDEFAULT
                                                         : EMailTone::kMUTED));
  hint_label_->setPalette(palette);
}

void EMailFolderNameDialog::changeEvent(QEvent* event) {
  QDialog::changeEvent(event);
  // The tone is asked of the theme again: a colour kept from before would
  // stay the old theme's.
  if (event->type() == QEvent::PaletteChange ||
      event->type() == QEvent::StyleChange) {
    if (hint_label_ != nullptr) apply_hint_tone();
  }
}
