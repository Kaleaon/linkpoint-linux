# PR #12 accessible form controls + live-region semantics — Linux parameters (Qt 6 consumption)

Mirror cycle 90 (Dec 3, 2026). Trunk: PR #12, merged on
Linkpoint-Android main as `6f17fea9f6b381686a625aaa91f3b73d0605177c`
(parents `0fb524a8` + `b3a47522`; merged 2026-12-03T03:27:03Z =
21:27:03 CST Dec 2; 19 files, +1815/−651; 8 commits, author
google-labs-stitch[bot]). WCAG 2.2 SC 4.1.2, 1.3.1, 3.3.2 +
SC 4.1.3, 3.3.1, 1.4.1, 1.4.3, 1.4.11.
Contract: `include/linkpoint_base.h`, "PR #12 accessible form
controls + live-region semantics" section. This doc is the Qt 6
consumption of that contract: the login screen first, then the
control rows, sliders, live regions, chat announcements, teleport
progress/milestones, and the text-input focus rule. It is a
parameters doc, not a claim — the base half is NOT landed (the
base exports no C ABI yet), the Qt 6 build is pending (no Qt 6
on this VM), and no shell has run a live screen-reader leg.

Sources (read-only): the PR #12 file list + full new files
fetched via the GitHub API this cycle (saved in the Linux
goal's `hidden_files/scratch-c90/`: `pr12-files.json`,
`AccessibleControls.kt`, `AccessibleControlsTest.kt`,
per-file `.patch` files, `ColorContrast.kt`); the trunk
test vectors are reproduced verbatim in
`tools/pr12_a11y_harness.cpp`.

## 1. Login screen — first (the first screen a screen-reader user meets)

The Qt `LoginDialog` (cycle 1) gains the trunk's LoginScreen
migration, in this order:

| Trunk piece | Qt form |
|---|---|
| `ThemedCheckboxRow("Remember my name on this device")` — unchecking also clears save-password | One `QCheckBox` row, label + state in a single accessible name; unchecking clears the save-password check. Minimum size 44x44 px. |
| `ThemedCheckboxRow("Save password (encrypted)")` — checking also sets remember-me | One `QCheckBox` row, same shape; checking sets remember-me. The "Clear saved" button gets `enabled = !working` and a 44 px minimum height (trunk: `defaultMinSize(minHeight = 48.dp)` → 44 px on Linux, see §2). |
| `LoginUi.NeedsMfa` message → `linkpointPoliteStatus()` | The MFA prompt `QLabel` is a polite live region: Orca announces it when it appears, without interrupting typing. |
| `LoginUi.Failed` message → `linkpointAssertiveAlert()` | The failure `QLabel` is an assertive live region: Orca interrupts and announces the failure immediately (SC 3.3.1). |
| AddCustomGridDialog "Checking grid info…" row → `linkpointPoliteStatus("Checking grid info…", mergeDescendants = true)` | The grid-probing row (spinner + text) is ONE polite focus stop with that announcement. |
| AddCustomGridDialog error → `linkpointAssertiveAlert()` | Grid errors are assertive, same as login failure. |

The login checkboxes are the FIRST rows in the doc because
login is the first screen; the same row shape then repeats
on every screen in §7. Nothing on the login screen keeps a
raw `QCheckBox` + separate `QLabel` pair — the label and the
indicator are one accessible object, exactly as the trunk
test forbids raw `Switch`/`Checkbox`/`RadioButton`/`Slider`
calls in the migrated screens.

## 2. The row contract and the 48 dp → 44 px translation

The trunk's rows are `>= 48.dp` (`MIN_CONTROL_ROW_HEIGHT`),
title + optional summary + indicator merged into ONE
`Role.Switch` / `Checkbox` / `RadioButton` TalkBack focus
stop (the inner indicator has `onCheckedChange = null` /
`onClick = null` — it is never separately focusable).

Linux translates, never copies:

- **Target floor is 44 px** (`LP_A11Y_MIN_TARGET_PX`), the
  design-check loop's floor (44 px across login, chat,
  console, keypad, search, dock-edit surfaces). Every a11y
  control gets a Qt minimum size of 44x44 px.
- **48 dp is carried for reference only**
  (`LP_A11Y_MIN_ROW_HEIGHT_DP`) so the translation stays
  auditable. Do NOT present 48 as a Linux-measured pixel
  size, and do NOT claim a 48 px Linux row.
- **One focus stop per row**: a `QCheckBox`/`QRadioButton`
  row exposes ONE `QAccessibleInterface` (role + name +
  value + state). The summary is the accessible
  description, not a second stop. A `QGroupBox`/`QButtonGroup`
  wraps radio groups (the trunk's `Modifier.selectableGroup()`).
- **Disabled rows** keep their name + state and report
  disabled; they never vanish from the tab order silently
  (the trunk keeps `enabled = !working` on the login rows).

Roles map to Qt as: Switch/Checkbox →
`QCheckBox`; RadioButton → `QRadioButton`; Button →
`QPushButton`; Slider → `QSlider` with accessible name =
label and accessible value text = the formatted string
(§3), never a raw float.

## 3. Sliders — domain-formatted values, never raw floats

`lp_a11y_format_slider_value` transcribes the trunk's seven
units exactly (there is NO ARC unit — the brief's
"integer/ARC" is the trunk's INTEGER; do not invent one):

| Unit | Input | Output | Trunk vector |
|---|---|---|---|
| PERCENT | normalized 0..1 | `round(v*100)%` | 0.75 → `75%`, 0 → `0%`, 1 → `100%` |
| DEGREES | degrees | `round(v)°` | 15.2 → `15°`, −28.1 → `−28°` |
| MEGABYTES | MB | `round(v) MB` | 256 → `256 MB` |
| MILLIMETERS | mm | `%.1f mm` | 64 → `64.0 mm` |
| METERS | m | `%.1f m` | 4.5 → `4.5 m` |
| MULTIPLIER | × | `%.2fx` | 1.25 → `1.25x` |
| INTEGER | count | `round(v)` | 120000 → `120000` |

Rounding is **Kotlin's `roundToInt`** (half UP toward +∞:
−28.5 → −28), NOT C `roundf` (half away from zero:
−28.5 → −29). The stub implements the Kotlin rule and
the harness pins the halves (−28.5°, 0.025 → `3%`,
−0.5° → `0°`). PERCENT takes a NORMALIZED value; every
other unit takes the domain value directly — passing a
raw 0..1 float to DEGREES is a bug, not a rounding choice.

Trunk slider placements mirrored: SoundScreen 5 PERCENT
sliders, VoiceUi 1 PERCENT slider, MoreScreens 4 sliders
(MULTIPLIER, MEGABYTES, INTEGER + 1 more), ParcelAdminScreen
1, OutfitsAppearanceScreen 1, PhototoolsDrawer 3. The Qt
`QSlider` shows the formatted value as its accessible
value text AND as its visible value label (the trunk's
header row shows label left, formatted value right).

## 4. Live regions — polite vs assertive

| Politeness | Trunk | Qt / AT-SPI | Used for |
|---|---|---|---|
| Polite | `LiveRegionMode.Polite` | Non-interrupting announcement | Status text, filter counts, validation feedback, progress notices, MFA prompt, grid probing, loading status, chat announcements (SC 4.1.3) |
| Assertive | `LiveRegionMode.Assertive` | Interrupting announcement | Script permission banner, login failure, grid errors, teleport errors (SC 4.1.3, 3.3.1) |
| None | (no modifier) | Announced only on focus | Ordinary labels and values |

`lp_a11y_announce(politeness, text)` is the shell→base
handoff: the base owns the TEXT (coalescer, validation,
status); the SHELL owns the delivery (Qt accessible
announcement → AT-SPI). There is no live AT-SPI session
symbol in the contract — no shell has run a live
screen-reader leg, and Orca delivery is specified here,
not probed. A polite announcement never interrupts typing;
an assertive one is reserved for the four cases above —
do not promote a status line to assertive because it
feels important.

## 5. Chat announcements — the coalescer

`LpChatAnnouncementCoalescer` (one per chat surface) is
the trunk's `ChatAnnouncementCoalescer`, state machine
verbatim:

1. **First ingest announces NOTHING.** It establishes the
   baseline high-water mark (max entry id) so historical
   scrollback is never re-announced on mount.
2. Later ingests queue only entries with `id > lastSeenId`
   that are NOT outgoing, NOT from a muted id, and NOT
   blank-text. (Muted is by `fromId` UUID; an entry with
   no `fromId` never matches a mute.)
3. `flush` emits only once the throttle window
   (1500 ms, `LP_A11Y_CHAT_ANNOUNCE_THROTTLE_MS`) has
   elapsed since the last emit, or when forced. The shell
   drives the timing (a `QTimer` on Linux; `LaunchedEffect`
   + delay on the trunk) and routes the flushed text
   through `lp_a11y_announce` as POLITE.
4. `remainingDelayMs`: 0 when nothing is pending, the
   full throttle when nothing has ever been emitted,
   otherwise throttle minus elapsed, clamped at 0.

Announcement text (`lp_a11y_format_coalesced_chat_announcement`,
pure, stub-computed):

- One IM: `Incoming message from <sender>: <body>`
- One SYSTEM: `System notice: <body>`
- One LOCAL / OBJECT_IM: `Incoming from <sender>: <body>`
- Several: `<n> new messages. Latest from <sender>: <body>`
- Sender is the LATEST entry's name, `Unknown` when blank;
  the body carries the voice prefix (§6).

Transcript rows are ONE TalkBack/QT focus stop each
(`mergeDescendants = true`): `"<header>, <time>: <body>"`,
e.g. `Incoming · Sam Builder, 12:30 PM: (shouts) Welcome!`
The Block/Unblock button is a `Role.Button` with
contentDescription `"<Block|Unblock> <name>"`, minimum
48 dp on the trunk → **44 px on Linux**. The "Shout"
switch becomes a `ThemedSwitchRow` ("Shout"). The trunk
test's coalescer vectors (scrollback suppressed, outgoing
+ muted ignored, first message immediate, burst of 2
coalesced until 3500 ms, `remainingDelayMs(2600) = 900`)
are REAL-.so CHECKS — the stub's coalescer verbs fail
honestly and the harness only checks that failure.

## 6. Chat authorship — never colour alone (WCAG 1.4.1 / 1.3.1)

Sender identity is conveyed by a TEXT prefix, never by
colour:

- `lp_a11y_chat_authorship_prefix`: outgoing → `You`,
  incoming → `Incoming`.
- `lp_a11y_format_chat_sender_header`: `You · <name>` /
  `Incoming · <name>`; the bare prefix alone when the
  name is blank or equals the prefix (case-insensitive).
- `lp_a11y_format_chat_body_text`: LOCAL whisper
  (chat_type 0) → `(whispers) <text>`; LOCAL shout
  (chat_type 2) → `(shouts) <text>`; say (1) and all
  other kinds pass the text unchanged.
- **Trap:** the trunk test's burst entries carry the
  DEFAULT chatType and produce NO voice prefix, so the
  default is say (1), not whisper (0). A zero-filled
  `LpChatEntry` is a whisper — always set `chat_type`
  explicitly when constructing entries (the harness
  caught this: its first burst run announced
  `(whispers)` and was fixed by setting chat_type 1).

## 7. The 17 migrated screens (Qt consumption map)

All 17 screens share the ONE contract in §2–§6; there is
no per-screen symbol. Counts below are the trunk's
`Themed*` call counts in the PR #12 diff:

| Screen | Trunk migration | Qt consumption |
|---|---|---|
| LoginScreen | 2 checkbox rows; Polite MFA + grid probing; Assertive failure + grid errors | §1 |
| SocialAndRlvaUi | Assertive `ScriptPermissionBanner`; buttons `Grant <perms> to <object> (Owner: <owner>)` / `Deny <perms> for <object> (Owner: <owner>)` | Permission dialog buttons carry the full object + owner sentence as their accessible name — the user never grants blind. |
| ChatScreen | "Shout" switch; merged transcript rows (one stop); ≥48 dp Block/Unblock; composer label; coalescer | §5–§6; composer `QLineEdit` gets the focus rule in §9 (its trunk cleanup is inline, not the shared modifier — see §9). |
| MoreScreens | 7 switch rows, radios in `selectableGroup()`, 4 sliders, FilterChips, `ListItem` Role.Button, validation errors Polite | Settings panes: one focus stop per row; chips are toggle buttons with names; validation errors are polite live regions. |
| AppearancePicker | Radio rows (1 new call; radios across the picker) | Theme/appearance picker rows, same shape. |
| SoundScreen | 5 switch rows, 5 PERCENT sliders | Volume/mute pane. |
| VoiceUi | 2 switch rows, 1 PERCENT slider | Voice pane. |
| BugReportUi | 2 switch rows | Bug-report form toggles. |
| ParcelAdminScreen | 1 switch row, 1 slider | Parcel admin toggles. |
| AreaSearchPanel | `worldTextInputFocus` on the search field | §9. |
| GridSearchScreen | Live-region + label migration | Search status is polite (§4). |
| InfoScreens | `worldTextInputFocus` ×4, Polite status ×3 | §9; status lines polite. |
| OutfitsAppearanceScreen | 1 slider, `worldTextInputFocus` | §9. |
| PhototoolsDrawer | 3 sliders | Photo tools sliders (§3). |
| WorldActionSheet | Label/role migration | Action sheet items are `Role.Button` with full names. |
| LinkpointLoadingState | `ProgressBarRangeInfo.Indeterminate` + Polite | Loading indicator reports indeterminate progress + polite status (§8). |
| TeleportModalSheet | Determinate progress, milestone states, contrast-safe colours, polite statusText, assertive errorMessage | §8. |

## 8. Progress + teleport milestones

- **Loading (indeterminate):** `LP_A11Y_PROGRESS_INDETERMINATE`
  — the Qt progress indicator reports an indeterminate
  range AND a polite live-region status (the trunk adds
  `ProgressBarRangeInfo.Indeterminate` to the loading
  semantics). No fraction exists for indeterminate
  progress; do not invent one.
- **Teleport (determinate):** `lp_a11y_progress_fraction`
  (percent coerced 0..100, /100; 50 → 0.5, range 0..1)
  with contentDescription `Teleport progress` (the trunk
  default — the shell passes it through verbatim).
- **Milestones** (`lp_a11y_milestone_state`, thresholds =
  per-milestone minPercent; trunk test `{10, 45, 75, 100}`):
  empty thresholds or an out-of-range index → Failed
  when failed, else Pending; ≥100% (not failed) → every
  milestone Completed; otherwise the active milestone is
  the highest threshold reached (index 0 while
  initiating); earlier Completed, active Failed when
  failed / Completed when the NEXT threshold is already
  reached / else In progress when percent ≥ its threshold
  or it is index 0 / else Pending; later Pending. Names
  are the exact strings `Completed` / `In progress` /
  `Pending` / `Failed` (`lp_a11y_milestone_state_name`).
  The milestone tile exposes
  contentDescription `Milestone <label>` + stateDescription
  = the state, merged descendants (one focus stop).
- **Milestone colours** (`lp_a11y_milestone_colors`,
  pure, composed from `lp_theme_blend` /
  `lp_theme_ensure_min_contrast(_against_both)`): item
  background is surfaceVariant at 0.5 alpha when reached
  (0x80 alpha byte), transparent otherwise; effective
  background is the 0.5 blend of surface + surfaceVariant
  when reached, the surface otherwise; raw accent is
  error when failed, primary otherwise; raw border is the
  accent when reached, outlineVariant otherwise; raw icon
  is the accent when reached, onSurfaceVariant otherwise;
  raw text is onSurface when reached, onSurfaceVariant
  otherwise; border is lifted to ≥3.0 against BOTH the
  surface and the effective background, icon to ≥3.0 and
  text to ≥4.5 against the effective background.
  The trunk asserts this across 30 palettes × 8 layout
  packs = 240 combinations at ≥4.45 text / ≥2.95
  icon+border (the 0.05 slack allows 8-bit quantisation).
  **That 240 number is trunk-measured.** Linux
  re-measures on its own Qt surfaces when Qt exists and
  never carries 240 as Linux-measured. The harness checks
  the composition + floors on three schemes (unreached,
  reached, reached+failed) at the trunk's slack.

## 9. Text-input focus — WASD / Space / E / C unstuck

`Modifier.worldTextInputFocus` (trunk) sets
`WorldInputController.textInputFocused` while a text
field is focused, so typing never triggers 3D movement
keys, and guarantees cleanup via `DisposableEffect` if
the field leaves composition while focused.

- `lp_a11y_text_input_focus_set(focused)` — the shell
  calls this from the Qt focus change of every text
  input; the world-input layer reads the flag.
- `lp_a11y_text_input_focus_cleanup()` — the shell calls
  this from the widget's destructor / hide path whenever
  the field was focused. If a field is destroyed while
  focused and this is skipped, WASD stays stuck off
  forever — the cleanup is the point, not the set.
- **Correction to the brief:** the trunk applies the
  shared modifier in AreaSearchPanel, InfoScreens (×4)
  and OutfitsAppearanceScreen. ChatScreen's Composer does
  NOT use it — it tracks focus inline (`isFocused` +
  `onFocusChange`) with its own dispose cleanup. Both
  shapes land on Linux the same way (set on focus-in,
  cleanup on destroy/hide); do not "fix" ChatScreen to
  use the shared modifier.

## 10. Traps (do not "fix" them)

- **44 px, not 48 dp, on Linux.** The trunk's 48 dp row
  minimum is a reference value; the Linux floor is 44 px
  (§2). A Linux row measured at 44 px is correct.
- **No ARC unit.** Seven slider units, INTEGER last.
- **Kotlin rounding, not C rounding** (§3).
- **PERCENT is normalized; the rest are domain values.**
- **Zero-filled chat entries whisper.** Set `chat_type`
  explicitly (§6).
- **The coalescer's first ingest announces nothing.**
  A test that ingests scrollback and expects an
  announcement is wrong, not the coalescer.
- **Assertive is for four cases only** (§4). Do not
  promote status lines.
- **240 combinations are trunk-measured** (§8).
- **The trunk test's zero-raw-controls rule** (no raw
  `Switch`/`Checkbox`/`RadioButton`/`Slider` in the 10
  listed screens) has a Linux twin: no raw `QCheckBox` +
  separate `QLabel` pairs on the migrated screens — one
  accessible object per row, always.
- **Milestone state is not progress.** A milestone at
  50% is `In progress` while the bar reads 0.5 — the
  state string and the fraction are separate channels.

## 11. Live legs (wait on the base C ABI export → link real .so)

- L-PR12-1 — Slider formatting live: all seven units
  through `lp_a11y_format_slider_value` against the
  real .so, with the Kotlin-half vectors.
- L-PR12-2 — Login screen with Orca: checkbox rows are
  single stops, MFA polite, failure assertive, grid
  probing polite + errors assertive.
- L-PR12-3 — Coalescer live: mount with scrollback
  (silence), outgoing + muted ignored, first incoming
  immediate, burst coalesced at 1500 ms, remaining-delay
  900 ms at +600 ms.
- L-PR12-4 — Chat rows with Orca: one stop per row,
  `You`/`Incoming` prefixes, whisper/shout voice, Block
  button labelled `Block <name>`.
- L-PR12-5 — Teleport sheet with Orca: determinate
  progress + milestone states at 0/50/100% (+failed),
  colours re-measured on Linux surfaces (the 240-combo
  claim becomes Linux-measured only here, on the Linux
  palette set — not by copying the trunk's number).
- L-PR12-6 — Focus cleanup live: focus a text field,
  destroy it while focused, WASD drives again.
- L-PR12-7 — 44 px floor audit: every migrated screen's
  controls measure ≥44 px in the Qt build.

## 12. Base follow-ups (the base sessions' work, recorded only)

- BF-PR12-1 — The base export must include this section's
  verbs before any live leg runs; the coalescer's session
  verbs are the only stateful half.
- BF-PR12-2 — The 17 screens' Qt consumption is shell-side;
  the base owns only the pure helpers + coalescer + focus
  flag. No per-screen base verb is owed.
- BF-PR12-3 — The trunk's `ColorContrast` search
  (`searchToward` / `searchTowardBoth`) is already the
  Linux `lp_theme_ensure_min_contrast(_against_both)`
  (PR #7 cycle) — no second implementation is owed.
- BF-PR12-4 — A Linux palette × layout-pack matrix
  equivalent to the trunk's 240 combinations is a
  follow-up for the theming work, not this cycle.

## 13. Deliberately NOT declared

No Qt widget symbol; no Filament/renderer symbol; no live
AT-SPI session symbol; no ARC slider unit; no raw
Switch/Checkbox/RadioButton/Slider symbol; no per-screen
symbol; no palette/layout-pack enumeration; no
contrast-ratio symbol of its own (reuse
`lp_theme_contrast_ratio`); no TTS/STT symbol (U-60 text
mode is the screen-reader half); no high-contrast-theme
symbol (U-74, arrives with the Ktheme mint). See the
header section's NOT-declared block.
