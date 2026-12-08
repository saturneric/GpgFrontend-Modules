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

#include "PGPInspectDialog.h"

#include <GFModule.h>
#include <GFModuleTheme.h>
#include <GFSDKPgp.h>
#include <GFSDKUI.h>

#include <QAction>
#include <QApplication>
#include <QClipboard>
#include <QFontDatabase>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QIcon>
#include <QLabel>
#include <QLineEdit>
#include <QPainter>
#include <QPlainTextEdit>
#include <QScreen>
#include <QSignalBlocker>
#include <QSplitter>
#include <QStyle>
#include <QStyledItemDelegate>
#include <QTabWidget>
#include <QTreeWidget>
#include <QTreeWidgetItemIterator>
#include <QVBoxLayout>
#include <algorithm>
#include <array>
#include <functional>

#include "GFModuleTr.h"
#include "PGPPacketNames.h"

using namespace Qt::StringLiterals;

namespace {

/// Which column holds what. Packet rows use the first only; a field row puts
/// its label there and its value beside it.
constexpr int kLabelColumn = 0;
constexpr int kValueColumn = 1;
/// The structure tree's third column: a packet's size on the wire.
constexpr int kSizeColumn = 2;

/// Which tab holds what.
constexpr int kOverviewTab = 0;
constexpr int kSubpacketsTab = 1;
constexpr int kMaterialTab = 2;
constexpr int kHexTab = 3;

/// Where a structure row keeps what it stands for. The document is owned by
/// the dialog and never changes after rendering, so the address is stable.
constexpr int kPacketRole = Qt::UserRole + 2;
constexpr int kBlockRole = Qt::UserRole + 3;
/// A packet row's dotted position, e.g. "2.1".
constexpr int kIndexRole = Qt::UserRole + 4;
/// A field row's value as the decoder spelled it, which is what is copied.
constexpr int kRawValueRole = Qt::UserRole + 5;

/// The air a structure row gets, as the Host's key and file lists give
/// theirs, and the least height it takes.
constexpr int kStructureRowPadding = 8;
constexpr int kStructureRowHeight = 26;
/// The air between field rows, which run to several lines each.
constexpr int kFieldRowPadding = 6;
constexpr int kNoticeIconSize = 16;

/**
 * @brief Pads rows the way the Host's lists are padded.
 *
 * Top-aligned cells, the field rows whose name and value run to different
 * numbers of lines, would sit on the row's upper edge with all the padding
 * below; their text is moved down by half of it, while the row's background,
 * selection and focus frame still cover the whole row. Each is drawn once:
 * a second, translucent selection or hover over the lower part of the row
 * would show as a darker band.
 */
class PaddedRows : public QStyledItemDelegate {
 public:
  PaddedRows(int padding, int minimum_height, QObject* parent)
      : QStyledItemDelegate(parent),
        padding_(padding),
        minimum_height_(minimum_height) {}

  [[nodiscard]] auto sizeHint(const QStyleOptionViewItem& option,
                              const QModelIndex& index) const
      -> QSize override {
    auto size = QStyledItemDelegate::sizeHint(option, index);
    size.setHeight(std::max(size.height() + padding_, minimum_height_));
    return size;
  }

  void paint(QPainter* painter, const QStyleOptionViewItem& option,
             const QModelIndex& index) const override {
    QStyleOptionViewItem opt(option);
    initStyleOption(&opt, index);
    if ((opt.displayAlignment & Qt::AlignTop) == 0) {
      QStyledItemDelegate::paint(painter, option, index);
      return;
    }
    const auto* style =
        opt.widget != nullptr ? opt.widget->style() : QApplication::style();

    // The cell without its text, over the whole row.
    auto frame = opt;
    frame.text.clear();
    style->drawControl(QStyle::CE_ItemViewItem, &frame, painter, opt.widget);

    // Then the text alone, lower down, in the colour the selection gives it.
    auto text = opt;
    text.rect.adjust(0, padding_ / 2, 0, 0);
    text.icon = QIcon();
    text.backgroundBrush = Qt::NoBrush;
    text.features &= ~QStyleOptionViewItem::Alternate;
    if ((opt.state & QStyle::State_Selected) != 0) {
      for (const auto group :
           {QPalette::Active, QPalette::Inactive, QPalette::Disabled}) {
        text.palette.setBrush(
            group, QPalette::Text,
            opt.palette.brush(group, QPalette::HighlightedText));
      }
    }
    text.state &= ~(QStyle::State_Selected | QStyle::State_MouseOver |
                    QStyle::State_HasFocus);
    style->drawControl(QStyle::CE_ItemViewItem, &text, painter, opt.widget);
  }

 private:
  int padding_;
  int minimum_height_;
};

auto ThemeBrush(int role) -> QBrush {
  return QBrush(gf::ui::ThemeColor(nullptr, role));
}

auto MakeFieldTree(QWidget* parent) -> QTreeWidget* {
  auto* tree = new QTreeWidget(parent);
  tree->setColumnCount(2);
  tree->setHeaderLabels({GTrC::tr("Field"), GTrC::tr("Value")});
  tree->header()->setSectionResizeMode(kLabelColumn,
                                       QHeaderView::ResizeToContents);
  tree->header()->setSectionResizeMode(kValueColumn, QHeaderView::Stretch);
  // Key material comes as lines of hex, so rows take their own height.
  tree->setUniformRowHeights(false);
  tree->setItemDelegate(new PaddedRows(kFieldRowPadding, 0, tree));
  tree->setSelectionMode(QAbstractItemView::ExtendedSelection);

  // A value is there to be taken: a fingerprint to compare, a salt to look
  // up. Copied as the decoder spelled it, whatever grouping it is shown in.
  auto* copy = new QAction(GTrC::tr("Copy Value"), tree);
  copy->setShortcut(QKeySequence::Copy);
  copy->setShortcutContext(Qt::WidgetWithChildrenShortcut);
  copy->setEnabled(false);
  tree->addAction(copy);
  tree->setContextMenuPolicy(Qt::ActionsContextMenu);
  const auto selected_values = [tree]() {
    QStringList values;
    for (QTreeWidgetItemIterator it(tree, QTreeWidgetItemIterator::Selected);
         *it != nullptr; ++it) {
      const auto value = (*it)->data(kValueColumn, kRawValueRole).toString();
      if (!value.isEmpty()) values << value;
    }
    return values;
  };
  QObject::connect(copy, &QAction::triggered, tree, [selected_values]() {
    const auto values = selected_values();
    if (!values.isEmpty()) {
      QApplication::clipboard()->setText(values.join('\n'));
    }
  });
  QObject::connect(tree, &QTreeWidget::itemSelectionChanged, copy,
                   [copy, selected_values]() {
                     copy->setEnabled(!selected_values().isEmpty());
                   });
  return tree;
}

void FlattenFields(const QList<PGPInspectField>& fields, QStringList& out) {
  for (const auto& field : fields) {
    out << field.label << field.value << field.detail;
    FlattenFields(field.children, out);
  }
}

/// Label / value rows, groups nesting their children. A row that matches
/// @p needle is set in bold. A @p problem row is set in the warning colour,
/// so what went wrong stands out from what was read.
void AddFieldRows(QTreeWidgetItem* parent, const QList<PGPInspectField>& fields,
                  const QString& needle, bool problem = false) {
  for (const auto& field : fields) {
    auto* row = new QTreeWidgetItem(parent);
    // How the value is encoded and how long it is goes under its name, so
    // the value column holds the material alone.
    row->setText(kLabelColumn, field.detail.isEmpty()
                                   ? field.label
                                   : field.label + '\n' + field.detail);
    const auto shown = PGPInspectDisplayValue(field.value);
    row->setText(kValueColumn, shown);
    row->setData(kValueColumn, kRawValueRole, field.value);
    row->setToolTip(kValueColumn, PGPInspectPlainToolTip(shown));
    if (problem) {
      row->setForeground(kLabelColumn, ThemeBrush(GF_UI_COLOR_WARNING));
      row->setForeground(kValueColumn, ThemeBrush(GF_UI_COLOR_WARNING));
    } else {
      row->setForeground(kLabelColumn, ThemeBrush(GF_UI_COLOR_MUTED_TEXT));
    }
    // Name and value start on the same line, whichever runs to more lines.
    row->setTextAlignment(kLabelColumn, Qt::AlignLeft | Qt::AlignTop);
    row->setTextAlignment(kValueColumn, Qt::AlignLeft | Qt::AlignTop);
    // Hex lines up in columns only in a fixed-width font.
    auto value_font = PGPInspectIsHexValue(shown)
                          ? QFontDatabase::systemFont(QFontDatabase::FixedFont)
                          : row->font(kValueColumn);
    if (!needle.isEmpty() && (PGPInspectMatches(field.label, needle) ||
                              PGPInspectMatches(field.value, needle) ||
                              PGPInspectMatches(field.detail, needle))) {
      auto label_font = row->font(kLabelColumn);
      label_font.setBold(true);
      row->setFont(kLabelColumn, label_font);
      value_font.setBold(true);
    }
    row->setFont(kValueColumn, value_font);
    AddFieldRows(row, field.children, needle, problem);
  }
}

/// The material tab is named for what the selected packet holds.
auto MaterialTabTitle(int tag) -> QString {
  switch (tag) {
    case 2:
      return GTrC::tr("Signature Material");
    case 1:
    case 3:
      return GTrC::tr("Session Key Material");
    default:
      return GTrC::tr("Key Material");
  }
}

auto HumanSize(qint64 bytes) -> QString {
  // A pure helper: it writes into the caller's buffer rather than allocating,
  // so there is no context and nothing to free. 64 bytes is far more than any
  // formatted size needs.
  std::array<char, 64> text{};
  const auto written = GFUIHumanSize(bytes, text.data(), text.size());
  return written < 0 ? QString() : QString::fromUtf8(text.data(), written);
}

/// Mark a structure row as having a problem: the colour for the eye, and
/// the parser's own words as its tooltip and accessible description, so the
/// warning does not rest on colour alone.
void FlagRow(QTreeWidgetItem* item, int role, const QStringList& reasons) {
  QStringList text;
  for (const auto& reason : reasons) {
    if (!reason.isEmpty()) text << reason;
  }
  item->setForeground(kLabelColumn, ThemeBrush(role));
  item->setToolTip(kLabelColumn, PGPInspectPlainToolTip(text.join('\n')));
  item->setData(kLabelColumn, Qt::AccessibleDescriptionRole, text.join(' '));
}

/// A block's own facts: its armor envelope, or its signed text.
auto BlockFacts(const PGPInspectBlock& block) -> QList<PGPInspectField> {
  QList<PGPInspectField> facts;
  if (block.has_armor) {
    facts.push_back({GTrC::tr("Armor Type"), block.armor.block_type, {}});
    facts.push_back(
        {GTrC::tr("CRC24"), PGPInspectChecksumText(block.armor.crc24), {}});
    facts += block.armor.headers;
  }
  if (block.has_cleartext) {
    facts.push_back(
        {GTrC::tr("Signed Text"), HumanSize(block.cleartext_text_size), {}});
    facts += block.cleartext_headers;
  }
  return facts;
}

/// What is wrong with a block, as rows above its facts.
auto BlockProblems(const PGPInspectBlock& block) -> QList<PGPInspectField> {
  QList<PGPInspectField> problems;
  if (block.has_armor && block.armor.crc24 == "mismatch"_L1) {
    problems.push_back(
        {GTrC::tr("Problem"),
         GTrC::tr("The armor checksum does not match its contents."),
         {}});
  }
  if (!block.error.isEmpty()) {
    problems.push_back({GTrC::tr("Problem"), block.error, {}});
  }
  return problems;
}

}  // namespace

auto PGPInspectCurrentTabBytes() -> QByteArray {
  auto* content = GFEditorTakeCurrentContent(GFModuleSdkContext());
  if (content == nullptr) return {};

  const auto* data =
      static_cast<const char*>(GFBufferData(GFModuleSdkContext(), content));
  const auto size =
      static_cast<qsizetype>(GFBufferSize(GFModuleSdkContext(), content));
  auto bytes = QByteArray(data == nullptr ? "" : data, size);
  GFBufferRelease(GFModuleSdkContext(), content);
  return bytes;
}

auto PGPInspectBytes(const QByteArray& data) -> PGPInspectDocument {
  PGPInspectDocument document;
  if (data.isEmpty()) return document;

  auto* buffer = GFBufferNewFromBytes(GFModuleSdkContext(), data.constData(),
                                      static_cast<size_t>(data.size()));
  if (buffer == nullptr) return document;

  GFBufferRef json = nullptr;
  const auto status = GFPgpInspectData(GFModuleSdkContext(), buffer, &json);
  GFBufferRelease(GFModuleSdkContext(), buffer);

  if (status != 0 || json == nullptr) return document;

  auto* ctx = GFModuleSdkContext();
  const auto* text = static_cast<const char*>(GFBufferData(ctx, json));
  const auto size = static_cast<qsizetype>(GFBufferSize(ctx, json));
  auto parsed =
      ParsePGPInspectDocument(QByteArray(text == nullptr ? "" : text, size));
  GFBufferRelease(ctx, json);
  return parsed;
}

PGPInspectDialog::PGPInspectDialog(PGPInspectInput input, QWidget* parent)
    : QDialog(parent) {
  setWindowTitle(GTrC::tr("OpenPGP Structure"));
  setAttribute(Qt::WA_DeleteOnClose);
  create_widgets();
  SetInput(std::move(input));
  fit_to_content();
}

void PGPInspectDialog::SetInput(PGPInspectInput input) {
  // The rows point into the document they were built from: gone before it
  // is replaced. A search for the last input means nothing for this one.
  tree_->clear();
  {
    const QSignalBlocker blocker(search_);
    search_->clear();
  }
  document_ = std::move(input.document);
  size_ = input.size;
  source_ = std::move(input.source);
  // The probe that enabled the menu entry only parsed; reading the packets
  // is this window's cost.
  PGPInspectDecode(document_);
  render_document();
}

void PGPInspectDialog::create_widgets() {
  search_ = new QLineEdit(this);
  search_->setClearButtonEnabled(true);
  search_->setPlaceholderText(GTrC::tr("Search packets, fields and values"));
  search_->addAction(QIcon(u":/icons/search.png"_s),
                     QLineEdit::LeadingPosition);
  connect(search_, &QLineEdit::textChanged, this,
          &PGPInspectDialog::slot_filter_changed);

  tree_ = new QTreeWidget(this);
  tree_->setColumnCount(3);
  // A packet's name and a few words about it; the tabs hold the rest.
  tree_->setHeaderHidden(true);
  // Widths are set by layout_columns, from the packet labels and the pane's
  // width.
  tree_->header()->setSectionResizeMode(QHeaderView::Fixed);
  tree_->header()->setStretchLastSection(false);
  // Lets the summary collapse entirely before anything else is cut.
  tree_->header()->setMinimumSectionSize(0);
  tree_->setUniformRowHeights(true);
  tree_->setItemDelegate(
      new PaddedRows(kStructureRowPadding, kStructureRowHeight, tree_));
  connect(tree_, &QTreeWidget::currentItemChanged, this,
          &PGPInspectDialog::slot_selection_changed);
  tree_->viewport()->installEventFilter(this);

  overview_ = MakeFieldTree(this);
  subpackets_ = MakeFieldTree(this);
  material_ = MakeFieldTree(this);
  // One line on what format the material is in, above it and quieter than
  // it. Selectable, so it can be copied like the rest of the text here.
  material_summary_ = new QLabel(this);
  material_summary_->setWordWrap(true);
  material_summary_->setTextInteractionFlags(Qt::TextSelectableByMouse |
                                             Qt::TextSelectableByKeyboard);
  material_summary_->setAccessibleName(GTrC::tr("Material format"));
  {
    auto palette = material_summary_->palette();
    palette.setColor(QPalette::WindowText,
                     ThemeBrush(GF_UI_COLOR_MUTED_TEXT).color());
    material_summary_->setPalette(palette);
  }
  auto* material_page = new QWidget(this);
  // Indented as the rows below it are, clear of the tab's frame.
  material_summary_->setContentsMargins(6, 4, 6, 4);
  auto* material_layout = new QVBoxLayout(material_page);
  material_layout->setContentsMargins(0, 0, 0, 0);
  material_layout->addWidget(material_summary_);
  material_layout->addWidget(material_, 1);

  hex_ = new QPlainTextEdit(this);
  hex_->setReadOnly(true);
  hex_->setLineWrapMode(QPlainTextEdit::NoWrap);
  hex_->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));

  tabs_ = new QTabWidget(this);
  tabs_->addTab(overview_, GTrC::tr("Overview"));
  tabs_->addTab(subpackets_, GTrC::tr("Subpackets"));
  tabs_->addTab(material_page, GTrC::tr("Key Material"));
  tabs_->addTab(hex_, GTrC::tr("Hex"));
  connect(tabs_, &QTabWidget::currentChanged, this,
          &PGPInspectDialog::slot_tab_chosen);

  splitter_ = new QSplitter(Qt::Horizontal, this);
  splitter_->addWidget(tree_);
  splitter_->addWidget(tabs_);
  // The panes open as wide as their content, see fit_to_content; as the
  // window grows, the tabs, the hex dump above all, take most of it.
  splitter_->setStretchFactor(0, 1);
  splitter_->setStretchFactor(1, 3);
  splitter_->setChildrenCollapsible(false);

  summary_label_ = new QLabel(this);
  summary_label_->setWordWrap(true);

  // What went wrong reading the input: a small icon and the parser's words,
  // with no frame, as the key details show their notices.
  notice_ = new QWidget(this);
  auto* notice_layout = new QHBoxLayout(notice_);
  notice_layout->setContentsMargins(0, 0, 0, 0);
  notice_layout->setSpacing(6);
  auto* notice_icon = new QLabel(notice_);
  notice_icon->setFixedSize(kNoticeIconSize, kNoticeIconSize);
  notice_icon->setPixmap(QIcon(u":/icons/warning.png"_s)
                             .pixmap(QSize(kNoticeIconSize, kNoticeIconSize)));
  notice_text_ = new QLabel(notice_);
  notice_text_->setWordWrap(true);
  notice_text_->setTextFormat(Qt::PlainText);
  notice_text_->setTextInteractionFlags(Qt::TextSelectableByMouse |
                                        Qt::TextSelectableByKeyboard);
  gf::ui::SetLabelColor(notice_text_, gf::ui::WarningColor(this));
  notice_layout->addWidget(notice_icon, 0, Qt::AlignTop);
  notice_layout->addWidget(notice_text_, 1);
  notice_->hide();

  auto* layout = new QVBoxLayout();
  layout->addWidget(search_);
  layout->addWidget(splitter_, 1);
  layout->addWidget(summary_label_);
  layout->addWidget(notice_);
  setLayout(layout);
}

void PGPInspectDialog::render_document() {
  tree_->clear();
  flagged_rows_ = 0;

  summary_label_->setVisible(document_.valid);
  if (!document_.valid) {
    show_notice({document_.parse_error.isEmpty()
                     ? GTrC::tr("The current tab holds no OpenPGP data.")
                     : document_.parse_error});
    show_tabs(false, false, false);
    return;
  }

  int block_index = 1;
  for (const auto& block : document_.blocks) {
    auto* item = new QTreeWidgetItem(tree_);
    item->setText(kLabelColumn, PGPInspectBlockSummary(block, block_index++));
    item->setData(kLabelColumn, kBlockRole,
                  QVariant::fromValue(reinterpret_cast<quintptr>(&block)));

    QStringList search{item->text(kLabelColumn)};
    FlattenFields(BlockProblems(block), search);
    FlattenFields(BlockFacts(block), search);
    item->setData(kLabelColumn, kPGPInspectSearchRole, search.join('\n'));

    QStringList reasons;
    for (const auto& problem : BlockProblems(block)) reasons << problem.value;
    if (block.has_armor && block.armor.crc24 == "mismatch"_L1) {
      FlagRow(item, GF_UI_COLOR_DANGER, reasons);
      ++flagged_rows_;
    } else if (!reasons.isEmpty()) {
      FlagRow(item, GF_UI_COLOR_WARNING, reasons);
      ++flagged_rows_;
    } else {
      item->setToolTip(kLabelColumn,
                       PGPInspectPlainToolTip(item->text(kLabelColumn)));
    }

    // A block's line runs across all three columns, so its length never
    // pushes the packets' summaries out of view.
    item->setFirstColumnSpanned(true);
    add_packets(item, block.packets, {});
  }

  tree_->expandAll();
  measure_columns();

  // The count goes through a local: a function call inside a translate()
  // %n argument makes lupdate silently skip EVERY string in the file.
  const int packet_count = document_.PacketCount();
  const auto summary =
      GTrC::tr("%1, %2, %n packet(s)", nullptr, packet_count)
          .arg(PGPInspectFormatText(document_.format), HumanSize(size_));
  // A file is named, so it is clear which one this is; the current tab is
  // the one the reader is looking at.
  summary_label_->setText(source_.isEmpty() ? summary
                                            : source_ + u" · "_s + summary);
  // The marks in the list carry the reasons; this line makes sure they are
  // not missed, and does not rest on colour alone.
  auto problems = document_.errors;
  const int flagged = flagged_rows_;
  if (flagged > 0) {
    problems << GTrC::tr(
        "%n row(s) in the list have a problem. Select one to see what is "
        "wrong.",
        nullptr, flagged);
  }
  show_notice(problems);

  // Open on the first packet, so the tabs are never blank.
  auto* first = tree_->topLevelItem(0);
  if (first != nullptr && first->childCount() > 0) first = first->child(0);
  tree_->setCurrentItem(first);
  if (first == nullptr) show_tabs(false, false, false);
}

void PGPInspectDialog::show_notice(const QStringList& problems) {
  QStringList lines;
  for (const auto& problem : problems) {
    if (!problem.isEmpty()) lines << problem;
  }
  notice_text_->setText(lines.join('\n'));
  notice_->setVisible(!lines.isEmpty());
}

void PGPInspectDialog::measure_columns() {
  // The name column needs the longest "#index  Type" at its depth; the size
  // column its longest size. Measured once, laid out on every resize.
  const auto metrics = tree_->fontMetrics();
  const auto padding = (2 * tree_->style()->pixelMetric(
                                QStyle::PM_FocusFrameHMargin, nullptr, tree_)) +
                       (metrics.averageCharWidth() * 2);
  label_width_ = 0;
  index_width_ = 0;
  headline_width_ = 0;
  size_width_ = 0;
  for (QTreeWidgetItemIterator it(tree_); *it != nullptr; ++it) {
    if (!(*it)->data(kLabelColumn, kPacketRole).isValid()) continue;
    int depth = 0;
    for (auto* up = (*it)->parent(); up != nullptr; up = up->parent()) ++depth;
    const auto indent = tree_->indentation() * (depth + 1);
    label_width_ =
        std::max(label_width_,
                 indent + metrics.horizontalAdvance((*it)->text(kLabelColumn)) +
                     padding);
    // The index alone is what may never be cut: "#1…" could be #10 or #15.
    const auto index = (*it)->data(kLabelColumn, kIndexRole).toString();
    index_width_ = std::max(
        index_width_,
        indent + metrics.horizontalAdvance("#"_L1 + index + "…"_L1) + padding);
    headline_width_ = std::max(
        headline_width_,
        metrics.horizontalAdvance((*it)->text(kValueColumn)) + padding);
    size_width_ =
        std::max(size_width_,
                 metrics.horizontalAdvance((*it)->text(kSizeColumn)) + padding);
  }
  layout_columns();
}

void PGPInspectDialog::layout_columns() {
  if (label_width_ <= 0) return;
  // Laid out here rather than by the header's stretch logic, which keeps a
  // minimum for the stretched column and would push the size out of view
  // first. In a narrow pane the summary goes first, then the name; the size
  // stays visible.
  const auto viewport = tree_->viewport()->width();
  const auto label =
      std::clamp(viewport - size_width_, std::min(index_width_, label_width_),
                 label_width_);
  tree_->setColumnWidth(kLabelColumn, label);
  tree_->setColumnWidth(kValueColumn,
                        std::max(0, viewport - label - size_width_));
  tree_->setColumnWidth(kSizeColumn, size_width_);
}

void PGPInspectDialog::fit_to_content() {
  // The tree wants its labels and sizes in full and the headlines up to a
  // point: one long headline should not widen the whole window.
  const auto scroll_bar =
      style()->pixelMetric(QStyle::PM_ScrollBarExtent, nullptr, this);
  constexpr int kHeadlineChars = 32;
  const auto headline =
      std::min(headline_width_,
               tree_->fontMetrics().averageCharWidth() * kHeadlineChars);
  const auto tree_width = label_width_ + headline + size_width_ +
                          (2 * tree_->frameWidth()) + scroll_bar;

  // The tabs want the widest hex dump line of any packet, which is the
  // widest thing they show.
  int hex_chars = 0;
  const std::function<void(const QList<PGPInspectPacket>&)> walk =
      [&](const QList<PGPInspectPacket>& packets) {
        for (const auto& packet : packets) {
          hex_chars =
              std::max(hex_chars, PGPHexDumpLineWidth(packet.decoded.spans));
          walk(packet.children);
        }
      };
  for (const auto& block : document_.blocks) walk(block.packets);
  const auto hex_text =
      hex_->fontMetrics().horizontalAdvance(QString(hex_chars, '0'));
  const auto tabs_width =
      hex_text + static_cast<int>(2 * hex_->document()->documentMargin()) +
      (2 * hex_->frameWidth()) + scroll_bar +
      (2 * style()->pixelMetric(QStyle::PM_DefaultFrameWidth, nullptr, tabs_));

  const auto margins = layout()->contentsMargins();
  auto wanted = QSize(tree_width + splitter_->handleWidth() + tabs_width +
                          margins.left() + margins.right(),
                      660);
  // No narrower than the widgets allow, nor wider than most of the screen.
  wanted = wanted.expandedTo(minimumSizeHint());
  if (const auto* scr = screen(); scr != nullptr) {
    const auto available = scr->availableGeometry().size() * 9 / 10;
    wanted = wanted.boundedTo(available);
  }
  resize(wanted);
  splitter_->setSizes({tree_width, wanted.width() - tree_width});
}

auto PGPInspectDialog::eventFilter(QObject* watched, QEvent* event) -> bool {
  if (watched == tree_->viewport() && event->type() == QEvent::Resize) {
    layout_columns();
  }
  return QDialog::eventFilter(watched, event);
}

void PGPInspectDialog::add_packets(QTreeWidgetItem* parent,
                                   const QList<PGPInspectPacket>& packets,
                                   const QString& parent_index) {
  int position = 1;
  for (const auto& packet : packets) {
    const auto index = PGPInspectPacketIndex(parent_index, position++);
    auto* item = new QTreeWidgetItem(parent);
    item->setText(kLabelColumn, PGPInspectPacketSummary(packet, index));
    item->setToolTip(kLabelColumn,
                     PGPInspectPlainToolTip(item->text(kLabelColumn)));
    item->setData(kLabelColumn, kIndexRole, index);
    item->setText(kValueColumn, packet.decoded.headline);
    item->setToolTip(kValueColumn,
                     PGPInspectPlainToolTip(packet.decoded.headline));
    item->setText(kSizeColumn, HumanSize(packet.WireLength()));
    item->setTextAlignment(kSizeColumn, Qt::AlignRight | Qt::AlignVCenter);
    item->setForeground(kSizeColumn, ThemeBrush(GF_UI_COLOR_MUTED_TEXT));
    item->setForeground(kValueColumn, ThemeBrush(GF_UI_COLOR_MUTED_TEXT));
    item->setData(kLabelColumn, kPacketRole,
                  QVariant::fromValue(reinterpret_cast<quintptr>(&packet)));

    QStringList search{item->text(kLabelColumn), item->text(kValueColumn),
                       packet.error, packet.decoded.error};
    FlattenFields(packet.decoded.overview, search);
    FlattenFields(packet.decoded.subpackets, search);
    FlattenFields(packet.decoded.material, search);
    search << packet.decoded.material_summary;
    item->setData(kLabelColumn, kPGPInspectSearchRole, search.join('\n'));

    // Flagged only for what the walk or the decoder reported.
    if (packet.Malformed()) {
      FlagRow(item, GF_UI_COLOR_WARNING, {packet.error, packet.decoded.error});
      ++flagged_rows_;
    }

    add_packets(item, packet.children, index);
  }
}

void PGPInspectDialog::slot_selection_changed(QTreeWidgetItem* current) {
  if (current == nullptr) return;
  const auto packet = current->data(kLabelColumn, kPacketRole);
  if (packet.isValid()) {
    show_packet(
        *reinterpret_cast<const PGPInspectPacket*>(packet.value<quintptr>()),
        current->data(kLabelColumn, kIndexRole).toString());
    return;
  }
  const auto block = current->data(kLabelColumn, kBlockRole);
  if (block.isValid()) {
    show_block(
        *reinterpret_cast<const PGPInspectBlock*>(block.value<quintptr>()));
  }
}

void PGPInspectDialog::show_block(const PGPInspectBlock& block) {
  fill_fields(overview_, BlockFacts(block), BlockProblems(block));
  show_tabs(false, false, false);
}

void PGPInspectDialog::show_packet(const PGPInspectPacket& packet,
                                   const QString& index) {
  const auto& decoded = packet.decoded;

  auto overview = decoded.overview;
  QList<PGPInspectField> problems;
  if (!packet.error.isEmpty()) {
    problems.push_back({GTrC::tr("Problem"), packet.error, {}});
  }
  if (!decoded.error.isEmpty()) {
    problems.push_back({GTrC::tr("Problem"), decoded.error, {}});
  }

  // Where the packet sits and how it is framed, which every packet has
  // whatever its body says.
  overview.push_back(
      {GTrC::tr("Framing"),
       {},
       {{GTrC::tr("Position"), "#"_L1 + index, {}},
        {GTrC::tr("Packet Type"),
         QString("%1 (%2)").arg(PGPTagName(packet.tag)).arg(packet.tag),
         {}},
        {GTrC::tr("Offset"),
         QString("0x%1").arg(packet.offset, 4, 16, QChar('0')),
         {}},
        {GTrC::tr("Header"),
         GTrC::tr("%1 format, %2")
             .arg(packet.header_version, HumanSize(packet.header_length)),
         {}},
        {GTrC::tr("Body"),
         GTrC::tr("%1, %2 length")
             .arg(HumanSize(packet.body_length), packet.length_type),
         {}},
        {GTrC::tr("Size"), HumanSize(packet.WireLength()), {}}}});
  fill_fields(overview_, overview, problems);

  fill_fields(subpackets_, decoded.subpackets);
  fill_fields(material_, decoded.material);
  material_summary_->setText(decoded.material_summary);
  material_summary_->setVisible(!decoded.material_summary.isEmpty());
  tabs_->setTabText(kMaterialTab, MaterialTabTitle(packet.tag));

  const auto has_hex = !packet.raw.isEmpty();
  hex_->setPlainText(
      has_hex ? PGPFormatHexDump(packet.raw, decoded.spans, packet.WireLength())
              : QString());

  // A summary alone is worth the tab: it is where an undecoded format says so.
  show_tabs(!decoded.subpackets.isEmpty(),
            !decoded.material.isEmpty() || !decoded.material_summary.isEmpty(),
            has_hex);
}

void PGPInspectDialog::fill_fields(QTreeWidget* tree,
                                   const QList<PGPInspectField>& fields,
                                   const QList<PGPInspectField>& problems) {
  tree->clear();
  AddFieldRows(tree->invisibleRootItem(), problems, search_->text(), true);
  AddFieldRows(tree->invisibleRootItem(), fields, search_->text());
  tree->expandAll();
}

void PGPInspectDialog::show_tabs(bool subpackets, bool material, bool hex) {
  switching_tabs_ = true;
  tabs_->setTabVisible(kSubpacketsTab, subpackets);
  tabs_->setTabVisible(kMaterialTab, material);
  tabs_->setTabVisible(kHexTab, hex);
  tabs_->setCurrentIndex(tabs_->isTabVisible(preferred_tab_) ? preferred_tab_
                                                             : kOverviewTab);
  switching_tabs_ = false;
}

void PGPInspectDialog::slot_tab_chosen(int index) {
  // Hiding the current tab moves the selection too; only the reader's own
  // clicks count as a choice worth keeping.
  if (!switching_tabs_ && index >= 0) preferred_tab_ = index;
}

void PGPInspectDialog::slot_filter_changed(const QString& needle) {
  for (int i = 0; i < tree_->topLevelItemCount(); ++i) {
    PGPInspectFilterItem(tree_->topLevelItem(i), needle, false);
  }
  if (!needle.isEmpty()) tree_->expandAll();

  // The tabs must never describe a row the filter just hid: move to the
  // first packet still shown.
  auto* current = tree_->currentItem();
  if (current == nullptr || current->isHidden()) {
    for (QTreeWidgetItemIterator it(tree_, QTreeWidgetItemIterator::NotHidden);
         *it != nullptr; ++it) {
      if ((*it)->data(kLabelColumn, kPacketRole).isValid()) {
        tree_->setCurrentItem(*it);  // re-renders the tabs
        return;
      }
    }
  }
  // Re-render the tabs so their matching rows are marked.
  slot_selection_changed(tree_->currentItem());
}

auto PGPInspectFilterItem(QTreeWidgetItem* item, const QString& needle,
                          bool ancestor_matched) -> bool {
  if (item == nullptr) return false;

  const auto searchable = item->data(0, kPGPInspectSearchRole).toString();
  const auto matched = PGPInspectMatches(item->text(0), needle) ||
                       PGPInspectMatches(item->text(1), needle) ||
                       PGPInspectMatches(searchable, needle);

  // A matching packet keeps its whole subtree: the reader searched for the
  // packet, so hiding what nests inside it would answer the wrong question.
  auto descendant_matched = false;
  for (int i = 0; i < item->childCount(); ++i) {
    descendant_matched |= PGPInspectFilterItem(item->child(i), needle,
                                               ancestor_matched || matched);
  }

  const auto visible = matched || descendant_matched || ancestor_matched;
  item->setHidden(!visible);
  return visible;
}
