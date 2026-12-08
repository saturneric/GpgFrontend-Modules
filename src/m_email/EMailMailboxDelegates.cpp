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

#include "EMailMailboxDelegates.h"

#include <cmath>

#include <QAbstractItemView>
#include <QApplication>
#include <QHelpEvent>
#include <QPainter>
#include <QToolTip>

#include "EMailViewStyle.h"

using namespace Qt::StringLiterals;

namespace {

using Model = EMailMessageModel;
using CheckState = EMailRowCheck::State;

/// The gap between the two lines of a row, and around them.
constexpr int kLineGap = 2;
constexpr int kRowPadding = 5;
/// The marks' size and the space between them.
constexpr int kGlyph = 14;
constexpr int kGlyphGap = 4;

/// The tone a protection mark is written in: what checking it found.
auto ProtectionTone(const QModelIndex& index) -> EMailTone {
  switch (static_cast<CheckState>(index.data(Model::kCheckRole).toInt())) {
    case CheckState::kGOOD:
    case CheckState::kCAN_DECRYPT:
      return EMailTone::kGOOD;
    case CheckState::kBAD:
      return EMailTone::kDANGER;
    case CheckState::kKEY_MISSING:
    case CheckState::kCAVEAT:
    case CheckState::kERROR:
      return EMailTone::kWARN;
    case CheckState::kNO_SECRET:
    case CheckState::kPENDING:
      return EMailTone::kMUTED;
    case CheckState::kUNKNOWN:
      break;
  }
  return EMailTone::kDEFAULT;
}

auto ProtectionIconPath(const QModelIndex& index) -> QString {
  const auto state =
      static_cast<CheckState>(index.data(Model::kCheckRole).toInt());
  switch (static_cast<EMailListedProtection>(
      index.data(Model::kProtectionRole).toInt())) {
    case EMailListedProtection::kENCRYPTED:
      return state == CheckState::kCAN_DECRYPT ? u":/icons/unlock.png"_s
                                               : u":/icons/lock.png"_s;
    case EMailListedProtection::kSIGNED:
      switch (state) {
        case CheckState::kGOOD:
          return u":/icons/check.png"_s;
        case CheckState::kBAD:
          // Filled, so a forgery does not look like a key that is only
          // missing; the colour says it again.
          return u":/icons/warning-filling.png"_s;
        case CheckState::kKEY_MISSING:
        case CheckState::kCAVEAT:
        case CheckState::kERROR:
          return u":/icons/warning.png"_s;
        default:
          return u":/icons/signature.png"_s;
      }
    case EMailListedProtection::kINLINE:
    case EMailListedProtection::kNONE:
      break;
  }
  return {};
}

auto Column(const QModelIndex& index, int column) -> QString {
  return index.siblingAtColumn(column).data(Qt::DisplayRole).toString();
}

auto ColumnTip(const QModelIndex& index, int column) -> QString {
  return index.siblingAtColumn(column).data(Qt::ToolTipRole).toString();
}

}  // namespace

auto EMailTextExtent(const QFont& font, const QString& text) -> int {
  // QFontMetrics::horizontalAdvance() rounds, and elidedText() measures the
  // true width: a box exactly as wide as the rounded advance can be a
  // fraction too narrow, and the whole text is elided for it.
  return static_cast<int>(std::ceil(QFontMetricsF(font).horizontalAdvance(text)));
}

auto EMailTintedPixmap(const QIcon& icon, int extent, const QColor& color)
    -> QPixmap {
  auto pixmap = icon.pixmap(QSize(extent, extent));
  QPainter painter(&pixmap);
  painter.setCompositionMode(QPainter::CompositionMode_SourceIn);
  painter.fillRect(pixmap.rect(), color);
  return pixmap;
}

auto EMailSelectableIcon(const QString& path, const QColor& selected) -> QIcon {
  // The file for every mode but Selected, which is drawn in @p selected.
  QIcon icon(path);
  const QIcon plain(path);
  for (const int extent : {16, 32, 64}) {
    icon.addPixmap(EMailTintedPixmap(plain, extent, selected), QIcon::Selected);
  }
  return icon;
}

// ------------------------------------------------------------------- proxy

auto EMailMailboxProxy::headerData(int section, Qt::Orientation orientation,
                                   int role) const -> QVariant {
  if (orientation == Qt::Horizontal && section == Model::kPROTECTION) {
    if (role == Qt::DecorationRole) return QIcon(u":/icons/lock.png"_s);
    if (role == Qt::DisplayRole) return QString();
  }
  if (orientation == Qt::Horizontal && section == Model::kATTACHMENT &&
      role == Qt::DecorationRole) {
    return QIcon(u":/icons/attachment.png"_s);
  }
  return EMailMessageFilterProxy::headerData(section, orientation, role);
}

// ---------------------------------------------------------------- delegate

EMailMailboxDelegate::EMailMailboxDelegate(QWidget* owner)
    : QStyledItemDelegate(owner), owner_(owner) {}

void EMailMailboxDelegate::SetTwoLine(bool two_line) { two_line_ = two_line; }

auto EMailMailboxDelegate::icon(const QString& path) const -> QIcon {
  auto it = icons_.find(path);
  if (it == icons_.end()) {
    it = icons_.insert(
        path, EMailSelectableIcon(
                  path, owner_->palette().color(QPalette::HighlightedText)));
  }
  return it.value();
}

auto EMailMailboxDelegate::protection_icon(const QModelIndex& index) const
    -> QIcon {
  const auto path = ProtectionIconPath(index);
  if (path.isEmpty()) return {};
  const auto tone = ProtectionTone(index);
  // The glyph files are drawn for a dark ground, one of them white: a verdict
  // has to be drawn in its own colour to be seen on an unselected row at all.
  if (tone == EMailTone::kDEFAULT) return icon(path);
  const auto key = u"%1#%2"_s.arg(path).arg(static_cast<int>(tone));
  auto it = icons_.find(key);
  if (it == icons_.end()) {
    const QIcon plain(path);
    const auto color = EMailToneColor(owner_, tone);
    const auto selected = owner_->palette().color(QPalette::HighlightedText);
    QIcon tinted;
    for (const int extent : {16, 32, 64}) {
      tinted.addPixmap(EMailTintedPixmap(plain, extent, color), QIcon::Normal);
      tinted.addPixmap(EMailTintedPixmap(plain, extent, selected),
                       QIcon::Selected);
    }
    it = icons_.insert(key, tinted);
  }
  return it.value();
}

auto EMailMailboxDelegate::sizeHint(const QStyleOptionViewItem& option,
                                    const QModelIndex& index) const -> QSize {
  auto size = QStyledItemDelegate::sizeHint(option, index);
  const QFontMetrics metrics(option.font);
  if (two_line_) {
    size.setHeight((metrics.height() * 2) + kLineGap + (kRowPadding * 2));
  } else {
    size.setHeight(qMax(size.height(), metrics.height() + 6));
  }
  return size;
}

void EMailMailboxDelegate::paint(QPainter* painter,
                                 const QStyleOptionViewItem& option,
                                 const QModelIndex& index) const {
  if (two_line_) {
    paint_two_line(painter, option, index);
    return;
  }
  if (index.column() == Model::kSTATUS) {
    paint_status(painter, option, index);
    return;
  }
  QStyledItemDelegate::paint(painter, option, index);
}

void EMailMailboxDelegate::initStyleOption(QStyleOptionViewItem* option,
                                           const QModelIndex& index) const {
  QStyledItemDelegate::initStyleOption(option, index);
  if (index.data(Model::kUnreadRole).toBool()) option->font.setBold(true);

  auto tone = EMailTone::kDEFAULT;
  switch (index.column()) {
    case Model::kSIZE:
      option->text = EMailHumanSize(index.data(Model::kSortRole).toLongLong());
      tone = EMailTone::kMUTED;
      break;
    case Model::kDATE:
    case Model::kFOLDER:
      tone = EMailTone::kMUTED;
      break;
    case Model::kPROTECTION: {
      // A glyph only; what it means is the cell's tooltip.
      option->text.clear();
      if (const auto glyph = protection_icon(index); !glyph.isNull()) {
        option->features |= QStyleOptionViewItem::HasDecoration;
        option->icon = glyph;
        option->decorationAlignment = Qt::AlignCenter;
      }
      break;
    }
    case Model::kATTACHMENT:
      if (index.data(Model::kAttachmentRole).toBool()) {
        option->features |= QStyleOptionViewItem::HasDecoration;
        option->icon = icon(u":/icons/attachment.png"_s);
        option->decorationAlignment = Qt::AlignCenter;
      }
      break;
    default:
      break;
  }

  auto color = tone == EMailTone::kDEFAULT
                   ? option->palette.color(QPalette::Text)
                   : EMailToneColor(owner_, tone);
  if (index.data(Model::kDimmedRole).toBool()) {
    // Rows from the session's cache are drawn faintly until the server
    // confirms them, so nothing claims to be fresher than it is.
    color.setAlpha(130);
  }
  option->palette.setColor(QPalette::Text, color);
}

void EMailMailboxDelegate::paint_status(QPainter* painter,
                                        const QStyleOptionViewItem& option,
                                        const QModelIndex& index) const {
  auto style_option = option;
  initStyleOption(&style_option, index);
  style_option.text.clear();
  style_option.icon = QIcon();
  auto* style = style_option.widget != nullptr ? style_option.widget->style()
                                               : QApplication::style();
  style->drawControl(QStyle::CE_ItemViewItem, &style_option, painter,
                     style_option.widget);

  const auto selected = (option.state & QStyle::State_Selected) != 0;
  const auto rect = option.rect.adjusted(4, 0, -2, 0);
  const int glyph = qMin(rect.height() - 4, kGlyph);
  int x = rect.left();

  painter->save();
  painter->setRenderHint(QPainter::Antialiasing);
  paint_new_bar(painter, option, index);
  if (index.data(Model::kUnreadRole).toBool()) {
    painter->setPen(Qt::NoPen);
    painter->setBrush(option.palette.color(selected ? QPalette::HighlightedText
                                                    : QPalette::Highlight));
    painter->drawEllipse(QPointF(x + 4.0, rect.center().y() + 0.5), 3.5, 3.5);
  }
  x += 12;
  const auto mode = selected ? QIcon::Selected : QIcon::Normal;
  const auto mark = [&](const QString& path) {
    const QRect target(x, rect.top() + ((rect.height() - glyph) / 2), glyph,
                       glyph);
    icon(path).paint(painter, target, Qt::AlignCenter, mode);
    x += glyph + 3;
  };
  if (index.data(Model::kFlaggedRole).toBool()) mark(u":/icons/flag.png"_s);
  if (index.data(Model::kInTabRole).toBool()) {
    mark(u":/icons/email-open.png"_s);
  } else if (index.data(Model::kAnsweredRole).toBool()) {
    mark(u":/icons/reply.png"_s);
  }
  painter->restore();
}

void EMailMailboxDelegate::paint_new_bar(QPainter* painter,
                                         const QStyleOptionViewItem& option,
                                         const QModelIndex& index) const {
  if (!index.data(Model::kNewRole).toBool()) return;
  // A bar at the row's leading edge: mail that came in since the last visit.
  const auto selected = (option.state & QStyle::State_Selected) != 0;
  const QRect bar(option.rect.left() + 1, option.rect.top() + 3, 3,
                  option.rect.height() - 6);
  painter->setPen(Qt::NoPen);
  painter->setBrush(option.palette.color(selected ? QPalette::HighlightedText
                                                  : QPalette::Highlight));
  painter->drawRoundedRect(
      QRectF(QStyle::visualRect(option.direction, option.rect, bar)), 1.5, 1.5);
}

auto EMailMailboxDelegate::paint_marks(QPainter* painter,
                                       const QStyleOptionViewItem& option,
                                       const QModelIndex& index, int right,
                                       int center_y) const -> int {
  const auto selected = (option.state & QStyle::State_Selected) != 0;
  QList<QIcon> marks;
  if (index.data(Model::kFlaggedRole).toBool()) {
    marks << icon(u":/icons/flag.png"_s);
  }
  if (index.data(Model::kInTabRole).toBool()) {
    marks << icon(u":/icons/email-open.png"_s);
  } else if (index.data(Model::kAnsweredRole).toBool()) {
    marks << icon(u":/icons/reply.png"_s);
  }
  if (const auto glyph = protection_icon(index); !glyph.isNull()) {
    marks << glyph;
  }
  if (index.data(Model::kAttachmentRole).toBool()) {
    marks << icon(u":/icons/attachment.png"_s);
  }

  const auto mode = selected ? QIcon::Selected : QIcon::Normal;
  int x = right;
  for (auto it = marks.crbegin(); it != marks.crend(); ++it) {
    x -= kGlyph;
    // Placed left to right, then mirrored for a right-to-left layout; the
    // glyphs themselves are not.
    it->paint(
        painter,
        QStyle::visualRect(option.direction, option.rect,
                           QRect(x, center_y - (kGlyph / 2), kGlyph, kGlyph)),
        Qt::AlignCenter, mode);
    x -= kGlyphGap;
  }
  return x;
}

void EMailMailboxDelegate::paint_two_line(QPainter* painter,
                                          const QStyleOptionViewItem& option,
                                          const QModelIndex& index) const {
  auto style_option = option;
  QStyledItemDelegate::initStyleOption(&style_option, index);
  style_option.text.clear();
  style_option.icon = QIcon();
  auto* style = style_option.widget != nullptr ? style_option.widget->style()
                                               : QApplication::style();
  style->drawControl(QStyle::CE_ItemViewItem, &style_option, painter,
                     style_option.widget);

  const auto selected = (option.state & QStyle::State_Selected) != 0;
  const auto unread = index.data(Model::kUnreadRole).toBool();
  auto text = option.palette.color(selected ? QPalette::HighlightedText
                                            : QPalette::Text);
  auto muted = selected ? text : EMailToneColor(owner_, EMailTone::kMUTED);
  if (index.data(Model::kDimmedRole).toBool()) {
    text.setAlpha(130);
    muted.setAlpha(130);
  }

  // Laid out left to right, then mirrored for a right-to-left layout.
  const auto direction = option.direction;
  const auto& whole = option.rect;
  const auto visual = [direction, &whole](const QRect& rect) {
    return QStyle::visualRect(direction, whole, rect);
  };
  const auto rect = whole.adjusted(6, kRowPadding, -8, -kRowPadding);
  const QFont plain_font = option.font;
  auto name_font = plain_font;
  name_font.setBold(unread);
  const QFontMetrics plain(plain_font);
  const QFontMetrics named(name_font);
  const int line = plain.height();
  const QRect first(rect.left() + 12, rect.top(), rect.width() - 12, line);
  const QRect second(first.left(), first.bottom() + 1 + kLineGap, first.width(),
                     line);
  const auto align = [direction](Qt::Alignment horizontal) {
    return QStyle::visualAlignment(direction, horizontal | Qt::AlignVCenter);
  };

  painter->save();
  painter->setRenderHint(QPainter::Antialiasing);
  paint_new_bar(painter, option, index);
  if (unread) {
    const auto dot = visual(QRect(rect.left(), first.center().y() - 3, 7, 7));
    painter->setPen(Qt::NoPen);
    painter->setBrush(option.palette.color(selected ? QPalette::HighlightedText
                                                    : QPalette::Highlight));
    painter->drawEllipse(QRectF(dot).adjusted(0.5, 0.5, -0.5, -0.5));
  }

  // Who and when.
  auto when = Column(index, Model::kDATE);
  if (show_folder_) {
    const auto folder = Column(index, Model::kFOLDER);
    if (!folder.isEmpty()) when = u"%1  ·  %2"_s.arg(folder, when);
  }
  const int when_width = qMin(EMailTextExtent(plain_font, when), first.width() / 2);
  painter->setFont(plain_font);
  painter->setPen(muted);
  painter->drawText(visual(QRect(first.right() - when_width + 1, first.top(),
                                 when_width, line)),
                    static_cast<int>(align(Qt::AlignRight)),
                    plain.elidedText(when, Qt::ElideLeft, when_width));

  const QRect name_rect(first.left(), first.top(),
                        first.width() - when_width - 8, line);
  painter->setFont(name_font);
  painter->setPen(text);
  painter->drawText(visual(name_rect), static_cast<int>(align(Qt::AlignLeft)),
                    named.elidedText(Column(index, Model::kCORRESPONDENT),
                                     Qt::ElideRight, name_rect.width()));

  // What about, and its marks.
  const int marks_left = paint_marks(painter, option, index, second.right() + 1,
                                     second.center().y());
  const QRect subject_rect(second.left(), second.top(),
                           qMax(0, marks_left - second.left() - 4), line);
  painter->setFont(plain_font);
  painter->setPen(unread ? text : muted);
  painter->drawText(visual(subject_rect),
                    static_cast<int>(align(Qt::AlignLeft)),
                    plain.elidedText(Column(index, Model::kSUBJECT),
                                     Qt::ElideRight, subject_rect.width()));
  painter->restore();
}

auto EMailMailboxDelegate::helpEvent(QHelpEvent* event, QAbstractItemView* view,
                                     const QStyleOptionViewItem& option,
                                     const QModelIndex& index) -> bool {
  if (event == nullptr || event->type() != QEvent::ToolTip ||
      !index.isValid() || view == nullptr) {
    return QStyledItemDelegate::helpEvent(event, view, option, index);
  }
  // Senders and subjects come from the server: shown as they are, never
  // taken for HTML.
  if (!two_line_) {
    const auto tip = EMailPlainTip(index.data(Qt::ToolTipRole).toString());
    QToolTip::showText(event->globalPos(), tip, view->viewport(),
                       view->visualRect(index));
    event->setAccepted(!tip.isEmpty());
    return true;
  }
  // Everything the table's columns would say, in one tooltip.
  QStringList lines;
  for (const int column :
       {static_cast<int>(Model::kCORRESPONDENT),
        static_cast<int>(Model::kSUBJECT), static_cast<int>(Model::kDATE),
        static_cast<int>(Model::kFOLDER), static_cast<int>(Model::kPROTECTION),
        static_cast<int>(Model::kSTATUS),
        static_cast<int>(Model::kATTACHMENT)}) {
    if (column == Model::kFOLDER && !show_folder_) continue;
    const auto tip = ColumnTip(index, column);
    if (!tip.isEmpty()) lines << tip;
  }
  QToolTip::showText(event->globalPos(), EMailPlainTip(lines.join(u"\n"_s)),
                     view->viewport(), view->visualRect(index));
  return true;
}
