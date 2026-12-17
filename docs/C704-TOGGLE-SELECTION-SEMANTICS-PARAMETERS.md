# C704 — Toggle/selection semantics (Linux parameters)

Mirror cycle 704. Source: Android `3139bdc7..dc4cfe77`,
genuine slice `c72c68c5` (toggle/selection state in
semantics across 21 audited controls, 22 findings);
`dc4cfe77` is renderer guardrail test strings only.
Apple `c7091990..d6b242c1` is the G-695-1 IM/group
announcer host; Linux c695 announcer policy exists,
Qt host mount U-66 queued.

Linux translation: Qt6 desktop, mouse+keyboard,
resizable multi-window, AT-SPI. Checkable QAction /
QAbstractButton = QAccessible checkable+checked;
selected menu/list row = selected state; switch row
accessible name = row label; clickable expander row =
push-button role + expanded; decorative check glyph
hidden from AT-SPI. Qt6/moc mount + base .so feed
pending U-66 — contract only, not claimed. Arm64
full suite CI pending.

## D-C704-1 — Kinds + required channel
Menu/minimap/variant-button → selected; icon toggle /
switch → checked; expander row → expanded (+ button
role); attach button → enabled only. Roles: menu item,
button, switch per kind.

## D-C704-2 — Exposure plan
Plan exposes exactly the required channel with the
current on/off value, the kind's role, switch name
from its row label (blank label → no name, a finding),
decorative glyph always hidden, emphasis always
constant — style never duplicates a state channel
AT-SPI already carries.

## D-C704-3 — Visual-only audit
Findings: state conveyed only by check glyph / variant
swap / tint swap without the required channel;
unlabelled switch; role-less clickable expander;
attach emphasis swapping with enabled. Gesture-handler
semantics audit window: 90 lines back / 45 forward
(full modifier chain), outside = finding.

## D-C704-4 — Consumer
Audit + exposure counters, status key
`shell.a11y.toggle_selection_status`, object
`toggle_selection_semantics_status`, teardown zeroes.
ABI `lp_c704_toggle_*`.
