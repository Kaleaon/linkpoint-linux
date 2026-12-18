# C760 — MCP connection block policy (Linux)

Origin: Android `5070772f` "MCP: one copy-paste
connection block for any agent"
(`c8901e5a..5070772f`, 12c/41f exact via PAT
compare; the quick-reply controller/mapper/host
wiring in the same range is queued as the Qt
mount follow-up). Apple `e5c9e55c..c7cc4d6c`
landed the c756 parcel-audio and c758 toast
policies Linux already has. Linux had no
connection-block policy (grep-verified).

Desktop translation: Qt6 keyboard/mouse over the
base linuxX64/linuxArm64 C ABI. One explicit copy
action puts the block on the desktop clipboard
(Wayland/X11); Android's on-phone approval
wording becomes on-desktop; the transport is an
enum, never a free-form string. No protocol
behaviour invented — endpoint and tokens are
inputs, and only the MCP Bearer/relay tokens the
screen already exposes for copying ever enter
the block: no account credentials, session keys
or grid passwords.

## Decisions

- **D-C760-1 readiness, exact problem order.**
  Placeholder or invalid endpoint, missing or
  invalid Bearer token, missing or invalid relay
  token (relay transport only), invalid TLS
  fingerprint, server not running. No problems =
  READY; otherwise NOT READY YET with every
  problem named in that order, and the configured
  values still ride along so the same paste works
  once fixed (a stopped server keeps its endpoint
  and token lines). Placeholder = blank or a
  screen stand-in marker (`example.com`,
  `<wifi-ip>`, `your-relay`, `your-tunnel`),
  case-insensitive.
- **D-C760-2 block shape.** Title, Status,
  Transport (relay = "Internet WSS relay
  (websocket)", direct = "Streamable HTTP (MCP
  2025-03-26)"), Endpoint, `Authorization: Bearer`
  only when a valid token is present (never an
  empty Bearer line), relay token line only for
  the relay transport (a relay token supplied
  for direct HTTP is dropped, never printed), TLS
  SHA-256 line only when present and valid, blank
  line, how-to-connect (websocket relay envelope
  vs POST Streamable HTTP; both start
  `initialize`, then `tools/list`), rules line
  (MCP enabled, on-desktop permissions may wait
  for Joe's approval, kill switch, tokens are
  passwords — do not share or log them). No
  trailing newline.
- **D-C760-3 field hygiene.** Every field is
  trimmed; a field carrying whitespace/control
  inside (a newline could forge a fake
  Status/READY line) is invalid — named as a
  problem and its line omitted, never printed
  raw. The endpoint must match the transport's
  schemes (http/https direct, ws/wss relay) with
  a non-empty host, no userinfo credentials, and
  a numeric in-range port when present; the
  fingerprint is hex with colon/space grouping
  only.
- **D-C760-4 consumer.** Qt objectName + KEY only
  (`mcp_connection_block_status` /
  `shell.mcp.connection_block_status`), polite
  AT-SPI; copy happens only on the explicit user
  action, the block/tokens are never logged or
  retained by the policy (counters
  built/ready/not-ready only); teardown refuses
  more.

## Defects not copied

Free-form transport string printed verbatim with
any non-relay value silently treated as HTTP;
newline/control injection through endpoint,
token or fingerprint forging block lines;
scheme-less or userinfo-bearing endpoints
presented READY; unvalidated fingerprint;
English literal UI labels (the block text itself
is the agent-facing payload, kept verbatim).

## Pending (U-66)

Qt6/moc MCP Control Center mount, desktop
clipboard copy action, base .so MCP status feed
and catalogue keys are contract-only until the
base C ABI exports them. arm64 full suite CI
pending. #776 untouched. Queued: settings
subtitle/category l10n search, `@fartouch` l10n,
Apple RLVa notice `e5c9e55c`, Android quick-reply
controller/mapper/host wiring, contributor.
