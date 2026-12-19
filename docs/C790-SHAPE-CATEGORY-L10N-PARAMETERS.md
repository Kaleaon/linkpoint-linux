# C790 — shape-editor category label l10n (Linux parameters)

Origin: Android `ffef99ec` "i18n(shape): localize shape-editor
category labels" + `037a55b8` Torso es/it cognate allowlist
(`119df818..037a55b8`, 2c/14f exact via PAT compare). Apple
`b4a4c629..fd97cbca` is 1c/9f test-import guards + dropping an
unwired key — platform-trivial, nothing to mirror.

Android exact: `shapeCategoryLabel` maps the 9 stable English
category ids (Body/Chin/Ears/Eyes/Head/Legs/Mouth/Nose/Torso) to
`settings_outfits_appearance_shape_category_<id>` in 11 locales;
unknown categories fall back to the category itself. Both hosts
(BodyShapeStudio, OutfitsAppearanceScreen) use it for category
chips `label (count)`, section titles, and the search-result
slider suffix `base (label)` shown only while a trimmed search
query is non-empty. Category keys, state, and testTags stay the
stable English ids. "Torso" is the genuine dictionary word in
es/it, allowlisted as passthrough for those two locales only.
The older `settings_outfits_appearance_shape_cat_*` keys are a
different surface and are not reused.

Linux translation (Qt6 desktop, mouse+keyboard, multi-window,
Filament Vulkan over base linuxX64/linuxArm64 C ABI):

- D-C790-1: exactly 9 KEYs under
  `settings_outfits_appearance_shape_category_`, KEY-only — no
  English label literal in the shell; 11 locales, unique keys;
  exact case-sensitive id match (no trim/case-fold); Torso
  cognate passthrough in es+it only, never blanket.
- D-C790-2: known id shows the caller-resolved text; an empty
  resolution (missing locale) shows the KEY itself, never
  silently English; unknown non-empty id shows the id itself
  (flagged unknown); empty id is invalid, never an empty row.
- D-C790-3: chip `label (count)` with negative count refused;
  section title `label (size)` in the BodyShape host, bare label
  in the Outfits host; search suffix only with a non-empty
  trimmed query. Stable ids never localize: chip objectNames
  `shape_cat_chip_<id>` / `appearance_shape_cat_chip_<id>`,
  section keys `shape_cat_<id>` / `appearance_cat_<slot>_<id>`.
- D-C790-4: Qt `objectName` + KEY only, polite AT-SPI, no focus
  steal, arrow-key tabs; counters per reason
  (ok/unknown/invalid); teardown clears and refuses.

Defects not copied: raw English category id as display label,
localizing state/testTag/section keys, English fallback masking
a missing locale, blanket Torso passthrough, negative-count
chip, search suffix with no search.

Pending (honest): Qt6/moc shape-editor mount + base .so shape
category feed U-66 contract-only; arm64 full suite CI pending;
#776 untouched. Queued: NoCapability cache-eviction, cubemap
GGX 526f6474, MCP clipboard l10n, Apple MCP modal 95451d90,
AccessibleTextField 35e24c51, Notecard CRLF db9c8a25,
stale-swimming 11fbea72, PiP l10n 6313d525, shape-persisted
325a6ca6.
