# C514 — SSAO policy/settings/quality (Linux parameters)

Mirror cycle 514. Android PR #386 (merge
`dbda1e280d9b738d1e0c9e4ce3e8c982eea79fa3`, head
`56499656d1e7f413433607f1639a460c62076206`, base
`1b188f0068d1c536332b76c0c0b6f2d30a7efe79`, 14 files
+802/-11, exact via PAT `gh.py` pulls/386 + files).
**Slice: SSAO only.** AA/SSR remainder recorded below.
Contract: `include/linkpoint_linux/SsaoPolicy.h`
(D-C514-1..7), harness `tools/ssao_policy_harness.cpp`.
Credits c116 render-settings ladder/codec (ssao is a
new field beside it, no duplicate ladder), c509
thermal, c510 focus ring. Prior Linux
`ambientOcclusion` mentions are material ORM occlusion
(amblit/E6), not SSAO policy. Camera-bookmark Linux
leg still owed.

## Policy (Android exact)

- `SsaoQuality` OFF/LOW/MEDIUM/HIGH, keys
  `off/low/medium/high`, short labels Off/Low/Med/High,
  default **MEDIUM**. `byKey` case-insensitive,
  unknown/null → MEDIUM (Linux also trims whitespace).
- Preset ladder ssao field: Low OFF, Low-Mid LOW,
  Mid MEDIUM, Mid-High MEDIUM, High/High-Ultra/Ultra
  HIGH. Customising breaks exact preset match;
  nearest-preset penalty `0.4 × |ordinal diff|`.
- Resolve: battery-saver OR thermal-throttling forces
  OFF. Resolution 0.5 (Off/Low/Medium), 1.0 (High);
  radius 0.30/0.30/0.35/0.40; intensity
  0/0.85/1.0/1.15; bilateral threshold
  0.05/0.08/0.05/0.04; Filament `QualityLevel`
  LOW/MEDIUM/HIGH 1:1 (OFF→LOW, written only when
  enabled). SSAO alone never requires post-processing.
- Pref `ssao_quality` (XDG QSettings
  `~/.config/linkpoint/`), saved-preset JSON key
  `"ssao"`; legacy presets without it decode MEDIUM
  and are flagged needs-review here (a legacy Low
  preset silently gains Medium on Android).

## Linux translation

Qt6 Preferences → Graphics → Lighting & Shadows radio
group, keyboard-first (arrows, c510 focus ring, AT-SPI
radio roles, objectNames `settings_ssao_<key>`).
Chips enabled only on the Filament backend with no
power-saver/thermal guard; summaries distinguish
unsupported / battery-saver / thermal / normal
(Android UI ignores thermal — not copied). Phototools
snapshot override is temporary on Linux (Android's
chips persist through the host setter — not copied).
Filament Vulkan `View::AmbientOcclusionOptions` per
world view (multi-window: each view resolves its own
profile, resolution relative to that viewport incl.
HiDPI); disabled options zero stale fields. Power
saver from UPower/power-profiles-daemon, thermal from
c509 hwmon; both default false on desktop. Base
linuxX64/linuxArm64 `.so` C ABI: `lp_c514_ssao_*`.

## AA/SSR remainder (next slices, recorded exact)

AntiAliasingMode `none/fxaa/taa/msaa_4x` default FXAA;
preset AA FXAA×4 then TAA×3; SSR off×4 then on×3;
codec keys `"aa"`/`"ssr"`, prefs
`anti_aliasing_mode`/`ssr_enabled`; resolve
fxaa/taa/msaa with TAA-without-post fallback to MSAA
4x; SSR gated on dynamicSkyIbl, thickness 0.10, bias
0.01, maxDistance 3.0, stride 2.0;
`requiresPostProcessing = TAA || SSR`; syncGlow keeps
post on with neutral Linear tonemapper; TAA feedback
0.04. Note PR body claims throttling disables
SSAO/TAA/MSAA/SSR, but FXAA stays on.

## Pending (honest)

Qt6 wiring, Filament Vulkan AO application, base
`.so` link, live visual/frame-time leg — contract-only
labelled. No Qt6/Filament compile claim.
