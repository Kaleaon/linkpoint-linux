# C772 — Same-position bearing unknown (Linux parameters)

Mirror cycle 772. Origin: Android `66bcaac7` "fix(ui):
same-position bearing is unknown, never North"
(c33cbdb8..8c27e147; ground-sit teleport queue `af0bbf05`,
Filament post-processing off on software GLES `403ffa68`,
and viewport test pins are queued, not this chunk).
Translated to Linux parameters: Qt6 desktop, mouse +
keyboard, resizable radar pane and avatar detail over the
base linuxX64/linuxArm64 C ABI (`lp_c772_sameposbearing_*`).
No protocol behaviour invented: offsets arrive from base;
this governs only whether a compass bearing KEY is
presented. Supersedes the c764/c765 zero rule (c764
`sectorFor(0,0)` read North; c765 detail zero explicitly
yielded the north KEY) — the exact defect Android fixed at
both `RadarAccessibility.compassBearing` and
`RadarElevationLogic.computeCompassBearing`.

## Decisions

- **D-C772-1 zero is unknown at both sites.** Exact zero
  offset (`dx==0 && dy==0`, either sign of zero) yields no
  bearing in the 8-point accessibility summary and the
  16-point avatar detail. Exact equality only — a tiny
  nonzero offset is a real bearing, no dead-zone.
- **D-C772-2 everything else unchanged.** Sector math exact
  (`atan2(dx,dy)`, 0=N(+Y) 90=E(+X), normalised [0,360);
  8-point `floor((deg+22.5)/45)%8`, 16-point
  `floor((deg+11.25)/22.5)%16`), c764/c765 catalogue KEYs
  exact, genuine north (0,+y) still North, non-finite
  still unknown. Same-position, non-finite and
  hidden-location are distinct reasons.
- **D-C772-3 presentation follows knowledge.** Summary
  bearing rides as one nested KEY argument only when
  known (else bearing-free summary, no dummy arg); detail
  shows bearing + separator only when location is shown
  and bearing known, role KEY always (blocked > friend >
  resident).
- **D-C772-4 consumer.** Qt objectName + KEY only, polite
  AT-SPI announce, no focus steal, keyboard-first radar
  pane; counters known/same-position/unknown; teardown
  clears counters and refuses every bearing (detail role
  still resolves).

Defects not copied: zero coerced to North at either site,
epsilon dead-zone, dummy bearing arg, English direction
literals, reason conflation.

## Pending (honest labels)

Qt6/moc radar-pane + avatar-detail mount and base .so
offset feed are U-66 contract-only; arm64 full suite CI
pending; #776 untouched. Queued next: GROUP_BAN_ACCESS
official 1LL<<51, ground-sit teleport queue, software-GLES
post gate.
