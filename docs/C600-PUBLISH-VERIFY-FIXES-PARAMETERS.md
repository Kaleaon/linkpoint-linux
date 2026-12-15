# C600 — Publish-verify fixes (mirror cycle 600, Linux)

Target: Android `eddd26e63f157a4f02712bd42535b6a83c792b6e`
(parent `b16983bf`, 24 files +75/−60, direct `fix(ci)` clearing
Publish #582 verify failures; no PR). Unshipped: v2.0.0.575
predates it, v2.0.0.582/.583 direct tag lookups 404. The
newest substantive landing in the range ending `eddd26e6`;
fallback #776 not needed.

Linux parameters: Qt 6 desktop, mouse + keyboard, resizable
multi-window, AT-SPI, Filament on Vulkan, linkpoint-base
linuxX64/linuxArm64 shared library via C ABI. Qt build and
base `.so` link remain U-66 pending — this is a Qt-free
contract (`include/linkpoint_linux/PublishVerifyFixes.h`),
labelled contract-only, never live parity. Credited, not
duplicated: FlowReflow (c498), TextFieldError (c523),
CanonicalStringCatalogs (c599).

## Decisions

- D-C600-1 Radar census header: chips wrap in a FlowLayout
  (6 px / 4 px spacing, 16 px / 4 px header padding); a
  horizontal scroll strip for actions is forbidden so
  keyboard and AT-SPI users reach every chip. Title stacks
  above chips only when they cannot fit side by side
  (desktop width is not wasted); focus order is title →
  chips either way. Object mode hides the chip row.
  Android origin: `Row` + `horizontalScroll` →
  `Column` + `ThemedFlowActionRow`.
- D-C600-2 Toggle chip: one state. AT-SPI checked is
  derived from visual active, never a second parameter
  (Android's `active=` + `checked=` pair can diverge at
  other call sites). QToolButton checkable; Space/Enter
  toggles visual and checked atomically; accessible name
  is "action: entity". Origin: AreaSearch beacon chip
  gained `checked = isBeaconActive`.
- D-C600-3 Script-dialog textbox: UTF-8 byte limit (bytes,
  not characters; `maxBytes` from dialog logic, no protocol
  value invented). Over limit sets isError and errorMessage
  together from one `tr()` catalog string, rendered exactly
  once (Android can double-render via errorMessage plus
  supportingText), AT-SPI error + describedby, never
  colour-only, focus never stolen. Within limit both clear.
  Origin message was hardcoded English; Linux localizes.
- D-C600-4 Unused catalog keys: removal is atomic across
  every locale; a referenced key is never removed, an
  unreferenced key leaves all catalogs or none. Origin:
  `inventory_library_read_only_badge` removed from 11
  locale catalogs; the key is absent from Linux `.ts`
  catalogs (verified), so no Linux catalog edit was needed.
- D-C600-5 Test awaiting is event-driven: fakes mutated on
  another thread signal (QSignalSpy / condition variable),
  timeout is a bound only, never sleep-and-poll; fake
  collections are thread-safe. Origin: `TestSignal`,
  concurrent collections, `INSTRUMENTATION_TEST` looper
  replacing wall-clock polling.
- D-C600-6 Stale-expectation hygiene: when merged behaviour
  changes, its contract test changes in the same commit;
  counts derive from the single production table, never a
  copied literal. Android's brittle source-scraping
  assertions (exact signature/indentation) and hardcoded
  duplicate counts (11 effects, 35000 Low cap) are not
  copied; the underlying merged behaviours (cooldown
  bucket, five inventory tabs, payload rename, linear
  GLES colour) were mirrored in their own cycles.

## Verification

`publish_verify_fixes_harness` plus build-manifest and
version-metadata pins; full suite count in
`docs/VERIFICATION.md`. C600 ABI
(`lp_c600_publishverify_*`) in `linkpoint_base.h` + stub.
