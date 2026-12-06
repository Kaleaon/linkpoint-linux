# Radar parity — Linux parameters (mirror cycle 184)

Source: Android remote main **c1c850b5** "feat(chat): add slash
command support to composer" (Joe, 2026-12-05T21:53:03Z, parent
591704cf, 16 files, +~2000/−~150; shipped GREEN as v2.0.0.100,
CI #89 + Publish #100 success). Pinned from the s474 audit
(goal `hidden_files/s474-c1c850b5-audit.md`) + the 16
`s474-c1c850b5-patch-*.txt` files + the trunk sources read in
the local Android tree. The C ABI contract lives in
`include/linkpoint_base.h` (§ "Radar parity"); the check is
`tools/radar_parity_harness.cpp` (125 checks, all green
against the stub). This doc is the Linux-parameters companion:
how the Qt 6 shell consumes the contract, in Linux parameters.

## 1. What the chunk is

Slash commands in the chat composer, Teleport Back/Forward
history, Auto-Pilot walk-to + Follow-Avatar, friend add/remove
+ rights, Set Home, Landmark creation, TeleportRequest offers
(IM dialog 26), a tappable 5×5 Map, radar tap-to-TP /
walk-to, and the aurora inverse-transpose normal fix. On
Linux this lands as contract only: the slash parser, the
history state machine, the Auto-Pilot step rule, the map/radar
coordinate mapping and the aurora normal transform are pure
and computed for real by the stub; every session verb returns
`LP_NOT_LINKED` until the base exports its C ABI and the real
`.so` exists.

## 2. Slash commands — Linux parameters

The composer is the Qt 6 chat bar (the 3D view's bottom dock
and the full Chat tab's local-chat composer — both call the
same `lp_slash_parse`). Keyboard-first, as everywhere on
Linux: **Tab** moves between the composer, the range picker
(Say/Shout/Whisper) and Send; **Enter** sends; **Esc**
clears the composer (it does not send). The range picker is a
keyboard-focusable control, never a touch-only gesture.

| Input | Action |
|---|---|
| plain text | `SEND_CHAT`, composer range, channel 0 |
| `/tp 128 64 30`, `/tp 128, 64`, `/tp 128/128/30` | local teleport (z optional — falls back to the current region z, else 30) |
| `/tp Region/x/y/z`, `/tp Region x y [z]` | teleport to a region at coords (z defaults 25) |
| `/tp secondlife://Region/x/y/z`, `/tp hop://host/Region/x/y/z` | SLurl teleport (bare SLurl defaults 128/128/30) |
| `/tp Region` | teleport to the region centre (128, 128, 25) |
| `/home`, `/gth` | teleport home |
| `/sethome` | set Home to the current region + position |
| `/landmark [name]`, `/lm [name]` | create a Landmark here |
| `/follow <name>` | follow the first nearby avatar whose name contains it |
| `/lookat <name>` | focus the camera on that avatar |
| `/stop` | stop Auto-Pilot / Follow |
| `/shout`, `/whisper`, `/say <text>` | send in that range (overrides the composer range) |
| `/me <text>` | sent **verbatim** ("/me dances" stays "/me dances"), SAY, channel 0 — there is no emote type |
| `/<n> <text>` | send on channel n |
| `/tp`, `/follow`, `/lookat`, `/shout`, `/whisper`, `/say` with no argument; bare `/<n>` | **no action** — the input box is left untouched |

Traps (do not "fix" them — they are the trunk's behaviour,
pinned in the harness): `/home <extra>` and `/stop <extra>`
are **sent as chat**, not executed; an unknown `/foo` is sent
as chat, never dropped; `/follow` / `/lookat` with no nearby
name match do nothing and clear the input (follow-up (5) in
§6). Cross-region `/tp` needs a coroutine scope in the
trunk; on Linux the shell launches the name lookup on its
worker thread and only the same-region fast path runs
synchronously.

## 3. Teleport Back / Forward

Session-scoped stacks, 32 entries each, caller-owned
(`LpTeleportHistory`, fixed arrays — no allocation across
the C ABI). A departure is recorded before the teleport
attempt: the current region snapshot (name, 64-bit handle,
x/y/z, timestamp in ms — the caller supplies the clock).
Dedupe: a departure within 1 m on all three axes of the
last back entry, in the same region, only clears the
forward stack — it does not push a duplicate. A new
departure clears the forward stack. Back pops the back
stack and pushes the current snapshot on the forward stack;
Forward is symmetric. Both teleport with `recordHistory =
false`.

Linux UI: the Map screen's Back / Forward buttons (enabled
from `lp_teleport_history_can_go_back/_forward`), plus
keyboard shortcuts — **Alt+Left** / **Alt+Right** on the Map
screen, matching the desktop convention (no touch swipe).
The history is session-scoped: it resets on logout (the
trunk clears it in `resetSessionState`), and it is never
persisted to `~/.config/linkpoint/`.

## 4. Auto-Pilot + Follow

`lp_auto_pilot_step` is one 100 ms tick (the trunk's
`agentUpdateLoop` delays 100 ms while Auto-Pilot is active,
else 1000 ms). Inputs: the avatar's current position, the
target position (walk-to destination, or the follow target's
resolved position — scene position within draw distance,
else the coarse-list position; the shell resolves it, the C
side never looks an avatar up), the clamped stop distance,
the body yaw, and the mode. Outputs: forward 0/1, up
−1/0/1, yaw (atan2(dy, dx), or the body yaw within 0.05 m
horizontally), fly, fast, arrived (WalkingTo) /
facing_only (Following).

Rules: arrival needs horizontal distance ≤ stop distance
**and** |dz| ≤ 3.5 m. WalkingTo stops with "Arrived at
<label>"; Following faces the target and pauses until the
target moves again. Flight starts when |dz| > 4.0 m
(up ±1 when |dz| > 2 m); fast walking when the horizontal
distance is > 8.0 m. Stop distances clamp: Follow 1–10 m
(default 2.5 m), walk-to 0.8–10 m (default 2.0 m).

Session rules the shell drives, not the step function: any
manual non-zero movement cancels Auto-Pilot; any teleport
cancels it; the status banner (Following <name> · <d> m /
Walking to <label> · <d> m, with a Stop button) is a Qt 6
status-bar widget. There is **no stall/timeout** in the
trunk (follow-up (4) in §6): an unreachable target is
walked toward forever until the user stops it — the Linux
shell must offer the same Stop affordance, prominently.

## 5. Friend ops, Set Home, Landmark, TeleportRequest

Wire codecs, pinned VERBATIM in the header (s474 audit §2 —
byte-exact against the Lumiya heritage tree; never
re-invented). Summary; the header comments are
authoritative:

- **TerminateFriendship, Low 300** (`0xFFFF012C`):
  AgentData { AgentID, SessionID } + ExFriendID. Reliable.
  The sim's echo decodes as AgentID, SessionID skipped only
  when ≥ 32 bytes remain, then ExFriendID.
- **GrantUserRights, Low 320** (`0xFFFF0140`): AgentData +
  u8(1) + FriendID + s32(mask, clamped to 1|2|4 — ONLINE /
  MAP / MODIFY). Reliable. Lumiya has NO AgentRelated block
  here (the audit's first suspicion was wrong). The sim's
  echo is `ChangeUserRights`, Low 321 (`0xFFFF0141`):
  AgentID (only — no SessionID) + u8 count + (uuid, s32)
  pairs; the rights map per direction (given when the
  message's agent is me and the related id is the friend,
  has when reversed).
- **SetStartLocationRequest, Low 324** (`0xFFFF0144`):
  AgentData + SimName (str1, 254) + LocationID (u32,
  default 1 = Home) + LocationPos (vec3) + LocationLookAt
  (vec3, default (1, 0, 0)). Position defaults 128/128/30;
  lookAt is (cos(bodyYaw), sin(bodyYaw), 0). Fails with no
  current region or no region name.
- **CreateInventoryItem, Low 305** (`0xFFFF0131`): AgentData
  + CallbackID (u32, 0) + FolderID (Landmarks folder) +
  TransactionID (fresh UUID) + NextOwnerMask (u32,
  `0x0008E000`) + Type (u8, 3) + InvType (u8, 3) +
  WearableType (u8, 0) + Name (str1, 254) + Description
  (str1, 254). Reliable. The landmark name defaults to
  "<parcel>, <sim> (x, y, z)" or "<sim> (x, y, z)"
  (`lp_radar_landmark_default_name`); the description to
  "<sim> (x, y, z)". The trunk inserts a SYNTHETIC local
  item with id = the transaction UUID — see follow-up (1).
- **TeleportRequest**: an ImprovedInstantMessage with dialog
  **26** (`0x1a`) and a **fresh session UUID per request**.
  An incoming dialog-26 IM surfaces a
  `PendingOffer.TeleportRequest` (id = the IM session id,
  or a fresh UUID when it is the zero UUID; deduped by id).
  Accepting sends a lure via the existing offer-teleport
  verb; **declining sends no packet** — the offer is just
  removed from the banner.

Linux UI: the People / Friends tab gains Remove (with a
confirm dialog — friend removal is destructive) and the
three rights toggles (Online / Map / Modify) per friend;
the Map screen gains Set Home Here and Create Landmark
buttons; TeleportRequest offers appear in the same offers
banner as lures, with Accept / Decline. All of these are
Qt 6 widgets in the shell — no Qt symbols in the contract.

## 6. Known follow-ups (audit §4 — recorded, NOT fixed)

1. **Landmark synthetic item never reconciled.**
   `createLandmarkHere` inserts a local item with id = the
   transaction UUID; nothing handles the sim's
   `UpdateCreateInventoryItem` reply (Low 267 — the constant
   exists, no decoder), so the phantom id stands until an
   inventory refresh, and actions on it would target a
   nonexistent item id. Fix: add the decoder + replace the
   tx id with the real item id.
2. **Teleport-to-avatar coarse z.** `tz =
   max(coarseZ, myZ)` — a user flying above the target
   teleports to their own altitude above the target, then
   falls. `computeDistanceToAvatar` uses the raw coarse z,
   inconsistently. Should be the target's z (or terrain
   height), not max(target, mine). The offset helper
   (`lp_radar_teleport_to_avatar_offset`) takes tz as
   given and does not apply the rule.
3. **History mutated before the attempt.**
   `teleportBack` / `teleportForward` (and `teleport()`)
   record/mutate history before the teleport attempt; a
   failed attempt still consumes the step. (A side-chat
   check the same day found the same shape in
   `teleport(regionName)`: a failed name lookup pollutes
   Back/Forward.) Fix: move the mutation after success
   (or restore on failure).
4. **Auto-Pilot has no stall/timeout.** An unreachable
   target is walked toward forever. Fix: add a stall
   detector or a timeout.
5. **`/follow` / `/lookat` silent no-match.** With no
   nearby name match the input is cleared and nothing
   happens. Fix: surface a "Resident not nearby" notice
   like `startFollowAvatar` does.

## 7. The 7c1b7849 delta — LANDED in cycle 186 (Android d6a4cc1c)

The PR #24 merge (7c1b7849, parents c1c850b5 + b82d864b)
was repaired by Android commit d6a4cc1c ("fix(ci): repair
PR #24 merge — restore circuitSentAt + align normal-guard
name", CI #92 green, shipped v2.0.0.102) and is mirrored
here in cycle 186. The merge had two merge-resolution
artifacts; each lands (or is recorded) as follows:

- **The real UDP fix** is the `.let` form in
  LocalGridServer: `.let { existing -> …; active }` — the
  server acks the FIRST UseCircuitCode to the stored peer
  (plus a CompleteAgentMovement peer-resolution branch by
  agent ID). The c1c850b5 **test resend workaround**
  (resend UseCircuitCode every 400 ms until acked) is NOT
  copied as a design — it worked around the server acking
  the first packet to a placeholder address, and it was
  removed by the merge.
- **The aurora rename — LANDED**: the shader helper local
  `nrmLen` becomes `transformedLength` in all four helper
  copies (GlesShaderLibrary.kt, +8/−8), and the test pins
  `"transformedLength > 1e-5"`. On Linux the same rename is
  `lp_aurora_transform_normal` (header doc + stub local,
  cycle 184 form): `transformedLength`, 1e-5 guard,
  (0, 0, 1) fallback — the rename changes no numbers. The
  radar harness pins the guard boundary at F09/F10
  (transformedLength 2e-5 normalises, 5e-6 falls back),
  the Linux form of the trunk's GlesEngineTest :165 pin.
- **The `circuitSentAt` restoration — VERIFIED-ALREADY
  (no contract surface)**: d6a4cc1c restores one line in
  LocalGridServerTest.kt only — `var circuitSentAt =
  System.currentTimeMillis()` right after the first
  UseCircuitCode send. It is test scaffolding, not
  protocol: the Linux LocalGrid contract (cycle 180)
  declares no send-timestamp surface — no `circuitSentAt`,
  no `movementSentAt`, no per-send timestamp verb — and
  nothing in it dropped a declaration. The send ORDER the
  timestamp measures (first UseCircuitCode, then
  CompleteAgentMovement) is already pinned in §5 above.
  Nothing to land; recorded here so the next audit does
  not re-raise it as a missing symbol.

## 8. Map / radar — Linux parameters

- **Map tile tap**: `lp_map_tile_tap_to_local_coords`
  (tap offset inside a tile → local coords, Y flipped so
  north is at the top, clamped 1..254) + the region handle
  `(gridX*256 shl 32) | (gridY*256)`
  (`lp_region_handle_for_grid`). A tap teleports via
  `lp_radar_teleport_by_region_handle` with the current z
  (or 30 m). The 5×5 grid is a Qt 6 widget (row 0 = north,
  centre tile bordered); tile taps are mouse clicks, and
  keyboard users reach the same destinations through the
  destination field + Enter.
- **Radar canvas**: `lp_radar_region_to_canvas` /
  `lp_radar_canvas_to_region` (region 256 m, north up) +
  `lp_radar_hit_test` (nearest avatar dot within the
  24 dp hit radius; ties go to the later avatar). A hit
  **selects** the avatar (the radar shows its actions —
  Teleport / Offer / Request / Follow); a miss
  teleports (tap-to-teleport mode) or starts Auto-Pilot
  (walk mode) to the tapped point at the avatar's current
  z (or 30 m). Say ring 20 m, Shout ring 96 m, heading
  cone 50° — all drawn by the shell from the same
  constants; the dots are green for friends, the
  self-marker is centred on the avatar's position.
- **Teleport to avatar**: 1.5 m personal-space offset
  toward the viewer (`lp_radar_teleport_to_avatar_offset`),
  destination clamped 1..255 m in x/y, 1..4095 m in z.
  Scene position is preferred when the avatar is within
  draw distance; otherwise the coarse-list position (see
  follow-up (2) for the coarse-z wart).

## 9. Aurora normal transform

`lp_aurora_transform_normal` transcribes the c1c850b5 GLSL
helper verbatim (all four lit/rigged shaders, ES2 + ES3):

```
x = m[0].xyz; y = m[1].xyz; z = m[2].xyz;
rawNrm = cross(y, z) * n.x + cross(z, x) * n.y + cross(x, y) * n.z;
len = length(rawNrm);
out = len > 1e-5 ? rawNrm / len : vec3(0, 0, 1)
```

`transform` is a column-major mat4 (`transform[0]` is the
first column). This is NOT the PR #21
`lp_normal_transform_inverse_transpose`: that contract
carries the determinant-sign factor and REFUSES a singular
matrix (1e-12 guard, no fallback). The c1c850b5 helper has
NO sign factor and a 1e-5 guard with a (0, 0, 1) fallback —
for a mirrored (negative-determinant) model matrix the two
disagree on the normal's direction, and for a near-singular
matrix this one falls back where the PR #21 one refuses.
Both stand: the PR #21 symbol is the Filament material
path's rule; this symbol is the trunk GLSL helper's rule
as shipped in v2.0.0.100. NOT a GLES shader — Linux is
Filament on Vulkan; the formula is the contract.

## 10. Verification + pending

Verified this cycle: the radar parity harness compiles
clean (`g++ -std=c++17 -Wall -Wextra`, zero warnings) and
runs 125/125 `[ok]` — the slash-parser vectors are the
trunk's own WorldChatBarTest values plus the hop://,
bare-region, `/teleport` alias, case-insensitivity,
`/home <extra>` and bare-`/<n>` traps; the map/radar
vectors are the trunk's MapRadarLogoAccessibilityTest
values; the wire constants are the SocialTest full ids
(Low 300/305/320/321/324/267 → `0xFFFF012C/0131/0140/
0141/0144/010B`); the Auto-Pilot vectors are hand-computed
from `stepAutoPilot`; the aurora vectors are hand-computed
from the GLSL helper (including the non-uniform-scale
inverse-transpose case). Full suite: 10,721 checks across
118 harnesses, zero drift vs the cycle-183 baseline (see
`docs/VERIFICATION.md`).

PENDING (honest, not faked): Qt 6 build (no Qt 6 on this
VM — the Map screen, radar canvas, Auto-Pilot banner and
Back/Forward buttons are specified here, not built);
base `.so` link (no C ABI export yet — every session verb
fails honestly as `LP_NOT_LINKED`); live legs (wire bytes
on a real circuit, Back/Forward against a live region,
Auto-Pilot walk against the local OpenSim, tile-tap
teleport) wait on the `.so` + the Filament 3D view; the
7c1b7849 delta (cycle 185); the five §6 follow-ups.
