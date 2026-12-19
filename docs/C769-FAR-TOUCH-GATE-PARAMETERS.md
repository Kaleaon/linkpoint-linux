# C769 — @fartouch blocked-touch host gate (Linux)

Origin: Apple 0ed2d705 "@fartouch blocked-touch notice
localized" (queued since c758; shell.rlva.far_touch_
blocked_notice in 11 locales, {distance} one-decimal,
quick-touch dispatch + host Touch gate pass locale).
c769 newest deltas carry no genuine user-facing change:
Android d413aeb6..97c25f04 = 3c/11f (UploadGridCapability
Pill extract refactor, Compose viewport test pins),
Apple 25121f4d..a9a2de93 = 1c/2f test stale-API fix.
Linux already had RlvaEngine touchAllowed/maxTouchDistance
and c748/c762 notice presentation, but no host gate joining
limit + pick distance + HUD/self exemption to the notice.

- D-C769-1: blocked iff limit known/finite/>=0, pick
  distance known/finite/>=0, not HUD/self-attached, and
  distance > limit + 1e-3 (shipped touchAllowed
  tolerance). Unset/unusable limit, unknown/non-finite/
  negative distance, HUD/self-attached never block;
  at-limit/within-tolerance proceed; genuine zero limit
  blocks any real distance beyond tolerance.
- D-C769-2: blocked carries exactly KEY shell.rlva.
  far_touch_blocked_notice with one {distance} argument,
  limit at one decimal ("2.5", -0.0 -> "0.0"), 11-locale
  catalogue (values U-66 pending). KEY only — no English
  fallback form. Allowed carries no key, no argument.
- D-C769-3: viewport quick-touch (mouse click) and
  pick-card/context-menu Touch action share the identical
  decision; policy notice, non-retryable, presentation
  never unblocks. Linux: menu Touch is keyboard-reachable,
  same gate as the click path.
- D-C769-4: Qt objectName + KEY only, polite AT-SPI, no
  focus steal, Esc/dismiss with owning window, counters
  allowed/blocked/exempt/unknown, teardown clears +
  suppresses notice while gate still blocks.

Defects not copied: nil-locale English literal; unknown
distance/unset limit blocking; HUD/self blocked; raw
limit substituted; dummy arg on allowed; retry on policy
block; call sites drifting apart.

Pending: Qt6/moc viewport + context-menu mount + base .so
RLVa restriction/pick feed + catalogue values U-66;
arm64 CI; #776 untouched.
Queued: Publish guardrail 42e385c5, contributor/filamat/
fingerprint+breadcrumbs/@recvim=n.
