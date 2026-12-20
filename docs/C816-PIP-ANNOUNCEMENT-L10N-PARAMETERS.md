# C816 — PiP transition announcement l10n (Linux parameters)

Origin: Android `e2a1a1ba` "a11y(pip): announce
picture-in-picture enter/exit to TalkBack"
(`fda2e712..e2a1a1ba` 2c/38f; `744f3da9`
ellipsis/plurals queued separately). Entering or
leaving PiP swaps the whole chrome for a
chrome-free viewport (or back) with no visible
text change, so Root tracks the
`isInPictureInPictureMode` transition — initial
composition silent — and exposes a polite live
region (`pip_mode_live_region`) carrying localized
`pip_announcement_entered` / `pip_announcement_exited`
x11 locales. Linux gap grep-verified: neither key
nor the live-region name existed
(`PictureInPicture.h` c513 has the mode, no
announcement).

Linux translation: Qt6 desktop, mouse+keyboard,
multi-window, Filament on Vulkan over linkpoint-base
linuxX64/linuxArm64 C ABI. PiP is the compact
always-on-top mini-window; the announcement is a
polite AT-SPI status message (WCAG 2.2 SC 4.1.3),
not a TalkBack/Compose live region. The KEY
contract is shared; no Android parameter is copied.
A missing locale shows the KEY.

## Decisions

- D-C816-1 catalogue: 2 keys, sorted, KEY-only, x11;
  neither takes a conversion; a template carrying any
  conversion is invalid. Enter/exit keys are distinct
  so consecutive transitions always change the
  announcement text (a same-text repeat would not
  re-announce).
- D-C816-2 transition-only: first observation (app
  start / window restore already in the mode) is
  silent; same-state re-observation is silent;
  out→in announces entered, in→out announces exited,
  exactly once each.
- D-C816-3 announcement surface: polite status text
  alone under the stable unlocalized objectName
  `pip_mode_live_region`; takes no focus, alters no
  layout/chrome, and does not itself toggle the mode.
  Resolved text is read fresh at each transition (no
  frozen-locale pending text); the consumer may clear
  it after speaking.
- D-C816-4 consumer: missing locale shows the KEY
  itself, never English; stable Qt objectNames never
  localized; counters entered/exited/unknown; teardown
  clears state/counters and refuses (post-teardown
  observation announces nothing).

Defects not copied: hardcoded English, English
masking, announce-on-initial, same-state
re-announce, enter/exit swap, assertive
interruption, focus steal, stale never-cleared text
as contract, frozen-locale capture, arg invention,
localized objectNames.

Pending: Qt6/moc mini-window mount and base .so feed
are U-66 contract-only; arm64 full suite CI pending;
#776 untouched. Verification light only this cycle
(disk 56G, barely above the 55 GB floor): strict
ASan+UBSan policy replica + stub syntax; full ctest
and build_manifest/count catch-up deferred unless
disk stays above floor after the chunk (c798-c816).
Queued: plurals/ellipsis `744f3da9`,
capture/mic/local-texture, login-failure, voice-radar.
