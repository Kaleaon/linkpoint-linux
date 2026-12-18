# C750 — Keyword-alert cue + preview segmentation (Linux parameters)

Mirror cycle 750. Origin: Apple `ae4a32f8` (session 1512,
keyword-alert chat-router cue wiring) + `081e91d8`
(session 1513, preview segmentation), queued at c747.
The `keyword_alert` effect itself landed on Linux at
c740 (host store); the matcher/persistence slices are
base/config concerns — this chunk is the shell policy
that was missing: scope, cue choice, preview segments,
matcher-cache lifetime. Translated, not copied: Qt6
desktop, mouse+keyboard, multi-window chat panes over
the base linuxX64/linuxArm64 C ABI. No protocol
behaviour invented; entries and match results arrive
from base.

## Decisions

- **D-C750-1 scope mapping.** Nearby chat → `localChat`;
  IM → `groupChat` for a group session else `privateIm`;
  object IMs and system lines are unwatched, so a
  scripted object cannot trigger a user's keyword
  alert. Out-of-range event kinds are refused as
  unwatched, never guessed.
- **D-C750-2 entry decision.** Only matched + incoming +
  non-history + unsuppressed entries in a watched scope
  cue `keywordAlert` — the plain chat cue's exclusions,
  so blocked/owner-say/`@recvim`-suppressed entries stay
  silent. The keyword cue replaces the plain chat/IM cue
  (one cue per message); unmatched entries keep the
  plain cue. The matcher owns enabled/scope-watch/
  whole-word; this layer never re-decides a match.
- **D-C750-3 preview segmentation.** Spans sorted,
  clamped to the text, overlap-trimmed to the first
  span; empty text → no segments, no spans → one plain
  segment. Ungated, so the settings preview works while
  alerts are off. Offsets are UTF-8 bytes here; the Qt
  consumer converts QString UTF-16 offsets at the seam.
- **D-C750-4 consumer/cache.** Compiled matcher cached
  per (config fingerprint, avatar name), recompiled only
  on change; logout clears the cache. Qt objectName +
  localization KEY only (`keyword_alert_cue_status` /
  `shell.sound.keyword_alert_cue_status`), polite
  AT-SPI, no focus steal; counters
  cued/plain/unwatched/suppressed; teardown refuses.

## Defects not copied

Object IMs/system lines triggering alerts; keyword and
plain cues both sounding; history/outgoing/suppressed
entries cueing; unclamped/overlapping preview spans;
per-message matcher recompilation; English literals.

## Pending (U-66)

Qt6/moc chat-router + settings mount, base .so matcher
feed and catalogue keys are contract-only until the
base C ABI exports them. arm64 full suite CI pending.
#776 untouched.
