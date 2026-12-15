# C638 — Friends narrow-panel header + segmented panel-width scroll (Linux parameters)

Mirror cycle 638 (Dec 15, 2026). Android origin
8003e9d5..22137145 (2 commits, 2 files, +145/-132 net, exact
via PAT compare): c2e53bad "fix(friends): stack own-name
header, scroll tabs on narrow panels (#853)" and 22137145
"test(friends): drop source-scraping regression test (#853)".
Apple c0c125db..731aaa60 (s1338) is Appetize compile fixes
only — DockedAreaSearchPanelHost body split and
SocialChatStore.sendChatLine ungated (macOS returns
.notConnected until SessionBridge wiring lands, not faked);
explicitly nothing to mirror, and no Linux chat behaviour is
invented from it.

## Origin semantics (#853, Vince on 2.0.490)

- Friends header: the weighted own-name Text beside the
  CONFERENCE / My Profile actions was starved to ~1 character
  on a narrow panel, wrapping one letter per line and pushing
  the list halfway down. Fix is unconditional stacking: name
  full panel width on its own line (maxLines 1, ellipsis,
  testTag `friends_self_name_header`), actions flow underneath
  (ThemedFlowActionRow, h/v spacing 8), header padding 12x8,
  column spacing 8, matching RadarScreen.
- Segmented bar: scroll decision gains panel width
  (BoxWithConstraints, maxWidth < 360dp) beside the existing
  scrollable / PIVOT / adaptive-window terms, so filter tabs
  beside the nav rail keep whole labels instead of
  ellipsizing. Scroll items min 64x48 unweighted with
  selected/focused bring-into-view; non-scroll items
  equal-weight, min height 48.
- 22137145 drops the source-scraping regression test (the
  guardrail caps substring checks); the fix stands on
  behaviour. Linux checks this cycle are behavioural policy
  checks, not source scans.

## Linux translation (Qt 6 desktop parameters, not a copy)

A docked Qt panel beside a nav rail is the same narrow-panel
case on desktop: window width says nothing about panel width.
Before this cycle `resolveSeg` scrolled only on
scrollable/PIVOT and no friends-header plan existed.

- D-C638-1: header stacked unconditionally; name full panel
  width, one line, elide-right, never a weighted sibling of
  the actions; actions flow underneath (8/8 spacing, 12x8
  padding, 8 row spacing); blank name falls back to the
  localized title key `people.friends.title` (Android's
  hardcoded "Friends" not copied); objectName
  `friends_self_name_header`.
- D-C638-2: segmented scroll iff scrollable, PIVOT,
  adaptive-compact, or panelWidth < 360 logical px (359
  scrolls, 360 does not on width alone); unknown/non-positive
  panel width fails safe to scroll; the shell measures the
  panel widget, never the top-level window.
- D-C638-3: scroll mode keeps labels whole (unweighted,
  min 64x48, no elision, selected + keyboard-focused item
  scrolled into view for mouse/keyboard/AT-SPI); non-scroll
  equal-weights items (min height 48) as before.
- D-C638-4: defect-class plans refused by name (weighted
  name sibling, multi-line name, inline actions,
  window-width decision, ellipsized scroll labels, weighted
  scroll items), header verdicts first.

## Pending (honest, not faked)

Qt 6 / moc app compile and the base linux .so (U-66) remain
pending; `FriendsNarrowPanelPolicy.h` is the Qt-free policy
the docked Friends panel and segmented bar consume. #776
untouched. No protocol behaviour invented.
