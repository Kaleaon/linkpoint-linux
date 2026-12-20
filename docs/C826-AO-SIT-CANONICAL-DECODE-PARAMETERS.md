# C826 — AO sit-mode canonical decode parameters (Linux)

Origin: newest Apple `f908743c..02d10712` = 1c/3f
(`02d10712` canonicalize AO sit mode on codec decode, fixing
simulator round-trip failures on `eddad618`); newest Android
`f6aba4f1..60d6af71` = 1c/12f cache plurals (queued, not this
chunk). Linux defect grep-verified: c825
`AoPerSlotConfigPolicy::decodeSet` stored the parsed mode as
explicit for OFF/ALWAYS too, so a legacy set (absent explicit
mode) never round-tripped identically. Policy:
`include/linkpoint_linux/AoPerSlotConfigPolicy.h` (existing
policy fixed in place, no duplicate codec), decisions
D-C826-1..4 in its header.

## Linux parameters (translation, not copy)

- Qt6 desktop, mouse+keyboard, resizable multi-window AO
  drawer; Filament on Vulkan over the linkpoint-base
  linuxX64/linuxArm64 C ABI. Codec text persists in the
  per-account `ao.conf`, byte-compatible with Android/Apple.
  Stable unlocalized objectNames unchanged; status is not a
  live region.
- D-C826-1: decode canonicalizes — OFF/ALWAYS are exactly
  what the legacy `overrideSits` boolean derives, so they
  decode to absent explicit mode; only SMART (not derivable
  from the boolean) stays explicit.
- D-C826-2: resolved mode and `overrideSits` are unchanged in
  every case; explicit OFF/ALWAYS sets canonicalize to the
  legacy form on decode; legacy sets round-trip identically
  for both boolean values; SMART round-trips explicit.
- D-C826-3: wire format unchanged — encode still writes the
  resolved mode key plus the legacy flag; unknown sit-mode
  text still falls back to the legacy flag, then
  canonicalizes the same way.
- D-C826-4: consumer unchanged (objectNames, counters,
  teardown refuse-after-teardown as c825).

## Verification / pending

Light only (disk 56G, barely above the 55G floor): strict
`-Werror` ASan+UBSan policy replica and `g++ -fsyntax-only`
on the stub TU. Full ctest and the build-manifest/count
bump are deferred (README stays c797 328/76100; c798-c826
manifest catch-up queued). Qt6/moc AO-drawer mount + base
`.so` feed (U-66) pending; arm64 CI pending; #776
untouched. Queued: cache plurals `60d6af71`, AO controller/UI
17x11/rename, voice-radar, Experiences, object-detail,
NoCapability, GGX, MCP l10n/modal.
