# G-D1 diagnostics header dialog — Linux parameters

Mirror cycle 137 (Dec 4, 2026): linkpoint-pc remote main
`e044a841`, "Modernization 2026-12-04: docked window default
+ maximised + live resize (O2 complete), O3 login (pack
geometry, LOGIN 4010 title, saved profiles, Aditi/Kitely
chips, fullscreen-capable), Diagnostics header dialog (G-D1)",
committed 2026-12-04T16:29:13Z, parent `5f6bfc83`;
`Main.kt` +297/-23 (the `diagnosticsSummaryLines` pure
function + the `showDiagnosticsDialog` wiring + the
`diagnosticsButton` in the header action row). Patches read
from the fetched commit JSON via the PAT API route. (The O3
half of the same commit is in
`docs/O3-LOGIN-PROFILES-PARAMETERS.md`; the O2 half in
`docs/O2-DOCKED-SESSION-WINDOW-PARAMETERS.md`.)
Contract: `include/linkpoint_base.h`, "G-D1 DIAGNOSTICS
HEADER DIALOG" section (`LpDiagnosticsSummaryInput`,
`lp_diagnostics_summary_line`,
`lp_diagnostics_summary_line_count`). Harness:
`tools/modernization_137_harness.cpp` (V-D1-1..V-D1-3).
The bug-reporting diagnostics contract this dialog reads
from is separate: `docs/DIAGNOSTICS-PARAMETERS.md`
(`lp_diagnostics_*` queue/log/flush verbs).

## 1. What the PC landed

A Diagnostics button in the session window's header action
row — in BOTH window shapes (tabbed and docked) — opening
a dialog with the live values. The registry's Diagnostics
panel stays HIDDEN in the docked model until its O4
migration, so this dialog is the reachable surface today
(G-D1). The lines come from one pure function
(`diagnosticsSummaryLines`, 8 lines), refreshed on every
open; everything shown is a real value read from the
running app, and the one surface the base does not have
yet — simulator statistics — is named NOT CONNECTED rather
than estimated (the honest-state rule; base B3.13 owns the
decoder).

## 2. The 8 lines

`lp_diagnostics_summary_line(index, in, out, out_len)`,
`LpDiagnosticsSummaryInput` carrying the live values:

| # | line | source |
|---|---|---|
| 0 | `Linkpoint Linux v<version> — Diagnostics · 5020` | the shell's stamped build version |
| 1 | `Grid: <gridKey>` | the session grid |
| 2 | `Region: <regionName>` / `Region: not connected` | the session region ("" when unconnected) |
| 3 | `Queued bug reports: <pending> (crash reports: <crashes>)` | the shell's bug-report queue counts |
| 4 | `Asset cache limit: <limit> MB` | the asset-cache limit |
| 5 | `Log file: <name> (<bytes> bytes)` | the shell's log file |
| 6 | `Simulator statistics (ping / packet loss / frame time): NOT CONNECTED — the shared core has no SimStats surface yet, so nothing here is estimated.` | the honest-state rule — no SimStats surface exists yet |
| 7 | `3D renderer: Filament on Vulkan (native shell).` | the Linux renderer |

The dialog title is "Diagnostics"
(`LP_DIAGNOSTICS_DIALOG_TITLE`); the screen code is 5020
(`LP_DIAGNOSTICS_DIALOG_CODE`, shared screen-code
namespace with LOGIN · 4010).

## 3. Linux translations (deliberate, not copies)

- Line 0 names the Linux shell ("Linkpoint Linux", not
  "Linkpoint PC").
- Line 5 carries NO rotation claim. The PC's "rotates at
  1 MiB" is an AppLog property; the Linux log's rotation is
  unpinned — recorded as gap G-D1-1 below. A Linux line
  claiming a rotation it does not have would be invented
  behaviour.
- Line 7 names the Linux renderer (Filament on Vulkan —
  the native shell IS the renderer here, where the PC's
  bridge line says the Filament/Vulkan renderer belongs to
  the native shell).
- The PC dialog's 9th line (the render-settings summary,
  `formatRenderSettingsSummary`) is NOT in this contract —
  the Linux shell appends its own line from the existing
  render-settings surface (`docs/RENDER-SETTINGS-PARAMETERS.md`)
  when it has one.
- The queue counts come from the shell's own queue files;
  the base's `lp_diagnostics_pending_count` is the
  queue-size read. The crash count is the shell's count of
  crash-kind reports in that queue (the diagnostics
  contract has a pending-crash prompt verb, not a crash
  count — the dialog takes the count as an input, it does
  not invent a new queue verb).

## 4. Qt 6 consumption (Linux parameters)

- A "Diagnostics" button in the session window's header
  action row, in BOTH window shapes (the docked header and
  the tabbed header — the registry panel stays hidden in
  the docked model until O4, so the dialog is the reachable
  surface in both).
- A `QDialog` titled "Diagnostics", refreshed on every
  open — the values are read at open time, never cached
  from a previous open.
- The log file is the shell's log,
  `~/.config/linkpoint/linkpoint.log` (the same path the
  guarded-builder placeholders name).
- The SimStats line is shown verbatim, including when a
  session is live: until base B3.13 lands a SimStats
  decoder, the dialog must never show estimated ping /
  packet loss / frame time.

## 5. Test vectors (trunk modernization vectors, translated)

The harness is `tools/modernization_137_harness.cpp`
(V-D1-1..V-D1-3, plus the meta vector):

| vector | trunk | Linux harness |
|---|---|---|
| V-D1-1 | diagnostics lines carry the real values and the honest NOT CONNECTED SimStats line | all 8 lines exact against a 9.9.9/Ahern/2/1/2048/12345-byte input; line 6 has NOT CONNECTED and no "ping:"; line 5 has no rotation claim; line 7 is the Filament/Vulkan line, never LWJGL |
| V-D1-2 | diagnostics lines name an unconnected region honestly | blank region → "Region: not connected"; title "Diagnostics", code "5020" |
| V-D1-3 | (line-index guards) | index 8 / −1 INVALID; NULL input INVALID; short buffer INVALID |

## 6. Pending (honest, not faked)

- Qt 6 build (no Qt 6 on VM): the header button and the
  `QDialog` are specified here, not built. The contract is
  the conformance suite for that build.
- Base .so link (no C ABI export yet): the live G-D1 leg
  waits on the .so + Qt 6 + a live session.
- Live G-D1 legs (wait on the .so + Qt 6 + a live session):
  L-D1-1 open the dialog from the tabbed header and from
  the docked header (both shapes, both reachable);
  L-D1-2 the queue line against a real queued report
  (pending count moves 0 → 1 on a manual capture);
  L-D1-3 the region line flips "not connected" → the live
  region name on login, and back on logout.
- G-D1-1 stays open: the Linux log's rotation policy is
  unpinned — the dialog carries no rotation claim until a
  rotation rule is specified and implemented.
- G-D1-2 stays open: the 9th render-settings line is the
  shell's to append from its own render-settings surface.
- Base B3.13 stays open (base-side): until the shared core
  has a SimStats decoder, line 6 stays NOT CONNECTED.

## 7. Deliberately NOT declared

No SimStats symbol (base B3.13 owns the decoder — nothing
here is estimated), no Qt widget / `QDialog` symbol, no
render-settings symbol (the existing render-settings
surface owns it), no log-rotation symbol (G-D1-1), no
live-session symbol (the dialog reads values the shell
already holds), no second bug-report schema (the dialog
reads the cycle-34 `lp_diagnostics_*` queue — it does not
redefine it).

## 8. Traps (do NOT copy)

- Never estimate simulator statistics: a line showing a
  made-up ping is worse than NOT CONNECTED.
- Never cache the dialog's values between opens: refresh
  on every open, or the queue count lies after a flush.
- The PC's "rotates at 1 MiB" is an AppLog property — do
  not copy it onto the Linux log line.
- The PC's LWJGL bridge renderer line is the PC's renderer
  — the Linux line is Filament on Vulkan, because the
  native shell IS the renderer here.
- The dialog is the reachable surface while the registry
  Diagnostics panel stays hidden in the docked model (O4
  migration) — do not read the panel's hidden state as
  "no diagnostics".
