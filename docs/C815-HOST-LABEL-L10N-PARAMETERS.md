# C815 — Host label l10n (Linux parameters)

Origin: Android `ae0ffcbd` "i18n(shell): localize
web-link chat title and Traveller fallback name"
(`11bfb72d..52625c64` 19c, mostly merges; the
capture/mic/local-texture hardening keys in the same
range are queued separately; Apple
`0d9381e8..3de8f8e0` login-failure/bug-report i18n +
dependabot). ViewerHost hardcoded "Web link in chat"
as the WEB_LINK notification title and "Traveller" as
the empty-display-name fallback for a local world
session; the fix adds `notification_web_link_in_chat`
and `world_traveller_fallback_name` x11 locales via a
localizedHostString helper. Linux gap grep-verified:
neither key existed.

Linux translation: Qt6 desktop, mouse+keyboard,
multi-window, Filament on Vulkan over linkpoint-base
linuxX64/linuxArm64 C ABI. The notification is a Qt
desktop notification / in-window banner; the KEY
contract is shared, no Compose/Android
notification-channel parameter is copied. A missing
locale shows the KEY.

## Decisions

- D-C815-1 catalogue: 2 keys, sorted, KEY-only, x11;
  neither takes a conversion; a template carrying any
  conversion is invalid.
- D-C815-2 web-link notification: title is the
  resolved `notification_web_link_in_chat` key alone;
  category LINKS, kind WEB_LINK, id prefix
  `chat_link_` stay distinct and unlocalized; subtitle
  is the cleaned sender verbatim and body verbatim —
  sender/body are user content, never localized,
  masked, or swapped into the title.
- D-C815-3 Traveller fallback: display name is
  trimmed first; a non-empty trimmed name is used
  verbatim and never replaced by the fallback; empty
  or whitespace-only falls back to the resolved
  `world_traveller_fallback_name` key.
- D-C815-4 consumer: missing locale shows the KEY
  itself, never English; stable Qt objectNames never
  localized; polite AT-SPI announcement is the title /
  fallback text alone; counters per surface plus
  unknown-key; teardown clears and refuses.

Defects not copied: hardcoded English, English
masking, title/subtitle/body swap, sender or body
localized, fallback overriding a real name, untrimmed
name kept, category/kind/id localized or collapsed,
arg invention, localized objectNames.

Pending: Qt6/moc notification + login-dialog mount and
base .so feed are U-66 contract-only; arm64 full suite
CI pending; #776 untouched. Verification light only
this cycle (disk 48G, below the 55 GB floor): strict
ASan+UBSan policy replica + stub syntax; full ctest
and build_manifest/count catch-up deferred above
floor (c798-c815).
