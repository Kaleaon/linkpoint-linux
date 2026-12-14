# C552 — Head-tracked spatial audio parameters (Linux)

Mirror cycle 552 (Dec 13, 2026). Target: Android PR #568
"feat(audio): add Android 13+ head-tracked spatial audio
with 5.1 Spatializer", merge
`44ab1157ccdcfde518fc181e091afabf418ef0a9`, head
`b5963b71b41680d2b1db6b231f58b4a6c9f4bbeb`, base
`eb0323c8350ce47d28f81ee1a1c402abbb4e5f06`, 14 files
+1965/-61, read exact via PAT `gh.py` pulls/568+files
(GH_LIMIT=10000000, uppercase).

Identification: Android `eb0323c8..1f95026f` — head #574
is Planet/Login themed-widget + HoldPad a11y guardrail
compliance whose substantive core is already mirrored
(c511 PressHoldJoystick / ThemedHoldActionButton), #570
is live-test-split tooling; both fall through. #568 is
the newest substantive feature. No prior Linux
spatial-audio contract (voice c419/c482/c526/c537
credited, distinct). Camera-bookmark still owed
separately, not substituted.

## Contract (`include/linkpoint_linux/HeadTrackedSpatialAudio.h`)

Core state: `ChannelSpatialState` (world position,
listener-relative right/forward/up in the right-handed
SL Z-up basis fwd / fwd×up / right×fwd, distance,
attenuation clamped 0..1 incl. master, before panning).
Backend `setChannelSpatial` defaults no-op so stereo
backends are unchanged; dispatch outside the scene lock,
existing Volume→Spatial→SourcePose, new
Play→Spatial→SourcePose.

Status six-gate: supportedByOs ∧ userPreference ∧
isAvailable ∧ isEnabled ∧ headTracker ∧
canSpatializeMultichannel = isActive; inactive means
seamless stereo constant-power fallback. Setting default
on, pref key `head_tracked_spatial_audio`, switch tag
`sound_head_tracked_spatial_switch`, title "Head-Tracked
Spatial Audio", summary precedence unsupported >
off+tracker-ready > off > active > system-disabled >
waiting (exact Android strings in the header).

5.1 engine bounds: 48 kHz, channels [FL,FR,FC,LFE,BL,BR],
8 voices, 960-frame (20 ms) mix blocks, idle shutdown
25 blocks (~500 ms), PCM cache 16 sounds / 16 MiB,
decoded cap 35 s, codec timeout 10 ms. VBAP ring
FL −30° / FC 0° / FR +30° / BR +120° / BL −120°,
θ = atan2(right, forward), adjacent-pair constant-power
cos/sin, omni 1/√5 at centre, near blend to omni below
1 m, LFE always 0.

## Linux parameters (translation, not copy)

Qt6 desktop: PipeWire (ALSA fallback) multichannel
stream owned by the process audio worker; head-tracker
presence from PipeWire/Bluetooth metadata, never
assumed; owner window carries the switch + summary,
keyboard/menu reachable, AT-SPI announced once on
isActive flips; preference in XDG config under the same
key; no XDG data/cache writes for status. Qt6/PipeWire/
base linux .so wiring pending U-66 — contract only.

## Defects not copied

API-32 construction vs API-33 activation mismatch;
elevation computed but unrendered by the azimuth ring
(labelled, not faked); near-omni keyed on horizontal
distance (Linux: 3D distance); LFE hard-zero flagged,
no invented crossover; NaN propagation (Linux rejects
non-finite to silence); caller-passed distance never
reconciled with |to| (Linux derives it); summary
precedence masking system-disabled behind pref-off
(both flags exposed); unstated cache/voice-steal policy
(Linux pins LRU + quietest-voice steal).
