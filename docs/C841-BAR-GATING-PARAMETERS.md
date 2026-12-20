# C841 — Parcel-music + chat-voice bar gating (Linux parameters)

Origin: queued Android `256256ab` "fix(ui) gate parcel music + chat
voice bars on actual state (#2444, declutter slices 1+2a)", extracted
in the cycle-840 Android spec. The newest Android
`190ba614..e38cb9ee` and Apple `fb2d1445..b7a66020` ranges could not
be read this leg (GitHub API 403 rate limit on the first compare
read); they remain owed enumeration and are not claimed mirrored.

Linux gap was grep-verified: no ParcelAudioBar / ChatVoiceBar /
hasConfiguredStream / BarGating contract in this tree.

Policy: `include/linkpoint_linux/BarGatingPolicy.h`,
`linkpoint::bargating`, decisions D-C841-1..4. ABI + stub:
`lp_c841_bargating_*` in `include/linkpoint_base.h` /
`tools/linkpoint_base_stub.cpp`.

## D-C841-1 — Parcel music bar

No permanent "no stream configured" row duplicating shell sound
controls. The bar shows only when a stream is configured: active
music URL non-blank, parcel music URL non-blank, custom music URL
non-blank, music stream in ERROR, metered-paused, or any stream
active (6 disjuncts). Error and metered-held states deliberately
keep the bar visible — recoverable states are not hidden by
declutter. Blank/whitespace URLs do not configure a stream.

## D-C841-2 — Input-method gate

Even when configured, the parcel bar shows only when the input
method is hidden or the window height reaches the caller-supplied
minimum height. The Android IME height constant was not in the
extracted spec, so the minimum is a Linux shell parameter supplied
by the caller, never an invented Android value. A non-positive
minimum or negative height is refused whole.

## D-C841-3 — Chat voice bar

No permanent row. Shown iff push-to-talk is active or voice state
is CONNECTING, CONNECTED or FAILED. IDLE and CLOSED hide it.
Thread-open no longer forces the bar; the term is carried in the
input and explicitly ignored. Voice join stays discoverable via
the shell header voice pill, which this policy never gates.

## D-C841-4 — Consumer

Stable unlocalized Qt objectNames `parcel_audio_bar`,
`chat_voice_bar`, `shell_voice_pill`. Every decision carries a
typed reason (shown-configured/error/metered-paused/stream-active,
hidden-no-stream/input-method, shown-PTT/voice-state,
hidden-voice-idle). Counters decisions/shown/hidden/refusals;
teardown refuses further decisions.

## Pending

Qt6/moc mount of both bars + header pill and base .so feed (U-66)
remain contract-only; arm64 CI pending; #776 untouched; parked
D774+ design chain untouched. Full ctest / build_manifest deferred
(c798-c841 manifest catch-up queued) — light verification only.
