# U-79 Live minimap + waypoints — Linux parameters

Mirror cycle 44 (Dec 1, 2026). Translation of the Windows WinUI 3
shell spec (Session 222, `u79-shell-spec.md` §§0–17, 790 lines) to
Linux parameters — never a copy of the Windows UI. The C ABI
contract is in `include/linkpoint_base.h` ("Live minimap +
waypoints" section); the link check is
`tools/u79_minimap_harness.cpp`.

## 1. What U-79 is (and what it is not)

U-79 is the last of the U-68–U-79 games-landscape run and the layer
on top of the minimap SL already ships — not a minimap from zero.

- **The official viewer ships a Mini-Map floater** (View >
  Mini-Map, Ctrl+Shift+M): realtime position, yellow dot + cone of
  light for self (facing + field of view), zoom Close/Medium/Far,
  Rotate Mini-Map preference, green dots for other residents with
  altitude shape (`^` above, `v` below), yellow dots for nearby
  friends, hover for a name, right-click a dot for the profile,
  double-click the minimap to teleport, cyan blocks for objects you
  own, fuchsia for group-deeded, dark grey for others', red when
  the region is offline. The World Map click places a temporary
  marker and the 3D view shows a beacon (vertical light column)
  toward it until you get within a few meters.
- **What no viewer ships (the U-79 layer):** a persistent waypoint,
  a party marker distinct from a friend dot, a ping pin (U-75), a
  route/bearing line, off-region dots on the minimap itself. U-79 is
  that layer, on top of the SL minimap's shape.
- **The feed finding (F353.5, carried):** the base already carries
  every feed the minimap needs — CoarseLocationUpdate →
  applyCoarse → `_nearby`, MapBlockReply → MapBlockInfo, MapTiles,
  teleport(), SEE_ON_MAP. What is missing is the marker layer, not
  the data: no waypoint / marker / ping / beacon type, no map-image
  fetch, no tile cache, no handle helper for shells.
- **The design lead line is still wrong (K-U79-1, O380.1):** "Shell
  over the U-25 map data + the U-14 radar surface" mis-numbers both
  — U-25 is directory search, U-14 is group chat. The map data is
  core-net `MapBlocks` + `MapTiles` and the radar feed is `_nearby` /
  CoarseLocations. Landing owns the one-line fix; this doc records
  the correction, it does not edit the design passage.
- **Scope:** one live minimap + one waypoint slot + the marker
  kinds that ride it (self, friend, other resident, party, ping pin,
  waypoint flag, edge arrows). Out of v1 (F353.10): multi-region
  minimap (neighbours), tile server for non-SL grids, road-following
  routes, minimap object blocks (cyan/fuchsia/grey — no feed),
  indoor/floor-plan layers.

## 2. Linux host — M2 strip, M3 overlay

The minimap is a live strip inside the MAP tab, not a new window
and not a floater (D-U79-1, deciding D-U79-S4's proposed host).
The MAP tab keeps its full-map tile canvas below; the minimap
strip sits above it. The WAYPOINT row (U-75, §6.1) stays the
own-waypoint row and gains the teleport button when the claim
lands it.

| Spec element | Linux (Qt 6) | Real behaviour |
|---|---|---|
| Minimap canvas (SL Mini-Map floater shape, adapted) | Custom `QWidget` 300×300 px at the top of the MAP tab (fills the tab width minus padding, keeps aspect on resize — the window is resizable, the canvas never stretches the tile) | Live markers per §5; background per §4.6; click sets the waypoint (§6.2); double-click sets + (with the verb) teleports (§6.4) |
| Zoom CLOSE / MEDIUM / FAR | `QSegmentedButton`-style `QToolButton` group, CLOSE/MEDIUM/FAR | Fixed spans 64 / 128 / 256 m (D-U79-3); default MEDIUM 128 m; the span reads in the status line (`span 128 m`); the SL Close/Medium/Far metre spans are still unpinned (O353.2 — G-U79-1) |
| ROTATE toggle (north-up / facing-up) | `QToolButton` ROTATE | **M3-gated, shown disabled in M2** with the honest line `Rotate arrives with the 3D view — no heading source yet.` (D-U79-4; `bodyYawRadians` exists at ViewerSession.kt:5132 but the compass convention is unverified) |
| Self marker | Painted filled circle + white ring + `YOU` label | §5.1: a plain dot in M2 (no arrow, no FOV wedge — no heading source); arrow + wedge arrive with the heading in M3 (D-U79-5) |
| Friend / other / party markers | Painted shapes + name on hover/select | §5.2–§5.4: shapes, never colour-only (U-74 F347.5); altitude `^`/`v` marks (10 m proposal, O353.3) |
| Ping pins | Painted pin glyph + type word | §9: the U-75 adapter's output; transient 8 s; a person-ping is a snapshot, never a live track |
| Waypoint flag + bearing line + distance | Painted flag glyph + line + `<N> m · <bearing>°` | §6: one slot (D-U79-S5); bearing line is a straight line in v1 (GTA road-following needs a nav mesh SL does not have) |
| Edge arrows (off-map markers) | Painted triangle at the edge circle + `<N> m` | §5.5: clamped to the edge circle with the distance in the label |
| WAYPOINT row (U-75, extended) | `QLabel` + `QPushButton` CLEAR WAYPOINT + `QPushButton` TELEPORT TO WAYPOINT | §6.5: `WAYPOINT · <sender> <TYPE> <x, y, z> · <N> m`; TELEPORT TO WAYPOINT is claim-gated (D-U79-8) — until then the row never offers TELEPORT |
| Minimap status line | `QLabel` | Real text only: `live minimap · span 128 m · north-up` when live; `vector grid — no map tiles on this grid` on OpenSim (§4.6); never a mock count |
| Text mode MARKERS section | List rows in the MAP tab (§10) | The U-60 shape: waypoint + markers with distance + bearing as numbers; no drawing |

The window's panel title, LCARS rule (Joe's labelling rule): the
minimap strip carries no separate screen code — it is part of
MAP · 1030 (D-U79-S4). The strip header reads `MINIMAP` as a
sub-label under the `MAP · 1030` panel title, on the LCARS Console
geometry shared with the session window (pure-black void, real
split-frame geometry, Ktheme tokens only — no per-screen hex).

**Qt 6 status (honest):** there is no Qt 6 on this VM and no MAP
tab built in the Linux shell yet — the strip, the tab, and the M3
overlay are specified-not-built. Nothing in this doc is a Qt build
claim. The M3 corner overlay (256×256 px over the 3D view,
D-U79-2) is specified-not-built in the same way: the viewport is
an honest placeholder until the Filament 3D view lands.

**Keyboard-first (Linux parameters):** the strip is reachable by
Tab from the MAP tab's tile canvas; arrow keys move the keyboard
focus marker across markers (the focused marker's name + distance
read in the status line); Enter on the focused point sets the
waypoint; Esc clears the focus (and, on the WAYPOINT row, clears
the waypoint — same Esc-cancel shape as the camera floater).
No mouse-only action exists: every click path has a keyboard path.

## 3. Data the shell may show — and where each comes from

| Shown | Source | Linux status |
|---|---|---|
| Self position `<x, y, z>` | `RegionInfo.position` (`lp_region_json`) | **Dependency — no `lp_region_json` in this header yet.** The minimap reads it through the region surface when it lands; `null` → the self marker is omitted, never `128, 128, 26` by default (map spec §3 rule) |
| Current region name + handle | `RegionInfo.name` / `.handle` (`lp_region_json`) | Same dependency. Handle is the waypoint's region key; grid coords derive as `(handle ushr 32)/256`, `(handle and 0xFFFFFFFF)/256` (map spec §3) |
| Nearby avatars (id, name, x, y, z, distance) | `_nearby` via `lp_nearby_json` | **Landed in this header** (cycle 43 shape). `NearbyAvatar` (Models.kt:80) — x/y/z ints, z already ×4 to metres; sorted by distance; refreshed on `LP_EVENT_NEARBY` (kind 3) + the 1 s poll (§4.7) |
| Self root position (others' join) | `avatarRootPosition(id)` (ViewerSession.kt:2654) | Base pin verified (private; the U-66 helper — the minimap consumes it, never re-derives it). No C ABI name minted for it here |
| Region tile image | `MapTiles.tileUrl(x, y)` per tile (§4.6) | Base pin verified (tools/MapTiles.kt:20). SL grids only; the minimap shows the CURRENT region's tile only (one image, not the 3×3) |
| Region tile (vector fallback) | `MapTiles.WATER_COLOR` (`0xFF1B3A5C`) + tile border + name label | Base pin verified (tools/MapTiles.kt:22). Always on OpenSim; on SL when the tile fetch fails (map spec §6.3) |
| Region blocks (name, access, agents, mapImageId) | `MapBlockInfo` via `lp_map_snapshot_json` | **Dependency — no `lp_map_snapshot_json` in this header yet** (owned by the MAP · 1030 surface). `mapImageId` is carried, never fetched — the GetTexture route is out of M2 (map spec §6.4) |
| Own waypoint | `lp_ping_json`'s `waypoint` field (U-75 §8) | **Dependency — no `lp_ping_json` in this header yet** (no U-75 surface on Linux). One owner per key (audit C10) — the minimap reads the U-75 getter, it does not mint a second waypoint getter (§12). Until U-75 lands, the shell holds the waypoint in its own session-local slot (the M2 fallback, §6.6) |
| Live pings | `lp_ping_json`'s `pings` array (U-75 §8) | Same U-75 dependency. Transient slots; expiry from `expires_at_ms` on the 1 s poll |
| Party members + leader | U-78 party snapshot (party getter, U-78 §12 shape) | **Dependency — no party surface on Linux yet.** Positions come from `_nearby` joined on member id — never a second feed (§8) |
| Friend map rights | `Friend.givenSeeOnMap` / `hasSeeOnMap` (Models.kt:69/:75) | Base pins verified. Bit 2, needs the online bit with it (§8, U-78 §9 rule) |

**No other position data exists in the shell.** There is no
off-region avatar feed — CoarseLocations covers the current region
only. A cross-region waypoint carries a region name + a bearing
line, never a dot (§6.3).

## 4. The minimap

### 4.1 Geometry (survey F353.6, T1–T3 — carried, not re-derived)

- Region 256×256 m; CoarseLocation axes are u8 (0–255, 1 m steps),
  z ×4 to metres; region handle is
  `((blockX*256)<<32)|(blockY*256)`; local teleport position is
  float x/y/z in region-local metres.
- North-up mapping: `px = centre + dx*scale`,
  `py = centre − dy*scale` (north is +y, screen y flips).
  Rotate mode (M3) rotates the offset by −heading so facing is up
  (survey T2: heading 90° → north marker appears screen-right).
- Zoom is a span in metres (whole region 256 m at the widest).
- Bearing is `atan2(dx, dy)` from north, clockwise (survey T4:
  (128,128)→(200,200) = 101.82 m, 45° NE; due-west = 270°).
- Off-map markers clamp to the edge circle with the distance in the
  label (survey T3: span 64 m, marker 100 m east → clamped at the
  edge circle with label "100 m").
- The pure helpers `lp_minimap_project`, `lp_minimap_bearing_degrees`,
  `lp_minimap_distance_m`, `lp_minimap_edge_clamp`,
  `lp_minimap_region_handle` implement exactly this math; the
  harness checks them against T1/T3/T4/T6.

### 4.2 Zoom (D-U79-3)

Three fixed spans — CLOSE 64 m, MEDIUM 128 m, FAR 256 m — as the
shell's constants, default MEDIUM. The exact SL Close/Medium/Far
metre spans are unpinned (O353.2, G-U79-1): if the claim pins
different values, the three steps change to the SL values and this
section is corrected then. The shell never presents its steps as the
SL values. Zoom is a span change only — it never re-fetches tiles
(the minimap shows one tile, stretched to the span; the full-map
canvas keeps its own 0.5–3.0× zoom, map spec §2).

### 4.3 Rotate (D-U79-4)

North-up only in M2. The ROTATE toggle is shown disabled with the
honest line `Rotate arrives with the 3D view — no heading source
yet.` The heading source is the M3 claim item: derive a compass
heading from `ViewerSession.bodyYawRadians` (:5132, 0 faces east)
and record the convention then (map spec §7 owns the same gap).
The shell never rotates the minimap by a guessed heading, and never
shows a north indicator pointing anywhere but north in M2.

### 4.4 Self marker (D-U79-5)

M2: a plain filled dot + `YOU` label — no arrow, no FOV wedge.
The SL shape is a yellow dot + cone of light for self (facing +
field of view), but the cone needs the heading M2 does not have; a
north-pointing arrow would be a lie whenever the avatar faces
elsewhere. M3: the dot becomes the SL arrow + FOV wedge when the
heading lands. The self marker is always centred (the minimap
follows the self position; pan is the full-map canvas's job, not
the minimap's).

### 4.5 Altitude marks

`^` above / `v` below per the SL legend, threshold 10 m proposed
(O353.3, G-U79-2): dz ≥ +10 m → `^`, dz ≤ −10 m → `v`, inside
±10 m → plain dot (survey T7). The mark rides the marker shape,
never colour alone. The threshold is the survey's proposal; the
claim pins it. Helper: `lp_minimap_altitude_mark`.

### 4.6 Background (D-U79-13)

- **SL grids:** the current region's tile image from
  `MapTiles.tileUrl(x, y)`, fetched shell-side (Qt network access,
  under the map spec §6.3 rules: disk cache under
  `~/.cache/linkpoint/map-tiles/`, cached tile shown while its
  refresh is in flight, a failed fetch shows the vector fallback
  for that tile — never a broken-image icon). The tile host
  question (map.secondlife.com vs the Akamai CDN host, map spec
  §6.2) is the same open item for both surfaces; the implementation
  session decides it once for the map and the minimap together.
- **OpenSim:** the vector fallback is the **normal** rendering, not
  an error state (map spec §6.3): water colour + border + name
  label, status line `vector grid — no map tiles on this grid`.
- **mapImageId route:** out of M2 (map spec §6.4 — needs the
  texture pipeline, U-27/U-29 area). The minimap never fetches
  through the GetTexture cap in M2.

### 4.7 Refresh

The shell re-reads `lp_nearby_json` on `LP_EVENT_NEARBY` (kind 3),
`lp_region_json` on `LP_EVENT_REGION` (kind 7), `lp_ping_json` on
`LP_EVENT_PING` (U-75 — "the waypoint changed" is one of its
triggers), and re-reads all three on its 1 s poll (diagnostics D1
precedent — no 1 Hz event flood for values the shell can compute:
ping expiry from `expires_at_ms`, waypoint arrival from the live
distance, edge-clamp labels from the live positions). No new event
kind is proposed for the minimap's refresh (§12).

## 5. Markers

Marker kinds, shapes, and rules. Markers are never colour-only
(U-74 F347.5 — shape + label per marker; the U-74 cue table's
radar rows are the same two shapes, applied here). The Linux cue
colours come from the U-74 Okabe-Ito table
(docs/U74-ACCESSIBILITY-PARAMETERS.md §3): radar friend dot
#009E73 + filled circle, radar stranger dot #D55E00 + hollow
diamond — the colour is the Ktheme cue, the shape + label is the
differentiator. The colourblind presets remap cue ROLES, never
marker kinds.

### 5.1 Self

Filled circle with a white ring + `YOU` label. Always centred.
M2: no arrow, no wedge (D-U79-5).

### 5.2 Friends

Filled circle + name on hover/select (the U-74 radar friend dot:
`#009E73` + filled circle). Yellow in the SL legend; the Linux cue
follows the U-74 table, not the SL colour.

### 5.3 Other residents

Hollow diamond + name on hover/select (the U-74 radar stranger
dot: `#D55E00` + hollow diamond). Green in the SL legend; the
Linux cue follows the U-74 table. Altitude `^`/`v` marks ride
the diamond (§4.5). Every avatar in the region is visible by
design — that is how the official viewer's green dots work
(F353.9); the shell never hides a stranger's dot in-region.

### 5.4 Party members (D-U78-S5 — this spec lands it)

Party dots are a U-79 marker kind, distinct from a friend dot:
filled circle with a double ring + name, and the leader carries
the `LEADER` word tag (U-78's leader-tag rule — a word, never
colour alone). A party member who is also a friend shows the
party shape, not the friend shape — one marker per avatar, the
party kind wins. Right-click a party dot offers the party
context (same actions as the PARTY tab row, U-78 §2.3) — it starts
no teleport and sends no lure by itself.

### 5.5 Edge arrows

A marker outside the current span clamps to the edge circle as a
triangle pointing outward + a `<N> m` label (WoW / Forever shape,
survey T1/T3). The label is the distance, not a name — the name
appears on hover/select, same as an in-map marker. Edge arrows
exist for every marker kind (friend, other, party, waypoint, ping
pin) — the kind's shape is kept in miniature inside the triangle's
label where the kind matters (waypoint and ping pin keep their
flag/pin glyph at the edge; avatars keep the triangle).

### 5.6 What is NOT drawn

- Minimap object blocks (cyan/fuchsia/grey SL legend) — no feed
  (G-U79-11, F353.10). Never drawn from invented data.
- Region-offline red — the region is either connected (the minimap
  is live) or the session is disconnected (the minimap shows the
  honest `Not connected` state, §2). No red-overlay state.
- A second self marker for the camera — the minimap centres on
  the avatar, not the camera, until spectator mode (§5.7).

### 5.7 Spectator mode (D-U79-9 — this spec's own call)

While spectating (U-72), the minimap centres on the spectated
subject: the subject marker becomes the centred marker and the
self marker renders as an ordinary friend/other marker at the
self position. The U-72 spec is silent on the minimap; this is
the shell spec's decision, and the U-72 claim/session may revise
it. Rationale: spectator is a camera mode over the 3D view, and
the minimap follows the camera subject — the same rule as the
U-72 camera bar following the subject.

## 6. The waypoint

One slot, shared by U-75 and U-79 (D-U79-S5 / F-U79-S8). The U-75
WAYPOINT row IS the own-waypoint row; U-79 adds the map-tap /
chat-link set paths, the minimap + bearing line, and
teleport-to-waypoint around the SAME slot. There is no second
waypoint surface and no per-sender waypoint row.

### 6.1 Model (proposed v1, F353.7 — claim pins it)

One waypoint per session: region handle + x/y/z + source
(map-tap / chat-link / promoted-ping) + created time. Persists
until cleared, replaced, or arrival. Arrival radius proposed 4 m
(SL's world-map beacon clears "within a few meters" — unpinned,
O353.4, G-U79-3): when the live distance from
`RegionInfo.position` drops below 4 m, the waypoint clears and
the WAYPOINT row returns to its empty state (survey T7: 3.61 m →
clear, 5 m → keep). Setting a new waypoint replaces the old one
(FFXIV Flag rule — one at a time, no queue, no history).
Helper: `lp_minimap_arrival` (distance < 4 m).

### 6.2 Set paths

| Path | How | Rule |
|---|---|---|
| Map tap | Click the minimap canvas | Same-region only: the tapped point becomes region-local (x, y) at the avatar's z. The minimap shows only the current region, so a tap can never set a cross-region waypoint. Keyboard path: Enter on the focused point (§2) |
| Full-map tap | Click a tile on the MAP tab full-map canvas | Only when the tapped tile is the CURRENT region — otherwise the tap selects the region (map spec §2), it does not set a waypoint. No position data exists for another region. |
| Chat coordinate link | Click a `secondlife://<region>/<x>/<y>/<z>` link in chat → context menu → SET WAYPOINT | Any region: the SLURL carries region + coords. The chat line's existing action (open the Teleport screen with the SLURL prefilled, teleport spec §3) stays; SET WAYPOINT is a second menu item, not a replacement. The resolver is the teleport spec's §4 resolver — the shell reuses it, it does not re-implement SLURL parsing. |
| Promoted ping | PROMOTE TO WAYPOINT from a ping line (U-75 §5.3/§6.1) | A ping becomes a waypoint only when the receiver promotes it; a ping on its own stays transient (8 s). The promoted waypoint keeps its sender + type in the row (`WAYPOINT · <sender> <TYPE> <x, y, z> · <N> m`). |

A waypoint is NOT a landmark (TELEPORT · 1040): landmarks are
inventory items (assetType 3) that teleport; waypoints are
session-local pins that do not teleport — until the claim lands
the verb (§6.5).

### 6.3 Cross-region waypoints

A waypoint in another region shows as a region-name + bearing
line, not a dot (D-U79-S5): the WAYPOINT row reads
`WAYPOINT · <region> · <N> m · <bearing>°` and the minimap shows
the bearing line from the self marker to the edge circle in the
waypoint's direction (bearing from `atan2(dx, dy)` — but there is
no dx/dy for another region; the line points at the bearing
computed from the two regions' grid positions, and the row says
so: the line is a region bearing, not a position bearing). No
position data exists for another region, so the shell never draws
a dot for it, never invents coordinates, and never shows a
distance more precise than the region-to-region distance. The
route line is a straight bearing line in v1 — GTA's
road-following route needs a nav mesh SL does not have.

### 6.4 Double-click (the SL shape, adapted)

The official viewer double-clicks the minimap to teleport to that
position. In M2, double-clicking the minimap SETS the waypoint
only — the teleport half waits on the direct-handle verb (§6.5).
With the verb landed, double-click sets the waypoint AND teleports
to it (one gesture, two steps, the teleport progress overlay
showing as usual). The shell never teleports on double-click
before the verb exists: a double-click that silently did nothing
would be a dead control, and one that teleported via a synthesised
`teleport(regionName, …)` would pay a MapNameRequest round trip
the waypoint does not need (D-U79-S6).

### 6.5 Teleport-to-waypoint (D-U79-8)

The WAYPOINT row's TELEPORT TO WAYPOINT button exists in v1 and
is enabled only when the claim has landed the direct-handle
teleport verb. Until then the row never offers TELEPORT (the map
spec's U-75 M2 rule stands — K-U79-3). The verb takes the
waypoint's region handle directly — no MapNameRequest round trip
(D-U79-S6; survey F353.7). The shell never synthesises it from
`teleport(regionName, …)`: the handle is already known, and the
round trip would re-resolve a name the waypoint already resolved.
The verb name is the claim's (O-U79-S4, G-U79-9); this contract
records it as `lp_minimap_waypoint_teleport` (PROPOSED-ONLY) and
never invents a final name. The teleport uses the standard
progress overlay (session-window §5.7) and the CANCEL rule (map
spec §5.4 — CANCEL is local-only, it never sends
TeleportCancel).

### 6.6 Persistence (D-U79-11 — proposed, claim decides)

Proposed: per-account file, in the `# linkpoint-camera-presets v1`
shape (a small versioned text file under the shell's per-account
store, one waypoint per account, written on set/clear). Linux
file (proposed — pin the name + format per platform, do not
invent a base format):

`~/.config/linkpoint/waypoints/<normalized-account>/waypoint.txt`

Format (v1, proposed):

```
# linkpoint-waypoint v1
region_handle=<int64>
region_name=<name>
x=<float>
y=<float>
z=<float>
source=map-tap|chat-link|promoted-ping
sender=<name or empty>
type=<type or empty>
created_ms=<int64>
```

Helpers: `lp_minimap_waypoint_serialize` /
`lp_minimap_waypoint_parse` — the parse is fail-safe: a corrupt
or empty file means NO waypoint (never a guessed position, never
a crash). Rationale: a waypoint is a navigation aid the resident
set deliberately — like the FFXIV Flag, it should survive a
relog. The alternative (session-only, U-75's current rule —
"session-local until a store lands") is the fallback if the claim
decides against persistence. The claim decides (O353.5, G-U79-4);
until it does, the waypoint is session-local and clears on
logout. The shell never persists a waypoint to a shared or
grid-visible store — a waypoint is self-only unless shared (§11).

### 6.7 Beacon (M3)

The SL world-map marker shows a beacon column in the 3D view.
M2 has no 3D view, so there is no beacon in M2. M3 draws the
beacon column at the waypoint when it is in the current region
(a vertical light column, the SL shape, Filament-side). The beacon
is display-only — it never moves the avatar and never sends
anything to the grid.

## 7. Sharing a waypoint

A waypoint is self-only unless shared by an explicit action
(F353.9):

- **Share to the party (U-78):** an explicit share action on the
  WAYPOINT row — the verb is a U-78 verb (the party's explicit
  share), not a U-79 name. The shared waypoint arrives at party
  members as a party marker (§5.4), not as their own waypoint —
  each member's own slot is untouched unless they promote it.
- **Send as a ping (U-75):** the waypoint's position can be sent
  as a ping via `lp_ping_send` (target kind 3, coords) — the ping
  is a position snapshot, never a live track (F353.9 / F349.8).
- **Never automatic:** the shell never broadcasts a waypoint on
  set, never attaches it to a teleport, and never writes it to a
  group or a landmark. A waypoint shared without the resident's
  explicit action would leak a position the resident did not
  consent to share.

## 8. Party markers (U-78 §9, landed here)

The gating rule was recorded in U-78 §9 so U-79 would not
re-derive it; this section applies it:

- A member is only located on the party's map when we hold
  SEE_ON_MAP over them (bit 2), and the map bit needs the online
  bit with it (bit 1): `rightsHas 3 → located, 1 → hidden,
  2 → hidden, 0 → hidden` (U-78 T5). `Friend.hasSeeOnMap` /
  `givenSeeOnMap` (`Models.kt:69`/:75) is the check; the shell
  never locates a member from the nearby feed without it.
- **Off-region members show no dot, ever** (F353.9): coarse
  locations cover the current region only. They show as "in party,
  elsewhere" with no position (the `Elsewhere` row state, U-78
  §2.2). Off-region party dots are the O353.7 open pin — the
  region lookup path + SEE_ON_MAP gating for them is the claim's
  (G-U79-6).
- A member who has not granted the right shows name + voice state
  but no position — the party must never leak a coarse position
  the member did not grant.
- **Blocked members:** mute/block per member rides the U-67 mute
  surface (U-78 §11); U-67 is still IN PROGRESS (WORK-QUEUE
  :2489), so until it lands the shell cannot know blocked state
  and a blocked member's dot renders normally — recorded as gap
  G-U79-14, not faked meanwhile.

## 9. Ping pins (U-75 §6.3 adapter — landed here)

The ping → minimap-pin adapter takes a `Ping` (position +
sender + type + expiry) and produces a minimap pin at the ping's
region-local position. This doc defines the pin; U-75 defined
the adapter's input.

- **Pin shape:** a pin glyph + the type word (`GOING`,
  `DEFENDING`, … — the U-75 §2.1 enum, 0–6) + the sender's name on
  hover/select. The type is a word, never colour alone.
- **Lifetime:** the pin lives while the ping is live (8 s per the
  U-75 survey) and dies with it — expiry is derived from
  `expires_at_ms` on the 1 s poll, no expiry event (§4.7).
- **Person-ping:** a position snapshot, never a live track
  (F353.9 / F349.8) — the pin stays where the ping was sent even
  if the sender moves; the shell never updates it from `_nearby`.
- **Own ping:** the sender's own ping pins at the sender's
  position at send time, same rule.
- **Promote:** PROMOTE TO WAYPOINT turns the pin into the own
  waypoint (§6.2) — the pin goes, the flag appears, the chat line
  stays as history (U-75 §10 T11).
- **Minimap-pin capability:** `minimap_pin` in
  `lp_ping_capabilities_json` flips with U-79 (U-75 §8) — until
  this claim lands it reads `false` and the pins are not drawn.
- **Linux dependency:** the U-75 ping surface (`lp_ping_json`,
  `lp_ping_send`, `lp_ping_promote_waypoint`) does not exist in
  the Linux header yet — the adapter has no input to adapt until
  it lands. Recorded, not faked.

## 10. Text mode (U-60 shape)

Text mode has no rendered map (text-mode §10: "no mini-map" — by
design, not by omission). The U-79 text-mode form is a MARKERS
section in the MAP tab list — the survey's F353.8 marker list,
as numbers in rows:

- **WAYPOINT row:** `WAYPOINT · <region> · <x, y, z> · <N> m ·
  <bearing>°` (same text as the graphical row, §2) + CLEAR
  WAYPOINT / TELEPORT TO WAYPOINT actions (same gating, §6.5).
- **Marker rows:** one row per marker — `<name> — <N> m away ·
  <bearing>° <direction>` (direction word from the bearing:
  N/NE/E/SE/S/SW/W/NW) + kind word (FRIEND / RESIDENT / PARTY /
  PING / WAYPOINT) + altitude mark where it applies. The rows
  reuse the nearby list's line format (session-window §5.5) —
  nothing is drawn, nothing is invented as ASCII art.
- **Narrator:** the marker list is a live region; the narrator
  announces the nearest marker + the waypoint distance on change
  (the Apple survey's VoiceOver shape, adapted to the Linux
  narrator — the text-mode spec §16 owns the live-region mapping).
  Linux: the announcement rides the U-74 live-region rule —
  assertive only for the waypoint arrival/clear, polite for
  marker-list changes.
- The MARKERS section appears only while connected; while
  disconnected it shows the honest `Not connected` line.

## 11. Privacy

Consent at every step (F353.9, U-78 §11):

- **In-region dots are SL-canonical.** Every avatar in the region
  is visible on the minimap by design — CoarseLocationUpdate
  carries everyone, friend or not. The friend distinction is the
  shape + the hover name; SEE_ON_MAP does NOT gate the in-region
  minimap (it governs the world-map friend lookup across regions,
  not the minimap).
- **Off-region dots are consent-gated.** No position without
  SEE_ON_MAP + online (§8). A party member who has not granted
  the right shows no dot, ever.
- **A waypoint is self-only unless shared** (§7) — by explicit
  action to the party, or sent as a ping. The shell never
  broadcasts it.
- **A person-ping is a snapshot, never a live track** (§9).
- **Muted avatars (O353.8, G-U79-7 — proposed, claim decides):**
  the shell proposes a setting `muted_dot` with hide/dim,
  default DIM (SL shows the dot; dimming keeps the information
  while honouring the mute — the U-57 visual-mute precedent).
  Until the claim decides, muted avatars render normally and the
  setting row shows the honest line `Muted-avatar dots arrive
  with the U-79 core.`
- **Nothing persisted without consent:** the waypoint file (§6.6)
  is per-account and local; no position history is written, no
  marker log is kept, and the minimap keeps no record of where
  anyone has been.

## 12. C-ABI shape (deferred — 4 names proposed, PROPOSED-ONLY)

**Freeze: 216 -> 220 standalone / 226 -> 230 standing order,
PROPOSED-ONLY.** The four names are the pre-stage shape the
Windows spec §12 records (0 new events + 1 capabilities getter
+ 3 actions, provisionally +4 → 177 / 243 in the Windows freeze
chain — the Linux freeze chain is separate: 216 / 226 after
cycle 43, so +4 → 220 / 230 here):

- 0 new events (refresh rides `LP_EVENT_NEARBY` (3) +
  `LP_EVENT_REGION` (7) + `LP_EVENT_PING` (U-75) + the 1 s poll,
  §4.7).
- 1 capabilities getter: `lp_minimap_capabilities_json` (flat
  snake_case booleans per audit C7 — keys: `minimap`,
  `waypoint_set`, `waypoint_teleport`, `rotate`,
  `edge_indicator`, `markers`, `party_markers`, `ping_pins`).
- 3 actions in the order the model lists them:
  `lp_minimap_waypoint_set` / `lp_minimap_waypoint_clear` /
  `lp_minimap_waypoint_teleport` (direct-handle verb — the
  handle is already known, no MapNameRequest round trip).
- The waypoint itself stays owned by `lp_ping_json` and is
  never duplicated into a minimap getter — there is NO
  `lp_minimap_waypoint_get` (see §3: Linux has no
  `lp_ping_json` yet; the read path is a U-75 dependency).

The pre-stage confirms the count, assigns the final names, and
does the freeze arithmetic — the +4 here is provisional, not
frozen. Alternative the pre-stage may take: fold the minimap
keys into `lp_map_capabilities_json` (the minimap lives in
MAP · 1030) instead of a standalone getter — one owner per key
either way (audit C10).

**Names that must NOT be confused with U-79's:**
`lp_map_snapshot_json` / `lp_map_lookup` (MAP · 1030 — the
full-map surface; the minimap reads the snapshot, it does not
replace it); `lp_ping_json` / `lp_ping_promote_waypoint` /
`lp_ping_clear_waypoint` (U-75 — the waypoint store and its
promote/clear verbs; U-79's set/clear are the map-tap and
chat-link paths, not a second store); `lp_teleport` /
`lp_teleport_home` / `lp_teleport_to_coords` (map/teleport —
name-based teleports; the waypoint verb is direct-handle);
`lp_teleport_to_landmark` (TELEPORT · 1040 — landmarks are
inventory items, waypoints are not); `lp_spectate_*` (U-72 —
SPECTATE follows a friend, it does not set a waypoint; the two
share the Friends/Radar rows and the minimap-centring rule
(§5.7) and nothing else); `lp_party_*` (U-78 — the party
snapshot is the member source, the minimap is the display).

## 13. M2 / M3 split table

| Piece | M2 (this spec's ship shape) | M3 / later |
|---|---|---|
| Minimap strip (MAP tab) | Ships: live markers, tile/vector background, zoom CLOSE/MEDIUM/FAR, WAYPOINT row, edge arrows + distance | — |
| Waypoint set (map tap, chat link, promoted ping) | Ships: one slot, clear/replace/arrival-4 m, cross-region region-name + bearing line | — |
| Waypoint persistence | Session-local in M2; per-account file proposed (§6.6), claim decides | File lands with the claim if decided |
| TELEPORT TO WAYPOINT + double-click teleport | NOT in M2 — row never offers TELEPORT until the direct-handle verb lands | Claim verb (§6.5); double-click sets + teleports then |
| ROTATE toggle | NOT in M2 — shown disabled with the honest line (§4.3) | Heading derivation from `bodyYawRadians` + toggle live |
| Self arrow + FOV wedge | NOT in M2 — plain dot (§4.4) | With the heading |
| Beacon column | NOT in M2 — no 3D view | M3 (§6.7) |
| Minimap corner overlay (3D view) | NOT in M2 — the viewport is an honest placeholder; the MAP-tab strip carries the minimap | M3 (§2, D-U79-2) |
| Party markers | Ships: SEE_ON_MAP-gated dots, Elsewhere row state (§8) | Off-region dots (O353.7) with the claim |
| Ping pins | Ships: adapter output, transient 8 s (§9) | — |
| Text-mode MARKERS section | Ships: waypoint + marker rows with distance + bearing (§10) | — |
| Muted-avatar dots | Render normally in M2; setting row shows the honest line (§11) | hide/dim setting with the claim |
| Minimap object blocks / multi-region / road-following routes | OUT of v1 (§1) | Not planned |

## 14. Test vectors T1–T16

Survey vectors T1–T7 (F353.7, 42 checks — carried, not
re-derived; the harness re-checks the ones with a pure-math
face):

- **T1 — north-up mapping:** avatar (128,128), map 200 px, span
  256 m → marker (192,64) at px (150,150); marker (128,192) south
  at (100,50); self at centre (100,100). Catches the y-flip.
- **T2 — rotate-with-heading:** heading 90° (facing east) → north
  marker appears screen-right (150,100); heading 180° →
  screen-bottom (100,150); heading 0° unchanged (100,50).
  Rotation is −heading, verified by matrix. (M3 — the ROTATE
  toggle is disabled in M2; the vector is recorded for the
  heading claim.)
- **T3 — zoom + edge clamp:** span 64 m, map 200 px → marker 100 m
  east is off-map, clamped to the edge circle (radius 100 px) at
  (200,100) with label "100 m"; marker 20 m east stays unclamped
  at (162.5,100).
- **T4 — waypoint bearing/distance:** (128,128)→(200,200) =
  101.82 m, 45° (NE); due-west waypoint = 270°. Bearing
  `atan2(dx,dy)` from north.
- **T5 — CoarseLocation decode:** bytes [n=2, (128,64,10),
  (200,100,5), you=0, skip, count=2, ids] → avatar1 (128,64,40),
  avatar2 (200,100,20); youIndex 0 skipped; z ×4 verified.
  (Base-internal decode — the harness does not re-decode wire
  bytes; the live leg replays it through `lp_nearby_json`.)
- **T6 — region handle:** block (1000,1000) → handle
  1099511628032000 (`(256000<<32)|256000`); block (0,0) → 0.
- **T7 — waypoint arrival + altitude marks:** waypoint (200,200),
  avatar (198,197) dist 3.61 m < 4 m → clear; (195,200) dist 5 m
  → keep; altitude dz +12 → `^`, −15 → `v`, +5 → dot (threshold
  10 m proposed, unpinned).

Shell vectors (this doc, adapted from the Windows spec):

- **T8 — waypoint row.** No waypoint → empty state text
  (`No waypoint — promote a ping from chat to set one.`); promote
  a ping → row shows `WAYPOINT · <sender> <TYPE> <x, y, z> ·
  <N> m`; CLEAR WAYPOINT → empty state again; TELEPORT TO
  WAYPOINT is disabled with the honest line until the verb lands.
  The row never offers TELEPORT before then.
- **T9 — map-tap set.** Tap the minimap at region-local (200,200)
  → waypoint set there, flag + bearing line + `101.82 m · 45°`
  appear; tap a full-map tile of another region → the region is
  selected, no waypoint is set.
- **T10 — chat-link set.** Click a `secondlife://Region/200/200/25`
  link in chat → context menu offers SET WAYPOINT beside the
  Teleport-screen prefill; SET WAYPOINT sets a cross-region
  waypoint → row reads `WAYPOINT · Region · <N> m · <bearing>°`,
  minimap shows the region bearing line, no dot.
- **T11 — arrival.** Waypoint (200,200); avatar walks to (198,197)
  → distance 3.61 m < 4 m → waypoint clears, row returns to the
  empty state, flag leaves the minimap. At (195,200) (5 m) the
  waypoint stays.
- **T12 — edge clamp.** Span 64 m; a friend 100 m east renders as
  a triangle on the edge circle with label `100 m`; at 20 m east
  the friend renders unclamped as a filled circle.
- **T13 — party gating.** Member with rightsHas 3 → party dot
  (double ring + name); rightsHas 1/2/0 → no dot, Elsewhere row
  state; off-region member → no dot, ever.
- **T14 — muted dot (default).** A muted avatar's dot dims (the
  proposed default); with the setting on hide, the dot is absent
  and the row still lists the avatar (the list never hides a
  resident the grid reports).
- **T15 — text mode.** MARKERS section lists the waypoint +
  markers with distance + bearing as numbers
  (`<name> — <N> m away · <bearing>° <direction> · FRIEND`);
  no drawing, no ASCII map.
- **T16 — rotate disabled in M2.** ROTATE toggle shows the honest
  line; the minimap stays north-up; no heading is guessed.

## 15. Corrections, open items, gaps

### Corrections (carried from the Windows spec)

- **K-U79-1 — design lead line still wrong (O380.1).** "Shell over
  the U-25 map data + the U-14 radar surface" — the map data is
  core-net `MapBlocks` + `MapTiles`, the radar feed is `_nearby` /
  CoarseLocations. Landing owns the one-line fix; this doc is the
  record.
- **K-U79-2 — u78-shell-spec.md :489 stale (C-U79-S5).** "U-79
  (still ABSENT, unsurveyed)" — U-79 IS surveyed (session 353,
  Nov 30). The line should read "still ABSENT, surveyed,
  unclaimed". The u78 spec is NOT edited here (frozen record);
  the U-78 landing applies the one-line refresh.
- **K-U79-3 — the map spec's "Never offers TELEPORT" is a
  claim-gated rule, not a permanent ban (F-U79-S8).** The U-75 M2
  rule stands until the U-79 claim lands the direct-handle verb.
- **K-U79-4 — survey path citations are pre-move (C-U79-S4).**
  `Messages.kt` is now `net/Messages.kt`; line numbers :1667 /
  :1713 / :411 hold exactly at the new path (re-verified this
  cycle at base-seed HEAD 9ab9dd4).
- **K-U79-5 — companion helper name (C-U79-S3).** The helper is
  `avatarRootPosition` (`ViewerSession.kt:2654`), not
  "rootPosition" — substance holds.
- **K-U79-6 — the "two waypoint surfaces" point is NOT a
  conflict (F-U79-S8).** The U-75 WAYPOINT row IS the own-waypoint
  row; U-79 adds set paths + minimap + teleport-to-waypoint
  around the same slot. Linux consequence: there is NO
  `lp_minimap_waypoint_get` — the read path is `lp_ping_json`
  once U-75 lands on Linux.

### Linux decisions (this cycle)

- **D-U79-L1 — waypoint file path.** Proposed per-account file
  `~/.config/linkpoint/waypoints/<normalized-account>/waypoint.txt`,
  format `# linkpoint-waypoint v1` (§6.6). The claim decides
  persistence at all (O353.5); until it does, session-local.
- **D-U79-L2 — tile cache.** Disk cache under
  `~/.cache/linkpoint/map-tiles/` (XDG cache, not config) —
  tiles are fetched data, not settings.
- **D-U79-L3 — keyboard paths.** Every click path on the strip has
  a keyboard path (Tab + arrows + Enter, Esc to clear focus /
  clear the waypoint) — no mouse-only action.
- **D-U79-L4 — cue colours follow the U-74 table, not the SL
  legend.** Friend #009E73 filled circle, stranger #D55E00 hollow
  diamond (Okabe-Ito, remapped by colourblind preset); party
  double ring + LEADER word; ping pin glyph + type word.
- **D-U79-L5 — M3 overlay specified-not-built.** The 256×256 px
  corner overlay over the 3D view is recorded (§2) and not built
  — there is no 3D view in the Linux shell yet.
- **D-U79-L6 — no second waypoint getter.** The `lp_ping_json`
  read path is recorded as the U-75 dependency (§3, §12); the
  shell's session-local slot is the M2 fallback until U-75
  lands.

### Open items (carried)

- **O-U79-1 — O353.1–O353.8 (survey open pins, unchanged):** map-image
  fetch path + OpenSim/non-SL background (O353.1); SL zoom spans
  Close/Medium/Far unpinned (O353.2); altitude-arrow threshold 10 m
  proposed (O353.3); arrival radius 4 m proposed (O353.4); waypoint
  persistence across sessions — per-account file vs session-only,
  undecided (O353.5); multi-region minimap follow-up (O353.6);
  off-region party dots — region lookup path + SEE_ON_MAP gating
  (O353.7); muted-avatar dots hide vs dim (O353.8).
- **O-U79-2 — O380.1/O380.2 (landing owns):** design lead-line
  one-line fix + passage pin refresh (`applyCoarse` :3109,
  `_nearby` :113–114, `teleport` :5058, `net/Messages.kt` path).
- **O-U79-3 — direct-handle teleport verb name (O-U79-S4):** claim
  pins it; this contract records `lp_minimap_waypoint_teleport`
  as the provisional proposal, never the final name.
- **O-U79-4 — tile host (map spec §6.2):** map.secondlife.com vs
  the Akamai CDN host — one decision for the map and the minimap
  together, at implementation time.
- **O-U79-5 — waypoint persistence (O353.5):** this doc proposes
  the per-account file (§6.6); claim decides.
- **O-U79-6 — muted-avatar dots (O353.8):** this doc proposes a
  hide/dim setting, default dim (§11); claim decides.

### Gaps (this doc)

- **G-U79-1 — SL zoom spans unpinned (O353.2).** The shell's
  64/128/256 m steps are a stand-in, labelled as such (§4.2).
- **G-U79-2 — altitude threshold 10 m proposed (O353.3).**
- **G-U79-3 — arrival radius 4 m proposed (O353.4).**
- **G-U79-4 — waypoint persistence undecided (O353.5).**
- **G-U79-5 — multi-region minimap follow-up (O353.6).**
- **G-U79-6 — off-region party dots (O353.7).**
- **G-U79-7 — muted-avatar dots (O353.8).**
- **G-U79-8 — map-image fetch path (O353.1); mapImageId route out
  of M2 (map spec §6.4).**
- **G-U79-9 — direct-handle teleport verb name (O-U79-S4).**
- **G-U79-10 — no WORK-QUEUE home for U-79 (0 mentions).** The
  wiring chunk has no queue home yet; the base claim pre-stage
  (D-U79-S2) is the next chunk and claims one then. No claim
  made by this cycle.
- **G-U79-11 — minimap object blocks (cyan/fuchsia/grey SL
  legend): no feed; out of v1.**
- **G-U79-12 — heading/compass convention unverified (map spec
  §7).** ROTATE + self arrow/wedge M3-gated (§4.3/§4.4).
- **G-U79-13 — spectator/minimap centring is the spec's own call
  (D-U79-9); the U-72 spec is silent on it.**
- **G-U79-14 — U-67 still IN PROGRESS.** Blocked-member dot
  gating waits on the U-67 mute surface (U-78 §11); until it
  lands, a blocked member's dot renders normally.
- **G-U79-L1 — Linux has no `lp_region_json`, no
  `lp_map_snapshot_json`, no `lp_ping_json`, no party surface.**
  The minimap's feeds beyond `_nearby` are dependencies owned by
  the map (MAP · 1030), U-75, and U-78 surfaces — recorded in §3,
  not minted here.
- **G-U79-L2 — no Qt 6 on this VM, no MAP tab in the Linux shell
  yet.** The M2 strip and the M3 overlay are specified-not-built.

## 16. Live legs (not claimed — wait on the .so + a live session)

- **L1 — minimap live.** Login to the local OpenSim; the strip
  shows the self dot centred, the region tile (vector fallback
  on OpenSim — water colour + border + name label, status line
  `vector grid — no map tiles on this grid`); a second avatar
  in-region appears as a hollow diamond with the U-74 cue.
- **L2 — waypoint set paths.** Map-tap set at (200,200) → flag +
  bearing line + `101.82 m · 45°`; full-map tap on another
  region selects the region, sets nothing; chat-link set →
  cross-region row `WAYPOINT · Region · <N> m · <bearing>°`,
  region bearing line, no dot.
- **L3 — arrival.** Walk to (198,197) → 3.61 m < 4 m → waypoint
  clears, row returns to the empty state, flag leaves the
  minimap. At (195,200) (5 m) it stays.
- **L4 — edge clamp + party gating.** Span 64 m; a friend 100 m
  east renders as a triangle on the edge circle with label
  `100 m`; party member with rightsHas 3 → double-ring dot,
  rightsHas 1/2/0 → no dot, Elsewhere row state.
- **L5 — ping pins.** A ping arrives → pin glyph + type word at
  the ping's position for 8 s, then dies with the ping; PROMOTE
  TO WAYPOINT turns the pin into the own waypoint.
- **L6 — text mode.** MARKERS section lists the waypoint +
  markers with distance + bearing as numbers; narrator announces
  the nearest marker + the waypoint distance on change; the
  section shows `Not connected` while disconnected.
- **L7 — persistence (if the claim decides for it).** Set a
  waypoint, relog → the waypoint survives from
  `~/.config/linkpoint/waypoints/<account>/waypoint.txt`;
  corrupt the file → no waypoint, no crash, empty row.

## 17. Verification (this sandbox)

- Header section + stub extension + harness + CMake target +
  this doc, all in this cycle's commit (see docs/VERIFICATION.md
  cycle-44 record).
- Base pins re-verified live this cycle at local base-seed HEAD
  `9ab9dd4` (read-only): `net/Messages.kt:1667` / `:1713` /
  `:411`, `tools/MapTiles.kt:8` / `:20` / `:22`,
  `ViewerSession.kt:113-114` / `:2654` / `:3109` / `:5058` /
  `:5075` / `:5132`, `model/Models.kt:60` / `:69` / `:75` /
  `:80`; zero waypoint/marker/ping/beacon types in
  `commonMain` (re-grepped this cycle).
- No U-79 queue item exists (WORK-QUEUE.md 0 mentions — Session
  221 F-U79-S3, unchanged); no claim made; base-seed untouched
  (U-67 in flight there; Session 2 flag blocks base-seed ops).
- Harness: pure helpers computed for real by the stub (T1/T3/T4/
  T6/T7 goldens); the four session verbs fail honestly
  (LP_NOT_LINKED; capabilities getter echoes the all-false JSON).
  No live leg claimed (no `.so`, no Qt 6).
