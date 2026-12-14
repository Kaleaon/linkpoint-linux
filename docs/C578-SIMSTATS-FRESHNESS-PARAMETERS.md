# C578 — SimStats freshness / state-block stale (mirror cycle 578)

Target: design→app follow-up D645 / DESIGN_LANGUAGE
Appendix C.17 (design ledger row 697, design commit
`5080427c`): shells must show SimStats age+source, stale
figures with last-update date and NO ok/live colour, and
loading/empty/error/stale as four distinct state-block
states. Linux c567 landed the #540 state kit
(Empty/Loading/Error/Offline) and SimStats decode with
live age ≤2500 ms; c571 AsyncState has no Stale load
state; c577 closed the #540 remainder. The C.17 gap was
genuine: no Stale kind, no age/source presentation, no
last-update date, no stale colour rule. Qt-free contract
in `include/linkpoint_linux/SimStatsFreshness.h`
(D-C578-1..8), harness `simstats_freshness_harness`,
C ABI `lp_c578_freshness_*`. Qt6 wiring + base linux
`.so` U-66 pending — contract-only, labelled; live
in-app wiring owed, never faked.

## Pinned

- Four distinct state blocks: Loading / Empty / Error /
  Stale (+ Loaded), each own icon, accent, message key,
  objectName, AT-SPI politeness. Stale is polite (not
  Error), retains figures (not Empty), shows no spinner
  (not Loading). Retained figures + refresh or failure
  stay Stale; failure without a sample is Error; first
  fetch is Loading; no sample and no fetch is Empty.
- Freshness: Live only while 0 ≤ age ≤ 2500 ms (c567,
  unchanged); past that Stale; no sample ever is
  NoSample, never Stale with invented figures; a future
  timestamp (clock skew) is Stale with unknown age,
  never Live. Timer crossing flips Live→Stale without
  clearing figures; fresh sample flips back; region
  change/disconnect clears to NoSample.
- Age always travels with figures, live or stale
  ("updated Ns/Nm/Nh/Nd ago", floored), in the polite
  status line — not tooltip-only.
- Source always named: "source: SimStats from <region>
  (<grid>)"; blank/unknown renders "source: unknown",
  never omitted or guessed; region-coord mismatch is
  dropped (c567).
- Stale: header `SIMSTATS·STALE`, figures labelled
  last-known/history with last-update date
  `yyyy-MM-dd HH:mm:ss` local (validated civil date;
  invalid dates rejected, never rendered), muted accent
  only — NO ok colour, NO live colour, threshold
  colouring suspended whatever the values.
- Live: header `SIMSTATS·LIVE`; ok colour only for a
  live value in its healthy range, warn otherwise.
  Colour is never the only signal (word + age + date).
- Copied snapshot suffix carries freshness (live:
  age+source; stale: date+source+last-known; NoSample
  says so), so a paste cannot pass stale off as current.
- Qt6 desktop: resizable diagnostics window (520 cap,
  not a pin), `simstats_*` objectNames, one pre-existing
  polite AT-SPI live region announcing only
  Live↔Stale transitions, 36 logical px minimum,
  selectable status text, `tr()` catalogue keys.

## Defects not copied

- Stale-as-live telemetry (c567), ok/live-coloured stale
  figures, age or source omitted, stale collapsed into
  error/empty/loading, future timestamp read as live,
  invalid last-update date rendered, per-tick live-region
  chatter.

Catch-up: Qt6 diagnostics card + AT-SPI proof + base
linux `.so` U-66 (live SimStats wiring); camera-bookmark
+ Linux #549 (c557, flag-blocked) still owed separately.
