# E-7 sun shadows — Linux parameters

Mirror cycle 39 (Dec 1, 2026). Target: E-7 sun shadows (design §6),
LANDED in Linkpoint-Android remote main 633acd27 (sessions 251/252/253,
COMPLETE ~15:30 CST; capture note
`~/workspace/goals/linkpoint-viewer-new-version-continual-development/hidden_files/sun-shadows-s251.md`).
Linux contract: `include/linkpoint_base.h`, "Sun shadows" section.
Harness: `tools/sun_shadow_harness.cpp` (reproduces the trunk's
`SunShadowTest` 9/9 vectors plus the hysteresis, defaults, and
session-honesty checks).

## 1. What E-7 is

One directional sun light carries the viewer's 4-split cascaded shadow
map (CSM) when `RenderShadowDetail >= 1`. The split distances come from
the viewer's power-law formula (`pipeline.cpp:10102–10134`, per-split
power law, first plane ×1.25) verbatim, with the trunk's camera planes
as the near/far inputs. The moon needs no separate map: the viewer
switches by direction only (`caster_dir = sunUp ? mSunDir : mMoonDir`,
`:10023`), and the trunk's sun entity already follows
`Lighting.lightDir` (sun/moon/black, E-1) — the same Filament CSM
serves the moon at night.

## 2. The contract surface

Pure functions (computed by the stub FOR REAL; the harness checks the
trunk goldens against them):

| Function | Trunk source | Rule |
|---|---|---|
| `lp_sun_shadow_resolve_splits` | `SunShadow.kt: resolveSunShadowSplits` | Viewer formula verbatim; clamps near 0.01..4.0, far 16..512 then min(cameraFar); `da = 1 - max(\|lightDir·up\|, \|lightDir·left\|)` coerced [0,1], `sxp = y + (x-y)·da^z`; plane i = near + range·((i+1)/4)^sxp; plane 0 ×1.25; fractions are the first three planes over (near..far), computed AFTER the padding |
| `lp_sun_shadow_blur_happy_size` | `SunShadow.kt: blurHappySize` | `U32(x·scale + 16.0f) & ~0xF`; -1 sentinel for x < 0 or scale < 0 |
| `lp_sun_shadow_enabled` | `SunShadow.kt: sunShadowsEnabled` | detail >= 1 |
| `lp_sun_shadow_split_count` | `SunShadow.kt: sunSplitCount` | splits + 1 clamped [1, 4]; default 3 → all four render |
| `lp_sun_shadow_resolve_options` | `SunShadow.kt: resolveSunShadowOptions` | Split fractions + square map size = max(BlurHappySize(w), BlurHappySize(h)) |
| `lp_sun_shadow_needs_apply` | `WorldRenderer.kt: syncSunShadows` needsOptions | 1 when nothing applied yet, the map size changed, or any fraction moved by MORE than epsilon; 0 otherwise; -1 on NULL options / negative epsilon |
| `lp_sun_shadow_default_settings` | `settings.xml` at cf58687 | Fills `LpSunShadowSettings` with every viewer default (see §3) |

Session functions (fail honestly as `LP_NOT_LINKED` until the base
exports the ABI; `get_detail` echoes the default 2, never a live value):

| Function | Behaviour |
|---|---|
| `lp_sun_shadow_sync` | The per-sync apply: resolve options, apply in place when the hysteresis predicate says so, toggle the caster with the detail gate. `LP_INVALID_ARGUMENT` on NULL basis vectors, negative viewport, or negative scale. `out_applied` is left untouched — nothing was applied. |
| `lp_sun_shadow_set_detail` | Set `RenderShadowDetail` (Prefs key `shadow_detail`, default 2). `LP_INVALID_ARGUMENT` below 0. |
| `lp_sun_shadow_get_detail` | Read the current level. `LP_INVALID_ARGUMENT` on NULL out. |

Structs: `LpSunShadowSplits` (clip_planes[4], fractions[3],
near_plane, far_plane), `LpSunShadowOptions` (map_size,
split_fractions[3]), `LpSunShadowSettings` (all 20 viewer defaults).

Freeze delta: +3 counted names (`lp_sun_shadow_sync`,
`lp_sun_shadow_set_detail`, `lp_sun_shadow_get_detail`) → 214
standalone / 224 standing order, PROPOSED-ONLY.

## 3. Viewer defaults (settings.xml at cf58687, raw read)

```
RenderShadowDetail          2
RenderShadowSplits          3          (0–3; cap rule j > splits)
RenderShadowSplitExponent   (3, 3, 2)  (x=perspective, y=ortho, z=transition)
RenderShadowResolutionScale 1.0
RenderShadowBias            -0.002
RenderShadowOffset          0.01
RenderShadowBiasError       -0.007
RenderShadowOffsetError     0.0
RenderShadowNoise           -0.0001
RenderShadowErrorCutoff     5.0
RenderShadowFOVCutoff       0.8
RenderShadowGaussian        (3, 2, 0)
RenderShadowBlurSize        1.4
RenderShadowBlurSamples     4          (actual 7)
RenderShadowBlurDistFactor  0
RenderShadowProjOffset      0.0
RenderShadowProjExponent    0.5
RenderFarClip               256.0
```

NO `RenderShadowMapSize`, NO `RenderShadowDarkness` — the capture's
structural corrections stand; never invent them. The bias / offset /
bias-error / offset-error / noise values are pinned in
`LpSunShadowSettings` for the record only: they are in the viewer's
shadow-map units and do NOT map onto Filament's world-unit
`constantBias` / unitless `normalBias`. The trunk starts on the
Filament defaults (`constantBias 0.001`, `normalBias 1.0`) and tunes
on-device. No bias symbol is declared (D-SUN-L6).

## 4. Qt 6 consumption (Linux parameters)

- **Settings → Graphics → Shadows section** (follow-up widget,
  specified not built): `shadow_detail` spinbox (0 = off, 1..3;
  Prefs key `shadow_detail`, XDG per-account config under
  `~/.config/linkpoint/`); the `RenderShadowSplits` cap below 4 is
  NOT surfaced in the UI — the shell always renders 4 cascades,
  matching the trunk (D-SUN-L7). The bias / offset / Gaussian /
  blur / projection settings are NOT surfaced — they are viewer
  internals with no Filament analogue at this chunk.
- **Per-sync apply** (follow-up, on the ~1/s environment cadence,
  NOT per frame — `WorldRenderer.syncSunShadows` runs on the
  environment cadence): resolve via `lp_sun_shadow_resolve_options`
  with the live camera basis (`getUpVector` / `getLeftVector`) and
  the light-travel direction (`-Lighting.lightDir`, D-SUN-L4);
  apply in place via `LightManager::setShadowOptions` on the light
  instance ONLY when `lp_sun_shadow_needs_apply` returns 1;
  toggle via `LightManager::setShadowCaster` whenever the detail
  gate flips. Both calls take the light INSTANCE from
  `getInstance`, with the 0-guard — passing the entity int is the
  entity-vs-instance bug Joe's crash fix removed (see §5).
- **Resizable window**: the map size follows the viewport — a
  resize that changes the wider dimension re-resolves the options
  and re-applies when the size changes (the hysteresis predicate
  catches the size change). Keyboard-first: the Shadows section
  is Tab/Enter/Esc navigable like every other Settings section.
- **Moon**: no UI, no second map, no toggle — the same CSM serves
  the moon at night because the sun entity direction already
  follows `Lighting.lightDir` (E-1).
- **Caster / receiver audit** (session 251, carried verbatim —
  contract statements, NOT symbols; the Filament defaults do the
  work): prims + terrain cast AND receive; water receives
  (default) and never casts; sky / clouds / stars / sun-moon
  discs are explicitly false/false; particles cast false (unlit,
  so the receive default is a no-op). HUD never casts, never
  receives. The shell sets these on the Filament renderables at
  creation; no C-ABI symbol exists for them.

## 5. Filament shadow-map application — the renderer remainder

Specified here, NOT declared in the header, NOT faked. The C++
shape (Filament 1.81, verified against the on-VM 1.81.0 headers
in mirror cycle 36 — `LightManager.h`, `Scene.h`, `Texture.h`):

```cpp
// One directional sun light, created once with the E-1 direction.
// Per environment sync (~1/s), NOT per frame:
filament::LightManager& lm = engine.getLightManager();
auto inst = lm.getInstance(sunEntity);
if (inst == 0) return;                    // 0-guard: no instance yet
filament::LightManager::ShadowOptions opts;
opts.mapSize = options.map_size;          // square, BlurHappySize max dim
opts.shadowCascades = 4;                  // LP_SUN_CASCADES
opts.setCascadeSplitPositions(options.split_fractions);  // SETTER, not a field
lm.setShadowOptions(inst, opts);          // in place, 1.81 (no rebuild)
lm.setShadowCaster(inst, enabled);        // runtime on/off toggle
```

Two 1.81 traps, both caught by session 253's check against the
real 1.81 AAR + `LightManager.h`:

1. **Setters take instances, not entities.** Every `LightManager`
   setter (`setShadowOptions`, `setShadowCaster`, `setDirection`,
   `setColor`) takes the `Instance` from `getInstance(entity)`.
   Passing `sunEntity` to `setShadowCaster` would have been the
   exact entity-vs-instance bug Joe's crash fix (remote 4a80bc16)
   removed. The sync uses `getInstance` with a 0-guard, mirroring
   the trunk's own `sunInst` pattern.
2. **`cascadeSplitPositions` is a setter, not a field.** In 1.81
   it is `setCascadeSplitPositions(float[])`; the s251 field
   assignment would not have compiled. (`mapSize` /
   `shadowCascades` are public fields; cascade defaults are
   `{0.125, 0.25, 0.50}`, `LightManager.h:276`.)

The 1.53.4 chunk rebuilt the sun entity on every option change
because 1.53.4's Java API exposed no `setShadowOptions`. Filament
1.81 DOES expose it — the rebuild is gone; the hysteresis epsilon
(`LP_SUN_SPLIT_APPLY_EPSILON` 0.02, a trunk tuning choice, not a
viewer value) keeps orbiting from churning the maps.

Open, with no Filament analogue (carried from the design): the
viewer's per-split ortho/perspective fit + visible-point-cloud
culling + 5-tap PCF + blur passes (Filament fits its own atlas
and does its own PCF); on-screen look + bias tuning unverified
(no device).

## 6. Test vectors (trunk SunShadowTest 9/9, reproduced in the harness)

- **Noon splits** (near 0.1, far 256, range 255.9; da = 0 → sxp = 3):
  planes 5.123046875 / 32.0875 / 108.05828125 / 256.0; fractions
  0.019629 / 0.125 / 0.421875 (fractions[0] is the PADDED plane).
- **Exponent follows direction** (exponent (1, 2, 1)): overhead
  (da = 0 → sxp = 2): 20.1171875 / 64.075 / 144.04375 / 256.0;
  horizon (da = 1 → sxp = 1): 80.09375 / 128.05 / 192.025 /
  256.0 — the splits spread uniformly.
- **Default exponent is direction-inert**: (3, 3, 2) gives
  identical planes overhead and on the horizon — the direction
  term exists in the formula but cannot move the splits at the
  shipped default. Pin it so a future default change is a
  deliberate edit.
- **Near/far clamps**: (0.001, 5, 100) → near 0.01, far 16, plane
  3 = 16; (10, 1000, 1100) → near 4, far 512.
- **Strictly increasing**: planes and fractions both increase.
- **BlurHappySize**: 1920→1936, 1080→1088, 1366→1376,
  (100, 0.5)→64, (1920, 0.5)→976, (0, 1.0)→16.
- **Resolve options**: 1920×1080 → mapSize 1936; 800×600 → 816.
- **Gate**: 0 off, 1 on, 2 on. **Split count**: 3→4, 2→3, 1→2,
  0→1, 10→4, -1→1.
- **Hysteresis** (harness-local, from `syncSunShadows`): NULL
  applied → apply; identical → skip; fraction +0.03 → apply;
  +0.01 → skip; exactly +0.02 → skip (strictly greater);
  mapSize differs → apply.

Deltas: 1e-3 for clip planes (float arithmetic), 1e-6 for
fractions[1]/[2], 1e-5 for fractions[0] — the trunk's deltas.

## 7. Decisions (D-SUN-L1–L8)

- **D-SUN-L1** — pure + session split, like D-GLINT-L1: the
  resolver, map-size, gate, split-count, options resolver,
  hysteresis predicate, and defaults filler are pure (stub
  computes for real); the per-sync apply and the detail setting
  are session functions. The Filament application is the
  renderer remainder — specified, not declared, never faked.
  Freeze delta +3 counted names, PROPOSED-ONLY.
- **D-SUN-L2** — float throughout, mirroring `SunShadow.kt`'s
  Float, so the trunk's test goldens reproduce at the trunk's
  1e-3 plane delta. The settings struct is float too, except
  `blur_samples` (an int in settings.xml).
- **D-SUN-L3** — the near/far inputs are the TRUNK's camera
  planes (CAMERA_NEAR 0.1f, LIGHT_FAR_CLIP 256f as far_clip,
  CAMERA_FAR 1100f), NOT the viewer's visible-AABB values — the
  trunk's deliberate simplification, carried verbatim. The
  clamps inside the resolver are the VIEWER's (near 0.01..4.0,
  far 16..512 then min(cameraFar)).
- **D-SUN-L4** — `light_dir` is the direction the light
  TRAVELS (the negative of the "direction towards the light"
  the E-1 snapshot stores in `Lighting.lightDir`), exactly as
  `WorldRenderer` passes `-lighting.lightDir`. `up` /
  `left_axis` are the camera basis.
- **D-SUN-L5** — the fractions are the FIRST THREE planes as
  fractions of (near..far), computed AFTER the ×1.25 padding
  of plane 0 — so fractions[0] is the padded value (0.019629
  at noon), matching the trunk's `SunSplits.fractions`.
- **D-SUN-L6** — bias is NOT ported (see §3). No bias symbol.
- **D-SUN-L7** — the `RenderShadowSplits` cap is NOT surfaced
  in the UI and the trunk always renders 4 cascades;
  `lp_sun_shadow_split_count` is kept for the record and for
  the mirror shells.
- **D-SUN-L8** — NO wire numbers anywhere in this section: E-7
  has no protocol traffic. (F393.1: the trunk's ScriptDialog
  430/431 is a BUG — template + base say 190/191 — and the
  Linux script-dialog contract still carries the 430/431
  defect; do NOT touch that contract this cycle and do NOT
  repeat the error in new code.)

## 8. Gaps and traps (G-SUN-L1–L4, K-SUN-1–4)

- **G-SUN-L1** — the viewer's visible-AABB near/far fit has no
  trunk analogue: the trunk uses the camera planes, a
  deliberate simplification. A visible-point-cloud query is a
  future chunk, not this one.
- **G-SUN-L2** — on-screen look + bias tuning unverified (no
  device); the Filament defaults are the starting point, not a
  tuned result.
- **G-SUN-L3** — the `RenderShadowSplits` cap below 4 is not
  surfaced in the UI (trunk always renders 4 cascades).
- **G-SUN-L4** — the per-split ortho/perspective fit +
  visible-point-cloud culling + 5-tap PCF + blur passes have no
  Filament analogue.
- **K-SUN-1** — the split formula is a per-split power law
  whose exponent varies with the light direction — NOT a
  uniform/log blend.
- **K-SUN-2** — `BlurHappySize` rounds DOWN to a multiple of 16
  (1936, not 1940, at 1920); the map size is the LARGER of the
  two viewport dimensions.
- **K-SUN-3** — `cascadeSplitPositions` is a setter in Filament
  1.81, not a field; every `LightManager` setter takes the
  light instance from `getInstance`, never the entity.
- **K-SUN-4** — the moon switch is free: same CSM, direction
  only. Never build a second moon map.

## 9. Live legs (not claimed)

- **L1 split leg**: noon splits 5.123 / 32.088 / 108.058 / 256.0
  at the default exponent; horizon splits spread uniformly
  (80.094 / 128.05 / 192.025 / 256.0) at exponent (1, 2, 1);
  near/far clamps hold at the camera extremes.
- **L2 map-size leg**: square map size is `BlurHappySize` of
  the wider viewport dimension (1936 at 1920×1080, 816 at
  800×600); the size changes only when the viewport does.
- **L3 gate leg**: detail 0 turns the CSM off (`setShadowCaster`
  false), detail 1 turns it on; orbiting does not churn the
  maps (hysteresis 0.02).
- **L4 moon leg**: at night the same CSM serves the moon — the
  direction follows `Lighting.lightDir` (E-1) and no second map
  is ever built.

All four wait on the base C ABI export (link the real
`liblinkpoint-base.so`), a live session, and the Filament 3D
view. No live leg is claimed by this cycle.

## 10. Not verified (pending, labelled in code and docs)

- Qt 6 build (no Qt 6 on VM).
- Base .so link (no C ABI export yet — the sun-shadow section
  adds +3 counted names to the freeze, PROPOSED-ONLY; freeze
  stands at 214 standalone / 224 standing order).
- Live legs L1–L4 wait on the .so + a live session + the
  Filament 3D view; L4 additionally needs a night leg (sun
  down, moon up).
- animesh_harness.cpp still has NO CMake target (pre-existing
  since cycle 2, not fixed here).
- Disk: 52 GB free at cycle start — BELOW the 55 GB floor.
  Nothing was downloaded this cycle; source-only work, /tmp
  harness binaries removed.
- Base-seed untouched (U-67 in flight there; Session 2 flag
  blocks base-seed ops).
- F393.1 (script-dialog wire numbers 430/431 vs template
  190/191) is NOT fixed this cycle — the fix starts at the
  Android trunk and re-mirrors; the Linux script-dialog
  contract is untouched.
