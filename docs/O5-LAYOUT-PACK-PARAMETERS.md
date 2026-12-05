# O5 layout-pack switcher — Linux parameters

Mirror cycle 131, Dec 4, 2026: linkpoint-pc remote main 67d11c48,
"O5 layout-pack switcher: switchPack + header quick-switcher +
per-pack persistence (V-O5-1..12)", parent f02e37ba, tree 88ed49d5;
local pc-seed 7b0b330. Spec:
`~/workspace/goals/linkpoint-viewer-for-windows-continual-development/hidden_files/o5-layout-pack-switcher-spec.md`.
Trunk sources (read-only reference): `layout/swing/PcDockedWindow.kt`
`switchPack` :484, `loadLayoutState` :627, `saveLayoutState` :652;
`layout/PcLayoutModel.kt` `fromPropertiesForPack` :871, `applyPack` :507;
`Main.kt` Settings combo :2661–2680, header quick-switcher :3058–3065;
`SelfTest.kt` `runO5LayoutPackSwitchChecks` V-O5-1..V-O5-13.

Mirror cycle 152, Dec 4, 2026: Android D219 (8a5f81cc,
"canonical layout display names per design D219") renames
the switcher display names 'Sweep Console' → 'LCARS' and
'Rule & Rail' → 'Art Deco'; keys (`lcars`, `rule_rail`)
are stable identifiers and unchanged. "Pip-Boy" appears
only in the D219 test comment and has no layout pack, no
key and no display name anywhere in the trunk (code search
0 hits) or the design doc — nothing is invented for it on
Linux. V-O5-13 pins the six canonical names + the two
stable keys. Secondary item d2b69dcf (BugReport `toMarkdown`
wrapper heading) does NOT touch Linux: the Linux surface
is the full-scene inventory markdown itself (`## Full 3D
Scene Inventory (All Objects: N)`, `Face N:`), which the
trunk's `SceneDiagnostics.kt` emits verbatim under
`toMarkdown`'s separate `## Full 3D Scene Report` wrapper
— a different surface, and the Linux pins already match
the trunk source exactly, so nothing changes there.

## 1. What O5 is

The in-app pack switch: the user changes layout packs inside the
running docked session window — live, with no relogin and no window
rebuild. The session window stays up; the switch re-geometries the
docked window in place and re-themes the live frame. It never
converts a tabbed window into a docked one (O2 D-O2-2) and never
rebuilds the session window. The `layout.docked.enabled` flag is
still read once, at session-window build time; the pack switch does
not touch it.

The switcher ships for the bridge's 6 packs first (D-O5-1); the
9-pack extension is gated on Joe's O-1 answer. The switcher lists
`PcLayoutPacks.ALL` and never a hardcoded count: a pack that lands
later appears automatically once its `PcLayoutPack` + `LpPackGeometry`
records exist. The Linux contract lists the same 6 packs
(polished, terminal, lcars, metro, rule_rail, press) in
`lp_layout_*` switcher functions; the 3 unlanded packs
(frutiger_aero, material3, cyberpunk) have no bridge geometry and
no switcher entry until O-1 is answered.

## 2. Switch sequence (spec §3.1)

Geometry first, theme second (D-O5-10) — a theme failure never
leaves the geometry half-applied, because the geometry half is
already persisted and valid on its own. The C ABI contract
(`lp_layout_switch_pack`) is steps 1–5; step 6 (theme) is the
shell's, and steps 7–8 are shell consumption of the contract's
placement + status functions.

1. **Resolve.** Unknown key → polished, never throws (D-O5-6).
   `lp_layout_resolved_pack_key`.
2. **No-op check.** Requested key == current pack: nothing
   persists, nothing re-renders.
3. **Persist the choice.** The shell writes `layoutKey`
   (bridge: `AppConfig`; Linux: `~/.config/linkpoint/linkpoint.conf`).
   The adapter never touches the app config itself. The persisted
   key is what the next login reads.
4. **Load the target pack's state.** `lp_layout_from_properties_for_pack`
   — the target pack's stored state, or `lp_layout_default_state`
   on first use (D-O5-3/D-O5-4) — then the repair pass
   (`lp_layout_apply_pack`, a no-op on the switch path by
   construction, C-O5-8).
5. **Transition.** The new state replaces the old one and persists
   (merge-save); floating-dialog visibility re-syncs; the window
   re-renders.
6. **Re-theme.** `PcTheme.apply(currentPaletteKey, key)` on the
   bridge; on Linux the Qt palette apply with the CURRENT palette
   key (D-O5-7). The contract pins only that a pack switch never
   changes the palette.
7. **Re-home chrome.** The toolbar contents follow the new pack's
   `navChrome` (`lp_layout_chrome_placement`, §4.2 table). The
   bridge has no movable toolbar component today (C-O5-5), so
   this is placement DATA; the component move waits on a toolbar
   component existing.
8. **Sync + report.** Both combos show the new key; the status line
   reads `lp_layout_switch_status`: "Layout: {pack} · {palette}",
   or "Layout: {pack} (applies when Zen is off)" in Zen.

## 3. Per-pack memory (D-O5-3, C-O5-7)

Switching packs loads the target pack's stored state — Joe arranges
polished, tries lcars, switches back, and polished is exactly as he
left it. A switch therefore *may* show a different set of open
panels than the pack just left — those panels are not closed, they
are stored under the other pack.

The pre-O5 loader read `layout.packKey` from the FILE and the
pre-O5 save overwrote the whole file, so per-pack memory did not
exist. O5 fixed both, and the Linux contract carries both fixes:

- `lp_layout_from_properties_for_pack(text, packKey, viewport, palette)`
  loads the NAMED pack's namespaced keys and never reads
  `layout.packKey` from the text. Unknown key → polished;
  schemaVersion > 1 → the NAMED pack's defaults (not polished's);
  never throws.
- `lp_layout_merge_save_properties(existing, state, ...)` deletes
  only `layout.pack.<state packKey>.*` keys from the existing text,
  then overlays the state's full serialisation. Every other pack's
  keys survive untouched. The top-level `layout.packKey` /
  `layout.paletteKey` / `layout.zen` lines are the last-saved
  session values, as before.

First use of a pack is that pack's defaults, never a copy of the
current pack's state (D-O5-4). No "copy my polished layout into
lcars" step exists in O5; that is a separate copy-layout feature.

## 4. Zen + palette are session-level (D-O5-7, D-O5-9)

- **Palette:** a pack switch never changes the palette, never
  re-resolves it, never moves a panel because of colour.
  `lp_layout_switch_pack` takes the caller's palette key and
  carries it into the loaded state; an unknown/NULL/blank key
  leaves the current palette unchanged (the O1 resolved-palette
  rule). The WCAG re-resolve (`PcTheme.resolve`, ≥ 4.5:1 text /
  ≥ 3.0:1 chrome) is pinned in the layout-theme section, not here.
  The light-palette × lcars combination flips ink to near-white
  inside resolve — the Joe-run visual proof must open it
  explicitly (G-O5-7).
- **Zen:** switching packs while Zen is on changes the stored
  geometry *under* Zen: the new pack's state loads and persists,
  but the visible window stays Zen (world only) until Zen toggles
  off, when the new pack's geometry shows. `setZen` flips a flag
  only; the model never mutates dock state for Zen, so this
  composition needs no special case. The switcher combo stays
  enabled in Zen; the status line reports the pending pack.

## 5. Floating panels + narrow viewport on switch

- Already-floating panels keep their rects, re-clamped to the
  VIEWPORT only (O1 V-O1-13) — there is NO sideDockMaxWidthDp
  shrink on the switch path (C-O5-6). The pack's floating
  defaults apply only to panels floated AFTER the switch.
  Floating Z-order is preserved. A panel that is FLOATING in the
  source pack and HIDDEN in the target pack's stored state closes
  its dialog on switch (its handle is kept for reopening).
- The narrow rule runs on every switch: below the 720-dp
  breakpoint the side docks collapse to their 240-dp minimum and
  overflow panels move to FLOATING rather than clipping (O1 §3.2,
  V-O1-12). A switch into a pack with a wider rail on a narrow
  window therefore floats the overflow — visibly, and reversibly.
- The 320 → 240 re-derivation (C-O5-4): the lcars rail is 76 dp,
  but the rail width clamps to the 240-dp minimum
  (`sideDockWidth`, V-O1-8), so a 320-dp friends dock re-derives
  to 240, never 76. The chat bar re-derives to the target pack's
  `chatBarHeightDp` (120 dp for both polished and lcars — assert
  the value, not the sameness).

## 6. navChrome placement table (spec §4.2)

| Pack | navChrome | Primary navigation chrome on switch |
|------|-----------|--------------------------------------|
| polished | BOTTOM_DOCK | Bottom dock (chat bar row carries the primary nav). |
| terminal | BOTTOM_TERMINAL | Bottom terminal bar (command-bar styling, monospace). |
| lcars | LCARS_SPLIT_FRAME | LCARS split frame (elbow rail). |
| metro | TOP_PIVOT | Top pivot strip (primary nav in the top strip). |
| rule_rail | LEFT_RAIL | Left rail (architectural side rail, hairline rules). |
| press | BOTTOM_EDITORIAL | Bottom editorial bar (serif masthead, ruled index bar). |

The table is data-driven: the adapter switches on the pack's
`navChrome` value, never on the pack key
(`lp_layout_chrome_placement_for_nav_chrome` passes the value
through unchanged — a future pack with `TOP_PIVOT` lands in the
top strip by construction). The toolbar *contents* move; the
toolbar *slot* (TOP) and the headerButtons row do not (D-O5-8).
The header row itself (Refresh L$, L$ Payments, Check for Updates,
Send bug report, DIRECTOR, ZEN, pack switcher) is frame chrome and
does not move. The dock *slots* are the same for every pack; a pack
changes where chrome lives and how it looks, never whether a slot
exists.

## 7. Linux parameters (translation, never a copy)

- **Two switcher surfaces, one handler (D-O5-5).** (a) The Settings
  appearance combo — it exists on the bridge and already switches
  the layout pack live; O5 extends it so the docked window follows.
  (b) A quick-switcher `QComboBox` in the session window's header
  action row, beside the ZEN button, docked mode only. Both call
  the same `lp_layout_switch_pack` entry point; the two combos stay
  in sync (selecting in one updates the other). The tabbed window
  keeps only the Settings combo — there is no geometry to re-derive
  there, so its switch stays theme-only (§6 below).
- **Switcher items.** Same items, same order, in both combos:
  `lp_layout_pack_display_name` + key — "Polished / Glass
  (polished)", "Terminal (terminal)", "LCARS (lcars)",
  "Metro (metro)", "Art Deco (rule_rail)", "Press (press)".
  No pack is ever hidden, disabled, or reordered by the switcher.
  The combo's tooltip / the description line under the Settings
  combo shows the selected pack's `lp_layout_pack_subtitle`
  (data, never invented copy). No keyboard shortcut in O5 (G-O5-4).
- **Files (XDG).** The layout state lives in
  `~/.config/linkpoint/layout.conf` (the O1 §7 schema, one
  namespaced state per pack after the merge-save). The layoutKey
  choice lives in `~/.config/linkpoint/linkpoint.conf` (the app
  config); the layout file is kept separate on purpose — the app
  config writer knows only its own keys and would drop the layout
  keys on every save. The O-5 persistence-store question
  (%LOCALAPPDATA% on Windows) is open (G-O5-2); the schema is
  store-agnostic.
- **Keyboard-first.** The switcher is a combo: Tab to it, type the
  pack name or arrow through the list, Enter to select, Esc to
  close the popup without switching. Selecting the already-active
  pack is a no-op (the handler checks the key first).
- **3D BASE.** The 3D view never re-renders its content on a pack
  switch (D-O5-12) — only its visible rect changes (docks move
  around it). The camera, the view, and the render state are
  untouched. The minimap corner resizes per the new pack's
  `minimapSizeDp` (192 dp in all six current records — no visible
  change today).
- **`MORE · LEGACY` strip.** Pack-independent (D-O5-13): strip
  membership derives from migration state, not from the pack.
  Switching packs never adds or removes a strip tab; the strip's
  height follows the new pack's geometry like any other RIGHT-dock
  content.
- **Login window.** The login window's APPEARANCE button switches
  theme only (D-O5-11). A pack picked at login is the pack the
  session opens in. No live cross-window sync is attempted.

## 8. Tabbed window — theme-only (spec §6)

In the tabbed window the Settings combo's switch is theme-only:
fonts, colours, palette tokens, walked-frame colours. No
`LpLayoutState` exists, no geometry changes, no panel moves. The
docked flag stays as it was until the next login. If Joe switches
packs in the tabbed window and then logs in with the docked flag
on, the session opens in the new pack — that is the intended
pre-selection path. In the contract: `lp_theme_layout_by_key`
resolves the new pack's theme; `lp_theme_layout_set` reports
`LP_NOT_LINKED` honestly until the export lands (the shell
persists the key in `linkpoint.conf` itself).

## 9. Failure + atomicity (D-O5-10)

| Failure | Behaviour |
|---------|-----------|
| Unknown requested key | Resolves to polished; status line notes the fallback once. No throw. |
| Target pack has corrupt stored state | Forced loader fails open to `defaultState(target)`; the corrupt keys are dropped, not repaired in place. Status line notes "layout reset to defaults". |
| Stored state references an unknown panel id / slot | Dropped / default slot. The switch proceeds. |
| `applyPack` repair throws (defensive; it is pure) | The pre-switch state stays current; the theme half is skipped; status line reports the failure once. The persisted `layoutKey` was already saved — the next login retries the load, which fails open to defaults. |
| Theme half throws | Geometry already applied + persisted and valid; old theme stays on screen; status line reports; next login heals it. |
| Switch during an in-flight panel gesture | Gestures are model transitions; the switch is one more transition. Last transition wins; both persist. No interleaving — the handler does not yield between steps 4–7. |
| Switch while a floating dialog is mid-drag | The dialog's rect is re-clamped on the next layout pass; the drag ends, the panel lands in its clamped rect. Recorded, not faked: no drag-continuation across a switch. |

No switch failure ever closes the session window, logs Joe out, or
touches the session. The worst case is a stale theme or a
reset-to-defaults layout for one pack, both healed at next login.

## 10. Test vectors (trunk V-O5-1..V-O5-12, mirrored)

`tools/o5_layout_harness.cpp` — 220 checks, all passing against the
stub (13 named vectors + helper checks). The vectors run without a
window (pure functions + the headless switch); the two call-site
halves Main.kt owns (the Settings handler branching on
`dockedWindow`, the header combo) are asserted at the level the
harness can observe (V-O5-10) — the live-window proof is the
Joe-run (O5-e).

- **V-O5-1** Switch loads the target pack's stored state: state A
  (polished, Friends open LEFT + Inventory open RIGHT) and state B
  (lcars, Friends closed + Map open RIGHT) persisted per pack;
  switch polished → lcars yields exactly B's open set; switch back
  yields exactly A's. Status after the switch:
  "Layout: LCARS · Ink Terminal". (D-O5-3; the core
  switcher vector.)
- **V-O5-2** First use is defaults: no stored state for metro →
  switch yields `defaultState("metro", viewport)` exactly.
- **V-O5-3** `applyPack` preserves the open set (V-O1-8, referenced
  not duplicated): open panels stay open across polished → lcars;
  side-dock widths re-derive (320 → 240, C-O5-4); BOTTOM height
  re-derives (120 → 120 lcars chat bar; assert the value, not the
  sameness).
- **V-O5-4** Unknown key → polished, no throw; `resolvedPackKey("nope")
  == "polished"`; a state built from an unknown persisted key
  validates empty.
- **V-O5-5** Palette unchanged across switch: `paletteKey` identical
  before/after for every pack pair (6 × 5 ordered pairs, model
  level); `switchPack` carries the caller's palette; an unknown
  palette key leaves the current palette unchanged. (The WCAG
  re-resolve half — 24 palettes × 6 packs — is pinned in the
  layout-theme section, not re-asserted here.)
- **V-O5-6** Zen composition: Zen on + switch polished → lcars →
  `zen == true`, stored pack is lcars, `visiblePanels` empty,
  status "Layout: LCARS (applies when Zen is off)"; Zen
  off → the lcars geometry shows and the pre-Zen lcars state is
  byte-identical to the stored one.
- **V-O5-7** Persistence round-trip across two switches: A → B → A
  restores A's stored state byte-identical
  (`fromPropertiesForPack(toProperties merged) == s` per pack,
  namespaced keys do not collide).
- **V-O5-8** Floating re-clamp: a stored lcars teleport rect half
  off-viewport (1800, 900, 600, 400) pulls fully inside to
  (1320, 680, 600, 400) on switch; an oversize rect
  (-100, -50, 2500, 1400) shrinks to the viewport (0, 0, 1920,
  1080). No sideDockMaxWidthDp shrink exists (C-O5-6).
- **V-O5-9** Narrow viewport switch: 700-dp viewport, switch into
  lcars → side docks at minimum (friends 240), radar FLOATING,
  nothing clipped (O1 V-O1-12 rule, asserted on the switch path).
- **V-O5-10** Tabbed-window switch is theme-only: resolving the new
  pack's theme returns the lcars pack, the selection persist
  reports `LP_NOT_LINKED` honestly, and a live docked window's
  layout state is untouched (no state is created by the
  theme-only path).
- **V-O5-11** `navChrome` table completeness: every pack in `ALL`
  maps to a distinct chrome placement; the mapping is keyed by
  `navChrome`, not by pack key (a synthetic `TOP_PIVOT` pack lands
  in the top strip); display names and subtitles match the trunk
  data.
- **V-O5-12** Corrupt target-pack state fails open: stored map with
  unknown ids, unknown slots, negative sizes, `schemaVersion` 99 →
  switch loads `defaultState(target)` without throwing and yields
  a valid state (`validate` empty).
- **V-O5-13** The whole vector set ran (12 vectors).

No live-socket tests. No OpenSim login leg — O5 touches no login
flow (the login window's picker is theme-only; O3 owns login
geometry). No Qt 6 build — UNVERIFIED-ON-QT until a machine with
Qt 6 runs it; the visual proof is the Joe-run (pack switch in the
live docked window, all six packs, Zen on/off, light × lcars).

## 11. Pending (honest, not faked)

- Qt 6 build (no Qt 6 on this VM); the Settings combo + header
  quick-switcher QComboBox are shell-side and unbuilt here.
- Base .so link (no C ABI export yet); the live switch leg
  (L-O5-1–L-O5-8 below) waits on the .so + Qt 6 + a live session.
- Live legs (once the .so lands): L-O5-1 switch A→B→A in the live
  docked window, per-pack open sets preserved; L-O5-2 first-use
  defaults for a pack with no stored state; L-O5-3 palette
  unchanged across a live switch (all 30 ordered pairs at the
  model level, spot-checked live); L-O5-4 Zen on + switch + Zen
  off restores the stored geometry; L-O5-5 `layout.conf`
  round-trip in the real `~/.config/linkpoint/` layout with two
  packs stored; L-O5-6 floating dialog re-clamp on a live switch;
  L-O5-7 narrow window + switch into lcars floats the overflow;
  L-O5-8 light palette + lcars readable (G-O5-7).
- G-O5-1 (O-1 pack count), G-O5-2 (O-5 persistence store),
  G-O5-3 (header control type — Joe's eye), G-O5-4 (no shortcut),
  G-O5-5 (legacy-strip height per pack, unmeasured), G-O5-6
  (minimap compact contract, O2's), G-O5-9 (no WORK-QUEUE home
  for the wiring chunk), G-O5-10 (switch motion unscoped — O5
  snaps) all stay open as the spec records them.

## 12. Deliberately NOT declared

No Qt widget / QComboBox / QMainWindow symbol, no Swing/JComboBox
symbol, no Filament/renderer symbol (the 3D BASE never re-renders
on a pack switch), no theme-token symbol (layout-theme owns
colours), no toolbar-component move symbol (C-O5-5 — no movable
component exists yet), no keyboard-shortcut symbol (G-O5-4), no
copy-layout symbol (D-O5-4), no live-session symbol (the switch is
pure over the O1 model + a properties text), no LEAP/camera symbol
(U-61 owns the camera). The O4 panel specs' per-pack geometry
notes (each panel's `defaultSlot` / minima) are unchanged by O5 —
the switcher consumes them, it does not redefine them.
