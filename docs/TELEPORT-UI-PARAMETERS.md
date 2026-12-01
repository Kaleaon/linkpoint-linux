# Teleport UI parameters — Linux (Qt 6)

Mirror cycle 17, Dec 1, 2026. The shell UI layer on top of the
cycle-15 retryTeleport epoch-guard pieces
(`LpTeleportPhase` / `LpTeleportSessionState` with `attemptId` /
`LP_TELEPORT_ATTEMPT_UNGUARDED` (-1) /
`lp_teleport_next_attempt_id` / `lp_teleport_session` /
`lp_teleport_attempt_id` / `lp_teleport_fail_session` (guarded) /
`lp_teleport_retry` / `lp_teleport` — contract:
`include/linkpoint_base.h` :2843–3007, verified standing
unchanged at cycle start; parameters:
`docs/RETRY-TELEPORT-PARAMETERS.md`).

Status: SPECIFIED + CONTRACT LANDED. The Qt 6 overlay widget
+ Retry button are specified here, not built (no Qt 6 on this
VM), and the base exports no C ABI yet (no `.so`) — this doc
is the consumption spec for the widget, and
`include/linkpoint_base.h` (§ Teleport overlay) is the target
contract the base-side export must satisfy. Nothing here is a
live link; nothing here claims a teleport reaches the grid.

Source corrections applied in this cycle (Android cycle 17,
completed — the Android spec's direct reads govern over the
original brief): the trunk phase enum, the settled
COMPLETED `delay(500)`, the home-retry gate, and the missing
landmark-retry verb. Each is recorded in §8 with its
correction key; nothing below repeats the brief's versions
of them.

## 1. What this is

One Qt 6 surface: the **teleport progress overlay** — a
resizable child window of the main window showing the live
teleport session (destination, phase, step percent, status
text, error) with a **Retry button** and an explicit dismiss
(Esc / close control). It is a DISPLAY over
`lp_teleport_session`: it reads the session, derives the two
display rules (§2) from it, and never recomputes session
state in the shell.

M2 state: the overlay does not exist — there is no teleport
session to display and no base to read one from. The overlay
appears when a session starts (the shell shows it on
`lp_teleport` / `lp_teleport_retry` returning 0 with a live
session) and closes itself when the session read returns
non-zero (no session). No overlay goes live on a stub.

The overlay never invents a value. Every row shown is a
session field the base already holds, or a rule derived
from it by §2. The attempt id is a diagnostic: it is
carried in the snapshot for the log / status bar, and is
never rendered as a user-facing number (§4.2).

## 2. The session contract as the UI sees it

(From the cycle-15 contract. The overlay states only what
the UI may assume.)

1. Phases, in trunk order (`Models.kt:105-113`, verified by
   the Android cycle-17 direct read): INITIATING,
   CONTACTING, PREPARING, ARRIVING, COMPLETED, FAILED,
   CANCELLED. There is NO LOOKING_UP phase (the map-name
   lookup runs inside `teleport()` while phase is
   INITIATING), NO REQUESTED phase (`sendTeleportRequest`
   is instant; the nearest observable is CONTACTING), and
   NO IN_PROGRESS phase (PREPARING then ARRIVING). The
   overlay must never display one of those three names —
   the cycle-15 `LpTeleportPhase` already mirrors the trunk
   enum exactly, and this overlay section uses the same
   enum.
2. `attempt_id` is the monotonic id of the attempt the
   state belongs to, stamped by `startTeleportSession`;
   0 = unstamped (legacy). The shell never invents an
   attempt id, never resets the counter, never reuses one.
3. The session is cleared ~500 ms after completion — the
   trunk's literal `delay(500)` (`ViewerSession.kt:371-376`,
   unnamed literal). That value is SETTLED trunk behaviour,
   not undecided: the overlay observes the clear (a
   non-zero session read after teardown) and never drives
   it. Whether FAILED / CANCELLED sessions should also
   auto-clear — and at what value — is OPEN, as is whether
   the overlay auto-hides on a timer of its own; the single
   named OPEN constant `LP_TELEPORT_OVERLAY_AUTO_CLEAR_MS_OPEN`
   marks that seam, and no auto-clear symbol exists.
4. A guarded failure (`attempt_id >= 0`) applies only while
   the current session's id still matches; a stale
   attempt's failure is a silent no-op by design. The
   unguarded path (`LP_TELEPORT_ATTEMPT_UNGUARDED`, -1)
   keeps its legacy fabricate-on-null behaviour for message
   handlers and timeouts — the overlay must not "fix" it.
5. `lp_teleport_retry` fails SYNCHRONOUSLY when
   disconnected (no coroutine launched; the session is
   observably FAILED with error "Not connected to Second
   Life" and does not move afterwards). The overlay must
   not spin, poll, or time out waiting for async work on
   that path — the state after the call returns IS the
   state.
6. Lookup failures are reported via the session (guarded
   by the attempt id the `lp_teleport` call's
   `startTeleportSession` stamped), never via the
   `lp_teleport` return code. A stale-attempt lookup
   failure changes NOTHING in the overlay — not even the
   error line.

### Retry-enabled rule (the overlay's one derived rule)

Retry is enabled ONLY while the session is FAILED. The
rule is phase-based and covers the home branch too:
`retryTeleport`'s home branch re-issues the home request
through the same call, so the overlay must not offer
Retry (home or region) while an attempt is in flight.
The Android cycle-17 spec found the retry/home control
rendering always, including mid-flight — a real hardening
gap; this FAILED-only rule closes it on the Linux side.

This TIGHTENS the cycle-15 parameters doc §3, which also
allowed Retry during INITIATING — that wording is
superseded by this rule (K-TP-UI-1). The epoch guard
would contain the damage of a mid-flight retry, but the
overlay must not invite the race it exists to prevent.

A FAILED session whose error is "Not connected to Second
Life" still offers Retry: pressing it re-applies the
synchronous disconnected fail deterministically (the
session stays FAILED with the same error). The button
must show that state — it must NOT spin.

### Dismiss rule (explicit, shell-side)

Esc (or the overlay's close control) HIDES the overlay
only. Dismiss never cancels the teleport session, never
clears session state, never fails the session, and is
never persisted. Re-showing the overlay while the session
is active re-reads `lp_teleport_session` and shows the
live state. Dismiss is NOT cancel: no cancel symbol is
declared this cycle, and the overlay's Cancel action
stays specified-not-built.

## 3. Control map

Qt 6 widget equivalents. Linux parameters throughout:
resizable desktop child window, keyboard-first (Tab /
Enter / Esc), XDG config `~/.config/linkpoint/`, no
password stored anywhere in this surface.

### 3.1 Overlay window

- Control: a resizable child window of the main window
  (`QWidget` with `Qt::Window` flags, same pattern as the
  camera floater / LOD debug overlay — a desktop window,
  not a phone sheet). Title: "Teleport".
- Entry: the shell shows it when a teleport session
  starts; the user can also re-show it from the View menu
  / status bar while a session is active. When shown with
  no live session it renders "No teleport in progress"
  and nothing else — never a stale destination.
- Exit: Esc dismisses (hides, §2); the close control
  does the same. Closing on COMPLETED teardown is
  automatic: when the session read returns non-zero the
  overlay closes itself (or, if the user re-opened it,
  shows "No teleport in progress").
- Resizing: freely resizable; geometry persisted
  per-account (§5). Minimum size fits the destination +
  phase + Retry button without clipping.

### 3.2 Session rows

Read from `lp_teleport_overlay_state` (or the JSON
snapshot `lp_teleport_overlay_json`); the widget polls
the session on a short timer while visible and after
every Retry press — it is not pushed updates.

| Row | Value | Source |
|---|---|---|
| Destination | region / destination name | `destination` |
| Phase | INITIATING / CONTACTING / PREPARING / ARRIVING / COMPLETED / FAILED / CANCELLED | `phase` (never LOOKING_UP / REQUESTED / IN_PROGRESS — §2.1) |
| Progress | step percent | `step_percent` |
| Status | status text | `status_text` |
| Error | error text, only when FAILED | `error` (empty otherwise — a stale lookup failure leaves it empty, U-T3) |
| Attempt | NOT SHOWN | `attempt_id` is a diagnostic; the log / status bar may show it, the overlay never renders it as a number |

- The rows show the session's fields and the inputs that
  produced them together, so a user (and a tester) can
  see *why* the overlay is in its state. The widget never
  recomputes the phase or the error in the shell: if the
  base cannot report a field, that row shows "—".
- The phase label is the `LpTeleportPhase` name without
  its prefix, as the JSON snapshot carries it.

### 3.3 Retry button

- Control: a `QPushButton` "Retry", reachable by Tab,
  activated by Enter.
- Enablement: exactly `lp_teleport_overlay_retry_enabled`
  — 1 only while the session is FAILED (home branch
  included, §2). The widget re-reads after every session
  change and after every Retry press; it must never cache
  the value across a press (a retry flips the session to
  INITIATING, which disables the button again until the
  new attempt fails).
- Press: calls `lp_teleport_retry()` and then re-reads
  the session. INITIATING means the retry launched;
  FAILED + "Not connected to Second Life" means the shell
  is disconnected and the button must show that state —
  the button must NOT spin waiting for async work,
  because the disconnected path launches none.
- The button is DISABLED (not hidden) while an attempt
  is in flight, with the honest tooltip "Retry is
  available when the teleport fails" — hiding it would
  move the layout on every phase change.

### 3.4 What the overlay does NOT contain

- No Cancel button that tears the session down — no
  cancel symbol exists this cycle; Esc dismisses (hides),
  it does not cancel (K-TP-UI-2).
- No destination picker / region-name field — the
  teleport dialog's region-name field (Enter to start,
  cycle 15) is a separate surface; the overlay displays
  a destination, it does not pick one.
- No orbit / teleport-target control (U-66) — camera
  orbit and teleport-target selection are a later chunk.
- No landmark-retry control: the trunk has no
  session-level landmark teleport verb (no
  `ViewerSession.teleportToLandmark`; the wire message
  exists but no session verb), so there is no landmark
  retry for the overlay to offer. Recorded as pending
  the core export — never faked (K-TP-UI-3). The U-60
  `lp_teleport_to_landmark` starts a landmark teleport;
  it is not a retry.
- No auto-clear countdown display — the COMPLETED clear
  is the trunk's literal `delay(500)` (settled) and the
  FAILED / CANCELLED auto-clear is OPEN; the overlay
  shows no timer for either.

## 4. State machine

```
NO SESSION: overlay hidden (or "No teleport in
            progress" if re-opened manually)
        |
        | lp_teleport / lp_teleport_retry starts a session
        v
IN FLIGHT: overlay visible; phase INITIATING ->
CONTACTING -> PREPARING -> ARRIVING; Retry DISABLED;
Esc dismisses (hides only — session untouched)
        |
        | TeleportFailed / lookup failure (guarded, current)
        v
FAILED: error shown; Retry ENABLED (home branch too)
        |
        | Retry pressed, connected -> fresh attempt (new id)
        | Retry pressed, disconnected -> stays FAILED,
        |   "Not connected to Second Life", Retry stays on
        v
IN FLIGHT (fresh attempt) / FAILED (disconnected)
        |
        | arrival
        v
COMPLETED: shown at 100%, Retry DISABLED; session
clears after the trunk's literal delay(500) ->
NO SESSION (overlay closes itself)
        |
        | Esc at any point
        v
DISMISSED (hidden): session untouched; re-show
re-reads the live session
```

## 5. Storage (XDG)

Shell settings store under `~/.config/linkpoint/`:

- Overlay window geometry — persisted per-account
  (the camera-presets per-account precedent: UI state
  that belongs to the account's session). QSettings,
  account-scoped.
- NOTHING about the teleport session is persisted:
  destination, phase, attempt id, error, and retry
  state are session state, never written to disk. The
  last teleport destination is NOT persisted (the
  cycle-15 rule stands — the trunk keeps it in-session
  only; do not invent a teleport-history file).
- Dismiss state is session-only and is never persisted
  (§2): a dismissed overlay on the next login starts
  hidden because there is no session, not because a
  pref says so.

## 6. C-ABI surface (contract)

Declared in `include/linkpoint_base.h` (§ Teleport
overlay), over the cycle-15 contract (which stands
unchanged — header :2843–3007, verified at cycle start).

- `LpTeleportOverlayState`: `active`, `phase`,
  `destination[256]`, `region_name[256]`,
  `step_percent`, `status_text[256]`, `error[256]`,
  `attempt_id` (`int64_t`), `retry_enabled`
  (`int32_t`, 1 only while FAILED), `dismissable`
  (`int32_t`, 1 while a session exists).
- `lp_teleport_overlay_state(LpTeleportOverlayState* out)`
  → `int`: 0 + fill when a session exists, non-zero
  when there is no session or the base is not linked.
  NULL `out` returns non-zero without crashing.
- `lp_teleport_overlay_retry_enabled(void)` → `int`:
  1 when a retry is valid (session present AND phase
  FAILED), 0 when the base is linked but no retry is
  valid (no session, or the session is not FAILED),
  -1 when the base is not linked. The widget must
  re-read after every session change; never cache the
  value across a Retry press.
- `lp_teleport_overlay_json(char* out, size_t out_len)`
  → `int`: JSON snapshot (session-global convention,
  like `lp_lod_json`). Payload:
  `{"active":true,"phase":"FAILED","destination":"...",
  "region_name":"...","step_percent":0,
  "status_text":"...","error":"...","attempt_id":2,
  "retry_enabled":true,"dismissable":true}`. `phase`
  is the `LpTeleportPhase` name without its prefix.
  0 + fill when a session exists, non-zero otherwise.
  NULL `out` or `out_len` 0 returns non-zero without
  crashing; a buffer too small returns non-zero and
  leaves `out` untouched.
- `LP_TELEPORT_OVERLAY_AUTO_CLEAR_MS_OPEN = 1` — the
  single named OPEN constant. It marks ONLY the open
  decision: whether FAILED / CANCELLED sessions should
  also auto-clear and at what value, plus whether the
  overlay auto-hides on a timer of its own. The
  COMPLETED clear after the trunk's literal `delay(500)`
  is settled and is NOT covered by this constant.

Deliberately NOT declared: no auto-clear symbol; no
cancel symbol (`lp_teleport_cancel` / overlay cancel —
dismiss is hide, not cancel); no orbit /
teleport-target symbol (U-66); no landmark-retry
symbol (no trunk verb — pending the core export); no
live-feed symbol (the overlay polls, it is not
pushed); no renderer symbol; no back-off / retry-count
symbol (the failed-map retry has no back-off — trunk
honest limit, carried from cycle 15).

## 7. Test vectors U-T1–U-T8

Reproduced in `tools/teleport_ui_harness.cpp` against
the in-harness reference model (the stub has no session
state); the live legs run the same vectors against the
real `.so`.

- **U-T1** — in-flight attempt shows, Retry disabled:
  start "Pailistia" → overlay active, INITIATING,
  destination shown, attempt 1, `retry_enabled` 0,
  `dismissable` 1; at ARRIVING 80% Retry is still
  disabled.
- **U-T2** — FAILED enables Retry; connected retry
  restarts: fail("Region not found", current id) →
  FAILED, error shown, Retry enabled; retry connected
  → fresh attempt (new id), INITIATING, error cleared,
  destination kept, Retry disabled again.
- **U-T3** — stale lookup failure is a no-op in the
  overlay: start "First Target" (id 1), start "Second
  Target" (id 2), fail("lookup failed", 1) → destination,
  phase, error, attempt id and `retry_enabled` ALL
  unchanged (still "Second Target", INITIATING, error
  empty, Retry off); fail("lookup failed", 2) → FAILED,
  error "lookup failed", Retry enabled.
- **U-T4** — disconnected retry stays FAILED, Retry
  stays on: FAILED session, retry disconnected → still
  "Retry Target", FAILED, error "Not connected to
  Second Life", Retry enabled; a second observation
  shows the same state (no async work launched).
- **U-T5** — dismiss hides, never touches the session:
  PREPARING 45%, dismiss → overlay hidden, session
  present, phase and attempt unchanged; re-show →
  same live state re-read; a dismissed FAILED session
  still offers Retry on re-show.
- **U-T6** — teardown read is honest; FAILED/CANCELLED
  auto-clear is OPEN: COMPLETED at 100%, Retry
  disabled; after the trunk's literal `delay(500)`
  clear → no session (overlay closes / "No teleport
  in progress"); `LP_TELEPORT_OVERLAY_AUTO_CLEAR_MS_OPEN`
  == 1, no numeric timeout, no auto-clear symbol.
- **U-T7** — display formatting from a canned payload:
  `{"active":true,"phase":"FAILED",
  "destination":"Pailistia","region_name":"Pailistia",
  "step_percent":0,"status_text":"Teleporting",
  "error":"Region not found","attempt_id":7,
  "retry_enabled":true,"dismissable":true}` renders
  the card with destination, phase, error and
  "Retry [enabled]" — and never the attempt id (7);
  no session renders "No teleport in progress".
- **U-T8** — home-branch Retry is gated to FAILED too:
  start "Home" → INITIATING, Retry disabled; at
  CONTACTING 30% Retry still disabled; fail → FAILED,
  Retry enabled; retry connected (home branch
  re-issued) → fresh attempt (id 2), INITIATING, Retry
  disabled again.

## 8. Key corrections (Android cycle 17)

- **K-TP-UI-1** — Retry is FAILED-only; the cycle-15 doc
  §3 wording that also allowed Retry during INITIATING
  is superseded. The home branch rides the same gate:
  the Android spec found the retry/home control rendering
  always, including mid-flight — a real hardening gap
  this rule closes on the Linux side.
- **K-TP-UI-2** — dismiss is hide, not cancel. Esc /
  close hides the overlay and never touches the session;
  no cancel symbol is declared this cycle and the
  overlay's Cancel action stays specified-not-built.
- **K-TP-UI-3** — landmark retry does not exist: the
  trunk has no session-level landmark teleport verb (no
  `ViewerSession.teleportToLandmark`; the wire message
  exists but no session verb). Recorded as pending the
  core export — never faked. The session state carries
  no origin flag, so the overlay cannot tell a landmark
  attempt from a region attempt; until the core exports
  the verb, Retry on a landmark session is unproven.
- **K-TP-UI-4** — phase enum: the trunk enum is
  INITIATING, CONTACTING, PREPARING, ARRIVING,
  COMPLETED, FAILED, CANCELLED (`Models.kt:105-113`).
  There is NO LOOKING_UP phase (the map-name lookup
  runs inside `teleport()` while phase is INITIATING),
  NO REQUESTED phase (`sendTeleportRequest` is instant;
  the nearest observable is CONTACTING), and NO
  IN_PROGRESS phase (PREPARING then ARRIVING). The
  cycle-15 `LpTeleportPhase` already mirrored the trunk
  enum exactly — verified at cycle start (header
  :2843–2851), no correction to it was needed — and the
  overlay must never display one of the three
  non-existent names.
- **K-TP-UI-5** — COMPLETED auto-clear is settled: the
  trunk clears a COMPLETED session after a literal
  `delay(500)` (`ViewerSession.kt:371-376`, unnamed
  literal). It is NOT undecided and is NOT covered by
  the OPEN constant. The OPEN decision is ONLY whether
  FAILED / CANCELLED sessions should also auto-clear
  and at what value, plus whether the overlay auto-hides
  on a timer of its own. No auto-clear symbol is added.

## 9. Gaps (carried)

- **G-TP-UI-1** — FAILED / CANCELLED auto-clear:
  whether they auto-clear and at what value is OPEN
  (K-TP-UI-5); the overlay's own hide timer is part of
  the same decision.
- **G-TP-UI-2** — landmark retry: no trunk verb; pending
  the core export (K-TP-UI-3). The overlay cannot
  distinguish a landmark attempt (no origin flag in the
  session state).
- **G-TP-UI-3** — no cancel symbol: the overlay's Cancel
  action is specified-not-built (K-TP-UI-2); the
  teardown rule (a guarded failure must not resurrect
  a cleared session) is already pinned by the cycle-15
  harness reference model.
- **G-TP-UI-4** — overlay poll cadence unmeasured: the
  widget polls the session while visible; the interval
  is the implementer's choice until the claim session
  measures it (the LOD overlay's 1 Hz precedent is a
  starting point, not a pin).
- **G-TP-UI-5** — orbit / teleport-target selection
  (U-66) is a later chunk; the overlay displays a
  destination, it does not pick one.

## 10. Verification

`tools/teleport_ui_harness.cpp` compiles clean
(`g++ -std=c++17 -Wall -Wextra`, zero warnings) and
runs against the stub: all stub checks pass (U-T1–U-T8
vectors against the reference model; every overlay call
fails honestly as `base_not_linked`). Local OpenSim
answers on `http://127.0.0.1:9000/` (HTTP 404 on `/` =
grid listening). `/tmp` harness binaries removed. See
`docs/VERIFICATION.md` (cycle-17 record).

Pending (honest, not faked): Qt 6 build (no Qt 6 on
VM); base `.so` link (no C ABI export yet); the live
teleport-overlay leg (U-T1–U-T8 vs a live session + the
grid-visible traffic check) waits on the `.so` + a live
session; the Qt 6 overlay widget + Retry button are
specified here, not built; FAILED / CANCELLED
auto-clear is OPEN; landmark retry is pending the core
export.
