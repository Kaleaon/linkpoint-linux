# C507 — Disconnect ordering / retry cancellation / status sync (Linux parameters)

Mirror cycle 507. Android PR #380, merge
`b90f15c10a6986251f0fd641bec52b21e57d8d7f`, head
`0255b38f7d58865682a7eec69a3bbe36ce4a7323`, base
`44013776dca9b1a356f6cefb5a27e1a70d76a6e4`, 2 commits,
8 files +678/-93, read exact via PAT (`gh.py` GET
pulls/380 + pulls/380/files, GH_LIMIT=1000000).
Policy header: `include/linkpoint_linux/DisconnectOrdering.h`
(D-C507-1..7). Credits cycle-426 background session /
auto-relogin — its `remember=true` pin is superseded by
D-C507-4 — and cycle-424 handover. Camera-bookmark
Linux leg still owed; not claimed here.

## Pins

- **Kick ordering (D-C507-1):** `KickUser` emits
  `Disconnected(reason, kicked=true)` *before* teardown
  flips state to DISCONNECTED; blank wire reason falls
  back to "You were disconnected by the simulator";
  teardown preserves voice intent.
- **Kick stops reconnect (D-C507-2):** the notice
  handler itself sets `lastDisconnectWasKick`, clears
  `userWantsConnected`, cancels auto-reconnect and stops
  the service — no reliance on collector ordering.
- **Attempt watchdog (D-C507-3):** poll 500 ms, bound
  45 s. CONNECTED wins (even at loop exit); NeedsMfa
  aborts and stops the service; Failed+DISCONNECTED
  retries plainly; timeout/intent-revoke cancels the
  login job + session connection and resets login UI to
  Idle before RETRY.
- **Credentials/remember (D-C507-4):**
  `canAutoReconnectCredentials` — null grid or blank
  name never; secret, or hosted `Grid.LOCAL` (key
  `local`) with an active local secret. Retained
  remember flag from login, passed to reconnect (never
  hardcoded true), cleared on logout/alt-switch.
- **One status sync + explicit clears (D-C507-5):**
  single sync path; `clearStatusText`/`clearNowPlaying`/
  `clearVoiceCallLabel` distinguish "clear" from
  "absent = keep last"; blank provided status collapses
  to the default, blank labels to null (pinned).
- **Wake refcount (D-C507-6):** reason→count map,
  blank→`handshake`, underlying lock released only when
  the map empties.

## Linux translation (Qt 6, desktop)

No foreground service or partial wake lock on desktop:
one status-sync function feeds status bar / tray /
desktop notification (multi-window, mouse/keyboard,
AT-SPI announcements for the kick reason), the reconnect
QTimer is cancelled in the kick handler, the 45 s
watchdog runs the D-C507-3 cleanup, and the refcount map
guards a logind/XDG inhibitor cookie. Filament/Vulkan
and the base linuxX64/linuxArm64 `.so` C ABI are
untouched by this chunk. **Qt wiring pending —
contract-only, labelled**; no `src/` surface consumes
this yet, so none is faked.

## Defects not copied

10, recorded in the header: droppable `tryEmit` kick
notice, kick retaining secret/remember, revoke-returns-
RETRY + MFA abort without cancellation, poll
quantization, whitespace secret / presence-only local
secret, clear-to-default status, async sync overtaking
stop + start-path equivalence not in the diff, hardcoded
English strings, unknown-reason wake release, source-text
test assertions.
