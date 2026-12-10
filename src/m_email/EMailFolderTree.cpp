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
#include <QHeaderView>
#include <QMenu>
#include <QScopedValueRollback>
#include <QTimer>
#include <QTreeWidgetItemIterator>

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

void EMailFolderTree::context_menu(const QPoint& pos) {
  auto* item = itemAt(pos);
  if (item == nullptr) return;
  QMenu menu(this);
  if (const auto search = item->data(0, kSavedSearchRole); search.isValid()) {
    connect(menu.addAction(tr("Remove Saved Search")), &QAction::triggered,
            this, [this, index = search.toInt()]() {
              emit SignalRemoveSavedSearch(index);
            });
  } else {
    if ((item->flags() & Qt::ItemIsSelectable) == 0) return;
    const auto path = item->data(0, kFolderPathRole).toString();
    if (path.isEmpty()) return;
    auto* read = menu.addAction(tr("Mark All as Read"));
    // Unknown counts as possibly unread: the server has the last word.
    read->setEnabled(!unseen_ || unseen_(path) != 0);
    connect(read, &QAction::triggered, this,
            [this, path]() { emit SignalMarkFolderRead(path); });
    connect(menu.addAction(QIcon(kEMailIconSearch), tr("Search This Folder")),
            &QAction::triggered, this,
            [this, path]() { emit SignalSearchFolder(path); });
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

void EMailFolderTree::FillMenu(QMenu* menu) {
  for (int i = 0; i < topLevelItemCount(); ++i) {
    add_to_menu(menu, topLevelItem(i));
  }
}

void EMailFolderTree::add_to_menu(QMenu* menu, QTreeWidgetItem* item) {
  const bool selectable = (item->flags() & Qt::ItemIsSelectable) != 0;
  const auto add_entry = [this, item](QMenu* to) {
    auto* action = to->addAction(item->icon(0), item->text(0));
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
      action->setText(u"%1  (%2)"_s.arg(item->text(0), item->text(1)));
    }
  };
  if (item->childCount() == 0) {
    if (selectable) add_entry(menu);
    return;
  }
  auto* sub = menu->addMenu(item->icon(0), item->text(0));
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
