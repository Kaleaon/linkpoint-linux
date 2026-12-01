# E-3 renderer remainder — Filament point/spot lights (Linux parameters)

Mirror cycle 19 (Dec 1, 2026). Target: E-3 renderer remainder
(design §6), landed in Kaleaon/Linkpoint-Android remote main
`022cacfc` (local `feca2e9`, tree `e95b75c8`; Android sessions
238/239 COMPLETE ~01:40 CST). This doc is the Linux shell-side
piece: the C ABI contract in `include/linkpoint_base.h` (E-3
renderer remainder section), the harness
`tools/e3_remainder_harness.cpp`, and the Qt 6 / Filament
consumption specified here — not built (no Qt 6 on this VM, no
base `.so` link yet).

## 1. What the trunk did

`core/scene/FilamentLights.kt`: `FilamentLightSpec` (world-space
position, linear RGB colour, candela, falloff = radius × 1.5
discard radius, spot cone half-angles, projection texture id
for the future projector pass), `filamentIntensityCandela`
(calibrated to the viewer at half the influence size),
`spotConeAngles` (outer = fov/2, inner = outer hard edge,
clamped 0.00873..π/2), `resolveFilamentLights` (cap 256 first,
then the viewer render-time skips). `LightParams.kt`:
`LightCandidate`/`NearbyLight` carry `rotation` (render rotation;
spot direction = rotation × (0,0,−1)) and `lightImage` through
`selectNearbyLights`. `WorldRenderer.syncLights`: builds candidates
from `session.scene.snapshot()` (light + worldTransform), syncs
on the same cadence as `syncObjects` (scene version change or
500 ms), applied-spec tracking by localId (only re-issues what
moved), point↔spot flip destroys + recreates (no
`LightManager.setType`), `castShadows(false)` everywhere,
teardown destroys light entities, `WorldStats.lights` count.
`prim_lit`/`prim_lit_mask` are `shadingModel : lit` so Filament
forward+ evaluates the entities with no material change.
`FilamentLightsTest` 17/17.

## 2. The C ABI surface (this cycle)

| Symbol | Shape |
|---|---|
| `LpFilamentLightSpec` | localId, isSpot, position[3], direction[3] + has_direction, color RGB (linear, intensity NOT baked in), intensity_candela, falloff (radius × 1.5), spotInner/spotOuter (radians; 0 for points), projection_texture[64] ("" when none) |
| `lp_filament_intensity_candela(params)` | pure; 3.25 × legacyDistanceAttenuation(0.5, falloff×0.5) × 0.64 × radius² × alpha |
| `lp_spot_cone_angles(image, &inner, &outer)` | pure; outer = fov/2, inner = outer, clamped 0.00873..π/2; NULL image → ctor default fov π/2 |
| `lp_resolve_filament_lights(inputs, count, out, capacity, &out_count)` | pure; cap 256 first, then render-time skips (radius ≤ 0, effective colour × intensity < 0.001) |
| `LpFilamentLightSync` (opaque) | one per session; create/destroy |
| `lp_sync_lights(sync, specs, count)` | reconcile: create new, re-issue only what moved, destroy what left; point↔spot flip destroys + recreates; castShadows(false) |
| `lp_sync_lights_count(sync)` | live entity count (`WorldStats.lights`); -1 vs stub |
| `lp_sync_lights_applied(sync, local_id, &out)` | last reconciled spec for one light (proves "only re-issue what moved") |

Constants: `LP_FILAMENT_LIGHT_FAR_CLIP` 256.0f (RenderFarClip),
`LP_FILAMENT_MAX_SYNCED_LIGHTS` 256 (= `LP_LIGHT_LOCAL_COUNT_DEFAULT`),
`LP_SPOT_CONE_MIN_RAD` 0.00873f, `LP_SPOT_CONE_MAX_RAD` π/2,
`LP_FILAMENT_INTENSITY_CALIBRATION` 0.64f,
`LP_FILAMENT_ENGINE_MAX_LIGHTS` 2048.

`LpFadedNearbyLight` (cycle 12) gained one appended field this
cycle: `rotation_xyzw[4]` — the render rotation from the scene
worldTransform, so resolve can compute the spot direction. The
fade set does NOT track rotation; the shell fills it from the
scene snapshot each frame, the same way the trunk maps faded
lights to `NearbyLight(rotation)`. Appended at the end, so
existing zero-initialised uses still compile.

## 3. The candela calibration (read this before touching it)

`filamentIntensityCandela` is chosen so the Filament radiance
equals the viewer's PBR radiance at half the influence size
(`lightDist = size/2`, `size = radius × 1.5`):

- viewer = 3.25 × `legacyDistanceAttenuation(0.5, falloff×0.5)`
  × colour × alpha;
- Filament = candela / d² × (1 − (d/falloff)⁴)² with d = size/2,
  falloff = size, so the window is (1 − 0.5⁴)² = 0.87890625 and
  d² = (0.75×radius)² = 0.5625×radius²;
- 0.5625 / 0.87890625 = 0.64 exactly.

`legacyDistanceAttenuation(d, f) = t² × 2` with
`t = 1 − clamp((d + f) / (1 + f), 0, 1)`.

The two reference points (half-size and full radius) agree
within ~7%, so the constant is robust; the SHAPES differ
(Filament inverse-square + quartic window vs the viewer's
legacy ramp), so brightness diverges near the light (Filament
hotter as d→0) and at the edge — documented deviation, not a
bug. Colour is NOT included — Filament takes it separately
via `.color()`. Do not "fix" the 0.64, and do not calibrate to
3.0: `pbrCalcPointLightOrSpotLight` (×3.0) is NOT called by any
deferred shader; ×3.25 is in all three deferred PBR shaders.

Goldens (from `FilamentLightsTest`, reproduced in the harness):
ctor defaults (white/1/10/0.75/0) → 55.008; falloff 0 → 104.0;
falloff 2 → 26.0; radius 5 + intensity 0.5 → 6.876; radius 0 → 0.

## 4. Filament consumption (Qt 6 shell — specified, not built)

- **One directional sun already exists** (cycle 3, E-1): the
  Filament directional light fed from `lp_env_light_state`.
  This cycle adds **point/spot entities** from
  `lp_resolve_filament_lights` + `lp_sync_lights`, clustered
  by Filament (forward+); Engine max 2048, synced cap 256.
- **Per-frame flow** (mirrors `WorldRenderer.update` +
  `syncLights`): snapshot the scene (light + worldTransform)
  → `lp_light_fade_nearby` (cycle 12, deferred, farClip 256)
  → `lp_resolve_filament_lights` → `lp_sync_lights` on the
  scene-version-change-or-500 ms gate (same gate as
  `syncObjects`). A region change resets the sync state first
  (the trunk resets its fader on region-handle change).
- **Entity build** (trunk `createLightEntity`): position,
  colour, `intensityCandela`, `falloff`, `castShadows(false)`;
  spots additionally get direction + `spotLightCone(inner,
  outer)`. There is no `setType`: a point↔spot flip destroys
  the entity and builds a new one. Teardown destroys every
  entity (`scene.removeEntity` + `LightManager.destroy` +
  `engine.destroyEntity`).
- **Status-bar diagnostics**: `lp_sync_lights_count` is the
  `WorldStats.lights` number the shell shows (lights live
  this frame). The cycle-12 fade visibility is NOT shown
  here — it belongs to the fade chunk (see §7).

## 5. Linux parameters

- Resizable desktop window; keyboard-first Tab/Enter/Esc;
  XDG config `~/.config/linkpoint/`; password never stored;
  per-install device id hashed by base. No new XDG key this
  cycle (light state is session state, not a preference).
- No Qt 6 on this VM — the Filament entities, the
  `prim_lit` material wiring and the status-bar lights count
  are specified here, not built; label the Qt 6 build pending.
- HUD attachments are indistinguishable in the trunk (no
  attach-point decode) — a HUD light would illuminate from
  the avatar's position. Flagged gap, carried from the trunk;
  do not invent an attach-point decode to fix it here.

## 6. Test vectors (harness)

All 17 `FilamentLightsTest` vectors, as C1–C5 / S1–S4 / P1 /
SP1–SP2 / R1–R3 / K1 / L1 in `tools/e3_remainder_harness.cpp`:

- **C1–C5 candela**: 55.008 / 104.0 / 26.0 / 6.876 / 0.
- **S1–S4 cone**: fov π/2 → outer π/4, inner == outer;
  fov π/3 → π/6; fov 0 clamps to 0.00873; fov π clamps to π/2;
  NULL image → π/4 (ctor default fov).
- **P1 point**: position (3,0,0), colour (1,1,1), falloff 15,
  candela 55.008, no direction, cone 0, no texture.
- **SP1 spot direction**: identity → (0,0,−1); 90° about Y →
  (−1,0,0); rotation about Z leaves −Z alone; cone π/4,
  inner == outer; texture carried.
- **SP2**: a zero-UUID image block is NOT a spot.
- **R1–R3 skips**: radius-0 not synced (selection keeps it —
  no radius check in `calc_light_dist` — the renderer skips
  it); black not synced; zero-intensity not synced.
- **K1 cap**: 300 closest-first lights → 256, ids 1..256.
- **L1 carry-through**: rotation + image survive selection
  into the spec (direction x −1, cone π/6, texture).
- **Sync (stateful, fails honestly vs stub)**: create NULL,
  count −1, sync rc 1, applied rc 1 + out untouched, destroy
  NULL is a no-op.

Live legs (real `.so` checks, recorded in the harness header):
L1 one point + one spot in range → exactly 2 entities, spot
direction reads back as rotation × (0,0,−1), point falloff =
radius × 1.5, second sync with unchanged specs leaves applied
specs identical; L2 point↔spot flip destroys + recreates the
entity each way; L3 logout destroys every entity (lights 0).
OpenSim sends no PARAMS_LIGHT in normal traffic — scripted
traffic required.

## 7. Fade note (read before adding fade here)

`LIGHT_FADE_TIME` = 0.2f scales colour ONLY in the forward
path (`setupHWLights`); the deferred passes use
`getLightLinearColor()` with NO fade factor, so there fade
gates membership only. The trunk is forward, so its
`syncLights` ticks the fader every frame and multiplies
`intensityCandela` by the frame visibility — but per-frame
entity-intensity scaling is the FUTURE fade chunk, NOT this
one. `lp_sync_lights` takes specs only and reconciles
entities; the fade application extends that call (or adds a
tick call) in that chunk. Do not add a visibility parameter
to the sync call in this chunk, and do not gate entity
creation on visibility here — the cycle-12 fade set already
gates membership (visibility-0 lights are omitted from its
output), which is the deferred behaviour this contract
carries.

## 8. Traps NOT copied

- `mCutoff` unused in the deferred spot path (forward
  hard-codes SpotCutoff 90 + SpotExponent 2); the cone comes
  from the projection fov, never from `mCutoff`.
- Intensity baked into RGB in the viewer
  (`getLightLinearColor` = RGB × alpha); the trunk un-bakes
  it into colour + candela.
- ×3.25 in all three deferred PBR shaders;
  `pbrCalcPointLightOrSpotLight` (×3.0) is NOT called by any
  deferred shader.
- `DEFERRED_LIGHT_FALLOFF` = 0.5f at pipeline.cpp:240
  (not :228); size = radius × 1.5; falloff uniform =
  stored × 0.5.
- 16-per-pass batching is a deferred-G-buffer artefact with
  no forward analogue — batching IS selection + 256 cap.

## 9. Open remainder (NOT in this chunk — recorded, not faked)

- **Projection texture / focus / ambiance**: NOT applied —
  no Filament cookie API (Filament 1.53.4 `LightManager`
  has none). The texture id rides in the spec for the future
  projector pass (viewer `gDeferredSpotLightProgram`
  analogue). Rectangular projector → circular cone is a
  documented deviation (vertical angle kept).
- **Fade**: per-frame entity-intensity scaling (the future
  fade chunk, §7).
- **Spot shadows**: NOT built (viewer has 2 spot shadow maps
  gated by RenderShadowDetail > 1).
- **Base preconditions** (known, recorded — do not fake):
  the base has NO exported C ABI yet (no @CName exports,
  no `.so`), and the base core decodes no 0x20/0x40 payloads
  (only `hasLight`) — the header remains a documented
  target contract the base-side export must satisfy; the
  harness fails honestly vs the stub (`base_not_linked`),
  never a live leg.
- **HUD attachments** (§5): indistinguishable; flagged gap.
- **Underwater / fog / PBR glint / shoreline**: still open
  (all-effects audit remainder).
