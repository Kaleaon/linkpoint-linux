# C850 — MCP full-control governance (Linux parameters)

Origin: Android PR #2433 merged `d609245e` (MCP full
control/interface, Joe-ordered; contract A in
MIRROR-C848-ANDROID-SPEC.md), queued MCP full-control
Linux parity (Joe msg 3990). Server 1.2.0, protocol
2025-03-26, nine catalog tools added.

Linux gap was grep-verified: no `FULL_CONTROL`,
`capture_ui`, `get_ui_tree` or `relay_peer` anywhere in
`include/` or `docs/`; existing Mcp* policies cover
connection block, relay endpoint/validation/status and
HUD announce only, and are untouched.

Policy: `include/linkpoint_linux/McpFullControlPolicy.h`,
`linkpoint::mcpfullcontrol`, decisions D-C850-1..4.
ABI + stub: `lp_c850_mcpfullcontrol_*`.

## D-C850-1 — Nine-tool catalog

`get_ui_tree`/`get_mcp_status`/`get_social_summary`
READ_ONLY/ALLOW; `ui_interact` APP_CONTROL/ASK;
`capture_ui` TESTING/ASK; `get_diagnostics_bundle`
TESTING/ALLOW; `trigger_bug_report` TESTING/ASK;
`voice_media_control` SOCIAL/ASK; `edit_object`
WORLD_BUILD/OFF with confirmation floor. Unknown tool
is OFF, always. Linux tree = AT-SPI/QAccessible,
selectors by objectName/text, capture = native window
capture — no Compose semantics or PixelCopy copied.

## D-C850-2 — FULL_CONTROL profile

Only explicit user selection arms it — never the agent,
never persisted/exported ALLOWs on reload. While active
every catalog tool reads ALLOW including floor tools;
unknown still OFF. Bearer auth, Emergency Kill Switch
and audit still apply: the kill switch blocks even under
Full Control and re-arming does not restore it. Ends on
any manual setPermission, any other profile,
persisted-permission reload, or session reset; on end
floor tools clamp ALLOW->ASK.

## D-C850-3 — Interaction / capture gates

`ui_interact` is REFUSED while the MCP Agent control
screen shows — permission/profile/approval controls
cannot be self-driven. `captureAfter` needs `capture_ui`
ALLOW and `treeAfter` needs `get_ui_tree` ALLOW, else
omitted with an explicit "<x> omitted: ... permission
is <P> (not ALLOW)" note, never silently dropped, never
escalates. Capture `maxWidthPx` clamped 160..4096,
`wait_for` `timeoutMs` clamped 0..30000, bug detail
truncated to 4000. Sensitive keywords (password/passwd/
token/secret/api key/apikey/credential) and password
fields masked by default; chat masked only if
`redactChat`.

## D-C850-4 — Relay frames / labels

A JSON object with non-blank `type` != `ping` and no
jsonrpc/method/payload/bearerToken (e.g. `relay_peer`)
is consumed silently, never dispatched; `ping` still
answered by core; bearer/direct JSON-RPC unaffected.
Full Control label/description EN source pinned
(Android x11 owed upstream, 2 keys KEY-only until then);
caller-resolved label blank/%-bearing or unknown locale
shows the KEY, never English. Counters
armed/ended/refusals/omissions/key-shown; teardown
refuses further work.

## Pending

Qt6/moc MCP server + capture/tree mount and base .so
feed (U-66) remain contract-only; arm64 CI pending;
#776 untouched; parked D774+ untouched. Full ctest and
build_manifest deferred (c798-c850 catch-up queued).
