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

#include <QDateTime>
#include <QHash>
#include <QStringList>
#include <QTemporaryDir>
#include <QWidget>
#include <memory>
#include <optional>
#include <vector>

#include "EMailAccountModel.h"
#include "EMailModel.h"
#include "EMailOutgoing.h"
#include "EMailTabRegistry.h"

struct EMailSenders;

class QLineEdit;
class QPlainTextEdit;
class QToolButton;
class QTreeWidget;
class QFormLayout;
class QFrame;
class QFont;
class QLabel;
class QDialog;
class QTabWidget;
class QTimer;
class EMailStructureView;
class EMailHeaderView;
class EMailSecurityView;
class EMailBodyView;
class QStackedWidget;
class QMenu;
class QPushButton;
class QTreeWidgetItem;
class QEvent;
enum class EMailReplyMode : uint8_t;

/**
 * @brief The message view of an e-mail tab.
 *
 * Mounted into the host's editor page as its primary view; the page keeps
 * owning the raw document, which stays the canonical content of the tab. This
 * widget parses that document into headers, a body and a list of parts, and
 * serializes back only once the user has actually edited something.
 *
 * The last point is load-bearing. PGP/MIME signatures cover exact octets, so a
 * received message must reach a verify untouched. While `dirty_` is false the
 * host reads the original bytes and this widget never regenerates them; after
 * an edit the message is being composed rather than inspected, and vmime is
 * free to rewrite boundaries, header order and encodings.
 */
/**
 * @brief Tells every open e-mail view that the local keyring changed.
 *
 * Safe to call from any thread: the views are widgets, so the work is handed
 * to the GUI thread. Views are looked up as they are at that moment rather
 * than kept in a registry, which keeps a closed tab from ever being notified.
 */
void EMailNotifyKeyringChanged();

/**
 * @brief Tells every open e-mail view that the mail accounts were changed in
 * the settings, so From is checked against them again. Any thread.
 */
void EMailNotifyAccountsChanged();

/**
 * @brief Why an e-mail document cannot be modified, when it cannot.
 */
enum class EMailLockReason : uint8_t {
  kNONE = 0,
  kFORENSIC,   ///< the user locked this tab for inspection
  kPROTECTED,  ///< a signature covers the content, or it is ciphertext
};

/**
 * @brief What came of a host request to add content to the view.
 *
 * kNOT_HANDLED is the answer that lets the host fall back to what it would
 * have done anyway; kREFUSED means the view handled the request and said no,
 * and the host must NOT go on to do it itself.
 */
enum EMailAddContentResult : int {
  kEMAIL_ADD_NOT_HANDLED = 0,
  kEMAIL_ADD_DONE = 1,
  kEMAIL_ADD_REFUSED = 2,
};

class EMailPageView : public QWidget, public gf::ui::DocumentWidget {
  Q_OBJECT

 public:
  explicit EMailPageView(QWidget* parent = nullptr);

 public slots:
  /**
   * @brief Tells this view that the local keyring has changed.
   *
   * Verification answers are only true of the keyring that produced them: a
   * signature reported as unverifiable because the key was missing becomes
   * verifiable the moment that key is imported. This discards those answers so
   * they are worked out again, which is what makes an import visible without
   * reopening the message.
   *
   * Re-derives immediately when the Security section is the one being looked
   * at, and otherwise leaves the work to the next visit.
   */
  void NotifyKeyringChanged();  // NOLINT

  /**
   * @brief Checks From again against the accounts as they are now saved.
   */
  void NotifyAccountsChanged();  // NOLINT

  /**
   * @brief Takes a verification the host performed as this message's answer.
   *
   * The consuming half of the one-verification contract: the badge, the
   * attachment list and the Security section all render what arrives here,
   * and this view never asks an engine anything itself. Two verifiers over
   * two byte sequences is how the status report came to call a message
   * verified while this surface called it forged.
   *
   * Refuses rather than guesses. A payload this build cannot fully read, or
   * one produced for bytes this document no longer holds -- it may have been
   * edited while the answer was in flight -- is dropped, leaving the surface
   * saying what it honestly knows instead of showing a verdict about a
   * different message.
   *
   * @param payload the wire form; see EMailVerificationPayload.h
   */
  void ApplyVerificationResult(const QByteArray& payload);  // NOLINT


  /**
   * @brief Uses the editor font the application was configured with.
   *
   * Optional half of the page/view contract. Applied only to the parts that
   * are the message itself -- the body editor and the rendered body -- and
   * never to the surrounding labels and tables, which are chrome and follow
   * the application font like every other widget.
   */
  void ApplyEditorFont(const QFont& font);  // NOLINT

  /**
   * @brief Takes the document's bytes as the message to show.
   *
   * Parsing only; nothing is written back, and the widget comes out clean.
   */
  /**
   * @brief Attaches an exported public key as an application/pgp-keys part.
   *
   * Optional half of the page/view contract. The host's "Append Public Key"
   * pastes armor into the document, which for a structured document means
   * pasting it into the middle of raw MIME. A view that declares this member
   * is handed the key instead and decides where it belongs.
   *
   * @return one of EMailAddContentResult
   */
  int AttachPublicKeyToMessage(const QByteArray& key_data,  // NOLINT
                               const QString& suggested_name);

  /**
   * @brief Appends text to the message the view is presenting.
   *
   * For the host actions that append a fingerprint or a date: they mean "put
   * this in what I am writing", which for a structured document is the body,
   * not the document.
   *
   * @return one of EMailAddContentResult
   */
  int AppendBodyText(const QString& text);  // NOLINT

  /**
   * @brief Which crypto operations apply to this message AS IT IS NOW.
   *
   * Optional half of the page/view contract. The host knows which operations
   * a tab TYPE supports; only the view knows which of them mean anything for
   * the message actually open -- there is nothing to decrypt in a plain one,
   * and nothing to verify in an unsigned one.
   *
   * Names are the six the host routes per tab type: "encrypt", "decrypt",
   * "sign", "verify", "encrypt_sign" and "decrypt_verify". An empty list
   * means nothing applies, not "no opinion".
   */
  QStringList AvailableCryptoOperations();  // NOLINT

  /**
   * @brief A file name to offer when this tab is saved and has no file yet.
   *
   * Optional half of the page/view contract. The host knows the tab's title;
   * only this view knows the message's subject, which is the thing a message
   * actually calls itself. Already safe to use as a single path component.
   */
  QString SuggestedFileName() const override;  // NOLINT

  void LoadFromSource(const QByteArray& source);  // NOLINT

  /**
   * @brief Locks this view so the document can never be modified.
   *
   * Forensic mode. The rule is about THIS document's bytes: it can never be
   * edited, marked dirty or reserialized, so the message stays exactly as it
   * arrived no matter what the user clicks.
   *
   * It is deliberately not a ban on read-derived work. Reply, Reply All and
   * Forward stay available, because each produces a NEW document in a new tab
   * and leaves this one untouched; so does saving an attachment. What is
   * forbidden is mutation in place.
   */
  void SetForensicMode(bool on);  // NOLINT

  /// The message as it can be read here, to answer it; nullptr while it is
  /// still encrypted.
  [[nodiscard]] auto ReadableMessage() const -> const EMailMetaData*;

  /// Whether what this tab holds has to stay encrypted when it leaves: it
  /// answers or forwards encrypted mail, or the tab has held an encrypted
  /// message, a draft decrypted to be edited among them.
  [[nodiscard]] auto KeepsEncrypted() const -> bool;

  /// Whether this view is locked against modifying its document.

  /**
   * @brief The message as the user has it now, serialized.
   *
   * Only called when IsDirty() says the view has edits, so the untouched case
   * never pays for a regeneration -- nor risks one.
   */
  QByteArray SaveToSource();  // NOLINT

  /**
   * @brief Whether the user has edited the view since it was last loaded.
   */
  bool IsDirty() const override;  // NOLINT

  /**
   * @brief The sendable, frozen form of this message.
   *
   * Orchestration only: it flushes the header widgets, decides whether the
   * document may be reused verbatim, and hands the pieces to FreezeOutgoing(),
   * which owns every actual rule about identity, byte preservation and
   * envelopes. Nothing about what makes a message sendable is decided here --
   * that all lives in EMailOutgoing.cpp, where it can be tested without a
   * widget.
   *
   * It has to be a member because only the view knows whether it has unsaved
   * edits and owns the bytes as they were loaded.
   *
   * @param out receives the frozen message
   * @return false when the message cannot be sent as it stands
   */
  bool BuildOutgoing(EMailOutgoingMessage& out);  // NOLINT

  /**
   * @brief Zeroes the message content this view holds.
   *
   * Covers the attachment buffers as well as the body: a decrypted attachment
   * living on in a QByteArray would defeat the host's wipe-on-close.
   */
  void WipeContent() override;  // NOLINT

 public:
  // --- gf::ui::DocumentWidget: what the Host asks of a document view ---

  void Load(const QByteArray& bytes) override;
  std::optional<QByteArray> Save() override;
  std::optional<uint32_t> CryptoOperations() const override;
  void ApplyVerification(const QByteArray& json) override;
  bool AppendText(const QString& text) override;
  bool AttachPublicKey(const QByteArray& key, const QString& name) override;
  void ApplyFont(const QFont& font) override;
  /// CRLF line endings, and a last look before the message leaves.
  SaveDecision PrepareSave(const QByteArray& bytes) override;
  /// Save on a message being written: as a draft in the mailbox, or a file.
  auto SaveRequested(bool save_as) -> bool override;
  /// What the bytes cannot say, for the host's recovery cache: whether the
  /// message was being written, its Bcc, and where it belongs in the
  /// Mailbox. Applied by RestoreRecoveryState() after a restart.
  [[nodiscard]] auto RecoveryState() const -> QByteArray override;
  void RestoreRecoveryState(const QByteArray& state) override;
  /// Signed bytes and ciphertext are not edited by accident.
  std::optional<QString> SourceLockReason() const override;
  /// The signing key of the account the message is sent from, if it has one.
  QString PreferredSigner() const override;

 signals:
  /**
   * @brief Emitted on the first edit after a load, so the host can mark the
   * tab modified without waiting for a serialization.
   */
  void SignalContentModified();

  /**
   * @brief Emitted when AvailableCryptoOperations() would answer differently.
   *
   * A decrypt turns a message nobody could read into an ordinary one, which
   * changes what may be done to it. Without this the menu bar would keep
   * describing the message as it was when the tab was last switched to.
   */
  void SignalCryptoOperationsChanged();

 protected:
  /// Accepts a drag only when it carries files and the document may change.
  void changeEvent(QEvent* event) override;
  /// Checks the sending identity's key again: the key database may have been
  /// switched while the tab was out of sight.
  void showEvent(QShowEvent* event) override;
  /// Keeps the action row's wording in step with the room it has.
  void resizeEvent(QResizeEvent* event) override;
  void dragEnterEvent(QDragEnterEvent* event) override;
  void dragMoveEvent(QDragMoveEvent* event) override;
  /// Attaches dropped files.
  void dropEvent(QDropEvent* event) override;
  /// Refreshes the address hints when an address field is entered, so keys
  /// imported since the tab opened are offered too.
  auto eventFilter(QObject* watched, QEvent* event) -> bool override;

 private slots:
  void slot_add_attachment();
  /// Attaches the files at @p paths, reporting any that cannot be read.
  void attach_paths(const QStringList& paths);
  void slot_remove_attachment();
  void slot_save_attachment();
  void slot_save_all_attachments();
  /// The attachment list's own menu, for the row at @p pos.
  void slot_attachment_menu(const QPoint& pos);
  void slot_selection_changed();
  /// Opens a new tab holding a message derived from this one. The current
  /// document is only read: deriving never modifies what it derives from.
  void slot_derive_message(int mode);
  /// Lifts the outermost signature off the message, leaving an ordinary one.
  void slot_remove_protection_layer();
  /// Freezes the message and opens the send dialog. Reads the document only.
  void slot_send_message();
  /// Puts the message as it is now in the account's Drafts folder, in place
  /// of the copy this tab saved there before.
  void slot_save_draft();

 private:
  /// The line above the message saying where it is in the Mailbox.
  auto build_origin_bar() -> QWidget*;
  void refresh_origin_bar();
  /// The account Save Draft writes to: the one the tab came from, else the
  /// one the message is from, else the default.
  [[nodiscard]] auto draft_account() const -> std::optional<MailAccountConfig>;
  /// The message as Save Draft stores it; changes nothing about the tab.
  auto draft_bytes() -> QByteArray;

  /// Rebuilds the attachment table from `message_`.
  void refresh_attachments();
  /// Shows and enables the attachment row from EMailAttachmentBar().
  void apply_attachment_bar();
  /// Shows the message's actions on the row or in More, by EMailActionBar().
  void apply_action_bar();
  /// The row's summary text for the attachments in `message_`.
  [[nodiscard]] auto attachment_summary() const -> QString;
  /// Whether the full list is open, as the section decides it.
  [[nodiscard]] auto attachment_list_open() const -> bool;
  /// The rows Save, Open and Remove act on; see EMailAttachmentTargets().
  [[nodiscard]] auto attachment_target_rows() const -> QList<int>;
  /// Writes the header and body widgets from `message_`.
  void refresh_fields();
  /// Reads the header and body widgets back into `message_`.
  void collect_fields();
  /// Marks the view edited, emitting SignalContentModified for every edit.
  void mark_dirty();
  /// Saves one attachment into `dir` under `name`, atomically.
  auto write_attachment(const EMailAttachment& att, const QString& dir,
                        const QString& name) -> bool;
  /// Asks where to put @p chosen and writes them there.
  ///
  /// Takes the attachments explicitly rather than reading the selection, so
  /// "save all" does not have to select everything to reuse this -- which left
  /// the whole list selected for whatever the user clicked next.
  void save_attachments(const QList<EMailAttachment>& chosen);
  /// Says @p note where the attachment count normally is, briefly.
  void report_attachment_status(const QString& note);
  /// Writes @p item's attachment somewhere temporary and hands it to the
  /// desktop. Refuses anything IsSafeToOpenAttachment() does not vouch for,
  /// and offers a save instead.
  void open_attachment(QTreeWidgetItem* item);
  /// Hands @p att to the host's key import.
  void import_attachment_key(const EMailAttachment& att);
  /// Says whether this message can be opened here, so the encrypted panel can
  /// answer "can I open this" before the user tries. Reads the recipient key
  /// ids out of the ciphertext and asks the key database for them; @p named is
  /// only used for the address-matching fallback below.
  void refresh_locked_capability(const QStringList& named);
  /// Renders one verdict from refresh_locked_capability().
  void show_decrypt_capability(const EMailDecryptCapability& capability);
  /// The guess of last resort, for a message whose own recipients could not be
  /// read: does this user hold a private key for any of @p named?
  void refresh_locked_capability_by_address(const QStringList& named);
  /// Every OpenPGP key part carried by the parsed message, in tree order.
  [[nodiscard]] auto message_key_parts() const -> QList<const EMailPart*>;
  /// Imports all of them, then asks the Security tab to describe the keyring
  /// as it now is.
  void import_message_keys();
  void build_ui();
  /// The single place every colour in this view is decided. Run at the end of
  /// build_ui() and again on a theme change, so nothing is coloured twice and
  /// nothing keeps the old theme's greys. Must not touch fonts.
  void apply_colors();
  /// Puts focus where this tab is about to be used: the recipient of a draft,
  /// the body of a message that arrived.
  void focus_first_field();
  /// Who this tab sends as, with its key checked in the key database in use.
  [[nodiscard]] auto tab_identity() const -> std::optional<MailIdentity>;
  /// The same, read from @p senders already loaded.
  [[nodiscard]] auto tab_identity(const EMailSenders& senders) const
      -> std::optional<MailIdentity>;
  /// Shows on From whether the sending identity's key can sign here, and
  /// offers the identity chooser while the message can be edited.
  void refresh_from_identity();
  /// A message nobody has sent yet: one written here, or one that came with
  /// no Message-ID (a reply or forward, a draft brought back).
  [[nodiscard]] auto is_being_written() const -> bool;
  /// The From field's drop-down: every address the accounts send as.
  void show_identity_menu();
  /// Starts a new message from the account's own address, when its key can
  /// sign here. A starting value: the tab is not edited by it.
  void prefill_from();
  /// The keys an answer to this message starts from: whom it was encrypted
  /// to, and who signed it, if a signature verified.
  [[nodiscard]] auto answer_keys() const -> EMailReplyKeys;
  /// An answer, shown for the first time: sets the ticks to exactly the keys
  /// the answered message's keys choose for its addresses (EMailAnswerTicks),
  /// none included, quietly and once.
  void tick_answer_keys();
  /// Runs tick_answer_keys() once, when the tab is an answer on screen.
  void maybe_tick_answer_keys();
  /// Why the document may not be modified, if it may not.
  [[nodiscard]] auto content_lock() const -> EMailLockReason;
  /// Applies content_lock() to every widget that can modify the document.
  /// The single place that decides what is editable, so the two reasons a
  /// message can be locked cannot drift apart.
  void apply_content_lock();
  /// Makes the lock visible rather than merely effective.
  ///
  /// A read-only QLineEdit is drawn exactly like an editable one, so without
  /// this the user meets a form that silently swallows every keystroke. Locked
  /// fields lose their frame and their input background and become what they
  /// actually are: the message, displayed.
  void style_as_locked(bool locked);
  /// True when the content may be changed. Otherwise explains why not, and
  /// for a signed message offers to remove the signature, then returns false.
  auto refuse_when_locked(const QString& what) -> bool;
  /// Builds the details window, hidden, along with the rest of the view. The
  /// three inspection views live in its tab widget; a tab widget is the right
  /// shape in a window of its own, where there is no outer row of tabs for it
  /// to compete with.
  void build_details_dialog();
  /// Opens that window, raising it if it is already open.
  void open_details();
  /// Opens it on the Security tab, revealing @p section. How the security menu
  /// answers its own questions: opening a window and leaving the user to find
  /// the row themselves answers a different, easier question.
  void open_details(const QString& section);
  /// Whether the details window is on screen right now.
  [[nodiscard]] auto details_visible() const -> bool;
  /// Brings the visible tab in line with edits made to the message, and
  /// re-derives the security tab when that is the one being looked at. The
  /// lazy half of what the old tab-change handler did.
  void sync_details();
  /// Writes the details window's size and current tab to the host settings.
  void persist_details_state();
  /// Asks for that write a moment from now, so a window being resized does not
  /// write a settings file per pixel.
  void schedule_persist();
  /// Drops the wording from the message actions when the row has run out of
  /// room for it, and puts it back when there is room again. The view controls
  /// and the security state keep theirs: those are read at a glance, while
  /// Reply and Forward are recognisable as icons and keep their tooltips.
  void refresh_action_density();
  /// Builds the panel shown in place of a body that is still ciphertext.
  auto build_locked_panel() -> QWidget*;
  /// Writes that panel from what is knowable without decrypting.
  void refresh_locked_panel();
  /// Rebuilds the security button's menu for the current state.
  void rebuild_security_menu();
  /// Builds the message surface, which holds the editable message itself.
  auto build_message_surface() -> QWidget*;
  /// Reparses `last_source_` into the tree the inspection views render.
  void refresh_structure();
  /// Brings the inspection views back in line with edits made to the message,
  /// re-deriving the document from the editor before reparsing it.
  ///
  /// Deferred until a section is actually looked at rather than run per
  /// keystroke: serializing re-encodes every attachment, which is far too
  /// expensive to repeat while someone is typing.
  ///
  /// Only ever does anything once the view is dirty, so a message that is
  /// merely being inspected is never reserialized.
  void sync_inspection();
  /// Writes what the message IS onto the security button, and rebuilds the
  /// menu of what can be done about it. The button keeps itself fitted to
  /// whatever room the action row leaves it.
  void refresh_security_button();
  /// Recolours the security button from the current state, and nothing else.
  /// The half of refresh_security_button() that a repaint may run.
  void paint_security_button();
  /// Refreshes the Security section from what parsing and any completed
  /// operation have established. Read-only: it never writes the document, so
  /// opening the section cannot change the bytes.
  void refresh_security();
  /// What the security surface may claim, from structure AND verification.
  /// Quotes the cached result rather than deriving a second opinion.
  [[nodiscard]] auto security_badge() const -> EMailBadgeState;

  /// Forgets the cached answer. For when the document or the keyring beneath
  /// it has changed and the answer is about neither of them any more.
  void discard_verification();
  /// Chooses between the formatted and plain renderings of the body, and
  /// shows the toggle only when the message actually offers both.
  void refresh_body_view();
  /// Show the HTML @p body formatted, in the Host's HTML view. false when it
  /// could not be, and the source stays on screen.
  auto show_rendered_body(const EMailPart* body) -> bool;
  /// The formatted view went away or could not show the body: back to the
  /// source, and the reader is told by the banner.
  void fall_back_to_source();
  /// Whether "Show Preview" is offered, and what it says.
  void apply_render_toggle(bool locked);
  /// Enables Send when the message could actually go out, and says why not
  /// when it could not.
  void refresh_send_state();
  /// Select Keys: ticks the keys of the sender and the recipients in the Key
  /// ToolBox, asking which one where an address has several.
  void select_recipient_keys();
  /// Ticks @p fingerprints, then says what could not be found.
  void apply_recipient_keys(int channel, const QStringList& fingerprints,
                            const QStringList& missing);
  /// Enables or disables one action, and when disabled puts @p why in its
  /// tooltip in place of what it normally says. Never changes visibility.
  void set_action_available(QAction* action, bool available,
                            const QString& why);
  /// Offers the keyring's addresses as hints on the address fields, once per
  /// key database until a keyring or accounts notice.
  void install_address_hints();
  /// Updates the short note about how the body is being shown.
  /// Shows or hides the Cc and Bcc rows. Never clears them: collapsing a row
  /// is a view choice, not a decision to discard what is in it.
  void set_cc_bcc_visible(bool visible);

  EMailMetaData message_;
  /// The parsed tree behind the inspection views. Rebuilt on every load and
  /// never written back -- inspection is byte-preserving.
  EMailPart tree_root_;
  /// Some message this tab has held was encrypted: what is derived from it
  /// should be too.
  bool seen_encrypted_{false};
  /// What became of this message when it was sent from here, for the
  /// origin line; empty until then.
  QString sent_note_;
  QList<EMailSignatureRegion> regions_;
  EMailSecurityState security_state_{EMailSecurityState::kPLAIN};
  /// The one verification answer this view renders from -- the badge, the
  /// attachment list and the Security section all read it, and none of them
  /// works anything out for itself. Produced by the host, not here. Empty
  /// until a verification the user asked for has come back.
  EMailVerificationResult cached_verification_;
  QList<EMailRecipientRow> recipient_rows_;
  /// Whether edits have left the inspection views describing an older document
  /// than the one the editor now holds.
  bool inspection_stale_{false};
  /// How this tab is currently displaying things. Not message state and not
  /// envelope state, and never persisted.
  EMailViewState view_state_;
  /// Blind recipients and other envelope state. Kept beside the document
  /// rather than in it: BCC never becomes a header, so it cannot live in
  /// EMailMetaData without leaking into the message.
  EMailComposeState compose_;
  /// The document as it was last loaded or written. Kept so a serialization
  /// that fails can hand back what was there rather than a lossy substitute.
  QByteArray last_source_;
  /// Bytes produced by lifting a protected layer off the message, waiting to
  /// be handed to the host verbatim. Kept apart from last_source_ so
  /// SaveToSource() can tell "taken out of the original" from "built from the
  /// fields" -- only the latter may go through BuildMimeEML.
  QByteArray pending_replacement_;
  /// Directories holding attachments written out to be opened. Kept for the
  /// life of the tab rather than the call: the viewer is another process and
  /// may still be reading the file long after openUrl() returned. Removed when
  /// the tab closes, the last moment they are still ours to remove.
  std::vector<std::unique_ptr<QTemporaryDir>> temp_dirs_;
  bool dirty_{false};
  /// Every edit and every load of other bytes, counted: a draft save marks
  /// the tab saved only when nothing changed while it ran.
  quint64 changes_{0};
  bool loading_{false};
  /// Whether the body on screen is HTML being shown as its own source. Set by
  /// EMailBodyView rather than derived here, so the notice cannot claim
  /// something different from what the view actually did.
  bool body_is_html_{false};
  /// Whether the reader asked to see this HTML body formatted. Per tab and
  /// never remembered: every message opens as its source.
  bool show_rendered_{false};
  /// When set, this document cannot be modified or reserialized at all.
  bool forensic_{false};
  /// Whether this tab was opened on a message someone else produced, as
  /// opposed to a draft being written here. Set once, when the document is
  /// loaded, and deliberately NOT cleared by re-serialization: a received
  /// message stays a received message after the user edits it.
  ///
  /// Distinct from @ref source_is_original_, which is about the BYTES being
  /// pristine. The two answer different questions and diverge the moment an
  /// opened message is edited.
  bool document_is_received_{false};
  /// Whether the document had no Message-ID when it was loaded, i.e. nobody
  /// has sent it yet. Decided at load and kept, like document_is_received_:
  /// collect_fields() mints a Message-ID as soon as a draft has a sender, so
  /// asking "has it got one?" later made a reply being written look like a
  /// received message, and its Send button vanished.
  bool loaded_without_id_{false};
  /// The last SaveToSource() could not build the message and handed back
  /// the previous bytes instead; PrepareSave() refuses to write those.
  bool serialize_failed_{false};
  /// Whether @ref last_source_ holds bytes this program did NOT produce --
  /// a message as it was loaded, or an entity lifted out of one. Only those
  /// may be submitted verbatim; bytes our own serializer wrote carry nothing
  /// worth preserving, and reusing them costs the message its Message-ID.
  bool source_is_original_{false};
  /// Where the message came from in the Mailbox, and what it answers.
  std::optional<EMailTabOrigin> origin_;
  /// When this tab last saved its draft to the mailbox.
  QDateTime draft_saved_at_;
  QString draft_note_;
  bool saving_draft_{false};
  /// The account a save in progress goes to, shown on the origin bar.
  QString saving_draft_to_;

  QLineEdit* from_edit_{};
  QLineEdit* to_edit_{};
  QLineEdit* cc_edit_{};
  QLineEdit* bcc_edit_{};
  QLineEdit* subject_edit_{};
  /// On From: opens the identity chooser.
  QAction* from_choose_act_{};
  /// On From: the sending identity's key cannot sign in this key database.
  QAction* from_warning_act_{};
  /// Collects a burst of typing in From into one key check.
  QTimer* identity_timer_{};
  /// The channel the address hints were built for; -1 when they are to be
  /// built again. A large keyring takes long enough to list that doing it on
  /// every focus change shows.
  int hints_channel_ = -1;
  /// Whom the message this tab shows was encrypted to. Kept through an
  /// in-place decrypt, which is when it can no longer be read off the bytes.
  EMailReplyKeys message_keys_;
  /// tick_answer_keys() has run.
  bool answer_keys_ticked_{false};
  QToolButton* cc_bcc_toggle_{};
  QToolButton* select_keys_button_{};
  QFormLayout* header_form_{};
  QPlainTextEdit* body_edit_{};
  /// Formatted rendering of an HTML body, shown instead of the editor while
  /// reading. Never fetches anything from the network.
  EMailBodyView* body_view_{};
  /// Where the formatted view of an HTML body goes, empty until asked for.
  /// What is drawn in it is the Host's: an engine this module never sees,
  /// under a policy that loads nothing from the network.
  QWidget* rendered_slot_{};
  gf::ui::HtmlView html_view_;
  QPushButton* render_toggle_{};
  QStackedWidget* body_stack_{};
  /// The message's commands. Each owns its shortcut and is registered on the
  /// view, so the shortcut works wherever the command is shown.
  QAction* reply_act_{};
  QAction* reply_all_act_{};
  QAction* forward_act_{};
  QAction* send_act_{};
  QAction* details_act_{};
  /// The Read-only lock; its state is shown by read_only_label_.
  QAction* forensic_act_{};
  QAction* save_draft_act_{};
  QFrame* origin_bar_{};
  /// "Mailbox › Alice › Inbox", "Mailbox" a link back to the message.
  QLabel* origin_path_{};
  /// What the tab is to that message: a draft, a reply, sent.
  QLabel* origin_text_{};
  /// Keep Open, for a tab the next message read would replace.
  QLabel* origin_link_{};
  /// The row's buttons for those commands (see EMailActionBar()).
  QToolButton* reply_button_{};
  QToolButton* reply_all_button_{};
  QToolButton* forward_button_{};
  QToolButton* send_button_{};
  QToolButton* add_button_{};
  QToolButton* attachments_button_{};
  QToolButton* more_button_{};
  QMenu* more_menu_{};
  QAction* more_answer_separator_{};
  QAction* more_lock_separator_{};
  QLabel* read_only_label_{};
  /// What each action says when it is available, captured the first time it
  /// is disabled so the explanation can be swapped in and back out.
  QHash<QAction*, QString> action_tooltips_;
  QTreeWidget* attachment_list_{};
  /// The hairline between the envelope and the body.
  QFrame* envelope_rule_{};
  /// The "From:", "To:" and so on. Kept so apply_colors() can find them again.
  QList<QLabel*> captions_;
  /// The attachment row's summary: the one part, or how many there are.
  QLabel* attachment_heading_{};
  QLabel* attachment_icon_{};
  QLabel* attachment_title_{};
  /// The action row's Attachments menu and what is in it.
  QMenu* attachment_menu_{};
  QAction* attachment_edit_separator_{};
  QAction* attachment_open_act_{};
  QAction* attachment_save_act_{};
  QAction* attachment_save_all_act_{};
  QAction* attachment_attach_act_{};
  QAction* attachment_remove_act_{};
  /// Expand / Collapse for the full attachment list.
  QToolButton* attachment_toggle_{};
  /// The user's choice for this tab; the list starts collapsed.
  bool attachments_expanded_ = false;
  QLabel* unsigned_notice_{};
  QToolButton* security_button_{};
  QMenu* security_menu_{};
  /// Whether this user can open the encrypted message in front of them.
  QLabel* locked_capability_{};
  /// Says why the message cannot be edited, when it cannot.
  QLabel* locked_notice_{};
  /// Carries locked_notice_ and its icon as one tinted strip, so the reason
  /// reads as the message's state rather than as a footnote under the body.
  QFrame* locked_banner_{};
  QLabel* locked_banner_icon_{};
  /// Shown in place of the body while the message is still ciphertext.
  QWidget* locked_panel_{};
  QLabel* locked_heading_{};
  QLabel* locked_recipients_{};
  /// Everything that IS the message: the envelope, the actions, the body and
  /// the attachments. The whole of this view -- what is merely KNOWN about the
  /// message lives in a window of its own.
  QWidget* message_surface_{};
  /// The From/To/Subject form, wrapped so the raw source mode can take it off
  /// screen in one call. It describes the message, and the raw mode is showing
  /// bytes it does not necessarily describe any more.
  QWidget* envelope_box_{};
  /// The attachment heading, list, notice and buttons, wrapped for the same
  /// reason.
  QWidget* attachment_box_{};
  /// The details window and its tabs. Built with the view and hidden until it
  /// is asked for, and kept afterwards, so closing and reopening it does not
  /// lose the tab or the size.
  QDialog* details_dialog_{};
  QTabWidget* details_tabs_{};
  /// Coalesces settings writes, so a window being dragged to a new size does
  /// not write a settings file per pixel.
  QTimer* persist_timer_{};
  /// Whether the message actions are currently showing icons alone.
  bool actions_compact_{false};
  EMailStructureView* structure_view_{};
  EMailHeaderView* header_view_{};
  EMailSecurityView* security_view_{};
};

/**
 * @brief Opens the reply, reply-all or forward of @p source in a new tab.
 *
 * What a tab's Reply buttons and the Mailbox both do. @p compose, when given,
 * is the account the new message is written with and what it answers; the
 * new tab claims it, marked as an answer (EMailTabOrigin::answers) given or
 * not. Without @p quote nothing of @p source's body is quoted.
 * Failures are told over @p parent. GUI thread.
 */
void EMailOpenDerived(const EMailMetaData& source, EMailReplyMode mode,
                      const std::optional<EMailTabOrigin>& compose, bool quote,
                      QWidget* parent);
