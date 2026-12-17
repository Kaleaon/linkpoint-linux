# C698 — Bounded switcher overflow (Linux parameters)

Mirror cycle 698. Source: Android PR #1563 (merge `7c463ad8`),
"Fix post-PR-#1272 ThemedFlowActionRow overflow/scroll
regressions and migrate new horizontalScroll strips"
(20 files: AreaSearch, ChatScreen, EstateAdminTabs,
PostDisconnectChatSheet, PresenceAndLogsUi, WorldTouchCockpit,
11 locale string files, 3 test files). Linux had only the
c498 flow-wrap policy; no bounded-switcher partition, so a
long switcher strip could overflow/clip a resizable window.

## D-C698-1 — Switcher partition

`partitionSwitcher(total, active, maxInline=6)` is Android
`partitionImSwitcherIndices` verbatim: empty → empty;
`maxInline<=0` or `total<=maxInline` → all inline; else the
first 6 inline, an active index beyond the cap replaces the
last inline slot (positional, not sorted — Android vector
9/active 7 → inline `[0,1,2,3,4,7]`, overflow `[5,6,8]`),
overflow is the remainder in original order. Applied to the
IM switcher (pre-existing), the group switcher (new: 8
groups → 6 inline chips + overflow, selected chip now
reflects the open group) and both post-disconnect strips
(new: selecting an overflow thread pins it inline, marked
selected).

## D-C698-2 — Chat-log channel partition

`partitionChannels` is Android
`partitionChatLogChannelIndices` verbatim: the All channel
and the selected channel are both pinned inline; each
pinned index outside the first-6 window replaces the last
inline slot that is not itself pinned (both-beyond-cap
vector: inline size 6 containing All + selected, overflow
`[4,5,6]`).

## D-C698-3 — Overflow trigger, surfaces, labels

Five surfaces (IM, group, post-disconnect IM/group, chat-log
channels) with objectNames = Android testTags and localized
"More … (%1$d)" keys (`chat_im_switcher_more_cd`,
`chat_group_switcher_more_cd`,
`login_disconnect_chat_im_threads_more_cd`,
`login_disconnect_chat_group_threads_more_cd`,
`chat_logs_channels_more_cd` — this PR localized the last
hardcoded English one). The trigger exists only when
overflow is non-empty and its accessible label always
carries the count. Blank names fall back to "—" in chip and
overflow entry alike; active-session icon state is
preserved into overflow entries; labels are never dropped.

## D-C698-4 — Flow migration, single scroll, elide

Chip/button strips wrap, never horizontal-scroll; only the
11 documented non-chip Android sites keep horizontalScroll
(allowlist guard). Migrated here: estate access list kinds
(h-spacing 8), cockpit tab strip (6/6, padding 8×6), camera
trackpad actions (defaults). AreaSearch is one vertical
scroll region containing search + filter chips + results —
they scroll together, no nested horizontal scroll, target
row ensure-visible at 320 wide / 200% font scale. A chip
label elides only past its bound, with the full label kept
in toolTip + accessibleName.

## Linux parameters

Qt 6: checkable QToolButtons in a flow QLayout (c498),
overflow QMenu behind the "More … (n)" QToolButton, resizable
multi-window docks, mouse + keyboard (Tab = inline order
then trigger, Left/Right within strip, Esc closes menu and
returns focus to trigger), AT-SPI names from the catalogue.
No horizontal scrollbar on any switcher strip; excess
entries go to overflow, excess width wraps — nothing clips.

## Pending (honest)

Qt6/moc strip mount + base .so session feed U-66
contract-only; arm64 full suite CI pending; #776 untouched.
No protocol behaviour invented — caps, partition order,
object names and label keys are Android's verbatim.
