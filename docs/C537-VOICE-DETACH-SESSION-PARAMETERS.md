# C537 — VoiceController detachActiveSession slice (Android PR #381)

Mirror cycle 537 (Linux). Android origin: PR #381 merge
`3bb6ed93c20416397c8834dbabe09b0ec6b39301`, head
`d7ea1814a718ac1943ca930adb0bd6e2c1177542`, base
`5486102b2ab66db7e2cfcf6103d881f7788db06b`, 7 files
+1170/-26, read exact via PAT (`gh.py GET
pulls/381/files`, GH_LIMIT=1000000, uppercase). Cycle
532 mirrored the titled chat direct-reply half and
split this bundled slice out unmirrored:
`core/voice/VoiceController.kt` +27/-7. Contract:
`include/linkpoint_linux/VoiceDetachSession.h`
(D-C537-1..7), harness `voice_detach_session_harness`,
C ABI `lp_c537_voicedetach_*` + labelled stub. Credits
c526 `VoiceMirrorLifecycle` (0bff96e0, PR #346
mirror-job identity guards + bounded join — extended,
not duplicated), c532, c482, c520. Camera-bookmark
Linux still owed separately, not substituted.

## Slice semantics (exact)

- Before: `leaveInternal` was `suspend`, doing detach
  + `s.leave()` + idle reset inline, and
  `onDisconnected` launched the whole thing async — so
  the detach happened later and could detach a
  successor session attached in between.
- `detachActiveSession(clearSpatialIntent, currentJob)`
  is now a plain synchronous fun returning the detached
  `VoiceChannelSession?`. Order: clear intent if asked;
  cancel `iceRetryJob` unless it is `currentJob`, then
  null it; null session/activeSpec/activeChannelUri;
  `isSpatialChannel=false`; label null if clearing;
  capture/PTT off; muted = pttEnabled ? true :
  openMicMuted; listenOnly/moderatorMuted false; clear
  known participants under lock; cancel + clear
  `mirrorJobs`; if a session existed, state=IDLE,
  participants empty, label null if clearing. Failure
  is not reset; no mirror-job join in this lineage.
- `leaveInternal`: capture `currentJob`, detach
  synchronously, `s.leave()`, then only if
  `session == null` (no successor) re-assert
  IDLE/participants/label.
- `onDisconnected(preserveIntent)`: pre-reset (region
  generation++, intent preservation by spec kind,
  cached ICE/incoming call/peer volumes cleared, PTT
  off, mute reset), detach synchronously with
  `clear = !preserveIntent`, `currentJob = null`, launch
  only `disconnectedSession.leave()` fire-and-forget
  (catch Exception) when non-null, then
  availability=Unknown, parcelVoice=null.

## Linux translation (not a copy)

- Detach returns an (id, generation) token (c526 ABA
  rule); the async part is only the detached session's
  leave, posted via queued signal to the base .so
  worker. It can never detach or reset a successor.
- Leave completion re-asserts idle only with no
  successor attached; a throwing leave still runs the
  guarded re-assert with the error recorded.
- Queued leaves run in detach order, exactly once;
  errors counted, cancellation never caught as a
  generic error.
- Qt6 GUI-thread QObject owns the controller; detach
  is synchronous on the GUI thread; mirror connections
  disconnect in detach (c526); PipeWire/Pulse capture,
  window-focus PTT keybind, XDG `voice/ptt_enabled` +
  `voice/ptt_key` (c526); no new XDG state.

## Defects not copied

Untitled bundling in a chat PR; pre-#381 async
whole-leave detaching a successor (pinned against
regression); `catch (Exception)` swallowing
`CancellationException`; throwing `leave()` skipping
the idle re-assert; identity-blind `session == null`
successor test; `currentJob = null` cancelling the
caller's own retry job (quarantined instead);
unsynchronized mirrorJobs/session fields; no Android
tests for the slice. Failure-never-reset kept exact.

## Pending (contract-only, labelled)

Qt6 QObject/queued-signal wiring, PipeWire/Pulse
client code, base linuxX64/linuxArm64 `.so` link, and
a live-grid voice leg (U-66) are pending — no Qt/live
claim is made from this contract + harness.
Camera-bookmark Linux remains owed separately.
