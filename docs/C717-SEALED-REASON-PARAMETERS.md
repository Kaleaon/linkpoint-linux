# C717 — Sealed core reasons, localized shell (Linux)

Mirror cycle 717. Queued parity from cycle 716: Android
`034946ab` (PR #1579) sealed core reason types + localized
UI, contract extracted in the c716 Windows spec. Post-process
landed c716; newest Android `ae55a3d1..838c6f79` (24
commits/84 files: teardown race, BiDi helpers, sound-row
semantics, VSM/PCSS, pack geometry) and Apple
`5028c867..17220726` queue behind this older gap. Linux had
no typed reason taxonomy or legacy classifier (grep-verified).

- D-C717-1 taxonomy: five families (login 27 variants,
  disconnect, notice, recovery, upload) as a versioned
  tagged value {family, stable append-only code, typed
  params host/status/seconds/maxBytes/gridLabel}. Raw
  English `debugMessage` crosses for telemetry only and is
  never rendered (`debugRendered` invariant false).
- D-C717-2 exhaustive mapper: one `render()` switch per
  family, every known variant named, no default arm —
  a new core variant must be mapped before it renders as
  itself. Each variant yields a Qt Linguist message key
  plus a placeholder mask every locale must match. A
  future/negative code renders the localized family
  generic line, never the raw code or debug text.
- D-C717-3 detail discipline + legacy shim: grid/exception
  detail is untrusted — control/bidi-stripped, whitespace-
  collapsed, capped at 240 chars; quoted-secondary only
  for kicked/critical/grid-refused, diagnostics-only
  otherwise. Actions (Retry/FocusField/MFA/ToS/Update)
  key off the typed code alone, never detail text.
  Legacy free-text disconnect strings classify once at
  the ABI boundary; empty/blank is Unknown, unclassifiable
  is Other. Shim removal: when all call sites emit codes.
- D-C717-4 consumer: presented/future/quoted/diagnostics/
  legacy counters, status line, teardown.

Linux translation: Qt6 dialogs/banners (mouse + keyboard,
AT-SPI) render the one plan in every window; locale switch
re-renders in place, focus preserved. Qt6/moc mount + base
.so reason feed pending U-66 — contract only, not claimed.
No protocol invented; reason causes are owned by core.

Defects not copied: D1 Generic/Custom interpolating raw
English detail as primary text; D2 empty legacy text
fabricating SimulatorUnresponsive; D3 exact-English
legacy matching as the permanent seam. Queued: core-telecom
voice, Apple burst remainder, fog default, teardown race,
reconnect guard, stylus hover label hide.
