# C851 — Share-picker friend status l10n (Linux parameters)

Origin: Android `e3891584` "feat(i18n): localized friend
online/offline status in share picker" in
`4df79d87..81be326f` (`81be326f` is a Compose
`collectAsStateWithLifecycle` CI migration — no Linux
facet). Apple `8bffcf9c..a62d8259` s1682 HUD visibility
catalog x11 is queued, not this chunk.

Linux gap was grep-verified: neither
`inventory_share_friend_status_online` nor
`inventory_share_friend_status_offline` anywhere in the
tree. c677 owns the share picker itself; c847 owns
`presence_status_*` for people surfaces — distinct keys,
untouched.

Policy: `include/linkpoint_linux/ShareFriendStatusL10nPolicy.h`,
`linkpoint::sharefriendstatus`, decisions D-C851-1..4.
ABI + stub: `lp_c851_sharefriendstatus_*`.

## D-C851-1 — Status subtitle

Online row → `inventory_share_friend_status_online`,
offline row → `inventory_share_friend_status_offline`
(2 keys x11 locales, sorted, English "Online"/"Offline"
byte-identical seams, wording matching Android's
`presence_status_*` translations). Caller-resolved label;
no third presence state is invented for this picker row.

## D-C851-2 — Sort

Online friends first, then name (ASCII case-insensitive),
then id — a stable deterministic desktop order. Sorting
keys on the boolean presence flag, never on the localized
subtitle: Android previously compared the subtitle against
the "Online" literal (now the localized label); on Linux a
locale whose words sort the other way, or a KEY fallback,
must not reorder recipients.

## D-C851-3 — Row accessibility

Qt `QListView` friend rows in the share `QDialog`
(mouse+keyboard), stable unlocalized objectName
`inventory_share_friend_status`; AT-SPI row name joins
non-blank friend name and resolved status with ", ".
Blank-name rows are refused — no anonymous recipient.

## D-C851-4 — Consumer / fallback

Blank, `%`-bearing or control-bearing label, or unknown
locale, shows the KEY itself — never the English seams.
Counters online/offline/sorts/rows/key-shown/refusals;
teardown refuses further work.

## Pending

Qt6/moc share-dialog mount + base .so feed (U-66)
contract-only; arm64 CI pending; #776 untouched; parked
D774+ untouched. Full ctest and build_manifest deferred
(c798-c851 catch-up queued). Queued: HUD visibility
catalog (Apple a62d8259 / Android 2679861b), HUD editor,
declutter, BuildStudio/sale chips, AutoBugReporter/
clipboard, mic shell, caps onPollElapsed, EEP/
typed-reasons, object-detail, NoCapability, GGX, MCP
modal, minimap halos, gesture hotkeys, voice-radar,
chat-translation.
