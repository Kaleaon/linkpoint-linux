# C846 — UUID clip labels + classified fallback title l10n (Linux parameters)

Origin: Android `4474993e` "feat(i18n): localized UUID
clip labels and classified-ad fallback title" (queued
from c845; newest Android `1436e802..b743a60d` / Apple
`a5242499..b05127d1` enumeration remains queued, not
claimed mirrored). Upload-receipt clip was labelled
"Asset UUID", profile clip "Resident UUID", blank-title
classified fell back to English "Classified Ad".

Linux gap was grep-verified: none of the three keys in
this tree.

Policy: `include/linkpoint_linux/UuidClipClassifiedTitleL10nPolicy.h`,
`linkpoint::uuidclipclassified`, decisions D-C846-1..4.
ABI + stub: `lp_c846_uuidclipclassified_*`.

## D-C846-1 — Asset clip

Label is caller-resolved reused key
`inventory_properties_asset_uuid` (no new key); payload
UUID verbatim, refused whole if not canonical
8-4-4-4-12 hex form.

## D-C846-2 — Resident clip

Label is caller-resolved new key
`social_profile_resident_uuid_clip_label` (x11 locales,
sorted, English seam "Resident UUID" byte-identical);
same verbatim-payload rule; labels never substitute.

## D-C846-3 — Classified title

Input trimmed; non-blank trimmed title preserved
verbatim; blank renders caller-resolved new key
`social_profile_classified_ad_default_title` (x11,
sorted, English seam "Classified Ad" byte-identical).

## D-C846-4 — Consumer / fallback

Qt6 QClipboard plain-text clip label, profile dialog +
classifieds list; stable objectNames `asset_uuid_copy` /
`resident_uuid_copy` / `classified_title`, AT-SPI polite
announcement. Blank/`%`-bearing label or unknown locale
shows the KEY itself, never English. Counters
asset/resident/default/preserved/key-shown/refusals;
teardown refuses further work.

## Pending

Qt6/moc clipboard + profile/classifieds mount and base
.so feed (U-66) remain contract-only; arm64 CI pending;
#776 untouched; parked D774+ design chain untouched.
Full ctest / build_manifest deferred (c798-c846 manifest
catch-up queued) — light verification only.
