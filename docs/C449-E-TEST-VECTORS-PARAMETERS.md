# C449 — sub-chunk E test vectors (Android 5959400e)

Mirror cycle 449 (Dec 11, 2026). Target: Android commit
`5959400e1f409846bf418f3b11eb1c38b9743f84` sub-chunk E,
tests only, 11 files +1076/-0, read exact via PAT route
(gh.py GET, GH_LIMIT=1000000, uppercase).

Linux translation: C++ + Qt 6 / Filament Vulkan shell has
no Qt surface in `src/` for these behaviours yet, so this
is a pure C ABI contract in `include/linkpoint_base.h`
computed FOR REAL by `tools/linkpoint_base_stub.cpp`,
checked by `tools/e_test_vectors_harness.cpp` (366
checks). Contract-only, honestly labelled. Cycles
445–448 deltas are NOT re-mirrored; where they already
landed a function (Prefs scope/URL, RecentTeleportCodec,
TeleportHistoryFilter, InventoryActionLogic labels/tap),
this cycle pins the exact E fixture against it.

## Vectors landed

- **OutfitWearablesAndAttachmentTest +606**:
  AgentWearablesUpdate (serial 4, Shape 0 / Skin 1 /
  Undershirt 10 → worn size 3); wearOutfitFolder
  replace=true detaches COF attachment via unwrapped
  target only (no detach for COF wearables), rezzes
  outfit ring via unwrapped target at attach point
  0x80, AgentIsNowWearing preserves Shape+Skin, drops
  Undershirt, adds Tattoo 14; linked body-part takeoff
  blocked, linked Tattoo takeoff routes via
  AgentIsNowWearing leaving {Shape, Skin};
  saveCurrentOutfitAs links unwrapped targets, never
  COF link ids (no link-to-link).
- **Mesh decoder**: corrupt triangle (vertex 99) dropped
  whole, intact (0,1,2) unshifted; U16 normals
  unit-normalized; malformed alt_inverse_bind_matrix
  (3 floats) drops only the alt array, core MeshSkin
  retained, altInverseBind null.
- **HudLayout.pick**: zero-scale prim never hits;
  malformed face (corrupt first triangle, UV array
  shorter than vertex count) still hits on intact
  triangle.
- **SceneStore/WorldPicker**: KillObject root cleans
  multi-hop descendants from spatial index + animesh
  set; posed bone-anchored attachment pickable via
  transformProvider above avatar OBB; mouselook
  ignoreLocalId=avatar skips own attachments; rigged
  mesh picks on posed geometry regardless of 0.01
  prim scale.
- **McpServerAndPolicyTest +155 (residual; core
  credited c445)**: REMOTE_PUBLIC allowlisted tunnel
  Host 200 + public mcpUrl, unlisted 403; 5 bad Bearer
  401 each then 429 even for valid token, +65 s past
  60 s lockout → 200; ws:// public relay, metadata
  169.254.169.254, and wss userinfo URLs Invalid;
  public endpoint normalized with `/mcp`; relay ping →
  pong, bad envelope Rejected with bridge untouched,
  good envelope → `mcp_response` + correlationId, one
  bridge execution; FULL_APP_TEST ALLOWs
  navigate/manage/run-suite, rez_prim/rename_object
  floor-clamped ASK; audit `password=[REDACTED]`;
  image result = text + image content blocks.
- **McpInternetAndBridgeTest +117**: legacy
  `mcp_lan_enabled=true` migrates to LAN;
  INTERNET_RELAY clears lan flag, REMOTE_PUBLIC sets
  it; endpoint URLs trimmed on store; McpCatalog 13
  tools + 3 resources.
- **FilamentAtmosphereMaterialsTest +52**:
  weather_precip flipUV false, vertex reads
  material.uv0/uv1, dropActive both stages; all-.mat
  vertex scan rejects 8 fragment-only helpers; both
  stages reject 47 GLSL ES reserved keywords; comments
  stripped, word boundaries honoured (dropActive
  passes).
- **InventoryActionLogicTest +49**: Link / Folder link
  / Material labels; loaded notecard link → "Notecard
  link", unloaded cloth link → "Clothing link" +
  wearable, notecard link not wearable; primary tap
  notecard-reader vs action-sheet for unresolved
  texture link.
- **TeleportCrystalHeroTest +47**: banner hidden for
  null and SILENT_LOCAL/INITIATING, shown for
  SILENT_LOCAL/FAILED and BANNER_REMOTE; reduced-motion
  enter/exit None, else animated; source markers
  (AnimatedVisibility, slideInVertically, fadeOut,
  LinkpointLogo, teleport_banner_pyramid_logo,
  SearchableTeleportHistoryDropdown,
  teleport_banner_history_toggle/search) pinned in the
  string table.
- **TeleportSessionLifecycleTest +25 /
  MobileDailyDriverTest +17**: mergeRecent dedupes
  nearby Ahern spot, keeps sky platform (z 450),
  newest-first; filter blank/region/"ahern 450"/
  "64/96/25"/nonexistent; RecentTeleportCodec
  round-trips `Ahern | Hub` and `Sandbox \ Plaza`,
  dedupes nearby, sorts newest first.
- **DeclutterUiContractTest +1**: World Tools drawer
  searchable recent-teleport dropdown markers
  (world_tools_teleport_history_trigger/search) pinned.

## Decisions

- D-C449-1: SessionTest +2 / SocialTest +5 are
  real-socket (FakeSim DatagramSocket, packets list,
  teleportHistory recentLocations / teleportToHistoryEntry
  over a live circuit) — EXCLUDED, pending only, never
  run as socket tests here.
- D-C449-2: no Qt/socket/session/HTTP/browser verb
  declared; contract labelled, Qt wiring catch-up.
- D-C449-3: UUIDs in the outfit fixture are modelled as
  caller id tokens (suffixes); unwrap semantics are the
  contract, not UUID parsing.
- D-C449-4: .mat scans are pure string scanners in the
  stub (comment strip + word boundary + call check);
  scanning the repo's materials/ tree is Qt/build
  wiring catch-up.
- Alignment (cycle 451, superseded): the
  audit-redaction form above is the canonical
  `password=[REDACTED]` — Android ffc5db73 harmonized
  both MCP sides to the house form (the earlier
  star-mask/angle-bracket split was a
  display-redaction artifact); see
  docs/C451-BUILD-MANIFEST-PARAMETERS.md.

## Pending / catch-up

Qt 6 build (absent on VM); base .so link (no C ABI
export yet); Qt outfit/HUD/picker/MCP/inventory/banner
wiring; live wear-outfit, HUD/rigged pick, MCP
auth/relay legs; Session/Social real-socket vectors
(D-C449-1). Base untouched (U-67).
