# C730 — Outfit prefetch queue (Linux parameters)

Mirror cycle 730. Origin: Android head `99550b9d` "Queue
unloaded-link outfit prefetch behind active operation"
(range `9924e50a..99550b9d`, 28 commits; the rest is
localization-guardrail / server-DM / biometric-reason
merges, queued). Apple `d8817aa6..3b349bf6`
(@shownames/@showloc host consumption) stays queued.
Linux gap before this cycle: c476 fetch-need/capability
and c493 wear outcomes, but no prefetch queue and no
busy-flag generation guard (grep-verified).

## Contract mirrored

- **D-C730-1 queue classification.** Wear queues only
  when `hasItemFetchCapability && needsLinkTargetFetch`
  (c476 predicates); attach queues only when capability
  holds and the wearing-link resolver says `NeedsFetch`.
  The two predicates stay distinct. Admission order:
  not-connected first (never queued), idle proceeds
  immediately, busy + queueable queues quietly with
  Success, busy + resolved fails fast with the busy
  reason — user-operation exclusivity is preserved.
- **D-C730-2 busy-flag generation guard.**
  `withOutfitMutationLock` acquires the mutex, then sets
  busy + active folder under a state lock with a fresh
  generation; on release it unlocks **first** and only
  then clears busy/folder if its generation is still
  current. An observer that waited for idle therefore
  never hits the busy guard on a just-finished holder
  (the sequential-wear failure on `9924e50a`), and a
  finishing holder cannot clear a successor's flag.
  Generation is int64, saturating to refusal.
- **D-C730-3 queued completion serialization.** FIFO;
  no mutation/rez while the guard is held; each
  completion re-acquires under a fresh generation and
  only then wears/rezzes the fetched target. Disconnect,
  fetch failure, or a still-unresolved target drop the
  entry with no mutation. No dedupe and no queue cap
  exist upstream — duplicates queue and are counted; the
  unbounded queue is recorded, not silently "fixed".
- **D-C730-4 consumer / Qt plan, counters, status,
  teardown.**

## Linux parameters

Qt 6 desktop, resizable multi-window, mouse+keyboard
first, AT-SPI, XDG. One session model shared by every
window (the guard/queue are session state, not per-dock).
Outfit/inventory `QDockWidget` context menus keep
Wear/Attach enabled for a queueable unloaded link while
busy, showing **pending** — queued Success is never
rendered as done (c476 defect b). Resolved items show
the busy reason key and fail fast. Queueing emits one
polite AT-SPI announcement naming the item (never
assertive, never per tick); focus is never stolen; Esc
does not cancel a queued prefetch (no cancel verb exists
upstream, none invented). Strings are localization keys
only (`shell.outfit.*`); the base catalogue must gain
them before the Qt mount ships — no English literals.

## Defects not copied

Busy flag cleared before unlock (idle-then-busy race);
queued Success presented as completed wear; English busy
text baked in (key only). Recorded upstream properties,
not hidden: no queue dedupe, no queue bound.

## Pending (honest)

Qt6/moc outfit-dock mount, base `.so` session/inventory
feed (FetchInventory2/AIS caps, rez/wear verbs stay
base-side), base catalogue keys — U-66 contract only.
arm64 full-suite CI pending; #776 untouched. Queued:
Apple @shownames/@showloc host, Android biometric
announce-once + localized failure reason, localization
guardrails, server-DM merge.
