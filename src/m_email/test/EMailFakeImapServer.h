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
#include <QHash>
#include <QList>
#include <QMutex>
#include <QMutexLocker>
#include <QRegularExpression>
#include <QSet>
#include <QStringList>
#include <QTcpServer>
#include <QTcpSocket>
#include <QTimer>
#include <algorithm>

#include "EMailFakeSmtpServer.h"

/**
 * @brief An IMAP server (cleartext, or implicit TLS on request) that speaks
 * just enough to be browsed.
 *
 * Not a mail server: it answers the handful of commands this application
 * actually sends, and records every one of them so a test can assert on what
 * was asked rather than only on what came back. That is what makes the
 * read-only and PEEK guarantees checkable.
 */
class FakeImapServer : public QTcpServer {
 public:
  explicit FakeImapServer(QObject* parent = nullptr) : QTcpServer(parent) {}

  /// Every tagged command line the client sent, in order. Written on the
  /// server's thread and read from the test's, so it is guarded.
  /// The message numbers a FETCH line asks about.
  ///
  /// Only the forms this application actually sends: a single number, a
  /// comma-separated list, and a "first:last" range. Anything unrecognised
  /// falls back to message 1, which is what every test that predates
  /// multi-message fetches expects.
  static QList<int> FetchNumbersFor(const QString& line) {
    // "<tag> [UID] FETCH <set> (<attributes>)"
    auto set = line.section(' ', 2, 2);
    if (set.compare("FETCH", Qt::CaseInsensitive) == 0) {
      set = line.section(' ', 3, 3);
    }

    QList<int> numbers;
    for (const auto& part : set.split(',', Qt::SkipEmptyParts)) {
      if (part.contains(':')) {
        const auto first = part.section(':', 0, 0).toInt();
        const auto last = part.section(':', 1, 1).toInt();
        if (first <= 0 || last < first) continue;
        for (int i = first; i <= last; ++i) numbers.append(i);
        continue;
      }
      const auto one = part.toInt();
      if (one > 0) numbers.append(one);
    }

    if (numbers.isEmpty()) numbers.append(1);
    return numbers;
  }

  QStringList Commands() const {
    QMutexLocker locker(&mutex_);
    return commands_;
  }

  /// Forgets what has been asked so far, so one test can compare two exchanges
  /// against each other rather than against the whole session.
  void ResetCommands() {
    QMutexLocker locker(&mutex_);
    commands_.clear();
  }

  /// What SEARCH reports. Real servers answer "nothing matched" for a message
  /// that is not filed yet, which is the case the Sent-copy path turns on:
  /// answering "found" unconditionally would hide the append entirely.
  bool search_finds = true;

  /// Which UIDs SEARCH reports when it finds anything. More than one is what
  /// lets a test see whether the caller fetches them in one go or one at a
  /// time.
  QList<int> search_uids = {1};

  /// Bumped by a test to imitate a server that has re-created the mailbox, so
  /// every UID it ever handed out now means something else.
  int uid_validity = 1;

  /// Set to true by an APPEND, so a test can tell a copy was actually written
  /// rather than only that the command was sent.
  bool appended = false;

  /// Every command after a successful APPEND is answered NO: a session that
  /// fails between filing a copy and reading it back.
  bool refuse_after_append = false;

  /// The literal an APPEND carried, byte for byte. The whole point of the
  /// stream overload is that these octets are untouched, so a test has to be
  /// able to compare them.
  QByteArray appended_data;

  /// The flags the APPEND asked for, as sent.
  QString appended_flags;

  /// The mailbox the APPEND named.
  QString appended_mailbox;

  /// Each message's flags, by UID, as the text of an IMAP flag list. A
  /// message not named here has none. STORE changes this, so a test can list
  /// again and see what a flag write left behind.
  QHash<int, QStringList> flags;

  /// Every STORE is answered NO: a server that will not take a flag change.
  bool refuse_store = false;

  /// Every EXPUNGE is answered NO: a server that took the \Deleted flags
  /// but will not remove the messages.
  bool refuse_expunge = false;

  /// LIST also reports "Archive" and, inside it, "Archive/2025".
  bool nested_folders = false;

  /// The hierarchy delimiter LIST names: "." for a Courier or Cyrus layout.
  QByteArray delimiter = "/";

  /// LIST also names these mailboxes, as the server spells them.
  QStringList more_folders;

  /// A listing of these messages is answered with an ENVELOPE the parser
  /// cannot read; a fetch of only their UID, FLAGS and size is answered
  /// normally. A server that describes one message badly.
  QSet<int> unreadable_listing;

  /// Closes every connection at once, as a server that restarted does; new
  /// ones are served as before. Safe to call from the test's thread.
  void DropAll() {
    QMetaObject::invokeMethod(
        this,
        [this]() {
          for (auto* socket : findChildren<QTcpSocket*>()) {
            socket->abort();
            socket->deleteLater();
          }
        },
        Qt::BlockingQueuedConnection);
  }

  /// Each message's top-level Content-Type, by UID, as it would appear in the
  /// header. A message not named here is text/plain.
  QHash<int, QString> content_types;

  /// Each message's BODYSTRUCTURE, by UID, as the parenthesised list the
  /// server sends. A message not named here is answered without one.
  QHash<int, QByteArray> body_structures;

  /// The bytes of a body part by its section ("2", "1.1"), for a partial or
  /// whole part fetch. The same for every message.
  QHash<QString, QByteArray> parts;

  /// What STATUS says is unread, by mailbox name; 0 when not named.
  QHash<QString, int> unseen;

  /// STATUS of these mailboxes is answered NO: a folder the server lists but
  /// will not describe.
  QSet<QString> refuse_status;

  /// Messages a listing describes without their UID, as a broken server
  /// might: nothing can be asked about them afterwards.
  QSet<int> without_uid;

  /// Messages whose ENVELOPE has no date (NIL): mail sent without a Date.
  QSet<int> undated;

  /// Each message's RFC822.SIZE, by UID; 120 when not named.
  QHash<int, qint64> sizes;

  /// Each message's References header, by UID; none when not named.
  QHash<int, QString> references;

  /// LIST also names a "Drafts" folder advertised as \Drafts.
  bool list_drafts = false;

  /// CAPABILITY names UIDPLUS: the server can expunge one message by UID.
  bool uidplus = false;

  /// CAPABILITY names MOVE (RFC 6851).
  bool move = false;

  /// More folders LIST names, without attributes. CREATE, RENAME and DELETE
  /// change this list, so a test can list again and see what they did.
  QStringList extra_folders;

  /// What STATUS says a mailbox holds, by name; when not named, the largest
  /// of search_uids.
  QHash<QString, int> messages_in;

  /// A command line longer than this is answered BAD, as Dovecot does past
  /// imap_max_line_length; 0: any length.
  int max_line = 0;

  /// MOVE or COPY to one of these is answered NO [TRYCREATE]: the folder
  /// is not there (another client deleted it).
  QStringList missing_mailboxes;

  /// LIST also names "Trash" and "Archive", advertised as \Trash and
  /// \Archive.
  bool list_trash = false;

  /// A FETCH naming a message number past the last one is answered BAD, as
  /// Dovecot and Gmail do; by default such numbers are served anyway.
  bool strict_ranges = false;

  /// Message numbers the next NOOP reports as expunged, then forgets: another
  /// client removed them, and this connection is told only now.
  QList<int> expunge_on_noop;

  /// The UID an APPEND is answered with in APPENDUID; 0 answers without one.
  int append_uid = 2;

  /// Served over implicit TLS with FakeSmtpServer's certificate.
  bool use_tls = false;

  /// A fetch of a whole message is answered with BYE and a clean close, as
  /// Dovecot does when the open mailbox was deleted by another client.
  bool bye_on_body_fetch = false;

  /// Hold back the answer to @p verb this many milliseconds: a stop can then
  /// land while the client waits for it. Set from the test's thread while the
  /// server's runs, so it goes through the lock.
  void SetDelay(const QString& verb, int ms) {
    QMutexLocker locker(&mutex_);
    delay_ms_.insert(verb, ms);
  }

  void ClearDelays() {
    QMutexLocker locker(&mutex_);
    delay_ms_.clear();
  }

  /// Raw message returned for a fetch of the whole body.
  QByteArray message_body =
      "From: someone@example.org\r\n"
      "To: me@example.org\r\n"
      "Subject: Hello\r\n"
      "Message-ID: <abc123@example.org>\r\n"
      "\r\n"
      "body text\r\n";

 protected:
  void incomingConnection(qintptr descriptor) override {
    if (!use_tls) {
      auto* socket = new QTcpSocket(this);
      socket->setSocketDescriptor(descriptor);
      connect(socket, &QTcpSocket::readyRead, this,
              [this, socket]() { handle(socket); });
      greet(socket);
      return;
    }

    auto* socket = new QSslSocket(this);
    socket->setSocketDescriptor(descriptor);
    const auto certs =
        QSslCertificate::fromData(FakeSmtpServer::CertificatePem(), QSsl::Pem);
    socket->setLocalCertificate(certs.isEmpty() ? QSslCertificate()
                                                : certs.first());
    socket->setPrivateKey(QSslKey(FakeSmtpServer::PrivateKeyPem(), QSsl::Rsa));
    socket->setPeerVerifyMode(QSslSocket::VerifyNone);
    connect(socket, &QSslSocket::encrypted, this,
            [this, socket]() { greet(socket); });
    connect(socket, &QSslSocket::readyRead, this,
            [this, socket]() { handle(socket); });
    socket->startServerEncryption();
  }

 private:
  mutable QMutex mutex_;
  /// Commands, by verb, whose answer is held back; see SetDelay().
  QHash<QString, int> delay_ms_;

  [[nodiscard]] auto Delay(const QString& verb) const -> int {
    QMutexLocker locker(&mutex_);
    return delay_ms_.value(verb);
  }
  QStringList commands_;

  /// Bytes still owed by an APPEND literal, and the tag that is waiting on it.
  qint64 literal_remaining_ = 0;
  QString literal_tag_;

  /// Whether a FETCH by message number names one past the last message.
  auto names_past_the_end(const QString& line) const -> bool {
    int exists = 1;
    for (const auto uid : search_uids) exists = std::max(exists, uid);
    for (const auto number : FetchNumbersFor(line)) {
      if (number > exists) return true;
    }
    return false;
  }

  void greet(QTcpSocket* socket) {
    socket->write("* OK [CAPABILITY " + capabilities() + "] fake ready\r\n");
    socket->flush();
  }

  auto capabilities() const -> QByteArray {
    QByteArray out = "IMAP4rev1 SPECIAL-USE";
    if (uidplus) out += " UIDPLUS";
    if (move) out += " MOVE";
    return out;
  }

  void handle(QTcpSocket* socket) {
    while (true) {
      // An APPEND literal is binary and may contain anything, newlines
      // included, so it is read by COUNT rather than by line. Until it has all
      // arrived nothing else on this connection can be parsed.
      if (literal_remaining_ > 0) {
        const auto chunk = socket->read(literal_remaining_);
        if (chunk.isEmpty()) return;

        appended_data += chunk;
        literal_remaining_ -= chunk.size();
        if (literal_remaining_ > 0) return;

        // The client sends a bare CRLF after the literal to end the command.
        socket->readLine();

        appended = true;
        // A message that is filed IS findable afterwards, which is what lets
        // the verifying search in SaveToSentFolder mean something.
        search_finds = true;
        socket->write(append_uid > 0
                          ? (literal_tag_ + " OK [APPENDUID " +
                             QString::number(uid_validity) + " " +
                             QString::number(append_uid) + "] append done\r\n")
                                .toUtf8()
                          : (literal_tag_ + " OK append done\r\n").toUtf8());
        socket->flush();
        continue;
      }

      if (!socket->canReadLine()) return;

      const auto line = QString::fromUtf8(socket->readLine()).trimmed();
      if (line.isEmpty()) continue;
      {
        QMutexLocker locker(&mutex_);
        commands_.append(line);
      }

      const auto tag = line.section(' ', 0, 0);
      auto verb = line.section(' ', 1, 1).toUpper();

      // "UID FETCH" / "UID SEARCH" -- the real verb is the next word.
      if (verb == "UID") verb = line.section(' ', 2, 2).toUpper();

      QByteArray out;

      if (max_line > 0 && line.size() > max_line) {
        out += (tag + " BAD Command line too long\r\n").toUtf8();
      } else if (refuse_after_append && appended && verb != "LOGOUT") {
        out += (tag + " NO refused\r\n").toUtf8();
      } else if (verb == "CAPABILITY") {
        out += "* CAPABILITY " + capabilities() + "\r\n";
        out += (tag + " OK done\r\n").toUtf8();
      } else if (verb == "LOGIN") {
        out += (tag + " OK logged in\r\n").toUtf8();
      } else if (verb == "LIST" || verb == "LSUB") {
        const QByteArray sep = "\"" + delimiter + "\" ";
        out += "* LIST (\\HasNoChildren) " + sep + "\"INBOX\"\r\n";
        out += "* LIST (\\HasNoChildren \\Sent) " + sep + "\"Sent Mail\"\r\n";
        if (nested_folders) {
          out += "* LIST (\\HasChildren) " + sep + "\"Archive\"\r\n";
          out += "* LIST (\\HasNoChildren) " + sep + "\"Archive" + delimiter +
                 "2025\"\r\n";
        }
        if (list_drafts) {
          out += "* LIST (\\HasNoChildren \\Drafts) " + sep + "\"Drafts\"\r\n";
        }
        if (list_trash) {
          out += "* LIST (\\HasNoChildren \\Trash) " + sep + "\"Trash\"\r\n";
          out +=
              "* LIST (\\HasNoChildren \\Archive) " + sep + "\"Archive\"\r\n";
        }
        for (const auto& name : more_folders) {
          out += "* LIST (\\HasNoChildren) " + sep + "\"" + name.toUtf8() +
                 "\"\r\n";
        }
        for (const auto& extra : extra_folders) {
          out += "* LIST () " + sep + "\"" + extra.toUtf8() + "\"\r\n";
        }
        out += (tag + " OK done\r\n").toUtf8();
      } else if (verb == "STATUS" && !line.contains("\"No Such") &&
                 !refuse_status.contains(line.section('"', 1, 1))) {
        // Answered without selecting anything, which is the whole point of
        // STATUS: it is what lets a client ask "has this folder changed?"
        // without paying for a SELECT and a page of envelopes.
        int exists = 1;
        for (const auto uid : search_uids) exists = std::max(exists, uid);
        const auto mailbox = line.section(' ', 2, 2).startsWith('"')
                                 ? line.section('"', 1, 1)
                                 : line.section(' ', 2, 2);
        exists = messages_in.value(mailbox, exists);
        out += ("* STATUS \"" + mailbox.toUtf8() + "\" (MESSAGES " +
                QByteArray::number(exists) + " UNSEEN " +
                QByteArray::number(unseen.value(mailbox, 0)) + " UIDNEXT " +
                QByteArray::number(exists + 1) + " UIDVALIDITY " +
                QByteArray::number(uid_validity) + ")\r\n");
        out += (tag + " OK done\r\n").toUtf8();
      } else if (verb == "SELECT" || verb == "EXAMINE") {
        int exists = 1;
        for (const auto uid : search_uids) exists = std::max(exists, uid);
        out +=
            ("* " + QByteArray::number(exists) + " EXISTS\r\n* 0 RECENT\r\n");
        out += "* FLAGS (\\Seen \\Answered)\r\n";
        out += "* OK [UIDVALIDITY " + QByteArray::number(uid_validity) +
               "] ok\r\n";
        out += "* OK [UIDNEXT 2] ok\r\n";
        out += (tag + (verb == "EXAMINE" ? " OK [READ-ONLY] done\r\n"
                                         : " OK [READ-WRITE] done\r\n"))
                   .toUtf8();
      } else if (verb == "APPEND") {
        // tag APPEND "Sent Mail" (\Seen) {123}
        // Quoted, or an atom when it needs no quoting.
        appended_mailbox = line.section(' ', 2, 2).startsWith('"')
                               ? line.section('"', 1, 1)
                               : line.section(' ', 2, 2);
        const auto open_paren = line.indexOf('(');
        const auto close_paren = line.indexOf(')');
        if (open_paren >= 0 && close_paren > open_paren) {
          appended_flags =
              line.mid(open_paren + 1, close_paren - open_paren - 1);
        }

        const auto brace = line.lastIndexOf('{');
        const auto end_brace = line.lastIndexOf('}');
        literal_remaining_ =
            brace >= 0 && end_brace > brace
                ? line.mid(brace + 1, end_brace - brace - 1).toLongLong()
                : 0;
        literal_tag_ = tag;
        appended_data.clear();

        // "+" invites the literal. Nothing is answered for this tag until all
        // of it has arrived.
        socket->write("+ ready for literal\r\n");
        socket->flush();
        continue;
      } else if ((verb == "MOVE" || verb == "COPY") &&
                 missing_mailboxes.contains(
                     line.section(' ', -1).remove('"'))) {
        out += (tag + " NO [TRYCREATE] Mailbox doesn't exist\r\n").toUtf8();
      } else if (verb == "EXPUNGE" && refuse_expunge) {
        out += (tag + " NO [CANNOT] expunge refused\r\n").toUtf8();
      } else if (verb == "STORE" && refuse_store) {
        out += (tag + " NO [CANNOT] read-only for you\r\n").toUtf8();
      } else if (verb == "STORE") {
        // "<tag> UID STORE <set> +FLAGS (\Seen)" -- or -FLAGS, or FLAGS.
        const auto rest = line.section(' ', 3);
        const auto set = rest.section(' ', 0, 0);
        const auto mode = rest.section(' ', 1, 1).toUpper();
        const auto open_paren = rest.indexOf('(');
        const auto close_paren = rest.indexOf(')');
        QStringList named;
        if (open_paren >= 0 && close_paren > open_paren) {
          named = rest.mid(open_paren + 1, close_paren - open_paren - 1)
                      .split(' ', Qt::SkipEmptyParts);
        }
        // "1:*" reaches the last message there is.
        int last = 1;
        for (const auto uid : search_uids) last = std::max(last, uid);
        auto store_set = set;
        store_set.replace('*', QString::number(last));
        for (const auto uid : FetchNumbersFor("t FETCH " + store_set)) {
          auto& current = flags[uid];
          if (mode.startsWith('+')) {
            for (const auto& flag : named) {
              if (!current.contains(flag)) current.append(flag);
            }
          } else if (mode.startsWith('-')) {
            for (const auto& flag : named) current.removeAll(flag);
          } else {
            current = named;
          }
        }
        out += (tag + " OK done\r\n").toUtf8();
      } else if (verb == "SEARCH") {
        if (search_finds && !search_uids.isEmpty()) {
          QStringList ids;
          ids.reserve(search_uids.size());
          for (const auto uid : search_uids) ids.append(QString::number(uid));
          out += ("* SEARCH " + ids.join(' ') + "\r\n").toUtf8();
        }
        out += (tag + " OK done\r\n").toUtf8();
      } else if (verb == "FETCH") {
        // A whole-body fetch asks for an empty section, "[]"; anything else is
        // a metadata fetch. Distinguishing on the section rather than on the
        // word BODY matters, because a listing asks for
        // BODY.PEEK[HEADER.FIELDS (...)] and must not be answered with a body.
        const auto whole_body =
            line.contains("BODY[]") || line.contains("BODY.PEEK[]");

        // A numbered section, or a range of any section: "BODY.PEEK[2]",
        // "BODY.PEEK[]<0.100>". Answered with exactly what was asked for.
        static const QRegularExpression kSection(
            R"(BODY(?:\.PEEK)?\[([0-9.]*?)(\.MIME)?\](?:<(\d+)\.(\d+)>)?)");
        const auto section_match = kSection.match(line);
        const bool ranged =
            section_match.hasMatch() && !section_match.captured(3).isEmpty();
        const bool numbered =
            section_match.hasMatch() && !section_match.captured(1).isEmpty();

        if (ranged || numbered) {
          // "2.MIME" is the part's own header, which a part fetch reads first.
          const auto section =
              section_match.captured(1) + section_match.captured(2);
          auto data = section.isEmpty() ? message_body : parts.value(section);
          QString origin;
          if (ranged) {
            const auto start = section_match.captured(3).toLongLong();
            const auto length = section_match.captured(4).toLongLong();
            data = data.mid(start, length);
            origin = QString("<%1>").arg(start);
          }
          const auto numbers = FetchNumbersFor(line);
          const auto uid = numbers.isEmpty() ? 1 : numbers.first();
          out += QString("* %1 FETCH (UID %1 BODY[%2]%3 {%4}\r\n")
                     .arg(uid)
                     .arg(section, origin)
                     .arg(data.size())
                     .toUtf8();
          out += data;
          out += ")\r\n";
        } else if (whole_body && bye_on_body_fetch) {
          socket->write("* BYE Mailbox was deleted under us\r\n");
          socket->flush();
          socket->disconnectFromHost();
          return;
        } else if (whole_body) {
          out += QString("* 1 FETCH (UID 1 BODY[] {%1}\r\n")
                     .arg(message_body.size())
                     .toUtf8();
          out += message_body;
          out += ")\r\n";
        } else if (strict_ranges && !line.contains(" UID FETCH ") &&
                   names_past_the_end(line)) {
          socket->write((tag + " BAD invalid message number\r\n").toUtf8());
          socket->flush();
          continue;
        } else {
          // One untagged FETCH per message the request covers. Answering only
          // for message 1 would make every multi-message fetch look like it
          // returned one row, which is exactly the shape a test about
          // batching needs to be able to tell apart.
          for (const auto number : FetchNumbersFor(line)) {
            if (unreadable_listing.contains(number) &&
                line.contains("ENVELOPE")) {
              out += QString("* %1 FETCH (UID %1 ENVELOPE (NIL ]))\r\n")
                         .arg(number)
                         .toUtf8();
              continue;
            }
            const auto id = QString("<abc%1@example.org>").arg(number);
            const auto content_type =
                content_types.value(number, "text/plain; charset=utf-8");
            QString fields = "Message-ID: " + id +
                             "\r\nContent-Type: " + content_type + "\r\n";
            if (references.contains(number)) {
              fields += "References: " + references.value(number) + "\r\n";
            }
            const QByteArray header_fields = (fields + "\r\n").toUtf8();
            // The fields the request named, echoed as it named them.
            const auto named_from = line.indexOf("HEADER.FIELDS (");
            const auto named_to = line.indexOf(')', named_from);
            const auto named =
                named_from < 0
                    ? QString()
                    : line.mid(named_from + 15, named_to - named_from - 15);

            const auto uid_item = without_uid.contains(number)
                                      ? QString()
                                      : QString("UID %1 ").arg(number);
            out += QString("* %1 FETCH (%4RFC822.SIZE %3 FLAGS (%2) ")
                       .arg(number)
                       .arg(flags.value(number).join(' '))
                       .arg(sizes.value(number, 120))
                       .arg(uid_item)
                       .toUtf8();
            out +=
                // Deliberately an RFC 2047 encoded-word, and a display name
                // that is one too: this is what real mail looks like, and
                // showing it raw is a bug a plain-ASCII fixture cannot catch.
                (undated.contains(number)
                     ? QByteArray("ENVELOPE (NIL ")
                     : QByteArray(
                           "ENVELOPE (\"Mon, 1 Jan 2026 00:00:00 +0000\" ")) +
                "\"=?utf-8?Q?Caf=C3=A9_r=C3=A9sum=C3=A9?=\" "
                "((\"=?utf-8?Q?Bj=C3=B6rn?=\" NIL \"someone\" "
                "\"example.org\")) "
                "((\"S\" NIL \"someone\" \"example.org\")) "
                "((\"S\" NIL \"someone\" \"example.org\")) "
                "((\"M\" NIL \"me\" \"example.org\")) NIL NIL NIL ";
            out += ("\"" + id + "\") ").toUtf8();
            if (body_structures.contains(number)) {
              out += "BODYSTRUCTURE " + body_structures.value(number) + " ";
            }
            if (named.isEmpty()) {
              out += "FLAGS ()";
            } else {
              out += QString("BODY[HEADER.FIELDS (%1)] {%2}\r\n")
                         .arg(named.toUpper())
                         .arg(header_fields.size())
                         .toUtf8();
              out += header_fields;
            }
            out += ")\r\n";
          }
        }
        out += (tag + " OK done\r\n").toUtf8();
      } else if (verb == "CREATE" || verb == "DELETE" || verb == "RENAME") {
        // Each name quoted, or an atom when it needs no quoting.
        QStringList names;
        static const QRegularExpression kName(
            R"re("((?:[^"\\]|\\.)*)"|(\S+))re");
        auto it = kName.globalMatch(line.section(' ', 2));
        while (it.hasNext()) {
          const auto match = it.next();
          names.append(match.captured(1).isNull() ? match.captured(2)
                                                  : match.captured(1));
        }
        const auto first = names.value(0);
        const auto second = names.value(1);
        if (verb == "CREATE") extra_folders.append(first);
        if (verb == "DELETE") extra_folders.removeAll(first);
        if (verb == "RENAME") {
          for (auto& extra : extra_folders) {
            if (extra == first) {
              extra = second;
            } else if (extra.startsWith(first +
                                        QString::fromLatin1(delimiter))) {
              extra = second + extra.mid(first.size());
            }
          }
        }
        out += (tag + " OK done\r\n").toUtf8();
      } else if (verb == "NOOP") {
        for (const auto number : expunge_on_noop) {
          out += "* " + QByteArray::number(number) + " EXPUNGE\r\n";
        }
        expunge_on_noop.clear();
        out += (tag + " OK done\r\n").toUtf8();
      } else if (verb == "LOGOUT") {
        out += "* BYE\r\n";
        out += (tag + " OK done\r\n").toUtf8();
      } else {
        out += (tag + " OK done\r\n").toUtf8();
      }

      if (const auto delay = Delay(verb); delay > 0) {
        // Nothing else comes on this connection until it is answered.
        QTimer::singleShot(delay, socket, [socket, out]() {
          socket->write(out);
          socket->flush();
        });
        continue;
      }
      socket->write(out);
      socket->flush();
    }
  }
};
