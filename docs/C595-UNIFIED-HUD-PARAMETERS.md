# C595 — Unified HUD pipeline (Android PR #842, Linux parameters)

Target: Android PR #842 merge `e9ac03e43ee11be645e09a4a23b698b3a2a96c38`
head `0024513ad5f7f262deead902245980ff79cd9023` base
`42e1917af3aace2b2a70203fe8337a3e9bc1bfe8` (18f +865/-92): native SL
HUD-space projection replacing bounds normalisation, animated HUD
textures in Filament + GLES, projected HUD hovertext, atomic temporary
HUD suppression for snapshots, stereo-preview HUD touch guard.

Linux translation (never a touch/GLES copy): Qt 6 resizable
multi-window, mouse + keyboard + AT-SPI, single Filament/Vulkan
renderer. Contract: `include/linkpoint_linux/UnifiedHud.h`
(D-C595-1..8), harness `tools/unified_hud_harness.cpp`, superseding
the centre-fit terms of D-C583-5. Qt6 build + base linux `.so`
(U-66) pending — contract-only, no live GPU proof claimed.

## Rules

- Native scale: 1.0 SL HUD metre = 2.0 ortho view units (full
  viewport height) at userScale 1, user clamp [0.05, 10]; root
  position/rotation/scale preserved relative to the attachment
  anchor — no linkset-bounds normalisation, so scripted
  `llSetPos`/`llSetScale` slide/minimise proportionally. Aspect
  bounded [0.1, 10], anchor [-1, 1], edge padding [0, 0.35], pan
  bounded; non-finite user scale rejected, never substituted.
- Extents from 8 oriented corners per prim; position clamped ±64
  with saturation flagged; scale must be finite and positive
  (clamped 64); quaternion finite, non-degenerate, normalised.
  Invalid prims excluded and counted; empty/all-invalid yields no
  extents, never a zero box at the origin.
- One matrix snapshot feeds Vulkan draw, mouse ray picking,
  keyboard/AT-SPI bounds and hovertext: `viewX=-s·y-offsetH+anchorX`,
  `viewY=s·z+offsetV+anchorY`, depth compressed into the 0.015 slab
  under the 0.02 layer step. Pick ray is the exact inverse.
- Animated HUD faces get per-prim material isolation (key = localId
  iff the anim applies to that face); member ids deduped; monotonic
  elapsed clock (backwards/non-finite holds UVs); missing base
  appearance skips the face; instances retire on rebuild and detach.
- HUD hovertext (`llSetText`) projected with the same matrix,
  front-most HUD first; blank/zero-alpha/water-marker filtered;
  gated by the hovertext setting, stereo preview and snapshot
  suppression; body attachments excluded.
- Snapshot suppression is atomic and token-checked (no nesting,
  stale tokens rejected), leaves `manuallyHidden` untouched, and
  restore filters by the current worn set (even when empty) and by
  manual hides made during capture; active edit restored only if it
  was set and is visible again; edit mode rides the snapshot;
  capture restores on every exit path.
- Stereo preview blocks HUD activation on mouse, keyboard and
  AT-SPI paths alike; diagnostic pick and suppressed HUDs never
  activate; hover feedback remains.
- Qt6: per-`QWindow` layer stack, resize/DPR recompute from one
  snapshot, objectNames `unified_hud_*`, localised `hud_hovertext_*`
  keys, XDG `hud_user_scale` persisted normalised.

## Defects not copied

Non-finite user scale silently substituted with 1; aspect floored
but unbounded above and pan offsets unbounded (matrix overflow);
negative/zero/non-finite prim scale admitted or collapsed to 0;
rotation never sanitised (NaN corners clamped to 0, inventing
phantom bounds); hovertext projected from unclamped scale/position
with a fake 0 distance; bare-list visibility snapshots (stale
restore, nested suppress loses outer state, detach-all during
capture resurrects HUDs, active edit invented as last visible,
manual hides during capture ignored, edit mode not restored);
duplicate animated-member ids on rebuild; opaque-white default
appearance substituted for a missing base; material-parameter
failures swallowed; stereo guard covering touch paths only.
