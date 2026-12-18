# C733 — @showloc=n diagnostics/help telemetry region gate (Linux parameters)

Mirror cycle 733. Origin: Apple `12730988`
(session 1487) `@showloc=n` on diagnostics/help
telemetry. Newest Android `ca35162c..31b2cb6e`
(4 commits/109 files: contract/guardrail tests,
lint, Robolectric/Compose cluster, regex pin —
test/lint/localization-resource only, no new
user contract). Apple `dbd5271b..12730988`
(1 commit/5 files) is the genuine delta. Linux
before: c731 gated radar/chat/teleport/title/
copy surfaces and its doc named the telemetry
remainder; no telemetry-region gate existed
(grep-verified), so diagnostics/help could
print and export the real region under the lock.

## Contract mirrored

- **D-C733-1 pure gate.** Trim, strip control
  characters, cap 128. Blank stays blank →
  localized not-connected KEY (callers keep
  their honest "not connected" line). Real name
  + locked → Hidden with the hidden-marker KEY
  and no display string, never a false "not
  connected". Real name + unlocked → Shown,
  trimmed. Apple vectors exact: `"  Beta  "`
  unlocked → `Beta`; `Beta` locked → hidden;
  whitespace/empty → blank either way.
- **D-C733-2 snapshot.** Account-generation
  snapshot as in c731: RLVa disabled shows,
  `@showloc=n` hides, stale generation fails
  closed hidden, account switch clears
  wholesale so one account's region never
  renders under another's lock state.
- **D-C733-3 surface audit.** Gated, all from
  the one gated value (no surface re-reads the
  raw name): diagnostics summary lines,
  telemetry snapshot text, Help & About region
  row, help system-info text, copy-summary,
  copy-telemetry, share/save export. Explicit
  exemptions, counted when consulted:
  user-initiated bug-report context and session
  state keep the real region (support is
  user-initiated, region load-bearing); the
  abuse-report prefill is likewise untouched —
  whether its sheet should hide the prefill
  from the reporter under the lock is a
  separate call, recorded not decided.
- **D-C733-4 consumer/Qt plan.** One consumer
  shared by every window; opaque objectName
  `rlva_telemetry_region_status`; accessible
  name and window title from the gated value
  only; one polite AT-SPI announce on lock
  toggle, no focus steal; keyboard-first
  Tab/Enter/Esc unchanged. Counters
  (shown/hidden/blank/exports-gated/exempt),
  status, teardown fail-closed.

## Defects not copied

Apple's hard-coded English hidden marker
("hidden by an RLVa restriction (@showloc)")
— Linux carries the localization KEY
`shell.rlva.showloc.telemetry_hidden` only;
raw region fed to summary/snapshot/help and
exported verbatim; hidden dressed as "not
connected"; per-surface re-derivation; stale
snapshot showing the region.

## Pending (honest)

Qt6/moc diagnostics/help mount + AT-SPI +
base .so RLVa snapshot feed + base catalogue
keys U-66 contract-only; arm64 full suite CI
pending; #776 untouched. Queued remainder:
localization guardrails, server-DM/DM-merge,
bounded-stores audit; Android range above is
internal.
