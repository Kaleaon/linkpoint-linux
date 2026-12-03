# PR #5 — Group Chat Sessions, Group Notices, Interactive Pending Offer Cards — Linux Parameters

Mirror cycle 82 (Dec 2, 2026). Source: Linkpoint-Android remote main, PR #5 merged
0637ec86 (2026-12-02T20:37:27Z, "feat: group chat sessions, group notices, and interactive
pending offer cards", 13 files, +2467/-108). Full diff saved in the goal hidden_files
`scratch-c82/pr5.diff`. Every number below is transcribed from that diff and from
`GroupAndOffersTest.kt` (667 lines, 5 tests) — nothing is invented.

## 1. What PR #5 does

Group chat becomes a lazily-started, bounded session per group; incoming group lines live
in a per-group history isolated from 1-to-1 IMs; pushed group notices (dialog 32) land in
a newest-first list with one-tap attachment accept/decline; inventory offers, group
invitations, lures, and friendship offers become interactive pending-offer cards with
one-tap accept/decline; event-like notices export to `.ics`.

## 2. The model (trunk ViewerSession.kt / Models.kt / Messages.kt)

### 2.1 Bounds

| Constant | Value | Meaning |
|---|---|---|
| `MAX_ACTIVE_GROUP_SESSIONS` | 16 | Max concurrent active group chat sessions. Opening a 17th evicts the OLDEST (LRU order) with a dialog-18 leave. |
| `MAX_GROUP_NOTICES` | 100 | Max received group notices retained, newest first. |
| `MAX_GROUP_CHAT_PER_SESSION` | 500 | Max lines retained per open group chat session (`takeLast`). |
| `MAX_PENDING_DIALOGS` | 25 | Unchanged (script dialogs; not PR #5). |
| Name-request chunk | 50 | `requestGroupNames` chunks at 50 (1..255 ids per request). |
| Self-echo window | 10,000 ms | Our optimistic outgoing line is not duplicated if the simulator echoes identical text within 10 s. |

### 2.2 Group chat sessions

- **Lazy start.** Zero group sessions start at login (guardrail, tested). A session starts
  when the resident opens a group chat (`startGroupSession`, `lp_group_start_session`).
- **Cap first, UDP fallback.** When the region advertises `ChatSessionRequest`
  (new in `Caps.WANTED`, 2nd after `EventQueueGet`), POST `{"method": "start session",
  "session-id": <group>}` as LLSD; on POST failure, fall back to UDP
  `IM_SESSION_GROUP_START` (dialog 15). Without the cap, send the UDP start directly.
- **Send.** `IM_SESSION_SEND` (dialog 17), addressed to the group, session id = group id.
  Blank text (after trim) and the zero UUID are dropped silently. The outgoing line is
  appended locally as an optimistic entry.
- **Leave.** `IM_SESSION_LEAVE` (dialog 18). Leaving a non-active session only clears
  local state and sends nothing. Also called on `LeaveGroupReply` success while
  connected, and on LRU eviction of the oldest session.
- **Incoming routing.** Dialog 0 (`MESSAGE_FROM_AGENT`) with `fromGroup` + an active
  session, and dialog 17 (`SESSION_SEND`), append to `groupChat[groupId]` — NEVER to the
  1-to-1 `chat` list. Dialog 19 (`MESSAGE_FROM_OBJECT`) stays an object IM.
- **ChatterBox caps events.** `ChatterBoxInvitation`: when the session is already active,
  auto-accept via cap `"accept invitation"` (and append the message if non-blank, unless
  sender/group muted). `ChatterBoxSessionStartReply` / `ChatterBoxSessionEventReply` mark
  the session started. Mute checks (sender + group, `TEXT_CHAT`) gate the invitation path.
- **Reset points.** `groupChat`, `activeGroupSessions`, `groupNotices`, name caches, and
  session order clear on login, logout, and region change (`startedGroupSessions` also
  clears on teleport-region-change).

### 2.3 Group names

- `UUIDGroupNameRequest` (Low 237) / `UUIDGroupNameReply` (Low 238) are NEW: `[U8 count]
  [UUID...]` / `[U8 count][UUID + str1 name]...`. Requests dedup via a requested-set;
  the zero UUID is never requested; blank names are dropped.
- Names resolve from (in order): the name cache, the group list, a `UUIDGroupNameRequest`,
  the invite text (`extractGroupNameFromInvitationText`, §2.6), else the "—" placeholder.
- `AgentGroupDataUpdate` (Low 389, UDP + caps `AgentGroupDataUpdate` event): merges the
  group list (sorted by name, lowercase; zero-UUID groups filtered), resolves names, and
  propagates them to pending invitation cards and notice group names. `AgentDataUpdateRequest`
  (Low 386, AgentData-only body) is NEW — sent after accepting a group invitation.
- `GroupProfileReply` and `DirGroupsReply` also feed the name cache.

### 2.4 Group notices

- **Pushed notice** (dialog 32, `IM_GROUP_NOTICE`): parsed by `parseGroupNoticePayload`
  (§2.5). Guard: a non-group synthetic packet (no `|` delimiter AND bucket < 18 bytes)
  is IGNORED, never rendered. Timestamp = IM timestamp × 1000, else the session clock.
  Newest first, capped at 100.
- **Archived summaries** (`GroupNoticesListReply`, Low 59) live in a SEPARATE map,
  `groupNoticeSummaries` — PR #5 RENAMED the trunk's old `groupNotices` flow; pushed
  notices and archived summaries are different stores. Do not confuse them.
- **Attachment state machine.** `AVAILABLE -> ACCEPTED | DECLINED`, exactly once; the
  verbs no-op unless the state is `AVAILABLE`.
  - Accept: `IM_GROUP_NOTICE_INVENTORY_ACCEPTED` (dialog 33), to the notice's group,
    session id = notice id, binary bucket = destination folder UUID
    (`defaultFolderForAssetType`, §2.7).
  - Decline: `IM_GROUP_NOTICE_INVENTORY_DECLINED` (dialog 34), empty bucket.
- **Compose** (base U-14, already in base): `sendGroupNotice` — IM dialog 32 to the group,
  text `subject|body`, session id zero UUID, bucket = LibreMetaverse attachment LLSD
  (`{item_id, owner_id}`) with an attachment, empty without.
- **List/detail** (base U-14, already in base): `requestGroupNotices` (Low 59 request),
  `requestGroupNotice` (detail, answered by dialog 37), `setGroupAcceptNotices`.

### 2.5 Bucket codecs (Messages.kt — pure, computed for real by the stub)

- **Inventory offer** `[S8 assetType][UUID itemId?]`: empty bucket → asset −1, no object;
  17+ bytes → asset + object (zero UUID = no object). Encode is always 17 bytes.
- **Group invitation** `[S32 feeBE][UUID roleId?][U8 useOfflineCap?]`: < 4 bytes → fee 0;
  5 bytes → fee + offline flag; ≥ 20 bytes → fee + role + optional offline flag; fee
  clamped ≥ 0; zero role UUID = no role.
- **Group notice** `[U8 hasInv][U8 assetType][UUID groupId][itemName\0]`: < 18 bytes → group
  falls back to the sender id, no attachment; zero group UUID in the bucket → sender id.
  Subject/body split: on `|` (both trimmed); else on the first newline within the first
  80 chars; else subject = first 80 chars, body = whole message.
- **UUID bytes**: 16-byte big-endian (`Messages.uuidBytes`), for IM binary buckets.

### 2.6 Offer cards (Models.kt PendingOffer — the interactive surface)

| Kind | Dialog | Accept | Decline |
|---|---|---|---|
| Lure | 22 | (no wire message — the card just closes) | (no wire message; no `TeleportLureRequest` exists) |
| Friend | 38 | `AcceptFriendship` (cards folder) | `DeclineFriendship` |
| InventoryOffer (resident) | 4 | dialog 5 (`INVENTORY_ACCEPTED`) | dialog 6 (`INVENTORY_DECLINED`) + move item/folder to Trash (see guardrail) |
| InventoryOffer (task/object) | 9 | dialog 10 + destination-folder UUID in bucket | dialog 11, NO Trash move |
| GroupInvitation | 3 | dialog 35 + optional cap `"accept invitation"` + local group add + `AgentDataUpdateRequest` (+ `MoneyBalanceRequest` when fee > 0) | dialog 36 + optional cap `"decline invitation"`; group NOT added |

- **Dedup:** an offer with an id already in the list is not added twice.
- **Trash guardrail (tested):** declining a resident inventory offer moves the offered
  item/folder to Trash — UNLESS it is the inventory root or a protected system folder
  (`typeDefault >= 0`), which is NEVER moved or mutated. Asset type 8 (Folder) or a
  folder id → `MoveInventoryFolder`, else `MoveInventoryItem`.
- **Asset-type labels:** 0 Texture, 1 Sound, 2 Calling Card, 3 Landmark, 5 Clothing,
  6 Object, 7 Notecard, 8 Folder, 10 Script, 13 Body Part, 20 Animation, 21 Gesture,
  49 Mesh, 56 Settings, 57 Material, else "Item".
- **Group-name extraction** from invite text (standard SL/OpenSim templates only):
  `invited you to join [a|the] group:\n<name>` or `invited you to join [a|the] [group]
  "<name>"` (straight, curly, or single quotes); else null. Case-insensitive.

### 2.7 Destination folder (defaultFolderForAssetType)

Asset type 8 (Folder) → inventory root; else the first folder whose `typeDefault` equals
the asset type; asset type 49 (Mesh) with no such folder → first folder with
`typeDefault` 6 (Objects); else the inventory root. NOTE the base rule differs —
see BF-5.

### 2.8 .ics calendar export (tools/Ics.kt)

- `looksLikeEventNotice(subject, body)`: true when the text mentions an event word
  (`event|party|dj|live|meeting|class|show|concert|set|slt|am|pm`, or an ISO date) or a
  `secondlife://` SLurl. Whole-word match only: "8pm" does NOT match `\bpm\b` (no word
  boundary between "8" and "p") — the stub is faithful to the trunk regex.
- `fromGroupNotice(notice, now, defaultZone, durationMinutes=60)`: start extracted from
  subject+body — ISO `YYYY-M-D [H:MM]`, US `M/D/YYYY [H[:MM] am|pm]`, or bare
  `H[:MM] am|pm [TZ]` (today, else tomorrow when already past) — else the next upcoming
  hour. Zone: SLT/PST/PDT → America/Los_Angeles; UTC/GMT → UTC; else the default zone.
  Duration clamped to a 15-minute minimum. UID `<notice-id>@linkpoint`. Summary = subject,
  falling back to the group name (unless "—") then "Second Life group notice".
  Description = `Group: <group>\nFrom: <sender>\n\n<body>` (blank parts omitted — note the
  BLANK line between the From: line and the body). Location = first SLurl found.
  Reminder fixed at 15 minutes.
- **Golden (GroupAndOffersTest):** `2026-12-05 20:00 SLT` → `DTSTART:20261206T040000Z`
  (PST = UTC−8 in December), `DTEND:20261206T050000Z`, `LOCATION:secondlife://Mock%20Isle/128/64/40`,
  `TRIGGER:-PT15M`. The `.ics` text is `Ics.build`: CRLF endings, 75-octet folding,
  `PRODID:-//Linkpoint Viewer//Group notices//EN`.
- **Stub limit (documented):** the stub uses fixed PST (−8h) / PDT (−7h) offsets. The trunk
  resolves SLT through `java.time`'s America/Los_Angeles zone, so bare "SLT" is PST in
  winter and PDT in summer. The December golden is exact; a summer SLT vector is a
  real-.so check.

### 2.9 Wire numbers (net/Wire.kt)

| Message | Low |
|---|---|
| `UUIDGroupNameRequest` (NEW) | 237 |
| `UUIDGroupNameReply` (NEW) | 238 |
| `AgentDataUpdateRequest` (NEW) | 386 |
| `AgentGroupDataUpdate` (decode added; number pre-existing in base) | 389 |

Dialog codes: see `LP_IM_DIALOG_*` in `include/linkpoint_base.h`. Naming divergences
vs base: trunk 18 = `SESSION_LEAVE`, base 18 = `SESSION_DROP`; trunk 22 = `LURE_USER`,
base 22 = `REQUEST_TELEPORT` — same numbers, different names. The trunk table is a
SUBSET of base's (base also has 7 `GROUP_VOTE`, 13 `SESSION_ADD`, 14
`SESSION_OFFLINE_ADD`, 16 `SESSION_CARDLESS_START`, 26 `REQUEST_LURE`, 28 `GOTO_URL`).

## 3. Base divergence inventory (verified by direct read of local base-seed, read-only)

Base ALREADY has (U-14 groups, U-24 offers) — the contract reuses these, it does not
re-invent them:

- `requestGroupNotices` / `requestGroupNotice` / `sendGroupNotice` /
  `setGroupAcceptNotices` / `respondToGroupNoticeAttachment` (single call with an
  `accept: Boolean`; same wire 33/34 as the trunk's accept/decline pair).
- `openGroupChat` / `sendGroupChat` / `leaveGroupChat` (UDP-only; leave uses
  `SESSION_DROP` = 18), `acceptGroupChatInvite` / `dismissGroupChatInvite` via the
  `ChatSessionRequest` cap.
- `GroupNotice` / `GroupNoticeSummary` / `GroupChatSession` / `GroupChatInvite` models,
  `GroupCapsProtocol.acceptInvitationBody`, ChatterBox caps events (including
  `ForceCloseChatterBoxSession`, which the trunk does not handle in PR #5).
- `PendingOffer` kinds Lure / Friend / Inventory / GroupInvite / ScriptDialog /
  ScriptPermissions / LoadUrl (base names `Inventory` / `GroupInvite` vs trunk
  `InventoryOffer` / `GroupInvitation`).
- `Ics` build primitives (`date` / `escape` / `fold` / `build` / `fileName`) — same
  output shape as the trunk's (the trunk's `Ics.kt` IS this object plus the PR #5
  additions).

Base follow-ups — the trunk-new pieces the base export must still gain (BF-1..BF-7,
for the base sessions, NOT this repo):

- **BF-1 — UUIDGroupNameRequest/Reply (Low 237/238).** Base `Wire.kt` has no 237/238,
  no `uuidGroupNameRequest` builder, no `UuidGroupNames` incoming. The trunk's
  name-resolution path (chunked 50, dedup set, invite-text fallback) has no base
  equivalent; base resolves names from `AgentGroupDataUpdate` / `GroupProfileReply` only.
- **BF-2 — AgentDataUpdateRequest (Low 386).** Base `Wire.kt` has no 386 and no
  `agentDataUpdateRequest` builder. (Base DOES decode `AgentGroupDataUpdate`, Low 389.)
- **BF-3 — Bounded LRU sessions (MAX 16).** Base `openGroupChat` has no bound, no LRU
  order, no eviction leave. The trunk's `activeGroupSessions` set + `groupSessionOrder`
  + `startedGroupSessions` + cap-first start with UDP fallback is new.
- **BF-4 — Isolated groupChat map (500/session, 10 s self-echo dedup).** Base
  `sendGroupChat` appends group lines to the 1-to-1 `_chat` list (with `sessionId` =
  group id); the trunk keeps a separate `groupChat` map. The C ABI pins the trunk shape.
- **BF-5 — Destination-folder rule.** Trunk `defaultFolderForAssetType`: 8 → root
  immediately; 49 with no typeDefault-49 folder → typeDefault-6 folder; else root.
  Base `im/Offers.destinationFolderId`: root CHILD with the type first, then ANY folder
  with the type, then root — no 49→6 fallback, no 8→root short-circuit. The trunk rule
  is pinned in the contract; reconcile at the base (the practical difference is only
  for Mesh offers with no Mesh folder, and for Folder offers).
- **BF-6 — Notice attachmentState machine.** Base `GroupNotice` has
  `attachment: GroupNoticeAttachment?` and no state field; the trunk adds
  `attachmentState: AVAILABLE/ACCEPTED/DECLINED` and the accept/decline pair
  (`acceptGroupNoticeAttachment` / `declineGroupNoticeAttachment`) over base's single
  `respondToGroupNoticeAttachment(notice, accept)`. Same wire (33/34 + folder bucket);
  the state machine is the new piece. Base `GroupNotice.timestampSec` is seconds;
  trunk `GroupNotice.timestampMs` is milliseconds — the C ABI uses ms.
- **BF-7 — Bucket codecs + Ics.fromGroupNotice + ImDialog naming.** Base has no
  `parseInventoryOfferBucket` / `parseGroupInvitationBucket` / `parseGroupNoticePayload`
  / `encode*` helpers and no `extractGroupNameFromInvitationText`; base `Ics` has no
  `fromGroupNotice` / `looksLikeEventNotice`. Base's `ImDialog` also carries 13/14/16/26/28
  which the trunk's subset omits — reconcile the naming (18 `SESSION_LEAVE` vs
  `SESSION_DROP`, 22 `LURE_USER` vs `REQUEST_TELEPORT`) when the export lands.

## 4. Qt 6 consumption (Linux parameters)

- **Layout.** Groups live in the People/Groups dock (left dock, resizable); group chat
  opens as a Chat-dock tab (same dock as 1-to-1 IMs, separate tab per group, tab label =
  group name, "—" while unresolved); notices live in a per-group Notices panel (newest
  first, max 100 rendered — the session cap, not a UI cap); offer cards render as a
  banner stack above the chat input (one card per pending offer, arrival order), each
  with Accept / Decline buttons; the notice detail sheet shows subject/body/sender/
  timestamp/attachment with Accept / Decline / Export-to-calendar actions.
- **Keyboard-first.** Tab moves between dock → tab list → message list → input;
  Enter sends (Shift+Enter newline in the group input); Esc closes the notice sheet /
  cancels a pending group-target navigation; Ctrl+Enter accepts the focused offer card,
  Ctrl+Backspace declines it (offer cards are never mouse-only). No control is
  mouse-only; every action has a keyboard path.
- **Window.** Resizable desktop window; the chat dock is a `QDockWidget` with a
  user-resizable splitter; group tabs scroll, never clip; the notice sheet is a
  resizable child window, not a modal that blocks the 3D view.
- **Group target.** Opening a group chat from Groups sets the shell-side group target
  (trunk `ViewerHost.groupTarget`): the Chat dock switches to the Groups tab and the
  session starts lazily. This state is shell-side; there is no base symbol for it.
- **.ics share.** Export writes `<summary>.ics` (see `lp_ics_file_name`) to the XDG
  user download location and opens it with the desktop calendar handler (`QDesktopServices`);
  the file is never auto-imported. The event hint (event-like notice) shows the export
  action prominently; other notices show it in the sheet's overflow menu.
- **Config (XDG, `~/.config/linkpoint/`).** Per-account group-chat preferences live in
  the existing per-account settings file: `groups.openTabs` (which group tabs restore
  at login — sessions re-start lazily on open, never auto-join at login), `groups.noticeSound`
  (bool, default on). No password is ever stored; the per-install device id is hashed
  by base, as for login.
- **Accessibility.** Offer cards expose `QAccessible` Button roles for Accept/Decline
  with the offer kind + sender in the accessible name; the group tab list exposes the
  unread count per group; the notice list announces new notices via the live region.
  Reduced-motion (from the XDG setting) disables the offer-card slide-in animation.
- **Mute.** A muted sender or muted group suppresses the ChatterBox invitation path
  and the notice card (session-side rule, not a UI filter).

## 5. Test vectors (all in tools/pr5_group_harness.cpp, 152 checks)

- **S1 constants:** bounds 16/100/500/50/10000 ms, ICS 60/15/15 min, all 24 dialog codes,
  Low 237/238/386/389, cap name `ChatSessionRequest`.
- **S2 labels:** all 16 asset-type labels + unknown → "Item".
- **S3 inventory bucket:** empty → (−1, none); `[7]` → Notecard, no object; encode(6, ITEM)
  17 bytes + round-trip; bad UUID / short buffer rejected.
- **S4 invitation bucket:** empty/4-byte/5-byte forms; encode(250, ROLE, 0) 21 bytes +
  round-trip (trunk paid-invite golden, fee L$250); fee −1 clamps to 0; zero role → no role.
- **S5 notice payload:** `|` split; newline split ≤ 80 chars; 80-char fallback; encoded
  bucket round-trip (Landmark "Rooftop Stage LM"); bucket < 18 → sender fallback; zero
  group in bucket → sender fallback.
- **S6 name extraction:** colon form ("Open Sandbox Crew"), quoted form ("Builders
  Guild"), `the group 'Sailors Club'`; no phrase → not found.
- **S7 UUID bytes:** `11111111-2222-3333-4444-555555555555` → big-endian bytes.
- **S8 .ics:** `looksLikeEvent` true/false (+ the "8pm" word-boundary trap); the trunk
  notice golden (`DTSTART:20261206T040000Z`, `DTEND:20261206T050000Z`, UID, location,
  description with the blank line, `TRIGGER:-PT15M`, CRLF); US date
  (`12/25/2026 9pm SLT` → `20261226T050000Z`); bare time (`8pm SLT` → next 20:00 SLT);
  no date → next hour; duration clamp to 15 min; file names.
- **S9 session verbs:** all 24 return `LP_NOT_LINKED` vs the stub.

## 6. Traps (do not "fix" these)

- T1 — The old `groupNotices` flow was RENAMED to `groupNoticeSummaries`; pushed notices
  (`groupNotices`) and archived summaries are different stores. Never merge them.
- T2 — Dialog 18 is `SESSION_LEAVE` in the trunk, `SESSION_DROP` in base. Same number.
  Do not "correct" one to the other; the contract pins the trunk name and notes the base name.
- T3 — A lure decline sends NO wire message. Do not invent a `TeleportLureRequest`.
- T4 — A declined system folder / root is NEVER moved to Trash. The guardrail is the
  point of the test; a "helpful" move is data loss.
- T5 — Group messages must NEVER leak into the 1-to-1 IM list or the chat transcript
  (tested: `s.chat.value.none { it.text.contains("Friday Rooftop Set") }`).
- T6 — The notice timestamp is the IM timestamp × 1000 (seconds → ms), else the clock.
  Do not store seconds in the ms field (base does store seconds — see BF-6).
- T7 — `fromGroup` on SENDS stays false (LibreMetaverse rule, base `groupChatIm` KDoc);
  the simulator marks the redistributed copies. The trunk's `instantMessage` gained a
  `fromGroup` parameter for this; the C ABI does not expose it (session-internal).
- T8 — The 6-cap is NON-deferred-only — no wait, that is E-3. PR #5's own cap trap:
  the 16-session cap evicts the OLDEST, not the least-recently-used by message time —
  LRU order is open order (`groupSessionOrder`), refreshed on re-start.
- T9 — A group invitation with `useOfflineCap` POSTs "accept invitation" / "decline
  invitation" to `ChatSessionRequest` IN ADDITION to the UDP dialog 35/36. Both paths
  happen; neither replaces the other.
- T10 — The `.ics` description's blank line is load-bearing (the trunk builds it with
  `if (isNotEmpty()) append('\n')` after the From: line). Do not "tidy" it away.

## 7. Live legs (wait on the .so + a live session + a group — Joe-gated)

- **L-PR5-1 — Group chat round-trip.** Join a group on the local OpenSim, open its chat
  (lazy start, cap POST or UDP 15), send a line (dialog 17), receive a line (dialog 17),
  verify isolation from 1-to-1 IMs, verify the 16-cap eviction with a 17th group.
- **L-PR5-2 — Notices.** Inject/push a notice with attachment, verify the card, accept
  (dialog 33 + Landmarks-folder bucket), decline a second (dialog 34), verify the state
  machine blocks a second answer.
- **L-PR5-3 — Offers.** Inventory offer accept (dialog 5) / decline (dialog 6 + Trash
  move, system-folder guardrail); task offer (dialogs 10/11); group invitation accept
  (dialog 35 + group appears in the list) / decline (dialog 36, group absent).
- **L-PR5-4 — .ics export.** Event notice → `.ics` file with the golden DTSTART; open
  in the desktop calendar handler; verify the 15-minute reminder.
- **L-PR5-5 — Names.** `UUIDGroupNameRequest` round-trip for an unknown group id;
  invite-text extraction for a group whose name the grid never sent.

## 8. Deliberately NOT covered

No Qt symbols in the contract; no `groupTarget` base symbol (shell-side); no
ChatterBox dismiss verb (trunk has none); no typing-indicator symbol (dialogs 41/42
explicitly unshown); no SESSION_ADD/OFFLINE_ADD/CARDLESS_START (BF-7); no mute-list
symbol (session-internal); no per-account notice file (session memory only); no SLT
zone-database symbol (stub pins the December golden with fixed offsets); no
Filament/renderer symbol; no inventory-fetch symbol for the destination folder.
