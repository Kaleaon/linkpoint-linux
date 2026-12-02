# U-52 Animation Override — Linux parameters

Mirror cycle 52 (Dec 1, 2026). Core landed in linkpoint-base
remote main `33a45459` (Nov 30, 2026; suite 905 → 955, +50:
44 `AnimationOverrideTest` + 6
`AnimationOverrideSessionTest`; live legs A+C green against
the local OpenSim). Verified present on current remote base
main `f251ca87`: `src/commonMain/kotlin/app/linkpoint/core/
scene/AnimationOverride.kt` (66,013 bytes, blob `d2fe9000`).
Design §14 U-52. This doc is the Qt 6 consumption of the C
ABI contract in `include/linkpoint_base.h` ("Animation
Override" section) — it specifies what the Linux shell
builds on top of the contract, in Linux parameters. It does
not re-decide the core model.

## 1. What the core gives the shell

- `AoSet`: a named set of 26 state configurations (steps +
  named parallel tracks + cycle behaviour) plus the
  set-level options `:SO` (sit override), `:SM` (smart sit),
  `:DM` (mouselook-stand-disable). The set is pure persisted
  data; the runtime cursors live in the engine.
- `AoEngine`: enable/disable, signal diff over the self
  avatar's AvatarAnimation list, the effective playlist fed
  to the player, tracks, Always reassert, step cycling,
  sit cover-up + smart-sit back-off, TYPE overlay,
  transient pass-through.
- `ViewerSession.animationOverride` + verbs
  (`setAnimationOverrideEnabled`, `selectAoSet`,
  `updateAoState`, `cycleAoStateNext`, `cycleAoStatePrevious`,
  `reassertAlwaysAnimations`) + `applyOwnAnimations`
  (AvatarAnimation interception for self only; other
  avatars pass through raw).
- The LLSD-XML serial form (`AoSetSerial`, version 1):
  shells own the per-account file, the core holds the model
  + its serial form — the same settlement as U-51's
  blacklist.
- The Firestorm inventory-folder layout as constants
  (`AoInventoryLayout`): `#Firestorm` → `#AO` → `<set>` →
  `<state>` folders, steps as animation links, groups as
  `<name>:OR<sortOrder>`, tracks as
  `<name>:TR[:CT<time>][:CY][:RN]`.

## 2. Qt 6 consumption (Linux parameters)

- **AO set picker** (Preferences → Avatar → Animation
  Override, or a View → Animation Override panel): a
  `QComboBox` listing the sets found in the per-account
  store, plus Enable/Disable as a `QCheckBox` (default
  off — an AO is opt-in, never on by default). Selecting a
  set calls `lp_ao_select_set`; toggling the checkbox
  calls `lp_ao_enable` / `lp_ao_disable`. The picker shows
  the set name only — no preset name ever crosses the
  C ABI as anything but the set's own name.
- **Per-account set file**: `~/.config/linkpoint/ao/<account>.xml`
  (one file per account, named by the account's agent id —
  never by display name; the file holds the LLSD-XML text
  verbatim). The shell loads it after login
  (`lp_ao_load_set_text`) and saves it whenever the set
  changes (`lp_ao_set_text`). The text is OPAQUE: the
  shell passes it through and never hand-edits it. A
  corrupt / foreign file loads as the empty-named set (the
  core never errors on a corrupt file) — the picker then
  shows no set selected, and the user picks one.
- **Keyboard-first controls** (Linux parameters: Tab /
  Enter / Esc, resizable desktop window): Next stand
  (`lp_ao_cycle_next`) and Previous stand
  (`lp_ao_cycle_previous`) as toolbar buttons with
  shortcuts (`Ctrl+]` / `Ctrl+[` — plain `]`/`[` are
  reserved for the chat bar in the 3D view); Enable as a
  checkbox with `Alt+A`; the picker itself is fully
  Tab-navigable. Esc in the picker closes it without
  changing the selection.
- **Effective-playlist display**: a read-only status line
  in the AO panel listing the animations currently playing
  for the self avatar (from `lp_ao_effective_playlist` over
  the last signaled list), one per line: animation name
  (resolved from the set / inventory where known, else
  the UUID) + state that drove it. This is a diagnostic,
  not an editor — it never writes back into the set.
- **Session integration**: the engine's 100 ms tick runs
  on the session's animation clock (the same clock the
  AnimationPlayer runs on); the shell does not run its
  own AO timers. On teleport / region change the shell
  calls `lp_ao_reassert_always` (the full re-assert,
  `onlyIfMissing = false`); the per-signal and 2 s tick
  re-asserts are engine-internal and need no shell call.
- **Underwater**: the shell computes below-water (region
  water height vs agent position) and hands it to the
  engine through the session; until it can, swim states
  are unreachable (the core defaults `underWater` false,
  which is Firestorm's non-swimming behaviour).

## 3. Rules the shell must not break (pinned)

- 26 states, NOT 27; Always is state 25 with a null
  remap id.
- Always steps cycle ONE step at a time
  (`cycleAlwaysStep`) — never all steps together.
- The built-in is stopped ONLY on enable — never on the
  normal override start path. The shell must not send its
  own STOP for an overridden built-in when a state starts.
- Cycle off-by-one: a cycling track's first play is step 1,
  not step 0. The shell must not "correct" this to step 0.
- Random is uniform WITH repeats. Do not copy
  Slipstream's no-repeat rule.
- SIT_GROUND normalises to SIT_GROUND_CONSTRAINED in the
  remap lookup; a zero id never maps; the first state in
  enum order wins a shared remap id.
- The ground-sit built-in is never stopped; WALK is never
  stopped; TYPE never becomes the set motion.
- The core does NO sex-based remap. If a future Linux
  shell adds remapping, it must stop the variants IT
  started — the core's enable-time variant STOPs are
  no-ops unless a sim signals a variant.
- A group step is a step whose members play
  simultaneously (folder `<name>:OR<sortOrder>`).

## 4. Follow-up (NOT this chunk)

- **Editor / floater / set picker (full)**: the state
  editor (steps, tracks, cycle/random/time per state),
  the AO floater with live state display, and the
  set-picker management (clone, rename, delete, default
  set `:**`) are shell-side follow-up — no C ABI symbol
  for them exists in this chunk.
- **ZHAO-II notecard import**: no notecard reader in the
  base; import is a shell-side follow-up once the shell
  can read notecards.
- **Reading Firestorm sets in place from inventory**:
  needs inventory traversal + link resolution; the
  folder layout is pinned as constants / folder-name
  helpers only.
- **Underwater transitions** (`mTransitionId`): needs a
  below-water signal (region water height vs agent
  position) the shell must supply.
- **AO richness proof**: Joe on a real grid + a second
  viewer (the sim AvatarAnimation echo is unproven live
  in this sandbox).

## 5. Vectors (base vectors, adapted to the shell)

- V1 cycle off-by-one: a cycling stand set's first play is
  step 1; with cycle off it is step 0.
- V2 random with repeats: a random-cycling set shows a
  repeat over a long run.
- V3 enable-only stop: enabling with a stand override
  stops the Linden stand on the sim; starting a state
  does not.
- V4 Always one step: an Always set with two steps plays
  one step's animations at a time, cycling on its timer.
- V5 sit cover-up: sitting sends START(SIT_GENERIC); a
  smart set backs off when seat-scripted animations play
  within ~1 s.
- V6 TYPE overlay: typing does not stop the stand
  replacement; stopping typing restores the stand step.
- V7 transient pass-through: landing plays its
  replacement AND the Linden land locally.
- V8 set file round-trip: save a set, restart, load — the
  set is identical (byte-identical LLSD-XML).
- V9 per-account isolation: two accounts' AO files never
  mix; switching accounts switches the active set.
- V10 picker + keyboard: Tab reaches every control,
  Enter activates, Esc closes without changing the
  selection.

## 6. Live legs (not claimed)

- L1–L3 (V1–V3 live: off-by-one, random repeats,
  enable-only stop) wait on the `.so` + a live session.
- L4 (V8 file round-trip in the real `~/.config/linkpoint/`
  layout) waits on the `.so` + the per-account file code.
- L5 (V4–V7 live: Always cycling, sit cover-up, TYPE
  overlay, transient pass-through) waits on the `.so` +
  the Filament 3D view + a live session.
- No Qt 6 on this VM — no Qt compile is claimed for any
  of the above; the panel is specified here, not built.
