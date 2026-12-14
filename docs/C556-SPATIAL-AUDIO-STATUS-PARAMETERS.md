# C556 — Head-tracked spatial-audio status contract (Linux)

Mirror cycle 556 (Dec 13, 2026). Target: design→app
follow-up D627 (linkpoint-design `dccbfb197`, local
`0160920`, tree `942301fa`; DESIGN_LANGUAGE Appendix
C.8), improving over Android PR #568 (merge `44ab1157`),
already mirrored on Linux at c552 (`b6ab2bea` line,
`docs/C552-HEAD-TRACKED-SPATIAL-AUDIO-PARAMETERS.md`).
Delta only — no duplication of c552.

## Already covered by c552 (verified, untouched)

Six-gate derived active (OS ∧ preference ∧ available ∧
system-enabled ∧ head tracker ∧ multichannel), summary
precedence unsupported → off-earbuds-ready → off →
active → system-off → waiting, 5.1 VBAP ring, dispatch
order, stereo fallback, engine bounds, non-finite
rejection, XDG preference key `head_tracked_spatial_audio`
default on.

## Delta landed (D-C556-1..4, `HeadTrackedSpatialAudio.h`)

1. **One derived status** — `spatialAudioStatus()` returns
   active + summary + route chip together, preference read
   from the status itself, so the three can never disagree
   (c552's separate `prefEnabled` argument could diverge
   from the struct field).
2. **Route chip** beside the switch in the Qt6 owner
   window Settings row: `5.1 SPATIALIZER` when active,
   `STEREO FALLBACK` otherwise (`kRouteChipTag`).
3. **Object-only scope copy** — every one of the six
   summaries now ends "Object sounds only — voice is not
   rerouted"; Android-specific copy ("Requires Android
   13+", "Android system settings") translated to Linux
   parameters (PipeWire / system sound settings). Voice
   (WebRTC) stays a separate path, `kVoiceRerouted=false`.
4. **Polite atomic live region equivalent** —
   `StatusAnnouncer`: AT-SPI status region pre-existing in
   the accessibility tree, polite, atomic (whole summary),
   never assertive; first observation is a silent baseline,
   later summary/chip changes announce once, duplicates
   suppressed.
5. **Crossfade, not restart, on hot-swap** — route change
   (earbuds connect/disconnect, preference/system toggle)
   blends gains over one 20 ms mix block (960 frames,
   `kCrossfadeFrames`); voices keep playing, positions and
   attenuation preserved, no Play re-dispatch. Stereo
   fallback is expressed in the 5.1 frame (FL/FR) so
   crossfade endpoints match; non-finite gains/t rejected
   to the from-side/silence per c552 defect rules.

Defects not copied (from D627/C.8 + c552): API-32/33 gate
split, elevation computed-but-unrendered (labelled, not
faked), NaN propagation, hardcoded-English-only surface
(strings are catalogue-ready constants; XDG/Qt wiring
pending).

## Linux parameters / pending

Qt6 desktop, XDG config preference, PipeWire (ALSA
fallback) multichannel stream, head-tracker presence from
PipeWire/Bluetooth metadata. Qt6/PipeWire/base linux .so
live wiring pending U-66 — contract/policy level only,
labelled honestly; no live claim. Camera-bookmark still
owed separately, untouched.
