# O2 docked session window — Linux parameters

Mirror cycle 125 (Dec 4, 2026): linkpoint-pc remote main ee11e998
("O2 docked session window — Swing adapter over the O1 layout
model + SelfTest vectors V-O2-1..V-O2-12", local eb41fed).
Source: `app/src/main/kotlin/app/linkpoint/pc/layout/swing/PcDockedWindow.kt`
(NEW +604), `PcLayoutModel.kt` +7 (floatRect gated on open),
`Main.kt` +159/− (wiring + raisePanel fix), `AppConfig.kt` +10
(`layout.docked.enabled` flag), `SelfTest.kt` V-O2-1..V-O2-12.
The O1 layout model was mirrored to Linux in cycle 122 (C ABI
contract + parameters + harness) — this doc builds the O2
adapter contract on that.

Updated by mirror cycle 137 (Dec 4, 2026): linkpoint-pc
remote main `e044a841` flips the docked default to ON
(parse `!= "false"`), opens the docked session window
maximised, and feeds live resizes into the model — see §2a,
§15 (V-O2-1 re-pinned, V-O2-13/V-O2-14), §16 (L-O2-9/L-O2-10),
§17 and §18.

## 1. What O2 is

O2 replaces the session window's tab strip with the docked root
when the `layout.docked.enabled` flag is on: the 3D view as the
BASE layer, side docks left/right, Chat at the bottom, the
minimap corner, floating dialogs for Offers/Settings/Camera/
Voice, and a MORE · LEGACY strip for panels that have not
migrated yet in O4. The model package stays toolkit-free; the
adapter only decides CONTAINERS — which component lives in
which dock, which floats, which sits in the strip — and
re-parents components between those containers as the model
state changes (D-O2-3, D-O2-11). It never constructs panels:
Main.kt builds every tab component exactly as today and hands
the adapter a builders map (id → builder) plus display titles.

The Linux shell mirrors the adapter as the C ABI contract in
`include/linkpoint_base.h` (the O2 section): the pure decision
functions the Qt 6 shell needs to build the same window.
The live Qt widgets are shell-side; the contract pins the
decisions they must follow.

## 2. The flag

`layout.docked.enabled`, default ON since the 2026-12-04
modernization programme (Joe's order: "fix and modernize
all of linkpoint-pc") — the world-first docked window is
the default experience, and the tabbed window stays
reachable by unchecking the Settings toggle (an explicitly
stored "false" is honoured forever; only a missing key
defaults to docked). Before that commit the default was
OFF (scope §9: the overhaul never strands Joe without a
working viewer). Read once, at session-window build time;
toggling takes effect at the next login, never mid-session
(O2 D-O2-1/D-O2-2). The Settings tab owns the only in-app
checkbox for it; there is no command-line override.

Linux: the flag lives in the app config
`~/.config/linkpoint/linkpoint.conf` as the
`layout.docked.enabled` key. Parse is Kotlin `!= "false"`:
only exactly `"false"` is off; a missing key loads true
(`lp_layout_docked_enabled_parse`, `lp_layout_docked_enabled_serialize`).
Before the modernization the parse was `== "true"`.

## 2a. Maximised open + live resize (modernization 2026-12-04)

In docked mode the session window opens MAXIMISED — the
3D world is the base layer and fills the screen,
Firestorm-style (`lp_layout_docked_open_maximised`:
1 iff docked is enabled). The tabbed fallback keeps the
historic 880×560 centred open
(`LP_LAYOUT_DOCKED_FALLBACK_WIDTH/HEIGHT_DP`). The
maximised open is a default, not a stored state — it is
not persisted.

The docked root's resize listener feeds the real size into
the model (`lp_layout_docked_resize_viewport`, the PC's
V-O2-12, V-O2-13 here): a resize is a model transition
like every other gesture (D-O2-11) — panels keep their
slots/sizes, float rects are re-clamped by the render
path, and the new viewport persists through
onStateChange. Non-positive sizes are ignored (a
minimising frame reports 0×0 on some platforms — never a
real viewport) and a same-size resize is a no-op. The
listener fires on layout once visible; the first real size
is pushed explicitly so the first paint is already
correct. The BASE has no panel rect (it is the
unobstructed area), so the harness observes the re-lay
through the chat dock rect and the minimap corner rect,
both of which derive from the stored viewport.

## 3. The 25 tab slots

Main.kt makes 26 `addTab` calls at 2a4d10c — the 26th is the
3D fallback `JLabel` (V-O2-5), not a 26th home. The 25 slots,
in addTab order (`lp_layout_docked_tab_count()` == 25):

| id | title |
|---|---|
| world_3d | 3D view |
| chat | Local chat |
| chat.im | Messages |
| friends | Friends |
| radar | Nearby |
| map | Map |
| offers | Offers |
| groups | Groups |
| transactions | Transactions |
| mute_list | Mute |
| inventory | Inventory |
| search | Search |
| profile | Profile |
| area_search | Area search |
| blacklist | Blacklist |
| animation_override | Animation override |
| poser | Poser |
| photo_tools | Photo tools |
| material_editor | Material editor |
| asset_upload | Asset Upload |
| settings | Settings |
| automation | Automation |
| text_mode | Text mode |
| camera | Camera |
| voice | Voice |

`chat.im` is the IM-mode content of the Chat panel (the
Messages tab), not a registry entry. `asset_upload` is a
bridge extra added after O1, also not a registry entry.
Extended-gated panels (Messages/Friends/Groups) count with
builders present, as Main.kt passes them when Extended; in
Basic mode Friends/Groups are closed in the initial state
and `chat.im` has no builder (the adapter shows its honest
not-available label).

## 4. Migrated — and the MORE · LEGACY strip

Migrated (24 ids, one set — O2 10 + O4 pass-2 14, be19cf5b
slice 7, mirror cycle 145): world_3d, chat, chat.im, friends,
radar, map, offers, settings, camera, voice (O2) + profile,
groups, transactions, search, inventory, mute_list,
area_search, blacklist, animation_override, poser,
photo_tools, material_editor, automation, text_mode (O4
pass 2). `migratedPanelIds()` is the single source for the
strip and the PANELS launcher (see
docs/O4-PANELS-LAUNCHER-PARAMETERS.md).

Everything else in the 25 used to live in the MORE · LEGACY
strip; since O4 pass 2 the strip holds ONLY `asset_upload`
(index 0, the only non-registry strip id). A closed migrated
panel's home is the PANELS launcher (LAUNCHER — it raises
on click), checked before the floating-default arm.

Panels that were never tabs (Notices, Teleport, Objects,
Parcel, Cache, Diagnostics) are NOT in the strip — they stay
where they are today until their O4 migration reads their
host (G-O2-1). Registry ids with no builder are likewise not
in the strip: the strip is built from the registry but only
carries ids the shell has a builder for.

The strip takes a fixed 240-dp band in the RIGHT stack and
the open RIGHT panels scale into what is left — an O2 adapter
choice, recorded as `LP_LAYOUT_DOCKED_STRIP_HEIGHT_DP`. The
model holds no strip rect; the model gains a strip rect if
Joe wants exact geometry. The strip is labelled so Joe can
see what is still tabbed; it shrinks panel by panel as O4
lands and disappears with the last panel.

## 5. Home resolution (V-O2-4)

`lp_layout_docked_home()` implements the trunk's when-chain,
in order:

1. `world_3d` → BASE
2. `chat.im` → CHAT_MODE
3. open panel in FLOATING → FLOATING
4. closed map → CORNER
5. open panel → DOCKED
6. strip id → STRIP — checked BEFORE the floating-default
   arm; since O4 pass 2 (mirror cycle 145) no registry id
   is unmigrated any more, so this arm fires for no
   registry panel today (the only strip id, asset_upload,
   is non-registry)
7. closed migrated panel → LAUNCHER — its home is the
   PANELS launcher (it raises on click), checked BEFORE
   the floating-default arm, so the migrated
   profile/transactions/mute_list map LAUNCHER, not
   FLOATING
8. panel whose def defaults to FLOATING → FLOATING (its home
   is the dialog it opens on raise — unreachable for the 25
   tabs since O4 pass 2, kept as the fallback)
9. otherwise NOWHERE

Every one of the 25 tab slots has exactly one home. The four
migrated floating panels (offers/settings/camera/voice) are
NOT built until floated — the Qt shell builds them lazily on
first float, exactly like the Swing adapter.

### 5.1 Live slot — the STRIP-first FLOATING fallback

`lp_layout_docked_live_home()` is where the component lives
RIGHT NOW: the same chain EXCEPT the floating-default arm is
dropped. A closed panel maps NOWHERE in the live slot —
HIDDEN — even when its def floats. The FLOATING arm of the
home chain is a RAISE TARGET, not a live location. The strip
is the exception: a closed strip panel still has its tab (the
strip is rebuilt from the registry on every render; the gate
hides gated panels at render time via panel state, never by
dropping the tab).

## 6. Floating dialogs (D-O2-10)

One handle per floating panel. Close hides the handle and
moves the panel to HIDDEN — it never disposes the component,
so reopening re-shows the SAME handle at its saved rect.
Docking disposes the floating dialog (the panel is leaving
the floating world; closing-to-HIDDEN is for closes, not
docks — the component itself is re-parented by the render).

Dialog visibility follows the model exactly
(`lp_layout_docked_dialog_visible()`): visible iff !zen &&
open && slot == FLOATING (syncDialogVisibility).
Docked/closed/hidden panels never show a dialog.

The dialog rect chain (`lp_layout_docked_float_rect()`):
the model's float rect, else the panel rect, else the
(100, 100, 480, 360) fallback
(`LP_LAYOUT_DOCKED_FLOAT_FALLBACK_*_DP` — the 480×360 is
the trunk's literal here, not the pack geometry's floating
default size).

Floating dialogs die with the frame: dispose on window
close and on logout. In Qt terms: each floating panel owns
one `QDialog` (non-modal, owned by the session window);
closing it hides it (`hide()`, never `deleteLater()` on
close) and the panel's `QWidget` is re-parented back into
its dock on render. The handle identity is a shell-side
pointer — the C ABI pins the visibility/rect rules, not
the pointer.

## 7. Raise (V-O2-11 — the raisePanel fix)

Raising a closed floating panel must re-read the state AFTER
opening it: the captured pre-open state still reads HIDDEN,
and without the re-read the first raise opens the panel in
the model but shows no dialog. `lp_layout_docked_raise_panel()`
is: open if closed (restoring its previous slot — O1 V-O1-3),
re-read, report FLOATING through `out_is_floating` — the
shell shows the dialog exactly then. Re-raise re-shows the
SAME handle. Raising an already-open panel is a no-op (state
unchanged). Docked panels are already visible; legacy-strip
panels are selected in the strip by the shell through the
strip index (§4).

## 8. Zen (V-O2-8, O1 §6)

Zen never mutates panels. Zen ON leaves only the BASE in the
root and hides every floating dialog and the minimap corner;
the frame header, status line and BASE stay. Zen OFF restores
the exact pre-Zen state (the model was never mutated).
The ZEN toggle lives beside DIRECTOR in the header, docked
mode only. The pure toggle is the O1 `lp_layout_set_zen()`;
the harness checks Zen ON through `lp_layout_visible_count()`
== 0, `lp_layout_docked_dialog_visible()` == 0 and
`lp_layout_docked_minimap_corner_shown()` == 0, and Zen OFF
through exact state equality.

## 9. Persistence (V-O2-9)

The layout state file is separate from the app config on
purpose: AppConfig.save() writes only its known keys and
would drop the layout keys on every save. Linux: the same
O1 §7 schema in `~/.config/linkpoint/layout.conf`
(`lp_layout_to_properties` / `lp_layout_from_properties`);
the docked flag lives in the app config
(`~/.config/linkpoint/linkpoint.conf`). Fail-open load
(D-O1-9): a missing or corrupt file loads the pack default.

### 9.1 The O2 +7 model fix — floatRect gated on open

`PcLayoutModel.kt` +7: the loader reads a float rect only
when `open && slot == FLOATING`. A closed panel carries NO
float rect (the O1 V-O1-6 canonical closed representation).
Without the gate, a closed panel whose def floats loaded a
centred rect the default state does not have, breaking the
persistence round-trip (V-O2-9 garbage case). The Linux
stub's `lp_layout_from_properties` is fixed the same way,
and the O2 harness pins it both directions: a hand-written
properties text with float keys on a closed panel loads
with no float rect, and a floated-then-closed panel
round-trips its saved rect through the prev keys and
reopening restores it.

## 10. Guarded builders (D-O2-9 — the M5.1 lesson)

Builders run once, lazily, and are cached. A throwing
builder yields the honest placeholder in its slot and a log
line, and the window still opens. The 3D guard is the same
rule at the BASE: a null/failed 3D view is the "could not
start" note, not a crash
(`lp_layout_docked_unavailable_text()`):

- No builder: "The \<title\> panel is not available in this build."
- Builder threw: "The \<title\> panel could not start — see
  ~/.config/linkpoint/linkpoint.log. Everything else works."
- world_3d, builder threw: "The 3D view could not start on
  this machine — see ~/.config/linkpoint/linkpoint.log.
  Everything else works." (the M5.1 fallback verbatim in
  Linux wording; the log path is the shell's log location,
  specified here — the Qt shell writes its log there.)

Titles come from the tab table (§3), falling back to the
registry title for ids the tab list does not name (e.g.
teleport → "TELEPORT").

## 11. Chat modes (spec §2)

The Chat panel holds LOCAL / IM / GROUP modes in one panel
(`lp_layout_docked_chat_mode()`: "chat.im" → "IM",
"chat.group" → "GROUP", anything else → "LOCAL"). LOCAL is
the local-chat tab content, IM is the Messages tab content,
GROUP is a chip + a GROUPS raise button (the one groups list
lives in the Groups panel — O4-groups D-O4-groups-2 — so
GROUP mode carries no second list). `showChatMode` opens the
Chat panel first when it is closed.

In Qt terms: the Chat panel is one `QWidget` with a
`QStackedWidget` (LOCAL / IM / GROUP cards) and a mode
switcher row; LOCAL/IM/GROUP are `QPushButton`s, keyboard
reachable by Tab/Enter/Esc like the rest of the shell.

## 12. Minimap corner (spec §2)

The corner renders the Map panel's compact form — it IS the
map component, re-parented (a view of the Map panel, not a
second Map). While the Map panel is open the corner stays
empty: the full map is visible in the RIGHT dock then, and
the corner would duplicate it
(`lp_layout_docked_minimap_corner_shown()` == 1 iff the Map
panel is closed and Zen is off).

## 13. Side docks (G-O2-6)

One vertical stack per side, equal-split heights from the
model's panelRect math. No draggable dividers — a splitter's
user-draggable dividers would fight the model math, and
divider positions are not model state. If Joe wants draggable
dividers, the model gains divider state first; the adapter
follows the model, not the other way round. In Qt terms: a
`QVBoxLayout` stack per side, not a `QSplitter`.

Density: the bridge runs at 100% scaling, so dp == px there
(scale 1.0). The Linux shell converts dp through the Qt
device-pixel ratio at the LpRect → geometry conversion; the
model stays density-agnostic.

## 14. Linux parameters (translation, never a copy)

- Window: `QMainWindow`, resizable desktop window. The
  docked root is the central widget (a layered layout: BASE
  `QWidget` filling the window + dock stacks + bottom chat +
  minimap corner as overlay children); the tab strip is NOT
  shown when the flag is on, but the tabbed window stays
  populated-but-unshown underneath so tab indices keep
  operating (the trunk keeps `tabs` populated the same way).
- Floating panels: separate non-modal `QDialog` windows
  owned by the session window (the Swing `JDialog` +
  `DialogHandle` seam, translated — Qt owns the dialog
  lifetime; close-to-HIDDEN is `hide()`, never dispose).
- BASE: the 3D view `QWidget` (Filament/Vulkan) is kept
  across renders, never removed and re-added — re-parenting
  a heavyweight canvas would churn its peer (the M5.1
  lesson, applied to the container).
- Frame chrome stays Main's: session frame, header, TPV
  disclosure, sound strip and status line are never touched
  by the adapter (D-O2-7). The ZEN toggle sits beside
  DIRECTOR in the header, docked mode only.
- Keyboard-first: Tab/Enter/Esc throughout; the Chat mode
  switcher, the GROUPS raise button and the strip tabs are
  all keyboard reachable. No mouse-only gesture.
- Config: `~/.config/linkpoint/layout.conf` (layout state,
  O1 §7 schema) + `~/.config/linkpoint/linkpoint.conf`
  (the `layout.docked.enabled` flag). Never beside the app
  binary (the trunk's `linkpoint-layout.properties` next to
  the exe is the Windows shape; XDG is the Linux shape).
- Basic mode: Messages/Friends/Groups are not offered —
  `chat.im` has no builder (the honest not-available label),
  Friends/Groups are closed in the initial state, same as
  the trunk's viewer-mode gating.
- Viewer-mode gating follows the tabbed window.

## 15. Test vectors (trunk V-O2-1..V-O2-14, translated)

The harness is `tools/o2_docked_harness.cpp` (193 checks,
all passing against the stub). The trunk vectors are
Swing-shaped; each row is the Linux translation:

| vector | trunk | Linux harness |
|---|---|---|
| V-O2-1 | flag default + AppConfig round-trip (UPDATED 2026-12-04: default ON) | default 1; serialize true/false lines; parse "true"→on, "false"→off, NULL/""/"True"/"1"→on; serialize→parse round-trips both ways |
| V-O2-2 | flag-on root is a JLayeredPane, never the tabbed pane | BASE/DOCKED/DOCKED/DOCKED/CORNER/CHAT_MODE homes; visible 3; dock rects exist; corner shown; no dialog visible |
| V-O2-3 | default-open set through the adapter | chat BOTTOM, friends LEFT, radar RIGHT; fraction 0.558; groups a launcher panel (strip -1); asset_upload the only strip id (index 0); offers/chat.im not in strip |
| V-O2-4 | tab-count parity — every tab slot has exactly one home | all 25 homes != NOWHERE; open panels DOCKED; four floating panels home LAUNCHER but live NOWHERE; profile/transactions/groups/inventory LAUNCHER (LAUNCHER before the floating-default arm) |
| V-O2-5 | 3D guard fallback (the 26th addTab call) | exact 3D "could not start" text; inventory failed/not-available texts; unknown id INVALID; title "3D view" |
| V-O2-6 | close/reopen round-trip | friends closes to HIDDEN, home LAUNCHER, live NOWHERE, no rect; reopen restores LEFT at 320 dp, DOCKED, rect back |
| V-O2-7 | floating dialogs — one handle per panel, close-to-HIDDEN | float offers at (100,100,480,360); dialog visible; rect chain; close → HIDDEN, no float rect, prev rect kept; reopen restores; settings/camera/voice float; world_3d/unknown cannot float |
| V-O2-8 | Zen round-trip | Zen ON: visible 0, dialog hidden, corner hidden, no rect; Zen OFF: exact state equality, dialog + corner back |
| V-O2-9 | persistence round-trip through the adapter's file | non-trivial state round-trips equal; garbage keys load defaults; bad unicode escape loads defaults; the O2 gate (closed floating panel loads no float rect); prev-key round-trip + reopen restores |
| V-O2-10 | guarded-builder drill | throwing inventory builder text; inventory a launcher panel now (strip -1); builder-less registry panel falls back to its registry title; chat.im title "Messages" |
| V-O2-11 | raise from closed opens the floating dialog | raise reports FLOATING (the re-read); dialog visible on first raise; 480×360 rect; close hides; re-raise re-shows with identical state; unknown id INVALID; raising an open docked panel is a no-op |
| V-O2-13 | live resize + maximised open (modernization 2026-12-04; the PC's V-O2-12 — Linux V-O2-12 was the old meta vector, renumbered to V-O2-14) | resizeViewport(1600, 900) reports a change; chat dock re-lays (0, 780, 1600, 120); minimap corner follows (1408, 588, 192, 192); friends keeps LEFT (0, 56, 320, 724); slots survive; same-size / 0×0 / negative / NULL resizes are no-ops; docked opens maximised, tabbed keeps 880×560 |
| V-O2-14 | the whole vector set ran | o2Run == 12 before this vector's own increment |

## 16. Pending (honest, not faked)

- Qt 6 build (no Qt 6 on VM): the docked root, the
  floating `QDialog`s, the guarded builders and the mode
  switcher are specified here, not built. The contract is
  the conformance suite for that build.
- Base .so link (no C ABI export yet): the live O2 leg
  waits on the .so + Qt 6 + a live session.
- Live O2 legs (wait on the .so + Qt 6 + a live session):
  L-O2-1 default layout through the docked root vs the
  local OpenSim; L-O2-2 float/close/reopen of
  Offers/Settings/Camera/Voice with real `QDialog`s (one
  handle per panel, same handle on reopen); L-O2-3 raise
  from closed on first raise (the V-O2-11 fix, live);
  L-O2-4 Zen toggle live (only BASE visible, exact
  restore); L-O2-5 `layout.conf` round-trip in the real
  `~/.config/linkpoint/` layout + the flag in
  `linkpoint.conf` surviving an app-config save;
  L-O2-6 guarded builder live (a throwing panel shows the
  placeholder and the window still opens); L-O2-7 narrow
  window (720 dp) with the docked root; L-O2-8 Basic mode
  (no Messages/Friends/Groups builders); L-O2-9 the maximised
  open in docked mode vs the 880×560 centred tabbed open;
  L-O2-10 live resize (maximise/restore/drag) re-laying the
  docks with panel slots surviving, and the first paint
  already at the real size.
- G-O2-1 stays open: panels that were never tabs (Notices,
  Teleport, Objects, Parcel, Cache, Diagnostics) stay where
  they are until their O4 migration reads their host.
- G-O1-2 stays open (the 0.85 desktop budget is Joe/design's
  call); the O2 vectors assert the measured 0.558, not 0.85.

## 17. Deliberately NOT declared

No Qt widget / `QDialog` / `QMainWindow` symbol, no
Filament/renderer symbol, no Swing/`JDialog`/`DialogHandle`
symbol (Qt owns `QDialog` lifetime; close-to-HIDDEN handle
identity is a shell-side pointer), no pack/palette
token-colour symbol (layout-theme owns colours), no
live-session symbol (the adapter is pure over the O1 model
+ the flag), no LEAP/camera symbol (U-61 owns the camera),
no draggable-divider symbol (G-O2-6), no strip rect in the
model (the 240-dp band is an adapter choice), no per-frame
tick (the adapter re-renders on transitions, not on a
timer), no separate close-floating symbol (its model half
is the already-declared `lp_layout_close_panel`; the
handle-retention is shell-side), no maximised-state
persistence symbol (the maximised open is a default, not
stored state).

## 18. Traps (do NOT copy)

- The flag is read once at session-window build time and
  takes effect at the next login — toggling it mid-session
  does nothing (D-O2-1/D-O2-2).
- Since the 2026-12-04 modernization the flag defaults ON:
  a missing key loads docked, and only an explicitly stored
  "false" opens the tabbed window. Do not re-apply the old
  `== "true"` parse — "True" and "1" are ON now.
- A minimising frame reports 0×0 on some platforms — a
  non-positive resize is never a real viewport; ignore it,
  do not store it.
- The layout state file must stay separate from the app
  config: AppConfig.save() drops unknown keys, so writing
  layout keys into it loses them on every save.
- A closed floating panel maps NOWHERE in the live slot —
  do not read its LAUNCHER home as a live location (V-O2-4).
  The launcher is a raise target, like the FLOATING arm.
- STRIP is checked before the floating-default arm, and the
  LAUNCHER arm is checked before it too: a closed migrated
  panel maps LAUNCHER, never FLOATING (V-O2-4).
- The first raise of a closed floating panel shows no
  dialog unless the state is re-read after opening
  (V-O2-11).
- The 240-dp strip band shrinks the RIGHT panels' heights
  while the strip is present — the model's equal-split
  heights are computed over what is left.
- The minimap corner IS the Map panel re-parented, not a
  second Map — while the Map panel is open the corner stays
  empty.
- Side docks are plain vertical stacks, not splitters:
  divider positions are not model state (G-O2-6).
- Extended-gated panels are HIDDEN, not absent: the strip
  still carries them; the gate hides them at render time
  via panel state, never by dropping the tab.
