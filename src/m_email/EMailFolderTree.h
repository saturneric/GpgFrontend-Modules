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
#include <QSet>
#include <QTreeWidget>
#include <functional>

#include "EMailImapWorker.h"

class QDialogButtonBox;
class QLabel;
class QLineEdit;
class QMenu;
class QTimer;

/// A saved search as the folder list shows it.
struct EMailFolderTreeSearch {
  /// Its index among every saved search, as stored.
  int index{-1};
  QString name;
  QString tip;
};

/**
 * @brief One account's folders, nested as the server names them, with their
 *        unread counts and the searches kept for the account after them.
 *
 * Remembers, per account, which folders were left expanded; the first time,
 * only the way to the folder being read is open, so a deep tree does not
 * take the height the folder list has.
 */
class EMailFolderTree : public QTreeWidget {
  Q_OBJECT

 public:
  explicit EMailFolderTree(QWidget* parent = nullptr);

  /// Lists @p folders of @p account_id, @p current selected, and @p searches.
  void SetFolders(const QString& account_id,
                  const QList<EMailFolderInfo>& folders, const QString& current,
                  const QList<EMailFolderTreeSearch>& searches);
  /// The unread count beside each folder; below 0: not known.
  void SetCounts(const std::function<int(const QString&)>& unseen);
  /// Selects @p path, opening the folders above it; empty: no folder. Emits
  /// nothing.
  void SetCurrentFolder(const QString& path);
  /// The saved search selected, or -1.
  [[nodiscard]] auto CurrentSavedSearch() const -> int;
  /// The same folders and searches as menu entries.
  void FillMenu(QMenu* menu);
  /// The folder @p from, and every folder inside it, is called @p to now:
  /// left expanded as they were.
  void FollowRename(const QString& from, const QString& to);

 signals:
  void SignalFolderChosen(const QString& path);
  void SignalSavedSearchChosen(int index);
  void SignalRemoveSavedSearch(int index);
  /// The user asked to mark every message in @p path read.
  void SignalMarkFolderRead(const QString& path);
  /// The user asked to search @p path.
  void SignalSearchFolder(const QString& path);
  /// The user asked for a new folder inside @p parent; empty: at the top.
  void SignalNewFolder(const QString& parent);
  void SignalRenameFolder(const QString& path);
  void SignalDeleteFolder(const QString& path);
  /// The user asked to empty @p path, the account's Trash.
  void SignalEmptyTrash(const QString& path);

 protected:
  void changeEvent(QEvent* event) override;
  /// A right click only opens the menu: the folder being read stays.
  void mousePressEvent(QMouseEvent* event) override;

 private:
  void rebuild();
  void item_chosen(QTreeWidgetItem* item);
  void context_menu(const QPoint& pos);
  void remember_expanded();
  void add_to_menu(QMenu* menu, QTreeWidgetItem* item);
  /// The folder listed at @p path, or nullptr.
  [[nodiscard]] auto folder_at(const QString& path) const
      -> const EMailFolderInfo*;

  QString account_id_;
  QList<EMailFolderInfo> folders_;
  QString current_;
  QList<EMailFolderTreeSearch> searches_;
  std::function<int(const QString&)> unseen_;
  /// The folders left expanded, by path.
  QSet<QString> expanded_;
  bool rebuilding_{false};
  /// Opens the folder the keyboard has rested on.
  QTimer* choose_timer_{};
};

/**
 * @brief Asks for the name of a new mail folder, or a new name for one.
 *
 * Laid out like the File Page's name dialog, so naming a folder looks the
 * same wherever it is done: a title, where the folder is, the name, and a
 * line under it saying what is wrong with the name or what will happen. The
 * button stays off until the name is usable, rather than the server refusing
 * it afterwards. The server is still asked when the folder is written.
 */
class EMailFolderNameDialog : public QDialog {
  Q_OBJECT

 public:
  /**
   * @brief A new folder inside @p parent_path (empty: at the top).
   *
   * @param location where it goes, as the user knows it: "Alice › Archive"
   * @param existing_paths every folder of the account, to refuse a taken name
   */
  EMailFolderNameDialog(const QString& parent_path, const QString& location,
                        const QStringList& existing_paths,
                        QWidget* parent = nullptr);

  /// A new name for the folder at @p path, now called @p current_name.
  EMailFolderNameDialog(const QString& path, const QString& current_name,
                        const QString& location,
                        const QStringList& existing_paths,
                        QWidget* parent = nullptr);

  /// The name typed, trimmed.
  [[nodiscard]] auto Name() const -> QString;

  /// The server's hierarchy separator, refused in the name as it is typed
  /// (Dovecot's is often "."); null when unknown.
  void SetSeparator(QChar separator);

 protected:
  void changeEvent(QEvent* event) override;

 private:
  void init_ui(const QString& location, const QString& current_name);
  void update_state();
  /// The hint muted while it only says what will happen.
  void apply_hint_tone();

  QString parent_path_;
  /// The folder being renamed; empty for a new one.
  QString original_path_;
  QStringList existing_paths_;
  QChar separator_;
  bool hint_is_problem_{false};

  QLabel* hint_label_{};
  QLineEdit* name_edit_{};
  QDialogButtonBox* button_box_{};
};
