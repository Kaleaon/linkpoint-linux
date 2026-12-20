# C836 — MCP control center status / preset notice l10n (Linux parameters)

Origin: Android `b279c998..e3a9e266` (110 commits / 245 files, mostly
Stitch merges) contains `0b0b7d10` "localize MCP control center status
and preset notice": six new `settings_mcp_control_center_*` keys
(applied_preset, status_failed, status_running, status_running_relay,
status_starting, status_stopped) in strings_settings.xml, all 11
locales, sorted, replacing hardcoded English. Apple
`266bba2f..32506d3c` (s1664) wires openImageError at picker read sites
plus a policy baseline — no Linux facet (c832 covered decode errors).
Linux had none of the six keys (grep-verified); this lands the queued
MCP l10n facet.

Linux translation (Qt6 desktop, mouse+keyboard, multi-window, Filament
Vulkan over base linuxX64/linuxArm64 C ABI): the status summary and
applied-preset notice mount under the stable unlocalized objectName
`mcp_control_center_status` with a polite AT-SPI live region; no
Compose stringResource surface is copied.

- D-C836-1: catalogue of 6 keys × 11 locales, KEY-only, sorted.
  Conversions exactly: applied/failed/running `%1$s` once;
  running_relay `%1$s` + `%2$s` each once; starting/stopped none.
  Malformed template invalid, never half-formatted; no English
  production default label.
- D-C836-2: status selection mirrors Android: Running with
  INTERNET_RELAY scope → status_running_relay, any other Running
  scope → status_running; Starting/Failed/Stopped select their own
  keys. The applied-preset notice is its own key, set only after
  applying a preset.
- D-C836-3: arguments verbatim single-pass (scope label, relay status
  text, failure detail, preset label), so an argument containing
  `%1$s` stays verbatim. Scope/relay/preset labels must be non-blank;
  failure detail travels verbatim as given.
- D-C836-4: missing/blank template or unknown locale shows the KEY
  itself, never English. Counters renders/refusals/key-shown; teardown
  refuses further renders.

Policy: `include/linkpoint_linux/McpControlCenterStatusL10nPolicy.h`;
ABI+stub `lp_c836_mcpccstatus_*`. Qt6/moc control-center mount + base
`.so` feed U-66 pending; arm64 CI pending; #776 untouched. Verified
LIGHT only (disk 56G barely above 55 GB floor): strict ASan/UBSan
replica + stub syntax; build_manifest deferred (c798–c836 catch-up
queued).
