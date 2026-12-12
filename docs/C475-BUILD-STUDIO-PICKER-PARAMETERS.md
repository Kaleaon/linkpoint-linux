# C475 — Build Studio inventory asset picker + batch PBR (PR #306)

Android origin: merge `4fba852fbf97b1c7f738f32adf3ff05a16d25a43`,
head `5e74083e2606e825624dbb9258cdb1cc64404540`, base
`c33aa3bd95d2e77b53967e9842694b5d6cfec808`, 8 files +1501/-175,
read exact via PAT route (gh.py GET pulls/306 + compare,
GH_LIMIT=1000000, uppercase). Title: "Add Build Studio inventory
asset picker and transactional batch PBR commits".

Linux translation (never Compose): Qt-free contract in
`include/linkpoint_linux/BuildStudioPicker.h` (D-C475-1..6),
C475 C ABI + stub, `tools/build_studio_picker_harness.cpp`.

- D-C475-1: `resolvedFaceCount` — decoded mesh > sculpt 1 >
  mesh inferred (materialIds / explicit faces, else 8) >
  PrimVolume faces ≥1. Face chips `0 until faceCount`.
  Linux: QToolButton face row in Build QDockWidget, AT-SPI.
- D-C475-2: target/inspection face resolution with clamping,
  "All Faces (N faces)" label, typed `BuildStudioStatus`
  banner (error vs primary container), strict Legacy UUID
  validation blocking Apply with inline error.
- D-C475-3: picker logic — texture 0 / material 57, default
  system folder else root, AT_LINK unwrap, NIL unpickable,
  browse vs loaded-only global search, display names
  ("Blank Texture"), cycle-safe breadcrumbs, auto-fetch
  unloaded/refresh. Linux: modal resizable QDialog,
  QTreeView/QListView, breadcrumb buttons, Esc/Enter.
- D-C475-4: `commitFacesMaterialEdit` — distinct non-negative
  sides, in-flight guard, queue all, exactly one
  ModifyMaterialParams flush; single-face delegates.
- D-C475-5: snapshot/rollback of editorState on failure;
  Browse + name chip + collapsible Manual UUID on Legacy,
  PBR Base, and four PBR texture slots; picking a Base
  Material applies immediately and unlocks overrides.
- D-C475-6: defects not copied — non-canonical UUID forms,
  partial-queue flush (flagged), local-only rollback,
  loaded-only search, first-match nondeterminism, clamped
  face index. See header for each.

Credits: cycle-461 InventoryStreaming, cycle-463
ShoppingSheets, cycle-473 InventoryTabs, material editor
harness — none duplicated. Base untouched (U-67).

PENDING (honest, not faked): Qt6 build (absent on VM) +
QDialog picker / Build QDockWidget wiring (no Build Studio
surface in src/), base .so link, live ModifyMaterialParams
batch leg. Contract-only.
