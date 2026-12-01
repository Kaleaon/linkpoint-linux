# Spot shadows — Linux parameters (design §6, E-3 remainder)

Mirror cycle 25 (Dec 1, 2026). Source of truth (read-only — do not
modify the Android tree): `SpotShadow.kt` + `SpotShadowTest.kt`
(12/12) in Linkpoint-Android local 22095e8 (remote 5c28af5b,
sessions 241/242); `WorldRenderer.kt` syncLights shadow-slot
selection; `Prefs.kt` shadowDetail; `MoreScreens.kt` radio rows;
capture note `spot-shadows-s241.md`; design §6 spot-shadows
passage (local `NEW-VERSION-DESIGN.md`). Pinned official viewer
cf58687 (spec-capture browser-task:f45bf288 + raw-read follow-up).

## 1. Model

The viewer allocates exactly 2 spot shadow maps when
`RenderShadowDetail > 1` (`allocateShadowBuffer`,
`pipeline.cpp:1004–1010`). Selection is by projected screen
pixel area, NOT nearest and NOT `mNearbyLights` order:
`LLVOVolume::updateSpotLightPriority` (`llvovolume.cpp:3334–3352`)
scores `mSpotLightPriority = gPipeline.calcPixelArea(pos,
LLVector3(r,r,r), *camera)`, evaluated at a doubly-offset point
(`llvovolume.cpp:3342–3350`):

```
eval = light position + (spot direction × r) − (camera at-axis × r)
priority = (r / |eval − camera|)²
```

First pushed forward along the beam by the radius (`:3345–3347`),
then pulled back along the camera's forward axis by the same
radius (`:3349–3350`). `getSpotLightPriority` is `:3329–3331`;
the update early-returns during cube snapshots (`:3336–3339`).
`setupSpotLight` (`pipeline.cpp:9126`, `:9195–9245`) insertion-sorts
into the 2-slot `mTargetShadowSpotLight` by priority — the two
largest projected pixel areas win; slot/fade via
`PROJECTOR_SHADOW_INDEX` (`:9205`) / `PROJECTOR_SHADOW_FADE`
(`:9207–9213`). Cross-fade in `generateSunShadow`
(`pipeline.cpp:9913`, `:10530–10553`).

The trunk is FORWARD and the viewer has NO forward-path spot
shadows (`generateSunShadow` returns if `!sRenderDeferred`,
`pipeline.cpp:9915`), so trunk spot shadows are a deliberate
forward analogue, not viewer parity: Filament's native
shadow-casting spot lights (`LightManager.Builder.castShadows`)
stand in for the viewer's 2 deferred spot maps. The selection
rule is ported exactly; the sampling (5-tap `pcfSpotShadow`,
`shadowUtil.glsl:73–95`) and the `PROJECTOR_SHADOW_FADE`
cross-fade have no Filament analogue — Filament does its own
PCF, and a slot change SNAPS (recorded deviation; see §6).

### Constants (C ABI)

| Constant | Value | Source |
|---|---|---|
| `LP_SPOT_SHADOW_MAX` | 2 | `pipeline.cpp:1004–1010` |
| `LP_SPOT_SHADOW_DETAIL_MIN` | 2 | viewer `> 1` ≡ `≥ 2` |
| `LP_SHADOW_DETAIL_DEFAULT` | 2 | `settings.xml:9461` |
| `LP_SHADOW_DETAIL_NONE` / `SUN_MOON` / `SUN_MOON_PROJECTORS` | 0 / 1 / 2 | viewer UI |
| `LP_SPOT_SHADOW_MIN_DISTANCE` | 0.001f | clamp, `SpotShadow.kt` |

### Rules

- **Gate.** Spot shadows run iff shadow detail ≥ 2. Level 0 =
  no shadows. Level 1 = Sun/Moon only in the viewer, currently
  a NO-OP in the trunk — the sun stays `castShadows(false)`; the
  4-split sun shadow chunk is separate and later. Level 3
  (variance shadow mapping, `pipeline.cpp:9555`) is not a
  documented viewer level and is NOT modelled — detail is
  coerced to 0..2 by the UI and rejected outside 0..2 by the
  C setter (the Android `Prefs` setter coerces with
  `coerceIn(0, 2)` instead — the C boundary validates, and the
  Qt shell only ever offers 0/1/2 through its radio rows, so
  the two never disagree in practice).
- **Priority.** The projected-area proxy `(radius/distance)²`
  at the doubly-offset point, with the constant screen factor
  divided out — ranking by this value is ranking by pixel area
  for a fixed frame. Distance is clamped to 0.001 so a camera
  sitting on the evaluation point scores finite instead of
  infinite. A non-spot scores 0, a radius ≤ 0 scores 0. There
  is NO minimum-priority cutoff in selection: the top 2 spots
  win whatever they score (a radius-0 spec can only reach
  selection by direct construction — the resolver drops
  radius ≤ 0 lights before they become specs).
- **Spots only.** Point lights never win, however big or close
  — the viewer's 2 maps are spot maps only
  (`mShadowSpotLight[2]`), and a point light has no projection
  frustum to shadow-map.
- **Ties keep input order** (stable sort, matching the viewer's
  insertion sort in `setupSpotLight`).
- **camAt** is the camera's forward axis (unit length), taken
  from the lookAt target: (target − camPos), normalised — in
  the trunk, (targetX, targetY, targetZ + 1) − cam.
- **Casters/receivers** (Filament builder flags, shell-side):
  prim `Drawn` renderables `castShadows(true)` +
  `receiveShadows(true)`; terrain `castShadows(true)`
  (`receiveShadows` stays the Filament default true); the
  environment dome (sky/water/clouds/stars) stays false/false;
  the sun stays `castShadows(false)`.
- **Cost.** Only the ≤ 2 winning spot entities render shadow
  maps; the prim/terrain cast flip costs nothing while no light
  casts shadows.

## 2. Qt 6 consumption (Linux parameters)

- **Settings → Graphics, "Shadow detail" radio group** (the
  Android `MoreScreens.kt` rows, translated to Qt 6):
  keyboard-first — Tab moves between the three rows, Space/Enter
  selects, Esc leaves the page without changing the stored value.
  Resizable desktop window; the group lives in the Graphics
  settings page beside the dynamic-sky IBL toggle.

  | Value | Label | Note |
  |---|---|---|
  | 0 | None | No shadows |
  | 1 | Sun/Moon | Reserved — sun shadows not built yet |
  | 2 | Sun/Moon + Projectors | Spot lights cast shadows |

  Labels are the viewer's (`RenderShadowDetail` UI: 0 None /
  1 Sun/Moon / 2 Sun/Moon + Projectors). Takes effect on the
  next light sync, no restart.
- **Persistence.** `~/.config/linkpoint/linkpoint.conf` via
  QSettings (see `docs/LINUX-PARAMETERS.md`), key
  `Graphics/shadow_detail`, default 2 — the Linux analogue of
  the Android `Prefs` key `"shadow_detail"`. This is a global
  viewer preference, NOT per-account (unlike the language
  preference, which is per-account).
- **Renderer wiring (specified, not built — no Qt 6 on this VM,
  no Filament 3D view yet).** Per frame, after
  `lp_resolve_filament_lights`, the shell calls
  `lp_spot_shadow_select` with the resolved specs, the camera
  position, and camAt from the lookAt target; then
  `lp_sync_lights_set_shadow` once per spec (winner → 1, loser
  → 0), then `lp_sync_lights`. A shadow-slot flip rebuilds
  the entity (`LightManager.Builder.castShadows` — Filament
  1.53.4 has no `setCastShadows`, only `Builder.castShadows`,
  `LightManager.h:465`), exactly like a point↔spot flip; the
  applied flag is tracked beside the applied spec
  (`appliedLightShadow`, the `lp_sync_lights_shadow` getter).
  The prim `Drawn` builder gains `.castShadows(true)
  .receiveShadows(true)`; the terrain builder gains
  `.castShadows(true)`; the environment dome builder keeps
  cast/receive false; the directional sun entity keeps
  `.castShadows(false)`.

## 3. Vectors (from `SpotShadowTest`, reproduced in the harness)

Camera at the origin, looking down −Z (`camAt = (0,0,−1)`),
unless noted. `spot(id, pos, r, dir)` defaults: radius 5,
direction (0,0,−1).

| # | Test | Expect |
|---|---|---|
| G1 | gate off (detail 0, 1) | empty selection |
| G2 | gate on (detail 2, 3) | `{1}` |
| S1 | point (1,0,0) r20 + spot (0,0,50) r5 | `{2}` — point never wins |
| S2 | spots z30 / z10 / z20 | `{2, 3}` — near + mid |
| E1 | empty list; points only | empty |
| P1 | spot (0,0,5) r5 | priority exactly 1.0 |
| P2 | near z10 / mid z20 / far z30 | near > far; select `{1, 2}` |
| P3 | r10 vs r2 at z20 | big > small |
| P4 | (10,0,0) r2, dirs −X / −Z / +X | 4/68, 0.04, 4/148; select `{1, 2}` |
| P5 | three identical spots (ids 5, 6, 7) | `{5, 6}` — input order kept |
| Z1 | radius-0 spot; + spots z50 / z10 | priority 0; select `{3, 2}` |
| F1 | spot at origin r5, camera at origin | priority finite, 25,000,000 ± 10 |

The P4 −Z case is the double-offset rule showing: eval pins to
the light position (10,0,0) because the two offsets cancel; a
single-offset port would score (2/√104)² instead of 0.04.

## 4. Traps (do not "fix" them)

- The gate is ≥ 2, not `> 1` in integer terms — same rule,
  different spelling; level 1 is a no-op, not a half measure.
- Point lights never win, however big or close.
- Radius ≤ 0 scores 0, but selection has NO minimum-priority
  cutoff — do not add one; the resolver is the radius gate.
- Ties keep input order — do not "improve" the sort to
  break ties by localId.
- The −Z case pins eval to the light position — the double
  offset is two offsets, not one; a port that applies only the
  beam offset scores P4 wrong.
- The sun is excluded from the slots entirely — never select
  the directional sun as a shadow caster.
- Slot changes SNAP — there is no `PROJECTOR_SHADOW_FADE`
  cross-fade in the trunk; do not fake one with an intensity
  ramp (LightFade already fades intensity; only the shadow
  snaps).
- No fixed shadow-map resolution exists — the viewer derives it
  from screen width × `RenderShadowResolutionScale`; never
  hard-code 1024/2048.
- `LpFilamentLightSpec` gained `radius` in Android session 241;
  the Linux mirror now carries it too — the resolver fills it
  from `LpLightParams.radius`, and the priority reads it. A spec
  built by hand without radius scores 0.

## 5. Deliberately NOT in this chunk

- Projection texture / focus / ambiance application (the
  projector pass is the next chunk — the texture id rides in
  the spec for it).
- Sun shadows (4 splits, separate/later — level 1 stays a no-op).
- Filament implementation (no entity, no `LightManager` call in
  the contract — the shell owns the entities).
- Shadow-map resolution, `PROJECTOR_SHADOW_FADE`, cube-snapshot
  early-return (renderer-internal / no Filament analogue).
- HUD lights: indistinguishable in the trunk (no attach-point
  decode) — a HUD light would illuminate from the avatar's
  position (flagged gap, carried from the E-3 capture).

## 6. Gaps

- G-SS-1: Qt 6 build (Settings radio group + renderer wiring) —
  no Qt 6 on this VM.
- G-SS-2: base `.so` link — the base exports no C ABI yet; the
  header is a target contract.
- G-SS-3: live legs L1–L3 (see §8) wait on the `.so` + scripted
  traffic (OpenSim sends no `PARAMS_LIGHT` in normal traffic).
- G-SS-4: sun shadows (4 splits) — separate chunk, level 1
  stays a no-op until then.
- G-SS-5: projection texture / focus / ambiance — the projector
  pass is the next chunk.
- G-SS-6: HUD lights indistinguishable (carried from E-3).
- G-SS-7: underwater / fog / PBR glint / shoreline still open
  (capture-note honest limits).

## 7. Open items

- O-SS-1: shadow-map resolution on Linux — the viewer derives it
  from screen width × `RenderShadowResolutionScale`; the Qt 6
  shell's viewport width is the input, but no value is pinned
  until the Filament view exists.
- O-SS-2: whether the Settings radio group also shows the
  current winner count (diagnostics) — the Android UI does not;
  a status-bar line is the likely home, undecided.

## 8. Decisions (Linux-side)

- D-SS-L1: the C setter REJECTS detail outside 0..2
  (`LP_INVALID_ARGUMENT`); the Android `Prefs` setter coerces
  instead. The Qt shell only ever offers 0/1/2, so the two
  never disagree in practice; the boundary validates, per this
  header's convention.
- D-SS-L2: the pure functions (priority, select) are computed
  by the stub for real, following the LOD / fade / candela
  precedent — the session calls fail honestly. The brief's
  "every call fails honestly" line is the generic cycle wording;
  the cycles 2–24 pattern for pure functions is stub-computes,
  and the harness proves the 12 Android vectors against it.
- D-SS-L3: `radius` was added to `LpFilamentLightSpec` (after
  `falloff`, mirroring the Android field order) rather than
  inventing a separate shadow-spec struct — the priority reads
  the spec the resolver already produces.
- D-SS-L4: no shadow-map resolution symbol, no cross-fade
  symbol, no cube-snapshot symbol (see §5) — the contract
  declares only what the shell can observe and the base can
  supply.

## 9. Live legs (real `.so` checks, not claimed)

- L1 selection leg: three spots at (0,0,30)/(0,0,10)/(0,0,20),
  radius 5, detail 2 — exactly the 2 nearest win the slots
  (applied shadow flag 1 for localIds 2/3, 0 for 1); at detail
  1 all three read 0.
- L2 snap leg: the same scene, then the (0,0,10) spot moves to
  (0,0,40) so the (0,0,20) and (0,0,30) spots win. The
  (0,0,10) entity is destroyed + recreated with
  `castShadows(false)` and the (0,0,30) entity is destroyed +
  recreated with `castShadows(true)` — a slot change rebuilds,
  never a `setCastShadows` call (there is none), and the shadow
  appears/disappears with the slot (no cross-fade); the light
  intensity keeps fading through the flip.
- L3 teardown leg: logout destroys every entity (sync count 0
  after `lp_sync_lights_destroy`).
