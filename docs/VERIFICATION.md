# Verification record — Linkpoint Linux, mirror cycle 1 (Nov 30, 2026)

All checks below ran on this VM (Linux x86_64). Nothing is claimed
that did not run. Disk: 55 GB free at cycle start (the floor) and at
cycle end — nothing was downloaded, cloned or installed.

## 1. Login harness (C++ / C ABI call shape) — VERIFIED

Command (from the repo root):

```
g++ -std=c++17 -Iinclude tools/login_harness.cpp \
    tools/linkpoint_base_stub.cpp -o build/login_harness
./build/login_harness
```

Output:

```
lp_base_version: 0.1.0-stub
login failed (expected against the stub): code=base_not_linked error=linkpoint-base shared library not linked (stub)
```

Exit 0. This proves the header, the `LpLoginRequest` construction
(grid / username / password / start / device id / platform "Linux")
and the `lp_login` / `lp_logout` call shape compile, link and run.
It proves nothing about a real login — the stub never touches the
network, by design. The same harness binary shape performs the real
login once the base exports the ABI (see `docs/C-ABI-CONTRACT.md`).

CMake configure also ran clean (`cmake -S . -B build-cmake`):
the Qt app target is skipped with the honest message "Qt 6 not found
(Qt proof pending)" and the `login_harness` target is configured.

## 2. Base login hashing on linuxX64 (kotlinc-native) — VERIFIED

The base's own `Digests` implementation — the exact pure-Kotlin
MD5/SHA-256 the login password hash (`"$1$"` + MD5 hex) and the
`mac` / `id0` / `viewer_digest` fields use — compiled for linuxX64
with the local kotlinc-native 2.4.21 and ran green against the
published known-answer vectors copied from linkpoint-base
`DigestsTest` (RFC 1321 MD5 suite incl. the million-`a` case, FIPS
180-4 SHA-256 examples). Source: `tools/LoginLogicCheck.kt`.

Command:

```
kotlinc-native -produce program -target linux_x64 -o login_logic_check \
    tools/LoginLogicCheck.kt \
    <base-seed>/src/commonMain/kotlin/app/linkpoint/core/digest/Digests.kt
./login_logic_check.kexe
```

Result: 12/12 PASS, `ALL CHECKS PASSED`, including the login-hash
shape check `"$1$" + md5Hex("password")`, whose MD5 half was
independently cross-checked with system `md5sum`:
`5f4dcc3b5aa765d61d8327deb882cf99`.

Scope note: this verifies the hashing, not `LoginClient` itself.
`Login.kt` cannot compile standalone here — it needs the
kotlinx-datetime and kotlinx-coroutines klibs, which are not cached
on this VM and cannot be downloaded at the disk floor. The full
`LoginClient.login` path (XML-RPC against the local OpenSim) is
therefore verified only once the base linuxX64 library build exists;
the hashing it depends on is now proven on this target.

## 3. Local OpenSim reachability — grid answers

`curl http://127.0.0.1:9000/` returns HTTP 404. That is the expected
answer from a grid server on `/` (not a web page): something is
listening on the login port. No login was attempted — there is no
real `.so` to log in with yet.

## 4. Not verified (pending, labelled in code and docs)

- **Qt 6 build** of `src/main.cpp`, `LoginDialog.cpp`,
  `SessionController.cpp`: no Qt 6 on this VM; install from the
  distro on a dev machine. No Qt compile has been run.
- **Base `.so` link**: linkpoint-base exports no C ABI yet.
- **Live login** against the local OpenSim: waits on the `.so` link.
- **Filament / 3D view**: next milestone, not this cycle.

---

# Verification record — mirror cycle 2, U-58 ANIMESH (Nov 30, 2026)

Mirror target: U-58 Animesh (design §14), landed in linkpoint-base
main `2fe32317` (local `9942442`, tree `6799cbda`). The Linux chunk
is the Animesh C ABI contract + parameters doc + harness — a
documented target contract, NOT a live animesh. Disk: 55 GB free at
cycle start (the floor) and at cycle end — nothing was downloaded,
cloned or installed.

## 1. Animesh harness (C++ / C ABI call shape) — VERIFIED

Command (from the repo root):

```
g++ -std=c++17 -Wall -Wextra -Iinclude -o /tmp/animesh_harness \
    tools/animesh_harness.cpp tools/linkpoint_base_stub.cpp
/tmp/animesh_harness
```

Output:

```
lp_base_version: 0.1.0-stub
lp_animesh_get_settings: rc=1 allow_left_click=0 max_legal_offset=3.00 max_legal_size=64.00 debug=0
lp_animesh_set_settings (viewer defaults): rc=1
lp_animesh_is_animesh(00000000-0000-0000-0000-000000000000): -1 (expect -1 vs stub)
lp_animesh_request_rig(12345): 0 (expect 0 vs stub)
lp_animesh_pose_count(00000000-0000-0000-0000-000000000000): -1 (expect -1 vs stub)
lp_animesh_pose_joint(00000000-0000-0000-0000-000000000000, 0): rc=1 name='' (expect non-zero vs stub)
lp_animesh_bounds(00000000-0000-0000-0000-000000000000): rc=-1 (expect -1 vs stub)
lp_animesh_control_cost(00000000-0000-0000-0000-000000000000): -1 (expect -1 vs stub)
lp_animesh_complexity_for(00000000-0000-0000-0000-000000000000): -1 (expect -1 vs stub)
animesh surface: base_not_linked (stub) — header/request shape proven, no live link claimed
```

Exit 0, no warnings under `-Wall -Wextra`. This proves the
Animesh declarations in `include/linkpoint_base.h` (settings
get/set, `is_animesh`, `request_rig`, pose count/joint, bounds,
control cost, complexity-for) compile, link and run, and that the
stub fails each one honestly. It proves nothing about a real
animesh — the stub never touches the network or the scene.

The login harness was also re-run after the stub extension and
still reports `base_not_linked` as expected — the cycle-1 surface
is unbroken. The login screen's start-location control
(Last/Home/custom) is untouched by this cycle.

## 2. Base surface read (read-only, no base-seed change)

Grounded in the base landing record (`base-seed`
`docs/WORK-QUEUE.md` U-58 entry) and the base sources:
`core/scene/Animesh.kt` (settings defaults, store, detection rule),
`ViewerSession.kt` (`setAnimeshSettings`, `animeshPose`,
`animeshBounds`, `requestAnimeshRig`, `complexityFor`,
`controlAvatarComplexityFor`, `renderDecisionInputs`),
`render/AvatarComplexityGatherer.kt` (`controlAvatarCost`).
Deliberately NOT declared: an ObjectAnimation feed call — the feed
is base-internal (`ViewerSession.onMessage`); the shell's
observable end is `lp_animesh_pose_*`. The header says so.

## 3. Local OpenSim reachability — grid answers

`curl http://127.0.0.1:9000/` returns HTTP 404 (grid listening).
No animesh traffic was attempted — there is no real `.so` and the
grid sends no `0x70` (the base's own live leg records the same
negative).

## 4. Not verified (pending, labelled in code and docs)

- **Qt 6 build** (incl. the Preferences → Graphics → Animesh page
  specified in `docs/ANIMESH-PARAMETERS.md`): no Qt 6 on this VM.
- **Base `.so` link**: the base exports no C ABI yet (U-59 is in
  flight in base-seed; this cycle did not touch it).
- **Live animesh** (detection, pose, bounds, 2770 control-cost
  golden): waits on the `.so` link + scripted animesh traffic.
- **Filament / 3D view** (control-avatar draw, bounds culling):
  next milestone, specified in `docs/ANIMESH-PARAMETERS.md`, not
  built this cycle.

---

# Verification record — mirror cycle 4, U-59 Lua scripting / automation (Nov 30, 2026)

## 1. Macro harness (C++ / C ABI call shape) — VERIFIED

Command (from the repo root; binaries built in /tmp, removed after the run):

```
g++ -std=c++17 -Wall -Wextra -Iinclude tools/macro_harness.cpp \
    tools/linkpoint_base_stub.cpp -o /tmp/macro_harness
/tmp/macro_harness
```

All 25 stub checks passed, exit 0. Every `lp_macro_*` call fails
honestly vs the stub (rc 1 / FAILED outcome / -1 counts): settings
get/set (viewer defaults echoed — `automation.macro`, `/lua`, LSL
OFF, `/lua`, 1000 steps — and NOT the caller's changed values after
a set), run text (say + print, CONSOLE), run command (`/lua say`,
CHAT_LINE), on-chat callback registration, LSL-sourced run (refused
shape, channel OFF), callback count (-1) / clear (rc 1), LSL
accepted (-1), step budget (-1), enforcement state (-1; 0 =
AllowAll once linked). This proves the header, the
`LpMacroSettings` / `LpMacroRunResult` shapes and the link all
work. It proves nothing about a real macro — the stub never runs
one, by design.

## 2. Base surface read (read-only, no base-seed change)

Grounded in the base landing record (`base-seed`
`docs/WORK-QUEUE.md` :2046, U-59 entry) and the base sources:
`core/macro/MacroDsl.kt` (MacroSource trust split, MacroCommand
catalogue, `on chat` / `on im` with optional `from` filter, all
errors with line numbers), `core/macro/MacroEngine.kt`
(MacroSettings `# linkpoint-macro-settings v1`, fail-safe parse,
enforcement gate, 1000-step budget, unsafe-source restriction),
`core/ViewerSession.kt` (`macros`, `macroSettings` flow,
`runMacro` / `runMacroCommand`, addChat callback hook,
`macros.clear()` on connect). Deliberately NOT declared: no Lua
interpreter symbol (D59.1 — DSL, not Lua), no D-Bus transport
symbol (no transport exists), no variable / conditional / loop
symbols (v1 grammar has none), no teleport / region callback
symbol (chat + IM only in v1), no enforcement-setter symbol
(base-side U-42 hook; the shell only reads the state).

Note: the brief pinned local base-seed at `e33eb54`; the checkout
has since moved to `d28393d` (the U-59 landing-record commit on
top). Read-only reference only — nothing in base-seed was
modified, and the U-59 surface quoted here is identical in both.

## 3. Prior harnesses re-run after the stub extension — VERIFIED

login, animesh and E-1 harnesses recompiled against the extended
stub and re-run: login still reports `base_not_linked`, animesh
still reports `base_not_linked` (control cost / complexity-for
-1), E-1 still reports `base_not_linked` (all stub checks
passed). The cycle-1/2/3 surfaces are unbroken. The login
screen's start-location control (Last/Home/custom), the animesh
contract and the E-1 contract are untouched by this cycle.

## 4. Local OpenSim reachability — grid answers

`curl http://127.0.0.1:9000/` returns HTTP 404 (grid listening).
The grid was DOWN at cycle start and was restored once via
`opensim-instance/ensure-running.sh` (the same step cycles 2–3
took). No macro traffic was attempted — there is no real `.so`
and the base's own live leg already proved the core side of the
say / print / on-chat-callback / LSL-refusal legs.

## 5. Not verified (pending, labelled in code and docs)

- **Qt 6 build** (the `/lua` console panel, Preferences →
  Automation page, chat-bar `/lua` intercept specified in
  `docs/U59-MACRO-PARAMETERS.md`): no Qt 6 on this VM.
- **Base `.so` link**: the base exports no C ABI yet (U-60 is
  landing in base-seed right now; this cycle did not touch it).
- **Live macro leg** (say macro on the live circuit, print macro
  with its log, on-chat callback answering scripted inbound
  chat, LSL line refused while OFF / accepted after opt-in):
  waits on the `.so` link + a live session vs the local OpenSim.
- **Filament / 3D view**: untouched this cycle.

---

# Verification record — mirror cycle 5, E-3 punctual lights (Nov 30, 2026)

Target: E-3 punctual (local) lights (design §6), landed in
Kaleaon/Linkpoint-Android main `e6774594` (sessions 228/229/230):
decode + nearby selection. No Filament light entities yet on
Android either.

## 1. E-3 harness (C++ / C ABI call shape) — VERIFIED

Command (from the repo root):

```
g++ -std=c++17 -Wall -Wextra -Iinclude -o /tmp/e3_light_harness \
    tools/e3_light_harness.cpp tools/linkpoint_base_stub.cpp
/tmp/e3_light_harness
```

Result: compiles clean (no warnings) and runs, all 15 stub
checks pass, exit 0. Every call fails honestly vs the stub
(`base_not_linked`, rc 1 / -1): light decode fills the
`LLLightParams` constructor defaults (white, intensity 1,
radius 10, falloff 0.75, cutoff 0); image decode fills the
`LLLightImageParams` constructor defaults (zero UUID, fov
pi/2, focus 0, ambiance 0); malformed payloads (<16 / <28
bytes) are rejected; `is_light` / `is_spotlight` return -1;
nearby selection (non-deferred, deferred, and
local_light_count 0) writes no lights, out_count 0. This
proves the header, the `LpLightParams` /
`LpLightImageParams` / `LpLightCandidate` / `LpNearbyLight`
shapes and the `lp_light_*` / `lp_nearby_lights_select` call
shapes compile, link and run. It proves nothing about a real
decode or selection — the stub never sees a real payload.

The harness pins the real-`.so` rules in its comments so the
live leg can check them: wire scalars clamped on receipt
(radius 25 -> 20), the intensity < 0.001 gate, selected ->
distance 0, the moving radius*0.25 surface-distance bonus,
the 6-cap non-deferred-only, radius-0 lights NOT excluded.

## 2. Prior harnesses re-run — VERIFIED, unbroken

After the stub extension, the login, animesh, E-1 and macro
harnesses were recompiled against the extended stub and
re-run: login still reports `base_not_linked`, animesh still
reports `base_not_linked` (control cost / complexity-for
-1), E-1 still reports `base_not_linked` (all stub checks
passed), macro still reports `base_not_linked` (all stub
checks passed). The cycle-1/2/3/4 surfaces are unbroken. The
login screen's start-location control (Last/Home/custom), the
animesh contract, the E-1 contract and the U-59 macro
contract are untouched by this cycle.

## 3. Local OpenSim reachability — grid answers

`curl http://127.0.0.1:9000/` returns HTTP 404 (grid
listening). The grid was UP at cycle start this time — no
restore was needed. No E-3 traffic was attempted — there is
no real `.so`, and OpenSim sends no PARAMS_LIGHT in normal
traffic anyway; the live leg needs scripted ObjectUpdate
traffic carrying 0x20/0x40 ExtraParams, which waits on the
`.so` link + the Filament 3D view.

## 4. Not verified (pending, labelled in code and docs)

- **Qt 6 build** (any future light UI): no Qt 6 on this VM.
- **Base `.so` link**: the base exports no C ABI yet (U-60 is
  landing in base-seed right now; this cycle did not touch
  it — base-seed is read-only reference only).
- **Live E-3 leg** (clamp + gate + priority + moving bonus +
  6-cap rules against scripted traffic; spot vs point):
  waits on the `.so` link + a live session vs the local
  OpenSim.
- **Fade hysteresis** (LIGHT_FADE_TIME, already-nearby
  preference): needs frame state — the next E-3 chunk, not a
  symbol in this contract.
- **Filament / 3D view**: light entities, spot projection,
  fullscreen multi-light batching, spot shadow maps are
  specified in `docs/E3-PUNCTUAL-LIGHTS-PARAMETERS.md`, not
  built.

# Verification record — mirror cycle 6, VOICE GATE (Nov 30, 2026)

## 1. Voice-gate harness (C++ / C ABI call shape) — VERIFIED

`tools/voice_gate_harness.cpp` + the stub extension compiled clean
under `g++ -std=c++17 -Wall -Wextra` and ran: all 14 stub checks
pass. Every `lp_voice_availability_from_features` vector returns
`LP_VOICE_UNKNOWN` against the stub (no data — the base is not
linked), never a caller value, and no vector ever returns
`LP_VOICE_UNAVAILABLE`. Vectors pinned: present=0/type NULL and
present=0/"webrtc" (absent features dominate → Unknown);
present=1 with "webrtc", "vivox", "", NULL and "p2p" (the real
`.so` must return WebRtc for all five — the Pailistia vector is
the "" / NULL rows). This proves the header, the
`LpVoiceAvailability` enum and the call shape compile, link and
run. It proves nothing about a real gate — the stub never sees a
real features map.

The harness pins the real-`.so` rules in its comments so the live
leg can check them: any non-null features map → WebRtc (explicit
"webrtc", legacy "vivox", empty/absent type, P2P mismatch alike);
null map → Unknown; the gate NEVER returns Unavailable (that is
for callers that force voice off / parcel-level refusals, produced
by the caller, not the features gate).

## 2. Base surface read (read-only, no base-seed change)

The contract is written from the 5569886f diff
(`VoiceAvailability.fromFeatures`, test
`theGateDefaultsToWebRtcLikeTheViewer`), NOT from the local
base-seed clone — the local clone is STALE and still has the OLD
strict gate in `VoiceTypes.kt`. base-seed was NOT touched (U-60
landing in flight there; flag-blocked), and no WORK-QUEUE claim
was made — the gate is already in base remote main.

CRITICAL, not attempted: commit 5569886f also deleted the entire
U-59 macro deliverable from base remote main (stale-tree push
accident; `core/macro/` 404s on remote main). The F341.6 repair
is the main session's job, NOT this cycle's — no snapshot of base
main for U-59 was taken, no repair was attempted, base-seed was
not touched at all.

## 3. Prior harnesses re-run after the stub extension — VERIFIED, unbroken

After the stub extension, the login, animesh, E-1, macro and E-3
harnesses were recompiled against the extended stub and re-run:
login still reports `base_not_linked`, animesh still reports
`base_not_linked` (control cost / complexity-for -1), E-1 still
reports `base_not_linked` (all stub checks passed), macro still
reports `base_not_linked` (all stub checks passed), E-3 still
reports `base_not_linked` (all stub checks passed). The cycle-1/
2/3/4/5 surfaces are unbroken. The login screen's start-location
control (Last/Home/custom), the animesh contract, the E-1
contract, the U-59 macro contract and the E-3 contract are
untouched by this cycle.

## 4. Local OpenSim reachability — grid answers

`curl http://127.0.0.1:9000/` returns HTTP 404 (grid listening).
The grid was UP at cycle start — no restore was needed. No voice
leg was attempted — there is no real `.so`, and the gate needs a
features fetch against a live session; the live leg (the seven
vectors + the Pailistia case) waits on the `.so` link.

## 5. Not verified (pending, labelled in code and docs)

- **Qt 6 build** (Preferences voice checkbox + status-strip
  voice indicator): no Qt 6 on this VM.
- **Base `.so` link**: the base exports no C ABI yet (U-60 is
  landing in base-seed right now; this cycle did not touch it —
  base-seed is read-only reference only, and STALE on the gate).
- **Live voice-gate leg** (the seven vectors + the Pailistia
  case vs the local OpenSim): waits on the `.so` link + a live
  session.
- **Voice engine** (WebRTC over caps signalling, audio devices,
  call UI): a later chunk — the gate is its precondition, not
  its implementation. No engine/audio symbol exists in this
  contract, deliberately.

# Verification record — mirror cycle 7, U-60 TEXT-ONLY CLIENT MODE (Nov 30, 2026)

## 1. U-60 text-mode harness (C++ / C ABI call shape) — VERIFIED

`tools/u60_text_mode_harness.cpp` + the stub extension compiled clean
under `g++ -std=c++17 -Wall -Wextra` and ran: all 29 stub checks
pass. Every call fails honestly vs the stub: get_settings rc=1
with the viewer default echoed (no_asset_fetch=0), set_settings
rc=1 and the stub stores nothing (a second get still echoes the
default), gate state -1 (unknown — never 0/1), touch/grab/move/
release rc=1, landmarks_folder_id rc=1, create_landmark -1,
landmarks_count -1, landmark_at rc=1, teleport rc=1,
start/stop/stop-all rc=1, play_gesture/play_gesture_asset -1.
The format facts are pinned at runtime: gesture v2, step types
0/1/2/3/4, wait cap 30_000 ms / poll 100 ms, ObjectGrab 117 /
GrabUpdate 118 / DeGrab 119, TeleportLandmarkRequest 65 /
CreateInventoryItem 305 / AgentAnimation High 5, AT/IT_LANDMARK
3, gesture asset type 21. This proves the header, the
LpTextModeSettings / LpGrabSurface / LpLandmark structs and the
call shapes compile, link and run. It proves nothing about real
verbs — the stub never sends a packet.

The harness pins the real-`.so` rules in its comments so the live
leg can check them: settings round-trip + corrupt-file fail-safe
to false; gate on = no fetcher request at all (no cache entry)
while ObjectUpdate -> SceneStore -> nearby keeps flowing (D60.4);
touch = 117 + 119, 50 ms apart, one zeroed surface entry; move
takes the FULL id; create sends 305 with Type/InvType 3 and a
zero transaction id, the item id sim-assigned; stop-all is a
pulse, not an AO disable; gesture play refuses before any
request with the gate on; the for-animation wait caps at 30 s.

## 2. Base surface read (read-only, no base-seed change)

The contract is written from the local base-seed clone at
608cccb (the U-60 record commit; remote main f6c88047 +
b061ecda per the cycle brief) — verified field-for-field by
direct read: TextModeSettings.kt (one field, v1 file format,
fail-safe parse), Gesture.kt (v2 strict parse, step types),
GestureFetcher.kt + GesturePlayer.kt (ViewerAsset-cap fetch,
30_000 ms cap, 100 ms poll), Messages.kt (objectGrab 117 /
objectGrabUpdate 118 / objectDeGrab 119, GrabSurfaceInfo.ZERO,
teleportLandmark 65, createInventoryItem 305, agentAnimation
High 5), ViewerSession.kt (updateTextModeSettings :2079,
_textModeSettings :521, touchObject :2123, grabObject :2139,
moveGrabbedObject :2150, releaseGrab :2159, landmarksFolderId
:2165, createLandmark :2179, landmarks() :2194,
teleportToLandmark :2200, startAnimation :2211, stopAnimation
:2218, stopAllAnimations :2232, playGesture :2248,
playGestureAsset :2267, gestureFetcher :382), and the D60.4
gates (Animation/Material/Mesh/Gesture fetchers :371-383,
AssetFetcher + SoundFetcher `enabled` early-returns). The U-59
macro code the voice-gate commit had dropped is restored in
this base tree (the F341.6 repair landed with U-60).
base-seed was NOT touched, and no WORK-QUEUE claim was made —
U-60 is already in base remote main.

## 3. Prior harnesses re-run after the stub extension — VERIFIED, unbroken

After the stub extension, all six prior harnesses were
recompiled against the extended stub and re-run: login still
reports `base_not_linked`, animesh still reports
`base_not_linked`, E-1 still reports `base_not_linked` (all
stub checks passed), macro still reports `base_not_linked`
(all stub checks passed), voice-gate still reports
`base_not_linked` (all stub checks passed), E-3 still reports
`base_not_linked` (all stub checks passed). The cycle-1/2/3/4/
5/6 surfaces are unbroken. The login screen's start-location
control (Last/Home/custom), the animesh contract, the E-1
contract, the U-59 macro contract, the E-3 contract and the
voice-gate contract are untouched by this cycle.

## 4. Local OpenSim reachability — grid answers

`curl http://127.0.0.1:9000/` returns HTTP 404 (grid listening).
The grid was UP at cycle start — no restore was needed. No live
U-60 leg was attempted — there is no real `.so`, and the verbs
need a live session; the live leg (settings round-trip, gate-on
fetcher silence with nearby flowing, touch/grab/move/release,
landmark create/list/teleport, animation toggles, gesture play
with the gate on and off, 30 s wait cap) waits on the `.so` link.

## 5. Not verified (pending, labelled in code and docs)

- **Qt 6 build** (the text-mode tab UI, World/File menus,
  no-asset-fetch toggle, status-strip indicator): no Qt 6 on
  this VM.
- **Base `.so` link**: the base exports no C ABI yet (no
  @CName exports, no `.so`) — the header is a documented
  target contract the base-side export must satisfy.
- **Live U-60 leg** (see §4): waits on the `.so` link + a live
  session vs the local OpenSim.
- **The two named shells** (native SwiftUI text shell,
  Kotlin/JVM CLI shell): shell-side follow-up in their own
  repos, not this one. No gesture-parse, TTS/STT, tab/menu, or
  renderer symbol exists in this contract, deliberately.
- **Disk**: 54 GB free at cycle close — BELOW the 55 GB floor.
  Nothing was downloaded this cycle; source-only work, /tmp
  harness binaries removed.

---

# Mirror cycle 8 — GPU texture memory eviction (Nov 30, 2026)

## 1. Eviction harness (C++ / C ABI call shape) — VERIFIED

Command (from the repo root):

```
g++ -std=c++17 -Wall -Wextra -Iinclude tools/eviction_harness.cpp \
    tools/linkpoint_base_stub.cpp -o /tmp/ev8/eviction_harness
/tmp/ev8/eviction_harness
```

Output (abridged — all 30 checks `ok`, exit 0, no compiler warnings):

```
lp_base_version: 0.1.0-stub
LP_TEXTURE_EVICTION_DEFAULT_BUDGET_BYTES: 268435456
  [ok] default budget is 256 MiB (trunk, not a viewer value)
  [ok] viewer min budget floor is 768 MB
  [ok] max uploads per frame is 2 (GpuTextures gate)
gpu_bytes{64,16,4}: -1 (expect -1 vs stub; real .so: 84)
  [ok] gpu_bytes{64,16,4} is -1 vs stub
  [ok] gpu_bytes NULL sizes is -1
  [ok] gpu_bytes negative count is -1
budget_for(0,0): -1 (real .so: 1024)
  [ok] budget_for(0,0) is -1 vs stub
  [ok] budget_for(4096,0) is -1 vs stub
  [ok] budget_for(4096,2048) is -1 vs stub
  [ok] budget_for(-1,0) is -1
target_for(2048): -1 (real .so: 1536)
  [ok] target_for(2048) is -1 vs stub
  [ok] target_for(1024) is -1 vs stub
  [ok] target_for(0) is -1
select_victims(under budget evicts nothing): rc=1 out_count=0 (real .so: none)
select_victims(exactly at budget evicts nothing): rc=1 out_count=0 (real .so: none)
select_victims(evicts oldest first until under budget): rc=1 out_count=0 (real .so: [1])
select_victims(evicts several oldest in order): rc=1 out_count=0 (real .so: [1,2])
select_victims(never evicts used this frame): rc=1 out_count=0 (real .so: [3])
select_victims(all used this frame means nothing can be evicted): rc=1 out_count=0 (real .so: none)
select_victims(oversize incoming still admitted after evicting all): rc=1 out_count=0 (real .so: [1,2])
select_victims(equal lastUsedFrame keeps insertion order): rc=1 out_count=0 (real .so: [1,2])
select_victims(empty): rc=1 out_count=0 (real .so: rc 0, 0)
begin_frame: -1 (real .so: 1)
evict_for_upload(1 MiB): -1 (real .so: 0)
texture_count: -1 (real .so: 0)
texture_bytes_used: -1 (real .so: 0)
Eviction surface: base_not_linked (stub) — header/struct/call shapes proven, no live eviction claimed
eviction_harness: all stub checks passed
```

Exit 0. This proves the header, the `LpTextureEntry` struct
(256 MiB default, viewer budget/target formula helpers, pure
`select_victims` policy, store frame tick / upload accounting /
evict-on-upload / diagnostics) and the call shapes compile, link
and run. It proves nothing about a real eviction — the stub
never holds a texture, by design. The same harness binary shape
exercises the real policy once the base exports the ABI (each
check states the real `.so` expectation, taken from the Android
`TextureEvictionTest` 12/12).

## 2. Base surface read (read-only, no base-seed change)

The Android surface was verified field-for-field by direct read
of the local Android tree (local `1186656`, remote main
`158606e0`): `core/.../image/TextureEviction.kt`
(`DEFAULT_BUDGET_BYTES` 256 MiB, `selectVictims` oldest-first
never-used-this-frame, `gpuBytes` exact mip-chain sum),
`app/.../world/GpuTextures.kt` (frame counter, lastUsed/bytes
accounting, `evictFor` on upload, `textureCount` /
`textureBytesUsed`, 2 uploads per frame), and
`TextureEvictionTest` (12/12 — all vectors reproduced in the
harness). Design §6 treatment cross-checked against
`NEW-VERSION-DESIGN.md` and the s231 capture note
(`gpu-texture-eviction-s231.md`). The base-seed was NOT touched
(U-61 in flight there; flag-blocked) and no WORK-QUEUE claim was
made — eviction lives in the Android trunk, not base commonMain.

## 3. Prior harnesses re-run after the stub extension — VERIFIED, unbroken

After the stub extension, all seven prior harnesses were
recompiled against the extended stub and re-run: login still
reports `base_not_linked`, animesh still reports
`base_not_linked`, E-1 still reports `base_not_linked` (all
stub checks passed), macro still reports `base_not_linked`
(all stub checks passed), voice-gate still reports
`base_not_linked` (all stub checks passed), E-3 still reports
`base_not_linked` (all stub checks passed), U-60 still reports
`base_not_linked` (all stub checks passed). Zero compile
warnings on any harness. The cycle-1/2/3/4/5/6/7 surfaces are
unbroken. The login screen's start-location control
(Last/Home/custom), the animesh contract, the E-1 contract, the
U-59 macro contract, the E-3 contract, the voice-gate contract
and the U-60 contract are untouched by this cycle.

## 4. Local OpenSim reachability — grid answers

`curl http://127.0.0.1:9000/` returns HTTP 404 (grid listening).
The grid was UP at cycle start — no restore was needed. No live
eviction leg was attempted — there is no real `.so`, and
eviction needs a live session plus the Filament 3D view; the
live leg (scripted texture flood vs the local OpenSim,
status-bar diagnostics, 2-uploads-per-frame gate) waits on the
`.so` link.

## 5. Not verified (pending, labelled in code and docs)

- **Qt 6 build** (the Filament texture store, status-bar
  diagnostics, Graphics → Textures page): no Qt 6 on this VM.
- **Base `.so` link**: the base exports no C ABI yet (no
  @CName exports, no `.so`) — the header is a documented
  target contract the base-side export must satisfy.
- **Live eviction leg** (see §4): waits on the `.so` link + a
  live session vs the local OpenSim + the Filament 3D view.
- **LOD policy** (selectMeshLod resolver + MeshFetcher wiring):
  the next chunk, not this one. No LOD symbol exists in this
  contract, deliberately.
- **Disk**: 54 GB free at cycle close — BELOW the 55 GB floor.
  Nothing was downloaded this cycle; source-only work, /tmp
  harness binaries removed.

---

# Mirror cycle 9 — U-61 camera presets + LEAP-style camera API (Nov 30, 2026)

## 1. Camera harness (C++ / C ABI call shape) — VERIFIED

Command (from the repo root):

```
g++ -std=c++17 -Wall -Wextra -Iinclude tools/camera_harness.cpp \
    tools/linkpoint_base_stub.cpp -o /tmp/cam9/camera_harness
/tmp/cam9/camera_harness
```

Output (abridged — all 70 checks `ok`, exit 0, no compiler warnings):

```
lp_base_version: 0.1.0-stub
  [ok] six built-in presets in BUILT_INS order
  [ok] default zoom fraction is the preset-file value, not 0.9
  [ok] default active preset is "Rear View" (not "Default")
builtin_preset(0): rc=0 name="Front View" cam=(2.2,0,0) focus=(0,0,0) fov=1.04719758 scale=1 zoom=0.90322577953339
builtin_preset(1): rc=0 name="Rear View" cam=(-3,0,0.75) focus=(1,0,1) fov=1.04719758 scale=1 zoom=0.90322577953339
builtin_preset(2): rc=0 name="Side View" cam=(-1,0.69999999,0.5) focus=(1.5,0.69999999,1) fov=1.04719758 scale=1 zoom=0.90322577953339
builtin_preset(3): rc=0 name="Over the Shoulder — Left" cam=(-2,0.40000001,-0.2) focus=(0.89999998,0.69999999,0.2) fov=1.04719758 scale=1.5 zoom=0.90322577953339
builtin_preset(4): rc=0 name="Over the Shoulder — Centre" cam=(-2,0,-0.2) focus=(0.89999998,0,0.2) fov=1.04719758 scale=1.5 zoom=0.90322577953339
builtin_preset(5): rc=0 name="Over the Shoulder — Right" cam=(-2,-0.40000001,-0.2) focus=(0.89999998,-0.69999999,0.2) fov=1.04719758 scale=1.5 zoom=0.90322577953339
  [ok] builtin_preset(-1) fails honestly
  [ok] builtin_preset(6) fails honestly
  [ok] builtin_preset(NULL out) fails honestly
preset_resolve(Rear, origin, identity): rc=1 (expect 1 vs stub; real .so: 0, pos (-1.70967734, 0, 1.67741933), focus (1, 0, 1))
camera_get_settings: rc=1 active="Rear View" customs=0 (expect rc 1 vs stub; stub echoes the Rear View defaults; real .so: 0)
camera_apply_preset("Rear View"): rc=-1 (expect -1 vs stub; real .so: 1)
camera_save_preset("My Overlook"): rc=-1 (expect -1 vs stub; real .so: 1)
camera_delete_preset("My Overlook"): rc=-1 (expect -1 vs stub; real .so: 1)
camera_reset_presets: rc=1 (expect 1 vs stub; real .so: 0)
camera_get_state: rc=1 (expect 1 vs stub; real .so: 0, default Rear View state at the origin)
camera_update_state: rc=1 (expect 1 vs stub; real .so: 0)
camera_get_camera: rc=1 (expect 1 vs stub; real .so: 0, position (-1.70967734, 0, 1.67741933), fov 1.047197551, focus_position (1, 0, 1))
camera_dispatch_leap(LLAgent, getCamera): rc=-1 (expect -1 vs stub; real .so: 1 with the reply)
camera surface: base_not_linked (stub) — header/struct/call shapes proven, six preset values pinned, no live camera claimed
camera_harness: all stub checks passed
```

The six preset values pass against the stub by design (they are
pinned contract constants, not base data); every session call
fails honestly as `base_not_linked`. Base surface pinned
field-for-field against linkpoint-base remote main `fe95aaba`
via the GitHub API + raw reads (Camera.kt, LeapCamera.kt,
ViewerSession.kt :2097-2210, ViewerMode.kt) — the local
base-seed clone is stale at the a117d74 claim and was not used
as the pin source.

## 2. Prior harnesses re-run after the stub change — VERIFIED

All eight prior harnesses recompiled with zero warnings and
re-ran, exit 0, still `base_not_linked` as expected: login,
animesh, E-1 light, macro, voice gate, E-3 light, U-60 text
mode, eviction. (The macro harness output contains the word
"FAILED" seven times — those are the expected
`MacroOutcome.FAILED` enum values the stub reports, each on an
`[ok]` line, not failed checks.)

## 3. Grid check — VERIFIED

Local OpenSim answers on `http://127.0.0.1:9000/` (HTTP 404 on
`/` = grid listening; grid was UP at cycle start, no restore
needed).

## 4. Live leg (not claimed)

The live leg (presets resolved at the live region position,
LEAP getCamera read-back, custom save/apply/delete/reset vs
the local OpenSim) replays the base's own live leg through
`lp_camera_*` and waits on the `.so` link + the Filament 3D
view; the camera floater + FoV slider are shell-side
follow-up. No live camera is claimed.

## 5. Not verified (pending, labelled in code and docs)

- **Qt 6 build** (preset picker, custom preset CRUD, camera
  floater, FoV slider): no Qt 6 on this VM.
- **Base `.so` link**: the base exports no C ABI yet (no
  @CName exports, no `.so`) — the header is a documented
  target contract the base-side export must satisfy.
- **Live U-61 leg** (see §4): waits on the `.so` link + a live
  session vs the local OpenSim + the Filament 3D view.
- **Disk**: 54 GB free at cycle close — BELOW the 55 GB floor.
  Nothing was downloaded this cycle; source-only work, /tmp
  harness binaries removed.

# Mirror cycle 11 — U-61 CAMERA FLOATER + FoV SLIDER (Nov 30, 2026)

## 1. Camera floater harness (C++ / C ABI call shape) — VERIFIED

Command (from the repo root):

```
g++ -std=c++17 -Wall -Wextra -Iinclude tools/camera_floater_harness.cpp \
    tools/linkpoint_base_stub.cpp -o /tmp/camera_floater_harness
/tmp/camera_floater_harness
```

Output (36 [ok] checks, exit 0, zero warnings): floater state
echoes the pinned Rear View defaults (selected == draft, dirty
0, active "Rear View"); select/set_draft_zoom/set_draft_fov/
set_draft_preset/commit/discard all fail honestly vs the stub
(rc 1 / -1); the re-read draft never moved off the file values
(zoom 0.90322577953338623, FoV 1.047197551); the pose JSON
returns the DEFINED EMPTY FORM (all nulls) with rc 1; the mode
getter echoes ThirdPerson with rc 1; the LEAP getCamera display
reads twice and agrees (read-only). This proves the header, the
`LpCameraFloaterState` struct and the call shapes compile, link
and run. It proves nothing about a live floater — the stub never
touches the network or the file, by design. The same harness
binary shape drives the real floater once the base exports the
ABI (see `docs/U61-CAMERA-FLOATER-PARAMETERS.md`).

Base surface re-pinned this cycle field-for-field against
linkpoint-base remote fe95aaba (tree
9e63fb91bc44c2cdea6028736a50b384e312eff0) via the GitHub API +
contents reads of `src/commonMain/kotlin/app/linkpoint/core/
scene/Camera.kt` (379 lines: DEFAULT_FOV_RADIANS 1.047197551f,
DEFAULT_ZOOM_FRACTION 0.90322577953338623f, DEFAULT_ACTIVE_NAME
"Rear View", all six BUILT_INS values identical to the cycle-9
contract), `LeapCamera.kt` (API_NAME "LLAgent", OP_GET_CAMERA
"getCamera") and `ViewerSession.kt` camera verbs (:2111–2205,
same lines as cycle 9) — NOT from the stale local base-seed
clone. (Note: the Windows session-160 spec cites Camera.kt as
347 lines; the remote file at fe95aaba is 379 lines — KDoc
growth, values identical.)

## 2. Prior harnesses re-run after the stub change — VERIFIED

All nine prior harnesses recompiled with zero warnings and
re-ran, exit 0, still `base_not_linked` as expected: login,
animesh, E-1 light (13 [ok]), macro (22 [ok]), voice gate (14
[ok]), E-3 light (14 [ok]), U-60 text mode (29 [ok]), eviction
(28 [ok]), camera (73 [ok]). (The macro harness output
contains the word "FAILED" seven times — those are the expected
`MacroOutcome.FAILED` enum values the stub reports, each on an
`[ok]` line, not failed checks.)

## 3. Grid check — VERIFIED

Local OpenSim answers on `http://127.0.0.1:9000/` (HTTP 404 on
`/` = grid listening; grid was UP at cycle start, no restore
needed).

## 4. Live leg (not claimed)

The live leg (draft/commit/discard against a live session, pose
JSON + LEAP read-back vs the local OpenSim, file round-trip in
the real `~/.config/linkpoint/` layout) replays the base's own
live leg through `lp_camera_floater_*` and waits on the `.so`
link + the Filament 3D view. No live floater is claimed.

## 5. Not verified (pending, labelled in code and docs)

- **Qt 6 build** (camera floater window, preset list, sliders):
  no Qt 6 on this VM.
- **Base `.so` link**: the base exports no C ABI yet (no
  @CName exports, no `.so`) — the header is a documented
  target contract the base-side export must satisfy.
- **Live U-61 floater leg** (see §4): waits on the `.so` link +
  a live session vs the local OpenSim + the Filament 3D view.
- **Slider ranges**: OPEN (O-U61-UI-3) — pin from Catznip R13
  or `llfloatercamerapresets.cpp`; never invented.
- **Numbers-only apply call** (`lp_apply_camera_preset_values`,
  D-U61-UI-5 / O-U61-UI-1): the B8.11 claim decides; APPLY
  stays contract-only until then.
- **Disk**: 54 GB free at cycle close — BELOW the 55 GB floor.
  Nothing was downloaded this cycle; source-only work, /tmp
  harness binaries removed.

# Verification record — Linkpoint Linux, mirror cycle 12 (Nov 30, 2026)

Mirror cycle 12. Target: E-3 punctual-light fade hysteresis
(`LIGHT_FADE_TIME` = 0.2 s), the shell-side remainder of E-3.
Source of truth: `~/workspace/linkpoint-apple/Linkpoint/LightFade.swift`
+ `~/workspace/linkpoint-apple/docs/E3-PUNCTUAL-LIGHTS-IOS.md` fade
section (vectors V1–V6) + NEW-VERSION-DESIGN.md §6 E-3 passage.
Pinned from official viewer main: `pipeline.cpp` blob `686638a0`
`calcNearbyLights` `:5565` + `setupHWLights` fade `:5876-5892`,
`pipeline.h` blob `c0513063` `Light` struct `:836-859`,
`lllightconstants.h:32` `LIGHT_FADE_TIME = 0.2f`.

## 1. What landed

- `include/linkpoint_base.h` — fade section: `LpLightFadeEntry`
  (light id + fade seconds + viewer distance) stored inside the
  opaque `LpLightFadeSet` (one per session) + `LpFadedNearbyLight`
  (light id + position + params already multiplied by visibility
  + image/spot flag + distance + visibility);
  `LP_LIGHT_FADE_TIME 0.2f`,
  `LP_LIGHT_FADE_START_OUT -0.0001f`;
  `lp_light_fade_create / destroy / reset / forget / count /
  for / visibility / update / tick / nearby`. UPDATE/FIND/INSERT
  over the `lp_nearby_lights_select` result; TICK advances by
  the frame interval; newcomer-wait rule (~0.4 s swap,
  non-deferred); drop rule (fade <= -0.2). Deliberately NO
  Filament/renderer symbol, NO live-feed symbol (the registry
  is empty until the base E-3 port lands — the base's
  ObjectDecoder still SKIPS the 0x20/0x40 payloads). The
  header's old "fade is NOT modelled here" notes
  (`:662`, `:817`) now point at this section.
- `docs/E3-PUNCTUAL-LIGHTS-PARAMETERS.md` — fade section with
  the model verbatim, the `localLightCount` < 1 deviation, the
  V1–V6 vectors, and the Qt 6 consumption (per-frame tick from
  the render loop, visibility applied to the Filament light
  intensity, status-bar diagnostics).
- `tools/light_fade_harness.cpp` + stub extension + CMake
  target, porting iOS vectors V1–V6.

## 2. The localLightCount < 1 rule this contract implements

CLEAR, not the viewer's stale set. The viewer returns early
from `calcNearbyLights` and leaves a STALE set behind (its
`setupHWLights` would still light them). This contract clears
the fade set and returns no lights — turning lights off must
turn them off, not freeze them. Same rule as the iOS shell;
recorded in the header, the parameters doc, and the harness.

## 3. New harness — VERIFIED

Command (from the repo root):

```
g++ -std=c++17 -Wall -Wextra -Iinclude tools/light_fade_harness.cpp \
    tools/linkpoint_base_stub.cpp -o /tmp/light_fade_harness
/tmp/light_fade_harness
```

Compiles clean, zero warnings. All 29 stub checks pass:

- `LIGHT_FADE_TIME` 0.2 s and the -0.0001 flip constant pinned.
- Pure visibility (computed by the stub — pure math, like the
  camera presets): V1 visibility(0) = 0, visibility(1/60) =
  0.0833, visibility(11/60) = 0.9167, visibility(0.2) = 1.0;
  overshoot 0.2167 clamps to 1.0; V2 visibility(-0.0001) =
  0.9995, visibility(-0.1834) = 0.0830 (0.0828 within the
  0.001 tolerance), visibility(-0.2) = 0; V3 visibility(0.15)
  = visibility(-0.05) = 0.75 — reversal preserves visibility.
- Stateful calls fail honestly vs the stub: create returns
  NULL, count -1, fade_for rc 1 without filling, update /
  tick / nearby (deferred and non-deferred) rc 1 with
  out_count 0, zero local_light_count nearby rc 1 with
  out_count 0 (real .so must return rc 0, count 0, set
  cleared); reset/forget/destroy on NULL do not crash.
- V4 swap timing, V5 selected-light, V6 intensity-gate are
  real-.so checks, recorded in the harness header comment —
  the stub has no fade set to run them on.

Exit 0. This proves the header, the fade request shapes and
the link all work. It proves nothing about a live fade — the
stub holds no fade state, by design.

## 4. Prior harnesses re-run after the stub change — VERIFIED

All ten prior harnesses recompiled clean (g++ -std=c++17
-Wall -Wextra, zero warnings) and ran, every call failing
honestly as `base_not_linked`:

- login: exit 0, reports `base_not_linked` (no [ok] markers
  in its output format — unchanged from prior cycles).
- animesh: exit 0, `base_not_linked` (same format note).
- e1_light: 13/13 [ok] checks pass.
- macro: 22 [ok] checks pass (the 7 "FAIL" strings are the
  expected `MacroOutcome.FAILED` enum values on [ok] lines,
  not failed checks — same as cycles 9/11).
- voice_gate: 14/14 [ok] checks pass.
- e3_light: 14/14 [ok] checks pass.
- u60_text_mode: 29/29 [ok] checks pass.
- eviction: 28/28 [ok] checks pass.
- camera: 73/73 [ok] checks pass.
- camera_floater: 36/36 [ok] checks pass.

No prior surface was touched by the stub extension except
the shared stub file itself; all surfaces unbroken.

## 5. Live leg (not claimed)

The live fade leg (V1–V6 frame-by-frame against the real
`.so` + scripted ObjectUpdate traffic with 0x20/0x40
ExtraParams, local OpenSim at http://127.0.0.1:9000/) waits
on the base `.so` link + the Filament 3D view. No live fade
is claimed. Local OpenSim answers on `http://127.0.0.1:9000/`
(HTTP 404 on `/` = grid listening; grid was UP at cycle
start, no restore needed).

## 6. Not verified (pending, labelled in code and docs)

- **Qt 6 build** (render-loop tick, Filament light intensity,
  status-bar diagnostics): no Qt 6 on this VM.
- **Base `.so` link**: the base exports no C ABI yet (no
  @CName exports, no `.so`) — the header is a documented
  target contract the base-side export must satisfy.
- **Live fade leg** (see §5): waits on the `.so` link + a
  live session vs the local OpenSim + the Filament 3D view.
- **Disk**: 54 GB free at cycle close — BELOW the 55 GB floor.
  Nothing was downloaded this cycle; source-only work, /tmp
  harness binaries removed.

---

# Verification record — Linkpoint Linux, mirror cycle 13 (Nov 30, 2026)

Target: LOD policy (design §6), landed in Linkpoint-Android
remote main `122e8a05` (local `040245d`, tree `aa2d4d28`;
Android sessions 234/235, COMPLETE ~22:50 CST): pure
`MeshLod` resolver, `MeshFetcher` download-once /
decode-per-LOD, `WorldRenderer` LOD in the draw signature.
Linux shell-side piece: C ABI contract + parameters doc +
harness. The Qt 6 / Filament mesh-LOD switch is follow-up,
specified in `docs/MESH-LOD-PARAMETERS.md`, not built here.

## 1. What landed

- `include/linkpoint_base.h` — mesh LOD section: detail
  levels 0..3, thresholds {0.03, 0.06, 0.24, 3.0},
  `LP_MESH_LOD_FACTOR_DEFAULT` 1.0 /
  `LP_MESH_LOD_FACTOR_MIN` 0.01 (no upper clamp —
  MAX_LOD_FACTOR unpinned), LOD name keys
  lowest/low/medium/high_lod, pure
  `lp_mesh_lod_select_detail` / `lp_mesh_lod_name` /
  `lp_mesh_lod_select_name` / `lp_mesh_lod_radius`
  (0.5·|scale|), opaque `LpMeshFetcher` /
  `LpDecodedMesh` with `create` / `destroy` / `clear` /
  `request` / `peek` / `face_count` / `failure`.
  Labelled a target contract: the base exports no C ABI
  yet (no @CName exports, no generated header, no .so).
- `tools/linkpoint_base_stub.cpp` — pure resolver computed
  (rintf, ties to even, matching `kotlin.math.round`);
  every stateful fetcher call fails honestly.
- `tools/mesh_lod_harness.cpp` + CMake target
  `mesh_lod_harness`.
- `docs/MESH-LOD-PARAMETERS.md` — model, Android
  MeshLodTest vectors T1–T8 + R1, fetcher shape F1,
  signature rebuild S1, Qt 6 consumption, traps.

## 2. Base surface read (read-only, no base-seed change)

Read from the Android tree only (local `040245d`,
read-only reference — base-seed untouched, U-62 in
flight there, and stale): `core/scene/MeshLod.kt`
(`selectDetail` tan formula + 0.01 rounding + thresholds,
`lodName`, `selectLodName`, degenerate-input rules),
`core/scene/AssetFetcher.kt` `MeshFetcher` (download-once
per id, per-(id, LOD) decode cache, `peek` synchronous
decode on first use, `request` default highest-first,
`failure` covers per-LOD decode failures),
`app/.../world/WorldRenderer.kt` (`meshCache` keyed by
(asset, LOD), LOD in the signature, `meshRadius` =
0.5·|scale|, `lodFactor` field default 1.0), and the
Android tests `MeshLodTest` (8/8) + `MeshFetcherTest`
(4/4) whose vectors this harness ports. No protocol
behaviour invented; viewer pins are the design §6
session-231 capture at `cf58687`.

## 3. New harness — VERIFIED

Command (from the repo root):

```
g++ -std=c++17 -Wall -Wextra -Iinclude -o /tmp/mesh_lod_harness \
    tools/mesh_lod_harness.cpp tools/linkpoint_base_stub.cpp
/tmp/mesh_lod_harness
```

Result: compiles clean (zero warnings) and runs, all 47
stub checks pass, exit 0. The pure resolver vectors pass
against the stub (T1–T8: closest-is-highest, threshold
steps, 0.01-rounding boundary moves, lodFactor/radius
scaling, degenerate inputs, name mapping incl. clamping,
viewer defaults; R1: radius 0.5 / 1.7320508 / 0); every
stateful fetcher call fails honestly vs the stub (create
NULL, request -1, peek NULL incl. peek-before-request,
face_count -1, failure -1; clear/destroy on NULL do not
crash).

## 4. Prior harnesses re-run after the stub change — VERIFIED

All eleven prior harnesses recompiled clean (zero
warnings) and re-ran, exit 0, still `base_not_linked` as
expected: login + animesh (different output format, no
[ok] markers, both ran and reported honestly), e1_light
13/13 [ok], e3_light 14, u60_text_mode 29, eviction 28,
camera 73, camera_floater 36, light_fade 29, macro 22,
voice_gate 14. (The macro harness's 7 "FAILED" strings
are the expected MacroOutcome.FAILED enum values on [ok]
lines, not failed checks.) /tmp harness binaries removed.

## 5. Live leg (not claimed)

The live LOD leg (T1–T8 + F1 + S1 against the real `.so`
+ local OpenSim with a mesh object in view, checking the
LOD actually switches on approach) waits on the base `.so`
link + the Filament 3D view. No live LOD is claimed.
Local OpenSim answers on `http://127.0.0.1:9000/`
(HTTP 404 on `/` = grid listening; grid was UP at cycle
start, no restore needed).

## 6. Not verified (pending, labelled in code and docs)

- **Qt 6 build** (render-loop LOD selection, (asset, LOD)
  mesh cache, signature rebuild, Filament upload): no Qt 6
  on this VM.
- **Base `.so` link**: the base exports no C ABI yet (no
  @CName exports, no `.so`) — the header is a documented
  target contract the base-side export must satisfy.
- **Live LOD leg** (see §5): waits on the `.so` link + a
  live session vs the local OpenSim + the Filament 3D view.
- **Disk**: 54 GB free at cycle close — BELOW the 55 GB floor.
  Nothing was downloaded this cycle; source-only work, /tmp
  harness binaries removed.

# Verification record — Linkpoint Linux, mirror cycle 14 (Nov 30, 2026)

## 1. What landed

- LOD UI C ABI contract in `include/linkpoint_base.h`
  (§ LOD UI): `LpStatus` enum (`LP_OK = 0`,
  `LP_NOT_LINKED = 1`, `LP_INVALID_ARGUMENT = 2` —
  first use of a status enum in this header; earlier
  sections keep plain int returns); snapshot getters
  `lp_lod_json` / `lp_lod_capabilities_json` (adapted
  to this header's session-global convention — no
  session handle, like `lp_camera_floater_pose_json`);
  actions `lp_set_lod_factor` (validates factor >=
  0.01, `LP_INVALID_ARGUMENT` below; clamps at 4.0
  above — a Linkpoint choice until O-LOD-UI-1 pins
  `MAX_LOD_FACTOR`) and `lp_set_draw_distance`
  (validates 16 <= metres <= 512, `LP_INVALID_ARGUMENT`
  outside); constants `LP_LOD_UI_FACTOR_MAX` 4.0,
  `LP_LOD_UI_DRAW_DISTANCE_DEFAULT/MIN/MAX` 192/16/512,
  `LP_LOD_UI_HISTOGRAM_POLL_HZ` 1 (assumed, G-LOD-11).
  Freeze delta recorded, NOT decided: +2 getters +2
  actions; chain 131 → 152 → (154 E-1) → (158 LOD)
  in either order.
- Deliberately NOT declared: `lp_set_avatar_lod_factor`
  (no surface to set — §6.3), `lp_set_lod_debug`
  (showLodDebug is shell-side state), any lodName string
  constant (UNPINNED O-LOD-UI-2 — the header carries
  the detail NUMBER only; `lod_name` is omitted from
  the snapshot until pinned), no Quality Preset, no
  texture-discards symbol, no per-object LOD override,
  no Filament/renderer symbol.
- `docs/LOD-UI-PARAMETERS.md` (new — Qt 6 consumption:
  Settings LOD section, overlay as a resizable child
  window, keyboard-first Tab/Enter/Esc, XDG config keys
  `renderVolumeLodFactor`/`drawDistance`/`showLodDebug`;
  control map translated from the Windows spec; state
  machine; vectors T1–T11).
- `tools/lod_ui_harness.cpp` (new) + stub extension +
  CMake target.

## 2. Source spec read (read-only, no base-seed change)

- `~/workspace/goals/linkpoint-viewer-for-windows-continual-development/hidden_files/lod-ui-spec.md`
  (598 lines, Windows session 167, COMPLETE ~23:45 CST
  Nov 30, 2026) read in full before writing anything —
  §6 (the C-ABI surface this chunk contracts) and §11
  (test vectors T1–T11) in particular. No base-seed
  read this cycle (U-62 in flight there; Session 2 flag
  blocks base-seed ops). No WORK-QUEUE claim — the LOD
  UI surface is already specified; the C-ABI claim is
  the claim session's job.

## 3. New harness — VERIFIED

Command (from the repo root):

```
g++ -std=c++17 -Wall -Wextra -Iinclude -o /tmp/lod_ui_harness \
    tools/lod_ui_harness.cpp tools/linkpoint_base_stub.cpp
/tmp/lod_ui_harness
```

Result: compiles clean (zero warnings) and runs, all 49
stub checks pass, exit 0, with 2 rounding divergences
flagged (not failures). Getters fail honestly vs the
stub (`base_not_linked`, rc=1); setters validate at the
boundary first (`LP_INVALID_ARGUMENT` for factor 0.0 /
0.009 / NaN and distance 15 / 513 / NaN; `LP_NOT_LINKED`
for factor 0.01 / 1.0 / 4.0 / 5.0 — 5.0 is clamped, not
rejected — and distance 16 / 192 / 512); T1–T6, T8–T10
resolver agreement via `lp_mesh_lod_select_detail`
(displayed detail == resolver on every vector);
T11 display formatting against the canned payload
(histogram {12, 40, 88, 5}, selected {detail 2, d 4.17,
r 1.0, tan 0.2398}) renders "medium (2)", "4.2 m",
"1.00 m", "0.2398", "12 · 40 · 88 · 5", with the canned
selected agreeing with the resolver (detail(4.17, 1)
== 2) and unreported inputs rendering "—" (K-LOD-3).

### Rounding flag (T7)

The spec's vectors are computed half-up (viewer's
`ll_round`); the cycle-13 stub uses `rintf`
(half-to-even, matching Kotlin `round()`). The harness
proves on exact decimal ties (integer-thousandths
arithmetic): 0.025 and 0.035 AGREE between the rules
(detail 0 / 1), while 0.065 DIVERGES (half-up detail 2
vs half-even detail 1) and 0.245 DIVERGES (half-up
detail 3 vs half-even detail 2). Flagged for the C-ABI
claim to pin; nothing was silently re-derived.

## 4. Prior harnesses re-run after the stub change — VERIFIED

All twelve prior harnesses recompiled clean (zero
warnings) and re-ran, exit 0, still `base_not_linked` as
expected: login + animesh (different output format, no
[ok] markers, both ran and reported honestly), e1_light
13/13 [ok], e3_light 14, u60_text_mode 29, eviction 28,
camera 73, camera_floater 36, light_fade 29, macro 22,
voice_gate 14, mesh_lod 45. (The macro harness's 7
"FAILED" strings are the expected MacroOutcome.FAILED
enum values on [ok] lines, not failed checks; the
mesh_lod count is 45 [ok] markers as observed this
cycle.) /tmp harness binaries removed.

## 5. Live leg (not claimed)

The live LOD UI leg (setter clamp echo via `lp_lod_json`
— factor 5.0 must echo 4.0; capabilities flags —
`avatar_lod_factor_settable` false, `lod_names_pinned`
false; live snapshot + 1 Hz histogram poll vs the local
OpenSim with a mesh object in view, LOD visibly stepping
on approach) waits on the base `.so` link + the
Filament 3D view. No live LOD UI is claimed. Local
OpenSim answers on `http://127.0.0.1:9000/` (HTTP 404 on
`/` = grid listening; grid was UP at cycle start, no
restore needed).

## 6. Not verified (pending, labelled in code and docs)

- **Qt 6 build** (Settings LOD section widgets + overlay
  child window): no Qt 6 on this VM.
- **Base `.so` link**: the base exports no C ABI yet (no
  @CName exports, no `.so`) — the header is a documented
  target contract the base-side export must satisfy.
- **Live LOD UI leg** (see §5): waits on the `.so` link +
  a live session vs the local OpenSim + the Filament 3D
  view.
- **Disk**: 54 GB free at cycle close — BELOW the 55 GB floor.
  Nothing was downloaded this cycle; source-only work, /tmp
  harness binaries removed.

# Verification record — Linkpoint Linux, mirror cycle 15 (Dec 1, 2026)

## 1. What landed

- Retry-teleport epoch-guard C ABI contract in
  `include/linkpoint_base.h` (§ Teleport-attempt epoch guard):
  `LpTeleportPhase` (INITIATING..CANCELLED, the
  `Models.kt TeleportPhase` order), `LpTeleportSessionState`
  with `attempt_id`, `lp_teleport_next_attempt_id` (mints —
  advances the counter; a diagnostic, not a peek),
  `lp_teleport_session`, `lp_teleport_attempt_id`,
  `lp_teleport_fail_session` (guarded vs
  `LP_TELEPORT_ATTEMPT_UNGUARDED` -1), `lp_teleport_retry`
  (synchronous disconnected-fail, no coroutine launched),
  `lp_teleport` (lookup-failure threading on both failure
  paths). Deliberately NOT declared: `lp_teleport_home`,
  `lp_teleport_cancel`, any TeleportStart/Progress/Failed
  message-handler symbol, any UI/renderer symbol, any
  back-off symbol.
- `docs/RETRY-TELEPORT-PARAMETERS.md` (Qt 6 consumption:
  resizable overlay child window, keyboard-first Tab/Enter/
  Esc, XDG config — no new key this chunk, test vectors
  R-T1..R-T5 mirroring the two new Android tests plus the
  disconnected-retry determinism test).
- `tools/teleport_harness.cpp` + stub extension + CMake
  target.
- Rounding fold-in (cycle 14 settled the rule): the
  cycle-13 LOD stub's `rintf` (half-to-even, Kotlin
  `round()`) replaced by the viewer's `ll_round` half-up
  form `floor(x + 0.5)` in `tools/linkpoint_base_stub.cpp`,
  with the header comment, `docs/MESH-LOD-PARAMETERS.md`
  and `docs/LOD-UI-PARAMETERS.md` updated; the T11
  display-name table re-pinned to the canonical lodNames
  (`lowest_lod/low_lod/medium_lod/high_lod`, `MeshLod.kt:39`
  `LOD_NAMES`, pinned by Windows session 168; K-LOD-4
  resolved). The C-ABI snapshot still omits `lod_name` —
  the shell maps detail -> name from its own pinned table;
  `lod_names_pinned` stays false (it tracks the snapshot,
  not the display table).

## 2. Base surface read (read-only, no base-seed change)

Pinned field-for-field against the landed Android trunk
(local `~/workspace/linkpoint-android`, commit 98bcf30 —
the commit pushed as remote main 37e6d3af; capture note
`retry-teleport-race-s236.md`): `ViewerSession.kt`
`teleportAttemptIds` / `nextTeleportAttemptId()` /
`startTeleportSession` / `failTeleportSession` /
`retryTeleport` / `teleport` (incl. both lookup-failure
`failTeleportSession` calls at :1023/:1029),
`Models.kt` `TeleportSessionState.attemptId` (:135) and
`TeleportPhase` (:105-115), `TeleportSessionLifecycleTest`
5 tests (the two new ones + the disconnected-retry test
read in full). `MeshLod.kt:39` `LOD_NAMES` read for the
re-pin. The local base-seed clone was NOT read for this
cycle (U-62 in flight there; Session 2 flag blocks
base-seed ops) and was not touched.

## 3. New harness — VERIFIED

`teleport_harness` compiles clean (`g++ -std=c++17
-Wall -Wextra`, zero warnings) and runs against the stub:
all 32 stub checks pass (every call fails honestly as
`base_not_linked`; R-T1/R-T2/R-T3/R-T4/R-T5 vectors pass
against the in-harness reference model — the guard rule
transcribed from `ViewerSession.kt`). The 4 "FAIL" strings
in the output are the word FAILED in `[ok]` check names
(the FAILED phase), not failed checks. Local OpenSim
answers on `http://127.0.0.1:9000/` (HTTP 404 on `/` =
grid listening; grid was UP at cycle start, no restore
needed).

## 4. Prior harnesses re-run after the stub change — VERIFIED

All thirteen prior harnesses recompiled clean (zero
warnings) and re-ran, exit 0, still `base_not_linked` as
expected: login + animesh (different output format, no
[ok] markers, both ran and reported honestly), e1_light
13/13 [ok], e3_light 14, u60_text_mode 29, eviction 28,
camera 73, camera_floater 36, light_fade 29, macro 22,
voice_gate 14, mesh_lod 47 (was 45 — the two new T3b
half-up tie vectors, detail(200, 13) == 2 and
detail(200, 49) == 3, pass; the old T3 vectors are
unchanged under half-up), lod_ui 54 (was 49 checks + 2
flags — T7 now asserts the pinned half-up rule with
resolver agreement on the tie vectors, T11 renders
"medium_lod (2)"; zero flags remain). (The macro
harness's 7 "FAILED" strings are the expected
MacroOutcome.FAILED enum values on [ok] lines, not failed
checks; the teleport harness's 4 are the FAILED phase
name on [ok] lines.) /tmp harness binaries removed.

### Rounding fix (T3b)

The viewer's `ll_round` is `floor(x + 0.5)`, half away
from zero. The two tie vectors land exactly on .5 in
float under the stub's evaluation order — probed:
`(13/200)*100 == 6.5` and `(49/200)*100 == 24.5` — and
DISTINGUISH the rules (half-even would give detail 1 /
2; half-up gives 2 / 3). The old `rintf` form would
have failed both new vectors; the new `floor(+0.5)`
form passes them and every prior vector.

## 5. Live leg (not claimed)

The live teleport leg (R-T1/R-T2/R-T3 against a live
session + the grid-visible traffic check — MapNameRequest
then TeleportLocationRequest with the region handle,
unchanged by the guard) waits on the base `.so` link + a
live session vs the local OpenSim. No live teleport is
claimed. Local OpenSim answers on `http://127.0.0.1:9000/`
(HTTP 404 on `/` = grid listening; grid was UP at cycle
start, no restore needed).

## 6. Not verified (pending, labelled in code and docs)

- **Qt 6 build** (teleport overlay + Retry button): no Qt 6
  on this VM.
- **Base `.so` link**: the base exports no C ABI yet (no
  @CName exports, no `.so`) — the header is a documented
  target contract the base-side export must satisfy.
- **Live teleport leg** (see §5): waits on the `.so` link +
  a live session vs the local OpenSim.
- **Disk**: 54 GB free at cycle close — BELOW the 55 GB floor.
  Nothing was downloaded this cycle; source-only work, /tmp
  harness binaries removed.

# Verification record — Linkpoint Linux, mirror cycle 17 (Dec 1, 2026)

## 1. What landed

- Teleport overlay C ABI contract in
  `include/linkpoint_base.h` (§ Teleport overlay), over the
  cycle-15 contract (verified standing unchanged at cycle
  start: header :2843–3007 — `LpTeleportPhase` /
  `LpTeleportSessionState` with `attemptId` /
  `LP_TELEPORT_ATTEMPT_UNGUARDED` (-1) /
  `lp_teleport_next_attempt_id` / `lp_teleport_session` /
  `lp_teleport_attempt_id` / `lp_teleport_fail_session`
  (guarded) / `lp_teleport_retry` / `lp_teleport`; git log
  on the header + `docs/RETRY-TELEPORT-PARAMETERS.md` +
  `tools/teleport_harness.cpp` shows only the cycle-15
  commit 119587c — zero diff since):
  `LpTeleportOverlayState` (phase + destination + attempt-id
  display values, `retry_enabled`, `dismissable`),
  `lp_teleport_overlay_state` / `lp_teleport_overlay_retry_enabled`
  / `lp_teleport_overlay_json` (phase name without prefix),
  and the single named OPEN constant
  `LP_TELEPORT_OVERLAY_AUTO_CLEAR_MS_OPEN = 1`.
  Deliberately NOT declared: no auto-clear symbol, no
  cancel symbol (dismiss is hide, not cancel), no orbit /
  teleport-target symbol (U-66), no landmark-retry symbol
  (no trunk verb — pending the core export), no live-feed
  symbol, no renderer symbol.
- `docs/TELEPORT-UI-PARAMETERS.md` (Qt 6 consumption:
  overlay widget + Retry button, keyboard-first Tab/Enter/
  Esc, resizable window, XDG config, per-account
  persistence where the shell owns it — window geometry
  only; control map + state machine + test vectors
  U-T1..U-T8).
- `tools/teleport_ui_harness.cpp` + stub extension +
  CMake target.

## 2. Android cycle-17 corrections applied (all four)

Applied to the in-flight work before landing; the header,
harness and doc all carry the corrected versions (see
`docs/TELEPORT-UI-PARAMETERS.md` §8, K-TP-UI-1..5):

1. **Phase enum**: the trunk enum is INITIATING,
   CONTACTING, PREPARING, ARRIVING, COMPLETED, FAILED,
   CANCELLED (`Models.kt:105-113`). There is NO
   LOOKING_UP phase (map-name lookup runs inside
   `teleport()` while phase is INITIATING), NO REQUESTED
   phase (`sendTeleportRequest` is instant; nearest
   observable is CONTACTING), and NO IN_PROGRESS phase
   (PREPARING then ARRIVING). The cycle-15
   `LpTeleportPhase` already mirrored the trunk enum
   exactly — verified, no correction to it was needed —
   and the overlay uses the same enum. A scan of the
   tree finds LOOKING_UP / REQUESTED / IN_PROGRESS only
   in negation contexts ("There is NO ...").
2. **COMPLETED auto-clear is settled**: the trunk clears
   a COMPLETED session after a literal `delay(500)`
   (`ViewerSession.kt:371-376`, unnamed literal) — NOT
   undecided, and NOT covered by the OPEN constant. The
   OPEN decision is ONLY whether FAILED / CANCELLED
   sessions should also auto-clear and at what value,
   plus whether the overlay auto-hides on a timer of its
   own. No auto-clear symbol was added.
3. **RETRY HOME gated to FAILED**: the Android-found
   always-rendered retry/home control (including
   mid-flight) is closed by the FAILED-only retry rule —
   the home branch rides the same gate, encoded in
   `lp_teleport_overlay_retry_enabled` and pinned by
   harness vector U-T8.
4. **Landmark retry pending**: the trunk has no
   session-level landmark teleport verb (no
   `ViewerSession.teleportToLandmark`; the wire message
   exists but no session verb) — recorded as pending
   the core export in the header, harness and doc, never
   faked. The U-60 `lp_teleport_to_landmark` starts a
   landmark teleport; it is not a retry.

Also applied: the cycle-15 doc §3 wording that allowed
Retry during INITIATING is superseded by the FAILED-only
rule (K-TP-UI-1); the cycle-15 doc itself was left
untouched as the cycle-15 record.

## 3. New harness — VERIFIED

`teleport_ui_harness` compiles clean (`g++ -std=c++17
-Wall -Wextra`, zero warnings) and runs against the stub:
all 63 stub checks pass (every overlay call fails honestly
as `base_not_linked` — `overlay_state` rc=1, NULL-safe;
`retry_enabled` -1; `overlay_json` rc=1, NULL/0-safe;
U-T1..U-T8 vectors pass against the in-harness reference
model — the guard rule + overlay derivation). The 9
"FAIL" strings in the output are the word FAILED in `[ok]`
check names (the FAILED phase / error text), not failed
checks. Local OpenSim answers on `http://127.0.0.1:9000/`
(HTTP 404 on `/` = grid listening; grid was UP at cycle
start, no restore needed).

## 4. Prior harnesses re-run after the stub change — VERIFIED

All fourteen prior harnesses recompiled clean (zero
warnings) and re-ran, exit 0, still `base_not_linked` as
expected: login + animesh (different output format, no
[ok] markers, both ran and reported honestly), e1_light
13/13 [ok], e3_light 14, u60_text_mode 29, eviction 28,
camera 73, camera_floater 36, light_fade 29, macro 22,
voice_gate 14, mesh_lod 47, lod_ui 54, teleport 32. (The
macro harness's 7 "FAILED" strings are the expected
MacroOutcome.FAILED enum values on [ok] lines, and the
teleport harness's 4 are the FAILED phase name on [ok]
lines — not failed checks.) /tmp harness binaries removed.

## 5. Live leg (not claimed)

The live teleport-overlay leg (U-T1..U-T8 against a live
session + the grid-visible traffic check — MapNameRequest
then TeleportLocationRequest with the region handle,
unchanged by the guard) waits on the base `.so` link + a
live session vs the local OpenSim. No live teleport is
claimed. Local OpenSim answers on `http://127.0.0.1:9000/`
(HTTP 404 on `/` = grid listening; grid was UP at cycle
start, no restore needed).

## 6. Not verified (pending, labelled in code and docs)

- **Qt 6 build** (teleport overlay widget + Retry button):
  no Qt 6 on this VM.
- **Base `.so` link**: the base exports no C ABI yet (no
  @CName exports, no `.so`) — the header is a documented
  target contract the base-side export must satisfy.
- **Live teleport-overlay leg** (see §5): waits on the
  `.so` link + a live session vs the local OpenSim.
- **FAILED / CANCELLED auto-clear**: OPEN — whether they
  auto-clear and at what value (K-TP-UI-5).
- **Landmark retry**: pending the core export (no trunk
  verb — K-TP-UI-3).
- **Disk**: 54 GB free at cycle close — BELOW the 55 GB
  floor. Nothing was downloaded this cycle; source-only
  work, /tmp harness binaries removed.

# Verification record — Linkpoint Linux, mirror cycle 18 (Dec 1, 2026)

Target: U-62 parcel/group voice moderation + AI noise suppression
(design §14), CORE LANDED in linkpoint-base remote main `17c9be78`
(tree `2df47a4c`; record commit `a2ebd045`; landing record local
base-seed docs/WORK-QUEUE.md:2191-2246; suite 1218 → 1260, +42).
Base surface pinned field-for-field against remote `17c9be78` via
the GitHub API + raw reads (VoiceModeration.kt 165 lines,
VoiceProcessingSettings.kt 96, TrustRank.kt 98, VoiceSession.kt
verbs :316-335 + applyModeratorMute :477-488 + pending map
:119-120/:437-457, VoiceSignaling.moderate :112-135,
VoiceTypes.kt SelfModeratorMuted :146, ViewerSession.kt
voiceProcessingSettingsText :2157 + moderationContext :2167-2184 +
trustRankFor :2193-2202, Caps.kt WANTED 28 incl.
SpatialVoiceModerationRequest) — NOT from the local base-seed
clone (STALE at `1051e680`, dirty with U-63 i18n WIP). Control
map: Windows session 172 voice-moderation-menu-spec.md
(read-only), translated into Linux/Qt 6 parameters in
docs/U62-VOICE-MODERATION-PARAMETERS.md.

## 1. What landed

- U-62 C ABI contract in `include/linkpoint_base.h` (appended
  section): parcel flags `LP_PARCEL_FLAG_ALLOW_VOICE_CHAT`
  (1<<29) / `LP_PARCEL_FLAG_USE_ESTATE_VOICE_CHAN` (1<<30),
  `LP_GROUP_POWER_SESSION_MODERATOR` (1L<<37), cap name
  `LP_VOICE_MODERATION_CAP_NAME`, NS levels 0..4 (VeryHigh 4
  default), trust thresholds 7/30/180/365 + crowd 10
  (Linkpoint-chosen, labelled so), operand enum, `LpTrustRank`,
  `LpVoiceProcessingSettings` (1/1/4 defaults),
  `LpVoiceModerationParcelView`, `LpVoiceModerationContext`
  (group power as a single field for the parcel-owning group
  only — §4.3 of the parameters doc), the pure predicate
  `lp_voice_is_nearby_chat_moderator` + estate/parcel-owner
  checks, the session context getter, the four verbs
  (`lp_moderate_mute/unmute/mute_all/unmute_all` — the `_all`
  forms take no agent id, by signature), the self-mute poll
  getter, settings parse/serialize/get/update/apply, trust-rank
  for/label/suggest-local-mute.
- Deliberately NOT declared: no engine-APM symbol (U-32's
  half), no moderation-cap symbol that invents OpenSim
  support, no server-side trust-rank gate, no
  `LP_EVENT_SELF_MODERATOR_MUTED` number (W12b claim decides
  it), no participants-JSON getter (W12b), no group/ad-hoc-call
  moderation symbol, no cross-region moderation symbol, no
  moderator identity in the self-mute event, no mute-all state
  readback, no ParcelProperties-request symbol, no personal-mute
  symbol inside the moderation section.
- `docs/U62-VOICE-MODERATION-PARAMETERS.md` (Qt 6 consumption:
  QMenu/QListWidget, resizable window, keyboard-first
  Tab/Enter/Esc, XDG config `~/.config/linkpoint/`, per-account
  v1 file; control map, state machine, T1–T10 + P1–P12 + R1–R4
  + F1–F4; corrections K-U62-1–5, gaps G1–G10, open items
  O-U62-1–6).
- `tools/u62_voice_moderation_harness.cpp` + stub extension +
  CMake target (`u62_voice_moderation_harness`).
- Base-seed untouched (U-63 in flight there; Session 2 flag).
  No WORK-QUEUE claim. Login screen + start-location control +
  animesh + E-1 + U-59 + E-3 + voice-gate + U-60 + eviction +
  camera + camera-floater + light-fade + LOD-policy + LOD-UI +
  retry-teleport + teleport-overlay contracts untouched.

## 2. New harness — VERIFIED

Command (from the repo root):

```
g++ -std=c++17 -Wall -Wextra -Iinclude \
    tools/u62_voice_moderation_harness.cpp \
    tools/linkpoint_base_stub.cpp -o /tmp/u62_voice_moderation_h
/tmp/u62_voice_moderation_h
```

Output: `u62_voice_moderation_harness: ALL CHECKS PASSED (0 failures)`,
exit 0. Zero compile warnings. 105 `[ok]` checks, 0 `[FAIL]` lines:
constants (7); T1a–T1j enablement matrix + 7 extras (non-WebRTC,
NULL ctx, godlike shape, public land, group without power,
Uuid.ZERO owner); estate/parcel-owner direct checks (8); verbs
T2–T6 fail-closed + context/self-mute poll (7); T7 self-mute
reference model (6 — mic cut on mute, never re-enabled on
unmute, multiagent/other-avatar/duplicate cases); R1–R4 pending
map (4); F1–F4 flag derivation (4); T8 + 12 threshold boundaries
+ 6 labels + header format (23); suggestLocalMute (7); P1–P12
parse/serialize + guards (16); stateful settings calls (5).
One compile error was fixed during the cycle (stub helper
name mismatch `u62_is_parcel_owned` vs
`u62_is_parcel_owned_by_agent`); the fix is a rename only,
no rule change.

## 3. Prior harnesses re-run after the stub change — VERIFIED

All fifteen prior harnesses re-compiled clean
(`g++ -std=c++17 -Wall -Wextra`, zero warnings) and re-ran,
still `base_not_linked` as expected, 0 `[FAIL]` lines
anywhere: login + animesh (different output format, no `[ok]`
markers — both ran and reported `base_not_linked` honestly),
e1_light 13, e3_light 14, u60_text_mode 29, eviction 28,
camera 73, camera_floater 36, light_fade 29, macro 22 (the 7
"FAILED" strings are the expected MacroOutcome.FAILED enum
values on `[ok]` lines), voice_gate 14, mesh_lod 47, lod_ui
54, teleport 32 (the 4 "FAIL" strings are the FAILED phase
name on `[ok]` lines), teleport_ui 63 (the 9 "FAIL" strings
are the word FAILED in `[ok]` check names). /tmp harness
binaries removed.

## 4. Live leg (not claimed)

No live moderation is claimed: OpenSim has no moderation cap
(the base's own live leg hit the same honest limit — 13 caps,
no moderation cap). The live U-62 leg (T1a menu shown for an
estate manager + all four verbs returning `LP_NOT_LINKED`
with the "not available in this region" status line; settings
file round-trip; T8 header against live profile/friend/group
data; self-mute poll — the mute half needs a real grid) waits
on the base `.so` link + a live session. Local OpenSim answers
on `http://127.0.0.1:9000/` (HTTP 404 on `/` = grid listening;
grid was UP at cycle start, no restore needed).

## 5. Not verified (pending, labelled in code and docs)

- **Qt 6 build** (moderation menu widget + Nearby-voice
  participant list + Settings voice-processing section): no
  Qt 6 on this VM.
- **Base `.so` link**: the base exports no C ABI yet (no
  @CName exports, no `.so`) — the header is a documented
  target contract the base-side export must satisfy.
- **Live U-62 leg** (see §4): waits on the `.so` link + a
  live session vs the local OpenSim (Agni half Joe-gated).
- **Cap-vs-POST failure distinction** (O-U62-1): the base
  collapses both into one false; a finer distinction needs a
  base-side error channel.
- **Self-mute event number** (O-U62-2): decided at the W12b
  claim; the poll getter stands in — no number invented.
- **animesh_harness.cpp still has NO CMake target**
  (pre-existing since cycle 2, noted, not fixed here).
- **Disk**: 54 GB free at cycle close — BELOW the 55 GB
  floor. Nothing was downloaded this cycle; source-only
  work, /tmp harness binaries removed.

# Verification record — Linkpoint Linux, mirror cycle 19 (Dec 1, 2026)

## 1. What landed

E-3 renderer remainder (design §6): Filament point/spot light
entities, the Linux C ABI contract piece of the Android
remainder landed in Kaleaon/Linkpoint-Android remote main
`022cacfc` (local `feca2e9`, tree `e95b75c8`; sessions 238/239
COMPLETE ~01:40 CST; capture note
`e3-renderer-remainder-s238.md`).

- `include/linkpoint_base.h`: E-3 renderer remainder section —
  `LpFilamentLightSpec` (position, linear RGB colour, candela,
  falloff = radius × 1.5, spot cone half-angles, projection
  texture id); `lp_filament_intensity_candela` (pure; 3.25 ×
  legacyDistanceAttenuation(0.5, falloff×0.5) × 0.64 × radius²
  × alpha); `lp_spot_cone_angles` (pure; outer = fov/2, inner
  = outer, clamped 0.00873..π/2); `lp_resolve_filament_lights`
  (pure; cap 256 first, then the viewer render-time skips:
  radius ≤ 0, effective colour × intensity < 0.001);
  `LpFilamentLightSync` (opaque) + `lp_sync_lights` /
  `lp_sync_lights_count` / `lp_sync_lights_applied` /
  create/destroy (applied-spec tracking by local id, only
  re-issue what moved, point↔spot flip destroys + recreates,
  castShadows false, teardown destroys entities, lights
  count; cadence = scene version change or 500 ms).
  Constants: far clip 256, max synced 256, cone min 0.00873,
  cone max π/2, calibration 0.64, Engine max 2048.
  `LpFadedNearbyLight` gained one appended field,
  `rotation_xyzw[4]` (render rotation from the scene
  worldTransform — the fade set does not track rotation).
- `tools/linkpoint_base_stub.cpp`: pure functions computed
  (candela / cone / resolve, incl. the quaternion rotation
  of (0,0,−1) and the zero-UUID spot test); sync calls fail
  honestly (create NULL, count −1, sync/applied rc 1).
- `tools/e3_remainder_harness.cpp` (new) + CMake target
  `e3_remainder_harness`.
- `docs/E3-RENDERER-REMAINDER-PARAMETERS.md` (new): Filament
  consumption (one directional sun from cycle 3 + now
  point/spot entities clustered by Filament), candela
  calibration, fade note, traps, open remainder.
- Base surface pinned field-for-field against the landed
  Android trunk local `feca2e9` (FilamentLights.kt,
  FilamentLightsTest.kt 17/17, LightParams.kt
  legacyDistanceAttenuation + lightSize, WorldRenderer.kt
  syncLights :349-435 + update() cadence) — NOT from the
  stale local base-seed clone.

Deliberately NOT declared: no Filament implementation symbol
(no entity / LightManager / scene graph call); no symbol the
base cannot supply yet; no projection-texture / focus /
ambiance application; no spot-shadow symbol; no fade-tick
symbol (per-frame entity-intensity scaling is the future
fade chunk — `lp_sync_lights` takes specs only). Traps not
copied: mCutoff unused in the deferred spot path; intensity
baked into RGB (un-baked here); ×3.25 in all three deferred
PBR shaders (pbrCalcPointLightOrSpotLight ×3.0 NOT called by
any of them); DEFERRED_LIGHT_FALLOFF = 0.5f at
pipeline.cpp:240; size = radius × 1.5, falloff uniform =
stored × 0.5; 16-per-pass batching is a deferred-G-buffer
artefact — batching IS selection + 256 cap.

## 2. New harness — VERIFIED

`e3_remainder_harness` compiles clean (g++ -std=c++17
-Wall -Wextra, zero warnings) and runs, all 55 stub checks
pass: constants 6; candela goldens C1–C5 (55.008 / 104.0 /
26.0 / 6.876 / 0) + NULL → 0; cone S1–S4 (π/4 hard edge,
π/6, clamps 0.00873 / π/2, NULL → π/4) + NULL-out fails;
point P1 (position, colour, falloff 15, candela 55.008, no
direction/cone/texture); spot SP1 (identity → (0,0,−1),
rotY 90 → (−1,0,0), rotZ 90 → (0,0,−1), cone π/4,
texture carried); SP2 zero-UUID image is a point; skips
R1–R3 (radius-0 / black / zero-intensity not synced); cap
K1 (300 → 256, ids 1..256); carry-through L1 (rotation +
image → direction x −1, cone π/6, texture); arg errors
(NULL inputs, capacity 0); sync stateful 5 (create NULL,
count −1, sync rc 1, applied rc 1 + out untouched, destroy
NULL no-op). Local OpenSim answers on
`http://127.0.0.1:9000/` (HTTP 404 = grid listening; grid was
UP at cycle start, no restore needed); nothing downloaded,
/tmp harness binaries removed.

## 3. Prior harnesses re-run after the stub change — VERIFIED

All sixteen prior harnesses compile clean (g++ -std=c++17
-Wall -Wextra, zero warnings) and run, every call failing
honestly as base_not_linked: e1_light 13, e3_light 14,
u60_text_mode 29, eviction 28, camera 73, camera_floater 36,
light_fade 29, macro 22, voice_gate 14, mesh_lod 47, lod_ui
54, teleport 32, teleport_ui 63, u62_voice_moderation 105
[ok] checks; login + animesh use a different output format
(no [ok] markers) but both ran rc 0 and reported
base_not_linked honestly. The macro harness's 7 "FAILED"
strings are the expected MacroOutcome.FAILED enum values on
[ok] lines, the teleport harness's 4 are the FAILED phase
name on [ok] lines, and the teleport_ui harness's 9 are the
word FAILED in [ok] check names — verified by grep, zero
real failures anywhere.

## 4. Live leg (not claimed)

No live light leg is claimed: the base has NO exported C ABI
yet (no @CName exports, no `.so`), and the base core decodes
no 0x20/0x40 payloads (only hasLight) — the header remains a
documented target contract the base-side export must satisfy;
the harness fails honestly vs the stub (`base_not_linked`),
never a live leg. The live E-3 remainder legs (L1 one point
+ one spot → exactly 2 entities + unchanged-spec re-issue
proof; L2 point↔spot flip destroys + recreates; L3 logout
destroys every entity) wait on the `.so` link + a live
session vs the local OpenSim with scripted ObjectUpdate
traffic (OpenSim sends no PARAMS_LIGHT in normal traffic).

## 5. Not verified (pending, labelled in code and docs)

- **Qt 6 build** (Filament point/spot entities, `prim_lit`
  material wiring, status-bar lights count): no Qt 6 on
  this VM.
- **Base `.so` link**: the base exports no C ABI yet (no
  @CName exports, no `.so`) — the header is a documented
  target contract the base-side export must satisfy.
- **Live E-3 remainder leg** (see §4): waits on the `.so`
  link + a live session.
- **Projection texture / focus / ambiance**: NOT applied —
  no Filament cookie API; the texture id rides in the spec
  for the future projector pass.
- **Fade**: per-frame entity-intensity scaling is the future
  fade chunk — NOT this one.
- **Spot shadows**: NOT built (viewer has 2 spot shadow maps
  gated by RenderShadowDetail > 1).
- **HUD attachments**: indistinguishable (no attach-point
  decode) — flagged gap, carried from the trunk.
- **animesh_harness.cpp still has NO CMake target**
  (pre-existing since cycle 2, noted, not fixed here).
- **Disk**: 54 GB free at cycle close — BELOW the 55 GB
  floor. Nothing was downloaded this cycle; source-only
  work, /tmp harness binaries removed.

# Verification record — Linkpoint Linux, mirror cycle 20 (Dec 1, 2026)

## 1. What landed

U-64 in-viewer account creation (design §14 U-64): the Linux C ABI
contract + parameters + harness, mirroring Windows loop session
175's WinUI 3 shell spec (`hidden_files/u64-account-creation-
spec.md`, 675 lines, §§0–14 — read in full this cycle) translated
to Linux parameters. Design §14 U-64
(`NEW-VERSION-DESIGN.md:3555–3623`) re-read this cycle.

- `include/linkpoint_base.h`: U-64 section — the four URL constants
  (`LP_JOIN_URL` `https://join.secondlife.com/`,
  `LP_JOIN_TOS_URL` `https://lindenlab.com/tos`, `LP_JOIN_TC_URL`
  `https://lindenlab.com/legal/second-life-terms-and-conditions`,
  `LP_JOIN_PRIVACY_URL` `https://lindenlab.com/privacy`); the
  bridge prefix `LP_JOIN_BRIDGE_PREFIX`
  `secondlife:///app/floaterjoin/`; modal constants 1024×768 and
  dim 0.8f; `LpJoinAction` (NONE / CLOSE / TOS / TC / PRIVACY /
  JOIN / IGNORED / REJECTED); `LpJoinPrefill` (username + password,
  256-byte buffers, form fields ONLY — no storage symbol, no log
  symbol); `lp_is_second_life_login_server` (the system-grid gate,
  oracle base `Login.kt:139–143`); `lp_join_action_parse`
  (split-then-decode, `join` requires exactly two segments, unknown
  actions ignored, case-sensitive, verbatim username, no-log).
  Decision D-U64-L1 recorded: the URL constants + parser + gate
  live in commonMain as pure functions (the design left "core vs
  shell" open; this chunk decides commonMain for the pure parts,
  shell for the web frame / modal / prefill application); the
  C-ABI claim session owns the freeze.
- `tools/linkpoint_base_stub.cpp`: the pure gate + parser computed
  by the stub (same standing as the camera presets and the LOD
  resolver); no web frame, no modal, no session in the stub.
- `tools/account_creation_harness.cpp` (new) + CMake target
  `account_creation_harness`.
- `docs/U64-ACCOUNT-CREATION-PARAMETERS.md` (new): Qt 6 consumption
  (LINKS row, JOIN modal `QDialog`, Qt WebEngine where available
  else system-browser fallback — D-U64-L2, record which, never fake
  one — scheme interceptor, ToS/T&C/Privacy sheets, credential
  prefill, keyboard-first, resizable window, XDG config: no new
  key), control map, state machine, vectors T1–T20, corrections
  K-U64-1–5, gaps G-U64-1–12 + Linux gaps G-U64-L1–L3, live legs
  L1–L4.

Deliberately NOT declared: no `lp_grid_create_account` reuse
(K-U64-2 — the offline-grid feature, not the Linden web join);
no Registration API symbols (not the viewer path, never build);
no forgot-password URL symbol (G-U64-1, unpinned — spec-only);
no web-view / renderer symbols (pure shell); no stored-password
symbols (K-U64-4 — remember-password has no M2 effect); no
login-call symbol (existing `lp_login` path unchanged); no
onboarding symbol (U-56 handoff via `firstLogin`, G-U64-10).

## 2. New harness — VERIFIED

`account_creation_harness` compiles clean (g++ -std=c++17
-Wall -Wextra, zero warnings) and runs, all 72 stub checks pass:
constants 7 (four URLs, bridge prefix, 1024×768, dim 0.8); gate
17 (T13 six hosts + bare domains, join.secondlife.com subdomain,
case-insensitive host, port stripped, scheme-less tolerated, NULL /
empty / local OpenSim / secondlife.com.evil.example); parser
actions T1–T4 (close/tos/tc/privacy, prefill untouched); join
T5 (Ruth Resident), T6 (%2F stays inside the segment, b/c),
T14 (ruth.resident verbatim, p@ss!), G-U64-6 (user/name);
rejections T7/T8/T8b/T15/T16 (one / zero / bare / three segments /
empty username — prefill untouched each time); ignored / not
intercepted T9–T12 (unknown → IGNORED, https URL → NONE,
secondlife:///app/other → NONE, FloaterJoin → NONE, Close →
IGNORED, NULL URL → NONE, bare prefix → IGNORED); edge cases
G-U64-L2 (join/user/ → JOIN, empty password), G-U64-L3
(close/extra → CLOSE), JOIN with NULL prefill → REJECTED, close
with NULL prefill → CLOSE, '+' literal, invalid %zz literal;
T17 LINKS-row gating via the gate predicate (OSgrid absent,
Agni present, custom absent). The harness NEVER prints a
password — password checks compare strcmp() results only.
Local OpenSim answers on `http://127.0.0.1:9000/` (HTTP 404 =
grid listening; grid was UP at cycle start, no restore needed);
nothing downloaded, /tmp harness binaries removed.

## 3. Prior harnesses re-run after the stub change — VERIFIED

All seventeen prior harnesses compile clean (g++ -std=c++17
-Wall -Wextra, zero warnings) and run, every call failing
honestly as base_not_linked: e1_light 13, e3_light 14,
u60_text_mode 29, eviction 28, camera 73, camera_floater 36,
light_fade 29, macro 22, voice_gate 14, mesh_lod 47, lod_ui
54, teleport 32, teleport_ui 63, u62_voice_moderation 105,
e3_remainder 55 [ok] checks; login + animesh use a different
output format (no [ok] markers) but both ran rc 0 and reported
base_not_linked honestly. The macro harness's 7 "FAILED"
strings are the expected MacroOutcome.FAILED enum values on
[ok] lines, the teleport harness's 4 are the FAILED phase
name on [ok] lines, and the teleport_ui harness's 9 are the
word FAILED in [ok] check names — verified by grep, zero
real failures anywhere.

## 4. Live leg (not claimed)

No live join leg is claimed: the base has NO exported C ABI
yet (no @CName exports, no `.so`), there is no Qt 6 on this
VM, and the header remains a documented target contract the
base-side export must satisfy; the harness proves only the
pure gate + parser vs the stub, never a live leg. No live
join against join.secondlife.com was attempted (a real
account creation is JOE-GATED, spec §11.6). The live legs
(L1 modal on Joe's PC + log grep for the test password, L2
WebEngine-missing fallback, L3 offline RETRY, L4 live-grid
gate) wait on the `.so` link + a Qt 6 machine (+ Joe for L4).

## 5. Not verified (pending, labelled in code and docs)

- **Qt 6 build** (LoginDialog LINKS row, JOIN modal `QDialog`,
  `QWebEngineView` frame + `QWebEngineUrlSchemeHandler`
  interceptor, ToS/T&C/Privacy sheets): no Qt 6 on this VM.
- **Base `.so` link**: the base exports no C ABI yet (no
  @CName exports, no `.so`) — the header is a documented
  target contract the base-side export must satisfy.
- **Live legs L1–L4** (see §4): wait on the `.so` link + a
  Qt 6 machine (+ Joe for L4).
- **Forgot-password URL** (G-U64-1): unpinned; the button is
  spec-only until pinned from the official viewer.
- **ToS age floor** (G-U64-2): unverified; landing chunk
  checks the live ToS page.
- **animesh_harness.cpp still has NO CMake target**
  (pre-existing since cycle 2, noted, not fixed here).
- **Disk**: 54 GB free at cycle close — BELOW the 55 GB
  floor. Nothing was downloaded this cycle; source-only
  work, /tmp harness binaries removed.

# Verification record — Linkpoint Linux, mirror cycle 22 (Dec 1, 2026)

## 1. What landed

U-67 recording-consent privacy flag (design §14 U-67): the Linux C ABI
contract + parameters + harness, mirroring Windows loop session 178's
WinUI 3 shell spec (`hidden_files/u67-recording-consent-spec.md`, 660
lines, §§0–14 — read in full this cycle) translated to Linux
parameters. Design §14 U-67 survey passage
(`NEW-VERSION-DESIGN.md:3056–3110`) re-read this cycle. Shared-core
result: NO base work — U-67 has no base-side landing yet (base remote
f16bce33 is the U-63 i18n claim only); the spec consumes B8.17 C-ABI
names (0 new names from this spec, freeze 152 stands).

- `include/linkpoint_base.h`: U-67 section — `LpStatus
  lp_set_recording_consent(int consent)` (the B8.17 action; consent 1
  = include me, 0 = opted out; last-write-wins; LP_NOT_LINKED with no
  session — the header's no-session code, B8.17 names it
  LP_NOT_CONNECTED and the claim reconciles the name;
  LP_INVALID_ARGUMENT for anything but 0/1); `LpStatus
  lp_get_recording_consent(int* consent_out)` (the session-flag read,
  added by this chunk at the task's direction — the freeze owns the
  name; if the claim decides the get is shell-side state only, this
  header drops it); `int lp_nearby_json(char* out, size_t out_len)`
  (pre-existing base name, session-window spec §9.2 shape, first
  declaration in this header — the ride-home: `recording_consent`
  field per avatar object, present only when known, absent = unknown,
  self row only on SL until a channel exists); constants
  `LP_RECORDING_CONSENT_DEFAULT` 1, `LP_RECORDING_GREY` 0.3f,
  `LP_RECORDING_HONEST_LIMIT_SENTENCE` (verbatim T20),
  `LP_RECORDING_SCOPE_LINE` (both sentences verbatim). Freeze delta
  recorded, NOT decided: +1 action (B8.17, inside firm 152) +1 getter
  (this chunk) +1 getter declaration (pre-existing name).
  Decisions D-U67-L1–L4 recorded in the parameters doc (Qt 6 Settings
  PRIVACY section specified-not-built; per-account settings store
  under `~/.config/linkpoint/`, key `recording_consent`, no new
  filename invented; grey-shape rule is a Filament render-time rule,
  no Qt widget change; count pill + sentence are Qt 6 QLabels in the
  M3 Director panel / U-73 capture UI, count computed shell-side).
- `tools/linkpoint_base_stub.cpp`: setter validates purely
  (LP_INVALID_ARGUMENT for anything but 0/1) and otherwise returns
  LP_NOT_LINKED; getter echoes the default (1) and returns
  LP_NOT_LINKED — an echo, never a live flag; `lp_nearby_json`
  returns non-zero, no snapshot exists.
- `tools/u67_recording_consent_harness.cpp` (new) + CMake target
  `u67_recording_consent_harness`.
- `docs/U67-RECORDING-CONSENT-PARAMETERS.md` (new): Qt 6 consumption
  (Settings PRIVACY section + toggle + scope line, M2
  visible-but-disabled with the honest line, per-account store,
  count pill + honest-limit sentence, Filament capture-mode rule),
  control map, vectors T1–T20, corrections K-U67-1–10, gaps
  G-U67-1–12 + Linux gaps G-U67-L1–L3, open items O-U67-1–8, live
  legs L1–L3.

Deliberately NOT declared: no distribution / wire symbol (O-U67-1 —
carrier standard is Joe's call); no `lp_settings_capabilities_json`
getter (G-U67-L2 — the `"recording_consent"` capability-key rule is
recorded, not faked as a symbol); no capture / record symbol
(K-U67-10 — U-66/U-73 are separate chunks); no name-tag symbol; no
LSL surface (§6.6); no voice symbol (T9); no per-avatar render-mode
symbol (B8.7 — not a privacy flag); no `transcriptConsent` reuse
(K-U67-9); no grey-value symbol beyond the 0.3f constant (G-U67-1);
no capture-decision symbol (the override hangs off core's
`renderDecisionFor` — spec §7: 0 new names; the harness models the
ordering, it does not declare it).

## 2. New harness — VERIFIED

`u67_recording_consent_harness` compiles clean (g++ -std=c++17
-Wall -Wextra, zero warnings) and runs, all 44 stub checks pass:
constants 4 (default consent TRUE — K-U67-3; grey 0.3f; honest-limit
sentence verbatim T20; scope line both sentences); polarity table 3
(T1 fresh-install default, toggle ON → false, toggle OFF → true);
action + getter vs stub 6 (T2/T3 LP_NOT_LINKED, set(2)/set(-1)
LP_INVALID_ARGUMENT, get echoes default 1 + LP_NOT_LINKED, get(NULL)
LP_INVALID_ARGUMENT); login-push lifecycle model 7 (T4 no push
without a session; T5 exactly one push with stored false; T17
logout clears the session flag, store persists, next login
re-pushes; stored default true still pushed once); nearby ride-home
+ count 9 (T6 fixture 4 avatars — total 4, opted_out 1, unknown 2,
consented 1; T14 refresh count follows the snapshot, 2 opted out;
T15 pill text "3 opted out nearby"; T19/D-U67-9 self-row-only —
opted_out 0, unknown 1; lp_nearby_json non-zero vs stub, NULL/0
fails honestly); grey-shape ordering model 13 (T7 unknown → FULL;
T13 capture + opted out → SILHOUETTE, + muted → HIDDEN, SELF opted
out → FULL, live view → FULL, consented → FULL, muted + consented →
HIDDEN; T8 name tag suppressed in capture only; T10 attachments
greyed; T11 bubbles stay; T8 live frame clean; T9 voice untouched;
T18 RLVa no interaction; T16 scope line grid-independent; T12 grey
pin 0.3f). The count and the decision are harness-local reference
models of shell / core-internal rules with no C-ABI symbol of their
own — a model passing proves the harness's reading of the spec, not
a live core. No live recording leg is claimed (U-73 capture does not
exist yet).

## 3. Prior harnesses re-run after the stub change — VERIFIED

All eighteen prior harnesses compile clean (g++ -std=c++17
-Wall -Wextra, zero warnings) and run, every call failing
honestly as base_not_linked: e1_light 13, e3_light 14,
u60_text_mode 29, eviction 28, camera 73, camera_floater 36,
light_fade 29, macro 22, voice_gate 14, mesh_lod 47, lod_ui
54, teleport 32, teleport_ui 63, u62_voice_moderation 105,
e3_remainder 55, account_creation 72 [ok] checks; login +
animesh use a different output format (no [ok] markers) but
both ran rc 0 and reported base_not_linked honestly. The macro
harness's 7 "FAILED" strings are the expected
MacroOutcome.FAILED enum values on [ok] lines, the teleport
harness's 4 are the FAILED phase name on [ok] lines, and the
teleport_ui harness's 9 are the word FAILED in [ok] check names
— verified by grep, zero real failures anywhere. Local OpenSim
answers on `http://127.0.0.1:9000/` (HTTP 404 = grid listening;
grid was DOWN at the re-run check, restored once via
opensim-instance/ensure-running.sh, then 404); nothing
downloaded, /tmp harness binaries removed.

## 4. Live leg (not claimed)

No live recording leg is claimed: the base has NO exported C ABI
yet (no @CName exports, no `.so`), there is no Qt 6 on this VM,
U-73 capture does not exist yet, and the header remains a
documented target contract the base-side export must satisfy; the
harness proves only the action/getter/nearby call shapes + the
spec's T1–T20 vectors as models vs the stub, never a live leg.
The live legs (L1 OpenSim local half, L2 Agni local half —
JOE-GATED, L3 Qt 6 build on Joe's PC or a Qt 6 machine) wait on
the `.so` link + a live session (+ Joe for L2/L3). The
distribution leg is BLOCKED on SL/OpenSim alike, not Joe-gated.

## 5. Not verified (pending, labelled in code and docs)

- **Qt 6 build** (Settings PRIVACY section + toggle + scope line,
  count pill + sentence in the Director panel): no Qt 6 on this VM.
- **Base `.so` link**: the base exports no C ABI yet (no
  @CName exports, no `.so`) — the header is a documented
  target contract the base-side export must satisfy.
- **Live legs L1–L3** (see §4): wait on the `.so` link + a live
  session (+ Joe for L2/L3).
- **Grey4 exact value** (G-U67-1): unverified; re-pin at the claim
  (O-U67-4). **WolfViewer default** (G-U67-2): unpinned; do not
  assert parity. **Carrier standard** (O-U67-1): Joe's call.
  **`lp_settings_capabilities_json`** (G-U67-L2): not declared in
  this header; the claim owns that getter. **`lp_get_recording_
  consent`** (G-U67-L3): this chunk's addition; the claim owns the
  freeze.
- **animesh_harness.cpp still has NO CMake target**
  (pre-existing since cycle 2, noted, not fixed here).
- **Disk**: 54 GB free at cycle close — BELOW the 55 GB
  floor. Nothing was downloaded this cycle; source-only
  work, /tmp harness binaries removed.

# Verification record — Linkpoint Linux, mirror cycle 23 (Dec 1, 2026)

Mirror cycle 23. Target: U-68 movement prediction + remote
interpolation (design §14), mirroring Windows loop session 179's
WinUI 3 shell spec (`u68-motion-interpolation-spec.md`, §§0–14,
read in full) + design §14 U-68 survey passage
(`NEW-VERSION-DESIGN.md:2284–2330`, re-read). Shared core: NO base
work — U-68 has no base-side landing (no U-68 surface in base
commonMain, no queue home G-U68-9); base-seed untouched (U-63 in
flight there; Session 2 flag blocks base-seed ops). No WORK-QUEUE
claim. Disk 54 GB free — BELOW the 55 GB floor; source-only work,
nothing downloaded, /tmp harness binaries removed.

## 1. What landed

- U-68 C ABI contract in `include/linkpoint_base.h`: the five
  settings as `LpMotionSettings` with shipped defaults
  (VelocityInterpolate 1 / PingInterpolate 0 /
  InterpolationTime 3.0 / PhaseOut 1.0 /
  RegionCrossingInterpolationTime 1.0) + `LP_MOTION_PHYSICS_TIMESTEP`
  (1/45 s); phase-boundary predicates
  (`lp_motion_phase_is_full` / `_is_tapering` / `_is_stopped` —
  boundaries only, NEVER a taper curve, O-U68-4);
  `lp_motion_predict` (F340.1 formula with the half-step term);
  `lp_motion_ping_delay` / `lp_motion_ping_advance` (F340.4);
  `lp_motion_omega_rotation` (T9/T16); scope-guard predicates
  (`lp_motion_may_extrapolate`, `lp_motion_within_region_crossing`);
  2 getters (`lp_motion_settings_json`,
  `lp_motion_capabilities_json`) + 6 actions
  (`lp_motion_set_velocity_interpolate`,
  `lp_motion_set_ping_interpolate`,
  `lp_motion_set_interpolation_time`, `lp_motion_set_phase_out`,
  `lp_motion_set_region_crossing_time`, `lp_motion_tick` — takes
  NO `now` argument, D-U68-7). Freeze delta recorded, NOT decided:
  +2 getters +6 actions = +8 names → freeze 152 → 160
  (PROPOSED-ONLY); pure functions carry no freeze count, per this
  header's convention. Deliberately NOT declared: no
  snapshot-buffer / render-delay symbol (D-U68-2), no own-movement
  prediction symbol (D-U68-8), no sim-side
  VelocityInterpolateOn/Off send symbol until packet-capture
  verification lands (D-U68-7 / G-U68-5), no taper-curve symbol
  (O-U68-4), no engine/renderer symbol, no Time Dilation KPI feed
  (SimStats chunk's job), no Z-clamp symbol (O-U68-7), no
  extrapolation-state readout (D-U68-9), no camera-smoothing symbol
  (D-U68-10), no JSON-document setter (D-U68-6), no per-setting
  capabilities keys (D-U68-5).
- `docs/U68-MOTION-INTERPOLATION-PARAMETERS.md`: Qt 6 consumption
  (Settings GRAPHICS MOTION SMOOTHING sub-section, resizable
  window, keyboard-first Tab/Enter/Esc, XDG config, per-account
  file shape for M3 — NO file written in M2; control map + state
  machine + vectors T1–T20; gaps G-U68-1–12 + Linux gaps
  G-U68-L1–L3; decisions D-U68-1–10 + Linux decisions D-U68-L1–L3;
  live legs L1–L4).
- `tools/motion_interpolation_harness.cpp` + stub extension +
  CMake target. One stub validation fix during the cycle: the
  three time setters first used `!(seconds >= 0.0f)`, which passes
  +inf — changed to `!std::isfinite(seconds) || seconds < 0.0f`
  (negative / NaN / infinite all rejected, per spec §8).
- The header draft still has 0 `interpolat` hits before this
  cycle's section (spec §0); the freeze stands at 152 — this
  cycle's symbols are declared as a PROPOSED/TARGET contract (the
  header is a documented target contract the base-side export must
  satisfy; the base exports no C ABI yet), labelled so, never as
  landed.

## 2. New harness — VERIFIED

Command (from the repo root):

```
g++ -std=c++17 -Wall -Wextra -Iinclude tools/motion_interpolation_harness.cpp \
    tools/linkpoint_base_stub.cpp -o /tmp/motion_interpolation_harness
/tmp/motion_interpolation_harness
```

Compiles clean, zero warnings, exit 0. All 50 [ok] checks pass:
defaults 7 (incl. the struct holding 1/0/3/1/1 and PHYSICS_TIMESTEP
1/45); phase boundaries 11 (T11/T14 incl. inclusive 1.0 full and
3.0 stopped, custom 0.5/2.0 settings, taper band asserts boundaries
only); predict goldens 9 (T1 1.0, T2 2.488889 — NOT the naive 2.5,
T3 2.988889/4.0, T4 rest, T5 0.721528/2.75, T10 eff dt 0.008333 /
0.016667, T13 stop at 5.0, T14 no-call model); ping 3 (T6
0.058333/0.116667, T7 0.054167/0.108333, T8 advance 0.0); omega 2
(T9 2.0/1.5 rad, T16 rotation continues while translation stops);
scope guards 6 (T17 selected, T18 static, T19 dead circuit, guards
clear, T15 crossing 0.5/1.0 yes, 1.0001 no + 2 s model); T12/T20
models 2 (late turn lands in the taper; agent position never
predicted); session calls 10 (both getters rc 1, setters valid →
LP_NOT_LINKED, invalid → LP_INVALID_ARGUMENT incl. NaN/+inf,
tick → LP_NOT_LINKED, no `now` argument). The pure functions are
computed by the stub for real; every session call fails honestly
vs the stub. No live interpolation leg is claimed.

## 3. Prior harnesses re-run after the stub change — VERIFIED

All 19 prior harnesses compile clean (g++ -std=c++17 -Wall
-Wextra -Iinclude, zero warnings) and run, every call failing
honestly as base_not_linked. [ok] counts, identical to cycle 22:
e1_light 13, e3_light 14, u60_text_mode 29, eviction 28, camera 73,
camera_floater 36, light_fade 29, macro 22, voice_gate 14,
mesh_lod 47, lod_ui 54, teleport 32, teleport_ui 63,
u62_voice_moderation 105, e3_remainder 55, account_creation 72,
u67_recording_consent 44; login + animesh use a different output
format (no [ok] markers) but both ran rc 0 and reported
base_not_linked honestly. Macro's 7 / teleport's 4 /
teleport_ui's 9 "FAIL" strings are the expected enum/phase names
(counts match cycle 22 exactly; the macro lines are verbose
expected-outcome prints, the teleport_ui line is the card render
of the FAILED phase — none is a failed check; all three harnesses
exit 0). Local OpenSim answers on 127.0.0.1:9000 (HTTP 404 = grid
listening; grid was UP at cycle start, no restore needed); nothing
downloaded, /tmp harness binaries removed.

## 4. Live leg (not claimed)

L1 pure goldens vs the real `.so`, L2 session leg vs the local
OpenSim (settings round-trip, capabilities flip, setter
validation, one tick per frame, scope guards vs scripted
traffic), L3 Qt 6 build (Settings sub-section + per-account file
round-trip), L4 packet-capture verification of the sim-side
VelocityInterpolateOn/Off effect (G-U68-5/O-U68-5) — all wait on
the base C ABI export + a live session + the Filament 3D view
(M3) (+ a Qt 6 machine for L3). Until L4 lands the toggle drives
the client-side static only — never claimed otherwise.

## 5. Not verified (pending, labelled in code and docs)

- **Qt 6 build** (Settings GRAPHICS MOTION SMOOTHING sub-section
  + per-frame tick wiring): no Qt 6 on this VM.
- **Base `.so` link**: the base exports no C ABI yet (no
  @CName exports, no `.so`) — the header is a documented
  target contract the base-side export must satisfy.
- **Live legs L1–L4** (see §4): wait on the `.so` link + a live
  session (+ the Filament 3D view, M3).
- **Taper curve shape** (O-U68-4): boundaries pinned (T11); the
  curve between 1 s and 3 s is the core claim's pin. **Omega wire
  location + terse velocity unpacking** (G-U68-2/G-U68-3): owed at
  the claim. **Z-clamp height source + region-edge clip**
  (G-U68-10/G-U68-11, O-U68-7): owed. **`LP_NOT_CONNECTED` vs
  `LP_NOT_LINKED`** (G-U68-L3): the claim reconciles the name.
- **animesh_harness.cpp still has NO CMake target**
  (pre-existing since cycle 2, noted, not fixed here).
- **Disk**: 54 GB free at cycle close — BELOW the 55 GB
  floor. Nothing was downloaded this cycle; source-only
  work, /tmp harness binaries removed.
- **Edit slip, caught and fixed in-cycle:** the CMake edit
  briefly relabelled the cycle-22 U-67 block header as "U-68"
  (a one-word change in a comment, caught on `git diff` review
  before committing); the line was restored to "# U-67
  recording-consent privacy flag (design §14 U-67;" and the
  final diff carries no change to the U-67 block.

# Verification record — Linkpoint Linux, mirror cycle 24 (Dec 1, 2026)

Mirror cycle 24. Target: U-63 i18n — English / French /
Japanese UI (design §14). Shared core LANDED in
linkpoint-base remote main `b72d1104` (record `765ee1ff`,
local base-seed `821856c`, tree `e2d3b62e`, claim
`f16bce33`) — read-only reference; base-seed NOT touched
(U-64 in flight there, tree dirty; Session 2 flag blocks
base-seed ops). No WORK-QUEUE claim. Remote head at
cycle start (re-read fresh via gh_head.py):
`dddb197e96532813f7e9c9c1503d717db5fec3d7` (cycle-23
landing, unchanged); local HEAD `205dc53`, tree
`b5dee2c4`, working tree clean before this cycle.

## 1. What landed

- `include/linkpoint_base.h`, U-63 section: LpLanguagePreference
  struct (stored catalogue code, `"default"` = system,
  `language_is_public`, `purge_cache_on_next_startup`);
  constants `LP_LANGUAGE_DEFAULT_CODE` `"default"`,
  `LP_LANGUAGE_KEY_COUNT` 346,
  `LP_LANGUAGE_CODE_MAX` 32,
  `LP_LANGUAGE_SUPPORTED_COUNT` 3,
  `LP_LANGUAGE_PREFERENCE_FORMAT`
  `"# linkpoint-language-preference v1"`; pure functions
  `lp_language_normalize`, `lp_language_map_regional`,
  `lp_language_resolve` (ladder vs the shipped set {en,
  fr, ja}), `lp_language_grid_code` (first subtag, F335.3),
  `lp_language_string` (request -> en -> key, variables
  rendered with `{name}` placeholders INTACT for Qt-side
  substitution); session verbs `lp_language_get_preference`,
  `lp_language_set_preference`, `lp_language_update_agent_language`
  (POSTs `{language, language_is_public}` to the
  UpdateAgentLanguage cap), `lp_language_purge_flag`.
  Freeze delta recorded, NOT decided: +2 preference verbs
  +1 cap action +1 flag getter = +4 names -> freeze 160
  -> 164 (PROPOSED-ONLY); the five pure functions carry
  no freeze count, per this header's convention.
  Deliberately NOT declared: no re-translation symbol
  (fr/ja consumed as shipped, D63.5); no
  appearance-parameter-name symbol, no EventQueue
  error-string symbol, no German catalogue symbol (all
  follow-ups); no native-name symbol; no per-shell
  catalogue symbol; no locale-seam symbol; no separate
  purge-clear symbol (the flag clears through
  set_preference); no `lp_language_available` getter.
- `docs/U63-I18N-PARAMETERS.md`: the 346-key inventory
  by prefix (counted from StringKeys.kt this cycle:
  settings 75, chrome 34, world 28, screen 22, session
  17, offlinegrid 17, common 17, login 16, teleport 11,
  parcel 10, chat 10, notices 9, friends 9, map 8,
  inventory 8, transactions 7, outfits 7, groups 7,
  objects 6, diagnostics 6, gridconsole 5, mutelist 4,
  gesture 4, group 3, camera 3, profile 2, search 1);
  the v1 preference format + tolerant parse rules; the
  resolve ladder + regional mapping (F335.1, scripts
  never swapped); the cap POST (WANTED 28 -> 29, three
  trigger points); the purge flag (EXT-8308, set by a
  RESOLVED-language change); the routed-notice side
  finding (notices render in the resolved language);
  Qt 6 consumption (.ts catalogue generated from the
  core inventory, Settings language picker with native
  names + "System Match" first, live re-render on
  change, `language_is_public` checkbox, XDG
  per-account file
  `~/.config/linkpoint/<account>/language.conf`,
  `QLocale::system().bcp47Name()` with LANG fallback,
  call-site `{name}` substitution via QString::arg);
  gaps G-U63-1–5 (carried) + Linux gaps G-U63-L1–L4;
  open items O-U63-1–4; decisions D-U63-L1–L10; live
  legs L1–L4.
- `tools/i18n_harness.cpp` + stub extension + CMake target.
  One in-cycle correction, kept on record: the first
  harness ported three core-test vectors (pt-PT ->
  pt-BR, pt-BR-x -> pt-BR) against the C function
  directly, but the C contract resolves against the
  shipped set {en, fr, ja} — pt-BR is not in it, so
  the correct C result is `en`. The expectations were
  fixed to `en` and the wider-set steps moved into a
  harness model with the core test's available sets
  (D-U63-L2). The stub was right; the harness was wrong.
- Push-route note: the brief's pusher path
  `~/workspace/linkpoint-repos-work/push/api_push_generic.py`
  does not exist — the generic pusher lives at
  `~/workspace/linkpoint-design-work/push/api_push_generic.py`
  (GH_REPO_NAME=linkpoint-linux, bare name), and
  gh_head.py lives at
  `~/workspace/ktheme-improvement/gh_head.py`. Both
  worked as documented this cycle.

## 2. New harness — VERIFIED

Command (from the repo root):

```
g++ -std=c++17 -Wall -Wextra -Iinclude tools/i18n_harness.cpp \
    tools/linkpoint_base_stub.cpp -o /tmp/i18n_harness
/tmp/i18n_harness
```

Output (tail):

```
  [ok] purge_flag(NULL) is LP_INVALID_ARGUMENT
  [ok] model POST body for resolved ja: language=ja, public=1
  [ok] model POST body for resolved fr: language=fr, public=0
  [ok] model three POST trigger points share one body shape
i18n_harness: all stub checks passed (resolver goldens, fallback + preference + POST models, no live i18n leg claimed)
```

Exit 0, zero warnings. 99 stub checks pass: constants 5;
normalize 12; regional mapping 14; resolve 23 (16 against
the shipped set + 5 wider-set model vectors + 2 NULL
failures — the wider-set model reuses
lp_language_map_regional and reimplements the ladder
with the core test's available sets); grid code 7;
string-vs-stub 5 (rc 1, sentinel intact, NULLs);
fallback model 9 (verbatim fr/ja for chat.send_message
and camera.preset.not_found, de -> en, unknown key ->
key, `{name}` substitution en/fr/ja); preference-format
model 10; session calls 11; POST-body model 3. No fr/ja
text is invented anywhere — every fr/ja string in the
harness is copied verbatim from StringsTable.kt /
StringKeys.kt. No live i18n leg is claimed.

## 3. Prior harnesses re-run after the stub change — VERIFIED

All twenty prior harnesses compile clean (g++
-std=c++17 -Wall -Wextra -Iinclude, zero warnings) and
run, every call failing honestly as base_not_linked.
[ok] counts, identical to cycle 23:

e1_light 13, e3_light 14, u60_text_mode 29, eviction 28,
camera 73, camera_floater 36, light_fade 29, macro 22,
voice_gate 14, mesh_lod 47, lod_ui 54, teleport 32,
teleport_ui 63, u62_voice_moderation 105, e3_remainder
55, account_creation 72, u67_recording_consent 44,
motion_interpolation 50; login + animesh ran rc 0 and
reported base_not_linked honestly (different output
format, no [ok] markers). Zero `[FAIL]` markers in any
harness (the macro / teleport / teleport_ui bare "FAIL"
strings are the expected enum/phase names on [ok]
lines, as in cycle 23). Local OpenSim answers on
127.0.0.1:9000 (HTTP 404 = grid listening; grid was UP
at cycle start, no restore needed); nothing downloaded,
/tmp harness binaries removed.

## 4. Live leg (not claimed)

- **Qt 6 build** (Settings language picker + .ts -> .qm
  load + live re-render): no Qt 6 on this VM.
- **Base `.so` link**: the base exports no C ABI yet (no
  @CName exports, no `.so`) — the header is a documented
  target contract the base-side export must satisfy.
- **Live legs L1–L4** (see the parameters doc §14): wait
  on the `.so` link + a live session (+ a Qt 6 machine
  for L2, Joe for the Agni leg L3, native-speaker review
  for L4). The core proved the cap POST live against the
  local OpenSim; the Linux leg re-proves it through the
  C ABI once the `.so` links.

## 5. Not verified (pending, labelled in code and docs)

- **Qt 6 build** (Settings picker, .ts catalogue,
  `.qm` fallback, live re-render): no Qt 6 on this VM.
- **Base `.so` link**: the base exports no C ABI yet.
- **Live legs L1–L4** (see §4).
- **fr/ja first-pass** (G-U63-1): native-speaker review
  owed before release; the shells consume them as
  shipped.
- **Apple locale actual** (G-U63-2): UNVERIFIED-ON-APPLE
  (core side).
- **Qt-layer placeholder-parity check** (G-U63-L2) and
  **`.qm` fallback** (G-U63-L3): specified, not probed.
- **`QLocale::system().bcp47Name()`** (G-U63-L4):
  assumed, unverified on this VM.
- **animesh_harness.cpp still has NO CMake target**
  (pre-existing since cycle 2, noted, not fixed here).
- **Disk**: 54 GB free at cycle close — BELOW the 55 GB
  floor. Nothing was downloaded this cycle; source-only
  work, /tmp harness binaries removed.
- **Pusher path**: the brief's
  `linkpoint-repos-work/push/api_push_generic.py` does
  not exist; the working pusher is
  `linkpoint-design-work/push/api_push_generic.py`
  (see §1).

# Verification record — Linkpoint Linux, mirror cycle 25 (Dec 1, 2026)

Spot shadows (design §6, E-3 remainder), landed in
Linkpoint-Android remote main 5c28af5b (local 22095e8;
sessions 241/242 COMPLETE ~04:10 CST Dec 1, 2026). Disk: 54
GB free at cycle start and at cycle end — BELOW the 55 GB
floor; source-only work, nothing downloaded, /tmp harness
binaries removed after the runs.

## 1. What landed

- `include/linkpoint_base.h`, spot-shadows section (after
  `lp_sync_lights_applied`): constants `LP_SPOT_SHADOW_MAX`
  2, `LP_SPOT_SHADOW_DETAIL_MIN` 2,
  `LP_SHADOW_DETAIL_DEFAULT` 2, level constants
  `LP_SHADOW_DETAIL_NONE` 0 / `SUN_MOON` 1 /
  `SUN_MOON_PROJECTORS` 2, `LP_SPOT_SHADOW_MIN_DISTANCE`
  0.001f; pure functions `lp_spot_shadow_priority`
  (projected-area proxy `(radius/distance)²` at the
  doubly-offset eval point `position + direction × radius −
  cameraAt × radius`, `llvovolume.cpp:3342–3350`) and
  `lp_spot_shadow_select` (spots only, top 2, gate ≥ 2,
  stable sort, ties keep input order); session verbs
  `lp_shadow_detail_get` / `lp_shadow_detail_set` (rejects
  outside 0..2 — the Android `Prefs` setter coerces instead;
  the Qt shell only ever offers 0/1/2, D-SS-L1) and
  `lp_sync_lights_set_shadow` / `lp_sync_lights_shadow`
  (the applied-shadow flag on the sync state; a slot flip
  rebuilds the entity — Filament 1.53.4 has no
  `setCastShadows`, only `Builder.castShadows` — so the
  shadow SNAPS, no `PROJECTOR_SHADOW_FADE` cross-fade).
  Deliberately NOT declared: no projection-texture / focus /
  ambiance application (projector pass is next), no
  sun-shadow symbol (4 splits, separate/later), no Filament
  implementation symbol, no shadow-map resolution symbol
  (screen width × `RenderShadowResolutionScale`, no fixed
  1024/2048), no cross-fade symbol, no cube-snapshot symbol.
- `LpFilamentLightSpec` gains `radius` (after `falloff`,
  mirroring the Android field order) — Android session 241
  added it for the priority; the Linux mirror carried no
  radius field before this section. The resolver fills it
  from `LpLightParams.radius`. The E-3 remainder section's
  old "no spot-shadow symbol" note now points at the new
  section (same treatment as the cycle-12 fade note).
- `docs/SPOT-SHADOWS-PARAMETERS.md`: the model (gate,
  priority, spots-only, ties, camAt from the lookAt target,
  caster/receiver flags, cost), Qt 6 consumption (Settings
  → Graphics radio rows with the viewer labels, `~/.config/
  linkpoint/linkpoint.conf` key `Graphics/shadow_detail`,
  renderer wiring specified not built), the 12 vectors,
  traps, gaps G-SS-1–7, open O-SS-1–2, decisions
  D-SS-L1–L4, live legs L1–L3.
- `tools/spot_shadow_harness.cpp` + stub extension + CMake
  target.

## 2. New harness — VERIFIED

Command (from the repo root):

```
g++ -std=c++17 -Wall -Wextra -Iinclude tools/spot_shadow_harness.cpp \
    tools/linkpoint_base_stub.cpp -o /tmp/spot_shadow_harness
/tmp/spot_shadow_harness
```

Output (tail):

```
priority(double offset): towards=0.058824 sideways=0.040000 away=0.027027 (expect 4/68, 0.04, 4/148)
priority(camera on eval point) = 25000000.0 (expect ~25000000)
lp_shadow_detail_get: rc=1 detail=2 (expect LP_NOT_LINKED, echo 2)
spot shadows: base_not_linked (stub) — pure selection proven against the Android goldens, no live link claimed
spot_shadow_harness: all stub checks passed
```

Exit 0, zero warnings. 51 stub checks pass: constants 7;
gate G1–G2 4; spots-only/cap/empty S1–S2/E1 4; priority
P1–P5 9 (golden 1.0, near > far + select, big > small,
double-offset 4/68 / 0.04 / 4/148 + select, ties keep
input order); zero-radius Z1 2; camera-on-eval F1 2
(finite, 25,000,000 ± 10); argument errors 11 (priority
NULLs + point = 0, select NULLs / negative count / NULL
camera / capacity 1 with 2 winners fails, gate-off with
capacity 0 succeeds); shadow-detail session calls 7 (get
echoes default 2 with LP_NOT_LINKED, set 2/0
LP_NOT_LINKED, set 3/−1 LP_INVALID_ARGUMENT); sync
shadow-flag calls 4 (NULL sync rc 1, out untouched);
resolver radius carry-through 3 (radius 10 point,
falloff still 15, radius 5 spot). The pure functions are
computed by the stub for real, following the LOD / fade /
candela precedent — the session calls fail honestly. No
live shadow leg is claimed.

## 3. Prior harnesses re-run after the stub change — VERIFIED

All twenty-one prior harnesses compile clean (g++
-std=c++17 -Wall -Wextra -Iinclude, zero warnings) and
run, every call failing honestly as base_not_linked.
[ok] counts, identical to cycle 24:

e1_light 13, e3_light 14, u60_text_mode 29, eviction 28,
camera 73, camera_floater 36, light_fade 29, macro 22,
voice_gate 14, mesh_lod 47, lod_ui 54, teleport 32,
teleport_ui 63, u62_voice_moderation 105, e3_remainder
55, account_creation 72, u67_recording_consent 44,
motion_interpolation 50, i18n 99; login + animesh ran rc 0 and
reported base_not_linked honestly (different output
format, no [ok] markers). Zero `[FAIL]` markers in any
harness. The e3_remainder count (55) is unchanged by the
new `radius` field on `LpFilamentLightSpec` — the resolver
still produces the same specs, now with radius filled.
Local OpenSim answers on 127.0.0.1:9000 (HTTP 404 = grid
listening; grid was UP at cycle start, no restore needed);
nothing downloaded, /tmp harness binaries removed.

## 4. Live leg (not claimed)

- **Qt 6 build** (Settings shadow-detail radio group +
  syncLights shadow-slot wiring + caster/receiver flips):
  no Qt 6 on this VM.
- **Base `.so` link**: the base exports no C ABI yet (no
  @CName exports, no `.so`) — the header is a documented
  target contract the base-side export must satisfy.
- **Live legs L1–L3** (see the parameters doc §9): wait
  on the `.so` link + scripted traffic (OpenSim sends no
  `PARAMS_LIGHT` in normal traffic) + the Filament 3D view.
  The Android trunk proved the 12 vectors in
  `SpotShadowTest`; the Linux leg re-proves selection +
  snap + teardown through the C ABI once the `.so` links.

## 5. Not verified (pending, labelled in code and docs)

- **Qt 6 build** (Settings radio group, renderer wiring,
  caster/receiver flips): no Qt 6 on this VM.
- **Base `.so` link**: the base exports no C ABI yet.
- **Live legs L1–L3** (see §4).
- **Sun shadows** (4 splits, G-SS-4): separate chunk; level
  1 stays a no-op until then.
- **Projection texture / focus / ambiance** (G-SS-5): the
  projector pass is the next chunk.
- **HUD lights indistinguishable** (G-SS-6): carried from
  E-3; no attach-point decode in the trunk.
- **animesh_harness.cpp still has NO CMake target**
  (pre-existing since cycle 2, noted, not fixed here).
- **Disk**: 54 GB free at cycle close — BELOW the 55 GB
  floor. Nothing was downloaded this cycle; source-only
  work, /tmp harness binaries removed.
- **Pusher path**: the brief's
  `linkpoint-repos-work/push/api_push_generic.py` does
  not exist; the working pusher is
  `linkpoint-design-work/push/api_push_generic.py`
  (see §1).

# Verification record — Linkpoint Linux, mirror cycle 26 (Dec 1, 2026)

## 1. What landed

U-64 in-viewer account creation CORRECTIONS + forgot-password
(design §14 U-64): the Linux C ABI contract corrected against
core `JoinFlow.kt` / `JoinFlowTest.kt` as landed in
linkpoint-base remote main `0f915818` (tree `002f389d`; record
commit `cad23e48`, core commit `0f915818`, landing record
`docs/WORK-QUEUE.md:2297`). Local base-seed `c9086b2` carries
the IDENTICAL tree hash `002f389d` — a content-addressed
cross-check that the local files ARE the remote-`0f915818`
content. The browser raw fetch 404'd on the guessed
`core/login/JoinFlow.kt` path (the real path is
`src/commonMain/kotlin/app/linkpoint/core/login/JoinFlow.kt`)
and the GitHub API fetch 403'd, so no remote read completed;
the tree-hash equality is the pin, and it is recorded as such.
Base-seed untouched (U-65 in flight there; the Windows-loop
Session 2 flag still blocks base-seed ops).

- `include/linkpoint_base.h`: U-64 section corrected —
  `LP_FORGOT_PASSWORD_URL`
  `http://secondlife.com/account/request.php` (http as shipped,
  verbatim — never upgraded to https by the contract;
  G-U64-1 CLOSED); `lp_is_forgot_password_available`
  (same system-grid gate as account creation) +
  `lp_forgot_password_url()` getter (external browser only,
  never a floater symbol); `LpJoinPrefill` gains
  `remember_name` / `remember_password` (filled 1 by every
  JOIN parse — `CredentialPrefill` parity, D-U64-L6; carried,
  not honoured — remember-password still has no M2 effect,
  K-U64-4); `lp_join_action_parse` doc rewritten core-faithful
  (scheme case-insensitive, path/action case-sensitive,
  query/fragment stripped before matching, empty segments
  dropped, malformed `%` rejects the parse, `join` needs
  username + password with further segments ignored, BLANK
  username / EMPTY password REFUSED per core D64.3 —
  D-U64-L3/L5); `LpLoginFailure` +
  `lp_login_describe_failure` pure function in the login
  section (D64.6 — eight known reasons verbatim from
  `Login.kt` REASONS, unknown reason surfaces the grid's
  message verbatim with code `login_failed`, grid message
  rides along, `mfa_required` exactly for `mfa_challenge` /
  `mfa_failure`; D-U64-L7). The DELIBERATELY NOT DECLARED
  section drops the forgot-password bullet and records the
  carried-but-dropped remember-password flag.
- `tools/linkpoint_base_stub.cpp`: strict percent-decoding
  (malformed `%` → error, never literal), core-faithful
  parser (case-insensitive scheme, query/fragment strip,
  empty-segment filter, extras ignored, D64.3 refusals,
  remember flags = 1 on JOIN), forgot-password gate +
  getter, `lp_login_describe_failure` computed for real
  from the eight-entry REASONS table.
- `tools/account_creation_harness.cpp`: JoinFlowTest J1–J15
  mirrored (see §2); cycle-20 T1–T20 vectors re-run with the
  corrections (T15 now a JOIN, G-U64-L2 replaced by D64.3
  vectors, malformed-`%`-literal check removed).
- `docs/U64-ACCOUNT-CREATION-PARAMETERS.md`: living doc
  updated in place (§1, §2.1, §2.6 step 4, §2.7, §3 table,
  §4 decisions D-U64-L3–L7, §5 gaps G-U64-1/G-U64-5 CLOSED,
  G-U64-L2 SUPERSEDED, G-U64-L3 confirmed, G-U64-3 mapping
  pinned, §6 live leg L5) + new §8 cycle-26 corrections
  record. The cycle-20 record below stands untouched as
  history.

Deliberately NOT declared (unchanged in kind): no
`lp_grid_create_account` reuse (K-U64-2); no Registration API
symbols; no web-view / renderer symbols; no stored-password
symbols (the flag is carried, not honoured); no login-call
symbol (existing `lp_login` path unchanged); no onboarding
symbol (U-56 handoff via `firstLogin`, G-U64-10). No live
join leg is claimed: creating a Linden account is Joe-gated,
no agent ever attempts it.

## 2. New harness — VERIFIED

`account_creation_harness` compiles clean (g++ -std=c++17
-Wall -Wextra, zero warnings) and runs, all 114 stub checks
pass (was 72 in cycle 20): constants 9 (five URLs, bridge
prefix, 1024×768, dim 0.8, forgot-password getter); gate 17
(T13 six hosts + bare domains, join.secondlife.com subdomain,
case-insensitive host, port stripped, scheme-less tolerated,
NULL / empty / local OpenSim / secondlife.com.evil.example);
forgot-password gate 6 (J4: Agni/Aditi offered, OSgrid/MOCK/
local-OpenSim/custom not); parser actions T1–T4 (close/tos/
tc/privacy, prefill untouched); join T5 (Ruth Resident +
remember flags 1/1), T6 (%2F stays inside the segment, b/c),
T14 (ruth.resident verbatim, p@ss!), G-U64-6 (user/name);
rejections T7/T8/T8b/T16 (one / zero / bare / empty username
— prefill untouched each time); corrected T15 + J7
(join/a/b/c and join/jane/pass/extra/segments are JOINs of
the first two segments); D64.3 vectors (join/user/ and
join/jane/ REJECTED for empty password; join/%20/pass
REJECTED for blank username; join/user/%20 is a JOIN with
password " "); J9 malformed escapes (p%zz, p%2, ja%ne all
REJECTED); J12 query/fragment (close?x=1, close#frag,
join/jane/pass?next=/x); scheme case-insensitivity
(SECONDLIFE/SecondLife parse; two-slash form NOT
intercepted; bare secondlife:/// NOT intercepted); ignored /
not intercepted T9–T12 (unknown → IGNORED, https URL →
NONE, secondlife:///app/other → NONE, FloaterJoin → NONE,
Close → IGNORED, NULL URL → NONE, bare prefix → IGNORED);
edge cases G-U64-L3 (close/extra → CLOSE), JOIN with NULL
prefill → REJECTED, close with NULL prefill → CLOSE, '+'
literal in path segments; J15 describe-failure (unknown
'not_verified' → login_failed + grid message verbatim;
known 'key' → bad_credentials + curated message with grid
message riding along; all eight known reasons incl. the
two mfa_required flags; unknown + blank/missing grid message
→ 'Login failed'; NULL reason → ''; NULL out → error);
T17 LINKS-row gating via the gate predicate (OSgrid absent,
Agni present, custom absent). The harness NEVER prints a
password — password checks compare strcmp() results only.
Local OpenSim answers on `http://127.0.0.1:9000/` (HTTP 404 =
grid listening; grid was UP at cycle start, no restore needed);
nothing downloaded, /tmp harness binaries removed.

Honest limit, recorded: JoinFlowTest J13 (no-log toString)
is covered by inspection only — C has no toString and no log
symbol exists for the prefill. J14 (prefill → normal login
request, `$1$`+MD5 with 16-char truncation on SL servers
only) is covered by the login contract's documented
hashPassword rule (cycle 1); no C-ABI hash symbol exists to
re-prove it through this harness.

## 3. Prior harnesses re-run after the stub change — VERIFIED

All twenty-one prior harnesses compile clean (g++ -std=c++17
-Wall -Wextra, zero warnings) and run, every call failing
honestly as base_not_linked (the spot-shadow count below is
this cycle's grep of `[ok]` lines; cycle 25 reported 51
checks — no spot-shadow file was touched this cycle, the
difference is counting method, not behaviour): e1_light 13,
e3_light 14, u60_text_mode 29, eviction 28, camera 73,
camera_floater 36, light_fade 29, macro 22, voice_gate 14,
mesh_lod 47, lod_ui 54, teleport 32, teleport_ui 63,
u62_voice_moderation 105, e3_remainder 55,
u67_recording_consent 44, motion_interpolation 50, i18n 99,
spot_shadow 53; login + animesh ran rc 0 base_not_linked
(different output format). Zero [FAIL] markers in any
harness: the macro harness's 7 "FAILED" strings are the
expected MacroOutcome.FAILED enum values on [ok] lines, and
the teleport / teleport_ui "FAIL" strings are the expected
phase-FAILED / failure names on [ok] lines (grep-verified
this cycle).

## 4. Live leg (not claimed)

- **Qt 6 build** (LINKS row, JOIN modal `QDialog`,
  `QWebEngineView` frame + scheme interceptor, ToS/T&C/
  Privacy sheets, FORGOT PASSWORD? external-browser open):
  no Qt 6 on this VM.
- **Base `.so` link**: the base exports no C ABI yet (no
  @CName exports, no `.so`) — the header is a documented
  target contract the base-side export must satisfy.
- **Live legs L1–L5** (see the parameters doc §6): wait
  on the `.so` link + a Qt 6 machine (+ Joe for L4; L5 rides
  L1 — the external-browser open of the pinned URL).

## 5. Not verified (pending, labelled in code and docs)

- **Qt 6 build** (see §4).
- **Base `.so` link**: the base exports no C ABI yet.
- **Live legs L1–L5** (see §4).
- **ToS age floor** (G-U64-2): unverified; landing chunk
  checks the live ToS page.
- **Unverified-account reason** (G-U64-3): the describe-
  failure RULE is pinned, but what reason Linden actually
  returns for an unverified account is still unpinned — if
  it reports under `key`, the user sees the generic
  bad-credentials text.
- **J14 login-hash re-proof**: no C-ABI hash symbol exists;
  the `$1$`+MD5 / 16-char-truncation rule is covered by the
  login contract's documentation only.
- **Remote pin gap**: no browser raw/API read of remote main
  `0f915818` completed (raw 404 on the guessed path, API
  403); the pin rests on the tree-hash equality (`002f389d`
  in the landing record == local `c9086b2`'s tree).
- **animesh_harness.cpp still has NO CMake target**
  (pre-existing since cycle 2, noted, not fixed here).
- **Disk**: 54 GB free at cycle start and close — BELOW the
  55 GB floor. Nothing was downloaded this cycle; source-only
  work, /tmp harness binaries removed.
- **Pusher path**: the brief's
  `linkpoint-repos-work/push/api_push_generic.py` does
  not exist; the working pusher is
  `linkpoint-design-work/push/api_push_generic.py`
  (see §1).

# Verification record — Linkpoint Linux, mirror cycle 27 (Dec 1, 2026)

## 1. What landed

U-63 LANGUAGE section — Settings · LANGUAGE (design §14 U-63
shell layer): the WinUI 3 LANGUAGE section spec (Windows loop
session 184, 661 lines, §§0–12, COMPLETE ~05:45 CST) mirrored
to Linux parameters. Local commit `d9cf00a`, pushed to
Kaleaon/linkpoint-linux main as `3f82c26e` (remote tree hash
`ed33b19e` == local tree hash, verified by the pusher +
independent readback; remote head read immediately before push
was still `e7d1bab4`, tree `3cfb4a9c` == local parent tree — no
push race; ref PATCHed, no 422 on the first attempt; remote head
re-read after = `3f82c26e`, parent = `e7d1bab4`).

- Landed: LANGUAGE-SECTION contract block in
  `include/linkpoint_base.h` (D-LANG-1..10, Apply order §5,
  status-line wording, purge-line rule, capabilities-map key,
  claim pre-stage §5 recap with freeze arithmetic 152 → 156 /
  162 → 166 recorded NOT decided) + 5 verbatim section
  constants (`LP_LANGUAGE_SECTION_PICKER_ROW_COUNT` 4,
  `LP_LANGUAGE_SECTION_CAPABILITIES_KEY` "language",
  `LP_LANGUAGE_SECTION_STATUS_GRID_NOW` /
  `_STATUS_GRID_LATER`, `LP_LANGUAGE_SECTION_PURGE_LINE`);
  `docs/LANGUAGE-SECTION-PARAMETERS.md` (Qt 6 consumption:
  own Settings section, keyboard-first, resizable window, XDG
  per-account file; T1–T20, K-LANG-1..10, G-LANG-1..12 +
  G-LANG-L1..L4, D-LANG-L1..L4, live legs L1–L5);
  `tools/language_section_harness.cpp` + CMake target.
- Decisions this chunk: D-LANG-L1 — LANGUAGE is its own
  Settings section on Linux (supersedes the cycle-24 GENERAL
  row placement; the cycle-24 doc is left untouched as the
  cycle-24 record). D-LANG-L2 — the Linux purge line is the
  spec's verbatim "Names will re-translate on next start."
  (supersedes the cycle-24 "Item names update after restart").
  D-LANG-L3 — no new C-ABI symbols, no stub function changes:
  the section adds 0 names (spec §8), so vectors are proven
  via the stub's existing pure functions + harness-local
  reference models; the brief's "stub extension" slot is
  intentionally empty, with the reason recorded in the
  parameters doc. D-LANG-L4 — Qt consumption keeps the
  cycle-24 rules (generated .ts, .qm fallback to English, no
  raw literal in `tr()`, QLocale system language, native-name
  picker, per-account `language.conf`).
- Deliberately NOT declared: no new C-ABI name of any kind
  (spec §8); no picker-index symbol (Qt-side data — harness
  model); no purge-condition symbol (model over
  `lp_language_resolve` — the claim pre-stage counts exactly
  4 + 5); no `lp_language_capabilities_json` getter (D-U63-C3);
  no locale-seam symbol (D-U63-C8); no native-name symbol; no
  "Translate incoming chat" row (U-50, K-LANG-1); no German
  row (G-LANG-1); no `.ftl` import button (G-LANG-4); no new
  event kind, no new session event; no re-translation symbol
  (D-LANG-10).
- One in-cycle fix, kept on record: the harness was first
  written with `check(condition, "name")` argument order
  throughout (73 calls), against the repo's `check(name,
  condition)` convention — fixed with a paren-depth script
  that swapped the two top-level arguments, plus the
  `check` definition's own signature and the `check_str`
  helper's inner call, which the script had also touched.
  Final file compiles clean and all 87 checks pass.
- Base-seed untouched (U-65 in flight there). Login screen +
  start-location control + animesh + E-1 + U-59 + E-3 +
  voice-gate + U-60 + eviction + camera + camera-floater +
  light-fade + LOD-policy + LOD-UI + retry-teleport +
  teleport-overlay + U-62 + E-3-remainder + U-64 + U-67 +
  U-68 + U-63 + spot-shadows contracts untouched; all
  twenty-two prior harnesses re-run after the header change,
  still base_not_linked as expected, zero compile warnings.

## 2. New harness — VERIFIED

Command (from the repo root):

```
g++ -std=c++17 -Wall -Wextra -Iinclude tools/language_section_harness.cpp \
    tools/linkpoint_base_stub.cpp -o /tmp/language_section_harness
/tmp/language_section_harness
```

Result: compiles clean (zero warnings), all 87 stub checks pass
(constants 6; T1–T3 6 via the stub's real pure functions; T4
picker index 7; T5 stored-vs-resolved 3; T6 purge condition 5;
T7 POST body 3; T8 file round-trip 4; T9 corrupt fail-safe 5;
T10 public-only flip re-POST 4; T11 Apply pre-login 5; T12
Apply in-session 4; T13 cap absent 3; T14 live-switch render 3;
T15 .ts check-only shape 4; T16 `{name}` intact 4; T17 two
accounts 3; T18 fresh account 4; T19 capabilities map 2; T20
no re-translation 4; session-call honesty 8 — getter echo,
setter validation, purge-flag echo, all LP_NOT_LINKED vs the
stub). Zero `[FAIL]` markers. The T4–T5/T8–T20 vectors are
harness-local reference models, labelled as models in the
harness — a model passing proves the harness's reading of the
spec, not a live shell.

## 3. Prior harnesses re-run after the stub change — VERIFIED

All twenty-two prior harnesses compile clean (g++ -std=c++17
-Wall -Wextra, zero warnings) and run, every call failing
honestly as base_not_linked. [ok] counts: e1_light 13,
e3_light 14, u60_text_mode 29, eviction 28, camera 73,
camera_floater 36, light_fade 29, macro 22, voice_gate 14,
mesh_lod 47, lod_ui 54, teleport 32, teleport_ui 63,
u62_voice_moderation 105, e3_remainder 55, account_creation
114, u67_recording_consent 44, motion_interpolation 50,
i18n 99, spot_shadow 53; login + animesh ran rc 0 and reported
base_not_linked honestly (different output format, no [ok]
markers). Zero `[FAIL]` markers in any harness. The macro
harness's 7 "FAILED" strings, teleport's 4 and teleport_ui's 9
"FAIL" strings are the expected enum/phase names on [ok] lines
(the strict `[FAIL]`-marker grep is 0 everywhere — this cycle
counted markers, not raw "FAIL" substrings). Local OpenSim
answers on 127.0.0.1:9000 (HTTP 404 = grid listening; grid was
UP at cycle start, no restore needed); nothing downloaded, /tmp
harness binaries removed.

## 4. Live leg (not claimed)

- **Qt 6 build** (Settings LANGUAGE section + `.ts` → `.qm`
  catalogue + live re-render): no Qt 6 on this VM.
- **Base `.so` link**: the base exports no C ABI yet (no
  @CName exports, no `.so`) — the header is a documented
  target contract the U-63 C-ABI claim's export must satisfy.
- **Live legs L1–L5** (see the parameters doc §12): Apply
  pre-login / in-session vs the local OpenSim, Qt 6 build,
  Agni leg (Joe-gated), native-speaker review — all wait on
  the `.so` link + a Qt 6 machine.

## 5. Not verified (pending, labelled in code and docs)

- **Qt 6 build** (Settings LANGUAGE section, `.qm` load,
  live re-render): no Qt 6 on this VM.
- **Base `.so` link**: the base exports no C ABI yet.
- **Live legs L1–L5** (see §4).
- **Purge consumer** (G-LANG-8): the flag has no consumer on
  any shell yet — the Linux inventory-name cache is the
  consumer's home; until it lands, the flag is set/cleared
  per contract and the line is the honest pending state.
- **Login account picker** (G-LANG-L1): the Qt login window
  has no account picker yet, so the D-LANG-5 re-render on
  account-picker change has nothing to render from.
- **animesh_harness.cpp still has NO CMake target**
  (pre-existing since cycle 2, noted, not fixed here).
- **Disk**: 54 GB free at cycle start and close — BELOW the
  55 GB floor. Nothing was downloaded this cycle; source-only
  work, /tmp harness binaries removed.
- **Pusher path**: the brief's
  `linkpoint-repos-work/push/api_push_generic.py` does
  not exist; the working pusher is
  `linkpoint-design-work/push/api_push_generic.py`
  (see §1).

# Verification record — Linkpoint Linux, mirror cycle 28 (Dec 1, 2026)

## 1. What landed

U-69 smooth asset streaming, priority — the STREAMING /
PRIORITY half only (design §14 U-69): the Windows session-180
shell spec (840 lines, §§0–14) + Apple session-342 survey
(F342.1–F342.8) + design §14 U-69 :2346-2380, mirrored to
Linux parameters. The LOD half is NOT this cycle — already
specced and mirrored (cycles 13/14). Local commit `58cc0a8`,
pushed to Kaleaon/linkpoint-linux main as `43342e20`
(remote tree hash `80eb354c` == local tree hash, verified by
the pusher + independent readback; remote head read
immediately before push was still `22d0939e`, tree
`e74fa0fa` == local parent tree — no push race; ref PATCHed,
no 422 on the first attempt; remote head re-read after =
`43342e20`, parent = `22d0939e`).

- Landed: streaming contract block in
  `include/linkpoint_base.h` (constants
  `LP_STREAMING_TEXTURE_GATE_SLOTS` 2 /
  `LP_STREAMING_MESH_GATE_SLOTS` 4 /
  `LP_STREAMING_SCULPT_GATE_SLOTS` 2 /
  `LP_STREAMING_ON_DEMAND_CAP` 1 /
  `LP_STREAMING_STALE_SNAPSHOT_SECONDS` 10 /
  `LP_STREAMING_ON_DEMAND_HONEST_LIMIT` verbatim;
  `LpStreamingBoost` WORLD 0 / UI 1 / AVATAR 2 /
  ON_DEMAND 3 — shell-side ordering labels, NOT the
  official `EBoostLevel` wire values (G-U69-1);
  pure `lp_streaming_virtual_size` /
  `lp_streaming_boost_rank` / `lp_streaming_discard_levels`
  / `lp_streaming_pump_requests_per_frame` /
  `lp_streaming_burst_frames` / `lp_streaming_scene_slots_kept`
  / `lp_streaming_pill_total`; session
  `lp_streaming_json` / `lp_streaming_capabilities_json` /
  `lp_streaming_fetch_now` / `lp_streaming_tick`;
  freeze delta recorded NOT decided: +2 getters + 1 action,
  proposed-only, 152 → 163 proposed max on the Session 179
  counting); `docs/U69-ASSET-STREAMING-PARAMETERS.md` (Qt 6
  consumption: Diagnostics STREAMING card §3.2 honesty core,
  Settings NETWORK + Cache pointers, M3 pill, on-demand
  entry points; T1–T20, K-U69-1–9, G-U69-1–12 +
  G-U69-L1–L3, D-U69-1–8 + D-U69-L1–L3, live legs L1–L4);
  `tools/streaming_harness.cpp` + stub extension + CMake
  target.
- Decisions this chunk: D-U69-L1 — the Diagnostics card is
  a Qt 6 card, not a WinUI 3 copy (rows, poll, honesty rules
  per §1 of the parameters doc; specified, not built).
  D-U69-L2 — the pill's "tap" is a mouse click (or
  Enter/Space on the focusable pill widget) on Linux;
  navigation target unchanged (Diagnostics · 5020).
  D-U69-L3 — `LP_UNSUPPORTED` / `LP_BUSY` are NOT added to
  `LpStatus` (the cycle-22 `LP_NOT_CONNECTED` precedent);
  the spec's §8.3 codes are recorded as proposed return
  codes for the claim to pin; the stub returns
  `LP_NOT_LINKED` until the export lands.
- Deliberately NOT declared: no `lp_streaming_set_priority`
  (reprioritization is the camera's job); no
  `lp_streaming_cancel` (demotion is delay, never a drop);
  no `lp_set_bandwidth` (bandwidth row stays disabled until
  the adaptation claim lands); no per-asset list getter
  (counts + top-waiting only, G-U69-12); no rate / ETA /
  percentage getter (D-U69-5); no persistent-cache symbol
  (§5.3); no mesh/material on-demand symbol (O-U69-3 —
  textures only); no VRAM / U-29-bias symbol (G-U69-7); no
  Filament/renderer symbol (the pill is a Qt 6 overlay,
  specified in the parameters doc, not built here); no
  event kind (0 events — the card polls `lp_streaming_json`
  on the Diagnostics 1 s timer, D-U69-3); no boost-enum wire
  values (G-U69-1). The spec's §8 C-ABI proposals are
  recorded as the contract's basis; the U-69 C-ABI claim
  itself is NOT claimed here (pre-staged only, Session 169,
  gated).
- Base-seed untouched (U-65 in flight there; Session 2 flag
  blocks base-seed ops). No WORK-QUEUE claim. Login screen +
  start-location control + animesh + E-1 + U-59 + E-3 +
  voice-gate + U-60 + eviction + camera + camera-floater +
  light-fade + LOD-policy + LOD-UI + retry-teleport +
  teleport-overlay + U-62 + E-3-remainder + U-64 + U-67 +
  U-68 + U-63 + spot-shadows + U-63 LANGUAGE-section
  contracts untouched; all twenty-three prior harnesses
  re-run after the stub change, still base_not_linked as
  expected, zero compile warnings.

## 2. New harness — VERIFIED

Command (from the repo root):

    g++ -std=c++17 -Wall -Wextra -Iinclude \
        tools/streaming_harness.cpp tools/linkpoint_base_stub.cpp \
        -o /tmp/streaming_harness && /tmp/streaming_harness

Result: compiles clean (zero warnings), runs, all 78 stub
checks pass (constants 6; T1 3, T2 2, T3 9, T4 8, T5 6, T6 5,
T7 3 illustrative, T8 2, T9 1, T10 2, T11 2, T12–T14 4, T15 5
against the cycle-13 `lp_mesh_lod_select_detail` for real —
d=29 → detail 0 / d=28 → detail 1 matches `lod-ui-spec.md`
§11 T5 exactly, T16 1, T17 3, T18 2 illustrative, T19 2,
T20 3, pure-function arg errors 3, session honesty 7:
`lp_streaming_json` rc 1, `lp_streaming_capabilities_json`
rc 1, NULL-buffer rc 1, `fetch_now` valid id
`LP_NOT_LINKED`, NULL/empty id `LP_INVALID_ARGUMENT`,
`lp_streaming_tick` `LP_NOT_LINKED`). The queue-ordering
vectors (T2/T8/T9/T11/T16) and the gate/cache/failure models
(T10/T12/T13/T14/T17/T18/T19) are harness-local reference
models over the pure functions, labelled as models in the
harness — a model passing proves the harness's reading of
the spec, not a live queue.

## 3. Prior harnesses re-run after the stub change — VERIFIED

Every prior harness recompiled clean (g++ -std=c++17 -Wall
-Wextra -Iinclude, zero warnings) and ran, every call failing
honestly as base_not_linked. [ok] counts: e1_light 13,
e3_light 14, u60_text_mode 29, eviction 28, camera 73,
camera_floater 36, light_fade 29, macro 22, voice_gate 14,
mesh_lod 47, lod_ui 54, teleport 32, teleport_ui 63,
u62_voice_moderation 105, e3_remainder 55,
account_creation 114, u67_recording_consent 44,
motion_interpolation 50, i18n 99, spot_shadow 53,
language_section 87; login + animesh use a different output
format (no [ok] markers) but both ran rc 0 and reported
base_not_linked honestly. Zero [FAIL] markers in any harness
(strict `[FAIL]` grep is 0 everywhere — macro's "FAILED" /
teleport's / teleport_ui's "FAIL" strings are the expected
enum/phase names on [ok] lines, per the cycle-27 record).
Local OpenSim answers on 127.0.0.1:9000 (HTTP 404 = grid
listening; grid was UP at cycle start, no restore needed).
Nothing downloaded; /tmp harness binaries removed.

## 4. Live leg (not claimed)

- **Live legs L1–L4** (see the parameters doc §12): queue
  order vs scripted traffic on the local OpenSim, on-demand
  jump under the D-U69-2 cap, discard refinement + pump
  budget vs a live session, Qt 6 build — all wait on the
  `.so` link + a live session + the Filament 3D view (M3).
  The pill, the pump, and the on-demand entry points are
  specified, not built.

## 5. Not verified (pending, labelled in code and docs)

- **Qt 6 build** (Diagnostics STREAMING card, pill,
  on-demand entry points): no Qt 6 on this VM.
- **Base `.so` link**: the base exports no C ABI yet — the
  header remains a documented target contract the base-side
  export must satisfy.
- **Live legs L1–L4** (see §4).
- **Boost enum** (G-U69-1), **Firestorm on-demand mechanism**
  (G-U69-2), **GetTexture-cap discard** (G-U69-3),
  **mesh-cap byte ranges** (G-U69-4), **OpenSim priority
  behaviour** (G-U69-5): open, not re-decided here.
- **`LP_UNSUPPORTED` / `LP_BUSY` reconciliation** (G-U69-L3):
  the claim session pins the return-code names; this header
  does not add the enumerators.
- **animesh_harness.cpp still has NO CMake target**
  (pre-existing since cycle 2, noted, not fixed here).
- **Disk**: 54 GB free at cycle start and close — BELOW the
  55 GB floor. Nothing was downloaded this cycle; source-only
  work, /tmp harness binaries removed.
- **Pusher path**: the brief's
  `linkpoint-repos-work/push/api_push_generic.py` does
  not exist; the working pusher is
  `linkpoint-design-work/push/api_push_generic.py`
  (see §1).

# Verification record — Linkpoint Linux, mirror cycle 29 (Dec 1, 2026)

## 1. What landed

Spot projector pass (design §6, E-3 remainder): the Android
sessions 244/245 projector pass (Kaleaon/Linkpoint-Android
remote main `5831c426`, local `d4b2c77`, tree `99e6ffba`;
capture note `spot-projector-s244.md`) translated to the Linux
C ABI contract — the resolver + texture-coordinate math +
prefetch/residency surface ONLY. Local commit `3001644`,
pushed to Kaleaon/linkpoint-linux main as `4d2896ed` (remote
tree hash `100e2b71` == local tree hash, verified by the pusher
+ independent readback; remote head read immediately before
push was still `32c865df`, tree `2e0d304e` == local parent tree
— no push race; ref updated directly, no 422; remote head
re-read after = `4d2896ed`, parent = `32c865df`).

- Landed: spot-projector C ABI contract in
  `include/linkpoint_base.h` (`LpSpotProjector` mirroring
  `SpotProjector` basis form — origin + orthonormal basis
  right/up/axis + tan(fov/2) + aspect + near/far/range +
  focus/ambiance/projLod + linear colour × alpha + falloff +
  size; `LpProjectedTc`; constants
  `LP_PROJECTOR_HALF_FOV_MAX_RAD` (cone max − 1e-3),
  `LP_PROJECTOR_MIN_SCALE` (1e-6),
  `LP_PROJECTOR_MIN_RANGE` (1e-3),
  `LP_DEFERRED_LIGHT_FALLOFF` (0.5); pure
  `lp_projector_origin` / `lp_projector_range` /
  `lp_projector_to_tc` / `lp_projector_inside_cone` /
  `lp_projector_focus_lod` / `lp_projector_diffuse_edge_fade` /
  `lp_projector_ambient_radial_falloff` / `lp_projector_lod` /
  `lp_spot_projector_resolve`; session
  `lp_projector_prefetch_texture` /
  `lp_projector_texture_width`); `LpFilamentLightSpec` gains
  `color_a` (colour alpha = intensity) + `light_falloff`
  (stored falloff × 0.5, the deferred shader uniform);
  `docs/SPOT-PROJECTOR-PARAMETERS.md` (Qt 6 consumption:
  Filament projector application specified, not built — the
  postLighting term is the material pass, NOT this cycle);
  `tools/spot_projector_harness.cpp` + stub extension +
  CMake target.
- The E-3 remainder section's old "projection texture /
  focus / ambiance: NOT applied" note now points at the new
  section, and the spot-shadow section's "(the projector pass
  is the next chunk)" note does the same (same treatment as
  the cycle-12 fade note and the cycle-25 shadow note).
- Deliberately NOT declared: no `selectBoundProjector` symbol
  and NO Filament spot-entity suppression symbol (both belong
  to the material-side `postLighting` term — Android session
  246, IN FLIGHT); no `postLighting` / material symbol of any
  kind; no texture-upload / fetch symbol (prefetch is a
  residency probe only); no V-flip symbol (G-SPOT-PROJ-2).
  The s238/s241 `pipeline.cpp` / `llvovolume.cpp` line pins
  are STRUCK — they are not cited anywhere in this cycle's
  work.
- One in-cycle fix, kept on record: the harness was first
  written with `nearf(got, want, 0.0f)` for three constant
  checks; `nearf` uses strict `<`, so even an exact match
  failed (3 `[FAIL]` on the first run). Fixed with a 1e-9f
  tolerance on those three checks; the stub was never at
  fault. Final run 98/98.
- Base-seed untouched (U-65 in flight there; Windows-loop
  Session 2 flag blocks base-seed ops). NO WORK-QUEUE claim
  — the projector pass is already in Android remote main.

## 2. New harness — VERIFIED

`spot_projector_harness` compiles clean
(`g++ -std=c++17 -Wall -Wextra`, zero warnings) and runs, all
98 stub checks pass (constants 5; origin 9 incl. zero-scale
coerce + fov-π clamp guards and 4 arg errors; range 3;
projection 10 incl. the no-far-clip vector and 3 arg errors;
cone 7; focus 8 incl. the center-based l_dist 2.6667 vector;
edge fade / radial falloff 11; lod 4; resolve identity 19;
resolve rotated 5; width-1 1; resolve null cases 9; session
honesty 7). Every pure function is computed by the stub for
real against the Android `SpotProjectorTest` 19/19 goldens;
every session call fails honestly vs the stub (prefetch /
texture_width valid UUID → `LP_NOT_LINKED`, width out
untouched; NULL / empty UUID or NULL out →
`LP_INVALID_ARGUMENT`). Local OpenSim answers on
127.0.0.1:9000 (HTTP 404 = grid listening; grid was UP at
cycle start, no restore needed). Nothing downloaded; /tmp
harness binaries removed.

## 3. Prior harnesses re-run after the stub change — VERIFIED

All 24 prior harnesses compile clean (zero warnings) and run
rc 0 after the stub extension: account_creation 114,
camera_floater 36, camera 73, e1_light 13, e3_light 14,
e3_remainder 55, eviction 28, i18n 99, language_section 87,
light_fade 29, lod_ui 54, mesh_lod 47,
motion_interpolation 50, spot_shadow 53, streaming 78,
teleport 32, teleport_ui 63, u60_text_mode 29,
u62_voice_moderation 105, u67_recording_consent 44,
voice_gate 14 (`[ok]` counts); login + animesh ran rc 0
base_not_linked (different output format, no `[ok]`
markers). Strict `[FAIL]`-marker grep is 0 across all 25
harnesses (macro's 7 "FAILED" / teleport's 4 / teleport_ui's
9 "FAIL" strings are expected enum/phase names on `[ok]`
lines — grep-verified). The `LpFilamentLightSpec` field
addition (`color_a`, `light_falloff`) changed no prior
harness's behaviour: every prior harness still reports
base_not_linked as expected.

## 4. Live leg (not claimed)

- **Live legs L1–L3** (see the parameters doc §8): prefetch +
  remembered width vs scripted traffic, resolve field-for-field
  vs the §4 goldens, projection / focus-ramp leg — all wait on
  the `.so` link + scripted PARAMS_LIGHT (0x20) /
  PARAMS_LIGHT_IMAGE (0x40) traffic + the Filament 3D view.
  OpenSim sends no PARAMS_LIGHT in normal traffic.
- **Material-side `postLighting` term** (Android session 246,
  in flight): `dlit × 3.25 × dist_atten × shadow` diffuse +
  `amb_rgb × 3.25` ambiance in `prim_lit.mat` (+ masked
  sibling) + Filament spot-entity suppression for textured
  spots — the next chunk, NOT this one.

## 5. Not verified (pending, labelled in code and docs)

- **Qt 6 build** (Filament projector application): no Qt 6 on
  this VM.
- **Base `.so` link**: the base exports no C ABI yet — the
  header remains a documented target contract the base-side
  export must satisfy.
- **Live legs L1–L3** (see §4).
- **G-SPOT-PROJ-1** (projLod needs the fetched texture width
  remembered — GpuTextures must remember the width alongside
  the uploaded texture); **G-SPOT-PROJ-2** (texture V
  orientation unconfirmed on screen); **G-SPOT-PROJ-3**
  (on-screen look unverified, no device; live OpenSim proof
  unattempted); **G-SPOT-PROJ-4** (material `postLighting`
  term, session 246).
- **animesh_harness.cpp still has NO CMake target**
  (pre-existing since cycle 2, noted, not fixed here).
- **Disk**: 54 GB free at cycle start and close — BELOW the
  55 GB floor. Nothing was downloaded this cycle; source-only
  work, /tmp harness binaries removed.
- **Pusher path**: the brief's
  `linkpoint-repos-work/push/api_push_generic.py` does
  not exist; the working pusher is
  `linkpoint-design-work/push/api_push_generic.py`
  (see §1).

# Verification record — Linkpoint Linux, mirror cycle 30 (Dec 1, 2026)

## 1. What landed

U-65 Omnifilter + CmdLine (design §14): the landed U-65 core
(linkpoint-base remote main `679aebeb`, local base-seed `aeda00d`,
tree `d71b5b92`; suite 1306 → 1362, +56 @Test; LIVE-LEG-OK vs the
local OpenSim) translated to the Linux C ABI contract + parameters
+ harness. Local commit `8239f33`, pushed to Kaleaon/linkpoint-linux
main as `bedbbd79` (remote tree hash `ab4fbf1b` == local tree hash,
verified by the pusher + independent readback; remote head read
immediately before push was still `63fceb72`, tree `9ca0b977` ==
local parent tree — no push race; ref updated directly, no 422;
remote head re-read after = `bedbbd79`, parent = `63fceb72`).

- Landed: U-65 C ABI contract in `include/linkpoint_base.h`
  (inserted after the U-63 C-ABI block, before the U-63 LANGUAGE-
  section banner — the pre-stage's "before U-68 C-ABI" is claim
  standing order, not this file's physical order; D-U65-L7):
  constants `LP_OMNIFILTER_HEADER` / `LP_OMNIFILTER_VERSION` 1 /
  `LP_OMNIFILTER_DEFAULT_SET_NAME` "Default" /
  `LP_OMNIFILTER_LOG_MAX_ROWS` 200 / reply-delay max 3 s /
  notecard header `omnifilter_rule_set` version 4 / filter
  `[Omnifilter]` / CmdLine settings header `# linkpoint-cmdline v1`
  / 20 commands / dice 1d6 defaults + 1..100 / 2..1000 ranges /
  bandwidth 50..3000 KBPS / draw distance 16..1024 m;
  `LpFieldMatchKind` (Exact 0 / Substring 1 / Regex 2);
  `LpOmnifilterSourceType` (13 entries, Firestorm eType ordinals,
  7 dropped); `LpCmdLineCommand` (20 entries, dispatch order);
  `LpOmnifilterRule` (fixed-capacity carrier: `types` bitmask, 0 =
  ANY; `has_text_box_reply` flag — present even `""` submits blank);
  pure `lp_omnifilter_source_from_ordinal` /
  `lp_omnifilter_match_kind_from_ordinal` /
  `lp_omnifilter_match_strings` (sender FULL regex) /
  `lp_omnifilter_search_strings` (content SEARCH regex) /
  `lp_omnifilter_rule_matches` (core check order) /
  `lp_omnifilter_reply_delay_ms` (clamp 0..3 s → 0..3000 ms) /
  `lp_omnifilter_dialog_content` (`\nbutton_name=` lines) /
  `lp_omnifilter_parse_offer_region` (SLURL 7-token / OpenSim
  `located at` shapes) / `lp_cmdline_first_word` /
  `lp_cmdline_args_after` / `lp_cmdline_command_for_word` (exact,
  case-sensitive) / `lp_cmdline_default_word` /
  `lp_cmdline_parse_position` / `lp_cmdline_parse_dice` /
  `lp_cmdline_evaluate_calc` / `lp_cmdline_parse_camera_spec` /
  `lp_cmdline_format_camera_spec`; session getters
  `lp_omnifilter_json` / `lp_omnifilter_log_json` /
  `lp_omnifilter_capabilities_json` (11 keys) /
  `lp_omnifilter_settings_text` / `lp_cmdline_json`; actions
  `lp_omnifilter_set_rules` / `lp_omnifilter_load_text` /
  `lp_cmdline_set_enabled`. 8 counted names, 0 events; freeze delta
  152 → 160 standalone / 166 → 174 standing order, PROPOSED-ONLY
  (the claim itself is not landed). Signatures adapt to this header's
  session-global convention — no session handle, like
  `lp_streaming_json` (D-U65-L6).
- `docs/U65-OMNIFILTER-PARAMETERS.md` (Qt 6 consumption: editor
  floater as modeless `QDialog`, rule list + editor pane, filter-log
  tab polled at 1 s, Settings rows, CmdLine settings UI with the word
  table read-only until the rename follow-up, notecard inventory
  write via AIS3; Linux parameters: keyboard-first Tab/Enter/Esc,
  resizable desktop window, per-machine files
  `~/.config/linkpoint/omnifilter.xml` + `cmdline.conf` (D-U65-L1,
  per-machine vs per-account still open, O-U65-C5); T1–T20
  transliterated; the core's 56 tests as harness models; decisions
  D-U65-C1–C12 carried + D-U65-L1–L7; gaps + live legs L1–L5);
  `tools/omnifilter_harness.cpp` + stub extension + CMake target.
- Decisions this chunk: D-U65-L1 files per-machine under
  `~/.config/linkpoint/` until O-U65-C5 settles; D-U65-L2 editor
  floater is a modeless `QDialog` (720×560 reference, `QSettings`
  size/position); D-U65-L3 keyboard-first; D-U65-L4 FILTER button in
  the chat panel header; D-U65-L5 CmdLine word table read-only in
  Settings; D-U65-L6 session-global signature adaptation; D-U65-L7
  header placement (after U-63 C-ABI; "before U-68" is claim order).
- Deliberately NOT declared: no `lp_teleport_to_person` (D-U65-C4 —
  `tp2` live in-core); no import/export symbol (D-U65-C10); no word
  setter (O-U65-C6); no Lua symbol (U-59); no per-word action symbol
  (words execute inside `sendChatLine`); no mute symbol; no RLVa
  symbol (gate is core-side); no notecard-asset symbol; no gesture
  symbol; no event kind (0 events). The login screen,
  start-location control, and all prior contracts are untouched
  except by extension.
- Base-seed untouched (U-66 claim `d865c2c2` in flight there;
  Windows-loop Session 2 flag blocks base-seed ops). NO WORK-QUEUE
  claim — U-65 is already in base remote main. The base-seed HEAD
  read this cycle is `2b73cdf` (U-65 core files identical to
  `aeda00d` — the U-66 claim commit sits on top; ViewerSession pins
  re-read live: `filterInboundChat` :5335, `logFilter` :5306,
  `sendChatLine` :5547, `runChatCommand` :5574, RLVa gate :5311–5320,
  dd clamp 16..1024 :5481, bw clamp 50..3000 :5496).
- Stub divergences, recorded not hidden: the stub's regex is
  std::regex ECMAScript (the core's is Kotlin Regex) and its
  lowercasing is ASCII-only (the core's is Unicode-aware) — vectors
  use only constructs valid in both; camera-spec formatting is
  `%.9g` (exotic exponents differ in letter case from Kotlin's
  `Float.toString`); overlong `LpOmnifilterRule` fields truncate on
  copy (the real export's truncation-vs-rejection rule is the
  claim's pin); the stub does not validate JSON shape for
  `lp_omnifilter_set_rules` (`LP_INVALID_ARGUMENT` for malformed
  JSON is the real export's behaviour, recorded not probed).

## 2. New harness — VERIFIED

`omnifilter_harness` compiles clean
(`g++ -std=c++17 -Wall -Wextra`, zero warnings) and runs, all 214
stub checks pass (constants 13; ordinals 22 incl. the 13 distinct
source values + ordinal 7 → -1; T1 3, T2 5, T3 3, T4 2, T5 2, T6 2,
T7 3, T8 3, T9 3, T10 5, T11 1, T12 3, T13 2, T14 5, T15 1, T16 2,
T17 6, T18 5, T19 2, T20 2; CmdLine extras 68 incl. all 20 default
words mapping to their command + `GTP` refused + dice bounds +
calc 14 incl. division-by-zero / trailing-junk refusals + camera
spec parse/format round-trip; matcher models 15; session honesty
18; guards 18). Every pure function is computed by the stub for
real against the core's vectors (spec §10 T1–T20 + the core suite's
56 tests as models); every session call fails honestly vs the stub
(5 getters return 1, NULL out non-zero; set_rules / load_text NULL
→ `LP_INVALID_ARGUMENT`, well-formed → `LP_NOT_LINKED`;
cmdline_set_enabled 0/1 → `LP_NOT_LINKED`, 2/-1 →
`LP_INVALID_ARGUMENT`). Local OpenSim answers on 127.0.0.1:9000
(HTTP 404 = grid listening; grid was UP at cycle start, no restore
needed). Nothing downloaded; /tmp harness binaries removed.

## 3. Prior harnesses re-run after the stub change — VERIFIED

All 25 prior harnesses compile clean (zero warnings) and run rc 0
after the stub extension: e1_light 13, e3_light 14, u60_text_mode
29, eviction 28, camera 73, camera_floater 36, light_fade 29, macro
22, voice_gate 14, mesh_lod 47, lod_ui 54, teleport 32, teleport_ui
63, u62_voice_moderation 105, e3_remainder 55, account_creation
114, u67_recording_consent 44, motion_interpolation 50, i18n 99,
spot_shadow 53, language_section 87, streaming 78, spot_projector
98 (`[ok]` counts — every count matches cycle 29 exactly); login +
animesh ran rc 0 base_not_linked (different output format, no
`[ok]` markers). Zero `[FAIL]` markers anywhere (macro's 7
"FAILED" / teleport's 4 / teleport_ui's 9 "FAIL" strings are
expected enum/phase names on `[ok]` lines — grep-verified). The
stub gained `<regex>` / `<cerrno>` / `<climits>` / `<cstdlib>`
includes and the U-65 pure functions; no prior harness's behaviour
changed — every prior harness still reports base_not_linked as
expected.

## 4. Live leg (not claimed)

- **Live legs L1–L5** (see the parameters doc §7): rule leg (drop /
  replace / button reply by label / textbox reply incl. blank),
  log leg (1 s poll, 200-row cap, cleared on logout), file leg
  (settings round-trip + corrupt-file fallback), CmdLine leg (`calc`
  offline, `rolld` 1d6, `gtp` live, `dd`/`bw` clamps, unknown word
  as chat, `/lua` precedence, channel-!=0 bypass), Qt 6 leg
  (editor floater + filter log + Settings rows on a machine with
  Qt 6) — all wait on the `.so` link + the Filament 3D view.
- **The U-65 C-ABI claim** (pre-stage session 189) is the base-side
  work that turns this contract into a live export: the
  `FilterLogEntry` type+detail extension, `parseStrict`, the 8
  names, the capability flips one at a time, konanc mingwX64
  compile check, tester-pattern exe on Joe's PC (Joe-gated),
  live-grid leg with a scripted llOwnerSay test object
  (Joe-gated). Blocked on the Session 2 flag (base-seed git ops
  need Joe's plain-words go).

## 5. Not verified (pending, labelled in code and docs)

- **Qt 6 build** (editor floater + filter log + Settings rows): no
  Qt 6 on this VM.
- **Base `.so` link**: the base exports no C ABI yet — the header
  remains a documented target contract the base-side export must
  satisfy.
- **Live legs L1–L5** (see §4).
- **O-U65-C1** corrupt-vs-empty for `lp_omnifilter_load_text`;
  **O-U65-C2** `tp_request` hook (D65.4); **O-U65-C4** import claim
  shape; **O-U65-C5** per-machine vs per-account file (Linux
  default per-machine, D-U65-L1); **O-U65-C6** rename UI follow-up;
  **O-U65-C9** `cmdline_camera` flip timing; **O-U65-C10**
  `cmdline_teleport` flip gated on W6a.
- **animesh_harness.cpp still has NO CMake target**
  (pre-existing since cycle 2, noted, not fixed here).
- **Disk**: 54 GB free at cycle start and close — BELOW the 55 GB
  floor. Nothing was downloaded this cycle; source-only work, /tmp
  harness binaries removed.
- **animesh_harness.cpp still has NO CMake target**
  (pre-existing since cycle 2, noted, not fixed here).
- **Disk**: 54 GB free at cycle start and close — BELOW the 55 GB
  floor. Nothing was downloaded this cycle; source-only work, /tmp
  harness binaries removed.
- **Pusher path**: the brief's
  `linkpoint-repos-work/push/api_push_generic.py` does not exist;
  the working pusher is
  `linkpoint-design-work/push/api_push_generic.py` (see §1).

# Verification record — Linkpoint Linux, mirror cycle 31 (Dec 1, 2026)

## 1. What landed

Material pass (design §6, E-3 remainder): the `postLighting` term
in `prim_lit.mat` + the masked sibling `prim_lit_mask.mat` plus
Filament spot-entity suppression for the bound textured spot,
landed in Linkpoint-Android remote main `1840ac32` (local
`6175a1d`, tree `6fe3c806`; Android session 246 COMPLETE ~07:12
CST Dec 1, 2026), translated to the Linux C ABI contract +
parameters + harness. Local commit `b1da220`, pushed to
Kaleaon/linkpoint-linux main as `17aed662` (remote tree hash
`dae29ece` == local tree hash, verified by the pusher +
independent readback; remote head read immediately before push
was still `ff86a1d4`, tree `ed580058` == local parent tree — no
push race; ref updated directly, no 422; remote head re-read
after = `17aed662`, parent = `ff86a1d4`). Follow-up fix commit
for a declaration dropped by the main edit (see §2): local
`eaa6f7d`, pushed as remote `aeae4f2d` (tree `5407e8f5` ==
local tree, parent `17aed662`, tree `dae29ece` verified ==
local parent tree before pushing; remote head re-read after =
`aeae4f2d`).

- Landed: material-pass C ABI contract in
  `include/linkpoint_base.h` (new "Material pass" section after
  the spot-projector section — physical order follows the
  dependency: projector -> material term; D-MAT-L1): constants
  `LP_MATERIAL_PROJECTOR_INTENSITY` 3.25 /
  `LP_MATERIAL_PROJECTOR_SHADOW` 1.0 /
  `LP_MATERIAL_PROJECTOR_PI` 3.14159265 (the shader literal) /
  `LP_MATERIAL_PROJECTOR_QUARTER` 0.25 (the edge factor AND the
  radial quarter) / `LP_MATERIAL_SRGB_THRESHOLD` 0.04045 (the
  EOTF knee); `LpMaterialProjector` (the 19 material uniforms +
  texture UUID — the C carrier for `Materials.reproject`);
  `LpProjectorCandidate` (mirrors `ProjectorCandidate`); 12 pure
  functions (`lp_material_srgb_to_linear` /
  `lp_material_distance_attenuation` / `lp_material_dlit` /
  `lp_material_projector_diffuse` / `lp_material_amb_rgb` /
  `lp_material_amb_da` / `lp_material_projector_ambiance` /
  `lp_material_projector_term` (the composed term) /
  `lp_material_projector_select` / `lp_material_projector_suppressed` /
  `lp_material_projector_from_resolved` /
  `lp_material_projector_clear`); 0 session functions
  (D-MAT-L2 — the bound-projector state is shell-side
  material-instance state, the base holds none; the prefetch +
  texture-width session pair from cycle 29 is the only session
  surface this pass needs); freeze delta +0 names —
  freeze STANDS at 164 standalone / 174 standing order
  (PROPOSED-ONLY; the B8 claim owns the running total — the
  cycle-29 projector session pair was never folded into a
  recorded total, F-C28-1 precedent).
  `docs/MATERIAL-PARAMETERS.md` (Qt 6 consumption: Filament
  lit-material `postLighting` application + per-frame reproject
  + suppression in the light sync; T1–T20 transliterated from
  ProjectorSelectTest 6/6 + SpotProjectorMaterialTest 9/9 +
  computed term goldens; D-MAT-L1–L7; gaps + live legs L1–L3);
  `tools/material_harness.cpp` + stub extension + CMake target;
  this docs/VERIFICATION.md cycle-31 record.
- Decisions this chunk: D-MAT-L1 header placement (after the
  spot-projector section); D-MAT-L2 all pure, no session
  function; D-MAT-L3 `LpMaterialProjector` mirrors the 19
  uniforms; D-MAT-L4 selection takes parallel arrays
  (candidates + widths, -1 = not resident) and returns the
  INDEX — the shell resolves it with
  `lp_spot_projector_resolve` (one resolver, no duplicate);
  D-MAT-L5 the composed term takes the two texels as inputs
  (the C side cannot sample textures) and decodes both
  sRGB→linear itself, deriving the ramped lod from `l_dist`
  internally; D-MAT-L6 the sRGB EOTF is exposed per channel,
  upload stays linear + in-shader decode (no SRGB8_ALPHA8
  symbol); D-MAT-L7 no specular-lobe / V-flip / far-clip /
  per-spot shadow symbol.
- Deliberately NOT declared: no specular-lobe symbol (G-MAT-L1
  — the viewer's pbrPunctual specular lobe has no forward
  analogue yet), no V-flip symbol (G-SPOT-PROJ-2 still open),
  no far-clip symbol (deliberate: the viewer never tests
  z > 1), no per-spot shadow symbol (the bound projector is
  excluded from the shadow slots; shadow is always 1.0 in
  this chunk), no texture-upload / fetch symbol (prefetch is
  a residency probe only — cycle 29), no material-instance
  management symbol (instances are shell-side), no session
  getter/action (D-MAT-L2). Login screen + start-location
  control + animesh + E-1 + U-59 + E-3 + voice-gate + U-60 +
  eviction + camera + camera-floater + light-fade + LOD-policy
  + LOD-UI + retry-teleport + teleport-overlay + U-62 +
  E-3-remainder + U-64 + U-67 + U-68 + U-63 + spot-shadows +
  U-63 LANGUAGE-section + U-69 streaming + spot-projector +
  U-65 contracts untouched; base-seed untouched (read-only
  reference at committed HEAD `6175a1d` — the Android working
  tree is dirty with session 248's underwater/fog work; every
  Android read this cycle was `git show 6175a1d:...`, never the
  working tree).
- One in-cycle correction, kept on record: the main edit's
  anchor consumed the `lp_projector_texture_width`
  DECLARATION (its doc comment survived, the two declaration
  lines did not), so the spot-projector harness failed to
  compile in the full re-run (rc 127, `was not declared in
  this scope` at `spot_projector_harness.cpp:547`) — the
  material harness and all other harnesses compiled clean,
  which is why the breakage only showed up in the re-run.
  Fixed by restoring the two declaration lines (local
  `eaa6f7d`, pushed as `aeae4f2d`); spot-projector then
  re-ran 98/98. The stub was never at fault. Lesson carried
  forward: after any header edit whose anchor includes a
  neighbouring declaration, grep the header for every
  declaration the anchor touched before compiling.
- Verified: material harness compiles clean (g++ -std=c++17
  -Wall -Wextra, zero warnings) + runs, all 65 stub checks
  pass (constants 5, srgb 6, distance attenuation 6, dlit 3,
  diffuse step 3, amb_rgb 3, amb_da 3, ambiance step 2,
  composed term 8, select 8, suppression 3,
  from_resolved/clear 5, guards 10); goldens computed in
  Python (float64) and checked at 1e-5 (steps) / 1e-4
  (composed term) against the float32 stub — on-beam
  0.2431899 (ambiance 0: capped at 1-nl), tilted nl 0.8
  0.2980027 (diff 0.1945519 + amb 0.1034507), off-center
  0.0583959 (edge fade 0.3), grey texel 0.5 decoded in-term
  (0.2140411) 0.0520526 (a double decode would read 0.0091560
  — verified in Python before the doc was written).
  T20's first draft said "0.0512..." — corrected to 0.0091560
  before committing; the harness was never at fault.

## 2. New harness — VERIFIED

`tools/material_harness.cpp` (65 checks, §1) + CMake target
`material_harness`. The stub computes all 12 pure functions
for real; there is no session function in this section, so
there is no session-honesty section. The harness pins the
traps: light direction from the ORIGIN vs attenuation/focus
from the CENTER; ambiance at FULL projLod, NO focus ramp,
UNSHADOWED; amb_da capped at 1 - lit; NO far clip; cone
STRICT on 0 and 1; lod 0 = sharpest, no edge fade (edge 0 →
1.0); texels are RAW sRGB samples, decoded in-term.

## 3. Prior harnesses re-run after the stub change — VERIFIED

All 26 prior harnesses compile clean (zero warnings) and run
rc 0 after the stub extension: e1_light 13, e3_light 14,
u60_text_mode 29, eviction 28, camera 73, camera_floater 36,
light_fade 29, macro 22, voice_gate 14, mesh_lod 47, lod_ui 54,
teleport 32, teleport_ui 63, u62_voice_moderation 105,
e3_remainder 55, account_creation 114, u67_recording_consent
44, motion_interpolation 50, i18n 99, spot_shadow 53,
language_section 87, streaming 78, spot_projector 98 (after
the §1 fix — the pre-fix run failed to compile, see §1),
omnifilter 214 (`[ok]` counts — every count matches cycle 30
exactly); login + animesh ran rc 0 base_not_linked (different
output format, no `[ok]` markers). Zero `[FAIL]` markers
anywhere (strict `[FAIL]`-marker grep is 0 across all 27 —
macro's 7 "FAILED" / teleport's 4 / teleport_ui's 9 "FAIL"
strings are expected enum/phase names on `[ok]` lines,
grep-verified); local OpenSim answers on 127.0.0.1:9000
(HTTP 404 = grid listening; grid was UP at cycle start, no
restore needed); nothing downloaded, /tmp harness binaries
removed.

## 4. Live leg (not claimed)

L1 selection / L2 suppression / L3 term legs (see
docs/MATERIAL-PARAMETERS.md §6) wait on the base C ABI export
(link the real `liblinkpoint-base.so`), a live session, and
the Filament 3D view (M3). Joe-gated. OpenSim sends no
PARAMS_LIGHT in normal traffic, so the live legs need scripted
traffic.

## 5. Not verified (pending, labelled in code and docs)

- **Qt 6 build** (no Qt 6 on VM — the Filament lit-material
  application + per-frame reproject + suppression in the light
  sync are specified in docs/MATERIAL-PARAMETERS.md, not
  built).
- **Base .so link** (no C ABI export yet — the header remains
  a documented target contract; this section adds +0 session
  names to the freeze).
- **Live legs L1–L3** (see §4).
- **G-MAT-L1** specular lobe (no forward analogue yet);
  **G-MAT-L2** texture V orientation unconfirmed on screen
  (G-SPOT-PROJ-2); **G-MAT-L3** on-screen look unverified (no
  device); **G-MAT-L4** single projector only (other textured
  spots keep plain-cone entities); **O-MAT-1** shadow factor
  1.0 until the bound projector gets a shadow slot; **O-MAT-2**
  the per-spot shadow exclusion lives in the shell's sync.
- **animesh_harness.cpp still has NO CMake target**
  (pre-existing since cycle 2, noted, not fixed here).
- **Disk**: 54 GB free at cycle start and close — BELOW the 55 GB
  floor. Nothing was downloaded this cycle; source-only work, /tmp
  harness binaries removed.
- **Base-seed untouched** (U-66 in flight there; Windows-loop
  Session 2 flag blocks base-seed ops).

# Verification record — Linkpoint Linux, mirror cycle 32 (Dec 1, 2026)

## 1. What landed

Water fog (design §6, underwater bullet; E-4): camera-under-water
detection, the modified fog density, waterFogKS, and the
getWaterFogViewNoClip + applyWaterFogViewLinear fog term, plus the
per-sync parameter resolver, landed in Linkpoint-Android remote main
`06997212` (local `d137723`, tree `dec335ab`; parent `1840ac32`;
Android sessions 247/248, COMPLETE ~09:06 CST Dec 1, 2026),
translated to the Linux C ABI contract + parameters + harness.
Local commit `5d26e10`, pushed to Kaleaon/linkpoint-linux main as
`2798709b` (remote tree hash `1a4e65e9` == local tree hash, verified
by the pusher + independent readback; remote head read immediately
before push was still `b25b3fc1`, tree `8bc0eaad` == local parent
tree — no push race; ref updated directly, no 422; remote head
re-read after = `2798709b`, parent = `b25b3fc1`).

- Landed: E-4 C ABI contract in `include/linkpoint_base.h` (new
  "Water fog" section after the material-pass section — physical
  order follows the dependency: projector -> material term -> fog
  term; the fog term's postLighting hook is the s246 term's
  neighbour, O-FOG-1): constants `LP_WATER_FOG_F` 0.98 /
  `LP_WATER_FOG_LIGHT_CLAMP` 0.3 / `LP_WATER_FOG_DEFAULT_HEIGHT`
  20.0 / `LP_WATER_FOG_DEFAULT_DENSITY` 2.0 /
  `LP_WATER_FOG_DEFAULT_FOG_MOD` 0.25 /
  `LP_WATER_FOG_DEFAULT_COLOR_*` (0.0156, 0.149, 0.2509) /
  `LP_WATER_FOG_MIN_PATH_LENGTH` 0.1 / `LP_WATER_FOG_LIGHT_EXPONENT`
  1.7; `LpWaterFog` (fog colour sRGB + already-modified density +
  ks + water height); 6 pure functions
  (`lp_water_fog_camera_under_water` / `lp_water_fog_modified_density`
  / `lp_water_fog_ks` / `lp_water_fog_view_no_clip` /
  `lp_water_fog_apply` / `lp_water_fog_resolve`).
  `docs/E4-WATER-FOG-PARAMETERS.md` (Qt 6 consumption: Filament
  alpha/blend + masked-lit materials + per-frame refog equivalent;
  Linux parameters — resizable window, keyboard-first, XDG config,
  no new key; T1–T15 + guards; material-presence vectors M1–M6 as
  contract statements; decisions D-FOG-L1–L4; gaps + live legs
  L1–L3); `tools/e4_water_fog_harness.cpp` + stub extension +
  CMake target.
- Deliberately NOT declared: no gUnderWaterProgram surface-variant
  symbol (G-FOG-1, pending), no PBR-glint symbol (blurMultiplier ->
  roughness, x2 bind; G-FOG-2, pending), no fog symbol on opaque
  lit / terrain / prim (K-FOG-1, viewer-faithful), no
  shoreline/depth-fade symbol (G-FOG-3, CLOSED as a non-gap,
  fade = 1), no session function / refog symbol (D-FOG-L1, pure-only
  like D-MAT-L2), no second srgb symbol (D-FOG-L2 — the fog colour
  is linearised with the same EOTF as `lp_material_srgb_to_linear`).
  The `.mat` denominator clamp (`min(view.z, -1e-6)`) is NOT carried
  — the C form branches explicitly (D-FOG-L3, K-FOG-5). Grep-verified
  after the edit: `lp_projector_texture_width` still declared at
  header :7483 and `lp_material_projector_clear` at :7863 (the
  cycle-31 lesson — the anchor touched neither); `gUnderWater` /
  `glint` / `blurMultiplier` appear only in the "STILL OPEN"
  comment, never as a symbol; `opaque` appears next to fog only in
  comments stating no symbol exists (M6).
- Base surface pinned field-for-field against the landed Android
  trunk local `d137723` via `git show` (WaterFog.kt 148 lines,
  WaterFogTest.kt 14/14, prim_blend.mat + prim_lit_mask.mat diffs,
  Materials.kt refog, EnvironmentRenderer sync, WaterFogMaterialTest
  6/6, UnlitSrgbTest narrowing) — NOT from the dirty Android
  working tree (session 249's PBR-glint work is in flight there).
  Default water settings confirmed from the same commit
  (Environment.kt `DEFAULT_WATER`: fog colour (0.0156, 0.149,
  0.2509), density 2.0, fogMod 0.25).
- Base-seed untouched (U-66 in flight there; Session 2 flag blocks
  base-seed ops). Login screen + start-location control + animesh +
  E-1 + U-59 + E-3 + voice-gate + U-60 + eviction + camera +
  camera-floater + light-fade + LOD-policy + LOD-UI + retry-teleport
  + teleport-overlay + U-62 + E-3-remainder + U-64 + U-67 + U-68 +
  U-63 + spot-shadows + U-63 LANGUAGE-section + U-69 streaming +
  spot-projector + U-65 + material-pass contracts untouched.

## 2. New harness — VERIFIED

Command (from the repo root):

```
g++ -std=c++17 -Wall -Wextra -Iinclude tools/e4_water_fog_harness.cpp \
    tools/linkpoint_base_stub.cpp -o /tmp/e4_water_fog_harness
/tmp/e4_water_fog_harness
```

Compiles clean (zero warnings), runs, all 60 stub checks pass
(exit 0): constants 10, T1 3, T2 3, T3 1, T4 1, T5 1, T6 1, T7 3,
T8 5, T9 5, T10 3, T11 3, T12 1, T13 4, T14 2, T15 8, guards 6.
Every trunk golden reproduces at the trunk's 0.002 delta (T8 D
0.667608 + rgb 0.000598/0.009622/0.025401; T9 D 0.817073 + rgb
0.000407/0.006550/0.017292; T10 D 0.995967; T13 white
0.668206/0.677230/0.693009; T14 at-plane out[0] 0.996014).
Zero `[FAIL]` markers.

## 3. Prior harnesses re-run after the stub change — VERIFIED

All twenty-seven prior harnesses re-run after the stub extension
(the stub was compiled once to an object file, each harness linked
against it — same sources, same flags; /tmp binaries removed
after). Every one compiles clean with `g++ -std=c++17 -Wall
-Wextra`, zero warnings, and every call fails honestly as
`base_not_linked`. [ok] counts, identical to the prior cycles'
recorded passing counts: e1_light 13, e3_light 14, u60_text_mode
29, eviction 28, camera 73, camera_floater 36, light_fade 29,
macro 22, voice_gate 14, mesh_lod 47, lod_ui 54, teleport 32,
teleport_ui 63, u62_voice_moderation 105, e3_remainder 55,
account_creation 114, u67_recording_consent 44,
motion_interpolation 50, i18n 99, spot_shadow 53,
language_section 87, streaming 78, spot_projector 98,
omnifilter 214, material 65; login + animesh use a different
output format (no [ok] markers) but both ran and reported
`base_not_linked` honestly. Zero `[FAIL]` markers in any harness
(macro's 7 "FAILED" / teleport's 4 / teleport_ui's 9 "FAIL"
strings are the expected enum/phase names on [ok] lines, as in
prior cycles). The re-run loop's printed `rc=1` per harness is
grep's exit code for zero `[FAIL]` matches, not a harness exit
code — confirmed directly: the material harness re-run on its own
exits 0 with 65 [ok], and the e4 harness exits 0 (see §2).
Local OpenSim answers on 127.0.0.1:9000 (HTTP 404 = grid
listening; grid was UP at cycle start, no restore needed);
nothing downloaded, /tmp harness binaries removed.

## 4. Live leg (not claimed)

Live legs L1–L3 (detection + resolve, term, refog — see
`docs/E4-WATER-FOG-PARAMETERS.md` §7) wait on the base C ABI
export (link the real `liblinkpoint-base.so`), a live session,
and the Filament 3D view (M3). No live leg is claimed by this
cycle.

## 5. Not verified (pending, labelled in code and docs)

- **Qt 6 build** (no Qt 6 on VM — the Filament alpha/blend +
  masked-lit material application + per-frame refog equivalent
  are specified in docs/E4-WATER-FOG-PARAMETERS.md, not built).
- **Base .so link** (no C ABI export yet — the header remains
  a documented target contract; this section adds +0 session
  names to the freeze, which stands at 164 standalone / 174
  standing order, PROPOSED-ONLY).
- **Live legs L1–L3** (see §4).
- **O-FOG-1** postLighting hook order vs postLightingColor
  (the s246 projector term) inside Filament 1.53.4 is not pinned
  — a textured spot shining on an underwater masked face may
  escape the fog.
- **G-FOG-1** gUnderWaterProgram surface variant (pending, not
  landed); **G-FOG-2** PBR glint (blurMultiplier -> roughness,
  x2 bind; pending, not landed); **G-FOG-5** masked-fullbright
  faces share opaque `prim.mat` (trunk-side gap, inherited);
  **G-FOG-6** the water surface itself (the framebuffer sample
  that fogs opaque objects) is a later chunk.
- **animesh_harness.cpp still has NO CMake target**
  (pre-existing since cycle 2, noted, not fixed here).
- **Disk**: 54 GB free at cycle start and close — BELOW the 55 GB
  floor. Nothing was downloaded this cycle; source-only work, /tmp
  harness binaries removed.
- **Base-seed untouched** (U-66 in flight there; Session 2 flag
  blocks base-seed ops).

# Verification record — Linkpoint Linux, mirror cycle 33 (Dec 1, 2026)

## 1. What landed

U-66 Director — keyframed machinima camera (design §14): the track
model, Catmull-Rom sampler, pace model, playback machine, lock
resolver, RLVa gate hook, recorder seam, 'linkpoint-director' v1
persistence, orbit controller, and roll-aware lookAt, CORE LANDED in
linkpoint-base remote main `63b2ca34` (record `7336281c`; local
base-seed `de2298c`, tree `ea642a77`; landing record
docs/WORK-QUEUE.md:2416-2488; targeted 85/85, konanc linux_x64 clean,
153 sources; LIVE-LEG-OK vs local OpenSim), translated to the Linux
C ABI contract + parameters + harness. Local commit `57f85c5`,
pushed to Kaleaon/linkpoint-linux main as `35ae16bf` (remote tree
hash `00958ca9` == local tree hash, verified by the pusher +
independent readback; remote head read immediately before push was
still `f98c1c36`, tree `21c0968a` == local parent tree — no push
race; ref updated directly, no 422; remote head re-read after =
`35ae16bf`, parent = `f98c1c36`).

- Landed: U-66 C ABI contract in `include/linkpoint_base.h` (new
  "Director" section last, after the E-4 water-fog section — physical
  order follows the dependency, D-DIR-L1): constants
  (LP_DIRECTOR_FORMAT "linkpoint-director", VERSION 1, default
  segment 3.0 s, start delay 2000 ms, end hold 1000 ms, lock
  smoothing 0.15 s, default focus 10.0 m, fov 30..120 deg / default
  60 deg, key color "#00FF00", undo steps 100, isolation max
  targets 16); LpDirectorTrack / LpDirectorKeyframe /
  LpDirectorLockTarget, LpDirectorLens / LpDirectorIsolation,
  LpDirectorFrame (mode always Flycam, D66.21), LpOrbitState;
  enums (curve, 7 picture formats, 6 joints, focus mode, isolation
  mode/background, lock kind, 5 playback states); 34 pure functions
  (catmull_rom / nlerp / sample_at / segment_length / total_duration
  / segment_count / mean_speed / is_stop_segment / validate /
  pace_total_duration / pace_even_speed / pace_move_keyframe /
  pace_segment_duration / pace_add_keyframe / pace_delete_keyframe /
  lock_well_formed / lock_joint_offset / joint_bone_name /
  lock_smoothing_factor / format_aspect / format_label /
  frame_index / frame_presentation_ms / look_at / look_at_roll /
  roll_of / with_roll / forward / orbit_from_camera /
  orbit_camera_state / orbit_orbit / orbit_dolly / orbit_pan /
  track_to_text / track_from_text); 14 session functions
  (set_track / get_track_text / set_track_text / play / stop /
  end_for_teleport / playback_state / track_time / scrub_to /
  resume / set_live_lock / tick / frame_index_at / resolve_lock).
  Freeze delta +14 session names -> 164 -> 178 standalone /
  174 -> 188 standing order, PROPOSED-ONLY per D66.19 (recorded,
  NOT decided here); pure helpers carry no freeze count.
  `docs/U66-DIRECTOR-PARAMETERS.md` (Qt 6 consumption: timeline
  dock panel, keyframe capture/apply via the U-65 CmdLine
  `pos|focus|roll` spec, playback controls, per-account
  'linkpoint-director' v1 file under ~/.config/linkpoint/, recorder
  UI seam, format bars + rule-of-thirds overlay, green-screen key
  color, free-camera + photo-window integration, undo/redo 100
  steps; test vectors T1–T24; decisions D66.1–D66.24 carried +
  D-DIR-L1–L7; gaps + live legs L1–L5).
  `tools/director_harness.cpp` + stub extension + CMake target.
- Decisions this chunk: D-DIR-L1 header placement; D-DIR-L2
  persistence has a pure text round-trip pair so the format is
  checkable without a session (the session get/set text pair
  remains the live path); D-DIR-L3 the track struct carries
  keyframes as a caller-owned pointer + count (no fixed cap);
  D-DIR-L4 quaternions float [x,y,z,w], positions GLOBAL in the
  viewer convention (x = forward, y = left, z = up); D-DIR-L5 the
  joint rest offsets are the AvatarSkeleton chain sums (HEAD
  (-0.025, 0, 1.683), NECK (-0.025, 0, 1.607), CHEST (-0.015, 0,
  1.356), PELVIS (0, 0, 1.067), HAND_LEFT (-0.036, 0.617, 1.521),
  HAND_RIGHT (-0.036, -0.617, 1.521) — computed from the bone
  table, head length 1.683 > 0.1 and z > 0.1 as the trunk test
  pins); D-DIR-L6 no encoder / transport / grid-send / event-kind
  / RLVa symbol; D-DIR-L7 session-global signatures, no session
  handle (cf. D-U65-L6).
- Deliberately NOT declared: no encoder symbol (recording is
  shell-side; ffmpeg user-supplied, never shipped — D66.6), no
  transport symbol, no grid-send symbol (the track/playback state
  never leaves the machine — scope guard), no event-kind symbol
  (D66.7), no RLVa symbol (the gate is core-internal; denials
  surface as LP_INVALID_ARGUMENT), no ObjectAnimation feed symbol
  (base-internal), no fixed keyframe cap, no per-word / mute /
  gesture symbol. Login screen + start-location control + animesh
  + E-1 + U-59 + E-3 + voice-gate + U-60 + eviction + camera +
  camera-floater + light-fade + LOD-policy + LOD-UI + retry-teleport
  + teleport-overlay + U-62 + E-3-remainder + U-64 + U-67 + U-68 +
  U-63 + spot-shadows + U-63 LANGUAGE-section + U-69 streaming +
  spot-projector + U-65 + material-pass + E-4 water-fog contracts
  untouched; base-seed untouched (read-only reference at HEAD
  de2298c — the U-66 landing record + core files were read via
  plain reads, never edited).
- Three in-cycle corrections, kept on record: (1) the stub's
  pace_delete_keyframe first shifted times by the DELETED first
  keyframe's time (0.0 — a no-op) instead of the NEW first
  keyframe's time (3.0, the core's `remaining.first().timeSeconds`)
  — the harness's deletingFirstReZerosTimes check caught it, the
  stub was fixed, the check now passes; (2) the harness expected
  validation counts of 1 for firstKeyframeMustStayAtZero and for
  the duration/time mismatch, but the core rules produce 2 in both
  cases (the first-not-at-0 case also mismatches the duration
  against the gap; the moved-time case mismatches BOTH adjacent
  gaps) — the harness expectations were corrected to 2, the stub
  follows core exactly; (3) the persistence round-trip failed at
  first because the harness's LpDirectorLockTarget structs were
  never memset, so the 36-char UUID strncpy left id[36]
  unterminated and the serializer emitted garbage past the id —
  fixed with a terminating copy_uuid helper at all eight UUID
  sites (the stub parser already validated the UUID shape, which
  is what caught it). The stub was never at fault in (2) or (3).
  Lesson carried forward: a 36-char UUID field copied with
  strncpy(..., 36) is unterminated unless the struct was memset
  or the terminator is written explicitly — always use the
  terminating copy at UUID sites.

## 2. New harness — VERIFIED

The director harness compiles clean (`g++ -std=c++17 -Wall
-Wextra`, zero warnings) and runs — all 236 stub checks pass
(constants 13, validation 18, pace 35, sampler 27, frame clock 7,
lock targets 24, picture formats 6, roll 12, orbit 15,
persistence 34, session honesty 27, guards 18; exit 0).
Sampler/persistence goldens checked numerically at the trunk's
tolerances (vectors 1e-3, quaternions 1e-4, times/durations 1e-9,
fov 1e-5): the canonical Catmull-Rom vector (5, 11.25, 0) at u=0.5
and at sampleAt(4.5); straight midpoint (5, 10, 0); CR segment
length 10.2016 +/- 1e-3 (computed in Python, float64); the
'linkpoint-director' v1 round-trip field-for-field (times 1e-9,
positions/quaternions/fov 1e-5) plus the five trunk rejections
(wrong format, wrong version, unknown curve, malformed keyframe,
invalid track). Session calls fail honestly vs the stub
(LP_NOT_LINKED; playback_state echoes IDLE, track_time echoes 0.0;
get_track_text echoes an empty string; the stub never parrots
caller values back). No live-socket MockGrid tests; local OpenSim
answers on 127.0.0.1:9000 (HTTP 404 = grid listening; grid was UP
at cycle start, no restore needed); nothing downloaded, /tmp
harness binaries removed.

## 3. Prior harnesses re-run after the stub change — VERIFIED

All twenty-eight prior harnesses re-run after the stub extension
(the stub was compiled once to an object file, each harness linked
against it — same sources, same flags; /tmp binaries removed
after). Every one compiles clean with `g++ -std=c++17 -Wall
-Wextra`, zero warnings, and every call fails honestly as
`base_not_linked`. [ok] counts, identical to the prior cycles'
recorded passing counts: e1_light 13, e3_light 14, u60_text_mode
29, eviction 28, camera 73, camera_floater 36, light_fade 29,
macro 22, voice_gate 14, mesh_lod 47, lod_ui 54, teleport 32,
teleport_ui 63, u62_voice_moderation 105, e3_remainder 55,
account_creation 114, u67_recording_consent 44,
motion_interpolation 50, i18n 99, spot_shadow 53,
language_section 87, streaming 78, spot_projector 98,
omnifilter 214, material 65, e4_water_fog 60; login + animesh use
a different output format (no [ok] markers) but both ran rc 0 and
reported `base_not_linked` honestly. Zero `[FAIL]` markers in any
harness (macro's 7 "FAILED" / teleport's 4 / teleport_ui's 9
"FAIL" strings are the expected enum/phase names on [ok] lines,
as in prior cycles). Grep-verified after the header edit:
lp_water_fog_resolve still declared (:8073) and
lp_director_pace_delete_keyframe (:8562) — the cycle-31 lesson
applied; the header's closing guard is intact. Local OpenSim
answers on 127.0.0.1:9000 (HTTP 404 = grid listening); nothing
downloaded, /tmp harness binaries removed.

## 4. Live leg (not claimed)

Live legs L1–L5 (publish + scrub, lock, persistence, recorder,
Qt 6 — see `docs/U66-DIRECTOR-PARAMETERS.md` §6) wait on the base
C ABI export (link the real `liblinkpoint-base.so`), a live
session, and the Filament 3D view (M3). No live leg is claimed by
this cycle.

## 5. Not verified (pending, labelled in code and docs)

- Qt 6 build (no Qt 6 on this VM).
- Base .so link (no C ABI export yet — the Director section adds
  +14 session names to the freeze, which stands at 164 standalone
  / 174 standing order until the U-66 C-ABI claim lands it at
  178 / 188, PROPOSED-ONLY per D66.19).
- Live Director legs L1–L5 wait on the .so + a live session + the
  Filament 3D view (M3), Joe-gated.
- G-U66-5 Catmull-Rom tangent weighting by segment duration
  unverified (uniform form is the pinned default, D66.11);
  script-camera precedence is a core decision, not a viewer-pinned
  fact; Director notices not yet in the U-63 i18n table; Apple
  actuals UNVERIFIED-ON-APPLE; the dance-state signal does not
  exist in core yet (isDancing is false at v1).
- animesh_harness.cpp still has NO CMake target (pre-existing
  since cycle 2, not fixed here).
- Disk: 54 GB free at cycle start, 53 GB at cycle close — BELOW
  the 55 GB floor (other concurrent work consumed ~1 GB during
  the cycle; this cycle's own footprint is ~100 KB of sources).
  Nothing was downloaded this cycle; source-only work, /tmp
  harness binaries removed.
- Base-seed untouched (U-66 landed there; Session 2 flag blocks
  base-seed ops).

# Verification record — Linkpoint Linux, mirror cycle 34 (Dec 1, 2026)

## 1. What landed

Automated bug / log reporting (Joe's order, Dec 1, 2026),
mirroring the diagnostics core package landed in
linkpoint-base remote main `1acf07fd` (local base-seed
`9ab9dd4`, tree == remote tree; read-only reference —
base-seed untouched, U-67 in flight there, Session 2 flag
blocks base-seed ops). Core surface pinned field-for-field
from `LogBuffer.kt` (capacity 300, tail 200, LpLog i/w/e),
`BugReport.kt` (schema v1: id, epochMs, platform,
appVersion, kind CRASH/ERROR/MANUAL, title cap 300,
detail cap 24,000, logTail last 200, context map),
`ReportRedactor.kt` (assignment + Authorization patterns,
incl. the quoted-value `api_key "…"` fix), and
`DiagnosticsReporter.kt` (capture sync non-suspending,
flush drops only on 2xx, pendingJson/restorePending seam,
DEFAULT_ENDPOINT `https://linkpoint-reports.vercel.app/report`,
FLUSH_TIMEOUT_MS 10,000; 9 DiagnosticsTest tests pass at
landing). `docs/DIAGNOSTICS-PARAMETERS.md` (new) is the
Linux-parameters record: signal handlers + `std::set_terminate`
at startup, capture → persist → chain order, bug-reports/
under `~/.local/share/linkpoint`, flush after capture / at
launch / after login, LpLog feed + on-disk log mirror, Settings
toggle default ON + endpoint override, Help/About "Send bug
report now" (MANUAL, optional note). `tools/diagnostics_harness.cpp`
(new) + CMake target `diagnostics_harness`.
  Diagnostics C ABI contract in `include/linkpoint_base.h`
  (the "Automated bug / log reporting" section): constants
  (SCHEMA 1, PLATFORM "linux", LOG_CAPACITY 300,
  LOG_TAIL_LINES 200, TITLE_MAX 300, DETAIL_MAX 24000,
  FLUSH_TIMEOUT_MS 10000, DEFAULT_ENDPOINT, AUTO_SEND_DEFAULT 1,
  DATA_SUBDIR "linkpoint", BUG_REPORTS_DIR "bug-reports");
  enums (LpBugReportKind CRASH 0 / ERROR 1 / MANUAL 2;
  LpLogLevel INFO 0 / WARNING 1 / ERROR 2); LpBugReport
  struct (schema, id[128], epoch_ms, platform[16],
  app_version[64], kind, title[301], detail[24001] —
  logTail travels via pending_json / the tail getters, not
  in the struct); 13 counted verbs (capture, pending_count,
  pending_json, restore_pending, flush, flush_state,
  endpoint_get, endpoint_set, auto_send_get, auto_send_set,
  log_add, log_tail_count, log_tail_line) + 1 pure helper
  (lp_diagnostics_redact, no freeze count). Context travels
  inside capture() as a JSON map — no separate context-setter
  verb. The "Send bug report now" button is capture(MANUAL, …)
  with the note as detail — no separate verb.
  Freeze delta +13 counted names -> 178 -> 191 standalone /
  188 -> 201 standing order, PROPOSED-ONLY (recorded, NOT
  decided here). Deliberately NOT declared: no transport
  symbol beyond the endpoint URL — no bot token, no Telegram
  symbol anywhere; no signal-handler-install symbol (Qt shell
  code); no file-write symbol (shell persists bug-reports/
  itself); no chat/IM content ever enters a report.
  TRANSPORT HONESTY: the Vercel endpoint is WRITTEN but NOT
  DEPLOYED (team-scope 403, awaiting Joe's reconnect
  decision) — NO live leg can complete this cycle; the shell
  keeps reports QUEUED ON-DEVICE and this record states that,
  it does NOT fake a delivery. The local collector stub is
  loopback-only, for verification legs. The reports bot token
  was NOT touched (600 file, never printed).

## 2. New harness — VERIFIED

The diagnostics harness compiles clean (`g++ -std=c++17 -Wall
-Wextra`, zero warnings) and runs — all 110 stub checks pass
(constants 12, struct shape 4, redactor 24 incl. the core
DiagnosticsTest dirty string + ordinary-text vectors verbatim,
the quoted-value `api_key "…"` form, both Authorization forms,
the deliberately-narrow bare-"password hunter2" trap, context-JSON
redaction, NULL/empty/too-small failures; session verbs 44, all
failing honestly vs the stub with viewer-default echoes; models
26: ring wrap 300/200, LpLog line format, bug-reports/ path incl.
the `/` and `..` rejection, settings defaults + override,
flush points, crash-handler capture→persist→chain order, report-id
shape, transport-queued state; exit 0). The redactor is the one
verb computed by the stub FOR REAL (the core's two patterns,
icase via the regex flag); every other diagnostics verb fails
honestly as `LP_NOT_LINKED`. One check name prints with its
secret-looking literal display-redacted in the tool log
(the `password=hunter2` vector) — the harness source and the
check itself are intact; the pass is real.

## 3. Prior harnesses re-run after the stub change — VERIFIED

All twenty-nine prior harnesses re-run after the stub extension
(the stub was compiled once to an object file, each harness linked
against it — same sources, same flags; /tmp binaries removed
after). Every one compiles clean with `g++ -std=c++17 -Wall
-Wextra`, zero warnings, and every call fails honestly as
`base_not_linked`. [ok] counts, identical to the prior cycles'
recorded passing counts: e1_light 13, e3_light 14, u60_text_mode
29, eviction 28, camera 73, camera_floater 36, light_fade 29,
macro 22, voice_gate 14, mesh_lod 47, lod_ui 54, teleport 32,
teleport_ui 63, u62_voice_moderation 105, e3_remainder 55,
account_creation 114, u67_recording_consent 44,
motion_interpolation 50, i18n 99, spot_shadow 53,
language_section 87, streaming 78, spot_projector 98,
omnifilter 214, material 65, e4_water_fog 60, director 236;
login + animesh use a different output format (no [ok] markers)
but both ran rc 0 and reported `base_not_linked` honestly.
Zero `[FAIL]` markers in any harness (macro's 7 "FAILED" /
teleport's 4 / teleport_ui's 9 "FAIL" strings are the expected
enum/phase names on [ok] lines, as in prior cycles).
Grep-verified after the header edit: lp_director_resolve_lock
still declared (:8905) and all 14 lp_diagnostics_* declarations
present (:9114–:9282) — the cycle-31 lesson applied; the
header's closing guard is intact. Local OpenSim answers on
127.0.0.1:9000 (HTTP 404 = grid listening; grid was DOWN at
cycle start, restored once via opensim-instance/ensure-running.sh);
nothing downloaded, /tmp harness binaries removed.

## 4. Live leg (not claimed)

Live legs L1–L5 (capture → bug-reports/ file, relaunch restore +
dedupe, flush to the local collector stub, flush to the real
Vercel endpoint, real crash capture + chain — see
`docs/DIAGNOSTICS-PARAMETERS.md` §9) wait on the base C ABI
export (link the real `liblinkpoint-base.so`), a live session,
and the Filament 3D view (M3); L4 additionally waits on Joe's
Vercel reconnect decision. No live leg is claimed by this cycle.

## 5. Not verified (pending, labelled in code and docs)

- Qt 6 build (no Qt 6 on VM).
- Base .so link (no C ABI export yet — the diagnostics section
  adds +13 counted names to the freeze, which stands at 178
  standalone / 188 standing order until the C-ABI claim lands
  it at 191 / 201, PROPOSED-ONLY).
- Live reporting legs L1–L5 wait on the .so + a live session;
  L4 waits on Joe's Vercel reconnect decision (team-scope 403).
- animesh_harness.cpp still has NO CMake target (pre-existing
  since cycle 2, not fixed here).
- Disk: 53 GB free at cycle start and at cycle close — BELOW
  the 55 GB floor (other concurrent work consumed ~1 GB during
  earlier cycles; this cycle's own footprint is ~100 KB of
  sources). Nothing was downloaded this cycle; source-only work,
  /tmp harness binaries removed.
- Base-seed untouched (U-67 in flight there; Session 2 flag
  blocks base-seed ops).

# Verification record — Linkpoint Linux, mirror cycle 35 (Dec 1, 2026)

## 1. What landed

Layout packs + theme support, mirroring the feature landed
in Kaleaon/Linkpoint-Android remote main `4c7ea6f7` (11:56
CST, +2988/−312, 19 files; commit sha
`4c7ea6f73a94d781532fb3c6ffbe5cf1c49133b4`, read in full via
the GitHub API route this cycle). Android surface pinned
field-for-field from `theme/LayoutPacks.kt` (6 packs,
NavChrome, shapes/typography rules),
`theme/ColorContrast.kt` (WCAG 2.1, 16-step search,
prefer-light 0.35), `theme/Theme.kt`
(`buildLinkpointColorScheme` / `buildLinkpointExtraColors`,
32 slots, void overrides, blend fractions),
`theme/Palettes.kt` (24 palettes, 23 tokens each),
`data/Prefs.kt` (keys `"layout"` / `"palette"`, defaults
`"polished"` / `"ink"`), and `theme/ThemeAndLayoutTest.kt`
(135 lines: 24 palettes × 6 packs matrix).
`docs/LAYOUT-THEME-PARAMETERS.md` (new) is the
Linux-parameters record: Settings/Appearance picker,
per-install `theme.json` v1 under `~/.config/linkpoint/`,
QPalette mapping of the 32 M3 slots, corner/font
application, LCARS void handling, live legs L1–L5.
`tools/layout_theme_harness.cpp` (new) + CMake target
`layout_theme_harness`.
  Layout-packs + theme C ABI contract in
  `include/linkpoint_base.h` (the "Layout packs + theme
  support" section, last, after diagnostics): constants
  (9 packs, 24 palettes, 216 combinations, 23 tokens,
  WCAG 4.5/3.0, test thresholds 4.45/2.95, search 16
  steps, prefer-light 0.35, defaults modern_glass/ink,
  prefs keys, theme.json v1, void colours, 12 blend
  fractions, unpinned sentinel -1.0); enums (nav model,
  corner profile, density, nav chrome, font class,
  headline weight, palette family); LpLayoutPack /
  LpPaletteDef; 16 pure helpers (relative_luminance,
  contrast_ratio, blend, ensure_min_contrast,
  ensure_min_contrast_against_both, best_on_color,
  layout_count, layout_by_index, layout_by_key,
  palette_count, palette_by_index, palette_by_key,
  palette_token, token_count, token_key,
  palette_family — no freeze count); 6 counted session
  verbs (layout_get, layout_set, palette_get,
  palette_set, selection_json, reset_defaults).
  Freeze delta +6 counted names -> 191 -> 197 standalone
  / 201 -> 207 standing order, PROPOSED-ONLY.
  Design-canonical 9 packs (layout-variations.json);
  Android's 6 land under renamed keys (polished ->
  modern_glass, rule_rail -> art_deco); frutiger_aero,
  material3, cyberpunk are design-canonical but UNLANDED
  on Android — geometry_pinned == 0, unpinned sentinels,
  recorded as a parity gap, never faked as landed.
  Palette count corrected this cycle: 24 trunk-shipped,
  not the registry's 37 (13 unported registry packs are
  NOT in this contract); 9 x 24 = 216 verified
  combinations, not 333. Token count corrected this
  cycle: 23, not 24 (the first draft miscounted; the
  harness segfaulted on index 23 and the count was
  fixed — see §2).
  Deliberately NOT declared: no M3 ColorScheme builder
  (Qt has no M3 — the params doc maps the 32 slots);
  no Shapes/Typography builder (Qt-side); no picker UI
  symbol (Qt shell code); no per-screen restyle symbol
  (screens consume resolved tokens); no Filament/sky
  token symbol (sky1/sky2/gnd/gnd2 ride as palette
  tokens); no debug-intent symbol (Android-only); no
  community/registry palette symbol.

## 2. New harness — VERIFIED

`tools/layout_theme_harness.cpp` compiles clean
(`g++ -std=c++17 -Wall -Wextra`, zero warnings) + runs,
**6757 checks, 0 failures** (493 named checks + 6264
matrix pair checks over 216 combinations). Constants
(15); layout catalogue (9 packs × 16 field checks +
round-trips + chrome/family/void/unpinned counts +
fallback rules, incl. Android keys `polished` /
`rule_rail` falling back); palette catalogue (24
palettes × 7 checks + family partition 5/5/4/10 +
fallback rules); token keys (23) + 20 spot checks +
full-table FNV-1a 64 over all 552 values
(`0xCDC690D7C6412BBA`, computed in Python from
`Palettes.kt`); contrast goldens (Python float64:
7 luminance, 5 ratios, 4 blends, 9 ensure /
ensure-against-both, 4 best-on-color, all within 1 LSB
per channel / 1e-6 / 1e-4); session honesty (6 verbs
fail `LP_NOT_LINKED` with default echoes; guards);
scheme-builder model spot checks (ink × modern_glass
slots, aero × lcars void rule); the 216-combination
matrix (19 text pairs ≥ 4.45 + 8 chrome pairs ≥ 2.95
per combination, void rule, no M3 default-purple
bleed): **0 failures, worst text ratio 4.483, worst
chrome ratio 2.984** (Python float64 reference: worst
4.501 / 3.000 — the small gap is float32 vs float64
in the binary search, expected).
  Two in-cycle corrections, kept on record: (1) the
  token count was 24 in the first draft — the harness
  segfaulted on index 23 (`kThemeTokenKeys[23]` NULL:
  24-element array, 23 initialisers); counted the list
  and fixed the count to 23 everywhere (header,
  harness, docs); the token table itself was always
  right (mechanically generated). (2) Two harness
  expectations were wrong, not the stub: ink `sec`
  does not meet 3.0 chrome raw (ratio 2.23 — the
  builder moves it to `0xFF586673`); and ensure
  property checks must use the 4.45 test tolerance,
  not 4.5, because 8-bit rounding can land a hair
  under the enforced ratio.
  Local OpenSim answers on 127.0.0.1:9000 (HTTP 404 =
  grid listening; grid was UP at cycle start, no
  restore needed); nothing downloaded, /tmp harness
  binaries removed.

## 3. Prior harnesses re-run after the stub change — VERIFIED

All thirty prior harnesses re-run against the shared
stub object after the theme stub extension; every one
rc 0, zero `[FAIL]` markers: login + animesh ran rc 0
`base_not_linked` (different output format); e1_light
13, e3_light 14, u60_text_mode 29, eviction 28, camera
73, camera_floater 36, light_fade 29, macro 22,
voice_gate 14, mesh_lod 47, lod_ui 54, teleport 32,
teleport_ui 63, u62_voice_moderation 105,
e3_remainder 55, account_creation 114,
u67_recording_consent 44, motion_interpolation 50,
i18n 99, spot_shadow 53, language_section 87,
streaming 78, spot_projector 98, omnifilter 214,
material 65, e4_water_fog 60, director 236,
diagnostics 110 (counts as recorded in cycle 34;
this run confirmed rc 0 / zero FAILs for each).
Grep-verified after the header edit:
`lp_diagnostics_redact` still declared, all 22
`lp_theme_*` declarations present, header closing
guard intact.

## 4. Live leg (not claimed)

Live legs L1–L5 (picker applies pack + palette to the
login screen, selection persists via theme.json v1, all
22 screens re-themed with no per-screen hex override,
LCARS void as real split-frame geometry, the 3 unlanded
packs landing — see `docs/LAYOUT-THEME-PARAMETERS.md`
§10) wait on the base C ABI export (link the real
`liblinkpoint-base.so`), a Qt 6 build, and the Filament
3D view. No live leg is claimed by this cycle.

## 5. Not verified (pending, labelled in code and docs)

- Qt 6 build (no Qt 6 on VM).
- Base .so link (no C ABI export yet — the theme
  section adds +6 counted names to the freeze, which
  stands at 191 standalone / 201 standing order until
  the C-ABI claim lands it at 197 / 207, PROPOSED-ONLY).
- Live theme legs L1–L5 wait on the .so + Qt 6; L5
  additionally waits on the design/base landing of
  frutiger_aero, material3 and cyberpunk geometry.
- animesh_harness.cpp still has NO CMake target
  (pre-existing since cycle 2, not fixed here).
- Disk: 53 GB free at cycle start and at cycle close —
  BELOW the 55 GB floor. Nothing was downloaded this
  cycle; source-only work, /tmp harness binaries removed.
- Base-seed untouched (U-67 in flight there; Session 2
  flag blocks base-seed ops).

# Verification record — Linkpoint Linux, HUD expansion cycle (Dec 1, 2026)

## 1. What landed

HUD attachments C ABI contract + parameters + harness,
per Joe's Dec 1, 2026 directive (expand HUD work on all
setups; HUDs working the way Lumiya Viewer's do,
modernized per platform) and the normative cross-platform
contract `HUD-CONTRACT.md` in the Linkpoint goal's
`hidden_files/` (Lumiya behaviour; where Lumiya and the
desktop viewer disagree, Lumiya wins — contract §8).
Base landing is OWED (contract §10): `core/scene/Hud.kt`
beside `Attachments.kt` is the natural home, not landed
while base-seed carries an in-flight U-67 claim; base-seed
was not touched. This shell implements the §5/§6 math
locally this round through the header's pure helpers,
pinned to the contract vectors.

- `docs/HUD-PARAMETERS.md` (new): the Linux-parameters
  record — pinned contract surface, Qt 6 overlay-pass
  consumption (after the world pass, depth-clear-only
  semantics, colour never cleared), HudSafeRect as a
  render inset (never a geometry rescale, never in the
  §6 math), hit-testing before any world interaction,
  XDG persistence (`~/.config/linkpoint/hud.ini`,
  `showAttachments` default true, fail-safe to ON),
  keyboard-first chooser / pan / zoom, live legs L1–L6,
  preserved Lumiya divergences (contract §8), and the
  §9 not-modelled list.
- `tools/hud_harness.cpp` (new) + CMake target
  `hud_harness`.
- HUD attachments section in `include/linkpoint_base.h`
  (last, after layout packs + theme): point constants
  31–38 (joint `mScreen`, group 9), zoom clamp
  [0.4, 1.9], default scale 1.0; structs LpHudWornEntry
  (with '#'-name `name_hidden` flag), LpHudDisplayState,
  LpHudFit, LpHudPick, LpHudSurfaceInfo; 10 pure helpers
  (decode_point, is_hud_point, point_default,
  clamp_scale, name_listed, fit, axis_map, aspect,
  touch_convert, surface_info — no freeze count, computed
  by the stub for real); 9 counted session verbs
  (worn_count, worn_at, displayed_get, displayed_select,
  display_state_get, display_set_view, show_get,
  show_set, touch_send).
  Freeze delta +9 counted names -> 197 -> 206 standalone
  / 207 -> 216 standing order, PROPOSED-ONLY.
  Pinned semantics: point decoded from the ObjectUpdate
  State byte nibble-swapped,
  `point = ((state & 0xF0) >> 4) | ((state & 0x0F) << 4)`,
  on the linkset root only; HUD joints exist only for
  the local agent — the worn listing is the OWN avatar's
  only, HUD/world separated at ingestion; ONE displayed
  HUD, '#'-prefixed names hidden from the selection
  list, selecting resets pan offsets to 0 and scale to
  1.0, detaching the displayed HUD clears the selection;
  the attach point does NOT position the drawn HUD
  (contract §4, deliberate) — it feeds classification
  and §6 touch only; §5 fit `size = max(extentY,
  extentZ)`, `s = userScale / size` on y/z only (x
  unscaled), translate `(−minPos.x, −centreY + offsetX,
  −centreZ + offsetY)`; §4 axis map (x, y, z) ->
  (−y, z, −x), ortho x in [−aspect, +aspect],
  y in [−1, +1]; §6 touch produces ObjectGrab
  (Low 117) / ObjectDeGrab (Low 119) SurfaceInfo with
  `hx = point.y + (viewportW/2 − touchX) / viewportW`,
  `hy = point.z + (viewportW/2 − touchY) / viewportW`
  — viewport WIDTH normalizes BOTH axes, deliberate;
  "Show HUD Attachments" get/set, default ON, gates
  BOTH the overlay pass and HUD hit-testing.
  Deliberately NOT declared: no point-table symbol (the
  56-point table is base `Attachments.kt` data; only the
  8 HUD defaults are pinned, as a pure helper), no
  render / overlay-pass symbol (shell-side Filament
  work), no per-face picking symbol (shell-side ray
  work; its result enters via LpHudPick), no HUD
  particles / hover text / MOAP / edit-mode / RLVa-lock
  symbol (contract §9).
- Finisher fixes this cycle (inherited uncommitted
  work, reviewed against the contract): the harness
  did not compile — a range-for over a braced
  initializer list without `#include <initializer_list>`
  (fixed); the §5 fit vector's z-extent NDC check was
  missing (added: z-extent spans NDC [−0.5, +0.5]).
  Header, stub, parameters doc and harness otherwise
  agreed: 9 counted verbs, 10 pure helpers, freeze
  delta +9 -> 206 / 216 PROPOSED-ONLY.

## 2. New harness — VERIFIED

`hud_harness` built with g++ -std=c++17 -Wall -Wextra
against the shared stub: compiles CLEAN (zero warnings)
and runs rc 0 — **all 76 checks passed**, zero `[FAIL]`
markers. Coverage: nibble-swap pairs 31 <-> 0xF1,
35 <-> 0x32, 38 <-> 0x62, 55 <-> 0x73, 0 stays 0, and
decode round-trips every point 0..55; classification
31..38 HUD, 0/1/30/39/40/55 not; all 8 point defaults
(position + name), non-HUD / NULL refused; '#'-name
hidden, plain listed, empty / NULL not listed; zoom
clamp 0.1 -> 0.4, 5.0 -> 1.9, bounds kept; axis map
(x, y, z) -> (−y, z, −x); aspect 1080x1920 = 0.5625,
1920x1080 = 1.7778, zero height = 0; §5 fit vector
(bounds y in [−0.25, +0.25], z in [−0.5, +0.5] ->
size 1.0, s = userScale, centre lands at screen (0, 0)
at scale 1 zero offsets, z-extent spans NDC
[−0.5, +0.5], s at 1.9 = 1.9, userScale 5.0 clamped to
s 1.9, offsets feed translate Y/Z, NULL refused);
§6 touch vectors (point 35, viewport 1080x1920, centre
tap (540, 960) -> hx = 0, hy = −0.3889; point 32 tap
(0, 0) -> hx = 0.0, hy = 1.0; zero viewport / NULL
refused); SurfaceInfo build (face from pick,
Position = (0, hx, hy), UV = (u, v, 0), ST = (s, t, 0),
normal + binormal zero); toggle default ON echoed;
all 9 counted verbs fail LP_NOT_LINKED vs the stub
with the contract defaults echoed (worn 0, none
displayed, offsets 0, scale 1.0), argument validation
first (NULL / negative index / NaN ->
LP_INVALID_ARGUMENT); touch_send fills the SurfaceInfo
it would send and returns LP_NOT_LINKED — values
checkable, no send claimed.

## 3. Prior harnesses re-run after the stub change — VERIFIED

login, animesh and e1_light harnesses rebuilt against
the shared stub object and re-run: every one rc 0,
zero `[FAIL]` markers — login rc 0 `base_not_linked`
(expected vs stub), animesh rc 0 `base_not_linked`,
e1_light rc 0 all stub checks passed. (The full
thirty-harness sweep was not re-run this cycle; the
stub change is append-only at the end of the file.)

## 4. Live leg (not claimed)

Live legs L1–L6 (base .so exports the 9 counted verbs;
live login wearing a HUD with HUD/world separation and
another avatar's HUD never listed; overlay pass fitted
and centred, depth-clear-only, toggle OFF removes it;
selection UX with reset / clamp / detach-clears;
scripted HUD touch end-to-end with the §6 SurfaceInfo;
persistence via hud.ini — see
`docs/HUD-PARAMETERS.md` §7) wait on the base C ABI
export (link the real `liblinkpoint-base.so`), a Qt 6
build, and the Filament 3D view. No live HUD leg can
run on this VM (no base .so) and none is claimed by
this cycle.

## 5. Not verified (pending, labelled in code and docs)

- Qt 6 build (no Qt 6 on VM).
- Base .so link (no C ABI export yet — the HUD section
  adds +9 counted names to the freeze, which stands at
  197 standalone / 207 standing order until the C-ABI
  claim lands it at 206 / 216, PROPOSED-ONLY).
- Base-side `core/scene/Hud.kt` home (contract §10)
  owed; shells adopt it when it lands.
- Live HUD legs L1–L6 wait on the .so + Qt 6 +
  Filament 3D view.
- Disk: 53 GB free at cycle start and at cycle close —
  BELOW the 55 GB floor. Nothing was downloaded this
  cycle; source-only work, /tmp harness binaries
  removed.
- Base-seed untouched (U-67 in flight there).

# Verification record — Linkpoint Linux, mirror cycle 36 (Dec 1, 2026)

## 1. What landed

Filament 1.81 upgrade, mirroring the upgrade landed
in Kaleaon/Linkpoint-Android remote main `2199047a1` +
`3a8a7df74` + `75933f79c` (11:50–11:54 CST; toolchain
follow-ons `9e62f13c` → `ae773152`, 12:44–13:44 CST).
Commits + the `libs.versions.toml` patch read back
via the GitHub API route this cycle
(`filament = "1.53.4"` → `"1.81.0"` confirmed in the
`2199047a1` patch; `3a8a7df74` touches 6 files,
`75933f79c` touches `ReflectionsManager.kt` only).
`docs/FILAMENT-PARAMETERS.md` (new) is the
Linux-parameters record: Android source pins, the
C++ translation verified against the on-VM 1.81.0
headers, Qt 6 consumption for the future Vulkan view,
test vectors V1–V8, traps, live legs F1–F5.
`tools/filament_harness.cpp` (new) + CMake target
`filament_harness`.
  Filament 1.81 C ABI contract in
  `include/linkpoint_base.h` (the "Filament 1.81
  upgrade" section, last, after layout packs +
  theme): constants (version 1.81.0 / material
  version 81 / previous material version 53); 3 pure
  helpers (version_string, material_version,
  material_version_is_loadable — no freeze count).
  Freeze delta +0 counted names — the version pin is
  a compile-time fact, not runtime state the ABI
  drives. Freeze stands at 197 standalone / 207
  standing order, PROPOSED-ONLY (the theme section's
  +6 is the last counted delta).
  C++ spellings verified this cycle against the
  on-VM Filament 1.81.0 headers
  (`~/workspace/tools/filament/v1.81.0/tools-linux/
  filament/include/filament/`): `Scene::remove`
  (Scene.h:137, `removeEntities` alongside :147 —
  the C++ API never had the old `removeEntity`
  spelling, zero hits for it in the headers);
  `Texture::setImage` overloads (Texture.h:433 full
  form, :443 level+buffer, :453 2D form) with
  per-face upload as zoffset = face, depth 1, and
  zero `FaceOffsets` hits anywhere in the C++
  headers; `Engine::create(Backend)` (Engine.h:668);
  teardown is `Engine::destroy(swapChain)`
  (Engine.h:148, :753) — no `destroySwapChain` in
  C++ at all. JNI double-shift bug class re-verified
  NOT applicable to Linux: this repo has NO
  texture-upload symbol at all (zero `setImage` /
  `glTexImage` / JNI hits in the Linux tree — the
  fetcher is core-side, uploads are shell-side
  Filament calls not yet written), and the C++
  `setImage` takes the buffer size from the
  `PixelBufferDescriptor` the caller builds.
  Deliberately NOT declared: no Engine / Scene /
  Texture / SwapChain symbol (Filament objects live
  in the Qt shell's C++ code, not the core ABI); no
  material-compile symbol (matc runs offline at
  build time); no texture-upload symbol (same
  standing as the eviction section); no Kotlin /
  Gradle toolchain symbol (Android-only build
  system); no React/web symbol.
  Corrections to the record, kept (D-L-FILAMENT-2):
  the scope report's "0 confirmed mandatory
  migrations" was wrong (`Scene.removeEntity` →
  `Scene.remove` surfaced only by compiling against
  the real 1.81.0 AAR) and its FaceOffsets
  assumption was wrong (the overload does NOT exist
  in 1.81 — Android's 75933f79c reverted to per-face
  uploads). Descriptive "1.53.4" references elsewhere
  in the header/docs are provenance, not pins, and
  were left alone — including the pre-1.81 spelling
  `scene.removeEntity` in the header's E-3 renderer
  remainder survey comment.

## 2. New harness — VERIFIED

`tools/filament_harness.cpp` compiles clean
(`g++ -std=c++17 -Wall -Wextra`, zero warnings) + runs,
**33 checks, 0 failures** (constants 12 incl. the
string-parses-to-numbers consistency check;
`version_string` 8 incl. NULL / zero-length /
short-buffer (6, needs 7) / length-1 / exact-fit (7)
edge cases; `material_version` 4 incl. NULL;
`is_loadable` 9 over 81 / 53 / 0 / 52 / 80 / 82 /
-1 / 100 + agreement with the `LP_` constants).
  Local OpenSim answers on 127.0.0.1:9000 (HTTP 404 =
  grid listening; grid was UP at cycle start, no
  restore needed); nothing downloaded, /tmp harness
  binaries removed.

## 3. Prior harnesses re-run after the stub change — VERIFIED

All thirty prior harnesses re-run against the shared
stub object after the filament stub extension; every one
rc 0, zero `[FAIL]` markers: login + animesh ran rc 0
`base_not_linked` (different output format); e1_light
13, e3_light 14, u60_text_mode 29, eviction 28, camera
73, camera_floater 36, light_fade 29, macro 22,
voice_gate 14, mesh_lod 47, lod_ui 54, teleport 32,
teleport_ui 63, u62_voice_moderation 105,
e3_remainder 55, account_creation 114,
u67_recording_consent 44, motion_interpolation 50,
i18n 99, spot_shadow 53, language_section 87,
streaming 78, spot_projector 98, omnifilter 214,
material 65, e4_water_fog 60, director 236,
diagnostics 110, layout_theme 6757 (counts as recorded
in cycle 35; this run confirmed rc 0 / zero FAILs for
each — no harness source changed this cycle, only the
stub gained 3 functions the old harnesses never call).
Grep-verified after the header edit:
`lp_filament_version_string`,
`lp_filament_material_version`,
`lp_filament_material_version_is_loadable` declared;
all 22 `lp_theme_*` declarations present (unchanged);
all 14 `lp_diagnostics_*` declarations present (13
counted + the redact pure helper, unchanged); header closing
guard intact.

## 4. Live leg (not claimed)

Live legs F1–F5 (engine creation on Vulkan,
SwapChain creation + teardown via `Engine::destroy`,
per-face cubemap upload, load of a version-81
`.filamat` + rejection of a v53 blob, renderer
behaviour parity vs the 1.53.4-calibrated effects
audit — see `docs/FILAMENT-PARAMETERS.md` §7) wait
on the base C ABI export (link the real
`liblinkpoint-base.so`), a Qt 6 build, and the
Filament 3D view (M3/B8.11). No live leg is claimed
by this cycle.

## 5. Not verified (pending, labelled in code and docs)

- Qt 6 build (no Qt 6 on VM).
- Base .so link (no C ABI export yet — the filament
  section adds +0 counted names to the freeze, which
  stands at 197 standalone / 207 standing order,
  PROPOSED-ONLY, until the C-ABI claim lands it).
- Live renderer legs F1–F5 wait on the .so + Qt 6 +
  the Filament view; F5 additionally waits on the
  Android renderer re-verification programme (a
  Studio/Gradle full-app build and a device run are
  still owed on Android; shading drift would not show
  up as a compile error).
- animesh_harness.cpp still has NO CMake target
  (pre-existing since cycle 2, not fixed here).
- Disk: 53 GB free at cycle start and at cycle close —
  BELOW the 55 GB floor. Nothing was downloaded this
  cycle; source-only work, /tmp harness binaries removed.
- Base-seed untouched (U-67 in flight there; Session 2
  flag blocks base-seed ops).
# Verification record — Linkpoint Linux, mirror cycle 37 (Dec 1, 2026)

## 1. What landed

Script dialogs (primary) + the E-4 glint / underwater
remainder (secondary), mirroring two Android landings:
(1) script dialogs in Kaleaon/Linkpoint-Android remote
main `da6e1b062` (ScriptDialog Low 430 decode +
ScriptDialogReply Low 431 builder, dialogs StateFlow
queue cap 25 drop-oldest, `!!llTextBox!!` marker,
254-byte reply cap, ScriptDialogCard); (2) the E-4
remainder in Linkpoint-Android remote main `95f6a0fc`
(sessions 249/250: WaterGlint.kt GGX pbrPunctual +
probe-mip textureLod + underwater.mat gUnderWaterProgram
stripped variant + EnvironmentRenderer material swap;
WaterGlintTest 11/11, WaterGlintMaterialTest 5/5,
WaterUnderwaterMaterialTest 4/4; E-4 CLOSED in the
trunk). Both read via `git show` on the local Android
clone — never the dirty working tree.
`docs/SCRIPT-DIALOGS-PARAMETERS.md` (new) and
`docs/E4-GLINT-UNDERWATER-PARAMETERS.md` (new) are the
Linux-parameters records; `docs/E4-WATER-FOG-PARAMETERS.md`
§5 updated (G-FOG-1 + G-FOG-2 pending → LANDED, pointing
at the new glint section); the fog section's "STILL OPEN"
comment in the header updated the same way.
`tools/script_dialogs_harness.cpp` (new) +
`tools/water_glint_harness.cpp` (new) + two CMake targets.
  Script-dialogs C ABI contract in
  `include/linkpoint_base.h` (the "Script dialogs" section,
  after Filament): constants (msg 430/431, max pending 25,
  max reply bytes 254, marker, max buttons 12, message max
  511); `LpScriptDialog`; 5 pure functions (decode,
  reply_build, text_box_index, is_text_box,
  visible_button_count) + 5 counted session verbs (count,
  at, answer, answer_text, dismiss). Freeze delta +5.
  PBR-glint / underwater C ABI contract in
  `include/linkpoint_base.h` (the "PBR water glint +
  underwater surface variant" section, last):
  constants (roughness floor 8/255, punctual clamp 10.0,
  default blur 0.04, cubemap base 64 / levels 7, flatten
  distance 32.0); `LpWaterGlint` + `LpWaterUnderwaterParams`;
  8 pure functions (roughness, probe_lod, cubemap_levels,
  specular, punctual_normal, punctual_spec, glint resolve,
  underwater resolve) + 0 session functions. Freeze delta
  +0.
  FREEZE CORRECTION, kept on record: cycle 36's STATE entry
  said the freeze stands at 197 standalone / 207 standing
  order, but the cycle-36 repair merged the HUD leg
  (`b426ab72`), which added 9 counted session names
  (`lp_hud_worn_count`, `lp_hud_worn_at`,
  `lp_hud_displayed_get`, `lp_hud_displayed_select`,
  `lp_hud_display_state_get`, `lp_hud_display_set_view`,
  `lp_hud_show_get`, `lp_hud_show_set`, `lp_hud_touch_send`
  — verified by grep this cycle) that were never added to
  the running total. The freeze before this cycle was
  therefore 206 / 216, not 197 / 207; with this cycle's
  +5 it stands at 211 standalone / 221 standing order,
  PROPOSED-ONLY (the B8 claim owns the running total).
  Trunk pins verified this cycle: the LSL limits from the
  Second Life Wiki (LlDialog — max 12 buttons, button label
  ≤ 24 UTF-8 bytes, message < 512 bytes) ground the carrier
  bounds (D-DLG-L2); the wire byte order is little-endian
  ints + MSB-first UUIDs + str1/str2 with NUL-inclusive
  lengths (Wire.kt, read at `da6e1b062`); the material
  presence vectors M-G1–M-G5, M-U1–M-U4, M-R1 were
  verified by grep against the trunk `.mat` sources at
  `95f6a0fc` (every asserted line present; zero `220.0` /
  `glint * 3.0` / `float glint` lines and zero plain
  `texture(uEnvironmentMap, ...)` samples in water.mat;
  zero env-map / normal-map / roughness / specular /
  fresnel / `texture(` / `textureLod(` hits in
  underwater.mat).

## 2. New harnesses — VERIFIED

`tools/script_dialogs_harness.cpp` compiles clean
(g++ -std=c++17 -Wall -Wextra, zero warnings) + runs,
all 83 stub checks pass (constants 7, D1 parse 13, D2
OwnerData 3, D3 truncation 4, D4 reply build 8, reply
guards 6, D5 marker 11, mixed marker 4, carrier bounds
7, queue honesty 20; exit 0). The pure functions are
computed by the stub FOR REAL (the harness builds wire
bodies with its own little-endian writer and re-reads the
reply bytes field for field); the queue verbs fail
honestly as LP_NOT_LINKED (LP_INVALID_ARGUMENT for the
argument errors the stub can see).
`tools/water_glint_harness.cpp` compiles clean
(g++ -std=c++17 -Wall -Wextra, zero warnings) + runs,
all 78 stub checks pass (constants 6, G1–G3 16, G4–G5
10, G6–G7 8, G8–G11 12, punctual_spec guards 4, glint
resolve 7, underwater resolve 11, swap decision 3;
exit 0). The trunk goldens reproduce at the trunk's
deltas (GGX peak 1942.8094 ± 0.01, rough grey 0.039789
± 1e-6, angled (0.000670, 0.000586, 0.000503) ± 1e-6,
specular ± 1e-4).
  Two in-cycle corrections, kept on record (both were
  harness errors, not stub errors — the harness caught
  them, the stub was right): (1) the 254-byte-label reply
  check used the 128-byte out buffer (a 254-byte label
  needs 312 bytes) — fixed with a 512-byte buffer; (2)
  the zero-length-normal punctual check used viewDirZ 0,
  where the flattening term adds +1 to z and rescues the
  normal to (0,0,1) — the degenerate case is overhead
  only (viewDirZ 1, factor 0); the harness now checks
  both, and the header's D-GLINT-L4 wording was
  corrected to match.

## 3. Prior harnesses re-run after the stub change — VERIFIED

All thirty-two prior harnesses re-run (compiled against
one stub object file this cycle — the same sources, the
same flags — instead of recompiling the stub per
harness): every one rc 0, zero [FAIL] markers:
account_creation, animesh (rc 0 base_not_linked),
camera_floater, camera, diagnostics, director,
e1_light, e3_light, e3_remainder, e4_water_fog,
eviction, filament (33), hud (76), i18n,
language_section (87), layout_theme (6757), light_fade,
lod_ui, login (rc 0 base_not_linked), macro, material,
mesh_lod, motion_interpolation, omnifilter (214),
spot_projector, spot_shadow, streaming (78), teleport,
teleport_ui, u60_text_mode, u62_voice_moderation,
u67_recording_consent, voice_gate. Grep-verified after
the header edit: all 10 `lp_script_dialog_*` declarations
present (5 pure + 5 session), all 8
`lp_water_glint_*` + `lp_water_underwater_resolve`
declarations present, `lp_water_fog_resolve` /
`lp_water_fog_camera_under_water` /
`lp_water_fog_apply` still declared, header closing
guard intact. Local OpenSim answers on 127.0.0.1:9000
(HTTP 404 = grid listening; grid was UP at cycle start,
no restore needed); nothing downloaded, /tmp harness
binaries + the stub object removed.

## 4. Live legs (not claimed)

Live dialog legs L1–L4 (decode, answer, text-box,
dismiss + cap) and live glint legs L1–L3 (glint,
probe-mip, underwater-swap) wait on the base C ABI
export (link the real `liblinkpoint-base.so`), a live
session, a scripted object on the local OpenSim, and
the Filament 3D view. No live leg is claimed by this
cycle.

## 5. Not verified (pending, labelled in code and docs)

- Qt 6 build (no Qt 6 on VM).
- Base .so link (no C ABI export yet — the dialogs section
  adds +5 counted names to the freeze, the glint section
  +0, PROPOSED-ONLY; freeze stands at 211 standalone /
  221 standing order after the HUD +9 correction in §1).
- Live dialog legs L1–L4 + live glint legs L1–L3 wait on
  the .so + a live session + the Filament view; the
  dialog legs additionally need a scripted object on the
  local OpenSim.
- animesh_harness.cpp still has NO CMake target
  (pre-existing since cycle 2, not fixed here).
- Disk: 53 GB free at cycle start and at cycle close —
  BELOW the 55 GB floor. Nothing was downloaded this
  cycle; source-only work, /tmp harness binaries removed.
- Base-seed untouched (U-67 in flight there; Session 2
  flag blocks base-seed ops).


# Verification record — Linkpoint Linux, mirror cycle 39 (Dec 1, 2026)

## 1. What landed

E-7 sun shadows, mirroring the Android landing in
Kaleaon/Linkpoint-Android remote main `633acd27` (sessions
251/252/253, COMPLETE ~15:30 CST; capture note
`~/workspace/goals/linkpoint-viewer-new-version-continual-development/hidden_files/sun-shadows-s251.md`):
`SunShadow.kt` resolveSunShadowSplits (viewer formula
verbatim) + blurHappySize + detail >= 1 gate +
resolveSunShadowOptions + sunSplitCount + SUN_SPLIT_APPLY_EPSILON
0.02, SunShadowTest 9/9, WorldRenderer syncSunShadows +
CAMERA_NEAR 0.1f / CAMERA_FAR 1100f + Filament 1.81 in-place
setShadowOptions. Pinned by direct read of the local Android
tree — never the dirty working tree. Design §6 E-7 is CLOSED
(design NEW-VERSION-DESIGN.md:499, all-effects audit passage).
  Sun-shadow C ABI contract in `include/linkpoint_base.h`
  (the "Sun shadows" section, last): constants (SUN_CASCADES
  4, detail min 1, detail default 2, splits default 3,
  resolution scale 1.0, split exponent (3, 3, 2), first-split
  padding 1.25, apply epsilon 0.02, camera near 0.1 / far
  1100, far clip 256, all viewer shadow defaults incl. bias
  -0.002 / offset 0.01 / bias error -0.007 / offset error 0.0
  / noise -0.0001 / error cutoff 5.0 / FOV cutoff 0.8 /
  Gaussian (3, 2, 0) / blur size 1.4 / blur samples 4 /
  blur dist factor 0 / proj offset 0.0 / proj exponent 0.5 /
  far clip 256.0); `LpSunShadowSplits` /
  `LpSunShadowOptions` / `LpSunShadowSettings`; 7 pure
  functions (resolve_splits, blur_happy_size, enabled,
  split_count, resolve_options, needs_apply,
  default_settings) + 3 counted session verbs (sync,
  set_detail, get_detail). Freeze delta +3 → 214 standalone
  / 224 standing order, PROPOSED-ONLY.
  `docs/E7-SUN-SHADOWS-PARAMETERS.md` (new) is the
  Linux-parameters record: Qt 6 consumption (Settings
  Shadows section, per-sync apply on the ~1/s environment
  cadence, resizable-window map-size rule, keyboard-first),
  caster/receiver audit (prims + terrain cast + receive,
  water receives / never casts, sky/clouds/stars/discs
  false/false, particles cast false), the Filament
  shadow-map application as the renderer remainder
  (setShadowOptions / setShadowCaster on the light instance
  from getInstance with the 0-guard; cascadeSplitPositions
  is a setter in 1.81, not a field), test vectors §6,
  decisions D-SUN-L1–L8, gaps G-SUN-L1–L4, live legs L1–L4.
  `tools/sun_shadow_harness.cpp` (new) + CMake target.
  One harness correction during the cycle (harness error,
  not stub error): the exact-epsilon needs_apply check first
  added 0.02f to a non-zero fraction, whose float difference
  rounds a hair ABOVE epsilon — the check is built from
  0.0f instead, where the difference IS the constant. One
  stub fix during the cycle: unused-parameter warnings for
  near_clip / far_clip / camera_far in lp_sun_shadow_sync
  ((void) casts added) — zero warnings now.

## 2. Verification performed

- sun_shadow harness compiles clean (g++ -std=c++17
  -Wall -Wextra, zero warnings) + runs, all 120 stub
  checks pass (constants 12, noon splits 10, exponent
  direction 10, direction-inert 6, clamps 7, increasing 9,
  blurHappySize 7, resolve options 5, gate 3, split count 6,
  hysteresis 9, defaults 21, NULL guards 6, session
  honesty 9; exit 0). The trunk's SunShadowTest 9/9 vectors
  reproduce at the trunk's deltas (1e-3 planes, 1e-6 / 1e-5
  fractions).
- All 34 prior harnesses re-run after the stub extension,
  still base_not_linked as expected, zero compile warnings:
  e1_light 13, e3_light 14, u60_text_mode 29, eviction 28,
  camera 73, camera_floater 36, light_fade 29, macro 22,
  voice_gate 14, mesh_lod 47, lod_ui 54, teleport 32,
  teleport_ui 63, u62_voice_moderation 105, e3_remainder 55,
  account_creation 114, u67_recording_consent 44,
  motion_interpolation 50, i18n 99, spot_shadow 53,
  language_section 87, streaming 78, spot_projector 98,
  omnifilter 214, material 65, e4_water_fog 60, director
  236, diagnostics 110, layout_theme 493, filament 33,
  hud 76, script_dialogs 83, water_glint 78; login +
  animesh ran rc 0 base_not_linked (different output
  format). Macro's 7 / teleport's 4 / teleport_ui's 9
  "FAIL" strings are the expected enum/phase names on [ok]
  lines, counts matching prior cycles exactly.
- Local OpenSim answers on 127.0.0.1:9000 (HTTP 404 = grid
  listening; grid was DOWN at cycle start, restored once
  via opensim-instance/ensure-running.sh, then answered
  404 after ~20 s).

## 3. Design / spec conformance

- Split formula is the viewer formula verbatim
  (pipeline.cpp:10102–10134, first plane ×1.25); fractions
  are computed AFTER the padding (fractions[0] is the
  padded value 0.019629 at noon); BlurHappySize rounds DOWN
  to a multiple of 16; map size is the LARGER viewport
  dimension; split count is splits + 1 clamped [1, 4];
  default exponent (3, 3, 2) is direction-inert; NO
  RenderShadowMapSize / RenderShadowDarkness; bias is
  pinned for the record only, no bias symbol (D-SUN-L6);
  NO wire numbers anywhere in this section (D-SUN-L8).
- The two 1.81 traps are pinned, not copied: setters take
  the light INSTANCE from getInstance (never the entity —
  the Joe crash-fix bug class), and cascadeSplitPositions
  is a setter, not a field.
- F393.1 (script-dialog wire numbers 430/431 vs template
  190/191) is NOT touched this cycle — the Linux
  script-dialog contract is unchanged and no 430/431
  appears in any new code.

## 4. Live legs (not claimed)

Live sun-shadow legs L1–L4 (splits, map size, gate,
moon) wait on the base C ABI export (link the real
`liblinkpoint-base.so`), a live session, and the
Filament 3D view. No live leg is claimed by this cycle.

## 5. Not verified (pending, labelled in code and docs)

- Qt 6 build (no Qt 6 on VM).
- Base .so link (no C ABI export yet — the sun-shadow
  section adds +3 counted names to the freeze,
  PROPOSED-ONLY; freeze stands at 214 standalone / 224
  standing order).
- Live legs L1–L4 wait on the .so + a live session + the
  Filament 3D view; L4 additionally needs a night leg
  (sun down, moon up).
- animesh_harness.cpp still has NO CMake target
  (pre-existing since cycle 2, not fixed here).
- Disk: 52 GB free at cycle start — BELOW the 55 GB
  floor. Nothing was downloaded this cycle; source-only
  work, /tmp harness binaries removed.
- Base-seed untouched (U-67 in flight there; Session 2
  flag blocks base-seed ops).

  flag blocks base-seed ops).

# Verification record — Linkpoint Linux, mirror cycle 41 (Dec 1, 2026)

## 1. What landed

F393.1 — the script-dialog wire-number correction. The trunk fix
landed in Kaleaon/Linkpoint-Android remote main `e4b7c70f`
(~17:05 CST, verified as the live Android remote head before
this cycle's work); the shared core already had the correct
numbers (base Wire.kt:126-127). Mirrored on Linux this cycle:

- `include/linkpoint_base.h` — `LP_SCRIPT_DIALOG_MSG` 430 -> 190,
  `LP_SCRIPT_DIALOG_REPLY_MSG` 431 -> 191; the section intro,
  the Wire.kt pin, and the protocol paragraph now say 190/191
  with the F393.1 history (cycle 37 pinned 430/431 from the
  trunk's own error at da6e1b062; the official
  message_template.msg — Linden Lab v2.0, :4321 / :4347 — says
  190/191); the reply-build comment says Low-191. New
  reserved constants `LP_LARGE_GENERIC_MESSAGE_MSG` 430 and
  `LP_OBJECT_BYPASS_MOD_UPDATE_MSG` 431, so the old numbers
  can never be re-assigned to dialogs. The D-SUN-L8 note in
  the sun-shadow section now records the fix instead of the
  defect.
- `tools/script_dialogs_harness.cpp` — the two pinned-constant
  checks now assert 190/191, plus two new checks asserting
  the 430/431 reservations; header + Wire.kt pin comments
  corrected with the F393.1 note.
- `tools/sun_shadow_harness.cpp` — the F393.1 trap comment now
  records the fix (trunk e4b7c70f, Linux cycle 41) instead of
  the live defect.
- `docs/SCRIPT-DIALOGS-PARAMETERS.md` — the template pin (:7-8)
  and K-DLG-1 (:248) now say Low 190 / Low 191, with an F393.1
  correction note.
- `docs/E7-SUN-SHADOWS-PARAMETERS.md` — the D-SUN-L8 standing
  note now records the fix.

No other file carries a script-dialog 430/431: a full-tree grep
after the edits finds 430/431 only in the correction notes
themselves, in the two new reservation constants, in dated
cycle-37 / cycle-40 records (left as history), and in
unrelated numbers (0.2431899 material goldens, 1.5533430 rad,
6.943033 contrast, 0.98^10, header line refs). The decode /
reply-build / queue surface is untouched — the wire layout,
caps (25 pending, 254 reply bytes, 12 buttons, 511 message
bytes), and the stub's pure implementations never depended
on the message numbers, so no golden changes.

## 2. What did NOT change

- No base work: base-seed untouched (U-67 in flight there;
  Session 2 flag blocks base-seed ops). No WORK-QUEUE claim.
- No other contract touched: login, animesh, E-1, U-59, E-3,
  voice-gate, U-60, eviction, camera, camera-floater,
  light-fade, LOD-policy, LOD-UI, retry-teleport,
  teleport-overlay, U-62, E-3-remainder, U-64, U-67, U-68,
  U-63, spot-shadows, U-63 LANGUAGE-section, U-69 streaming,
  spot-projector, U-65, material-pass, E-4 water-fog,
  Director, diagnostics, layout-theme, Filament, HUD, E-4
  glint, and sun-shadow contracts all untouched.
- NEW-VERSION-DESIGN.md untouched — the design-doc Linux-line
  correction is session 254/255's (Android loop's) work, not
  the mirror's.

## 3. Verification (this sandbox)

All 36 harnesses compiled clean (g++ -std=c++17 -Wall -Wextra
-Iinclude, one shared stub object, zero warnings) and ran rc 0
with zero [FAIL] markers; /tmp binaries removed after.
Counts match prior cycles exactly except script_dialogs,
which rose 83 -> 85 (the two new reservation checks):

- script_dialogs 85, sun_shadow 120, water_glint 78,
  e1_light 13, e3_light 14, u60_text_mode 29, eviction 28,
  camera 73, camera_floater 36, light_fade 29, macro 22,
  voice_gate 14, mesh_lod 47, lod_ui 54, teleport 32,
  teleport_ui 63, u62_voice_moderation 105, e3_remainder 55,
  account_creation 114, u67_recording_consent 44,
  motion_interpolation 50, i18n 99, spot_shadow 53,
  language_section 87, streaming 78, spot_projector 98,
  omnifilter 214, material 65, e4_water_fog 60, director 236,
  diagnostics 110, layout_theme 493, filament 33, hud 76;
  login + animesh ran rc 0 base_not_linked (different output
  format). The macro harness's 7 / teleport's 4 /
  teleport_ui's 9 "FAILED" strings are the expected
  enum/phase names on [ok] lines, counts matching prior
  cycles exactly.
- Local OpenSim answers on 127.0.0.1:9000 (HTTP 404 = grid
  listening; grid was UP at cycle start, no restore needed).

## 4. Live legs (not claimed)

Live dialog legs L1–L4 (decode, answer, text-box, dismiss +
cap) still wait on the base C ABI export (link the real
`liblinkpoint-base.so`), a live session, and a scripted
object on the local OpenSim. The correction itself is a
contract fix: with 190/191 the shell now decodes real
ScriptDialog traffic instead of LargeGenericMessage traffic.
No live leg is claimed by this cycle.

## 5. Not verified (pending, labelled in code and docs)

- Qt 6 build (no Qt 6 on VM).
- Base .so link (no C ABI export yet; the two 430/431
  reservations are constants, not counted names — the freeze
  is unchanged at 214 standalone / 224 standing order).
- Live legs L1–L4 wait on the .so + a live session + the
  Filament 3D view.
- animesh_harness.cpp still has NO CMake target
  (pre-existing since cycle 2, not fixed here).
- Disk: 52 GB free at cycle start — BELOW the 55 GB
  floor. Nothing was downloaded this cycle; source-only
  work, /tmp harness binaries removed.
- Base-seed untouched (U-67 in flight there; Session 2
  flag blocks base-seed ops).

# Verification record — Linkpoint Linux, mirror cycle 42 (Dec 1, 2026)

## 1. What landed

linkpointMainScope() — the base shell helper. Landed in
linkpoint-base remote main `f251ca87` (Dec 1, 2026, 16:48 CST):
one file, `src/commonMain/kotlin/app/linkpoint/core/ShellScope.kt`,
`fun linkpointMainScope(): CoroutineScope = MainScope()`. Mirrored
on Linux this cycle:

- `include/linkpoint_base.h` — new "Session scope" section after
  `lp_base_version`, before Animesh. The rule: the C++ shell NEVER
  constructs a CoroutineScope; the base-side export owns the session
  scope — `lp_login` builds its ViewerSession with
  `linkpointMainScope()` as the 2nd positional (scope) argument,
  one FRESH scope per login; `lp_logout` cancels that scope;
  a second `lp_login` after `lp_logout` gets a FRESH scope, never a
  reused/cancelled one; scope lifetime is session lifetime, NOT
  window lifetime. The ShellScope.kt KDoc is quoted verbatim and
  the ViewerSession ctor is pinned (base ViewerSession.kt:97-105,
  verified against the local base-seed checkout, read-only).
- NO dedicated `lp_session_scope_*` symbol, deliberately: the scope
  is an internal detail of the export's session construction, not a
  shell-callable operation, and this header already has the session
  verbs (`lp_login` creates, `lp_logout` destroys). Adding
  `lp_session_create` / `lp_session_destroy` would invent a second,
  parallel session-lifecycle API that no shell calls and no base code
  implements. No Kotlin/Native `@CName` spelling is invented:
  `linkpointMainScope()` is a plain commonMain Kotlin function,
  already landed in base; the only spelling still to confirm on a
  real build is the generated-header name the Apple shells see
  (TODO first-Xcode-build, not a Linux concern). The stub needed NO
  extension — no new symbol exists to stub.
- `docs/SESSION-SCOPE-PARAMETERS.md` — base surface (ShellScope.kt
  verbatim, read from remote f251ca87 via the GitHub API because
  the local base-seed checkout is behind remote and lacks the file;
  ViewerSession ctor pinned from local base-seed), the five-point
  contract, why there is no symbol, Qt 6 consumption
  (SessionController login/logout call sites unchanged, scope never
  tied to a QWidget), traps, and live legs L1–L3.
- `tools/scope_harness.cpp` + CMake target — 13 checks: stub-linked
  control (`lp_base_version` "0.1.0-stub"), `lp_login` fails honestly
  base_not_linked on first/second/third login (no session, no
  scope; no stale scope reused), `lp_logout` safe with no session,
  a harness-local lifecycle model (fresh scope id per login,
  cancelled on logout, never reused — ids 1, 2, 3), scope lifecycle
  has no window input, and the pure `lp_login_describe_failure`
  still works with no session/scope behind it.

No other file carries a scope rule: the header section is the only
place the scope is recorded, and no `lp_session_*` symbol exists
anywhere in the tree (grep after the edits: the only
`lp_session` hits are the header comment naming the
not-declared symbols, the harness, and this record).

## 2. What did NOT change

- No base work: base-seed untouched (U-67 in flight there;
  Session 2 flag blocks base-seed ops). No WORK-QUEUE claim —
  the helper already landed in base remote main f251ca87.
- No other contract touched: login, animesh, E-1, U-59, E-3,
  voice-gate, U-60, eviction, camera, camera-floater,
  light-fade, LOD-policy, LOD-UI, retry-teleport,
  teleport-overlay, U-62, E-3-remainder, U-64, U-67, U-68,
  U-63, spot-shadows, U-63 LANGUAGE-section, U-69 streaming,
  spot-projector, U-65, material-pass, E-4 water-fog,
  Director, diagnostics, layout-theme, Filament, HUD, E-4
  glint, sun-shadow, and script-dialog contracts all untouched.
- `src/SessionController.cpp` untouched: no call-site change —
  the scope rule lives inside the export, behind `lp_login` /
  `lp_logout`.

## 3. Verification (this sandbox)

All 37 harnesses compiled clean (g++ -std=c++17 -Wall -Wextra
-Iinclude, one shared stub object, zero warnings) and ran rc 0
with zero [FAIL] markers; /tmp binaries removed after.
Counts match cycle 41 exactly, plus the new scope harness:

- scope 13 (new), script_dialogs 85, sun_shadow 120,
  water_glint 78, e1_light 13, e3_light 14, u60_text_mode 29,
  eviction 28, camera 73, camera_floater 36, light_fade 29,
  macro 22, voice_gate 14, mesh_lod 47, lod_ui 54, teleport 32,
  teleport_ui 63, u62_voice_moderation 105, e3_remainder 55,
  account_creation 114, u67_recording_consent 44,
  motion_interpolation 50, i18n 99, spot_shadow 53,
  language_section 87, streaming 78, spot_projector 98,
  omnifilter 214, material 65, e4_water_fog 60, director 236,
  diagnostics 110, layout_theme 493, filament 33, hud 76;
  login + animesh ran rc 0 base_not_linked (different output
  format). The macro harness's 7 / teleport's 4 /
  teleport_ui's 9 "FAILED" strings are the expected
  enum/phase names on [ok] lines, counts matching prior
  cycles exactly.
- Local OpenSim answers on 127.0.0.1:9000 (HTTP 404 = grid
  listening; grid was UP at cycle start, no restore needed).

## 4. Live legs (not claimed)

Live scope legs L1–L3 (login creates a live scope delivering caps
events/chat; second login after logout gets a fresh scope;
nothing session-scoped fires after logout) still wait on the
base C ABI export (link the real `liblinkpoint-base.so`) + a
live session on the local OpenSim. No live leg is claimed by
this cycle.

## 5. Not verified (pending, labelled in code and docs)

- Qt 6 build (no Qt 6 on VM).
- Base .so link (no C ABI export yet; this section adds ZERO
  counted names — the freeze is unchanged at 214 standalone /
  224 standing order).
- Live legs L1–L3 wait on the .so + a live session + the
  Filament 3D view.
- animesh_harness.cpp still has NO CMake target
  (pre-existing since cycle 2, not fixed here).
- Disk: 52 GB free at cycle start — BELOW the 55 GB
  floor. Nothing was downloaded this cycle; source-only
  work, /tmp harness binaries removed.
- Base-seed untouched (U-67 in flight there; Session 2
  flag blocks base-seed ops).

# Verification record — Linkpoint Linux, mirror cycle 43 (Dec 1, 2026)

## 1. What landed

U-74 Accessibility pack (design §14, Tier 2, Medium — ABSENT).
Grounded in the Apple session 347 survey (F347.1–F347.11, T1–T7),
the Windows WinUI 3 shell spec (Session 193, 936 lines, SPEC not
a claim), and the base + C-ABI claim pre-stages (Sessions 194/195).
Mirrored on Linux this cycle (remote main `2f7760cd`, local
`4f2ef64`, tree `628d0eec` == local tree, parent `6df8404d`):

- `include/linkpoint_base.h` — new "Accessibility pack (U-74)"
  section after the sun-shadow section (+447 lines). The
  five-field `# linkpoint-accessibility-settings v1` format
  (colourblind off|protan|deutan|tritan, high_contrast bool,
  text_scale system|large|extra_large, reduce_motion bool,
  captions_mode unavailable-only-in-v1), with the Okabe-Ito
  palette (8 colours), the cue-role table (spec §3: chat other
  #0072B2, chat self #009E73, chat object #E69F00; chat system
  NEVER recoloured — the cue is italic type; radar friend
  #009E73, radar stranger #D55E00, speaking #E69F00, voice
  meter #56B4E9, name-tag #0072B2, camera-preset active
  #009E73; minimap returns 0 — no host until U-79), the remap
  action enum (14 actions; toggleable: walk, fly, mouselook,
  camera orbit, push-to-talk, run; hold-only: strafe, turn,
  jump, sit/stand), the default keys (WASD + QE — only Walk
  forward -> KeyW is fixture-pinned, D-A11Y-L6), and 13 pure
  helpers computed for real in the stub (defaults, validation,
  text-scale factor 1.0/1.25/1.50 + scaled-pt goldens 16 ->
  20.0/24.0, cue-colour lookup, parse/serialize round-trip,
  toggleable/resolve, default key, conflict predicate,
  capability table, comfort FOV, Director smoothing factor
  0.1052 at 60 fps / 0.0 with reduce_motion on). Two counted
  session verbs, PROPOSED-ONLY: `lp_accessibility_get_settings`
  (writes the format text) + `lp_accessibility_set_settings`
  (takes the format text) — freeze +2 -> 216 standalone / 226
  standing order (pre-stage chain 152 -> 154 / 186 -> 188).
  Deliberate absences, recorded not faked: NO caption verb
  (blocked on the audio tap), NO high-contrast enable verb
  (no Ktheme variant minted), NO remap-table field in the core
  format (B8.5 O1 — it lives in the shell-owned controller
  mappings file).
- `tools/linkpoint_base_stub.cpp` — stub extension (+359 lines):
  all 13 pure helpers computed for real; the two session verbs
  fail honestly (LP_NOT_LINKED; the getter echoes the DEFAULT
  serialisation, never a live value; the setter never stores
  the caller's text and never refuses on content — fail-safe
  parse IS the validation).
- `tools/accessibility_harness.cpp` + CMake target — 163 checks,
  ALL OK, first run (after one harness-side fix: a lambda
  returning mixed int/bool — the stub and header were right,
  the harness was wrong). The harness counts checks live (the
  `checks` counter, printed at the end) instead of a hardcoded
  literal — the hardcoded form miscounted twice in prior
  cycles and a live counter cannot drift from the checks run.
- `docs/U74-ACCESSIBILITY-PARAMETERS.md` — Qt 6 consumption:
  the ninth Settings category (ACCESSIBILITY pane, M2 row
  states), the remap editor (KEYBOARD table + hold↔toggle
  column + conflict banner), the cue-swap hosts by milestone,
  the persistence file
  (`~/.config/linkpoint/accessibility/<account>/accessibility-settings.txt`),
  the Linux row texts (captions: no system live-captions
  fallback on Linux; screen reader: Orca/AT-SPI), live legs
  L1–L6, and decisions D-A11Y-L1–L10 + gaps G-A11Y-L1–L7.

No other file carries an accessibility rule: the header section
is the only place the format is recorded, and no
`lp_accessibility` symbol exists anywhere else in the tree
(grep after the edits: the only hits are the header section,
the stub, the harness, this record, and the parameters doc).

## 2. What did NOT change

- No base work: base-seed untouched (U-67 in flight there;
  Session 2 flag blocks base-seed ops). No WORK-QUEUE claim —
  no U-74 base half exists (no queue item, only the pre-stage).
- No other contract touched: login, animesh, E-1, U-59, E-3,
  voice-gate, U-60, eviction, camera, camera-floater,
  light-fade, LOD-policy, LOD-UI, retry-teleport,
  teleport-overlay, U-62, E-3-remainder, U-64, U-67, U-68,
  U-63, spot-shadows, U-63 LANGUAGE-section, U-69 streaming,
  spot-projector, U-65, material-pass, E-4 water-fog,
  Director, diagnostics, layout-theme, Filament, HUD, E-4
  glint, sun-shadow, script-dialog, and session-scope
  contracts all untouched.
- `src/SessionController.cpp` untouched: no call-site change —
  the accessibility surface lives behind `lp_accessibility_
  get_settings` / `lp_accessibility_set_settings` once the
  export lands.

## 3. Verification (this sandbox)

All 38 harnesses compiled clean (g++ -std=c++17 -Wall -Wextra
-Iinclude, one shared stub object, zero warnings) and ran rc 0
with zero [FAIL] markers; /tmp binaries removed after.
Counts match cycle 42 exactly, plus the new accessibility
harness:

- accessibility 163 (new), scope 13, script_dialogs 85,
  sun_shadow 120, water_glint 78, e1_light 13, e3_light 14,
  u60_text_mode 29, eviction 28, camera 73, camera_floater 36,
  light_fade 29, macro 22, voice_gate 14, mesh_lod 47,
  lod_ui 54, teleport 32, teleport_ui 63,
  u62_voice_moderation 105, e3_remainder 55,
  account_creation 114, u67_recording_consent 44,
  motion_interpolation 50, i18n 99, spot_shadow 53,
  language_section 87, streaming 78, spot_projector 98,
  omnifilter 214, material 65, e4_water_fog 60, director 236,
  diagnostics 110, layout_theme 493, filament 33, hud 76;
  login + animesh ran rc 0 base_not_linked (different output
  format). The macro harness's 7 / teleport's 4 /
  teleport_ui's 9 "FAILED" strings are the expected
  enum/phase names on [ok] lines, counts matching prior
  cycles exactly.
- Local OpenSim answers on 127.0.0.1:9000 (HTTP 404 = grid
  listening; grid was UP at cycle start, no restore needed).

## 4. Live legs (not claimed)

Live accessibility legs L1–L6 (login push once even when
defaults; row flips round-trip the file and follow the
session flags; remap + hold↔toggle latch proven by
keyboard-driven movement vs the local OpenSim; largest text
size in fr/ja with no truncation; reduce motion crossfade
with the E-3 light fade unchanged + Director smoothing 0
with the flag on; captions row honest on a live session)
still wait on the base C ABI export (link the real
`liblinkpoint-base.so`) + a live session on the local
OpenSim. No live leg is claimed by this cycle.

## 5. Not verified (pending, labelled in code and docs)

- Qt 6 build (no Qt 6 on VM).
- Base .so link (no C ABI export yet; this section adds +2
  counted names — the freeze moves to 216 standalone / 226
  standing order, PROPOSED-ONLY until the C-ABI claim
  freezes it).
- Live legs L1–L6 wait on the .so + a live session + the
  Filament 3D view.
- animesh_harness.cpp still has NO CMake target
  (pre-existing since cycle 2, not fixed here).
- Disk: 52 GB free at cycle start — BELOW the 55 GB
  floor. Nothing was downloaded this cycle; source-only
  work, /tmp harness binaries removed.
- Base-seed untouched (U-67 in flight there; Session 2
  flag blocks base-seed ops).

# Verification record — Linkpoint Linux, mirror cycle 44 (Dec 1, 2026)

## 1. What landed

U-79 Live minimap + waypoints (design §14), shell spec LANDED by
the Windows loop (session 222, COMPLETE ~19:25 CST — 790 lines,
§§0–17). Translated to Linux parameters this cycle:

- `include/linkpoint_base.h` — new "Live minimap + waypoints
  (U-79)" section. Zoom spans CLOSE 64 / MEDIUM 128 / FAR 256 m
  (default MEDIUM; the SL spans are unpinned O353.2 — the shell's
  steps are a stand-in, never presented as the SL values);
  LpMinimapWaypoint (region handle + x/y/z + source map-tap /
  chat-link / promoted-ping + created time + sender/type for
  promoted pings) and LpMinimapMarker (kind, id, name, x/y/z,
  distance, bearing, altitude mark, edge-clamped, leader, px/py);
  marker kinds self/friend/other/party/ping-pin/waypoint-flag/
  edge-arrow, shapes never colour-only (U-74 cue table);
  10 pure helpers computed for real in the stub (zoom span,
  bearing atan2(dx,dy) from north, distance, 8-way direction
  word, north-up projection, edge clamp, region-handle math
  ((blockX*256)<<32)|(blockY*256) per ViewerSession.kt:5075,
  4 m arrival rule (PROPOSED, O353.4), 10 m altitude-mark
  threshold (PROPOSED, O353.3), `# linkpoint-waypoint v1`
  serialize/parse with fail-safe parse — a corrupt file means
  NO waypoint, never a guessed position). Four counted session
  verbs, PROPOSED-ONLY: `lp_minimap_capabilities_json` (keys
  minimap, waypoint_set, waypoint_teleport, rotate,
  edge_indicator, markers, party_markers, ping_pins) +
  `lp_minimap_waypoint_set` / `lp_minimap_waypoint_clear` /
  `lp_minimap_waypoint_teleport` (direct-handle verb, claim-gated
  D-U79-8) — freeze +4 -> 220 standalone / 230 standing order
  (the pre-stage shape, provisionally +4 → 177 / 243 in the
  Windows freeze chain; the Linux chain is separate). The claim
  may fold the capabilities keys into
  `lp_map_capabilities_json` instead — one owner per key either
  way (audit C10). Deliberate absences, recorded not faked: NO
  `lp_minimap_waypoint_get` — the waypoint is read from
  `lp_ping_json`'s `waypoint` field (U-75 §8, audit C10), and
  Linux has no `lp_ping_json` yet, so the read path is a U-75
  dependency, not a second getter; NO `lp_region_json` /
  `lp_map_snapshot_json` / `lp_map_lookup` / `lp_party_*` (owned
  by the map / U-75 / U-78 surfaces); NO rotate/heading symbol
  (M3-gated, compass convention unverified — G-U79-12); NO
  teleport synthesis from `lp_teleport(region_name, …)` (the
  verb takes the handle directly, D-U79-S6); NO new event kind
  (refresh rides LP_EVENT_NEARBY (3) + LP_EVENT_REGION (7) +
  LP_EVENT_PING + the 1 s poll); NO minimap object blocks, NO
  beacon symbol (M3), NO tile-fetch symbol.
- `tools/linkpoint_base_stub.cpp` — stub extension: all 10 pure
  helpers computed for real; the four session verbs fail honestly
  (LP_NOT_LINKED; the capabilities getter echoes the all-false
  JSON, never a live value; the waypoint setter validates args
  and never stores).
- `tools/u79_minimap_harness.cpp` + CMake target — 75 checks,
  ALL OK, first clean run (after two fixes before the clean run:
  one harness-side literal — block (1,0) is 256<<32, not 1<<32 —
  and two `-Wcomment` warnings from `*px/*py` inside header
  comments, reworded; the stub and the math were right both
  times). The harness counts checks live (the `checks` counter)
  instead of a hardcoded literal — the hardcoded form miscounted
  twice in prior cycles and a live counter cannot drift from the
  checks run.
- `docs/U79-MINIMAP-WAYPOINTS-PARAMETERS.md` — Qt 6 consumption:
  M2 strip at the top of the MAP tab (300×300 px, resizable
  window, keyboard-first Tab/arrows/Enter/Esc); M3 corner overlay
  256×256 px as specified-not-built; marker-kind table with the
  U-74 Okabe-Ito cues (friend #009E73 filled circle, stranger
  #D55E00 hollow diamond); waypoint set paths (map tap /
  full-map tap / chat link / promoted ping); cross-region
  region-name + bearing line, never a dot; persistence proposal
  (`~/.config/linkpoint/waypoints/<account>/waypoint.txt`,
  claim decides — session-local until then); text-mode MARKERS
  section; live legs L1–L7; Linux decisions D-U79-L1–L6 +
  gaps G-U79-L1–L2.
- Base pins re-verified live this cycle at local base-seed HEAD
  `9ab9dd4` (read-only): `net/Messages.kt:1667` / `:1713` /
  `:411`, `tools/MapTiles.kt:8` / `:20` / `:22`,
  `ViewerSession.kt:113-114` / `:2654` / `:3109` / `:5058` /
  `:5075` / `:5132`, `model/Models.kt:60` / `:69` / `:75` /
  `:80`; zero waypoint/marker/ping/beacon types in `commonMain`
  (re-grepped this cycle). No U-79 queue item exists
  (WORK-QUEUE.md 0 mentions — Session 221 F-U79-S3, unchanged);
  no claim made; base-seed untouched (U-67 in flight there;
  Session 2 flag blocks base-seed ops).

No other file carries a minimap rule: the header section is the
only place the contract is recorded, and no `lp_minimap` symbol
exists anywhere else in the tree (grep after the edits: the only
hits are the header section, the stub, the harness, this record,
and the parameters doc).

## 2. What did NOT change

- No base work: base-seed untouched (U-67 in flight there;
  Session 2 flag blocks base-seed ops). No WORK-QUEUE claim —
  no U-79 queue item exists (G-U79-10).
- Login screen + start-location control + animesh + E-1 + U-59 +
  E-3 + voice-gate + U-60 + eviction + camera + camera-floater +
  U-74 contracts untouched; `src/SessionController.cpp`
  untouched (no call-site change — the minimap has no session
  verb to call until the export lands).
- No ROTATE wiring (M3-gated, no verified heading source). No
  teleport synthesis from `teleport(regionName, …)`. No base
  half landed, no C-ABI claim frozen.

## 3. Verification (this sandbox)

All 39 harnesses compiled clean (g++ -std=c++17 -Wall -Wextra
-Iinclude, one shared stub object, zero warnings) and ran rc 0
with zero real [FAIL] markers; /tmp binaries removed after.
Counts match cycle 43 exactly, plus the new u79 minimap harness:

- u79_minimap 75 (new), accessibility 163, scope 13,
  script_dialogs 85, sun_shadow 120, water_glint 78, e1_light 13,
  e3_light 14, u60_text_mode 29, eviction 28, camera 73,
  camera_floater 36, light_fade 29, macro 22, voice_gate 14,
  mesh_lod 47, lod_ui 54, teleport 32, teleport_ui 63,
  u62_voice_moderation 105, e3_remainder 55,
  account_creation 114, u67_recording_consent 44,
  motion_interpolation 50, i18n 99, spot_shadow 53,
  language_section 87, streaming 78, spot_projector 98,
  omnifilter 214, material 65, e4_water_fog 60, director 236,
  diagnostics 110, layout_theme 493, filament 33, hud 76;
  login + animesh ran rc 0 base_not_linked (different output
  format). The macro harness's 7 / teleport's 4 /
  teleport_ui's 9 "FAILED" strings are the expected
  enum/phase names on [ok] lines, counts matching prior
  cycles exactly.
- Local OpenSim answers on 127.0.0.1:9000 (HTTP 404 = grid
  listening; grid was UP at cycle start, no restore needed).

## 4. Live legs (not claimed)

Live minimap legs L1–L7 (minimap live + vector fallback on
OpenSim; waypoint set paths incl. cross-region chat-link row;
arrival clear at 3.61 m / keep at 5 m; edge clamp + party
gating; ping pins 8 s + promote; text-mode MARKERS section +
narrator; persistence round-trip if the claim decides for it)
still wait on the base C ABI export (link the real
`liblinkpoint-base.so`) + a live session on the local OpenSim +
the U-75 ping surface (`lp_ping_json`) and the map surface
(`lp_region_json`, `lp_map_snapshot_json`) landing in this
header. No live leg is claimed by this cycle.

## 5. Not verified (pending, labelled in code and docs)

- Qt 6 build (no Qt 6 on VM).
- Base .so link (no C ABI export yet; this section adds +4
  counted names — the freeze moves to 220 standalone / 230
  standing order, PROPOSED-ONLY until the C-ABI claim
  freezes it).
- Live legs L1–L7 wait on the .so + a live session + the U-75
  ping surface + the map surface.
- animesh_harness.cpp still has NO CMake target
  (pre-existing since cycle 2, not fixed here).
- Disk: 52 GB free at cycle start — BELOW the 55 GB
  floor. Nothing was downloaded this cycle; source-only
  work, /tmp harness binaries removed.
- Base-seed untouched (U-67 in flight there; Session 2
  flag blocks base-seed ops).

# Verification record — Linkpoint Linux, mirror cycle 45 (Dec 1, 2026)

## 1. What landed

E-5 Glow / bloom (design §6), CLOSED in the Android trunk
(session 256, COMPLETE ~20:xx CST — Filament post-processing
route DECIDED). Mirrored to Linux parameters this cycle:

- `include/linkpoint_base.h` — new "Glow / bloom (E-5)"
  section. LpGlowSettings with the twelve `RenderGlow*`
  viewer defaults (enabled true, iterations 2, lumWeights
  (1,0,0), maxExtractAlpha 0.25, minLuminance 9999 INERT,
  resolutionPow 9, hdr false, strength 0.325,
  warmthAmount 0, warmthWeights (1,0.5,0.7), width 1.3,
  noise true — `settings.xml` lines :8970–:9099 at
  cf58687); LpGlowBloomOptions (enabled, strength clamped
  [0,1], resolution, levels 3–12, threshold always 1,
  blend_additive always 1); seven pure helpers computed
  for real in the stub (lp_glow_buffer_resolution —
  512-clamped; lp_glow_blur_pass_count — iterations × 2;
  lp_glow_blur_delta — width / glow_res, halved when pow
  < 9, glow_res under the 1024 clamp; lp_glow_extract_
  luminance / _warmth / _alpha — glowExtractF.glsl:48-49
  /:61; lp_glow_resolve_bloom — strength 0.325 /
  resolution 512 / levels 4 / threshold true / blend
  ADD); lp_glow_defaults filler. Two counted session
  verbs, PROPOSED-ONLY: lp_glow_get_settings /
  lp_glow_set_settings — freeze +2 -> 222 standalone /
  232 standing order. Deliberate absences, recorded not
  faked: NO custom extract/blur/combine chain symbols (the
  Filament route is decided); NO noise/dither symbol (no
  noise input on BloomOptions); NO width-knob symbol
  (RenderGlowWidth has no Filament analogue — the delta
  formula is recorded only); NO minLuminance setter that
  pretends to work (the default 9999 is carried, marked
  INERT); NO emissive-alpha / PASS_GLOW registration
  symbol (still open after the trunk chunk); NO
  tone-mapping symbol beyond the recorded LINEAR rule.
- `tools/linkpoint_base_stub.cpp` — stub extension: all
  eight pure helpers computed for real (smoothstep over
  the viewer formulas); the two session verbs fail
  honestly (LP_NOT_LINKED; the getter echoes the twelve
  viewer defaults, never a live value; the setter
  validates args — NULL / NaN / negative iterations /
  resolution_pow outside [0, 30] — and never stores).
- `tools/glow_harness.cpp` + CMake target — 63 checks,
  ALL OK (after one fix before the clean run: a
  harness-side literal — blur delta at pow 8 is 1.3/512,
  not 1.3/2048, because glow_res at pow 8 is 256 and the
  halving gives 1.3/256/2; the stub and the formula were
  right). The harness counts checks live (the `checks`
  counter) instead of a hardcoded literal — the
  hardcoded form miscounted twice in prior cycles and a
  live counter cannot drift from the checks run.
- `docs/E5-GLOW-BLOOM-PARAMETERS.md` — Qt 6 consumption:
  Filament View.setBloomOptions + LINEAR tone mapping +
  post-processing gate; Settings → Graphics pane (Glow
  toggle, strength slider, advanced iterations /
  resolutionPow fields; NO minLuminance / width / noise
  controls); ~1/s applied-options-gated sync cadence;
  per-account XDG config; the honest mismatch (Filament
  blooms ANY pixel over 1.0, the viewer blooms only the
  glow alpha — on-device tuning owed); test vectors;
  live leg + pending.
- Authority check: design §6 E-5 and the trunk's Glow.kt
  were compared field-for-field this cycle — NO
  DIVERGENCE (same twelve defaults, same 512 / 4 / ADD /
  threshold-true resolution, same delta formula, same
  inert-minLuminance note). The Android tree was read
  ONLY (its session-256 work is unverified; no GlowTest
  result is cited anywhere here). Base-seed is read-only
  reference only (local HEAD 9ab9dd4) — NOT touched
  (U-67 in flight there; flag-blocked). NO WORK-QUEUE
  claim.

No other file carries a glow rule: the header section is
the only place the contract is recorded, and no `lp_glow`
symbol exists anywhere else in the tree (grep after the
edits: the only hits are the header section, the stub,
the harness, this record, and the parameters doc).

## 2. What did NOT change

- No base work: base-seed untouched (U-67 in flight
  there; flag-blocked). No WORK-QUEUE claim.
- Login screen, start-location control, and all 39 prior
  contracts untouched; src/SessionController.cpp
  untouched. The animesh harness's missing CMake target
  was NOT fixed here (pre-existing since cycle 2,
  separate item — noted again below).
- No other platform's tree was touched (Android tree
  read-only).

## 3. Verification (this sandbox)

All 40 harnesses compiled clean (g++ -std=c++17 -Wall
-Wextra -Iinclude, one shared stub object, zero warnings)
and ran rc 0 with zero real [FAIL] markers; /tmp binaries
removed after. Counts match cycle 44 exactly, plus the
new glow harness:

- glow 63 (new), u79_minimap 75, accessibility 163,
  scope 13, script_dialogs 85, sun_shadow 120,
  water_glint 78, e1_light 13, e3_light 14,
  u60_text_mode 29, eviction 28, camera 73,
  camera_floater 36, light_fade 29, macro 22,
  voice_gate 14, mesh_lod 47, lod_ui 54, teleport 32,
  teleport_ui 63, u62_voice_moderation 105,
  e3_remainder 55, account_creation 114,
  u67_recording_consent 44, motion_interpolation 50,
  i18n 99, spot_shadow 53, language_section 87,
  streaming 78, spot_projector 98, omnifilter 214,
  material 65, e4_water_fog 60, director 236,
  diagnostics 110, filament 33, hud 76;
  layout_theme prints 6757 checks in its own summary
  line (its `checks` counter folds in the 216-combination
  matrix pair checks); the cycle-44 record listed 493 for
  this harness, so the counting basis differs — flagged,
  not explained, and 0 failures either way; login +
  animesh ran rc 0 base_not_linked
  (different output format). The macro harness's 7 /
  teleport's 4 / teleport_ui's 9 "FAILED" strings are the
  expected enum/phase names on [ok] lines, counts
  matching prior cycles exactly.
- Local OpenSim answers on 127.0.0.1:9000 (HTTP 404 =
  grid listening; grid was UP at cycle start, no restore
  needed).

## 4. Live legs (not claimed)

The live E-5 leg (glow on/off vs a live session, strength
/ resolution / levels read-back through the Filament view,
the 1.0-threshold selection on a glowing face, the
honest-mismatch check, on-device tuning) still waits on
the base C ABI export (link the real
`liblinkpoint-base.so`) + the Filament 3D view. No live
leg is claimed by this cycle.

## 5. Not verified (pending, labelled in code and docs)

- Qt 6 build (no Qt 6 on VM).
- Base .so link (no C ABI export yet; this section adds
  +2 counted names — the freeze moves to 222 standalone /
  232 standing order, PROPOSED-ONLY until the C-ABI claim
  freezes it).
- Live E-5 leg waits on the .so + the Filament 3D view.
- Emissive-alpha vertex attribute + PASS_GLOW
  registration and the TYPE_EMISSIVE-alpha → image-alpha
  formula are still open (trunk remainder, not a Linux
  deviation).
- animesh_harness.cpp still has NO CMake target
  (pre-existing since cycle 2, not fixed here).
- Disk: 52 GB free at cycle start — BELOW the 55 GB
  floor. Nothing was downloaded this cycle; source-only
  work, /tmp harness binaries removed.
- Base-seed untouched (U-67 in flight there; Session 2
  flag blocks base-seed ops).

# Verification record — Linkpoint Linux, mirror cycle 50 (Dec 1, 2026)

## 1. What landed

U-51 Area Search + permanent derender (design §14), CORE
LANDED in linkpoint-base remote main `cdd5a778` (local
`57b2364`, tree `03b9858d`, claim `9fb20cbf`; suite 880 → 905,
+25; live legs A+C green against the local OpenSim).
Mirrored to Linux parameters this cycle:

- `include/linkpoint_base.h` — new "Area Search +
  permanent derender (U-51)" section. LpObjectProperties
  (the ObjectPropertiesFamily reply, field for field — NO
  creator field, the reply has no CreatorID), LpAreaQuery
  with the defaults rootOnly = true / includeAvatars =
  includeAttachments = false, LpAreaHit (object id + name /
  description / owner / distance + has_distance /
  has_properties flags), the 15 s properties timeout and
  the 762 in-flight cap, the v1 blacklist header constant,
  and the twelve counted session verbs
  lp_properties_request / lp_area_search / lp_derender /
  lp_underender / lp_is_derendered / lp_blacklist_asset /
  lp_unblacklist_asset / lp_is_blacklisted / lp_is_hidden /
  lp_blacklist_load / lp_blacklist_text / lp_blacklist_list
  (+12, PROPOSED-ONLY — the C-ABI claim freezes them).
  Pure helpers lp_area_query_defaults /
  lp_blacklist_serialize / lp_blacklist_deserialize are NOT
  counted — they are shell-side math / file-format helpers
  computed for real by the stub. Base surface verified
  field-for-field against local base-seed HEAD 9ab9dd4
  (AreaSearch.kt, ObjectProperties.kt, Wire.kt:55-60,
  Messages.kt:340-367/:589-608/:1653-1667,
  ViewerSession.kt:84/:91/:673/:676/:679/:686/:696/:1381/
  :2085/:2128/:2149-2155/:2163-2169/:2179/:2183/:2188/:2191)
  — the brief's remote pins match this tree line for line,
  so no API read was needed.
- `docs/U51-AREA-SEARCH-PARAMETERS.md` — the Qt 6
  consumption: search floater controls + result list +
  row actions (teleport-to / derender / blacklist),
  candidate-asset picker order (sculpt/mesh, textures,
  PBR materials; deduped; sound NOT a candidate), the
  Asset Blacklist manager + the XDG per-account file
  (`# linkpoint-asset-blacklist v1`, one asset UUID per
  line, sorted; no names/types/dates), the Pass-1
  draw-loop predicate, test vectors T1–T10 + live legs
  L1–L10, and the pinned traps.
- `tools/u51_area_search_harness.cpp` + stub extension +
  CMake target — 84 checks, 0 failures.
- `docs/VERIFICATION.md` — this record.

Deliberately NOT declared: no ObjectSelect symbol (the
divergence is deliberate — properties come from
RequestObjectPropertiesFamily, never the selection); no
SimObject / SceneStore accessor (the search verb returns
LpAreaHit rows; lp_is_hidden takes the object id +
candidate assets the shell already holds); no creator
symbol; no Firestorm wide-filter symbols (locked /
physical / temporary / phantom, sale-price range, click
action, permissions); no blacklist-file I/O symbol (only
the file TEXT crosses the ABI); no Filament / renderer
symbol; no full Firestorm Area Search menu (search floater
+ blacklist manager + teleport-to / derender / blacklist
actions only).

## 2. What did NOT change

Login screen + start-location control + animesh + E-1 +
U-59 + E-3 + voice-gate + U-60 + eviction + camera +
camera-floater + fade + LOD + U-61/U-62/U-63/U-64/U-65/
U-66/U-67/U-68/U-69/U-74/U-79 + E-4/E-5/E-7 contracts
untouched; base-seed untouched (U-67 in flight there;
Session 2 flag blocks base-seed ops). The header's
terrain note is honest about the gap: Firestorm's
isSearchableObject excludes VO_SURFACE_PATCH, but the
core's isAreaCandidate models avatar / root / attachment
only and carries no terrain check — a terrain entry, if
one ever appeared in the snapshot, is the shell's to drop,
not a core filter; no symbol here invents one.

## 3. Verification (this sandbox)

All 41 harnesses compiled clean (g++ -std=c++17 -Wall
-Wextra -Iinclude, zero warnings) and ran rc 0 with zero
real [FAIL] markers; /tmp binaries removed after.
TOTAL 3205 [ok] = 3121 baseline + 84 new U-51 checks,
0 failures. Counts match cycle 45 exactly, plus the new
u51 harness:

- u51_area_search 84 (new), glow 63, u79_minimap 75,
  accessibility 163, scope 13, script_dialogs 85,
  sun_shadow 120, water_glint 78, e1_light 13,
  e3_light 14, u60_text_mode 29, eviction 28, camera 73,
  camera_floater 36, light_fade 29, macro 22,
  voice_gate 14, mesh_lod 47, lod_ui 54, teleport 32,
  teleport_ui 63, u62_voice_moderation 105,
  e3_remainder 55, account_creation 114,
  u67_recording_consent 44, motion_interpolation 50,
  i18n 99, spot_shadow 53, language_section 87,
  streaming 78, spot_projector 98, omnifilter 214,
  material 65, e4_water_fog 60, director 236,
  diagnostics 110, layout_theme 493, filament 33,
  hud 76; login + animesh ran rc 0 base_not_linked
  (different output format). The macro harness's 7 /
  teleport's 4 / teleport_ui's 9 "FAILED" strings are the
  expected enum/phase names on [ok] lines, counts
  matching prior cycles exactly. The layout_theme
  count-basis discrepancy is known (its summary line prints
  6757 checks, folding in the 216-combination matrix pair
  checks; the [ok] lines counted here are 493) — 0 failures
  either way, not chased.
- Local OpenSim answers on 127.0.0.1:9000 (HTTP 404 =
  grid listening; grid was UP at cycle start, no restore
  needed).

## 4. Live legs (not claimed)

The live U-51 legs L1–L10 (property fetch against the local
OpenSim, search with/without property filters, derender +
blacklist round-trip incl. re-rez staying hidden, file
persistence + corrupt-file fail-safe + Firestorm-file
empty-set, 762-cap burst, 15 s timeout retriability) still
wait on the base C ABI export (link the real
`liblinkpoint-base.so`) + the Filament 3D view + a live
session on the local OpenSim. No live leg is claimed by
this cycle.

## 5. Not verified (pending, labelled in code and docs)

- Qt 6 build (no Qt 6 on VM).
- Base .so link (no C ABI export yet; this section adds
  +12 counted names — the freeze moves to 234 standalone /
  244 standing order, PROPOSED-ONLY until the C-ABI claim
  freezes it).
- Live U-51 legs L1–L10 wait on the .so + the Filament 3D
  view + a live session.
- The search floater + Asset Blacklist manager widgets are
  specified in docs/U51-AREA-SEARCH-PARAMETERS.md, not
  built.
- animesh_harness.cpp still has NO CMake target
  (pre-existing since cycle 2, not fixed here).
- Disk: 52 GB free at cycle start — BELOW the 55 GB
  floor. Nothing was downloaded this cycle; source-only
  work, /tmp harness binaries removed.
- Base-seed untouched (U-67 in flight there; Session 2

# Verification record — Linkpoint Linux, mirror cycle 51 (Dec 1, 2026)

## 1. What landed

E-5 emissive-alpha + PASS_GLOW remainder (design §6),
CLOSED in the Android trunk (session 258, COMPLETE
~22:25 CST Dec 1, 2026; remote main `8a01681ab`, tree
`f87607bb`, verified via the GitHub API; local reference
`b86dac8` is the same commit content — same author/date/
message, same 7 files, same 248/23 stats). It EXTENDS
the cycle-45 glow/bloom base piece (remote `526d297f`) —
it does not redo it. Design §6 E-5 already pins the
remainder (session 258 spec-capture,
browser-task:a4cc2a35; pinned official viewer cf58687).
Mirrored to Linux parameters this cycle:

- `include/linkpoint_base.h` — new "Emissive-alpha +
  PASS_GLOW (E-5 remainder)" subsection after
  `lp_glow_set_settings`: `LpGlowAlphaMode` (OPAQUE /
  MASK / BLEND) + `LpGlowLitVariant` (UNLIT / OPAQUE /
  MASKED) enums and eight pure helpers —
  `lp_glow_is_glow_face` (`!is_alpha && glow_on && glow
  > 0`, `llvovolume.cpp:6940–6950`),
  `lp_glow_alpha_byte` (`(U8)llclamp((S32)(glow * 255),
  0, 255)` — truncates, 0.5 → 127, `llface.cpp:2133–
  2171`), `lp_glow_can_render_as_mask` (glow leg only,
  `glow == 0`, `llface.cpp:1192–1194`),
  `lp_glow_lit_variant` (the `LitMaterial` rule:
  fullbright → UNLIT; MASK → UNLIT when glowing, MASKED
  otherwise; BLEND → UNLIT always; OPAQUE → OPAQUE when
  not `blend` and colour alpha >= 0.99),
  `lp_glow_emissive_additive` (`emissive += c.rgb *
  uGlow`, `prim_lit.mat`), `lp_glow_lit_key_shares`
  (the lit-instance key gains glow — BITWISE, the
  MAP_EMISSIVE batching analogue, `llvovolume.cpp:6127–
  6137`), `lp_glow_legacy_emissive_alpha` (`a = diffuse
  texture alpha × vertex alpha`,
  `lldrawpoolsimple.cpp:45–71`) and
  `lp_glow_pbr_glow_alpha` (`frag alpha = max-channel of
  emissiveColor × srgb(emissiveMap) × vertex alpha`,
  `pbrglowF.glsl:57–61, :65–66`). +0 counted names —
  the freeze stays 234 standalone / 244 standing order.
  The glTF MASK PASS_GLTF_GLOW draw question is marked
  OPEN / PROPOSED-ONLY in the header (no symbol, ever,
  until the viewer proves a draw consumer). The cycle-45
  section KDoc was updated: the "NO emissive-alpha /
  PASS_GLOW" bullet now points at the remainder
  subsection, the threshold mapping now names
  `prim_lit.mat`, and the "formula unpinned" note now
  records the pinned formula.
- `tools/linkpoint_base_stub.cpp` — the eight pure
  helpers computed for real (registration conjunction,
  truncation-toward-zero byte, glow-leg equality, the
  lit-variant switch, per-channel additive, bitwise key
  comparison via memcpy, legacy product, PBR max-channel
  product). No session verb: the lit routing + the
  instance key are shell-side.
- `tools/glow_harness.cpp` — 55 new remainder checks
  (registration 7, alpha byte 9, mask leg 5, lit
  variant 15, emissive additive 5, lit key 5, legacy
  alpha 4, PBR alpha 5); harness total 63 → 118.
  Header comment updated (cycles 45 + 51, +0 counted).
- `docs/E5-GLOW-BLOOM-PARAMETERS.md` — new §11
  (remainder: both-passes shape, trunk analogue, the
  pinned formula for both paths, the open glTF MASK
  corner, Qt 6 consumption, remainder vectors +
  live legs L1–L3); §1 line pins corrected (:6940–6950
  / :2133–2171); §3 threshold row + §5 trap + §8/§10
  updated from "still open" to landed.

## 2. What did NOT change

- All 40 prior contracts untouched (login screen +
  start-location control + animesh + E-1 + U-59 + E-3 +
  voice-gate + U-60 + eviction + camera + camera-floater
  + light-fade + mesh-LOD + U-61/U-62/U-63/U-64/U-65/
  U-66/U-67/U-68/U-69/U-74/U-79 + E-4/E-5 base + E-7
  + U-51 + the rest). `src/SessionController.cpp`
  untouched. Base-seed untouched (U-67 + U-52 AO
  overhaul in flight there; Session 2 flag blocks
  base-seed ops). No WORK-QUEUE claim — no base work
  this cycle; the shared core already has the correct
  behaviour and the design already pins it.
- `CMakeLists.txt` untouched — the glow harness target
  already exists; no new target was needed.

## 3. Verification (this sandbox)

- Glow harness compiles clean (g++ -std=c++17 -Wall
  -Wextra, zero warnings) + runs, all 118 checks pass
  (63 base + 55 remainder, 0 failures). The trunk
  vectors are reproduced exactly: registration
  (each leg gates independently), alpha byte 0.5 → 127
  (not 128), mask leg 0.001 → cannot mask, lit
  variant glowing opaque → OPAQUE / glowing mask →
  UNLIT / alpha 0.99 boundary, key 0.0 vs -0.0 does
  NOT share (bitwise).
- ALL 41 harnesses re-run after the stub change —
  compiled clean (g++ -std=c++17 -Wall -Wextra, zero
  warnings on every harness + the stub), ran rc 0,
  zero [FAIL] markers, TOTAL 3260 [ok] = 3205 baseline
  + 55 new (counts match cycle 50 exactly for every
  prior harness; layout_theme 493 [ok] lines, 6757 in
  its own summary line — known count-basis
  discrepancy, 0 failures either way, not chased;
  macro's 7 / teleport's 4 / teleport_ui's 9 "FAILED"
  strings are the expected enum/phase names on [ok]
  lines); login + animesh ran rc 0 base_not_linked
  (different output format). The F46.2 check rides
  along: every harness linked against the single stub
  object, so every declared symbol is defined and
  every called symbol is declared.
- Local OpenSim answers on 127.0.0.1:9000 (HTTP 404 =
  grid listening; grid was UP at cycle start, no
  restore needed); nothing downloaded, /tmp harness
  binaries removed.

## 4. Live legs (not claimed)

- Live E-5 remainder legs L1–L3 (glowing opaque face
  stays lit on screen + bloom halo; glowing mask face
  renders via the alpha path with its glow; no glow
  leak across lit instances) wait on the `.so` + the
  Filament 3D view + a live session. The glTF MASK
  PASS_GLTF_GLOW draw question stays open until the
  viewer proves a draw consumer.

## 5. Not verified (pending, labelled in code and docs)

- Qt 6 build (no Qt 6 on VM).
- Base `.so` link (no C ABI export yet; this section
  adds +0 counted names — the freeze stays 234
  standalone / 244 standing order, PROPOSED-ONLY
  until the C-ABI claim freezes them).
- Live E-5 remainder legs L1–L3 wait on the `.so` +
  the Filament 3D view.
- The `uGlow` parameter, the `emissive += c.rgb *
  uGlow` line, the lit-instance cache key, and the
  `View.setBloomOptions` call site live in the
  Filament 3D view / the shell's material layer, which
  does not exist yet on Linux — specified in
  docs/E5-GLOW-BLOOM-PARAMETERS.md §11.5, not built.
- animesh_harness.cpp still has NO CMake target
  (pre-existing since cycle 2, not fixed here).
- Disk: 52 GB free at cycle start — BELOW the 55 GB
  floor. Nothing was downloaded this cycle; source-only
  work, /tmp harness binaries removed.
- Base-seed untouched (U-67 in flight there; Session 2
  flag blocks base-seed ops).

# Verification record — Linkpoint Linux, mirror cycle 52 (Dec 1, 2026)

## 1. What landed

U-52 built-in multi-track Animation Override (design §14),
CORE LANDED in linkpoint-base remote main `33a45459`
(Nov 30, 2026; suite 905 → 955, +50: 44
`AnimationOverrideTest` + 6
`AnimationOverrideSessionTest`; live legs A+C green
against the local OpenSim). Verified present on current
remote base main `f251ca87` (verified fresh via the GitHub
API + raw reads — NOT from the local base-seed clone,
which is stale/dirty with U-67 + the U-52 AO overhaul in
flight): `src/commonMain/kotlin/app/linkpoint/core/scene/
AnimationOverride.kt` exists (66,013 bytes, blob
`d2fe9000`), `AoState` / `AoSet` / `AoEngine` /
`BuiltInAnimations` / `AoSetSerial` / `AoInventoryLayout`
read field-for-field, plus `ViewerSession.kt` (:424-431
`animationOverride` field + 100 ms tick loop, :1497
`applyOwnAnimations` for self, :2198-2244 the session
verbs, :2872-2880 `applyOwnAnimations`, :2906 tick loop)
and the `Uuid` canonical form + `Llsd.toXml` writer used
to pin the empty-set form. Mirrored to Linux parameters
this cycle:

- `include/linkpoint_base.h` — new "Animation Override
  (U-52)" subsection after `lp_blacklist_list`: `LpAoState`
  (26 values, STANDING = 0 ... ALWAYS = 25), `LpAoAnimation`
  / `LpAoStep` / `LpAoGroup` / `LpAoTrack` /
  `LpAoStateConfig` / `LpAoSet` / `LpAoToggle` /
  `LpAoSignaled` / `LpAoPlaylistEntry`, the 37-entry
  built-in UUID table as `LP_AO_BUILTIN_*` constants
  (pinned from `llanimationstates.cpp @ cf586871`), the
  `LP_AO_FOLDER_*` layout constants, ten pure helpers
  (`lp_ao_builtin_uuid`, `lp_ao_state_by_remap_id`,
  `lp_ao_state_by_name`, `lp_ao_is_transient`,
  `lp_ao_is_cleanup_state`, `lp_ao_set_folder_name`,
  `lp_ao_state_folder_name`, `lp_ao_track_folder_name`,
  `lp_ao_group_folder_name`, `lp_ao_format_two_decimals`)
  and the ten counted session verbs (`lp_ao_enable`,
  `lp_ao_disable`, `lp_ao_select_set`, `lp_ao_update_state`,
  `lp_ao_cycle_next`, `lp_ao_cycle_previous`,
  `lp_ao_reassert_always`, `lp_ao_effective_playlist`,
  `lp_ao_set_text`, `lp_ao_load_set_text`). +10 counted
  names, PROPOSED-ONLY — the freeze moves 234 → 244
  standalone / 244 → 254 standing order. The survey
  corrections are recorded in the header KDoc (26 not 27;
  Always one-step cycling; enable-only built-in stop;
  uniform random with repeats; the CLEANUP_STATES lazy-init
  finding). Deliberately NO ZHAO-II import symbol, NO
  Firestorm-set-reading symbol, NO editor symbol.
- `tools/linkpoint_base_stub.cpp` — the ten pure helpers
  computed for real (37-entry UUID table, remap lookup
  with SIT_GROUND normalisation + first-match-wins,
  name lookup over display + alternates, transient +
  cleanup sets, folder-name encodings incl. `:CT%.2f`);
  the ten session verbs fail honestly (LP_NOT_LINKED;
  `lp_ao_set_text` echoes the exact empty-set LLSD-XML
  form, pinned from `Llsd.toXml` + `Uuid.ZERO`).
  Two in-cycle fixes, kept on record: `0f` is not a
  valid C++ literal (compile error) — `0.0f` in both
  folder-name helpers; `-Wformat-truncation` on the
  two-decimals buffer — widened 32 → 64 bytes (max
  output 39 bytes). Zero warnings now.
- `tools/ao_harness.cpp` — 134 checks, all passing:
  UUID table 37 + lookup errors 8, remap lookup 14,
  name lookup 14, transient 9, cleanup 13, folder
  names 22, session verbs 17. The base engine vectors
  V1–V10 (off-by-one, random repeats, enable-only stop,
  Always one-step, sit cover-up + smart-sit, TYPE
  overlay, transient pass-through, underwater mapping,
  cleanup laziness, enable/disable no-motion) are stated
  as real-.so checks in the harness header, NOT faked
  against the stub.
- `tools/CMakeLists.txt` — new `ao_harness` target.
- `docs/U52-ANIMATION-OVERRIDE-PARAMETERS.md` — new:
  Qt 6 consumption (AO set picker, per-account set file
  `~/.config/linkpoint/ao/<account>.xml`, keyboard-first
  enable/disable + cycle controls, effective-playlist
  display), the pinned rules, editor/floater + ZHAO-II
  import + Firestorm-set reading as follow-up, vectors
  V1–V10 + live legs L1–L5.
- `docs/VERIFICATION.md` — this cycle-52 record.

## 2. What did NOT change

- All 41 prior contracts untouched (login screen +
  start-location control + animesh + E-1 + U-59 + E-3 +
  voice-gate + U-60 + eviction + camera + camera-floater
  + light fade + LOD + E-4 + E-5 + E-7 + U-61/U-62/U-63/
  U-64/U-65/U-66/U-67/U-68/U-69/U-74/U-79 + HUD + language
  + layout-theme + material + diagnostics + script-dialogs
  + teleport + retry-teleport + director + spot shadows +
  spot projector + streaming + motion interpolation +
  scope + accessibility + account creation + U-51);
  `src/SessionController.cpp` untouched; base-seed
  untouched (U-67 + U-52 AO overhaul in flight there;
  Session 2 flag blocks base-seed ops). No WORK-QUEUE
  claim — U-52 is already in base remote main.

## 3. Verification performed

- `ao_harness` compiles clean (g++ -std=c++17 -Wall
  -Wextra, zero warnings) + runs, all 134 stub checks
  pass (UUID table 37, lookup errors 8, remap 14, name
  14, transient 9, cleanup 13, folder names 22, session
  verbs 17 — every session verb fails honestly vs the
  stub; the pure helpers compute the pinned values for
  real). The F46.2 check rides along: the harness links
  against the single stub object, so every declared symbol
  is defined and every called symbol is declared.
- ALL 42 harnesses re-run after the stub change —
  compiled clean, zero warnings, ran rc 0, zero [FAIL]
  markers, TOTAL 3394 [ok] = 3260 baseline + 134 new
  (counts match cycle 51 exactly for every prior harness;
  layout_theme 493 [ok] lines, 6757 in its own summary
  line — known count-basis discrepancy, 0 failures either
  way, not chased; macro's 7 / teleport's 4 / teleport_ui's
  9 "FAILED" strings are the expected enum/phase names on
  [ok] lines); login + animesh ran rc 0 base_not_linked
  (different output format). The F46.2 check rides
  along: every harness linked against the single stub
  object, so every declared symbol is defined and
  every called symbol is declared.
- Local OpenSim answers on 127.0.0.1:9000 (HTTP 404 =
  grid listening; grid was UP at cycle start, no restore
  needed); nothing downloaded, /tmp harness binaries
  removed.

## 4. Live legs (not claimed)

- Live AO legs L1–L5 (V1–V10: off-by-one, random repeats,
  enable-only stop, Always cycling, sit cover-up + smart
  sit, TYPE overlay, transient pass-through, underwater
  mapping, cleanup laziness, set file round-trip in the
  real `~/.config/linkpoint/` layout, picker + keyboard)
  wait on the `.so` + a live session + the Filament 3D
  view. The sim AvatarAnimation echo is unproven live in
  this sandbox; AO richness proof is Joe on a real grid +
  a second viewer.

## 5. Not verified (pending, labelled in code and docs)

- Qt 6 build (no Qt 6 on VM).
- Base `.so` link (no C ABI export yet; this section
  adds +10 counted names — the freeze moves 234 → 244
  standalone / 244 → 254 standing order, PROPOSED-ONLY
  until the C-ABI claim freezes them).
- Live AO legs L1–L5 wait on the `.so` + a live session.
- The editor / floater / set picker, ZHAO-II notecard
  import, and reading Firestorm sets in place from
  inventory are shell-side follow-up — specified in
  docs/U52-ANIMATION-OVERRIDE-PARAMETERS.md §4, not built.
- animesh_harness.cpp still has NO CMake target
  (pre-existing since cycle 2, not fixed here).
- Disk: 52 GB free at cycle start — BELOW the 55 GB
  floor. Nothing was downloaded this cycle; source-only
  work, /tmp harness binaries removed.
- Base-seed untouched (U-67 + U-52 AO overhaul in flight
  there; Session 2 flag blocks base-seed ops).

# Verification record — Linkpoint Linux, mirror cycle 53 (Dec 1, 2026)

## 1. What landed

U-53 Photo studio — poser + photo tools (design §14), CORE LANDED
in linkpoint-base remote main `64bf57bc` (Nov 30, 2026; suite 955 →
986, +31: 20 `PoserTest` + 6 `PhotoToolsTest` + 5
`PoserSessionTest`; live legs A+C green against the local OpenSim).
Verified present on current remote base main `f251ca87` (verified
fresh via the GitHub API this cycle): `scene/Poser.kt` blob
`e5fb34e0`, `scene/PhotoTools.kt` blob `e441724b`,
`ViewerSession.kt` blob `1188ea69`, `scene/Math.kt` blob
`6648392c`, `scene/AnimationPlayer.kt` blob `e681c7c2`,
`scene/AvatarSkeleton.kt` blob `ca94e799` — the remote blob SHAs
match the local base-seed file hashes exactly, field-for-field.
Local base-seed HEAD contains the U-53 commit `708c227`
(`git merge-base --is-ancestor 708c227 HEAD` = yes); remote
`64bf57bc` itself is not an object in the local clone, so the
pin is by blob SHA, not by commit ancestry.

- `include/linkpoint_base.h`: new "Photo studio / poser (U-53)"
  subsection (+774 lines): `LpPoserBone` (mirrors
  `JointOverride`) / `LpJointPose` (mirrors `JointPose`, no scale
  channel) / `LpPhotoTools` (mirrors `PhotoSettings`, every
  nullable field a has_* flag + value); constants
  `LP_POSE_FORMAT` "linkpoint-pose", `LP_POSE_VERSION` 1,
  `LP_POSER_INTERPOLATION_TIME` 0.25, `LP_POSER_CLOSE_ENOUGH`
  1e-6, `LP_POSER_MAX_UNDO` 64; eight pure helpers
  (`lp_poser_bone_is_identity`, `lp_poser_interpolation_factor`,
  `lp_poser_is_snapped`, `lp_poser_mirror_rotation`,
  `lp_poser_rotation_delta_for`, `lp_poser_target_rotation`,
  `lp_photo_tools_defaults`, `lp_photo_tools_validate` — NOT
  counted, computed for real by the stub); 26 counted session
  verbs, PROPOSED-ONLY — the freeze moves 244 -> 270 standalone /
  254 -> 280 standing order.
- `docs/U53-PHOTO-STUDIO-PARAMETERS.md`: Qt 6 consumption (bone
  picker grouped by skeleton groups, pose save/load under
  `~/.config/linkpoint/poses/` + presets under `poses/presets/`,
  keyboard-first controls; Filament post-processing consumption
  of the photo-tools settings incl. the custom motion-blur
  material note), rules pinned, vectors T1–T12, live legs L1–L4,
  decisions D-U53-L1–L4 + gaps G-U53-L1–L4 + K-U53-1–5.
- `tools/photo_studio_harness.cpp` + stub extension + CMake target.
- Deliberately NOT declared: no bone-table symbol (the 133-entry
  table lives in the core); no BVH export symbol (O293.5); no
  orbit-camera symbol (O293.3 — U-61/U-66); no snapshot/readback
  symbol; no scale-render symbol (scale is saved, not rendered);
  no additive-motion/blender symbol (F293.1); no `.anim` encoder
  symbol; no pose-file I/O symbol (only the LLSD-XML text crosses
  the ABI); no interpolation-tick symbol; no per-joint undo
  symbol; no motion-blur implementation symbol; no
  Filament/renderer symbol.
- In-cycle fix, kept on record: the stub's `poser_q_inverse`
  first returned a zero quat for a zero input; the core's
  `Quat.inversed()` (`Math.kt:39-45`) returns IDENTITY instead —
  the stub was corrected to match before the harness ran, and the
  harness pins it (delta_for(Z90, zero quat) is Z90, never NaN).
- In-cycle fix, kept on record: one `-Wunused-parameter` warning
  on `lp_poser_set_legacy_animation` (`id` unused) — fixed with
  `(void)id;` before the final compile; the full re-run compiled
  with zero warnings on every harness + the stub.

## 2. What did NOT change

Login screen + start-location control + animesh + E-1 + U-59 +
E-3 + voice-gate + U-60 + eviction + camera + camera-floater +
light-fade + LOD-policy + LOD-UI + retry-teleport +
teleport-overlay + U-62 + E-3-remainder + U-64 + U-67 + U-68 +
all other prior contracts untouched; `src/SessionController.cpp`
untouched. Base-seed untouched (U-67 in flight there; Session 2
flag blocks base-seed ops). The header's U-52 section is
byte-identical to cycle 52 (no edits above the U-53 insertion
point).

## 3. Verification performed

- `photo_studio_harness` compiles clean (`g++ -std=c++17 -Wall
  -Wextra`, zero warnings) + runs, all 129 stub checks pass
  (constants 5, bone identity 6, interpolation factor 8 incl.
  the 300 ms / ~70% trap, snap 5, mirror 3, delta-for 4 incl.
  the zero-quat IDENTITY pin, target rotation 3, photo defaults
  4, photo validation 27 incl. every init-block boundary +
  absent-fields-never-validated, session verbs 48 failing
  honestly vs the stub, text getters 16 echoing their defined
  empty forms — `lp_poser_save_pose_text` echoes the exact empty
  `linkpoint-pose` v1 LLSD-XML record byte-for-byte).
- ALL 43 harnesses re-run after the stub change — compiled clean,
  zero warnings, ran rc 0, zero [FAIL] markers, TOTAL 3523 [ok]
  = 3394 cycle-52 baseline + 129 new (counts match cycle 52
  exactly for every prior harness: accessibility 163,
  account_creation 114, ao 134, camera_floater 36, camera 73,
  diagnostics 110, director 236, e1_light 13, e3_light 14,
  e3_remainder 55, e4_water_fog 60, eviction 28, filament 33,
  glow 118, hud 76, i18n 99, language_section 87, layout_theme
  493 [ok] markers (6757 in its own summary line — the known
  count-basis discrepancy from cycle 45 is STILL PRESENT, 0
  failures either way, not chased), light_fade 29, lod_ui 54,
  macro 22, material 65, mesh_lod 47, motion_interpolation 50,
  omnifilter 214, scope 13, script_dialogs 85, spot_projector 98,
  spot_shadow 53, streaming 78, sun_shadow 120, teleport 32,
  teleport_ui 63, u51_area_search 84, u60_text_mode 29,
  u62_voice_moderation 105, u67_recording_consent 44,
  u79_minimap 75, voice_gate 14, water_glint 78; login + animesh
  ran rc 0 base_not_linked, different output format). Macro's 7 /
  teleport's 4 / teleport_ui's 9 "FAILED" strings are the expected
  enum/phase names on [ok] lines, as in every prior cycle.
- Local OpenSim answers on 127.0.0.1:9000 (HTTP 404 = grid
  listening; grid was UP at cycle start, no restore needed);
  nothing downloaded, /tmp harness binaries removed.
- The F46.2 check rides along: every harness linked against the
  single stub object, so every declared symbol is defined and
  every called symbol is declared.

## 4. Live legs (not claimed)

- Live U-53 legs L1–L4 (V1–V10: interpolation convergence live,
  T-pose rest extents, save/clear/load round-trip, preset
  save/load/delete, legacy animation START/STOP on the wire,
  motion-state capture + batched start, photo settings held, U-31
  bounds verbs read posedPose, mirror/clone/swap on a live pose,
  undo/redo whole-map snapshot with the 64-entry bound; pose file
  round-trip in the real `~/.config/linkpoint/poses/` layout;
  Filament consumption incl. the custom motion-blur material;
  Qt 6 poser window + bone picker + preset picker + photo-tools
  panel) wait on the `.so` + a live session + the Filament 3D
  view. The sim AvatarAnimation echo is unproven live in this
  sandbox (the core's own honest limit, carried here).

## 5. Not verified (pending, labelled in code and docs)

- Qt 6 build (no Qt 6 on VM).
- Base `.so` link (no C ABI export yet; this section adds +26
  counted names — the freeze moves 244 → 270 standalone /
  254 → 280 standing order, PROPOSED-ONLY until the C-ABI claim
  freezes them).
- Live U-53 legs L1–L4 wait on the `.so` + a live session.
- BVH export, orbit camera, snapshot/readback seam, and a scale
  channel in the pose map are follow-ups (see
  docs/U53-PHOTO-STUDIO-PARAMETERS.md §4).
- The boolean form of undo/redo and a per-joint
  `lp_poser_joint_pose` accessor are C-ABI claim decisions
  (G-U53-L1/L2).
- animesh_harness.cpp still has NO CMake target (pre-existing
  since cycle 2, not fixed here).
- Disk: 52 GB free at cycle start — BELOW the 55 GB floor.
  Nothing was downloaded this cycle; source-only work, /tmp
  harness binaries removed.
- Base-seed untouched (U-67 in flight there; Session 2 flag
  blocks base-seed ops).

# Verification record — Linkpoint Linux, mirror cycle 54 (Dec 2, 2026)

## 1. What landed

E-6 SH ambient / cloud shadow on objects (design §6), landed in
Kaleaon/Linkpoint-Android main `7e3addba` (session 259 COMPLETE;
local `6db0651`, tree `ab5654f6`). Base surface pinned
field-for-field against local `6db0651` (read-only reference —
base-seed untouched, U-67 + U-52 AO overhaul in flight there):
`Environment.kt:498` sunAmbient raise per channel,
`Environment.kt:501` moonAmbient fixed
`(0.66, 0.66, 1.2) * 0.0125`, `RegionEnvironment.kt:42`
ambientColor = `sunUp ? sky.ambient : moonAmbient`,
`EnvTest.sceneAmbientIsRawAmbientUnderCloudShadow` golden,
`Amblit.kt` (session-260 pure core, in the same commit).

- `include/linkpoint_base.h`: new "SH ambient / cloud shadow on
  objects (E-6)" subsection (+278 lines, inserted after E-1; the
  E-1 section's stale "No SH-ambient call — decision pending"
  bullet now points at it): `LpEnvAmbientState` (scene_ambient /
  sun_ambient / moon_ambient / cloud_shadow / sun_up), the pure
  helper `lp_env_sun_ambient_raise` (NOT counted, computed for
  real by the stub), and 4 counted session verbs
  (`lp_env_ambient_state` / `lp_env_scene_ambient` /
  `lp_env_water_ambient` / `lp_env_sun_ambient`), PROPOSED-ONLY
  — the freeze moves 270 -> 274 standalone / 280 -> 284
  standing order. The split, whole: scene ambient is the RAW sky
  ambient by day (moonAmbient by night) feeding
  `Lighting.ambient` → IBL intensity + reflections fingerprint;
  water ambient KEEPS the raised `sunAmbient` (flat analogue of
  the viewer's raised amblit for water; exact pow/0.57 shaping
  NOT reproduced — recorded deviation); SH irradiance colours
  carry no ambient term.
- `docs/E6-SH-AMBIENT-PARAMETERS.md`: Qt 6 consumption (one
  directional-light/IBL feed from the raw scene ambient, water
  ambient from the raised sunAmbient, SH colours carry no ambient
  term), the dead end (`getSunAmbient`/`getMoonAmbient` have no
  caller — do NOT port as a scene-ambient raise), vectors V1–V7
  incl. the golden, the session-260 remainder DECISION (§5:
  diffuse IBL = `(1-s)·amblit + s²·probe`, Filament expression
  decided — IndirectLight intensity `s²` + `postLightingColor`
  additive from `uAmblitGrey` / `uAmblitLightDir` /
  `uAmblitProbeScale`; wiring is the next chunk), traps, live
  legs L1–L4.
- `tools/e6_ambient_harness.cpp` + stub extension + CMake target.
- Deliberately NOT declared: NO amblit symbol in any form (no
  `uAmblitGrey` / `uAmblitLightDir` / `uAmblitProbeScale` uniform
  symbol, no `probeMixWeights` / `mixAmblitProbe` /
  `ambientLightingFactor` / `tmpAmbient` / `amblitRaw` symbol);
  no SH-ambient symbol; no `reflection_probe_ambiance` /
  probe-scale symbol; no irradiance-cubemap / probe-render
  symbol; no `getSunAmbient` / `getMoonAmbient` C++-port symbol;
  no scene-ambient-raise symbol. The Linux amblit-uniform
  contract is the material-wiring follow-up, not this cycle.
- Corrections carried from session 260 (design §6, now the
  source of truth — the task brief's s259 water cites are
  superseded): `waterF.glsl` is 347 lines at cf58687, so the
  s259 `:387/:526` cites are WRONG; the actual amblit usage is
  `:213-217` `calcAtmosphericVarsLinear` with the wave normal,
  `:293` `irradiance = 0`, `:299`
  `sampleReflectionProbesWater`, `:301` `sampleReflectionProbes`,
  and the filled irradiance is never consumed in `main`. The
  brief's "session 260 in-flight, Filament expression undecided"
  is likewise superseded: session 260 DECIDED the mix and the
  Filament expression, and `Amblit.kt` (pure core) is already in
  the trunk commit — only the material wiring is still owed.
  The doc and header cite the corrected water lines and the
  decided remainder.

## 2. What did NOT change

Login screen + start-location control + animesh + E-1 + U-59 +
E-3 + voice-gate + U-60 + eviction + camera + camera-floater +
light-fade + LOD-policy + LOD-UI + retry-teleport +
teleport-overlay + U-62 + E-3-remainder + U-64 + U-67 + U-68 +
U-69 + U-74 + U-79 + U-51 + U-52 + U-53 + all other prior
contracts untouched; `src/SessionController.cpp` untouched.
Base-seed untouched (U-67 + U-52 AO overhaul in flight there;
Session 2 flag blocks base-seed ops). The header's E-1 section
gained only the bullet rewrite pointing at E-6 (no value
changes); everything above the E-6 insertion point is otherwise
byte-identical to cycle 53.

## 3. Verification performed

- `e6_ambient_harness` compiles clean (`g++ -std=c++17 -Wall
  -Wextra`, zero warnings) + runs, all 21 stub checks pass
  (raise helper 5 incl. the golden `0.25 @ cloudShadow 0.5 ->
  0.4375` computed for real, state 5, scene 2, water 2, sun 2 +
  water==sun identity 1, NULL handling 4 — every session call
  fails honestly vs the stub; stub fills black scene + sun
  ambient, the fixed `mMoonAmbient (0.00825, 0.00825, 0.015)`,
  cloudShadow 0, sun_up 0).
- ALL 44 harnesses re-run after the stub change — compiled clean,
  zero warnings, ran rc 0, zero [FAIL] markers, TOTAL 3544 [ok]
  = 3523 cycle-53 baseline + 21 new (counts match cycle 53
  exactly for every prior harness: accessibility 163,
  account_creation 114, ao 134, camera_floater 36, camera 73,
  diagnostics 110, director 236, e1_light 13, e3_light 14,
  e3_remainder 55, e4_water_fog 60, eviction 28, filament 33,
  glow 118, hud 76, i18n 99, language_section 87, layout_theme
  493 [ok] markers (6757 in its own summary line — the known
  count-basis discrepancy from cycle 45 is STILL PRESENT, 0
  failures either way, not chased), light_fade 29, lod_ui 54,
  macro 22, material 65, mesh_lod 47, motion_interpolation 50,
  omnifilter 214, photo_studio 129, scope 13, script_dialogs 85,
  spot_projector 98, spot_shadow 53, streaming 78, sun_shadow
  120, teleport 32, teleport_ui 63, u51_area_search 84,
  u60_text_mode 29, u62_voice_moderation 105,
  u67_recording_consent 44, u79_minimap 75, voice_gate 14,
  water_glint 78; login + animesh ran rc 0 base_not_linked,
  different output format). Macro's 7 / teleport's 4 /
  teleport_ui's 9 "FAILED" strings are the expected enum/phase
  names on [ok] lines, as in every prior cycle.
- Local OpenSim answers on 127.0.0.1:9000 (HTTP 404 = grid
  listening; grid was UP at cycle start, no restore needed);
  nothing downloaded, /tmp harness binaries removed.
- The F46.2 check rides along: every harness linked against the
  single stub object, so every declared symbol is defined and
  every called symbol is declared.

## 4. Live legs (not claimed)

- Live E-6 legs L1–L4 (V6 split-integrity live: same frame, same
  sky, `cloudShadow 0.5`, sky ambient `0.25` → scene ambient
  `0.25`, water ambient `0.4375`; night: scene ambient is the
  fixed `moonAmbient`, no raise leak; cloud-shadow sweep:
  scene ambient UNCHANGED while water follows the raise curve;
  remainder wiring: at probe scale `s = 1` the lit material is
  pure probe, at `s = 0` pure amblit, mix `(1-s)·amblit +
  s²·probe` with no double-counting and no bloom trip) wait on
  the `.so` + a live session + the Filament 3D view. The
  material-wiring chunk (IndirectLight intensity `s²`,
  `prim_lit.mat` + masked sibling `postLightingColor` additive,
  `uAmblitGrey` / `uAmblitLightDir` / `uAmblitProbeScale`) is the
  next E-6 chunk, not this one.

## 5. Not verified (pending, labelled in code and docs)

- Qt 6 build (no Qt 6 on VM).
- Base `.so` link (no C ABI export yet; this section adds +4
  counted names — the freeze moves 270 → 274 standalone /
  280 → 284 standing order, PROPOSED-ONLY until the C-ABI claim
  freezes them).
- Live E-6 legs L1–L4 wait on the `.so` + a live session.
- The amblit remainder wiring (Filament expression DECIDED,
  session 260) is the next E-6 chunk — no amblit symbol exists
  in the Linux contract yet.
- animesh_harness.cpp still has NO CMake target (pre-existing
  since cycle 2, not fixed here).
- Disk: 52 GB free at cycle start — BELOW the 55 GB floor.
  Nothing was downloaded this cycle; source-only work, /tmp
  harness binaries removed.
- Base-seed untouched (U-67 + U-52 AO overhaul in flight there;
  Session 2 flag blocks base-seed ops).

# Verification record — Linkpoint Linux, mirror cycle 55 (Dec 2, 2026)

## 1. What landed

U-54 Cross-device chat history (design §14), CORE LANDED in
linkpoint-base main `e014f7cc` (Nov 30, 2026; suite 986 -> 1004,
+18: 15 ChatHistoryTest + 3 ChatHistorySessionTest; live leg
green vs the local OpenSim). Base surface pinned field-for-field
against remote base main `f251ca87` via the GitHub API (read-only
— the local base-seed clone is STALE at HEAD `9ab9dd4`, so nothing
below was read from it; base-seed untouched, U-67 + U-52 AO
overhaul in flight there): `im/ChatHistory.kt` blob `37b881dc`
(1030 lines), `im/ChatHistoryClient.kt` blob `5744d2df` (125
lines), `ViewerSession.kt` blob `1188ea69` (history surface:
`chatHistoryStore` / `chatHistoryClient`,
`syncChatHistoryAtLogin` / `syncChatHistoryResident` /
`requestChatHistory` / `chatHistoryEntries` /
`recordChatHistoryLive`), `docs/WORK-QUEUE.md` U-54 landing
record (`:1728`, suite 1004, live leg: 13 caps fetched, neither
history cap offered, store empty after 25 s, explicit request a
no-op, 0 `PersistentChat` URLs).

- `include/linkpoint_base.h`: new "Cross-device chat history
  (U-54)" subsection: `LpChatHistoryRow` (mirrors ServiceChatRow
  — conversation_id / msg_id UUIDv1 / from_id / from_name ≤ 256 /
  message ≤ 1024 / dialog / created_at normalized
  YYYY-MM-DDTHH:MM:SSZ); constants for the page/list/pass bounds
  (100 / 10000 / 50000 rows / 64 MB), pacing (2.1 s), timeout
  (30 s), retry (5 s), 429 gate (120 s), list refresh (hourly),
  activity refresh (15 s), clock windows (receipt −5/+60 s,
  local ±59 s, sent exact; service lead 5 s), live-occurrences
  bound (500), the seven persisted dialogs {0, 3, 4, 20, 22, 26,
  38}, and both CSV headers; six pure helpers (NOT counted,
  computed for real by the stub) — `lp_chat_history_conversation_id`
  (min-UUID + "_" + max-UUID), `lp_chat_history_is_persisted_dialog`,
  `lp_chat_history_csv_quote` (quoteCsv), `lp_chat_history_archive_name`
  (`chat_service_<uuid>.csv`), `lp_chat_history_csv_header`,
  `lp_chat_history_row_to_csv` — and 11 counted session verbs
  (`lp_chat_history_request` / `lp_chat_history_entries` /
  `lp_chat_history_rows` / `lp_chat_history_needs_sync` /
  `lp_chat_history_latest_key` / `lp_chat_history_set_consent` /
  `lp_chat_history_consent` / `lp_chat_history_set_suppressed` /
  `lp_chat_history_set_cutoff` / `lp_chat_history_apply_csv` /
  `lp_chat_history_archive_text`), PROPOSED-ONLY — the freeze
  moves 274 -> 285 standalone / 284 -> 295 standing order. The
  stitched-entries text form is a Linux-shell choice (CSV records
  in display order, live lines with an empty msg_id and dialog 0);
  if the C-ABI claim prefers JSON for entries, the header and the
  parameters doc change together.
- `docs/U54-CHAT-HISTORY-PARAMETERS.md`: Qt 6 consumption
  (history view in the 1:1 IM floater — history lines never unread
  / never notify; archive file `~/.config/linkpoint/chat_service_<uuid>.csv`
  + index + `chat_service_state.xml`, temp-file + rename writer,
  load order at login; `saveChatHistory` toggle in the IM / Privacy
  section, NOT the U-67 recording section — K-U67-9; caps-absent
  empty state; muted residents never sync), vectors T1–T12,
  live legs L1–L4, traps, follow-ups.
- `tools/u54_chat_history_harness.cpp` + stub extension + CMake target.
- Deliberately NOT declared: NO TimeUuidKey parse/format symbol
  (core-internal key math — the shell passes msg_id strings);
  no sameOccurrence / filterDuplicates / mergeHistoryRows /
  interleaveHistory symbol (core-internal — the shell reads the
  already-stitched view); no fetchList / fetchPage symbol
  (transport-only inside the core); no CSV-record parser symbol
  (the shell hands whole archive TEXT to `lp_chat_history_apply_csv`);
  no plaintext-log reconciliation symbol (the core has no plaintext
  log, by design); no group/adhoc symbol; no per-message send
  symbol (sends go through the existing IM path; the after-key is
  read via `lp_chat_history_latest_key`); no index/state-file I/O
  symbol (only archive TEXT crosses the ABI — the U-51 split);
  no history-UI symbol (specified in the parameters doc, not built).
  Traps pinned: never treat a stub fill as live; never sync a muted
  resident or before the mute list loads; never present history when
  consent is off or suppressed; never invent a group history; never
  page past the deletion cutoff; never re-sort by `created_at` (the
  order key is the UUIDv1 key); never round-trip `created_at` with
  fractions; dialog 21 is not persisted; the list's `last_msg_id` is
  the advertised token, not a held row; never merge the U-54 toggle
  with the U-67 recording toggle.
- Two in-cycle wording fixes, kept on record: the
  `lp_chat_history_consent` KDoc first said the stub "echoes the
  default (1) and returns LP_NOT_LINKED" — impossible for an
  int-returning getter, corrected to "returns -1 (no live flag to
  read)"; the `lp_chat_history_row_to_csv` KDoc first described the
  conversation_id check as "does not match msg_id's own pair",
  corrected to the shape check it is (73 chars, underscore at 36,
  both halves canonical UUIDs).

## 2. What did NOT change

Login screen + start-location control + animesh + E-1 + U-59 +
E-3 + voice-gate + U-60 + eviction + camera + camera-floater +
light-fade + LOD-policy + LOD-UI + retry-teleport +
teleport-overlay + U-62 + E-3-remainder + U-64 + U-67 + U-68 +
U-69 + U-74 + U-79 + U-51 + U-52 + U-53 + E-6 + all other prior
contracts untouched; `src/SessionController.cpp` untouched.
Base-seed untouched (U-67 + U-52 AO overhaul in flight there;
Session 2 flag blocks base-seed ops). Everything above the U-54
insertion point is byte-identical to cycle 54.

## 3. Verification performed

- `u54_chat_history_harness` compiles clean (`g++ -std=c++17 -Wall
  -Wextra`, zero warnings) + runs, all 92 stub checks pass
  (constants 14, conversation id 7 incl. order-independence and
  the core's Uuid(11, 22) / Uuid(55, 66) pair, persisted dialogs
  11, CSV quoting 7, archive name 4, header 3, row serialisation
  14 incl. the ChatHistoryTest tricky row byte-for-byte — name
  `Bud,dy`, message `hello, "world"\nsecond line` — plus the
  non-leap February 29 and fractional `created_at` refusals and
  the 256-byte name / 1024-byte message boundaries; session verbs
  32 — every session call fails honestly vs the stub, text getters
  echo the header-only form, latest-key echoes the empty string).
  Two over-long checks are unreachable by construction and are NOT
  attempted: `LpChatHistoryRow.from_name` holds at most 256 bytes
  and `.message` at most 1024, so a longer value cannot be stored
  in the struct — the stub still guards the lengths.
- ALL 45 harnesses re-run after the stub change — compiled clean,
  zero warnings, ran rc 0, zero [FAIL] markers, TOTAL 3636 [ok]
  = 3544 cycle-54 baseline + 92 new (counts match cycle 54
  exactly for every prior harness: accessibility 163,
  account_creation 114, ao 134, camera_floater 36, camera 73,
  diagnostics 110, director 236, e1_light 13, e3_light 14,
  e3_remainder 55, e4_water_fog 60, e6_ambient 21, eviction 28,
  filament 33, glow 118, hud 76, i18n 99, language_section 87,
  layout_theme 493 [ok] markers (6757 in its own summary line —
  the known count-basis discrepancy from cycle 45 is STILL
  PRESENT, 0 failures either way, not chased), light_fade 29,
  lod_ui 54, macro 22, material 65, mesh_lod 47,
  motion_interpolation 50, omnifilter 214, photo_studio 129,
  scope 13, script_dialogs 85, spot_projector 98, spot_shadow 53,
  streaming 78, sun_shadow 120, teleport 32, teleport_ui 63,
  u51_area_search 84, u60_text_mode 29, u62_voice_moderation 105,
  u67_recording_consent 44, u79_minimap 75, voice_gate 14,
  water_glint 78; login + animesh ran rc 0 base_not_linked,
  different output format). Macro's 7 / teleport's 4 /
  teleport_ui's 9 "FAILED" strings are the expected enum/phase
  names on [ok] lines, as in every prior cycle.
- Local OpenSim answers on 127.0.0.1:9000 (HTTP 404 = grid
  listening; grid was UP at cycle start, no restore needed);
  nothing downloaded, /tmp harness binaries removed.
- The F46.2 check rides along: every harness linked against the
  single stub object, so every declared symbol is defined and
  every called symbol is declared.

## 4. Live legs (not claimed)

- Live U-54 legs L1–L4 (L1 caps-absent vs the local OpenSim:
  store empty, stitched view empty, explicit request a no-op, 0
  `PersistentChat` URLs; L2 archive round-trip incl. torn-tail
  drop and relog restore; L3 consent + mute gating; L4 stitched
  view with service-first-on-tie interleave, no unread badge, no
  notification) wait on the `.so` + a live session + the Qt 6
  history view. A live fetch against a grid that offers the caps
  is unproven anywhere — the server half rests on the protocol
  tests + the scripted-socket session test.

## 5. Not verified (pending, labelled in code and docs)

- Qt 6 build (no Qt 6 on VM).
- Base `.so` link (no C ABI export yet; this section adds +11
  counted names — the freeze moves 274 → 285 standalone /
  284 → 295 standing order, PROPOSED-ONLY until the C-ABI claim
  freezes them).
- Live U-54 legs L1–L4 wait on the `.so` + a live session.
- The Qt 6 history view, the archive writer (temp file + rename),
  and the index/state-file maintenance are specified, not built.
- animesh_harness.cpp still has NO CMake target (pre-existing
  since cycle 2, not fixed here).
- Disk: 52 GB free at cycle start — BELOW the 55 GB floor.
  Nothing was downloaded this cycle; source-only work, /tmp
  harness binaries removed.
- Base-seed untouched (U-67 + U-52 AO overhaul in flight there;
  Session 2 flag blocks base-seed ops).

# Verification record — Linkpoint Linux, mirror cycle 56 (Dec 2, 2026)

## 1. What landed

U-55 Game controller / joystick support (design §14), CORE LANDED
in linkpoint-base main `a87bd38f` (Nov 30, 2026; suite 1004 -> 1028,
+24: 19 GameControlTest + 5 GameControlSessionTest; konanc
linux_x64 clean on the final tree, 119 sources; live leg vs the
local OpenSim: login ok, 13 caps, gate false — the seed answers a
SimulatorFeatures cap URL whose map lacks the key — controller
feed stick-up + SOUTH → AgentUpdate `0x411` (AT_POS | UP_POS) with
0 GameControlData, keyboard W+run → `0x411` with FAST_AT and no
NUDGE_AT_POS, sit/stand one AgentUpdate each). Base surface pinned
field-for-field against remote base main `f251ca87` via the GitHub
API (read-only — the local base-seed clone is STALE at HEAD
`9ab9dd4`, so nothing below was read from it; base-seed untouched,
U-67 + U-52 AO overhaul in flight there): `input/GameControl.kt`
blob `9cb5f8c7` (1321 lines), `input/GameControlTest.kt` blob
`ad405308` (427 lines), `jvmTest GameControlSessionTest.kt` blob
`f7b2c8e2` (279 lines), `net/Wire.kt` (AgentControl table +
Msg.GameControlData High 33 / AgentRequestSit High 6 /
GameControlInput High 32), `net/Messages.kt` (gameControlData /
agentRequestSit builders), `ViewerSession.kt` (gameControl engine
+ gameControlEnabled / gameControlActions flows,
feedGameControlInput, setGameControlMode, cursor position/buttons,
sitOnGround/standUp one-pulse verbs, requestSitOnObject,
maybeSendGameControlData, setMovement rewritten onto the engine —
FAST_AT only), `docs/WORK-QUEUE.md` U-55 landing record (suite
1028, F55.1–F55.5, gate fix, CME follow-up fix `b836723c`).

- `include/linkpoint_base.h`: new "Game controller / joystick
  support (U-55)" subsection (+873 lines): constants (axis count
  6, button count 32, max 32767 / min -32768, threshold 4096,
  default dead zone 2048 / max 16384, offset max 16384, run
  0.9/0.7, frame rate 45/1 Hz, resend 100 ms ×4, wire High 33 /
  High 6 / deprecated High 32); the full 32-bit AgentControl
  table verbatim from `indra_constants.h:290-357` (bit 19 is
  NUDGE_AT_POS — there is deliberately NO
  `LP_AGENT_CONTROL_ALWAYS_RUN`, deleted not deprecated, F295.1);
  modes (Avatar 0 / Mouselook 1 / Flycam 2 / Captive 3 / Cursor 4 /
  NONE -1), six canonical axes, 32 canonical buttons (SDL names),
  semantic slot indices (Avatar 5 / Flycam 7 / Cursor 6), misc /
  mouse / flycam-misc / flycam-modifier bits;
  `LpGameControlAxisOptions`, `LpGameControlInputState`,
  `LpGameControlServerState` (semantic axes sized 7, Flycam max),
  `LpGameControlActions` (control flags, run state, turn/look +
  cursor/zoom/scroll amplitudes, misc + mouse bits, seven flycam
  channels + misc + orbit); nine pure helpers (NOT counted,
  computed for real by the stub) — `lp_game_control_calibrate`,
  `lp_game_control_fan_out_trigger_pair`,
  `lp_game_control_merge_triggers`,
  `lp_game_control_num_semantic_axes`,
  `lp_game_control_mode_wire`,
  `lp_game_control_run_update`,
  `lp_game_control_default_axis` /
  `lp_game_control_default_button` /
  `lp_game_control_default_invert` (the verbatim default mode
  mappings, action labels the viewer's exact strings, Captive
  reuses Avatar); and 17 counted session verbs
  (`lp_game_control_feed_input` /
  `lp_game_control_feed_keyboard` /
  `lp_game_control_set_mode` / `lp_game_control_mode` /
  `lp_game_control_enabled` /
  `lp_game_control_set_cursor_position` /
  `lp_game_control_set_cursor_buttons` /
  `lp_game_control_sit_on_ground` / `lp_game_control_stand_up` /
  `lp_game_control_request_sit_on_object` /
  `lp_game_control_server_state` / `lp_game_control_actions` /
  `lp_game_control_set_server_frame_rate` /
  `lp_game_control_set_send_to_server` /
  `lp_game_control_send_to_server` / `lp_game_control_clear` /
  `lp_game_control_next_packet`), PROPOSED-ONLY — the freeze
  moves 285 -> 302 standalone / 295 -> 312 standing order.
  The three rumble functions (`lp_game_control_rumble_trigger` /
  `lp_game_control_rumble_set_toggles` /
  `lp_game_control_rumble_toggles`) + `LpGameControlRumbleSettings`
  are SHELL-LOCAL (no core rumble surface exists — a code search
  of remote base main `f251ca87` finds zero hits for "rumble" or
  "haptic"), implemented by the Linux shell's gamepad adapter,
  NOT part of the base export, and NOT counted in the freeze.
- `docs/U55-GAME-CONTROL-PARAMETERS.md`: Qt 6 consumption
  (evdev / SDL-style gamepad source — the Qt layer owns the
  choice, no `QGamepad` in Qt 6, do not invent one; settings UI
  under Preferences → Input; per-account persistence under XDG
  config, `# linkpoint-game-control-settings v1` file, corrupt
  file fails safe to viewer defaults; rumble mapping; caps-absent
  / region-disabled behaviour — gate false on the local OpenSim,
  feed moves the avatar through AgentUpdate flags only),
  vectors V1–V9, live legs L1–L5, traps, follow-ups.
- `tools/u55_game_control_harness.cpp` + stub extension + CMake
  target.
- Deliberately NOT declared: no GameControlData send symbol (the
  session's `maybeSendGameControlData` is private — the shell
  drives sends through feed/mode/cursor verbs); no poll-send
  symbol (the deadline is the engine's); no LEAP/camera symbol
  (turn/look amplitudes + flycam channels ride on
  `LpGameControlActions`; bodyYaw is not integrated from yaw
  amplitude, F55.4 — a U-61 follow-up); no mode auto-derive symbol
  (mode is shell-set, F55.5); no LSL `game_control` event symbol
  (server-side, no viewer code exists for it); no GameControlInput
  High 32 send symbol (deprecated, never sent); no per-axis-options
  setter symbol (the shell passes calibrated axes through
  `feed_input` — the options live in the engine, fed by the shell's
  own settings file); no rumble strength/duration symbol
  (unpinned — one brief pulse per trigger until a device needs
  more).

## 2. What did NOT change

Login screen + start-location control + all 45 prior contracts
(animesh, E-1, U-59 macro, E-3, voice gate, U-60 text mode,
eviction, camera, camera floater, light fade, mesh LOD, U-61
camera, U-62 voice moderation, U-63 i18n, U-64 account creation,
U-65 omnifilter, U-66 director, U-67 recording consent, U-68
motion interpolation, U-69 asset streaming, U-74 accessibility,
U-79 minimap, U-51 area search, U-52 animation override, U-53
photo studio, U-54 chat history, E-4 water fog, E-5 glow /
emissive-alpha, E-6 SH ambient, E-7 sun shadows, spot projector,
spot shadows, streaming, HUD, filament, diagnostics, scope,
language section, layout theme, LOD UI, teleport, teleport UI)
untouched; `src/SessionController.cpp` untouched; base-seed
untouched (U-67 + U-52 AO overhaul in flight there; Session 2
flag blocks base-seed ops). No WORK-QUEUE claim — U-55 is already
in base remote main `f251ca87`.

## 3. Verification performed

- `u55_game_control_harness` compiles clean
  (`g++ -std=c++17 -Wall -Wextra`, zero warnings) + runs, all
  235 stub checks pass: constants 18, AgentControl table 19
  (incl. NUDGE_AT_POS `0x80000` at bit 19 and the
  ALWAYS_RUN-not-defined check), modes 13 (wire + semantic
  counts), axes/buttons/semantic/misc 55, calibration 12 (the
  core's vectors incl. dead-zone edges, offset, multiplier
  inversion/clamps), fan-out/merge 6, run hysteresis 6 (the
  core's 28000/31000/25000/23000/22000 vectors), default
  mappings 56 (verbatim Avatar / Mouselook / Cursor / Flycam /
  Captive tables incl. F55.2 Roll CCW/CW unbound), session
  verbs 35 (all 17 fail honestly vs the stub; state getters
  fill the defined empty form — mode AVATAR, all zeros — with
  rc = failure; argument validation pinned), rumble 11 (all
  three triggers fail honestly with no device; toggles echo
  the shell default, all OFF).
- ALL 46 harnesses re-run after the stub change — compiled
  clean, zero warnings, ran rc 0, TOTAL 3871 [ok] = 3636
  cycle-55 baseline + 235 new (every prior harness matches its
  cycle-55 count exactly: accessibility 163, account_creation
  114, ao 134, camera_floater 36, camera 73, diagnostics 110,
  director 236, e1_light 13, e3_light 14, e3_remainder 55,
  e4_water_fog 60, e6_ambient 21, eviction 28, filament 33,
  glow 118, hud 76, i18n 99, language_section 87, layout_theme
  493 [ok] lines — 6757 in its own summary line, the known
  count-basis discrepancy, 0 failures either way, not chased —
  light_fade 29, lod_ui 54, macro 22, material 65, mesh_lod 47,
  motion_interpolation 50, omnifilter 214, photo_studio 129,
  scope 13, script_dialogs 85, spot_projector 98, spot_shadow
  53, streaming 78, sun_shadow 120, teleport 32, teleport_ui
  63, u51_area_search 84, u54_chat_history 92, u60_text_mode
  29, u62_voice_moderation 105, u67_recording_consent 44,
  u79_minimap 75, voice_gate 14, water_glint 78; login +
  animesh ran rc 0 base_not_linked, different output format;
  macro's 7 / teleport's 4 / teleport_ui's 9 "FAILED" strings
  are the expected enum/phase names on [ok] lines, unchanged
  from cycle 55).
- Local OpenSim answers on 127.0.0.1:9000 (HTTP 404 = grid
  listening; grid was UP at cycle start, no restore needed);
  nothing downloaded, /tmp harness binaries removed.
- In-cycle note, kept on record: the stub's
  `lp_game_control_calibrate` dead-zone test uses the ternary
  `v < 0 ? -v < dz : v < dz` — `v` is `long`, so `-v` cannot
  overflow at -32768; the harness pins the boundary (2047 → 0,
  2048 → 2048) against the stub.

## 4. Live legs (not claimed)

- Live U-55 legs L1–L5 (L1 caps-absent OpenSim leg: gate false,
  feed → AgentUpdate `0x411`, 0 GameControlData; L2 mode flips
  Avatar → Mouselook → Flycam → Cursor → NONE, wire ActionMode
  + slot counts per mode; L3 sit/stand one-pulse +
  `requestSitOnObject` against a scripted object; L4 rumble
  pulses on teleport / IM arrival / collision with per-action
  toggles; L5 a grid that offers GameControlEnabled — unproven
  anywhere, the server half rests on the protocol tests + the
  scripted-socket session test) wait on the `.so` + a live
  session + a real controller + the Qt 6 build. The turn-rate
  constant for integrating bodyYaw from yaw amplitude (F55.4)
  is a U-61 follow-up.

## 5. Not verified (pending, labelled in code and docs)

- Qt 6 build (no Qt 6 on VM).
- Base `.so` link (no C ABI export yet; this section adds +17
  counted names — the freeze moves 285 → 302 standalone /
  295 → 312 standing order, PROPOSED-ONLY until the C-ABI claim
  freezes them).
- Live U-55 legs L1–L5 wait on the `.so` + a live session + a
  real controller + the Qt 6 build.
- The Qt 6 Preferences → Input page, the gamepad adapter
  (evdev/SDL source), the per-account settings file
  writer/reader, and the rumble driver are specified, not built.
- animesh_harness.cpp still has NO CMake target (pre-existing
  since cycle 2, not fixed here).
- Disk: 52 GB free at cycle start — BELOW the 55 GB floor.
  Nothing was downloaded this cycle; source-only work, /tmp
  harness binaries removed.
- Base-seed untouched (U-67 + U-52 AO overhaul in flight there;
  Session 2 flag blocks base-seed ops).

# Verification record — Linkpoint Linux, mirror cycle 57 (Dec 2, 2026)

## 1. What landed

E-6 analytic amblit term — pure resolver + Filament-expression
decision (design §6), LANDED in Linkpoint-Android remote main
`36412dcf` (session 260, local `2fd1b7d`, tree `f84252ae`;
capture note `amblit-term-s260.md`). Base surface pinned
field-for-field against the landed trunk (read-only): `core/env/
Amblit.kt` (the pure resolver + `resolveBind`) and `core/src/test/
kotlin/app/linkpoint/core/AmblitTest.kt` (13 tests, vectors
hand-computed and independently re-derived before pinning);
`DynamicSH.kt:104` `srgbToLinear` (the sRGB EOTF the grey path
decodes with). Every vector below was re-derived with Python
before pinning in the harness and reproduces the trunk pin to
`1e-12`.

- `include/linkpoint_base.h`: new "Analytic amblit term (E-6
  remainder)" section (+334 lines with the E-6 comment updates):
  constants `LP_AMBLIT_EXPONENT` 0.9 / `LP_AMBLIT_SCALE` 0.57 /
  `LP_AMBLIT_SKY_AMBIENT_SCALE` 1.5 / `LP_AMBLIT_SKY_SUNLIGHT_SCALE`
  1.5 (record only — it scales `sunlit`, not `amblit`) /
  `LP_AMBLIT_PROBE_AMBIANCE_AUTO_ADJUST` 1.0 (also the
  probe-scale default) / luminance weights 0.2126 / 0.7152 /
  0.0722 (sum exactly 1.0); structs `LpProbeMixWeights`
  (amblit_weight / probe_weight) and `LpAmblitBind` (grey /
  amblit_weight / probe_weight); ten pure helpers (NOT counted
  names — the freeze stays 302 standalone / 312 standing
  order, exactly as the cycle-54 `lp_env_sun_ambient_raise`
  precedent): `lp_amblit_srgb_to_linear`,
  `lp_amblit_tmp_ambient`, `lp_amblit_raw`,
  `lp_amblit_ambient_lighting_factor`,
  `lp_amblit_grey_per_frame`, `lp_amblit_classic_per_frame`,
  `lp_amblit_probe_mix_weights`, `lp_amblit_mix`,
  `lp_amblit_probe_scale_for_asset` (C has no nullable double,
  so an absent key rides as `has_asset_value` 0 → 1.0),
  `lp_amblit_resolve_bind` (one resolver for grey + both
  weights, so the shader additive and the IBL intensity can
  never disagree about the mix). The Filament expression is
  contract, not code: (a) the IndirectLight intensity carries
  the s² probe weight; (b) the amblit term enters `prim_lit.mat`
  (+ masked sibling) as a `postLightingColor` additive
  `amblitFrag · (1-s) · baseColor/π`, ACCUMULATING (`+=`),
  never overwriting the write-once projector slot; (c) NOT
  emissive, NOT `ambientOcclusion` — no symbol of either kind
  exists in the section (verified by grep). Every amblit value
  is double, not float — the trunk resolver is Double and the
  pins are 1e-12, which float cannot carry. The E-6 section's
  stale "no amblit symbol is declared here" notes now point at
  this section; the material-wiring uniform BINDING
  (`uAmblitGrey` / `uAmblitLightDir` / `uAmblitProbeScale` into
  `prim_lit.mat`) remains the follow-up, NOT this cycle.
- `docs/AMBLIT-PARAMETERS.md` (new): the mix, the probe-scale
  asset rule, the Filament expression, Qt 6 consumption
  (one `LpAmblitBind` per frame → four uniforms; IndirectLight
  intensity from `bind.probe_weight`), vectors A1–A14, traps
  (the `waterF :387/:526` cites are WRONG — correct
  `:213-217` / `:293` / `:299` / `:301`; the TS reference
  generator still raises `sunAmbient`; classic is record-only),
  live legs L1–L4.
- `tools/amblit_harness.cpp` + stub extension + CMake target:
  all 13 `AmblitTest` vectors reproduced (tmpAmbient golden
  0.4375 / identity / full cloud 0.625 / per-channel;
  amblitRaw pins 0.2708663822776884 / 0.16368951558707745; the
  four `ambientLightingFactor` pins incl. the s260-fixed
  `|dot| 0.5 → 0.9375`; grey 0.034345707433052874 /
  0.08944999032424292 / 0.1724679879013701; classic
  0.4062995734165326; mix weights at s = 0 / 0.5 / 1 / 1.5 /
  -0.5; mix vectors; probe-scale asset rule; resolveBind
  default-sky grey 0.06071076308473411 + weights (0, 1) and the
  composition check), plus the sRGB branch pins and the
  constants. The stub computes every pure function for real;
  NULL array arguments are ignored silently (no crash).
- Stale-note fixes only, no behaviour change:
  `docs/E6-SH-AMBIENT-PARAMETERS.md` §5 tail now points at the
  cycle-57 resolver contract; the e6 CMake block comment and
  the `e6_ambient_harness.cpp` header comment no longer claim
  "no amblit symbol".

## 2. What did NOT change

Login screen + start-location control + animesh + E-1 + U-59 +
E-3 + voice-gate + U-60 + eviction + camera + camera-floater +
light-fade + LOD-policy + LOD-UI + retry-teleport +
teleport-overlay + U-62 + E-3-remainder + U-64 + U-67 + U-68 +
U-69 + U-74 + U-79 + E-4 + E-5 + E-7 + spot-projector +
spot-shadows + material + HUD + diagnostics + i18n + language
section + layout-theme + scope + script-dialogs + streaming +
filament + AO + photo-studio + omnifilter + U-51 + U-52 + U-54
+ U-55 contracts untouched; base-seed untouched (U-67 + U-52
AO overhaul in flight there; Session 2 flag blocks base-seed
ops — no WORK-QUEUE claim, no base-side work this cycle).

## 3. Verification performed

- `amblit_harness` compiles clean (`g++ -std=c++17 -Wall
  -Wextra`, zero warnings) + runs, all 42 stub checks pass
  (constants 5, sRGB branches 4, tmpAmbient 4, amblitRaw 2,
  ambientLightingFactor 4, grey 3, classic 1, mix weights 5,
  mix 3, probe scale 2, resolveBind 8, NULL 1). The 13 trunk
  vectors reproduce exactly; the mix `s = 0.5` vector prints
  `0.15000000000000002` in Python and passes at the `1e-12`
  tolerance, as expected for double arithmetic.
- ALL 47 harnesses re-run after the stub change — compiled
  clean, zero warnings, ran rc 0, zero `[FAIL]` markers,
  TOTAL 3913 [ok] = 3871 cycle-56 baseline + 42 new (every
  prior harness matches its cycle-56 count exactly;
  layout_theme 493 [ok] lines, 6757 in its own summary line —
  known count-basis discrepancy, 0 failures either way, not
  chased; macro's 7 / teleport's 4 / teleport_ui's 9 "FAILED"
  strings are the expected enum/phase names in diagnostic +
  [ok] lines, not failed checks — verified by grep: the macro
  lines are `outcome=FAILED` diagnostics each followed by its
  [ok] check, the teleport_ui line is the rendered card text
  `FAILED` phase name). Login + animesh use a different output
  format (no [ok] markers) but both ran rc 0 and reported
  base_not_linked honestly. The stub was compiled once to an
  object file for the re-run loop (same flags, same result);
  the amblit harness was also compiled standalone in the
  direct form (`g++ ... tools/amblit_harness.cpp
  tools/linkpoint_base_stub.cpp`) with zero warnings.
- Local OpenSim answers on 127.0.0.1:9000 (HTTP 404 = grid
  listening; grid was UP at cycle start, no restore needed);
  nothing downloaded, /tmp harness binaries removed.
- In-cycle note, kept on record: the harness's mix-weights
  checks combine both weights into one `check()` each (5
  checks for 5 scales), so the harness total is 42, not the
  46 first sketched — the count is the `check()` calls, and
  the re-run total closes exactly (3871 + 42 = 3913).

## 4. Live legs (not claimed)

- Live amblit legs L1–L4 (bind live at s = 1 / 0.5, the mix
  live across a day-cycle step, noon calibration re-check on
  device after the wiring, the material wiring itself) wait on
  the `.so` + a live session + the Android session-262 wiring
  landing first.
- The material wiring (next chunk): `uAmblit` in `prim_lit.mat`
  + masked sibling, `EnvironmentRenderer` bind,
  `iblIntensity` consequence — NOT this chunk, recorded as
  follow-up in docs/AMBLIT-PARAMETERS.md §7 and in the
  header.

## 5. Not verified (pending, labelled in code and docs)

- Qt 6 build (no Qt 6 on VM).
- Base `.so` link (no C ABI export yet; this section adds +0
  counted names — the freeze stays 302 standalone / 312
  standing order, PROPOSED-ONLY until the C-ABI claim freezes
  them; all ten functions are pure helpers, computed for real
  by the stub).
- Live amblit legs L1–L4 wait on the `.so` + a live session +
  the session-262 wiring.
- The Qt 6 3D-view binding of the four per-frame uniforms and
  the Filament `IndirectLight` intensity rule are specified,
  not built.
- animesh_harness.cpp still has NO CMake target (pre-existing
  since cycle 2, not fixed here).
- Disk: 52 GB free at cycle start — BELOW the 55 GB floor.
  Nothing was downloaded this cycle; source-only work, /tmp
  harness binaries removed.
- Base-seed untouched (U-67 + U-52 AO overhaul in flight there;
  Session 2 flag blocks base-seed ops).

# Verification record — Linkpoint Linux, mirror cycle 59 (Dec 2, 2026)

## 1. What landed

E-6 amblit material wiring (design §6 E-6 remainder), LANDED
in Linkpoint-Android remote main `f2016b31` (session 262, local
`4e0e4e8`, tree `8af76829`; capture note `amblit-wiring-s262.md`).
Base surface pinned field-for-field against the landed trunk
(read-only): `core/env/Amblit.kt` (`resolveBind` + `AmblitTest`
16/16 — 13 resolver + 3 resolveBind, the s260 note undercounted
at 13), `core/env/DynamicSH.kt` (`iblIntensity(ambient,
probeScale = 1.0)` + `fingerprint` + `DynamicSHTest` 15/15),
`core/env/Environment.kt` (`Sky.reflectionProbeAmbiance` —
DEFAULT_SKY 1.0, `normalizeSky` reads both
`reflection_probe_ambiance` and `reflectionProbeAmbiance`,
absent/garbage key → 1.0 auto-adjust at parse, present value
passes through incl. 0.0, lerps in `blendSky` — plus `EnvTest`
12/12), `app/.../world/Materials.kt:438` (`reamblit` +
`AmblitMaterialTest` 5/5), `WorldRenderer.kt:828`
(`syncEnvironment` calls `reamblit` right after
`materials.relight(lighting)`, ~1/s), `IndirectLightManager.kt:66`
(`update` gains `probeScale`, default 1.0),
`ReflectionsManager.kt:72` (fingerprints with the
probe-scale-aware intensity), `materials/prim_lit.mat` +
`prim_lit_mask.mat` (three uniforms + the `+=` block after the
projector block).

- `include/linkpoint_base.h`: new "Amblit material wiring (E-6
  remainder, session 262)" section (+411 lines with the stale-note
  fixes): constants `LP_DYNAMIC_SH_IBL_INTENSITY_FACTOR` 4.0f /
  `LP_DYNAMIC_SH_IBL_INTENSITY_MIN` 0.05f (base-clamp floor ONLY —
  the final result can still be 0.0 at s = 0) /
  `LP_DYNAMIC_SH_IBL_INTENSITY_MAX` 4.0f /
  `LP_DYNAMIC_SH_FINGERPRINT_QUANTUM` 0.002f /
  `LP_DYNAMIC_SH_INTENSITY_FINGERPRINT_QUANTUM` 0.01f (absolute,
  NOT Lumiya's relative step, which collapsed to a constant 100) /
  `LP_DYNAMIC_SH_COEFFS` 27; uniform names
  `LP_AMBLIT_UNIFORM_GREY` / `LP_AMBLIT_UNIFORM_LIGHT_DIR` /
  `LP_AMBLIT_UNIFORM_WEIGHT` (exactly three — there is NO
  `uAmblitProbeScale` uniform, session 262 corrected the design's
  naming); three pure helpers (NOT counted names):
  `lp_dynamic_sh_ibl_intensity` (Lumiya luminance×4 base × the
  s² probe weight, float like the trunk, pins at 1e-3),
  `lp_dynamic_sh_fingerprint` (Kotlin `Math.round(float)` =
  floor(x + 0.5) quantize, int64), `lp_amblit_fragment_term`
  (the shader arithmetic `grey × factor × weight × baseColor/π`,
  double, 1e-12); four session verbs (COUNTED, +4 —
  PROPOSED-ONLY, the freeze moves 302 -> 306 standalone / 312
  -> 316 standing order): `lp_env_sky_probe_scale`,
  `lp_materials_reamblit`, `lp_env_indirect_light_update`,
  `lp_env_reflections_update` (each with an `int* rebuilt`
  out-param for the fingerprint-gated rebuild, so the stub's
  rc 1 = base_not_linked never collides with "rebuilt").
  The −0.0 trap is pinned in the section comment:
  `probeMixWeights` at s < 0 yields probeWeight −0.0 and
  `iblIntensity` at s < 0 yields −0.0 — equal to 0.0 under ==
  but not identical under Kotlin data-class == / Double.equals,
  so the bind is compared field-wise with an epsilon.
- `tools/amblit_wiring_harness.cpp` + stub extension + CMake
  target: 47 checks (constants 9, default-scale ibl pins 5,
  probe-weight ibl pins 8, resolveBind 6, −0.0 trap 2, fragment
  term 5, fingerprint 6, session verbs 5, NULL 1). The
  fragment-term goldens were re-derived with Python before
  pinning (s = 0.5: parallel normal 0.0020498584169844065 /
  0.0010249292084922033 / 0.004099716833968813; perpendicular
  0.0027331445559792087 / 0.0013665722779896044 /
  0.005466289111958417). The stub computes the three pure
  helpers for real (float luminance for the intensity, exactly
  like the trunk's FloatArray path — the double luminance
  constants belong to the grey path); the four session verbs
  return 1 (base_not_linked); NULL array arguments are ignored
  silently (no crash).
- Parameters-doc alignment (the cycle-57/58 note): the Linux
  parameters doc no longer names `uAmblitProbeScale` as a
  uniform anywhere. `docs/AMBLIT-PARAMETERS.md`: the §1 table
  now lists three uniforms + the resolved probe scale as an
  INPUT (not a uniform); §2 Sky + iblIntensity paragraphs
  updated to the landed wiring; §3 marked LANDED (cycle 59);
  §4 four uniforms → three, plus the syncEnvironment cadence
  (reamblit right after relight, ~1/s), the
  IndirectLight/reflections update verbs, and the −0.0 trap;
  §5 vectors A15–A17 added (ibl pins, fingerprint, fragment
  term); §7 L4 marked LANDED; §8 now forbids the Filament
  implementation symbols / Sky-asset parsing / syncEnvironment
  symbol / `uAmblitProbeScale` instead of the wiring symbols
  themselves. `docs/E6-SH-AMBIENT-PARAMETERS.md` §5 + §6 fixed
  the same way (the uniform list, the "follow-up — NOT declared
  in this cycle" paragraph, the "until then the lit path gets
  ambient ONLY via the IBL" standing limit — now lifted).
  The header's own stale mentions were fixed in the same pass
  (E-6 section Filament-expression paragraph + "not declared"
  bullets; amblit-section uniform list + "not declared" list).
  Every remaining `uAmblitProbeScale` string in the repo is a
  correction record ("there is no uAmblitProbeScale uniform"),
  verified by grep.
- `CMakeLists.txt`: `amblit_wiring_harness` target added; the
  stale amblit-harness block comment no longer names
  `uAmblitProbeScale` as a uniform.

## 2. What did NOT change

Login screen + start-location control + animesh + E-1 + U-59 +
E-3 + voice-gate + U-60 + eviction + camera + camera-floater +
light-fade + LOD-policy + LOD-UI + retry-teleport +
teleport-overlay + U-62 + E-3-remainder + U-64 + U-67 + U-68 +
U-69 + U-74 + U-79 + E-4 + E-5 + E-7 + spot-projector +
spot-shadows + material + HUD + diagnostics + i18n + language
section + layout-theme + scope + script-dialogs + streaming +
filament + AO + photo-studio + omnifilter + U-51 + U-52 + U-54
+ U-55 contracts untouched (the amblit resolver section from
cycle 57 is untouched except its uniform list / "not declared"
comments, which the wiring supersedes); base-seed untouched
(U-67 + U-52 AO overhaul in flight there; Session 2 flag blocks
base-seed ops — no WORK-QUEUE claim, no base-side work this
cycle).

## 3. Verification performed

- `amblit_wiring_harness` compiles clean (`g++ -std=c++17
  -Wall -Wextra`, zero warnings) + runs, all 47 stub checks
  pass (constants 9, ibl default-scale 5, ibl probe-weight 8,
  resolveBind 6, −0.0 trap 2, fragment term 5, fingerprint 6,
  session verbs 5, NULL 1). All 3 `resolveBind` vectors are
  covered (default sky grey 0.06071076308473411 + weights
  (0, 1); weights follow the mix at s = 0 / 0.5 / 2 / −0.5;
  grey is the composition). The s = 0 → intensity 0.0 pin
  holds (the old 0.05 floor is gone from the result); the
  −0.0 signbit pins hold (probeWeight and intensity both
  −0.0 at s = −0.5, both == 0.0); the projector is preserved
  bit-for-bit at weight 0 and the term accumulates (+=, never
  =) at weight 0.5; the fingerprint moves on a probe-scale
  change (s = 1 vs 0.5 vs 0).
- ALL 48 harnesses re-run after the stub change — compiled
  clean, zero warnings, ran rc 0, zero `[FAIL]` markers,
  TOTAL 3960 [ok] = 3913 cycle-57/58 baseline + 47 new (every
  prior harness matches its cycle-57 baseline count exactly,
  incl. amblit 42, e6_ambient 21, u62_voice_moderation 105,
  layout_theme 493 [ok] lines — known count-basis discrepancy
  in its own summary line, 0 failures either way, not chased;
  macro's 7 / teleport's 4 / teleport_ui's 9 "FAILED" strings
  are the expected enum/phase names on [ok] lines, not failed
  checks). Login + animesh use a different output format (no
  [ok] markers) but both ran rc 0 and reported base_not_linked
  honestly.
- Local OpenSim answers on 127.0.0.1:9000 (HTTP 404 = grid
  listening; grid was UP at cycle start, no restore needed);
  nothing downloaded, /tmp harness binaries removed.
- In-cycle note, kept on record: the re-run loop compiles the
  9k-line stub 48 times and takes ~8 minutes wall-clock
  (one harness per ~15 s); the per-harness counts are
  unchanged by that, and the loop's TOTAL closes exactly
  (3913 + 47 = 3960).

## 4. Live legs (not claimed)

- Live amblit wiring legs (bind live at s = 1 / 0.5 / 0, the
  mix live across a day-cycle step with a cloud-shadow-bearing
  sky, a probe-scale move rebuilding the IndirectLight AND the
  cubemap skybox on the same sync, noon calibration re-check
  on device after the wiring) wait on the `.so` + a live
  session + the Filament 3D view. The masked sibling's
  fog-hook ordering vs `postLightingColor` is UNPINNED (the
  s246 open flag; the amblit term rides the same slot as the
  projector term, so no new question).

## 5. Not verified (pending, labelled in code and docs)

- Qt 6 build (no Qt 6 on VM).
- Base `.so` link (no C ABI export yet; this section adds +4
  counted session verbs — the freeze moves 302 -> 306
  standalone / 312 -> 316 standing order, PROPOSED-ONLY until
  the C-ABI claim freezes them; the three pure helpers are
  computed for real by the stub).
- Live amblit wiring legs (see §4) wait on the `.so` + a live
  session + the Filament 3D view; noon brightness calibration
  must be re-checked on device after the wiring, never assumed.
- The Qt 6 3D-view binding (syncEnvironment cadence, Filament
  IndirectLight + cubemap rebuilds, the three uniforms per lit
  instance) is specified, not built.
- animesh_harness.cpp still has NO CMake target (pre-existing
  since cycle 2, not fixed here).
- Disk: 52 GB free at cycle start and close — BELOW the 55 GB
  floor. Nothing was downloaded this cycle; source-only work,
  /tmp harness binaries removed.
- Base-seed untouched (U-67 + U-52 AO overhaul in flight there;
  Session 2 flag blocks base-seed ops).

# Verification record — Linkpoint Linux, mirror cycle 60 (Dec 2, 2026)

## 1. What landed

Phase 4 live material editor state model (LLMaterialEditor live
mode, design §6), LANDED in Linkpoint-Android remote main
`80e6d7ed` (sessions 263/264, local `4fe3e38`, tree `fcead4e9`,
parent `f2016b31`; capture note `material-editor-s263.md`).
Base surface pinned field-for-field against the landed trunk
(read-only): `core/.../scene/MaterialEditor.kt` (263 lines —
`MaterialFaceState`, `BLANK_MATERIAL_ASSET_ID`
`968cbad0-4dad-d64e-71b5-72bf13ad051a`, `resolveEditorState`,
`EditorField` dirty set mirroring the D_* bits, `applyEdit`,
`buildOverrideDocument` with the dirty gate,
transparency↔alpha helpers), `ViewerSession.kt:974`
(`commitFaceMaterialEdit` +32 — queue the face's merged
override document + flush immediately, `mOverrideInProgress`
in-flight guard; second commit refused while one is in flight,
selection updates dropped during a commit),
`ViewerSession.kt:934/957` (`queueFaceMaterialModify` /
`flushMaterialUpdates` — base-internal steps of the atomic
commit, NOT declared here), `GltfMaterial.kt:56`
(`GltfMaterial` sDefaults + `MaterialOverride` nullable
fields + `ResolvedPbr.resolve` override → base → sDefault
with [0,1] clamps + `TextureSlot` order BASE_COLOR, NORMAL,
METALLIC_ROUGHNESS, EMISSIVE), `MaterialWriter.kt`
(`MAX_MATERIAL_UPDATES` = 255; queue cleared on flush either
way, no retry), `MaterialEditorTest.kt` 18/18 (all vectors
reproduced in the harness below).

- `include/linkpoint_base.h`: new "Live material editor
  (Phase 4, design §6)" section: constants
  `LP_BLANK_MATERIAL_ASSET_ID`
  `968cbad0-4dad-d64e-71b5-72bf13ad051a`,
  `LP_MATERIAL_NIL_UUID`, `LP_MATERIAL_MAX_UPDATES` 255,
  `LP_MATERIAL_EDITOR_FIELD_COUNT` 11; enums
  `LpMaterialFaceState` (NO_MATERIAL / BLANK / BASE_ONLY /
  OVERRIDE), `LpMaterialAlphaMode` (OPAQUE / BLEND / MASK),
  `LpMaterialTextureSlot` (TextureInfo order),
  `LpMaterialEditorField` (11 fields, D_* mirror —
  transparency shares the BASE_COLOR bit, no D_TRANSPARENCY);
  structs `LpTextureTransform`, `LpGltfMaterial` (sDefaults
  pinned), `LpMaterialOverride` (nullable per-field `has_*`
  flags; an override never clears a texture slot),
  `LpMaterialEditorState` (face state + merged material +
  base id + dirty mask + editable + unsaved-changes +
  transparency spinner), `LpMaterialEdit` (one field + value;
  `use_percent` distinguishes the transparency form from
  the RGB form of a BASE_COLOR edit); six pure helpers (NOT
  counted names): `lp_gltf_material_defaults`,
  `lp_material_alpha_from_transparency`,
  `lp_material_transparency_from_alpha`,
  `lp_material_editor_resolve`,
  `lp_material_editor_apply_edit`,
  `lp_material_editor_build_override_document`,
  `lp_material_editor_dirty_has`; ONE counted session verb
  (+1, PROPOSED-ONLY — the freeze moves 306 -> 307
  standalone / 316 -> 317 standing order):
  `lp_commit_face_material_edit` (queue the merged override
  document + flush immediately, atomically; the
  `mOverrideInProgress` guard lives inside the verb).
- `docs/MATERIAL-EDITOR-PARAMETERS.md`: Qt 6 consumption
  (single-instance `live_material_editor` floater, resizable
  desktop window, keyboard-first Tab/Enter/Esc, controls
  disabled for NO_MATERIAL/BLANK, live send on every
  control commit, fan-out to every selected face once the
  selection model exists, XDG geometry only — no settings
  file), vectors V1–V18, live legs.
- `tools/material_editor_harness.cpp` + stub extension +
  CMake target: 123 checks (sDefaults 8, constants 4,
  transparency helpers 6, resolve no-material 7, nil/empty
  2, blank 5, base-only 8, override merge 7, override-no-base
  4, edit dirty+value 8, non-editable no-op 4, transparency
  edit 5, base-colour keeps alpha 2, dirty gate 5, texture
  clear/set 6, double-sided+mode+cutoff 7, transforms
  survive 7, clamping 7, accumulation 5, commit verb 2,
  NULL guards 6, dirty_has out-of-range 1).
- Deliberately NOT declared: no selection / picking symbol
  (the editor takes objectId + side as input; the selection
  model is a separate prerequisite chunk), no floater / UI
  symbol, no queue / flush decomposition symbols
  (`queueFaceMaterialModify` / `queueFaceMaterialApply` /
  `flushMaterialUpdates` are base-internal steps of the
  atomic commit), no ModifyMaterialParams cap symbol, no
  asset-fetch symbol, no material-instance / renderer
  symbol, no Object-tab MultipleObjectUpdate symbol, no
  presence-aware serializer symbol (recorded deviation: the
  trunk emits the FULL merged display document, so an edit
  freezes the displayed base values for untouched fields
  into the override; whether the viewer's asJSON omits
  non-overridden fields was NOT pinned — a presence-aware
  serializer is a queued follow-up, not guessed here).

## 2. What did NOT change

Login screen + start-location control + animesh + E-1 + U-59
+ E-3 + voice-gate + U-60 + eviction + camera +
camera-floater + light-fade + LOD-policy + LOD-UI +
retry-teleport + teleport-overlay + U-62 + E-3-remainder +
U-64 + U-67 + U-68 + U-69 + U-74 + U-79 + E-4 + E-5 + E-7 +
spot-projector + spot-shadows + material + HUD + diagnostics
+ i18n + language-section + layout-theme + scope +
script-dialogs + streaming + filament + AO + photo-studio +
omnifilter + U-51 + U-52 + U-54 + U-55 + amblit + amblit
wiring contracts untouched. Base-seed untouched (U-67 + U-52
AO overhaul in flight there; Session 2 flag blocks
base-seed ops). No WORK-QUEUE claim.

## 3. Verification performed

- `material_editor_harness` compiles clean
  (g++ -std=c++17 -Wall -Wextra, zero warnings) + runs,
  all 123 stub checks pass (the 18 Android test vectors
  reproduced: V1–V18; the commit verb fails honestly rc 1
  base_not_linked; pure helpers compute for real).
- ALL 49 harnesses re-run after the stub extension —
  compiled clean, zero warnings, ran rc 0, zero [FAIL]
  markers, TOTAL 4083 [ok] = 3960 cycle-59 baseline + 123
  new (every prior harness matches its baseline count
  exactly; layout_theme 493 [ok] lines — known count-basis
  discrepancy, 0 failures either way, not chased; macro's 7
  / teleport's 4 / teleport_ui's 9 "FAILED" strings are the
  expected enum/phase names on [ok] lines, not failed
  checks; login + animesh ran rc 0, base_not_linked, no
  [ok] format).
- Local OpenSim answers on 127.0.0.1:9000 (HTTP 404 = grid
  listening; grid was UP at cycle start, no restore needed);
  nothing downloaded, /tmp harness binaries removed.

## 4. Live legs (not claimed)

- Live editor leg (resolve shows merged values for a rezzed
  prim's face, a live edit sends on every control commit with
  no Apply/OK, the merged override document arrives at the
  region's ModifyMaterialParams cap, a second commit while
  one is in flight is refused by the guard) waits on the
  `.so` + a live session + the Filament 3D view + the
  selection model. ModifyMaterialParams support on the local
  OpenSim is unknown — the live leg first probes the cap's
  presence. The server echo (0x4175 / 0x80) is observed, not
  consumed as confirmation.

## 5. Not verified (pending, labelled in code and docs)

- Qt 6 build (no Qt 6 on VM).
- Base `.so` link (no C ABI export yet — the header remains
  a documented target contract; this section adds +1 counted
  session verb — the freeze moves 306 -> 307 standalone /
  316 -> 317 standing order, PROPOSED-ONLY until the C-ABI
  claim freezes it; the pure helpers are computed for real
  by the stub).
- Live editor legs (see §4) wait on the `.so` + a live
  session + the Filament 3D view + the selection model; the
  floater window + control layout + keyboard map are
  specified, not built.
- animesh_harness.cpp still has NO CMake target (pre-existing
  since cycle 2, not fixed here).
- Disk: 52 GB free at cycle start and close — BELOW the 55 GB
  floor. Nothing was downloaded this cycle; source-only work,
  /tmp harness binaries removed.
- Base-seed untouched (U-67 + U-52 AO overhaul in flight there;
  Session 2 flag blocks base-seed ops).

# Verification record — Linkpoint Linux, mirror cycle 61 (Dec 2, 2026)

## 1. What landed

U-56 Simplified / onboarding mode (design §14), CORE LANDED in
linkpoint-base remote main `116c08f4f` (2026-11-30; claim
`6490445d`, record `5b37b2754`; suite 1028 → 1043), verified this
cycle as an ancestor of remote base main `f251ca87` (compare API:
ahead 60, behind 0). First U-56 mirror — never mirrored before.
Base surface pinned field-for-field against remote `f251ca87`
via GitHub API + raw reads — NOT from the stale local base-seed
clone: `ViewerMode.kt` (182 lines — ViewerMode enum, parse
fail-open to Extended, DEFAULT_MODE Simplified,
SIMPLIFIED_DRAW_DISTANCE_METERS 64f, EXTENDED 128f,
ModeDefaults, ViewerModeState, serialize/parse of the
`linkpoint-viewer-mode v1` format), `Login.kt`
(`LoginResult.firstLogin: Boolean? = null`, tolerant
`first_login` parse), `ViewerSession.kt` (`_viewerMode`
StateFlow + `viewerMode`, `_loginFirstLogin` + `loginFirstLogin`,
`setViewerMode` / `loadViewerMode(text: String?)` /
`viewerModeText()`, `drawDistanceMeters()`, `applyViewerMode`
re-sending AgentUpdate when connected and the mode changed,
connect() recording `firstLogin` and clearing `firstRun`,
disconnect resetting `loginFirstLogin` only,
`sendAgentUpdate` far via `drawDistanceMeters()`).

Landed in this repo: the U-56 C ABI contract in
include/linkpoint_base.h (new "Simplified / onboarding mode
(U-56)" section, +311 lines): constants
LP_VIEWER_MODE_SIMPLIFIED_FAR_METERS 64.0f /
LP_VIEWER_MODE_EXTENDED_FAR_METERS 128.0f /
LP_VIEWER_MODE_FILE_HEADER / LP_VIEWER_MODE_FILE_NAME
"viewer-mode"; LpViewerMode, LpModeDefaults (draw distance,
first-person avatar visible, camera offset rear view,
camera offset scale), LpViewerModeState; six pure helpers
(parse, name, defaults, fresh, serialize, parse_state — NOT
counted names); seven counted session verbs — get, set, load,
text, far, clear_first_run, login_first_login (the freeze
moves 307 -> 314 standalone / 317 -> 324 standing order,
PROPOSED-ONLY until the C-ABI claim freezes it).
docs/U56-SIMPLIFIED-MODE-PARAMETERS.md (Qt 6 consumption:
menu/XUI trim — Build + Communicate dropped entirely,
Advanced/Develop/Admin remain; per-account file
`~/.config/linkpoint/<account>/viewer-mode`; restart-at-
startup default D-U56-L3; first-run onboarding; camera
tuning via the U-61 surface; vectors T1–T9; decisions
D-U56-L1–L4; gaps G-U56-L1–L6; live legs L1–L5);
tools/u56_viewer_mode_harness.cpp + stub extension + CMake
target.

## 2. What did NOT change

Login screen + start-location control + animesh + E-1 + U-59 +
E-3 + voice-gate + U-60 + eviction + camera + camera-floater +
light-fade + LOD-policy + LOD-UI + retry-teleport +
teleport-overlay + U-62 + E-3-remainder + U-64 + U-67 + U-68 +
U-69 + U-74 + U-79 + E-4 + E-5 + E-7 + spot-projector +
spot-shadows + material + HUD + diagnostics + i18n +
language-section + layout-theme + scope + script-dialogs +
streaming + filament + AO + photo-studio + omnifilter + U-51 +
U-52 + U-54 + U-55 + amblit + amblit wiring contracts
untouched. Base-seed untouched.

One real bug found and fixed IN-CYCLE (stub, not contract):
`lp_viewer_mode_parse_state(NULL)` first returned Extended
instead of the fresh default (Simplified). The base
distinguishes `loadViewerMode(null)` → `ViewerModeState.fresh()`
from `parse(text)` with no `mode` line → Extended; the stub
conflated them. Fixed before landing: NULL text now returns
the fresh default directly, and the harness check "parse NULL
text is the fresh default" passes (the "parse empty text is
Extended" check still passes — the two cases stay distinct).

## 3. Verification performed

- New harness compiles clean (g++ -std=c++17 -Wall -Wextra,
  zero warnings) and runs, all 83 stub checks pass: constants
  3, parse 13 (fail-open incl. NULL/empty/unknown/case/trim),
  names 2, defaults bundle 12 (both modes' far / visibility /
  offset / scale + NULL/unknown guards), fresh default 4,
  serialize 8 (exact text both states + NULL/too-small
  guards), parse_state 19 (round-trips, comments/blank/
  unknown lines, unknown/empty/missing mode fail-open,
  missing/unparseable first_run fail-safe, spaced keys,
  no-'=' lines, inline-comment trap faithful to the base,
  NULL fresh vs empty Extended), far flips 64/128/64,
  first-run clear-on-login model 3, first_login vs first-run
  separation 2, session verbs 15 (every call fails honestly
  vs the stub; getters echo the fresh-install defaults, never
  caller values). Exit 0, zero [FAIL] markers.
- ALL 50 harnesses re-run after the stub extension (one stub
  object per harness, /tmp binaries removed after): TOTAL
  4166 [ok] = 4083 cycle-60 baseline + 83 new (every prior
  harness matches its baseline count exactly; login + animesh
  ran rc 0, base_not_linked, no [ok] format; zero [FAIL]
  markers; zero compile warnings on any harness). Per-harness
  counts: accessibility 163, account_creation 114, amblit 42,
  amblit_wiring 47, ao 134, camera_floater 36, camera 73,
  diagnostics 110, director 236, e1_light 13, e3_light 14,
  e3_remainder 55, e4_water_fog 60, e6_ambient 21, eviction 28,
  filament 33, glow 118, hud 76, i18n 99, language_section 87,
  layout_theme 493, light_fade 29, lod_ui 54, macro 22,
  material_editor 123, material 65, mesh_lod 47,
  motion_interpolation 50, omnifilter 214, photo_studio 129,
  scope 13, script_dialogs 85, spot_projector 98,
  spot_shadow 53, streaming 78, sun_shadow 120, teleport 32,
  teleport_ui 63, u51_area_search 84, u54_chat_history 92,
  u55_game_control 235, u56_viewer_mode 83 (new),
  u60_text_mode 29, u62_voice_moderation 105,
  u67_recording_consent 44, u79_minimap 75, voice_gate 14,
  water_glint 78.
- Local OpenSim answers on 127.0.0.1:9000 (HTTP 404 = grid
  listening; grid was UP at cycle start, no restore needed);
  nothing downloaded, /tmp harness binaries removed.

## 4. Live legs (not claimed)

- L1 Fresh install Simplified, first-run cleared on login,
  far 64 m (production login as Linkpoint Tester vs the local
  OpenSim).
- L2 Mode flips re-send AgentUpdate with the new far from the
  live circuit (64 / 128 / 64).
- L3 Corrupt-file behaviour against the real per-account file
  in `~/.config/linkpoint/`.
- L4 `first_login` surfaces as -1 on OpenSim; the parse half
  rests on the base's LoginTest unit test, not on a live grid
  that sends it.
- L5 Menu-tree selection at startup + camera tuning
  application, on a Qt 6 machine (no Qt 6 on this VM).
All five wait on the `.so` + a live session (+ Qt 6 for L5).

## 5. Not verified (pending, labelled in code and docs)

- Qt 6 build (no Qt 6 on VM).
- Base `.so` link (no C ABI export yet — the header remains
  a documented target contract; this section adds +7 counted
  session verbs — the freeze moves 307 -> 314 standalone /
  317 -> 324 standing order, PROPOSED-ONLY until the C-ABI
  claim freezes it; the pure helpers compute for real).
- Live U-56 legs (see §4) wait on the `.so` + a live session
  + the Filament 3D view; the Qt 6 menu trim + Settings mode
  control + first-run panel are specified, not built.
- animesh_harness.cpp still has NO CMake target (pre-existing
  since cycle 2, not fixed here).
- Disk: 52 GB free at cycle start and close — BELOW the 55 GB
  floor. Nothing was downloaded this cycle; source-only work,
  /tmp harness binaries removed.
- Base-seed untouched.

# Verification record — Linkpoint Linux, mirror cycle 62 (Dec 2, 2026)

## 1. What landed

U-57 Render-others-as / avatar-complexity management (design §14),
CORE LANDED in linkpoint-base remote main `484ee96d` (Nov 30, 2026;
claim `4e4d1e9d`, record `68a2c8fe`), verified this cycle as an
ancestor of remote base main `f251ca87` (compare API: ahead 54,
behind 0). First U-57 mirror — never mirrored before. Base surface
pinned field-for-field against remote `f251ca87` via GitHub API +
raw reads — NOT from the stale local base-seed clone:
`core/render/RenderMode.kt` (521 lines — RenderComplexityMode 0/1/2,
VisualMuteSettings 0/1/2, the FIVE Catznip RenderOthersModes,
RenderDecision, JellyReason, RenderSettings + official defaults,
isTooComplex / isTooSlow / isVisuallyMuted / computeTooSlow /
shouldImpostor / updateImpostorRendering / decideRender /
jellyColor / computeUpdatePeriod, RenderExceptions
(`linkpoint-render-exceptions v1`), shouldNotifyRegion),
`core/render/AvatarComplexity.kt` (454 lines — BODY_PART_COST 200,
DEFAULT_MAX_ATTACHMENT_COMPLEXITY 1.0e6, animated-object 15.0 /
1.5 per ktri, LlMesh.costData, radiusWeightedTris,
estTrisForStreamingCost, textureCost, volumeRenderCost,
attachmentCost, bodyPartsCost, avatarComplexity),
`core/render/AvatarComplexityGatherer.kt` (233 lines),
`core/render/AvatarRenderInfo.kt` (208 lines — GET 15 s, POST
60 + 2/av, timeouts 15 s / 30 s), `core/net/Caps.kt` (WANTED +=
"AvatarRenderInfo", 27 names), `core/scene/TextureEntry.kt`
(bump / shiny / hasMedia / texGen retained),
`core/scene/ObjectDecoder.kt` + `Objects.kt` (0x20 light extra
param -> SimObject.hasLight), `ViewerSession.kt` (renderSettings
/ renderExceptions / avatarComplexity / renderInfoRegion flows,
setRenderSettings / setAvatarRenderSetting /
clearAvatarRenderSetting / loadRenderExceptions /
renderExceptionsText / setAvatarRenderTime / complexityFor /
controlAvatarComplexityFor / reportedComplexityFor /
recomputeAvatarComplexity / renderDecisionFor /
renderInfoEntries; recompute on appearance/attachment change).
Design truth: `~/workspace/linkpoint-u57/DESIGN.md` (gaps
F57.1–F57.10, decisions D57.1–D57.10) + NEW-VERSION-DESIGN.md
§14 U-57 (:3026–3104) — targeted 68/68; suite 1111, 28
known-flake failures (zero U-57); konanc linux_x64 clean;
JVM live leg LIVE-LEG-OK (13 caps, no AvatarRenderInfo, zero
render-info requests in 20 s).

Landed in this repo: the U-57 C ABI contract in
include/linkpoint_base.h (new "Render-others-as / avatar
complexity (U-57)" section, +708 lines): constants (official
defaults + ARC constants + loop timings + the three special
texture ids); LpRenderComplexityMode, LpVisualMuteSetting,
LpRenderOthersMode (ALL FIVE, in the base's order),
LpRenderDecision, LpJellyReason, LpRenderInfoPostResult;
LpRenderSettings (all 19 fields, official defaults),
LpRenderDecisionInputs, LpRenderInfoRegionReport,
LpRenderInfoEntry, LpRenderExceptionEntry; nineteen pure
helpers (settings defaults, isTooComplex / isTooSlow /
isVisuallyMuted / computeTooSlow / shouldImpostor /
updateImpostorRendering / decide / jellyColor /
computeUpdatePeriod / shouldNotifyRegion, exceptions
parse / serialize / settingFor, textureCost, bodyPartsCost,
avatarComplexity, meshCostTris / radiusWeightedTris /
estTrisStreaming — NOT counted names); fifteen counted
session verbs — get_settings, set_settings,
set_avatar_setting, clear_avatar_setting, load_exceptions,
exceptions_text, set_avatar_render_time,
recompute_avatar_complexity, decision_for,
reported_complexity_for, info_region_report,
info_entries_count, info_entry_at, info_loop_running,
draw_distance_meters (the freeze moves 314 -> 329
standalone / 324 -> 339 standing order, PROPOSED-ONLY
until the C-ABI claim freezes it).
docs/U57-RENDER-OTHERS-PARAMETERS.md (Qt 6 consumption:
Preferences render-mode controls, complexity slider,
exceptions editor, friends-only toggle, warning-bar line,
visibility rank; XDG-persisted per-account file; jelly /
imposter / silhouette draw decisions specified, not built);
tools/u57_render_harness.cpp + stub extension + CMake target.

## 2. What did NOT change

Login screen + start-location control + animesh + E-1 + U-59 +
E-3 + voice-gate + U-60 + eviction + camera + camera-floater +
light-fade + LOD-policy + LOD-UI + retry-teleport +
teleport-overlay + U-62 + E-3-remainder + U-64 + U-67 + U-68 +
U-69 + U-74 + U-79 + E-4 + E-5 + E-7 + spot-projector +
spot-shadows + material + HUD + diagnostics + i18n +
language-section + layout-theme + scope + script-dialogs +
streaming + filament + AO + photo-studio + omnifilter + U-51 +
U-52 + U-54 + U-55 + U-56 + amblit + amblit wiring contracts
untouched. Base-seed untouched. No WORK-QUEUE claim — U-57 is
already in base remote main.

Built on the cycle-2 animesh cost line, not duplicated:
`lp_animesh_complexity_for` IS `ViewerSession.complexityFor`
and `lp_animesh_control_cost` IS
`ViewerSession.controlAvatarComplexityFor` — the U-57 section
reuses them and declares no second getter. The `dd`
draw-distance override is U-65's setter; the U-57 surface
only reads the effective value
(`lp_render_draw_distance_meters`), fulfilling the U-56
section's "the override lives on the U-57 surface" pointer.

One real bug found and fixed IN-CYCLE (harness, not contract):
the isTooComplex "unlimited cap" checks ran with
`complexity_mode` still set to ONLY_SHOW_FRIENDS from the
mode-2 check above them, so mode 2 answered before the cap
was reached and both checks failed. The stub was correct (the
viewer returns mode 2 first, verbatim); the harness now resets
the mode to LIMIT_BY_COMPLEXITY before the unlimited checks.
Also fixed in-cycle: two -Wstringop-truncation warnings from
`strncpy(..., 36)` of 36-char UUIDs — replaced with `memcpy`
+ explicit NUL.

## 3. Verification performed

- New harness compiles clean (g++ -std=c++17 -Wall -Wextra,
  zero warnings) and runs, all 180 stub checks pass: constants
  21, defaults bundle 20, isTooComplex 9, isTooSlow 7,
  isVisuallyMuted 7, computeTooSlow 7, shouldImpostor 5 +
  updateImpostorRendering 4, decideRender 17 (the five modes,
  D57.1 per-avatar-beats-mode, mute-list-beats-everything,
  D57.2 control-avatar exemptions, rank demotion), jellyColor
  10 (grey / white / the three colourised goldens 0x00 red
  x0.28, 0x80 cyan / sqrt(2) x0.28, 0x40 red-blue lerp),
  computeUpdatePeriod 8, shouldNotifyRegion 6, exceptions 11,
  textureCost 6, bodyPartsCost 4, avatarComplexity 3,
  MeshCostData 11 (LOD sizes -> estTris [76, 176, 376, 776],
  missing-LOD inheritance, radius-weighted goldens 81.298 /
  77.325 re-derived with Python, streaming-cost 776 / 208),
  session verbs 23 (every verb fails honestly; get_settings
  echoes the viewer defaults, exceptions_text echoes the
  header-only form, draw_distance_meters echoes the fresh
  Simplified far 64.0).
- ALL 51 harnesses re-run after the stub change, TOTAL 4346
  [ok] = 4166 cycle-61 baseline + 180 new (every prior harness
  matches its cycle-61 count exactly; zero [FAIL] markers —
  macro's 7 / teleport's 4 / teleport_ui's 9 "FAILED" strings
  are the expected enum/phase names on [ok] lines, verified by
  grep; login + animesh use a different output format, no [ok]
  markers, both ran rc 0 and reported base_not_linked honestly):
  accessibility 163, account_creation 114, amblit 42,
  amblit_wiring 47, ao 134, camera_floater 36, camera 73,
  diagnostics 110, director 236, e1_light 13, e3_light 14,
  e3_remainder 55, e4_water_fog 60, e6_ambient 21, eviction 28,
  filament 33, glow 118, hud 76, i18n 99, language_section 87,
  layout_theme 493, light_fade 29, lod_ui 54, macro 22,
  material_editor 123, material 65, mesh_lod 47,
  motion_interpolation 50, omnifilter 214, photo_studio 129,
  scope 13, script_dialogs 85, spot_projector 98,
  spot_shadow 53, streaming 78, sun_shadow 120, teleport 32,
  teleport_ui 63, u51_area_search 84, u54_chat_history 92,
  u55_game_control 235, u56_viewer_mode 83,
  u57_render 180 (new), u60_text_mode 29,
  u62_voice_moderation 105, u67_recording_consent 44,
  u79_minimap 75, voice_gate 14, water_glint 78.
- Local OpenSim answers on 127.0.0.1:9000 (HTTP 404 = grid
  listening; grid was UP at cycle start, no restore needed);
  nothing downloaded, /tmp harness binaries removed.

## 4. Live legs (not claimed)

- L1 Settings round-trip + corrupt-file behaviour against the
  real per-account file in `~/.config/linkpoint/`.
- L2 A crowded-region decision sweep: the five modes across
  FULL / IMPOSTER / SILHOUETTE / HIDDEN, with the warning-bar
  counts matching the decisions.
- L3 The ART feed driving the too-slow path (a slow avatar goes
  silhouette; recovers to full).
- L4 The exceptions file round-trip in the real XDG layout.
- L5 The AvatarRenderInfo loop against a real SL region (GET
  15 s, POST 60 + 2/av) — OpenSim cannot prove it (no cap
  string in its binaries).
- L6 The region notification pop-up with its 300 s delay.
All six wait on the `.so` + a live session (+ Qt 6 for the UI
legs, + a real SL region for L5).

## 5. Not verified (pending, labelled in code and docs)

- Qt 6 build (no Qt 6 on VM).
- Base `.so` link (no C ABI export yet — the header remains
  a documented target contract; this section adds +15 counted
  session verbs — the freeze moves 314 -> 329 standalone /
  324 -> 339 standing order, PROPOSED-ONLY until the C-ABI
  claim freezes it; the pure helpers compute for real).
- Live U-57 legs (see §4) wait on the `.so` + a live session
  + the Filament 3D view; the render-mode controls, complexity
  slider, exceptions editor, friends-only toggle, warning-bar
  line, jelly / imposter / silhouette draws, and visibility
  rank are specified, not built.
- animesh_harness.cpp still has NO CMake target (pre-existing
  since cycle 2, not fixed here).
- Disk: 52 GB free at cycle start and close — BELOW the 55 GB
  floor. Nothing was downloaded this cycle; source-only work,
  /tmp harness binaries removed.
- Base-seed untouched.

# Verification record — Linkpoint Linux, mirror cycle 67 (Dec 2, 2026)

## 1. What landed

Phase 5 ObjectMedia playback (design §6), CORE LANDED on
Linkpoint-Android remote main `5c7f4e60` (sessions 267/268/269,
COMPLETE ~07:40 CST Dec 2, 2026; local `36ff396`, tree
`62bbec66`). Playback lives in the Android trunk — new core
`scene/MediaPlayback.kt` (`ObjectMediaPlayback` pure resolver +
`MediaImplState` machine + `MediaFrame` / `MediaFrameEvent`;
`MediaPlaybackTest` 27/27), `SimObject.mediaEntries` parallel
to `mediaTextureIds`, `Caps.WANTED += ObjectMediaNavigate`,
`ViewerSession` impl registry + frame queue + play/pause/stop/
seek/navigate + `onMediaLocationChanged` + `postMediaNavigate` +
`startObjectMedia` on fetch + prune on batch + clear on
connect/region-switch, `GpuTextures` media registry (register on
first frame filled with background colour, dirty-rect `setImage`,
30 s prune, `get()` checks media first), `WorldRenderer` drains
frames per frame after `beginFrame`, `Prefs.mediaAutoPlayEnable`
+ `mediaTentativeAutoPlay` (both default true) wired in
`ViewerHost` — not in linkpoint-base commonMain, so NO base work
and NO WORK-QUEUE claim. Base-seed untouched. Base surface
pinned field-for-field against the landed commit (local
`~/workspace/linkpoint-android` @ `36ff396`):
MediaPlayback.kt (the whole resolver + machine + frame types),
ViewerSession.kt:255,304-417 (impl registry, frame queue,
controls, location change, navigate POST, start-on-fetch,
prune), GpuTextures.kt:45-59,66,80-140,171-172 (media registry),
WorldRenderer.kt:346 (per-frame drain), Prefs.kt:74-81 +
ViewerHost.kt:48-49 (both autoplay prefs default true),
Caps.kt:12 (WANTED 13 names, `ObjectMediaNavigate` last),
Objects.kt:99 + SceneStore.kt:54 (`mediaEntries`),
MediaPlaybackTest 27/27 (every vector reproduced in the
harness below).

- `include/linkpoint_base.h`: new "ObjectMedia playback
  (Phase 5, design §6)" section — constants (max texture 2048
  as a REJECTION bound, low-priority max 256, max inactive
  30000 ms, default texture 1024 flagged as the trunk's choice,
  max queued frames 256, PERM_NONE 0x0 / OWNER 0x1 / GROUP 0x2 /
  ANYONE 0x4 / ALL 0x7, navigate cap name
  `ObjectMediaNavigate`, both autoplay defaults 1);
  `LpMediaPlaybackState` (IDLE/LOADING/PLAYING/PAUSED/STOPPED),
  `LpMediaPlugin` (WEB/VIDEO/UNKNOWN), `LpMediaNavigateResult`
  (ALLOWED/BOUNCE_BACK/FAILED), `LpMediaImplState`,
  `LpMediaFrame`, `LpMediaFrameEvent`, `LpMediaTexture`,
  `LpMediaAutoplaySettings`; ten pure helpers (NOT counted
  names — next_power_of_two, is_valid_entry_size,
  resolve_texture_size, is_auto_playable, effective_url,
  should_navigate_on_entry, resolve_plugin, permits_interact,
  first_click_interact, frame_is_valid); seventeen counted
  session verbs — impl_for, play, pause, stop, seek, navigate,
  submit_frame, drain_frames, mark_texture_created,
  on_location_changed, post_navigate, start_on_fetch,
  register_frame, prune, get_texture, autoplay_get, autoplay_set
  (freeze 341 -> 358 standalone / 351 -> 368 standing order,
  PROPOSED-ONLY).
- `docs/MEDIA-PLAYBACK-PARAMETERS.md`: Qt 6 consumption
  (prune-then-drain per-frame loop, media-first material bind,
  playback controls, location-change bounce-back, autoplay
  settings in XDG config, first-click delivery, impl lifecycle,
  the decoder seam); decisions D-MP-L1–L7; gaps G-MP-L1–L5;
  live legs L1–L7.
- `tools/media_playback_harness.cpp` + stub extension + CMake
  target.

Deliberately NOT declared: NO video-decoder symbol (no
CEF/libvlc plugin exists yet — the resolver + registry +
controls are the seam a decoder plugs into); no LLSD-map parse
symbol (parseEntry / parseResponse stay base-internal); no
navigate-payload builder symbol (built base-internally by
`lp_media_post_navigate`); no texture-recreate-per-update
symbol (the trunk does not copy the viewer's Windows/Nvidia
quirk); no `alt_image_enable` fallback symbol (the face keeps
its diffuse texture until the first frame — nothing to call);
no Filament / renderer implementation symbol (the shell's
observable ends are `lp_media_register_frame` /
`lp_media_prune` / `lp_media_get_texture`); no plugin-idle /
priority-throttle symbol (per-frame drain is the shell's loop);
no failed-map retry back-off symbol (the trunk has none — a
failed navigate keeps the current entry); no first-click
setting symbol beyond the pure helper (the setting/relationship
verdict is shell-side); no interpreter. Traps pinned: 2048 is
a REJECTION bound, not a clamp (a 3000x3000 entry resolves to
a 2048 texture but the entry value stays rejected); the 1024
default texture size is the trunk's choice, not the viewer's
(the viewer's default was not pinned at `cf58687`); dirty-rect
V orientation is NOT pinned — passed through unchanged, never
flipped on a guess; image (glob) resolves UNKNOWN, not guessed;
`lp_media_post_navigate` / `lp_media_start_on_fetch` are
declared for direct drivers only — the normal paths post/start
from within `on_location_changed` / `apply` / `fetch`.

## 2. What did NOT change

Base-seed untouched. Login screen + start-location control +
animesh + E-1 + U-59 + E-3 + voice-gate + U-60 + eviction +
camera + camera-floater + light-fade + LOD-policy + LOD-UI +
retry-teleport + teleport-overlay + U-62 + E-3-remainder +
U-64 + U-67 + U-68 + U-69 + U-74 + U-79 + E-4 + E-5 + E-7 +
spot-projector + spot-shadows + material + HUD + diagnostics +
i18n + language-section + layout-theme + scope + script-dialogs
+ streaming + filament + AO + photo-studio + omnifilter + U-51
+ U-52 + U-54 + U-55 + U-56 + U-57 + amblit + amblit wiring +
ObjectMedia producer contracts untouched; all 52 prior
harnesses re-run after the stub extension, still
base_not_linked as expected, zero compile warnings.

## 3. Verification performed

- media_playback harness compiles clean (g++ -std=c++17
  -Wall -Wextra, zero warnings) + runs, all 102 stub checks
  pass (constants 13, nextPowerOfTwo 7, entry-size rejection 5,
  resolveTextureSize 9 incl. the 3000->2048 clamp and the
  1024x512->256x128 low-priority halve, three-way autoplay AND
  4, effectiveUrl 3, shouldNavigate 7, resolvePlugin 12 incl.
  upper-case content type + charset parameter, permitsInteract
  5, first-click 4, frame validity 8, seventeen session verbs
  failing honestly — impl_for zeroed, submit/register -1,
  on_location_changed FAILED with an empty bounce URL,
  autoplay_get echoing both defaults 1).
- ALL 53 harnesses re-run, TOTAL 4510 [ok] = 4408 cycle-66
  baseline + 102 new (every prior harness matches its baseline
  count exactly — object_media still 62, u57 still 180,
  director 236, diagnostics 110, i18n 99, language_section 87;
  login + animesh ran rc 0, base_not_linked, no [ok] format;
  zero [FAIL] markers; the stub compiled once to an object
  file and linked per harness, cycle-63 method; run log at
  goal `hidden_files/scratch-mpb67/run_all.log`).
- Local OpenSim answers on 127.0.0.1:9000 (HTTP 404 = grid
  listening; grid was UP at cycle start, no restore needed);
  nothing downloaded, /tmp harness binaries removed.

## 4. Live legs (not claimed)

- L1 Frame upload: a decoded frame lands in the Filament media
  texture (background-colour fill on first frame, dirty-rect
  uploads after, no per-update recreate).
- L2 Per-frame drain: prune-then-drain order, 256-frame bound
  with drop-oldest, `rgba` lifetime respected.
- L3 Controls: play / pause / stop / seek / navigate against
  the local OpenSim MoapModule, incl. pause-without-source
  remembering the state.
- L4 Navigate cap: `ObjectMediaNavigate` POST
  `{object_id, current_url, texture_index}` (no verb field),
  whitelist block → bounce-back to current, else home, else
  fail + unload.
- L5 Autoplay: the three-way AND, both settings default ON,
  settings round-trip through XDG config.
- L6 Prune: media textures idle past 30 s are dropped.
- L7 First click: focused vs unfocused delivery, flag +
  setting verdict.
All seven wait on the `.so` + a live session (+ Qt 6 for the
controls/floater legs, + the decoder for any real frame).

## 5. Not verified (pending, labelled in code and docs)

- Qt 6 build (no Qt 6 on VM).
- Base `.so` link (no C ABI export yet — the header remains
  a documented target contract; this section adds +17 counted
  session verbs — the freeze moves 341 -> 358 standalone /
  351 -> 368 standing order, PROPOSED-ONLY until the C-ABI
  claim freezes it; the pure helpers compute for real).
- No video decoding yet (frames arrive via the queue; the
  CEF/libvlc plugin is not in the trunk); on-screen look
  unverified; live OpenSim proof unattempted; failed-map retry
  has no back-off; dirty-rect V orientation unpinned.
- Live playback legs (see §4) wait on the `.so` + a live
  session + a decoder + the Filament 3D view; the per-frame
  loop, media-first bind, controls, and autoplay settings are
  specified, not built.
- animesh_harness.cpp still has NO CMake target (pre-existing
  since cycle 2, not fixed here).
- Disk: 52 GB free at cycle start and close — BELOW the 55 GB
  floor. Nothing was downloaded this cycle; source-only work,
  /tmp harness binaries removed.
- Base-seed untouched.

# Verification record — Linkpoint Linux, mirror cycle 63 (Dec 2, 2026)

## 1. What landed

Phase 5 ObjectMedia producer (design §6), CORE LANDED on
Linkpoint-Android remote main `c36b5ac6` (sessions 265/266,
COMPLETE ~05:20 CST Dec 2, 2026; local `a7c818b`, tree
`373eb9e0`). The producer lives in the Android trunk — core
`scene/ObjectMedia.kt` + `SimObject.mediaVersion` +
`Caps.WANTED += ObjectMedia` + `SceneStore.applyObjectMedia` +
`ViewerSession.fetchObjectMedia` / `checkObjectMedia` — not in
linkpoint-base commonMain, so NO base work and NO WORK-QUEUE
claim. Base surface pinned field-for-field against the landed
commit (local `~/workspace/linkpoint-android` @ `a7c818b`):
ObjectMedia.kt (parseMediaVersion / isNewerVersion /
parseEntry / parseResponse / mediaTextureIdsFor /
requestPayload), Objects.kt:99 + ObjectDecoder.kt:88,149-150,180
(full + compressed MediaURL capture, 0x200 flag, empty ->
null), Caps.kt:12, SceneStore.kt:52,90 (applyObjectMedia +
pending cache), ViewerSession.kt:54,57,203-247 (check/fetch,
cap 8/batch, 30 s failure cooldown, cleared on region change),
ObjectMediaTest 13/13.

- Landed: ObjectMedia C ABI contract in
  `include/linkpoint_base.h` (new "Per-face media / ObjectMedia
  (Phase 5, design §6)" section, +~330 lines): constants
  `LP_MEDIA_VERSION_PREFIX "x-mv:"` / `LP_MEDIA_CAP_NAME
  "ObjectMedia"` / `LP_MEDIA_NULL_UUID` / controls STANDARD 0 /
  MINI 1 / `LP_MEDIA_MAX_FETCHES_PER_SYNC 8` /
  `LP_MEDIA_FETCH_COOLDOWN_MS 30000`; `LpMediaVersion`,
  `LpMediaEntry` (no whitelist array — read through indexed
  getters, so no truncation cap is baked in); four pure helpers
  (parse_version, is_newer_version, is_null_id,
  next_texture_ids — NOT counted names); twelve counted session
  verbs — apply, version_for, texture_ids_for, faces_count,
  entry_at, whitelist_count, whitelist_at, last_fetched,
  has_pending, check, fetch, clear_on_region_change (freeze
  329 -> 341 standalone / 339 -> 351 standing order,
  PROPOSED-ONLY); `docs/OBJECT-MEDIA-PARAMETERS.md` (Qt 6
  consumption: inspector face list, URL display, whitelist
  view, per-face media texture wiring into the Filament
  material bind — base colour + emissive only; session-only
  state, no XDG file; decisions D-OM-L1–L5; gaps G-OM-L1–L5;
  live legs L1–L5); `tools/object_media_harness.cpp` + stub
  extension + CMake target; this record.
- Deliberately NOT declared: no playback symbol (video frame
  updates into the media texture are session 267's in-flight
  Android chunk — do NOT mirror it), no LLSD-map parse symbol
  (parseEntry / parseResponse take LLSD maps; the map parse
  stays base-internal), no request-payload builder symbol (the
  `{object_id, media_version}` POST body is built
  base-internally by lp_media_fetch), no media-texture draw /
  Filament symbol (the renderer owns the texture; the shell's
  observable end is the per-face id list), no whitelist-store
  symbol (the whitelist is read-only data on the entry), no
  ObjectMedia UDP symbol (none exists — the spec fact pinned
  cf58687). Traps pinned: the `x-mv:` version string is the
  ONLY fetch trigger (the simulator never pushes media data);
  an equal version is a re-delivery, not an update; a pending
  cap response applies on Full arrival ONLY when its version
  matches; the media texture id is viewer-generated, never
  server-supplied, and stable across re-fetches; there is no
  MediaType field on LLMediaEntry.
- One real warning found and fixed IN-CYCLE (stub + harness):
  `strncpy` of the 36-char nil UUID tripped
  `-Wstringop-truncation` in both files — switched to `memcpy`
  with the explicit NUL at [36]; zero warnings after.
- Base-seed untouched. Login screen + start-location control +
  animesh + E-1 + U-59 + E-3 + voice-gate + U-60 + eviction +
  camera + camera-floater + light-fade + LOD-policy + LOD-UI +
  retry-teleport + teleport-overlay + U-62 + E-3-remainder +
  U-64 + U-67 + U-68 + U-69 + U-74 + U-79 + E-4 + E-5 + E-7 +
  spot-projector + spot-shadows + material + HUD + diagnostics
  + i18n + language-section + layout-theme + scope +
  script-dialogs + streaming + filament + AO + photo-studio +
  omnifilter + U-51 + U-52 + U-54 + U-55 + U-56 + U-57 + amblit
  + amblit wiring contracts untouched; all 51 prior harnesses
  re-run after the stub extension, still base_not_linked as
  expected, zero compile warnings.

## 2. What did NOT change

No other contract, doc, or harness changed. No playback work
was started. No base-seed file was touched. No downloads.

## 3. Verification performed

- object_media harness compiles clean (g++ -std=c++17 -Wall
  -Wextra, zero warnings) + runs, all 62 stub checks pass
  (parse reject set 15 incl. the bare-URL / no-slash /
  non-numeric / malformed-uuid / empty-version / wrong-prefix /
  trailing-junk cases and the negative-version Kotlin
  fidelity; strictly-newer rule 7 incl. equal-is-redelivery;
  null-id 4; the mediaTextureIdsFor keep-or-replace rule 12
  incl. re-fetch stability, face gain/loss, previous-null
  replacement, zero-face no-op, bad-arg rejects; constants 7;
  the twelve session verbs failing honestly with fresh-default
  echoes); the stub's pure helpers compute for real.
- ALL 52 harnesses re-run after the stub change, TOTAL 4408
  [ok] = 4346 cycle-62 baseline + 62 new (every prior harness
  matches its baseline count exactly — u57 still 180, login +
  animesh ran rc 0, base_not_linked, no [ok] format; zero
  `[FAIL]` markers). Note: an intermediate script counted 3
  "FAILS" by grepping the bare substring `FAIL` — all three
  were the word `FAILED` inside passing `[ok]` check text
  (macro/teleport outcome names); a second pass counting only
  the bracketed `  [FAIL] ` form returns 0 across all 52
  binaries. The rerun compiled the stub once to an object
  file and linked it per harness (same flags, same sources)
  after the first full-recompile pass stalled under VM load
  (load average ~8.6, other mirror legs running); the first
  pass was killed cleanly by PID before the switch.
- local OpenSim answers on 127.0.0.1:9000 (HTTP 404 = grid
  listening; grid was UP at cycle start, no restore needed);
  nothing downloaded, /tmp harness binaries removed.

## 4. Live legs (not claimed)

- L1 ObjectMedia cap fetch against the local OpenSim
  MoapModule (an object with a media URL returns per-face
  entries; the `x-mv:` version is the trigger).
- L2 Pending cache: a cap response arriving before the object
  applies on Full arrival when the version matches, and is
  dropped on a newer (or absent) version.
- L3 Re-fetch stability: per-face media texture ids do not
  churn; a face gaining media gets a fresh id, a face losing
  media drops to null.
- L4 Fetch discipline: at most 8 fetches per batch; a failed
  fetch cools down for 30 s; region change clears all fetch
  state.
- L5 Filament bind: the media texture replaces base colour and
  emissive only, on the faces that have media.
All five wait on the `.so` + a live session (+ Qt 6 for the
inspector/bind legs, + the session-267 playback mirror for any
player work).

## 5. Not verified (pending, labelled in code and docs)

- Qt 6 build (no Qt 6 on VM).
- Base `.so` link (no C ABI export yet — the header remains
  a documented target contract; this section adds +12 counted
  session verbs — the freeze moves 329 -> 341 standalone /
  339 -> 351 standing order, PROPOSED-ONLY until the C-ABI
  claim freezes it; the pure helpers compute for real).
- Live ObjectMedia legs (see §4) wait on the `.so` + a live
  session + the Filament 3D view; the inspector face list, URL
  display, whitelist view, and per-face media texture wiring
  are specified, not built.
- animesh_harness.cpp still has NO CMake target (pre-existing
  since cycle 2, not fixed here).
- Disk: 52 GB free at cycle start and close — BELOW the 55 GB
  floor. Nothing was downloaded this cycle; source-only work,
  /tmp harness binaries removed.
- Base-seed untouched.

---

# Verification record — Linkpoint Linux, mirror cycle 68 (Dec 2, 2026)

## 1. What landed

ObjectMedia perms coherence (design §6, Phase 5 producer ->
playback contract check), against the cycle-63 producer +
cycle-67 playback contract and the landed Android trunk
(local `~/workspace/linkpoint-android` @ `36ff396`, remote
main `5c7f4e60`; producer @ `a7c818b`, remote `c36b5ac6`).
No base work — base has no ObjectMedia producer at
`f251ca87` and no exported C ABI; base-seed untouched, no
WORK-QUEUE claim.

FINDING (F67.14-class divergence, fixed this cycle): the
trunk's `MediaEntry` defaults `permsInteract` /
`permsControl` to `PERM_ALL` (0x7) — the viewer's
`LLMediaEntry` ctor sets `mPermsInteract`/`mPermsControl`
to `PERM_ALL`, and `ObjectMedia.parseEntry` reads missing
keys with `intOr(..., PERM_ALL)`. The Linux contract
stated the missing-key defaults as a blanket "empty
strings, false, 0" in the `LpMediaEntry` comment and in
`docs/OBJECT-MEDIA-PARAMETERS.md`, and the stub's
`lp_media_entry_at` zero-filled the whole entry — perms
came back 0 (`PERM_NONE`) on the entry path, wrongly
locking everyone out of a fresh entry.

- `include/linkpoint_base.h`: `LpMediaEntry` comment now
  carves perms out to `LP_MEDIA_PERM_ALL`, citing the
  viewer ctor + trunk `intOr(..., PERM_ALL)`.
- `tools/linkpoint_base_stub.cpp`: `lp_media_entry_at`
  still returns `LP_NOT_LINKED`, but now echoes the
  trunk's fresh-entry default — `perms_interact` /
  `perms_control` = `LP_MEDIA_PERM_ALL` — after the
  memset, like `lp_media_autoplay_get` echoes both
  autoplay defaults (1).
- `docs/OBJECT-MEDIA-PARAMETERS.md`: same carve-out.
- `tools/object_media_harness.cpp`: two new vectors —
  the five PERM bits pinned in the producer harness, and
  the entry_at regression vector (entry zeroed except
  perms = `PERM_ALL`, not `PERM_NONE`).

## 2. What was verified and coheres (no change needed)

Pinned field-for-field against trunk `36ff396`
(`ObjectMedia.kt` + `MediaPlayback.kt`):

- Perms: `PERM_NONE 0x0 / OWNER 0x1 / GROUP 0x2 / ANYONE
  0x4 / ALL 0x7`; `MediaEntry.permsInteract` /
  `permsControl` default `PERM_ALL`; parse uses
  `intOr(map["perms_interact"], PERM_ALL)` /
  `intOr(map["perms_control"], PERM_ALL)`; all other
  fields default `""` / `false` / `0`.
- Autoplay three-way AND: `entry.autoPlay &&
  parcelMediaAutoPlayEnabled && tentativeAutoPlay`
  (`MediaPlayback.kt:130`); the stub's
  `lp_media_playback_is_auto_playable` is the same AND;
  both autoplay defaults are 1 (stub echoes them).
- Navigate payload exactly `{object_id, current_url,
  texture_index}` — no verb field
  (`llmediadataclient.cpp:1049`); navigation allowed =
  whitelist + `permitsInteract` (`MediaPlayback.kt:209`);
  blocked -> bounce-back to current URL, else home URL,
  else fail + unload.
- Frame queue bounded at 256, drop-oldest, `LOADING` /
  `PLAYING` only; media-first texture lookup
  (`GpuTextures.get`); max texture 2048 as a REJECTION
  bound, not a clamp; dirty-rect V orientation NOT pinned
  — passed through unchanged.
- Deliberately NOT declared (unchanged): NO
  video-decoder symbol (no CEF/libvlc plugin exists yet);
  no LLSD parse / payload-builder / per-update
  texture-recreate / `alt_image_enable` fallback /
  Filament / idle-throttle / retry back-off symbols.
- Counts: 10 pure helpers + 17 counted session verbs
  in the playback section (freeze 341 -> 358 standalone /
  351 -> 368 standing order, PROPOSED-ONLY); 12 counted
  session verbs in the producer section (freeze 329 ->
  341 / 339 -> 351, PROPOSED-ONLY).

## 3. Harness results

All 53 harnesses re-run after the stub change (stub
compiled once, linked per harness — the cycle-63 method):
compiled clean (`g++ -std=c++17 -Wall -Wextra`, zero
warnings), all ran rc 0, zero bracketed `[FAIL]`
markers. `TOTAL 4512 [ok]` = 4510 cycle-67 baseline + 2
new vectors (`object_media` 62 -> 64; `media_playback`
still 102; `u57` still 180, `director` 236,
`diagnostics` 110, `i18n` 99, `language_section` 87;
`login` + `animesh` ran rc 0, `base_not_linked`, in
their different format). Every call fails honestly vs
the stub (`base_not_linked`). Run log:
goal `hidden_files/scratch-mpb68/run_all.log`.
`/tmp` harness binaries removed.

## 4. Live legs (not attempted — wait on the .so)

- No live leg: no `.so`, no Qt build, no decoder;
  OpenSim has no ObjectMedia cap; live legs L1–L7 wait
  on the `.so` + a live session + a decoder. Local
  OpenSim answers on `127.0.0.1:9000` (HTTP 404 = grid
  listening; grid was UP at cycle start, no restore
  needed).

## 5. Not verified (pending, labelled in code and docs)

- Qt 6 build (no Qt 6 on VM).
- Base `.so` link (no C ABI export yet — the header
  remains a documented target contract).
- Live ObjectMedia legs L1–L7 wait on the `.so` + a
  live session + a decoder (+ Qt 6 for the
  controls/floater legs).
- animesh_harness.cpp still has NO CMake target
  (pre-existing since cycle 2, not fixed here).
- Disk: 52 GB free at cycle start and close — BELOW the
  55 GB floor. Nothing was downloaded this cycle;
  source-only work, /tmp harness binaries removed.
- Base-seed untouched.

# Verification record — Linkpoint Linux, mirror cycle 69 (Dec 2, 2026)

Mirror cycle 69: Phase 5 voice signaling (U-10) + moderation/processing
session half (U-62), landed on Linkpoint-Android remote main af0f1b4a
(sessions 270/271, COMPLETE ~09:02 CST). Base surface pinned
field-for-field against base-seed HEAD 9ab9dd4 (read-only reference;
remote base main f251ca87 — the 13 voice/doc/test blob SHAs verified
identical in session 271) and the Android trunk local b17335c
(read-only reference; its working tree is dirty with later WIP —
SunShadow.kt + VoiceEngine.kt modified, VoiceApmConfig untracked —
so the pinned files were read from the commit, not the tree).

## 1. Voice-signaling harness (C++ / C ABI call shape) — VERIFIED

Command (from the repo root):

```
g++ -std=c++17 -Wall -Wextra -Iinclude tools/voice_signaling_harness.cpp \
    tools/linkpoint_base_stub.cpp -o /tmp/voice_signaling_harness
/tmp/voice_signaling_harness
```

Compiles clean (`g++ -std=c++17 -Wall -Wextra`, zero warnings),
exit 0, all 132 stub checks pass:

- Constants 16: cap names, `SL_OPUS_FMTP` verbatim, SlData
  constants (50.0 / 100 ms / 0.005 / 0.18 / 0.3 / 200 / 220),
  trickle 150 ms, moderation cap name (cycle 18).
- STUN defaults 11: agni 3 (`stun1/2/3.agni.secondlife.io:3478`),
  aditi 2, null/blank 0, case/whitespace-insensitive, out-of-range
  and tiny-buffer `LP_INVALID_ARGUMENT`.
- Parcel veto 7: webrtc+channel allows, empty type+channel allows
  (Pailistia), vivox/p2p+channel refuse, any type without a channel
  refuses, NULL type is -1.
- SDP munging 14: the two Android `VoiceSignalingTest` offers —
  rtpmap rewritten to `opus/48000/2`, fmtp rewritten/added to
  `SL_OPUS_FMTP`, no `opus/48000/1` left, the SLData SCTP m-line and
  telephone-event untouched; NULL/tiny-buffer `LP_INVALID_ARGUMENT`.
- SLData frames 17: join true/false, leave, ping, mute, gain x200
  (100) / x220 (110), `GlobalPos.fromLocal` (25601050, 25627625,
  3000), headings (0,0,0,100) / (50,0,0,50), the exact spatial-frame
  wire shape; NULL/NaN/tiny-buffer `LP_INVALID_ARGUMENT`.
- Level curve 10: `computeLevel(40, VAD)` 0.38, 0/0.18/clamp-1.0,
  NaN → 0; `isSpeaking` at the 0.3 boundary.
- Inbound parse 14: join/level/leave/m+ug vectors from the Android
  test, silence not speaking, garbage/unknown/non-canonical/
  uppercase-UUID keys → 0 events, empty object → 0, capacity too
  small and NULL text `LP_INVALID_ARGUMENT`.
- Stateful 43: every signaling/session call (fetch features,
  parcel info, provision, trickle batch + sentinel, logout, state,
  failure, join local/multiagent, leave, primary, mic, peer mute/
  volume, spatial, refresh/parcel voice, spatial-channel, region
  entered, disconnected, local agent id, grid key) returns
  `LP_NOT_LINKED` vs the stub with viewer defaults echoed (empty
  type, zeroed parcel info, empty provision answer, IDLE state,
  empty failure, spatial 0); `lp_voice_engine_installed` is the
  one exception — `LP_OK` with 0 (no engine exists here; U-32 is
  a later chunk). Argument validation runs first, even against
  the stub (unknown channel type, parcel id -2, NULL ids, NaN
  volume, empty trickle batch → `LP_INVALID_ARGUMENT`).

## 2. Prior surfaces untouched

`git diff` on the header + stub touches only the new U-10 section
(the U-62 section from cycle 18 is untouched — the moderation
predicates, the four `lp_moderate_*` verbs, the processing-settings
model and the trust rank are NOT re-declared here; the signaling-level
`moderate()` POST is consumed through the cycle-18 verbs).

## 3. Harness results

All 55 harnesses re-run after the stub change (stub compiled once,
linked per harness — the cycle-68 method): compiled clean
(`g++ -std=c++17 -Wall -Wextra`, zero warnings), all ran rc 0, zero
bracketed `[FAIL]` markers. `TOTAL 4644 [ok]` = 4512 cycle-68
baseline + 132 new (`voice_signaling` 132; every prior harness
unchanged: `u62_voice_moderation` 105, `voice_gate` 14, `macro` 22,
`teleport` 32, `teleport_ui` 63, `media_playback` 102, `layout_theme`
493, `u55_game_control` 235, `director` 236, `omnifilter` 214,
`u57_render` 180; `login` + `animesh` ran rc 0, `base_not_linked`,
in their different format). The 7 macro / 4 teleport / 9
teleport_ui / 2 media_playback `FAIL` strings are the expected
enum/phase names (`MacroOutcome.FAILED`, the `FAILED` phase,
`LP_MEDIA_NAV_FAILED`) on `[ok]` lines, verified by grep — not
failed checks. Every call fails honestly vs the stub
(`base_not_linked`). `/tmp` harness binaries removed.

## 4. Live legs (not attempted — wait on the .so + U-32 engine)

- No live leg: no `.so`, no Qt build, no engine; the mandatory
  join order (O1–O5), the caps legs (S1–S8) and the controller
  legs (C1–C6) wait on the `.so` + a live session + the U-32
  engine. Local OpenSim answers on `127.0.0.1:9000` (HTTP 404 =
  grid listening; grid was UP at cycle start, no restore needed).

## 5. Not verified (pending, labelled in code and docs)

- Qt 6 build (no Qt 6 on VM).
- Base `.so` link (no C ABI export yet — the header remains a
  documented target contract).
- Live voice-signaling legs L1–L4 wait on the `.so` + a live
  session + the U-32 engine (joins fail cleanly with "No voice
  engine installed" until then).
- Participants list waits on W12b (`lp_voice_participants_json`);
  the speaker controls are specified, not wired to a list.
- `ParcelFlags` decode still absent in the trunk
  (`ParcelView.fromFlags` follow-up).
- animesh_harness.cpp still has NO CMake target (pre-existing
  since cycle 2, not fixed here).
- Disk: 52 GB free at cycle start and close — BELOW the 55 GB
  floor. Nothing was downloaded this cycle; source-only work,
  /tmp harness binaries removed.
- Base-seed untouched (read-only reference only).

# Verification record — Linkpoint Linux, mirror cycle 70 (Dec 2, 2026)

Mirror cycle 70: U-32 voice media engine (design §6 / §14), landed
on Linkpoint-Android remote main aee881cb (sessions 272/273,
COMPLETE ~10:45 CST; local c01934f, tree a2f0e987). Base surface
pinned field-for-field against the Android trunk local c01934f
(read-only reference): VoiceApmConfig.kt (the pure resolver),
VoiceApmConfigTest.kt (8/8 — every vector transcribed into the
harness), VoiceEngine.kt (the boundary contract: Unified Plan +
max-bundle + REQUIRE RTCP mux, SLData before createOffer, mic
track before offer, applyVoiceProcessing default no-op). The base
has NO APM plan / no engine half and NO exported C ABI yet — no
@CName exports, no generated header, no .so — so the header
remains a documented target contract the base-side export must
satisfy. Base-seed untouched (Windows-loop Session 2 flag blocks
base-seed ops). NO WORK-QUEUE claim.

## 1. U-32 voice engine harness (C++ / C ABI call shape) — VERIFIED

Command (from the repo root):

```
g++ -std=c++17 -Wall -Wextra -Iinclude tools/u32_voice_engine_harness.cpp \
    tools/linkpoint_base_stub.cpp -o /tmp/u32_voice_engine_harness
/tmp/u32_voice_engine_harness
```

Compiles clean (`g++ -std=c++17 -Wall -Wextra`, zero warnings),
exit 0, all 83 stub checks pass:

- T1 defaults (14: viewer initial Config — echo on, AGC2 on, NS
  enabled VERY_HIGH, all nine invariants), T2 echo-off (5), T3
  AGC-off (5, AGC1 stays off), T4 NS NONE (5, disabled + no
  level), T5 NS 1..4 native mapping (8), T6 all-off invariants
  (14), T7 out-of-range coerce 99 → VERY_HIGH / −3 → NONE (6),
  T8 file round-trip serialize → parse → plan (7: echo off, AGC2
  on, NS HIGH), constants C1–C4 (48000 Hz, 2 channels, mic stop
  delay 40 ms, APM NS levels identical to U-62 NS levels), D1–D7
  `lp_voice_apm_defaults` (viewer initial Config), V1–V3 NULL
  validation (`LP_INVALID_ARGUMENT`), B1–B5 boundary pins
  (requires_max_bundle == 1, hardware_processing_off == 1,
  `lp_voice_engine_installed` LP_OK + 0, `lp_voice_processing_apply`
  LP_NOT_LINKED, `lp_voice_join_local` LP_NOT_LINKED — "No voice
  engine installed").
- The stub computes the pure resolver for real; every engine call
  fails honestly. The SunShadowOptions FloatArray equals() KDoc
  note in the trunk commit is trunk-only, NOT a mirror item — no
  symbol, no change here.

## 2. Prior surfaces untouched

Login screen + start-location control + animesh + E-1 + U-59 +
E-3 + voice-gate + U-60 + eviction + camera + camera-floater +
light-fade + LOD-policy + LOD-UI + retry-teleport +
teleport-overlay + U-62 + E-3-remainder + U-64 + U-67 + U-68 +
U-69 + U-74 + U-79 + E-4 + E-5 + E-7 + spot-projector +
spot-shadows + material + HUD + diagnostics + i18n +
language-section + layout-theme + scope + script-dialogs +
streaming + filament + AO + photo-studio + omnifilter + U-51 +
U-52 + U-54 + U-55 + U-56 + U-57 + amblit + amblit wiring +
ObjectMedia + media-playback + voice-signaling contracts
untouched; all 55 prior harnesses re-run after the stub
extension, still base_not_linked as expected, zero compile
warnings (full re-run TOTAL in §3).

## 3. Harness results

All 56 harnesses re-run after the stub change (stub compiled
once, linked per harness — cycle-63 method); TOTAL [ok] = 4727
(4644 cycle-69 baseline + 83 new). Every prior harness matches
its baseline count exactly; zero [FAIL] markers (macro 7 /
teleport 4 / teleport_ui 9 / media_playback 2 "FAIL" strings are
the expected enum/phase names on `[ok]` lines, verified by grep —
not failed checks). Login + animesh ran rc 0, base_not_linked, no
[ok] format. `/tmp` harness binaries removed.

## 4. Live legs (not attempted — wait on the .so + U-32 engine)

- No live leg: no `.so`, no Qt build, no engine; the resolver
  live leg (L1), engine install (L2), apply live (L3), live join
  with mic loopback (L4, Joe-gated to a region that answers
  `VoiceServerType`), and bundling live (L5) wait on the `.so` +
  a live session + the U-32 engine. Local OpenSim answers on
  `127.0.0.1:9000` (HTTP 404 = grid listening; grid was UP at
  cycle start, no restore needed).

## 5. Not verified (pending, labelled in code and docs)

- Qt 6 build (no Qt 6 on VM).
- Base `.so` link (no C ABI export yet — the header remains a
  documented target contract).
- Live U-32 legs L1–L5 wait on the `.so` + a live session + the
  U-32 engine (the AndroidVoiceEngine adapter is not written yet
  either — no WebRTC AAR on disk; the Linux engine needs a Linux
  libwebrtc binary, disk-gated, Joe's call if it needs a
  download).
- animesh_harness.cpp still has NO CMake target (pre-existing
  since cycle 2, not fixed here).
- Disk: 51 GB free at cycle start and close — BELOW the 55 GB
  floor. Nothing was downloaded this cycle; source-only work,
  /tmp harness binaries removed.
- Base-seed untouched (read-only reference only).

# Verification record — Linkpoint Linux, mirror cycle 71 (Dec 2, 2026)

Mirror cycle 71: Phase 6 XR spike step 1 — the XR seam (design §9 /
§14 U-33, session 274). The design-first spec IS complete in
NEW-VERSION-DESIGN.md §9; the Android trunk seam code was still in
flight / uncommitted when this contract was written, so this
section mirrors the DESIGN spec as a C ABI contract — cycle 72
re-verifies against the landed trunk. Base surface pinned
field-for-field against design §9 (read-only) + the trunk's
`core/.../xr/` files read read-only as a reference for exact
constants and vectors only: `XrCameraRig.kt` (rotateVector /
eyeView / flatEyeViews / fovToProjection / symmetricProjection /
project + frustum), `XrSession.kt` (XrProbeResult / XrRuntimeProbe
/ NoRuntimeXrProbe / XrSessionController), `XrCameraRigTest.kt`
(9 tests) and `XrSessionTest.kt` (7 tests) — every vector
transcribed into the harness. The base has NO exported C ABI yet —
no @CName exports, no generated header, no .so — so the header
remains a documented target contract the base-side export must
satisfy. Base-seed untouched (U-67 in flight; flag-blocked). NO
WORK-QUEUE claim; shared-core: none.

## 1. XR seam harness (C++ / C ABI call shape) — VERIFIED

Command (from the repo root):

```
g++ -std=c++17 -Wall -Wextra -Iinclude tools/xr_seam_harness.cpp \
    tools/linkpoint_base_stub.cpp -o /tmp/xr_seam_harness
/tmp/xr_seam_harness
```

Compiles clean (`g++ -std=c++17 -Wall -Wextra`, zero warnings),
exit 0, all 161 stub checks pass:

- T1 identity pose splits the eyes along +Y (8: left
  `(0, −0.032, 0)`, right `(0, 0.032, 0)`, both look +X, up +Z),
  T2 90° yaw (8: forward +X → +Y, right +Y → −X, head
  `(10, 20, 1.7)`), T3 IPD 0 collapses both eyes to the head (5),
  T4 non-unit `(0,0,0,2)` == unit, zero-norm == identity, no
  crash (5), T5 rotateVector agrees with directionFrom on +X (4),
  T6 flat eye views identical left/right (5), T7 symmetric
  projection (16: `m[0] == m[5] == 1`, near → NDC z −1, far → +1,
  centre z `0.8018018018018018` — nonlinear depth, NOT 0 at
  mid-depth; 60° flat shape `m[0] = 1/tan(30°)/(16/9)`), T8
  asymmetric FOV (10: `m[2] != 0`, each frustum plane at near
  maps to its NDC edge), T9 invalid inputs → `LP_INVALID_ARGUMENT`
  (18: negative IPD, NaN head/quaternion, bogus eye enum, NULL
  pointers, near 0, far == near, inverted FOV, vertical FOV 0,
  aspect 0, projection w == 0, NULL probe / NULL create args),
  S1 happy path (14: full graph, runtime name carried, reset
  clears name + last error), S2 Absent probe lands NO_RUNTIME,
  begin → `LP_ILLEGAL_STATE`, reset → IDLE (8), S3 LoaderMissing
  lands NO_RUNTIME (6), S4 error probe latches ERROR with
  last_error "loader segfault", reset clears it (8), S5 illegal
  transitions → `LP_ILLEGAL_STATE` (25: every illegal edge +
  NULL-handle validation; destroy NULL is a no-op `LP_OK`), S6
  shipped stub probe returns Absent with the oracle's exact
  reason and `has_xr_result == 0` — no code invented (4), S7
  Present probe carries its runtime name ("Quest Link", 5), S8
  the shipped stub probe drives the controller to NO_RUNTIME (6),
  C1–C6 constants (IPD 0.064 fallback-only, loader 1.1.65, flat
  FOV 60°, binding Vulkan, reference space LOCAL, no-runtime
  reason string).
- The stub computes the pure seam for real; the probe answers
  Absent honestly (no OpenXR SDK, no runtime, no native calls).
  New `LpStatus` value `LP_ILLEGAL_STATE` (= 3) is the C form of
  Kotlin's `IllegalStateException` for the controller's
  legal-edges-only graph. No native session / swapchain /
  controller-profile / loader symbol exists anywhere in this repo
  — bridge step 2 is device-gated and still to build. No
  Cardboard / GVR anywhere.

## 2. Prior surfaces untouched

Login screen + start-location control + animesh + E-1 + U-59 +
E-3 + voice-gate + U-60 + eviction + camera + camera-floater +
light-fade + LOD-policy + LOD-UI + retry-teleport +
teleport-overlay + U-62 + E-3-remainder + U-64 + U-67 + U-68 +
U-69 + U-74 + U-79 + E-4 + E-5 + E-7 + spot-projector +
spot-shadows + material + HUD + diagnostics + i18n +
language-section + layout-theme + scope + script-dialogs +
streaming + filament + AO + photo-studio + omnifilter + U-51 +
U-52 + U-54 + U-55 + U-56 + U-57 + amblit + amblit wiring +
ObjectMedia + media-playback + voice-signaling + U-32 contracts
untouched; all 55 prior harnesses re-run after the stub
extension, still base_not_linked as expected, zero compile
warnings (full re-run TOTAL in §3).

## 3. Harness results

All 56 harnesses re-run after the stub change (stub compiled
once, linked per harness — cycle-63 method); TOTAL [ok] = 4888
(4727 cycle-70 baseline + 161 new). The run log diff vs cycle 70
shows xr_seam as the only added harness; every prior harness
matches its baseline count exactly (voice_signaling 132,
object_media 64, u57 180, director 236, diagnostics 110, i18n
99, language_section 87, u32 83). Zero [FAIL] markers (the one
"FAIL" string in the run log is the `TOTAL_FAIL_BRACKET=0`
label). Login + animesh ran rc 0, base_not_linked, no [ok]
format. `/tmp` harness binaries removed. Run log:
goal hidden_files/scratch-xrc71/run_all.log.

## 4. Live legs (not attempted — wait on the .so + a runtime + a device)

- No live leg: no `.so`, no Qt build, no OpenXR SDK, no runtime,
  no device; the live legs D-U33-L1–L5 (probe Present on a
  runtime machine, session begin/end on a headset, per-eye
  present via swapchain images as Filament targets, flat
  fallback "No XR runtime found" + Back, controller profiles +
  in-headset UI) wait on the `.so` + the native bridge (session
  + swapchain creation) + a runtime + a device. Local OpenSim
  answers on `127.0.0.1:9000` (HTTP 404 = grid listening; grid
  was UP at cycle start, no restore needed).

## 5. Not verified (pending, labelled in code and docs)

- Qt 6 build (no Qt 6 on VM).
- Base `.so` link (no C ABI export yet — the header remains a
  documented target contract).
- Live XR legs D-U33-L1–L5 wait on the `.so` + the native bridge
  + an XR runtime + a device (the Linux OpenXR loader is not
  staged here — the 1.1.65 AAR is Android-only; a Linux
  loader/SDK is a later, disk-gated decision).
- animesh_harness.cpp still has NO CMake target (pre-existing
  since cycle 2, not fixed here).
- Disk: 48 GB free at cycle start, 47 GB at close — BELOW the
  55 GB floor (the ~1 GB moved during the cycle is other
  concurrent work; this cycle's own footprint is ~50 KB of
  sources, no downloads, /tmp harness binaries removed).
- Base-seed untouched (read-only reference only).

# Verification record — Linkpoint Linux, mirror cycle 72 (Dec 2, 2026)

Mirror cycle 72: Phase 6 XR spike step 1 — RE-VERIFICATION / DELTA
mirror of the XR seam against committed trunk 94a86e5 (local
~/workspace/linkpoint-android, committed 11:51 CST, 4 files:
XrCameraRig.kt, XrSession.kt, XrCameraRigTest.kt, XrSessionTest.kt).
The trunk seam is NOT on the remote yet (remote Android main is
still aee881cb); the push is Android session 274's — this cycle did
NOT push the trunk. Base surface re-pinned field-for-field against
committed 94a86e5, read read-only: rig math (rotateVector formula,
eyeView split, flatEyeViews, fovToProjection / symmetricProjection /
frustum / project), the full state-machine edge table, and the probe
shapes (Present / Absent / LoaderMissing, throwing probe latches
ERROR). NO drift beyond the three items below. Base-seed untouched
(U-67 in flight; Session 2 flag blocks base-seed ops). NO
WORK-QUEUE claim; shared-core: none. Disk 41 GB free — BELOW the
55 GB floor; NO downloads this cycle, source-only work.

## 1. Drift items (all three closed in this cycle)

- Drift 1 — flatEyeViews aliasing: the trunk STILL returns `view
  to view` (XrCameraRig.kt:139-140); the shared-instance aliasing
  observation was NOT fixed. C structs are copied by value, so
  `lp_xr_flat_eye_views` has no aliasing: the stub writes the
  triple element-by-element into two SEPARATE `LpXrEyeView`
  structs. CONFIRMED by two new T6 checks (mutate left.eye /
  left.up, right is untouched) and recorded in
  docs/XR-SEAM-PARAMETERS.md. Behaviour NOT changed to match a
  Kotlin aliasing hazard.
- Drift 2 — ERROR-latch reading, PINNED in
  docs/XR-SEAM-PARAMETERS.md (trunk XrSession.kt:59-60 KDoc): a
  *failed transition* is a legal transition attempted that fails
  internally — a throwing probe latches ERROR with last_error set,
  state, never thrown; an *illegal call* (wrong state) returns
  LP_ILLEGAL_STATE and never latches ERROR. No behaviour change,
  no new symbol — the contract already had both.
- Drift 3 — no 90° pitch test in the trunk suite: ADDED as T10
  (90° pitch) + T11 (90° roll) in tools/xr_seam_harness.cpp, from
  the cycle-71 parity spec goldens (head (10, 20, 1.7), IPD
  0.064): pitch left eye (10, 19.968, 1.7) target (10, 19.968,
  0.7) up (1,0,0), right (10, 20.032, 1.7) / (10, 20.032, 0.7);
  roll left eye (10, 20, 1.668) target (11, 20, 1.668) up
  (0,-1,0), right (10, 20, 1.732) / (11, 20, 1.732). No stub
  change was needed — no missing symbol; the pure resolvers
  already compute both. Vectors also recorded in
  docs/XR-SEAM-PARAMETERS.md (T10/T11).

## 2. Prior surfaces untouched

Login screen + start-location control + animesh + E-1 + U-59 + E-3
+ voice-gate + U-60 + eviction + camera + camera-floater +
light-fade + LOD-policy + LOD-UI + retry-teleport +
teleport-overlay + U-62 + E-3-remainder + U-64 + U-67 + U-68 +
U-69 + U-74 + U-79 + E-4 + E-5 + E-7 + spot-projector +
spot-shadows + material + HUD + diagnostics + i18n +
language-section + layout-theme + scope + script-dialogs +
streaming + filament + AO + photo-studio + omnifilter + U-51 +
U-52 + U-54 + U-55 + U-56 + U-57 + amblit + amblit wiring +
ObjectMedia + media-playback + voice-signaling + U-32 contracts
untouched; the header's XR section is untouched (doc + harness
only — the contract needed no change).

## 3. Harness results

xr_seam harness compiles clean (g++ -std=c++17 -Wall -Wextra,
zero warnings) + runs, all 179 stub checks pass (161 cycle-71
baseline + 18 new: T6 +2 independence, T10 +8, T11 +8). Full
re-run: ALL 56 harnesses, TOTAL [ok] = 4906 (4888 cycle-71
baseline + 18 new). The run-log diff vs cycle 71 shows xr_seam
as the only changed harness; every prior harness matches its
baseline count exactly (voice_signaling 132, object_media 64,
u57 180, director 236, diagnostics 110, i18n 99,
language_section 87, u32 83). Zero [FAIL] markers (the one
"FAIL" string in the run log is the `TOTAL_FAIL_BRACKET=0`
label). Login + animesh ran rc 0, base_not_linked, no [ok]
format. `/tmp` harness binaries removed. Run log:
goal hidden_files/scratch-xrc72/run_all.log.

## 4. Live legs (not attempted — wait on the .so + a runtime + a device)

- No live leg: no `.so`, no Qt build, no OpenXR SDK, no runtime,
  no device; the live legs D-U33-L1–L5 (probe Present on a
  runtime machine, session begin/end on a headset, per-eye
  present via swapchain images as Filament targets, flat
  fallback "No XR runtime found" + Back, controller profiles +
  in-headset UI) wait on the `.so` + the native bridge (session
  + swapchain creation) + a runtime + a device. Local OpenSim
  answers on `127.0.0.1:9000` (HTTP 404 = grid listening; grid
  was UP at cycle start, no restore needed).

## 5. Not verified (pending, labelled in code and docs)

- Qt 6 build (no Qt 6 on VM).
- Base `.so` link (no C ABI export yet — the header remains a
  documented target contract).
- Live XR legs D-U33-L1–L5 wait on the `.so` + the native bridge
  + an XR runtime + a device (the Linux OpenXR loader is not
  staged here — the 1.1.65 AAR is Android-only; a Linux
  loader/SDK is a later, disk-gated decision).
- animesh_harness.cpp still has NO CMake target (pre-existing
  since cycle 2, not fixed here).
- Disk: 41 GB free at cycle start — BELOW the 55 GB floor (this
  cycle's own footprint is ~15 KB of sources, no downloads,
  /tmp harness binaries removed).
- Base-seed untouched (read-only reference only).

# Verification record — Linkpoint Linux, mirror cycle 73 (Dec 2, 2026)

Mirror cycle 73: the Studio landing on Kaleaon/Linkpoint-Android
remote main cb2c91d2 (committed 2026-12-02T18:14:01Z = 12:14:01
CST; parent bc6b3526, tree 89e769aaad237fadac117f197960764df5a87b5d):
"feat: add media support and diagnostic telemetry — Media3 and
WebRTC dependencies for A/V handling; Manifest mic + media playback
service permissions; AutoBugReporter for crash/ANR monitoring;
compileSdk downgraded to 36 with an AAR metadata waiver; Filament
material compiler and input device tracking." 53 files added + 45
changed. All other remotes unchanged since cycle 72 closed (base
f251ca87, pc b3d5f60a, Apple 2dd4cf27, mac 2c2d19c7, linux ce455376).
U-67 NOT landed in base — not claimed. The avatar/animation/UI pile
in the landing is INVENTORY ONLY this cycle, not landed. The
compileSdk 36 downgrade + AAR waiver is Android-toolchain-only —
not copied. Base surface pinned field-for-field against the remote
tree 89e769aa via gh.py blob reads (read-only):
AndroidWebRtcVoiceEngine.kt (55dd9ece), VoiceEngine.kt (93b54db8),
AutoBugReporter.kt (b25450bf), BugReportModels.kt (5223db02),
OpenXrSessionManager.kt (c3db268a). Base-seed untouched. NO
WORK-QUEUE claim. Disk 39 GB free at cycle start — BELOW the 55 GB
floor; NO downloads this cycle, source-only work.

## 1. What landed (three seams, one bounded chunk)

- U-32 ADAPTER (`include/linkpoint_base.h`, cycle-73 section):
  the adapter contract — factory once (internal tracer off),
  ADM hardware flags, mic track (`ARDAMSa0` / `ARDAMS`, goog*
  constraints, listen-only without RECORD_AUDIO,
  `setMicrophoneMute(false)` on apply), ordered `SLData` data
  channel before `createOffer`, offer constraints
  (OfferToReceiveAudio true / OfferToReceiveVideo false),
  RTCConfiguration (Unified Plan, MAXBUNDLE, RTCP REQUIRE,
  GATHER_ONCE), ICE listener mapping, AudioManager
  MODE_IN_COMMUNICATION + restore, idempotent close order.
  DIVERGENCE RECORDED: the Android adapter passes the processing
  settings into the ADM hardware AEC/NS flags — that is NOT the
  viewer line, which disables built-in hardware processing
  entirely (cycle 70 point 6); the Linux engine follows the
  viewer line. The Java-SDK bundlePolicy BALANCED default is
  Java-SDK-specific and does NOT transfer — only the obligation
  does. New pure pins: `lp_voice_adapter_ice_gather_once`,
  `lp_voice_adapter_listen_only_without_mic`,
  `lp_voice_adapter_data_channel_ordered` (always 1) +
  `LP_VOICE_SL_DATA_CHANNEL_LABEL` / `LP_VOICE_MIC_TRACK_ID` /
  `LP_VOICE_MIC_STREAM_ID`. DELIBERATELY NOT DECLARED: no
  PeerConnection / createOffer / setLocalDescription /
  setRemoteDescription / data-channel / mic-track symbol; no
  factory / ADM symbol; no libwebrtc symbol (no binary on disk).
  Freeze delta (PROPOSED-ONLY): +3 counted names.
- DIAGNOSTICS (`include/linkpoint_base.h`, cycle-73 section):
  the AutoBugReporter / BugReportModels surface — severity (6)
  + status (4) enums, `LpBugBreadcrumb`, `LpBugMaterialRecord`,
  `LP_DIAGNOSTICS_MAX_BREADCRUMBS` 60 /
  `LP_DIAGNOSTICS_MAX_STORED_REPORTS` 50, pure
  `lp_diagnostics_severity_to_kind` (FATAL_CRASH / NATIVE_OR_ANR
  -> CRASH; RENDERER_ERROR / NETWORK_ERROR / NON_FATAL_ERROR ->
  ERROR; USER_FEEDBACK -> MANUAL), pure
  `lp_diagnostics_endpoint_valid` (the trunk's isValidEndpoint
  verbatim: `https://`, or `http://127.0.0.1` / `http://localhost`
  only), and `lp_diagnostics_fingerprint` (seed
  "SEVERITY|class-or-title|top-5 'at ' frames", SHA-256, first 12
  bytes hex — the stub does NOT compute it, no SHA-256 in the
  stub, so valid arguments fail honestly as LP_NOT_LINKED).
  DIVERGENCE RECORDED (header + docs/DIAGNOSTICS-PARAMETERS.md
  §10, full table): the trunk's BugReport is a DIFFERENT, richer
  app-side schema than the staged base package's schema v1 — the
  C side keeps base schema v1 and does NOT invent a second one;
  the trunk's sanitizer is WIDER than the base ReportRedactor
  (email, non-loopback IPv4, URL creds, bearer, mfa_hash,
  circuit_code) — `lp_diagnostics_redact` keeps mirroring the
  BASE redactor and the gap is base-side; the trunk dedupes by
  fingerprint, the base reporter does not — recorded, not
  implemented in C. Freeze delta (PROPOSED-ONLY): +3 counted
  names.
- XR STEP-2 (`include/linkpoint_base.h`, cycle-73 section): the
  OpenXrSessionManager surface as a contract — runtime probe
  (Android PackageManager intent + known packages; Linux
  detection is the loader's, NOT declared), head tracking (no
  Linux IMU — `has_rotation_sensor` always 0), recenter
  (`conjugate(lastRaw)`, delta `normalize(invBase * raw)`),
  yaw/pitch extraction, tracking lifecycle, status shape.
  New pure functions: `lp_xr_quat_multiply`,
  `lp_xr_quat_conjugate`, `lp_xr_head_yaw_pitch`,
  `lp_xr_runtime_status_no_runtime`. DELIBERATELY NOT DECLARED:
  no loader symbol (not staged); no native session / swapchain /
  frame-loop symbol (bridge step 2); no sensor symbol; no
  start/stop tracking symbol. Freeze delta (PROPOSED-ONLY): +4
  counted names.
- SECONDARY — the XR normalisation check (cycle 72's close):
  T12 tests `lp_xr_rotate_vector` with a scaled yaw quaternion
  `(0,0,2s,2s)`. VERDICT: NO FIX NEEDED — the stub already
  normalises first (zero-norm -> identity), as T4 already pinned
  for `(0,0,0,2)`; the scaled yaw rotates +X to `(0,1,0)`,
  not `(-3,4,0)`. The `(-3,4,0)` value is the un-normalised
  result, verified by hand from the trunk formula. GIMBAL-LOCK
  DEFINITION (found by T13, fixed in the stub): at pitch exactly
  ±90deg yaw is DEFINED as 0 — the atan2 denominator vanishes
  and its 0-vs-180 answer flips on floating-point rounding
  (first version returned 180° for pitch90: `1 - 2*s^2` rounds
  to `-2.2e-16`, so `atan2(0, -eps)` is pi). The trunk has no
  test for this edge; the C contract defines it.

## 2. Prior surfaces untouched

Login screen + start-location control + animesh + E-1 + U-59 +
E-3 + voice-gate + U-60 + eviction + camera + camera-floater +
light-fade + LOD-policy + LOD-UI + retry-teleport +
teleport-overlay + U-62 + E-3-remainder + U-64 + U-67 + U-68 +
U-69 + U-74 + U-79 + E-4 + E-5 + E-7 + spot-projector +
spot-shadows + material + HUD + diagnostics + i18n +
language-section + layout-theme + scope + script-dialogs +
streaming + filament + AO + photo-studio + omnifilter + U-51 +
U-52 + U-54 + U-55 + U-56 + U-57 + amblit + amblit wiring +
ObjectMedia + media-playback + voice-signaling + U-32 contracts
untouched except for the cycle-73 additions recorded above; all
56 prior harnesses re-run after the stub extension, still
base_not_linked as expected, zero compile warnings.

## 3. Harness results

- New `tools/cycle73_harness.cpp` + stub extension + CMake
  target: compiles clean (g++ -std=c++17 -Wall -Wextra, zero
  warnings) + runs, all 29 stub checks pass (A1–A3 adapter pins
  + constants, D1 severity->kind 6/6, D2 endpoint rule 7/7, D3
  fingerprint validation 6/6 with valid args LP_NOT_LINKED, D4
  store constants 60/50).
- `tools/xr_seam_harness.cpp` extended (T12 + T13 + T14):
  compiles clean (zero warnings) + runs, all 211 stub checks
  pass (179 cycle-72 baseline + 32 new: T12 +6, T13 +19, T14
  +7); the first T13 run caught the gimbal-lock flip (pitch90
  yaw read 180°, expected 0) — the stub now defines yaw as 0
  at pitch ±90° (header note) and the harness passes.
- Full re-run TOTAL 4967 [ok] across 57 harnesses (4906
  cycle-72 baseline + 29 new + 32 XR growth; run-log diff vs
  cycle 72 shows cycle73_harness as the only added harness and
  xr_seam as the only changed harness; every prior harness
  matches its baseline count exactly — voice_signaling 132,
  object_media 64, u57 180, director 236, diagnostics 110,
  i18n 99, language_section 87, u32 83; zero [FAIL] markers;
  stub compiled once, linked per harness; run log at goal
  hidden_files/scratch-c73/run_all.log); local OpenSim answers
  on 127.0.0.1:9000 (HTTP 404 = grid listening; grid was UP at
  cycle start, no restore needed); nothing downloaded, /tmp
  harness binaries removed.

## 4. Live legs (not attempted — wait on the .so + a runtime + a device)

- No live leg: no `.so`, no Qt build, no libwebrtc binary, no
  OpenXR loader, no runtime, no device. New live leg L6 (U-32
  adapter): the offer SDP carries the ordered `SLData` channel
  before `createOffer`, GATHER_ONCE gathering, the `ARDAMSa0`
  mic track, and max-bundle-equivalent bundling — waits on the
  Linux libwebrtc binary + the `.so` + a live session. The
  diagnostics live legs L1–L5 (capture file, queue reload,
  flush to the local collector stub, flush to the real Vercel
  endpoint, real crash capture) still wait on the `.so` link;
  L4 additionally waits on Joe's Vercel reconnect decision.
  The XR live legs D-U33-L1–L5 still wait on the `.so` + the
  native bridge (session + swapchain creation) + a runtime + a
  device. Local OpenSim answers on `127.0.0.1:9000` (HTTP 404 =
  grid listening; grid was UP at cycle start, no restore needed).

## 5. Not verified (pending, labelled in code and docs)

- Qt 6 build (no Qt 6 on VM).
- Base `.so` link (no C ABI export yet — the header remains a
  documented target contract).
- Live U-32 adapter leg L6 waits on the Linux libwebrtc binary
  (disk-gated, Joe's call if it needs a download) + the `.so` +
  a live session.
- Live diagnostics legs L1–L5 wait on the `.so` (+ Joe's Vercel
  reconnect decision for L4); the fingerprint is a real-.so
  computation (no SHA-256 in the stub).
- Live XR legs D-U33-L1–L5 wait on the `.so` + the native bridge
  + an XR runtime + a device (the Linux OpenXR loader is not
  staged here — the 1.1.65 AAR is Android-only; a Linux
  loader/SDK is a later, disk-gated decision).
- animesh_harness.cpp still has NO CMake target (pre-existing
  since cycle 2, not fixed here).
- Disk: 39 GB free at cycle start, 53 GB at close — BELOW the
  55 GB floor throughout (the ~14 GB moved during the cycle is
  other concurrent work freeing space; this cycle's own
  footprint is ~50 KB of sources, no downloads, /tmp harness
  binaries removed).
- Base-seed untouched (read-only reference only).

# Verification record — Linkpoint Linux, mirror cycle 74 (Dec 2, 2026)

Mirror cycle 74: SLurl link + coordinate parsing in the login
and teleport flows, LANDED on Kaleaon/Linkpoint-Android remote
main 9fc18230 (Merge PR #4, 2026-12-02T19:23:16Z; parent
cb2c91d2, tree d451ccf20ad5a5c4c2890678ce10e66672903d84).
Base surface pinned field-for-field against the remote tree
d451ccf20 via gh.py blob reads (read-only) + SHA-verification
by recomputation (the GH_DECODE print adds one trailing
newline — strip it before hashing): SlurlParser.kt
f7bc67808c29 (262 lines), ToolsTest.kt d32a71d61d18,
SlurlManifestAndFlowTest.kt a6a52cdf3e9a, GridSplashInfo.kt
931470d5ab1e, LoginScreen.kt fa22fba9294f, ViewerHost.kt
7722b71ba799, Root.kt fc2772fc3c4f, MainActivity.kt 7b6e477ad8ad,
MapScreen.kt 3104ff857b45, GridSplashPanel.kt 2bca3c59b8f0;
AndroidManifest.xml (0003090599e6) read for the manifest test
only — NOT copied. The local Android tree at 94a86e5 does NOT
contain 9fc18230 and was not fetched or merged. The brief's
blob SHAs are abbreviated — the GitHub blob API needs full
40-char SHAs; resolve them through the commit tree first.
Base-seed untouched (U-67 in flight there; Session 2 flag
blocks base-seed ops). NO WORK-QUEUE claim. Disk 53 GB free
at cycle start, 54 GB at close — BELOW the 55 GB floor
throughout; NO downloads this cycle, source-only work.

## 1. What landed (one bounded chunk)

- SLURL (`include/linkpoint_base.h`, cycle-74 section): the
  C ABI contract — `LpSlurlDestination` (region, x/y/z,
  grid_host), `LP_SLURL_DEFAULT_X/Y/Z` 128/128/30,
  `LP_SLURL_MIN/MAX_XY` 0/255, `LP_SLURL_MIN/MAX_Z` 0/4095,
  `LP_SLURL_REGION_MAX_LEN` 64; `lp_slurl_parse`
  (parseUrl + `uri:` + Region/x/y/z + plain region),
  `lp_slurl_parse_url` (strict schemes only),
  `lp_slurl_known_grid_key` (osgrid/kitely/aditi/agni),
  `lp_slurl_to_start_uri` (`"uri:Region&x&y&z"`),
  `lp_slurl_to_display_label` (`"Region (x, y, z)"`),
  `lp_slurl_to_coordinate_path` (`"Region/x/y/z"`),
  `lp_slurl_teleport` (the confirmed teleport verb).
  Freeze delta (PROPOSED-ONLY): +7 counted names.
- Stub (`tools/linkpoint_base_stub.cpp`): the parser is
  PURE and computed for real — transcribed
  function-for-function from SlurlParser.kt (strict UTF-8
  percent-decode, ASCII-only region regex, coordinate
  shape validation so strtod's `0x10`/`NaN`/`Infinity`
  never parse, `round()` ties toward +infinity, clamps
  0..255 / 0..4095). `lp_slurl_teleport` fails honestly as
  LP_NOT_LINKED (1): no session, no lookup, no request.
- `packaging/linkpoint.desktop` (new): registers
  `x-scheme-handler/secondlife`, `/sl`, `/hop` with
  `Exec=linkpoint %u` — the Linux form of the Android
  intent-filters, verified by grep (all three schemes +
  the `%u` Exec). The `https:` web host is NOT registered
  (no per-host handler exists on Linux).
- `docs/SLURL-PARAMETERS.md` (new): the parser model, the
  LoginDialog three-way start (§2), the confirm-only
  teleport flow (§3), the `.desktop` registration + install
  (§4), map/splash equivalents (§5), the S1–S10 vectors
  (§6), the traps (§7), the base follow-up (§8 — the
  parser lives in the trunk's `core/tools/`, i.e.
  shared-core territory; a base commonMain claim is
  recorded, not made here), and the live legs L1–L5 (§9).
- `docs/LINUX-PARAMETERS.md`: the start-location line now
  records the custom region/SLurl mode (specified, cycle
  74) instead of "the dialog does not offer it yet".
  `include/linkpoint_linux/LoginDialog.h`: the `start`
  comment now reads `"last" | "home" | "uri:Region&x&y&z"`
  (comment-only; the Qt widget change is follow-up when
  Qt 6 exists — no Qt 6 on this VM, no Qt code was edited
  unverified).
- DELIBERATELY NOT DECLARED: no AndroidManifest /
  intent-filter symbol; no WebView symbol; no
  `lp_login_normalize_start` (base-side
  `LoginClient.normalizeStart` — the C side pins parse ->
  to_start_uri -> parse identity instead); no
  pending-login / pending-teleport state symbol (Qt-shell
  state); no hop-grid login-URL symbol; no SLurl fetch
  symbol.
- Two harness findings, both fixed in-cycle as HARNESS
  errors (the stub was right both times): a numeric
  region name (`"128"`) is legal — digits are `\w` — so
  `secondlife:///128/128/30` parses as region `"128"`;
  and its segments are region/x/y, so y=30 (not 128).
  Both are now pinned vectors, with the trap recorded in
  the header and the harness.

## 2. Prior surfaces untouched

Login screen + start-location control + animesh + E-1 +
U-59 + E-3 + voice-gate + U-60 + eviction + camera +
camera-floater + light-fade + LOD-policy + LOD-UI +
retry-teleport + teleport-overlay + U-62 + E-3-remainder +
U-64 + U-67 + U-68 + U-69 + U-74 + U-79 + E-4 + E-5 + E-7 +
spot-projector + spot-shadows + material + HUD +
diagnostics + i18n + language-section + layout-theme +
scope + script-dialogs + streaming + filament + AO +
photo-studio + omnifilter + U-51 + U-52 + U-54 + U-55 +
U-56 + U-57 + amblit + amblit wiring + ObjectMedia +
media-playback + voice-signaling + U-32 + U-32 adapter +
XR seam contracts untouched except for the cycle-74
additions recorded above; all 57 prior harnesses re-run
after the stub extension, still base_not_linked as
expected, zero compile warnings. One stub edit fixed
in-cycle: the SLurl section's anchor edit duplicated the
`lp_xr_runtime_status_no_runtime` function head (the
old_text covered only the function's tail while the
new_text re-included the whole function) — the duplicate
was removed, then clean.

## 3. Harness results

- New `tools/cycle74_harness.cpp` + stub extension +
  CMake target: compiles clean (g++ -std=c++17 -Wall
  -Wextra, zero warnings) + runs, all 88 stub checks pass
  (S1 schemes 8/8, S2 clamps/fallbacks 9/9, S3 rejects
  12/12, S4 round trip 4/4, S5 remaining trunk paths
  12/12, S6 percent/coordinate edges 16/16, S7 formatters
  9/9, S8 grid keys 10/10, S9 teleport verb + NULL 6/6,
  S10 login composition 2/2). S1–S4 reproduce the trunk's
  four ToolsTest slurl tests vector-for-vector.
- Full re-run TOTAL 5055 [ok] across 58 harnesses (4967
  cycle-73 baseline + 88 new; run-log diff vs cycle 73
  shows cycle74_harness as the only added harness and no
  changed harness; every prior harness matches its
  baseline count exactly — voice_signaling 132,
  object_media 64, u57 180, director 236, diagnostics 110,
  i18n 99, language_section 87, u32 83, xr_seam 211; zero
  [FAIL] markers; stub compiled once, linked per harness;
  run log at goal hidden_files/scratch-c74/run_all.log);
  local OpenSim answers on 127.0.0.1:9000 (HTTP 404 = grid
  listening; grid was UP at cycle start, no restore
  needed); nothing downloaded, /tmp harness binaries
  removed.

## 4. Live legs (not attempted — wait on the `.so` + Qt 6)

- L1 (login): a SLurl typed into the LoginDialog custom
  field logs in to the local OpenSim at the region/coords.
- L2 (external, disconnected): `xdg-open
  'secondlife://Ahern/128/128/30'` with the app closed
  opens the app with the custom field prefilled.
- L3 (external, connected): the same link while logged in
  shows the confirm dialog; Cancel does nothing, Teleport
  arrives.
- L4 (hop grid switch): a `hop://login.kitely.com:8002/...`
  link switches the grid combo to Kitely.
- L5 (map/splash): the map and splash panel show the SLurl
  destination label and coords.
- All five wait on the `.so` link (+ the Qt 6 build for the
  widget legs, + the installed `.desktop` file for L2/L3).
  Local OpenSim answers on `127.0.0.1:9000` (HTTP 404 =
  grid listening; grid was UP at cycle start, no restore
  needed).

## 5. Not verified (pending, labelled in code and docs)

- Qt 6 build (no Qt 6 on VM) — the LoginDialog custom
  field, the teleport-confirm dialog, the argv hand-off
  and the map/splash label widgets are specified in
  docs/SLURL-PARAMETERS.md, not built.
- Base `.so` link (no C ABI export yet — the header remains
  a documented target contract; the parser runs pure in
  the stub, the session verb fails honestly).
- Live SLurl legs L1–L5 wait on the `.so` (+ Qt 6 for the
  widget legs).
- The base commonMain claim for the parser (recorded in
  docs/SLURL-PARAMETERS.md §8) is a base-side decision,
  not made here; base-seed untouched.
- animesh_harness.cpp still has NO CMake target
  (pre-existing since cycle 2, not fixed here).
- Disk: 53 GB free at cycle start, 54 GB at close — BELOW
  the 55 GB floor throughout (the ~1 GB moved during the
  cycle is other concurrent work; this cycle's own
  footprint is ~60 KB of sources, no downloads, /tmp
  harness binaries removed).
- Base-seed untouched (read-only reference only).

# Verification record — Linkpoint Linux, mirror cycle 75 (Dec 2, 2026)

Cycle 75 mirror target: streaming cache infrastructure, landed
on Kaleaon/Linkpoint-Android remote main 5de41303
(2026-12-02T20:00:31Z; parent 4917ec97, tree
d08e7ac7bb9aa3ccaa54d99bafe6a410260e466c). All focal blobs
SHA-verified by recomputation as git blob hashes (the
GH_DECODE path adds a trailing newline and plain-sha1
hashing does NOT match — the git blob hash is
sha1("blob <len>\0" + content); the earlier cycles' "strip
the trailing newline" note is the same fact from the other
side). The brief's paths for the modified files were stale:
StreamPlayer is `viewer/audio/`, Prefs `viewer/data/`,
ViewerSession `core/`, AssetFetcher `core/scene/`,
TextureData `core/image/` — resolved through the recursive
commit tree first.

## 1. What landed (one bounded chunk)

- Streaming-cache C ABI contract in
  `include/linkpoint_base.h` (§ STREAMING CACHE
  INFRASTRUCTURE, +28 counted names, PROPOSED-ONLY):
  `LpCacheBucket` (5 buckets, trunk order + weights),
  `LpCacheAssetKind` (7 key kinds), `LpBucketStats` /
  `LpCacheOverview`, 17 pure helpers + 11 session verbs.
  Pure: bucket dir/weight/limit (float weights widened
  to double, bit-identical to the Kotlin), `formatBytes` /
  `formatMbBudget`, `isCacheableGet` bypass rules +
  `http_get:` key, all seven asset keys, hashed
  file-name FORMAT check, LRU trim plan, budget slider
  (2.2 curve, 64/512 snap), total clamp, streaming /
  downloads gates, downloads /3 split. Session verbs
  (`lp_cache_overview`, set-limit, bucket enable, clear
  bucket/all, configure location, controller
  reconfigure, streaming/downloads bytes used, clear
  streaming/downloads) fail honestly as `LP_NOT_LINKED`.
  `lp_cache_hashed_file_name` (SHA-256) is real-.so only
  — no SHA-256 in the stub, same standing as the
  cycle-73 diagnostics fingerprint.
- `docs/CACHE-PARAMETERS.md` (new): trunk model, Linux
  parameters (XDG root `~/.cache/linkpoint/`,
  per-account subdirs, keyboard-first Qt settings page),
  internal-vs-external location divergence, bucket/limit
  table, bypass rules, fetcher integration, 8 recorded
  divergences (incl. the C-vs-Java `%.0f KB` half-case
  rounding), vectors, base follow-up, live legs L1–L5,
  Qt consumption spec.
- `tools/cycle75_harness.cpp` (new, 145 checks) + stub
  extension + CMake target; `docs/LINUX-PARAMETERS.md`
  cache-root line updated (cycle-75 note).
- Deliberately NOT declared: no Media3/SimpleCache /
  OkHttp / Coil symbol (no such binaries on Linux); no
  `passwordStorageKey` / credential symbol (PR #1
  territory); no mute-list cache symbol (PR #2
  territory); no `NotecardParser` symbol (inventory
  only — notecard parsing is a later cycle's target);
  no per-account root symbol (shell-side directory
  composition, not a base verb).
- Base follow-up recorded (§9): `DiskByteCache` /
  `CachingHttp` / `AssetCacheManager` are platform-
  agnostic Kotlin in the trunk's `core/cache/` — a base
  `commonMain` claim is a base-side decision, not made
  here; base-seed has no `cache/` package (checked Dec 2)
  and was read-only reference only. No WORK-QUEUE claim.

## 2. Prior surfaces untouched

Login screen + start-location control + animesh + E-1 +
U-59 + E-3 + voice-gate + U-60 + eviction + camera +
camera-floater + light-fade + LOD-policy + LOD-UI +
retry-teleport + teleport-overlay + U-62 + E-3-remainder
+ U-64 + U-67 + U-68 + U-69 + U-74 + U-79 + E-4 + E-5 +
E-7 + spot-projector + spot-shadows + material + HUD +
diagnostics + i18n + language-section + layout-theme +
scope + script-dialogs + streaming + filament + AO +
photo-studio + omnifilter + U-51 + U-52 + U-54 + U-55 +
U-56 + U-57 + amblit + amblit wiring + ObjectMedia +
media-playback + voice-signaling + U-32 + XR seam +
SLurl contracts untouched except for the cycle-75
additions above; all 58 prior harnesses re-run after
the stub extension, still base_not_linked as expected,
zero compile warnings.

## 3. Harness results

- cycle75 harness compiles clean (g++ -std=c++17
  -Wall -Wextra, zero warnings) + runs, all 145 stub
  checks pass (C1 13, C2 15, C3 14, C4 11, C5 18,
  C6 12, C7 8, C8 9, C9 14, C10 19, C11 12). One
  harness error found in-cycle and fixed there: the
  first version expected trim 120→80 to evict TWO
  entries — the trunk's `trimToSizeLocked` stops as
  soon as the total fits (80 ≤ 80), so ONE eviction
  is correct; the stub was right, the expectation was
  wrong (a 120→79 case now pins the two-eviction path).
- Full re-run TOTAL 5200 [ok] across 59 harnesses
  (5055 cycle-74 baseline + 145 new; run-log diff vs
  cycle 74 shows cycle75_harness as the only added
  harness and no changed harness; every prior harness
  matches its baseline count exactly — voice_signaling
  132, object_media 64, u57 180, director 236,
  diagnostics 110, i18n 99, language_section 87, u32
  83, xr_seam 211, cycle74 88; zero [FAIL] markers;
  run log at goal hidden_files/scratch-c75/run_all.log);
  local OpenSim answers on 127.0.0.1:9000 (HTTP 404 =
  grid listening; grid was UP at cycle start, no restore
  needed); nothing downloaded, /tmp harness binaries
  removed.

## 4. Live legs (not attempted — wait on the `.so` + Qt 6 + a live session)

- L1 (disk cache): second login serves textures from
  `~/.cache/linkpoint/` with no repeat HTTP.
- L2 (streaming): finite stream replays from the
  streaming bucket; infinite SHOUTcast writes nothing
  unbounded.
- L3 (settings): cache page shows real usage vs budget,
  presets reallocate, Clear All empties the root.
- L4 (bypass): EventQueueGet / ExtEnvironment never
  served stale across a region crossing.
- L5 (isolation): two accounts keep separate cache
  roots; no credential material under the cache root.
  All five wait on the `.so` link (+ the Qt 6 build for
  the widget legs).

## 5. Not verified (pending, labelled in code and docs)

- Qt 6 build (no Qt 6 on VM) — the cache settings page,
  alternate-disk picker and confirm dialog are specified
  in docs/CACHE-PARAMETERS.md, not built.
- Base `.so` link (no C ABI export yet — the header
  remains a documented target contract; the pure
  helpers run in the stub, the session verbs fail
  honestly).
- Live cache legs L1–L5 wait on the `.so` (+ Qt 6 for
  the widget legs, + a live session with parcel media).
- The base commonMain claim for the cache surface
  (recorded in docs/CACHE-PARAMETERS.md §9) is a
  base-side decision, not made here; base-seed untouched.
- animesh_harness.cpp still has NO CMake target
  (pre-existing since cycle 2, not fixed here).
- Disk: 54 GB free at cycle start — BELOW the 55 GB
  floor throughout (no downloads anywhere until
  headroom returns or Joe calls it).
- Base-seed untouched (read-only reference only).

# Verification record — Linkpoint Linux, mirror cycle 76 (Dec 2, 2026)

Cycle 76 mirror target: self-update — GitHub-release update
popup with download + installer hand-off, landed on
Kaleaon/Linkpoint-Android remote main 93fcd098
(2026-12-02T20:42:45Z = 14:42:45 CST; parent ccfab4bf, tree
c6e3c276cbbeee8713cc7a530b5d7647315e6adf). All six focal
blobs SHA-verified by recomputation as git blob hashes
(sha1("blob <len>\0" + content); the GH_DECODE path adds a
trailing newline and plain-sha1 hashing does NOT match).
Remote Android main has since moved to c5522739 (merge
PR #8, URL→URI refactor) — the update files are byte-
identical there (same six blob SHAs in tree c1862abe), so
PR #8 touched none of this surface. Do NOT mirror PR #5
(group chat), PR #7 (map/radar/logo a11y), stream
reliability (4917ec97), PR #1 (5d46e3ea), or PR #2
(da320b7f) — later cycles' targets.

## 1. What landed (one bounded chunk)

- Self-update C ABI contract in
  `include/linkpoint_base.h` (§ SELF-UPDATE, +21 counted
  names, PROPOSED-ONLY): `LpReleaseAsset` /
  `LpReleaseInfo`, `LpUpdateUiState` (6 states —
  deliberately NO NeedsInstallPermission), 15 pure
  helpers + 6 session verbs. Pure, computed for real by
  the stub: `runFromVersion`, `installedRun`,
  digest-from-field (lower-cased, NOT hex-validated),
  asset suffix match + select (suffix is a PARAMETER —
  the trunk's `.apk` is not copied), `isUpdateAvailable`,
  `parseReleaseJson` (minimal JSON reader for exactly the
  release fields), auto-check throttle (6 h),
  download fraction/percent (clamped 0..1, 0 for unknown
  total), `verify_size`, state names, prefs defaults
  (last-check 0, skipped tag ""), per-platform latest URL
  (`Kaleaon/linkpoint-linux`, NEVER Android's). Session
  verbs (set last-check / set skipped tag, check auto /
  manual, download verify, install hand-off) fail
  honestly as `LP_NOT_LINKED`. SHA-256 file verification
  is real-.so only — no SHA-256 in the stub, same
  standing as the cycle-73 diagnostics fingerprint.
- `docs/U76-SELF-UPDATE-PARAMETERS.md` (new): trunk
  model, UpdateInfoTest vectors, Linux version rule
  (shell supplies package version + build code; local
  builds are run 0), asset suffix OPEN (no Linux release
  exists yet, no packaging format decided — AppImage /
  .deb / .tar.gz are candidates, not a decision),
  installer hand-off OPEN (no mechanism invented —
  package-manager / installer script / AppImage replace /
  open-in-file-manager are candidates), Qt 6 dialog +
  Settings-row spec (keyboard-first, Esc = Later never
  Skip, downloads not dismissible), QSettings keys,
  XDG cache download dir `~/.cache/linkpoint/updates/`,
  traps, divergence table, base follow-up, live legs
  L1–L5.
- `tools/cycle76_harness.cpp` (new, 123 checks) + stub
  extension + CMake target; `docs/LINUX-PARAMETERS.md`
  update note (cycle-76 line).
- Deliberately NOT declared: no FileProvider, no
  REQUEST_INSTALL_PACKAGES, no per-app install-permission
  detour, no unknown-sources settings intent (all
  Android-only); no download symbol (the download is a
  Qt shell operation — the base contract starts at
  parse/select and resumes at verify + hand-off); no
  `NeedsInstallPermission` state; no Linux asset suffix
  constant (unpinned — see §4 of the parameters doc).
- Base follow-up recorded (§9): the update surface lives
  in the trunk's `app/.../update/` package (app-side, not
  base commonMain) — a base commonMain claim is a
  base-side decision, not made here; base-seed untouched
  (U-67 in flight there; Session 2 flag blocks base-seed
  ops). No WORK-QUEUE claim.

## 2. Prior surfaces untouched

Login screen + start-location control + animesh + E-1 +
U-59 + E-3 + voice-gate + U-60 + eviction + camera +
camera-floater + light-fade + LOD-policy + LOD-UI +
retry-teleport + teleport-overlay + U-62 + E-3-remainder
+ U-64 + U-67 + U-68 + U-69 + U-74 + U-79 + E-4 + E-5 +
E-7 + spot-projector + spot-shadows + material + HUD +
diagnostics + i18n + language-section + layout-theme +
scope + script-dialogs + streaming + filament + AO +
photo-studio + omnifilter + U-51 + U-52 + U-54 + U-55 +
U-56 + U-57 + amblit + amblit wiring + ObjectMedia +
media-playback + voice-signaling + U-32 + XR seam +
SLurl + streaming-cache contracts untouched except for
the cycle-76 additions above; all 59 prior harnesses
re-run after the stub extension, still base_not_linked
as expected, zero compile warnings.

## 3. Harness results

- cycle76 harness compiles clean (g++ -std=c++17
  -Wall -Wextra, zero warnings) + runs, all 123 stub
  checks pass (U1 12, U2 10, U3 9, U4 13, U5 11, U6 28,
  U7 6, U8 14, U9 9, U10 5, U11 6). One compile error
  found in-cycle and fixed there: taking the address of
  a `make_release` rvalue in U5 — a named variable now
  holds the dev-build release; the stub was not at
  fault. U1/U2/U4/U5/U6/U8 reproduce the trunk's
  UpdateInfoTest vector-for-vector.
- Full re-run TOTAL 5323 [ok] across 60 harnesses
  (5200 cycle-75 baseline + 123 new; run-log diff vs
  cycle 75 shows cycle76_harness as the only added
  harness and no changed harness; every prior harness
  matches its baseline count exactly — voice_signaling
  132, object_media 64, u57 180, director 236,
  diagnostics 110, i18n 99, language_section 87, u32
  83, xr_seam 211, cycle74 88, cycle75 145; zero [FAIL]
  markers; run log at goal
  hidden_files/scratch-c76/run_all.log); local OpenSim
  answers on 127.0.0.1:9000 (HTTP 404 = grid listening;
  grid was UP at cycle start, no restore needed);
  nothing downloaded, /tmp harness binaries removed.

## 4. Live legs (not attempted — wait on the `.so` + Qt 6 + a real release)

- L1 (parse): live `GET .../linkpoint-linux/releases/
  latest` once the first Linux release ships.
- L2 (throttle): two launches inside 6 h → one network
  hit; manual check inside the window → hits anyway.
- L3 (skip): Skip this version → no popup on relaunch;
  a newer tag pops.
- L4 (download + verify): real release asset to
  `~/.cache/linkpoint/updates/`, size + SHA-256
  verified; corrupted download deletes the partial file
  and reports Failed. Joe-gated: downloading +
  installing a real release is not attempted without
  his go-ahead.
- L5 (hand-off): the decided hand-off mechanism (§5 of
  the parameters doc) installs the verified download
  over the running build with settings kept.
  All five wait on the `.so` link (+ Qt 6 for the widget
  legs, + the first Linux release for L1/L4/L5).

## 5. Not verified (pending, labelled in code and docs)

- Qt 6 build (no Qt 6 on VM) — the update dialog,
  downloading/failed dialogs and Settings row are
  specified in docs/U76-SELF-UPDATE-PARAMETERS.md, not
  built.
- Base `.so` link (no C ABI export yet — the header
  remains a documented target contract; the pure
  helpers run in the stub, the session verbs fail
  honestly).
- Live update legs L1–L5 wait on the `.so` (+ Qt 6 for
  the widget legs, + the first Linux release, + Joe's
  go-ahead for any real download/install).
- The Linux installable-asset suffix and installer
  hand-off mechanism are UNPINNED open decisions
  (parameters doc §4–§5), not invented here.
- The base commonMain claim for the update surface
  (recorded in docs/U76-SELF-UPDATE-PARAMETERS.md §9)
  is a base-side decision, not made here; base-seed
  untouched.
- animesh_harness.cpp still has NO CMake target
  (pre-existing since cycle 2, not fixed here).
- Disk: 54 GB free at cycle start and close — BELOW the
  55 GB floor throughout (no downloads anywhere until
  headroom returns or Joe calls it).
- Base-seed untouched (read-only reference only).

# Verification record — Linkpoint Linux, mirror cycle 77 (Dec 2, 2026)

Cycle 77 mirror target: confirmed L$ payment modal, PayPriceReply
support, and tappable balance notices, landed on
Kaleaon/Linkpoint-Android remote main a5a82c21 (Merge PR #3,
2026-12-02T20:56:51Z; "feat(payments): add confirmed L$ payment
modal, PayPriceReply support, and tappable balance notices").
All sixteen PR #3 files confirmed via the recursive commit
trees of a5a82c21 vs its first parent c5522739 (GitHub's own
tree listings, FULL SHAs — the merge commit's API file list
is truncated; the 10-file subset in the original brief is
INCOMPLETE): modal 0c47ef92bc796b4278e3504adf290aa6788b2b1f,
modal test 6ce57e76f70c2da6ab2bfdbf8d229b929af83bdf,
ViewerSession at target
5d3d157117f626810e842831d7205ec838239c86, Models.kt payment
model 9f8312b0b616de3491e619422c6509353a4ce3f7,
LindenPaymentTest bd1892289e0987044f0b3595778e2135eee08774,
Messages.kt f5b22335028e2fb6b23c98f0650585ef06921b4f, Wire.kt
9f3f8096e92b88c7cbd01cbc6624fb45035411dc, SceneStore.kt
2fa196f65501232ef94de8327e15f33390ca4e9d, MockGrid.kt
3bbe9c294277badeb4dd123bda1e840fa353d87d, ViewerHost.kt
a01a35fc4790f6e621acf9442d81a37f510ff590, AreaSearchPanel.kt
318d93336aa8afadb01c95501592b835d4705b16, InfoScreens.kt
f8d33ecfd4aa7ca8cdf4fa06191a540e55cce940, PeopleScreens.kt
70417e00359927ad89c99c9f3e3f3a2617b5660b, Root.kt
ca74065b5c05fa8adaab9e442ff08c4c590b6b48,
WorldActionSheet.kt b80af454c4b808419aab19e3bd62424fd39c3e59,
strings.xml 2a9437d90467d050795d31bf20c2bc95e71cc296. The
payment model types are ALL NEW in PR #3 — verified: parent
Models.kt (c5522739) is 689 lines with ZERO payment lines.
Read at a5a82c21 ONLY: Android remote head c665434c contains
PR #10's merge, which left DUPLICATE `names`/`requestedNames`
declarations in ViewerSession.kt :596-599 — the trunk core
does NOT compile at head.

## 1. What landed (one bounded chunk)

- L$ payment C ABI contract in `include/linkpoint_base.h`
  (§ LINDEN L$ PAYMENT, +43 counted names): 15 constants
  (wire numbers 161/162/311/313/314, TRANS_GIFT 5001 /
  TRANS_PAY_OBJECT 5008, PAY_HIDE -1 / PAY_DEFAULT -2,
  MAX_PAY_BUTTONS 4, MAX_DESCRIPTION_BYTES 254,
  MAX_NOTICES 100, REQUEST_TIMEOUT_MS 4000, MAX_DIGITS 9);
  5 enums (`LpPaymentStep` ENTRY/CONFIRM, `LpPaymentValidation`
  8 values, `LpPaymentDirection`, `LpPaymentStatus`,
  `LpPaymentSubmission`); 3 structs (`LpObjectPayPrice`,
  `LpPaymentNotice`, `LpPaymentSubmitResult`); 13 pure helpers
  computed for real by the stub (default/visible presets,
  custom allowed, suggested custom, is-payable, digit
  sanitize, positive-amount parse, draft amount, validate in
  trunk order, description sanitize, can-advance /
  can-transmit, validation message); 7 session verbs
  (request price, submit, refresh balance, balance, notices
  count/at, notice open) failing honestly as `LP_NOT_LINKED`.
  THE CONFIRM GATE lives in the ABI: `lp_payment_submit`
  with `confirmed == 0` returns `LP_ILLEGAL_STATE` and sends
  NOTHING — testable against the stub, before any link.
- `docs/PAYMENT-PARAMETERS.md` (new): trunk model, preset
  mapping table (§3), confirm-gate rule (§4), entry points
  translated to Linux (§5), Qt 6 dialog spec (§6), base
  follow-up (§9), live legs L1–L5 (§10).
- `tools/payment_harness.cpp` (new) + stub extension +
  CMake `payment_harness` target.
- Deliberately NOT declared: no single-tap payObject symbol
  (the trunk re-gated `payObject` through
  `submitConfirmedPayment` in PR #3 and removed the
  `WorldActionSheet` call site `session.payObject(`; the C ABI
  must not reintroduce an unconfirmed path), no raw
  MoneyTransferRequest builder (built inside
  `lp_payment_submit` only, after the gate), no live-transfer
  test symbol (real L$ is Joe-gated), no PayPriceReply decode
  symbol on the shell side (base-side), no device-id /
  password / balance-persistence symbol.

## 2. How it was verified

- `payment_harness` compiles clean (`g++ -std=c++17 -Wall
  -Wextra`, zero warnings) + runs, all 92 stub checks pass
  (P1 9, P2 4, P3 4, P4 9, P5 6, P6 9, P7 7, P8 13, P9 7,
  P10 9, P11 6, P12 9 — P1–P10 reproduce the trunk's
  LindenPaymentModalTest / LindenPaymentTest vectors
  vector-for-vector: vendor `[75, 150, 20]` custom hidden,
  tip jar `[25, 50, 100, 250]` prefilled "25", resident
  `[1, 5, 10, 20]`, core `[50, 100, 20]` / all-PAY_DEFAULT /
  locked, sanitize `"-12.5 L$" → "125"`, empty draft,
  ENTRY+Valid may NOT transmit, over-balance
  `InsufficientBalance(500, 501)`).
- Two harness errors caught in-cycle, both fixed in the
  harness (the stub was right): two P8 checks used `||`
  with a vacuous first operand that would have passed
  regardless — rewritten as direct assertions; a
  `-Wstringop-truncation` warning from `strncpy` of a
  36-char UUID — replaced with `memcpy` over the
  memset'd buffer (zero warnings now).
- One environment note: `/tmp/pay77` (fetched trunk blobs
  + harness binary) vanished between exec calls — /tmp is
  cleaned aggressively here; the harness binary was
  rebuilt in the same command that ran it, and the run log
  lives at goal hidden_files/scratch-c77/run_all.log.
- Full re-run TOTAL 5415 [ok] across 61 harnesses (5323
  cycle-76 baseline + 92 new; run-log diff vs cycle 76
  shows payment_harness as the only added harness and no
  changed harness; every prior harness matches its
  baseline count exactly — voice_signaling 132,
  object_media 64, u57 180, director 236, diagnostics 110,
  i18n 99, language_section 87, u32 83, xr_seam 211,
  cycle74 88, cycle75 145, cycle76 123; zero [FAIL]
  markers; run log at goal hidden_files/scratch-c77/
  run_all.log); local OpenSim answers on 127.0.0.1:9000
  (HTTP 404 = grid listening; grid was UP at cycle start,
  no restore needed); nothing downloaded, /tmp harness
  binaries removed.
- Base surface (local base-seed 9ab9dd4, read-only): the
  wire numbers exist (`Wire.kt`: RequestPayPrice 161,
  PayPriceReply 162, MoneyTransferRequest 311,
  MoneyBalanceRequest 313, MoneyBalanceReply 314) and
  `Messages.kt` builds `moneyTransferRequest` /
  `moneyBalanceRequest` — but there is NO
  `Incoming.PayPriceReply` decode, NO `requestPayPrice`
  builder, and NO `ObjectPayPrice` / `PaymentValidator` /
  `PaymentNotice` / `PaymentValidationResult` /
  `PaymentSubmissionResult` / `PaymentDirection` /
  `PaymentStatus` model types in commonMain. The payment
  model lives in the Android trunk core, not linkpoint-base.
  Recorded as the base follow-up in
  docs/PAYMENT-PARAMETERS.md §9; base-seed untouched.

## 3. Live legs (specified, not run)

- L1 vendor / L2 tip jar / L3 resident gift / L4 gates /
  L5 notices — see docs/PAYMENT-PARAMETERS.md §10. All
  five wait on the `.so` link (+ Qt 6 for the widget legs).
  L1–L3 move REAL L$ on the grid — Joe-gated; on the local
  OpenSim they move test L$ only, and only with his
  go-ahead for a live session.

## 4. What is still pending (honest, not faked)

- Qt 6 build (no Qt 6 on VM) — the payment dialog and the
  balance & payments dialog are specified in
  docs/PAYMENT-PARAMETERS.md §6, not built.
- Base `.so` link (no C ABI export yet — the header remains
  a documented target contract; the pure helpers run in the
  stub, the session verbs fail honestly, and the confirm
  gate itself is testable via `LP_ILLEGAL_STATE`).
- Base commonMain payment claim (§9 above): the model types
  + `PayPriceReply` decode + `requestPayPrice` builder must
  land in base before the `.so` can serve `lp_payment_*`.
- Live payment legs L1–L5 wait on the `.so` (+ Qt 6, +
  Joe's go-ahead for any real L$ movement).
- animesh_harness.cpp still has NO CMake target
  (pre-existing since cycle 2, not fixed here).
- Disk: 54 GB free at cycle start and close — BELOW the
  55 GB floor throughout (no downloads anywhere until
  headroom returns or Joe calls it).
- Base-seed untouched (read-only reference only).

# Verification record — Linkpoint Linux, mirror cycle 78 (Dec 2, 2026)

Cycle 78 mirror target: world HUD accessibility + input focus,
landed on Kaleaon/Linkpoint-Android remote main 8c719052f
(Merge PR #17, 2026-12-02T22:05:34Z; "fix(a11y,input): add
accessible WorldSurfaceView, single-pointer HUD/world controls,
and viewport-scoped key handling"). Full parity spec + vectors +
traps: mirror78-android-spec.md in the new-version goal's
hidden_files (S1–S18, V1–V18, T1–T13). Read at that merge ONLY:
Android remote head e71692c4 contains PR #10's merge, which
left DUPLICATE `names`/`requestedNames` declarations in
ViewerSession.kt — the trunk core does NOT compile at head.

RECOVERY: the cycle-78 Linux leg was interrupted mid-piece
with no final report and no commit. Its work stood stranded in
the working tree (local HEAD 5cc482d, remote head e8d25eaf):
MODIFIED CMakeLists.txt (+21), include/linkpoint_base.h (+947),
tools/linkpoint_base_stub.cpp (+1010); NEW
docs/WORLD-HUD-A11Y-PARAMETERS.md (391 lines) +
tools/world_hud_harness.cpp (771 lines). No STATE.md entry, no
VERIFICATION.md record, no LINUX-PARAMETERS.md line had been
written. Assessment on recovery: the piece was complete in
scope but UNVERIFIED — the harness had never been compiled or
run, and it carried real defects (below). This cycle finished
it: fixed the defects, verified, recorded, and pushed.

## 1. What landed (one bounded chunk)

- World HUD accessibility + input focus C ABI contract in
  include/linkpoint_base.h: LpWorldAction (24 actions, trunk
  declaration order) + LpWorldActionCategory, Qt::Key codes
  (NOT Android KeyEvent codes — the Linux shell reads Qt key
  events), LpWorldKeyChord + label/serialize/parse/match,
  LpWorldInputConfig + defaults (Standard SL desktop keys +
  twin-stick gamepad defaults, transcribed field-for-field)
  + serialize/parse (the `v=1` text form) + conflict search
  + with_*_binding (replace semantics), LpWorldAxesState +
  shapeAxis (radial deadzone + quadratic) + has_motion,
  LpWorldHudNode / LpWorldSceneNode + label builders (S3/S4),
  bounds expansion to ONE 48 dp minimum target (T1 — the
  trunk's 36 px HUD / 48 px split is not copied), node sort
  (top/24, left, -priority), virtual ids (S2/T2), tap rule
  (S10/T6), HUD geometry clamps (S18), step constants (S11),
  and the session verbs (focus gates, dispatch, config
  get/set, rebind capture, HUD virtual nodes / activate /
  tap, scene nodes) — all failing honestly as LP_NOT_LINKED
  until the base exports the ABI.
- docs/WORLD-HUD-A11Y-PARAMETERS.md (new; Qt 6 consumption:
  resizable desktop window, keyboard-first Tab/Enter/Esc,
  XDG config, AT-SPI notes; traps T1–T13; live legs L1–L7).
- tools/world_hud_harness.cpp (new; W1–W17, 189 checks) +
  stub extension (pure helpers computed for real, session
  verbs LP_NOT_LINKED) + CMake target + docs/LINUX-PARAMETERS.md
  cycle-78 line (per-account `# linkpoint-input-config v1`
  file under `~/.config/linkpoint/`).
- Deliberately NOT declared: no Filament implementation
  symbol, no symbol the base cannot supply yet (the header
  stays a documented target contract), no touch-strafe
  control (T3 gap, recorded not faked), no `nudgeHudOffset`
  (T10 dead code in the PR), no 28-bit ID mask (T2 — the
  contract uses a collision-free tag-above-bit-32 mapping:
  HUD 0x1_0000_0000, scene 0x2_0000_0000, full 32-bit local
  id), no plain-Tab binding (T13 — Tab/Shift+Tab can never
  be bound to a world action).

## 2. How it was verified

- RECOVERY DEFECTS FOUND AND FIXED (the stranded harness
  failed 6 of 189 on first run, plus 1 compile warning):
  (a) W7 serialize ×4 — the harness serialized into a
  1024-byte buffer, but the full defaults serialize to
  1248 bytes, so `lp_world_input_config_serialize`
  returned LP_INVALID_ARGUMENT and wrote nothing (the
  round-trip check then passed vacuously off the defaults).
  Fixed: harness buffer 1024 → 4096, and the header
  serialize comment now documents the 2048-byte minimum
  (worst case under 2048). (b) W13 virtual ids ×2 — the
  harness's first two checks expected the trunk's
  0x10000000|id / 0x20000000|id form, which contradicts
  the header's documented collision-free mapping AND the
  harness's own later check (0x10000001 → 0x110000001,
  which only the tag-above-bit-32 mapping gives). The
  stub was right; the two checks were corrected to
  0x100000065 / 0x200000065 and the harness header comment
  fixed to match. (c) Unused `buf2` variable removed —
  zero warnings now.
- world_hud harness compiles clean (g++ -std=c++17
  -Wall -Wextra, zero warnings) + runs, all 189 stub
  checks pass (W1 15, W2 19, W3 19, W4 7, W5 9, W6 14,
  W7 13, W8 7, W9 6, W10 5, W11 15, W12 27, W13 14,
  W14 6, W15 6, W16 7 — the scene-node + invalidate
  session verbs are checked inside W12; the harness header
  comment's "W17" is not a separate section)
- Full re-run TOTAL 5604 [ok] across 62 harnesses (5415
  cycle-77 baseline + 189 new; run-log diff vs cycle 77
  shows world_hud_harness as the only added harness and
  no changed harness; every prior harness matches its
  baseline count exactly — voice_signaling 132,
  object_media 64, u57 180, director 236, diagnostics
  110, i18n 99, language_section 87, u32 83, xr_seam 211,
  cycle74 88, cycle75 145, cycle76 123, payment 92;
  zero [FAIL] markers; run log at goal hidden_files/
  scratch-c78/run_all.log).
- Local OpenSim answers on 127.0.0.1:9000 (HTTP 404 =
  grid listening; grid was UP at cycle start, no restore
  needed); nothing downloaded, /tmp harness binaries
  removed.
- Disk: 53 GB free at cycle start and close — BELOW the
  55 GB floor throughout (no downloads anywhere until
  headroom returns or Joe calls it).

## 3. Live legs (specified, not run)

- L1–L7 in docs/WORLD-HUD-A11Y-PARAMETERS.md §13 (node
  labels/bounds live, focus gates, capture exemptions,
  HUD nodes live, activation live, pointer routing,
  D-pad/zoom live) — all wait on the `.so` (+ Qt 6, + a
  live session + the Filament 3D view).

## 4. What is still pending (honest, not faked)

- Qt 6 build (no Qt 6 on VM) — the D-pad, zoom/HUD-scale/
  fly controls, rebind dialog, live-region banner, and the
  `QAccessibleInterface` children are specified, not built.
- Base `.so` link (no C ABI export yet — the header remains
  a documented target contract; the pure helpers run in the
  stub, the session verbs fail honestly).
- Touch strafe control (T3 gap) — design decision owed;
  until then touch-only users cannot strafe.
- Live legs L1–L7 wait on the `.so` (+ Qt 6, + a live
  session).
- animesh_harness.cpp still has NO CMake target
  (pre-existing since cycle 2, not fixed here).
- Base-seed untouched (U-67 in flight there; read-only
  reference only).

# Verification record — Linkpoint Linux, mirror cycle 80 (Dec 2, 2026)

Cycle 80 mirror target: theme system re-verification / delta
mirror. Reference: Android trunk theme system at remote main
9caf359c ("fix(studio-takeover): restore CI/lint/guardrail
regressions from AI Studio push e71692c4, keep its new work"),
read in full via the GitHub API route (blob-sha-verified):
Palettes.kt (blob e90a24e0), LayoutPacks.kt (a8072abe),
ColorContrast.kt (47279c60), Theme.kt (eee4f31e),
AppearancePicker.kt (d313aaad), ThemeAndLayoutTest.kt
(f41be548), Prefs.kt (748f2763). Cross-check: Windows bridge
at linkpoint-pc remote 8cbce1f3 (Theme.kt e1155ef7,
docs/THEMING-PARITY.md f5a659c4).

## 1. What was re-verified (theme — VERIFIED-ALREADY, no drift)

- 24 shared palettes: ZERO diffs — names, light flags, notes,
  and all 23 x 24 = 552 token values verbatim identical
  between the Linux stub tables (cycle 35, from 4c7ea6f7) and
  Android 9caf359c (mechanically compared, not eyeballed).
- 6 landed layout-pack geometries: ZERO diffs — corners,
  border width, void flag, uppercase headers, spacing,
  letter spacing, headline weight, font classes (metro,
  lcars, art_deco/rule_rail, terminal, modern_glass/
  polished, press).
- Family partition for the 24: 5/5/4/10 (D-L-THEME-8),
  matching Android's family() rule.
- Contrast math (ColorContrast.kt): WCAG 4.5/3.0, 16-step
  binary search, 0.35 prefer-light threshold, same
  ensure / ensure-against-both / best-on-color shapes.
- LCARS void rule: pure-black bg 0xFF000000, surf
  0xFF0E0E14, surf2 0xFF1A1A24, light-palette ink swap
  0xFFF4F6FA / 0xFFC2C9D6 — matches Theme.kt forceVoid.
- Blend fractions pinned in the header match Theme.kt:
  priC void 0.72, sec containers 0.76/0.65, tert 0.78/0.68,
  err 0.84/0.72, outv void 0.55, surfLow 0.55, surfHighest
  0.08/0.10, surfDim light 0.06.
- Persistence: Prefs keys "palette" / "layout", defaults
  ink / polished (= design key modern_glass); unknown keys
  fall back at read time (D-L-THEME-2). Picker surface:
  AppearanceBottomSheet + SettingsScreen items; Linux
  params doc specifies Settings -> Appearance, theme.json
  v1 under ~/.config/linkpoint/.
- 1440e2c4 contrast values: aero pri 0xFF39B6F0 vs bg
  ratio 2.11, solarpunk pri 0xFF38B56A vs bg ratio 2.49 —
  present VERBATIM in both the current reference and the
  Linux contract. No delta: the >= 3.0 chrome floor is the
  builder's ensureMinContrast (already modelled), not a
  raw-token change. No PR #7 follow-up owed on token values.

## 2. Reference drift — 6 palettes LANDED, 2 packs CATCH-UP

Android 9caf359c ships MORE than the brief's 24 x 6 = 144:
30 palettes x 8 layout packs = 240 combinations
(ThemeAndLayoutTest asserts 30 / 8, originals preserved).
The additions arrived in Joe's Studio push e71692c4
(Dec 2, 16:42 CST) and were kept by 9caf359c. A parent
correction received after the first half of this cycle
pinned against 30 x 8 = 240, not 24 x 6: the 6 palettes
are theme-surface drift IN this cycle's scope.

- **6 new palettes LANDED in this cycle** (clean
  mechanical transcription — generator reproduced all
  24 existing stub token rows exactly, and the old
  FNV-1a 64 golden 0xCDC690D7C6412BBA exactly, before
  the new rows were generated): cyberv (Cyber Violet),
  phosphor (Phosphor Matrix), obsidian_copper (Obsidian
  Copper), celestial (Celestial Sapphire), frost (Nordic
  Frost, light), parchment (Parchment Warm, light).
  Family partition becomes 7/5/7/11 (TN 7 / CA 5 / DAY
  7 / MJ 11). New FNV-1a 64 over all 690 values:
  0x64C7E3554BD236A4. Files: include/linkpoint_base.h
  (LP_THEME_PALETTE_COUNT 24 -> 30, COMBINATION_COUNT
  216 -> 270, D-L-THEME-5/8, trunk-order list),
  tools/linkpoint_base_stub.cpp (6 defs + 6 token
  rows), tools/layout_theme_harness.cpp (expected
  table, family checks, spot checks, FNV golden,
  matrix 270), docs/LAYOUT-THEME-PARAMETERS.md
  (§1/§2/§3/§5/§8/§9).
- **2 new layout packs CATCH-UP, not landed:** orbital
  (Orbital HUD, ORBITAL_HUD, corners 14/20/26, border
  1, spacing 10, tracking 1.0, uppercase, BOLD) and
  compact (Compact Dock, COMPACT_DOCK, corners 6/10/14,
  border 0.75, spacing 8, tracking 0.2). Design defines
  exactly 9 packs (layout-variations.json) — orbital /
  compact have NO design-canonical identity, so landing
  them into the design-order table would invent design
  nav-model / corner / density / font-stack values, or
  restructure the table. Needs a design decision (a
  later cycle, all five platforms together — Linux must
  not run ahead alone). Exact values pinned in
  hidden_files/scratch-c80/ (Palettes.kt, LayoutPacks.kt,
  ThemeAndLayoutTest.kt as fetched at 9caf359c).
- **1440e2c4 enforcement trio — PR #7 follow-up, NOT
  landed:** commit 1440e2c4 (in the trunk, ancestor of
  9caf359c) changed NO palette values; it adds only the
  `onColorFor` matched on-colour mapping, status-token
  enforcement against the third surface surf2 /
  `surfaceContainerHigh` at 3.0, and the V4 test vectors
  (aero pri 2.11 / solarpunk pri 2.49 are RAW values;
  effective >= 3.0 comes from the scheme builder's
  ensureMinContrastAgainstBoth adjuster, already
  modelled). The Linux contract + harness keep the
  PRE-1440e2c4 builder model. Recorded, do NOT land
  (PR #7 is a later cycle's target).

## 3. What landed this cycle (two bounded chunks)

### 3a. [c79] fix — HUD node ordering

The secondary check found the cycle-78 HUD piece BACKWARDS
against the corrected [c79] spec (mirror78-android-spec.md
§9): the header and params doc said "link 1 first" / "root
prim first", but the trunk rule is `priority = (idx > 0 ?
10f : 0f) + frontViewZ` (HudRenderer.kt:247) — non-root
prims (+10) outrank the root within a row and in hit
resolution. The sort comparator itself was neutral (sorts
by -hit_priority); no symbol computed hit_priority at all.

- include/linkpoint_base.h: LP_WORLD_HUD_NON_ROOT_PRIORITY_BONUS
  10.0f; corrected the two "link 1 first" comments;
  new pure lp_world_hud_hit_priority(link_index,
  front_view_z, priority_out).
- tools/linkpoint_base_stub.cpp: the helper, computed for
  real (negative index / NULL out -> LP_INVALID_ARGUMENT).
- tools/world_hud_harness.cpp: new W17 section, 8 checks
  (bonus constant, root 0.5 / child 10.5 / child-zero 10.0
  / root-zero 0.0, both rejections, end-to-end sort:
  child outranks root despite lower front_view_z).
- docs/WORLD-HUD-A11Y-PARAMETERS.md: "root prim first" ->
  the +10 rule with the [c79] correction noted.
- No theme files touched in this chunk: the theme contract
  is verified, not re-landed. Base-seed untouched (U-67
  in flight).

### 3b. 6-palette landing (cycle-80 extension)

See §2. Header + stub + harness + params doc, as listed
there. The generator reproduced the 24 existing token
rows and the old FNV golden exactly before the new rows
were generated; the harness's FNV check now pins the
690-value table at 0x64C7E3554BD236A4. Matrix model
grows 216 -> 270 combinations (9 x 30), same 19 text +
8 chrome pair checks per combination, same
PRE-1440e2c4 builder model (the trio stays a PR #7
follow-up).

## 4. How it was verified

- Full harness suite re-run TWICE (pre-fix baseline, then
  post-fix): all 62 harnesses compile clean (g++
  -std=c++17 -Wall -Wextra, zero warnings) and run.
  Pre-fix TOTAL 5604 [ok], 0 [FAIL] — exactly the
  cycle-79 baseline. Post-fix TOTAL 5612 [ok], 0 [FAIL]
  (5604 + 8 new W17 checks); run-log diff vs the pre-fix
  run shows world_hud_harness as the only changed
  harness (189 -> 197 [ok]). Run logs:
  hidden_files/scratch-c80/run_all.log (post-fix) and
  run_all-prefix.log (pre-fix baseline).
- Full harness suite re-run a THIRD time after the
  6-palette landing (same saved runner, scratch-c74
  run_all.sh — its header/TOTAL lines differ in format
  only; per-harness lines identical): TOTAL 5672 [ok],
  0 [FAIL]; run-log diff vs the post-fix run shows
  layout_theme_harness as the ONLY changed harness
  (493 -> 553 [ok] = 48 per-palette loop checks for the
  6 new palettes + 12 spot checks; the matrix growth
  216 -> 270 combinations adds 1566 pair checks inside
  the harness's own counter — 8383 checks, 0 failures —
  not [ok] lines). The theme harness itself reports
  matrix 7830 pair checks over 270 combinations, 0
  failures, worst text 4.483 / worst chrome 2.984.
  Run log: hidden_files/scratch-c80/run_all-palettes.log.
- Theme comparison done mechanically (Python over the
  fetched trunk files vs the stub tables), not by eye:
  0 diffs across the 24 shared palettes and 6 landed
  pack geometries.
- Local OpenSim answers on 127.0.0.1:9000 (HTTP 404 =
  grid listening; grid was UP at cycle start, no restore
  needed); nothing downloaded, /tmp harness binaries
  removed.

## 5. What is still pending (honest, not faked)

- Qt 6 build (no Qt 6 on VM); base .so link (no C ABI
  export yet); live theme legs L1–L5 + live HUD legs L1–L7
  wait on the .so (+ Qt 6, + a live session).
- The 2-pack trunk-only delta (orbital / compact,
  section 2) is the next theme target — needs the design
  decision for trunk-only packs + all-five-platform
  landing. The 1440e2c4 enforcement trio (onColorFor,
  surf2, V4 vectors) is a PR #7 follow-up for a later
  cycle.
- animesh_harness.cpp still has NO CMake target
  (pre-existing since cycle 2, not fixed here).
- Base-seed untouched (U-67 in flight there; read-only
  reference only).
- Disk: 53 GB free at cycle start and close — BELOW the
  55 GB floor throughout (no downloads anywhere until
  headroom returns or Joe calls it).

# Verification record — mirror cycle 81, PR #7 + 1440e2c4 trio (Dec 2, 2026)

## 1. What landed this cycle (one bounded chunk)

- PR #7 a11y contract in `include/linkpoint_base.h` ("PR #7 map
  tile grid / radar spatial summary / logo & crystal
  accessibility + 1440e2c4 enforcement trio" section): map grid
  (`LP_MAP_GRID_CELLS` 5 / `LP_MAP_GRID_RADIUS` 2, "YOU" badge,
  `lp_map_grid_description`, `lp_map_grid_tiles` — row-major,
  row 0 north, centre flagged, x/y < 0 filtered);
  radar (`LpRadarAvatar`, `lp_radar_compass_bearing` full words,
  `lp_radar_summarize` — empty / count / nearest / bearing /
  "at current position", never invents a bearing or a distance);
  logo & crystal (`LpLogoVariant`, `lp_logo_should_animate`,
  `lp_crystal_is_reduced_motion`, `lp_logo_resolve_content_description`,
  `lp_logo_lockup_font_sizes_sp`, `lp_logo_scaled_text_px`,
  `lp_logo_lockup_text_colours`, `lp_crystal_loader_keyframe`
  — 2600 ms table, `LP_TELEPORT_HERO_MAX_GAP` 85.333336f);
  trio (`LpThemeAccentKind` / `LpThemeOnColors` /
  `lp_theme_on_color_for`, `lp_theme_status_token` — the exact
  statusToken chain).
- `tools/linkpoint_base_stub.cpp`: all pure helpers computed
  FOR REAL. No session verb in this section.
- `tools/pr7_a11y_harness.cpp` (new, CMake target added):
  152 stub checks, all PR #7 vectors transcribed from
  `MapRadarLogoAccessibilityTest.kt` (map description fallback
  + trim, 25-tile layout + (1,1) corner filter to 16, 8
  compass sectors + 4 boundary cases, radar summaries incl.
  solo 1-meter-South / overhead / unknown-self / 2D-self /
  negative-distance fallback, logo gates + description
  resolution + font-size clamps + 200% linearity, lockup
  colours, 6 loader keyframes, onColorFor all 9 kinds,
  status token incl. forest-ok chain equality + raw values
  aero 2.11 / solarpunk 2.49 STAND).
- `tools/layout_theme_harness.cpp`: model now enforces status
  tokens via `lp_theme_status_token` (three surfaces); matrix
  gains the V4 vectors (accent text, status vs surf2, chip
  90% alpha, 4 translucent surfaces, void accents) + the PR #7
  logo lockup (title/subtitle vs bg/surf) over all 270 combos.
- `docs/PR7-A11Y-PARAMETERS.md` (new): Qt 6 consumption for
  the grid / radar / logo / crystal / trio (QAccessible grid
  role, AT-SPI announcement, XDG reduced-motion setting,
  keyboard-first, live legs L-PR7-1–L-PR7-4).
- `docs/LAYOUT-THEME-PARAMETERS.md`: trio paragraph corrected
  from "NOT landed" to LANDED (cycle 81).

## 2. Base surface read (read-only, no base-seed change)

- PR #7 merge `ccfab4bf` (2026-12-02T20:41:23Z) + branch head
  `e7139666` fetched via the GitHub API (PAT route); all 7
  file patches saved to
  `hidden_files/scratch-c81/*.patch` and read in full.
- `MapTiles.around` pinned from `core/tools/MapTiles.kt` at
  the same tree (row-major, row 0 north, x/y < 0 filtered).
- 1440e2c4 diff fetched the same way (`1440-*.patch`): the
  statusToken chain is ensure-against-both then ensure vs
  surf2; onColorFor matches by value, translated to the enum
  form in C (documented, no value-equality ambiguity).
- No palette token value changed (cycle 80 verified the
  30x9=270 table verbatim); the 2-pack question (orbital /
  compact) stays catch-up, untouched, no values invented.

## 3. How it was verified

- `pr7_a11y_harness` compiles clean (g++ -std=c++17 -Wall
  -Wextra, zero warnings) + runs: 152/152 [ok], 0 FAIL. One
  self-caught test bug during the run (a "legible token"
  expectation used 0xFF006600 against forest's DARK surfaces,
  where it genuinely fails 3.0) — fixed the expectation to a
  bright token, not the code; re-ran green.
- `layout_theme_harness` compiles clean + runs: 553 [ok]
  (unchanged — V4 pairs are silent-counted like the rest of
  the matrix), 0 FAIL; matrix 13350 pair checks over 270
  combinations (was 7830), 0 failures, worst text 4.475 /
  worst chrome 2.983 (was 4.483 / 2.984 — the new V4/logo
  pairs include tighter cases, still above the 4.45/2.95
  test thresholds).
- Full suite re-run: TOTAL 5824 [ok] across 63 harnesses
  (5672 cycle-80 baseline + 152 new pr7), 0 [FAIL], all 63
  exits 0; per-harness counts match baselines exactly
  (world_hud 197, layout_theme 553, voice_signaling 132,
  object_media 64, u57 180, director 236, diagnostics 110,
  i18n 99, language_section 87, u32 83; login + animesh ran
  rc 0, base_not_linked, no [ok] format). Run log:
  hidden_files/scratch-c81/run_all.log.
- Local OpenSim answers on 127.0.0.1:9000 (HTTP 404 = grid
  listening; grid was UP at cycle start, no restore needed);
  nothing downloaded, /tmp harness binaries removed.

## 4. What is still pending (honest, not faked)

- Qt 6 build (no Qt 6 on VM); base .so link (no C ABI export
  yet); live PR #7 legs L-PR7-1–L-PR7-4 + live theme legs
  L1–L5 wait on the .so (+ Qt 6, + a live session).
- The 2-pack trunk-only delta (orbital / compact) is the next
  theme target — needs the design decision for trunk-only
  packs + all-five-platform landing.
- animesh_harness.cpp still has NO CMake target
  (pre-existing since cycle 2, not fixed here).
- Base-seed untouched (U-67 in flight there; read-only
  reference only).
- Disk: 53 GB free at cycle start and close — BELOW the
  55 GB floor throughout (no downloads anywhere until
  headroom returns or Joe calls it).

# Verification record — mirror cycle 82, PR #5 group chat / notices / offers (Dec 2, 2026)

## 1. What landed this cycle (one bounded chunk)

- PR #5 C ABI contract in `include/linkpoint_base.h` (+736 lines): `LP_IM_DIALOG_*`
  (all 24 trunk codes, with the base-name divergences noted: 18 SESSION_LEAVE vs
  SESSION_DROP, 22 LURE_USER vs REQUEST_TELEPORT), Low 237/238/386/389, bounds
  16/100/500/50/10000 ms, ICS 60/15/15 min; `LpPendingOffer` (4 kinds),
  `LpGroupChatEntry`, `LpGroupNotice` (+ `LpNoticeAttachmentState`), `LpGroupNoticeSummary`,
  `LpParsedInventoryOfferBucket`, `LpParsedGroupInvitationBucket`, `LpParsedGroupNotice`,
  `LpIcsEvent`; 13 pure helpers + 24 session verbs (see `docs/PR5-GROUP-CHAT-PARAMETERS.md`).
- `docs/PR5-GROUP-CHAT-PARAMETERS.md` (new): model, Qt 6 consumption (dock/panel layout,
  keyboard-first Tab/Enter/Esc, resizable window, XDG config), test vectors, traps,
  base divergence inventory + BF-1..BF-7, live legs L-PR5-1–L-PR5-5.
- `tools/pr5_group_harness.cpp` + stub extension + CMake target (new).
- Base-seed untouched. Login screen + start-location control + all 63 prior contracts
  untouched.

## 2. Base surface read (read-only, no base-seed change)

- PR #5's core half lives in the ANDROID TRUNK core, not linkpoint-base commonMain —
  verified by reading the merged diff (GitHub API, merge 0637ec86, saved as
  `scratch-c82/pr5.diff`); no WORK-QUEUE claim, no base work this cycle.
- CORRECTION: cycles 77–81 recorded PR #5 as "still unmerged". The GitHub API says
  merged: True, `merge_commit_sha` 0637ec86, merged 2026-12-02T20:37:27Z, and it is an
  ancestor of Android main. It had NEVER been mirrored to any shell before this cycle.
- Base ALREADY has the notice/offer surface (U-14/U-24), verified by direct read of
  local base-seed (read-only): `requestGroupNotices` / `requestGroupNotice` /
  `sendGroupNotice` / `setGroupAcceptNotices` / `respondToGroupNoticeAttachment`,
  `openGroupChat` / `sendGroupChat` / `leaveGroupChat`, `acceptGroupChatInvite` /
  `dismissGroupChatInvite`, `GroupNotice` / `GroupNoticeSummary` / `GroupChatSession` /
  `GroupChatInvite`, ChatterBox caps events, `ImDialog` (incl. SESSION_DROP = 18).
  The trunk-new pieces are BF-1..BF-7 (237/238 name request, 386 data-update request,
  16-session LRU bound, isolated groupChat map, attachmentState machine, bucket codecs,
  `Ics.fromGroupNotice`, ImDialog naming) — recorded as base follow-ups in
  `docs/PR5-GROUP-CHAT-PARAMETERS.md`, NOT claimed as landed.

## 3. How it was verified

- `pr5_group_harness` compiles clean (g++ -std=c++17 -Wall -Wextra, zero warnings)
  + runs: 152/152 [ok], 0 FAIL. One self-caught test bug during the run: a
  `looksLikeEvent` expectation used "meet at 8pm", which does NOT match the trunk's
  `\bpm\b` (no word boundary between "8" and "p") — fixed the expectation (added the
  spaced "8 pm" positive case), not the code; re-ran green.
- Full suite re-run: TOTAL 5976 [ok] across 64 harnesses (5824 cycle-81 baseline +
  152 new pr5), 0 [FAIL], all 64 exits 0; per-harness counts match baselines exactly
  (pr7 152, layout_theme 553, world_hud 197; login + animesh ran rc 0,
  base_not_linked, no [ok] format). The 23 "FAIL" strings in the log are the
  pre-existing expected `MacroOutcome.FAILED` enum values on [ok] lines plus the
  teleport retry-card status string — not failed checks. Run log:
  hidden_files/scratch-c82/run_all.log. Method note: the stub was compiled once to
  `/tmp/pr5run/stub.o` with the same flags (zero warnings) and each harness linked
  against it — identical translation units; the per-harness full recompile would
  have taken ~35 minutes at the observed ~33 s stub compile.
- Local OpenSim answers on 127.0.0.1:9000 (HTTP 404 = grid listening; grid was UP at
  cycle start, no restore needed); nothing downloaded, /tmp harness binaries removed.

## 4. What is still pending (honest, not faked)

- Qt 6 build (no Qt 6 on VM); base .so link (no C ABI export yet); live PR #5 legs
  L-PR5-1–L-PR5-5 wait on the .so (+ Qt 6, + a live session, + a group — Joe-gated).
- Base follow-ups BF-1..BF-7 (237/238, 386, LRU bound, isolated groupChat, destination
  rule, attachmentState, bucket codecs + Ics.fromGroupNotice) are the base sessions'
  work, not this repo's.
- The stub's .ics zone handling uses fixed PST (−8h) / PDT (−7h) offsets; the real
  export must resolve SLT via tzdb (a summer SLT vector is a real-.so check).
- animesh_harness.cpp still has NO CMake target (pre-existing since cycle 2, not
  fixed here).
- Base-seed untouched (U-67 in flight there; read-only reference only).
- Disk: 53 GB free at cycle start and close — BELOW the 55 GB floor throughout
  (no downloads anywhere until headroom returns or Joe calls it).

## Cycle 83 — PR #15 AISv3 inventory mutations + item actions (2026-12-02)

- Merge diff verified via the GitHub API (compare 03109733...e2a91ee2,
  merge_base == first parent 03109733): 20 files, +2961/-418. File list
  checked against the diff, never from the PR summary alone
  (cycle-78 lesson). PR #6 content EXCLUDED (s287 flag still pending —
  no PR #6 fetch/checkout/build/mirror). Full diff saved in
  hidden_files/scratch-c83/pr15.diff.
- Landed: PR #15 C ABI contract in include/linkpoint_base.h (+617 lines:
  cap + constants, HTTP method dispatch, AIS URL builders + id
  extraction, inventory-state helpers, action logic, notecard
  parse/encode, 11 session verbs); docs/PR15-INVENTORY-PARAMETERS.md
  (Qt 6 consumption, contract map, base divergence BF-PR15-1..BF-PR15-7,
  traps, live legs L-PR15-1–L-PR15-5); tools/pr15_inventory_harness.cpp
  + stub extension + CMake target.
- Pinned from the trunk diff + test goldens: AIS URL trimEnd('/') rule;
  PATCH {"name"} rename, MOVE + Destination move, DELETE .../children
  purge; 405/501-only unavailability; withFallback on
  AisCapabilityUnavailableException or AisHttpException 405/501; 63-char
  name cap (blank create -> "New Folder", blank rename -> error);
  typeDefault -1 merge preservation (Trash stays 14, Textures stays 0);
  Trash-first delete flow; protected = typeDefault != -1 or root;
  purge allowed on protected only for 14/16; notecard byte-exact parse
  (Text length = UTF-8 bytes, braceDepth <= 1, NUL strip, CRLF -> LF);
  MockGrid typeDefaults (Textures 0, Objects 6, Notecards 7, Calling
  Cards 2) + ViewerAsset notecard serve.
- Base divergence recorded (read-only read of local base-seed 9ab9dd4):
  base U-22 has NO rename/move/purge AIS verbs (updateItem/updateCategory
  + createLink instead; MOVE-verb shape explicitly removed as "a lineage
  invention"), a different fallback policy (routed vs routedIdempotent;
  moves NEVER routed), a different session surface (suspend-only, no
  Async pairs, 410 reconciliation the trunk lacks), none of the
  InventoryState helpers, no NotecardParser anywhere, an Http.request
  default that routes GET/POST only (Linux actual is libcurl — the JVM
  raw-socket fallback is NOT the Linux shape), and no purge/fetch/trash
  verbs. The contract pins the TRUNK shape; reconciliation is the base
  sessions' work.
- Self-caught test bugs fixed mid-run (expectations, not code): the
  multi-byte "Text length" is 85 UTF-8 bytes, not 84; the CRLF body
  "Line A\r\nLine B" is 14 bytes, not 13; the CRLF-empty wire length
  was hardcoded 46 (actual 44 — would have read out of bounds) and is
  now strlen-derived.
- Verified: pr15 harness compiles clean (g++ -std=c++17 -Wall -Wextra,
  zero warnings) + runs, all 201 stub checks pass (pure helpers computed
  for real; all 11 session verbs LP_NOT_LINKED). Full suite re-run:
  TOTAL 6177 [ok] across 65 harnesses (5976 cycle-82 baseline + 201
  new), 0 [FAIL], all 65 exits 0; per-harness counts match the cycle-82
  baseline exactly (pr5 152, pr7 152, layout_theme 553, world_hud 197;
  login + animesh ran rc 0, base_not_linked, no [ok] format). Run log:
  hidden_files/scratch-c83/run_all.log. Method note: the stub was
  compiled once to /tmp/pr15run/stub.o with the same flags (zero
  warnings) and each harness linked against it — identical translation
  units.
- Local OpenSim answers on 127.0.0.1:9000 (HTTP 404 = grid listening;
  grid was UP at cycle start, no restore needed); nothing downloaded,
  /tmp harness binaries removed.

### Still pending after cycle 83 (honest, not faked)

- Qt 6 build (no Qt 6 on VM); base .so link (no C ABI export yet); live
  PR #15 legs L-PR15-1–L-PR15-5 wait on the .so (+ Qt 6, + a live
  session; L-PR15-1 is the OpenSim UDP-fallback path, since OpenSim
  offers no InventoryAPIv3).
- Base follow-ups BF-PR15-1..BF-PR15-7 (AIS move/rename/purge verbs vs
  base U-22 updateItem/updateCategory; fallback policy; session
  surface; InventoryState helpers; NotecardParser; Http.request
  verb support; purge/fetch/trash verbs) are the base sessions' work,
  not this repo's.
- The stub's AIS id extractor scans JSON keys whole-body in trunk
  priority order; a body with BOTH a top-level category_id and an
  _embedded item_id would diverge from the trunk — no trunk golden
  covers it (real-.so check).
- The stub's clean_name takes 63 BYTES; the trunk takes 63 UTF-16
  units — ASCII-identical, a UTF-8 name cut mid-code-point is a
  real-.so check.
- animesh_harness.cpp still has NO CMake target (pre-existing since
  cycle 2, not fixed here).
- Base-seed untouched (U-67 in flight there; read-only reference only).
- Disk: 53 GB free at cycle start and close — BELOW the 55 GB floor
  throughout (no downloads anywhere until headroom returns or Joe
  calls it).

## Cycle 84 — PR #20 post-crash GitHub "Send bug report" popup (Dec 2, 2026)

Mirror target: PR #20 "feat(diagnostics): add post-crash GitHub
'Send bug report' popup on LoginScreen", merged on
Kaleaon/Linkpoint-Android main as 474f28cf8bf8b2d7f3ad2e35f20d81b4
ebbe272a (first parent d24b2cb3, second parent 9e4790be; 9 files,
+1338/-328). Merge diff read in full via the GitHub API route
this cycle (commit JSON + the 9 file patches, saved in the goal
hidden_files/scratch-c84/pr20.diff; the trunk-core
BugReportModels.kt at the merge also fetched via the contents
API and saved as BugReportModels-474f28cf.kt). PR #6 content
EXCLUDED — s287 flag still pending, no PR #6 fetch/checkout/
build.

- Landed: PR #20 C ABI contract in include/linkpoint_base.h
  (+420 lines: LP_DIAGNOSTICS_GITHUB_OWNER_REPO
  "Kaleaon/linkpoint-linux" + issues-new URL, 6500-char budget
  with 320 floor, issue-title caps 110/40, user-notes cap 2000,
  bug_unacknowledged_crash_id key; 5 pure helpers computed for
  real by the stub — RFC 3986 query encoding (space -> %20,
  '+' -> %2B), issue-title slice to 110 on a UTF-8 code-point
  boundary, issue-URL composition, the login popup decision
  verbatim from LoginCrashPromptLogic, the login "Send bug
  report" button label — + 8 session verbs failing honestly
  as LP_NOT_LINKED: tiered builder T1–T4, send-to-GitHub,
  manual send, dismiss/reopen, pending prompt,
  unacknowledged-crash id get/set_sync); docs/DIAGNOSTICS-
  POPUP-PARAMETERS.md (new; Qt 6 Linux parameters, builder
  tiers, live legs L-PR20-1–L-PR20-6, traps, base follow-ups
  BF-PR20-1..BF-PR20-4) + §11 pointer in
  docs/DIAGNOSTICS-PARAMETERS.md; tools/diagnostics_popup_
  harness.cpp + stub extension + CMake target.
- Pinned from the trunk diff: popup truth table (fatal/native
  show; network/renderer/non-fatal/user never; working/
  overlay/reviewed/dismissed/sent hide; FAILED still shows);
  dismiss/send clear prompt + unack id, never re-prompt
  across restarts; clipboard copy BEFORE the browser launch;
  blank manual summary -> "Bug report from Linkpoint
  v<version>"; severity labels verbatim ("Fatal Crash",
  "Native / ANR", "Renderer / Shader", "Network / Grid",
  "Non-Fatal Error", "User Report"); builder tiers T1–T4 with
  the stack/binary-search + body-fallback rules and the
  untruncated fullMarkdown; the builder golden as a real-.so
  expectation (short report URL shape + decoded title/body,
  no secrets; huge stack at budget 3500 -> truncated, URL <=
  3500, fences balanced, fullMarkdown keeps renderFrame_349).
- Deliberately NOT declared: no second report schema; no
  widened redactor (base-side gap); no dedupe verb (base-side);
  no handler-install symbol; no file-write symbol; no share /
  clipboard symbol (Qt shell code); no bot token, no Telegram
  symbol; no ActivityManager / historical-exit symbol (no
  Linux equivalent — signal handlers + queue reload are the
  equivalent); no 48 dp symbol (the 44 px floor already
  covers it); no OkHttp / Intent symbol.
- REPO TRANSLATION (deliberate, not a copy): every pre-filled
  issue URL targets Kaleaon/linkpoint-linux, never the
  trunk's Kaleaon/Linkpoint-Android — each model's reports
  go to its own repo.
- Base-seed untouched (U-67 in flight there; read-only
  reference only — the only base read this cycle was the
  trunk-core file fetched via the GitHub API, not the local
  base-seed clone). No WORK-QUEUE claim — PR #20's core half
  (GitHubBugReportBuilder + sanitizeReport caps) is a base
  follow-up (BF-PR20-1..BF-PR20-4), not a claim made here.
- One harness bug caught in-cycle (test-side, not stub):
  the "emoji at the cut" check indexed buf[113] for the
  emoji's last byte; the byte is at buf[112] with NUL at
  buf[113]. Expectation fixed, not the code.
- Verified: diagnostics_popup_harness compiles clean
  (g++ -std=c++17 -Wall -Wextra, zero warnings) + runs, all
  102 stub checks pass (pure helpers computed for real; all
  13 session-verb paths LP_NOT_LINKED or LP_INVALID_ARGUMENT
  as specified). Full suite re-run: TOTAL 6279 [ok] across 66
  harnesses (6177 cycle-83 baseline + 102 new), 0 [FAIL], all
  66 exits 0; per-harness counts match the cycle-83 baseline
  exactly (diagnostics 110, pr15 201, voice_signaling 132,
  object_media 64, u57 180, director 236, i18n 99,
  language_section 87, u32 83, xr_seam 211; login + animesh ran
  rc 0, base_not_linked, no [ok] format). Run log:
  hidden_files/scratch-c84/run_all.log (method note: stub
  compiled once to /tmp/c84run/stub.o, each harness linked
  against it). Local OpenSim answers on 127.0.0.1:9000 (HTTP
  404 = grid listening; grid was UP at cycle start, no
  restore needed); nothing downloaded, /tmp harness binaries
  removed.

### Still pending after cycle 84 (honest, not faked)

- Qt 6 build (no Qt 6 on VM); base .so link (no C ABI export
  yet); live PR #20 legs L-PR20-1–L-PR20-6 wait on the .so
  (+ Qt 6, + a live session, + a browser/xdg-open for the
  launch legs).
- Base follow-ups BF-PR20-1..BF-PR20-4 (GitHubBugReportBuilder
  + sanitizeReport caps in commonMain; sanitizer widening;
  dedupe by fingerprint; platform label for the builder's
  Environment section) are the base sessions' work, not this
  repo's.
- The stub's issue-title slice cuts on a UTF-8 code-point
  boundary; the trunk's safeSlice cuts on a UTF-16 surrogate-
  pair boundary — identical for all valid UTF-8, but a
  lone-surrogate input (impossible in valid UTF-8 text) is a
  real-.so check.
- animesh_harness.cpp still has NO CMake target (pre-existing
  since cycle 2, not fixed here).
- Base-seed untouched (U-67 in flight there; read-only
  reference only).
- Disk: 53 GB free at cycle start and close — BELOW the 55 GB
  floor throughout (no downloads anywhere until headroom
  returns or Joe calls it).

## Cycle 85 — Killer Frost water prims, render-decision half (Dec 2, 2026)

Mirror target: the Killer Frost water-prims render-decision half,
landed on Kaleaon/Linkpoint-Android remote main 0fb524a8
(commit 0fb524a8f02df3c08520afb84b7bda44a147d68b, parent 474f28cf,
tree 2e574e9c, committed 2026-12-03T02:46:33Z; 2 files +443/-0:
WaterPrimRender.kt +254, WaterPrimRenderTest.kt +189;
WaterPrimRenderTest 13/13). The marker detection + description
parser half is v2.0.0.53 (commit d24b2cb3, WaterPrim.kt). Both
files read in full via the GitHub API route this cycle (saved in
goal hidden_files/scratch-c85/: WaterPrimRender-0fb524a8.kt,
WaterPrimRenderTest-0fb524a8.kt, WaterPrim-d24b2cb3.kt);
Env.DEFAULT_WATER pinned from Environment.kt at the same ref
(also saved). PR #6 content EXCLUDED — s287 flag still pending,
no PR #6 fetch/checkout/build. NEW-VERSION-DESIGN.md carries NO
water-prims treatment — the trunk files + studio-plan/
water-prims-format.md §4 (as cited by the commit) are the design
truth for this surface.

- Landed: water-prims C ABI contract in include/linkpoint_base.h
  (+618 lines: LpWaterPrimDisplacerCut / LpWaterPrimRefractionMode /
  LpPrimParams (17 fields) / LpWaterPrimSettings (all 23 parser
  fields with has_* flags) / LpWaterPrimEepWater /
  LpWaterPrimParams (resolved) / LpWaterPrimPlanKind /
  LpWaterPrimPlan (surface faces capped at 64 with a truncation
  flag, waterLevel, finite-box flag + world AABB, flexible flag,
  displacer cut + wake); 14 pure helpers computed for real by
  the stub — marker test, surface-face test, clarity/fog-density
  formulas, untortured-box + yaw-only tests, the full description
  parser (every key + clamp + bad-value rule), face-0 rgb/clarity
  reads, DEFAULT_WATER filler, description-over-EEP resolution —
  + plan_for and the 8 tracker verbs failing honestly as
  LP_NOT_LINKED / NULL / -1); docs/WATER-PRIMS-PARAMETERS.md
  (new; parser table, render decision, resolution, tracker,
  trunk test vectors, Qt 6 consumption, live legs L-WP-1–L-WP-7,
  traps); tools/water_prim_harness.cpp + stub extension + CMake
  target.
- Pinned from the trunk files: the marker is exactly one U+2800
  (trimmed); surface is scaled-normal z > 0.5 STRICTLY; clarity
  max((25-25a)/2, 0.05) with the 0.05 floor; fog density
  -1/(clarity*ln 0.98); the untortured-box 17-field test and the
  yaw-only 1e-4 epsilon; every parser clamp (k [0,10], u [0,20],
  n [0,10], w/v [-20,20], r [0,1], a/b [0,3], l [-0.5,0.5], D
  [0.1,50], P [0,1], W [0.1,50], O mod 360, T [0,1], S [0,4], C
  [0,10], V/Y/U 0/1 only; zero UUID rejected); later tokens win;
  removed c/f/t/q keys ignored; displacer "d xp k2.5" -> PRIMS +
  wake 2.5, bare "d" -> BOTH + no wake; description-over-EEP with
  face-0 colour/clarity; Env.DEFAULT_WATER (fogMod 0.25,
  fresnelScale 0.3999, fresnelOffset 0.5, scaleAbove 0.0299,
  scaleBelow 0.2, blur 0.04, normalScale (1.75,1.75,1.75), wave1
  (1.04999,-0.42), wave2 (1.10999,-1.16), normalMap
  822ded49-9a6c-f61c-cb89-6df54f42cdf4); the 13 trunk test vectors
  recorded as real-.so expectations (box face 0 / level 30.5 /
  bounds (9,18,29.5)-(11,22,30.5); 45 deg yaw widened AABB;
  30 deg pitch water-but-not-finite; cylinder not finite; flat
  wide box level 30.05).
- Deliberately NOT declared: no Filament implementation, no live
  water draw, no water-material symbol (renderer remainder, next
  chunk — still owed on Android itself); no camera-inside/
  underwater symbol (stays with the underwater renderer work);
  no LlMesh->PrimMesh conversion symbol (base follow-up —
  mesh/sculpt prims are NotWater until it lands); no flexi-deform
  symbol; no description-fetch symbol (the tracker only reports
  Fetch/Clear; the session owns the RequestObjectPropertiesFamily
  send); no hover-text setter; no EEP Water fetch symbol (the
  shell passes EEP values in as LpWaterPrimEepWater); no per-prim
  underwater-program symbol; no Qt symbol.
- One C-side strictness note, recorded not hidden: the stub's
  float parser rejects hex floats ("0x10") and nan/inf, matching
  Kotlin's toFloatOrNull + takeIf-finite; a plain strtof would
  have accepted the hex form. The harness pins it ("hex float
  0x10 is rejected, not 16").
- Base-seed untouched (U-67 in flight there; Session 2 flag
  blocks base-seed ops; the base C ABI export is base sessions'
  work, not this repo's). No WORK-QUEUE claim — the water-prims
  core half is already in Android remote main.
- Verified: water_prim_harness compiles clean (g++ -std=c++17
  -Wall -Wextra, zero warnings) + runs, all 120 stub checks
  pass (P1 marker 12, P2 surface 6, P3 clarity 7, P4 fog
  density 5, P5 untortured 12, P6 yaw-only 7, P7 parser 44, P8
  face-0 6, P9 resolve + defaults 10, P10 plan_for 3, P11
  tracker 8).
  Full suite re-run: TOTAL 6399 [ok] across 67 harnesses (6279
  cycle-84 baseline + 120 new), 0 [FAIL] markers, all 67 exits
  0; per-harness counts match the cycle-84 baseline exactly
  (diagnostics_popup 102, pr15 201, voice_signaling 132,
  object_media 64, u57 180, director 236, i18n 99,
  language_section 87, u32 83, xr_seam 211, world_hud 197;
  login + animesh ran rc 0, base_not_linked, no [ok] format;
  the "FAIL" substrings in this run's log are expected enum
  words on [ok] lines — macro FAILED, teleport FAILED,
  media-playback FAILED — not failed checks, and the cycle-84
  log counted them the same way). Run log:
  hidden_files/scratch-c85/run_all.log (method note: stub
  compiled once to /tmp/c85run/stub.o, each harness linked
  against it). Local OpenSim answers on 127.0.0.1:9000 (HTTP
  404 = grid listening; grid was UP at cycle start, no
  restore needed); nothing downloaded, /tmp harness binaries
  removed.

### Still pending after cycle 85 (honest, not faked)

- Qt 6 build (no Qt 6 on VM); base .so link (no C ABI export
  yet); live water-prims legs L-WP-1–L-WP-7 wait on the .so
  (+ Qt 6 + the Filament draw chunk for L-WP-7, + a live
  session with scripted water prims).
- The renderer draw (hide the marked prim's faces, draw water
  on the surface faces at waterLevel, finite-box side walls)
  is the next chunk — specified, not built; still owed on
  Android itself.
- The LlMesh->PrimMesh supply is a base follow-up; mesh/sculpt
  prims stay NotWater until it lands. Camera-inside parity
  stays with the underwater renderer work.
- animesh_harness.cpp still has NO CMake target (pre-existing
  since cycle 2, not fixed here).
- Base-seed untouched (U-67 in flight there; read-only
  reference only).
- Disk: 53 GB free at cycle start and close — BELOW the 55 GB
  floor throughout (no downloads anywhere until headroom
  returns or Joe calls it).

# Verification record — mirror cycle 86, PR #18 payment post-merge regressions (Dec 2, 2026)

- Landed: PR #18 C ABI contract in include/linkpoint_base.h
  (+288 lines: LP_PAYMENT_NIL_UUID, LP_PAYMENT_MSG_REQUEST_
  OBJECT_PROPERTIES_FAMILY 5 / LP_PAYMENT_MSG_OBJECT_
  PROPERTIES_FAMILY 10, LpPaymentOwnerKind (AGENT/GROUP/
  UNKNOWN), lp_payment_pay_target_owner_id,
  lp_payment_group_owner_label,
  lp_payment_owner_group_decision (pure, computed for real
  by the stub) + lp_payment_known_object_owner_name and
  lp_payment_object_is_group_owned (session verbs, failing
  honestly as LP_NOT_LINKED / LP_INVALID_ARGUMENT on NULL
  args); docs/PR18-PAYMENT-GROUP-PARAMETERS.md (new; delta,
  trunk pinning, Qt 6 consumption, traps, base follow-ups
  BF-PR18-1..BF-PR18-3, live legs L-PR18-1–L-PR18-4);
  tools/pr18_payment_group_harness.cpp + stub extension +
  CMake target. Also corrected in place: the cycle-77
  lp_payment_request_price doc line and
  docs/PAYMENT-PARAMETERS.md §1 (Medium 5 -> Medium 10, not
  Medium 9) + a §9 pointer to the PR #18 base follow-ups.
- Pinned from the trunk at merge 15ea10ce (full diff read via
  the GitHub API, saved in hidden_files/scratch-c86/pr18.diff;
  ViewerSession.kt 70819b6b + Messages.kt 089b730a fetched via
  the API and saved in scratch-c86): WorldActionSheet :419
  zero-UUID pay-target fallback; ObjectProperties arm
  missingGroups + remove-on-valid-owner +
  requestGroupNames(distinct) BEFORE requestNames;
  ObjectUpdate arm requestGroupNames(listOf(groupId));
  requestGroupNames nil-filter + known/requested dedup +
  chunked(50) via Messages.uuidGroupNameRequest (require
  1..255, Low 237; reply Low 238); knownObjectOwnerName
  objectId-keyed group-owned test + resolveGroupNameOrNull
  (cache first, then _groups; blank/"—" rejected) +
  "Group-owned" fallback; the trunk test vector (nil owner +
  group -> "Group-owned", then UUIDGroupNameReply "Creators
  Guild" -> "Creators Guild (Group)").
- CORRECTION recorded, not hidden: the cycle-86 brief's premise
  that base "already has UUIDGroupNameRequest Low 237/238 per
  cycle 82 B82-4" is WRONG. Cycle 82's BF-1 said the opposite,
  and a read-only check of local base-seed 9ab9dd4 this cycle
  confirms it (no 237/238 in base Wire.kt, no
  uuidGroupNameRequest builder, no UuidGroupNames incoming).
  The trunk's requestGroupNames call therefore does NOT match
  any base spelling — there is no base spelling to match.
  Recorded as BF-PR18-1 in the parameters doc.
- One self-caught test bug fixed mid-run: the "truthy nil
  flags" check passed (2, 7) — both truthy means BOTH nil,
  which decides UNKNOWN, not GROUP. Expectation fixed to
  (2, 0) -> GROUP; the stub was right.
- Base-seed untouched (U-67 in flight there; Session 2 flag
  blocks base-seed ops; the base C ABI export is base
  sessions' work, not this repo's). No WORK-QUEUE claim —
  the PR #18 core half is already in Android remote main.
  PR #6 content NOT fetched/checked out/read in any form
  (s287 flag); PR #12 and PR #19 NOT mirrored this cycle.
- Verified: pr18_payment_group_harness compiles clean
  (g++ -std=c++17 -Wall -Wextra, zero warnings) + runs, all
  51 stub checks pass (R1 pay-target 10, R2 label 10, R3
  decision 8, R4 Medium/chunk 4, R5 trunk test 11, R6 session
  verbs 8).
  Full suite re-run: TOTAL 6450 [ok] across 68 harnesses (6399
  cycle-85 baseline + 51 new), 0 [FAIL] markers, all 68 exits
  0; per-harness counts match the cycle-85 baseline exactly
  (payment 92, pr5_group 152, pr15 201, diagnostics_popup 102,
  voice_signaling 132, object_media 64, u57 180, director 236,
  i18n 99, language_section 87, u32 83, xr_seam 211, world_hud
  197, water_prim 120; login + animesh ran rc 0,
  base_not_linked, no [ok] format; the "FAIL" substrings in
  this run's log are expected enum words on [ok] lines —
  macro FAILED, teleport FAILED, media-playback FAILED — not
  failed checks, and the cycle-85 log counted them the same
  way). Run log: hidden_files/scratch-c86/run_all.log
  (method note: stub compiled once to /tmp/c86run/stub.o,
  each harness linked against it). Local OpenSim answers on
  127.0.0.1:9000 (HTTP 404 = grid listening; grid was UP at
  cycle start, no restore needed); nothing downloaded, /tmp
  harness binaries removed.

### Still pending after cycle 86 (honest, not faked)

- Qt 6 build (no Qt 6 on VM); base .so link (no C ABI export
  yet); live PR #18 legs L-PR18-1–L-PR18-4 wait on the .so
  (+ Qt 6 + a live session with a group-owned object).
- Base follow-ups BF-PR18-1..BF-PR18-3 are the base sessions'
  work (237/238 + UuidGroupNames decode, group-owned
  bookkeeping, payment model). The header stays a documented
  target contract until the export lands.
- animesh_harness.cpp still has NO CMake target (pre-existing
  since cycle 2, not fixed here).
- Base-seed untouched (U-67 in flight there; read-only
  reference only).
- Disk: 53 GB free at cycle start and close — BELOW the 55 GB
  floor throughout (no downloads anywhere until headroom
  returns or Joe calls it).

# Verification record — mirror cycle 87, Killer Frost water prims draw half (Dec 2, 2026)

- Landed: water-prims DRAW-half C ABI contract in
  include/linkpoint_base.h (+557/-26 lines across the file:
  the new cycle-87 draw section — LpWaterPrimWaveTables,
  lp_water_prim_wave_tables, lp_water_prim_sculpt_is_not_water,
  lp_water_prim_footprint_vertex, lp_water_prim_footprint_bounds,
  lp_water_prim_draw_index_guard,
  lp_water_prim_rotate_wave_direction,
  lp_water_prim_surface_footprint, LpWaterPrimDrawEntry /
  LpWaterPrimDrawFrame / LpWaterPrimDrawSet,
  lp_water_prim_draw_create/destroy/sync/count/is_hidden —
  plus the cycle-85 corrections the draw half forces: the
  sculpt gate widened from MESH-kind-only to ANY sculpt
  (D1/F85-3 answered), lp_water_prim_plan_for's parameter
  renamed is_mesh_sculpt -> has_sculpt, and the "draw still
  owed" notes re-pointed at the cycle-87 section);
  docs/WATER-PRIMS-DRAW-PARAMETERS.md (new; delta, trunk
  pinning, uniform table, Qt 6 consumption, traps, base
  follow-ups BF-WPD-1..BF-WPD-5, live legs L-WPD-1–L-WPD-7);
  tools/water_draw_harness.cpp + stub extension + CMake
  target. Also corrected in place: docs/WATER-PRIMS-
  PARAMETERS.md §8 first bullet + L-WP-7 (the draw half is
  now contracted; side walls still pending).
- Pinned from the trunk at commit 7e523fd1 (full diff read via
  the GitHub API, saved in hidden_files/scratch-c87/
  draw-half.diff; Math.kt at 7e523fd1 saved as
  Math-7e523fd1.kt for the Quat.rotate pinning):
  WaterPrimRenderer.sync keep set (skip null objectId /
  indexCount 0 or > 65535, USHORT), create (WATER_WAVES
  tables, white normal-map placeholder, uUseEnvironmentMap
  0, de-indexed USHORT 0..indexCount-1, culling/shadows
  off), footprintBounds (centre + half-extents, halfZ 1),
  updateUniforms (atmosphere block + face-0 fog colour /
  clarity fog density + fresnel + light + raised sun/moon
  ambient + camera/time/pixelAngle + uWaterHeight +
  yaw-rotated wave dirs + normal scale + normal map
  applied-id gated + glint trio);
  WorldRenderer.syncWaterPrims (before the candidate loop,
  skip avatar/sculpt/attachment/null-transform, child
  prims via linkset chain, hidden set via
  INVISIBLE_APPEARANCE with the sentinel reset,
  WorldStats.waterPrims); EnvironmentRenderer.
  setAtmosphereUniforms lifted to top-level internal (the
  same 13 uniforms for sky/cloud/region water/prim water);
  planFor sculpt gate widened; surfaceFootprint (de-indexed
  triangle soup, z = 0, empty indices fall back to vertex
  order); the 4 new trunk test vectors (box footprint
  x [9,11] / y [18,22] at z 0; yawed x [8,12] / y [19,21];
  sculpt type 1 and mesh type 5 both NotWater).
- CORRECTION recorded, not hidden: the brief's "finite-box
  side walls" is NOT in commit 7e523fd1 — the commit message
  says so by design (water.mat flattens z; the walls need
  their own material). The plan still carries is_finite_box
  + box_bounds, but nothing draws the walls yet. Recorded
  as BF-WPD-3 in the parameters doc; the draw half is
  landed WITHOUT the walls, not with them.
- Base-seed untouched (U-67 in flight there; Session 2 flag
  blocks base-seed ops; the base C ABI export is base
  sessions' work, not this repo's). No WORK-QUEUE claim —
  the draw half's core change lives in the Android trunk
  core, not linkpoint-base commonMain. PR #6 content NOT
  fetched/checked out/read in any form (s287 flag); PR #12
  and PR #19 NOT mirrored this cycle.
- Verified: water_draw_harness compiles clean
  (g++ -std=c++17 -Wall -Wextra, zero warnings) + runs, all
  47 stub checks pass (D1 sculpt gate 2, D2 footprint
  vertex 9, D3 footprint bounds 5, D4 index guard 6, D5
  wave-dir rotation 7, D6 wave tables 7, D7 footprint
  session verb 4, D8 draw set 7); the cycle-85
  water_prim_harness still passes (120) after the
  has_sculpt rename.
  Full suite re-run: TOTAL 6497 [ok] across 69 harnesses
  (6450 cycle-86 baseline + 47 new), 0 [FAIL] markers, all
  69 exits 0; per-harness counts match the cycle-86 baseline
  exactly (water_prim 120, pr18_payment_group 51, payment
  92, pr5_group 152, pr15 201, diagnostics_popup 102,
  voice_signaling 132, object_media 64, u57 180, director
  236, i18n 99, language_section 87, u32 83, xr_seam 211,
  world_hud 197; login + animesh ran rc 0,
  base_not_linked, no [ok] format; the "FAIL" substrings in
  this run's log are expected enum words on [ok] lines —
  macro FAILED, teleport FAILED, media-playback FAILED — not
  failed checks, and the cycle-86 log counted them the same
  way). Run log: hidden_files/scratch-c87/run_all.log
  (method note: stub compiled once to /tmp/c87run/stub.o,
  each harness linked against it). Local OpenSim answers on
  127.0.0.1:9000 (HTTP 404 = grid listening; grid was UP at
  cycle start and close, no restore needed); nothing
  downloaded, /tmp harness binaries removed.

### Still pending after cycle 87 (honest, not faked)

- Qt 6 build (no Qt 6 on VM); base .so link (no C ABI export
  yet); live water-prims draw legs L-WPD-1–L-WPD-6 wait on
  the .so (+ Qt 6 + the Filament 3D view + a live session
  with scripted water prims); L-WPD-7 (finite-box side
  walls) waits on BF-WPD-3 on the trunk first.
- Base follow-ups BF-WPD-1..BF-WPD-5 are the base sessions'
  work (draw-half export, LlMesh→PrimMesh, side-wall
  material, displacer cuts, cubemap bind + underwater
  variant). The header stays a documented target contract
  until the export lands.
- animesh_harness.cpp still has NO CMake target (pre-existing
  since cycle 2, not fixed here).
- Base-seed untouched (U-67 in flight there; read-only
  reference only).
- Disk: 53 GB free at cycle start and close — BELOW the 55 GB
  floor throughout (no downloads anywhere until headroom
  returns or Joe calls it).

# Verification record — mirror cycle 88, Killer Frost water prims finite-box side walls (Dec 2, 2026)

- Landed: finite-box side-walls C ABI contract in
  include/linkpoint_base.h (+334/-~17 lines across the file:
  the new cycle-88 wall section — LpWaterPrimWallGeometry,
  LP_WATER_PRIM_WALL_MAX_VERTICES 24,
  lp_water_prim_wall_geometry_from_bounds (pure),
  lp_water_prim_wall_geometry (session verb),
  lp_water_prim_wall_fog_ks (pure) — plus
  `wall_alpha` added to LpWaterPrimParams (face-0 alpha),
  the `wall_*` fields added to LpWaterPrimDrawEntry, the
  wall reconciliation documented on
  lp_water_prim_draw_sync, and the cycle-87 "no side-wall
  symbol" bullet struck with a pointer to the new section);
  docs/WATER-WALL-PARAMETERS.md (new; delta, trunk pinning,
  wall + fog uniform tables, Qt 6 consumption, traps, base
  follow-ups, live leg L-WPD-7); tools/water_wall_harness.cpp
  + stub extension + CMake target. Also updated in place:
  docs/WATER-PRIMS-DRAW-PARAMETERS.md BF-WPD-3 (trunk half
  DONE by b8e4fb27; base-export half still owed) and L-WPD-7
  (UNBLOCKED — leg defined in the wall doc, §7).
- Pinned from the trunk at commit b8e4fb27 (full diff read via
  the GitHub API, saved in hidden_files/scratch-c88/
  walls.diff; compare 7e523fd1...b8e4fb27, ahead 1, behind 0,
  5 files, +329/-14): WaterPrimRender.wallGeometry (local
  bounds, NOT the world AABB; bottom = worldPosition.z +
  localBounds[2] * scale.z; top = water level; outward
  normals; 0..1 UVs; wall order y=min, y=max, x=max, x=min
  → normals -Y,+Y,+X,-X; degenerate skips 1e-12 / 1e-6;
  mirrored box bottom >= level → empty),
  ResolvedWaterParams.wallAlpha = face-0 alpha,
  WaterPrimRenderer.syncWall (create on first walls sync,
  rebuild on position change, destroy on empty / with the
  prim; prim_blend entity, uColor face-0 RGB + wallAlpha,
  uGlow 0, uFullbright 0, uUseTexture 0, uUvXform 1,1,0,0,
  uRotation 0, white texture, live lighting, culling /
  shadows off), Materials.applyPrimWaterFog (prim's OWN
  water: face-0 fog colour, clarity density, water level;
  fogKS 1 / max(lightDir.z, 0.3), llsettingsvo.cpp:1123),
  WorldRenderer (walls per entry + sync takes Lighting).
  The 5 new trunk test vectors are reproduced in the
  harness: boxWallsSpanBottomToLevel (24 verts, z
  [29.5,30.5], x [9,11], y [18,22]), yawRotatedBoxWalls
  FollowTheBoxNotTheAabb (45° yaw, every vertex on local
  x = ±1 or y = ±2 after rotate-back), pitchedBoxHasNoWalls
  (Quat(0.25881905,0,0,0.9659258) → 0), cylinderHasNoWalls
  (profileCurve 0 → 0), wallAlphaComesFromFaceZero (RGBA
  (0.2,0.4,0.6,0.5) → wallAlpha 0.5).
- Verified: water_wall_harness compiles clean (g++
  -std=c++17 -Wall -Wextra, zero warnings — one strncpy
  truncation warning found on first compile and fixed with
  an explicit memcpy + NUL) + runs, all 38 stub checks pass
  (D1 identity box 12, D2 yaw 5, D3 no-walls 5, D4 fogKS 6,
  D5 session verb 3, D6 draw sync + wallAlpha 7); full suite
  re-run with the fixed cycle-87 runner (no per-cycle script
  created): TOTAL 6535 [ok] across 70 harnesses (6497
  cycle-87 baseline + 38 new), 0 [FAIL] markers, all exits
  0, zero compile warnings (stub compile rc=0 warnings: 0).
  Run log: hidden_files/scratch-c88/run_all.log (method note:
  stub compiled once to /tmp/c88run/stub.o, each harness
  linked against it; the "FAIL" substrings in the log are
  expected enum words on [ok] lines — macro/teleport/
  media-playback FAILED — not failed checks, and the
  cycle-87 log counted them the same way). Local OpenSim
  answers on 127.0.0.1:9000 (HTTP 404 = grid listening;
  grid was UP at cycle start and close, no restore needed);
  nothing downloaded, /tmp harness binaries removed.
- L-WPD-7 is UNBLOCKED: BF-WPD-3 landed on the trunk as
  b8e4fb27 (prim_blend wall material, not water.mat). The
  live leg still waits on the base C ABI export → link real
  .so. Base follow-ups BF-WPD-1..BF-WPD-5 / BF-87-1 are the
  base sessions' work — recorded only, no base work landed
  here. Base-seed untouched (U-67 in flight there).

### Still pending after cycle 88 (honest, not faked)

- Qt 6 build (no Qt 6 on VM); base .so link (no C ABI export
  yet); live water-prims legs L-WPD-1–L-WPD-7 wait on the
  .so (+ Qt 6 + the Filament 3D view + a live session with
  scripted water prims). L-WPD-7 (finite-box side walls) is
  now unblocked on the trunk side — its base-export half
  (lp_water_prim_wall_geometry + the draw sync carrying
  walls) is still owed by the base sessions.
- Base follow-ups BF-WPD-1..BF-WPD-5 / BF-87-1 are the base
  sessions' work (draw-half export, LlMesh→PrimMesh,
  side-wall export, displacer cuts, cubemap bind +
  underwater variant, base Water normal scale). The header
  stays a documented target contract until the export lands.
- animesh_harness.cpp still has NO CMake target (pre-existing
  since cycle 2, not fixed here).
- Base-seed untouched (U-67 in flight there; read-only
  reference only).
- Disk: 53 GB free at cycle start and close — BELOW the 55 GB
  floor throughout (no downloads anywhere until headroom
  returns or Joe calls it).

# Verification record — mirror cycle 89, Killer Frost water prims displacer cuts (Dec 2, 2026)

- Landed: displacer-cut C ABI contract in
  include/linkpoint_base.h (the new cycle-89 section —
  LpDisplacerCut, LP_WATER_PRIM_MAX_DISPLACERS 4,
  LP_WATER_PRIM_WAKE_BAND_METERS 1.0f,
  LP_WATER_PRIM_WAKE_MAX_SLOPE 0.15f,
  LP_WATER_PRIM_WAKE_MAX_STRENGTH 10.0f,
  lp_displacer_cut_from_bounds (pure),
  lp_displacer_cut_resolve (session verb),
  lp_displacer_cuts_for_level (pure),
  lp_displacer_apply_slots (pure),
  lp_displacer_wake_slope (pure) — plus the cycle-88
  "no displacer-cut symbol" bullet struck with a pointer
  to the new section);
  docs/WATER-PRIMS-DISPLACER-PARAMETERS.md (new; delta,
  trunk pinning, water.mat uniform table, routing,
  Qt 6 consumption, traps, base follow-ups, live legs
  L-WPD-8–L-WPD-11); tools/displacer_harness.cpp + stub
  extension + CMake target. Also updated in place:
  docs/WATER-WALL-PARAMETERS.md BF-WPD-4 (trunk half DONE
  by dedb0723; base-export half still owed) and §10 (the
  displacer-cut surface IS declared now).
- Pinned from the trunk at commit dedb0723 (full diff read
  via the GitHub API, saved in hidden_files/scratch-c89/
  trunk-commit.json + per-file .patch files +
  WaterPrimRender.kt / WaterPrim.kt at dedb0723; compare
  ahead 1 / behind 0, merge_base b8e4fb27, 9 files,
  +415/-17): WaterPrimRender.displacerCut (world AABB
  footprint + Z range from the 8 corners of the mesh
  local bounds, scaled/rotated/translated; wake =
  settings.wakeStrength ?: 0f; null without bounds),
  cutsForLevel (kind filter REGION/PRIMS + BOTH, strict
  straddle zMin < L < zMax, largest first stable, cap 4),
  MAX_DISPLACERS 4, Materials.applyDisplacers (pack
  min(n,4), zero missing slots, count gates every slot),
  water.mat (9 displacer uniforms; discard before the
  normal fetch; wake perturbs BOTH normals within a 1 m
  band, slope up to 0.15 at k=10 — TRUNK CHOICE, the spec
  gives no wake formula; no Z range in the shader),
  EnvironmentRenderer (region water takes REGION/BOTH at
  the live level), WaterPrimRenderer (each prim water
  instance takes PRIMS/BOTH at its own level),
  WorldRenderer.syncWaterPrims (collects displacers,
  hands them to both renderers; displacer prim's faces
  stay drawn + pickable; sculpt displacers skipped).
  The 7 new WaterPrimRenderTest vectors + 5
  WaterDisplacerMaterialTest vectors are reproduced in
  the harness: displacerCutIsWorldAabb (rect (9,18,11,22),
  z (29.5,30.5), REGION, wake 2.5),
  displacerCutDefaultsWakeZero (BOTH, wake 0),
  displacerCutYawRotatedBoxWidensRect (45° yaw → 10/20 ±
  3/√2), displacerCutNullWithoutBounds,
  cutsForLevelNeedsStraddlingZ (30 → 1; 31/29/30.5/29.5
  → 0), cutsForLevelFiltersByKind (REGION → [REGION,
  BOTH]; PRIMS → [PRIMS, BOTH]),
  cutsForLevelLargestFirstAndCapped (areas 1,4,9,16,25,36
  → 36,25,16,9), the 9-uniform declaration, discard
  before the normal fetch, wake ripples both normals,
  no Z range in the shader.
- Verified: displacer_harness compiles clean (g++
  -std=c++17 -Wall -Wextra, zero warnings — three
  -Wmisleading-indentation warnings found on first
  compile in the stub's 8-corner loop and fixed by
  putting each min/max update on its own line) + runs,
  all 55 stub checks pass (constants 4, D1 world AABB 5,
  D2 defaults 3, D3 yaw 3, D4 null-bounds 3, D5 straddle
  5, D6 kind filter 5, D7 largest-first + cap 3, D8 slot
  packing 8, D9 wake slope 8, D10 session verb 3, D11
  error cases 5); full suite re-run with the fixed
  cycle-87 runner (no per-cycle script created): TOTAL
  6590 [ok] across 71 harnesses (6535 cycle-88 baseline
  + 55 new), 0 [FAIL] markers, all exits 0, zero compile
  warnings (stub compile rc=0 warnings: 0). Run log:
  hidden_files/scratch-c89/run_all.log (method note:
  stub compiled once to /tmp/c89run/stub.o, each harness
  linked against it; the "FAIL" substrings in the log are
  expected enum words on [ok] lines — macro/teleport/
  media-playback FAILED — not failed checks, and the
  cycle-87/88 logs counted them the same way). Local
  OpenSim answers on 127.0.0.1:9000 (HTTP 404 = grid
  listening; grid was UP at cycle start and close, no
  restore needed); nothing downloaded, /tmp harness
  binaries removed.
- L-WPD-8–L-WPD-11 are UNBLOCKED on the trunk side:
  BF-WPD-4's trunk half landed as dedb0723 (displacer
  cuts, water.mat discard + wake). The live legs still
  wait on the base C ABI export → link real .so. Base
  follow-ups BF-WPD-1..BF-WPD-5 / BF-87-1 are the base
  sessions' work — recorded only, no base work landed
  here. Base-seed untouched (U-67 in flight there; the
  Session 2 flag blocks base-seed ops). No WORK-QUEUE
  claim — the displacer-cut logic lives in the Android
  trunk core, not base commonMain.

### Still pending after cycle 89 (honest, not faked)

- Qt 6 build (no Qt 6 on VM); base .so link (no C ABI export
  yet); live water-prims legs L-WPD-1–L-WPD-11 wait on the
  .so (+ Qt 6 + the Filament 3D view + a live session with
  scripted water/displacer prims). L-WPD-8–L-WPD-11
  (displacer cuts) are now unblocked on the trunk side —
  their base-export half (lp_displacer_cut_resolve + the
  draw sync carrying the displacers) is still owed by the
  base sessions.
- Base follow-ups BF-WPD-1..BF-WPD-5 / BF-87-1 are the base
  sessions' work (draw-half export, LlMesh→PrimMesh,
  side-wall export, displacer-cut export, cubemap bind +
  underwater variant, base Water normal scale). The header
  stays a documented target contract until the export lands.
- animesh_harness.cpp still has NO CMake target (pre-existing
  since cycle 2, not fixed here).
- Base-seed untouched (U-67 in flight there; read-only
  reference only).
- Disk: 53 GB free at cycle start and close — BELOW the 55 GB
  floor throughout (no downloads anywhere until headroom
  returns or Joe calls it).

# Verification record — mirror cycle 90, PR #12 accessible form controls + live-region semantics (Dec 3, 2026)

- Landed: PR #12 C ABI contract in include/linkpoint_base.h
  (the new cycle-90 section — LpA11yRole / LpA11yLiveRegion /
  LpSliderValueUnit (7 units, NO ARC) / LpA11yMilestoneState /
  LpA11yChatKind / LpA11yProgressKind; LpA11yControl /
  LpChatEntry / LpA11yMilestoneColors; LP_A11Y_MIN_ROW_HEIGHT_DP
  48 (trunk reference) / LP_A11Y_MIN_TARGET_PX 44 (Linux floor) /
  LP_A11Y_CHAT_ANNOUNCE_THROTTLE_MS 1500; 9 pure helpers +
  coalescer opaque + announce + text-input focus set/cleanup).
  Pinned from the trunk diff (GitHub API, pulls/12/files:
  19 files, +1815/-651; AccessibleControls.kt 651 lines +
  AccessibleControlsTest.kt 271 lines fetched at 6f17fea9;
  per-file patches in the Linux goal's hidden_files/scratch-c90/).
- Landed: docs/PR12-A11Y-FORM-CONTROLS-PARAMETERS.md (login
  screen first; 48 dp -> 44 px translation; slider units +
  Kotlin rounding rule; polite vs assertive; coalescer state
  machine; You/Incoming authorship; 17-screen Qt map;
  progress + milestones; WASD/Space/E/C focus cleanup;
  traps; live legs L-PR12-1–L-PR12-7; base follow-ups
  BF-PR12-1–BF-PR12-4). CORRECTION recorded: the trunk
  applies worldTextInputFocus in AreaSearchPanel, InfoScreens
  (x4) and OutfitsAppearanceScreen — NOT in ChatScreen, whose
  Composer does inline focus tracking + cleanup; and the
  brief's "integer/ARC" is the trunk's INTEGER (no ARC unit
  exists). A harness bug was caught and fixed in-cycle: the
  burst entries were zero-filled so chat_type defaulted to 0
  (whisper) — the trunk test's default is say (1).
- Landed: tools/pr12_a11y_harness.cpp + stub extension +
  CMake target. Pure helpers computed for real by the stub
  (Kotlin roundToInt half-up; milestone colours composed
  from lp_theme_blend / lp_theme_ensure_min_contrast
  (_against_both)); session verbs fail honestly as
  LP_NOT_LINKED (coalescer create -> NULL).
- Verified: pr12 harness compiles clean (g++ -std=c++17
  -Wall -Wextra, zero warnings) + runs, all 108 stub checks
  pass (F1 constants 7, F2 trunk slider vectors 11, F3 Kotlin
  halves + errors 6, F4 milestone states 21, F5 progress
  fraction 5, F6 milestone colours 21, F7 chat text 17,
  F8 coalesced text 10, F9 session verbs 10); full suite
  TOTAL 6698 [ok] across 72 harnesses (6590 cycle-89 baseline
  + 108 new), 0 [FAIL] markers, all exits 0, zero warnings;
  every prior harness count identical to the cycle-89
  baseline; run log at goal hidden_files/scratch-c90/run_all.log
  (method note: stub compiled once to /tmp/c90run/stub.o, each
  harness linked against it; the "FAIL" substrings in prior
  logs are expected enum words on [ok] lines — macro/teleport/
  media-playback FAILED — not failed checks). Local OpenSim
  answers on 127.0.0.1:9000 (HTTP 404 = grid listening; grid
  was UP at cycle start and close, no restore needed); nothing
  downloaded, /tmp harness binaries removed.
- PENDING (honest, not faked): Qt 6 build (no Qt 6 on VM);
  base .so link (no C ABI export yet); live PR #12 legs
  L-PR12-1–L-PR12-7 wait on the .so (+ Qt 6 + a live session
  with Orca); the trunk's 240-combination contrast claim is
  trunk-measured — Linux re-measures on its own surfaces in
  L-PR12-5. No live screen-reader leg has run on any shell.
- Base-seed untouched (U-67 in flight there; Session 2 flag
  blocks base-seed ops). No WORK-QUEUE claim — PR #12's core
  half lives in the Android trunk, not linkpoint-base
  commonMain. PR #6 content NOT fetched/checked out/read in
  any form (s287 flag).

### Still pending after cycle 90 (honest, not faked)

- Qt 6 build (no Qt 6 on VM); base .so link (no C ABI export
  yet); live PR #12 legs L-PR12-1–L-PR12-7 wait on the .so
  (+ Qt 6 + a live session with Orca); live water-prims legs
  L-WPD-1–L-WPD-11 wait on the .so (+ Qt 6 + the Filament 3D
  view + a live session with scripted water/displacer prims).
- Base follow-ups BF-PR12-1–BF-PR12-4 / BF-WPD-1..BF-WPD-5 /
  BF-87-1 are the base sessions' work. The header stays a
  documented target contract until the export lands.
- animesh_harness.cpp still has NO CMake target (pre-existing
  since cycle 2, not fixed here).
- Base-seed untouched (U-67 in flight there; read-only
  reference only).
- Disk: 53 GB free at cycle start and close — BELOW the 55 GB
  floor throughout (no downloads anywhere until headroom
  returns or Joe calls it).

# Verification record — mirror cycle 91, Killer Frost water prims reflections cubemap bind (Dec 3, 2026)

- Landed: reflections-cubemap-bind C ABI contract in
  include/linkpoint_base.h (the new cycle-91 section —
  LpTextureHandle opaque identity, LpEnvironmentMapBind,
  lp_env_map_bind_resolve [pure, stub computes for real],
  lp_water_prim_bind_environment_map [session verb,
  LP_NOT_LINKED]); tools/water_envmap_harness.cpp + stub
  extension + CMake target;
  docs/WATER-PRIMS-ENVMAP-PARAMETERS.md (model, all 7 trunk
  vectors, Qt 6 consumption, traps, live legs L-WPD-12–
  L-WPD-15, base follow-up BF-WPD-6). Also corrected in
  place: the five stale "uUseEnvironmentMap stays 0 until
  the bind lands" notes (cycle-85 create bullet + not-done
  list, cycle-87 + cycle-88 + cycle-89 "Deliberately NOT
  declared" bullets) — each now carries an UPDATE cycle 91
  strike note pointing at the env-map bind section, and
  docs/WATER-PRIMS-DRAW-PARAMETERS.md §8 / BF-WPD-5's trunk
  half is now DONE (see the env-map parameters doc).
- Pinned from the trunk at 0985e441 (diff read via the
  GitHub API this cycle, compare dedb0723...0985e441,
  ahead 1 / behind 0; saved in hidden_files/scratch-c91/):
  resolveEnvironmentMapBind identity gate (same identity
  incl. null-to-null = no change; real texture = bind +
  flag 1; null after a real texture = white placeholder +
  flag 0), bindEnvironmentMap() called from
  WorldRenderer.syncEnvironment beside the region bind in
  BOTH branches (teardown-null + rebuild), fresh prim
  resolves its initial bind against the stored applied
  state and starts bound. The underwater variant is
  explicitly NOT in 0985e441 ("the remaining follow-up")
  — NOT mirrored, no symbol, no harness check.
- Deliberately NOT declared: no Filament Texture /
  MaterialInstance / engine symbol (the renderer owns
  those); no separate region-water bind verb (the trunk's
  EnvironmentRenderer.bindEnvironmentMap is the same
  policy inline — the resolver IS the shared piece);
  no underwater-variant symbol; no water.mat GLSL symbol;
  no per-frame tick symbol beyond the sync.
- Verified: water_envmap_harness compiles clean
  (g++ -std=c++17 -Wall -Wextra, zero warnings) + runs,
  all 33 stub checks pass (T1–T7 trunk vectors 28, E1 NULL
  out 2, S1 bind verb 3 — every call fails honestly vs the
  stub where it must); full suite TOTAL 6731 [ok] across 73
  harnesses (6698 cycle-90 baseline + 33 new), 0 [FAIL]
  markers, all exits 0, zero compile warnings — per-harness
  diff vs the cycle-90 baseline shows ONLY the new
  harness; all 72 prior counts identical; run log at goal
  hidden_files/scratch-c91/run_all.log (method note: stub
  compiled once to /tmp/c91run/stub.o, each harness linked
  against it; the "FAIL" substrings in prior logs are
  expected enum words on [ok] lines — macro/teleport/
  media-playback FAILED — not failed checks). Local OpenSim
  answers on 127.0.0.1:9000 (HTTP 404 = grid listening;
  grid was UP at cycle start and close, no restore needed);
  nothing downloaded, /tmp harness binaries removed.

### Still pending after cycle 91 (honest, not faked)

- Qt 6 build (no Qt 6 on VM); base .so link (no C ABI export
  yet); live water-prims legs L-WPD-1–L-WPD-15 wait on the
  .so (+ Qt 6 + the Filament 3D view + a live session with
  scripted water/displacer prims). L-WPD-12–L-WPD-15
  (cubemap bind) are now unblocked on the trunk side —
  their base-export half (lp_water_prim_bind_environment_map
  + the syncEnvironment call site, both branches) is still
  owed by the base sessions.
- Base follow-ups BF-WPD-1..BF-WPD-6 / BF-87-1 are the base
  sessions' work. The header stays a documented target
  contract until the export lands.
- animesh_harness.cpp still has NO CMake target (pre-existing
  since cycle 2, not fixed here).
- Base-seed untouched (U-67 in flight there; read-only
  reference only).
- Disk: 53 GB free at cycle start and close — BELOW the 55 GB
  floor throughout (no downloads anywhere until headroom
  returns or Joe calls it).

# Verification record — mirror cycle 92, Killer Frost water prims underwater variant (Dec 3, 2026)

- Landed: underwater-variant C ABI contract in
  include/linkpoint_base.h (the new cycle-92 section —
  LP_WATER_PRIM_EYE_RAY_* (1, 0.317, 0.113),
  LP_WATER_PRIM_RAY_DET_EPS 1e-8,
  LP_WATER_PRIM_RAY_T_MIN 1e-4,
  lp_water_prim_eye_inside_volume [pure, stub computes for
  real], lp_water_prim_underwater_effect [pure],
  lp_water_prim_eye_inside_mesh [session verb,
  LP_NOT_LINKED], lp_water_prim_swap_underwater [session
  verb, LP_NOT_LINKED]); `underwater` plan-time flag added
  to LpWaterPrimDrawEntry + the swap and walls-density
  rules in the lp_water_prim_draw_sync comment;
  tools/water_underwater_harness.cpp + stub extension +
  CMake target; docs/WATER-PRIMS-UNDERWATER-PARAMETERS.md
  (model, all 6 trunk vectors, Qt 6 consumption, traps,
  live legs L-WPD-16–L-WPD-20, base follow-up BF-WPD-5).
  Also corrected in place: the five stale "no
  underwater-variant symbol" notes (cycle-85 "NOT computed
  here", cycle-87 draw-section bullet, draw / wall /
  displacer "Deliberately NOT declared" bullets, env-map
  tail bullet) — each now an UPDATE cycle 92 strike note;
  BF-WPD-5's trunk half is DONE. Also corrected in place:
  the three stale underwater notes in
  docs/WATER-PRIMS-ENVMAP-PARAMETERS.md (the "remaining
  follow-up" intro, the §5 trap that claimed a per-prim
  underwater path already existed before 84017d51 — it did
  not, only the region water had one — and the §6 "What is
  NOT in this cycle" bullet).
- Pinned from the trunk at 84017d51: isEyeInsideVolume
  (level gate `eye.z >= waterLevel` first, fixed tilted
  ray (1, 0.317, 0.113) normalised, Möller–Trumbore
  |det| < 1e-8 miss, u in [0,1], v >= 0, u+v <= 1,
  t > 1e-4; odd crossings = inside; worldVertex local →
  scaled → rotated → translated), isUnderwaterEffect
  (`underwater && underwaterEffect != false` — absent `U`
  stays on, only explicit `U0` turns it off), the per-prim
  uwMi riding every sync with the prim's fog (face-0
  colour, `modifiedWaterFogDensity(fogDensity, fogModifier,
  true)` — always the underwater branch) and swapping
  only on state change, the walls taking the same
  modified density while underwater (raw above water),
  the flag computed at plan time in WorldRenderer while
  the mesh is in hand. All 6 new WaterPrimRenderTest
  vectors reproduced in the harness (centre eye inside;
  above-level outside; outside-footprint outside; 45° yaw
  centre inside + AABB-corner outside; hollow core
  outside; 30° pitch inside). The `U` key parses as bool
  0/1 only and `u` clamps to [0, 20] (WaterPrim.kt).
- Traps pinned, two of them found live this cycle: the
  harness mesh MUST be the trunk's PrimVolume.build UNIT
  box — local half-extents (0.5, 0.5, 0.5), scale (2,4,1)
  stretching it to the world (1, 2, 0.5) the trunk's
  vectors assume. The first harness wrote the mesh at the
  WORLD half-extents (1, 2, 0.5), doubling the box in x/y
  and putting the hollow-wall eye inside the cavity
  instead of the wall — caught by the U5 wall check
  failing, fixed by regenerating the mesh at unit-box
  coords (inner hollow box (0.25, 0.25, 0.5)). And the
  tilted ray avoids shared edges IN GENERAL, not for
  every point: the first wall-material eye (local
  (0.75, 0, 0)) sent the ray through the +x face's shared
  diagonal, where both triangles reject it — the eye was
  moved off the diagonal (world (10.75, 20.5, 30)) and the
  check passes; a failing parity check on one eye position
  is not proof the mesh is wrong.
- Deliberately NOT declared: no Filament material-instance
  / engine symbol, no underwater.mat GLSL symbol, no
  separate per-prim underwater-uniform struct (the
  region-water lp_water_underwater_resolve already
  carries the seven uniforms — the prim form differs only
  in the fog inputs), no region-water swap verb, no
  per-frame tick symbol beyond the sync, no sculpt
  underwater path (planFor returns NotWater for any
  sculpt). The modified fog density reuses the E-4
  lp_water_fog_modified_density — no new density symbol.
- Base-seed untouched. Login screen + start-location
  control + animesh + E-1 + U-59 + E-3 + voice-gate +
  U-60 + eviction + camera + camera-floater + light-fade
  + LOD-policy + LOD-UI + retry-teleport +
  teleport-overlay + U-62 + E-3-remainder + U-64 + U-67 +
  U-68 + U-69 + U-74 + U-79 + E-4 + E-5 + E-7 +
  spot-projector + spot-shadows + material + HUD +
  diagnostics + i18n + language-section + layout-theme +
  scope + script-dialogs + streaming + filament + AO +
  photo-studio + omnifilter + U-51 + U-52 + U-54 + U-55 +
  U-56 + U-57 + amblit + amblit wiring + ObjectMedia +
  media-playback + voice-signaling + U-32 + PR #7 + PR #5
  + PR #15 + PR #20 + water-prims + water-draw +
  water-wall + displacer + PR #12 + env-map contracts
  untouched (except the cycle-92 strike notes and the
  ENVMAP doc corrections above); all 73 prior harnesses
  re-run, counts identical to the cycle-91 baseline, zero
  compile warnings.
- Verified: water_underwater_harness compiles clean (g++
  -std=c++17 -Wall -Wextra, zero warnings) + runs, all 34
  stub checks pass (constants 3, U1–U6 trunk vectors 8
  incl. the level-gate equality case, hollow-wall case,
  E1 NULL/empty 6, F1 U0 gate 5, W1 fog density 4, S1
  session verbs 7); full suite TOTAL 6765 [ok] across 74
  harnesses (6731 cycle-91 baseline + 34 new), 0 [FAIL]
  markers, all exits 0; run log at goal
  hidden_files/scratch-c92/run_all.log (method note: stub
  compiled once to /tmp/c92run/stub.o, each harness linked
  against it; the "FAIL" substrings in prior logs are
  expected enum words on [ok] lines — macro/teleport/
  media-playback FAILED — not failed checks). Local OpenSim
  answers on 127.0.0.1:9000 (HTTP 404 = grid listening;
  grid was UP at cycle start and close, no restore needed);
  nothing downloaded, /tmp harness binaries removed.

# Verification record — mirror cycle 93, reflections cubemap source (Dec 3, 2026)

- Landed: reflections-cubemap-source C ABI contract in
  include/linkpoint_base.h (the new cycle-93 section —
  LP_REFLECTIONS_CUBEMAP_FACE_COUNT 6 + face indices,
  LP_REFLECTIONS_CUBEMAP_BASE_SIZE 64,
  LP_REFLECTIONS_CUBEMAP_LEVELS 7,
  LP_REFLECTIONS_CUBEMAP_TOTAL_BYTES 131064; ten pure
  helpers lp_cubemap_levels_for / _level_size / _face_bytes /
  _total_bytes / _face_offset / _face_direction /
  _pack_channel / _pack_pixel / _unpack_pixel / _box_average
  [stub computes for real]; seven session verbs
  lp_env_reflections_texture / _installed / _rebuilds /
  _destroy_retired / _uninstall / _destroy +
  lp_region_water_bind_environment_map [LP_NOT_LINKED];
  the syncEnvironment call-site contract, both branches,
  feeding lp_water_prim_bind_environment_map from cycle 91;
  lp_env_reflections_update is NOT re-declared — it stands
  in the amblit section); tools/cubemap_source_harness.cpp
  + stub extension + CMake target;
  docs/REFLECTIONS-CUBEMAP-SOURCE-PARAMETERS.md (model,
  DynamicCubemapTest + WaterReflectionEnvTest vectors, Qt 6
  consumption, traps, live legs L-WPD-21–L-WPD-25, base
  follow-ups BF-WPD-6 extended + BF-91-1 / BF-91-2).
  Also corrected in place: the amblit section's "no
  cubemap/skybox builder" bullet and the cycle-91 "no
  separate region-water bind verb" bullet — each now carries
  an UPDATE cycle 93 strike note pointing at the new
  section.
- Pinned from the trunk at 84017d51 (all blobs SHA-verified
  via the GitHub API this cycle — git blob SHA-1 recomputed
  from the decoded content — saved in
  hidden_files/scratch-c93/): DynamicCubemap.kt 8cf2fe1c
  (12,818 B), ReflectionsManager.kt d0709bbf (9,275 B),
  EnvironmentMapBind.kt 37b1c087 (2,695 B, already mirrored
  cycle 91), DynamicCubemapTest.kt 5e242663 (13,450 B),
  WaterReflectionEnvTest.kt bf6f23d7 (6,949 B),
  EnvironmentRenderer.kt c58130bc (45,209 B); extra reads
  WorldRenderer.kt 8691321d (117,299 B, syncEnvironment
  :1856–1940), WaterPrimRenderer.kt 1b8a4ec1 (25,562 B, bind
  :154–167, create-after-bind :325–329, destroy :485–488),
  DynamicSH.kt 43ecb252 (15,205 B, fingerprint :286,
  iblIntensity :268). Brief-path correction:
  DynamicCubemapTest.kt lives at
  core/src/test/kotlin/app/linkpoint/core/, not core/env/.
- Traps pinned: T91-2 (fresh Texture object per rebuild —
  re-upload in place silently never rebinds); retired
  texture dies only AFTER both binds + the IndirectLight
  switch; skybox installed before the old skybox is
  destroyed, and a Skybox does not own its texture;
  uninstall RESETS the fingerprint; one-sync lag by design;
  destroy() clears prims but does NOT reset the prim
  renderer's applied state — only a null bind does (the iOS
  cycle-91 "destroy resets the applied bind" is that
  shell's own choice, not the trunk's); the mip chain is a
  box-filtered approximation, NOT a GGX prefilter; V-flip
  device-pending; the cubemap is LINEAR (no sRGB decode).
- Deliberately NOT declared: no DynamicCubemap.generate
  symbol (sky function base-internal, no Sky/SkyState
  structs on the C ABI); no Filament Engine/Scene/Texture/
  Skybox symbol; no format-support getter (trunk-private);
  no lp_sync_environment symbol (call site is a shell
  render-loop contract, amblit-section precedent); no
  water.mat GLSL symbol; no env_mat uniform; no
  skybox-intensity symbol; no per-frame tick beyond the
  sync. COUNTED NAMES: +7 session verbs, PROPOSED-ONLY
  (freeze moves by +7); the ten pure helpers are NOT counted
  (cycle-57 precedent).
- Base-seed untouched. Login screen + start-location
  control + animesh + E-1 + U-59 + E-3 + voice-gate +
  U-60 + eviction + camera + camera-floater + light-fade
  + LOD-policy + LOD-UI + retry-teleport +
  teleport-overlay + U-62 + E-3-remainder + U-64 + U-67
  + U-68 + U-69 + U-74 + U-79 + E-4 + E-5 + E-7 +
  spot-projector + spot-shadows + material + HUD +
  diagnostics + i18n + language-section + layout-theme +
  scope + script-dialogs + streaming + filament + AO +
  photo-studio + omnifilter + U-51 + U-52 + U-54 + U-55
  + U-56 + U-57 + amblit + amblit wiring + ObjectMedia +
  media-playback + voice-signaling + U-32 + PR #7 + PR #5
  + PR #15 + PR #20 + water-prims + water-draw +
  water-wall + displacer + PR #12 + env-map + underwater
  contracts untouched (except the two cycle-93 strike
  notes above); all 74 prior harnesses re-run, counts
  identical to the cycle-92 baseline (diff of the run logs
  shows ONLY the new harness line), zero compile warnings.
- Verified: cubemap_source_harness compiles clean (g++
  -std=c++17 -Wall -Wextra, zero warnings) + runs, all 79
  stub checks pass (constants 5, levels/size accounting
  25, face directions 9, packing round-trip 18 + unpack
  2, mip box-average 2, session verbs 12, syncEnvironment
  call-site model 6); full suite TOTAL 6844 [ok] across
  75 harnesses (6765 cycle-92 baseline + 79 new), 0 [FAIL]
  markers, all exits 0; run log at goal
  hidden_files/scratch-c93/run_all.log (method note: stub
  compiled once to /tmp/c93run/stub.o, each harness linked
  against it; the "FAIL" substrings in prior logs are
  expected enum words on [ok] lines — macro/teleport/
  media-playback FAILED — not failed checks). Local OpenSim
  answers on 127.0.0.1:9000 (HTTP 404 = grid listening;
  grid was UP at cycle start and close, no restore needed);
  nothing downloaded, /tmp harness binaries removed.

### Still pending after cycle 93 (honest, not faked)

- Qt 6 build (no Qt 6 on VM); base .so link (no C ABI export
  yet); live water-prims legs L-WPD-1–L-WPD-25 wait on the
  .so (+ Qt 6 + the Filament 3D view + a live session with
  scripted water/displacer prims). L-WPD-21–L-WPD-25
  (cubemap source) are now unblocked on the trunk side —
  their base-export half (the source verbs +
  lp_region_water_bind_environment_map + the syncEnvironment
  call site) is still owed by the base sessions.
- Base follow-ups BF-WPD-1..BF-WPD-6 / BF-87-1 / BF-91-1 /
  BF-91-2 are the base sessions' work. The header stays a
  documented target contract until the export lands.
- animesh_harness.cpp still has NO CMake target (pre-existing
  since cycle 2, not fixed here).
- Base-seed untouched (U-67 in flight there; read-only
  reference only).
- Disk: 53 GB free at cycle start and close — BELOW the 55 GB
  floor throughout (no downloads anywhere until headroom
  returns or Joe calls it).
# Verification record — mirror cycle 94, S/W/O renderer keys on prim water (Dec 3, 2026)

- Landed: S/W/O C ABI contract in include/linkpoint_base.h
  (the new cycle-94 section — LP_WATER_PRIM_TIME_SCALE_*
  (default 1, [0, 4]), LP_WATER_PRIM_WIND_SPEED_* (default
  1, [0.1, 50]), LP_WATER_PRIM_WIND_ROTATION_DEFAULT 0;
  LpWaterPrimWindResolved; four pure helpers
  lp_water_prim_wind_clamp_speed /
  lp_water_prim_wind_clamp_time_scale /
  lp_water_prim_wind_resolve /
  lp_water_prim_wind_scaled_time [stub computes for real];
  NO new session verb — the per-sync application lives
  inside the already-declared lp_water_prim_draw_sync);
  tools/swo_keys_harness.cpp + stub extension + CMake
  target; docs/SWO-RENDERER-KEYS-PARAMETERS.md (model,
  WaterPrimWindTest vectors, parser ranges, Qt 6
  consumption, traps, live legs L-WPD-26–L-WPD-29, base
  follow-up BF-WPD-7). Also corrected in place: the two
  "renderer-specific keys pass through as-is" notes (the
  LpWaterPrimParams comment and the lp_water_prim_resolve_-
  params comment) and the draw-half updateUniforms bullet
  + the draw-sync comment + the LpWaterPrimDrawFrame
  comment — each now carries an UPDATE cycle 94 strike
  note pointing at the new section.
- Pinned from the trunk at 1e424b26 (commit + all 4 blobs
  SHA-verified via the GitHub API this cycle — git blob
  SHA-1 recomputed from the decoded content — saved in
  hidden_files/scratch-c94/ along with the compare diff
  84017d51...1e424b26): WaterPrimWind.kt 53acbf22 (4,153 B,
  NEW), WaterPrimWindTest.kt 52510f2c (4,616 B, NEW),
  WaterPrimRender.kt a1b151fe (24,866 B, comment only,
  +5/-3), WaterPrimRenderer.kt f2664418 (26,296 B, +20/-9);
  extra read WaterPrim.kt 8dac669a (13,497 B, parser
  ranges: 'W' [0.1, 50], 'O' normalised [0, 360), 'S'
  [0, 4], 'w'/'v' ±20). Count discrepancy, recorded not
  reconciled: the commit message says "WaterPrimWindTest
  11/11" but the file at 1e424b26 holds exactly 10 @Test
  methods.
- Traps pinned: O is NOT clamped in the resolver (only
  the parser normalises it — O = -90 turns, O = 720 is
  the identity); W and O move ONLY the normal-mapped path
  (the analytic fallback keeps the fixed web-renderer
  tables); S = 0 freezes the water but does not stop the
  sync; the yaw step is the FULL quaternion rotate,
  truncated to x/y; float trig lands O = 360 within 1e-6
  of the identity (harness tolerance 1e-5, never exact
  equality on rotated vectors); present-zero is not
  absent (present W = 0 clamps to 0.1, present S = 0
  really freezes — the has_* flags decide).
- Deliberately NOT declared: no new session verb (the
  application lives inside lp_water_prim_draw_sync — the
  trunk applies S/W/O inline in updateUniforms, no
  separate method to mirror); no Filament material-
  instance / engine symbol; no water.mat GLSL symbol
  (the shader already consumes uTime/uWaveDir — no .mat
  change on the trunk, none here); no analytic-wave-table
  symbol (the fallback tables are fixed — W/O
  deliberately do not move them); no displacer-wake
  symbol of its own (the wake rides uTime through S);
  no per-frame tick beyond the sync; no Qt symbol.
  COUNTED NAMES: +0 session verbs; the four pure helpers
  are NOT counted (cycle-57 precedent).
- Base-seed untouched. Login screen + start-location
  control + animesh + E-1 + U-59 + E-3 + voice-gate +
  U-60 + eviction + camera + camera-floater + light-fade
  + LOD-policy + LOD-UI + retry-teleport +
  teleport-overlay + U-62 + E-3-remainder + U-64 + U-67
  + U-68 + U-69 + U-74 + U-79 + E-4 + E-5 + E-7 +
  spot-projector + spot-shadows + material + HUD +
  diagnostics + i18n + language-section + layout-theme +
  scope + script-dialogs + streaming + filament + AO +
  photo-studio + omnifilter + U-51 + U-52 + U-54 + U-55
  + U-56 + U-57 + amblit + amblit wiring + ObjectMedia +
  media-playback + voice-signaling + U-32 + PR #7 + PR #5
  + PR #15 + PR #20 + water-prims + water-draw +
  water-wall + displacer + PR #12 + env-map + underwater
  + cubemap-source contracts untouched (except the five
  cycle-94 strike notes above); all 75 prior harnesses
  re-run, counts identical to the cycle-93 baseline
  (diff of the run logs shows ONLY the new harness line),
  zero compile warnings.
- Verified: swo_keys_harness compiles clean (g++
  -std=c++17 -Wall -Wextra, zero warnings) + runs, all 53
  stub checks pass (constants 5, T1 defaults 4, S1 time
  scale 4, S2 clamp 3, O1 2, O2 2, O3 2, W1 3, W2 2,
  C1 composition 2, C2 yaw alone 2, E1 NULL errors 4,
  E2 clamp helpers 6, X1 unclamped O 3, X2 present-zero
  3, M1 sync-application model 6); full suite TOTAL 6897
  [ok] across 76 harnesses (6844 cycle-93 baseline + 53
  new), 0 [FAIL] markers, all exits 0; run log at goal
  hidden_files/scratch-c94/run_all.log (method note: stub
  compiled once to /tmp/c94run/stub.o, each harness linked
  against it; the "FAIL" substrings in prior logs are
  expected enum words on [ok] lines — macro/teleport/
  media-playback FAILED — not failed checks). Local OpenSim
  answers on 127.0.0.1:9000 (HTTP 404 = grid listening;
  grid was UP at cycle start and close, no restore needed);
  nothing downloaded, /tmp harness binaries removed.

### Still pending after cycle 94 (honest, not faked)

- Qt 6 build (no Qt 6 on VM); base .so link (no C ABI export
  yet); live water-prims legs L-WPD-1–L-WPD-29 wait on the
  .so (+ Qt 6 + the Filament 3D view + a live session with
  scripted water/displacer prims). L-WPD-26–L-WPD-29 (S/W/O)
  are now unblocked on the trunk side — their base-export
  half (the wind helpers + the draw sync carrying the
  resolver, BF-WPD-7) is still owed by the base sessions.
- Base follow-ups BF-WPD-1..BF-WPD-7 / BF-87-1 / BF-91-1 /
  BF-91-2 are the base sessions' work. The header stays a
  documented target contract until the export lands.
- animesh_harness.cpp still has NO CMake target (pre-existing
  since cycle 2, not fixed here).
- Base-seed untouched (U-67 in flight there; read-only
  reference only).
- Disk: 53 GB free at cycle start and close — BELOW the 55 GB
  floor throughout (no downloads anywhere until headroom
  returns or Joe calls it).

## Cycle 95 — C94-1 W/O consumer: lit-program uWaveDir uniforms + normal-map scroll (Dec 3, 2026)

- Mirror target: the CONSUMER half of the S/W/O landing on
  Linkpoint-Android remote main 1e424b26 (the SAME trunk
  commit cycle 94 mirrored; no new trunk commit this cycle).
  water.mat is UNCHANGED in 1e424b26 (blob 293ad0ba, 17,743
  B); WaterPrimRenderer.kt f2664418 (26,296 B),
  WaterPrimWind.kt 53acbf22 (4,153 B), WaterPrimWindTest.kt
  52510f2c (4,616 B, exactly 10 @Test methods — the commit
  message's "11/11" is the trunk's count, not reconciled).
  All four blobs verified via the GitHub API this cycle
  (git blob SHA-1 recomputed from the decoded content, all
  MATCH; saved in hidden_files/scratch-c95/ with the trunk
  files at 1e424b26).
- Landed: W/O consumer C ABI contract in
  include/linkpoint_base.h (LP_WATER_PRIM_SCROLL_* constants
  transcribed verbatim from water.mat :164-167 — t = uTime *
  0.5; bigWave (0.04, 0.04) + uWaveDir1*t*0.055; littleA
  (0.45, 0.9) + uWaveDir2*t*0.13; littleB (0.1, 0.2) +
  uWaveDir1*t*0.1 — mix weights 0.4/0.6/0.5, gate 0.5,
  blend 0, IBL z 2.0; LpWaterPrimNormalScroll +
  lp_water_prim_normal_scroll; lp_water_prim_combine_waves
  [wavef = (wave1 + wave2*0.4 + wave3*0.6)*0.5, unscaled main
  normal, IBL normal scaled then z doubled];
  LpWaterPrimUniformFeed + lp_water_prim_build_uniform_feed
  [u_time = S-scaled time, resolved dirs, use 0/1, blend 0,
  scale map, height, pixel angle]; +0 session verbs — the
  per-sync application lives inside the already-declared
  lp_water_prim_draw_sync); docs/UWAVEDIR-CONSUMER-
  PARAMETERS.md (new; consumer model, scroll computation
  with coefficients pinned against the trunk .mat,
  analytic-fallback boundary, Qt 6 consumption, traps,
  live legs L-WPD-30–L-WPD-33, base follow-ups BF-WPD-7 +
  BF-WPD-8 [new: the normal-map texture handoff, waiting
  on the base's texture-store design — no void* handle
  invented]); tools/uwavedir_consumer_harness.cpp + stub
  extension + CMake target. Also corrected in place: the
  S/W/O section's per-sync-application paragraph and its
  "no water.mat GLSL symbol" bullet, and the draw-sync
  comment's uniform list — each now an UPDATE cycle 95
  strike note pointing at the consumer section.
- Pinned from the trunk at 1e424b26: the updateUniforms
  consumer lines (:422-443 — uTime/uWaveDir1/2 per sync,
  uWaterBlend 0, the single map in BOTH slots, the
  applied-id bind gate, uUseNormalMap transitions), the
  .mat scroll recipe (:164-167) and layer combination
  (:176-183), the analytic-fallback boundary (water.mat
  :218 — arg uses the FIXED uDirection01/23 tables +
  uTime only; W/O are normal-map-path ONLY, S moves both
  paths). The harness pins the recipe by recomputation
  (S1: world (10,20), uTime 10 → bigWave (0.675, 0.8825),
  littleA (4.76, 18.4875), littleB (1.5, 4.15)) and the
  bind state machine through a harness-local model
  (bind / no-rebind / rebind-on-change / unbind).
- Deliberately NOT declared: no new session verb (the feed
  is applied inside lp_water_prim_draw_sync); no Filament
  material-instance / engine / Texture symbol; no water.mat
  GLSL symbol (the shader is unchanged — the recipe is
  pinned on the CPU side); no texture-handoff verb
  (BF-WPD-8); no analytic-wave-table symbol here (already
  contracted as lp_water_prim_wave_tables, cycle 85);
  no cross-fade / second-map symbol (trunk sets blend 0);
  no per-frame tick beyond the sync; no Qt symbol.
  COUNTED NAMES: +0 session verbs; the three pure helpers
  are NOT counted (cycle-57 precedent).
- Base-seed untouched. Login screen + start-location control
  + animesh + E-1 + U-59 + E-3 + voice-gate + U-60 +
  eviction + camera + camera-floater + light-fade +
  LOD-policy + LOD-UI + retry-teleport + teleport-overlay +
  U-62 + E-3-remainder + U-64 + U-67 + U-68 + U-69 + U-74 +
  U-79 + E-4 + E-5 + E-7 + spot-projector + spot-shadows +
  material + HUD + diagnostics + i18n + language-section +
  layout-theme + scope + script-dialogs + streaming +
  filament + AO + photo-studio + omnifilter + U-51 + U-52 +
  U-54 + U-55 + U-56 + U-57 + amblit + amblit wiring +
  ObjectMedia + media-playback + voice-signaling + U-32 +
  PR #7 + PR #5 + PR #15 + PR #20 + water-prims +
  water-draw + water-wall + displacer + PR #12 + env-map +
  underwater + cubemap-source + S/W/O contracts untouched
  (except the three cycle-95 strike notes); all 76 prior
  harnesses re-run, counts identical to the cycle-94
  baseline, zero compile warnings.
- Verified: uwavedir_consumer_harness compiles clean
  (g++ -std=c++17 -Wall -Wextra, zero warnings — one
  -Wunused-variable found and fixed in-cycle: the W2
  reference's unused want_nf) + runs, all 57 stub checks
  pass (C1 constants 8, S1 scroll 3, S2 frozen 3, S3
  layer/direction 5, S4 W/O move scroll 2, W1 combine 2,
  W2 scaled map 3, W3 degenerate 1, F1 feed 6, F2 feed
  no-map/frozen 2, E1 NULL errors 9, A1 analytic boundary
  4, M1 sync-application model 9); full suite TOTAL 6954
  [ok] across 77 harnesses (6897 cycle-94 baseline + 57
  new), 0 [FAIL] markers, all exits 0; run log at goal
  hidden_files/scratch-c95/run_all.log (method note: stub
  compiled once to /tmp/c95run/stub.o, each harness linked
  against it — /tmp does not persist across exec calls on
  this VM, so the whole suite ran in a single exec and the
  binaries were removed at the end; the 24 "FAIL"
  substrings are the known expected enum words on [ok]
  lines — macro 7, teleport 4, teleport_ui 9,
  media-playback 2, diagnostics_popup 1, pr18 1 — each
  re-checked line-by-line this cycle, zero real failures).
  Local OpenSim answers on 127.0.0.1:9000 (HTTP 404 = grid
  listening; grid was UP at cycle start and close, no
  restore needed); nothing downloaded, /tmp harness
  binaries removed.

### Still pending after cycle 95 (honest, not faked)

- Qt 6 build (no Qt 6 on VM); base .so link (no C ABI export
  yet); live water-prims legs L-WPD-1–L-WPD-33 wait on the
  .so (+ Qt 6 + the Filament 3D view + a live session with
  scripted water/displacer prims). L-WPD-30–L-WPD-33 (W/O
  consumer) are now unblocked on the trunk side — their
  base-export half (the feed-carrying draw sync, BF-WPD-7,
  + the normal-map texture handoff, BF-WPD-8) is still owed
  by the base sessions.
- Base follow-ups BF-WPD-1..BF-WPD-8 / BF-87-1 / BF-91-1 /
  BF-91-2 are the base sessions' work. The header stays a
  documented target contract until the export lands.
- animesh_harness.cpp still has NO CMake target (pre-existing
  since cycle 2, not fixed here).
- Base-seed untouched (U-67 in flight there; read-only
  reference only).
- Disk: 53 GB free at cycle start and close — BELOW the 55 GB
  floor throughout (no downloads anywhere until headroom
  returns or Joe calls it).

## Cycle 96 — T turbulence on prim water (Dec 3, 2026)

- Mirror target: T turbulence on prim water, landed on
  Linkpoint-Android remote main as commit
  20ed52435f506029ec9a278738b070891ccfe800 (parent
  1e424b26, tree 5f55d3f4, committed 2026-12-03T09:45:26Z;
  5 files, +131/−5). Commit + all five blobs verified via
  the GitHub API this cycle (git blob SHA-1 recomputed from
  the decoded content, all MATCH; saved in
  hidden_files/scratch-c96/ along with the trunk files at
  20ed5243): water.mat 8f354694 (19,686 B),
  WaterPrimRenderer.kt 165842ea (26,760 B),
  WaterPrimRender.kt 4baba386 (24,945 B),
  WaterTurbulenceMaterialTest.kt a87a1325 (4,402 B),
  water.filamat c599e419 (31,473 B).
- Landed: T C ABI contract in include/linkpoint_base.h
  (LP_WATER_PRIM_TURBULENCE_DEFAULT/MIN/MAX 0/0/1,
  LpWaterPrimTurbulence {value, factor}, four pure helpers
  lp_water_prim_turbulence_clamp / _resolve /
  _combine_waves / _analytic_slope [stub computes for
  real]; +0 session verbs — the per-sync application lives
  inside the already-declared lp_water_prim_draw_sync);
  docs/TURBULENCE-PARAMETERS.md (new; model, the 4 trunk
  test vectors, feed, exclusions, Qt 6 consumption, traps,
  live legs L-WPD-34–L-WPD-37, base follow-ups BF-WPD-7 +
  BF-WPD-8); tools/turbulence_harness.cpp + stub extension
  + CMake target. Also corrected in place: the
  LpWaterPrimParams comment (T is CONSUMED now), the
  lp_water_prim_draw_sync comment (uTurbulence rides every
  sync alongside the feed; the feed struct is NOT extended
  — its builder signature is frozen by the cycle-95
  harness), and the S/W/O "no .mat change" note (water.mat
  DID change in 20ed5243 — still no GLSL symbol declared).
- Pinned from the trunk at 20ed5243: spec §3 T (0-1,
  default 0; parser coerces [0, 1], WaterPrim.kt :105);
  ResolvedWaterParams.turbulence Float? (WaterPrimRender.kt
  :103, :489); renderer sets uTurbulence = p.turbulence ?:
  0f every sync (WaterPrimRenderer.kt :431-435); the .mat
  declaration (no explicit default — Filament
  zero-initialises to 0) + the :197 wavef line (small-wave
  weights 0.4/0.6 carry (1 + T)) + the :246 slope line
  (slope *= (1 + T) after the wave loop, before the normal
  is built); the 4 WaterTurbulenceMaterialTest vectors
  (declaration, small-wave relative boost, slope scale +
  ordering, exactly-three-reads — the last is trunk-side
  only, recorded in the doc); the exclusions (region water
  never sets it, underwater.mat has no wave terms, walls
  are prim_blend); the rejected alternatives (scaling
  uNormalScaleMap, scroll jitter).
- One harness failure owned and fixed in-cycle: the first
  "small-wave-only normal moves with T" check was WRONG —
  both small waves scale by the SAME (1 + T), so a
  small-wave-only field scales uniformly and normalize()
  erases it. The check now pins the correct behaviour
  (small-wave-only normal does NOT move; the full fixture
  DOES move — the boost is relative to the big wave) and
  the trap is recorded in docs/TURBULENCE-PARAMETERS.md
  §8. The code was right; the test was wrong.
- One honest correction of the brief's shorthand, recorded
  in the header + doc: the glint UNIFORMS
  (uRoughness/uReflectionLod/uSpecular, from WaterGlint
  over blurMultiplier) do NOT move with T — the reflected
  radiance does, through radianceScale (normal path) and
  reflectance f1 (analytic path), both reading the T-moved
  normal. The per-layer fresnel (raw layers) does not move
  with T either.
- CI NOTE (session 314, recorded — NOT diagnosed, NOT
  re-landed): BOTH CI run #42 and Publish run #65 FAILED
  on 20ed5243 — no v2.0.0.65; the latest release is still
  v2.0.0.64.
- Deliberately NOT declared: no new session verb (the feed
  rides lp_water_prim_draw_sync); no LpWaterPrimUniformFeed
  extension (builder signature frozen by cycle 95 — T rides
  the sync from the entry params, not the feed); no
  Filament / engine / Texture symbol; no water.mat GLSL
  symbol (the shader text is pinned on the CPU side, not
  carried on the ABI); no underwater / region-water / wall
  symbol for T (they do not consume it); no R/D/P/C/V/Y
  symbol (still owed on the trunk — NOT folded into this
  cycle) and no normal-map fetch symbol (BF-WPD-8). COUNTED
  NAMES: +0 session verbs; the four pure helpers are NOT
  counted (cycle-57 precedent).
- Verified: turbulence_harness compiles clean (g++
  -std=c++17 -Wall -Wextra, zero warnings) + runs, all 42
  stub checks pass (C1 constants 3, C2 clamp 5, R1 resolve
  9, W1 T=0 identity 2, W2 T=1 double-reference 5, W3
  degenerate 2, A1 analytic slope 5, F1 feed model 4, M1
  sync-application model 3, E1 NULL errors 4); full suite
  TOTAL 6996 [ok] across 78 harnesses (6954 cycle-95
  baseline + 42 new), 0 [FAIL] markers, all exits 0; run
  log at goal hidden_files/scratch-c96/run_all.log. Local
  OpenSim answers on 127.0.0.1:9000 (HTTP 404 = grid
  listening; grid was UP at cycle start and close, no
  restore needed); nothing downloaded, /tmp harness
  binaries removed.
- PENDING (honest, not faked): Qt 6 build (no Qt 6 on VM);
  base .so link (no C ABI export yet); live water-prims
  legs L-WPD-1–L-WPD-37 wait on the .so (+ Qt 6 + the
  Filament 3D view + a live session with scripted water
  prims). L-WPD-34–L-WPD-37 are unblocked on the trunk
  side but their base-export half (the feed-carrying draw
  sync, BF-WPD-7, + the normal-map texture handoff,
  BF-WPD-8) is still owed by the base sessions.
- Catch-up for next cycle: base C ABI export landing →
  link real .so → all 78 harnesses live vs local OpenSim →
  Qt 6 build proof on a machine with Qt.
- Base follow-ups BF-WPD-1..BF-WPD-8 / BF-87-1 / BF-91-1 /
  BF-91-2 are the base sessions' work. The header stays a
  documented target contract until the export lands.
- animesh_harness.cpp still has NO CMake target (pre-existing
  since cycle 2, not fixed here).
- Base-seed untouched (U-67 in flight there; read-only
  reference only).
- Disk: 53 GB free at cycle start and close — BELOW the 55 GB
  floor throughout (no downloads anywhere until headroom
  returns or Joe calls it).

## Cycle 97 — D96-3 analytic four-wave fallback port (Dec 3, 2026)

- Mirror target: D96-3 analytic four-wave fallback port
  (water-prims stack) — the trunk has an analytic
  four-wave fallback for prim water (water.mat :220–254);
  the Windows bridge has none (cycle-96 finding D96-3).
  The trunk commit is the SAME one cycle 96 pinned for
  T: Linkpoint-Android remote main
  20ed52435f506029ec9a278738b070891ccfe800 (parent
  1e424b26, tree 5f55d3f4, committed 2026-12-03T09:45:26Z).
  Commit + all three blobs re-verified via the GitHub API
  this cycle (git blob SHA-1 recomputed from the decoded
  content with the "blob <size>\0" frame, all MATCH — the
  first attempt hashed the raw content and mismatched;
  the frame is what git hashes): water.mat 8f354694
  (19,686 B), WaterPrimRenderer.kt 165842ea (26,760 B),
  WaterPrimRender.kt 4baba386 (24,945 B).
- Landed: analytic-fallback C ABI contract in
  include/linkpoint_base.h (wave-table constants
  LP_WATER_PRIM_ANALYTIC_FREQUENCY / PHASE / AMPLITUDE /
  DIRECTION01 / DIRECTION23 + NORMAL_SCALE 0.06 + PI
  3.14159 (the .mat literal) + FOOTPRINT_MIN_VIEW_Z 0.1
  + RADIANCE_SCALE 1.0; three pure helpers
  lp_water_prim_analytic_slope [4-wave loop + footprint
  fade + (1 + T)] / _fresnel / _normal [stub computes for
  real]; +0 session verbs — the feed rides the existing
  per-sync loop lp_water_prim_draw_sync); docs/
  ANALYTIC-FALLBACK-PARAMETERS.md (new; model, wave
  tables, feed, footprint fade, fresnel order, the
  wake-exclusion rule, Qt 6 consumption, traps, live
  legs L-WPD-34–L-WPD-37); tools/
  analytic_fallback_harness.cpp + stub extension + CMake
  target; docs/VERIFICATION.md cycle-97 record (this
  entry).
- Pinned from the trunk at 20ed5243: the branch gate
  (uUseNormalMap > 0.5 mapped, else analytic, :158/:220);
  the .mat :233–254 lines verbatim (footprint =
  distanceToCamera * uPixelAngle / max(viewDir.z, 0.1);
  weight = clamp(1 − footprint*frequency/3.14159, 0, 1);
  arg = dot(direction, vWorld.xy)*frequency + uTime*phase;
  slope += direction*amplitude*frequency*cos(arg)*weight;
  slope *= (1 + T); normal = normalize(vec3(−slope *
  uNormalScale, 1.0)); normalIbl = normal; cosV =
  max(dot(normal, viewDir), 0); f1 = clamp(uFresnelOffset
  − uFresnelScale*cosV, 0, 1); reflectance = clamp(f1*f1*4,
  0, 1); radianceScale = 1.0); the wave tables
  (WaterPrimRenderer.kt :313–318, same constants
  EnvironmentRenderer sets on region water); the feed
  (tables + uNormalScale once at create; uTime =
  scaledTime(timeSeconds, p.timeScale), uPixelAngle,
  uFresnelScale/uFresnelOffset from the resolved params
  — description `fresnel` key or EEP water,
  WaterPrimRender.kt :478–479, no fixed numeric default —
  per sync, :403–404/:424–425); the fresnel order
  (:247–253 before the wake at :255–260); the wake
  exclusion (wake accumulated before the branch,
  applied after both branches, NEVER scaled by T).
- One harness failure owned and fixed in-cycle: the first
  run failed four S1 slope checks on a 2.5e-5 diff — float
  noise, not a formula error. The phase arguments are
  large (tens of radians — wave 0 arg ~55.7), so float
  rounding of arg (~3e-6 rad) times amplitude × frequency
  (~9) puts ~2.5e-5 into the slope; the 1e-5 tolerance was
  too tight for a float-vs-double slope comparison. The
  tolerance for stub-vs-double slope checks widened to
  1e-3 with the reason recorded in the harness and the
  parameters doc §6 (a real error moves the slope by
  ~0.1–1.0). The code was right; the test was wrong
  (cycle-96 class).
- Deliberately NOT declared: no new session verb (the feed
  rides lp_water_prim_draw_sync); no LpWaterPrimUniformFeed
  extension (builder signature frozen by cycle 95 — the
  analytic inputs already ride the sync); no Filament /
  engine / Texture symbol; no water.mat GLSL symbol (the
  shader text is pinned on the CPU side, not carried on
  the ABI); no wake helper (displacerCut is the cycle-89
  displacer chunk's domain — only the ordering rule is
  pinned here); no underwater / region-water / wall symbol
  for the fallback (the region water runs the same branch
  through the same uniforms; the walls are prim_blend);
  no normal-map fetch symbol (BF-WPD-8 — the fetch is what
  retires the fallback); no R/D/P/C/V/Y symbol (still owed
  on the trunk — NOT folded into this cycle). COUNTED
  NAMES: +0 session verbs; the three pure helpers are NOT
  counted (cycle-57 precedent).
- Verified: analytic_fallback_harness compiles clean (g++
  -std=c++17 -Wall -Wextra, zero warnings) + runs, all 46
  stub checks pass (C1 constants 9, S1 slope 10, F1
  fresnel 6, N1 normal 5, W1 wake exclusion 4, M1 feed
  model 4, E1 NULL errors 8); full suite TOTAL 7042 [ok]
  across 79 harnesses (6996 cycle-96 baseline + 46 new),
  0 [FAIL] markers, all exits 0, zero compile warnings;
  run log at goal hidden_files/scratch-c97/run_all.log.
  Suite note: the first full-suite run was SIGTERM-killed
  at ~6 min with 44/79 sections done (log intact through
  photo_studio); the remainder was resumed in two chunks
  from a stub object kept in scratch-c97, and the totals
  above are from the completed single log (pr12 appears
  once; analytic 46, turbulence 42 intact). Local OpenSim
  answers on 127.0.0.1:9000 (HTTP 404 = grid listening;
  grid was UP at cycle start and close, no restore
  needed); nothing downloaded, /tmp harness binaries
  removed.
- PENDING (honest, not faked): Qt 6 build (no Qt 6 on VM);
  base .so link (no C ABI export yet); live water-prims
  legs L-WPD-1–L-WPD-37 wait on the .so (+ Qt 6 + the
  Filament 3D view + a live session with scripted water
  prims). L-WPD-34–L-WPD-37 are unblocked on the trunk
  side but their base-export half (the feed-carrying draw
  sync, BF-WPD-7, + the normal-map texture handoff,
  BF-WPD-8) is still owed by the base sessions.
- Catch-up for next cycle: base C ABI export landing →
  link real .so → all 79 harnesses live vs local OpenSim
  → Qt 6 build proof on a machine with Qt.
- Base follow-ups BF-WPD-1..BF-WPD-8 / BF-87-1 / BF-91-1 /
  BF-91-2 are the base sessions' work. The header stays a
  documented target contract until the export lands.
- animesh_harness.cpp still has NO CMake target (pre-existing
  since cycle 2, not fixed here).
- Base-seed untouched (U-67 in flight there; read-only
  reference only).
- Disk: 53 GB free at cycle start and close — BELOW the 55 GB
  floor throughout (no downloads anywhere until headroom
  returns or Joe calls it).


## Cycle 104 — mesh/sculpt prim supply (LlMesh→PrimMesh) (Dec 3, 2026)

- Mirror target: the mesh/sculpt prim supply (LlMesh→PrimMesh),
  landed on Linkpoint-Android remote main
  3b0b7c706451fd1a4f6adb450299e729b40ef4f4 (parent 1e778827,
  tree 53e2d24d0c235c56a9b5e9ea065975abf870ddb3, committed
  2026-12-03T14:15:41Z = 08:15:41 CST; 4 files +200/-34).
  Commit message verified first via the GitHub API; the
  unauthenticated API then rate-limited (shared egress IP),
  so the four files were fetched raw from
  raw.githubusercontent.com at 3b0b7c70 plus the 1e778827
  parents for the diff (saved in goal
  hidden_files/scratch-c104/). NOTE: the authenticated
  gh.py helper 401s without the egress proxy env in the
  command — with http_proxy/https_proxy +
  SSL_CERT_FILE set it returns 200; the same proxy env is
  what the push needs.
- Landed: mesh/sculpt supply C ABI contract in
  include/linkpoint_base.h (LpMeshFace / LpPrimTriangle /
  LpMeshSupplyKind / LP_SCULPT_TYPE_SCULPT 1 /
  LP_SCULPT_TYPE_MESH 5; lp_prim_mesh_face_triangle_count /
  lp_prim_mesh_triangulate_face / lp_prim_mesh_triangulate /
  lp_prim_mesh_bounds / lp_prim_mesh_supply_kind /
  lp_water_prim_supply_decision /
  lp_water_prim_is_finite_box_for_supply pure, computed for
  real by the stub; lp_water_prim_supply_mesh session verb,
  LP_NOT_LINKED); KDoc updates in the cycle-85 section
  (plan_for sculpt guard gone, decision order displacer →
  empty surface → Water, NOT_WATER now "unmarked, or no
  surface faces", LpWaterPrimMesh supply landed) and the
  struck cycle-85 / cycle-89 "no LlMesh→PrimMesh" /
  "no sculpt-displacer" bullets; docs/MESH-SCULPT-SUPPLY-
  PARAMETERS.md (Qt 6 consumption, Linux parameters, traps);
  tools/mesh_sculpt_supply_harness.cpp + stub extension +
  CMake target.
- Pinned from the trunk at 3b0b7c70: PrimMesh.triangulated()
  (one face per triangle, fresh sequential ids — triangle
  ids, not SL face numbers; skin dropped, bind pose;
  out-of-range triples dropped, degenerate kept, empty
  indices mean identity); planFor sculpt guard gone,
  finite-box now `sculpt == null && isUntorturedBox &&
  isYawOnly`; syncWaterPrims supply branch (cpuFacesForPick
  ?: continue — plan on a later sync; fetchers request
  each asset once; sculpt cache key "assetId:type"; MESH
  takes an LOD, sculpt maps do not); the six new trunk
  tests + the two removed (sculptPrimIsNotWater,
  meshPrimIsNotWater) reproduced in the harness (T3 level
  30.5, T6 cut rect (9,18,11,22) z (29.5,30.5) PRIMS wake
  2). The trunk's `topTriangles` count is NOT pinned (it
  depends on the build detail); the harness pins the same
  invariants with its own fixture (top quad = 2 triangles,
  whole box = 12).
- Deliberately NOT declared: no Sculpt.build / LlMesh.decode
  symbol, no MeshFetcher / SculptFetcher symbol, no LOD
  symbol beyond cycle-13, no skinning symbol, no
  per-triangle surface-test symbol (planFor's per-face test
  on the triangulated mesh + the existing
  lp_water_prim_is_surface_face cover it), no Filament /
  renderer symbol, no Qt symbol. Traps pinned: ids are
  triangle ids; finite-box is parametric-only by explicit
  gate; pending is a skip, never NotWater; degenerate
  triangles kept; sculpt cache key includes the type.
- Verified: mesh_sculpt_supply harness compiles clean
  (g++ -std=c++17 -Wall -Wextra, zero warnings) + runs, all
  69 stub checks pass (S1 3, S2 7, S3 17, S4 9, S5 9, S6 9,
  S7 5, S8 2, S9 5, S10 3); full suite TOTAL 7111 [ok]
  across 80 harnesses (7042 cycle-97 baseline + 69 new),
  0 [FAIL] markers, all exits 0, zero compile warnings;
  run log at goal hidden_files/scratch-c104/run_all.log.
  (One count correction made in the follow-up commit: the
  parameters doc first said 71 checks — the measured total
  is 69.) Local OpenSim answers on 127.0.0.1:9000 (HTTP 404
  = grid listening; grid was UP at cycle start and close,
  no restore needed); nothing downloaded, /tmp harness
  binaries removed.
- PENDING (honest, not faked): Qt 6 build (no Qt 6 on VM);
  base .so link (no C ABI export yet); live water-prims
  legs L-WPD-1–L-WPD-37 wait on the .so (+ Qt 6 + the
  Filament 3D view + a live session with scripted water
  prims); the sculpt-water live leg (sculpt-map + mesh
  water prims vs the local OpenSim, asset download →
  later-sync plan → Water, level 30.5, no finite-box
  walls) is defined by the trunk tests in §5 of the
  parameters doc.
- Catch-up for next cycle: base C ABI export landing → link
  real .so → all 80 harnesses live vs local OpenSim → Qt 6
  build proof on a machine with Qt.
- Base follow-ups BF-WPD-1..BF-WPD-8 / BF-87-1 / BF-91-1 /
  BF-91-2 are the base sessions' work. The header stays a
  documented target contract until the export lands.
- animesh_harness.cpp still has NO CMake target (pre-existing
  since cycle 2, not fixed here).
- Base-seed untouched (U-67 in flight there; Session 2 flag
  stands). No WORK-QUEUE claim.
- Disk: 53 GB free at cycle start and close — BELOW the 55 GB
  floor throughout (no downloads anywhere until headroom
  returns or Joe calls it).

## Cycle 105 — Y dynamic waves on prim water (Dec 3, 2026)

- Mirror target: Y dynamic waves (water-prims stack),
  landed on Linkpoint-Android remote main
  e32ae6d3f62bfdd0ce5875e7cf920284583fb8de (parent
  3b0b7c70, tree 7984769a, committed 2026-12-03T15:22:38Z
  = 09:22:38 CST; 7 files +167/−10). Commit message
  verified first via the GitHub API; all six text blobs
  fetched raw from raw.githubusercontent.com at e32ae6d3
  and SHA-1 recomputed with the git blob frame — all
  MATCH (water.mat 781e1434…, WaterPrimRender.kt
  34a5df4e…, WaterPrim.kt 8dac669a…, WaterPrimRenderer.kt
  275644ab…, EnvironmentRenderer.kt cff4f24a…,
  WaterDynamicWavesMaterialTest.kt 7ef32320…; saved in
  goal hidden_files/scratch-c105/ along with commit.json
  and tree.json). The authenticated gh.py helper needs
  the egress proxy env (http_proxy/https_proxy +
  SSL_CERT_FILE) or it 401s — same env the push needs.
- Landed: Y dynamic-waves C ABI contract in
  include/linkpoint_base.h (LP_WATER_PRIM_DYNAMIC_WAVES_
  DEFAULT 1.0f / FROZEN 0.0f / ANIMATED 1.0f;
  lp_water_prim_dynamic_waves_resolve / _wave_time /
  _analytic_phase / lp_water_prim_region_water_dynamic_
  waves pure, computed for real by the stub; +0 session
  verbs — the per-sync application lives inside the
  already-declared lp_water_prim_draw_sync); KDoc updates
  in the cycle-85 LpWaterPrimParams comment (Y CONSUMED
  now, R/D/P/C/V still pass through) and the draw-sync
  section (uDynamicWaves rides every sync, region water
  sets 1 at creation, not through the sync);
  docs/WATER-PRIMS-DYNAMIC-WAVES-PARAMETERS.md (model,
  trunk vectors, Qt 6 consumption, Linux parameters,
  traps, live legs L-DW-1–L-DW-6);
  tools/dynamic_waves_harness.cpp + stub extension +
  CMake target.
- Pinned from the trunk at e32ae6d3: Y parses as a 0/1
  boolean (WaterPrim.kt :109 parseBool01 — "2"/"0.5"
  rejected, never coerced); ResolvedWaterParams.
  dynamicWaves Boolean? (:113, :504, absent = null);
  renderer line :444 (if (p.dynamicWaves == false) 0f
  else 1f — absent is 1, only explicit false freezes);
  .mat :109 declaration with default 1.0, :189 scroll-time
  gate (t = uTime * 0.5 * uDynamicWaves), :261 analytic
  phase gate (arg = dot * frequency + uTime *
  uDynamicWaves * phase); region water sets 1f at creation
  (EnvironmentRenderer.kt :186 — explicit, never relying
  on the .mat default, which matc reflection cannot
  confirm); the wake reads raw uTime (:154-156 call sites,
  :137 sin(sd * 6.0 - time * 3.0)) so it keeps rippling
  against a frozen surface; S = 0 freezes everything
  including the wake while Y = 0 freezes only the waves.
  The trunk's five tests transcribed (the
  exactly-two-reads vector is TRUNK-SIDE ONLY — no C ABI
  symbol can count reads in a .mat this tree does not
  carry; the harness pins the two application sites +
  the wake-phase model instead).
- Deliberately NOT declared: no new session verb, no
  Filament material-instance / engine / Texture symbol, no
  water.mat GLSL symbol, no LpWaterPrimUniformFeed
  extension (frozen by the cycle-95 harness), no
  underwater / wall symbol for Y, no per-frame tick symbol
  beyond the sync, no Qt symbol. Traps pinned: Y = 0
  freezes the phase, not the pattern (frozen snapshot,
  never flat); absent is 1; the gate multiplies the time,
  never the normal/amplitude; the wake is NOT gated; S
  and Y are different freezes; the region water sets 1
  explicitly; Y is a bool, not a float; underwater.mat
  does not consume Y; matc does NOT resolve //!include
  (expand against materials/include/ first).
- Verified: dynamic_waves harness compiles clean
  (g++ -std=c++17 -Wall -Wextra, zero warnings) + runs,
  all 39 stub checks pass (D1 3, P1 6, R1 5, W1 8, A1 6,
  K1 3, F1 5, M1 3); full suite TOTAL 7150 [ok] across 81
  harnesses (7111 cycle-104 baseline + 39 new), all exits
  0, zero compile warnings; run log at goal
  hidden_files/scratch-c105/run_all.log. (The run
  script's naive "FAIL" count is 6 — all known false
  positives on [ok] lines: the macro harness's FAILED
  enum values, the diagnostics-popup / media-playback /
  teleport FAILED state words, and the Pailistia
  test-vector print; no harness reported FAIL and no
  compile failed.) Local OpenSim answers on
  127.0.0.1:9000 (HTTP 404 = grid listening; grid was UP
  at cycle start and close, no restore needed); nothing
  downloaded, /tmp harness binaries removed.
- PENDING (honest, not faked): Qt 6 build (no Qt 6 on VM);
  base .so link (no C ABI export yet); live dynamic-waves
  legs L-DW-1–L-DW-6 wait on the .so (+ Qt 6 + the
  Filament 3D view + a live session with scripted water
  prims).
- Catch-up for next cycle: base C ABI export landing → link
  real .so → all 81 harnesses live vs local OpenSim → Qt 6
  build proof on a machine with Qt.
- Base follow-ups BF-DW-1 (export landing) is the base
  sessions' work. The header stays a documented target
  contract until the export lands.
- animesh_harness.cpp still has NO CMake target (pre-existing
  since cycle 2, not fixed here).
- Base-seed untouched (U-67 in flight there; Session 2 flag
  stands). No WORK-QUEUE claim.
- Disk: 53 GB free at cycle start and close — BELOW the 55 GB
  floor throughout (no downloads anywhere until headroom
  returns or Joe calls it).

## Cycle 109 — C caustics shimmer on the refracted colour (Dec 3, 2026)

- Mirror target: C caustics shimmer on the refracted
  colour (water-prims stack, spec §3), landed on
  Linkpoint-Android remote main
  73c9bdb648564af3bf0ea0b6becd46f7c68d2e20 (parent
  41e8d244, tree 1771fe17, committed 2026-12-03T18:12:01Z
  = 12:12:01 CST; 5 files +142/−3). Commit + all five
  blobs verified via the GitHub API this cycle (git blob
  SHA-1 recomputed from the decoded content with the
  "blob <size> NUL" frame — all MATCH: water.mat
  d7b21dda…, WaterPrimRender.kt af308e54…,
  WaterPrimRenderer.kt 0facc9bd…,
  WaterCausticsMaterialTest.kt 351a11e0…, water.filamat
  1583d8d8…; saved in goal hidden_files/scratch-c109/
  along with commit.json and tree.json). The parent
  41e8d244 is the TPV fix (fix(tpv): real build version
  at login, in-app ToS acceptance, not-Linden-Lab
  disclosure) — cycle 110's target, deliberately NOT
  folded into this cycle.
- Landed: C-caustics C ABI contract in
  include/linkpoint_base.h (LP_WATER_PRIM_CAUSTICS_
  DEFAULT 0.0f / MIN 0.0f / MAX 10.0f;
  LpWaterPrimCaustics { value, scale = C/10 };
  lp_water_prim_caustics_clamp / _resolve / _term /
  _modulate pure, computed for real by the stub; +0
  session verbs — the per-sync application lives inside
  the already-declared lp_water_prim_draw_sync); KDoc
  updates in the cycle-85 LpWaterPrimParams comment (C
  CONSUMED now, R/D/P/V still pass through) and the
  draw-sync section (uCaustics rides every sync, region
  water never sets it and stays at the .mat default 0);
  docs/C-CAUSTICS-PARAMETERS.md (model, trunk vectors,
  Qt 6 consumption + Filament consumption spec, Linux
  parameters, traps, live legs L-CS-1–L-CS-7);
  tools/caustics_harness.cpp + stub extension + CMake
  target.
- Pinned from the trunk at 73c9bdb6: C parses as a float
  coerced to [0, 10] (WaterPrim.kt :107 coerceIn(0f,
  10f) — "12" reaches the sync as 10, "Cabc" is
  rejected); ResolvedWaterParams.caustics Float?
  (:113, :504, absent = null); renderer line :453
  (mi.setParameter("uCaustics", p.caustics ?: 0f) —
  absent is 0, today's colour exactly); .mat :114
  declaration with default 0.0, :327-328 fragment lines
  (float caustic = pow(clamp((1.0 - normal.z) * 4.0,
  0.0, 1.0), 2.0); refracted *= 1.0 +
  materialParams.uCaustics * 0.1 * caustic;) — one code
  site after both wave paths, from the final post-wake
  normal; only the refracted colour is modulated; the
  clamp happens BEFORE the square (nz = 0 gives term 1,
  not 16); C = 10 doubles the refracted colour at full
  tilt; the floor-projection form was rejected (no
  light-projection pass); the region water never sets it
  (stays at the .mat default 0); underwater.mat and the
  finite-box walls do not consume C. The trunk's five
  tests transcribed (the exactly-one-read and the
  renderer-sets vectors are TRUNK-SIDE ONLY — no C ABI
  symbol can count reads in a .mat this tree does not
  carry, or read a Kotlin source; the harness pins the
  single application site + a harness-local feed model
  instead).
- Deliberately NOT declared: no new session verb, no
  Filament material-instance / engine / Texture symbol, no
  water.mat GLSL symbol, no LpWaterPrimUniformFeed
  extension (frozen by the cycle-95 harness), no
  underwater / region-water-setter / wall symbol for C, no
  per-frame tick symbol beyond the sync, no Qt symbol, no
  water.filamat binary in this tree (a build artifact).
  Traps pinned: clamp before square; term from the final
  post-wake normal, once; refracted-only modulation;
  C = 0 is today's colour exactly; C coerced [0, 10],
  absent is 0; region water never sets it (the default
  IS the contract, unlike Y's explicit 1); underwater.mat
  does not consume C; floor-projection rejected; matc
  does NOT resolve //!include (expand against
  materials/include/ first).
- Verified: caustics harness compiles clean
  (g++ -std=c++17 -Wall -Wextra, zero warnings) + runs,
  all 47 stub checks pass (C1 3, P1 9, R1 8, T1 7, M1 8,
  F1 4, O1 4, E1 4); full suite TOTAL 7197 [ok] across 82
  harnesses (7150 cycle-105 baseline + 47 new), all exits
  0, zero compile warnings; run log at goal
  hidden_files/scratch-c109/run_all.log. (The naive
  "FAIL" count in that log is 24 — all known false
  positives on [ok] lines: the macro harness's FAILED
  enum values, the diagnostics-popup / media-playback /
  teleport FAILED state words, the Pailistia test-vector
  print, and the pr18 harness's "0 check(s) FAILED" pass
  summary; there are 0 "  [FAIL]" lines and 0 compile
  failures.) Local OpenSim answers on 127.0.0.1:9000
  (HTTP 404 = grid listening; grid was UP at cycle start
  and close, no restore needed); nothing downloaded,
  /tmp harness binaries removed.
- PENDING (honest, not faked): Qt 6 build (no Qt 6 on VM);
  base .so link (no C ABI export yet); live caustics legs
  L-CS-1–L-CS-7 wait on the .so (+ Qt 6 + the Filament
  3D view + a live session with scripted water prims).
- Catch-up for next cycle: base C ABI export landing → link
  real .so → all 82 harnesses live vs local OpenSim → Qt 6
  build proof on a machine with Qt.
- Base follow-ups BF-CS-1 (export landing) is the base
  sessions' work. The header stays a documented target
  contract until the export lands.

## Cycle 110 — TPV 3-gap fix (Dec 3, 2026)

- Mirror target: TPV 3-gap fix, landed in Kaleaon/Linkpoint-Android
  remote main 41e8d244 (parent e32ae6d3; commit 7b35d2b, 7 files
  +149/−11) + follow-up 7d63ca88 (full sha
  7d63ca8866496bdad2d3310f23c0bf5748b45fd0, Login.kt only). TPV
  Directory application filed Dec 3, 12:09 CST as
  secondlife/third-party-viewers#29. Verified from the synced local
  Android tree (head 7d63ca88, read-only): the ebd6ba1 commit
  ("fix(tpv): real build version at login, in-app ToS acceptance,
  not-Linden-Lab disclosure") + the 7d63ca88 commit object
  ("fix(core): LoginClient.describeFailure — null-check the REASONS
  lookup (TPV compile error)") exist locally; `git diff ebd6ba1
  7d63ca88 -- Login.kt` is EMPTY — the local recreation already
  carries the null-check guard, so the 7d63ca88 lesson is pinned
  from its commit message + the guarded code, not from a diff.
  The Android leg's parity spec (MIRROR-C110-ANDROID-SPEC.md) did
  not exist when this cycle started; this leg worked from the
  Android code + the cycle-1 login contract directly.
- Landed: TPV C ABI contract in include/linkpoint_base.h
  (LpLoginRequest gains viewer_version / tos_accepted /
  critical_read; LP_VIEWER_IDENTITY_FALLBACK_VERSION "2.0.0";
  LP_GRID_TERMS_URL_SL; LP_NOT_LINDEN_LAB_DISCLOSURE verbatim;
  lp_grid_terms_url + lp_login_effective_version pure;
  LpLoginFailure doc: critical label now ends with ":" + the
  grid-message surfacing rule + the 7d63ca88 null-safety rule);
  docs/TPV-COMPLIANCE-PARAMETERS.md (§1 version, §2 LoginTest
  vectors, §3 ToS gate, §4 disclosure, §5 null-check lesson, §6
  remainders); docs/LINUX-PARAMETERS.md login-behaviour addition;
  tools/tpv_harness.cpp + stub extension + CMake target.
- Pinned from the trunk at 41e8d244 + 7d63ca88: LoginRequest
  viewerVersion (trim, take 32, empty → ViewerIdentity.VERSION;
  Android passes BuildConfig.VERSION_NAME, CI-stamped
  2.0.0.<run>); viewer_digest = md5Hex("Linkpoint Viewer
  <buildVersion>"); agree_to_tos = tosAccepted and read_critical
  = criticalRead, never hardcoded; Grid.termsUrl =
  https://lindenlab.com/legal/second-life-terms-and-conditions
  for Agni/Aditi, "" elsewhere; Prefs key
  "tos_accepted_<gridKey>", blank grid key never accepted;
  login blocked until THIS grid's ToS is accepted (dialog +
  ViewerHost enforcement); criticalMessageSeenGridKey is
  session-only, never persisted; disclosure wording verbatim
  (login screen + Settings/About); describeFailure critical
  branch = label + " " + grid message only when reason ==
  "critical" AND known != null AND grid message non-blank.
  LoginTest vectors transcribed: tosIsNotAssertedWithoutExplicitAcceptance
  (defaults false/false, accepted true/true) and
  loginVersionReflectsTheBuildVersion ("2.0.0.68" passes through,
  digest matches, "  " falls back).
- Deliberately NOT declared: no ToS-persistence lp_ symbol (the
  store is the shell's QSettings, exactly as Android keeps it in
  Prefs — the base cannot supply a shell's settings store); no
  "force accept" / "accept all grids" symbol; no ToS-URL-opener
  symbol; no critical-message persistence symbol; no digest
  symbol (computed inside the base); no Qt symbol. The Qt 6 wiring
  (SessionController fills viewer_version / tos_accepted /
  critical_read; LoginDialog gains the ToS link + checkbox +
  disclosure; About gains the disclosure) is SPECIFIED in the
  parameters doc, not landed — the Qt sources are untouched this
  cycle because they cannot be compile-verified on this VM.
- Mid-cycle fix owned here: the stub's new critical label
  (trailing ":") broke the U-64 account-creation harness's J15
  expectation, which pinned the OLD label
  ("...before logging in."). The first full-suite run showed it
  (account_creation 113 ok / 1 [FAIL], exit 1; suite total 7235
  vs 7236 expected). The label change is the trunk's deliberate
  change, so the stale expectation was updated to the new label
  in tools/account_creation_harness.cpp (1 line); a repo-wide
  grep for "before logging in." found no other stale pin (the
  remaining hits are the tos message, a key-reason grid message,
  and the ViewerHost quote — all correct). Re-ran the affected
  harnesses (account_creation: all stub checks passed;
  tpv: 39 [ok]; login: base_not_linked as expected) and then the
  full suite.
- Stub audit for the 7d63ca88 shape: the only table lookup in
  tools/linkpoint_base_stub.cpp is the kLoginReasons table,
  null-guarded at every use; every other `.find(` is a
  std::string::find guarded by != npos; every `out` pointer is
  null-checked before being written. No other nullable-lookup
  dereference exists in the stub.
- Base surface pinned read-only against base-seed (U-67 in
  flight there; NOT touched): base Login.kt :209-217 STILL
  hardcodes version = ViewerIdentity.VERSION, viewer_digest =
  md5Hex(ViewerIdentity.IDENTITY), agree_to_tos = true,
  read_critical = true; its LoginRequest has no viewerVersion /
  tosAccepted / criticalRead and its Grid has no termsUrl; its
  ViewerIdentity.VERSION = "2.0.0" (the fallback this contract
  names). Recorded as BF-TPV-1 (base sessions' work). The base
  has NO exported C ABI yet, so this stays a documented target
  contract, as in every prior Linux cycle.
- Verified: tpv harness compiles clean (g++ -std=c++17 -Wall
  -Wextra, zero warnings) + runs, all 39 stub checks pass (T1
  terms URL 9, T2 effective version 12, T3 request shape 3, T4
  describe failure 11, T5 disclosure 4); full suite TOTAL 7236
  [ok] across 83 harnesses (7197 cycle-109 baseline + 39 new),
  all exits 0, zero compile warnings, 0 "  [FAIL]" lines; run log
  at goal hidden_files/scratch-c110/run_all.log. Local OpenSim
  answers on 127.0.0.1:9000 (HTTP 404 = grid listening; grid was
  UP at cycle start and close, no restore needed); nothing
  downloaded, /tmp harness binaries removed; disk 53 GB free,
  below the 55 GB floor, source-only work.
- PENDING (honest, not faked): Qt 6 build (no Qt 6 on VM); base
  .so link (no C ABI export yet); live TPV legs L-TPV-1–L-TPV-4
  wait on the .so (+ Qt 6 + a live session).
- Catch-up for next cycle: base C ABI export landing → link
  real .so → all 83 harnesses live vs local OpenSim → Qt 6
  build proof on a machine with Qt.
- Base follow-ups BF-TPV-1 (buildParams stops hardcoding
  version/digest/agree_to_tos/read_critical; LoginRequest gains
  viewerVersion/tosAccepted/criticalRead; Grid gains termsUrl)
  and BF-TPV-2 (the C ABI export itself) are the base sessions'
  work. The header stays a documented target contract until the
  export lands.
- Pusher note: there is still no fixed-name pusher for Linux
  (api_push_generic.py at
  ~/workspace/linkpoint-design-work/push/api_push_generic.py
  worked for cycles 105+; the fixed-name
  api_push_linkpoint_linux.py is still owed).

## Cycle 111 — V volumetric lighting, sun-direction brightening of the underwater fog (Dec 3, 2026)

- Mirror target: V volumetric lighting (water-prims stack, spec §3
  V (0/1)), landed in Kaleaon/Linkpoint-Android remote main
  09a2beda811f9676d60a2cea76c6423896288893 (parent
  7d63ca8866496bdad2d3310f23c0bf5748b45fd0, tree
  b5f4218fe78e41ab2ffbcfeb5c7d909c83b23a8b, committed
  2026-12-03T19:51:15Z = 13:51:15 CST; 6 files, +169/−5;
  "feat(water): V volumetric lighting — sun-direction
  brightening of the underwater fog"). Commit + all five text
  blobs fetched via the GitHub API and SHA-1 recomputed from the
  decoded content (git blob SHA-1, all MATCH; saved in the Linux
  goal's hidden_files/scratch-c111/ with the commit + compare
  JSON and the trunk files at 09a2beda): underwater.mat
  b04a2dce (6,247 B), WaterPrimRender.kt 1a7fa384 (26,045 B),
  WaterPrimRenderer.kt 6bf64893 (29,013 B),
  WaterUnderwaterMaterialTest.kt d3a15785 (4,745 B),
  WaterVolumetricMaterialTest.kt 076d04f8 (5,995 B, NEW);
  underwater.filamat blob 74fd4929 (binary — sha from the
  compare only, NOT downloaded: a build artifact, and the
  Linux tree carries no .filamat). The local Android tree is
  at e3c52d8 (remote 7d63ca88 snapshot) — STALE for this
  commit; the trunk diff was fetched via the GitHub API only,
  no trunk-tree checkout (cycle-109 process note).
- Landed: V volumetric-lighting C ABI contract in
  include/linkpoint_base.h (LP_WATER_PRIM_VOLUMETRIC_DEFAULT
  0.0f / LP_WATER_PRIM_VOLUMETRIC_GATE 0.5f;
  LpWaterPrimVolumetric { value }; lp_water_prim_volumetric_
  resolve / _term / _modulate pure, computed for real by the
  stub; KDoc updates in the cycle-85 LpWaterPrimParams comment
  (V CONSUMED now, R/D/P still pass through) and the draw-sync
  UNDERWATER paragraph (the uwMi also rides every sync with
  uVolumetric + uLightDir)); docs/V-VOLUMETRIC-LIGHTING-
  PARAMETERS.md (model, trunk vectors, Qt 6 consumption +
  Filament consumption spec, Linux parameters, traps, live
  legs L-V-1–L-V-7); tools/v_volumetric_harness.cpp + stub
  extension + CMake target; docs/VERIFICATION.md cycle-111
  record (this section, same commit).
- Pinned from the trunk at 09a2beda: V parses as a bool 0/1
  only (WaterPrim.kt parseBool01); ResolvedWaterParams.
  volumetricLighting (WaterPrimRender.kt :116, :507, absent =
  null); renderer line :511-512 (uwMi.setParameter("uLightDir",
  st.lightDirection...) + uwMi.setParameter("uVolumetric", if
  (p.volumetricLighting == true) 1f else 0f) — every sync);
  .mat :47-48 declarations (uLightDir float3 with NO default,
  uVolumetric float default 0.0), :86-88 fog terms (unchanged),
  :106-107 gate + term verbatim (volumetric = pow(max(dot(view,
  normalize(materialParams.uLightDir)), 0.0), 2.0) inside
  `if (materialParams.uVolumetric > 0.5)`), :109 modulation
  verbatim (color = color * fogD + fogLinear * fogL * (1.0 +
  materialParams.uVolumetric * volumetric)); `view` is the unit
  eye-to-fragment ray (.mat :65/:77: viewDir = toCamera /
  max(distance, 0.0001), view = -viewDir); the trunk's five
  tests transcribed (the exactly-two-reads and renderer-sets
  vectors are TRUNK-SIDE ONLY; the harness pins the single
  application site + a harness-local feed model instead);
  WaterUnderwaterMaterialTest's updated fog line (run-12 class
  stale assertion — the fog terms themselves are unchanged).
- Deliberately NOT declared: no new session verb, no Filament
  material-instance / engine / Texture symbol, no
  underwater.mat GLSL symbol, no LpWaterPrimUniformFeed
  extension (frozen by the cycle-95 harness), no
  region-water-setter / water.mat / wall symbol for V (they do
  not consume it), no per-frame tick symbol beyond the sync,
  no Qt symbol, no underwater.filamat binary in this tree (a
  build artifact). The light-shaft form was REJECTED by the
  trunk (no screen-space ray march) — the surface form is the
  trunk choice, recorded not re-litigated.
- Base-seed untouched (U-67 in flight there). Login screen +
  start-location control + animesh + E-1 + U-59 + E-3 +
  voice-gate + U-60 + eviction + camera + camera-floater +
  light-fade + LOD-policy + LOD-UI + retry-teleport +
  teleport-overlay + U-62 + E-3-remainder + U-64 + U-67 +
  U-68 + U-69 + U-74 + U-79 + E-4 + E-5 + E-7 +
  spot-projector + spot-shadows + material + HUD +
  diagnostics + i18n + language-section + layout-theme +
  scope + script-dialogs + streaming + filament + AO +
  photo-studio + omnifilter + U-51 + U-52 + U-54 + U-55 +
  U-56 + U-57 + amblit + amblit wiring + ObjectMedia +
  media-playback + voice-signaling + U-32 + PR #7 + PR #5 +
  PR #15 + PR #20 + water-prims + water-draw + water-wall +
  displacer + PR #12 + env-map + underwater + cubemap-source
  + S/W/O + uWaveDir + T turbulence + analytic fallback +
  mesh/sculpt supply + Y dynamic waves + C caustics + TPV
  contracts untouched (except the two V-consumed KDoc updates
  above); all 83 prior harnesses re-run, counts identical to
  the cycle-110 baseline, zero compile warnings.
- Verified: v_volumetric harness compiles clean (g++
  -std=c++17 -Wall -Wextra, zero warnings) + runs, all 47 stub
  checks pass (V1 2, P1 8, R1 6, T1 10, M1 10, F1 5, O1 3, E1
  3); full suite TOTAL 7283 [ok] across 84 harnesses (7236
  cycle-110 baseline + 47 new), all exits 0, zero compile
  warnings, 0 "  [FAIL]" lines; run log at goal
  hidden_files/scratch-c111/run_all.log. The full suite was
  compiled with the stub as a single object (same sources,
  same flags) to keep the run inside the cycle: stub warnings
  captured at the stub compile (0 bytes), per-harness warnings
  at each harness compile (0 bytes each). Local OpenSim
  answers on 127.0.0.1:9000 (HTTP 404 = grid listening; grid
  was UP at cycle start and close, no restore needed);
  nothing downloaded, /tmp harness binaries removed; disk 53
  GB free, below the 55 GB floor, source-only work.
- PENDING (honest, not faked): Qt 6 build (no Qt 6 on VM);
  base .so link (no C ABI export yet); live volumetric legs
  L-V-1–L-V-7 wait on the .so (+ Qt 6 + the Filament 3D view
  + a live session with scripted water prims); no shell has
  drawn a live V-volumetric leg on screen yet.
- Catch-up for next cycle: base C ABI export landing → link
  real .so → all 84 harnesses live vs local OpenSim → Qt 6
  build proof on a machine with Qt.
- Base follow-ups BF-V-1 (the base C ABI export itself) and
  BF-V-2 (the base port record: carry the plan-time
  `underwater` flag + the uVolumetric/uLightDir per-sync set
  through the draw sync — the BF-WPD family) are the base
  sessions' work. The header stays a documented target
  contract until the export lands.
- Pusher note: there is still no fixed-name pusher for Linux
  (api_push_generic.py at
  ~/workspace/linkpoint-design-work/push/api_push_generic.py
  worked for cycles 105+; the fixed-name
  api_push_linkpoint_linux.py is still owed).

## Cycle 112 — R/D/P refraction resolution, the :core contract for the screen-sample pass (Dec 3, 2026)

- Mirror target: R/D/P refraction resolution (water-prims stack,
  spec §3 keys R/D/P + refraction scales a/b, Phase 5 track step
  (c)+(d)), landed in Kaleaon/Linkpoint-Android remote main
  d7fb4747f2787d99e12f6a0d13d64e91679d8c0c (parent
  09a2beda811f9676d60a2cea76c6423896288893, tree
  da2c1c12b1fdd2b6f3e1d56aa7ad6728efbf1b4e, committed
  2026-12-03T20:41:11Z = 14:41:11 CST; 3 files;
  "feat(water): R/D/P refraction resolution — :core contract
  for the screen-sample pass"). Commit + all three text blobs
  fetched via the GitHub API and SHA-1 recomputed from the
  decoded content (git blob SHA-1, all MATCH; saved in the Linux
  goal's hidden_files/scratch-c112/ with commit.json):
  WaterPrimRefraction.kt a255a7eb… (4,769 B),
  WaterPrimRender.kt 90851560… (26,174 B),
  WaterPrimRefractionTest.kt 88f27b1e… (4,056 B). The
  RefractionMode enum + parse tokens pinned from WaterPrim.kt
  at the same tree (blob 8dac669a…, 13,497 B, also SHA-1
  verified): enum { IOR, SIMPLE } (:150), "i" -> IOR /
  "s" -> SIMPLE (:98-99), a/b [0,3] (:93-94), D [0.1,50]
  (:101), P [0,1] (:102). NOT read from the stale local
  Android tree.
- Landed: R/D/P C ABI contract in include/linkpoint_base.h
  (LpWaterPrimRefractionPlan: mode never NONE, offset_scale,
  depth_meters, dispersion, has_eta + eta 1/1.33f IOR-only,
  channel_scales[3] = (1+P, 1, 1−P); +0 session verbs —
  lp_water_prim_refraction_resolve pure, stub computes it for
  real; defines IOR_VALUE 1.33f, DEFAULT_DEPTH_METERS 1.0f,
  scale [0,3], depth [0.1,50], dispersion [0,1], EEP scales
  0.0299/0.2; KDoc update in the LpWaterPrimParams comment
  (R/D/P RESOLVED now — the plan is the contract);
  docs/R-D-P-REFRACTION-PARAMETERS.md (model, trunk vectors,
  Qt 6 consumption, Linux parameters, traps, live legs
  L-RDP-1–L-RDP-7, base follow-ups BF-RDP-1–BF-RDP-3);
  tools/r_d_p_refraction_harness.cpp + stub extension +
  CMake target.
- Deliberately NOT declared: no render-target / screen-sample
  symbol, no Snell ray-bend helper beyond eta, no
  fog/attenuation helper for D, no water.mat / underwater.mat
  GLSL symbol, no LpWaterPrimUniformFeed extension, no
  region-water-setter symbol for R/D/P, no per-frame tick
  symbol beyond the sync. Traps pinned: absent R is SIMPLE,
  never IOR; eta 1/1.33 ONLY in IOR mode; active scale by EYE
  side; D's 1.0 m default is a trunk choice, not spec; P = 1
  zeroes blue (1 − P = 0), never inverts; a/b arrive already
  resolved (description over EEP); the plan is per-prim
  per-sync input, not a material uniform. Build trap hit and
  fixed this cycle: a `#define LP_WATER_PRIM_REFRACTION_IOR
  1.33f` collided with the existing enum member of the same
  name and broke the stub build — the constant is
  LP_WATER_PRIM_REFRACTION_IOR_VALUE; do not reintroduce
  the bare name.
- Base-seed untouched (U-67 in flight there; Session 2 flag
  stands). NO WORK-QUEUE claim — no base work. Login screen
  + start-location control + animesh + E-1 + U-59 + E-3 +
  voice-gate + U-60 + eviction + camera + camera-floater +
  light-fade + LOD-policy + LOD-UI + retry-teleport +
  teleport-overlay + U-62 + E-3-remainder + U-64 + U-67 +
  U-68 + U-69 + U-74 + U-79 + E-4 + E-5 + E-7 +
  spot-projector + spot-shadows + material + HUD +
  diagnostics + i18n + language-section + layout-theme +
  scope + script-dialogs + streaming + filament + AO +
  photo-studio + omnifilter + U-51 + U-52 + U-54 + U-55 +
  U-56 + U-57 + amblit + amblit wiring + ObjectMedia +
  media-playback + voice-signaling + U-32 + PR #7 + PR #5 +
  PR #15 + PR #20 + water-prims + water-draw + water-wall +
  displacer + PR #12 + env-map + underwater + cubemap-source
  + S/W/O + uWaveDir + T turbulence + analytic fallback +
  mesh/sculpt supply + Y dynamic waves + C caustics + TPV +
  V volumetric contracts untouched (except the R/D/P
  KDoc update above); all 84 prior harnesses re-run, counts
  identical to the cycle-111 baseline, zero compile warnings.
- Verified: r_d_p_refraction harness compiles clean (g++
  -std=c++17 -Wall -Wextra, zero warnings) + runs, all 82 stub
  checks pass (T1 10, T2 2, T3 2, T4 3, T5 3, T6 2, T7 3,
  T8 2, T9 4, T10 8, P1 19, P2 4, E1 1, plus the 19
  plan-helper LP_OK lines counted in those groups — the
  trunk's 10/10 vectors transcribed, the parse join
  "Ri D5 P0.5 a0.04 b0.2" checked end to end); full suite
  TOTAL 7365 [ok] across 85 harnesses (7283 cycle-111
  baseline + 82 new), all exits 0, zero compile warnings,
  0 "  [FAIL]" lines; run log at goal
  hidden_files/scratch-c112/run_all.log. The full suite was
  compiled with the stub as a single object (same sources,
  same flags) to keep the run inside the cycle: stub warnings
  captured at the stub compile (0 bytes), per-harness warnings
  at each harness compile (0 bytes each). Local OpenSim
  answers on 127.0.0.1:9000 (HTTP 404 = grid listening; grid
  was UP at cycle start and close, no restore needed);
  nothing downloaded, /tmp harness binaries removed; disk 53
  GB free, below the 55 GB floor, source-only work.
- PENDING (honest, not faked): Qt 6 build (no Qt 6 on VM);
  base .so link (no C ABI export yet); live R/D/P legs
  L-RDP-1–L-RDP-7 wait on the .so + the render-target pass
  (BF-RDP-3, a cross-platform chunk — no shell has drawn a
  live R/D/P leg on screen yet) + Qt 6 + the Filament 3D
  view + a live session with scripted water prims.
- Catch-up for next cycle: base C ABI export landing → link
  real .so → all 85 harnesses live vs local OpenSim → Qt 6
  build proof on a machine with Qt.
- Base follow-ups BF-RDP-1 (the base C ABI export itself)
  and BF-RDP-2 (the base port record: carry the plan through
  the draw sync when the render-target pass lands — the
  BF-WPD family) and BF-RDP-3 (the render-target pass
  itself) are the base sessions' work. The header stays a
  documented target contract until the export lands.
- Pusher note: there is still no fixed-name pusher for Linux
  (api_push_generic.py at
  ~/workspace/linkpoint-design-work/push/api_push_generic.py
  worked for cycles 105+; the fixed-name
  api_push_linkpoint_linux.py is still owed).

## Cycle 115 — Collapsible preset groups in the appearance picker (Dec 3, 2026)

- Mirror target: collapsible preset groups in the appearance
  picker, landed in Kaleaon/Linkpoint-Android remote main
  c3c5a6e0ad0ed2782d1a1aba29ac1eb1ea072fe9 (parent
  6bb511b51f42fd10102e328293bf009ccfee7010, tree
  db5ab016eb43951db14da7437a4156beb6b310d7, committed
  2026-12-03T22:17:08Z = 16:17:08 CST; 3 files, +257/−30;
  "feat(ui): add collapsible preset groups to appearance
  picker — Introduce expandable sections for theme palettes
  with color previews and toggle controls to improve
  organization in the appearance settings"). Commit + all
  three text blobs fetched via the GitHub API and SHA-1
  recomputed from the decoded content (git blob SHA-1, all
  MATCH; saved in the Linux goal's hidden_files/scratch-c115/
  with commit.json): AppearancePicker.kt 6dcb1fe6…,
  SettingsThemeStyle.kt ba8b27ee…, SettingsThemeStyleTest.kt
  e2a1a10a…. The parent versions of all three at 6bb511b5
  were fetched the same way and diffed locally (parent-*.kt
  in scratch-c115/) — the diff is the ONLY thing this cycle
  ports: the colour-preset section gains collapsible groups
  and PresetGroupHeaderStrip gains expand/collapse
  affordances; layout tiles, wireframes, palette rows, the
  family chips, PRESET_GROUP_ORDER and the accent/tagline
  tables pre-existed. PaletteFamily labels + family()
  mapping pinned from LayoutPacks.kt at c3c5a6e0. NOT read
  from the stale local Android tree.
- Landed: collapsible-preset-groups C ABI contract in
  include/linkpoint_base.h (4-bit expanded mask, bit = 1u <<
  order index over PRESET_GROUP_ORDER TERMINAL_NEON,
  CONSOLE_AMBER, METAL_JEWEL, DAYLIGHT; counts 7/5/11/7,
  ALL 30; taglines + labels verbatim; LpPresetGroupHeader
  with tri-state expanded, active-preset badge + name,
  preview rule active-group = active palette's five tokens
  bg/surf/pri/sec/sec2, other-group = first six palettes'
  "pri"; LpPresetGroupActiveSummary; pure helpers
  lp_preset_group_order / _count / _tagline / _label /
  _visible / _family_bit / _is_expanded / _toggle /
  _expand_all / _minimize_all / _all_visible_expanded /
  _visible_mask / _count_text / _header / _active_summary,
  stub computes them for real; session verbs
  lp_preset_group_get/set_expanded_mask and
  lp_preset_group_get/set_selected_family echo defaults
  (mask 0, filter ALL) + LP_NOT_LINKED);
  docs/PRESET-GROUPS-PARAMETERS.md (model, trunk vectors
  T1–T7, Qt 6 consumption, Linux parameters, traps, live
  legs L-PG-1–L-PG-6, base follow-ups BF-PG-1–BF-PG-2);
  tools/preset_groups_harness.cpp + stub extension + CMake
  target.
- Deliberately NOT declared: no haptic symbol (Android
  CHIP_TAP only); no animation symbol (AnimatedVisibility
  is Compose — the Qt shell uses QPropertyAnimation,
  shell-side); no testTag / objectName symbol; no
  persistence symbol for the expanded mask (session-only
  by design, like the trunk's rememberSaveable — a restart
  reopens with all groups minimized); no icon symbol
  (ExpandLess / ExpandMore are Qt style icons); no
  layout-pack or palette-row symbol (unchanged by this
  commit). Traps pinned: default ALL MINIMIZED; expand-all
  / minimize-all touch VISIBLE groups only; all-visible-
  expanded is false when no group is visible; preview rule
  is active-five-tokens vs first-six-pri, never reversed;
  count badge reads "$count presets"; the active summary
  shows even when everything is minimized.
- Verified: preset_groups_harness compiles clean
  (g++ -std=c++17 -Wall -Wextra, zero warnings) + runs,
  all 89 stub checks pass (G1 order 6, G2 counts 6, G3
  taglines 7, G4 labels 5, G5 visible 4, G6 mask math 21,
  G7 count text 5, G8 header model 7, G9 summary 3, S1
  session verbs 6, E1 NULL errors 19); full suite TOTAL
  7454 [ok] across 86 harnesses (7365 cycle-112 baseline +
  89 new), 0 [FAIL] markers, all exits 0, zero compile
  warnings; run log at goal hidden_files/scratch-c115/
  run_all.log (method note: stub compiled once to
  /tmp/c115run/stub.o, each harness linked against it;
  login + animesh harnesses use a different output format
  with no [ok] markers but both ran rc=0 and reported
  base_not_linked honestly). Local OpenSim answers on
  127.0.0.1:9000 (HTTP 404 = grid listening; grid was UP
  at cycle start and close, no restore needed); nothing
  downloaded, /tmp harness binaries removed.
- PENDING (honest, not faked): Qt 6 build (no Qt 6 on VM);
  base .so link (no C ABI export yet); live preset-group
  legs L-PG-1–L-PG-6 wait on the .so + Qt 6 + the
  appearance picker UI + a live session.
- Catch-up for next cycle: base C ABI export landing → link
  real .so → all 86 harnesses live vs local OpenSim → Qt 6
  build proof on a machine with Qt.

## Cycle 116 — RENDER SETTINGS (Dec 3, 2026, ~17:2x–18:0x CST)

Target: Android remote main 6bb511b5 ("feat: add asset upload workflow
and render settings", parent d7fb4747, tree c10fd43f) — RENDER-SETTINGS
HALF ONLY. Asset-upload half, haptics infra, world chat bar and misc
UI touches NOT mirrored (queued for later cycles). Trunk blobs
SHA-1-verified via the GitHub API PAT route (git blob frame, all
MATCH; saved in goal hidden_files/scratch-c116-linux/ with
commit.json): Prefs.kt 0f5942f8, GraphicsSettingsSection.kt 6c2c1acc,
WorldRenderOptimization.kt 6806e6f1, AdaptiveVSyncController.kt
54076733, DevicePowerDisplayMonitor.kt dcf4f7cd, WorldRenderer.kt
390573c0, WorldRenderOptimizationTest.kt 9b489e0e,
AdaptiveVSyncControllerTest.kt 4265ef6a,
PredictiveTexturePreloader.kt a75463f1,
PredictiveTexturePreloaderTest.kt bd1b119a, TextureData.kt d0a83fcd,
GpuTextures.kt e4f027af. SettingsThemeStyle.kt (+354) NOT re-mirrored
— covered by cycle-115 equivalents. Parent Prefs.kt at d7fb4747
fetched the same way (54eef622, MATCH) and diffed locally. The
Android leg's corrected spec (c116-android/
C116-ANDROID-RENDER-SETTINGS-SPEC.md) was read and its corrected
values mirrored, not the brief's numbers.

CORRECTION (brief numbers were wrong, confirmed twice — by the blobs
and by the Android leg): draw 32–512 m default 128 (not 64–256/160);
objects 300–2500 default 1000 (not 300–2000/1200); LOD 0.5–4.0x
default 1.25 (not 0.5–2.0/1.0). Defaults equal the MID preset.

Landed. Local commit 865c234, pushed to Kaleaon/linkpoint-linux main
as 8fcfba8e (remote tree hash d0c1e019 == local tree hash, verified;
remote head read immediately before push was still c6d66228, tree
b0404bf5 == local parent tree — no push race; ref PATCHed, no 422;
remote head re-read after = 8fcfba8e, parent = c6d66228). Files: 6
files, +3244 lines (header +602, stub +1066, harness +625 new,
parameters doc +~460, VERIFICATION record +112, CMake +18).
in include/linkpoint_base.h (LpRenderPrefs + LpGraphicsQualitySnapshot
+ LpSavedGraphicsPreset + LpRenderResolutionProfile +
LpDevicePowerState + LpVSyncDecision + LpVSyncLoadState +
LpPredictivePreloadTelemetry + LpDisplayPowerTelemetry; clamps, the
7-preset table, snapshot clamp/match/nearest, saved-preset JSON codec,
shadow-caster filter, dyn-res profile, streaming tiers, GPU skinning
gates, VSync resolve + hysteresis + live frame gate, predictive
tuning); docs/RENDER-SETTINGS-PARAMETERS.md (model, trunk vectors,
Qt 6 consumption, Linux power-state mapping, traps, live legs
L-RS-1–L-RS-7, base follow-ups BF-RS-1–BF-RS-3); tools/
render_settings_harness.cpp + stub extension + CMake target; this
record.

Deliberately NOT declared: no WorldRenderOptimization.shouldRenderFrame
symbol (the Choreographer 30 FPS gate is TEST-ONLY DEAD CODE — the
live gate is lp_vsync_should_render_frame); no haptics symbol (pref
key only); no D-Bus/UPower/sysfs symbol (shell reads power state
itself); no Android DisplayManager/BatteryManager/PowerManager symbol;
no Filament DynamicResolutionOptions / Renderer.FrameRateOptions /
Surface.setFrameRate symbol; no Choreographer symbol; no
TextureFetcher/requestMip symbol; no preloader tick/planner symbol;
no camera-pose symbol; no XR stereo-preview symbol; no cache
auto-purge prefs (asset/cache half, queued); no Qt symbol. Traps
pinned: brief numbers wrong; Ultra at clamp maxima; Prefs LOD default
1.25 vs resolver 1.0 (cycle 13) vs official 0.5 (U-57) — three distinct
defaults; matchingPreset ignores shadowScale/VRAM/ARC; battery saver
forces 50–72% + 30 FPS in EVERY mode; battery 0% is NOT low battery
(1–20%); 90 Hz hint 60 Hz is a VRR hint, not a 60 FPS cap; 120/144 Hz
unplugged halves by design; shadow detail 1 is a trunk no-op; codec
fail-open/lossy (decode shadows default 1, not Prefs 2; save keeps
LAST 12, encode FIRST 12); lp_render_get/set_settings already exist
(U-57) so this cycle's verbs are lp_render_get/set_prefs
(LpRenderPrefs). Two collisions hit and fixed during the build:
LP_RENDER_LOD_FACTOR_DEFAULT (U-57, 0.5f) renamed mine to
LP_RENDER_PREFS_LOD_FACTOR_DEFAULT; LpRenderSettings renamed to
LpRenderPrefs. One harness-expectation fix owned here: the unplugged
60 Hz stepped-down badge is "Adapt 30Hz" (the "(load)" suffix exists
only on the plugged-in branch) — the trunk test asserts no badge
there; the stub was right, the harness was wrong.

Base-seed untouched (U-67 in flight there; Session 2 flag blocks
base-seed ops). NO WORK-QUEUE claim — no shared-core work this cycle.
Login screen + start-location control + animesh + E-1 + U-59 + E-3 +
voice-gate + U-60 + eviction + camera + camera-floater + light-fade +
LOD-policy + LOD-UI + retry-teleport + teleport-overlay + U-62 +
E-3-remainder + U-64 + U-67 + U-68 + U-69 + U-74 + U-79 + E-4 + E-5 +
E-7 + spot-projector + spot-shadows + material + HUD + diagnostics +
i18n + language-section + layout-theme + scope + script-dialogs +
streaming + filament + AO + photo-studio + omnifilter + U-51 + U-52 +
U-54 + U-55 + U-56 + U-57 + amblit + amblit wiring + ObjectMedia +
media-playback + voice-signaling + U-32 + PR #7 + PR #5 + PR #15 +
PR #20 + water-prims + water-draw + water-wall + displacer + PR #12 +
env-map + underwater + cubemap-source + S/W/O + uWaveDir + T turbulence
+ analytic fallback + mesh/sculpt supply + Y dynamic waves +
C caustics + TPV + V volumetric + R/D/P + preset-groups contracts
untouched; all 86 prior harnesses re-run, counts identical to the
cycle-115 baseline, zero compile warnings.

Verified: render_settings harness compiles clean (g++ -std=c++17
-Wall -Wextra, zero warnings) + runs, all 167 stub checks pass (R1
clamps 12, R2 presets 13, R3 snapshot 6, R4 match/nearest 5, R5 codec
11, R6 shadows 10, R7 dyn-res scale 6, R8 profile 4, R9 tiers/intervals
9, R10 skinning 12, V1 keys 7, V2 refresh/divisor 10, V3 power 10, V4
adaptive 8, V5 saver 2, V6 strict/low-lat 2, V7 hysteresis 9, V8 live
pacing 6, P1 predictive 11, S1 session verbs 6, E1 NULL errors 10);
full suite TOTAL 7621 [ok] across 87 harnesses (7454 cycle-115
baseline + 167 new), all exits 0, zero compile warnings, 0
"[FAIL]" lines (the log's naive "FAIL" count is 1 — the harness's
own "0 check(s) FAILED" pass summary); run log at goal
hidden_files/scratch-c116-linux/run_all.log. Local OpenSim answers
on 127.0.0.1:9000 (HTTP 404 = grid listening; grid was UP at cycle
start and close, no restore needed); nothing downloaded, /tmp
harness binaries removed.

PENDING (honest, not faked): Qt 6 build (no Qt 6 on VM); base .so
link (no C ABI export yet); live render-settings legs L-RS-1–L-RS-7
wait on the .so + Qt 6 + the Filament 3D view + a live session; the
Graphics panel UI is specified in the parameters doc, not built
(Qt sources untouched — they cannot be compile-verified on this VM).

Catch-up for next cycle: base C ABI export landing → link real .so →
all 87 harnesses live vs local OpenSim → Qt 6 build proof on a
machine with Qt.

## Cycle 117 — water render-target pass scaffold (Dec 3, 2026)

Mirror target: Android trunk commit
9ec76b8764c92d125aded992f11fd2628753b171 (parent
738b1860b69ba1c8903ce0e9b801bb9ae8277caf, tree
a36a4d0c2065b53e39a35979d047789099987372, committed
2026-12-03T22:59:21Z = 16:59:21 CST, pushed 17:23:25 CST;
"feat(water): render-target pass scaffold — water layer +
second View + offscreen target"; CI #56 + Publish #77
completed/success, v2.0.0.77 live). 6 files +288/−3, all six
blobs fetched via the GitHub API PAT route and SHA-1-verified
by recomputation (git blob frame, all MATCH): WaterRenderLayers.kt
e2912daa… (2,947 B), WaterRenderLayersTest.kt 6e9c7e9c…
(2,122 B), RefractionPass.kt 09b1d311… (5,052 B),
WorldRenderer.kt 80a62181… (143,756 B), WaterPrimRenderer.kt
16cc7327… (29,622 B), EnvironmentRenderer.kt befb9893…
(46,069 B). Full diff fetched via the compare API and read
in full. Saved in goal hidden_files/scratch-c117-linux/
(six .kt files + commit.json + compare.json + gh_fetch.py).

Landed: water render-target C ABI contract in
include/linkpoint_base.h (layer constants WATER_LAYER 1 /
masks 0x02/0x01/0x03/0x01/0x03/0x02; LpWaterLayerEntity
region/surface/wall/other; LpWaterRefractionTarget half-res
shape; opaque LpWaterRefractionPass + 5 lifecycle verbs;
pure helpers layer mask / is-on-water / water-visible /
entity predicate / target size / target describe, computed
for real by the stub, NOT counted names; +5 session verbs
total) + two cycle-112 R/D/P cross-reference updates (the
SCOPE paragraph and the "no render-target symbol" item now
point at the new section — the scaffold has landed, the
texture is still unconsumed); docs/WATER-RENDER-TARGET-
PARAMETERS.md (model, trunk vectors, Filament consumption
specified-not-built, Qt 6 consumption, traps, live legs
L-WT-1–L-WT-7, base follow-ups BF-WT-1–BF-WT-3);
tools/water_target_harness.cpp + stub extension + CMake
target.

Deliberately NOT declared: no readback / screen-sample
symbol (the texture is NOT sampled by any shader yet —
water.mat has no refraction sampler; the next chunk owns
the sample + the resolved R/D/P offset); no shader-
consumption symbol; no per-eye / stereo pass symbol (mono
path only — stereoscopic preview + 360° cubemap capture
get no refraction pass yet); no Filament Texture /
RenderTarget / View handle symbol (Filament-owned objects
stay shell-side); no surfaceChanged symbol beyond the pass
resize; no underwater-variant layer symbol (same entity,
material swap only); no layer assignment for any other
entity kind (bit 1 is water's alone); no Qt symbol.

Base-seed untouched (U-67 in flight there). Login screen +
start-location control + animesh + E-1 + U-59 + E-3 +
voice-gate + U-60 + eviction + camera + camera-floater +
light-fade + LOD-policy + LOD-UI + retry-teleport +
teleport-overlay + U-62 + E-3-remainder + U-64 + U-67 +
U-68 + U-69 + U-74 + U-79 + E-4 + E-5 + E-7 +
spot-projector + spot-shadows + material + HUD +
diagnostics + i18n + language-section + layout-theme +
scope + script-dialogs + streaming + filament + AO +
photo-studio + omnifilter + U-51 + U-52 + U-54 + U-55 +
U-56 + U-57 + amblit + amblit wiring + ObjectMedia +
media-playback + voice-signaling + U-32 + PR #7 + PR #5 +
PR #15 + PR #20 + water-prims + water-draw + water-wall +
displacer + PR #12 + env-map + underwater + cubemap-source
+ S/W/O + W/O-consumer + turbulence + analytic fallback +
mesh/sculpt supply + Y dynamic waves + C caustics + TPV +
V volumetric + R/D/P + preset-groups + render-settings
contracts untouched (except the two R/D/P pointer updates
above); all 87 prior harnesses re-run after the stub
extension, counts identical to the cycle-116 baseline,
zero compile warnings.

Verified: water_target harness compiles clean (g++
-std=c++17 -Wall -Wextra, zero warnings) + runs, all 56
stub checks pass (T1–T10 trunk vectors 20, S1 target size
8, S2 describe 9, S3 entity predicate 5, S4 lifecycle 6,
S5 NULL errors 3, S6 consistency 5); full suite TOTAL 7677
[ok] across 88 harnesses (7621 cycle-116 baseline + 56
new), all exits 0, zero compile warnings, 0 "  [FAIL]"
lines; run log at goal hidden_files/scratch-c117-linux/
run_all.log (stub compiled once to stub.o, then each
harness linked against it). Local OpenSim answers on
127.0.0.1:9000 (HTTP 404 = grid listening; grid was UP at
cycle start and close, no restore needed); nothing
downloaded, /tmp harness binaries removed.

PENDING (honest, not faked): Qt 6 build (no Qt 6 on VM);
base .so link (no C ABI export yet); live water-target
legs L-WT-1–L-WT-7 wait on the .so + Qt 6 + the Filament
3D view + a live session with scripted water prims;
shader consumption (water.mat sampler + resolved R/D/P
offset) is the trunk's next chunk — mirror it when it
lands, do not invent it here; animesh_harness.cpp still
has NO CMake target (pre-existing since cycle 2, not
fixed here).

Catch-up for next cycle: base C ABI export landing → link
real .so → all 88 harnesses live vs local OpenSim → Qt 6
build proof on a machine with Qt.

PUSH: local commit 8be544a, pushed to Kaleaon/linkpoint-linux
main as a84c2bf2997f63bf2a76e7d7b38f7a9c2e7422ca (remote tree
fbe07cf621c69052c609c532f5d115f73c96e00a == local tree,
verified; remote head read immediately before push was
still 1f35d76c, tree 61dab3b2 == local parent tree — no push
race; ref PATCHed, no 422 on the first attempt; remote head
re-read after = a84c2bf2, parent = 1f35d76c).

## Cycle 118 — screen-space refraction consumption (Dec 3, 2026)

Mirror cycle 118: water.mat samples the RefractionPass texture
with the resolved R/D/P offset — the shader half the cycle-117
scaffold was built for. Trunk: Linkpoint-Android remote main
11b5e5d2 (parent 9ec76b87, "feat(water): screen-space
refraction — water.mat samples the RefractionPass texture
(R/D/P)"). All eight source blobs fetched via the GitHub API
PAT route this cycle and SHA-1-verified by recomputation (git
blob frame, all MATCH; saved in goal
hidden_files/scratch-c118-linux/ with commit.json +
compare.json + diff.txt): water.mat 5570e66d…, WaterPrimRefraction.kt
5504fd3a…, WaterPrimRender.kt 3e8e7061…, WaterPrimRenderer.kt
3148b86f…, EnvironmentRenderer.kt b150854e…, WorldRenderer.kt
69e63ee2…, WaterRefractionMaterialTest.kt df332104…,
WaterPrimRefractionTest.kt 61c94cd6…. The .filamat blob
40ab81a6… (33,157 B) also SHA-1-verified: SREV_TAM header,
material version 81, `shadingModel : unlit` (water.mat :10),
sampler table uNormalMap 1 / uNormalMap2 2 / uEnvironmentMap 3 /
uRefractionMap 4 — binding 4 read from the binary, not
assumed. Trunk verification: verify-plan.sh scoped ALL RUNS OK
(176 core + 61 material tests) + WORLD COMPILE OK.

Landed: screen-space refraction C ABI contract in
include/linkpoint_base.h (uRefraction* uniform set: names,
defaults 0.0/0.0/0.0/0.0/0.0/1.0, sampler binding 4, v81 unlit,
gate uUseRefraction > 0.5, fog-path constant 0.6; pure helpers
lp_water_refraction_bind_resolve / lp_water_refraction_fog_factor
/ lp_water_refraction_sample_active, computed for real by the
stub; +2 session verbs lp_region_water_bind_refraction_map /
lp_water_prim_bind_refraction_map, identity-gated, same pattern
as the cubemap bind; per-sync plan resolution reuses the
already-declared lp_water_prim_refraction_resolve — +0 new plan
symbols; the region plan is that same helper called with the
EEP scales + SIMPLE defaults) + the eye-side-aware IOR eta
update to the resolver (1/1.33 above the surface, 1.33 below
it — the shader takes the plan's eta straight) + UPDATE cycle
118 notes in the R/D/P section (SCOPE, model, traps, vectors,
deliberately-not-declared) and the render-target section
(WHAT THIS IS, traps, deliberately-not-declared — the
"unconsumed" bullets are struck, not carried forward);
docs/WATER-REFRACTION-PARAMETERS.md (model, trunk vectors,
Filament consumption specified-not-built, Qt 6 consumption,
traps, live legs L-WR-1–L-WR-10, base follow-ups BF-WR-1–
BF-WR-5, the three known-unverified points as open items §8);
tools/water_refraction_harness.cpp + stub extension + CMake
target; T11 iorEtaInvertsBelowWater added to
tools/r_d_p_refraction_harness.cpp; UPDATE notes in
docs/R-D-P-REFRACTION-PARAMETERS.md (§2–§4, §6, §8) and
docs/WATER-RENDER-TARGET-PARAMETERS.md (§3) and the
water_target harness comment.

Deliberately NOT declared: no Filament Texture /
MaterialInstance / engine symbol, no per-eye / stereo pass
symbol (stereo samples the last mono-pass texture), no
underwater-variant symbol (underwater.mat has no surface to
refract through), no finite-box-wall symbol (no wave terms),
no water.mat / underwater.mat GLSL symbol (shader text is
pinned on the CPU side, not carried on the ABI), no
double-tone-mapping / transparent-ghost fix symbol (the two
known-unverified points are open items, not symbols), no
region-water plan symbol (the region plan IS the existing
resolver), no per-frame tick symbol beyond the sync, no Qt
symbol.

Base-seed untouched (U-67 in flight there). Login screen +
start-location control + animesh + E-1 + U-59 + E-3 +
voice-gate + U-60 + eviction + camera + camera-floater +
light-fade + LOD-policy + LOD-UI + retry-teleport +
teleport-overlay + U-62 + E-3-remainder + U-64 + U-67 + U-68
+ U-69 + U-74 + U-79 + E-4 + E-5 + E-7 + spot-projector +
spot-shadows + material + HUD + diagnostics + i18n +
language-section + layout-theme + scope + script-dialogs +
streaming + filament + AO + photo-studio + omnifilter + U-51
+ U-52 + U-54 + U-55 + U-56 + U-57 + amblit + amblit wiring
+ ObjectMedia + media-playback + voice-signaling + U-32 +
PR #7 + PR #5 + PR #15 + PR #20 + water-prims + water-draw +
water-wall + displacer + PR #12 + env-map + underwater +
cubemap-source + S/W/O + W/O-consumer + turbulence + analytic
fallback + mesh/sculpt supply + Y dynamic waves + C caustics
+ TPV + V volumetric + R/D/P + preset-groups + render-settings
+ water-target contracts untouched (except the cycle-118
UPDATE notes above); all 88 prior harnesses re-run, counts
identical to the cycle-117 baseline except the R/D/P harness
(82 -> 88, +4 T11 checks + 2 plan() LP_OK checks), zero
compile warnings.

Verified: water_refraction harness compiles clean (g++
-std=c++17 -Wall -Wextra, zero warnings) + runs, all 59 stub
checks pass (U1 15 uniform constants, F1 8 fog goldens, G1 5
gate checks, B1 14 bind-resolve vectors, B2 4 bind verbs
failing honestly, R1 10 region-plan checks, S1 2 fog-over-
resolved-D checks, E1 1 NULL check); full suite TOTAL 7742
[ok] across 89 harnesses (7677 cycle-117 baseline + 59 new +
6 R/D/P T11), all exits 0, zero compile warnings, 0
"  [FAIL]" lines; run log at goal hidden_files/scratch-c118-linux/
run_all.log (stub compiled once to stub.o, then each harness
linked against it). Local OpenSim answers on 127.0.0.1:9000
(HTTP 404 = grid listening; grid was UP at cycle start and
close, no restore needed); nothing downloaded, /tmp harness
binaries removed.

PENDING (honest, not faked): Qt 6 build (no Qt 6 on VM);
base .so link (no C ABI export yet); live refraction legs
L-WR-1–L-WR-10 wait on the .so + Qt 6 + the Filament 3D view
+ a live session with scripted water prims; the three known-
unverified points (double tone-mapping, transparent-blend
ghost at low opacity, stereo last-mono-pass texture) are open
items carried in the header + doc §8, not fixed here;
animesh_harness.cpp still has NO CMake target (pre-existing
since cycle 2, not fixed here).

Catch-up for next cycle: base C ABI export landing → link
real .so → all 89 harnesses live vs local OpenSim → Qt 6
build proof on a machine with Qt.

PUSH: local commit 16a1acf, pushed to Kaleaon/linkpoint-linux
main as 49bf4f39dd48672e492c5e3cc88c21297b33af7b (remote tree
36d5fd7ab7b9958e4c90ecbf150ba14c8feb764b == local tree,
verified; remote head read immediately before push was
still 716e5800, tree 3b0a6407 == local parent tree — no push
race; ref updated directly, no 422 on the first attempt;
remote head re-read after = 49bf4f39, parent = 716e5800).

## Cycle 119 — per-eye refraction pass for the stereoscopic preview (Dec 3, 2026)

Mirror cycle 119: WorldRenderer owns two more RefractionPass
instances (left/right), sharing the mono pass's scene and
camera, each resized in surfaceChanged to its eye viewport
(width/2 and width-width/2), each rendered from its eye's
pose and bound before that eye's main render — the stereo
preview no longer samples the last mono-pass texture. Trunk:
Linkpoint-Android remote main e5839404 (parent 11b5e5d2,
"feat(water): per-eye refraction pass for the stereoscopic
preview"; committed 2026-12-04T01:48:08Z = 19:48:08 CST Dec 3;
CI #58 + Publish #79 success, v2.0.0.79 live 19:58 CST).
Commit + full diff fetched via the GitHub API PAT route this
cycle and saved in goal hidden_files/scratch-c119-linux/
(commit.json + diff.txt). No new unit test in the trunk
(frame-loop wiring over the existing RefractionPass, reused
unchanged — compile-verified only); verify-plan.sh scoped ALL
RUNS OK (176 core + 61 material tests) + WORLD COMPILE OK.

Landed: per-eye refraction C ABI contract in
include/linkpoint_base.h (LpWaterRefractionEye LEFT 0 / RIGHT 1
+ LP_WATER_REFRACTION_EYE_COUNT 2; pure helpers
lp_water_refraction_eye_viewport /
lp_water_refraction_eye_target_describe /
lp_water_refraction_stereo_aspect /
lp_water_refraction_eye_bind_needed, computed for real by the
stub; +2 counted names lp_water_refraction_pass_texture +
lp_water_refraction_bind_water_refraction_map, the single
call-site bind verb; the per-eye pass lifecycle reuses the
already-declared lp_water_refraction_pass_* verbs — +0) +
UPDATE cycle 119 notes striking the stale "no per-eye pass"
bullets in the render-target section (frame-loop hook + traps)
and the consumption section (traps, known-unverified (3),
deliberately-not-declared); docs/PER-EYE-REFRACTION-
PARAMETERS.md (model, contract table, test vectors
V1/T1/A1/N1/P1/B1/L1, Qt 6 consumption, Linux parameters,
traps, live legs L-PE-1–L-PE-8, base follow-ups BF-WR-1–
BF-WR-5); tools/per_eye_refraction_harness.cpp + stub
extension + CMake target; docs/WATER-REFRACTION-
PARAMETERS.md §8 item 3 struck (CLOSED) + §4 UPDATE note.

Trunk choices pinned: three RefractionPass instances sharing
scene + camera; eye resize width/2 (left) and width-width/2
(right) — the odd pixel goes to the RIGHT eye (1921 ->
960/961); the pass halves internally, so an eye target is
half its eye viewport (quarter of the full width); stereo
aspect halfW/max(height,1) with the LEFT halfW for both eyes;
per-eye binds after update() and before each main render,
winning over the ~1/s mono sync for that frame; a null eye
texture is NO bind call at all (never a null bind, never
refraction switched off); leaving stereo restores the mono
texture on the TRANSITION (may be null before the first
resize — the null-bind placeholder policy then applies); the
cubemap capture still samples the mono texture (no per-eye
pass there); the R/D/P plan is eye-independent (no per-eye
plan symbol); two quarter-res targets of extra memory.

Deliberately NOT declared: no Filament Texture / RenderTarget
/ View handle symbol, no per-eye cubemap symbol, no stereo
camera-rig symbol (XR-SEAM owns the rig), no per-eye R/D/P
plan symbol, no double-tone-mapping / transparent-ghost fix
symbol (the two known-unverified points stay open items, not
symbols), no water.mat / underwater.mat GLSL symbol (no .mat
change in the trunk), no Qt symbol.

Base-seed untouched (U-67 in flight there). Login screen +
start-location control + all prior contracts untouched
(except the cycle-119 UPDATE notes above); all 89 prior
harnesses re-run, counts identical to the cycle-118 baseline,
zero compile warnings (the single "warning" string in
run_all.log is a harness output line — log level enum INFO 0 /
WARNING 1 / ERROR 2 — not a compiler warning).

Verified: per-eye refraction harness compiles clean (g++
-std=c++17 -Wall -Wextra, zero warnings) + runs, all 38 stub
checks pass (V1 14 eye-viewport split checks, T1 8 eye-target
shape checks, A1 4 stereo-aspect checks, N1 3 null-eye checks,
P1 2 pass-texture checks, B1 4 single-call-site bind verbs
failing honestly, L1 3 lifecycle NULL guards); full suite
TOTAL 7780 [ok] across 90 harnesses (7742 cycle-118 baseline
+ 38 new), all exits 0, zero compile warnings, 0 "  [FAIL]"
lines; run log at goal hidden_files/scratch-c119-linux/
run_all.log (stub compiled once to stub.o, then each harness
linked against it). Local OpenSim answers on 127.0.0.1:9000
(HTTP 404 = grid listening; grid was UP at cycle start and
close, no restore needed); nothing downloaded, /tmp harness
binaries removed.

PENDING (honest, not faked): Qt 6 build (no Qt 6 on VM);
base .so link (no C ABI export yet); live per-eye legs
L-PE-1–L-PE-8 wait on the .so + Qt 6 + the Filament 3D view
+ a live session with scripted water prims + a stereoscopic
preview run; the two known-unverified points (double
tone-mapping, transparent-blend ghost at low opacity) stay
open, carried in the header + doc §6; the cycle-118 point (3)
"stereo samples the last mono-pass texture" is CLOSED by this
chunk; animesh_harness.cpp still has NO CMake target
(pre-existing since cycle 2, not fixed here).

Catch-up for next cycle: base C ABI export landing → link
real .so → all 90 harnesses live vs local OpenSim → Qt 6
build proof on a machine with Qt.

PUSH: local commit 4f27fe9, pushed to Kaleaon/linkpoint-linux
main as 342800148df60d3627530d0d9f95f2aad413812e (remote tree
57dd35881096d879005a4eaa13be8acfe9bc5f20 == local tree,
verified; remote head read immediately before push was
still d0f6add5, tree 8e7754d7 == local parent tree — no push
race; ref PATCHed, no 422 on the first attempt; remote head
re-read after = 34280014, parent = d0f6add5).

## Cycle 120 — asset upload workflow, Local Asset Upload Studio (Dec 3, 2026)

Mirror cycle 120: the viewer can now take a local file and
put it in the resident's inventory through the region's
NewFileAgentInventory capability, for six asset kinds
(MESH / IMAGE / ANIMATION / SOUND / MATERIAL / TEXT):
meshes go .dae -> glTF 2.0 (.glb) -> LLMesh, every other kind
goes up as raw bytes with a pre-flight header inspection;
around it, the background asset cache (async write-behind +
disk-space auto-purge + avatar-asset prefetch), the predictive
texture preloader (low-res J2K mips for objects about to enter
the viewport), and avatar-system support fixes (texture merge,
fitted-mesh skinning, pelvis offset). Trunk:
Linkpoint-Android remote main
6bb511b51f42fd10102e328293bf009ccfee7010 (parent d7fb4747,
"feat: add asset upload workflow and render settings";
committed 16:08 CST Dec 3), ASSET-UPLOAD HALF ONLY — the
render-settings half was mirrored in cycle 116, preset groups
in cycle 115, LinkpointHaptics / WorldChatBar / misc UI touches
are NOT this cycle. Commit + full diff fetched via the GitHub
API PAT route this cycle (gh_commit.py + blob fetch with SHA-1
recomputation in the git blob frame; all 18 in-scope blobs
MATCH) and saved in goal hidden_files/scratch-c120-linux/
(commit.json + diff.txt + diffs/ + trunk/ + blobs.json +
fetch.py). Trunk tests for this half: AssetUploadLogicTest,
ColladaToGltfConverterTest, PredictiveTexturePreloaderTest,
AvatarSystemTest, CacheAndCredentialsTest.

Landed: asset-upload C ABI contract in
include/linkpoint_base.h (LpUploadKind 6 + LpMeshConversionStage
6 + LpMeshParser 3 + LpColladaUpAxis 4 + LpAssetCacheBucket 6
(the trunk's table, NOT the cycle-75 LpCacheBucket) +
LpPurgeReason 5 + LpUploadSoundWarning 5 +
LpUploadAnimationWarning 5; structs LpColladaOptions /
LpColladaMaterial / LpUploadImageInfo / LpUploadSoundInfo /
LpUploadAnimationInfo / LpUploadTextInfo / LpDiskSpacePolicy /
LpAutoPurgeSummary / LpBackgroundCacheTelemetry /
LpPredictiveTextureRequest; +20 counted names PROPOSED-ONLY —
9 upload verbs lp_upload_has_capability /
lp_upload_new_file_agent_inventory / lp_upload_texture /
lp_upload_mesh_model / lp_upload_sound_asset /
lp_upload_animation_asset / lp_upload_material_asset /
lp_upload_notecard_asset / lp_upload_script_asset, 8 background
cache verbs lp_background_cache_start/stop /
lp_background_cache_flush_pending_writes /
lp_background_cache_run_maintenance_now /
lp_background_cache_gltf_asset /
lp_background_cache_get_cached_gltf_asset /
lp_background_cache_prefetch_avatar_assets /
lp_background_cache_telemetry_get, 3 preloader verbs
lp_predictive_preload_tick / lp_predictive_preload_set_enabled
/ lp_predictive_preload_telemetry_get; pure helpers computed
for real by the stub — kind detection, permission mask,
readiness gate, five inspectors, Collada axis/shininess/GLB/
fan/up-axis, mesh quantize/route/embedded/vertex-bound, cache
bucket weight/purge-priority/key/policy/purge-reason/headroom,
preloader significant-move/motion-speed/approach-bonus/avatar+
world scores, avatar texture-unset/merge/collision-volume/
pelvis-offset/ready-gate) + tools/asset_upload_harness.cpp
(229 checks) + CMake target + docs/ASSET-UPLOAD-PARAMETERS.md
(model, contract table, test vectors, Qt 6 consumption, traps,
live legs L-AU-1–L-AU-5, base follow-ups F-AU-1–F-AU-6).

Trunk choices pinned: six kinds with costs 10/10/10/10/0/0 and
default folders 49/0/20/1/57/7 (script folder 10, not the TEXT
kind's 7); permission mask base MOVE + MODIFY/COPY/TRANSFER,
all-off forces TRANSFER on (mask 0x82000), all-on 581632;
readiness gate needs a Mesh inspection first for MESH, then
GLTF_READY + glb + llMesh (Collada) or DIRECT_GLTF_READY +
llMesh (direct glTF); two-step upload (LLSD metadata to the cap,
then raw bytes to the uploader URL), target folder = explicit
id, else first folder with matching typeDefault, else root,
else UUID(0,0); dialog name ≤ 63 / desc ≤ 127 chars, last 10
receipts, wide two-pane ≥ 820 dp (panel max 1160 dp) else
stacked (720 dp); Collada → glTF: Z_UP → (x,z,−y), X_UP →
(−y,x,z), shininess s → 1 − (s/128)*0.85 clamped [0.15,1]
(default 0.85), GLB magic 0x46546C67 v2, JSON padded 0x20,
BIN padded 0x00, 4-byte aligned; mesh encode: parseModel
routes by magic + ext (glTF magic/.glb → parseGlb, .gltf or
leading '{' → parseGltfJson, else parseCollada), glTF JSON
accepts embedded base64 data: URIs only, per-submesh vertex
count 1..65535, u16 quantization, LLSD header version 1 /
creator "Linkpoint Mesh Uploader" / high_lod {offset 0, size N};
cache buckets DOWNLOADS 0.07 purge 0 / SOUNDS 0.08 purge 1 /
STREAMING 0.20 purge 2 / MESHES_ASSETS 0.20 purge 3 /
TEXTURES 0.30 purge 4 / GLTF_ASSETS 0.15 purge 5 (lower purges
first); DiskSpacePolicy minFree 512 MiB, highWater 0.90,
lowWater 0.75, maxAge 14 days, autoPurge on; auto-purge order
stale-age → low-disk (reason wins) → high-water (or
MANUAL_MAINTENANCE on a forced sweep under high-water);
preloader tick 240 ms / 120 ms on significant move (speed ≥
1.5 m/s or turn dot < 0.992), disabled → empty + telemetry,
teleport > 30 m ignored, dt clamped [0.016, 2.0] s, speed
capped 24 m/s; outer range min(draw×1.18, draw+36), battery
min(draw×1.08, draw+16); avatar scores self 0 / outer-only
10 + dist×0.6 − bonus / in-viewport 40 + dist×0.8 (bonus
ignored); world score 100 + dist − min(radius×2, 12) − bonus;
mip dims avatar ≤ 28 m → 128 else 64, world ≤ 24 m or
radius/dist ≥ 0.14 → 64 else 32, battery caps 64/32; avatar
merge: default slot takes concrete incoming iff (authoritative
OR previous unset), face slots take anything when previous is
not concrete; fitted-mesh collision volume applies the joint
rest scale iff non-unit scale AND max inverse-bind row norm >
1.5; pelvis offset is 0 when the blended pose controls mPelvis.

CORRECTION (cycle 120, owned here — the inherited summary had
drifted from the trunk blobs, and re-reading the verified blobs
caught it before landing): (1) cycle 116's
lp_predictive_outer_range_meters computed the SUM
(draw×1.18 + 36) and its harness locked in 160 m → 224.8 m;
the trunk takes the MINIMUM minOf(clampedDraw×1.18,
clampedDraw + 36) with clampedDraw ≥ 16 m, so 160 m → 188.8 m
— stub + cycle-116 harness expectation + header comment fixed
this cycle, check count unchanged (render_settings_harness
still 167). (2) The inspectors, as first drafted from the
summary, were wrong in detail against the blobs and were
corrected before landing: OggS is magic-only (a .ogg ext with
non-OggS bytes is NOT Ogg); WAV needs size ≥ 44 and formats
as "RIFF WAVE (.wav)"; the not-PCM warning fires ONLY when a
fmt chunk was found with format != 1 (a missing fmt chunk
warns NOTHING); data bytes are clamped to the buffer;
duration only when byteRate > 0 AND dataBytes > 0; the BVH
HIERARCHY window is 4096 bytes in inspectAnimation (64 bytes
in detectKind — different functions, different windows);
"Frames:" / "Frame Time:" match case-insensitively; jointCount
is null (−1) when 0; a non-plausible .anim header reports
duration/priority null; the too-small animation formats as
"Animation"; the dot-less fallback is "IMAGE" / "AUDIO" (not
the whole name); the Collada "<COLLADA" match is
case-insensitive and needs a payload ≥ 16 bytes; the magic
fallback needs the full 4-byte PNG signature and the 3-byte
JPEG prefix (size ≥ 4); the MESH readiness gate needs a Mesh
inspection, not just the stage; the permission mask with
modify+copy and no transfer is 0x8C000 (no forcing — copy is
on), copy-only is 0x88000. All corrected in the stub + header
comments + harness before the push; the harness's first run
caught the six wrong expectations (all harness-side, none
stub-side) and they were fixed the same way.

Deliberately NOT declared: no SHA-256 in the stub (same
standing as the diagnostics fingerprint — only the key FORMAT
rule is pinned: gltf_conv_ / gltf_asset_ + 64 lowercase hex);
no Filament/Qt symbols; no XML parser / full glTF JSON parser
in the stub (full Collada→glTF conversion and GltfMaterial
parse are base-side follow-ups F-AU-1/F-AU-2); no live upload /
live session symbols beyond the twenty verbs; no
AgentWearablesRequest symbol (carried in the trunk diff, no
new symbol — belongs to the teleport surface, F-AU-6).

Base-seed untouched (U-67 in flight there). Login screen +
start-location control + all prior contracts untouched
(except the cycle-120 outer-range correction above, which
touches one cycle-116 stub function + one cycle-116 harness
expectation + one cycle-116 header comment line — all
corrected to the trunk, check counts unchanged).

Verified: asset_upload harness compiles clean (g++
-std=c++17 -Wall -Wextra, zero warnings) + runs, all 229 stub
checks pass (A kind detection 20, B Collada source 5, C
permissions/costs/folders 12, D readiness gate 13, E byte-size
7, F image inspector 9, G sound inspector 14, H animation
inspector 12, I text inspector 6, J material gate 5, K Collada
axis 6, L shininess 5, M GLB header 6, N fan triangulation 7,
O up-axis parse 7, P mesh encoder 16, Q cache/policy/purge 19,
R preloader planner 17, S avatar support 21, T session verbs
22); full suite TOTAL 8009 [ok] across 91 harnesses (7780
cycle-119 baseline + 229 new — exact, no unexplained drift),
all exits 0, zero compile warnings, 0 "  [FAIL]" lines; run
log at goal hidden_files/scratch-c120-linux/run_all.log (stub
compiled once to stub.o, then each harness linked against it).
Local OpenSim answers on 127.0.0.1:9000 (HTTP 404 = grid
listening; grid was UP at cycle start and close, no restore
needed); nothing downloaded, /tmp harness binaries removed.

PENDING (honest, not faked): Qt 6 build (no Qt 6 on VM);
base .so link (no C ABI export yet); live upload legs
L-AU-1–L-AU-5 wait on the .so + Qt 6 + a live session with
real asset caps (L$10 per mesh/image/animation/sound, L-AU-3
is Joe-gated); full Collada→glTF conversion, glTF JSON
validation, mesh LLMesh encode, SHA-256 key derivation and
the twenty session verbs as real base exports (F-AU-1–F-AU-5);
cycle-75 LpCacheBucket vs trunk 6-bucket reconciliation
(F-AU-4); animesh_harness.cpp still has NO CMake target
(pre-existing since cycle 2, not fixed here).

Catch-up for next cycle: base C ABI export landing → link
real .so → all 91 harnesses live vs local OpenSim → Qt 6
build proof on a machine with Qt.

PUSH: local commit a1cfa64, pushed to Kaleaon/linkpoint-linux
main as 15d97634ca8111e8c17d7be4f6ee8d66e76740b5 (remote tree
0897b18d22bef351f588de4db1f01b88c86fbd1a == local tree,
verified; remote head read immediately before push was
still 6a2b0863, tree 45e41fac == local parent tree — no push
race; ref PATCHed, no 422 on the first attempt; remote head
re-read after = 15d97634, parent = 6a2b0863).

## Cycle 122 — O1 layout-model core (Dec 3, 2026, ~23:5x CST close)
- Trunk: linkpoint-pc remote main 6347fa00 ("O1 layout-model
  core", committed 21:29:44 CST Dec 3, parent 859993c1;
  PcLayoutModel.kt +933, SelfTest runO1LayoutModelChecks
  V-O1-1..V-O1-13). Authority verified: local pc-seed HEAD
  feaa2ed, parent c755625 = O1, O1 tree d47c558e...; heads.sh
  confirms linkpoint-pc remote head = 6347fa00. Read
  READ-ONLY; pc-seed untouched.
- Landed + pushed: O1 C ABI contract in
  include/linkpoint_base.h (LpLayoutModel: 32-entry
  dock-slot registry, per-pack geometry for the 6 bridge
  packs, Zen, persistence schema v1, unobstructed-fraction
  math; the 0.558 measured value + G-O1-2 open call; HIDDEN
  closed-panel shape; unknown-palette-keys rule;
  deliberately NO symbol the base cannot supply yet and NO
  Qt/Filament implementation) + stub extension (the pure
  model implemented for real: registry + geometry tables,
  panel ops, rects, union-area sweep, fail-open
  persistence loader) + tools/o1_layout_harness.cpp (165
  checks) + CMake target + docs/O1-LAYOUT-MODEL-PARAMETERS.md.
  Local commit 1fc33f7 -> remote
  35636a7a75c0a91efbeda9244457af10f39ed16e (tree ae89f30a
  == local tree; head read immediately before push was
  still 09f65a4f, tree 75fd691b == local parent tree — no
  push race; ref updated directly, no 422 on the first
  attempt; remote head re-read after = 35636a7a, parent =
  09f65a4f).
- CORRECTION CARRIED, NOT FIXED (Windows session 360):
  V-O1-1's >=0.85 default fraction is NOT attainable with
  the spec's own default-open set + geometry (toolbar +
  chat alone cover 16.3%); the vector asserts the true
  measured 0.558 and records the shortfall as Joe/design's
  call (G-O1-2). The model is NOT fudged to reach 0.85.
  Harness-side fixes owned this cycle (both found on the
  first run, model untouched): V-O1-11's bottom/base id
  pointers dangled into a reused loop buffer (copied to
  local arrays), and V-O1-14's run count was evaluated
  after incrementing (the trunk evaluates it before —
  13 vectors ran before the 14th call).
- Verified: o1_layout harness compiles clean (g++
  -std=c++17 -Wall -Wextra, zero warnings) + runs, all 165
  stub checks pass (V-O1-1 34, V-O1-2 5, V-O1-3 7, V-O1-4 4,
  V-O1-5 4, V-O1-6 4, V-O1-7 6, V-O1-8 6, V-O1-9 4,
  V-O1-10 8, V-O1-11 5, V-O1-12 6, V-O1-13 3, V-O1-14 1
  named checks, plus 68 shared-helper checks — default_state
  / panel_state / fraction / to_properties / from_properties
  returning LP_OK — for 165 total); full suite TOTAL
  8174 [ok] across 92 harnesses (8009 cycle-121 baseline +
  165 new — exact, no drift), all exits 0, zero compile
  warnings, 0 "  [FAIL]" lines; run log at goal
  hidden_files/scratch-c122-linux/run_all.log (stub
  compiled once to stub.o, then each harness linked
  against it). Local OpenSim answers on 127.0.0.1:9000
  (HTTP 404 = grid listening; grid was UP at cycle start
  and close, no restore needed); nothing downloaded,
  /tmp harness binaries removed.
- Deliberately NOT declared: no Qt widget symbol, no
  Filament/renderer symbol, no Swing/WinUI adapter symbol
  (O2), no pack/palette token-colour symbol (layout-theme
  owns colours), no live-session symbol (the model is
  pure), no LEAP/camera symbol (U-61 owns the camera).
- Base-seed untouched (U-67 in flight there). Login screen
  + start-location control + all prior contracts untouched;
  all 91 prior harnesses re-run, counts identical to the
  cycle-121 baseline, zero compile warnings.
- PENDING (honest, not faked): Qt 6 build (no Qt 6 on VM);
  base .so link (no C ABI export yet); live layout legs
  (default layout vs local OpenSim, pack switch live, Zen
  toggle live, narrow-window live, layout.conf round-trip
  in the real ~/.config/linkpoint/ layout) wait on the .so
  + Qt 6 + a live session; G-O1-2 stays open (the 0.85
  desktop budget is Joe/design's call); animesh_harness.cpp
  still has NO CMake target (pre-existing since cycle 2,
  not fixed here).
- Catch-up for next cycle: base C ABI export landing ->
  link real .so -> all 92 harnesses live vs local OpenSim
  -> Qt 6 build proof on a machine with Qt.

PUSH: local commit 1fc33f7, pushed to Kaleaon/linkpoint-linux
main as 35636a7a75c0a91efbeda9244457af10f39ed16e (remote tree
ae89f30aaf5a7b5ecf0f7cf064e0451037e344ed == local tree,
verified; remote head read immediately before push was
still 09f65a4f, tree 75fd691b == local parent tree — no push
race; ref updated directly, no 422 on the first attempt;
remote head re-read after = 35636a7a, parent = 09f65a4f).

## Cycle 123 — gamepad controller mapping visualizer (Dec 3, 2026, ~01:0x CST close)
- Trunk: Linkpoint-Android 738b1860 (parent c3c5a6e0, tree
  8755f001; "feat: add gamepad controller mapping
  visualizer", committed 2026-12-03T22:28:16Z = 16:28:16 CST;
  CI #55 + Publish #76 success, v2.0.0.76 LIVE). All 5
  in-scope blobs SHA-1-verified via the GitHub API PAT route
  (WorldInput 48fe2588, ControllerMappingDiagram b0228464,
  ControlsSettingsScreen 12ebb970, MoreScreens 87cbdc50,
  GamepadVisualMappingTest a6b0b5eb — all MATCH); saved in
  hidden_files/scratch-c123-linux/ (commit.json + diff.txt +
  trunk/ + blobs.json + fetch.py). NOT from the stale local
  Android tree.
- Landed: gamepad visualizer C ABI contract in
  include/linkpoint_base.h (LpLeftStickMode SL_STRAFE /
  SL_TURN; LpGamepadPreset SL_STANDARD / SL_CAMERA_ORBIT;
  LpGamepadZone; LpGamepadButtonSpec; LpGamepadLiveState;
  preset label/summary/mode/binding accessors;
  lp_world_input_matching_gamepad_preset /
  with_gamepad_preset / with_gamepad_button_mapped (button
  -> action, clears previous owner; action -1 = unbind;
  button 0 = unchanged) / clear_gamepad; catalog count/at/
  by_code (16 entries, trunk order); button + short-action
  + stick-summary labels; left-stick axes split;
  is_button_code (96..110); live session verbs
  visual_mapper_set_active / live_get / dispatch_direct,
  LP_NOT_LINKED until the .so lands) + LpWorldInputConfig
  gains left_stick_mode (appended last; serialize is v=2
  with the leftStickMode line) + stub extension (the pure
  model computed for real) + tools/gamepad_harness.cpp
  (122 checks, T1-T8) + CMake target +
  docs/GAMEPAD-VISUALIZER-PARAMETERS.md (Qt 6 diagram UI
  spec, native input path, traps, live legs L-GP-1-L-GP-6,
  base follow-ups BF-GP-1-BF-GP-3).
- CORRECTION (owned this cycle, trunk changed the defaults
  in 738b1860 itself — cycle 78 was correct against the old
  trunk): the old 11-entry DEFAULT_GAMEPAD_BUTTONS map is
  REPLACED by the 16-entry SL_STANDARD preset — D-pad move
  (19/20/21/22) and LT/RT zoom (104/105) are bound now,
  Sit/Stand lost DPAD_DOWN (unbound in SL_STANDARD; L1
  only in SL_CAMERA_ORBIT). Stub defaults fixed (7 pad
  values); world_hud harness checks corrected (Select zen
  HUD + Sit/Stand unbound; D-pad moves + LT/RT zoom bound;
  Pad L2 resolves ZOOM_OUT; v=2 header + leftStickMode
  line; +2 checks, 197 -> 199); WORLD-HUD-A11Y §3 table
  corrected; header "defaults serialize to 1248 bytes"
  corrected to 1279 (measured). Serialize bumped v=1 ->
  v=2 with the leftStickMode line; parse accepts v=1 files
  (no line -> SL_STRAFE default) and keeps the current
  mode on an unknown leftStickMode value.
- Harness-side fix owned this cycle (found on the first
  full-suite run): my section append dropped the
  lp_layout_from_properties declaration from the header,
  so o1_layout failed to compile (0/165); restored the
  declaration verbatim and the full suite re-ran clean.
  Lesson: an append edit must reproduce every line its
  old_text consumed — re-check the tail after appending.
- Deliberately NOT declared: no Qt widget / QPainter
  diagram symbol, no evdev/SDL device symbol (U-55 owns
  the device path), no rumble/haptic symbol (U-55
  shell-local; the trunk's haptic ticks are Android-only),
  no Filament/renderer symbol, no live GameControl wire
  symbol (U-55 owns GameControlData High 33), no
  keyCodeToString-style fallback beyond lp_world_key_label,
  no diagram Canvas geometry (zones + 48 dp floor +
  keyboard-first are pinned in the parameters doc), no
  third preset (only the two the trunk ships).
- Base-seed untouched (U-67 in flight there). Login screen
  + start-location control + all prior contracts untouched
  (except the cycle-123 defaults/serialize corrections
  above); all 92 prior harnesses re-run, counts identical
  to the cycle-122 baseline except world_hud (197 -> 199),
  zero compile warnings.
- Verified: gamepad harness compiles clean (g++ -std=c++17
  -Wall -Wextra, zero warnings) + runs, all 122 stub
  checks pass (T1 21, T2 13, T3 16, T4 18, T5 4, T6 29,
  T7 16, T8 5); full suite TOTAL 8298 [ok] across 93
  harnesses (8174 cycle-122 baseline + 2 world_hud + 122
  new — exact, no drift), all exits 0, zero compile
  warnings, 0 "  [FAIL]" lines; run log at goal
  hidden_files/scratch-c123-linux/run_all.log (stub
  compiled once to stub.o, then each harness linked
  against it). Local OpenSim answers on 127.0.0.1:9000
  (HTTP 404 = grid listening; grid was UP at cycle start
  and close, no restore needed); nothing downloaded,
  /tmp harness binaries removed.
- PENDING (honest, not faked): Qt 6 build (no Qt 6 on VM);
  base .so link (no C ABI export yet); live gamepad legs
  L-GP-1–L-GP-6 wait on the .so + Qt 6 + a real
  controller + a live session; animesh_harness.cpp still
  has NO CMake target (pre-existing since cycle 2, not
  fixed here).
- Catch-up for next cycle: base C ABI export landing ->
  link real .so -> all 93 harnesses live vs local OpenSim
  -> Qt 6 build proof on a machine with Qt.

PUSH: local commit 19aaa22, pushed to Kaleaon/linkpoint-linux
main as a0051cf7d6c78531eb5c6a6f26f89a553138483b (remote tree
a5a4e92fd70487ef698eaa285566639b9a09dd1d == local tree,
verified; remote head read immediately before push was
still aefaf150, tree 88755a5a == local parent tree — no push
race; ref updated directly, no 422 on the first attempt;
remote head re-read after = a0051cf7, parent = aefaf150).

## Cycle 125 — O2 docked session window (Dec 4, 2026, ~02:5x CST close)
- Target: O2 docked session window (Windows bridge milestone),
  LANDED on linkpoint-pc remote main ee11e998 (local eb41fed in
  ~/workspace/linkpoint-repos-work/pc-seed — READ-ONLY reference):
  layout/swing/PcDockedWindow.kt NEW +604, PcLayoutModel.kt +7
  (floatRect gated on open), Main.kt +159/- (wiring + raisePanel
  fix), AppConfig.kt +10 (layout.docked.enabled flag), SelfTest
  V-O2-1..V-O2-12. The O1 layout model was mirrored to Linux in
  cycle 122 — this cycle builds the O2 adapter contract on it.
- Landed: O2 docked-window C ABI contract in
  include/linkpoint_base.h (the 25 Main.kt tab slots + titles in
  addTab order; the 10-id migrated set; MORE · LEGACY strip
  membership + strip index in registry order, asset_upload
  last at 14; layout.docked.enabled flag parse/serialize with
  Kotlin == "true" semantics, default OFF; lp_layout_docked_home
  (the V-O2-4 when-chain, STRIP before the floating-default
  arm) + lp_layout_docked_live_home (the live slot — a closed
  panel maps NOWHERE, HIDDEN); dialog visibility
  (!zen && open && FLOATING) + float-rect chain (model rect,
  else panel rect, else (100,100,480,360)); raise with the
  post-open re-read (V-O2-11); chat modes LOCAL/IM/GROUP;
  minimap-corner rule; guarded-builder placeholder texts
  with the M5.1 3D fallback verbatim in Linux wording) +
  stub extension (the pure adapter decisions computed for
  real) + tools/o2_docked_harness.cpp (176 checks, V-O2-1..
  V-O2-12 translated) + CMake target +
  docs/O2-DOCKED-SESSION-WINDOW-PARAMETERS.md (Qt 6
  consumption: QMainWindow central docked root, separate
  non-modal QDialogs, XDG config, keyboard-first, traps).
- O2 MODEL FIX, carried in the stub (the PcLayoutModel.kt
  +7): lp_layout_from_properties now gates the float-rect
  read on open — a closed panel whose def floats no longer
  loads a centred rect the default state does not have
  (that broke the persistence round-trip; V-O2-9 garbage
  case). The O1 harness is unaffected (still 165 checks);
  the O2 harness pins the gate both directions (hand-written
  float keys on a closed panel load with no float rect; a
  floated-then-closed panel round-trips its saved rect
  through the prev keys and reopening restores it).
- Harness-side fix owned this cycle (found on the first
  run): V-O2-12 asserted o2Run == 11 AFTER the section's
  own increment made it 12. The trunk evaluates the count
  before incrementing (the o2() argument is evaluated
  first), so the check now evaluates before incrementing
  — the model was untouched.
- Deliberately NOT declared: no Qt widget / QDialog /
  QMainWindow symbol, no Filament/renderer symbol, no
  Swing/JDialog/DialogHandle symbol (Qt owns QDialog
  lifetime; close-to-HIDDEN handle identity is a
  shell-side pointer), no pack/palette token-colour symbol,
  no live-session symbol, no LEAP/camera symbol, no
  draggable-divider symbol (G-O2-6), no strip rect in the
  model (the 240-dp band is an adapter choice), no
  per-frame tick, no separate close-floating symbol (its
  model half is the already-declared lp_layout_close_panel).
- Base-seed untouched (U-67 in flight there). Login screen
  + start-location control + all prior contracts untouched
  (except the cycle-125 loader-gate fix above); all 93 prior
  harnesses re-run, counts identical to the cycle-123
  baseline (diff vs scratch-c123-linux/run_all.log is
  empty), zero compile warnings.
- Verified: o2_docked harness compiles clean (g++ -std=c++17
  -Wall -Wextra, zero warnings) + runs, all 176 stub checks
  pass (V-O2-1 10, V-O2-2 12, V-O2-3 8, V-O2-4 31, V-O2-5 6,
  V-O2-6 8, V-O2-7 12, V-O2-8 8, V-O2-9 9, V-O2-10 4, V-O2-11 9,
  V-O2-12 1; named 118 + 58 shared-helper checks = 176); full suite TOTAL 8474
  [ok] across 94 harnesses (8298 cycle-123 baseline + 176
  new — exact, no drift), all exits 0, zero compile
  warnings, 0 "  [FAIL]" lines; run log at goal
  hidden_files/scratch-c125-linux/run_all.log (stub compiled
  once to stub.o, then each harness linked against it).
  Local OpenSim answers on 127.0.0.1:9000 (HTTP 404 = grid
  listening; grid was UP at cycle start and close, no
  restore needed); nothing downloaded, /tmp harness
  binaries removed.
- PENDING (honest, not faked): Qt 6 build (no Qt 6 on VM);
  base .so link (no C ABI export yet); live O2 legs
  L-O2-1–L-O2-8 wait on the .so + Qt 6 + a live session;
  G-O2-1 stays open (never-tabbed panels await O4);
  animesh_harness.cpp still has NO CMake target
  (pre-existing since cycle 2, not fixed here).
- Catch-up for next cycle: base C ABI export landing ->
  link real .so -> all 94 harnesses live vs local OpenSim
  -> Qt 6 build proof on a machine with Qt.

PUSH: local commit f980ed6, pushed to Kaleaon/linkpoint-linux
main as 436d246f2d23ed8784d4f442f95ba7c9c387710c (remote tree
a5e9407232c6b14231d064e9c14482bdf78933da == local tree,
verified; remote head read immediately before push was
still c45611ea, tree 059302c5 == local parent tree — no push
race; ref updated directly, no 422 on the first attempt;
remote head re-read after = 436d246f, parent = c45611ea).

## Cycle 126 — O2 re-verification + animesh CMake target (Dec 4, 2026, ~03:5x CST close)
- Target: complete the owed cycle-125 legs. (a) Re-verify the
  cycle-125 O2 landing (no drift since remote ca5056eb). (b) Land
  the animesh_harness.cpp CMake target — a pre-existing gap since
  cycle 2, on the catch-up list. The live O2 legs L-O2-1–L-O2-8
  still wait on the base .so + Qt 6 — NOT attempted, NOT faked.
- (a) VERIFIED-ALREADY: full suite re-run BEFORE the change:
  TOTAL 8474 [ok] across 94 harnesses, zero [FAIL], zero compile
  warnings, all exits 0; diff vs scratch-c125-linux/run_all.log
  is empty. O2 harness specifically: 176 checks, 0 failures
  (V-O2-1..V-O2-12). No drift since cycle 125.
- (b) LANDED: CMake target for animesh_harness, restored verbatim
  in its chronological slot (between login_harness and
  e1_light_harness, same pattern as every other harness target).
  Root cause of the gap: cycle 2 added the target (15fc21f) and
  cycle 3's E-1 edit overwrote the block instead of inserting
  after it (e93ebc8) — the target was lost, not never written.
- Real bug found and fixed IN-CYCLE (stub, not contract): the
  stub did NOT compile under CMake's default -std=gnu++17 —
  'unix' is a predefined GCC macro in gnu mode, so
  pr5_format_utc_basic's 'int64_t unix' parameter errored
  ("expected ',' or '...' before numeric constant"). Renamed
  to unix_seconds (3 lines: definition + 2 uses); no behaviour
  change. This means NO CMake harness target had ever actually
  been built via CMake before — the g++ run loop uses
  -std=c++17 (strict mode, no 'unix' macro), so the defect
  never surfaced. The animesh target is the first CMake-built
  harness; the same latent defect would have hit any other
  target built via CMake, and is now fixed for all of them.
- Verified: cmake configure + build of animesh_harness clean
  (zero warnings), binary runs with output identical to the
  pre-change g++ run (base_not_linked throughout, rc=0);
  full suite re-run AFTER the change: TOTAL 8474 [ok], diff vs
  the pre-change run log empty, pr5 harness still 152; run logs
  at goal hidden_files/scratch-c126-linux/run_all.log and
  run_all_after.log (stub compiled once to stub.o, then each
  harness linked against it). Local OpenSim answers on
  127.0.0.1:9000 (HTTP 404 = grid listening; grid was UP at
  cycle start and close, no restore needed); nothing
  downloaded, /tmp harness binaries removed. Disk 53 GB free
  at cycle start and close — BELOW the 55 GB floor.
- PENDING (honest, not faked): Qt 6 build (no Qt 6 on VM);
  base .so link (no C ABI export yet); live O2 legs
  L-O2-1–L-O2-8 wait on the .so + Qt 6 + a live session;
  G-O2-1 stays open (never-tabbed panels await O4).
- Catch-up for next cycle: base C ABI export landing ->
  link real .so -> all 94 harnesses live vs local OpenSim
  -> Qt 6 build proof on a machine with Qt.

PUSH: local commit 8f0ec02, pushed to Kaleaon/linkpoint-linux
main as 8c866976191824fdaf0605aa68949ce2a18352ed (remote tree
e87b461fbbb6bebc4565036f539d42cd8f8c852a == local tree,
verified; remote head read immediately before push was
still ca5056eb, tree b1596bf9 == local parent tree — no push
race; ref updated directly, no 422 on the first attempt;
remote head re-read after = 8c866976, parent = ca5056eb).

## Cycle 131 — O5 layout-pack switcher (Dec 4, 2026, ~06:4x CST close)
- Target: O5 layout-pack switcher (in-app pack switch, live, no
  relogin), LANDED on linkpoint-pc remote main 67d11c48 (local
  pc-seed 7b0b330, tree 88ed49d5, parent f02e37ba, committed
  06:05:36 CST Dec 4 2026; "O5 layout-pack switcher: switchPack +
  header quick-switcher + per-pack persistence (V-O5-1..12)").
  Spec hidden_files/o5-layout-pack-switcher-spec.md, read in full;
  trunk sources read directly (PcDockedWindow.kt switchPack :484,
  loadLayoutState :627, saveLayoutState :652; PcLayoutModel.kt
  fromPropertiesForPack :871, applyPack :507; Main.kt Settings
  combo :2661-2680, header quick-switcher :3058-3065; SelfTest
  runO5LayoutPackSwitchChecks V-O5-1..V-O5-13).
- LANDED: O5 C ABI contract in include/linkpoint_base.h
  (lp_layout_from_properties_for_pack — the forced per-pack
  loader; lp_layout_merge_save_properties; lp_layout_switch_pack
  — in-place, steps 1-5 of spec §3.1; lp_layout_chrome_placement
  + lp_layout_chrome_placement_for_nav_chrome;
  lp_layout_pack_display_name / lp_layout_pack_subtitle;
  lp_layout_switch_status) + stub extension (the pure switcher
  decisions computed for real) + tools/o5_layout_harness.cpp
  (V-O5-1..V-O5-13) + CMake target + docs/O5-LAYOUT-PACK-
  PARAMETERS.md (switch sequence, per-pack memory, Zen+palette,
  floating+narrow, navChrome table, Linux parameters, vectors,
  live legs L-O5-1–L-O5-8).
- Stub change owned this cycle (the O1 loader refactor): the O1
  loader body is now a shared static o1_from_properties_impl
  with a pack_override parameter; lp_layout_from_properties
  calls it with nullptr (unforced, as before) and the new
  lp_layout_from_properties_for_pack calls it with the named
  pack. The version > 1 fallback now loads the resolved pack's
  defaults in both paths (Kotlin's fromPropertiesOrDefaults
  behaviour); V-O1-7's version-99 case has packKey "nope" ->
  polished either way, so its expectation is unchanged — the
  full-suite re-run confirms zero drift.
- Corrections carried verbatim: C-O5-4 (320 -> 240, never 76 —
  the 240-dp minimum clamps the 76-dp lcars rail); C-O5-6 (no
  sideDockMaxWidthDp shrink on the switch path — floating rects
  clamp to the viewport only); C-O5-7 (forced loader never reads
  layout.packKey from the file + merge-save deletes only the
  switched pack's namespaced keys); C-O5-8 (the applyPack repair
  pass is a no-op on the switch path by construction, kept to pin
  the sequence). C-O5-5 (no movable toolbar component — placement
  is data) is pinned by lp_layout_chrome_placement_for_nav_chrome.
- Verified: o5_layout harness compiles clean (g++ -std=c++17
  -Wall -Wextra, zero warnings) + runs, all 220 stub checks pass
  (named V-O5-1 1, V-O5-2 1, V-O5-3 1, V-O5-4 1, V-O5-5 1,
  V-O5-6 1, V-O5-7 1, V-O5-8 1, V-O5-9 1, V-O5-10 1, V-O5-11 1,
  V-O5-12 1, V-O5-13 1; plus 207 shared-helper checks);
  CMake configure + build of the o5_layout_harness target clean
  (zero warnings), binary runs 220 checks, 0 failures; full suite
  TOTAL 8694 [ok] across 95 harnesses (8474 cycle-126 baseline +
  220 new — exact, no drift; diff vs
  scratch-c126-linux/run_all.log shows only the added o5 line),
  0 "FAIL" lines, zero compile warnings, all exits 0; run log at
  goal hidden_files/scratch-c131-linux/run_all.log (stub compiled
  once to stub.o, then each harness linked against it). Local
  OpenSim answers on 127.0.0.1:9000 (HTTP 404 = grid listening;
  grid was UP at cycle start and close, no restore needed);
  nothing downloaded, /tmp harness binaries removed. Disk 52 GB
  free at cycle start and close — BELOW the 55 GB floor.
- PENDING (honest, not faked): Qt 6 build (no Qt 6 on VM); base
  .so link (no C ABI export yet); live O5 legs L-O5-1–L-O5-8
  wait on the .so + Qt 6 + a live session; G-O5-1–G-O5-10 stay
  open as the spec records them.
- Catch-up for next cycle: base C ABI export landing -> link
  real .so -> all 95 harnesses live vs local OpenSim -> Qt 6
  build proof on a machine with Qt.

PUSH: local commit 5ede3bf, pushed to Kaleaon/linkpoint-linux
main as a1949b033b45fd326668ea91231b50665a6292e5 (remote tree
fb1896435c75a727700d8bc37aaa19402ffd8700 == local tree,
verified; remote head read immediately before push was
0103ee3fb6359f729aba91cf3bdd2fce1a579e47, tree
381d16027406ed55e7fa69744321851a0169b9cb == local parent tree
381d16027406ed55e7fa69744321851a0169b9cb — the remote head sha
differs from the local parent sha (62609a7) but the TREES match:
the remote line is the API-recreated form of the same content,
so no push race and nothing reverted; ref PATCHed, no 422 on
the first attempt; remote head re-read after = a1949b03,
parent = 0103ee3f).

## Cycle 132 — Refraction-pass tone-mapping / post-processing (Dec 4, 2026, ~09:04 CST close)
- Target: refraction-pass tone-mapping / post-processing fix, LANDED
  on Linkpoint-Android remote main
  6d1e7a7f5865a87a77080593f7febd536d1b66ce (parent
  e58394041d5319640d519e59696e6ad06ffdc13e, committed 11:59:21Z =
  05:59:21 CST Dec 4, 2026; "fix(water): disable post-processing
  on the refraction pass"). Files (3, +41/−9): RefractionPass.kt
  +15/−0, WaterRefractionMaterialTest.kt +19/−4 (new test
  refractionPassDisablesPostProcessing), materials/water.mat +7/−5
  (comment only — no .mat change). Commit + diff fetched via the
  GitHub API PAT route by the cancelled cycle-132 leg and saved in
  goal hidden_files/scratch-c132-linux/ (commit.json + diff.txt);
  the trunk one-liner (`view.isPostProcessingEnabled = false`) and
  the new trunk test (source contains that line) re-verified from
  the saved diff this cycle — do NOT re-derive from the stale
  local Android tree.
- LANDED (recovered from the cancelled cycle-132 Linux leg's
  stranded tree — reviewed + re-verified this cycle, no content
  change): tone-mapping C ABI contract in
  include/linkpoint_base.h (LpToneMappingMode / LpViewKind /
  LpViewPostConfig; lp_refraction_post_enabled +
  lp_refraction_tone_mapping + lp_view_post_config pure helpers
  computed for real; lp_water_refraction_pass_post_enabled +1
  session verb, PROPOSED-ONLY) + stub extension + tools/
  tone_mapping_harness.cpp (T1–T7, 34 checks) + CMake target +
  docs/TONE-MAPPING-REFRACTION-PARAMETERS.md (model, contract,
  vectors, .mat comment, known-unverified points, Qt 6
  consumption, live legs L-TM-1–L-TM-4). The stranded leg's own
  run had already shown tone_mapping 34/34 in its partial
  run_all.log (which stopped at water_target_harness when the
  leg was cancelled); the full suite was re-run fresh this cycle
  (see below). Header UPDATE notes close the cycle-118
  known-unverified point (1), possible double tone-mapping of
  the sample, in the consumption + per-eye sections; point (2),
  the transparent-blend ghost at low opacity, stays OPEN
  (BF-WR-3, carried in the parameters doc §6).
- Verified: tone_mapping harness compiles clean (g++ -std=c++17
  -Wall -Wextra, zero warnings) + runs, all 34 stub checks pass
  (T1 5, T2 5, T3 4, T4 2, T5 3, T6 8, T7 7); full suite TOTAL
  8728 [ok] across 96 harnesses (8694 cycle-131 baseline + 34
  new — exact, no drift), 0 "FAIL" lines, zero compile warnings
  (the 5 "warning" matches in the log are [ok] check names, not
  compiler warnings), all exits 0; run log at goal
  hidden_files/scratch-c133-linux/run_all.log (stub compiled once
  to stub.o, then each harness linked against it). Local OpenSim
  was INACTIVE at cycle start, restored once via
  opensim-instance/ensure-running.sh, then answers on
  127.0.0.1:9000 (HTTP 404 = grid listening); nothing
  downloaded, /tmp harness binaries removed. Disk 52 GB free at
  cycle start and close — BELOW the 55 GB floor.
- PENDING (honest, not faked): Qt 6 build (no Qt 6 on VM); base
  .so link (no C ABI export yet); live legs L-TM-1–L-TM-4 wait
  on the .so + Qt 6 + a live session; the transparent-blend
  ghost (BF-WR-3) stays open; a device run is still the only
  proof the two views agree pixel-for-pixel.
- Catch-up for next cycle: base C ABI export landing -> link
  real .so -> all 96 harnesses live vs local OpenSim -> Qt 6
  build proof on a machine with Qt.

PUSH: local commit 7338f3c, pushed to Kaleaon/linkpoint-linux
main as 15bdcf6ca58be8c223c65bd4e402a3d4856490b3 (remote tree
b572001d7b33d4e80e86e896c0ef2dd402ef8946 == local tree,
verified; remote head read immediately before push was
6ca5043935bfc9af00f7ee4373ba7fa2fa6fade6, tree
99b7ba6b192154f3ebdfb1d3d763062ec3e496a4 == local parent tree
99b7ba6b192154f3ebdfb1d3d763062ec3e496a4 — head gate passed in a
separate step, no push race; ref PATCHed, no 422 on the first
attempt; remote head re-read after = 15bdcf6c, parent =
6ca50439).

## Cycle 133 — .anim rotation interpolation (slerp) (Dec 4, 2026, ~09:26 CST close)
- Target: slerp .anim rotation interpolation, LANDED on
  Linkpoint-Android remote main
  8b9d7f38f0b1cb77c759a174587661fd094a0853 (parent
  9ef900e741266af48d8f5779636d4e23a6a797cf, committed
  13:54:23Z = 07:54:23 CST Dec 4, 2026, "fix(core): slerp
  .anim rotation interpolation instead of nlerp"). Files
  (3, +195/−3): AnimDecoder.kt +40/−1 (slerpQuat + the
  sampleRotation call-site switch), AnimationPlayer.kt
  +2/−2 (two blend-accumulation call sites),
  AnimationSlerpTest.kt +153 new (7 tests). Trunk commit +
  AnimDecoder.kt fetched via the GitHub API PAT route this
  cycle and saved in goal hidden_files/scratch-c133-linux/
  (slerp-commit.json + AnimDecoder-8b9d7f38.kt, blob-sha
  verified 336fa52d — the first GH_DECODE=1 fetch had a
  12-byte wrapper artifact, so the file was re-fetched
  raw and hash-matched before any transcription).
- LANDED: slerp C ABI contract in include/linkpoint_base.h
  (lp_anim_slerp_quat + lp_anim_nlerp_quat, pure, computed
  for real in the stub; quaternions as float [4] in
  [x, y, z, w] order, the Director-section convention;
  shortest arc, near-identical fallback at dot > 1 − 1e-6,
  degenerate nlerp returns IDENTITY — the pinned
  difference from lp_director_nlerp, which returns `a`)
  + tools/anim_slerp_harness.cpp (S1–S8, 32 checks,
  translating all 7 trunk tests + the nlerp fallback's
  own pins + argument guards) + CMake target +
  docs/ANIM-SLERP-PARAMETERS.md (model, contract,
  vectors, base note, Qt 6 consumption, live legs
  L-ANIM-1–L-ANIM-4, traps, base follow-ups). COUNTED
  NAMES +0 — the two pure helpers are NOT counted
  names, exactly as the cycle-105/109/111/112/117/118/
  119 pure helpers; the freeze is unchanged by this
  chunk. No session verb: the shell calls the pure
  helpers directly.
- Verified: anim_slerp harness compiles clean (g++
  -std=c++17 -Wall -Wextra, zero warnings) + runs, all 32
  stub checks pass — including the S1 discriminator
  (slerp 22.5 deg, z = 0.19509, vs nlerp ~21.6 deg,
  z = 0.18735 at t = 0.25 of a 90-degree turn), which
  proves the harness can tell the fix from the old
  behaviour; full suite TOTAL 8760 [ok] across 97
  harnesses (8728 + 32 new — exact, no drift), 0 "FAIL"
  lines, zero compile warnings (the "warning" matches in
  the log are [ok] check names, not compiler warnings),
  all exits 0; run log at goal hidden_files/
  scratch-c133-linux/run_all.log (stub compiled once to
  stub.o, then each harness linked against it). One
  full-suite run was SIGTERM-killed at ~41 s by the
  runtime during the session compaction (no output, no
  log damage — the log had been reset at run start);
  re-run fresh and clean, 333 s. Local OpenSim answers
  on 127.0.0.1:9000 (restored in the preliminary leg);
  nothing downloaded, /tmp harness binaries removed.
  Disk 52 GB free at cycle close — BELOW the 55 GB
  floor.
- Base note (read-only finding, no base touch): base-seed
  ALREADY has slerp — KeyframeMotion.kt:163 nlerp(t, a,
  b) dispatches to slerp when dot < 0, and slerp(t, a, b)
  at :175 with the nlerp fallback at dot > 0.9995f. The
  trunk fix brings the trunk's core/ module in line with
  what base already does. Threshold divergence recorded,
  not resolved: trunk fallback at dot > 1 − 1e-6, base at
  dot > 0.9995f — the base loop owns any alignment.
  DirectorSampler nlerps rotation between keyframes
  (DirectorPlayback :201) — a different surface, also
  base-loop territory. The trunk's verify-plan.sh scoped
  run (183 core incl. 7 new + 36 material + 26 app-water
  = 245, ALL RUNS OK) is cited from the commit message,
  not re-run here — the Linux leg ran the translated
  harness, not the trunk's JUnit suite.
- PENDING (honest, not faked): Qt 6 build (no Qt 6 on
  VM); base .so link (no C ABI export yet); live legs
  L-ANIM-1–L-ANIM-4 wait on the .so + Qt 6 + a live
  session; the keyframe-track lookup + player weight
  loop are player composition over these helpers — the
  harness pins the interpolation step, not the player.
- Catch-up for next cycle: base C ABI export landing ->
  link real .so -> all 97 harnesses live vs local
  OpenSim -> Qt 6 build proof on a machine with Qt.

PUSH: local commit ee8821d, pushed to Kaleaon/linkpoint-linux
main as 34c7101bab6ef3aa2235dcad9e12a0e22f592028 (remote tree
d18edd989db6dd350a1ab58178cde4c6c9bfa138 == local tree,
verified; remote head read immediately before push was
b412fd2836a87add57b90cc4238849ce8d82b06c, tree
0144db465b5f2bb051087ed18db0e5f7c4ad38e0 == local parent tree
0144db465b5f2bb051087ed18db0e5f7c4ad38e0 — head gate passed in
a separate step, no push race; ref PATCHed, no 422 on the
first attempt; remote head re-read after = 34c7101b,
parent = b412fd28).

## Cycle 136 — perf: memory pressure + clamp sampler + avatar prefetch (Dec 4, 2026, ~10:3x CST close)
- Target: "perf: optimize memory management and texture
  sampling", LANDED on Linkpoint-Android remote main
  a3349b9aded73d654e3cf62e0141fc949ce42918 (parent
  8b9d7f38f0b1cb77c759a174587661fd094a0853, committed
  2026-12-04T16:11:19Z = 10:11:19 CST, "perf: optimize
  memory management and texture sampling"). Files (21,
  +647/−137): AndroidManifest.xml +1 (largeHeap),
  gradle.properties +1 (configuration-cache, build-only),
  LinkpointApp.kt +12 (onTrimMemory), ViewerHost.kt
  +17/−1 (trimMemory + avatar requestMip), Materials.kt
  +7 (clampLinearSampler), EnvironmentRenderer.kt +3/−3,
  WaterPrimRenderer.kt +2/−2, WorldRenderer.kt +6
  (surfaceChanged unbind/rebind), WaterRefractionMaterial-
  Test.kt +44 (2 tests), ViewerSession.kt +23/−18
  (forEachObject rewrite + pruneMediaImpls fix),
  SoundFetcher.kt +14 (trimMemory), SoundScene.kt +88/−86
  (re-indent only), BackgroundAssetCache.kt +15/−4,
  DynamicCubemap.kt +26/−11, TextureData.kt +129/−4
  (bounded LRU decoded caches + trimMemory),
  CapabilityAssetCache.kt +65/−3 (maxCachedBytes +
  trimMemory), AssetFetcher.kt +72/−5 (mesh/sculpt budgets
  + trimMemory), SceneStore.kt +4, TextureTest.kt +46
  (budget + trim test), plus Joe's OOM bug report
  public/assets/aistudio/linkpoint-bug-6d6e08bb48b02b76-
  82022019_f394fe64.md +72 (NOT mirrored as a file —
  tracked as L-PERF-OOM-1). Commit record + every patch
  fetched via the GitHub API PAT route this cycle and read
  from the fetched JSON (not from the stale local Android
  tree).
- LANDED: PERF C ABI contract in include/linkpoint_base.h
  (memory-pressure trim order + budgets + LRU eviction +
  prune scan + clamp-linear sampler descriptor + resize
  steps + prefetch mip dims; session verbs lp_memory_trim
  + lp_avatar_prefetch_request) + tools/perf_harness.cpp
  (V-PERF-1..V-PERF-8, 78 checks, translating the trunk's
  2 WaterRefractionMaterialTest tests + the TextureTest
  budget/trim test + the trim-order/budget/eviction
  decisions) + CMake target +
  docs/PERF-MEMORY-SAMPLER-PREFETCH-PARAMETERS.md (source,
  vectors, Android→Linux level mapping, trim/budget
  tables, L-PERF-OOM-1, sampler, resize, prefetch, live
  legs L-PERF-1–L-PERF-7, gaps G-PERF-1–G-PERF-6).
  COUNTED NAMES +2 session verbs (lp_memory_trim,
  lp_avatar_prefetch_request). The pure helpers are NOT
  counted names, exactly as the cycle-105/109/111/112/
  117/118/119/133 pure helpers.
- Verified: perf harness compiles clean (g++ -std=c++17
  -Wall -Wextra, zero warnings) + runs, all 78 stub
  checks pass — including the discriminators (second
  12 KB texture evicts the first under a 16 KB cap; 128px
  preview 65536 B vs 512px full 1048576 B = 16x; empty
  impl map prunes with 0 snapshots + 0 lookups; the
  repeating mipmap sampler FAILS is_clamp_linear while
  the clamp sampler passes); CMake configure + build of
  the perf_harness target clean (zero warnings), binary
  runs 0 failures; full suite TOTAL 8838 [ok] across 98
  harnesses (8760 + 78 new — exact, no drift), 0 [FAIL]
  lines, zero compile warnings, all exits 0; per-harness
  summary-line diff vs scratch-c134-linux/run_all.log is
  EMPTY except the added perf_harness line (the section
  bodies differ only by the old log's bare "exit=0" echo
  line — harness outputs byte-identical); run log at goal
  hidden_files/scratch-c136-linux/run_all.log (stub
  compiled once to stub.o, then each harness linked
  against it; binaries removed after each run). Local
  OpenSim answers on 127.0.0.1:9000 (HTTP 404 = grid
  listening; grid was UP at cycle start and close, no
  restore needed); nothing downloaded, /tmp harness
  binaries removed. Disk 66 GB free at cycle close —
  ABOVE the 55 GB floor (was 52 GB at cycle 134).
- Base note (read-only finding, no base touch): the
  commit's trunk core changes (TextureData,
  CapabilityAssetCache, AssetFetcher, ViewerSession
  prefetch wiring, SoundFetcher/SoundScene,
  BackgroundAssetCache, DynamicCubemap, SceneStore) are
  trunk-vendored core — the header is a documented target
  contract the base-side export must satisfy; the base C
  ABI export is still pending (base sessions' work, U-67
  in flight, Session 2 flag blocks base-seed ops). The
  trunk's verify-plan.sh scoped run is cited from the
  commit message, not re-run here — the Linux leg ran the
  translated harness, not the trunk's JUnit suite.
- PENDING (honest, not faked): Qt 6 build (no Qt 6 on
  VM); base .so link (no C ABI export yet); live legs
  L-PERF-1–L-PERF-7 wait on the .so + Qt 6 + a live
  session; G-PERF-1 (Linux pressure thresholds unpinned)
  stays open as the spec records it.
- Catch-up for next cycle: base C ABI export landing ->
  link real .so -> all 98 harnesses live vs local
  OpenSim -> Qt 6 build proof on a machine with Qt.

PUSH: local commit 2831fef, pushed to Kaleaon/linkpoint-linux
main as 4c466cedb152189ad6b81d00d63448e6ff56c02c (remote tree
ac7b224705b2e6eef75dfff867250323a45e3b6c == local tree,
verified; remote head read immediately before push was
be65f5790ad87448c544512765f08904e983ba64, tree
f86e3ea5ae25ea7a185b95417665e3dcc80f7f21 == local parent tree
f86e3ea5ae25ea7a185b95417665e3dcc80f7f21 — head gate passed,
no push race; ref PATCHed, no 422 on the first attempt;
remote head re-read after = 4c466ced, parent = be65f579).

## Mirror cycle 137 — O3 login profiles + G-D1 diagnostics (Linux) — LANDED (completed late by the cycle-138 leg)
The cycle-137 leg wrote the code + docs + harness into the
working tree and verified it but ended before committing;
the cycle-138 leg inspected the staged/untracked content,
re-ran the harness, and committed + pushed it as its own
commit. Source: linkpoint-pc remote main e044a841
("Modernization 2026-12-04: docked window default +
maximised + live resize (O2 complete), O3 login (pack
geometry, LOGIN 4010 title, saved profiles, Aditi/Kitely
chips, fullscreen-capable), Diagnostics header dialog
(G-D1)", committed 2026-12-04T16:29:13Z, parent 5f6bfc83;
AppConfig.kt +70/-7, Main.kt +297/-23, SelfTest.kt
+143/-8, PcDockedWindow.kt +17/-0).
- Landed: O3 saved-profile contract (LpLoginProfile,
lp_login_profile_* label/sanitize/upsert/remove/load,
lp_login_picker_grid_* Aditi/Kitely chips,
lp_login_form_column_width, lp_login_start_valid; NEVER a
password — no credential field by construction) + G-D1
diagnostics dialog contract (LpDiagnosticsSummaryInput,
lp_diagnostics_summary_line/_count, 8 live lines, honest
NOT CONNECTED SimStats line) + the O2 docked-default flip
(layout.docked.enabled default ON, parse `!= "false"`,
maximised open, live resize lp_layout_docked_resize_viewport,
880x560 tabbed fallback) in include/linkpoint_base.h,
docs/O2-DOCKED-SESSION-WINDOW-PARAMETERS.md and
tools/o2_docked_harness.cpp (V-O2-1 re-pinned, V-O2-13
added); docs/O3-LOGIN-PROFILES-PARAMETERS.md +
docs/G-D1-DIAGNOSTICS-DIALOG-PARAMETERS.md;
tools/modernization_137_harness.cpp + stub extension +
CMake target.
- Verified by the completing leg: modernization_137_harness
compiles clean (g++ -std=c++17 -Wall -Wextra) + runs,
49/49 [ok]; o2_docked_harness re-run, 193/193 [ok];
local OpenSim answers on 127.0.0.1:9000 (HTTP 404 = grid
listening); nothing downloaded.
- PENDING (honest, not faked): Qt 6 build (no Qt 6 on VM);
base .so link (no C ABI export yet); live O3/G-D1 legs
wait on the .so + Qt 6 + a live session.

PUSH (cycle 137): local commit cf398f5, pushed to
Kaleaon/linkpoint-linux main as
4c86e4bfaacf2e3e374f55ba43cfc209aa1d62d0 (remote tree
79a6c296b9da78f8f8cdc2b0ff4833c27276613d == local tree,
verified; remote head read fresh immediately before push
was still 303f7bd6e461401d5e726996aa9bcc59cf771b66, tree
1e3800c7c4fe0cd0381e7b32ce133d9fce30e2b4 == local parent
tree — no push race; ref updated, no 422; remote head
re-read after = 4c86e4bf, parent = 303f7bd6). Push note:
api_push_generic.py lives at
~/workspace/linkpoint-design-work/push/api_push_generic.py
(the brief's linkpoint-repos-work/push/ path does not
exist); used with GH_REPO_NAME=linkpoint-linux and FULL
40-char shas.

## Mirror cycle 138 — O7-a slice 1: TOGGLE_HUD rename + alias, atomic layout save, saved viewport (Linux) — LANDED
Source: linkpoint-pc remote main be19cf5b ("Modernization
pass 2: O7-a slice 1 (TOGGLE_HUD rename + alias, atomic
layout save, saved viewport), ...", local twin c257520 in
pc-seed; PcLayoutModel.kt +14, GamepadMapping.kt +6,
PcDockedWindow.kt viewport/resize hunks, Main.kt
layout-save/viewport hunks, SelfTest.kt
runO7ZenPersistenceChecks, 4 vectors). ONLY slice 1 is
mirrored — the other six bundle slices (chat modernisation,
inventory favourites, minimap, adaptive quality, font
scaling, O4 panels) are queued for later cycles, and the
Main.kt frame-wiring half of O7-a (D-O7-1/2/4/5/6/7/10 +
V-O7-1..6/9/10) lands as slice 2. AppConfig.kt +4 in the
same commit is the adaptive-quality slice, NOT O7-a —
deliberately not mirrored; the mute_list FLOATING default
is the O4 slice, likewise not mirrored.
- Landed: O7-a slice-1 C ABI contract in
include/linkpoint_base.h (LP_WORLD_TOGGLE_HUD alias
enumerator, same value as LP_WORLD_TOGGLE_ZEN_HUD;
lp_world_action_from_name / lp_world_action_name;
LpWindowGeometry + lp_viewport_save_geometry /
lp_viewport_restore_geometry; lp_layout_saved_viewport;
lp_layout_file_path / lp_viewport_file_path (XDG);
lp_layout_save_atomic — temp file in the same directory +
fsync + rename(2)) + the two saved-viewport keys written
by the stub's o1_to_properties_text (additive, schema
stays v1) + tools/o7a_slice1_harness.cpp (V-O7-7 atomic
save, V-O7-8 saved viewport, V-O7-11 rename, V-O7-12
quit-in-Zen, window-geometry vectors; 73 checks) + stub
extension + CMake target + docs/O7A-SLICE-1-PARAMETERS.md.
The gamepad harness's pinned serialised-defaults length
moves 1279 -> 1271 with the rename (TOGGLE_ZEN_HUD is 14
chars, TOGGLE_HUD 10, twice) — the only other file
touched, and the delta was verified against the pre-change
stub (old stub: 1279, 122/122; new stub: 1271, 122/122).
- Verified: o7a_slice1_harness compiles clean (g++
-std=c++17 -Wall -Wextra, zero warnings) + runs, 73/73
[ok]; gamepad_harness re-run 122/122 [ok]; named
harnesses re-run after the stub change (login, animesh,
e1_light, macro, e3_light, perf, o2_docked 193/193,
modernization_137 49/49) — all still base_not_linked as
expected; full suite TOTAL 8977 [ok] across 100 harnesses
(8838 cycle-136 baseline + 17 o2 growth from cycle 137 +
49 cycle-137 + 73 new — exact, no drift), 0 [FAIL] lines,
zero compile warnings, all exits 0. Run log at goal
hidden_files/scratch-c138-linux/run_all.log. Local OpenSim
answers on 127.0.0.1:9000 (HTTP 404 = grid listening; grid
was UP at cycle start and close, no restore needed);
nothing downloaded, /tmp harness binaries removed. Disk
64 GB free at cycle close — ABOVE the 55 GB floor.
- PENDING (honest, not faked): Qt 6 build (no Qt 6 on VM);
base .so link (no C ABI export yet); live O7-a legs
(atomic save under crash/interrupt, saved-viewport load
on a wide monitor, rename alias against old user config
files) wait on the .so + Qt 6 + a live session; slice 2
(Main.kt frame wiring, V-O7-1..6/9/10) and the other six
bundle slices are queued.
- Catch-up for next cycle: base C ABI export landing ->
link real .so -> all 100 harnesses live vs local OpenSim
-> Qt 6 build proof on a machine with Qt.

PUSH (cycle 138): local commit 75db908, pushed to
Kaleaon/linkpoint-linux main as
780d13a5b6c3c199538d5f5cc08aac919bbceacb (remote tree
247abfb486468fcc9e7faec61efb00791b3918fb == local tree,
verified; remote head read immediately before push was
still 4c86e4bfaacf2e3e374f55ba43cfc209aa1d62d0, tree
79a6c296b9da78f8f8cdc2b0ff4833c27276613d == local parent
tree — no push race; ref updated, no 422; remote head
re-read after = 780d13a5, parent = 4c86e4bf).

## Mirror cycle 139 — be19cf5b slice 2: chat modernisation (@mentions, group snooze, torn-off IM) (Linux) — LANDED
- START: mirror target = be19cf5b slice 2 — chat modernisation
(@mentions, group snooze, torn-off IM), LANDED on linkpoint-pc
remote main be19cf5b (local twin c257520, tree 88ed49d5, in
pc-seed; remote be19cf5b is the same content under a different
sha — verified by tree, not by sha). Read ONLY the ChatModern.kt
slice from c257520 (read-only reference). Do NOT fold in: O7-a
slice 1 (mirrored in cycle 138), inventory favourites, minimap,
adaptive quality, font scaling, O4 panels. STATE.md session lock:
CLEAR — cycle 138 completed 13:0x CST, no session in flight. Disk
65 GB free — ABOVE the 55 GB floor; source-only work, no
downloads. Base-seed NOT to be touched (U-67 in flight there;
Session 2 flag blocks base-seed ops). NO WORK-QUEUE claim —
chat modernisation lives in the PC trunk, not base commonMain.
- Landed: chat-modernisation C ABI contract in
include/linkpoint_base.h (LpMentionMatch +
lp_chat_mention_name_forms / lp_chat_find_mentions /
lp_chat_is_mention_for; LP_CHAT_SNOOZE_ONE_HOUR_MS /
EIGHT_HOURS_MS / INDEFINITE + LpChatSnoozeEntry +
lp_chat_snooze_is_snoozed / until / serialize / parse /
prune_expired / file_path / save / load; lp_chat_torn_off_
is_detached / detach / reattach / prune) + tools/
chat_modernisation_harness.cpp (V-CM-1..V-CM-8, 74 checks) +
stub extension (pure helpers computed for real; snooze save/load
are local filesystem operations and run for real too) + CMake
target + docs/CHAT-MODERNISATION-PARAMETERS.md.
- Pinned from pc-seed c257520 (read-only reference): the
MentionDetector rules (name forms full/first/last-unless-
"Resident", '@' + bare forms, longest first, word boundaries
both sides, word char = letter/digit/'_'/'.', case-insensitive,
non-overlapping in order; isMentionFor excludes outgoing,
history and self lines), the GroupSnooze rules (1h / 8h /
indefinite, v1 "# linkpoint-group-snooze v1" serialisation
sorted by group id, fail-open load, atomic save, duplicate id
keeps first position and takes the last value), the
TornOffConversations set logic (detach / reattach / prune).
Translated to Linux parameters, never copied: resizable desktop
window (torn-off IM = separate Qt top-level window),
keyboard-first Tab/Enter/Esc, XDG config ~/.config/linkpoint/
(snooze file linkpoint-group-snooze-<safe>.properties, username
sanitised), password never stored, per-install device id hashed
by base.
- Deliberately NOT declared: no completion-popup symbol (Qt
widget, shell-side), no send/chat verb, no notification symbol,
no mention-highlight rendering symbol, no IM-window symbol (Qt
top-level), no snooze-setter session verb (the shell owns the
map; the base pushes no notifications to suppress). Two
harness-side corrections owned in-cycle (both my own
expectations, not stub bugs): "@Kaleaon Resident" is 17 chars
(span 0..17, not 0..16) and "Kaleaon Resident" is 16 (span
0..16, not 0..15); in "x@kaleaon" the '@' form cannot start
after a word char but the BARE name after it still matches
(span 2..9, token "kaleaon" — '@' is not a word character,
and the token keeps the text's case).
- Verified: chat_modernisation_harness compiles clean (g++
-std=c++17 -Wall -Wextra, zero warnings) + runs, 74/74 [ok];
CMake configure + build of the chat_modernisation_harness
target clean (zero warnings), binary runs 74 checks, 0
failures; full suite TOTAL 9051 [ok] across 101 harnesses
(8977 cycle-138 baseline + 74 new — exact, no drift), 0
[FAIL] lines, zero compile warnings, all exits 0 (gamepad
122/122, o7a_slice1 73/73, modernization_137 49/49, o2_docked
193/193 — identical to cycle 138; login + animesh use a
different output format with no [ok] markers but both ran,
exit 0). Run log at goal
hidden_files/scratch-c139-linux/run_all.log. Suite note: the
first sweep pass was SIGTERM-killed mid-run by an exec-service
restart (34/101 logged, all passing, /tmp binaries wiped);
the resume pass recompiled the stub onto the home disk and
re-ran only the unlogged harnesses — the log is the union of
both passes. Local OpenSim answers on 127.0.0.1:9000 (HTTP 404
= grid listening; grid was UP at cycle start and close, no
restore needed); nothing downloaded, /tmp harness binaries
removed. Disk 65 GB free at cycle close — ABOVE the 55 GB
floor.
- PENDING (honest, not faked): Qt 6 build (no Qt 6 on VM);
base .so link (no C ABI export yet); live chat legs L-CM-1–
L-CM-5 (live mention surfacing, completion popup, snooze
round-trip + expiry + crash-safe save, torn-off IM window,
atomic-save crash leg) wait on the .so + Qt 6 + a live
session; the other be19cf5b bundle slices (inventory
favourites, minimap, adaptive quality, font scaling, O4
panels) and the O7-a slice-2 frame wiring are queued.
- Catch-up for next cycle: base C ABI export landing -> link
real .so -> all 101 harnesses live vs local OpenSim -> Qt 6
build proof on a machine with Qt.

PUSH (cycle 139): local commit 989e285, pushed to
Kaleaon/linkpoint-linux main as
a9b442c3706b728aa659a50273a00546a984d8fd (remote tree
51d0af660be7b0690342268a8c3ccbb9fc42b796 == local tree,
verified; remote head read immediately before push was
still e7faee10c2fcc89cb395f45491e35046bdb0989b, tree
46657d970711af2352c2b0a3e2d0700a1c643bfe == local parent
tree — no push race; ref updated, no 422; remote head
re-read after = a9b442c3, parent = e7faee10).

## Mirror cycle 140 — be19cf5b slice 3: inventory favourites + filter tabs (Dec 4, 2026)
- TARGET: be19cf5b slice 3 — inventory favourites + filter tabs
  (Inventory.kt), LANDED on linkpoint-pc remote main be19cf5b
  (local twin c257520 in pc-seed, tree ac5a4e02; 13-file bundle,
  +1169/−40). Read ONLY the Inventory.kt slice from c257520.
  Do NOT fold in: O7-a slice 1 (cycle 138), chat modernisation
  (cycle 139), minimap, adaptive quality, font scaling, O4 panels
  (all queued).
- LANDED: inventory-favourites + filter-tabs C ABI contract in
  include/linkpoint_base.h (LpInventoryFilterTab 8 tabs in the
  PC's declaration order + lp_inventory_filter_tab_label with
  the exact labels incl. "★ Favourites" / "Sound & Anim";
  lp_inventory_item_matches_tab — TEXTURES 0/57, OBJECTS 6/49,
  WEARABLES 5/13, MEDIA 1/20/21, SCRIPTS 10, OTHER = complement
  of the ten; ALL/FAVOURITES always match in the matcher, the
  id test lives in the tree functions; lp_inventory_filter_
  items_by_tab + lp_inventory_visible_folders_for_tab — folders
  survive only on a kept item's path, cycle-safe parent walk;
  favourites v1 file — lp_inventory_favourites_serialize /
  parse / toggle / contains / file_path (XDG
  ~/.config/linkpoint/linkpoint-inventory-favourites.txt) /
  save (atomic via lp_layout_save_atomic) / load (fail-open))
  + tools/inventory_favourites_harness.cpp (V-INV-1..V-INV-10,
  95 checks) + stub extension + CMake target +
  docs/INVENTORY-FAVOURITES-PARAMETERS.md.
- Pinned from pc-seed c257520 (read-only reference): the tab
  enum + labels, the family matcher numbers, the tree filter
  (ALL identity, FAVOURITES id-gated, folders on kept paths),
  the favourites v1 format (header + sorted ids, one per line),
  fail-open parse (comments/blanks/bad-UUID skipped, duplicates
  collapse), toggle, the "★ Favourite" button behaviour
  ("Pick an item to favourite." / "Favourited <name>." /
  "Removed <name> from favourites."), the "★ " item-line prefix
  (Qt rendering rule, contains() is the contract half), text
  filter applied before the tab filter. Translated to Linux
  parameters: flat-array model (no tree node type — filter
  splits into kept-item-ids + visible-folder-ids), XDG config
  path (the PC writes next to the install; the Linux shell
  never writes into its install tree), resizable Qt desktop
  window, keyboard-first Tab/Enter/Esc.
- Deliberately NOT declared: no completion-popup / Qt widget
  symbol, no send/chat verb, no inventory fetch/mutation verb
  (the U-60/PR15 surface owns fetch + mutation), no
  star-rendering symbol, no grid-state symbol (favourites are
  bridge-local by design), no asset-type rename for 49/57
  (values pinned numerically; llassettype.h check owed).
- One harness-side correction owned in-cycle (my own
  expectation, not a stub bug): lexicographic sort puts
  ...0004 (script) before ...0006 (anim) — the first run
  failed V-INV-6 on my wrong expected order (tex, anim,
  script); the stub sorted correctly (tex, script, anim).
- Verified: inventory_favourites harness compiles clean
  (g++ -std=c++17 -Wall -Wextra, zero warnings) + runs, 95/95
  [ok]; full suite TOTAL 9146 [ok] across 102 harnesses (9051
  cycle-139 baseline + 95 new — exact, no drift), 0 [FAIL]
  lines, zero compile warnings, all exits 0 (per-harness
  summary diff vs scratch-c139-linux/run_all.log shows ONLY
  the added inventory_favourites_harness line). Run log at
  goal hidden_files/scratch-c140-linux/run_all.log. Local
  OpenSim answers on 127.0.0.1:9000 (HTTP 404 = grid
  listening; grid was UP at cycle start and close, no restore
  needed); nothing downloaded, /tmp harness binaries removed
  (suite binaries built into the scratch dir on the home disk,
  removed after the run — the cycle-139 /tmp wipe lesson).
  Disk 65 GB free at cycle close — ABOVE the 55 GB floor.
- PENDING (honest, not faked): Qt 6 build (no Qt 6 on VM);
  base .so link (no C ABI export yet); live inventory legs
  L-INV-1–L-INV-4 wait on the .so + Qt 6 + a live session;
  the other be19cf5b bundle slices (minimap, adaptive quality,
  font scaling, O4 panels) and the O7-a slice-2 frame wiring
  are queued.
- Catch-up for next cycle: base C ABI export landing -> link
  real .so -> all 102 harnesses live vs local OpenSim -> Qt 6
  build proof on a machine with Qt.

PUSH (cycle 140): local commit 28ba94a, pushed to
Kaleaon/linkpoint-linux main as
07d610e8cc7ea6bafc5302ebc5ce1fab3f631cfd (remote tree
f779dbbfcb6ee44b5f691ceea942b5bfb93a95f4 == local tree,
verified; remote head read immediately before push was
still 7a81b2df562d66198fdef2778e5f687e964b032d, tree
ebeb5b964983c5f366ada752d6e718d76891eaaf == local parent
tree — no push race; ref updated, no 422; remote head
re-read after = 07d610e8, parent = 7a81b2df).

## Mirror cycle 141 — be19cf5b slice 4: minimap range rings + camera wedge (Dec 4, 2026)
- TARGET: be19cf5b slice 4 — minimap range rings + camera wedge
  (Minimap.kt), LANDED on linkpoint-pc remote main be19cf5b
  (local twin c257520 in pc-seed, tree ac5a4e02; 13-file bundle,
  +1169/−40). Read ONLY the Minimap.kt slice (+83 lines) plus
  its SelfTest vectors from that twin. Do NOT fold in: O7-a
  slice 1 (cycle 138), chat modernisation (cycle 139),
  inventory favourites (cycle 140), adaptive quality (slice 5),
  font scaling (slice 6), O4 panels (slice 7).
- LANDED: minimap range-rings + camera-wedge C ABI contract in
  include/linkpoint_base.h (LpMinimapRangeRing + the pinned
  table Whisper 10 m / Chat 20 m / Shout 96 m;
  LP_MINIMAP_WEDGE_HALF_ANGLE_DEG 30.0 /
  LP_MINIMAP_WEDGE_RADIUS_FRACTION 0.55; lp_minimap_range_ring /
  lp_minimap_ring_radius_px (range * canvas/span) /
  lp_minimap_visible_rings (radius <= canvas/2, count + fill) /
  lp_minimap_camera_bearing_degrees (-yaw, [0,360)) /
  lp_minimap_bearing_point (centre + r*sin, centre - r*cos) /
  lp_minimap_camera_wedge (centre + two edge points at
  +/-half-angle); +0 counted names — all pure helpers, nothing
  for the C-ABI claim to freeze) + tools/minimap_rings_harness.cpp
  (V-MM-R1..R7, 55 checks) + stub extension + CMake target +
  docs/MINIMAP-RINGS-PARAMETERS.md.
- Pinned from pc-seed c257520 (read-only reference): the ring
  table + labels, the radius formula + 46.875 px golden (20 m /
  128 m / 300 px), the visible-rings filter (CLOSE shows
  Whisper+Chat, FAR shows all three), the bearing rule (-yaw,
  0 = north, -90 deg yaw = east), the wedge shape (centre +
  two edge points, east edge right of centre), the draw values
  (rings white alpha 110, labels at centre+3 / centre-r+11;
  wedge yellow alpha 70, radius centre*0.55), the RINGS toggle
  default ON. Translated to Linux parameters: double-precision
  helpers (PC is Double throughout), XDG config (no new key —
  the toggle is per-session UI state), resizable Qt desktop
  window, keyboard-first Tab/Enter/Esc.
- D-U79-5 UPDATE (recorded in the header + the parameters
  doc): U-79 said "no FOV wedge in M2". Slice 4 supersedes
  that for the CAMERA wedge only — the wedge comes from the
  orbit camera's yaw (a real 3D-view source), never from a
  guessed heading. ROTATE stays M3-gated (no heading symbol);
  the self marker stays a plain dot. On Linux the yaw provider
  is NULL until the Filament 3D view exists, so no wedge is
  drawn — never invented.
- K-MM-R1 (OPEN, coordinator-owned — landed as-shipped at 96,
  never silently changed to 100): the shout ring is 96.0 m on
  PC, but the SL wiki documents shout as 100 m and 96 appears
  nowhere else in the PC tree (no corroborating constant).
  Firestorm-source confirmation is owed; the mirror
  coordinator will confirm and fix all five platforms together
  if 100 is right. Recorded in the header, the harness and
  docs/MINIMAP-RINGS-PARAMETERS.md §6.
- One harness-side correction owned in-cycle (my own
  expectation, not a stub bug): the first run failed V-MM-R4f
  (bearing of yaw 2PI) — a float yaw of exactly 2PI is not
  exactly 2PI, so the bearing lands at 359.99999... deg rather
  than 0. That is north within tolerance (PC's Double math has
  the same residue; PC simply never tests 2PI). The check now
  accepts 0 or 360 within 0.01 deg, and the residue is
  documented as K-MM-R2 in the parameters doc. The stub
  faithfully implements -yaw mod 360 and was NOT changed.
- Deliberately NOT declared: no RINGS-toggle symbol (shell-side
  UI state), no camera-yaw-provider symbol (the wedge takes yaw
  as an input), no heading/rotate symbol (M3-gated), no
  Filament/renderer symbol, no minimap object blocks, no beacon,
  no new event kind (refresh rides LP_EVENT_NEARBY + LP_EVENT_REGION
  + the 1 s poll, as U-79 already specifies).
- Verified: minimap_rings harness compiles clean
  (g++ -std=c++17 -Wall -Wextra, zero warnings) + runs, 55/55
  [ok]; full suite TOTAL 9201 [ok] across 103 harnesses (9146
  cycle-140 baseline + 55 new — exact, no drift; keyed join of
  the per-harness counts shows zero drift, the only new line
  is minimap_rings_harness), 0 [FAIL] lines, zero compile
  warnings, all exits 0. Run log at goal
  hidden_files/scratch-c141-linux/run_all.log. Local OpenSim
  answers on 127.0.0.1:9000 (HTTP 404 = grid listening; grid
  was UP at cycle start and close, no restore needed); nothing
  downloaded, suite binaries built into the scratch dir on the
  home disk. Disk 64 GB free at cycle close — ABOVE the 55 GB
  floor.
- PENDING (honest, not faked): Qt 6 build (no Qt 6 on VM);
  base .so link (no C ABI export yet); live minimap legs
  L-MM-R1–L-MM-R4 wait on the .so + Qt 6 + a live session;
  the other be19cf5b bundle slices (adaptive quality, font
  scaling, O4 panels) and the O7-a slice-2 frame wiring are
  queued; K-MM-R1 (96 vs 100 m shout) awaits the coordinator.
- Catch-up for next cycle: base C ABI export landing -> link
  real .so -> all 103 harnesses live vs local OpenSim -> Qt 6
  build proof on a machine with Qt.

PUSH (cycle 141): local commit ca6793e, pushed to
Kaleaon/linkpoint-linux main as
b83a7784b87082011724d1ab79773d5b0cc5c245 (remote tree
8923f1b85dce3f65e2f438eb0af4e9d0a7c1c9da == local tree,
verified; remote head read immediately before push was
still 938411c229cfdf12f36714cc20875b61b860f662, tree
9a74c563be9dacb996423e452e4212822cbac29e == local parent
tree — no push race; ref updated, no 422; remote head
re-read after = b83a7784, parent = 938411c2).

## Mirror cycle 142 — be19cf5b slice 5: adaptive quality (DeltaFPS) (Dec 4, 2026)
- TARGET: be19cf5b slice 5 — adaptive quality (DeltaFPS),
  LANDED on linkpoint-pc remote main be19cf5b (local twin
  c257520 in pc-seed, tree ac5a4e02; 13-file bundle,
  +1169/−40). Read ONLY the PcRenderOptimization.kt slice
  (+85 lines) + the View3DPanel.kt onFpsSample hook (+3) +
  its SelfTest vectors + the AppConfig.kt
  adaptiveQualityEnabled (+4) + the Main.kt arm/apply
  wiring from that twin. Do NOT fold in: O7-a slice 1
  (cycle 138), chat modernisation (cycle 139), inventory
  favourites (cycle 140), minimap rings/wedge (cycle 141),
  font scaling / AccessibilitySettings.kt (queued slice 6),
  O4 panel migrations + PANELS launcher (queued slice 7).
  The Windows leg's authoritative slice spec was not in
  hand for this cycle — the slice is pinned against the PC
  diff itself; if the Windows spec disagrees on any value,
  the diff wins and this record is corrected.
- LANDED: adaptive-quality C ABI contract in
  include/linkpoint_base.h (LpAdaptiveQualityPreset + the
  7-level ladder Low 64/500/0.75 through Ultra 512/2500/4.0,
  RECOMMENDED = Mid level 2; LpAdaptiveQualityController
  opaque + LpAdaptiveQualityDecision {has_target,
  target_level, reason[64]}; constants LOW_FPS 24 /
  HIGH_FPS 55 / LOW_SAMPLES_TO_DROP 6 /
  HIGH_SAMPLES_TO_RESTORE 20 / COOLDOWN_SAMPLES 10 /
  MIN_LEVEL 0 / MAX_LEVEL 6 / RECOMMENDED_LEVEL 2 /
  FPS_SAMPLE_MS 500 / ENABLED_KEY
  "adaptive_quality_enabled" / ENABLED_DEFAULT 0;
  lp_adaptive_quality_preset / _by_key (case-insensitive,
  unknown key falls back to RECOMMENDED) / _create /
  _destroy / _evaluate / _on_user_preset /
  _ceiling_level / _current_level /
  _fps_from_frames (frames * 1000 / max(1, elapsed_ms)))
  + tools/adaptive_quality_harness.cpp (V-AQ-1..V-AQ-13,
  78 checks) + stub extension (controller + pure helpers
  computed for real; K-AQ-1: fps in 64-bit, clamped to
  INT32_MAX, where the PC's 32-bit multiply would wrap)
  + CMake target + docs/ADAPTIVE-QUALITY-PARAMETERS.md.
- Pinned from pc-seed c257520 (read-only reference): the
  controller logic verbatim (fps <= 0 is "no sample" and
  moves no counter; middle band 24..55 clears both
  counters; 6 sustained low drops one level, 20 sustained
  high restores one, 10-sample cooldown, never below 0,
  never above the ceiling; onUserPreset re-pins ceiling +
  current and re-arms); the SelfTest goldens (ceiling 3,
  60 samples at 10 fps: 3 drops, ends at 0; ceiling 4
  from level 2, 80 samples at 60 fps: exactly 2 restores,
  ends at 4; manual preset re-pins; evaluate(0) is null);
  the sampler rule (frames counted since the last stamp,
  every >= 500 ms, ~2/sec); the enable flag (default OFF —
  the preset is never changed silently until opt-in);
  the ceiling source (matched preset level, or RECOMMENDED
  when the snapshot is custom). Translated to Linux
  parameters: Qt 6 Settings GRAPHICS checkbox (label per
  PC Main.kt), XDG config key (no new file), FPS sampler
  UNWIRED until the Filament 3D view exists (never a
  guessed frame rate), quality persistence is the existing
  render-snapshot store (the controller holds no file).
- HAND-TRACED TIMING (do not "fix"): counters keep growing
  DURING the cooldown, so drops land at samples 6/16/26
  (not 6/21/36) and restores at 20/40 (not 20/49). The
  harness pins both. One harness-side correction owned
  in-cycle (my own expectation, not a stub bug): the first
  V-AQ-12c run expected "holding" on the sample right
  after a restore — that sample is still in cooldown; the
  check now drains the 10-sample cooldown first.
- Deliberately NOT declared: no VRAM-counter symbol (the PC
  has none — the ladder IS the texture/VRAM discipline);
  no apply-preset-snapshot verb (the shell applies through
  the existing render-settings path); no
  dynamic-resolution / battery-saver symbol (separate
  features, same AppConfig file, not this slice); no
  per-frame render-scale symbol; no Qt widget symbol; no
  telemetry symbol (the reason string is the status-line /
  log text); no matchingPresetForBridge / ceiling-source
  symbol (shell rule, G-AQ-L3); no sampler symbol beyond
  the pure fps_from_frames rule (G-AQ-L2).
- Verified: adaptive_quality harness compiles clean
  (g++ -std=c++17 -Wall -Wextra, zero warnings) + runs,
  78/78 [ok]; full suite TOTAL 9279 [ok] across 104
  harnesses (9201 cycle-141 baseline + 78 new — exact, no
  drift; keyed join of per-harness counts shows zero drift,
  the only new line is adaptive_quality_harness), 0 [FAIL]
  lines, zero compile warnings, all exits 0. Run log at
  goal hidden_files/scratch-c142-linux/run_all.log. Local
  OpenSim answers on 127.0.0.1:9000 (HTTP 404 = grid
  listening; grid was UP at cycle start and close, no
  restore needed); nothing downloaded, suite binaries built
  into the scratch dir on the home disk. Disk 64 GB free at
  cycle close — ABOVE the 55 GB floor.
- PENDING (honest, not faked): Qt 6 build (no Qt 6 on VM);
  base .so link (no C ABI export yet); live adaptive legs
  L-AQ-1–L-AQ-4 wait on the .so + Qt 6 + a live session;
  the other be19cf5b bundle slices (font scaling, O4
  panels) and the O7-a slice-2 frame wiring are queued;
  the Windows leg's spec cross-check is owed if it lands
  after this push (diff wins on any disagreement).
- Catch-up for next cycle: base C ABI export landing -> link
  real .so -> all 104 harnesses live vs local OpenSim -> Qt 6
  build proof on a machine with Qt.

PUSH (cycle 142): local commit e919636, pushed to
Kaleaon/linkpoint-linux main as
a055a7ee61ea0dfea58a39f3ce4c7e6c735f10de (remote tree
5d5a8e5d7f47d2fb6be9824431289935dd19c44f == local tree,
verified; remote head read immediately before push was
still 06735d7ad5bc77ad7e17148a034da48a62a173cf, tree
874284ae == local parent tree — no push race; ref updated,
no 422; remote head re-read after = a055a7ee, parent =
06735d7a).

## Mirror cycle 143 — WinUI 3 shell bootstrap: Qt Linguist strings catalogue (Dec 4, 2026)
- TARGET: WinUI 3 shell CI-first hello-world (blueprint pass 3),
  LANDED on linkpoint-pc remote main 9c58556e (tree 2e26023d;
  2026-12-04T22:09:25Z; 15 files, +550/−0, all under winui/ +
  .github/workflows/winui-ci.yml). Target files read from GitHub
  via gh.py (tree 2e26023d, then contents reads at ref 9c58556e).
  CORRECTION to the task brief, owned here: the brief said NO
  Strings files are in the file list — WRONG. The tree contains
  winui/Strings/en|fr|ja/Resources.resw (34,449 / 36,745 /
  38,147 bytes) + winui/generate_resw.py (8,852 bytes). The
  commit message's PRI claim is file-backed; what is NOT proven
  is the runtime load (see RED CI below). WinUI
  MainWindow.xaml.cpp loads screen.login via the MRT Core
  ResourceLoader (tries "screen.login" then "screen/login"),
  hardcoded fallback "Login", StatusText naming the winner.
  winui-ci.yml: windows-latest, msbuild restore + build step 5
  "Build LinkpointWinUI (Release, x64)", verify .exe + .pri +
  Microsoft.UI.Xaml.dll, upload artifact.
- LANDED: i18n/generate_ts.py (port of generate_resw.py's
  inventory reader; --check-only round-trips values + key
  sets + count + {name} placeholder sets, G-U63-L2) +
  i18n/linkpoint_{en,fr,ja}.ts (1,822 lines each, 346 keys,
  27 contexts, context = dotted-key prefix, key in
  <comment>) + include/linkpoint_linux/Strings.h (lpTr() =
  QCoreApplication::translate with the prefix as context) +
  src/LoginDialog.cpp wired for login.avatar_name /
  login.password / screen.login (LoginDialog.cpp:62, :66-67,
  :85, :125) + src/main.cpp QTranslator load (:38-41,
  linkpoint_<locale>.qm beside the binary, English fallback,
  interim QLocale::system() resolver) + CMakeLists.txt
  guarded qt_add_translations block + i18n_catalogue_harness
  target + docs/WINUI-BOOTSTRAP-PARAMETERS.md + README status.
  VISIBLE-TEXT CHANGE owned here: the login button read
  "Log in" and now reads the catalogue value "Login" (fr
  "Connexion", ja "ログイン"). Shell-owned literals (no core
  key, stay literal C++): window title, "Grid:", grid display
  names, "First Last", avatar-name tooltip, "Start at:" /
  "Last location" / "Home", "Logging in…" — table in
  WINUI-BOOTSTRAP-PARAMETERS.md §3.
- Base surface: U-63 core inventory read from linkpoint-base
  remote main via gh.py (StringKeys.kt 717 lines,
  StringsTable.kt 752 lines, COUNT == ALL.size == 346 — the
  U-63 doc's 346, not 347; the grep count of 347 included the
  `val ALL: List<StringKey>` declaration line). Local
  base-seed inventory verified byte-identical to remote main
  (diff clean) before generating. Base-seed NOT touched.
  login.* keys: 16 LOGIN_* + SCREEN_LOGIN ("Login" /
  "Connexion" / "ログイン"); no core key exists for "Log in"
  (verb), "Logging in…", "Grid:", "Start at:", "Last
  location", "Home", grid display names, or the tooltip —
  verified by direct grep of StringKeys.kt.
- Verified: generator run + --check-only: 346 keys x 3
  languages, placeholders identical; i18n_catalogue_harness
  compiles clean (g++ -std=c++17 -Wall -Wextra, zero
  warnings) + runs, 48/48 [ok], 0 failures (346 messages
  each, identical key sets + contexts, en source ==
  translation, no empty values, placeholder sets identical,
  three pinned wired values verbatim, dialog really calls
  lpTr with those sources, old literals gone from the wired
  spots, main.cpp really installs the translator). Full suite
  TOTAL 9327 [ok] across 105 harnesses (9279 cycle-142
  baseline + 48 new — exact, no drift; keyed join of
  per-harness counts shows zero drift, the only new line is
  i18n_catalogue_harness), 0 [FAIL] lines, zero compile
  warnings, all exits 0. Run log at goal
  hidden_files/scratch-c143-linux/run_all.log. CMake
  configure clean (exit 0, /tmp build dir removed) — syntax
  only; the Qt app target + .ts -> .qm step stay skipped on
  this VM. Local OpenSim answers on 127.0.0.1:9000 (HTTP 404
  = grid listening; grid was UP at cycle start and close, no
  restore needed); nothing downloaded, suite binaries built
  into the scratch dir on the home disk. Disk 63 GB free at
  cycle close — ABOVE the 55 GB floor.
- Bugs owned in-cycle (all mine, none in the catalogue): (1)
  generator sys.argv[1] instead of sys.argv[1:]; (2)
  render_ts used the language's own text for <source> instead
  of the English text (caught by --check-only on
  camera.preset.builtin_locked); (3) harness byKey held
  pointers into a messages vector that was then copied
  (cats[lang] = cat) — first run failed 7 checks on dangling
  pointers (ja "passing" was luck), fixed by rebuilding the
  index after the copy (rebuildIndex).
- RED CI (Windows leg's job, NOT copied): winui-ci run
  47439887394 on 9c58556e completed/FAILURE at job
  145414539039 step 5 "Build LinkpointWinUI (Release, x64)".
  No WinUI build artifact, project file, or msbuild step was
  copied; no green build claimed anywhere it has not run.
- PENDING (honest, not faked): Qt 6 build (no Qt 6 on VM —
  lrelease the three .ts to .qm, run the app, switch locale
  to fr/ja, confirm the dialog renders "Nom d'avatar" /
  "アバター名" and the button "Connexion" / "ログイン");
  base .so link (no C ABI export yet); live login vs the
  local OpenSim waits on the .so; language picker (U-63
  §8.2) specified, not built; WinUI CI diagnosis is the
  Windows leg's job.
- Catch-up for next cycle: base C ABI export landing -> link
  real .so -> all 105 harnesses live vs local OpenSim -> Qt 6
  build proof on a machine with Qt.

PUSH (cycle 143): local commit cf55676, pushed to
Kaleaon/linkpoint-linux main as
5513f79a285e11e6031b8152cb4567e23ea0fb8c (remote tree
24ae36538d7560dea641143d998351a35995eaa0 == local tree,
verified; remote head read immediately before push was
still 5ee784abc09802d0a9245454c192ee4a6e63a396, tree
703332f60f1013969cabd987b379b3059f0ebf0a == local parent
tree — no push race; ref updated, no 422; remote head
re-read after = 5513f79a, parent = 5ee784ab).

## Mirror cycle 144 — be19cf5b slice 6: whole-UI font scaling (PcUiFontScale) (Dec 4, 2026)
- TARGET: be19cf5b slice 6 — whole-UI font scaling
  (PcUiFontScale), LANDED on linkpoint-pc remote main be19cf5b
  (local twin c257520, tree ac5a4e02; 13-file bundle, +1169/−40).
  Read ONLY the AccessibilitySettings.kt slice (PcUiFontScale
  object) + the Main.kt applyTextScaleToChatPanes wiring (+3) +
  its SelfTest.kt runPass2 p2 vector from that twin. Do NOT
  fold in: O7-a slice 1 (cycle 138), chat modernisation (cycle
  139), inventory favourites (cycle 140), minimap rings/wedge
  (cycle 141), adaptive quality (cycle 142), O4 panel
  migrations + PANELS launcher (queued slice 7).
- LANDED: whole-UI font-scaling C ABI contract in
  include/linkpoint_base.h (lp_ui_font_scaled_size — the
  PcUiFontScale.scaledSize mirror, sharing the U-74 factor
  rule; opaque LpUiFontTree + create / destroy / add /
  node_count / node_base_pt / node_current_pt / apply — the
  contract model the Qt walk must satisfy: original-size
  capture on first pass, no compounding, SYSTEM restores
  exactly, 0.01pt threshold; FREEZE DELTA +7 names,
  PROPOSED-ONLY — the claim decides whether the tree model
  is a base export at all, the pure function carries no
  count per D-U74-C8) + tools/font_scale_harness.cpp
  (V-FS-1..V-FS-6, 57 checks) + stub extension + CMake
  target + docs/FONT-SCALING-PARAMETERS.md + README status
  update (106 harnesses / 9384 checks).
- Pinned from pc-seed c257520 (read-only reference): the
  scaledSize goldens (12 LARGE→15, SYSTEM→12, XL→18),
  the applyToTree walk (client property
  "linkpoint.baseFontSize", whole session frame, not just
  the three chat panes), the SelfTest p2 vector (XL→18,
  repeat no-compound, SYSTEM restores 12) — reproduced
  verbatim as V-FS-2. Translated to Linux parameters: QFont
  point-size walk specified-not-built (no Qt 6 on VM),
  original size in a Qt dynamic property, XDG persistence
  riding the existing accessibility-settings file
  (text_scale key — no new file, no new symbol).
- K-FS-1 (OPEN, coordinator-owned — landed as-shipped):
  the PC KDoc says applyToTree "returns the number of
  components whose font was (re)set", but the code counts
  EVERY component that HAS a font, even a no-op re-apply.
  The Linux model follows the CODE (V-FS-6 pins it). If
  the PC code ever changes to count only re-derived
  components, all five platforms change together.
- Deliberately NOT declared: no QFont/Qt widget symbol, no
  Filament/rendering symbol, no font-family symbol, no
  DPI/system-font-scale symbol, no chat-pane-only verb
  (slice 6 supersedes the chat-only reach), no new
  persistence file/path symbol, no custom-percentage symbol
  (O-FS-1, Joe's call).
- One harness-side correction owned in-cycle (my own
  scaffolding, not a stub bug): the first V-FS-4l draft
  carried a placeholder check (`|| 1`, always true) next
  to the real empty-tree check — removed before the first
  run, so no vacuous check ever ran.
- Base-seed untouched (U-67 in flight there; Session 2
  flag blocks base-seed ops). Login screen + start-location
  control + animesh + E-1 + U-59 + E-3 + voice-gate + U-60
  + eviction + camera + camera-floater + light-fade +
  LOD-policy + LOD-UI + retry-teleport + teleport-overlay +
  U-62 + E-3-remainder + U-64 + U-67 + U-68 + adaptive
  quality + i18n catalogue contracts untouched.
- Verified: font_scale harness compiles clean (g++
  -std=c++17 -Wall -Wextra, zero warnings) + runs, 57/57
  [ok]; full suite TOTAL 9384 [ok] across 106 harnesses
  (9327 cycle-143 baseline + 57 new — exact, no drift;
  keyed join of per-harness counts shows zero drift, the
  only new line is font_scale_harness), 0 real failures,
  zero compile warnings, all exits 0. The 24 "FAIL"
  strings in the sweep are all expected enum/phase names
  on [ok] lines or "0 check(s) FAILED" summaries, verified
  by grep: macro 7 (MacroOutcome.FAILED), teleport 4
  (FAILED phase), teleport_ui 9 (FAILED phase + card
  line), diagnostics_popup 1, media_playback 2, pr18 /
  render_settings / tpv 1 each (summary lines). Run log at
  goal hidden_files/scratch-c144-linux/run_all.log. Local
  OpenSim answers on 127.0.0.1:9000 (HTTP 404 = grid
  listening; grid was UP at cycle start and close, no
  restore needed); nothing downloaded, suite binaries built
  into the scratch dir on the home disk, binaries removed
  after the run, log kept. Disk 63 GB free at cycle close —
  ABOVE the 55 GB floor.
- PENDING (honest, not faked): Qt 6 build (no Qt 6 on VM);
  base .so link (no C ABI export yet); live font legs
  L-FS-1–L-FS-3 wait on the .so + Qt 6 + a live session;
  the O4 panel migrations (slice 7) and the O7-a slice-2
  frame wiring are queued; K-FS-1 (count semantics) awaits
  the coordinator.

PUSH (cycle 144): local commit 1a6b2ea, pushed to
Kaleaon/linkpoint-linux main as
b00832a55b6e95975246474b70ad1f0847c56e9a (remote tree
b7d37a6b6e8b3a721e3cf4a11d6228fb22b7561b == local tree,
verified; remote head read fresh immediately before push was
still 535b1f16b57b0eda891afc37152bae60ff891d70, tree
c1e2badd9372b25fe233e10d29c5d8fde9484d61 == local parent
tree — no push race; ref updated, no 422 on the first
attempt; remote head re-read after = b00832a5, parent =
535b1f16).

## Mirror cycle 145 — be19cf5b slice 7 (LAST slice): O4 panel migrations + PANELS launcher (Dec 4, 2026)
- TARGET: be19cf5b slice 7 — O4 panel migrations + PANELS
  launcher, LANDED on linkpoint-pc remote main be19cf5b
  (local twin c257520, tree ac5a4e02; 13-file bundle, +1169/−40).
  Read ONLY the PcDockedWindow.kt slice (migratedPanelIds,
  renderPanelsLauncher, panelLauncherEntries,
  togglePanelFromLauncher) + the PcLayoutModel.kt mute_list
  default hunk + the SelfTest.kt O4 launcher vector and the
  V-O2-3 / V-O2-10 updates from that twin. Do NOT fold in:
  O7-a slice 1 (cycle 138), chat modernisation (cycle 139),
  inventory favourites (cycle 140), minimap rings/wedge
  (cycle 141), adaptive quality (cycle 142), font scaling
  (cycles 143/144) — and NOT the viewport-save keys +
  atomic-save/viewport-load hunks in the same two files
  (O7-a slice-1 material, cycle 138) or pass 3 (a later PC
  commit: cache/diagnostics/offline_grid/grid_console
  FLOATING defaults, asset_upload registry entry).
- LANDED: O4 panels-launcher C ABI contract in
  include/linkpoint_base.h (LP_LAYOUT_PANELS_LAUNCHER_*_DP
  geometry 6/6/110/26; LP_LAYOUT_PANELS_LAUNCHER_O4_COUNT
  14; LP_LAYOUT_DOCKED_MIGRATED_COUNT 10 -> 24 — the single
  migrated set; lp_layout_panels_launcher_count/id (entries
  over an explicit builder set: registry order, bridge
  extras last), lp_layout_panels_launcher_entry_label
  ("Close <title>" / title), lp_layout_panels_launcher_toggle
  (open closes, closed raises); opaque LpGuardedPanelCache
  + create/destroy/build/count — the builder runs exactly
  once per window; LP_DOCKED_HOME_LAUNCHER = 7, the new
  home-chain arm: a closed migrated panel's home is the
  PANELS launcher, checked BEFORE the floating-default arm,
  a raise target not a live location) + the mute_list DEF
  default HIDDEN -> FLOATING in the stub registry (the
  PcLayoutModel.kt:184 fix — HIDDEN made openPanel a no-op)
  + tools/o4_panels_harness.cpp (V-O4-1..V-O4-9, 150 checks)
  + stub extension + CMake target +
  docs/O4-PANELS-LAUNCHER-PARAMETERS.md + README status
  update (107 harnesses / 9536 checks).
- Pinned from pc-seed c257520 (read-only reference): the
  24-id migrated set (O2 10 + O4 pass-2 14); the launcher
  geometry (6, 6, 110, 26, POPUP_LAYER); the entries rule
  (registry order + extras last); the toggle semantics;
  the live titles map IS the tab titles (Main.kt:3385), so
  the Linux labels come from the tab table; the SelfTest p2
  O4 launcher vector — reproduced as V-O4-2 (24 entries,
  the seven PC-pinned ids, asset_upload absent, inventory
  out of the strip, mute_list DEF FLOATING); the PC V-O2-4
  when-chain with its new LAUNCHER arm (checked before the
  floating-default arm — a closed migrated FLOATING-default
  panel maps LAUNCHER, not FLOATING). Translated to Linux
  parameters: QToolButton "PANELS ▾" + QMenu specified-not-
  built (no Qt 6 on VM), keyboard-first Tab/Enter/Esc,
  per-window guarded-builder cache, no new config file.
- Two harness-side corrections owned in-cycle (my own
  scaffolding, not stub bugs): the first o4 draft checked
  the mute_list STATE slot as FLOATING — the O1 canonical
  closed shape keeps it HIDDEN with no prev slot; only the
  DEF default changed (V-O4-6 now pins DEF FLOATING + state
  HIDDEN + openPanel restoring FLOATING); and the first
  draft checked closed floating panels' home as FLOATING —
  the PC chain puts the LAUNCHER arm first, so they map
  LAUNCHER (V-O2-4 / V-O4-6 updated, and the stub gained
  the LAUNCHER arm). A real stub bug caught by the
  compiler: the first o4_launcher_id_at draft returned
  `def.id` — LpPanelDef.id is a char[32] value array, so
  that was a dangling pointer to a local; rewritten to
  copy into a caller buffer (and to return
  LP_INVALID_ARGUMENT on a short buffer).
- The O2 harness's stale vectors updated to the slice-7
  truth: V-O2-3 (Groups a launcher panel, asset_upload
  the only strip id at index 0), V-O2-4 (LAUNCHER homes,
  live NOWHERE), V-O2-6 (closed friends' home is
  LAUNCHER), V-O2-10 (inventory a launcher panel, not a
  strip slot). Docs updated to match: O2 §4 + home-chain
  list + vector table + traps, O1 mute_list row + note,
  O7A §5 (the mute_list change it deferred is now landed).
- Deliberately NOT declared: no Qt widget / QToolButton /
  QMenu symbol, no Swing/JButton/JPopupMenu symbol, no
  O7-a slice-1 symbol, no pass-3 symbol (cache /
  diagnostics / offline_grid / grid_console FLOATING
  defaults, asset_upload registry entry), no per-panel
  builder symbol (builders are shell-side; the launcher
  takes the builder set as an explicit argument),
  no Filament/renderer symbol, no live-session symbol.
- Base-seed untouched (U-67 in flight there; Session 2
  flag blocks base-seed ops). Login screen + start-location
  control + animesh + E-1 + U-59 + E-3 + voice-gate + U-60
  + eviction + camera + camera-floater + light-fade +
  LOD-policy + LOD-UI + retry-teleport + teleport-overlay +
  U-62 + E-3-remainder + U-64 + U-67 + U-68 + adaptive
  quality + i18n catalogue + font scaling contracts
  untouched.
- Verified: o4_panels harness compiles clean (g++
  -std=c++17 -Wall -Wextra, zero warnings) + runs, 150/150
  [ok]; o2_docked harness re-run after the stub change,
  195/195 [ok] (193 cycle-144 baseline + 2: the extra
  LAUNCHER checks in V-O2-4); full suite TOTAL 9536 [ok]
  across 107 harnesses (9384 cycle-144 baseline + 2 o2
  drift + 150 new — exact, no other drift; keyed join of
  per-harness counts shows zero drift, the only new line
  is o4_panels_harness), 0 "[FAIL]" lines anywhere, zero
  compile warnings, all exits 0. Sweep-method note: the
  i18n_catalogue harness is CWD-sensitive (it reads
  i18n/*.ts relative to the working directory) — the first
  sweep run from the scratch dir failed its 3 reads (0
  checks); re-run from the repo root it passes 48/48, and
  the run log line is corrected to that. Run log at goal
  hidden_files/scratch-c145-linux/run_all.log. Local
  OpenSim answers on 127.0.0.1:9000 (HTTP 404 = grid
  listening; grid was UP at cycle start and close, no
  restore needed); nothing downloaded, suite binaries
  built into the scratch dir on the home disk, binaries
  removed after the run, log kept. Disk 62 GB free at cycle
  close — ABOVE the 55 GB floor.
- PENDING (honest, not faked): Qt 6 build (no Qt 6 on VM);
  base .so link (no C ABI export yet); live O4 legs
  L-O4-1–L-O4-5 wait on the .so + Qt 6 + a live session;
  the O7-a slice-2 frame wiring is queued; K-FS-1 (count
  semantics) awaits the coordinator.

PUSH (cycle 145): local commit e998c65, pushed to
Kaleaon/linkpoint-linux main as
52b125d65d0a4ee5c8dfca301be3e73f4e826ac2 (remote tree
8fd74681dcfbbdd1b7b34c2d34e6b5d48fcc3a88 == local tree,
verified; remote head read fresh immediately before push was
still d867c01f57c75ded431896f8ed91563b0ad6d61c, tree
da84aef01d9181d3bc1339896097468f808dcc30 == local parent
tree — no push race; ref PATCHed, no 422 on the first
attempt; remote head re-read after = 52b125d6, parent =
d867c01f).

## Mirror cycle 146 — Shout ring 96-vs-100: Firestorm-source confirmation + fix (Dec 4, 2026)
- TARGET: minimap Shout range ring, 96 m as-shipped on all
  five (cycle 141) vs 100 m — Firestorm-source confirmation
  owed since cycle 141, coordinator-owned catch-up item.
  Rule: source says 100 -> change the ring constant to 100
  in the shell; source says 96 -> record the confirmation,
  change nothing; inconclusive -> record honestly, change
  nothing. Never guess the value.
- SOURCE (verified from the source itself, NOT from the
  coordinator's pre-check): Firestorm
  indra/newview/llnetmap.cpp:893 (master, blob
  7aebc317d727bf0fc713501370d3294b2dc2063d) draws the shout
  ring at LFSimFeatureHandler::shoutRange(); that handler
  defaults to 100 (lfsimfeaturehandler.cpp:39,
  mShoutRange(100), blob
  79c93ef5db1bd2c7a6dd9a1aec96e7b7625fea09), overridable
  per-sim only via the "shout-range" OpenSimExtras feature
  (:105, default 100), reset to 100 on region change
  (:263); the commented-out upstream lines just above
  (:890) drew drawRing(100.0, ...). No 96 appears anywhere
  in Firestorm's chat-range path (the only "96" in
  llnetmap.cpp is inside 4096, MAP_SCALE_MAX). The
  coordinator's warned-about code-search pin (three files
  at ref 847bfc54 with no SHOUT/CHAT_ match) was NOT used.
  The official viewer's current develop llnetmap.cpp has
  no chat-ring drawing at all (blob
  c9dd6c97704e789fc5526c6368781f5b6fc576ff), so Firestorm
  is the governing minimap source here. Verdict: 100.
- LANDED: LP_MINIMAP_RING_SHOUT_M 96.0 -> 100.0 in
  include/linkpoint_base.h (K-MM-R1 block rewritten as
  RESOLVED with the citation; lp_minimap_range_ring doc
  now "2 = Shout 100 m"); the stub ring table follows the
  #define (tools/linkpoint_base_stub.cpp:8829, unchanged);
  tools/minimap_rings_harness.cpp vectors updated
  (V-MM-R1c pins 100.0; V-MM-R2c radius(100 m, span 256 m,
  300 px) == 117.1875 px; V-MM-R3i edge case now span
  200 m, radius exactly 150 px == canvas/2; V-MM-R7b/c
  use 100.0); docs/MINIMAP-RINGS-PARAMETERS.md updated
  (table, MEDIUM 234.375 px / FAR 117.1875 px, K-MM-R1
  RESOLVED with the citation, L-MM-R4 resolved); the
  CMakeLists.txt minimap comment and the
  adaptive_quality_harness.cpp K-MM-R1 cross-reference
  updated. No other file changed: the shadow/draw-distance
  96s (LP_RENDER_SHADOW_MAX_CASTER_DISTANCE 96.0f, Low-Mid
  96 m) are unrelated and untouched; the cycle-141
  VERIFICATION record below is history and stands.
- VERIFIED: minimap_rings harness compiles clean
  (g++ -std=c++17 -Wall -Wextra, zero warnings) + runs,
  55/55 [ok]; full suite TOTAL 9536 [ok] across 107
  harnesses (9488 sweep + 48 i18n re-run from the repo
  root — the i18n_catalogue harness is CWD-sensitive, same
  as cycle 145), keyed join vs the cycle-145 run_all.log
  shows ZERO drift, 0 "[FAIL]" lines anywhere, zero
  compile warnings, all exits 0. Run log at goal
  hidden_files/scratch-c146-linux/run_all.log. Local
  OpenSim answers on 127.0.0.1:9000 (HTTP 404 = grid
  listening; grid was UP at cycle start and close, no
  restore needed); nothing downloaded, suite binaries
  built into the scratch dir on the home disk, binaries
  removed after the run, log kept. Disk 62 GB free at cycle
  close — ABOVE the 55 GB floor.
- PENDING (honest, not faked): Qt 6 build (no Qt 6 on VM);
  base .so link (no C ABI export yet); live Shout-ring leg
  (L-MM-R1/L-MM-R4: rings drawn at CLOSE/MEDIUM/FAR with
  the shout ring at 100 m) waits on the .so + Qt 6 + a live
  session — and no live two-avatar 96–100 m Shout-range
  leg is feasible here, so it is recorded as NOT RUN, not
  faked. The other four platforms fix together per the
  coordinator's rule.

PUSH (cycle 146): local commit db4958f, pushed to
Kaleaon/linkpoint-linux main as
4e134f76bfc8c59d4df93db1871a3d79d203e889 (remote tree
5a73bc987590c80e8c4ac02feae1066d93c07bc3 == local tree,
verified; remote head read fresh immediately before push was
still 63da54da0c99031b636637ef45f1fa21b64dcf51, tree
a9d6af7cbbf1d698e02f5101991199da3adcd369 == local parent
tree — no push race; ref PATCHed, no 422 on the first
attempt; remote head re-read after = 4e134f76, parent =
63da54da). Push note: the first api_push_generic.py run
404'd on /git/blobs — GH_REPO_NAME was passed as
"Kaleaon/linkpoint-linux" but the script already prefixes
"Kaleaon/", so the repo path doubled; retried with
GH_REPO_NAME=linkpoint-linux and it landed first try.

## Mirror cycle 151 — Android CI #65 fix: Gestures chip wiring, modifier-first lint, procedural pose factoring (Dec 4, 2026)

Mirror target: Linkpoint-Android remote main
b5d51ec95146a749bc021709e31a1bc83cb2188a (tree 28677c2c, parent
0f7a0472), "fix(ci): restore CI #65 — Gestures chip wiring,
modifier-first lint, procedural pose factoring" (7 files,
+120/-31; Android loop session 425; CI run 66 + Publish 87 in
progress on the new head at session close). Pinned field-for-field
from the commit record fetched via the GitHub API (commit.json
saved in goal hidden_files/scratch-c151-linux/
android-b5d51ec9-commit.json); AvatarRig.kt + AvatarAppearance.kt
+ SceneDiagnostics.kt read at that ref — NOT from the stale local
Android tree.
- LANDED: CI #65 fix C ABI contract in include/linkpoint_base.h
  (LpWorldTool in trunk ActiveWorldTool order, GESTURES == 7,
  LP_WORLD_TOOL_COUNT 8; LP_WORLD_GESTURES_CHIP_TEST_TAG
  "world_gestures_chip"; LP_WORLD_GESTURES_SHEET_MAX_WIDTH_DP 400;
  LP_WORLD_HUD_CHIP_MIN_HEIGHT_DP 48; lp_world_tool_active_get /
  _set / _gestures_sheet_open; LpAvatarMotion in trunk order,
  LP_AVATAR_REST_HEIGHT 1.90f, LP_AVATAR_SOLE_TO_PELVIS 1.09f,
  LpQuat; lp_avatar_procedural_pelvis_offset_z /
  _procedural_rotations_count / _procedural_rotation (by joint
  name — no index accessor, Kotlin HashMap order is unspecified);
  lp_bugreport_sanitize_token (full chain incl. "_+" collapse);
  lp_diagnostics_full_scene_heading ("## Full 3D Scene Inventory
  (All Objects: N)", total count) + lp_diagnostics_face_line_prefix
  ("Face N:")) + tools/ci65_fix_harness.cpp (V-CI65-T1/T2/P1/P2/P3/
  S1/D1/D2, 72 checks) + stub extension + CMake target +
  docs/CI65-FIX-PARAMETERS.md + README status update (108
  harnesses / 9608 checks).
- Pinned from the trunk at b5d51ec9: the Gestures chip (themed HUD
  chip, toggles the active tool, clears selectedPick; the sheet +
  test existed but had NO UI entry point); the procedural factoring
  (rotations height-independent, pelvis offset the ONLY hScale-
  dependent term; the two halves must stay in sync; the
  stepAnimations baseRotations feed at both call sites); the
  joint counts (STAND 9, WALK/RUN 12, SIT/SIT_GROUND 11, FLY 11,
  HOVER/FALL/JUMP 8, CROUCH 11) and the euler XYZ-order +
  normalizeQuat construction (quat goldens computed in float32);
  the sanitize chain (pinned "../../unsafe/../../snap.jpg" ->
  "unsafe_snap.jpg"); the All-Objects heading (total count, not
  the detail-list size) and the "Face 19:" line (the test probe
  was "f19:").
- One harness-side correction owned in-cycle (my own scaffolding,
  not a stub bug): the first ci65 draft pinned the SIT_GROUND
  mKneeLeft golden as (0, 0.7998171, 0, 0.6001955) — a hand
  computation; the float32 euler of (0, 1.85, 0) is (0,
  0.7986208, 0, 0.6018346) (sin/cos of 0.925), and the harness
  now pins the computed value. All other goldens were computed
  the same way before writing and passed first run.
- Deliberately NOT declared: no gestures-engine symbol, no
  modifier-first lint symbol (no Linux analogue), no computePose
  symbol (only its factored halves), no stepAnimations/evaluate
  symbol (the renderer feed), no in-sight heading symbol
  (unchanged), no Qt widget symbol, no login screen /
  start-location / animesh / E-1 / U-59 symbol (untouched), no
  Shout symbol (cycle 146, untouched).
- Base-seed untouched (U-67 in flight there; Session 2 flag
  blocks base-seed ops). Login screen + start-location control +
  all prior contracts untouched.
- Verified: ci65_fix harness compiles clean (g++ -std=c++17
  -Wall -Wextra, zero warnings) + runs, 72/72 [ok]; full suite
  TOTAL 9608 [ok] across 108 harnesses (9536 cycle-146 baseline
  + 72 new — exact, no other drift; keyed join of per-harness
  counts vs scratch-c146-linux/run_all.log shows zero drift, the
  only new line is ci65_fix_harness), 0 "[FAIL]" lines anywhere,
  zero compile warnings, all exits 0. Sweep-method note: the
  sweep grep counts "  [ok]" (two leading spaces), which the
  i18n_catalogue harness does not print — its 48 checks were
  re-run from the repo root (48/48) and added to the sweep total
  (9560 + 48 = 9608), same as cycles 145-146. Run log at goal
  hidden_files/scratch-c151-linux/run_all.log. Local OpenSim
  answers on 127.0.0.1:9000 (HTTP 404 = grid listening; grid was
  UP at cycle start and close, no restore needed); nothing
  downloaded, suite binaries built into the scratch dir on the
  home disk, binaries removed after the run, log kept. Disk 61 GB
  free at cycle close — ABOVE the 55 GB floor.
- PENDING (honest, not faked): Qt 6 build (no Qt 6 on VM);
  base .so link (no C ABI export yet); live CI65 legs L-CI65-1–
  L-CI65-6 (Gestures chip toggle + sheet play, procedural pose
  live read-back, sanitize live export, diagnostics live
  heading/face lines, Qt 6 build proof, suite re-run) wait on
  the .so + Qt 6 + a live session.

PUSH (cycle 151): local commit 7dee4c4, pushed to
Kaleaon/linkpoint-linux main as
a3f5ec81972a4d81a7c973acc994f67ffb4e3968 (remote tree
89745539b30f4b148c5dbfd9e4c1a54addbc6a03 == local tree,
verified; remote head read fresh immediately before push was
still c0b55394427c90bea211bc81590c129b0e295f00, tree
4187c9187f883d829fc1599e04adc7b7c7a8d0b8 == local parent
tree — no push race; ref PATCHed, no 422 on the first
attempt; remote head re-read after = a3f5ec81, parent =
c0b55394; commit readback confirms all 7 files).

## Mirror cycle 152 — Android D219 canonical layout display names + d2b69dcf BugReport format (Dec 4, 2026)

- Target: Android D219, LANDED on Linkpoint-Android remote main
  8a5f81cc4378b427c7f1da1724f3bc825fbd562e (tree 744ae155,
  parent d2b69dcf), + parent d2b69dcf (BugReport markdown test
  alignment) as the secondary item. Pinned from the trunk at
  8a5f81cc via the GitHub API (commit.json + LayoutPacks.kt +
  ThemeAndLayoutTest.kt + BugReportModels.kt +
  SceneDiagnostics.kt read at that ref, saved in goal
  hidden_files/scratch-c152-linux/) — NOT from the stale local
  Android tree.
- D219 (5 files, +23/−7 on the trunk): LayoutPacks.LCARS.name
  "Sweep Console" → "LCARS"; LayoutPacks.RULE_RAIL.name
  "Rule & Rail" → "Art Deco"; keys ("lcars", "rule_rail")
  unchanged; new test pins LCARS/lcars, Art Deco/rule_rail,
  Terminal, Metro.
- Pip-Boy resolution (stated explicitly): "Pip-Boy" appears
  ONLY in the D219 test comment ("Metro, Pip-Boy, Terminal,
  LCARS" — the canonical JSON short forms) and NOWHERE else
  in the trunk (code search 0 hits) or in
  NEW-VERSION-DESIGN.md — no layout pack, no key, no display
  name. It maps to NOTHING in the layout-pack surface; no pack
  is invented for it on Linux. The four pinned names are
  LCARS, Art Deco, Terminal, Metro.
- Landed (5 files, +77/−17): the O5 switcher display strings
  in tools/linkpoint_base_stub.cpp (kO5Packs: "Sweep Console"
  → "LCARS", "Rule & Rail" → "Art Deco"; keys unchanged) +
  the header contract comment in include/linkpoint_base.h +
  tools/o5_layout_harness.cpp (V-O5-1/V-O5-6/V-O5-11 follow
  the new strings; new V-O5-13 pins the six canonical names
  + the two stable keys; V-O5-14 "whole set ran" count 12 →
  13) + docs/O5-LAYOUT-PACK-PARAMETERS.md (switcher items,
  V-O5-1/V-O5-6 status strings, D219 + Pip-Boy + diagnostics
  note) + README status update (108 harnesses / 9609 checks).
  The theme catalogue (kThemeLayouts) already carried "LCARS"
  (key lcars) and "Art Deco" (design-alias key art_deco, the
  bridge rule_rail pack) — untouched; no key changed anywhere.
- Diagnostics finding (secondary d2b69dcf): the shipped
  toMarkdown format was verified from the Android
  BugReportModels.kt SOURCE at 8a5f81cc (not from the brief's
  quote): ONE combined "## 3D Scene & Snapshot Attachments"
  section with "- **3D Scene Scope:** N drawn / M scene
  objects captured", plus a separate "## Full 3D Scene
  Report" wrapper that embeds sceneReportMarkdown verbatim.
  The Linux surface is that embedded inventory markdown
  itself — "## Full 3D Scene Inventory (All Objects: N)"
  (SceneDiagnostics.kt:795) + "Face N:" lines (:827) — a
  DIFFERENT surface from toMarkdown's wrapper, and the Linux
  pins (lp_diagnostics_full_scene_heading,
  lp_diagnostics_face_line_prefix, cycle-151 V-CI65-D1/D2)
  already match the trunk source exactly. Change nothing;
  no toMarkdown wrapper string exists anywhere in the
  Linux tree (grep rc=1). Do NOT fake a live diagnostics leg.
- Base-seed untouched (U-67 in flight there; Session 2 flag
  blocks base-seed ops). Login screen + start-location
  control + all prior contracts untouched.
- Verified: o5_layout harness compiles clean (g++ -std=c++17
  -Wall -Wextra, zero warnings) + runs, 221/221 [ok] (220
  cycle-151 baseline + 1 new D219 vector); full suite TOTAL
  9609 [ok] across 108 harnesses (9608 cycle-151 baseline +
  1 new — exact; keyed join of per-harness counts vs
  scratch-c151-linux/run_all.log shows zero drift, the only
  changed line is o5_layout_harness 220 → 221), 0 "[FAIL]"
  lines anywhere, zero compile warnings, all exits 0.
  Sweep-method notes: (1) the stub was compiled once to
  stub.o and linked per harness (same flags) instead of
  recompiling stub.cpp 108 times — identical code, same
  counts; (2) the first sweep pass used a naive bare-"FAIL"
  grep and reported 27 false positives (the word FAIL inside
  passing check names / summary lines like "0 check(s)
  FAILED") — the corrected count uses "  [FAIL]" (two
  leading spaces, bracketed), which is 0 everywhere (the
  cycle-105 note records the same trap); (3) the i18n
  catalogue harness prints "[ok]" with no leading spaces,
  so its 48 checks are counted with the unspaced pattern and
  the run was from the repo root (48/48), same as cycles
  145–146. Run log at goal
  hidden_files/scratch-c152-linux/run_all.log. Local OpenSim
  was DOWN at sweep time (curl 000) and UP again at close
  (HTTP 404 = grid listening; no restore action taken — the
  suite runs against the stub and does not need the grid);
  nothing downloaded, suite binaries built into the scratch
  dir on the home disk, binaries removed after the run, log
  kept. Disk 60 GB free at cycle close — ABOVE the 55 GB floor.
- PENDING (honest, not faked): Qt 6 build (no Qt 6 on VM);
  base .so link (no C ABI export yet); live D219 legs (the
  LCARS / Art Deco names in the real Qt 6 switcher combos +
  status line) wait on the .so + Qt 6 + a live session.
- Push note: api_push_generic.py does NOT exist in the
  workspace (checked linkpoint-repos-work/push/ +
  cleverferret-cleanup/; the brief's reference is stale), so
  this cycle pushed in explicit steps via gh.py (5 blobs →
  tree → commit → PATCH ref), all verified — same method as
  cycle 123. A fixed-name api_push_linkpoint_linux.py copy
  would be the durable fix, not minted here.

PUSH (cycle 152): local commit 36100c6, pushed to
Kaleaon/linkpoint-linux main as
aec6c8abceb3943c29534abbfb64b228dbf67cfc (remote tree
f3419ab9769a83f4a7ddc206e6c0a9e05070d94e == local tree,
verified; remote head read fresh immediately before push was
still d42a436e4a6200a338087cb032b8214342f81308, tree
a94fa41ab949c583543887ae690976d07731be14 == local parent
tree — no push race; ref PATCHed, no 422 on the first
attempt; remote head re-read after = aec6c8ab, parent =
d42a436e).
## Mirror cycle 157 — design D206 warn-on-surf2 lift + pri escapes (Dec 5, 2026)

- Target: design D206 port (W1), LANDED on Linkpoint-Android
  remote main d8dc1da7ba5d803f1a5c897e03e6e81037e1f941 (parent
  8a5f81cc), Palettes.kt +8/−8, ThemeAndLayoutTest.kt +52/−0.
  Pinned from Palettes.kt at d8dc1da7 via the GitHub API
  (commit.json + the full file read at that ref) — NOT from
  the brief alone, and NOT from the stale local Android tree.
  All 25 values verified verbatim against that file.
- D206 (25 values, keys unchanged): warn/sec2/info lifted
  TOGETHER on 7 palettes so raw warn-on-surf2 reaches >=
  4.55:1 (nouveau 2.36, calm 2.50, forest 3.70, rose 4.27,
  slatec 3.42, slateg 3.93, solarpunk 1.40 -> 4.55-4.58);
  D127 aero/solarpunk pri escapes folded in (pri darkened,
  onpri white; aero pri vs bg 2.11 -> 4.89, solarpunk 2.49
  -> 5.01). Aero pri 0xFF12729F / onpri 0xFFFFFFFF; nouveau
  sec2/info/warn 0xFF8C502F; calm 0xFF506E87; forest
  0xFFA4B99D; rose 0xFFCDB0B0; slatec 0xFF92BCCB; slateg
  0xFFACB7C1; solarpunk pri 0xFF1D7B43 / onpri 0xFFFFFFFF /
  sec2/info/warn 0xFF90630D.
- Landed (11 files): the 25 values in
  tools/linkpoint_base_stub.cpp (kThemePaletteTokens, 8 rows;
  FNV-1a 64 over the 690 values moves 0x64C7E3554BD236A4 ->
  0x66882463A5C819BC — recomputed from the edited table, with
  the old hash reproduced from the pre-edit table as a
  control) + D-L-THEME-9 in include/linkpoint_base.h + new
  tools/d206_palette_harness.cpp (44 checks: all 25 values,
  warn/surf2 >= 4.55 on the 7 lifted palettes, pri/bg >= 4.5
  on aero + solarpunk, the onwarn gap, 6 neighbour pins, the
  palette count) + CMake target + docs/D206-PALETTES-
  PARAMETERS.md + README status update (109 harnesses /
  9653 checks).
- Ripple (owned in-cycle, not drift): the first full sweep
  after the table edit failed preset_groups_harness (2
  [FAIL]: G8 daylight previews + G9 aero summary pin the old
  aero/solarpunk pri) — its 3 goldens now follow D206 (aero
  pri 0xFF12729F, solarpunk pri 0xFF1D7B43), and the "raw
  values stand" doctrine is closed for the pri escapes in 4
  more places: pr7_a11y_harness (its 2 checks now pin aero
  4.89 / solarpunk 5.01 vs bg; count stays 152), the header's
  status-token comment, docs/LAYOUT-THEME-PARAMETERS.md and
  docs/PR7-A11Y-PARAMETERS.md (incl. the "do NOT edit palette
  values" trap, which now names D206 as the sole exception),
  docs/PRESET-GROUPS-PARAMETERS.md T5. The doctrine survives
  for every other token: the builder still adjusts, the table
  is otherwise never edited to fix a ratio.
- onwarn gap (recorded, NOT invented): PaletteDef carries no
  onwarn token, so neither does this contract
  (LP_THEME_TOKEN_COUNT stays 23; no token key is "onwarn";
  lp_theme_palette_token rejects "onwarn"). The d206 harness
  pins all three. If a future design adds onwarn, it lands
  as a 24th token on all five shells together.
- Base-seed untouched (U-67 in flight there; flag-blocked —
  read-only reference only). Login screen + start-location
  control + all prior contracts untouched.
- Verified: d206_palette_harness compiles clean (g++ -std=c++17
  -Wall -Wextra, zero warnings) + runs, 44/44 [ok] (ratios
  computed by the stub: warn/surf2 4.5541 nouveau, 4.5566
  calm, 4.5613 forest, 4.5798 rose, 4.5611 slatec, 4.5698
  slateg, 4.5518 solarpunk; pri/bg 4.8933 aero, 5.0122
  solarpunk — matching the Android commit message to 4
  decimals); layout_theme_harness re-run after the FNV
  update, 553 sweep [ok] (matrix worst text 4.475 >= 4.45,
  worst chrome 2.983 >= 2.95); full suite TOTAL 9653 [ok]
  across 109 harnesses (9609 cycle-152 baseline + 44 new —
  exact; keyed join of per-harness counts vs
  scratch-c152-linux/run_all.log shows zero drift, the only
  added line is d206_palette_harness), 0 "  [FAIL]" lines
  anywhere, zero compile warnings, all exits 0. Sweep-method
  notes: stub compiled once to stub.o and linked per harness
  (same flags); the "  [FAIL]" spaced pattern is the count
  (bare "FAIL" grep gives false positives — cycle-105/152
  trap); i18n_catalogue prints "[ok]" with no leading
  spaces, counted with the unspaced pattern from the repo
  root (48/48), same as cycles 145–146. Run log at goal
  hidden_files/scratch-c157-linux/run_all.log. Local OpenSim
  answers on 127.0.0.1:9000 (HTTP 404 = grid listening; grid
  was UP at cycle start and close, no restore needed);
  nothing downloaded, suite binaries built into the scratch
  dir on the home disk, binaries removed after the run, log
  kept. Disk 59 GB free at cycle close — ABOVE the 55 GB floor.
- PENDING (honest, not faked): Qt 6 build (no Qt 6 on VM);
  base .so link (no C ABI export yet — the stub proves the
  contract only); live D206 legs (the lifted warn text on a
  real surf2 surface, the aero/solarpunk primary buttons in
  the real Qt 6 Appearance picker) wait on the .so + Qt 6 +
  a live session; onwarn is a design decision, not a Linux
  invention.
- Push note: cycle 152's "api_push_generic.py does NOT exist"
  claim was WRONG — it exists at
  ~/workspace/linkpoint-design-work/push/api_push_generic.py
  (the cycle-152 leg checked only linkpoint-repos-work/push/
  + cleverferret-cleanup/). This cycle pushes with it,
  GH_REPO_NAME=linkpoint-linux (bare name — the owner prefix
  doubles Kaleaon/ in the URL and fails).

PUSH (cycle 157): local commit cd9bf25, pushed to
Kaleaon/linkpoint-linux main as
bb9e69dcdeea6b0c369f35627fdf21a1dec3ecbf (remote tree
601a5a72fa30a38fc9283d66b5d788ab7e83d7d0 == local tree,
verified; remote head read fresh immediately before push was
0a2e2834e1635cec443838612da5f0945791a5e0 — the recreated twin
of local 468dfce (same message, parent, and tree
612b6006ca611383b1efbe101cc5da5cfb6a66a7; re-created by the
cycle-152 push path) — tree == local parent tree, no push
race; ref PATCHed, no 422 on the first attempt; remote head
re-read after = bb9e69dc, parent = 0a2e2834; 13 files,
+535/−41). Pushed via api_push_generic.py (it DOES exist at
~/workspace/linkpoint-design-work/push/api_push_generic.py,
GH_REPO_NAME=linkpoint-linux) — first cycle to use it for
this repo.

## Mirror cycle 175 — .anim joint constraints, Phase 1 (Android e62cc9fb)

PUSH: local commit 5a93a25, pushed to Kaleaon/linkpoint-linux main as
13dc16ef3e38f1f01ce64fd89c422b8fec441650 (remote tree
006939fb8d5b529cf1a80a480ffa7a7516495fb1 == local tree, verified;
remote head read fresh immediately before push was still
acfaf113c0ab51882def6c85b235bb283fe5a116, tree f82f9421 == local
parent tree — no push race; ref updated, no 422 on the first
attempt; remote head re-read after = 13dc16ef, parent = acfaf113).
Pushed via api_push_generic.py (GH_REPO_NAME=linkpoint-linux).

Landed: .anim joint-constraints C ABI contract in
include/linkpoint_base.h (LpVec3 — the header's first Vec3 type;
LpAnimConstraint mirroring KeyframeAnim.AnimConstraint incl. the
86-byte wire record layout; LpAnimConstraintApplication;
lp_anim_constraint_weight / clamp_rescale / shortest_arc /
applies / pose_is_nonnull / decode_record as pure helpers +
lp_anim_constraints_solve as the stateful entry point) +
tools/anim_constraints_harness.cpp (V-AC-1..V-AC-8, 47 checks) +
stub extension + CMake target + docs/ANIM-CONSTRAINTS-PARAMETERS.md
+ README status (110 harnesses / 9700 checks).

Pinned from the trunk at e62cc9fb via the GitHub API (commit.json +
AnimConstraints.kt + AnimConstraintsTest.kt + the AnimationPlayer /
AvatarRig / AvatarRenderer diffs vs parent d8dc1da7 + AnimDecoder.kt
constraint record), NOT from the brief alone: the ease-window weight
formula incl. the easeOutStop == 0 viewer quirk (0 at t=0.5, 1 at
t=0), JOINT_LENGTH_K 0.7 / max 20 iterations / 0.0005^2 early exit /
0.95 unreachable slop, chain length NOT inclusive of the source bone
(chain 2 = elbow + shoulder), chain > 3 skipped, GROUND skipped,
end joint keeps pre-solve world orientation, chainLength == 0 moves
the source joint itself in parent space, solve-after-FK + re-run FK,
constraints-only poses non-null, the 86-byte record layout
(1+1+16+12+16+12+12+16), MAX_CONSTRAINTS 64, and the six stateless
first-cut deviations carried verbatim from the trunk KDoc.

Verified: anim_constraints harness compiles clean (g++ -std=c++17
-Wall -Wextra, zero warnings) + runs, 47/47 [ok]; full suite TOTAL
9700 [ok] across 110 harnesses (9653 cycle-157 baseline + 47 new —
exact; keyed join vs scratch-c157-linux/run_all.log shows zero
drift, the only added line is anim_constraints_harness), 0
"  [FAIL]" lines anywhere, zero compile warnings, all exits 0.
Run log at goal
hidden_files/scratch-c175-linux/run_all.log. Local OpenSim answers
on 127.0.0.1:9000 (HTTP 404 = grid listening; grid was UP at cycle
start and close, no restore needed); nothing downloaded, suite
binaries built into the scratch dir on the home disk, binaries
removed after the run, log kept. Disk 59 GB free at cycle close —
ABOVE the 55 GB floor.

## Mirror cycle 176 — diagnostics auto-upload context gate (Android 98b61e9e)

Mirror target: Kaleaon/Linkpoint-Android remote main
98b61e9e133a240715a8881b61c0d8a8f6f0af47 "fix(diagnostics):
never auto-upload bug reports without an Android context"
(parent exactly 76a562ab0df46ced4bb3e2e26dba1c6e054aac75,
authored 2026-12-05T17:10:39Z; CI + Publish SUCCESS, release
v2.0.0.94 published 17:21 UTC). Remote heads at cycle start:
base f251ca87, Android 98b61e9e, pc 21e6984a, Apple 5a813bea,
mac 78f18a34, linux 4bdd12c1.

Landed: diagnostics auto-upload context-gate C ABI contract in
include/linkpoint_base.h (LpDiagnosticsFlushSite, 9 sites in
trunk order — 4 automatic, 5 explicit/user-triggered;
LP_DIAG_FLUSH_COUNT 9, LP_DIAG_FLUSH_AUTOMATIC_COUNT 4;
LP_DIAGNOSTICS_ANDROID_PRODUCTION_ENDPOINT; pure helpers
lp_diagnostics_should_auto_upload + lp_diagnostics_flush_site_is_
automatic, no freeze count per the header's pure-helper
convention) + tools/diagnostics_autoupload_harness.cpp (65
checks) + stub extension (both pure helpers computed for real)
+ CMake target + docs/DIAGNOSTICS-AUTOUPLOAD-PARAMETERS.md +
README status (111 harnesses / 9765 checks).

Pinned from the trunk at 98b61e9e via the GitHub API
(commit.json + AutoBugReporter.kt + CrashCaptureAndLoginPopup-
Test.kt + BugReportModels.kt + Prefs.kt read in full), NOT from
the brief alone: shouldAutoUpload() = context != null &&
autoUploadEnabled && isValidEndpoint(uploadEndpoint) &&
appKey.isNotBlank(); the four automatic sites (init launch
flush :167-168 "launch", historical-exit tail flush :1172-1173,
both persistAndPublish capture flushes :1322-1323 async and
:1331-1332 "capture"); the three explicit flushes untouched
(uploadPendingReportsNow :560, onLoginCompleted :211-214,
onConnectivityRestored :218-221) plus the two settings-driven
flushes never gated by it (setAutoUploadEnabled :188-190
"settings", setUploadEndpoint :204-206 "endpoint_updated");
the three leaking tests setting bugAutoUploadEnabled = false
(test :134, :226, :359); the regression test
noAndroidContextNeverAutoUploads (:432-477 — context-less +
default auto-upload true + loopback endpoint + test key ->
0 requests in 500 ms, explicit flush still sends exactly 1);
isValidEndpoint (:1401-1416 — https host needs '.' or
localhost, http only 127.0.0.1/localhost, no userInfo, no
whitespace); the production endpoint
https://bug-report-endpoint.kalaeon.workers.dev/report
(BugReportModels.kt:260); Prefs defaults (bugAutoUploadEnabled
true, bugAutoCaptureEnabled true, bugAutoSaveDownloadsEnabled
false; endpoint defaults to BuildConfig.BUG_REPORT_ENDPOINT).

Deliberately NOT declared: no live upload path (the base has NO
exported C ABI yet — every call fails honestly LP_NOT_LINKED vs
the stub); no context-setter verb (the runtime context is the
linked .so + the live Qt shell); no new queue verb; no test-only
auto-upload-off symbol (the tests' fix is the settings value
lp_diagnostics_auto_send_set(0)). Recorded divergence, not
papered over: the stub's lp_diagnostics_endpoint_valid (cycle
73) is a PREFIX approximation of the trunk's isValidEndpoint
(no host-dot / no-userinfo / no-whitespace enforcement) —
pinned by a harness check; should_auto_upload takes the
endpoint verdict as an input so the predicate itself stays
exact.

Verified: diagnostics_autoupload harness compiles clean
(g++ -std=c++17 -Wall -Wextra, zero warnings) + runs, 65/65
[ok]; full suite TOTAL 9765 [ok] across 111 harnesses (9700
cycle-175 baseline + 65 new — exact; sorted diff vs
scratch-c175-linux/run_all.log shows zero drift, the only
added line is diagnostics_autoupload_harness), 0 "  [FAIL]"
lines anywhere, zero compile warnings, all exits 0. Run log at
goal hidden_files/scratch-c176-linux/run_all.log. Local OpenSim
answers on 127.0.0.1:9000 (HTTP 404 = grid listening; grid was
UP at cycle start and close, no restore needed); nothing
downloaded, suite binaries built into the scratch dir on the
home disk, binaries removed after the run, log kept. Disk 59 GB
free at cycle close — ABOVE the 55 GB floor.

Pushed via api_push_generic.py (GH_REPO_NAME=linkpoint-linux):
local a51ca56 -> remote 13946f5d4cd936e154e9582b76284b430a6e22a1
(remote tree 4146f9fd == local tree, parent 4bdd12c1, verified;
one retry — the first invocation passed target/parent in the
wrong order and 422'd on a base_tree that does not exist on
the remote, no tree/commit created).

## Mirror cycle 177 (Dec 5, 2026) — 3D RENDERING BACKEND SELECTOR (Android 24c0ee3)

Mirror target: Kaleaon/Linkpoint-Android remote main
24c0ee3d15400dcffae0caa6d9c50744781fa69e "feat: implement 3D
rendering backend selector" (Dec 5, 2026, 10:54 CST; 32 files,
+7869/-783). Pinned from the trunk at that ref via the local
Android tree (git show 24c0ee3), not from the brief alone.

Landed: backend-selector C ABI contract in
include/linkpoint_base.h (LpRenderBackend enum with trunk
keys/labels/summaries verbatim; LpRenderBackendStatus;
lp_render_backend_by_key, _key/_label/_short_label/_summary,
_decode_gles_version, _detected_label, _engine_label,
_supports_gpu_skinning, _show_fallback_banner,
_evaluate_pre_flight, _build_init_failure_status — all pure,
stub-computed for real; session verbs get/set/status/
dismiss/create_engine/reinit_engine failing honestly
LP_NOT_LINKED; shared-culler constants + local-light
budgeter with lp_local_light_score/_is_eligible/_reach_sq/
_select_top, the select computed for real) + tools/
render_backend_harness.cpp (110 checks) + stub extension +
CMake target + docs/RENDER-BACKEND-PARAMETERS.md + README
status (112 harnesses / 9875 checks).

Linux translations pinned, not papered over: the probe input
is the Vulkan API version (detected label "Vulkan M.m" /
"Unknown Vulkan", never the trunk's "OpenGL ES M.m");
pre-flight never gates FILAMENT on the detected version and
unknown (0, 0) proceeds — the trunk's `major in 1..<3 ->
fall back to GLES` rule has no Linux analogue, so FILAMENT
+ GLES 2.0 stays FILAMENT here; the only Linux pre-flight
fallback is OPENGL_ES requested -> FILAMENT active with a
reason naming Linux; an init failure does NOT switch engines
(no second engine — active stays FILAMENT, fallback 0, the
reason records the detail, surfaced as a fatal error, not
as the banner); invariant fallbackOccurred == 1 exactly
when active != requested. The GLES renderer itself (~5000
lines of gles/) is Android/OpenGL-specific and is NOT
copied; no pose-coordinator symbol (its pieces are the
cycle-2 animesh and cycle-175 constraint contracts); no
culler entry point (needs SimObject/SceneStore types);
no tier constants (WorldRenderOptimization, not this
commit); no NativeBufferPool / MaterialCacheKeys symbol.

Verified: render_backend harness compiles clean
(g++ -std=c++17 -Wall -Wextra, zero warnings) + runs, 110/110
[ok] (backend lookups, byKey truth table, GLES decode vectors
0x00030002 -> 3.2 etc., Vulkan detected labels, engine labels
GLES 3.0/2.0, GPU-skinning rule, pre-flight incl. the FILAMENT
+ ES 2.0 Linux divergence, init-failure incl. the 120-char
detail truncation, session verbs LP_NOT_LINKED, light-budgeter
select replay of the trunk test — Filament ids 1..24, GLES
ids 1..8, edge cases excluded, tie-break by id — Linux XDG
settings model + status card/status line formats); full suite
TOTAL 9875 [ok] across 112 harnesses (9765 cycle-176 baseline
+ 110 new — exact; sorted diff vs scratch-c176-linux/run_all.log
shows zero drift, the only added line is
render_backend_harness), 0 "  [FAIL]" lines anywhere, zero
compile warnings, all exits 0. Run log at goal hidden_files/
scratch-c177-linux/run_all.log. Local OpenSim answers on
127.0.0.1:9000 (HTTP 404 = grid listening; grid was UP at
cycle start and close, no restore needed); nothing downloaded,
suite binaries built into the scratch dir on the home disk,
binaries removed after the run, log kept. Disk 59 GB free at
cycle close — ABOVE the 55 GB floor.

Pushed via api_push_generic.py (GH_REPO_NAME=linkpoint-linux):
local d16a50d -> remote 2c7d1dae31319e42f0bfbec259e7e06c11b18c2e
(remote tree 36b16e4c == local tree, parent 1c072415, verified;
remote head re-read after = 2c7d1dae, no 422, first attempt).

## Mirror cycle 178 (Dec 5, 2026) — ANDROID PR #21 AURORA GEOMETRY / RENDERING PARITY (merge 81ff505b, v2.0.0.95)

Mirror target: Kaleaon/Linkpoint-Android remote main merge
81ff505b "Merge pull request #21 from
Kaleaon/kaleaon-aurora-reference-review" (Dec 5, 2026;
parents 98b61e9e + 7b8b9b7e; 9 files, +154/-21) — "Fix
geometry and rendering parity gaps" (Aurora Viewer
comparison). Branch commits e278af37 "Fix geometry and
skinning parity gaps" (Dec 5, 2026 17:53 UTC) + 7b8b9b7e
"Fix PR 21 failing unit checks" (Dec 5, 2026 18:02 UTC);
CI #76 + Publish #95 SUCCESS; release v2.0.0.95 shipped.
Pinned from the trunk at those refs via the GitHub API
(gh.py GET commits, full per-file patches read), NOT from
the brief alone — the local Android tree does not contain
81ff505b. Water-track audit s460-pr21-water-audit.md
(Android goal hidden_files, read-only): NO Water* file
touched; flexi recompute compatible with the water surface
rule (normal-z > 0.5).

Landed: PR #21 C ABI contract in include/linkpoint_base.h
(LpPrimPathParams; pure helpers lp_prim_path_is_circle2 /
_is_circle / _radius_start / _radius_end / _radius_at /
_alternate_offset / _step / _closed_ring / _cap_needed /
_cap_centre_is_origin / _cap_start_index;
lp_flexi_recompute_normals; lp_normal_transform_
determinant_sign / _inverse_transpose; lp_mat4_mul;
lp_skin_unknown_joint_matrix; prim-mesh session verbs
lp_prim_mesh_build / _destroy / _face_count /
lp_prim_volume_mesh_bounds failing honestly LP_NOT_LINKED;
LP_PRIM_PATH_* / LP_FLEXI_NORMAL_DEGENERATE_EPS
constants) + tools/pr21_geometry_harness.cpp (103 checks)
+ stub extension + CMake target + docs/PR21-GEOMETRY-
PARAMETERS.md + README status (113 harnesses / 9978 checks).

Linux translations pinned, not papered over: the four GLES
shaders are NOT copied (Android/OpenGL-specific — Linux is
Filament on Vulkan); the inverse-transpose travels as pure
math and the Filament material applies it. The trunk's
source-grep test has no Linux analogue — the harness proves
the formula where naive mat3 differs (shear keeps (0,1,0),
non-uniform scale gives (1,2,0)/sqrt(5)) and where the
determinant sign matters (mirror -> (-1,0,0)), plus the
rigged double application. The trunk's GLSL normalize(0)
is undefined for a singular matrix; this contract REFUSES
a singular matrix (LP_INVALID_ARGUMENT) instead of
inventing a normal. The trunk's flexi short-array getOrElse
case has no C-ABI analogue (full arrays only) and is not
pinned. A trailing partial index triplet is silently
ignored, exactly as the trunk's while loop. One own catch
in-cycle: lp_prim_mesh_bounds already existed (pure,
triangles version, cycle 87) — the new session verb is
lp_prim_volume_mesh_bounds, and the pre-existing function
was left untouched (verified by grep after the rename).

Verified: pr21_geometry harness compiles clean
(g++ -std=c++17 -Wall -Wextra, zero warnings) + runs, 103/103
[ok] (circle2 alternation z spread 1.0, radiusOffset step x
0.5->0.25, skew bounds +/-0.2, shear (-0.15, 0.5, 0.2),
closedRing all ten conjunct cases, cut-sphere cap rules,
flexi bent-quad goldens (-1,-1,2)/sqrt(6) etc. + degenerate
/ out-of-range / partial-triplet fallbacks, inverse-transpose
vectors incl. the shear-vs-naive proof, RiggedMeshTest
golden 0.7 / -0.1 / pelvis[14]+0.05 at 1e-5, old fallback
0.3 shown different, session verbs LP_NOT_LINKED, Linux
consumption model); full suite TOTAL 9978 [ok] across 113
harnesses (9875 cycle-177 baseline + 103 new — exact; the
c177 log total vs a naive per-file grep differed by 48
because i18n_catalogue_harness prints "[ok]" at column 0 —
reconciled: per-harness diff vs scratch-c177-linux shows
zero drift, the only added line is pr21_geometry_harness),
0 "  [FAIL]" lines anywhere, zero compile warnings, all
exits 0. Run log at goal hidden_files/
scratch-c178-linux/run_all.log (binaries removed after the
run, logs kept; the stub was compiled once to stub.o and
reused — the per-harness logs are identical in form to
prior cycles). Local OpenSim answers on 127.0.0.1:9000
(HTTP 404 = grid listening; grid was UP at cycle start and
close, no restore needed); nothing downloaded. Disk 59 GB
free at cycle close — ABOVE the 55 GB floor.

Pushed via api_push_generic.py (GH_REPO_NAME=linkpoint-linux):
local 17431a6 -> remote 106b8af2b8674671826cdc30ff812977427ad823
(remote tree 321e7326 == local tree, parent 8c0e97d3, verified;
remote head re-read after = 106b8af2, no 422, first attempt).

## Mirror cycle 179 (Dec 5, 2026) — Android PR #22 inventory consistency/mutations

Verified: pr22_inventory harness compiles clean
(g++ -std=c++17 -Wall -Wextra, zero warnings) + runs, 146/146
[ok] (strict UUID parse + canonicalisation, fabricated-id
detection, both type-name tables incl. the deliberate
disagreements, numeric-or-name parsing + overflow, the full
27-row defaultInventoryType table incl. the when-order
subtlety 9 -> 8, asset-id resolution incl. the shadow XOR
round-trip and the zero-linked-id trunk quirk, created-id
validation incl. case-insensitive parent equality, the
sync-create guard, the stale-descendant purge golden
(Projects + Drafts), fetch parent rule, purge-before-remove
packet order, retry rule, the AisClientTest blank-fallback
golden, the session-test landmark chain end to end, session
verbs LP_NOT_LINKED, constants); full suite TOTAL 10124 [ok]
across 114 harnesses (9978 cycle-178 baseline + 146 new —
exact; keyed join vs scratch-c178-linux/run_all.log shows
zero drift, the only added line is pr22_inventory_harness),
0 "  [FAIL]" lines anywhere, zero compile warnings, all
exits 0. Two harness-side corrections owned in-cycle (my own
scaffolding, not stub bugs): the first default_type draft
used a C++ switch range 8..16 that duplicated the earlier
10/11/12/13 arms (Kotlin `when` matches in order; the
corrected arm lists only 8/9/14/15/16) and the first
V-DEFAULT table pinned asset 9 -> -1 where the trunk's
8..16 arm gives 8. Run log at goal hidden_files/
scratch-c179-linux/run_all.log (binaries removed after the
run, logs kept; the stub was compiled once to stub.o and
reused — the per-harness logs are identical in form to
prior cycles). Local OpenSim answers on 127.0.0.1:9000
(HTTP 404 = grid listening; grid was UP at cycle start,
DOWN at sweep close (curl 000), restored once via
opensim-instance/ensure-running.sh — service active, listener
back at 404 after ~50 s boot; the suite runs against the
stub, so the outage changed nothing); nothing downloaded.
Disk 59 GB free at cycle close — ABOVE the 55 GB floor.

Pushed via api_push_generic.py (GH_REPO_NAME=linkpoint-linux):
local 1518f73 -> remote b5a01421331f55aed21998aeb33af5dd7a69ba7a
(remote tree 29cbb4a0 == local tree, parent 21a89c70, verified;
remote head re-read after = b5a01421, no 422, first attempt).

## Mirror cycle 180 (Dec 5, 2026) — Android PR #23 on-device local region simulator

Verified: pr23_local_region harness compiles clean
(g++ -std=c++17 -Wall -Wextra, zero warnings) + runs, 235/235
[ok] (name normalisation incl. the trim-strip-trim-take(31)
order and both fallbacks, private-LAN test incl. the
172.15/172.32 boundaries, URL builders, legacy "mock" ->
"local" migration, invite-code shape incl. the test code
73190428, movement math incl. opposite-direction cancel
and the 1.0/0.35 steps, clamp to [1, 255] with z pinned at
25.0, avatar local-id 15-bit mask, region handle golden
1099511628032000, chat cap 1024, the four starter prims
incl. prim 2 at 25.5, the inventory skeleton folders +
items, session verbs LP_NOT_LINKED, constants); one
harness-side correction owned in-cycle (my own scaffolding,
not a stub bug): the first header draft wrote "*dx/*dy"
inside a comment, which -Wcomment flags — reworded, and
the stub + harness then compiled with zero warnings.
Full suite TOTAL 10359 [ok] across 115 harnesses (10124
cycle-179 baseline + 235 new — exact; keyed join vs
scratch-c179-linux/run_all.log shows zero drift, the only
added line is pr23_local_region_harness), 0 "  [FAIL]"
lines anywhere, zero compile warnings, all exits 0. The
i18n_catalogue_harness reads its .ts files relative to
cwd, so the sweep run from $HOME showed it at rc=1 with
3 [FAIL]; re-run from the repo root it is 48/48, exactly
its cycle-179 count — the corrected line is what the run
log records. Run log at goal hidden_files/
scratch-c180-linux/run_all.log (binaries removed after the
run, logs kept; the stub was compiled once to stub.o and
reused — the per-harness logs are identical in form to
prior cycles). Local OpenSim answers on 127.0.0.1:9000
(HTTP 404 = grid listening; grid was UP at cycle start and
at sweep close, no restore needed); nothing downloaded.
Disk 59 GB free at cycle close — ABOVE the 55 GB floor.

Pushed via api_push_generic.py (GH_REPO_NAME=linkpoint-linux):
local 1eb2eb4 -> remote 143e61973a5ff975bced75a7bc2cdcb16d190835
(remote tree fc6dc39d == local tree, parent 02af941a, verified;
remote head re-read after = 143e6197, no 422, first attempt).

## Mirror cycle 181 (Dec 5, 2026) — Android aurora / god rays (c6c98df0)

Verified: aurora_god_rays harness compiles clean
(g++ -std=c++17 -Wall -Wextra, zero warnings) + runs, 196/196
[ok] (the three trunk tests transcribed — facing low sun,
away from sun, underwater; night moon; high noon normal
vs force preview; bloom + fog vs the glow toggle — plus
exact frame goldens from an independent Python reference
model of the trunk solver, envelope edges incl. the 0.78
cloud-accent base and the aspect/FOV clamps, phase wrap,
the 0.001 intensity cutoff, the 0.005 visibility gate,
the water-fog density rules incl. the viewer
negative-density bug case, the fog-sync hash goldens
45689 dry / 3409 underwater, and NULL/NaN argument
validation). The solver is pure math and the stub
computes it for real; there is no session verb for this
surface. One counting correction owned in-cycle (same
class as cycle 178): the sweep grep counts only
indented "  [ok]" lines, and i18n_catalogue_harness
prints "[ok]" at column 0 — its run_all.log line read
ok=0 while its .out shows 48 checks, 0 failures; the
line was corrected to ok=48 (verified the only harness
printing column-0 [ok], and no column-0 [FAIL] exists
anywhere), so the suite total is 10555 = 10359 + 196.
Full suite TOTAL 10555 [ok] across 116 harnesses (10359
cycle-180 baseline + 196 new — exact; sorted diff vs
scratch-c180-linux/run_all.log shows zero drift, the only
added line is aurora_god_rays_harness), 0 "  [FAIL]"
lines anywhere, zero compile warnings, all exits 0. Run
log at goal hidden_files/scratch-c181-linux/run_all.log
(binaries removed after the run, logs kept; the stub was
compiled once to stub.o and reused). Local OpenSim
answers on 127.0.0.1:9000 (HTTP 404 = grid listening;
grid was UP at cycle start and at sweep close, no
restore needed); nothing downloaded. Disk 58 GB free at
cycle close — ABOVE the 55 GB floor.

Pushed via api_push_generic.py (GH_REPO_NAME=linkpoint-linux):
local 2a87dd6 -> remote ac4a0d3fd6d281beae133cb6ffa2cdb0a4fa2a8a
(remote tree 4432d06b == local tree, parent e70df9ba, verified;
remote head re-read after = ac4a0d3f, no 422, first attempt —
the first invocation passed the repo name instead of the
repo dir and failed before any API call; retried with the
dir and it landed first try).

## Mirror cycle 182 — README / workflow auto-update (Android c48e8edd + 591704cf)

Target: Android README/workflow auto-update — live shields.io badge +
marker-wrapped `Current release` block (`<!-- LATEST-RELEASE:START -->` /
`<!-- LATEST-RELEASE:END -->`) + an `update-readme` job in publish.yml
that rewrites the marker block to the just-published version (needs
[build, release], contents: write, `[skip ci]` commit as
github-actions[bot], 3x retry on fresh main; README-only pushes
paths-ignored, so no loop). Android remote head 591704cf verified via
the API (commit "ci: auto-update README latest-release line after each
publish"); the README marker block and the update-readme job were read
at that commit, not from the brief alone.

Linux honesty rule applied, because this repo has NO GitHub releases:
`GET /repos/Kaleaon/linkpoint-linux/releases` returned `[]` on
2026-12-05 — zero releases, verified from the live API, not assumed.
Nothing in this cycle names a version that does not exist.

Landed (README/workflow ONLY — no C ABI symbols, no new harness; there
is no contract surface here and inventing one would be fake parity):
- README.md: live shields.io badge for Kaleaon/linkpoint-linux (line 5;
  honest with zero releases — shields shows "no releases") + the
  pre-existing honest line `**Current release:** none published yet`
  (carried since cycle 1, accurate not stale) wrapped in the marker
  block (lines 7-9), so the future update-readme job has its anchor.
  Decision recorded in docs/README-RELEASE-LINUX.md: markers added now
  with the honest placeholder inside them rather than deferred, because
  the anchor must exist before the first release workflow runs.
- docs/README-RELEASE-LINUX.md (new): the zero-releases fact, the
  marker decision, and the update-readme job pattern translated to
  this repo (repo name swapped in the three URLs; `needs` names to be
  fitted to the real workflow) as PENDING-UNTIL-FIRST-RELEASE. This
  repo has no `.github/workflows/` at all — no publish workflow was
  invented; a release workflow with no release to publish would be
  fake parity. The pattern must be YAML-parsed when it lands in a
  real workflow file.

Verified: README badge/marker lines grep-pinned (lines 5, 7-9);
zero-releases fact from the live API; existing harness suite untouched
(nothing under tools/ changed, no re-run needed — no compiled code
changed). No Qt 6 build here (no Qt 6 on VM) — Linux proof pending, as
ever. Base-seed untouched (U-67 in flight there; Session 2 flag blocks
base-seed ops). Disk 58 GB free at cycle close — ABOVE the 55 GB floor.

Pushed via api_push_generic.py (GH_REPO_NAME=linkpoint-linux):
local 920d3f8 -> remote 18a4fc44f83e9154953fbcab198a8b9f83eabc99
(remote tree ed640f78 == local tree, parent 8360efdd, verified;
remote head re-read after = 18a4fc44, no 422, first attempt).

## Mirror cycle 183 (Dec 5, 2026) — Android signer-match gate (76a562ab)

Verified: signer_gate harness compiles clean
(g++ -std=c++17 -Wall -Wextra, zero warnings) + runs, 41/41
[ok] (§A every contract call fails honestly vs the stub with
LP_NOT_LINKED for each of the 7 trunk vectors' inputs, plus
argument validation; §B the 7 vectors' EXPECTED outcomes
verified for real against a harness-local SHA-256 oracle —
the two known vectors empty e3b0c442…2b855 and "abc"
ba7816bf…015ad, identical matches, different does not,
order-insensitive multi-signer, subset/superset does not,
empty side never matches, duplicates collapse; §C the gate
rule computed for real by the stub — the verbatim
plain-language failure message and proceed-on-match /
delete-plus-fail otherwise, fail-closed on any other
value). The digest functions fail honestly because the stub
has no SHA-256 (same standing as the cycle-73 diagnostics
fingerprint); the oracle lives only in the harness file and
never in the stub or the header. Full suite TOTAL 10596
[ok] across 117 harnesses (10555 cycle-181 baseline + 41
new — exact; sorted diff vs
scratch-c181-linux/run_all.log shows zero drift, the only
added line is signer_gate_harness), 0 "  [FAIL]" lines
anywhere, zero compile warnings, all exits 0. Run log at
goal hidden_files/scratch-c183-linux/run_all.log (binaries
removed after the run, logs kept; the stub was compiled
once to stub.o and reused). No live-socket work this cycle
(harness is non-network); local OpenSim not re-checked (no
socket work, no harness run against it). Nothing
downloaded. Disk 58 GB free at cycle close — ABOVE the
55 GB floor.

Pushed via api_push_generic.py (GH_REPO_NAME=linkpoint-linux):
local 435c451 -> remote 1d4f639675828a3b1d55240fe1b3e0366b4de902
(remote tree fd215d46 == local tree, parent 2564a4d5, verified;
remote head re-read after = 1d4f6396, no 422, second attempt —
the first push invocation was interrupted by a service restart
before any remote object was created (tree 404-checked, head
still 2564a4d5); the retry landed first try).

## Mirror cycle 184 (Dec 5, 2026) — Android Radar parity slash commands (c1c850b5)

Verified: radar_parity harness compiles clean
(g++ -std=c++17 -Wall -Wextra, zero warnings) + runs, 125/125
[ok] (§A the slash parser — the trunk's own WorldChatBarTest
vectors plus hop://, bare-region, `/teleport` alias,
case-insensitivity, `/home <extra>` and bare-`/<n>` traps;
§B the wire constants — SocialTest full ids Low 300/305/
320/321/324/267 → `0xFFFF012C/0131/0140/0141/0144/010B`,
IM dialog 26, chat bytes whisper 0 / say 1 / shout 2,
rights bits 1/2/4 + clamp — and every session verb failing
honestly vs the stub; §C the teleport-history state machine
— 32 cap with oldest-drop, 1 m dedupe, Back/Forward
symmetry, forward cleared on a new departure; §D the
Auto-Pilot step — arrival / fly / fast / yaw rules plus
the 1–10 m follow and 0.8–10 m walk stop clamps; §E the
map/radar mapping — the trunk's
MapRadarLogoAccessibilityTest tile-tap and region-handle
vectors plus canvas round-trip, clamp edges and hit-test
ties; §F the aurora transformNormal — identity, uniform
scale, non-uniform inverse-transpose, +90° Z rotation,
singular-matrix and zero-normal (0, 0, 1) fallbacks; §G
the 1.5 m teleport-to-avatar offset, home lookAt from yaw,
and the landmark name/description defaults). One harness
bug owned in-cycle: the E09 canvas-clamp expectation had
the Y direction backwards (a tap below the canvas clamps
to region y 0, not 256 — north is at the top); fixed in
the test, not the stub. Full suite TOTAL 10721 [ok] across
118 harnesses (10596 cycle-183 baseline + 125 new — exact;
keyed join vs scratch-c183-linux/run_all.log shows zero
drift, the only added line is radar_parity_harness — an
early 48-check "drift" on i18n_catalogue_harness was a
counting artifact of the run loop's `  [ok]` grep: that
harness prints `[ok]` at column 0; recounting both logs
with the `[ok]` pattern gives 10596 / 10721 exactly), 0
"  [FAIL]" lines anywhere, zero compile warnings, all
exits 0. Run log at goal
hidden_files/scratch-c184-linux/run_all.log (binaries
removed after the run, logs kept; the stub was compiled
once to stub.o and reused). The remote compare
591704cf...c1c850b5 was read via gh.py (ahead 1, 16 files,
merge-base = 591704cf). Local OpenSim answers on
127.0.0.1:9000 (HTTP 404 = grid listening; grid was UP at
cycle close, no restore needed). Nothing downloaded. Disk
58 GB free at cycle close — ABOVE the 55 GB floor.

Pushed via api_push_generic.py (GH_REPO_NAME=linkpoint-linux):
local e7fd132 -> remote 5672e38cbc6b31d92b2b3a0ac244a05e7bc9b41d
(remote tree 39cfd15a == local tree, parent 2f17c8f7, verified;
remote head re-read after = 5672e38c, no 422, first attempt).

## Mirror cycle 185 (Dec 5, 2026) — Android adaptive-optimization pipeline remainder (c6c98df0)

Verified: pipeline_harness compiles clean
(g++ -std=c++17 -Wall -Wextra, zero warnings) + runs, 250/250
[ok] (§A frustum plane builder + sphere/AABB tests; §B the
spatial octree — the trunk's SpatialOctreeAndSceneIndexTest
vectors (insert 1..6, frustum query 1,2 in / 3,4,5,6 out,
culled >= 2, move 4 and 5 in, remove 5, no-op upsert, NaN
ignored, radius reach, 40-entry split); §C the adaptive frame
governor — the trunk's stepDown 4 / stepUp 6 sequence (8x28 ms
-> BALANCED, +10x28 ms -> CONSERVE, 16x8 ms -> BALANCED, +20x8 ms
-> FULL, battery saver -> immediate CONSERVE) plus the full tier
table, target-FPS clamp 24..144 and out-of-range-sample
ignoring; §D the priority texture queue — the trunk's drain
order [self, otherAv, far], poll last = near, dedupe-keep and
max-tier poll; §E the render resource pool — the trunk's
1152 B/entry eviction golden (budget 2500, touch A, C evicts
B), gentle/aggressive trim, 332 B triangle face, GLES +96 /
Filament +112 packed overhead, VRAM budgets 256/64/1024 MB ->
tex 128/32/256 MiB, geom 85/32/192 MiB; §F the texture
streamer — dispatch order (self wins first pump), prefetch
pause at 6 active, ready-for-GPU drain in (tier, distSq)
order with tier-4 prefetch last, and the stub boundary
asserted honestly (no fetcher: pumped tracks stay STREAMING,
completion counters stay 0); §G the scene culler — the trunk's
flat-vs-indexed scenario ([10, 12, 20], counts agree) plus the
documented JellyDoll counting asymmetry asserted per path,
water-hidden, and the isolated fast path; §H the texture
helpers — RGB565 goldens, 4x4 -> 3 mip levels / 84 bytes, J2K
targets (including the correction that the trunk asserts only
<= 64 for the 100 m / boost-2 case and the exact value is 32,
floored to the 32 px preload minimum — not 16); §I the
background frame prep worker — 1.5 m freshness, version /
draw / mouselook / self / isolated staleness, invalidate and
shutdown-drop; §J the local-light budgeter through the
EXISTING cycle-178 functions — c6c98df0 only relocates it, so
nothing was re-declared). Two in-cycle fixes owned here: the
header splice initially re-declared LpLocalLightCandidate /
lp_local_light_select_top (already landed in cycle 178) and an
over-broad line deletion wiped 2134 lines — recovered by
restoring the header from git and re-splicing the corrected
section; and 8 first-run harness failures, all harness-side
expectations (left-plane d arithmetic, packed-overhead folding,
culler tier 2 vs 3, isolated bypass, J2K floor) — the stub
matched the trunk in each case. Full suite TOTAL 10971 [ok]
across 119 harnesses (10721 cycle-184 baseline + 250 new —
exact; keyed join vs scratch-c184-linux/run_all.log shows zero
drift, the only added line is pipeline_harness), 0 "[FAIL]"
lines anywhere, zero compile warnings, all exits 0. Run log at
goal hidden_files/scratch-c185-linux/run_all.log (binaries
removed after the run, logs kept; the stub was compiled once to
stub.o and reused). Local OpenSim answers on 127.0.0.1:9000
(HTTP 404 = grid listening; grid was UP at cycle close, no
restore needed). Nothing downloaded. Disk 57 GB free at cycle
close — ABOVE the 55 GB floor.

## Mirror cycle 186 (Dec 5, 2026) — Android PR #24 merge repair delta (d6a4cc1c)

PRELIMINARY STEP — cycle 185 close-out. The brief's "interrupted
cycle-185 work" was in fact complete on arrival: local HEAD 709c0ea
(adaptive-optimization pipeline remainder) was already committed,
its VERIFICATION.md record already written, its full-suite run log
already in goal hidden_files/scratch-c185-linux/run_all.log (TOTAL
10971 [ok] / 119 harnesses), and — verified at cycle-186 start via
the GitHub API — remote main head e4aaf06d already carried the
identical content (parent 92b06a81, tree a11f88cf == local 709c0ea
tree). Nothing was left uncommitted and nothing needed re-pushing;
the interruption was only the STATE.md completion line, which this
cycle records. No cycle-185 file was touched.

DELTA — Android remote commit d6a4cc1c "fix(ci): repair PR #24
merge — restore circuitSentAt + align normal-guard name" (parent
12562dbd; CI #92 SUCCESS, shipped v2.0.0.102, published 2026-12-05
17:18:04 CST), read from the commit object via gh.py
(GH_LIMIT=1000000; saved in scratch-c186-linux/commit-d6a4cc1c.json).
Two files, +9/−8: GlesShaderLibrary.kt renames the shared
transformNormal helper local `nrmLen` to `transformedLength` at all
4 sites (guard `> 1e-5`, fallback (0,0,1) unchanged);
LocalGridServerTest.kt restores `var circuitSentAt =
System.currentTimeMillis()` after the first useCircuitCode send.

(1) Naming drift EXISTED and is LANDED: the Linux stub's
lp_aurora_transform_normal used the local `len` and the header doc
transcribed `len = length(rawNrm)` — the trunk now names it
`transformedLength`. Renamed in both places (header doc +
tools/linkpoint_base_stub.cpp); the 1e-5 guard
(LP_AURORA_TRANSFORM_NORMAL_EPS) and the (0,0,1) fallback were
already aligned and are unchanged. The radar harness pins the
guard boundary with two new checks, F09/F10 — the Linux form of
the trunk's GlesEngineTest :165 "transformedLength > 1e-5" pin:
diag(2e-5,1,1) with n=(0,1,0) gives transformedLength 2e-5 > 1e-5
and normalises to (0,1,0); diag(5e-6,1,1) gives 5e-6 < 1e-5 and
falls back to (0,0,1). The two header notes that recorded the
7c1b7849 delta as QUEUED / NOT ported now record it LANDED, and
docs/RADAR-PARITY-PARAMETERS.md §7 is rewritten as LANDED.
(2) circuitSentAt — VERIFIED-ALREADY, no contract surface: the
restoration is one line in LocalGridServerTest.kt only — test
scaffolding, not protocol. The Linux LocalGrid contract (cycle
180) declares no send-timestamp surface (no circuitSentAt, no
movementSentAt, no per-send timestamp verb) and nothing in it
dropped a declaration; the send ORDER the timestamp measures
(first UseCircuitCode, then CompleteAgentMovement) was already
pinned in RADAR-PARITY §5. Recorded in §7 so the next audit does
not re-raise it as a missing symbol. The PR #21
lp_normal_transform_inverse_transpose is untouched by this delta
(1e-12 guard, determinant-sign factor, refuses singular — a
different symbol with a different rule).

LANDED. Local commit 6804199, pushed to Kaleaon/linkpoint-linux
main as 9dfd462e (remote tree hash 95fdf72f == local tree hash,
verified; remote head read fresh immediately before push was still
e4aaf06d, tree a11f88cf == local parent tree — no push race; ref
PATCHed, no 422 on the first attempt; remote head re-read after =
9dfd462e, parent = e4aaf06d). Files: include/linkpoint_base.h,
tools/linkpoint_base_stub.cpp, tools/radar_parity_harness.cpp,
docs/RADAR-PARITY-PARAMETERS.md, README.md (10971 -> 10973 checks).

Verified: radar_parity harness compiles clean (g++ -std=c++17
-Wall -Wextra, zero warnings) + runs, 127/127 [ok] (125 cycle-184
baseline + F09/F10 new); full suite TOTAL 10973 [ok] across 119
harnesses (10971 cycle-185 baseline + 2 new — exact; sorted diff
vs scratch-c185-linux/run_all.log shows zero drift, the only
changed line is radar_parity_harness), 0 "[FAIL]" lines anywhere,
zero compile warnings, all exits 0. Run log at goal
hidden_files/scratch-c186-linux/run_all.log (binaries removed
after the run, logs kept; the stub was compiled once to stub.o and
reused). Local OpenSim answers on 127.0.0.1:9000 (HTTP 404 = grid
listening; grid was UP at cycle start and at cycle close, no
restore needed). Nothing downloaded. Disk 57 GB free at cycle
close — ABOVE the 55 GB floor.

## Mirror cycle 234 (Dec 6, 2026) — design D220 palette presets (Android 9e8e10e9)

Design D220 (W11, design main 06aa2863) mints the remaining 11
palette JSON presets, landed on Android as remote main 9e8e10e9
"feat(theme): mint the 11 D220 palette presets (41 Ktheme
palettes)" (2026-12-06T23:36:00Z, 17:36 CST; Publish #105 + CI
#95 green; v2.0.0.105 "Linkpoint 2.0.3" live) — commit object
read via gh.py (GH_LIMIT=1000000); the message confirms the
landing decisions (FAMILIES-table families, M3 carve-out,
metro rename, groups 11/9/12/9) and the Python replication of
the full theme-matrix asserts passing 41x8 with the carve-out.
Token values verified verbatim from s469-d220-tokens.json
(re-verified identical at design main by s556); families per
the design FAMILIES table (s500 correction), not the old
computed default.

LANDED. Local commit 1870f5b, pushed to Kaleaon/linkpoint-linux
main as 5823dd47 (remote tree hash 03101c7b == local tree hash,
verified; remote head read fresh immediately before push was
still 344d214e, tree 7a136f30 == local parent tree — no push
race; ref PATCHed, no 422 on the first attempt; remote head
re-read after = 5823dd47, parent = 344d214e). Files:
include/linkpoint_base.h (D-L-THEME-10, counts 30->41 /
270->369, preset-group count constants 7/5/11/7 -> 11/9/12/9,
trunk 240 -> 328 references), tools/linkpoint_base_stub.cpp
(11 palette rows + 11 token rows, metro rename, three family
corrections), tools/d220_palette_harness.cpp (new, 341 checks),
tools/layout_theme_harness.cpp (expected catalogue + constants
+ FNV + M3 carve-out in the matrix), tools/d206_palette_harness.cpp
(count check 30 -> 41 only), tools/preset_groups_harness.cpp
(G2 counts, G7 examples, G8 header counts),
docs/D220-PALETTES-PARAMETERS.md (new),
docs/LAYOUT-THEME-PARAMETERS.md (counts, families, §8 vectors),
docs/PRESET-GROUPS-PARAMETERS.md (counts, T1/T5/T6),
docs/PR7-A11Y-PARAMETERS.md (369 / 18245),
docs/PR12-A11Y-FORM-CONTROLS-PARAMETERS.md (328),
docs/D206-PALETTES-PARAMETERS.md (D220 amendment note),
CMakeLists.txt (d220 target), README.md (119 -> 120 harnesses,
10973 -> 11402 checks).

What landed: the 11 D220 presets as trunk palettes 31..41
(cobalt, gold, lcars_tng, metro_cyan, metro_zune,
stargate_atlantis, stargate_sg1, material_design,
material_design_dark, liquid_glass, liquid_glass_dark),
token values verbatim from design palettes.js mkPal (253
values, FNV-1a 64 over the 943 rows 0x66882463A5C819BC ->
0xBC0721A7588D15D7 — the old hash was reproduced from the
pre-edit table as a control first). Families per the
FAMILIES table: metro_cyan / metro_zune /
material_design_dark / liquid_glass_dark -> TERMINAL_NEON;
lcars_tng / stargate_atlantis / stargate_sg1 ->
CONSOLE_AMBER; cobalt / gold -> METAL_JEWEL;
material_design / liquid_glass -> DAYLIGHT. Groups now
TERMINAL 11 / CONSOLE 9 / METAL 12 / DAYLIGHT 9. The
M3-purple leak check carves out exactly the two deliberate
M3 baselines (decision B, test-only — material_design pri
IS #6750A4 at 6.12:1, material_design_dark pri IS #D0BCFF
at 10.91:1; design values untouched); the check still guards
the other 39 palettes. Existing `metro` renamed "Windows
Phone Metro" (key + tokens unchanged) so the new "Metro
Cyan" is the only entry with that display name. Three
pre-existing family corrections in the same landing (s500):
forest + royalb -> CONSOLE_AMBER, slateg -> METAL_JEWEL.
D243 frost/parchment sec2 values were already in the table
and are untouched.

One real catch found by the full-suite re-run (not by the
three theme harnesses): tools/preset_groups_harness.cpp
failed 2 checks — lp_preset_group_count is driven by the
hardcoded LP_PRESET_GROUP_COUNT_* header constants, not by
the catalogue table, so the per-family G2 checks still
passed on the stale 7/5/11/7 while G2 ALL (which reads
LP_THEME_PALETTE_COUNT) failed, and the G8 small-group
preview check failed because CONSOLE_AMBER now holds 9
palettes, so its preview fills the cap of 6 instead of its
old size of 5. Fixed in the same commit: constants ->
11/9/12/9, G2 counts, G8 header counts (TERMINAL 11,
DAYLIGHT 9, CONSOLE 9 with preview cap 6, METAL 12), G7
examples 11/41, and the PRESET-GROUPS doc counts. The
first suite run caught it; the clean re-run below is the
record of record.

Verified: d220_palette_harness compiles clean (g++ -std=c++17
-Wall -Wextra, zero warnings) + runs, 341/341 [ok] (253 token
values, catalogue shape, M3 seeds, five pri bars 6.1230 /
10.9073 / 5.0777 / 9.8085 / 8.3008, groups 11/9/12/9,
daylight ⟺ light over all 41, Metro rename, slate
corrections, fallbacks); layout_theme_harness 18886/18886
[ok] (369-combination matrix, 18245 pair checks, 0 failures;
worst text 4.475 >= 4.45, worst chrome 2.981 >= 2.95);
d206_palette_harness 44/44 [ok]; preset_groups_harness 0
failures; full suite TOTAL 11402 [ok] across 120 harnesses
(10973 cycle-186 baseline + 341 d220 + 88 layout_theme
catalogue checks — exact; sorted diff vs
scratch-c186-linux/run_all.log shows zero drift, the only
changed lines are d220_palette_harness (new) and
layout_theme_harness), 0 "[FAIL]" lines anywhere, zero
compile warnings, all exits 0. Run log at goal
hidden_files/scratch-c234-linux/run_all.log (binaries removed
after the run, logs kept; the stub was compiled once to stub.o
and reused). Local OpenSim answers on 127.0.0.1:9000 (HTTP 404
= grid listening; grid was UP at cycle start and at cycle
close, no restore needed). Nothing downloaded. Disk 57 GB free
at cycle close — ABOVE the 55 GB floor.

PENDING (honest, not faked): Qt 6 build (no Qt 6 on VM); base
.so link (no C ABI export yet — the stub proves the contract
only; the real .so must reproduce the 253 values); live D220
leg (picker grouping, theme.json round-trip, void-pack
rendering of lcars_tng) waits on the .so + Qt 6. Remaining
palette queue (design main, 10 keys): pipboy, pipboy_amber,
vaporwave, retro_os, cassette, bauhaus, midcentury, vaulttec,
lcars_blue, metro_magenta (likely D221/D222; retro_os +
cassette will break the daylight ⟺ light assertion when they
land and must carve it, per s500).

## Mirror cycle 337 (Dec 8, 2026) — C337 theme data: 10 new palettes + 4 new layout packs (Android a60b1d1c)

Android a60b1d1c "feat(viewer): add new UI layout packs and
movement preferences" (parent cea65f1a; remote Android main
now d7557524, a docs-only README commit for release v2.0.0.106
"Linkpoint 2.0.4", LIVE) — THEME DATA ONLY. The 10 new
palettes + 4 new layout packs, fetched via the GitHub
contents API this cycle (Palettes.kt + LayoutPacks.kt at
a60b1d1c, saved in goal hidden_files/scratch-c337-linux/
alongside the cea65f1a predecessors) and diffed
programmatically: Palettes.kt has ZERO removed lines (old 41
unchanged); LayoutPacks.kt is additions only. D243 values
still absent from the new Palettes.kt (D243 NOT landed —
0 matches in both fetched files).

LANDED. Local commit f842e1c, pushed to Kaleaon/linkpoint-linux
main as 3d25e8fe (remote tree hash 96b13608 == local tree hash,
verified; remote head read fresh immediately before push was
still 8d485638, tree c9f8f20a == local parent tree — no push
race; ref PATCHed, no 422 on the first attempt; remote head
re-read after = 3d25e8fe, parent = 8d485638). Files:
include/linkpoint_base.h (D-L-THEME-11, counts 41->51 /
369->663, NavChrome +4, preset-group count constants
11/9/12/9 -> 16/12/12/11), tools/linkpoint_base_stub.cpp
(10 palette rows + 10 token rows, 4 layout rows),
tools/c337_theme_harness.cpp (new, 400 checks),
tools/layout_theme_harness.cpp (catalogue + constants + FNV
+ matrix 663), tools/d206_palette_harness.cpp (count check
41 -> 51 only), tools/d220_palette_harness.cpp (count 51,
groups, daylight), tools/preset_groups_harness.cpp (G2
counts, G7, G8 header counts), docs/C337-THEME-PARAMETERS.md
(new), docs/LAYOUT-THEME-PARAMETERS.md (counts, families,
§8 vectors), docs/D220-PALETTES-PARAMETERS.md (cycle-337
amendment note), docs/D206-PALETTES-PARAMETERS.md (cycle-337
amendment note), docs/PRESET-GROUPS-PARAMETERS.md (counts,
T1/T5/T6), docs/PR7-A11Y-PARAMETERS.md (663 / 32691),
CMakeLists.txt (c337 target), README.md (120 -> 121
harnesses, 11402 -> 11946 checks).

What landed: the 10 new palettes as trunk palettes 41..50
(pipboy_green, pipboy_amber, pipboy_blue, pipboy_white,
synthwave, cyber_ice, lcars_picard, stargate_destiny,
pipboy_manual, liquid_sky), token values verbatim from the
fetched Palettes.kt (230 values, FNV-1a 64 over the 1173 rows
0xBC0721A7588D15D7 -> 0x63492BFF2B08B4F0 — the old hash was
reproduced from the pre-edit table as a control first).
Light flags: only liquid_sky + pipboy_manual light. Families
per the trunk's full 51-key FAMILIES table: pipboy_green /
pipboy_blue / pipboy_white / synthwave / cyber_ice ->
TERMINAL_NEON; pipboy_amber / lcars_picard /
stargate_destiny -> CONSOLE_AMBER; liquid_sky /
pipboy_manual -> DAYLIGHT; METAL_JEWEL gains nothing.
Groups now TERMINAL 16 / CONSOLE 12 / METAL 12 / DAYLIGHT 11.
The 4 new packs (pipboy 2/3/4dp, 1.5 border, mono, 8dp
spacing, 1.3 tracking, Bold; stargate 4/6/10, 1.25, 10dp,
1.4, Bold; liquid_glass 16/22/28, 1.0, 12dp, 0.15, SemiBold;
m3_expressive 12/20/28, 1.0, 12dp, 0.1, Bold) with
FEATURED_COMBOS pipboy_3000, mojave_amber,
stargate_atlantis, liquid_glass_light, m3_expressive_dark,
lcars_tng — all resolve. Only pipboy has a design entry
(layout-variations.json TABS/SHARP/COMFORTABLE, "Share Tech
Mono"); stargate / liquid_glass / m3_expressive are
TRUNK-MAPPED (documented as such in C337-THEME-PARAMETERS.md,
not design-canonical — the design repo should pin or
correct them).

CORRECTION: the cycle-234 "remaining palette queue" guess
(pipboy, pipboy_amber, vaporwave, retro_os, cassette,
bauhaus, midcentury, vaulttec, lcars_blue, metro_magenta)
was WRONG — only pipboy_amber matches the actual landing
keys; the trunk now ships all 51 keys in its FAMILIES
table; no further palette keys are queued from the trunk
side.

One real catch found by the full-suite run (not by the three
theme harnesses): tools/d206_palette_harness.cpp failed 1
check — it carried a hardcoded "palette count is 41" check
the earlier grep for LP_THEME_PALETTE_COUNT had missed
(a literal 41). Fixed in the same commit: count -> 51 +
D206 doc amendment. The first suite run caught it; the
clean re-run below is the record of record.

Verified: c337_theme_harness compiles clean (g++ -std=c++17
-Wall -Wextra, zero warnings) + runs, 400/400 [ok] (230 token
values, 4 pack geometries, 6 FEATURED_COMBOS resolve, 10 pri
bars, groups 16/12/12/11, daylight ⟺ light over all 51,
old-41-unchanged spot checks, fallbacks);
layout_theme_harness 33476/33476 [ok] (663-combination
matrix, 32691 pair checks, 0 failures; worst text 4.475 >=
4.45, worst chrome 2.981 >= 2.95 — identical floors to cycle
234); d220_palette_harness 341/341 [ok];
d206_palette_harness 44/44 [ok]; preset_groups_harness 0
failures; full suite TOTAL 11946 [ok] across 121 harnesses
(11402 cycle-234 baseline + 400 c337 + 144 layout_theme
catalogue checks — exact; sorted diff vs
scratch-c234-linux/run_all.log shows zero drift, the only
changed lines are c337_theme_harness (new) and
layout_theme_harness), 0 "[FAIL]" lines anywhere, zero
compile warnings, all exits 0. Run log at goal
hidden_files/scratch-c337-linux/run_all.log (binaries removed
after the run, logs kept; the stub was compiled once to stub.o
and reused). Local OpenSim answers on 127.0.0.1:9000 (HTTP 404
= grid listening; grid was UP at cycle start and at cycle
close, no restore needed). Nothing downloaded. Disk 56 GB free
at cycle close — ABOVE the 55 GB floor.

PENDING (honest, not faked): Qt 6 build (no Qt 6 on VM); base
.so link (no C ABI export yet — the stub proves the contract
only; the real .so must reproduce the 230 values); live C337
leg (picker grouping, theme.json round-trip, the four new
packs on a resizable desktop window, pipboy monospace
rendering) waits on the .so + Qt 6. The rest of a60b1d1c
(movement preferences, VirtualTouchJoystick, AO/presence,
ChatLogStore, SavedAccountProfiles, shopping tools,
QuickPrefsDrawer, login changes, WorldScreen rework, core
ViewerSession changes) is queued for cycles 338+.

## Cycle 338 — movement preferences + VirtualTouchJoystick (Dec 8, 2026)

Mirror target: movement preferences + VirtualTouchJoystick from
Android remote commit a60b1d1c "feat(viewer): add new UI layout
packs and movement preferences" (parent cea65f1a; remote Android
main d7557524, v2.0.0.106 "Linkpoint 2.0.4", LIVE). First bounded
piece of the rest of a60b1d1c; cycle 337 already mirrored its
theme data (remote linux 3d25e8fe record). Source pinned from
blobs fetched via the GitHub API this cycle (saved in
scratch-c338-linux/): VirtualTouchJoystick.kt f45ae911 (10,999 B,
266 lines — the scope doc's "267" is off by one),
SavedAccountProfiles.kt 9863ad16 (enums lines 5-28), Prefs.kt
10a46f9e (accessors lines 561-568). The Android parity spec
(mirror-joystick-parity-spec.md) did NOT exist at cycle start.

Landed: D-L-JOYSTICK-1 C ABI contract in
include/linkpoint_base.h (enums DPAD/JOYSTICK default DPAD,
TURN/STRAFE default TURN, LpTouchJoystickState + norms,
lp_joystick_resolve verbatim, fromKey/key helpers,
lp_joystick_action_flags + lp_joystick_feed_axes onto the
existing U-55 game-control channel, lp_movement_get/set_style
and lp_movement_get/set_mode); tools/joystick_harness.cpp (71
checks) + stub extension (pure helpers computed for real,
session verbs LP_NOT_LINKED) + CMake target;
docs/C338-JOYSTICK-PARAMETERS.md (Qt 6 consumption: 136dp
pointer-drag widget, keyboard-first Tab/Enter/Esc, resizable
window, XDG-persisted prefs, dispatch mapping, no new wire
protocol); README.md (122 harnesses / 12017 checks).

Verified: joystick_harness compiles clean (g++ -std=c++17
-Wall -Wextra, zero warnings) + runs, 71/71 [ok] (resolve()
vectors R1-R18 verbatim, fromKey/key round-trips, discrete +
analog dispatch mappings, session verbs fail honestly as
NOT_LINKED); full suite TOTAL 12017 [ok] across 122 harnesses
(11946 cycle-337 baseline + 71 joystick — exact; sorted diff
vs scratch-c337-linux/run_all.log shows zero drift, the only
changed line is the new joystick_harness), 0 "[FAIL]" lines
anywhere, zero compile warnings, all exits 0. Run log at goal
hidden_files/scratch-c338-linux/run_all.log (binaries removed
after the run, logs kept; the stub was compiled once to stub.o
and reused). Local OpenSim answers on 127.0.0.1:9000 (HTTP 404
= grid listening; grid was UP at cycle start and at cycle
close, no restore needed). Nothing downloaded. Disk 55 GB free
at cycle close — AT the 55 GB floor (56 GB at cycle start;
~1 GB consumed during the cycle by other concurrent work —
this cycle's own footprint is ~40 KB of sources).

PENDING (honest, not faked): Qt 6 build (no Qt 6 on VM); base
.so link (no C ABI export yet — the stub proves the contract
only; the real .so must reproduce the resolve() vectors);
live joystick leg (pointer-drag widget on a resizable desktop
window, prefs round-trip in ~/.config/linkpoint/, feed_input
/ feed_keyboard dispatch vs a live session) waits on the .so
+ Qt 6. No D307 claim — whether this closes the
"no touch-joystick" gap is the plan job's pass-9
re-verification, NOT this cycle. D243 NOT landed — untouched.
The rest of a60b1d1c (AO/presence, ChatLogStore,
SavedAccountProfiles, shopping tools, QuickPrefsDrawer, login
changes, WorldScreen rework, core ViewerSession changes) is
queued for cycles 339+.

## Cycle 339 — D261 AO surface as landed on Android (Dec 8, 2026)

Landed: D261 client-side Animation Overrider C ABI contract in
include/linkpoint_base.h (13 slots STAND..TURN_RIGHT in trunk
order, LpD261AoSet / LpD261AoProfile, LpD261AoLocomotion,
LpD261AoUpdate, LpD261AoRuntime, LpD261AoController handle,
10 pure helpers, controller create/destroy/reset/evaluate,
3 counted session verbs lp_d261_ao_get/set_profile +
lp_d261_ao_send); tools/d261_ao_harness.cpp (160 checks) +
stub extension (pure helpers + controller computed for real,
session verbs LP_NOT_LINKED) + CMake target;
docs/C339-AO-PARAMETERS.md (Qt 6 consumption: resizable AO
drawer child window, keyboard-first Tab/Enter/Esc, XDG
per-account ao.conf, toolbar chip "AO · <slot>", master
toggle, inline "Playing now" — NO ViewerNotice equivalent,
NO attachment/ZHAO HUD tint, NO floatPanel/drag/minimise);
README.md (123 harnesses / 12177 checks).

Pinned from the s743 blobs, NOT from the brief alone:
PresenceAndAo.kt 983ef37b (455 lines), PresenceAndAoTest.kt
314f0950 (5 @Tests), WorldAoDrawer.kt 23e1cdb2 (507 lines),
Prefs.kt 10a46f9e (load/saveAoProfile :593-601), ViewerHost.kt
a5451036, ViewerSession.kt f43ea556 (sendAnimations :3611-3612),
WorldScreen.kt 005e1121. The 11 s743 deltas are mirrored as
landed: drawer (not registry panel, 420x430dp TopStart),
13 slots (FALL + TYPING absent — no such enumerators; codec
lines naming them are skipped), named multi-sets with empty
"Default AO" default (no ZHAO defaults), enabled default OFF,
notify NOT done (no ViewerNotice.Info — inline "Playing now"
only), live apply DONE (evaluate() -> minimal AgentAnimation
diffs -> sendAnimations when CONNECTED), attachment link NOT
done, ViewerHost-held + persisted (AoCodec line records),
Back closes the drawer, PresenceAndAoTest as the harness
source, geometry not the design's.

Decisions this chunk: D-D261-L1 — all D261 names carry the
`D261` infix because `LpAoSet` / `lp_ao_*` are the U-52
Firestorm AO names (26 states, inventory folders) and mean
something else; D-D261-L2 — the controller is implemented
FOR REAL by the stub (pure state + time, no session, no I/O,
no send); D-D261-L3 — Linux C-ABI bounds (8 sets, 16
anims/slot, 255-char names; Android has no caps); D-D261-L4 —
a repeated `set|` id replaces in place, single entry
(Kotlin would list it twice); D-D261-L5 — Esc closes the
Linux drawer (landed Back behaviour, not design §3.9);
D-D261-L6 — per-account `~/.config/linkpoint/<account>/ao.conf`
holds the codec text verbatim; D-D261-L7 — shuffle uses a
seeded xorshift64 (same rule as Android's Random, different
stream; the harness pins the rule + determinism).

BASE FOLLOW-UP (specified, not faked): base-seed (read-only,
HEAD c7a163f) has NO `sendAnimations` verb — but it DOES have
the equivalent public batch surface
`ViewerSession.sendOwnAnimations(toggles)` (:2256, ONE batched
AgentAnimation via Messages.agentAnimation, no-op on empty /
null circuit) plus start/stopAnimation single toggles
(:2803/:2810, already lp_start/stop_animation, cycle 7).
The base export must expose the batch send; until it lands,
lp_d261_ao_send returns LP_NOT_LINKED and never sends. There
is NO ClientAoController / AoProfile / AoCodec / AoSlot in
base-seed — the D261 controller is trunk-side on Android and
shell-side here. Whether the export is named `sendAnimations`
or reuses `sendOwnAnimations` is the base-side claim's call
(O-D261-1).

One real catch owned in-cycle: the first full-suite run used
the anchored `"  [ok]"` grep and reported 11879 — 138 short
of the cycle-338 baseline + 160. The Dec 5 AGENTS.md lesson
applies (anchored grep undercounts harnesses printing `[ok]`
at column 0); re-running with the cycle-338 unanchored `[ok]`
method gives 12177 = 12017 + 160 exactly, with a sorted diff
vs scratch-c338-linux/run_all.log showing zero drift (only
the new d261_ao_harness line). Two harness failures on the
first run were harness-expectation errors, not stub bugs:
standIndex persists across the disable gap, so a re-enable
starts stand2 (index 1), not stand1 — the stub faithfully
implements the Kotlin state; expectations fixed and the
persistence is now pinned as a named check.

Verified: d261_ao_harness compiles clean (g++ -std=c++17
-Wall -Wextra, zero warnings) + runs, 160/160 [ok] (13 slot
keys/labels, detectSlot when-chain incl. order traps, default
profile + active-set fallback, AoCodec byte-exact round-trip
+ decode tolerance, ClientAoController test-2 vectors
verbatim, fallback/cycle-clamp/single-stand/shuffle rules,
session verbs fail honestly as NOT_LINKED); full suite TOTAL
12177 [ok] across 123 harnesses (12017 cycle-338 baseline +
160 d261_ao — exact; sorted diff vs
scratch-c338-linux/run_all.log shows zero drift, the only
changed line is the new d261_ao_harness), 0 "[FAIL]" lines
anywhere, zero compile warnings, all exits 0. Run log at goal
hidden_files/scratch-c339-linux/run_all.log (binaries removed
after the run, logs kept; the stub was compiled once to
stub.o and reused). Local OpenSim answers on 127.0.0.1:9000
(HTTP 404 = grid listening; grid was UP at cycle start and
at cycle close, no restore needed). Nothing downloaded. Disk
55 GB free at cycle close — AT the 55 GB floor (55 GB at
cycle start; this cycle's own footprint is ~60 KB of sources).

PENDING (honest, not faked): Qt 6 build (no Qt 6 on VM); base
.so link (no C ABI export yet — the stub proves the contract
only; the real .so must reproduce the evaluate/codec
vectors); live AO legs L1–L5 (ao.conf round-trip, stand cycle
on the 1 s ticker, one batched AgentAnimation per diff with
zero redundant packets, Qt 6 drawer, disconnect reset) wait
on the .so + Qt 6. Presence (Away/Busy auto-reply) and
NotecardEncoder are NOT in this contract (G-D261-5/6, queued
follow-ups). FALL/TYPING slots, ZHAO defaults, and the
attachment link remain open on the Android side. The rest of
a60b1d1c (ChatLogStore, SavedAccountProfiles, shopping tools,
QuickPrefsDrawer, login changes, WorldScreen rework, core
ViewerSession changes) is queued for cycles 340+.

## Cycle 340 — ChatLogStore (chat-log filter + plain-text export) (Dec 8, 2026)

Landed: ChatLogStore C ABI contract in include/linkpoint_base.h
(LpChatLogRecord, LpChatLogChannel, CHANNEL_ALL "all" /
CHANNEL_LOCAL "local", retention constants 4 MiB / 8,000 lines,
7 pure helpers + 3 counted session verbs lp_chatlog_append /
lp_chatlog_load_all / lp_chatlog_clear); tools/chatlog_harness.cpp
(129 checks) + stub extension (pure companions computed FOR
REAL, session/file verbs LP_NOT_LINKED) + CMake target;
docs/C340-CHATLOG-PARAMETERS.md (Qt 6 consumption: transcript
window with channel picker + search, XDG per-account
~/.config/linkpoint/chat_logs/<account>/transcript.log, export
via Save dialog — NO ViewerNotice equivalent, NO share/SAF
path, NO per-message delete/edit); README.md (124 harnesses /
12306 checks).

Pinned from the Android blob, NOT from the brief alone:
ChatLogStore.kt 5e2ffc127fba47783de2d6144c3b14450d3e5b0a
(6,392 B / 168 lines), fetched fresh via the GitHub API from
the a60b1d1c tree ac97d8af and SHA-verified this cycle. The
model is mirrored as landed: append skips blank (post-trim)
messages, stores the trimmed message, UTF-8-appends one line
+ "\n", then trims the file to the last 8,000 lines when it
exceeds 4 MiB; loadAll loads a missing file (or any read
error) as empty; clear deletes the file when present;
sanitizeKey is trim + lowercase + [^a-z0-9._-] -> "_" with
blank -> "default" (the SAME function the D261 AO profile
store uses for "ao_profile_<safe>"); encode is the
tab-delimited 6-field line (esc: \ -> \\, TAB -> \t, LF ->
\n, CR stripped; encode does NOT trim); decode drops blank
lines, <6 fields, and bad timestamps, takes the message =
field 6 when there are extras, and treats outgoing as
(field 5 == "1"); channels() lists ("all","All") first then
distinct non-blank keys in first-seen order with the label
falling back to the key; filter() trims + case-folds the
query and substring-matches message / sender / channelLabel
with an exact channel-key match ("all" passes all);
formatPlainTextExport() writes the "# Linkpoint Chat Log —
<account> (<channel>)" header + "[yyyy-MM-dd HH:mm:ss]
[<channel>] <You|sender>: <msg>" lines in local time, blank
sender -> "Unknown", message written RAW.

Decisions this chunk: D-C340-1 — the C filter folds ASCII
case only (a non-ASCII query matches exact-case in C where
Kotlin would fold É -> é), and sanitizeKey treats each
non-ASCII code point as ONE "_" (a multi-byte UTF-8 sequence
is one char to the Kotlin regex), with the residual exotic
exception of characters whose full Unicode lowercase yields
an ASCII letter (U+212A KELVIN SIGN -> "k"); no avatar-name
character in practice is affected. The fixed struct buffers
ARE the ABI bound (message 4096, keys 64, labels/names 128);
a decoded line whose field exceeds its buffer truncates to
fit (the D261 take(40) convention) and the record is still
returned. The chat-log file is NOT the U-54 archive
(server-side history via caps, chat_service_<resident>.csv)
— different surfaces, different files, never merged.

One real catch owned in-cycle: the first harness run failed
1/127 — "Jürgen" sanitized to "j__rgen" in the byte-wise C
loop but "j_rgen" in Kotlin (ü is one char, two UTF-8
bytes). The stub is now UTF-8 code-point aware (one "_" per
character, one "_" per stray byte on invalid sequences) and
the harness pins the 2-byte, 3-byte (€), and 4-byte (emoji)
cases; the failure was a stub bug, not a harness error.
Two checks were added with the fix (127 -> 129).

Verified: chatlog_harness compiles clean (g++ -std=c++17
-Wall -Wextra, zero warnings) + runs, 129/129 [ok]
(sanitize 22, encode 11, decode round-trip 8, decode drops
9, decode tolerance 16, over-long truncation 2, channels
21, filter 16, export 11, session verbs 13); full suite TOTAL
12306 [ok] across 124 harnesses (12177 cycle-339 baseline +
129 chatlog — exact; sorted diff vs
scratch-c338-linux/run_all.log shows zero drift, the only
changed lines are the TOTAL line and the new
chatlog_harness line), 0 "[FAIL]" lines anywhere, zero
compile warnings, all exits 0. Run log at goal
hidden_files/scratch-c340-linux/run_all.log (binaries removed
after the run, logs kept; the stub was compiled once to
stub.o and reused). Local OpenSim answers on 127.0.0.1:9000
(HTTP 404 = grid listening; grid was UP at cycle start and
at cycle close, no restore needed). Nothing downloaded. Disk
55 GB free at cycle close — AT the 55 GB floor (55 GB at
cycle start; this cycle's own footprint is ~70 KB of sources).

PENDING (honest, not faked): Qt 6 build (no Qt 6 on VM); base
.so link (no C ABI export yet — the stub proves the contract
only; the real .so must reproduce the encode/decode/filter/
export vectors); live chat-log legs (append-then-load
round-trip, 4 MiB trim at 8,000 lines, export of a filtered
live log, clear) wait on the .so + Qt 6. Presence (Away/Busy
auto-reply) and NotecardEncoder are NOT in this contract
(queued follow-ups). The rest of a60b1d1c (SavedAccountProfiles,
shopping tools, QuickPrefsDrawer, login changes, WorldScreen
rework, core ViewerSession changes) is queued for cycles 341+.

## Mirror cycle 341 — SavedAccountProfiles (saved accounts on login)
Dec 8, 2026, 23:5x CST. Android a60b1d1c "feat(viewer): add new UI
layout packs and movement preferences" (v2.0.0.106, remote Android
main d7557524). Sources fetched fresh via the GitHub API from the
a60b1d1c tree ac97d8af and SHA-verified: SavedAccountProfiles.kt blob
9863ad16 (3,381 B / 96 lines), LoginScreen.kt blob 1c75ea8f (56,521 B),
Prefs.kt blob 10a46f9e (store verbs :603-622), ViewerHost.kt blob
a5451036 (host flow :253, :658-668, :1738-1785). The Android parity
spec (mirror-savedaccounts-parity-spec.md) does NOT exist — pinned
from the blobs directly. Movement enums in the same file were already
mirrored in cycle 338 and are NOT redone here.

Landed: C341 saved-accounts C ABI contract in
include/linkpoint_base.h (+323 lines: LpSavedAccountProfile mirroring
the Android model field-for-field, LP_SAVEDACCOUNT_MAX_PROFILES 16,
5 pure helpers, 3 counted file verbs lp_savedaccount_load / upsert /
remove); tools/savedaccounts_harness.cpp (120 checks) + stub
extension (pure companions computed FOR REAL — identity, codec
encode/decode, is_selected, is_custom_start; file verbs fail honestly
as LP_NOT_LINKED); docs/C341-SAVEDACCOUNTS-PARAMETERS.md (Qt 6
consumption: SavedAccountsRow above the grid selector, XDG
~/.config/linkpoint/saved_accounts, add/remove/select/remember
behaviour, keyboard-first, V1–V9 vectors); CMakeLists.txt
(savedaccounts_harness target); README.md (125 harnesses / 12426
checks).

Pinned from the blobs, NOT from the brief alone: codec esc/unesc
rules incl. "\n" removal and the trailing-lone-backslash edge; decode
drops (<5 fields, blank gridKey/name), tolerance (extras ignored,
parts[4] NOT trimmed, "+42" -> 42, overflow -> 0, blank label ->
gridKey, blank start -> "last"), dedupe FIRST wins then stable sort
desc by lastLoginMs; upsert cap 16 with oldest falling off; login
success + remember + non-blank name is the only upsert gate; chip
label resolves live via Grid.byKey (the stored gridLabel is written
and never read in a60b1d1c); chip-selected rule trims the form name
only, never the gridKey; no remove affordance on the login screen
itself; switch logs out first and auto-logs in only with a saved
password + accepted ToS.

Linux decisions (named in the header): D-C341-1 ASCII-only fold (same
class as D-C340-1); D-C341-2 password NEVER stored — no save-password
checkbox, switch always lands pre-filled, never auto-logs in;
D-C341-3 codec text verbatim in ~/.config/linkpoint/saved_accounts
(one file, one value, like ao.conf); D-C341-4 fixed field buffers are
the ABI bound (over-long fields truncate, D261 convention). NOT the
O3 surface: LpLoginProfile lives in linkpoint.conf with no lastLoginMs
/ codec / cap / sort — different prefix, different file, never merged.

Verified: savedaccounts_harness compiles clean (g++ -std=c++17
-Wall -Wextra, zero warnings) + runs, 120/120 [ok]; full suite TOTAL
12426 [ok] across 125 harnesses (12306 cycle-340 baseline + 120
savedaccounts — exact; sorted diff vs
scratch-c340-linux/run_all.log shows zero drift, only the TOTAL line
and the new savedaccounts_harness line), 0 "[FAIL]" lines anywhere,
zero compile warnings, all exits 0. Run log at goal
hidden_files/scratch-c341-linux/run_all.log (binaries removed after
the run, logs kept; the stub was compiled once to stub.o and reused).
Local OpenSim was DOWN at cycle start (curl 000) and restored once
via opensim-instance/ensure-running.sh — it answers on 127.0.0.1:9000
(HTTP 404 = grid listening) at cycle close. Nothing downloaded, /tmp
harness binaries removed. Disk 55 GB free at cycle close — AT the 55
GB floor (55 GB at cycle start; this cycle's own footprint is ~60 KB
of sources).

PENDING (honest, not faked): Qt 6 build (no Qt 6 on VM); base .so
link (no C ABI export yet — the stub proves the contract only; the
real .so must reproduce the codec/identity/selection vectors and the
16-cap upsert); live saved-accounts legs (V9: remember-on login ->
profile on the next login screen, remember-off -> none, 17th account
drops the oldest, remove drops exactly that identity, switch logs
out first and lands pre-filled) wait on the .so + Qt 6. Presence
(Away/Busy auto-reply) and NotecardEncoder contract follow-ups still
queued; the rest of a60b1d1c (shopping tools, QuickPrefsDrawer,
login changes, WorldScreen rework, core ViewerSession changes) is
queued for cycles 342+.

## Mirror cycle 342 — Inventory Shopping Tools: Quick Unpacker + texture preview + notecard editor + wear folder (Dec 9, 2026)

Mirror target: InventoryShoppingToolsUi from Android a60b1d1c
("feat(viewer): add new UI layout packs and movement preferences",
v2.0.0.106). STATE.md session lock: CLEAR — cycle 341 completed
Dec 8 23:5x CST, no session in flight. Disk 55 GB free — AT the
55 GB floor; NO downloads, source-only. Base-seed NOT to be
touched (U-67 in flight there). NO WORK-QUEUE claim — shopping
tools live in Android's own app/ + trunk core, not linkpoint-base.
Android parity spec (mirror-inventoryshopping-parity-spec.md)
does NOT exist — worked from the Android blobs fetched fresh this
cycle via the GitHub API and SHA-verified.

Pinned from the fetched blobs, NOT from the brief alone:
InventoryShoppingToolsUi.kt blob e9572564 (25,891 B / 608 lines),
InventoryActionLogic.kt blob 0f92479c (5,802 B / 155 lines),
InventoryActionLogicTest.kt blob 6d013be9 (8,219 B / 178 lines),
ViewerHost.kt blob a5451036 (85,979 B / 1890 lines;
UnpackProgressState :121-127, unpackProgress :261, unpackBoxItem
:1785-1889), InfoScreens.kt blob c4caaec8 (102,338 B; "Unpack
Box (Rez & Copy Contents)" sheet row, assetType == 6 only,
"Wear / Add (N)" folder chip, Edit / New notecard wiring).
ViewerSession.kt trunk verbs (saveNotecardText /
createNotecardAsync / copyTaskInventoryToFolder /
wearFolderOutfitItems) pinned from the a60b1d1c commit patch
(17,750 bytes; the contents API refuses that file, so no blob
SHA this cycle — the patch text is the record).

Landed: C342 shopping-tools C ABI contract in
include/linkpoint_base.h (+385 lines: LpUnpackProgressKind /
LpUnpackState, poll constants 16x300 ms / 14x350 ms / 60 ms /
350 ms, texture zoom/pan constants, notecard 63/127 bounds, 19
pure helpers, 13 counted session verbs); tap enum gains
LP_INVENTORY_TAP_TEXTURE_PREVIEW = 3 and texture now routes to
it (D-C342-1); tools/shopping_tools_harness.cpp (136 checks) +
stub extension (pure companions computed FOR REAL, session
verbs fail honestly as LP_NOT_LINKED); docs/C342-SHOPPING-TOOLS-
PARAMETERS.md (Qt 6 consumption: texture preview dialog,
notecard editor dialog, unpack banner, sheet rows; V1–V16
vectors; traps); CMakeLists.txt (shopping_tools_harness
target); README.md (126 harnesses / 12562 checks). The pr15 S6
texture check is updated to TEXTURE_PREVIEW — mirroring the
Android test change in the same commit, not a Linux invention.

Decisions (named in the header): D-C342-1 tap extension;
D-C342-2 engine shape (counted verbs + pure helpers, no
per-frame tick; poll constants pinned for the export); D-C342-3
ASCII-only blank/trim + byte take (D-C340-1 class); D-C342-4
fixed buffers are the ABI bound (D261 convention); D-C342-5 no
ViewerNotice symbol; D-C342-6 no texture-store symbol reuse.

One real catch owned in-cycle: the first harness run failed
1/136 — lp_unpack_is_dismissable returned 1 for an unknown kind
(99); the harness expects fail-closed (0). Fixed in the stub
(switch with default 0). The first compile also carried two
-Wstringop-truncation warnings from strncpy of 36-char UUIDs
into 37-char buffers; replaced with snprintf — zero warnings
now.

Verified: shopping_tools_harness compiles clean (g++
-std=c++17 -Wall -Wextra, zero warnings) + runs, 136/136 [ok];
full suite TOTAL 12562 [ok] across 126 harnesses (12426
cycle-341 baseline + 136 shopping_tools — exact; sorted diff
vs scratch-c341-linux/run_all.log shows zero drift, only the
new shopping_tools_harness line; pr15 count unchanged at 201),
0 "[FAIL]" lines anywhere, zero compile warnings, all exits 0.
Run log at Linux goal hidden_files/scratch-c342-linux/run_all.log
(binaries removed after the run, logs kept; stub compiled once
to stub.o and reused). Local OpenSim answers on 127.0.0.1:9000
(HTTP 404 = grid listening; grid was UP at cycle start and at
cycle close, no restore needed); nothing downloaded; /tmp
harness binaries removed; disk 55 GB at close (AT the floor).

PENDING (honest, not faked): Qt 6 build (no Qt 6 on VM); base
.so link (no C ABI export yet — NONE of the unpack / notecard
/ wear verbs exist in linkpoint-base; read-only check this
cycle found only fetchInventoryFolder + createInventoryFolder
in base-seed ViewerSession.kt; the export must add
rezInventoryItem, inspectObject, requestTaskInventory,
copyTaskInventoryToFolder, deleteObject, createNotecardAsync,
saveNotecardText, fetchNotecardText, wearFolderOutfitItems, plus
the texture fetch behind awaitTexture); live shopping-tools
legs (real boxed-object unpack, real J2K texture preview,
notecard create/edit round-trip, wear-folder from Received
Items) wait on the .so + Qt 6. QuickPrefsDrawer, login changes,
WorldScreen rework, core ViewerSession changes, and
PresenceAndLogsUi remain queued for cycles 343+.

## Cycle 343 — Presence & Logs UI (PresenceAndLogsUi) (Dec 9, 2026)

Mirror target: PresenceAndLogsUi from Android a60b1d1c ("feat(viewer):
add new UI layout packs and movement preferences", v2.0.0.106) —
the UI half of cycle 340's ChatLogStore core: PresenceStatusChip +
PresenceSettingsDialog + ChatLogHistorySheet +
AltAccountSwitcherDialog. Sixth bounded piece of the rest of
a60b1d1c (after theme data c337, movement prefs c338, D261 AO
c339, ChatLogStore c340, SavedAccountProfiles c341, shopping
tools c342). STATE.md session lock: CLEAR — cycle 342 completed
Dec 9 00:2x CST, no session in flight. Disk 55 GB free — AT the
55 GB floor; NO downloads, source-only. Base-seed NOT to be
touched (U-67 in flight there). NO WORK-QUEUE claim —
PresenceAndLogsUi lives in Android's own app/ module + trunk
core, not linkpoint-base. Android parity spec
(mirror-presenceandlogs-parity-spec.md) does NOT exist — worked
from the Android blobs fetched fresh this cycle via the GitHub
API and SHA-verified.

Landed: C343 presence-and-logs C ABI contract in
include/linkpoint_base.h (+424 lines: LpPresenceStatus,
LpPresenceConfig, LpPresenceAnimUpdate, opaque
LpPresenceAutoReplyPolicy, 11 pure helpers, lp_chatlog_reverse,
7 counted session verbs; LP_IM_DIALOG_BUSY_AUTO_RESPONSE 20 +
LP_IM_DIALOG_DENY_LURE 24 added to the existing PR #5 ImDialog
block); tools/presence_logs_harness.cpp (174 checks) + stub
extension (pure companions computed FOR REAL, session verbs
fail honestly as LP_NOT_LINKED); docs/C343-PRESENCE-LOGS-
PARAMETERS.md (Qt 6 consumption: status pill, settings dialog,
log sheet, alt switcher, More-screen dot; V1–V14 vectors;
traps); CMakeLists.txt (presence_logs_harness target); README.md
(127 harnesses / 12736 checks).

Pinned from the fetched blobs, NOT from the brief alone:
PresenceAndLogsUi.kt blob 71e93412 (32,749 B / 767 lines);
PresenceAndAo.kt blob 983ef37b (presence half, lines 1..96);
ViewerHost.kt blob a5451036 (the cycle-342 fetch; presence /
logs verbs :1587-1628, switch :1750); trunk Messages.kt blob
d32489fc (100,567 B / 2,377 lines; ImDialog 20/24/22/0);
Root.kt 18fa1635 / ChatScreen.kt f69abc41 / MoreScreens.kt
4af3a131 / WorldScreen.kt 005e1121 / PeopleScreens.kt 4f540701
(call sites); Prefs.kt 10a46f9e (chat_logs_enabled default true,
presence_*_message take(500), busy_auto_decline_tp default
true). The Android parity spec does NOT exist — worked from the
blobs directly.

Decisions (named in the header): D-C343-1 512-byte message
buffers (take(500) + NUL + margin, truncate-on-copy);
D-C343-2 ASCII-only case fold / trim (D-C340-1 class);
D-C343-3 policy is shell-side state, 256 pairs insertion-order,
oldest evicted, UUIDs as 37-char strings; D-C343-4 no
ViewerNotice / SAF / share-intent / Qt widget symbol; D-C343-5
update_settings takes the three host fields, not a full config;
D-C343-6 switch NEVER auto-logs in on Linux (D-C341-2: no
password stored — lands pre-filled); D-C343-7 sheet/dialog
geometry is Android layout, Qt consumption only (48 dp tap
target already the D276/B1 rule); D-C343-8 More-screen dot +
label reuse the status-label helpers; D-C343-9
lp_chatlog_reverse declared here (sheet displays newest-first,
exports chronological). BASE FOLLOW-UP (specified, not faked):
NONE of the presence verbs exist in linkpoint-base (read-only
check: base-seed ViewerSession.kt has no setPresence /
updatePresenceConfig / presenceConfig; base Messages.kt ImDialog
defines only MESSAGE_FROM_AGENT = 0) — the export must add
presenceConfig state + setPresence / updatePresenceConfig (anim
swap + sendAgentUpdate) + PresenceAutoReplyPolicy.evaluateReply
+ the BUSY_AUTO_RESPONSE / DENY_LURE send paths.

One real catch owned in-cycle: the first harness compile carried
one -Wformat-zero-length warning (snprintf with an empty format
string for the BUSY blank-message case); replaced with a direct
NUL assignment — zero warnings now. A second catch, caught
before compiling: the "tiny out -> -1" active-reply check ran
while the config was ONLINE (returns 0 by design, not -1);
the harness now sets AWAY first. A third, caught by review:
the 256-cap fill used test_uuid(2), which collides with self_id
— the fill UUIDs are offset by 1000.

Verified: presence_logs_harness compiles clean (g++ -std=c++17
-Wall -Wextra, zero warnings) + runs, 174/174 [ok]; full suite
TOTAL 12736 [ok] across 127 harnesses (12562 cycle-342 baseline
+ 174 presence_logs — exact; per-harness [ok] counts diffed vs
scratch-c342-linux shows zero drift, only the new
presence_logs_harness line; pr15 count unchanged at 201), 0
"[FAIL]" lines anywhere (the macro harness's "FAILED" strings
are the expected MacroOutcome.FAILED enum values on [ok] lines,
not failed checks), zero compile warnings, all exits 0. Run log
at Linux goal hidden_files/scratch-c343-linux/run_all.log
(binaries removed after the run, logs kept; stub compiled once
to stub.o and reused). Local OpenSim answers on 127.0.0.1:9000
(HTTP 404 = grid listening; grid was UP at cycle start and at
cycle close, no restore needed); nothing downloaded; /tmp
harness binaries removed (the /tmp/c343-* files that remain
belong to sibling platform legs, not this one); disk 55 GB at
close — AT the 55 GB floor.

PENDING (honest, not faked): Qt 6 build (no Qt 6 on VM); base
.so link (no C ABI export yet — NONE of the presence verbs
exist in linkpoint-base; see the base follow-up above); live
presence legs (status change -> AgentControl.AWAY + built-in
anims on a live session, 10-minute auto-reply throttle vs a
real IM, Busy TP auto-decline, log sheet save/share/clear
round-trip, alt switch landing pre-filled) wait on the .so +
Qt 6. QuickPrefsDrawer, login changes, WorldScreen rework, and
core ViewerSession changes remain queued for cycles 344+.

Verified: quickprefs_harness compiles clean (g++ -std=c++17
-Wall -Wextra, zero warnings) + runs, 229/229 [ok]; full suite
TOTAL 12965 [ok] across 128 harnesses (12736 cycle-343 baseline
+ 229 quickprefs — exact; per-harness [ok] counts diffed vs
scratch-c343-linux shows zero drift, only the new
quickprefs_harness line; pr15 count unchanged at 201), 0
"[FAIL]" lines anywhere, zero compile warnings, all exits 0. Run
log at Linux goal hidden_files/scratch-c344-linux/run_all.log
(binaries removed after the run, logs kept; stub compiled once
to stub.o and reused). Local OpenSim answers on 127.0.0.1:9000
(HTTP 404 = grid listening; grid was UP at cycle start and at
cycle close, no restore needed); nothing downloaded; /tmp
harness binaries removed; disk 55 GB at close — AT the 55 GB
floor.

PENDING (honest, not faked): Qt 6 build (no Qt 6 on VM); base
.so link (no C ABI export yet — NONE of the QuickPrefsDrawer
session verbs exist in linkpoint-base; see the base follow-up
in docs/C344-QUICKPREFS-PARAMETERS.md); live QuickPrefs legs
(presence status -> AgentControl.AWAY + built-in anims, Always
Run -> SetAlwaysRun on the wire, hover slider -> IDX_HOVER
sync + per-avatar restore on relog, camera preset -> Filament
rig move, sky preset -> fixed environment sticking across a
teleport, draw/complexity/glow/battery switches -> live
renderer change) wait on the .so + Qt 6. Login changes,
WorldScreen rework, and core ViewerSession changes remain queued
for cycles 345+.

## Cycle 346 — WorldScreen movement dispatch, W1–W4 (Dec 9, 2026)

Mirror target: the movement-dispatch half (W1–W4) of the WorldScreen
rework from Android a60b1d1c ("feat(viewer): add new UI layout packs
and movement preferences", v2.0.0.106) — the Joe bug-report fix
(forward/back buttons only turned). Eighth bounded piece of the rest
of a60b1d1c (after theme data c337, movement prefs c338, D261 AO
c339, ChatLogStore c340, SavedAccountProfiles c341, shopping tools
c342, PresenceAndLogsUi c343, QuickPrefsDrawer c344, login changes
c345 VERIFIED-ALREADY). STATE.md session lock: CLEAR — cycle 345
completed Dec 9 ~02:1x CST, no session in flight. Disk 55 GB free —
AT the 55 GB floor; NO downloads, source-only. Base-seed NOT to be
touched (U-67 in flight there). NO WORK-QUEUE claim — the dispatch
lives in Android's own app/ module + trunk core, not linkpoint-base.
Android parity spec (mirror-worldscreen-dispatch-parity-spec.md)
does NOT exist — worked from the c346 patches + the session-905
scope survey directly.

Landed: C346 WorldScreen dispatch C ABI contract in
include/linkpoint_base.h (+486 lines: LP_DISPATCH_CADENCE_MS 96,
yaw thresholds 0.02/0.04, KEY_TAP_PULSE_MS 160, KEY_TAP_TURN_RAD
0.08, STEP_NUDGE_MS 350, STEP_TURN_RAD 0.28,
DPAD_HOLD_THRESHOLD_MS 220, pulse buffer 32;
LpMovementAutoPilotState (MOVEMENT infix — the plain
LP_AUTOPILOT_* names are taken by the existing LpAutoPilotMode
step enum, which has no Idle), LpMovementInput,
LpMovementDispatchState, LpLocomotionState, LpMovementPulse +
channel enum, 9 pure helpers, 6 counted session verbs);
tools/worldscreen_dispatch_harness.cpp (125 checks) + stub
extension (pure companions computed FOR REAL, session verbs fail
honestly as LP_NOT_LINKED); docs/C346-WORLDSCREEN-DISPATCH-
PARAMETERS.md (Qt 6 consumption, V1–V6 vectors, traps, the
forward/back answer); CMakeLists.txt (worldscreen_dispatch_harness
target); README.md (129 harnesses / 13090 checks).

Pinned from the patch text, NOT from the brief alone:
c346-WorldScreen.patch (1,582 lines) + c346-WorldInput.patch (71
lines) in the Apple goal's hidden_files/test-vectors/ (extracted
by the session-905 scope survey from the cea65f1a...a60b1d1c
compare, 46 files) + cycle346-worldscreen-scope.md +
WorldScreen.kt blob 005e1121 (112,775 B, pinned in cycle 344) +
trunk ViewerSession.kt blob f43ea556 (setMovement :5914) + base
ViewerSession.kt blob 1188ea69 (base setMovement :5157).

Decisions (named in the header): D-C346-1 dispatch state is
shell-owned and threaded, never a hidden global; D-C346-2 Qt key
auto-repeat is NOT a pulse (ignore QKeyEvent::isAutoRepeat());
D-C346-3 the 220 ms hold gate is translated to the on-screen
pad's click handler, keyboard keys use the pulse path;
D-C346-4 focus is a Qt widget request gated by the pure helper;
D-C346-5 from_autopilot is shell-always-0 (export rejects 1);
D-C346-6 no wire / Filament symbol (orbit step rides the pulse
struct as data); D-C346-7 the run rule is passed through, not
decided here; D-C346-8 fixed buffers are the ABI bound, pulse
buffer 32, 33rd pulse dropped. BASE FOLLOW-UP (specified, not
faked): B346-1 setMovement shape (turn/mouselook/fromAutoPilot);
B346-2 AutoPilotState exposure; B346-3 locomotion snapshot;
B346-4 run-rule divergence (trunk counts strafe, base does not)
— the export must add all four, U-67 queue.

One real catch owned in-cycle: the first compile failed on
`LP_AUTOPILOT_FOLLOWING` / `LP_AUTOPILOT_WALKING_TO` colliding
with the existing LpAutoPilotMode step enum (:44330) — the new
state enum now carries the MOVEMENT infix
(LpMovementAutoPilotState, LP_MOVEMENT_AUTOPILOT_*), and the
header records why the two enums must not be merged.

Forward/back answer (Joe's live bug report): this contract does
NOT change forward/back movement behaviour on Linux — there is
no Linux forward/back path to change. This header had NO
lp_set_movement verb before this cycle (only a comment mention
at :15008); keyboard/gamepad input rides the U-55 game-control
engine, untouched here; Linux has no world viewport / DPad /
forward-back buttons yet. The new lp_movement_dispatch keeps
fwd and turn as SEPARATE parameters and the pulse map pins
MOVE_FORWARD/BACKWARD to the fwd channel only, so the Android
failure mode (forward/back dispatching as turn) cannot be
expressed through it. The exact future path (Qt key / pad ->
LpMovementInput.fwd -> lp_movement_dispatch -> base setMovement
-> AgentUpdate) is recorded in the header and the parameters doc.

Verified: worldscreen_dispatch_harness compiles clean (g++
-std=c++17 -Wall -Wextra, zero warnings) + runs, 125/125 [ok];
full suite re-run, all 129 harnesses compile clean (zero
warnings) + run, TOTAL 13090 [ok] across 129 harnesses (12965
cycle-345 baseline + 125 worldscreen_dispatch — exact;
per-harness [ok] counts diffed vs scratch-c344-linux shows zero
drift, only the new worldscreen_dispatch_harness line; pr15 count
unchanged at 201), 0 "[FAIL]" lines anywhere (the 26 "FAIL"
substrings in run_all.log are expected strings on [ok] lines:
macro MacroOutcome.FAILED enum values, "0 check(s) FAILED"
summaries, the Pailistia card "FAILED" label), all exits 0. Run
log at Linux goal hidden_files/scratch-c346-linux/run_all.log.
Local OpenSim answers on 127.0.0.1:9000 (HTTP 404 = grid
listening; grid was UP at cycle start and at cycle close, no
restore needed); nothing downloaded; /tmp harness binaries
removed; disk 55 GB at close — AT the 55 GB floor.

PENDING (honest, not faked): Qt 6 build (no Qt 6 on VM); base
.so link (no C ABI export yet — NONE of the dispatch verbs exist
in linkpoint-base; B346-1–B346-4 are the export's work); live
dispatch legs (state-change / 96 ms refresh / yaw thresholds /
pulse steps / DPad hold / focus regain vs a live session) wait
on the .so + the future world viewport. W5–W9 (cockpit, movement
pad / joystick toggle, Cam/Hover collapse, drawer mounts,
chat-bar onMessageSent) remain queued for cycle 347+.

## Cycle 347 — WorldScreen chrome W5–W9 (Dec 9, 2026, ~03:0x CST)

Mirror target: the chrome half (W5–W9) of the WorldScreen rework from
Android a60b1d1c ("feat(viewer): add new UI layout packs and movement
preferences", v2.0.0.106), remote Android head d7557524. W1–W4 landed
in cycle 346 (remote b12120f4).

Landed: C347 WorldScreen chrome C ABI contract in
include/linkpoint_base.h (+551 lines: LpWorldChromeEssential /
LpWorldChromeActiveTool (11 values, verbatim) /
LpWorldChromeToolsItem / LpWorldChromeDrawerKind / Align / Mount /
LpWorldChromeCockpitState / LpWorldChromeCamHoverState; geometry
constants 112 / 420 / 420 / 380 / 12 / 240–300 / 48 dp, zoom 1.4 m,
hover step 0.01 m, chip threshold 0.004 m, pad dim 0.45; 16 pure
helpers, 9 counted session verbs); tools/worldscreen_chrome_harness.cpp
(140 checks) + stub extension (pure companions computed FOR REAL,
session verbs fail honestly as LP_NOT_LINKED); docs/C347-WORLDSCREEN-
CHROME-PARAMETERS.md (Qt 6 consumption, V1–V16 vectors, traps,
forward/back answer); CMakeLists.txt (worldscreen_chrome_harness
target); README.md (130 harnesses / 13230 checks).

Pinned from WorldScreen.kt blob 005e1121 fetched fresh this cycle via
the GitHub API and SHA-verified (git blob sha recomputed locally and
matched; 112,775 B / 2,179 lines): cockpit row (Voice / Quick / AO
"AO · <slot shortLabel>" / Tools + XR Recenter/Exit + Stand/Beacon
pills, Zen TopEnd), tools drawer ("World Tools", FlowRow, TopStart,
112/380, Photo/Gestures/Search/Camera/Quick-Touch always, RLVa only
when enabled, Inspect 3D only when developerMode AND NOT pick mode),
pad (BottomStart, padding 12 dp, JOYSTICK 136 dp else DPad, corner
toggle resets joystick to NEUTRAL, hidden while IME visible, 0.45
alpha while hardware active), Cam/Hover (closing Cam hides the hover
popover, zoom ±1.4 m out + / in −, hover chip "%+.2fm" no space at
|hover| > 0.004, popover 240–300 dp stepping ±0.01 m, Fly + Up/Down
only while flying, HUD scale ±0.15 only when a HUD is worn), drawer
mounts (QUICK_PREFS / AO TopStart 112/420, TOOLS_MENU TopStart
112/380), chat-bar onMessageSent (requestViewportFocus with
clearComposeFocus = false). The Android parity spec for the chrome
half does NOT exist — worked from the blob directly, as cycle 346
did for W1–W4.

Decisions (named in the header): D-C347-1 mounts specify against the
cycle-344/339 contracts, not re-landed; D-C347-2 AO label takes the
cycle-339 slot shortLabel; D-C347-3 the style-toggle NEUTRAL reset is
a CONTRACT RULE on EVERY style-change path (§10.5 fix — the
QuickPrefs path on Android did not reset it); D-C347-4 dp geometry is
Android layout, Qt converts by device-pixel-ratio; D-C347-5 hover chip
"%+.2fm" (no space) vs popover title "%+.2f m" (space), not merged;
D-C347-6 zoom +1.4 m = OUT; D-C347-7 W9 focus clear_compose = 0;
D-C347-8 Stand / hover-set reuse existing verbs; D-C347-9 fixed
buffers are the ABI bound; D-C347-10 pad hidden while IME visible,
0.45 dimming. Reused, not redefined: LP_WORLD_HUD_SCALE_STEP 0.15f
(world-HUD section), lp_game_control_stand_up,
lp_quickprefs_set_hover_height. Deliberately NOT landed: the
4-new-packs NavChrome geometry (ThemedToolChrome / WorldChatBar
geometry / AdaptiveSplitCockpit), the QuickPrefs/AO drawer contracts,
chat-bar geometry (680 dp max width), VoiceCockpitPill / voice-mixer,
the other drawers' mounts.

FORWARD/BACK ANSWER: this contract does NOT change forward/back
movement behaviour on Linux — there is no Linux forward/back path to
change. W5–W9 touch no dispatch symbol; fwd and turn stay SEPARATE
parameters in lp_movement_dispatch, and the W6 NEUTRAL reset exists
so a stale joystick state cannot keep driving fwd/turn after a style
flip.

Verified: worldscreen_chrome_harness compiles clean (g++ -std=c++17
-Wall -Wextra, zero warnings) + runs, 140/140 [ok]; full suite
re-run, all 130 harnesses compile clean (zero warnings) + run, TOTAL
13230 [ok] across 130 harnesses (13090 cycle-346 baseline + 140
worldscreen_chrome — exact; per-harness [ok] counts diffed vs
scratch-c346-linux shows zero drift, only the new
worldscreen_chrome_harness line; pr15 count unchanged at 201), 0
"[FAIL]" lines anywhere (the 26 "FAIL" substrings in run_all.log are
expected strings on [ok] lines: macro MacroOutcome.FAILED enum
values, "0 check(s) FAILED" summaries, the Pailistia card "FAILED"
label, plus two false-positive status-line greps matched against
harness output text — the anchored status-line grep confirms all 130
harnesses compile=0 run=0), all exits 0. Run log at Linux goal
hidden_files/scratch-c347-linux/run_all.log. Local OpenSim answers
on 127.0.0.1:9000 (HTTP 404 = grid listening; grid was UP at cycle
start and at cycle close, no restore needed); nothing downloaded;
/tmp harness binaries removed; disk 55 GB at close — AT the 55 GB
floor.

PENDING (honest, not faked): Qt 6 build (no Qt 6 on VM); base .so
link (no C ABI export yet — NONE of the W5–W9 verbs exist in
linkpoint-base; B346-1–B346-4 plus this section's counted verbs are
the export's work); live chrome legs (cockpit chips -> drawers, pad
style flip with a live stick, Cam/Hover collapse, drawer mounts at
the W8 geometry, chat send -> viewport focus) wait on the .so + the
future world viewport. The 4-new-packs NavChrome geometry remains
queued as its own piece.

## Mirror cycle 348 — 4-new-packs NavChrome (Dec 9, 2026)

Target: the 4-new-packs NavChrome piece from Android remote
commit a60b1d1c (v2.0.0.106), remote Android head d7557524 —
ThemedToolChrome / WorldChatBar-geometry / AdaptiveSplitCockpit
NavChrome branches. The LAST bounded piece of the rest of
a60b1d1c; cycles 337–347 covered everything else (theme data,
joystick, AO/presence, ChatLogStore, SavedAccountProfiles,
shopping tools, QuickPrefsDrawer, login changes, WorldScreen
W1–W9). The Android parity spec (mirror-navchrome-parity-
spec.md) does NOT exist — pinned from the cea65f1a...a60b1d1c
diff computed locally from six SHA-1-verified blobs fetched
fresh via the GitHub API (ThemedToolChrome f86fefbb 43,596 B /
890 lines; WorldChatBar dabd1dbf 31,681 B / 741 lines;
AdaptiveSplitCockpit d4f62ae9 5,225 B; parents 73948cd1 /
8550bd0d / 9235ad27; git blob sha recomputed locally, all
MATCH; diffs in Linux goal hidden_files/scratch-c348-linux/).

Landed: C348 NavChrome C ABI contract in
include/linkpoint_base.h (+596 lines: LpLayoutNavChrome
completed with ORBITAL_HUD = 11 + COMPACT_DOCK = 12, appended
— D-C348-1, values 0..10 untouched; LpNavChromeColorRole (12
roles); LpToolPanelLayout (9 bodies, exhaustive); corner /
container / border / header / chip-colour structs; geometry
#defines — panel tonal 6 / shadow 8 dp, chat tonal 4 dp,
pill 999 dp, Stargate band 12/6/8/6 + chevron 14x6 r2 +
1.4 sp title + 1.25 dp divider @ 0.55 + content 12/8 dp,
Pip-Boy strip 2 dp, M3 bar 4x22 dp + 10 dp spacer, close
48/18 dp, chat 6 dp column + 4/2 dp row + 2 dp spacing,
split 8/6 dp header + 6 dp tabs; 19 pure helpers, 0 session
verbs); tools/navchrome_harness.cpp (469 checks) + stub
extension (pure companions computed FOR REAL); docs/C348-
NAVCHROME-PARAMETERS.md (Qt 6 consumption, full tables,
V1–V16-style vectors via the harness, traps); CMakeLists.txt
(navchrome_harness target); README.md (131 harnesses /
13699 checks).

Pinned from the diffs, NOT from the brief alone: panel
shape/container/border/elevation/header tables complete for
all 12 chromes; chip shape/colours/bg/border complete for
all 12 (active + inactive); chat bar/feed/container/border
complete for all 12 (focused + unfocused); split headerBg
role for all 12; the chat-bar elevation divergence
(LIQUID/M3 elevated as panels but NOT as chat bars,
D-C348-6); NO 680 dp max width — grep finds no "680" in
either WorldChatBar blob, so no max-width symbol exists
(D-C348-5, and the cycle-347 header note is corrected to
point at the cycle-348 section); W9 onMessageSent/focus-
clear NOT re-landed (cycle 347, D-C348-4); colours travel
as roles, never ARGB (D-C348-2); pre-existing panel bodies
named, not re-pinned (D-C348-9).

One real catch owned in-cycle: the first full-suite run
reported i18n_catalogue_harness 0/3 [FAIL] ("read
i18n/linkpoint_*.ts") — the runner's fault, not a
regression: that harness reads the .ts files by relative
path and must run with cwd = linux-seed. Fixed the runner
to cd into the repo before each harness; the clean re-run
is the number below. The stub also shipped one real bug
caught by the new harness: lp_nav_chrome_panel_container
had no `else` branch, so LEFT_RAIL / BOTTOM_EDITORIAL
returned LP_INVALID_ARGUMENT instead of surfaceContainer
0.96 — fixed in the stub, 469/469 after.

Verified: navchrome_harness compiles clean (g++ -std=c++17
-Wall -Wextra, zero warnings) + runs, 469/469 [ok]; full
suite TOTAL 13699 [ok] across 131 harnesses (13230 cycle-347
baseline + 469 navchrome — exact; per-harness [ok] counts
diffed vs scratch-c347-linux shows zero drift, only the new
navchrome_harness line; pr15 count unchanged at 201), 0
"[FAIL]" lines anywhere, zero compile warnings, all exits 0.
Run log at Linux goal hidden_files/scratch-c348-linux/
run_all.log. Local OpenSim answers on 127.0.0.1:9000 (HTTP
404 = grid listening; grid was UP at cycle start and at
cycle close, no restore needed); nothing downloaded, /tmp
harness binaries removed; disk 55 GB at close — AT the 55 GB
floor.

PENDING (honest, not faked): Qt 6 build (no Qt 6 on VM); base
.so link (no C ABI export yet — this section is pure
geometry, so nothing here waits on the export except the
eventual Qt widgets consuming it); live NavChrome legs
(panel/chip/bar/split rendering against the real scheme +
a live session) wait on Qt 6 + the future world viewport.
The a60b1d1c rest is now fully mirrored on Linux (cycles
337–348).

## Mirror cycle 349 (Dec 9, 2026) — R1 SettingsThemeStyle 4-new-pack branches

Target: R1 = the SettingsThemeStyle.kt 4-new-pack branches from Android
a60b1d1c (v2.0.0.106), remote Android head d7557524, parent cea65f1a —
the FIRST bounded piece of the §1c remainder (D348-18). Pinned from the
diff computed locally from SHA-1-verified blobs fetched fresh via the
GitHub API (git blob sha recomputed locally, all MATCH):
SettingsThemeStyle.kt head 28b87d21bab361ff6e01efa1bed129aa6962ecb1
(17,688 B, 418 lines) vs parent ba8b27eed3387456b4a1d2c0fee2e44a5e20a867
(16,943 B, 399 lines); SettingsThemeStyleTest.kt UNCHANGED in a60b1d1c
(blob e2a1a10a00883fa0959ff12e0da9e76ae27a2c18 at both ends). The Android
parity spec does not exist — worked from the diff directly, as cycles
347/348 did. Blobs + diff in goal
hidden_files/scratch-c349-linux/.

Landed: C349 contract in include/linkpoint_base.h (+263 lines:
LpSettingsShape / lp_settings_list_spacing / lp_settings_button_shape
/ lp_settings_badge_shape / LpSettingsGroupMarkerKind /
LpSettingsGroupMarker / lp_settings_group_marker, 8 geometry #defines,
decisions D-C349-1–D-C349-8); stub extension (+178 lines, pure
companions computed FOR REAL); tools/settingsthemestyle_harness.cpp
(114 checks); docs/C349-SETTINGSTHEMESTYLE-PARAMETERS.md; CMakeLists.txt
(settingsthemestyle_harness target); README.md (132 harnesses / 13813
checks). Decisions: helpers take LpLayoutNavChrome (D-C349-1);
colours are roles, no colour symbol here (D-C349-2); dp converts via
device-pixel-ratio (D-C349-3); V-910.1 stands, not touched — LCARS
chat-bar input 20/10/20/10 + feed 16/8/8/8 re-pinned as non-regression
in the harness (D-C349-4); the `else` box clips to badgeShape, radius
carried in the marker struct (D-C349-5); D-C347-3 NEUTRAL reset
restated, not re-landed (D-C349-6); listSpacing returns
LP_THEME_VALUE_UNPINNED (-1.0f) for NONE/unknown (D-C349-7); fixed
buffers are the ABI bound (D-C349-8). Deliberately NOT landed:
DesignPackShells / MoreScreens / PeopleScreens / AppearancePicker /
Root dispatch (queued); taglines / accents (cycles 115/337); any Qt
widget / colour / dispatch symbol. FORWARD/BACK: untouched — pure
style tables, no dispatch symbol; fwd and turn stay SEPARATE in
lp_movement_dispatch.

Verified: settingsthemestyle_harness compiles clean (g++ -std=c++17
-Wall -Wextra, zero warnings) + runs, 114/114 [ok]; full suite TOTAL
13813 [ok] across 132 harnesses (13699 cycle-348 baseline + 114
settingsthemestyle — exact; per-harness [ok] counts diffed vs
scratch-c348-linux shows zero drift, only the new
settingsthemestyle_harness line), 0 "[FAIL]" lines anywhere, zero
compile warnings, all exits 0. Run log at Linux goal
hidden_files/scratch-c349-linux/run_all.log. Local OpenSim was DOWN
at cycle start, restored once via opensim-instance/ensure-running.sh
(HTTP 404 = grid listening; grid UP at cycle close); nothing
downloaded, /tmp harness binaries removed; disk 55 GB at close — AT
the 55 GB floor.

PENDING (honest, not faked): Qt 6 build (no Qt 6 on VM); base .so link
(no C ABI export yet — this section is pure style tables, so nothing
here waits on the export except the eventual Qt widgets consuming
it); live settings legs (page rendering against the real scheme + a
live session) wait on Qt 6 + the future settings UI. The §1c
remainder after R1: DesignPackShells.kt, MoreScreens.kt,
PeopleScreens.kt, AppearancePicker.kt, Root 4-shell dispatch — queued
for later cycles.

## Mirror cycle 350 (Dec 9, 2026) — R2: AppearancePicker wireframe preview 4-pack branches + live preview card
Target: R2 = AppearancePicker.kt (+279/-5) from Android a60b1d1c (v2.0.0.106), remote Android head d7557524, parent cea65f1a — the wireframe preview 4-pack branches + live preview card, for the 4 new packs (PIP_BOY / STARGATE_COMMAND / LIQUID_GLASS / M3_EXPRESSIVE). Second bounded piece of the §1c remainder (R1 done cycle 349; R2 this cycle; R3 PeopleScreens; R4 MoreScreens; R5 DesignPackShells + Root dispatch + CRT riders queued).

Pinned from the a60b1d1c diff computed LOCALLY from SHA-1-verified blobs fetched fresh via the GitHub API (git blob sha recomputed locally, all MATCH): AppearancePicker.kt head 5e08c1e3db9d14006bd766f0f0c3ff9b43d85c47 (42,958 B, 954 lines) vs parent 6dcb1fe69617f975b56bb9c8bc2a559c890829ae (29,427 B, 680 lines); LayoutPacks.kt head 3d6acd3799498e0a8359a0214f93708bdc496a80 (14,455 B) vs parent e019d86a8a6c77ffc941de1f1ff74048c255f5d0 — the FEATURED_COMBOS catalogue (6 combos) + the 4 new pack definitions; Palettes.kt head 7c14e8c395e95dce156e04ff30721f8f3140a6f2 (51 p(" entries) vs parent c25633a4d8adaa2eaa192c3d9bdfc50e68cf0de9 (41) — the 10 new palettes are NOT landed here (D-C350-8, palette-parity piece queued). Diffs saved as goal hidden_files/scratch-c350-linux/appearancepicker.diff + layoutpacks.diff. The Android parity spec does not exist — working from the diff directly, as cycles 347/348/349 did.

Landed: C350 AppearancePicker C ABI contract in include/linkpoint_base.h (wireframe corner radius incl. ORBITAL_HUD 9->10; frame-bg-black rule; 48 wireframe ops as affine geometry — 8 pre-existing branches as parent-blob anchors, 4 new branches; live-preview border-width coercion, pre-formatTitle title, second badge, CRT overlay rule; 6-combo catalogue + exact key-pair selection; section title/subtitle with counts as parameters; CRT switch visibility/strings/state; decisions D-C350-1–D-C350-10); tools/appearancepicker_harness.cpp (259 checks) + stub extension (pure companions computed FOR REAL); docs/C350-APPEARANCEPICKER-PARAMETERS.md (Qt 6 consumption, full tables, traps); CMakeLists.txt (appearancepicker_harness target); README.md (133 harnesses / 14072 checks); docs/VERIFICATION.md (this record).

Decisions (named in the header): D-C350-1 wireframe geometry is affine in canvas w/h (coeff/offset/base per field; LINE ops carry the end point in w/h); D-C350-2 colours are roles, never ARGB; D-C350-3 live title returns the pre-formatTitle string (uppercasing rides formatTitle + LpLayoutPack.uppercase_headers); D-C350-4 CRT default NOT pinned (diff shows two defaults; host default lives in ViewerHost — state starts UNSET -1); D-C350-5 combo selection is an exact key-pair match; D-C350-6 style-toggle NEUTRAL reset restated — this piece ADDS two style-change call sites (combo tap, layout tile tap), both MUST reset the joystick to NEUTRAL via lp_world_chrome_joystick_reset_for_style_change before applying the new pack; D-C350-7 pre-existing branches are parent-blob non-regression anchors; D-C350-8 the 10 new palettes + family() sets are NOT landed (palette-parity piece queued; subtitle helper takes palette_count as a parameter — Android 51, Linux 41); D-C350-9 fixed buffers are the ABI bound; D-C350-10 CRT overlay / haptic / AnimatedVisibility are shell-side effects, not modelled. Deliberately NOT landed: DesignPackShells / MoreScreens / PeopleScreens / Root dispatch (R3–R5 queued); palette values / family() sets (D-C350-8); any Qt widget / colour / dispatch symbol. FORWARD/BACK: untouched — pure preview/style tables and state, no dispatch symbol; fwd and turn stay SEPARATE in lp_movement_dispatch; the NEUTRAL reset (D-C350-6) is the one movement-adjacent rule.

Verified: appearancepicker_harness compiles clean (g++ -std=c++17 -Wall -Wextra, zero warnings) + runs, 259/259 [ok]; full suite TOTAL 14072 [ok] across 133 harnesses (13813 cycle-349 baseline + 259 appearancepicker — exact; per-harness [ok] counts diffed vs scratch-c349-linux shows zero drift, only the new appearancepicker_harness line), 0 "[FAIL]" lines anywhere, zero compile warnings, all exits 0. Run log at Linux goal hidden_files/scratch-c350-linux/run_all.log. Local OpenSim answers on 127.0.0.1:9000 (HTTP 404 = grid listening; grid was UP at cycle start, no restore needed); nothing downloaded, /tmp harness binaries removed; disk 55 GB at close — AT the 55 GB floor.

PENDING (honest, not faked): Qt 6 build (no Qt 6 on VM); base .so link (no C ABI export yet — this section is pure preview/style tables plus a plain toggle struct, so nothing here waits on the export except the eventual Qt widgets consuming it and the host CRT session verb); live appearance legs (picker rendering against the real scheme + a live session, CRT toggle round-trip, combo tap applying layout + palette with the NEUTRAL reset) wait on Qt 6 + the future appearance UI. The §1c remainder after R2: DesignPackShells.kt, MoreScreens.kt, PeopleScreens.kt, Root 4-shell dispatch (R3–R5) — queued for later cycles. The palette-parity piece (10 new palettes + family() sets) is queued alongside.

## Mirror cycle 351 (Dec 9, 2026) — R3: PeopleScreens RadarScreen 4-pack style branches

Target: R3 = PeopleScreens.kt (+208/−13) from Android a60b1d1c (v2.0.0.106), remote Android head d7557524, parent cea65f1af32c09f2a428309244150adcc2b96224 — the RadarScreen 4-pack style branches for PIP_BOY / STARGATE_COMMAND / LIQUID_GLASS / M3_EXPRESSIVE. Third bounded piece of the §1c remainder (R1 done cycle 349; R2 done cycle 350; R4 MoreScreens, R5 DesignPackShells + Root dispatch + CRT riders queued).

Pinned from the a60b1d1c diff computed LOCALLY from SHA-1-verified blobs fetched fresh via the GitHub API (git blob sha recomputed locally, all MATCH): PeopleScreens.kt head 4f540701fcd24eb4fc0d0ec661bd0d05b0dad377 (61,276 B, 1182 lines) vs parent 324d91b7285338b8335e693861b36737de0ddcb1 (49,114 B, 987 lines); diff +208/−13, every hunk inside RadarScreen (:462) / its radarPlot lambda (:519). Diff saved as goal hidden_files/scratch-c351-linux/peoplescreens.diff. The Android parity spec does not exist — working from the diff directly, as cycles 347/348/349/350 did.

Landed: C351 RadarScreen C ABI contract in include/linkpoint_base.h (+597 lines: LpRadarScopeColorRole / LpRadarScopeShapeKind / LpRadarScopeSurface / LpRadarScopeBorder / LpRadarScopeGeometry / LpRadarScopeFrame / LpRadarScopeCrosshair / LpRadarReticleOpKind / LpRadarScopeReticleOp / LpRadarScopeShoutRing / LpRadarSayHaloKind / LpRadarScopeSayHalo / LpRadarScopeSayRing / LpRadarScopeSweep; lp_radar_scope_shape / surface / border / bg_black_alpha / geometry / frame / crosshair / reticle_op_count / reticle_op / shout_ring / say_halo / say_ring / cone_alpha / sweep; 16 geometry #defines; decisions D-C351-1–D-C351-10); tools/peoplescreens_harness.cpp (681 checks) + stub extension (+428 lines, pure companions computed FOR REAL); docs/C351-PEOPLESCREENS-PARAMETERS.md (Qt 6 consumption, full tables, traps); CMakeLists.txt (peoplescreens_harness target); README.md (134 harnesses / 14753 checks); docs/VERIFICATION.md (this record).

Decisions (named in the header): D-C351-1 colours are roles, never ARGB — R3 does NOT need the 10 missing palettes (D-C350-8): no palette name or value appears anywhere in the RadarScreen diff; D-C351-2 dp converts by device-pixel-ratio, Canvas px pinned as floats; D-C351-3 reticle geometry is affine in scopeRadius (radial px offsets, axis ticks step/8 of w/h ± 4 px, rings/discs radius fraction of scopeRadius); D-C351-4 CRT seam stays UNSET (-1) in the stub — CRT-gated helpers take explicit crt_enabled, UNSET maps to the OFF branch, host default-true wired in R5 via lp_appearance_crt_set / is_enabled; D-C351-5 R3 adds NO style-change call site (RadarScreen only READS navChrome) — the NEUTRAL reset is restated, not re-landed; D-C351-6 forward/back untouched — asserted by grep: the diff contains no dispatch/movement/forward/joystick/move reference (zero hits outside the pre-existing heading-cone yaw display, a read-only angle); D-C351-7 V-910.1 stands (LCARS chat-bar input 20/10/20/10 + feed 16/8/8/8 re-pinned as non-regression); D-C351-8 fixed buffers are the ABI bound (test tag is a #define; no helper writes a caller buffer); D-C351-9 pre-existing `else` arms are parent-blob non-regression anchors; D-C351-10 the People screen itself is NOT in this diff (friends/nearby/avatar actions untouched). Deliberately NOT landed: DesignPackShells / MoreScreens / Root dispatch / login headers-containers (R4–R5 queued); palette values / family() sets (D-C350-8); any Qt widget / colour / dispatch / movement / joystick symbol; any Filament / renderer symbol; any friends-list / nearby-list / avatar-action symbol. FORWARD/BACK: untouched — pure style tables; fwd and turn stay SEPARATE in lp_movement_dispatch; no NEUTRAL-reset call site is added on this path.

Verified: peoplescreens_harness compiles clean (g++ -std=c++17 -Wall -Wextra, zero warnings) + runs, 681/681 [ok]; full suite TOTAL 14753 [ok] across 134 harnesses (14072 cycle-350 baseline + 681 peoplescreens — exact; per-harness [ok] counts diffed vs scratch-c350-linux shows zero drift, only the new peoplescreens_harness line), 0 "[FAIL]" lines anywhere, zero compile warnings, all exits 0. Run log at Linux goal hidden_files/scratch-c351-linux/run_all.log. Local OpenSim answers on 127.0.0.1:9000 (HTTP 404 = grid listening; grid was UP at cycle start, no restore needed); nothing downloaded, /tmp harness binaries removed; disk 55 GB at close — AT the 55 GB floor.

PENDING (honest, not faked): Qt 6 build (no Qt 6 on VM); base .so link (no C ABI export yet — this section is pure style tables plus the CRT seam, so nothing here waits on the export except the eventual Qt radar widget consuming it and the host CRT session verb, R5); live radar legs (scope rendering against the real scheme + a live session, CRT toggle round-trip, reticle rendering per pack) wait on Qt 6 + the future radar UI. The §1c remainder after R3: MoreScreens.kt (R4), DesignPackShells.kt + Root 4-shell dispatch + CRT riders (R5) — queued for later cycles. The palette-parity piece (10 new palettes + family() sets) is queued alongside.

## Mirror cycle 352 (Dec 9, 2026) — R4: MoreScreens More-hub rework 4-pack style branches

Target: R4 = MoreScreens.kt (+431/−34) from Android a60b1d1c (v2.0.0.106), remote Android head d7557524, parent cea65f1af32c09f2a428309244150adcc2b96224 — the More-hub rework for the 4 new packs (PIP_BOY / STARGATE_COMMAND / LIQUID_GLASS / M3_EXPRESSIVE). Fourth bounded piece of the §1c remainder (R1 done cycle 349; R2 done cycle 350; R3 done cycle 351; R5 DesignPackShells + Root dispatch + CRT riders queued).

Pinned from the a60b1d1c diff computed LOCALLY from SHA-1-verified blobs fetched fresh via the GitHub API (git blob sha recomputed locally, all MATCH): MoreScreens.kt head 4af3a13174960ac511ec1173c9be0203259113f9 (63,386 B, 1294 lines) vs parent 74613d7bafe38a77a1e54ac8d8372d81c9adc744 (43,455 B, 897 lines); diff +431/−34 (432 "+" lines incl. the header, 35 "−" incl. the header), 7 hunks — imports, the MoreSection / MoreScreen enums, the More hub list (head :228–:528) and the settings appearance panel's CRT args (head :808–:817). Diff saved as goal hidden_files/scratch-c352-linux/MoreScreens_verified.diff. The Android parity spec does not exist — working from the diff directly, as cycles 347/348/349/350/351 did.

Landed: C352 More-hub C ABI contract in include/linkpoint_base.h (+646 lines: LpMoreSection / LpMoreScreen / LpMoreIcon / LpMoreColorRole / LpMoreCorner / LpMoreHubShape / LpMoreColor / LpMoreHubSurface / LpMoreHubBorder / LpMoreHubAvatar / LpMoreHubTile / LpMoreHubSectionRow; lp_more_screen_at / label / short_title / subtitle / icon / section / is_quick_tile / in_more_list / test_tag / section_title / section_screen_count / section_screen_at / hub_shape / hub_surface / hub_border / hub_avatar / hub_tile / hub_section_row / hub_spacing / presence_dot_role / profile_title / profile_subtitle / presence_display_label; 12 #defines incl. LP_MORE_SCREEN_COUNT 17; decisions D-C352-1–D-C352-11); tools/morescreens_harness.cpp (873 checks) + stub extension (+627 lines, pure companions computed FOR REAL); docs/C352-MORESCREENS-PARAMETERS.md (Qt 6 consumption, full tables, traps); CMakeLists.txt (morescreens_harness target); README.md (135 harnesses / 15626 checks); docs/VERIFICATION.md (this record).

Decisions (named in the header): D-C352-1 colours are roles, never ARGB — R4 does NOT need the 10 missing palettes (D-C350-8): all ten keys grep zero hits in the diff and no ARGB hex appears in the added lines; D-C352-2 dp converts by device-pixel-ratio, all dp values pinned as floats; D-C352-3 hub geometry is affine in the R1 list spacing (hub spacing = max(listSpacing, 10 dp); grid 8 dp / section-item 6 dp / padding 12 dp are constants); D-C352-4 CRT seam stays UNSET (-1) in the stub — R4 wires the existing R2 toggle into the settings panel only, no new CRT state, no CRT-gated hub branch, host default-true wired in R5; D-C352-5 R4 adds NO style-change call site (setLayout/setPalette are pre-existing context; the only new host verb is the CRT toggle) — the NEUTRAL reset rule is restated, not re-landed; D-C352-6 forward/back untouched — asserted by grep: exactly one dispatch/movement/forward/joystick/setMovement hit in the diff, the CONTROLS subtitle string "Movement pad, camera & shortcuts" (a label, not a reference); D-C352-7 V-910.1 stands (LCARS chat-bar input 20/10/20/10 + feed 16/8/8/8 re-pinned as non-regression); D-C352-8 fixed buffers are the ABI bound; D-C352-9 pre-existing `else` arms are parent-blob non-regression anchors; D-C352-10 the 17 destination screens are NOT in this diff; D-C352-11 presence dot + label reuse the cycle-343 contract (dot role by status; label uppercased iff layout.uppercaseHeaders). Deliberately NOT landed: DesignPackShells / Root dispatch / CRT riders (R5 queued); palette values / family() sets (D-C350-8); any Qt widget / colour / dispatch / movement / joystick symbol; any Filament / renderer symbol; any destination-screen content symbol. FORWARD/BACK: untouched — pure hub metadata + style tables + CRT panel wiring; fwd and turn stay SEPARATE in lp_movement_dispatch; no NEUTRAL-reset call site is added on this path.

Verified: morescreens_harness compiles clean (g++ -std=c++17 -Wall -Wextra, zero warnings) + runs, 873/873 [ok]; full suite TOTAL 15626 [ok] across 135 harnesses (14753 cycle-351 baseline + 873 morescreens — exact; per-harness [ok] counts diffed vs scratch-c351-linux shows zero drift, only the new morescreens_harness line), 0 "[FAIL]" lines anywhere, zero compile warnings, all exits 0. Run log at Linux goal hidden_files/scratch-c352-linux/run_all.log. Login + animesh harnesses re-run after the stub extension, still base_not_linked as expected; e1 stub checks pass; peoplescreens 681/681. Local OpenSim answers on 127.0.0.1:9000 (HTTP 404 = grid listening; grid was UP at cycle start, no restore needed); nothing downloaded, /tmp harness binaries removed; disk 55 GB at close — AT the 55 GB floor.

PENDING (honest, not faked): Qt 6 build (no Qt 6 on VM); base .so link (no C ABI export yet — this section is pure hub metadata + style tables plus the CRT panel wiring, so nothing here waits on the export except the eventual Qt More-hub widget consuming it and the host CRT session verb, R5); live More-hub legs (hub rendering against the real scheme + a live session, CRT toggle round-trip from the settings panel, quick-tile / section navigation) wait on Qt 6 + the future More UI. The §1c remainder after R4: DesignPackShells.kt + Root 4-shell dispatch + CRT riders (R5) — queued for the next cycle. The palette-parity piece (10 new palettes + family() sets) is queued alongside.

## Mirror cycle 353 (Dec 9, 2026) — R5: DesignPackShells + Root 4-shell dispatch + CRT riders

Target: R5 = DesignPackShells.kt (NEW, +991/−0) + Root.kt (+340/−41, 4-shell dispatch) + CRT riders from Android a60b1d1c (v2.0.0.106), remote Android head d7557524, parent cea65f1af32c09f2a428309244150adcc2b96224 — the four new-pack shells (Pip-Boy / Stargate Command / Liquid Glass / M3 Expressive), the 12-arm Root dispatch, the CRT host verb and the Account Hub rework. FIFTH and LAST bounded piece of the §1c remainder (R1 done cycle 349; R2 done cycle 350; R3 done cycle 351; R4 done cycle 352).

Pinned from the a60b1d1c diff computed LOCALLY from SHA-1-verified blobs (git blob sha recomputed locally, all MATCH): DesignPackShells.kt head 81229d7db40b39538e3f6b672070401302a99d48 (991 lines, NEW file) and Root.kt head 18fa1635f1171abffbc2b5e452f6180025ac969a (2401 lines) vs parent 11a3bd14b40b4e5e97cb753623b5e0200623df77 (2102 lines); diff +340/−41, saved as goal hidden_files/scratch-c353-linux/Root.diff. The Android parity spec does not exist — working from the diff directly, as cycles 347/348/349/350/351/352 did.

Landed: C353 DesignPackShells C ABI contract in include/linkpoint_base.h (+556 lines: LpDesignPackShell / LpDesignPackShellSlot / LpDesignPackShellGeometry / LpDesignPackCrtOverlay / LpDesignPackChevronStrip; lp_designpackshells_shell_for_chrome / shell_name / slot_test_tag / geometry / wide_breakpoint_dp / crt_overlay_active / crt_overlay_params / crt_host_default / crt_effective / crt_set_host / chevron_strip / chevron_active_index / chevron_color / telemetry_cell_label / teleport_history_visible / hub_presence_tag; hub + relocated test-tag #defines; decisions D-C353-1–D-C353-12); tools/designpackshells_harness.cpp (210 checks) + stub extension (+324 lines, pure companions computed FOR REAL, one counted session verb); docs/C353-DESIGNPACKSHELLS-PARAMETERS.md (Qt 6 consumption, full tables, traps); CMakeLists.txt (designpackshells_harness target); README.md (136 harnesses / 15836 checks); docs/VERIFICATION.md (this record).

Decisions (named in the header): D-C353-1 colours are roles, never ARGB — R5 does NOT need the 10 missing palettes (D-C350-8): all ten keys grep zero hits in both R5 files and no ARGB hex appears in the added lines; D-C353-2 dp converts by device-pixel-ratio, all dp values pinned as floats, -1.0f = no pinned value in the diff (M3 Expressive rail width / tab min-height are NavigationRail defaults); D-C353-3 the dispatch is a pure chrome -> shell selection, the 4 new arms take the identical 12-argument call shape as the 8 pre-existing arms, wide breakpoint 680 dp; D-C353-4 CRT reconciliation — THE ONE RULE: host default-true (Prefs `crt_effects_enabled` default true, ViewerHost seeds its flow from prefs, theme + composition-local defaults true, Root.kt wires the host flow into LinkpointTheme); the stub reads UNSET (-1) as OFF until the host verb runs, lp_designpackshells_crt_host_default() pins 1, lp_designpackshells_crt_set_host is the session verb (LP_NOT_LINKED in the stub); D-C353-5 R5 adds NO style-change call site (setLayout/setPalette are pre-existing context) — the NEUTRAL reset rule is restated, not re-landed; D-C353-6 forward/back untouched — zero movement-dispatch hits in either R5 file (grep over dispatch/movement/forward/joystick/setMovement); the only forward/back hits are teleport-history Back/Forward, which RELOCATE from the top bar into the Account Hub sheet with testTags, enablement and callbacks unchanged; D-C353-7 V-910.1 stands (LCARS chat-bar input 20/10/20/10 + feed 16/8/8/8 re-pinned as non-regression); D-C353-8 R5 consumes R1–R4, it does not re-land them (R2's AppearancePicker live-preview calls CrtScanlineOverlay — R5 defines the component R2 calls; R3 reads LocalCrtEffectsEnabled; R4 passes crtEnabled into the settings panel; R1's style branches dress the shells); D-C353-9 fixed buffers are the ABI bound; D-C353-10 surface-slot mapping as Linux defines it (telemetry bar + top tabs + CRT overlay are Pip-Boy-only; the chevron strip has geometry but no testTag slot; Pip-Boy has NO dock slot); D-C353-11 the Account Hub is a relocation target, not a new screen (three anchors; presence dot + label reuse the cycle-343 contract; alt switcher reuses cycle-341; logout stays a separate footer button). NEW GAP D-C353-12: the R2 preview predicate lp_appearance_live_preview_crt_overlay reads UNSET (-1) as ON (`!= 0`), while the R5 shell overlay, the R3 radar CRT helpers and lp_appearance_crt_is_enabled all read UNSET as OFF (`== 1`) — while the state is UNSET the picker preview would show scanlines and the Pip-Boy shell would not; recorded for the R2 contract, not silently changed inside R5. Deliberately NOT landed: any Qt widget / colour / dispatch / movement / joystick symbol; palette values / family() sets (D-C350-8); any Filament / renderer symbol; any destination-screen symbol; geometry for the 8 pre-existing shells (out of R5 scope); any second CRT state struct (R2's LpAppearanceCrtState is consumed); any presence dot-role symbol (lp_more_presence_dot_role is reused); any live-session symbol beyond the one counted host verb. FORWARD/BACK: untouched — no dispatch symbol is declared or touched; the teleport Back/Forward relocation is a UI move with identical behaviour; fwd and turn stay SEPARATE in lp_movement_dispatch; no NEUTRAL-reset call site is added on this path.

Verified: designpackshells_harness compiles clean (g++ -std=c++17 -Wall -Wextra, zero warnings — one -Wunused-function on a stub validator caught and fixed by removing it) + runs, 210/210 [ok]; full suite TOTAL 15836 [ok] across 136 harnesses (15626 cycle-352 baseline + 210 designpackshells — exact; per-harness [ok] counts diffed vs scratch-c352-linux shows zero drift, only the new designpackshells_harness line), 0 "[FAIL]" lines anywhere (the bare word FAIL appears only inside passing [ok] labels describing failure states), zero compile warnings, all exits 0. Run log at Linux goal hidden_files/scratch-c353-linux/run_all.log. Process note: the first full-suite run was killed by an exec-service restart after 97/136 harnesses (0 failures at that point); the resume script ran only the 39 missing harnesses (3303 [ok], 0 failures) and the merged counts are the verified total. Login + animesh harnesses re-run after the stub extension, still base_not_linked as expected; e1 stub checks pass. Local OpenSim answers on 127.0.0.1:9000 (HTTP 404 = grid listening; grid was DOWN at the suite's end — restored once via opensim-instance/ensure-running.sh, active + HTTP 404 at close); nothing downloaded, /tmp harness binaries removed; disk 55 GB at close — AT the 55 GB floor.

PENDING (honest, not faked): Qt 6 build (no Qt 6 on VM); base .so link (no C ABI export yet — this section is pure dispatch tables + style tables plus the CRT host verb, so nothing here waits on the export except the eventual Qt shell widgets consuming it and the host CRT session verb); live DesignPackShells legs (shell rendering against the real scheme + a live session, CRT toggle round-trip from the settings panel, Account Hub teleport-history + alt switching) wait on Qt 6 + the future shell UI. The §1c remainder is now COMPLETE on Linux at contract level (R1–R5 all landed). The palette-parity piece (10 new palettes + family() sets) is queued alongside. D-C353-12 (R2 predicate UNSET divergence) is queued for the R2 contract.

## Mirror cycle 354 (Dec 9, 2026) — D261 follow-ups: NotecardEncoder + locomotion feed

Target: D261 follow-ups from Android a60b1d1c (v2.0.0.106), remote Android head d7557524, parent cea65f1af32c09f2a428309244150adcc2b96224 — the NotecardEncoder contract (PresenceAndAo.kt:433–454, encode-only, zero call sites on Android) + the locomotion snapshot feed (ViewerSession.kt setMovement :5912–5955 + followOwnAvatar :5965–5990) that fills the cycle-339 LpD261AoLocomotion snapshot.

Pinned from the a60b1d1c rev read directly (git show / git grep at a60b1d1c — the local Android tree HEAD 3616dcf is NOT on that line, never a working-tree grep): PresenceAndAo.kt blob 983ef37b (454 lines), ViewerSession.kt blob f43ea556 (6,022 lines), PresenceAndAoTest.kt (NotecardParser round-trip test, body "Welcome to Linkpoint!\nLine 2 — café & 3D worlds ✨\nsecondlife://Ahern/128/128/25"), inventory NotecardParser.kt (encodeLindenNotecard + extractBodyText), base-seed Wire.kt:440 (SIT_ON_GROUND = 0x20000L, read-only reference; base-seed untouched, U-67 in flight, Session 2 flag blocks base-seed ops).

Landed: C354 NotecardEncoder + locomotion-feed C ABI contract in include/linkpoint_base.h (+364 lines: LP_NOTECARD_TEXT_LENGTH_MARKER / LP_NOTECARD_FOOTER / LP_D261_AO_SIT_TRANSITION_GRACE_MS 3000 / LP_D261_AO_STAND_UP_LATCH_MS 600 / LpD261AoSitLatch; lp_notecard_encode_linden_v2 / lp_notecard_extract_linden_v2 / lp_d261_ao_feed_is_running / lp_d261_ao_feed_is_ground_sitting / lp_d261_ao_feed_build / lp_d261_ao_sit_latch_init / lp_d261_ao_sit_latch_request_sit / lp_d261_ao_sit_latch_request_stand / lp_d261_ao_sit_latch_step; decisions D-C354-1–D-C354-9); tools/c354_notecard_locomotion_harness.cpp (74 checks) + stub extension (+276 lines, pure companions computed FOR REAL, ZERO counted session verbs); docs/C354-NOTECARD-LOCOMOTION-PARAMETERS.md (Qt 6 consumption, twin-encoder table, feed rules, vectors); CMakeLists.txt (c354_notecard_locomotion_harness target); README.md (137 harnesses / 15910 checks); docs/VERIFICATION.md (this record).

Decisions (named in the header): D-C354-1 naming — the locomotion feed keeps the D261 infix (its output type IS LpD261AoLocomotion, cycle 339) while the notecard surface uses the bare lp_notecard_* prefix (NotecardEncoder is not AO-scoped; the live upload path calls inventory NotecardParser, not the D261 engine); D-C354-2 twin encoders — PresenceAndAo NotecardEncoder normalizes \r\n and \r -> \n at encode with zero call sites, while inventory NotecardParser.encodeLindenNotecard does NOT normalize and is the LIVE one (ViewerSession.saveNotecardText :2877); the two differ ONLY on CR input, the envelope bytes are otherwise identical, and the extract companion mirrors inventory extractBodyText because that is the decode side the test exercises — do NOT "unify" them; D-C354-3 ZERO counted session verbs this cycle — the feed is pure and the notecard surface is encode + extract only; the upload verbs (saveNotecardText / ViewerAsset load) are standing base gaps and are NOT declared; D-C354-4 extract tolerance mirrors extractBodyText exactly (BOM skip, leading horizontal whitespace, no-header -> whole input cleaned, outer Text length at brace depth <= 1 only, length clamped to available bytes, trailing NULs stripped, \r\n -> \n, never an error on shape); D-C354-5 setMovement defaults — fast defaults true on Android, feed_build takes fast explicitly, no default smuggled in; strafe positive = left; D-C354-6 isSeated has TWO writers — setMovement only publishes _isSeated.value, followOwnAvatar owns it from parenting; the shell feeds is_seated from the latch step output, never from its own parenting read; the 600 ms STAND_UP latch rides sendAgentUpdate only, no symbol; D-C354-7 runActive needs movement — (fast || alwaysRun) alone never runs, turn-only input never runs; D-C354-8 NEW GAP (twin-encoder divergence, recorded not fixed) — a notecard saved from text containing a bare \r carries the \r through the live path and loses it through the pinned path; fix belongs to the Android trunk, not this contract; D-C354-9 NEW GAP (latch clock source) — the latch step takes now_ms from the caller; the Linux shell must pass the same monotonic clock it uses for the 1 s AO ticker, never wall time. Deliberately NOT landed: any upload verb (saveNotecardText / ViewerAsset load); any presence verb (cycle 343 UI; base verbs blocked on U-67/flag); a second detectSlot symbol (cycle 339) or send symbol (lp_d261_ao_send, cycle 339); a stand-up-latch send symbol; a setMovement dispatch symbol (lp_set_movement already exists); any Qt widget / Filament / renderer symbol. FORWARD/BACK: untouched — the feed reads the same movement inputs lp_set_movement already dispatches; fwd and turn stay SEPARATE in lp_movement_dispatch; no NEUTRAL-reset call site is added on this path.

Verified: c354_notecard_locomotion_harness compiles clean (g++ -std=c++17 -Wall -Wextra, zero warnings — one genuine test bug caught and fixed before the suite run: fast=1 + forward=1 detects RUN, not WALK; the WALK vector now uses fast=0/alwaysRun=0 — plus two -Wunused-function warnings on unused check helpers, removed) + runs, 74/74 [ok]; full suite TOTAL 15910 [ok] across 137 harnesses (15836 cycle-353 baseline + 74 c354 — exact; per-harness [ok] counts diffed vs scratch-c353-linux shows zero drift, only the new c354_notecard_locomotion_harness line), 0 "[FAIL]" lines anywhere, zero compile warnings, all exits 0. Run log at Linux goal hidden_files/scratch-c354-linux/run_all.log. d261_ao_harness re-run after the stub extension, counts unchanged (no drift). Local OpenSim answers on 127.0.0.1:9000 (HTTP 404 = grid listening; grid was UP at cycle start, no restore needed); nothing downloaded, /tmp harness binaries removed; disk 55 GB at close — AT the 55 GB floor.

PENDING (honest, not faked): Qt 6 build (no Qt 6 on VM); base .so link (no C ABI export yet — this section is pure encode/feed companions, so nothing here waits on the export except the eventual Qt shell widgets consuming it and the future upload verbs); live notecard + locomotion legs (save/load round-trip vs the local OpenSim, FLY/HOVER/SIT/GROUND_SIT/RUN slots triggering live from the feed, sit-latch transitions against real scene parenting) wait on the .so + Qt 6 + the Filament 3D view. D-C354-8 (twin-encoder bare-\r divergence) and D-C354-9 (latch clock source) are queued as recorded gaps.

## Mirror cycle 355 (Dec 9, 2026) — D-C350-8 palette parity: 10 new palettes + family() sets into the AppearancePicker contract

Target: D-C350-8 (mirror cycle 350's queued palette-parity piece), Android a60b1d1c (v2.0.0.106 "Linkpoint 2.0.4", LIVE), remote Android head d7557524, parent cea65f1af32c09f2a428309244150adcc2b96224. The c337 theme contract ALREADY has all 51 palettes — this piece does NOT redo it; the gap was ONLY in the C350 AppearancePicker contract (the picker's palette catalogue still pinned 41).

Pinned from the a60b1d1c blobs re-verified this cycle (git blob sha recomputed locally, all MATCH the brief's pins): Palettes.kt blob 7c14e8c395e95dce156e04ff30721f8f3140a6f2 (31,927 B, 51 palettes, 23 tokens each, all 0xFF alpha); LayoutPacks.kt blob 3d6acd3799498e0a8359a0214f93708bdc496a80 (14,455 B, 12 packs, 6 FEATURED_COMBOS); AppearancePicker.kt blob 5e08c1e3db9d14006bd766f0f0c3ff9b43d85c47. Blobs reused from goal hidden_files/scratch-c350-linux (head-*.kt), not re-fetched. Cross-checked against the c337 theme harness (in-tree ground truth): the trunk family() rule re-derived from the blob gives TERMINAL_NEON 16 / CONSOLE_AMBER 12 / METAL_JEWEL 12 / DAYLIGHT 11 with the METAL_JEWEL 12 and DAYLIGHT 11 key lists matching the header's pinned lists exactly, and the stub's 51-row palette table matches the blob on key order, light flag, and family with ZERO mismatches — no disagreement, no finding.

Landed: D-C350-8 CLOSED in include/linkpoint_base.h (C350 section: LP_APPEARANCE_PALETTE_COUNT = LP_THEME_PALETTE_COUNT = 51; D-C350-8 comment + subtitle-helper comment + deliberately-not-declared tail updated); tools/appearancepicker_harness.cpp (+234 checks: picker count 51 + subtitle at the Linux count; 10 new palettes' identity; 6 featured-combo palettes resolving with families + labels + swatch tokens; full 51-key family cross-check vs the trunk rule); docs/C350-APPEARANCEPICKER-PARAMETERS.md (D-C350-8 closed, cycle-355 section, traps + verification + pending updated); README.md (137 harnesses / 16144 checks); docs/VERIFICATION.md (this record). No stub change (pure consumption of existing lp_theme_* / lp_preset_group_* helpers); no CMake change (no new harness).

Decisions (named in the header): D-C350-8 CLOSED — palette values and family sets are consumed via the cycle-337 helpers, never re-declared in this section; the picker's own additions are the count alias and the harness cross-checks. Traps pinned: pack key `pipboy` vs palette keys `pipboy_*` (separate namespaces); `liquid_glass` is both a pack and a palette key (namespaces separate); lcars_picard pure-black bg with black on-* tokens (onpri/priC/onpriC/onsec/onbdg all 0xFF000000 — black-on-black is the trunk value, not a transcription error); pipboy_white pri (0xFFE6F2EB) vs priC (0xFF3D4F47) kept distinct; fallbacks unknown palette → `ink`, unknown pack → POLISHED (unchanged, re-pinned by the c337 harness); by_key falls back on unknown keys and still returns 0, so every "resolves" check pairs the rc with a key round-trip — the round-trip is the proof, not the rc. Deliberately NOT landed: any palette-value symbol (values live in the cycle-337 catalogue); any family() symbol (the sets are the cycle-337 tables); any Qt widget / colour / dispatch / movement / joystick symbol; any Filament / renderer symbol. FORWARD/BACK: untouched — pure style data; fwd and turn stay SEPARATE in lp_movement_dispatch; the D-C350-6 NEUTRAL-reset rule is unchanged (no new call site — no combo or tile tap is added, only the catalogue behind the existing taps grows). V-910.1 stands (LCARS chat-bar input 20/10/20/10 + feed 16/8/8/8 re-pinned as non-regression).

Verified: appearancepicker_harness compiles clean (g++ -std=c++17 -Wall -Wextra, zero warnings) + runs, 493/493 [ok] (259 cycle-350 baseline + 234 new D-C350-8 checks); full suite TOTAL 16144 [ok] across 137 harnesses (15910 cycle-354 baseline + 234 appearancepicker — exact; per-harness [ok] counts diffed vs scratch-c354-linux shows zero drift, only the appearancepicker_harness line), 0 "[FAIL]" lines anywhere, zero compile warnings, all exits 0. Run log at Linux goal hidden_files/scratch-c355-linux/run_all.log. Evidence (blob SHAs, derived partition, stub-vs-blob check) at Linux goal hidden_files/scratch-c355-linux/c355-evidence.txt. Local OpenSim answers on 127.0.0.1:9000 (HTTP 404 = grid listening; grid was UP at cycle start, no restore needed); nothing downloaded, /tmp harness binaries removed; disk 55 GB at close — AT the 55 GB floor.

PENDING (honest, not faked): Qt 6 build (no Qt 6 on VM); base .so link (no C ABI export yet — this section is pure preview/style tables plus a plain toggle struct, so nothing here waits on the export except the eventual Qt widgets consuming it and the host CRT session verb); live legs (picker rendering against the real scheme + a live session, CRT toggle round-trip, combo tap applying layout + palette with the NEUTRAL reset) wait on Qt 6 + the future appearance UI.

## Mirror cycle 356 (Dec 9, 2026) — FeaturedDesignCombo surface, VERIFY ONLY

Target: FeaturedDesignCombo surface — the 6-combo table (id/label/layout/palette) from Android trunk (a60b1d1c). VERIFY-ONLY leg: land a fix only on a real gap. iOS has no combo table at all; Linux already carries it in the picker catalogue.

Pinned from the a60b1d1c blobs re-fetched FRESH via gh_fetch.py --blob this cycle (git blob sha recomputed locally, all MATCH): LayoutPacks.kt blob 3d6acd3799498e0a8359a0214f93708bdc496a80 (14,455 B), Palettes.kt blob 7c14e8c395e95dce156e04ff30721f8f3140a6f2 (31,927 B), AppearancePicker.kt blob 5e08c1e3db9d14006bd766f0f0c3ff9b43d85c47 (42,958 B). Remote Linux head re-read fresh: still 291e917ce31470f331d512ced8ed764c1f1466ae, tree 21b9e750638510fd5bda1730b654f35357846f65 — identical to the cycle-355 landing.

Verified: all 6 combos resolve in the picker catalogue in catalogue order (id/label/layout/palette, key round-trips PLUS family/label/swatch-token checks — never rc alone); the 51-key family partition re-derived from the fresh blobs is TERMINAL_NEON 16 / CONSOLE_AMBER 12 / METAL_JEWEL 12 / DAYLIGHT 11, matching cycle 355 exactly; featured-combo palettes' families (pipboy_green TERMINAL_NEON, pipboy_amber CONSOLE_AMBER, stargate_atlantis CONSOLE_AMBER, liquid_glass DAYLIGHT, material_design_dark TERMINAL_NEON, lcars_tng CONSOLE_AMBER) match the harness table exactly; swatch tokens for pipboy_green (bg 0xFF040D06 / pri 0xFF20FF6B / sec 0xFF38E89A) and pipboy_amber (bg 0xFF100A03 / pri 0xFFFFB642 / sec 0xFFFF9642) match the fresh Palettes.kt blob exactly. Combo-apply path + D-C350-6 NEUTRAL-reset rule unchanged (git log on the header, harness, parameters doc and this file = d9220e1, zero diff since cycle 355). Traps re-pinned: pack key `pipboy` vs palette keys `pipboy_*`; `liquid_glass` is both a pack and a palette key (namespaces separate).

Decisions: none — VERIFIED-ALREADY. No gap found, nothing landed, nothing pushed, no tracking entry. Deliberately NOT touched: base-seed (U-67 in flight); D-C353-12 (R2 predicate UNSET divergence, queued for the R2 contract). FORWARD/BACK: untouched — LpMovementInput keeps fwd and turn as SEPARATE int32 fields; lp_movement_dispatch unchanged. STALE-STICK: untouched/held — D-C350-6 NEUTRAL-reset rule unchanged, no new call site. V-910.1 stands (LCARS chat-bar input 20/10/20/10 + feed 16/8/8/8 re-pinned as non-regression, both [ok]).

Verified: appearancepicker_harness compiles clean (g++ -std=c++17 -Wall -Wextra, zero warnings) + runs, 493/493 [ok]; full suite TOTAL 16144 [ok] across 137 harnesses, 0 "[FAIL]" lines anywhere, zero compile warnings, all exits 0. Per-harness [ok] counts diffed vs scratch-c355-linux/counts-c355.txt: IDENTICAL — zero changed lines. Run log at Linux goal hidden_files/scratch-c356-linux/run_all.log. Evidence (blob SHAs, derived partition, stub-vs-blob check) at Linux goal hidden_files/scratch-c356-linux/c356-evidence.txt. Local OpenSim answers on 127.0.0.1:9000 (HTTP 404 = grid listening; grid was UP at cycle start and at cycle close, no restore needed); nothing downloaded, /tmp harness binaries removed; disk 55 GB at close — AT the 55 GB floor.

PENDING (honest, not faked): Qt 6 build (no Qt 6 on VM); base .so link (no C ABI export yet — this section is pure preview/style tables plus a plain toggle struct, so nothing here waits on the export except the eventual Qt widgets consuming it and the host CRT session verb); live legs (picker rendering against the real scheme + a live session, CRT toggle round-trip, combo tap applying layout + palette with the NEUTRAL reset) wait on Qt 6 + the future appearance UI. NOTE: this record + the STATE.md cycle-356 entry are left uncommitted in the working tree (verify-only, nothing to push) — the next landing cycle carries them, per the cycle-8/9 precedent.

## Mirror cycle 357 (Dec 9, 2026) — activeContent dispatcher (the Apple mount decision), LANDED

Target: the Apple mount decision — Android's activeContent dispatcher pattern (D-MOUNT-1 adopt the dispatcher for both Apple shells; D-MOUNT-2 new RadarScreen, not a MinimapView reconciliation; D-MOUNT-3 More hub as the MORE arm; D-MOUNT-4 DesignPackShellHost through the dispatcher). Linux leg: the C ABI dispatcher surface (tab -> screen dispatch contract + mount wirings at contract level).

GAP FOUND (real, verified): cycle 353 landed the chrome -> shell dispatch (which shell frames the content) but NOT the tab -> screen dispatch (which screen IS the content) — grep over the header before this cycle found no LpTab / tab -> screen symbol anywhere. This cycle lands exactly that — the dispatcher, not the screens.

Pinned from the a60b1d1c blobs re-fetched FRESH via gh_fetch.py --blob this cycle (git blob sha recomputed locally, all MATCH): Root.kt head 18fa1635f1171abffbc2b5e452f6180025ac969a (2401 lines, 110,022 B); PeopleScreens.kt head 4f540701fcd24eb4fc0d0ec661bd0d05b0dad377 (1182 lines, 61,276 B); MoreScreens.kt head 4af3a13174960ac511ec1173c9be0203259113f9 (1294 lines, 63,386 B). Remote Linux head re-read fresh before pushing: still 291e917ce31470f331d512ced8ed764c1f1466ae (the cycle-355 landing), tree 21b9e750638510fd5bda1730b654f35357846f65 == local parent tree — no push race; see push record below.

Landed: C357 activeContent dispatcher C ABI contract in include/linkpoint_base.h (LpRootTab 6 tabs in Kotlin ordinal order + labels; LpRootScreen 6 screens incl. WORLD_VIEWPORT; lp_root_tab_label / lp_root_tab_for_ordinal / lp_active_content_screen_for_tab / lp_active_content_screen_name / lp_active_content_screen_mounted_by_dispatcher (the content-slot rule, D-C357-2); lp_active_content_zen_scaffold (WORLD && zen, D-C357-11); lp_active_content_split_cockpit (840 dp, WORLD-only, D-C357-3) + split_expand_visible (48 dp, "split_cockpit_expand"); lp_active_content_keep_world_ready (D-C357-6); lp_active_content_autopilot_banner_visible (every tab EXCEPT RADAR when !isZen, D-C357-10); lp_active_content_radar_yaw_deg (yawDeg = -toDegrees(bodyYawRadians), D-C357-4) + radar_cone_start_deg (yawDeg - 25); lp_active_content_radar_defaults (backdrop 1 / tap-teleport 1, D-C357-5); lp_active_content_more_settings_redirect; decisions D-C357-1..D-C357-12); tools/activecontent_harness.cpp (120 checks) + stub extension (pure companions computed FOR REAL; ZERO counted session verbs — every mount takes the host the shell already holds); docs/C357-ACTIVECONTENT-PARAMETERS.md (dispatcher order, content-slot rule, zen, breakpoints 680 reused / 840 own, keepWorldReady, worldViewport, per-mount host-input tables for RADAR/MORE/CHAT/PEOPLE/MAP); CMakeLists.txt (activecontent_harness target); README.md (138 harnesses / 16264 checks). This commit also carries the cycle-356 VERIFICATION.md record, which that verify-only cycle left uncommitted (cycle-8/9 precedent).

Deliberately NOT declared: no screen-internals symbol (cycles 1/343/351/352 + radar/map/chat contracts own them); no WorldScreen internals symbol (cycle 346 owns movement dispatch); no split-cockpit pane / banner / ErrorRecoveryModal / TeleportModalSheet symbol; no Qt widget / Filament / renderer symbol; no setMovement dispatch symbol. MORE mount consumes the cycle-341 label (lp_presence_account_label) and cycle-343 presence (lp_presence_status_label) — no new symbol (D-C357-7). Wide breakpoint 680 dp REUSED from cycle 353 — no new symbol (D-C357-3).

Decisions: D-C357-1 dispatcher is a pure tab -> screen table, WORLD arm is worldViewport; D-C357-2 content-slot rule (shells never mount a screen); D-C357-3 680 dp reused, 840 dp own WORLD-only predicate; D-C357-4 radar yaw minus is part of the pin, cone 50 deg / +/- 25; D-C357-5 radar toggle initials both 1; D-C357-6 keepWorldReady predicate; D-C357-7 MORE consumes 341/343; D-C357-8 forward/back untouched; D-C357-9 V-910.1 stands; D-C357-10 banners dispatcher-owned, auto-pilot banner hidden on RADAR; D-C357-11 zen scaffold iff WORLD && zen; D-C357-12 fixed buffers are the ABI bound.

FORWARD/BACK: untouched — LpMovementInput keeps fwd and turn as SEPARATE int32 fields; lp_movement_dispatch unchanged; grep over the activeContent body + the three blobs for setMovement / dispatch / joystick returns zero movement-dispatch hits. STALE-STICK: untouched/held — D-C350-6 NEUTRAL-reset rule restated, not re-landed; this piece adds no style-change call site. V-910.1 STANDS — LCARS chat-bar input 20/10/20/10 + feed 16/8/8/8 re-pinned as non-regression, all [ok].

Verified: activecontent_harness compiles clean (g++ -std=c++17 -Wall -Wextra, zero warnings) + runs, 120/120 [ok]; full suite TOTAL 16264 [ok] across 138 harnesses (16144 cycle-356 baseline + 120 new — exact), 0 "[FAIL]" lines anywhere, zero compile warnings, all exits 0. Per-harness [ok] counts diffed vs scratch-c356-linux/counts-c356.txt: only the added activecontent_harness line — zero drift on all 137 prior harnesses. Run log at Linux goal hidden_files/scratch-c357-linux/run_all.log. Evidence (blob SHAs, source pins, gap proof) at Linux goal hidden_files/scratch-c357-linux/c357-evidence.txt. Local OpenSim answers on 127.0.0.1:9000 (HTTP 404 = grid listening; grid was UP at cycle start and at cycle close, no restore needed); nothing downloaded, /tmp harness binaries removed; disk 55 GB at start, 56 GB at close — AT/above the 55 GB floor.

Push record: local commit 40e2a85 (tree 5541ddde), pushed to Kaleaon/linkpoint-linux main as e62709d43d07f8e94ea2e4994350a0f4bb8ca263 (remote tree 5541ddde == local tree, verified; remote head read fresh before pushing was still 291e917c, tree 21b9e750 == local parent tree — no push race; ref PATCHed, no 422; remote head re-read after = e62709d4, parent = 291e917c).

PENDING (honest, not faked): Qt 6 build (no Qt 6 on VM); base .so link (no C ABI export yet — this section is pure dispatch tables, so nothing here waits on the export except the eventual Qt widgets consuming it); live legs (tab swaps preserving screen state, split cockpit at 840 dp, keep-world-ready behind non-WORLD tabs, radar yaw cone vs a live session) wait on Qt 6 + the future shell UI. D-C353-12 (R2 predicate UNSET divergence) is still queued for the R2 contract, untouched by this piece.

## Mirror cycle 358 (Dec 9, 2026) — LoginScreen NavChrome headers + form containers + CRT mount, LANDED
Landed: C358 LoginScreen NavChrome header/container/CRT-mount C ABI contract in include/linkpoint_base.h (LpLoginPackKind 4 new-pack kinds + NONE for legacy; LpLoginColorRole 10-role per-section enum on the LpMoreColorRole precedent — carries PRIMARY_CONTAINER / ON_PRIMARY_CONTAINER, which LpNavChromeColorRole lacks; LpLoginHeader title/badge/divider/chevron-strip/pill geometry + testTag; LpLoginContainer corner/border/surface/content/padding + inner spacing 12 dp; lp_login_pack_kind_for_chrome / lp_login_header_for_pack / lp_login_container_for_pack / lp_login_crt_overlay_enabled (Pip-Boy-only + crt==1, same one-rule predicate as lp_designpackshells_crt_overlay_active); decisions D-C358-1–D-C358-10); tools/loginheader_harness.cpp (204 checks) + stub extension (pure companions computed FOR REAL; ZERO counted session verbs); docs/C358-LOGINHEADER-PARAMETERS.md (Qt 6 consumption, full tables, traps); CMakeLists.txt (loginheader_harness target); README.md (139 harnesses / 16468 checks). This commit also carries the cycle-357 VERIFICATION.md push record, which that cycle left uncommitted (cycle-8/9 precedent).

FORWARD/BACK: untouched — LpMovementInput keeps fwd and turn as SEPARATE int32 fields; lp_movement_dispatch unchanged; grep over LoginScreen-head.kt for setMovement / lp_movement / joystick returns zero hits. STALE-STICK: untouched/held — D-C350-6 NEUTRAL-reset rule restated, not re-landed; this piece adds no style-change call site, so no reset is owed. V-910.1 STANDS — LCARS chat-bar input 20/10/20/10 + feed 16/8/8/8 re-pinned as non-regression, all [ok].

Verified: loginheader_harness compiles clean (g++ -std=c++17 -Wall -Wextra, zero warnings) + runs, 204/204 [ok]; full suite TOTAL 16468 [ok] across 139 harnesses (16264 cycle-357 baseline + 204 new — exact), 0 "[FAIL]" lines anywhere, zero compile warnings, all exits 0. Per-harness [ok] counts diffed vs scratch-c357-linux/counts-c357.txt: only the added loginheader_harness line — zero drift on all 138 prior harnesses. Run log at Linux goal hidden_files/scratch-c358-linux/run_all.log. Evidence (blob SHAs, source pins, gap proof) at Linux goal hidden_files/scratch-c358-linux/c358-evidence.txt. Local OpenSim answers on 127.0.0.1:9000 (HTTP 404 = grid listening; grid was UP at cycle start and at cycle close, no restore needed); nothing downloaded, /tmp harness binaries removed; disk 56 GB at start, 56 GB at close — above the 55 GB floor.

PENDING (honest, not faked): Qt 6 build (no Qt 6 on VM); base .so link (no C ABI export yet — this section is pure header/container geometry, so nothing here waits on the export except the eventual Qt widgets consuming it); live legs (header / container / CRT mount rendered in the real Qt login dialog vs a live session) wait on Qt 6 + the future shell UI. D-C353-12 (R2 predicate UNSET divergence) is still queued for the R2 contract, untouched by this piece.

Push record: local commit c3f33dad (tree e9ac8cb7), pushed to Kaleaon/linkpoint-linux main as 7d77a88e1066b6bf495ce8a40fb87da7cd2c1507 (remote tree e9ac8cb7 == local tree, verified; remote head read fresh before pushing was still e62709d4, tree 5541ddde == local parent tree — no push race; ref PATCHed, no 422 on the first attempt; remote head re-read after = 7d77a88e, parent = e62709d4).

## Mirror cycle 369 (Dec 9, 2026) — Materials / renderer half: depth culling + sky-dome clipping, LANDED
Target: Android 2.0.5 landing 853f4c00 'feat(materials): enable depth culling and correct sky dome clipping' (full sha 853f4c00de4f3b547d96b8634549550af847167a, parent d7557524; remote Android main fe51689d is a README-only marker on top; v2.0.0.107 LIVE). Verified via the GitHub API this cycle (STATUS 200, message + tree 8696df3c match). This cycle mirrors ONLY the MATERIALS/RENDERER half (14 files); the UI-shell half (ClassicAppShells / LiquidGlassShaders / SkinNativeControls + UI deltas, incl. the "glass effects state configuration in ViewerHost" named in the commit message) is cycle 370 — NOT touched here.

Landed: C369 materials/renderer C ABI contract in include/linkpoint_base.h (LpFilamentRenderPolicy resolvers lp_render_policy_resolve_post_process / lp_render_policy_resolve_view_fog / lp_render_policy_dynamic_resolution_enabled / lp_render_policy_god_rays_strength / lp_render_policy_sky_aurora_strength + constants REVERSED_Z_FAR_PLANE_NDC 0.0, MAX_BLOOM_HIGHLIGHT_CLAMP 4.0, MAX_FILAMENT_BLOOM_STRENGTH 0.28, MAX_FILAMENT_GOD_RAYS_STRENGTH 0.45; LpRenderDebugFilter six toggles + defaults 1/1/1/1/0/1; LpRenderPipelineTelemetry 15 fields; LpSkyDome 1050 m dome, CAMERA_FAR 1100 m, reversed-Z far plane, depthCulling, discard thresholds, premultiplied-alpha cloud rule, god-rays retune numbers; LpEnvironmentLayerVisibility showCloudsAndStars + showGodRays gate; decisions D-C369-1–D-C369-10); tools/materials_harness.cpp (223 checks) + stub extension (pure resolvers computed FOR REAL; NO session verb in this cycle — the applied plans + renderer flags are shell-side Filament state, D-C369-1); docs/C369-MATERIALS-PARAMETERS.md (Filament consumption, renderer remainder specified not built, must-not-copy rules); CMakeLists.txt (materials_harness target); README.md (140 harnesses / 16691 checks).

Deliberately NOT declared: no Filament material / entity / compile symbol, no MobileMaterialCompiler symbol (filamat-android compile path is Android-only; the .mat sources are NOT copied into this repo — the Linux Filament materials are a later chunk, D-C369-6); no glass-effects / ViewerHost symbol (cycle 370, D-C369-7); no view-fog fogHeightFalloff parameter (the policy never reads it, D-C369-9); no isFiltered symbol (the six toggles EXTEND the predicate; the pre-existing toggles are owned by other cycles, D-C369-8). Traps pinned: SAFE bloom levels is 3, NOT the glow resolve's 4; ON-plan bloom resolution is 384, NOT the glow buffer's 512; resolveGodRaysStrength's showSky is the FOLDED visibility; GLES telemetry actives do NOT depend on glowOn; the old syncAuroraFog signature hash is gone (the plan IS the change detector); Materials.kt falls back to load() when the mobile compile returns null.

FORWARD/BACK: untouched — no setMovement / lp_movement / joystick symbol in any file this cycle adds or changes (the only 3 grep hits are the harness header comment stating exactly that); LpMovementInput keeps fwd and turn as SEPARATE int32 fields; no movement state is read or written. STALE-STICK: untouched — this piece adds no joystick state and no style-change call site.

Verified: materials_harness compiles clean (g++ -std=c++17 -Wall -Wextra, zero warnings) + runs, 223/223 [ok]; full suite TOTAL 16691 [ok] across 140 harnesses (16468 cycle-358 baseline + 223 new — exact), 0 "[FAIL]" lines anywhere, zero compile warnings, all exits 0. Per-harness [ok] counts diffed vs scratch-c358-linux/counts-c358.txt: only the added materials_harness line — zero drift on all 139 prior harnesses. COUNTING NOTE: the first tally read 16393 because the run loop's anchored "  [ok]" grep misses i18n_catalogue_harness ("[ok] ..." at column 0) and pipeline_harness (" [ok] ..." one space); recounted unanchored, both match their c358 values exactly (48 / 250) — a counting artifact, not a regression (same class as the AGENTS.md harness-counting lesson). Run log at Linux goal hidden_files/scratch-c369-linux/run_all.log. Evidence (commit verification, gap proof, grep evidence) at Linux goal hidden_files/scratch-c369-linux/c369-evidence.txt. Local OpenSim answers on 127.0.0.1:9000 (HTTP 404 = grid listening; grid was UP at cycle start and at cycle close, no restore needed); nothing downloaded, /tmp harness binaries removed; disk 55 GB at start, 55 GB at close — AT the 55 GB floor.

PENDING (honest, not faked): Qt 6 build (no Qt 6 on VM); base .so link (no C ABI export yet — this section is pure policy resolvers, so nothing here waits on the export except the eventual Filament renderer consuming it and the live legs); live legs (dome occlusion vs scripted foreground geometry, cloud premultiply, god-rays retune, view-fog ON leg, telemetry section in a real diagnostics snapshot) wait on the .so + the Filament 3D view; Linux Filament .mat sources + compile/load path is a later chunk (D-C369-6); cycle 370 is the UI-shell half of 853f4c00. D-C353-12 (R2 predicate UNSET divergence) is still queued for the R2 contract, untouched by this piece.

Push record: local commit a34152b (tree dd7a4d94), pushed to Kaleaon/linkpoint-linux main as 78e8ff403009dc34e04fff5e05f864041be3110d (remote tree dd7a4d948c23077a7d03917c3afb5dba88afbb14 == local tree, verified; remote head read fresh before pushing was still 835699b3, tree 3fa65ef3 == local parent tree — no push race; ref PATCHed, no 422 on the first attempt; remote head re-read after = 78e8ff40, parent = 835699b3).

## Mirror cycle 370 (Dec 9, 2026) — Theme-data half: 5 palettes, 5 packs, glass toggle, LANDED
Target: Android 2.0.5 landing 853f4c00 'feat(materials): enable depth culling and correct sky dome clipping' (full sha 853f4c00de4f3b547d96b8634549550af847167a, parent d7557524; remote Android main fe51689d is a README-only marker on top; v2.0.0.107 LIVE). Verified via the GitHub API this cycle (STATUS 200, message + tree 8696df3c match). Five files fetched via gh.py contents API and SHA-1 verified (all MATCH): Palettes.kt blob 7fd57fc7, LayoutPacks.kt 7921add3, Theme.kt 608993a4, Prefs.kt 7133f9e7, ThemeAndLayoutTest.kt 8cf6a168. This cycle mirrors ONLY the THEME-DATA piece of the UI-shell half (Palettes.kt +5, LayoutPacks.kt +5 packs / +5 NavChrome / supportsGlassEffects(), Prefs.kt glass toggle, Theme.kt glass param, ThemeAndLayoutTest count deltas). Cycle 369 landed the materials/renderer half of the same commit (remote c1be766e).

Landed: C370 theme-data C ABI contract in include/linkpoint_base.h (counts 17 packs / 56 palettes / 952 combinations — exactly Android's; glass key LP_THEME_PREFS_GLASS_EFFECTS_KEY + default LP_THEME_GLASS_EFFECTS_DEFAULT = 1; NavChrome +5 values WINAMP_CLASSIC, WIN95_CLASSIC, FRUTIGER_AERO, PSP_XMB, MAC_AQUA (13–17); pure predicate lp_nav_chrome_supports_glass_effects (1 for LIQUID_GLASS, FRUTIGER_AERO, MAC_AQUA, ORBITAL_HUD, BOTTOM_DOCK, PSP_XMB); LP_APPEARANCE_FEATURED_COMBO_COUNT 6 → 12; LP_PRESET_GROUP_COUNT_* 16/12/12/11 → 17/13/13/13; decisions D-C370-1–D-C370-10); tools/linkpoint_base_stub.cpp (frutiger_aero merged at index 2; 4 layout rows + 5 palette-def rows + 5 token rows appended; glass predicate implemented; kFeaturedCombos reordered to head order + 6 new; FNV-1a 64 over all 1288 token values 0x9E31326531A9496B — first 51 still hash to the cycle-337 value 0x63492BFF2B08B4F0, validating the parser); tools/c370_theme_harness.cpp (NEW, 301 checks: 5 palettes × 23 tokens, 4 appended packs, frutiger merge, 12 combos, pri bars 14.49/11.48/11.43/9.09/5.58, groups 17/13/13/13, daylight ⟺ light over 56, glass predicate/key/default, resolver-gap pins); count pins updated in layout_theme_harness.cpp, c337_theme_harness.cpp, d206_palette_harness.cpp, d220_palette_harness.cpp, preset_groups_harness.cpp, appearancepicker_harness.cpp (51 → 56, 13 → 17, 663 → 952; combos 6 → 12 in head order); CMakeLists.txt (c370_theme_harness target); docs/C370-THEME-PARAMETERS.md (Linux parameters: resizable desktop window, keyboard-first, XDG config ~/.config/linkpoint/, glass toggle in Preferences, theme.json glass_effects_enabled key; frutiger merge + 12-vs-10 divergence; resolver gap; design-gated list); README.md (141 harnesses / 17180 checks).

Deliberately NOT declared: no ClassicAppShells / LiquidGlassShaders / SkinNativeControls symbol and no screen-delta symbol (DesignPackShells, LoginScreen, MoreScreens, PeopleScreens, Root, SettingsThemeStyle, WorldChatBar, WorldDiagnosticsPanel, AccessibleControls, ThemedToolChrome, AdaptiveSplitCockpit, ViewerHost) — DESIGN-GATED, no design contract exists, design lands first per Joe's rule (D-C370-8: the 6 navchrome validity functions and all 33 switch(chrome) sites are untouched; resolvers return LP_INVALID_ARGUMENT for chromes 13..17 and the pack table carries the chrome values as data only — inventing per-chrome values would fake the ThemedToolChrome port). No session verb for glass (D-C370-5: pure data + default only; the shell owns the persisted bit). The LIQUID_GLASS subtitle change is recorded in the parameters doc only — no C symbol carries subtitles. No base-seed change (U-67 in flight).

FORWARD/BACK: untouched — zero added movement lines in the whole diff (git diff | grep '^+' | grep -ci 'setMovement|lp_movement|joystick|move_forward|moveForward|MOVE_FORWARD' = 0). No setMovement / lp_movement / joystick symbol in any file this cycle adds or changes. STALE-STICK: untouched — this piece adds no joystick state and no style-change call site.

Verified: c370_theme_harness compiles clean (g++ -std=c++17 -Wall -Wextra, zero warnings) + runs, 301/301 [ok]; full suite TOTAL 17180 [ok] across 141 harnesses (16691 cycle-369 baseline + 301 new + 84 appearancepicker + 104 layout_theme — exact), 0 "[FAIL]" lines anywhere, zero compile warnings, all exits 0. Per-harness [ok] counts diffed vs scratch-c369-linux/counts-c369.txt: ONLY appearancepicker 493 → 577, layout_theme 785 → 889, and the new c370_theme_harness line — zero drift on all other 138 harnesses. COUNTING NOTE: the first full-suite tally read 16844 with worldscreen_dispatch + xr_seam "failed" — a /tmp artifact, not a regression: the loop wrote 141 .o + 141 binaries into /tmp (512 MB tmpfs) and the last two links failed "No space left on device"; after cleaning /tmp both re-ran clean at exactly their c369 values (125 / 211). Run log at Linux goal hidden_files/scratch-c370-linux/run_all.log. Evidence at Linux goal hidden_files/scratch-c370-linux/c370-evidence.txt. Local OpenSim answers on 127.0.0.1:9000 (HTTP 404 = grid listening; grid was UP at cycle start and at cycle close, no restore needed); nothing downloaded, /tmp harness binaries removed; disk 55 GB at start, 55 GB at close — AT the 55 GB floor.

PENDING (honest, not faked): Qt 6 build (no Qt 6 on VM); base .so link (no C ABI export yet — this section is pure data + pure predicate, so nothing here waits on the export except the eventual Qt/Filament consumption and the live legs); live legs (glass toggle in Preferences, theme.json persistence, frutiger_aero render check against the 12/18 design pin); design-gated UI-shell half (ClassicAppShells / LiquidGlassShaders / SkinNativeControls + screen deltas) with the navchrome-resolver extension to 17 chromes.

Push record: local commit 67bd35f6 (tree 9fe1d6cb), pushed to Kaleaon/linkpoint-linux main as bbe80575771d1736d0e792d785c8a755fa5a624f (remote tree 9fe1d6cbf374d378ad0b74d8706548d9af5c2218 == local tree, verified; remote head read fresh before pushing was still c1be766e, tree b8738f2fef7edc63d30eca7e6b440b5dafb09611 == local parent tree — no push race; ref updated in the same api_push_generic run, no 422; remote head re-read after = bbe80575; blob trees identical, 301 files, both new files present).

## Mirror cycle 414 (Dec 10, 2026) — Sky elements to world vertex domain, LANDED
Target: Android 96331384cc0617617a6f7446fd00bb86f71b55bb 'refactor(materials): switch sky elements to world vertex domain' (parent fe51689d, 34 files). Read at that ref via the GitHub connector: FilamentRenderPolicy.kt (blob 13b2ddd3), FilamentAtmosphereMaterialsTest.kt (blob 98087758), code search over the .mat assets (sky/clouds/stars/aurora_sky/god_rays world domain; materials/ source copies still device — assets are the pinned copies).

Landed: C414 contract in include/linkpoint_base.h (LpVertexDomain; five nested camera-centred dome layers sky 1060/stars 1050/aurora 1050/clouds 1040/god_rays 1030 inside CAMERA_FAR 1100, priorities 0/1/1/2/7, depthCulling on/depthWrite off; lp_sky_dome_layer_count/layer/vertex; cloud Z-up + water UV literals; pure resolvers shouldRunRefractionPass, resolveSunCascadeCount, resolveShadowMapMaxSize, selectCascadeSplitPositions, shouldRunSceneSync, particle readiness/scale/near-fade; decisions D-C414-1–D-C414-5); tools/sky_world_domain_harness.cpp (152 checks) + stub extension (pure, computed FOR REAL, NO session verb); docs/C414-SKY-WORLD-DOMAIN-PARAMETERS.md; CMakeLists.txt target; README.md (142 harnesses / 17332 checks). Supersedes cycle-369 single-dome reading: LP_SKY_DOME_RADIUS_M 1050 is now the stars/aurora shell.

Deliberately NOT declared: no .mat source copy, no Filament material/entity/compile symbol, no MobileMaterialCompiler symbol (D-C414-1/D-C369-6); CameraRig/renderer/environment/terrain/particles file deltas not mirrored — diffs not read this cycle, catch-up (D-C414-5); no blending field on the layer table (aurora mode unread, D-C414-3). FORWARD/BACK untouched: no movement symbol added.

Verified: sky_world_domain_harness 152/152 [ok]; full suite TOTAL 17332 [ok] across 142 harnesses (17180 cycle-370 baseline + 152 new — exact), 0 [FAIL], zero compile warnings (stub compiled once, shared object), all exits 0. Counts at Linux goal hidden_files/scratch-c414-linux/counts-c414.txt, run log alongside. Nothing downloaded; disk 55 GB at start — AT the floor.

Push record (cycle 414): local commit 50db47a731f2bf5841ff9ebc7a943d463538fa00 (tree 5d6c21e8f95c879b15f00fde5319a76e6d153d68), pushed to Kaleaon/linkpoint-linux main as bc55139f2f97d83352b766c1c7a20ab1b8bfc208 (remote tree == local tree, verified by api_push_linkpoint_linux.py; remote head read fresh before pushing was e192f0ccf30efaa9ace5b3e9793988fca4354536, its tree db8255d7 == local parent tree — no push race; ref PATCHed after the expected create-ref 422; remote head re-read after = bc55139f).

## Mirror cycle 415 (Dec 10, 2026) — CameraRig coupling, LANDED
Target: CameraRig chunk of Android 96331384cc0617617a6f7446fd00bb86f71b55bb (parent fe51689d): core scene/CameraRig.kt +313/-25 (blob da8e7a23) + new core CameraRigCouplingTest.kt +233 (blob c0ed596d), both read at that exact ref via gh.py (GH_LIMIT=1000000, uppercase GET). Closes the CameraRig part of D-C414-5 catch-up.

Landed: C415 contract in include/linkpoint_base.h (contract-local LpCameraRigMode Follow/Mouselook/Free Orbit/Camera Pan + couples predicate; LpCameraRigState with locked_yaw_offset; snap preset table Behind/Shoulder/Front/Left/Right/Overhead + custom CameraSnapAngle capture/serialize/parse; pure orbit/drag/pan/zoom/enter/toggle/cycle/snap/reset transitions; avatarHeadingForMovement; resolveMovementStep dispatch decision with 0.02/0.03 thresholds, turn +/-1, settle tick; resolveMono; decisions D-C415-1-D-C415-5); tools/camera_rig_coupling_harness.cpp (166 checks transcribing the trunk test's four cases + zoom guard/cycle order/wrap [-PI,PI) edges) + stub extension (pure, computed FOR REAL, NO session/movement verb); docs/C415-CAMERA-RIG-COUPLING-PARAMETERS.md; CMakeLists.txt target; README.md (143 harnesses / 17498 checks).

Deliberately NOT declared: WorldRenderer/EnvironmentRenderer/Terrain/Particles/WorldScreen deltas of 96331384 (catch-up); stereo/cubemap/bookmark surfaces beyond the bookmark clearing recorded in the parameters doc (D-C415-5); no movement-dispatch verb — the shell owns dispatch.

Verified: camera_rig_coupling_harness 166/166 [ok]; full suite TOTAL 17498 [ok] across 143 harnesses (17332 cycle-414 baseline + 166 new — exact), 0 [FAIL], zero compile warnings (stub compiled once, shared object), all exits 0. Counts at Linux goal hidden_files/scratch-c415-linux/counts-c415.txt. Nothing downloaded; disk 54 GB — BELOW the 55 GB floor, source-only, own intermediates cleaned.

PENDING (honest, not faked): Qt 6 build (no Qt 6 on VM); base .so link; live leg (viewport drag/wheel driving Follow vs camera-only modes against a region) waits on the Qt/Filament view.

Push record (cycle 415): local commit fe17b7b07e526d82b47a1ab320751ccdf9a47620 (tree 0b82b17c40a96c77cf42b1059366c07b14a8aebd), pushed to Kaleaon/linkpoint-linux main as 1392475576fb44e85a9bbefa02d588b0a9e8c31e (remote tree == local tree, verified by api_push_linkpoint_linux.py; remote head read fresh before pushing was 8c6a94de54ec95abba924c625a37125fa501f0ab, its tree 6769bea1 == local parent tree — no push race; ref PATCHed after the expected create-ref 422; remote head + 7-file list re-read after = 13924755).

## Mirror cycle 416 (Dec 10, 2026) — Compact render-stats HUD toggle, LANDED
Target: Android b3e3f113104f62e5b53bcc1937bfb9afa1f5defe (parent 087c87c7828c103804ec9d6898d4cdfacf542079) 'feat(viewer): add compact render stats HUD toggle to World Tools', 6 files (ViewerHost.kt +8, Prefs.kt +5, DeveloperSettingsScreen.kt +2/-2, WorldScreen.kt +32/-4, DeclutterUiContractTest.kt +2, DeveloperSettingsTest.kt +6/-1), commit diff read via gh.py (GH_LIMIT=1000000, uppercase GET).

Landed: C416 contract in include/linkpoint_base.h (Prefs show_render_stats key/default OFF + performance_monitor_enabled sibling; ids world_render_stats_overlay / world_stats_toggle_chip; strip alpha 0.78, padding 8x5, chip min height 48, Speed icon; World Tools subtitle; LpRenderStatsHudMode precedence perf > compact > none — the else-if(showRenderStats) gate; lp_render_stats_visible = show||perf; chip label/content-description resolvers; resolved one-click toggle action — visible clears showRenderStats always and perf monitor only if on, hidden sets showRenderStats only; breadcrumb settings/"Render stats HUD shown|hidden"; DeveloperSettings perf subtitle/summary copy both branches; cull suffix; decisions D-C416-1-D-C416-5); tools/render_stats_hud_harness.cpp (78 checks transcribing the diff + both trunk test files) + stub extension (pure, computed FOR REAL, NO persistence/session verb); docs/C416-RENDER-STATS-HUD-PARAMETERS.md; CMakeLists.txt target; README.md (144 harnesses / 17576 checks).

Deliberately NOT declared: strip live stat fields beyond the cull suffix (pre-existing strip body, unchanged except gate + testTag); any Filament/GLES renderer symbol; keyboard shortcut/menu entry (none on trunk, D-C416-5). Strings pinned verbatim incl. "OpenGL ES" content descriptions despite Linux Filament/Vulkan (D-C416-4, design/i18n call). FORWARD/BACK untouched: LpMovementInput fwd/turn separate, re-pinned in harness.

Verified: render_stats_hud_harness 78/78 [ok]; full suite TOTAL 17576 [ok] across 144 harnesses (17498 cycle-415 baseline + 78 new — exact), 0 [FAIL], zero compile warnings (stub compiled once, shared object), all exits 0, unanchored [ok] grep. Counts at Linux goal hidden_files/scratch-c416-linux/counts-c416.txt. Nothing downloaded; disk 55 GB at start — AT the floor.

PENDING (honest, not faked): Qt 6 build (no Qt 6 on VM); base .so link; live leg (Stats chip toggling the strip over the Filament viewport, persistence round-trip in XDG config) waits on the Qt/Filament view.

Push record (cycle 416): local commit 79270880c756bd374acc466d1246b65df9239692 (tree 3cd7d8da69ed156dbf9876fb9f2718d82266a3fc), pushed to Kaleaon/linkpoint-linux main as bfc08b99bd9db423008307ea18e7e6475efa8770 (remote tree == local tree, verified by api_push_linkpoint_linux.py; remote head read fresh before pushing was 5f45d75f0dbbaaf3fdefe23fad79a16508d79e0c, its tree 813a7089 == local parent tree — no push race; ref PATCHed after the expected create-ref 422; remote commit + 7-file list re-read after = bfc08b99).

## Mirror cycle 417 (Dec 10, 2026) — CinematicLook core contract, LANDED
Target: Android 087c87c7828c103804ec9d6898d4cdfacf542079 (parent of cycle 416's b3e3f113) CinematicLook core contract, values as briefed by the mirror coordinator: PhotoLookFilter presets + verbatim labels, ToneMapperCurve, StudioBackdropMode, defaults, resolve clamps/CoC/active thresholds.

Landed: C417 contract in include/linkpoint_base.h (LpPhotoLookFilter 6 presets exposure/contrast/saturation/temperature + labels Neutral/Golden Film/Noir B&W/Cyber Neon/Pastel Dream/Arctic Frost; LpToneMapperCurve NEUTRAL/ACES/FILMIC/LINEAR; LpStudioBackdropMode WORLD/STUDIO_BLACK/STUDIO_WHITE/CHROMA_GREEN/SOFT_SLATE enabled+RGB; LpCinematicLook defaults Neutral/Neutral/0/1/1/0/DOF off/4.0 m/f2.8/isolate off/WORLD; lp_cinematic_look_resolve — exposure+temperature offsets add, contrast+saturation multipliers multiply, clamps exposure +-2.5, contrast 0.4-2, saturation 0-2, temperature +-1, focus 0.5-120, f-stop 1.4-16, coc=clamp(2.8/fStop,0.18,2.2), grade_active strict >0.02 deltas, backdrop_active = isolate && backdrop.enabled; decisions D-C417-1-D-C417-6); tools/cinematic_look_harness.cpp (161 checks) + stub extension (pure, computed FOR REAL, NO persistence/session verb); docs/C417-CINEMATIC-LOOK-PARAMETERS.md; CMakeLists.txt target; README.md (145 harnesses / 17737 checks).

Deliberately NOT declared: any Filament post-processing/material symbol or renderer call site; curve/backdrop display strings (not in the contract — enum-name resolvers only, D-C417-5); keyboard shortcut/menu entry (none in the contract, D-C417-6); photo capture/export behaviour. FORWARD/BACK untouched: LpMovementInput fwd/turn separate, re-pinned in harness.

Verified: cinematic_look_harness 161/161 [ok]; full suite TOTAL 17737 [ok] across 145 harnesses (17576 cycle-416 baseline + 161 new — exact), 0 [FAIL], zero compile warnings (stub compiled once, shared object), all exits 0, unanchored [ok] grep, per-harness counts diffed vs cycle 416 — no drift. Counts at Linux goal hidden_files/scratch-c417-linux/counts-c417.txt. Nothing downloaded; disk 68 GB at start.

PENDING (honest, not faked): Qt 6 build (no Qt 6 on VM); base .so link; live leg (photo-studio panel driving Filament/Vulkan grade, DOF and backdrop over a region) waits on the Qt/Filament view.

Push record (cycle 417): local commit b52db418730c693d66f175bad0f359da70c7f6cf (tree 718c27907771eaba5ff79549a3ecc2b1887cd49c), pushed to Kaleaon/linkpoint-linux main as d5849777d819639a9306d883a6ca29d50889efec (remote tree == local tree, verified by api_push_linkpoint_linux.py; remote head read fresh before pushing was b1a48e3658427a51d9cbb3aee98a4579169e525c, its tree 072f8f72 == local parent tree — no push race; ref PATCHed after the expected create-ref 422; remote head + 7-file list re-read after = d5849777).

## Mirror cycle 418 (Dec 10, 2026) — MFA hardening, LANDED
Target: Android PR64 e46dd861 MFA hardening, contract as briefed by the mirror coordinator: sanitizeMfaToken, failure reason->error_code fallback, mfa_hash trimmed-empty->null, rejectedCode, remember=false hash clear, MFA field visibility + input filter + canSubmit gate, account-change clearing, "Verify & Log in" label.

Landed: C418 contract in include/linkpoint_base.h (lp_mfa_sanitize_token strips whitespace + U+00A0/U+2007/U+202F and '-' + U+2010-U+2015/U+2212, cap 32 kept codepoints; lp_mfa_filter_input alnum/space/dash cap 32; lp_mfa_failure_reason fallback; lp_mfa_normalize_hash; lp_mfa_rejected_code = code mfa_failed OR reason mfa_failure OR raw token non-empty; lp_mfa_remember_resolve clear on remember=false; lp_mfa_field_visible NeedsMfa OR agni/aditi OR input non-empty; lp_mfa_can_submit blockers Working/blank name/empty password/no-ToS/custom-start-no-dest/NeedsMfa-sanitized-empty; lp_mfa_account_change_resolve clears MFA+prompt, error = rejected && sanitized empty; lp_mfa_submit_label "Verify & Log in"; decisions D-C418-1-D-C418-6); tools/mfa_hardening_harness.cpp (126 checks incl. NBSP/figure/narrow-space, en-dash, all U+2010-U+2015, U+2212, invalid/overlong UTF-8 vectors) + stub extension (UTF-8 codepoint decode/encode computed FOR REAL, NO session/persistence verb); docs/C418-MFA-HARDENING-PARAMETERS.md; CMakeLists.txt target; README.md (146 harnesses / 17863 checks).

Deliberately NOT declared: any session/login-attempt or credential-storage symbol (D-C418-1); keyboard shortcut/menu entry (none in the contract, D-C418-6). FORWARD/BACK untouched: no movement symbol added.

Verified: mfa_hardening_harness 126/126 [ok]; full suite TOTAL 17863 [ok] across 146 harnesses (17737 cycle-417 baseline + 126 new — exact), 0 [FAIL], zero compile warnings (stub compiled once, shared object), all exits 0, unanchored [ok] grep, per-harness counts diffed vs cycle 417 — no drift. Counts at Linux goal hidden_files/scratch-c418-linux/counts-c418.txt. Nothing downloaded; disk 68 GB at start.

PENDING (honest, not faked): Qt 6 build (no Qt 6 on VM); base .so link; live leg (MFA field in the Qt login dialog against agni/aditi) waits on the Qt view + a live account.

Push record (cycle 418): local commit 0baf37c8421ce7255a58642ac99f9b1d602d7e27 (tree e8dfe186be7eda0c7773eadc2146d91409fe8c01), pushed to Kaleaon/linkpoint-linux main as f4249f37edf1fba13551dbf8ec7449f4edddf2d3 (remote tree == local tree, verified by api_push_linkpoint_linux.py; remote head read fresh before pushing was e91ea908a3d41c4b70cc282f36a7b10c7b08b18b, its tree fb549abe == local parent tree — no push race; ref PATCHed after the expected create-ref 422; remote head re-read after = f4249f37).

## Mirror cycle 419 (Dec 10, 2026) — WebRTC voice parity, LANDED
Target: Android PR62 facb66d0baece797122de45c96032a6c70a7b6b4 "WebRTC voice parity: TURN config, 10 Hz spatial poses, auto-rejoin, and reactive mute" (13 files +696/-93, in Android main 5959400e), read exact via the PAT route (gh.py GET commit, GH_LIMIT=1000000).

Landed: C419 contract in include/linkpoint_base.h (TURN cache + updateIceServers before remote SDP, gather-continually RTC config, one-shot ICE retry guard; 100 ms/10 Hz spatial poses, GlobalPos.fromRegionHandle + Heading.fromYaw/fromForward exact math, speaker fallback chain, Ears-at-Camera listener, unchanged-frame dedupe; spatial auto-rejoin intent across region crossings and parcel changes, Multiagent preservation, stale-generation discard, disabled-parcel leave-preserving, parcel id 0 -> -1; reactive microphoneMuted with moderator-mute-sets / moderator-unmute-never-unmutes, listen-only and permission-denied start muted; live voice-processing goog* constraints and mic-track swap dispose rules; decisions D-C419-1-D-C419-6); tools/voice_parity_harness.cpp (186 checks transcribing PR62 + its VoiceSessionTest additions) + stub extension (pure policy resolvers computed FOR REAL, NO session/peer/audio verb); docs/C419-VOICE-PARITY-PARAMETERS.md; CMakeLists.txt target; README.md (147 harnesses / 18049 checks).

Deliberately NOT declared: any session/peer-connection/audio-device verb or Qt voice-panel wiring (D-C419-1 — src/ has no voice surface yet, contract labelled pending); keyboard shortcut (none in PR62, D-C419-5). FORWARD/BACK untouched: no movement symbol added.

Verified: voice_parity_harness 186/186 [ok]; full suite TOTAL 18049 [ok] across 147 harnesses (17863 cycle-418 baseline + 186 new — exact), 0 [FAIL], zero compile warnings, all exits 0, unanchored [ok] grep, per-harness counts diffed vs cycle 418 — no drift. Counts at Linux goal hidden_files/scratch-c419-linux/counts-c419.txt. Nothing downloaded; disk 68 GB at start.

PENDING (honest, not faked): Qt 6 build (no Qt 6 on VM); base .so link; Qt voice panel + Filament pose-callback wiring; live leg (TURN relay, 10 Hz spatial frames, crossing rejoin, moderator mute) against a real region.

Push record (cycle 419): local commit 3d7a4423df0b5397a461f9c69733a88e8cd2a49c (tree c71e705b3700d9a7b8815fc05d448ac63afef1a4), pushed to Kaleaon/linkpoint-linux main as f4e2ccf0a73c50439f2ddc4a43a81b4d15048d52 (remote tree == local tree, verified by api_push_linkpoint_linux.py; remote head read fresh before pushing was 763199528f2bed191ca6b855a70ebc37accf2a21, its tree 79268c85 == local parent tree — no push race; ref PATCHed after the expected create-ref 422; remote head re-read after = f4e2ccf0).

## Mirror cycle 420 (Dec 10, 2026) — Wearable type/slot resolution, LANDED
Target: Android d963979582da3db4f4eee7eecc40802a5ce8138e (parent 5959400e1f409846bf418f3b11eb1c38b9743f84) core ViewerSession.kt +174/-46 wearable resolution, read exact via the PAT route (gh.py GET commit, GH_LIMIT=1000000) with Models.kt dependencies at the same commit (blob 6729a1e3). Texture-upload and teleport-history hunks of the same commit NOT this cycle (D-C420-6).

Landed: C420 contract in include/linkpoint_base.h (asset/inv constants incl. AT_LINK 24 / AT_LINK_FOLDER 25 / wearable invType 18 / wearFolder attach pt 0x80; WearableType 0-16 labels, body parts 0-3, BoM layers 13/14/16, fromCode; cycle-safe resolveItem/linkTargetId; effectiveAssetType invType map incl. inv18 Shape-code-0-reads-clothing quirk; resolveWearableType code 1-16; resolveWearableSlot worn-first then type then SHAPE/SHIRT/fromCode fallbacks; isWearableItem/isBodyPartItem; COF link invType + already-linked; wearFolder classify; COF stale order folder-link/body-keep/incoming-keep/slot-stale/detach+stale; applied record removed-set rules; takeOff direct/unwrapped/body-refusal/RLVa/COF-slot order; takeOffOrDetach target-then-item; attach wear-before-RLVa gate; save-outfit dedupe + worn pass; decisions D-C420-1-D-C420-6); tools/wearable_resolution_harness.cpp (239 checks) + stub extension (pure resolvers computed FOR REAL, NO session/circuit verb); docs/C420-WEARABLE-RESOLUTION-PARAMETERS.md; CMakeLists.txt target; README.md (148 harnesses / 18288 checks).

Deliberately NOT declared: any session/circuit/inventory verb or Qt outfit-panel wiring (D-C420-1 — src/ has no outfit/appearance surface yet, contract labelled pending); keyboard shortcut (none in the contract, D-C420-5). FORWARD/BACK untouched: no movement symbol added.

Verified: wearable_resolution_harness 239/239 [ok]; full suite TOTAL 18288 [ok] across 148 harnesses (18049 cycle-419 baseline + 239 new — exact), 0 [FAIL], zero compile warnings (stub compiled once, shared object), all exits 0, unanchored [ok] grep, per-harness counts diffed vs cycle 419 — no drift. Counts at Linux goal hidden_files/scratch-c420-linux/counts-c420.txt. Nothing downloaded; disk 68 GB at start.

PENDING (honest, not faked): Qt 6 build (no Qt 6 on VM); base .so link; Qt outfit/appearance panel wiring; live leg (wear/take-off/save outfit against a real region).

Push record (cycle 420): local commit ca2b7072f389c652a1e21525b4c2e8bc26160ec3 (tree defa0b77189be77c9251c4918a88807daf349d1a), pushed to Kaleaon/linkpoint-linux main as 0423b571647894afb35c433fc0b4b0eacd9933b9 (remote tree == local tree, verified by api_push_linkpoint_linux.py; remote head read fresh before pushing was fca89c8aaa32b0f3ca58eb2e75b232701ed266e7, its tree 705cace3 == local parent tree — no push race; ref PATCHed after the expected create-ref 422; remote head + 7-file list re-read after = 0423b571).

## Mirror cycle 421 (Dec 10, 2026) — Wearable reconciliation delta, LANDED
Target: Android d5c1e82bdc7207393cae339f0ab0c719db3843a9 (PR #78 merge, shipped v2.0.0.129) core ViewerSession.kt +19/-7 + Models.kt blank-line, read exact via the PAT route (gh.py GET commit, GH_LIMIT=1000000; ViewerSession blob cefeb057). Delta onto cycle 420 (0423b571 + record 1b138a01).

Landed: C420 symbols amended in place where the signature expresses d5c1e82b (isBodyPartItem resolved-type clause — clothing body-code incl. flags 0 now mandatory; applied assetId NULL_UUID for unresolved AT_LINK; LpTakeOffOrDetachAction 3 REFUSE_BODY_PART / 4 TAKEOFF_FAILED appended, 0-2 unchanged; takeOff COF branch same clause) + new C421 symbols (lp_wearable_session_resolve_type: multi-hop resolveItem superseding single-hop resolveLinkedItem, 13->body/SHAPE, 5->non-body/SHIRT, AT_LINK->state resolver else worn-by-targetId-only, else none; lp_wearable_takeoff_or_detach_resolve_v2 labelled pre-refusal before classification, fallback only item.id != targetId, no double take-off; lp_wearable_cof_snapshot_scan one-snapshot COF scan in entry order with incoming-target set; decisions D-C421-1-D-C421-6); tools/wearable_reconciliation_harness.cpp (106 checks) + stub extension (pure resolvers, NO session/circuit verb); one cycle-420 harness expectation superseded in place (isBody clothing skin-code no->yes, still 239 checks); docs/C421-WEARABLE-RECONCILIATION-PARAMETERS.md; CMakeLists.txt target; README.md (149 harnesses / 18394 checks).

Deliberately NOT declared: any session/circuit/inventory verb or Qt outfit-panel wiring (D-C421-1 — src/ has no outfit/appearance surface yet, contract labelled pending); keyboard shortcut (none in the delta). FORWARD/BACK untouched: no movement symbol added.

Verified: wearable_reconciliation_harness 106/106 [ok]; wearable_resolution_harness 239/239 [ok]; full suite TOTAL 18394 [ok] across 149 harnesses (18288 cycle-420 baseline + 106 new — exact), 0 [FAIL], zero compile warnings (stub compiled once, shared object), all exits 0, unanchored [ok] grep, per-harness counts diffed vs cycle 420 — no drift. Counts at Linux goal hidden_files/scratch-c421-linux/counts-c421.txt. Nothing downloaded; disk 68 GB at start.

PENDING (honest, not faked): Qt 6 build (no Qt 6 on VM); base .so link; Qt outfit/appearance panel wiring; live leg (wear/take-off/save outfit against a real region).
Push record (cycle 421): local commit 3911200386f842d70acbefa13a54b6d6c7a2ccdc (tree 9cd7989c561889666e9a5faf39284c9f1cd7cac5), pushed to Kaleaon/linkpoint-linux main as 9c1387a9fd2df4ce06836ff16151975dab2c7125 (remote tree == local tree, verified by api_push_linkpoint_linux.py; remote head read fresh before pushing was 1b138a01816c1e502b765ec9896a2dde1342f0ba, its tree cab1925f == local parent tree — no push race; ref PATCHed after the expected create-ref 422; remote head + 8-file list re-read after = 9c1387a9).

## Mirror cycle 422 (Dec 10, 2026) — AgentWearablesUpdate/COF-sync delta, LANDED
Target: Android 16c129fbc5417c03ff814d7e8562abf64309d16b (PR #69 merge, parents 9038f39c + e9a431ae; ViewerSession.kt +110/-50, AisClient +38, InventoryRepository +13, UdpInventoryDataSource +30, Models +11/-1, Messages +3/-2), read exact via PAT route (gh.py GET commit, GH_LIMIT=1000000). PR #59 (same title, merged earlier as 46ea14d6) is the base feature, already mirrored in substance by cycles 420/421; PR #69 is a delta, not a re-land (D-C422-1).

Landed: C422 contract (mandatory body parts 0..3 + RLVa lowercase names; wearableSerial reset to 1 on connect/logout; AgentWearablesUpdate decode guard — missing count byte = 0, 33-byte entries, short tail breaks; single-hop resolveLinkedItem synthesis incl. SHAPE-code-0 -> 13 and worn assetId; link-create AIS/UDP routing — 405/501/capability-unavailable fall back, other AIS errors -> random UUID, name/desc untruncated; COF mutex plan — empty remove never locks, sync/takeoff scan inside lock; detachInventoryItem worn-first routing before RLVa check; save-outfit worn pass, PR #69's added loop pinned as dead duplicate emitting zero; decisions D-C422-1-D-C422-6); tools/agent_wearables_cof_sync_harness.cpp (94 checks) + stub (pure resolvers, NO session/circuit/AIS verb); docs/C422-AGENT-WEARABLES-COF-SYNC-PARAMETERS.md; CMakeLists.txt target; README.md (150 harnesses / 18488 checks).

Deliberately NOT declared: any session/circuit/AIS verb or Qt outfit-panel wiring (D-C422-2 — src/ has no outfit/appearance surface yet, contract labelled pending); ThemedToolChrome disabled-chip fg change (Android UI shell, design-gated, D-C422-5); keyboard shortcut (none in the delta). FORWARD/BACK untouched: no movement symbol added. Base untouched (U-67); whole contract is a base candidate.

Verified: agent_wearables_cof_sync_harness 94/94 [ok]; full suite TOTAL 18488 [ok] across 150 harnesses (18394 cycle-421 baseline + 94 new — exact), 0 [FAIL], zero compile warnings (stub compiled once, shared object), all exits 0, unanchored [ok] grep, per-harness counts diffed vs cycle 421 — no drift. Counts at Linux goal hidden_files/scratch-c422-linux/counts-c422.txt. Nothing downloaded; disk 68 GB at start.

PENDING (honest, not faked): Qt 6 build (no Qt 6 on VM); base .so link; Qt outfit/appearance panel wiring; live leg (wear/remove/detach/save + AISv3 link creation against a real region).
Push record (cycle 422): local commit a6826a145501461576f81e920e6211228978ed58 (tree 415bcc729e18264953742ed2b0f9701abbdc9d10), pushed to Kaleaon/linkpoint-linux main as ef0cad44ca2dc480a2b08744ece9d3f5cab455e8 (remote tree == local tree, verified by api_push_linkpoint_linux.py; remote head read fresh before pushing was de54b7bfab11d1c44e947209e047db47b89a5fde, its tree 3758e4f3 == local parent tree — no push race; ref PATCHed after the expected create-ref 422; remote head + 7-file list re-read after = ef0cad44).

## Mirror cycle 423 (Dec 10, 2026) — PR #59 foundation audit, LANDED
Target: Android 46ea14d6dba81f3f0d77d3616222c9c693d20d64 (PR #59 merge, parents e66ea600 + ed023207, +1346/-100, 10 files), read exact via PAT route. Audit: cycles 420-422 already mirrored resolution/reconciliation/PR #69-delta substance; gap was foundation wire/inbound/transmit/request/appearance/wearItem/slot-takeOff/RLVa-layer/display derivation. PR #59 createInventoryLink + single-hop resolveLinkedItem superseded by PR #69/C422 + C421, not re-landed (D-C423-1).

Landed: C423 contract (Low 84/381/382/383 + FT 46/48; encode take(255)/zerocoded/37+33; parse unknown-type skip; inbound worn-map wholesale replacement, serial max(cur,serial+1), NULL skip, duplicate-slot last-wins, name fallback order; auto/explicit request plan, synced-before-send; transmit sorted, 382 then 383, no-circuit serial untouched; syncAppearance gate/params/serial; RLVa canAdd/canRemove layer predicates, canModify global-only; wearItem attach/refuse/RLVa/step-order/replaced-id; slot takeOff body-before-RLVa-before-existing; worn-display total + BoM derivation; decisions D-C423-1-D-C423-6); tools/agent_wearables_foundation_harness.cpp (125 checks) + stub (pure, NO session/circuit verb); docs/C423-AGENT-WEARABLES-FOUNDATION-PARAMETERS.md; CMakeLists.txt target; README.md (151 harnesses / 18613 checks).

Deliberately NOT declared: session/circuit verb or Qt outfit-panel wiring (D-C423-2 — no outfit surface in src/, catch-up); ThemedToolChrome fg (design-gated, D-C423-5). FORWARD/BACK untouched. Base untouched (U-67); contract is a base candidate.

Verified: agent_wearables_foundation_harness 125/125 [ok]; full suite TOTAL 18613 [ok] across 151 harnesses (18488 cycle-422 baseline + 125 new — exact), 0 [FAIL], zero compile warnings, all exits 0, unanchored [ok] grep, per-harness counts vs cycle 422 — only the new harness, no drift. Counts at Linux goal hidden_files/scratch-c423-linux/counts-c423.txt. Nothing downloaded; disk 68 GB at start.

PENDING (honest, not faked): Qt 6 build (no Qt 6 on VM); base .so link; Qt outfit/appearance panel wiring; live leg (request/update/transmit/appearance against a real region).
Push record (cycle 423): local commit e3a1a48f6b710659570837679778b11fefce497d (tree 19ecc02aae1c450658cdbc491193c240484f9532), pushed to Kaleaon/linkpoint-linux main as c3832fdc0301a9ff9f6088393ec0caf17761c018 (remote tree == local tree, verified by api_push_linkpoint_linux.py; remote head read fresh before pushing was 9ffa2b460569cf2d72ffb4b5396d6d7eead6090e, its tree a2c1c21e == local parent tree — no push race; ref PATCHed after the expected create-ref 422; remote commit + 7-file list re-read after = c3832fdc).

## Mirror cycle 424 (Dec 10, 2026) — PR #72 network handover / cancellable login+teleport, LANDED
Target: Android cd1ee0163fa9bc6feb4cdfcaac0071a13b852eda (PR #72 merge, parents 16c129fb + b41ab0ed, 19 files +1678/-233), read exact via PAT route. Desktop translation: interface-id handle (wired/Wi-Fi/VPN/dock), no foreground service, Qt buttons, banner placement design-gated.

Landed: C424 contract (ConnectionState RECONNECTING=3, main-mounted + region titles; network generation + snapshot handover rule + host collector; Circuit.rebind plan preserving sequence/pending/toAck/seen + retransmit, soTimeout 500, send-retry-on-new-socket; startPingCheck u8/u32 masks unreliable; EventQueue offline pause, held-poll 499/502/503/504 ack-preserving, 404 gone, 15 transient failures, backoff min(base*failures, base*15); caps supervision 4 seed refreshes, EVENT_QUEUE_RECOVERY/CAPS_FETCH/ENV_FETCH retry gates, preserveEnvironment env rule; rebindActiveTransport gate/code-fallback/128-128-30/step order/ping count, scene kept; watchdog RECONNECTING + CIRCUIT_TIMEOUT maxRetries 3 + 3000/50 probe, incoming flips CONNECTED; teleport 45s deadline + cancel/late-packet/requireActive guards, 40/65/90 percents; cancelConnection/logout-teardown guards; login 20s step/45s overall; HTTP abort-on-cancel + cancellation propagation incl. recovery retry; sanitizeMap seed/cap/session/circuit redaction; DisconnectNotice format/capture/canReconnect/verbatim strings, cancelLogin/retryActiveRecovery/banner/Safe-Home plans; decisions D-C424-1-D-C424-6); tools/network_handover_harness.cpp (275 checks) + stub (pure, NO socket/HTTP/session verb); docs/C424-NETWORK-HANDOVER-PARAMETERS.md; CMakeLists.txt target; README.md (152 harnesses / 18888 checks).

Deliberately NOT declared: socket/HTTP/session/Qt verb or Qt network/banner/login wiring (D-C424-1 — no network surface in src/, catch-up); Android foreground-service/ConnectivityManager/OkHttp/Compose symbols; keyboard shortcut (none in PR #72). FORWARD/BACK untouched. Base untouched (U-67); contract is a base candidate.

Verified: network_handover_harness 275/275 [ok]; full suite TOTAL 18888 [ok] across 152 harnesses (18613 cycle-423 baseline + 275 new — exact), 0 [FAIL], zero compile warnings (stub compiled once, shared object), all exits 0, unanchored [ok] grep, per-harness counts vs cycle 423 — only the new harness, no drift. Counts at Linux goal hidden_files/scratch-c424-linux/counts-c424.txt. Nothing downloaded; disk 67 GB at start.

PENDING (honest, not faked): Qt 6 build (no Qt 6 on VM); base .so link; Qt interface-observer/banner/disconnect-card/cancel wiring; live leg (interface switch mid-session, EventQueue 404 seed refresh, watchdog rebind probe, cancel during login/teleport against a real region).
Push record (cycle 424): local commit 768c7825010fc26189fc508c81f36aef9f6fbef1 (tree b6e485f16d8004ad4851a2af3c42203645b7e0d5), pushed to Kaleaon/linkpoint-linux main as 60a0460443e4d2b51bde1ca7a6f7359311d79da7 (remote tree == local tree, verified by api_push_linkpoint_linux.py; remote head read fresh before pushing was e6f304879eb9afced064a3fb39c139c52ebb2a16, its tree 6dbc7f1d == local parent tree — no push race; ref PATCHed after the expected create-ref 422; remote head + 7-file list re-read after = 60a04604).

## Mirror cycle 425 (Dec 10, 2026) — BC-1 canonical notecard codec, LANDED
Target: linkpoint-base ecf69357d190d94d24cbc16c231bab4e18df9759 (parent f251ca87; commonMain NotecardParser.kt +137 blob 6be646dc, commonTest +80 blob 3833f38a, WORK-QUEUE BC-1..BC-9), read exact via PAT route. Canonical rule: one codec in base commonMain, shells must not re-implement; encode does NOT normalize CR (Text length = UTF-8 bytes as given), decode normalizes CRLF to LF with lone CR kept; dead CR-normalizing Android twin superseded.

Landed: C425 contract (lp_notecard_bc1_encoded_size/encode/extract, length-delimited, count-0 envelope, BOM/hws fallback, brace-depth<=1 outer Text length, Kotlin trim().toIntOrNull() overflow-keeps-scanning, decodeToString U+FFFD replacement, trailing-NUL strip; CR rule pinned as constants; decisions D-C425-1-D-C425-6); tools/notecard_bc1_harness.cpp (91 checks: base commonTest vectors verbatim, differential byte-identical vs cycle-83 live encoder, differs from c354 twin exactly on CR) + stub (pure, NO session/capability verb); docs/C425-NOTECARD-BC1-PARAMETERS.md; CMakeLists.txt target; README.md (153 harnesses / 18979 checks).

Deliberately NOT declared: session/capability/Qt verb (D-C425-4 — no notecard surface in src/, Qt editor wiring catch-up; fetch/save stay standing c83 verbs, now bound to bc1 codec); c354 v2 twin not deleted (D-C425-1, historical divergence pin; new code must not call it); keyboard shortcut/editor behaviour (none in BC-1, D-C425-6). FORWARD/BACK untouched.

Verified: notecard_bc1_harness 91/91 [ok]; full suite TOTAL 18979 [ok] across 153 harnesses (18888 cycle-424 baseline + 91 new — exact), 0 [FAIL], zero compile warnings (stub compiled once, shared object), all exits 0, unanchored [ok] grep, per-harness counts vs cycle 424 — only the new harness, no drift. Counts at Linux goal hidden_files/scratch-c425-linux/counts-c425.txt. Nothing downloaded; disk 67 GB at start.

PENDING (honest, not faked): Qt 6 build (no Qt 6 on VM); base .so link (no C ABI export yet — contract only, D-C425-5); Qt notecard editor/reader wiring; live leg (fetch/edit/save/re-fetch byte-compare incl. CR body against a real region).
Push record (cycle 425): local commit a4bca585dbd63ab56bd2306a5cf887b2508d3d48 (tree 3f34f671f2cfaa817eaf1a8b67f414927e3fb3cc), pushed to Kaleaon/linkpoint-linux main as 0dde658cd4e759969ffdba73dbcb8f1a5b678da8 (remote tree == local tree, verified by api_push_linkpoint_linux.py; remote head read fresh before pushing was 27f9a2dbcb02ac402725dc290bfd3ef4ac2af5d1, its tree 82c68faf == local parent tree — no push race; ref PATCHed after the expected create-ref 422; remote commit + 7-file list re-read after = 0dde658c).

## Mirror cycle 426 (Dec 10, 2026) — Background session / notifications / auto-relogin (sub-chunk A), LANDED
Target: Android e2584fd5bd8072965afb53e2838e0ac2734b96fa sub-chunk A only (Prefs/ViewerService/ViewerHost/GraphicsSettingsSection/MainActivity/LocalGridService/manifest; crash-fix sub-chunks excluded), read exact via PAT route (gh.py GET, GH_LIMIT=1000000, uppercase). Linux translation: QSystemTrayIcon close-to-tray, freedesktop notifications, logind inhibitor — no Android foreground service/WifiLock/onTimeout copy.

Landed: C426 contract (defaults auto_reconnect ON / notify_im_group ON / notify_local_chat OFF / keep_wifi_on ON with no keep toggle; three verbatim settings toggles; schedule gate was+wants+pref; <=10 attempts, 3 s delay, start "last", remember/MFA-empty/ToS/save-passthrough, 500 ms poll 45 s cap, NeedsMfa stops, Failed+Disconnected breaks; retained secret memory-only, cleared + job cancelled on logout/alt-switch, grid/name not cleared, saved-password fallback; notification matrix IM/object-IM/group vs local, SYSTEM/outgoing/foreground never, first-emission/group-seed history rules, id 2000+(hash&0x3FF), 240/1000 caps, fallbacks; status parts; keep-connection acquire/release; close-to-tray; decisions D-C426-1-D-C426-6); tools/background_session_harness.cpp (150 checks) + stub (pure, NO tray/session/socket verb); docs/C426-BACKGROUND-SESSION-PARAMETERS.md; CMakeLists.txt target; README.md (154 harnesses / 19129 checks).

Deliberately NOT declared: tray/session/socket/Qt verb (D-C426-1 — no tray/chat/settings surface in src/, catch-up); Android service/timeout/permission symbols (D-C426-2); keep-connection toggle (none in A, D-C426-3). FORWARD/BACK untouched.

Verified: background_session_harness 150/150 [ok]; full suite TOTAL 19129 [ok] across 154 harnesses (18979 cycle-425 baseline + 150 new — exact), 0 [FAIL], zero compile warnings, all exits 0, unanchored [ok] grep, per-harness counts vs cycle 425 — only the new harness, no drift. Counts at Linux goal hidden_files/scratch-c426-linux/counts-c426.txt. Nothing downloaded; disk 67 GB at start.

PENDING (honest, not faked): Qt 6 build (no Qt 6 on VM); base .so link (no C ABI export yet — contract only); Qt tray/notification/inhibitor/settings wiring; live leg (unexpected disconnect -> relogin at last, background IM/group/local notification, close-to-tray session survival against a real region).
Push record (cycle 426): local commit c29072406c1c5320182cb82d0695615d523f9104 (tree 037b735cf0902275a3876cbff65e480a4081c322), pushed to Kaleaon/linkpoint-linux main as 08fd6aeaec9ee39e5cd2b7d8b29d8bbbd7c597db (remote tree == local tree, verified by api_push_linkpoint_linux.py; remote head read fresh before pushing was 2a22ef441aff7d3d4a7e9ebebf273a77d24d0a1c; ref PATCHed after the expected create-ref 422; remote commit + 7-file list re-read after = 08fd6aea).

## Mirror cycle 427 (Dec 10, 2026) — Renderer crash-safety (sub-chunk B), LANDED
Target: Android e2584fd5bd8072965afb53e2838e0ac2734b96fa sub-chunk B only (parent 7b35f59e; Materials.kt +45/-23 #71, WorldRenderer.kt +48 #51, SharedRenderResourcePool.kt +14/-1 VRAM, AutoBugReporter.kt +5 + ViewerHost.kt region-distinct hunk #50, FilamentRendererSafetyTest.kt +55/-2, SharedRenderResourcePoolTest.kt +10; A landed c426, C/#55 excluded), read exact via PAT route (gh.py GET, GH_LIMIT=1000000, uppercase). Linux translation: Filament on Vulkan, VRAM cap basis is process memory, never Vulkan device-local heap.

Landed: C427 contract (#71 retire decision stale-purge-not-counted / active-keep / destroyed / refused-requeue with tracking intact + once-only refusal log; #51 CameraInsideAlphaPolicy all-prim_blend/hidden + oriented bounds halfExtents+0.05, avatar/attachment exempt, scene remove/add only on change; effectiveVramBudgetMb clamp 64..1024 capped at max(40% heap, 64) truncating + texture clamp(mb/2,32,256)MiB / geometry clamp(mb/3,32,192)MiB split; #50 consecutive breadcrumb dedupe after sanitize+240, 60-ring, region distinct on (handle, name) with position excluded; decisions D-C427-1-D-C427-6); tools/renderer_crash_safety_harness.cpp (168 checks) + stub (pure, NO renderer/session/socket verb); docs/C427-RENDERER-CRASH-SAFETY-PARAMETERS.md; CMakeLists.txt target; README.md (155 harnesses / 19297 checks).

Deliberately NOT declared: renderer/session/socket/Qt verb (D-C427-1 — no renderer/material/pool/breadcrumb surface in src/, catch-up); sub-chunk C #55 SafeListItem (separate target, D-C427-6). FORWARD/BACK untouched. Base untouched; contract is a base candidate.

Verified: renderer_crash_safety_harness 168/168 [ok]; full suite TOTAL 19297 [ok] across 155 harnesses (19129 cycle-426 baseline + 168 new — exact), 0 [FAIL], zero compile warnings, all exits 0, unanchored [ok] grep, per-harness counts vs cycle 426 — only the new harness, no drift. Nothing downloaded; disk 67 GB at start.

PENDING (honest, not faked): Qt 6 build (no Qt 6 on VM); base .so link (no C ABI export yet — contract only); Qt/Filament renderer wiring; live leg (glass-sheet hide/restore, refused-destroy re-queue, VRAM cap, breadcrumb ring against a real region).
Push record (cycle 427): local commit 038f1486cfa5cbcf1301c8ef22c217d0f7328087 (tree cba63194708e24b1f21931ffbd412f22dba9abd1), pushed to Kaleaon/linkpoint-linux main as 32bb6af3e7f4a1c46f37007f9ad9e9dcd9b298b3 (remote tree == local tree, verified by api_push_linkpoint_linux.py; remote head read fresh before pushing was 1bf24147e28c32f59a28842d233792f6a24259ad, its tree 6a031f82 == local parent tree — no push race; ref PATCHed after the expected create-ref 422; remote commit + 7-file list re-read after = 32bb6af3).

## Mirror cycle 428 (Dec 10, 2026) — SafeListItem sweep + raw-ListItem ban (sub-chunk C), LANDED
Target: Android e2584fd5bd8072965afb53e2838e0ac2734b96fa sub-chunk C only (#55: InfoScreens 22 + Outfits 2 + Root 1 + WorldAoDrawer 1 = 26 raw Material3 ListItem rows migrated to SafeListItem; scan test widened to noRawMaterial3ListItemAnywhereInUi — any raw ListItem call or material3 ListItem import in ui fails; A landed c426, B c427), read exact via PAT route (gh.py GET, GH_LIMIT=1000000, uppercase) incl. SafeListItem.kt policy + SafeListItemLayoutTest vectors at that commit. Linux translation: future Qt 6 delegate in logical px, mouse+keyboard; no Compose copy.

Landed: C428 contract (defaults 16/10/12/56; clamped slot budgets leading→trailing→content, occupied = measured+spacing, absent slot 0; bounded/unbounded layout width, height coercion, centred placement, bottomContent full-width scrollable action row; exact source-scan classifier raw/safe/import/violations/first-line; migration plan per surface incl. Root transparent-colors drop; decisions D-C428-1-D-C428-6); tools/safe_list_item_harness.cpp (149 checks, incl. Android 400/360-overflow/narrow/unbounded/tight vectors + scan of src/*.cpp clean) + stub (pure, NO Qt/session/socket verb); docs/C428-SAFE-LIST-ITEM-PARAMETERS.md; CMakeLists.txt target; README.md (156 harnesses / 19446 checks).

Deliberately NOT declared: Qt/session/socket verb (D-C428-1 — no Qt list-row surface in src/, catch-up); Compose dp/text-style symbols (D-C428-3). FORWARD/BACK untouched. Base untouched; contract is a base candidate. This closes the e2584fd5 sweep on Linux at contract level.

Verified: safe_list_item_harness 149/149 [ok]; full suite TOTAL 19446 [ok] across 156 harnesses (19297 cycle-427 baseline + 149 new — exact), 0 [FAIL], zero compile warnings (stub compiled once), all exits 0, unanchored [ok] grep, per-harness counts vs cycle 427 — only the new harness, no drift. Counts at Linux goal hidden_files/scratch-c428-linux/counts-c428.txt. Nothing downloaded; disk 67 GB at start.

PENDING (honest, not faked): Qt 6 build (no Qt 6 on VM); base .so link (no C ABI export yet — contract only); Qt delegate wiring for inventory/outfits/AO/account rows; live narrow-window/large-font leg.
Push record (cycle 428): local commit 6f3161b54d8e1e68ea07242f0e59c73ec486d726 (tree 68177e4fc3d2a817817ef2a622f07a6089c64071), pushed to Kaleaon/linkpoint-linux main as 0835f6dfb5f24562e9640643c16c407647623029 (remote tree == local tree, verified by api_push_linkpoint_linux.py; remote head read fresh before pushing was 68b9ca7ec97f3483372188332c62549844bd3cc7, its tree 911576f4 == local parent tree — no push race; ref PATCHed after the expected create-ref 422; remote commit + 7-file list re-read after = 0835f6df).

## Mirror cycle 429 (Dec 10, 2026) — GPU skinning alpha/BoM/fullbright/Bento + VB churn, LANDED
Target: Android PR #73 merge bc125f746fff99584c5265a09986681705402681 (19 files +1591/-162), read exact via PAT route (commit JSON GH_LIMIT=1000000 + WorldRenderOptimization.kt at that commit). Linux translation: Filament/Vulkan .mat variants verbatim under materials/, pure C++ policy resolvers; GLES leg Android-only, intent (per-face compaction, pooled staging) mirrored, caps 56/24 named.

Landed: C429 contract (hidden/BoM/fullbright/PBR eligibility order, CPU fallback only when needed skinned variant unavailable; bone cap 255, canUse gate, system-avatar gate lit+mask; dispatch variant/cutoff/transparent-priority; compactFaceJoints first-seen/eps/out-of-range/zero-active + flattenCompactedPalette scratch reuse; tangent-quat SNORM16 packing, dynamic stride-28 packing + bounds, double-buffer VB plan grow-only/alternating; LitSkinned masked+cutoff key, UnlitSkinned key, RiggedMesh maxBonesLimit key, baseColorFactor alpha product; .mat facts; decisions D-C429-1-D-C429-6); materials/prim_lit_skinned_mask.mat + materials/prim_unlit_skinned.mat; tools/gpu_skinning_harness.cpp (209 checks) + stub (pure, NO Qt/Filament/session/socket verb); docs/C429-GPU-SKINNING-PARAMETERS.md; CMakeLists.txt target; README.md (157 harnesses / 19655 checks).

Deliberately NOT declared: Qt/Filament/session/socket verb (D-C429-1 — no avatar/renderer surface in src/, catch-up); GLES shader symbols (Android-only). FORWARD/BACK untouched. Base untouched (U-67); AvatarRig compaction half is a base candidate.

Verified: gpu_skinning_harness 209/209 [ok]; full suite TOTAL 19655 [ok] across 157 harnesses (19446 cycle-428 baseline + 209 new — exact), 0 [FAIL], zero compile warnings (stub compiled once), all exits 0, unanchored [ok] grep, per-harness counts vs cycle 428 — only the new harness, no drift. Nothing downloaded; disk 67 GB at start.

PENDING (honest, not faked): Qt 6 build (no Qt 6 on VM); base .so link (no C ABI export yet — contract only); Qt/Filament material-compile + bone-upload wiring; live alpha/BoM/fullbright/Bento avatar leg.
Push record (cycle 429): local commit 07eb1ee6e099216b6f88ef604cdb524bf598dbc8 (tree d6ee1072511e0cbeffc81e58ae13467b8afeec58), pushed to Kaleaon/linkpoint-linux main as 6d03eb60ec0db6b85b8476f431b6b1d40924495a (remote tree == local tree, verified by api_push_linkpoint_linux.py; remote head read fresh before pushing was 1b4bda3e726b18cb8d54091a9f24725504e995e6, its tree 3acfc84a == local parent tree; ref PATCHed after the expected create-ref 422; remote commit + 9-file list re-read after = 6d03eb60).

## Mirror cycle 430 (Dec 10, 2026) — seed/ExtEnvironment 404/410 capability-gone, LANDED
Target: Android 4fb59a32d6fb8802cef253ec697e024f4da0313d `fix(caps): seed/ExtEnvironment 404 is capability-gone, not a retryable crash` (5 files +187/-4), read exact via PAT route. Linux translation: pure C++ policy resolvers; Qt banner/disconnect-card wiring is catch-up (no caps-supervisor surface in src/).

Landed: C430 contract (typed CapabilityGoneException/PermanentFailure taxonomy, 404/410-only classification + exact messages; ErrorRecovery one-attempt *_GONE telemetry, no active-error/bug-report, cancellation rethrown; supervisor stale-seed/teardown-state guards, drop stale caps + env base, MAX_SEED_GONE_PROBES=6, disconnect+teardown on probe 7 (7 total fetches), probe-1 Error notice, base*2^probes doubling delay, success resets probes; refresh-task swallow + preserveEnvironment handoff; gone ExtEnvironment once/forgotten/never disconnects, ENV_FETCH_GONE; teardown clears cap URLs before job cancel; D-C430-1-D-C430-6); tools/capability_gone_harness.cpp (298 checks) + stub (pure, NO Qt/session/HTTP/socket verb); docs/C430-CAPABILITY-GONE-PARAMETERS.md; CMakeLists.txt target; README.md (158 harnesses / 19953 checks).

Deliberately NOT declared: Qt/session/HTTP/socket verb (D-C430-1 — contract labelled, wiring catch-up); no widening of "gone" beyond 404/410 (D-C430-2). Base untouched (U-67); policy is a base candidate.

Verified: capability_gone_harness 298/298 [ok]; full suite TOTAL 19953 [ok] across 158 harnesses (19655 cycle-429 baseline + 298 new — exact), 0 [FAIL], zero compile warnings (stub compiled once), all exits 0, unanchored [ok] grep, per-harness counts vs cycle 429 — only the new harness, no drift. Nothing downloaded; disk 67 GB at start.

PENDING (honest, not faked): Qt 6 build (no Qt 6 on VM); base .so link (no C ABI export yet — contract only); Qt banner/disconnect/auto-relogin wiring; live seed-gone/ExtEnvironment-gone leg.
Push record (cycle 430): local commit 89581c764649f3dd59557e9461c4bf22d5031737 (tree f26076c52db95d149b0c359d93026f37aa9984da), pushed to Kaleaon/linkpoint-linux main as ff2c61f558775fc804ba15f984a28d744362a55b (remote tree == local tree, verified by api_push_linkpoint_linux.py; remote head read fresh before pushing was 54f9df758459f35a11421cb69a1e675377caa9d6, its tree b7c4ea03 == local parent tree — no push race; ref PATCHed after the expected create-ref 422; remote commit + 7-file list re-read after = ff2c61f5).

## Mirror cycle 431 (Dec 10, 2026) — seed-capability reuse / permanent-4xx fast-fail / handover escalation (PR #87), LANDED
Target: Android PR #87 merge d51a1c1951203e99bb7db9a1a4cc79b89e9739df (9 files +737/-101: ViewerHost, ViewerSession, Caps, ErrorRecoveryManager, Http, VoiceController, VoiceSignaling + ErrorRecovery/MobileNetworkRecovery tests), read exact via PAT route (gh.py GET, GH_LIMIT=1000000, uppercase). Linux translation: desktop window, keyboard-first, XDG config; NetworkManager/route-watch generation instead of Android connectivity callbacks; breadcrumb-only = diagnostics log, no desktop notification/bug capture.

Landed: C431 contract (permanent 4xx = 400..499 except 408/429, typed HttpStatusException; isNonRetryable cause-chain fail-fast 1 attempt *_GONE no active error; reportErrorOnFailure silent exhaustion, CIRCUIT_TIMEOUT budget 3->2, ENV_FETCH/EVENT_QUEUE_RECOVERY silent; seedCapabilityConsumed set only on fetch success, reset new-circuit/teardown/new-region; rebind keeps resolved caps, EQ supervisor restart reusing caps, seed POST only empty+unconsumed+stopped; startCaps reuse pass skips publish/media/gestures/voice/env; SimulatorFeatures in WANTED + inline SeedResult, voice features prefetched > cap-URL GET > seed-already-fetched null > legacy seed POST; ExtEnvironment permanent-4xx ENV_FETCH_GONE forget+no-retry, transient silent retry rethrow; EQ 404 reuse/post-then-reuse/supervisor-probe, blank-seed stop; supervisor EQ-gone+consumed escalation disconnect+teardown vs C430 reprobe, non-retryable CAPS_FETCH_GONE stop, CAPS_FETCH only while unconsumed; handover probe single-flight CONNECTED-only, 50 ms poll, two rebind rounds, RECONNECTING, recover clears active error, silence HANDOVER_RECONNECT_ESCALATED + Disconnected + teardown; circuit-lost notice suppression; host CONNECTED-only probe launch, exact-text noise breadcrumb, offline/CIRCUIT_TIMEOUT/TRANSPORT_REBIND breadcrumb, auto-reconnect waits online; 21 exact strings; D-C431-1-D-C431-6, reconnectProbeMs is a parameter — no default in diff); tools/seed_reuse_handover_harness.cpp (293 checks) + stub (pure, NO Qt/session/HTTP/socket verb); docs/C431-SEED-REUSE-HANDOVER-PARAMETERS.md; CMakeLists.txt target; README.md (159 harnesses / 20246 checks).

Deliberately NOT declared: Qt/session/HTTP/socket verb (D-C431-1 — contract labelled, wiring catch-up); guessed reconnectProbeMs default (D-C431-3). Base untouched (U-67); policy is a base candidate.

Verified: seed_reuse_handover_harness 293/293 [ok]; full suite TOTAL 20246 [ok] across 159 harnesses (19953 cycle-430 baseline + 293 new — exact), 0 [FAIL], zero compile warnings (stub compiled once), all exits 0, unanchored [ok] grep, per-harness counts vs cycle 430 — only the new harness, no drift. Nothing downloaded; disk 67 GB at start.

PENDING (honest, not faked): Qt 6 build (no Qt 6 on VM); base .so link (no C ABI export yet — contract only); Qt network-observer/banner/disconnect/auto-reconnect wiring; live handover leg (interface switch, seed POSTed once, silent-circuit escalation to re-login against a real region).
Push record (cycle 431): local commit b41967286918491d99d7f667df7ba62683648cb4 (tree e4a2651bdba0c32c0083f0c9e4295e9aa531f42a), pushed to Kaleaon/linkpoint-linux main as e9ba8262e2d3e9b85e87af47130ba55e97fd0e87 (remote tree == local tree, verified by api_push_linkpoint_linux.py; remote head read fresh before pushing was 0f2ec5d7974c2f3de5cdd4d08a7c386e0dfef42e, its tree 3fa1a23d == local parent tree — no push race; ref PATCHed after the expected create-ref 422; remote commit + 7-file list re-read after = e9ba8262).

## Mirror cycle 432 (Dec 10, 2026) — ID-less inventory records skipped, not fatal; bug title code+category, LANDED
Target: Android 4c662201f22ef8ec7eb7eeae84860309bdd7b9d6 `fix(inventory): skip ID-less inventory records instead of failing the fetch` (parent d51a1c19, 3 files +101/-17: ViewerSession.kt, ViewerHost.kt, SessionRobustnessTest.kt), read exact via PAT route (gh.py GET, GH_LIMIT=1000000, uppercase). Linux translation: no Qt inventory surface in src/ (LoginDialog/SessionController/main only) — pure contract for the future Qt inventory model + diagnostics log, contract-only labelled.

Landed: C432 contract (per-record skip + aggregate counter: non-map/missing-or-non-UUID folder_id/category_id/item_id, wrong-parent child/item; missing/non-UUID parent_id defaults to enclosing, zero parent_id is wrong-parent skip; categories/items orEmpty uncounted; zero-UUID record IDs accepted; asset_id missing/zero kept null; no dedupe — dup folder items last-wins + updates append, dup category last-wins, dup item both kept; still fatal no-cap/HTTP/non-map/folders-absent, requested-folder missing throws before store update so siblings don't land; merge replaces item list, marks loaded, prunes unreturned known children incl. skipped known child; one aggregate INVENTORY_RECORD_SKIPPED telemetry before requested check, null-manager silent, no UI notice; ViewerHost bug title "[code] category" only, severity/message/details unchanged; D-C432-1-D-C432-6, orEmpty silent-clear + zero-ID gaps mirrored as-is and flagged); tools/inventory_skip_harness.cpp (156 checks, incl. Android vector with true skip count 4 asserted) + stub (pure, NO Qt/session/HTTP/socket verb); docs/C432-INVENTORY-SKIP-PARAMETERS.md; CMakeLists.txt target; README.md (160 harnesses / 20402 checks).

Deliberately NOT declared: Qt/session/HTTP/socket verb (D-C432-1 — contract labelled, Qt inventory wiring catch-up). Base untouched (U-67); skip policy is a base candidate.

Verified: inventory_skip_harness 156/156 [ok]; full suite TOTAL 20402 [ok] across 160 harnesses (20246 cycle-431 baseline + 156 new — exact), 0 [FAIL], zero compile warnings (stub compiled once), all exits 0, unanchored [ok] grep, per-harness counts vs cycle 431 — only the new harness, no drift. Nothing downloaded; disk 67 GB at start.

PENDING (honest, not faked): Qt 6 build (no Qt 6 on VM); base .so link (no C ABI export yet — contract only); Qt inventory model wiring; live malformed-record leg against a real region.
Push record (cycle 432): local commit 736501be124b7af62abe34b027e3c011ea45a860 (tree 68996e712a6ff7e96ac50f396fda3b9e1c20dcea), pushed to Kaleaon/linkpoint-linux main as c04c1bc99b6e69b93ee55a49efaa5ad4664fa86c (remote tree == local tree, verified by api_push_linkpoint_linux.py; remote head read fresh before pushing was 59655f3cd878c3eb2bb7f2c47142e0f733c28caa, its tree 7b894b2a == local parent tree — no push race; ref PATCHed after the expected create-ref 422; remote commit + 7-file list re-read after = c04c1bc9).

## Mirror cycle 433 (Dec 10, 2026) — interactive grid-aware world map, search inspector teleports, safe slash teleports (PR #74), LANDED
Target: Android PR #74 merge d7d605503b313930b84bd6210ff3d46512be83dc (parents bc125f74 + 841262a3, 13 files +2656/-273), read exact via PAT route (gh.py GET, GH_LIMIT=1000000, uppercase; Login.kt sanitizer read at the commit). Linux translation: no Qt map/search/radar surface in src/ — pure contract for future Qt dialogs in desktop parameters (mouse/keyboard, never touch gestures).

Landed: C433 contract (Low 54/55/179/180/343/344/407 wire + field orders; Parcel/Event directory derivation trunc-grid/local 1..254/handle/maturity, MapTiles floor distinction; rating 254 Offline/255 Water, block-online; grid-aware tile URL never SL fallback, login map-server-url extraction; procedural terrain tile + PNG encode; mapServerUrl/mapBlocks/terrainVersion session state, seed-current-block, MapBlocks merge/waiter completion, requestMapBlocks gating; awaited parcel/event/join/group-profile 8 s + join reply effects; viewport pan/zoom/bounds/render/tap + LRU; tile/radar/layout decisions; search inspector teleport routes + group join fee state machine; safe slash teleport notices; LocalGridServer map tile/block replies; D-C433-1-D-C433-6); tools/map_search_teleport_harness.cpp (317 checks) + stub (pure, NO Qt/session/HTTP/socket verb); docs/C433-MAP-SEARCH-TELEPORT-PARAMETERS.md; CMakeLists.txt target; README.md (161 harnesses / 20719 checks).

Deliberately NOT declared: Qt/session/HTTP/socket verb (D-C433-1 — contract labelled, Qt wiring catch-up); tap-to-teleport (D-C433-6, Android removed it). Base untouched (U-67); codecs/models are base candidates.

Verified: map_search_teleport_harness 317/317 [ok]; full suite TOTAL 20719 [ok] across 161 harnesses (20402 cycle-432 baseline + 317 new — exact), 0 [FAIL], zero compile warnings (stub compiled once), all exits 0, unanchored [ok] grep. Nothing downloaded; disk 67 GB at start.

PENDING (honest, not faked): Qt 6 build (no Qt 6 on VM); base .so link (no C ABI export yet — contract only); Qt map/search/radar wiring; live map-block/search-inspector/slash-teleport leg.
Push record (cycle 433): local commit d6c2d992b3821fdb41ef7694e54fc7c1430371dc (tree cd07ef45d669d7040fc49e98958d8bb5c27c17a9), pushed to Kaleaon/linkpoint-linux main as 4ff7232ddf39cc8ede438bf7d7a7eaa2de72fe81 (remote tree == local tree, verified by api_push_linkpoint_linux.py; remote head read fresh before pushing was 0655ef75587714bb7d35cb2298012aa0ec6362cb, its tree 97070566 == local parent tree — no push race; ref PATCHed after the expected create-ref 422; remote commit + 7-file list re-read after = 4ff7232d).

## Mirror cycle 434 (Dec 10, 2026) — persistent notification center drawer, LoadURL, script debit caution modal (PR #76), LANDED
Target: Android PR #76 merge f8a07de4749c724f1da9a63821a3c71abd7771d4 (parents d7d60550 + f5a69f3d, 15 files +2645/-58), read exact via PAT route (gh.py GET, GH_LIMIT large, uppercase). Linux translation: no Qt notification surface in src/ — pure contract for a future Qt dockable drawer + modal dialogs in desktop parameters (mouse/keyboard, Esc, focus trap; never touch gestures), contract-only labelled.

Landed: C434 contract (AlertMessage Low 134 / AgentAlertMessage Low 135 / LoadURL Low 194 wire + EventQueueGet payloads; IM MESSAGE_BOX 1 / GOTO_URL 28 / FROM_TASK_AS_ALERT 31; typing peers never friend offers; 3 categories / 5 kinds / 5 statuses, active vs history, newest-first dedupe, 200 cap; per-agent JSON persistence + DND, restore/logout session-bound expiry; alert/LoadURL-mute/permission/dialog/offer record sources + reference resolution summaries; 19 script-permission labels remapped, caution mask 0x80002, debit audit; LoadUrlValidator http/https+host with exact rejection order, GOTO_URL bucket/regex; bell badge 99+, DND banner suppression with caution modal always, drawer filter tabs, caution + LoadURL modals, no auto-open; D-C434-1-D-C434-6); tools/notification_center_harness.cpp (487 checks) + stub (pure, NO Qt/session/HTTP/socket/browser verb); docs/C434-NOTIFICATION-CENTER-PARAMETERS.md; CMakeLists.txt target; README.md (162 harnesses / 21206 checks).

Deliberately NOT declared: Qt/session/HTTP/socket/browser verb (D-C434-1 — contract labelled, Qt wiring catch-up). Base untouched (U-67); notification model/codec/validator are base candidates.

Verified: notification_center_harness 487/487 [ok]; full suite TOTAL 21206 [ok] across 162 harnesses (20719 cycle-433 baseline + 487 new — exact), 0 [FAIL], zero compile warnings (stub compiled once), all exits 0, unanchored [ok] grep. Nothing downloaded; disk 67 GB at start.

PENDING (honest, not faked): Qt 6 build (no Qt 6 on VM); base .so link (no C ABI export yet — contract only); Qt drawer/modal/bell wiring; live alert/LoadURL/debit leg against a region.
Push record (cycle 434): local commit e9e83f27abf0411beaefaade50edd9c041ea7c2b (tree 81ffd1138bbc73e233d43db4c32c0dcff06093d5), pushed to Kaleaon/linkpoint-linux main as 5a6ece1641adb5a701827ea936e87ca253b8b9b1 (remote tree == local tree, verified by api_push_linkpoint_linux.py; remote head read fresh before pushing was e50729cc87f7e853f60fe97e0f6f4f565092d211, its tree 61b197ae == local parent tree — no push race; ref PATCHed after the expected create-ref 422; remote commit + 7-file list re-read after = 5a6ece16).

## Mirror cycle 435 (Dec 10, 2026) — offload + spatially index predictive texture preloader off UI thread (PR #77), LANDED
Target: Android PR #77 merge 74c8420eb8b5c0303100fd5f3fb90d590f748a28 (parents c3eb5403 + ff4bd2cf, 11 files +930/-163), read exact via PAT route (gh.py GET, GH_LIMIT=1000000, uppercase). Linux translation: no Qt world renderer in src/ — pure contract for a future Qt 6 + Filament/Vulkan shell (named worker thread, render-thread warming; never touch gestures), contract-only labelled.

Landed: C435 contract (preloader stateLock thread-safety + disabled/throttle tick semantics; indexed planning with no snapshot — avatars/bodyAttachmentsOf + near-halo/outer/look-ahead octree queries all viewport-excluded, dedupe, guaranteed flags, parentId fast path; top-K cutoff + merge rules; approach bonus weights; flat 24-float FrustumCuller; octree excludeCuller emit order; descendant BFS 1..9; worker preloadBusy CAS overlap-drop, 128-id ring, drain/clear/shutdown; renderer 100 ms non-structural throttle, Filament 48/GLES 128 warm caps, slab/peek split, 2/frame warming; thread-safe resident-full set; D-C435-1-D-C435-6); tools/predictive_preload_offload_harness.cpp (3659 checks) + stub (pure, NO Qt/thread/session/HTTP/socket/GPU verb); docs/C435-PREDICTIVE-PRELOAD-OFFLOAD-PARAMETERS.md; CMakeLists.txt target; README.md (163 harnesses / 24865 checks).

Deliberately NOT declared: Qt/thread/session/HTTP/socket/GPU verb (D-C435-1 — contract labelled, Qt wiring catch-up). Base untouched (U-67); preloader/culler/octree are base candidates.

Verified: predictive_preload_offload_harness 3659/3659 [ok]; full suite TOTAL 24865 [ok] across 163 harnesses (21206 cycle-434 baseline + 3659 new — exact), 0 [FAIL], zero compile warnings (stub compiled once), all exits 0, unanchored [ok] grep. Nothing downloaded; disk 67 GB at start.

PENDING (honest, not faked): Qt 6 build (no Qt 6 on VM); base .so link (no C ABI export yet — contract only); Qt worker/render wiring; live preload leg + dispatch/plan timing proof on Linux hardware.
Push record (cycle 435): local commit fd09c0b2bb8d1c2eb8542a99a9378ea93f675c88 (tree 49d8154f1d1d366f3d36ccdd146ff10b7133bcac), pushed to Kaleaon/linkpoint-linux main as cf7f6f0ec21ec1d62b7beafbb63f54071ac4e682 (remote tree == local tree, verified by api_push_linkpoint_linux.py; remote head read fresh before pushing was 2ae3372c593002b70e457867cc9040c5e313fb6d, its tree 33de08a1 == local parent tree — no push race; ref PATCHed after the expected create-ref 422; remote commit + 7-file list re-read after = cf7f6f0e).

## Mirror cycle 436 (Dec 10, 2026) — MCP bridge FGS timeout + lifecycle (PR #80), LANDED
Target: Android PR #80 merge ea44e0243807be709214bcf84a2a6652e1b7a803 (parents 1bc47c84 + 6e896bc0, 7 files +476/-28), read exact via PAT route (gh.py GET, GH_LIMIT=1000000, uppercase; compare patches). Linux translation: no MCP/Qt service surface in src/ — pure C ABI lifecycle contract for a future Qt 6 shell (bounded bridge worker, 60 s watchdog timer, XDG prefs; never auto-resurrects, dies with the app), contract-only labelled.

Landed: C436 contract (START_NOT_STICKY on every path, stopWithTask=true/exported=false/dataSync; null-intent shutdown without clearing enabled pref; kill-switch halts agent actions only, bridge keeps running; disabled/timeout-API35/timeout-API34/task-removed clear pref + Stopped + pinned stopSelf mode; missing policy/bridge Failed with watchdog/server untouched D-C436-2; enabled start = idempotent restart, prefs first, startForeground inside try D-C436-3, start exception Failed + pref cleared; destroy preserves Failed; host start-throws/disable; idle watchdog daemon single-thread fixed-delay 60 s, cancel(false)+shutdown, thresholds 900000 ms disconnected / 3600000 ms connected, probe-throws=disconnected D-C436-4, idle clamp >=0, no-server never stops; McpLocalServer.lastActivityAtMs construct/start/processJsonRpc-entry refresh D-C436-5; isSessionConnected default false, CONNECTED-only wiring; suppressLogoutReply test-fixture D-C436-6; D-C436-1-D-C436-6); tools/mcp_bridge_lifecycle_harness.cpp (1366 checks) + stub (pure, NO Qt/thread/session/HTTP/socket verb); docs/C436-MCP-BRIDGE-LIFECYCLE-PARAMETERS.md; CMakeLists.txt target; README.md (164 harnesses / 26231 checks).

Deliberately NOT declared: Qt/thread/session/HTTP/socket/notification verb (D-C436-1 — contract labelled, Qt wiring catch-up). Base untouched (U-67); lastActivityAtMs + lifecycle policy are base candidates.

Verified: mcp_bridge_lifecycle_harness 1366/1366 [ok]; full suite TOTAL 26231 [ok] across 164 harnesses (24865 cycle-435 baseline + 1366 new — exact), 0 [FAIL], zero compile warnings (stub compiled once), all exits 0, unanchored [ok] grep. Nothing downloaded; disk 67 GB at start.

PENDING (honest, not faked): Qt 6 build (no Qt 6 on VM); base .so link (no C ABI export yet — contract only); Qt bridge worker/timer/tray wiring; live idle-timeout/kill-switch leg against a real MCP client.
Push record (cycle 436): local commit fdcc9379d30cb6814429605ca7f26c4b84452fa5 (tree 9c3c7c480f0bf4d66f2bb3e405732fbf4bfea409), pushed to Kaleaon/linkpoint-linux main as 3a6871201b94b2d1a9cb1c93f8a267629eaf0a39 (remote tree == local tree, verified by api_push_linkpoint_linux.py; remote head read fresh before pushing was 89d9f664234d1359368c280f661084fff1a3cb8e, its tree 2ec1b16a == local parent tree — no push race; ref PATCHed after the expected create-ref 422; remote commit + 7-file list re-read after = 3a687120).

## Mirror cycle 437 (Dec 10, 2026) — bounded SwapChain teardown + beginFrame gating (PR #81), LANDED
Target: Android PR #81 merge 9737634631e44c7aa0b0292ea4123ee982c18e0c (parents ea44e024 + f60f3415, 3 files +638/-179; issue 36 surfaceDestroyed ANR), read exact via PAT route (gh.py GET, GH_LIMIT=1000000, uppercase; compare patches). Shell-only on Android, zero core/base. Linux translation: no Qt renderer/QWindow/Filament surface in src/ — stateful C ABI coordinator contract for the future Qt 6 shell (QWindow expose/hide/platform-surface/resize-recreate analogues, QTimer deferred retry on the GUI/engine thread, native window kept alive until deferred destroy), contract-only labelled.

Landed: C437 contract (destroySwapChain unbounded-flush probe-first; budgets 1200000000 ns destroy / 2000000 ns probe / 50 ms retry, injectable; window/headless cleared before retire; retire flushes only when pending empty else FIFO queue with no flush D-C437-2; single-flight schedule, drainPending clears flag, empty drain no flush/no cancel D-C437-3, probe-fail reschedule, success destroys all FIFO + cancel; surfaceCreated retire-headless/probe, retire-previous/destroy-budget, opportunistic drain, then create, create-throw leaves window null D-C437-4; ensureHeadless blocked by window without invoking creator, existing returned, failed creation retryable; retireHeadless none-true/no-flush; destroyAll cancel + headless/window/pending FIFO, no own flush D-C437-5; attach previous-callback removal, invalid-surface created ignored, destroyed no eager headless D-C437-7/8; doFrame !started/destroyed early return before post, drain-first, headless warmup beginFrame-gated with timestamps only on success, window update/render/governor/frames only inside beginFrame with endFrame in finally, backpressure recordFrameHealth(true) only ADAPTIVE + no battery saver + no cubemap, fps window always runs D-C437-6; destroy detach + null + destroyAll before engine destroy; dt headless 0.05/clamp 0.25, window 0.016/clamp 0.1; D-C437-1-D-C437-8); tools/swapchain_lifecycle_harness.cpp (1815 checks) + stub stateful model (pure, NO Qt/Filament/Vulkan/thread/timer verb); docs/C437-SWAPCHAIN-LIFECYCLE-PARAMETERS.md; CMakeLists.txt target; README.md (165 harnesses / 28046 checks).

Deliberately NOT declared: Qt/Filament/Vulkan/thread/timer verb (D-C437-1 — contract labelled, Qt wiring catch-up). Base untouched (U-67); coordinator is a shell/base candidate.

Verified: swapchain_lifecycle_harness 1815/1815 [ok]; full suite TOTAL 28046 [ok] across 165 harnesses (26231 cycle-436 baseline + 1815 new — exact), 0 [FAIL], zero compile warnings (stub compiled once), all exits 0, unanchored [ok] grep. Nothing downloaded; disk 67 GB at start.

PENDING (honest, not faked): Qt 6 build (no Qt 6 on VM); base .so link (no C ABI export yet — contract only); Qt QWindow/QTimer/Filament coordinator wiring; live hide/expose/resize + stalled-backend leg on Linux hardware.
Push record (cycle 437): local commit 6d9745ea5c4b3adb504b131df935bc04c7fc9a61 (tree 28a7fa8656be29269f080ae25c6415b2a89d4eac), pushed to Kaleaon/linkpoint-linux main as 7ec5a94600ab91f0bb7800406f50a80b56f8c73a (remote tree == local tree, verified by api_push_linkpoint_linux.py; remote head read fresh before pushing was d18def107ccfd050b8c6ca68713b8068fa7ecff8, its tree e6fb321c == local parent tree — no push race; ref PATCHed after the expected create-ref 422; remote commit + 7-file list re-read after = 7ec5a946).

## Mirror cycle 438 (Dec 11, 2026) — weather_precip.mat GLSL ES 3.00 fix (PR #63), LANDED
Target: Android PR #63 merge e3118eced080e630a28cb6dcabab593f97370035 (parents facb66d0 + e922b6d7, 2 files +116/-6; issue 47), read exact via PAT route (gh.py GET, GH_LIMIT=1000000, uppercase; full fixed .mat fetched at that commit). Linux had no weather material/renderer surface — material + pure contract, contract-only labelled.

Landed: materials/weather_precip.mat verbatim fixed source (flipUV:false preserving signed UV0 corners/UV1 seeds D-C438-1; vertex material.uv0/material.uv1, getUV* fragment-only D-C438-2; active->dropActive both stages, GLSL ES 3.00 reserved word D-C438-3); C438 C ABI contract (lp_weather_precip_audit 16 flags + counts, 11 WeatherRenderer uniforms exact name/type, lp_weather_precip_eval shader math step/size/near-keep/fades/kind alphas/final clamp/discard/premultiply, constants/strings; D-C438-1-D-C438-6); tools/weather_precip_harness.cpp (213 checks, Android WeatherPrecipMaterialTest vectors + mutated-source regressions) + stub; docs/C438-WEATHER-PRECIP-PARAMETERS.md; CMakeLists.txt target; README.md (166 harnesses / 28259 checks).

Deliberately NOT declared: Qt/Filament/Vulkan/GPU verb (D-C438-4 — contract labelled, Qt wiring catch-up). Base untouched (U-67).

Verified: weather_precip_harness 213/213 [ok]; full suite TOTAL 28259 [ok] across 166 harnesses (28046 cycle-437 baseline + 213 new — exact), 0 [FAIL], zero compile warnings, all exits 0, unanchored [ok] grep. Nothing downloaded; disk 67 GB at start.

PENDING (honest, not faked): Qt 6 build (no Qt 6 on VM); base .so link (no C ABI export yet — contract only); desktop filamat compile of the .mat; Qt WeatherRenderer wiring; live rain/snow/sleet leg.
Push record (cycle 438): local commit d77801e6e883385683bee3fde94b216524e6db00 (tree 1ac5e4476f7e0ce49a598d9f4c7ae4446d51b349), pushed to Kaleaon/linkpoint-linux main as 49392bea372b6d8db8618775b6fbb3bf0398aae0 (remote tree == local tree, verified by api_push_linkpoint_linux.py; remote head read fresh before pushing was 491a5f274e4341cb6c3f296cd0c7b3511036de76, its tree 3224abe9 == local parent tree — no push race; ref PATCHed after the expected create-ref 422; remote commit + 8-file list re-read after = 49392bea).

## Mirror cycle 439 (Dec 11, 2026) — Filament texture-upload seam + ToneMapper glow grading (PR #58), LANDED
Target: Android PR #58 merge e66ea60000914d798d0eaf7a6cbc04d10acc0f68 (7 files +176/-21), read exact via PAT route (gh.py GET, GH_LIMIT=1000000, uppercase). Linux translation: no Qt/Filament renderer surface in src/ — pure contract for the future Qt 6 + Filament/Vulkan shell, contract-only labelled. C++ dialect verified against local Filament 1.81.0 linux headers (PixelBufferDescriptor alias non-deprecated; const setImage + Builder::toneMapping deprecated; Linear/ACES/FilmicToneMapper, Builder::toneMapper(ToneMapper const*), View::setColorGrading, Engine::destroy(ColorGrading const*)).

Landed: C439 contract (sole-seam rule D-C439-1, NEUTRAL->Linear preserved D-C439-2, 3 upload overload plans full/subrect/slice with D-C439-4/5/6 guards and exact byte sizes for R/UBYTE, RGBA/UBYTE, RGB/UINT_10F_11F_11F_REV, 7-call-site registry GpuTextures x3/Materials x2/ReflectionsManager/Terrain, glow grading plan 4 curves + exposure/contrast/saturation/whiteBalance(temperature,0) + view-assign-before-destroy-old both branches, destroy clear->destroy-grading->destroy-view, static guard audit Kotlin+C++ dialects incl. line-anchored suppress exactly-one and deprecated-form bans; D-C439-1-D-C439-6); tools/filament_upload_seam_harness.cpp (417 checks) + stub (pure, NO Qt/Filament/Vulkan/GPU verb); docs/C439-FILAMENT-UPLOAD-SEAM-PARAMETERS.md; CMakeLists.txt target; README.md (167 harnesses / 28676 checks).

Deliberately NOT declared: Qt/Filament/Vulkan/GPU verb (D-C439-3 — contract labelled, Qt wiring catch-up). Base untouched (U-67); upload/grading policy is a base candidate.

Verified: filament_upload_seam_harness 417/417 [ok]; full suite TOTAL 28676 [ok] across 167 harnesses (28259 cycle-438 baseline + 417 new — exact), 0 [FAIL], zero compile warnings, all exits 0, unanchored [ok] grep. Nothing downloaded; disk 67 GB at start.

PENDING (honest, not faked): Qt 6 build (no Qt 6 on VM); base .so link (no C ABI export yet — contract only); FilamentTextureUploads.cpp seam + Qt/Filament renderer wiring; live texture-upload/glow-grading leg.
Push record (cycle 439): local commit 1df9a0221945883911cfb9790977e337c7c7d5dc (tree 97a38e6ea6450b77c9472cb6465bc9024be965b8), pushed to Kaleaon/linkpoint-linux main as 2d858da0a2a14be67a329dad3b98080eb3ea9a18 (remote tree == local tree, verified by api_push_linkpoint_linux.py; remote head read fresh before pushing was 46ed176551d54747df7bd70bb29f50904f9b9d80, its tree df03cb53 == local parent tree — no push race; ref PATCHed after the expected create-ref 422; remote commit + 7-file list re-read after = 2d858da0).

## Mirror cycle 440 (Dec 11, 2026) — shared WaterMaterialDriver (PR #61), LANDED
Target: Android PR #61 merge cd40b9cb1656423855ad607c738889000666d9db (parents 46ea14d6 + 2c319446, 9 files +521/-553), read exact via PAT route (gh.py GET, GH_LIMIT=1000000, uppercase) plus WaterNormalBind.kt at that commit. Linux translation: no Qt/Filament water surface in src/ — pure contract for the future Qt 6 + Filament/Vulkan shell, contract-only labelled.

Landed: C440 contract (WaterSurfaceParams 32 fields + defaults, region/prim population incl. absent-optional rules, driver init wave tables + explicit matc defaults + white placeholders + mid-session seeding, identity-gated env/refraction binds with clamp-linear refraction D-C440-6, per-sync update plan incl. sun/moon ambient, normal-bind lifecycle both-slots/cross-fade/unbind, glint/refraction inputs D-C440-2, all 9 underwater uniforms, swap gating incl. instance-0 flag flip D-C440-5, onBeforeDestroyTexture rebind, destroy order, WorldRenderer fan-out + unbind-before-uninstall, guard audit translating the 5 moved Android guard tests; D-C440-1-D-C440-6, prim uSunUp=1 init delta flagged D-C440-4); tools/water_material_driver_harness.cpp (233 checks) + stub; docs/C440-WATER-MATERIAL-DRIVER-PARAMETERS.md; CMakeLists.txt target; README.md (168 harnesses / 28909 checks).

Deliberately NOT declared: Qt/Filament/Vulkan/GPU verb (D-C440-3 — contract labelled, Qt wiring catch-up). Base untouched (U-67); driver/params are base candidates.

Verified: water_material_driver_harness 233/233 [ok]; full suite TOTAL 28909 [ok] across 168 harnesses (28676 cycle-439 baseline + 233 new — exact), 0 [FAIL], zero compile warnings, all exits 0, unanchored [ok] grep. Nothing downloaded; disk 67 GB at start.

PENDING (honest, not faked): Qt 6 build (no Qt 6 on VM); base .so link (no C ABI export yet — contract only); Qt/Filament WaterMaterialDriver.cpp + region/prim renderer wiring; live region+prim water leg.
Push record (cycle 440): local commit 5e6b6f01f45d0d6a59379e73998d4fd457ee86c1 (tree 842d8fe3e1712858a3bcfe7180f9895b0d7950e0), pushed to Kaleaon/linkpoint-linux main as 5a0dd3f38a3f6a599a8989736b504da12f46ea78 (remote tree == local tree, verified by api_push_linkpoint_linux.py; remote head read fresh before pushing was 15c5b6b10390d402418a8d39cdc4741578639133, its tree a1c45a8a == local parent tree — no push race; ref PATCHed after the expected create-ref 422; remote commit + 7-file list re-read after = 5a0dd3f3).

## Mirror cycle 441 (Dec 11, 2026) — Filament MaterialInstance/texture/shadow-cascade crash prevention (PR #70), LANDED
Target: Android PR #70 merge 3e699e623f843035ee60ad4f77f5d713dfa8388f (parents 3409846b + 9fc84b79, 4 files +555/-88), read exact via PAT route (gh.py GET, GH_LIMIT=1000000, uppercase) plus Materials/WorldRenderer/HudRenderer/FilamentRenderPolicy at that commit. Linux translation: no Qt/Filament renderer surface in src/ — pure contract for the future Qt 6 + Filament/Vulkan shell, contract-only labelled. Cycle 427 #71 not re-mirrored.

Landed: C441 contract (safe native-handle 0-on-null/destroyed; active collection over ALL getPrimitiveCount slots + collect plan world/HUD/beacon-renderable/beacon-material; MaterialRetirementLogic reclaim keep/destroy/purge-zero + binding purge + batch recheck D-C441-6; TextureRebindLogic rebind dead-skip/target/use-flag/track D-C441-5/ABA retire; projector rebind; validated textures face/lit/masked/skinned/reproject; resident Elvis re-resolve D-C441-4; shadow plan clamp 1..4 + >1 split gate D-C441-3 reusing cycle-414 split formula, map clamp, biases; destroy-all identity dedupe + zero skip; guard audit translating FilamentRendererSafetyTest source assertions; D-C441-1 C++ pointer-identity dialect verified vs local Filament 1.81.0 linux headers, dangling pointer never probed); tools/filament_renderer_safety_harness.cpp (925 checks) + stub; docs/C441-FILAMENT-RENDERER-SAFETY-PARAMETERS.md; CMakeLists.txt target; README.md (169 harnesses / 29834 checks).

Deliberately NOT declared: Qt/Filament/Vulkan/GPU verb (D-C441-2 — contract labelled, Qt wiring catch-up). Base untouched (U-67); safety policy is a base candidate.

Verified: filament_renderer_safety_harness 925/925 [ok]; full suite TOTAL 29834 [ok] across 169 harnesses (28909 cycle-440 baseline + 925 new — exact), 0 [FAIL], zero compile warnings, all exits 0, unanchored [ok] grep. Nothing downloaded; disk 67 GB at start.

PENDING (honest, not faked): Qt 6 build (no Qt 6 on VM); base .so link (no C ABI export yet — contract only); FilamentRendererSafety.cpp + Qt/Filament renderer wiring; live bound-primitive/texture-eviction/cascade leg.
Push record (cycle 441): local commit 79e85441042d9662fbe4fc281b948f64d8ba504a (tree 651f4f84948a9661225da949f99755bbde964a9d), pushed to Kaleaon/linkpoint-linux main as 28466cf7102206401454511a32fbab82e4a2c5b1 (remote tree == local tree, verified by api_push_linkpoint_linux.py; remote head read fresh before pushing was 7b9e7bbd1119c177bcbdb90402b33f1555e157de, its tree d8e091c9 == local parent tree — no push race; ref PATCHed after the expected create-ref 422; remote commit + 7-file list re-read after = 28466cf7).

## Mirror cycle 442 (Dec 11, 2026) — evict uploaded CPU copies + stage flips (PR #60), LANDED
Target: Android PR #60 merge 0cb897023a3392d11f330dcbca6a900cabd64475 (parents cd40b9cb + f3e0a05f, 12 files +807/-156), read exact via PAT route (gh.py GET, GH_LIMIT=1000000, uppercase) plus GpuTextures/SharedRenderResourcePool/PriorityTextureLoadQueue/GlesGeometryCache at that commit. Linux translation: no Qt/Filament renderer surface in src/ — pure contract, contract-only labelled. Not re-mirrored: c427/c435/c439.

Landed: C442 contract (backend-swap pin depth, consume/evictUnpinned, putTexture gate, byte estimates, geometry consume + rigged 24 MiB cap, ready-for-GPU 32 MiB byte cap + lowest-priority eviction, dispatch gate, top-down flip into borrowed staging slab, descriptor callback release, geometry scratch staging, rigged weights/bounds/index clamp, 23 call sites, trim plan, guard audit; D-C442-1..6 incl. D-C442-2 flagged Android defect — undefined `buf` uploadImage after setImage at 0cb89702, Linux single-upload only); tools/cpu_evict_staging_harness.cpp (750 checks) + stub; docs/C442-CPU-EVICT-STAGING-PARAMETERS.md; CMakeLists.txt target; README.md (170 harnesses / 30584 checks).

Deliberately NOT declared: Qt/Filament/Vulkan/GLES verb (D-C442-1 — contract labelled, Qt wiring catch-up). Base untouched (U-67).

Verified: cpu_evict_staging_harness 750/750 [ok]; full suite TOTAL 30584 [ok] across 170 harnesses (29834 cycle-441 baseline + 750 new — exact), 0 [FAIL], zero compile warnings, all exits 0, unanchored [ok] grep. Nothing downloaded; disk 67 GB at start.

PENDING (honest, not faked): Qt 6 build (no Qt 6 on VM); base .so link (no C ABI export yet — contract only); CpuEvictStaging.cpp + Qt/Filament renderer wiring; live upload/eviction/memory leg; Android D-C442-2 fix is Android loop's.
Push record (cycle 442): local commit e9fb92db15e32e94cb45e97851d002bab9fb6417 (tree b24792e59a505b89eaf5ccf1a58ed6c6d54a4888), pushed to Kaleaon/linkpoint-linux main as 566477b31491b73af0d70038437d84216721e2dd (remote tree == local tree, verified by api_push_linkpoint_linux.py; remote head read fresh before pushing was 5d749d89f9ce20fc2244def6eff267088daed80a, its tree 5f3e8eef == local parent tree — no push race; ref PATCHed after the expected create-ref 422; remote commit + 7-file list re-read after = 566477b3).

## Mirror cycle 443 (Dec 11, 2026) — SceneStore dirty scans + structural/motion split (PR #66), LANDED
Target: Android PR #66 merge 43b637ee46a85ad5c50da21acb7c89cdeb6f6890 (parents e46dd861 + 0f909b94, 15 files +835/-57), read exact via PAT route (gh.py GET, GH_LIMIT=1000000, uppercase) plus SceneStore/ViewerSession/WorldRenderer/GlesWorldRenderer at that commit. Linux translation: no Qt scene/renderer surface in src/ — pure contract, contract-only labelled. PR77 delta (cycle 435) not re-mirrored.

Landed: C443 contract (structuralVersion split, batch once-only bumps, bounded per-consumer motion queues 2048 + overflow, dirty media/water/killed sets + record rules + depth-8 descendants, media/water check plans caps 8/8 + requeue-vs-drop + prune order, caps-arrival markAll, 255-chunk dispatch, Filament/GLES frame + patch plans, LOD inputs, transparent-face derivation, guard audit; D-C443-1..6), docs/C443-SCENE-DIRTY-MOTION-PARAMETERS.md, tools/scene_dirty_motion_harness.cpp (427 checks) + stub, CMakeLists.txt target, README.md (171 harnesses / 31011 checks).

Deliberately NOT declared: Qt/Filament/Vulkan/GLES verb (D-C443-2 — contract labelled, Qt wiring catch-up). Base untouched (U-67); SceneStore logic is a base candidate.

Verified: scene_dirty_motion_harness 427/427 [ok]; full suite TOTAL 31011 [ok] across 171 harnesses (30584 cycle-442 baseline + 427 new — exact), 0 [FAIL], zero compile warnings, all exits 0, unanchored [ok] grep. Nothing downloaded; disk 67 GB at start.

PENDING (honest, not faked): Qt 6 build (no Qt 6 on VM); base .so link (no C ABI export yet — contract only); SceneDirty.cpp + Qt/Filament renderer wiring; live motion/media/water leg.
Push record (cycle 443): local commit 8e4a066b10dfc72e2929eb19937848d966baf161 (tree 985cee8dbafe4fc29bd380c9b6af4d8e57a16c34), pushed to Kaleaon/linkpoint-linux main as 97a1862e141a40edc69383deef8f21c30d0092f7 (remote tree == local tree, verified by api_push_linkpoint_linux.py; remote head read fresh before pushing was eda6ca44ef3d946b357cc8232d3c4932746126e2, its tree 39e42c84 == local parent tree — no push race; ref PATCHed after the expected create-ref 422; remote commit + 7-file list re-read after = 97a1862e).

## Mirror cycle 444 (Dec 11, 2026) — PR68 first narrow-row migrations residual (#46), LANDED
Target: Android PR #68 merge dfa9fe26c89cfcc237f3cf00268e6c686547a6d5 (parents 0cb89702 + 59773f46, 6 files +710/-58), read exact via PAT route (gh.py GET, GH_LIMIT=1000000, uppercase). Linux translation: no Qt list/delegate surface in src/ — pure contract for the future Qt 6 QListView/delegate shell, contract-only labelled. Cycle 428 SafeListItem budgets/ban/e258-C credited, NOT re-mirrored.

Landed: C444 contract (7 first-migration row specs Chat Messages/Groups, Info Objects, More Contacts/Blocked, People Friends/Radar with elision/maxLines/weight/leading/trailing/bottom pads+spacing/chip 6/6/2/6/action-min 48/radar alpha 450; headline/contacts-supporting/notice/object-label text builders; conditional trailing plans incl. group chips null when no notice+inactive; Qt elide + lines + bottom-strip scroll plans; ORIGINAL Row-in-trailingContent scan + tag-preservation audit incl. Info asymmetry; D-C444-1..6), docs/C444-NARROW-ROW-MIGRATION-PARAMETERS.md, tools/narrow_row_migration_harness.cpp (273 checks) + stub, CMakeLists.txt target, README.md (172 harnesses / 31284 checks).

Deliberately NOT declared: Qt/session/socket verb (D-C444-1 — contract labelled, Qt delegate wiring catch-up). Base untouched (U-67); row catalogue is a base candidate.

Verified: narrow_row_migration_harness 273/273 [ok]; full suite TOTAL 31284 [ok] across 172 harnesses (31011 cycle-443 baseline + 273 new — exact), 0 [FAIL], zero compile warnings, all exits 0, unanchored [ok] grep. Nothing downloaded; disk 67 GB at start.

PENDING (honest, not faked): Qt 6 build (no Qt 6 on VM); base .so link (no C ABI export yet — contract only); Qt delegate wiring for the seven rows; live narrow-window/large-font leg.
Push record (cycle 444): local commit 224397c85848fe348bb23209a52424bd7b5a6dd7 (tree 818932ba43048857d8a217546eacac5bb615c1ed), pushed to Kaleaon/linkpoint-linux main as 86ff24b076113f777c9cd82c54b9a5a45d2debdd (remote tree == local tree, verified by api_push_linkpoint_linux.py; remote head read fresh before pushing was bae5ccc87db44342b9313fa7e29e70307f19a5c4, its tree 97df0e25 == local parent tree — no push race; ref PATCHed after the expected create-ref 422; remote commit + 7-file list re-read after = 86ff24b0).

## Mirror cycle 445 (Dec 11, 2026) — MCP relay/protocol/policy core, sub-chunk A (5959400e), LANDED
Target: Android 5959400e1f409846bf418f3b11eb1c38b9743f84 sub-chunk A ONLY (core McpRelayProtocol + McpProtocol + McpLocalServer policy + McpPolicyController), read exact via PAT route (gh.py GET, GH_LIMIT=1000000, uppercase) plus full core files at that commit. Sub-chunks B-E not in this cycle; PR80 lifecycle (cycle 436) credited, not re-mirrored. Linux translation: no Qt MCP surface in src/ — pure contract, contract-only labelled.

Landed: C445 contract (catalogue SERVER_VERSION 1.1.0, 4 scopes, 3 profiles, 7 categories, 30 tools/84 props/16 required, floor rez_prim+rename_object, 10 resources, 4 prompts, schema helpers, imageBase64/imageMimeType content plan; URL validation wss/https + loopback/private-LAN plain-scheme rules, userinfo + metadata-host + 169.254/16 block, /mcp normalisation; relay frame envelope/ping/correlation plans; server policy accessScope/allowedPublicHosts/publicEndpointUrl, auth rate limit 5/60s, verifyRawToken/Bearer, host/origin allowlists, HTTP check order, processJsonRpc routing; policy applyPermissionProfile, floor clamp, audit redaction/caps; D-C445-1..6), docs/C445-MCP-CORE-PARAMETERS.md, tools/mcp_core_harness.cpp (814 checks) + stub, CMakeLists.txt target, README.md (173 harnesses / 32098 checks).

Deliberately NOT declared: Qt/socket verb (D-C445-1 — contract labelled, Qt wiring catch-up). Base untouched (U-67); catalogue/policy/URL rules are base candidates.

Verified: mcp_core_harness 814/814 [ok]; full suite TOTAL 32098 [ok] across 173 harnesses (31284 cycle-444 baseline + 814 new — exact), 0 [FAIL], zero compile warnings, all exits 0, unanchored [ok] grep. Nothing downloaded; disk 67 GB at start.

PENDING (honest, not faked): Qt 6 build (no Qt 6 on VM); base .so link (no C ABI export yet — contract only); Qt TCP/WebSocket MCP server + relay client wiring; live MCP client leg.
Push record (cycle 445): local commit 1caab5b65d898ad99c9ccad41a031d66d313923d (tree 377456a754ec01370952c979ef87cff9ef85c2ab), pushed to Kaleaon/linkpoint-linux main as 0e19fb7f3a43e4ae5691be6f774ffecad682c77a (remote tree == local tree, verified by api_push_linkpoint_linux.py; remote head read fresh before pushing was a510d7d3c1d55304cd19ea111d2a598e00318f35, its tree 210fca8d == local parent tree — no push race; ref PATCHed after the expected create-ref 422; remote commit + 7-file list re-read after = 0e19fb7f).

## Mirror cycle 446 (Dec 11, 2026) — MCP app-shell, sub-chunk B (5959400e), LANDED
Target: Android 5959400e1f409846bf418f3b11eb1c38b9743f84 sub-chunk B ONLY (McpOkHttpRelayClient +194, McpAppTestRunner +308, McpSessionBridgeImpl +801/-4, McpBridgeService +119/-20 PR80/cycle-436 residual only, ViewerHost +193/-6 MCP part), read exact via PAT route (gh.py GET, GH_LIMIT=1000000, uppercase; commit + full blobs + patches). Linux translation: no Qt MCP surface in src/ — pure contract, contract-only labelled.

Landed: C446 contract (relay client state/event/reconnect plans 2/2/4/8/16s + status texts + hello/headers/timeouts; test runner suite/case tables, report + case predicates; bridge-service scope precedence/bind/advertise/validate/relay/lan-flag/persist plans; ViewerHost change/restart + navigation request/consume plans; session-bridge 30-tool/10-resource tables (13/3 new), sub-action/field tables, clamps, manage/movement/settings/capture/assert/teleport-history/social/wear gate plans, kill-switch plan; D-C446-1..6), docs/C446-MCP-APP-SHELL-PARAMETERS.md, tools/mcp_app_shell_harness.cpp (1804 checks) + stub, CMakeLists.txt target, README.md (174 harnesses / 33902 checks).

Deliberately NOT declared: Qt/socket/thread/session/UI verb (D-C446-1 — contract labelled, Qt wiring catch-up); non-MCP ViewerHost teleport-history/local-grid bodies (D-C446-2, other sub-chunks). Base untouched (U-67); relay/test-runner/bridge plans are base candidates.

Verified: mcp_app_shell_harness 1804/1804 [ok]; full suite TOTAL 33902 [ok] across 174 harnesses (32098 cycle-445 baseline + 1804 new — exact), 0 [FAIL], zero compile warnings, all exits 0, unanchored [ok] grep. Nothing downloaded; disk 67 GB at start.

PENDING (honest, not faked): Qt 6 build (no Qt 6 on VM); base .so link (no C ABI export yet — contract only); Qt QWebSocket relay client + TCP MCP server + navigation/telemetry/approval/audit UI wiring; live MCP client and relay legs.
Push record (cycle 446): local commit a6d3311ef907eaea32e87a1dc49340aee878cb1e (tree e89a6ce48d9c586fe37d816fa9397621e2b7784d), pushed to Kaleaon/linkpoint-linux main as fad729a84491e9328be51bc98759ad4c28da3dcc (remote tree == local tree, verified by api_push_linkpoint_linux.py; remote head read fresh before pushing was 6f16e4071a3f672ccf1358e52ef9470e2fa5bc28, its tree c2ca617a == local parent tree — no push race; ref PATCHed after the expected create-ref 422; remote commit + 7-file list re-read after = fad729a8).

## Mirror cycle 447 (Dec 11, 2026) — MCP UI/data, sub-chunk C + D teleport/inventory (5959400e), LANDED
Target: Android 5959400e1f409846bf418f3b11eb1c38b9743f84 sub-chunk C UI/data (McpControlCenterScreen +270/-36, TeleportHistoryDropdown +408, TeleportModalSheet +209/-27, Root +107/-52, Prefs +46, SavedAccountProfiles RecentTeleportCodec +58, InventoryActionLogic +35/-3, LoginScreen +32/-3, WorldScreen +38/-1, OutfitBomDialogs +28/-19, MoreScreens +18, AutoBugReporter +4) PLUS pulled-forward D contract credited (Models TeleportHistoryEntry/Filter MAX 32 / 2m same-spot, InventoryState link resolution), read exact via PAT route (gh.py GET, GH_LIMIT=1000000, uppercase; commit patches + full InventoryActionLogic/AutoBugReporter/Models/ChatLogStore). Cycle-445 McpRelayProtocol validation reused. Linux translation: no Qt MCP/teleport-history surface in src/ — pure contract, contract-only labelled.

Landed: C447 contract (4-scope picker + per-scope display URL + public/relay URL-field validation plans + status summary + profile rows; searchable teleport dropdown + formatRecentTeleportAge; teleport banner 200/260ms reduced-motion; Root MCP pending-approval/tab/zen/more/tool/overlay nav + split >=840dp 0.64/0.36; Prefs scope/URL/recent-teleport persistence; RecentTeleportCodec pipe codec; InventoryActionLogic asset types 24/25/49/56/57 + link labels/tap/wearable; LoginScreen MCP_AGENT overlay; WorldScreen tools drawer/stats, OutfitBom entries, More nav, AutoBugReporter breadcrumbs 30/60; D TeleportHistoryEntry/Filter + InventoryState resolve/linkTarget/effective/wearable; D-C447-1..6), docs/C447-MCP-UI-DATA-PARAMETERS.md, tools/mcp_ui_data_harness.cpp (1146 checks) + stub, CMakeLists.txt target, README.md (175 harnesses / 35048 checks).

Deliberately NOT declared: Qt/socket/session/UI verb (D-C447-1 — contract labelled, Qt wiring catch-up); rest of sub-chunk D beyond teleport-history + inventory link resolution. Base untouched (U-67); filter/codec/link-resolution are base candidates.

Verified: mcp_ui_data_harness 1146/1146 [ok]; full suite TOTAL 35048 [ok] across 175 harnesses (33902 cycle-446 baseline + 1146 new — exact, per-harness diff vs c446 only the new harness), 0 [FAIL], zero compile warnings, all exits 0, unanchored [ok] grep. Nothing downloaded; disk 67 GB at start.

PENDING (honest, not faked): Qt 6 build (no Qt 6 on VM); base .so link (no C ABI export yet — contract only); Qt control-center/dropdown/banner/root-overlay/inventory wiring; live MCP approval and teleport-history legs.
