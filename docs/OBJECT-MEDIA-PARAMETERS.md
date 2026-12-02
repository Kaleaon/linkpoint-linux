# ObjectMedia / per-face media — Linux parameters

Phase 5 ObjectMedia producer, mirrored in cycle 63 from
Linkpoint-Android remote main `c36b5ac6` (sessions 265/266).
Source of truth: `core/scene/ObjectMedia.kt`,
`core/scene/Objects.kt` (`SimObject.mediaVersion` /
`.mediaTextureIds`), `core/scene/ObjectDecoder.kt` (full +
compressed MediaURL capture), `core/net/Caps.kt`
(`WANTED += "ObjectMedia"`), `core/scene/SceneStore.kt`
(`applyObjectMedia` + pending cache),
`core/ViewerSession.kt` (`checkObjectMedia` /
`fetchObjectMedia`), `ObjectMediaTest` 13/13. Design §6.
C ABI contract: `include/linkpoint_base.h`, section
"Per-face media / ObjectMedia (Phase 5, design §6)" — 12 counted
session verbs, PROPOSED-ONLY (freeze 329 -> 341 standalone /
339 -> 351 standing order). Harness:
`tools/object_media_harness.cpp` (62 stub checks).

## 1. The spec fact (do not re-decide)

There is NO ObjectMedia UDP message (pinned `cf58687`).
ObjectMedia is an HTTP capability (`LLObjectMediaDataClient`):
the simulator announces a new media version in the ObjectUpdate
MediaURL field — the string `x-mv:<10-digit version>/<update
uuid>` — and the viewer pulls the cap, POSTing `{object_id,
media_version}` (LLSD-XML) and receiving `{object_media_data:
[LLMediaEntry, ...], media_version}`. One entry per face, in
texture-index order; a null entry means that face has no media.
OpenSim's MoapModule serves the same cap. The viewer never
receives media data unsolicited.

## 2. The data

- `LpMediaVersion` — the parsed `x-mv:` string: `version`
  (int64 counter) + `update_id` (UUID text). Parse rejects
  NULL, empty, wrong prefix, missing slash, non-numeric version,
  malformed UUID, empty version field — the exact reject set of
  `ObjectMediaTest.parseMediaVersionRejectsGarbage`. A negative
  version parses (Kotlin `toLongOrNull` accepts the sign); the
  harness pins that fidelity, it is not a feature.
- `LpMediaEntry` — mirrors `LLMediaEntry`
  (`llmediaentry.cpp:36-54` keys): `home_url`, `current_url`,
  `auto_loop`, `auto_play`, `auto_scale`, `auto_zoom`,
  `controls` (0 STANDARD, 1 MINI), `width_px`, `height_px`,
  `alt_image_enable`, `first_click_interact`, `whitelist_enable`,
  `whitelist` (read via `lp_media_whitelist_count` /
  `lp_media_whitelist_at`), `perms_interact`, `perms_control`.
  There is NO MediaType field (that exists only in parcel
  media). Missing keys are the viewer defaults (empty strings,
  false, 0) — EXCEPT `perms_interact` / `perms_control`, which
  default to PERM_ALL (0x7): the viewer's `LLMediaEntry` ctor
  sets `mPermsInteract` / `mPermsControl` to PERM_ALL and the
  trunk's `parseEntry` reads them with `intOr(..., PERM_ALL)`, so
  a fresh entry allows everyone until the sim says otherwise. A
  missing perms key is NEVER 0 (PERM_NONE). A `media_type` key,
  if present, is ignored.
- `LpMediaEntry` has no whitelist array: the whitelist is read
  through indexed getters so no shell-side truncation cap is
  baked into the entry struct.
- The media texture id is NOT server-supplied:
  `LLMediaEntry::getMediaID` lazily generates a viewer-local
  random UUID, used as the key for the media texture the plugin
  writes frames into. The base generates it once per (object,
  face) and keeps it stable across re-fetches
  (`lp_media_next_texture_ids`): a face with media keeps its
  previous non-null id; a face gaining media gets a fresh id; a
  face with no media gets the null id
  (`00000000-0000-0000-0000-000000000000`). No asset fetch ever
  runs for a media texture id.

## 3. The application rule

`LLVOVolume::updateObjectMediaData`: apply a fetched version
only when it is strictly newer than the last one fetched
(`lp_media_is_newer_version`). An equal version is a
re-delivery, not an update. A cap response that arrives before
its object is known is cached as pending
(`lp_media_has_pending`) and applied when the Full update
arrives ONLY when its version matches the one the Full update
carries; a newer (or absent) version on arrival drops the
pending entry.

Fetch discipline (`ViewerSession.checkObjectMedia` /
`fetchObjectMedia`): after an object batch lands, fetch the
ObjectMedia cap for every object whose media version is newer
than the last one fetched — at most 8 fetches per batch
(`LP_MEDIA_MAX_FETCHES_PER_SYNC`), skipping objects already
fetching or inside their 30 s failure cooldown
(`LP_MEDIA_FETCH_COOLDOWN_MS`). A non-OK cap answer starts the
cooldown for that object. All fetch state (last-fetched
versions, cooldowns, in-flight jobs, pending cache) is cleared
on region change (`lp_media_clear_on_region_change`).

## 4. Qt 6 consumption (specified, not built)

- **Object inspector / media face list:** when an object is
  selected, list its faces with media: `home_url` /
  `current_url`, `width_px` × `height_px`, controls
  (STANDARD/MINI), `auto_play` / `auto_loop`, whitelist
  (read-only view). Faces with no media show the null id and no
  entry. Keyboard-first: Tab moves between faces, Enter opens
  the current URL in the system browser, Esc closes the panel.
- **3D view:** the per-face media texture id feeds the Filament
  material bind — the media texture replaces ONLY the base
  colour and emissive channels (the resolved design §6 rule;
  normal and metallic-roughness have no media branch). The
  renderer owns the texture; the shell's observable end is the
  per-face id list from `lp_media_texture_ids_for`. Playback —
  video frame updates into the texture — is NOT part of this
  surface (session 267's in-flight Android chunk); do not build
  a player here.
- **No persistence:** media state is session-only. Nothing is
  written under `~/.config/linkpoint/` for ObjectMedia — the
  version string lives on the object, the entries live in the
  scene store, and both die with the region. No per-account file.
- **No media UI chrome beyond the inspector:** no separate
  media floater, no whitelist editor (the whitelist is
  read-only data on the entry), no controls widget (the
  controls value is reported, not driven, until playback
  lands).

## 5. Decisions

- D-OM-L1 — The C ABI surface exposes the producer only
  (parse / newer-rule / texture-id rule / apply / getters /
  check / fetch / region-clear). Playback stays out until the
  Android playback chunk lands and is mirrored.
- D-OM-L2 — The whitelist is read through indexed getters,
  not embedded in `LpMediaEntry`, so no truncation cap is
  baked into the struct.
- D-OM-L3 — `lp_media_next_texture_ids` takes the fresh ids
  from the caller instead of minting them, so the pure helper
  stays deterministic and the harness can pin the
  keep-or-replace rule exactly. The base mints the ids
  (`UUID.randomUUID()`).
- D-OM-L4 — Media state is session-only; no XDG file, no
  per-account persistence (contrast U-56/U-57, which persist).
- D-OM-L5 — The negative-version parse is pinned as Kotlin
  fidelity (`toLongOrNull` accepts the sign), not as a
  supported input — the simulator never sends one.

## 6. Gaps

- G-OM-L1 — No live leg yet: cap fetch against the local
  OpenSim MoapModule is unattempted (needs the `.so` + a live
  session).
- G-OM-L2 — The pending-cache apply on Full arrival is pinned
  by the Android test only; the Linux harness checks the
  apply verb's honest failure, not the cache behaviour.
- G-OM-L3 — Playback (frame updates into the texture) is
  session 267's in-flight Android chunk; the Linux playback
  surface does not exist yet.
- G-OM-L4 — The 8/batch cap and 30 s cooldown are constants
  in the contract; no harness can observe the batching or the
  cooldown timing without a live session.
- G-OM-L5 — Failed-map retry has no back-off (inherited from
  the Android producer; the core retries after the cooldown
  with no escalation).

## 7. Live legs (owed, need the `.so` + a live session)

- L1 — ObjectMedia cap fetch against the local OpenSim
  (http://127.0.0.1:9000/): an object with a media URL
  returns per-face entries; the `x-mv:` version is the trigger.
- L2 — Pending cache: a cap response arriving before the
  object applies on Full arrival when the version matches, and
  is dropped on a newer (or absent) version.
- L3 — Re-fetch stability: the per-face media texture ids do
  not churn across re-fetches; a face gaining media gets a
  fresh id, a face losing media drops to null.
- L4 — Fetch discipline: at most 8 fetches per batch; a failed
  fetch cools down for 30 s; region change clears all fetch
  state.
- L5 — Filament bind: the media texture replaces base colour
  and emissive only, on the faces that have media.

## 8. Not verified (pending, labelled in code and docs)

- Qt 6 build (no Qt 6 on VM).
- Base `.so` link (no C ABI export yet — the header remains
  a documented target contract; this section adds +12 counted
  session verbs — the freeze moves 329 -> 341 standalone /
  339 -> 351 standing order, PROPOSED-ONLY until the C-ABI
  claim freezes it; the pure helpers compute for real).
- Live ObjectMedia legs (see §7) wait on the `.so` + a live
  session + the Filament 3D view; the inspector face list,
  URL display, whitelist view, and per-face media texture
  wiring are specified, not built.
- Disk: 52 GB free at cycle start — BELOW the 55 GB floor.
  Nothing was downloaded this cycle; source-only work,
  /tmp harness binaries removed.
- Base-seed untouched.
