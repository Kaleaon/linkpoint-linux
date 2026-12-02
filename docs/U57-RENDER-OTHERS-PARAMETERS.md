# U-57 Render-others-as / avatar-complexity management — Linux parameters

Linux shell-side consumption of the U-57 core surface (design §14),
CORE LANDED in linkpoint-base remote main `484ee96d` (Nov 30, 2026;
verified an ancestor of remote main `f251ca87` — compare API: ahead
54, behind 0). The C ABI contract is in `include/linkpoint_base.h`
("Render-others-as / avatar complexity (U-57)" section); the
harness is `tools/u57_render_harness.cpp` (180 checks, 0 failures).
This doc specifies what Qt 6 draws and stores; it builds nothing.

## 1. The base surface, as the shell sees it

- `LpRenderSettings` — the bundle, with the official defaults
  (`official-settings-26.5.xml` @ cf586871): complexityMode 0
  (`LIMIT_BY_COMPLEXITY`), maxComplexity 0 = disabled (unlimited),
  maxNonImpostors 12, maxArtMs 4.699 ms, friendsOnly off, lodFactor
  0.5, physicsLodFactor 1.0, autoTuneImpostorByDist off,
  autoTuneImpostorFarAwayDistance 64 m, allowSelfImpostor off,
  maxAttachmentComplexity 1.0e6, autoMuteSurfaceAreaLimit 1000,
  showMyComplexityChanges 0 (off), complexityChangesPopUpDelay 300 s,
  colorizeJellydolls off (the official build does NOT define
  `COLORIZE_JELLYDOLLS`), friendsAlwaysFull ON (D57.4 — the core
  default, matching the feature's name and the official mode-1 rule),
  nearbyExceptions off (opt-in), nearbyRangeMeters 20 m (chat range),
  othersMode EVERYONE.
- The five Catznip modes (`LpRenderOthersMode`, in the base's order):
  EVERYONE (default), IMPOSTERS, SILHOUETTES, SELF_AND_EXCEPTIONS,
  ONLY_SELF. Pin all five from the file; do not guess a fifth.
- The decision (`lp_render_decide`, pure — the shell may also call
  `lp_render_decision_for` per avatar at its own visibility rank):
  FULL / IMPOSTER / SILHOUETTE / HIDDEN.
- The ARC total behind it reads through `lp_animesh_complexity_for`
  (cycle 2 — `ViewerSession.complexityFor`, avatar map falling back
  to the control-avatar map); a control avatar's own total reads
  through `lp_animesh_control_cost` (cycle 2). The region's reported
  complexity reads through `lp_render_reported_complexity_for`.
- The AvatarRenderInfo loop (GET every 15 s, POST every 60 s + 2 s
  per avatar; timeouts 15 s / 30 s) is base-internal once the region
  offers the cap (`Caps.WANTED` entry 27). The shell's observable
  ends are `lp_render_info_loop_running`,
  `lp_render_info_region_report`, `lp_render_info_entries_count` /
  `lp_render_info_entry_at`. OpenSim 0.9.3.0 has no AvatarRenderInfo
  string in its binaries (survey F298.4), so the loop cannot be
  proven on the local grid; live proof needs a real SL region.
- Recompute is event-driven on appearance/attachment change (D57.5);
  the shell drives it through `lp_render_recompute_avatar_complexity`
  when it knows an appearance changed (it does not poll).
- The `dd` draw-distance override (U-65) supersedes the U-56 mode
  far in the AgentUpdate; the U-57 surface only READS the effective
  value (`lp_render_draw_distance_meters`). The setter is U-65's.

## 2. Qt 6 consumption (specified, not built)

### 2.1 Preferences — Graphics — Avatar rendering page

Keyboard-first: Tab moves between controls, Enter commits, Esc
cancels (the Linux shell's standing keyboard contract). The window
is resizable; geometry is XDG-persisted, never beside the binary.

| Control | Base call | Notes |
|---|---|---|
| Render dropdown ("Render others as") | `lp_render_get/set_settings` (`others_mode`) | The five modes, in the base's order. Changing the mode re-runs the decision for every visible avatar on the next frame. |
| Complexity slider (0 = disabled) | `max_complexity` | 0 = unlimited. Over-limit avatars render as a solid-colour outline (jelly), never vanish. Label shows "Disabled" at 0. |
| # Non-impostors slider (0–66) | `max_non_impostors` | At max (66) the budget is unlimited. Nearest N avatars render full; the rest become textured imposters. |
| Complexity mode dropdown (0/1/2) | `complexity_mode` | 0 limit-by-complexity, 1 friends always full, 2 only friends shown. |
| Friends only checkbox | `friends_only` | Hides all non-friends. Does NOT affect in-world control avatars (animeshes), nor self — the U-58 interaction (D57.2). |
| Friends always full checkbox | `friends_always_full` | Default ON (D57.4). |
| Nearby avatars are exceptions checkbox + range | `nearby_exceptions`, `nearby_range_meters` | Default OFF, range 20 m (chat range). |
| Max render time (ART) spinbox, ms | `max_art_ms` | Default 4.699 ms. Over it the too-slow path fires (see §3). |
| Allow self impostor checkbox | `allow_self_impostor` | Default off. Self is never muted while off. |
| Colourise jellydolls checkbox | `colorize_jellydolls` | Default off (official-build behaviour). |
| Max attachment complexity spinbox | `max_attachment_complexity` | Default 1.0e6. One griefing attachment cannot flip a total negative (the clamp). |
| Surface-area mute limit spinbox | `auto_mute_surface_area_limit` | Default 1000; 0 disables the gate. The gate never fires today (F57.5 — the core does not compute surface area). |
| Own-complexity notice seconds | `show_my_complexity_changes` | Default 0 = off. |
| Over-limit pop-up delay, seconds | `complexity_changes_pop_up_delay` | Default 300. |

### 2.2 Exceptions editor (the per-avatar list)

- Per-avatar setting (`lp_render_set_avatar_setting` /
  `lp_render_clear_avatar_setting`): DO_NOT_RENDER (never render —
  jellydoll) / ALWAYS_RENDER (always render fully) / NORMALLY
  (decide normally; NORMALLY clears the entry).
- Persistence: the per-account file `~/.config/linkpoint/<account>/render-exceptions`
  in the `linkpoint-render-exceptions v1` text form
  (`# linkpoint-render-exceptions v1` header, one
  `<uuid> <setting-value>` line per entry, sorted by UUID string).
  Load with `lp_render_load_exceptions`, save with
  `lp_render_exceptions_text`. Parse is fail-open (bad lines are
  dropped, never fatal). The shell owns the file; the core owns the
  format — the same split as U-51/U-53/U-54.
- A per-avatar setting beats the mode switch (D57.1): DO_NOT_RENDER
  still yields a silhouette in IMPOSTERS mode, ALWAYS_RENDER still
  yields full in SILHOUETTES mode. The mute list beats everything:
  a blocked avatar is never resurrected as an imposter by a mode
  switch (always HIDDEN).

### 2.3 Warning bar

- One line, shown when any visible avatar is not FULL:
  "Not Everyone Is Rendered Fully — N avatars impostored, M
  silhouetted" (counts from the per-frame decisions). The line has
  a reset: clicking it opens the Graphics — Avatar rendering page.
- The U-58 interaction: the only-myself filter must exempt
  animeshes — a control avatar never appears in the warning bar's
  hidden count for the ONLY_SELF / SELF_AND_EXCEPTIONS modes.
- The region notification ("N% of avatars can't see you fully") is
  separate: `lp_render_should_notify_region` is the pure "did it
  change enough" half (> 10% change, or a drop to/from zero); the
  300 s pop-up delay and the last-shown values are shell-side
  (D57.10). The shell keeps its own last-shown reporting /
  over-limit counts from `lp_render_info_region_report`.

### 2.4 Visibility rank (F57.8)

The core's camera model (U-61) carries no visibility rank, so the
shell owns it and passes it to `lp_render_decide` /
`lp_render_decision_for`: self = 1; visible avatars 2, 3, 4… in
instance order; invisible avatars `maxNonImpostors × 5`. The rank
is recomputed from the U-61 camera state each frame; a stale rank
only ever demotes a full render to an imposter for one frame.

## 3. Draw decisions (specified, not built)

The core decides; the shell draws. The Filament 3D view does not
exist yet on Linux, so these are draw contracts for it, not code.

| Decision | Draw |
|---|---|
| FULL | Draw the avatar normally. |
| IMPOSTER | The textured billboard (`LLPipeline::generateImpostor`). Refresh period from `lp_render_compute_update_period` (1 / 32 / 48 / 64 frames; muted avatars 64). |
| SILHOUETTE | The solid-colour jelly: the billboard tinted by `lp_render_jelly_color` (grey4 0.3 for DO_NOT_RENDER / MUTE_LIST / TOO_COMPLEX / TOO_SLOW; white 1.0 for SIMPLE_IMPOSTER; the colourised spectrum only when `colorizeJellydolls` is on). Catznip silhouettes prevent avatar texture downloads — the shell suppresses texture fetches for silhouetted avatars. |
| HIDDEN | Do not draw the avatar at all. |

- The too-slow half is fed by the ART feed:
  `lp_render_set_avatar_render_time` (ms per avatar from the
  shell's renderer; negative clears). Only the shell's renderer
  can supply it (F57.9 — shell-side profiling only, O298.4).
- The update-period function is implemented as written even
  though the viewer notes (Oct 2020) the rates may never have had
  effect (`mNeedsImpostorUpdate` was not set in `updateCharacter`);
  the shell schedules imposter refreshes from it and does not
  second-guess it.
- HUD attachments never join the avatar total (the gatherer's HUD
  half is the shell's notifier data, not part of the total).

## 4. ARC totals — what the numbers mean (for the UI)

- Body parts: 200 per defined baked slot (eleven channels; the
  skirt channel only when a skirt wearable is worn — D57.6, proxied
  by the skirt local texture being defined).
- Attachments: each attachment's clamped cost (clamp
  `[0, maxAttachmentComplexity]`); volume cost (1 point per 15
  triangles, min 2; weighted-mesh ×1.2 on animated rigged meshes;
  light +500; media face +1500; particle term from the PARTICLE
  max age — F57.11, the system max age is the wrong age) plus the
  linkset's unique-texture costs (256 + 16 × (h/128 + w/128) per
  texture; the two alpha-gradient textures hardcode 320).
- Mesh cost data comes from the mesh header alone (LOD byte sizes
  → estTris: `max(size − 384, 16) / 16`); a mesh whose header sizes
  are present but whose geometry is corrupt still yields cost data
  (F57.10 — as the viewer's `getCostData` does).
- The core totals are a LOWER BOUND until the volume-geometry chunk
  lands (F57.1 — non-mesh volumes cost the 4-triangle fallback;
  F57.2 — texture sizes default to unknown, 256 per texture;
  F57.3 — alpha pool / primary-alpha / animtex are not tracked;
  F57.4 — animated objects have no flag yet; F57.5 — surface area
  is not computed; F57.6 — media face count is explicit faces +
  the default counted once). The UI must never present a total as
  exact while those gaps stand; "at least N" is the honest label.

## 5. Gaps and decisions (from ~/workspace/linkpoint-u57/DESIGN.md)

- F57.1–F57.10: recorded in §4 above and in the header; none is
  faked here. F57.7 (skirt proxy) and F57.8 (visibility rank) are
  handled in §2.4 / §4; F57.9 (ART feed) in §3; F57.10 in §4.
- D57.1 (per-avatar beats mode), D57.2 (ONLY_SELF absolute, control
  avatars exempt), D57.3 (POST eligibility proxy — presence in the
  complexity map), D57.4 (friendsAlwaysFull default ON), D57.5
  (event-driven recompute), D57.6 (skirt proxy), D57.7 (tooSlow-
  WithoutShadows recomputed, agrees whenever slow), D57.8
  (colourised jelly gated, default off), D57.9 (no settings store
  in the base — the shell persists), D57.10 (region notification
  shell-side timing).
- OPEN (never decided here): the Catznip source-level hook for the
  mode switch is unpinned (O298.1) — where the release notes do not
  pin the interaction, the core's choice is a D57 decision, not
  Catznip behaviour; the exceptions file format is core-owned
  because the viewer's persistence filename/format is unpinned
  (O298.2).

## 6. Test vectors (harness)

`tools/u57_render_harness.cpp` — 180 checks, 0 failures, against
the stub (pure helpers compute for real; session verbs fail
honestly as `base_not_linked`):

- Constants 21 (all defaults + the loop timings).
- Defaults bundle 20 (every `RenderSettings` field + NULL guard).
- isTooComplex 9, isTooSlow 7, isVisuallyMuted 7, computeTooSlow 7
  (incl. the friend-keeps-shadows and mode-2-loses-shadows cases).
- shouldImpostor 5 + updateImpostorRendering 4 (incl. the slider-
  max unlimited rule).
- decideRender 17: the five modes, the per-avatar-beats-mode
  cases (D57.1), the mute-list-beats-everything case, the
  control-avatar exemptions (D57.2), the rank demotion.
- jellyColor 10: grey / white / the three colourised goldens
  (first byte 0x00 → red ×0.28; 0x80 → cyan /√2 ×0.28;
  0x40 → the red-blue lerp).
- computeUpdatePeriod 8 (64 / 1 / 64 / 64 / 48 / 32 + NULL).
- shouldNotifyRegion 6 (zero-crossings + the 10% rule).
- Exceptions 11 (exact serialize text, sorted order, round-trip,
  bad-line drops, NORMALLY-removes, NULL/buffer guards).
- textureCost 6, bodyPartsCost 4, avatarComplexity 3.
- MeshCostData 11: LOD sizes → estTris [76, 176, 376, 776],
  missing-LOD inheritance, radius-weighted goldens 81.298 (r=1.0)
  / 77.325 (r=0.5) re-derived with Python, streaming-cost 776 /
  208 (the 64-floor excess), NULL guards.
- Session verbs 23: every verb fails honestly; `get_settings`
  echoes the viewer defaults, `exceptions_text` echoes the
  header-only form, `draw_distance_meters` echoes the fresh
  Simplified far 64.0.

## 7. Live legs (not claimed)

- L1 Settings round-trip + corrupt-file behaviour against the
  real per-account file in `~/.config/linkpoint/`.
- L2 A crowded-region decision sweep: the five modes across
  FULL / IMPOSTER / SILHOUETTE / HIDDEN, with the warning-bar
  counts matching the decisions.
- L3 The ART feed driving the too-slow path (a slow avatar goes
  silhouette; recovers to full).
- L4 The exceptions file round-trip in the real XDG layout.
- L5 The AvatarRenderInfo loop against a real SL region (GET 15 s,
  POST 60 + 2/av) — OpenSim cannot prove it (no cap string).
- L6 The region notification pop-up with its 300 s delay.
All six wait on the `.so` + a live session (+ Qt 6 for the UI legs,
+ a real SL region for L5).

## 8. Not verified (pending, labelled in code and docs)

- Qt 6 build (no Qt 6 on VM).
- Base `.so` link (no C ABI export yet — the header remains a
  documented target contract; this section adds +15 counted
  session verbs — the freeze moves 314 -> 329 standalone /
  324 -> 339 standing order, PROPOSED-ONLY until the C-ABI
  claim freezes it; the pure helpers compute for real).
- Live U-57 legs (see §7) wait on the `.so` + a live session +
  the Filament 3D view; the render-mode controls, complexity
  slider, exceptions editor, friends-only toggle, warning-bar
  line, jelly / imposter / silhouette draws, and visibility rank
  are specified, not built.
- animesh_harness.cpp still has NO CMake target (pre-existing
  since cycle 2, not fixed here).
- Disk: 52 GB free at cycle start — BELOW the 55 GB floor.
  Nothing was downloaded this cycle; source-only work.
- Base-seed untouched.
