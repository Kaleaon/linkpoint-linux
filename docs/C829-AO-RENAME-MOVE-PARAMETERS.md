# C829 — AO rename-set + move up/down parameters (Linux)

Origin: Apple `9ae3f83f` (s1655 AO rename-set + move
up/down drawer facet, Android WorldAoDrawer parity,
landed mid-c828 unmirrored). Newest Apple
`9ae3f83f..d6d0d497` is CI-only (@MainActor tests +
reachability allowlist), no Linux facet. Linux gap:
c828 drawer without rename/move. Policy:
`include/linkpoint_linux/AoRenameMovePolicy.h`,
D-C829-1..4.

## Linux parameters (translation, not copy)

- Qt6 desktop, mouse+keyboard, resizable multi-window
  AO drawer (QDialog + QLineEdit rename, per-row move
  buttons, focus order = visual order, Enter saves iff
  non-blank, Esc cancels with no write); Filament on
  Vulkan over the linkpoint-base linuxX64/linuxArm64
  C ABI. Stable unlocalized objectNames; status not a
  live region.
- D-C829-1: rename dialog pre-filled with the active
  set name; Save enabled iff trimmed name non-blank.
  Rename lands only for a known set id, stores the
  trimmed name, persists + reevaluates; blank/unknown
  is a whole refusal, old name stands. Cancel writes
  nothing.
- D-C829-2: move reorders within one slot of the
  active set only; from/to in range and different,
  else whole no-op. Move-up disabled at index 0,
  move-down at the last index (both for empty/single
  lists). Landed move persists + reevaluates; no-op
  move does neither. Unknown slot invalid.
- D-C829-3: objectNames `ao_rename_set_button`,
  `ao_rename_set_name_input`, `ao_rename_set_confirm`,
  per-entry `ao_move_up_<asset-id>` /
  `ao_move_down_<asset-id>`; blank asset id gets no
  move identity.
- D-C829-4: 5 new `shell.ao.*` keys x11 KEY-only
  sorted (`move_down`, `move_up`, `rename_set`,
  `rename_set_save`, `rename_set_title`); move keys
  exactly one `%1$s`, entry name verbatim single-pass;
  rename keys no conversion. Missing locale shows the
  KEY, never English. Counters renames/moves/noops/
  refusals; teardown refuses further edits.

Defect not copied: Apple `moveAnimation` persists +
reevaluates even when the move no-ops — Linux no-op
moves write nothing.

## Verification / pending

Light only (disk 56G, barely above the 55G floor):
strict `-Werror` ASan+UBSan policy replica and
`g++ -fsyntax-only` on the stub TU. Full ctest and
build-manifest/count bump deferred (README stays c797
328/76100; c798-c829 manifest catch-up queued).
Qt6/moc AO-drawer mount + base `.so` feed (U-66)
pending; arm64 CI pending; #776 untouched.
Queued: AO 11 slots + controller runtime, voice-radar,
Experiences, object-detail, NoCapability, GGX, MCP
l10n/modal, chat-translation, EEP gate.
