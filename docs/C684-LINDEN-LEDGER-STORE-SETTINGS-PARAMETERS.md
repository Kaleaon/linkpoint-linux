# C684 — L$ ledger store + Settings consumer (Linux parameters)

Mirror cycle 684 (queued parity, local staged commit only —
GitHub API rate-limited, no push this cycle). Follows the
c682/c683 spend guardrails (`debef740` + `83457db6`): the
evaluator read session notices only, so daily totals reset
with the session, and the caps had no Settings consumer.
This slice lands the persisted ledger store, CSV export,
and the Settings pane consumer; c682 `evaluate()` /
`planSend()` are fed unchanged.

## Decisions

- D-C684-1 Store format + path: JSON-lines, one notice per
  line, trunk field names (`amount`, `direction`, `status`,
  `target_id`, `target_name`, `timestamp_ms`). Per-account
  XDG data path
  `$XDG_DATA_HOME/linkpoint/linden-ledger/linden_ledger_v1_<scope>.jsonl`
  (`~/.local/share` fallback, QStandardPaths in the Qt
  shell), scope sanitized exactly as c682 — one account's
  ledger never reads for another. Load is tolerant: corrupt
  lines are skipped and counted, never a wholesale failure;
  unknown direction/status words are corrupt, never
  guessed. Retention 90 days, 5000-entry cap, oldest
  dropped first.
- D-C684-2 Store consumer: `bind(scope)` resets; append is
  bound-only with exact-replay dedupe; pending → sent/failed
  outcome transition lands on the most recent matching
  pending outgoing entry; atomic persist plan (temp file in
  the same directory + fsync + rename), generation-guarded
  with stale generations ignored and failures retained for
  retry; `notices()` is the c682 ledger input, so daily
  totals now survive restarts; clearing needs an explicit
  `CLEAR` confirm token.
- D-C684-3 CSV export: RFC 4180 quoting, ascending time,
  header always (empty ledger exports header only),
  spreadsheet formula-injection guard on target names
  (`=`, `+`, `-`, `@` prefixed), sanitized filename
  `linden_ledger_v1_<scope>_<date>.csv`.
- D-C684-4 Settings consumer: draft seeded from the saved
  config; text-field validation (blank = 0 = check disabled,
  comma grouping tolerated, junk/negative/decimal refused
  rather than guessed, over-max clamped and reported);
  enabling `HARD_BLOCK` needs explicit confirmation; apply
  persists via the c682 config path/JSON only when valid and
  dirty; revert restores the saved config; pane summary
  shows entry count + today outflow from the persisted
  ledger; counters, `shell.payment.ledger_store_status`
  status line, teardown refuses work.

## Defects not copied

Applying caps in Settings is not enforcement: `planSend()`
still re-evaluates at dispatch against a config re-read
then — no UI-only spend gate. A duplicate alone still never
hard-blocks (c682 rule, untouched). No Android
SharedPreferences or Apple UserDefaults shape copied; XDG
data/config split is the Linux parameter (ledger = data,
caps = config).

## Linux / Qt parameters

Desktop Settings pane: `settings_spend_guardrail_pane` with
`settings_spend_daily_cap`, `settings_spend_single_threshold`,
`settings_spend_mode`, `settings_spend_duplicate_window`,
`settings_spend_apply`; Ctrl+S applies (still not
enforcement), Esc reverts, AT-SPI label "L$ spend
guardrails". Mouse + keyboard; no touch targets.

## Pending (labelled, not faked)

Qt6/moc build and the real base .so ledger feed remain
U-66 pending; this is a Qt-free policy header verified by
the build-manifest harness against the labelled stub.
arm64 full-suite CI pending. Push pending GitHub API
rate-limit reset (local staged commit only this cycle).
