# Voice gate — Linux parameters

Mirror cycle 6, 2026-11-30. Base surface landed in linkpoint-base
main 5569886f (17:04 CST, "Voice gate: default to WebRTC like
official viewer 26.5.1"). This doc is the Linux shell's side of
that gate: how Qt 6 consumes it, what the session UI shows, and
what this chunk deliberately does NOT build.

## The gate rule (base, read-only)

`VoiceAvailability.fromFeatures(features)` in
`core/voice/VoiceTypes.kt`:

- features == null (the region never answered) → **Unknown**
- ANY non-null features map → **WebRtc** — explicit `"webrtc"`,
  empty/absent `VoiceServerType`, legacy `"vivox"`, and the P2P
  voice-server mismatch alike. Official viewer 26.5.1 removed
  Vivox entirely; there is no second voice stack to select.
- `Unavailable` remains only for callers that force voice off,
  and for parcel-level refusals. The features gate itself no
  longer produces it.

Test in base: `theGateDefaultsToWebRtcLikeTheViewer`
(webrtc→WebRtc, vivox→WebRtc, ""→WebRtc, emptyMap→WebRtc,
null→Unknown).

Fixes Joe's Pailistia refusal: the parcel offered a channel but
the region advertised no `VoiceServerType` — the old strict gate
read the absent type as "not WebRTC" and refused at the features
step; the new gate returns WebRtc and the parcel join proceeds.

## Strictness stays per-parcel at join

`VoiceChannelSession.join` is untouched. A parcel whose
`ParcelVoiceInfo` reports a non-WebRTC server type, or no
channel at all, refuses the join there. The gate decides whether
voice is **available**; the join decides whether **this parcel**
may be joined. There is no join symbol in
`include/linkpoint_base.h` — the shell never joins a voice
channel through this contract, and no symbol here may open a
parcel join the base would refuse.

## C ABI contract (`include/linkpoint_base.h`)

- `LpVoiceAvailability`: `LP_VOICE_UNKNOWN` (0), `LP_VOICE_WEBRTC`
  (1), `LP_VOICE_UNAVAILABLE` (2) — mirrors `VoiceTypes.kt`.
- `lp_voice_availability_from_features(features_present,
  voice_server_type)`: `features_present` is 1 when the region
  answered the features fetch (non-null map), 0 when it never
  answered (null). Returns Unknown when 0, WebRtc for any
  non-null map regardless of the type string (NULL, `""`,
  `"webrtc"`, `"vivox"`, `"p2p"`). Never returns Unavailable.

Deliberately NOT declared: no voice-engine / audio symbol (the
gate is a policy rule, not a call), no join symbol, no
"force voice off" symbol (forcing voice off is a caller-side
setting — the shell reads its own preference and maps it to
Unavailable itself, before calling the gate).

STATUS: the base does not yet export these symbols — the header
is a documented target contract the base-side export must
satisfy. The local base-seed clone is STALE (its `VoiceTypes.kt`
still has the old strict gate); this contract is written from
the 5569886f diff, not from the local clone.

## Qt 6 consumption (Linux parameters)

Voice availability is **session UI state**, not a call:

- **Where it surfaces:** the session window's status strip (the
  same strip that carries the 3D render status) shows a voice
  indicator once a session exists: `Voice: WebRTC` when the gate
  returns WebRtc, `Voice: unknown` while the features fetch has
  not answered, `Voice: off` when the user forced voice off.
  The indicator is read-only display — it never opens an audio
  device and never starts a call.
- **When it is read:** once per features fetch, on the session
  worker thread (the same thread that runs `lp_login`), never
  per frame. The result is cached for the session; a region
  change re-fetches features and re-reads the gate.
- **Forced-off preference:** a `voice/enabled` checkbox in
  Preferences → Voice (default ON). When OFF, the shell shows
  `Voice: off` and never calls the gate — Unavailable is the
  shell's own reading of its own setting, not a base answer.
  The preference is per-install, stored in XDG config
  (`~/.config/linkpoint/`, alongside the login/device settings),
  never beside the binary.
- **Keyboard-first:** the Preferences voice checkbox is reachable
  by Tab order; Enter toggles it; Escape closes Preferences
  without applying. The status-strip indicator is display-only
  and takes no focus.
- **Resizable desktop window:** the indicator lives in the
  status strip, which reflows with the window; no fixed-size
  voice panel is added in this chunk.

## Pailistia case — test vector

The Pailistia refusal is the regression vector for the live leg
(once the `.so` links):

1. Log in to a region that advertises no `VoiceServerType`
   (features map present, type absent) and enter a parcel that
   offers a voice channel.
2. Gate must return WebRtc (`from_features(1, "")` / `(1, NULL)`).
3. Parcel join proceeds under the base's per-parcel strictness
   (the parcel's own `ParcelVoiceInfo` governs, not the region's
   missing type).
4. The OLD behaviour — refusal at the features step — must NOT
   recur. A refusal now may only come from the parcel join
   itself (non-WebRTC parcel type / no channel), and must be
   surfaced as a parcel refusal, not a features refusal.

The harness (`tools/voice_gate_harness.cpp`) pins all seven
vectors against the stub (every row returns Unknown there);
the live leg re-checks them against the real `.so`.

## What this chunk does NOT build

- **No voice engine.** No WebRTC stack, no audio device, no
  microphone/speaker selection, no RTP session. The gate is a
  policy rule about availability; the engine is a later chunk.
- **No voice call UI.** No call button, no mute/deafen control,
  no speaking indicator, no voice chat panel. The session UI
  gains one read-only status-strip indicator, nothing more.
- **No parcel-join UI.** Joining a parcel's voice channel is
  base-side (`VoiceChannelSession.join`); the shell surfaces
  the gate result and the join outcome, it does not drive the
  join.
- **No settings migration.** The `voice/enabled` preference is
  new; there is no prior voice setting to migrate.

## Pending (labelled, not faked)

- Qt 6 build (no Qt 6 on this VM — the Preferences voice
  checkbox and the status-strip indicator are specified here,
  not built).
- Base `.so` link (no C ABI export yet) — the live gate leg
  (the seven vectors + the Pailistia case vs the local OpenSim)
  waits on it.
- Voice engine (WebRTC over caps signalling) — a later chunk;
  this gate is its precondition, not its implementation.
