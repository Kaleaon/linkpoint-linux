# C525 — Camera-bookmark codec (mirror cycle 525)

Long-standing Linux catch-up, now landed. Spec:
macOS cycle 494 (`MIRROR-CYCLE-494.md` +
`MacCameraBookmark494.swift`) mirroring Android
PR #264 merge `8fe5468b` unified camera-bookmark
persistence; Android `CameraRig.kt`
CameraBookmark/CameraMode corroborates the model.
No prior Linux CameraBookmark /
`camera_bookmarks_v1` existed in src/include/
tools/docs (searched this cycle).

## Decisions (D-C525-1..7, in CameraBookmark.h)

1. Keys + precedence: load `camera_bookmarks_v1`
   first, legacy `phototools_camera_bookmarks_json`
   only when v1 absent/blank; save writes v1 only.
   Linux: QSettings (XDG config), same key names.
2. Caps + sanitize: max 50, name/id trimmed to 64,
   blank names dropped, missing id -> name with
   duplicate suffixing, yaw wrapped (-pi, pi],
   pitch [-1.42, 1.42], distance [1.2, 64],
   fovDegrees [10, 150] default 60 (legacy `fov`
   accepted), rollDegrees [-180, 180], mode by
   wire name (unknown -> ORBIT), focusTarget /
   freeOffset clamped +/-4096 per axis.
3. Codec: encode sanitized JSON array (sorted
   keys, focusTarget omitted when absent); decode
   bare array or `{"items":[...]}` wrapper,
   malformed/blank/non-finite -> empty/skipped.
4. Store plan: pure loadRaw precedence; savePlan
   writes v1 and clears legacy.
5. Linux panel: docked Qt6 Photo Tools panel,
   QListWidget mouse selection, context-menu +
   Delete-key removal, count vs cap, empty state.
   Save-current/apply disabled honestly — live rig
   capture/apply waits on base camera seam U-66;
   stored bookmarks load for real.
6. Labels: Follow / Mouselook / Free Orbit /
   Camera Pan; row mode · distance m · FOV · roll.
7. Hardening: filter-then-cap, encode sanitizes
   non-finite, duplicate-id dedupe, JSON escaping,
   bounded parser (1 MiB / depth 32).

## Defects not copied

Encode cap-before-filter wasting slots; encode
writing non-finite verbatim; save never clearing
legacy (stale resurrection); missing-id non-unique
fallback (kept for wire compat, deduped). PR body
DEFAULT_FOV_DEGREES/clampRollDegrees claim absent
at 8fe5468b — mirrored as actually present.

## Verification

camera_bookmark_harness 72/72 [ok] ASan+UBSan,
build_manifest +7, version_metadata 122, zero
warnings; total 48276 [ok]/247 exact delta
(48197+72+7). Qt6 panel/QSettings + base linux
.so + live rig (U-66) pending, contract-only
labelled. Camera-bookmark Linux leg CLOSED.
