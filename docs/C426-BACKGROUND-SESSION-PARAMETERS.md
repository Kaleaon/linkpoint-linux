# C426 — Background session / notifications / auto-relogin (Linux parameters)

Mirror cycle 426, sub-chunk A only of Android
`e2584fd5bd8072965afb53e2838e0ac2734b96fa` (issue sweep +
Lumiya-style background session). The crash-fix sub-chunks
(#71/#55/#50/#37/#44/#51) are separate targets, not here.
A hunks read exact via the PAT route: `Prefs.kt`,
`ViewerService.kt`, `ViewerHost.kt`,
`GraphicsSettingsSection.kt`, `MainActivity.kt`,
`LocalGridService.kt`, `AndroidManifest.xml`.

## Pins (verbatim from A)

| Pref key | Default | Toggle in A |
|---|---|---|
| `auto_reconnect` | ON | yes |
| `notify_im_group` | ON | yes |
| `notify_local_chat` | OFF | yes |
| `keep_wifi_on` | ON | **no** (D-C426-3) |

- **Auto-relogin** is the final fallback behind cycle-424
  PR72 handover recovery. It schedules only when the session
  *was* connected, the user still wants to be connected, and
  the pref is on — never after explicit logout or alt-switch.
  Up to **10 attempts**, **3 s** delay before each, login at
  start location **`last`**, `remember=true`, empty MFA token,
  ToS accepted, save-password pref passed through. Each
  attempt is polled every **500 ms** for up to **45 s**:
  CONNECTED stops with success, NeedsMfa stops the whole job,
  Failed+DISCONNECTED breaks to the next attempt. After 10
  attempts it gives up (breadcrumb pinned in the header).
- **Retained secret is memory-only**: grid + name + secret are
  retained on login submit; logout and alt-switch clear the
  secret and cancel the job (grid/name are *not* cleared by
  A — pinned, not "fixed"). If the retained secret is empty,
  the existing opt-in saved password is the fallback; nothing
  new is persisted.
- **Notifications** post only while not in the foreground.
  IM and object-IM plus group chat follow `notify_im_group`;
  local chat follows `notify_local_chat`; system and outgoing
  messages never notify. The first chat emission is history
  (seeds the last id, never notifies); a first-seen group
  seeds its count the same way. Shaping: channel
  `messages`/`Messages`, id `2000 + (hash & 0x3FF)` (fallback
  hash 100), content text capped at 240, big text at 1000,
  blank title falls back to `Linkpoint`, group title is
  `<group> · <from>` with `Group` fallback.
- **Status text**: non-blank status (e.g. `Reconnecting…`)
  wins over `Connected`; voice/media parts append after.

## Linux translation (never an Android copy)

- No foreground service, `START_STICKY`, WifiLock, Android-15
  dataSync `onTimeout`, or manifest permissions — those have
  no Linux counterpart (D-C426-2, pinned as a constant).
- The session lives in the Qt process. Closing or minimising
  the main window goes to the **system tray**
  (`QSystemTrayIcon`, `setQuitOnLastWindowClosed(false)`) and
  does **not** log out; explicit Quit/logout does, clearing
  the retained secret exactly as A does.
- Keep-connection ON maps to a **logind idle/sleep inhibitor**
  plus tray presence while connected — never a Wi-Fi lock.
  The pref key stays `keep_wifi_on` for cross-shell parity.
- Notifications go through `QSystemTrayIcon::showMessage` /
  freedesktop `org.freedesktop.Notifications`, gated by
  window active vs minimised-to-tray instead of Activity
  `onStart`/`onStop`. Initial foreground state is true.
- Prefs live in XDG `~/.config/linkpoint/` via `QSettings`
  under the same keys; the three toggles sit in Preferences
  with A's verbatim titles/summaries (D-C426-5). Desktop
  layout: resizable window, keyboard-first Tab/Enter/Esc,
  no touch targets.
- Renderer: Filament on Vulkan is unaffected; backgrounding
  to tray pauses presentation, never the session.

## Decisions

- D-C426-1: `src/` has only LoginDialog/SessionController/
  main — no tray, chat, or settings surface yet — so this
  lands as C ABI contract + harness vectors, honestly
  labelled. Qt wiring is catch-up, not faked.
- D-C426-2: Android service/timeout/permissions have no
  Linux counterpart; the tray/inhibitor translation above
  replaces them.
- D-C426-3: `keep_wifi_on` has no settings toggle in A;
  Linux does not invent one this cycle.
- D-C426-4: notification shaping is pure functions; Kotlin
  `take(n)` counts UTF-16 units, as does `QString`.
- D-C426-5: toggle/status strings verbatim, including the
  `Reconnecting…` ellipsis and em-dashes.
- D-C426-6: forward/back untouched; no protocol behaviour
  invented — relogin reuses the standing login verb, and
  this contract declares no session/socket verb.

## Verification

`tools/background_session_harness.cpp` (pure resolvers
computed for real by the stub) covers defaults/keys,
toggles, schedule gate, attempt plan/fire/wait, retained
lifecycle, notification matrix, freshness, shaping, status
parts, keep-connection and close-to-tray. Full-suite counts
are recorded in `docs/VERIFICATION.md`. Pending: Qt 6 build
(no Qt 6 on this VM), base `.so` link, tray/notification/
inhibitor wiring, live relogin leg against a real region.
