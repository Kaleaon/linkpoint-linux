# C521 — Rebind dialog input forwarding (Android PR #346)

Mirror cycle 521, Linux leg. Origin verified read-only via PAT
`gh.py GET /repos/Kaleaon/Linkpoint-Android/pulls/346` (+`/files`,
GH_LIMIT=1000000): merge `df87b300202b885ca9e08582f07ba0193891f95e`,
head `012447e65502e30abc82ca4f8c548ef01aa49f10`, base
`4d6b9f65d89ce55e1e03776508bd6e72abe76e0c`, 4 files +124/-11.

## What Android did

The hardware-rebind modal (`ControlsSettingsScreen`) is a Material 3
`AlertDialog` — a separate dialog `Window` with its own
`Window.Callback`. `MainActivity` intercepts keys/generic motion only
on the activity window, so hardware keyboard and gamepad input never
reached `host.worldInput` while the dialog was focused. PR #346 wraps
the dialog window's callback (found by walking ancestors for a
`DialogWindowProvider`) forwarding `dispatchKeyEvent` and
`dispatchGenericMotionEvent` to the world-input controller; consumed
events short-circuit, unconsumed delegate to the base callback;
dispose restores the base callback only if the wrapper is still
installed; missing dialog/callback skips safely. Esc/Back cancel,
Tab/Shift+Tab focus, and Enter/Space activation survive because the
sink returns false for non-captured navigation keys.

## Linux translation (D-C521-1..7, `RebindDialogInput.h`)

Qt6 `QDialog` is likewise a separate top-level window (Wayland
xdg-toplevel / X11 window), keyboard-first: while capture is armed,
key AND generic-motion (evdev gamepad axes/buttons) events at the
dialog go to the capture sink first; consumed short-circuits,
declined delegates to the base dialog handler, never double-delivered.
Nav keys (Esc/Back/Tab/Shift+Tab/Enter/Space) bypass the sink by
default so a sink bug cannot trap focus; binding them needs the
explicit XDG `controls/rebind_capture_nav_keys` opt-in (default
false) — a recorded divergence, since Android cannot bind Escape
through this path at all. Install skips safely with no dialog window
or no base handler; double-install on one dialog is refused; restore
is identity/token-checked and never clobbers a successor wrapper;
dialog discovery walks ancestors per install, never cached.
Acceptance policy: key/button press only (no release, no
auto-repeat), axis deflection |v| >= 0.5. Sink identity pinned at
install. Filament Vulkan surface untouched (input-only); Wayland
keyboard grab is compositor-owned — no global capture assumed.
Base linuxX64/linuxArm64 `.so` C ABI: `lp_c521_rebindinput_*`.

## Defects not copied

Wrapper installed from the composition content slot (recomposition
churn); `remember()`-cached dialog window can go stale on reparent;
Escape/Tab unbindable with no opt-in; no double-wrap guard;
generic-motion forwarded with no repeat/deadzone acceptance policy.

## Remainder (recorded, unmirrored)

The same PR's `VoiceController.kt` changes (+39/-9): mirror-job
collectors guard on session identity, start UNDISPATCHED, and
teardown cancels + joins mirror jobs under `NonCancellable` before
resetting state. That is a voice-session slice, not rebind input —
queued separately, not scope-crept into this leg.

## Pending (honest)

Qt6 QDialog event-filter wiring, evdev gamepad polling, base `.so`
link, and a live X11/Wayland capture leg are pending. Contract-only,
labelled as such; no Qt or live-input claim. Camera-bookmark Linux
leg still owed.
