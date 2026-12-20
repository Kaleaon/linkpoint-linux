# C828 — AO drawer/settings UI parameters (Linux)

Origin: Apple `887666d3..ae0422aa` (s1654 AO drawer/settings
UI, the queued AO controller/UI facet, mirroring Android
WorldAoDrawer). Android `60d6af71..dfd492b7` is merge PR
#2291 (queryJob race, Android-internal, no Linux facet).
Linux gap: c825/c826 model+codec only. Policy:
`include/linkpoint_linux/AoDrawerUiPolicy.h`, D-C828-1..4.

## Linux parameters (translation, not copy)

- Qt6 desktop, mouse+keyboard, resizable multi-window AO
  drawer (combo/check/spin controls, focus order = visual
  order); Filament on Vulkan over the linkpoint-base
  linuxX64/linuxArm64 C ABI. Click/Enter-to-play, not tap.
  Stable unlocalized objectNames; status not a live region.
- D-C828-1: three-mode sit selector (Off/Smart/Always,
  resolved mode) + summary key replaces the legacy
  override-sits switch; legacy flag syncs true only for
  Always; edits reevaluate. Yield-to-HUD and
  mouselook-stand-disable are persisted toggles, default
  false, no faked HUD/mouselook source. No active set or
  no field present = whole no-op, no write/reevaluate.
- D-C828-2: per-slot cycle/shuffle toggles; interval
  stepper visible iff cycle enabled. Sheet clamp 5–180 s
  step 5 is UI-only — codec still accepts 5–600 s, and
  displaying a >180 s config shows 180 without rewriting
  it until edited. STAND edit mirrors legacy stand fields.
  Unknown slot invalid.
- D-C828-3: transport prev/next enabled iff AO enabled
  and detected slot has >1 animation; shuffle-aware step
  within detected slot. Click-to-play only when enabled,
  row slot == resolved slot, asset id non-blank; never
  forces a slot switch. Playing marker on playing asset.
- D-C828-4: 16 new `shell.ao.*` keys x11 KEY-only sorted;
  `play_anim` exactly one `%1$s`, name verbatim
  single-pass. Missing locale shows the KEY, never
  English. Counters edits/noops/steps/selects;
  teardown refuses further edits.

## Verification / pending

Light only (disk 56G, barely above the 55G floor): strict
`-Werror` ASan+UBSan policy replica and `g++ -fsyntax-only`
on the stub TU. Full ctest and build-manifest/count bump
deferred (README stays c797 328/76100; c798-c828 manifest
catch-up queued). Qt6/moc AO-drawer mount + base `.so`
feed (U-66) pending; arm64 CI pending; #776 untouched.
Queued: AO rename/11 slots, controller runtime,
voice-radar, Experiences, object-detail, NoCapability,
GGX, MCP l10n/modal, chat-translation, EEP gate.
