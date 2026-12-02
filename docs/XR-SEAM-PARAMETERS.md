# XR Seam — Linux Parameters (Phase 6 spike step 1, design §9 / U-33)

Mirror cycle 71 (Dec 2, 2026). The XR seam (design §9, session 274):
`XrCameraRig` per-eye view/projection math, `XrSessionController`
state machine, `XrRuntimeProbe` + honest no-runtime stub — as a C ABI
contract in `include/linkpoint_base.h`, verified by
`tools/xr_seam_harness.cpp` (179 checks, all pass against the stub).

Design §9 is the authority. The Android trunk seam code was still in
flight / uncommitted when this contract was written; cycle 72
re-verified it against committed local trunk 94a86e5 (not yet on the
remote — remote Android main is still aee881cb; the push is Android
session 274's). The trunk `xr/` files were read read-only as a
reference for exact constants and test vectors only.

## The seam, in Linux terms

- `LpXrEyeView` is one eye's `lookAt` triple (eye / target / up),
  ready for a Filament camera. The Qt 6 shell will feed it to two
  Filament `View`s (one per eye) via `View::setStereoscopicOptions`
  once the bridge exists; this step claims no stereo rendering.
- `lp_xr_eye_view` / `lp_xr_flat_eye_views` / `lp_xr_fov_to_projection`
  / `lp_xr_symmetric_projection` / `lp_xr_project` are pure resolvers
  (no session, no device). The stub computes them for real.
- `LpXrSessionController` is an opaque handle over a probe function
  pointer (`LpXrProbeFn`). It owns no native handle; the native
  session (bridge step 2) attaches behind it on a device.
- `lp_xr_probe_no_runtime` is the shipped stub probe: it returns
  `Absent("No XR runtime found on this device", no code)` — the
  honest answer on this machine (no OpenXR SDK, no runtime, no
  native calls, nothing downloaded).

## Pinned facts (design §9 — do not re-decide)

- SL world, z-up, metres. Identity head orientation looks along +X
  with up +Z (the orbit camera's convention: yaw 0 = +X, `lookAt`
  up `(0, 0, 1)`).
- Orientation is a quaternion `[x, y, z, w]`, same convention as
  `Environment.directionFrom`. `forward = q·(1,0,0)`,
  `up = q·(0,0,1)`, `right = q·(0,1,0)`; right-handed.
- Left eye is head − (IPD/2)·right, right eye head + (IPD/2)·right;
  eye target = eye position + forward.
- Default IPD 0.064 m is the trunk FALLBACK ONLY. The live path uses
  the per-eye poses from `xrLocateViews` verbatim (the runtime
  already applies the wearer's IPD); the IPD split exists for the
  flat fallback and procedural poses only.
- Projection is the standard asymmetric frustum, row-major
  `double[16]`, OpenGL clip convention (near → NDC z −1, far → +1).
  The flat world's shape is 60° vertical
  (`WorldRenderer setProjection(60.0, aspect, …)`); the symmetric
  helper is the per-eye fallback only — the rig NEVER re-derives
  the flat projection.
- Flat mode (no session): both eyes take the orbit camera's
  eye/target/up — XR is a second presentation of the one world,
  never a second world pipeline. The two C views are independent
  value copies: `lp_xr_flat_eye_views` writes the triple into two
  separate `LpXrEyeView` structs, so mutating one eye can never
  move the other (cycle 72, T6). The trunk's `flatEyeViews` still
  returns `view to view` — one shared `EyeView` instance — in
  committed trunk 94a86e5; that is a Kotlin aliasing hazard the C
  contract deliberately does NOT copy.
- Session graph: `IDLE → PROBING → READY → SESSION_RUNNING →
  SESSION_STOPPED → IDLE`, with `NO_RUNTIME` as the probe-failure
  terminal from `PROBING` (reset returns to `IDLE`) and `ERROR`
  reachable from any state on a failed transition. Only the legal
  edges exist — anything else returns `LP_ILLEGAL_STATE` (the C
  form of Kotlin's `IllegalStateException`; new `LpStatus` value,
  added cycle 71). ERROR-latch reading, PINNED (cycle 72, trunk
  `XrSession.kt:59-60` KDoc): a *failed transition* is a legal
  transition attempted that fails internally — a throwing probe
  latches `ERROR` with `last_error` set, state, never thrown; an
  *illegal call* (a call from the wrong state) returns
  `LP_ILLEGAL_STATE` and never latches `ERROR`. No behaviour
  change, no new symbol — the contract already had both.
- `xrResult` is nullable by design: `has_xr_result == 0` means no
  native probe ran, so no code is invented.

## Deliberately NOT declared (bridge step 2, device-gated)

No native session / swapchain symbol, no controller-profile symbol,
no loader symbol, no swapchain-images-as-Filament-targets symbol,
no in-headset UI symbol. No Cardboard / GVR anywhere (design §9:
OpenXR is the only VR path).

## Qt 6 consumption (when the bridge lands)

- The shell creates one `LpXrSessionController` at startup with the
  native probe behind it (bridge step 2); until then the controller
  is driven by `lp_xr_probe_no_runtime` and lands in `NO_RUNTIME`,
  and the shell shows "No XR runtime found" with a Back button —
  never a crash, never a fake session.
- Flat mode stays the default: the 2D window (resizable, keyboard-
  first Tab/Enter/Esc) is the one world; XR presents it a second
  time through the two eye views when a session is running.
- Filament stereo view config: two `View`s fed by the per-eye
  `lookAt` triples and the per-eye asymmetric projections from the
  runtime's `XrFovf`; the flat `View` keeps its own 60° projection.
- No XR setting is persisted until a runtime exists; when one does,
  XR preferences live in the XDG config (`~/.config/linkpoint/`),
  alongside the other viewer settings. Nothing about XR is
  persisted per-account.
- The shell never invents runtime behaviour: on this machine the
  probe is Absent and the UI says so.

## Test vectors (transcribed from the trunk tests)

- **T1** identity pose splits the eyes along +Y: left
  `(0, −0.032, 0)`, right `(0, 0.032, 0)`; both look +X, up +Z.
- **T2** 90° yaw (q = (0,0,√2/2,√2/2)) about Z: forward +X → +Y,
  right +Y → −X; head `(10, 20, 1.7)` gives left eye
  `(10.032, 20, 1.7)`, right `(9.968, 20, 1.7)`.
- **T3** IPD 0 collapses both eyes to the head.
- **T4** non-unit quaternion `(0,0,0,2)` rotates like the unit one;
  zero-norm quaternion is the identity, not a crash.
- **T5** `rotateVector` agrees with `directionFrom` on +X (90° yaw
  takes +X to +Y, leaves +Z).
- **T6** flat eye views are identical left and right — and
  independent value copies (cycle 72): mutating the left view
  leaves the right view untouched.
- **T7** symmetric projection (90° vertical, aspect 1, near 0.1,
  far 100): `m[0] == m[5] == 1`, near → NDC z −1, far → +1,
  centre ray `(0,0,−1)` → NDC z `0.8018018018018018` (perspective
  depth is nonlinear — NDC z is NOT 0 at mid-depth); the 60°
  flat-world shape gives `m[0] = 1/tan(30°)/(16/9)`,
  `m[5] = 1/tan(30°)`.
- **T8** asymmetric FOV (−30°/+20°/±45°, near 0.1): `m[2] != 0`;
  each frustum plane at near maps to its NDC edge (±1).
- **T9** invalid inputs → `LP_INVALID_ARGUMENT`: negative IPD,
  NaN head/quaternion, bogus eye enum, NULL pointers, near 0,
  far == near, inverted FOV, vertical FOV 0, aspect 0,
  projection w == 0, NULL probe / NULL create args.
- **T10** 90° pitch (q = (0,√2/2,0,√2/2)) about Y, head
  `(10, 20, 1.7)` — forward +X → `(0,0,−1)` (straight down),
  up +Z → `(1,0,0)`, right +Y unchanged; left eye
  `(10, 19.968, 1.7)`, target `(10, 19.968, 0.7)`; right eye
  `(10, 20.032, 1.7)`, target `(10, 20.032, 0.7)`. Added cycle 72
  — the trunk suite has no pitch test.
- **T11** 90° roll (q = (√2/2,0,0,√2/2)) about X, head
  `(10, 20, 1.7)` — forward +X unchanged, up +Z → `(0,−1,0)`,
  right +Y → `(0,0,1)`; left eye `(10, 20, 1.668)`, target
  `(11, 20, 1.668)`; right eye `(10, 20, 1.732)`, target
  `(11, 20, 1.732)`. Added cycle 72 — the trunk suite has no
  roll test either.
- **S1** happy path: `IDLE → PROBING → READY → SESSION_RUNNING →
  SESSION_STOPPED → IDLE`, runtime name carried, reset clears name
  and last error.
- **S2** Absent probe (with native code 123 carried, never
  interpreted) lands `NO_RUNTIME`; `beginSession` from there is
  `LP_ILLEGAL_STATE`; reset returns to `IDLE`.
- **S3** LoaderMissing lands `NO_RUNTIME`; reset returns to `IDLE`.
- **S4** error probe latches `ERROR` with `last_error` set ("loader
  segfault"); reset clears it.
- **S5** illegal transitions return `LP_ILLEGAL_STATE` (begin/end/
  reset from IDLE; probe/end/reset from READY; begin/probe/reset
  from RUNNING; probe/begin from STOPPED); NULL handles return
  `LP_INVALID_ARGUMENT`; destroying NULL is a no-op `LP_OK`.
- **S6** the shipped stub probe returns `Absent` with the oracle's
  exact reason and `has_xr_result == 0` — no code invented.
- **S7** a Present probe carries its runtime name through
  ("Quest Link").
- **S8** the shipped stub probe drives the controller to
  `NO_RUNTIME`; reset returns to `IDLE`.
- **C1–C6** constants: IPD 0.064, loader 1.1.65, flat FOV 60°,
  binding Vulkan, reference space LOCAL, no-runtime reason string.

## Live legs (all wait on the .so + a runtime + a device)

- **D-U33-L1** probe on a machine with a runtime: `Present` with
  the runtime's real name, then the full graph to `READY`.
- **D-U33-L2** session begin/end on a real headset (bridge step 2).
- **D-U33-L3** per-eye present: swapchain images as Filament
  external render targets, both eyes drawing the one world.
- **D-U33-L4** flat fallback on a no-runtime machine: both eyes
  take the orbit camera, UI shows "No XR runtime found" + Back.
- **D-U33-L5** controller profiles + in-headset UI (bridge step 2).

## Not verified (pending, labelled in code and docs)

- Qt 6 build (no Qt 6 on VM).
- Base `.so` link (no C ABI export yet — the header remains a
  documented target contract).
- Live XR legs D-U33-L1–L5 wait on the `.so` + the native bridge
  (session + swapchain creation) + an XR runtime + a device.
- The Linux OpenXR loader is not staged here (the 1.1.65 AAR is
  Android-only; a Linux loader/SDK is a later, disk-gated decision
  — no download was made this cycle).

## Cycle 72 close — the normalisation check (mirror cycle 73)

The cycle-72 close queued one verification: test
`lp_xr_rotate_vector` with a SCALED yaw quaternion `(0,0,2s,2s)`
(`s = sin(45°)`). The trunk's non-unit test uses `(0,0,0,2)`,
which does NOT expose a missing normalisation on a quaternion
with non-zero xyz — macOS + Windows both found and fixed this
in cycle 72 (a scaled yaw rotated +X to `(-3,4,0)` instead of
`(0,1,0)`).

**Verdict: NO FIX NEEDED on Linux — the stub already
normalises.** `xr_rotate` in `tools/linkpoint_base_stub.cpp`
normalises `q` first (zero-norm → identity), as the header
already documents and T4 already pinned for `(0,0,0,2)`. T12
(`tools/xr_seam_harness.cpp`) now pins the discriminating
case: scaled yaw `(0,0,2s,2s)` rotates +X to `(0,1,0)` and
leaves +Z, and `lp_xr_eye_view` with the same scaled yaw has
forward `(0,1,0)` — all 6 checks pass. The `(-3,4,0)` value is
the un-normalised result, verified by hand from the trunk
formula (`v' = v + w·t + q.xyz × t`, `t = 2·(q.xyz × v)`).

## Cycle 73 — XR step 2: the session manager (mirror cycle 73)

Mirror target: `OpenXrSessionManager.kt` (138 lines), remote
Android main cb2c91d2 (committed 2026-12-02T18:14:01Z, tree
89e769aa). The contract is in `include/linkpoint_base.h` (the
cycle-73 section) and pinned by `tools/xr_seam_harness.cpp`
(T13–T14). NO native code, NO loader symbol: the Linux OpenXR
loader is not staged (the 1.1.65 AAR is Android-only), so
session creation, the swapchain and the frame loop are
documented as bridge step 2, not declared.

- **Runtime probe (Android-only).** The trunk queries the
  package manager for the intent
  `org.khronos.openxr.OpenXRRuntimeService` and, failing that,
  for the known packages in order: `com.google.android.xr.runtime`,
  `com.oculus.vrruntimeservice`, `com.meta.xr.runtime`,
  `com.pvr.openxr`, `org.freedesktop.monado.openxr_runtime`.
  Labels: oculus/meta → "Meta OpenXR Runtime", google/android.xr
  → "Android XR OpenXR Runtime", pico → "PICO OpenXR Runtime",
  monado → "Monado OpenXR Runtime", anything else →
  `"OpenXR (<package>)"`. With NO runtime the label is "Stereo +
  Hardware IMU" when a rotation sensor exists, else "Stereo
  Side-by-Side"; the default runtimeName is "Cardboard / Stereo
  IMU". Linux runtime detection is the loader's
  `xrEnumerateInstanceExtensionProperties` — NOT declared here
  (no loader staged). The C probe surface stays the cycle-71
  `LpXrProbeFn` / `lp_xr_probe_no_runtime`; a Linux probe plugs
  in behind it when the loader lands.
- **Head tracking (no Linux sensor).** The trunk binds Android's
  hardware rotation-vector sensor (`TYPE_GAME_ROTATION_VECTOR`
  preferred, `TYPE_ROTATION_VECTOR` fallback) at
  `SENSOR_DELAY_GAME`. Linux has NO phone IMU:
  `has_rotation_sensor` is ALWAYS 0 on Linux, and head tracking
  comes from the runtime through the loader, never from a sensor
  — do not spec a Linux sensor. Sensor values arrive `[w, x, y, z]`
  in ENU (Z-up) space, matching SL's Z-up world frame; the manager
  builds `Quat(x, y, z, w)` and normalises it (the same
  normalise-first rule T12 pins).
- **Recenter.** `recenter()` sets `baseOrientationInv =
  conjugate(lastRawQuat)` and resets the delta to identity, so
  the user's current direction becomes forward. The live delta
  is `normalize(invBase * raw)` on every sensor event. The
  quaternion multiply + conjugate are pinned pure
  (`lp_xr_quat_multiply` / `lp_xr_quat_conjugate`, T13):
  `yaw90 ⊗ yaw90` is 180° yaw `(0,0,1,0)`, and
  `conjugate(q) ⊗ q` is identity (the recenter proof).
- **Yaw / pitch.** Every sensor event publishes `headYawDeg` /
  `headPitchDeg` from the delta quaternion:
  `yaw = atan2(2*(w*z + x*y), 1 - 2*(y^2 + z^2))`,
  `pitch = asin(clamp(2*(w*y - z*x), -1, 1))`, in degrees
  (`lp_xr_head_yaw_pitch`, T13): yaw90 → (90, 0), identity →
  (0, 0), pitch90 → (0, 90). **Gimbal lock:** at pitch exactly
  ±90° yaw is DEFINED as 0 — the atan2 denominator vanishes
  there and its 0-vs-180 answer flips on floating-point
  rounding (the stub's first version returned 180° for pitch90
  on this machine: `1 - 2*s²` rounds to `-2.2e-16`, so
  `atan2(0, -ε)` is π). The trunk has no test for this edge;
  the C contract defines it instead of returning a
  rounding-dependent answer.
- **Status shape.** `LpXrRuntimeStatus`: openXrDetected,
  runtimeName, hasRotationSensor, trackingActive, headYawDeg,
  headPitchDeg. The no-runtime status is pinned pure
  (`lp_xr_runtime_status_no_runtime`, T14): detected 0, name
  `LP_XR_NO_RUNTIME_REASON`, no sensor, not tracking, yaw/pitch 0.
- **Tracking lifecycle (shell-side).** `startTracking()` is a
  no-op when already active and when there is no sensor manager /
  sensor; it clears `baseOrientationInv` + the delta and registers
  the listener. `stopTracking()` unregisters, resets the delta to
  identity, invokes `onHeadPose(IDENTITY)` and clears yaw/pitch.
  `onHeadPose` fires with the delta on every sensor event and with
  IDENTITY on stop / recenter. No start/stop symbol is declared —
  there is no runtime to start against.
- **Session creation / swapchain / frame loop — NOT HERE.** The
  manager does NOT create an `XrSession`, a swapchain, or a frame
  loop: it probes + tracks. Those are bridge step 2 (design §9),
  device-gated, and need the loader first. No symbol for any of
  them is declared in this cycle.
