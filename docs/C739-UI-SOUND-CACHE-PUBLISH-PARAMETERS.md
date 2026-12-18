# C739 — UI-sound cache publish atomicity (Linux)

Mirror cycle 739. Origin: Apple `8941dc71`
"Mirror cycle 736 (iOS):
UiSoundCachePublishPolicy cache-publish
atomicity + duplicate-pool identity guard
(Android LocalUiSounds contract B)", in
`66234efd..08dff965` (5 commits/19 files;
contributor `f81cedb6`, filamat `e92e3c01`,
fingerprint `d92c86ea`, breadcrumbs
`08dff965` queued). Android
`30f6f459..7d639daf` (4c/7f): fingerprint
`44541f07` + breadcrumbs `d9ea7928` genuine
queued, gesture/groupchat test-only. Linux
`c645e602..eacc2403` was the c736 landing
of c735 region handoff (2c/8f).

## Gap

Linux `UiAudioCue*` policies cover cue
choice, volume, and consumer, but no local
UI-sound cache publish ordering existed:
nothing kept synthesis outside a publish
lock, prune + temp-write + rename inside
one atomic section, or a duplicate pool
from being released when it was the chosen
instance (silencing the sound about to
play).

## Decisions

- **D-C739-1 ordering.** Synthesis strictly
  before lock acquire; prune, temp-write,
  rename strictly inside the lock in that
  order; exactly one of each required step,
  at most one prune. Any other shape is not
  atomic and must not run.
- **D-C739-2 planning.** Effect key
  sanitised `[a-z0-9_-]`, 1–64 chars; path
  separators/traversal refused, never
  silently rewritten. Temp name derived
  `key.tmp-<generation>` — uniqueness by
  construction, not caller promise (Apple's
  caller-supplied temp name not copied).
  Cancelled-before-lock abandons consuming
  neither prune nor generation. Prune rides
  only the first publish; a failed settle
  still consumed it. Generation int64,
  saturating to refusal.
- **D-C739-3 duplicate pool.** Release iff
  duplicate exists and pointer identity
  differs from chosen; chosen itself and an
  absent duplicate are never released.
  Counters distinguish released vs kept.
- **D-C739-4 consumer.** Qt status
  `ui_sound_cache_status`, localization KEY
  only, polite AT-SPI, no focus steal.
  Settle exactly once per generation, any
  order (last rename wins); stale settle
  counted, never double-published.
  Teardown clears and refuses plans.

## Linux parameters

Qt6 desktop: cache under
`QStandardPaths::CacheLocation`
(XDG_CACHE_HOME), one `QMutex` publish
lock, temp + rename in the same directory
(one filesystem, atomic rename; QSaveFile
semantics in the mount), synthesis on a
worker thread outside the lock, pool
identity by `QObject*`/shared-pointer
identity. Keyboard/mouse shell: publish is
background work, never steals focus.

## Pending

Qt6/moc cache mount + base .so
synthesiser/pool feed (U-66 contract-only);
arm64 full-suite CI; #776 untouched.
Queued: contributor registration, filamat
cache, fingerprint, breadcrumbs, @recvim=n
banners, biometric mismatch wording,
DM-merge, bounded-stores audit.
