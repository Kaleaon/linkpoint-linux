# C439 — Filament texture-upload seam + ToneMapper glow grading (mirror cycle 439)

Target: Android PR #58 merge `e66ea60000914d798d0eaf7a6cbc04d10acc0f68`
(7 files +176/-21), read exact via PAT route (`gh.py GET`,
`GH_LIMIT=1000000`, uppercase).

## What Android changed

1. New `FilamentTextureUploads.kt` (+74): the sole file in the
   `viewer.world` package referencing `Texture.PixelBufferDescriptor`,
   which Filament 1.81.0's Java binding marks `@Deprecated` even
   though all three `Texture.setImage` overloads still require it.
   One private `pixelBufferDescriptor(buffer, format, type)` helper
   holds the single `@Suppress("DEPRECATION")`; three internal
   `Texture.uploadImage` extension overloads forward to `setImage`:
   full 2D mip level, 2D sub-rectangle `(xOffset, yOffset, width,
   height)`, and 3D slice / cubemap face `(xOffset, yOffset,
   zOffset, width, height, depth)`.
2. Seven call sites moved to `uploadImage`: `GpuTextures` media
   dirty-rect (sub-rect, RGBA/UBYTE, level 0), placeholder (full,
   RGBA/UBYTE, 0), decoded (full, RGBA/UBYTE, 0, `generateMipmaps`
   when levels > 1); `Materials` white 1x1 (full, RGBA/UBYTE, 0)
   and white cubemap (slice, faces 0..5, 1x1x1, RGBA/UBYTE, 0);
   `ReflectionsManager` cubemap (slice, every level × face,
   `size = levelSize(level)`, RGB/UINT_10F_11F_11F_REV);
   `Terrain` composition (full, R/UBYTE, 0).
3. `WorldRenderer.syncGlow` drops its `@Suppress("DEPRECATION")`:
   `ToneMapperCurve` LINEAR/ACES/FILMIC/NEUTRAL maps to
   `ToneMapper.Linear()/ACES()/Filmic()/Linear()` (NEUTRAL→Linear),
   built via `ColorGrading.Builder.toneMapper(...)` with
   `exposure(exposureEv)`, `contrast`, `saturation`,
   `whiteBalance(temperature, 0f)`; `view.colorGrading` is assigned
   the new grading (or null) before the old one is destroyed, and
   post-processing is enabled only in the needs-post branch.
   `destroy()` now clears `view.colorGrading = null` before
   `engine.destroyColorGrading(...)` (before `destroyView`).
4. New `FilamentDeprecationGuardTest` (+83): static guard — only
   `FilamentTextureUploads.kt` in the world package references
   `Texture.PixelBufferDescriptor`, with exactly one line-anchored
   `@Suppress("DEPRECATION")`; `WorldRenderer` contains
   `ToneMapper.Linear` and `.toneMapper(`, never `setToneMapping(`
   or `.toneMapping(`, and destroy order is clear-grading →
   destroy-grading → destroy-view.

## Linux translation (C++/Qt 6, Filament Vulkan, base .so C ABI)

Linux has no Qt/Filament renderer surface in `src/` yet
(LoginDialog/SessionController/main only), so this cycle is a pure
contract for the future shell, labelled contract-only:

- **D-C439-1 (dialect):** C++ Filament 1.81.0
  `Texture::PixelBufferDescriptor` is a non-deprecated alias for
  `backend::PixelBufferDescriptor`; the deprecated C++ forms are
  the `const setImage` overloads and
  `ColorGrading::Builder::toneMapping(ToneMapping)`. The seam rule
  still applies — one future `FilamentTextureUploads.cpp` owns the
  sole descriptor construction and sole (non-const) `setImage`
  calls, so a Filament upgrade touches one file — but no suppress
  annotation exists or is needed in C++. C++ names are
  `LinearToneMapper` / `ACESToneMapper` / `FilmicToneMapper`,
  `Builder::toneMapper(ToneMapper const*)`,
  `View::setColorGrading(ColorGrading*)`,
  `Engine::destroy(ColorGrading const*)` (verified against the
  local Filament 1.81.0 linux headers).
- **D-C439-2:** NEUTRAL→Linear is preserved exactly; C++ also has
  `PBRNeutralToneMapper`, and the mirror deliberately does not
  "fix" the mapping to it — that would change the glow look
  relative to Android.
- **D-C439-3:** no Qt/Filament/Vulkan/GPU verb is declared; upload
  plans, the 7-call-site registry, glow-grading/destroy step
  plans, and the static guard audit are pure.
- **D-C439-4:** negative level/offset or non-positive
  sub-rect/slice dimensions are rejected in the plan (C++
  `setImage` takes `uint32_t`; a negative Kotlin `Int` would
  wrap). Buffer size is reported (`buffer_sufficient`), never
  enforced — Android forwards unchecked.
- **D-C439-5:** full-2D width/height report -1 (Filament's inline
  helper takes `getWidth(level)`/`getHeight(level)`, depth 1);
  sub-rect forces z=0/depth=1; slice passes all fields verbatim.
- **D-C439-6:** byte size is exact only for the three call-site
  format/type pairs (R/UBYTE 1, RGBA/UBYTE 4,
  RGB/UINT_10F_11F_11F_REV 4 bytes/pixel); other pairs and
  overflows report -1 rather than guessing a Filament layout.
- `tools/filament_upload_seam_harness.cpp` replays the Android
  guard-test vectors in both Kotlin and C++ dialects, mutated
  sources (descriptor outside the seam, second/inline suppress,
  deprecated `setToneMapping`/`.toneMapping(`, wrong destroy
  order), all three upload overloads, the 7 call sites, the
  4-curve × old-grading grading matrix, and scans the actual
  Linux `src/` + `include/linkpoint_linux/` (zero descriptor /
  `setImage` today).

## Honest limits / catch-up

Contract-only: no Qt 6 build (absent on VM), no base `.so` link
(no C ABI export yet), no `FilamentTextureUploads.cpp` seam or
Qt/Filament renderer wiring (no renderer surface to wire into),
no live texture-upload / glow-grading leg. Those wait on the Qt
renderer surface; the seam rule, call-site registry, grading
order, and guard are what this cycle proves. Base untouched
(U-67); the upload/grading policy is a base candidate.
