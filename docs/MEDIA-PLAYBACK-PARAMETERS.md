# ObjectMedia playback — Linux parameters

Phase 5 ObjectMedia playback, mirrored in cycle 67 from
Linkpoint-Android remote main `5c7f4e60` (sessions 267/268/269,
COMPLETE ~07:40 CST Dec 2, 2026; local `36ff396`, tree
`62bbec66`). Source of truth: `core/scene/MediaPlayback.kt`
(`ObjectMediaPlayback` pure resolver + `MediaImplState` machine
+ `MediaFrame` / `MediaFrameEvent`), `core/scene/Objects.kt:99`
(`SimObject.mediaEntries` parallel to `mediaTextureIds`),
`core/net/Caps.kt:12` (`WANTED += "ObjectMediaNavigate"`),
`core/ViewerSession.kt:255,304-417` (impl registry + frame queue
+ play/pause/stop/seek/navigate + `onMediaLocationChanged` +
`postMediaNavigate` + `startObjectMedia` on fetch + prune on
batch + clear on connect/region-switch),
`app/.../world/GpuTextures.kt:45-59,66,80-140,171-172` (media
registry), `app/.../world/WorldRenderer.kt:346` (per-frame drain),
`app/.../viewer/data/Prefs.kt:74-81`
(`mediaAutoPlayEnable` + `mediaTentativeAutoPlay`, both default
true). Design §6. C ABI contract:
`include/linkpoint_base.h`, section "ObjectMedia playback
(Phase 5, design §6)" — 17 counted session verbs,
PROPOSED-ONLY (freeze 341 -> 358 standalone / 351 -> 368
standing order). Harness: `tools/media_playback_harness.cpp`
(102 stub checks). The producer surface (the `x-mv:` fetch) is
cycle 63 — see `docs/OBJECT-MEDIA-PARAMETERS.md`.

## 1. The spec facts (do not re-decide)

- One impl per (object, face): `LLViewerMedia::newMediaImpl`
  (`llviewermedia.cpp:274`) creates it, `addMediaImpl`
  (`llvovolume.cpp:3008`) attaches it to the face; a navigate
  reuses the existing impl, it is NOT removed and the texture
  is NOT cleared.
- Frames arrive on the idle tick (`onIdle` `:634` →
  `updateMedia` `:640` → every impl's `update()` `:2925`);
  uploads are DIRTY-RECT only (`preMediaTexUpdate` `:3057` →
  `doMediaTexUpdate` `:3107`, plugin shared memory, no copy).
  The texture is created empty, then cleared to the background
  colour on the first valid update (`updateMediaImage` `:3150`);
  the face is only switched to the media texture by
  `setPlaying(true)` — before the first frame it shows its own
  diffuse texture (`switchTexture`,
  `llviewertexture.cpp:3571`).
- `play` (`:2058`) inits the source if null, loads the URI and
  starts; `stop` (`:2078`) stops the plugin only (the source is
  kept); `pause`/`start`/`seek` (`:2088/:2101/:2114`) save the
  previous state/time when there is no source yet, and `loadURI`
  resumes it.
- Auto-play is a three-way AND (`isAutoPlayable` `:4091–4096`):
  the entry's `auto_play` AND `ParcelMediaAutoPlayEnable != 0`
  AND `MediaTentativeAutoPlay != 0` (settings.xml defaults:
  both 1). The entry's flag alone never starts playback.
- Texture size: entry w/h are U16, MAX 2048
  (`llmediaentry.h:187–188`) enforced by REJECTION, not
  clamping (`setWidthPixels` `:570–576` returns
  `LSL_STATUS_BOUNDS_ERROR` and the entry keeps its previous
  value); the GL texture is always power-of-two
  (`getTextureWidth/Height` return nextPowerOf2,
  `llpluginclassmedia.cpp:297/:302`); LOW/SLIDESHOW priority
  halves until ≤ 256; the texture is re-created only when
  `mNeedsNewTexture` is set or the plugin's used size changed
  (`updateMediaImage` `:3150`).
- Navigation posts to the ObjectMediaNavigate cap with exactly
  `{object_id, current_url, texture_index}` — NO verb field
  (`llmediadataclient.cpp:1049`); it is blocked when the URL
  fails the whitelist or the actor lacks MEDIA_PERM_INTERACT
  (`mediaNavigated`, `llvovolume.cpp:2835`), and a blocked
  navigation bounces back to the current URL, else the home
  URL, else fails + unloads.
- One plugin API for everything: `LLPluginClassMedia`;
  text/html → media_plugin_cef, video/audio (glob) →
  media_plugin_libvlc (`mime_types.xml`); there is NO separate
  video-only path.
- PERM_NONE 0x0 / OWNER 0x1 / GROUP 0x2 / ANYONE 0x4 / ALL 0x7
  (`llmediaentry.h:326-336`).
- The viewer recreates the texture per update (a
  Windows/Nvidia quirk) — the trunk does NOT copy that, and
  neither does this shell: register once, dirty-rect upload
  after.
- `alt_image_enable` has NO playback fallback: the face keeps
  its diffuse texture until `setPlaying` — there is nothing to
  call, and no symbol for it exists.
- Plugin idle is per-frame with priority throttling. The
  Linux shell's per-frame loop is the drain (see §3), not a
  base call.

## 2. The data

- `LpMediaPlaybackState` — IDLE / LOADING / PLAYING / PAUSED /
  STOPPED (the viewer's `MEDIA_*` states). `play` moves an impl
  to PLAYING unconditionally (and marks it sourced);
  `pause`/`start` with no source only remember the state
  (`previous_state`); `stop` stops the plugin only — the source
  is kept; `seek` remembers the time whether or not a source
  exists yet. The first frame moves a LOADING impl to PLAYING.
- `LpMediaImplState` — one (object, face): `object_id`,
  `face_index`, viewer-local `media_texture_id`, `home_url`,
  `current_url` (empty before the first navigate), `state`,
  `previous_state` + `has_previous_state`, `previous_time`,
  `auto_loop`, `width_px` / `height_px` (entry values),
  `texture_width` / `texture_height` (resolved PoT GL size),
  `plugin`, `has_source`, `needs_new_texture`,
  `focused` (first-click focus), `failed`, `background_color_argb`
  (default white `0xFFFFFFFF` — the colour the texture is cleared
  to on (re)creation).
- `LpMediaFrame` — one decoded frame: full GL texture size +
  dirty rect (`dirty_x/y/w/h`) + `rgba` (`dirty_w * dirty_h * 4`
  bytes, row-major RGBA8, top-left origin). Valid when the rect
  sits inside the texture and the byte count matches
  (`lp_media_frame_is_valid`). FLAG: the V orientation of the
  rect (whether `dirty_y` counts from the top, as the plugin
  reports it, or the bottom) is NOT pinned at `cf58687` — the
  trunk passes the rect through unchanged and a device run must
  confirm which edge is up. The shell must not flip it on a
  guess.
- `LpMediaFrameEvent` — one queued frame: `object_id` +
  `face_index` + frame. The queue is bounded at 256
  (`LP_MEDIA_MAX_FRAMES_QUEUED`) and drops the oldest when full.
- `LpMediaTexture` — one registered media texture: opaque
  renderer `handle` (0 = none) + `width` / `height`. The shell
  never interprets the handle; it passes it back to the material
  bind.
- `LpMediaAutoplaySettings` — `parcel_auto_play_enable` +
  `tentative_auto_play`, BOTH default true. Persisted in
  `~/.config/linkpoint/` (XDG) on the Linux shell, never beside
  the binary.
- `LpMediaPlugin` — WEB (text/html → CEF) / VIDEO (video/audio
  glob → libvlc) / UNKNOWN (undiscovered or unmapped). The
  "image" widgetset's impl is NOT pinned at `cf58687`, so image
  (glob) resolves UNKNOWN, not guessed.
- `LpMediaNavigateResult` — ALLOWED / BOUNCE_BACK (the bounce
  URL rides in the out buffer) / FAILED (nothing to bounce to —
  the impl failed + unloaded, or no impl / no entry / base not
  linked).

## 3. Qt 6 consumption (specified, not built)

- Per-frame loop (WorldRenderer order, `WorldRenderer.kt:346`):
  `lp_media_prune(now_ms)` FIRST, then drain
  `lp_media_drain_frames` and upload each dirty rect via
  `lp_media_register_frame`, then `lp_media_mark_texture_created`
  after a (re)creation. The drain runs once per frame after
  `beginFrame`; the `rgba` pointers inside drained frames are
  base-owned and valid only until the next drain — upload (or
  copy) them before draining again.
- Material bind: `lp_media_get_texture(media_texture_id)`
  media-first — when it reports a registered texture, the face
  binds the media texture (base colour + emissive only, per the
  cycle-63 bind rule); when it reports none, the face keeps its
  diffuse texture. That is the `setPlaying` gate: a face shows
  its diffuse texture until its first frame lands.
- Texture registration: on the first frame for a media texture
  id (or when `needs_new_texture` is set) the texture is
  registered and filled with the impl's `background_color_argb`
  first, then the dirty rect is uploaded. Later frames upload
  the dirty rect only. The texture is NOT recreated per update.
- Playback controls (media face selected / media floater):
  play / pause / stop / seek / navigate call
  `lp_media_play` / `lp_media_pause` / `lp_media_stop` /
  `lp_media_seek` / `lp_media_navigate`. `navigate` resolves
  the plugin from the Content-Type when the HEAD probe has
  already run (NULL while undiscovered) — http/https with no
  type stays UNKNOWN until the probe runs. Navigation does NOT
  post the cap directly; the cap is posted when the plugin
  reports a location change (`lp_media_on_location_changed`),
  which is when the viewer posts it.
- Location change (plugin-reported): `lp_media_on_location_changed`
  with the picking UI's `is_owner` / `is_group_member`
  (SimObject carries no owner id yet). ALLOWED → the cap POST
  is made and the server reply is applied via the normal
  ObjectMedia path. BOUNCE_BACK → the shell navigates the
  decoder back to the returned URL. FAILED → the impl failed
  and unloaded; the face falls back to its diffuse texture.
- Autoplay: the entry's `auto_play` AND both settings must be
  on for a new impl to navigate on arrival
  (`lp_media_playback_is_auto_playable`); an already-loaded impl
  navigates only when the effective URL changed; an update from
  this viewer itself never navigates
  (`lp_media_playback_should_navigate`). The two settings are
  exposed in Settings (parcel media autoplay + tentative
  autoplay), persisted per §2, both default ON.
- First click: a focused face gets the mouseDown straight
  through; an unfocused face's first click only focuses it, and
  delivers the mouseDown only when the entry's
  `first_click_interact` AND the shell's setting/relationship
  verdict both allow it (`lp_media_playback_first_click_interact`
  — the shell supplies `setting_allows`, which already excludes
  the moap flag). Keyboard-first: Tab/Enter/Esc reach the media
  controls; the media face is focusable like any other face.
- Impl lifecycle: impls start on fetch
  (`lp_media_start_on_fetch`, normally triggered from within
  `lp_media_apply` / `lp_media_fetch`); faces whose entry went
  empty lose their impl; impls for objects that left the region
  are pruned on batch. The whole playback state clears on
  connect / region-switch with the rest of the session state.
- The decoder seam: frames arrive at `lp_media_submit_frame`
  as RGBA + dirty rect. NO decoder symbol exists yet (no
  CEF/libvlc plugin in the trunk) — the resolver + registry +
  controls are the seam a decoder plugs into, and the future
  decoder polls `lp_media_impl_for`. Do not build a decoder
  here; do not invent one in the shell.

## 4. Decisions (D-MP-*)

- D-MP-L1 — No per-update texture recreate. The viewer does
  it (Windows/Nvidia quirk); the trunk does not copy it, and
  the Linux shell registers once and dirty-rect uploads after.
- D-MP-L2 — No `alt_image_enable` fallback. The face keeps its
  diffuse texture until the first frame; there is no symbol and
  no shell-side fallback image.
- D-MP-L3 — Default texture size 1024 is the trunk's choice,
  flagged in the header, NOT presented as the viewer's — the
  viewer's default size value was not pinned at `cf58687`.
- D-MP-L4 — Dirty-rect V orientation is passed through
  unchanged (not flipped on a guess); a device run must confirm
  which edge is up.
- D-MP-L5 — Failed navigates keep the current entry with no
  retry and no back-off — the trunk has none, so the shell adds
  none.
- D-MP-L6 — `lp_media_post_navigate` and
  `lp_media_start_on_fetch` are declared for shells that drive
  the cap / start impls directly, but the normal paths are
  `lp_media_on_location_changed` (which posts from within when
  allowed) and `lp_media_apply` / `lp_media_fetch` (which start
  impls from within). The shell calls the direct verbs only
  when it applied entries through another path.
- D-MP-L7 — Image (glob) resolves UNKNOWN, not guessed — the
  "image" widgetset's impl is not pinned at `cf58687`.

## 5. Gaps (G-MP-*)

- G-MP-L1 — No actual video decoding yet: frames arrive through
  the queue from the plugin layer, and the CEF/libvlc plugin is
  not in the trunk.
- G-MP-L2 — On-screen look unverified (no device); live OpenSim
  proof unattempted.
- G-MP-L3 — Failed-map retry has no back-off (see D-MP-L5).
- G-MP-L4 — Dirty-rect V orientation unpinned (see D-MP-L4).
- G-MP-L5 — The viewer's default texture size value is not
  pinned (see D-MP-L3); 1024 is the trunk's choice.

## 6. Live legs (not claimed — wait on the .so + a live session + a decoder)

- L1 Frame upload: a decoded frame lands in the Filament media
  texture (background-colour fill on first frame, dirty-rect
  uploads after, no per-update recreate).
- L2 Per-frame drain: prune-then-drain order, 256-frame bound
  with drop-oldest, `rgba` lifetime respected.
- L3 Controls: play / pause / stop / seek / navigate against
  the local OpenSim MoapModule, incl. pause-without-source
  remembering the state.
- L4 Navigate cap: `ObjectMediaNavigate` POST
  `{object_id, current_url, texture_index}` (no verb field),
  whitelist block → bounce-back to current, else home, else
  fail + unload.
- L5 Autoplay: the three-way AND, both settings default ON,
  settings round-trip through XDG config.
- L6 Prune: media textures idle past 30 s are dropped.
- L7 First click: focused vs unfocused delivery, flag +
  setting verdict.
All seven wait on the `.so` + a live session (+ Qt 6 for the
controls/floater legs, + the decoder for any real frame).
