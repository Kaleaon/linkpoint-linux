# C842 — Typed MCP relay status l10n (Linux parameters)

Origin: queued Android `97b913b3d9178395fb62d94c29b093b0bedb73e2`
"feat(i18n): typed MCP relay status, localized at consumers"
(queued since c837). The relay client has no Context, so it published
hardcoded English `statusText` and every consumer showed that English
inside localized templates. `McpRelayConnectionState` now also carries
sealed `McpRelayStatus` (Off / Connecting / Connected / Disconnected /
ClosedRetry(code, delay) / ReconnectingRetry(detail, delay) /
Detail(text)); `statusText` keeps exact historical English via
`englishText()` as the test/log seam. Consumers map the typed status
through 6 `mcp_bridge_relay_status_*` keys x11 locales sorted; the
notification, control-center summary and relay field all use it. A
custom `statusText` with no typed status still wins over the Off
label. The HTTP 302 relay test asserts typed ReconnectingRetry detail
"HTTP 302" with `statusText == englishText()` (redirect refusal itself
landed Linux c840).

Linux gap was grep-verified: the 6 keys appeared only as a queued
mention in the c837 policy/docs.

Also this cycle: staged c841 BarGatingPolicy (local `a45ee3eb`, push
blocked c841 by GitHub API 403 rate limit) pushed first — fresh head
`9300fa36` tree `edd2bd70` == local parent tree, remote main
`c8a25461b211a15eb4eccdea5a08fafa84b79975` tree `1c988010` verified
== local, PATCH 200 after expected 422, head read back.

Policy: `include/linkpoint_linux/McpRelayStatusL10nPolicy.h`,
`linkpoint::mcprelaystatus`, decisions D-C842-1..4. ABI + stub:
`lp_c842_mcprelaystatus_*` in `include/linkpoint_base.h` /
`tools/linkpoint_base_stub.cpp`.

## D-C842-1 — Catalogue

6 keys x11 KEY-only sorted: `closed_retry` (%1$d + %2$d), `connected`,
`connecting`, `disconnected`, `off` (no conversion),
`reconnecting_retry` (%1$s + %2$d), conversions exactly once in
order. Malformed template invalid whole, never half-formatted. No
English production default.

## D-C842-2 — Typed status

7 kinds as Android. ClosedRetry code is a verbatim integer;
ReconnectingRetry detail is non-blank, verbatim, single-pass (a detail
of "%1$s" stays literal). Delay seconds must lie in the
`scheduleReconnect` coerce range 2..30 (attempt capped at 5 gives
2/2/4/8/16 via `retryDelaySec`); outside is refused. Detail carries an
already-formatted message (core validation reason or pre-localized
off-scope label) shown as-is; blank Detail is refused.

## D-C842-3 — Off precedence + seam

Off with a custom non-blank `statusText` other than the seam "Off"
renders that custom text verbatim (test seams win); Off with seam or
blank statusText renders the localized off key (blank custom label is
not rendered blank — defect not copied). `englishSeam` reproduces the
historical English for tests/logs only, never as consumer default.

## D-C842-4 — Consumer

One mapping for notification / control-center summary / relay field.
Missing/blank template or unknown locale shows the KEY itself. Stable
unlocalized Qt objectName `mcp_bridge_relay_status`, polite AT-SPI
announcement, counters renders/refusals/key-shown; teardown refuses.

## Pending

Qt6/moc MCP relay-status mount + base .so feed (U-66) remain
contract-only; arm64 CI pending; #776 untouched; parked D774+ design
chain untouched. Full ctest / build_manifest deferred (c798-c842
manifest catch-up queued) — light verification only.
