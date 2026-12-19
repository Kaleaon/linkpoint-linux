# C788 — EEP slider + local-region clipboard l10n (Linux parameters)

Origin: Android `5cea9ecc` "i18n(eep, settings): localize EEP slider +
local-region clipboard labels" — sole commit in `95c03b42..5cea9ecc`,
1c/13f exact via PAT compare. Apple `54d5b3e8..d7c973d4` (2c/5f) is
hostLifecycle/chat-drop decomposition, platform split. Queued, not
duplicated: NoCapability cache-eviction, cubemap GGX gate `526f6474`,
MCP clipboard l10n, Apple MCP modal `95451d90`, Notecard CRLF,
stale-swimming, PiP l10n, shape-persisted.

Android exact: 29 `world_eep_slider_*` keys (26 slider rows with exact
ranges + test tags, time-of-day scrub, day length, `%1$d hrs` format)
and 5 `settings_local_region_*` keys (entity login-url/invite-code,
clipboard labels login-url/invite-code/invite; invite payloads
sensitive, login URL not), each added in 11 locales. Linux gap
grep-verified: none of these keys existed.

Linux translation (Qt6 desktop, mouse+keyboard, multi-window,
Filament Vulkan over linkpoint-base linuxX64/linuxArm64 C ABI; QSlider/
QClipboard and AT-SPI are shell concerns, the KEY catalogue is the
shared contract):

- D-C788-1 catalogue: exactly 34 keys, unique, KEY-only (no English
  label literals in the shell); the 26 EEP rows keep Android's exact
  test tag and value range in milli-units (exact, no float drift);
  time-scrub / day-length / day-hours are label/format keys with no
  invented range.
- D-C788-2 lookup: by tag or by key; unknown tag/key is invalid and
  resolves to NO fallback literal — the caller shows the key itself,
  so a missing translation is visible, never silently English. Range
  check inclusive both ends.
- D-C788-3 clipboard: three kinds only (login URL, invite code,
  invite); each plan carries entity KEY (where Android has one),
  clipboard-label KEY and the exact sensitive flag (invite code +
  invite sensitive, login URL not); empty payload refused; payload
  never enters the status/announcement (KEY only), so a sensitive
  invite cannot leak into AT-SPI or logs via the label path. Day-hours
  format must contain exactly one `%1$d` placeholder and no other `%`.
- D-C788-4 consumer: Qt objectName `eep_slider_l10n_status` + KEY
  `shell.world.eep_slider_l10n_status` only; reason
  ok/unknown/empty/bad-format; polite AT-SPI, no focus steal,
  keyboard-operable sliders; counters per reason; teardown clears
  counters and refuses until re-created.

Defects not copied: hardcoded English slider/clipboard labels;
sensitive invite copied without the sensitive flag; English fallback
masking a missing key; payload in announcement; invented ranges for
label-only keys.

Pending honestly: Qt6/moc EEP-pane mount + base .so EEP/clipboard feed
U-66 contract-only; arm64 full suite CI pending; #776 untouched.
