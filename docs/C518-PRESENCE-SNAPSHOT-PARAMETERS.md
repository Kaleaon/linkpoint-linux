# C518 — Presence snapshot + throttler (Android PR #393 slice)

Mirror cycle 518, Linux leg. Android origin: PR #393
"Add Jetpack Glance presence widget and Quick Settings
tiles", merge `bf74eede33fc67e52c71c43c6c538b018f28ccb3`,
head `f481572131b16ed7849972574f2f39954a478627`, base
`671b9b4e3f4ee569fa9275c1f80d8d2ff0a301a4`, 19 files
+4908/-3290 (exact via PAT `gh.py pulls/393` + files; the
bulk is gradle verification-keyring churn for the Glance
dependency). This cycle mirrors ONE bounded slice: the
`SessionPresenceSnapshot` normalization, the 750 ms
`SessionPresenceThrottler`, and the widget/tile
presentation + toggle mapping. Glance/QS/ViewerService
wiring is recorded exact in `PresenceSnapshot.h` D-C518-6
and remains unmirrored. Camera-bookmark Linux leg still
owed.

Credits: c343 presence status/config, c512 background
notifications. No duplicate contract.

## Contract (D-C518-1..7 in the header)

- Disconnected snapshot collapses to OFFLINE wholesale;
  connected: region trimmed (blank → null, control
  chars stripped, 128-byte cap), counts clamped ≥ 0,
  muted forced off when voice inactive.
- Throttler: duplicate suppression; immediate bypass for
  connection/region/voice/presence changes and unread IM
  arrivals; 750 ms cooldown with trailing pending +
  flush; `minIntervalMs ≤ 0` falls back to 750; monotonic
  timestamps (Android wall clock not copied).
- Presentation: Offline / region / em-dash titles,
  Online/Away/Busy badge, unread badge absent/1..99/99+,
  world/chat/people destinations.
- Toggles: voice unavailable/inactive/active
  (Offline/Voice off/Muted/Mic live), away
  unavailable/inactive/active (Busy labelled distinctly),
  ONLINE→AWAY→ONLINE, click guards.
- Store: push-only, no polling; single-shot flush timer
  (Android never schedules its trailing flush — not
  copied); persisted connected state never trusted at
  startup (Android hydrates it as live — not copied).

## Linux parameters

One session, one store; all windows observe. Qt6 shell:
`QSystemTrayIcon` / D-Bus StatusNotifierItem where a host
exists, tooltip from the presentation model,
keyboard-accessible tray menu (Voice mute, Away toggle,
World/Chat/People raise), XDG state file
`linkpoint_session_presence`, monotonic clock. No tray
host (bare Wayland) never blocks presence — the in-window
status strip consumes the same contract. No Filament
surface.

## Verification / pending

`presence_snapshot_harness` (Qt-free, ASan+UBSan) covers
normalization, throttler boundaries/bypasses, presentation,
tiles/toggles, persistence guards, and the C518 C ABI
against the labelled stub. PENDING, contract-only
labelled: Qt6 tray/StatusNotifier wiring, base linux `.so`
link, live session leg. Remainder (Glance widget, QS
tiles, ViewerService/ViewerHost observers, deep links,
dependency churn) recorded in D-C518-6.
