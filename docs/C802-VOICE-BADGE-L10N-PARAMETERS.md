# C802 — voice participant badge l10n (Linux parameters)

Origin: Android `9d549ec1` "i18n(voice): localize participant
mixer state for TalkBack" (exact read via gh.py, 12f; queued at
c801). This cycle advances that queued parity while Android
`9d549ec1..4473c384` is a 451-commit merge wave and Apple
`01550056..db99048c` carries no smaller bounded Linux contract
taken this cycle.

Android exact: `ParticipantMixerRow` merged-semantics state was
hardcoded English "Muted"/"Speaking"/"Silent" while the visible
badges already resolved `social_voice_badge_muted` /
`social_voice_badge_speaking`. The state now reuses those two
keys plus a new `social_voice_badge_silent` key (11 locales,
sorted in strings_social.xml), so the announced participant
state matches the badge language. Precedence: muted, then
speaking, else silent.

Linux gap grep-verified: no `social_voice_badge_*` key existed
in the tree.

Linux translation (Qt6 desktop, mouse+keyboard, multi-window,
Filament Vulkan over base linuxX64/linuxArm64 C ABI; participant
mixer is a Qt list with AT-SPI accessible state):

- D-C802-1: exactly 3 keys — `social_voice_badge_muted` and
  `social_voice_badge_speaking` reused, `social_voice_badge_silent`
  new x11 — KEY-only, zero format args, sorted
  muted < silent < speaking; no English literal in the shell.
- D-C802-2: precedence muted > speaking > silent; a muted
  participant whose speaking flag is still set announces muted;
  exactly one state per row.
- D-C802-3: visible badge and AT-SPI announced state resolve the
  SAME key for a state; caller-resolved text verbatim when
  non-blank; empty/blank resolution (missing locale) shows the
  KEY itself, never silently English.
- D-C802-4: stable Qt `objectName`s per state (never localized),
  polite AT-SPI, no focus steal on a speaking toggle; counters
  per state plus unknown-key; teardown clears and refuses.

Defects not copied: hardcoded English announced state,
badge/announcement language divergence, speaking overriding
muted, English masking a missing locale, localized objectNames,
focus steal on state change.

Pending (honest): Qt6/moc voice-mixer mount + base .so voice
feed U-66 contract-only; arm64 full suite CI pending; #776
untouched; c798–c802 build_manifest checks + cumulative counts
deferred above the disk floor. Queued: NoCapability
cache-eviction, cubemap GGX 526f6474, MCP clipboard l10n,
chat-translation c6060582, EEP gate 678987b5, Android merge-wave
audit 9d549ec1..4473c384, Apple 01550056..db99048c audit.
