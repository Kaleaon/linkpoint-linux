# C357 — activeContent dispatcher (the Apple mount decision)

Mirror cycle 357 (Dec 9, 2026). Android a60b1d1c
("feat(viewer): add new UI layout packs and movement
preferences", v2.0.0.106 "Linkpoint 2.0.4", LIVE; remote
Android main d7557524; parent
cea65f1af32c09f2a428309244150adcc2b96224).

Scope: the `activeContent` dispatcher in Root.kt
(:222-:288) + the Tab enum (:62-:69) + the mount inputs
each screen reads from the host (PeopleScreens.kt
RadarScreen :462-:488/:794-:829, MoreScreens.kt
MoreScreen :212-:241/:300-:311). All line numbers are
head-blob lines; blobs SHA-1-verified locally this cycle:
Root.kt head 18fa1635f1171abffbc2b5e452f6180025ac969a
(2401 lines, 110,022 B); PeopleScreens.kt head
4f540701fcd24eb4fc0d0ec661bd0d05b0dad377 (1182 lines,
61,276 B); MoreScreens.kt head
4af3a13174960ac511ec1173c9be0203259113f9 (1294 lines,
63,386 B). All three re-fetched FRESH via gh_fetch.py
--blob this cycle. The Android parity spec does NOT
exist — this doc pins the source directly, as cycles
347/348/349/350/351/352/353 did.

## 0. The gap this closes

Cycle 353 landed the chrome -> shell dispatch (which
shell frames the content). It did NOT land the tab ->
screen dispatch (which screen IS the content): grep over
the header before this cycle found no LpTab / tab ->
screen symbol anywhere. The six-arm activeContent
dispatcher, the content-slot rule and the per-mount
host-input table had no contract symbol. This section
lands exactly that — the dispatcher, not the screens
(their internals are cycles 1/343/351/352 and the
radar/map/chat contracts).

## 1. The dispatcher (Root.kt :222-:288)

`activeContent` is a `movableContentOf` keyed by host:
`movableContentOf { currentTab: Tab, isZen: Boolean,
toggleZen: () -> Unit -> ... }`. Movable content
preserves each screen's internal state — and
WorldScreen's live Filament WorldRenderer — across ANY
layout pack swap, tab swap, split-cockpit toggle or
rotation. The dispatcher owns, in order:

1. **Banners, when !isZen:** OffersBanner always;
   AutoPilotStatusBanner on every tab EXCEPT RADAR
   (`currentTab != Tab.RADAR`); then
   ScriptPermissionBanner + ScriptDialogCard.
2. **The content box** (`weight(1f)`): split cockpit
   when `currentTab == WORLD && !isZen && availWidth
   >= 840.dp && splitCockpitEnabled` (world 0.64f +
   AdaptiveSplitCockpitPane 0.36f); otherwise a full box
   holding the background world viewport when
   `currentTab != WORLD && keepWorldReady`, then the
   six-arm switch:

   | Tab | Screen |
   |---|---|
   | CHAT | ChatScreen(host) |
   | PEOPLE | FriendsScreen(host) |
   | RADAR | RadarScreen(host) |
   | MAP | MapScreen(host) |
   | WORLD | worldViewport(true, isZen, toggleZen) { tab = Tab.CHAT } + split-cockpit expand button when !isZen && availWidth >= 840.dp && !splitCockpitEnabled (48 dp, testTag `split_cockpit_expand`) |
   | MORE | MoreScreen(host) |

3. **Trailing, always:** ErrorRecoveryModal(host,
   onNavigateFallback = { tab = it }) +
   TeleportModalSheet(session).

Every screen takes host only. The WORLD arm is the
worldViewport movable content, not a screen composable
(D-C357-1).

## 2. The content-slot rule (D-C357-2)

The shells take ONLY a content slot (Root.kt
:297/:322/:338/:355/:372/:389/:406/:423/:440/:457/
:474/:491 — all twelve arms identical):

```
content = activeContent(tab, false) { zenMode = !zenMode }
```

plus the same 12 arguments (title / subtitle / balance /
selectedTab / isWide / snack / host / onSelectTab /
onOpenBalance / onOpenMyProfile / onOpenAppearance /
onLogout). A shell NEVER mounts a screen itself; the
dispatcher owns the tab -> screen switch.
`lp_active_content_screen_mounted_by_dispatcher` pins
it: 1 for every one of the six tabs.

Qt consumption: a `QStackedWidget` (or a switch on the
active tab) selecting one of six screen widgets; the
shell widgets take only a content slot — the Qt shell
must not mount a screen widget itself. The movable-content
state-preservation property has no Qt equivalent to fake:
Qt widgets keep their own state across tab swaps by
construction; do NOT build a movable-content emulation.

## 3. Zen mode (Root.kt :291-:300, D-C357-11)

When `zenMode && tab == WORLD` the app renders its own
Scaffold with `activeContent(tab, true) { zenMode =
false }` — zero window insets, no shell at all. The
shell arms always call `activeContent(tab, false)`.
`lp_active_content_zen_scaffold` is 1 iff tab == WORLD
&& zen.

## 4. Breakpoints (D-C357-3)

- **Wide breakpoint: maxWidth >= 680 dp** (Root.kt
  :303) is the wide (rail) form — already pinned by
  cycle 353 (`lp_designpackshells_wide_breakpoint_dp`);
  this section REUSES it, no new breakpoint symbol.
  The harness re-pins it as non-regression.
- **Split-cockpit breakpoint: availWidth >= 840 dp**
  (Root.kt :240), WORLD-only, a SEPARATE predicate
  (`lp_active_content_split_cockpit`). Split weights:
  world 0.64, pane 0.36. Expand button: 48 dp min size,
  testTag `split_cockpit_expand`.

Linux mapping: dp converts by device-pixel-ratio
(D-C353-2); the Qt shell measures window width in dp
the same way.

## 5. keepWorldReady (Root.kt :240/:257-:259, D-C357-6)

When `keepWorldInBackground && worldVisited`, the world
viewport stays mounted (invisible, isWorldVisible =
false) behind every non-WORLD tab so the renderer is
never torn down; its focusChat sets tab = CHAT.
`lp_active_content_keep_world_ready` is 1 iff
keepWorldInBackground && worldVisited && currentTab !=
WORLD. The predicate is pure; the mount itself is Qt
shell behaviour. On Linux the Filament view is not built
yet — the predicate pins the rule the Qt shell will
follow when it is.

## 6. worldViewport (Root.kt :201-:214)

`movableContentOf` keyed by host, re-keyed by
renderEngineBackend (Filament <-> OpenGL ES swaps tear
the engine + SurfaceView down cleanly):
WorldScreen(host, isActive, zenMode, onToggleZen,
onFocusChat, onOpenGraphicsSettings = {
openSettingsRequested = true; tab = Tab.MORE }).
No WorldScreen internals symbol here — cycle 346 owns
the movement dispatch; the renderer is a later chunk.

## 7. Per-mount host inputs

### 7.1 RADAR (PeopleScreens.kt :462-:488, :794-:829)

RadarScreen(host) reads from the host/session:

| Input | Source |
|---|---|
| nearby avatars | host.session.nearby |
| self point `me` | region?.position |
| friends / mutedIds | host.session.friends / mutedIds |
| autoPilot | host.session.autoPilot |
| yaw | host.session.bodyYawRadians — yawDeg = **-**toDegrees(bodyYawRadians) (:796, D-C357-4) |
| heading cone | 50 deg FOV wedge, yawDeg +/- 25 deg (:794-:806), drawn from the self point |
| showMapBackdrop | rememberSaveable, default **true** (:486) |
| tapToTeleportMode | rememberSaveable, default **true** (:487) |
| navChrome + crtEnabled | dress the scope (R3 pinned scope backdrop + shape / surface / border per chrome) |

radarSummary = RadarAccessibility.summarizeRadar(nearby,
me). The radar internals (avatars, compass, teleport,
landmark actions) are the radar contract — this section
pins only the mount inputs: the yaw conversion, the
cone wedge and the two toggle initials.

### 7.2 MORE (MoreScreens.kt :212-:241, :300-:311)

MoreScreen(host) reads:

| Input | Source |
|---|---|
| presence | host.session.presenceConfig — dot + label ride the cycle-343 contract (ONLINE primary / AWAY tertiary / BUSY error) |
| resident title | host.activeAccountLabel() — the cycle-341 saved-account label; PIP_BOY brackets + uppercases it ("[ LABEL ]", :304-:308) |
| openSettingsRequested | drives the hub into SETTINGS (returnScreen = null, :215-:222) |
| hubSpacing | SettingsThemeStyle.listSpacing(layout) (R1, coerced by lp_more_hub_spacing) |

No new label / presence symbol here (D-C357-7) — the
More mount consumes cycles 341/343. The PIP_BOY bracket
+ uppercase rule is pinned in this doc, not a symbol.

### 7.3 CHAT / PEOPLE / MAP

ChatScreen(host), FriendsScreen(host), MapScreen(host)
take host only — no per-mount inputs beyond the session
the host already carries.

## 8. Decisions (see the header for the full list)

D-C357-1 dispatcher is a pure tab -> screen table;
WORLD arm is worldViewport, not a composable.
D-C357-2 content-slot rule — shells never mount a
screen. D-C357-3 wide breakpoint 680 dp reused from
cycle 353; 840 dp is its own WORLD-only predicate.
D-C357-4 radar yawDeg = -toDegrees(bodyYawRadians);
cone 50 deg, yawDeg +/- 25. D-C357-5 radar toggle
initials are both 1. D-C357-6 keepWorldReady predicate.
D-C357-7 MORE consumes cycles 341/343, no new symbol.
D-C357-8 forward/back untouched — no movement symbol;
fwd and turn stay SEPARATE int32 fields in
LpMovementInput; no style-change call site, so the
D-C350-6 NEUTRAL-reset rule is restated, not re-landed.
D-C357-9 V-910.1 stands — LCARS chat-bar input
20/10/20/10 + feed 16/8/8/8 re-pinned as non-regression.
D-C357-10 banners are dispatcher-owned (auto-pilot
banner hidden on RADAR); ErrorRecoveryModal +
TeleportModalSheet are trailing, always mounted.
D-C357-11 zen scaffold iff WORLD && zen. D-C357-12
fixed buffers are the ABI bound.

## 9. What is NOT in this contract

No ChatScreen / FriendsScreen / RadarScreen / MapScreen /
MoreScreen internals symbol; no WorldScreen internals
symbol; no split-cockpit pane symbol
(AdaptiveSplitCockpitPane is shell UI); no banner symbol
(OffersBanner / AutoPilotStatusBanner /
ScriptPermissionBanner / ScriptDialogCard are
dispatcher-owned composables, their contents already
contracted); no ErrorRecoveryModal / TeleportModalSheet
symbol; no Qt widget / Filament / renderer symbol; no
setMovement dispatch symbol. ZERO counted session verbs
in this section — every mount takes the host the shell
already holds.

## 10. Verification

`tools/activecontent_harness.cpp` (120 checks) +
stub extension; compiles clean with
`g++ -std=c++17 -Wall -Wextra`, zero warnings, and runs
against the labelled stub. The pure companions are
computed FOR REAL by the stub. Full suite re-run and
per-harness [ok] diff vs the cycle-356 baseline
(16,144 [ok] across 137 harnesses) in docs/VERIFICATION.md.
Local OpenSim liveness: HTTP 404 on http://127.0.0.1:9000/
= grid listening.

PENDING (honest, not faked): Qt 6 build (no Qt 6 on VM);
base .so link (no C ABI export yet — this section is
pure dispatch tables, so nothing here waits on the
export except the eventual Qt widgets consuming it);
live leg (tab swaps preserving screen state, split
cockpit at 840 dp, keep-world-ready behind non-WORLD
tabs, radar yaw cone vs a live session) waits on Qt 6
+ the future shell UI. D-C353-12 (R2 predicate UNSET
divergence) is still queued for the R2 contract,
untouched by this piece.
