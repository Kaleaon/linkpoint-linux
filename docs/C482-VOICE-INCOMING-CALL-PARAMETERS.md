# C482 — Incoming voice calls + mic persistence (Linux)

Mirror cycle 482. Briefed target Android PR #199
(merge `42733e40ce77c8e8287b1cd02b85dd3b50ef9d50`,
8 files +787/-74) is tooling-only: Filament matc
composite action, CI/publish/hook gate alignment,
Gradle verification metadata. Its material-freshness
substance is already mirrored (c466); Linux has no
workflows/Gradle/Spotless. Fell through per brief to
PR #217 "feat(voice): add microphone FGS persistence
and incoming call notifications", merge
`7cb87b7900366cfc500d4460e15c60d07f83038a`, head
`cba70c3d62aae5b8b71a0df12037d8b67bd7e570`, 14 files
+1312/-70, read exact via PAT `gh.py` GET pulls/199,
pulls/217, pulls/217/files (GH_LIMIT=1000000,
uppercase).

## Android semantics (exact, pinned in header)

- `IncomingVoiceCall` (callId, sessionId, caller,
  session, channel uri/credentials, group flag,
  receivedAtMs); label/channelInfo rules; events
  IncomingCallTimedOut / IncomingCallRejected;
  ImDialog SESSION_INVITE=16 (unused in PR).
- Ring: invite replaces ringing call, 45000 ms
  timeout, expiry clears + emits only on callId
  match. Accept clears first, joins inline uri or
  resolver pair; reject clears + emits + callback;
  clear is silent (teardown/logout).
- Invite detection from ChatterBoxInvitation:
  credential search voice_channel_info >
  voice_credentials > voice_info >
  session_info.voice_credentials >
  session_info.voice_info > top-level; voiceFlagged
  signal set; self/VOICE_CHAT-mute gates (Linden
  exempt); group/session naming.
- ChatSessionRequest "accept invitation" (notify
  when inline, resolve when missing) / "decline
  invitation". Active label: explicit, else Spatial
  Voice (local) / Voice Call (multiagent).
- Mic FGS: promote only voice active + RECORD_AUDIO;
  listen-only otherwise; SecurityException strips
  mic flag and retries; demote at call end.
  Notifications: voice_incoming_call high (id 4101,
  Accept/Reject, tap opens Voice UI) and
  voice_active_call low (Mute/Unmute + Hang Up,
  Connecting/Connected · Listen-only/Muted · music).
  14 strings; 5 core + 6 app tests.

## Linux translation (never Android FGS)

- No foreground service: process persists across
  minimise/tray (c426); PipeWire capture stream
  (portal grant where required) keeps running hidden
  or locked while the call lives; denial/error
  strips capture to listen-only, surfaced.
- org.freedesktop.Notifications: stable replaces_id,
  critical urgency + remaining-ring timeout for
  ringing, low resident for active, actions
  accept/reject/mute/hang-up/default; no-action
  daemons fall back to the QDockWidget incoming card
  + AT-SPI. Accept raises the voice dock in the most
  recent window (multi-window).
- Ring deadline on CLOCK_BOOTTIME (c481), one
  precise timer; suspend counts toward 45 s.
- Defects not copied (D-C482-6): accept clearing
  before credential resolution (two-phase accept,
  failure keeps ringing), empty-credential inline
  join, dismiss-before-callId-validation, displaced
  invite vanishing, three label precedences, Mute
  offered listen-only, unconditional public caller
  identity, unused SESSION_INVITE broad ringing,
  wall-clock receivedAtMs, timeout <=0 forever.

## Verification

`tools/voice_incoming_call_harness.cpp` (count in
VERIFICATION.md). Contract-only honestly: no voice/
notification Qt surface in src/, no Qt6 on this VM,
base .so pending (U-67). Pending: PipeWire/portal
capture + freedesktop notification + dock wiring,
live incoming-call leg. PR #292 still queued.
