# C691 — Find Original (Linux parameters)

Mirror cycle 691. Queued Find Original (#1086 class): from an
inventory link, resolve and reveal the original it points at.
Themed-button semantics not duplicated — ThemedGuardrails
(c553) already carries that core; Android burst remainder
stays queued.

## Decisions

- D-C691-1 eligibility: only item/folder links qualify;
  empty or all-zero linked id = MissingLinkedId; a link to
  itself = SelfLink; originals = NotALink (menu item hidden/
  disabled, never a silent no-op).
- D-C691-2 chain resolution: link→link hops followed to the
  original, max 16 hops (TooDeep), revisits = Cycle, missing
  hop = BrokenLink with the broken id reported and selection
  unchanged. Original in trash resolves but reveal is refused
  (OriginalInTrash) unless the caller explicitly opts in.
- D-C691-3 reveal plan: clear the inventory filter only when
  it would hide the original, expand ancestors root-first,
  then select + scroll into view + focus the tree. Refusals
  plan only a status report — selection never moves.
- D-C691-4 consumer: shell-fed index, revealed/refused
  counters, teardown clears the index and refuses after.

## Linux parameters

Qt 6 `QTreeView` inventory: context-menu action
`inventory_find_original_action`, label key
`inventory.find_original`, shortcut Ctrl+Shift+O, AT-SPI
action name from the same catalogue key, status key
`shell.inventory.find_original_status`. Ancestor expansion
is root-first so `QModelIndex` parents exist before children
are shown. No new XDG keys.

## Pending (labelled, not claimed)

Qt6/moc action mount + base .so inventory feed: U-66
contract-only. arm64 full-suite CI pending. #776 untouched.
