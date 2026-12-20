# C835 — Experiences permission / notice / list policy (Linux parameters)

Origin: newest Android `54183e81..7a707b94` is CI reliability only
(reusable-verify, macrobenchmark baseline, merged-branch pruning + tests);
newest Apple `e04c31d4..dd0998e0` (s1663) is a plural-specifier test plus
Picker baseline. Neither carries a product contract. Fallback is the queued
Experiences facet: Android `ExperienceProtocol.kt` (verified at `7a707b94`)
parses `ExperiencePermissionRequest` / `ExperienceMessage` events and the
`AgentExperiences` / `RegionExperiences` / `GetExperienceInfo` /
`FindExperienceByName` capabilities. Linux had no Experiences policy.

Linux translation (Qt6 desktop, mouse+keyboard, multi-window, Filament
Vulkan over base linuxX64/linuxArm64 C ABI): the permission prompt and
Experiences manager mount under the stable unlocalized objectName
`experiences_dialog` with AT-SPI labels; no Compose/SwiftUI surface is
copied, and no protocol behaviour is invented.

- D-C835-1: a permission prompt exists only with a valid non-nil experience
  UUID (trimmed, canonical 8-4-4-4-12 hex; nil/malformed/blank → no prompt,
  never a default). Display fields are the first non-blank trimmed alias,
  else empty.
- D-C835-2: an `ExperienceMessage` with a blank message is dropped; modal is
  true only for boolean true or a nonzero number, anything else false.
- D-C835-3: UUID lists dedupe in first-seen order with nil/malformed
  filtered. Decision keys ALLOW→`allowed`, BLOCK→`blocked`, IGNORE→no
  server write (local dismiss); management FORGET→`forget`. Region payload
  keys `trusted`/`allowed`/`blocked`.
- D-C835-4: `GetExperienceInfo` repeats `experience_id` for unique non-nil
  ids (`?`/`&` separator; empty set leaves the cap URL unchanged).
  `FindExperienceByName` clamps page ≥ 1 and page_size 1..100 (defaults
  1/20), trims and URL-encodes the query with URLEncoder rules. Counters;
  teardown refuses further prompt/notice.

Policy: `include/linkpoint_linux/ExperiencesPolicy.h`; ABI+stub
`lp_c835_experiences_*`. Qt6/moc dialog mount + base `.so` feed U-66
pending; arm64 CI pending; #776 untouched. Verified LIGHT only (disk barely
above 55 GB floor): strict ASan/UBSan replica + stub syntax;
build_manifest deferred (c798–c835 catch-up queued).
