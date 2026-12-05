# RENDER-BACKEND-PARAMETERS.md — 3D rendering backend selector (mirror cycle 177)

Mirror target: Kaleaon/Linkpoint-Android remote main
`24c0ee3d15400dcffae0caa6d9c50744781fa69e` (Dec 5, 2026, 10:54 CST)
— "feat: implement 3D rendering backend selector" (32 files,
+7869/−783). Pinned from the trunk at that ref (local Android
tree, `git show 24c0ee3`), not from the brief alone.

## 1. What the trunk did

Before this commit the Android world viewport had exactly one
engine: the Filament `WorldRenderer`, constructed
unconditionally in `WorldScreen`. After it, the viewport
constructs through `RenderBackendProbe.createEngineWithFallback()`:

- The device's declared OpenGL ES version is probed BEFORE
  touching Filament (`Engine.create` requires GLES 3.0+),
  via Android's `ActivityManager.deviceConfigurationInfo.reqGlEsVersion`
  (packed hex, e.g. `0x00030002` → 3.2).
- Filament init is wrapped in a fail-safe guard, so an old GPU,
  an ES 2.0 driver, or a fatal EGL/material init error falls back
  to the new Lumiya-inspired `GlesWorldRenderer` instead of
  crashing the viewport.
- Both engines implement the new `WorldRenderEngine` interface
  (same camera rig, settings, HUD, pick, diagnostics, and
  attach/start/stop/destroy lifecycle), so the UI talks to the
  interface, not to `WorldRenderer`.
- The selected backend is a persisted preference
  (`Prefs.renderEngineBackendKey`, key `"render_engine_backend"`,
  default `"filament"`), exposed in `GraphicsSettingsPanel` as a
  "3D Render Engine" section: one radio row per backend plus a
  status card (`"Detected GPU: <label> · Active: <label>"`) and a
  dismissible in-viewport fallback banner (title "Switched to
  OpenGL ES").
- Switching re-initializes the engine: `Root.kt` keys the movable
  `WorldScreen` content on `renderEngineBackend`, tearing down the
  previous engine + SurfaceView and mounting the newly selected one.

Backend enum (verbatim from `WorldRenderEngine.kt`):

| Backend | Key | Label | Short label |
|---|---|---|---|
| FILAMENT (default) | `filament` | Filament (PBR) | Filament |
| OPENGL_ES | `opengl_es` | OpenGL ES (Lumiya) | OpenGL ES |

Summaries (verbatim): Filament — "Physically based PBR materials,
sky IBL, cascaded sun shadows, and bloom"; OpenGL ES —
"Lightweight GLES 3.0 (with ES 2.0 fallback) shader & draw-list
engine modeled on Lumiya".

`byKey` is case-insensitive; NULL, empty, or unknown keys resolve
to the FILAMENT default — never to an error, never to OPENGL_ES.

## 2. The probe and the fallback (trunk rules)

`RenderBackendProbe` (`RenderBackendProbe.kt`):

- `decodeGlEsVersion(packed)`: high word major, low word minor;
  `<= 0` → `(0, 0)`. Trunk test vectors: `0x00030002` → `(3, 2)`,
  `0x00030000` → `(3, 0)`, `0x00020000` → `(2, 0)`, `0` → `(0, 0)`.
- `FILAMENT_MIN_GLES_MAJOR = 3`.
- `evaluatePreFlight(requested, major, minor)`: FILAMENT requested
  with GLES major in `1..<3` → active OPENGL_ES,
  `fallbackOccurred = true`, reason "This device reports OpenGL ES
  M.m, while Filament requires OpenGL ES 3.0+. Linkpoint
  automatically switched to the OpenGL ES engine." Any other
  combination proceeds with `active == requested`, no fallback.
  Unknown version `(0, 0)` proceeds (the trunk does not fall back
  on unknown).
- `buildInitFailureFallback(requested, major, minor, error)`:
  active OPENGL_ES, `fallbackOccurred = true`, reason "Filament
  could not initialize on this GPU (<detail>). Linkpoint
  automatically switched to the OpenGL ES engine." The detail is
  the error message trimmed and truncated to 120 chars, or the
  exception class simple name when the message is blank.
- `RenderBackendStatus.detectedGlesLabel`: "OpenGL ES M.m", or
  "Unknown GLES" when major is 0. `showFallbackBanner` is
  `fallbackOccurred && !noticeDismissed`; dismissing hides the
  banner but keeps `fallbackOccurred` true for the Settings status.
- `GlesVersionPolicy.engineLabel(major)`: `>= 3` → "GLES 3.0",
  else "GLES 2.0" (trunk test vectors: 3 → "GLES 3.0",
  2 → "GLES 2.0"). `supportsGpuSkinning(major, maxVertexUniformVectors)`:
  `major >= 3 && vectors >= 256`.
- `WorldStats.engineLabel` defaults to `"Filament"`; the GLES
  engine reports its `GlesVersionPolicy` label. The status line
  reads `"[<label>] N/M objs · fps · MB"` and the perf overlay
  reads `"PERF [<label>] · ..."`.

## 3. The shared core (same commit)

The backend split forced three Filament-only pieces into
backend-agnostic shared code, used identically by both engines:

- **SharedSceneCuller** — unified 2-pass visibility culler and
  streaming-priority sorter. Pass 1: avatars vs draw distance,
  frustum bounds (beyond an 8 m near-camera guard,
  `NEAR_GUARD_DIST_SQ = 64f`, `AVATAR_FRUSTUM_RADIUS = 2.5f`),
  and `RenderDebugFilter`, recording culled avatar IDs so their
  attachments are skipped cheaply. Pass 2: non-HUD body
  attachments (skipping JellyDolled or culled owners) and world
  prims/meshes/sculpts (excluding water-hidden prims), sorted by
  streaming-priority tier then ascending distance squared.
  Candidate list is capped at 2048. Trunk test order (self avatar
  tier 0, other avatar tier 1, world prims tier 2 near → far):
  ids `[1, 2, 10, 11]`; the behind-camera other avatar is frustum
  culled and recorded; the beyond-draw-distance prim and the
  water-hidden prim are excluded; the self avatar is never
  frustum-culled even behind the camera.
- **LocalLightBudgeter** — scores local lights by effective reach
  (`score = max(distSq − radius²·0.5, 0) / max(intensity, 0.1)`,
  lower wins), gates `radius > 0.05` and `intensity > 0.001`,
  requires `distSq ≤ (maxRange + radius)²`, sorts by score then
  ascending id, caps per backend: 24 Filament, 8 GLES. Trunk
  test: 40 lights at increasing distance + radius-0, intensity-0,
  and out-of-range edge cases → Filament keeps ids 1..24, GLES
  keeps ids 1..8.
- **SharedAvatarPoseCoordinator** — `.anim` keyframe blending,
  `VisualParams` shape morphing, `alt_inverse_bind_matrix` joint
  position overrides, BoM classic-slot visibility, ARC JellyDoll
  evaluation, Animesh stepping, bone palette flattening, and
  rigid/rigged attachment world transforms, identically for both
  engines. No C ABI surface of its own: its observable pieces are
  the animesh contract (cycle 2) and the `.anim` constraint
  contract (cycle 175).
- **SharedSceneDiagnostics** — unified backend-agnostic scene
  diagnostics snapshot builder, diagnostic ray-target collector,
  and TalkBack virtual-node projector. The diagnostics surface
  itself is the existing cycle-73/176 contract; this cycle adds
  only the engine label that feeds it.

The GLES engine itself (`gles/`: `GlesWorldRenderer`,
`GlesContextManager`, `GlesDrawList`, `GlesEnvironmentPasses`,
`GlesGeometryCache`, `GlesSceneDiagnostics`, `GlesShaderLibrary`,
`GlesTextureCache`, ~5000 lines) is Android/OpenGL-specific and
is NOT mirrored on Linux.

## 4. Linux translation (Qt 6 consumption)

Linux has ONE engine: Filament on Vulkan. The contract keeps the
trunk's shape; the rules differ exactly where the platform differs:

1. **Probe input is the Vulkan API version** reported by the
   Filament Vulkan backend (`vkEnumerateInstanceVersion`), not a
   GLES version. The status struct keeps the trunk's major/minor
   fields; on Linux they carry Vulkan major/minor. The detected
   label therefore reads "Vulkan M.m" / "Unknown Vulkan" — never
   "OpenGL ES M.m".
2. **Pre-flight never gates FILAMENT on the detected version.**
   No Vulkan minimum is pinned (never invent one; the Filament
   Vulkan backend decides at init time), and unknown `(0, 0)`
   proceeds, mirroring the trunk's proceed-on-unknown. The trunk's
   `major in 1..<3 → fall back to GLES` rule has no Linux analogue:
   there is no GLES engine to fall back TO. A FILAMENT request on a
   GLES-2.0-class device therefore stays FILAMENT here.
3. **The only Linux pre-flight fallback is a REQUESTED backend
   that does not exist here**: OPENGL_ES requested → FILAMENT
   active, `fallbackOccurred = 1`, reason "The OpenGL ES engine
   is not available on Linux (Filament on Vulkan only). Linkpoint
   automatically switched to the Filament engine." A
   shared/persisted `"opengl_es"` value (e.g. from a synced
   profile) degrades gracefully instead of crashing.
4. **An init failure does NOT switch engines on Linux** (no second
   engine): active stays FILAMENT, `fallbackOccurred` stays 0,
   and the reason records the failure detail ("Filament could not
   initialize on this GPU (<detail>). No fallback engine is
   available on Linux."). The Linux shell surfaces that as a
   fatal error, NOT as the fallback banner.
5. **Invariant**: `fallbackOccurred == 1` exactly when
   `active != requested`. `fallback_reason` is non-empty when a
   fallback occurred OR engine creation failed.
6. **Settings page** (Preferences → Graphics → "3D Render Engine"):
   the Qt 6 page lists ONLY Filament on Linux — the OpenGL ES
   radio entry is omitted (no engine behind it). The status card
   below it reads "Detected GPU: Vulkan M.m · Active: Filament
   (PBR)" (or "Unknown Vulkan" when unprobed). The fallback banner
   is a dismissible in-viewport notice ("Switched to Filament" —
   the trunk title "Switched to OpenGL ES" is Android-only) with
   a "Graphics Settings" action that opens this page; dismissing
   hides it until the next fallback. Keyboard-first: the section
   is reachable by Tab, the single radio is selected with
   Space/Enter, Esc closes the page; the window is resizable and
   the section reflows.
7. **Re-init**: the Qt 6 shell keys the 3D viewport widget on the
   backend value (the trunk's `key(renderEngineBackend)`): a
   preference change tears down the current engine + SwapChain and
   mounts the newly selected backend (`lp_render_backend_reinit_engine`).
   Teardown order is stop → detach SwapChain → destroy Engine →
   create new → attach → start. Whether the camera pose survives
   a switch is a LIVE leg, not pinned here.
8. **Status lines**: the world status line prefixes the engine
   label — `"[Filament] 12/345 objs · 60 fps · 128MB"` — and the
   perf overlay reads `"PERF [Filament] · ..."`. On Linux the
   label is always "Filament" (the "GLES 3.0"/"GLES 2.0" labels
   exist only for the shared contract).
9. **Preference storage**: XDG config `~/.config/linkpoint/`,
   key `render_engine_backend`, default `"filament"`. The
   `lp_render_backend_set` verb persists the preference and
   re-evaluates pre-flight with the cached detected version; it
   does NOT re-init the engine — the keyed viewport does that.

## 5. What is NOT mirrored

- No GLES renderer symbol (no `GlesWorldRenderer`, EGL context
  manager, GLES shader catalog, GLES draw list, GLES environment
  passes, GLES geometry/texture caches).
- No Filament `Engine` / `SwapChain` symbol: the engine lives
  behind the create/re-init verbs, as on the trunk.
- No pose-coordinator symbol (see §3).
- No culler entry point: `collectCandidates` needs
  `SimObject`/`SceneStore` types the C ABI does not carry. The
  culler constants (`LP_SCENE_CULL_NEAR_GUARD_DIST_SQ` 64.0,
  `LP_SCENE_CULL_AVATAR_FRUSTUM_RADIUS` 2.5,
  `LP_SCENE_CULL_MAX_CANDIDATES` 2048) and the light budgeter are
  the contract's observable end.
- No priority-tier constants: the tiers come from
  `WorldRenderOptimization`, not from this commit's new files.
  The trunk test's resulting order (`[1, 2, 10, 11]`) is pinned
  in §3; the tier numbers are not invented here.
- No `NativeBufferPool` / `MaterialCacheKeys` symbol: the
  Filament shared core's allocation/caching internals, not a
  shell-observable surface.
- No GLES shader-catalog / draw-list-planner invariants: the
  `GlesEngineTest` vectors for those are Android-only.

## 6. Test vectors (trunk, replayed in the harness)

- `byKey`: null/unknown/"" → FILAMENT; `"filament"` (any case) →
  FILAMENT; `"opengl_es"` (any case) → OPENGL_ES.
  (`GlesEngineTest.renderEngineBackendDefaultsToFilamentAndRoundTripsKeys`)
- Decode: `0x00030002` → (3, 2); `0x00030000` → (3, 0);
  `0x00020000` → (2, 0); `0` → (0, 0).
- Pre-flight (trunk): FILAMENT + ES 2.0 → OPENGL_ES active,
  banner visible; dismissing hides the banner, keeps the
  fallback flag; FILAMENT + ES 3.2 → FILAMENT, no fallback;
  init failure with "EGL_BAD_CONFIG" → OPENGL_ES active,
  reason contains the detail.
  (`FilamentSharedCoreTest.renderBackendProbeDecodesVersionsAndTriggersAutoFallback`)
  — the Linux harness replays the FILAMENT + ES 2.0 case with
  the Linux outcome (stays FILAMENT) and pins the divergence.
- Light budgeter: 40 lights + 3 edge cases, range 96 m →
  Filament ids 1..24, GLES ids 1..8.
  (`FilamentSharedCoreTest.localLightBudgeterSelectsNearestBrightestWithinFilamentAndGlesCaps`)
- Culler: ids `[1, 2, 10, 11]` with the exclusions in §3.
  (`FilamentSharedCoreTest.sharedSceneCullerAppliesDrawDistanceFrustumWaterHiddenAndPriorityOrder`)
- Engine label: 3 → "GLES 3.0", 2 → "GLES 2.0"; GPU skinning
  needs major ≥ 3 AND ≥ 256 vertex uniform vectors.
  (`GlesEngineTest.glesVersionPolicyLabelsAndHardwareSkinningCapabilities`)

## 7. Verification

`tools/render_backend_harness.cpp` compiles clean with the
system g++ (`-std=c++17 -Wall -Wextra`, zero warnings) and runs
against `tools/linkpoint_base_stub.cpp`: the pure helpers
(backend lookups, decode, labels, skinning rule, banner,
pre-flight, init-failure builder, light budgeter including the
select-top replay) are computed for real; every session verb
fails honestly `LP_NOT_LINKED`. See `docs/VERIFICATION.md`
cycle-177 record for the check count.

## 8. Pending (honest, not faked)

- Qt 6 build (no Qt 6 on this VM) — the Preferences → Graphics
  section, status card, banner, and keyed viewport re-init are
  specified, not built.
- Base `.so` link (no C ABI export yet — the base has no
  backend-selector export; this header is the documented target
  contract the base-side export must satisfy).
- Live backend legs (probe reports the real Vulkan version;
  preference round-trip through the real XDG config; a backend
  switch tears down and remounts the engine; camera-pose
  continuity across a switch; light-budgeter select against live
  region traffic; culler order against a live scene) wait on the
  `.so` + Qt 6 + the Filament 3D view + a live session.
