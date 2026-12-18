# C759 — Quick-reply toast policy (Linux)

Origin: Android `ba92e5d2` "Add quick-reply toast
policy for foreground IM/group messages"
(`fab5d174..ba92e5d2`, 1c/2f exact via PAT compare).
Apple `113df7ea..e5c9e55c` (RLVa always-run notice
in Quick Prefs) queued. Linux had no quick-reply
policy (grep-verified); this also lands the queued
toast-coalesce parity.

Desktop translation: Qt6 keyboard/mouse
multi-window over the base linuxX64/linuxArm64
C ABI. Android's open bubble becomes a
conversation open in a detached window; the toast
is a non-focus-stealing popup — Esc dismisses,
the reply field takes keys only on
click/activation, expiry pauses while hovered or
focused. No protocol behaviour invented — kinds
and conversation keys arrive as inputs.

## Decisions

- **D-C759-1 suppression, exact order.** Blank or
  invalid key, from-self, do-not-disturb, app not
  foreground (background arrivals belong to the
  notification path), notifications disabled,
  conversation muted, open in the focused window,
  open in a detached window, stale (age > 30000
  ms; a future timestamp is clock skew, not
  staleness). Keys normalise trim + ASCII
  lowercase; embedded whitespace/control refuses.
- **D-C759-2 coalesce.** Identity is kind +
  normalised key, never display text. A repeat
  inside 3000 ms folds into the matching visible
  toast and extends expiry to now + 10000 ms; a
  repeat whose toast is gone presents again,
  never swallowed. A visible match with no
  last-shown stamp still coalesces.
- **D-C759-3 presentation.** SHOW expires
  now + 10000 ms, saturating. Visible cap 2; a
  full cap requests evicting the oldest first.
  The cap counts max(host count, distinct visible
  keys). Age maths saturates at int64 extremes.
- **D-C759-4 consumer.** Qt objectName + KEY only
  (`quick_reply_toast_status` /
  `shell.chat.quick_reply_toast_status`), polite
  AT-SPI, no focus steal; counters shown/
  coalesced/suppressed/evictions; teardown
  refuses more. Sender id equal to self id
  suppresses even if the from-self flag was lost.

## Defects not copied

Expiry/age wrapping on overflow; a visible toast
duplicated when its stamp was missing; the cap
trusting an under-reported count; control
characters in a key forging identity; a self
message toasting on a lost flag; English literal
labels.

## Pending (U-66)

Qt6/moc toast mount, base .so IM/group feed and
catalogue keys are contract-only until the base
C ABI exports them. arm64 full suite CI pending.
#776 untouched. Queued: settings subtitle/category
l10n search, `@fartouch` l10n, Apple RLVa notice
`e5c9e55c`, contributor.
