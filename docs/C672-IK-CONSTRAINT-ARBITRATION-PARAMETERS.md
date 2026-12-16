# C672 — IK constraint arbitration (Linux parameters)

Mirror cycle 672. Origin: Linkpoint-Android `228613a3..b18f4cb5`,
PR #1105 commit `5172327e` "Arbitrate IK constraints by per-joint
priority and track ease weight" (`AnimConstraints.kt` +260/-19,
`AnimationPlayer.kt` +96/-10, `AvatarRig.kt` +86/-4,
`AnimConstraintsTest.kt` +575), verified via the GitHub compare API.

## Gap

The Linux constraint contract (`LpAnimConstraintApplication`) carried
only the constraint and its sample time. Two animations constraining
one joint would both solve at full ease weight; a fading-out track's
constraint pulled as hard as a live one; nothing recorded which
priority owned a joint.

## Decisions

- **D-C672-1 — application metadata + solve order.** Each live
  constraint carries the owning animation's `basePriority`, the
  track's live `sequenceId`, and its current track ease weight
  (defaults 0 / 0 / 1, as Android). Solve order is descending
  `(priority, sequenceId)`, stable for equal keys. A non-finite track
  weight sanitizes to 0: a NaN ease suppresses, never poisons.
- **D-C672-2 — leftover joint weight.** A keyframe claim blocks only
  at strictly higher priority; a prior constraint claim blocks only
  at strictly higher `(priority, sequenceId)`. Equal priority shares
  the joint. Keyframe + constraint claims at the same priority are
  one animation's claim seen twice — the larger counts, not the sum;
  otherwise claims add, clamped to 1.
- **D-C672-3 — claim recording.** An applied constraint records its
  weight on every chain joint: higher priority replaces, same
  `(priority, sequenceId)` keeps the larger, anything else adds
  clamped. Keyframe ownership keeps the highest contributing
  priority (equal keeps larger, lower ignored, at/below the 1e-4
  skip threshold records nothing). Effective weight is
  `min(ease × track, smallest leftover across the chain)` — the
  most-claimed joint governs the whole chain.
- **D-C672-4 — frame consumer.** `FrameArbitrator` is per avatar pose
  evaluation: `beginFrame` clears claims, the player records keyframe
  ownership while blending, `arbitrate()` solves in stable descending
  order recording each claim before weighing the next, results
  aligned to input order. Verdicts distinguish `Applied`,
  `SuppressedZeroWeight` (fading/zero), `SuppressedByPriority`, and
  `InvalidChain` (empty, oversize > source+3, out-of-range, or a
  joint named twice). Teardown clears everything; nothing carries
  across frames or avatars.

## Linux parameters

Desktop keyboard/mouse shell, Qt 6 + Vulkan over the base
linuxX64/linuxArm64 C ABI. Arbitration is pure policy in front of the
existing constraint solver — no user setting is invented, priorities
come from the `.anim` data. The diagnostics projection is a plain
status line (`avatar.ik_arbitration.status`, object
`ik_constraint_arbitration_status`) for the avatar panel:
keyboard-focusable, contention named in text, never colour-only.

## Pending (honest)

Qt6/moc compile of any panel wiring and the base `.so` solver feed
are U-66 pending; the arbitrator is proven by the harness only.
arm64 full-suite CI pending. #776 untouched.
