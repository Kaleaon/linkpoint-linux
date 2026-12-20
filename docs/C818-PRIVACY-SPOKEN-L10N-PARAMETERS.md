# C818 — Privacy Shield redacted spoken readout l10n (Linux parameters)

Origin: Android `0ec2935b` "i18n(privacy): localize
Privacy Shield redacted spoken readout"
(`e2a1a1ba..badab971`; `087d4c53` ktlint style-only,
`badab971` quote-escape has no Linux surface; Apple
`19c8f7c8..6d3efa33` already c816/c817). Toast and
background-notification redaction already resolved
their `privacy_shield_redacted_*` strings through
`LocalizedContextProvider`, but the spoken readout
spoke the English `DEFAULT_REDACTED_SPOKEN_*`
constants ("New local message", "New group message",
"Radar presence alert", "New script dialog")
regardless of locale. Fix:
`PrivacyShieldRedactedSpokenStrings` (English defaults
matching the policy seams, `fromContext` resolving
four new `privacy_shield_redacted_spoken_*` keys x11
in catalog order), threaded through
`SpokenReadoutCoordinator` as
`redactedSpokenStringsProvider` mirroring
`radarStringsProvider`, wired in `ViewerHost`; a
coordinator test pins the localized string being
spoken. Linux gap grep-verified: no
`privacy_shield_redacted_*` key in tree.

Linux translation: Qt6 desktop, mouse+keyboard,
multi-window, Filament on Vulkan over linkpoint-base
linuxX64/linuxArm64 C ABI. Spoken readout is the
desktop TTS/AT-SPI announcement path, not TalkBack.
The KEY contract is shared; no Android parameter is
copied. A missing locale shows the KEY.

## Decisions

- D-C818-1 catalogue: 4 keys, sorted, KEY-only, x11;
  none takes a conversion (sender name / message text
  are never interpolated — that is the point of
  redaction); a template carrying any conversion is
  invalid. The four channel notices are distinct.
- D-C818-2 redaction mapping (Android
  `redactSpokenReadout` verbatim): shield inactive →
  no redaction (caller speaks the real text);
  suppressed alert sound → silence; `PRIVATE_IM` →
  silence; `LOCAL_CHAT` / `GROUP_CHAT` /
  `RADAR_ALERTS` / `SCRIPT_DIALOGS` → their own
  notice. Resolved strings are read fresh per alert
  (provider), never frozen-locale.
- D-C818-3 spoken surface: notice text alone under
  the stable unlocalized objectName
  `privacy_spoken_live_region`, polite; takes no
  focus, alters no layout, reveals no
  sender/text/count. Consumer may clear after
  speaking.
- D-C818-4 consumer: missing locale shows the KEY
  itself, never the English
  `DEFAULT_REDACTED_SPOKEN_*` constant; stable Qt
  objectNames never localized; counters
  spoken/silent/unknown; teardown clears
  state/counters and refuses (post-teardown speaks
  nothing).

Defects not copied: hardcoded English, English
masking, sender/text leak into the notice, channel
swap, private-IM notice (must stay silent), speaking
while shield inactive as if redacted, assertive
interruption, focus steal, frozen-locale capture,
localized objectNames.

Pending: Qt6/moc TTS mount and base .so feed are
U-66 contract-only; arm64 full suite CI pending;
#776 untouched. Verification light only this cycle
(disk 56G, barely above the 55 GB floor): strict
ASan+UBSan policy replica + stub syntax; full ctest
and build_manifest/count catch-up deferred
(c798-c818). Queued: capture/mic/local-texture,
login-failure, voice-radar, Experiences,
object-detail, NoCapability, GGX, MCP l10n/modal.
