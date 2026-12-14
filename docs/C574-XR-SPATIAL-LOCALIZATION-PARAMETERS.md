# C574 — XR spatial localisation + binaural inverse (Apple 1eaece17)

Origin: Linkpoint-Apple `1eaece17a0f908d160c6c0f10b1f3e5c22431b08`
(parent `8fd942da`, 5 files +89/−4, exact via PAT gh.py
GH_LIMIT=1000000). SwiftPM runtime-test fix: visionOS immersive
fallback literals → catalogue keys, app locale injected into the
ImmersiveSpace scene, both `extractTypedKeyMap` copies taught
`extension LocalizedStrings.Shell {`, binaural inverse expectation
−1 → +1. Contract: `include/linkpoint_linux/XrSpatialLocalization.h`
(D-C574-1..8), harness `tools/xr_spatial_localization_harness.cpp`,
C574 ABI + stub. Qt6/OpenXR/base linux .so wiring U-66 pending —
contract-only, labelled. Camera-bookmark still owed separately.

## Decisions

- D-C574-1: XR fallback text is keys `shell_xr_spatial_world` /
  `shell_xr_return_to_window`, never hardcoded literals; Qt
  QTranslator context `shell_xr`.
- D-C574-2: en/fr/ja values pinned from origin; other locales fall
  back to en **flagged** as fallback, no invented translations.
- D-C574-3: immersive/XR surface inherits the app locale explicitly
  (c572 rule extended to XR); missing injection fails the plan
  gate; locale change re-resolves both strings.
- D-C574-4: typed-key extraction seeds scope from
  extension/namespace/enum blocks (full dotted path, pop at depth)
  — the origin bug recorded zero `Shell.*` keys.
- D-C574-5: zero extracted keys for an expected scope is an
  extraction failure, never a vacuous pass.
- D-C574-6: one shared extractor; origin's two duplicated copies
  (both buggy) are a defect not copied.
- D-C574-7: binaural inverse = conjugate rotation, axes
  +x right/+y forward/+z up; head +90° about z puts a world-front
  source at listener right (+x), not left; zero quaternion rejected.
- D-C574-8: Linux consumption — Qt6/OpenXR fallback panel, title +
  return-to-window button, AT-SPI names from the same keys,
  keyboard-focusable Esc return, retranslate on language change.
  Wiring U-66 pending, not claimed.
