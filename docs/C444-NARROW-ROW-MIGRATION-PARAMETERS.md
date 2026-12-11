# C444 — PR68 first narrow-row migrations, residual (Linux parameters)

Mirror cycle 444 (Dec 11, 2026). Target: Android PR68 merge
`dfa9fe26c89cfcc237f3cf00268e6c686547a6d5` (parents
`0cb89702` + `59773f46`, 6 files +710/-58), read exact via
the PAT route (`gh.py` GET, `GH_LIMIT=1000000`, uppercase).

## Credited, not re-mirrored

Cycle 428 already landed the SafeListItem measure budgets,
the widened raw-ListItem ban, and the e2584fd5 sweep on
Linux (C428 C ABI + `docs/C428-SAFE-LIST-ITEM-PARAMETERS.md`).
This cycle mirrors only the PR68 residual 428 did not cover:
the seven first-migration rows and the original layout-test
cases. No budget or ban logic is duplicated.

## What Android did (pinned, residual)

- Chat Messages: headline `name` / `name · Blocked`,
  SemiBold, gained maxLines 1 + Ellipsis; supporting
  `last.text` maxLines 1 gained Ellipsis; trailing
  TextButton only when `other != null && other != selfId`.
- Chat Groups: leading Groups icon; headline
  `g.name.ifBlank { "—" }` SemiBold gained 1-line Ellipsis
  (supporting preview already 1-line Ellipsis); trailing
  chip Row (spaced 6dp: `N notice(s)` secondaryContainer,
  `Live` primaryContainer Bold, labelSmall, radius 6dp,
  padding 6x2dp) became **null** when
  `noticeCount == 0 && !isActive`, freeing content width.
- Info Objects: multi-action trailing Row moved to
  `bottomContent` — fillMaxWidth, horizontalScroll,
  padding start/end 16dp bottom 8dp, spaced 8dp (was 6dp);
  Touch/Sit labels (`touchName`/`sitName` blank → verb)
  gained 1-line Ellipsis; buttons keep 48x48dp minimums.
  Headline/supporting line counts are not pinned by the
  PR68 patch and are recorded as -1, not guessed.
- More Contacts: headline 1-line Ellipsis; supporting
  (note + joined link labels, ` · `, fallback
  `No note or links`) maxLines 2 gained Ellipsis; trailing
  Row unchanged.
- More Blocked: headline + supporting (maxLines 1) gained
  Ellipsis; trailing unmute OutlinedButton unchanged.
- People Friends: headline `f.name ?: "—"` and supporting
  status label gained 1-line Ellipsis; leading box kept;
  action Row moved to bottomContent — fillMaxWidth,
  horizontalScroll, padding start 32dp end 12dp.
- People Radar: headline `a.name ?: "—"` Bold iff selected
  gained 1-line Ellipsis; supporting detail maxLines 2 +
  Ellipsis; `ListItemDefaults.colors` became
  `containerColor` = secondaryContainer alpha 0.45 iff
  selected else Transparent; action Row moved to
  bottomContent — fillMaxWidth, horizontalScroll,
  padding 8dp horizontal / 2dp vertical.
- Original test cases: `vulnerableScreensUseSafeListItem
  AndPreserveTestTags` (People/Chat/More: no raw ListItem
  + SafeListItem present; Info: SafeListItem present only,
  raw absence NOT asserted — asymmetry pinned; tag sets
  friend_offer_tp_/friend_request_tp_/friend_remove_/
  friend_block_/radar_row_/radar_row_tp_/radar_block_,
  group_chat_item_, contact_open_profile_/blocked_unblock_,
  objects_row_/objects_touch_/objects_stand_/objects_sit_)
  and `noMaterial3ListItemInAppUsesRowInsideTrailingContent`
  (raw `ListItem(` whose balanced-paren block contains
  `trailingContent` and `Row\s*[({]` anywhere — naive
  scan: strings/comments not skipped, `MyRow(` matches,
  unbalanced block collapses clean; superseded by the
  C428 widened ban, pinned here as the original rule).

## Linux translation + decisions

- D-C444-1: no Qt list/delegate surface exists in `src/`
  yet (LoginDialog/SessionController/main only), so this
  lands as a pure C ABI contract + stub resolvers +
  harness, honestly labelled contract-only. No
  Qt/session/socket verb.
- D-C444-2: the future Qt 6 delegate (QListView +
  QStyledItemDelegate, mouse + keyboard, resizable
  window) expresses elision via QFontMetrics eliding at
  the C428 content budget (budget clamps >= 0, never
  negative — #46), maxLines via the lines plan, and
  multi-action rows via a bottom horizontal QScrollBar
  strip with the pinned per-row padding/spacing, so
  headline/supporting text keeps full row width.
  Conditional trailing slots (chat button, group chips)
  are omitted entirely when absent, not zero-width.
- D-C444-3: Compose dp/text styles do not copy over;
  logical px + Qt font roles, same numeric values until
  a design pass says otherwise. Radar selected alpha
  0.45 is pinned as 450 milli.
- D-C444-4: base untouched (U-67); row specs are a base
  candidate (shared row catalogue), not a base landing.
- D-C444-5: testTag prefixes map to Qt objectName
  prefixes for the future delegate; the tag audit is the
  guard analogue until Qt rows exist to scan.
- D-C444-6: C428 budgets/ban credited; this closes the
  PR68 residual on Linux at contract level.

## Catch-up (not mirrored)

Qt delegate wiring for chat/groups/objects/contacts/
blocked/friends/radar rows; live narrow-window/large-font
leg; base .so link; Qt 6 build proof.
