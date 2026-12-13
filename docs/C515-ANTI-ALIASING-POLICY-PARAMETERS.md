# C515 — Anti-aliasing policy/settings/quality (Linux parameters)

Mirror cycle 515. Android PR #386 (merge
`dbda1e280d9b738d1e0c9e4ce3e8c982eea79fa3`, head
`56499656d1e7f413433607f1639a460c62076206`, base
`1b188f0068d1c536332b76c0c0b6f2d30a7efe79`, 14 files
+802/-11; AA remainder recorded exact in c514).
**Slice: AA only.** SSR remainder recorded below.
Contract: `include/linkpoint_linux/AntiAliasingPolicy.h`
(D-C515-1..7), harness
`tools/anti_aliasing_policy_harness.cpp`.
Credits c116 render-settings ladder/codec (aa is a
new field beside ssao, no duplicate ladder), c509
thermal, c510 focus ring, c514 SSAO pattern. No prior
Linux AA policy existed. Camera-bookmark Linux leg
still owed.

## Policy (Android exact)

- `AntiAliasingMode` NONE/FXAA/TAA/MSAA_4X, keys
  `none/fxaa/taa/msaa_4x`, labels None/FXAA/TAA/
  MSAA 4x, default **FXAA**. `byKey`
  case-insensitive, unknown/null → FXAA (Linux also
  trims whitespace).
- Preset ladder aa field: Low/Low-Mid/Mid/Mid-High
  FXAA (×4), High/High-Ultra/Ultra TAA (×3).
  Customising breaks exact preset match;
  nearest-preset penalty `0.4 × |ordinal diff|`.
- Resolve: battery-saver OR thermal-throttling is
  one coherent guard (identical treatment in
  resolve, chips and summary). Throttled: **TAA
  off** (effective none, no FXAA substitution),
  **MSAA 4x → 1 sample**, **FXAA stays on**, none
  stays none. Unthrottled TAA: feedback 0.04,
  `requiresPostProcessing` true; MSAA_4X: 4 samples.
- **No dead fallback:** Android's TAA-without-post
  → MSAA 4x fallback is unreachable (TAA forces
  post on) and is not copied; `fallbackApplied` is
  structurally false.
- Pref `anti_aliasing_mode` (XDG QSettings
  `~/.config/linkpoint/`), saved-preset JSON key
  `"aa"`; legacy presets without it decode FXAA
  and are flagged needs-review here (a legacy
  High+ preset silently loses ladder TAA on
  Android).

## Linux translation

Qt6 Preferences → Graphics → Anti-Aliasing radio
group, keyboard-first (arrows, c510 focus ring,
AT-SPI radio roles, objectNames `settings_aa_<key>`).
Chips stay enabled under throttling on the Filament
backend — FXAA remains effective and the stored
TAA/MSAA choice must stay editable; summaries
distinguish unsupported / battery-saver / thermal /
normal and state TAA/MSAA are held while FXAA
stays. Phototools snapshot override is temporary on
Linux. Filament Vulkan per world view (multi-window:
each view resolves its own profile; MSAA samples are
per-view render-target state, FXAA/TAA are View post
options, TAA history per-view, reset on
resize/teleport); off techniques zero stale fields.
Power saver from UPower/power-profiles-daemon,
thermal from c509 hwmon; both default false on
desktop. Base linuxX64/linuxArm64 `.so` C ABI:
`lp_c515_aa_*`.

## SSR remainder (next slice, recorded exact)

SSR off×4 then on×3; codec key `"ssr"`, pref
`ssr_enabled`; gated on dynamicSkyIbl, thickness
0.10, bias 0.01, maxDistance 3.0, stride 2.0;
`requiresPostProcessing` gains `|| SSR`; syncGlow
keeps post on with neutral Linear tonemapper.

## Pending (honest)

Qt6 wiring, Filament Vulkan FXAA/TAA/MSAA
application, base `.so` link, live visual/frame-time
leg — contract-only labelled. No Qt6/Filament
compile claim.
