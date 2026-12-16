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

#include <gtest/gtest.h>

#include <QLocale>

#include "EMailIcons.h"
#include "EMailModel.h"
#include "EMailViewLayout.h"

using namespace Qt::StringLiterals;

// The details inspector's rules, checked without a widget. The view itself
// cannot be built in a test here -- these bodies run off the GUI thread -- so
// the decisions it makes are kept in a file that can be.

namespace {

TEST(EMailViewLayoutTest, NothingRememberedOpensAtTheDefaultSize) {
  const auto size = EMailClampDetailsSize(0, 0);
  EXPECT_EQ(size.first, kEMailDetailsDefaultWidth);
  EXPECT_EQ(size.second, kEMailDetailsDefaultHeight);
}

TEST(EMailViewLayoutTest, AnUnusableRememberedSizeIsBroughtBack) {
  // A size measured on a screen that is not the one it is being restored onto.
  // Too small to show a tab bar and a row, the window cannot be recovered from
  // by the person looking at it.
  const auto size = EMailClampDetailsSize(40, 10);
  EXPECT_EQ(size.first, kEMailDetailsMinWidth);
  EXPECT_EQ(size.second, kEMailDetailsMinHeight);
}

TEST(EMailViewLayoutTest, ARememberedSizeThatFitsIsKeptExactly) {
  const auto size = EMailClampDetailsSize(900, 700);
  EXPECT_EQ(size.first, 900);
  EXPECT_EQ(size.second, 700);
}

TEST(EMailViewLayoutTest, ASizeIsLargeEnoughInOneDimensionAtATime) {
  // Width fine, height unusable: only the height gives way.
  const auto size = EMailClampDetailsSize(900, 10);
  EXPECT_EQ(size.first, 900);
  EXPECT_EQ(size.second, kEMailDetailsMinHeight);
}

TEST(EMailViewLayoutTest, ARememberedTabOutlivingItsTabsLandsOnARealOne) {
  EXPECT_EQ(EMailClampDetailsTab(2, 3), 2);
  EXPECT_EQ(EMailClampDetailsTab(7, 3), 2);
  EXPECT_EQ(EMailClampDetailsTab(-1, 3), 0);

  // No tabs at all: still an index something can be told to select.
  EXPECT_EQ(EMailClampDetailsTab(2, 0), 0);
}

TEST(EMailViewLayoutTest, CrowdedActionRowsDropTheirWording) {
  EXPECT_TRUE(EMailShouldCompactActions(500, false));
  EXPECT_FALSE(EMailShouldCompactActions(1000, false));
  EXPECT_FALSE(EMailShouldCompactActions(1000, true));
}

TEST(EMailViewLayoutTest, TheActionDensityThresholdDoesNotFlap) {
  // The window edge is dragged across this range a pixel at a time, and the
  // labels must not blink on and off as it goes.
  for (int width = kEMailCompactActionsWidth; width < kEMailRoomyActionsWidth;
       ++width) {
    EXPECT_FALSE(EMailShouldCompactActions(width, false)) << width;
    EXPECT_TRUE(EMailShouldCompactActions(width, true)) << width;
  }
}

TEST(EMailViewLayoutTest, SecurityIsOnlyReDerivedWhereItCanBeSeen) {
  EXPECT_TRUE(EMailNeedsSecurityRefresh(true, true));

  // The window is shut, or another tab is in front: in both cases the next
  // visit picks the work up, which is where it is normally triggered anyway.
  EXPECT_FALSE(EMailNeedsSecurityRefresh(false, true));
  EXPECT_FALSE(EMailNeedsSecurityRefresh(true, false));
  EXPECT_FALSE(EMailNeedsSecurityRefresh(false, false));
}

// ------------------------------------------------------ attachment section

auto Bar(int count, int selected, bool editable, bool expanded) {
  return EMailAttachmentBar({count, selected, editable, expanded});
}

TEST(EMailViewLayoutTest, NoAttachmentsTakeNoRoomInEitherMode) {
  // Composing, Attach is on the action row; the bar has nothing to say.
  for (const bool editable : {false, true}) {
    const auto s = Bar(0, 0, editable, true);
    EXPECT_FALSE(s.section_visible);
    EXPECT_FALSE(s.list_visible);
    EXPECT_FALSE(s.toggle_visible);
  }
}

TEST(EMailViewLayoutTest, OneAttachmentIsACompleteCompactRow) {
  const auto s = Bar(1, 0, false, false);
  EXPECT_TRUE(s.section_visible);
  EXPECT_FALSE(s.list_visible) << "one row, not a table";
  EXPECT_TRUE(s.toggle_visible);
  // The one part is the target without a selection.
  EXPECT_TRUE(s.can_open);
  EXPECT_TRUE(s.can_save);
}

TEST(EMailViewLayoutTest, SeveralAttachmentsExpandIntoTheList) {
  EXPECT_FALSE(Bar(3, 0, false, false).list_visible);
  EXPECT_TRUE(Bar(3, 0, false, false).toggle_visible);
  EXPECT_TRUE(Bar(3, 0, false, true).list_visible);
}

TEST(EMailViewLayoutTest, ReadOnlyMenusLeaveOutEditActions) {
  for (const auto& s : {Bar(1, 1, false, true), Bar(4, 2, false, true),
                        Bar(4, 0, false, false)}) {
    EXPECT_FALSE(s.show_attach) << "left out, not greyed";
    EXPECT_FALSE(s.show_remove);
    EXPECT_TRUE(s.show_save_all);
    EXPECT_TRUE(s.can_save_all) << "saving out is what a received part is for";
    EXPECT_TRUE(s.show_open);
    EXPECT_TRUE(s.show_save);
  }
}

TEST(EMailViewLayoutTest, ComposingMenusOfferAttachAndRemove) {
  const auto s = Bar(2, 0, true, false);
  EXPECT_TRUE(s.show_attach);
  EXPECT_TRUE(s.can_attach);
  EXPECT_TRUE(s.show_remove);
  EXPECT_FALSE(s.can_remove) << "a selection in a collapsed list is hidden";
  EXPECT_TRUE(Bar(2, 1, true, true).can_remove);
  EXPECT_TRUE(Bar(1, 0, true, false).can_remove)
      << "the one part is the target without a selection";
  EXPECT_FALSE(Bar(0, 0, true, false).show_remove) << "nothing to remove";
  EXPECT_TRUE(Bar(0, 0, true, false).show_attach);
}

TEST(EMailViewLayoutTest, MenuEntriesFollowTheTargets) {
  const auto none = Bar(3, 0, true, true);
  EXPECT_FALSE(none.can_open);
  EXPECT_FALSE(none.can_save);
  EXPECT_FALSE(none.can_remove);
  EXPECT_TRUE(none.can_save_all);

  const auto one = Bar(3, 1, true, true);
  EXPECT_TRUE(one.can_open);
  EXPECT_TRUE(one.can_save);
  EXPECT_TRUE(one.can_remove);

  const auto two = Bar(3, 2, true, true);
  EXPECT_FALSE(two.can_open) << "Open takes exactly one";
  EXPECT_TRUE(two.can_save);
  EXPECT_TRUE(two.can_remove);
}

// ------------------------------------------------------ action row

/// is_message, draft, editable, lock offered, lock on, attachments.
auto Actions(bool is_message, bool draft, bool editable, bool offered,
             bool read_only, int attachments) {
  return EMailActionBar(
      {is_message, draft, editable, offered, read_only, attachments});
}

TEST(EMailViewLayoutTest, AReceivedMessageIsAnsweredFromTheRow) {
  const auto s = Actions(true, false, false, false, false, 0);
  EXPECT_TRUE(s.reply_visible) << "Reply, Reply All and Forward";
  EXPECT_FALSE(s.send_visible);
  EXPECT_FALSE(s.attach_visible);
  EXPECT_FALSE(s.more_reply) << "not twice";
  EXPECT_TRUE(s.more_send) << "still reachable, in More";
  EXPECT_TRUE(s.more_details);
}

TEST(EMailViewLayoutTest, ANewDraftIsSentFromTheRow) {
  const auto s = Actions(false, true, true, false, false, 0);
  EXPECT_FALSE(s.reply_visible) << "nothing to reply to: hidden, not greyed";
  EXPECT_FALSE(s.more_reply) << "not even in More";
  EXPECT_TRUE(s.send_visible);
  EXPECT_TRUE(s.attach_visible);
  EXPECT_FALSE(s.more_send) << "not twice";
  EXPECT_FALSE(s.more_read_only);
  EXPECT_TRUE(s.more_details);
}

TEST(EMailViewLayoutTest, AReplyBeingWrittenIsADraftThatCanStillBeAnswered) {
  // Parsed as a message, but never sent: a reply or a forward in progress.
  const auto s = Actions(true, true, true, true, false, 0);
  EXPECT_TRUE(s.send_visible);
  EXPECT_TRUE(s.attach_visible);
  EXPECT_FALSE(s.reply_visible);
  EXPECT_TRUE(s.more_reply) << "reachable, out of the way";
  EXPECT_FALSE(s.more_read_only) << "there is no evidence in a draft to lock";
}

TEST(EMailViewLayoutTest, ALockedDraftHasNoAttachButStillSends) {
  // Signed or encrypted by its author, before sending.
  const auto s = Actions(true, true, false, false, false, 1);
  EXPECT_TRUE(s.send_visible);
  EXPECT_FALSE(s.attach_visible);
  EXPECT_TRUE(s.attachments_menu_visible);
}

TEST(EMailViewLayoutTest, TheAttachmentsMenuExistsOnlyWithAttachments) {
  EXPECT_FALSE(
      Actions(true, false, false, false, false, 0).attachments_menu_visible);
  EXPECT_TRUE(
      Actions(true, false, false, false, false, 2).attachments_menu_visible);
  EXPECT_TRUE(
      Actions(false, true, true, false, false, 1).attachments_menu_visible);
}

TEST(EMailViewLayoutTest, ReadOnlyIsOfferedWhereItChangesSomething) {
  EXPECT_TRUE(Actions(true, false, true, true, false, 0).more_read_only);
  EXPECT_FALSE(Actions(true, false, false, false, false, 0).more_read_only)
      << "a signed or encrypted message is protected already";
  EXPECT_TRUE(Actions(true, false, false, false, true, 0).more_read_only)
      << "while it is on, it can always be turned off";
}

TEST(EMailViewLayoutTest, ReadOnlyIsAStatusLabelWhileOn) {
  EXPECT_TRUE(Actions(true, false, false, true, true, 0).read_only_label);
  EXPECT_FALSE(Actions(true, false, true, true, false, 0).read_only_label);
}

TEST(EMailViewLayoutTest, EveryCommandIsReachableInEveryMode) {
  for (const bool is_message : {false, true}) {
    for (const bool draft : {false, true}) {
      if (!is_message && !draft) continue;  // not a message is always a draft
      for (const bool editable : {false, true}) {
        const auto s = Actions(is_message, draft, editable, true, false, 1);
        EXPECT_TRUE(s.send_visible || s.more_send) << "Send";
        EXPECT_TRUE(s.more_details) << "Details";
        if (is_message) {
          EXPECT_TRUE(s.reply_visible || s.more_reply) << "Reply";
        }
        EXPECT_FALSE(s.reply_visible && s.more_reply) << "never twice";
        EXPECT_FALSE(s.send_visible && s.more_send) << "never twice";
      }
    }
  }
}

TEST(EMailViewLayoutTest, TheSecurityStatusSaysOnlyWhatIsKnown) {
  EXPECT_EQ(EMailSecurityStatus(EMailBadgeState::kENCRYPTED_ONLY, true).text,
            u"Encrypted"_s);
  EXPECT_EQ(
      EMailSecurityStatus(EMailBadgeState::kSIGNED_UNVERIFIED, false).text,
      u"Signature not checked"_s);
  EXPECT_EQ(EMailSecurityStatus(EMailBadgeState::kSIGNED_UNVERIFIED, true).text,
            u"Encrypted, signature not checked"_s);
  EXPECT_EQ(EMailSecurityStatus(EMailBadgeState::kSIGNED_GOOD, false).text,
            u"Signature verified"_s);
  EXPECT_EQ(EMailSecurityStatus(EMailBadgeState::kSIGNED_BAD, false).text,
            u"Bad signature"_s);
  EXPECT_EQ(
      EMailSecurityStatus(EMailBadgeState::kSIGNED_UNAUTHORIZED_KEY, false)
          .text,
      u"Signing key not authorized"_s);
  EXPECT_EQ(EMailSecurityStatus(EMailBadgeState::kNOT_PROTECTED, false).text,
            u"Not signed or encrypted"_s);
  // A verdict against the signature never wears the signature's icon, and a
  // bad one wears a shape of its own.
  for (const auto badge :
       {EMailBadgeState::kSIGNED_ERROR,
        EMailBadgeState::kSIGNED_UNAUTHORIZED_KEY,
        EMailBadgeState::kSIGNED_MISMATCH, EMailBadgeState::kMALFORMED}) {
    EXPECT_EQ(EMailSecurityStatus(badge, false).icon,
              QString(kEMailIconCaveat));
  }
  EXPECT_EQ(EMailSecurityStatus(EMailBadgeState::kSIGNED_BAD, false).icon,
            QString(kEMailIconBad));
  // Every status is drawn from the Mailbox's one set.
  for (int b = 0; b <= static_cast<int>(EMailBadgeState::kSIGNED_BAD); ++b) {
    const auto icon =
        EMailSecurityStatus(static_cast<EMailBadgeState>(b), false).icon;
    EXPECT_TRUE(icon.startsWith(u":/icons/mail/"_s)) << icon.toStdString();
  }
}

TEST(EMailViewLayoutTest, TargetsAreWhatTheUserCanSee) {
  EXPECT_EQ(EMailAttachmentTargets(1, {}, false), QList<int>{0});
  EXPECT_EQ(EMailAttachmentTargets(1, {}, true), QList<int>{0});
  EXPECT_TRUE(EMailAttachmentTargets(3, {0, 2}, false).isEmpty())
      << "a hidden selection is kept, not acted on";
  EXPECT_EQ(EMailAttachmentTargets(3, {2, 0}, true), (QList<int>{2, 0}));
  EXPECT_EQ(EMailAttachmentTargets(3, {1, 1, 7, -1}, true), QList<int>{1})
      << "duplicates and stale rows are dropped";
  EXPECT_TRUE(EMailAttachmentTargets(0, {0}, true).isEmpty());
}

TEST(EMailViewLayoutTest, CollapsingChangesOnlyWhatIsShown) {
  // The same counts and selection, collapsed and expanded: nothing about the
  // attachments themselves is an input, so nothing about them can change.
  const auto open = Bar(3, 2, true, true);
  const auto shut = Bar(3, 2, true, false);
  EXPECT_TRUE(open.list_visible);
  EXPECT_FALSE(shut.list_visible);
  EXPECT_EQ(open.section_visible, shut.section_visible);
  EXPECT_EQ(open.can_save_all, shut.can_save_all);
  EXPECT_EQ(EMailAttachmentTargets(3, {0, 1}, true).size(), 2)
      << "reopening brings the kept selection back as the target";
}

// ------------------------------------------------------ surface order

TEST(EMailViewLayoutTest, TheNoticeSitsBelowTheBodyAndAttachments) {
  const auto at = [](EMailSurfacePart part) {
    for (size_t i = 0; i < kEMailSurfaceOrder.size(); ++i) {
      if (kEMailSurfaceOrder[i] == part) return static_cast<int>(i);
    }
    return -1;
  };
  ASSERT_NE(at(EMailSurfacePart::kNOTICE), -1);
  EXPECT_LT(at(EMailSurfacePart::kBODY), at(EMailSurfacePart::kATTACHMENTS));
  EXPECT_LT(at(EMailSurfacePart::kATTACHMENTS), at(EMailSurfacePart::kNOTICE));
  EXPECT_EQ(at(EMailSurfacePart::kNOTICE),
            static_cast<int>(kEMailSurfaceOrder.size()) - 1)
      << "last in the view, directly above the Status Panel";
}

// Select Keys: what it ticks, what it asks about, and what it reports missing.

auto Usable(const QString& fpr) -> EMailKeyCandidate {
  return {fpr, 0, true, false};
}

TEST(EMailViewLayoutTest, AnAddressWithOneUsableKeyGetsIt) {
  const auto pick =
      EMailPickRecipientKeys({{u"alice@example.org"_s, {Usable(u"AA"_s)}},
                              {u"bob@example.org"_s, {Usable(u"BB"_s)}}});
  EXPECT_EQ(pick.fingerprints, (QStringList{u"AA"_s, u"BB"_s}));
  EXPECT_TRUE(pick.missing.isEmpty());
  EXPECT_TRUE(pick.ambiguous_offer.isEmpty());
}

TEST(EMailViewLayoutTest, AKeyThatCannotReadTheMessageIsNotOneToTick) {
  const auto pick = EMailPickRecipientKeys({
      {u"expired@example.org"_s, {{u"E1"_s, 2, true, false}}},
      {u"revoked@example.org"_s, {{u"R1"_s, 3, true, false}}},
      {u"disabled@example.org"_s, {{u"D1"_s, 4, true, false}}},
      {u"signonly@example.org"_s, {{u"S1"_s, 0, false, false}}},
      {u"olduid@example.org"_s, {{u"U1"_s, 0, true, true}}},
      {u"nobody@example.org"_s, {}},
  });
  EXPECT_TRUE(pick.fingerprints.isEmpty());
  EXPECT_TRUE(pick.ambiguous_offer.isEmpty());
  EXPECT_EQ(pick.missing.size(), 6);
}

TEST(EMailViewLayoutTest, AKeyExpiringSoonStillCounts) {
  const auto pick = EMailPickRecipientKeys(
      {{u"soon@example.org"_s, {{u"S1"_s, 1, true, false}}}});
  EXPECT_EQ(pick.fingerprints, QStringList{u"S1"_s});
}

TEST(EMailViewLayoutTest, SeveralUsableKeysAreOfferedNotGuessed) {
  const auto pick = EMailPickRecipientKeys(
      {{u"carol@example.org"_s, {Usable(u"C1"_s), Usable(u"C2"_s)}},
       {u"alice@example.org"_s, {Usable(u"AA"_s)}}});
  EXPECT_EQ(pick.fingerprints, QStringList{u"AA"_s});
  EXPECT_EQ(pick.ambiguous_offer, (QStringList{u"C1"_s, u"C2"_s}));
  EXPECT_TRUE(pick.missing.isEmpty());

  // Only the usable ones are offered.
  const auto mixed = EMailPickRecipientKeys(
      {{u"dave@example.org"_s,
        {Usable(u"D1"_s), Usable(u"D2"_s), {u"D3"_s, 2, true, false}}}});
  EXPECT_EQ(mixed.ambiguous_offer, (QStringList{u"D1"_s, u"D2"_s}));
}

// Answers: which keys a reply ticks, from the keys of the message it answers.

TEST(EMailViewLayoutTest, AReplyTicksTheKeyThatSignedTheOriginal) {
  EMailReplyKeys original;
  original.signer_fpr = u"B2"_s;
  original.recipient_fprs = {u"B1"_s};
  // Bob has two keys; the one that signed is the one he uses.
  const auto ticked = EMailPickReplyKeys(
      {{u"bob@example.org"_s, {Usable(u"B1"_s), Usable(u"B2"_s)}}}, original);
  EXPECT_EQ(ticked, QStringList{u"B2"_s});
}

TEST(EMailViewLayoutTest, AReplyTicksTheOneKeyTheOriginalWasEncryptedTo) {
  EMailReplyKeys original;
  original.recipient_fprs = {u"C2"_s, u"OTHER"_s};
  const auto ticked = EMailPickReplyKeys(
      {{u"carol@example.org"_s, {Usable(u"C1"_s), Usable(u"C2"_s)}}}, original);
  EXPECT_EQ(ticked, QStringList{u"C2"_s});

  // A signer key that cannot encrypt is passed over for that.
  original.signer_fpr = u"C1"_s;
  const auto sign_only = EMailPickReplyKeys(
      {{u"carol@example.org"_s, {{u"C1"_s, 0, false, false}, Usable(u"C2"_s)}}},
      original);
  EXPECT_EQ(sign_only, QStringList{u"C2"_s});
}

TEST(EMailViewLayoutTest, AReplyFallsBackToTheAddressAndLeavesDoubtAlone) {
  const EMailReplyKeys none;
  // One usable key: as Select Keys would tick it.
  EXPECT_EQ(
      EMailPickReplyKeys({{u"dan@example.org"_s, {Usable(u"D1"_s)}}}, none),
      QStringList{u"D1"_s});
  // Several and nothing to tell them apart: left for Select Keys.
  EXPECT_TRUE(
      EMailPickReplyKeys(
          {{u"eve@example.org"_s, {Usable(u"E1"_s), Usable(u"E2"_s)}}}, none)
          .isEmpty());
  // Encrypted to two of them: still a guess.
  EMailReplyKeys both;
  both.recipient_fprs = {u"E1"_s, u"E2"_s};
  EXPECT_TRUE(
      EMailPickReplyKeys(
          {{u"eve@example.org"_s, {Usable(u"E1"_s), Usable(u"E2"_s)}}}, both)
          .isEmpty());
}

TEST(EMailViewLayoutTest, AReplyAllCoversEveryAddressButNeverTicksOwnKeys) {
  EMailReplyKeys original;
  original.own_fprs = {u"ME"_s};
  original.recipient_fprs = {u"B1"_s, u"C1"_s};
  const auto ticked = EMailPickReplyKeys(
      {{u"bob@example.org"_s, {Usable(u"B1"_s)}},
       {u"carol@example.org"_s, {Usable(u"C1"_s), Usable(u"C9"_s)}},
       {u"me@example.org"_s, {Usable(u"ME"_s)}},
       {u"BOB@example.org"_s, {Usable(u"B1"_s)}}},
      original);
  EXPECT_EQ(ticked, (QStringList{u"B1"_s, u"C1"_s}));

  // Nothing found: nothing is ticked.
  EXPECT_TRUE(
      EMailPickReplyKeys({{u"x@example.org"_s, {}}}, original).isEmpty());
}

// One rule for every answer: its first show sets the ticks to exactly what it
// derives. Before, a Reply that found nothing and every Forward left the
// previous ticks, and Encrypt filled an empty To from them.
TEST(EMailViewLayoutTest, AnAnswerSetsTheTicksToExactlyItsKeys) {
  EMailReplyKeys signed_by_bob;
  signed_by_bob.signer_fpr = u"B2"_s;
  const QList<EMailAddressKeys> bob = {
      {u"bob@example.org"_s, {Usable(u"B1"_s), Usable(u"B2"_s)}}};
  EXPECT_EQ(EMailAnswerTicks(true, bob, signed_by_bob),
            std::optional<QStringList>(QStringList{u"B2"_s}));

  // A bad signature leaves Bob's two keys a guess: the ticks are cleared,
  // not left at what the last reply ticked.
  const auto unclear = EMailAnswerTicks(true, bob, {});
  ASSERT_TRUE(unclear.has_value());
  EXPECT_TRUE(unclear->isEmpty());

  // A Forward has no addressee and no keys yet: it clears them too.
  const auto forward = EMailAnswerTicks(true, {}, {});
  ASSERT_TRUE(forward.has_value());
  EXPECT_TRUE(forward->isEmpty());

  // Only the user's own key for the address: nothing to tick, so cleared.
  EMailReplyKeys own;
  own.own_fprs = {u"ME"_s};
  const auto to_self =
      EMailAnswerTicks(true, {{u"me@example.org"_s, {Usable(u"ME"_s)}}}, own);
  ASSERT_TRUE(to_self.has_value());
  EXPECT_TRUE(to_self->isEmpty());

  // A new message, or a received one only opened, leaves them alone.
  EXPECT_FALSE(EMailAnswerTicks(false, bob, signed_by_bob).has_value());
  EXPECT_FALSE(EMailAnswerTicks(false, {}, {}).has_value());
}

// A message encrypted to a key group reached its members' keys, and the key
// lookups never return a group: a Reply All ticks the members one by one, and
// the group's own address, which no key carries, adds nothing.
TEST(EMailViewLayoutTest, AnAnswerToAGroupTicksItsMembersNotTheGroup) {
  EMailReplyKeys original;
  original.own_fprs = {u"ME"_s};
  original.recipient_fprs = {u"B1"_s, u"C1"_s, u"ME"_s};
  const auto ticked = EMailAnswerTicks(
      true,
      {{u"team@example.org"_s, {}},
       {u"bob@example.org"_s, {Usable(u"B1"_s), Usable(u"B9"_s)}},
       {u"carol@example.org"_s, {Usable(u"C1"_s)}},
       {u"me@example.org"_s, {Usable(u"ME"_s)}}},
      original);
  EXPECT_EQ(ticked, std::optional<QStringList>({u"B1"_s, u"C1"_s}));
}

TEST(EMailViewLayoutTest, AnAddressAlreadyReachedIsNotAskedAbout) {
  // The shared key is ticked for bob, so carol can read it as well -- in
  // either order.
  const auto pick = EMailPickRecipientKeys(
      {{u"carol@example.org"_s, {Usable(u"SHARED"_s), Usable(u"C2"_s)}},
       {u"bob@example.org"_s, {Usable(u"SHARED"_s)}}});
  EXPECT_EQ(pick.fingerprints, QStringList{u"SHARED"_s});
  EXPECT_TRUE(pick.ambiguous_offer.isEmpty());
}

TEST(EMailViewLayoutTest, AnAddressTwiceIsLookedAtOnce) {
  const auto pick =
      EMailPickRecipientKeys({{u"Alice@Example.org"_s, {}},
                              {u"alice@example.org"_s, {}},
                              {u"bob@example.org"_s, {Usable(u"BB"_s)}},
                              {u"BOB@example.org"_s, {Usable(u"BB"_s)}}});
  EXPECT_EQ(pick.missing, QStringList{u"Alice@Example.org"_s});
  EXPECT_EQ(pick.fingerprints, QStringList{u"BB"_s});
}

}  // namespace

// --- the Mailbox table's verdict --------------------------------------------

namespace {

auto Verified(EMailBadgeState overall, const QString& uid)
    -> EMailVerificationResult {
  EMailVerificationResult result;
  result.state = EMailVerifyState::kVERIFIED;
  result.overall = overall;
  EMailSignatureResult signature;
  signature.fingerprint = "AAAABBBBCCCCDDDDEEEEFFFF0000111122223333";
  signature.uid = uid;
  result.signatures.append(signature);
  return result;
}

}  // namespace

TEST(EMailViewLayoutTest, TheTableNamesWhoSignedAGoodMessage) {
  using S = EMailRowCheck::State;
  const auto good = EMailRowCheckFor(
      Verified(EMailBadgeState::kSIGNED_GOOD, "Alice <alice@x.org>"));
  EXPECT_EQ(good.state, S::kGOOD);
  EXPECT_EQ(good.detail, QString("Alice <alice@x.org>"));

  const auto missing =
      EMailRowCheckFor(Verified(EMailBadgeState::kSIGNED_UNKNOWN_KEY, {}));
  EXPECT_EQ(missing.state, S::kKEY_MISSING);
  EXPECT_EQ(missing.detail,
            QString("AAAABBBBCCCCDDDDEEEEFFFF0000111122223333"));

  EXPECT_EQ(EMailRowCheckFor(Verified(EMailBadgeState::kSIGNED_BAD, {})).state,
            S::kBAD);
}

// Expired, partial, another address: not bad, and not good either.
TEST(EMailViewLayoutTest, TheTableWordsACaveatAsTheBadgeDoes) {
  using S = EMailRowCheck::State;
  const auto expired =
      EMailRowCheckFor(Verified(EMailBadgeState::kSIGNED_EXPIRED, "A"));
  EXPECT_EQ(expired.state, S::kCAVEAT);
  EXPECT_EQ(expired.detail,
            EMailSecurityStatus(EMailBadgeState::kSIGNED_EXPIRED, false).text);
  EXPECT_EQ(
      EMailRowCheckFor(Verified(EMailBadgeState::kSIGNED_MISMATCH, "A")).state,
      S::kCAVEAT);

  // A check that never ran is not a verdict.
  EXPECT_EQ(EMailRowCheckFor(EMailVerificationResult{}).state, S::kERROR);
}

TEST(EMailViewLayoutTest, TheMailboxListIsATableOnlyWhenWide) {
  using M = EMailMailboxListMode;
  EXPECT_EQ(EMailMailboxListModeFor(400, M::kTWO_LINE), M::kTWO_LINE);
  EXPECT_EQ(EMailMailboxListModeFor(kEMailMailboxTableWidth, M::kTWO_LINE),
            M::kTABLE);
  // Between the two thresholds it stays what it was.
  const int between =
      (kEMailMailboxTableWidth + kEMailMailboxTableKeepWidth) / 2;
  EXPECT_EQ(EMailMailboxListModeFor(between, M::kTWO_LINE), M::kTWO_LINE);
  EXPECT_EQ(EMailMailboxListModeFor(between, M::kTABLE), M::kTABLE);
  EXPECT_EQ(EMailMailboxListModeFor(kEMailMailboxTableKeepWidth - 1, M::kTABLE),
            M::kTWO_LINE);
}

TEST(EMailViewLayoutTest, TheMailboxCardGoesBelowWhenNarrow) {
  using P = EMailMailboxCardPlace;
  EXPECT_EQ(EMailMailboxCardPlaceFor(900, P::kBELOW), P::kRIGHT);
  EXPECT_EQ(EMailMailboxCardPlaceFor(500, P::kRIGHT), P::kBELOW);
  const int between =
      (kEMailMailboxCardRightWidth + kEMailMailboxCardRightKeepWidth) / 2;
  EXPECT_EQ(EMailMailboxCardPlaceFor(between, P::kRIGHT), P::kRIGHT);
  EXPECT_EQ(EMailMailboxCardPlaceFor(between, P::kBELOW), P::kBELOW);
}

TEST(EMailViewLayoutTest, TheMailboxFoldersGiveWayWhenNarrow) {
  EXPECT_TRUE(EMailMailboxFoldersFit(900, false));
  EXPECT_FALSE(EMailMailboxFoldersFit(400, true));
  const int between =
      (kEMailMailboxFoldersWidth + kEMailMailboxFoldersKeepWidth) / 2;
  EXPECT_TRUE(EMailMailboxFoldersFit(between, true));
  EXPECT_FALSE(EMailMailboxFoldersFit(between, false));
}

TEST(EMailViewLayoutTest, ANarrowStripDropsTheLastCountsWhole) {
  const QStringList segments = {u"49 messages"_s, u"26 unread"_s,
                                u"2 verified"_s};
  const auto width = [](const QString& text) {
    return static_cast<int>(text.size());
  };
  const auto sep = u" · "_s;
  EXPECT_EQ(EMailFitSegments(segments, sep, 100, width),
            u"49 messages · 26 unread · 2 verified"_s);
  EXPECT_EQ(EMailFitSegments(segments, sep, 30, width),
            u"49 messages · 26 unread"_s);
  EXPECT_EQ(EMailFitSegments(segments, sep, 3, width), u"49 messages"_s)
      << "the first stays, whatever the room";
  EXPECT_TRUE(EMailFitSegments({}, sep, 10, width).isEmpty());
}

TEST(EMailViewLayoutTest, FolderCountsAreShortened) {
  const auto previous = QLocale();
  QLocale::setDefault(QLocale(QLocale::English, QLocale::UnitedStates));
  EXPECT_EQ(EMailCompactCount(0), QString());
  EXPECT_EQ(EMailCompactCount(-1), QString());
  EXPECT_EQ(EMailCompactCount(1044), QString("1,044"));
  EXPECT_EQ(EMailCompactCount(9999), QString("9,999"));
  EXPECT_EQ(EMailCompactCount(32910), QString("32k"));
  EXPECT_EQ(EMailCompactCount(448196), QString("448k"));
  EXPECT_EQ(EMailCompactCount(1234567), QString("1.2M"));
  QLocale::setDefault(previous);
}

TEST(EMailViewLayoutTest, AMixedSelectionIsToggledOnForAll) {
  EXPECT_TRUE(EMailBatchToggleTarget({true, false, true}))
      << "one unread among read ones: Mark as Read reads them all";
  EXPECT_TRUE(EMailBatchToggleTarget({false}));
  EXPECT_FALSE(EMailBatchToggleTarget({true, true}));
  EXPECT_FALSE(EMailBatchToggleTarget({}))
      << "nothing selected: nothing to turn on";
}

TEST(EMailViewLayoutTest, NextUnreadGoesDownThenRoundToTheTop) {
  const QList<bool> rows = {false, true, false, true, false};
  EXPECT_EQ(EMailNextUnread(rows, -1), 1) << "from nowhere: the first";
  EXPECT_EQ(EMailNextUnread(rows, 1), 3);
  EXPECT_EQ(EMailNextUnread(rows, 3), 1) << "past the last: round to the top";
  EXPECT_EQ(EMailNextUnread(rows, 4), 1);
  EXPECT_EQ(EMailNextUnread({false, true, false}, 1), -1)
      << "the only unread one is the current one";
  EXPECT_EQ(EMailNextUnread({false, false}, 0), -1);
  EXPECT_EQ(EMailNextUnread({}, -1), -1);
  EXPECT_EQ(EMailNextUnread(rows, 99), 1) << "a stale row starts at the top";
}

TEST(EMailViewLayoutTest, OnlyMailAfterTheLastVisitIsNew) {
  const EMailVisitMark never;
  EXPECT_FALSE(EMailIsNewSince(never, 7, 100)) << "a first visit marks nothing";

  const EMailVisitMark mark{7, 40};
  EXPECT_TRUE(EMailIsNewSince(mark, 7, 41));
  EXPECT_FALSE(EMailIsNewSince(mark, 7, 40));
  EXPECT_FALSE(EMailIsNewSince(mark, 8, 41))
      << "a re-created folder: its UIDs say nothing about the old ones";
}

TEST(EMailViewLayoutTest, AVisitMarkOnlyMovesForward) {
  const EMailVisitMark mark{7, 40};
  const auto later = EMailVisitAfter(mark, 7, 55);
  EXPECT_EQ(later.uid_validity, 7U);
  EXPECT_EQ(later.uid, 55U);
  EXPECT_EQ(EMailVisitAfter(mark, 7, 12).uid, 40U)
      << "an older page leaves the mark where it was";
  const auto recreated = EMailVisitAfter(mark, 9, 3);
  EXPECT_EQ(recreated.uid_validity, 9U);
  EXPECT_EQ(recreated.uid, 3U);
  EXPECT_EQ(EMailVisitAfter(mark, 0, 99).uid, 40U) << "unknown validity";
  EXPECT_EQ(EMailVisitAfter(mark, 7, 0).uid, 40U) << "an empty listing";
}

TEST(EMailViewLayoutTest, AVisitMarkIsStoredAsText) {
  const EMailVisitMark mark{4294967295U, 12345678901ULL};
  const auto back = EMailDecodeVisitMark(EMailEncodeVisitMark(mark));
  EXPECT_EQ(back.uid_validity, mark.uid_validity);
  EXPECT_EQ(back.uid, mark.uid);
  EXPECT_TRUE(EMailEncodeVisitMark({}).isEmpty());
  for (const auto* bad : {"", "7", "x:1", "7:y", "0:5", "1:2:3"}) {
    EXPECT_EQ(EMailDecodeVisitMark(QString::fromLatin1(bad)).uid_validity, 0U)
        << bad;
  }
}
