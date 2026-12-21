# C845 — Mic recorder raw-error suppression (Linux parameters)

Origin: Android `6049d9a1` in `a708fd60..1436e802`
"fix(i18n): stop raw mic recorder exception messages
reaching the UI". Other facets in that range (UUID clip
labels/classified title `4474993e`, Build Studio
multi-select/sale chips/blank texture `1436e802`) and the
Apple `e00c0450..360b9969` range (43 commits, compare
truncated at the read limit) remain queued enumeration,
not claimed mirrored.

Linux gap was grep-verified: no `upload_mic_*` key and no
typed mic-error contract in this tree; c820
MicProgressPost covers progress only.

Policy: `include/linkpoint_linux/MicRecorderErrorPolicy.h`,
`linkpoint::micrecordererror`, decisions D-C845-1..4.
ABI + stub: `lp_c845_micrecordererror_*`.

## D-C845-1 — Typed production

The four loop failure sites (capture read error, empty
capture, playback not-initialized, playback write error)
produce a typed localized error carrying the
caller-resolved reason verbatim. Blank or `%`-bearing
reasons are refused whole; these messages carry no
conversion.

## D-C845-2 — Recovery suppression

Record/playback recovery renders a typed localized
reason unchanged. Any raw error renders only the
caller-resolved `upload_mic_unavailable` label — its
message is never consulted or concatenated, so platform
exception text cannot reach the Qt dialog. Cancellation
is never converted or rendered.

## D-C845-3 — Encode site

Encode/save failure always renders the caller-resolved
`upload_mic_encode_failed` label regardless of error
type. Blank label or unknown locale at either fallback
shows the KEY itself, never English and never raw text.
Zero new keys; both already exist in all 11 locales.

## D-C845-4 — Consumer

Qt6 mic-recorder dialog error text, stable objectName
`mic_recorder_error`, assertive AT-SPI announcement.
Counters produced/preserved/suppressed/encode/key-shown/
refusals; teardown refuses further work.

## Pending

Qt6/moc recorder-dialog mount + base .so feed (U-66)
remain contract-only; arm64 CI pending; #776 untouched;
parked D774+ design chain untouched. Full ctest /
build_manifest deferred (c798-c845 manifest catch-up
queued) — light verification only.
