# C648 — Inventory verbs ABI gate (Linux parameters)

Mirror cycle 648, Dec 15, 2026. Base 4fa5741c (s1352)
landed the task-inventory / notecard / give verbs in
commonMain `ViewerSession`; their shell surface arrives
through the future base C ABI (U-66). Cycle 647 landed
the Linux session-recovery consumer, but nothing gated
these verbs against it: a give issued while Detecting /
Reconnecting (or offline) would be dispatched into a
dead circuit — outcome ambiguous, a blind resend
duplicates the give — or surfaced as "rejected", a
false terminal verdict on an item the grid never saw.

## Decisions

- D-C648-1 Verb identity + idempotency class:
  `TaskInventoryRequest` and `NotecardFetch` are
  read-only/idempotent; `NotecardSave` is an overwrite
  (idempotent in effect, held for reconfirm after
  recovery so a stale editor cannot clobber a newer
  save); `NotecardCreate` and `GiveItem` are
  non-idempotent. Invalid verb ints refused, never cast.
- D-C648-2 Pre-dispatch gate order: invalid verb or
  arguments -> `Rejected` (terminal, session-independent,
  draft preserved to fix); logged out, capability absent
  (U-66 — no fabricated verb), Detecting/Reconnecting,
  offline, or recovery Failed -> `Unavailable` with a
  named reason, never Rejected, never dispatched. Only
  logged-in + online + Idle/Recovered + capability
  present dispatches.
- D-C648-3 Retry disposition by class: idempotent reads
  auto-retry on Recovered; save/create/give held during
  recovery need user reconfirm; Failed is manual-retry
  only; capability absence never auto-retries; logged-out
  intent expires (a give must not fire silently after a
  later login).
- D-C648-4 In-flight classification: grid refusal ->
  `Rejected`, terminal, reason verbatim; transport lost
  before send -> `Unavailable`, safe to retry any verb;
  transport lost after send / timeout -> reads
  `Unavailable` auto-retry, non-idempotent verbs
  `Unavailable` + `VerifyBeforeRetry` (the give may have
  landed; never auto-resent). Non-modal
  `inventory.verb.*` status keys; Unavailable preserves
  draft/intent.

## Pending (labelled, not claimed)

Qt6/moc compile, the real base .so inventory verbs, and
the Qt inventory surface consuming this gate are U-66
pending; arm64 full suite CI pending; #776 untouched.
Nothing dispatches a verb yet because no base feed
exists — the gate answers Unavailable/CapabilityAbsent
until it does.
