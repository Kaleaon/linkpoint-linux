# C575 — Runtime-layer fixes (Apple 8983e4a3)

Mirror cycle 575 (Linux), Dec 14, 2026. Origin:
Linkpoint-Apple `8983e4a3ee346f159198043c96b92a53165a91b1`
since `1eaece17a0f908d160c6c0f10b1f3e5c22431b08`
(compare ahead 1, 3 files +6/-3, exact via PAT API).
Contract: `include/linkpoint_linux/RuntimeLayerFixes.h`
(D-C575-1..8), harness `tools/runtime_layer_fixes_harness.cpp`.
Qt6 / base linux `.so` wiring is U-66 pending —
contract-only, labelled; nothing here claims a Qt build.

## What landed at origin

1. `GyroRecenterChipView` raw `.font(.footnote)` →
   `.linkpointFont(.footnote)` — the UiFontScale raw-font
   regression: the chip ignored the user's text scale.
2. Retired-skybox expectation corrected to the D93.2
   contract: a replaced skybox is **retired**, destroyed
   on `destroyRetired` or the next rebuild — not
   immediately after the first `ReflectionsManager.update`.
3. `Lighting & Shadows` header-trait expectation indent
   24 → 20 spaces (trait was present; the expectation was
   formatting-pinned).

## Linux translation (desktop mouse+keyboard parameters)

- **Gyro chip (D-C575-1/2):** Qt6 `QPushButton`
  ("Recenter gyro", gyroscope icon, 10 logical-px
  horizontal padding, 44×44 minimum target, Tab-focusable,
  AT-SPI button role). Its font is the scaled footnote
  role owned by the c144 whole-tree walk (System 1.0 /
  Large 1.25 / ExtraLarge 1.50, original captured once, no
  compounding, no second bookkeeping). A raw-font audit
  flags direct `.font(` / widget-local `setPointSize`
  outside the walk; an empty scan is not a pass.
- **Retired skybox (D-C575-3/4):** Filament/Vulkan
  lifecycle model — install new skybox first, retire the
  replaced skybox **and** texture as separate entries (a
  Skybox does not own its texture), flush on
  `destroyRetired` after the IndirectLight + both water
  binds switch, or on the next rebuild. Fingerprint
  no-op preserves identity and the retired pair.
  `uninstall` destroys installed + retired and resets the
  fingerprint. This supersedes the c93 wording that
  destroyed the old skybox at install. Destruction only
  on the Engine-owning thread. `showSun` stays false.
- **Header trait (D-C575-5):** the `Lighting & Shadows`
  graphics-settings header carries the AT-SPI heading
  role; source checks normalize whitespace before
  requiring text+trait adjacency, so 20- and 24-space
  indents both pass while a missing trait, or the trait
  on other text, fails.

## Defects not copied

Raw unscaled chip font; immediate replaced-skybox
destroy; whitespace-sensitive source expectation;
vacuous zero-line audit pass.

## Pending / catch-up

Qt6 chip + settings header wiring, `.ts` catalogue entry
for the chip label, Filament skybox retirement in the
real renderer, base linux `.so` — all U-66. Camera-
bookmark still owed separately; Linux #549 remains
flag-blocked pending Joe and was not attempted.
