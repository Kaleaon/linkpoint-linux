# C354 — NotecardEncoder + locomotion feed (D261 follow-ups)

Mirror cycle 354 (Dec 9, 2026). Android a60b1d1c ("feat(viewer): add new
UI layout packs and movement preferences", v2.0.0.106 "Linkpoint 2.0.4",
LIVE; full sha a60b1d1ce7477f1946cd67cc0c63a1fc678f0500, parent
cea65f1af32c09f2a428309244150adcc2b96224). All reads at the pinned rev
(git show / git grep at a60b1d1c).

Two follow-ups to the cycle-339 D261 AO landing:

1. **NotecardEncoder** — `PresenceAndAo.kt:433–454` (blob 983ef37b, 454
   lines). One function, `encodeLindenTextV2(plainText): ByteArray`,
   wrapping plain UTF-8 text into SL's standard `Linden text version 2`
   notecard asset envelope for upload via `UpdateNotecardAgentInventory`.
   Zero call sites in a60b1d1c — encode-only, no upload flow wired.
2. **Locomotion snapshot feed** — `AoLocomotionState`
   (`PresenceAndAo.kt:171–197`) is already declared here as
   `LpD261AoLocomotion` + `lp_d261_ao_detect_slot` (cycle 339). This
   cycle lands the *feed*: `ViewerSession.kt` (blob f43ea556, 6,022
   lines) `setMovement()` publishes `_locomotion` on every movement
   call, and `followOwnAvatar()` owns `isSeated` from scene parenting.
   This closes the cycle-339 locomotion-feed gap (FLY / HOVER / SIT /
   GROUND_SIT / RUN slots could not trigger on the shells) at contract
   level.

## The envelope (verbatim)

```
Linden text version 2
{
LLEmbeddedItems version 1
{
count 0
}
Text length <byteCount>
<body bytes>
}
```

- Normalize `\r\n` and `\r` → `\n` **before** taking UTF-8 bytes
  (NotecardEncoder only — see the twin-encoder note below).
- `Text length` is the UTF-8 **byte** count of the normalized body, not
  a character count (`"café — ✨"` is 13 bytes; `"é"` alone is 2).
- Footer is `"\n}\n"` — one blank line, then the closing brace.
- Empty text encodes to the header with `Text length 0` + footer.

## The twin encoders (D-C354-2 — read this before touching encode)

There are TWO encoders producing the same envelope at a60b1d1c:

| | PresenceAndAo `NotecardEncoder` | inventory `NotecardParser` |
|---|---|---|
| Function | `encodeLindenTextV2` | `encodeLindenNotecard` |
| CR handling at encode | normalizes `\r\n` and `\r` → `\n` | **none** — `bodyText.toByteArray(UTF_8)` directly |
| Call sites | **zero** | the live one: `ViewerSession.saveNotecardText` (:2877) |
| Test | none | `PresenceAndAoTest` round-trip test exercises it |

The decode side (`inventory NotecardParser.extractBodyText`, mirrored
here as `lp_notecard_extract_linden_v2`) collapses `\r\n` → `\n` only —
a bare `\r` survives a Parser-encoded asset through extract. The two
encoders therefore differ **only** on CR input; the envelope bytes are
otherwise identical, so a NotecardEncoder-encoded asset decodes
identically through `extractBodyText`. Do NOT "unify" them — the
difference is landed Android behaviour, and the upload path (b) is the
one the shell will call when the base verbs land.

## The extract companion (D-C354-4)

`lp_notecard_extract_linden_v2` mirrors inventory
`NotecardParser.extractBodyText` exactly. It never fails on envelope
shape:

- Empty input → `""`.
- A UTF-8 BOM is skipped; leading horizontal whitespace (space/tab)
  before the header is skipped.
- If the bytes do NOT start with `"Linden text version "`, the whole
  input is returned as clean UTF-8 (trailing NULs stripped, `\r\n` →
  `\n`).
- Otherwise lines are scanned for the OUTER `Text length <N>` at brace
  depth ≤ 1 (embedded items live at depth ≥ 2, so an embedded item's
  own `Text length` line is never mistaken for the outer one); the body
  is N bytes clamped to what is available, decoded clean (trailing NULs
  stripped, `\r\n` → `\n`).
- No `Text length` line → the whole input cleaned, never an error.

## The feed (verbatim from ViewerSession.kt)

- `_locomotion` is a `MutableStateFlow(AoLocomotionState())`, published
  as the public `locomotion: StateFlow<AoLocomotionState>` (:245–247).
- `setMovement(forward, strafe, up, yaw, fly, fast = true, turn,
  mouselook, fromAutoPilot)`: strafe positive = left; up is +1 rise /
  −1 descend when flying; turn +1 left / −1 right.
- `runActive = (fast || _alwaysRun.value) && (forward != 0 || strafe
  != 0)` (:5936). (fast || alwaysRun) alone never runs; turn-only
  input never runs (D-C354-7).
- Snapshot published as `AoLocomotionState(forward, strafe, up, turn,
  isFlying = fly, isRunning = runActive, isSeated = _isSeated.value,
  isGroundSitting = (f and AgentControl.SIT_ON_GROUND) != 0L)`
  (:5940–5955). `SIT_ON_GROUND` is `0x20000L` (base `Wire.kt:440`;
  already `LP_AGENT_CONTROL_SIT_ON_GROUND` here).
- `isSeated` has TWO writers (D-C354-6): `setMovement` only PUBLISHES
  `_isSeated.value` into the snapshot; `followOwnAvatar` OWNS
  `_isSeated` from scene parenting (`parented =
  scene.findByFullId(agentId).parentId != 0L`). The shell must feed
  `is_seated` from the latch step output, never from its own parenting
  read directly. If `_locomotion.isSeated != _isSeated`, the snapshot
  is updated with a copy (:5982–5984) — a one-line shell assignment, no
  symbol. The 600 ms STAND_UP latch rides the AgentUpdate send only —
  it is NOT in the snapshot and gets no symbol.
- The pending-sit latch: `sitOn` / RLVa `ForceSit` set `pendingSitState
  = true`, `pendingSitUntilMs = clock() + 3000`, `standUpLatchUntilMs
  = 0`, `_isSeated = true` immediately; `standUp` / `ForceUnsit` set
  `pendingSitState = false`, `pendingUntil = clock() + 3000`,
  `standUpLatchUntilMs = clock() + 600`, `_isSeated = false`
  immediately. On each `followOwnAvatar` tick: if a pending state
  exists and `parented == pending`, the pending clears (and if
  `!parented` the stand-up latch resets to 0) and `_isSeated =
  parented`; else if `now >= pendingUntil` the pending clears and
  `_isSeated = parented`; else `_isSeated` is unchanged. With no
  pending state, `_isSeated = parented` directly.
- `detectSlot()` (cycle 339, `lp_d261_ao_detect_slot`) consumes the
  feed: seated → SIT, ground-sit → GROUND_SIT, flying → FLY_UP /
  FLY_DOWN / FLY / HOVER, up → JUMP / CROUCH, fwd/strafe → RUN if
  running else WALK, turn → TURN_LEFT / TURN_RIGHT, else STAND.

## C ABI surface (all in `include/linkpoint_base.h`, §C354)

| Symbol | Kind | Notes |
|---|---|---|
| `lp_notecard_encode_linden_v2` | pure | PresenceAndAo encoder, computed for real by the stub |
| `lp_notecard_extract_linden_v2` | pure | inventory extractBodyText, computed for real by the stub |
| `lp_d261_ao_feed_is_running` | pure | the runActive rule (:5936) |
| `lp_d261_ao_feed_is_ground_sitting` | pure | the SIT_ON_GROUND bit test (:5948) |
| `lp_d261_ao_feed_build` | pure | the setMovement snapshot publish (:5940–5955) |
| `lp_d261_ao_sit_latch_init` | pure | fresh latch: no pending, clocks zero |
| `lp_d261_ao_sit_latch_request_sit` | pure | sitOn / ForceSit latch arm |
| `lp_d261_ao_sit_latch_request_stand` | pure | standUp / ForceUnsit latch arm |
| `lp_d261_ao_sit_latch_step` | pure | one followOwnAvatar tick (:5965–5990) |
| `LpD261AoSitLatch` | struct | pending (−1 none / 0 stand / 1 sit) + two clocks |
| `LP_D261_AO_SIT_TRANSITION_GRACE_MS` | const | 3000 |
| `LP_D261_AO_STAND_UP_LATCH_MS` | const | 600 |
| `LP_NOTECARD_TEXT_LENGTH_MARKER` | const | `"Text length "` |
| `LP_NOTECARD_FOOTER` | const | `"\n}\n"` |

Buffer convention for encode/extract: `out_len` must hold the result
plus a NUL terminator; on success `*written_out` is the byte count
(excluding the NUL); on a too-small buffer the call returns
`LP_INVALID_ARGUMENT` and `*written_out` is the required byte count.

## Counted session verbs: ZERO (D-C354-3)

The feed is pure — computed from input state the shell already owns —
and the notecard surface is encode + extract only. The upload verbs are
standing base gaps and are NOT declared here:

- `ViewerSession.saveNotecardText` — `UpdateNotecardAgentInventory`
  two-step: LLSD `item_id` POST, then the payload POST to the returned
  uploader URL (30 s / 45 s timeouts), returns the new asset id.
- The load path — `ViewerAsset` capability GET + `extractBodyText`.

Until the base verbs land they stay honestly unimplemented, never
`LP_NOT_LINKED` stubs pretending to be a send. The AO send surface
stays `lp_d261_ao_send` (cycle 339). No WORK-QUEUE claim: both pieces
live in Android's trunk `core/`, not linkpoint-base; base-seed untouched
(U-67 in flight there). Presence base verbs are NOT this cycle (cycle
343 did the UI; base verbs blocked on U-67/flag).

## Qt 6 consumption (Linux parameters)

- **AO Manager / notecard save (future):** when the base upload verbs
  land, the shell offers "Save AO profile as notecard" from the AO
  drawer: codec text → `lp_notecard_encode_linden_v2` → upload. Until
  then the menu entry stays honestly disabled with the reason shown
  (same pattern as the cycle-339 disabled live-unpack UI).
- **AO profile round-trip (now):** codec text → notecard envelope →
  extract → codec decode is testable offline; the harness pins it. The
  per-account file `~/.config/linkpoint/<account>/ao.conf` (cycle 339)
  keeps holding the codec text verbatim.
- **Locomotion feed (now):** the shell's movement dispatch
  (`lp_set_movement`, existing) feeds `lp_d261_ao_feed_build` with the
  same inputs on every movement call; the sit latch (`LpD261AoSitLatch`,
  one per session) is stepped on every scene-update tick with the
  avatar's parenting state, and its `is_seated` output feeds the next
  build. The resulting snapshot goes to `lp_d261_ao_detect_slot` and
  `lp_d261_ao_controller_evaluate` (cycle 339) exactly as `ViewerHost`
  feeds `session.locomotion` into `evaluateAoNow()`.
- **Keyboard-first:** nothing new — the feed reads the existing
  movement inputs; no new key bindings.

## Test vectors (harness `tools/c354_notecard_locomotion_harness.cpp`)

- **Encode:** empty → exact envelope (`Text length 0`); `"hello"` →
  exact envelope (84 bytes); CRLF / CR-only / mixed → all LF with the
  byte count of the normalized body; `"é"` → `Text length 2`;
  `"café — ✨"` → `Text length 13`; CRLF inside multi-byte text keeps
  bytes intact; NULL / zero-length / too-small buffers →
  `LP_INVALID_ARGUMENT` (too-small reports the required size: 84 for
  `"hello"`); exact-size buffer succeeds.
- **Extract:** the Android `PresenceAndAoTest` vector verbatim
  (`"Welcome to Linkpoint!\nLine 2 — café & 3D worlds ✨\n
  secondlife://Ahern/128/128/25"`) encodes then extracts round-trip;
  CRLF-encoded asset → LF text; raw text without a header → whole
  input cleaned; empty asset → `""`; BOM skipped; leading spaces/tabs
  skipped; `Text length` larger than available → clamped; trailing
  NULs stripped; a `Text length` line at brace depth 2 ignored (the
  outer one wins); header without `Text length` → whole input cleaned;
  a Parser-encoded asset keeps a bare `\r` (D-C354-2); NULL / zero /
  too-small → `LP_INVALID_ARGUMENT` with the required size reported.
- **Feed:** `runActive` truth table (8 cases incl. turn-only never
  runs); ground-sit bit tests (0 / 0x20000 / 0x20000|1 / 0x10000);
  `feed_build` + `detectSlot` integration (WALK / RUN / FLY_UP / HOVER
  / SIT-beats-movement / GROUND_SIT / TURN_RIGHT / CROUCH); NULL out →
  `LP_INVALID_ARGUMENT`.
- **Sit latch:** init values; `request_sit` arms pending=1 until
  now+3000, stand latch 0; pending + not parented + not timed out →
  unchanged; parented match → seated, pending clears; `request_stand`
  arms pending=0 until now+3000, stand latch now+600; pending stand +
  still parented → unchanged; timeout resolves to parented and the
  stand-up latch is NOT cleared on timeout; no pending → seated
  follows parenting; parented==pending==stand clears the stand-up
  latch to 0; NULL args → `LP_INVALID_ARGUMENT`.
- **Codec round-trip through the notecard:** default profile and a
  custom profile (set named `"Test | Set"`, one WALK animation) both
  survive encode → wrap → extract → decode with all fields intact.

## Deliberately NOT landed

- Any upload verb (`saveNotecardText` / `ViewerAsset` load) — standing
  base gaps (D-C354-3).
- Any presence verb (cycle 343 UI; base verbs blocked on U-67/flag).
- A second `detectSlot` symbol (cycle 339) or send symbol
  (`lp_d261_ao_send`, cycle 339).
- A stand-up-latch send symbol (the 600 ms STAND_UP flag rides
  `sendAgentUpdate` only).
- Any `setMovement` dispatch symbol (`lp_set_movement` already exists
  — the feed reads the same inputs, it does not re-dispatch them).
- Any Qt widget / Filament / renderer symbol.
- Any "unify the two encoders" change — the difference is landed
  Android behaviour (D-C354-2).

## New gaps found

- **D-C354-8 (twin-encoder divergence, recorded not fixed):** the live
  upload path (`NotecardParser.encodeLindenNotecard`) does not
  normalize CR at encode, while the pinned `NotecardEncoder` does. A
  notecard saved from text containing a bare `\r` will carry the `\r`
  through the live path and lose it through the pinned path. The
  difference only matters for bare-`\r` input (ordinary typing never
  produces it); if Joe ever reports a notecard round-trip difference,
  this is the first suspect. Fix belongs to the Android trunk (pick one
  encoder for the upload path), not to this contract.
- **D-C354-9 (latch clock source):** the latch step takes `now_ms` from
  the caller; Android uses `ViewerSession.clock()`. The Linux shell
  must pass the same monotonic clock it uses for the 1 s AO ticker
  (cycle 339), never wall time — a wall-clock step backwards would
  hold a pending sit past its grace. Recorded; the harness passes
  explicit clocks.
