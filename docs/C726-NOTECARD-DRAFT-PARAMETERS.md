# C726 — Notecard draft persistence + guards (Linux parameters)

Mirror cycle 726. Android `28f2ea74..e4d53fec` is refactor/CI
only (PR #1680 decompose oversized composables, opt-in compose
metrics, 600-line CI ratchet, test guardrails — no user-facing
contract), so this leg advances the queued parity item:
notecard draft persistence + guards from Android `937ba33d`
(PR #1738, c724 origin spec; c725 Windows spec). Linux had no
notecard-draft policy (grep-verified).

## What changed upstream

The Android editor draft (mode, title, body, attachments,
attach-picker, discard-confirm) survives process death and
rotation, keyed `create:<folderId>` / `edit:<itemId>`, compact
ids/text only, embedded items in a stride-8 flat encoding
(malformed payload decodes to an empty list), and the item is
re-resolved by id on restore (a deleted item resolves to null
cleanly). The 65,536-byte UTF-8 body limit (SL
`MAX_NOTECARD_TEXT_LENGTH`) is enforced at three layers —
parser constant + byte counter + validation, session
create/update before upload, and a UI counter
`n / 65536 bytes` with over-limit error and a polite status
naming the overage; save is gated on `byteCount <= maxBytes`.
Bytes, not chars. Save is disabled while not CONNECTED with a
reconnecting banner, and the click handler re-checks the
connection at click time (not render time) with a localized
notice. The dirty check compares against the localized
default title.

## Linux translation (Qt 6 desktop parameters)

- No Bundle/`rememberSaveable`: the draft autosaves
  (debounced on edit, on window deactivate, and on
  close-request) to per-account XDG state via atomic
  temp+rename, keyed `create:`/`edit:` plus the account
  generation. Restore happens on editor open; the item is
  re-resolved by id through the base `.so` (U-66).
- A deleted item on restore is offered as a new-create copy —
  work is never silently dropped. Malformed embedded records
  are quarantined and named in a banner; the whole list is
  not silently emptied.
- Bounded by construction: title ≤ 255 bytes, ≤ 64
  attachments, local body ≤ 4×65,536 bytes, size checked
  before write. An over-limit draft still persists locally
  with its over-limit flag so work is never lost, but
  save-to-grid stays gated.
- One wire count: the gate counts the exact serialized wire
  payload (attachments included); the counter, the gate, and
  the upload all use that single count. Counter text is
  `n / 65536 bytes`; overage is announced via AT-SPI polite
  status. Strings en/fr/ja.
- One connection truth: a single session-state source feeds
  both the render gate and the click-time re-check. Every
  gate input is a required field of `SaveGateInputs` — no
  default that bypasses a guard. Ctrl+S is gated exactly
  like the Save button. Esc on a dirty draft opens the
  discard confirm with keep-editing as the default; a clean
  Esc closes. The same draft key open in a second window is
  read-only with a banner (no last-writer-wins clobber).

## Defects not copied

- D1 Silent truncation of `initialText` / dropped
  `rawInvItemBlock`, restored embedded block always null —
  a restored draft could differ with no signal. Linux names
  any un-restorable part in a banner.
- D2 Unbounded body in saveable state (Bundle blow-up).
  Linux is file-backed with bounded fields and a pre-write
  size check.
- D3 `canSaveNotecard` defaults `byteCount=0`,
  `isConnected=true` — unsafe defaults bypass both guards.
  Linux requires every input.
- D4 Two connection truths (render `CONNECTED` vs click
  `isConnected()`). Linux uses one source for both.
- D5 UI counts the wire body while core validates plain
  text, so wire expansion past 65,536 could slip through.
  Linux counts the exact wire payload once.

## Verification

Policy header `include/linkpoint_linux/NotecardDraftPolicy.h`
(D-C726-1..4), ABI + stub `lp_c726_notecarddraft_*`, checks in
`tools/build_manifest_harness.cpp`. Qt6/moc editor mount +
base `.so` inventory/session feed remain U-66 contract-only;
arm64 full-suite CI pending; #776 untouched.
