# C718 — Accessible value formatters, non-finite hardening (Linux)

Mirror cycle 718. Newest Apple contract in
`bfa5a846..9296a0a8` (62 commits/73 files of Stitch
merges — visionOS scene, live SimStats, viewer URI
parser, shared media/parcel video, group notice
composer, multi-prim HUD overlay, local-region
engine, non-rendering policy wiring; those queue
behind this slice): head `9296a0a8` "Harden
accessible value formatters against non-finite
traps" (Apple session 1460). Its five integer
formatters converted through `Int(rounded())`,
trapping on NaN/infinity/out-of-range persisted or
server-supplied slider values read back for
VoiceOver; they now share `saturatingRoundedInt`
(NaN = 0, extremes saturate, in-range rounding
unchanged) and `formatDecimal` clamps places to 9.
Linux had no accessible value formatter policy
(grep-verified); in C++ the same cast is undefined
behaviour, so the Linux need is at least as real.

- D-C718-1 core: `saturatingRoundedInt` — NaN → 0,
  at/above the double image of int64 max saturates
  high, at/below int64 min saturates low, otherwise
  round half away from zero; every result carries
  its classification (normal/nan/saturated_high/
  saturated_low).
- D-C718-2 integer formatters: percent from a
  normalized 0...1 value (`75%`), degrees (`15°`),
  megabytes (`256 MB`), raw ungrouped integer,
  whole metres (`129 m`) — suffixes verbatim from
  the Apple contract.
- D-C718-3 decimal formatters: places clamped
  0..9, en-US decimal point, -0 normalized;
  millimetres/seconds/degrees-decimal at one place,
  signed metres at two (`+0.25 m`, `+0.00 m`).
- D-C718-4 consumer: formatted/nan/saturated/
  places-clamped counters, status line, teardown
  (torn-down formats empty).

Linux translation: Qt6 sliders/spinboxes in every
window feed QAccessible value text (AT-SPI) from
this one formatter set; the control's own range
clamp is the first line, this contract is the last
line for a corrupt persisted XDG value or an
unclamped server number. Qt6/moc mount + base .so
value feed pending U-66 — contract only, not
claimed. No protocol invented.

Defects not copied: D1 Apple `formatDecimal` still
renders "nan"/"inf" for non-finite input (Linux:
non-finite decimal reads as zero at the requested
places — an AT must never announce nan/inf as a
value); D2 saturation is silent upstream (Linux:
classification + consumer counters surface a
corrupt persisted value in diagnostics).

Queued behind this slice: the Apple Stitch burst
remainder above, Android teardown race / BiDi /
core-telecom voice / fog default / reconnect guard,
Sound Explorer / VSM / AreaSearch remainder, stylus
hover label hide, then Qt/.so U-66 prep; #776 slice.
