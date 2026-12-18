# C740 — UI-sound host store + effect synthesiser/gate (Linux parameters)

Mirror cycle 740. Origin: Apple `d606c2f3..013d2b48`
(063478bc session 1499 host store, 013d2b48 session 1500
synthesiser + gate), executing the c736/c739 publish
contract against a real cache directory with Android
`LocalUiSounds` semantics. Android `7d639daf..28ecb508`
is a Werror fix + Spotless formatting (internal). mac
`c692d23c..f98f7296` diagnostics endpoint already
reached Linux as `a89994af` in c739. Queued, not
duplicated: contributor / filamat /
fingerprint+breadcrumbs / @recvim=n.

Linux before: c739 publish atomicity only — no host
store, WAV encode/validate, effect vocabulary,
synthesiser or cooldown gate (grep-verified).

## Linux translation

Qt 6 desktop, mouse+keyboard, multi-window, XDG
conventions, Filament/Vulkan, base linuxX64/linuxArm64
C ABI. Cache directory is `QStandardPaths`
CacheLocation + `/ui_sounds` (`XDG_CACHE_HOME`),
created on first publish only, never at startup.
Synthesis runs on the caller thread outside the one
`QMutex` publish lock; the temp file sits in the same
directory so rename-over stays on one filesystem and
the last rename wins. Playback gain lives with the
player (Qt Multimedia / PipeWire in the mount), never
baked into the cached WAV. Status surface is an opaque
`objectName` (`ui_sound_host_status`) plus localization
KEY only, polite AT-SPI announce, no focus steal.
`include/linkpoint_linux/UiSoundHostStorePolicy.h` is
the pure store-decision + synthesis policy; filesystem
execution is the Qt mount. Qt6/moc mount + base .so
event feed pending U-66 — contract only; no protocol
behaviour invented.

## Decisions

- D-C740-1 host store: effect key sanitises to
  lowercase `[a-z0-9_]` (other bytes are separators,
  runs collapse, edges drop); a key sanitising to
  nothing writes nothing and consumes no prune; file
  name `<key>_v1.wav`; directory created on first
  publish only; prune-once deletes stale `.tmp` files
  and `.wav` files that are not current-version valid
  mono WAVs — valid entries, foreign files and
  directories stay; `clear()` empties entries, keeps
  the directory, does not re-arm prune; `totalBytes`
  counts regular files only and saturates.
- D-C740-2 WAV: 44-byte PCM header, 44.1 kHz / mono /
  16-bit, exact little-endian RIFF/fmt/data encode;
  reuse validation strict (tags, fmt 16, PCM 1,
  channels, rate, byte rate, block align, bits, data
  size > 0, RIFF size 36+data, data chunk exactly
  fills the file) — truncated/foreign entries are
  re-synthesised, never played; oversize PCM refuses
  rather than wrapping the header.
- D-C740-3 vocabulary + synthesiser: eleven Android
  event effects (im_received, chat_message,
  group_notice, offer_received, payment,
  inventory_unpacked, teleport, snapshot_shutter,
  friend_online, alert, keyword_alert) with categories,
  durations and cooldowns verbatim; synthesis at unit
  base gain 0.45, primitive for primitive (single tone,
  two-tone chime, staggered chord sweep, seeded LCG
  shutter click with wrapping int32 arithmetic); frame
  counts pinned (12789/1984/11466/12348/9040/14994/
  18522/3307/10143/7056/10584); deterministic.
- D-C740-4 gate + consumer: cue sounds only when UI
  sounds are on, UI gain audible (>= 0.001; master
  mute deliberately excluded, as for interaction cues)
  and per-effect cooldown elapsed; backwards clock
  reads as still cooling down; refused cues do not
  stamp the cooldown; KEY-only status, polite AT-SPI,
  counters published/abandoned/invalid/pruned/kept/
  gated; teardown clears and refuses further work.

## Defects not copied

Temp name not ending `.tmp` so prune can never see it
(c739 `key.tmp-<gen>` shape — host temp here is
`<file>.<gen>.tmp`); reusing a cached file on
existence alone; baking playback gain into the WAV;
cooldown stamped by a refused cue; wrapping byte
totals; English status literals (keys only).

## Verification

See `docs/VERIFICATION.md` cycle 740 record:
build_manifest harness checks, strict `-Werror`
ASan+UBSan policy TU, full ctest suite with `[ok]`
unanchored count. Qt6/moc mount, base .so event feed
(U-66), arm64 CI and #776 remain pending.
