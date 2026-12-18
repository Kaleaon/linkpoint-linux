# C724 — RLVa @standtp=n + forced-sit origin (Linux parameters)

Mirror cycle 724. Android `9992110a..937ba33d` is a
217-commit Stitch burst; the genuine contract mirrored is
`3f9383f5` "Enforce RLVa @standtp=n by centralizing stand
origin state in RlvaEngine" plus `814bffb3` "Track RLVa
forced sit origin in PendingSitRequest". Queued from the
burst: @camunlock, studio portrait light, NSD/NFC grid
discovery, Wear companion, task script permissions,
terrain chunks/texture arrays, region handoff coordinator,
and the rest.

## What changed upstream

`RlvaEngine` keeps one pre-sit stand origin (region handle
+ local xyz), recorded first-wins so seat-to-seat switches
keep the initial standing spot; handle 0 and non-finite
coords are rejected. Consuming always clears the origin
and yields a `ForceTeleport` only while `@standtp=n` is
active. Pre-sit capture prefers the live unparented
position, then the last tracked unparented position (its
region handle, falling back to current), then self/agent
position. Explicit stand-up and sim-observed unparenting
(outside region-crossing grace and the initial-sit wait)
consume only when the avatar was object-seated; a
triggered return teleport suppresses
ground-sit-after-stand. A timed-out object sit and a full
seated-state clear drop the origin without teleporting; a
session reset drops the last-unparented tracker. A forced
sit (`@sit:<uuid>=force`) carries `rlvaForced` through
request → autopilot, so the seat switch is not refused by
`@unsit=n`; a manual switch while seated still is, with
the "Standing up is restricted by RLVa" notice.

## Linux translation (Qt 6 desktop parameters)

- Stand button / keyboard stand key and sit menu actions
  route through `standUp` / `seatSwitchDecision`; mouse
  and keyboard are the input surfaces, no touch model.
- The return teleport is dispatched to the base `.so`
  session feed (U-66 contract-only); the shell never
  invents a teleport locally. Qt/moc mount pending.
- Capture source is tagged (`LiveUnparented` /
  `LastUnparented` / `Fallback`) so a fallback seated
  position is visible in diagnostics, not silent.
- Discarded origins (restriction lifted before stand)
  and forced-sit unsit bypasses are counted in the
  consumer; the unsit notice key surfaces via AT-SPI
  polite status (`rlva_stand_teleport_status`).
- arm64 full suite CI pending; #776 untouched.
