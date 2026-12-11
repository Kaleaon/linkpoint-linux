# C447 — MCP UI/data (sub-chunk C) + teleport/inventory D contract (Linux)

Mirror cycle 447. Target: Android
`5959400e1f409846bf418f3b11eb1c38b9743f84` sub-chunk C
UI/data, read exact via the PAT route (`gh.py GET`,
`GH_LIMIT=1000000`, uppercase; commit patches plus full
`InventoryActionLogic.kt`, `AutoBugReporter.kt`,
`Models.kt`, `ChatLogStore.kt` at the commit):

- `McpControlCenterScreen.kt` +270/−36
- `TeleportHistoryDropdown.kt` +408 (new)
- `TeleportModalSheet.kt` +209/−27
- `Root.kt` +107/−52, `Prefs.kt` +46
- `SavedAccountProfiles.kt` +58 (`RecentTeleportCodec`)
- `InventoryActionLogic.kt` +35/−3, `LoginScreen.kt` +32/−3
- `WorldScreen.kt` +38/−1, `OutfitBomDialogs.kt` +28/−19
- `MoreScreens.kt` +18, `AutoBugReporter.kt` +4

Plus the pulled-forward D contract credited to this cycle:
core `Models.kt` `TeleportHistoryEntry`/`TeleportHistoryFilter`
(MAX 32, 2 m same-spot) and `InventoryState` link
resolution. The rest of D remains its own sub-chunk.
Cycle-445 `McpRelayProtocol` URL validation and the
scope/profile tables are reused, not re-mirrored; the
harness exercises `lp_mcp_validate_url` exactly as the
control center does.

## Linux translation

No Qt MCP / teleport-history / inventory surface exists in
`src/` (LoginDialog/SessionController/main only), so this
is a pure C ABI contract (`include/linkpoint_base.h`,
`lp_mcp_ui_*`, `lp_teleport_*`, `lp_recent_teleport_*`,
`lp_root_*`, `lp_prefs_*`, `lp_inv_*`, `lp_login_*`,
`lp_world_*`, `lp_bom_*`, `lp_bug_*`) computed for real by
the labelled stub, for the future Qt 6 shell: desktop
mouse+keyboard, resizable multi-window, XDG config
(`~/.config/linkpoint/`), Filament/Vulkan world view.
Android dp values carry over as logical pixels; the 48
minimum target stays as the desktop floor. CONTRACT ONLY —
no Qt, socket, session or UI verb is declared or exercised.

## What is pinned

- **Control center**: 4-scope picker (LOOPBACK/LAN/
  REMOTE_PUBLIC/INTERNET_RELAY, icons shield/wifi/public/
  cloud, `mcp_scope_<lowercase>` tags, 48 min-height, 16
  icon, 6 spacing, horizontal scroll + selectable group),
  scope summary text (cycle 445), per-scope primary display
  URL (relay stored-or-placeholder `wss://your-relay.example.com/mcp-relay`;
  remote running-public → stored → `https://your-tunnel.example.com/mcp`;
  LAN `http://0.0.0.0:<port>/mcp`; loopback
  `http://127.0.0.1:<port>/mcp`), local-loopback secondary
  line iff running and different, status summary
  (`Running · <label>` + relay status in parentheses for
  INTERNET_RELAY, `Starting MCP server...`, `Failed: <msg>`,
  stopped hint), internet-security banner for
  REMOTE_PUBLIC/INTERNET_RELAY, public/relay URL fields
  (validation via cycle-445 rules; error iff non-blank and
  invalid; Apply enabled iff Valid; supporting-text kinds;
  placeholders, tags, copied notices), endpoint label
  (MCP vs Relay), copy snippet kind (`url` vs
  `websocket-relay` + `relayUrl`), 3 permission-profile
  rows (`mcp_profile_<lowercase>`, 48, spacing 8), audit
  empty-state text.
- **Teleport history (D)**: entry labels `(x, y, z)` /
  `<region> (x, y, z)` (ints truncated toward zero),
  `matchesQuery` (trim+lowercase needle; substring of
  region, `x, y, z`, `x/y/z`, `region/x/y/z`),
  `isSameSpot` (handle iff both non-zero else name
  case-insensitive; distance² ≤ 4), `mergeRecent`
  (incoming+existing, blank region dropped, stable
  timestamp-desc sort, same-spot dedupe newest-wins, cap
  32), `filter` (whitespace tokens, ALL must match).
- **Dropdown**: controlled/uncontrolled expansion, chevron
  180 ms 0°/180°, enter fade 180 + expand 200, exit fade
  150 + shrink 180, list max-height 216, trigger/row 48,
  empty vs no-match states, search-clear / clear-all /
  close visibility, default tags, select clears query and
  collapses before `onSelectEntry`, `formatRecentTeleportAge`
  (`""` for ts ≤ 0, future clamped, Just now / Nm / Nh / Nd).
- **Teleport banner**: show iff state present and
  (!SILENT_LOCAL || FAILED); enter slide-from-top spring
  (NoBouncy/MediumLow) + fade 200 ms FastOutSlowIn, exit
  fade 260 ms; reduced motion (animator scale) removes
  enter/exit and snaps progress (else 220 ms tween); logo
  38 box, animated iff not failed, error tint when failed;
  history toggle 48/20 keyed by attemptId; recent-history
  dropdown embedded when expanded.
- **Root**: MCP pending-approval overlay (first pending,
  queue count, max-width 460, padding 16×12, top-center,
  kill-switch label `Global App Overlay`) suppressed in
  its own MCP card — disconnected+MCP_AGENT overlay,
  connected+WORLD tab, or connected+MORE+MCP_AGENT;
  tab/zen/more/world-tool/startup-overlay navigation
  consume plans (case-insensitive match, consume always,
  non-WORLD tab clears zen, zen-on forces WORLD, more
  null clears to hub, DIAGNOSTICS opened-directly flag,
  report-back on change); split cockpit at width ≥ 840
  (WORLD, not zen, enabled) with 0.64/0.36 panes, expand
  button when disabled, keep-world-ready, zen/radar
  banner suppression.
- **Prefs**: `mcp_access_scope` get (exact enum name, else
  legacy `mcp_lan_enabled` → LAN/LOOPBACK) and set (name +
  lan flag = LAN‖REMOTE_PUBLIC); `mcp_public_endpoint_url`
  / `mcp_relay_url` trim + take(512); per-grid recent
  teleports under `recent_teleports_<sanitize(grid)>`
  (blank grid → `default`; sanitize = trim, lowercase,
  `[^a-z0-9._-]` → `_`, blank → `default`); save
  normalizes via `mergeRecent(entries, [])`, clear removes.
- **RecentTeleportCodec**: pipe codec, encode take(32),
  `esc(region)|handle|x|y|z|ts`, esc doubles backslash,
  `|` → `\p`, newline removed; Kotlin-style floats
  (`128.0`); decode skips blank/short/bad-number/blank-region
  lines, extra parts ignored, bad timestamp → 0, result
  `mergeRecent(parsed, [])`; unesc `\\`/`\p`/unknown-escape.
- **Inventory**: asset types 24 link, 25 link-folder, 49
  mesh, 56 settings, 57 material (+ full label table,
  `Item (<type>)` fallback); link-aware label
  (`<effective> link` / `Link`), wearable-or-attachable
  (effective 5/13/6), primary tap on resolved type
  (landmark/notecard/texture/action-sheet).
- **Link resolution (D)**: `findItem`, `resolveItem`
  (follow AT_LINK targets while loaded, visited cycle
  guard), `linkTargetId` (unloaded target id still
  returned), `effectiveAssetType` invType fallback map
  (incl. wearable flags body-part rule), `resolveWearableType`
  (resolved 5/13 code 0..16; unresolved link+inv18 code
  1..16), wearable codes 0..16 with body-part/BoM flags.
- **Login**: `MCP_AGENT` startup overlay (title
  `MCP Agent Server`, back → NONE, content = control
  center), MCP button (48 min-height, padding 12×8, icon
  18, spacer 6, tag `login_mcp_button`), overlay
  report/consume navigation.
- **World**: tools drawer subtitle `Photo, Stats,
  Teleports, Gestures, Search & Camera`, scroll column
  max-height 420 spacing 10, divider, embedded history
  dropdown (`world_tools_teleport_history_*` tags, select
  closes drawer + teleports, clear history), world-tool
  report/consume, latest-stats host update inside the
  96 ms stats throttle.
- **Outfit/BoM**: entries from worn items (wearable check,
  resolved name, slot-or-Body-Part/Clothing label, seen =
  item + link-target ids) then unseen live wearables
  (loaded name else slot label); BoM count; summary line.
- **More**: pending more-navigation (null → hub, else
  case-insensitive match, consume always) and subscreen
  reporting. **AutoBugReporter**: `recentBreadcrumbs`
  default 30, clamped 1..60, takeLast.

## Decisions

- D-C447-1: contract-only; Qt wiring is catch-up (no Qt
  surface in `src/`).
- D-C447-2: C string buffers truncate to cap−1; fixed
  region/item name fields truncate at 127/63 chars.
- D-C447-3: `mergeRecent` max ≤ 0 yields empty (Android's
  `minOf` capacity would throw on negative; contract clamps).
- D-C447-4: codec esc keeps CR (only `\n` removed, as
  Android); decode treats a trailing CR as line ending.
- D-C447-5: WORLD tab suppresses the approval overlay
  exactly as Android, even though the MCP card lives in
  More/Login — mirrored as-is, flagged.
- D-C447-6: 840 dp split threshold read as 840 logical px
  on desktop (Qt device-independent pixels).

## Verification

`tools/mcp_ui_data_harness.cpp` — 1146 checks, all `[ok]`,
zero compile warnings (`g++ -std=c++17 -Wall -Wextra`).
Full suite counts in `docs/VERIFICATION.md`.

PENDING (honest, not faked): Qt 6 build (no Qt 6 on VM);
base .so link (no C ABI export yet — contract only); Qt
control-center/dropdown/banner/root-overlay/inventory
wiring; live MCP approval + teleport-history legs.
Base untouched (U-67); teleport-history filter/codec and
inventory link resolution are base candidates.
