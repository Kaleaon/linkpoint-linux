# C551 — Sculpt seam/invert + linear prim taper/shear parameters (Linux)

Mirror cycle 551 (Dec 13, 2026). Target: Android PR #545
"Fix sculpt seams, invert winding, and linear prim
taper/shear math", merge
`dbd057fcc2b5b342a0f377f776f83a4a4afe0e45`, head
`5ff05d987112bc016d86a474d7ed2608d3ad3b1b`, base
`417eaa31645f771b52fe28d6589319345179d56d`, 4 files
+585/-111, read exact via PAT `gh.py` pulls/545+files and
git blobs (PrimVolume `4bb6b1b1`, Sculpt `07d8daba`,
tests `0f9f5d99`/`e01c8e0c`; GH_LIMIT=1000000, uppercase).

Identification: first-parent walk `ac946d02..c37beb70` —
#548 (head) is CI-only, #545 is the newest substantive
app change. No prior Linux sculpt/prim-volume contract.
Camera-bookmark remains owed separately, not substituted;
B0 offline-planet fallback not needed.

## Contract (`include/linkpoint_linux/SculptPrimGeometry.h`)

Sculpt: baseType = type & 7 (1 sphere, 2 torus, 3 plane,
4 cylinder), mirror 0x80 negates X only, invert 0x40,
reverse = mirror xor invert flips winding
(a,b,c)(b,d,c) → (a,c,b)(b,c,d) without mirroring u.
Grid capped 32, nearest-sampled, rows bottom-up, texel
RGB → xyz in -0.5..0.5. wrapsX = type != plane,
wrapsY = torus; a non-pre-duplicated seam gets a
duplicated closing column/row copying column/row 0, UVs
monotonic 0..1 over the expanded grid. Seam normals
averaged only when coincident; sphere pole rows averaged
whole, seam column included. Android 16×16 vectors
reproduced: open sphere/cylinder 17×16, pre-duplicated
16×16, plane 16×16, open torus 17×17, closed torus
16×16, pole |nz| > 0.9, four mirror/invert combos.

Linear prim path: `taperScale(taper,t)` = taper ≥ 0 ?
1 − taper·t : (1+taper) − taper·t. Step offset
(shearX·(t−0.5), shearY·(t−0.5), t−0.5) — shear centred —
scale `taperScale(1−pathScaleX,t)·taperScale(taperX,t)`,
so pathScale in (1,2] shrinks the bottom (1.5/1.25 →
bottom 0.25/0.375, top 0.5/0.5; 2.0 collapses the
bottom; 0.5 halves the top; shearX 0.5 → bounds
−0.75..0.75, centres ∓0.25). Circular path out of slice.

## Linux parameters (translation, not copy)

Qt6 desktop: geometry built on a worker thread from the
decoded sculpt image / prim params, handed to the owner
window's Filament Vulkan viewport as immutable buffers;
resizable multi-window shell, each window uploads its own
copy; build failure is an AT-SPI-announced owner-window
status, never modal; no XDG persistence of
simulator-supplied geometry.

## Defects not copied (8)

1. No input validation (0 dims/components crash) →
   reject, empty mesh.
2. Unknown baseType 0/5/6/7 silently wraps like sphere →
   reject outside 1..4.
3. SEAM_EPSILON 0.02 (~5 texel steps) treats distinct
   near-seam vertices as pre-duplicated (hole) → 0.004.
4. Components 1–2 reuse last channel → require ≥ 3.
5. Opposing-normal average silently leaves seam → share
   first non-degenerate normal.
6. Unclamped pathScale/taper/t/shear → negative flipped
   scales, NaN poisoning → clamp ranges, reject
   non-finite.
7. Pole averaging on any flat sphere row → require X and
   Y collapse at the tighter epsilon.
8. Silent 32-grid downsampling → sampled vs source dims
   reported in the result.

## Pending

Contract only. Qt6 worker/viewport wiring, base
linuxX64/linuxArm64 `.so` linkage and live-grid sculpt/
prim behaviour are U-66 pending, labelled. Geometry is a
base commonMain candidate (U-67 note only); base
untouched. Camera-bookmark Linux slice still owed.
