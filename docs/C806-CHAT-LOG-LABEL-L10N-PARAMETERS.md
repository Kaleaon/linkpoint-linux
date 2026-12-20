# C806 — Chat-log channel/author label l10n (Linux parameters)

Origin: queued Android `b6765983` "i18n(social): localize chat
log channel and author labels" (12f exact via gh.py). Newest
Android `c7305484` (past `69c54c16`) is a CI compile fix
(BundledAnims readLine manual newline scan) plus a Spotless
collapse — no genuine user-facing contract, so queued parity
advanced instead. Linux gap grep-verified: none of the nine
`social_logs_*` keys existed.

Linux translation: Qt6 desktop, mouse+keyboard, multi-window,
Filament on Vulkan over linkpoint-base linuxX64/linuxArm64 C
ABI. The chat-log sheet is a Qt dialog; export goes through
QFileDialog/XDG paths and share through the desktop handler.
The KEY + label contract is shared; no Compose parameter is
copied.

## Decisions

- D-C806-1 catalogue: exactly 9 keys, all new x11 locales,
  sorted, KEY-only — `social_logs_author_incoming`,
  `social_logs_author_outgoing`, `social_logs_author_you`,
  `social_logs_channel_all`,
  `social_logs_channel_all_channels`,
  `social_logs_channel_all_count` (`%1$d`),
  `social_logs_export_open_failed`,
  `social_logs_share_chooser_title`,
  `social_logs_share_subject` (`%1$s`). Other `social_logs_*`
  keys are not duplicated.
- D-C806-2 channel labels: placeholder list uses
  `channel_all`; selected All uses `channel_all_channels`
  (distinct, never swapped); the All chip (inline and overflow
  alike) formats `channel_all_count` with totalStoredCount
  exactly once, count >= 0; a specific channel label is
  verbatim, absent label falls back to the channel id.
- D-C806-3 authorship: visible prefix is `author_you` iff
  outgoing else `author_incoming`; AT-SPI state is
  `author_outgoing` iff outgoing else `author_incoming`
  (asymmetry preserved); sender name verbatim, never localized.
- D-C806-4 export/share + consumer: export open failure
  resolves `export_open_failed` alone; share subject formats
  `share_subject` with the account label verbatim exactly
  once; chooser title is the explicit caller title verbatim
  when present (even blank), else resolved
  `share_chooser_title`; missing locale shows the KEY itself;
  stable Qt objectNames never localized; polite AT-SPI
  announcement is the label/state alone; counters per surface
  plus unknown-key; teardown clears and refuses.

Defects not copied: hardcoded English All/You/Incoming/
Outgoing/share literals, English masking a missing locale,
All vs All Channels key swap, count dropped/duplicated/
negative, channel id or sender localized, explicit chooser
title overridden, localized objectNames.

Pending: Qt6/moc chat-log mount and base .so feed are U-66
contract-only; arm64 full suite CI pending; #776 untouched.
Verification light only this cycle (disk 51 GB, below the
55 GB floor): strict ASan+UBSan policy replica + stub syntax;
full ctest and build_manifest/count catch-up deferred above
floor (c798-c806).
