# E-5 Glow / Bloom — Linux parameters

Mirror cycle 45 (Dec 1, 2026). Design §6 E-5, CLOSED in the
Android trunk (session 256); this doc is the Linux shell's
consumption of that design. Authority is design §6; the
trunk reference is core `Glow.kt` (`resolveGlowBloom`,
`GlowSettings` at the twelve viewer defaults) +
`WorldRenderer.syncGlow` + `Prefs.glowOn` /
`ViewerHost.glowOn` / Settings → Graphics toggle.
Pinned official viewer cf58687
(`cf5868712b8a6cad93f7bdca550206a318f6c7fa`); Filament 1.81
`BloomOptions` semantics from
`filament/include/filament/Options.h` at v1.81.0 (raw read
19:36 CST, Dec 1, 2026).

## 1. What glow/bloom is

A face registers into PASS_GLOW (or PASS_GLTF_GLOW) when
`!is_alpha && sRenderGlow && te->getGlow() > 0.f`
(`llvovolume.cpp:6941–6948`) — glow does NOT need
fullbright. The TE glow becomes the alpha of the
per-vertex emissive attribute (`LLColor4U(0, 0, 0, glow)`,
`llface.cpp:2133–2151`, glow scaled 0–255). The viewer's
chain (`pipeline.cpp:8027` `renderFinalize` → `:8076`
`generateGlow` → `:8081` `combineGlow`) extracts from the
TONEMAPPED final image, blurs it, and adds it back with a
pure per-pixel addition (`glowcombineF.glsl`: `frag_color
= texture(diffuseRect, tc) + texture(emissiveRect, tc)` —
no strength, clamping or tonemapping). The gate is inside
`generateGlow` (`:7370`, `if (sRenderGlow)` — else the
combine adds black, a no-op). `sRenderGlow` is set in
`LLViewerShaderMgr::setShaders()`
(`llviewershadermgr.cpp:579`) from the `RenderGlow`
setting, and forced false if the glow shaders fail to
load.

The Linux shell does NOT rebuild that chain. The Filament
route is DECIDED (design §6, trunk session 256):
Filament 1.81's built-in bloom (`View.setBloomOptions`,
`Options.h:271–383`), NOT a custom extract/blur/combine
chain.

## 2. The twelve viewer defaults

From `settings.xml` at cf58687 (line numbers from the
trunk's raw read, 12:37 CST Dec 1, 2026). All twelve are
in `LpGlowSettings` (`include/linkpoint_base.h`, "Glow /
bloom" section) and echoed by the stub's
`lp_glow_get_settings`:

| Setting | settings.xml | Default |
|---|---|---|
| `RenderGlow` | :8970 | true |
| `RenderGlowIterations` | :8981 | 2 |
| `RenderGlowLumWeights` | :8992 | (1, 0, 0) |
| `RenderGlowMaxExtractAlpha` | :9007 | 0.25 |
| `RenderGlowMinLuminance` | :9018 | 9999 — **INERT** |
| `RenderGlowResolutionPow` | :9029 | 9 |
| `RenderGlowHDR` | :9040 | false |
| `RenderGlowStrength` | :9051 | 0.325 |
| `RenderGlowWarmthAmount` | :9062 | 0 |
| `RenderGlowWarmthWeights` | :9073 | (1, 0.5, 0.7) |
| `RenderGlowWidth` | :9088 | 1.3 — no Filament analogue |
| `RenderGlowNoise` | :9099 | true — no Filament analogue |

## 3. The mapping to Filament (`lp_glow_resolve_bloom`)

| Viewer | Filament `BloomOptions` |
|---|---|
| `RenderGlow` | `enabled` (+ the post-processing gate — bloom only runs with post-processing on, so the view is post-processed iff glow is on, exactly like the viewer's `sRenderGlow` gate inside `generateGlow`) |
| `RenderGlowStrength` 0.325 | `strength` (Filament range 0–1; the resolver clamps) |
| `RenderGlowResolutionPow` 9 | `resolution` = `glowBufferResolution` = 512 (Filament: minor-axis resolution, silently clamped to `[2^levels, min(original, 4096)]`) |
| `RenderGlowIterations` 2 | `levels` = kernel passes = 4 (Filament: "number of successive blurs", 3–12; the resolver clamps) |
| combine = pure addition | `blendMode` ADD (Filament: "modulated by the strength parameter and added to the scene") |
| — | `threshold` = true, always. Filament applies "a threshold at 1.0 on the source image" (`Options.h:251–253`). That is what makes the mapping work: the trunk's unlit materials already add `uGlow` to the fragment colour (`prim.mat:54`, `prim_blend.mat:113`), so a glowing face exceeds 1.0 and the threshold picks it up — the analogue of the viewer's alpha-driven extract, which has no Filament counterpart. |
| tone mapping | `LINEAR` while post-processing is on — the trunk's materials already output display-ready colour, so the post chain must not tone-map twice. |

The pure viewer formulas, recorded in the header and
computed for real by the stub:

- Buffer resolution (`createGLBuffers`): `glow_res =
  llmax(1, llmin(512, 1 << RenderGlowResolutionPow))` — 512
  at the default. NOTE: `generateGlow` itself clamps to
  1024 (`pipeline.cpp:7421–7422`) — the buffers are
  allocated at the 512-clamped size; the 1024 clamp feeds
  only the blur delta, never the buffer size.
- Kernel pass count (`generateGlow`, `:7424`): `kernel =
  RenderGlowIterations * 2` — 4 passes at the default.
- Blur delta (`generateGlow`, `:7425–7431`): `delta =
  RenderGlowWidth / glow_res`, halved when `glowResPow <
  9`, with `glow_res` under the 1024 clamp — at the default
  pow 9 both clamps are 512, so the delta is `1.3 / 512`.
  Recorded for the mirror shells; there is no Filament
  analogue (spread comes from `resolution` + `levels`).
- Extract (`glowExtractF.glsl`, 63 lines): `lum =
  smoothstep(minLuminance, minLuminance + 1, dot(col.rgb,
  lumWeights))`, `warmth` the same shape over the max
  weighted channel; `frag_color.a = max(col.a, mix(lum,
  warmth, warmthAmount) * maxExtractAlpha)`.

## 4. The honest mismatch

Filament blooms ANY pixel over 1.0, not only glow faces,
while the viewer blooms only the glow alpha (auto-glow
inert at the defaults). The trunk's materials stay ≤ 1.0
without the `uGlow` additive, so in practice the
threshold fires on glowing faces; **on-device tuning is
owed, not faked.** The Linux shell records the same
mismatch and owes the same tuning once the Filament 3D
view runs.

## 5. Traps NOT to copy

- Do NOT "fix" `minLuminance`. It is INERT in the viewer:
  `generateGlow` hardcodes 9999 (`pipeline.cpp:7381`)
  and never reads the `RenderGlowMinLuminance` setting,
  so at the defaults lum and warmth are 0 and the extract
  alpha is just the image alpha. The brightness auto-glow
  path never triggers at the defaults; the glow that
  reaches the blur is the image alpha, which the separate
  PASS_GLOW pass sets from the per-face TE glow. The
  default 9999 is carried in `LpGlowSettings` only so a
  future settings UI cannot "fix" it into doing something
  the viewer does not do. `lp_glow_set_settings` stores
  the value but the resolver never feeds it to Filament
  (there is no such `BloomOptions` field).
- Do NOT treat TE glow as a PBR emissive term.
  `pbropaqueV.glsl` has no emissive vertex input and
  `pbropaqueF.glsl:103–104/:119–120` emissive is material
  `emissiveColor * emissiveMap` only (alpha 0) — TE glow's
  rendering path is the separate glow pass, not the PBR
  emissive output. (Which shader consumes the
  TYPE_EMISSIVE vertex alpha into the final image alpha —
  candidates `gDeferredEmissiveProgram` / `gPBRGlowProgram`
  — and the exact formula were NOT line-verified at
  cf58687; recorded, not guessed.)
- Do NOT wire `threshold=false`. The 1.0 threshold IS the
  selection mechanism — it is what picks glowing faces
  out of the frame. The trunk's materials add `uGlow` to
  push glowing faces over 1.0; without the threshold
  there is no selection at all.
- Do NOT read `RenderGlowHDR` as a buffer-format choice.
  The viewer glow buffers are `GL_RGBA`; Filament bloom
  works on its own HDR buffer — no shell action.
- Do NOT treat the 1024 clamp as the buffer size (see §3).
- Do NOT build a custom extract/blur/combine chain. The
  Filament route is decided; the viewer chain lives here
  only as the pure-helper record.
- Do NOT add a noise/dither symbol or a width knob.
  `RenderGlowNoise` is on by default in the viewer (its
  `mTrueNoiseMap` is a PROCEDURAL 128×128 texture,
  `ll_frand()*2-1`, `GL_RGB16F`, `TFO_POINT` — not an
  asset, no default UUID), but there is no noise input on
  `BloomOptions` and the path is dropped. `RenderGlowWidth`
  1.3 has no Filament analogue; the delta formula is
  recorded only.

## 6. Qt 6 consumption (Linux parameters)

- **Settings → Graphics pane** (resizable desktop window,
  keyboard-first Tab / Enter / Esc): a `Glow` toggle bound
  to `RenderGlow` (`Prefs.glowOn` / `ViewerHost.glowOn`
  shape), plus a `Glow strength` slider bound to
  `RenderGlowStrength` 0.325 (Filament 0–1 range; the
  resolver clamps). `RenderGlowIterations` and
  `RenderGlowResolutionPow` are advanced fields on the
  same pane (defaults 2 / 9; the resolver maps them to
  `levels` 4 / `resolution` 512). There is NO
  `MinLuminance` control — the setting is inert and the UI
  must never present it as a working control. There is NO
  width control and NO noise control (no Filament
  analogue).
- **Post-processing gate:** the Filament view applies the
  resolved `BloomOptions` only when post-processing is
  on; glow on implies the post chain is on, glow off
  implies it is off — mirroring the viewer's `sRenderGlow`
  gate inside `generateGlow`. Tone mapping is `LINEAR`
  while the post chain is on.
- **Sync cadence:** the trunk applies the resolved
  options on an applied-options-gated sync at ~1/s
  environment cadence (`WorldRenderer.syncGlow`); the
  Linux shell follows the same cadence — the view does
  not re-apply bloom options every frame.
- **Persistence:** the twelve settings live in the
  per-account XDG config under `~/.config/linkpoint/`
  (the same layout as the camera presets and macro
  settings files); the file format is the claim's, not
  invented here.
- **Status:** the Graphics pane shows the resolved
  Filament values (strength / resolution / levels /
  threshold / ADD) as read-only text next to the toggle,
  so a user can see what the viewer defaults resolve to.

## 7. What is deliberately NOT in this chunk

- No custom extract/blur/combine chain symbols, no
  noise/dither symbol, no width-knob symbol, no
  minLuminance setter that pretends to work (see the
  header's DELIBERATELY NOT DECLARED list).
- No emissive-alpha vertex attribute + PASS_GLOW
  registration — still open after the trunk chunk (the
  trunk still forces glow faces UNLIT with the additive
  `uGlow` term; the separate glow-pass shape is not
  ported). The exact TYPE_EMISSIVE-alpha → image-alpha
  formula is unpinned at cf58687.
- No Filament view code: the `View.setBloomOptions` call
  site, the `LINEAR` tone-mapping constant, and the
  post-processing gate live in the Filament 3D view,
  which does not exist yet on Linux. This chunk is the
  contract + parameters + harness, labelled so.

## 8. Test vectors (harness)

`tools/glow_harness.cpp` (63 checks, all passing vs the
stub): the twelve defaults field-for-field; buffer
resolution 512 at pow 9, 1 at pow 0, clamped 512 at pow
10/30, rejected at pow −1/31; pass count 4 at iterations
2, 0 at 0, 6 at 3, rejected negative; blur delta 1.3/512
at pow 9, 1.3/512 at pow 8 (256-res halved), 1.3/1024 at
pow 10 (1024 clamp), 0.65 at pow 0 (halved), rejected
width 0 / pow −1; extract luminance 0 at minLuminance
9999, smoothstep(0.5, 1.5, 1) = 0.5, 0 at the low edge, 1
above the high edge; extract warmth 0 at 9999, 0 for green
at 0.5 weighted, 0.5 for white at minLuminance 0.5;
extract alpha = image alpha at the defaults, 0.125 for
the lum mix at warmthAmount 0, 0.25 for the warmth mix at
warmthAmount 1; resolver defaults (strength 0.325 /
resolution 512 / levels 4 / threshold true / blend ADD),
disabled keeps the options with enabled 0, strength
clamped to [0, 1], levels clamped to [3, 12], resolution
1 at pow 0, rejected NULL / out-of-domain pow / negative
iterations; session verbs fail honestly (`LP_NOT_LINKED`;
getter echoes the twelve defaults) with `LP_INVALID_ARGUMENT`
on NULL / NaN / negative iterations / pow 31.

## 9. Live leg (not claimed)

The live E-5 leg waits on the base `.so` link + the
Filament 3D view: glow on/off vs a live session on the
local OpenSim; strength / resolution / levels read-back
through the Filament view; the 1.0-threshold selection
on a glowing face (a face with TE glow > 0 blooms, a
face without it does not — the honest-mismatch check);
on-device tuning of the threshold behaviour. No live leg
is claimed by this cycle.

## 10. Pending (labelled, not faked)

- Qt 6 build (no Qt 6 on VM).
- Base `.so` link (no C ABI export yet — the base-side
  work; this section adds +2 counted names, the freeze
  moves 220 → 222 standalone / 230 → 232 standing order,
  PROPOSED-ONLY until the C-ABI claim freezes them).
- Live E-5 leg waits on the `.so` + the Filament 3D view.
- Emissive-alpha vertex attribute + PASS_GLOW
  registration and the TYPE_EMISSIVE-alpha → image-alpha
  formula are still open (trunk remainder, not a Linux
  deviation).
- animesh_harness.cpp still has NO CMake target
  (pre-existing since cycle 2, not fixed here).
