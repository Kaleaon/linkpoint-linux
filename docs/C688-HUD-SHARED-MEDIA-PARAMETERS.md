# C688 — HUD shared-media sheet (Linux parameters)

Mirror cycle 688. Apple 3a5bd0e2..4a64c8fb was a SwiftFormat
sweep only (1 commit, 13 files) — no genuine delta, so this
advances the c687 queued-parity head: HUD shared media.
Source: Android `SharedMediaLogic` in
`app/src/main/kotlin/app/linkpoint/viewer/ui/SharedMediaSheet.kt`
plus `ObjectMediaPlayback` perms/first-click/plugin rules in
`core/src/main/kotlin/app/linkpoint/core/scene/MediaPlayback.kt`
(head 9d5c8129). Linux had ObjectMedia fetch (c63) and
playback (c67) contracts but no sheet face-resolution /
control / URL-plugin policy.

## Decisions

- D-C688-1 face resolution: media faces in index order;
  picked media face wins, else first media face; linkset
  scan returns first member face in order; first-click
  opens only on the picked media face when focused, or
  `firstClickInteract` AND the shell setting both allow.
- D-C688-2 control: perms owner 0x01 / group 0x02 / anyone
  0x04 (default all 0x07); URL edit and Back/Forward/Home/
  Reload need controls STANDARD (0) AND permsControl;
  MINI (1) never edits; active URL is live impl URL when
  non-blank, else currentUrl, else homeUrl.
- D-C688-3 URL/plugin: typed URL trimmed, `https://`
  prepended when schemeless, blank refused; allowed
  schemes http/https/about:blank only; Content-Type
  normalization (HLS mpegurl → video/x-mpegurl, xhtml →
  text/html); extension fallback for http(s) only when
  the probe is unknown; plugin WEB/VIDEO/UNKNOWN.
- D-C688-4 consumer: navigate plans gated by controls +
  permsControl + whitelist + permsInteract, refusal
  reasons counted, status projection, teardown refuses.

## Linux parameters

- Header: `include/linkpoint_linux/HudSharedMediaPolicy.h`
  (Qt-free, namespace `linkpoint::hudsharedmedia`).
- Qt HUD pane object name `hud_shared_media_pane`; AT-SPI
  label via catalogue key `hud.shared_media`; status key
  `shell.media.shared_media_status`. Keyboard-first:
  Ctrl+L address, Alt+Left/Right history, F5 reload,
  Esc close. Resizable desktop pane, XDG session state
  only — nothing persists.
- Defects not copied: `data:`/`file:`/`javascript:` and
  other non-http(s) schemes refused in typed URLs (Android
  passes `data:` and any `://` scheme); `//host` →
  `https://host`; hostless `https://` refused; empty
  whitelist entry matches nothing; display-URL scheme
  strip is case-insensitive; playback-state text is
  catalogue keys, not English literals.

## Pending (labelled, not faked)

Qt6/moc HUD pane, QtWebEngine view, and the real base
`.so` media feed (U-66) are pending — no Qt/base `.so`
on this VM. arm64 full suite CI pending. This is
contract + consumer policy + harness.
