# U-74 Accessibility pack — Linux parameters (Qt 6 consumption)

Mirror cycle 43 (Dec 1, 2026). Design §14, Tier 2, Medium — ABSENT.
Contract: `include/linkpoint_base.h`, "Accessibility pack (U-74)"
section. This doc is the Qt 6 consumption of that contract: the
Settings ACCESSIBILITY pane, the remap editor, the cue-swap hosts,
the persistence file, and the live legs. It is a parameters doc,
not a claim — the base half is NOT landed (no queue item, only the
base-claim pre-stage in the Windows goal's hidden_files), and the
C-ABI claim (+2 names, PROPOSED-ONLY) has not frozen the count.

Sources (read-only): design §14 U-74 (:3761); Apple session 347
survey (F347.1–F347.11, T1–T7, O347.1–O347.7); Windows WinUI 3
shell spec (u74-accessibility-spec.md, Session 193 — the M2 row
shape this doc translates); base-claim pre-stage (Session 194);
C-ABI claim pre-stage (Session 195).

## 1. The Settings ACCESSIBILITY pane (ninth category)

The Qt Settings window gains an ACCESSIBILITY category (the ninth,
following the CONTROLLER / PRIVACY / LANGUAGE precedents — a
spec-added category with shell-defined rows). Rows, in order, with
their M2 state (spec §2 / §9 — mirror this, per platform):

| Row | Qt control | M2 state |
|---|---|---|
| Text size | QComboBox: System / Large / Extra Large | LIVE. Multiplier 1.0 / 1.25 / 1.50 via `lp_accessibility_text_scale_factor`; applies to every shell text size (Qt font scaling). "System" = 1.0x, follow the Qt application font (D-A11Y-L9). Replaces any `largeType` checkbox; the once-only migration (stored `largeType=true` → `text_scale=large`) runs at read. Layouts must survive Extra Large in en, fr AND ja (the "UI Bug Slider" warning, F347.10 — spec T4). |
| Colourblind preset | QComboBox: Off / Protanopia / Deuteranopia / Tritanopia | LIVE for the M2 cues (§3). Repaints immediately, no restart, no session needed. One Okabe-Ito mapping for all three presets in v1 (D-A11Y-L3). |
| High contrast | QCheckBox, default OFF | DISABLED in M2 — visible with the honest line "High-contrast theme arrives with the Ktheme mint." No file is written while disabled. Goes LIVE when the Ktheme variant is minted (contrast measured at mint time, WCAG AA 4.5:1 / 3:1 — never asserted). |
| Reduce motion | QCheckBox, default OFF | LIVE in M2 (UI half). ON: Qt transitions become crossfades, no parallax, no camera bob; interaction feedback kept. The E-3 0.2 s light fade is NOT gated (it is a light, not UI motion). Director smoothing gate is a U-66 follow-up (§5). Fresh install: OFF (D-A11Y-L8 — Linux has no system-wide animation-effects setting to initialise from). |
| Input remapping | Navigation row → Controller mapping view | LIVE as editor in M2 (§4). Link, not a duplicate table. |
| Comfort field of view | QComboBox: Standard / Narrow | LIVE as editor in M2; Standard only until the narrow value is pinned (G-U74-6 — `lp_accessibility_fov_degrees` returns -1.0 for Narrow). Takes effect in M3 when the 3D view exists. |
| Live captions | QLabel, honest-unavailable (no control) | NEVER a toggle in v1. Text: "Live captions unavailable — the voice engine has no audio tap. Linux has no system live-captions fallback." (D-A11Y-L10 — survey F347.11: Linux is the hardest platform here. Do NOT copy the Windows row's fallback sentence.) |
| Screen reader | QLabel, informational (no control) | Text: "Screen reader: Orca reads Qt controls (AT-SPI). For a text-only session, enable Text Mode — the text client is the screen-reader half (U-60)." There is nothing to toggle: Orca is an OS setting, and the Qt half is inherited from native controls exposing AT-SPI. |

Every pane control carries an accessible name + description (the
survey's T2 in Qt form — audit, not assertion). The U-43 privacy
notice link stays in PRIVACY and the U-54 chat-history toggle stays
in its current home; neither moves here.

## 2. Persistence

Per-account file (XDG, text-mode precedent):
`~/.config/linkpoint/accessibility/<normalized-account>/accessibility-settings.txt`
— the `# linkpoint-accessibility-settings v1` format, five lines in
struct order (see the header section). The shell owns the file; the
core owns the shape and the defaults. Write order and lifecycle
(spec §6.2, the U-67/U-63 rule): row changed with a live session →
write the file, then call `lp_accessibility_set_settings` with the
format text immediately (last-write-wins, never blocks on the
network); row changed with no session → write the file only (the
setter returns LP_NOT_LINKED with no session); login → push the
stored file's text once, always, even when the stored values are
the defaults (no "skip if default" cleverness); logout → the
session flags are cleared with the session, the file persists, the
next login re-pushes. Fresh install (no file): no file is created
until the first live change (a disabled control must not write
state that pretends to be live).

## 3. Colourblind cue-swap hosts

Rule for every row (spec §3): the cue is never colour-only —
shape and/or label carries the meaning with colour removed. The
preset remaps cue ROLES to Okabe-Ito values in the palette
adapter; no widget sets its own colour; turning the preset off
restores the roles exactly (the stored colours are never
rewritten). M2-live cues: chat name (other avatar) #0072B2,
chat outgoing (self) #009E73, chat object (scripted) #E69F00;
chat system is unchanged (muted token — the cue is the italic
type style, never colour). M3 cues (apply when their hosts land):
radar friend dot #009E73 + filled circle, radar stranger dot
#D55E00 + hollow diamond, name-tag colour #0072B2 + trust-rank
glyph, camera-preset active marker #009E73 + "ACTIVE" text. M4
cues (apply when the voice lists land): speaking indicator
#E69F00 + speaker icon, voice level meter #56B4E9 segmented bar.
Minimap markers: covered when U-79 lands. The M2 radar is a text
list, not dots (K-U74-6) — there is no dot cue in M2 to recolour.
`lp_accessibility_cue_colour` is the lookup; the Qt side applies
it at the palette-adapter level, never per-widget.

## 4. Input remapping (Qt)

The Controller mapping view gains a KEYBOARD table beside the
per-mode controller tables (spec §4) — same sub-view, same capture
flow, same reset-to-defaults (per mode, keyboard). Rows: the
Avatar-mode verbs (walk forward/back, strafe left/right, turn
left/right, jump, fly up/down, run, mouselook, camera orbit,
push-to-talk, sit/stand — the viewer's exact action labels, do not
rename them). Every row gains a Hold / Toggle control; default
HOLD for every action. Toggleable (spec §4.3, `lp_accessibility_
action_toggleable`): walk, fly, mouselook, camera orbit,
push-to-talk, run. Hold-only: strafe, turn, jump, sit/stand.
The TOGGLE latch lives in the Qt adapter beside the keyboard
handler; the core sees only the resulting control flags through
the existing `lp_set_movement` call — no new core surface.
Capture: click a row → press a key → conflict check → apply;
Escape cancels; binding to NONE unbinds (the row shows
"Unbound", never blank). Conflicts (§4.4, `lp_accessibility_
binding_conflicts`): one key bound to two actions shows a banner
above the tables naming both actions with Swap / Replace /
Cancel — never a silent steal; an unresolved conflict blocks
SAVE (the file is never written with a conflict in it). There is
NO CmdLine keybinding list (K-U74-7 — CmdLine words are typed
text, not keys; no phantom list). Composer focus rule: while a
text field has focus, keys type text and action keys do not fire;
push-to-talk is exempt by design. Persistence: the controller
mappings file gains `keyboard` + `hold_toggle` sections
(LLSD-XML, diffs only, per-account, shell-owned — the core never
reads or writes this file, B8.5 O1). Fail-open parse: a corrupt
file is renamed to `<name>.controller.corrupt-<timestamp>.xml`
and the category runs on core defaults. Defaults: WASD + QE
(`lp_accessibility_default_key`; only Walk forward → KeyW is
fixture-pinned — D-A11Y-L6, re-verify the other five against the
session window's keyboard handler at consumption), all HOLD.

## 5. Reduce motion scope (spec §5)

UI motion, NOT light fades. With reduce motion ON, Qt transitions
become crossfades and FOV preset changes apply instantly instead
of animating; the E-3 0.2 s light fade is UNCHANGED (verified by
spec T9). Director gate (U-66 follow-up, O347.6 YES): the core
reads the session's `reduce_motion` flag in the Director lock
blend — `lp_accessibility_director_smoothing_factor` returns
0.1052 at 60 fps with the flag off and 0.0 with it on (the lock
snaps per step). Replay playback speed is NOT gated (content,
not motion — spec T11). Future camera shake is covered by the
same rule when it lands: shake is motion, OFF means off.

## 6. What is NOT in v1

- Live voice captions (BLOCKED on the audio tap, O347.1 — a
  U-10 follow-up decision, not smuggled into U-74). The row
  states the state honestly; there is no toggle and no fake
  captions. Mic-side captioning (own voice → text) is NOT
  "live voice captions" and is not offered under this row's name.
- High-contrast theme (Ktheme mint, G-U74-3). The toggle stays
  disabled until the mint lands with measured contrast.
- Per-element colour assignment (Indy Jones nine-colour model —
  v2 customisation; v1 ships presets).
- One-handed / touch layout remap; menu narration /
  screen-reader toggle; narration of the 3D scene (no
  scene-description feed exists).
- First-run offer (§7): the quick subset (text size +
  colourblind + reduce motion) is offered in U-56 onboarding
  when its simplified menu/UI lands. Until then, Settings only.

## 7. C-ABI surface (PROPOSED-ONLY)

Two counted names (spec §8, C-ABI pre-stage D-U74-C2): 1 getter
+ 1 action, 0 events. Freeze +2 → 216 standalone / 226 standing
order in this header's chain (pre-stage chain: 152 → 154 /
186 → 188). The claim freezes the count; this section records
it, it does not decide it.
- `lp_accessibility_get_settings(out, capacity, required)` —
  writes the stored settings as the format text.
- `lp_accessibility_set_settings(text)` — takes the format text;
  fail-safe parse IS the validation (never refuses on content).
- No `lp_accessibility_capabilities_json` — availability is
  per-row in `lp_settings_capabilities_json` (seven keys, spec
  §8; `lp_accessibility_capability` answers the table:
  text_scale 1, colourblind 1, high_contrast 0, reduce_motion 1,
  remap 1, comfort_fov 1, captions 0; `large_type` is struck).
- No `lp_accessibility_parse` / `lp_accessibility_serialize`
  freeze count (D-U74-C8 — pure helpers, U-63 / LOD-resolver
  standing). No `lp_set_movement` confusion: that is the B8.5
  remap effect path, not a U-74 name.
- LP_NOT_CONNECTED note (D-A11Y-L2, cycle-22 precedent): spec
  §8 names the setter's no-session return LP_NOT_CONNECTED;
  this header has no such enumerator — LP_NOT_LINKED is
  returned. The claim reconciles the name if it pins
  LP_NOT_CONNECTED as a distinct code.
- The session-handle parameter in the spec's canonical getter
  signature is elided here (D-A11Y-L1): no verb in this header
  takes a session handle; lp_login creates the session.

## 8. Test vectors (translated from spec §10 + survey T1–T7)

T1 fresh install: no file → defaults, no setter call, no file
created. T2/T3 text scale: 16 pt → 20.0 / 24.0; 14 pt → 17.5 /
21.0; 12 pt → 15.0 / 18.0 (harness goldens). T4 largest size in
fr AND ja, nothing truncates. T5 protan distinguishability with
colour removed (shape/label alone). T6 high-contrast mint
measurement (at mint time, Ktheme job). T7 remap rebind +
conflict banner (never a silent steal). T8 hold↔toggle latch, on
device (press once walks, press again stops — the settings
screen alone proves nothing). T9 reduce motion: crossfade AND
the E-3 light fade UNCHANGED. T10 Director smoothing 0.1052 at
60 fps, 0.0 with reduce motion on (harness golden). T11 replay
speed NOT gated. T12 captions row honest. T13 migration
(`largeType=true` → `text_scale=large`, once). T14 file
round-trip + fail-safe parse (harness: serialize → parse →
serialize byte-identical; `colourblind=banana` → off). T15
C-ABI round-trip (setter text → getter returns the same text;
no session → LP_NOT_LINKED in this header, D-A11Y-L2). T16
login push + logout clear (stored values pushed once at login
even when defaults; flags cleared with the session, file
persists). T17 composer focus (keys type text; push-to-talk
still works). T18 no CmdLine keybinding list exists. T19
first-run offer quick subset (text size + colourblind + reduce
motion) when U-56 lands. T20 accessible name + description on
every pane control (audit). Survey T1–T7 map to spec T1/T2/T5/
T6/T12/T9/T7 respectively (same numbers, different homes).

## 9. Live legs (not claimed — wait on the .so + a live session)

- L1 Login push: stored values pushed exactly once at login,
  even when defaults; the getter returns the same text (T15/T16).
- L2 Row flips: flip each live row with a live session; the file
  round-trips and the session flags follow (login push + logout
  clear, T16).
- L3 Remap + hold↔toggle latch proven by keyboard-driven
  movement vs the local OpenSim (T7/T8 — on device, never from
  the settings screen alone).
- L4 Largest text size in fr/ja with no truncation (T4).
- L5 Reduce motion: UI transition becomes a crossfade AND the
  E-3 light fade is unchanged (T9); Director smoothing factor
  0 with the flag on (T10, U-66 follow-up).
- L6 Captions row honest on a live session (T12 — states
  unavailability, never shows fake captions).

## 10. Decisions, gaps, open items (Linux)

- D-A11Y-L1 text surface (getter writes / setter takes the
  format text; session handle elided per this header's
  ambient-session convention).
- D-A11Y-L2 LP_NOT_CONNECTED note (cycle-22 precedent;
  LP_NOT_LINKED returned; claim reconciles).
- D-A11Y-L3 one Okabe-Ito mapping for all three presets in v1.
- D-A11Y-L4 deliberate absences: no caption verb, no
  high-contrast enable verb.
- D-A11Y-L5 remap table is not a core-format field (B8.5 O1).
- D-A11Y-L6 default keys: Walk forward → KeyW fixture-pinned;
  the other five WASD+QE assignments are the canonical reading
  of spec §4.2 (G-A11Y-L1 below).
- D-A11Y-L7 narrow FOV unpinned → -1.0 sentinel; Standard
  only until the pin lands.
- D-A11Y-L8 Linux reduce-motion fresh install defaults to OFF
  (no system setting to read).
- D-A11Y-L9 Linux text-scale "system" = 1.0x (follow the Qt
  application font).
- D-A11Y-L10 Linux captions/screen-reader row texts (no system
  live-captions fallback on Linux; Orca/AT-SPI).
- G-A11Y-L1 default keys other than Walk forward: re-verify
  against the session window's keyboard handler at Qt
  consumption (the §9 fixture shows Walk forward → KeyW only).
- G-A11Y-L2 narrow-FOV value (G-U74-6, O-U61-UI-3 family).
- G-A11Y-L3 high-contrast Ktheme mint (G-U74-3, Ktheme job).
- G-A11Y-L4 captions audio tap (O347.1, U-10 follow-up).
- G-A11Y-L5 per-type colourblind tuning (O-U74-4, follow-up).
- G-A11Y-L6 U-56 onboarding does not exist yet (first-run
  offer is a follow-up).
- G-A11Y-L7 design-doc fold owed (O-U74-S1, design-doc owner).
- Qt 6 build: no Qt 6 on this VM — the pane / editor / cue-swap
  hosts are specified here, not built. Base .so link: no C ABI
  export yet. animesh_harness.cpp still has no CMake target
  (pre-existing since cycle 2).
