# C679 — J2K SIZ guard + cap re-decode (Linux parameters)

Mirror cycle 679. Origin: Linkpoint-Android
9319d16e..124577fc, genuine delta 76d88170 (PR #1196)
"Harden native OpenJPEG J2K decoder, fix cap-increase
re-decode, and wire CI tests". Apple burst
75a77924..b85db659 queued; Find Original (#1086),
calendar reminders, data saver stay queued.

Linux gap: snapshot payloads re-gate SIZ (c664), but no
generic texture J2K SIZ guard or cap re-decode decision
existed. `include/linkpoint_linux/J2kSizGuardPolicy.h`
(Qt-free) lands the policy; Qt6/moc, base .so texture
feed and the real OpenJPEG link are U-66 pending.

## D-C679-1 — SIZ validation before the decoder

`validateSiz()` mirrors Android's `validate_siz_header`
verbatim: SOC (0xFF4F) required; marker walk skips
TEM (0xFF01) and reserved 0xFF30..0xFF3F; SOT/EOC before
SIZ is `InvalidInput`; segment lengths bounds-checked
(`segLen < 2` or past end refused). SIZ (0xFF51):
segment at least 38 bytes; Csiz 1..4 else `Unsupported`;
component table must fit; per-component precision
`(byte & 0x7F) + 1` within 1..16 and dx=dy=1 else
`Unsupported`. Tile size non-zero; origins ordered
(XTOsiz <= XOsiz < Xsiz, same for Y, and the image origin
inside the first tile); source dims non-zero; overflow-
safe 64-bit pixel limit (`w > limit || h > limit ||
w > limit / h` → `ImageTooLarge`); tile grid
`nx*ny <= 4096` else `Unsupported`. A non-positive pixel
limit collapses to 1, as Android's decode entry does.
On success the descriptor reports source dims, tile grid,
component count and max precision. Hostile headers are
rejected before any decoder allocation.

## D-C679-2 — cap-increase re-decode

`decideRequest()` mirrors the TextureData fix: a
completed failure short-circuits (`ServeFailure`); a
completed non-preview entry serves only when its
`targetMaxDimension >= clampedTarget` (`ServeExisting`,
recording the requested target only on first record or
increase); a below-cap retained entry with cached raw
J2K bytes re-decodes from disk (`RedecodeFromRaw`, no
extra fetch — the 64px→128px cap-raise case); otherwise
`Fetch`. Requested-target bookkeeping is keyed by
texture id, never by usage key (the Android bug: the
old code wrote `requestedTargets[usageKey]` and only
when a previous target existed).

## D-C679-3 — guarded decode plan

`planDecode()`: SIZ validation first; `decoderMayRun`
only on `Ok`; discard levels clamp at 0.
`finishDecode()`: decoder exception or failure maps to
`DecodeError` with the width/height/components meta
zeroed (Android JNI boundary semantics); success keeps
meta.

## D-C679-4 — consumer

`J2kGuardConsumer`: per-status counters, re-decode /
fetch counters, diagnostics status line under
`shell.texture.j2k_status`, teardown refuses further
guarding. Linux parameters: decode on the worker pool
off the GUI thread, no modal per rejected texture,
resizable desktop panels and keyboard-first navigation
unaffected, XDG cache layout unchanged.

Pending (labelled, not faked): Qt6/moc compile, base
.so texture feed, real OpenJPEG decode link (U-66),
arm64 full-suite CI, #776 untouched.
