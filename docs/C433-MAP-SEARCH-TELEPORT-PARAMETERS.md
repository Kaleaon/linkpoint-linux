# C433 — Interactive grid-aware world map, search inspector teleports, safe slash teleports (mirror cycle 433)

Target: Android PR #74 merge `d7d605503b313930b84bd6210ff3d46512be83dc`
(parents `bc125f74` + `841262a3`, 13 files +2656/-273: GridSearchScreen,
MapScreen, PeopleScreens, WorldChatBar, ViewerSession, Login, Models,
Messages, Wire, LocalGridServer, MapTiles + InteractiveMapSearchTeleportTest
+ MapSearchTeleportProtocolTest), read exact via PAT route (gh.py GET,
GH_LIMIT=1000000, uppercase; Login.kt sanitizer read at the commit).

Linux translation: no Qt map/search/radar surface exists in `src/`
(LoginDialog/SessionController/main only), so this is a pure C ABI contract
for the future Qt map/search dialogs — desktop parameters when wired
(mouse drag/wheel zoom, keyboard pan steps, resizable multi-window
inspector; never touch gestures, never a phone bottom sheet verbatim).
No Qt/session/HTTP/socket verb is declared (D-C433-1). Wire codecs,
directory models and tile/terrain policy are linkpoint-base candidates
(base untouched, U-67).

## Wire

Low ids: ParcelInfoRequest 54 / Reply 55, EventInfoRequest 179 / Reply
180, JoinGroupRequest 343 / Reply 344, MapBlockRequest 407 (408/409
pre-exist). Requests reliable, agentData first, then parcelId UUID /
eventId U32 / groupId UUID; MapBlock flags U32, estateId U32, godlike
BOOL, minX/maxX/minY/maxY U16 clamped 0..65535 (defaults 0/0/false, no
codec-level normalisation). Reply field orders are pinned in
`include/linkpoint_base.h` (ParcelInfo 16 fields incl. agentId,
EventInfo 15, JoinGroup 3).

## Directory models

Parcel (F32 globals) and Event (F64) derive identically: grid =
trunc(global/256) coerced ≥ 0 (truncation, not floor — D-C433-2);
local = wrapped mod 256 coerced 1..254; localZ 0..4096; regionHandle 0
when both globals ≤ 0 else ((gridX·256)<<32)|(gridY·256); maturity
bit1 Adult > bit0 Moderate > General. MapTiles `globalToRegionHandle`
floors instead; `globalToLocal` matches. SimAccess rating gains 254
Offline / 255 Water; block online = present + non-blank name + access
not 254/255.

## Tiles: grid-aware, never Second Life fallback

Login `map-server-url` (string / list-first / other-stringified /
missing) through the pre-existing sanitizer (trim; http/https + host +
no userInfo), trailing `/` stripped, empty = null. `tileUrl` returns
null for null/blank/invalid base or negative coords — non-SL grids
never show Agni imagery (D-C433-3). Zoom clamped 1..8, coords aligned
down to step 2^(z-1), form `<base>/map-<z>-<x>-<y>-objects.jpg`.
Procedural terrain tile: size 16..512, north at row 0, slope/shade,
six colour bands vs water height, 4 m contours, 32 m hairlines,
footprint squares 0xFF80E8B8; PNG encode 24-bit RGB filter-0
IHDR/IDAT/IEND + CRC32 (stored zlib blocks here vs Android BEST_SPEED
deflate — compression level is not wire-visible, D-C433-4).

## Session

`mapServerUrl` / `mapBlocks` / `terrainVersion` flows. Connect seeds
URL, clears blocks/pending target/active window, cancels the four new
wait maps; teardown mirrors. LayerData non-empty patches republish
terrain version; empty/damaged silent. Current-region block seeded on
handshake + movement-complete (defaults access 13, water 20 clamped,
agents min(nearby+1,255), same-name kept). MapBlocks merge keeps
x>0 OR y>0 (0,5 kept — D-C433-5); name-lookup waiter completes on
no-target / case-insensitive match / canonical (0,0,blank) sentinel /
empty reply after the 3 s block-request window. `requestMapBlocks`
no-ops disconnected or while a name lookup pends; bounds normalised
then clamped. Awaited parcel/event/join/group-profile: require
connected, prior waiter cancelled, 8 s timeout (join = false), group
profile cache hit sends nothing. Join success sends
AgentDataUpdateRequest when connected + system "Joined <label>";
failure Error "Could not join group". `appendSystemMessage` trims,
empty no-op.

## Map screen (contract decisions)

Viewport centre grid coords, tile 48..280 (default 112), 200 ms
debounced MapBlockRequest, render bounds centre-anchored ±12 (never
drops centre), screen↔grid inverses (north up), pan/zoom clamps.
Tap online selects + fills destination, **no immediate teleport**
(old tap-to-teleport removed, D-C433-6); tap offline/water clears +
"Offline / Water (gx, gy) — teleport unavailable". Tile layer:
image > current-region terrain > surface; offline water + checkerboard
label at tile ≥96; region label at tile ≥64. Local terrain tile only
without a map server and with patches, 128 px, LRU 64 keyed
"gx,gy:v<version>". Zoom ×1.25/×0.8, recenter, 1-region pan steps,
inspector header, copy-SLurl fallback defaults 128/128/30, selected
teleport by handle. Layout ≥600 dp side-by-side (1.15/0.85), else
stacked map height max(52%, 240). Radar backdrop: URL > terrain >
water.

## Search inspectors + slash teleports

Places Inspect / events Details / groups Details; exact loading
labels; null = "… unavailable for <name>". Place/event teleport:
handle → by-handle, else simName → by-name, else unavailable; owner/
host profile gated on non-zero id (fallbacks Resident/Host, creator
first). Event cover line shows the **amount** value when cover > 0
(Android quirk mirrored, D-C433-5). Group: member Activate Tag/Group
Chat; open free joins immediately; open fee requires Confirm Join
(L$fee) with Cancel; invite-only disabled; joining disables buttons;
success closes with status. Slash teleport: scoped failure appends
`Teleport to "<name>" failed: <reason>` (cancellation rethrown, never
uncaught); unscoped same-region teleports local, else
`Teleport to "<name>" could not be started`.

## LocalGridServer

Login advertises `http://<host>:<port>/map`; GET tile regex, zoom
clamp, 200 PNG iff span covers the local region else 404.
MapBlock/MapName replies: one local block (access 13, flags echoed,
agents capped 255), name-miss sentinel (0,0,"",255), out-of-range
empty. Terrain tile footprints radius max(sx,sy)·1.5.

## Decisions

- D-C433-1: contract only; Qt map/search wiring is catch-up.
- D-C433-2: directory grid truncation vs MapTiles floor — both pinned.
- D-C433-3: no tile URL without a grid-advertised server, ever.
- D-C433-4: PNG compression level not part of the contract.
- D-C433-5: Android quirks mirrored as-is (0,5 block kept; event
  cover line prints amount), flagged.
- D-C433-6: tap selects, explicit Teleport CTA acts — no tap-teleport.

## Verification

`tools/map_search_teleport_harness.cpp` — 317 checks, Android vectors
(tile URLs, parcel/event coords, viewport, LRU, local tile) included.
Full suite counts in `docs/VERIFICATION.md`.

PENDING (honest, not faked): Qt 6 build; base .so link; Qt map/search/
radar wiring; live map-block/search-inspector/slash-teleport leg.
