# C714 — Landmark favorites store (Linux)

Mirror cycle 714. Newest Android `36038b74..08bec09a` is one
commit / one file (exact via PAT compare): `08bec09a` fixes a
Phototools gyro pin string literal for the Spotless parser —
test-only, no shell contract. Newest Apple `3fd145ad..b17b8ccc`
is 52 commits (exact via PAT compare) with many genuine
contracts; this cycle mirrors one bounded piece — the per-grid
pinned landmark favorites store Apple added with the Places
drawer (`9c115195`, `LandmarkFavoritesStore.swift` + tests).
Linux already has Places tabs and the favorites-bar visibility
switch (c673) but had no pinned landmark store: nothing owned
per-grid pin order, reorder, orphan pruning, or ordered
resolution (grep-verified).

- D-C714-1 normalization: grid key trimmed/lowercased, empty
  becomes `default`, anything outside `[a-z0-9._-]` becomes `_`;
  storage key keeps Apple's `linkpoint.landmarkFavorites.v1.`
  prefix. Landmark IDs trim/lowercase and must be canonical
  UUID shape; the zero UUID is refused.
- D-C714-2 pin store: per-grid isolation (one grid's pins never
  leak into another), bind loads tolerantly (invalid/zero/
  duplicate persisted entries dropped, first occurrence keeps
  its slot), unbind clears memory only, clear deletes that
  grid's persisted data. Pin is idempotent and appends;
  unpin/toggle persist only on change.
- D-C714-3 order: move to clamped index, move earlier/later
  one slot, multi-offset reorder with SwiftUI `IndexSet` move
  semantics (invalid offsets filtered, destination clamped,
  no-change reorder persists nothing), prune orphans
  case-insensitively, ordered resolution omits stale pins and
  the first duplicate feed entry wins.
- D-C714-4 consumer: bind/unbind/clear/pin/unpin/move/prune/
  persist counters, status line, teardown. Mutations while
  unbound are refused and counted.

Linux translation: Qt6 Places dock strip, star/context-menu
pin toggle, drag-and-drop reorder plus Alt+Left/Alt+Right
(Alt+Up/Alt+Down in the vertical drawer) so keyboard-only
users get the same ordering contract, AT-SPI chip names from
the catalogue, QSettings group under the XDG config home keyed
exactly like Apple's defaults key. Qt6/moc mount + base .so
landmark feed pending U-66 — contract only, not claimed. No
protocol invented; landmark inventory is owned elsewhere.

Defects not copied: Apple accepts any non-empty string as a
landmark ID and pins unboundedly (Linux: UUID shape, zero
refused, cap 128), and Apple lets `pin()` run while unbound
where the write persists nowhere and the next bind silently
discards it (Linux refuses). Stylus hover label hide remains
queued next; the rest of the Apple burst (object/channel mute,
received items, onboarding, reminders, multi-face, LoadURL
bridge) queues behind it.
