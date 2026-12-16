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

#include "EMailImapWorker.h"

#include <QCoreApplication>
#include <QSet>
#include <QThread>
#include <algorithm>
#include <limits>
#include <optional>
#include <string>
#include <vmime/net/imap/IMAPCommand.hpp>
#include <vmime/net/imap/IMAPConnection.hpp>
#include <vmime/net/imap/IMAPFolder.hpp>
#include <vmime/net/imap/IMAPFolderStatus.hpp>
#include <vmime/net/imap/IMAPStore.hpp>
#include <vmime/net/imap/IMAPUtils.hpp>
// <windows.h>, pulled in by Qt, defines TEXT as a macro, which mangles the
// IMAP SEARCH key of the same name declared in this header. Nothing here uses
// the Windows macro, so drop it.
#ifdef TEXT
#undef TEXT
#endif
#include <vmime/net/imap/IMAPSearchAttributes.hpp>

#include "EMailHelper.h"
#include "EMailTlsSetup.h"
#include "GFModule.h"

namespace {

/// A header field in its WIRE form: exactly the octets the server sent.
///
/// Right for Message-ID and Date, which are already plain text and must not be
/// reinterpreted. Wrong for anything a human reads -- see HeaderText below.
auto HeaderValue(const vmime::shared_ptr<const vmime::header>& header,
                 const char* field) -> QString {
  if (!header) return {};
  try {
    auto f = header->findField(field);
    if (!f) return {};
    return QString::fromStdString(f->getValue()->generate()).trimmed();
  } catch (...) {
    return {};
  }
}

/**
 * @brief A header field as text a person can read.
 *
 * The distinction matters and is easy to miss: `generate()` re-emits a field
 * the way it travels on the wire, so a subject that arrived as an RFC 2047
 * encoded-word comes back as the literal string "=?utf-8?Q?Fam=2C_Can...?="
 * rather than as the words it encodes. Every non-ASCII subject in a mailbox
 * then reads as mojibake. Asking vmime for the TYPED value instead is what
 * decodes it, which is the same thing EMAilHelper.cpp does when it parses a
 * message from disk.
 *
 * Charset conversion is to UTF-8, and the result is still only ever shown as
 * plain text: a subject is server-controlled input, never markup.
 */
auto HeaderText(const vmime::shared_ptr<const vmime::header>& header,
                const char* field) -> QString {
  if (!header) return {};
  try {
    auto f = header->findField(field);
    if (!f) return {};

    if (auto value = f->getValue<vmime::text>()) {
      return QString::fromStdString(
                 value->getConvertedText(vmime::charsets::UTF_8))
          .trimmed();
    }
  } catch (...) {
  }
  return HeaderValue(header, field);
}

/// A sender as "Display Name <address>", with the name decoded.
auto HeaderMailbox(const vmime::shared_ptr<const vmime::header>& header,
                   const char* field) -> QString {
  if (!header) return {};
  try {
    auto f = header->findField(field);
    if (!f) return {};

    vmime::shared_ptr<const vmime::mailbox> box;
    if (auto one = f->getValue<vmime::mailbox>()) {
      box = one;
    } else if (auto list = f->getValue<vmime::addressList>()) {
      if (list->getAddressCount() > 0) {
        box = vmime::dynamicCast<const vmime::mailbox>(list->getAddressAt(0));
      }
    }

    if (box) {
      const auto name = QString::fromStdString(box->getName().getConvertedText(
                                                   vmime::charsets::UTF_8))
                            .trimmed();
      const auto address =
          QString::fromStdString(box->getEmail().toString()).trimmed();
      if (name.isEmpty()) return address;
      return QString("%1 <%2>").arg(name, address);
    }
  } catch (...) {
  }
  return HeaderText(header, field);
}

/// Every address in @p field, each "Display Name <address>".
auto HeaderMailboxes(const vmime::shared_ptr<const vmime::header>& header,
                     const char* field) -> QStringList {
  QStringList out;
  if (!header) return out;
  try {
    auto f = header->findField(field);
    if (!f) return out;
    const auto add = [&out](
                         const vmime::shared_ptr<const vmime::mailbox>& box) {
      if (!box) return;
      const auto name = QString::fromStdString(box->getName().getConvertedText(
                                                   vmime::charsets::UTF_8))
                            .trimmed();
      const auto address =
          QString::fromStdString(box->getEmail().toString()).trimmed();
      if (address.isEmpty() && name.isEmpty()) return;
      out.append(name.isEmpty() ? address
                                : QString("%1 <%2>").arg(name, address));
    };
    if (auto one = f->getValue<vmime::mailbox>()) {
      add(one);
    } else if (auto list = f->getValue<vmime::addressList>()) {
      for (const auto& box : list->toMailboxList()->getMailboxList()) {
        add(box);
      }
    }
  } catch (...) {
  }
  return out;
}

/**
 * @brief Reports body-download progress as it arrives.
 *
 * vmime drives this from the stream copy that pulls the message down, which
 * makes a download the one IMAP operation that can honestly show a fraction:
 * everything else reports completion and nothing in between. Cancellation is
 * NOT expressed here -- this interface has no say in it -- and continues to
 * ride on the timeout handler, which is polled inside the blocking socket
 * reads that this progress is measuring.
 */
class FetchProgress : public vmime::utility::progressListener {
 public:
  FetchProgress(EMailImapWorker* worker, quint64 seq)
      : worker_(worker), seq_(seq) {}

  void start(const size_t predicted_total) override {
    total_ = static_cast<qint64>(predicted_total);
    emit worker_->SignalFetchProgress(seq_, 0, total_);
  }

  void progress(const size_t current, const size_t current_total) override {
    total_ = static_cast<qint64>(current_total);
    emit worker_->SignalFetchProgress(seq_, static_cast<qint64>(current),
                                      total_);
  }

  void stop(const size_t current) override {
    emit worker_->SignalFetchProgress(seq_, static_cast<qint64>(current),
                                      total_);
  }

 private:
  EMailImapWorker* worker_;
  quint64 seq_;
  qint64 total_{0};
};

/// Message-ID with the angle brackets stripped, for comparison.
/**
 * @brief An output stream that refuses to grow past a ceiling.
 *
 * The size check before a fetch reads RFC822.SIZE, which is the SERVER's
 * claim about the message. A server that under-reports -- or simply one that
 * is wrong -- then streams as much as it likes into an ostringstream that has
 * no bound of its own, and the process grows until it is killed. The only
 * timeout in the way is reset by every read, so a slow drip never trips it.
 *
 * So the ceiling is enforced where the bytes actually arrive. Throwing is what
 * stops the transfer: vmime has no way to say "stop" to a listener.
 */
class BoundedOutputStream : public vmime::utility::outputStream {
 public:
  BoundedOutputStream(std::ostringstream& sink, size_t limit)
      : sink_(sink), limit_(limit) {}

  void flush() override {}

  [[nodiscard]] auto Written() const -> size_t { return written_; }

 protected:
  void writeImpl(const vmime::byte_t* data, const size_t count) override {
    written_ += count;
    if (written_ > limit_) {
      throw vmime::exceptions::invalid_response(
          "FETCH", "the message is larger than its reported size");
    }
    sink_.write(reinterpret_cast<const char*>(data), count);
  }

 private:
  std::ostringstream& sink_;
  size_t limit_;
  size_t written_{0};
};

auto NormalizeMessageId(const QString& raw) -> QString {
  auto value = raw.trimmed();
  if (value.startsWith('<')) value.remove(0, 1);
  if (value.endsWith('>')) value.chop(1);
  return value;
}

}  // namespace

auto ImapQuotable(const QString& text, bool utf8)
    -> std::optional<std::string> {
  std::string out;
  out.reserve(static_cast<size_t>(text.size()));

  // By code point, so a character outside the BMP is one character.
  for (const auto code : text.toUcs4()) {
    // CR and LF end the command; everything else below 0x20, and DEL, has no
    // business in a quoted string either.
    if (code < 0x20 || code == 0x7F) return std::nullopt;
    if (code > 0x7E) {
      if (!utf8) return std::nullopt;
      const auto point = static_cast<char32_t>(code);
      const auto bytes = QString::fromUcs4(&point, 1).toUtf8();
      out.append(bytes.constData(), static_cast<size_t>(bytes.size()));
      continue;
    }

    // The two characters a quoted string has to escape, per RFC 3501.
    if (code == '"' || code == '\\') out.push_back('\\');
    out.push_back(static_cast<char>(code));
  }

  return out;
}

auto EMailUidSetText(const QList<quint64>& uids) -> std::string {
  auto sorted = uids;
  std::sort(sorted.begin(), sorted.end());
  sorted.erase(std::unique(sorted.begin(), sorted.end()), sorted.end());

  std::string out;
  for (qsizetype i = 0; i < sorted.size(); ++i) {
    const auto first = sorted.at(i);
    if (first == 0) continue;
    auto last = first;
    while (i + 1 < sorted.size() && sorted.at(i + 1) == last + 1) {
      last = sorted.at(++i);
    }
    if (!out.empty()) out += ',';
    out += std::to_string(first);
    if (last != first) out += ':' + std::to_string(last);
  }
  return out;
}

auto EMailUidSetChunks(const QList<quint64>& uids, std::size_t max_bytes)
    -> QList<QList<quint64>> {
  auto sorted = uids;
  std::sort(sorted.begin(), sorted.end());
  sorted.erase(std::unique(sorted.begin(), sorted.end()), sorted.end());

  QList<QList<quint64>> out;
  QList<quint64> group;
  std::size_t length = 0;
  for (qsizetype i = 0; i < sorted.size(); ++i) {
    const auto first = sorted.at(i);
    if (first == 0) continue;
    // One run of consecutive UIDs, "first:last" or "first".
    QList<quint64> run{first};
    while (i + 1 < sorted.size() && sorted.at(i + 1) == run.back() + 1) {
      run.append(sorted.at(++i));
    }
    auto text = std::to_string(first);
    if (run.size() > 1) text += ':' + std::to_string(run.back());
    const auto added = text.size() + (group.isEmpty() ? 0 : 1);
    if (!group.isEmpty() && length + added > max_bytes) {
      out.append(group);
      group.clear();
      length = 0;
    }
    length += text.size() + (group.isEmpty() ? 0 : 1);
    group.append(run);
  }
  if (!group.isEmpty()) out.append(group);
  return out;
}

auto EMailFolderLockedReason(const EMailFolderInfo& folder) -> QString {
  if (folder.is_inbox ||
      folder.path.compare(QStringView(u"INBOX"), Qt::CaseInsensitive) == 0) {
    return QCoreApplication::translate(
        "EMailImapWorker", "The Inbox cannot be renamed or deleted.");
  }
  if (folder.is_sent || folder.is_drafts || folder.is_trash ||
      folder.is_archive) {
    return QCoreApplication::translate(
        "EMailImapWorker",
        "The server keeps this folder for a purpose; it cannot be renamed or "
        "deleted here.");
  }
  return {};
}

auto EMailFolderNameProblem(const QString& name, QChar separator) -> QString {
  const auto trimmed = name.trimmed();
  if (trimmed.isEmpty()) {
    return QCoreApplication::translate("EMailImapWorker",
                                       "A folder needs a name.");
  }
  if (trimmed.contains(u'/') ||
      (!separator.isNull() && trimmed.contains(separator))) {
    return QCoreApplication::translate("EMailImapWorker",
                                       "A folder name cannot contain \"%1\".")
        .arg(trimmed.contains(u'/') ? QChar(u'/') : separator);
  }
  for (const auto ch : trimmed) {
    if (ch.unicode() < 0x20 || ch.unicode() == 0x7F) {
      return QCoreApplication::translate(
          "EMailImapWorker",
          "A folder name cannot contain control characters.");
    }
  }
  // IMAP's wildcards: a name holding them cannot be listed back reliably.
  if (trimmed.contains(u'*') || trimmed.contains(u'%')) {
    return QCoreApplication::translate(
        "EMailImapWorker", "A folder name cannot contain \"*\" or \"%\".");
  }
  return {};
}

auto EMailCheckFolderName(const QString& name, const QString& parent,
                          const QStringList& existing_paths,
                          const QString& original_path, QChar separator)
    -> std::pair<EMailFolderNameStatus, QString> {
  using S = EMailFolderNameStatus;
  const auto trimmed = name.trimmed();
  if (trimmed.isEmpty()) return {S::kEMPTY, {}};
  if (auto problem = EMailFolderNameProblem(trimmed, separator);
      !problem.isEmpty()) {
    return {S::kINVALID, problem};
  }
  // As the worker writes paths: a name is escaped, not joined as it is.
  const auto path =
      EMailFolderPathJoin(EMailFolderPathSplit(parent) << trimmed);
  if (!original_path.isEmpty() && path == original_path) {
    return {S::kUNCHANGED, {}};
  }
  const auto is_inbox = [](const QString& candidate) {
    return candidate.compare(QStringView(u"INBOX"), Qt::CaseInsensitive) == 0;
  };
  for (const auto& existing : existing_paths) {
    // The folder being renamed may take its own name in other letter case.
    if (!original_path.isEmpty() && existing == original_path) continue;
    if (existing == path || (is_inbox(existing) && is_inbox(path))) {
      return {S::kALREADY_EXISTS, {}};
    }
  }
  return {S::kOK, {}};
}

struct EMailImapWorker::Impl {
  vmime::shared_ptr<vmime::net::session> session;
  vmime::shared_ptr<vmime::net::store> store;
  vmime::shared_ptr<vmime::net::folder> folder;
  QString folder_path;
  vmime::shared_ptr<EMailTimeoutHandlerFactory> timeouts;
  MailAccountConfig account;

  /// Folder metadata from the last recursive LIST, as plain data.
  ///
  /// Deliberately NOT the vmime folder objects. Every IMAPFolder registers
  /// itself with the store when constructed and only deregisters when
  /// destroyed, and open() refuses if *any other live object* shares its path
  /// -- so holding the listing alive makes opening any listed folder fail with
  /// "folder already open", even though nothing is open at all. Keeping only
  /// what we actually need lets those objects die immediately.
  QList<EMailFolderInfo> folder_cache;

  void Close() {
    try {
      if (folder && folder->isOpen()) folder->close(false);
    } catch (...) {
    }
    try {
      if (store && store->isConnected()) store->disconnect();
    } catch (...) {
    }
    // Released here, on the worker thread: these destructors close sockets and
    // must not run anywhere else.
    folder_cache.clear();
    folder = nullptr;
    store = nullptr;
    session = nullptr;
    timeouts = nullptr;
    folder_path.clear();
  }
};

/// Consumes a cancellation when the operation it was aimed at ends.
///
/// A stop applies to the request it was aimed at, not to the session.
///
/// This used to be done by clearing a shared flag on the way out of every
/// slot, which got both ends wrong: a stop pressed while a request was still
/// queued was wiped before the slot could see it, and a stop left over from a
/// finished request could still be sitting there for the next one. The token
/// is scoped by sequence number instead, so announcing the operation here is
/// all that is needed -- see EMailCancelToken.
class CancelScope {
 public:
  CancelScope(EMailCancelTokenPtr token, quint64 seq,
              vmime::shared_ptr<EMailTimeoutHandlerFactory> timeouts)
      : token_(std::move(token)), timeouts_(std::move(timeouts)) {
    if (token_) token_->Begin(seq);
  }

  /// For a slot that REPLACES the timeout factory while it runs -- Connect
  /// closes the old session, which drops it, and installs a new one. Taking
  /// the factory by value there would capture the one being thrown away and
  /// leave the new one's cancelled flag set for the next operation to trip
  /// over, so this form reads the member at destruction instead.
  CancelScope(EMailCancelTokenPtr token, quint64 seq,
              vmime::shared_ptr<EMailTimeoutHandlerFactory>* timeouts)
      : token_(std::move(token)), timeouts_slot_(timeouts) {
    if (token_) token_->Begin(seq);
  }

  /// Whether this operation has been stopped. Checked at slot entry, because a
  /// stop can arrive before the slot runs and there is no point opening a
  /// socket for work nobody wants any more.
  [[nodiscard]] auto Cancelled() const -> bool {
    return token_ && token_->IsCancelled();
  }

  ~CancelScope() {
    // The token is NOT cleared here: it clears itself when the next operation
    // announces a higher sequence number. Only the timeout factory's record of
    // "the last stop was deliberate" belongs to this operation.
    const auto& timeouts =
        timeouts_slot_ != nullptr ? *timeouts_slot_ : timeouts_;
    if (timeouts) timeouts->ClearLastCancelled();
  }

  CancelScope(const CancelScope&) = delete;
  CancelScope(CancelScope&&) = delete;
  auto operator=(const CancelScope&) -> CancelScope& = delete;
  auto operator=(CancelScope&&) -> CancelScope& = delete;

 private:
  EMailCancelTokenPtr token_;
  vmime::shared_ptr<EMailTimeoutHandlerFactory> timeouts_;
  vmime::shared_ptr<EMailTimeoutHandlerFactory>* timeouts_slot_{nullptr};
};

EMailImapWorker::EMailImapWorker(QObject* parent)
    : QObject(parent),
      impl_(new Impl),
      token_(std::make_shared<EMailCancelToken>()) {}

EMailImapWorker::~EMailImapWorker() {
  impl_->Close();
  delete impl_;
}

void EMailImapWorker::Connect(quint64 seq, const MailAccountConfig& account,
                              EMailSecretPtr password) {
  impl_->Close();

  // Reset on the way in AND cleared on the way out, like every other slot
  // here. Without the scope, a Stop pressed during a connect left the token
  // SET after this returned: the connect could still succeed, and the folder
  // listing that follows it would then fail immediately as cancelled, leaving
  // a connected session with an empty window and nothing said about why.
  //
  // By address, because the factory this slot ends up owning is not the one it
  // starts with.
  const CancelScope cancel_scope(token_, seq, &impl_->timeouts);

  // A stop that arrived while this request was still queued applies to it:
  // there is no point opening a socket for work nobody wants any more.
  if (cancel_scope.Cancelled()) {
    emit SignalFailed(seq, MailCancelledError());
    return;
  }

  impl_->account = account;

  const auto& config = account.imap;
  const auto cleartext = config.tls == MailTlsMode::kNONE;

  // Belt and braces over the settings page: even a hand-edited configuration
  // cannot produce a cleartext session to a remote host.
  if (cleartext && !MailHostAllowsCleartext(config.host)) {
    emit SignalFailed(seq, MailTlsRequiredError(config.host));
    return;
  }

  // Declared out here so the catch below can read it: what the verifier
  // records belongs to this connection attempt, and is the only honest source
  // for the fingerprint the user may be offered a pin for.
  EMailTlsSetup::SeenCertificatePtr seen;

  try {
    impl_->session = vmime::net::session::create();

    impl_->timeouts =
        vmime::make_shared<EMailTimeoutHandlerFactory>(token_, 30);

    const auto protocol = EMailTlsSetup::ProtocolName(true, config.tls);
    vmime::utility::url url(protocol.toStdString(), config.host.toStdString());
    url.setPort(config.EffectivePort(true));

    impl_->store = impl_->session->getStore(url);
    impl_->store->setTimeoutHandlerFactory(impl_->timeouts);

    seen =
        EMailTlsSetup::Apply(impl_->session, impl_->store,
                             QString("store.%1").arg(protocol), config, true);

    impl_->store->setAuthenticator(
        vmime::make_shared<EMailTlsSetup::SecureAuthenticator>(
            config.username, password, cleartext));

    impl_->store->connect();

    // After the fact as well as during: if a future vmime ever authenticated
    // before securing, this would still catch it before any mail moves.
    if (!cleartext && !EMailTlsSetup::IsSecured(impl_->store)) {
      impl_->Close();
      emit SignalFailed(seq, MailTlsRequiredError(config.host));
      return;
    }

    emit SignalConnected(seq);
  } catch (const vmime::exception& e) {
    const auto cancelled =
        impl_->timeouts && impl_->timeouts->LastWasCancelled();
    auto error = ClassifyVmimeException(e, MailStage::kCONNECT, cancelled);
    // From THIS connection's verifier, so the fingerprint the user is shown
    // and offered a pin for belongs to the server that actually refused.
    if (seen) MailAttachCertificate(error, seen->fingerprint, seen->summary);
    impl_->Close();
    emit SignalFailed(seq, error);
  } catch (const std::exception& e) {
    impl_->Close();
    emit SignalFailed(seq, MailInternalError(QString::fromUtf8(e.what())));
  } catch (...) {
    impl_->Close();
    emit SignalFailed(seq, MailInternalError("unknown error"));
  }
}

namespace {

/**
 * @brief Every folder the server lists, with the attributes this module uses.
 *
 * The one place a LIST becomes EMailFolderInfo, for the folder pane and for
 * the Sent and Drafts lookups alike: attributes exist only on the objects a
 * LIST produced (a folder looked up by path has none). Throws what vmime
 * throws.
 */
/// @p path as the module writes it: see EMailFolderPathJoin(), which keeps
/// a name holding '/' one name.
auto FolderPathString(const vmime::utility::path& path) -> QString {
  QStringList names;
  for (size_t i = 0; i < path.getSize(); ++i) {
    names.append(QString::fromStdString(
        path[i].getConvertedText(vmime::charsets::UTF_8)));
  }
  return EMailFolderPathJoin(names);
}

/// The server path a module path names, undone by EMailFolderPathSplit().
auto VmimeFolderPath(const QString& path) -> vmime::utility::path {
  vmime::utility::path result;
  for (const auto& name : EMailFolderPathSplit(path)) {
    result /= vmime::utility::path::component(name.toStdString(),
                                              vmime::charsets::UTF_8);
  }
  return result;
}

auto ListAllFolders(const vmime::shared_ptr<vmime::net::store>& store)
    -> QList<EMailFolderInfo> {
  // Scoped: the folder objects must not outlive this function, or nothing in
  // the listing can be opened afterwards (see Impl::folder_cache).
  auto listed = store->getRootFolder()->getFolders(true);

  QChar separator;
  if (auto imap = vmime::dynamicCast<vmime::net::imap::IMAPStore>(store)) {
    if (const auto connection = imap->getConnection()) {
      separator = QChar::fromLatin1(connection->hierarchySeparator());
    }
  }

  QList<EMailFolderInfo> result;
  for (const auto& folder : listed) {
    const auto attributes = folder->getAttributes();
    const auto special = attributes.getSpecialUse();

    EMailFolderInfo info;
    info.path = FolderPathString(folder->getFullPath());
    if (info.path.isEmpty()) continue;
    info.display_name = QString::fromStdString(folder->getName().getBuffer());
    info.selectable =
        (attributes.getFlags() & vmime::net::folderAttributes::FLAG_NO_OPEN) ==
            0 &&
        (attributes.getType() &
         vmime::net::folderAttributes::TYPE_CONTAINS_MESSAGES) != 0;
    info.is_sent = special == vmime::net::folderAttributes::SPECIALUSE_SENT;
    info.is_inbox = special == vmime::net::folderAttributes::SPECIALUSE_INBOX;
    info.is_drafts = special == vmime::net::folderAttributes::SPECIALUSE_DRAFTS;
    info.is_trash = special == vmime::net::folderAttributes::SPECIALUSE_TRASH;
    info.is_archive =
        special == vmime::net::folderAttributes::SPECIALUSE_ARCHIVE;
    info.separator = separator;
    result.append(info);
  }
  return result;
}

}  // namespace

void EMailImapWorker::ListFolders(quint64 seq) {
  const CancelScope cancel_scope(token_, seq, impl_->timeouts);

  // A stop that arrived while this request was still queued applies to it:
  // there is no point opening a socket for work nobody wants any more.
  if (cancel_scope.Cancelled()) {
    fail(seq, MailCancelledError());
    return;
  }

  if (!impl_->store) {
    fail(seq, MailInternalError("not connected"));
    return;
  }

  try {
    // On the account's own connection, which a stop mid-reply would close.
    token_->Shield();
    const auto result = ListAllFolders(impl_->store);
    impl_->folder_cache = result;

    emit SignalFolders(seq, result);
  } catch (const vmime::exception& e) {
    fail(seq, classify(e, MailStage::kFOLDER));
  } catch (const std::exception& e) {
    // Nothing may propagate out of a slot: this runs from the worker thread's
    // event loop, where an escaping exception is std::terminate. Answering the
    // sequence also matters -- an unanswered request leaves the controller
    // busy forever.
    fail(seq, MailInternalError(QString::fromUtf8(e.what())));
  } catch (...) {
    fail(seq, MailInternalError("unknown error"));
  }
}

namespace {

/// The attributes a listing needs and nothing more. PEEK is in the set so that
/// even the header fetch cannot set \Seen.
auto ListingAttributes() -> vmime::net::fetchAttributes {
  // STRUCTURE is BODYSTRUCTURE: part types, names and sizes, no bytes. It is
  // what lets a row say "signed" for a nested multipart/signed, name its
  // attachments, and fetch only the signature part later.
  vmime::net::fetchAttributes attributes(
      vmime::net::fetchAttributes::ENVELOPE |
      vmime::net::fetchAttributes::SIZE | vmime::net::fetchAttributes::UID |
      vmime::net::fetchAttributes::FLAGS |
      vmime::net::fetchAttributes::STRUCTURE |
      vmime::net::fetchAttributes::PEEK);

  // IMAP is the only protocol that supports fetching a named header, and the
  // Message-ID is what Send & Confirm later matches on.
  attributes.add("Message-ID");
  // The top-level type and its protocol parameter are what tell a PGP/MIME
  // message apart in the list. Asked inside the same header-fields fetch, so
  // marking a row costs no round trip and downloads no body.
  attributes.add("Content-Type");
  // The thread a message belongs to; the envelope has In-Reply-To only.
  attributes.add("References");
  return attributes;
}

/// @p structure's parts, depth first, each with the IMAP section that
/// addresses it. The top-level part has no section of its own: it IS the
/// message, and its children are "1", "2", ...
void FlattenStructure(
    const vmime::shared_ptr<const vmime::net::messageStructure>& structure,
    const QString& prefix, int depth, QList<EMailPartInfo>& out) {
  if (!structure) return;
  for (size_t i = 0; i < structure->getPartCount(); ++i) {
    const auto part = structure->getPartAt(i);
    if (!part) continue;
    EMailPartInfo info;
    if (depth > 0) {
      info.section = prefix.isEmpty() ? QString::number(i + 1)
                                      : QString("%1.%2").arg(prefix).arg(i + 1);
    }
    // A Content-Type the sender got wrong means text/plain (RFC 2045, 5.2).
    // The server passes it on empty, and vmime calls any part it cannot name
    // an attachment.
    const auto type = part->getType();
    const bool unnamed = type.getType().empty() || type.getSubType().empty();
    info.mime_type = unnamed
                         ? QStringLiteral("text/plain")
                         : QString::fromStdString(type.generate()).toLower();
    info.name = QString::fromStdString(
        part->getName().getConvertedText(vmime::charsets::UTF_8));
    info.size = static_cast<qint64>(part->getSize());
    info.depth = depth;
    try {
      info.attachment = !unnamed && part->isAttachment();
    } catch (...) {
    }
    out.append(info);
    // Bounded: a hostile structure nests as deep as the server lets it.
    if (depth < 16)
      FlattenStructure(part->getStructure(), info.section, depth + 1, out);
  }
}

/// The part @p section names under @p structure, or null.
auto PartAt(const vmime::shared_ptr<vmime::net::messageStructure>& structure,
            const QString& section)
    -> vmime::shared_ptr<vmime::net::messagePart> {
  if (!structure || structure->getPartCount() == 0) return {};
  auto part = structure->getPartAt(0);
  if (section.isEmpty()) return part;
  for (const auto& step : section.split('.')) {
    bool ok = false;
    const auto n = step.toULongLong(&ok);
    if (!ok || n == 0 || !part) return {};
    auto children = part->getStructure();
    if (!children || n > children->getPartCount()) return {};
    part = children->getPartAt(static_cast<size_t>(n - 1));
  }
  return part;
}

/// What the listed Content-Type claims; see ClassifyListedContentType.
auto ListedProtection(const vmime::shared_ptr<const vmime::header>& header)
    -> EMailListedProtection {
  if (!header) return EMailListedProtection::kNONE;
  try {
    auto field = header->findField("Content-Type");
    if (!field) return EMailListedProtection::kNONE;

    auto type = vmime::dynamicCast<const vmime::contentTypeField>(field);
    auto media = field->getValue<vmime::mediaType>();
    if (!type || !media) return EMailListedProtection::kNONE;

    // findParameter, never getParameter: the latter inserts the parameter it
    // was asked about when it is missing.
    QString protocol;
    if (auto param = type->findParameter("protocol")) {
      protocol = QString::fromStdString(param->getValue().getBuffer());
    }
    return ClassifyListedContentType(QString::fromStdString(media->generate()),
                                     protocol);
  } catch (...) {
    return EMailListedProtection::kNONE;
  }
}

/// A message whose listing the parser could not read: what identifies it,
/// so it still has a row and can still be opened. No UID: no row at all.
auto UnreadableSummary(const vmime::shared_ptr<vmime::net::message>& message)
    -> std::optional<EMailMessageSummary> {
  EMailMessageSummary row;
  try {
    row.uid =
        QString::fromStdString(static_cast<vmime::string>(message->getUID()))
            .toULongLong();
  } catch (...) {
  }
  if (row.uid == 0) return std::nullopt;
  try {
    row.size = static_cast<qint64>(message->getSize());
  } catch (...) {
  }
  try {
    const auto flags = message->getFlags();
    row.seen = (flags & vmime::net::message::FLAG_SEEN) != 0;
    row.flagged = (flags & vmime::net::message::FLAG_MARKED) != 0;
    row.answered = (flags & vmime::net::message::FLAG_REPLIED) != 0;
  } catch (...) {
  }
  row.subject =
      EMailImapWorker::tr("(This message's details could not be read)");
  return row;
}

/// Opens @p folder again on a new connection. vmime closes a connection
/// whose response it could not parse, since what is left of that response
/// would be read as the answer to the next request. A message object outlives
/// its folder with what was already fetched, but cannot fetch more, so those
/// of @p messages from @p from on are looked up again by number.
void ReopenFolder(const vmime::shared_ptr<vmime::net::folder>& folder, int mode,
                  std::vector<vmime::shared_ptr<vmime::net::message>>& messages,
                  std::size_t from) {
  try {
    folder->close(false);
  } catch (const vmime::exception&) {
  }
  folder->open(mode, true);
  for (auto i = from; i < messages.size(); ++i) {
    messages[i] = folder->getMessage(messages[i]->getNumber());
  }
}

/// Unreadable messages read one at a time before the rest of the page is
/// taken as unreadable too.
constexpr qsizetype kUnreadableBeforeTheRest = 3;

/**
 * @brief Fetches what a listing shows of @p messages, as one request.
 *
 * A response the parser cannot read fails the whole request, and one message
 * the server describes in a way it does not accept used to cost the user the
 * page it was on. Then each message is asked for alone, and one that still
 * cannot be read is asked only for what identifies it; after
 * kUnreadableBeforeTheRest of those, so is the rest of the page, in one
 * request. A connection that failed is not this: that goes on up as it
 * always did.
 *
 * @return the messages that could not be read in full
 */
auto FetchListing(const vmime::shared_ptr<vmime::net::folder>& folder,
                  std::vector<vmime::shared_ptr<vmime::net::message>>& messages)
    -> QSet<const vmime::net::message*> {
  QSet<const vmime::net::message*> unreadable;
  const auto mode = folder->getMode();
  try {
    folder->fetchMessages(messages, ListingAttributes());
    return unreadable;
  } catch (const vmime::exceptions::invalid_response&) {
    LOG_WARN("a listing could not be parsed; reading its messages one by one");
  }
  ReopenFolder(folder, mode, messages, 0);

  const auto identifying = vmime::net::fetchAttributes(
      vmime::net::fetchAttributes::UID | vmime::net::fetchAttributes::FLAGS |
      vmime::net::fetchAttributes::SIZE);
  for (std::size_t i = 0; i < messages.size(); ++i) {
    // Each one that cannot be read costs a new login. A server that
    // describes a whole page so is asked for what identifies the rest in one
    // request, rather than logged in to fifty times.
    if (unreadable.size() >= kUnreadableBeforeTheRest) {
      std::vector<vmime::shared_ptr<vmime::net::message>> rest(
          messages.begin() + static_cast<std::ptrdiff_t>(i), messages.end());
      try {
        folder->fetchMessages(rest, identifying);
      } catch (const vmime::exceptions::invalid_response&) {
        ReopenFolder(folder, mode, messages, i);
      }
      for (auto j = i; j < messages.size(); ++j) {
        unreadable.insert(messages[j].get());
      }
      break;
    }
    std::vector<vmime::shared_ptr<vmime::net::message>> one{messages[i]};
    try {
      folder->fetchMessages(one, ListingAttributes());
      continue;
    } catch (const vmime::exceptions::invalid_response&) {
    }
    ReopenFolder(folder, mode, messages, i);
    one = {messages[i]};
    try {
      folder->fetchMessages(one, identifying);
    } catch (const vmime::exceptions::invalid_response&) {
      ReopenFolder(folder, mode, messages, i);
    }
    unreadable.insert(messages[i].get());
  }
  return unreadable;
}

auto SummarizeMessage(const vmime::shared_ptr<vmime::net::message>& message)
    -> EMailMessageSummary {
  EMailMessageSummary row;

  const auto uid_string = static_cast<vmime::string>(message->getUID());
  row.uid = QString::fromStdString(uid_string).toULongLong();
  row.size = static_cast<qint64>(message->getSize());

  auto header = message->getHeader();
  row.subject = HeaderText(header, "Subject");
  row.from = HeaderMailbox(header, "From");
  row.to = HeaderMailboxes(header, "To");
  row.cc = HeaderMailboxes(header, "Cc");
  row.message_id = NormalizeMessageId(HeaderValue(header, "Message-ID"));
  const auto in_reply_to =
      ParseMessageIdList(HeaderValue(header, "In-Reply-To"));
  if (!in_reply_to.isEmpty()) row.in_reply_to = in_reply_to.first();
  row.references = ParseMessageIdList(HeaderValue(header, "References"));

  const auto date = HeaderValue(header, "Date");
  if (!date.isEmpty()) {
    row.date = QDateTime::fromString(date, Qt::RFC2822Date);
  }
  // vmime writes a Date for every ENVELOPE, the epoch when the message has
  // none: a date nobody wrote is not shown as 1970.
  if (row.date.isValid() && row.date.toSecsSinceEpoch() == 0) row.date = {};

  row.protection = ListedProtection(header);
  try {
    FlattenStructure(message->getStructure(), {}, 0, row.parts);
  } catch (...) {
    // No structure came back: the row is still a row, just a plainer one.
    row.parts.clear();
  }
  row.structure = ClassifyListedStructure(row.parts);
  if (row.protection == EMailListedProtection::kNONE) {
    row.protection = row.structure.protection;
  }

  // FLAGS is in the listing's fetch, so this reads what came back rather than
  // asking again. A server that sent none leaves every flag clear.
  try {
    const auto flags = message->getFlags();
    row.seen = (flags & vmime::net::message::FLAG_SEEN) != 0;
    row.flagged = (flags & vmime::net::message::FLAG_MARKED) != 0;
    row.answered = (flags & vmime::net::message::FLAG_REPLIED) != 0;
  } catch (...) {
  }
  return row;
}

}  // namespace

namespace {

/// Whether the open @p folder still has the UIDVALIDITY @p expected (0 when
/// the caller does not know it). Read from the SELECT, so it costs nothing.
auto SameUidValidity(const vmime::shared_ptr<vmime::net::folder>& folder,
                     quint32 expected) -> bool {
  if (expected == 0) return true;
  auto imap = vmime::dynamicCast<vmime::net::imap::IMAPFolder>(folder);
  return !imap || imap->getUIDValidity() == expected;
}

/// The comparable facts about an open or named folder, or an unknown-valued
/// EMailFolderValidators when the server will not say.
auto ReadFolderValidators(const vmime::shared_ptr<vmime::net::folder>& folder)
    -> EMailFolderValidators {
  if (!folder) return {};

  try {
    auto status = folder->getStatus();
    if (!status) return {};

    EMailFolderValidators validators;
    validators.known = true;
    validators.message_count = static_cast<quint64>(status->getMessageCount());
    validators.unseen = static_cast<quint64>(status->getUnseenCount());

    // The UID fields are IMAP's, not the generic folder interface's.
    auto imap_status =
        vmime::dynamicCast<vmime::net::imap::IMAPFolderStatus>(status);
    if (imap_status) {
      validators.uid_validity =
          static_cast<quint32>(imap_status->getUIDValidity());
      validators.uid_next = static_cast<quint32>(imap_status->getUIDNext());
      validators.highest_mod_seq =
          static_cast<quint64>(imap_status->getHighestModSeq());
    }

    // A server that reports no UIDVALIDITY has given nothing a cache can be
    // keyed on, whatever else it said.
    if (validators.uid_validity == 0) return {};

    return validators;
  } catch (...) {
    return {};
  }
}

}  // namespace

void EMailImapWorker::FolderStatus(quint64 seq, const QString& folder_path) {
  const CancelScope cancel_scope(token_, seq, impl_->timeouts);

  // Nothing to report, and deliberately not an error: the caller's fallback is
  // to fetch the listing, which is exactly what it would have done anyway.
  if (cancel_scope.Cancelled() || !impl_->store) {
    emit SignalFolderStatus(seq, folder_path, {});
    return;
  }

  // STATUS does not need the folder selected, so this must not open one --
  // opening is what the round trip is being spent to avoid. An already-open
  // folder is reused rather than fetched again, because a second live object
  // on the same path is what OpenFolderReadOnly() exists to prevent.
  const bool cached = impl_->folder && impl_->folder_path == folder_path;
  try {
    vmime::shared_ptr<vmime::net::folder> folder;
    if (cached) {
      folder = impl_->folder;
      // Asked on the connection that has the folder selected, STATUS is
      // answered from what that connection has seen (RFC 3501, 6.3.10):
      // a flag written on another one, as every write is, shows only once a
      // command lets the server report it.
      if (auto imap =
              vmime::dynamicCast<vmime::net::imap::IMAPFolder>(folder)) {
        imap->noop();
      }
    } else {
      folder = impl_->store->getFolder(VmimeFolderPath(folder_path));
      // Asked on the account's own connection, which a stop mid-reply would
      // close: one short exchange, left to finish.
      token_->Shield();
    }

    emit SignalFolderStatus(seq, folder_path, ReadFolderValidators(folder));
  } catch (const vmime::exception& e) {
    // A refused STATUS (no such folder) still knows nothing, and the caller
    // falls back to listing. A dead link must be said, or every later poll
    // fails the same way while the account looks fine; and a reply cut off
    // on the cached folder leaves that folder's connection mid-response.
    if (cached) forget_folder();
    const auto error = classify(e, MailStage::kLISTING);
    if (connection_gone(error)) {
      fail(seq, error);
      return;
    }
    emit SignalFolderStatus(seq, folder_path, {});
  } catch (...) {
    emit SignalFolderStatus(seq, folder_path, {});
  }
}

void EMailImapWorker::ListMessages(quint64 seq, const QString& folder_path,
                                   quint64 before_seq, int page_size,
                                   int retained) {
  const CancelScope cancel_scope(token_, seq, impl_->timeouts);

  // A stop that arrived while this request was still queued applies to it:
  // there is no point opening a socket for work nobody wants any more.
  if (cancel_scope.Cancelled()) {
    fail(seq, MailCancelledError());
    return;
  }

  const bool reused = impl_->folder && impl_->folder_path == folder_path;
  try {
    auto folder = OpenFolderReadOnly(folder_path);
    if (!folder) {
      fail(seq, MailInternalError("no folder"));
      return;
    }
    // A folder this connection selected earlier still has the count it had
    // then: the server reports another client's expunges only when a command
    // allows it (RFC 3501, 7.4.1), and STATUS does not reach vmime's count.
    // A range built from the old count lists messages that are gone.
    if (reused) {
      if (auto imap =
              vmime::dynamicCast<vmime::net::imap::IMAPFolder>(folder)) {
        imap->noop();
      }
    }

    EMailMessagePage page;
    // Read once, here, and carried on every return path below: these rows and
    // the validators that describe them have to come from the same moment, or
    // a later visit would compare its STATUS against a folder state that was
    // never the one these rows were read from. Read first, too: on a folder
    // already open the count below is vmime's own, which only a command to
    // the server (this STATUS) brings up to date.
    page.validators = ReadFolderValidators(folder);
    const auto total = static_cast<int>(folder->getMessageCount());
    const auto size = MailClampPageSize(page_size);
    if (total == 0) {
      emit SignalMessages(seq, page);
      return;
    }

    // The session cap is applied before anything is asked of the server, so a
    // picker that has reached it costs the server nothing more.
    auto room = kMailMaxRetainedRows - retained;
    if (room <= 0) {
      page.capped = true;
      emit SignalMessages(seq, page);
      return;
    }

    // Paged newest-first by sequence number, which is a server-side range.
    // The alternative -- asking for everything and keeping the tail -- is what
    // this design exists to avoid.
    // A cursor from an earlier page can point past the end once another
    // client has expunged mail: servers answer a range beyond the last
    // message with BAD, which would fail the whole page.
    int highest = total;
    if (before_seq != 0) {
      highest = static_cast<int>(
          std::min<quint64>(before_seq - 1, static_cast<quint64>(total)));
    }
    if (highest <= 0) {
      emit SignalMessages(seq, page);
      return;
    }

    auto wanted = std::min(size, room);
    const auto first = std::max(1, highest - wanted + 1);

    auto messages =
        folder->getMessages(vmime::net::messageSet::byNumber(first, highest));
    const auto unreadable = FetchListing(folder, messages);

    for (auto it = messages.rbegin(); it != messages.rend(); ++it) {
      EMailMessageSummary row;
      if (unreadable.contains(it->get())) {
        auto placeholder = UnreadableSummary(*it);
        if (!placeholder) continue;
        row = *placeholder;
      } else {
        row = SummarizeMessage(*it);
      }
      // A row the server gave no UID cannot be opened, flagged or moved, and
      // two of them would be one row to the model.
      if (row.uid == 0) continue;
      // The cursor, ALONGSIDE the UID rather than instead of it. This used to
      // overwrite row.uid, which left every row identified by its position --
      // and a position is only true until something else is expunged.
      row.seq = static_cast<quint64>((*it)->getNumber());
      page.rows.append(row);
    }

    page.remaining = std::max(0, first - 1);
    page.capped = room <= size && page.remaining > 0;
    emit SignalMessages(seq, page);
  } catch (const vmime::exception& e) {
    const auto error = classify(e, MailStage::kLISTING);
    // Its connection may be left in the middle of a response.
    forget_folder();
    fail(seq, error);
  } catch (const std::exception& e) {
    // Nothing may propagate out of a slot: this runs from the worker thread's
    // event loop, where an escaping exception is std::terminate. Answering the
    // sequence also matters -- an unanswered request leaves the controller
    // busy forever.
    fail(seq, MailInternalError(QString::fromUtf8(e.what())));
  } catch (...) {
    fail(seq, MailInternalError("unknown error"));
  }
}

namespace {

using vmime::net::imap::IMAPSearchTokenFactory;
using vmime::net::imap::IMAPSearchTokenPtr;

auto VmimeDate(const QDate& date) -> vmime::datetime {
  return {date.year(), date.month(), date.day()};
}

/**
 * @brief The SEARCH keys for @p query, or nullopt when a term cannot be sent.
 *
 * Every key is ANDed, which is what IMAP does with a list. `is:signed` and
 * `is:encrypted` match the top-level Content-Type, so a signed message
 * wrapped in multipart/mixed is not found by them; has:attachment is applied
 * to the fetched rows instead, since SEARCH has no key for it.
 */
auto SearchKeys(const EMailSearchQuery& query, bool utf8)
    -> std::optional<std::vector<IMAPSearchTokenPtr>> {
  std::vector<IMAPSearchTokenPtr> keys;
  bool sendable = true;
  const auto text = [&](const QString& value) {
    auto quoted = ImapQuotable(value, utf8);
    if (!quoted) sendable = false;
    return quoted.value_or(std::string());
  };

  for (const auto& w : query.words) {
    const auto t = text(w);
    keys.push_back(IMAPSearchTokenFactory::OR(
        IMAPSearchTokenFactory::SUBJECT(t), IMAPSearchTokenFactory::FROM(t)));
  }
  for (const auto& v : query.from) {
    keys.push_back(IMAPSearchTokenFactory::FROM(text(v)));
  }
  for (const auto& v : query.to) {
    const auto t = text(v);
    keys.push_back(IMAPSearchTokenFactory::OR(IMAPSearchTokenFactory::TO(t),
                                              IMAPSearchTokenFactory::CC(t)));
  }
  for (const auto& v : query.subject) {
    keys.push_back(IMAPSearchTokenFactory::SUBJECT(text(v)));
  }
  for (const auto& v : query.body) {
    keys.push_back(IMAPSearchTokenFactory::BODY(text(v)));
  }
  // The Date header, as the list shows it, rather than the arrival date.
  if (query.before.isValid()) {
    keys.push_back(IMAPSearchTokenFactory::SENTBEFORE(VmimeDate(query.before)));
  }
  if (query.after.isValid()) {
    keys.push_back(IMAPSearchTokenFactory::SENTSINCE(VmimeDate(query.after)));
  }
  if (query.seen.has_value()) {
    keys.push_back(*query.seen ? IMAPSearchTokenFactory::SEEN()
                               : IMAPSearchTokenFactory::UNSEEN());
  }
  if (query.flagged.has_value()) {
    keys.push_back(*query.flagged ? IMAPSearchTokenFactory::FLAGGED()
                                  : IMAPSearchTokenFactory::UNFLAGGED());
  }
  // What the Mailbox's own checks found is narrowed to here; the rows are
  // then filtered on those checks as they come.
  if (query.WantsSigned()) {
    keys.push_back(
        IMAPSearchTokenFactory::HEADER("Content-Type", "multipart/signed"));
  }
  if (query.WantsEncrypted()) {
    keys.push_back(
        IMAPSearchTokenFactory::HEADER("Content-Type", "multipart/encrypted"));
  }
  if (query.larger > 0) {
    keys.push_back(IMAPSearchTokenFactory::LARGER(static_cast<uint32_t>(
        std::min<qint64>(query.larger, std::numeric_limits<uint32_t>::max()))));
  }
  // Nothing the server can narrow by -- has:attachment alone, say: every
  // message not about to be expunged, narrowed afterwards. vmime has no ALL.
  if (keys.empty()) keys.push_back(IMAPSearchTokenFactory::UNDELETED());
  if (!sendable) return std::nullopt;
  return keys;
}

}  // namespace

void EMailImapWorker::SearchMessages(quint64 seq, const QString& folder_path,
                                     const EMailSearchQuery& query,
                                     int page_size) {
  const CancelScope cancel_scope(token_, seq, impl_->timeouts);

  // A stop that arrived while this request was still queued applies to it:
  // there is no point opening a socket for work nobody wants any more.
  if (cancel_scope.Cancelled()) {
    fail(seq, MailCancelledError());
    return;
  }

  try {
    auto folder = OpenFolderReadOnly(folder_path);
    if (!folder) {
      fail(seq, MailInternalError("no folder"));
      return;
    }

    auto imap = vmime::dynamicCast<vmime::net::imap::IMAPFolder>(folder);
    if (!imap) {
      fail(seq, MailInternalError("search needs IMAP"));
      return;
    }

    const bool utf8 = query.NeedsUtf8();
    const auto keys = SearchKeys(query, utf8);
    if (!keys) {
      MailError error;
      error.category = MailErrorCategory::kLISTING;
      error.title = QCoreApplication::translate(
          "EMailTransport", "That search text cannot be sent");
      error.detail = QCoreApplication::translate(
          "EMailTransport",
          "A search may not contain line breaks or control characters.");
      fail(seq, error);
      return;
    }

    vmime::net::imap::IMAPSearchAttributes attributes;
    for (const auto& key : *keys) attributes.add(key);

    // vmime hands back the whole match set: IMAP SEARCH has no LIMIT and this
    // call materializes every UID. They are cheap individually, but the count
    // is the server's to choose, so the result is capped here and the user is
    // told the view was narrowed rather than being quietly given a slice.
    // CHARSET only when a term needs it: a server that knows no other is
    // still asked the plain way for an ASCII search.
    const vmime::charset utf8_charset(vmime::charsets::UTF_8);
    auto uids = imap->getMessageUIDsMatchingSearchAttributes(
        attributes, utf8 ? &utf8_charset : nullptr);

    EMailMessagePage page;
    const auto size = MailClampPageSize(page_size);
    if (uids.empty()) {
      emit SignalMessages(seq, page);
      return;
    }

    page.capped = static_cast<int>(uids.size()) > size;

    std::vector<vmime::net::message::uid> wanted;
    for (auto it = uids.rbegin();
         it != uids.rend() && static_cast<int>(wanted.size()) < size; ++it) {
      wanted.push_back(*it);
    }

    // One set, one fetch. Asking per UID meant a full server round trip for
    // every row -- fifty of them for a full page -- where the listing path
    // beside this one has always fetched its whole range at once. On anything
    // but a local server that was the difference between a search feeling
    // instant and feeling broken.
    auto set = vmime::net::messageSet::empty();
    for (const auto& uid : wanted)
      set.addRange(vmime::net::UIDMessageRange(uid));

    auto messages = folder->getMessages(set);
    if (!messages.empty()) {
      const auto unreadable = FetchListing(folder, messages);

      // The server may return these in its own order; the search asked for
      // newest first, so the order is restored rather than assumed.
      QHash<QString, EMailMessageSummary> by_uid;
      for (const auto& message : messages) {
        EMailMessageSummary row;
        if (unreadable.contains(message.get())) {
          auto placeholder = UnreadableSummary(message);
          if (!placeholder) continue;
          row = *placeholder;
        } else {
          row = SummarizeMessage(message);
        }
        // SummarizeMessage already read the real UID; only the cursor is
        // taken from the position. Search results are not paged by position,
        // so this is recorded for completeness rather than used.
        row.seq = static_cast<quint64>(message->getNumber());
        by_uid.insert(QString::fromStdString(message->getUID()), row);
      }

      for (const auto& uid : wanted) {
        const auto key = QString::fromStdString(uid);
        if (!by_uid.contains(key)) continue;
        const auto& row = by_uid[key];
        // What SEARCH cannot say, read off the structure just fetched.
        if (query.has_attachment && row.structure.attachments.isEmpty()) {
          continue;
        }
        page.rows.append(row);
      }
    }

    page.remaining = std::max(0, static_cast<int>(uids.size()) - size);
    // The UIDs found are only good together with the folder's UIDVALIDITY.
    if (!page.rows.isEmpty()) page.validators = ReadFolderValidators(folder);
    emit SignalMessages(seq, page);
  } catch (const vmime::exception& e) {
    const auto error = classify(e, MailStage::kLISTING);
    forget_folder();
    fail(seq, error);
  } catch (const std::exception& e) {
    // Nothing may propagate out of a slot: this runs from the worker thread's
    // event loop, where an escaping exception is std::terminate. Answering the
    // sequence also matters -- an unanswered request leaves the controller
    // busy forever.
    fail(seq, MailInternalError(QString::fromUtf8(e.what())));
  } catch (...) {
    fail(seq, MailInternalError("unknown error"));
  }
}

void EMailImapWorker::FetchMessage(quint64 seq, const QString& folder_path,
                                   quint64 uid, quint32 uid_validity) {
  const CancelScope cancel_scope(token_, seq, impl_->timeouts);

  // A stop that arrived while this request was still queued applies to it:
  // there is no point opening a socket for work nobody wants any more.
  if (cancel_scope.Cancelled()) {
    fail(seq, MailCancelledError());
    return;
  }

  try {
    auto folder = OpenFolderReadOnly(folder_path);
    if (!folder) {
      fail(seq, MailInternalError("no folder"));
      return;
    }
    if (!SameUidValidity(folder, uid_validity)) {
      fail(seq, MailFolderChangedError());
      return;
    }

    // By UID, which is the message's identity. Addressing by sequence number
    // meant asking for a POSITION: an expunge by another client renumbers
    // everything after it, so the row the user clicked and the message that
    // came back could be two different messages, with nothing to say so.
    auto messages = folder->getMessages(vmime::net::messageSet::byUID(
        static_cast<vmime::net::message::uid>(std::to_string(uid))));
    if (messages.empty()) {
      // A UID that no longer resolves means the message is gone, which is a
      // different thing from a fetch failing and is worth saying so.
      MailError error;
      error.category = MailErrorCategory::kFETCH;
      error.title = QCoreApplication::translate(
          "EMailTransport", "That message is no longer in this folder");
      error.detail = QCoreApplication::translate(
          "EMailTransport",
          "It was moved or deleted after this list was loaded. Refresh the "
          "folder to see what is there now.");
      fail(seq, error);
      return;
    }

    auto message = messages.front();
    folder->fetchMessage(message, vmime::net::fetchAttributes(
                                      vmime::net::fetchAttributes::SIZE));

    // Refused on the reported size, before a byte of the body is asked for.
    if (static_cast<qint64>(message->getSize()) > kMailMaxMessageSize) {
      MailError error;
      error.category = MailErrorCategory::kFETCH;
      error.title = QCoreApplication::translate(
          "EMailTransport", "That message is too large to open");
      fail(seq, error);
      return;
    }

    // Two ceilings, and the body has to respect both.
    //
    // The first is this application's own limit, which owes nothing to
    // anything the server said. The second is the server's own claim plus a
    // margin: it has just told us how big this message is, and a body that
    // runs well past that is either a server that is wrong about its own
    // mailbox or one that is trying something. Without either, the check above
    // was the ONLY bound and it was made of the server's own number -- so a
    // server that under-reported streamed as much as it liked into a stream
    // that would grow until the process was killed.
    //
    // The margin is generous because servers do miscount, usually over line
    // endings, and being refused a message you can see in another client would
    // be a worse failure than accepting a few kilobytes too many.
    constexpr size_t kFetchSizeSlack = 64U * 1024U;
    const auto claimed = static_cast<size_t>(message->getSize());
    auto limit = static_cast<size_t>(kMailMaxMessageSize);
    if (claimed > 0) {
      limit = std::min(limit, claimed + kFetchSizeSlack);
    }

    std::ostringstream stream;
    BoundedOutputStream out(stream, limit);

    // peek = true is the whole point: opening a message here must not be a
    // change to the mailbox, and the folder being read-only means the server
    // could not honour a \Seen write even if one were attempted.
    FetchProgress listener(this, seq);
    message->extract(out, &listener, 0, static_cast<size_t>(-1), true);

    const auto data = stream.str();
    emit SignalMessageFetched(
        seq, QByteArray(data.data(), static_cast<int>(data.size())));
  } catch (const vmime::exception& e) {
    const auto error = classify(e, MailStage::kFETCH);
    forget_folder();
    fail(seq, error);
  } catch (const std::exception& e) {
    // Nothing may propagate out of a slot: this runs from the worker thread's
    // event loop, where an escaping exception is std::terminate. Answering the
    // sequence also matters -- an unanswered request leaves the controller
    // busy forever.
    fail(seq, MailInternalError(QString::fromUtf8(e.what())));
  } catch (...) {
    fail(seq, MailInternalError("unknown error"));
  }
}

void EMailImapWorker::FetchPart(quint64 seq, const QString& folder_path,
                                quint64 uid, const QString& section,
                                qint64 offset, qint64 length,
                                quint32 uid_validity) {
  const CancelScope cancel_scope(token_, seq, impl_->timeouts);
  if (cancel_scope.Cancelled()) {
    fail(seq, MailCancelledError());
    return;
  }

  try {
    auto folder = OpenFolderReadOnly(folder_path);
    if (!folder) {
      fail(seq, MailInternalError("no folder"));
      return;
    }
    if (!SameUidValidity(folder, uid_validity)) {
      fail(seq, MailFolderChangedError());
      return;
    }

    auto messages = folder->getMessages(vmime::net::messageSet::byUID(
        static_cast<vmime::net::message::uid>(std::to_string(uid))));
    if (messages.empty()) {
      MailError error;
      error.category = MailErrorCategory::kFETCH;
      error.title = QCoreApplication::translate(
          "EMailTransport", "That message is no longer in this folder");
      fail(seq, error);
      return;
    }
    auto message = messages.front();

    const auto start = static_cast<size_t>(std::max<qint64>(0, offset));
    const auto want =
        static_cast<size_t>(std::clamp<qint64>(length, 0, kMailMaxPartFetch));
    std::ostringstream stream;
    // A partial FETCH answers with at most what it asked for; a server that
    // sends more is refused rather than buffered.
    BoundedOutputStream out(stream, want);

    // PEEK, on a read-only folder, as every read here is.
    if (section.isEmpty()) {
      message->extract(out, nullptr, start, want, true);
    } else {
      folder->fetchMessage(
          message,
          vmime::net::fetchAttributes(vmime::net::fetchAttributes::STRUCTURE));
      const auto part = PartAt(message->getStructure(), section);
      if (!part) {
        fail(seq, MailInternalError("no such part"));
        return;
      }
      message->extractPart(part, out, nullptr, start, want, true);
    }

    const auto data = stream.str();
    emit SignalPartFetched(
        seq, QByteArray(data.data(), static_cast<qsizetype>(data.size())));
  } catch (const vmime::exception& e) {
    const auto error = classify(e, MailStage::kFETCH);
    forget_folder();
    fail(seq, error);
  } catch (const std::exception& e) {
    fail(seq, MailInternalError(QString::fromUtf8(e.what())));
  } catch (...) {
    fail(seq, MailInternalError("unknown error"));
  }
}

void EMailImapWorker::FindInSentFolder(quint64 seq, const QString& message_id) {
  const CancelScope cancel_scope(token_, seq, impl_->timeouts);

  // A stop that arrived while this request was still queued applies to it:
  // there is no point opening a socket for work nobody wants any more.
  if (cancel_scope.Cancelled()) {
    fail(seq, MailCancelledError());
    return;
  }

  try {
    const auto path = ResolveSentFolder();
    if (path.isEmpty()) {
      // "We could not tell" is a different answer from "it is not there", and
      // collapsing the two would claim knowledge we do not have.
      emit SignalSentLookup(seq, false, false, {});
      return;
    }

    auto folder = OpenFolderReadOnly(path);
    if (!folder) {
      emit SignalSentLookup(seq, false, false, path);
      return;
    }

    auto imap = vmime::dynamicCast<vmime::net::imap::IMAPFolder>(folder);
    if (!imap) {
      emit SignalSentLookup(seq, false, false, path);
      return;
    }

    // Escaped, and refused outright if it cannot be. On the byte-preserving
    // send path this identifier is read out of a message the user loaded from
    // elsewhere, so it is chosen by whoever wrote that message -- a quote in
    // it would end the search string early and the rest would be read as more
    // of the command.
    // With its angle brackets: IMAP HEADER search is a substring match, and
    // a bare "abc@example.org" also matches "xabc@example.org.uk".
    const auto needle =
        ImapQuotable("<" + NormalizeMessageId(message_id) + ">");
    if (!needle) {
      // Not an error worth stopping the user over: the copy in Sent simply
      // cannot be confirmed by searching for an identifier like this one.
      emit SignalSentLookup(seq, false, false, path);
      return;
    }

    vmime::net::imap::IMAPSearchAttributes attributes;
    attributes.add(vmime::net::imap::IMAPSearchTokenFactory::HEADER(
        "Message-ID", *needle));
    auto uids = imap->getMessageUIDsMatchingSearchAttributes(attributes);

    emit SignalSentLookup(seq, true, !uids.empty(), path);
  } catch (const vmime::exception& e) {
    fail(seq, classify(e, MailStage::kLISTING));
  } catch (const std::exception& e) {
    // Nothing may propagate out of a slot: this runs from the worker thread's
    // event loop, where an escaping exception is std::terminate. Answering the
    // sequence also matters -- an unanswered request leaves the controller
    // busy forever.
    fail(seq, MailInternalError(QString::fromUtf8(e.what())));
  } catch (...) {
    fail(seq, MailInternalError("unknown error"));
  }
}

namespace {

/// The UIDVALIDITY of an open folder; 0 when the server did not say.
auto UidValidityOf(const vmime::shared_ptr<vmime::net::folder>& folder)
    -> quint32 {
  auto imap_status = vmime::dynamicCast<vmime::net::imap::IMAPFolderStatus>(
      folder->getStatus());
  return imap_status ? static_cast<quint32>(imap_status->getUIDValidity()) : 0;
}

using ImapConnection = vmime::shared_ptr<vmime::net::imap::IMAPConnection>;
using ImapResponse = std::unique_ptr<vmime::net::imap::IMAPParser::response>;

/// The store's own connection, logged in since Connect; null without one.
auto StoreConnection(const vmime::shared_ptr<vmime::net::store>& store)
    -> ImapConnection {
  auto imap = vmime::dynamicCast<vmime::net::imap::IMAPStore>(store);
  return imap ? imap->getConnection() : nullptr;
}

/// Sends one command on @p connection and fails unless it is answered OK.
/**
 * @brief What the server said refusing a command: "[CODE] text".
 *
 * The code (RFC 5530: TRYCREATE, ALREADYEXISTS, NONEXISTENT, ...) is what
 * tells a folder gone from a command refused, so it is kept.
 */
auto RefusalText(const vmime::net::imap::IMAPParser::response& response)
    -> std::string {
  using Code = vmime::net::imap::IMAPParser::resp_text_code;
  std::string out = response.getErrorLog();
  const auto& done = response.response_done;
  if (!done || !done->response_tagged ||
      !done->response_tagged->resp_cond_state ||
      !done->response_tagged->resp_cond_state->resp_text) {
    return out;
  }
  const auto& said = *done->response_tagged->resp_cond_state->resp_text;
  std::string code;
  if (said.resp_text_code) {
    if (said.resp_text_code->type == Code::TRYCREATE) {
      code = "TRYCREATE";
    } else if (said.resp_text_code->type == Code::OTHER &&
               said.resp_text_code->atom) {
      code = said.resp_text_code->atom->value;
    }
  }
  std::string text;
  if (!code.empty()) text = "[" + code + "] ";
  text += said.text;
  if (!out.empty()) text += " (" + out + ")";
  return text;
}

auto RunCommand(const ImapConnection& connection, const std::string& text)
    -> ImapResponse {
  vmime::net::imap::IMAPCommand::createCommand(text)->send(connection);
  ImapResponse response(connection->readResponse());
  if (response->isBad() ||
      response->response_done->response_tagged->resp_cond_state->status !=
          vmime::net::imap::IMAPParser::resp_cond_state::OK) {
    throw vmime::exceptions::command_error(text, RefusalText(*response),
                                           "bad response");
  }
  return response;
}

/// @p path as a quoted mailbox name for a command on @p connection.
auto QuotedMailbox(const ImapConnection& connection, const QString& path)
    -> std::string {
  return vmime::net::imap::IMAPUtils::quoteString(
      vmime::net::imap::IMAPUtils::pathToString(
          connection->hierarchySeparator(), VmimeFolderPath(path)));
}

/// The UIDVALIDITY a SELECT or EXAMINE answered with; 0 when it did not say.
auto UidValidityIn(const vmime::net::imap::IMAPParser::response& response)
    -> quint32 {
  for (const auto& item : response.continue_req_or_response_data) {
    const auto* data = item->response_data.get();
    if (data == nullptr || !data->resp_cond_state ||
        !data->resp_cond_state->resp_text) {
      continue;
    }
    const auto* code = data->resp_cond_state->resp_text->resp_text_code.get();
    if (code != nullptr &&
        code->type ==
            vmime::net::imap::IMAPParser::resp_text_code::UIDVALIDITY &&
        code->nz_number) {
      return static_cast<quint32>(code->nz_number->value);
    }
  }
  return 0;
}

/// The UIDs a UID SEARCH answered with, in the order given; zero left out.
auto SearchedUids(const vmime::net::imap::IMAPParser::response& response)
    -> QList<quint64> {
  QList<quint64> out;
  for (const auto& item : response.continue_req_or_response_data) {
    const auto* data = item->response_data.get();
    if (data == nullptr || !data->mailbox_data ||
        data->mailbox_data->type !=
            vmime::net::imap::IMAPParser::mailbox_data::SEARCH) {
      continue;
    }
    for (const auto& number : data->mailbox_data->search_nz_number_list) {
      if (number && number->value != 0) out.append(number->value);
    }
  }
  return out;
}

/**
 * @brief Runs @p write with @p path selected for writing on the store's own
 *        connection, which is logged in already.
 *
 * A folder opened for each write would cost a login, and closing the folder
 * being read for it another. vmime has no call for this, so the commands are
 * sent by hand; the folder is left again by EXAMINE, which, unlike CLOSE,
 * expunges nothing.
 *
 * Returns false, having written nothing, when the folder's UIDVALIDITY is
 * not @p uid_validity (0: whichever): the folder was re-created since the
 * UIDs were read, and they may name other messages now.
 */
template <typename Write>
auto WriteInFolder(const ImapConnection& connection, const QString& path,
                   quint32 uid_validity, Write write) -> bool {
  const auto mailbox = QuotedMailbox(connection, path);
  const auto selected =
      UidValidityIn(*RunCommand(connection, "SELECT " + mailbox));
  const bool same = uid_validity == 0 || selected == uid_validity;
  if (same) write(connection);
  RunCommand(connection, "EXAMINE " + mailbox);
  return same;
}

}  // namespace

void EMailImapWorker::SetFlags(quint64 seq, const QString& folder_path,
                               const QList<quint64>& uids, EMailFlag flag,
                               bool on, quint32 uid_validity) {
  write_flags(seq, folder_path, uids, false, flag, on, uid_validity);
}

void EMailImapWorker::MarkFolderSeen(quint64 seq, const QString& folder_path,
                                     quint32 uid_validity) {
  write_flags(seq, folder_path, {}, true, EMailFlag::kSEEN, true, uid_validity);
}

void EMailImapWorker::write_flags(quint64 seq, const QString& folder_path,
                                  const QList<quint64>& uids, bool whole_folder,
                                  EMailFlag flag, bool on,
                                  quint32 uid_validity) {
  const CancelScope cancel_scope(token_, seq, impl_->timeouts);

  if (cancel_scope.Cancelled()) {
    fail(seq, MailCancelledError());
    return;
  }

  // Nothing to change is a change that succeeded; no folder is opened for it.
  if (uids.isEmpty() && !whole_folder) {
    emit SignalFlagsSet(seq, folder_path, uids, flag, on);
    return;
  }

  try {
    const auto connection = StoreConnection(impl_->store);
    if (!connection) {
      fail(seq, MailInternalError("no connection"));
      return;
    }
    // A write once sent is seen through: stopped mid-reply, its outcome
    // would be unknown and the account's connection closed.
    token_->Shield();

    std::vector<vmime::net::message::uid> set;
    set.reserve(static_cast<size_t>(uids.size()));
    for (const auto uid : uids) {
      set.emplace_back(std::to_string(uid));
    }
    const auto messages = whole_folder ? vmime::net::messageSet::byUID("1", "*")
                                       : vmime::net::messageSet::byUID(set);

    // Exactly one flag, added or removed; never FLAG_MODE_SET, which would
    // replace whatever else the message carries -- \Answered, keywords another
    // client set -- with this one flag.
    // SILENT: the server need not echo every message's flags back, which
    // for a whole folder is a line per message.
    const char* name = "\\Seen";
    if (flag == EMailFlag::kFLAGGED) name = "\\Flagged";
    if (flag == EMailFlag::kANSWERED) name = "\\Answered";
    const auto store =
        "UID STORE " +
        vmime::net::imap::IMAPUtils::messageSetToSequenceSet(messages) +
        (on ? " +FLAGS.SILENT (" : " -FLAGS.SILENT (") + name + ")";
    const bool same = WriteInFolder(
        connection, folder_path, uid_validity,
        [&store](const ImapConnection& c) { RunCommand(c, store); });
    // A re-created folder: its messages are left alone, and none changed.
    emit SignalFlagsSet(seq, folder_path, same ? uids : QList<quint64>{}, flag,
                        on);
  } catch (const vmime::exception& e) {
    fail(seq, classify(e, MailStage::kLISTING));
  } catch (const std::exception& e) {
    // Nothing may propagate out of a slot; see FetchMessage.
    fail(seq, MailInternalError(QString::fromUtf8(e.what())));
  } catch (...) {
    fail(seq, MailInternalError("unknown error"));
  }
}

void EMailImapWorker::Disconnect() { impl_->Close(); }

void EMailImapWorker::forget_folder() {
  if (!impl_->folder) return;
  try {
    if (impl_->folder->isOpen()) impl_->folder->close(false);
  } catch (...) {
  }
  impl_->folder = nullptr;
  impl_->folder_path.clear();
}

void EMailImapWorker::fail(quint64 seq, MailError error) {
  if (connection_gone(error)) {
    impl_->Close();
    error = MailConnectionLostError(error);
  }
  emit SignalFailed(seq, error);
}

auto EMailImapWorker::classify(const vmime::exception& e, MailStage stage) const
    -> MailError {
  return ClassifyVmimeException(
      e, stage, impl_->timeouts && impl_->timeouts->LastWasCancelled());
}

auto EMailImapWorker::connection_gone(const MailError& error) const -> bool {
  // A stop is the user's, not the connection's; the request is abandoned and
  // the folder forgotten, which is all a stop needs.
  if (error.category == MailErrorCategory::kCANCELLED) return false;
  if (!impl_->store) return true;
  // A socket that failed, or a reply that never finished, leaves the
  // connection mid-response even when the socket still claims to be open.
  if (error.category == MailErrorCategory::kCONNECT ||
      error.category == MailErrorCategory::kTIMEOUT) {
    return true;
  }
  try {
    return !impl_->store->isConnected();
  } catch (...) {
    return true;
  }
}

auto EMailImapWorker::OpenFolderForWrite(const QString& path)
    -> vmime::shared_ptr<vmime::net::folder> {
  if (!impl_->store) return nullptr;

  // The cached read-only folder goes first, whatever path it holds: vmime
  // refuses open() while any other live object shares the path, so a cached
  // Sent folder would make this fail every time.
  forget_folder();

  auto folder = impl_->store->getFolder(VmimeFolderPath(path));

  // Deliberately NOT stored in impl_->folder. Nothing may inherit a writable
  // handle: the next reader opens its own, read-only, as it always did.
  folder->open(vmime::net::folder::MODE_READ_WRITE, true);
  return folder;
}

namespace {

/// Whether @p folder already holds a message carrying @p message_id.
auto SentFolderHolds(const vmime::shared_ptr<vmime::net::folder>& folder,
                     const QString& message_id) -> bool {
  auto imap = vmime::dynamicCast<vmime::net::imap::IMAPFolder>(folder);
  if (!imap || message_id.isEmpty()) return false;

  // See FindInSentFolder: this identifier comes out of message bytes, so it is
  // escaped, and a value that cannot be escaped is treated as "not found"
  // rather than sent. Filing a second copy is a far smaller problem than
  // letting a message dictate part of an IMAP command.
  // Bracketed, as in FindInSentFolder: the search is by substring.
  const auto needle = ImapQuotable("<" + NormalizeMessageId(message_id) + ">");
  if (!needle) return false;

  vmime::net::imap::IMAPSearchAttributes attributes;
  attributes.add(
      vmime::net::imap::IMAPSearchTokenFactory::HEADER("Message-ID", *needle));
  return !imap->getMessageUIDsMatchingSearchAttributes(attributes).empty();
}

}  // namespace

void EMailImapWorker::SaveToSentFolder(quint64 seq, const QString& message_id,
                                       const QByteArray& eml) {
  const CancelScope cancel_scope(token_, seq, impl_->timeouts);

  // A stop that arrived while this request was still queued applies to it:
  // there is no point opening a socket for work nobody wants any more.
  if (cancel_scope.Cancelled()) {
    fail(seq, MailCancelledError());
    return;
  }

  vmime::shared_ptr<vmime::net::folder> folder;
  // Declared out here so the catch blocks can say WHERE the copy was being
  // filed. They used to report an empty folder, which the dialog then wrote
  // over the resolved name -- losing the one fact the user needs to go and
  // look for the message themselves.
  QString path;
  // Once the server accepted the copy, a failure after it (the read-back, the
  // close) is not a failure to file it: reported as one, the user would file
  // a second copy by hand.
  bool appended = false;

  try {
    path = ResolveSentFolder();
    if (path.isEmpty()) {
      emit SignalSentSaved(seq, MailSentSaveOutcome::kUNRESOLVED, {}, {});
      return;
    }

    folder = OpenFolderForWrite(path);
    if (!folder) {
      emit SignalSentSaved(seq, MailSentSaveOutcome::kFAILED, path,
                           MailInternalError("cannot open the Sent folder"));
      return;
    }

    const auto needle = NormalizeMessageId(message_id);

    // Asked before anything is written. A server that files its own copy --
    // Gmail does, most do not -- would otherwise end up with two, and a
    // duplicate in Sent is a thing the user then has to clean up by hand.
    if (SentFolderHolds(folder, needle)) {
      folder->close(false);
      emit SignalSentSaved(seq, MailSentSaveOutcome::kALREADY_THERE, path, {});
      return;
    }

    // The stream overload, for the same reason the SMTP worker uses it: these
    // octets may be exactly what a signature covers, and anything that parses
    // and re-renders the message would rewrite them.
    vmime::utility::inputStreamStringAdapter input(
        std::string(eml.constData(), static_cast<size_t>(eml.size())));

    // Seen, because a message the user just sent has been read by definition.
    // Leaving it unread would put a bold entry in Sent and a "1 unread" badge
    // on a folder nobody reads.
    folder->addMessage(input, static_cast<size_t>(eml.size()),
                       vmime::net::message::FLAG_SEEN, nullptr, nullptr);
    appended = true;

    // Read back rather than trusted. The append reported success, but what
    // matters to the user is that the copy is findable in the folder, and a
    // message with no Message-ID cannot be looked up at all -- which is
    // reported as the gap it is rather than as a confirmation.
    const auto verified = SentFolderHolds(folder, needle);
    folder->close(false);

    emit SignalSentSaved(seq,
                         verified ? MailSentSaveOutcome::kSAVED
                                  : MailSentSaveOutcome::kSAVED_UNVERIFIED,
                         path, {});
  } catch (const vmime::exception& e) {
    if (folder) {
      try {
        if (folder->isOpen()) folder->close(false);
      } catch (...) {
      }
    }

    if (appended) {
      emit SignalSentSaved(seq, MailSentSaveOutcome::kSAVED_UNVERIFIED, path,
                           {});
      return;
    }

    // Reported as a failure to FILE the message, never as a failure to send
    // it. The send already succeeded and nothing here can undo that.
    emit SignalSentSaved(seq, MailSentSaveOutcome::kFAILED, path,
                         classify(e, MailStage::kLISTING));
  } catch (const std::exception& e) {
    // See the SignalFailed slots above: nothing may escape a slot, and the
    // sequence has to be answered either way.
    emit SignalSentSaved(seq, MailSentSaveOutcome::kFAILED, path,
                         MailInternalError(QString::fromUtf8(e.what())));
  } catch (...) {
    emit SignalSentSaved(seq, MailSentSaveOutcome::kFAILED, path,
                         MailInternalError("unknown error"));
  }
}

auto EMailImapWorker::OpenFolderReadOnly(const QString& path)
    -> vmime::shared_ptr<vmime::net::folder> {
  if (!impl_->store) return nullptr;

  if (impl_->folder && impl_->folder->isOpen() && impl_->folder_path == path) {
    return impl_->folder;
  }

  // Release the previous folder outright rather than merely closing it. A
  // closed-but-still-alive IMAPFolder stays in the store's registry, and
  // open() refuses when any other live object shares the path -- so keeping
  // one around makes reopening the very same folder fail.
  forget_folder();

  auto folder = impl_->store->getFolder(VmimeFolderPath(path));

  folder->open(vmime::net::folder::MODE_READ_ONLY, true);

  impl_->folder = folder;
  impl_->folder_path = path;
  return folder;
}

auto EMailImapWorker::ResolveSentFolder() -> QString {
  const auto override_path = impl_->account.sent_folder_override.trimmed();
  if (!override_path.isEmpty()) return override_path;

  if (!fill_folder_cache()) return {};
  for (const auto& info : impl_->folder_cache) {
    if (info.is_sent && info.selectable) return info.path;
  }
  return {};
}

auto EMailImapWorker::fill_folder_cache() -> bool {
  if (!impl_->folder_cache.isEmpty()) return true;
  if (!impl_->store) return false;
  try {
    impl_->folder_cache = ListAllFolders(impl_->store);
  } catch (...) {
    return false;
  }
  return !impl_->folder_cache.isEmpty();
}

void StopMailWorkerThread(QThread* thread, const char* what) {
  if (thread == nullptr) return;
  thread->quit();
  if (thread->wait(5000)) {
    thread->deleteLater();
    return;
  }
  LOG_ERROR(QString("%1 did not stop; detaching it").arg(what));
  thread->setParent(nullptr);
  QObject::connect(thread, &QThread::finished, thread, &QObject::deleteLater);
}

// ------------------------------------------------------------------ drafts

auto EMailImapWorker::ResolveDraftsFolder() -> QString {
  // Not through the Sent lookup: with a Sent folder set by hand that lists
  // nothing, and the Drafts folder would never be found.
  if (!fill_folder_cache()) return {};
  for (const auto& info : impl_->folder_cache) {
    if (info.is_drafts && info.selectable) return info.path;
  }
  // A server without SPECIAL-USE: the folder every mail program calls Drafts.
  for (const auto& info : impl_->folder_cache) {
    if (!info.selectable) continue;
    const auto leaf = EMailFolderPathLeaf(info.path).section(u'.', -1);
    if (leaf.compare(QStringView(u"Drafts"), Qt::CaseInsensitive) == 0)
      return info.path;
  }
  return {};
}

namespace {

/// The UID of the message whose Message-ID is @p message_id; 0 when none.
auto FindUidByMessageId(const vmime::shared_ptr<vmime::net::folder>& folder,
                        const QString& message_id) -> quint64 {
  auto imap = vmime::dynamicCast<vmime::net::imap::IMAPFolder>(folder);
  if (!imap || message_id.isEmpty()) return 0;
  const auto needle = ImapQuotable("<" + NormalizeMessageId(message_id) + ">");
  if (!needle) return 0;
  vmime::net::imap::IMAPSearchAttributes attributes;
  attributes.add(
      vmime::net::imap::IMAPSearchTokenFactory::HEADER("Message-ID", *needle));
  quint64 newest = 0;
  for (const auto& uid :
       imap->getMessageUIDsMatchingSearchAttributes(attributes)) {
    newest = std::max(newest, QString::fromStdString(uid).toULongLong());
  }
  return newest;
}

}  // namespace

auto EMailImapWorker::delete_draft(const QString& path, quint64 uid,
                                   quint32 uid_validity)
    -> EMailDraftSaved::Replaced {
  using R = EMailDraftSaved::Replaced;
  // Without a UIDVALIDITY to compare, the UID kept from before may name a
  // different message now, which is never deleted.
  if (uid_validity == 0) return R::kKEPT;
  const auto connection = StoreConnection(impl_->store);
  if (!connection) throw vmime::exceptions::not_connected();

  const auto id = std::to_string(uid);
  const bool uidplus = connection->hasCapability("UIDPLUS");
  const bool same = WriteInFolder(
      connection, path, uid_validity, [&](const ImapConnection& c) {
        RunCommand(c, "UID STORE " + id + " +FLAGS.SILENT (\\Deleted)");
        // This message and no other: a plain EXPUNGE, or a CLOSE, would also
        // remove whatever another client had marked \Deleted.
        if (uidplus) RunCommand(c, "UID EXPUNGE " + id);
      });
  if (!same) return R::kKEPT;
  return uidplus ? R::kREMOVED : R::kMARKED_DELETED;
}

void EMailImapWorker::SaveDraft(quint64 seq, const QByteArray& eml,
                                const QString& message_id,
                                const QString& replace_folder,
                                quint64 replace_uid,
                                quint32 replace_uid_validity) {
  const CancelScope cancel_scope(token_, seq, impl_->timeouts);
  if (cancel_scope.Cancelled()) {
    fail(seq, MailCancelledError());
    return;
  }

  try {
    EMailDraftSaved saved;
    saved.folder = ResolveDraftsFolder();
    if (saved.folder.isEmpty()) {
      MailError error;
      error.category = MailErrorCategory::kFETCH;
      error.title = tr("This account has no Drafts folder.");
      fail(seq, error);
      return;
    }

    auto folder = OpenFolderForWrite(saved.folder);
    // A tab that no longer knows the copy it saved -- restored after a
    // restart, say -- still replaces it: the draft keeps its Message-ID from
    // its first save, so the copy before is the one that has it now.
    QString old_folder = replace_folder;
    quint64 old_uid = replace_uid;
    quint32 old_uid_validity = replace_uid_validity;
    if (old_uid == 0) {
      old_uid = FindUidByMessageId(folder, message_id);
      old_folder = saved.folder;
      old_uid_validity = old_uid != 0 ? UidValidityOf(folder) : 0;
    }
    // Byte for byte, through the stream overload, like a copy in Sent.
    vmime::utility::inputStreamStringAdapter input(
        std::string(eml.constData(), static_cast<size_t>(eml.size())));
    const auto added = folder->addMessage(
        input, static_cast<size_t>(eml.size()),
        vmime::net::message::FLAG_SEEN | vmime::net::message::FLAG_DRAFT,
        nullptr, nullptr);
    saved.uid_validity = UidValidityOf(folder);

    // APPENDUID names it, from a server with UIDPLUS; otherwise it is
    // looked up by its Message-ID.
    if (!added.isEmpty()) {
      struct UidOf : vmime::net::messageSetEnumerator {
        quint64 uid{0};
        void enumerateNumberMessageRange(
            const vmime::net::numberMessageRange&) override {}
        void enumerateUIDMessageRange(
            const vmime::net::UIDMessageRange& range) override {
          // 0 for anything but a number, such as "*".
          uid = QString::fromStdString(range.getLast()).toULongLong();
        }
      } enumerator;
      added.enumerate(enumerator);
      saved.uid = enumerator.uid;
    }
    if (saved.uid == 0) saved.uid = FindUidByMessageId(folder, message_id);
    folder->close(false);
    // Let go of it: vmime refuses to open a path another live object holds.
    folder.reset();

    if (old_uid != 0 && old_uid != saved.uid) {
      // The new draft is on the server whatever happens to the old one: a
      // failure here leaves the old one where it was, and says so.
      try {
        saved.replaced =
            delete_draft(old_folder.isEmpty() ? saved.folder : old_folder,
                         old_uid, old_uid_validity);
      } catch (...) {
        saved.replaced = EMailDraftSaved::Replaced::kKEPT;
      }
    }
    emit SignalDraftSaved(seq, saved);
  } catch (const vmime::exception& e) {
    fail(seq, classify(e, MailStage::kLISTING));
  } catch (const std::exception& e) {
    fail(seq, MailInternalError(QString::fromUtf8(e.what())));
  } catch (...) {
    fail(seq, MailInternalError("unknown error"));
  }
}

void EMailImapWorker::MoveMessages(quint64 seq, const QString& folder,
                                   const QList<quint64>& uids,
                                   const QString& target,
                                   quint32 uid_validity) {
  const CancelScope cancel_scope(token_, seq, impl_->timeouts);
  if (cancel_scope.Cancelled()) {
    fail(seq, MailCancelledError());
    return;
  }
  if (uids.isEmpty()) {
    emit SignalMoved(seq, folder, uids, target);
    return;
  }
  // Set once the copies are in the target: a failure after that is not
  // "nothing was moved", and trying again would copy them a second time.
  bool copied = false;
  try {
    const auto connection = StoreConnection(impl_->store);
    if (!connection) {
      fail(seq, MailInternalError("no connection"));
      return;
    }
    // See write_flags.
    token_->Shield();
    const bool can_move = connection->hasCapability("MOVE");
    const bool uidplus = connection->hasCapability("UIDPLUS");
    if (!can_move && !uidplus) {
      MailError error;
      error.category = MailErrorCategory::kFOLDER;
      error.title = tr("This server cannot move messages.");
      error.detail =
          tr("The server offers neither MOVE nor UIDPLUS: moving a message "
             "would also remove the others marked for deletion.");
      fail(seq, error);
      return;
    }

    // Folded into runs: a page selected whole names 50 UIDs in one "a:b".
    const auto set = EMailUidSetText(uids);
    if (set.empty()) {
      emit SignalMoved(seq, folder, {}, target);
      return;
    }
    const auto destination = QuotedMailbox(connection, target);

    const bool same = WriteInFolder(
        connection, folder, uid_validity, [&](const ImapConnection& c) {
          if (can_move) {
            RunCommand(c, "UID MOVE " + set + " " + destination);
            return;
          }
          RunCommand(c, "UID COPY " + set + " " + destination);
          copied = true;
          RunCommand(c, "UID STORE " + set + " +FLAGS.SILENT (\\Deleted)");
          try {
            // These messages and no others: a plain EXPUNGE would also
            // remove whatever another client had marked \Deleted.
            RunCommand(c, "UID EXPUNGE " + set);
          } catch (const vmime::exception&) {
            // Left marked, they would go at the next expunge by any client,
            // although the user was told they are still here.
            try {
              RunCommand(c, "UID STORE " + set + " -FLAGS.SILENT (\\Deleted)");
            } catch (...) {
              LOG_WARN(
                  "could not take \\Deleted off again after a failed "
                  "EXPUNGE");
            }
            throw;
          }
        });
    emit SignalMoved(seq, folder, same ? uids : QList<quint64>{}, target);
  } catch (const vmime::exception& e) {
    auto error = classify(e, MailStage::kFOLDER);
    error.copied_not_removed = copied;
    fail(seq, error);
  } catch (const std::exception& e) {
    fail(seq, MailInternalError(QString::fromUtf8(e.what())));
  } catch (...) {
    fail(seq, MailInternalError("unknown error"));
  }
}

void EMailImapWorker::RemoveDraft(quint64 seq, const QString& folder,
                                  quint64 uid, quint32 uid_validity) {
  const CancelScope cancel_scope(token_, seq, impl_->timeouts);
  if (cancel_scope.Cancelled()) {
    fail(seq, MailCancelledError());
    return;
  }
  try {
    emit SignalDraftRemoved(seq, delete_draft(folder, uid, uid_validity));
  } catch (const vmime::exception& e) {
    fail(seq, classify(e, MailStage::kLISTING));
  } catch (const std::exception& e) {
    fail(seq, MailInternalError(QString::fromUtf8(e.what())));
  } catch (...) {
    fail(seq, MailInternalError("unknown error"));
  }
}

// --------------------------------------------------------- deleting for good

void EMailImapWorker::refuse(quint64 seq, const QString& title,
                             const QString& detail, bool folder_missing) {
  MailError error;
  error.category = MailErrorCategory::kFOLDER;
  error.title = title;
  error.detail = detail;
  error.folder_missing = folder_missing;
  emit SignalFailed(seq, error);
}

auto EMailImapWorker::ListedFolder(const QString& path)
    -> std::optional<EMailFolderInfo> {
  // Asked now, not taken from an earlier listing: what a deletion relies on
  // is what the server says at the moment it is asked.
  impl_->folder_cache = ListAllFolders(impl_->store);
  for (const auto& info : impl_->folder_cache) {
    if (info.path == path) return info;
  }
  return std::nullopt;
}

void EMailImapWorker::DeleteMessages(quint64 seq, const QString& folder,
                                     const QList<quint64>& uids,
                                     quint32 uid_validity) {
  const CancelScope cancel_scope(token_, seq, impl_->timeouts);
  if (cancel_scope.Cancelled()) {
    fail(seq, MailCancelledError());
    return;
  }
  if (EMailUidSetText(uids).empty()) {
    emit SignalDeleted(seq, folder, {});
    return;
  }
  QList<quint64> deleted;
  // Without the folder's identity a UID may name another message now.
  if (uid_validity == 0) {
    refuse(seq, tr("The server did not say which version of the folder "
                   "these messages were listed from."));
    return;
  }
  try {
    const auto connection = StoreConnection(impl_->store);
    if (!connection) {
      fail(seq, MailInternalError("no connection"));
      return;
    }
    if (!connection->hasCapability("UIDPLUS")) {
      refuse(seq, tr("This server cannot delete single messages."),
             tr("Without UIDPLUS, a message could only be deleted together "
                "with every other message marked for deletion."));
      return;
    }
    const auto listed = ListedFolder(folder);
    if (!listed || !listed->is_trash) {
      refuse(seq, tr("Messages are deleted for good only from the Trash."));
      return;
    }

    // The folder written is selected on the store's connection: the cached
    // read-only one of the same path would only see the change later. A
    // large set goes in parts, each short enough for one command line.
    const bool same = WriteInFolder(
        connection, folder, uid_validity,
        [&deleted, &uids](const ImapConnection& c) {
          for (const auto& part : EMailUidSetChunks(uids)) {
            const auto part_set = EMailUidSetText(part);
            RunCommand(c,
                       "UID STORE " + part_set + " +FLAGS.SILENT (\\Deleted)");
            try {
              // These messages and no others: a plain EXPUNGE, or a CLOSE,
              // would also remove whatever another client had marked
              // \Deleted.
              RunCommand(c, "UID EXPUNGE " + part_set);
            } catch (...) {
              // Left marked, another client's EXPUNGE would remove what the
              // user is told is still there.
              try {
                RunCommand(
                    c, "UID STORE " + part_set + " -FLAGS.SILENT (\\Deleted)");
              } catch (...) {
              }
              throw;
            }
            deleted.append(part);
          }
        });
    emit SignalDeleted(seq, folder, same ? deleted : QList<quint64>{});
  } catch (const vmime::exception& e) {
    fail_deleting(seq, folder, deleted, classify(e, MailStage::kFOLDER));
  } catch (const std::exception& e) {
    fail_deleting(seq, folder, deleted,
                  MailInternalError(QString::fromUtf8(e.what())));
  } catch (...) {
    fail_deleting(seq, folder, deleted, MailInternalError("unknown error"));
  }
}

void EMailImapWorker::fail_deleting(quint64 seq, const QString& folder,
                                    const QList<quint64>& deleted,
                                    const MailError& error) {
  // Parts already expunged are gone whatever failed after them: said as
  // deleted, so the user is not told nothing was, and the folder is listed
  // again. Not on a link that is gone, though: connecting again lists the
  // folder, and a listing asked for now would only fail a second time.
  if (!deleted.isEmpty() && !connection_gone(error)) {
    emit SignalDeleted(seq, folder, deleted);
  }
  fail(seq, error);
}

void EMailImapWorker::ListFolderUids(quint64 seq, const QString& folder_path) {
  const CancelScope cancel_scope(token_, seq, impl_->timeouts);
  if (cancel_scope.Cancelled()) {
    fail(seq, MailCancelledError());
    return;
  }
  try {
    // On the store's own connection, freshly examined: a folder opened for
    // it would cost a login, and so would opening the folder being read
    // again afterwards; and a folder held open since earlier may answer
    // from what its connection last saw.
    const auto connection = StoreConnection(impl_->store);
    if (!connection) {
      fail(seq, MailInternalError("no connection"));
      return;
    }
    const auto validity = UidValidityIn(*RunCommand(
        connection, "EXAMINE " + QuotedMailbox(connection, folder_path)));
    emit SignalFolderUids(
        seq, folder_path,
        SearchedUids(*RunCommand(connection, "UID SEARCH UNDELETED")),
        validity);
  } catch (const vmime::exception& e) {
    fail(seq, classify(e, MailStage::kFOLDER));
  } catch (const std::exception& e) {
    fail(seq, MailInternalError(QString::fromUtf8(e.what())));
  } catch (...) {
    fail(seq, MailInternalError("unknown error"));
  }
}

// ------------------------------------------------------------------ folders

void EMailImapWorker::CreateFolder(quint64 seq, const QString& parent,
                                   const QString& name) {
  const CancelScope cancel_scope(token_, seq, impl_->timeouts);
  if (cancel_scope.Cancelled()) {
    fail(seq, MailCancelledError());
    return;
  }
  try {
    const auto connection = StoreConnection(impl_->store);
    if (!connection) {
      fail(seq, MailInternalError("no connection"));
      return;
    }
    const auto separator = QChar::fromLatin1(connection->hierarchySeparator());
    if (const auto problem = EMailFolderNameProblem(name, separator);
        !problem.isEmpty()) {
      refuse(seq, tr("No folder was created."), problem);
      return;
    }
    const auto path =
        EMailFolderPathJoin(EMailFolderPathSplit(parent) << name.trimmed());
    if (ListedFolder(path)) {
      refuse(seq, tr("No folder was created."),
             tr("A folder with this name is already there."));
      return;
    }
    RunCommand(connection, "CREATE " + QuotedMailbox(connection, path));
    impl_->folder_cache.clear();
    emit SignalFolderCreated(seq, path);
  } catch (const vmime::exception& e) {
    fail(seq, classify(e, MailStage::kFOLDER));
  } catch (const std::exception& e) {
    fail(seq, MailInternalError(QString::fromUtf8(e.what())));
  } catch (...) {
    fail(seq, MailInternalError("unknown error"));
  }
}

void EMailImapWorker::RenameFolder(quint64 seq, const QString& path,
                                   const QString& name) {
  const CancelScope cancel_scope(token_, seq, impl_->timeouts);
  if (cancel_scope.Cancelled()) {
    fail(seq, MailCancelledError());
    return;
  }
  try {
    const auto connection = StoreConnection(impl_->store);
    if (!connection) {
      fail(seq, MailInternalError("no connection"));
      return;
    }
    const auto separator = QChar::fromLatin1(connection->hierarchySeparator());
    if (const auto problem = EMailFolderNameProblem(name, separator);
        !problem.isEmpty()) {
      refuse(seq, tr("The folder was not renamed."), problem);
      return;
    }
    const auto listed = ListedFolder(path);
    if (!listed) {
      refuse(seq, tr("The folder was not renamed."),
             tr("The server no longer lists this folder."), true);
      return;
    }
    if (const auto locked = EMailFolderLockedReason(*listed);
        !locked.isEmpty()) {
      refuse(seq, tr("The folder was not renamed."), locked);
      return;
    }
    // The same parent, whose names may hold an escaped "/" or "%".
    auto names = EMailFolderPathSplit(path);
    if (!names.isEmpty()) names.removeLast();
    const auto target = EMailFolderPathJoin(names << name.trimmed());
    if (target == path) {
      emit SignalFolderRenamed(seq, path, path);
      return;
    }
    if (ListedFolder(target)) {
      refuse(seq, tr("The folder was not renamed."),
             tr("A folder with this name is already there."));
      return;
    }
    // The read-only handle names the old path; it is let go of first.
    forget_folder();
    RunCommand(connection, "RENAME " + QuotedMailbox(connection, path) + " " +
                               QuotedMailbox(connection, target));
    impl_->folder_cache.clear();
    emit SignalFolderRenamed(seq, path, target);
  } catch (const vmime::exception& e) {
    fail(seq, classify(e, MailStage::kFOLDER));
  } catch (const std::exception& e) {
    fail(seq, MailInternalError(QString::fromUtf8(e.what())));
  } catch (...) {
    fail(seq, MailInternalError("unknown error"));
  }
}

void EMailImapWorker::DeleteFolder(quint64 seq, const QString& path) {
  const CancelScope cancel_scope(token_, seq, impl_->timeouts);
  if (cancel_scope.Cancelled()) {
    fail(seq, MailCancelledError());
    return;
  }
  try {
    const auto connection = StoreConnection(impl_->store);
    if (!connection) {
      fail(seq, MailInternalError("no connection"));
      return;
    }
    const auto listed = ListedFolder(path);
    if (!listed) {
      refuse(seq, tr("The folder was not deleted."),
             tr("The server no longer lists this folder."), true);
      return;
    }
    if (const auto locked = EMailFolderLockedReason(*listed);
        !locked.isEmpty()) {
      refuse(seq, tr("The folder was not deleted."), locked);
      return;
    }
    const auto inside = path + u'/';
    for (const auto& info : impl_->folder_cache) {
      if (info.path.startsWith(inside)) {
        refuse(seq, tr("The folder was not deleted."),
               tr("It holds other folders. Delete or move those first."));
        return;
      }
    }

    // Not selected anywhere while it is counted and deleted: STATUS on a
    // selected folder may answer from what that connection last saw, and
    // some servers refuse to delete a selected folder.
    forget_folder();
    RunCommand(connection, "EXAMINE \"INBOX\"");
    auto folder = impl_->store->getFolder(VmimeFolderPath(path));
    const auto status = folder->getStatus();
    folder.reset();
    if (!status) {
      refuse(seq, tr("The folder was not deleted."),
             tr("The server did not say whether the folder is empty."));
      return;
    }
    // A plain variable: lupdate drops every string of a file whose %n count
    // is a call.
    const int held = static_cast<int>(status->getMessageCount());
    if (held != 0) {
      refuse(seq, tr("The folder was not deleted."),
             tr("It still holds %Ln message(s). Move them to the Trash "
                "first.",
                nullptr, held));
      return;
    }

    RunCommand(connection, "DELETE " + QuotedMailbox(connection, path));
    impl_->folder_cache.clear();
    emit SignalFolderDeleted(seq, path);
  } catch (const vmime::exception& e) {
    fail(seq, classify(e, MailStage::kFOLDER));
  } catch (const std::exception& e) {
    fail(seq, MailInternalError(QString::fromUtf8(e.what())));
  } catch (...) {
    fail(seq, MailInternalError("unknown error"));
  }
}
