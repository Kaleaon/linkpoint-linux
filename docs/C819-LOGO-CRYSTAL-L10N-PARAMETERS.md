# C819 — Logo/crystal accessibility description l10n (Linux parameters)

Origin: Android `0b4b2cfd` "i18n(logo): localize
Linkpoint logo TalkBack description" + `c21e085e`
"i18n(crystal): localize crystal TalkBack
descriptions" (`badab971..c21e085e`; `b6db794e`
fixes/timeout plurals queued or already c817;
Apple `6d3efa33..1a18c4e5` local-region
background/timeout + plurals already Linux
c814/c817, duplicate). The English
`DEFAULT_*_CONTENT_DESCRIPTION` constants stay
as the pure-JVM test seam; production
composables resolve the default from string
resources so the screen reader speaks it in the
app locale. A null (decorative) or
caller-supplied custom description passes
through unchanged. Logo: default + Full variant
→ full description, default otherwise → short,
full-default → full. Crystal loader / crystal
logo / teleport hero: default → own key.
Linux gap grep-verified: no
`shell_*_content_description` key in tree.

Linux translation: Qt6 desktop, mouse+keyboard,
multi-window, Filament on Vulkan over
linkpoint-base linuxX64/linuxArm64 C ABI.
Accessible name via AT-SPI, not TalkBack. The
KEY contract is shared; no Android parameter is
copied. A missing locale shows the KEY.

## Decisions

- D-C819-1 catalogue: 5 keys, sorted, KEY-only,
  x11; none takes a conversion; a template
  carrying any conversion is invalid. All five
  descriptions are distinct.
- D-C819-2 selection (Android verbatim): null →
  decorative, no accessible name; custom →
  verbatim, never re-resolved; logo
  default+Full → full key, logo default → short
  key, logo full-default → full key; crystal
  loader/logo/teleport-hero default → their own
  key. Resolved fresh per mount/locale change,
  never frozen-locale.
- D-C819-3 surface: accessibleName alone under
  stable unlocalized objectNames
  (`brand_logo_image`, `crystal_loader_image`,
  `crystal_logo_image`,
  `teleport_crystal_hero_image`); decorative
  surfaces expose no name; takes no focus,
  alters no layout, is not a live region
  (static image semantics).
- D-C819-4 consumer: missing locale shows the
  KEY itself, never the English `DEFAULT_*`
  constant; stable Qt objectNames never
  localized; counters
  resolved/decorative/custom/unknown; teardown
  clears state/counters and refuses.

Defects not copied: hardcoded English, English
masking, decorative surface gaining a name,
custom description overwritten, logo Full/short
swap, crystal surface swap, frozen-locale
capture, localized objectNames, live-region
announcement of static art.

Pending: Qt6/moc brand-art mount and base .so
feed are U-66 contract-only; arm64 full suite
CI pending; #776 untouched. Verification light
only this cycle (disk 56G, barely above the
55 GB floor): strict ASan+UBSan policy replica
+ stub syntax; full ctest and
build_manifest/count catch-up deferred
(c798-c819). Queued: capture/mic/local-texture,
login-failure, voice-radar, Experiences,
object-detail, NoCapability, GGX, MCP
l10n/modal.
