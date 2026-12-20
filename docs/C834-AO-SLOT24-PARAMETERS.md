# C834 — AO 24-slot catalogue / detect / fallback (Linux parameters)

Origin: Apple `28ca9a9e..c2262aeb` (s1661) aligns 9 stale tests with
c829–c832, sorts the autopilot catalog, and allowlists lint passthroughs —
no new product contract in the delta itself. The contract those tests align
to is the genuine Linux gap: the c829 trunk AO grew 13 → 24 slots
(`ClientAo.swift` at c2262aeb), while the Linux D261 ABI still carries 13
slots (`LP_D261_AO_SLOT_COUNT`) and seated-first detection. This cycle lands
the 24-slot contract shell-side alongside D261; D261 counts arrays/ABI are
not mutated — migration rides the base `.so` U-66 feed (queued).

Linux translation (Qt6 desktop, mouse+keyboard, multi-window, Filament
Vulkan over base linuxX64/linuxArm64 C ABI): the AO drawer lists slots under
the stable unlocalized objectName `ao_slot_list` with AT-SPI labels; no
SwiftUI/Compose surface is copied.

- D-C834-1: 24 slots in trunk order (STAND … TYPING, incl. FLY_SLOW,
  PRE_JUMP, FALL, LAND, SOFT_LAND, CROUCH_WALK, SWIM_*) with long/short
  labels verbatim. `fromKey` trims, matches case-insensitively, and
  blank/unknown resolves to no slot, never a default.
- D-C834-2: detect precedence verbatim — ground-sit → sit → swim
  (up/down/move/idle) → flying (up/down/slow/move/hover) → fall → pre-jump
  → jump (flag or up>0) → soft-land → land → crouch-walk (flag, or
  crouching/up<0 while moving) → crouch → run/walk → turn → stand. Typing
  and mouselook never select a slot alone; flags with no live Linux source
  default false, never faked.
- D-C834-3: fallback by occupancy mask — direct candidates win; else
  RUN→WALK, CROUCH_WALK→CROUCH, FLY_UP/FLY_DOWN/FLY_SLOW→FLY else HOVER,
  HOVER→FLY, SWIM_FORWARD→SWIM_IDLE, SWIM_UP/SWIM_DOWN→SWIM_FORWARD else
  SWIM_IDLE, SOFT_LAND→LAND, PRE_JUMP→JUMP, TURN_*→STAND; empty/no
  fallback returns the detected slot with no candidates. The resolved slot
  owns cycle config and selection index.
- D-C834-4: counters detects/resolves/refusals; teardown refuses further
  detect/resolve.

Policy: `include/linkpoint_linux/AoSlot24Policy.h`; ABI+stub
`lp_c834_aoslot24_*`. Qt6/moc AO-drawer mount + base `.so` feed U-66
pending; arm64 CI pending; #776 untouched. Verified LIGHT only (disk barely
above 55 GB floor): strict ASan/UBSan replica + stub syntax;
build_manifest deferred (c798–c834 catch-up queued).
