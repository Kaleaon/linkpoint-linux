# Session scope — linkpointMainScope() parameters (mirror cycle 42)

Mirror target: base `linkpointMainScope()` shell helper, landed in
linkpoint-base remote main f251ca87 (Dec 1, 2026, 16:48 CST) — one file,
`src/commonMain/kotlin/app/linkpoint/core/ShellScope.kt`. Linux chunk:
record the session scope in the C ABI contract. No base work this cycle;
no WORK-QUEUE claim; base-seed untouched (U-67 in flight there).

## 1. Base surface (pinned, read-only)

`ShellScope.kt` (remote f251ca87, read via the GitHub API — the local
base-seed checkout is behind remote and does not have the file):

```kotlin
package app.linkpoint.core

import kotlinx.coroutines.CoroutineScope
import kotlinx.coroutines.MainScope

/**
 * The session scope for shells that cannot construct one themselves.
 *
 * The Apple shell (Swift) has no way to build a [CoroutineScope]:
 * kotlinx.coroutines' `MainScope()` factory is not re-exported
 * through this framework's generated header (only types the core's
 * own public API references are), so the core hands shells a scope
 * here. Android/Windows shells running Kotlin call `MainScope()`
 * directly and do not need this.
 */
fun linkpointMainScope(): CoroutineScope = MainScope()
```

`ViewerSession` ctor (base `ViewerSession.kt:97-105`, local base-seed,
read-only):

```kotlin
class ViewerSession(
    private val http: Http,
    private val scope: CoroutineScope,
    private val circuitFactory: (CoroutineScope, String, Int) -> Circuit = { s, h, p -> Circuit.to(s, h, p) },
    ...
```

Scope is the 2nd positional parameter. The helper exists because Swift
cannot build a `CoroutineScope`; Kotlin shells call `MainScope()`
directly and do not need it. Linux is C++ and is in the same position
as Swift — it cannot build a `CoroutineScope` either — but unlike the
Apple shells it never sees the Kotlin type at all: the scope never
crosses the C ABI. The `.so` owns it end to end.

## 2. The contract (header section "Session scope", mirror cycle 42)

1. **The shell never constructs a CoroutineScope.** No scope value is
   passed across the C ABI in either direction, and no `lp_*` symbol
   takes or returns one.
2. **`lp_login` creates the scope.** The base-side export builds its
   `ViewerSession` with `linkpointMainScope()` as the scope argument —
   one FRESH scope per login.
3. **`lp_logout` cancels the scope.** Session-scoped work (caps polling,
   circuit keep-alive, macro callbacks, animation clocks) stops with
   the session; nothing outlives `lp_logout`.
4. **A second `lp_login` after `lp_logout` gets a FRESH scope**, never a
   reused or already-cancelled one. Reusing a cancelled scope would
   silently drop every coroutine the new session launches.
5. **Scope lifetime is session lifetime, NOT window lifetime.** The Qt
   session window may open and close while a session lives, and the
   login window exists before any session exists. Never tie the scope
   to a `QWidget`'s lifetime.

## 3. Why there is no `lp_session_scope_*` symbol

Deliberately not declared. The scope is an internal detail of the
export's session construction, not a shell-callable operation, and this
header already has the session verbs: `lp_login` creates the session,
`lp_logout` destroys it. Adding `lp_session_create` /
`lp_session_destroy` would invent a second, parallel session-lifecycle
API that no shell calls and no base code implements — and adding an
`lp_session_scope_*` getter would hand the shell a value it cannot use
(a Kotlin `CoroutineScope` has no C representation). The rule in §2 is
the contract the export must satisfy; the harness checks its observable
shape against the stub.

No Kotlin/Native `@CName` spelling is invented here:
`linkpointMainScope()` is a plain commonMain Kotlin function, already
landed in base. The only spelling still to confirm on a real build is
the generated-header name the Apple shells see — a
TODO(first-Xcode-build) for iOS/macOS, not a Linux concern.

This section adds ZERO counted names to the freeze (214 standalone /
224 standing order, unchanged).

## 4. Linux consumption (Qt 6)

- `SessionController::login` already calls `lp_login` on a worker
  thread (`src/SessionController.cpp:55,82`) and `lp_logout` on teardown
  (`:140`). No call-site change: the scope rule lives inside the
  export, behind those two verbs. The controller must NOT cache any
  scope handle, and must NOT assume a scope survives logout — after
  `lp_logout`, the next `lp_login` is a new session with a new scope.
- Login window vs session window: the login window (`LoginDialog`) runs
  before any session exists and therefore before any scope exists; the
  session window runs inside the session. Closing the session window
  does not end the scope — only `lp_logout` does. The existing logout
  teardown order (stop 3D/inventory/search/profile/area-search/audio,
  then `lp_logout`, then return to the login window) already matches
  this: teardown happens while the scope is still alive, and the scope
  dies last.
- XDG config (`~/.config/linkpoint/`), password-never-stored, and
  keyboard-first login are unaffected — the scope carries no
  credentials and no UI state.
- Resizable desktop window: window resizes never touch the scope.
  A scope is per-session, not per-window and not per-frame.

## 5. Traps (do not copy)

- Do NOT construct a scope on the shell side (no `MainScope()` call in
  C++ — there is nothing to call it on; the type does not exist here).
- Do NOT reuse a scope across logout/login. A cancelled scope accepts
  launches and drops them silently — the failure mode is a session
  that logs in fine and then never receives caps events, chat, or
  circuit traffic.
- Do NOT tie the scope to a window, a widget, or the application
  lifetime. The application outlives the session (login window after
  logout); the session window may be rebuilt while the session lives.
- Do NOT read the Apple shells' generated-header spelling off this
  contract — Linux has no generated header. The Apple spelling is
  confirmed on their first Xcode build.

## 6. Live legs (not claimed)

- L1: `lp_login` against the real `.so` creates a live session whose
  scope delivers caps events and chat (proves the export passed a live
  scope, not a cancelled one).
- L2: `lp_logout` then a second `lp_login` — the second session
  receives caps events and chat (proves a fresh scope per login).
- L3: after `lp_logout`, no session-scoped work fires (no caps
  polling, no circuit keep-alive) — proves cancellation on destroy.
- All three wait on the base C ABI export (link the real
  `liblinkpoint-base.so`) + a live session on the local OpenSim.
  No live leg is claimed by this cycle.
