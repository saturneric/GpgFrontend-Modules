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

#include <QByteArray>
#include <QDateTime>
#include <QList>
#include <QString>
#include <QStringList>

// vmime
// The test target defines this on the command line; the module build does
// not, so it is set here and guarded rather than assumed either way.
#ifndef VMIME_STATIC
#define VMIME_STATIC
#endif
#include <vmime/vmime.hpp>
// vmime extra
#include <vmime/contentDispositionField.hpp>
#include <vmime/contentTypeField.hpp>

/**
 * @brief One non-protocol part of a message.
 *
 * "Attachment" here means every part that is not the message body and not an
 * OpenPGP control part -- so it covers inline images as well as things the
 * user would call an attachment.
 */
struct EMailAttachment {
  QString filename;   ///< as it arrived; NOT safe to use as a path
  QString mime_type;  ///< e.g. "application/pdf"
  QString description;
  QString disposition;  ///< "attachment" or "inline"
  QByteArray data;      ///< decoded content

  /// application/pgp-keys, which the UI can offer to import rather than save.
  bool is_openpgp_key{false};

  /// Whether this part sits inside the multipart/signed subtree. Only those
  /// parts are covered by the signature; anything else arrived unauthenticated
  /// and must be shown as such, however trustworthy the rest of the message
  /// looks.
  bool inside_signed_part{false};
};

/**
 * @brief How far verification of this message's signed regions has got.
 *
 * Three states rather than a flag because a signed message with no results is
 * ambiguous between "nothing has looked at this yet" and "something looked and
 * found nothing to say", and those call for different words and different
 * offers. With a flag, the Security tab said "nothing has verified it yet" for
 * both, and a verification that came back empty left the user with no way to
 * know it had run and no way to ask again.
 */
enum class EMailVerifyState : uint8_t {
  kNOT_ATTEMPTED = 0,  ///< no verification has run against this document
  kATTEMPTED_EMPTY,    ///< one ran and produced no results
  kVERIFIED,           ///< one ran and produced results
};

/**
 * @brief What an OpenPGP message claims to be, judged from structure alone.
 *
 * Derived by walking content types; no cryptography and no network. It exists
 * to tell the user which action applies before they click anything, not to
 * decide whether a message is trustworthy -- that is what verify and decrypt
 * are for. Deliberately more forgiving than the strict RFC 3156 validator in
 * EMailBasicGpgOpera.cpp, which runs during verify and is allowed to refuse.
 */
enum class EMailSecurityState : uint8_t {
  kPLAIN = 0,         ///< no OpenPGP structure at all
  kSIGNED,            ///< multipart/signed
  kENCRYPTED,         ///< multipart/encrypted
  kSIGNED_ENCRYPTED,  ///< both present, in either nesting order
  kMALFORMED_PGP,     ///< claims OpenPGP but the structure does not hold up
};

/**
 * @brief One multipart/signed subtree: the exact bytes that are being signed.
 *
 * Structure only. Whether anything actually verifies over these bytes is not
 * knowable at parse time and is never stored here -- see EMailSignatureResult.
 */
struct EMailSignatureRegion {
  int region_id{};        ///< stable pre-order id, carried through verification
  int nesting_depth{};    ///< 0 == outermost region
  qint64 raw_offset{-1};  ///< the signed entity, as an offset into the ORIGINAL
  qint64 raw_length{0};   ///< bytes -- never into anything reserialized

  /// micalg as DECLARED in the Content-Type header. An assertion by whoever
  /// wrote the message, not cryptographic truth: compare it against the hash
  /// algorithm the signature itself reports and warn when they disagree.
  QString declared_micalg;

  /// EMailPart::index of the entity being signed and of the signature that
  /// signs it. Recorded so a nested region can be verified on its own rather
  /// than only the outermost one.
  /// The signed entity is itself a multipart/encrypted. The signature is
  /// then over CIPHERTEXT: it says who wrapped the encrypted blob, and says
  /// nothing at all about the plaintext that comes out of it. Structural
  /// containment inside a signed subtree is not authentication of the content
  /// the user ends up reading, and the two must never be shown as the same
  /// thing -- anyone can take someone else's ciphertext and sign it.
  bool covers_ciphertext_only{false};

  int signed_part_index{-1};
  int signature_part_index{-1};
};

/**
 * @brief What the security surface is entitled to claim about a message.
 *
 * Structure alone can say a message CARRIES a signature. It cannot say the
 * signature is good, and it certainly cannot say who sent the message -- the
 * badge used to be derived from ClassifyOpenPGPStructure() and nothing else,
 * so a multipart/signed whose signature part held forty bytes of garbage read
 * as "Signed" in the same accent colour as a verified one.
 *
 * The states below are ordered by how much is known and how badly it went.
 */
enum class EMailBadgeState : uint8_t {
  kNOT_PROTECTED = 0,  ///< no OpenPGP structure at all
  kMALFORMED,          ///< claims OpenPGP; the structure does not hold up
  kENCRYPTED_ONLY,     ///< encrypted, with nothing signed
  kSIGNED_UNVERIFIED,  ///< carries a signature nothing has checked yet

  // The signed outcomes, ordered worst-last. A message is only as good as its
  // weakest signature, so combining several is a maximum over this order --
  // reporting the best of them is how a second signature becomes a second
  // attempt.
  kSIGNED_GOOD,  ///< checked, and it verified
  /// Every signature checked is good, but the message also carries content
  /// outside all of them, which anyone in the path could have added. Never
  /// shown as good: a forwarded signed message wrapped beside new text is
  /// exactly this shape.
  kSIGNED_PARTIAL,
  kSIGNED_EXPIRED,      ///< verified against an expired signature or key
  kSIGNED_UNKNOWN_KEY,  ///< checked; the key is not in the keyring
  kSIGNED_MISMATCH,     ///< verified, but not by the address it comes from

  /// The check was attempted and could not produce an answer -- the engine
  /// failed, or a signature part yielded no result at all. Distinct from
  /// kSIGNED_UNVERIFIED, which means nobody has looked yet, and ranked below
  /// kSIGNED_BAD, because a definite forgery outranks an inconclusive check.
  /// This is the BADGE's word for it; whether a check ran at all is carried
  /// separately in EMailVerifyExec and is never inferred from this order.
  kSIGNED_ERROR,
  /// Mathematically valid, but made by a key its certificate does not
  /// authorize to sign. A definite verdict, so it outranks kSIGNED_ERROR; not
  /// evidence that the bytes were changed, so it stays below kSIGNED_BAD.
  kSIGNED_UNAUTHORIZED_KEY,
  kSIGNED_BAD,  ///< bad, invalid or made by a revoked key
};

/**
 * @brief Whether the check RAN. Never a verdict about a signature.
 *
 * Execution and cryptography are different questions, and collapsing them
 * loses the only distinction that tells a user whether to try again: "we
 * checked and it is bad" is final, "we could not check" is not. The badge
 * needs one word for both (kSIGNED_ERROR); everything that has to tell them
 * apart reads this instead.
 */
enum class EMailVerifyExec : uint8_t {
  kOK = 0,        ///< the engine produced a cryptographic answer
  kENGINE_ERROR,  ///< the verify call itself failed
  kNO_RESULT,     ///< the call returned, reporting no signature at all
};

/**
 * @brief How loudly to say it.
 *
 * kDANGER is reserved for a message that is actively wrong, so that it keeps
 * meaning something. A missing key and a forged signature used to share one
 * amber, which made the amber unreadable.
 */
enum class EMailBadgeTone : uint8_t {
  kMUTED = 0,  ///< ordinary, not a fault
  kGOOD,
  kWARN,
  kDANGER,
};

/**
 * @brief What a message in a folder listing says about its own protection.
 *
 * Read from the top-level Content-Type alone, before anything is downloaded,
 * so it is a CLAIM about the shape and never a verdict: a multipart/signed
 * marked kSIGNED may carry a forged or broken signature. It decides only which
 * marker a row shows. What the message really is gets decided once it is
 * opened, by the same checks every other message goes through.
 */
enum class EMailListedProtection : uint8_t {
  kNONE = 0,   ///< nothing in the listed header points at OpenPGP
  kSIGNED,     ///< multipart/signed, protocol application/pgp-signature
  kENCRYPTED,  ///< multipart/encrypted, protocol application/pgp-encrypted
  /// An armored OpenPGP block in a body that is not PGP/MIME. Only known once
  /// the message has been fetched; a listing never reports it.
  kINLINE,
};

/**
 * @brief What is known about a listed message's protection beyond its shape.
 *
 * The listing only says a message is signed or encrypted. What the Mailbox
 * finds out afterwards, by checking it in the background or because the user
 * verified it, is kept here, per message, so the table can say it.
 */
struct EMailRowCheck {
  enum class State : uint8_t {
    kUNKNOWN = 0,  ///< not looked at yet
    kPENDING,      ///< being looked at
    kKEY_MISSING,  ///< signed by a key that is not in the keyring
    kGOOD,         ///< a good signature
    kBAD,          ///< a signature that does not verify
    kCAVEAT,       ///< checked, with a caveat @ref detail names (expired...)
    kERROR,        ///< could not be checked
    kCAN_DECRYPT,  ///< encrypted to a key whose secret part is here
    kNO_SECRET,    ///< encrypted, but to no secret key here
  };

  State state{State::kUNKNOWN};
  /// Who or what: the signer's name, the key ID that was missing, or the
  /// caveat. Plain text.
  QString detail;
};

/**
 * @brief One MIME part, as a listing's BODYSTRUCTURE describes it.
 *
 * Structure only, never bytes: enough to name an attachment, or to fetch just
 * one part -- a detached signature, the head of a ciphertext -- without
 * downloading the message.
 */
struct EMailPartInfo {
  /// The IMAP section that addresses it ("2", "1.2"); empty for the body of
  /// a message that is not multipart.
  QString section;
  QString mime_type;  ///< lower case, "application/pgp-signature"
  QString name;       ///< the file name it advertises; empty when none
  qint64 size{0};     ///< octets as sent, in its transfer encoding
  int depth{0};       ///< 0 for the top-level part
  bool attachment{false};
};

/**
 * @brief What a listed message's structure says, before any of it is read.
 *
 * Like EMailListedProtection, a claim about the shape. It is what lets a
 * mailbox fetch only the signature part to learn who signed, or only the head
 * of the ciphertext to learn who it is for.
 */
struct EMailListedStructure {
  EMailListedProtection protection{EMailListedProtection::kNONE};
  /// The application/pgp-signature part of a multipart/signed; empty if none.
  QString signature_section;
  qint64 signature_size{0};
  /// The ciphertext part of a multipart/encrypted; empty if none.
  QString encrypted_section;
  qint64 encrypted_size{0};
  /// What a reader would call attachments: the PGP/MIME machinery is left
  /// out, an attached key is not.
  QList<EMailPartInfo> attachments;
  /// An application/pgp-keys part is attached: the sender offers a key.
  bool offers_key{false};
};

/**
 * @brief One concrete verification result over one region.
 *
 * A region may carry more than one signature, so the relationship is
 * region -> 0..N results. Never assume 1:1, and never pair a result to a
 * region by list position: @ref region_id is the only valid join.
 */
struct EMailSignatureResult {
  int region_id{-1};
  QString fingerprint;
  QString pubkey_algo;
  QString hash_algo;  ///< what the signature reports, unlike declared_micalg
  QString uid;
  QDateTime sign_time;
  /// Mirrors GpgSigValidity, but defaults to -1 rather than 0: 0 is
  /// kFULLY_VALID, so an absent or unparseable field would otherwise read as a
  /// fully valid, fully trusted signature. -1 falls through to "unknown" and
  /// is not treated as good.
  int validity{-1};
  QStringList warnings;

  /// Set when the region's declared_micalg disagrees with hash_algo.
  bool micalg_mismatch{false};
};

/**
 * @brief What one verification pass found about one region.
 *
 * The per-region half of EMailVerificationResult: one entry per region that
 * was looked at, joined to EMailSignatureRegion and EMailSignatureResult by
 * @ref region_id -- never by list position.
 */
struct EMailRegionVerdict {
  int region_id{-1};
  int nesting_depth{};
  bool covers_ciphertext_only{false};

  /// The bytes this region covers were not in MIME canonical form when they
  /// were verified. Decided by the verifier, on the exact slice it handed the
  /// engine, so that no consumer has to re-derive it and reach a different
  /// answer. It EXPLAINS a failure; it never rescues one.
  bool signed_bytes_non_canonical{false};

  EMailVerifyExec exec{EMailVerifyExec::kOK};
  EMailBadgeState verdict{EMailBadgeState::kSIGNED_UNVERIFIED};
};

/**
 * @brief One recipient an encrypted message was actually encrypted to.
 *
 * The encryption side of the picture. What the headers say is a separate
 * thing, and the two are compared rather than conflated.
 */
struct EMailRecipientInfo {
  QString uid;  ///< empty when the key is not in the local keyring
  QString fingerprint;
  QString key_id;
  QString pubkey_algo;
  bool key_found{false};
  /// True when key_id/pubkey_algo describe the primary key rather than the
  /// encryption subkey actually used. GnuPG does not report the subkey.
  bool algo_is_primary_key{false};
  /// The sender asked the engine to withhold the recipient key id, so this
  /// recipient is deliberately unidentifiable rather than missing.
  bool hidden{false};
};

/**
 * @brief One key an encrypted message was encrypted to.
 *
 * Mirrors GFGpgEncRecipient. This is read out of the message itself, before
 * anything is decrypted, which is what makes it able to answer a question no
 * address ever could: a message is encrypted to a KEY, usually an encryption
 * subkey whose UID address need not appear in the headers at all.
 */
struct EMailEncRecipient {
  QString key_id;  ///< as the message names it: key id, or v6 fingerprint
  QString pub_algo;
  QString fingerprint;  ///< of the resolved key; empty when unresolved
  QString uid;          ///< of the resolved key; empty when unresolved
  bool key_found{false};
  /// The secret half is held. The only field that answers "can this be opened".
  bool has_secret{false};
  /// The key id was withheld on purpose, so this recipient is unidentifiable
  /// rather than missing -- and may well be the user.
  bool hidden{false};
};

/**
 * @brief Whether this message can be opened on this computer.
 */
enum class EMailDecryptVerdict : uint8_t {
  kCAN_OPEN = 0,  ///< a secret key for one of the recipients is held
  kCANNOT_OPEN,   ///< every recipient is named, and none of them is us
  kUNKNOWN,       ///< nothing conclusive: no recipients readable, or hidden
};

/**
 * @brief The verdict plus whatever identifies it to the user.
 */
struct EMailDecryptCapability {
  EMailDecryptVerdict verdict{EMailDecryptVerdict::kUNKNOWN};
  /// Keys the secret half is held for, named as helpfully as possible: the
  /// UID when the key resolved, otherwise the key id.
  QStringList holding;
  /// True when at least one recipient was deliberately anonymous, which is why
  /// a kUNKNOWN verdict is not a kCANNOT_OPEN one.
  bool has_hidden{false};
};

/**
 * @brief How one address or encryption recipient lines up with the other side.
 *
 * Deliberately asymmetric. An addressed recipient who cannot decrypt is a real
 * problem: they were told the message is for them and it is not. A recipient
 * that does not appear in the headers is ordinary -- BCC, an archive or
 * self-encryption key, or a deliberately hidden recipient -- and reporting it
 * as suspicious would cry wolf on everyday, correct messages.
 */
enum class RecipientMatch : uint8_t {
  kMATCHED = 0,              ///< addressed and encrypted to
  kADDRESSED_NOT_ENCRYPTED,  ///< WARNING: they cannot read it
  kENCRYPTED_NOT_ADDRESSED,  ///< informational: BCC, archive or sender key
  kHIDDEN_RECIPIENT,         ///< the key id was withheld on purpose
};

/**
 * @brief One row of the recipient cross-check.
 */
struct EMailRecipientRow {
  QString address;  ///< from the headers; empty for an unaddressed recipient
  QString header_field;  ///< "To", "Cc" or "Bcc"; empty when not addressed
  RecipientMatch match{RecipientMatch::kMATCHED};
  EMailRecipientInfo info;  ///< encryption side; default when not encrypted to
};

/**
 * @brief One node of the parsed MIME tree.
 *
 * Offsets index the original message bytes, which is what makes byte-exact
 * signature coverage and a truthful raw-header view possible. Nothing here is
 * derived from a reserialization.
 */
struct EMailPart {
  int index{};  ///< stable pre-order id
  int depth{};

  QString content_type;  ///< lowercased, e.g. "text/plain"
  /// Content-Type protocol=, lowercased: whose signature a multipart/signed
  /// carries, "application/pgp-signature" for OpenPGP.
  QString protocol;
  QString charset;
  QString disposition;
  QString filename;
  QString content_id;  ///< Content-ID with the angle brackets stripped
  QString transfer_encoding;

  /// Decoded, in the order they appeared. The raw form lives in the byte
  /// slice; this is the semantic view.
  QList<QPair<QString, QString>> header_fields;

  qint64 raw_offset{-1};  ///< whole part (headers + body)
  qint64 raw_length{0};
  qint64 body_offset{-1};  ///< body only, so raw_offset..body_offset is the
  qint64 body_length{0};   ///< exact header block as it was written
  qint64 decoded_size{0};

  /// Decoded content of a leaf part, the OpenPGP protocol parts included.
  /// Empty for multiparts. Holds plaintext once a message has been decrypted,
  /// so it must be zeroed by whatever wipes the view.
  QByteArray data;

  bool is_protocol_part{false};  ///< application/pgp-encrypted | pgp-signature
  bool is_openpgp_key{false};
  bool is_multipart{false};
  int alternative_group{-1};  ///< siblings under one multipart/alternative
  bool is_selected_body{false};

  /// Every signature REGION covering this part, outermost first. Empty means
  /// no region covers it. A part under nested signatures carries several ids.
  QList<int> covered_by_regions;

  QList<EMailPart> children;
};

/**
 * @brief How seriously to take one finding.
 *
 * Three levels, and the gap between them matters. Most of what this tool
 * notices is worth stating and not worth alarming over; reserving the top
 * level for things that are actually wrong is what keeps it meaningful.
 */
enum class EMailFindingLevel : uint8_t {
  kNOTE = 0,  ///< worth knowing, not a problem
  kWARN,      ///< worth checking before trusting or sending
  kRISK,      ///< actively wrong or deceptive
};

/**
 * @brief One thing noticed about a message.
 *
 * Every check behind these is local and offline: they read the message that is
 * already open and nothing else.
 */
struct EMailFinding {
  EMailFindingLevel level{EMailFindingLevel::kNOTE};
  QString title;
  QString detail;
};

/**
 * @brief Compose/envelope state.
 *
 * Deliberately NOT part of EMailMetaData: none of it is a property of the
 * serialized message. BCC is the load-bearing case -- it must never reach a
 * header -- but the rule is general.
 */
struct EMailComposeState {
  /// Blind recipients: envelope only, never emitted as a header, and not
  /// used to choose encryption keys.
  QStringList bcc;
  QStringList extra_encrypt_keys;
};

/**
 * @brief Per-tab view/session state.
 *
 * Not envelope state and not message state: it says how this tab is currently
 * displaying things, nothing more. Never persisted, discarded with the tab.
 */
struct EMailViewState {
  bool remote_content_allowed{false};
};

struct EMailMetaData {
  // Basic MetaData
  QString from;
  QStringList to;
  QStringList cc;
  /// Blind recipients as they LITERALLY appeared in the source. Almost always
  /// empty: a correctly produced message does not carry this header at all.
  /// When it is present that is itself worth seeing, so it is parsed and
  /// shown -- but it is never written back. Blind recipients being composed
  /// live in EMailComposeState::bcc, which is not part of the message.
  QStringList bcc_header;
  QString subject;
  QDateTime datetime;
  QString micalg;
  /// One address each, as To and Cc: RFC 5322 allows several.
  QStringList reply_to;
  QString organization;

  /// Threading headers. Carried so a reply can point back at what it answers;
  /// this is per-message data, not a thread model -- nothing here tracks
  /// conversations or keeps state between messages.
  QString message_id;
  QString in_reply_to;
  QStringList references;

  // OpenPGP MetaData
  QString public_keys;
  QByteArray mime;

  /// Digest WE compute over the exact bytes a signature covers, so the user
  /// can confirm what was signed. This is not the signature's own hash
  /// algorithm -- see EMailSignatureRegion::declared_micalg for what the
  /// message claims, and EMailSignatureResult::hash_algo for what the
  /// signature actually reports.
  QString signed_entity_digest;
  QString signed_entity_digest_algo;

  /// Set when the bytes a signature covers are not in MIME canonical form,
  /// which means they are no longer the bytes that were signed. The usual
  /// cause is a program that rewrote the line endings while saving the
  /// message. It makes a verification fail in a way that looks exactly like a
  /// forgery, so it is worth reporting as the separate thing it is.
  bool signed_entity_non_canonical{false};

  QByteArray signature;
  QByteArray encrypted_data;

  /// Every multipart/signed subtree found while parsing, outermost first.
  /// Present whether or not anything has been verified yet.
  QList<EMailSignatureRegion> signature_regions;

  // Content
  QByteArray body;            ///< decoded text body, UTF-8
  QString body_content_type;  ///< e.g. "text/plain"
  QList<EMailAttachment> attachments;
};

/**
 * @brief Everything one verification pass found, for every consumer.
 *
 * There is exactly one of these per verification, and the status report, the
 * security badge, the security details and the attachment list all read it
 * rather than each asking the engine a question of their own. Two verifiers
 * over two byte sequences is how the same message came to be reported as
 * verified in one place and forged in another.
 */
struct EMailVerificationResult {
  EMailVerifyState state{EMailVerifyState::kNOT_ATTEMPTED};

  /// The one summary every surface quotes. Produced by AggregateVerification()
  /// and never recomputed by a consumer.
  EMailBadgeState overall{EMailBadgeState::kNOT_PROTECTED};

  QList<EMailSignatureRegion> regions;
  QList<EMailRegionVerdict> verdicts;
  QList<EMailSignatureResult> signatures;  ///< across ALL regions
  EMailMetaData meta;

  /// Both taken over the exact bytes this result was produced from -- the same
  /// representation that was verified, never a re-encoded or re-canonicalized
  /// copy of it. A result only describes the document it still matches; see
  /// VerificationMatchesSource().
  qint64 source_length{0};
  QByteArray source_sha256;

  // The engine's own analysis of the region that decided `overall`, kept so
  // the status report describes the same signature the badge does rather than
  // asking the engine a second question. Report-side only: these do NOT
  // travel to the page, which renders from the fields above.
  int report_status{0};
  QString report_detail;
  QString report_cards;
  QByteArray report_info_json;
};