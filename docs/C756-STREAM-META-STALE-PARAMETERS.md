# C756 — Stream stale-metadata clearing (Linux parameters)

Mirror cycle 756. Origin: Android `0e41149a`
"Clear stale stream metadata on fallback
candidate and empty ICY title". The previous
endpoint's nowPlaying/station/bitrate survived
a fall-through to a fallback candidate URL, so
the parcel audio banner could show another
station's track until (or unless) the new
endpoint sent ICY metadata; a same-endpoint
reconnect kept the pre-outage track; an empty
ICY `StreamTitle` was ignored, leaving the
last track displayed. Linux had no
stream-metadata policy (grep: no
StreamMeta/forCandidate/ICY). Translated, not
copied: Qt6 desktop mouse+keyboard,
multi-window banner panes over the base
linuxX64/linuxArm64 C ABI; track/station are
station data, never shell literals. No protocol
behaviour invented. Apple `56368145` settings
l10n queued. c754 gesture merge (local
55bd55cb, verified c755) pushed this leg as
remote 6526e4c0 before this chunk.

## Decisions

- **D-C756-1 candidate transition.**
  `forCandidate(meta, url, reopening)`: a
  different candidate URL is a different
  endpoint — fresh meta carrying only
  `resolvedUrl=url`, nowPlaying/station/bitrate
  cleared. Same URL + reopening drops
  nowPlaying only, keeps station/bitrate. Same
  URL, not reopening (first candidate) is
  identity — the probe-discovered station
  `resolvedUrl` already names is kept. URL
  compare is exact text; a trailing-slash
  variant is a different endpoint, as Android.
- **D-C756-2 ICY title.** `withIcyTitle` trims
  the raw StreamTitle (ASCII whitespace plus
  UTF-8 NBSP/ideographic space padding;
  interior untouched). Empty, whitespace-only
  or absent title is the explicit
  nothing-playing update: clears nowPlaying
  only. Non-empty sets the trimmed track;
  station/bitrate/url untouched either way.
- **D-C756-3 no-change identity + classify.**
  Every transition reports outcome + `changed`,
  so the Qt banner model resets only on a real
  change (first candidate, re-setting the same
  trimmed title, clearing an already-clear
  track are `changed=false`). A blank candidate
  URL is refused unchanged — the Android caller
  guarantees a candidate; the desktop shell
  never blanks a live banner on a bad feed
  value.
- **D-C756-4 consumer.** Qt objectName + KEY
  only (`stream_meta_status` /
  `shell.stream.meta_status`), polite AT-SPI,
  no focus steal; counters
  fallbackCleared/reopenDropped/firstKept/
  icySet/icyCleared/invalid/unchanged; teardown
  refuses.

## Defects not copied

Previous endpoint's track/station/bitrate
surviving a fallback; pre-outage track
surviving a reconnect; empty StreamTitle
ignored; spurious banner reset on no-change;
blank candidate blanking the banner; English
literal labels.

## Pending (U-66)

Qt6/moc parcel-audio banner mount, base .so
stream-meta feed and catalogue keys are
contract-only until the base C ABI exports
them. arm64 full suite CI pending. #776
untouched. Queued: Apple 56368145 settings
l10n, Apple merge train, contributor /
filamat / fingerprint+breadcrumbs / @recvim=n.
