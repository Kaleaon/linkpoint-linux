# Filament Material Shaders (`.mat` → `.filamat`)

## Canonical sources & mandatory pre-compilation (`matc` 1.81.0)

Mirror cycle 466 (Android PR #120, HEAD form re-read): `materials/` is the
only home for canonical `.mat` sources on this shell — no duplicate `.mat`
copies elsewhere. Every source is pre-compiled offline with Filament
**v1.81.0** `matc` and the `.filamat` committed; runtime code must load the
pre-compiled bundle, never prefer recompiling source over it (Android
removed `preferSourceOverAsset`; its 7 `loadOrCompile` materials keep that
path strictly as an absent-asset fallback).

Linux is a desktop Vulkan shell, so compilation is a translation, not a
copy of Android's mobile bundles:

```bash
MATC=/path/to/filament-v1.81.0/filament/bin/matc ./tools/compile_materials.sh
# matc --platform=desktop --api=vulkan --optimize-size
#   materials/<name>.mat -> materials/compiled/<name>.filamat
```

Android compiles the same canonical sources with
`--platform=mobile --api=opengl --api=vulkan --optimize-size` into its app
assets. Never copy those mobile `.filamat` files into this repo.

`tools/compile_materials.sh` verifies `matc --version` matches the pinned
Filament version (1.81.0 → material version 81) and expands
`//!include <file>` directives from `materials/include/` before invoking
`matc` (a missing include is a hard error; zero `.mat` files is a hard
error).

## Freshness gate

Whenever a `.mat` (or an include) changes, re-compile and commit the
updated `.filamat` in the same change. The gate — identical semantics to
Android's `ci.yml`/`publish.yml`, which download the SHA-256-verified
Filament v1.81.0 tarball
(`ce4ee046c9ed7254448bca2a08fd25afce5481ec48d8c457391d19bfddda3a1f`,
cache key `filament-matc-linux-1.81.0-ce4ee046`), run the script, and fail
on any drift — is:

```bash
MATC=/path/to/filament/bin/matc ./tools/compile_materials.sh
git diff --exit-code -- materials/compiled
test -z "$(git status --porcelain -- materials/compiled)"
```

Untracked output counts as stale, exactly like modified output. This repo
has no `.github` workflows yet, so the gate currently runs by hand / in
the mirror harness — no CI claim is made.

## Local subset (honest scope)

Android's canonical set is 20 materials; this repo currently carries 3 of
the sources (`prim_lit_skinned_mask`, `prim_unlit_skinned`,
`weather_precip`) and their desktop-Vulkan `.filamat`. Importing the
remaining 17 sources + `include/atmosphere.glsl` and wiring the
Qt/Filament loader are catch-up items (docs/C466-*).
