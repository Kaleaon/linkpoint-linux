# U-69 Asset Streaming, Priority — Linux Parameters

Mirror cycle 28, 2026-12-01. The STREAMING / PRIORITY half of
design §14 U-69 only. Sources (read in full this cycle): the
Windows session-180 shell spec (`u69-asset-streaming-spec.md`,
840 lines, §§0–14); the Apple session-342 survey
(`session342-u69-survey.md`, F342.1–F342.8); design
`NEW-VERSION-DESIGN.md` §14 U-69 (`:2346-2380`). The LOD half
is NOT this document — it is already specced and mirrored
(cycles 13/14: the resolver, `lp_lod_json` /
`lp_lod_capabilities_json` / `lp_set_lod_factor` /
`lp_set_draw_distance`, the LOD Settings section + debug
overlay in `docs/LOD-UI-PARAMETERS.md` and
`docs/MESH-LOD-PARAMETERS.md`). This document lands only the
streaming half and cross-references the LOD half where the
two touch (T7/T15).

## 0. Linux parameters (the shell this contract is for)

U-69 has no screen of its own on Linux either. Its shell
surface is five existing hosts, none of which it owns —
translated from the Windows spec's §1 table to Qt 6:

| Host | What U-69 adds | Milestone |
|---|---|---|
| Diagnostics · 5020 | STREAMING detail card (§1 below) — queue counts, bytes, budget state, polled 1 s | M2 (counts live; mostly 0/—) |
| Settings · 4030 NETWORK | No new rows; the Maximum Bandwidth row's honest line gains the streaming pointer (§5) | M2 (unchanged) |
| Cache · 5010 | No new rows; the existing rows' NOT CONNECTED lines gain the streaming pointer (§5) | M2 (unchanged) |
| Session window · 3D view | Streaming pill — "STREAMING n pending" over the viewport (§4) | M3 (no 3D view in M2) |
| Inventory / 3D view | On-demand entry points — drag-drop a texture from Inventory onto a prim, double-click a texture in the 3D view (§3) | M3 (contract-only in M2) |

Linux parameters, carried through every section below:
keyboard-first (Tab moves, Enter activates, Esc cancels/closes —
no control is mouse-only); the window is resizable (the
Diagnostics card, the pill, and the M3 drag targets all live in
resizable windows); config lives under `~/.config/linkpoint/`
(XDG, per-account files where the shell owns them); the
streaming surface writes NO per-account file in M2 (§6 —
the persistent-cache file is the follow-up claim's storage,
not this spec's). No Qt 6 on this VM — the Qt 6 widgets in
this document are SPECIFIED, not built; the non-Qt harness
(`tools/streaming_harness.cpp`) proves the contract, not a
widget. No Filament 3D view yet — the pill and the on-demand
entry points are M3, specified in §4/§3.

## 1. The Diagnostics STREAMING detail card (M2-live)

The one M2-live streaming surface. A detail card on
Diagnostics · 5020, below the UDP PROTOCOL PIPELINE card,
fed by `lp_streaming_json`, polled on the screen's 1 s
timer — **no new event** (the diagnostics D1 rule: no 1 Hz
event flood; the U-68 spec's 0-event choice is the same
precedent). Tag `[NET-03-STRM]` (the screen's LCARS label
pattern — kept; the number is spec-assigned, not a canonical
screen code). Title `ASSET STREAMING`. Rows, in order:

| Row | Value source | M2 state |
|---|---|---|
| Textures pending | `textures_pending` | LIVE (count; 0 in M2 — TextureFetcher unwired, K-U69-1) |
| Meshes pending | `meshes_pending` | LIVE (count; live in M2 — MeshFetcher is wired) |
| Materials pending | `materials_pending` | LIVE (count; live in M2) |
| Sculpts pending | `sculpts_pending` | LIVE (count; 0 in M2 — SculptFetcher unwired, K-U69-1) |
| Bytes downloaded this session | `bytes_downloaded_session` | LIVE (0 in M2 until a fetch runs) |
| Highest-priority waiting | `top_waiting` — asset id (short UUID) + kind + virtual size | LIVE when non-empty; "—" when the queue is empty |
| Frame budget | `budget_ms` + `budget_overruns_session` | NOT CONNECTED until the pump lands (§2.3); "—" + the honest line "Frame-budget pump arrives with the priority queue (U-69 base claim)" |
| On-demand in flight | `on_demand_in_flight` / cap | NOT CONNECTED until on-demand lands (§3); "—" |

### 1.1 Value rules (the honesty core — §3.2 of the spec)

- **"—" before the first real arrival, never a zero that
  means "measured zero".** A count of 0 after a successful
  poll is a real zero (empty queue); a count before the
  first poll is "—". The card never invents a queue.
- **Staleness rule (diagnostics §5, applied):** a snapshot
  older than 10 s shows "—" on every row with the
  card-level line "streaming data stale — last update Xs
  ago" (T17). The 1 s poll keeps this rare; a stalled
  base is visible, not papered over.
- **No invented bandwidth.** The card shows bytes
  downloaded this session (a counter the base can keep
  honestly from day one of the claim); it does NOT show
  a bandwidth rate, a "current speed", or an ETA — those
  need the bandwidth-adaptation follow-up (§2.4) and are
  OUT until it lands. A rate computed from two polls by
  the shell would be a shell invention, not a measurement.
- **The U-60 gate line.** When `no_asset_fetch` is on, the
  card's header line reads "Asset fetching off (text mode
  — U-60)" and the pending rows show "—" (not 0 — the
  queue is suppressed, not empty). The gate state comes
  from the same snapshot (`no_asset_fetch` key); the
  shell never infers it from the zeros.
- **Logged out:** the card shows the probe section only
  (diagnostics §4 rule — telemetry belongs to the
  connected grid). No streaming rows while logged out.

### 1.2 What the card does NOT do

- No per-asset list: the queue can hold hundreds of
  entries; the card shows counts + the single
  top-waiting asset, never a scrolling list (the LOD
  debug overlay's per-object readout is the per-object
  surface, `lod-ui-spec.md` §4.2).
- No "PRIORITISE" button: reprioritization is the
  camera's job, not the user's. The on-demand action
  (§3) is the only user-driven priority input, and it
  lives on the asset, not on this card.
- No cache numbers: persistent-cache state belongs on
  the Cache screen (§5 pointer); the card shows
  this-session bytes only.
- COPY TELEMETRY already covers this card: the
  diagnostics snapshot file includes the
  `lp_streaming_json` payload verbatim (redaction rules
  unchanged — asset UUIDs are not credentials).

## 2. The priority model, the pump, discard, cache/bandwidth

### 2.1 The priority model as the UI sees it (spec §2)

The official viewer orders the queue by **one number:
on-screen pixel area** (F342.2 — `mMaxVirtualSize`, "the
largest virtual size of the image, in pixels — how much
data do we need?"), which already folds distance + size
together. The shell never shows a priority number
directly — it shows the *consequences* (what is pending,
what arrived, what is being refined). But the shell must
understand the model, because the on-demand entry points
and the streaming card both speak in its terms:

- **Virtual size (the ordering key).** A texture's
  virtual size is the pixel area it occupies on screen:
  a 1024×1024 texture drawn at 256×256 screen px has
  virtual size 65,536 px (T1). The same asset at twice
  the distance occupies a quarter of the area (T2 —
  area scales as 1/d²), so distance is already inside
  the number; the shell never computes a separate
  "distance priority". The priority inputs (world
  transform + camera) are computed at the fetch layer
  from the scene snapshot + camera (F342.6 — nothing
  to reuse in `SceneStore` today); the shell's only job
  is to *display* the queue, not to compute it —
  except the U-60 text shell, which wants renderer-free
  priority math, and gets exactly this shape
  (F342.7 (1)).
- **Boost classes (the tie-breaker).** Creation calls
  take a boost level (default `BOOST_NONE`); avatar/UI
  textures are created boosted so they outrank world
  textures at equal virtual size (F342.2). The exact
  enum members are **unpinned** (`llgltexture.h` 404'd
  in the survey — K-U69-6); the shell uses four
  ordering classes until the landing pins the enum:
  **ON_DEMAND > AVATAR > UI > WORLD** (D-U69-1).
  The classes are shell-side display labels, not wire
  values — the base claim owns the enum pin, and if
  the official enum has more members the shell table
  extends, it does not re-derive.
- **Reprioritization is live and cheap.** Priorities
  are re-set as the camera moves; only the
  highest-priority request gets service time; requests
  wait near the queue "where they can be cheaply
  reprioritized" (F342.1). The shell's streaming card
  therefore shows a *moving* queue: counts change
  every poll, and that is correct behaviour, not
  churn — the card never smooths, debounces, or
  snapshots the queue into a fake steady state.
- **Demotion is delay, never a drop.** Priority
  orders, never drops (design §14 (7) scope guard). A
  demoted request still completes when its turn comes
  (T9); the only cancellation the design allows is an
  object leaving the region (T16). The shell never
  offers a "cancel download" control — there is
  nothing honest for it to cancel.
- **The U-60 gate is the same seam.** The
  `noAssetFetch` session option suppresses fetching
  (priority zero); nearby/scene flows stay alive
  (F342.7 (7)). When the gate is on, the streaming
  card shows the gate state, not zeros pretending to
  be a quiet queue (§1.1).

### 2.2 The frame-budget pump — `update(maxTimeMs)`

The official `update(F32 max_time_ms)` is a main-thread
pump with an explicit time budget (F342.1) — the "loading
region never freezes the frame" line in the §14 entry.
Shell contract:

- **One tick, shared with U-68.** The pump runs on the
  same per-frame tick as U-68's motion extrapolation
  (`lp_motion_tick()`, `u68-motion-interpolation-spec.md`
  §5) — the renderer calls the streaming pump once per
  rendered frame, and the pump drives the priority
  recompute (camera moved → priorities changed → queue
  re-sorted). The tick is one call per frame; the pump
  is not a second loop, not a timer, not a background
  thread the shell starts. The C-ABI shape is
  `lp_streaming_tick()` — the same shape as
  `lp_motion_tick()`. Until the renderer exists (M3),
  there is no pump and no tick — the M2 card's budget
  row stays NOT CONNECTED (§1).
- **Budget arithmetic the shell can state.** At an 8 ms
  budget with 2 ms per request, the pump serves 4
  requests per frame (T5); a 200-texture region-entry
  burst needs ≥ 50 frames to drain. The budget value
  itself (8 ms) is the base claim's number, not this
  spec's — the shell displays `budget_ms` from the
  snapshot, never a hardcoded 8. The 2 ms/request
  figure is illustrative (T5's arithmetic, not a
  measurement).
- **Overruns are counted, not hidden.**
  `budget_overruns_session` increments whenever a pump
  exceeds its budget; the card shows the count. A pump
  that always overruns is a base bug the card makes
  visible — the shell never clamps the display to zero.

### 2.3 Discard refinement as a fetch decision

Discard levels are the texture LOD (F342.3): a texture
first arrives coarse and refines as it grows on screen;
`setDesiredDiscard` re-targets the desired discard as
the needed resolution grows, and `getLastFetchState`
reports requested vs decoded discard separately.

- **The levels the shell knows.** Discard is halving
  per level: 1024 → 512 is 1 level, → 256 is 2, → 128
  is 3; 2048 → 512 is 2 (T4). The shell never displays
  a discard number in M2 — the card shows the
  *consequence* (which mip is rendered) only through
  the LOD overlay's per-object readout
  (`lod-ui-spec.md` §4.2), not here.
- **The open pin (G-U69-3).** Whether the GetTexture
  cap serves a discard is UNVERIFIED — the base claim
  verifies it against the cap contract at landing
  (pre-stage O-U69-3's probe: a ranged GET against the
  local grid's cap, no credentials). If the cap cannot
  serve a discard, the refinement half waits and
  today's behaviour stands (whole-asset fetch +
  decode-time discard — `discardFor` `:126-131`,
  which saves decode, not bandwidth — K-U69-5). The
  shell shows no "refining…" state until the cap pin
  lands; a texture that arrives whole is shown as
  arrived, never as "coarse, refining".
- **Requested vs decoded, separately.** When refinement
  lands, the snapshot carries `requested_discard` and
  `decoded_discard` per the top-waiting asset (T19) —
  the two numbers are never merged into one "quality"
  figure. A texture whose decoded discard is coarser
  than requested is mid-refinement, not broken.

### 2.4 Cache + bandwidth — follow-ups, honestly labelled

Persistent texture cache (cache-first: a relogin does not
re-download — F342.7 (6)) and bandwidth adaptation
(`setTextureBandwidth` / `mTextureBandwidth`, F342.1)
are follow-ups that land after the queue, not with it.
Shell contract until then:

- **No persistent cache in M2.** The Cache screen's rows
  are the in-memory session caches (`cache-screen-spec.md`);
  nothing on this screen claims persistence. The
  Settings "Disk Cache Capacity" row is a displayed
  budget, not an enforced store (cache spec K4 — the
  settings spec §4.2 correction stands). The streaming
  card shows this-session bytes only (§1.1) — a second
  login re-downloads, and the shell says so nowhere and
  implies it nowhere.
- **No bandwidth control in M2.** The Settings Maximum
  Bandwidth row stays DISABLED (settings spec G8 — no
  base throttle exists). The streaming card shows no
  rate and no ETA (§1.1). When the adaptation claim
  lands, the row enables and the card gains a rate row
  — both are that claim's UI, not this spec's.
- **U-29's VRAM-bias guard rides this chain** (F342.8):
  the Cool VL VRAM-bias guard (improved fetcher + bias
  algorithm against VRAM exhaustion, fallback diffuse
  for PBR-only objects) is the VRAM half of the budget
  story and is pinned at the landing, not re-surveyed
  here. The shell shows no VRAM figure in M2 — there
  is no VRAM source in the base today (the Filament
  renderer owns it in M3).

## 3. On-demand fetch — the user jumps the queue

Firestorm's March 2021 shortcut (F342.5): a texture the
user requests directly — drag-drop from inventory onto a
prim surface, or double-click in the viewer window —
makes "a direct call to a texture" instead of waiting in
the normal queue; measured 15–30 s → under 2 s. The
code-level mechanism (which boost/priority the direct
call sets) is **unpinned** by the article and must be
pinned from the Firestorm source at landing (K-U69-7).
What is pinned, and what this document defines, is the
shell contract:

- **Entry points (M3 only).** (a) Drag-drop a texture
  item from the Inventory screen (3010) onto a prim in
  the 3D view; (b) double-click a texture in the 3D
  view (the surface under the cursor). Both call
  `lp_streaming_fetch_now(id)` once. Both are
  **contract-only in M2** — no 3D view, no prim to drop
  onto; the Inventory screen shows no drag handle and
  no "fetch now" affordance in M2, and the double-click
  has no target. The M2 Inventory spec gains no
  on-demand line (the drag source exists in M2; the
  drop target does not). On Linux the drag-drop is a
  Qt 6 `QDrag` from the Inventory `QListWidget` onto
  the Filament viewport widget; the double-click is
  the viewport's `mouseDoubleClickEvent`.
- **The call is one-shot and idempotent.** Calling it
  twice for the same id while it is already on-demand
  in flight returns success with no second request
  (the base's request-once shape: `cache[id]` join —
  `TextureFetcher.request` `:105-108` is the model).
  The shell never retries it on a timer; a failed
  on-demand fetch surfaces through `failure(id)` and
  the normal retry path, not a second on-demand call.
- **The cap (D-U69-2).** On-demand bursts are capped so
  they never starve the scene queue (design §14 (7)).
  The cap is **1 on-demand slot of the texture gate's
  2** — with the gate at `Semaphore(2)`, the scene
  queue always keeps ≥ 1 slot (T6). The cap value is
  this spec's number, revisable at the landing if the
  base claim changes the gate size; the *rule* (scene
  keeps a slot) is not revisable. A burst of 5
  on-demand requests therefore has at most 1 in flight
  and 4 waiting on-demand — still ahead of the scene
  queue in order, never ahead of it in concurrency.
- **The honest limit, verbatim where shown.** Wherever
  the shell describes on-demand (the Inventory drag
  hint in M3, the 3D-view tooltip), it carries the
  sentence: "On-demand fetch jumps the queue; it cannot
  make the grid serve faster." The Firestorm 15–30 s →
  2 s figure is a 2021 measurement on another viewer,
  never a Linkpoint promise — it appears in this
  document as a citation, never in UI copy.
- **No on-demand for meshes/materials in M3.** The
  Firestorm shortcut is a texture mechanism; mesh/
  material on-demand is a follow-up (O-U69-5). The
  action takes a texture id only in this spec; a mesh
  id returns `LP_UNSUPPORTED` (the §8.3 table) until
  the follow-up lands. Linux note: this header's
  `LpStatus` has no `LP_UNSUPPORTED` enumerator — see
  the header's LP_UNSUPPORTED note; the stub returns
  `LP_NOT_LINKED` until the export lands and the claim
  reconciles the code names.

## 4. M3 live shape — the pill, the pump, the refinement

When the renderer lands (M3), the streaming surface
becomes live. This section is the M3 contract,
specified-not-shipped:

- **The streaming pill.** A small pill over the 3D
  viewport's bottom edge: "STREAMING n pending" where
  n is the total pending count from
  `lp_streaming_json` (textures + meshes + materials +
  sculpts, T20). The pill shows only when n > 0 and
  the session is connected; it hides at 0 (an empty
  queue is not news). Tapping the pill navigates to
  Diagnostics · 5020 (the card is the detail surface;
  the pill is the glance surface). The pill never shows
  a percentage, a rate, or an ETA — counts only
  (§1.1's no-rate rule applies here too). On Linux the
  pill is a Qt 6 overlay widget on the Filament
  viewport (a `QLabel`-style pill, keyboard-focusable,
  Enter/Space activates the navigation — the tap is a
  click on desktop, not a touch gesture).
- **The pump runs per frame.** The renderer calls
  `lp_streaming_tick()` once per rendered frame
  (§2.2), sharing the tick with `lp_motion_tick()`
  (U-68 §5). Priorities recompute from the live
  camera; the queue re-sorts; the pill count moves. A
  frame that exceeds its budget counts an overrun
  (§2.2) — visible on the card, never smoothed away.
- **On-demand entry points live (§3).** Drag-drop from
  Inventory onto a prim; double-click a texture in the
  view. Both call `lp_streaming_fetch_now` once, under
  the D-U69-2 cap. The Inventory drag hint carries the
  §3 honest-limit sentence.
- **Discard refinement live (§2.3).** Textures arrive
  coarse and refine as they grow on screen; the
  rendered mip tracks the virtual size (survey
  vector 3). The LOD debug overlay's per-object
  readout (`lod-ui-spec.md` §4.2) shows the decoded
  discard for the selected object — the overlay is the
  per-object surface, the card is the queue surface,
  and neither duplicates the other.
- **Mesh LOD fetch live (the LOD half).** Header-first,
  then only the byte range of the LOD the camera
  needs; upgrade on approach, release on retreat
  (F342.4; the base claim is the Session 169
  pre-stage; the UI half is `lod-ui-spec.md` §§3–4).
  A far object pays the header + lowest LOD bytes
  only — 4,352 B of a 512 KiB asset in the T7
  illustration (0.83%), never the whole asset for a
  distant object.
- **The U-68 neighbour.** Priorities are a function of
  the camera, so every camera move re-sorts the queue
  — U-68's extrapolation model and U-69's
  reprioritization share the per-frame tick; the tick
  is landed once, shared (F342.8). Camera smoothing
  (U-61 G4) is the companion follow-up, not this
  spec's.

## 5. Pointer updates (Linux consumption)

Applied to the Linux shell docs by hand (the Windows
spec §9 pattern — grouped edits, verified present
exactly once each after writing). The Windows spec's
pointer targets (`diagnostics-screen-spec.md`,
`settings-screen-spec.md`, `cache-screen-spec.md`,
`session-window-spec.md`, `m2-shell-build-order.md`)
are WinUI 3 shell specs, not Linux files — on Linux
the pointers live HERE, in this parameters doc, and in
the header's U-69 section comment; the Qt 6
Diagnostics/Settings/Cache screens are specified in
this doc, not built in this cycle:

- Diagnostics card (§1): the STREAMING detail card row
  — "Detail card `[NET-03-STRM]` ASSET STREAMING —
  queue counts + bytes + budget state, polled 1 s —
  LIVE in M2 for counts, budget + on-demand rows NOT
  CONNECTED until the U-69 base claims land".
- Settings NETWORK row: gains the streaming pointer
  sentence ("Maximum Bandwidth stays DISABLED — the
  streaming card on Diagnostics · 5020 shows the queue
  until the bandwidth-adaptation claim lands (§2.4)").
- Settings capabilities JSON: gains `"streaming": false`
  with the milestone-true rule (the streaming card is
  M2-live for counts; the key flips when the priority
  queue lands).
- Cache screen: **pointer only, no row change** — the
  Textures / Meshes & sculpts rows' honest lines gain
  the sentence ("Streaming priority for these rows is
  the U-69 surface — §1; the rows themselves stay NOT
  CONNECTED until their fetchers are wired").
- Session window 3D-view row: gains the pill line ("M3:
  the streaming pill — 'STREAMING n pending' over the
  viewport's bottom edge, shown when n > 0, tap
  navigates to Diagnostics · 5020 (§4)").
- Build order Phase 5 M3 renderer paragraph: gains the
  U-69 line ("U-69's per-frame streaming pump lives
  here too: the renderer calls `lp_streaming_tick()`
  once per frame beside `lp_motion_tick()`, and reads
  the queue from `lp_streaming_json` (§2.2/§4) — its
  Diagnostics + Settings halves are M2-phase shell
  work once the core + C-ABI halves land").
- `lod-ui-spec.md`: **no edit** — the LOD half's UI is
  already specced; this document cross-references it
  and does not touch it.
- Header: the §8 names are proposed-only — the header
  carries them as the target contract, nothing frozen.

## 6. M2 ship shape — visible, honest, mostly quiet

M2 has no 3D view, no renderer, and (K-U69-1) no wired
texture/sculpt fetchers. The honest M2 streaming surface
is therefore small, and this section states it plainly so
no later session "fills it in" with invention:

- **Diagnostics STREAMING card (§1): LIVE.** Counts are
  real; in M2 they are mostly 0 (textures/sculpts
  unwired) with meshes/materials live. The budget +
  on-demand rows are NOT CONNECTED with their honest
  lines. The card is the one place M2 says anything
  about streaming.
- **Settings NETWORK rows: UNCHANGED.** Maximum
  Bandwidth stays DISABLED (G8); Disk Cache Capacity
  stays LIVE as a displayed budget. The bandwidth row's
  honest line gains the streaming pointer (§5) — one
  sentence, no new control.
- **Cache screen rows: UNCHANGED.** Animations LIVE;
  Textures, Meshes & sculpts, Sounds NOT CONNECTED
  (cache spec). The rows' honest lines gain the
  streaming pointer (§5).
- **On-demand: CONTRACT-ONLY.** `lp_streaming_fetch_now`
  exists in the header and returns the spec's
  `LP_UNSUPPORTED` in M2 builds until the M3 entry
  points land (see the header's LP_UNSUPPORTED note —
  this header returns `LP_NOT_LINKED` until the export
  lands). No drag handle, no "fetch now" button, no
  tooltip promises on-demand in M2.
- **No file written in M2.** The streaming card, the
  pill, and the on-demand action write no per-account
  file in M2 (the U-67/U-68 specs' no-file rule). The
  persistent-cache file (§2.4) is the follow-up claim's
  storage, not this spec's.
- **No shell-side priority computation in M2.** The shell
  does not compute virtual sizes, does not sort a queue,
  and does not simulate a pump. The card displays the
  base's numbers; where the base has no numbers yet,
  the card says so.

## 7. Test vectors (spec §10, T1–T20)

Computed live via python3 in the Windows spec session
(goldens below). T1–T10 are arithmetic; T11–T20 are
boundaries/scenarios. Vectors marked "illustrative" use
round numbers to show the shape, not measurements. The
harness (`tools/streaming_harness.cpp`) proves the
pure-function goldens against the stub and the rest
against labelled reference models.

- **T1 — Virtual-size ordering.** Texture A 1024×1024
  drawn at 256×256 screen px → virtual size 65,536 px.
  Texture B 512×512 drawn at 512×512 screen px →
  262,144 px. B completes first: queue order beats
  arrival order and beats asset size.
- **T2 — Distance scaling.** Same object, distance
  doubles → projected area quarters (1/d² = 0.25).
  Virtual size already folds distance in; no separate
  distance priority exists.
- **T3 — Boost ordering.** Equal virtual size:
  ON_DEMAND > AVATAR > UI > WORLD (D-U69-1 classes).
  An avatar texture at 65,536 px outranks a world
  texture at 65,536 px; a world texture at 262,144 px
  outranks an avatar texture at 65,536 px — boost
  breaks ties, it does not override size.
- **T4 — Discard levels.** 1024→512 = 1 level;
  1024→256 = 2; 1024→128 = 3; 2048→512 = 2;
  512→512 = 0. Discard is a level count, never a
  pixel count.
- **T5 — Frame budget.** 8 ms budget, 2 ms per request
  → 4 requests per pump; a 200-texture region-entry
  burst needs ≥ 50 frames to drain. Illustrative
  (2 ms/request is not a measurement).
- **T6 — On-demand cap.** Texture gate 2 slots,
  on-demand cap 1 → the scene queue always keeps ≥ 1
  slot. A burst of 5 on-demand requests has at most 1
  in flight.
- **T7 — Mesh LOD bytes (illustrative).** Header 256 B
  + lowest LOD 4 KiB = 4,352 B of a 512 KiB asset =
  0.83% — a distant object never pays the whole asset.
  The byte sizes are illustrative; the rule (header +
  one LOD) is the pin. (LOD half — cross-check only.)
- **T8 — Reprioritization.** Texture A at virtual size
  100,000; camera turns away, A falls to 1,000;
  texture B rises to 90,000. B overtakes A; A is
  demoted, not lost.
- **T9 — Demotion is delay.** A demoted request
  completes when its turn comes, provided the object
  is still in the region. No priority fall ever drops
  a request.
- **T10 — U-60 gate.** `noAssetFetch` on → all
  priorities suppressed, the card shows the gate line
  (§1.1), nearby/scene flows stay alive. Fetch
  suppressed is not an empty queue.
- **T11 — Off-screen.** Virtual size 0 → lowest
  priority, never dropped while the object is in the
  region. Off-screen is a priority, not a
  cancellation.
- **T12 — Cache-first.** A texture already in the cache
  makes no HTTP request; the pending count excludes
  it. (M3/follow-up — no persistent cache exists in
  M2.)
- **T13 — Failure remembered.** A failed texture is not
  re-requested; `failure(id)` is non-null and the card
  never shows it as pending.
- **T14 — Release after upload.** `release(id)` drops
  decoded pixels after GPU upload; a later request
  re-fetches. The cache holds failures, not released
  successes.
- **T15 — Mesh upgrade on approach (lod-ui-spec T5
  cross-check).** Radius 1, lodFactor 1, floor-form
  `ll_round`: d=100 → tan 0.01 → detail 0; d=29 →
  0.03 → 0; d=28 → 0.04 → 1; d=12 → 0.08 → 2; d=4 →
  0.25 → 3. The d=29/d=28 flip pair matches
  `lod-ui-spec.md` §11 T5 exactly — the two specs
  agree on the resolver. (LOD half — cross-check
  only; the harness calls the cycle-13
  `lp_mesh_lod_select_detail` for real.)
- **T16 — Region-leave cancels.** An object leaves the
  region → its pending asset requests are cancelled.
  The one cancellation the design allows.
- **T17 — Staleness.** Snapshot older than 10 s → every
  row "—" with the card-level stale line (§1.1).
- **T18 — Burst size (illustrative).** 200 textures ×
  avg 256 KiB = 50.0 MiB region-entry burst; at
  1 MiB/s that is 50.0 s to drain without priority —
  the arithmetic that makes the queue necessary, not a
  measured rate.
- **T19 — Requested vs decoded discard.** A refining
  texture reports `requested_discard` and
  `decoded_discard` separately; decoded coarser than
  requested means mid-refinement, not broken.
- **T20 — Pill count.** Pending 12 textures + 5 meshes
  + 3 materials + 0 sculpts = 20 → the pill reads
  "STREAMING 20 pending".

## 8. Corrections (spec §14, K-U69-1–9 — carried, not re-derived)

- **K-U69-1 — TextureFetcher + SculptFetcher are
  UNWIRED.** The survey (F342.6) describes the classes
  accurately, but neither is instantiated anywhere in
  commonMain (0 hits for `TextureFetcher(` outside its
  class definition; 0 `textureFetcher` / `sculptFetcher`
  hits in `ViewerSession.kt`). The session fetches no
  textures or sculpt maps today. The streaming claim
  must wire them (O-U69-4) — a priority queue over an
  unwired fetcher queues nothing. MeshFetcher +
  MaterialFetcher ARE wired (`ViewerSession.kt:376-380`).
- **K-U69-2 — Survey call-site line numbers stale.** The
  survey's `ViewerSession.kt:2930` / `:3066` / `:4814`
  (at `fa73026`) are now `:3222` / `:3358` / `:3416` /
  `:5078` / `:5106` (at `1051e68`). Line pins in this
  document are against `1051e68`.
- **K-U69-3 — "Fortnite/Unreal level streaming; Minecraft
  chunk loading" is the wrong model** (survey F342.8).
  The SL model is per-asset priority + discard
  refinement (F342.1–F342.4). The §14 entry's own
  "priority queue (distance + size + on-screen)" line
  is the accurate half and stands.
- **K-U69-4 — Mesh fetch granularity is per-LOD byte
  ranges in one asset, not per-LOD assets** (F342.4).
  The §14 entry's "mesh fetch" phrasing is corrected:
  header first, then the byte range of the LOD the
  camera needs.
- **K-U69-5 — `discardFor` saves decode, not
  bandwidth.** It runs after the whole codestream
  downloads (`TextureData.kt:115` + `:126-131`); the
  fetch-side discard decision is the refinement half
  (§2.3), not today's behaviour.
- **K-U69-6 — Boost enum values unpinned.**
  `llgltexture.h` 404'd in the survey (it lives under
  `indra/llrender/`); only the call-site shape (an
  `EBoostLevel` parameter, default `BOOST_NONE`) is
  claimed. D-U69-1's classes are shell-side labels
  until the landing pins the enum.
- **K-U69-7 — Firestorm on-demand mechanism unpinned.**
  The article pins the behaviour (direct call, 15–30 s
  → under 2 s), not the code mechanism. The landing
  pins it from the Firestorm source before copying it
  (G-U69-2).
- **K-U69-8 — The §14 entry's "mesh fetch" + "level
  streaming" phrasing aside, the entry's scope guards
  stand:** priority orders never drops; demotion is
  delay unless the object left the region; on-demand
  bursts are capped; U-60's option is the same seam.
- **K-U69-9 — No mockup streaming UI exists.** Every
  element in this document is spec-added from the base
  + survey, not a 1:1 control map — the same class as
  the U-66 Director (no mockup UI) and the U-68
  settings (spec-added sub-section).

## 9. Gaps

- **G-U69-1 — Boost enum unpinned.** See K-U69-6. The
  landing pins the enum members before copying the
  table; the D-U69-1 shell classes extend then.
- **G-U69-2 — Firestorm on-demand mechanism unpinned.**
  See K-U69-7.
- **G-U69-3 — GetTexture cap + discard unverified.**
  Whether the cap serves a discard is unknown
  (pre-stage O-U69-3's probe: a ranged GET against the
  local grid's cap, no credentials). If it cannot,
  refinement waits and whole-asset + decode-time
  discard stands.
- **G-U69-4 — GetMesh2/GetMesh cap + byte ranges
  unverified.** Whether the mesh cap serves HTTP Range
  requests (or a per-LOD query parameter) is unknown
  against both the local OpenSim and Agni (pre-stage
  O-U69-3). Header-first fetch is a follow-up until the
  probe answers.
- **G-U69-5 — OpenSim priority behaviour unverified.**
  The local grid serves the same LLSD mesh assets and
  GetTexture caps; whether its served LOD blocks match
  the asset's four LODs, and whether concurrent cap
  requests behave under a priority queue, is unverified
  on the live grid. The live leg covers it.
- **G-U69-6 — No bandwidth source in the base.** No
  throttle, no rate measurement, no adaptation — the
  Settings row stays disabled and the card shows no
  rate (§2.4). The adaptation claim owns the
  measurement.
- **G-U69-7 — No VRAM source in the base.** U-29's
  VRAM-bias guard has no VRAM figure to bias against
  until the Filament renderer exists (M3). The shell
  shows no VRAM number in M2.
- **G-U69-8 — Impact scan scope.**
  `u51-u67-cabi-impact-scan.md` covers U-51–U-67 only;
  U-68/U-69 names live outside it. The B8 claim
  pre-stage owns the running proposed total (152 → 163
  on the Session 179 counting) — this document does
  not sweep the scan.
- **G-U69-9 — No WORK-QUEUE home.** 0 mentions of U-69
  in WORK-QUEUE.md and in `m2-wiring-chunk-queue.md`.
  The LOD half has a pre-stage (Session 169); the
  streaming + priority half has no pre-stage yet
  (O-U69-8).
- **G-U69-10 — Frame-budget value unpinned.** The 8 ms
  budget in T5 is illustrative; the base claim sets
  the real budget. The shell displays `budget_ms`,
  never a hardcoded value.
- **G-U69-11 — On-demand cap revisable.** D-U69-2's cap
  of 1 is this spec's number against the current
  `Semaphore(2)` gate; if the base claim changes the
  gate size, the cap re-derives from the same rule
  (scene keeps a slot).
- **G-U69-12 — No per-asset list surface.** The card
  shows counts + top-waiting only; a full queue viewer
  is not specced (the LOD overlay is the per-object
  surface). If Joe wants a queue list, it is a new
  screen decision, not a silent addition.
- **G-U69-L1 — Qt 6 Diagnostics card is specified, not
  built.** No Qt 6 on this VM; the card's rows, poll,
  and honesty rules (§1) are the build spec for a Qt 6
  machine. The non-Qt harness proves the contract
  only.
- **G-U69-L2 — The pill's tap target is a click on
  Linux.** The spec's "tap navigates to Diagnostics ·
  5020" (§4) is a touch gesture on the Windows shell;
  on Linux it is a mouse click (or Enter/Space on the
  focusable pill widget) — same navigation, desktop
  input parameters per the DIFFERENT PARAMETERS RULE.
- **G-U69-L3 — `LP_UNSUPPORTED` / `LP_BUSY` are spec
  names, not header enumerators.** The spec's §8.3
  return codes for `lp_streaming_fetch_now` /
  `lp_streaming_tick` have no `LpStatus` enumerators
  in this header (the cycle-22 `LP_NOT_CONNECTED`
  precedent); the stub returns `LP_NOT_LINKED` until
  the export lands and the claim session reconciles
  the names. Do not add the enumerators here.

## 10. Open items (spec §12, O-U69-1–8 — carried, not re-decided)

- **O-U69-1 — Streaming + priority base claim
  pre-stage.** The LOD half is pre-staged (Session
  169); the streaming half (priority surface, live
  reprioritization, `update(maxTimeMs)` pump, discard
  -as-fetch, header-first mesh fetch, persistent cache,
  bandwidth adaptation — design §14 (7)) has no
  pre-stage. Next design chunk after this spec, or the
  claim session writes it from this spec + the survey.
  Claim order: after the LOD base claim per the
  Session 169 pre-stage §0.
- **O-U69-2 — U-60 gate wording.** The card's gate line
  (§1.1) says "Asset fetching off (text mode — U-60)".
  If U-60's option is named differently when it lands,
  the line follows the landed name — the shell does not
  coin the option's display name here.
- **O-U69-3 — Mesh/material on-demand.** The action
  takes a texture id only in this spec (§3). Extending
  on-demand to meshes/materials is a follow-up with its
  own cap arithmetic — the texture cap does not
  transfer by analogy (different gates: mesh/material
  `Semaphore(4)`, sculpt `Semaphore(2)`).
- **O-U69-4 — TextureFetcher/SculptFetcher wiring.**
  K-U69-1: both classes are unwired in commonMain. The
  streaming claim must wire them (or record why the
  session fetches no textures/sculpts) — a priority
  queue over an unwired fetcher queues nothing.
- **O-U69-5 — `animationNow()` public accessor.** The
  per-frame tick (shared with U-68) needs a public
  frame clock; `animationNow()` is private
  (`ViewerSession.kt:3377`). Same follow-up as
  U-58/U-68 — one accessor serves both ticks.
- **O-U69-6 — Region-leave detection.** T16's
  cancellation needs the base to know the object left
  the region. The trigger (ObjectUpdate kill / region
  change / SceneStore eviction) is the base claim's to
  pin, not this spec's.
- **O-U69-7 — Pill tap target.** The pill navigates to
  Diagnostics · 5020 (§4). If Diagnostics gains a
  dedicated streaming sub-view, the tap target follows
  it — the pill never opens a queue list that does not
  exist.
- **O-U69-8 — Pre-stage for the streaming half (see
  O-U69-1).** Also: the pre-stage must decide the
  queue's home (one priority surface over the three
  fetchers, F342.7 (1)) and whether the sculpt path
  rides the texture queue or keeps its own
  `Semaphore(2)`.

## 11. Decisions

- **D-U69-1 — Boost classes: ON_DEMAND > AVATAR > UI >
  WORLD.** Shell-side ordering classes until the
  landing pins the official `EBoostLevel` enum
  (G-U69-1). Boost breaks ties; it never overrides
  virtual size (T3).
- **D-U69-2 — On-demand cap: 1 of the texture gate's 2
  slots.** The scene queue always keeps ≥ 1 slot (T6).
  Revisable if the gate size changes (G-U69-11); the
  rule is not revisable.
- **D-U69-3 — 0 events; 1 s poll.** The card + pill poll
  `lp_streaming_json` on the Diagnostics 1 s timer
  (diagnostics D1; U-68 precedent). No event-per-arrival
  — the queue's churn rate makes it a flood by design.
- **D-U69-4 — M2 shows counts, never a simulation.** The
  shell does not compute virtual sizes, sort a queue, or
  simulate a pump in M2 (§6). Where the base has no
  numbers, the card says so.
- **D-U69-5 — No rate, no ETA, no percentage anywhere.**
  Bytes this session only (§1.1). A shell-computed rate
  would be an invention, not a measurement.
- **D-U69-6 — The LOD half is not re-specced.** Resolver,
  LOD Settings section, and debug overlay live in
  `lod-ui-spec.md` and the Session 168/169 pre-stages.
  This document cross-references them and covers the
  streaming/priority half only.
- **D-U69-7 — On-demand is textures only in M3.**
  Mesh/material on-demand is a follow-up (O-U69-3); the
  action returns `LP_UNSUPPORTED` for non-texture ids
  until then.
- **D-U69-8 — Demotion is delay; region-leave is the
  only cancel.** No shell cancel control exists (§2,
  T9/T16).
- **D-U69-L1 — The Diagnostics card is a Qt 6 card, not
  a WinUI 3 copy.** Rows, poll, and honesty rules are
  §1; the card lives in the Linux Diagnostics screen
  (resizable, keyboard-first) and is specified, not
  built, in this cycle (G-U69-L1).
- **D-U69-L2 — The pill is a desktop overlay widget.**
  The spec's "tap" is a mouse click (or Enter/Space on
  the focusable pill) on Linux (G-U69-L2); navigation
  target unchanged (Diagnostics · 5020).
- **D-U69-L3 — `LP_UNSUPPORTED` / `LP_BUSY` are NOT
  added to `LpStatus` here.** The spec's §8.3 codes are
  recorded in the header as proposed return codes for
  the claim to pin (G-U69-L3); the stub returns
  `LP_NOT_LINKED` until the export lands.

## 12. Live legs (wait on the .so + a live session)

- **L1 — Queue order vs scripted traffic.** Two textures
  requested far-small first, near-big second, against
  the local OpenSim: the near-big one completes first
  (T1), and a camera turn re-sorts the queue live (T8).
- **L2 — On-demand jump.** A user drag-drop / double-
  click during a region burst appears ahead of the
  scene queue, under the D-U69-2 cap (T6); the honest-
  limit sentence is shown where on-demand is described.
- **L3 — Discard refinement + pump budget.** A texture
  arrives coarse and refines as the camera approaches
  (T19, survey vector 3); a 200-texture region-entry
  burst never stalls input — per-frame streaming work
  stays under the budget (T5/T18, survey vector 6).
- **L4 — Qt 6 build.** The Diagnostics STREAMING card
  (§1) renders on a machine with Qt 6; the pill (§4)
  and the on-demand entry points (§3) render in the
  M3 Filament 3D view. No Qt 6 on this VM — PENDING.

## 13. Cycle-28 record

- Landed: U-69 streaming + priority C ABI contract in
  `include/linkpoint_base.h` (constants
  `LP_STREAMING_TEXTURE_GATE_SLOTS` 2 /
  `LP_STREAMING_MESH_GATE_SLOTS` 4 /
  `LP_STREAMING_SCULPT_GATE_SLOTS` 2 /
  `LP_STREAMING_ON_DEMAND_CAP` 1 /
  `LP_STREAMING_STALE_SNAPSHOT_SECONDS` 10 /
  `LP_STREAMING_ON_DEMAND_HONEST_LIMIT` verbatim;
  `LpStreamingBoost` WORLD 0 / UI 1 / AVATAR 2 /
  ON_DEMAND 3 — shell-side ordering labels, NOT the
  official `EBoostLevel` wire values; pure
  `lp_streaming_virtual_size` /
  `lp_streaming_boost_rank` /
  `lp_streaming_discard_levels` /
  `lp_streaming_pump_requests_per_frame` /
  `lp_streaming_burst_frames` /
  `lp_streaming_scene_slots_kept` /
  `lp_streaming_pill_total`; session
  `lp_streaming_json` /
  `lp_streaming_capabilities_json` /
  `lp_streaming_fetch_now` / `lp_streaming_tick`;
  freeze delta recorded NOT decided: +2 getters + 1
  action, proposed-only, 152 → 163 proposed max on
  the Session 179 counting); `tools/streaming_harness.cpp`
  + stub extension + CMake target; this parameters doc.
- Deliberately NOT declared: no `lp_streaming_set_priority`,
  no `lp_streaming_cancel`, no `lp_set_bandwidth`, no
  per-asset list getter, no rate/ETA/percentage getter,
  no persistent-cache symbol, no mesh/material on-demand
  symbol, no VRAM / U-29-bias symbol, no Filament/
  renderer symbol, no event kind (0 events), no
  boost-enum wire values. The spec's §8 C-ABI proposals
  are recorded as the contract's basis; the U-69 C-ABI
  claim itself is NOT claimed here (pre-staged only,
  Session 169, gated).
- Base-seed untouched (U-65 in flight there; Session 2
  flag blocks base-seed ops). No WORK-QUEUE claim. The
  base has NO exported C ABI yet, so the header remains
  a documented target contract the base-side export
  must satisfy (labelled so, never a fake link).
- PENDING (honest, not faked): Qt 6 build (no Qt 6 on
  VM); base .so link (no C ABI export yet); live legs
  L1–L4 wait on the .so + a live session + the
  Filament 3D view (M3); the pill, the pump, and the
  on-demand entry points are specified, not built;
  boost enum (G-U69-1), Firestorm mechanism (G-U69-2),
  GetTexture-cap discard (G-U69-3), mesh-cap byte
  ranges (G-U69-4), OpenSim priority behaviour (G-U69-5)
  are open; `LP_UNSUPPORTED` / `LP_BUSY` reconciliation
  is the claim's (G-U69-L3).
