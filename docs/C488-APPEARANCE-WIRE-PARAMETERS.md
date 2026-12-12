# C488 — Appearance wire / legacy bake / AvatarAppearance decode (Linux)

Mirror cycle 488. Target: Android PR #148 "Fix appearance
wire encoding, legacy bake sync, and AvatarAppearance
decoding", merge `f512f59a0fde9764a4469a9d38d883051d80bdbd`,
8 files +556/−69 (ViewerSession/Circuit/Messages/
AvatarAppearance/VisualParams + 3 tests), read exact via
PAT API (`gh.py GET pulls/148` + `/files`, GH_LIMIT=1000000).
Verified-already check first: Linux had wearables/COF
(c422/c423/c449/c476), SSA shape save (c479), shape editor
(c486) — but zero hits for baked-index map, size estimate,
zero-coded flag, request-once gate, cached-bake merge, or
AttachmentBlock decode. This lands only that delta.

Contract: `include/linkpoint_linux/AppearanceWire.h`
(Qt-free, D-C488-1..7), C ABI `lp_c488_appwire_*` in
`linkpoint_base.h` + labelled stub, harness
`tools/appearance_wire_harness.cpp`.

- D-C488-1: EBakedTextureIndex 0..10 → TE slots
  8,9,10,11,19,20,40,41,42,43,44; out-of-range = none.
  Unset = NULL UUID or IMG_DEFAULT_AVATAR
  `c228d1cf-4b5d-4ba8-84f4-899a0796aa97`.
- D-C488-2: DEFAULT_AVATAR_SIZE (0.45,0.6,1.75);
  estimate from IDX_HEIGHT=25: z=1.10+(byte/255)*1.30,
  absent/short params → default.
- D-C488-3: Outgoing.zeroCoded (default false);
  AgentSetAppearance (Low 84) reliable + zeroCoded.
  Client never sends simulator-only AgentWearablesUpdate
  (Low 382, mock builder capped 255); worn transmit is
  AgentIsNowWearing (383) only.
- D-C488-4: AgentWearablesRequest once-gate (atomic CAS,
  only while unsynced; reset on logout/reset) across
  enter/movement-complete/foreground paths.
- D-C488-5: AgentCachedTextureResponse (Low 385) merge:
  self/NULL agent only, NULL/unset preserves known bake,
  waiter completes else triggers AgentSetAppearance;
  entry guard ≥17 B, hostName str1 optional. No-SSA-cap
  wearables update → syncAppearanceToGrid.
- D-C488-6: shared sendAgentSetAppearance plan: params
  explicit>existing>default, TE bytes reused iff no new
  cached bake, cached faces fill unset slots only
  (white/1/1/0), WearableData hashes sorted by index;
  rebake shortcut when worn empty and (no forced or no
  upload cap).
- D-C488-7: AvatarAppearance (Low 158) decode guards:
  VisualParam clamped to remaining, AppearanceData 9 B,
  AppearanceHover 12 B, AttachmentBlock 17 B (UUID+u8),
  first data/hover wins, truncated tails break.

Defects not copied: two avatar-size truths (linear estimate
vs computeAvatarSize); sim-only 382 builder guarded by
comment only; hostName runCatching can misalign later
entries; request latch never re-arms on lost request;
waiter-less cached response re-sends appearance each time;
TE rebuild resets filled-face attrs; attachment point raw
u8 unchecked; PR body overclaims WearableData/385 as new
(both pre-existed).

Linux parameters: std::atomic gate, value/map types, no
coroutines; Qt6 circuit/QObject wiring and base linux .so
remain PENDING — contract-only, labelled honestly. No
socket tests; OpenSim 9000 not needed for this chunk.
