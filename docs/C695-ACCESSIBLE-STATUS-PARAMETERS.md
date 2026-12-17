# C695 — Accessible status wrappers (Linux parameters)

Mirror cycle 695. Source: pc `ad2964e1..7150e879`, genuine
slice `0bb83e98` (shared accessible status wrappers + IM/group
chat announcers). Apple `bdc437cd..ddf59f1c` is teleport-recovery
host wiring; Linux c692 policy exists, host mount U-66 queued.

Linux translation: Qt6 desktop, keyboard-first, resizable
multi-window, XDG config. Status label = QLabel/QAccessible
status role, error banner = alert role, status area = read-only
word-wrapped QPlainTextEdit; announcements ride AT-SPI live
regions. Qt6/moc mount + base .so feed pending U-66 — contract
only, not claimed. Arm64 full suite CI pending.

## D-C695-1 — Wrapper kinds + construction silence
Three kinds (label/banner/area), defaults `" "`/`""`/`""`.
Construction never announces; trimmed non-blank initial text
seeds last-announced. Non-focusable; area read-only, line-wrap,
word-wrap. Supplied accessible name preserved across
announcements; otherwise effective name follows last announcement.

## D-C695-2 — setText suppression + polite announce
Visible text always updates. Blank/whitespace resets
last-announced (same text re-announces after blank) and never
announces. Consecutive identical trimmed text suppressed.
New non-blank text announces politely, no focus theft
(WCAG 2.2 SC 4.1.3).

## D-C695-3 — announceError + chat announcer lifecycle
Error banner polite by default with duplicate suppression;
assertive only for blocking failures — re-announces identical
text and requests focus. Chat announcer: first snapshot is
scrollback baseline, never announced; live entries announce
`Incoming message from <sender>: <text>`; bursts inside the
throttle window arm the coalescing timer; `stop()` on window
close cancels timer, drops pending, silences later snapshots;
pane name preserved. Coalescing core credit: c497.

## D-C695-4 — Consumer
One of each wrapper + announcer, aggregate counters, status
key `shell.a11y.status_status`, dock `accessible_status_dock`,
focus shortcut Alt+A, teardown stops announcer timer first.
ABI `lp_c695_accstatus_*`.
