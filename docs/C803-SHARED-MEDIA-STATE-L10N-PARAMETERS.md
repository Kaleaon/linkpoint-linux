# C803 — shared-media playback state + detail l10n (Linux parameters)

Origin: Android `994c3802` "i18n(media): localize shared-media
playback state and detail rows" (exact read via gh.py, 14f).
Android exact: the media badge and `ObjectDetailsSummary` showed
hardcoded English playback states via `formatPlaybackState` plus
"Media Face" / "Media URL" / "Home URL" / "Media State" detail
labels. A `playbackStateLabelRes` seam now maps
LOADING/PLAYING/PAUSED/STOPPED and IDLE-or-null to five new
`world_shared_media_state_*` keys; three new `detail_*` keys join
them (8 new keys x11 locales, sorted in strings_world.xml),
reusing existing `world_shared_media_url_label` for the Media URL
row and `world_shared_media_face_chip` (`%1$d`) for the face
value; blank current/home URLs show an em dash.

Linux gap grep-verified: none of the 8 new keys, nor the 2 reused
keys, existed in the tree.

Linux translation (Qt6 desktop, mouse+keyboard, multi-window,
Filament Vulkan over base linuxX64/linuxArm64 C ABI; banner and
object-details panel are Qt widgets with AT-SPI state):

- D-C803-1: exactly 10 keys — 8 new x11 (`detail_face`,
  `detail_home_url`, `detail_state`, `state_idle/loading/paused/
  playing/stopped`) plus reused `face_chip` and `url_label` —
  KEY-only, sorted; zero format args except `face_chip` with
  `%1$d` exactly once; no English literal in the shell.
- D-C803-2: each state maps to its own key; absent state (null
  impl) maps to idle exactly as Android; an unknown state code is
  invalid, never silently idle. Banner badge and detail-row state
  resolve the SAME key.
- D-C803-3: detail rows in Android order — face (`detail_face`,
  `face_chip` value, face index >= 0), media URL (`url_label`,
  current URL verbatim or em dash when blank), home URL
  (`detail_home_url`, verbatim or em dash), state
  (`detail_state`, state key). URLs are values only: never
  localized, never in the AT-SPI announcement. Caller-resolved
  text verbatim when non-blank; missing locale shows the KEY.
- D-C803-4: stable Qt `objectName`s per row (never localized),
  polite AT-SPI, no focus steal on state change; counters per
  state plus rows/unknown/invalid; teardown clears and refuses.

Defects not copied: hardcoded English state/labels; English
formatter as displayed label; banner/detail divergence; English
masking a missing locale; unknown state as idle; negative face
index; `face_chip` placeholder drop/dup; URL in announcement;
localized objectNames; focus steal.

Pending (honest): Qt6/moc banner + details mount + base .so media
feed U-66 contract-only; arm64 full suite CI pending; #776
untouched; c798–c803 build_manifest checks + cumulative counts
deferred above the disk floor. Queued: object-detail 45b1ac40
(19 keys x11), NoCapability cache-eviction, cubemap GGX 526f6474,
MCP clipboard l10n, chat-translation c6060582, EEP gate 678987b5.
