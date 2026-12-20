# C837 — MCP HUD announcement / kill-switch chip l10n (Linux parameters)

Origin: Android `e3a9e266..97b913b3` = 2 commits: `980f368a`
"localize MCP HUD announcements and kill-switch chip" (11 new
`settings_mcp_hud_announce_*` / `settings_mcp_hud_chip_*` keys,
all 11 locales, sorted, replacing hardcoded English in
McpHudOverlays) + `97b913b3` typed MCP relay status (6
`mcp_bridge_relay_status_*` keys — queued as the next facet).
Apple `32506d3c..5f0f458c`: s1665 MCP control-center status
(= c836, already Linux) + s1666 MCP HUD (= 980f368a). Linux
had none of the 11 HUD keys (grep-verified).

Linux translation (Qt6 desktop, mouse+keyboard, multi-window,
Filament Vulkan over base linuxX64/linuxArm64 C ABI): the
kill-switch chip and approval overlay mount under stable
unlocalized objectNames `mcp_hud_kill_switch_chip` /
`mcp_hud_announce_live_region`, AT-SPI assertive for
kill-switch/expiry, polite for pending count; no Compose
stringResource surface is copied.

- D-C837-1: catalogue of 11 keys × 11 locales, KEY-only,
  sorted. Conversions exactly: approval_extended
  `%1$s`+`%2$d`; approval_request `%1$s`+`%2$s`+`%3$s`+`%4$d`;
  expiry_warning `%1$d`+`%2$s`; pending_many/chip_kill_count
  `%1$d`; kill_switch/pending_none/pending_one/chip_halted/
  chip_kill/chip_kill_description none. Malformed template
  invalid, never half-formatted; no English production
  default.
- D-C837-2: approval-request seconds coerce ≥0; expiry /
  extended seconds coerce ≥1; pending 0/1/>1 select
  none/one/many (negative refused); kill-switch alert only
  while engaged. Expiry tracker: at most one warning per
  deadline window, only 0 < remaining ≤ 20s, deadline change
  re-arms.
- D-C837-3: chip engaged → chip_halted label and description;
  else pending>0 → chip_kill_count, else chip_kill,
  description chip_kill_description. Client/tool/category
  verbatim single-pass, non-blank.
- D-C837-4: missing/blank template or unknown locale shows
  the KEY itself, never English. Counters
  renders/refusals/key-shown; teardown refuses renders.

Policy: `include/linkpoint_linux/McpHudAnnounceL10nPolicy.h`;
ABI+stub `lp_c837_mcphudannounce_*`. Qt6/moc HUD mount + base
`.so` feed U-66 pending; arm64 CI pending; #776 untouched.
Verified LIGHT only: strict ASan/UBSan replica + stub syntax;
build_manifest deferred (c798–c837 catch-up queued).
