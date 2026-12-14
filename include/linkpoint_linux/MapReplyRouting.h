/* Mirror cycle 563: Android PR #579 "Fix 4 broken main unit
 * tests and stabilize flaky core inventory test". Qt-free
 * exact contract, Linux desktop (C++ + Qt6, Filament/Vulkan).
 * Android origin: merge 38d0bdcff8ea3e8409a2938a19d93619e3cd9f92,
 * head f85278798dfa29ee6f42918aec0ee27c9db5875c, base
 * e00c5c5b5cd744d1fb92a841f964a781e8c071d5, 6 files +78/-33,
 * read exact via PAT gh.py pulls/579 + files?per_page=100,
 * GH_LIMIT=1000000, uppercase. Despite the test-fix title the
 * merge carries one substantive session contract (ViewerSession
 * map-reply routing) plus a diagnostic-locale rule; those are
 * mirrored, test-only churn is pinned as guardrails only.
 * Credits c433 MapSearchTeleport (map blocks, teleport waiter,
 * search), c562/c561 contract pattern. Qt6 wiring + base linux
 * .so U-66 pending, contract-only labelled. Camera-bookmark
 * and Linux #549 (c557) still owed separately.
 *
 * D-C563-1: searchActive, not searchCompleted. When a
 * MapBlockReply arrives while a region-name search is active
 * (activeRegionSearch != null at packet entry), the reply is
 * consumed by the search accumulation whether or not it
 * completes the search on this packet. The pre-#579 code only
 * suppressed the teleport waiter when the search COMPLETED on
 * that packet (searchCompletedThisPacket), so an empty reply
 * mid-search fell through and completed a concurrent teleport
 * lookup with the empty/sentinel block list -- teleport then
 * failed spuriously. Linux: session layer holds search state
 * under one mutex (QMutex); routing decision is this pure
 * function, GUI thread only observes results via queued
 * signals, never re-derives routing in the map QDialog.
 * D-C563-2: sentinel / empty definitions exact. Canonical
 * sentinel = any block with x==0 && y==0 && name.isBlank()
 * (whitespace-only counts blank). Empty-reply sentinel =
 * blocks.isEmpty() AND monotonicClock() >=
 * mapBlockRequestActiveUntilMs (at-or-after, monotonic clock,
 * never wall clock). Either marks end-of-results ONLY when no
 * search is active (D-C563-1).
 * D-C563-3: teleport waiter completion exact. Complete iff
 * target==null (any reply) OR a block name equals target
 * ignore-case OR sentinelForTeleport, where
 * sentinelForTeleport = !searchActive &&
 * (canonicalSentinel || emptyReplyWithoutMapBlocks). A reply
 * naming a different region, mid-search, completes nothing.
 * Worked vector (Android test): search "Ahern" in flight,
 * teleport "TargetSim" concurrent, empty reply first ->
 * teleport NOT completed; TargetSim block next -> teleport
 * proceeds (exactly one TeleportRequest); Ahern block +
 * sentinel last -> search returns ["Ahern"].
 * D-C563-4: search accumulation unchanged. Blocks append to
 * the active search keyed as before; on completion results
 * are sortRegionSearchResults(results, query) snapshot,
 * activeRegionSearch cleared BEFORE done completes, all under
 * mapSearchLock. Linux hardening: completion snapshot is
 * immutable (shared_ptr<const ...>) so Qt model reset never
 * races a late packet; a second search replaces, never merges
 * into, the previous accumulation.
 * D-C563-5: diagnostic numbers are Locale.ROOT. The 8 mesh
 * bug-report formats (Scale %.3f x/y/z, Bind-Shape Det %.3f,
 * revNormals %.1f%%, invUVs %.1f%%, UV %.2f x4) use
 * Locale.ROOT, and the UI guardrail now bans hardcoded
 * Locale.US anywhere in viewer/ui with NO line-number
 * allowlist: user-facing text uses LocaleFormatters, ASCII
 * protocol/diagnostic formatting uses Locale.ROOT. Linux:
 * diagnostics format with QLocale::c() / "C" locale snprintf
 * (decimal point always '.', regardless of LC_NUMERIC /
 * XDG locale), user-facing strings via tr() + QLocale();
 * never ambient-locale formatting in bug reports, logs, or
 * wire-adjacent text. Formats pinned below.
 * D-C563-6: source-set guardrail exact. Compiled trees are
 * <module>/src/(main|test|testFixtures)/(kotlin|java)/ for
 * any module, plus core/src/liveTest/(kotlin|java)/ ONLY --
 * liveTest in any other module is stray. Linux analogue:
 * harness sources live in tools harness sources with a CMake
 * target (build_manifest pins); a stray .cpp outside src/ or
 * tools/ fails the manifest, no per-file allowlist.
 * D-C563-7: deterministic observation (flaky-test fix).
 * Collector launched Unconfined + UNDISPATCHED so it observes
 * from before the mutation; await observedVersions ending at
 * merged version 9; assert monotonic non-oscillating
 * progression (sorted == observed, last == 9). Linux: connect
 * Qt signals (DirectConnection in tests) BEFORE issuing the
 * action, assert monotonic model versions, never sleep-poll;
 * QSignalSpy wait is bounded and condition-based.
 * D-C563-8: defects not copied. (a) searchCompletedThisPacket
 * fall-through (the bug itself); (b) brittle hardcoded line
 * range allowlist 2081..2115 (drifted, removed); (c)
 * Locale.US in diagnostics (implies en-US user locale);
 * (d) generic liveTest regex admitting any module; (e)
 * Dispatchers.Default collector race + signal-then-await
 * ordering; (f) PR-body items with no merge diff (world-tool
 * classification, prefs registry) are NOT mirrored from body
 * text alone -- merge diff governs.
 */
#pragma once
#include <algorithm>
#include <cctype>
#include <cstdint>
#include <string>
#include <vector>

namespace linkpoint::mapreply {

inline constexpr int kPr = 579;
inline constexpr int kCycle = 563;
inline constexpr int kFiles = 6;
inline constexpr int kAdditions = 78;
inline constexpr int kDeletions = 33;
inline constexpr int kLocaleRootFormats = 8;
inline constexpr int kMergedVersionVector = 9;

struct Block {
  int x = 0;
  int y = 0;
  std::string name;
};

inline bool isBlank(const std::string& s) {
  return std::all_of(s.begin(), s.end(), [](unsigned char c) {
    return std::isspace(c) != 0;
  });
}

/* D-C563-2 */
inline bool canonicalSentinel(const std::vector<Block>& blocks) {
  for (const auto& b : blocks)
    if (b.x == 0 && b.y == 0 && isBlank(b.name)) return true;
  return false;
}
inline bool emptyReplySentinel(const std::vector<Block>& blocks,
                               std::int64_t monotonicMs,
                               std::int64_t activeUntilMs) {
  return blocks.empty() && monotonicMs >= activeUntilMs;
}

/* D-C563-1/3: the routing decision, exactly as patched. */
struct RouteInput {
  bool searchActive = false;      /* activeRegionSearch != null */
  bool hasWaiter = true;          /* teleport mapReply waiter */
  bool targetNull = false;
  std::string target;             /* teleport target region */
  std::vector<Block> blocks;
  std::int64_t monotonicMs = 0;
  std::int64_t activeUntilMs = 0;
};
inline bool equalsIgnoreCase(const std::string& a,
                             const std::string& b) {
  if (a.size() != b.size()) return false;
  for (std::size_t i = 0; i < a.size(); ++i)
    if (std::tolower((unsigned char)a[i]) !=
        std::tolower((unsigned char)b[i]))
      return false;
  return true;
}
inline bool sentinelForTeleport(const RouteInput& in) {
  return !in.searchActive &&
         (canonicalSentinel(in.blocks) ||
          emptyReplySentinel(in.blocks, in.monotonicMs,
                             in.activeUntilMs));
}
inline bool completeTeleportWaiter(const RouteInput& in) {
  if (!in.hasWaiter) return false;
  bool matched = false;
  if (!in.targetNull)
    for (const auto& b : in.blocks)
      if (equalsIgnoreCase(b.name, in.target)) matched = true;
  return in.targetNull || matched || sentinelForTeleport(in);
}
/* Pre-#579 behaviour, for regression pinning only. */
inline bool legacyCompleteTeleportWaiter(
    const RouteInput& in, bool searchCompletedThisPacket) {
  if (!in.hasWaiter) return false;
  bool matched = false;
  if (!in.targetNull)
    for (const auto& b : in.blocks)
      if (equalsIgnoreCase(b.name, in.target)) matched = true;
  bool sentinel = !searchCompletedThisPacket &&
                  (canonicalSentinel(in.blocks) ||
                   emptyReplySentinel(in.blocks, in.monotonicMs,
                                      in.activeUntilMs));
  return in.targetNull || matched || sentinel;
}

/* D-C563-5: diagnostic format table (Locale.ROOT / "C"). */
enum class DiagField {
  ScaleX, ScaleY, ScaleZ, BindShapeDet,
  RevNormalsPct, InvUvsPct, UvMin0, UvMin1, UvMax0, UvMax1
};
inline const char* diagFormat(DiagField f) {
  switch (f) {
    case DiagField::ScaleX: case DiagField::ScaleY:
    case DiagField::ScaleZ: case DiagField::BindShapeDet:
      return "%.3f";
    case DiagField::RevNormalsPct: case DiagField::InvUvsPct:
      return "%.1f%%";
    default: return "%.2f";
  }
}
enum class NumberKind { UserFacing, Diagnostic, Protocol };
inline const char* numberLocale(NumberKind k) {
  /* Never "Locale.US" / ambient LC_NUMERIC. */
  return k == NumberKind::UserFacing ? "QLocale(user)"
                                     : "QLocale::c()/Locale.ROOT";
}
inline bool localeUsAllowedAnywhere() { return false; }
inline bool lineRangeAllowlistAllowed() { return false; }

/* D-C563-6: source-set classification. */
inline bool inCompiledTree(const std::string& rel) {
  auto has = [&](const std::string& s) {
    return rel.rfind(s, 0) == 0 ||
           rel.find("/" + s) != std::string::npos;
  };
  bool lang = has("src/main/kotlin/") || has("src/main/java/") ||
              has("src/test/kotlin/") || has("src/test/java/") ||
              has("src/testFixtures/kotlin/") ||
              has("src/testFixtures/java/");
  if (lang) return true;
  return rel.rfind("core/src/liveTest/kotlin/", 0) == 0 ||
         rel.rfind("core/src/liveTest/java/", 0) == 0;
}

/* D-C563-7: monotonic observation vector. */
inline bool monotonicEndingAt(const std::vector<int>& v, int end) {
  if (v.empty() || v.back() != end) return false;
  return std::is_sorted(v.begin(), v.end());
}
inline bool collectorMustPrecedeAction() { return true; }

inline bool planOk(bool a, bool b, bool c, bool d, bool e,
                   bool f, bool g, bool h, bool i, bool j) {
  return a && b && c && d && e && f && g && h && i && j;
}

}  // namespace linkpoint::mapreply
