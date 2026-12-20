# C797 — Grid splash + web preview error l10n (Linux parameters)

Mirror cycle 797. Origin: Android `5769905c`
"i18n(shell): localize grid splash and web preview
errors" (76a68c84..3c8dba0b = 63c/124f exact via PAT
compare; this is the bounded genuine user-facing
delta picked from that range).

## What Android did

`GridSplashPanel` surfaced seven hardcoded English
messages — live grid status load failure, browser
launch failures, and the SLurl web preview
unavailable / load / HTTP / renderer-closed errors —
and `NotificationCenterUi` repeated the two browser
launch failures. They now come from six new
`shell_grid_splash_*` / `shell_slurl_webview_*` keys
in all 11 locales (en, ar, de, es, fr, it, ja, ko,
pt-rBR, ru, zh-rCN; sorted, strings_shell), reusing
the existing `world_shared_media_error_no_browser`
key for the identical no-browser message. Exception
messages are still preferred where they were before,
and the HTTP status code rides `%1$d`.

## Linux translation (Qt6 desktop parameters)

- Multi-window desktop shell (mouse + keyboard):
  grid-splash window + embedded web-preview pane
  (QWebEngine-class; renderer-closed is its
  render-process-gone signal), external-browser
  launch via QDesktopServices-class handoff, AT-SPI
  polite announcement, no focus steal. Filament/
  Vulkan and the base linuxX64/linuxArm64 C ABI are
  untouched — a shell error-label contract.
- D-C797-1 catalogue: exactly 7 keys (6 new + 1
  reused no-browser), KEY-only, 11 locales, unique;
  only the HTTP key takes one `%1$d` argument;
  stable objectNames `grid_splash_error_*` never
  localize.
- D-C797-2 selection: each surface maps to exactly
  its own key; browser launch splits no-browser
  (reused key, shared by splash + notification
  surfaces) from generic open-link failure; unknown
  surfaces are invalid, never a borrowed key.
- D-C797-3 formatting: non-blank exception / crash /
  description text is preferred verbatim
  (outer-trimmed) exactly where Android preferred it
  (live-status, open-link, preview-unavailable,
  preview-load) and ignored elsewhere; caller-
  resolved text trimmed; missing locale shows the
  KEY itself, never silently English; the HTTP
  template must carry `%1$d` exactly once and the
  status must be 400..599.
- D-C797-4 consumer: objectName + KEY only, reasons
  ok/invalid, per-reason counters, teardown clears
  counters and refuses until re-created; the URL is
  never part of the error text/announcement.

## Defects not copied

Hardcoded English errors; English fallback masking a
missing locale; generic browser-failure key for the
no-browser case (or vice versa); exception text
leaking into surfaces that never showed it; HTTP 0 /
sub-400 placeholder (Android's `?: 0`); status
dropped or duplicated by a template without/with
repeated `%1$d`; localized objectNames; URL in the
accessibility announcement.

## Pending (honest)

Qt6/moc grid-splash + web-preview mount and base .so
feed are U-66 contract-only on this VM (no Qt6);
arm64 full-suite CI pending; #776 untouched.
