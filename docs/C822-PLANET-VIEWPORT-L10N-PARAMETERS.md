# C822 — Planet viewport l10n parameters (Linux)

Origin: Android `c2bf41dc` "i18n(planet): localize planet viewport
TalkBack description" (newest `31194639..c2bf41dc`; AO per-slot
cycling, GLES low-memory and benchmark facets in the same range are
queued, not duplicated here). `PlanetScreen` fed its semantics
content description from a hardcoded English helper
("3D planet viewport[: name]") while the pads/fly state around it
were localized. Android added
`planet_viewport_content_description[_named]` (2 keys x11 locales,
catalogue order) and a `viewportContentDescriptionRes` selector:
named resource iff the trimmed planet name is non-empty, resolved
with the trimmed name as `%1$s`; the unnamed resource has no
placeholder and ignores the extra argument. English values are
byte-identical; the English helper stays the pure-JVM test seam.

Linux gap was grep-verified: no `planet_viewport` key in the tree.
Policy: `include/linkpoint_linux/PlanetViewportL10nPolicy.h`,
decisions D-C822-1..4 in its header.

## Linux parameters (translation, not copy)

- Qt6 desktop, mouse+keyboard, multi-window; Filament on Vulkan
  over the linkpoint-base linuxX64/linuxArm64 C ABI.
- `accessibleName` via AT-SPI on the planet viewport widget under
  the stable, unlocalized objectName `planet_viewport`; no
  TalkBack/Compose parameter is copied.
- Not a live region: viewport identity is static; readout changes
  announce through their own surfaces. No extra focus, no layout
  change.
- Selection verbatim from Android: trimmed name non-empty ->
  named key with the trimmed name substituted exactly once
  (single pass, a `%1$s`-bearing name is data); blank name ->
  unnamed key, name argument ignored whole. Resolved fresh per
  mount/locale/name change.
- Catalogue: unnamed template carries no conversion; named
  carries exactly one `%1$s` and no other `%`. Malformed
  templates are invalid, never half-substituted.
- Missing/blank locale shows the KEY itself, never the English
  helper value (no English masking).

Locales (x11): en, ar, de, es, fr, it, ja, ko, pt-rBR, ru,
zh-rCN — values as landed on Android, e.g. en "3D planet
viewport" / "3D planet viewport: %1$s", fr "Vue de la planète
3D : %1$s", zh-rCN "3D 星球视口：%1$s".

## Verification / pending

Light only (disk 56G, barely above the 55G floor): strict
`-Werror` ASan+UBSan policy replica and `g++ -fsyntax-only` on
the stub TU. Full ctest and the build-manifest/count bump are
deferred (README stays c797 328/76100; c798-c822 manifest
catch-up queued). Qt6/moc planet-viewport mount + base `.so`
feed (U-66) pending; arm64 CI pending; #776 untouched.
