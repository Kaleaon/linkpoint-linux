# C682 — L$ spend guardrails (Linux parameters)

Mirror cycle 682 (queued parity, no new landing). Origin:
Android PR #1245 per-account local L$ ledger with daily /
single-payment / rapid-duplicate spend guardrails, mirrored
c681 on iOS (`b918bb62`) and macOS (`6812f51c`); Linux took
Empty Lost and Found that cycle, so the guardrails queued
here. Trunk semantics verbatim: zero disables a check,
daily cap strict-greater, single threshold
greater-or-equal, duplicate window default 60 s clamped
0–3600, limits clamped to L$ 10,000,000, today outflow
outgoing-only with failed excluded on the local day
boundary, duplicate = same UUID or case-insensitive
trimmed name plus amount inside the window, most recent
wins, future-dated never counts.

## Gap

Linux had no spend-guardrail policy at all: no caps, no
duplicate detection, no dispatch gate on L$ payments.

## Decisions

- D-C682-1 Config + persistence: `SOFT_WARNING` /
  `HARD_BLOCK` wire names, unknown/corrupt storage falls
  back to soft (never a surprise hard block). Trunk JSON
  keys (`daily_cap_linden`,
  `single_payment_threshold_linden`, `mode`,
  `duplicate_window_seconds`) so a config reads identically
  across shells; missing duplicate window defaults 60 s,
  other missing numbers zero. Per-account XDG persistence
  at `$XDG_CONFIG_HOME/linkpoint/spend-guardrails/`
  `linden_spend_guardrails_v1_<scope>.json` (QSettings /
  QStandardPaths in the Qt shell, `~/.config` fallback),
  scope sanitized; one account's caps never read for
  another.
- D-C682-2 Evaluator: pure and deterministic; local day
  via an explicit UTC-offset parameter (the Qt shell
  passes the `QDateTime` local offset); saturating
  totals; alert lines in daily / single / duplicate
  order. Duplicate detection is on by default (60 s,
  soft) even with no caps set.
- D-C682-3 Caller/dispatch guard: enforcement is NOT a
  UI-only gate — `planSend` re-evaluates at dispatch and
  the send seam is never invoked for a hard block or an
  unacknowledged soft warning, whatever any window shows.
  Hard block is rejected before the connected check. A
  soft warning sends only after acknowledgement of that
  exact alert signature; editing amount or target re-arms
  it. A duplicate alone never hard-blocks, even in
  `HARD_BLOCK` mode.
- D-C682-4 Consumer: Qt projection (banner, acknowledge
  checkbox, Confirm enablement), counters,
  `shell.payment.spend_guardrail_status` status line,
  teardown refuses work.

## Linux / Qt parameters

Desktop multi-window: each payment window owns its draft
and acknowledgement signature; the per-account config is
shared and re-read at dispatch, so a cap tightened in
another window applies immediately. Banner
`payment_spend_guardrail_banner`, acknowledge checkbox
`payment_spend_guardrail_acknowledge`, keyboard
accelerators Alt+A (acknowledge mnemonic) and Ctrl+Return
(confirm — still gated by `planSend`), Esc cancels,
AT-SPI label "L$ spend guardrail warning". Mouse +
keyboard; no touch targets, no Android SharedPreferences
or Apple UserDefaults copied.

## Pending (labelled, not faked)

Qt6/moc build and the real base .so ledger feed are U-66
pending; this is a Qt-free policy header verified by the
build-manifest harness against the labelled stub.
Persisted ledger store + CSV export and a Settings pane
for the caps stay queued (evaluation reads session
notices, so daily totals reset with the session until the
ledger store lands). arm64 full-suite CI pending.
