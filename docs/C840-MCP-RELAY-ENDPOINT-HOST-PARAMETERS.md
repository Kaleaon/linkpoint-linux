# C840 — MCP relay redirect + endpoint host policy (Linux parameters)

Origin: Apple `9d2c6820..fb2d1445` (merge PR #445, 3 files)
"Reject MCP relay redirects and enforce EndpointSecurityPolicy
host checks": relay/public URL validation previously blocked
only the 5 metadata hosts + IPv4 link-local, so IPv4-mapped
IPv6, non-canonical/numeric IPv4, private/CGNAT/multicast,
ULA/link-local IPv6 and `*.localhost` hosts passed; the relay
transport also followed HTTP redirects and kept cache/cookies.
Android `ffdde8be..d2334b7b` is the GLES procedural IBL /
terrain lights / spot projector renderer merge (7 files),
queued as catch-up. Linux had the c838 typed reasons + l10n
keys only — no relay/public host validation, no redirect
refusal (grep-verified).

Linux translation (Qt6 desktop, mouse+keyboard, multi-window,
Filament Vulkan over base linuxX64/linuxArm64 C ABI): the
QNetworkAccessManager/QWebSocket relay transport consumes this
contract; no URLSession delegate surface is copied. Typed
`Reason` is reused from c838 `McpRelayValidationL10nPolicy`,
address ranges from c469 `EndpointPolicy`.

- D-C840-1: host normalization (trim, lowercase, unbracket,
  strip trailing dots); the 5 metadata hosts
  (`169.254.169.254`, `metadata.google.internal`,
  `metadata.goog`, `100.100.100.200`, `fd00:ec2::254`) and
  any IPv4-mapped IPv6 literal blocked whole. Exact loopback
  is only `127.0.0.1` / `localhost` / `::1`.
- D-C840-2: relay URL (ws/wss) — empty/malformed/scheme/
  credentials/host-missing typed reasons in Apple order, then
  blocked-host: non-canonical IPv4 (`0177.0.0.1`, `127.1`,
  `08.0.0.1`), numeric-lookalike hosts (`2852039166`,
  `0xa9fea9fe`, `127.0.0.256`), disallowed IPv4 (private,
  CGNAT, 0/8, multicast, reserved, link-local), disallowed
  IPv6 (ULA, link-local, site-local, multicast, `::`,
  expanded `::1`), `*.localhost`, `10.0.2.2`. Plain ws only
  to exact loopback; default port 443/80.
- D-C840-3: public endpoint URL (http/https) — same blocked
  set except explicit RFC1918 LAN allowed; plain http only
  to exact loopback or RFC1918 LAN; empty or `/` path
  normalizes to `/mcp`.
- D-C840-4: relay HTTP redirects (301/302/303/307/308)
  refused whole — never followed, Authorization/cookies
  never forwarded; ephemeral transport config, cache and
  cookie storage disabled, cookies never set. Counters
  validations/refusals/redirect-refusals; teardown refuses.

Policy: `include/linkpoint_linux/McpRelayEndpointHostPolicy.h`;
ABI+stub `lp_c840_mcprelayhost_*`. Qt6/moc transport mount +
base `.so` feed U-66 pending; arm64 CI pending; #776
untouched; parked D774+ untouched.
Verified LIGHT only: strict ASan/UBSan replica + stub syntax;
full ctest deferred, build_manifest deferred (c798–c840
catch-up queued).
