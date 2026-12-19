# C771 — radial pie touch/sit RLVa slices (Linux)

Origin: Android c8428a69 "radial touch/sit slices announce
their RLVa max distance" (564b1029..c8428a69 = 17c; the rest
is concurrency test races, SwapChain/FXAA, viewport pins and
the GROUP_BAN_ACCESS bit fix queued below; Apple
f69a8a21..5289e648 = 1c stale-API test repair). Linux had
the c762 RLVa reach notices but no radial slice resolution.

- D-C771-1: eight slices, fixed order Touch/Pay/Profile/
  Mute-Unmute/Inspect/Track/Take/Sit, Android enable rules
  exact (inspect/track always; pay/mute need target id and
  not self-avatar; profile avatar->target else owner; take
  non-avatar + inventory actions).
- D-C771-2: touch and sit announce DISTINCT RLVa states —
  own max-distance KEY + 1 format arg when the limit is
  known/finite/>=0 (c762 keys), else own unknown-distance
  KEY, no arg. Unknown is not zero; genuine 0.0 keeps arg.
  Qt formats the arg via the catalogue; no English literals.
- D-C771-3: avatar / missing-target Unavailable takes
  precedence over RLVa state; other disabled slices read
  Unavailable; enabled slices carry no state; announcement
  never unblocks.
- D-C771-4: Qt objectName + KEY only, polite AT-SPI, no
  focus steal; keyboard ring steps to next enabled slice
  wrapping the 8-ring; counters resolved/touch-blocked/
  sit-blocked/unavailable; teardown clears + disables all.

Defects not copied: one generic RLVa string for both
slices; unknown coerced to 0; dummy format arg; English
literals; enabling a blocked slice to announce it.

Pending: Qt6/moc radial menu mount + base .so RLVa reach
feed U-66 contract-only; arm64 CI; #776 untouched.
Queued: GROUP_BAN_ACCESS official 1LL<<51 (Android
2ad4c1c5 — bit 47 is GP_MEMBER_VISIBLE_IN_DIR, never ban
access), Publish guardrail 42e385c5, contributor/filamat/
fingerprint+breadcrumbs/@recvim=n.
