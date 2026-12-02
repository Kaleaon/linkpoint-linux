# U32-VOICE-ENGINE-PARAMETERS.md — U-32 voice media engine (design §6 / §14)

Mirror cycle 70. Trunk reference: Linkpoint-Android remote main
`aee881cb` (sessions 272/273, COMPLETE ~10:45 CST Dec 2, 2026;
local `c01934f`, tree `a2f0e987`); capture note
`~/workspace/goals/linkpoint-viewer-new-version-continual-development/hidden_files/voice-apm-config-s272.md`;
design §6 U-32 entry (session-272 local edit, NEW-VERSION-DESIGN.md
:3835–3961). Base surface: the base has NO APM plan / no engine
half and NO exported C ABI yet — no `@CName` exports, no generated
header, no `.so` — so this doc + the header section are a documented
target contract the base-side export must satisfy. The header is
pinned field-for-field against the trunk's `VoiceApmConfig.kt` +
`VoiceApmConfigTest.kt` (8/8) + `VoiceEngine.kt` boundary KDoc, read
from the local Android tree at `c01934f` (read-only reference).

## §1 The model (what the shell consumes)

- **The plan.** `LpVoiceApmConfig` is the pure settings-to-native-
  APM-Config mapping: what an engine feeds its libwebrtc
  `webrtc::AudioProcessing::Config`, derived purely from the U-62
  `LpVoiceProcessingSettings` (cycle 18) by the viewer mapping —
  the official viewer's `LLWebRTCImpl::setAudioConfig`
  (`indra/llwebrtc/llwebrtc.cpp:579-612` @ `cf586871`, re-captured @
  `a0d172be4421666b61356b1694b04ea036d59f91`, Dec 1, 2026). The
  resolver is `lp_voice_apm_from_settings` (pure — the stub
  computes it); `lp_voice_apm_defaults` is the viewer initial
  Config (echo on, AGC on, NS VeryHigh).
- **The mapping, verbatim.** Echo → `echo_canceller.enabled`,
  `mobile_mode` always false; AGC → `gain_controller2.enabled`,
  `gain_controller1` always false, `adaptive_digital` always true;
  NS NONE/1..4 → disabled / kLow / kModerate / kHigh / kVeryHigh;
  `high_pass_filter` + `transient_suppression` always true;
  pipeline always multi-channel render + capture; ProcessingConfig
  always 48,000 Hz, 2 channels. No DSP here, no `org.webrtc` type.
- **Which call applies the plan.** `lp_voice_processing_apply`
  (cycle 18) is the call: the core hands the U-62 settings to the
  engine, and the engine applies the resolved plan when the peer
  connection is created and again whenever the settings change.
  There is NO second apply symbol. Until an engine is installed
  the call fails `LP_NOT_LINKED`.
- **Factory / ADM / APM construction.** The engine constructs its
  peer-connection factory once, selects its audio device module
  (ADM) at factory construction, and installs its audio-processing
  factory feeding the native Config from this plan. No factory
  symbol, no ADM symbol, no APM-construction symbol is declared:
  the factory, the ADM and the APM factory are engine-internal.
  The Linux engine selects its ADM the same way (its own audio
  backend at factory construction); the ADM is never a core call.
- **Install point.** The app installs the engine on
  `ViewerSession.voice.engine` at startup, after the native
  library loads (Android: `System.loadLibrary
  ("jingle_peerconnection_so")` probe; Linux: the platform engine
  library probe at the same point). Absent → no engine:
  `lp_voice_engine_installed` (cycle 69) writes 0 with `LP_OK`
  and joins fail cleanly with "No voice engine installed".
- **Bundling.** The engine MUST set max-bundle-equivalent bundling
  explicitly at peer-connection creation, with Unified Plan SDP
  and RTCP mux required; it must NEVER rely on a platform
  default. Stated in platform-neutral terms on purpose:
  `lp_voice_engine_requires_max_bundle` pins it (always 1). The
  bundle-policy trap is JAVA-SDK-specific (`RTCConfiguration`
  defaults are already `rtcpMuxPolicy=REQUIRE` and
  `sdpSemantics=UNIFIED_PLAN`, but `bundlePolicy` defaults to
  `BALANCED` — the trunk sets `BundlePolicy.MAXBUNDLE`
  explicitly; the viewer relies on the native defaults and sets
  neither) and does NOT transfer to Linux: no Java default is
  claimed for the Linux engine, only the obligation itself.
- **Hardware processing off.** The viewer disables built-in
  (hardware) NS/AGC/AEC entirely (`workerDisableBuiltInAudio-
  Processing`) and runs software APM only, with a custom capture
  post-processor (gain ramping, mic energy;
  `MIC_CAPTURE_STOP_DELAY_MS=40`, pinned as
  `LP_VOICE_MIC_CAPTURE_STOP_DELAY_MS`). `lp_voice_apm_hardware_
  processing_off` pins it (always 1). The post-processor is
  engine-side; no symbol is declared for it.
- **No `AudioProcessingConfig` class.** The Java SDK has NO
  `AudioProcessingConfig` class (verified absent from WebRTC main,
  session 272 — do not spec it). The authoritative config is the
  native `webrtc::AudioProcessing::Config`; each engine applies
  this plan through its own factory.
- **Per-participant volume.** Rides `lp_voice_set_peer_volume`
  (cycle 69, the x220 slider) on the viewer-model topology (one
  peer connection / audio track per participant); if several
  participants arrive in one mixed track they cannot be separated
  locally and per-participant gain stays server-side (the mixer's
  `"ug"` gain maps, U-10). Spatial falloff rides the engine's
  per-track volume on that topology, with the SLData position
  ticker (100 ms) and the `"ug"` maps as the fallback; occlusion
  stays U-10/U-32 future work (no engine-side occlusion API
  exists). No volume symbol is added here.
- **What is NOT in this chunk.** The engine itself
  (AndroidVoiceEngine adapter NOT written yet — no WebRTC AAR on
  disk; the Linux engine is likewise not written); any voice UI
  (no Voice tab / PTT button yet); the lip-sync half (U-71).

## §2 Qt 6 consumption (Linux parameters)

- **Where the resolver feeds the engine.** The shell resolves the
  plan with `lp_voice_apm_from_settings` from the current
  `LpVoiceProcessingSettings` (cycle 18's per-account file) at
  engine-install time and on every settings update, and hands the
  settings to the engine with `lp_voice_processing_apply`
  (cycle 18). The engine — not the shell — turns the resolved
  plan into the native `AudioProcessing::Config` at peer-
  connection creation. The shell never constructs native APM
  values itself and never caches a resolved plan past the next
  settings change.
- **Settings persistence via XDG config.** The U-62 per-account
  file (`# linkpoint-voice-processing-settings v1`, cycle 18)
  under `~/.config/linkpoint/` is the ONLY persisted voice-
  processing state; no new XDG key is added by this chunk. The
  resolved plan itself is never written to disk — it is derived
  on every load, so a file edit and a restart always agree.
- **Engine presence in the UI.** The Voice section (cycle 69's
  doc) reads `lp_voice_engine_installed` at startup and on every
  region entry: 0 → the join button stays disabled and the status
  strip reads "Voice: no engine installed" (the shell shows the
  cycle-69 failure string verbatim, never a finer distinction).
  The button label never promises a call the engine cannot make.
- **No voice UI yet.** No Voice tab, no PTT button, no mic-level
  meter in this chunk. The Settings voice-processing section
  (cycle 18: echo / AGC / NS 0–4, viewer APM defaults 1/1/4) is
  the only voice UI this chunk touches, and it is wired exactly
  as cycle 18 specified — the resolver changes what the engine
  receives, not what the user sees.
- **Keyboard-first, resizable window.** The Settings section is
  reachable by Tab/Enter/Esc; the session UI is a resizable
  window (no fixed geometry). No voice control requires a
  pointer.
- **Linux audio note.** The Linux engine selects its ADM at
  factory construction (its own audio backend); the shell does
  not pick an audio device, does not set an audio-manager mode,
  and does not declare an ADM symbol. Which backend the engine
  uses is the engine chunk's decision (D-U32-L1).

## §3 Control map

| Control | C-ABI call | When enabled |
|---|---|---|
| Settings: echo cancellation checkbox | `lp_voice_processing_update_settings` (cycle 18) | Always (settings are shell state) |
| Settings: AGC checkbox | `lp_voice_processing_update_settings` (cycle 18) | Always |
| Settings: NS level 0–4 selector | `lp_voice_processing_update_settings` (cycle 18) | Always |
| Join local voice | `lp_voice_join_local` (cycle 69) | Engine installed AND gate WebRtc AND parcel veto passes |
| Status strip: "Voice: no engine installed" | `lp_voice_engine_installed` (cycle 69) | Engine absent (0) |
| (No new control) | `lp_voice_apm_from_settings` / `lp_voice_apm_defaults` | Pure resolver — called by the shell at install/update, never by a widget |

## §4 State machine

```
(no engine) --install at startup, native lib loads--> (engine installed)
     |                                                        |
     | lp_voice_engine_installed == 0                        | lp_voice_engine_installed == 1
     v                                                        v
 join disabled, "No voice engine installed"        join enabled per cycle-69 rules
     |                                                        |
     +-- settings change: resolve plan (pure, no-op)         +-- settings change: resolve plan
          + lp_voice_processing_apply -> LP_NOT_LINKED            + lp_voice_processing_apply
                                                                    -> engine applies plan
```

The resolver is stateless: the same settings always resolve to
the same plan. The engine applies the plan at peer-connection
creation and again on every settings change; the shell never
re-applies a plan itself.

## §5 Test vectors

Transcribed from the trunk's `VoiceApmConfigTest` (8/8, session
272); the harness checks all of them against the stub, which
computes the pure resolver for real.

- **T1 defaultsMapToViewerInitialConfig** — settings (1,1,4):
  echo on, AGC2 on, NS enabled, level VERY_HIGH; invariants
  (mobile false, AGC1 false, adaptive true, HP true, transient
  true, multi render+capture, 48000 Hz, 2 channels).
- **T2 echoOffDisablesEchoCancellerOnly** — (0,1,4): echo off
  only; AGC2 on, NS enabled, VERY_HIGH.
- **T3 agcOffDisablesGainController2Only** — (1,0,4): AGC2 off
  only; echo on, NS enabled; AGC1 stays off even when AGC2 is
  off.
- **T4 noiseNoneDisablesSuppressionWithNoLevel** — (1,1,0): NS
  disabled, level NONE; echo on, AGC2 on.
- **T5 noiseLevelsMapToNativeLevels** — 1→LOW, 2→MODERATE,
  3→HIGH, 4→VERY_HIGH; enabled at every level.
- **T6 allOffStillKeepsViewerInvariants** — (0,0,0): echo off,
  AGC2 off, NS disabled, level NONE; all nine invariants hold.
- **T7 outOfRangeLevelCoercesInsteadOfCrashing** — 99 → enabled,
  VERY_HIGH; −3 → disabled, NONE.
- **T8 fileRoundTripPreservesThePlan** — (0,1,3) serialize →
  parse → plan: echo off, AGC2 on, NS enabled, HIGH.
- **C1–C4 constants** — 48000 Hz, 2 channels, mic stop delay
  40 ms, APM NS levels identical to the U-62 NS levels.
- **D1–D7 `lp_voice_apm_defaults`** — the viewer initial Config:
  echo on, AGC2 on, NS enabled, VERY_HIGH, 48000 Hz, 2 channels.
- **V1–V3 NULL validation** — NULL settings / NULL out /
  defaults NULL out → `LP_INVALID_ARGUMENT`.
- **B1–B5 boundary pins** — requires_max_bundle == 1;
  hardware_processing_off == 1; `lp_voice_engine_installed`
  `LP_OK` + 0 (no engine); `lp_voice_processing_apply`
  `LP_NOT_LINKED`; `lp_voice_join_local` `LP_NOT_LINKED`
  ("No voice engine installed").

## §6 Traps (do not copy)

- AGC1 is ALWAYS false even when AGC2 is off — the viewer never
  enables it. `adaptive_digital` is ALWAYS true (the trunk sets
  it unconditionally, not only when AGC2 is on).
- NS NONE disables the component and carries NO level (null in
  the trunk, `LP_APM_NS_NONE` here) — never map NONE to kLow.
- The out-of-range coerce is defensive only — the U-62 parse
  already clamps on parse and the constructor default is in
  range; a hand-built struct is the only way an out-of-range
  level arrives.
- The 48 kHz / 2-channel ProcessingConfig is a constant, never
  a knob; the pipeline is always multi-channel render + capture.
- The Java `bundlePolicy=BALANCED` default is Java-SDK-specific
  and is NOT a Linux fact — only the max-bundle obligation
  transfers, in platform-neutral terms.
- The Java SDK has NO `AudioProcessingConfig` class — do not
  spec it, and do not import the similarly named class from the
  third-party `dev.onvoid.webrtc` wrapper.
- Whether a null audio-processing factory yields a default
  builtin APM is UNVERIFIED (session 272 flag) — do not assume
  it; the Linux engine installs its factory explicitly.
- The SunShadowOptions FloatArray `equals()` KDoc note in the
  trunk commit is trunk-only, NOT a mirror item.
- The viewer initial Config's NS kVeryHigh is the VIEWER default
  (settings.xml) — the trunk's `VoiceProcessingSettings.DEFAULT`
  is the same 1/1/4; do not "correct" it to kModerate (the
  native `NoiseSuppression` default).

## §7 Decisions, gaps, open items

- **D-U32-L1** — The Linux engine's audio backend (which ADM the
  engine selects at factory construction) is the engine chunk's
  decision, not this chunk's; this chunk declares no ADM symbol.
- **K-U32-1** — The plan is the shared contract: every
  platform's engine applies the same viewer-faithful values,
  resolved from the same U-62 settings.
- **K-U32-2** — `lp_voice_processing_apply` (cycle 18) is the
  ONLY call that applies the plan; there is no second apply
  symbol and no engine-side apply symbol in this header.
- **K-U32-3** — The resolver is pure and stateless; the harness
  checks it against the stub, which computes it for real. The
  engine half (factory/ADM/APM construction, adapter) is a
  later chunk and is NOT faked here.
- **G-U32-1** — No WebRTC native library on this VM and no
  engine installed anywhere: the adapter chunk needs a Linux
  libwebrtc binary (build or vendor) — disk-gated at 51 GB vs
  the 55 GB floor, Joe's call if it needs a download.
- **G-U32-2** — The base has NO APM plan / no engine half and
  NO exported C ABI yet; the header remains a documented target
  contract the base-side export must satisfy.
- **O-U32-1** — Whether a null audio-processing factory yields
  a default builtin APM is UNVERIFIED (session 272 flag); the
  Linux engine installs its factory explicitly, so it does not
  block this chunk.
- **O-U32-2** — The WebRTC sources the session-272 spec-capture
  read were at main tip-of-tree, unpinned — re-pin to a commit
  position before freezing the adapter.

## §8 Live legs (wait on the .so + a live session + the U-32 engine)

- **L1** — Resolver live: the resolved plan from the live
  session's settings matches the trunk vectors (T1–T8) through
  the real `.so`.
- **L2** — Engine install: the Linux engine installs at startup
  after the native lib loads; `lp_voice_engine_installed`
  writes 1; a missing lib keeps it 0 and joins fail cleanly.
- **L3** — Apply live: a settings change mid-session re-applies
  the plan (peer-connection creation + update path); the engine
  reports the applied values.
- **L4** — Live join with mic loopback: join against a region
  that answers `VoiceServerType` (Joe's region does not — the
  gate stays Unknown there, so this leg is Joe-gated to a
  region that answers), mic loopback audible, per-participant
  `setVolume` falloff observed on a second participant.
- **L5** — Bundling live: the offer SDP carries max-bundle-
  equivalent bundling, Unified Plan, RTCP mux required (read
  from the offer before provisioning).

## §9 Cycle-73 adapter addendum (mirror cycle 73)

Mirror target: the Studio landing on Kaleaon/Linkpoint-Android
remote main cb2c91d2 (committed 2026-12-02T18:14:01Z, tree
89e769aa) — `AndroidWebRtcVoiceEngine.kt` (316 lines), the first
real engine behind the `VoiceEngine.kt` boundary. The adapter
contract is in `include/linkpoint_base.h` (the cycle-73 section)
and pinned by `tools/cycle73_harness.cpp` (A1–A3, 8 checks).
No engine/audio symbol is declared: there is no libwebrtc
binary on disk (disk-gated, Joe's call if it needs a download).

- **A1 Factory, once.** `PeerConnectionFactory.initialize`
  runs once (internal tracer OFF); the factory is built once
  with its audio device module (ADM) and reused for every peer
  connection; `release()` disposes factory + ADM and is safe to
  call again. No factory / ADM symbol: construction is
  engine-internal (cycle-70 point 2). The Linux engine
  constructs its factory + ADM the same way (its own audio
  backend at factory construction).
- **A2 ADM hardware flags — DIVERGENCE, recorded not resolved.**
  The Android adapter builds its `JavaAudioDeviceModule` with
  hardware AEC = the processing settings' echoCancellation and
  hardware NS = (noise level > NS_NONE). That is NOT the viewer
  line: the viewer disables built-in hardware NS/AGC/AEC
  entirely and runs software APM only (cycle-70 point 6,
  `lp_voice_apm_hardware_processing_off` pins it). The Android
  adapter's ADM flags are Android-side behaviour, not a shared
  obligation. The Linux engine follows the viewer line
  (hardware off). Do not "fix" the trunk here and do not copy
  the ADM flags into the Linux engine.
- **A3 Mic track.** Attached BEFORE the offer: track id
  `ARDAMSa0`, stream id `ARDAMS`, enabled on attach. The
  AudioSource constraints carry the processing settings
  verbatim: `googEchoCancellation`, `googAutoGainControl`,
  `googNoiseSuppression` (level > NONE), `googHighpassFilter`
  always `"true"`. LISTEN-ONLY: without `RECORD_AUDIO` the mic
  track is skipped and the peer connection still negotiates
  audio receive — the join proceeds listen-only, never fails
  for a missing permission. `setMicrophoneEnabled` maps to
  `track.setEnabled`; `applyVoiceProcessing` stores the settings
  and calls `ADM.setMicrophoneMute(false)` — applying settings
  NEVER mutes the mic. Linux translation: the mic-permission
  gate is the desktop audio backend's capture-device access
  (PipeWire/PulseAudio device open); a denied / absent capture
  device is the same listen-only branch, never a join failure.
- **A4 Data channel before offer.** `createDataChannel("SLData")`
  is called by the core BEFORE `createOffer`; the channel is
  ordered (`ordered = true`, `negotiated = false`) and must
  appear in the offer's SDP or the voice server rejects spatial
  control. Text frames only (binary frames ignored); `isOpen`
  is (not closed && state == OPEN); `send` returns false when
  not open; `close` is idempotent and unregisters the observer.
- **A5 Offer.** `OfferToReceiveAudio = "true"`,
  `OfferToReceiveVideo = "false"`. An empty SDP offer is an
  error; a `createOffer` failure is an error. The SDP crosses
  the boundary as plain strings, munged by the core
  (`lp_voice_munge_sdp`) before `setLocalDescription`; the
  answer goes to `setRemoteDescription` verbatim.
- **A6 Peer-connection config.** RTCConfiguration from the ICE
  servers the core passes (username / credential only when
  non-empty): Unified Plan SDP, bundlePolicy MAXBUNDLE, RTCP
  mux REQUIRE, continual gathering GATHER_ONCE (new pin:
  `lp_voice_adapter_ice_gather_once`, always 1). The bundling
  obligation stays the cycle-70 pin
  (`lp_voice_engine_requires_max_bundle`): the Java-SDK
  bundlePolicy BALANCED default is Java-SDK-specific and does
  NOT transfer to Linux — only the obligation does.
- **A7 Listeners.** ICE candidate maps to (sdp, sdpMid,
  sdpMLineIndex); ICE-connection FAILED notifies the listener;
  ICE-gathering COMPLETE notifies the listener; callbacks may
  arrive on ANY engine thread and must never block.
  `onAddTrack` / `onAddStream` / `onDataChannel` /
  `onRenegotiationNeeded` are no-ops — remote tracks arrive
  through the engine's own audio path, never through the core.
- **A8 Audio mode.** Creating the peer connection switches the
  Android AudioManager to MODE_IN_COMMUNICATION and records the
  previous mode; `close()` restores it. Android-side; the Linux
  engine's equivalent is its own audio backend's communication
  mode — a translation, never a copy, and no symbol here.
- **A9 Close, idempotent.** Safe to call twice (AtomicBoolean
  guard): data channel, then audio track (disabled + disposed),
  then audio source, then the peer connection (close +
  dispose), then the audio-mode restore — every step
  individually guarded, so a failure in one step never blocks
  the rest. The core calls it exactly once per session; a
  defensive engine tolerates repeats.

- **L6 (new live leg)** — Adapter live: the offer SDP carries
  the ordered `SLData` channel before `createOffer`, GATHER_ONCE
  gathering, the `ARDAMSa0` mic track, and max-bundle-equivalent
  bundling (read from the offer before provisioning). Waits on
  the Linux libwebrtc binary + the `.so` + a live session.
