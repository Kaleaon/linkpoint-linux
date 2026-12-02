# Live material editor — Linux parameters (Phase 4, design §6)

Mirror cycle 60. Source of truth: `include/linkpoint_base.h`
("Live material editor (Phase 4)" section) + the landed Android
surface — `core/.../scene/MaterialEditor.kt` (263 lines),
`ViewerSession.commitFaceMaterialEdit` (`ViewerSession.kt:974`),
`MaterialEditorTest` 18/18, capture note
`material-editor-s263.md` in the Android goal's `hidden_files`.
Spec pinned at official viewer cf58687 (spec-capture
browser-task:210ee9da).

## 1. What this is

The live material editor is the separate single-instance
`live_material_editor` floater (`LLMaterialEditor`) — NOT a tab
of the Build floater. It shows one face's MERGED render material
(override ?: base asset) and edits it live: every control commit
applies immediately (applyToSelection → queueModify →
flushUpdates, `llmaterialeditor.cpp:3380`). There is no Apply/OK
in live mode. The outbound payload is a FULL merged override
document per face (asJSON), dirty-flag merged — NOT the compact
`getOverrideLLSD` encoding. Writes fan out to every selected
face. The Object tab is MultipleObjectUpdate UDP — a later
chunk, NOT built here.

This cycle lands the editor STATE MODEL only (resolve / edit /
dirty gate / build document / atomic commit verb). No floater
window, no selection model, no picking exists yet on Linux —
the editor takes `objectId` + `side` as input, and the
selection/picking chunk is a separate prerequisite. Nothing in
this doc invents it.

## 2. The state model (contract)

- `LpMaterialFaceState`: NO_MATERIAL (null/nil id), BLANK
  (the sentinel `968cbad0-4dad-d64e-71b5-72bf13ad051a`),
  BASE_ONLY, OVERRIDE.
- `LpGltfMaterial`: the sDefault values are pinned — base
  colour (1,1,1,1), metallic/roughness 1.0, emissive (0,0,0),
  alpha cutoff 0.5, OPAQUE, single-sided, no textures, identity
  transforms. Texture slots are in
  `LLGLTFMaterial::TextureInfo` order: BASE_COLOR, NORMAL,
  METALLIC_ROUGHNESS, EMISSIVE.
- `LpMaterialOverride`: every field nullable via its `has_*`
  flag; a field without the flag is untouched. An override
  never clears a texture slot — clearing is an edit.
- Resolve order per field: override → base asset → sDefault.
  Factors clamp to [0,1]. Transforms are carried through the
  merge untouched and are never edited.
- `LpMaterialEditorState.editable` is the viewer's
  `setEnableEditing` rule: only BASE_ONLY and OVERRIDE faces
  are editable. NO_MATERIAL and BLANK show the sDefault
  values with every control DISABLED, and any edit applied
  to them is a no-op.
- `LpMaterialEditorState.transparency` is the spinner value
  0..100 derived from `baseColorFactor[3]`:
  alpha = 1 − transparency/100. Transparency shares the
  BASE_COLOR dirty bit — the viewer has no D_TRANSPARENCY
  bit. The C edit carries a `use_percent` flag to tell the
  transparency form (percent) from the RGB form (rgb[0..2]);
  the RGB form never touches the alpha channel.
- `buildOverrideDocument` returns 1 + the full merged
  document only when the state is editable AND dirty; a
  clean state returns 0 and never sends (the viewer's
  `mUnsavedChanges != 0` gate).
- `lp_commit_face_material_edit(object_id, side, material)`
  is the ONE counted session verb (+1 → freeze 306 → 307
  standalone / 316 → 317 standing order, PROPOSED-ONLY):
  queue the face's merged override document and flush it
  immediately, atomically. The `mOverrideInProgress` guard
  lives inside the verb: a second commit while one is in
  flight is refused, and selection updates are dropped
  during a commit. Returns 0 on success, 1 on refusal
  (in flight / invalid update / flush failed / cap absent)
  or until the base exports the ABI (`base_not_linked`).
  The queue is cleared on flush either way — no retry,
  no re-queue (the viewer's rule).
- `LP_MATERIAL_MAX_UPDATES` is 255
  (`LLGLTFMaterialList::MAX_TASK_UPDATES`). The shell never
  observes the queue — the commit flushes immediately — so
  it is a documented constant, not a shell threshold.
- Recorded deviation (design §6): the trunk emits the FULL
  merged display document, so an edit freezes the displayed
  base values for untouched fields into the override;
  whether the viewer's asJSON omits non-overridden fields
  was NOT pinned by the spec-capture, so a presence-aware
  serializer is a queued follow-up, not guessed here.

## 3. Qt 6 consumption (Linux parameters)

- Window: a resizable desktop child window
  (`live_material_editor`), launched from the Build floater's
  Texture tab PBR mode — the same launch point as the viewer.
  Single instance: launching it while open raises the existing
  window instead of opening a second one.
- Keyboard-first: Tab moves between controls in the viewer's
  control order (base colour, transparency, metallic,
  roughness, emissive, normal, double-sided, alpha mode,
  alpha cutoff, texture pickers); Enter commits the focused
  control (which sends immediately — there is no Apply/OK);
  Esc closes the floater (no draft to discard — every commit
  already sent). No mouse-only affordance: every control is
  reachable and committable from the keyboard.
- Controls: colour swatches (RGB, alpha untouched), a
  transparency spinner 0..100, factor sliders/spinners
  0..1 (metallic, roughness, alpha cutoff), an alpha-mode
  combo (OPAQUE / BLEND / MASK), a double-sided checkbox,
  texture pickers per slot (BASE_COLOR, NORMAL,
  METALLIC_ROUGHNESS, EMISSIVE) with a clear action per
  slot. All controls are DISABLED (greyed, unfocusable)
  for NO_MATERIAL and BLANK faces, showing the sDefault
  values. Texture transforms are NOT shown and NOT edited
  (the editor never edits them).
- Live behaviour: each control commit calls
  `lp_material_editor_apply_edit` (local state + dirty bit),
  then `lp_material_editor_build_override_document`, then
  `lp_commit_face_material_edit` for the face — and the same
  document for EVERY selected face (fan-out), once the
  selection model exists. While a commit is in flight the
  editor drops selection updates and refuses a second
  commit (the verb's guard, not the shell's); the shell
  must not queue a second commit behind it.
- Base asset not arrived yet: `resolve` is called with a
  NULL base, the editor shows defaults, and the shell
  re-resolves when the fetch lands.
- XDG config: the editor keeps NO per-account settings
  file of its own (there is nothing to persist — the
  editor is pure state over the face). The floater's
  geometry follows the standard Qt 6 window-geometry
  persistence under `~/.config/linkpoint/`; no new file
  format is introduced by this chunk.
- Status feedback: a failed commit (rc 1) is reported in
  the floater's status line as "edit not applied"
  (in-flight / invalid / flush failed — the verb does not
  distinguish, and the shell must not invent a reason);
  the dirty bits stay set so the user can retry. The
  server echo (inbound 0x4175 / 0x80) is NOT consumed as
  confirmation.

## 4. Test vectors (from MaterialEditorTest 18/18)

V1 no material → NO_MATERIAL, not editable, sDefaults,
build → 0. V2 nil UUID → NO_MATERIAL. V3 blank sentinel →
BLANK, not editable, sentinel recorded as base id. V4
base-only → BASE_ONLY, editable, metallic 0.3, roughness
0.7, base colour (0.2,0.4,0.6,0.8), transparency 20,
base texture present. V5 override merges over base →
OVERRIDE, base colour (1,0,0,1), metallic 0.9, roughness
kept 0.7, base texture kept. V6 override with no base →
OVERRIDE, metallic 0.4, roughness falls back to 1.0.
V7 edit sets the dirty bit + value, original untouched.
V8 edit on non-editable is a no-op (dirty empty, build 0).
V9 transparency round-trip: alpha(75) = 0.25,
transparency(0.25) = 75, 0 → 1, 100 → 0; transparency
edit 25 → alpha 0.75, spinner 25, BASE_COLOR bit only.
V10 base-colour edit keeps alpha 0.8. V11 build returns 0
when clean. V12 build returns the merged doc when dirty
(roughness 0.1, metallic 0.9, base texture). V13 texture
clear removes the slot. V14 texture set adds the slot.
V15 double-sided + alpha mode + cutoff accumulate three
dirty bits. V16 transforms survive the merge (NORMAL
scaleU 2, scaleV 3) through the built document. V17
factors clamp (2 → 1, −1 → 0, cutoff 5 → 1). V18
multiple edits accumulate dirty bits. All 18 are
reproduced in `tools/material_editor_harness.cpp`
(plus the sDefault fill, the sentinel/nil constants,
the dirty-bit helper, the commit verb's honest failure,
and the NULL-argument guards).

## 5. Live legs (not claimed)

- Live editor leg (waits on the `.so` + a live session +
  the Filament 3D view + the selection model): resolve
  shows the merged values for a rezzed prim's face, a live
  edit sends on every control commit with no Apply/OK, the
  merged override document arrives at the region's
  ModifyMaterialParams cap, and a second commit while one
  is in flight is refused by the guard. ModifyMaterialParams
  support on the local OpenSim is unknown — the live leg
  first probes the cap's presence.
- The server echo (0x4175 / 0x80) arriving after a commit
  is observed, not consumed as confirmation.

## 6. What is NOT this cycle

- Qt 6 build (no Qt 6 on VM — the floater window, control
  layout and keyboard map above are specified, not built).
- Base `.so` link (no C ABI export yet — the header remains
  a documented target contract; this section adds +1
  counted session verb, the freeze moves 306 → 307
  standalone / 316 → 317 standing order, PROPOSED-ONLY
  until the C-ABI claim freezes it; the pure helpers are
  computed for real by the stub).
- No selection / picking model, no Build floater, no
  Object-tab MultipleObjectUpdate, no presence-aware
  serializer (queued follow-up), no live OpenSim proof.
- `animesh_harness.cpp` still has NO CMake target
  (pre-existing since cycle 2, not fixed here).
