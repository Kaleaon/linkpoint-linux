# C339 — D261 Animation Overrider (landed AO surface) — Linux parameters

Mirror cycle 339 (Dec 8, 2026). Android source: commit a60b1d1c
("feat(viewer): add new UI layout packs and movement preferences",
parent cea65f1a; remote Android main d7557524, v2.0.0.106 "Linkpoint
2.0.4", LIVE). The AO surface is mirrored as LANDED — not the
s509 D261 port spec, which described a design-contract port that
never shipped that way. Deltas: s743-d261-recheck.md §4 (session
743). The design files are byte-identical at design branch
6492ce65 (D309 tip); the s509 spec is reference only.

Sources (read-only blobs in the new-version goal hidden_files):
- `s743-blob-PresenceAndAo.kt` — PresenceAndAo.kt 983ef37b
  (17,013 B / 455 lines): AoSlot ×13, AoSet, AoProfile,
  AoLocomotionState.detectSlot(), ClientAoController.evaluate(),
  AoCodec, NotecardEncoder, Presence* (not mirrored here).
- `s743-blob-PresenceAndAoTest.kt` — 314f0950 (8,234 B / 178 lines,
  5 @Tests).
- `s743-blob-WorldAoDrawer.kt` — 23e1cdb2 (22,974 B / 507 lines).
- `s743-blob-ViewerHost.kt` — a5451036 (AO wiring :258-260, :438,
  :449, :472-483, :1634-1652, :1669, :1730-1731).
- `s743-blob-ViewerSession.kt` — f43ea556 (sendAnimations :3611-3612).
- `s743-blob-WorldScreen.kt` — 005e1121 (AO tool :146/:1821, chip
  :1157-1169, BackHandler :482).
- `s743-blob-Prefs.kt` — 10a46f9e (load/saveAoProfile :593-601).

C ABI: `include/linkpoint_base.h`, "D261 client-side Animation
Overrider" section (`LpD261Ao*` / `lp_d261_ao_*` — the `D261`
infix is load-bearing: `LpAoSet` / `lp_ao_*` are the U-52
Firestorm AO names and mean something else). Harness:
`tools/d261_ao_harness.cpp` (160 checks).

## 1. What the user sees (landed Android behaviour)

- A toolbar chip labelled "AO", or "AO · \<short slot\>" while an
  override plays (DirectionsRun icon, testTag `world_ao_chip`).
  Tapping it opens the AO drawer. There is NO HUD-menu LAYOUT
  PANELS row for AO and NO registry entry (registry still 32).
- The drawer is titled "Animation Overrider" with a live
  subtitle:
  - `Off · <set name> (<n> anims)` when disabled;
  - `<short slot> · <playing name>` while an override plays;
  - `Paused on furniture sit` when seated with override-sits off;
  - `Active · <short slot> (no override assigned)` otherwise.
- Master switch "Client-Side AO Enabled" (testTag
  `ao_master_toggle`), summary "Overrides Stand, Walk, Run, Fly,
  Hover, and Sit without scripted HUDs". Default OFF.
- AO Sets row: one chip per set (`ao_set_chip_<id>`), a new-set
  button (`ao_new_set_button`), a delete-set button
  (`ao_delete_set_button`). New-set names are trimmed, blank
  becomes "AO Set \<n\>", capped at 40 characters; renames are
  trimmed, capped at 40, empty is a no-op; selecting an unknown
  set id is a no-op.
- Next-stand button (`ao_next_stand_button`), shuffle chip
  (`ao_shuffle_chip`, "Shuffle: On/Off"), stand-cycle slider
  (`ao_stand_cycle_slider`, 5..180 s, integer seconds),
  override-sits switch (`ao_override_sits_switch`).
- One row per slot (`ao_slot_<slot lowercase>`): the slot's
  animations, each with a "Playing now" marker on the active
  one, a remove button (`ao_remove_anim_<assetId>`), and an
  add-animation button (`ao_add_anim_button`) opening the
  animation picker dialog (`ao_anim_picker_dialog`, search
  `ao_anim_picker_search`, list max 280 dp). Animations are
  picked from the user's own inventory (animations only,
  deduplicated by item id, sorted by name); an inventory item
  also offers "Add to AO" (`inventory_add_to_ao_dialog`,
  `add_to_ao_slot_<slot>`, `add_to_ao_confirm`).
- Geometry: drawer max 420 dp wide, 430 dp tall, TopStart
  anchored in the themed tool panel. NOT the design's 200×156
  at (181, 414). No drag / nudge / minimise / floatPanel.
- Back closes the drawer (it is an ActiveWorldTool; the
  BackHandler closes any non-NONE tool). This OVERRIDES the
  design §3.9 rule ("Escape does not close the panel") — the
  landing closes on back.
- Play feedback is INLINE ("Playing now" + live subtitle).
  There is no ViewerNotice.Info, no toast, no notice of any
  kind when an animation starts.

## 2. The model (verbatim)

Slots (13, trunk order): STAND, WALK, RUN, FLY, HOVER, FLY_UP,
FLY_DOWN, SIT, GROUND_SIT, JUMP, CROUCH, TURN_LEFT, TURN_RIGHT.
Labels: Standing/Walking/Running/Flying/Hovering/Flying Up/
Flying Down/Sitting/Ground Sit/Jumping/Crouching/Turning Left/
Turning Right. Short labels: Stand/Walk/Run/Fly/Hover/Fly Up/
Fly Down/Sit/Ground Sit/Jump/Crouch/Turn L/Turn R.

FALL and TYPING do NOT exist. A profile naming them (codec
`anim` line, or a fromKey call) skips them. 7 of the design's
9 slots are covered; FALL/TYPING are a still-open follow-up.

Sets: named, multiple per profile. Default profile: enabled
false, active set "default_ao", one set named "Default AO"
with all slots EMPTY (no ZHAO defaults — the user assigns
animations from inventory). Per set: standCycleSeconds
(default 30, model clamp 5..600 — NOT the 5..180 slider
range), randomizeStands (default false), overrideSits
(default false).

Slot detection (first match wins): seated → SIT; ground
sitting → GROUND_SIT; flying: up → FLY_UP, down → FLY_DOWN,
moving → FLY, else HOVER; up → JUMP; down → CROUCH; moving →
RUN if running else WALK; turn → TURN_LEFT/RIGHT; else STAND.
Turn is checked LAST; flying beats jump/crouch; sitting beats
everything.

Evaluation (ClientAoController.evaluate): disabled → stop
current, runtime enabled=false; SIT with overrideSits off →
stop current and yield to the furniture pose (smart sit);
otherwise pick the slot's animation (fallback: RUN→WALK,
FLY_UP/FLY_DOWN→FLY else HOVER, HOVER→FLY, TURN→STAND; no
chaining, SIT/JUMP/CROUCH/STAND have no fallback). No
animation for the slot → stop current. A different animation
than the one playing → stop previous, start desired. The same
animation → ZERO updates (no redundant packets). STAND with
>1 animation cycles after standCycleSeconds (sequential by
default; shuffle picks uniformly and never repeats the
current stand). lastStandSwitchMs is set when a STAND
animation starts. standIndex PERSISTS across disable/reset
gaps (controller state) — a re-enable after a cycle resumes
at the persisted stand index, not necessarily stand 1.
reset() stops the current override (disconnect/logout).

Codec (AoCodec, exact line records, LF-terminated):
`v=1`, `enabled=<bool>`, `active=<escaped id>`,
`set|<id>|<name>|<cycle>|<randomize>|<overrideSits>`,
`anim|<set id>|<SLOT>|<itemId>|<assetId>|<escaped name>`.
Escape: `\` → `\\`, `|` → `\p`, newline → `\n`, `\r`
dropped. Unescape: `\\` → `\`, `\p` → `|`, `\n` →
newline, any other `\X` → `X`. Decode never fails:
blank → default profile; bad lines skipped; unknown slots
(FALL/TYPING included), bad UUIDs, unknown set ids, and
anim-before-set lines skipped; duplicate assetIds in a slot
added once; cycle unparsable → 30 then clamped 5..600;
booleans unparsable → false; blank set name → "AO Set";
blank set id → fresh id; active id unknown → first set;
no sets → default set. The `v=1` line and unknown lines are
ignored.

Persistence (Prefs.kt:593-601): the codec text is stored
under key `ao_profile_<sanitized account key>`, loaded per
account on login, saved on EVERY profile mutation.

Live apply: ViewerHost.evaluateAoNow() sends the evaluate()
diffs via ViewerSession.sendAnimations when CONNECTED, on
every locomotion / connection / profile change plus a 1 s
ticker while connected and enabled. cycleAoStandNow()
(force-next-stand) only fires when CONNECTED and enabled.
On DISCONNECT the controller resets and the runtime is
rebuilt from the profile.

## 3. Qt 6 consumption (Linux parameters)

- The AO drawer is a resizable child window (QDialog, same
  pattern as the camera floater): keyboard-first Tab/Enter/
  Esc — Esc closes the drawer (the landed Android Back
  behaviour, not the design §3.9 rule). Window geometry
  persists via QSettings; content is the contract above.
- The toolbar chip reads "AO" / "AO · \<short slot\>" and
  opens the drawer. The chip is a toolbar control, not a
  HUD-menu row.
- The master toggle, set chips, next-stand button, shuffle
  chip, stand-cycle slider (5..180 s integer), override-sits
  switch, per-slot rows with inline "Playing now", and the
  animation picker are Qt widgets consuming the C ABI
  (`lp_d261_ao_*`). The picker lists the account's inventory
  animations (deduplicated, name-sorted); the inventory
  "Add to AO" dialog offers the 13 slots by short label.
- Persistence: per-account file
  `~/.config/linkpoint/<account>/ao.conf` holding the codec
  text verbatim (same line format as Android's
  `ao_profile_<key>` value; missing/corrupt decodes to the
  default profile). No other file carries AO state.
- The shell feeds `LpD261AoLocomotion` from its own movement
  state (keyboard / joystick / flight / sit state) and calls
  `lp_d261_ao_evaluate` on every locomotion change plus a 1 s
  ticker while connected and enabled; it sends the returned
  diffs via `lp_d261_ao_send`. On disconnect it destroys the
  controller handle (the controller's playing state dies
  with the session).
- NO ViewerNotice equivalent: play feedback is the inline
  "Playing now" marker + the drawer subtitle. NO attachment
  / ZHAO HUD tint (no surface exists). NO floatPanel / drag /
  minimise. NO FALL/TYPING rows (the slots do not exist).
- The 1 s ticker and the evaluate-on-change wiring are the
  shell's job; the controller itself holds no timer.

## 4. C ABI surface (counted names: 3 session verbs)

Pure helpers (computed for real by the stub):
`lp_d261_ao_slot_from_key`, `lp_d261_ao_slot_key`,
`lp_d261_ao_slot_label`, `lp_d261_ao_slot_short_label`,
`lp_d261_ao_detect_slot`, `lp_d261_ao_profile_default`,
`lp_d261_ao_active_set`, `lp_d261_ao_total_animation_count`,
`lp_d261_ao_codec_encode`, `lp_d261_ao_codec_decode`.
Controller (handle, implemented for real by the stub —
D-D261-L2, pure state + time, no session, no I/O):
`lp_d261_ao_controller_create(seed)`,
`lp_d261_ao_controller_destroy`,
`lp_d261_ao_controller_reset`,
`lp_d261_ao_evaluate`. Session verbs (LP_NOT_LINKED until
the export lands): `lp_d261_ao_get_profile`,
`lp_d261_ao_set_profile`, `lp_d261_ao_send` (empty send is a
no-op LP_OK, per the base rule).

Send mapping (BASE FOLLOW-UP): the base-seed (read-only,
HEAD c7a163f) has NO `sendAnimations` verb, but it DOES
have the equivalent public batch surface
`ViewerSession.sendOwnAnimations(toggles: List<AoToggle>)`
(:2256 — "Send AgentAnimation toggles for our own avatar as
ONE batched message (the Slipstream 'one message' rule, via
the proven Messages.agentAnimation codec). No-op when the
list is empty or we are not connected.") plus
`startAnimation`/`stopAnimation` single-toggle verbs
(:2803/:2810, already `lp_start_animation` /
`lp_stop_animation`, cycle 7). The base export must expose
the batch send (one AgentAnimation per call, exactly the
evaluate() diffs). Difference to record: base
`sendOwnAnimations` checks neither CONNECTED nor emptiness
explicitly — it no-ops via `circuit?.send(...)` (null
circuit when disconnected) plus an empty-list early return,
whereas Android's `sendAnimations` checks CONNECTED first.
There is NO ClientAoController / AoProfile / AoCodec /
AoSlot in base-seed — the D261 controller is trunk-side on
Android and shell-side here.

Linux C-ABI bounds (D-D261-L3 — Android has no caps; the
claim may revise): at most 8 sets per profile, at most 16
animations per slot, anim names truncate at 255 chars on
import. Decode drops entries past the cap, in order, never
fails for it. Decode also normalises anim-line order to
slot-enum order on re-encode (the C struct stores slots in
enum order; Kotlin preserves file order) — pinned by the
harness. A repeated `set|` id REPLACES the earlier set in
place (Kotlin would list it twice; the C struct
deduplicates) — D-D261-L4, pinned by the harness only as
single-entry behaviour.

## 5. Test vectors (harness)

- T1 slot keys/labels: all 13 round-trip; FALL/TYPING/unknown/
  NULL/empty → -1; display labels are NOT keys.
- T2 detectSlot: 17 vectors incl. order traps (movement
  beats turn, flying beats jump, seated beats everything).
- T3 default profile + active-set fallback (unknown id →
  first set; zero sets → default set).
- T4 codec: Android test-3 byte-exact round-trip (escaped
  `|` + `\` in names), blank/NULL → default, cycle clamp
  5..600 + default 30, garbage booleans → false, blank set
  name → "AO Set", blank set id → generated, FALL/TYPING/
  bad-UUID/unknown-set/anim-before-set lines skipped,
  duplicate asset added once, short lines skipped,
  `\X` unescape rule, WALK-before-STAND re-encode order.
- T5 controller: Android test-2 verbatim (stand1 → hold →
  cycle to stand2 → RUN falls back to WALK → smart sit
  stops → override-sit plays → disable stops cleanly),
  plus reset, force-next-stand, standIndex persistence
  across the disable gap, and argument/capacity guards.
- T6 fallback: FLY_UP/HOVER → FLY, TURN_LEFT → STAND,
  JUMP/GROUND_SIT with nothing → stop / silent no-op.
- T7 cycle clamp (3 s behaves as 5 s), single-stand never
  cycles (even +600 s, even forced), shuffle never repeats
  the current stand + deterministic for a fixed seed.
- T8 session verbs: get_profile echoes the default codec
  text + NOT_LINKED, set_profile NULL → INVALID_ARGUMENT,
  valid text → NOT_LINKED, send empty → OK, send 1 → NOT_LINKED,
  arg errors → INVALID_ARGUMENT.

## 6. Decisions

- D-D261-L1 — D261 names carry the `D261` infix
  (`LpD261AoSlot`, `lp_d261_ao_*`): `LpAoSet` / `lp_ao_*`
  are the U-52 Firestorm AO names (26 states, inventory
  folders) and mean something else. Do not rename either
  side.
- D-D261-L2 — the controller is implemented FOR REAL by
  the stub (pure state + time, no session, no I/O, no
  send), exactly as the pure helpers are. Session verbs
  stay LP_NOT_LINKED. The harness pins the Android
  PresenceAndAoTest vectors against the stub's controller.
- D-D261-L3 — Linux C-ABI bounds: 8 sets, 16 anims/slot,
  255-char anim names (Android: no caps). Decode drops
  past-cap entries in order, never fails.
- D-D261-L4 — repeated `set|` id replaces in place, single
  entry (Kotlin would list it twice). Documented deviation.
- D-D261-L5 — Esc closes the Linux AO drawer (landed
  Android Back behaviour), NOT the design §3.9 rule.
- D-D261-L6 — Linux persists the codec text in
  `~/.config/linkpoint/<account>/ao.conf` (per-account file,
  same format as Android's `ao_profile_<key>` value).
- D-D261-L7 — shuffle uses a seeded xorshift64 in the stub
  (Android: kotlin.random.Random). Same rule (uniform pick,
  never repeats current when >1), different stream. The
  harness pins the rule + determinism, never a specific
  Android pick.

## 7. Gaps / open items

- G-D261-1 — FALL / TYPING slots do not exist in the
  landing; a design-side decision (or a trunk addition) is
  needed before Linux can offer them.
- G-D261-2 — ZHAO defaults: none exist; the default set
  ships empty. A ZHAO-II notecard import is a separate
  surface, not this cycle.
- G-D261-3 — ViewerNotice.Info notify: does not exist;
  play feedback stays inline. If a notice surface ever
  lands, the drawer subtitle rule changes with it.
- G-D261-4 — attachment / ZHAO HUD tint: no surface exists
  on Android or in base.
- G-D261-5 — presence (Away/Busy auto-reply, 10-min
  per-sender cooldown, 256-sender cap) lives in the same
  Kotlin file but is a SEPARATE surface — queued
  follow-up, no symbols declared here.
- G-D261-6 — NotecardEncoder (Linden text v2 envelope) is
  the notecard/inventory surface, not AO.
- G-D261-7 — shuffle stream differs from Android's
  kotlin.random.Random (same rule, different picks).
- G-D261-8 — the 5..180 slider range vs the 5..600 model
  clamp: a set decoded from a file may cycle slower than
  the slider can express; the slider clamps its own input.
- O-D261-1 — whether the base export names the batch send
  `sendAnimations` (Android's name) or reuses
  `sendOwnAnimations` (base's name) is the base-side
  claim's call (BASE FOLLOW-UP).
- O-D261-2 — the Linux C-ABI caps (8 sets / 16 per slot /
  255-char names) are claim-revisable (D-D261-L3).

## 8. Live legs (all wait on the .so + Qt 6)

- L1 — codec round-trip through the real `ao.conf` file:
  create sets, assign animations, restart, profile intact.
- L2 — evaluate against a live session: stand cycle on the
  1 s ticker, walk/run/fly transitions, smart-sit yield on
  furniture, override-sits on.
- L3 — live-apply check: one batched AgentAnimation per
  evaluate diff (packet capture), zero redundant packets
  while standing still.
- L4 — Qt 6 drawer: chip label, Esc close, slider/shuffle/
  override-sits wiring, picker + "Add to AO" dialog.
- L5 — disconnect: controller reset stops the override;
  reconnect re-evaluates from the persisted profile.

## 9. Deliberately NOT declared

No presence symbol (G-D261-5); no NotecardEncoder symbol
(G-D261-6); no ViewerNotice.Info symbol (does not exist);
no ZHAO import/defaults symbol; no attachment/ZHAO HUD tint
symbol; no floatPanel/drag/nudge/minimise symbol; no FALL/
TYPING slot symbol; no Qt widget symbol (drawer/chip/picker
are Qt 6 shell UI); no live-locomotion-feed symbol (the
shell feeds LpD261AoLocomotion from its own movement
state); no U-52 name reuse (D-D261-L1).
