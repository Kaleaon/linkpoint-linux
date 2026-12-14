# C559 — Binaural HRTF mixer (Linux parameters)

Mirror cycle 559. Target: Android PR #542 "Add software
binaural HRTF audio mixer for 3D world sounds", merge
`302396f006aaa00f5f2ca857176b0567dd5ebfbc`, 8 files
+2410/-60 (PAT gh.py pulls/542+files, GH_LIMIT=1000000).
Newest Apple landing since cycle 558 (411e9ce9..3fc96152)
is non-substantive (reachability allowlist + one-line
enum compile fix), so #542 is the deterministic queue
first item. Linux #549 (cycle 557) remains flag-blocked
and owed separately; camera-bookmark still owed.

## Android semantics mirrored

- `computeSourcePose`: SL Z-up, gain/master clamped
  0..1, radius Chebyshev-edge fade (outer 10%) or
  max-distance 96 m fade (outer 25%), attenuation
  1/max(dist,1), silent below 0.002, azimuth
  atan2(right,fwd) near-scaled inside 1 m, elevation
  atan2(up,hypot), degenerate-axis fallbacks.
- Mixer: 44.1 kHz, 16 sources, 256-frame blocks,
  64-sample fractional delay ring, max delay 48.
- Woodworth-Schlosberg ITD (r=0.0875 m, c=343 m/s,
  near-field scale under 0.5 m), Brown-Duda head-shadow
  shelf (alphaMin 0.1, thetaMin 150°), broadband ILD
  (0.72 pan), pinna notch 7200+2600·sinEl Hz clamped
  5500..10500 Q3.5, rear gain 1-0.16·rearFactor,
  per-block ramps, soft limiter (0.85, tanh excess),
  PCM16 clamp, slot reuse > free > steal-quietest,
  stereo-fallback RMS gain/pan, pose ops dispatched
  outside the scene lock.

## Linux translation

Desktop Qt6, mouse+keyboard: `BinauralHrtf.h` is the
DSP/pose contract for the future Qt audio thread
(PipeWire/ALSA stereo sink). No AudioTrack, MediaCodec
.ogg decode, or head-tracker sensor; decode/device
output and optional head-tracking input (identity by
default on desktop) are wiring catch-ups. Route/status
stays with c552/c556 HeadTrackedSpatialAudio. Qt6/base
linux .so pending U-66 — contract-only, labelled.
Base untouched (U-67; shared pose/mixer candidates).

## Defects not copied

NaN gain/pose passing Kotlin `coerceIn` into the mixer;
negative-distance near-field ITD inversion; unbounded
render block frames; steal-quietest evicting looped
ambience (non-loop stolen first); silent sample-rate
retuning; source-text/benchmark-only tests.
