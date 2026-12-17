# C721 — Camera bookmark boolean decode (Linux parameters)

Mirror cycle 721. Android `d7ca4d1f` is a Gradle
cache/parallel merge — build-internal, no user contract.
Apple `4ff20a39` (session 1466): camera bookmark decode
treats JSON booleans as absent, not 1.0.

## What changed upstream

`CameraBookmarkPolicy.finiteFloat` read numeric fields via
`NSNumber.floatValue`; JSON booleans bridge to `NSNumber`,
so `true` yaw/pitch/distance kept a malformed bookmark
alive with invented pose values, `true` fovDegrees clamped
to the 10° minimum instead of falling back to the legacy
`fov` key / 60° default, `false` rollDegrees read as a
genuine 0, and a boolean focusTarget/freeOffset component
invented a 1 m offset. Fix: booleans are absent (CF type
identity); genuine 0/1 numbers, clamps, and non-finite
rejection unchanged.

## Linux translation (Qt 6 desktop parameters)

- The c525 codec parser already separates Bool from Num;
  this policy is the explicit consumer contract so the Qt
  mount cannot lose the distinction through
  `QJsonValue`/`QVariant` coercion. At mount (U-66):
  check `QJsonValue::isBool()` / `isDouble()` type first,
  never `toDouble()` a boolean. `fromQtJsonType` pins the
  QJsonValue::Type order for the harness model.
- Field-role decisions: boolean required field
  (yaw/pitch/distance) skips the bookmark; boolean
  fovDegrees falls back to legacy `fov`, else 60°;
  boolean rollDegrees falls back to 0; a boolean vector
  component drops the whole vector (focusTarget absent,
  freeOffset zero). Genuine 0/1 numbers count and clamp
  exactly as before (distance 1 → 1.2 m, fov 1 → 10°).
- Audit: payload scan counts booleans by role
  (required/optional/vector) and genuine 0/1 numbers,
  exposed via the status object
  `camera_bookmark_bool_decode_status`
  (`shell.camera.camera_bookmark_bool_decode_status`) so
  corrupt QSettings (XDG config) payloads are diagnosable
  instead of silently inventing poses. AT-SPI row summary
  only ever shows kept bookmarks.

## Decisions

- D-C721-1 value-kind classification (type first; only a
  finite Number yields a float).
- D-C721-2 field-role decision table.
- D-C721-3 payload audit over the c525 codec (Apple
  vectors exact: 3 entries, 2 kept, bool 1/2/2, genuine 9).
- D-C721-4 consumer counters/status/teardown.

## Pending

Qt6/moc QJson mount in the Photo Tools dock + base .so
camera seam U-66 contract-only; arm64 full suite CI
pending; #776 untouched. Queued: Apple Destination Guide
feed hardening, Android LocaleFormatters/theme parity.
