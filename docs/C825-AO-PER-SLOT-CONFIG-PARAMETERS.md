# C825 — AO per-slot config / sit mode / codec parameters (Linux)

Origin: newest Android `5176cc1e..f6aba4f1` = 2c/5f
benchmark-only (`e5ddcc0a` FrameTimingBenchmark + merge, no
Linux facet); newest Apple `d0a60766..eddad618` = 2c/9f
(`625628ae` cache bucket/size = Linux c824 duplicate;
`eddad618` AO per-slot config, sit mode, codec extension —
Android `88a4220f` Firestorm-parity facet, genuine). Linux
gap grep-verified: c339 legacy AO only, no `AoSlotConfig` /
`slotcfg` / `yieldToHudAo` / `SitOverride` contract. Policy:
`include/linkpoint_linux/AoPerSlotConfigPolicy.h`, decisions
D-C825-1..4 in its header.

## Linux parameters (translation, not copy)

- Qt6 desktop, mouse+keyboard, resizable multi-window AO
  drawer (c339); Filament on Vulkan over the linkpoint-base
  linuxX64/linuxArm64 C ABI. Stable unlocalized objectNames
  `ao_drawer_dialog`, `ao_slot_config_status`,
  `ao_sit_override_mode`; status is not a live region.
- Per-slot config for the 13 c339 slots (no FALL/TYPING):
  cycle on/off, shuffle, interval default 30 s clamped
  5..600 on read/write. STAND without an explicit config
  derives cycle-on from legacy stand fields; other slots
  default cycle-off. Writing STAND mirrors interval+shuffle
  into the legacy fields.
- Sit override OFF/SMART/ALWAYS: explicit wins, absent
  derives from legacy `overrideSits`; SMART keeps the legacy
  flag false. `yieldToHudAo` + `mouselookStandDisable`
  persisted, default false. Animation reorder out-of-range
  or same-index is a whole no-op.
- Codec (per-account `ao.conf`, D-D261-L6, byte-compatible
  Android/Apple): set line gains trailing
  `|<yieldToHudAo>|<mouselookStandDisable>|<SITMODE>`;
  explicit configs emit `slotcfg|<id>|<SLOT>|<cycle>|
  <randomize>|<seconds>` in slot-enum order. Legacy 5-field
  lines decode with legacy defaults; unknown sit mode falls
  back to the legacy flag; slotcfg for unknown set/slot or
  with a non-boolean is skipped whole; unparsable seconds
  become 30 then clamp. Escaping c339 verbatim.

## Verification / pending

Light only (disk 56G, barely above the 55G floor): strict
`-Werror` ASan+UBSan policy replica and `g++ -fsyntax-only`
on the stub TU. Full ctest and the build-manifest/count
bump are deferred (README stays c797 328/76100; c798-c825
manifest catch-up queued). Qt6/moc AO-drawer mount + base
`.so` feed (U-66) pending; arm64 CI pending; #776
untouched. Queued: AO controller per-slot cycling /
mouselook / smart-sit runtime + drawer UI 17x11 + set
rename, voice-radar, BoM skirt drain, plurals call-site
atomicity, picker-starvation/calendar facets (`5176cc1e`).
