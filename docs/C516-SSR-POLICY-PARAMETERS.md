# C516 — SSR policy/settings/quality (Linux parameters)

Mirror cycle 516. Android PR #386 (merge
`dbda1e280d9b738d1e0c9e4ce3e8c982eea79fa3`, head
`56499656d1e7f413433607f1639a460c62076206`, base
`1b188f0068d1c536332b76c0c0b6f2d30a7efe79`, 14 files
+802/-11; identified independently via PAT `gh.py`
pulls/386 + files and `WorldRenderer.kt` at merge).
**Slice: SSR only — the final PR #386 slice** (SSAO
c514, AA c515). Contract:
`include/linkpoint_linux/SsrPolicy.h` (D-C516-1..7),
harness `tools/ssr_policy_harness.cpp`.
Credits c116 render-settings ladder/codec (ssr is a
new field beside ssao/aa, no duplicate ladder), c509
thermal, c510 focus ring, c514/c515 guard/codec/sync
pattern. No prior Linux SSR policy existed.
Camera-bookmark Linux leg still owed.

## Policy (Android exact)

- Boolean toggle, no enum, no quality tiers.
  Default **off** everywhere: pref `ssr_enabled`
  (XDG QSettings `~/.config/linkpoint/`), snapshot
  field, renderer field, GLES field. Stored choice
  is never overwritten by the resolved value.
- Preset ladder ssr field: Low/Low-Mid/Mid/Mid-High
  off (×4), High/High-Ultra/Ultra on (×3).
  Customising breaks exact preset match;
  nearest-preset penalty **0.6** on mismatch
  (Android exact; SSAO step weight is 0.4, AA
  mismatch 0.5).
- Resolve: effective = stored && dynamicSkyIbl &&
  !throttled, throttled = battery-saver OR thermal
  (one coherent guard). The dynamic-sky IBL gate is
  exact — SSR rays need the IBL fallback. Fixed
  parameters at every tier: thickness 0.10, bias
  0.01, maxDistance 3.0, stride 2.0.
  `requiresPostProcessing` SSR term iff effective
  SSR; combined Android rule is
  `wantTaa || effectiveSsr` (c515 supplies the TAA
  term). Stored-on held by IBL/throttle does not
  force post-processing.
- Glow/post plan (`syncGlow` exact): needsPost =
  (bloom && bloom-post) || grade-active ||
  quality-requires-post. Post on for SSR/TAA alone
  uses neutral Linear tonemapper (materials are
  display-ready; no double tone-map); an active
  cinematic grade keeps its curve
  (LINEAR/NEUTRAL→Linear, ACES, FILMIC).
- Saved-preset JSON key `"ssr"`; legacy presets
  without it decode off and are flagged
  needs-review here (a legacy High+ preset silently
  loses ladder SSR on Android).

## Linux translation

Qt6 Preferences → Graphics → Lighting & Shadows SSR
switch, keyboard-first (Space toggles, c510 focus
ring, AT-SPI switch role, objectName
`settings_ssr_toggle`; phototools
`phototools_ssr_switch`). The switch stays enabled
on the Filament backend under battery/thermal/IBL
guards and checked always shows the stored value —
Android masks checked with the guards and disables
the switch while held, stranding a stored-on
selection; not copied. Summaries distinguish
unsupported / battery-saver / thermal / needs-IBL /
on / off (Android has no thermal summary — added).
Phototools snapshot override is temporary on Linux
(Android's switch persists through the host setter).
Filament Vulkan `View::ScreenSpaceReflectionsOptions`
per world view (multi-window: each view resolves
against its own viewport incl. HiDPI and its own
dynamic-sky IndirectLight fallback); disabled
options zero stale fields. Power saver from
UPower/power-profiles-daemon, thermal from c509
hwmon; both default false on desktop. No GLES
behaviour to mirror — Linux has no GLES renderer; a
non-Filament backend reports unsupported. Base
linuxX64/linuxArm64 `.so` C ABI: `lp_c516_ssr_*`.

## Pending (honest)

Qt6 wiring, Filament Vulkan SSR application, base
`.so` link, live visual/frame-time leg —
contract-only labelled. No Qt6/Filament compile
claim. Camera-bookmark Linux leg still owed.
