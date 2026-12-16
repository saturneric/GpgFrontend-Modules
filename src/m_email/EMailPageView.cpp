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

#include "EMailPageView.h"

#include <GFSDKGpg.h>
#include <GFSDKGpgList.h>

#include <GFSDKBuffer.hpp>
#include <GFSDKHostCommands.hpp>
#include <QAbstractItemView>
#include <QApplication>
#include <QClipboard>
#include <QCompleter>
#include <QDesktopServices>
#include <QDialogButtonBox>
#include <QDir>
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QFileDialog>
#include <QFileInfo>
#include <QFont>
#include <QFormLayout>
#include <QFrame>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QIcon>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QLocale>
#include <QMenu>
#include <QMessageBox>
#include <QMimeData>
#include <QPainter>
#include <QPlainTextEdit>
#include <QPointer>
#include <QPushButton>
#include <QRadioButton>
#include <QSaveFile>
#include <QSet>
#include <QShortcut>
#include <QStackedWidget>
#include <QStyle>
#include <QTabWidget>
#include <QTemporaryDir>
#include <QTimer>
#include <QToolButton>
#include <QToolTip>
#include <QTreeWidget>
#include <QUrl>
#include <QVBoxLayout>
#include <functional>

#include "EMailAccountStore.h"
#include "EMailBasicGpgOpera.h"
#include "EMailBodyView.h"
#include "EMailCredentialStore.h"
#include "EMailHeaderView.h"
#include "EMailHelper.h"
#include "EMailMailboxTask.h"
#include "EMailMailboxView.h"
#include "EMailMessageCard.h"
#include "EMailModule.h"
#include "EMailSecurityView.h"
#include "EMailSendDialog.h"
#include "EMailStructureView.h"
#include "EMailVerificationPayload.h"
#include "EMailViewLayout.h"
#include "EMailViewStyle.h"
#include "GFModule.h"
#include "GFModuleWidgets.h"

using namespace Qt::StringLiterals;

namespace {

/// The entries of a field that takes several, separated by ";", trimmed.
auto EntriesIn(const QString& text) -> QStringList {
  QStringList out;
  for (const auto& part : text.split(';', Qt::SkipEmptyParts)) {
    const auto trimmed = part.trimmed();
    if (!trimmed.isEmpty()) out.append(trimmed);
  }
  return out;
}

/// The bare addresses of such a field, lower case.
auto AddressesIn(const QString& text) -> QStringList {
  QStringList out;
  for (const auto& entry : EntriesIn(text)) {
    const auto address = AddressOfUid(entry);
    if (!address.isEmpty()) out.append(address);
  }
  return out;
}

/// How far a locked surface moves from the page's own background towards its
/// muted foreground. Enough to read as a different material, not enough to
/// compete with the message sitting on it.
constexpr double kLockedTint = 0.10;
/// The Mailbox strip on a tab that came from there.
constexpr double kOriginTint = 0.12;
constexpr double kLockedFieldTint = 0.05;

/// How long a one-off note stays in the attachment heading before it goes back
/// to describing the list. Long enough to read a short sentence without having
/// gone looking for it, short enough not to become the label.
constexpr int kStatusNoteMs = 4000;

/// How long the splitter has to sit still before its width is written to
/// settings. A drag emits a position per pixel, and each of those would
/// otherwise be a settings write.
constexpr int kPersistDelayMs = 500;

/// The attachment list never gets less than this, however short the window:
/// below it the list is smaller than its own header plus a row.
constexpr int kMinAttachmentHeight = 120;

/// A chevron in the palette's button text colour: the same Expand / Collapse
/// mark as the host's collapsed Status Panel, so the two compact rows read as
/// one pattern. Drawn rather than taken from the style, whose arrows are
/// coloured and differ between platforms.
auto EMailChevronIcon(const QPalette& palette, bool up) -> QIcon {
  constexpr int kSize = 16;
  const qreal dpr = qApp != nullptr ? qApp->devicePixelRatio() : 1.0;
  QPixmap pixmap(QSize(kSize, kSize) * dpr);
  pixmap.setDevicePixelRatio(dpr);
  pixmap.fill(Qt::transparent);

  QPainter painter(&pixmap);
  painter.setRenderHint(QPainter::Antialiasing);
  QPen pen(palette.color(QPalette::ButtonText), 1.6);
  pen.setCapStyle(Qt::RoundCap);
  pen.setJoinStyle(Qt::RoundJoin);
  painter.setPen(pen);

  const qreal mid = kSize / 2.0;
  const qreal half = 4.0;
  const qreal rise = up ? -2.0 : 2.0;
  const std::array<QPointF, 3> points = {QPointF(mid - half, mid - rise),
                                         QPointF(mid, mid + rise),
                                         QPointF(mid + half, mid - rise)};
  painter.drawPolyline(points.data(), static_cast<int>(points.size()));
  painter.end();
  return QIcon(pixmap);
}

/// Names the completer so it can be found again on the line edit it belongs
/// to. Needed because a multi-value completer is not reachable through
/// QLineEdit::completer(): it is driven by hand and only parented to the edit.
constexpr auto kCompleterName = "EMailAddressCompleter";

/// Property holding the option list a completer was built from, so an
/// unchanged keyring rebuilds nothing.
constexpr auto kCompleterOptions = "EMailAddressCompleterOptions";

/**
 * @brief Offers @p options on @p edit as the user types.
 *
 * @param multi the field holds a ';'-separated list, so completion applies to
 *        the entry being typed rather than to the whole line. Without this the
 *        completer matches against "alice@x.org; bo" and never fires again
 *        after the first address.
 *
 * Case-insensitive and matching anywhere in the entry, not just at the start:
 * people remember a correspondent by name or by domain at least as often as by
 * the first letter of their local part.
 */
void InstallAddressCompleter(QLineEdit* edit, const QStringList& options,
                             bool multi) {
  if (edit == nullptr) return;

  // Nothing is rebuilt unless the keyring actually changed. This runs on every
  // focus, and tearing a completer down and building it back identical is both
  // wasted work and a chance to destroy one that is in use.
  const auto fingerprint = options.join('\n');
  if (edit->property(kCompleterOptions) == fingerprint) return;
  edit->setProperty(kCompleterOptions, fingerprint);

  // Two different ownerships have to be undone here, and getting either wrong
  // is a crash rather than a leak.
  //
  // setCompleter(nullptr) DELETES the completer outright when the line edit is
  // its parent, which ours is -- so the old pointer is dangling the instant
  // this returns and must not be touched again.
  if (edit->completer() != nullptr) edit->setCompleter(nullptr);

  // A hand-driven completer was never handed to setCompleter() at all, so the
  // call above knows nothing about it. It is found by name and deleted here.
  if (auto* previous = edit->findChild<QCompleter*>(
          kCompleterName, Qt::FindDirectChildrenOnly)) {
    delete previous;
  }

  if (options.isEmpty()) return;

  auto* completer = new QCompleter(options, edit);
  completer->setObjectName(kCompleterName);
  completer->setCaseSensitivity(Qt::CaseInsensitive);
  completer->setFilterMode(Qt::MatchContains);
  completer->setCompletionMode(QCompleter::PopupCompletion);

  if (!multi) {
    edit->setCompleter(completer);
    return;
  }

  // A multi-value field drives its completer by hand. QCompleter has no notion
  // of a separator, so the prefix is set from the entry under the cursor and
  // the chosen value is written back over just that entry.
  completer->setWidget(edit);

  QObject::connect(edit, &QLineEdit::textEdited, completer,
                   [edit, completer](const QString& text) {
                     const auto start = text.lastIndexOf(';') + 1;
                     const auto entry = text.mid(start).trimmed();
                     if (entry.isEmpty()) {
                       completer->popup()->hide();
                       return;
                     }
                     completer->setCompletionPrefix(entry);
                     if (completer->completionCount() == 0) {
                       completer->popup()->hide();
                       return;
                     }
                     completer->complete();
                   });

  QObject::connect(completer,
                   QOverload<const QString&>::of(&QCompleter::activated), edit,
                   [edit](const QString& chosen) {
                     const auto text = edit->text();
                     const auto start = text.lastIndexOf(';') + 1;
                     // The separator and the spacing around it are the field's,
                     // not the entry's, so everything up to and including the
                     // last ';' is kept exactly as the user left it.
                     auto head = text.left(start);
                     if (!head.isEmpty() && !head.endsWith(' ')) head += ' ';
                     edit->setText(head + chosen);
                     // Emitted by hand: setText() is a programmatic change and
                     // does not raise textEdited, which is what the Send state
                     // listens on.
                     emit edit->textChanged(edit->text());
                   });
}

// Shared with the other views in this module; see EMailViewStyle.h.
using gf::ui::Blend;
using gf::ui::MutedColor;
using gf::ui::ThemeColor;
const auto& AccentColor = EMailAccentColor;
using gf::sdk::HumanSize;

// Sized by its full text and drawn with as much of it as fits; see
// GFModuleWidgets.h.
using gf::ui::ElidingToolButton;

constexpr int kColName = 0;
constexpr int kColType = 1;
constexpr int kColSize = 2;
constexpr int kColSigned = 3;

auto GuessMimeType(const QString& path) -> QString {
  static const QMap<QString, QString> kByExtension = {
      {"txt", "text/plain"},
      {"html", "text/html"},
      {"pdf", "application/pdf"},
      {"png", "image/png"},
      {"jpg", "image/jpeg"},
      {"jpeg", "image/jpeg"},
      {"gif", "image/gif"},
      {"zip", "application/zip"},
      {"asc", "application/pgp-keys"},
      {"eml", "message/rfc822"}};
  const auto suffix = QFileInfo(path).suffix().toLower();
  return kByExtension.value(suffix, "application/octet-stream");
}

}  // namespace

namespace {

/// Every message view alive, touched only on the GUI thread. The keyring
/// notice goes to these and to nothing else in the process. A list rather
/// than a set: a QPointer turns null as its object dies, which would change
/// its hash while it sat in a set.
auto LiveViews() -> QList<QPointer<EMailPageView>>& {
  static QList<QPointer<EMailPageView>> views;
  return views;
}

}  // namespace

EMailPageView::EMailPageView(QWidget* parent) : QWidget(parent) {
  LiveViews().removeAll(QPointer<EMailPageView>());
  LiveViews().append(this);

  // The typed interface's notifiers, fed from the signals this view has
  // always emitted internally.
  // Edited: the Mailbox no longer closes it to show the next message.
  connect(this, &EMailPageView::SignalContentModified, this, [this]() {
    ++changes_;
    NotifyModified();
    EMailTabRegistry::Instance()->Keep(this);
  });
  connect(this, &EMailPageView::SignalCryptoOperationsChanged, this,
          [this]() { NotifyOpsChanged(); });
  // Another tab or the send dialog changed what this tab is linked to.
  connect(EMailTabRegistry::Instance(), &EMailTabRegistry::SignalChanged, this,
          [this]() {
            if (!origin_) return;
            auto now = EMailTabRegistry::Instance()->OriginOf(this);
            if (!now) return;
            if (!now->is_draft && origin_->is_draft) {
              draft_saved_at_ = {};
              draft_note_.clear();
            }
            origin_ = std::move(now);
            refresh_origin_bar();
          });

  build_ui();
  // Files can be dropped anywhere on the message to attach them, which is
  // what people try before they look for a button.
  setAcceptDrops(true);
}

void EMailPageView::build_ui() {
  auto* outer = new QVBoxLayout(this);
  outer->setContentsMargins(8, 6, 8, 6);
  outer->setSpacing(6);

  // The message, and nothing else. This view is already mounted inside the
  // host's document tabs, and a second row of tabs under the first reads as two
  // competing sets of destinations rather than as one message. What is KNOWN
  // about the message -- its structure, its signatures, its headers -- is
  // inspection rather than content, so it is reached through a window of its
  // own instead of taking a place beside the message itself.
  // Where the message is in the Mailbox, when it came from there.
  outer->addWidget(build_origin_bar());
  message_surface_ = build_message_surface();
  outer->addWidget(message_surface_, 1);

  persist_timer_ = new QTimer(this);
  persist_timer_->setSingleShot(true);
  persist_timer_->setInterval(kPersistDelayMs);
  connect(persist_timer_, &QTimer::timeout, this,
          &EMailPageView::persist_details_state);

  build_details_dialog();

  // Only within this widget: several of these views can be open at once, and a
  // key pressed in one must not move another.
  auto* details_shortcut =
      new QShortcut(QKeySequence(Qt::ALT | Qt::Key_3), this);
  details_shortcut->setContext(Qt::WidgetWithChildrenShortcut);
  connect(details_shortcut, &QShortcut::activated, this,
          [this]() { open_details(); });

  apply_colors();
}

void EMailPageView::build_details_dialog() {
  // Built with the view rather than on first use. The three inspection views
  // have to exist from the start -- everything that loads or clears a message
  // writes to them -- and a widget that exists without a layout to sit in
  // gets a default geometry and keeps the stale paint that goes with it. Going
  // straight into the tab widget costs one hidden dialog and avoids all of it.
  //
  // Parented to this view, so it closes with the tab it describes and never
  // outlives the message it is describing. Deliberately NOT modal: it says
  // what the message IS, and reading that while scrolling the message is the
  // whole point.
  details_dialog_ = new QDialog(this);
  details_dialog_->setObjectName(u"emailDetailsDialog"_s);
  details_dialog_->setWindowTitle(tr("Message Details"));

  auto* layout = new QVBoxLayout(details_dialog_);
  layout->setContentsMargins(8, 8, 8, 8);
  layout->setSpacing(6);

  // A tab widget is the right shape HERE, where it was the wrong one inside
  // the page: in a window of its own there is no outer row of tabs for it to
  // compete with, and the three are genuinely peers.
  details_tabs_ = new QTabWidget(details_dialog_);
  details_tabs_->setDocumentMode(true);
  layout->addWidget(details_tabs_, 1);

  structure_view_ = new EMailStructureView(details_tabs_);
  security_view_ = new EMailSecurityView(details_tabs_);
  header_view_ = new EMailHeaderView(details_tabs_);

  // Most-asked first. The old order was the order the views happened to be
  // constructed in.
  details_tabs_->addTab(security_view_, tr("Security"));
  details_tabs_->addTab(structure_view_, tr("Structure"));
  details_tabs_->addTab(header_view_, tr("Headers"));

  // The security view can ask for what it used to only describe. Verifying
  // is the host's Verify, in the Operations menu: its answer arrives at
  // ApplyVerificationResult() and repaints everything.
  connect(security_view_, &EMailSecurityView::SignalImportMessageKeysRequested,
          this, &EMailPageView::import_message_keys);

  auto* buttons =
      new QDialogButtonBox(QDialogButtonBox::Close, details_dialog_);
  connect(buttons, &QDialogButtonBox::rejected, details_dialog_,
          &QDialog::reject);
  layout->addWidget(buttons);

  connect(details_tabs_, &QTabWidget::currentChanged, this, [this](int index) {
    auto* page = details_tabs_->widget(index);

    // Focus follows the tab. Without this it stays on whatever was clicked, so
    // the filter box and the trees on the tab just opened are only reachable
    // by tabbing across the whole window first.
    if (page != nullptr) page->setFocus(Qt::OtherFocusReason);

    sync_details();
    schedule_persist();
  });

  connect(details_dialog_, &QDialog::finished, this,
          [this](int) { persist_details_state(); });

  // Restored before the window is ever shown, so it opens where it was left
  // rather than jumping into place afterwards.
  const auto size = EMailClampDetailsSize(
      EMailViewSetting(kEMailDetailsWidthKey, 0).toInt(),
      EMailViewSetting(kEMailDetailsHeightKey, 0).toInt());
  details_dialog_->resize(size.first, size.second);
  details_tabs_->setCurrentIndex(EMailClampDetailsTab(
      EMailViewSetting(kEMailDetailsTabKey, 0).toInt(),
      details_tabs_->count()));
}

void EMailPageView::apply_colors() {
  // The one place any colour in this view is decided. Called at the end of
  // build_ui() and again on every theme change, which is what keeps a single
  // definition from having to exist twice -- and what makes the tab follow a
  // live light/dark switch at all. Nothing here may touch a font: the font
  // scaling done at build time is not idempotent.
  for (auto* caption : captions_) {
    if (caption != nullptr) EMailMakeMuted(caption);
  }

  if (envelope_rule_ != nullptr) EMailPaintRule(envelope_rule_);

  if (locked_banner_ != nullptr) {
    EMailTintBanner(locked_banner_, MutedColor(this), kLockedTint);
  }
  if (origin_bar_ != nullptr) {
    EMailTintBanner(origin_bar_, palette().color(QPalette::Highlight),
                    kOriginTint);
  }
  if (origin_text_ != nullptr) EMailMakeMuted(origin_text_);
  if (locked_notice_ != nullptr) {
    gf::ui::SetLabelColor(locked_notice_, MutedColor(this));
  }
  if (locked_recipients_ != nullptr) {
    gf::ui::SetLabelColor(locked_recipients_, MutedColor(this));
  }
  if (attachment_heading_ != nullptr) {
    gf::ui::SetLabelColor(attachment_heading_, MutedColor(this));
  }
  if (attachment_toggle_ != nullptr) apply_attachment_bar();
  if (unsigned_notice_ != nullptr) {
    gf::ui::SetLabelColor(unsigned_notice_,
                          ThemeColor(this, GF_UI_COLOR_WARNING));
  }

  if (attachment_list_ != nullptr) {
    EMailPaintTreeHeader(attachment_list_);
    EMailRepaintTree(attachment_list_);
  }

  // These decide a colour from state rather than holding a fixed one, so they
  // are asked to decide again rather than being recoloured from here.
  if (security_button_ != nullptr) paint_security_button();
  if (from_edit_ != nullptr) {
    style_as_locked(content_lock() != EMailLockReason::kNONE);
  }
}

void EMailPageView::changeEvent(QEvent* event) {
  QWidget::changeEvent(event);
  if (gf::ui::IsRestyle(event)) apply_colors();
  // Coming back to the window is where a key database switched in the
  // meantime shows: nothing else announces the switch.
  if (event->type() == QEvent::ActivationChange && isActiveWindow() &&
      isVisible()) {
    refresh_from_identity();
  }
}

void EMailPageView::showEvent(QShowEvent* event) {
  QWidget::showEvent(event);
  refresh_from_identity();
  maybe_tick_answer_keys();
}

void EMailPageView::maybe_tick_answer_keys() {
  // On screen and loaded, in whichever order those happen: a new tab can be
  // shown before its message arrives, or the other way round.
  if (answer_keys_ticked_ || !isVisible() || !origin_.has_value() ||
      !origin_->answers) {
    return;
  }
  answer_keys_ticked_ = true;
  // After the show: the key list it ticks belongs to the window, which is
  // still settling which tab is current.
  QTimer::singleShot(0, this, [self = QPointer(this)]() {
    if (self) self->tick_answer_keys();
  });
}

auto EMailPageView::build_message_surface() -> QWidget* {
  auto* page = new QWidget(this);
  auto* layout = new QVBoxLayout(page);
  layout->setContentsMargins(0, 6, 0, 0);
  layout->setSpacing(6);

  auto* form = new QFormLayout();
  form->setLabelAlignment(Qt::AlignRight);
  form->setFormAlignment(Qt::AlignLeft | Qt::AlignTop);
  // Three points of leading ran the rows together into one block of boxes; a
  // wider gutter stops the captions touching the fields they name.
  form->setHorizontalSpacing(10);
  form->setVerticalSpacing(4);
  form->setContentsMargins(0, 0, 0, 0);

  from_edit_ = new QLineEdit(this);
  to_edit_ = new QLineEdit(this);
  cc_edit_ = new QLineEdit(this);
  bcc_edit_ = new QLineEdit(this);
  subject_edit_ = new QLineEdit(this);

  // From is an address the accounts send as: a drop-down offers them, typing
  // still works. Beside it, a warning when that address's signing key cannot
  // be used in the key database in use.
  from_choose_act_ =
      from_edit_->addAction(QIcon(kEMailIconMore), QLineEdit::TrailingPosition);
  from_choose_act_->setToolTip(tr("Choose who this message is from"));
  connect(from_choose_act_, &QAction::triggered, this,
          [this]() { show_identity_menu(); });
  from_warning_act_ = from_edit_->addAction(QIcon(kEMailIconCaveat),
                                            QLineEdit::TrailingPosition);
  from_warning_act_->setVisible(false);
  connect(from_warning_act_, &QAction::triggered, this, [this]() {
    QToolTip::showText(from_edit_->mapToGlobal(QPoint(0, from_edit_->height())),
                       from_warning_act_->toolTip(), from_edit_);
  });
  identity_timer_ = new QTimer(this);
  identity_timer_->setSingleShot(true);
  identity_timer_->setInterval(300);
  connect(identity_timer_, &QTimer::timeout, this,
          [this]() { refresh_from_identity(); });
  connect(from_edit_, &QLineEdit::textChanged, identity_timer_,
          qOverload<>(&QTimer::start));

  // Send follows what is actually in the fields, so the reason it is off is
  // never one edit out of date.
  for (auto* edit :
       {from_edit_, to_edit_, cc_edit_, bcc_edit_, subject_edit_}) {
    connect(edit, &QLineEdit::textChanged, this,
            [this]() { refresh_send_state(); });
  }

  // Rebuilt on entry rather than once at construction: a key imported while
  // this tab was open should be offered the next time an address is typed,
  // and the keyring is already in memory so the rebuild costs nothing.
  for (auto* edit : {from_edit_, to_edit_, cc_edit_, bcc_edit_}) {
    edit->installEventFilter(this);
  }

  // Separator is shown rather than assumed: the old dialog explained it in a
  // tips label the user had to find first.
  const auto multi = tr("Separate several addresses with \";\"");
  // The placeholders on From and To are set with the lock: they promise what
  // Sign and Encrypt fill in, which a locked message does not take.
  to_edit_->setToolTip(multi);
  cc_edit_->setToolTip(multi);
  // Said plainly, because the behaviour is deliberate and would otherwise
  // look like data loss: what is typed here never becomes a header.
  bcc_edit_->setToolTip(
      tr("%1.\n\nBlind recipients are never written into the message: a Bcc "
         "header would tell every recipient who was blind-copied. They are "
         "not saved with the file, and they do not choose encryption keys.\n\n"
         "An encrypted message lists the key ID of every key it was "
         "encrypted to, where every recipient can read it. Encrypting to a "
         "blind recipient's key therefore reveals that they received it.")
          .arg(multi));

  // Captions are quieter than the values beside them, so the eye lands on the
  // addresses rather than on the word "From".
  const auto caption = [this](const QString& text) {
    auto* label = new QLabel(text, this);
    // Quieter AND smaller than the value beside it, which is the convention
    // everywhere else in this module. The colour is not set here:
    // apply_colors() owns every colour in this view, so a theme change repaints
    // these too.
    EMailMakeSecondary(label);
    captions_.append(label);
    return label;
  };

  // The buttons sit on the From row, which holds one address and so has room
  // to spare; To keeps its width for a list.
  auto* from_row = new QWidget(this);
  auto* from_row_layout = new QHBoxLayout(from_row);
  from_row_layout->setContentsMargins(0, 0, 0, 0);
  from_row_layout->setSpacing(6);
  from_row_layout->addWidget(from_edit_, 1);

  // The toggle for the two rows most messages never use, so the common case
  // is four rows rather than six. It only shows and hides: it used to clear
  // the fields as well, which threw away addresses whenever the rows were
  // collapsed by accident.
  cc_bcc_toggle_ = new QToolButton(this);
  cc_bcc_toggle_->setText(tr("Cc/Bcc"));
  cc_bcc_toggle_->setCheckable(true);
  cc_bcc_toggle_->setAutoRaise(true);
  cc_bcc_toggle_->setShortcut(QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_C));
  cc_bcc_toggle_->setToolTip(
      tr("Show carbon copy and blind carbon copy (%1)")
          .arg(cc_bcc_toggle_->shortcut().toString(QKeySequence::NativeText)));
  from_row_layout->addWidget(cc_bcc_toggle_);

  // Bcc is left out on purpose: see its tooltip above.
  select_keys_button_ = new QToolButton(this);
  select_keys_button_->setText(tr("Select Keys"));
  select_keys_button_->setAutoRaise(true);
  select_keys_button_->setToolTip(
      tr("Tick the keys of the sender and the recipients (From, To and Cc) in "
         "the Key ToolBox, ready for Encrypt."));
  connect(select_keys_button_, &QToolButton::clicked, this,
          [this]() { select_recipient_keys(); });
  from_row_layout->addWidget(select_keys_button_);

  form->addRow(caption(tr("From:")), from_row);
  form->addRow(caption(tr("To:")), to_edit_);
  form->addRow(caption(tr("Cc:")), cc_edit_);
  form->addRow(caption(tr("Bcc:")), bcc_edit_);

  header_form_ = form;
  connect(cc_bcc_toggle_, &QToolButton::toggled, this,
          [this](bool on) { set_cc_bcc_visible(on); });
  set_cc_bcc_visible(false);

  // The subject is the message's title, so it carries the weight of one.
  auto subject_font = subject_edit_->font();
  subject_font.setBold(true);
  subject_edit_->setFont(subject_font);
  form->addRow(caption(tr("Subject:")), subject_edit_);

  // Wrapped rather than added as a bare layout, so the raw source mode can
  // take the whole envelope off screen in one call. What the form says
  // describes the message; the raw mode shows octets it does not necessarily
  // describe any more.
  envelope_box_ = new QWidget(page);
  envelope_box_->setLayout(form);
  layout->addWidget(envelope_box_);

  // A hairline between the envelope and the message, so the two stop running
  // together into one undifferentiated column of boxes. Given room on both
  // sides: a rule pressed against what it divides reads as an underline.
  envelope_rule_ = EMailRule(this);
  layout->addSpacing(2);
  layout->addWidget(envelope_rule_);
  layout->addSpacing(2);

  auto* body_row = new QHBoxLayout();
  body_row->setContentsMargins(0, 0, 0, 0);
  body_row->setSpacing(2);

  body_row->addSpacing(4);

  // Every command is a QAction owned by the view and registered on it, so its
  // shortcut works wherever the command is currently shown -- on the row, or
  // in a menu. Buttons and menus show the same actions; nothing is a copy.
  //
  // Icons are the module's own set, as in the Mailbox: a desktop theme's
  // glyphs would sit beside them in another hand and at another size.
  const auto make_command = [this](const char* icon, const QString& text,
                                   const QString& tip,
                                   const QKeySequence& shortcut) {
    auto* action = new QAction(QIcon(icon), text, this);
    // The key and the sentence advertising it are set together, so they
    // cannot drift apart. A shortcut nothing mentions is a shortcut only the
    // person who wrote it knows about.
    action->setShortcut(shortcut);
    action->setShortcutContext(Qt::WidgetWithChildrenShortcut);
    action->setToolTip(
        shortcut.isEmpty()
            ? tip
            : tr("%1 (%2)").arg(tip,
                                shortcut.toString(QKeySequence::NativeText)));
    addAction(action);
    return action;
  };
  const auto icon_size =
      QSize(EMailButtonIconExtent(this), EMailButtonIconExtent(this));
  const auto make_button = [this, body_row, icon_size](QAction* action) {
    auto* button = new QToolButton(this);
    button->setDefaultAction(action);
    button->setIconSize(icon_size);
    button->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    button->setAutoRaise(true);
    button->setVisible(false);
    body_row->addWidget(button);
    return button;
  };

  // Message-level actions. Each produces a NEW document in a new tab; none of
  // them writes to this one.
  reply_act_ = make_command(kEMailIconReply, tr("Reply"),
                            tr("Write a reply to the sender."),
                            QKeySequence(Qt::CTRL | Qt::Key_R));
  reply_all_act_ = make_command(
      kEMailIconReplyAll, tr("Reply All"),
      tr("Write a reply to the sender and everyone else who was addressed. "
         "Blind recipients are not included."),
      QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_R));
  forward_act_ = make_command(kEMailIconForward, tr("Forward"),
                              tr("Pass this message on, with its attachments."),
                              QKeySequence(Qt::CTRL | Qt::Key_L));
  send_act_ = make_command(kEMailIconSend, tr("Send..."),
                           tr("Send this message through a configured "
                              "mail account."),
                           QKeySequence(Qt::CTRL | Qt::Key_Return));
  // The attachment menu's Attach is this same action, so the row and the
  // menu cannot disagree about it.
  attachment_attach_act_ = make_command(
      kEMailIconAttachment, tr("Attach File..."),
      tr("Add one or more files to this message. Files can also be dropped "
         "onto the message."),
      QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_A));
  details_act_ = make_command(
      kEMailIconInfo,
      // The ellipsis is doing its usual job: this opens a window rather than
      // changing anything here.
      tr("Details..."),
      tr("Show what is known about this message: its signatures, its "
         "structure and its headers."),
      QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_D));
  forensic_act_ = make_command(
      kEMailIconReadOnly, tr("Read-only"),
      tr("Lock this message so it cannot be edited or rewritten. Reply and "
         "Forward still work and produce new messages."),
      QKeySequence());
  forensic_act_->setCheckable(true);
  save_draft_act_ = make_command(
      kEMailIconSave, tr("Save Draft to Mailbox"),
      tr("Keep the message as it is now in the Drafts folder of a mail "
         "account, in place of the copy saved there before. The server "
         "stores what the message holds: encrypt it first to keep it "
         "unreadable there."),
      QKeySequence());
  connect(save_draft_act_, &QAction::triggered, this,
          &EMailPageView::slot_save_draft);

  connect(reply_act_, &QAction::triggered, this, [this]() {
    slot_derive_message(static_cast<int>(EMailReplyMode::kREPLY));
  });
  connect(reply_all_act_, &QAction::triggered, this, [this]() {
    slot_derive_message(static_cast<int>(EMailReplyMode::kREPLY_ALL));
  });
  connect(forward_act_, &QAction::triggered, this, [this]() {
    slot_derive_message(static_cast<int>(EMailReplyMode::kFORWARD));
  });
  connect(send_act_, &QAction::triggered, this,
          &EMailPageView::slot_send_message);
  connect(details_act_, &QAction::triggered, this,
          [this]() { open_details(); });
  connect(forensic_act_, &QAction::toggled, this,
          [this](bool on) { SetForensicMode(on); });

  // On the row: what this kind of document is for. A received message is
  // answered, a draft is sent; see EMailActionBar().
  reply_button_ = make_button(reply_act_);
  reply_all_button_ = make_button(reply_all_act_);
  forward_button_ = make_button(forward_act_);
  // Flat like the rest of the row, Attach File beside it.
  send_button_ = make_button(send_act_);
  add_button_ = make_button(attachment_attach_act_);

  // The attachment operations, in one place, and only while there are
  // attachments to operate on. Built here, filled in with the section below.
  attachment_menu_ = new QMenu(this);
  attachments_button_ = new QToolButton(this);
  attachments_button_->setIcon(QIcon(kEMailIconAttachment));
  attachments_button_->setIconSize(icon_size);
  attachments_button_->setText(tr("Attachments"));
  attachments_button_->setToolTip(tr("Open, save and manage attachments"));
  attachments_button_->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
  attachments_button_->setAutoRaise(true);
  attachments_button_->setPopupMode(QToolButton::InstantPopup);
  attachments_button_->setMenu(attachment_menu_);
  attachments_button_->setVisible(false);
  body_row->addWidget(attachments_button_);

  body_row->addStretch();

  // Everything reachable that is not done with every message.
  more_menu_ = new QMenu(this);
  more_menu_->setToolTipsVisible(true);
  more_answer_separator_ = more_menu_->addSeparator();
  more_menu_->addAction(details_act_);
  more_menu_->addAction(save_draft_act_);
  more_lock_separator_ = more_menu_->addSeparator();
  more_menu_->addAction(forensic_act_);

  more_button_ = new QToolButton(this);
  more_button_->setText(tr("More"));
  more_button_->setToolTip(tr("More actions for this message"));
  more_button_->setIcon(QIcon(kEMailIconMore));
  more_button_->setIconSize(icon_size);
  more_button_->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
  more_button_->setAutoRaise(true);
  more_button_->setPopupMode(QToolButton::InstantPopup);
  more_button_->setMenu(more_menu_);
  body_row->addWidget(more_button_);
  body_row->addSpacing(4);

  // A state, not a control: the lock itself is toggled from More.
  read_only_label_ = new QLabel(this);
  read_only_label_->setObjectName(u"emailReadOnlyStatus"_s);
  read_only_label_->setText(tr("Read-only"));
  read_only_label_->setToolTip(
      tr("This message is open for inspection only. Turn it off in More."));
  {
    auto font = read_only_label_->font();
    font.setPointSizeF(font.pointSizeF() * 0.92);
    read_only_label_->setFont(font);
  }
  read_only_label_->setVisible(false);
  body_row->addWidget(read_only_label_);
  body_row->addSpacing(4);

  // What the message IS, and which action applies, on the same row as the
  // actions themselves rather than in a band of its own above the body. It is
  // the answer to "what do I do with this", so it belongs where the doing is.
  security_button_ = new ElidingToolButton(this);
  // Named for the manual's screenshots, like the details window below.
  security_button_->setObjectName(u"emailSecurityButton"_s);
  security_button_->setVisible(false);
  security_button_->setAutoRaise(true);
  security_button_->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
  security_button_->setIconSize(icon_size);
  // The whole control opens the menu: what a message IS and what can be done
  // about it are the same question, so there is no separate arrow to find.
  security_button_->setPopupMode(QToolButton::InstantPopup);
  security_menu_ = new QMenu(security_button_);
  security_button_->setMenu(security_menu_);
  {
    auto font = security_button_->font();
    font.setPointSizeF(font.pointSizeF() * 0.92);
    security_button_->setFont(font);
  }
  // Sized to what it says and no wider. Maximum rather than Preferred so it
  // never grows into the empty middle of the row -- stretched across it, a
  // button with a menu indicator reads as a drop-down list of the whole row's
  // worth of nothing -- while still being allowed to SHRINK when the window
  // gets narrow, which is what keeps it from pushing the other actions off.
  // The text then gives way instead, with the full wording in the tooltip.
  security_button_->setSizePolicy(QSizePolicy::Maximum, QSizePolicy::Preferred);
  body_row->addWidget(security_button_);

  layout->addLayout(body_row);

  body_edit_ = new QPlainTextEdit(this);
  // It wraps at the viewport's width: a scrollbar appearing because the
  // window's Status Panel expanded would reflow the message sideways, so the
  // gutter is kept whether or not there is anything to scroll.
  body_edit_->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOn);
  body_edit_->setPlaceholderText(tr("Write your message here."));

  body_view_ = new EMailBodyView(this);

  // The body view decides for itself when it has given up on rendering and is
  // showing source instead, so it is the thing that gets asked. Answering the
  // signal rather than re-deriving the same condition here keeps the sentence
  // the user reads tied to what was actually done to the body.
  connect(body_view_, &EMailBodyView::SignalHtmlShownAsSource, this,
          [this]() { body_is_html_ = true; });

  // The reason the message is locked is not a footnote: it is the first thing
  // to read when the fields will not take input. A tinted strip with the state
  // icon beside it says so at a glance, where small grey text under the body
  // did not.
  locked_banner_ = EMailTintedBanner(this, MutedColor(this), kLockedTint);
  locked_banner_->setVisible(false);

  auto* banner_row = new QHBoxLayout(locked_banner_);
  banner_row->setContentsMargins(8, 6, 8, 6);
  banner_row->setSpacing(8);

  locked_banner_icon_ = new QLabel(locked_banner_);
  locked_banner_icon_->setAlignment(Qt::AlignTop | Qt::AlignHCenter);
  banner_row->addWidget(locked_banner_icon_);

  locked_notice_ = new QLabel(locked_banner_);
  locked_notice_->setWordWrap(true);
  {
    auto font = locked_notice_->font();
    font.setPointSizeF(font.pointSizeF() * 0.92);
    locked_notice_->setFont(font);
  }
  // Colour belongs to apply_colors(), like every other colour in this view.
  banner_row->addWidget(locked_notice_, 1);

  // Offered on the HTML notice and nowhere else: it is the answer to the
  // sentence beside it. apply_render_toggle() decides whether it is there.
  render_toggle_ = new QPushButton(locked_banner_);
  render_toggle_->setVisible(false);
  banner_row->addWidget(render_toggle_, 0, Qt::AlignVCenter);
  connect(render_toggle_, &QPushButton::clicked, this, [this]() {
    show_rendered_ = !show_rendered_;
    refresh_body_view();
    apply_content_lock();
  });

  locked_panel_ = build_locked_panel();

  body_stack_ = new QStackedWidget(this);
  body_stack_->addWidget(body_edit_);
  body_stack_->addWidget(body_view_);
  body_stack_->addWidget(locked_panel_);
  rendered_slot_ = new QWidget(this);
  body_stack_->addWidget(rendered_slot_);

  // Everything about attachments, wrapped for the same reason as the envelope:
  // the raw source mode hides it whole.
  attachment_box_ = new QWidget(page);
  auto* attachment_column = new QVBoxLayout(attachment_box_);
  attachment_column->setContentsMargins(0, 2, 0, 0);
  attachment_column->setSpacing(4);

  // One row, the shape of the collapsed Status Panel: what it is, a summary,
  // then only the actions that fit the mode, a menu for the rest, and Expand.
  // The full table only exists on request, so a message with one part costs
  // one line of height rather than a header, a row and a button strip.
  auto* bar = new QHBoxLayout();
  bar->setContentsMargins(0, 0, 0, 0);
  bar->setSpacing(4);

  const auto small_font = [this]() {
    auto font = this->font();
    font.setPointSizeF(font.pointSizeF() * 0.92);
    return font;
  };

  attachment_icon_ = new QLabel(this);
  const auto extent = EMailIconExtent(this);
  attachment_icon_->setPixmap(
      QIcon(kEMailIconAttachment).pixmap(extent, extent));

  attachment_title_ = new QLabel(tr("Attachments"), this);
  {
    auto font = small_font();
    font.setWeight(QFont::DemiBold);
    attachment_title_->setFont(font);
  }

  // The summary: the one part's name and size, or how many there are. Allowed
  // to shrink, so a long file name gives way before the actions do.
  attachment_heading_ = new QLabel(this);
  attachment_heading_->setFont(small_font());
  attachment_heading_->setSizePolicy(QSizePolicy::Ignored,
                                     QSizePolicy::Preferred);
  attachment_heading_->setTextFormat(Qt::PlainText);

  attachment_list_ = new QTreeWidget(this);
  attachment_list_->setRootIsDecorated(false);
  attachment_list_->setAlternatingRowColors(true);
  attachment_list_->setUniformRowHeights(true);
  attachment_list_->setSelectionMode(QAbstractItemView::ExtendedSelection);
  attachment_list_->setHeaderLabels(
      {tr("Name"), tr("Type"), tr("Size"), tr("Signed")});
  attachment_list_->header()->setStretchLastSection(false);
  attachment_list_->header()->setSectionResizeMode(kColName,
                                                   QHeaderView::Stretch);
  EMailPolishTree(attachment_list_);
  attachment_list_->setVisible(false);

  unsigned_notice_ = new QLabel(this);
  unsigned_notice_->setWordWrap(true);
  unsigned_notice_->setVisible(false);
  unsigned_notice_->setFont(small_font());

  // The operations live in the action row's Attachments menu (built above),
  // so this bar is information only and never repeats them. Open acts on one
  // part, Save on the parts the user can see chosen, Save All on every one.
  attachment_open_act_ = attachment_menu_->addAction(tr("Open"));
  attachment_save_act_ =
      attachment_menu_->addAction(QIcon(kEMailIconDownload), tr("Save..."));
  attachment_save_act_->setToolTip(
      tr("Write the selected attachments to a folder."));
  attachment_save_all_act_ =
      attachment_menu_->addAction(QIcon(kEMailIconSaveAll), tr("Save All..."));
  attachment_save_all_act_->setToolTip(tr("Write every attachment to a folder."));
  attachment_edit_separator_ = attachment_menu_->addSeparator();
  attachment_menu_->addAction(attachment_attach_act_);
  // Removing takes a part out of the message being composed; it deletes
  // nothing on disk, and the wording and icon both stay away from suggesting
  // it does.
  attachment_remove_act_ =
      attachment_menu_->addAction(QIcon(kEMailIconRemove), tr("Remove"));
  attachment_remove_act_->setToolTip(
      tr("Take the selected attachments out of this message."));
  attachment_menu_->setToolTipsVisible(true);

  attachment_toggle_ = new QToolButton(this);
  attachment_toggle_->setAutoRaise(true);
  attachment_toggle_->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
  connect(attachment_toggle_, &QToolButton::clicked, this, [this]() {
    attachments_expanded_ = !attachments_expanded_;
    apply_attachment_bar();
  });

  bar->addWidget(attachment_icon_);
  bar->addWidget(attachment_title_);
  bar->addSpacing(4);
  bar->addWidget(attachment_heading_, 1);
  bar->addWidget(attachment_toggle_);
  attachment_column->addLayout(bar);
  attachment_column->addWidget(attachment_list_);
  attachment_column->addWidget(unsigned_notice_);

  connect(attachment_open_act_, &QAction::triggered, this, [this]() {
    const auto rows = attachment_target_rows();
    if (rows.size() == 1) {
      open_attachment(attachment_list_->topLevelItem(rows.first()));
    }
  });
  connect(attachment_save_act_, &QAction::triggered, this,
          &EMailPageView::slot_save_attachment);
  connect(attachment_save_all_act_, &QAction::triggered, this,
          &EMailPageView::slot_save_all_attachments);
  connect(attachment_attach_act_, &QAction::triggered, this,
          &EMailPageView::slot_add_attachment);
  connect(attachment_remove_act_, &QAction::triggered, this,
          &EMailPageView::slot_remove_attachment);

  // Body, attachments, then the notice: see kEMailSurfaceOrder.
  for (const auto part : kEMailSurfaceOrder) {
    switch (part) {
      case EMailSurfacePart::kBODY:
        layout->addWidget(body_stack_, 1);
        break;
      case EMailSurfacePart::kATTACHMENTS:
        layout->addWidget(attachment_box_);
        break;
      case EMailSurfacePart::kNOTICE:
        layout->addWidget(locked_banner_);
        break;
    }
  }

  connect(attachment_list_, &QTreeWidget::itemSelectionChanged, this,
          &EMailPageView::slot_selection_changed);

  // Everything the row's actions do, on the row the user is pointing at: the
  // second way to reach them, for the people who look for it on the thing
  // itself.
  attachment_list_->setContextMenuPolicy(Qt::CustomContextMenu);
  connect(attachment_list_, &QTreeWidget::customContextMenuRequested, this,
          &EMailPageView::slot_attachment_menu);

  // What a double-click on a file has meant everywhere else for thirty years.
  connect(attachment_list_, &QTreeWidget::itemDoubleClicked, this,
          [this](QTreeWidgetItem* item, int) { open_attachment(item); });

  // The keys a list of files is expected to answer to. Delete goes through
  // slot_remove_attachment(), so it asks the same question the button does
  // rather than being a quieter way to destroy the same bytes.
  auto* del = new QShortcut(QKeySequence::Delete, attachment_list_);
  del->setContext(Qt::WidgetShortcut);
  connect(del, &QShortcut::activated, this,
          &EMailPageView::slot_remove_attachment);

  connect(attachment_list_, &QTreeWidget::itemActivated, this,
          [this](QTreeWidgetItem* item, int) { open_attachment(item); });

  for (auto* edit :
       {from_edit_, to_edit_, cc_edit_, bcc_edit_, subject_edit_}) {
    connect(edit, &QLineEdit::textEdited, this, [this]() { mark_dirty(); });
  }
  connect(body_edit_, &QPlainTextEdit::textChanged, this, [this]() {
    // textChanged also fires while loading, which must not count as an edit.
    if (!loading_) mark_dirty();
  });

  slot_selection_changed();
  return page;
}

auto EMailPageView::details_visible() const -> bool {
  return details_dialog_ != nullptr && details_dialog_->isVisible();
}

void EMailPageView::open_details() {
  // show() on a window that is already open does nothing useful -- it may be
  // behind the main window, or minimised -- so it is always raised and given
  // the keyboard as well. Asking for it twice means "bring it to me".
  details_dialog_->show();
  details_dialog_->raise();
  details_dialog_->activateWindow();

  sync_details();
}

void EMailPageView::open_details(const QString& section) {
  if (security_view_ == nullptr) return;

  details_tabs_->setCurrentWidget(security_view_);

  // Opened and brought up to date BEFORE the reveal: the refresh rebuilds the
  // tree, and a rebuild after the scroll throws away the row scrolled to.
  open_details();
  security_view_->RevealSection(section);
}

void EMailPageView::sync_details() {
  if (!details_visible()) return;

  // Whatever was typed into the message is part of it now, so the tab being
  // looked at has to describe that rather than what was loaded.
  sync_inspection();

  if (!EMailNeedsSecurityRefresh(
          true, details_tabs_->currentWidget() == security_view_)) {
    return;
  }

  // Shows what is known; it does not go and find out. Opening a tab used to
  // verify the message, which meant looking at it started a crypto operation
  // -- a wait dialog and a status report the user never asked for -- and gave
  // this view a verification of its own, disagreeing with the host's. Until
  // the user asks, the honest answer is that nobody has checked.
  refresh_security();
}

void EMailPageView::schedule_persist() {
  if (persist_timer_ != nullptr) persist_timer_->start();
}

void EMailPageView::persist_details_state() {
  if (details_dialog_ == nullptr) return;

  SetEMailViewSetting(kEMailDetailsWidthKey, details_dialog_->width());
  SetEMailViewSetting(kEMailDetailsHeightKey, details_dialog_->height());
  SetEMailViewSetting(kEMailDetailsTabKey, details_tabs_->currentIndex());
}

void EMailPageView::refresh_action_density() {
  if (message_surface_ == nullptr || reply_button_ == nullptr) return;

  const auto compact = EMailShouldCompactActions(width(), actions_compact_);
  if (compact == actions_compact_) return;
  actions_compact_ = compact;

  const auto style =
      compact ? Qt::ToolButtonIconOnly : Qt::ToolButtonTextBesideIcon;
  for (auto* button : {reply_button_, reply_all_button_, forward_button_,
                       add_button_, attachments_button_, more_button_}) {
    if (button != nullptr) button->setToolButtonStyle(style);
  }
}

void EMailPageView::resizeEvent(QResizeEvent* event) {
  QWidget::resizeEvent(event);
  refresh_action_density();
}

void EMailPageView::set_cc_bcc_visible(bool visible) {
  if (header_form_ == nullptr) return;

  header_form_->setRowVisible(cc_edit_, visible);
  header_form_->setRowVisible(bcc_edit_, visible);

  if (cc_bcc_toggle_ != nullptr && cc_bcc_toggle_->isChecked() != visible) {
    QSignalBlocker blocker(cc_bcc_toggle_);
    cc_bcc_toggle_->setChecked(visible);
  }
}

auto EMailPageView::content_lock() const -> EMailLockReason {
  if (forensic_) return EMailLockReason::kFORENSIC;

  // A signature covers exact octets. Editing the content it covers does not
  // produce a message with a broken signature -- it produces one that is
  // indistinguishable from a forgery to whoever verifies it next. So it is not
  // offered at all; the signature comes off first, deliberately, and then the
  // message is an ordinary one that can be edited.
  //
  // Encrypted content cannot be edited for the simpler reason that what is
  // here is ciphertext, and typing into it would destroy the message.
  if (security_state_ != EMailSecurityState::kPLAIN) {
    return EMailLockReason::kPROTECTED;
  }

  return EMailLockReason::kNONE;
}

void EMailPageView::apply_content_lock() {
  const auto reason = content_lock();
  const bool locked = reason != EMailLockReason::kNONE;

  // Editing is disabled at the widget level as well as at the dirty flag:
  // a read-only field cannot produce an edit to refuse in the first place,
  // and the user can see the document is locked rather than discovering it.
  for (auto* edit :
       {from_edit_, to_edit_, cc_edit_, bcc_edit_, subject_edit_}) {
    edit->setReadOnly(locked);
  }
  body_edit_->setReadOnly(locked);

  // Attaching and removing change the message; saving a part out does not.
  // The attachment row decides from the same lock.
  if (attachment_box_ != nullptr) apply_attachment_bar();

  // The icon travels with the wording: the same reason, said twice, so the
  // state is recognisable before the sentence is read.
  QString notice;
  const char* icon = nullptr;
  switch (reason) {
    case EMailLockReason::kNONE:
      break;
    case EMailLockReason::kFORENSIC:
      icon = kEMailIconReadOnly;
      notice =
          tr("This message is open for inspection only. It cannot be edited or "
             "rewritten; Reply and Forward still work, and produce new "
             "messages.");
      break;
    case EMailLockReason::kPROTECTED:
      switch (security_state_) {
        case EMailSecurityState::kENCRYPTED:
          icon = kEMailIconEncrypted;
          notice =
              tr("This message is encrypted. Decrypt it before editing it.");
          break;
        case EMailSecurityState::kSIGNED_ENCRYPTED:
          icon = kEMailIconEncrypted;
          notice = tr(
              "This message is encrypted and signed. Decrypt it, then remove "
              "the signature, before editing it.");
          break;
        default:
          icon = kEMailIconSigned;
          notice =
              tr("This message is signed. Remove the signature before editing "
                 "it. An edit under a signature reads as a forgery.");
          break;
      }
      break;
  }

  setToolTip(notice);

  // An HTML body is shown as its source, deliberately, and the user is owed
  // that sentence -- without it the body looks like a rendering that failed.
  // It shares the banner rather than getting one of its own: two tinted strips
  // stacked above the message would cost more room than either is worth. The
  // lock wins, because it is the reason the message will not take input, and
  // the HTML note falls back to the body's tooltip.
  QString html_notice;
  if (body_is_html_ && show_rendered_ && html_view_.IsLive()) {
    html_notice =
        tr("This message was written in HTML and is shown formatted. "
           "Nothing is loaded from the internet: pictures from the web stay "
           "blank, and links ask before they open.");
  } else if (body_is_html_) {
    html_notice =
        tr("This message was written in HTML. It is shown as its source "
           "rather than rendered: nothing here loads images or follows "
           "links.");
  }
  apply_render_toggle(locked);

  if (!locked && body_is_html_) {
    icon = kEMailIconCode;
    notice = html_notice;
  }

  // Said on the body itself in the case the banner could not take: a locked
  // HTML message is both things at once, and only one of them fits up there.
  if (body_view_ != nullptr) {
    body_view_->setToolTip(locked ? html_notice : QString());
  }

  if (locked_notice_ != nullptr) locked_notice_->setText(notice);
  if (locked_banner_icon_ != nullptr && icon != nullptr) {
    const auto extent = EMailIconExtent(this);
    locked_banner_icon_->setPixmap(QIcon(icon).pixmap(extent, extent));
  }
  if (locked_banner_ != nullptr) {
    locked_banner_->setVisible(!notice.isEmpty());
  }

  style_as_locked(locked);
}

void EMailPageView::style_as_locked(bool locked) {
  // Unset rather than recoloured when the lock lifts: a default-constructed
  // palette resolves nothing of its own, so the widget goes back to following
  // the user's theme instead of to whatever this function last decided the
  // theme was.
  const auto field_palette = [this, locked]() {
    if (!locked) return QPalette();

    QPalette p;
    p.setColor(QPalette::Base, Blend(palette().color(QPalette::Window),
                                     MutedColor(this), kLockedFieldTint));
    return p;
  }();

  // Losing the frame is what does the work. A framed box is an invitation to
  // type in it, and the invitation is the confusing part -- without it the
  // envelope reads as the message's addresses rather than as a form.
  for (auto* edit :
       {from_edit_, to_edit_, cc_edit_, bcc_edit_, subject_edit_}) {
    edit->setFrame(!locked);
    edit->setPalette(field_palette);
  }

  body_edit_->setFrameShape(locked ? QFrame::NoFrame : QFrame::StyledPanel);
  body_edit_->setPalette(field_palette);

  // The text itself keeps its normal colour. It is the thing the user came to
  // read, and greying it out to signal "read-only" would make the message
  // harder to read in order to say that it can be read.

  // Shown exactly when the body is empty, which is when a promise to take
  // writing is least true.
  body_edit_->setPlaceholderText(locked ? QString()
                                        : tr("Write your message here."));
  // Left empty, the keys decide: Sign and Encrypt fill in who it is from and
  // to.
  from_edit_->setPlaceholderText(
      locked ? QString()
             : tr("Leave empty to use the signing key or your default "
                  "account"));
  to_edit_->setPlaceholderText(
      locked ? QString()
             : tr("Leave empty to use the encryption keys. Separate several "
                  "with \";\""));
}

void EMailPageView::SetForensicMode(bool on) {
  forensic_ = on;
  if (on) dirty_ = false;

  apply_content_lock();
  // The lock's status label, and whether More still offers it.
  apply_action_bar();
}

void EMailPageView::mark_dirty() {
  if (loading_) return;
  // In forensic mode the document is never modified, so it can never become
  // dirty -- and since SaveToSource() is only ever called for a dirty view,
  // making this unreachable is what makes reserialization impossible rather
  // than merely unused.
  if (forensic_) return;
  dirty_ = true;
  // Edited since a protected layer was lifted off: the bytes taken out of
  // the original no longer say what the fields do, so the next save or send
  // builds from the fields, as for any edited message.
  if (!pending_replacement_.isEmpty()) {
    pending_replacement_.fill('\0');
    pending_replacement_.clear();
  }
  // The inspection tabs are built from the document, and the document just
  // changed. They are not rebuilt here: that waits until one is actually
  // looked at, so typing does not pay for a full reserialization per keystroke.
  inspection_stale_ = true;
  // Every edit, not only the one that made the view dirty. The host debounces
  // its recovery snapshot on these, and a snapshot reserializes the whole
  // message: told only once, it took one a fixed second after that first
  // keystroke, in the middle of typing, and the next keystroke started the
  // cycle again, because the snapshot leaves the view clean.
  emit SignalContentModified();
}

void EMailPageView::LoadFromSource(const QByteArray& source) {
  loading_ = true;
  serialize_failed_ = false;

  message_ = EMailMetaData{};

  // The host round-trips our own bytes back through here: FlushPrimaryView()
  // takes SaveToSource()'s output, puts it in the document, and a later
  // ReloadPrimaryView() hands the very same octets back. That is not a new
  // document, and re-deriving from it would launder a draft into a received
  // message -- which is exactly what re-enabled Reply on a draft and cost the
  // message its Message-ID, by making the send path preserve bytes we wrote
  // ourselves.
  //
  // The comparison is sound because the round trip is byte-exact: the host
  // remembers a CRLF document as CRLF and restores it in DocumentBytes().
  const bool same_document = !last_source_.isEmpty() && source == last_source_;
  // Other bytes are a change a draft save in flight did not keep.
  if (!same_document) ++changes_;
  // A message being written that this tab has already put into the document
  // stays one being written when other bytes come back: signing or
  // encrypting it, which also gives it a Message-ID, does not make it a
  // message someone sent. Being written as the action bar means it, so a
  // reply or forward counts: its bytes parse as a message, and only the
  // missing Message-ID said it was not one received. A tab that has written
  // nothing yet -- one the Mailbox or a file is about to fill -- goes by the
  // bytes.
  const bool writing = is_being_written() && !last_source_.isEmpty();

  vmime::shared_ptr<vmime::message> parsed;
  const bool is_eml = CheckIfEMLMessage(source, parsed);
  if (is_eml) {
    GetEMLMetaData(parsed, message_);
    if (ExtractParts(parsed, message_) != 0) {
      MLogWarn("message exceeds the supported parsing limits");
    }
  } else {
    // Not a message yet -- a new tab, or something the user is still typing.
    // Treat the whole document as the body so nothing is lost.
    message_.body = source;
  }

  // Set before the inspection views refresh: they read the original bytes, and
  // must read the ones just loaded rather than the previous document's.
  last_source_ = source;

  // Both seeded from the same fact, and then they part company. Only a message
  // can carry octets a signature covers, so plain text opened in a tab is not
  // treated as bytes to preserve. Handed back our own bytes, neither is
  // touched: what this document IS did not change just because it made a trip
  // through the host and came home.
  if (!same_document) {
    source_is_original_ = is_eml;
    document_is_received_ = is_eml && !writing;
    loaded_without_id_ = message_.message_id.trimmed().isEmpty();
  }

  // Opened from the Mailbox, or written from it: the tab says where it
  // belongs. A draft from the Drafts folder is a message being written, not
  // one received, whatever its bytes look like.
  if (auto origin = EMailTabRegistry::Instance()->Claim(
          this, is_eml ? message_.message_id : QString())) {
    origin_ = std::move(origin);
    // Handed over decrypted, the tab cannot read these off its own bytes. A
    // reload returns the same origin, which must not wipe what was read.
    if (!origin_->message_keys.IsEmpty()) {
      message_keys_ = origin_->message_keys;
    }
    if (!same_document && origin_->is_draft) {
      document_is_received_ = false;
      source_is_original_ = false;
    }
    // Checked already, beside the list. The answer is applied as a fresh one
    // would be, so a payload about other bytes is turned down there.
    if (!same_document && !origin_->verification.isEmpty()) {
      const auto verification = std::exchange(origin_->verification, {});
      QTimer::singleShot(0, this, [self = QPointer(this), verification]() {
        if (self) self->ApplyVerificationResult(verification);
      });
    }
  }
  refresh_origin_bar();

  refresh_fields();
  refresh_attachments();
  refresh_structure();
  refresh_body_view();
  refresh_security_button();
  refresh_security();

  // Last, and after refresh_structure(): what may be edited follows from what
  // the message turned out to BE, so the classification has to exist first.
  apply_content_lock();

  // A new message: a tab with nothing in it yet. Never an opened file, a
  // draft, a reply or a forward, which all arrive with bytes.
  if (!same_document && source.isEmpty()) prefill_from();
  refresh_from_identity();
  maybe_tick_answer_keys();

  loading_ = false;

  // A freshly loaded view matches the document exactly, which is what lets the
  // host hand the original bytes to a verify untouched.
  dirty_ = false;
  inspection_stale_ = false;

  // Not while the raw source is shown: every keystroke there comes back
  // through here, and taking focus sent the rest of the typing into To.
  if (isVisible()) focus_first_field();
}

void EMailPageView::focus_first_field() {
  // Nothing set focus at all before this, so it landed on the first widget in
  // the form -- From -- which on a received message is a box that will not
  // take input. Where it goes now follows what the tab is FOR: a draft is
  // going to be addressed, and a message that arrived is going to be read.
  if (document_is_received_) {
    if (body_stack_ != nullptr && body_stack_->currentWidget() != nullptr) {
      body_stack_->currentWidget()->setFocus(Qt::OtherFocusReason);
    }
    return;
  }

  // Not From: it is normally already filled in from the account, and the
  // first thing anyone actually types is the recipient.
  if (to_edit_ != nullptr) to_edit_->setFocus(Qt::OtherFocusReason);
}

void EMailPageView::refresh_structure() {
  tree_root_ = EMailPart{};
  regions_.clear();
  security_state_ = EMailSecurityState::kPLAIN;
  // Results belong to the document that produced them. A new load has not
  // verified anything yet, and carrying the previous message's verdicts over
  // would be worse than showing none.
  discard_verification();
  recipient_rows_.clear();

  vmime::shared_ptr<vmime::message> parsed;
  if (!CheckIfEMLMessage(last_source_, parsed)) {
    // A new tab or something still being typed: there is no structure to show
    // yet, and inventing one would be worse than an empty view.
    structure_view_->Clear();
    header_view_->Clear();
    return;
  }

  if (ParseMimeTree(parsed, last_source_, tree_root_, regions_) != 0) {
    MLogWarn("message tree exceeds the supported parsing limits");
    structure_view_->Clear();
    header_view_->Clear();
    return;
  }

  security_state_ = ClassifyOpenPGPStructure(tree_root_, regions_);
  if (FindEncryptedCiphertextPart(tree_root_) != nullptr) {
    seen_encrypted_ = true;
  }

  structure_view_->SetTree(tree_root_, regions_);
  header_view_->SetMessage(tree_root_, last_source_);
}

void EMailPageView::ApplyEditorFont(const QFont& font) {
  // The body is the document's text, so it follows the text editor font. The
  // header fields, buttons and tables are chrome and deliberately do not.
  if (body_edit_ != nullptr) {
    body_edit_->setFont(font);
    // The placeholder is painted in the viewport's font, which does not
    // follow: "Write your message here." stayed in the interface's size.
    body_edit_->viewport()->setFont(font);
  }
  if (body_view_ != nullptr) body_view_->setFont(font);
}

namespace {

/// Runs @p notify on every open message view, on the GUI thread: a notice can
/// come from a worker thread, and views are widgets.
void NotifyLiveViews(void (EMailPageView::*notify)()) {
  QMetaObject::invokeMethod(
      qApp,
      [notify]() {
        auto& views = LiveViews();
        views.removeAll(QPointer<EMailPageView>());
        for (const auto& view : views) {
          if (!view.isNull()) (view.data()->*notify)();
        }
      },
      Qt::QueuedConnection);
}

}  // namespace

void EMailNotifyKeyringChanged() {
  // The keyring is refreshed on a worker thread, so this can arrive from one.
  NotifyLiveViews(&EMailPageView::NotifyKeyringChanged);
}

void EMailNotifyAccountsChanged() {
  NotifyLiveViews(&EMailPageView::NotifyAccountsChanged);
}

void EMailPageView::NotifyAccountsChanged() {
  // An address added or removed, or a signing key chosen or cleared: what
  // From can send as, and whether its key can sign, are about the accounts.
  // A hidden tab checks when it is shown.
  hints_channel_ = -1;
  if (isVisible()) refresh_from_identity();
}

void EMailPageView::NotifyKeyringChanged() {
  hints_channel_ = -1;
  // Whether the sending identity's key can sign is about the key database too.
  // A hidden tab checks when it is shown.
  if (isVisible()) refresh_from_identity();

  // Whether this message can be opened is a statement ABOUT the key database,
  // so it stops being true the moment that database changes: import the secret
  // key it was encrypted to, or switch to a profile that holds it, and
  // "cannot be opened on this computer" is simply wrong.
  //
  // Recomputed rather than discarded, unlike the verification below. This
  // costs one packet read and one key lookup, runs no crypto and asks for no
  // passphrase, so there is nothing to make the user ask for a second time.
  // It also has to happen before the early return: an encrypted message that
  // carries no signature has no regions at all, and that is precisely the
  // message whose locked panel is on screen.
  if (locked_capability_ != nullptr &&
      (security_state_ == EMailSecurityState::kENCRYPTED ||
       security_state_ == EMailSecurityState::kSIGNED_ENCRYPTED)) {
    refresh_locked_panel();
  }

  if (regions_.isEmpty()) return;

  // The previous answer was about a keyring that no longer exists: a signature
  // reported as unverifiable because the key was missing becomes verifiable
  // the moment that key is imported, and showing the old answer afterwards is
  // showing something that is no longer true.
  //
  // DISCARDED, not redone. Importing a key is not asking to verify, and a
  // keyring refresh reaching every open message must not set a crypto
  // operation running behind each of them. The surface goes back to saying
  // nobody has checked, which is now the case, and the user can ask.
  discard_verification();
  refresh_security_button();
  refresh_attachments();

  if (EMailNeedsSecurityRefresh(
          details_visible(),
          details_tabs_ != nullptr &&
              details_tabs_->currentWidget() == security_view_)) {
    refresh_security();
  }
}

void EMailPageView::sync_inspection() {
  // Nothing to do for a document that has not been edited -- and nothing that
  // MAY be done, either. Reserializing a clean message would rewrite
  // boundaries, header order and encodings, which is exactly what breaks a
  // PGP/MIME signature over the original octets.
  if (!inspection_stale_) return;

  collect_fields();

  QByteArray eml;
  // Re-encodes every attachment, on this thread. Long enough on a message with
  // a few large parts that the window would otherwise sit there looking dead.
  const EMailBusyCursor busy;

  if (BuildMimeEML(message_, message_.body, message_.attachments, eml) != 0) {
    MLogWarn("failed to serialize the edited message for inspection: " +
             QString::fromUtf8(eml));
    // Show nothing rather than the previous document's structure: a stale tree
    // presented as the current one is worse than an empty tab. The flag stays
    // set, so the next visit tries again.
    //
    // Said rather than left blank: three empty tabs after a tab switch read as
    // a message with nothing in it, which is a different and much worse claim
    // than "this could not be read".
    const auto why =
        tr("This message could not be assembled for inspection, so there is "
           "nothing to show here. The message itself is unchanged.");
    structure_view_->ShowNotice(why);
    header_view_->ShowNotice(why);
    security_view_->ShowNotice(why);
    return;
  }

  inspection_stale_ = false;
  // The inspection views read raw byte ranges out of this, so it has to be the
  // document they are describing. Still dirty: the host has yet to be given
  // these bytes, and only SaveToSource() settles that.
  last_source_ = eml;
  source_is_original_ = false;

  refresh_structure();
  refresh_security_button();
  refresh_security();
  apply_content_lock();
}

void EMailPageView::discard_verification() { cached_verification_ = {}; }

void EMailPageView::ApplyVerificationResult(const QByteArray& payload) {
  if (payload.isEmpty()) {
    // The request ended without an answer -- refused before it reached the
    // engine, or cancelled. Nothing to render.
    MLogDebug("a verification request ended without a result");
    return;
  }

  EMailVerificationResult result;
  if (!DecodeVerificationPayload(payload, result)) {
    // A payload from a build that means something different by it, or one that
    // did not survive the trip. Half of a verdict is worse than none: it would
    // be rendered as though it were the whole answer.
    MLogWarn("discarding a verification result that could not be read");
    return;
  }

  // An answer about bytes that are no longer here. The document can be edited,
  // or the tab switched, between asking and being answered, and painting the
  // old verdict onto the new bytes tells the user something about a message
  // that is not in front of them.
  if (!VerificationMatchesSource(result, last_source_)) {
    MLogWarn("discarding a verification result for a different document");
    return;
  }

  cached_verification_ = result;

  // What the message surface is entitled to say has just changed. Without
  // this the badge kept the structural wording it was given at load time, so
  // a signature that turned out to be bad went on reading as "Signed" for as
  // long as the tab stayed open.
  refresh_security_button();
  refresh_attachments();
  refresh_security();
}

void EMailPageView::slot_derive_message(int mode) {
  // Written with the account this message came in on; a reply remembers
  // what it answers, so sending it marks that message answered.
  std::optional<EMailTabOrigin> compose;
  if (origin_) {
    compose.emplace();
    compose->account_id = origin_->account_id;
    if (static_cast<EMailReplyMode>(mode) != EMailReplyMode::kFORWARD &&
        origin_->message.IsValid() && !origin_->is_draft) {
      compose->reply_to = origin_->message;
      compose->reply_where = origin_->where;
    }
    compose->answers_encrypted = origin_->arrived_encrypted || seen_encrypted_;
  }
  // An answer starts from the keys of the message it answers: they choose
  // the address it is sent from and the keys it is encrypted to.
  if (static_cast<EMailReplyMode>(mode) != EMailReplyMode::kFORWARD) {
    if (const auto keys = answer_keys(); !keys.IsEmpty()) {
      if (!compose.has_value()) compose.emplace();
      compose->answer_keys = keys;
    }
  }
  EMailTabRegistry::Instance()->Keep(this);
  EMailOpenDerived(message_, static_cast<EMailReplyMode>(mode), compose, true,
                   this);
}

auto EMailPageView::answer_keys() const -> EMailReplyKeys {
  return AnswerKeysOf(GFGpgCurrentChannel(GFModuleSdkContext()), message_keys_,
                      cached_verification_.signatures, message_.from);
}

void EMailPageView::tick_answer_keys() {
  if (!origin_.has_value() || content_lock() != EMailLockReason::kNONE) {
    return;
  }
  const auto channel = GFGpgCurrentChannel(GFModuleSdkContext());
  const auto ticked = EMailAnswerTicks(
      origin_->answers,
      AddressKeysOf(LiveKeyring(channel), AddressesIn(to_edit_->text()) +
                                              AddressesIn(cc_edit_->text())),
      origin_->answer_keys);
  // Nothing found clears the ticks too: what an earlier message left ticked
  // is not this answer's, and Encrypt would fill an empty To from it. Nothing
  // is said; Select Keys is there for the rest.
  if (!ticked.has_value()) return;
  Commands().Invoke<gf::cmd::host::KeysSetChecked>(
      {static_cast<qint64>(channel), *ticked}, this,
      [](const gf::cmd::Outcome<gf::cmd::host::KeysSetChecked::Result>&) {});
}

auto EMailPageView::ReadableMessage() const -> const EMailMetaData* {
  if (FindEncryptedCiphertextPart(tree_root_) != nullptr) return nullptr;
  return &message_;
}

auto EMailPageView::KeepsEncrypted() const -> bool {
  return seen_encrypted_ || (origin_ && (origin_->answers_encrypted ||
                                         origin_->arrived_encrypted));
}

void EMailOpenDerived(const EMailMetaData& source, EMailReplyMode mode,
                      const std::optional<EMailTabOrigin>& compose, bool quote,
                      QWidget* parent) {
  // What the user asked for, for the failure notices below. A refusal that
  // does not name the action the user just clicked leaves them guessing which
  // of the three buttons it came from.
  const auto what = [mode]() -> QString {
    switch (mode) {
      case EMailReplyMode::kREPLY:
        return EMailPageView::tr("Cannot Reply");
      case EMailReplyMode::kREPLY_ALL:
        return EMailPageView::tr("Cannot Reply to All");
      case EMailReplyMode::kFORWARD:
        break;
    }
    return EMailPageView::tr("Cannot Forward");
  }();

  // Nothing below this point changes THIS message, so every failure can say
  // so. It is the one reassurance worth giving: the user has just watched an
  // action on a message they care about not happen.
  const auto intact =
      EMailPageView::tr("\n\nThis message itself has not been changed.");

  // Whichever of the user's own addresses the message was sent to: the From
  // of the reply, and kept out of a reply-all. Every address the accounts
  // send as, aliases included, default account first; the first To/Cc entry
  // used to stand in for it, which made the reply come "from" somebody else.
  // A message reached through a list or a blind copy names none of them, and
  // is answered from the address whose key could read it.
  const auto senders =
      EMailLoadSenders(GFGpgCurrentChannel(GFModuleSdkContext()));
  const auto own = MailReplyOwnAddresses(
      senders.identities,
      compose.has_value() ? compose->answer_keys.own_fprs : QStringList(),
      senders.keyring);

  QByteArray eml;
  QString subject;
  if (BuildDerivedEML(source, mode, own.All(), quote, eml, subject,
                      own.reading) != 0) {
    MLogWarn("failed to build the derived message");
    QMessageBox::warning(
        parent, what,
        EMailPageView::tr(
            "The new message could not be assembled. This usually means a "
            "part of the original could not be re-encoded, most often an "
            "attachment.") +
            intact);
    return;
  }

  // Name the tab after what it is. The subject already carries the "Re: " or
  // "Fwd: " prefix, so a reply is told apart from its original at a glance,
  // which "untitled.eml" never allowed. The host does not sanitize the title
  // it is handed, so it is sanitized here.
  auto title = TabTitleForSubject(subject);
  if (title.isEmpty()) title = EMailPageView::tr("untitled.eml");

  // The Host opens the tab; a document of type "email" gets a view of this
  // same kind, which loads the message. It is a draft nobody has saved, and
  // the tab says so.
  // Every answer has an origin, if only to say it is one: its first show
  // sets the Key ToolBox ticks.
  auto origin = compose.value_or(EMailTabOrigin{});
  origin.answers = true;
  EMailTabRegistry::Instance()->Expect(origin);

  QPointer<QWidget> guard(parent);
  Commands().Invoke<gf::cmd::host::DocumentOpen>(
      {u"email"_s, title, QString(),
       gf::cmd::MakeBlob(eml.constData(), static_cast<size_t>(eml.size())),
       false, true},
      parent, [guard, what, intact](const auto& r) {
        if (r.Ok() || guard.isNull()) return;
        MLogWarn("the host did not open a tab for the derived message");
        QMessageBox::warning(
            guard, what,
            EMailPageView::tr("A tab for the new message could not be "
                              "opened.") +
                intact);
      });
}

auto EMailPageView::build_locked_panel() -> QWidget* {
  auto* panel = new QWidget(this);
  auto* layout = new QVBoxLayout(panel);
  layout->setAlignment(Qt::AlignCenter);
  layout->setSpacing(10);

  auto* icon = new QLabel(panel);
  icon->setAlignment(Qt::AlignCenter);
  icon->setPixmap(QIcon(kEMailIconEncrypted).pixmap(48, 48));
  layout->addWidget(icon);

  locked_heading_ = new QLabel(tr("This message is encrypted"), panel);
  locked_heading_->setAlignment(Qt::AlignCenter);
  {
    auto font = locked_heading_->font();
    font.setPointSizeF(font.pointSizeF() * 1.15);
    font.setBold(true);
    locked_heading_->setFont(font);
  }
  layout->addWidget(locked_heading_);

  locked_recipients_ = new QLabel(panel);
  locked_recipients_->setAlignment(Qt::AlignCenter);
  locked_recipients_->setWordWrap(true);
  locked_recipients_->setTextInteractionFlags(Qt::TextSelectableByMouse);
  layout->addWidget(locked_recipients_);

  // Whether this user can open it at all, which is the question the panel was
  // silent on. Pressing Decrypt with no matching private key produces an
  // error from the host and a panel that comes back looking exactly as it did,
  // so the only way to learn it was never going to work was to try it.
  locked_capability_ = new QLabel(panel);
  locked_capability_->setAlignment(Qt::AlignCenter);
  locked_capability_->setWordWrap(true);
  layout->addWidget(locked_capability_);

  // Where to open it: the host's Decrypt, which is Ctrl+D (MainWindowUI.cpp,
  // decrypt_act_), and acts on this tab. The mailbox card's own words, so
  // the two say it the same way.
  auto* hint = new QLabel(
      EMailMessageCard::tr("Press %1 to decrypt it (Operations menu).")
          .arg(QKeySequence(Qt::CTRL | Qt::Key_D)
                   .toString(QKeySequence::NativeText)),
      panel);
  hint->setAlignment(Qt::AlignCenter);
  hint->setWordWrap(true);
  EMailMakeSecondary(hint);
  layout->addWidget(hint);

  return panel;
}

void EMailPageView::refresh_locked_panel() {
  locked_heading_->setText(security_state_ ==
                                   EMailSecurityState::kSIGNED_ENCRYPTED
                               ? tr("This message is encrypted and signed")
                               : tr("This message is encrypted"));

  // Who the message was ADDRESSED to is all that is knowable before it is
  // opened. Once an operation has run, the engine can say who it was actually
  // encrypted to, which is the better answer and not the same question.
  QStringList named;
  if (!recipient_rows_.isEmpty()) {
    for (const auto& row : recipient_rows_) {
      if (!row.address.isEmpty()) {
        named.append(row.address);
      } else if (!row.info.uid.isEmpty()) {
        named.append(row.info.uid);
      } else if (!row.info.key_id.isEmpty()) {
        named.append(row.info.key_id);
      }
    }
  } else {
    named = message_.to + message_.cc;
  }
  named.removeAll({});
  named.removeDuplicates();

  locked_recipients_->setText(
      named.isEmpty() ? tr("The recipients are not named in the headers.")
                      : tr("Addressed to %1").arg(named.join(", ")));

  refresh_locked_capability(named);
}

void EMailPageView::refresh_locked_capability(const QStringList& named) {
  // What the MESSAGE says, not what the headers say. A message is encrypted to
  // a key, and the key it names is usually an encryption subkey whose UID
  // address need never appear in To or Cc -- so matching addresses answered a
  // different question than the one asked, and answered it wrongly in both
  // directions: it claimed a readable message could not be opened whenever the
  // key's address differed from the header, and claimed the user held the key
  // for mail encrypted to someone else who happened to share an address.
  const auto* ciphertext = FindEncryptedCiphertextPart(tree_root_);
  if (ciphertext != nullptr) {
    const auto channel = GFGpgCurrentChannel(GFModuleSdkContext());
    const auto recipients = SniffCiphertextKeys(channel, ciphertext->data);
    if (!recipients.isEmpty()) {
      // Kept for an answer, while the bytes still say it: decrypting in place
      // takes them out of the document. Read again with the key database, as
      // which of them are the user's own is about it too.
      message_keys_ = ReplyKeysOf(channel, recipients);
      show_decrypt_capability(DescribeDecryptCapability(recipients));
      return;
    }
  }

  // Nothing could be read out of the message itself -- it is not an RFC 3156
  // encrypted message, or the engine could not parse its packets. Fall back to
  // the addresses, which is a guess, and worded as one.
  refresh_locked_capability_by_address(named);
}

void EMailPageView::show_decrypt_capability(
    const EMailDecryptCapability& capability) {
  locked_capability_->setVisible(true);

  switch (capability.verdict) {
    case EMailDecryptVerdict::kCAN_OPEN:
      gf::ui::SetLabelColor(locked_capability_, AccentColor(this, true));
      locked_capability_->setText(
          capability.holding.size() == 1
              ? tr("You hold the private key for %1, so this message can be "
                   "opened here.")
                    .arg(capability.holding.front())
              : tr("You hold private keys for %1, so this message can be "
                   "opened here.")
                    .arg(capability.holding.join(", ")));
      return;

    case EMailDecryptVerdict::kCANNOT_OPEN:
      gf::ui::SetLabelColor(locked_capability_,
                            ThemeColor(this, GF_UI_COLOR_WARNING));
      locked_capability_->setText(
          tr("This message is encrypted to keys you do not hold the private "
             "half of, so it cannot be opened on this computer."));
      return;

    case EMailDecryptVerdict::kUNKNOWN:
      gf::ui::SetLabelColor(locked_capability_, MutedColor(this));
      locked_capability_->setText(
          capability.has_hidden
              ? tr("Some recipients of this message were deliberately not "
                   "named, so there is no way to tell whether you can open it "
                   "until you try.")
              : tr("The recipients of this message cannot be read, so there is "
                   "no way to tell whether you can open it until you try."));
      return;
  }
}

void EMailPageView::refresh_locked_capability_by_address(
    const QStringList& named) {
  // The addresses this user holds the secret half for. A far weaker signal
  // than the recipient key ids above -- it can only ever be a guess, because
  // the key a message is encrypted to need not carry any of these addresses --
  // so it is reached only when the message itself could not be read, and every
  // wording below is hedged accordingly.
  // A keyring that cannot be asked reads as one with no private key: nothing
  // is said either way.
  QStringList mine;
  for (const auto& entry : gf::sdk::ListAddresses(
           GFModuleSdkContext(), GFGpgCurrentChannel(GFModuleSdkContext()),
           true)) {
    const auto address = AddressOfUid(entry);
    if (!address.isEmpty()) mine.append(address.toLower());
  }

  // Nothing knowable either way: no recipient is named, or the keyring holds
  // no private key at all. Saying something in that case would be inventing
  // an answer to a question that was not asked.
  if (named.isEmpty() || mine.isEmpty()) {
    locked_capability_->setVisible(!mine.isEmpty());
    if (!mine.isEmpty()) {
      gf::ui::SetLabelColor(locked_capability_, MutedColor(this));
      locked_capability_->setText(
          tr("The recipients are not named, so there is no way to tell "
             "whether you can open this until you try."));
    }
    return;
  }

  QStringList matched;
  for (const auto& entry : named) {
    const auto address = AddressOfUid(entry).toLower();
    if (!address.isEmpty() && mine.contains(address)) matched.append(address);
  }

  locked_capability_->setVisible(true);
  if (matched.isEmpty()) {
    gf::ui::SetLabelColor(locked_capability_,
                          ThemeColor(this, GF_UI_COLOR_WARNING));
    locked_capability_->setText(
        tr("You do not hold a private key for any of these addresses. Unless "
           "the message was also encrypted to a key that is not named here, "
           "it cannot be opened on this computer."));
    return;
  }

  gf::ui::SetLabelColor(locked_capability_, AccentColor(this, true));
  locked_capability_->setText(
      matched.size() == 1
          ? tr("You hold the private key for %1.").arg(matched.front())
          : tr("You hold private keys for %1.").arg(matched.join(", ")));
}

auto EMailPageView::AttachPublicKeyToMessage(const QByteArray& key_data,
                                    const QString& suggested_name) -> int {
  if (key_data.isEmpty()) return kEMAIL_ADD_NOT_HANDLED;

  if (!refuse_when_locked(tr("attach a public key"))) {
    return kEMAIL_ADD_REFUSED;
  }

  EMailAttachment attachment;
  attachment.filename =
      suggested_name.trimmed().isEmpty() ? "publickey.asc" : suggested_name;
  attachment.mime_type = "application/pgp-keys";
  attachment.disposition = "attachment";
  attachment.is_openpgp_key = true;
  attachment.data = key_data;

  message_.attachments.append(attachment);
  refresh_attachments();
  mark_dirty();
  return kEMAIL_ADD_DONE;
}

auto EMailPageView::AppendBodyText(const QString& text) -> int {
  if (text.isEmpty()) return kEMAIL_ADD_NOT_HANDLED;

  if (!refuse_when_locked(tr("add text to this message"))) {
    return kEMAIL_ADD_REFUSED;
  }

  // The message being composed, not the document: for a structured message
  // "put this in what I am writing" means the body and nothing else.
  body_edit_->appendPlainText(text);
  // No mark_dirty() here: the body editor's own textChanged already did it.
  return kEMAIL_ADD_DONE;
}

auto EMailPageView::refuse_when_locked(const QString& what) -> bool {
  const auto reason = content_lock();
  if (reason == EMailLockReason::kNONE) return true;

  if (reason == EMailLockReason::kFORENSIC) {
    QMessageBox::information(
        this, tr("Message Locked"),
        tr("This message is open for inspection only, so it is not possible "
           "to %1.")
            .arg(what));
    return false;
  }

  if (security_state_ == EMailSecurityState::kENCRYPTED ||
      security_state_ == EMailSecurityState::kSIGNED_ENCRYPTED) {
    QMessageBox::information(
        this, tr("Message Is Encrypted"),
        tr("Decrypt this message before trying to %1.").arg(what));
    return false;
  }

  // Signed, and therefore editable only once the signature is gone. Offered
  // rather than merely refused: the user asked to change the message, and
  // removing the signature is how that becomes possible.
  if (QMessageBox::question(
          this, tr("Message Is Signed"),
          tr("This message is signed, so it cannot be changed: an edit "
             "under a signature reads as a forgery.\n\nRemove the signature "
             "and make it an ordinary message?"),
          QMessageBox::Yes | QMessageBox::Cancel,
          QMessageBox::Cancel) == QMessageBox::Yes) {
    slot_remove_protection_layer();
  }
  return false;
}

void EMailPageView::refresh_body_view() {
  // Cleared before the body view is told anything, so the flag can only be set
  // again by the view itself saying it fell back to source.
  // apply_content_lock() runs after this function in LoadFromSource() and is
  // what puts the sentence on screen.
  body_is_html_ = false;

  // The plain-text part is the body whenever the message has one, and the
  // choice is the message's own rather than a mode the user picks. Only a
  // message that offers nothing but HTML falls through to its source, which
  // is read-only: this workspace composes plain text and nothing else.
  const auto* body = SelectBodyPart(tree_root_, false);
  const bool html_only = body != nullptr && body->content_type == "text/html";

  // Only offered for a message that parsed: there is nothing to reply to in a
  // draft the user is still typing.
  // Whether this document came from SOMEONE ELSE, which is the only thing
  // Reply and Forward mean. Deliberately not "does it currently parse as
  // MIME": a draft parses the moment anything serializes it -- opening the
  // Structure, Security or Headers tab is enough -- and gating on that made
  // these three switch themselves on partway through writing a message, with
  // nothing to reply to.
  // Which actions are on the row, and which are in More, follows what the
  // document is: a received message is answered, a draft is sent. Neither
  // shows the other's actions greyed out; see EMailActionBar().
  //
  // Read-only is offered only where it CHANGES something. What it uniquely
  // does, and only on a plain received message: it locks the Raw Source tab
  // outright, and it stops SaveToSource() rebuilding the message -- which
  // for a message whose HEADERS are the evidence (a forged Received chain,
  // say) is the point. On a signed or encrypted message content_lock()
  // already protects it, so there the lock is simply not offered.
  refresh_send_state();
  apply_action_bar();

  // Ciphertext is not text the user can read or edit, so it is not offered as
  // either. Deliberately after the block above: Reply and Forward derive a new
  // message and never touch this one, so they stay available on a message that
  // cannot be read.
  const bool locked = security_state_ == EMailSecurityState::kENCRYPTED ||
                      security_state_ == EMailSecurityState::kSIGNED_ENCRYPTED;
  if (locked) {
    refresh_locked_panel();
    body_view_->Clear();
    html_view_.Destroy();
    body_stack_->setCurrentIndex(2);
    return;
  }

  if (!html_only) {
    body_view_->Clear();
    html_view_.Destroy();
    body_stack_->setCurrentIndex(0);
    return;
  }

  // The source is set either way: it is what body_is_html_ comes from, and
  // what is shown again the moment the formatted view is closed or lost.
  body_view_->SetBody(body);
  if (show_rendered_ && show_rendered_body(body)) {
    body_stack_->setCurrentIndex(3);
    return;
  }
  html_view_.Clear();
  body_stack_->setCurrentIndex(1);
}

auto EMailPageView::show_rendered_body(const EMailPart* body) -> bool {
  if (gf::ui::HtmlViewAvailability() != gf::ui::HtmlViewStatus::kOK) {
    return false;
  }
  if (!html_view_.IsLive()) {
    gf::ui::HtmlView::Handlers handlers;
    handlers.loaded = [this](bool shown) {
      if (!shown) fall_back_to_source();
    };
    handlers.lost = [this]() { fall_back_to_source(); };
    if (html_view_.Create(*this, rendered_slot_, std::move(handlers)) !=
        gf::ui::HtmlViewStatus::kOK) {
      return false;
    }
  }

  // The inline images, which is all a part may be: the Host drops anything
  // else, and anything over its limits.
  QList<gf::ui::HtmlPart> parts;
  std::function<void(const EMailPart&)> collect = [&](const EMailPart& part) {
    if (!part.is_multipart && !part.content_id.isEmpty() &&
        part.content_type.startsWith(u"image/")) {
      parts.append({part.content_id, part.content_type, part.data});
    }
    for (const auto& child : part.children) collect(child);
  };
  collect(tree_root_);

  // Decoded by the part's own charset, through the same conversion the
  // source view and ExtractParts use: the formatted view shows the words the
  // sender wrote, where the source view shows the octets.
  const auto text =
      QString::fromUtf8(TextPartToUtf8(body->data, body->charset));
  return html_view_.Load(text, parts) == gf::ui::HtmlViewStatus::kOK;
}

void EMailPageView::fall_back_to_source() {
  // Queued: this is reached from inside the view's own event, and the view
  // is about to be, or has just been, taken down by the Host.
  QMetaObject::invokeMethod(
      this,
      [this]() {
        show_rendered_ = false;
        html_view_.Destroy();
        refresh_body_view();
        apply_content_lock();
      },
      Qt::QueuedConnection);
}

void EMailPageView::apply_render_toggle(bool locked) {
  if (render_toggle_ == nullptr) return;
  const auto status = gf::ui::HtmlViewAvailability();
  const bool restart = status == gf::ui::HtmlViewStatus::kRESTART_REQUIRED;
  const bool offered = !locked && body_is_html_ &&
                       (status == gf::ui::HtmlViewStatus::kOK || restart);
  render_toggle_->setVisible(offered);
  if (!offered) return;
  render_toggle_->setEnabled(!restart);
  if (restart) {
    render_toggle_->setText(tr("Restart to Show Preview"));
    render_toggle_->setToolTip(
        tr("The message preview was just installed. Restart GpgFrontend to "
           "use it."));
    return;
  }
  render_toggle_->setText(show_rendered_ ? tr("Show Source")
                                         : tr("Show Preview"));
  render_toggle_->setToolTip(QString());
}

void EMailPageView::refresh_security() {
  QStringList addresses;
  addresses += message_.to;
  addresses += message_.cc;
  addresses += message_.bcc_header;
  addresses += compose_.bcc;
  if (!message_.from.isEmpty()) addresses.append(message_.from);

  const auto findings = tree_root_.content_type.isEmpty()
                            ? QList<EMailFinding>{}
                            : InspectMessage(message_, tree_root_, regions_,
                                             cached_verification_.verdicts);

  security_view_->SetMessage(
      security_state_, regions_, cached_verification_.signatures,
      recipient_rows_, addresses, message_.from,
      GFGpgCurrentChannel(GFModuleSdkContext()), findings,
      cached_verification_.state, !message_key_parts().isEmpty());
}

/**
 * @brief Whether this message could go out, and if not, what to fix.
 *
 * Every refusal names the one thing standing in the way. A disabled control
 * that will not say why is the same dead end as a hidden one -- the user knows
 * something is wrong and not what -- so the reason goes in the tooltip, which
 * is where a disabled button can still speak.
 */
auto EMailPageView::eventFilter(QObject* watched, QEvent* event) -> bool {
  if (event->type() == QEvent::FocusIn &&
      (watched == from_edit_ || watched == to_edit_ || watched == cc_edit_ ||
       watched == bcc_edit_)) {
    install_address_hints();
  }
  return QWidget::eventFilter(watched, event);
}

/**
 * @brief Turns one action off without taking it away.
 *
 * A control that vanishes leaves the user hunting for a feature; one that is
 * merely grey leaves them guessing why. Neither is necessary: the button stays
 * where it is and its tooltip says what is missing, which is the only thing a
 * disabled control can still do.
 */
void EMailPageView::set_action_available(QAction* action, bool available,
                                         const QString& why) {
  if (action == nullptr) return;

  // Captured on first use rather than at construction, so this cannot fall out
  // of step with whatever wording make_command() gave the action.
  if (!action_tooltips_.contains(action)) {
    action_tooltips_.insert(action, action->toolTip());
  }

  action->setEnabled(available);
  action->setToolTip(available ? action_tooltips_.value(action) : why);
}

auto EMailPageView::PreferredSigner() const -> QString {
  // The key of whoever this tab sends as, and only when it can sign here: the
  // picker opens with it ticked. An empty From is the account's own address,
  // so a Sign with no key chosen signs as the account and From follows.
  const auto identity = tab_identity();
  if (!identity.has_value() || identity->key_state != MailKeyState::kOK) {
    return {};
  }
  return identity->key;
}

auto EMailPageView::tab_identity() const -> std::optional<MailIdentity> {
  return tab_identity(
      EMailLoadSenders(GFGpgCurrentChannel(GFModuleSdkContext())));
}

auto EMailPageView::tab_identity(const EMailSenders& senders) const
    -> std::optional<MailIdentity> {
  return MailTabIdentity(senders.identities, from_edit_->text(),
                         origin_.has_value() ? origin_->account_id : QString(),
                         senders.default_id, senders.keyring);
}

void EMailPageView::refresh_from_identity() {
  if (from_choose_act_ == nullptr) return;
  // Only a message being written has a sender to choose or to warn about: a
  // received one is from somebody else, even when nothing locks its fields.
  const bool editable =
      content_lock() == EMailLockReason::kNONE && is_being_written();
  from_choose_act_->setVisible(editable);
  identity_timer_->stop();

  QStringList warnings;
  if (editable) {
    const auto senders =
        EMailLoadSenders(GFGpgCurrentChannel(GFModuleSdkContext()));
    const auto identity = tab_identity(senders);
    if (identity.has_value()) {
      if (identity->key_state == MailKeyState::kUNUSABLE) {
        warnings.append(
            tr("The signing key chosen for this address cannot be used here: "
               "%1. "
               "Choose another key when signing, or change it in the account "
               "settings.")
                .arg(MailKeyProblemText(identity->problem)));
      }
      const auto health =
          MailCheckIdentity(*identity, senders.identities, senders.keyring,
                            QDateTime::currentDateTime());
      if (health.expires_soon.has_value()) {
        warnings.append(
            tr("The signing key for this address expires on %1. Extend its "
               "expiry date before then to keep signing with it.")
                .arg(QLocale().toString(health.expires_soon->date(),
                                        QLocale::LongFormat)));
      }
      if (health.self_unreadable) {
        warnings.append(
            tr("This account also encrypts to your own key, but no key of "
               "yours for this address can be encrypted to here. You will not "
               "be able to read what you send."));
      }
    }
  }
  from_warning_act_->setVisible(!warnings.isEmpty());
  from_warning_act_->setToolTip(warnings.join("\n\n"));
}

auto EMailPageView::is_being_written() const -> bool {
  return !document_is_received_ || loaded_without_id_;
}

void EMailPageView::show_identity_menu() {
  if (content_lock() != EMailLockReason::kNONE || !is_being_written()) {
    return;
  }

  const auto senders =
      EMailLoadSenders(GFGpgCurrentChannel(GFModuleSdkContext()));
  const auto current = tab_identity(senders);

  QMenu menu(this);
  if (senders.identities.isEmpty()) {
    menu.addAction(tr("No mail account is set up"))->setEnabled(false);
  }
  QString account_id = senders.identities.isEmpty()
                           ? QString()
                           : senders.identities.front().account_id;
  for (const auto& identity : senders.identities) {
    // One block per account, its own address first.
    if (identity.account_id != account_id) {
      account_id = identity.account_id;
      menu.addSeparator();
    }

    QStringList notes;
    if (identity.source == MailIdentity::Source::kALIAS) {
      notes.append(tr("alias"));
    } else if (identity.source == MailIdentity::Source::kKEY_UID) {
      notes.append(tr("on your key"));
    }
    if (identity.key_state == MailKeyState::kNONE) {
      notes.append(tr("no key"));
    } else if (identity.key_state == MailKeyState::kUNUSABLE) {
      notes.append(
          tr("key not usable: %1").arg(MailKeyProblemText(identity.problem)));
    }
    auto text = identity.Label();
    if (!notes.isEmpty()) text += u"  ("_s + notes.join(u", "_s) + u")"_s;

    // Every one can be chosen: From is an address, and Sign asks for a key.
    // A name may hold "&", which a menu would take for a shortcut mark.
    auto* action = menu.addAction(EMailMenuText(text));
    if (identity.key_state == MailKeyState::kUNUSABLE) {
      action->setIcon(QIcon(kEMailIconCaveat));
    }
    action->setCheckable(true);
    action->setChecked(
        current.has_value() && current->account_id == identity.account_id &&
        current->address.compare(identity.address, Qt::CaseInsensitive) == 0);
    connect(action, &QAction::triggered, this,
            [this, label = identity.Label()]() {
              if (content_lock() != EMailLockReason::kNONE) return;
              from_edit_->setText(label);
              mark_dirty();
              refresh_from_identity();
            });
  }
  menu.exec(from_edit_->mapToGlobal(QPoint(0, from_edit_->height())));
}

void EMailPageView::prefill_from() {
  if (content_lock() != EMailLockReason::kNONE) return;
  if (!from_edit_->text().trimmed().isEmpty()) return;
  const auto identity = tab_identity();
  if (!identity.has_value() || identity->key_state != MailKeyState::kOK) {
    return;
  }
  from_edit_->setText(identity->Label());
}

void EMailPageView::select_recipient_keys() {
  const auto addresses = AddressesIn(from_edit_->text()) +
                         AddressesIn(to_edit_->text()) +
                         AddressesIn(cc_edit_->text());
  if (addresses.isEmpty()) return;

  const auto channel = GFGpgCurrentChannel(GFModuleSdkContext());
  const auto pick =
      EMailPickRecipientKeys(AddressKeysOf(LiveKeyring(channel), addresses));
  if (pick.ambiguous_offer.isEmpty()) {
    apply_recipient_keys(channel, pick.fingerprints, pick.missing);
    return;
  }

  // Which of several keys someone reads their mail with is theirs to know,
  // not ours to guess: only those keys are offered, none ticked.
  gf::cmd::host::KeysPick::Args args;
  args.channel = channel;
  args.offer = pick.ambiguous_offer;
  QPointer<EMailPageView> self(this);
  const auto asked = Commands().Invoke<gf::cmd::host::KeysPick>(
      args, this,
      [self, channel,
       pick](const gf::cmd::Outcome<gf::cmd::host::KeysPick::Result>& r) {
        if (self.isNull() || !r.Ok() || !r.value.picked) return;
        auto fingerprints = pick.fingerprints;
        for (const auto& fpr : r.value.fingerprints) {
          if (!fingerprints.contains(fpr, Qt::CaseInsensitive)) {
            fingerprints.append(fpr);
          }
        }
        self->apply_recipient_keys(channel, fingerprints, pick.missing);
      });
  if (!asked.Ok())
    apply_recipient_keys(channel, pick.fingerprints, pick.missing);
}

void EMailPageView::apply_recipient_keys(int channel,
                                         const QStringList& fingerprints,
                                         const QStringList& missing) {
  QPointer<EMailPageView> self(this);
  const auto report = [self, missing](bool applied, int checked) {
    if (self.isNull()) return;
    if (!applied) {
      QMessageBox::information(
          self, tr("Select Keys"),
          tr("The Key ToolBox shows another key database. Switch back to it "
             "and try again."));
      return;
    }
    if (!missing.isEmpty()) {
      QMessageBox::information(
          self, tr("Select Keys"),
          tr("%n key(s) selected.", nullptr, checked) + u"\n\n"_s +
              tr("No usable key was found for: %1").arg(missing.join(u", "_s)));
      return;
    }
    QToolTip::showText(self->select_keys_button_->mapToGlobal(
                           self->select_keys_button_->rect().bottomLeft()),
                       tr("%n key(s) selected.", nullptr, checked),
                       self->select_keys_button_);
  };

  // Nothing to tick: the user's own selection is left as it was.
  if (fingerprints.isEmpty()) {
    report(true, 0);
    return;
  }

  const auto asked = Commands().Invoke<gf::cmd::host::KeysSetChecked>(
      {static_cast<qint64>(channel), fingerprints}, this,
      [report](
          const gf::cmd::Outcome<gf::cmd::host::KeysSetChecked::Result>& r) {
        if (!r.Ok()) return;
        report(r.value.applied, static_cast<int>(r.value.checked));
      });
  if (!asked.Ok()) report(false, 0);
}

void EMailPageView::refresh_send_state() {
  // Read straight off the widgets rather than through collect_fields(). This
  // runs on every keystroke, and collect_fields() copies the entire body and
  // writes into message_ -- neither of which a button's enabled state has any
  // business doing.
  const auto from = from_edit_->text().trimmed();
  const auto to = EntriesIn(to_edit_->text());
  const auto cc = EntriesIn(cc_edit_->text());
  const auto bcc = EntriesIn(bcc_edit_->text());
  const auto subject = subject_edit_->text().trimmed();

  select_keys_button_->setEnabled(!from.isEmpty() || !to.isEmpty() ||
                                  !cc.isEmpty());

  QString blocker;

  if (!EMailSendDialog::HasUsableAccount()) {
    // First, because it is the only one the user cannot fix by typing. Said as
    // the setup step it is rather than as a fault in the message.
    blocker =
        tr("No mail account is set up yet. Add one in Settings, under Mail "
           "Accounts, and this message can be sent.");
  } else if (from.isEmpty()) {
    blocker = tr("Fill in who this message is from.");
  } else if (!MailIsPlausibleAddress(from)) {
    blocker = tr("The From address does not look like an e-mail address.");
  } else if (to.isEmpty() && cc.isEmpty() && bcc.isEmpty()) {
    blocker = tr("Add at least one recipient.");
  } else if (subject.isEmpty()) {
    blocker = tr("Give this message a subject.");
  } else {
    // Every recipient, across all three fields: one bad address in Cc stops
    // the message just as surely as a bad one in To, and finding out at the
    // server is finding out too late.
    for (const auto& list : {to, cc, bcc}) {
      for (const auto& address : list) {
        if (MailIsPlausibleAddress(address)) continue;
        blocker =
            tr("This does not look like an e-mail address: %1").arg(address);
        break;
      }
      if (!blocker.isEmpty()) break;
    }
  }

  set_action_available(send_act_, blocker.isEmpty(), blocker);
}

/**
 * @brief The keyring's addresses, offered as you type.
 *
 * A hint and nothing more. That an address is offered means the keyring has
 * seen it; it is not a claim that a usable key exists for it, still less that
 * the key belongs to whoever the name says. Anything acting on the choice
 * resolves it properly through the security view.
 */
void EMailPageView::install_address_hints() {
  const auto channel = GFGpgCurrentChannel(GFModuleSdkContext());
  if (channel == hints_channel_) return;
  hints_channel_ = channel;

  const auto addresses = [channel](bool secret_only) {
    return gf::sdk::ListAddresses(GFModuleSdkContext(), channel, secret_only);
  };

  // From is one identity, so it completes against what the user can send AS.
  // The configured mail accounts come FIRST and the keyring second: an account
  // is an address this program can actually send through, whereas a secret key
  // is only an identity it could sign as. When the two name the same address
  // the account's wording wins, because that is the one the user typed into
  // Settings.
  QStringList senders;
  QSet<QString> seen;
  const auto remember = [&senders, &seen](const QString& entry) {
    const auto address = MailAddressOnly(entry).toLower();
    if (address.isEmpty() || seen.contains(address)) return;
    seen.insert(address);
    senders.append(entry);
  };

  // Every address the accounts send as -- own, alias, and the others on the
  // account's key -- in the order the From drop-down shows them.
  for (const auto& identity : EMailLoadSenders(channel).identities) {
    remember(identity.Label());
  }
  for (const auto& entry : addresses(true)) remember(entry);

  InstallAddressCompleter(from_edit_, senders, false);

  const auto known = addresses(false);
  for (auto* edit : {to_edit_, cc_edit_, bcc_edit_}) {
    InstallAddressCompleter(edit, known, true);
  }
}

auto EMailPageView::security_badge() const -> EMailBadgeState {
  // Structure AND cryptography. The badge used to be derived from structure
  // alone, so a multipart/signed whose signature part held forty bytes of
  // garbage read as "Signed", in the same accent colour as a verified one,
  // and nothing on the message surface ever contradicted it.
  //
  // Quoted, never recomputed: a verification produced this, and the status
  // report quotes the same one. Deriving a second opinion here is exactly how
  // this surface came to call a message forged while the report called it
  // verified.
  if (cached_verification_.state != EMailVerifyState::kNOT_ATTEMPTED) {
    return cached_verification_.overall;
  }

  // Nothing has verified this document. Structure is all that can honestly be
  // said about it, which is what this answers with an empty result.
  return DeriveSecurityBadge(security_state_, EMailVerifyState::kNOT_ATTEMPTED,
                             {}, message_.from);
}

void EMailPageView::paint_security_button() {
  // Colour only. Split from refresh_security_button() because that one also
  // rebuilds the menu and announces that the available operations changed,
  // and a theme change must not claim either of those happened.
  QColor colour = MutedColor(this);
  switch (ToneForBadge(security_badge())) {
    case EMailBadgeTone::kGOOD:
      colour = AccentColor(this, true);
      break;
    case EMailBadgeTone::kWARN:
      colour = gf::ui::WarningColor(this);
      break;
    case EMailBadgeTone::kDANGER:
      colour = EMailToneColor(this, EMailTone::kDANGER);
      break;
    case EMailBadgeTone::kMUTED:
      break;
  }

  auto palette = security_button_->palette();
  palette.setColor(QPalette::ButtonText, colour);
  security_button_->setPalette(palette);
}

void EMailPageView::refresh_security_button() {
  const bool encrypted =
      security_state_ == EMailSecurityState::kENCRYPTED ||
      security_state_ == EMailSecurityState::kSIGNED_ENCRYPTED;

  // The wording is the one rule in EMailSecurityStatus(), so what the row says
  // about a message is checked, not merely written down here.
  const auto status = EMailSecurityStatus(security_badge(), encrypted);
  const auto& text = status.text;
  const auto& icon = status.icon;

  // Always shown, including on a tab the user is still composing: it says
  // what the message IS, and an empty draft is honestly "not signed or
  // encrypted", which is what the kPLAIN branch above already says. Sign and
  // Encrypt are the host's, in the Operations menu.
  security_button_->setVisible(true);

  security_button_->setIcon(QIcon(icon));
  paint_security_button();

  // The button keeps the whole wording and draws as much of it as it was given
  // room for, so narrowing the window never loses what the message is.
  static_cast<ElidingToolButton*>(security_button_)->SetFullText(text);
  // Always the whole wording, however little of it is on screen.
  security_button_->setToolTip(text);
  rebuild_security_menu();

  // What this message is has just been (re)decided, and with it what can be
  // done to it. The menu bar is driven from the same answer.
  emit SignalCryptoOperationsChanged();
}

auto EMailPageView::AvailableCryptoOperations() -> QStringList {
  // What the menu bar may offer for the message as it stands.
  //
  // Structure decides this, because structure is what the operations
  // themselves require: VerifyEMLData refuses anything that is not
  // multipart/signed and DecryptEMLData anything that is not
  // multipart/encrypted, both before any cryptography happens. Offering an
  // operation that is going to be refused on those grounds turns a menu into
  // a guessing game and answers a mistake with a security report.
  //
  // There is no inline-OpenPGP path here: an armored block sitting in a body
  // is not something this module's handlers accept, so a plain message really
  // does have nothing to decrypt or verify.
  QStringList reading;
  QStringList producing;

  switch (security_state_) {
    case EMailSecurityState::kPLAIN:
      producing << "sign" << "encrypt" << "encrypt_sign";
      break;

    case EMailSecurityState::kSIGNED:
      reading << "verify";
      // Signing again, or wrapping the signed message in encryption, are both
      // ordinary things to do to a signed message -- neither touches the
      // content the existing signature covers.
      producing << "sign" << "encrypt" << "encrypt_sign";
      break;

    case EMailSecurityState::kENCRYPTED:
    case EMailSecurityState::kSIGNED_ENCRYPTED:
      // Nothing else can be done with a message nobody has read yet. Signing
      // or re-encrypting ciphertext says nothing about what is inside it.
      reading << "decrypt" << "decrypt_verify";
      break;

    case EMailSecurityState::kMALFORMED_PGP:
      // It claims to be OpenPGP and is not quite. Both are offered because
      // the refusal is itself the diagnosis, and it names what is wrong.
      reading << "verify" << "decrypt";
      break;
  }

  // A document locked for inspection does not change, and every operation
  // that PRODUCES a message rewrites this tab. Reading one does not, by the
  // same rule that keeps Reply and Forward available on a forensic message.
  return forensic_ ? reading : reading + producing;
}

void EMailPageView::rebuild_security_menu() {
  security_menu_->clear();

  // What this message IS, and what can be looked up about it. Every OpenPGP
  // operation on it is in the host's Operations menu and toolbar, which act
  // on this tab; a second set of them in here would be a second way to start
  // each, under rules of its own.
  //
  // Each of these items is a question -- what signed this, who is it
  // encrypted to -- and answering it by opening a pane and leaving the user to
  // find the row themselves answers a different, easier question.
  const auto show_details = [this](const QString& section) {
    if (security_view_ == nullptr) return;
    // Opened and brought up to date BEFORE the reveal: the refresh rebuilds
    // the tree, and a rebuild after the scroll throws the row away.
    open_details(section);
  };

  // Taking a signature off is a modification; forensic mode forbids it,
  // exactly as it forbids every other edit in place.
  const bool may_modify = !forensic_;

  switch (security_state_) {
    case EMailSecurityState::kPLAIN:
      break;

    case EMailSecurityState::kSIGNED: {
      auto* details = security_menu_->addAction(tr("Signature Details..."));
      connect(details, &QAction::triggered, this,
              [show_details]() { show_details(kSectionSignatures); });
      security_menu_->addSeparator();
      auto* remove = security_menu_->addAction(tr("Remove Signature..."));
      remove->setEnabled(may_modify);
      connect(remove, &QAction::triggered, this,
              &EMailPageView::slot_remove_protection_layer);
      break;
    }

    case EMailSecurityState::kENCRYPTED: {
      auto* details = security_menu_->addAction(tr("Encryption Details..."));
      connect(details, &QAction::triggered, this,
              [show_details]() { show_details(kSectionRecipients); });
      break;
    }

    case EMailSecurityState::kSIGNED_ENCRYPTED: {
      auto* details = security_menu_->addAction(tr("Details..."));
      connect(details, &QAction::triggered, this,
              [show_details]() { show_details(kSectionSignatures); });

      auto* remove = security_menu_->addAction(tr("Remove Signature..."));
      // Only a signature this view can actually see can be lifted off. When
      // the signing is outside the ciphertext there is one; when it is inside,
      // there is nothing here to remove until the message is decrypted.
      QByteArray probe;
      const bool removable =
          UnwrapProtectedLayer(tree_root_, last_source_, probe) ==
          EMailUnwrapResult::kOK;
      remove->setEnabled(may_modify && removable);
      if (!removable) {
        remove->setToolTip(tr("Decrypt this message first."));
      }
      connect(remove, &QAction::triggered, this,
              &EMailPageView::slot_remove_protection_layer);
      break;
    }

    case EMailSecurityState::kMALFORMED_PGP: {
      auto* details =
          security_menu_->addAction(tr("What Is Wrong With This Message?"));
      connect(details, &QAction::triggered, this,
              [show_details]() { show_details(kSectionFindings); });
      break;
    }
  }

  // Nothing to look up about a plain message: the badge is then only a label.
  security_button_->setMenu(security_menu_->isEmpty() ? nullptr
                                                      : security_menu_);
}

void EMailPageView::slot_remove_protection_layer() {
  if (forensic_) return;

  QByteArray out;
  const auto result = UnwrapProtectedLayer(tree_root_, last_source_, out);

  switch (result) {
    case EMailUnwrapResult::kNOT_SUPPORTED:
      QMessageBox::information(
          this, tr("Signature Not Reachable"),
          tr("The signature is inside the encrypted part of this message. "
             "Decrypt it first."));
      return;
    case EMailUnwrapResult::kNOT_PROTECTED:
      QMessageBox::information(this, tr("Nothing to Remove"),
                               tr("This message carries no signature."));
      return;
    case EMailUnwrapResult::kMALFORMED:
      QMessageBox::warning(
          this, tr("Cannot Remove the Signature"),
          tr("This message does not follow RFC 3156 closely enough to take "
             "its signature off safely. Edit the raw source instead."));
      return;
    case EMailUnwrapResult::kOK:
      break;
  }

  if (QMessageBox::warning(
          this, tr("Remove Signature"),
          tr("Remove the signature from this message?\n\nThe signature is "
             "discarded and the message becomes an ordinary, unsigned one. "
             "The message itself is kept exactly as it is. This cannot be "
             "undone."),
          QMessageBox::Yes | QMessageBox::Cancel,
          QMessageBox::Cancel) != QMessageBox::Yes) {
    return;
  }

  // These bytes came out of the original document rather than being built from
  // the fields, and they have to reach the host exactly as they are.
  pending_replacement_ = out;

  LoadFromSource(out);

  // LoadFromSource() ends clean, but the host has not been given these bytes
  // yet. Set directly rather than through mark_dirty(), which would also mark
  // the inspection tabs stale -- they already describe exactly this document.
  dirty_ = true;
  inspection_stale_ = false;
  emit SignalContentModified();
}

void EMailPageView::refresh_fields() {
  from_edit_->setText(message_.from);
  to_edit_->setText(message_.to.join("; "));
  cc_edit_->setText(message_.cc.join("; "));
  // A received message almost never carries a Bcc header; when it does, that
  // is worth showing. Anything the user types here is compose state and is
  // deliberately not written back into the document.
  bcc_edit_->setText(!message_.bcc_header.isEmpty()
                         ? message_.bcc_header.join("; ")
                         : compose_.bcc.join("; "));
  subject_edit_->setText(message_.subject);
  body_edit_->setPlainText(QString::fromUtf8(message_.body));

  // Collapsing these rows is about the common case of not using them. A
  // message that actually has a Cc or Bcc must not have it hidden.
  if (!message_.cc.isEmpty() || !message_.bcc_header.isEmpty() ||
      !compose_.bcc.isEmpty()) {
    set_cc_bcc_visible(true);
  }
}

void EMailPageView::collect_fields() {
  message_.from = from_edit_->text().trimmed();
  message_.to = EntriesIn(to_edit_->text());
  message_.cc = EntriesIn(cc_edit_->text());
  // Straight into compose state, never into the message. The serializer has
  // no way to write a Bcc header, so this is the only place it can live.
  compose_.bcc = EntriesIn(bcc_edit_->text());
  message_.subject = subject_edit_->text();
  message_.body = body_edit_->toPlainText().toUtf8();

  // The identity is decided HERE, the first time this document is collected
  // with a sender on it -- not at send time.
  //
  // Send time is too late for anything that gets protected first. Encrypting
  // or signing freezes the message into octets that must never be touched
  // again, so an identifier that is not already inside them can never be added
  // afterwards: that is exactly why an encrypted message used to go out with
  // no Message-ID and no copy that could be found in Sent.
  //
  // Minted once and kept, rather than per serialization: BuildMimeEML is
  // called for every draft save, and a fresh identifier each time would give
  // the message a different identity in every copy of it that exists.
  if (message_.message_id.trimmed().isEmpty()) {
    const auto sender = MailAddressOnly(message_.from);
    if (!sender.isEmpty()) message_.message_id = MailGenerateMessageId(sender);
  }
}

void EMailPageView::refresh_attachments() {
  attachment_list_->clear();

  bool any_unsigned = false;
  bool any_signed_info = false;

  for (const auto& att : message_.attachments) {
    auto* item = new QTreeWidgetItem(attachment_list_);
    item->setText(kColName,
                  SanitizeAttachmentFileName(att.filename, att.mime_type));

    // A key is not a document and the action it affords is a different one, so
    // telling them apart should not take a reading of the type column.
    item->setIcon(kColName,
                  QIcon(att.is_openpgp_key ? kEMailIconKey : kEMailIconFile));

    // Type and size describe the name; they are not values in their own right.
    item->setText(kColType, att.mime_type);
    EMailSetCellTone(item, kColType, EMailTone::kMUTED, this);
    item->setText(kColSize, HumanSize(att.data.size()));
    EMailSetCellTone(item, kColSize, EMailTone::kMUTED, this);
    item->setTextAlignment(kColSize, Qt::AlignRight | Qt::AlignVCenter);

    if (att.inside_signed_part) {
      // inside_signed_part is set while PARSING: it says the part sits within
      // a multipart/signed subtree, not that anything verified. Saying
      // "signed" in green on that basis is the attachment-row version of the
      // badge bug -- a part inside a subtree whose signature is forged, or
      // whose key is missing, was labelled exactly like a checked one.
      //
      // So the claim is only as strong as what has actually been checked --
      // and it is the SAME answer the badge and the status report quote,
      // because all three read the one verification rather than each working
      // something out for itself.
      const auto badge = security_badge();
      // Under a partial signature the parts that ARE covered still carry
      // good signatures; the warning is about the parts beside them.
      if (badge == EMailBadgeState::kSIGNED_GOOD ||
          badge == EMailBadgeState::kSIGNED_PARTIAL) {
        item->setText(kColSigned, tr("signed"));
        EMailSetCellTone(item, kColSigned, EMailTone::kGOOD, this);
      } else if (badge == EMailBadgeState::kSIGNED_UNVERIFIED) {
        item->setText(kColSigned, tr("signed, not checked"));
        EMailSetCellTone(item, kColSigned, EMailTone::kMUTED, this);
      } else if (badge == EMailBadgeState::kSIGNED_ERROR) {
        // The check ran and could not answer. Saying "not good" here would
        // report an inconclusive check as evidence against the part.
        item->setText(kColSigned, tr("signed, could not be checked"));
        EMailSetCellTone(item, kColSigned, EMailTone::kWARN, this);
      } else {
        // The signature covering it came back bad, unknown or mismatched.
        // Whatever the Security tab says about that signature is what this
        // part is worth, and it is not a green tick.
        item->setText(kColSigned, tr("signature not good"));
        EMailSetCellTone(item, kColSigned,
                         ToneForBadge(badge) == EMailBadgeTone::kDANGER
                             ? EMailTone::kDANGER
                             : EMailTone::kWARN,
                         this);
      }
      any_signed_info = true;
    } else {
      // Not painted red: nothing here is broken and nothing is irreversible.
      // The part simply arrived without the signature vouching for it, which
      // is a caveat rather than an alarm.
      item->setText(kColSigned, tr("unsigned"));
      EMailSetCellTone(item, kColSigned, EMailTone::kWARN, this);
      any_unsigned = true;
    }

    // The name as it arrived, in full, so a sanitized display name never hides
    // what the sender actually sent.
    item->setToolTip(kColName, att.filename);
  }

  // Only say it when it means something: before a verify has run nothing is
  // marked signed, and claiming everything is unsigned would be noise.
  const bool meaningful = any_unsigned && any_signed_info;
  unsigned_notice_->setVisible(meaningful);
  if (meaningful) {
    unsigned_notice_->setText(
        tr("Some parts are outside the signed section of this message. "
           "They are not covered by the signature and could have been added "
           "by anyone."));
  }

  const bool has_any = !message_.attachments.isEmpty();
  attachment_heading_->setText(attachment_summary());

  // "Signed" is only an answer on a message that was received and verified.
  // While composing, nothing has been signed yet and a column of "no" would
  // be alarming rather than informative.
  attachment_list_->setColumnHidden(kColSigned, !any_signed_info);

  // Grow with the content instead of always reserving the maximum: a single
  // attachment should not claim the same space as eight.
  if (has_any) {
    const auto row_height = attachment_list_->sizeHintForRow(0) > 0
                                ? attachment_list_->sizeHintForRow(0)
                                : 20;
    const auto header_height = attachment_list_->header()->height();
    const auto wanted =
        header_height +
        row_height * static_cast<int>(message_.attachments.size()) + 8;
    // Capped against the page rather than against a constant. A fixed 160px
    // meant a message with a dozen parts scrolled a box four rows tall no
    // matter how much room the window had; a third of the page is the same
    // restraint expressed as a share of what is actually available.
    const auto ceiling = qMax(kMinAttachmentHeight, height() / 3);
    attachment_list_->setFixedHeight(qMin(wanted, ceiling));
  }

  attachment_list_->resizeColumnToContents(kColType);
  attachment_list_->resizeColumnToContents(kColSize);
  if (any_signed_info) attachment_list_->resizeColumnToContents(kColSigned);
  slot_selection_changed();
}

auto EMailPageView::attachment_summary() const -> QString {
  const auto count = static_cast<int>(message_.attachments.size());
  if (count == 0) return {};
  if (count == 1) {
    // Complete on its own: name, size and type, so one part never needs the
    // table to be told apart.
    const auto& att = message_.attachments.first();
    return tr("%1 · %2 · %3")
        .arg(SanitizeAttachmentFileName(att.filename, att.mime_type),
             HumanSize(att.data.size()), att.mime_type);
  }
  qint64 total = 0;
  for (const auto& att : message_.attachments) total += att.data.size();
  return tr("%1 files · %2").arg(count).arg(HumanSize(total));
}

auto EMailPageView::attachment_list_open() const -> bool {
  return attachments_expanded_ && !message_.attachments.isEmpty();
}

auto EMailPageView::attachment_target_rows() const -> QList<int> {
  QList<int> selected;
  for (auto* item : attachment_list_->selectedItems()) {
    selected.append(attachment_list_->indexOfTopLevelItem(item));
  }
  // The section's own decision, not the widget's visibility: a list inside a
  // hidden raw-source page is still the list the user left open.
  return EMailAttachmentTargets(static_cast<int>(message_.attachments.size()),
                                selected, attachment_list_open());
}

void EMailPageView::apply_attachment_bar() {
  if (attachment_box_ == nullptr) return;
  const auto locked = content_lock() != EMailLockReason::kNONE;
  const auto s = EMailAttachmentBar(
      {static_cast<int>(message_.attachments.size()),
       static_cast<int>(attachment_list_->selectedItems().size()), !locked,
       attachments_expanded_});

  attachment_box_->setVisible(s.section_visible);
  attachment_list_->setVisible(s.list_visible);

  // The menu is the one place the operations are. What cannot apply in this
  // mode is left out; what applies but has nothing chosen is greyed.
  attachment_open_act_->setVisible(s.show_open);
  attachment_save_act_->setVisible(s.show_save);
  attachment_save_all_act_->setVisible(s.show_save_all);
  attachment_edit_separator_->setVisible(s.show_attach || s.show_remove);
  attachment_attach_act_->setVisible(s.show_attach);
  attachment_remove_act_->setVisible(s.show_remove);
  attachment_open_act_->setEnabled(s.can_open);
  attachment_save_act_->setEnabled(s.can_save);
  attachment_save_all_act_->setEnabled(s.can_save_all);
  attachment_attach_act_->setEnabled(s.can_attach);
  attachment_remove_act_->setEnabled(s.can_remove);

  attachment_toggle_->setVisible(s.toggle_visible);
  attachment_toggle_->setText(s.list_visible ? tr("Collapse") : tr("Expand"));
  attachment_toggle_->setToolTip(s.list_visible ? tr("Show only the summary")
                                                : tr("Show every attachment"));
  attachment_toggle_->setIcon(EMailChevronIcon(palette(), !s.list_visible));

  // The row's Attachments menu and Attach button follow the same counts.
  apply_action_bar();
}

void EMailPageView::apply_action_bar() {
  if (reply_button_ == nullptr) return;

  // A plain received message is the only one the lock changes anything on:
  // a signed or encrypted one is already protected by content_lock(). And a
  // message nobody has sent yet has no Message-ID -- one is only minted when
  // it goes out -- which is what tells a reply being written from the message
  // it answers.
  const bool is_message = document_is_received_;
  const bool draft = is_being_written();
  const auto s = EMailActionBar(
      {is_message, draft, content_lock() == EMailLockReason::kNONE,
       is_message && security_state_ == EMailSecurityState::kPLAIN, forensic_,
       static_cast<int>(message_.attachments.size())});

  for (auto* button : {reply_button_, reply_all_button_, forward_button_}) {
    button->setVisible(s.reply_visible);
  }
  send_button_->setVisible(s.send_visible);
  add_button_->setVisible(s.attach_visible);
  attachments_button_->setVisible(s.attachments_menu_visible);

  details_act_->setVisible(s.more_details);
  // Only a message being written is a draft; only an account with a
  // mailbox has a Drafts folder.
  save_draft_act_->setVisible(s.send_visible && !forensic_ &&
                              !EMailAccountStore::ImapAccounts().isEmpty());
  save_draft_act_->setEnabled(!saving_draft_);
  // Each command is in one of two places, on the row or in More, and its
  // shortcut works in both. Moved by taking the entry out of the menu rather
  // than by hiding the action: a hidden action's shortcut stops working too.
  for (auto* action : {reply_act_, reply_all_act_, forward_act_, send_act_}) {
    more_menu_->removeAction(action);
  }
  if (s.more_reply) {
    for (auto* action : {reply_act_, reply_all_act_, forward_act_}) {
      more_menu_->insertAction(more_answer_separator_, action);
    }
  }
  more_answer_separator_->setVisible(s.more_reply);
  if (s.more_send) more_menu_->insertAction(more_lock_separator_, send_act_);
  more_lock_separator_->setVisible(s.more_read_only);
  // The lock has no shortcut, so this one may simply be hidden.
  forensic_act_->setVisible(s.more_read_only);
  if (forensic_act_->isChecked() != forensic_) {
    const QSignalBlocker blocker(forensic_act_);
    forensic_act_->setChecked(forensic_);
  }

  read_only_label_->setVisible(s.read_only_label);
}

void EMailPageView::report_attachment_status(const QString& note) {
  // Said where the attachments are, rather than in a dialog the user has to
  // dismiss: this is the outcome of something they just asked for and were
  // watching, not news that has to interrupt them.
  attachment_heading_->setText(note);

  // Back to describing the list afterwards. The heading is the list's label
  // first and a status line only in passing, so it must not keep saying
  // "Saved 3 files." over a list the user has since changed.
  QTimer::singleShot(kStatusNoteMs, this, [this]() { refresh_attachments(); });
}

auto EMailPageView::SuggestedFileName() const -> QString {
  // The subject as it is on screen, not as it was loaded: a draft being
  // written has a subject in the field and nothing in message_ until something
  // serializes it, and the name offered should follow what the user typed.
  const auto subject =
      subject_edit_ != nullptr ? subject_edit_->text() : message_.subject;
  return SuggestedEMailFileName(subject);
}

auto EMailPageView::SaveToSource() -> QByteArray {
  // Refused outright rather than merely never reached: the host probes this by
  // name, and no future call site may be able to rewrite a forensic document.
  // Handing back the bytes as loaded is the only answer that preserves them.
  if (forensic_) return last_source_;

  // A message produced by lifting a protected layer off this one. These bytes
  // were taken OUT of the original rather than built from the fields, and they
  // must reach the document exactly as they are: a BuildMimeEML round trip
  // here would rewrite the very entity whose octets a nested signature still
  // covers. Deliberately before collect_fields(), which would start rebuilding
  // from the widgets.
  if (!pending_replacement_.isEmpty()) {
    serialize_failed_ = false;
    last_source_ = pending_replacement_;
    pending_replacement_.clear();
    dirty_ = false;
    // Taken OUT of a message rather than built from the fields, so a nested
    // signature may still cover them.
    source_is_original_ = true;
    return last_source_;
  }

  collect_fields();

  QByteArray eml;
  if (BuildMimeEML(message_, message_.body, message_.attachments, eml) != 0) {
    MLogWarn("failed to serialize message: " + QString::fromUtf8(eml));
    // Hand back exactly what was loaded. Returning the body alone -- which an
    // earlier version did -- replaces the document with the message text and
    // silently drops every header the user typed and every attachment they
    // added. Staying dirty means the next flush tries again rather than
    // treating the failure as saved. Remembered so that a save does not then
    // quietly write these older bytes as if they were the user's edits.
    serialize_failed_ = true;
    return last_source_;
  }

  // Blind recipients only: the message says it is addressed to nobody by
  // name (RFC 5322 3.6.3) rather than to no one, so that filling an empty To
  // from the encryption keys can never name a blind recipient.
  if (!compose_.bcc.isEmpty()) eml = MailMarkBlindOnly(eml);

  serialize_failed_ = false;
  dirty_ = false;
  last_source_ = eml;
  // Built here, from the user's own fields. There is nothing in these bytes
  // to preserve, which is what lets the send path rebuild them and give the
  // message the Message-ID a draft has not got yet.
  source_is_original_ = false;
  return last_source_;
}

void EMailPageView::slot_send_message() {
  EMailOutgoingMessage message;
  if (!BuildOutgoing(message)) {
    QMessageBox::warning(
        this, tr("Cannot Send"),
        tr("This message needs a sender and at least one recipient before it "
           "can be sent."));
    return;
  }

  // The same last look a save gets, at exactly the bytes that would go out.
  if (!EMailConfirmSend(this, CheckBeforeSend(message.eml, message.blind_rcpt,
                                              KeepsEncrypted()))) {
    return;
  }

  // Owns its own copy of the frozen bytes: the tab may be edited or closed
  // while the dialog is open, and what was approved must not change underneath
  // the submission.
  //
  // Parented to the window rather than to this view for the same reason: as a
  // child of the tab, closing the tab mid-send destroyed the dialog, and the
  // user never learned whether the message had gone out.
  auto* dialog = new EMailSendDialog(message, window());
  dialog->setAttribute(Qt::WA_DeleteOnClose);
  // Once it has gone: its draft is not needed any more, and the message it
  // answers has been answered.
  if (origin_) {
    dialog->SetFollowUps(
        origin_->is_draft ? origin_->message : EMailMailboxRef{},
        origin_->reply_to);
    dialog->PreferAccount(origin_->account_id);
  }
  connect(dialog, &EMailSendDialog::SignalSent, this,
          [this](const QString& note) {
            sent_note_ = note;
            refresh_origin_bar();
          });
  dialog->show();
}

auto EMailPageView::IsDirty() const -> bool { return dirty_; }

auto EMailPageView::BuildOutgoing(EMailOutgoingMessage& out) -> bool {
  collect_fields();

  // A clean document that came from OUTSIDE is handed over untouched. That is
  // not an optimization: those bytes may carry a signature computed over
  // exactly these octets, and rebuilding them would invalidate it. A forensic
  // document is never rebuilt at all, by the same rule that governs
  // SaveToSource().
  //
  // Bytes our own serializer wrote are a different thing entirely. A draft
  // saved by SaveToSource() is clean and non-empty like any loaded message,
  // and preserving it protected nothing while costing the message its
  // Message-ID -- which is the one handle a Sent-folder check has to search
  // on. Those are rebuilt, and FreezeOutgoing() mints the identifier.
  //
  // Bytes lifted out of the original (Remove Signature) that the host has not
  // collected yet are the document too: dirty only because the host still has
  // to take them, not edited, and a nested signature may cover them.
  const bool edited = dirty_ && pending_replacement_.isEmpty();
  const auto reuse_source = MailShouldReuseSource(
      source_is_original_, edited, forensic_, last_source_.isEmpty());

  const auto result =
      FreezeOutgoing(message_, compose_, message_.body, message_.attachments,
                     reuse_source ? last_source_ : QByteArray(), out);

  if (result != EMailFreezeResult::kOK) {
    MLogWarn("cannot prepare message for sending");
    return false;
  }
  return true;
}

void EMailPageView::WipeContent() {
  // The formatted view goes first: the Host holds the body and its images
  // for it, and drops both with the view.
  html_view_.Destroy();
  show_rendered_ = false;

  // The views go before anything is overwritten. They hold copies of the
  // same buffers -- the header and structure views keep the parsed tree and
  // the raw source -- and QByteArray copies share storage, so fill() on a
  // buffer someone else still held detached it and zeroed a fresh copy,
  // leaving the original plaintext untouched in the view.
  loading_ = true;
  body_edit_->clear();
  from_edit_->clear();
  to_edit_->clear();
  cc_edit_->clear();
  bcc_edit_->clear();
  subject_edit_->clear();
  attachment_list_->clear();
  structure_view_->Clear();
  header_view_->Clear();
  security_view_->Clear();
  body_view_->Clear();
  body_stack_->setCurrentIndex(0);
  loading_ = false;

  // Overwrite before releasing: a decrypted body or attachment left in a freed
  // QByteArray would outlive the tab that was supposed to hold it.
  auto wipe = [](QByteArray& b) {
    if (!b.isEmpty()) b.fill('\0');
    b.clear();
  };

  wipe(message_.body);
  for (auto& att : message_.attachments) wipe(att.data);
  message_.attachments.clear();
  message_ = EMailMetaData{};

  // The tree holds a decoded copy of every leaf, so it is a second place the
  // plaintext of a decrypted message lives and has to be zeroed as well.
  std::function<void(EMailPart&)> wipe_tree = [&](EMailPart& part) {
    wipe(part.data);
    for (auto& child : part.children) wipe_tree(child);
  };
  wipe_tree(tree_root_);
  tree_root_ = EMailPart{};
  regions_.clear();
  discard_verification();
  recipient_rows_.clear();
  inspection_stale_ = false;
  security_state_ = EMailSecurityState::kPLAIN;
  view_state_ = EMailViewState{};
  compose_ = EMailComposeState{};

  if (!last_source_.isEmpty()) last_source_.fill('\0');
  last_source_.clear();
  source_is_original_ = false;
  document_is_received_ = false;
  loaded_without_id_ = false;

  // An unwrapped message the host has not collected yet is plaintext just as
  // much as the document is, so it is wiped with it.
  if (!pending_replacement_.isEmpty()) pending_replacement_.fill('\0');
  pending_replacement_.clear();


  // Back to what a new, empty draft looks like -- including the security
  // button, which is how signing and encrypting are reached.
  refresh_security_button();

  dirty_ = false;
}

void EMailPageView::slot_selection_changed() {
  // What is shown, and what each action would act on, is one decision; see
  // EMailAttachmentBar(). It also carries the lock, which runs before this on
  // every refresh and must not be undone by a selection.
  apply_attachment_bar();
}

void EMailPageView::slot_add_attachment() {
  auto default_dir = gf::sdk::UserFilePath(GFModuleSdkContext());
  if (default_dir.isEmpty()) default_dir = QDir::homePath();

  attach_paths(
      QFileDialog::getOpenFileNames(this, tr("Attach Files"), default_dir));
}

void EMailPageView::attach_paths(const QStringList& paths) {
  if (paths.isEmpty()) return;

  // Attaching changes the message. A locked one -- signed, encrypted or open
  // for inspection -- does not change, so this is the last line of defence
  // behind the disabled button and the refused drag.
  if (content_lock() != EMailLockReason::kNONE) return;

  // Collected rather than reported as they happen: a folder dropped on the
  // message can easily be twenty unreadable paths, and twenty modal dialogs in
  // a row is a worse way to learn that than one list.
  QStringList refused;

  for (const auto& path : paths) {
    // The same guards the .eml open path uses, for the same reason. A drop
    // hands over whatever the user dragged: a folder, a FIFO, a device node.
    // The kind of file has to be settled BEFORE anything is read, because
    // those report a size of 0 and then block forever or grow without bound
    // inside the read -- here, on the GUI thread, with no way to cancel.
    QByteArray data;
    QString error;
    qint64 size = 0;
    const auto admission =
        ReadFileWithin(path, kMaxReadFileSize, data, error, size);

    if (admission == EMailFileAdmission::kNOT_REGULAR) {
      refused.append(QFileInfo(path).isDir()
                         ? tr("%1 is a folder").arg(path)
                         : tr("%1 is not an ordinary file").arg(path));
      continue;
    }
    if (admission == EMailFileAdmission::kTOO_LARGE) {
      refused.append(
          tr("%1 is too large (%2); the most that can be attached "
             "is %3")
              .arg(path, HumanSize(size), HumanSize(kMaxReadFileSize)));
      continue;
    }
    if (admission != EMailFileAdmission::kOK) {
      refused.append(tr("%1: %2").arg(path, error));
      continue;
    }

    EMailAttachment att;
    att.filename = QFileInfo(path).fileName();
    att.mime_type = GuessMimeType(path);
    att.data = data;
    att.disposition = "attachment";
    // Composed here, so it will be inside whatever this message gets signed
    // with. Nothing is claimed about a signature that does not exist yet.
    att.inside_signed_part = false;
    message_.attachments.append(att);
  }

  // Only when something actually arrived. A drop where every file was refused
  // left the document marked modified, so closing the tab then asked whether
  // to save a change that had never been made.
  if (refused.size() < paths.size()) {
    refresh_attachments();
    mark_dirty();
  }

  if (!refused.isEmpty()) {
    QMessageBox::warning(
        this, tr("Attach Files"),
        refused.size() == paths.size()
            ? tr("Nothing was attached:\n\n%1").arg(refused.join("\n"))
            : tr("These were not attached:\n\n%1").arg(refused.join("\n")));
  }
}

void EMailPageView::dragEnterEvent(QDragEnterEvent* event) {
  // Only files, and only when this document may change at all. A locked
  // message -- signed, encrypted or open for inspection -- refuses the drag
  // outright rather than accepting it and silently doing nothing.
  if (content_lock() == EMailLockReason::kNONE &&
      event->mimeData() != nullptr && event->mimeData()->hasUrls()) {
    event->acceptProposedAction();
    return;
  }
  event->ignore();
}

void EMailPageView::dragMoveEvent(QDragMoveEvent* event) {
  if (content_lock() == EMailLockReason::kNONE &&
      event->mimeData() != nullptr && event->mimeData()->hasUrls()) {
    event->acceptProposedAction();
    return;
  }
  event->ignore();
}

void EMailPageView::dropEvent(QDropEvent* event) {
  if (content_lock() != EMailLockReason::kNONE ||
      event->mimeData() == nullptr) {
    event->ignore();
    return;
  }

  QStringList paths;
  for (const auto& url : event->mimeData()->urls()) {
    // Local files only: a remote URL would mean fetching it, and nothing here
    // goes to the network.
    if (!url.isLocalFile()) continue;
    const auto path = url.toLocalFile();
    if (!path.isEmpty()) paths.append(path);
  }

  if (paths.isEmpty()) {
    event->ignore();
    return;
  }

  event->acceptProposedAction();
  attach_paths(paths);
}

void EMailPageView::slot_attachment_menu(const QPoint& pos) {
  auto* item = attachment_list_->itemAt(pos);
  if (item == nullptr) return;

  const auto row = attachment_list_->indexOfTopLevelItem(item);
  if (row < 0 || row >= message_.attachments.size()) return;
  const auto& att = message_.attachments.at(row);

  // The row under the cursor is what the menu is about, so it is what the menu
  // acts on. Clicking a row already selects it, which keeps this in step with
  // the buttons, which act on the selection.
  if (!item->isSelected()) {
    attachment_list_->setCurrentItem(item);
  }

  QMenu menu(this);
  auto* open = menu.addAction(tr("Open"));
  auto* save = menu.addAction(tr("Save..."));

  QAction* import = nullptr;
  if (att.is_openpgp_key) {
    menu.addSeparator();
    // Offered only where it means something. A message carrying a public key
    // is how most first contacts arrive, and until now the only way to act on
    // one was to save it and import it from the key manager.
    import = menu.addAction(tr("Import Key"));
  }

  menu.addSeparator();
  auto* copy_name = menu.addAction(tr("Copy Name"));
  auto* remove = menu.addAction(tr("Remove"));
  remove->setEnabled(content_lock() == EMailLockReason::kNONE);

  auto* chosen = menu.exec(attachment_list_->viewport()->mapToGlobal(pos));
  if (chosen == nullptr) return;

  if (chosen == open) {
    open_attachment(item);
  } else if (chosen == save) {
    slot_save_attachment();
  } else if (import != nullptr && chosen == import) {
    import_attachment_key(att);
  } else if (chosen == copy_name) {
    QApplication::clipboard()->setText(att.filename);
  } else if (chosen == remove) {
    slot_remove_attachment();
  }
}

auto EMailPageView::message_key_parts() const -> QList<const EMailPart*> {
  QList<const EMailPart*> keys;
  for (const auto* part : FlattenMimeTree(tree_root_)) {
    if (part != nullptr && part->is_openpgp_key && !part->data.isEmpty()) {
      keys.append(part);
    }
  }
  return keys;
}

void EMailPageView::import_message_keys() {
  const auto keys = message_key_parts();
  if (keys.isEmpty()) return;

  // Every key part in the message, in one go. A message that carries two of
  // them carries them for the same reason, and asking twice about one act the
  // user already asked for would be a dialog per part.
  for (const auto* part : keys) {
    gf::sdk::ImportKeys(GFModuleSdkContext(),
                        GFGpgCurrentChannel(GFModuleSdkContext()), part->data);
  }

  // The keyring is what the Security tab was reporting against, so it has to
  // be asked again now rather than on the next visit -- the user is looking
  // straight at the row they just acted on.
  NotifyKeyringChanged();
  refresh_security();
}

void EMailPageView::import_attachment_key(const EMailAttachment& att) {
  // The host owns the import, including whatever it wants to say about what
  // came of it: this module has no business inventing a second report of the
  // same operation.
  gf::sdk::ImportKeys(GFModuleSdkContext(),
                      GFGpgCurrentChannel(GFModuleSdkContext()), att.data);
}

void EMailPageView::open_attachment(QTreeWidgetItem* item) {
  if (item == nullptr) return;

  const auto row = attachment_list_->indexOfTopLevelItem(item);
  if (row < 0 || row >= message_.attachments.size()) return;
  const auto& att = message_.attachments.at(row);

  const auto name = SanitizeAttachmentFileName(att.filename, att.mime_type);

  // Handing a file from a message straight to whatever the desktop has
  // registered for it is how mail clients have historically run attachments
  // for people. What can be opened here is limited to the types where that is
  // a viewing, not an execution -- everything else is offered as a save, which
  // puts the decision somewhere the user can see it.
  if (!IsSafeToOpenAttachment(att)) {
    QMessageBox::information(
        this, tr("Open Attachment"),
        tr("%1 is not a kind of file this program will open for you, because "
           "opening it would mean running it or handing it to something that "
           "might.\n\nSave it instead, and open it yourself if you are sure "
           "of where it came from.")
            .arg(name));
    slot_save_attachment();
    return;
  }

  // Written where the user cannot mistake it for a file of their own, and
  // named so the application that opens it sees the extension it expects.
  auto* temp = new QTemporaryDir();
  if (!temp->isValid()) {
    delete temp;
    QMessageBox::warning(this, tr("Open Attachment"),
                         tr("A temporary folder to open %1 from could not be "
                            "created.")
                             .arg(name));
    return;
  }

  // Kept alive for as long as this view is: the viewer is a separate process
  // and may still be reading the file long after this function has returned.
  // Removed when the tab closes, which is the last moment it is still ours to
  // remove.
  temp_dirs_.emplace_back(temp);

  if (!write_attachment(att, temp->path(), name)) {
    QMessageBox::warning(
        this, tr("Open Attachment"),
        tr("%1 could not be written out to be opened.").arg(name));
    return;
  }

  if (!QDesktopServices::openUrl(
          QUrl::fromLocalFile(QDir(temp->path()).filePath(name)))) {
    QMessageBox::warning(
        this, tr("Open Attachment"),
        tr("Nothing on this system is registered to open %1.").arg(name));
  }
}

void EMailPageView::slot_remove_attachment() {
  // Removing a part changes the message, so it follows the same lock as
  // adding one. The button is already disabled; this is the backstop.
  if (content_lock() != EMailLockReason::kNONE) return;

  // Indices first: removing while iterating would shift the rest.
  auto rows = attachment_target_rows();
  if (rows.isEmpty()) return;
  std::sort(rows.begin(), rows.end(), std::greater<>());

  // On a message that arrived from somewhere else, these bytes may be the only
  // copy in existence -- an attachment out of a decrypted message has never
  // been on disk -- and the removal below wipes the buffer before dropping it.
  // Asked only here: warning every time a file is taken back out of one's own
  // draft would be noise, and there the original is still where it came from.
  if (document_is_received_) {
    QStringList names;
    for (const auto row : rows) {
      if (row >= 0 && row < message_.attachments.size()) {
        names.prepend(
            SanitizeAttachmentFileName(message_.attachments[row].filename,
                                       message_.attachments[row].mime_type));
      }
    }

    if (QMessageBox::question(
            this, tr("Remove Attachment"),
            tr("Take out of this message:\n\n%1\n\nThis message came from "
               "somewhere else, so unless these have been saved already this "
               "is the only copy. Removing them cannot be undone.")
                .arg(names.join("\n")),
            QMessageBox::Yes | QMessageBox::Cancel,
            QMessageBox::Cancel) != QMessageBox::Yes) {
      return;
    }
  }

  for (const auto row : rows) {
    if (row >= 0 && row < message_.attachments.size()) {
      auto& data = message_.attachments[row].data;
      if (!data.isEmpty()) data.fill('\0');
      message_.attachments.removeAt(row);
    }
  }

  refresh_attachments();
  mark_dirty();
}

auto EMailPageView::write_attachment(const EMailAttachment& att,
                                     const QString& dir, const QString& name)
    -> bool {
  const QDir target(dir);
  const auto path = target.filePath(name);

  // The name has already been sanitized, so this is the second line rather
  // than the first: if anything ever slips through, the write still cannot
  // land outside the directory the user picked.
  const auto canonical_dir = QFileInfo(dir).canonicalFilePath();
  const auto resolved = QFileInfo(path).absolutePath();
  if (canonical_dir.isEmpty() ||
      QFileInfo(resolved).canonicalFilePath() != canonical_dir) {
    MLogWarn("refusing to write an attachment outside the chosen directory");
    return false;
  }

  // Atomic: a failure part-way through leaves no truncated file behind.
  QSaveFile file(path);
  if (!file.open(QIODevice::WriteOnly)) return false;
  if (file.write(att.data) != att.data.size()) return false;
  return file.commit();
}

void EMailPageView::slot_save_attachment() {
  const auto rows = attachment_target_rows();
  if (rows.isEmpty()) return;

  QList<EMailAttachment> chosen;
  for (const auto row : rows) {
    if (row >= 0 && row < message_.attachments.size()) {
      chosen.append(message_.attachments[row]);
    }
  }
  save_attachments(chosen);
}

void EMailPageView::slot_save_all_attachments() {
  // Every attachment, passed explicitly. This used to call selectAll() and
  // reuse the selection path, which left everything selected afterwards -- so
  // a Save All followed by a Remove took out the whole message's attachments
  // rather than the one row the user thought was still selected.
  save_attachments(message_.attachments);
}

void EMailPageView::save_attachments(const QList<EMailAttachment>& chosen) {
  if (chosen.isEmpty()) return;

  auto default_dir = gf::sdk::UserFilePath(GFModuleSdkContext());
  if (default_dir.isEmpty()) default_dir = QDir::homePath();

  if (chosen.size() == 1) {
    const auto suggested =
        QDir(default_dir)
            .filePath(SanitizeAttachmentFileName(chosen.front().filename,
                                                 chosen.front().mime_type));
    const auto path =
        QFileDialog::getSaveFileName(this, tr("Save Attachment"), suggested);
    if (path.isEmpty()) return;

    QSaveFile file(path);
    const bool ok =
        file.open(QIODevice::WriteOnly) &&
        file.write(chosen.front().data) == chosen.front().data.size() &&
        file.commit();
    if (!ok) {
      QMessageBox::warning(this, tr("Save Attachment"),
                           tr("Cannot write %1.").arg(path));
    }
    return;
  }

  const auto dir = QFileDialog::getExistingDirectory(
      this, tr("Save Attachments"), default_dir);
  if (dir.isEmpty()) return;

  const auto names =
      UniqueAttachmentFileNames(chosen, QDir(dir).entryList(QDir::Files));

  QStringList written;
  QStringList failed;
  for (int i = 0; i < chosen.size(); ++i) {
    if (write_attachment(chosen[i], dir, names[i])) {
      written.append(names[i]);
    } else {
      failed.append(names[i]);
    }
  }

  if (!failed.isEmpty()) {
    QMessageBox::warning(this, tr("Save Attachments"),
                         tr("Could not write: %1").arg(failed.join(", ")));
    return;
  }

  // A rename is still reported, because sanitizing or de-duplicating may have
  // changed a name and a silent rename is worse than a noisy one. A save that
  // wrote what it was asked to write is not: a modal confirming that a routine
  // operation did what it said is a click the user has to spend on nothing.
  QStringList renamed;
  for (int i = 0; i < chosen.size(); ++i) {
    const auto asked =
        SanitizeAttachmentFileName(chosen[i].filename, chosen[i].mime_type);
    if (names[i] != asked) renamed.append(tr("%1 -> %2").arg(asked, names[i]));
  }

  if (!renamed.isEmpty()) {
    QMessageBox::information(
        this, tr("Save Attachments"),
        tr("Saved. Some names were already taken in that folder, so these "
           "were written under a different name:\n\n%1")
            .arg(renamed.join("\n")));
    return;
  }

  const auto saved_count = static_cast<int>(written.size());
  report_attachment_status(tr("Saved %n file(s).", nullptr, saved_count));
}

// --- gf::ui::DocumentWidget ------------------------------------------------

auto EMailPageView::build_origin_bar() -> QWidget* {
  // A band in the accent colour, so a tab that belongs to the Mailbox says so
  // at a glance: "Mailbox › Alice › Inbox", the first part a link back.
  origin_bar_ = EMailTintedBanner(this, palette().color(QPalette::Highlight),
                                  kOriginTint);
  auto* row = new QHBoxLayout(origin_bar_);
  row->setContentsMargins(6, 3, 6, 3);
  row->setSpacing(8);

  auto* icon = new QLabel(origin_bar_);
  const auto extent = EMailIconExtent(this);
  icon->setPixmap(QIcon(kEMailIconInbox).pixmap(extent, extent));
  row->addWidget(icon);

  const auto follow = [this](const QString& href) {
    if (!origin_) return;
    if (href == u"keep"_s) {
      EMailTabRegistry::Instance()->Keep(this);
      return;
    }
    EMailMailboxShowMessage(origin_->message.IsValid() ? origin_->message
                                                       : origin_->reply_to);
  };
  const auto links = [this, follow](QLabel* label) {
    label->setTextFormat(Qt::RichText);
    label->setTextInteractionFlags(Qt::LinksAccessibleByMouse |
                                   Qt::LinksAccessibleByKeyboard);
    connect(label, &QLabel::linkActivated, this, follow);
  };
  origin_path_ = new QLabel(origin_bar_);
  links(origin_path_);
  row->addWidget(origin_path_);

  origin_text_ = new QLabel(origin_bar_);
  origin_text_->setTextFormat(Qt::PlainText);
  row->addWidget(origin_text_);
  row->addStretch();

  origin_link_ = new QLabel(origin_bar_);
  links(origin_link_);
  row->addWidget(origin_link_);

  origin_bar_->setVisible(false);
  return origin_bar_;
}

void EMailPageView::refresh_origin_bar() {
  if (origin_bar_ == nullptr) return;
  const auto link = [](const QString& href, const QString& text) {
    return u"<a href=\"%1\">%2</a>"_s.arg(href, text.toHtmlEscaped());
  };
  const auto saved_at = [this]() {
    return tr("Draft saved at %1")
        .arg(QLocale().toString(draft_saved_at_.time(), QLocale::ShortFormat));
  };

  // Where in the Mailbox the message is, what this tab is to it, and whether
  // "Mailbox" leads back to it.
  QString where;
  QString note;
  QString back;
  if (origin_ && origin_->message.IsValid()) {
    where = origin_->where;
    back = tr("Show in Mailbox");
    if (origin_->is_draft) {
      note = draft_saved_at_.isValid() ? saved_at() : tr("Draft");
    }
  } else if (origin_ && origin_->reply_to.IsValid()) {
    where = origin_->reply_where;
    back = tr("Show the Original");
    note = tr("Reply to a message here");
  } else if (origin_ && origin_->arrived_encrypted &&
             !origin_->where.isEmpty()) {
    where = origin_->where;
    note = tr("Decrypted");
  } else if (origin_ && draft_saved_at_.isValid()) {
    // Saved, but the server did not say where it put it.
    where = origin_->where;
    note = saved_at();
  }
  if (!draft_note_.isEmpty() && !note.isEmpty()) {
    // The translator decides how the note joins the line.
    note = tr("%1 · %2",
              "where the draft is, then what became of the earlier "
              "copy")
               .arg(note, draft_note_);
  }

  // Sent from here: that is what is worth knowing now.
  if (!sent_note_.isEmpty()) note = sent_note_;
  // On its way: a slow server can keep a save waiting for a while.
  if (saving_draft_) {
    note = tr("Saving the draft in the mailbox of %1...").arg(saving_draft_to_);
  }

  QString path;
  if (!where.isEmpty()) {
    const auto mailbox = tr("Mailbox");
    path = (back.isEmpty() ? mailbox.toHtmlEscaped() : link(u"#"_s, mailbox)) +
           u" › "_s + where.toHtmlEscaped();
  }
  origin_path_->setText(path);
  origin_path_->setToolTip(back);
  origin_path_->setVisible(!path.isEmpty());
  origin_text_->setText(note);
  origin_text_->setVisible(!note.isEmpty());

  // Opened to read, and replaced by the next message read unless kept.
  const bool keep = origin_ && origin_->reading != 0 &&
                    !EMailTabRegistry::Instance()->Kept(this);
  origin_link_->setText(keep ? link(u"keep"_s, tr("Keep Open")) : QString());
  origin_link_->setVisible(keep);
  origin_bar_->setVisible(!path.isEmpty() || !note.isEmpty());
}

auto EMailPageView::draft_account() const -> std::optional<MailAccountConfig> {
  const auto accounts = EMailAccountStore::ImapAccounts();
  if (accounts.isEmpty()) return std::nullopt;

  if (origin_ && !origin_->account_id.isEmpty()) {
    for (const auto& account : accounts) {
      if (account.id == origin_->account_id) return account;
    }
  }
  QString name;
  QString address;
  ParseEmailString(from_edit_ != nullptr ? from_edit_->text() : message_.from,
                   name, address);
  for (const auto& account : accounts) {
    if (!address.isEmpty() &&
        account.address.compare(address, Qt::CaseInsensitive) == 0) {
      return account;
    }
  }
  const auto preferred = EMailAccountStore::DefaultAccount();
  for (const auto& account : accounts) {
    if (account.id == preferred.id) return account;
  }
  return accounts.front();
}

auto EMailPageView::draft_bytes() -> QByteArray {
  if (!pending_replacement_.isEmpty()) return pending_replacement_;
  if (!dirty_ && !last_source_.isEmpty()) return last_source_;
  // Built as SaveToSource() would, without becoming what the tab holds: the
  // Host still has to collect the edits as it always does.
  collect_fields();
  QByteArray eml;
  if (BuildMimeEML(message_, message_.body, message_.attachments, eml) != 0) {
    return {};
  }
  return eml;
}

void EMailPageView::slot_save_draft() {
  if (saving_draft_ || forensic_) return;
  const auto account = draft_account();
  if (!account) return;

  auto password = EMailCredentialStore::Load(account->id);
  if (!password || password->IsEmpty()) {
    QMessageBox::warning(
        this, tr("Draft Not Saved"),
        tr("No password is stored for %1. Set one in Settings, under Mail "
           "Accounts.")
            .arg(account->Label()));
    return;
  }

  auto eml = draft_bytes();
  if (eml.isEmpty()) {
    QMessageBox::warning(this, tr("Draft Not Saved"),
                         tr("The message could not be assembled."));
    return;
  }
  // A draft is kept on the server as it is. What answers encrypted mail, or
  // was encrypted itself, goes there only encrypted, as it would be sent.
  if (KeepsEncrypted() && !IsWhollyEncrypted(eml)) {
    eml.fill('\0');
    QMessageBox::warning(
        this, tr("Draft Not Saved"),
        tr("This message answers or forwards encrypted mail, or was "
           "encrypted itself, and is not encrypted now. A draft is kept on "
           "the mail server as it is, so it was not saved there. Encrypt it "
           "first (Operations menu), or save it to a file."));
    return;
  }
  const auto message_id = MailExtractMessageId(eml);
  // Only the copy this tab saved, or opened from Drafts, is replaced.
  const auto replace =
      origin_ && origin_->is_draft ? origin_->message : EMailMailboxRef{};

  const auto label = account->ShownName();
  saving_draft_ = true;
  saving_draft_to_ = label;
  save_draft_act_->setEnabled(false);
  refresh_origin_bar();
  const auto account_id = account->id;
  const auto changes = changes_;
  EMailMailboxTask::SaveDraft(
      *account, std::move(password), eml, message_id, replace, this,
      [this, label, account_id, message_id, replace,
       changes](const EMailMailboxTask::Result& result) {
        saving_draft_ = false;
        saving_draft_to_.clear();
        save_draft_act_->setEnabled(true);
        if (!result.ok) {
          refresh_origin_bar();
          QMessageBox::warning(this, tr("Draft Not Saved"), result.error.title);
          return;
        }

        auto origin = origin_.value_or(EMailTabOrigin{});
        const auto& saved = result.saved;
        origin.account_id = account_id;
        origin.message = saved.uid != 0
                             ? EMailMailboxRef{account_id, saved.folder,
                                               saved.uid, saved.uid_validity}
                             : EMailMailboxRef{};
        origin.message_id = message_id;
        origin.is_draft = saved.uid != 0;
        origin.where = EMailWherePath(label, EMailFolderPathLeaf(saved.folder));
        origin_ = origin;
        EMailTabRegistry::Instance()->SetOrigin(this, origin_);

        draft_saved_at_ = QDateTime::currentDateTime();
        draft_note_.clear();
        if (saved.replaced == EMailDraftSaved::Replaced::kMARKED_DELETED) {
          draft_note_ = tr("the earlier copy is marked deleted");
        } else if (saved.replaced == EMailDraftSaved::Replaced::kKEPT) {
          draft_note_ = tr("the earlier copy was kept");
        }
        refresh_origin_bar();
        // Kept as it is now: the tab has nothing unsaved, unless it changed
        // while the copy was on its way.
        if (changes == changes_) NotifySaved({}, {});

        EMailMailboxNotifyChanged(account_id, saved.folder);
        if (replace.IsValid() && replace.folder != saved.folder) {
          EMailMailboxNotifyChanged(account_id, replace.folder);
        }
      });
  eml.fill('\0');
}

void EMailPageView::Load(const QByteArray& bytes) { LoadFromSource(bytes); }

auto EMailPageView::Save() -> std::optional<QByteArray> {
  return SaveToSource();
}

auto EMailPageView::CryptoOperations() const -> std::optional<uint32_t> {
  static const QHash<QString, uint32_t> kOps = {
      {"encrypt", GF_CRYPTO_OP_ENCRYPT},
      {"decrypt", GF_CRYPTO_OP_DECRYPT},
      {"sign", GF_CRYPTO_OP_SIGN},
      {"verify", GF_CRYPTO_OP_VERIFY},
      {"encrypt_sign", GF_CRYPTO_OP_ENCRYPT_SIGN},
      {"decrypt_verify", GF_CRYPTO_OP_DECRYPT_VERIFY},
  };
  uint32_t bits = 0;
  // Only reads what the message is; not const merely by history.
  for (const auto& op :
       const_cast<EMailPageView*>(this)->AvailableCryptoOperations()) {
    bits |= kOps.value(op, 0);
  }
  return bits;
}

void EMailPageView::ApplyVerification(const QByteArray& json) {
  ApplyVerificationResult(json);
}

auto EMailPageView::AppendText(const QString& text) -> bool {
  return AppendBodyText(text) != kEMAIL_ADD_NOT_HANDLED;
}

auto EMailPageView::AttachPublicKey(const QByteArray& key,
                                    const QString& name) -> bool {
  return AttachPublicKeyToMessage(key, name) != kEMAIL_ADD_NOT_HANDLED;
}

void EMailPageView::ApplyFont(const QFont& font) { ApplyEditorFont(font); }

auto EMailPageView::SaveRequested(bool save_as) -> bool {
  // Save As is a file. So is everything that is not a draft, and a draft
  // with no mailbox to keep it in: the Host saves those as usual.
  if (save_as || !save_draft_act_->isVisible()) return false;
  const auto account = draft_account();
  if (!account) return false;

  // Shaped like the folder and address dialogs: a title, a sentence, the
  // choice, then the buttons. The mailbox comes first: it is where a
  // draft is found again, from here or from another device.
  QDialog dialog(window());
  dialog.setModal(true);
  dialog.setWindowTitle(tr("Save Message"));
  dialog.setMinimumWidth(460);
  auto* layout = new QVBoxLayout(&dialog);
  layout->setContentsMargins(18, 18, 18, 18);
  layout->setSpacing(12);

  auto* title = new QLabel(tr("Save this message"), &dialog);
  EMailMakeTitle(title);
  auto* description = new QLabel(
      tr("A draft in the mailbox can be opened again from the Drafts folder "
         "on any device. A file stays on this computer."),
      &dialog);
  description->setWordWrap(true);
  EMailMakeMuted(description);
  layout->addWidget(title);
  layout->addWidget(description);

  // Account names are the user's own text: an "&" in one is not a mnemonic.
  auto* to_drafts =
      new QRadioButton(tr("As a draft in the mailbox of %1")
                           .arg(EMailMenuText(account->ShownName())),
                       &dialog);
  auto* to_file = new QRadioButton(tr("As an .eml file..."), &dialog);
  to_drafts->setChecked(true);
  layout->addWidget(to_drafts);
  layout->addWidget(to_file);
  layout->addStretch();

  auto* buttons = new QDialogButtonBox(
      QDialogButtonBox::Save | QDialogButtonBox::Cancel, &dialog);
  layout->addWidget(buttons);
  connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
  connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
  buttons->button(QDialogButtonBox::Save)->setFocus();

  // Cancelled: taken all the same, so the Host does not ask for a file.
  if (dialog.exec() != QDialog::Accepted) return true;
  if (to_file->isChecked()) return false;
  slot_save_draft();
  return true;
}

auto EMailPageView::RecoveryState() const -> QByteArray {
  QJsonObject state{{"v", 1}, {"written", is_being_written()}};
  if (!compose_.bcc.isEmpty()) {
    state.insert("bcc", QJsonArray::fromStringList(compose_.bcc));
  }
  if (!compose_.extra_encrypt_keys.isEmpty()) {
    state.insert("extra_keys",
                 QJsonArray::fromStringList(compose_.extra_encrypt_keys));
  }
  // Read off the ciphertext before an in-place decrypt took it away: the
  // restored bytes cannot say them again.
  if (!message_keys_.IsEmpty()) {
    state.insert("message_keys", EMailReplyKeysToJson(message_keys_));
  }
  if (origin_) state.insert("origin", EMailTabOriginToJson(*origin_));
  return QJsonDocument(state).toJson(QJsonDocument::Compact);
}

void EMailPageView::RestoreRecoveryState(const QByteArray& bytes) {
  const auto state = QJsonDocument::fromJson(bytes).object();
  if (state.value("v").toInt() != 1) return;

  // The bytes alone made a reply or a saved draft look received: both carry
  // a Message-ID by now. What the tab was for is what it was before.
  if (state.value("written").toBool()) {
    document_is_received_ = false;
    source_is_original_ = false;
  }

  const auto strings = [](const QJsonValue& value) {
    QStringList list;
    for (const auto& item : value.toArray()) list.append(item.toString());
    return list;
  };
  compose_.bcc = strings(state.value("bcc"));
  compose_.extra_encrypt_keys = strings(state.value("extra_keys"));

  // Where it belongs in the Mailbox: the draft copy a save replaces, the
  // message it answers, and that it answers encrypted mail.
  if (state.contains("origin")) {
    origin_ = EMailTabOriginFromJson(state.value("origin").toObject());
    if (!origin_->message_keys.IsEmpty()) message_keys_ = origin_->message_keys;
    EMailTabRegistry::Instance()->SetOrigin(this, origin_);
    // An answer ticked its keys when it was first shown, before the
    // restart; the user may have changed them since.
    answer_keys_ticked_ = true;
  }
  if (state.contains("message_keys")) {
    message_keys_ =
        EMailReplyKeysFromJson(state.value("message_keys").toObject());
  }

  // Shown again as it is now; restoring changes nothing the user wrote.
  const bool was_dirty = dirty_;
  loading_ = true;
  refresh_fields();
  refresh_origin_bar();
  apply_content_lock();
  apply_action_bar();
  refresh_from_identity();
  loading_ = false;
  dirty_ = was_dirty;
}

auto EMailPageView::PrepareSave(const QByteArray& bytes) -> SaveDecision {
  SaveDecision decision;
  EMailTabRegistry::Instance()->Keep(this);

  // The bytes handed back are the last version that could be built, not what
  // the window shows. Writing them would lose every edit since, silently.
  if (serialize_failed_) {
    QMessageBox::warning(
        this, tr("Cannot Save"),
        tr("This message could not be assembled from what is in the window, "
           "most often because an attachment could not be encoded. Saving "
           "now would write an older version of it, so nothing was saved. "
           "Your changes are still here."));
    decision.cancelled = true;
    return decision;
  }

  // A message is CRLF on disk; one locked for inspection is kept as loaded.
  const auto text = MailBytesToSave(bytes, forensic_);

  // The last look before the bytes leave, at exactly what would be written.
  const auto check = CheckBeforeExport(text);
  if (!EMailConfirmExport(this, check)) {
    decision.cancelled = true;
    return decision;
  }
  decision.bytes = text;
  return decision;
}

auto EMailPageView::SourceLockReason() const -> std::optional<QString> {
  switch (content_lock()) {
    case EMailLockReason::kFORENSIC:
      return tr("This message is locked for inspection. Its source cannot be "
                "edited.");
    case EMailLockReason::kPROTECTED:
      return tr("These bytes are covered by a signature, or are ciphertext. "
                "Remove the signature, or decrypt the message, before editing "
                "its source.");
    case EMailLockReason::kNONE:
      break;
  }
  return std::nullopt;
}
