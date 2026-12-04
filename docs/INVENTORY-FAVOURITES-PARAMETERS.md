# INVENTORY-FAVOURITES-PARAMETERS.md — Inventory favourites + filter tabs (be19cf5b slice 3)

Mirror cycle 140, Dec 4, 2026. Source: linkpoint-pc remote main
`be19cf5b` ("Modernization pass 2: ..., inventory favourites +
filter tabs, ..."), local twin `c257520` in `~/workspace/linkpoint-repos-work/pc-seed`,
`Inventory.kt` — ONLY the inventory-favourites + filter-tabs slice.
O7-a slice 1 landed in cycle 138, chat modernisation in cycle 139;
the other bundle slices (minimap, adaptive quality, font scaling,
O4 panels) are queued for later cycles.

## What the PC slice does

Two pieces, both pure tree transforms plus one per-install file:

1. **Filter tabs** (`PcInventoryFilterTab`): one row of eight tabs above
   the inventory tree — ALL is today's behaviour; FAVOURITES keeps
   only starred items (and the folders on their path); the type tabs
   keep one asset family. The panel applies the text filter first,
   then the tab filter (`filterInventoryTree` then
   `filterInventoryTreeByTab` in `rebuildTree`).
2. **Favourites** (`PcInventoryFavourites`): a per-install set of item
   ids, starred from the Inventory panel with a "★ Favourite" button.
   Persisted as one id per line under a
   `# linkpoint-inventory-favourites v1` header via `AtomicFiles`
   (fail-open load — a corrupt file means no favourites, never a
   broken panel). Bridge-local by design: favourites are a viewer
   convenience, not grid state. The item list prefixes starred
   items with "★ ".

## The tab families (pinned numerically from Inventory.kt)

| Tab | Label | Asset types kept |
| --- | --- | --- |
| ALL | `All` | everything |
| FAVOURITES | `★ Favourites` | only ids in the favourites set |
| TEXTURES | `Textures` | 0, 57 |
| OBJECTS | `Objects` | 6, 49 |
| WEARABLES | `Wearables` | 5, 13 |
| MEDIA | `Sound & Anim` | 1, 20, 21 |
| SCRIPTS | `Scripts` | 10 |
| OTHER | `Other` | none of 0, 57, 6, 49, 5, 13, 1, 20, 21, 10 |

The matcher (`inventoryItemMatchesTab`) returns true for ALL and
FAVOURITES unconditionally — the id test lives in the tree filter,
not the matcher. OTHER is the exact complement of the ten named
members. The numbers 49 and 57 are pinned numerically from the PC
slice; do not rename them without checking `llassettype.h` (49 is
the mesh family member; 57 is the PC slice's second texture-family
member). The named constants in the header
(`LP_ASSET_TYPE_TEXTURE 0`, `SOUND 1`, `CLOTHING 5`, `OBJECT 6`,
`LSL_TEXT 10`, `BODYPART 13`, `ANIMATION 20`, `GESTURE 21`) are the
`llassettype.h` values the slice uses.

Tab order is the enum declaration order (ALL first, OTHER last) —
the PC iterates `PcInventoryFilterTab.entries` to build the row,
and the Linux tab row must iterate in the same order.

## The tree filter (Linux translation)

The PC filters a tree (`InventoryTreeNode`: folder + children +
items). The Linux inventory model is flat arrays
(`LpInventoryFolder` + `LpInventoryItem`), so the contract splits
the tree filter into two pure functions that reproduce the same
observable result:

- `lp_inventory_filter_items_by_tab` — the kept item ids, in input
  order. ALL returns every id unchanged.
- `lp_inventory_visible_folders_for_tab` — the folder ids that
  survive, in skeleton order. A folder survives iff at least one
  kept item sits in it or in any folder below it, walking
  `parent_id` links (cycle-safe: the walk is bounded by
  `folder_count + 1` steps, so a corrupt parent cycle stops
  instead of looping).

Both report the total kept in `*out_count` even past `cap` (the
caller re-calls with room), following the established convention.

## The favourites file (Linux parameters)

- **Path:** `~/.config/linkpoint/linkpoint-inventory-favourites.txt`
  (XDG config dir, via the same `o7a_xdg_config_dir` helper the
  snooze path uses). The PC writes next to the install
  (`user.dir`); the Linux shell never writes into its install
  tree.
- **Format:** `# linkpoint-inventory-favourites v1` header line,
  then one UUID per line, ids sorted lexicographically, trailing
  newline after every line including the last.
- **Parse (fail-open):** NULL or blank text → empty set, never an
  error; comment lines (`#`) and blank lines skipped; a line that
  is not a well-formed UUID (36 chars, hex with dashes at
  8/13/18/23) is skipped, never fatal; duplicates collapse (the
  PC parses into a `Set`); output order is first-seen order.
- **Toggle:** add when absent (appended), remove when present
  (input order preserved).
- **Save:** via `lp_layout_save_atomic` (temp file in the same
  directory + fsync + rename(2); no temp remains on success or
  failure) — the same atomic-save half the O7-a slice-1 layout
  save uses.
- **Load:** a missing file loads as an empty set (LP_OK, count 0),
  never an error; a corrupt file parses to whatever well-formed
  ids it holds.

## Qt 6 consumption (specified, not built — no Qt 6 on this VM)

- Tab row: eight `QToolButton`s (checkable, exclusive group) above
  the inventory tree, labels exactly as the contract spells them
  (star included). Default tab ALL. Selecting a tab rebuilds the
  tree (text filter first, then the tab filter).
- Favourite button: a "★ Favourite" action in the inventory action
  row. With no item selected it reports "Pick an item to
  favourite."; otherwise it toggles the selected item, saves the
  set, and reports "Favourited \<name\." or "Removed \<name\> from
  favourites." (the PC's exact status strings), then refreshes
  the item list.
- Star prefix: starred items render as "★ " + the item line (a Qt
  rendering rule; `lp_inventory_favourites_contains` is the
  contract half).
- Keyboard-first: Tab/Enter/Esc as usual; the tab row is reachable
  by Tab from the filter field.
- No credential ever touches this file — it holds item ids only.

## Vectors (tools/inventory_favourites_harness.cpp)

- **V-INV-1** — the eight labels, exact strings, in order; out-of-range
  and negative tabs return NULL.
- **V-INV-2** — matcher matrix: every family member × its tab and
  the near misses (57 is TEXTURES not OTHER; 49 is OBJECTS not
  OTHER; 11 is not SCRIPTS; 7/3/2 are OTHER); ALL and FAVOURITES
  always match; NULL item and out-of-range tab return −1.
- **V-INV-3** — item filter: ALL keeps 8/8, TEXTURES keeps the one
  texture, MEDIA keeps sound + animation, OTHER keeps only the
  notecard, SCRIPTS keeps only the script.
- **V-INV-4** — FAVOURITES keeps only starred ids (and none when the
  set is empty); cap rule reports the total past the cap; NULL out
  with cap 0 still counts; NULL out_count is invalid.
- **V-INV-5** — visible folders on a root/A/B/C tree: TEXTURES keeps
  root/A/B and drops C; MEDIA keeps root/C; FAVOURITES keeps the
  paths of the starred items; ALL keeps all four; SCRIPTS keeps
  root/A.
- **V-INV-6** — serialize sorts under the v1 header (exact string);
  empty set serializes to the header only; parse round-trips.
- **V-INV-7** — parse is fail-open: NULL/blank/comment-only →
  empty; bad lines skipped, duplicates collapse, CRLF handled,
  a 35-char id skipped.
- **V-INV-8** — contains/toggle: add to empty, append on add,
  remove in place preserving order, NULL id invalid.
- **V-INV-9** — XDG file path ends with the favourites name, lives
  under `linkpoint/`, `out_len` is strlen+1.
- **V-INV-10** — save/load round-trip on disk for real: saved text
  is the sorted v1 text, no temp file remains, load returns the
  saved ids sorted, missing file loads empty, corrupt file loads
  only the good id, an empty save loads empty.

## Live legs (wait on the .so + Qt 6 + a live session)

- **L-INV-1** — tab filter against the live inventory: switch tabs
  with a real folder tree, verify counts and folder survival
  against the grid's own folder listing.
- **L-INV-2** — favourites round-trip: star/unstar an item, restart
  the viewer, verify the star and the FAVOURITES tab survive.
- **L-INV-3** — corrupt-file fail-open live: hand-edit the file with
  a bad line, verify the panel opens with the good favourites.
- **L-INV-4** — star prefix and status strings in the real panel.

## Gaps

- **G-INV-1** — the PC's `InventoryPanel` also wires the favourite
  button's enablement to the selection; the Linux panel spec above
  assumes the same, but the Qt widget does not exist yet to prove
  it.
- **G-INV-2** — no grid-side favourites exist (Firestorm's custom
  filter tabs are local too); if a future base inventory surface
  adds server-side favourites, this contract's bridge-local set
  must be reconciled, not silently kept alongside.

## Deliberately NOT declared

- No completion-popup / Qt widget symbol (Qt side).
- No send/chat verb, no inventory fetch/mutation verb (the U-60 /
  PR15 inventory surface owns fetch + mutation; this slice only
  filters what is already loaded).
- No star-rendering symbol (the "★ " prefix is a Qt rendering
  rule, covered by contains()).
- No grid-state symbol (favourites are bridge-local by design).
- No asset-type rename for 49/57 (values pinned numerically;
  `llassettype.h` check owed).
