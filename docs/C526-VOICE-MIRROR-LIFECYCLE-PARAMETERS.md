# C526 — VoiceController mirror-job lifecycle (Android PR #346 residual)

Mirror cycle 526, Linux leg. Origin verified via PAT
`gh.py GET /repos/Kaleaon/Linkpoint-Android/pulls/346/files`
(GH_LIMIT=1000000) plus `VoiceController.kt` at the merge:
merge `df87b300202b885ca9e08582f07ba0193891f95e`, head
`012447e65502e30abc82ca4f8c548ef01aa49f10`, base
`4d6b9f65d89ce55e1e03776508bd6e72abe76e0c`, 4 files +124/-11.
The titled half (rebind dialog forwarding) landed Linux in
cycle 521; the untitled `VoiceController.kt` +39/-9 half was
recorded there as the queued residual — this cycle closes it.
Credits c520 (detach/join noted not-audio-focus), c482, c419,
c69, cycle 6. No prior Linux mirror-lifecycle contract.

## What Android did

`joinInternal` launches eight mirror collectors (state,
failure, participants, hasMicrophoneCapture, listenOnly,
moderatorMuted, parcelVoice, events) with
`CoroutineStart.UNDISPATCHED`, each emission guarded by
`if (session !== s) return@collect`. `detachActiveSession`
clears spatial intent (if asked), cancels the ICE-retry job
(unless it is the caller), nulls session/spec/channel URI,
snapshots + clears `mirrorJobs`, cancels all, joins all under
`NonCancellable` except the caller's job, and only then resets
spatial/label/capture/PTT/mute/listen/moderator, clears known
participants, and (only if a session existed) sets IDLE +
empty participants. Failure is not reset.

## Linux translation (D-C526-1..7, `VoiceMirrorLifecycle.h`)

Identity is (sessionId, generation) — generation increments
per attach, so ABA session reuse is dropped too. UNDISPATCHED
becomes synchronous snapshot replay of all 8 channels in
order before attach returns, with side effects (peer-volume
re-apply, mic disable, event forward) queued and drained
only for the still-current generation. Attach refuses to
clobber a live session. Detach order is pinned by trace;
join is bounded (250 ms/job) with quarantine instead of
unbounded NonCancellable — generation invalidation already
makes late writes stale. Caller job is join-exempt but
cancelled + quarantined. Mute/PTT reset exact:
`muted = pttEnabled ? true : openMicMuted`, held PTT never
resumes. Qt6: GUI-thread QObject, 8 QMetaObject::Connection
handles, QThread::wait(budget); mic capture is
PipeWire/PulseAudio stream presence; PTT is a window-focus
Qt keybind (Wayland has no global grab), XDG
`voice/ptt_enabled` + `voice/ptt_key`. Base C ABI:
`lp_c526_voicemirror_*`.

## Defects not copied

Untitled bundling; ABA-unsafe pointer identity; UNDISPATCHED
inline re-entrant side effects; unbounded NonCancellable
join ignoring caller cancellation; caller collector left
running unjoined/unlisted; unsynchronized mirrorJobs list;
no guard/join tests in #346. Kept exact and recorded:
failure never reset on detach; parcelVoice null ignored.

## Pending (honest)

Qt6 QObject wiring, PipeWire/Pulse client code, base linux
`.so` link and a live voice leg are pending U-66.
Contract-only, labelled; no live voice claim.
