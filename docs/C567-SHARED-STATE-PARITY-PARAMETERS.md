# C567 — Shared state kit, SimStats, 22-screen parity (mirror cycle 567)

Target: Android PR #540, merge
`7cbeceea0e4ebfd2c8f5d232fd8514ae21da2d99`, head
`8ecd79346032b9b6e2f17d0f412661197b6f2236`, base
`8e18e321e893e6dbc768fb58817c50c4db952c19`, 56 files
+3696/-488, read exact via PAT `gh.py pulls/540+files`.
Qt-free contract in
`include/linkpoint_linux/SharedStateParity.h` (D-C567-1..8),
harness `shared_state_parity_harness`, C ABI
`lp_c567_shared_*`. Qt6 wiring + base linux `.so` U-66
pending — contract-only, labelled.

## Linux translation (desktop keyboard/mouse, multi-window)

- One state-block widget (QFrame + QLabel + QPushButton):
  EMPTY/LOADING/OFFLINE polite, ERROR assertive via a
  pre-existing AT-SPI live region; determinate progress is
  the themed track (clamped, NaN = indeterminate), loading
  without progress shows the loader, diagnostic text is
  monospace/selectable, CTAs need label + handler, min
  height 36 logical px with visible focus ring (Android
  48 dp touch target translated, not copied).
- Skeletons (card list 3, tree 5, detail) shimmer
  .32–.78 / 1050 ms, reduced-motion pins .55; decorative
  inside one polite loading status, focus never moves on
  content swap. Source-scan gate: zero bare empty helpers,
  zero raw progress bars outside the themed wrapper
  (12 + 8 Android sites migrated).
- Transactions: all/payments/receipts tabs, search over
  target/description/message/id/owner, inflow/outflow
  totals skipping FAILED/SYSTEM, receipt dialog + Copy
  Receipt, Send L$ via resident picker, Buy L$ opens the
  LindeX URL in the browser only on explicit click.
- SimStats (Low 140): region u32×4 + count u8 + id/value
  entries, ids dilation 0 / FPS 1 / physics 2 / agents 13
  / scripts 15, 1 Hz throttle, diagnostics tiles + copy
  snapshot (`Region: … | Sim FPS: … | Packet Loss: …%`).
- Offline grid tabs account/oar/assets/cache interactive;
  standalone CACHE / NOTICES (im, system, mark-all-read) /
  PROFILE (2nd_life, picks) routes complete the 22
  canonical screens. QFileDialog for `.oar`, worker-thread
  import/export, per-bucket cache clear with confirmation.

## Defects not copied

- Packet loss was a lifetime `(resent+lost)/all-sent`
  ratio (unreliable included, resent-then-lost double
  counted, early loss skewed forever): Linux uses a
  windowed reliable-only ratio, resent counts only on
  give-up, counters reset per circuit.
- `hasLiveSample` never went stale: live only ≤2500 ms,
  stale labelled, cleared on region change/disconnect.
  NaN/negative/huge FPS and fractional/negative counts
  rejected; SimStats from another region dropped, not
  displayed as current.
- LocalGrid `passwordHash` reached the UI in account info:
  UI projection carries id/names/hasCustomPassword only.
  Malformed `residents.properties` lines were silently
  deleted on the next write: preserved verbatim and
  reported; file 0600 under XDG data, tmp+rename atomic.
- Regex OAR XML does not round-trip (entities unescaped,
  first `<Name>` wins, tar headers unverified, utf-16
  declared over utf-8 bytes, silent field loss): Linux
  uses a real XML parser, entity decode, RootPart only,
  tar checksum/typeflag/prefix validation, entry/total
  bounds, truthful `assets_included`, lossy fields
  labelled; `&<>"` names round-trip exactly.

Catch-up: Qt6 state/skeleton/transactions/diagnostics/
offline-grid wiring + AT-SPI proof + base linux `.so`
live SimStats/OAR U-66; camera-bookmark + Linux #549
(c557) still owed separately.
