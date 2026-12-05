# O4 Panels Launcher — Linux parameters

Mirror cycle 145 (Dec 4, 2026): be19cf5b slice 7, the LAST slice of
the bundle — O4 panel migrations + PANELS launcher, LANDED on
linkpoint-pc remote main be19cf5b (local twin c257520, tree
ac5a4e02). Slices 1–6 were mirrored in cycles 138–144; this doc
covers ONLY slice 7. Source: `layout/swing/PcDockedWindow.kt`
(migratedPanelIds, renderPanelsLauncher, panelLauncherEntries,
togglePanelFromLauncher) + `layout/PcLayoutModel.kt` (mute_list
default only) + SelfTest.kt (O4 launcher vector, V-O2-3 /
V-O2-10 updates). The viewport-save keys + atomic-save /
viewport-load hunks in the same two files are O7-a slice-1
material (cycle 138) — NOT re-mirrored here.

## 1. What slice 7 is

One affordance that opens every migrated panel. Pass 2 migrates
14 panels out of the MORE · LEGACY strip; the strip shrinks to
`asset_upload` alone. A closed migrated panel's home IS the
PANELS launcher — it raises on click.

The migrated set is ONE set (O2 10 + O4 pass-2 14 = 24):

- O2: world_3d, chat, chat.im, friends, radar, map, offers,
  settings, camera, voice.
- O4 pass 2: profile, groups, transactions, search, inventory,
  mute_list, area_search, blacklist, animation_override, poser,
  photo_tools, material_editor, automation, text_mode.

`migratedPanelIds()` is the single source for the legacy strip
(`buildLegacyStrip`) and the launcher (`panelLauncherEntries`).
There is no separate O2-only set any more.

## 2. The launcher (PcDockedWindow.kt renderPanelsLauncher)

- A button "PANELS ▾", tooltip "Open or close panels", at
  (6, 6, 110, 26) dp — top-left of the docked root, POPUP_LAYER
  (above the BASE layer). Rebuilt on every render; its menu is
  built on click from the LIVE state.
- Menu entries: `panelLauncherEntries()` — every migrated panel
  with a builder in this window, in registry order, bridge
  extras last (`chat.im` is the only extra today: migrated,
  has a builder, no registry def — it sorts last).
- Each entry's label: "Close \<title\>" if the panel is open,
  else the bare title. Title is the window titles map, else
  the registry title, else the id itself. (The live window's
  titles map IS the tab titles — Main.kt:3385 — so the Linux
  labels come from the tab table: "Groups", "Mute",
  "Inventory", …; the SelfTest passes an empty titles map, so
  its labels would fall back to registry titles — the SelfTest
  never checks label strings.)
- Click toggles: `togglePanelFromLauncher` — an open panel
  closes, a closed panel raises (open + re-read, the V-O2-11
  raise rule). The launcher never offers a non-migrated id.

## 3. mute_list (PcLayoutModel.kt:184)

The default slot is FLOATING, not HIDDEN. HIDDEN as a default
made `openPanel` a no-op (it restores `prevSlot ?: defaultSlot`),
so the panel could never be raised from the launcher. FLOATING
is in its allowed set. Note the shape of the fix: the DEF's
default changes; a closed panel's STATE slot stays HIDDEN (the
O1 canonical closed representation, V-O1-6) with no prev slot —
`openPanel` restores `prevSlot ?: defaultSlot`, and the default
is FLOATING now, so the open is not a no-op any more.

## 4. The home chain gains LAUNCHER (V-O2-4, PC when-chain)

A closed migrated panel's home is the PANELS launcher, checked
BEFORE the floating-default arm:

```
world_3d -> BASE; chat.im -> CHAT-MODE
open + FLOATING -> FLOATING; closed map -> CORNER
open -> DOCKED; strip id -> STRIP
closed migrated panel -> LAUNCHER        (new, O4 pass 2)
def defaults FLOATING -> FLOATING       (unreachable for the 25 tabs now)
else -> NOWHERE
```

So the closed offers/settings/camera/voice panels map LAUNCHER
when closed (not FLOATING — the LAUNCHER arm fires first), and
the closed groups/inventory panels map LAUNCHER too (their
docked defaults never reached the floating arm anyway). LAUNCHER
is a RAISE TARGET, not a live location: the live slot still
maps a closed panel NOWHERE. `LpLayoutDockedHome` gains
`LP_DOCKED_HOME_LAUNCHER = 7`.

## 5. Groups migration + guarded inventory (V-O2-3 / V-O2-10)

- Groups migrated out of the strip: `legacyStripTabIndex("groups")
  == -1`, `"groups" in panelLauncherEntries()`. Asset Upload
  stays in the strip — it is the only strip id left, index 0.
- Inventory is a launcher panel, not a strip slot:
  `legacyStripTabIndex("inventory") == -1`, `"inventory" in
  panelLauncherEntries()`. The guarded-builder rule is
  unchanged in shape: a throwing inventory builder yields the
  honest placeholder, the window still opens, and the builder
  runs EXACTLY ONCE (cached placeholder, no re-log). The
  once-only cache is modelled by `LpGuardedPanelCache`
  (`lp_layout_guarded_*`): the cache records that the builder
  RAN, not its outcome — the placeholder text still comes from
  `lp_layout_docked_unavailable_text`.

## 6. Linux parameters (Qt 6 translation)

- The Swing JButton becomes a `QToolButton` with text
  "PANELS ▾" and tooltip "Open or close panels", at the same
  (6, 6, 110, 26) dp geometry in the docked root's top-left
  (`LP_LAYOUT_PANELS_LAUNCHER_*_DP`). The JPopupMenu becomes a
  `QMenu` built on click from the live state — same entries,
  same labels, same toggle. The button sits above the BASE
  layer (Qt: raised above the 3D view widget in stacking
  order, the POPUP_LAYER translation).
- Keyboard-first: the launcher button is in the Tab order;
  Enter/Space opens the menu, arrow keys move between entries,
  Enter toggles, Esc closes the menu without toggling.
- Entries come from `lp_layout_panels_launcher_*` over the
  shell's builder set (Extended: all 25 tabs; Basic: the
  subset the shell builds — `chat.im` has no builder in Basic,
  so it drops out of the entries, exactly like the PC).
- Labels come from `lp_layout_panels_launcher_entry_label`
  (live state read at menu-build time, never cached).
- Toggle goes through `lp_layout_panels_launcher_toggle`
  (open closes, closed raises); the shell shows the floating
  dialog exactly when the raise reports a FLOATING slot
  (the V-O2-11 re-read, inside the toggle).
- The guarded-builder cache is per-window: one
  `LpGuardedPanelCache` per docked session window, created
  with the window, destroyed with it. A throwing builder's
  placeholder is cached with the same lifetime; no re-log
  on later builds.
- No new config file, no new persistence key: the launcher
  has no stored state (entries derive from the registry +
  the builder set + the live panel state every time).

## 7. Vectors (tools/o4_panels_harness.cpp)

- V-O4-1: the migrated set is ONE set of 24 (O2 10 + O4 14);
  asset_upload / teleport / notices / outfits / cache /
  unknown / NULL never migrated.
- V-O4-2: the PC SelfTest p2 O4 launcher vector, transcribed
  — 24 entries with the PC's exact 25-id builder set, the
  seven PC-pinned ids present, asset_upload absent, the full
  entry order as one joined string (registry order + chat.im
  last), inventory out of the strip, asset_upload the only
  strip id (index 0), mute_list DEF default FLOATING.
- V-O4-3: entries follow the BUILDER set — no chat.im
  builder (Basic mode) yields 23 entries ending in offers;
  no inventory builder yields 23 with inventory absent;
  duplicated builder ids count once; empty/NULL sets yield
  0; out-of-range indices are LP_INVALID_ARGUMENT.
- V-O4-4: toggle — closed offers raises (FLOATING, dialog
  visible), open offers closes (HIDDEN); closed friends
  raises into LEFT; non-migrated (asset_upload) / unknown /
  NULL state / NULL out_raised are LP_INVALID_ARGUMENT.
- V-O4-5: labels — "Close Offers" when open, "Offers" when
  closed, "Close Local chat", bare "Friends" (closed),
  bare "Messages" for chat.im (never "Close Messages"),
  unknown id falls back to the id itself, NULL state still
  labels (closed).
- V-O4-6: mute_list — DEF default FLOATING, state slot
  HIDDEN while closed (canonical closed shape, no prev
  slot), home LAUNCHER, openPanel NOT a no-op (restores
  FLOATING, dialog visible), launcher toggle raises it;
  cache/diagnostics keep HIDDEN defaults (pass 3, not this
  slice).
- V-O4-7: guarded-builder once-only — first build ran=1,
  count 1; second/third builds ran=0, count still 1;
  independent ids; unknown/NULL args are
  LP_INVALID_ARGUMENT / -1; destroy(NULL) safe; the
  placeholder text is unchanged (V-O2-10).
- V-O4-8: launcher geometry (6, 6, 110, 26); exactly one
  tab in the strip (asset_upload); every migrated tab out
  of the strip; 25 tab slots unchanged; registry still 32
  (asset_upload unregistered — pass 3).
- V-O4-9: the whole vector set ran (8 vectors).

The O2 harness carries the updated V-O2-3 (Groups in the
launcher, asset_upload the only strip id at index 0),
V-O2-4 (LAUNCHER homes, live NOWHERE), V-O2-6 (closed
friends' home is LAUNCHER) and V-O2-10 (inventory a
launcher panel, not a strip slot).

## 8. Traps pinned

- The migrated set is ONE set; there is no O2-only set any
  more. `LP_LAYOUT_DOCKED_MIGRATED_COUNT` is 24 now.
- chat.im sorts LAST in the entries even though its tab
  order is 3rd — extras sort after registry order, always.
- Registry order is the O1 registry order, not the tab
  order (world_3d, radar, map first — not world_3d, chat,
  chat.im).
- The toggle never offers a non-migrated id: toggling
  asset_upload is LP_INVALID_ARGUMENT, not a silent no-op.
- The label fallback is tab title, else registry title,
  else the id itself — never an empty string, never a
  crash on an unknown id.
- The LAUNCHER arm fires BEFORE the floating-default arm:
  a closed migrated FLOATING-default panel maps LAUNCHER,
  and the floating-default arm is unreachable for the 25
  tabs now (kept as the fallback for unmigrated floating
  panels).
- The live slot drops BOTH the floating-default arm and the
  launcher arm: a closed panel maps NOWHERE live, even
  when its home is the launcher.
- Pass 3 is NOT this slice: cache / diagnostics /
  offline_grid / grid_console keep HIDDEN defaults and
  asset_upload keeps NO registry entry here (the PC's
  pass-3 commit is a later commit, not be19cf5b slice 7).

## 9. Live legs (owed — wait on the .so + Qt 6 + a live session)

- L-O4-1: the PANELS button renders top-left of the docked
  root at (6, 6, 110, 26) dp above the 3D view; the menu
  opens on click with all 24 entries in registry order +
  chat.im last.
- L-O4-2: toggling each entry from the menu — open panels
  close, closed panels raise (floating panels show their
  dialog, docked panels re-enter their slot); labels flip
  between "Close \<title\>" and "\<title\>" as panels open
  and close.
- L-O4-3: mute_list raises from the launcher on a live
  session (the HIDDEN-default trap is gone); groups and
  inventory raise from the launcher; asset_upload stays
  reachable from the strip.
- L-O4-4: a throwing inventory builder yields the honest
  placeholder in the launcher-raised panel, the window
  still opens, and the builder runs exactly once across
  repeated raises (no re-log).
- L-O4-5: Basic mode — the launcher omits chat.im (no
  builder) and offers the other 23; Extended mode offers
  all 24.

## 10. Deliberately NOT mirrored

- The O7-a slice-1 hunks in the same two files
  (viewport-save keys, atomic save, viewport load) —
  cycle 138.
- Pass 3 (a later PC commit, not be19cf5b slice 7):
  cache / diagnostics / offline_grid / grid_console
  FLOATING defaults, asset_upload registry entry.
- No Qt widget / QToolButton / QMenu symbol (the Qt 6
  shell consumes the model, it does not live in the ABI),
  no Swing/JButton/JPopupMenu symbol, no Filament /
  renderer symbol, no live-session symbol.
