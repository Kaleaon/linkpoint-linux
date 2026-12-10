# C419 — WebRTC voice parity contract (Linux parameters)

Mirror cycle 419 (Dec 10, 2026). Target: Android PR62
`facb66d0baece797122de45c96032a6c70a7b6b4` "WebRTC voice
parity: TURN config, 10 Hz spatial poses, auto-rejoin, and
reactive mute" (13 files, +696/−93, in Android main
`5959400e`), read exact via the PAT route. Linux
translation only — C++/Qt 6 desktop parameters, Filament
on Vulkan. Contract in `include/linkpoint_base.h`
(cycle-419 section), pure policy resolvers computed for
real by `tools/linkpoint_base_stub.cpp`, checked by
`tools/voice_parity_harness.cpp` (186 checks).

**Wiring vs contract (D-C419-1):** the Linux `src/` tree
has no voice surface yet (LoginDialog / SessionController /
main only), so this cycle lands the contract, not Qt
wiring. No session, peer-connection, audio-device or
persistence verb is declared; the existing voice-signaling
verbs keep their signatures and must follow this policy.
Qt voice-panel wiring is labelled pending below.

## The contract

1. **TURN config.** First join starts from grid STUN
   defaults (existing `lp_voice_default_stun_count/_server`:
   agni 3 hosts, other non-blank grid 2, blank 0;
   `stun:stun<i>.<grid>.secondlife.io:3478`). A provision
   answer's non-empty `ice_servers` are cached **and**
   applied via `updateIceServers` (setConfiguration)
   **before** the remote answer SDP, so continual
   gathering can allocate relay candidates
   (`lp_voice_ice_provision_resolve`,
   `lp_voice_join_call_order`); later joins start directly
   from the cached TURN list (`lp_voice_ice_initial_plan`).
   `updateIceServers` is a no-op closed/empty. RTC config:
   Unified Plan, `max-bundle`, RTCP mux `require`,
   **gather-continually** (was gather-once); ICE-server
   username/credential set only when non-empty.
2. **ICE retry, once.** An `IceConnectionFailed` retries
   exactly once when the failed attempt started without
   cached servers, the cache is now non-empty, the failing
   session is still current and the once-guard has not
   fired (`lp_voice_ice_retry_resolve`). A second failure
   ends FAILED — no loop.
3. **10 Hz spatial poses.** The sound tick and the SLData
   ticker are both 100 ms. Renderer pose callbacks
   (Filament and GLES alike on Android; the Qt/Filament
   view here) offer eye/centre/avatar each frame, latest
   wins, unchanged `sp/sh/lp/lh` frames are not re-sent
   (`lp_voice_spatial_frame_should_send`). Speaker =
   avatar position, else cached avatar, else region
   position, else no push; no region, no push. Speaker
   heading from body yaw; listener is the camera only
   under Ears-at-Camera with known eye+forward, else the
   speaker pose (`lp_voice_spatial_pose_resolve`).
   `GlobalPos.fromRegionHandle` and
   `Heading.fromYaw/fromForward` are pinned exactly,
   including the 1e-4 camera-forward and 1e-5 heading
   degenerate thresholds and Kotlin `roundToInt` rounding
   (D-C419-2).
4. **Auto-rejoin.** Joining Local sets spatial rejoin
   intent; joining Multiagent or an explicit user leave
   clears it; internal leaves preserve it. Region entry
   preserves a Multiagent call untouched, leaves spatial
   with intent kept, resets availability to Unknown and
   clears parcel voice; stale-generation answers are
   discarded whole. `refreshParcelVoice` stores pending
   while availability is Unknown, applies on WebRtc, and
   leaves-preserving on Unavailable. A parcel is
   voice-disabled when `channel_uri` is empty or
   `voice_server_type` is non-empty and not `webrtc`;
   same `channelUri` while CONNECTED is a no-op, a changed
   channel reconnects, a failed join keeps intent for the
   next crossing. Parcel id 0 joins region-wide (−1,
   D-C419-3). Disconnect clears intent, pending and the
   cached ICE servers. `ParcelProperties` with
   `local_id >= 0` refreshes parcel voice best-effort —
   failures swallowed, cancellation rethrown.
5. **Reactive mute.** `microphoneMuted` is a single
   reactive value starting false; the UI reads it and
   keeps no local copy. User toggles write it and apply
   `setMicrophoneEnabled(!muted)`; listen-only join and a
   denied mic permission set it true first; an inbound
   self moderator-mute sets it true and a moderator
   unmute **never** unmutes locally (D-C419-6).
6. **Live voice processing.** Applying processing settings
   updates every active peer (no audio-device force-unmute).
   Constraints are the `goog*` mandatory pairs, noise
   suppression on iff level > NS_NONE, highpass always
   true. Mic track `ARDAMSa0` on stream `ARDAMS` attaches
   enabled per the stored mute flag; a processing swap
   disposes the old track/source on success and the new
   ones on failure, keeping the old; no sender
   (listen-only) is a no-op.

## Qt 6 consumption (Linux parameters)

- The voice panel (when the Qt world view lands) binds
  its mic toggle directly to the reactive muted value —
  mouse + keyboard operable, no widget-local copy — and
  the toggle sends `!current`.
- The render loop offers the spatial pose each frame;
  the 100 ms ticker owns sending. Ears-at-Camera follows
  the existing audio preference in XDG config.
- No keyboard shortcut is pinned — none is in PR62
  (D-C419-5).

## Deliberately not mirrored

- Any session/peer/audio-device verb or Qt voice-panel
  wiring (D-C419-1) — no such surface exists in `src/`
  yet; labelled pending, not faked.
- Android engine internals beyond policy (track lock,
  active-peer list bookkeeping, AudioManager mode) — the
  Linux engine re-expresses them in its own parameters.
- Movement: untouched by this cycle.

## Verification

`tools/voice_parity_harness.cpp` transcribes PR62 and its
VoiceSessionTest additions (TURN cache/retry, spatial
vectors incl. handle `256000<<32|512000` →
`(25612850,51206425,2200)`, crossing/parcel auto-rejoin,
reactive + moderator mute); see `docs/VERIFICATION.md`
cycle-419 record. No Qt 6 build, no live voice leg on
this VM.

## Pending

Qt 6 build; base `.so` link; Qt voice panel + Filament
pose callback wiring; live leg (TURN relay allocation,
10 Hz spatial frames, crossing rejoin, moderator mute)
against a real region.
