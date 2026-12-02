# VOICE-SIGNALING-PARAMETERS.md — Phase 5 voice signaling (U-10) + moderation/processing session half (U-62)

Mirror cycle 69 (Dec 2, 2026). Contract: `include/linkpoint_base.h`
(U-10 voice-signaling section). Harness: `tools/voice_signaling_harness.cpp`
(+ stub extension). Source of truth (read-only): linkpoint-base remote
main `f251ca87` (`core/voice/`: VoiceSignaling, VoiceSession,
VoiceController, VoiceEngine, VoiceTypes, SdpMunger, SlData,
VoiceProcessingSettings, VoiceModeration) as ported to the Android trunk
in sessions 270/271 (local `b17335c`, remote `af0f1b4a`, capture note
`hidden_files/voice-signaling-s270.md` in the Android goal); design
treatment NEW-VERSION-DESIGN.md §6 U-10/U-62.

This doc is the Qt 6 consumption spec for the Linux shell. The U-62
moderation predicates + processing-settings model + trust rank were
already landed by mirror cycle 18 (`docs/U62-VOICE-MODERATION-PARAMETERS.md`,
the moderation menu + Settings voice-processing section); this doc
covers the SIGNALLING + SESSION consumption: voice status in the
session UI, the join/leave/mic/peer controls, the spatial ticker feed,
the region lifecycle, and the engine boundary. Nothing in this doc
re-declares a cycle-18 symbol.

## §1 The model (what the shell consumes)

Voice is HTTPS LLSD POSTs to per-region caps plus one ordered SCTP
data channel — never a WebSocket, never Vivox (removed at Joe's
direction, Nov 25, 2026; the official viewer 26.5.1 removed it too).
The core owns the signaling state machine; the shell owns the UI, the
spatial feed (avatar/camera positions), the per-account settings file,
and — later, U-32 — the platform WebRTC engine. Until U-32 lands,
joins fail cleanly with "No voice engine installed" and the shell
shows "Voice is not available in this build" from
`lp_voice_engine_installed` (0), never offering a join button from it.

Caps the session requests (Caps.WANTED): `ProvisionVoiceAccountRequest`,
`ParcelVoiceInfoRequest`, `VoiceSignalingRequest`,
`SpatialVoiceModerationRequest` (cycle 18), plus `SimulatorFeatures`
(the gate POSTs the list `["SimulatorFeatures"]` to the region seed
URL directly — it is NOT a cap) and `ChatSessionRequest` (group-call
channel + credentials; app work above this layer).

### The mandatory order (VoiceChannelSession.join)

1. Parcel check (`ParcelVoiceInfoRequest`): a parcel whose
   `voice_server_type` is non-empty and not `"webrtc"`, or whose
   `channel_uri` is empty, vetoes the join BEFORE any engine work.
2. Peer connection created (engine; grid STUN defaults — agni 3
   hosts, every other grid 2, null/blank grid → none).
3. `"SLData"` data channel created BEFORE `createOffer()` (or the
   offer has no SCTP m-line and the voice server rejects spatial
   control). Microphone track attached.
4. Munged offer (Opus 48 kHz stereo, `SL_OPUS_FMTP`) set as the
   local description.
5. Provision POST (`ProvisionVoiceAccountRequest`): `voice_server_type`
   `"webrtc"` + jsep `{type:"offer", sdp}`; the answer's
   `viewer_session` + answer SDP + `ice_servers` (the servers
   configure RECONNECTS, not the peer connection that made the
   offer — they arrive too late for it).
6. Answer applied verbatim; session CONNECTED; join frame sent when
   the SLData channel opens.
7. ICE trickle ONLY after the answer: candidates gathered earlier are
   queued, never sent early (premature trickle without a
   `viewer_session` is a known HTTP 400/500 cause); batches every
   150 ms, then the completed sentinel. The two trickle keys
   (`"candidates"` vs `"candidate":{"completed":true}`) NEVER appear
   in the same request — enforced by construction (two C-ABI
   functions).
8. Spatial ticker every 100 ms, skipped when unchanged; positions
   are global centimetres (integers, computed in double — region
   origins reach ~256 000 m, where float's 24-bit mantissa can no
   longer resolve a centimetre), headings unit quaternions scaled
   by 100.
9. Leave sends the SLData leave frame + the logout POST; HTTP 404
   on logout is benign (the server already reaped the session).
   Leave is idempotent.

### The gate (cycle 6, `lp_voice_availability_from_features`)

Any fetched features map selects WebRTC — `"webrtc"`, empty, absent
and legacy `"vivox"` alike; only a region that never answers stays
Unknown (join proceeds, the parcel check decides). The Pailistia
case — parcel offers a channel, region advertises no
`VoiceServerType` — OPENS voice. The gate never returns Unavailable;
Unavailable is only for callers that force voice off.

## §2 Qt 6 consumption (Linux parameters)

- **Voice status in the session UI.** A status-strip indicator (the
  same strip as the cycle-6 voice-gate doc): Unknown (grey, "Voice:
  unknown"), WebRtc (green, "Voice: WebRTC"), the session state
  (IDLE / CONNECTING / CONNECTED / CLOSING / CLOSED / FAILED) and
  the last failure string (`lp_voice_failure`). The failure text is
  shown verbatim; the shell never invents a finer distinction than
  the core reports. The indicator is read-only — no click action
  in this chunk.
- **Join / leave controls.** A Voice section in the session UI
  (NOT a separate Voice tab yet — the tab is U-32 follow-up):
  "Join local voice" (spatial, `lp_voice_join_local(-1, primary=1)`
  for region-wide; the parcel id comes from the parcel check when
  the parcel supplies one), "Join group call" (disabled until a
  `ChatSessionRequest` channel exists — the app work above this
  layer), "Leave" (`lp_voice_leave`). The join button is disabled
  while `lp_voice_engine_installed` is 0, while the state is
  CONNECTING/CONNECTED, and while the parcel veto applies
  (`lp_voice_parcel_join_allowed` on the last fetched parcel info).
  The button label never promises a call the engine cannot make.
- **Microphone + peer controls.** A mic mute toggle
  (`lp_voice_set_microphone_muted`; the controller stores the flag
  even with no session — the shell keeps its own copy for the UI),
  a per-participant speaker control (personal mute via
  `lp_voice_set_peer_muted`, volume slider via
  `lp_voice_set_peer_volume` — the x200 join scale on first join,
  the x220 slider scale on slider changes; the shell passes
  `initial_join=1` only when the participant first joins). The
  participant list itself waits on W12b (`lp_voice_participants_json`
  — cycle 18's open item; NOT faked here with a local list).
- **Moderation verbs.** The four `lp_moderate_*` verbs (cycle 18)
  are called from the Conversations-floater participant menu; the
  menu enablement reads `lp_voice_is_nearby_chat_moderator` fresh
  at every menu open (D-VMM-6), never cached. This chunk adds the
  session half they ride on (the POST is the same
  `SpatialVoiceModerationRequest` cap; the `_all` forms omit
  `agent_id` by construction). The self-mute poll
  (`lp_voice_self_moderator_muted`, cycle 18) drives the
  `NearbyVoiceMutedByModerator` notification + the PTT-cut display;
  the unmute half NEVER re-enables the microphone — the user
  presses push-to-talk again.
- **Processing-settings UI.** The Settings voice-processing section
  (cycle 18's doc: echo / AGC / NS 0–4, viewer APM defaults 1/1/4)
  is wired to `lp_voice_processing_update_settings` (cycle 18);
  this chunk adds the join-time hand-off: the session hands the
  current settings to the engine at join and on every update
  (`VoiceSession.applyVoiceProcessing`, best-effort, default no-op
  until U-32). The per-account file format
  (`# linkpoint-voice-processing-settings v1`) is unchanged.
- **Spatial feed.** The shell offers the latest spatial state at
  render cadence via `lp_voice_update_spatial` (speaker + listener
  global-cm positions + scaled-quaternion headings, converted with
  `lp_sldata_global_pos` / `lp_sldata_heading`): one slot, latest
  wins; the 100 ms ticker does the sending. The listener position
  follows the EarLocation setting (camera/avatar/mixed — the core
  enum exists; the shell setting is D-U10-L1, see §7).
- **Region lifecycle.** The shell calls `lp_voice_on_region_entered`
  (seed URL) on every region entry — entering a region leaves the
  previous region's session and resets the gate — and
  `lp_voice_on_disconnected` in teardown. `lp_voice_set_local_agent_id`
  + `lp_voice_set_grid_key` are called at `connect()` (the grid key
  from prefs — `LoginResult` carries no grid).
- **Keyboard-first, resizable window.** All voice controls are
  reachable by Tab/Enter/Esc; the session UI is a resizable window
  (no fixed geometry). No voice control requires a pointer.
- **XDG config.** `~/.config/linkpoint/` — the per-account
  voice-processing file (cycle 18), the grid key for STUN defaults
  (prefs), the mic-muted flag (shell state). No voice state is
  written beside the binary. No new XDG key is added by this chunk
  beyond the grid-key read (D-U10-L2).

## §3 Control map

| Control | C-ABI call | When enabled |
|---|---|---|
| Voice status indicator | `lp_voice_state`, `lp_voice_failure`, `lp_voice_availability_from_features` (cycle 6) | Always (read-only) |
| Join local voice | `lp_voice_join_local` | Engine installed + state IDLE + parcel allows |
| Join group call | `lp_voice_join_multiagent` | Disabled until a ChatSessionRequest channel exists |
| Leave | `lp_voice_leave` | State CONNECTING/CONNECTED |
| Mic mute toggle | `lp_voice_set_microphone_muted` | Always (flag is shell state) |
| Participant speaker control | `lp_voice_set_peer_muted`, `lp_voice_set_peer_volume` | Participant list present (W12b) |
| Moderation menu items | `lp_moderate_*` (cycle 18) | `lp_voice_is_nearby_chat_moderator` fresh at open |
| Processing settings | `lp_voice_processing_update_settings` (cycle 18) | Always (Settings) |
| Parcel voice row | `lp_voice_refresh_parcel_voice` | Before any join |

## §4 State machine

```
IDLE --join_local/multiagent--> CONNECTING --answer--> CONNECTED
  ^                                |  (leave / ICE failure / provision failure)
  |                                v
  +----------- CLOSING ---------- CLOSED
  FAILED (join veto / provision failure / ICE failure; failure string readable)
Region entry: leave + gate reset to Unknown + parcel cleared.
Disconnect: leave (fire-and-forget) + gate reset + parcel cleared.
```

The controller keeps ONE active session: entering a new region leaves
the previous region's session (the official viewer keeps one session
per neighbouring region and swaps the primary flag on crossings — a
multi-region client layer is a later chunk, not this one).

## §5 Test vectors

### S — signaling (VoiceSignalingTest, trunk; live-leg shapes)

- **S1** Parcel info parses credentials: reply
  `{parcel_local_id:42, region_name:"Test Region",
  voice_credentials:{channel_uri:"sip:channel",
  channel_credentials:"secret", voice_server_type:"webrtc"}}`
  → info (42, "Test Region", "sip:channel", "secret", "webrtc");
  the request is an empty LLSD map. HTTP 404 → null.
- **S2** Provision parses answer + ICE servers: reply
  `{viewer_session:"vs-1", jsep:{type:"answer", sdp:"ANSWER-SDP"},
  ice_servers:[{urls:[stun,turn], username:"u", credential:"p"},
  {urls:"stun:c..."}, {username:"no-urls-here"}]}` → answer
  ("vs-1", "ANSWER-SDP", 2 servers; the no-URLs entry dropped);
  the POST carries `voice_server_type:"webrtc"` + jsep
  `{type:"offer", sdp}`. Missing jsep → null.
- **S3** Trickle XOR: batch form carries `"candidates"` and never
  `"candidate"`; sentinel form carries `"candidate":{"completed":true}`
  and never `"candidates"`; neither form sends nothing and returns
  false. Both carry `viewer_session` + `voice_server_type:"webrtc"`.
- **S4** Logout: `{logout:true, viewer_session, voice_server_type:
  "webrtc"}`; HTTP 404 → success (benign); HTTP 500 → false.
- **S5** SimulatorFeatures: nested reply
  `{SimulatorFeatures:{VoiceServerType:"webrtc"}}` → `"webrtc"`;
  flat reply `{VoiceServerType:"vivox"}` → `"vivox"`; HTTP 404 →
  null (gate stays Unknown).
- **S6** Gate (cycle 6, re-pinned): `"webrtc"`/`"vivox"`/`""`/absent
  map → WebRtc; null map → Unknown; never Unavailable.
- **S7** STUN defaults: `"agni"` → 3 (`stun1/2/3.agni.secondlife.io:3478`),
  `"aditi"` → 2, null/blank → 0.
- **S8** Moderate POST (cycle 18, re-pinned): individual carries
  `{operand:"mute", agent_id}`; `_all` carries `{operand:"mute_all"}`
  with NO `agent_id`; HTTP 500 → unsuccessful.

### O — order (VoiceSessionTest, trunk; REAL-.so checks)

- **O1** `joinLocalConnectsInTheMandatoryOrder`: fake-engine call
  order `createDataChannel:SLData, addMicrophoneTrack, createOffer,
  setLocalDescription, setRemoteDescription` — SLData exists before
  the offer; the mic track too.
- **O2** `candidatesGatheredBeforeTheAnswerTrickleOnlyAfterProvisioning`:
  ICE gathered during `createOffer` (before the answer) is queued,
  never POSTed before provisioning.
- **O3** `gatheringCompletionSendsTheSentinelAlone`: the completed
  sentinel is sent once, after the batch queue drains, alone.
- **O4** `joinFrameFollowsChannelOpenAndPrimarySwapResends`: the join
  frame goes out when the SLData channel opens; a primary swap
  resends it (a frame, not a renegotiation).
- **O5** `leaveSendsLogoutAndIsIdempotent`: leave sends the leave
  frame + the logout POST; a second leave is a no-op.

### F — frames (SlData; stub-checked in the harness)

- **F1** join: primary `{"j":{"p":true}}`, non-primary `{"j":{"p":false}}`.
- **F2** leave `{"l":true}`; ping `{"ping":true}`.
- **F3** mute: `{"m":{"<uuid>":true/false}}` (personal, local-only).
- **F4** gain: `{"ug":{"<uuid>":100}}` for volume 0.5 on join (x200),
  `110` from the slider (x220).
- **F5** spatial: exact shape
  `{"sp":{"x":25601050,"y":25627625,"z":3000},"sh":{"x":0,"y":0,"z":0,"w":100},
  "lp":{...},"lh":{...}}` for `fromLocal(256000.0, 256256.0, (10.5, 20.25, 30))`.
- **F6** conversions: `fromLocal` in double; heading `(q * 100)`
  rounded (Kotlin `roundToInt`, half-to-even).

### L — levels (SlData; stub-checked)

- **L1** `computeLevel(40, VAD)` = 0.38 (0.18 + 40 × 0.005), speaking.
- **L2** `computeLevel(0, no VAD)` = 0, not speaking; `computeLevel(0, VAD)` = 0.18.
- **L3** Clamp: `computeLevel(200, VAD)` = 1.0.
- **L4** `isSpeaking` = VAD, or level ≥ 0.3.

### P — inbound parse (SlData; stub-checked)

- **P1** `{"<peer>":{"j":{"p":true}}}` → PeerJoined(primary).
- **P2** `{"<peer>":{"p":40.0,"V":true}}` → PeerLevel(0.38, speaking).
- **P3** `{"<peer>":{"l":true}}` → PeerLeft.
- **P4** `{"m":{"<peer>":true},"ug":{"<peer>":150}}` →
  ModeratorMute(true) + ModeratorGain(150).
- **P5** Silence `{"<peer>":{"p":0.0,"V":false}}` → PeerLevel(0, not speaking).
- **P6** Garbage / unknown key / non-canonical key → zero events,
  never an error. An `"m"` frame arriving before its join frame is
  held in the pending map and applied on join (the viewer's 1.5 s
  retry); the gain frame has the same race in theory, but the viewer
  retries only `"m"`, so the pending map is mute-only.

### C — controller (VoiceController; REAL-.so checks)

- **C1** Join with no engine installed throws "No voice engine installed".
- **C2** `onRegionEntered` leaves the old session, resets the gate to
  Unknown, clears the parcel voice; a blank seed skips the fetch.
- **C3** `onDisconnected` leaves (fire-and-forget) and resets the gate.
- **C4** Self-mute: a moderator `"m"` frame for the local user on the
  spatial channel cuts the mic + emits `SelfModeratorMuted(muted)`,
  on change only; unmute never re-enables the mic. The multiagent
  case never cuts the mic.
- **C5** `updateVoiceProcessingSettings` hands settings to the engine
  at join and on update (best-effort, no-op until U-32).
- **C6** `refreshParcelVoice` returns null when the cap is absent or
  does not answer; the join's parcel check is skipped in that case.

## §6 Traps (do not copy)

- Vivox is gone: no second stack exists to fall back to; a legacy
  `"vivox"` VoiceServerType selects WebRTC, it does not select Vivox.
- The provision answer's `ice_servers` configure RECONNECTS, not the
  peer connection that made the offer.
- Premature trickle (before the answer, without a `viewer_session`)
  is a known HTTP 400/500 cause — candidates queue, never send early.
- The SLData channel MUST exist before `createOffer()`; the mic track
  too. An offer without the SCTP m-line is rejected for spatial control.
- The gain quirk (x200 join / x220 slider) is the viewer's, preserved
  deliberately — do not "fix" it to one scale.
- `TrustRank` is NOT in the trunk (only base `ViewerSession.trustRankFor`
  references it — no voice-file use); the Linux header carries it from
  cycle 18, the trunk does not. Do not port it as a voice symbol.
- `ParcelView.from` is adapted to `fromFlags` in the trunk — the
  trunk's `ParcelInfo` carries no parcel flags (no `ParcelFlags`
  decode in the trunk at all). The session builds the view from raw
  flags once that decode lands (U-62 follow-up).
- The `"m"` / `"ug"` frames are the LOCAL user's personal mute/gain
  and the server's echo of moderator action; the moderation ACTIONS
  go over the `SpatialVoiceModerationRequest` cap. Two wire paths,
  never conflated (cycle 18 §U-62).
- Failed-map retry has no back-off (trunk honest limit, carried).
- `voice.gridKey` is set by the app from prefs — `LoginResult`
  carries no grid; the shell sets `session.voice.gridKey` itself.

## §7 Decisions, gaps, open items

Decisions (this chunk):

- **D-U10-L1** — The spatial feed offers positions at render cadence;
  the 100 ms ticker + latest-wins slot are the core's. The shell does
  not throttle the offer itself.
- **D-U10-L2** — The grid key for STUN defaults is read from prefs
  (the login grid key); no new XDG key is minted for it.
- **D-U10-L3** — The Voice section lives in the session UI, not a
  separate Voice tab; the tab is U-32 follow-up.
- **D-U10-L4** — The C ABI exposes the trickle invariant by
  construction (two functions, batch vs sentinel) rather than one
  function with a mode flag — the two keys can never share a request.
- **D-U10-L5** — The signaling-level `moderate()` POST is consumed
  through the four `lp_moderate_*` verbs cycle 18 declared; no second
  moderate symbol exists in this contract.

Gaps (carried):

- **G-U10-1** — No engine (U-32): joins fail cleanly until a platform
  engine is installed. No voice UI join button is offered from a 0
  `lp_voice_engine_installed`.
- **G-U10-2** — No live voice leg: no join against local OpenSim (its
  region advertises no VoiceServerType, so the gate stays Unknown and
  the parcel check decides) and no Agni leg (Joe-gated).
- **G-U10-3** — `ParcelFlags` decode still absent in the trunk
  (`ParcelView.fromFlags` follow-up).
- **G-U10-4** — Participants list waits on W12b
  (`lp_voice_participants_json`); the speaker controls are specified,
  not wired to a list.
- **G-U10-5** — EarLocation (camera/avatar/mixed) is a core enum with
  no shell setting yet; the listener position defaults to the avatar
  until the setting lands.
- **G-U10-6** — Listen-from-all-positions (Scenegate accessibility
  default) and spatial falloff + occlusion ride this entry and U-32;
  neither is modelled here.

Open (Joe's call / claim):

- **O-U10-1** — The W12b claim owns the participants JSON shape and
  the `SelfModeratorMuted` event number (cycle 18's open items, unchanged).
- **O-U10-2** — The C-ABI claim owns the freeze: this contract adds
  the signaling + session surface to the header's target contract;
  the base-side export must satisfy it.
- **O-U10-3** — Whether the Voice section becomes a Voice tab when
  U-32 lands, or stays in the session UI.

## §8 Live legs (wait on the .so + a live session + U-32 engine)

- **L1** Gate leg vs local OpenSim: fetch features from the seed;
  the grid advertises no VoiceServerType → gate stays Unknown;
  the parcel check decides (Pailistia vector: parcel offers a
  channel, region advertises no type → join allowed at the parcel
  step, then fails cleanly with "No voice engine installed").
- **L2** Order leg: fake-engine call order
  `createDataChannel:SLData, addMicrophoneTrack, createOffer,
  setLocalDescription, setRemoteDescription` against the real .so.
- **L3** Trickle leg: candidates gathered before the answer are
  queued; batches every 150 ms after the answer; the sentinel
  alone on gathering completion.
- **L4** Leave leg: leave frame + logout POST (404 benign) + idempotent
  second leave, vs the local OpenSim.
