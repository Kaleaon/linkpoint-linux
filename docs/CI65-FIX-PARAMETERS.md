# CI #65 Fix — Parameters (mirror cycle 151, Dec 4, 2026)

Source of truth: Linkpoint-Android remote main
`b5d51ec95146a749bc021709e31a1bc83cb2188a` (tree `28677c2c`,
parent `0f7a0472`), "fix(ci): restore CI #65 — Gestures chip
wiring, modifier-first lint, procedural pose factoring" (7 files,
+120/−31; Android loop session 425; CI run 66 + Publish 87 in
progress on the new head at session close). Pinned field-for-field
from the commit record fetched via the GitHub API; `AvatarRig.kt`,
`AvatarAppearance.kt`, and `SceneDiagnostics.kt` read at that ref.

## 1. What the Android fix did

CI #65 / Publish #86 failed on main `0f7a0472` with three defects,
plus two further defects that fail the same suite once the core
compile is unblocked:

1. `:app:testDebugUnitTest` — `WorldGesturesSourceTest` failed:
   remote main had the Gestures sheet + test but never the
   `WorldScreen` wiring. `WorldScreen.kt` +24/−1 adds `GESTURES`
   to `ActiveWorldTool`, the themed Gestures HUD chip
   (`world_gestures_chip`), and the `GESTURES -> WorldGesturesSheet`
   branch.
2. `:app:lintDebug` — `WorldGesturesSheet.kt:56` `ModifierParameter`:
   modifier must be the first optional parameter; reorder modifier
   before `onClose`. Sole call site uses named arguments, unaffected.
3. `:core:compileTestKotlin` — `AnimationEaseBasePoseTest` unresolved
   `proceduralLocalRotations` / `x` / `y`: `0f7a0472`'s `AvatarRig.kt`
   was authored from a pre-`60db64a4` tree and dropped the Phase 1
   deviation-2 factoring (and `AvatarRenderer`'s feed of the
   procedural pose to the player). `AvatarRig.kt` +53/−23 restores
   `proceduralLocalRotations` + `proceduralPelvisOffsetZ` factored
   out of `computePose`; `AvatarRenderer.kt` +19/−4 restores the two
   `baseRotations` feed sites and the `stepAnimations` parameter.
4. `BugReportAndMatParserTest` — `sanitizeFileToken` turned
   `"../../unsafe/../../snap.jpg"` into `"unsafe_____snap.jpg"` (one
   `"_"` per traversal character); `BugReportModels.kt` +1 collapses
   runs of `"_"` to one, so the token is `"unsafe_snap.jpg"`.
5. `SceneDiagnosticsTest` — `toFullSceneMarkdown` headed the inventory
   `"## Full 3D Scene Inventory (200 of 200)"` where the test pins
   `"(All Objects: 200)"`; `SceneDiagnostics.kt` +1/−1 uses the
   All-Objects heading for the full-scene variant. The test's face
   probe expected `"f19:"`; the formatter writes `"Face 19:"` —
   `SceneDiagnosticsTest.kt` +1/−1 aligns the probe to the formatter.

## 2. The Linux mirror (this cycle)

Contract + parameters + harness only, in `Kaleaon/linkpoint-linux`.
No Qt 6 on this VM and no base `.so` exists yet (the base has no
exported C ABI) — the pieces below are contract + parameters +
harness, honestly labelled stub (`base_not_linked`), never faked as
proven.

### 2a. Gestures tool wiring — the contract

`LpWorldTool` mirrors `ActiveWorldTool` in trunk order (NONE 0,
AREA_SEARCH 1, PHOTOTOOLS 2, VOICE_MIXER 3, RLVA_AUDIT 4,
BUILD_STUDIO 5, DIAGNOSTICS 6, GESTURES 7 — GESTURES is the
cycle-151 addition, last). The wiring contract is three verbs:

- `lp_world_tool_active_get()` — the currently active tool (NONE
  when no sheet is open). The stub echoes NONE.
- `lp_world_tool_active_set(tool)` — set the active tool. The chip's
  `onClick`: tap the active tool's chip → NONE, else → that tool;
  tapping also clears `selectedPick` (shell-side, not a symbol).
  The stub returns `LP_NOT_LINKED` (no session state) and
  `LP_INVALID_ARGUMENT` for an out-of-range tool.
- `lp_world_tool_gestures_sheet_open()` — 1 iff the active tool is
  GESTURES (the `GESTURES -> WorldGesturesSheet` branch is taken),
  else 0. The stub returns 0.

Constants: `LP_WORLD_GESTURES_CHIP_TEST_TAG "world_gestures_chip"`,
`LP_WORLD_GESTURES_SHEET_MAX_WIDTH_DP 400` (the sheet's
`.widthIn(max = 400.dp)`), `LP_WORLD_HUD_CHIP_MIN_HEIGHT_DP 48`
(every `ThemedHudChip` carries `.defaultMinSize(minHeight = 48.dp)`).

The Gestures FEATURE itself (sheet content, gesture list, playback)
already has its base surface in the U-60 section
(`lp_play_gesture` / `lp_play_gesture_asset`, Gesture v2) — no new
feature symbol is declared here, and NO gestures engine is invented.
If the base ever grows a gestures-list surface, it lands in the
U-60 section, not here.

The `WorldGesturesSheet.kt` modifier-first lint reorder has NO Linux
analogue: Qt has no modifier-first parameter convention and no such
lint. Recorded here, no symbol.

### 2b. Procedural-pose factoring — the contract

`LpAvatarMotion` is `AvatarMotionPose` (`AvatarAppearance.kt:260`,
in trunk order): STAND 0, WALK 1, RUN 2, SIT 3, SIT_GROUND 4,
FLY 5, HOVER 6, CROUCH 7, FALL 8, JUMP 9. Constants
`LP_AVATAR_REST_HEIGHT 1.90f`, `LP_AVATAR_SOLE_TO_PELVIS 1.09f`
(`AvatarRig.kt:19-20`). `LpQuat {x, y, z, w}` is AvatarRig's `Quat`;
the trunk's `euler(rx, ry, rz)` builds it XYZ-order with
`normalizeQuat`, and the stub reproduces that exact construction.

- `lp_avatar_procedural_pelvis_offset_z(motion, phase, hScale)` —
  `AvatarRig.proceduralPelvisOffsetZ` (pure). WALK/RUN
  `|cos(phase*freq)| * amp * hScale` (freq 9.5 RUN / 6.2 WALK; amp
  0.05 RUN / 0.025 WALK); SIT `-0.30 * hScale`; SIT_GROUND
  `-0.58 * hScale`; FLY `0.05 * sin(phase*2.1) * hScale`;
  HOVER/FALL/JUMP `0.04 * sin(phase*2.2) * hScale`; CROUCH
  `-0.32 * hScale`; STAND 0. `hScale` is avatar height /
  `LP_AVATAR_REST_HEIGHT` (the caller passes it; the trunk
  computes it from the clamped height inside `computePose`).
  NaN for an out-of-range motion; a NaN phase propagates
  (trunk-faithful).
- `lp_avatar_procedural_rotations_count(motion, phase)` — the number
  of joints in `proceduralLocalRotations` (pure, phase-independent):
  STAND 9, WALK/RUN 12, SIT/SIT_GROUND 11, FLY 11,
  HOVER/FALL/JUMP 8, CROUCH 11; -1 for an out-of-range motion.
- `lp_avatar_procedural_rotation(motion, phase, joint_name, out)` —
  one joint's procedural local rotation (pure). The trunk returns
  a `Map<String, Quat>`, so the lookup is BY JOINT NAME — there is
  no canonical index order (Kotlin `HashMap` iteration order is
  unspecified), and no index-based accessor is declared. Returns 1
  (found), 0 (joint not in this motion's map — it keeps bind pose,
  NOT an error), -1 (invalid arguments).

The two halves must stay in sync — both are the same motion spec,
split by what they depend on: rotations are height-independent;
the pelvis offset is the ONLY procedural term that depends on
`hScale`. `computePose` itself is NOT declared (only its factored
halves are the contract, so tests can reference them). The
`stepAnimations` `baseRotations` feed is the renderer's
`AnimationPlayer.evaluate` call at its two call sites (the
0f-phase site and the cadence site) — no new symbol; the shell's
observable end is the two factored functions above.

Joint tables (transcribed from `AvatarRig.kt` at `b5d51ec9`):

| Motion | Joints |
|---|---|
| STAND (9) | mTorso, mChest, mHead, mCollarLeft, mCollarRight, mShoulderLeft, mShoulderRight, mElbowLeft, mElbowRight |
| WALK/RUN (12) | mPelvis, mChest, mHipLeft, mHipRight, mKneeLeft, mKneeRight, mCollarLeft, mCollarRight, mShoulderLeft, mShoulderRight, mElbowLeft, mElbowRight |
| SIT/SIT_GROUND (11) | mTorso, mHipLeft, mHipRight, mKneeLeft, mKneeRight, mCollarLeft, mCollarRight, mShoulderLeft, mShoulderRight, mElbowLeft, mElbowRight |
| FLY (11) | mPelvis, mChest, mHead, mHipLeft, mHipRight, mKneeLeft, mKneeRight, mShoulderLeft, mShoulderRight, mElbowLeft, mElbowRight |
| HOVER/FALL/JUMP (8) | mHipLeft, mHipRight, mKneeLeft, mKneeRight, mShoulderLeft, mShoulderRight, mElbowLeft, mElbowRight |
| CROUCH (11) | mTorso, mHipLeft, mHipRight, mKneeLeft, mKneeRight, mAnkleLeft, mAnkleRight, mShoulderLeft, mShoulderRight, mElbowLeft, mElbowRight |

Notable values: STAND breathes (`sin(phase*1.4)` on torso/chest/
head); WALK stride 0.38 / RUN 0.62, arm swing 0.30 / 0.55; SIT
knees 1.45 / SIT_GROUND 1.85; FLY pelvis `euler(0, 0.52, 0)`;
CROUCH ankles `euler(0, -0.58, 0)`. Joints not listed keep bind pose.

### 2c. Bug-report token sanitize — the contract

`lp_bugreport_sanitize_token(input, out, out_len)` —
`BugReportSanitizer.sanitizeFileToken` (`BugReportModels.kt`, pure).
The full chain, in order:

1. `'/' -> '_'`
2. `".." -> '_'` (all non-overlapping occurrences, left to right)
3. `[^A-Za-z0-9._-] -> '_'`
4. collapse runs of `"_"` to one (the cycle-151 addition)
5. trim `'.'` and `'_'` from both ends
6. take(120)
7. blank → no token (returns 0, writes `""`)

Returns 1 (token written), 0 (blank), -1 (invalid arguments: NULL
input, NULL out, `out_len` 0). Pinned vector:
`"../../unsafe/../../snap.jpg"` → `"unsafe_snap.jpg"`. The trim
runs BEFORE the 120-cut — a trailing `"_"` left by the cut is NOT
re-trimmed (the trunk takes(120) after the trim, in that order).

### 2d. Diagnostics heading / face line — the contract

- `lp_diagnostics_full_scene_heading(object_count, out, out_len)` —
  `SceneDiagnosticsFormatter.toFullSceneMarkdown`'s full-scene
  heading (pure): `"## Full 3D Scene Inventory (All Objects: N)"`
  where N is the TOTAL object count (`snapshot.objects.size`), NOT
  the detail-list size. The in-sight variant
  `"## Detailed In-Sight Scene Inventory (Top X of Y)"` is UNCHANGED
  and is NOT re-declared here. Returns `LP_OK` /
  `LP_INVALID_ARGUMENT` (negative count, NULL out, `out_len` 0, or
  a buffer too small for the heading).
- `lp_diagnostics_face_line_prefix(face_index, out, out_len)` — the
  formatter's face-line prefix (pure): `"Face N:"` — the markdown
  writes `"  - Face 19: shader=`...` hidden=..."`, and the test
  probe aligns to it (was `"f19:"`). Returns `LP_OK` /
  `LP_INVALID_ARGUMENT` (negative index, NULL out, `out_len` 0, or
  a buffer too small).

## 3. Qt 6 consumption (Linux parameters)

- **Gestures chip**: a `QToolButton` (or HUD toolbar button) labelled
  "Gestures" in the world HUD toolbar, checkable, with the
  `world_gestures_chip` object name for UI tests; keyboard-first
  (Tab to the toolbar, Enter/Space toggles, Esc closes the open
  sheet — the same Tab/Enter/Esc rule as every other Linux HUD
  control). The sheet is a resizable `QDialog`/`QDockWidget`,
  max width 400 dp-equivalent, anchored top-right of the 3D view
  with the same clearance the Android branch uses (top 60, end 10,
  start 10, bottom = HUD clearance). The sheet's content reuses the
  U-60 gesture playback surface (`lp_play_gesture` /
  `lp_play_gesture_asset`); the sheet itself is shell-side Qt, not
  a base symbol. XDG config: the active tool is session state, not
  persisted (the Android `activeTool` is composable state).
- **Procedural pose**: the Filament avatar rig consumes the two
  factored functions exactly as `AvatarRenderer` does: the
  procedural rotations feed the animation player's `baseRotations`
  before the blended `.anim` pose is applied, and the pelvis offset
  feeds the pose's pelvis Z (subject to the cycle-120 rule: when the
  blended pose controls `mPelvis`, the offset is NOT applied).
  No Qt symbol; the rig is Filament-side.
- **Sanitize**: the bug-report export path calls
  `lp_bugreport_sanitize_token` on every attachment file name
  before writing under the `bug-reports` directory (the
  `LP_DIAGNOSTICS_BUG_REPORTS_DIR` layout from the cycle-73
  section). A blank token means the attachment is skipped, never
  written under an invented name.
- **Diagnostics**: the full-scene markdown export (diagnostics
  dialog / share path) uses `lp_diagnostics_full_scene_heading`
  for the full-scene variant and the face-line prefix for each
  drawn face line. The in-sight variant keeps its existing
  heading.

## 4. Test vectors (harness)

- V-CI65-T1/T2: tool table (GESTURES == 7, 8 entries), chip tag,
  sheet 400 dp, chip 48 dp; stub echoes NONE, set fails honestly
  (`LP_NOT_LINKED`), sheet closed, out-of-range set invalid.
- V-CI65-P1: pelvis offset per motion (WALK 0.025 / RUN 0.05 at
  phase 0, quarter-period zeroes, SIT −0.30, SIT_GROUND −0.58,
  FLY 0.05 at quarter period, HOVER/FALL/JUMP 0.04 at quarter
  period, CROUCH −0.32, hScale scaling, NaN on bad motion).
- V-CI65-P2: rotation counts per motion (9/12/11/11/8/11),
  phase-independent, −1 on bad motion.
- V-CI65-P3: rotation quats by joint name (float32 euler goldens:
  STAND mTorso/mHead identity at phase 0, WALK mPelvis/mHipLeft/
  mKneeLeft, SIT mHipLeft, SIT_GROUND mKneeLeft, FLY mPelvis,
  HOVER mHipLeft, CROUCH mAnkleLeft; absent joint → 0, NULL →
  −1, bad motion → −1).
- V-CI65-S1: sanitize vectors (pinned
  `"../../unsafe/../../snap.jpg"` → `"unsafe_snap.jpg"`,
  clean passthrough, slash/space/paren collapse, triple-dot
  `"a...b"` → `"a_.b"`, blank → 0, 200-char cut to 120,
  NULL → −1).
- V-CI65-D1/D2: heading for 200/0/1 objects, negative/too-small/
  NULL invalid; face prefix for 19/0, negative/NULL invalid.

## 5. Traps (do not "fix" them)

- The tool enum order is the trunk's `ActiveWorldTool` order
  (GESTURES last, == 7) — do not reorder or renumber.
- The chip toggle clears `selectedPick` — shell-side behaviour,
  not a symbol; do not add a `selectedPick` symbol to this section.
- The pelvis offset is the ONLY `hScale`-dependent procedural term
  — rotations never take `hScale`.
- The rotation lookup is by joint name, never by index (Kotlin
  `HashMap` order is unspecified).
- A joint absent from a motion's map keeps bind pose (return 0);
  it is NOT an error.
- The sanitize trim runs BEFORE the 120-cut.
- The heading shows the TOTAL object count, never the detail-list
  size; the in-sight heading is a different string and is untouched.
- The face line is `"Face N:"`, never `"fN:"`.
- The modifier-first lint has no Linux analogue — do not invent a
  Qt lint symbol for it.

## 6. Deliberately NOT declared

No gestures-engine symbol; no modifier-first lint symbol; no
`computePose` symbol (only its factored halves); no
`stepAnimations`/`evaluate` symbol (the renderer feed); no
in-sight heading symbol (unchanged); no `WorldScreen`/
`ThemedHudChip` Qt widget symbol (specified, not built); no login
screen / start-location / animesh / E-1 / U-59 symbol (untouched);
no Shout symbol (cycle 146, untouched).

## 7. Live legs (wait on the `.so` + a live session)

- L-CI65-1: Gestures chip toggles the sheet open/closed on the
  live world HUD; the sheet lists gestures and plays one via
  `lp_play_gesture` (U-60 live leg).
- L-CI65-2: procedural pose live — walk/run/sit/fly/crouch the
  avatar on the local OpenSim and read back the factored rotations
  + pelvis offset against the harness vectors.
- L-CI65-3: sanitize live — export a bug report with a traversal
  file name and confirm the written file is `unsafe_snap.jpg`.
- L-CI65-4: diagnostics live — full-scene markdown export shows
  `(All Objects: N)` with N the live object count; face lines
  read `Face N:`.
- L-CI65-5: Qt 6 build proof on a machine with Qt (chip + sheet
  widgets compile).
- L-CI65-6: all prior harnesses still `base_not_linked` after the
  stub change (the suite sweep).

## 8. Status

Contract + parameters + harness landed in cycle 151. The base does
NOT yet export these symbols (no `@CName` exports, no `.so`).
Live legs L-CI65-1–L-CI65-6 wait on the base C ABI export + Qt 6
build proof + a live session. Gestures is NOT catch-up: its feature
surface (U-60 playback) already exists and the wiring contract is
landed here.
