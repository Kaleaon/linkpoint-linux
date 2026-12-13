# C542 — Simulator-controls connection-state gating (Linux parameters)

Mirror cycle 542. Android PR #374 "Gate simulator controls on connection
state with safe UI action boundary", merge
`44013776dca9b1a356f6cefb5a27e1a70d76a6e4`, head
`9a249e6449bea28603d737442094243cf760470e`, base
`8707335db3a7b5bb7c63dc38e854e88017e84f53`, 9 files +980/-201, read exact
via PAT `gh.py` GET pulls/374+files. Brief head `aaf71c41` verified as
current Android remote main (merge PR #387), not the PR head.
Contract: `include/linkpoint_linux/SimulatorGate.h` (Qt-free),
harness `tools/simulator_gate_harness.cpp`.

## Contract (D-C542-1..8)

1. `isConnected` is exactly `state == CONNECTED`. ConnectionState is
   DISCONNECTED / CONNECTING / CONNECTED / LOGGING_OUT — there is no
   RECONNECTING value; a reconnect is CONNECTING after CONNECTED.
2. Safe-dispatch boundary: predicate checked before the action body runs;
   only the typed `NotConnectedError` race is converted to a rejection;
   cancellation rethrows; every other exception propagates (never
   relabelled "disconnected"). Disconnected callback fires exactly once
   per rejection when a message is supplied; a throwing callback is
   counted and swallowed.
3. No optimistic local mutation on failure — script running toggle, flag
   toggles and permission chips apply only on `Dispatched`.
4. Control gating by kind: simulator-mutating controls enable iff
   connected && their own extra gate (canLink, selection, permission
   bit, canCommitPbr, !copyingContents, canSave, broadcast non-blank,
   buy-available, deed-group, confirm validation). Local input,
   inspection, dismissal and cached-open (balance dialog with cached
   balance) stay enabled in every state.
5. Banner on Build Studio / LSL editor / Estate surfaces while not
   connected, text keyed by actual state (reconnecting only for
   CONNECTING after CONNECTED; connecting / disconnected / logging-out
   named honestly). Android strings exact: "Reconnecting to simulator.
   Simulator actions pause until connected." /
   "Reconnecting to simulator. Please wait until connected."
   (`shell_reconnecting_*` i18n keys).
6. Auto-refresh (balance, estate covenant, task inventory, script
   running) is edge-triggered on transition into CONNECTED and coalesced
   over 1500 ms; reconnect flaps are suppressed and counted.
7. Epoch guard: each connect bumps a session epoch; a dispatch token
   captured before disconnect is stale after reconnect and rejected
   without running the action body.
8. Linux translation: gated controls stay keyboard-focusable with
   aria-disabled + tooltip reason; mouse, keyboard shortcut and AT-SPI
   activation share the one boundary; one polite announcement per state
   epoch across all windows; no new XDG state.

## Defects in the Android original, not copied

1. Banner reads "Reconnecting" for initial CONNECTING, DISCONNECTED and
   LOGGING_OUT alike. 2. `runCatching` + IllegalStateException catch
   relabels programming errors as disconnects. 3. Throwing
   `onDisconnected` propagates out of the safe boundary. 4. Race handled
   only for ISE; partial side effects reported as "not done" with no
   exactly-once accounting. 5. `LaunchedEffect(isConnected)` refetches
   per reconnect flap, uncoalesced. 6. Disabled controls leave focus
   order unexplained. 7. Polite live region duplicated per panel.
8. Source-string tests + ephemeral-port socket test.

## Pending (honest, contract-only)

Qt6 dock/dialog wiring (focusable aria-disabled controls, banner widget,
AT-SPI announcement), base linuxX64/linuxArm64 `.so` link, live grid
leg (U-66). Gate predicate + boundary are base candidates (U-67 note
only; base untouched this cycle).
