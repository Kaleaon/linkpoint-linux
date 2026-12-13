# C520 — Audio focus coordination (mirror cycle 520)

Target: Android PR #387 "Centralize app audio focus
coordination and voice recovery", merge
`aaf71c4159af414b2926d3260ed380963ca9763c`, head
`e4a6e3d568ec9cf22bc9b48d1e98ef17d247ebc0`, base
`c4e8460f4aa1da2d3ee6bfca51ba1e86a6159d8c`
(12 files, +1189/-66; exact via PAT gh.py
pulls/387+files). Contract:
`include/linkpoint_linux/AudioFocus.h`
(D-C520-1..7), harness `tools/audio_focus_harness.cpp`,
C ABI `lp_c520_audiofocus_*` + labelled stub.
Credits c482 VoiceIncomingCall (mic as PipeWire
stream), c512 notifications, c518 presence —
distinct, no duplicate. Camera-bookmark Linux leg
still owed; noted, not displaced.

## Semantics mirrored

- One coordinator arbitrates voice (exclusive
  transient, speech) over parcel media (gain,
  music): voice pre-empts and ducks parcel streams
  to 0.2, media never requests under voice, music
  + audio media share one grant, normal voice
  release restores media.
- External events: can-duck → ducked, transient →
  paused (grant kept), permanent loss → paused +
  latch + abandon; no stealing focus back. Voice
  transient/can-duck suspends the mic; permanent
  loss releases as external.
- Voice acquire returns held-or-not; reacquire on
  unmute/PTT after loss restores mode + routing
  and re-enables the track; denial stays suspended.
- Parcel player: paused keeps URL, ducked scales
  both volumes ×0.2, stream player's own focus
  handling off, becoming-noisy pause on. Explicit
  Play/reconnect recovers.
- Core mute sync: suspension clears PTT and mutes;
  restore never undoes manual/moderator/listen-only
  mute and never resumes a held PTT.
- Routing: no preferred device → clear explicit
  target to system default; SCO disconnect resets
  the requested flag so refresh can restart it.

## Defects not copied

Non-owner voice abandon killing the owner's focus;
failed voice request leaving media ducked/abandoned;
superseded-grant abandon dropping the newer request;
permanent-loss latch cleared by parcel change, cache
reset, or custom-URL entry; reacquire leaking the
stale request listener; external-loss release
restoring mode/speaker over the external owner;
duplicate suspended notification on reacquire denial;
`reconnectActiveStreams` missing recovery; UI sounds
uncoordinated; legacy fallback route recorded but
never applied; initial GAINED before any grant. The
bundled VoiceController detach/join refactor is not
audio-focus semantics and is not mirrored.

## Linux parameters

No Android focus arbiter exists here. PipeWire/
WirePlumber and PulseAudio mix by role/priority and
may duck, but neither is guaranteed — the shell
applies gain/cork itself and never assumes server
ducking. Voice node `media.role=Communication`,
parcel nodes `media.role=Music` (one shared group);
duck = shell gain ×0.2, pause = cork/suspend parcel
nodes; external loss = another Communication stream,
route removal, or server suspend. ALSA-direct: open
failure is the denied-grant path, no retry loop.
Route targets are PipeWire/Pulse device ids; clearing
the explicit target returns to server default;
Bluetooth HFP/HSP profile switch is the SCO analogue.
XDG config: `audio/duck_volume` (default 0.2,
sanitized finite clamp 0..1), `audio/duck_during_voice`
(default true; false pauses parcel instead of
ducking — a desktop choice, recorded as translation).

## Pending (honest)

Qt6 wiring (QAudioSink/QMediaPlayer gain + cork,
device-change signals), PipeWire/Pulse client code,
base linuxX64/linuxArm64 .so C ABI link, and a live
voice + parcel-music leg are pending. Contract-only,
labelled as such; no Qt or live-audio claim.
