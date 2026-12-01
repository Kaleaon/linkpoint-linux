# Filament 1.81 upgrade — Linux parameters (mirror cycle 36, Dec 1, 2026)

Mirror target: Filament 1.81 upgrade, LANDED in
Kaleaon/Linkpoint-Android remote main (2199047a1 +
3a8a7df74 + 75933f79c, 11:50–11:54 CST; toolchain
follow-ons 9e62f13c → ae773152, 12:44–13:44 CST).
Authority for the pins: the three Android commits
(read back via the GitHub API route this cycle —
commit trees + the libs.versions.toml patch) and the
run report
`~/workspace/linkpoint-android-review/filament-upgrade-run.md`
(scope report `filament-upgrade-scope.md` in the same
folder is the pre-run plan, NOT the record — where the
two disagree, the run report wins; see §6).

## 1. What the core gives the shell (pinned, read-only)

The C ABI contract (`include/linkpoint_base.h`,
"Filament 1.81 upgrade" section) pins the renderer
version as compile-time facts — constants + 3 pure
helpers, +0 counted names, freeze stands at 197
standalone / 207 standing order, PROPOSED-ONLY:

- `LP_FILAMENT_VERSION_MAJOR 1`,
  `LP_FILAMENT_VERSION_MINOR 81`,
  `LP_FILAMENT_VERSION_PATCH 0`,
  `LP_FILAMENT_VERSION_STRING "1.81.0"`.
- `LP_FILAMENT_MATERIAL_VERSION 81` — what matc
  1.81.0 stamps (`matinfo` Version 81, feature level 1).
- `LP_FILAMENT_MATERIAL_VERSION_PREVIOUS 53` — 1.53.4's
  matc output, NOT loadable under a 1.81 runtime.
- `lp_filament_version_string(out, len)` — writes
  "1.81.0", 0 on success, 1 on NULL / zero-length /
  too-short buffer (needs 7 bytes incl. NUL).
- `lp_filament_material_version(&v)` — writes 81, 0 on
  success, 1 on NULL.
- `lp_filament_material_version_is_loadable(v)` —
  predicate, 1 iff v == 81, 0 otherwise (53 → 0).

No session verbs: the version pin is a compile-time
fact, not runtime state the ABI drives. No Engine /
Scene / Texture / SwapChain symbol — Filament objects
live in the Qt shell's C++ code, not the core ABI.
The harness (`tools/filament_harness.cpp`) pins all of
it: 33 checks, 0 failures (constants, string/number
consistency, buffer edge cases, the loadable predicate
over 81 / 53 / 0 / 52 / 80 / 82 / -1 / 100).

## 2. Android source pins (the upgrade, as landed)

| Android commit | Contents |
|---|---|
| `2199047a1` | Pin 1.53.4 → 1.81.0 in `gradle/libs.versions.toml` (`filament = "1.81.0"`); all 13 `.filamat` recompiled with matc 1.81.0, ZERO `.mat` source changes (16 files). Parent `59985b70`. |
| `3a8a7df74` | `Scene.removeEntity` → `Scene.remove`, 9 call sites: EnvironmentRenderer ×3, WorldRenderer ×3, Terrain ×2, Particles ×1 (6 files touched — the other two carry pin-version comments). Parent `2199047a`. |
| `75933f79c` | ReflectionsManager cubemap adapted to the 1.81 Java API (ReflectionsManager.kt only). Parent `3a8a7df7`. |

The 13 materials: clouds, flat, particle,
particle_add, prim, prim_blend, prim_lit,
prim_lit_mask, sky, stars, terrain, underwater,
water (11 unlit / 2 lit). All recompile clean under
matc 1.81.0 (`--platform mobile --api opengl
--feature-level 1`); sky/water/clouds use the
`//!include atmosphere.glsl` expansion first, the
same expansion the web tree's
`scripts/build-materials.mjs` performs.

Toolchain fallout, same upgrade, Android-only
(follow-on commits 9e62f13c → ae773152): Kotlin
2.1.21 → 2.4.0 (Filament 1.81's POM drags stdlib
2.4.0 — the scope report's "low risk" call was
wrong, its metadata crashed the 2.1 compiler in a
full build), AGP 8.6.0 → 9.5.3, Gradle 8.14.3 →
9.9.3, compileSdk 35 → 37 (platform package
`platforms;android-37.0`; the AAR-metadata waiver is
DELETED and `:app:checkReleaseAarMetadata` passes
again), app jvmTarget migrated to compilerOptions
DSL, `org.jetbrains.kotlin.android` plugin dropped
(AGP 9 built-in Kotlin). The Linux shell has no
Gradle / Kotlin build — nothing to bump here. The
Windows bridge is Kotlin/JVM but consumes no
Filament; its Kotlin pin is unaffected.

Material-version rule (D-L-FILAMENT-1): matc and
runtime versions must match. The 13 `.mat` SOURCES
are shared in content with React-Linkpoint (sky /
water / terrain cross the web/native boundary); the
compiled `.filamat` binaries are version-locked to
their matc and are NOT shared across versions — a
1.53.4 runtime rejects a version-81 package at load.
React-Linkpoint has since bumped too (main
`0bb92e0b3`, Dec 1: web `MATC_VERSION` → 1.81.0 +
SHAs refreshed, sky/terrain/water blobs regenerated
as Version 81; legacy `android-kotlin/` pin → 1.81.0,
8 `.filamat` recompiled, `Scene.remove` ×5) —
single-source sharing is restored at the source
level. Until every consumer moves, each tree compiles
the shared sources with its own matc.

## 3. The C++ translation (verified against the on-VM 1.81.0 headers)

The on-VM install `~/workspace/tools/filament/v1.81.0/`
(already on disk — nothing downloaded) carries the
1.81.0 C++ headers (`tools-linux/filament/include/
filament/`). Every C++ spelling below was verified
against them this cycle — not assumed from the Java
API:

| Java / APIGEN (Android) | C++ (Linux backend) | Verified |
|---|---|---|
| `Scene.remove(int)` (was `removeEntity`, 3a8a7df74) | `Scene::remove(utils::Entity)`; `removeEntities` alongside | Scene.h:137, :147 — the C++ API never had the old spelling; nothing to migrate from in C++ |
| `Texture.setImage(engine, level, buffer, faceOffsets)` — does NOT exist in 1.81 | Per-face upload is the full `Texture::setImage(engine, level, xoffset, yoffset, zoffset, width, height, depth, buffer)` with zoffset = face, depth 1 | Texture.h:433; 2D convenience form :453 is zoffset 0, depth 1; zero "FaceOffsets" hits anywhere in the C++ headers |
| `Engine.create()` / `create(Backend)` / `create(Object)` — unchanged | `Engine::create(Backend::VULKAN)` | Engine.h:668 |
| `Engine.destroySwapChain(...)` — signature unchanged, behaviour now releases the ANativeWindow + waits for the driver thread | No `destroySwapChain` in C++ at all — teardown is `Engine::destroy(swapChain)`; destroy the Engine last | Engine.h:148, :753 |
| `Texture.PixelBufferDescriptor(Buffer, Format, Type)` 3-arg constructor — DEPRECATED in 1.81 Java (5 Android call sites, still compiling) | Java-only; no C++ deprecation is claimed here | — |

JNI double-shift bug (D-L-FILAMENT-2c): GONE at
1.79/1.81 — the bug lived in the Java/JNI bindings
(`nSetImage3D` size math: the already mip-scaled
height right-shifted by level again). The Linux
native C++ path never had it: this repo has NO
texture-upload symbol at all (grep this cycle: zero
`setImage` / `glTexImage` / JNI hits in the Linux
tree — the fetcher is core-side, uploads are
shell-side Filament calls not yet written), and the
C++ `Texture::setImage` takes the buffer size from
the `PixelBufferDescriptor` the caller builds — no
binding-side size math exists to double-shift.
`DynamicCubemap.faceOffsets` / `levelBuffer` remain
in the Android core, tested, uncalled by the
renderer after 75933f79c — the Linux backend never
had them and must not invent them.

## 4. Qt 6 consumption (when the Vulkan view lands, M3/B8.11)

- Engine: `Engine::create(filament::backend::Backend::VULKAN)`
  (D-L-FILAMENT-2e). One engine for the shell's
  lifetime; destroy it last, after every other
  resource.
- SwapChain: created from the Qt Vulkan surface;
  destroyed via `Engine::destroy(swapChain)` —
  never a `destroySwapChain` spelling (there is none
  in C++). Watch teardown latency on the 1.81
  behaviour change (driver-thread wait) — the same
  watch item Android carries for its ANativeWindow
  path, translated to Vulkan.
- Cubemap uploads (reflection probes): per-face
  `setImage` with zoffset = face, depth 1 (§3).
  Mipmaps are generated on the GPU
  (`generateMipmaps`) — never per-level uploads.
- Materials: load ONLY version-81 `.filamat`
  (check with `lp_filament_material_version_is_loadable`
  against the blob's stamped version before load;
  a v53 blob must be rejected with a clear error,
  never silently accepted). The 13 `.mat` sources
  compile with the on-VM matc 1.81.0
  (`--platform mobile --api opengl --feature-level 1`
  is Android's invocation; the Linux desktop
  invocation is a follow-up pin at view-landing time
  — do NOT assert it here).
- Scene entities: add with `Scene::addEntity`,
  remove with `Scene::remove` — never
  `removeEntity` (§3).
- The pin lives in the contract (§1), not in a
  build file: `CMakeLists.txt` carries no Filament
  find-package or version today (comments only,
  repeatedly noting "no Filament 3D view yet") —
  the find-package + version requirement land with
  the view, against this pin.

## 5. Test vectors (from the Android trunk + the harness)

- V1: `LP_FILAMENT_VERSION_STRING` is `"1.81.0"` and
  parses to MAJOR 1 / MINOR 81 / PATCH 0 (harness).
- V2: `lp_filament_material_version` writes 81
  (harness) — the matc stamp Android verified with
  `matinfo` (Version 81, feature level 1) on the
  recompiled `prim_lit.filamat`.
- V3: `is_loadable(81) == 1`, `is_loadable(53) == 0`
  (harness) — the incompatibility rule, end to end.
- V4: `version_string` exact-fit buffer (7 bytes)
  succeeds; 6-byte buffer fails (harness).
- V5: `Scene::remove` exists in the 1.81.0 C++
  headers (Scene.h:137); no `removeEntity` spelling
  exists in them (grep, zero hits for the old name
  as a member — the Java rename aligns APIGEN to
  the C++ name).
- V6: `Texture::setImage` overloads exist at
  Texture.h:433/:443/:453; zero `FaceOffsets` hits
  in the C++ headers (grep).
- V7: `Engine::create` exists (Engine.h:668);
  `Engine::destroy(swapChain)` is the teardown
  spelling (Engine.h:148, :753).
- V8: Android kotlinc vs the real 1.81.0 AAR:
  0 errors on the pushed tree (run report — the
  Linux shell has no Kotlin to re-verify; recorded
  as the upstream proof, not claimed as a Linux
  result).

## 6. Traps found this cycle (do not "fix" them)

- **The scope report's "0 confirmed mandatory
  migrations" was wrong.** `Scene.removeEntity` →
  `Scene.remove` surfaced only by compiling against
  the real 1.81.0 AAR (run report, "Two NEW breaks"
  §1). Release notes do not flag it. Any future
  upgrade scope that claims zero migrations from
  release notes alone is unproven until compiled
  against the real AAR.
- **The scope report's FaceOffsets assumption was
  wrong.** The cubemap face-offsets `setImage`
  overload does NOT exist in 1.81's APIGEN bindings
  (run report §2) — Joe's 1.53.4 fix relied on it,
  and 75933f79c reverted to per-face uploads. The
  C++ headers confirm it independently (zero
  `FaceOffsets` hits). Do not reintroduce a
  face-offsets upload path on any shell.
- **Material version 81 is NOT Filament version
  1.81.0.** Different numbers from different domains
  (matc stamp vs release). The harness pins both
  and checks they are not derived from each other.
- **Descriptive "1.53.4" references are provenance,
  not pins.** They record what an API survey was
  captured against (e.g. header :3847, :4317,
  :7917–7919; docs/E3-RENDERER-REMAINDER-,
  SPOT-SHADOWS-, E4-WATER-FOG-PARAMETERS.md). The
  all-versions sweep deliberately left them alone;
  rewriting them to claim 1.81.0 behaviour without
  re-surveying each API claim would falsify those
  records. The pre-1.81 spelling `scene.removeEntity`
  in the header's E-3 renderer remainder survey
  comment is left as-is for the same reason.
- **The entity-vs-instance segfault fix (Android
  4a80bc16) is NOT part of this target.**
  Android-JNI-only per the Dec 1 cross-repo audit
  (the renderer passed raw Filament entity IDs
  instead of component-manager instances) — no
  sibling needs it, and this cycle does not mirror
  it. Do not chase it in the Linux tree.
- **The Kotlin 2.4.0 / AGP 9.5.3 / Gradle 9.9.3 /
  compileSdk 37 toolchain fallout is Android-only.**
  It does not transfer to the Linux C++/Qt build,
  and no Linux toolchain pin was changed this cycle.
- **A Studio/Gradle full-app build and a device run
  are still owed on Android** (run report). The
  0-error kotlinc check proves the API surface
  compiles; renderer behaviour re-verification
  (E-1…E-4 lighting, spot shadows, water/fog parity
  vs the 1.53.4-calibrated audit) remains a 1–2 week
  elapsed programme item — shading drift would not
  show up as a compile error. The Linux shell
  inherits that watch item when its view lands; it
  does not close it.

## 7. Live legs (not claimed)

- F1: engine creation on Vulkan via
  `Engine::create(Backend::VULKAN)` in a Qt 6 build
  (waits on Qt 6 + the .so + the Filament view).
- F2: SwapChain creation + teardown via
  `Engine::destroy` with no driver-thread stall
  observed (waits on Qt 6 + the .so + the view).
- F3: per-face cubemap upload of a reflection probe
  (waits on the .so + Qt 6 + the view + the probe
  data path).
- F4: load of a version-81 `.filamat` (e.g. the
  recompiled `prim_lit`) and rejection of a v53 blob
  with a clear error (waits on the .so + Qt 6 + the
  view + the material assets).
- F5: renderer behaviour parity vs the 1.53.4-
  calibrated effects audit (E-1…E-4, spot shadows,
  water/fog) on the Linux view (waits on F1–F4 +
  the Android re-verification programme).
