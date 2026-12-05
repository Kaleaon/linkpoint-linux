# PR #23 — On-device local region simulator: Linux parameters

Mirror cycle 180 (Dec 5, 2026). Android PR #23, merge `b9b7629c`
(first parent `e70ddb41`, Joe-merged, 11 files +1042/−39).
Sources read in full via the GitHub API this cycle (compare
`e70ddb41...b9b7629c`, saved in goal hidden_files
`scratch-c180-linux/`): `core/.../sim/LocalGridServer.kt`
(+655, new), `app/.../LocalGridService.kt` (+158, new),
`core/.../login/Login.kt` (+12/−6), `core/.../login/XmlRpc.kt`
(+37/−11), `app/.../data/Prefs.kt` (+24/−1),
`app/.../ui/MoreScreens.kt` (+117),
`app/.../ui/LoginScreen.kt` (+1/−4),
`core/.../LocalGridServerTest.kt` (+167, new, 3 tests),
`core/.../LoginTest.kt` (+7), README (+21/−4),
AndroidManifest (+5). Core tests 210 → 214.

The C ABI contract for this surface lives in
`include/linkpoint_base.h` (the "PR #23: on-device local
region simulator" section); the non-Qt check is
`tools/pr23_local_region_harness.cpp` (235 checks, all
passing against the stub). This document is the Linux
parameters + the Qt 6 consumption + the renderer remainder
(specified, not built).

## 1. What PR #23 is

The Android app can HOST a deliberately small, single-region
OpenSimulator-compatible runtime on the device itself: XML-RPC
login, seed capabilities, a small inventory tree, one UDP
region, prim/avatar updates and nearby chat. It is a protocol
sandbox, not a general OpenSim replacement — the trunk's own
words. Script execution, physics, uploads and crossings are
NOT implemented.

A resident picks any name, gets a stable agent id, and lands
at the centre of a flat terrain with four starter prims. LAN
sharing is a private-network-only mode guarded by an 8-digit
invite code used as the login password.

Linux shape of the same thing: the simulator itself is
base-side (`LocalGridServer` in the trunk core, reached
through the three session verbs `lp_local_region_start` /
`_stop` / `_status`); the Linux shell owns only the
lifecycle UI and logs in against the local grid through the
EXISTING login path with the new `Grid.LOCAL` preset. The
Android foreground service + persistent notification has
no Linux counterpart in the C ABI: on Linux the hosted
lifecycle is a systemd user unit plus a tray indicator
(see §5), specified here, not built in this chunk.

## 2. The simulator's rules (pinned from the trunk)

### 2.1 Endpoints and ports

- Default HTTP port **19000**, default UDP port **19001**
  (`LocalGridServer` companion object). The login URL is
  `http://127.0.0.1:19000/login`.
- The server accepts port 0 for either socket and reports
  the bound port in its endpoint — the shell must use the
  endpoint the start verb returns, never assume the
  defaults.
- Device-only mode binds **127.0.0.1**; shareable (LAN)
  mode binds **0.0.0.0** and advertises the private LAN
  IPv4 address.
- The LAN address is picked from the up, non-loopback,
  non-virtual interfaces, Wi-Fi first, first private
  IPv4 address wins. No private address found is a start
  failure: "No private Wi-Fi/LAN address found. Connect
  to Wi-Fi or choose device-only mode."
- Private means first octet 10, or 172.16–172.31, or
  192.168 (`lp_local_region_is_private_lan_address`).
- HTTP limits: headers capped at 16 KiB total (over →
  431, empty body), bodies at 1 MiB (over → 413, empty
  body); socket read timeout 12 s. Non-POST to a
  non-grid-info path is 405; an unknown capability token
  is 403; an unknown path is 404; a malformed request
  line is 400.

### 2.2 Region identity

- Region name **"Linkpoint Local"**, gridnick
  **"linkpointlocal"** (`GET /get_grid_info` answer).
- `REGION_X = REGION_Y = 1000`, so the login reply
  carries `region_x = region_y = 256000`.
- `REGION_ID` is the nameUUID of
  `"linkpoint-local-region"` — base-internal derivation;
  the shell never computes it.
- Region handle in `AgentMovementComplete`:
  `(REGION_X*256 << 32) | (REGION_Y*256)`
  = `(256000 << 32) | 256000` = 1099511628032000
  (`lp_local_region_region_handle`).

### 2.3 Terrain, water, spawn, scene

- The terrain is FLAT at **24.0 m** everywhere: all 256
  `LayerData` patches (16×16) carry the same height,
  DCT-encoded by the trunk's `FlatTerrainEncoder`
  (base-internal; the shell receives `LayerData` like
  any other region).
- Water is at **20.0 m**.
- Every avatar spawns at **(128, 128, 25.0)** =
  `(128, 128, TERRAIN_HEIGHT + 1)`.
- The four starter prims (`SCENE_OBJECTS`, pinned by
  `lp_local_region_scene_object`):

  | local id | position | scale |
  |---|---|---|
  | 1 | (128, 128, 25.0) | 2×2×2 |
  | 2 | (134, 128, 25.5) | 2×2×3 |
  | 3 | (122, 128, 25.0) | 3×3×2 |
  | 4 | (128, 134, 25.0) | 3×3×2 |

  Prim 2 sits half a metre higher than the rest. Prim
  PCode is 9.
- Avatar local id: `40 + (agentId.leastSignificantBits
  & 0x7FFF)`; avatar scale (0.45, 0.6, 1.9), PCode 47.
  The 15-bit mask DISCARDS high bits — two different
  agent ids can share a local id.
- `CompleteAgentMovement` RESETS the peer to the spawn
  point, then sends `AgentMovementComplete` (spawn
  position, (1, 0, 0) look-at, region handle, 0, 0),
  `RegionHandshake` (flags 13, region name, region id,
  false, water 20.0, 1.0f, zero UUID, 4× zero UUIDs,
  4× zero UUIDs, 4× terrain height, 4× 0.0f), the 256
  `LayerData` packets, the four prim `ObjectUpdate`s,
  and the avatar `ObjectUpdate`. `RegionHandshakeReply`
  is acknowledged and otherwise ignored.

### 2.4 Login

- The login is an XML-RPC `login_to_simulator` call.
  `XmlRpc.methodResponse` + `XmlRpc.parseMethodCall`
  are NEW in PR #23 (base-internal; the shell logs in
  through `LoginClient`).
- Names are normalised by trim → strip every character
  outside `[A-Za-z0-9' -]` → trim → take at most 31
  characters (`lp_local_region_normalize_name`). A blank
  first name falls back to **"Resident"**, a blank last
  name to **"Visitor"**.
- The agent id is the nameUUID of
  `"linkpoint-local:<first lower> <last lower>"` and
  the inventory root is the nameUUID of
  `"linkpoint-inventory:<key>"` — deterministic, stable
  across restarts, base-internal. The residents file
  (`residents.properties`, Java Properties, `first last`
  per line) persists them; on Linux it lives under the
  XDG data directory (see §5).
- The session id and secure session id are fresh random
  UUIDs; the circuit code is a fresh random non-zero
  int, unique among connected peers.
- A successful login answers `login "true"`, the agent
  / session / secure-session ids, circuit code, `sim_ip`,
  `sim_port`, `seed_capability`
  (`http://<host>:<port>/seed/<token>`), first/last
  name, region_x/y, message **"Welcome to Linkpoint
  Local Region"**, `inventory-root`, `inventory-skeleton`,
  and an empty `buddy-list`.
- Invite code (LAN mode only): when set, the server
  compares `LoginClient.hashPassword(inviteCode)`
  against the supplied `passwd` with
  `MessageDigest.isEqual` (constant-time). A wrong code
  answers `login "false"`, reason **"key"**, message
  **"The local region invite code is not correct."** —
  and the login client maps that to `LoginFailure`
  `"bad_credentials"` (`LocalGridServerTest`).
- The invite code is an 8-digit zero-padded decimal,
  generated once from `SecureRandom().nextInt(100_000_000)`
  and kept in secure storage (`lp_local_region_invite_
  code_is_wellformed` checks the SHAPE only — a
  well-formed code can still be the wrong code). It is
  SHARED, not per-account: anyone who knows it can
  choose a resident name. It is used as the login
  PASSWORD on a visiting viewer (add the login URL as a
  custom grid first). The shell stores the code, never
  hashes it.

### 2.5 Seed capabilities and the event queue

- The seed capability answers two caps as LLSD:
  `EventQueueGet` → `http://<host>:<port>/eq/<token>`,
  `FetchInventoryDescendents2` →
  `http://<host>:<port>/inv/<token>`.
- The event queue long-polls **8 s** and answers id 1
  with an EMPTY events list — the local region NEVER
  pushes an event. An interrupted poll answers 499.
- The inventory capability answers `FetchInventory-
  Descendents2` for the root and the three child
  folders only; any other folder id answers an empty
  folder list. `version` is 1 throughout.

### 2.6 Inventory skeleton

The login reply's `inventory-skeleton` is exactly four
folders (`lp_local_region_skeleton_folder`):

| index | name | type_default | parent |
|---|---|---|---|
| 0 | My Inventory | 8 | (zero UUID) |
| 1 | Objects | 6 | My Inventory |
| 2 | Notecards | 7 | My Inventory |
| 3 | Textures | 0 | My Inventory |

And three starter items (`lp_local_region_skeleton_item`):

| index | name | type | folder |
|---|---|---|---|
| 0 | Starter cube | 6 | Objects |
| 1 | Welcome | 7 | Notecards |
| 2 | Local texture | 0 | Textures |

Every item's desc is **"Local region starter item"**
and `type == inv_type`. The folder/item/asset ids are
deterministic nameUUIDs (`"$root:$name"`,
`"$folderId:$name"`, `"$itemId:asset"`) computed
base-side — the shell NEVER derives them; the contract
pins only names, types and parents.

### 2.7 UDP region

- `UseCircuitCode` validates code + session + agent
  against the login record; a mismatch is silently
  dropped (no reply, no peer).
- Reliable packets are acknowledged with `PacketAck`.
- `ChatFromViewer`: the text is truncated to **1024**
  characters, then rebroadcast as `ChatFromSimulator`
  (sender first name, agent id twice, type 1, source 1,
  audible 1, sender position) to EVERY connected peer
  including the sender.
- `AgentUpdate`: the controls bitmask moves the peer —
  0x1 +x, 0x2 −x, 0x4 +y, 0x8 −y; step **1.0 m** when
  0x400 (run) is set, else **0.35 m**. Opposite bits
  cancel (the trunk applies += then −=). Position is
  clamped to **[1, 255]** on both axes and z is RESET
  to 25.0 on every move — no flying, no jumping, no
  terrain following. The avatar update is then broadcast
  to all peers.
- `LogoutRequest` answers `LogoutReply` (agent id,
  session id, 1, zero UUID, reliable), then removes the
  peer from the agent/circuit maps AND revokes the
  capability token.
- A second `start()` while running is an error ("Local
  simulator is already running"). `close()` closes both
  sockets, shuts the worker pool down, and clears peers,
  circuits and capability owners.

### 2.8 Grid preset

- `Grid.LOCAL` joins `Grid.ALL`: key **"local"**, label
  **"On-device Local Region"**, login URL
  `http://127.0.0.1:19000/login`.
- The old debug-only `"mock"` preset is GONE from ALL.
  The key `"mock"` survives only as `LEGACY_MOCK_KEY`,
  and `Grid.byKey("mock")` returns LOCAL. The login
  screen no longer gates the preset on DEBUG — LOCAL
  is listed in every build.
- The saved grid key migrates `"mock"` → `"local"`
  (the Android `Prefs.gridKey` getter rewrites it in
  place); the Linux shell applies
  `lp_local_region_grid_key_for_legacy` to the saved
  key at load.

## 3. Linux parameters

- **Window:** the settings panel is a resizable Qt 6
  child window (a `QWidget` panel in Settings, same
  pattern as the camera floater); the login screen's
  grid list is the existing login dialog — LOCAL
  appears there automatically via the base grid list,
  no shell change.
- **Keyboard-first:** Tab moves between the toggle, the
  two access radios, and the Copy buttons; Enter
  activates, Esc closes the panel (discarding nothing
  — the toggle applies immediately, like the Android
  panel's `applySettings`).
- **XDG config:** the hosted settings (`local_grid_
  enabled`, `local_grid_shareable`) live in the XDG
  config file `~/.config/linkpoint/linkpoint.conf`
  (Qt `QSettings`, same file as the other viewer
  settings). The residents file lives under the XDG
  data directory:
  `~/.local/share/linkpoint/local-grid/residents.properties`
  (Android: `<filesDir>/local-grid/residents.properties`).
- **Invite code storage:** the code lives in the
  system keyring (KWallet / GNOME Keyring via
  libsecret — QtKeychain when the Qt 6 build lands),
  under the key `local_grid_access_code`. It is never
  written to the XDG config file and never logged.
- **Lifecycle (Linux analogue of the Android foreground
  service):** hosting runs under a systemd user unit
  (`linkpoint-local-region.service`, `--user`) owned by
  the viewer process, with a `QSystemTrayIcon` indicator
  while hosting ("Linkpoint Local Region — Running ·
  this device only" / "Running · visitors on this
  Wi-Fi/LAN can join"). Stopping the viewer stops the
  region; the unit never outlives the viewer session.
  The notification id 2 / channel `"local_grid"` /
  `START_STICKY` semantics are Android-only and are NOT
  copied — the tray icon + user unit are the Linux
  expression of "a persistent indicator keeps the region
  available while Linkpoint runs".
- **Start failure resets the flag:** a failed start
  clears the persisted `local_grid_enabled` (the
  Android service clears it on a start exception) and
  the panel shows the failure message in the error
  colour.
- **Share-mode warnings (shown verbatim in the panel,
  same text as the Android panel):** "Add this login URL
  as a custom grid on the visiting Linkpoint, then use
  the invite code as its password. Anyone with the
  shared code can choose a resident name. Use trusted
  Wi-Fi only; traffic is not encrypted." LAN hosting
  is plain HTTP + UDP on a trusted local network only —
  never expose the ports to the public internet.

## 4. Qt 6 consumption

The settings panel ("Your Local Region", in Settings &
appearance → Advanced, same position as the Android
panel) contains, in order:

1. The description text: "A compact, single-region
   OpenSim-compatible sandbox with terrain, objects,
   local chat and a starter inventory. Resident names
   and inventory identities are saved on this device.
   After starting it, choose On-device Local Region on
   the login screen. Public-internet hosting, scripts
   and physics are not available in this first runtime."
2. A switch row "Run local region" (test tag
   `settings_local_region_toggle`): "A foreground
   notification keeps the region available while
   Linkpoint runs" when on; "Start or stop the
   simulator on this device" when off. The switch is
   also on while the status is Starting or Hosting.
3. An "Access" radio group: "Device only" ("Only this
   app on this device can connect") / "Share on
   Wi-Fi/LAN" ("Other Linkpoint viewers on the same
   local network can visit").
4. While hosting: the login URL with a Copy button, and
   (shareable only) the invite code with a Copy button
   plus the share-mode warning text. While failed: the
   failure message in the error colour. While starting:
   "Starting the single-region simulator".
5. Status subtitle: "Running · visitors on this Wi-Fi/
   LAN can join" / "Running · this device only" /
   "Could not start · <message>" / "Host the fixed
   Linkpoint single-region sandbox".

The panel reads `LpLocalRegionState` from
`lp_local_region_status` and drives start/stop through
`lp_local_region_start` / `lp_local_region_stop`. The
login screen needs no change beyond the base grid list.

## 5. Renderer remainder (specified, not built)

- The Filament 3D view consumes the local region like
  any other region: 256 flat `LayerData` patches at
  24 m (the terrain mesh is a single flat quad per
  patch — no heightfield work), water plane at 20 m,
  four prims from `lp_local_region_scene_object`
  (PCode 9, scales as pinned), avatar updates (PCode
  47, scale 0.45×0.6×1.9) for each connected peer.
- The avatar local-id mask (15 bits) means the
  renderer keys avatars by agent id, never by local
  id — two peers could otherwise collide in the
  scene graph.
- Nearby chat from the local region renders in the
  chat log exactly like grid chat (same `ChatFrom-
  Simulator` shape); the 1024-character cap is
  enforced server-side, the client does not re-truncate.
- The event queue is a no-op feed: the client polls it
  on the normal schedule and receives only empty
  answers; no event handling is wired for the local
  region.
- No Filament, Vulkan, or Qt 6 code is built in this
  chunk — the view, the panel, the tray icon and the
  user unit are all specified here and in the C ABI
  contract, pending the base export + a Qt 6 machine.

## 6. Test vectors (trunk → Linux harness)

From `LocalGridServerTest.kt` (3 tests) + `LoginTest.kt`
(1 test), transcribed into `tools/pr23_local_region_
harness.cpp` (235 checks):

- `xmlRpcMethodCallsCanBeParsedAndAnswered` → V-NAME
  shape + V-URL builders + the `methodResponse` /
  `parseMethodCall` round-trip rule (the pair is
  base-internal; the harness pins the login URL and
  the name rule it feeds).
- `localLoginCreatesStableResidentAndPersistsIt` →
  V-NAME (Ada Resident), V-SKEL (inventory skeleton
  non-empty), V-URL (sim IP 127.0.0.1, non-zero sim
  port), the stable-agent-id rule (same name → same
  agent id across restarts — the nameUUID rule, stated
  in §2.4, not computed by the stub), V-KEY.
- `lanInviteCodeProtectsLoginAndUdpStreamsRegion` →
  V-CODE (invite "73190428", wrong password →
  `bad_credentials`), V-MOVE (AgentUpdate bitmask),
  V-HANDLE (region handshake seen), V-SCENE (terrain
  patches decode to 24.0 ± 0.1, `ObjectUpdate`s decode
  to `ObjectChange.Full`), V-AVATAR.
- `onDeviceGridReplacesLegacyMockPreset` → V-KEY
  (LOCAL in ALL, "mock" not in ALL, byKey("mock") ==
  LOCAL, login URL `http://127.0.0.1:19000/login`).

Live legs (wait on the base `.so` + a live session):

- L-PR23-1: start device-only, log in as "Ada
  Resident", stable agent id across a restart, skeleton
  non-empty, spawn at (128, 128, 25).
- L-PR23-2: wrong invite code → `bad_credentials`;
  right code → login; LAN URL reachable from a second
  viewer on the same network.
- L-PR23-3: UDP handshake — `RegionHandshake` seen,
  terrain patches decode to 24.0 ± 0.1, four
  `ObjectUpdate`s decode to `Full`, avatar update
  present.
- L-PR23-4: movement — walk 0.35 m/step, run 1.0
  m/step, clamp at 1/255, z pinned at 25.0; opposite
  directions cancel.
- L-PR23-5: chat — 1024-character truncation, broadcast
  reaches every peer including the sender.
- L-PR23-6: logout — `LogoutReply` received, peer
  removed, capability token revoked (seed fetch then
  403s).
- L-PR23-7: Qt 6 build proof — settings panel renders,
  toggle + radios + Copy buttons work, tray indicator
  shows while hosting, XDG files land where §3 says.

## 7. Traps (do not "fix" them)

- `"mock"` is NOT a grid: never re-add it to the grid
  list, never treat it as a separate preset — it maps
  to LOCAL and nothing else.
- The invite code is SHARED: never present it as a
  per-account password, never tie it to a resident
  name, never log it.
- Names are normalised trim → strip → trim → take(31):
  never strip before the first trim, never take(31)
  before the strip — the order changes the result for
  names with trailing punctuation.
- The terrain is flat: never build a heightfield from
  the local region's `LayerData` — every patch is 24.0.
- Movement is a bitmask: never treat `AgentUpdate`
  controls as a direction vector; opposite bits cancel.
- The avatar local id is 15-bit masked: never key the
  scene graph by local id.
- The event queue never pushes: never block the UI
  waiting for a local-region event; the 8 s poll
  always answers empty.
- The skeleton UUIDs are nameUUIDs: never invent them
  client-side, never hard-code them — they arrive in
  the login reply.
- Scripts, physics, uploads, crossings: NOT
  implemented. A shell that offers them against the
  local region is lying about the trunk.
- `RegionHandshakeReply` is acknowledged and ignored:
  never treat it as a state change.
- A second start while running is an error, not a
  restart: stop first, then start.

## 8. Deliberately NOT declared

See the header's "Deliberately NOT declared" block:
no HTTP server / socket symbol, no UDP PacketCodec
symbol, no terrain DCT encoder, no XML-RPC
methodResponse / parseMethodCall symbol, no account /
root / inventory-id derivation symbol, no foreground-
service / notification symbol, no LAN interface
enumeration symbol, no invite-code hash symbol, no
seed-capability / event-queue / inventory-fetch verb,
no script / physics / upload / crossing symbol, no
mock-grid symbol. The Linux lifecycle (systemd user
unit + tray indicator) is specified in §3, not a
C ABI symbol.
