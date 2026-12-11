# C448 — Android 5959400e sub-chunk D residual (Linux parameters)

Mirror cycle 448, Dec 11, 2026. Target: Android commit
`5959400e1f409846bf418f3b11eb1c38b9743f84` sub-chunk D
RESIDUAL only, read exact via the PAT route (gh.py GET,
GH_LIMIT=1000000, uppercase; commit patches for Models,
Hud, LlMesh, SceneStore, WorldPicker, WorldRenderer,
GlesWorldRenderer, HudRenderer, GlesShaderLibrary).

Credited in cycle 447 and NOT re-credited here:
TeleportHistoryEntry/Filter and InventoryState link
resolution. This cycle takes only the Models residual
(`WornWearable`, `TeleportHistoryState.recentLocations`)
plus the scene/renderer residual files.

## Linux translation

The Linux shell is C++ + Qt 6 with Filament on Vulkan over
the linkpoint-base linuxX64/linuxArm64 `.so` C ABI. There
is no HUD, mesh, picker, or renderer surface in `src/` yet
(LoginDialog / SessionController / main only), so this is a
pure C ABI contract in `include/linkpoint_base.h`, computed
for real by the labelled stub in
`tools/linkpoint_base_stub.cpp`, and checked by
`tools/d_residual_harness.cpp`. Contract-only, labelled.

Decisions:

- D-C448-1: no Qt/Filament/GL verb declared. Qt wiring
  (HUD scene, mesh decode, picker, Filament renderer) is
  catch-up once those surfaces exist.
- D-C448-2: WorldRenderer (Filament) and GlesWorldRenderer
  (GLES) are twins — mirrored ONCE as shared plans. On
  Linux, Filament Vulkan is the primary renderer; the GLES
  twin maps to the fallback path, including the
  `gpuSkinningEnabled` signature term and the ES2/ES3
  skinning shader rule (identical in both).
- D-C448-3: SceneStore traversal contract takes
  parent→child edges over existing nodes. Android marks a
  child visited before checking the object exists (a
  missing child is visited but not collected or expanded);
  the edge-list form cannot express a missing node, so
  that sub-case is noted here for the Qt wiring.
- D-C448-4: HUD pick rotation is caller-supplied as a
  row-major orthonormal matrix (Qt/Filament side owns
  quaternion conversion); the stub applies rot^T for the
  inverse. Ray-triangle is Möller–Trumbore; Android's
  `rayTriangle` epsilon is not in the patch, so the stub
  uses 1e-12 determinant rejection — revisit if the full
  Hud.kt source is mirrored.
- D-C448-5: priority and baked-slot constants are symbolic
  (transparent=1/opaque=0, UPPER_BAKED passed in) since
  FilamentRenderPolicy / AvatarTextureSlots values are not
  in the residual patch.

## Contract summary

- Models: `WornWearable(itemId, assetId, wearableType)`;
  valid iff both ids non-empty and code 0..16; body-part
  codes 0..3, BoM 13/14/16. `recentLocations` sits beside
  the back/forward stacks; canGoBack/Forward read only
  their own stacks.
- Hud: signed scale clamp at 1e-4 (zero → +1e-4); mesh
  ray-triangle pick with position/UV bounds checks, UV
  barycentric interpolation with clamp(bu)/clamp(bv)
  fallback, `depth = hudPos.x - origin.x`, nearest wins.
- LlMesh: `alt_inverse_bind_matrix` invalid entries are
  dropped (mapNotNull) and the alt set is kept only when
  the surviving count equals the joint-name count;
  whole-triangle u16 validation (all three indices < n,
  trailing partial dropped, n<=0 skips the face); u16
  normals `/65535*2-1` then normalized, `(0,0,1)` when
  length <= 1e-6.
- SceneStore: visited-set BFS for linkset-subtree
  collection (diamond/cycle safe, root first) and for
  removal orphan cleanup (frontier iterations depth
  0..8, empty children is a no-op).
- WorldPicker: transform/isRigged providers; avatar half
  extents (0.32, 0.38, h/2) with h clamped 0.6..4.0;
  rigged (1.5, 1.5, 1.8); rigid pad 0.65 vs 0.5 on
  shear/radiusOffset > 1e-4, half-extent floor 0.025;
  triScale (1,1,1) for rigged, object scale otherwise.
- Renderer twins: isRiggedMeshObject gate chain;
  pickTransform kinds (world / HUD-null / avatar /
  bone-anchored / missing-null); cpuFacesForPick skinned
  faces via palette with pose height owner scale.z or
  animesh scale.z clamped 0.5..3; mediaTextureIds and
  FACE_TO_BAKED_SLOT indexed by faceIndex (UPPER_BAKED
  fallback); prim_blend priority re-evaluated over all
  faces (HUD never sets); GLES signature hash includes
  gpuSkinningEnabled.
- HudRenderer: null faces mark incomplete unless the
  mesh/sculpt asset has a recorded failure;
  appearances array sized max(maxFaceIndex,0)+1 with
  bounds-checked placement.
- GlesShaderLibrary: skin weights normalized by wSum
  when wSum > 1e-5, identity matrix otherwise; joint
  index `int(clamp(joint+0.5, 0, MAX_BONES-1))`.

## Pending (honest, not faked)

Qt 6 build (no Qt 6 on VM); base `.so` link (no C ABI
export yet — contract only); Qt HUD/mesh/picker/Filament
renderer wiring; live HUD pick and rigged-attachment pick
legs. Base untouched (U-67); Hud/LlMesh/SceneStore/
WorldPicker plans are base candidates.
