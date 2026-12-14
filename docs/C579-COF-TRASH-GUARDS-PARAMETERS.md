# C579 — Current Outfit / Trash guards (Linux parameters)

Mirror cycle 579. Origin: Android PR #609, merge
`99cec99f6b63dc2602e3c359fc4e720cc41d3bd1`, head
`912f1198cd74f08b4e45390f8359dcaa641c91fb`, base
`a68d13fbb6b055a9bd2d4d42f929b4e441a7c6c4` (8 files, +658/−28):
Guard Current Outfit (`typeDefault == 46`) and Trash
(`typeDefault == 14`) in core and UI inventory flows.
Newest substantive landing between `507f9c0c` (PR #588) and
head `99cec99f` (compare ahead 32, 112 files; PRs #589–#621
also landed and remain queued for later cycles).

Linux prior art: InventoryTabs share caps and FT constants,
AisBatchCof COF sync, OutfitActions wear paths — but no
COF-subtree guard, no COF capabilities, no
resolved-target-in-Trash use gate, and `AT_LINK_FOLDER`
appended for any base outfit folder. Genuine gap, closed
contract-level in `include/linkpoint_linux/CofTrashGuards.h`
(decisions D-C579-1..8 in the header).

## Linux expression

- C++ + Qt 6 desktop, keyboard-first: guarded actions stay
  present-but-disabled in context menu/toolbar with tooltip
  and AT-SPI `aria-disabled` + reason, skipped in tab order,
  reachable via menu. Delete/F2/Ctrl+X no-op with a
  status-line reason inside Current Outfit.
- Folder/item capabilities, bulk-delete protection, toolbar
  creation and outfit-banner visibility, COF-sync
  `AT_LINK_FOLDER` self-reference guard, session-level raw
  mutation rejection before any repository/UDP call, and
  wear-outfit rejection for COF/Trash folders.
- In-world Trash (FT 14) is never conflated with XDG trash.
- Properties and Take Off/Detach remain available inside
  Current Outfit; Restore/Delete Permanently/Properties
  remain for trashed items; use actions (Rez/Attach/Wear/
  Add Layer/Unpack) are off when the item or its resolved
  link target is in Trash.

## Pending (honest label)

Contract-only: Qt 6 wiring and the base linuxX64/linuxArm64
`.so` via C ABI are U-66 pending; no live inventory wiring
is claimed. Camera-bookmark and Linux #549 remain owed
separately.
