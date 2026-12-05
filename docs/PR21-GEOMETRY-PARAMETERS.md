# PR #21 — Aurora geometry / rendering parity (Linux parameters)

Mirror cycle 178 (Dec 5, 2026). Mirror target: Android PR #21,
"Fix geometry and rendering parity gaps" (Aurora Viewer
comparison) — merge 81ff505b (parents 98b61e9e + 7b8b9b7e; 9
files, +154/-21), branch commits e278af37 + 7b8b9b7e; CI #76 +
Publish #95 SUCCESS; release v2.0.0.95 shipped. Pinned from
the trunk at those refs via the GitHub API (gh.py, full
per-file patches), not from the brief alone. Water-track
audit s460-pr21-water-audit.md (Android goal hidden_files):
NO Water* file touched; the flexi recompute is compatible
with the water surface rule (see §4).

This document specifies the Linux consumption of the four
PR #21 rules. The C ABI contract is in
include/linkpoint_base.h (the "Aurora geometry / rendering
parity — PR #21" section); the check is
tools/pr21_geometry_harness.cpp (103 checks, all stub-computed
for real against the trunk's own test vectors).

## 1. Circular-path prim volumes (PrimVolume.kt)

### The trunk rules (e278af37)

- `pathCurve` high nibble `0x30` is now the **alternating
  circle2** (Objects.kt doc). `0x20` stays plain circle;
  other values are treated as a line.
- Circular-path steps apply, per step `k` at path parameter
  `t = b + (e - b) * k / (n - 1)` and angle `a`:
  - **radiusOffset**: the path radius lerps from
    `radiusStart = r0 * (offset < 0 ? 1 + offset : 1)` to
    `radiusEnd = r0 * (offset > 0 ? 1 - offset : 1)`.
    A negative offset shrinks the START radius, a positive
    offset shrinks the END radius; offset 0 leaves both at r0.
  - **skew**: `z += (t - 0.5) * skew`. At skew 0.4 the bounds
    move by exactly +/-0.2 (7b8b9b7e fixed the test to compare
    against the unskewed bounds, not absolute -0.36/+0.36).
  - **shear**: `x = radius * cos(a) + shearY * radius * sin(a)`,
    `z += shearX * radius * sin(a)`.
  - **circle2 alternation**: `z += +0.5` on even steps,
    `-0.5` on odd steps. The trunk test pins the bounds:
    circle2 matches the circle's x/y bounds and pushes z
    below by more than 0.4 and above by more than 0.4.
- **closedRing** is now a conjunction: `b <= 1e-4 && e >=
  0.9999 && |rev - 1| < 1e-3 && |radiusOffset| < 1e-3 &&
  |skew| < 1e-3 && |taperX| < 1e-3 && |taperY| < 1e-3 &&
  |twist - twistBegin| < 1e-3 && (!circle2 || pathScaleX >=
  0.99)`. Any one term opens the ring.
- **End caps**: built exactly when the ring is NOT closed —
  including cut half-circle (sphere) profiles now. The cap
  fan centre is `V2(0, 0)` with start index 0, EXCEPT when
  the profile is open AND NOT a half circle, where the centre
  is the loop's first point (`ring.pts[0]`) and the fan starts
  at index 1. The trunk test pins the cut sphere
  (`profileCurve = 5`, `pathBegin = 0.25`, `pathEnd = 0.75`):
  faces 0 and m+1 exist with non-empty indices.
- Still an approximation (trunk KDoc, unchanged): the
  circular-path hole-size mapping uses a fixed torus
  proportion. Profile cuts on a half-circle profile still do
  NOT get their own end faces — only the path ends are capped.

### Linux consumption

- The shell calls `lp_prim_mesh_build` with an
  `LpPrimPathParams` and renders the returned `LpPrimMesh`
  through the Filament view (mesh upload, face indexing 0
  top / 1..m outer / m+1 bottom / inner + profile cuts).
  Until the base exports its C ABI, the build verb fails
  honestly `LP_NOT_LINKED`; the pure path helpers
  (`lp_prim_path_is_circle2`, `_radius_start/_end/_at`,
  `_alternate_offset`, `_step`, `_closed_ring`,
  `_cap_needed`, `_cap_centre_is_origin`,
  `_cap_start_index`) are computed for real by the stub and
  are the checkable half of the rule.
- No new preference, no new XDG file: geometry parity is a
  renderer-correctness rule, not a setting. The resizable
  desktop window, keyboard-first Tab/Enter/Esc navigation,
  and `~/.config/linkpoint/` layout are unchanged by this
  chunk.

## 2. Flexible-prim normals (DynamicPrimEffects.kt)

### The trunk rule (e278af37)

After bending positions, per-vertex normals are recomputed
from the deformed triangles:

1. For every index triplet with all three indices in range,
   accumulate the **unnormalised** cross product `ab x ac`
   (area-weighted) into each of its three vertices.
2. Normalise each vertex normal.
3. A vertex whose accumulated length is `<= 1e-12` is
   degenerate: fall back to the original normal at that
   vertex, normalised (trunk `getOrElse` defaults 0, 0, 1
   when the input array is short).

The returned `MeshFace` carries the recomputed normals; the
input normals are no longer returned unchanged. The trunk
test pins: deformed normals differ from the input, and every
deformed normal is unit length (tolerance 1e-4).

### Linux consumption

- The shell calls `lp_flexi_recompute_normals` on the base's
  deformed positions (plain `float` arrays: positions,
  input normals, indices, `vertex_count * 3` outputs). A
  trailing partial index triplet is silently ignored, exactly
  as the trunk's `while (tri + 2 < size)` loop. Out-of-range
  indices skip their triangle. The C ABI always takes a full
  `vertex_count * 3` input array, so the trunk's short-array
  `getOrElse` case has no C-ABI analogue and is not pinned.
- The harness replays the rule on a bent quad (one corner
  lifted to z=1): vertex normals `(-1,-1,2)/sqrt(6)`,
  `(0,-1,1)/sqrt(2)`, `(-1,0,1)/sqrt(2)`; the degenerate,
  out-of-range, and partial-triplet cases are pinned too.

## 3. Skinning: unknown-joint fallback (AvatarRig.kt)

### The trunk rule (e278af37)

`MeshSkinner.palette` for an unknown/custom joint now
computes `pelvis * inverseBind[j] * bindShape` — the joint
keeps its inverse-bind transform, so its vertices remain in
the mesh's authored bind pose. The OLD fallback (`pelvis *
bindShape`, parenting the custom joint rigidly to the pelvis
in bind pose) is gone and must not be reintroduced. The trunk
test pins the golden: `bindShape` translated `(0.3, -0.2,
0.1)`, `inverseBind` translated `(0.4, 0.1, -0.05)` ->
palette translation `(0.7, -0.1, pelvis[14] + 0.05)`.

### Linux consumption

- The shell uses `lp_skin_unknown_joint_matrix(pelvis,
  inverse_bind, bind_shape, out)` (pure, column-major
  `float[16]`, translation in `[12..14]`) for the fallback
  joint, and `lp_mat4_mul` for the composition. The full
  palette call stays behind the cycle-2 animesh contract
  (`lp_animesh_pose_*`); no new session verb is declared
  for it here.
- The harness replays the trunk golden at 1e-5, checks the
  pelvis-z carry-through (`2.5 -> 2.55`), and proves the old
  fallback differs (`0.3`, not `0.7`).

## 4. Inverse-transpose normal transforms (GlesShaderLibrary.kt)

### The trunk rule (e278af37, indentation fixed 7b8b9b7e)

The `PRIM_LIT` and `RIGGED_MESH` vertex shaders (ES2 + ES3,
four shaders) now transform normals with:

```glsl
vec3 transformNormal(mat4 transform, vec3 normal) {
    vec3 x = transform[0].xyz;
    vec3 y = transform[1].xyz;
    vec3 z = transform[2].xyz;
    float determinantSign = sign(dot(x, cross(y, z)));
    return normalize(determinantSign * (cross(y, z) * normal.x
        + cross(z, x) * normal.y + cross(x, y) * normal.z));
}
```

instead of `normalize(mat3(uModel) * aNormal)`. The rigged
shader applies it twice (skin matrix, then model matrix).
`GlesEngineTest` pins the shader source contains
`"cross(y, z) * normal.x"` and `"transformNormal(uModel"` and
does NOT contain `"mat3(uModel) *"`.

### Linux consumption — Filament, NOT copied GLSL

- The four GLSL shaders are Android/OpenGL-specific and are
  **NOT copied**: Linux is Filament on Vulkan. The rule
  travels as pure math: `lp_normal_transform_inverse_transpose`
  transcribes the GLSL formula exactly (column-major
  `float[16]`; `transform[0]` is the first column), and
  `lp_normal_transform_determinant_sign` exposes the sign.
  The Filament material applies this formula to every lit
  normal (model matrix, then the skinned normal through the
  skin matrix first for rigged meshes — the same double
  application the trunk's rigged shader performs).
- Linux divergences, pinned not papered over:
  - There is no GLSL shader source on Linux, so the trunk's
    source-grep test has no Linux analogue. The harness
    instead proves the FORMULA against vectors where the
    naive `mat3` multiply gives a DIFFERENT answer (a
    sheared matrix: inverse-transpose keeps `(0,1,0)` where
    naive gives `(0.5,1,0)` normalised) and where the
    determinant sign matters (a mirror: `(1,0,0)` becomes
    `(-1,0,0)`), plus the double application.
  - The trunk's GLSL `normalize(0)` is undefined for a
    singular model matrix. This contract REFUSES a singular
    matrix (`LP_INVALID_ARGUMENT`) instead of inventing a
    normal; the Filament material path guarantees a
    non-singular model matrix.
- This is the general form of the "scaled normal" rule the
  water section already cites for diagonal scale
  (inverse-transpose, then normalise) — the water surface
  rule and this transform now agree by construction.

## 5. Water compatibility (s460 audit)

- No `Water*` file was touched by PR #21.
- The flexi recompute is compatible with the water surface
  rule (faces with local scaled normal z > 0.5): on a
  flexible water-marked prim the rule now sees the DEFORMED
  normals — the correct shape, not a regression. The harness
  checks the bent-quad normals all keep z > 0.5, so the
  surface rule still fires.
- The `PrimVolume` changes alter generated mesh geometry for
  circular-path prims; a water-marked prim of those shapes
  gets a more faithful mesh, and the water rules (hide the
  marked prim's faces, surface = normal-z > 0.5 faces, level
  = top of those faces) are shape-agnostic and unaffected.
- The inverse-transpose fix is a general rendering-
  correctness fix; water shaders consume normals through the
  same path and benefit, nothing water-specific changes.

## 6. Deliberately NOT declared

- No GLES shader symbol, shader-catalog entry, or
  `GlesShaderProgramId` (Android/OpenGL-specific).
- No Filament `Engine`/`SwapChain`/material symbol (the
  material applies the formula; its construction is the
  Filament 3D view's job, not this contract).
- No full `PrimVolume.build` mesh-content accessor (the
  shell's observable end is `lp_prim_mesh_face_count` +
  `lp_prim_volume_mesh_bounds` on the built mesh; the pure
  path helpers cover the changed rules). The existing pure
  `lp_prim_mesh_bounds` (over caller-supplied
  `LpPrimTriangle` arrays, cycle 87) is a different function
  and is untouched.
- No flexi-deform entry point (the deform step itself is
  base-side; the shell calls the pure recompute on the
  deformed positions).
- No pose-coordinator / full-palette symbol (its pieces are
  the cycle-2 animesh and cycle-175 constraint contracts).
- No LOD, culling, or tier symbol (cycles 13/177 own those).

## 7. Test vectors (trunk, replayed in the harness)

| Vector | Source | Expected |
|---|---|---|
| circle2 alternation | PrimVolumeTest | z spread 1.0 (+0.5 even / -0.5 odd); x/y bounds equal to circle |
| radiusOffset 0.5 | PrimVolumeTest | step x 0.5 at t=0, 0.25 at t=1 |
| skew 0.4 | PrimVolumeTest (7b8b9b7e) | bounds z -0.2 at t=0, +0.2 at t=1 |
| shear 0.4/-0.3 | PrimVolumeTest | step (x,y,z) = (-0.15, 0.5, 0.2) at angle pi/2 |
| cut sphere | PrimVolumeTest | ring open, cap needed, centre V2(0,0), start 0 |
| flexi bent quad | ViewerParityTest | normals differ, all unit (1e-4); v0 (-1,-1,2)/sqrt(6) |
| unknown joint | RiggedMeshTest | palette (0.7, -0.1, pelvis[14]+0.05) at 1e-5 |
| inverse-transpose | GlesEngineTest | non-uniform scale -> (1,2,0)/sqrt(5); shear keeps (0,1,0); mirror -> (-1,0,0) |

## 8. Pending (honest, not faked)

- Qt 6 build (no Qt 6 on this VM); base `.so` link (the base
  exports no C ABI yet — the stub proves the contract only).
- Live geometry leg: `lp_prim_mesh_build` on a circle2 /
  cut-sphere prim vs the local OpenSim, flexi deform +
  recompute on a live flexible prim, inverse-transpose in
  the Filament material on a non-uniformly scaled prim,
  skinning fallback on a mesh with a custom joint — all wait
  on the `.so` + the Filament 3D view + a live session.
- The face-existence half of the cut-sphere test (faces 0
  and m+1 with non-empty indices) is a real-`.so` check on
  the built mesh, not a stub check.
