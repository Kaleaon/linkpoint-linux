# C592 — SurfaceInfo wire order, UV/ST, touch normals (Linux parameters)

Mirror cycle 592. Target: Android PR #815 merge
`8390a44742f468a11549c37a223548c75ce187ea`, head
`e503348480fda1121041421c6057d6a218fde6e0`, base
`65dcc304947622507cedc46e31a6a823965c11dc` (17 files, +597/-160).

Linux gap: `LpGrabSurface` (U-60) already carried the template field
order, but UV/ST semantics, the exact 64-byte serialization, and
normal/binormal computation were unpinned — a Qt pick could still swap
UV/ST or send zero frames. Contract: `include/linkpoint_linux/SurfaceInfo.h`
(D-C592-1..8), harness `tools/surface_info_harness.cpp`.

## Contract summary

- Wire (ObjectGrab 117 / ObjectGrabUpdate 118 / ObjectDeGrab 119):
  count `u8=1`, UVCoord, STCoord, FaceIndex s32, Position, Normal,
  Binormal — 64-byte block, little-endian. Old face/pos/uv/st order retired.
- `uv` = TextureEntry-transformed (`llDetectedTouchUV`); `st` = raw
  surface coordinates (`llDetectedTouchST`); both `(x, y, 0)`.
- Triangle frame: barycentric vertex normals divided by prim scale,
  geometric `e1 x e2` fallback; binormal `dP/dv` orthogonalized against
  the normal, flagged orthogonal fallback on degenerate UVs, both zero
  (flagged unavailable) on a degenerate normal.
- OBB slab frames per axis/sign; frame rotated by the prim/HUD quaternion.
- Grab, update, and de-grab carry the identical SurfaceInfo; a new grab
  de-grabs the previous pick with its own stored frame.
- Avatar/centre default `uv = st = (0.5, 0.5, 0)` with the frame zero
  and explicitly flagged unavailable — never passed off as measured.

## Linux parameters

Qt 6 `QWindow` mouse/keyboard pick over the Filament/Vulkan viewport
fills `SurfaceInfo` once; Qt code never re-derives UV/ST or hand-rolls
wire bytes. AT-SPI touch actions reuse the same pick. No XDG
persistence. The base linux `.so` (U-66) owns serialization on the live
circuit.

## Defects not copied

Division by zero/NaN prim scale; non-finite barycentric/position/UV
inputs accepted; fallback binormal presented as measured; unflagged
zero frame on avatar centre picks; source-substring tests. All inputs
fail closed here.

## Pending (honest)

Qt 6 build and base linux `.so` link are U-66 pending — contract-only,
labelled. No live touch proof claimed; that waits on the `.so` plus a
scripted touch against local OpenSim.
