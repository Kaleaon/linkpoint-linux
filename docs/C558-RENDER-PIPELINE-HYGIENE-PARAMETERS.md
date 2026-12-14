# C558 — Render pipeline hygiene (Linux parameters)

Mirror cycle 558. Target: Android PR #554, merge
`32e5b08342a4f73a85b7b5df37e6df7f824a0845`, head
`5e7b65d00284de0839e87962b688542c260077c4`, base
`94c024f8b994e1d5ca6338cb4f3cc5da32f11db4`, 8 files
+806/-117 (PAT gh.py pulls/554+files, GH_LIMIT=1000000).
Deterministic queue first item (#554/#542/#541/#520/#519/#517),
merged, substantive, not mirrored all-shells before. No skips.
Linux #549 (cycle 557) remains owed separately.

## Android semantics mirrored

- Offscreen: ES3 depth24 → verified depth16; colour
  RGBA16F → R11F_G11F_B10F → RGBA8, completeness-verified;
  ES2 depth16/RGBA8 only.
- Sky tone-mapped exactly once: offscreen raw linear
  (post maps), direct tone-mapped; sun disc/halo uses
  sunDiffuse, lighting uses lightDiffuse.
- `horizonMask = smoothstep(0.0, 0.04, d.z)` gates sun/moon
  disc, halo and glow.
- EGL_CONTEXT_LOST: drop handles, no delete on dead
  context, recreate, re-attach valid surface, re-init.
- Per-view camera position from pose.eye per viewport.
- Fullbright PBR/KHR/emissive → lit program uFullbright=1,
  emissive after the mix; plain fullbright → unlit.
- State hygiene: blend/cull restored, texture unit 0,
  unbind in finally. Near 0.1 / far 1000 unchanged.

## Linux translation (D-C558-1..8)

Filament/Vulkan + Qt6 desktop, resizable multi-viewport:
Vulkan format-feature probe (renderable+blendable+
filterable+complete) in the same preference order with an
explicit degraded flag; device/surface-lost recovery with
bounded retries (3) and surface-validity gate; RAII
save/restore of prior render state; per-viewport
generation-tagged camera value; single-owner emissive
(no double-count with c554 exposure-0 emissive).
No XDG pref added — probe/recovery state is runtime only.

Contract: `include/linkpoint_linux/RenderPipelineHygiene.h`,
ABI `lp_c558_renderhygiene_*`, harness
`render_pipeline_hygiene_harness`. Qt6/Filament Vulkan
wiring + base linux .so pending U-66 — contract-only,
labelled. Base untouched (U-67).

## Defects not copied

Source-text contract tests; completeness-only HDR probe;
silent HDR fallback; unbounded context recreate assuming
a valid surface; NaN horizon direction; hardcoded assumed
prior state; fullbright-emissive double-count; shared
per-view scratch reentrancy.
