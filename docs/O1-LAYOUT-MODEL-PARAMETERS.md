# O1 layout-model core — Linux parameters

Mirror cycle 122 (Dec 3, 2026): O1 layout-model core (dock /
panel-registry / per-pack geometry), landed on linkpoint-pc
remote main `6347fa00` ("O1 layout-model core", committed
21:29:44 CST Dec 3, parent `859993c1`;
`app/src/main/kotlin/app/linkpoint/pc/layout/PcLayoutModel.kt`
+933, SelfTest `runO1LayoutModelChecks` V-O1-1..V-O1-13).
Source read at `~/workspace/linkpoint-repos-work/pc-seed`
(local HEAD `feaa2ed`, parent `c755625` = O1, tree
`d47c558e…` — the O1 commit's tree, matching the coordinator's
verification of remote `6347fa00`). Authority is remote
commit `6347fa00`.

The C ABI contract lives in `include/linkpoint_base.h`
(O1 section); the stub implements the pure model for real
in `tools/linkpoint_base_stub.cpp`; the conformance suite is
`tools/o1_layout_harness.cpp` (V-O1-1..V-O1-13 + V-O1-14
run-count check). The base has NO exported C ABI yet — the
header is a documented target contract the base-side export
must satisfy (same standing as prior cycles).

## 1. What O1 is

A pure dock / panel-registry / per-pack geometry model
(desktop-overhaul-scope.md §4 item 1; spec
`hidden_files/o1-layout-model-spec.md` in pc-seed). No
window, no Swing: pure data + pure functions over immutable
state. The WinUI 3 shell adopts the same model later; the
Swing adapter (O2) translates `LpLayoutState` into
components. The Linux shell consumes the same model through
this C ABI and renders it with Qt 6 widgets in Linux
parameters (§5 below).

## 2. Registry — 32 entries (21 design screens + 11 bridge extras)

| id | code | title | default slot | default open |
|----|------|-------|--------------|--------------|
| world_3d | 1010 | 3D VIEW | BASE | yes |
| radar | 1020 | RADAR | RIGHT | yes |
| map | 1030 | MAP | RIGHT | no |
| teleport | 1040 | TELEPORT | FLOATING | no |
| parcel | 1050 | PARCEL | FLOATING | no |
| objects | 1060 | OBJECTS | RIGHT | no |
| chat | 2010 | CHAT | BOTTOM | yes |
| friends | 2020 | FRIENDS | LEFT | yes |
| groups | 2030 | GROUPS | LEFT | no |
| notices | 2040 | NOTICES | LEFT | no |
| mute_list | 2050 | MUTE LIST | FLOATING | no |
| inventory | 3010 | INVENTORY | RIGHT | no |
| outfits | 3020 | OUTFITS | RIGHT | no |
| profile | 3030 | PROFILE | FLOATING | no |
| transactions | 3040 | TRANSACTIONS | FLOATING | no |
| search | 4020 | SEARCH | FLOATING | no |
| settings | 4030 | SETTINGS | FLOATING | no |
| cache | 5010 | CACHE | HIDDEN | no |
| diagnostics | 5020 | DIAGNOSTICS | HIDDEN | no |
| offline_grid | 5030 | OFFLINE GRID | HIDDEN | no |
| grid_console | 5040 | GRID CONSOLE | HIDDEN | no |

Bridge extras (no design screen, no code, default FLOATING,
default closed, can float / close / minimise): area_search,
blacklist, animation_override, poser, photo_tools,
material_editor, automation, text_mode, camera, voice,
offers.

NOTE (mirror cycle 145, be19cf5b slice 7): mute_list's
default is FLOATING since O4 pass 2 — HIDDEN as a default
made openPanel a no-op (it restores prevSlot ?: defaultSlot),
so the panel could never be raised from the PANELS launcher.
A closed panel's STATE slot is still HIDDEN (the canonical
closed representation); only the DEF default changed. See
docs/O4-PANELS-LAUNCHER-PARAMETERS.md §3.

Rules (D-O1-3/D-O1-4, spec §4.3):

- WORLD_3D is the only BASE entry; it can never float,
  close, or minimise, and has no on-screen rect.
- LOGIN is not registered; NEARBY is an alias view of
  RADAR, not a panel.
- Side-dock panels allow LEFT / RIGHT / FLOATING / HIDDEN.
  CHAT additionally allows BOTTOM (its default); nothing
  else claims TOP or BOTTOM by default.
- CHAT can never close (permanent chrome) but can minimise.
- Default-open set: world_3d, chat, friends, radar.

## 3. Per-pack geometry — six bridge packs (spec §5.2)

| pack | rail | dock bar | chat bar | toolbar | minimap | gap | float W×H | dock min–max | zen hides | meta |
|------|------|----------|----------|---------|---------|-----|-----------|--------------|-----------|------|
| polished | 320 | 56 | 120 | 56 | 192 | 8 | 480×360 | 240–480 | yes | 0 |
| terminal | 300 | 48 | 140 | 48 | 192 | 8 | 480×360 | 240–480 | yes | 12 |
| lcars | 76 | 48 | 120 | 48 | 192 | 4 | 480×360 | 240–480 | yes | 0 |
| metro | 320 | 64 | 120 | 64 | 192 | 8 | 480×360 | 240–480 | yes | 0 |
| rule_rail | 280 | 56 | 110 | 56 | 192 | 6 | 480×360 | 240–480 | yes | 0 |
| press | 300 | 56 | 110 | 56 | 192 | 8 | 480×360 | 240–480 | yes | 0 |

- lcars rail 76 dp is the standards-contract value; the
  rest are reasoned defaults awaiting Joe's eye on his PC
  (O2 visual proof).
- Side-dock width clamps the rail into [240, 480] — the
  lcars 76-dp frame rail clamps UP to the 240-dp minimum, so
  stored widths always equal rendered widths.
- Unknown pack keys resolve to polished (D-O1-10/D-O1-11 —
  the model never throws on a pack).
- Pack switch (D-O1-8): open panels stay open, floating
  rects re-clamp, dock sizes re-derive from the new pack.
  A pack switch never closes a panel and never resets dock
  state. Polished → lcars: friends re-derives to 240 dp,
  chat keeps its 120-dp height (V-O1-8).

## 4. Model rules

### 4.1 Unobstructed fraction (spec §2) — and the G-O1-2 correction

`1 − union area of all visible docked + floating panels and
reserved chrome, clipped to the viewport, over the viewport
area`. Chrome = the toolbar strip + the minimap corner
(192×192 at the bottom-right above the chat bar). 1.0 in Zen
(the toggle itself is excluded as chrome below the
measurement threshold) and for a zero-size viewport.

**SPEC CORRECTION (Windows session 360, carried verbatim):
the spec §9 V-O1-1 threshold (default-state unobstructed
fraction ≥ 0.85 on 1920×1080) is NOT attainable with the
spec's own §4.2 default-open set + §5.2 geometry.** Toolbar
(1920×56 = 107,520) + chat bar (1920×120 = 230,400) alone
cover 16.3% of the viewport; Friends + Radar at 320 dp each
(289,280 each) bring the default to 44.2% covered —
fraction **0.558**. The minimap sits fully inside Radar's
rect and adds nothing. V-O1-1 asserts the true measured
value and records the shortfall as the open decision
**G-O1-2** (the 85% number is mobile-stated; Joe/design own
the desktop number). **Do NOT "fix" the model to reach
0.85.**

Reference numbers (polished, 1920×1080, V-O1-1/V-O1-3/V-O1-5):

- Default: covered 916,480 / 2,073,600 → fraction 0.558.
- Friends closed: covered 627,200 → fraction 0.698.
- Friends minimised (48-dp strip): covered 642,560 →
  fraction 0.690; full side-dock height 904 dp.

### 4.2 Panel operations (all return a new state)

- **openPanel**: a HIDDEN panel restores its previous slot
  and floating rect (V-O1-3); an already-open panel is
  unchanged.
- **closePanel**: moves the panel to HIDDEN, keeps its
  placement for reopen. Permanent chrome (canClose = 0)
  and WORLD_3D never close.
- **minimisePanel / unminimisePanel**: collapse to the
  slot's 48-dp header strip; the panel stays open and
  un-minimise restores the full size (V-O1-5).
- **movePanel**: a slot outside the panel's allowed set
  falls back to the panel's default slot — the model
  records the correction by using the default, never
  silently accepting the request. WORLD_3D never moves.
  Moving opens the panel.
- **floatPanel**: floats at a rect clamped to the viewport
  (V-O1-13).
- **dockPanel**: the floating rect is discarded on docking,
  never reused stale (V-O1-4). FLOATING as the target falls
  back to the default slot.
- **applyPack / setZen**: see §3 and §4.4.

Canonical closed-panel representation (V-O1-6): a closed
panel stores slot HIDDEN with no float rect — the same
shape closePanel produces — so the persistence round-trip
is exact. Its default slot lives in the def for reopening.

### 4.3 Rects

- TOP: `(0, 0, viewport width, dock bar height)`.
- BOTTOM: `(0, height − chat bar, width, chat bar)` — or
  48 dp high when minimised.
- LEFT / RIGHT: dock width, x = 0 or width − dock width;
  stacked panels split the available height equally after
  minimised panels take their 48-dp strips.
- FLOATING: the stored rect (centred default when none);
  minimised floating panels render 48 dp high.
- BASE / HIDDEN / Zen / closed: no rect.

### 4.4 Zen (spec §6)

Zen never mutates panels: when zen is true the dock state
is intact but hidden, so toggling Zen twice round-trips to
the identical state by construction (V-O1-9). Fraction 1.0,
no visible panels, no chrome rects while Zen is on.

### 4.5 Narrow rule (spec §3.2)

Viewport width < 720 dp is NARROW (720 itself is WIDE).
Side docks collapse to their 240-dp minimum; when the two
side-dock minima plus the 240-dp world floor exceed the
viewport width, the RIGHT dock's panels move to FLOATING
(24-dp cascade) rather than clipping content — LEFT keeps
the people panels. At 700×1080: friends collapses to
240 dp, radar floats inside the viewport (V-O1-12).

### 4.6 Floating clamp (V-O1-13)

A rect placed half off-viewport is pulled fully inside;
a rect larger than the viewport shrinks to it:
`(1800, 900, 480, 360)` → `(1440, 720, 480, 360)` on
1920×1080; `(-100, -50, 3000, 2000)` → the full viewport.

### 4.7 Validation (spec §8)

Definition errors; empty = valid. Catches duplicate ids, a
default slot outside the panel's allowed set, a panel
claiming BASE other than WORLD_3D, a panel claiming
TOP/BOTTOM other than CHAT (BOTTOM), and a missing geometry
record for a pack key. The O1 registry validates empty for
all six packs (V-O1-1).

### 4.8 Persistence (spec §7, schemaVersion 1)

Keys are namespaced per pack:
`layout.pack.<key>.panel.<id>.*`, plus
`layout.schemaVersion` / `layout.packKey` /
`layout.paletteKey` / `layout.zen`. Per-panel keys: `open`,
`slot`, `widthDp`, `heightDp`, `stackIndex`, `minimised`,
`floatXdp` / `floatYdp` / `floatWidthDp` / `floatHeightDp`
(when a float rect exists), `prevSlot`,
`prevFloatXdp` / `prevFloatYdp` / `prevFloatWidthDp` /
`prevFloatHeightDp` (when a closed panel remembers a
placement). The last four are O1-implementation extensions
of the §7 schema, needed for a true round-trip (V-O1-6).

Fail-open load (D-O1-9): a missing key takes the
panel/pack default; an unknown panel id is dropped; an
unknown slot falls back to the panel's default slot; an
out-of-range size clamps to the pack's min/max; a corrupt
file — or a schemaVersion newer than the code understands
— loads whole-layout defaults. Loading never throws to
the caller. A non-trivial state (inventory open, teleport
floating, friends minimised, radar closed) survives
`toProperties` / `fromProperties` exactly, and two packs'
states stay independent through their namespaces (V-O1-6).

Palette rule (V-O1-2): a known palette key is adopted; an
unknown, NULL, or blank key leaves the current palette
unchanged — palette is orthogonal to layout, the loader
never clobbers it. The 24 known keys are ink, lcars, metro,
aero, navy, paper, deco, noir, emerald, amber, crimson,
nouveau, aurora, burgundy, calm, charcoal, deep, forest,
rose, royalb, royals, slatec, slateg, solarpunk
(`PcPalettes.ALL`). Default palette is `ink`; default pack
is `polished`.

## 5. Linux parameters (translation, never a copy)

- **Resizable desktop window.** The session window is a
  user-resizable Qt 6 main window (default 1280×800 per
  docs/LINUX-PARAMETERS.md); the model takes the window's
  current content size as its viewport, in dp. No fixed
  phone/tablet form factor, no safe areas, no notch — those
  are iOS parameters, not Linux ones. The narrow rule (§4.5)
  is what a narrow desktop window triggers — e.g. a user
  shrinking the window below 720 dp — not a phone layout.
- **Keyboard-first.** Panels open/close/minimise/move via
  keyboard: Tab order reaches every dock control, Enter
  activates, Esc cancels a drag / closes a floating panel's
  context menu and snaps a floater draft back (same Esc
  semantics as the camera floater, cycle 11). Nothing in
  the layout flow requires a pointer; dragging a floating
  panel is pointer-driven where used, with the keyboard
  move commands as the equivalent.
- **XDG config.** The layout persists per account in
  `~/.config/linkpoint/layout.conf` — the `key=value` text
  the C ABI serialises (`lp_layout_to_properties` /
  `lp_layout_from_properties`), schemaVersion 1. It sits
  beside the other per-account v1 text files under
  `~/.config/linkpoint/` (camera presets, text-mode
  settings, input config). The password is never stored
  there; layout.conf holds layout only.
- **Qt 6 consumption (specified, not built).** The Qt 6
  shell maps the model to widgets: LEFT/RIGHT docks are
  `QDockWidget` areas, BOTTOM is the chat bar dock, TOP is
  the toolbar strip, FLOATING panels are child windows, and
  HIDDEN panels live in the View menu (the panels menu lists
  all 32 registry entries by title). The 3D view is the
  Filament canvas in the BASE slot. Pack switching re-reads
  geometry through `lp_layout_apply_pack`; the palette
  switcher reuses the layout-theme tokens (the model only
  carries the palette *key*). Zen hides the docks and shows
  only the world + a Zen toggle (the toggle is excluded from
  the unobstructed measurement, §4.1).
- **No Qt/Filament symbol in the ABI.** The contract is the
  pure model; the shell applies it. The stub computes the
  model for real so the harness proves the numbers; the
  Qt build and the live leg are pending (§7).

## 6. Test vectors (trunk V-O1-1..V-O1-13, mirrored)

- **V-O1-1** — default state per bridge pack (6): validate
  empty; default-open set is chat+friends+radar (+world_3d);
  measured fraction 0.558 (below 0.85 — G-O1-2).
- **V-O1-2** — unknown pack → polished; unknown palette →
  current unchanged.
- **V-O1-3** — close/reopen round-trip: friends closes to
  HIDDEN (prevSlot LEFT), fraction rises to ~0.698,
  reopen restores LEFT at 320 dp.
- **V-O1-4** — move/float/dock: inventory LEFT → FLOATING
  (480×360 at 100,100) → RIGHT ends at 320 dp with no
  stale float rect.
- **V-O1-5** — minimise: friends collapses to a 48-dp
  strip (fraction 0.690), un-minimise restores 904 dp.
- **V-O1-6** — persistence round-trip exact; packs
  namespace independently.
- **V-O1-7** — fail-open: schemaVersion 99 → defaults;
  unknown slot/id/negative size fall back per-panel.
- **V-O1-8** — pack switch polished → lcars: open panels
  stay open, friends 240 dp, chat 120 dp.
- **V-O1-9** — Zen round-trip: fraction 1.0, no visible
  panel, Zen off restores the identical state.
- **V-O1-10** — registry: 21 design screens with canonical
  codes, 11 bridge extras codeless, 32 entries, ids
  distinct, default slots allowed.
- **V-O1-11** — reserved slots: nothing claims TOP, only
  chat claims BOTTOM, only world_3d claims BASE, world_3d
  has no panel rect.
- **V-O1-12** — narrow viewport: 700 dp reports NARROW,
  friends 240 dp, radar floats inside the viewport.
- **V-O1-13** — floating clamp: half-off rect pulls to
  (1440,720,480,360); oversize rect shrinks to viewport.

## 7. Pending (honest, not faked)

- Qt 6 build (no Qt 6 on this VM) — the dock widgets,
  floating child windows, View menu, and pack/palette
  switchers are specified in §5, not built.
- Base `.so` link (no C ABI export yet) — the header is a
  target contract; the stub is a faithful re-implementation
  of the trunk model, and the harness vectors are the
  conformance suite the real export must satisfy.
- Live layout leg: default layout vs the local OpenSim
  (fraction measured live at the real window size), pack
  switch live, Zen toggle live, narrow-window live,
  `layout.conf` round-trip in the real `~/.config/linkpoint/`
  layout — waits on the `.so` + Qt 6 + a live session.
- O2 (Swing/WinUI adapter on the Windows side) and the
  Qt 6 adapter on this side are follow-up; the model does
  not need them.
- G-O1-2 stays open: the 0.85 desktop budget number is
  Joe/design's call — this cycle records the measured
  0.558 and does not close it.

## 8. Deliberately NOT declared

No Qt widget symbol, no Filament/renderer symbol, no
Swing/WinUI adapter symbol (O2), no pack/palette
token-colour symbol (the layout-theme section owns
colours), no live-session symbol (the model is pure — it
takes a viewport, not a session), no LEAP/camera symbol
(U-61 owns the camera), no layout-pack nav-chrome symbol
beyond what the layout-theme section already carries.
