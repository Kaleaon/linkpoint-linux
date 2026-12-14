# C572 — Localized context for system surfaces (Android PR #572) + AO docked

Mirror cycle 572. Newest Android landing `ae322363` is PR #283
Dependabot actions/cache v5.1.0→v6.1.0 (3 workflow files, +6/−6) —
non-substantive, no Linux mirror. Fallback target: Android PR #572
"feat(i18n): add LocalizedContextProvider and extract system surface
XML strings", merge `d0c46e0410ce51bb6c9bcf0bf19e33079b3b552c`, head
`291380e8add59c1151d543a8565c7c03a9770d03`, base
`4d6b86a5ef6d717b5b34014e34e2fb1596a3f75e` (35 files, +2310/−209).
Contract: `include/linkpoint_linux/LocalizedContext.h` (D-C572-1..8),
harness `tools/localized_context_harness.cpp`, C572 ABI + stub.
Qt6/base linux .so wiring is U-66 pending — contract-only, labelled.
Credits: c568 language picker, c457/c458 localisation, c569 docked
viewport, c571 pure models.

## What mirrors (principle, Linux parameters)

- **D1 one localized context.** Every surface outside the main
  window resolves user-visible text through it; no hardcoded
  English, no process-default locale. Android notification
  channels/foreground services → D-Bus `org.freedesktop.Notifications`
  + tray tooltip; Glance presence widget → StatusNotifier presence
  item; Quick Settings tiles → `.desktop` actions + tray toggles
  (voice mute, away); direct-reply → notification inline reply.
- **D2 tag normalisation + precedence.** Stored `app_language_tag`
  (c568, `""` = system) → system locale list → window config →
  `und`. Canonicalisation (underscore→hyphen, language lower, region
  upper, dedupe) hardens origin trim-only normalisation.
- **D3 wrap/install.** Follow-system and already-active are no-ops;
  otherwise install the bundled `.qm` and live-retranslate, no
  restart. All catalogues ship bundled/offline (origin
  `bundle.language.enableSplit=false`) — switching never downloads.
- **D4 refresh coordinator.** In-app change and system locale
  change refresh all six surfaces in origin order, failure-isolated
  per surface (bitmask outcome). Unchanged active tag no-ops
  (origin refreshes unconditionally — not copied).
- **D5 channel registry.** Seven origin IDs preserved verbatim
  (`connection`, `local_grid`, `mcp_bridge`, `private_im`,
  `group_chat`, `local_chat`, `world_alerts`) as D-Bus categories;
  re-register only when the registered locale tag changes; legacy
  cleanup preserved. Origin's `inventory_offers` channel strings
  vs its 7-ID claim is an inconsistency — no eighth ID invented.
- **D6 pure string models.** Connection/notification text from
  catalogue keys + arguments, Qt-free and deterministic; fallback
  names (resident/scripted object/nearby/group/member/conference),
  group-notice prefix, world-alert templates; 5 plurals map to Qt
  `%n` forms, negative counts clamp to 0.
- **D7 catalogue.** 49 shell + 37 social new keys × 9 locales,
  English fallback, raw key never shown on a system surface.
  Presence/tray, quick-toggle and direct-reply labels share the
  same catalogue.
- **D8 AO docked alignment.** Android head routes AO through the
  docked viewport host (#531 modal claim stale); Linux c569 still
  had AO modal. `DockedViewport.h` aligned: AO docked (8 docked /
  4 modal), collapsedOverride + `ao_collapse_toggle` adopted, no
  scrim, chat bar hidden, viewport interactive.

## Pending (U-66)

Qt6 `QTranslator` install + live retranslate wiring, D-Bus
notification/tray/desktop-action surfaces, `.qm` catalogue entries
for the 86 keys, AT-SPI announcement proof, base linux `.so`.
Camera-bookmark and Linux #549 remain owed separately.
