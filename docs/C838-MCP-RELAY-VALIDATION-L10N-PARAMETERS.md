# C838 — typed MCP URL validation + relay token l10n (Linux parameters)

Origin: Android `ddeabf2b..24cffd6e` = 10 commits / 78 files;
newest `24cffd6e` "typed MCP URL validation reasons, localized
at consumers" (14 `McpUrlValidationReason` kinds, 15 new
`mcp_bridge_relay_validation_*` keys ×11 locales sorted,
blocked-host detail through a `%1$s` template, English reason
kept as test/log/exception seam; relay token failures typed
`TokenTooShort`/`TokenMatchesBearer`, 2 new
`mcp_bridge_relay_token_*` keys). Linux had none of the 17
keys (grep-verified). Typed relay facet, preferred this cycle;
the 97b913b3 relay-status 6 keys remain queued.

Linux translation (Qt6 desktop, mouse+keyboard, multi-window,
Filament Vulkan over base linuxX64/linuxArm64 C ABI): control-
center field errors and relay status mount under stable
unlocalized objectName `mcp_bridge_relay_validation_error`,
AT-SPI polite; no Compose stringResource surface is copied.

- D-C838-1: catalogue of 17 keys × 11 locales, KEY-only,
  sorted. Only `..._blocked_non_public_host_detail` carries
  `%1$s` exactly once; all others no conversion. Malformed
  template invalid, never half-formatted; no English
  production default.
- D-C838-2: 14 typed reasons map 1:1 to validation keys,
  except BLOCKED_NON_PUBLIC_HOST with non-blank detail
  selects the `_detail` key (detail verbatim single-pass),
  blank/absent detail the plain blocked key.
  BLOCKED_METADATA_HOST is its own key.
- D-C838-3: token failures typed, never free-text: too-short
  (registration token < 16 chars) and matches-bearer select
  their own keys.
- D-C838-4: missing/blank template or unknown locale shows
  the KEY itself, never the English seam. Counters
  renders/refusals/key-shown; teardown refuses renders.

Policy: `include/linkpoint_linux/McpRelayValidationL10nPolicy.h`;
ABI+stub `lp_c838_mcprelayvalidation_*`. Qt6/moc mount + base
`.so` feed U-66 pending; arm64 CI pending; #776 untouched;
parked D774+ untouched.
Verified LIGHT only: strict ASan/UBSan replica + stub syntax;
full ctest deferred, build_manifest deferred (c798–c838
catch-up queued).
