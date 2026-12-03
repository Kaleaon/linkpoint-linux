# REFLECTIONS-CUBEMAP-SOURCE-PARAMETERS.md — Reflections cubemap source: the live texture feed (Linux)

Mirror cycle 93 (Dec 3, 2026). Trunk source: Linkpoint-Android
remote main `84017d51` (tree `993924d9`). All blobs SHA-verified
via the GitHub API this cycle (git blob SHA-1 recomputed from the
decoded content; saved in `hidden_files/scratch-c93/`):

- `core/.../env/DynamicCubemap.kt` — blob
  `8cf2fe1ca7c6abde9933604e9f2b57ad97369016`, 12,818 B
- `app/.../world/ReflectionsManager.kt` — blob
  `d0709bbf09246ccf31b68f326bd762a3913ef409`, 9,275 B
- `core/.../env/EnvironmentMapBind.kt` — blob
  `37b1c087c1cddc4bf6a5258b45e272c0cf4bf048`, 2,695 B
  (already mirrored cycle 91)
- `core/.../DynamicCubemapTest.kt` — blob
  `5e24266326d7894b2ac144fa3a64616dc0e04dda`, 13,450 B
  (note the path: `core/src/test/.../core/`, NOT `core/env/`)
- `app/.../world/WaterReflectionEnvTest.kt` — blob
  `bf6f23d7f6d23d953660a9e8dbe4dee24cd26f07`, 6,949 B
- `app/.../world/EnvironmentRenderer.kt` — blob
  `c58130bc274677c0922e6c4b9d48ae09fcfea23b`, 45,209 B

Extra trunk reads, SHA-verified the same way:

- `app/.../world/WorldRenderer.kt` — blob
  `8691321d93bdf21d0ec4d52ea9d3c808fcc3dccb`, 117,299 B
  (`syncEnvironment` :1856–1940)
- `app/.../world/WaterPrimRenderer.kt` — blob
  `1b8a4ec107e8f17087fa12dbb83896edab27bd60`, 25,562 B
  (`bindEnvironmentMap` :154–167, create-after-bind :325–329,
  `destroy` :485–488)
- `core/.../env/DynamicSH.kt` — blob
  `43ecb2523e5d44e2cb40c78637702a406e08d62d`, 15,205 B
  (`fingerprint` :286, `iblIntensity` :268)

This doc is the Linux parameters note for the cubemap SOURCE —
the feed that the cycle-91 bind seam (`docs/WATER-PRIMS-ENVMAP-
PARAMETERS.md`, `lp_env_map_bind_resolve` +
`lp_water_prim_bind_environment_map`) was waiting on. The bind
decided *how* a cubemap reaches the water; this cycle declares
*where the cubemap comes from, when it is rebuilt, and how the
sync carries it to both water kinds*. The underwater variant
(cycle 92) is untouched by this cycle except for one
clarification in §5 (the uwMi and the cubemap bind are
independent uniforms on the same instance).

## 1. Model

### 1a. The generator (DynamicCubemap, :core, pure)

- Format **R11F_G11F_B10F** — the format cmgen writes and
  Filament's IndirectLight expects for reflections. One
  32-bit word per texel: R bits 0..10, G 11..21, B 22..31;
  each channel an unsigned float, 5-bit exponent (bias 15),
  6-bit mantissa (R/G) or 5-bit (B), no sign bit, no
  subnormals — below the smallest normal flushes to zero,
  above the largest finite clamps to it. The sky radiance
  is LINEAR (exact sRGB EOTF, not the 8-bit LUT
  `DynamicSH.computeSH` uses).
- Face order **+X -X +Y -Y +Z -Z**; for texel (u, v) with
  sc = 2u−1, tc = 2v−1 the direction is +X (1, −tc, −sc),
  −X (−1, −tc, sc), +Y (sc, 1, tc), −Y (sc, −1, −tc),
  +Z (sc, −tc, 1), −Z (−sc, −tc, −1); texel row 0 is the
  t = 0 row. The V-flip question is device-pending (see §5).
- Level 0 is rendered from the sky function
  (`DynamicSH.skyRadiance`, linearised); each higher level
  is the **2×2 box average** of its parent in linear float
  space — a box-filtered approximation of cmgen's roughness
  convolution, NOT a GGX prefilter.
- Resolution: **BASE_SIZE 64** (64×64 per face at level 0,
  **7 levels** down to 1×1); `levelsFor(size) = log2(size)+1`;
  `faceBytes(level) = levelSize² × 4` (16,384 at level 0);
  `totalBytes = 6 × 21,844 = 131,064`; face offsets within a
  level buffer are `face × faceBytes`.
- Upload is **one face at a time** through the 3D `setImage`
  overload (zoffset is the face index, depth 1). On Filament
  1.81 the all-faces `faceOffsets` overload is gone from the
  Java API, and 1.81's APIGEN JNI takes the buffer size from
  the NIO buffer — the 1.53.4 JNI double-shift bug (which
  halved the level-1 buffer and aborted) no longer exists.
- Cost: ~25k sky evaluations + ~8k for the mip chain per
  rebuild; rebuilds happen at most once per environment sync
  (1 Hz).

### 1b. The trigger (SH fingerprint — already declared)

`DynamicSH.fingerprint(sh, intensity)`: fp = 17, then
fp = fp×31 + quantize(v, 0.002) over all 27 SH coefficients,
then fp = fp×31 + quantize(intensity, 0.01) — the quanta are
ABSOLUTE (not Lumiya's relative step, which collapsed to a
constant 100). The intensity is the PROBE-SCALE-AWARE one
(`iblIntensity(ambient, sample.sky.reflectionProbeAmbiance)`),
so a probe-scale move rebuilds the cubemap skybox on the same
sync as the IndirectLight. Already declared as
`lp_dynamic_sh_fingerprint` + `lp_dynamic_sh_ibl_intensity`
(amblit section); this cycle restates the trigger, it does not
re-declare it. A still sky costs nothing: fingerprint
unchanged → `update` returns false, no rebuild.

### 1c. The owner (ReflectionsManager, app side)

Owns the scene's cubemap Texture and the Skybox built from it.

- `update` — fingerprint-gated; the format is checked ONCE
  (R11F_G11F_B10F support) and cached — unsupported returns
  false and leaves the previous skybox (or the flat colour)
  in place; generate → buildTexture (per-face setImage) →
  a Skybox built from the same texture, **showSun false**
  (the sun and moon discs are already baked into the
  generated cubemap and drawn by the sky dome — a second
  Filament-drawn sun would double them, and this scene has
  no SUN light for it to use anyway). Install order:
  `scene.skybox = new` FIRST, then destroy the old skybox;
  the old TEXTURE is retired, not destroyed yet (a Skybox
  does not own its texture). Never throws — failure leaves
  the previous skybox in place and returns false.
  `rebuilds` counts (WorldStats.reflectionsRebuilds).
- `destroyRetired` — destroys the retired texture once all
  consumers have rebound (after the IndirectLight update +
  both water binds in the same sync).
- `uninstall` — the FLAG-OFF path: tears the cubemap skybox
  and its texture down, installs a fresh flat-colour skybox
  from Lighting.sky, RESETS the fingerprint (the next update
  after the flag comes back on rebuilds from scratch), and
  destroys any retired texture. The manager keeps owning
  the returned flat skybox; a later update destroys it when
  the first cubemap skybox installs.
- `destroy` — `scene.skybox = null` FIRST, then destroy the
  skybox + texture + retired; fingerprint null.
- `installed` = texture != null. Skybox intensity is omitted
  (ignored while an IndirectLight is set).

C ABI verbs (new this cycle): `lp_env_reflections_texture`
(the handle feed into the cycle-91 bind seam),
`lp_env_reflections_installed`, `lp_env_reflections_rebuilds`,
`lp_env_reflections_destroy_retired`, `lp_env_reflections_uninstall`,
`lp_env_reflections_destroy`. `lp_env_reflections_update`
already stands in the amblit section and is NOT re-declared.

### 1d. The call site (WorldRenderer.syncEnvironment)

A SHELL render-loop contract, not a base call — there is NO
`lp_sync_environment` symbol (amblit-section precedent: the
base exposes the verbs, the shell sequences them).

1. Throttle ~1/s: `now − lastEnv < 1_000_000_000 ns &&
   lastEnv != 0` → return. `environmentRenderer.update`
   runs FIRST (it sets Lighting.ambient, the IBL intensity
   input).
2. FLAG OFF — if IBL or reflections installed, destroy the
   IndirectLight and uninstall the cubemap (fresh flat
   skybox); then `bindEnvironmentMap(NULL)` on BOTH the
   region water and the prim water, in the same sync: the
   cubemap is gone with the teardown, so both water kinds
   fall back to the analytic atmosphereColor at once (white
   placeholder bound, flag 0).
3. FLAG ON — `reflections.update(...)` first (rebuilds only
   on a fingerprint move); then
   `environmentRenderer.bindEnvironmentMap(reflections.reflections)`
   AND `waterPrimRenderer.bindEnvironmentMap(reflections.reflections)`
   — the SAME texture into both water kinds, in the same sync;
   null while the format is unsupported or the first build
   failed, so the water keeps the analytic path; then
   `ibl.update(..., reflections.reflections, ...)`; then
   `reflections.destroyRetired(engine)` — the retired texture
   dies only AFTER both binds + the IndirectLight have
   switched to the new one.
4. After the branch: `materials.relight` + `reamblit`,
   `syncSunShadows`, `syncGlow`, the sun direction; if
   (!reflections.installed) the flat skybox keeps its
   `setColor`.

One-sync lag BY DESIGN: the binds run after the rebuild in
the same sync, so the water uses the previous sync's cubemap
for one sync; the same sky either way, no pop. The region and
prim renderers hold SEPARATE applied states; both must move
together in the same sync.

### 1e. The region-water verb (new this cycle)

`lp_region_water_bind_environment_map` — the trunk HAS
`EnvironmentRenderer.bindEnvironmentMap` as a real method
(called from `syncEnvironment` beside the prim bind), so the
C ABI declares it as its session verb. The policy is the SAME
resolver applied to the region instance: the trunk's region
bind is the same policy INLINE (identity check
`if (texture === appliedEnvironmentMap) return`; real texture
→ set `uEnvironmentMap` + flag 1; null after enabled → white
placeholder + flag 0) — T91-3 stands: two implementations of
one policy exist on the trunk (region inline + the :core
resolver, no shared flag), and the C ABI keeps the resolver
as the shared piece while declaring the verb the trunk
actually has. (UPDATE cycle 93: the cycle-91 "no separate
region-water bind verb" bullet is struck, not carried
forward — see the header.)

### 1f. The prim-water bind, completed by this cycle

The cycle-91 verb `lp_water_prim_bind_environment_map` is fed
by `lp_env_reflections_texture` — the shell passes the handle
it reads there (or NULL on teardown / unsupported /
first-build-failed), never a handle it invents.
Create-after-bind: a prim created after the cubemap landed
resolves its initial bind against the stored applied state
(`resolveEnvironmentMapBind(applied, NULL)`) and starts bound.

## 2. Trunk test vectors

### DynamicCubemapTest (12 tests)

| # | Trunk test | Harness |
|---|-----------|---------|
| 1 | faceCenterDirections | D1: all 6 face centres are their axes |
| 2 | cornerDirectionDocumentsMapping | D1: +Z (0.25, 0.25) → (−0.5, 0.5, 1)/√1.5 |
| 3 | packingRoundTrip | P1: 0.25–100 round-trip within 2% (R11 + B10); 0/−1/NaN → 0; +inf → max field |
| 4 | sizesAndAccounting | L1–L5: levels/levelSize/faceBytes/totalBytes/faceOffsets; 6×21,844 = 131,064 |
| 5 | determinism | real-.so check (needs the sky function) |
| 6 | dayNightDifference | real-.so check (needs the sky function) |
| 7 | texelAgreesWithSkyFunction | real-.so check (needs the sky function) |
| 8 | mipChainAveragesParent | M1: box-average helper pins the rule |
| 9 | brightestTexelNearSun | real-.so check (needs the sky function) |
| 10 | rejectsBadSize | L1: sizes 3, 0, −4 rejected |
| 11 | packedBuffersAreLittleEndianWords | P1/P2: packPixel(1,0,0) == 960; unpack(960) == (1,0,0) |
| 12 | levelBufferMatchesFacesAndOffsets | L5: offsets are face×faceBytes |

The sky-dependent tests (5, 6, 7, 9) need `DynamicSH.skyRadiance`
and are real-.so checks, NOT reproduced in the harness — the
harness pins the format/mapping/accounting the stub can compute
without the sky function. `DynamicCubemap.generate` itself has
NO C ABI symbol: the sky function lives in the base and the C
ABI has no Sky/SkyState structs to feed it; the shell's
observable end is the packed buffers (pure helpers) + the
manager verbs.

### WaterReflectionEnvTest (6 tests — water.mat pins, NO GLSL symbol)

- `uEnvironmentMap` is a `samplerCubemap`; `uUseEnvironmentMap`
  is a float flag.
- Sampled as `textureLod(materialParams_uEnvironmentMap,
  reflectDir, materialParams.uReflectionLod)` — world-space
  reflectDir, NO `env_mat` uniform (identity in the trunk).
- NO sRGB decode anywhere in water.mat (the trunk cubemap is
  LINEAR); both reflection sources go through `toneMapSky`.
- The flag gates the cubemap branch; the analytic fallback is
  in the else branch (the viewer has no shader-side fallback —
  the flag is a trunk addition).
- The reflection mix shape is unchanged
  (`mix(refracted, skyReflection * radianceScale, reflectance)`
  + GGX punctual after the mix; the old pow-220 × 3.0 glint
  placeholder is gone).
- `uReflectionLod` is the probe mip from
  `lp_water_glint_probe_lod(rough, lp_cubemap_levels_for())` —
  `levelsFor()−1` is the max level (design §6, PBR glint;
  session 249).

## 3. Why identity, not a flag or a version

The reflections cubemap is rebuilt as a FRESH Texture object
when the SH fingerprint moves (T91-2), so texture identity IS
the rebind trigger — the same object passed every sync in
between costs nothing, and the water uses the previous sync's
cubemap for one sync after a rebuild (the same sky either
way, no pop). There is no separate enabled flag: the identity
gate subsumes it — a null bind after a null bind is a
no-change, never a re-set. The renderer stores the last
texture passed in as its applied state; the shell never
re-reads it. A shell that re-uploads in place instead of
rebuilding fresh silently never rebinds — the identity gate
depends on the fresh-object rule, and no version counter
exists to save it.

## 4. Qt 6 consumption (Linux parameters)

- The Filament side owns one cubemap Texture + one Skybox
  (the ReflectionsManager equivalent), one IndirectLight,
  and one MaterialInstance per water surface (region + one
  per prim-water instance). On each `syncEnvironment` (throttled
  ~1/s), the shell sequences the §1d call site: update the
  environment, then the flag branch — teardown-null or
  rebuild — then the region bind and the prim bind with the
  SAME handle read from `lp_env_reflections_texture`, then
  the IndirectLight update, then `destroyRetired`.
- The shell reads the handle from the texture getter; it never
  invents one. While the getter returns NULL (format
  unsupported / first build failed / torn down) both water
  kinds stay on the analytic path — the white placeholder is
  bound and the flag is 0; nothing renders a stale cubemap.
- The status-bar diagnostics may show the bound/unbound state
  (cubemap bound vs analytic) and the rebuilds counter as
  read-only indicators — a later chunk, not this one.
- No Qt widget, no UI surface, no preference: the source is
  renderer state, driven by the dynamic-sky IBL flag and the
  SH fingerprint. XDG config gains no new key from this cycle
  (the IBL flag itself is the existing dynamic-sky setting).
- The V-flip question is device-pending: if a device check
  finds a face flipped, exactly one sign in
  `lp_cubemap_face_direction` changes, not the structure.
- The mip chain is a box-filtered approximation, NOT a GGX
  prefilter — a cmgen-quality convolution is a later
  refinement; do not present the chain as cmgen output.

## 5. Traps (do not "fix" them)

- A rebuild is a FRESH Texture object — re-upload in place
  silently never rebinds (T91-2). No version counter exists.
- The retired texture dies only AFTER both binds + the
  IndirectLight have switched (destroyRetired last in the
  sync). Destroying it before the rebind leaves consumers
  sampling a dead texture.
- The skybox is installed BEFORE the old skybox is destroyed,
  and a Skybox does not own its texture — destroy the skybox
  first, the texture only after nothing references it.
- `uninstall` RESETS the fingerprint — the next update
  rebuilds from scratch. Do not carry the old fingerprint
  across a flag-off/on cycle.
- `destroy()` sets `scene.skybox = null` FIRST, then destroys
  the skybox + texture + retired.
- The one-sync lag is BY DESIGN (binds after the rebuild in
  the same sync). Do not "fix" the ordering.
- `destroy()` on the prim renderer clears the prims but does
  NOT reset its applied state — only a null bind resets it.
  A prim created after a destroy still resolves its initial
  bind against the stored applied state and starts bound.
  (Correction: the iOS cycle-91 "destroy resets the applied
  bind" is that shell's own choice, not the trunk's.)
- The region bind has its own verb now, but it is the SAME
  policy inline (T91-3) — do not wire a second resolver or a
  shared flag between the two water kinds; they hold separate
  applied states and move together by being called together.
- showSun is false — the sun/moon discs are baked into the
  cubemap. A second Filament-drawn sun would double them.
- Format unsupported → update returns false and the previous
  skybox (or the flat colour) stays. Never throw, never leave
  the scene without a skybox.
- The cubemap is LINEAR — no sRGB decode on the sample
  (WaterReflectionEnvTest). The sky radiance is linearised
  with the exact sRGB EOTF, not the 8-bit LUT.
- The mip chain is a box-filtered approximation, NOT a GGX
  prefilter. The V-flip is device-pending.
- The uwMi (cycle 92) and the cubemap bind are independent
  uniforms on the same instance — the underwater swap never
  touches the environment-map bind and vice versa.

## 6. What is NOT in this cycle

- No `DynamicCubemap.generate` symbol — the sky function
  lives in the base; the shell's observable end is the
  packed buffers + the manager verbs.
- No Filament Engine / Scene / Texture / Skybox symbol — the
  renderer owns those. (UPDATE cycle 93: the amblit
  section's "no cubemap/skybox builder" bullet is struck —
  the builder SURFACE (manager lifecycle verbs + texture
  handle feed) is now declared; what stays undeclared is
  the Filament implementation itself.)
- No format-support getter — `ReflectionsManager.formatSupported`
  is trunk-private; the shell distinguishes "unchanged" from
  "unsupported" by whether a texture ever appears (installed
  stays 0).
- No `lp_sync_environment` symbol — the call site is a shell
  render-loop contract (amblit-section precedent).
- No water.mat GLSL symbol; no `env_mat` uniform; no
  skybox-intensity symbol (ignored while an IndirectLight is
  set); no per-frame tick symbol beyond the sync.
- No base-seed work (U-67 in flight there), no WORK-QUEUE
  claim, no PR #6 content in any form (s287 flag).

## 7. Live legs (wait on the .so + Qt 6 + the Filament 3D view)

- **L-WPD-21** — Source: with dynamic-sky IBL on, the first
  sync builds the cubemap (64×64×6, 7 levels, R11F_G11F_B10F)
  and both water kinds bind it in the same sync; the prim
  water's reflection matches the region water's.
- **L-WPD-22** — Rebuild: force an SH fingerprint move → the
  cubemap rebuilds as a FRESH texture → both water kinds
  rebind on the next sync; `rebuilds` increments by 1; the
  same texture every sync in between causes no rebind.
- **L-WPD-23** — Teardown: IBL flag off → `uninstall` tears
  the cubemap down, both water kinds fall back to the analytic
  path in the same sync (white placeholder, flag 0); flag back
  on → the cubemap rebuilds from scratch (fingerprint reset).
- **L-WPD-24** — Retired texture: after a rebuild, the old
  texture is destroyed only after both binds + the
  IndirectLight have switched — no consumer ever samples a
  dead texture (verified by the destroy ordering, not by a
  crash).
- **L-WPD-25** — Late prim after destroy: destroy the prim
  renderer, create a new water prim → it starts in the bound
  state (applied state survives destroy); only a null bind
  resets it.

## 8. Base follow-ups

- **BF-WPD-6** — base C ABI export for the cubemap bind +
  the syncEnvironment call site, both branches — now extends
  to the source verbs declared here
  (`lp_env_reflections_texture` / `_installed` / `_rebuilds` /
  `_destroy_retired` / `_uninstall` / `_destroy` +
  `lp_region_water_bind_environment_map` + the existing
  `lp_env_reflections_update`). The base has NO C ABI export
  yet and NO water-prims module — the base sessions' work.
- **BF-91-1** — core half incl. the resolver (the
  `resolveEnvironmentMapBind` export family).
- **BF-91-2** — water.mat bind surface.
- **BF-WPD-1–BF-WPD-5** — unchanged from the earlier water
  docs (draw-half export, LlMesh→PrimMesh supply, finite-box
  side walls — trunk half done, displacer cuts — trunk half
  done, cubemap bind — trunk half done, underwater variant —
  trunk half done).
