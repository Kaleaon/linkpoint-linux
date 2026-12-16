# C677 — Inventory share picker (Linux parameters)

Mirror cycle 677. Origin: Linkpoint-Android
`59167024..400e4663` (5 commits/26 files, exact via PAT
compare), genuine delta `8621cc13` "add shared inventory
share picker sheet to IM, profiles, and friends"
(PR #1178). The same range's gradle build fix (`760755af`,
PR #1189) and 11-locale string additions are build/resource
only. Apple `60772092..7073195e` head is a CI/localization
merge — no shell delta. Find Original (#1086) stays queued.

Linux gap was real: c562 owns the canonical give sender and
c473 the share guards, but no recipient-targeted picker,
browse/search filter, candidate evaluation, or
confirm/prefetch consumer existed.

## D-C677-1 — Recipient, entry surfaces, feedback

One shared picker for one recipient, opened from the 1-to-1
IM leading control, the friend detail chip, or the profile
dialog button — never a per-surface copy. Opens only while
connected, for a non-null, non-self recipient; a blank name
resolves via the known name, else "Resident". Android's
profile button shows for self and silently no-ops; that
defect is not copied — every surface hides/disables for
self + null alike. Outcome feedback carries recipient +
monotonic sequence; a surface consumes only its own
recipient's events past its last-seen seq, seeded at the
current seq so stale feedback never replays.
Disconnect/logout clears target + feedback together.

## D-C677-2 — Browse vs global search

Blank query browses direct child folders + direct items of
the current folder (name-sorted, breadcrumbs + up shown);
a non-blank query global-searches loaded folders (root
excluded) by name and items by name or description,
case-insensitive substring. Navigating into a folder
clears the query. Refresh is connected-only and forces a
folder fetch; otherwise fetch only when unloaded. Row icons
by asset type (texture/material/landmark/notecard/generic).
Qt parameters: `QDialog` (`inventory_share_picker_dialog`),
search field `inventory_share_picker_search`, keyboard-first
Tab/Enter/Esc, AT-SPI polite status announcements.

## D-C677-3 — Candidate evaluation

Item block order verbatim from Android
`shareValidationError`: library, Current Outfit, Trash,
link, non-transferable; no-copy transferable items flag
the confirm. Folder order: library, protected/system,
Trash, Current Outfit, then subtree scan — a link or a
non-transferable item anywhere in the subtree blocks with
its named reason; a no-copy descendant flags the confirm,
an unloaded descendant flags prefetch. Both flags only
when the folder can share. Blocked rows stay visible with
their reason and never dispatch.

## D-C677-4 — Consumer lifecycle

Item click: guard banner first, blocked reason inline,
no-copy opens confirm, otherwise dispatch at once. Folder
share always confirms; an unloaded subtree prefetches
first and the confirm stays disabled while verifying, on
prefetch error, on a re-evaluated block, while sending, or
when the recipient stops being eligible. Confirm
re-evaluates against current inventory — a folder that
gained a non-transferable item during prefetch blocks
instead of dispatching. Dispatch is single-flight through
the c562 canonical sender; success reports feedback and
closes, failure reports inline + feedback and stays open.
Cancel is refused while sending.

## Pending (honest)

Qt6/moc compile of the dialog, U-63 catalogue resolution of
the `inventory_share_picker_*` keys, and the base
linuxX64/linuxArm64 `.so` session/inventory feed are U-66
pending, labelled — no dispatch is faked here. Arm64
full-suite CI pending. #776 untouched.
