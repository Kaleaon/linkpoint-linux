# C703 — Cockpit cross-pane drag-and-drop (Linux)

Mirror cycle 703. Newest Android `879a2f03..3139bdc7` is three
guardrail commits (themed dropdown/shape tokens, themed
checkbox/tab-row wrappers, LSL field + Buy-chip accessibility
labels; Linux `ThemedGuardrails` c553 already carries that
contract) and Apple `4bbb7848..bd9ba42a` is the IM thread
switcher strip G-698-1 (Linux `BoundedSwitcherOverflowPolicy`
c698 already) plus SwiftFormat fixes. Both duplicate/trivial
for Linux, so this leg advances the queued #1252 remainder:
cross-pane drag-and-drop (Android PR #1252; iOS
`CockpitDragDropPolicy` @`bd9ba42a` semantics). c702 landed the
stylus half.

## Linux parameters (Qt6 desktop, never a copy)

- `QDrag` + typed `QMimeData`
  (`application/x-linkpoint-inventory-item`) between inventory,
  world viewport and chat panes — docked split or detached
  windows of the same session. Mouse drag with a 4 px
  Manhattan threshold; Escape cancels.
- A drop never consumes the inventory item: proposed actions
  are Copy (rez/wear/share) or Link (landmark into chat),
  never Move. External drags (files, `text/uri-list` from
  other apps) are refused, never guessed.
- Every verb has a keyboard/menu equivalent — nothing is
  drag-only for keyboard or AT-SPI users.

## Decisions

- **D-C703-1** source enablement + payload: co-visible panes
  only, no multi-select, not busy; empty id or blank name
  never starts a drag.
- **D-C703-2** world routing: object → rez, texture → apply
  only to a modifiable prim, wearable → wear; RLVa blocks
  each verb independently; landmark/other rejected.
- **D-C703-3** chat routing: landmark inserts its link;
  transferable + copyable items confirm before sharing;
  no-copy, RLVa share block, or no active thread rejected.
  A pending share clears on disconnect/logout/account switch.
- **D-C703-4** consumer counters/status/teardown + keyboard
  alternative plan.

## Pending (honest labels)

Qt6/moc drag mount + base `.so` inventory feed are U-66
contract-only; arm64 full suite is CI-pending. #776 untouched.
