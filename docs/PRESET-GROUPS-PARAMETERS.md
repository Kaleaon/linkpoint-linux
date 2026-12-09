# Collapsible preset groups in the appearance picker — Linux parameters

Mirror cycle 115 (Dec 3, 2026): collapsible preset groups,
LANDED in Kaleaon/Linkpoint-Android remote main `c3c5a6e0`
(16:17:08 CST, parent `6bb511b5`; +257/−30, 3 files).
C ABI contract: `include/linkpoint_base.h`, "Collapsible
preset groups in the appearance picker" section. Harness:
`tools/preset_groups_harness.cpp` (91 checks).

Sources pinned field-for-field via the GitHub API (PAT
route) this cycle — NOT from the stale local Android tree:
`AppearancePicker.kt` (blob
`6dcb1fe69617f975b56bb9c8bc2a559c890829ae`),
`SettingsThemeStyle.kt` (blob
`ba8b27eed3387456b4a1d2c0fee2e44a5e20a867`),
`SettingsThemeStyleTest.kt` (blob
`e2a1a10a00883fa0959ff12e0da9e76ae27a2c18`), plus the
parent versions of all three at `6bb511b5` (diffed
locally) and `LayoutPacks.kt` at `c3c5a6e0` for the
`PaletteFamily` labels + `family()` mapping. All saved in
goal `hidden_files/scratch-c115/` with `commit.json`.

## 1. What the trunk commit actually adds

The diff vs parent `6bb511b5` touches ONLY the colour
preset section of `AppearanceColourPackSection` and the
`PresetGroupHeaderStrip` parameters. Layout pack tiles,
wireframe previews, palette rows, the family filter
chips, `PRESET_GROUP_ORDER`, `presetGroupAccent` /
`sectionAccent` / `presetGroupTagline` all pre-existed;
the Linux catalogue contract for them is cycle 35
(`docs/LAYOUT-THEME-PARAMETERS.md`).

- **All groups start minimized.** `expandedGroupKeys` is
  a `rememberSaveable` empty list; a group shows its
  palette rows only after the user expands it. The trunk
  test asserts the empty-list initialiser in source.
- **"Colour Presets (N)" title** (N = 51, cycle 337) + an **Expand
  all / Minimize all toggle** acting on the VISIBLE
  groups only (`allVisibleExpanded` is false when no
  group is visible).
- **Active-preset summary strip**, always visible even
  when every group is minimized: the active palette's
  five swatches (`bg`, `surf`, `pri`, `sec`, `sec2`) +
  "Active: \<name\>" + "\<group label\> · Tap any preset
  group below to expand".
- **One collapsible Surface per visible group**: a 56 dp
  minimum toggle header (Role.Button, onClickLabel
  "Expand \<label\>" / "Minimize \<label\>", semantics
  stateDescription "Expanded" / "Minimized"); border
  1.5 dp in the group accent when the group contains the
  active preset OR is expanded, else 1 dp outline;
  `surfaceContainer` when expanded,
  `surfaceContainerLow` when minimized; palette rows
  inside `AnimatedVisibility` (fade + expand/shrink
  vertically) under a divider.
- **Header preview swatches** (`PresetGroupHeaderStrip`):
  the group CONTAINING the active preset previews the
  active palette's five tokens (`bg`, `surf`, `pri`,
  `sec`, `sec2`); any other group previews the first six
  palettes' `pri` token; shown ONLY while minimized
  (`expanded != true`). The header also gains an active
  preset badge (the active palette's name), a
  "$count presets" count badge (the parent's "$count" is
  superseded), and an ExpandLess / ExpandMore icon
  whenever the expanded state is known (`expanded !=
  null`).
- **Family filter decides what renders**: ALL renders
  `PRESET_GROUP_ORDER` (TERMINAL_NEON, CONSOLE_AMBER,
  METAL_JEWEL, DAYLIGHT); a single family renders just
  that family. Empty groups are skipped (none are empty
  — the trunk test asserts every non-ALL group is
  non-empty).
- **Haptics** (`CHIP_TAP`) fire on toggle / expand-all /
  palette-select. There is no haptic symbol in the Linux
  contract — haptics are an Android shell behaviour.

## 2. The Linux contract

- **Expanded set = a 4-bit mask** (bit = `1u <<` order
  index: TERMINAL_NEON 1, CONSOLE_AMBER 2, METAL_JEWEL 4,
  DAYLIGHT 8). ALL is a filter, not a group, and has no
  bit. The mask math (`lp_preset_group_toggle`,
  `lp_preset_group_expand_all` /
  `lp_preset_group_minimize_all`,
  `lp_preset_group_all_visible_expanded`,
  `lp_preset_group_visible_mask`) is PURE and the stub
  computes it for real.
- **Header model** (`LpPresetGroupHeader`, filled by
  `lp_preset_group_header`): family, label, tagline,
  count, expanded tri-state (-1 unknown / 0 minimized /
  1 expanded — this call never produces -1; the shell
  uses -1 only for headers whose state it does not
  know), `has_active_preset` + `active_preset_name`,
  `preview_count` + `preview_argb` (5 for the active
  group, up to 6 otherwise).
- **Active summary** (`LpPresetGroupActiveSummary`,
  `lp_preset_group_active_summary`): key, name, family
  label, five swatches in fixed token order bg, surf,
  pri, sec, sec2.
- **Session verbs** (`lp_preset_group_get/set_expanded_mask`,
  `lp_preset_group_get/set_selected_family`) echo the
  defaults (mask 0, filter ALL) and return
  `LP_NOT_LINKED` until the export lands.
- **Family labels** (LayoutPacks.kt, verbatim): ALL
  "All", TERMINAL_NEON "Terminal & Neon", CONSOLE_AMBER
  "Console & Amber", METAL_JEWEL "Metal & Jewel",
  DAYLIGHT "Daylight".
- **Taglines** (SettingsThemeStyle.kt, verbatim):
  ALL "All curated colour packs across every preset
  group"; TERMINAL_NEON "High-contrast telemetry,
  phosphor & neon dark themes"; CONSOLE_AMBER "LCARS,
  warm amber, crimson & tactical command palettes";
  METAL_JEWEL "Deep jewel tones paired with gold,
  silver, bronze & platinum"; DAYLIGHT "High-legibility
  paper, aero, civic & glacial light themes".
- **Counts** (cycle 337, mirror cycle 337): TERMINAL_NEON 16, CONSOLE_AMBER 12,
  METAL_JEWEL 12, DAYLIGHT 11, ALL 51.

## 3. Qt 6 consumption (Linux parameters)

- The appearance picker is a resizable `QDialog` (or a
  docked panel in the Settings window) — NOT a bottom
  sheet; the phone's 84%-height sheet has no desktop
  equivalent. Groups are collapsible sections: a header
  row (group label + tagline + "$count presets" badge +
  active-preset badge + chevron + preview swatch strip)
  above the palette rows, toggled by click, Space, or
  Enter, with the expanded/collapsed state exposed
  through `QAccessible::State` (expanded/collapsed) so
  screen readers announce it the way the trunk's
  `stateDescription` does.
- **Keyboard-first**: Tab moves between the Expand all /
  Minimize all button, the family filter radio group,
  each group header, and the palette rows inside an
  expanded group; Space/Enter toggles the focused group
  header; arrow keys move within the palette list; Esc
  closes the picker (the trunk's sheet close button is
  the 48 dp Close icon — the desktop equivalent is the
  dialog close button + Esc).
- **Preview swatches** are drawn as small colour chips
  (active group: 5 chips of the active palette;
  other groups: up to 6 chips of the group's `pri`);
  hidden while the group is expanded, exactly like the
  trunk's `expanded != true` guard.
- **Active summary strip** sits above the groups and is
  always visible: 5 chips + "Active: \<name\>" + group
  label. It is the only place the active palette is
  named while all groups are minimized.
- **Expanded state is session-only**: kept in memory per
  appearance window (the trunk's `rememberSaveable`),
  NOT written to `theme.json` v1 and NOT surviving a
  restart — a fresh picker opens with all groups
  minimized. The selection itself (layout / palette
  keys) is unchanged and still goes through `lp_theme_*`
  into `theme.json`.
- **XDG config**: no new file. The picker reads the
  selection from `~/.config/linkpoint/theme.json` v1
  (D-L-THEME-6); expanded state lives nowhere on disk.
- **Animation**: the trunk's `AnimatedVisibility` (fade
  + expand/shrink) maps to a `QPropertyAnimation` on the
  rows container's maximum height + opacity; the
  contract carries no animation symbol — timing is a
  shell choice (respect the reduced-motion setting: when
  animations are off, expand/collapse is instant).
- **Haptics**: none on desktop — no symbol, no stub.

## 4. Traps (do not "fix" them)

- The default is ALL MINIMIZED. A shell that opens
  with groups expanded breaks parity with the trunk
  test.
- Expand-all / minimize-all touch VISIBLE groups only.
  A filtered-out group keeps its bit — switching the
  filter back must restore its previous state.
- `allVisibleExpanded` is false when no group is
  visible (the `isNotEmpty()` guard) — the toggle then
  reads "Expand all", never "Minimize all" on an empty
  list.
- The preview rule is ACTIVE group = active palette's
  five tokens, OTHER group = first six palettes' `pri`
  — never the other way round. The first-six list is in
  TRUNK order (aero, paper, nouveau, calm, solarpunk,
  frost for DAYLIGHT), not alphabetical.
- The count badge reads "$count presets", not "$count".
- The active summary shows even when everything is
  minimized — it is the only active-preset affordance
  in the minimized state.
- The expanded mask is session-only. Persisting it to
  `theme.json` would be a behaviour change, not a port.
- The 56 dp minimum header height is a touch target on
  Android; on desktop it is a minimum row height, not a
  tap target — do not scale it up for a mouse.

## 5. Vectors (transcribed from the trunk test + diff)

- T1 — every non-ALL group is non-empty (trunk test):
  TERMINAL_NEON 16, CONSOLE_AMBER 12, METAL_JEWEL 12,
  DAYLIGHT 11 (cycle 337, mirror cycle 337).
- T2 — all groups default to minimized (trunk test
  asserts `mutableStateOf(emptyList<String>())` in
  source + `AnimatedVisibility(` + the three testTags
  `preset_group_toggle_${...}`,
  `colour_presets_expand_all_toggle`,
  `colour_presets_active_summary` + `ExpandLess` /
  `ExpandMore` in the style source). The harness checks
  the contract side: default mask 0, every header
  MINIMIZED at mask 0.
- T3 — expand-all on the visible set, then
  minimize-all, round-trips the mask (G6).
- T4 — filter to one family: only that family's group
  renders; expand-all then touches only that bit (G5 +
  G6).
- T5 — header previews: active group = active
  palette's five tokens (ink: bg 0xFF0A1112, surf
  0xFF101A1C, pri 0xFF6CFF9A, sec 0xFF3E4E5E, sec2
  0xFF8AD0B0); DAYLIGHT with active ink = aero/paper/
  nouveau/calm/solarpunk/frost `pri` (0xFF12729F,
  0xFF2C2C2C, 0xFF7B5737, 0xFF38779E, 0xFF1D7B43,
  0xFF1D63B8 — aero/solarpunk updated by D206, mirror cycle
  157); CONSOLE_AMBER caps at 6 (12 palettes, first lcars
  `pri` 0xFFF2A65A — cycle 337, mirror cycle 337); METAL_JEWEL caps at 6
  (first navy `pri` 0xFFD4AF37).
- T6 — count badge text: "16 presets", "51 presets",
  "0 presets" (G7).
- T7 — session verbs echo defaults + `LP_NOT_LINKED`
  (S1); out-of-range mask bits and invalid family
  values are `LP_INVALID_ARGUMENT` (S1 + E1).

## 6. Live legs (wait on the .so + Qt 6)

- L-PG-1 — open the picker fresh: all four groups
  minimized, active summary shows the active palette
  (default ink) with five swatches.
- L-PG-2 — expand one group: its palette rows appear
  (animated unless reduced motion), header chevron
  flips, border goes 1.5 dp accent; collapse returns
  to the minimized header with the preview strip.
- L-PG-3 — Expand all with filter ALL: all four groups
  expand; filter to DAYLIGHT, Minimize all: only the
  DAYLIGHT bit clears, the other three keep theirs.
- L-PG-4 — select a palette in another group: the
  summary strip updates (name + five swatches), the
  active badge moves to the new group, the old group's
  preview switches from five-token to first-six-`pri`.
- L-PG-5 — keyboard-only run: Tab to a header,
  Space toggles it, arrows move through rows, Enter
  selects, Esc closes; screen reader announces
  "Expanded" / "Minimized".
- L-PG-6 — restart the viewer: picker reopens with all
  groups minimized (session-only state is not
  persisted).

## 7. Base follow-ups

- BF-PG-1 — the base C ABI export itself (the header
  stays a documented target contract until the export
  lands; the session verbs are its shape).
- BF-PG-2 — the base port record: carry the expanded
  mask + family filter through the shell state only —
  no base-side persistence is wanted (session-only by
  design, §2); the base sessions must NOT add the mask
  to `theme.json` or any settings file.
