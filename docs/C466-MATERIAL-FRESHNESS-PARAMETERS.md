# C466 — Pre-compiled Filament materials + freshness gate (PR #120)

Mirror cycle 466 (Dec 11, 2026). Android target: PR #120 merge `000442d8`,
feature `38016ee55af625088090c4998b7330415557b971` (60 files, +350/−1281),
HEAD form re-read at `22052949a39d8829f791f165bf2b80cf4faab151` via the PAT
route — feature mirrored, never stale branch code. Credits cycle-369
(materials/depth-culling) and cycle-438 (`weather_precip`).

## Android semantics (exact)

- **Canonical consolidation:** `materials/` holds all 20 `.mat` sources
  plus `materials/include/atmosphere.glsl`. Twelve duplicate asset `.mat`
  were removed (`beacon`, `clouds`, `particle`, `particle_add`,
  `prim_blend`, `prim_lit_skinned`, `prim_lit_skinned_mask`,
  `prim_unlit_skinned`, `sky`, `stars`, `underwater`, `water`);
  `aurora_sky`, `god_rays`, `weather_precip` were renamed in from assets.
  Assets now carry only the 20 pre-compiled `.filamat`.
- **Pre-compile:** Filament 1.81.0 `matc --platform=mobile
  --api=opengl --api=vulkan --optimize-size` (GLES + Vulkan in one bundle).
  `Materials.kt` dropped `preferSourceOverAsset = true` from 8 materials
  (`prim_blend`, `particle`, `particle_add`, `sky`, `water`,
  `underwater`, `clouds`, `stars`); 13 materials `load()` the `.filamat`
  directly and 7 keep `loadOrCompile` without the flag strictly as an
  absent-asset fallback (`beacon`, `prim_lit_skinned`,
  `prim_lit_skinned_mask`, `prim_unlit_skinned`, `aurora_sky`, `god_rays`,
  `weather_precip`).
- **`tools/compile_materials.sh`:** executable bit pinned (pre-commit +
  both workflows check it); verifies `matc --version` equals the minor of
  the pinned Filament version in `gradle/libs.versions.toml`
  (1.81.0 → 81); expands `//!include <file>` from `materials/include/`
  (missing include = hard error); zero `.mat` = hard error.
- **CI freshness gate** (identical in `ci.yml` and `publish.yml`): cache
  `filament-matc-linux-1.81.0-ce4ee046`; on miss download
  `filament-v1.81.0-linux.tgz`, verify SHA-256
  `ce4ee046c9ed7254448bca2a08fd25afce5481ec48d8c457391d19bfddda3a1f`,
  extract, `test -x matc`; run the script; fail unless
  `git diff --exit-code -- app/src/main/assets/materials` is clean AND
  `git status --porcelain` there is empty (untracked = stale).
- **Skinned sources:** `prim_lit_skinned{,_mask}` / `prim_unlit_skinned`
  drop `boneIndices`/`boneWeights` from `requires` (matc 81 rejects them).
- Ten material tests repointed from asset `.mat` to canonical `materials/`.

## Linux translation (desktop parameters)

This shell is C++ + Qt 6, Filament on **desktop Vulkan**, mouse+keyboard
multi-window — so the bundles are recompiled, never copied from Android's
mobile `.filamat`:

- `include/linkpoint_linux/MaterialFreshness.h` — Qt-free contract: the
  20-name canonical table with load modes, version/include/gate decision
  logic (D-C466-1..6 in the header), C466 C ABI + stub.
- `tools/compile_materials.sh` — fixed name, executable; same version
  check (pin lives in the script; no gradle toml here), same
  `//!include` expansion, compiles `materials/*.mat` with
  `--platform=desktop --api=vulkan --optimize-size` into
  `materials/compiled/`.
- `materials/README.md` — canonical-home rule, freshness gate commands,
  honest local-subset scope.
- The two local skinned `.mat` dropped `boneIndices`/`boneWeights`
  (they did not compile under matc 81 before this cycle).
- Desktop-Vulkan `.filamat` for the 3 local sources, compiled this cycle
  with the VM's Filament 1.81.0 matc (version 81):
  `prim_lit_skinned_mask` 197,860 B, `prim_unlit_skinned` 59,336 B,
  `weather_precip` 61,163 B.
- `tools/material_freshness_harness.cpp` pins the contract and the real
  tree (script, sources, bundle sizes, no duplicate `.mat`).

## Honest gaps / catch-up

- Only 3 of the 20 canonical sources live here; importing the other 17 +
  `include/atmosphere.glsl` is catch-up (the loader that would consume
  them does not exist in `src/` yet either).
- No `.github` workflows in this repo: the freshness gate is script +
  harness + documented commands, **not** CI. Adding workflows is a
  separate decision.
- Qt6/Filament loader wiring and base `.so` link remain pending, as
  before. Base untouched (U-67).
