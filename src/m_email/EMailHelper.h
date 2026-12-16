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

#include <QDateTime>
#include <QJsonObject>
#include <QString>

#include "EMailModel.h"

auto inline Q_SC(const std::string& s) -> QString {
  return QString::fromStdString(s);
}

/**
 * @brief A QString as vmime text, tagged UTF-8.
 *
 * vmime::text(std::string) assumes the *local* charset, so handing it UTF-8
 * bytes quietly replaces every non-ASCII character with '?'. Display names and
 * subjects must go through here so they survive RFC 2047 encoding.
 */
auto inline Q_TEXT(const QString& s) -> vmime::text {
  return {s.toStdString(), vmime::charsets::UTF_8};
}

/**
 * @brief Sink this translation unit reports diagnostics through.
 *
 * The MIME code is deliberately free of any GF SDK symbol so it can be linked
 * into a plain unit-test binary that has no module host behind it. Logging is
 * the one thing it did need from the SDK, so it is injected instead: the
 * module points this at its own logger during registration, and the tests
 * leave it at the default no-op.
 *
 * Never pass message content here -- sizes and digests only. See the note in
 * EMailBasicGpgOpera.cpp about what used to be logged.
 */
using MimeLogFn = void (*)(const QString&);

/**
 * @brief Points the diagnostic sink at @p fn. Passing nullptr restores the
 * default no-op sink.
 */
void SetMimeLogSink(MimeLogFn fn);

/**
 * @brief Reports one diagnostic through the current sink.
 */
void MimeLog(const QString& message);

/**
 * @brief
 *
 * @param prm_micalg_value
 * @return true
 * @return false
 */
auto IsValidMicalgFormat(const QString& prm_micalg_value) -> bool;

/**
 * @brief The worse of two operation statuses.
 *
 * The host reads a status as one of three buckets: greater than zero is OK,
 * zero is a warning, and negative is a failure. A composite operation is only
 * as good as its worst leg, so the aggregate is the minimum -- the same rule
 * GpgResultAnalyse::setStatus applies within a single operation.
 */
auto WorseStatus(int a, int b) -> int;

/**
 * @brief
 *
 * @param header
 * @param field_name
 * @return QString
 */
auto ExtractFieldValue(const vmime::shared_ptr<vmime::header>& header,
                       const QString& field_name) -> QString;

/**
 * @brief
 *
 * @param header
 * @param field_name
 * @return QString
 */
auto ExtractFieldValueText(const vmime::shared_ptr<vmime::header>& header,
                           const QString& field_name) -> QString;

/**
 * @brief
 *
 * @param header
 * @param field_name
 * @return QString
 */
auto ExtractFieldValueMailBox(const vmime::shared_ptr<vmime::header>& header,
                              const QString& field_name) -> QString;

/**
 * @brief The addresses of a header field, one entry per mailbox.
 *
 * A list, never joined: a display name may legitimately contain a comma, so
 * splitting a joined form back apart invents recipients.
 *
 * @param header
 * @param field_name
 * @return QStringList, empty when the field is absent
 */
auto ExtractFieldValueAddressListItems(
    const vmime::shared_ptr<vmime::header>& header, const QString& field_name)
    -> QStringList;

/**
 * @brief The named field, or nullptr when the header does not have it.
 *
 * vmime's own header::getField() creates and inserts a missing field, so it
 * cannot be used to ask whether a header is present without changing the
 * message. Every read of an optional field must come through here.
 *
 * @param header
 * @param field_name
 * @return vmime::shared_ptr<vmime::headerField>
 */
auto TryGetField(const vmime::shared_ptr<vmime::header>& header,
                 const QString& field_name)
    -> vmime::shared_ptr<vmime::headerField>;

/**
 * @brief
 *
 * @param header
 * @param field_name
 * @return QDateTime
 */
auto ExtractFieldValueDateTime(const vmime::shared_ptr<vmime::header>& header,
                               const QString& field_name) -> QDateTime;

/**
 * @brief
 *
 * @param input
 * @param name
 * @param email
 * @return true
 * @return false
 */
auto ParseEmailString(const QString& input, QString& name, QString& email)
    -> bool;

/**
 * @brief One mailbox as vmime writes it into a header.
 *
 * "Name <address>" keeps the name, encoded as any header text is; anything
 * else is taken as a bare address. Surrounding white space is dropped.
 */
auto MailboxOfText(const QString& text) -> vmime::shared_ptr<vmime::mailbox>;

/**
 * @brief
 *
 * @param data
 * @return true
 * @return false
 */
auto CheckIfEMLMessage(const QByteArray& data,
                       vmime::shared_ptr<vmime::message>& message) -> bool;

/**
 * @brief
 *
 * @param meta_data
 * @param eml_data
 * @return int
 */
auto BuildPlainTextEML(const EMailMetaData& meta_data,
                       const QByteArray& body_data, QByteArray& eml_data)
    -> int;

/**
 * @brief Builds an EML with an optional set of attachments.
 *
 * With no attachments the output is a single text/plain part, byte for byte
 * what BuildPlainTextEML() has always produced. With attachments the message
 * becomes multipart/mixed with that text part first.
 *
 * @param meta_data headers
 * @param body_data body, UTF-8
 * @param attachments parts to attach, in order
 * @param eml_data receives the generated message, or the error text
 * @return 0 on success, -1 on a vmime error
 */
auto BuildMimeEML(const EMailMetaData& meta_data, const QByteArray& body_data,
                  const QList<EMailAttachment>& attachments,
                  QByteArray& eml_data) -> int;

/**
 * @brief
 *
 * @param body_data
 * @param meta_data
 * @return int
 */
auto GetEMLMetaData(vmime::shared_ptr<vmime::message>& message,
                    EMailMetaData& meta_data) -> int;

/**
 * @brief Largest message CheckIfEMLMessage() will hand to the parser.
 *
 * Enforced at the parse itself, not only where a message enters, so that every
 * route in is covered by one rule -- a file, an IMAP fetch, pasted text, and
 * the plaintext that comes back out of a decrypt, which is the one the size of
 * the ciphertext says nothing about. An OpenPGP compressed packet a few
 * megabytes long expands to gigabytes, and before this the expansion was
 * copied three times over before any limit was consulted.
 */
constexpr qint64 kMaxParseInputBytes = 64LL * 1024 * 1024;

/**
 * @brief Deepest MIME nesting the parser will descend.
 *
 * vmime parses multiparts by recursion and imposes no bound of its own, so
 * this is the bound. Set far above EMailParseLimits::max_depth so that a
 * legitimate message is never refused here -- this catches only the shapes
 * that exist to exhaust the stack, and keeps the depth x size cost of boundary
 * scanning down. See CheckIfEMLMessage().
 */
constexpr size_t kMaxParseNestingDepth = 64;

/**
 * @brief Most signature regions one message may have verified.
 *
 * Each region costs a blocking call into GPG, which spawns a process, may
 * search the keyring, and -- if the user has auto-key-retrieve configured --
 * may go to the network, all with no timeout and no way to cancel. That work
 * runs on the GUI thread, so the count of regions is a multiplier on how long
 * the application can be made to stop responding.
 *
 * The part-count limit already caps this implicitly at about twenty; this says
 * so directly and far lower, because nothing legitimate needs more. The worst
 * real case in the corpus is two. Regions past this are reported as
 * unverified rather than silently ignored.
 */
constexpr int kMaxVerifiedRegions = 8;

/**
 * @brief Limits applied when walking an untrusted message tree.
 *
 * Parsing runs synchronously on input that arrived from outside, so a message
 * can be shaped to cost far more than its size suggests -- deeply nested
 * multiparts, thousands of tiny parts, or parts whose decoded size dwarfs the
 * encoded one. These bounds are what makes it safe to accept messages larger
 * than the old blanket 1 MB refusal.
 */
struct EMailParseLimits {
  int max_depth{8};
  int max_parts{64};
  qint64 max_total_bytes{64LL * 1024 * 1024};
};

/**
 * @brief Collects the body and every attachment of a parsed message.
 *
 * Parts inside the multipart/signed subtree are marked as such, because only
 * those are covered by the signature.
 *
 * @param message parsed message
 * @param meta_data receives body, body_content_type and attachments
 * @param limits guards against a hostile message shape
 * @return 0 on success, -1 when a limit was exceeded
 */
auto ExtractParts(const vmime::shared_ptr<vmime::message>& message,
                  EMailMetaData& meta_data, const EMailParseLimits& limits = {})
    -> int;

/**
 * @brief Parses a message into a tree of parts plus its signature regions.
 *
 * This is the backbone the flat views are built on. Every node records the
 * slice of @p raw it came from, so signature coverage and a raw header view
 * can be byte-exact rather than reconstructed -- nothing here is derived from
 * a reserialization.
 *
 * Leaf content is decoded once, into EMailPart::data, and the same parse
 * limits that guard ExtractParts() apply here: this walks input that arrived
 * from outside.
 *
 * @param message parsed message
 * @param raw the ORIGINAL bytes @p message was parsed from; offsets index
 *            it. Not read here: the offsets come from the parse itself, so
 *            this names the bytes they refer to rather than supplying them
 * @param root receives the tree
 * @param regions receives one entry per multipart/signed subtree, outermost
 *                first, each with a stable region_id
 * @param limits guards against a hostile message shape
 * @return 0 on success, -1 when a limit was exceeded
 */
auto ParseMimeTree(const vmime::shared_ptr<vmime::message>& message,
                   const QByteArray& raw, EMailPart& root,
                   QList<EMailSignatureRegion>& regions,
                   const EMailParseLimits& limits = {}) -> int;

/**
 * @brief The part of @p root that should be shown as the message body.
 *
 * Unlike the body rule inside ExtractParts(), which is kept byte-compatible
 * with what it has always done, this understands multipart/alternative: it
 * picks one member of an alternative set rather than whichever happened to be
 * walked first, and honours @p prefer_html within that set.
 *
 * @return a node owned by @p root, or nullptr when there is no body
 */
auto SelectBodyPart(const EMailPart& root, bool prefer_html = false)
    -> const EMailPart*;

/**
 * @brief What the message claims to be, from structure alone.
 *
 * No cryptography and no network -- this only has to be right enough to tell
 * the user which action applies. It is deliberately more forgiving than the
 * RFC 3156 validation performed during an actual verify.
 */
auto ClassifyOpenPGPStructure(const EMailPart& root,
                              const QList<EMailSignatureRegion>& regions)
    -> EMailSecurityState;

/**
 * @brief What a decrypt-and-verify should do with the plaintext it just got.
 *
 * Verification applies to a signed message. Plaintext that carries no
 * signature is the ordinary case, not a failure: the decrypt succeeded and
 * there is simply nothing to check. This is modelled as its own answer rather
 * than as a verify error so that a caller cannot mistake "nothing to verify"
 * for "verification failed" and discard a plaintext the user has just paid a
 * passphrase for.
 */
enum class EMailPostDecryptPlan : uint8_t {
  kVERIFY = 0,  ///< outermost layer is multipart/signed: verify it
  kNOT_SIGNED,  ///< a readable message with no signature layer on top
  kUNREADABLE,  ///< not parseable as a message; nothing can be verified
  /// Never planned: the verify then refused the signed layer, malformed or
  /// past the parse limits. The plaintext is kept all the same.
  kVERIFY_REFUSED,
};

/**
 * @brief Decides whether @p plaintext, as it came out of a decrypt, is
 * something VerifyEMLData() can act on.
 *
 * Only the OUTERMOST layer is considered, because that is all VerifyEMLData()
 * examines -- it refuses anything whose top-level content type is not
 * multipart/signed before any cryptography happens. A signature nested deeper
 * is the per-region walk's business (see VerifyEMLRegions) and is not a reason
 * to run, and fail, the top-level verify.
 */
auto PlanVerifyAfterDecrypt(const QByteArray& plaintext)
    -> EMailPostDecryptPlan;

/**
 * @brief Folds what a verify learned into what a decrypt already produced.
 *
 * Decrypt and verify each walk the same plaintext, so handing ONE metadata
 * object to both appends every attachment twice -- ExtractParts() only ever
 * appends. Instead the verify runs against its own object and this merges the
 * two.
 *
 * The signature-side fields come from @p verified, since only the verify
 * produced them. Header fields prefer @p verified where it has them: those are
 * the headers that travelled inside the ciphertext, and they are the ones
 * worth believing. Content -- body and attachments -- is kept from
 * @p decrypted and is never concatenated.
 */
void MergeVerifiedMetaData(EMailMetaData& decrypted,
                           const EMailMetaData& verified);

/**
 * @brief What ONE signature is worth.
 *
 * Validity first, identity only if that came back good: "signed by someone
 * else" is a meaningful warning about a valid signature and a distraction on a
 * broken one.
 *
 * @param result one reported signature
 * @param from the message's From address; empty skips the identity check
 */
auto BadgeForSignature(const EMailSignatureResult& result, const QString& from)
    -> EMailBadgeState;

/**
 * @brief What the badge may say, given the structure AND the verification.
 *
 * The worst outcome across every signature wins, because a message is only as
 * trustworthy as its weakest one. Identity is checked only once the
 * cryptography has come back good: "signed by someone else" is a meaningful
 * warning about a valid signature, and a meaningless one about a broken one.
 *
 * @param structure what the MIME tree claims
 * @param verify_state how far verification has got
 * @param results every signature reported, across all regions
 * @param from the message's From address, for the consistency check
 */
auto DeriveSecurityBadge(EMailSecurityState structure,
                         EMailVerifyState verify_state,
                         const QList<EMailSignatureResult>& results,
                         const QString& from) -> EMailBadgeState;

/**
 * @brief The one summary a verification pass is entitled to claim.
 *
 * THE aggregation policy. It lives here, alone, because the status report and
 * the security badge each deriving their own summary is exactly how the same
 * message came to read as verified in one place and forged in another.
 *
 * The rules, in order:
 *
 * - No regions at all: kNOT_PROTECTED when the structure says the message is
 *   plain, kMALFORMED when it claimed to be signed and no region resolved.
 * - Every region covers ciphertext only: kENCRYPTED_ONLY. A signature over
 *   ciphertext says who wrapped a blob, not who wrote what the user reads.
 * - Otherwise the CANDIDATE SET decides: the regions that do not cover
 *   ciphertext only, at the SHALLOWEST nesting depth among those. The overall
 *   state is the worst verdict in that set, over the kSIGNED_* order.
 * - Siblings at the candidate depth are combined worst-wins: a message is only
 *   as good as the weakest signature actually covering what is shown.
 * - Regions NESTED below the candidate depth never change the answer. A bad
 *   signature on a message quoted inside this one is not this message's
 *   signature going bad; it is reported in the details, on its own terms.
 * - A region whose check could not run (EMailVerifyExec other than kOK) takes
 *   part like any other verdict, as kSIGNED_ERROR. It is never dropped, which
 *   is what used to happen and what let an engine failure read as "unsigned".
 * - A candidate region with no verdict at all (the walk stopped at
 *   kMaxVerifiedRegions) turns an otherwise good result into
 *   kSIGNED_UNVERIFIED. Good signatures elsewhere say nothing about it.
 *
 * Pure, and deliberately free of GPG: this is the half that can be pinned by
 * a test without an engine, a keyring or a widget.
 *
 * @param structure what the MIME tree claims, for the no-region cases
 * @param regions every region found while parsing
 * @param verdicts one per region that was looked at, joined by region_id
 */
auto AggregateVerification(EMailSecurityState structure,
                           const QList<EMailSignatureRegion>& regions,
                           const QList<EMailRegionVerdict>& verdicts)
    -> EMailBadgeState;

/**
 * @brief How many content parts lie outside every signature region.
 *
 * Multiparts and the signature parts themselves are not content. Zero when the
 * message has no regions at all: an unsigned message is not "partly" signed.
 *
 * @param flat the parsed tree, flattened
 * @param regions every region found while parsing
 */
auto CountUnsignedParts(const QList<const EMailPart*>& flat,
                        const QList<EMailSignatureRegion>& regions) -> int;

/**
 * @brief Whether @p result still describes @p source.
 *
 * A verification answers for the bytes it was given and for no others. The
 * document can be edited, or the tab switched, between asking and being
 * answered, and rendering the old answer against the new bytes would show the
 * user a verdict about a message that is no longer in front of them.
 *
 * Compares the length and digest the verifier recorded over the exact bytes
 * it verified. Pure, so the rule can be tested without a widget.
 */
auto VerificationMatchesSource(const EMailVerificationResult& result,
                               const QByteArray& source) -> bool;

/// The tone @p state should be drawn in.
auto ToneForBadge(EMailBadgeState state) -> EMailBadgeTone;

/**
 * @brief Whether @p result was made by a key that speaks for @p address.
 *
 * A CONSISTENCY check and nothing more. A signature that matches the From
 * address proves only that the two agree; anyone may put any address in a
 * From header and sign with a key whose UID carries the same one. What it is
 * good for is the other direction: a valid signature by a key that claims a
 * DIFFERENT address is worth stopping on, because that is what a transplanted
 * signature looks like.
 *
 * Compares bare addresses, case-insensitively. An empty address or a result
 * with no UID cannot disagree with anything and so does not.
 */
auto SignerMatchesAddress(const EMailSignatureResult& result,
                          const QString& address) -> bool;

/**
 * @brief Every node of @p root, pre-order, as flat pointers.
 *
 * Convenience for views and tests that need to walk the tree without
 * recursing themselves.
 */
auto FlattenMimeTree(const EMailPart& root) -> QList<const EMailPart*>;

/**
 * @brief The exact header block of @p part, as it was written.
 *
 * Returns the slice of @p raw between the part's start and the start of its
 * body, so what the user reads as "raw" is what the sender actually sent --
 * header order, folding and encoding included. Never route this through vmime:
 * a reserialized header block is a different thing wearing the same name.
 *
 * @return the slice, or an empty array when the offsets are not usable
 */
auto RawHeaderBlock(const EMailPart& part, const QByteArray& raw) -> QByteArray;

/**
 * @brief One header field exactly as it appeared.
 *
 * @ref name is the field name as written; @ref value keeps the bytes of the
 * value, with folded continuation lines joined but otherwise untouched.
 */
struct EMailRawHeaderField {
  QString name;
  QByteArray value;
  /// The whole field as it stood in the message, continuation lines included.
  QByteArray raw_line;
};

/**
 * @brief Splits a raw header block into its fields, in order.
 *
 * Duplicates are preserved rather than merged: a repeated header is itself
 * worth seeing. Folding-aware -- a line starting with a space or a tab
 * continues the field above it.
 *
 * A line that is neither a continuation nor `name: value` is returned with an
 * empty @ref EMailRawHeaderField::name rather than dropped. A malformed header
 * is exactly the kind of thing someone reading this view is looking for.
 */
auto SplitRawHeaderFields(const QByteArray& block)
    -> QList<EMailRawHeaderField>;

/**
 * @brief Why a protected layer could not be lifted off a message.
 */
enum class EMailUnwrapResult : uint8_t {
  kOK = 0,
  kNOT_PROTECTED,  ///< nothing to lift out; @p out_eml is left untouched
  kNOT_SUPPORTED,  ///< the outermost layer is encrypted -- decrypt it first
  kMALFORMED,      ///< not an RFC 3156 shape, or the offsets are unusable
};

/**
 * @brief Lifts the signed entity out of the outermost multipart/signed of
 * @p root, discarding the signature part, and hands back what remains.
 *
 * Byte-copying, never reserializing. The signed entity's octets -- headers and
 * body -- are taken verbatim out of @p raw, so a signature NESTED inside that
 * entity still verifies over the result. Reserializing through vmime would
 * rewrite boundaries, header order and encodings, and break exactly that.
 *
 * Only the outermost layer is removed, and only when it is a signature. An
 * encrypted outermost layer yields kNOT_SUPPORTED rather than a guess: the
 * signed entity inside it is ciphertext this function cannot see.
 *
 * The outer message's own headers are kept exactly as written, minus every
 * Content-* field, which the inner entity supplies instead -- the mirror of
 * BuildInnerPartHeader().
 *
 * @param root the parsed tree of @p raw
 * @param raw the ORIGINAL bytes whose offsets @p root indexes
 * @param out_eml receives the unwrapped message; only written on kOK
 */
auto UnwrapProtectedLayer(const EMailPart& root, const QByteArray& raw,
                          QByteArray& out_eml) -> EMailUnwrapResult;

/**
 * @brief Examines a message for deceptive or ambiguous structure.
 *
 * Everything here is a local, offline reading of the message already in hand:
 * header fields that contradict each other, addresses built to be misread, and
 * MIME shapes that different readers would resolve differently.
 *
 * These are observations, not verdicts. A finding says what was noticed and
 * leaves the judgement to the person reading it, because most of these
 * patterns have innocent explanations and a tool that cries wolf gets ignored
 * exactly when it is right.
 *
 * Findings ABOUT a verification -- whether the bytes a signature covers were
 * still canonical when it ran -- are reported from @p verdicts rather than
 * worked out again here. Nothing in this function may reach a conclusion
 * about a signature that the verifier did not reach: two places deciding why
 * a signature failed is two places that can disagree.
 *
 * @param meta parsed headers
 * @param root the parsed tree
 * @param regions signature regions found in @p root
 * @param verdicts what a verification found, when one has run; omit it to
 *                 skip the findings that only a verification can support
 */
auto InspectMessage(const EMailMetaData& meta, const EMailPart& root,
                    const QList<EMailSignatureRegion>& regions,
                    const QList<EMailRegionVerdict>& verdicts = {})
    -> QList<EMailFinding>;

/**
 * @brief Whether @p bytes contain a line feed that is not part of a CRLF pair.
 *
 * RFC 3156 signs the entity in MIME canonical form, in which every line ends
 * CRLF. A bare LF inside bytes that are supposed to be signed therefore means
 * they are no longer the bytes that were signed: something rewrote them
 * afterwards, and saving or copying a message through a tool that normalises
 * line endings is the everyday way that happens.
 *
 * Worth detecting on its own, because the resulting verification failure is
 * indistinguishable from a forgery to anyone reading the verdict, and no
 * amount of importing the sender's key will ever change it.
 */
auto HasBareLineFeeds(const QByteArray& bytes) -> bool;

/**
 * @brief Whether @p address is built to be read as a different one.
 *
 * Catches the two cheap tricks: a domain whose Unicode form differs from its
 * punycode form (so it can be drawn to look like a familiar name), and a
 * domain mixing scripts, which almost never happens by accident.
 */
auto LooksLikeSpoofedAddress(const QString& address) -> bool;

/**
 * @brief What to check before a message leaves.
 *
 * The counterpart of InspectMessage for the sending direction: unsigned parts,
 * blind recipients that would leak, and anything about the message that the
 * sender is unlikely to have intended.
 *
 * @param meta the message about to be written
 * @param root its parsed tree
 * @param regions signature regions found in @p root
 * @param compose_bcc blind recipients being composed to
 * @param answers_encrypted the message answers or passes on one that was
 *        encrypted: going out unencrypted is worth stopping for
 */
auto PreflightMessage(const EMailMetaData& meta, const EMailPart& root,
                      const QList<EMailSignatureRegion>& regions,
                      const QStringList& compose_bcc,
                      bool answers_encrypted = false) -> QList<EMailFinding>;

/**
 * @brief What a last look before a message is written out came up with.
 *
 * Separated from the dialog that shows it so the decision can be made where
 * the message is -- off the GUI thread, and under test -- rather than inside a
 * widget. @ref needs_confirmation is the whole policy: notes alone are not
 * worth interrupting a save for, since the Security tab already carries them.
 */
struct EMailExportCheck {
  bool needs_confirmation{false};
  QStringList risks;  ///< kRISK findings, rendered one per entry
  QStringList notes;  ///< kWARN findings, same
};

/**
 * @brief Runs the export preflight over @p source and sorts what it found.
 *
 * Parses, walks and inspects; no widgets and no SDK, so this runs on whatever
 * thread the caller is already on. Anything unparseable comes back as "nothing
 * to say" -- a message this code cannot read is not a message it can make
 * claims about, and refusing to save it would be worse than saving it.
 */
auto CheckBeforeExport(const QByteArray& source) -> EMailExportCheck;

/**
 * @brief The same last look, for a frozen message about to be submitted.
 *
 * Sending used to skip it, so a message that would have been stopped on its
 * way to a file went out over SMTP without a word. Unlike the export check,
 * a message this code cannot read is not let through: it comes back as a
 * risk that asks first, as nothing about it could be checked.
 *
 * @param eml the exact bytes about to be submitted
 * @param blind_rcpt the blind recipients in the envelope
 * @param answers_encrypted see PreflightMessage()
 */
auto CheckBeforeSend(const QByteArray& eml, const QStringList& blind_rcpt,
                     bool answers_encrypted = false) -> EMailExportCheck;

/**
 * @brief Whether @p eml is encrypted as a whole: PGP/MIME, or a single part
 *        that is nothing but an armored ciphertext.
 *
 * Stricter than the send check, which is satisfied by a ciphertext anywhere:
 * this is asked before text that has to stay private is kept somewhere it is
 * not sent from, so a message that is only partly encrypted, or cannot be
 * read to tell, is not.
 */
auto IsWhollyEncrypted(const QByteArray& eml) -> bool;

/**
 * @brief Which kind of new message to derive from an existing one.
 */
enum class EMailReplyMode : uint8_t {
  kREPLY = 0,  ///< back to the sender alone
  kREPLY_ALL,  ///< sender plus everyone else who was addressed
  kFORWARD,    ///< to nobody yet, carrying the original along
};

/**
 * @brief Which of the user's own addresses a reply to @p source is from.
 *
 * The recipient of @p source that is one of @p own_addresses, as written
 * there; otherwise the first of @p reading; otherwise its sender, when that
 * is one of @p own_addresses; otherwise the first of @p own_addresses;
 * otherwise empty. A reply is never sent "from" an address that is not the
 * user's.
 *
 * @param source the message being answered
 * @param own_addresses the user's configured addresses, preferred one first
 * @param reading the ones whose key the message was encrypted to. They come
 * before the sender: a message from another of the user's own addresses
 * that only this one could read was sent to this one.
 */
auto ChooseReplyIdentity(const EMailMetaData& source,
                         const QStringList& own_addresses,
                         const QStringList& reading = {}) -> QString;

/**
 * @brief Derives a new message from @p source.
 *
 * This generates a fresh document and nothing else: no thread is tracked, no
 * mailbox state is touched, and @p source is not modified. The threading
 * headers are filled in because a reply that does not point at what it answers
 * is broken for the recipient, not because anything here models a conversation.
 *
 * @p self_address, when given, is removed from the derived recipients so a
 * reply-all does not address the sender back to themselves.
 *
 * Attachments are carried over for a forward only: a reply that silently
 * re-sends the original's files would be a surprise, and often a leak.
 *
 * @param source the message being answered or passed on
 * @param mode which derivation to perform
 * @param self_address the user's own address, or empty
 * @param out receives the derived headers
 */
void BuildDerivedMetaData(const EMailMetaData& source, EMailReplyMode mode,
                          const QString& self_address, EMailMetaData& out);

/**
 * @brief The quoted form of @p source's body for a reply or forward.
 *
 * A reply quotes with "> " and an attribution line; a forward reproduces the
 * original's own headers above the text, which is what makes a forwarded
 * message readable on its own.
 */
auto BuildQuotedBody(const EMailMetaData& source, EMailReplyMode mode)
    -> QByteArray;

/**
 * @brief What a reply to the message @p raw is written from.
 *
 * Its headers always; its body and attachments only when it is not
 * encrypted, since ciphertext is nothing to quote or pass on.
 *
 * @param out receives the headers, and the rest when @p readable
 * @param readable receives whether the body could be read
 * @return false when @p raw is not a message
 */
auto ReadForReply(const QByteArray& raw, EMailMetaData& out, bool& readable)
    -> bool;

/**
 * @brief The reply, reply-all or forward of @p source, as a message to open.
 *
 * What a tab and the Mailbox both build: the headers of
 * BuildDerivedMetaData(), written from ChooseReplyIdentity() of
 * @p own_addresses, and the body of BuildQuotedBody(). Without @p quote the
 * body is empty: a reply to a message that could not be read here quotes
 * nothing.
 *
 * @param own_addresses the user's configured addresses, preferred one first
 * @param reading those of them that could read @p source (ChooseReplyIdentity)
 * @param eml receives the new message, or the error text
 * @param subject receives the new message's subject
 * @return 0 on success, -1 when it could not be assembled
 */
auto BuildDerivedEML(const EMailMetaData& source, EMailReplyMode mode,
                     const QStringList& own_addresses, bool quote,
                     QByteArray& eml, QString& subject,
                     const QStringList& reading = {}) -> int;

/**
 * @brief A tab label for a message carrying @p subject.
 *
 * Folds the whitespace a header field may have been folded across, drops
 * control characters, and strips any leading '*' -- the tab bar's own mark for
 * unsaved work, which a subject must not be able to counterfeit. Long subjects
 * are elided.
 *
 * Returns an empty string when nothing usable is left, which is the caller's
 * cue to fall back to its own default name.
 */
/**
 * @brief The ciphertext part of an RFC 3156 encrypted message, or nullptr.
 *
 * Looks for the shape the standard defines -- multipart/encrypted holding
 * exactly two parts, the second an application/octet-stream -- and searches
 * nested parts so an encrypted message inside a signed one is still found.
 * Also accepts the shape Microsoft Exchange rewrites that one into, see
 * FindExchangeMangledCiphertext().
 *
 * The returned pointer is into @p root and lives exactly as long as it does.
 */
auto FindEncryptedCiphertextPart(const EMailPart& root) -> const EMailPart*;

/**
 * @brief The ciphertext of a PGP/MIME message Microsoft Exchange rewrote.
 *
 * Exchange turns multipart/encrypted into multipart/mixed: an empty text part
 * first, then the control part and the ciphertext as attachments, often
 * base64-encoded. Thunderbird calls such a message "corrupted by MS-Exchange"
 * and offers to repair it. This recognises the shape at the root: [text/plain
 * or text/html, application/pgp-encrypted, application/octet-stream], or the
 * last two alone, with the control part saying "Version: 1".
 *
 * The text part is not looked at. It was never inside the encryption, so
 * nothing in it belongs to the message that will be read.
 *
 * @return the ciphertext part, pointing into @p root, or nullptr
 */
auto FindExchangeMangledCiphertext(const EMailPart& root) -> const EMailPart*;

/**
 * @brief Rebuilds a message Exchange rewrote as the multipart/encrypted it was.
 *
 * In memory only: the document keeps the octets the server sent. The top-level
 * header lines are copied as they were written, except Content-Type and
 * Content-Transfer-Encoding, and the control and ciphertext parts are copied
 * byte for byte, headers included, under a new multipart/encrypted root.
 *
 * @param raw the whole message
 * @param out the repaired message, written only when this returns true
 * @return true if @p raw had the Exchange shape and was rebuilt
 */
auto RepairExchangeMangledEncryption(const QByteArray& raw, QByteArray& out)
    -> bool;

/**
 * @brief Takes the envelope from a decrypted message's protected headers.
 *
 * A client that hides the subject sends "..." outside and the real Subject,
 * From, To, Cc and Reply-To as headers of the encrypted root part, marked with
 * protected-headers="v1" (Thunderbird, and the drafts before RFC 9788) or an
 * hp parameter (RFC 9788). Only a marked part is trusted: unmarked headers
 * inside the plaintext were not put there to replace the envelope.
 *
 * Fields the inner part does not carry keep their outer value.
 *
 * @param inner the decrypted message, parsed
 * @param meta the outer envelope, updated in place
 * @return true if @p inner was marked and its headers were applied
 */
auto ApplyProtectedHeaders(const vmime::shared_ptr<vmime::message>& inner,
                           EMailMetaData& meta) -> bool;

/**
 * @brief The decrypted part of a PGP/MIME message, shown as the message.
 *
 * Decrypting hands back only the encrypted part, which names no sender and
 * no subject. This puts the envelope of @p outer in front of it again: the
 * outer header fields, without the Content fields that described the
 * ciphertext, then the part's own Content fields, then its body. Protected
 * headers in a marked part replace the outer ones, by the same rule as
 * ApplyProtectedHeaders(); unmarked headers inside it are left out. A
 * plaintext that is not a MIME entity becomes a text/plain body.
 *
 * For showing only: the result is never sent or stored.
 *
 * @param outer the encrypted message as received
 * @param plaintext what decrypting it gave
 */
auto DecryptedUnderEnvelope(const QByteArray& outer,
                            const QByteArray& plaintext) -> QByteArray;

/**
 * @brief Whether @p recipients say this message can be opened here.
 *
 * The rule that matters: holding the secret half of ANY one recipient key is
 * enough, and holding none of them is only conclusive when every recipient was
 * actually named. A withheld recipient may be the user, so a message carrying
 * one is never reported as unopenable.
 */
auto DescribeDecryptCapability(const QList<EMailEncRecipient>& recipients)
    -> EMailDecryptCapability;

auto TabTitleForSubject(const QString& subject) -> QString;

/**
 * @brief The bare e-mail address inside a UID or address string.
 *
 * Accepts "Name (Comment) <a@b>" as well as a bare "a@b". Returns an empty
 * string when there is nothing address-shaped to take.
 */
auto AddressOfUid(const QString& uid) -> QString;

/**
 * @brief Decodes the signatures in a GFAnalyse*ResultInfoByCapsule payload.
 *
 * @p region_id is stamped onto every result the call produced. The caller
 * knows which region it just verified, so the association is made where it is
 * unambiguous rather than inferred afterwards from list positions -- signature
 * count, region count and emission order are all independent of each other.
 *
 * @param info_json the `info_json` out-param of the analyse call
 * @param region_id the region whose bytes were verified, or -1 when the
 *                  verification was not tied to a MIME region
 * @return one entry per reported signature, in the order reported
 */
auto ParseSignatureResults(const QByteArray& info_json, int region_id)
    -> QList<EMailSignatureResult>;

/**
 * @brief The verification of a signature made INSIDE the encryption.
 *
 * A message signed and then encrypted as one OpenPGP message (RFC 3156
 * section 6.2) has no multipart/signed to find: the signature covers the
 * whole plaintext, and only decrypting can see it. This describes @p shown --
 * the message as the user will read it -- as one region covering all of it,
 * judged by the signatures in @p info_json against @p from.
 *
 * @param shown the decrypted message, exactly the bytes that will be shown
 * @param info_json the verify analysis of the decrypt-and-verify
 * @param from the sender the message is shown under
 * @return false, leaving @p out alone, when the analysis reports no
 *         signature: the plaintext was simply not signed
 */
auto BuildEmbeddedVerification(const QByteArray& shown,
                               const QByteArray& info_json, const QString& from,
                               EMailVerificationResult& out) -> bool;

/**
 * @brief Decodes the recipients in a GFAnalyse*ResultInfoByCapsule payload.
 */
auto ParseRecipientInfos(const QByteArray& info_json)
    -> QList<EMailRecipientInfo>;

/**
 * @brief Flags results whose hash algorithm disagrees with what @p region
 * declared.
 *
 * micalg is written by whoever composed the message; the hash algorithm in the
 * signature is what was actually used. A disagreement is worth showing rather
 * than resolving silently in favour of either one.
 */
void CheckMicalgAgreement(QList<EMailSignatureResult>& results,
                          const EMailSignatureRegion& region);

/**
 * @brief Cross-checks the addressed recipients against the encryption ones.
 *
 * Asymmetric on purpose -- see RecipientMatch. Addressed recipients are
 * reported first, in header order, followed by any encryption recipients that
 * matched no address.
 *
 * @param to, cc, bcc addresses taken from the message
 * @param encrypted recipients the message was really encrypted to
 */
auto MatchRecipients(const QStringList& to, const QStringList& cc,
                     const QStringList& bcc,
                     const QList<EMailRecipientInfo>& encrypted)
    -> QList<EMailRecipientRow>;

/**
 * @brief Turns a filename from a message into one safe to write to disk.
 *
 * Attachment filenames are chosen by whoever sent the message, so they are
 * treated as hostile: path separators, "." and "..", absolute paths and drive
 * letters, control characters and Windows reserved device names are all
 * removed or replaced. The result is always a single path component, never
 * empty, and short enough for a filesystem.
 *
 * @param raw the filename as it arrived
 * @param mime_type used to pick an extension when nothing usable is left
 * @return a safe single-component filename
 */
auto SanitizeAttachmentFileName(const QString& raw,
                                const QString& mime_type = {}) -> QString;

/**
 * @brief One field of a Status Panel card, as the module builds it.
 *
 * The panel shows the label in a narrow column and the value beside it, so
 * the label is a short name and the value is the data. Anything that explains
 * the value goes in the note, set under it.
 */
struct EMailCardField {
  QString label;
  QString value;
  QString note;           ///< secondary line under the value; may be empty
  bool technical{false};  ///< a key ID or hash: shown monospaced
};

/**
 * @brief One Status Panel card, in the JSON shape the host decodes.
 *
 * Fields with an empty value are dropped so the card stays compact.
 *
 * @param status "ok", "warn", "critical" or "neutral"
 */
auto MakeEMailCardJson(const QString& title, const QString& status,
                       const QList<EMailCardField>& fields) -> QJsonObject;

/**
 * @brief The card listing what a message carries besides its body.
 *
 * One "File" field per attachment: the file name as the value, its type and
 * size in the note. In PGP/MIME only the multipart/signed subtree is
 * authenticated, so a part outside it is marked as not covered.
 */
auto BuildAttachmentCard(const EMailMetaData& m) -> QJsonObject;

/**
 * @brief The recipient cross-check of a decrypted message, as a card.
 *
 * Asymmetric on purpose, like MatchRecipients(): only someone addressed but
 * not encrypted to turns the card into a warning.
 *
 * @param decrypt_info_json the GFAnalyse*ResultInfoByCapsule payload
 * @return the card, or an empty object when there is nothing to show
 */
auto BuildRecipientCheckCard(const EMailMetaData& m,
                             const QByteArray& decrypt_info_json)
    -> QJsonObject;

/**
 * @brief A file name for a message with subject @p subject.
 *
 * The subject is the only thing a message calls itself, so it is what a save
 * dialog should offer -- but it is written by the sender and may contain path
 * separators, reserved device names or nothing at all. Sanitized through
 * SanitizeAttachmentFileName() for that reason, and capped well short of any
 * filesystem limit so a long subject stays a usable name.
 *
 * @param subject the message's subject, which may be empty
 * @return a safe single-component name ending in ".eml", never empty
 */
auto SuggestedEMailFileName(const QString& subject) -> QString;

/**
 * @brief Whether this program may hand @p att straight to the desktop to open.
 *
 * Opening an attachment means giving a file that arrived from a stranger to
 * whatever the system has registered for it. For a document that is a viewing;
 * for a program, a script, a shortcut or an installer it is an execution, and
 * the user would have authorised it by double-clicking a row in a list.
 *
 * So this is an allow-list, decided on the file's own extension rather than on
 * the Content-Type the sender chose -- the extension is what the desktop will
 * dispatch on, and the two need not agree. Anything not positively recognised
 * as viewable is refused, which is the safe direction to be wrong in: the user
 * is offered a save instead and loses a step, rather than silently running
 * something.
 *
 * Deliberately not a blocklist of dangerous extensions. Those lists are never
 * finished, and every entry missing from one is a file that gets executed.
 *
 * @param att the attachment as it arrived
 * @return true when opening it is a viewing rather than a running
 */
auto IsSafeToOpenAttachment(const EMailAttachment& att) -> bool;

/**
 * @brief Sanitized, collision-free names for a set of attachments.
 *
 * Two parts may legitimately carry the same filename. Numbering is assigned in
 * part order -- "foo.pdf", "foo (2).pdf" -- so the same message always yields
 * the same names. @p taken seeds the set with names already present in the
 * destination directory, so an existing file is never silently overwritten.
 *
 * @param attachments in part order
 * @param taken names already spoken for; matched case-insensitively
 * @return one name per attachment, in the same order
 */
auto UniqueAttachmentFileNames(const QList<EMailAttachment>& attachments,
                               const QStringList& taken = {}) -> QStringList;

/**
 * @brief The text of a part in UTF-8, converted from its declared charset.
 *
 * @param data the part's decoded octets
 * @param charset the part's charset parameter; empty means UTF-8 / ASCII
 * @return UTF-8 bytes, or @p data unchanged when it cannot be converted
 */
auto TextPartToUtf8(const QByteArray& data, const QString& charset)
    -> QByteArray;

/**
 * @brief Remove every Bcc and Resent-Bcc field from @p header.
 *
 * For the outer header of a message being encrypted or signed: that header
 * is what every recipient receives, so a blind recipient left there is not
 * blind. No signature covers it, so removing a field breaks nothing.
 *
 * @param header the message's top-level header
 */
void RemoveBlindCopyFields(const vmime::shared_ptr<vmime::header>& header);

/**
 * @brief Removes every Content-* field but Content-Type from @p header.
 *
 * For the outer header of a message being encrypted: BuildInnerPartHeader()
 * carried those fields into the encrypted part, and left outside they tell
 * every reader of the envelope what is inside it (an attachment's file name,
 * say) and describe a body that is no longer there.
 *
 * @param header the message's top-level header
 */
void RemoveMovedContentFields(const vmime::shared_ptr<vmime::header>& header);

/**
 * @brief The header for the inner part of a PGP/MIME encrypted message.
 *
 * Encryption wraps the original message as a part inside multipart/encrypted,
 * carrying its body over as a raw, still-encoded slice. Everything that says
 * how to decode that body -- every Content-* field -- must therefore travel
 * with it, alongside the headers that describe the message to a human.
 *
 * @param source header of the message being encrypted
 * @return the generated header block
 */
auto BuildInnerPartHeader(const vmime::shared_ptr<vmime::header>& source)
    -> QByteArray;

/**
 * @brief Largest single file this module will read in from disk.
 *
 * Applies to an attachment being added and to a .eml being opened. It is not
 * about what a filesystem can hold: a message is refused at
 * kMaxParseInputBytes, and base64 makes an attachment a third larger on the
 * way in, so a file past this could never be sent or reopened anyway. Saying
 * so when the file is chosen is kinder than saying it after the read.
 */
constexpr qint64 kMaxReadFileSize = 48LL * 1024 * 1024;

/**
 * @brief Why a file may not be taken in.
 */
enum class EMailFileAdmission : uint8_t {
  kOK = 0,
  kNOT_REGULAR,  ///< a directory, FIFO, socket, device node or /proc entry
  kTOO_LARGE,
  kUNREADABLE,  ///< permissions, or it went away between look and open
};

/**
 * @brief Reads @p path in full, if it is an ordinary file within @p max_bytes.
 *
 * The one place the guards live, because the same three of them are needed
 * wherever a file enters this module and getting any one wrong has the same
 * consequence.
 *
 * A FIFO, a device node or a /proc entry reports a size of 0 and would sail
 * straight through a ceiling check, then block forever or grow without bound
 * inside readAll(). So the kind of file is settled first. The size is then
 * checked TWICE, once against the path and again on the open handle, because
 * those are not necessarily the same file and not necessarily the same length
 * -- a path can be replaced between the two.
 *
 * @param path the file to read
 * @param max_bytes the ceiling, in bytes
 * @param out receives the content only on kOK
 * @param error receives the system's reason, for kUNREADABLE
 * @param size receives the size that was refused, for kTOO_LARGE
 */
auto ReadFileWithin(const QString& path, qint64 max_bytes, QByteArray& out,
                    QString& error, qint64& size) -> EMailFileAdmission;

/**
 * @brief The document an operation must hand back when it produced none.
 *
 * The host writes the `data` parameter of a result straight into the editor,
 * so whatever a FAILING operation puts there replaces what the user was
 * working on. The only correct answer is the document it was given, byte for
 * byte.
 *
 * This exists because encrypt used to answer with a base64 rendering of the
 * document instead -- so cancelling a passphrase prompt, or encrypting to a
 * key that could not be found, silently replaced a composed message with a
 * screen of base64 and marked it modified. Sign and decrypt already returned
 * the bytes unchanged; the point of naming the rule is that all of them
 * follow the same one.
 */
auto DocumentUnchangedOnFailure(const QByteArray& original) -> QByteArray;

/**
 * @brief The DECODED content of a leaf part.
 *
 * The bytes the part actually carries, with its Content-Transfer-Encoding
 * undone. Never vmime's body::generate(), which produces the WIRE form: for a
 * base64 or quoted-printable part that is the encoded text, and handing it to
 * an OpenPGP engine as if it were the payload makes a perfectly good signature
 * or ciphertext fail as bad data.
 *
 * Anything that goes to the crypto engine must come through here.
 *
 * @param part a leaf part; a multipart or a null pointer yields an empty array
 */
auto DecodePartContent(const vmime::shared_ptr<const vmime::bodyPart>& part)
    -> QByteArray;

/**
 * @brief Removes from @p message, in place, everything a previous Sign added.
 *
 * Signing takes the message exactly as it stands, so signing a message that is
 * already signed produces a second signature OVER the first one and its
 * wrapper, and attaches a second copy of the signer's public key. Do it a few
 * times and the message is a stack of wrappers with every key ever used still
 * in it, the oldest sitting ahead of the newest. "Sign it with this key
 * instead" is what a user means by re-signing, so the previous layer comes off
 * before the new one goes on.
 *
 * The signed entity is taken from the parsed message rather than the original
 * octets, which would normally break byte-exactness. It is safe here and only
 * here: the sign path reserializes the whole message anyway, and the signature
 * being discarded is the one that covered those bytes.
 *
 * A public key part the USER attached is never removed -- only the one Sign
 * writes itself, which it marks with its own Content-Description.
 *
 * @return whether anything was removed
 */
auto StripPreviousSignature(const vmime::shared_ptr<vmime::message>& message)
    -> bool;
/**
 * @brief The protection a listed message claims, from its top-level type.
 *
 * Takes the media type ("multipart/signed") and the value of its `protocol`
 * parameter, both as the server sent them; case does not matter. Only the
 * OpenPGP protocols count: S/MIME also uses multipart/signed, with
 * application/pkcs7-signature, and must not be marked as something this
 * application can check.
 *
 * multipart/encrypted with no protocol at all still counts. RFC 1847 makes the
 * parameter mandatory, but a message that omits it is still something the
 * user will want to try to decrypt, and the row marker is only a hint.
 *
 * Never returns EMailListedProtection::kINLINE: inline OpenPGP lives in a
 * body, which a listing does not have.
 */
auto ClassifyListedContentType(const QString& media_type,
                               const QString& protocol)
    -> EMailListedProtection;

/**
 * @brief The PGP/MIME shape of a listed message, from its parts.
 *
 * @p parts is a BODYSTRUCTURE flattened in document order, each with its
 * depth. The outermost multipart/signed whose last child is
 * application/pgp-signature makes it signed; a multipart/encrypted with an
 * application/octet-stream child makes it encrypted, nested or not. Read from
 * the children's types, so it does not need the `protocol` parameter of a
 * nested multipart, which IMAP does not hand out.
 */
auto ClassifyListedStructure(const QList<EMailPartInfo>& parts)
    -> EMailListedStructure;

/**
 * @brief The Message-IDs a References or In-Reply-To value names, in order,
 *        without their angle brackets.
 */
auto ParseMessageIdList(const QString& value) -> QStringList;

/**
 * @brief A folder's path as the module stores and passes it: the server's
 *        names joined with '/'.
 *
 * A '/' inside a name is written "%2F", and a '%' "%25", so a name holding
 * '/' (allowed where the server's delimiter is another character) stays one
 * name. A path stored before this rule holds no "%2F" or "%25" of its own
 * in practice, and reads back as it was.
 */
auto EMailFolderPathJoin(const QStringList& names) -> QString;

/**
 * @brief The server's names in @p path, undone from EMailFolderPathJoin().
 *
 * A '%' not followed by "25" or "2F" is taken as it is.
 */
auto EMailFolderPathSplit(const QString& path) -> QStringList;

/**
 * @brief The last name in @p path, for showing; empty for an empty path.
 */
auto EMailFolderPathLeaf(const QString& path) -> QString;

/**
 * @brief The body of a part fetched with its MIME header, decoded.
 *
 * @p fetched is what EMailImapWorker::FetchPart returns: the part's header,
 * a blank line, and its body, possibly cut short. The body is undone from
 * base64 or quoted-printable as its Content-Transfer-Encoding says; a body
 * cut in the middle of a base64 group loses only that group.
 */
auto DecodeFetchedPart(const QByteArray& fetched) -> QByteArray;
