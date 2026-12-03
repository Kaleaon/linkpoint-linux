# RENDER SETTINGS — Linux parameters (mirror cycle 116)

Source: Android remote main `6bb511b5` ("feat: add asset upload workflow
and render settings", parent `d7fb4747`, tree `c10fd43f`) — RENDER-SETTINGS
HALF ONLY. Asset-upload half, haptics infra, world chat bar and misc UI
touches are NOT mirrored here (queued for later cycles). Trunk blobs
SHA-1-verified via the GitHub API PAT route (git blob frame, all MATCH;
saved in goal `hidden_files/scratch-c116-linux/`): Prefs.kt `0f5942f8`,
GraphicsSettingsSection.kt `6c2c1acc`, WorldRenderOptimization.kt
`6806e6f1`, AdaptiveVSyncController.kt `54076733`,
DevicePowerDisplayMonitor.kt `dcf4f7cd`, WorldRenderer.kt `390573c0`,
WorldRenderOptimizationTest.kt `9b489e0e`,
AdaptiveVSyncControllerTest.kt `4265ef6a`,
PredictiveTexturePreloader.kt `a75463f1`,
PredictiveTexturePreloaderTest.kt `bd1b119a`, TextureData.kt `d0a83fcd`
(TextureFetcher mip constants), GpuTextures.kt `e4f027af`.
SettingsThemeStyle.kt (+354) is NOT re-mirrored — covered by cycle-115
equivalents. The Android leg's corrected spec is
`~/workspace/goals/linkpoint-viewer-new-version-continual-development/hidden_files/c116-android/C116-ANDROID-RENDER-SETTINGS-SPEC.md`
(read it — it is the corrected authority for this cycle).

Contract: `LpRenderPrefs` + `LpGraphicsQualitySnapshot` +
`LpSavedGraphicsPreset` + `LpRenderResolutionProfile` +
`LpDevicePowerState` + `LpVSyncDecision` + `LpVSyncLoadState` +
`LpPredictivePreloadTelemetry` + `LpDisplayPowerTelemetry` in
`include/linkpoint_base.h` (§ RENDER SETTINGS); pure helpers computed
for real by the stub; session verbs fail honestly (`LP_NOT_LINKED`).
Harness: `tools/render_settings_harness.cpp` (167 checks).

## 0. Corrected constants — the brief's numbers were wrong

The cycle-116 brief said draw 64–256 m default 160, objects 300–2000
default 1200, LOD 0.5–2.0x default 1.0. The trunk says otherwise, and
the trunk is the authority (`WorldRenderOptimization` is the single
source of truth; `Prefs` delegates to it):

| Key | Range | Default |
|---|---|---|
| Draw distance (`draw_distance_meters`) | 32–512 m | 128 m |
| Max drawn objects (`max_drawn_objects`) | 300–2500 | 1000 |
| LOD factor (`mesh_lod_factor`, SL `RenderVolumeLODFactor`) | 0.5–4.0x | 1.25x |

The defaults equal the MID preset; `RECOMMENDED = MID`. Ultra sits
exactly at the clamp maxima (512 m / 2500 / 4.0x) — a shell capping
draw at 256 m or LOD at 2.0x cannot represent High-Ultra/Ultra.

THREE distinct LOD defaults live in the header — do not "fix" one to
match another:
- `LP_RENDER_PREFS_LOD_FACTOR_DEFAULT` 1.25 — trunk Prefs default
  (this cycle, MID preset value).
- `LP_MESH_LOD_FACTOR_DEFAULT` 1.0 — cycle-13 MeshLod resolver default.
- `LP_RENDER_LOD_FACTOR_DEFAULT` 0.5 — U-57, official
  `RenderSettings.DEFAULT` (`RenderVolumeLODFactor`); the official
  viewer's default stays 0.5 in the U-57 `LpRenderSettings` struct.
  The trunk chose 1.25 for its Prefs default.

## 1. Preference keys

Android stores these in SharedPreferences file `"linkpoint"`. On Linux
they live in QSettings under `~/.config/linkpoint/` (per-account where
the trunk is per-account; the render keys are global, not per-account —
same as Android, where `Prefs` is a single app-wide store).

| Property | Key | Default |
|---|---|---|
| Draw distance | `draw_distance_meters` | 128 m, clamped 32–512 on get AND set |
| Max drawn objects | `max_drawn_objects` | 1000, clamped 300–2500 on get AND set |
| LOD factor | `mesh_lod_factor` | 1.25x, clamped 0.5–4.0 on get AND set |
| Dynamic resolution | `dynamic_resolution_enabled` | true |
| Battery saver | `battery_saver_enabled` | false |
| VSync mode | `vsync_mode` | `"adaptive"`; setter normalises unknown keys to `"adaptive"` |
| Predictive preloading | `predictive_texture_preloading` | true |
| Haptic feedback | `haptic_feedback_enabled` | true — pref key ONLY this cycle (no haptics infra) |
| Saved presets | `saved_graphics_presets_v1` | JSON string, empty list by default |

Snapshot keys driven by presets but pre-existing (not new in
`6bb511b5`): `shadow_detail` (0–2, default 2), `shadow_resolution_scale`
(0.5–1.5, default 1.0), `glow_on` (default true), `dynamic_sky_ibl`
(default true), `gpu_skinning_enabled` (default true), `vram_budget_mb`
(64–1024, default 256), `max_avatar_complexity` (20k–350k, default
120,000).

NOT mirrored: `cache_auto_purge_enabled` /
`cache_min_free_disk_mb` — in the same Prefs diff but part of the
asset/cache half; queued for a later cycle.

## 2. Seven-step Quality & Speed presets

SL/Firestorm-style ladder, Low→Ultra, `RECOMMENDED = MID`.
`byLevel(n)` clamps `n` into 0..6. `byKey(k)` is case-insensitive;
`"balanced"` → MID; anything unknown (incl. null) → MID.

| Level | Key | Draw m | Objects | LOD | DynRes | Min scale | Shadow | Shadow scale | Glow | Sky IBL | VRAM MB | Max ARC |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 0 Low | `low` | 64 | 500 | 0.75 | on | 0.60 | 0 | 0.5 | off | off | 128 | 50,000 |
| 1 Low-Mid | `low_mid` | 96 | 750 | 1.0 | on | 0.65 | 0 | 0.75 | off | on | 192 | 80,000 |
| 2 Mid | `mid` | 128 | 1000 | 1.25 | on | 0.70 | 1 | 0.75 | on | on | 256 | 120,000 |
| 3 Mid-High | `mid_high` | 160 | 1300 | 1.5 | on | 0.75 | 1 | 1.0 | on | on | 320 | 160,000 |
| 4 High | `high` | 224 | 1600 | 2.0 | off | 0.85 | 2 | 1.0 | on | on | 512 | 200,000 |
| 5 High-Ultra | `high_ultra` | 320 | 2000 | 2.5 | off | 0.90 | 2 | 1.25 | on | on | 768 | 260,000 |
| 6 Ultra | `ultra` | 512 | 2500 | 4.0 | off | 1.00 | 2 | 1.5 | on | on | 1024 | 350,000 |

`matchingPreset` (exact, tolerances draw ±1 m, LOD ±0.05, objects
exact, dynRes/shadowDetail/glow/skyIbl/gpuSkinning exact) ignores
shadowScale, VRAM and ARC — two snapshots differing only there still
match the same preset. `nearestPresetLevel` scores draw/64 +
objects/400 + LOD×1.2 + shadowDetail×1.6 + skyIbl mismatch 1.2 + glow
0.8 + dynRes 0.6. `clamped()` clamps draw/objects/LOD/shadowDetail
0–2/shadowScale 0.5–1.5/VRAM 64–1024/ARC 20k–350k. `approxEquals`:
draw ±1 m, LOD ±0.05, shadowScale ±0.05, others exact.

TRAP: shadow detail 1 is currently a NO-OP in the trunk (sun shadows
are a later gap) — MID/Mid-High claim "sun shadows" at level 1, but
the renderer does not yet draw them. Do not mirror the claim as
behaviour. The Linux Filament sun-shadow path (E-7) is the real
implementation; the preset's shadowDetail is a request, not a render.

## 3. Dynamic resolution + battery saver

- `dynamicResolutionMinScale(draw, objects)`: ≤104 m OR ≤750 objects →
  0.60; ≥220 m AND ≥1600 objects → 0.80; else 0.70.
- `resolveRenderResolutionProfile`: battery saver ON forces
  `enabled, min 0.50, max 0.72, low-quality upscaling` — regardless of
  the dynRes toggle and regardless of draw/objects (0.72 linear ≈ 52%
  fragment fill-rate). OFF: `enabled = dynRes, min = tier scale,
  max 1.0, high-quality upscaling`.
- Battery saver ALSO caps framerate to 30 FPS in EVERY VSync mode,
  including Low Latency (see §5). The Settings UI shows the dyn-res
  toggle as checked-but-disabled while saver is on — the toggle state
  is `dynRes || batterySaver`, the enabled state is `!batterySaver`.
- Linux consumption: Filament `DynamicResolutionOptions` on the
  Vulkan swapchain (minScale/maxScale from the profile; quality LOW
  in battery saver, MEDIUM otherwise). The profile is re-applied on
  every settings change and every renderer `update()` — the shell
  re-resolves, it does not cache the profile.
- Shadow-caster filter (`shouldCastShadows`): HUD → false; avatars
  cast only ≤96 m; non-avatars: max shadow distance =
  `min(draw × 0.65, 96)`; tiny props (radius < 0.28 m) beyond 28 m
  skipped; prims with all textured faces alpha < 0.35 skipped (the
  base owns the texture lookup; the shell passes `has_opaque_face`,
  computed as default-face alpha ≥ 0.35 or any explicit face ≥ 0.35).
- Streaming tiers: 0 = self avatar / self attachment; 1 = other avatar
  or body attachment within 32 m; else 2. The renderer draws
  tier-then-distance sorted, with `maxDrawnObjects` as a hard cap.
- Sync intervals: streaming 120 ms, idle 500 ms.
- GPU skinning: a face needs CPU skinning when fullbright OR alpha <
  0.99 OR invisible OR (texture has alpha AND (not BoM OR not fully
  transparent)); the whole-mesh opaque-GPU gate needs skinning on,
  material ready, no CPU skin required, boneCount 1..255, all faces
  rigged, no face requiring CPU.

## 4. Saved presets codec

JSON array under `saved_graphics_presets_v1`, max 12 presets, name
max 32 chars. `sanitizeName`: trim, collapse whitespace runs to single
spaces, truncate to 32. Encode clamps each snapshot first, keeps the
FIRST 12, writes `name, draw, objs, lod, dynRes, shadows, shadowScale,
glow, skyIbl, gpuSkin, vram, arc`.

Decode is FAIL-OPEN: null/blank/invalid JSON → empty list (all user
presets silently dropped, no error surfaced); non-object entries and
empty names are skipped; missing fields fall back to draw 128, objs
1000, lod 1.25, dynRes true, shadows **1** (NOT the Prefs default 2),
shadowScale 1.0, glow true, skyIbl true, gpuSkin true, vram 256, arc
120,000; decoded snapshots are clamped; result truncated to 12. No
name dedupe on decode.

TRAP: `saveGraphicsPreset` keeps the LAST 12 (`takeLast`, replacing a
same-name entry case-insensitively) while `encode` keeps the FIRST 12
— they agree only because the host truncates first. A Linux shell
that feeds 13 presets straight to the codec drops the NEWEST, not the
oldest. Apply-then-save is complete: `applyGraphicsSnapshot` sets all
11 snapshot fields (draw, objects, LOD, dynRes, shadowDetail,
shadowScale, glow, skyIbl, gpuSkinning, VRAM, ARC) — no partial-apply
trap. `resetGraphicsToRecommended` = apply MID.

Linux storage: the JSON string goes in QSettings (same key). The base
never owns the store.

## 5. Adaptive V-Sync + power state

Modes: `adaptive` (default), `strict`, `low_latency`. `byKey` is
case-insensitive; unknown/null → ADAPTIVE. The Prefs setter rewrites
an unknown stored key to `"adaptive"` on next write.

`DevicePowerState`: charging flag, battery %, OS power-save, thermal
throttling, app battery saver. `isPowerConstrained` = app saver OR OS
saver OR thermal OR (unplugged AND battery 1–20%). Battery 0% is NOT
"low battery" (range is 1..20 — 0% is an unreadable-sensor edge that
falls through to normal pacing). Battery defaults to 100 when
unreadable. Low threshold 20%, moderate 40%.

`resolve(mode, refreshHz, power, steppedDown)`:
- App Battery Saver ON (any mode): divisor for 30 FPS, targetFps =
  min(refresh/divisor, 30), surface hint 30.0, headRoom 0.12,
  scaleRate 0.15, history 12, fixedSource, badge `"Eco 30Hz"`.
- STRICT: interval 1, targetFps = refresh, hint = refresh, headRoom
  0.15, scaleRate 0.125, history 15, fixedSource, `"Strict <Hz>Hz"`.
- LOW_LATENCY: interval 1, targetFps = refresh, hint **0.0** (leave
  display unchanged), headRoom **0.0**, scaleRate 0.20, history 5, no
  fixed source, `"Low-Lat <Hz>Hz"`.
- ADAPTIVE, power-constrained: 30 FPS divisor, headRoom 0.12,
  scaleRate 0.15, history 12, fixedSource, badge `"Adapt 30Hz
  (thermal|saver|low-bat)"` — reason priority thermal > saver >
  low-bat.
- ADAPTIVE, unplugged normal: ≥110 Hz → divisor 2 (60/72 FPS), or
  ≥3 if stepped-down (→30 FPS floor); headRoom 0.10 (0.12 stepped),
  scaleRate 0.16, history 10. 85–110 Hz (90 Hz): divisor 2 (45 FPS)
  if stepped-down OR battery ≤40%, else divisor 1 with surface hint
  60.0 — a VRR/LTPO hint, NOT a 60 FPS cap; the rendered rate stays
  90. HeadRoom 0.09/0.12. <85 Hz (60 Hz): divisor 2 if stepped-down
  else 1; headRoom 0.08/0.12, history 9.
- ADAPTIVE, plugged-in & cool: divisor 2 if stepped-down else 1;
  headRoom 0.06/0.12, scaleRate 0.18, history 7/11, badge `"Adapt
  <Hz>Hz"` (+ `" (load)"` when stepped).

Hysteresis (`LpVSyncLoadState`): step down after 6 consecutive
GPU-behind frames; step up after 90 consecutive healthy frames.
`recordFrameHealth` returns true only on a state transition; a single
glitch never flips state. Healthy frames only count toward recovery
while stepped down. Reset on mode change / resume.

The LIVE frame gate is `lp_vsync_should_render_frame` (driven by the
VSyncDecision divisor): true on cubemap capture, first frame,
interval ≤1, or clock rewind; else elapsed ≥ (1e9/targetFps − 2 ms).
TRAP: `WorldRenderOptimization.shouldRenderFrame` (the Choreographer
gate) is TEST-ONLY DEAD CODE — called nowhere in production — and is
deliberately NOT declared in the header. Do not port both gates as if
both run. Cubemap capture bypasses the live gate too.

Refresh sanitise: NaN/∞/≤0 → 60 Hz; clamp 24–240 Hz.
`divisorForTarget` = round(refresh/target), clamped 1..8.

### Linux power-state mapping (documented, no API invented)

Android reads `DisplayManager` / sticky `ACTION_BATTERY_CHANGED` /
`PowerManager.isPowerSaveMode` / `currentThermalStatus >= MODERATE`.
Linux has no such single API; the shell maps:
- Refresh rate: `QScreen::refreshRate()` (per-screen; the render
  window's screen).
- Charging / battery %: UPower over D-Bus (`org.freedesktop.UPower`,
  `DisplayDevice` — `State`/`Percentage`), falling back to
  `/sys/class/power_supply/` (`AC online`, `BAT*/capacity`). No
  UPower/D-Bus symbol is declared in the C ABI — the shell reads it
  and fills `LpDevicePowerState` itself. Unreadable battery → 100%.
- OS power-save: the desktop environment's power-saver state where
  exposed (GNOME `org.gnome.settings-daemon.plugins.power`
  `power-saver-enabled`; otherwise false). No invented API: if the
  desktop exposes nothing, the field is false.
- Thermal throttling: `/sys/class/thermal/thermal_zone*/temp` against
  the zone's trip points where available; otherwise false. There is
  no Linux equivalent of Android's `THERMAL_STATUS_MODERATE` enum —
  the shell decides the threshold and documents it, it does not
  pretend the kernel hands it a status.
- VSync presentation: `VK_PRESENT_MODE_FIFO_KHR` (strict),
  `VK_PRESENT_MODE_MAILBOX_KHR` (low-latency),
  `VK_PRESENT_MODE_FIFO_RELAXED_KHR` (adaptive); the divisor is
  applied as a frame-skip in the render loop, same as the trunk's
  `doFrame` gate. The compositor may impose its own vsync — the
  decision is a request, not a guarantee (documented, not hidden).

## 6. Predictive texture preloading

`PredictiveTexturePreloader` (+568, core) IS present in this commit —
it is core-scene code, not asset-upload code, so the
`predictive_texture_preloading=true` default has a live
implementation on the trunk. `tick()` returns empty immediately when
`enabled=false`, so the toggle IS honoured (the renderer-side guard
only gates the GPU warm step).

Tuning (all pinned, all in the contract as pure helpers):
- Tick interval 240 ms, 120 ms on significant move (speed ≥1.5 m/s
  or turn dot < 0.992).
- Max 12 requests/pass, 5 in battery saver.
- Outer frustum margin 32°, range ×1.18 + 36 m; near halo 18 m
  (10 m battery saver); peripheral pullback 2.5 m; lookahead 0.65 s;
  max predicted speed 24 m/s; avatar bounds radius 2.2 m.
- Mip target: avatar ≤28 m → 128 px, else 64 px; non-avatar ≤24 m or
  radius/distance ≥ 0.14 → 64 px, else 32 px; battery saver caps at
  (avatar ? 64 : 32) px. `requestMip` clamps the target to
  [32, maxDimension=512].
- Telemetry (`LpPredictivePreloadTelemetry`): enabled, outer-zone
  objects, queued-this-pass, total queued/decoded/upgraded mips, last
  pass timestamp. The Settings UI shows live "N preview mips
  preloaded, N upgraded" counts — a shell without the shared
  preloader instance cannot show those counts.

The planner itself (`tick`/`planPreloads`) needs the SceneStore and
stays base-side — no tick symbol is declared. The shell's observable
end is the enable flag + telemetry. `GpuTextures` hooks
(`requestMip`/`peekMip`/`peekBest`, `isPreviewMip`,
`preloadedMipCount`/`upgradedToFullCount`) are base-internal; the
promotion reuses cached J2K bytes with zero duplicate HTTP downloads.

## 7. WorldRenderer wiring (trunk, verified)

`ViewerHost` holds a `StateFlow` per pref (initialised from `Prefs`);
setters write `Prefs` then the flow (re-reading the clamped `Prefs`
value for draw/objects/LOD/shadowScale). `WorldScreen` bridges with a
`LaunchedEffect` per flow → `WorldRenderer` `@Volatile var`. Setters
mark `dynamicResDirty`/`vsyncDirty`/`forceSync` and reset
`lastRenderedFrameNanos` on battery/vsync change; the battery-saver
setter also pushes the flag into the power monitor.

Consumption points:
- Draw distance: frustum far plane = draw + 32 m; object cull
  `d² > draw²` (avatars, attachments, prims); `MeshLod.selectLodName`
  for mesh/sculpt LOD.
- Max drawn objects: hard cap — candidate loop breaks after
  tier-then-distance sort (self → nearby avatars → world).
- Dynamic resolution + battery saver: `syncDynamicResolution()` (init
  + every `update()`) applies the resolved profile to
  `View.DynamicResolutionOptions`.
- VSync: `syncVSyncAndDisplayInfo()` every frame in `doFrame`
  resolves the decision and applies `Renderer.FrameRateOptions` +
  display info + `Surface.setFrameRate`; `doFrame` gates on the
  live `shouldRenderFrame`; after a rendered frame, in ADAPTIVE mode
  only (not battery-saver, not cubemap),
  `recordFrameHealth(renderer.hasGpuFallenBehind())` feeds the
  hysteresis.
- `shouldCastShadows` applied per candidate in `syncObjects`.
- Predictive preloading: `runPredictiveTexturePreload()` at the end
  of `syncObjects`; single shared preloader instance (created in
  `ViewerHost`, passed into the `WorldRenderer` constructor).
- `hapticsEnabled` (WorldRenderer var, default true) is consumed by
  `LinkpointHaptics.perform(...)` — haptics infra is present in the
  commit but NOT part of this cycle; only the pref key is recorded.

## 8. Qt 6 consumption (Linux parameters)

- Settings → Graphics page (resizable dialog, keyboard-first:
  Tab/Enter/Esc, sliders operable by keyboard): sections in trunk
  order — (0) Mobile Power Efficiency & Adaptive V-Sync [Battery
  Saver toggle, V-Sync mode chips Adaptive/Strict/Low Latency, live
  summary "`<Hz>` Hz display · Charging / `<pct>`% battery ·
  OS Power Saver / Thermal limit · Live target: `<badge>`"], (1)
  Quality and Speed master slider 0..6 + preset chips, (2) Saved
  Graphics Presets (count `N/12`, Save dialog, FlowRow chips with
  active-preset highlight), General tab [Draw Distance slider 32–512
  m, Max Rendered Objects 300–2500, Dynamic Resolution toggle
  (checked = dynRes || saver, enabled = !saver), Predictive Texture
  Preloading toggle + live telemetry suffix], Mesh & Avatars tab
  [LOD Factor slider 0.5–4.0x, Max Avatar Complexity 20k–350k,
  Hardware Bone Skinning toggle], Lighting tab [shadow detail /
  glow / sky IBL — specified, not landed; shadowDetail 1 is a
  trunk no-op, see §2].
- The Graphics panel depends on the cycle-115 theme work
  (`SettingsThemeStyle.kt` equivalents) for section accents — the
  panel is specified here, not built; Qt sources are untouched
  because they cannot be compile-verified on this VM.
- Status bar / HUD strip: VSync badge (`LpVSyncDecision.status_badge`)
  + predictive telemetry counts, same as the trunk's 3D HUD strip.
- Session vs persisted state: the expanded/selected preset state is
  session-only; the Prefs render keys + saved-presets JSON persist in
  QSettings. `vsync_mode` unknown keys resolve to adaptive on read
  and are rewritten on next write.

## 9. Traps (pinned, do not "fix")

1. Brief numbers were wrong — §0 constants, not 64–256/160,
   300–2000/1200, 0.5–2.0/1.0.
2. Presets exceed the "old" ranges — Ultra sits at the clamp maxima.
3. `matchingPreset` ignores shadowScale/VRAM/ARC.
4. VSync unknown-key fallback is fail-to-ADAPTIVE, twice (byKey +
   Prefs setter rewrite).
5. Battery saver overrides everything (50–72% scale + 30 FPS, every
   mode, dynRes off included).
6. Two 30-FPS mechanisms, only one live — the WRO Choreographer gate
   is test-only dead code; the live gate is
   `lp_vsync_should_render_frame`.
7. Battery 0% is NOT "low battery" (1–20%); unreadable → 100%.
8. 90 Hz unplugged-healthy: surface hint 60 Hz is a VRR hint, NOT a
   60 FPS cap (rendered rate stays 90).
9. 120/144 Hz unplugged-healthy halves to 60/72 FPS by design.
10. Codec is fail-open and lossy (corrupt JSON → empty list; decode
    defaults shadows=1, not Prefs 2; no dedupe).
11. Save keeps the LAST 12, encode keeps the FIRST 12.
12. Shadow detail 1 is a trunk no-op.
13. Cubemap capture bypasses both frame gates.
14. Settings UI reads live predictive telemetry — needs the shared
    preloader instance.
15. Haptics: pref key only this cycle; `LinkpointHaptics.kt` is the
    other half's file.
16. The cache auto-purge prefs are the asset/cache half, not this
    cycle.
17. Three LOD defaults (§0) — Prefs 1.25, resolver 1.0, official 0.5.
18. `lp_render_get/set_settings` already exist (U-57,
    `LpRenderSettings`) — this cycle's verbs are
    `lp_render_get/set_prefs` (`LpRenderPrefs`).

## 10. Live legs (pending the .so + Qt 6 + Filament view)

- L-RS-1: Prefs round-trip (set each render key, re-read clamped;
  unknown vsync key → adaptive).
- L-RS-2: preset apply (each of the 7 presets → snapshot fields
  match; custom snapshot → no match, nearest level sane).
- L-RS-3: saved presets (save 13 → oldest dropped; corrupt JSON →
  empty; decode shadows default 1).
- L-RS-4: battery saver (profile 0.50–0.72 + 30 FPS cap in all three
  VSync modes, dynRes off included; toggle disabled while on).
- L-RS-5: adaptive VSync (charging 120 Hz full rate; unplugged 120 Hz
  half rate; 90 Hz hint quirk; hysteresis step-down/recovery).
- L-RS-6: live frame pacing (120 Hz battery → 60 rendered frames;
  90 Hz thermal → 30; cubemap bypass).
- L-RS-7: predictive preloading (outer-frustum + near-halo objects
  preloaded; toggle off → no requests; battery saver → 5/pass;
  promotion with zero duplicate downloads).

## 11. Base follow-ups (base sessions' work, not Linux)

- BF-RS-1: the base C ABI export itself (this header stays a
  documented target contract until it lands).
- BF-RS-2: the base port record — carry the render-settings Prefs
  surface, the preset table, the VSync decision tree and the
  predictive preloader through the base's C ABI export; the
  `WorldRenderer` consumption points (§7) are the shell-side
  application of base-supplied values.
- BF-RS-3: `ViewerHost.saveGraphicsPreset` last-12 vs codec first-12
  agreement is host-side on the trunk; the base export should pin
  which truncation the shared path uses if the codec ever moves into
  base.
