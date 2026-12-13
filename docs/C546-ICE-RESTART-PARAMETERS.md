# C546 — WebRTC ICE-restart renegotiation + grid-aware voice reconnect (Linux)

Mirror cycle 546, Android PR #371 "Fix WebRTC voice ICE restart
renegotiation and grid-aware reconnect" (merge 28352ca3, head
5d5a773b, base bfc2a50d, 1 commit, 10 files +745/-69; shipped
v2.0.0.414). macOS e617dd9b (c545) behaviour reference only.
Contract: `include/linkpoint_linux/IceRestart.h`, harness
`tools/ice_restart_harness.cpp`, C546 ABI in
`include/linkpoint_base.h` + labelled stub. Credits c526
VoiceMirrorLifecycle, c537 VoiceDetachSession, c507
DisconnectOrdering, c424 network handover, c482 incoming-call.

## Decisions

- D-C546-1 Constants exact: trickle flush 150 ms, ICE
  disconnect grace 5000 ms, gathering timeout 15000 ms,
  `voice_server_type` "webrtc", cap `VoiceSignalingRequest`,
  exact failure strings. Preserved-intent window 10 min is a
  Linux hardening bound.
- D-C546-2 Grid transition on trim+lowercase keys: initial
  adopt, same-grid preserve, cross-grid reset (clears intent),
  blank target rejected with previous key retained.
- D-C546-3 Intent: EventQueue GONE_404 exhaustion and same-grid
  reconnect preserve rejoin intent, channel label and
  multiagent call; explicit logout, manual leave and cross-grid
  switch clear them; pending outgoing always cleared.
  Preserved intent usable only same-grid inside the window.
- D-C546-4 Scheduler: CONNECTED + session-owner gated,
  serialized by epoch, requests in flight coalesce into exactly
  one follow-up run only if ICE is still down.
- D-C546-5 Restart sequence (14 steps): cancel trickle, clear
  stale candidates, restartIce best-effort, createOffer
  iceRestart, Opus munge, gathering incomplete, setLocal,
  reoffer, validate answer, same-peer/still-connected check,
  setRemote, restart trickle, arm grace, announce.
- D-C546-6 Offer constraints OfferToReceiveAudio=true,
  OfferToReceiveVideo=false, IceRestart only when requested;
  onRenegotiationNeeded makes no offer. Reoffer fields
  {viewer_session, voice_server_type, jsep{type:"offer",sdp}}
  validated; answer type and non-blank sdp validated; missing
  session/cap escalate with exact strings, not-connected and
  remote-description-not-set are quiet no-ops.
- D-C546-7 Trickle bounded: non-positive timeout falls back to
  15000 ms, gathering timeout sends no completion sentinel.
  Failure escalates to re-provision preserving mic mute, PTT,
  listen-only and per-peer volumes; cancellation propagates.
- D-C546-8 Linux shell: QNetworkInformation reachability +
  logind/UPower resume triggers (no mobile handover), one
  session owned by the main window, Voice menu "Reconnect
  Voice" present-but-disabled in flight, status-bar text, one
  AT-SPI announcement per episode from the owner window.

## Defects not copied (8)

Duplicate restart queued during an attempt; grace timer armed
before the reoffer so it can fail its own renegotiation;
gathering timeout <= 0 unbounding trickle; false completion
sentinel on timeout; pending candidates cleared after
createOffer; answer jsep type / session / cap unvalidated;
blank grid key wiping intent (raw untrimmed key stored);
unbounded preserved intent with no grid/window check.

## Pending

Qt6 wiring (QNetworkInformation, menu/status, AT-SPI), base
linuxX64/linuxArm64 .so and live voice proof are U-66 pending;
this is a labelled contract only. Scheduler/grid policy is a
base candidate (U-67 note only, base untouched).
