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

#include <QHash>
#include <QIcon>
#include <QStyledItemDelegate>

#include "EMailMessageModel.h"

/**
 * @brief @p path drawn so it stays visible on a selected row: its Selected
 *        mode is the icon in @p selected, the selection's text colour.
 *
 * Most of the icons used here are the selection's own blue and would vanish
 * into the highlight otherwise.
 */
auto EMailSelectableIcon(const QString& path, const QColor& selected) -> QIcon;

/// The width @p text needs in @p font, rounded up so that eliding it to this
/// width never elides it.
auto EMailTextExtent(const QFont& font, const QString& text) -> int;

/// @p icon at @p extent, every opaque pixel in @p color.
auto EMailTintedPixmap(const QIcon& icon, int extent, const QColor& color)
    -> QPixmap;

/**
 * @brief The Mailbox's sorting and filtering, with the narrow columns'
 *        headers drawn as icons rather than words that do not fit.
 */
class EMailMailboxProxy : public EMailMessageFilterProxy {
  Q_OBJECT

 public:
  using EMailMessageFilterProxy::EMailMessageFilterProxy;

  [[nodiscard]] auto headerData(int section, Qt::Orientation orientation,
                                int role) const -> QVariant override;
};

/**
 * @brief Draws the Mailbox's messages, as table cells or as two lines.
 *
 * In a table the marks are glyphs and unread rows are bold. As two lines a
 * row reads: who and when, then the subject and its marks; nothing is
 * elided away but the text, so it fits any width.
 *
 * The protection mark repeats what the message's structure claims until it
 * has been checked, and then what checking found; a claim is never drawn in
 * the colour of a verdict.
 */
class EMailMailboxDelegate : public QStyledItemDelegate {
  Q_OBJECT

 public:
  explicit EMailMailboxDelegate(QWidget* owner);

  /// Two lines a message, or a table.
  void SetTwoLine(bool two_line);
  /// The rows come from several folders: each row names its own.
  void SetShowFolder(bool show_folder) { show_folder_ = show_folder; }
  /// Forgets the tinted icons, after the palette changed.
  void ClearCache() { icons_.clear(); }

  void paint(QPainter* painter, const QStyleOptionViewItem& option,
             const QModelIndex& index) const override;
  [[nodiscard]] auto sizeHint(const QStyleOptionViewItem& option,
                              const QModelIndex& index) const -> QSize override;
  auto helpEvent(QHelpEvent* event, QAbstractItemView* view,
                 const QStyleOptionViewItem& option, const QModelIndex& index)
      -> bool override;

 protected:
  void initStyleOption(QStyleOptionViewItem* option,
                       const QModelIndex& index) const override;

 private:
  void paint_status(QPainter* painter, const QStyleOptionViewItem& option,
                    const QModelIndex& index) const;
  void paint_two_line(QPainter* painter, const QStyleOptionViewItem& option,
                      const QModelIndex& index) const;
  /// The bar at the leading edge of a row that came in since the last visit.
  void paint_new_bar(QPainter* painter, const QStyleOptionViewItem& option,
                     const QModelIndex& index) const;
  /// Draws the row's marks right-aligned before @p right; returns where they
  /// begin.
  auto paint_marks(QPainter* painter, const QStyleOptionViewItem& option,
                   const QModelIndex& index, int right, int center_y) const
      -> int;
  [[nodiscard]] auto icon(const QString& path) const -> QIcon;
  /// The row's protection mark, in the colour of what checking found.
  [[nodiscard]] auto protection_icon(const QModelIndex& index) const -> QIcon;

  QWidget* owner_;
  bool two_line_{false};
  bool show_folder_{false};
  mutable QHash<QString, QIcon> icons_;
};
