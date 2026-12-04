# Per-eye refraction pass for the stereoscopic preview

Mirror cycle 119 (Dec 3, 2026): Killer Frost water prims, spec §3
keys R/D/P (Phase 5 track, step (c)+(d)) — the stereo half
the cycle-117 scaffold and the cycle-118 consumption chunk
left open. Trunk: Linkpoint-Android remote main
e5839404 (parent 11b5e5d2; "feat(water): per-eye
refraction pass for the stereoscopic preview").

## 1. Trunk provenance (verified this cycle)

- Commit e58394041d5319640d519e59696e6ad06ffdc13e, parent
  11b5e5d232e541f457659d74e1d92e80a34f52e5 — fetched via the
  GitHub API (gh_commit.py + diff fetch, PAT route), NOT
  from the stale local Android tree.
- Files in e5839404 (3, +88/−18):
  `app/.../world/RefractionPass.kt` +8/−7,
  `app/.../world/WorldRenderer.kt` +77/−9,
  `materials/water.mat` +3/−2 (comment only — no .mat
  change; water.mat already samples uRefractionMap).
- Trunk verification: verify-plan.sh scoped ALL RUNS OK (176
  core + 61 material tests) + WORLD COMPILE OK. No new unit
  test in the trunk (frame-loop wiring over the existing
  RefractionPass, reused unchanged — compile-verified only,
  per the repo rule for app/.../world/).
- Saved in the goal hidden_files/scratch-c119-linux/
  (commit.json + diff.txt).

## 2. The model

`LpWaterRefractionEye` + `lp_water_refraction_eye_viewport`
(pure) + `lp_water_refraction_eye_target_describe` (pure) +
`lp_water_refraction_stereo_aspect` (pure) +
`lp_water_refraction_eye_bind_needed` (pure) +
`lp_water_refraction_pass_texture` +
`lp_water_refraction_bind_water_refraction_map` (session
verb) — the per-eye surface over the existing
`lp_water_refraction_pass_*` lifecycle (three instances
of the same class: one mono pass + one per eye).

- **Three passes, one class.** `refractionPass` (mono) +
  `refractionPassLeft` + `refractionPassRight`, all
  `RefractionPass(engine, scene, camera)` — same scene,
  same camera. The pass reads whatever pose the shared
  camera holds when it renders, so each eye's pass
  renders the behind-water scene from its eye's pose.
  All three are destroyed with the renderer.
- **Eye resize (surfaceChanged).** The pass halves
  internally (same half-res rule as the mono pass), so
  each eye TARGET is half its eye viewport: left
  `resize(width / 2, height)`, right `resize(width −
  width / 2, height)` — the odd pixel goes to the RIGHT
  eye (1921 → 960 / 961), so the two eye viewports
  always sum to the full width and the half-res targets
  keep the stereo aspect the camera is projected with.
  Resize is a no-op once sized; the passes are ready
  whenever the mono pass is, so the stereo branch never
  binds a null eye texture in practice.
- **Stereo aspect.** The camera is projected with
  `stereoAspect = halfW / max(viewportHeight, 1)`
  (halfW = width / 2, the LEFT eye's width — both eyes
  project at the same aspect; the right eye differs by
  at most one pixel of width).
- **doFrame stereo branch, per eye, in order:**
  lookAt the eye pose; render that eye's pass; bind
  that eye's texture (`bindWaterRefractionMap`); render
  the eye's main view. The binds land after `update()`
  and before each main render, so they win over the
  ~1/s mono bind `syncEnvironment` applies for that
  frame. A null eye texture (pass not yet resized)
  leaves the current bind ALONE instead of switching
  refraction off for that eye — the trunk is
  `texture?.let { bindWaterRefractionMap(it) }`, i.e.
  no bind call at all, never a null bind.
- **The single call site.** `bindWaterRefractionMap`
  binds ONE texture to the region water AND every
  prim-water instance (the same two binds
  `syncEnvironment` applies for the mono pass), so one
  verb owns the pair; both renderers identity-gate, so
  re-binding the texture already applied is a no-op,
  and binding left then right in one frame applies
  each in turn. A null texture binds the white
  placeholder with uUseRefraction 0 (the renderers'
  policy) — the stereo branch never passes null, but
  the mono-restore bind may, before the first resize.
- **Leaving stereo.** The mono branch restores the
  mono texture the moment stereo ends
  (`bindWaterRefractionMap(refractionPass.texture)`)
  instead of waiting up to a second for the next
  `syncEnvironment` — the water materials still hold
  the right-eye texture at that point, so the restore
  is unconditional on the transition, not on the sync
  cadence.
- **The cubemap capture still samples the MONO
  texture** (no per-eye pass there). The mono bind in
  `syncEnvironment` only ever (re)asserts the mono
  texture now.
- **Memory.** Two quarter-res targets (each eye target
  is half its eye viewport); the pass render itself is
  unavoidable — each eye needs its own behind-water
  scene.
- **What does NOT move:** the R/D/P plan is
  eye-independent — the passes change WHICH texture is
  bound, not the resolved plan (no per-eye plan
  symbol); no Filament Texture / RenderTarget / View
  handle symbol (the pass texture is carried as the
  opaque LpTextureHandle, as in the cycle-118 binds);
  no per-eye cubemap symbol; no stereo camera-rig
  symbol (the rig + eye poses are the XR-SEAM
  contract's — this section takes the eye pose as
  given); no double-tone-mapping / transparent-ghost
  fix symbol (the two known-unverified points are
  open items, §6); no .mat change; no Qt symbol
  (Qt 6 owns only the surrounding UI).

## 3. The contract

Declared in include/linkpoint_base.h, section PER-EYE
REFRACTION PASS:

| Symbol | Kind | What it is |
|---|---|---|
| `LpWaterRefractionEye` (LEFT 0 / RIGHT 1) + `LP_WATER_REFRACTION_EYE_COUNT` (2) | enum + constant | Which eye a per-eye pass belongs to |
| `lp_water_refraction_eye_viewport` | pure | Eye-viewport split: left (w/2, h), right (w − w/2, h) |
| `lp_water_refraction_eye_target_describe` | pure | Full target shape for one eye (half the eye viewport) |
| `lp_water_refraction_stereo_aspect` | pure | halfW / max(height, 1), left halfW for both eyes |
| `lp_water_refraction_eye_bind_needed` | pure | 1 iff the eye texture is non-NULL (the `?.let` rule) |
| `lp_water_refraction_pass_texture` | session read | The pass's current target texture, NULL before first resize |
| `lp_water_refraction_bind_water_refraction_map` | session verb | The single call-site bind: one texture to region water + every prim-water instance |
| `lp_water_refraction_pass_*` (create/destroy/resize/render/is_ready) | reused | The existing lifecycle covers each of the three passes (+0 new) |

Counted names this cycle: +2 — the single call-site
bind verb + the pass-texture accessor. The four pure
helpers are computed for real by the stub and are NOT
counted names, exactly as the cycle-105/109/111/112/
117/118 pure helpers.

## 4. Test vectors

Checked by tools/per_eye_refraction_harness.cpp (38
[ok] checks, 0 failures):

| # | Vector | What it pins |
|---|---|---|
| V1 | eye-viewport split | 1920×1080 → 960/960; 1921×1080 → 960/961 (odd pixel right); 1280×720 → 640/640; 1×1 → 0/1 (no clamp on the split); widths sum to the full width; out-of-range eye + NULL outs → LP_INVALID_ARGUMENT |
| T1 | eye target shape | 1920×1080 left/right target 480×540; 1921 left 480×540 (960/2), right 480×540 (961/2 truncates); 1×1 left floors at 1×1; format RGBA8 / 1 level / sampleable / DEPTH24; NULL out + bad eye → LP_INVALID_ARGUMENT |
| A1 | stereo aspect | (960, 1080) → 960/1080; (640, 720) → 640/720; height 0 coerces to 1 (960.0); halfW 0 → 0 |
| N1 | null-eye rule | Non-null left/right texture → bind needed (1); NULL → no bind (0), current bind left alone |
| P1 | pass texture | create → NULL (base_not_linked); texture of NULL pass → NULL |
| B1 | single call-site bind | Left, right, mono (leaving-stereo restore), and NULL (mono restore before first resize) textures → LP_NOT_LINKED vs the stub |
| L1 | lifecycle NULL guards | resize/render/is_ready on NULL pass → LP_INVALID_ARGUMENT (regression guards after the stub change) |

## 5. Qt 6 consumption (no Qt 6 on this VM — contract only)

- The 3D view (Filament/Vulkan) consumes the contract when
  the base export lands: own three RefractionPass instances
  (mono + left + right) sharing the scene and camera;
  resize the eye passes in surfaceChanged to the eye
  viewports (left width/2, right width − width/2); in the
  stereo branch, per eye, render that eye's pass from the
  pose the camera holds, then bind that eye's texture
  (only when non-NULL) before the eye's main render; on
  leaving stereo, restore the mono texture on the
  transition; the cubemap capture keeps sampling the mono
  texture.
- Linux parameters: resizable desktop window (the eye
  targets resize with it — the split re-fires on the
  fresh window size, and the identity gate rebinds on
  the fresh Texture identity after a resize);
  keyboard-first Tab/Enter/Esc (no per-eye refraction UI
  control in this chunk — stereo preview is a view mode,
  not a knob); XDG config `~/.config/linkpoint/` holds
  no per-eye refraction setting (nothing to persist —
  the split is a pure function of the window size and
  the passes are frame state); password never stored
  (unchanged by this chunk).
- A future Preferences → Graphics → Water page may expose
  the stereo preview toggle and the pass quality (SIMPLE
  vs IOR) as viewer-side overrides — that is a shell
  decision for a later chunk, not this contract: the
  resolver always honours the description's R, and the
  eye passes always render when stereo is on.

## 6. Known unverified points (carried, not fixed)

From the water.mat comment, recorded in the header and
here as open items — the trunk records them as open, and
so does this contract:

1. **Possible double tone-mapping of the sample.** The
   refraction texture is sampled raw — if the refraction
   View tone-maps its target, the sample is
   double-tone-mapped through the main view. Settles when
   a device/CI run proves the refraction View's
   tone-mapping path (BF-WR-2). Per-eye passes do not
   change this: each eye's View tone-maps (or not) the
   same way the mono View does.
2. **The transparent-blend ghost at low opacity.** The
   transparent blend still composites the live framebuffer
   behind the surface under the sampled colour, so a faint
   un-offset ghost remains at low opacity. Settles when a
   device run measures it against the analytic path
   (BF-WR-3). Per-eye passes do not change this: each
   eye's half composites its own live framebuffer the
   same way.
3. **Stereo samples the last mono-pass texture — CLOSED
   this cycle.** The stereoscopic preview renders its
   own per-eye refraction pass and binds that eye's
   texture before each eye's main render, so each half
   samples the scene from its own eye (BF-WR-4, closed
   by e5839404; the cycle-118 doc §8 item 3 and the
   header notes carry the UPDATE).

## 7. Traps (do not "fix" them)

- The odd pixel goes to the RIGHT eye (width −
  width/2), not the left — the split is (w/2, w − w/2),
  never (w/2, w/2) with a pixel dropped.
- The pass halves INTERNALLY, so an eye target is half
  the EYE viewport (quarter of the full width), not
  half the full viewport.
- The stereo aspect uses the LEFT eye's halfW for both
  eyes.
- A null eye texture is NO BIND AT ALL — never a null
  bind, never refraction switched off for that eye
  (the null-bind placeholder policy belongs to the
  mono-restore path only).
- The per-eye binds win over the mono sync bind for
  that frame because they land after update() and
  before each main render — the ~1/s sync does NOT
  re-assert the mono texture mid-frame.
- Leaving stereo restores the mono texture on the
  TRANSITION, not on the next sync.
- The cubemap capture has no per-eye pass and keeps
  sampling the mono texture.
- The R/D/P plan is eye-independent — the passes change
  WHICH texture is bound, not the resolved plan.
- The eye passes share the mono pass's scene and
  camera — no second scene, no second camera.
- `LP_WATER_REFRACTION_EYE_COUNT` is 2 (left + right);
  the mono pass is a third instance of the same class,
  not counted in it.

## 8. Live legs

All wait on the base C ABI export (no .so link yet) + Qt 6
+ the Filament 3D view + a live session with scripted water
prims + a stereoscopic preview run. No shell has drawn a
live per-eye refraction leg on screen yet.

- L-PE-1: eye split — a 1921-wide stereo window splits
  960/961; the two eye viewports sum to the full width.
- L-PE-2: eye targets — each eye target is half its eye
  viewport (480×540 at 1920×1080); a resize rebuilds
  both as fresh textures and the next frame rebinds on
  the identity move.
- L-PE-3: per-eye bind — in stereo, the left half samples
  the left eye's behind-water scene and the right half
  the right eye's (a water prim at a stereo-disparate
  depth shows a different offset per half).
- L-PE-4: null eye texture — before the first resize the
  stereo branch binds nothing and the water keeps the
  current (mono) bind; refraction is never switched off
  for an eye.
- L-PE-5: mono restore — leaving stereo restores the mono
  texture immediately; the water does not hold the
  right-eye texture for up to a second.
- L-PE-6: cubemap still mono — the 360° capture samples
  the mono texture, unchanged by the per-eye passes.
- L-PE-7: stereo aspect — the camera projects at
  halfW/max(height, 1) in stereo; the water offset
  matches the projected aspect.
- L-PE-8: the two open items (§6) — tone-mapping path,
  low-opacity ghost, each checked on a device run.

## 9. Base follow-ups

- BF-WR-1: the base C ABI export itself (the standing
  blocker for every harness — the header stays a documented
  target contract until the export lands).
- BF-WR-2: double tone-mapping — prove the refraction
  View's tone-mapping path on a device/CI run.
- BF-WR-3: transparent-blend ghost — measure the
  low-opacity ghost against the analytic path on a device
  run.
- BF-WR-4: per-eye refraction pass — CLOSED this cycle
  (e5839404; contract + harness + this doc).
- BF-WR-5: the base port record — carry the per-eye
  bind + the mono restore through the draw sync when the
  export lands (the BF-WPD family).
