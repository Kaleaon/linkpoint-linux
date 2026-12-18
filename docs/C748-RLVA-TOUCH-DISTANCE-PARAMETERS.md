# C748 — RLVa unknown touch distance distinct from zero (Linux parameters)

Mirror cycle 748. Origin: Android `4e9eea69`
"Keep unknown RLVa touch distance distinct
from zero" (queued in the c747 audit of
Android `4d898205..dce03e55`; newest Android
`dce03e55..053bcc00` / Apple
`081e91d8..a4477dfb` not audited this cycle —
keyword-alert cue `ae4a32f8`/`081e91d8` and
alert cue `a11b8a61` remain queued). Android
defect: `SharedMediaSheet` coerced an unknown
`maxDistanceMeters` to `0f`, so the
touch-blocked policy notice rendered a
fabricated "beyond 0.0 m" limit;
`SharedMediaRecovery.touchBlockedNotice` now
shows the distance only for a known finite
non-negative limit, with a new distance-free
notice string in all 11 locales.

Linux translation (Qt 6, mouse+keyboard,
multi-window panes, base linuxX64/linuxArm64
C ABI) — header-only policy
`include/linkpoint_linux/RlvaTouchDistancePolicy.h`,
ABI+stub `lp_c748_rlvatouch_*`. The RLVa reach
limit arrives from base; no wire protocol
invented — this governs only notice
presentation.

- D-C748-1 Unknown is not zero: distance shown
  only when known, finite and >= 0; unknown,
  NaN, +/-infinity and negative limits never
  render as a fabricated "0 m".
- D-C748-2 Genuine zero stays zero: known 0.0
  uses the distance notice with the zero
  argument intact; -0.0 normalises to +0.0.
- D-C748-3 Distance-free fallback KEY with no
  format argument; both notices are policy
  notices, non-retryable, touch stays blocked
  either way.
- D-C748-4 Qt objectName
  `rlva_touch_distance_status` + KEY only,
  polite AT-SPI announce, no focus steal;
  counters known/zero/unknown, teardown
  clears and refuses further notices.

Defects not copied: coercing unknown to 0,
rendering non-finite/negative limits, dummy
argument on the distance-free string,
English-only notice text, retry affordance on
a policy block.

Pending: Qt6/moc shared-media mount + base
.so RLVa reach feed + catalogue keys (U-66),
arm64 full-suite CI. #776 untouched.
