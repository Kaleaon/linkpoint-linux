# WATER-PRIMS-ENVMAP-PARAMETERS.md — Killer Frost water prims: reflections cubemap bind (Linux)

Mirror cycle 91 (Dec 3, 2026). Trunk source: Linkpoint-Android
remote main `0985e44181ffa59894e4de7d9f45f49b35a7c6dd`
("feat(app): Killer Frost water prims — reflections cubemap
bind for prim water", parent `dedb0723`, 2026-12-03T06:38:23Z
= 00:38:23 CST Dec 3; 4 files, +193/−13; v2.0.0.62 live;
EnvironmentMapBindTest 7/7, world compile OK,
WaterDisplacerMaterialTest 5/5). Full diff read via the
GitHub API this cycle (compare `dedb0723...0985e441`, ahead 1
/ behind 0; saved in `hidden_files/scratch-c91/`). This doc
is the Linux parameters note for that delta on top of the
cycle-85 render decision (`docs/WATER-PRIMS-PARAMETERS.md`),
the cycle-87 draw half (`docs/WATER-PRIMS-DRAW-PARAMETERS.md`),
the cycle-88 side walls (`docs/WATER-WALL-PARAMETERS.md`),
and the cycle-89 displacer cuts
(`docs/WATER-PRIMS-DISPLACER-PARAMETERS.md`).

BF-WPD-5 (reflections cubemap bind) was waiting on the trunk
— `0985e441` IS that landing, so the trunk half of BF-WPD-5
is DONE. L-WPD-12–L-WPD-15 (the live legs, §7 below) are now
UNBLOCKED on the trunk side; their base-export half
(`lp_water_prim_bind_environment_map` + the syncEnvironment
call site carrying it) is still owed by the base sessions.
The underwater variant is the remaining follow-up on the
trunk — explicitly NOT in this commit, NOT mirrored here.
(UPDATE cycle 92: the underwater variant IS now landed,
84017d51 — the eye test + swap + U0 gate are declared in
include/linkpoint_base.h and documented in
docs/WATER-PRIMS-UNDERWATER-PARAMETERS.md, so the "remaining
follow-up" note that stood here is struck, not carried
forward.)

## 1. Model (EnvironmentMapBind.kt, :core)

The region water already reflected the reflections cubemap
(design §6 W-3); prim water fell back to the analytic
`atmosphereColor`. Now the same cubemap feeds every
prim-water instance.

- `LpEnvironmentMapBind` (trunk `EnvironmentMapBind<T>`):
  `changed` (the gate — false writes nothing), `texture`
  (the texture to bind to `uEnvironmentMap` when changed is
  true, or NULL to restore the white placeholder), and
  `use_environment_map` (the `uUseEnvironmentMap` value to
  write when changed is true: 1 = sample the cubemap, 0 =
  analytic path). When `changed` is false both fields are
  the no-change form (NULL, 0) and must be ignored.
- `LpTextureHandle` (trunk `T`, the generic texture type):
  an opaque `const void*`. The resolver is generic over the
  texture type precisely so :core stays Filament-free; the C
  ABI expresses that genericity as a handle whose POINTER
  VALUE is the identity, never dereferenced. NULL means "no
  cubemap" (the unbind). The shell never invents a handle: it
  passes the ReflectionsManager texture it already owns, or
  NULL on teardown / when the format is unsupported / the
  first build failed.
- `lp_env_map_bind_resolve` (trunk `resolveEnvironmentMapBind<T>`):
  identity-gated, nothing else decides.
  - same identity (including null-to-null) → no change;
    the instance already shows the right thing, and the
    flag is never re-set;
  - a real texture → bind it, flag 1;
  - null after a real texture → restore the white
    placeholder, flag 0 (the analytic path resumes).
  A fresh instance resolves against "nothing applied"
  (`applied` = NULL): with a cubemap already bound it takes
  the cubemap at once; with none it stays on its
  white-placeholder defaults — so a prim that appears after
  the cubemap landed never shows the analytic path until a
  (possibly never-coming) rebind.
- `lp_water_prim_bind_environment_map` (trunk
  `WaterPrimRenderer.bindEnvironmentMap`): bind the cubemap
  into every live prim-water instance. The caller is the
  shell's `syncEnvironment`, beside the region water's bind,
  in BOTH branches: null on teardown (dynamic-sky IBL flag
  off — the cubemap is gone with the teardown) and the live
  reflections texture after the rebuild (null while the
  format is unsupported or the first build failed). Rebinds
  only when the texture identity moves; a prim created after
  a bind starts in the bound state (the renderer resolves
  its initial bind against the stored applied state).
- The region water's bind is the SAME resolver applied to
  the region instance. The trunk's
  `EnvironmentRenderer.bindEnvironmentMap` is the same policy
  inline — there is no separate :core function for it, so
  there is no separate C ABI verb for it either; the resolver
  IS the shared piece. The shell applies
  `lp_env_map_bind_resolve` to both water kinds and calls
  `lp_water_prim_bind_environment_map` for the prim side.

## 2. Trunk test vectors (EnvironmentMapBindTest, 7/7)

Reproduced verbatim in `tools/water_envmap_harness.cpp`
(stand-in handles are two dummy objects' addresses — the C
ABI form of the trunk test's `"cubemap-A"` / `"cubemap-B"`
strings):

| # | Trunk test | Resolve | Expected |
|---|-----------|---------|----------|
| T1 | sameTextureIsNoChange | (A, A) | changed 0 |
| T2 | nullToNullIsNoChange | (NULL, NULL) | changed 0 |
| T3 | nullToTextureBindsAndEnables | (A, NULL) | changed 1, texture A, flag 1 |
| T4 | textureToOtherTextureRebinds | (B, A) | changed 1, texture B, flag 1 |
| T5 | textureToNullUnbindsToPlaceholder | (NULL, A) | changed 1, texture NULL, flag 0 |
| T6 | freshInstanceTakesAlreadyBoundCubemap | (A, NULL) | changed 1, texture A, flag 1 |
| T7 | freshInstanceWithNoCubemapStaysAnalytic | (NULL, NULL) | changed 0 |

T3 and T6 are the same resolve call — the case is the create
path, not a different formula. The harness adds E1 (NULL out
→ `LP_INVALID_ARGUMENT`) and S1 (the bind session verb
returns `LP_NOT_LINKED` for a live texture, for NULL
teardown, and for the rebuilt texture): 33 checks total.

## 3. Why identity, not a flag or a version

The reflections cubemap is rebuilt as a FRESH Texture object
when the SH fingerprint moves, so texture identity IS the
rebind trigger — the same object passed every sync in between
costs nothing, and the water uses the previous sync's cubemap
for one sync after a rebuild (the same sky either way, no
pop). There is no separate enabled flag: the identity gate
subsumes it — a null bind after a null bind is a no-change,
never a re-set. The renderer stores the last texture passed
in as its applied state; the shell never re-reads it.

## 4. Qt 6 consumption (Linux parameters)

- The Filament side owns one `MaterialInstance` per water
  surface (region + one per prim-water instance). On each
  `syncEnvironment`, the shell resolves the bind for the
  current reflections texture against the last texture it
  passed, and applies it only when `changed` is true:
  `uEnvironmentMap` ← texture (or the white cubemap
  placeholder on unbind), `uUseEnvironmentMap` ← 1 / 0.
  The same resolve feeds the region instance and every
  prim-water instance — both water kinds always see the
  same texture, in the same sync.
- Teardown (dynamic-sky IBL flag off): resolve (NULL,
  applied) and apply — the white placeholder returns and
  the flag drops to 0, so the analytic atmosphereColor path
  resumes on both water kinds at once. Never leave the old
  texture bound after teardown.
- Rebuild: the reflections cubemap is a fresh Filament
  Texture, so the identity moves and the rebind follows
  automatically. No version counter, no dirty flag.
- Fresh prim: a prim-water instance created after the
  cubemap landed resolves its initial bind against the
  stored applied state and starts bound — the Qt side must
  NOT paint it analytic first and wait for the next sync.
- No Qt widget, no UI surface, no preference: the bind is
  renderer state, driven by the dynamic-sky IBL flag and
  the SH fingerprint. The status-bar diagnostics may show
  the bound/unbound state (cubemap bound vs analytic) as a
  read-only indicator — a later chunk, not this one.

## 5. Traps (do not "fix" them)

- Same identity is a NO-CHANGE — never re-set the flag or
  re-bind the texture on a no-change resolve. Re-setting
  every sync would churn the Filament sampler state for
  nothing.
- A null bind after a real texture restores the WHITE
  PLACEHOLDER — the shader still samples `uEnvironmentMap`,
  so the placeholder must be bound; leaving the old texture
  in the slot while flipping the flag to 0 is the bug this
  contract exists to prevent (the flag gates the sample,
  the placeholder is the belt-and-braces).
- The no-change form (texture NULL, flag 0) is MEANINGLESS
  when `changed` is false — do not read it as "unbind".
- The one-sync lag is BY DESIGN: the bind runs after the
  cubemap rebuild in the same sync, so the water uses the
  previous sync's cubemap for one sync. Same sky either
  way, no pop — do not "fix" the ordering.
- The region bind has NO separate verb — do not invent one.
  The resolver is the shared piece.
- The underwater variant is NOT in this commit. The eye
  below a prim's level still takes the underwater path from
  the earlier work — do not wire the cubemap bind into it
  until the trunk lands it. (UPDATE cycle 92: there was NO
  per-prim underwater path before 84017d51 — only the region
  water had one — and the trunk has now landed the per-prim
  variant; see docs/WATER-PRIMS-UNDERWATER-PARAMETERS.md.
  The "do not wire the bind into it" caution is moot: the
  uwMi and the cubemap bind are independent uniforms on the
  same instance.)

## 6. What is NOT in this cycle

- Underwater variant ("the remaining follow-up" on the
  trunk) — not mirrored, no symbol, no harness check.
  (UPDATE cycle 92: LANDED on the trunk as 84017d51 and
  mirrored in this repo — see
  docs/WATER-PRIMS-UNDERWATER-PARAMETERS.md; the bullet
  that stood here is struck, not carried forward.)
- No Filament Texture / MaterialInstance / engine symbol —
  the renderer owns those; the shell's observable end is
  the identity-gated resolve + the bind verb.
- No water.mat GLSL symbol — the shader is Filament-side.
- No per-frame tick symbol beyond the sync — syncEnvironment
  IS the cadence.
- No base-seed work (U-67 in flight there), no WORK-QUEUE
  claim, no PR #6 content in any form (s287 flag).

## 7. Live legs (wait on the .so + Qt 6 + the Filament 3D view)

- **L-WPD-12** — Bind: with dynamic-sky IBL on, the prim
  water and the region water sample the SAME reflections
  cubemap in the same sync (one cubemap, two water kinds);
  the prim water's reflection matches the region water's
  at the shared water level.
- **L-WPD-13** — Teardown: IBL flag off → both water kinds
  fall back to the analytic atmosphereColor in the same
  sync; the white placeholder is bound, flag 0, no stale
  cubemap sampled.
- **L-WPD-14** — Rebuild: force an SH fingerprint move →
  the cubemap rebuilds as a fresh texture → both water
  kinds rebind on the next sync; the same texture passed
  every sync in between causes no rebind (no sampler
  churn).
- **L-WPD-15** — Late prim: create a water prim AFTER the
  cubemap landed → it starts in the bound state, flag 1,
  never showing the analytic path before its first sync.

## 8. Base follow-ups

- **BF-WPD-6** — base C ABI export for the cubemap bind:
  `lp_water_prim_bind_environment_map` + the
  syncEnvironment call site carrying it (both branches),
  and the region bind reusing the same resolver. The base
  has NO C ABI export yet and NO water-prims module —
  the base sessions' work.
- **BF-WPD-1–BF-WPD-5** — unchanged from the earlier water
  docs (draw-half export, LlMesh→PrimMesh supply,
  finite-box side walls — trunk half done, displacer cuts —
  trunk half done, cubemap bind — trunk half NOW done).
