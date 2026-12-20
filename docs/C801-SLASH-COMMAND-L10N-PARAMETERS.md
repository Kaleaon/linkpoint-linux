# C801 — Slash-command dispatch l10n (Linux parameters)

Mirror cycle 801. Origin: Android `ea836b9a`
"i18n(chat): localize slash-command dispatch
statuses and errors", exact via PAT compare
`d6b0eda3..9d549ec1` (2 commits / 24 files; the
second, `9d549ec1` voice-badge silent, is queued).
Apple `f7c4753e..df8dbc25` is one blank-line lint
commit — no Linux contract. SoundRadar was not
found in any local seed this cycle.

## What Android did

`dispatchChatOrSlashCommandResult` hardcoded
English statuses and errors for teleport
(coords/altitude/ground/camera/target/home),
home-set, landmark created (named/unnamed),
auto-pilot stopped, following, looking-at, draw
distance, client AO on/off, chat cleared, and
the teleport not-started/failed errors. They now
resolve through 23 new `world_chat_*` keys (16
status, 7 error) in all 11 locales. The
teleport-target status key is shared by avatar
and region teleports; the pre-existing RLVa
teleport-location key takes precedence on
local/altitude/ground/camera/target failure;
clearInput is true for local/altitude/ground/
camera/region errors and false for the target
error; altitude/ground z is clamped 0..4096 and
coords/draw-distance truncate to int.

## Linux translation (D-C801-1..4)

- D-C801-1 catalogue: exactly 23 keys, 11 locales
  each, unique, KEY-only; arg counts/kinds pinned
  per row (coords/camera 3x `%d`, region-failed
  `%1$s`+`%2$s`, single-arg rows as tabled, rest
  zero); stable `slash_*` objectNames never
  localize; status/error kind pinned.
- D-C801-2 selection: each outcome its own key;
  teleport-target the one shared status; RLVa
  failure resolves the pre-existing rlva key,
  never not-started; blank landmark name selects
  unnamed; blank match name falls back to the
  query (Android `?:` kept a blank name — not
  copied); clearInput pinned per error surface.
- D-C801-3 formatting: resolved template trimmed;
  missing locale shows the KEY, never English
  (Android null-context English fallback not
  copied); placeholders each exactly once,
  kind-checked, no stray percent; `%s` args
  non-blank verbatim, `%d` args integer text;
  altitude/ground z clamped 0..4096 then
  truncated toward zero.
- D-C801-4 consumer: Qt6 keyboard-first chat bar,
  objectName + KEY only, polite AT-SPI
  announcement, no focus steal; counters per
  reason; teardown clears/refuses. Filament/
  Vulkan and the base linuxX64/linuxArm64 C ABI
  are untouched.

Defects not copied: hardcoded English; English
masking a missing locale; blank match name shown;
dropped/duplicated/retyped placeholders;
status/error key borrowing; RLVa failure reported
as not-started; localized objectNames; clearInput
drift.

## Verification

Light only (disk 53 GB, below the 55 GB floor; no
downloads): strict `-Werror` ASan+UBSan policy
replica and `g++ -fsyntax-only` stub TU. No full
ctest/heavy build; build_manifest checks and the
cumulative count bump are deferred above the
floor with c798–c800 (README stays c797
328/76100). Qt6/moc chat-bar mount + base `.so`
feed U-66 pending; arm64 CI pending; #776
untouched.
