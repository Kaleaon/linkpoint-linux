# C353 — DesignPackShells + Root 4-shell dispatch + CRT riders (R5)

Mirror cycle 353 (Dec 9, 2026). Android a60b1d1c
("feat(viewer): add new UI layout packs and movement preferences",
v2.0.0.106 "Linkpoint 2.0.4", LIVE; remote Android main d7557524;
parent cea65f1af32c09f2a428309244150adcc2b96224). FIFTH and LAST
bounded piece of the §1c remainder named in D348-18 (R1 done
cycle 349, R2 cycle 350, R3 cycle 351, R4 cycle 352).

Scope: DesignPackShells.kt (NEW file, +991/−0) + the Root.kt
dispatch hunks (+340/−41) ONLY. All line numbers are head-blob
lines; blobs SHA-1-verified locally this cycle:
DesignPackShells.kt head 81229d7db40b39538e3f6b672070401302a99d48
(991 lines); Root.kt head 18fa1635f1171abffbc2b5e452f6180025ac969a
(2401 lines) vs parent 11a3bd14b40b4e5e97cb753623b5e0200623df77
(2102 lines). The Android parity spec does NOT exist — this doc
pins the diff directly, as cycles 347/348/349/350/351/352 did.

## 1. The dispatch (Root.kt head :303, :308–:510)

`when (layout.navChrome)` — 12 arms, in dispatch order. The 4
new R5 arms take the identical 12-argument call shape as the 8
pre-existing arms (title / subtitle / balance / selectedTab /
isWide / snack / host / onSelectTab / onOpenBalance /
onOpenMyProfile / onOpenAppearance / onLogout, content =
`activeContent(tab, false) { zenMode = !zenMode }`).

| Chrome | Shell (Kotlin composable) | New in R5? |
|---|---|---|
| LCARS_SPLIT_FRAME | LcarsSplitFrameShell | no |
| TOP_PIVOT | MetroPivotShell | no |
| LEFT_RAIL | RuleAndRailShell | no |
| BOTTOM_TERMINAL | TerminalWireframeShell | no |
| BOTTOM_EDITORIAL | PressEditorialShell | no |
| BOTTOM_DOCK | PolishedGlassShell | no |
| ORBITAL_HUD | OrbitalHudShell | no |
| COMPACT_DOCK | CompactDockShell | no |
| PIP_BOY | PipBoyConsoleShell | **yes** |
| STARGATE_COMMAND | StargateCommandShell | **yes** |
| LIQUID_GLASS | LiquidGlassShell | **yes** |
| M3_EXPRESSIVE | M3ExpressiveShell | **yes** |

Wide breakpoint: `maxWidth >= 680 dp` (Root.kt head :303) is the
wide (rail) form; below it is the narrow (dock / top-tab) form.
Linux mapping: `lp_designpackshells_shell_for_chrome` is the pure
table; `lp_designpackshells_wide_breakpoint_dp()` is 680.0f.
Qt consumption: a `QStackedWidget` (or a `when`-equivalent
switch on the active pack's chrome) selecting one of 12 shell
widgets; the window-width breakpoint is 680 dp ×
device-pixel-ratio.

Every shell hides its bottom bar when the IME is visible
(`rememberImeVisible`, Root.kt — now `internal` so the new
file can use it). On Linux there is no soft-keyboard IME; the
equivalent is "on-screen keyboard / compose focus visible" —
the Qt shell hides the dock while a text field has focus only
if it implements that behaviour; it is NOT required to fake
Android IME insets.

## 2. The four shells (DesignPackShells.kt)

All four take the same 12 arguments + a content slot. Colours
are scheme ROLES everywhere (D-C353-1) — no palette values, no
ARGB hex in the diff. The 10 missing palettes (D-C350-8) are
NOT needed by R5: all ten keys grep zero hits in both R5 files.

### 2.1 Pip-Boy Console (9) — `PipBoyConsoleShell` (:99)

- Wide rail: 118 dp, "[ PIP-OS ]" header, 1.5 dp dividers,
  rail tabs 48 dp min height, 2 dp corners, active
  primaryContainer alpha 0.65, border 1.5 dp (active) /
  0.75 dp (inactive).
- Title "[ $title ]" (bracketed), subtitle uppercased.
- Mobile (narrow): notched top tab bar — tabs 56 dp min
  width, 48 dp min height, 1.1 sp letter spacing, active
  tab drawn as a rising notch (left/top/right borders).
- Bottom telemetry bar (narrow only, hidden when IME
  visible): three cells TAB / BAL / STAT (values: selected
  tab label uppercased / balance / presence status label
  uppercased).
- CRT scanline overlay at the end, enabled =
  `LocalCrtEffectsEnabled.current` — see §4.
- Test tags: `shell_pipboy_root`, `shell_pipboy_rail`,
  `shell_pipboy_top_tabs`, `shell_pipboy_telemetry_bar`,
  `pipboy_crt_scanline_overlay`. There is NO `shell_pipboy_dock`
  — the bottom bar is the telemetry bar (D-C353-10).

### 2.2 Stargate Command (10) — `StargateCommandShell` (:379)

- 7-chevron telemetry strip across the top edge: 10 dp high,
  6 dp gaps, 4 dp tip; locked chevron = primary, engaged
  (before active) = secondary alpha 0.7, else outlineVariant
  alpha 0.45. Active chevron = `selectedTab.ordinal`
  coerced into [0, 6] (7 tabs, 7 chevrons).
- Wide rail: 96 dp, "SGC" header (2 sp letter spacing),
  rail tabs 52 dp min height, 4 dp corners.
- Subtitle "CHEVRON N · ..." (N = active chevron + 1).
- Bottom dock (narrow only): tabs 52 dp min height, 9 sp
  labels, active indicator bar 18 dp wide (8 dp inactive),
  2.5 dp high.
- Test tags: `shell_stargate_root`, `shell_stargate_rail`,
  `shell_stargate_dock`. The chevron strip carries NO testTag
  in source — it has geometry but no slot (D-C353-10).

### 2.3 Liquid Glass (11) — `LiquidGlassShell` (:635)

- Floating frosted capsule canopy + bottom navigation island.
- Rail: 84 dp wide, 28 dp corners, surfaceContainerHigh
  alpha 0.84; top capsule 0.86, dock 0.88; glass rim vertical
  gradient onSurface 0.26 → primary 0.18; tonal/shadow
  elevation 6 (rail/dock), 4 (top capsule).
- Rail tabs: 52 dp min height, 20 dp pill, 20 dp icons.
  Dock tabs: 48 dp min height, 22 dp pill, 19 dp icons,
  10 sp labels.
- Labels NOT uppercased (the only shell of the four that
  keeps the tab label verbatim).
- Test tags: `shell_liquid_glass_root`, `shell_liquid_glass_rail`,
  `shell_liquid_glass_dock`.

### 2.4 M3 Expressive (12) — `M3ExpressiveShell` (:851)

- Material 3 `NavigationRail` + `NavigationBar` with oversized
  pill active indicators, surfaceContainerLow background,
  content Surface with 24 dp top corners; subtitle in primary
  SemiBold.
- NO fixed rail width / tab min-height in source
  (NavigationRail defaults) — unpinned here (-1.0f,
  D-C353-2). Qt consumption: use the Qt navigation defaults
  for the rail; do NOT invent a width from the other shells.
- Test tags: `shell_m3_expressive_root`,
  `shell_m3_expressive_rail`, `shell_m3_expressive_dock`.

## 3. Surface-slot mapping as Linux defines it (D-C353-10)

Slots: ROOT / RAIL / DOCK / TOP_TABS / TELEMETRY_BAR /
CRT_OVERLAY. A shell has only the slots its source declares:

| Shell | root | rail | dock | top_tabs | telemetry_bar | crt_overlay |
|---|---|---|---|---|---|---|
| Pip-Boy | ✓ | ✓ | — | ✓ | ✓ | ✓ |
| Stargate | ✓ | ✓ | ✓ | — | — | — |
| Liquid Glass | ✓ | ✓ | ✓ | — | — | — |
| M3 Expressive | ✓ | ✓ | ✓ | — | — | — |

`lp_designpackshells_slot_test_tag` returns
LP_INVALID_ARGUMENT for a slot the shell does not have, and
for the 8 pre-existing shells (their testTags are out of R5
scope — never invent a tag). The chevron strip is geometry
only (§2.2), never a slot.

## 4. CRT — the reconciliation (D-C353-4)

THE ONE RULE: **host default-true.**

- Prefs `crt_effects_enabled` defaults true
  (Prefs.kt:27: `sp.getBoolean("crt_effects_enabled", true)`).
- `ViewerHost.crtEffectsEnabled` (ViewerHost.kt:345) is a
  `MutableStateFlow` seeded from prefs; `setCrtEffectsEnabled`
  (:940–941) writes prefs + the flow.
- `LocalCrtEffectsEnabled` defaults true (Theme.kt:56);
  the `LinkpointTheme` parameter defaults true (:246) and
  provides it (:270).
- Root.kt:76/:81 collects `host.crtEffectsEnabled` and passes
  it to `LinkpointTheme` — this is the host session verb R5
  wires: `lp_designpackshells_crt_set_host` (the ONE counted
  session verb in this section; LP_NOT_LINKED in the stub
  until the export lands).
- The stub keeps UNSET (−1) → OFF branch in the pure helpers
  (the R2/R3/R4 convention) until the host verb runs:
  `lp_designpackshells_crt_effective` is 1 iff state == 1.
  `lp_designpackshells_crt_host_default()` pins 1.

`CrtScanlineOverlay` (DesignPackShells.kt :44, public): step
3 dp, stroke 1 dp; light — line alpha 0.045, glow 0.03,
vignette 0.06; dark — line 0.14 (black), glow 0.045,
vignette 0.22 (black); radial gradient stops 0.0 / 0.68 / 1.0,
centre (0.5w, 0.45h), radius max(w, h) × 0.78.
`lp_designpackshells_crt_overlay_active` is 1 iff chrome is
PIP_BOY and the state is 1 — the same rule as the R2
live-preview predicate `lp_appearance_live_preview_crt_overlay`.

Only Pip-Boy renders the overlay. Stargate / Liquid Glass /
M3 Expressive never do, whatever the CRT state.

R5 consumes the R2 toggle (`LpAppearanceCrtState`,
`lp_appearance_crt_set` / `is_enabled` /
`lp_appearance_crt_switch_visible` — switch visible iff
PIP_BOY and a toggle handler exists); R2's
AppearancePicker live-preview calls `CrtScanlineOverlay`
when `isPipBoy && crtEffectsEnabled` (AppearancePicker.kt
:345–346) — R5 defines the component R2 calls. R3's
PeopleScreens reads `LocalCrtEffectsEnabled` (:471); R4's
MoreScreens passes `crtEnabled` into the settings panel
(:808–816).

NEW GAP D-C353-12 (found by the harness, not fixed here):
the R2 preview predicate reads UNSET (−1) as ON
(`crt_enabled != 0`), while the R5 shell overlay, the R3
radar CRT helpers and `lp_appearance_crt_is_enabled` all
read UNSET as OFF (`== 1`). While the CRT state is UNSET
the Appearance Picker live preview would show scanlines
and the Pip-Boy shell would not. In Android there is no
UNSET (the value is a Boolean, default true), so this only
bites the pre-host Linux stub; the fix belongs to the R2
contract (align the predicate to `== 1`).

## 5. Account Hub (Root.kt diff — HeaderActionIcons rework)

Three anchors in the top bar: 1 — compact L$ balance pill;
2 — theme & layout selector (appearance button); 3 —
unified Account Hub (avatar + presence dot).

The hub sheet (`account_hub_sheet`) holds: resident header
(account label + grid label + presence label + balance),
presence quick-switch strip (chips
`account_hub_presence_<status>`, auto-reply button
`account_hub_autoreply_button`), Teleport History section
(shown iff `canGoBack || canGoForward` — the TP Back /
Forward buttons MOVED here from the top bar, same testTags
`topbar_teleport_back_button` /
`topbar_teleport_forward_button`, same enablement, same
callbacks, sheet dismissed first), Switch Alt Account row
(`topbar_alt_switcher_button`), and a separate
error-outlined Log Out footer button (`topbar_logout_button`
— never next to theme). Profile is a "My Profile"
FilledTonalButton in the sheet (`topbar_my_profile_button`).

Presence dot reuses the cycle-343 rule via
`lp_more_presence_dot_role`: ONLINE → PRIMARY, AWAY →
TERTIARY, BUSY → ERROR. The presence label reuses
`lp_presence_status_label`. The alt switcher reuses the
cycle-341 saved-accounts contract.

Qt consumption: a modal bottom sheet / dialog with the same
sections in the same order; keyboard-first (Tab through the
sections, Enter activates, Esc dismisses — the sheet is a
dialog, not a phone bottom sheet, on the Linux desktop).

## 6. What R5 does NOT touch

- Forward/back movement: zero movement-dispatch hits in
  either R5 file (D-C353-6). The only forward/back hits are
  teleport-history Back/Forward, which RELOCATE with
  behaviour unchanged. `lp_movement_dispatch` keeps fwd
  and turn as SEPARATE parameters; no NEUTRAL-reset call
  site is added on this path (D-C353-5 — no new
  setLayout/setPalette call site; those are pre-existing
  context).
- V-910.1: LCARS chat-bar input 20/10/20/10 + feed 16/8/8/8
  re-pinned in the harness as non-regression (D-C353-7);
  neither R5 file touches WorldChatBar.
- Palettes: the 10 new palettes (D-C350-8) are not needed
  (D-C353-1); the palette-parity piece stays queued.
- The 8 pre-existing shells' geometry: out of R5 scope
  (`lp_designpackshells_geometry` returns
  LP_INVALID_ARGUMENT for them).
- Any Qt widget, Filament/renderer, dispatch/movement/
  joystick, or destination-screen symbol.

## 7. Traps — do NOT copy these

- Do NOT give Pip-Boy a dock slot: its bottom bar is the
  telemetry bar, not a dock (D-C353-10).
- Do NOT give the chevron strip a testTag: source has none.
- Do NOT uppercase Liquid Glass tab labels: source keeps
  them verbatim (the only shell of the four that does).
- Do NOT invent an M3 Expressive rail width: source has
  none (NavigationRail default).
- Do NOT render the CRT overlay on Stargate / Liquid Glass /
  M3 Expressive: Pip-Boy only.
- Do NOT "fix" the R2 predicate's UNSET handling inside R5:
  it is D-C353-12, recorded for the R2 contract.
- Do NOT treat the teleport Back/Forward relocation as a
  movement change: it is a UI move; the callbacks are
  `host.session.teleportBack()` / `teleportForward()`,
  unchanged.
- Do NOT copy the Android IME rule literally: on Linux the
  dock hides only if the Qt shell implements a
  focus-visible equivalent; do not fake Android IME insets.

## 8. Verification

`tools/designpackshells_harness.cpp` — 210 checks, 0 failures
(g++ -std=c++17 -Wall -Wextra, zero warnings): dispatch
table (14), shell names (26), slot tags (34), geometry
(26), wide breakpoint (1), CRT overlay active + R2
cross-checks + D-C353-12 divergence pins + R2 switch
non-regression (15), CRT overlay params (14), CRT
reconciliation incl. the one session verb + R2 struct
non-regression (14), chevron strip + active index + colours
(27), telemetry cells (8), Account Hub tags/dot/visibility
(27), V-910.1 non-regression (4). Full suite TOTAL 15836
[ok] across 136 harnesses (15626 cycle-352 baseline + 210
designpackshells — exact; per-harness [ok] counts diffed vs
scratch-c352-linux show zero drift, only the new
designpackshells_harness line), 0 "[FAIL]" lines anywhere,
zero compile warnings, all exits 0. Run log at Linux goal
hidden_files/scratch-c353-linux/run_all.log. Login + animesh
harnesses re-run after the stub extension, still
base_not_linked as expected. Local OpenSim answers on
127.0.0.1:9000 (HTTP 404 = grid listening).

PENDING (honest, not faked): Qt 6 build (no Qt 6 on VM);
base .so link (no C ABI export yet — this section is pure
dispatch tables + style tables plus the CRT host verb, so
nothing here waits on the export except the eventual Qt shell
widgets consuming it and the host CRT session verb);
live DesignPackShells legs (shell rendering against the real
scheme + a live session, CRT toggle round-trip from the
settings panel, Account Hub teleport-history + alt switching)
wait on Qt 6 + the future shell UI. The §1c remainder is now
COMPLETE on Linux at contract level (R1–R5 all landed); the
palette-parity piece (10 new palettes + family() sets) is
queued alongside. D-C353-12 (R2 predicate UNSET divergence)
is queued for the R2 contract.
