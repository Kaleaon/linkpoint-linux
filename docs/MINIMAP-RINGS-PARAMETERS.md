# MINIMAP-RINGS-PARAMETERS.md — minimap range rings + camera wedge (be19cf5b slice 4)

Mirror cycle 141 (Dec 4, 2026). Source: linkpoint-pc remote main
be19cf5b ("Modernization pass 2: ... minimap range rings + camera
wedge, ...", local twin c257520, tree ac5a4e02) — Minimap.kt +83
lines + SelfTest.kt `runPass2Checks` V-P2 minimap vectors, mirrored
to Linux parameters. ONLY slice 4 of that 13-file bundle: O7-a
slice 1 (cycle 138), chat modernisation (cycle 139), inventory
favourites (cycle 140), adaptive quality (slice 5), font scaling
(slice 6) and the O4 panels (slice 7) are NOT in this document.

Cycle 146 amendment (Dec 4, 2026): shout ring 96.0 → 100.0 m
(K-MM-R1 RESOLVED — Firestorm `LFSimFeatureHandler::shoutRange()`
defaults to 100; see §6).

## §1 — What slice 4 is

Firestorm minimap parity (per the PC comment): the SL voice/chat
ranges — whisper 10 m, say 20 m, shout 100 m — drawn as concentric
rings around the self marker so range reads at a glance, plus a
camera FOV wedge showing where the 3D camera looks, from the orbit
camera's real yaw. The rings use the same scale as the U-79
projection (`lp_minimap_project`): scale = canvas_px / span_m. A
ring larger than the span is NOT drawn, never clipped into a lie —
the draw test is `radius <= canvas_px / 2`.

The wedge is centre + two edge points at +/-30 deg around the
camera bearing, radius 0.55 x centre, filled yellow at alpha 70.
The rings are white at alpha 110 with the label drawn at
(centre + 3, centre - r + 11). The RINGS toggle defaults ON.

## §2 — The model (pinned values)

| Item | Value | Source |
|---|---|---|
| Whisper ring | 10.0 m | PC `MINIMAP_RANGE_RINGS` |
| Chat ring | 20.0 m | PC `MINIMAP_RANGE_RINGS` |
| Shout ring | 100.0 m | Firestorm `LFSimFeatureHandler::shoutRange()`, default 100 (llnetmap.cpp:893, lfsimfeaturehandler.cpp:39) — K-MM-R1 resolved cycle 146 |
| Ring radius | `range_m * (canvas_px / span_m)` | PC `minimapRingRadiusPx` |
| Visible test | `radius <= canvas_px / 2` | PC `visibleRangeRings` |
| Camera bearing | `-yaw`, normalised to [0, 360) | PC `cameraBearingDegrees` |
| Bearing point | `(centre + r*sin(b), centre - r*cos(b))` | PC `minimapBearingPoint` |
| Wedge half-angle | 30.0 deg (default, pinned) | PC `cameraWedgePoints` |
| Wedge radius | `0.55 * centre` | PC draw call (`centre * 0.55`) |
| Ring colour | white, alpha 110 | PC draw call |
| Wedge colour | yellow, alpha 70 | PC draw call |
| RINGS toggle | default ON | PC `showRangeRings = true` |

Zoom spans are the pinned U-79 values (CLOSE 64 / MEDIUM 128 /
FAR 256 m). At CLOSE and MEDIUM only Whisper + Chat fit inside the
edge circle; at FAR all three fit. The shout ring's radius at
MEDIUM (234.375 px on a 300 px canvas) is outside the edge circle
(150 px) — it appears only at FAR (117.1875 px).

Camera bearing: forward2d is (-sin yaw, cos yaw), whose bearing
(atan2(dx, dy), clockwise from north) is exactly -yaw. Yaw 0 =
north (0 deg); yaw -PI/2 = east (90 deg); yaw +PI/2 = west
(270 deg); yaw PI = south (180 deg).

## §3 — Qt 6 consumption (Linux parameters)

- The minimap canvas is the U-79 M2 strip in the MAP tab
  (300x300 px, `MINIMAP_SIZE_PX` on PC; the Linux canvas size is
  the U-79 value — the rings scale with whatever canvas the shell
  uses, since the radius formula takes canvas_px as an input).
- The RINGS toggle is a `QToolButton` (checkable, checked by
  default) in the zoom row beside the ROTATE toggle, labelled
  `RINGS`, tooltip `Whisper / Chat / Shout range rings`. Toggling
  repaints the canvas; it changes no session state and writes no
  config key (the toggle is per-session UI state — no XDG key is
  minted for it; if Joe asks for persistence, that is a new
  decision, not a silent default).
- The wedge is drawn only when the camera-yaw provider returns a
  value. On Linux there is no 3D view yet, so the provider is
  NULL and no wedge is drawn — never invented. When the Filament
  3D view lands, the provider wires to the orbit camera's yaw
  (the same source PC wires to `View3DPanel.camera.yaw`).
- The wedge is the CAMERA's direction, not the avatar's: it never
  uses `bodyYawRadians` (U-79 §7, compass convention unverified)
  and never rotates the map. ROTATE stays M3-gated.
- Keyboard-first: the RINGS toggle is reachable by Tab and
  toggled by Space/Enter, like every other minimap control.
  Resizable desktop window; XDG config `~/.config/linkpoint/`
  (no new key this cycle); password never stored; per-install
  device id hashed by base — unchanged from the standing Linux
  parameters.

## §4 — Test vectors (V-MM-R1–R7, tools/minimap_rings_harness.cpp)

Mirroring the PC SelfTest V-P2 minimap vectors, plus the cases PC
skips:

- V-MM-R1 — the pinned ring table: Whisper 10 m, Chat 20 m,
  Shout 100 m; exactly 3 entries; index 3 / -1 out of range;
  NULL out invalid.
- V-MM-R2 — radius golden: 20 m at span 128 m on 300 px =
  46.875 px (PC vector); 10 m at 64 m = 46.875 px; 100 m at
  256 m = 117.1875 px; 20 m at 64 m = 93.75 px; 0 m = 0 px;
  span 0 / canvas 0 / negative / NaN range all invalid.
- V-MM-R3 — visible rings: CLOSE (64 m) shows Whisper + Chat;
  MEDIUM (128 m) shows Whisper + Chat (PC skips this case);
  FAR (256 m) shows all three; the pinned zoom spans drive the
  same counts; max_out 1 returns the full count 2 and fills 1;
  NULL out still returns the count; span/canvas 0 invalid; at
  span 200 m the shout radius is exactly 150 px == canvas/2
  and IS drawn (the test is `<=`, not `<`).
- V-MM-R4 — bearing: yaw 0 = 0 deg (north); yaw -PI/2 = 90 deg
  (east, PC vector); yaw +PI/2 = 270 deg; yaw +/-PI = 180 deg;
  yaw 2PI wraps to north — 0 or 360 within float residue (see
  §6); yaw -PI/4 = 45 deg; NaN yaw invalid.
- V-MM-R5 — bearing point: (150, 90 deg, 80 px) = (230, 150)
  (PC geometry); 0 deg = north (150, 70); 180 deg = south
  (150, 230); 270 deg = west (70, 150); 45 deg is north-east;
  radius 0 is the centre; negative radius / NULL out / NaN
  bearing invalid.
- V-MM-R6 — wedge: (150, 90 deg, 80 px) has 3 points, centre
  first, east edge right of centre (PC vector); edges sit at
  bearing +/-30 deg; half-angle 30 deg and radius fraction
  0.55 are the pinned defaults; at the PC draw radius
  (centre * 0.55) a north wedge points north; half-angle 0 /
  91 / negative radius / NULL out invalid.
- V-MM-R7 — end-to-end draw pipeline: MEDIUM canvas shows 2
  rings, an east bearing from yaw -PI/2, and a drawn wedge;
  ring radii grow with range; the shout ring at MEDIUM is
  outside the edge circle.

## §5 — C ABI surface (include/linkpoint_base.h)

Six pure helpers, +0 counted names (no session verb, no
capabilities key — nothing for the C-ABI claim to freeze):

- `lp_minimap_range_ring(index, out)` — the i-th pinned ring.
- `lp_minimap_ring_radius_px(range_m, span_m, canvas_px)` —
  double radius, -1.0 on invalid input.
- `lp_minimap_visible_rings(span_m, canvas_px, out, max_out)` —
  visible count (fills up to max_out, in ring order), -1 invalid.
- `lp_minimap_camera_bearing_degrees(yaw_rad)` — double bearing
  in [0, 360), -1.0 on NaN/infinite yaw.
- `lp_minimap_bearing_point(centre, bearing_deg, radius_px, px, py)`.
- `lp_minimap_camera_wedge(centre, bearing_deg, radius_px,
  half_angle_deg, xs, ys)` — xs/ys arrays of 3: centre, then
  the bearing-half_angle edge, then the bearing+half_angle edge.

The U-79 +4 PROPOSED-ONLY verbs stand unchanged. The wedge and
rings add no new event kind: refresh rides `LP_EVENT_NEARBY`
(kind 3) + `LP_EVENT_REGION` (kind 7) + the 1 s poll, as U-79
already specifies.

## §6 — Traps, flags and gaps

- K-MM-R1 (RESOLVED mirror cycle 146, Dec 4, 2026): the shout
  ring is 100.0 m, not the 96.0 m landed as-shipped on PC.
  Firestorm `indra/newview/llnetmap.cpp:893` (master, blob
  7aebc317d727bf0fc713501370d3294b2dc2063d) draws the shout ring
  at `LFSimFeatureHandler::shoutRange()`; that handler defaults
  to 100 (`lfsimfeaturehandler.cpp:39`, `mShoutRange(100)`, blob
  79c93ef5db1bd2c7a6dd9a1aec96e7b7625fea09), overridable per-sim
  only via the `"shout-range"` OpenSimExtras feature (:105,
  default 100), reset to 100 on region change (:263) — and the
  commented-out upstream lines just above (:890) drew
  `drawRing(100.0, ...)`. No 96 appears anywhere in
  Firestorm's chat-range path (the only "96" in llnetmap.cpp
  is inside 4096, `MAP_SCALE_MAX`). The official viewer's
  current develop llnetmap.cpp has no chat-ring drawing at
  all (blob c9dd6c97704e789fc5526c6368781f5b6fc576ff), so
  Firestorm is the governing minimap source. The ring table,
  the harness goldens and this doc changed together this
  cycle; the other four platforms fix together per the
  coordinator's rule.
- K-MM-R2 (float residue): a yaw of exactly +/-2PI as a float
  is not exactly 2PI, so the bearing lands at 359.99999... deg
  rather than 0. That is north within tolerance — the shell
  must treat a bearing within ~0.01 deg of 360 as north, and
  the harness accepts 0 or 360 for the wrap vector. PC's Double
  math has the same residue; PC simply never tests 2PI.
- D-U79-5 UPDATE: U-79 said "the self marker is a plain dot in
  M2 — no arrow, no FOV wedge". Slice 4 supersedes that for the
  CAMERA wedge only: the wedge comes from the orbit camera's
  yaw (a real 3D-view source), never from a guessed heading.
  ROTATE stays M3-gated; the self marker stays a plain dot;
  the wedge is the camera's direction, not the avatar's.
- G-MM-R1: the Qt 6 minimap canvas widgets (RINGS toggle,
  ring/wedge painting) are specified in §3, not built — no Qt 6
  on this VM.
- G-MM-R2: the camera-yaw provider is NULL on Linux until the
  Filament 3D view exists; the wedge cannot be exercised live
  until then.
- G-MM-R3: ring label position (centre + 3, centre - r + 11)
  and the alpha values (rings 110, wedge 70) are PC draw-call
  values carried as consumption notes, not C-ABI constants —
  the shell owns them.
- NOT declared: no RINGS-toggle symbol (shell-side UI state),
  no camera-yaw-provider symbol (the wedge takes yaw as an
  input), no heading/rotate symbol (M3-gated), no Filament /
  renderer symbol, no minimap object blocks, no beacon.

## §7 — Live legs (wait on the .so + a live session)

- L-MM-R1: rings drawn on the live minimap at CLOSE/MEDIUM/FAR
  against the local OpenSim — Whisper + Chat at CLOSE/MEDIUM,
  all three at FAR; shout ring absent at MEDIUM (not clipped).
- L-MM-R2: wedge follows the live orbit camera yaw (north at
  yaw 0, east at yaw -PI/2) once the Filament 3D view exists;
  no wedge with no 3D view.
- L-MM-R3: RINGS toggle hides/shows the rings without touching
  markers, waypoint or wedge.
- L-MM-R4: shout-ring value resolved (K-MM-R1) — 100 m
  confirmed from Firestorm source this cycle (cycle 146);
  the ring table, the harness goldens and this doc changed
  together; the live leg (rings drawn at CLOSE/MEDIUM/FAR
  with the shout ring at 100 m) still waits on the .so +
  a live session.
