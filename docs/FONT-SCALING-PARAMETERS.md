# FONT-SCALING-PARAMETERS.md — whole-UI font scaling (be19cf5b slice 6)

Mirror cycle 144 (Dec 4, 2026). Slice 6 of the 13-file be19cf5b
bundle, landed on linkpoint-pc remote main be19cf5b (local twin
c257520, tree ac5a4e02). Source: AccessibilitySettings.kt
`PcUiFontScale` object + Main.kt `applyTextScaleToChatPanes`
wiring (+3) + SelfTest.kt runPass2 p2 vector — read from the
twin, which is READ-ONLY reference (do not modify pc-seed).

## §1 — What slice 6 is

Before this chunk, TextScale reached only the three chat panes
(local chat + IM + group transcripts). Slice 6 walks the WHOLE
session frame: every component's font is re-derived from the
ORIGINAL size captured on first walk, so switching scales
repeatedly never compounds, and SYSTEM (1.0x) restores the
originals exactly. The design anchor is the official viewer's
font scaling, which covers the whole UI; accessibility is
Linkpoint's lead lane.

What already existed (NOT this slice): the U-74 accessibility
pack in `include/linkpoint_base.h` — `LP_ACCESSIBILITY_TEXT_
SCALE_*` (system 0 / large 1 / extra_large 2), factors 1.25x /
1.50x, `lp_accessibility_text_scale_factor`,
`lp_accessibility_scaled_pt` (T2/T3 goldens), and the counted
session verbs `lp_accessibility_get/set_settings` over the
`# linkpoint-accessibility-settings v1` format text. Slice 6
adds ONLY the whole-tree apply contract; the pure scaled-size
function shares the U-74 factor rule (one rule, single source).

## §2 — The model (pinned values)

| Item | Value (pinned) |
|---|---|
| SYSTEM multiplier | 1.0x — follow the Qt application font, no multiplier (D-A11Y-L9) |
| LARGE multiplier | 1.25x |
| EXTRA_LARGE multiplier | 1.50x |
| Goldens | 12pt → 15.0 / 18.0; 14pt → 17.5 / 21.0; 16pt → 20.0 / 24.0 |
| Base-size capture | On FIRST apply (first walk); the original is never overwritten by a later apply |
| Compounding | None — every apply re-derives from the captured ORIGINAL, never from the current size |
| SYSTEM restore | Exact — the originals come back byte-for-byte (12.0f, not 11.999) |
| Re-derive threshold | 0.01pt — a component already within 0.01pt of the target keeps its font (PC code) |
| Apply return | Node count — EVERY node with a font counts, including a no-op re-apply (K-FS-1: the PC KDoc says "(re)set" but the code counts every component that HAS a font) |
| Out-of-range scale | Pure scaled-size fails safe to 1.0x (U-74 factor rule); tree apply REJECTS with -1 and leaves sizes untouched |
| Negative base size | Pure scaled-size returns -1.0f; tree add rejects with -1 |
| Persistence | Rides the existing accessibility-settings file (no new file): `text_scale=system\|large\|extra_large` |
| XDG path | `~/.config/linkpoint/accessibility/<normalized-account>/accessibility-settings.txt` (U-74 pin) |
| Parse fail-safe | Unknown `text_scale` value → system; missing line → system; parse → serialize is byte-identical |

## §3 — Qt 6 consumption (Linux parameters)

- **Settings UI:** the Text size row lives in Settings →
  Accessibility (the U-74 section): a combo box with
  System / Large / Extra Large, bound to the stored
  `text_scale`. Changing it writes the accessibility-settings
  file (atomic write, the existing pattern) and applies the
  scale to the whole session window immediately — no restart.
- **The walk (specified, NOT built — no Qt 6 on this VM):**
  a recursive walk over the session window's widget tree
  (menus, toolbars, dock widgets, dialogs, chat panes —
  everything the user sees). For each widget with a font:
  read the original point size from a Qt dynamic property
  (e.g. `linkpointBasePointSize`, set on first walk — the
  model equivalent of the PC's `linkpoint.baseFontSize`
  client property); derive the target with
  `lp_ui_font_scaled_size(base, scale)`; set
  `QFont::setPointSizeF(target)` when the difference
  exceeds 0.01pt. The walk MUST NOT re-derive from the
  current size — that is the compounding trap slice 6
  exists to close.
- **Chat panes:** the walk subsumes the old chat-only reach.
  No separate chat-pane scaling path survives — the three
  panes are ordinary nodes in the tree. (On the PC the
  chat-pane code still runs for its own base-size
  bookkeeping; on Linux there is no second bookkeeping —
  one walk, one property.)
- **Font family:** untouched. Only the point size moves;
  the family, weight and style come from the theme/Qt
  application font as before.
- **Keyboard-first:** the combo box is reachable by Tab,
  operable by arrow keys + Enter, Esc closes the Settings
  sheet without applying a pending change (the sheet's
  existing cancel rule). No mouse-only path.
- **Resizable window:** the Settings sheet and the session
  window are resizable; scaling never changes window
  geometry — text reflows inside the existing layout.
- **High-DPI note:** SYSTEM = 1.0x follows the Qt
  application font, which already carries the desktop's
  DPI scaling (D-A11Y-L9). The multipliers apply ON TOP
  of that — a Large user on a 200% desktop gets 1.25x
  the already-scaled font, never a second DPI multiply.

## §4 — Test vectors (harness V-FS-1..V-FS-6)

- V-FS-1 (pure goldens): scaledSize(12, LARGE) == 15,
  SYSTEM == 12, EXTRA_LARGE == 18; 16 → 20/24; 14 →
  17.5/21; 0 → 0; negative → -1; out-of-range scale fails
  safe to 1.0x; agreement with `lp_accessibility_scaled_pt`.
- V-FS-2 (PC SelfTest p2, verbatim shape): one node, base
  12; apply EXTRA_LARGE → 18, count 1; repeat → still 18
  (no compounding), count 1; SYSTEM → 12 exactly; base
  still 12; destroy(NULL) safe.
- V-FS-3 (multi-node hop): nodes 12/14/16; LARGE →
  15/17.5/20; EXTRA_LARGE → 18/21/24 (re-derived from
  base, NOT from 15/17.5/20); back to LARGE → 15/17.5/20
  (not 22.5); SYSTEM → 12/14/16 exactly.
- V-FS-4 (errors): NULL tree everywhere → -1/-1.0f;
  negative add rejected, count stays 0; unknown ids →
  -1.0f; apply scale 99 → -1, sizes untouched; empty
  tree applies to 0 nodes.
- V-FS-5 (persistence): parse `text_scale=extra_large`
  → serialize keeps it → parse → serialize byte-identical;
  unknown value fails safe to system; missing line defaults
  to system; the stored scale drives the same 18.0f.
- V-FS-6 (threshold + count): SYSTEM on a SYSTEM tree
  still returns count 1 (K-FS-1) and stays exactly 12;
  repeat LARGE returns count 1 and stays 15.

## §5 — Traps, gaps and open items

- K-FS-1 (OPEN, coordinator-owned — landed as-shipped):
  the PC KDoc's "(re)set" wording vs the code's count-every-
  component-with-a-font. The Linux model follows the CODE.
  If the PC KDoc is ever corrected to match, nothing changes
  here; if the PC code is ever changed to count only
  re-derived components, all five platforms change together.
- G-FS-L1: the Qt walk is specified, not built — no Qt 6 on
  this VM. The walk must be verified on a Qt 6 machine:
  open the session window, switch System → Large → Extra
  Large → System, and confirm every visible label changes
  size and returns exactly.
- G-FS-L2: the `linkpointBasePointSize` dynamic-property
  NAME is this contract's choice (mirroring the PC's
  `linkpoint.baseFontSize`); Qt property names cannot
  contain dots, hence the camelCase form. Any Qt-side rename
  must update this doc + the harness comment together.
- G-FS-L3: widgets created AFTER a scale is applied (new
  dialogs, new dock widgets) must be walked at creation
  time — the walk is not a one-shot. The shell owns the
  "apply on show" hook; this contract does not declare a
  symbol for it.
- G-FS-L4: the 0.01pt threshold is a float comparison —
  Qt's `QFont::pointSizeF()` returns double; the shell
  converts with the same 0.01 tolerance, never an exact
  equality check.
- O-FS-1: whether the text-scale combo also offers a
  custom percentage (the official viewer's UI Size slider
  is a continuum) is Joe's call — v1 ships the three
  enum values only.

## §6 — Live legs (wait on the .so + Qt 6 + a live session)

- L-FS-1: on a Qt 6 machine, open the session window,
  switch the Text size combo System → Large → Extra Large
  → System; confirm every visible label changes size and
  returns exactly (G-FS-L1).
- L-FS-2: quit and relaunch with `text_scale=extra_large`
  stored; confirm the window opens already scaled, and a
  fresh dialog opened mid-session renders scaled (G-FS-L3).
- L-FS-3: corrupt the settings file (`text_scale=huge`);
  confirm the client opens at SYSTEM size and never blinds
  itself (V-FS-5e is the harness half).

## §7 — What was deliberately NOT declared

- No QFont / QWidget / Qt symbol — the walk is shell-side;
  the C ABI carries the rule + the model, never the widgets.
- No Filament / rendering symbol — font scaling touches
  UI text only; the 3D view's text (nameplates, HUD) is
  NOT scaled by this slice (the HUD text-scale question
  is a follow-up, not slice 6).
- No per-widget font-family symbol — family is the theme's.
- No DPI / system-font-scale symbol — SYSTEM = 1.0x follows
  the Qt application font (D-A11Y-L9).
- No chat-pane-only verb — slice 6 supersedes the chat-only
  reach; the old surface is the walk now.
- No new persistence file or path symbol — the existing
  accessibility-settings file carries `text_scale`.
- No custom-percentage / slider symbol (O-FS-1).
