# C757 — Notecard embedded marker claim guard (Linux parameters)

Mirror cycle 757. Origin: Android `157b9324`
"Keep notecard embedded markers from claiming
the wrong item" (head of `00925920..157b9324`,
52c/82f exact via PAT compare; Apple
`56368145..4747d5d4` 20c/35f audited, merge
train queued). `appendEmbeddedItem` chose the
next ext char index from the embedded entry
list alone: a body carrying a marker whose
entry is missing (partially parsed or
hand-edited notecard) had that orphan marker's
index claimed by the append, so the orphan
position silently resolved to the new item.
`removeEmbeddedItem` deleted every marker
carrying the removed entry's ext index before
checking survivors: two entries sharing one
ext index (malformed block) lost the shared
marker when the first was removed, orphaning
the survivor, and the survivor map was
last-wins. Linux had c593 parse/encode only —
no append/remove marker policy
(grep-verified). Translated, not copied: Qt6
desktop mouse+keyboard, multi-window editor
panes over the base linuxX64/linuxArm64 C
ABI; body is UTF-8 bytes, markers are the SL
private-use code points `U+100000+extCharIndex`.
Item id/name are inventory data, never shell
literals. No protocol behaviour invented.

## Decisions

- **D-C757-1 append never claims an orphan.**
  `nextIndex = max(entry count, max entry
  extCharIndex+1, max body marker index+1)`;
  the new entry takes `nextIndex`, its marker
  is appended to the body, existing body bytes
  and entries untouched. A marker is a strictly
  valid UTF-8 code point in
  `[U+100000, U+10FFFF]`; invalid bytes are
  body data, never markers. `nextIndex` past
  index `0xFFFF` is refused unchanged rather
  than emitting an unencodable marker; a blank
  item id is refused too.
- **D-C757-2 remove keeps the shared marker.**
  Survivors re-index sequentially `0..n-1` in
  order; old→new marker map is
  first-survivor-wins for duplicate ext
  indices. Body rewrite priority: a marker
  mapping to a survivor is rewritten to the
  survivor's new index even when it equals the
  removed index; only a marker with no
  survivor and equal to the removed index is
  deleted; orphan markers and all non-marker
  bytes pass through byte-exact. Empty body
  still re-indexes the entries.
- **D-C757-3 classify + identity.** Every call
  reports outcome + `changed` + `markerIndex`,
  plus `orphanSkipped` (the body-marker term
  decided `nextIndex`) and `sharedMarkerKept`
  (a survivor shared the removed index).
  Out-of-range remove is identity
  `changed=false`, never a clamp.
- **D-C757-4 consumer.** Qt objectName + KEY
  only (`notecard_embedded_marker_status` /
  `shell.notecard.embedded_marker_status`),
  polite AT-SPI, no focus steal; counters
  appended/orphanSkipped/removed/sharedKept/
  invalid/unchanged; teardown refuses.

## Defects not copied

Orphan marker index claimed by append; shared
marker deleted out from under a survivor;
duplicate survivor map last-wins; unencodable
marker past U+10FFFF; anonymous entry
appended; remove index clamped; English
literal labels.

## Pending (U-66)

Qt6/moc notecard-editor mount, base .so
embedded-item feed and catalogue keys are
contract-only until the base C ABI exports
them. arm64 full suite CI pending. #776
untouched. Queued: settings subtitle l10n
search 5874d684, Apple merge train,
contributor / filamat / fingerprint+breadcrumbs
/ @recvim=n.
