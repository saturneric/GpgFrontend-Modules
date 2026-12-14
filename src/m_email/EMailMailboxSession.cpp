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

#include "EMailMailboxSession.h"

#include <QCoreApplication>
#include <QPointer>
#include <QThread>
#include <QThreadPool>
#include <QTimer>
#include <algorithm>

#include "EMailHelper.h"
#include "GFModule.h"

using namespace Qt::StringLiterals;

void EMailSortFolders(QList<EMailFolderInfo>& folders) {
  const auto rank = [](const EMailFolderInfo& folder) {
    if (folder.is_inbox) return 0;
    if (folder.is_drafts) return 1;
    if (folder.is_sent) return 2;
    if (folder.is_archive) return 3;
    if (folder.is_trash) return 4;
    return 5;
  };
  std::stable_sort(folders.begin(), folders.end(),
                   [&rank](const EMailFolderInfo& a, const EMailFolderInfo& b) {
                     const auto ra = rank(a);
                     const auto rb = rank(b);
                     if (ra != rb) return ra < rb;
                     return a.path.compare(b.path, Qt::CaseInsensitive) < 0;
                   });
}

namespace {

/// The row's own copy of @p flag: \Seen, else \Flagged, the two the
/// Mailbox writes.
auto FlagOf(EMailMessageSummary& row, EMailFlag flag) -> bool& {
  return flag == EMailFlag::kSEEN ? row.seen : row.flagged;
}

auto FlagOf(const EMailMessageSummary& row, EMailFlag flag) -> bool {
  return flag == EMailFlag::kSEEN ? row.seen : row.flagged;
}

}  // namespace

EMailMailboxSession::EMailMailboxSession(QObject* parent)
    : QObject(parent), save_timer_(new QTimer(this)) {
  // Changes come in bursts (a page, its counts, its verdicts); one write
  // follows them. The host puts it on disk later still.
  constexpr int kSaveDelayMs = 1000;
  save_timer_->setSingleShot(true);
  save_timer_->setInterval(kSaveDelayMs);
  connect(save_timer_, &QTimer::timeout, this, [this]() {
    if (!account_id_.isEmpty()) cache().Save();
  });
}

EMailMailboxSession::~EMailMailboxSession() {
  if (!account_id_.isEmpty()) {
    remember_folder();
    cache().Save();
  }
  stop_worker();
}

void EMailMailboxSession::start_worker() {
  if (thread_ != nullptr) return;
  thread_ = new QThread(this);
  worker_ = new EMailImapWorker;

  // Moved before anything is asked of it, so every vmime object it creates is
  // born on the worker's thread; an IMAP connection is strictly sequential,
  // which one worker on one queued event loop gives for free.
  worker_->moveToThread(thread_);
  connect(thread_, &QThread::finished, worker_, &QObject::deleteLater);

  // This session is the context of every connection, so an answer that
  // arrives after it is gone is dropped by Qt.
  connect(worker_, &EMailImapWorker::SignalConnected, this,
          &EMailMailboxSession::handle_connected);
  connect(worker_, &EMailImapWorker::SignalFolders, this,
          &EMailMailboxSession::handle_folders);
  connect(worker_, &EMailImapWorker::SignalFolderStatus, this,
          &EMailMailboxSession::handle_status);
  connect(worker_, &EMailImapWorker::SignalMessages, this,
          &EMailMailboxSession::handle_messages);
  connect(worker_, &EMailImapWorker::SignalMessageFetched, this,
          &EMailMailboxSession::handle_fetched);
  connect(worker_, &EMailImapWorker::SignalFetchProgress, this,
          &EMailMailboxSession::handle_fetch_progress);
  connect(worker_, &EMailImapWorker::SignalFlagsSet, this,
          &EMailMailboxSession::handle_flags_set);
  connect(worker_, &EMailImapWorker::SignalMoved, this,
          &EMailMailboxSession::handle_moved);
  connect(worker_, &EMailImapWorker::SignalDeleted, this,
          &EMailMailboxSession::handle_deleted);
  connect(worker_, &EMailImapWorker::SignalFolderUids, this,
          &EMailMailboxSession::handle_folder_uids);
  connect(worker_, &EMailImapWorker::SignalFolderCreated, this,
          [this](quint64 seq, const QString& path) {
            finish_folder_edit(
                seq, tr("Created the folder %1.").arg(FolderPathName(path)),
                {});
          });
  connect(worker_, &EMailImapWorker::SignalFolderRenamed, this,
          [this](quint64 seq, const QString& from, const QString& to) {
            if (seq != folder_seq_) return;
            // The page kept of it, and of every folder inside it, names a
            // path that is gone.
            const auto inside = from + u'/';
            auto& kept = cache();
            for (const auto& folder : folders_) {
              if (folder.path == from || folder.path.startsWith(inside)) {
                forget_page(folder.path);
                // How far it was read goes with it: a renamed folder keeps
                // its UIDs, and its mail is no newer for the new name.
                const auto mark = kept.VisitMark(folder.path);
                kept.PutVisitMark(folder.path, {});
                kept.PutVisitMark(to + folder.path.mid(from.size()), mark);
              }
            }
            QString open;
            if (folder_ == from) {
              open = to;
            } else if (folder_.startsWith(inside)) {
              open = to + folder_.mid(from.size());
            }
            emit SignalFolderRenamed(from, to);
            finish_folder_edit(
                seq,
                tr("Renamed %1 to %2.")
                    .arg(FolderPathName(from), FolderPathName(to)),
                open);
          });
  connect(worker_, &EMailImapWorker::SignalFolderDeleted, this,
          [this](quint64 seq, const QString& path) {
            if (seq != folder_seq_) return;
            const auto name = FolderPathName(path);
            forget_page(path);
            unseen_.remove(path);
            // A folder made again under this name is new: none of it read.
            cache().PutVisitMark(path, {});
            finish_folder_edit(seq, tr("Deleted the folder %1.").arg(name), {});
          });
  connect(worker_, &EMailImapWorker::SignalFailed, this,
          &EMailMailboxSession::handle_failed);
  connect(worker_, &EMailImapWorker::SignalPartFetched, this,
          &EMailMailboxSession::handle_part);

  thread_->start();
}

void EMailMailboxSession::stop_worker() {
  if (thread_ == nullptr) return;
  if (worker_ != nullptr) {
    // Unblocks the socket call the worker sits in; queued requests are
    // unwanted too. The token stays cancelled, so this worker is done.
    worker_->Token()->CancelAll();
    QMetaObject::invokeMethod(worker_, "Disconnect", Qt::QueuedConnection);
  }
  StopMailWorkerThread(thread_, "mailbox IMAP worker thread");
  thread_ = nullptr;
  worker_ = nullptr;
}

void EMailMailboxSession::Open(const MailAccountConfig& account,
                               EMailSecretPtr password, const QString& folder) {
  Close();
  start_worker();
  account_id_ = account.id;
  wanted_folder_ = folder;
  seed_from_cache();

  const auto seq = begin_listing(tr("Connecting..."));
  QMetaObject::invokeMethod(
      worker_, "Connect", Qt::QueuedConnection, Q_ARG(quint64, seq),
      Q_ARG(MailAccountConfig, account), Q_ARG(EMailSecretPtr, password));
}

void EMailMailboxSession::Reconnect(const MailAccountConfig& account,
                                    EMailSecretPtr password) {
  // Another account, or search hits that came over the old link, are opened
  // afresh.
  if (account.id != account_id_ || folders_.isEmpty() || searching_ ||
      all_folders_) {
    Open(account, std::move(password), folder_);
    return;
  }
  // The same account once its link was lost: what is on screen stays until
  // the server answers, or a slow server shows an empty mailbox for as long
  // as it takes to connect.
  forget_requests();
  start_worker();
  wanted_folder_ = folder_;
  const auto seq = begin_listing(tr("Connecting again..."));
  QMetaObject::invokeMethod(
      worker_, "Connect", Qt::QueuedConnection, Q_ARG(quint64, seq),
      Q_ARG(MailAccountConfig, account), Q_ARG(EMailSecretPtr, password));
}

void EMailMailboxSession::forget_requests() {
  // A fresh worker for the next account: the old one's token is spent, and
  // nothing it still has queued may answer for the new account.
  stop_worker();

  const bool was_busy = listing_seq_ != 0;
  listing_seq_ = 0;
  listing_quiet_ = false;
  fetch_seq_ = 0;
  fetch_uid_ = 0;
  poll_seq_ = 0;
  flag_writes_.clear();
  move_seq_ = 0;
  move_deletes_ = false;
  empty_seq_ = 0;
  empty_folder_.clear();
  empty_uids_.clear();
  empty_validity_ = 0;
  folder_seq_ = 0;
  check_seq_ = 0;
  check_uid_ = 0;
  check_key_.clear();
  ++check_generation_;
  checks_.clear();
  forced_.clear();
  adopted_.clear();
  count_queue_.clear();
  counted_.clear();
  polls_since_count_ = 0;
  count_seq_ = 0;
  all_folders_ = false;
  all_queue_.clear();
  all_folder_.clear();
  all_hits_.clear();
  link_lost_ = false;
  link_up_ = false;
  if (was_busy) emit SignalBusy(false, {});
}

void EMailMailboxSession::Close() {
  // What is on screen is what the next visit starts from.
  if (!account_id_.isEmpty()) {
    remember_folder();
    cache().Save();
  }
  save_timer_->stop();
  forget_requests();

  const bool had_rows = !rows_.isEmpty() || !folders_.isEmpty();
  unseen_.clear();
  places_.clear();
  account_id_.clear();
  wanted_folder_.clear();
  folders_.clear();
  folder_.clear();
  set_rows({});
  page_starts_ = {0};
  page_index_ = 0;
  remaining_ = 0;
  searching_ = false;
  capped_ = false;
  provisional_ = false;
  validators_ = {};
  page_from_disk_ = false;
  start_folder_.clear();

  if (had_rows) {
    emit SignalFoldersChanged();
    emit SignalRowsChanged();
  }
}

void EMailMailboxSession::Discard() {
  // Without an account, Close() keeps nothing.
  account_id_.clear();
  Close();
}

auto EMailMailboxSession::Row(quint64 uid) const -> const EMailMessageSummary* {
  const auto it = row_index_.constFind(uid);
  return it == row_index_.constEnd() ? nullptr : &rows_.at(it.value());
}

void EMailMailboxSession::set_rows(QList<EMailMessageSummary> rows) {
  rows_ = std::move(rows);
  row_index_.clear();
  row_index_.reserve(rows_.size());
  for (int i = 0; i < rows_.size(); ++i) row_index_.insert(rows_.at(i).uid, i);
}

void EMailMailboxSession::cancel_superseded(quint64 seq) {
  if (worker_ == nullptr || seq == 0) return;
  // The token cancels every request up to a number: only when nothing asked
  // before @p seq is still waiting may it go, or a flag write, a count or a
  // check would go with it.
  const auto older = [seq](quint64 other) {
    return other != 0 && other != seq && other < seq;
  };
  if (older(listing_seq_) || older(fetch_seq_) || older(poll_seq_) ||
      older(count_seq_) || older(check_seq_) || older(move_seq_) ||
      older(empty_seq_) || older(folder_seq_)) {
    return;
  }
  for (auto it = flag_writes_.constBegin(); it != flag_writes_.constEnd();
       ++it) {
    if (older(it.key())) return;
  }
  worker_->Token()->Cancel(seq);
}

auto EMailMailboxSession::begin_listing(const QString& what, bool quiet)
    -> quint64 {
  if (!quiet) yield_check();
  // A listing still on the wire answers a question no longer asked.
  cancel_superseded(listing_seq_);
  listing_seq_ = next_seq();
  listing_quiet_ = quiet;
  if (!quiet) emit SignalBusy(true, what);
  return listing_seq_;
}

void EMailMailboxSession::end_listing() {
  const bool quiet = listing_quiet_;
  listing_seq_ = 0;
  listing_quiet_ = false;
  if (!quiet) emit SignalBusy(false, {});
}

void EMailMailboxSession::CancelListing() {
  if (worker_ == nullptr || listing_seq_ == 0) return;
  const auto seq = listing_seq_;
  // The worker stops only when that takes nothing older with it; either way
  // the answer is no longer wanted, and the listing ends here and now.
  cancel_superseded(seq);
  handle_failed(seq, MailCancelledError());
}

void EMailMailboxSession::remember_folder() {
  // Only a page the server vouched for, and never a search: a provisional
  // page filed again would outlive the refresh that was to correct it.
  if (account_id_.isEmpty() || folder_.isEmpty() || searching_ ||
      provisional_ || rows_.isEmpty() || !validators_.known) {
    return;
  }
  EMailCachedPage page;
  page.rows = rows_;
  page.page_starts = page_starts_;
  page.page_index = page_index_;
  page.remaining = remaining_;
  page.validators = validators_;
  cache().PutPage(folder_, std::move(page), folder_ == start_folder_);
  save_cache_later();
}

void EMailMailboxSession::forget_page(const QString& folder) {
  if (account_id_.isEmpty()) return;
  cache().DropPage(folder);
  save_cache_later();
}

void EMailMailboxSession::save_cache_later() {
  if (!account_id_.isEmpty()) save_timer_->start();
}

void EMailMailboxSession::show_cached_page(const EMailCachedPage& page) {
  auto rows = page.rows;
  for (auto& row : rows) row.folder = folder_;
  set_rows(std::move(rows));
  page_starts_ =
      page.page_starts.isEmpty() ? QList<quint64>{0} : page.page_starts;
  page_index_ = page.page_index;
  remaining_ = page.remaining;
  validators_ = page.validators;
  provisional_ = true;
  page_from_disk_ = page.from_disk;
  adopt_cached_answers();
}

void EMailMailboxSession::seed_from_cache() {
  auto folders = cache().Folders();
  if (folders.isEmpty()) return;
  EMailSortFolders(folders);
  folders_ = folders;
  unseen_ = cache().Unseen();
  // The folder the server's list will open, as handle_folders() chooses it.
  start_folder_ = folders_.front().path;
  QString start = start_folder_;
  for (const auto& folder : folders_) {
    if (folder.path == wanted_folder_) start = folder.path;
  }
  emit SignalFoldersChanged();

  const auto page = cache().Page(start);
  if (!page) return;
  folder_ = start;
  show_cached_page(*page);
  emit SignalRowsChanged();
}

void EMailMailboxSession::adopt_cached_answers() {
  if (account_id_.isEmpty()) return;
  auto& kept = cache();
  for (const auto& row : rows_) {
    const auto key = check_key(row.uid);
    const bool adopted = adopted_.contains(key);
    // Found here, in this session, about this very message: it stands.
    if (checks_.contains(key) && !adopted) continue;
    // Taken from the cache for rows the server has now listed anew: asked
    // again, as the row may no longer be the message it was found for.
    if (auto answer = kept.Answer(key, row)) {
      checks_.insert(key, *answer);
      adopted_.insert(key);
    } else if (adopted) {
      checks_.remove(key);
      adopted_.remove(key);
    }
  }
  // A verdict found again is marked as used.
  if (kept.Dirty()) save_cache_later();
}

auto EMailMailboxSession::note_unseen(const QString& folder, int unseen)
    -> bool {
  if (unseen_.value(folder, -1) == unseen) return false;
  unseen_.insert(folder, unseen);
  if (!account_id_.isEmpty()) {
    cache().PutUnseen(folder, unseen);
    save_cache_later();
  }
  return true;
}

void EMailMailboxSession::ForgetCache() {
  if (account_id_.isEmpty()) return;
  EMailMailboxCache::ForgetAccount(account_id_);
  // What the server listed in this run is not old: the next run starts from
  // it, and from the page the reload below lists.
  if (link_up_) {
    cache().PutFolders(folders_);
    for (auto it = unseen_.cbegin(); it != unseen_.cend(); ++it) {
      cache().PutUnseen(it.key(), it.value());
    }
    save_cache_later();
  }

  // A start over: what this run found out is asked again, and a check still
  // running is not kept when it ends.
  ++check_generation_;
  if (check_seq_ != 0 && check_stage_ == CheckStage::kMESSAGE) {
    cancel_superseded(check_seq_);
  }
  check_seq_ = 0;
  check_uid_ = 0;
  check_key_.clear();
  checks_.clear();
  forced_.clear();
  adopted_.clear();
  for (const auto& row : rows_) emit SignalRowChecked(row.uid, {});
  Reload();
}

void EMailMailboxSession::SelectFolder(const QString& path) {
  if (worker_ == nullptr || path.isEmpty()) return;
  if (path == folder_ && !searching_) return;

  remember_folder();
  leave_all_folders();
  const bool other_folder = path != folder_;
  folder_ = path;
  searching_ = false;
  capped_ = false;
  const auto cached = cache().Page(path);

  // Still connecting: what the cache holds is shown, and the folder is the
  // one opened once the server has listed its folders. A request now would
  // take the place of the connection's own listing.
  if (!link_up_) {
    wanted_folder_ = path;
    if (cached) {
      show_cached_page(*cached);
    } else {
      set_rows({});
      remaining_ = 0;
      validators_ = {};
      provisional_ = false;
      page_from_disk_ = false;
    }
    emit SignalRowsChanged();
    return;
  }

  // The folder's last page, shown at once and drawn as provisional, then one
  // STATUS to ask whether it still holds.
  if (cached) {
    show_cached_page(*cached);
    emit SignalRowsChanged();

    const auto seq = begin_listing(tr("Checking for new messages..."));
    QMetaObject::invokeMethod(worker_, "FolderStatus", Qt::QueuedConnection,
                              Q_ARG(quint64, seq), Q_ARG(QString, folder_));
    return;
  }

  // Another folder's rows would be taken for this one's: an id names a
  // message by its place, and the place is now this folder.
  if (other_folder) {
    set_rows({});
    remaining_ = 0;
    validators_ = {};
    provisional_ = false;
    page_from_disk_ = false;
    emit SignalRowsChanged();
  }
  request_page(true);
}

void EMailMailboxSession::Search(const QString& text, bool all_folders) {
  // Not while connecting: it would take the place of the connection's own
  // listing.
  if (worker_ == nullptr || folder_.isEmpty() || !link_up_) return;
  const auto query = EMailSearchQuery::Parse(text);
  if (query.IsEmpty()) {
    if (searching_) Reload();
    return;
  }

  if (!searching_) remember_folder();
  searching_ = true;
  capped_ = false;
  provisional_ = false;
  all_folders_ = false;
  places_.clear();
  all_queue_.clear();
  all_folder_.clear();
  set_rows({});
  emit SignalRowsChanged();

  if (all_folders) {
    // One folder after another, as one listing; the rows are shown together
    // when the last has answered.
    all_folders_ = true;
    all_query_ = query;
    all_hits_.clear();
    all_validity_.clear();
    all_failed_ = 0;
    all_capped_ = false;
    all_error_ = {};
    for (const auto& folder : folders_) {
      if (all_queue_.size() >= kMailSearchMaxFolders) {
        all_capped_ = true;
        break;
      }
      all_queue_.append(folder.path);
    }
    all_total_ = static_cast<int>(all_queue_.size());
    search_next_folder();
    return;
  }

  const auto seq = begin_listing(tr("Searching..."));
  QMetaObject::invokeMethod(worker_, "SearchMessages", Qt::QueuedConnection,
                            Q_ARG(quint64, seq), Q_ARG(QString, folder_),
                            Q_ARG(EMailSearchQuery, query),
                            Q_ARG(int, kMailDefaultPageSize));
}

void EMailMailboxSession::search_next_folder() {
  if (all_queue_.isEmpty()) {
    finish_all_folders();
    return;
  }
  all_folder_ = all_queue_.takeFirst();
  const auto name = FolderName(all_folder_);
  const auto done = all_total_ - static_cast<int>(all_queue_.size());
  yield_check();
  // Straight on from the last folder: listing_seq_ never drops to 0 between
  // them, so nothing in the background starts in the gap.
  listing_seq_ = next_seq();
  listing_quiet_ = false;
  emit SignalBusy(
      true,
      tr("Searching %1 (%2 of %3)...").arg(name).arg(done).arg(all_total_));
  QMetaObject::invokeMethod(
      worker_, "SearchMessages", Qt::QueuedConnection,
      Q_ARG(quint64, listing_seq_), Q_ARG(QString, all_folder_),
      Q_ARG(EMailSearchQuery, all_query_), Q_ARG(int, kMailDefaultPageSize));
}

void EMailMailboxSession::finish_all_folders() {
  // Newest first across every folder, then cut to what is shown.
  std::stable_sort(
      all_hits_.begin(), all_hits_.end(),
      [](const EMailMessageSummary& a, const EMailMessageSummary& b) {
        return a.date > b.date;
      });
  if (all_hits_.size() > kMailSearchAllFoldersMax) {
    all_hits_.resize(kMailSearchAllFoldersMax);
    all_capped_ = true;
  }

  places_.clear();
  QList<EMailMessageSummary> rows;
  rows.reserve(all_hits_.size());
  quint64 id = 0;
  for (auto row : all_hits_) {
    places_.insert(++id,
                   {row.folder, row.uid, all_validity_.value(row.folder)});
    row.uid = id;
    rows.append(row);
  }
  set_rows(std::move(rows));
  capped_ = all_capped_;
  all_hits_.clear();
  all_folder_.clear();
  const bool all_failed = all_total_ > 0 && all_failed_ == all_total_;
  adopt_cached_answers();

  end_listing();
  emit SignalRowsChanged();
  // Every folder refused: that is the answer, not "nothing found".
  if (all_failed) emit SignalFailed(all_error_);
  pump_checks();
}

void EMailMailboxSession::leave_all_folders() {
  if (!all_folders_) return;
  all_folders_ = false;
  places_.clear();
  all_queue_.clear();
  all_folder_.clear();
  all_hits_.clear();
  // The session's ids name nothing in a folder's listing.
  set_rows({});
  emit SignalRowsChanged();
}

auto EMailMailboxSession::place_of(quint64 uid) const -> Place {
  if (all_folders_) return places_.value(uid);
  return {folder_, uid, validators_.uid_validity};
}

auto EMailMailboxSession::RefOf(quint64 uid) const -> EMailMailboxRef {
  const auto place = place_of(uid);
  return {account_id_, place.folder, place.uid, place.uid_validity};
}

void EMailMailboxSession::NextPage() {
  if (!link_up_ || searching_ || rows_.isEmpty() || remaining_ <= 0) return;
  // The paging cursor, not the identity: the position of this page's oldest
  // row as it was listed. See EMailMessageSummary::seq.
  const auto next_start = rows_.last().seq;
  ++page_index_;
  if (page_starts_.size() <= page_index_) {
    page_starts_.append(next_start);
  } else {
    page_starts_[page_index_] = next_start;
  }
  request_page(false);
}

void EMailMailboxSession::PreviousPage() {
  if (!link_up_ || searching_ || page_index_ <= 0) return;
  --page_index_;
  request_page(false);
}

void EMailMailboxSession::Reload() {
  // While connecting, the connection lists the folder anyway.
  if (worker_ == nullptr || !link_up_) return;
  leave_all_folders();
  searching_ = false;
  capped_ = false;
  request_page(true);
}

void EMailMailboxSession::request_page(bool reset, bool quiet) {
  if (folder_.isEmpty() || worker_ == nullptr) return;

  if (reset) {
    // The rows stay on screen until the new page lands, so the list does not
    // blink empty on every reload.
    page_starts_ = {0};
    page_index_ = 0;
  }
  const auto start =
      page_index_ < page_starts_.size() ? page_starts_.at(page_index_) : 0;

  const auto seq = begin_listing(tr("Loading messages..."), quiet);
  QMetaObject::invokeMethod(
      worker_, "ListMessages", Qt::QueuedConnection, Q_ARG(quint64, seq),
      Q_ARG(QString, folder_), Q_ARG(quint64, start),
      Q_ARG(int, kMailDefaultPageSize),
      // One page is held at a time, so the session cap is never approached.
      Q_ARG(int, 0));
}

void EMailMailboxSession::CheckForNew() {
  if (worker_ == nullptr || link_lost_ || folder_.isEmpty() || listing_seq_ != 0 ||
      poll_seq_ != 0) {
    return;
  }
  poll_seq_ = next_seq();
  QMetaObject::invokeMethod(worker_, "FolderStatus", Qt::QueuedConnection,
                            Q_ARG(quint64, poll_seq_), Q_ARG(QString, folder_));

  // The others, now and then, one STATUS at a time while nothing else is
  // asked (pump_checks), so the counts beside the folders stay true.
  constexpr int kPollsPerRecount = 5;
  if (++polls_since_count_ < kPollsPerRecount) return;
  polls_since_count_ = 0;
  for (const auto& folder : counted_) {
    if (folder != folder_ && !count_queue_.contains(folder)) {
      count_queue_.append(folder);
    }
  }
}

void EMailMailboxSession::MarkFolderRead(const QString& folder) {
  if (worker_ == nullptr || folder.isEmpty()) return;

  // What is listed of it reads as read at once; these rows are the ones put
  // back should the server refuse.
  QList<quint64> listed;
  for (const auto& row : rows_) {
    if (row.seen) continue;
    const auto place = place_of(row.uid);
    if (place.folder == folder) listed.append(place.uid);
  }
  apply_flags(folder, listed, EMailFlag::kSEEN, true);
  forget_page(folder);
  if (unseen_.value(folder, -1) > 0 && note_unseen(folder, 0)) {
    emit SignalFolderCountsChanged();
  }

  const quint32 validity =
      folder == folder_ && !all_folders_ ? validators_.uid_validity : 0;
  const auto seq = next_seq();
  flag_writes_.insert(seq, {folder, listed, EMailFlag::kSEEN, true, true});
  QMetaObject::invokeMethod(worker_, "MarkFolderSeen", Qt::QueuedConnection,
                            Q_ARG(quint64, seq), Q_ARG(QString, folder),
                            Q_ARG(quint32, validity));
}

auto EMailMailboxSession::take_rows(const QList<quint64>& uids)
    -> QList<quint64> {
  QList<quint64> server_uids;
  QList<EMailMessageSummary> kept;
  for (const auto& row : rows_) {
    if (uids.contains(row.uid)) {
      server_uids.append(place_of(row.uid).uid);
    } else {
      kept.append(row);
    }
  }
  if (server_uids.isEmpty()) return {};

  // The folder's count goes down with them, or the pager would place this
  // page past messages that are gone ("2-30 of 30" for the only page).
  const auto taken = static_cast<quint64>(server_uids.size());
  validators_.message_count -= std::min(taken, validators_.message_count);

  // Gone from the list at once; the page kept of the folder is out of date.
  set_rows(std::move(kept));
  forget_page(folder_);
  emit SignalRowsChanged();
  return server_uids;
}

auto EMailMailboxSession::MoveMessages(const QList<quint64>& uids,
                                       const QString& target) -> bool {
  if (worker_ == nullptr || move_seq_ != 0 || all_folders_ ||
      folder_.isEmpty() || target.isEmpty() || target == folder_ ||
      uids.isEmpty()) {
    return false;
  }

  const auto server_uids = take_rows(uids);
  if (server_uids.isEmpty()) return false;
  forget_page(target);

  move_seq_ = next_seq();
  move_from_ = folder_;
  move_deletes_ = false;
  QMetaObject::invokeMethod(
      worker_, "MoveMessages", Qt::QueuedConnection, Q_ARG(quint64, move_seq_),
      Q_ARG(QString, folder_), Q_ARG(QList<quint64>, server_uids),
      Q_ARG(QString, target), Q_ARG(quint32, validators_.uid_validity));
  return true;
}

auto EMailMailboxSession::TrashFolder() const -> QString {
  for (const auto& folder : folders_) {
    if (folder.is_trash && folder.selectable) return folder.path;
  }
  return {};
}

auto EMailMailboxSession::CanDeleteForever() const -> bool {
  // The rows must be this connection's, of the Trash, under a UIDVALIDITY
  // the server gave: the worker refuses anything else, and the action is
  // not offered for it.
  return worker_ != nullptr && Connected() && !all_folders_ && !searching_ &&
         !provisional_ && !folder_.isEmpty() && folder_ == TrashFolder() &&
         validators_.uid_validity != 0;
}

auto EMailMailboxSession::DeleteMessages(const QList<quint64>& uids) -> bool {
  if (!CanDeleteForever() || move_seq_ != 0 || uids.isEmpty()) return false;

  const auto validity = validators_.uid_validity;
  const auto server_uids = take_rows(uids);
  if (server_uids.isEmpty()) return false;

  move_seq_ = next_seq();
  move_from_ = folder_;
  move_deletes_ = true;
  QMetaObject::invokeMethod(worker_, "DeleteMessages", Qt::QueuedConnection,
                            Q_ARG(quint64, move_seq_), Q_ARG(QString, folder_),
                            Q_ARG(QList<quint64>, server_uids),
                            Q_ARG(quint32, validity));
  return true;
}

auto EMailMailboxSession::CountTrashForEmptying() -> bool {
  const auto trash = TrashFolder();
  if (worker_ == nullptr || !Connected() || trash.isEmpty() || move_seq_ != 0 ||
      empty_seq_ != 0) {
    return false;
  }
  CancelEmpty();
  empty_seq_ = next_seq();
  empty_folder_ = trash;
  QMetaObject::invokeMethod(worker_, "ListFolderUids", Qt::QueuedConnection,
                            Q_ARG(quint64, empty_seq_), Q_ARG(QString, trash));
  return true;
}

void EMailMailboxSession::handle_folder_uids(quint64 seq, const QString& folder,
                                             const QList<quint64>& uids,
                                             quint32 uid_validity) {
  if (seq != empty_seq_) return;
  empty_seq_ = 0;
  empty_folder_ = folder;
  empty_uids_ = uids;
  empty_validity_ = uid_validity;
  emit SignalReadyToEmpty(folder, static_cast<int>(uids.size()));
  pump_checks();
}

auto EMailMailboxSession::EmptyCounted() -> bool {
  // Exactly what was counted and shown, under the UIDVALIDITY it was
  // counted under; what arrived since stays.
  if (worker_ == nullptr || !Connected() || move_seq_ != 0 || empty_seq_ != 0 ||
      empty_folder_.isEmpty() || empty_uids_.isEmpty() ||
      empty_validity_ == 0 || empty_folder_ != TrashFolder()) {
    CancelEmpty();
    return false;
  }
  const auto folder = empty_folder_;
  const auto uids = empty_uids_;
  const auto validity = empty_validity_;
  CancelEmpty();

  if (folder == folder_ && !all_folders_ && !searching_ &&
      validity == validators_.uid_validity) {
    // The rows on screen are UIDs of this folder.
    take_rows(uids);
  } else {
    forget_page(folder);
  }

  move_seq_ = next_seq();
  move_from_ = folder;
  move_deletes_ = true;
  QMetaObject::invokeMethod(worker_, "DeleteMessages", Qt::QueuedConnection,
                            Q_ARG(quint64, move_seq_), Q_ARG(QString, folder),
                            Q_ARG(QList<quint64>, uids),
                            Q_ARG(quint32, validity));
  return true;
}

void EMailMailboxSession::CancelEmpty() {
  empty_folder_.clear();
  empty_uids_.clear();
  empty_validity_ = 0;
}

void EMailMailboxSession::handle_deleted(quint64 seq, const QString& folder,
                                         const QList<quint64>& uids) {
  if (seq != move_seq_) return;
  move_seq_ = 0;
  move_deletes_ = false;
  RecountFolder(folder);
  // The folder had been re-created: nothing was deleted, and the rows taken
  // off the list are still there. Or the page shown lost rows the folder
  // has more of, emptying above all, which also deletes what the page did
  // not show: listed again, the page is whole, and shows what arrived since.
  const bool page_short =
      validators_.message_count > static_cast<quint64>(rows_.size());
  if (folder == folder_ && !link_lost_ && (uids.isEmpty() || page_short)) {
    Reload();
  }
  emit SignalDeleted(static_cast<int>(uids.size()), folder);
  pump_checks();
}

auto EMailMailboxSession::CanEditFolders() const -> bool {
  return worker_ != nullptr && Connected() && folder_seq_ == 0;
}

auto EMailMailboxSession::CreateFolder(const QString& parent,
                                       const QString& name) -> bool {
  if (!CanEditFolders()) return false;
  folder_seq_ = next_seq();
  QMetaObject::invokeMethod(worker_, "CreateFolder", Qt::QueuedConnection,
                            Q_ARG(quint64, folder_seq_), Q_ARG(QString, parent),
                            Q_ARG(QString, name));
  return true;
}

auto EMailMailboxSession::RenameFolder(const QString& path, const QString& name)
    -> bool {
  if (!CanEditFolders() || path.isEmpty()) return false;
  folder_seq_ = next_seq();
  QMetaObject::invokeMethod(worker_, "RenameFolder", Qt::QueuedConnection,
                            Q_ARG(quint64, folder_seq_), Q_ARG(QString, path),
                            Q_ARG(QString, name));
  return true;
}

auto EMailMailboxSession::DeleteFolder(const QString& path) -> bool {
  if (!CanEditFolders() || path.isEmpty()) return false;
  folder_seq_ = next_seq();
  QMetaObject::invokeMethod(worker_, "DeleteFolder", Qt::QueuedConnection,
                            Q_ARG(quint64, folder_seq_), Q_ARG(QString, path));
  return true;
}

void EMailMailboxSession::finish_folder_edit(quint64 seq, const QString& note,
                                             const QString& open) {
  if (seq != folder_seq_) return;
  folder_seq_ = 0;
  emit SignalFolderEdited(note);
  relist_folders(open);
}

void EMailMailboxSession::relist_folders(const QString& open) {
  // handle_folders() opens @p open, or the folder shown when it is still
  // there, or the Inbox.
  leave_all_folders();
  searching_ = false;
  capped_ = false;
  wanted_folder_ = open.isEmpty() ? folder_ : open;
  const auto listing = begin_listing(tr("Loading folders..."));
  QMetaObject::invokeMethod(worker_, "ListFolders", Qt::QueuedConnection,
                            Q_ARG(quint64, listing));
}

void EMailMailboxSession::handle_moved(quint64 seq, const QString& folder,
                                       const QList<quint64>& uids,
                                       const QString& target) {
  if (seq != move_seq_) return;
  // No UIDs for a request that named some: the folder was re-created since
  // it was listed, and nothing was moved.
  if (uids.isEmpty()) {
    handle_failed(seq, MailFolderChangedError());
    return;
  }
  move_seq_ = 0;
  RecountFolder(folder);
  RecountFolder(target);
  emit SignalMoved(static_cast<int>(uids.size()), target);
  pump_checks();
}

auto EMailMailboxSession::Fetch(quint64 uid) -> quint64 {
  if (worker_ == nullptr || folder_.isEmpty()) return 0;
  yield_check();

  // The download being replaced is stopped.
  cancel_superseded(fetch_seq_);

  const auto place = place_of(uid);
  if (place.folder.isEmpty()) return 0;
  fetch_seq_ = next_seq();
  fetch_uid_ = uid;
  QMetaObject::invokeMethod(
      worker_, "FetchMessage", Qt::QueuedConnection, Q_ARG(quint64, fetch_seq_),
      Q_ARG(QString, place.folder), Q_ARG(quint64, place.uid),
      Q_ARG(quint32, place.uid_validity));
  return fetch_seq_;
}

void EMailMailboxSession::apply_flags(const QString& folder,
                                      const QList<quint64>& uids,
                                      EMailFlag flag, bool on) {
  // @p uids are the server's, in @p folder; the rows are told apart by
  // their place, which in a search of every folder is not their id.
  const QSet<quint64> wanted(uids.cbegin(), uids.cend());
  QList<quint64> changed;
  for (auto& row : rows_) {
    const auto place = place_of(row.uid);
    if (place.folder != folder || !wanted.contains(place.uid)) continue;
    auto& value = FlagOf(row, flag);
    if (value == on) continue;
    value = on;
    changed.append(row.uid);
  }
  if (!changed.isEmpty()) emit SignalRowsUpdated(changed);
}

void EMailMailboxSession::SetFlags(const QList<quint64>& uids, EMailFlag flag,
                                   bool on) {
  // The Mailbox writes these two and nothing else.
  if (worker_ == nullptr || folder_.isEmpty() ||
      (flag != EMailFlag::kSEEN && flag != EMailFlag::kFLAGGED)) {
    return;
  }

  // Only rows not already as asked: they are the ones to write, and the ones
  // to put back should the write fail. One write per folder they are in,
  // and per UIDVALIDITY they were read under: the server refuses a write
  // whose UIDs no longer name the messages they did.
  const QSet<quint64> asked(uids.cbegin(), uids.cend());
  using Target = QPair<QString, quint32>;
  QHash<Target, QList<quint64>> wanted;
  QList<Target> order;
  for (const auto& row : rows_) {
    const bool value = FlagOf(row, flag);
    if (!asked.contains(row.uid) || value == on) continue;
    const auto place = place_of(row.uid);
    if (place.folder.isEmpty()) continue;
    const Target target{place.folder, place.uid_validity};
    if (!wanted.contains(target)) order.append(target);
    wanted[target].append(place.uid);
  }

  for (const auto& target : order) {
    const auto& folder = target.first;
    const auto& server_uids = wanted.value(target);
    apply_flags(folder, server_uids, flag, on);
    // A cached page of this folder would bring the old flags back.
    forget_page(folder);

    const auto seq = next_seq();
    flag_writes_.insert(seq, {folder, server_uids, flag, on});
    QMetaObject::invokeMethod(
        worker_, "SetFlags", Qt::QueuedConnection, Q_ARG(quint64, seq),
        Q_ARG(QString, folder), Q_ARG(QList<quint64>, server_uids),
        Q_ARG(EMailFlag, flag), Q_ARG(bool, on), Q_ARG(quint32, target.second));
  }
}

auto EMailMailboxSession::PageFirst() const -> int {
  return Total() - remaining_ - static_cast<int>(rows_.size()) + 1;
}

auto EMailMailboxSession::Total() const -> int {
  const auto listed = remaining_ + static_cast<int>(rows_.size());
  // What the server counted when this page was read. Pages before it may have
  // lost messages to another client since, so counting pages would place
  // this one too far down.
  if (validators_.known &&
      validators_.message_count >= static_cast<quint64>(listed)) {
    return static_cast<int>(validators_.message_count);
  }
  return page_index_ * kMailDefaultPageSize + listed;
}

void EMailMailboxSession::handle_connected(quint64 seq) {
  if (seq != listing_seq_) return;
  link_up_ = true;
  listing_seq_ = next_seq();
  emit SignalBusy(true, tr("Loading folders..."));
  QMetaObject::invokeMethod(worker_, "ListFolders", Qt::QueuedConnection,
                            Q_ARG(quint64, listing_seq_));
}

void EMailMailboxSession::handle_folders(
    quint64 seq, const QList<EMailFolderInfo>& folders) {
  if (seq != listing_seq_) return;

  folders_.clear();
  for (const auto& folder : folders) {
    if (folder.selectable) folders_.append(folder);
  }
  EMailSortFolders(folders_);
  // Each folder's unread count, one STATUS at a time and only when nothing
  // else is asked. A very long list is counted no further than this.
  constexpr int kMaxCountedFolders = 64;
  count_queue_.clear();
  for (const auto& folder : folders_) {
    if (count_queue_.size() >= kMaxCountedFolders) break;
    count_queue_.append(folder.path);
  }
  counted_ = count_queue_;
  polls_since_count_ = 0;
  cache().PutFolders(folders_);
  save_cache_later();
  emit SignalFoldersChanged();

  if (folders_.isEmpty()) {
    // Rows the cache showed belong to no folder now.
    folder_.clear();
    set_rows({});
    provisional_ = false;
    page_from_disk_ = false;
    end_listing();
    emit SignalRowsChanged();
    return;
  }

  start_folder_ = folders_.front().path;
  QString start = start_folder_;
  for (const auto& folder : folders_) {
    if (folder.path == wanted_folder_) start = folder.path;
  }
  wanted_folder_.clear();

  listing_seq_ = 0;
  emit SignalBusy(false, {});

  // The cache's page of this folder is on screen: one STATUS says whether it
  // still holds, rather than a page of envelopes.
  if (start == folder_ && provisional_ && !rows_.isEmpty() && !searching_) {
    const auto seq = begin_listing(tr("Checking for new messages..."));
    QMetaObject::invokeMethod(worker_, "FolderStatus", Qt::QueuedConnection,
                              Q_ARG(quint64, seq), Q_ARG(QString, folder_));
    return;
  }
  if (start != folder_ && (!rows_.isEmpty() || provisional_)) {
    // Another folder's rows, from the cache: not this one's.
    set_rows({});
    remaining_ = 0;
    validators_ = {};
    provisional_ = false;
    page_from_disk_ = false;
    emit SignalRowsChanged();
  }
  folder_ = start;
  request_page(true);
}

void EMailMailboxSession::handle_status(
    quint64 seq, const QString& folder,
    const EMailFolderValidators& validators) {
  // Only an answer this session is waiting on: one posted before the account
  // was opened afresh may name a folder of another account.
  if (seq == 0 ||
      (seq != count_seq_ && seq != poll_seq_ && seq != listing_seq_)) {
    return;
  }
  if (validators.known &&
      note_unseen(folder, static_cast<int>(validators.unseen))) {
    emit SignalFolderCountsChanged();
  }
  if (seq == count_seq_) {
    count_seq_ = 0;
    pump_checks();
    return;
  }
  if (seq == poll_seq_) {
    poll_seq_ = 0;
    // Something changed. The newest page is read again without a busy
    // state; further back, or in a search, the user is not looking at it.
    if (folder == folder_ && listing_seq_ == 0 &&
        !validators.SameAs(validators_) && page_index_ == 0 && !searching_) {
      request_page(true, true);
      return;
    }
    // The checks waited for this poll.
    pump_checks();
    return;
  }

  if (seq != listing_seq_) return;
  end_listing();
  if (folder != folder_) return;

  // Anything but a positive "nothing changed" lists the page again: new
  // mail, an expunge, a changed UIDVALIDITY, or a server that would not say.
  if (!validators.SameAs(validators_)) {
    request_page(true);
    return;
  }
  // A page from an earlier run, and nothing here tells whether a flag
  // changed since (no CONDSTORE): listed again, quietly, as it stays shown.
  if (page_from_disk_ &&
      (validators.highest_mod_seq == 0 || validators_.highest_mod_seq == 0)) {
    request_page(true, true);
    return;
  }
  provisional_ = false;
  page_from_disk_ = false;
  emit SignalRowsChanged();
  pump_checks();
}

void EMailMailboxSession::handle_messages(quint64 seq,
                                          const EMailMessagePage& page) {
  if (seq != listing_seq_) return;
  if (all_folders_ && !all_folder_.isEmpty()) {
    for (auto row : page.rows) {
      row.folder = all_folder_;
      all_hits_.append(row);
    }
    if (page.validators.known) {
      all_validity_.insert(all_folder_, page.validators.uid_validity);
      count_queue_.removeAll(all_folder_);
      if (note_unseen(all_folder_, static_cast<int>(page.validators.unseen))) {
        emit SignalFolderCountsChanged();
      }
    }
    all_capped_ = all_capped_ || page.capped;
    search_next_folder();
    return;
  }
  end_listing();

  // One page replaces the last rather than accumulating, which keeps memory
  // flat however far into a large folder the user pages.
  auto rows = page.rows;
  for (auto& row : rows) row.folder = folder_;
  set_rows(std::move(rows));
  remaining_ = page.remaining;
  capped_ = searching_ && page.capped;
  provisional_ = false;
  page_from_disk_ = false;
  if (!searching_) validators_ = page.validators;
  // The listing read the folder's STATUS: its unread count is known now.
  if (page.validators.known) {
    count_queue_.removeAll(folder_);
    if (note_unseen(folder_, static_cast<int>(page.validators.unseen))) {
      emit SignalFolderCountsChanged();
    }
  }

  // A flag write still on its way was made against the old rows: the new
  // ones say what the server had before it landed.
  for (auto it = flag_writes_.constBegin(); it != flag_writes_.constEnd();
       ++it) {
    if (it->folder != folder_) continue;
    for (auto& row : rows_) {
      if (!it->uids.contains(row.uid)) continue;
      FlagOf(row, it->flag) = it->on;
    }
  }
  // Kept now, not only when the folder is left: the application may be
  // closed before that.
  remember_folder();
  adopt_cached_answers();
  emit SignalRowsChanged();
  pump_checks();
}

void EMailMailboxSession::handle_fetched(quint64 seq, const QByteArray& raw) {
  if (seq != 0 && seq == check_seq_ && check_stage_ == CheckStage::kMESSAGE) {
    check_seq_ = 0;
    check_stage_ = CheckStage::kVERIFYING;
    const auto generation = check_generation_;
    const auto key = check_key_;
    if (!checker_.verify) {
      finish_check({EMailRowCheck::State::kUNKNOWN, {}});
      return;
    }
    const QPointer<EMailMailboxSession> self(this);
    // Whatever thread the checker answers on, the answer is taken on this
    // one, and only while it is still the answer wanted.
    checker_.verify(raw, [self, generation, key](const EMailRowCheck& check) {
      QMetaObject::invokeMethod(
          QCoreApplication::instance(),
          [self, generation, key, check]() {
            if (self == nullptr || generation != self->check_generation_ ||
                key != self->check_key_) {
              return;
            }
            self->finish_check(check);
          },
          Qt::QueuedConnection);
    });
    return;
  }
  if (seq != fetch_seq_) return;
  const auto uid = fetch_uid_;
  fetch_seq_ = 0;
  fetch_uid_ = 0;
  emit SignalFetched(seq, uid, raw);
  pump_checks();
}

void EMailMailboxSession::handle_fetch_progress(quint64 seq, qint64 current,
                                                qint64 total) {
  if (seq != fetch_seq_) return;
  emit SignalFetchProgress(seq, current, total);
}

void EMailMailboxSession::handle_flags_set(quint64 seq, const QString& folder,
                                           const QList<quint64>& uids,
                                           EMailFlag flag, bool /*on*/) {
  // No UIDs for a write that named some: the folder was re-created since it
  // was listed, and nothing was written.
  if (const auto it = flag_writes_.constFind(seq);
      uids.isEmpty() && it != flag_writes_.constEnd() && !it->whole_folder &&
      !it->uids.isEmpty()) {
    handle_failed(seq, MailFolderChangedError());
    // The rows shown name the old UIDs: listed again, as the error says.
    if (folder == folder_ && !searching_ && !all_folders_) Reload();
    return;
  }
  // Already on screen since it was asked; the server has agreed.
  flag_writes_.remove(seq);
  // The folder's unread count moved with it. RecountFolder() does not pump
  // when the folder is queued already, so the checks are pumped here.
  if (flag == EMailFlag::kSEEN) RecountFolder(folder);
  pump_checks();
}

void EMailMailboxSession::handle_failed(quint64 seq, const MailError& error) {
  if (error.connection_lost && !link_lost_) {
    link_lost_ = true;
    // Said once, whatever noticed it: otherwise the account looks fine until
    // the next click. A listing the user asked for says it below; a fetch
    // says it on the card too, but the account needs reconnecting either
    // way (a server drops the link when the open folder is deleted).
    const bool answered_below = seq == listing_seq_ && !listing_quiet_;
    if (!answered_below) emit SignalFailed(error);
  }
  if (seq != 0 && seq == check_seq_) {
    check_seq_ = 0;
    // Stepped aside, or the message went away: nothing is known about it,
    // and a cancelled check is asked again later.
    if (error.category == MailErrorCategory::kCANCELLED) {
      const auto uid = check_uid_;
      const bool here = check_key_ == check_key(uid);
      checks_.remove(check_key_);
      check_uid_ = 0;
      check_key_.clear();
      if (here) emit SignalRowChecked(uid, {});
      pump_checks();
      return;
    }
    finish_check({EMailRowCheck::State::kERROR, {}});
    return;
  }
  if (seq != 0 && seq == move_seq_) {
    move_seq_ = 0;
    const bool deleting = move_deletes_;
    move_deletes_ = false;
    if (error.category != MailErrorCategory::kCANCELLED) {
      if (deleting) {
        emit SignalDeleteFailed(error);
      } else {
        emit SignalMoveFailed(error);
      }
    }
    // What is still there is listed again, once there is a link to list it
    // on: connecting again lists it anyway, and a listing on a link that is
    // gone only fails a second time. A folder another client took away
    // also leaves the folder list out of date.
    if (!link_lost_ && error.folder_missing) {
      relist_folders({});
    } else if (folder_ == move_from_ && !link_lost_) {
      Reload();
    }
    pump_checks();
    return;
  }
  if (seq != 0 && seq == empty_seq_) {
    empty_seq_ = 0;
    CancelEmpty();
    if (error.category != MailErrorCategory::kCANCELLED) {
      emit SignalDeleteFailed(error);
    }
    pump_checks();
    return;
  }
  if (seq != 0 && seq == folder_seq_) {
    folder_seq_ = 0;
    if (error.category != MailErrorCategory::kCANCELLED) {
      emit SignalFolderEditFailed(error);
    }
    // A refused edit nearly always means the server holds folders other
    // than the ones shown: a name another client took, a folder it deleted,
    // a message or subfolder it added. Listing again shows what is there.
    if (!link_lost_ && error.category != MailErrorCategory::kCANCELLED) {
      relist_folders({});
    }
    pump_checks();
    return;
  }
  if (flag_writes_.contains(seq)) {
    const auto write = flag_writes_.take(seq);
    apply_flags(write.folder, write.uids, write.flag, !write.on);
    if (error.category != MailErrorCategory::kCANCELLED) {
      emit SignalFlagWriteFailed(error);
    }
    // A count already shown as changed is asked again.
    if (write.flag == EMailFlag::kSEEN) RecountFolder(write.folder);
    pump_checks();
    return;
  }
  if (seq == fetch_seq_) {
    fetch_seq_ = 0;
    fetch_uid_ = 0;
    emit SignalFetchFailed(seq, error);
    // The folder was re-created: every row of it names a stale UID.
    if (error.category == MailErrorCategory::kFOLDER && !searching_) {
      Reload();
      return;
    }
    pump_checks();
    return;
  }
  if (seq == poll_seq_ || seq == count_seq_) {
    // A check nobody asked for that did not work says nothing worth
    // interrupting the user with; the next one tries again. A count left
    // pending would stop every later count and check.
    if (seq == poll_seq_) poll_seq_ = 0;
    if (seq == count_seq_) count_seq_ = 0;
    pump_checks();
    return;
  }
  if (seq != listing_seq_) return;
  if (all_folders_ && !all_folder_.isEmpty()) {
    // Stopped: what was found so far is the answer. A folder that cannot be
    // searched is passed over; a connection that is gone ends it.
    if (error.category == MailErrorCategory::kCANCELLED) {
      all_queue_.clear();
      all_capped_ = true;
    } else if (error.category == MailErrorCategory::kFOLDER ||
               error.category == MailErrorCategory::kLISTING ||
               error.category == MailErrorCategory::kINTERNAL) {
      ++all_failed_;
      all_error_ = error;
    } else {
      all_queue_.clear();
      all_capped_ = true;
      all_failed_ = 0;
      finish_all_folders();
      emit SignalFailed(error);
      return;
    }
    search_next_folder();
    return;
  }
  const bool quiet = listing_quiet_;
  end_listing();
  if (!quiet) emit SignalFailed(error);
  pump_checks();
}

// ------------------------------------------------------- background checks

void EMailMailboxSession::SetChecker(EMailMessageChecker checker) {
  checker_ = std::move(checker);
  pump_checks();
}

auto EMailMailboxSession::check_key(quint64 uid) const -> QString {
  // By place, not by id: a search of every folder and the folder itself
  // share what was found.
  return RefOf(uid).Key();
}

void EMailMailboxSession::CheckNow(const QList<quint64>& uids) {
  using S = EMailRowCheck::State;
  for (const auto uid : uids) {
    if (Row(uid) == nullptr) continue;
    const auto key = check_key(uid);
    const auto state = checks_.value(key).state;
    if (state == S::kGOOD || state == S::kBAD || state == S::kCAVEAT) {
      continue;
    }
    forced_.insert(key);
    // Asked again, so what the keys said earlier in this run is not taken.
    cache().DropKeyAnswer(key);
    // In flight: it is finished as it is, then asked again with the cap off.
    if (key == check_key_) continue;
    checks_.remove(key);
  }
  pump_checks();
}

auto EMailMailboxSession::CheckQueued(quint64 uid) const -> bool {
  return forced_.contains(check_key(uid));
}

auto EMailMailboxSession::CheckOf(quint64 uid) const -> EMailRowCheck {
  return checks_.value(check_key(uid));
}

void EMailMailboxSession::SetCheck(quint64 uid, const EMailRowCheck& check) {
  if (folder_.isEmpty() || Row(uid) == nullptr) return;
  const auto key = check_key(uid);
  // A verdict found another way settles whatever was being found out.
  if (key == check_key_ && check.state != EMailRowCheck::State::kPENDING) {
    ++check_generation_;
    if (check_seq_ != 0 && check_stage_ == CheckStage::kMESSAGE) {
      cancel_superseded(check_seq_);
    }
    check_seq_ = 0;
    check_uid_ = 0;
    check_key_.clear();
  }
  checks_.insert(key, check);
  adopted_.remove(key);
  cache().PutAnswer(key, *Row(uid), check);
  save_cache_later();
  pump_checks();
}

void EMailMailboxSession::RecheckKeys() {
  using S = EMailRowCheck::State;
  if (!account_id_.isEmpty()) cache().ForgetKeyAnswers();
  QList<quint64> forgotten;
  for (auto it = checks_.begin(); it != checks_.end();) {
    const auto state = it->state;
    // A verdict as well as what a part fetch answers: a key revoked or
    // deleted makes a good signature no longer one. Asked again, which
    // downloads a signed message once more.
    if (state == S::kKEY_MISSING || state == S::kCAN_DECRYPT ||
        state == S::kNO_SECRET || state == S::kGOOD || state == S::kBAD ||
        state == S::kCAVEAT) {
      adopted_.remove(it.key());
      it = checks_.erase(it);
    } else {
      ++it;
    }
  }
  for (const auto& row : rows_) {
    if (!checks_.contains(check_key(row.uid))) forgotten.append(row.uid);
  }
  for (const auto uid : forgotten) emit SignalRowChecked(uid, {});
  pump_checks();
}

auto EMailMailboxSession::idle_for_checks() const -> bool {
  return worker_ != nullptr && checker_.signers && checker_.recipients &&
         checker_.verify && !folder_.isEmpty() && !provisional_ &&
         check_uid_ == 0 && count_seq_ == 0 && listing_seq_ == 0 &&
         fetch_seq_ == 0 && poll_seq_ == 0 && move_seq_ == 0 &&
         flag_writes_.isEmpty();
}

auto EMailMailboxSession::FolderNameOf(const EMailFolderInfo& folder)
    -> QString {
  if (folder.is_inbox) return tr("Inbox");
  return folder.display_name.isEmpty() ? folder.path : folder.display_name;
}

auto EMailMailboxSession::FolderName(const QString& path) const -> QString {
  for (const auto& folder : folders_) {
    if (folder.path == path) return FolderNameOf(folder);
  }
  return EMailFolderPathSplit(path).join(u'/');
}

auto EMailMailboxSession::FolderPathName(const QString& path) const -> QString {
  // The worker writes every path with "/" between its parts, and a "/"
  // inside a name escaped (EMailFolderPathJoin).
  const auto parts = path.split(u'/', Qt::SkipEmptyParts);
  if (parts.size() <= 1) return FolderName(path);
  QStringList names;
  QString prefix;
  for (const auto& part : parts) {
    prefix = prefix.isEmpty() ? part : prefix + u'/' + part;
    const auto it =
        std::find_if(folders_.cbegin(), folders_.cend(),
                     [&](const EMailFolderInfo& f) { return f.path == prefix; });
    names.append(it != folders_.cend() ? FolderNameOf(*it)
                                       : EMailFolderPathLeaf(part));
  }
  return names.join(u'/');
}

auto EMailMailboxSession::UnseenOf(const QString& folder) const -> int {
  return unseen_.value(folder, -1);
}

void EMailMailboxSession::RecountFolder(const QString& folder) {
  if (folder.isEmpty() || count_queue_.contains(folder)) return;
  count_queue_.prepend(folder);
  pump_checks();
}

void EMailMailboxSession::pump_checks() {
  // Every request would only fail again on a connection that is gone.
  if (link_lost_) return;
  // Counting first: one STATUS each, quicker than any check.
  if (worker_ != nullptr && !count_queue_.isEmpty() && count_seq_ == 0 &&
      check_uid_ == 0 && listing_seq_ == 0 && fetch_seq_ == 0 &&
      poll_seq_ == 0 && flag_writes_.isEmpty()) {
    count_seq_ = next_seq();
    QMetaObject::invokeMethod(worker_, "FolderStatus", Qt::QueuedConnection,
                              Q_ARG(quint64, count_seq_),
                              Q_ARG(QString, count_queue_.takeFirst()));
    return;
  }
  if (!idle_for_checks()) return;

  // What the user asked for first, then the rest in table order.
  // Run after every answer: a key is built only where it is needed.
  QList<const EMailMessageSummary*> order;
  order.reserve(rows_.size());
  if (forced_.isEmpty()) {
    for (const auto& row : rows_) order.append(&row);
  } else {
    QList<const EMailMessageSummary*> rest;
    for (const auto& row : rows_) {
      (forced_.contains(check_key(row.uid)) ? order : rest).append(&row);
    }
    order += rest;
  }

  for (const auto* listed : order) {
    const auto& row = *listed;
    const auto& structure = row.structure;
    const bool signed_part =
        !structure.signature_section.isEmpty() &&
        structure.signature_size <= kMailCheckSignatureBytes;
    const bool encrypted_part = !structure.encrypted_section.isEmpty();
    if (!signed_part && !encrypted_part) {
      // Asked for, and nothing here can check it.
      if (!forced_.isEmpty() && forced_.remove(check_key(row.uid))) {
        emit SignalRowChecked(row.uid, CheckOf(row.uid));
      }
      continue;
    }
    const auto key = check_key(row.uid);
    if (checks_.contains(key)) {
      if (forced_.remove(key)) emit SignalRowChecked(row.uid, CheckOf(row.uid));
      continue;
    }

    check_uid_ = row.uid;
    check_key_ = key;
    check_row_ = row;
    check_seq_ = next_seq();
    checks_.insert(key, {EMailRowCheck::State::kPENDING, {}});
    adopted_.remove(key);
    emit SignalRowChecked(row.uid, checks_.value(key));

    // Only what names the keys: a signature, or the start of a ciphertext.
    check_stage_ =
        signed_part ? CheckStage::kSIGNATURE : CheckStage::kCIPHERTEXT;
    const auto& section =
        signed_part ? structure.signature_section : structure.encrypted_section;
    const auto length =
        signed_part ? kMailCheckSignatureBytes : kMailCheckCiphertextBytes;
    const auto place = place_of(row.uid);
    QMetaObject::invokeMethod(
        worker_, "FetchPart", Qt::QueuedConnection, Q_ARG(quint64, check_seq_),
        Q_ARG(QString, place.folder), Q_ARG(quint64, place.uid),
        Q_ARG(QString, section), Q_ARG(qint64, 0), Q_ARG(qint64, length),
        Q_ARG(quint32, place.uid_validity));
    return;
  }
}

void EMailMailboxSession::handle_part(quint64 seq, const QByteArray& bytes) {
  using S = EMailRowCheck::State;
  if (seq == 0 || seq != check_seq_) return;
  check_seq_ = 0;
  // The checks were stopped while this was on its way.
  if (!checker_.recipients || !checker_.signers || !checker_.verify) {
    finish_check({S::kUNKNOWN, {}});
    return;
  }
  // The keys are looked up in the keyring, which asks the engine: off this
  // thread, and taken back only while it is still the check wanted.
  const bool ciphertext = check_stage_ == CheckStage::kCIPHERTEXT;
  check_stage_ = CheckStage::kSNIFFING;
  const auto generation = check_generation_;
  const auto key = check_key_;
  const QPointer<EMailMailboxSession> self(this);
  QThreadPool::globalInstance()->start(
      [self, generation, key, ciphertext, bytes,
       sniff = ciphertext ? checker_.recipients : checker_.signers]() {
        auto keys = sniff(DecodeFetchedPart(bytes));
        QMetaObject::invokeMethod(
            QCoreApplication::instance(),
            [self, generation, key, ciphertext, keys = std::move(keys)]() {
              if (self == nullptr || generation != self->check_generation_ ||
                  key != self->check_key_) {
                return;
              }
              self->handle_sniffed(ciphertext, keys);
            },
            Qt::QueuedConnection);
      });
}

void EMailMailboxSession::handle_sniffed(bool ciphertext,
                                         const QList<EMailEncRecipient>& keys) {
  using S = EMailRowCheck::State;
  if (ciphertext) {
    const auto& recipients = keys;
    if (recipients.isEmpty()) {
      finish_check({S::kUNKNOWN, {}});
      return;
    }
    switch (DescribeDecryptCapability(recipients).verdict) {
      case EMailDecryptVerdict::kCAN_OPEN:
        finish_check({S::kCAN_DECRYPT, {}});
        return;
      case EMailDecryptVerdict::kCANNOT_OPEN:
        finish_check({S::kNO_SECRET, {}});
        return;
      case EMailDecryptVerdict::kUNKNOWN:
        finish_check({S::kUNKNOWN, {}});
        return;
    }
    return;
  }

  // A signature: verify only when every key it names is here. A missing
  // key is the answer, and nothing more is downloaded for it.
  const auto& signers = keys;
  if (signers.isEmpty()) {
    finish_check({S::kERROR, {}});
    return;
  }
  for (const auto& signer : signers) {
    if (!signer.key_found) {
      finish_check({S::kKEY_MISSING, signer.key_id});
      return;
    }
  }
  // The user asked for something meanwhile: this waits, and is asked again
  // once that is done, rather than holding the connection with a download.
  if (listing_seq_ != 0 || fetch_seq_ != 0 || poll_seq_ != 0 ||
      move_seq_ != 0 || !flag_writes_.isEmpty()) {
    const auto uid = check_uid_;
    const bool here = check_key_ == check_key(uid);
    checks_.remove(check_key_);
    check_uid_ = 0;
    check_key_.clear();
    if (here) emit SignalRowChecked(uid, {});
    return;
  }
  const auto* row = Row(check_uid_);
  const bool asked = forced_.contains(check_key_);
  if (row == nullptr || row->TooLarge() ||
      (!asked && row->size > kMailAutoVerifyMaxSize)) {
    // Too large to download unasked: the key is here, the user verifies it.
    finish_check({S::kUNKNOWN, signers.front().uid});
    return;
  }
  check_stage_ = CheckStage::kMESSAGE;
  check_seq_ = next_seq();
  const auto place = place_of(check_uid_);
  QMetaObject::invokeMethod(
      worker_, "FetchMessage", Qt::QueuedConnection, Q_ARG(quint64, check_seq_),
      Q_ARG(QString, place.folder), Q_ARG(quint64, place.uid),
      Q_ARG(quint32, place.uid_validity));
}

void EMailMailboxSession::finish_check(const EMailRowCheck& check) {
  const auto uid = check_uid_;
  const auto key = check_key_;
  check_seq_ = 0;
  check_uid_ = 0;
  check_key_.clear();
  if (!key.isEmpty()) {
    checks_.insert(key, check);
    forced_.remove(key);
    adopted_.remove(key);
    // Kept by where the server keeps the message, which the sender cannot
    // choose: found again in the next run, not in another folder.
    if (!account_id_.isEmpty()) {
      cache().PutAnswer(key, check_row_, check);
      save_cache_later();
    }
    // Only about a row on screen; another folder's answer waits in the cache.
    if (key == check_key(uid)) emit SignalRowChecked(uid, check);
  }
  pump_checks();
}

void EMailMailboxSession::yield_check() {
  if (check_uid_ == 0) return;
  // A part is small and quick: it is left to finish. A message download is
  // stopped, and checked again when the user's request is done.
  if (check_seq_ == 0 || check_stage_ != CheckStage::kMESSAGE) return;
  cancel_superseded(check_seq_);
}
