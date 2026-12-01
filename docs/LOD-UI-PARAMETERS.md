# LOD UI parameters — Linux (Qt 6)

Mirror cycle 14, Nov 30, 2026. The shell UI layer on top of the
cycle-13 LOD policy pieces (`lp_mesh_lod_select_detail` /
`_name` / `_select_name` / `_radius`, `LpMeshFetcher`,
`mesh_lod_harness`): the Settings LOD section (SETTINGS ·
4030) + the 3D-view LOD debug overlay (design §6, Windows
session-167 spec `lod-ui-spec.md` — read in full before
changing anything here, especially its §6 C-ABI surface
and §11 test vectors T1–T11).

Status: SPECIFIED + CONTRACT LANDED. The Qt 6 widgets are
not built here (no Qt 6 on this VM) and the base exports no
C ABI yet (no `.so`) — this doc is the consumption spec
for the widgets, and `include/linkpoint_base.h` (§ LOD UI)
is the target contract the base-side export must satisfy.
Nothing here is a live link; nothing here claims a mesh
switches LOD on approach.

## 1. What this is

Two M3 UI surfaces, one spec:

1. **Settings → LOD section** (SETTINGS · 4030, new section,
   after the existing categories): the `RenderVolumeLODFactor`
   control (`lodFactor`), the avatar LOD factor control, and
   the draw-distance control — the three viewer LOD prefs
   design §6 names.
2. **3D-view LOD debug overlay**: an optional overlay on the
   3D view showing, for the selected object, its resolved
   LOD detail + the inputs that produced it (distance,
   radius, tan, lodFactor), plus a live histogram of drawn
   objects by detail level (0–3).

M2 state: the whole LOD section is visible and DISABLED
with the honest line "Needs the 3D renderer (M3)" (the
settings-spec §4.2 rule); the overlay toggle is HIDDEN in
M2, not disabled — there is no 3D view to toggle it on.
M3 state: the controls go live one by one as their surface
lands; no control goes live on a stub.

Neither surface invents a value. Every number shown is
either a persisted pref, a resolver input the renderer
already holds, or a resolver output the draw signature
already carries.

## 2. The resolver contract as the UI sees it

(From `lod-ui-spec.md` §5 — the tester-facing contract.
The resolver itself is cycle 13's; this section states
only what the UI may assume.)

1. `tan = (lodFactor * radius) / distance`,
   `radius = 0.5·|scale|`, `lodFactor` default 1.0.
2. `tan` is rounded to 0.01 (half away from zero, the
   viewer's `ll_round`) BEFORE the threshold test. A tan
   of 0.035 resolves as 0.04 → detail 1, not detail 0.
3. Thresholds: ≤ 0.03 → 0; ≤ 0.06 → 1; ≤ 0.24 → 2; else 3.
   Boundaries are inclusive on the lower detail.
4. No hysteresis: approach and retreat use the same
   thresholds. Boundary flicker is viewer-faithful — the
   overlay must not smooth it away (K-LOD-6).
5. Degenerate inputs: distance ≤ 0 / NaN → detail 3;
   radius ≤ 0 → detail 0. The overlay shows the
   degenerate input as-is (`0.0`) with the resolved
   detail — it does not "fix" the input for display.
6. NOT modelled (§2.2 of the spec): `sDistanceFactor` /
   `rampDist` / `F_PI/3` distance shaping, the FOV factor,
   HUD detail 3, rigged volumes' avatar distance +
   dynamic-box radius. The overlay never shows an
   FOV-adjusted tan, a HUD-detail-3 badge, or a
   rigged-distance note.

### Rounding (T7) — pinned half-up (cycle 15)

The spec's vectors are computed half-up (viewer's
`ll_round`, `floor(x + 0.5)`); the cycle-15 stub resolver
implements half-up (the cycle-13/14 `rintf` half-to-even
form was the Kotlin `round()` shape, not the viewer's).
The two rules DIVERGE on exact ties — tan 0.065 → half-up
0.07 (detail 2) vs half-even 0.06 (detail 1); tan 0.245 →
half-up 0.25 (detail 3) vs half-even 0.24 (detail 2) —
and AGREE on 0.025 (detail 0) and 0.035 (detail 1).
`tools/lod_ui_harness.cpp` proves the pinned rule on
exact decimal ties (integer-thousandths arithmetic) AND
against the resolver on the two float-exact tie vectors
(detail(200, 13) == 2, detail(200, 49) == 3; probed to
land exactly on .5). The tie rule is settled — do not
re-open it without a viewer pin.

## 3. Control map (translated from the Windows spec)

Qt 6 widget equivalents of the spec's WinUI 3 controls.
Linux parameters throughout: resizable desktop window,
keyboard-first (Tab / Enter / Esc), XDG config
`~/.config/linkpoint/`, password never stored.

### 3.1 `lodFactor` — RenderVolumeLODFactor (M3, live first)

- Control: `QSlider` 0.01–4.0 with a numeric readout to
  two decimals + a `QDoubleSpinBox` for exact entry,
  default **1.0**. The 4.0 cap is labelled as a Linkpoint
  choice, not viewer parity — `MAX_LOD_FACTOR` is
  unpinned (O-LOD-UI-1) and the slider's max is a
  claim-time decision.
- Semantics: exactly the viewer's `sLODFactor` — the
  multiplier on `(lod_factor * radius) / distance`.
  Raising it holds higher LODs farther away; lowering it
  drops LODs sooner. It is NOT a quality preset and NOT
  draw distance.
- Persistence: XDG config key `renderVolumeLodFactor`,
  float, default 1.0. Takes effect immediately: the
  shell calls `lp_set_lod_factor` and the renderer
  re-resolves on the next frame — no relog, no rebuild.
- Validation at the C-ABI boundary: factor < 0.01 (or
  NaN) → `LP_INVALID_ARGUMENT`; factor > 4.0 is clamped
  to 4.0, NOT rejected.
- Reset: a RESET button restores 1.0 (the viewer's
  `settings.xml` default).

### 3.2 Avatar LOD factor (M3, DISABLED until avatar LOD exists)

- Control: `QSlider` 0.01–4.0, default **0.5** (the
  viewer's `RenderAvatarLODFactor`).
- M3 state: DISABLED with the honest line "Avatar LOD is
  not modelled yet — no avatar LOD resolver exists
  (design §6)". The control must NOT be wired to the mesh
  `lodFactor`: avatar LOD and mesh LOD are separate viewer
  prefs with separate defaults (0.5 vs 1.0), and
  conflating them would silently change avatar rendering.
  It goes live only with the avatar-LOD resolver chunk
  (a U-69 follow-up, not this spec). `avatarLodFactor` is
  NOT persisted until the control goes live — persisting
  a value for a control that cannot take effect would be
  a stale pref waiting to surprise a user later.
- C-ABI honesty: `lp_lod_capabilities_json` reports
  `avatar_lod_factor_settable: false` until the resolver
  exists, and NO `lp_set_avatar_lod_factor` symbol is
  declared — proposing the call before the resolver
  exists would be a stub that reports success.

### 3.3 Draw distance (M3, live with the renderer)

- Control: `QSlider` in metres, default **192** (the
  trunk's `MAX_DISTANCE`), range 16–512 with the range
  labelled as a Linkpoint choice until the viewer's
  draw-distance pref is pinned (G-LOD-9).
- Semantics: the trunk's distance cull — objects beyond
  this distance are not drawn. It is NOT `lodFactor`:
  draw distance REMOVES objects, `lodFactor` DEGRADES
  them (K-LOD-2). The two sliders sit adjacent with that
  distinction in their help lines, so a user cannot
  mistake one for the other.
- Takes effect immediately on the next frame; persisted
  under the XDG key `drawDistance`, int metres,
  default 192. Validation at the C-ABI boundary:
  16 ≤ metres ≤ 512, else `LP_INVALID_ARGUMENT`.
- Help line: "Distance cull only — frustum culling is a
  later chunk (design §6)". The viewer ALSO culls by
  frustum (AABB test); the trunk does not yet (G-LOD-6).
  Never label this control as frustum culling.

### 3.4 What the LOD section does NOT contain

- No "Quality Preset" (Low/Medium/High/Ultra) — the
  viewer has no single preset that sets `lodFactor`.
- No texture-discards control — texture LOD is the
  eviction chunk's domain (design §6), not mesh LOD.
- No per-object LOD override — the viewer resolves LOD
  per object from distance; there is no per-object LOD
  pref to expose.

## 4. 3D-view LOD debug overlay (Qt 6)

A resizable child window docked over the 3D view
(QDockWidget / floating QWidget — a desktop window, not
a phone sheet). M3 only.

### 4.1 Entry point + toggle

- Toggle: a `QCheckBox` "Show LOD debug" in the 3D
  view's GFX strip + the same toggle in the Settings LOD
  section (§3) — one value, two controls, one store
  (`showLodDebug`, bool, default off, XDG config).
- Default OFF. It is a debug overlay, not a default HUD
  element: the 3D view must never ship with it on for a
  first-time user.
- Telemetry-verbosity interplay: the settings `telemetry
  verbosity` pref (Simple/Advanced) governs HUD overlay
  *labels*; the LOD overlay is a separate toggle.
  Advanced verbosity does NOT turn the LOD overlay on;
  Simple verbosity does NOT turn it off. The two are
  independent, and the overlay's help line says so.
- Keyboard-first: the toggle is reachable by Tab, the
  overlay closes with Esc (focus returns to the 3D view).

### 4.2 Per-selected-object readout

When an object is selected in the 3D view (selection
itself is an M3 surface — until selection exists, this
panel shows "No selection" and nothing else), the
overlay shows one card, read from `lp_lod_json`'s
`selected` object (null when nothing is selected):

| Row | Value | Source |
|---|---|---|
| LOD | `high_lod` (3) / `medium_lod` (2) / `low_lod` (1) / `lowest_lod` (0) | Draw signature's selected LOD — the resolver output, not a recomputation |
| Distance | metres, 1 decimal | Camera distance the renderer used for the resolve |
| Radius | metres, 2 decimals | `0.5·|scale|` as the renderer computed it |
| tan | 4 decimals | `(lod_factor * radius) / distance`, as resolved |
| lodFactor | 2 decimals | The live `lodFactor` value (§3.1) |

- The card shows the resolver's INPUTS and OUTPUT
  together, so a user (and a tester) can see *why* an
  object is at its LOD. It never recomputes the detail
  in the shell (K-LOD-3): the shell displays the
  renderer's resolved detail and the inputs the renderer
  reports. If the renderer cannot report an input, that
  row shows "—", never a shell-side recomputation.
- The LOD name shown is the canonical `lodName`
  (`MeshLod.kt:39` `LOD_NAMES`, pinned by Windows session
  168): `lowest_lod / low_lod / medium_lod / high_lod`
  (cycle 15 re-pins the display table to these keys;
  K-LOD-4 resolved — the `_lod` forms win). The C-ABI
  snapshot still omits `lod_name` — the shell maps detail
  -> display name from its own table — and the
  `LP_MESH_LOD_NAME_*` keys are the same LlMesh header
  keys the canonical names come from.

### 4.3 Detail histogram (live counts)

- A four-row strip: `lowest_lod N · low_lod N · medium_lod N ·
  high_lod N`, where N is the count of drawn objects
  currently at that detail. Title: "MESH LOD".
- Update: polled at 1 Hz from the renderer's per-frame
  LOD histogram — never per-frame UI churn (use a
  `QTimer` at 1 s, reading `lp_lod_json`). The poll
  cost is UNMEASURED (G-LOD-11 — 1 Hz assumed; the
  claim session measures it and may move the poll to
  2 s).
- The histogram counts DRAWN objects only. Culled
  objects (beyond draw distance) are not counted and
  are not shown as a fifth row — mixing culled counts
  into the LOD histogram would misread as LOD 0.
- Zero objects at a detail shows `0`, never "—".
  Before the first frame after the overlay is enabled,
  the strip shows "—" (no frame yet), not zeros — zeros
  would claim a measurement that has not happened.

### 4.4 What the overlay does NOT do

- No click-to-force-LOD: the overlay is read-only.
  Forcing an object's LOD would fight the resolver (no
  hysteresis means the resolver would snap it back on
  the next frame anyway) and there is no viewer surface
  for it.
- No per-object tan editing, no threshold editing: the
  thresholds `{0.03, 0.06, 0.24, 3.0}` are viewer parity,
  pinned from cf58687. They are not user prefs.
- No texture-LOD display: texture discard levels are
  the eviction chunk's state, not mesh LOD.

## 5. State machine

```
M2: section DISABLED ("Needs the 3D renderer (M3)"),
    overlay toggle HIDDEN
        |
        v M3 lands
M3: section ENABLED, avatar slider DISABLED
    ("Avatar LOD is not modelled yet"), overlay toggle
    VISIBLE, default OFF
        |
        | toggle ON (GFX strip or Settings)
        v
OVERLAY LIVE: 1 Hz poll of lp_lod_json; card shows
"—" until the first frame; histogram shows "—"
until the first frame, then counts
        |
        | toggle OFF / Esc
        v
OVERLAY OFF (poll stops; histogram + selected are
session state, never persisted; on logout they are
gone, on the next login the overlay starts at "—"
until the first frame)
```

## 6. Storage (XDG)

Shell settings store under `~/.config/linkpoint/`:
`renderVolumeLodFactor` (float, default 1.0),
`drawDistance` (int metres, default 192),
`showLodDebug` (bool, default off). `avatarLodFactor`
is NOT persisted until the control goes live (§3.2).
Pref scope per-machine vs per-account is UNDECIDED
(O-LOD-UI-4 — do not decide it here; the
camera-presets per-account precedent does not bind
it, since the LOD factor is a rendering pref, not an
identity pref).

## 7. C-ABI surface (contract)

Declared in `include/linkpoint_base.h` (§ LOD UI).
Adapted to this header's session-global convention
(no session handle, like `lp_camera_floater_pose_json`
— the spec's `lp_lod_json(session, ...)` shape takes
no handle here):

- `lp_lod_json(char* out, size_t out_len)` — snapshot
  getter. Payload: `lod_factor`, `draw_distance`,
  `show_lod_debug`, `histogram {lowest_lod, low_lod,
  medium_lod, high_lod}`, `selected` null | `{detail,
  lod_name, distance, radius, tan}`. `lod_name` is OMITTED
  from the snapshot (the shell maps detail -> name from its
  own pinned table; the base export of `lod_name` is a
  follow-up).
- `lp_lod_capabilities_json(char* out, size_t out_len)`
  — flat snake_case booleans:
  `lod_factor_settable`, `draw_distance_settable`,
  `avatar_lod_factor_settable: false`,
  `histogram_available`, `selected_lod_available`,
  `lod_names_pinned: false` (the SNAPSHOT does not carry
  `lod_name` yet; the shell-side display names ARE pinned
  since cycle 15 — the capability tracks the snapshot,
  not the display table).
- `lp_set_lod_factor(float)` → `LpStatus`:
  `LP_INVALID_ARGUMENT` below 0.01 (or NaN); clamps
  at 4.0 above (Linkpoint choice, O-LOD-UI-1);
  `LP_NOT_LINKED` until the export lands.
- `lp_set_draw_distance(float)` → `LpStatus`:
  `LP_INVALID_ARGUMENT` outside 16–512 (or NaN);
  `LP_NOT_LINKED` until the export lands.
- `LpStatus`: `LP_OK = 0`, `LP_NOT_LINKED = 1`,
  `LP_INVALID_ARGUMENT = 2` — first use of a status
  enum in this header; earlier sections keep plain
  int returns (0 = success).

Freeze delta (recorded, NOT decided — the freeze is
the C-ABI claim's job): +2 getters +2 actions; chain
131 → 152 → (154 E-1) → (158 LOD) in either order.

Deliberately NOT declared: `lp_set_avatar_lod_factor`
(no surface to set), `lp_set_lod_debug` (shell-side
state), any lodName string constant (UNPINNED
O-LOD-UI-2), no Quality Preset, no texture-discards
symbol, no per-object LOD override, no Filament /
renderer symbol, no new event kind (histogram is
polled, not pushed).

## 8. Test vectors T1–T11 (from `lod-ui-spec.md` §11)

Radius 1.0, lodFactor 1.0 unless stated. `tan =
lodFactor * radius / distance`, rounded to 0.01,
then thresholds {0.03, 0.06, 0.24}. (Spec vectors are
computed half-up; see §2 rounding.)

- **T1** — d=100, tan=0.01 → detail 0.
- **T2** — d=33.33, tan=0.030003 → 0.03 → 0;
  d=33.34, tan=0.029994 → 0.03 → 0. Both sides round
  INTO detail 0; the first distance that leaves
  detail 0 is d=28 (T5).
- **T3** — d=16.67, tan=0.059988 → 0.06 → 1;
  d=16.66, tan=0.060024 → 0.06 → 1.
- **T4** — d=4.17, tan=0.239808 → 0.24 → 2;
  d=4.16, tan=0.240385 → 0.24 → 2.
- **T5** — d=29, tan=0.034483 → 0.03 → 0; d=28,
  tan=0.035714 → 0.04 → 1. One metre of approach
  flips lowest → low purely through the 0.01 rounding.
- **T6** — d=1.0, tan=1.0 → detail 3.
- **T7** — tan 0.025 → 0.03 → 0; 0.035 → 0.04 → 1;
  0.065 → 0.07 → 2; 0.245 → 0.25 → 3; exactly 0.03
  → 0; exactly 0.06 → 1; exactly 0.24 → 2.
  (Half-up, pinned cycle 15; the resolver agrees on the
  float-exact tie vectors — see §2.)
- **T8** — radius 2, lodFactor 0.5, d=20:
  tan=(0.5*2)/20=0.05 → detail 1.
- **T9** — scale (2,2,2): |scale|=√12≈3.464,
  radius=0.5·3.464≈1.732; d=10: tan≈0.1732 → 2.
- **T10** — d=0 → 3; d<0 → 3; d=NaN → 3; radius ≤ 0
  → 0.
- **T11** — overlay display check (canned payload):
  histogram {lowest_lod: 12, low_lod: 40, medium_lod: 88,
  high_lod: 5}, selected {detail: 2, distance: 4.17,
  radius: 1.0, tan: 0.2398} renders "medium_lod (2)",
  "4.2 m", "1.00 m", "0.2398", "12 · 40 · 88 · 5".

## 9. Key corrections (design vs reality)

- **K-LOD-1** — the settings-spec §4.2 line is now the
  session-167 spec; the DISABLED-in-M2 state is
  unchanged.
- **K-LOD-2** — draw distance is not lodFactor.
  `lodFactor` degrades, draw distance removes. The UI
  separates them with distinct help lines.
- **K-LOD-3** — the overlay does not recompute. It
  displays the renderer's resolved detail + reported
  inputs and shows "—" for any input the renderer
  cannot report. No second resolver in the shell.
- **K-LOD-4** — "lowest" vs "lowest_lod" RESOLVED in cycle
  15: the canonical names are the `_lod` forms
  (`MeshLod.kt:39` `LOD_NAMES`, pinned by Windows session
  168). The display table and the histogram strip use
  `lowest_lod / low_lod / medium_lod / high_lod`.
- **K-LOD-5** — the bridge `MeshLodFetcher` is a shim,
  not the base. Build against the C-ABI contract, not
  the shim's shape; the shim's deletion must not move
  the shell.
- **K-LOD-6** — no hysteresis means no smoothing in
  the display. The overlay shows boundary flicker.

## 10. Gaps (carried from the spec)

- **G-LOD-1 / O-LOD-UI-1** — `MAX_LOD_FACTOR`
  unpinned; slider caps at 4.0 as a Linkpoint choice.
- **G-LOD-2 / O-LOD-UI-2** — LOD name strings: the
  DISPLAY names are pinned since cycle 15 (canonical
  `lodNames`, §4.2); the C-ABI snapshot still omits
  `lod_name` and `lod_names_pinned` stays false until the
  base exports it.
- **G-LOD-3 / O-LOD-UI-3** — bridge draw-signature
  LOD carriage unverified (whether the cycle-13 port
  carries the selected LOD per drawn object). If it
  does not, the per-object card is
  specified-not-shipped until it does, and the
  histogram is the only live overlay piece.
- **G-LOD-4** — no selection surface yet; until it
  exists the card is "No selection".
- **G-LOD-5** — avatar LOD has no resolver; §3.2 stays
  disabled until the avatar-LOD chunk (U-69
  follow-up).
- **G-LOD-6** — no frustum culling; distance-only
  cull, help line carries it honestly.
- **G-LOD-7** — rigged volumes unmodelled (avatar
  distance + dynamic-box radius); the overlay shows
  the trunk's `0.5·|scale|` radius.
- **G-LOD-8** — HUD volumes: HUD detail 3 is not
  modelled; a HUD object's card shows the trunk's
  resolved detail, not 3.
- **G-LOD-9** — draw-distance range 16–512 m is a
  Linkpoint choice; the viewer's range is unpinned.
- **G-LOD-10** — no WORK-QUEUE home for the LOD UI
  wiring chunk (U-69 covers streaming + priority +
  LOD together).
- **G-LOD-11 / O-LOD-UI-5** — histogram poll cost
  unmeasured; 1 Hz assumed, may move to 2 s.
- **G-LOD-12** — OpenSim LOD behaviour unverified
  (whether its served LOD blocks match the asset's
  four LODs).
- **G-LOD-13** — texture LOD is a different surface;
  the overlay is mesh LOD only ("MESH LOD").
- **G-LOD-14 / O-LOD-UI-4** — pref scope
  per-machine vs per-account undecided.

## 11. Verification

`tools/lod_ui_harness.cpp` compiles clean
(`g++ -std=c++17 -Wall -Wextra`, zero warnings) and
runs against the stub: all 54 stub checks pass (T1–T6,
T8–T10 resolver agreement, setter validation incl.
`LP_INVALID_ARGUMENT` below 0.01 / outside 16–512,
getters failing honestly as `base_not_linked`, T7
half-up tie vectors against the resolver, T11 display
formatting against the canned payload — "medium_lod (2)").
Rounding is pinned half-up since cycle 15; no
divergences remain flagged. See
`docs/VERIFICATION.md` (cycle-15 record).

Pending (honest, not faked): Qt 6 build (no Qt 6 on
VM); base `.so` link (no C ABI export yet); the live
LOD UI leg (setter clamp echo via `lp_lod_json`,
capabilities flags, live snapshot + histogram poll
vs the local OpenSim with a mesh object in view,
LOD visibly stepping on approach) waits on the `.so`
+ the Filament 3D view; the Qt 6 Settings LOD section
+ overlay widgets are specified here, not built.
