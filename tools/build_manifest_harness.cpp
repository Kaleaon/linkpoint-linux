/* build_manifest_harness — mirror cycle 451.
 * Lands the cycle-450 build-manifest audit as checks:
 * sole CMakeLists.txt, unique add_executable targets,
 * target refs (add + include + link), every harness
 * file has a target linking the labelled stub, every
 * listed source exists, CMAKE_AUTOMOC ON with the two
 * Q_OBJECT headers in the app target's sources, and
 * the Qt app target honestly guarded (no Qt build is
 * claimed — Qt 6 is absent on this VM). Also pins the
 * C449 canonical audit-redaction form "[REDACTED]"
 * (Android ffc5db73 harmonized both MCP sides to the
 * house form; supersedes the star-mask).
 * Run from the repo root, like the other file-reading
 * harnesses. Pure manifest/contract check; no Qt,
 * socket, or session verb. */
#include <cstdio>
#include <limits>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <vector>
#include "linkpoint_base.h"
#include "linkpoint_linux/ReleaseSymbolPolicy.h"
#include "linkpoint_linux/CiTestEnvironmentPolicy.h"
#include "linkpoint_linux/FriendsNarrowPanelPolicy.h"
#include "linkpoint_linux/FriendsPanelPolicy.h"
#include "linkpoint_linux/RenderAttemptDurabilityPolicy.h"
#include "linkpoint_linux/RenderAttemptConsumerPolicy.h"
#include "linkpoint_linux/RenderAttemptGatePolicy.h"
#include "linkpoint_linux/RenderAttemptRecoveryPolicy.h"
#include "linkpoint_linux/RenderAttemptSurfacePolicy.h"
#include "linkpoint_linux/BaseReleaseArtifactPolicy.h"
#include "linkpoint_linux/BaseArtifactElfPolicy.h"
#include "linkpoint_linux/SessionRecoveryPolicy.h"
#include "linkpoint_linux/InventoryVerbPolicy.h"
#include "linkpoint_linux/InventoryVerbConsumer.h"
#include "linkpoint_linux/InventoryVerbLifecyclePolicy.h"
#include "linkpoint_linux/BaseTarballExtractionPolicy.h"
#include "linkpoint_linux/ConnectFailureNoticePolicy.h"
#include "linkpoint_linux/ReconnectRetryTokenPolicy.h"
#include "linkpoint_linux/ReconnectRetryResolutionPolicy.h"
#include "linkpoint_linux/ReconnectRetryBudgetPolicy.h"
#include "linkpoint_linux/LocaleDecimalParsePolicy.h"
#include "linkpoint_linux/LocaleDecimalFormatPolicy.h"
#include "linkpoint_linux/DockedPaneReopenPolicy.h"
#include "linkpoint_linux/DockedPaneReopenConsumerPolicy.h"
#include "linkpoint_linux/DockedPaneReopenLifecyclePolicy.h"
#include "linkpoint_linux/SnapshotRendererPolicy.h"
#include "linkpoint_linux/SnapshotRendererConsumerPolicy.h"
#include "linkpoint_linux/SnapshotReadyPayloadPolicy.h"
#include "linkpoint_linux/FlexiblePrimStepPolicy.h"
#include "linkpoint_linux/FlexiblePrimConsumerPolicy.h"
#include "linkpoint_linux/UiAudioCuePolicy.h"
#include "linkpoint_linux/UiAudioCueConsumerPolicy.h"
#include "linkpoint_linux/GroupSnoozeConsumerPolicy.h"
#include "linkpoint_linux/GroupSnoozeLifecyclePolicy.h"
#include "linkpoint_linux/UiAudioCueVolumePolicy.h"
#include "linkpoint_linux/IkConstraintArbitrationPolicy.h"
#include "linkpoint_linux/PlacesSwitchRowPolicy.h"
#include "linkpoint_linux/PrecisionSliderPolicy.h"
#include "linkpoint_linux/PlacesTravelPolicy.h"
#include "linkpoint_linux/SettingsSearchPolicy.h"
#include "linkpoint_linux/InventorySharePickerPolicy.h"
#include "linkpoint_linux/OutfitItemActionsPolicy.h"
#include "linkpoint_linux/J2kSizGuardPolicy.h"
#include "linkpoint_linux/OutfitRemoveLinkGuardPolicy.h"
#include "linkpoint_linux/EmptyLostAndFoundPolicy.h"
#include "linkpoint_linux/LindenSpendGuardrailPolicy.h"
#include "linkpoint_linux/LindenLedgerStorePolicy.h"
#include "linkpoint_linux/VerifiedPeerPolicy.h"
#include "linkpoint_linux/HudSharedMediaPolicy.h"
#include "linkpoint_linux/IncomingOfferPolicy.h"
#include "linkpoint_linux/LocalizedMessageBannerPolicy.h"
#include "linkpoint_linux/FindOriginalPolicy.h"
#include "linkpoint_linux/TeleportRecoveryPolicy.h"
#include "linkpoint_linux/MediaVramPolicy.h"
#include "linkpoint_linux/StagedSoundClearPolicy.h"
#include "linkpoint_linux/AccessibleStatusPolicy.h"
#include "linkpoint_linux/WearableSaveSnapshotPolicy.h"
#include "linkpoint_linux/ParcelEditDraftPolicy.h"
#include "linkpoint_linux/BoundedSwitcherOverflowPolicy.h"
#include "linkpoint_linux/OutfitLookbookPolicy.h"
#include "linkpoint_linux/ReconnectTransientPreservePolicy.h"
#include "linkpoint_linux/CommerceConfirmationPolicy.h"
#include "linkpoint_linux/StylusHoverPolicy.h"
#include "linkpoint_linux/CockpitDragDropPolicy.h"
#include "linkpoint_linux/ToggleSelectionSemanticsPolicy.h"
#include "linkpoint_linux/RlvaDropHostPolicy.h"
#include "linkpoint_linux/OpenThreadImAnnouncerPolicy.h"
#include "linkpoint_linux/InThreadImSwitcherPolicy.h"
#include "linkpoint_linux/ConferenceChatAnnouncerPolicy.h"
#include "linkpoint_linux/BiometricDismissalGatePolicy.h"
#include "linkpoint_linux/KickedDisconnectBannerPolicy.h"
#include "linkpoint_linux/DestinationHealthBadgePolicy.h"
#include "linkpoint_linux/BiometricPreferencePolicy.h"
#include "linkpoint_linux/BadgeA11yExactlyOncePolicy.h"
#include "linkpoint_linux/LandmarkFavoritesPolicy.h"
#include "linkpoint_linux/ActiveGridSelectionPolicy.h"
#include "linkpoint_linux/PostProcessDirtyKeyPolicy.h"
#include "linkpoint_linux/SealedReasonPolicy.h"
#include "linkpoint_linux/AccessibleValueFormatterPolicy.h"
#include "linkpoint_linux/BoundedLoaderCloseGuardPolicy.h"
#include "linkpoint_linux/LocaleCollationSortPolicy.h"
#include "linkpoint_linux/CameraBookmarkBoolDecodePolicy.h"
#include "linkpoint_linux/RlvaHudGatePolicy.h"
#include "linkpoint_linux/RlvaStandTeleportPolicy.h"
#include "linkpoint_linux/NotecardDraftPolicy.h"
#include "linkpoint_linux/SavedAccountUnlockPolicy.h"
#include "linkpoint_linux/RegionRestartPolicy.h"
#include "linkpoint_linux/OutfitPrefetchQueuePolicy.h"
#include "linkpoint_linux/RlvaNameLocationHostPolicy.h"
#include "linkpoint_linux/BiometricFailureAnnouncePolicy.h"
#include "linkpoint_linux/RlvaTelemetryRegionPolicy.h"
#include "linkpoint_linux/LocalizationLintPolicy.h"
#include "linkpoint_linux/RegionHandoffPolicy.h"
#include "linkpoint_linux/UiSoundCachePublishPolicy.h"
#include "linkpoint_linux/ConnectResultRetentionPolicy.h"
namespace fs = std::filesystem;
static int failures = 0, checks = 0;
static void ck(const char* n, long long got, long long want) {
  checks++; int ok = got == want;
  std::printf("  [%s] %s\n", ok ? "ok" : "FAIL", n);
  if (!ok) { std::printf("      got %lld want %lld\n", got, want);
    failures++; } }
static void cks(const char* n, const char* got, const char* want) {
  checks++; int ok = got && std::strcmp(got, want) == 0;
  std::printf("  [%s] %s\n", ok ? "ok" : "FAIL", n);
  if (!ok) { std::printf("      got [%s] want [%s]\n",
    got ? got : "(null)", want); failures++; } }
static std::string slurp(const std::string& path) {
  std::ifstream in(path); std::stringstream ss;
  ss << in.rdbuf(); return ss.str(); }
static bool exists(const std::string& path) {
  std::error_code ec; return fs::is_regular_file(path, ec); }
/* Parse `cmd(name token token ...)` blocks. */
struct Block { std::string name; std::vector<std::string> tokens; };
static std::vector<Block> blocks(const std::string& text,
                                 const char* cmd) {
  std::vector<Block> out; std::string needle = std::string(cmd) + "(";
  size_t pos = 0;
  while ((pos = text.find(needle, pos)) != std::string::npos) {
    size_t open = pos + needle.size() - 1;
    size_t close = text.find(')', open);
    if (close == std::string::npos) break;
    std::stringstream ss(text.substr(open + 1, close - open - 1));
    Block b; std::string tok;
    while (ss >> tok) {
      if (b.name.empty()) b.name = tok; else b.tokens.push_back(tok); }
    if (!b.name.empty()) out.push_back(b);
    pos = close + 1; }
  return out; }
int main() {
  /* C451 constants / strings / plan (stub, for real) */
  { const int64_t want[] = {178,357,179,359,178,1,2,1,17,3,21};
    for (int i = 0; i < 11; i++) { int64_t v = -1;
      ck("const rc", lp_c451_manifest_constant(i, &v), LP_OK);
      ck("const val", v, want[i]); }
    int64_t v; ck("const bad", lp_c451_manifest_constant(11, &v),
      LP_INVALID_ARGUMENT);
    ck("const null", lp_c451_manifest_constant(0, nullptr),
      LP_INVALID_ARGUMENT);
    const char* s = nullptr;
    for (int i = 0; i < 8; i++) {
      ck("str rc", lp_c451_manifest_string(i, &s), LP_OK);
      ck("str nonempty", s && s[0] ? 1 : 0, 1); }
    ck("str bad", lp_c451_manifest_string(8, &s),
      LP_INVALID_ARGUMENT);
    lp_c451_manifest_string(0, &s);
    cks("sole manifest", s, "CMakeLists.txt");
    lp_c451_manifest_string(6, &s);
    cks("canonical pin", s, "password=[REDACTED]");
    int32_t refs = -1, ok = -1;
    ck("plan rc", lp_c451_manifest_plan(179,179,180,179,178,0,0,
      &refs, &ok), LP_OK);
    ck("plan refs 538", refs, 538); ck("plan ok", ok, 1);
    lp_c451_manifest_plan(178,178,179,178,177,0,0, &refs, &ok);
    ck("plan c450 refs 535", refs, 535);
    ck("plan c450 ok", ok, 1);
    lp_c451_manifest_plan(179,178,180,179,178,0,1, &refs, &ok);
    ck("plan dup not ok", ok, 0);
    lp_c451_manifest_plan(179,179,180,179,178,1,0, &refs, &ok);
    ck("plan missing not ok", ok, 0);
    lp_c451_manifest_plan(179,179,179,179,178,0,0, &refs, &ok);
    ck("plan include-gap not ok", ok, 0);
    ck("plan null", lp_c451_manifest_plan(179,179,180,179,178,0,0,
      nullptr, &ok), LP_INVALID_ARGUMENT); }
  /* C449 canonical redaction: ffc5db73 house form */
  { const char* canon = nullptr;
    ck("canon rc", lp_c451_redaction_canonical(&canon), LP_OK);
    cks("canon is house form", canon, "[REDACTED]");
    ck("canon null", lp_c451_redaction_canonical(nullptr),
      LP_INVALID_ARGUMENT);
    char red[256];
    lp_c449_audit_redact(
      "manage_session action=login_credentials "
      "password=SuperSecretPassword123", red, 256);
    ck("c449 secret absent",
      std::strstr(red, "SuperSecretPassword123") ? 0 : 1, 1);
    ck("c449 canonical present",
      std::strstr(red, "password=[REDACTED]") ? 1 : 0, 1);
    char buf[256];
    lp_mcp_summarize_entry("password", "\"hunter2\"",
      buf, sizeof buf);
    cks("c445 summarize agrees", buf, "password=[REDACTED]");
    const char* s = nullptr; lp_c449_string(26, &s);
    cks("c449 string table canonical", s, "password=[REDACTED]"); }
  /* The manifest itself, read from the repo root */
  std::string cm = slurp("CMakeLists.txt");
  ck("manifest readable from repo root", cm.empty() ? 0 : 1, 1);
  if (cm.empty()) { std::printf("build_manifest_harness: "
    "%d checks, %d failures\n", checks, failures); return 1; }
  { int sole = 0; std::string found;
    std::error_code ec;
    for (auto it = fs::recursive_directory_iterator(".", ec);
         !ec && it != fs::recursive_directory_iterator();
         it.increment(ec)) {
      std::string p = it->path().string();
      if (p.find("/.git/") != std::string::npos ||
          p.rfind("./.git", 0) == 0) {
        if (it->is_directory(ec)) it.disable_recursion_pending();
        continue; }
      if (it->path().filename() == "CMakeLists.txt") {
        sole++; found = p; } }
    ck("sole CMakeLists.txt", sole, 1);
    cks("sole manifest at root", found.c_str(), "./CMakeLists.txt"); }
  auto adds = blocks(cm, "add_executable");
  auto incs = blocks(cm, "target_include_directories");
  auto links = blocks(cm, "target_link_libraries");
  std::map<std::string,int> add_count, inc_count;
  std::map<std::string, std::vector<std::string>> sources;
  int harness_targets = 0, missing = 0, duplicates = 0;
  for (auto& b : adds) { add_count[b.name]++;
    sources[b.name] = b.tokens;
    if (b.name.size() > 8 &&
        b.name.compare(b.name.size() - 8, 8, "_harness") == 0)
      harness_targets++; }
  for (auto& b : incs) inc_count[b.name]++;
  std::map<std::string, std::set<std::string>> link_toks;
  for (auto& b : links)
    link_toks[b.name].insert(b.tokens.begin(),
                             b.tokens.end());
  for (auto& kv : add_count) if (kv.second > 1) duplicates++;
  ck("targets 329", (long long)adds.size(), 329);
  ck("unique targets 329", (long long)add_count.size(), 329);
  ck("duplicate targets 0", duplicates, 0);
  ck("include refs 330", (long long)incs.size(), 330);
  ck("link refs 329", (long long)links.size(), 329);
  ck("harness targets 328", harness_targets, 328);
  ck("app target present", add_count.count("linkpoint"), 1);
  ck("this harness target present",
    add_count.count("build_manifest_harness"), 1);
  { int32_t refs = -1, ok = -1;
    lp_c451_manifest_plan((int32_t)adds.size(),
      (int32_t)add_count.size(), (int32_t)incs.size(),
      (int32_t)links.size(), harness_targets, 0, duplicates,
      &refs, &ok);
    ck("manifest refs 988", refs, 988);
    ck("manifest plan ok (pre source scan)", ok, 1); }
  for (auto& b : adds) {
    ck("target unique", add_count[b.name], 1);
    ck("target has include ref", inc_count[b.name], 1);
    bool is_harness = b.name.size() > 8 &&
      b.name.compare(b.name.size() - 8, 8, "_harness") == 0;
    std::set<std::string> toks(b.tokens.begin(), b.tokens.end());
    for (auto& t : b.tokens) {
      if (t.size() > 4 &&
          (t.compare(t.size() - 4, 4, ".cpp") == 0 ||
           t.compare(t.size() - 2, 2, ".h") == 0)) {
        int e = exists(t) ? 1 : 0;
        if (!e) missing++;
        ck("listed source exists", e, 1); } }
    if (is_harness) {
      ck("harness links stub obj, not stub cpp (c637)",
        link_toks[b.name].count(
            "linkpoint_base_stub_obj") == 1 &&
        toks.count("tools/linkpoint_base_stub.cpp") == 0
          ? 1 : 0, 1);
      ck("harness lists own source",
        toks.count("tools/" + b.name + ".cpp"), 1); } }
  ck("missing sources 0", missing, 0);
  { int files = 0;
    std::error_code ec;
    for (auto& e : fs::directory_iterator("tools", ec)) {
      std::string n = e.path().filename().string();
      if (n.size() > 12 &&
          n.compare(n.size() - 12, 12, "_harness.cpp") == 0) {
        files++;
        ck("harness file has target",
          add_count.count(n.substr(0, n.size() - 4)), 1); } }
    ck("harness files 328", files, 328); }
  /* AUTOMOC + Q_OBJECT headers (manifest only; no Qt claim) */
  ck("AUTOMOC on", cm.find("set(CMAKE_AUTOMOC ON)") !=
    std::string::npos ? 1 : 0, 1);
  { std::set<std::string> app(sources["linkpoint"].begin(),
      sources["linkpoint"].end());
    const char* hdrs[] = {
      "include/linkpoint_linux/LoginDialog.h",
      "include/linkpoint_linux/SessionController.h" };
    const char* cpps[] = { "src/LoginDialog.cpp",
      "src/SessionController.cpp" };
    for (int i = 0; i < 2; i++) {
      ck("Q_OBJECT header exists", exists(hdrs[i]) ? 1 : 0, 1);
      ck("header declares Q_OBJECT",
        slurp(hdrs[i]).find("Q_OBJECT") != std::string::npos
          ? 1 : 0, 1);
      ck("AUTOMOC header in app sources", app.count(hdrs[i]), 1);
      ck("app cpp includes its header",
        slurp(cpps[i]).find(hdrs[i] + 8) != std::string::npos
          ? 1 : 0, 1); }
    ck("app lists main", app.count("src/main.cpp"), 1); }
  /* Honest Qt guard + pinned build parameters */
  auto has = [&](const char* s) {
    return cm.find(s) != std::string::npos ? 1 : 0; };
  ck("cmake min 3.21",
    has("cmake_minimum_required(VERSION 3.21)"), 1);
  ck("project pinned",
    has("project(linkpoint-linux VERSION 0.1.0 LANGUAGES CXX)"), 1);
  ck("cxx17", has("set(CMAKE_CXX_STANDARD 17)"), 1);
  ck("cxx required", has("set(CMAKE_CXX_STANDARD_REQUIRED ON)"), 1);
  ck("qt6 widgets+concurrent",
    has("find_package(Qt6 QUIET COMPONENTS Widgets Concurrent)"), 1);
  ck("app guarded on qt+base",
    has("if(Qt6_FOUND AND LINKPOINT_BASE_DIR)"), 1);
  ck("app links Qt6::Widgets", has("Qt6::Widgets"), 1);
  ck("app links Qt6::Concurrent", has("Qt6::Concurrent"), 1);
  ck("app links base .so", has("liblinkpoint_base.so"), 1);
  ck("qt proof labelled pending", has("Qt proof pending"), 1);
  /* Cycle 634: release symbol policy (Android 7cfb4851,
   * Joe's Dec 15 2026 directive — do not minify the shipped
   * app). Linux: no strip/gc-sections/shrink, -g retained,
   * note shipped instead of a mapping. */
  { using namespace linkpoint::release;
    ck("c634 canonical policy ok",
      validateReleasePolicy(kReleaseSymbolPolicy) ==
        ReleaseVerdict::Ok ? 1 : 0, 1);
    ck("c634 minify off", kReleaseSymbolPolicy.minify ? 1 : 0, 0);
    ck("c634 obfuscate off",
      kReleaseSymbolPolicy.obfuscateNames ? 1 : 0, 0);
    ck("c634 shrink off",
      kReleaseSymbolPolicy.shrinkResources ? 1 : 0, 0);
    ck("c634 strip off",
      kReleaseSymbolPolicy.stripSymbols ? 1 : 0, 0);
    ck("c634 split-debug off",
      kReleaseSymbolPolicy.splitDebugSymbols ? 1 : 0, 0);
    ck("c634 discard-sections off",
      kReleaseSymbolPolicy.discardUnreferencedSections ? 1 : 0, 0);
    ReleaseSymbolPolicy p;
    p.minify = true;
    ck("c634 minify forbidden",
      validateReleasePolicy(p) ==
        ReleaseVerdict::MinifyForbidden ? 1 : 0, 1);
    p = {}; p.obfuscateNames = true;
    ck("c634 obfuscate forbidden",
      validateReleasePolicy(p) ==
        ReleaseVerdict::ObfuscateForbidden ? 1 : 0, 1);
    p = {}; p.shrinkResources = true;
    ck("c634 shrink forbidden",
      validateReleasePolicy(p) ==
        ReleaseVerdict::ShrinkResourcesForbidden ? 1 : 0, 1);
    p = {}; p.stripSymbols = true;
    ck("c634 strip forbidden",
      validateReleasePolicy(p) ==
        ReleaseVerdict::StripSymbolsForbidden ? 1 : 0, 1);
    p = {}; p.splitDebugSymbols = true;
    ck("c634 split-debug forbidden",
      validateReleasePolicy(p) ==
        ReleaseVerdict::SplitDebugForbidden ? 1 : 0, 1);
    p = {}; p.discardUnreferencedSections = true;
    ck("c634 discard forbidden",
      validateReleasePolicy(p) ==
        ReleaseVerdict::DiscardSectionsForbidden ? 1 : 0, 1);
    p.minify = true; p.stripSymbols = true;
    ck("c634 first violation is minify",
      validateReleasePolicy(p) ==
        ReleaseVerdict::MinifyForbidden ? 1 : 0, 1);
    const char* bad[] = {"-s", "-x", "--strip-all",
      "--strip-debug", "--strip-unneeded", "--gc-sections",
      "-Wl,-s", "-Wl,-x", "-Wl,--strip-all",
      "-Wl,--gc-sections", "-Wl,--as-needed,-s",
      "-Wl,-s,--as-needed"};
    for (auto f : bad)
      ck("c634 flag forbidden", releaseFlagForbidden(f) ? 1 : 0, 1);
    const char* good[] = {"-O2", "-O3", "-g", "-std=c++17",
      "-shared", "-Wl,--as-needed",
      "-Wl,-soname,liblinkpoint_base.so", "-fPIC", "-Wall",
      "-Wl,-z,relro", "-pthread"};
    for (auto f : good)
      ck("c634 flag allowed", releaseFlagForbidden(f) ? 1 : 0, 0);
    ck("c634 scan clean",
      firstForbiddenReleaseFlag({"-O2", "-g", "-pthread"}), -1);
    ck("c634 scan empty", firstForbiddenReleaseFlag({}), -1);
    ck("c634 scan finds strip",
      firstForbiddenReleaseFlag({"-O2", "-g", "-Wl,-s"}), 2);
    ck("c634 scan first wins",
      firstForbiddenReleaseFlag({"-s", "--strip-all"}), 0);
    ck("c634 absent mapping ships note",
      mappingArchiveDecision(false, false) ==
        MappingArchive::ShipNoteInstead ? 1 : 0, 1);
    ck("c634 present mapping archived",
      mappingArchiveDecision(false, true) ==
        MappingArchive::ArchiveMapping ? 1 : 0, 1);
    ck("c634 minified absent mapping fails",
      mappingArchiveDecision(true, false) ==
        MappingArchive::FailInconsistent ? 1 : 0, 1);
    ck("c634 minified present mapping archived",
      mappingArchiveDecision(true, true) ==
        MappingArchive::ArchiveMapping ? 1 : 0, 1);
    ck("c634 self-check", releaseSymbolsOk634() ? 1 : 0, 1);
    std::string note = slurp("packaging/SYMBOLS-NOTE.txt");
    ck("c634 note file exists", note.empty() ? 0 : 1, 1);
    ck("c634 note first line is the constant",
      note.rfind(std::string(kNoMappingNote) + "\n", 0) == 0
        ? 1 : 0, 1);
    ck("c634 cmake strip guard fatal",
      has("section-discard flag, forbidden in release"), 1);
    ck("c634 cmake scans release flags",
      has("CMAKE_EXE_LINKER_FLAGS_RELEASE"), 1);
    ck("c634 cmake keeps -g",
      has("target_compile_options(linkpoint PRIVATE -g)"), 1);
    ck("c634 cmake installs note",
      has("packaging/SYMBOLS-NOTE.txt"), 1);
    ck("c634 cmake note destination",
      has("DESTINATION share/doc/linkpoint"), 1);
    ck("c634 header in app sources",
      has("include/linkpoint_linux/ReleaseSymbolPolicy.h"), 1);
    int64_t v = -1;
    ck("c634 abi cycle rc",
      lp_c634_releasesymbols_constant(1, &v), LP_OK);
    ck("c634 abi cycle", v, 634);
    ck("c634 abi bad",
      lp_c634_releasesymbols_constant(99, &v),
      LP_INVALID_ARGUMENT);
    ck("c634 abi null",
      lp_c634_releasesymbols_constant(1, nullptr),
      LP_INVALID_ARGUMENT);
    const char* s = nullptr;
    ck("c634 abi string rc",
      lp_c634_releasesymbols_string(0, &s), LP_OK);
    cks("c634 abi string header", s,
      "include/linkpoint_linux/ReleaseSymbolPolicy.h");
    ck("c634 abi string bad",
      lp_c634_releasesymbols_string(9, &s), LP_INVALID_ARGUMENT);
    int32_t d = 0;
    for (int k = 0; k < 4; k++) {
      ck("c634 abi decision rc",
        lp_c634_releasesymbols_decision(k, &d), LP_OK);
      ck("c634 abi decision", d, 1); }
    ck("c634 abi decision bad",
      lp_c634_releasesymbols_decision(9, &d),
      LP_INVALID_ARGUMENT);
    ck("c634 abi plan all",
      lp_c634_releasesymbols_plan(1,1,1,1,1,1,1,1,1,1,&d), LP_OK);
    ck("c634 abi plan all val", d, 1);
    ck("c634 abi plan missing",
      lp_c634_releasesymbols_plan(1,1,1,1,1,1,1,1,1,0,&d), LP_OK);
    ck("c634 abi plan missing val", d, 0); }
  /* Cycle 635: CI test environment (Android
   * 7cfb4851..8003e9d5 — explicit testedAbi, no cached
   * system image, fresh install verified). Linux: explicit
   * tested arch, fresh never-cached Qt/toolchain/base
   * environment, metadata verified before tests. */
  { using namespace linkpoint::ci;
    ck("c635 parse x86_64",
      parseTestedArch("x86_64") == TestedArch::X86_64 ? 1 : 0, 1);
    ck("c635 parse arm64",
      parseTestedArch("arm64") == TestedArch::Arm64 ? 1 : 0, 1);
    ck("c635 parse empty unset",
      parseTestedArch("") == TestedArch::Unset ? 1 : 0, 1);
    const char* unknown[] = {"amd64", "aarch64", "x64",
      "X86_64", "linuxX64", " x86_64", "x86_64 "};
    for (auto u : unknown)
      ck("c635 parse unknown refused",
        parseTestedArch(u) == TestedArch::Unknown ? 1 : 0, 1);
    cks("c635 base x64", baseTargetFor(TestedArch::X86_64),
      "linuxX64");
    cks("c635 base arm64", baseTargetFor(TestedArch::Arm64),
      "linuxArm64");
    cks("c635 base unset empty", baseTargetFor(TestedArch::Unset),
      "");
    cks("c635 base unknown empty",
      baseTargetFor(TestedArch::Unknown), "");
    ck("c635 canonical ok",
      validateCiEnvironment(kCanonicalCiEnvironment) ==
        CiVerdict::Ok ? 1 : 0, 1);
    CiEnvironment e = kCanonicalCiEnvironment;
    e.testedArch = TestedArch::Unset;
    ck("c635 unset named",
      validateCiEnvironment(e) == CiVerdict::TestedArchUnset
        ? 1 : 0, 1);
    e = kCanonicalCiEnvironment;
    e.testedArch = TestedArch::Unknown;
    ck("c635 unknown named",
      validateCiEnvironment(e) == CiVerdict::TestedArchUnknown
        ? 1 : 0, 1);
    e = kCanonicalCiEnvironment;
    e.testedArch = TestedArch::Arm64;
    ck("c635 mismatch named",
      validateCiEnvironment(e) == CiVerdict::TestedArchMismatch
        ? 1 : 0, 1);
    e = kCanonicalCiEnvironment;
    e.hostArch = TestedArch::Unset;
    ck("c635 host unset not mismatch",
      validateCiEnvironment(e) == CiVerdict::Ok ? 1 : 0, 1);
    e = kCanonicalCiEnvironment;
    e.environmentCacheRestored = true;
    ck("c635 cache restored refused",
      validateCiEnvironment(e) ==
        CiVerdict::EnvironmentCacheRestored ? 1 : 0, 1);
    e = kCanonicalCiEnvironment;
    e.staleRemovalFailed = true;
    ck("c635 stale removal not swallowed",
      validateCiEnvironment(e) == CiVerdict::StaleRemovalFailed
        ? 1 : 0, 1);
    e = kCanonicalCiEnvironment;
    e.installDirExists = false;
    ck("c635 missing env named",
      validateCiEnvironment(e) == CiVerdict::EnvironmentMissing
        ? 1 : 0, 1);
    e = kCanonicalCiEnvironment;
    e.installDirIsSymlink = true;
    ck("c635 symlink refused",
      validateCiEnvironment(e) == CiVerdict::EnvironmentSymlink
        ? 1 : 0, 1);
    e = kCanonicalCiEnvironment;
    e.metadataPresent = false;
    ck("c635 metadata missing named",
      validateCiEnvironment(e) ==
        CiVerdict::EnvironmentMetadataMissing ? 1 : 0, 1);
    e = kCanonicalCiEnvironment;
    e.testedArch = TestedArch::Unset;
    e.environmentCacheRestored = true;
    ck("c635 arch verdict first",
      validateCiEnvironment(e) == CiVerdict::TestedArchUnset
        ? 1 : 0, 1);
    e = kCanonicalCiEnvironment;
    e.environmentCacheRestored = true;
    e.installDirExists = false;
    ck("c635 cache verdict before missing",
      validateCiEnvironment(e) ==
        CiVerdict::EnvironmentCacheRestored ? 1 : 0, 1);
    ck("c635 self-check", ciEnvironmentOk635() ? 1 : 0, 1);
    std::string wf = slurp(".github/workflows/ci.yml");
    ck("c635 workflow exists", wf.empty() ? 0 : 1, 1);
    auto whas = [&](const char* t) {
      return wf.find(t) != std::string::npos ? 1 : 0; };
    ck("c635 workflow explicit arch",
      whas("LINKPOINT_TESTED_ARCH: ${{ matrix.tested_arch }}"), 1);
    ck("c635 workflow ci flag", whas("-DLINKPOINT_CI_TEST=ON"), 1);
    ck("c635 workflow fresh qt install",
      whas("apt-get install -y"), 1);
    ck("c635 workflow qt6 dev", whas("qt6-base-dev"), 1);
    ck("c635 workflow no actions cache",
      whas("actions/cache"), 0);
    ck("c635 workflow no cache step", whas("cache-hit"), 0);
    ck("c635 workflow metadata verified",
      whas("Qt6Config.cmake"), 1);
    ck("c635 workflow version metadata",
      whas("Qt6ConfigVersion.cmake"), 1);
    ck("c635 workflow symlink refused", whas("test ! -L"), 1);
    ck("c635 workflow no swallowed failure",
      whas("|| true"), 0);
    ck("c635 workflow strict shell",
      whas("set -euo pipefail"), 1);
    ck("c635 workflow runs harness (c637 full suite)",
      whas("ctest --test-dir build"), 1);
    ck("c635 workflow labels pending",
      whas("U-66 pending"), 1);
    ck("c635 cmake ci option", has("LINKPOINT_CI_TEST"), 1);
    ck("c635 cmake arch cache var",
      has("LINKPOINT_TESTED_ARCH"), 1);
    ck("c635 cmake unset fatal",
      has("LINKPOINT_TESTED_ARCH is unset in CI"), 1);
    ck("c635 cmake unknown fatal",
      has("is not a tested arch"), 1);
    ck("c635 cmake mismatch fatal",
      has("does not match host"), 1);
    ck("c635 cmake fresh status",
      has("environment fresh (never cache-restored)"), 1);
    ck("c635 header in app sources",
      has("include/linkpoint_linux/CiTestEnvironmentPolicy.h"), 1);
    int64_t v = -1;
    ck("c635 abi cycle rc",
      lp_c635_cienv_constant(1, &v), LP_OK);
    ck("c635 abi cycle", v, 635);
    ck("c635 abi bad",
      lp_c635_cienv_constant(99, &v), LP_INVALID_ARGUMENT);
    ck("c635 abi null",
      lp_c635_cienv_constant(1, nullptr), LP_INVALID_ARGUMENT);
    const char* str = nullptr;
    ck("c635 abi string rc", lp_c635_cienv_string(0, &str), LP_OK);
    cks("c635 abi string header", str,
      "include/linkpoint_linux/CiTestEnvironmentPolicy.h");
    ck("c635 abi string bad",
      lp_c635_cienv_string(9, &str), LP_INVALID_ARGUMENT);
    int32_t d = 0;
    for (int k = 0; k < 4; k++) {
      ck("c635 abi decision rc",
        lp_c635_cienv_decision(k, &d), LP_OK);
      ck("c635 abi decision", d, 1); }
    ck("c635 abi decision bad",
      lp_c635_cienv_decision(9, &d), LP_INVALID_ARGUMENT);
    ck("c635 abi plan all",
      lp_c635_cienv_plan(1,1,1,1,1,1,1,1,1,1,&d), LP_OK);
    ck("c635 abi plan all val", d, 1);
    ck("c635 abi plan missing",
      lp_c635_cienv_plan(1,1,1,1,1,1,1,1,1,0,&d), LP_OK);
    ck("c635 abi plan missing val", d, 0); }
  /* Cycle 636: CI arm64 parity (arm64 leg owed from c635;
   * both matrix legs explicit, per-arch runner/triplet/host,
   * fail-fast off, fresh env per leg). */
  { using namespace linkpoint::ci;
    cks("c636 runner x64", runnerFor(TestedArch::X86_64),
      "ubuntu-24.04");
    cks("c636 runner arm64", runnerFor(TestedArch::Arm64),
      "ubuntu-24.04-arm");
    cks("c636 runner unset empty", runnerFor(TestedArch::Unset), "");
    cks("c636 runner unknown empty",
      runnerFor(TestedArch::Unknown), "");
    cks("c636 qt dir x64", qtCMakeDirFor(TestedArch::X86_64),
      "/usr/lib/x86_64-linux-gnu/cmake/Qt6");
    cks("c636 qt dir arm64", qtCMakeDirFor(TestedArch::Arm64),
      "/usr/lib/aarch64-linux-gnu/cmake/Qt6");
    cks("c636 qt dir unset empty",
      qtCMakeDirFor(TestedArch::Unset), "");
    cks("c636 host x64", hostUnameFor(TestedArch::X86_64),
      "x86_64");
    cks("c636 host arm64", hostUnameFor(TestedArch::Arm64),
      "aarch64");
    cks("c636 host unknown empty",
      hostUnameFor(TestedArch::Unknown), "");
    ck("c636 x64 leg ok",
      validateCiMatrixLeg(kCanonicalX64Leg) ==
        CiMatrixVerdict::Ok ? 1 : 0, 1);
    ck("c636 arm64 leg ok",
      validateCiMatrixLeg(kCanonicalArm64Leg) ==
        CiMatrixVerdict::Ok ? 1 : 0, 1);
    ck("c636 parity both legs",
      ciMatrixParity636(kCanonicalX64Leg,
        kCanonicalArm64Leg) ? 1 : 0, 1);
    ck("c636 parity same arch not parity",
      ciMatrixParity636(kCanonicalX64Leg,
        kCanonicalX64Leg) ? 1 : 0, 0);
    ck("c636 parity order-free",
      ciMatrixParity636(kCanonicalArm64Leg,
        kCanonicalX64Leg) ? 1 : 0, 1);
    CiMatrixLeg leg = kCanonicalArm64Leg;
    leg.testedArch = TestedArch::Unset;
    ck("c636 leg unset named",
      validateCiMatrixLeg(leg) ==
        CiMatrixVerdict::LegArchUnset ? 1 : 0, 1);
    leg = kCanonicalArm64Leg;
    leg.testedArch = TestedArch::Unknown;
    ck("c636 leg unknown named",
      validateCiMatrixLeg(leg) ==
        CiMatrixVerdict::LegArchUnknown ? 1 : 0, 1);
    leg = kCanonicalArm64Leg;
    leg.runner = runnerFor(TestedArch::X86_64);
    ck("c636 swapped runner refused",
      validateCiMatrixLeg(leg) ==
        CiMatrixVerdict::RunnerMismatch ? 1 : 0, 1);
    leg = kCanonicalArm64Leg;
    leg.runner = "ubuntu-latest";
    ck("c636 unknown runner refused",
      validateCiMatrixLeg(leg) ==
        CiMatrixVerdict::RunnerMismatch ? 1 : 0, 1);
    leg = kCanonicalArm64Leg;
    leg.qtCMakeDir = qtCMakeDirFor(TestedArch::X86_64);
    ck("c636 wrong triplet refused",
      validateCiMatrixLeg(leg) ==
        CiMatrixVerdict::QtTripletMismatch ? 1 : 0, 1);
    leg = kCanonicalArm64Leg;
    leg.hostUname = "x86_64";
    ck("c636 wrong host refused",
      validateCiMatrixLeg(leg) ==
        CiMatrixVerdict::HostUnameMismatch ? 1 : 0, 1);
    leg = kCanonicalX64Leg;
    leg.failFast = true;
    ck("c636 fail-fast refused",
      validateCiMatrixLeg(leg) ==
        CiMatrixVerdict::FailFastCancelsEvidence ? 1 : 0, 1);
    leg = kCanonicalArm64Leg;
    leg.environmentCacheRestored = true;
    ck("c636 cache restored refused",
      validateCiMatrixLeg(leg) ==
        CiMatrixVerdict::EnvironmentCacheRestored ? 1 : 0, 1);
    leg = kCanonicalArm64Leg;
    leg.testedArch = TestedArch::Unset;
    leg.environmentCacheRestored = true;
    ck("c636 arch verdict first",
      validateCiMatrixLeg(leg) ==
        CiMatrixVerdict::LegArchUnset ? 1 : 0, 1);
    leg = kCanonicalArm64Leg;
    leg.runner = "ubuntu-24.04";
    leg.qtCMakeDir = qtCMakeDirFor(TestedArch::X86_64);
    ck("c636 runner verdict before triplet",
      validateCiMatrixLeg(leg) ==
        CiMatrixVerdict::RunnerMismatch ? 1 : 0, 1);
    ck("c636 self-check", ciArm64ParityOk636() ? 1 : 0, 1);
    std::string wf = slurp(".github/workflows/ci.yml");
    auto whas = [&](const char* s) {
      return wf.find(s) != std::string::npos ? 1 : 0; };
    ck("c636 workflow arm64 leg",
      whas("tested_arch: arm64"), 1);
    ck("c636 workflow arm runner",
      whas("runner: ubuntu-24.04-arm"), 1);
    ck("c636 workflow aarch64 triplet",
      whas("/usr/lib/aarch64-linux-gnu/cmake/Qt6"), 1);
    ck("c636 workflow fail-fast off",
      whas("fail-fast: false"), 1);
    ck("c636 workflow host check", whas("uname -m"), 1);
    ck("c636 workflow matrix arch env",
      whas("LINKPOINT_TESTED_ARCH: ${{ matrix.tested_arch }}"),
      1);
    ck("c636 workflow no actions cache",
      whas("actions/cache"), 0);
    int64_t v = -1;
    ck("c636 abi cycle rc",
      lp_c636_ciarm64_constant(1, &v), LP_OK);
    ck("c636 abi cycle", v, 636);
    ck("c636 abi bad",
      lp_c636_ciarm64_constant(99, &v), LP_INVALID_ARGUMENT);
    ck("c636 abi null",
      lp_c636_ciarm64_constant(1, nullptr),
      LP_INVALID_ARGUMENT);
    const char* str = nullptr;
    ck("c636 abi string rc", lp_c636_ciarm64_string(2, &str),
      LP_OK);
    cks("c636 abi string doc", str,
      "docs/C636-CI-ARM64-PARITY-PARAMETERS.md");
    ck("c636 abi string bad",
      lp_c636_ciarm64_string(9, &str), LP_INVALID_ARGUMENT);
    int32_t d = 0;
    for (int k = 0; k < 4; k++) {
      ck("c636 abi decision rc",
        lp_c636_ciarm64_decision(k, &d), LP_OK);
      ck("c636 abi decision", d, 1); }
    ck("c636 abi decision bad",
      lp_c636_ciarm64_decision(9, &d), LP_INVALID_ARGUMENT);
    ck("c636 abi plan all",
      lp_c636_ciarm64_plan(1,1,1,1,1,1,1,1,1,1,&d), LP_OK);
    ck("c636 abi plan all val", d, 1);
    ck("c636 abi plan missing",
      lp_c636_ciarm64_plan(1,1,1,1,1,1,1,1,1,0,&d), LP_OK);
    ck("c636 abi plan missing val", d, 0); }

  /* Cycle 637: CI full-suite step (every harness
   * ctest-registered from source root, stub OBJECT
   * library compiled once, both legs, no exclusion). */
  { using namespace linkpoint::ci;
    ck("c637 canonical plan ok",
      validateCiFullSuitePlan(kCanonicalFullSuitePlan) ==
        CiFullSuiteVerdict::Ok ? 1 : 0, 1);
    ck("c637 canonical harness count",
      kCanonicalFullSuitePlan.harnessTargets, 328);
    ck("c637 canonical registered count",
      kCanonicalFullSuitePlan.registeredTests, 328);
    CiFullSuitePlan plan = kCanonicalFullSuitePlan;
    plan.registeredTests = 1;
    ck("c637 single harness is subset",
      validateCiFullSuitePlan(plan) ==
        CiFullSuiteVerdict::SubsetRegistered ? 1 : 0, 1);
    plan = kCanonicalFullSuitePlan;
    plan.registeredTests = 329;
    ck("c637 extra registered refused",
      validateCiFullSuitePlan(plan) ==
        CiFullSuiteVerdict::ExtraRegistered ? 1 : 0, 1);
    plan = kCanonicalFullSuitePlan;
    plan.harnessTargets = 0; plan.registeredTests = 0;
    ck("c637 zero targets refused",
      validateCiFullSuitePlan(plan) ==
        CiFullSuiteVerdict::NoHarnessTargets ? 1 : 0, 1);
    plan = kCanonicalFullSuitePlan;
    plan.workingDirectoryIsSourceRoot = false;
    ck("c637 build-dir workdir refused",
      validateCiFullSuitePlan(plan) ==
        CiFullSuiteVerdict::WrongWorkingDirectory
          ? 1 : 0, 1);
    plan = kCanonicalFullSuitePlan;
    plan.stubCompiledOnce = false;
    ck("c637 per-target stub refused",
      validateCiFullSuitePlan(plan) ==
        CiFullSuiteVerdict::StubRecompiledPerTarget
          ? 1 : 0, 1);
    plan = kCanonicalFullSuitePlan;
    plan.exclusionFilter = true;
    ck("c637 exclusion refused",
      validateCiFullSuitePlan(plan) ==
        CiFullSuiteVerdict::ExclusionFilter ? 1 : 0, 1);
    plan = kCanonicalFullSuitePlan;
    plan.failureSwallowed = true;
    ck("c637 swallowed failure refused",
      validateCiFullSuitePlan(plan) ==
        CiFullSuiteVerdict::FailureSwallowed ? 1 : 0, 1);
    plan = kCanonicalFullSuitePlan;
    plan.registeredTests = 1;
    plan.workingDirectoryIsSourceRoot = false;
    ck("c637 subset verdict first",
      validateCiFullSuitePlan(plan) ==
        CiFullSuiteVerdict::SubsetRegistered ? 1 : 0, 1);
    ck("c637 self-check", ciFullSuiteOk637() ? 1 : 0, 1);
    ck("c637 cmake stub object library",
      has("add_library(linkpoint_base_stub_obj OBJECT"), 1);
    ck("c637 cmake enable testing",
      has("enable_testing()"), 1);
    ck("c637 cmake buildsystem targets",
      has("BUILDSYSTEM_TARGETS"), 1);
    ck("c637 cmake add_test", has("add_test(NAME"), 1);
    ck("c637 cmake source-root workdir",
      has("WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}"), 1);
    ck("c637 cmake harness suffix filter",
      has("\"_harness$\""), 1);
    { int n = 0; size_t pos = 0;
      const std::string needle =
        "PRIVATE linkpoint_base_stub_obj)";
      while ((pos = cm.find(needle, pos)) !=
             std::string::npos) { n++; pos += needle.size(); }
      ck("c637 stub obj link lines 328", n, 328); }
    { int n = 0; size_t pos = 0;
      const std::string needle =
        "    tools/linkpoint_base_stub.cpp)";
      while ((pos = cm.find(needle, pos)) !=
             std::string::npos) { n++; pos += needle.size(); }
      ck("c637 stub cpp listed once", n, 1); }
    std::string wf = slurp(".github/workflows/ci.yml");
    auto whas = [&](const char* t) {
      return wf.find(t) != std::string::npos ? 1 : 0; };
    ck("c637 workflow builds all",
      whas("cmake --build build -j2"), 1);
    ck("c637 workflow ctest full suite",
      whas("ctest --test-dir build --output-on-failure"),
      1);
    ck("c637 workflow no single harness run",
      whas("./build/build_manifest_harness"), 0);
    ck("c637 workflow no exclude regex",
      whas("exclude-regex"), 0);
    ck("c637 workflow no continue on error",
      whas("continue-on-error"), 0);
    ck("c637 workflow no swallowed failure",
      whas("|| true"), 0);
    ck("c637 workflow both legs kept",
      whas("tested_arch: arm64") &&
      whas("fail-fast: false") ? 1 : 0, 1);
    int64_t v = -1;
    ck("c637 abi cycle rc",
      lp_c637_cifullsuite_constant(1, &v), LP_OK);
    ck("c637 abi cycle", v, 637);
    ck("c637 abi harness count rc",
      lp_c637_cifullsuite_constant(3, &v), LP_OK);
    ck("c637 abi harness count", v, 328);
    ck("c637 abi bad",
      lp_c637_cifullsuite_constant(99, &v),
      LP_INVALID_ARGUMENT);
    ck("c637 abi null",
      lp_c637_cifullsuite_constant(0, nullptr),
      LP_INVALID_ARGUMENT);
    const char* str = nullptr;
    ck("c637 abi string rc",
      lp_c637_cifullsuite_string(2, &str), LP_OK);
    cks("c637 abi string doc", str,
      "docs/C637-CI-FULL-SUITE-PARAMETERS.md");
    ck("c637 abi string bad",
      lp_c637_cifullsuite_string(9, &str),
      LP_INVALID_ARGUMENT);
    int32_t d = 0;
    for (int k = 0; k < 4; k++) {
      ck("c637 abi decision rc",
        lp_c637_cifullsuite_decision(k, &d), LP_OK);
      ck("c637 abi decision", d, 1); }
    ck("c637 abi decision bad",
      lp_c637_cifullsuite_decision(9, &d),
      LP_INVALID_ARGUMENT);
    ck("c637 abi plan all",
      lp_c637_cifullsuite_plan(1,1,1,1,1,1,1,1,1,1,&d),
      LP_OK);
    ck("c637 abi plan all val", d, 1);
    ck("c637 abi plan missing",
      lp_c637_cifullsuite_plan(1,1,1,1,1,1,1,1,1,0,&d),
      LP_OK);
    ck("c637 abi plan missing val", d, 0); }
  /* C638 friends narrow panel (Android #853): behavioural
   * policy checks only — no source-scraping assertions
   * (22137145 dropped exactly that class on Android). */
  { using namespace linkpoint::friendsnarrow;
    ck("c638 narrow width constant", kNarrowPanelWidth, 360);
    ck("c638 359 scrolls",
      segmentedShouldScroll(false, SegStyle::Fill, false,
        359) ? 1 : 0, 1);
    ck("c638 360 no width scroll",
      segmentedShouldScroll(false, SegStyle::Fill, false,
        360) ? 1 : 0, 0);
    ck("c638 300 beside rail scrolls",
      segmentedShouldScroll(false, SegStyle::Fill, false,
        300) ? 1 : 0, 1);
    ck("c638 wide panel no scroll",
      segmentedShouldScroll(false, SegStyle::Fill, false,
        800) ? 1 : 0, 0);
    ck("c638 explicit scrollable wide",
      segmentedShouldScroll(true, SegStyle::Fill, false,
        1200) ? 1 : 0, 1);
    ck("c638 pivot always scrolls",
      segmentedShouldScroll(false, SegStyle::Pivot, false,
        1200) ? 1 : 0, 1);
    ck("c638 text style wide no scroll",
      segmentedShouldScroll(false, SegStyle::Text, false,
        800) ? 1 : 0, 0);
    ck("c638 adaptive compact scrolls",
      segmentedShouldScroll(false, SegStyle::Fill, true,
        800) ? 1 : 0, 1);
    ck("c638 unknown width fails safe scroll",
      segmentedShouldScroll(false, SegStyle::Fill, false,
        0) ? 1 : 0, 1);
    ck("c638 negative width fails safe scroll",
      segmentedShouldScroll(false, SegStyle::Fill, false,
        -5) ? 1 : 0, 1);
    SegmentedPlan narrow =
      planSegmented(false, SegStyle::Fill, false, 300);
    ck("c638 narrow scroll", narrow.scroll ? 1 : 0, 1);
    ck("c638 narrow unweighted",
      narrow.itemsWeighted ? 1 : 0, 0);
    ck("c638 narrow min width", narrow.itemMinW, 64);
    ck("c638 narrow min height", narrow.itemMinH, 48);
    ck("c638 narrow labels whole",
      narrow.labelsWhole ? 1 : 0, 1);
    ck("c638 narrow bring selected",
      narrow.bringSelectedIntoView ? 1 : 0, 1);
    ck("c638 narrow bring focused",
      narrow.bringFocusedIntoView ? 1 : 0, 1);
    SegmentedPlan wide =
      planSegmented(false, SegStyle::Fill, false, 800);
    ck("c638 wide no scroll", wide.scroll ? 1 : 0, 0);
    ck("c638 wide equal weight",
      wide.itemsWeighted ? 1 : 0, 1);
    ck("c638 wide no min width", wide.itemMinW, 0);
    ck("c638 wide min height", wide.itemMinH, 48);
    ck("c638 header stacked",
      kFriendsHeaderPlan.stacked ? 1 : 0, 1);
    ck("c638 header name full width",
      kFriendsHeaderPlan.nameFullPanelWidth ? 1 : 0, 1);
    ck("c638 header name not weighted sibling",
      kFriendsHeaderPlan.nameWeightedSibling ? 1 : 0, 0);
    ck("c638 header name one line",
      kFriendsHeaderPlan.nameMaxLines, 1);
    ck("c638 header name elides right",
      kFriendsHeaderPlan.nameElideRight ? 1 : 0, 1);
    ck("c638 header actions flow underneath",
      kFriendsHeaderPlan.actionsFlowUnderneath ? 1 : 0, 1);
    ck("c638 header pad h", kFriendsHeaderPlan.padH, 12);
    ck("c638 header pad v", kFriendsHeaderPlan.padV, 8);
    ck("c638 header row spacing",
      kFriendsHeaderPlan.rowSpacing, 8);
    ck("c638 header flow h spacing",
      kFriendsHeaderPlan.flowHSpacing, 8);
    ck("c638 header flow v spacing",
      kFriendsHeaderPlan.flowVSpacing, 8);
    cks("c638 header object name",
      kFriendsHeaderPlan.objectName,
      "friends_self_name_header");
    cks("c638 blank name title key",
      friendsHeaderNameKey("  ").c_str(),
      "people.friends.title");
    cks("c638 empty name title key",
      friendsHeaderNameKey("").c_str(),
      "people.friends.title");
    cks("c638 real name kept",
      friendsHeaderNameKey("Ada Resident").c_str(),
      "Ada Resident");
    NarrowPanelPlan plan = canonicalNarrowPanelPlan(300);
    ck("c638 canonical plan ok",
      validateNarrowPanelPlan(plan) == NarrowVerdict::Ok
        ? 1 : 0, 1);
    plan = canonicalNarrowPanelPlan(300);
    plan.header.nameWeightedSibling = true;
    ck("c638 weighted sibling refused",
      validateNarrowPanelPlan(plan) ==
        NarrowVerdict::NameWeightedSibling ? 1 : 0, 1);
    plan = canonicalNarrowPanelPlan(300);
    plan.header.stacked = false;
    ck("c638 side-by-side refused",
      validateNarrowPanelPlan(plan) ==
        NarrowVerdict::NameWeightedSibling ? 1 : 0, 1);
    plan = canonicalNarrowPanelPlan(300);
    plan.header.nameMaxLines = 0;
    ck("c638 multiline name refused",
      validateNarrowPanelPlan(plan) ==
        NarrowVerdict::NameMultiLineWrap ? 1 : 0, 1);
    plan = canonicalNarrowPanelPlan(300);
    plan.header.actionsFlowUnderneath = false;
    ck("c638 inline actions refused",
      validateNarrowPanelPlan(plan) ==
        NarrowVerdict::ActionsInlineStarvingName ? 1 : 0,
      1);
    plan = canonicalNarrowPanelPlan(300);
    plan.scrollDecidedByWindowWidth = true;
    ck("c638 window-width decision refused",
      validateNarrowPanelPlan(plan) ==
        NarrowVerdict::WindowWidthDecision ? 1 : 0, 1);
    plan = canonicalNarrowPanelPlan(300);
    plan.segmented.labelsWhole = false;
    ck("c638 ellipsized scroll labels refused",
      validateNarrowPanelPlan(plan) ==
        NarrowVerdict::LabelsEllipsizedInScroll ? 1 : 0, 1);
    plan = canonicalNarrowPanelPlan(300);
    plan.segmented.itemsWeighted = true;
    ck("c638 weighted scroll items refused",
      validateNarrowPanelPlan(plan) ==
        NarrowVerdict::ItemsWeightedInScroll ? 1 : 0, 1);
    plan = canonicalNarrowPanelPlan(300);
    plan.header.nameWeightedSibling = true;
    plan.scrollDecidedByWindowWidth = true;
    ck("c638 header verdict first",
      validateNarrowPanelPlan(plan) ==
        NarrowVerdict::NameWeightedSibling ? 1 : 0, 1);
    ck("c638 self-check", friendsNarrowOk638() ? 1 : 0, 1);
    int64_t v = -1;
    ck("c638 abi cycle rc",
      lp_c638_friendsnarrow_constant(1, &v), LP_OK);
    ck("c638 abi cycle", v, 638);
    ck("c638 abi width rc",
      lp_c638_friendsnarrow_constant(3, &v), LP_OK);
    ck("c638 abi width", v, 360);
    ck("c638 abi min width rc",
      lp_c638_friendsnarrow_constant(4, &v), LP_OK);
    ck("c638 abi min width", v, 64);
    ck("c638 abi bad",
      lp_c638_friendsnarrow_constant(99, &v),
      LP_INVALID_ARGUMENT);
    ck("c638 abi null",
      lp_c638_friendsnarrow_constant(0, nullptr),
      LP_INVALID_ARGUMENT);
    const char* str = nullptr;
    ck("c638 abi string rc",
      lp_c638_friendsnarrow_string(2, &str), LP_OK);
    cks("c638 abi string doc", str,
      "docs/C638-FRIENDS-NARROW-PANEL-PARAMETERS.md");
    ck("c638 abi string bad",
      lp_c638_friendsnarrow_string(9, &str),
      LP_INVALID_ARGUMENT);
    int32_t d = 0;
    for (int k = 0; k < 4; k++) {
      ck("c638 abi decision rc",
        lp_c638_friendsnarrow_decision(k, &d), LP_OK);
      ck("c638 abi decision", d, 1); }
    ck("c638 abi decision bad",
      lp_c638_friendsnarrow_decision(9, &d),
      LP_INVALID_ARGUMENT);
    ck("c638 abi plan all",
      lp_c638_friendsnarrow_plan(1,1,1,1,1,1,1,1,1,1,&d),
      LP_OK);
    ck("c638 abi plan all val", d, 1);
    ck("c638 abi plan missing",
      lp_c638_friendsnarrow_plan(1,1,1,1,1,1,1,1,1,0,&d),
      LP_OK);
    ck("c638 abi plan missing val", d, 0); }
  /* C639 friends panel wiring: behavioural state checks
   * (single owner, filter, width flips, session reset). */
  { using namespace linkpoint::friendspanel;
    FriendsPanelState st;
    ck("c639 starts probe pending", st.probePending()?1:0, 1);
    ck("c639 starts actions off", st.actionsEnabled()?1:0, 0);
    ck("c639 unknown width scrolls",
      st.segmentedPlan().scroll?1:0, 1);
    ck("c639 blank name title key",
      st.headerNameKey()==
        linkpoint::friendsnarrow::kFriendsTitleKey?1:0, 1);
    ck("c639 set name", st.setSelfName("Ada Resident")?1:0, 1);
    ck("c639 equal name suppressed",
      st.setSelfName("Ada Resident")?1:0, 0);
    ck("c639 set entries", st.setEntries(
      {{"a","Bo",true},{"b","Cy",false},{"c","Di",true}})?1:0, 1);
    ck("c639 equal entries suppressed", st.setEntries(
      {{"a","Bo",true},{"b","Cy",false},{"c","Di",true}})?1:0, 0);
    ck("c639 total", st.totalCount(), 3);
    ck("c639 online count", st.onlineCount(), 2);
    ck("c639 all visible", st.visibleCount(), 3);
    ck("c639 filter online",
      st.setFilter(FriendsFilter::Online)?1:0, 1);
    ck("c639 online visible", st.visibleCount(), 2);
    ck("c639 order preserved",
      st.visibleEntries()[1].id=="c"?1:0, 1);
    ck("c639 equal filter suppressed",
      st.setFilter(FriendsFilter::Online)?1:0, 0);
    ck("c639 filter offline",
      st.setFilter(FriendsFilter::Offline)?1:0, 1);
    ck("c639 offline visible", st.visibleCount(), 1);
    ck("c639 probe answered", st.setProbePending(false)?1:0, 1);
    ck("c639 actions on", st.actionsEnabled()?1:0, 1);
    ck("c639 narrow no flip", st.setPanelWidth(300)?1:0, 0);
    ck("c639 wide flip", st.setPanelWidth(800)?1:0, 1);
    ck("c639 fill mode", st.segmentedPlan().scroll?1:0, 0);
    ck("c639 churn suppressed", st.setPanelWidth(900)?1:0, 0);
    ck("c639 360 no flip", st.setPanelWidth(360)?1:0, 0);
    ck("c639 359 flip", st.setPanelWidth(359)?1:0, 1);
    ck("c639 reset", st.resetSessionState()?1:0, 1);
    ck("c639 reset idempotent", st.resetSessionState()?1:0, 0);
    ck("c639 reset clears", st.totalCount(), 0);
    ck("c639 reset filter",
      st.filter()==FriendsFilter::All?1:0, 1);
    ck("c639 reset pending", st.probePending()?1:0, 1);
    ck("c639 self-check", friendsPanelOk639()?1:0, 1);
    int64_t v = -1;
    ck("c639 abi cycle rc",
      lp_c639_friendspanel_constant(1, &v), LP_OK);
    ck("c639 abi cycle", v, 639);
    ck("c639 abi filters rc",
      lp_c639_friendspanel_constant(3, &v), LP_OK);
    ck("c639 abi filters", v, 3);
    ck("c639 abi bad",
      lp_c639_friendspanel_constant(99, &v),
      LP_INVALID_ARGUMENT);
    ck("c639 abi null",
      lp_c639_friendspanel_constant(0, nullptr),
      LP_INVALID_ARGUMENT);
    const char* str = nullptr;
    ck("c639 abi string rc",
      lp_c639_friendspanel_string(2, &str), LP_OK);
    cks("c639 abi string doc", str,
      "docs/C639-FRIENDS-PANEL-WIRING-PARAMETERS.md");
    ck("c639 abi string bad",
      lp_c639_friendspanel_string(9, &str),
      LP_INVALID_ARGUMENT);
    int32_t d = 0;
    for (int k = 0; k < 4; k++) {
      ck("c639 abi decision rc",
        lp_c639_friendspanel_decision(k, &d), LP_OK);
      ck("c639 abi decision", d, 1); }
    ck("c639 abi decision bad",
      lp_c639_friendspanel_decision(9, &d),
      LP_INVALID_ARGUMENT);
    ck("c639 abi plan all",
      lp_c639_friendspanel_plan(1,1,1,1,1,1,1,1,1,1,&d),
      LP_OK);
    ck("c639 abi plan all val", d, 1);
    ck("c639 abi plan missing",
      lp_c639_friendspanel_plan(1,1,1,1,1,1,1,1,1,0,&d),
      LP_OK);
    ck("c639 abi plan missing val", d, 0); }
  /* C640 render-attempt crash-recovery. */
  { using namespace linkpoint::renderattempt;
    ck("c640 ok640", renderAttemptOk640()?1:0, 1);
    ck("c640 encode experimental",
      encodeMarker(Engine::ExperimentalFilament)==
        kMarkerValue?1:0, 1);
    ck("c640 encode proven empty",
      encodeMarker(Engine::Proven).empty()?1:0, 1);
    ck("c640 encode unavailable empty",
      encodeMarker(Engine::Unavailable).empty()?1:0, 1);
    auto rec = planStartup(kMarkerValue, true, Tier::Full);
    ck("c640 leftover recovers", rec.recover?1:0, 1);
    ck("c640 recover reverts optin", rec.optInAfter?1:0, 0);
    ck("c640 recover proven engine",
      rec.engine==Engine::Proven?1:0, 1);
    ck("c640 recover clears marker", rec.clearMarker?1:0, 1);
    ck("c640 recover detail named",
      rec.detail.find("Vulkan")!=std::string::npos?1:0, 1);
    auto stale = planStartup(kMarkerValue, false, Tier::Full);
    ck("c640 stale no recover", stale.recover?1:0, 0);
    ck("c640 stale clears", stale.clearMarker?1:0, 1);
    auto bad = planStartup("garbage", true, Tier::Full);
    ck("c640 malformed no recover", bad.recover?1:0, 0);
    ck("c640 malformed keeps optin", bad.optInAfter?1:0, 1);
    ck("c640 malformed clears", bad.clearMarker?1:0, 1);
    auto none = planStartup("", true, Tier::Full);
    ck("c640 no marker no clear", none.clearMarker?1:0, 0);
    ck("c640 no marker experimental",
      none.engine==Engine::ExperimentalFilament?1:0, 1);
    auto red = planStartup("", true, Tier::Reduced);
    ck("c640 reduced never experimental",
      red.engine==Engine::Proven?1:0, 1);
    auto begin = beginAttempt(Engine::ExperimentalFilament);
    ck("c640 begin writes", begin.write?1:0, 1);
    ck("c640 begin syncs", begin.sync?1:0, 1);
    ck("c640 begin value", begin.value==kMarkerValue?1:0, 1);
    ck("c640 begin proven no write",
      beginAttempt(Engine::Proven).write?1:0, 0);
    ck("c640 complete clears syncs",
      completeAttempt(kMarkerValue).clear &&
        completeAttempt(kMarkerValue).sync?1:0, 1);
    ck("c640 complete empty noop",
      completeAttempt("").clear?1:0, 0);
    ck("c640 optin off clears",
      optInSwitched(false, kMarkerValue).clear?1:0, 1);
    ck("c640 optin on keeps",
      optInSwitched(true, kMarkerValue).clear?1:0, 0);
    auto fb = planInitResult(Engine::ExperimentalFilament,
                             Tier::Full, true, false);
    ck("c640 staged fail fallback",
      fb.outcome==InitOutcome::FallbackProvenReduced?1:0, 1);
    ck("c640 fallback proven reduced",
      fb.engine==Engine::Proven && fb.tier==Tier::Reduced?1:0, 1);
    ck("c640 fallback banner clears",
      fb.banner && fb.clearMarker?1:0, 1);
    auto un = planInitResult(Engine::Proven, Tier::Full,
                             true, false);
    ck("c640 proven fail unavailable",
      un.outcome==InitOutcome::Unavailable?1:0, 1);
    auto cx = planInitResult(Engine::ExperimentalFilament,
                             Tier::Full, true, true);
    ck("c640 cancel not failure",
      cx.outcome==InitOutcome::Cancelled?1:0, 1);
    ck("c640 cancel keeps marker", cx.clearMarker?1:0, 0);
    auto okInit = planInitResult(
        Engine::ExperimentalFilament, Tier::Full, false, false);
    ck("c640 ready clears marker",
      okInit.outcome==InitOutcome::Ready &&
        okInit.clearMarker?1:0, 1);
    auto opt = planOptionalStaging(
        {{"broken", false, false}, {"good", true, false},
         {"also", true, false}});
    ck("c640 optional skips broken",
      opt.skipped.size()==1 && opt.skipped[0]=="broken"?1:0, 1);
    ck("c640 optional attaches rest",
      opt.attached.size()==2?1:0, 1);
    ck("c640 optional engine usable", opt.engineUsable?1:0, 1);
    auto optCx = planOptionalStaging(
        {{"a", true, false}, {"b", false, true},
         {"c", true, false}});
    ck("c640 optional cancel propagates",
      optCx.cancelled?1:0, 1);
    ck("c640 optional cancel stops staging",
      optCx.attached.size()==1?1:0, 1);
    int64_t v = 0;
    ck("c640 abi cycle rc",
      lp_c640_renderattempt_constant(1, &v), LP_OK);
    ck("c640 abi cycle", v, 640);
    ck("c640 abi decisions rc",
      lp_c640_renderattempt_constant(2, &v), LP_OK);
    ck("c640 abi decisions", v, 4);
    ck("c640 abi bad",
      lp_c640_renderattempt_constant(99, &v),
      LP_INVALID_ARGUMENT);
    ck("c640 abi null",
      lp_c640_renderattempt_constant(0, nullptr),
      LP_INVALID_ARGUMENT);
    const char* str = nullptr;
    ck("c640 abi string rc",
      lp_c640_renderattempt_string(1, &str), LP_OK);
    cks("c640 abi string key", str,
      "linkpoint.renderAttemptInProgress");
    ck("c640 abi string bad",
      lp_c640_renderattempt_string(9, &str),
      LP_INVALID_ARGUMENT);
    int32_t d = 0;
    for (int k = 0; k < 4; k++) {
      ck("c640 abi decision rc",
        lp_c640_renderattempt_decision(k, &d), LP_OK);
      ck("c640 abi decision", d, 1); }
    ck("c640 abi decision bad",
      lp_c640_renderattempt_decision(9, &d),
      LP_INVALID_ARGUMENT);
    ck("c640 abi plan all",
      lp_c640_renderattempt_plan(1,1,1,1,1,1,1,1,1,1,&d),
      LP_OK);
    ck("c640 abi plan all val", d, 1);
    ck("c640 abi plan missing",
      lp_c640_renderattempt_plan(1,1,1,1,1,1,1,1,1,0,&d),
      LP_OK);
    ck("c640 abi plan missing val", d, 0); }
  /* C641 render-attempt durability. */
  { using namespace linkpoint::renderdurability;
    using namespace linkpoint::renderattempt;
    ck("c641 ok641", renderDurabilityOk641()?1:0, 1);
    ck("c641 cycle", linkpoint::renderdurability::kCycle, 641);
    auto stale = planStartupDurable(kMarkerValue, false, Tier::Full);
    ck("c641 stale clears", stale.clearMarker?1:0, 1);
    ck("c641 stale syncs", stale.sync?1:0, 1);
    ck("c641 stale no optin write", stale.writeOptIn?1:0, 0);
    auto bad = planStartupDurable("garbage", true, Tier::Full);
    ck("c641 malformed clears", bad.clearMarker?1:0, 1);
    ck("c641 malformed syncs", bad.sync?1:0, 1);
    ck("c641 malformed no revert", bad.writeOptIn?1:0, 0);
    auto rec = planStartupDurable(kMarkerValue, true, Tier::Full);
    ck("c641 recover clears", rec.clearMarker?1:0, 1);
    ck("c641 recover writes optin", rec.writeOptIn?1:0, 1);
    ck("c641 recover optin off", rec.optInValue?1:0, 0);
    ck("c641 recover syncs once", rec.sync?1:0, 1);
    auto clean = planStartupDurable("", true, Tier::Full);
    ck("c641 clean no clear", clean.clearMarker?1:0, 0);
    ck("c641 clean no write", clean.writeOptIn?1:0, 0);
    ck("c641 clean no sync", clean.sync?1:0, 0);
    auto cleanOff = planStartupDurable("", false, Tier::Reduced);
    ck("c641 clean reduced no sync", cleanOff.sync?1:0, 0);
    auto off = planOptInToggle(false, "");
    ck("c641 toggle off writes", off.writeOptIn?1:0, 1);
    ck("c641 toggle off value", off.optInValue?1:0, 0);
    ck("c641 toggle off syncs bare", off.sync?1:0, 1);
    ck("c641 toggle off no marker", off.clearMarker?1:0, 0);
    auto on = planOptInToggle(true, "");
    ck("c641 toggle on value", on.optInValue?1:0, 1);
    ck("c641 toggle on syncs bare", on.sync?1:0, 1);
    auto offM = planOptInToggle(false, kMarkerValue);
    ck("c641 toggle off clears marker", offM.clearMarker?1:0, 1);
    ck("c641 toggle off marked syncs", offM.sync?1:0, 1);
    auto onM = planOptInToggle(true, kMarkerValue);
    ck("c641 toggle on keeps marker", onM.clearMarker?1:0, 0);
    ck("c641 toggle on marked syncs", onM.sync?1:0, 1);
    auto begin = planBeginDurable(Engine::ExperimentalFilament);
    ck("c641 begin writes", begin.writeMarker?1:0, 1);
    ck("c641 begin value", begin.markerValue==kMarkerValue?1:0, 1);
    ck("c641 begin syncs", begin.sync?1:0, 1);
    ck("c641 begin sync before native", begin.syncBeforeNative?1:0, 1);
    ck("c641 begin gated on sync", begin.proceedOnlyIfSyncOk?1:0, 1);
    auto beginP = planBeginDurable(Engine::Proven);
    ck("c641 begin proven no write", beginP.writeMarker?1:0, 0);
    ck("c641 begin proven no sync", beginP.sync?1:0, 0);
    auto done = planCompleteDurable(kMarkerValue);
    ck("c641 complete clears", done.clearMarker?1:0, 1);
    ck("c641 complete syncs", done.sync?1:0, 1);
    auto doneE = planCompleteDurable("");
    ck("c641 complete empty noop", doneE.clearMarker?1:0, 0);
    ck("c641 complete empty no sync", doneE.sync?1:0, 0);
    auto bf = syncVerdict(Op::Begin, false);
    ck("c641 begin syncfail no native", bf.proceedNative?1:0, 0);
    ck("c641 begin syncfail proven", bf.useProven?1:0, 1);
    ck("c641 begin syncfail banner", bf.banner?1:0, 1);
    ck("c641 begin syncfail surfaces", bf.surfaceFailure?1:0, 1);
    ck("c641 begin syncfail not durable", bf.durable?1:0, 0);
    auto bok = syncVerdict(Op::Begin, true);
    ck("c641 begin syncok durable", bok.durable?1:0, 1);
    ck("c641 begin syncok native", bok.proceedNative?1:0, 1);
    ck("c641 begin syncok quiet", bok.surfaceFailure?1:0, 0);
    auto sf = syncVerdict(Op::Startup, false);
    ck("c641 startup syncfail keeps", sf.keepInMemoryDecision?1:0, 1);
    ck("c641 startup syncfail proven", sf.useProven?1:0, 1);
    ck("c641 startup syncfail surfaces", sf.surfaceFailure?1:0, 1);
    auto tf = syncVerdict(Op::OptInToggle, false);
    ck("c641 toggle syncfail keeps", tf.keepInMemoryDecision?1:0, 1);
    ck("c641 toggle syncfail no proven", tf.useProven?1:0, 0);
    auto cf = syncVerdict(Op::Complete, false);
    ck("c641 complete syncfail keeps", cf.keepInMemoryDecision?1:0, 1);
    ck("c641 complete syncfail surfaces", cf.surfaceFailure?1:0, 1);
    /* Qt consumer audit: both sync points wired. */
    const std::string mainCpp = slurp("src/main.cpp");
    auto countIn = [&](const char* needle) {
      int n = 0; size_t pos = 0;
      while ((pos = mainCpp.find(needle, pos)) !=
             std::string::npos) { n++; pos++; }
      return n; };
    ck("c641 main startup plan", countIn("planStartupDurable"), 1);
    ck("c641 main toggle plan", countIn("planOptInToggle"), 1);
    ck("c641 main sync points", countIn("settings.sync()"), 2);
    ck("c641 main warns", countIn("qWarning"), 2);
    ck("c641 main status checked",
      countIn("settings.status()") >= 2 ? 1 : 0, 1);
    int64_t v = 0;
    ck("c641 abi cycle rc",
      lp_c641_renderdurability_constant(1, &v), LP_OK);
    ck("c641 abi cycle", v, 641);
    ck("c641 abi decisions rc",
      lp_c641_renderdurability_constant(2, &v), LP_OK);
    ck("c641 abi decisions", v, 4);
    ck("c641 abi bad",
      lp_c641_renderdurability_constant(99, &v),
      LP_INVALID_ARGUMENT);
    ck("c641 abi null",
      lp_c641_renderdurability_constant(0, nullptr),
      LP_INVALID_ARGUMENT);
    const char* str = nullptr;
    ck("c641 abi string rc",
      lp_c641_renderdurability_string(3, &str), LP_OK);
    cks("c641 abi origin", str, "15918e72da5b");
    ck("c641 abi string bad",
      lp_c641_renderdurability_string(9, &str),
      LP_INVALID_ARGUMENT);
    int32_t d = 0;
    for (int k = 0; k < 4; k++) {
      ck("c641 abi decision rc",
        lp_c641_renderdurability_decision(k, &d), LP_OK);
      ck("c641 abi decision", d, 1); }
    ck("c641 abi decision bad",
      lp_c641_renderdurability_decision(9, &d),
      LP_INVALID_ARGUMENT);
    ck("c641 abi plan all",
      lp_c641_renderdurability_plan(1,1,1,1,1,1,1,1,1,1,&d),
      LP_OK);
    ck("c641 abi plan all val", d, 1);
    ck("c641 abi plan missing",
      lp_c641_renderdurability_plan(1,1,1,1,1,1,1,1,1,0,&d),
      LP_OK);
    ck("c641 abi plan missing val", d, 0); }
  /* C642 render-attempt gate. */
  { using namespace linkpoint::renderattemptgate;
    using E = linkpoint::renderattempt::Engine;
    ck("c642 ok642", renderAttemptGateOk642()?1:0, 1);
    ck("c642 cycle", kCycle, 642);
    Gate g;
    auto b = g.begin(E::ExperimentalFilament, true);
    ck("c642 begin accepted", b.accepted?1:0, 1);
    ck("c642 begin writes", b.writeMarker?1:0, 1);
    ck("c642 begin syncs", b.sync?1:0, 1);
    ck("c642 begin no native yet", b.proceedNative?1:0, 0);
    ck("c642 begin arming", (int)b.state, (int)State::Arming);
    ck("c642 in flight", g.inFlight()?1:0, 1);
    auto dup = g.begin(E::ExperimentalFilament, true);
    ck("c642 dup refused", dup.accepted?1:0, 0);
    ck("c642 dup no write", dup.writeMarker?1:0, 0);
    auto strayArming = g.resolve(Outcome::Ready);
    ck("c642 resolve arming refused", strayArming.accepted?1:0, 0);
    ck("c642 resolve arming no clear", strayArming.clearMarker?1:0, 0);
    ck("c642 reset in flight refused", g.reset()?1:0, 0);
    auto c = g.confirmBegin(true);
    ck("c642 confirm proceeds", c.proceedNative?1:0, 1);
    ck("c642 confirm armed", (int)c.state, (int)State::ArmedExperimental);
    ck("c642 marker armed", g.markerArmed()?1:0, 1);
    auto f = g.resolve(Outcome::Failed);
    ck("c642 exp fail fallback", f.proceedFallback?1:0, 1);
    ck("c642 exp fail keeps marker", f.keepMarker?1:0, 1);
    ck("c642 exp fail no clear", f.clearMarker?1:0, 0);
    ck("c642 exp fail banner", f.banner?1:0, 1);
    ck("c642 fallback state", (int)f.state, (int)State::ArmedFallback);
    auto fr = g.resolve(Outcome::Ready);
    ck("c642 fallback ready clears", fr.clearMarker?1:0, 1);
    ck("c642 fallback ready syncs", fr.sync?1:0, 1);
    ck("c642 fallback reduced", (int)fr.state, (int)State::FallbackReduced);
    ck("c642 fallback marker gone", g.markerArmed()?1:0, 0);
    ck("c642 fallback banner", fr.banner?1:0, 1);
    Gate both;
    both.begin(E::ExperimentalFilament, true);
    both.confirmBegin(true);
    both.resolve(Outcome::Failed);
    auto bf2 = both.resolve(Outcome::Failed);
    ck("c642 both fail unavailable", (int)bf2.state, (int)State::Unavailable);
    ck("c642 both fail keeps marker", bf2.keepMarker?1:0, 1);
    ck("c642 both fail no clear", bf2.clearMarker?1:0, 0);
    ck("c642 both fail marker armed", both.markerArmed()?1:0, 1);
    auto retry = both.begin(E::ExperimentalFilament, true);
    ck("c642 unavailable retry refused", retry.accepted?1:0, 0);
    ck("c642 reset terminal", both.reset()?1:0, 1);
    auto again = both.begin(E::ExperimentalFilament, true);
    ck("c642 begin after reset", again.accepted?1:0, 1);
    Gate blocked;
    blocked.begin(E::ExperimentalFilament, true);
    auto bv = blocked.confirmBegin(false);
    ck("c642 syncfail no native", bv.proceedNative?1:0, 0);
    ck("c642 syncfail clears memory", bv.clearMarker?1:0, 1);
    ck("c642 syncfail syncs clear", bv.sync?1:0, 1);
    ck("c642 syncfail proven", bv.useProven?1:0, 1);
    ck("c642 syncfail banner", bv.banner?1:0, 1);
    ck("c642 syncfail surfaces", bv.surfaceFailure?1:0, 1);
    ck("c642 syncfail idle", (int)bv.state, (int)State::Idle);
    ck("c642 syncfail not in flight", blocked.inFlight()?1:0, 0);
    Gate proven;
    auto pb = proven.begin(E::Proven, true);
    ck("c642 proven proceeds", pb.proceedNative?1:0, 1);
    ck("c642 proven no marker", pb.writeMarker?1:0, 0);
    auto pf = proven.resolve(Outcome::Failed);
    ck("c642 proven fail unavailable", (int)pf.state, (int)State::Unavailable);
    ck("c642 proven fail no clear", pf.clearMarker?1:0, 0);
    ck("c642 proven fail no keep", pf.keepMarker?1:0, 0);
    Gate provenOk;
    provenOk.begin(E::Proven, true);
    auto pr = provenOk.resolve(Outcome::Ready);
    ck("c642 proven ready", (int)pr.state, (int)State::Ready);
    ck("c642 proven ready no clear", pr.clearMarker?1:0, 0);
    Gate cancelled;
    cancelled.begin(E::ExperimentalFilament, true);
    cancelled.confirmBegin(true);
    auto cx = cancelled.resolve(Outcome::Cancelled);
    ck("c642 cancel keeps marker", cx.keepMarker?1:0, 1);
    ck("c642 cancel no clear", cx.clearMarker?1:0, 0);
    ck("c642 cancel state", (int)cx.state, (int)State::Cancelled);
    auto rebegin = cancelled.begin(E::ExperimentalFilament, true);
    ck("c642 rebegin after cancel", rebegin.accepted?1:0, 1);
    Gate idle;
    auto stray = idle.resolve(Outcome::Ready);
    ck("c642 stray resolve refused", stray.accepted?1:0, 0);
    ck("c642 stray no clear", stray.clearMarker?1:0, 0);
    auto noSession = idle.begin(E::ExperimentalFilament, false);
    ck("c642 no session refused", noSession.accepted?1:0, 0);
    ck("c642 no session no write", noSession.writeMarker?1:0, 0);
    auto unavail = idle.begin(E::Unavailable, true);
    ck("c642 unavailable engine refused", unavail.accepted?1:0, 0);
    Gate defer;
    defer.begin(E::ExperimentalFilament, true);
    defer.confirmBegin(true);
    ck("c642 optoff midflight defers", defer.optInSwitched(false)?1:0, 0);
    ck("c642 optoff pending", defer.pendingOptInOff()?1:0, 1);
    defer.resolve(Outcome::Failed);
    auto df = defer.resolve(Outcome::Failed);
    ck("c642 optoff terminal clears", df.clearMarker?1:0, 1);
    ck("c642 optoff terminal no keep", df.keepMarker?1:0, 0);
    Gate idleOff;
    ck("c642 optoff idle clears now", idleOff.optInSwitched(false)?1:0, 1);
    ck("c642 opton never clears", idleOff.optInSwitched(true)?1:0, 0);
    /* Qt consumer audit. */
    const std::string widgetCpp = slurp("src/ViewportHostWidget.cpp");
    const std::string widgetH = slurp("include/linkpoint_linux/ViewportHostWidget.h");
    const std::string mainCpp2 = slurp("src/main.cpp");
    const std::string cmake = slurp("CMakeLists.txt");
    auto countText = [](const std::string& text, const char* needle) {
      int n = 0; size_t pos = 0;
      while ((pos = text.find(needle, pos)) != std::string::npos) { n++; pos++; }
      return n; };
    ck("c642 widget begin def", countText(widgetCpp, "beginRenderAttempt"), 1);
    ck("c642 widget resolve def", countText(widgetCpp, "resolveRenderAttempt"), 1);
    ck("c642 widget gate include", countText(widgetH, "RenderAttemptGatePolicy.h"), 1);
    ck("c642 widget property", countText(widgetH, "renderAttemptInFlight"), 5);
    ck("c642 main defers clear", countText(mainCpp2, "renderAttemptInFlight()"), 1);
    ck("c642 cmake lists gate", countText(cmake, "RenderAttemptGatePolicy.h"), 1);
    int64_t v = 0;
    ck("c642 abi cycle rc", lp_c642_renderattemptgate_constant(1, &v), LP_OK);
    ck("c642 abi cycle", v, 642);
    ck("c642 abi decisions rc", lp_c642_renderattemptgate_constant(2, &v), LP_OK);
    ck("c642 abi decisions", v, 4);
    ck("c642 abi bad", lp_c642_renderattemptgate_constant(99, &v), LP_INVALID_ARGUMENT);
    ck("c642 abi null", lp_c642_renderattemptgate_constant(0, nullptr), LP_INVALID_ARGUMENT);
    const char* str = nullptr;
    ck("c642 abi string rc", lp_c642_renderattemptgate_string(3, &str), LP_OK);
    cks("c642 abi origin", str, "829cad7050db");
    ck("c642 abi string bad", lp_c642_renderattemptgate_string(9, &str), LP_INVALID_ARGUMENT);
    int32_t d = 0;
    for (int k = 0; k < 4; k++) {
      ck("c642 abi decision rc", lp_c642_renderattemptgate_decision(k, &d), LP_OK);
      ck("c642 abi decision", d, 1); }
    ck("c642 abi decision bad", lp_c642_renderattemptgate_decision(9, &d), LP_INVALID_ARGUMENT);
    ck("c642 abi plan all", lp_c642_renderattemptgate_plan(1,1,1,1,1,1,1,1,1,1,&d), LP_OK);
    ck("c642 abi plan all val", d, 1);
    ck("c642 abi plan missing", lp_c642_renderattemptgate_plan(1,1,1,1,1,1,1,1,1,0,&d), LP_OK);
    ck("c642 abi plan missing val", d, 0); }
  /* C643 Qt render-attempt consumer. */
  { using namespace linkpoint::renderattemptconsumer;
    namespace rg = linkpoint::renderattemptgate;
    using E = linkpoint::renderattempt::Engine;
    ck("c643 ok643", renderAttemptConsumerOk643()?1:0, 1);
    ck("c643 cycle", kCycle, 643);
    ck("c643 directive refused", (int)Directive::Refused, 0);
    ck("c643 directive fallback", (int)Directive::StartProvenFallback, 3);
    ck("c643 directive markerfail", (int)Directive::StartProvenAfterMarkerFailure, 4);
    ck("c643 directive unavailable", (int)Directive::Unavailable, 7);
    ck("c643 notice none", (int)Notice::None, 0);
    ck("c643 notice fallback", (int)Notice::FallbackReduced, 1);
    /* Experimental happy path. */
    rg::Gate g;
    auto b = g.begin(E::ExperimentalFilament, true);
    ck("c643 begin exp directive", (int)directiveForBegin(b, E::ExperimentalFilament), (int)Directive::StartExperimental);
    auto c = g.confirmBegin(true);
    ck("c643 confirm directive", (int)directiveForConfirm(c), (int)Directive::StartExperimental);
    auto r = g.resolve(rg::Outcome::Ready);
    ck("c643 ready directive", (int)directiveForResolve(r, rg::Outcome::Ready), (int)Directive::SurfaceReady);
    ck("c643 ready notice", (int)noticeForDirective(Directive::SurfaceReady, false), (int)Notice::None);
    ck("c643 surface ready allowed", surfaceAllowed(true, g.state())?1:0, 1);
    ck("c643 surface ready no session", surfaceAllowed(false, g.state())?1:0, 0);
    /* Fallback path: directive the c642 void swallowed. */
    rg::Gate g2;
    g2.begin(E::ExperimentalFilament, true);
    g2.confirmBegin(true);
    auto f = g2.resolve(rg::Outcome::Failed);
    ck("c643 fallback directive", (int)directiveForResolve(f, rg::Outcome::Failed), (int)Directive::StartProvenFallback);
    ck("c643 fallback surface not yet", surfaceAllowed(true, g2.state())?1:0, 0);
    auto fr = g2.resolve(rg::Outcome::Ready);
    ck("c643 fallback ready directive", (int)directiveForResolve(fr, rg::Outcome::Ready), (int)Directive::SurfaceReadyReduced);
    ck("c643 fallback notice", (int)noticeForDirective(Directive::SurfaceReadyReduced, false), (int)Notice::FallbackReduced);
    ck("c643 fallback surface allowed", surfaceAllowed(true, g2.state())?1:0, 1);
    cks("c643 fallback source", noticeSource(Notice::FallbackReduced), "Experimental Filament engine unavailable; proven engine in use.");
    /* Both fail -> Unavailable, reset triggers. */
    rg::Gate g3;
    g3.begin(E::ExperimentalFilament, true);
    g3.confirmBegin(true);
    g3.resolve(rg::Outcome::Failed);
    auto both = g3.resolve(rg::Outcome::Failed);
    ck("c643 both directive", (int)directiveForResolve(both, rg::Outcome::Failed), (int)Directive::Unavailable);
    ck("c643 both notice", (int)noticeForDirective(Directive::Unavailable, both.keepMarker), (int)Notice::Unavailable);
    ck("c643 both surface refused", surfaceAllowed(true, g3.state())?1:0, 0);
    ck("c643 reset new session", shouldReset(ResetTrigger::NewSession, false, g3.state())?1:0, 1);
    ck("c643 reset optin toggle", shouldReset(ResetTrigger::OptInToggle, false, g3.state())?1:0, 1);
    ck("c643 reset explicit", shouldReset(ResetTrigger::ExplicitRetry, false, g3.state())?1:0, 1);
    ck("c643 no reset session end", shouldReset(ResetTrigger::SessionEnd, false, g3.state())?1:0, 0);
    ck("c643 reset works", g3.reset()?1:0, 1);
    ck("c643 begin after reset", g3.begin(E::ExperimentalFilament, true).accepted?1:0, 1);
    ck("c643 no reset in flight", shouldReset(ResetTrigger::NewSession, true, g3.state())?1:0, 0);
    ck("c643 no reset idle", shouldReset(ResetTrigger::NewSession, false, rg::State::Idle)?1:0, 0);
    /* Marker sync failure distinct from refusal. */
    rg::Gate g4;
    g4.begin(E::ExperimentalFilament, true);
    auto blocked = g4.confirmBegin(false);
    ck("c643 markerfail directive", (int)directiveForConfirm(blocked), (int)Directive::StartProvenAfterMarkerFailure);
    ck("c643 markerfail notice", (int)noticeForDirective(Directive::StartProvenAfterMarkerFailure, false), (int)Notice::MarkerNotDurable);
    ck("c643 markerfail not refused", (int)directiveForConfirm(blocked) != (int)Directive::Refused, 1);
    /* Proven begin + failure. */
    rg::Gate g5;
    auto pb = g5.begin(E::Proven, true);
    ck("c643 proven directive", (int)directiveForBegin(pb, E::Proven), (int)Directive::StartProven);
    auto pf = g5.resolve(rg::Outcome::Failed);
    ck("c643 proven fail directive", (int)directiveForResolve(pf, rg::Outcome::Failed), (int)Directive::Unavailable);
    /* Refusals + invalid outcome. */
    rg::Gate g6;
    auto stray = g6.resolve(rg::Outcome::Ready);
    ck("c643 stray refused", (int)directiveForResolve(stray, rg::Outcome::Ready), (int)Directive::Refused);
    auto noSess = g6.begin(E::ExperimentalFilament, false);
    ck("c643 no session refused", (int)directiveForBegin(noSess, E::ExperimentalFilament), (int)Directive::Refused);
    ck("c643 outcome 0 valid", validOutcome(0)?1:0, 1);
    ck("c643 outcome 2 valid", validOutcome(2)?1:0, 1);
    ck("c643 outcome 3 invalid", validOutcome(3)?1:0, 0);
    ck("c643 outcome -1 invalid", validOutcome(-1)?1:0, 0);
    /* Cancelled notice only when marker kept. */
    ck("c643 cancelled kept notice", (int)noticeForDirective(Directive::Cancelled, true), (int)Notice::CancelledMarkerKept);
    ck("c643 cancelled cleared notice", (int)noticeForDirective(Directive::Cancelled, false), (int)Notice::None);
    cks("c643 none source", noticeSource(Notice::None), "");
    ck("c643 unavailable source nonempty", noticeSource(Notice::Unavailable)[0] != 0, 1);
    ck("c643 marker source nonempty", noticeSource(Notice::MarkerNotDurable)[0] != 0, 1);
    ck("c643 cancelled source nonempty", noticeSource(Notice::CancelledMarkerKept)[0] != 0, 1);
    /* Surface gate states. */
    ck("c643 surface idle refused", surfaceAllowed(true, rg::State::Idle)?1:0, 0);
    ck("c643 surface armed refused", surfaceAllowed(true, rg::State::ArmedExperimental)?1:0, 0);
    ck("c643 surface fallback armed refused", surfaceAllowed(true, rg::State::ArmedFallback)?1:0, 0);
    ck("c643 surface cancelled refused", surfaceAllowed(true, rg::State::Cancelled)?1:0, 0);
    /* Qt consumer audit. */
    const std::string wCpp = slurp("src/ViewportHostWidget.cpp");
    const std::string wH = slurp("include/linkpoint_linux/ViewportHostWidget.h");
    const std::string cmk = slurp("CMakeLists.txt");
    auto countText2 = [](const std::string& text, const char* needle) {
      int n = 0; size_t pos = 0;
      while ((pos = text.find(needle, pos)) != std::string::npos) { n++; pos++; }
      return n; };
    ck("c643 widget begin int", countText2(wCpp, "int ViewportHostWidget::beginRenderAttempt"), 1);
    ck("c643 widget resolve int", countText2(wCpp, "int ViewportHostWidget::resolveRenderAttempt"), 1);
    ck("c643 widget no void resolve", countText2(wCpp, "void ViewportHostWidget::resolveRenderAttempt"), 0);
    ck("c643 widget consumer include", countText2(wH, "RenderAttemptConsumerPolicy.h"), 1);
    ck("c643 widget notice property", countText2(wH, "renderAttemptNotice"), 5);
    ck("c643 widget state property", countText2(wH, "renderAttemptState"), 5);
    ck("c643 widget surface gate", countText2(wCpp, "surfaceAllowed"), 1);
    ck("c643 widget valid outcome", countText2(wCpp, "validOutcome"), 1);
    ck("c643 widget reset triggers", countText2(wCpp, "shouldReset"), 2);
    ck("c643 widget notice source", countText2(wCpp, "noticeSource"), 1);
    ck("c643 cmake lists consumer", countText2(cmk, "RenderAttemptConsumerPolicy.h"), 1);
    int64_t v = 0;
    ck("c643 abi cycle rc", lp_c643_renderconsumer_constant(1, &v), LP_OK);
    ck("c643 abi cycle", v, 643);
    ck("c643 abi decisions rc", lp_c643_renderconsumer_constant(2, &v), LP_OK);
    ck("c643 abi decisions", v, 4);
    ck("c643 abi bad", lp_c643_renderconsumer_constant(99, &v), LP_INVALID_ARGUMENT);
    ck("c643 abi null", lp_c643_renderconsumer_constant(0, nullptr), LP_INVALID_ARGUMENT);
    const char* str = nullptr;
    ck("c643 abi string rc", lp_c643_renderconsumer_string(2, &str), LP_OK);
    cks("c643 abi fallback name", str, "StartProvenFallback");
    ck("c643 abi string bad", lp_c643_renderconsumer_string(9, &str), LP_INVALID_ARGUMENT);
    int32_t d = 0;
    for (int k = 0; k < 4; k++) {
      ck("c643 abi decision rc", lp_c643_renderconsumer_decision(k, &d), LP_OK);
      ck("c643 abi decision", d, 1); }
    ck("c643 abi decision bad", lp_c643_renderconsumer_decision(9, &d), LP_INVALID_ARGUMENT);
    ck("c643 abi plan all", lp_c643_renderconsumer_plan(1,1,1,1,1,1,1,1,1,1,&d), LP_OK);
    ck("c643 abi plan all val", d, 1);
    ck("c643 abi plan missing", lp_c643_renderconsumer_plan(1,1,1,1,1,1,1,1,1,0,&d), LP_OK);
    ck("c643 abi plan missing val", d, 0); }
  /* C644 render-attempt surface lifecycle. */
  { using namespace linkpoint::renderattemptsurface;
    namespace rc = linkpoint::renderattemptconsumer;
    namespace rg = linkpoint::renderattemptgate;
    using E = linkpoint::renderattempt::Engine;
    ck("c644 ok644", renderAttemptSurfaceOk644()?1:0, 1);
    ck("c644 cycle", kCycle, 644);
    ck("c644 retry directive", (int)Directive::RetryArmed, 9);
    ck("c644 clear notice", (int)Notice::MarkerClearNotDurable, 5);
    /* Atomic surface: resolve owns the write. */
    ck("c644 surface ready", surfaceAfterResolve(Directive::SurfaceReady, true)?1:0, 1);
    ck("c644 surface reduced", surfaceAfterResolve(Directive::SurfaceReadyReduced, true)?1:0, 1);
    ck("c644 surface ready no session", surfaceAfterResolve(Directive::SurfaceReady, false)?1:0, 0);
    ck("c644 surface fallback armed", surfaceAfterResolve(Directive::StartProvenFallback, true)?1:0, 0);
    ck("c644 surface unavailable", surfaceAfterResolve(Directive::Unavailable, true)?1:0, 0);
    ck("c644 surface cancelled", surfaceAfterResolve(Directive::Cancelled, true)?1:0, 0);
    ck("c644 surface refused", surfaceAfterResolve(Directive::Refused, true)?1:0, 0);
    ck("c644 surface retry armed", surfaceAfterResolve(Directive::RetryArmed, true)?1:0, 0);
    /* Accepted begin retires previous surface. */
    ck("c644 begin clears surface", surfaceAfterBegin(true, true)?1:0, 0);
    ck("c644 begin no surface", surfaceAfterBegin(true, false)?1:0, 0);
    ck("c644 refused begin keeps", surfaceAfterBegin(false, true)?1:0, 1);
    ck("c644 refused begin none", surfaceAfterBegin(false, false)?1:0, 0);
    /* Reset retires surface. */
    ck("c644 reset clears surface", surfaceAfterReset(true, true)?1:0, 0);
    ck("c644 no reset keeps", surfaceAfterReset(false, true)?1:0, 1);
    ck("c644 reset none", surfaceAfterReset(true, false)?1:0, 0);
    /* Invariant. */
    ck("c644 invariant ready", surfaceInvariant(true, State::Ready, true)?1:0, 1);
    ck("c644 invariant reduced", surfaceInvariant(true, State::FallbackReduced, true)?1:0, 1);
    ck("c644 invariant idle surface", surfaceInvariant(true, State::Idle, true)?1:0, 0);
    ck("c644 invariant armed surface", surfaceInvariant(true, State::ArmedProven, true)?1:0, 0);
    ck("c644 invariant no session", surfaceInvariant(false, State::Ready, true)?1:0, 0);
    ck("c644 invariant no surface", surfaceInvariant(false, State::Idle, false)?1:0, 1);
    /* Full gate sequence: ready, re-begin, fail, retry. */
    rg::Gate g;
    g.begin(E::Proven, true);
    auto r = g.resolve(rg::Outcome::Ready);
    ck("c644 seq ready directive", (int)rc::directiveForResolve(r, rg::Outcome::Ready), (int)Directive::SurfaceReady);
    ck("c644 seq surface set", surfaceAfterResolve(Directive::SurfaceReady, true)?1:0, 1);
    auto rb = g.begin(E::Proven, true);
    ck("c644 seq rebegin accepted", rb.accepted?1:0, 1);
    ck("c644 seq rebegin clears", surfaceAfterBegin(rb.accepted, true)?1:0, 0);
    auto pf = g.resolve(rg::Outcome::Failed);
    ck("c644 seq proven fail", (int)rc::directiveForResolve(pf, rg::Outcome::Failed), (int)Directive::Unavailable);
    ck("c644 seq retry allowed", retryAllowed(g.state(), true, g.inFlight())?1:0, 1);
    ck("c644 seq retry directive", (int)directiveForRetry(true), (int)Directive::RetryArmed);
    ck("c644 seq reset", g.reset()?1:0, 1);
    ck("c644 seq begin after retry", g.begin(E::Proven, true).accepted?1:0, 1);
    /* Retry gating. */
    ck("c644 retry unavailable", retryAllowed(State::Unavailable, true, false)?1:0, 1);
    ck("c644 retry cancelled", retryAllowed(State::Cancelled, true, false)?1:0, 1);
    ck("c644 retry ready refused", retryAllowed(State::Ready, true, false)?1:0, 0);
    ck("c644 retry reduced refused", retryAllowed(State::FallbackReduced, true, false)?1:0, 0);
    ck("c644 retry idle refused", retryAllowed(State::Idle, true, false)?1:0, 0);
    ck("c644 retry no session", retryAllowed(State::Unavailable, false, false)?1:0, 0);
    ck("c644 retry in flight", retryAllowed(State::Unavailable, true, true)?1:0, 0);
    ck("c644 retry refused directive", (int)directiveForRetry(false), (int)Directive::Refused);
    /* Marker-clear notice priority. */
    ck("c644 clear fail outranks", (int)noticeAfterClear(true, false, Notice::FallbackReduced), (int)Notice::MarkerClearNotDurable);
    ck("c644 clear fail over none", (int)noticeAfterClear(true, false, Notice::None), (int)Notice::MarkerClearNotDurable);
    ck("c644 clear ok keeps", (int)noticeAfterClear(true, true, Notice::FallbackReduced), (int)Notice::FallbackReduced);
    ck("c644 no clear keeps", (int)noticeAfterClear(false, false, Notice::Unavailable), (int)Notice::Unavailable);
    ck("c644 clear source nonempty", rc::noticeSource(Notice::MarkerClearNotDurable)[0] != 0, 1);
    /* Notify plan exactness. */
    Snapshot before{State::Unavailable, false, true, Notice::Unavailable};
    Snapshot after{State::Idle, false, false, Notice::None};
    auto plan = notifyPlan(before, after);
    ck("c644 notify state", plan.state?1:0, 1);
    ck("c644 notify surface", plan.surface?1:0, 1);
    ck("c644 notify notice", plan.notice?1:0, 1);
    ck("c644 notify inflight same", plan.inFlight?1:0, 0);
    auto none = notifyPlan(after, after);
    ck("c644 notify none state", none.state?1:0, 0);
    ck("c644 notify none surface", none.surface?1:0, 0);
    ck("c644 notify none notice", none.notice?1:0, 0);
    ck("c644 notify none inflight", none.inFlight?1:0, 0);
    Snapshot armed{State::ArmedProven, true, false, Notice::None};
    auto beginPlan = notifyPlan(after, armed);
    ck("c644 notify begin state", beginPlan.state?1:0, 1);
    ck("c644 notify begin inflight", beginPlan.inFlight?1:0, 1);
    ck("c644 notify begin surface same", beginPlan.surface?1:0, 0);
    /* Qt consumer audit. */
    const std::string wCpp = slurp("src/ViewportHostWidget.cpp");
    const std::string wH = slurp("include/linkpoint_linux/ViewportHostWidget.h");
    const std::string cmk = slurp("CMakeLists.txt");
    auto countText3 = [](const std::string& text, const char* needle) {
      int n = 0; size_t pos = 0;
      while ((pos = text.find(needle, pos)) != std::string::npos) { n++; pos++; }
      return n; };
    ck("c644 widget retry", countText3(wCpp, "int ViewportHostWidget::retryRenderAttempt"), 1);
    ck("c644 widget retry decl", countText3(wH, "int retryRenderAttempt();"), 1);
    ck("c644 widget surface include", countText3(wH, "RenderAttemptSurfacePolicy.h"), 1);
    ck("c644 widget surface resolve", countText3(wCpp, "surfaceAfterResolve"), 1);
    ck("c644 widget surface begin", countText3(wCpp, "surfaceAfterBegin"), 1);
    ck("c644 widget surface reset", countText3(wCpp, "surfaceAfterReset"), 3);
    ck("c644 widget retry allowed", countText3(wCpp, "retryAllowed"), 1);
    ck("c644 widget notify plan", countText3(wCpp, "notifyPlan"), 1);
    ck("c644 widget clear notice", countText3(wCpp, "noticeAfterClear"), 1);
    ck("c644 widget emit changed", countText3(wCpp, "emitChanged"), 8);
    ck("c644 widget no emit gate", countText3(wCpp, "emitGateChanged"), 0);
    ck("c644 cmake lists surface", countText3(cmk, "RenderAttemptSurfacePolicy.h"), 1);
    int64_t v = 0;
    ck("c644 abi cycle rc", lp_c644_rendersurface_constant(1, &v), LP_OK);
    ck("c644 abi cycle", v, 644);
    ck("c644 abi decisions rc", lp_c644_rendersurface_constant(2, &v), LP_OK);
    ck("c644 abi decisions", v, 4);
    ck("c644 abi bad", lp_c644_rendersurface_constant(99, &v), LP_INVALID_ARGUMENT);
    ck("c644 abi null", lp_c644_rendersurface_constant(0, nullptr), LP_INVALID_ARGUMENT);
    const char* str = nullptr;
    ck("c644 abi string rc", lp_c644_rendersurface_string(2, &str), LP_OK);
    cks("c644 abi retry name", str, "RetryArmed");
    ck("c644 abi string bad", lp_c644_rendersurface_string(9, &str), LP_INVALID_ARGUMENT);
    int32_t d = 0;
    for (int k = 0; k < 4; k++) {
      ck("c644 abi decision rc", lp_c644_rendersurface_decision(k, &d), LP_OK);
      ck("c644 abi decision", d, 1); }
    ck("c644 abi decision bad", lp_c644_rendersurface_decision(9, &d), LP_INVALID_ARGUMENT);
    ck("c644 abi plan all", lp_c644_rendersurface_plan(1,1,1,1,1,1,1,1,1,1,&d), LP_OK);
    ck("c644 abi plan all val", d, 1);
    ck("c644 abi plan missing", lp_c644_rendersurface_plan(1,1,1,1,1,1,1,1,1,0,&d), LP_OK);
    ck("c644 abi plan missing val", d, 0); }
  /* C645 base release artifact alignment. */
  { using namespace linkpoint::baserelease;
    ck("c645 ok645", baseReleaseArtifactOk645()?1:0, 1);
    ck("c645 cycle", kCycle, 645);
    ck("c645 decisions", kDecisions, 4);
    cks("c645 canonical so", std::string(kCanonicalSo).c_str(), "liblinkpointbase.so");
    cks("c645 canonical header", std::string(kCanonicalHeader).c_str(), "liblinkpointbase_api.h");
    cks("c645 legacy so", std::string(kLegacySo).c_str(), "liblinkpoint_base.so");
    cks("c645 rpath", std::string(kInstallRpath).c_str(), "$ORIGIN/../lib/linkpoint");
    /* Tag grammar. */
    ck("c645 tag plain", validReleaseTag("v0.1.0")?1:0, 1);
    ck("c645 tag rc dash", validReleaseTag("v1.2.3-rc.1")?1:0, 1);
    ck("c645 tag rc dot", validReleaseTag("v1.2.3.rc1")?1:0, 1);
    ck("c645 tag big", validReleaseTag("v10.20.30")?1:0, 1);
    ck("c645 tag no v", validReleaseTag("1.2.3")?1:0, 0);
    ck("c645 tag two parts", validReleaseTag("v1.2")?1:0, 0);
    ck("c645 tag four parts suffix", validReleaseTag("v1.2.3.4")?1:0, 1);
    ck("c645 tag trailing dash", validReleaseTag("v1.2.3-")?1:0, 0);
    ck("c645 tag double dot", validReleaseTag("v1.2.3..a")?1:0, 0);
    ck("c645 tag empty seg", validReleaseTag("v1.2.3-a..b")?1:0, 0);
    ck("c645 tag alpha core", validReleaseTag("v1.2.x")?1:0, 0);
    ck("c645 tag empty", validReleaseTag("")?1:0, 0);
    ck("c645 tag slash", validReleaseTag("v1.2.3/rc")?1:0, 0);
    cks("c645 version", versionFromTag("v1.2.3-rc.1").c_str(), "1.2.3-rc.1");
    cks("c645 version invalid", versionFromTag("nope").c_str(), "");
    /* Arch mapping. */
    ck("c645 tested x64", (int)parseTestedArch("x86_64"), (int)Arch::X64);
    ck("c645 tested arm64", (int)parseTestedArch("arm64"), (int)Arch::Arm64);
    ck("c645 tested amd64 refused", (int)parseTestedArch("amd64"), (int)Arch::Unknown);
    ck("c645 tested aarch64 refused", (int)parseTestedArch("aarch64"), (int)Arch::Unknown);
    ck("c645 host x64", (int)parseHostArch("x86_64"), (int)Arch::X64);
    ck("c645 host AMD64", (int)parseHostArch("AMD64"), (int)Arch::X64);
    ck("c645 host aarch64", (int)parseHostArch("aarch64"), (int)Arch::Arm64);
    ck("c645 host arm64", (int)parseHostArch("arm64"), (int)Arch::Arm64);
    ck("c645 host unknown", (int)parseHostArch("riscv64"), (int)Arch::Unknown);
    cks("c645 base target x64", std::string(baseTargetName(Arch::X64)).c_str(), "linuxX64");
    cks("c645 base target arm64", std::string(baseTargetName(Arch::Arm64)).c_str(), "linuxArm64");
    cks("c645 tarball x64", tarballName("0.1.0", Arch::X64).c_str(), "linkpoint-base-0.1.0-linux-x64.tar.gz");
    cks("c645 tarball arm64", tarballName("0.1.0", Arch::Arm64).c_str(), "linkpoint-base-0.1.0-linux-arm64.tar.gz");
    cks("c645 tarball unknown", tarballName("0.1.0", Arch::Unknown).c_str(), "");
    cks("c645 tarball no version", tarballName("", Arch::X64).c_str(), "");
    /* Checksum line. */
    const std::string digest(64, 'a');
    const std::string tb = tarballName("0.1.0", Arch::X64);
    ck("c645 sum ok", checksumLineMatches(digest + "  " + tb, tb)?1:0, 1);
    ck("c645 sum star ok", checksumLineMatches(digest + " *" + tb, tb)?1:0, 1);
    ck("c645 sum wrong file", checksumLineMatches(digest + "  other.tar.gz", tb)?1:0, 0);
    ck("c645 sum short digest", checksumLineMatches(std::string(63,'a') + "  " + tb, tb)?1:0, 0);
    ck("c645 sum nonhex", checksumLineMatches(std::string(64,'g') + "  " + tb, tb)?1:0, 0);
    ck("c645 sum one space", checksumLineMatches(digest + " " + tb, tb)?1:0, 0);
    ck("c645 sum trailing", checksumLineMatches(digest + "  " + tb + " ", tb)?1:0, 0);
    ck("c645 sum arm mismatch", checksumLineMatches(digest + "  " + tarballName("0.1.0", Arch::Arm64), tb)?1:0, 0);
    /* Contents + consume order. */
    const Contents good{true, true, false, false, 2};
    const Contents legacy{false, false, true, true, 2};
    const Contents missing{true, false, false, false, 1};
    const Contents extra{true, true, false, false, 3};
    const Contents mixed{true, true, true, false, 3};
    ck("c645 contents good", (int)validateContents(good), (int)Defect::None);
    ck("c645 contents legacy", (int)validateContents(legacy), (int)Defect::LegacyNames);
    ck("c645 contents missing", (int)validateContents(missing), (int)Defect::MissingCanonical);
    ck("c645 contents extra", (int)validateContents(extra), (int)Defect::ExtraEntries);
    ck("c645 contents mixed legacy first", (int)validateContents(mixed), (int)Defect::LegacyNames);
    ck("c645 consume good", (int)validateConsume("v0.1.0", Arch::X64, Arch::X64, good, true, true), (int)Defect::None);
    ck("c645 consume bad tag first", (int)validateConsume("x", Arch::Unknown, Arch::Unknown, legacy, false, false), (int)Defect::InvalidTag);
    ck("c645 consume unknown arch", (int)validateConsume("v0.1.0", Arch::Unknown, Arch::X64, good, true, true), (int)Defect::UnknownArch);
    ck("c645 consume mismatch", (int)validateConsume("v0.1.0", Arch::Arm64, Arch::X64, good, true, true), (int)Defect::ArchMismatch);
    ck("c645 consume checksum", (int)validateConsume("v0.1.0", Arch::X64, Arch::X64, good, false, true), (int)Defect::ChecksumUnverified);
    ck("c645 consume attestation", (int)validateConsume("v0.1.0", Arch::X64, Arch::X64, good, true, false), (int)Defect::AttestationUnverified);
    cks("c645 defect name", std::string(defectName(Defect::ArchMismatch)).c_str(), "arch-mismatch");
    /* CMake consumer audit. */
    const std::string cmk = slurp("CMakeLists.txt");
    auto countText4 = [](const std::string& text, const char* needle) {
      int n = 0; size_t pos = 0;
      while ((pos = text.find(needle, pos)) != std::string::npos) { n++; pos++; }
      return n; };
    ck("c645 cmake canonical so link", countText4(cmk, "${LINKPOINT_BASE_DIR}/liblinkpointbase.so"), 2);
    ck("c645 cmake no legacy link", countText4(cmk, "${LINKPOINT_BASE_DIR}/liblinkpoint_base.so"), 0);
    ck("c645 cmake canonical header guard", countText4(cmk, "liblinkpointbase_api.h"), 3);
    ck("c645 cmake rpath", countText4(cmk, "$ORIGIN/../lib/linkpoint"), 2);
    ck("c645 cmake install libdir", countText4(cmk, "DESTINATION lib/linkpoint"), 1);
    ck("c645 cmake lists policy", countText4(cmk, "BaseReleaseArtifactPolicy.h"), 1);
    ck("c645 cmake fatal guard", countText4(cmk, "does not hold ${_lp_base_file}"), 1);
    int64_t v = 0;
    ck("c645 abi cycle rc", lp_c645_baserelease_constant(1, &v), LP_OK);
    ck("c645 abi cycle", v, 645);
    ck("c645 abi decisions rc", lp_c645_baserelease_constant(2, &v), LP_OK);
    ck("c645 abi decisions", v, 4);
    ck("c645 abi bad", lp_c645_baserelease_constant(99, &v), LP_INVALID_ARGUMENT);
    ck("c645 abi null", lp_c645_baserelease_constant(0, nullptr), LP_INVALID_ARGUMENT);
    const char* str = nullptr;
    ck("c645 abi string rc", lp_c645_baserelease_string(2, &str), LP_OK);
    cks("c645 abi so name", str, "liblinkpointbase.so");
    ck("c645 abi string bad", lp_c645_baserelease_string(9, &str), LP_INVALID_ARGUMENT);
    int32_t d = 0;
    for (int k = 0; k < 4; k++) {
      ck("c645 abi decision rc", lp_c645_baserelease_decision(k, &d), LP_OK);
      ck("c645 abi decision", d, 1); }
    ck("c645 abi decision bad", lp_c645_baserelease_decision(9, &d), LP_INVALID_ARGUMENT);
    ck("c645 abi plan all", lp_c645_baserelease_plan(1,1,1,1,1,1,1,1,1,1,&d), LP_OK);
    ck("c645 abi plan all val", d, 1);
    ck("c645 abi plan missing", lp_c645_baserelease_plan(1,1,1,1,1,1,1,1,1,0,&d), LP_OK);
    ck("c645 abi plan missing val", d, 0); }
  /* C646 base artifact ELF/arch consumption gate. */
  { using namespace linkpoint::baseelf;
    ck("c646 ok646", baseArtifactElfOk646()?1:0, 1);
    ck("c646 cycle", kCycle, 646);
    ck("c646 decisions", kDecisions, 4);
    ck("c646 header bytes", kElfHeaderBytes, 64);
    ck("c646 machine x64", kMachineX64, 62);
    ck("c646 machine arm64", kMachineArm64, 183);
    ck("c646 type dyn", kTypeDyn, 3);
    auto mkElf = [](int machine) {
      static unsigned char b[64];
      for (int i = 0; i < 64; i++) b[i] = 0;
      b[0]=0x7f; b[1]='E'; b[2]='L'; b[3]='F';
      b[4]=2; b[5]=1; b[6]=1; b[16]=3;
      b[18]=(unsigned char)(machine & 0xff);
      b[19]=(unsigned char)(machine >> 8);
      b[52]=64;
      return parseHeader(b, 64); };
    const ElfHeader x64 = mkElf(62);
    const ElfHeader arm = mkElf(183);
    ck("c646 x64 on x64", (int)validateElf(x64, Arch::X64), (int)Defect::None);
    ck("c646 arm on arm", (int)validateElf(arm, Arch::Arm64), (int)Defect::None);
    ck("c646 arm on x64", (int)validateElf(arm, Arch::X64), (int)Defect::ArchMismatch);
    ck("c646 x64 on arm", (int)validateElf(x64, Arch::Arm64), (int)Defect::ArchMismatch);
    ck("c646 unknown host", (int)validateElf(x64, Arch::Unknown), (int)Defect::UnknownHost);
    ck("c646 unknown machine", (int)validateElf(mkElf(40), Arch::X64), (int)Defect::UnknownMachine);
    ck("c646 riscv machine", (int)validateElf(mkElf(243), Arch::Arm64), (int)Defect::UnknownMachine);
    ck("c646 machine zero", (int)validateElf(mkElf(0), Arch::X64), (int)Defect::UnknownMachine);
    ElfHeader h = x64; h.size = 63;
    ck("c646 too short", (int)validateElf(h, Arch::X64), (int)Defect::TooShort);
    h = x64; h.size = 0;
    ck("c646 empty header", (int)validateElf(h, Arch::X64), (int)Defect::TooShort);
    h = x64; h.magic0 = 0;
    ck("c646 bad magic0", (int)validateElf(h, Arch::X64), (int)Defect::BadMagic);
    h = x64; h.magic3 = 'X';
    ck("c646 bad magic3", (int)validateElf(h, Arch::X64), (int)Defect::BadMagic);
    h = x64; h.eiClass = 1;
    ck("c646 32-bit refused", (int)validateElf(h, Arch::X64), (int)Defect::Not64Bit);
    h = x64; h.eiClass = 0;
    ck("c646 no class refused", (int)validateElf(h, Arch::X64), (int)Defect::Not64Bit);
    h = x64; h.eiData = 2;
    ck("c646 big-endian refused", (int)validateElf(h, Arch::X64), (int)Defect::NotLittleEndian);
    h = x64; h.eiVersion = 0;
    ck("c646 bad version", (int)validateElf(h, Arch::X64), (int)Defect::BadVersion);
    h = x64; h.type = 2;
    ck("c646 ET_EXEC refused", (int)validateElf(h, Arch::X64), (int)Defect::NotSharedObject);
    h = x64; h.type = 1;
    ck("c646 ET_REL refused", (int)validateElf(h, Arch::X64), (int)Defect::NotSharedObject);
    h = x64; h.ehsize = 52;
    ck("c646 ehsize 52 refused", (int)validateElf(h, Arch::X64), (int)Defect::BadHeaderSize);
    h = x64; h.ehsize = 0;
    ck("c646 ehsize 0 refused", (int)validateElf(h, Arch::X64), (int)Defect::BadHeaderSize);
    /* Order: earliest broken guarantee named first. */
    h = arm; h.magic0 = 0;
    ck("c646 magic before mismatch", (int)validateElf(h, Arch::X64), (int)Defect::BadMagic);
    h = arm; h.size = 10; h.magic0 = 0;
    ck("c646 short before magic", (int)validateElf(h, Arch::X64), (int)Defect::TooShort);
    /* parseHeader field extraction + short-buffer safety. */
    unsigned char raw[64] = {};
    raw[0]=0x7f; raw[1]='E'; raw[2]='L'; raw[3]='F';
    raw[4]=2; raw[5]=1; raw[6]=1; raw[16]=3; raw[18]=183; raw[52]=64;
    const ElfHeader parsed = parseHeader(raw, 64);
    ck("c646 parse machine", parsed.machine, 183);
    ck("c646 parse type", parsed.type, 3);
    ck("c646 parse ehsize", parsed.ehsize, 64);
    ck("c646 parse class", parsed.eiClass, 2);
    const ElfHeader shortParsed = parseHeader(raw, 20);
    ck("c646 parse short ehsize -1", shortParsed.ehsize, -1);
    ck("c646 parse null magic -1", parseHeader(nullptr, 0).magic0, -1);
    /* Arch mapping. */
    ck("c646 archFor 62", (int)archForMachine(62), (int)Arch::X64);
    ck("c646 archFor 183", (int)archForMachine(183), (int)Arch::Arm64);
    ck("c646 archFor 3", (int)archForMachine(3), (int)Arch::Unknown);
    ck("c646 machineFor x64", machineForArch(Arch::X64), 62);
    ck("c646 machineFor arm64", machineForArch(Arch::Arm64), 183);
    ck("c646 machineFor unknown", machineForArch(Arch::Unknown), 0);
    ck("c646 host x86_64", (int)parseHostArch("x86_64"), (int)Arch::X64);
    ck("c646 host AMD64", (int)parseHostArch("AMD64"), (int)Arch::X64);
    ck("c646 host aarch64", (int)parseHostArch("aarch64"), (int)Arch::Arm64);
    ck("c646 host arm64", (int)parseHostArch("arm64"), (int)Arch::Arm64);
    ck("c646 host riscv refused", (int)parseHostArch("riscv64"), (int)Arch::Unknown);
    ck("c646 host empty refused", (int)parseHostArch(""), (int)Arch::Unknown);
    cks("c646 arch name x64", std::string(archName(Arch::X64)).c_str(), "x64");
    cks("c646 arch name arm64", std::string(archName(Arch::Arm64)).c_str(), "arm64");
    cks("c646 defect mismatch name", std::string(defectName(Defect::ArchMismatch)).c_str(), "arch-mismatch");
    cks("c646 defect short name", std::string(defectName(Defect::TooShort)).c_str(), "too-short");
    /* Directory shape. */
    const DirShape good{{true,false,false,4096},{true,false,false,512},2,false};
    ck("c646 dir good", (int)validateDir(good), (int)Defect::None);
    DirShape d = good; d.entries = 3;
    ck("c646 dir extra", (int)validateDir(d), (int)Defect::ExtraEntries);
    d = good; d.entries = 1;
    ck("c646 dir one entry", (int)validateDir(d), (int)Defect::ExtraEntries);
    d = good; d.legacyPresent = true;
    ck("c646 dir legacy", (int)validateDir(d), (int)Defect::LegacyNames);
    d = good; d.so.symlink = true;
    ck("c646 so symlink refused", (int)validateDir(d), (int)Defect::NotRegularFile);
    d = good; d.header.symlink = true;
    ck("c646 header symlink refused", (int)validateDir(d), (int)Defect::NotRegularFile);
    d = good; d.so.directory = true;
    ck("c646 so directory refused", (int)validateDir(d), (int)Defect::NotRegularFile);
    d = good; d.so.regularFile = false;
    ck("c646 so fifo refused", (int)validateDir(d), (int)Defect::NotRegularFile);
    d = good; d.so.size = 0;
    ck("c646 so empty refused", (int)validateDir(d), (int)Defect::EmptyFile);
    d = good; d.header.size = 0;
    ck("c646 header empty refused", (int)validateDir(d), (int)Defect::EmptyFile);
    d = good; d.legacyPresent = true; d.entries = 3;
    ck("c646 legacy before extra", (int)validateDir(d), (int)Defect::LegacyNames);
    ck("c646 consume good", (int)validateConsume(good, x64, Arch::X64), (int)Defect::None);
    ck("c646 consume arm good", (int)validateConsume(good, arm, Arch::Arm64), (int)Defect::None);
    d = good; d.entries = 3;
    ck("c646 consume dir before elf", (int)validateConsume(d, arm, Arch::X64), (int)Defect::ExtraEntries);
    /* CMake consumer audit. */
    const std::string cmk = slurp("CMakeLists.txt");
    auto countText5 = [](const std::string& text, const char* needle) {
      int n = 0; size_t pos = 0;
      while ((pos = text.find(needle, pos)) != std::string::npos) { n++; pos++; }
      return n; };
    ck("c646 cmake lists policy", countText5(cmk, "BaseArtifactElfPolicy.h"), 1);
    ck("c646 cmake hex read", countText5(cmk, "HEX LIMIT 64"), 1);
    ck("c646 cmake symlink guard", countText5(cmk, "IS_SYMLINK"), 1);
    ck("c646 cmake glob pair", countText5(cmk, "_lp_base_count EQUAL 2"), 1);
    ck("c646 cmake machine x64 hex", countText5(cmk, "\"3e00\""), 1);
    ck("c646 cmake machine arm hex", countText5(cmk, "\"b700\""), 1);
    ck("c646 cmake magic hex", countText5(cmk, "7f454c46"), 1);
    ck("c646 cmake mismatch named", countText5(cmk, "arch-mismatch"), 1);
    ck("c646 cmake legacy named", countText5(cmk, "legacy ${_lp_base_name}"), 1);
    ck("c646 cmake unknown host", countText5(cmk, "refusing to guess"), 1);
    int64_t v = 0;
    ck("c646 abi cycle rc", lp_c646_baseelf_constant(1, &v), LP_OK);
    ck("c646 abi cycle", v, 646);
    ck("c646 abi machine x64 rc", lp_c646_baseelf_constant(3, &v), LP_OK);
    ck("c646 abi machine x64", v, 62);
    ck("c646 abi machine arm rc", lp_c646_baseelf_constant(4, &v), LP_OK);
    ck("c646 abi machine arm", v, 183);
    ck("c646 abi bad", lp_c646_baseelf_constant(99, &v), LP_INVALID_ARGUMENT);
    ck("c646 abi null", lp_c646_baseelf_constant(0, nullptr), LP_INVALID_ARGUMENT);
    const char* str = nullptr;
    ck("c646 abi string rc", lp_c646_baseelf_string(3, &str), LP_OK);
    cks("c646 abi mismatch name", str, "arch-mismatch");
    ck("c646 abi string bad", lp_c646_baseelf_string(9, &str), LP_INVALID_ARGUMENT);
    int32_t dd = 0;
    for (int k = 0; k < 4; k++) {
      ck("c646 abi decision rc", lp_c646_baseelf_decision(k, &dd), LP_OK);
      ck("c646 abi decision", dd, 1); }
    ck("c646 abi decision bad", lp_c646_baseelf_decision(9, &dd), LP_INVALID_ARGUMENT);
    ck("c646 abi plan all", lp_c646_baseelf_plan(1,1,1,1,1,1,1,1,1,1,&dd), LP_OK);
    ck("c646 abi plan all val", dd, 1);
    ck("c646 abi plan missing", lp_c646_baseelf_plan(1,1,1,1,1,1,1,1,1,0,&dd), LP_OK);
    ck("c646 abi plan missing val", dd, 0); }

  /* C647 session-recovery consumer (base #33). */
  { using namespace linkpoint::sessionrecovery;
    ck("c647 ok647", sessionRecoveryOk647()?1:0, 1);
    ck("c647 cycle", kCycle, 647);
    ck("c647 decisions", kDecisions, 4);
    ck("c647 budget eq", kMaxEventQueueRecoveries, 3);
    ck("c647 budget caps", kCapsRecoveryMaxRetries, 3);
    ck("c647 budget circuit", kCircuitRecoveryMaxRetries, 2);
    ck("c647 backoff base", kBackoffBaseMs, 1000);
    ck("c647 backoff cap", kBackoffCapMs, 4000);
    ck("c647 phase idle", (int)Phase::Idle, 0);
    ck("c647 phase detecting", (int)Phase::Detecting, 1);
    ck("c647 phase reconnecting", (int)Phase::Reconnecting, 2);
    ck("c647 phase recovered", (int)Phase::Recovered, 3);
    ck("c647 phase failed", (int)Phase::Failed, 4);
    ck("c647 valid 0", validPhase(0)?1:0, 1);
    ck("c647 valid 4", validPhase(4)?1:0, 1);
    ck("c647 valid 5", validPhase(5)?1:0, 0);
    ck("c647 valid -1", validPhase(-1)?1:0, 0);
    cks("c647 name idle", std::string(phaseName(Phase::Idle)).c_str(), "idle");
    cks("c647 name recon", std::string(phaseName(Phase::Reconnecting)).c_str(), "reconnecting");
    cks("c647 name failed", std::string(phaseName(Phase::Failed)).c_str(), "failed");
    ck("c647 backoff 0", backoffMs(0), 0);
    ck("c647 backoff neg", backoffMs(-2), 0);
    ck("c647 backoff 1", backoffMs(1), 1000);
    ck("c647 backoff 2", backoffMs(2), 2000);
    ck("c647 backoff 3", backoffMs(3), 4000);
    ck("c647 backoff 4", backoffMs(4), 4000);
    ck("c647 backoff 99", backoffMs(99), 4000);
    /* Sanitise (D-C647-2). */
    Snapshot sn = sanitize(Snapshot{Phase::Reconnecting, 9, 3, true, true});
    ck("c647 clamp attempts", sn.attempts, 3);
    ck("c647 clamp canRetry recon", sn.canRetry?1:0, 0);
    sn = sanitize(Snapshot{Phase::Failed, -1, -2, true, true});
    ck("c647 clamp neg attempts", sn.attempts, 0);
    ck("c647 clamp neg max", sn.maxRetries, 0);
    ck("c647 failed canRetry kept", sn.canRetry?1:0, 1);
    sn = sanitize(Snapshot{Phase::Idle, 2, 3, false, true});
    ck("c647 idle zeroes attempts", sn.attempts, 0);
    ck("c647 idle zeroes max", sn.maxRetries, 0);
    ck("c647 idle canRetry off", sn.canRetry?1:0, 0);
    ck("c647 idle online kept", sn.isOnline?1:0, 0);
    sn = sanitize(Snapshot{Phase::Recovered, 1, 3, true, true});
    ck("c647 recovered canRetry off", sn.canRetry?1:0, 0);
    ck("c647 equality", (Snapshot{Phase::Failed,3,3,true,true} ==
        sanitize(Snapshot{Phase::Failed,9,3,true,true}))?1:0, 1);
    ck("c647 inequality", (Snapshot{} !=
        Snapshot{Phase::Failed,3,3,true,true})?1:0, 1);
    /* Presentation (D-C647-3). */
    Presentation pr = present(Snapshot{});
    ck("c647 idle hidden", pr.visible?1:0, 0);
    ck("c647 idle no retry", pr.retryVisible?1:0, 0);
    pr = present(Snapshot{Phase::Detecting, 0, 3, true, false});
    ck("c647 detecting visible", pr.visible?1:0, 1);
    cks("c647 detecting key", std::string(pr.sourceKey).c_str(), "session.reconnecting");
    ck("c647 detecting no attempt", pr.showAttempt?1:0, 0);
    pr = present(Snapshot{Phase::Reconnecting, 2, 3, true, false});
    cks("c647 attempt key", std::string(pr.sourceKey).c_str(), "session.reconnecting.attempt");
    ck("c647 attempt shown", pr.showAttempt?1:0, 1);
    ck("c647 online not frozen", pr.attemptsFrozen?1:0, 0);
    pr = present(Snapshot{Phase::Reconnecting, 2, 3, false, true});
    cks("c647 offline key", std::string(pr.sourceKey).c_str(), "session.recovery.waiting_network");
    ck("c647 offline frozen", pr.attemptsFrozen?1:0, 1);
    ck("c647 offline no attempt", pr.showAttempt?1:0, 0);
    ck("c647 offline no retry", pr.retryVisible?1:0, 0);
    pr = present(Snapshot{Phase::Detecting, 0, 3, false, false});
    ck("c647 detecting offline frozen", pr.attemptsFrozen?1:0, 1);
    pr = present(Snapshot{Phase::Recovered, 1, 3, true, false});
    cks("c647 recovered key", std::string(pr.sourceKey).c_str(), "session.recovered");
    ck("c647 recovered dismiss", pr.autoDismiss?1:0, 1);
    ck("c647 recovered no retry", pr.retryVisible?1:0, 0);
    pr = present(Snapshot{Phase::Failed, 3, 3, true, true});
    cks("c647 failed key", std::string(pr.sourceKey).c_str(), "session.recovery.failed");
    ck("c647 failed retry", pr.retryVisible?1:0, 1);
    ck("c647 failed not dismiss", pr.autoDismiss?1:0, 0);
    pr = present(Snapshot{Phase::Failed, 3, 3, false, false});
    ck("c647 failed no-canRetry hidden retry", pr.retryVisible?1:0, 0);
    ck("c647 never modal", pr.modal?1:0, 0);
    ck("c647 never focus steal", pr.focusSteal?1:0, 0);
    /* Retry / apply gates (D-C647-4). */
    ck("c647 retry failed", retryAllowed(Snapshot{Phase::Failed,3,3,true,true})?1:0, 1);
    ck("c647 retry failed nocan", retryAllowed(Snapshot{Phase::Failed,3,3,true,false})?1:0, 0);
    ck("c647 retry recon", retryAllowed(Snapshot{Phase::Reconnecting,1,3,true,true})?1:0, 0);
    ck("c647 retry idle", retryAllowed(Snapshot{})?1:0, 0);
    ck("c647 apply loggedin failed", applyAllowed(true, Phase::Failed)?1:0, 1);
    ck("c647 apply loggedout recon", applyAllowed(false, Phase::Reconnecting)?1:0, 0);
    ck("c647 apply loggedout idle", applyAllowed(false, Phase::Idle)?1:0, 1);
    /* Qt consumer audit. */
    auto countText6 = [](const std::string& text, const char* needle) {
      int n = 0; size_t pos = 0;
      while ((pos = text.find(needle, pos)) != std::string::npos) { n++; pos++; }
      return n; };
    const std::string sch = slurp("include/linkpoint_linux/SessionController.h");
    const std::string scc = slurp("src/SessionController.cpp");
    const std::string mn = slurp("src/main.cpp");
    const std::string cmk = slurp("CMakeLists.txt");
    ck("c647 cmake lists policy", countText6(cmk, "SessionRecoveryPolicy.h"), 1);
    ck("c647 prop phase", countText6(sch, "Q_PROPERTY(int recoveryPhase"), 1);
    ck("c647 prop attempts", countText6(sch, "Q_PROPERTY(int recoveryAttempts"), 1);
    ck("c647 prop online", countText6(sch, "Q_PROPERTY(bool recoveryOnline"), 1);
    ck("c647 prop canRetry", countText6(sch, "Q_PROPERTY(bool recoveryCanRetry"), 1);
    ck("c647 slot apply", countText6(sch, "void applyRecoveryState(int phase"), 1);
    ck("c647 slot retry", countText6(sch, "void retryRecovery();"), 1);
    ck("c647 signal retry req", countText6(sch, "void recoveryRetryRequested(qint64 token);"), 1);
    ck("c647 cpp validPhase gate", countText6(scc, "sr::validPhase(phase)"), 1);
    ck("c647 cpp applyAllowed gate", countText6(scc, "sr::applyAllowed(m_loggedIn, ph)"), 1);
    ck("c647 cpp sanitize", countText6(scc, "sr::sanitize("), 1);
    ck("c647 cpp retryAllowed gate", countText6(scc, "reconnectretrybudget::issue("), 1);
    ck("c647 cpp logout reset", countText6(scc, "applyRecoveryState(0, 0, 0, true, false)"), 1);
    ck("c647 main retry action", countText6(mn, "session_retry_reconnect"), 1);
    ck("c647 main project", countText6(mn, "auto projectRecovery"), 1);
    ck("c647 main present plan", countText6(mn, "sr::present(snap)"), 1);
    ck("c647 main retry enable", countText6(mn, "sr::retryAllowed(snap)"), 1);
    ck("c647 main waiting text", countText6(mn, "Waiting for network..."), 1);
    ck("c647 main failed text", countText6(mn, "Reconnection failed"), 1);
    int64_t v = 0;
    ck("c647 abi cycle rc", lp_c647_sessionrecovery_constant(1, &v), LP_OK);
    ck("c647 abi cycle", v, 647);
    ck("c647 abi budget rc", lp_c647_sessionrecovery_constant(3, &v), LP_OK);
    ck("c647 abi budget", v, 3);
    ck("c647 abi circuit rc", lp_c647_sessionrecovery_constant(4, &v), LP_OK);
    ck("c647 abi circuit", v, 2);
    ck("c647 abi bad", lp_c647_sessionrecovery_constant(99, &v), LP_INVALID_ARGUMENT);
    ck("c647 abi null", lp_c647_sessionrecovery_constant(0, nullptr), LP_INVALID_ARGUMENT);
    const char* str = nullptr;
    ck("c647 abi string rc", lp_c647_sessionrecovery_string(2, &str), LP_OK);
    cks("c647 abi waiting key", str, "session.recovery.waiting_network");
    ck("c647 abi string bad", lp_c647_sessionrecovery_string(9, &str), LP_INVALID_ARGUMENT);
    int32_t dd = 0;
    for (int k = 0; k < 4; k++) {
      ck("c647 abi decision rc", lp_c647_sessionrecovery_decision(k, &dd), LP_OK);
      ck("c647 abi decision", dd, 1); }
    ck("c647 abi decision bad", lp_c647_sessionrecovery_decision(9, &dd), LP_INVALID_ARGUMENT);
    ck("c647 abi plan all", lp_c647_sessionrecovery_plan(1,1,1,1,1,1,1,1,1,1,&dd), LP_OK);
    ck("c647 abi plan all val", dd, 1);
    ck("c647 abi plan missing", lp_c647_sessionrecovery_plan(1,1,1,1,1,1,1,1,1,0,&dd), LP_OK);
    ck("c647 abi plan missing val", dd, 0); }
  /* C648 inventory verbs ABI gate (rejected vs unavailable). */
  { using namespace linkpoint::inventoryverb;
    using linkpoint::sessionrecovery::Phase;
    ck("c648 ok648", inventoryVerbOk648()?1:0, 1);
    ck("c648 cycle", kCycle, 648);
    ck("c648 decisions", kDecisions, 4);
    ck("c648 verb count", kVerbCount, 5);
    ck("c648 valid 0", validVerb(0)?1:0, 1);
    ck("c648 valid 4", validVerb(4)?1:0, 1);
    ck("c648 valid 5", validVerb(5)?1:0, 0);
    ck("c648 valid -1", validVerb(-1)?1:0, 0);
    cks("c648 name task", std::string(verbName(Verb::TaskInventoryRequest)).c_str(), "task_inventory_request");
    cks("c648 name fetch", std::string(verbName(Verb::NotecardFetch)).c_str(), "notecard_fetch");
    cks("c648 name give", std::string(verbName(Verb::GiveItem)).c_str(), "give_item");
    ck("c648 idem task", idempotent(Verb::TaskInventoryRequest)?1:0, 1);
    ck("c648 idem fetch", idempotent(Verb::NotecardFetch)?1:0, 1);
    ck("c648 idem save", idempotent(Verb::NotecardSave)?1:0, 1);
    ck("c648 idem create", idempotent(Verb::NotecardCreate)?1:0, 0);
    ck("c648 idem give", idempotent(Verb::GiveItem)?1:0, 0);
    ck("c648 auto task", autoRetryable(Verb::TaskInventoryRequest)?1:0, 1);
    ck("c648 auto fetch", autoRetryable(Verb::NotecardFetch)?1:0, 1);
    ck("c648 auto save", autoRetryable(Verb::NotecardSave)?1:0, 0);
    ck("c648 auto create", autoRetryable(Verb::NotecardCreate)?1:0, 0);
    ck("c648 auto give", autoRetryable(Verb::GiveItem)?1:0, 0);
    cks("c648 outcome dispatch", std::string(outcomeName(Outcome::Dispatch)).c_str(), "dispatch");
    cks("c648 outcome rejected", std::string(outcomeName(Outcome::Rejected)).c_str(), "rejected");
    cks("c648 outcome unavailable", std::string(outcomeName(Outcome::Unavailable)).c_str(), "unavailable");
    GateInput base{Verb::GiveItem, true, true, true, true, Phase::Idle, true};
    Plan p = gate(base);
    ck("c648 dispatch outcome", (int)p.outcome, (int)Outcome::Dispatch);
    ck("c648 dispatch disposition", (int)p.disposition, (int)Disposition::DispatchNow);
    ck("c648 dispatch reason", (int)p.reason, (int)Reason::None);
    GateInput rec = base; rec.verb = Verb::NotecardFetch; rec.phase = Phase::Recovered;
    ck("c648 recovered dispatch", (int)gate(rec).outcome, (int)Outcome::Dispatch);
    GateInput bad = base; bad.verbValid = false;
    p = gate(bad);
    ck("c648 bad verb rejected", (int)p.outcome, (int)Outcome::Rejected);
    ck("c648 bad verb reason", (int)p.reason, (int)Reason::InvalidVerb);
    ck("c648 bad verb terminal", p.terminal?1:0, 1);
    GateInput badArgs = base; badArgs.argumentsValid = false; badArgs.phase = Phase::Reconnecting;
    p = gate(badArgs);
    ck("c648 bad args rejected recovering", (int)p.outcome, (int)Outcome::Rejected);
    ck("c648 bad args reason", (int)p.reason, (int)Reason::InvalidArguments);
    ck("c648 bad args draft kept", p.preserveIntent?1:0, 1);
    ck("c648 bad args no auto", p.autoRetry?1:0, 0);
    GateInput out = base; out.loggedIn = false;
    p = gate(out);
    ck("c648 logged out unavailable", (int)p.outcome, (int)Outcome::Unavailable);
    ck("c648 logged out reason", (int)p.reason, (int)Reason::LoggedOut);
    ck("c648 logged out expires", (int)p.disposition, (int)Disposition::ExpireIntent);
    ck("c648 logged out no preserve", p.preserveIntent?1:0, 0);
    GateInput noCap = base; noCap.capabilityPresent = false;
    p = gate(noCap);
    ck("c648 no cap unavailable", (int)p.outcome, (int)Outcome::Unavailable);
    ck("c648 no cap reason", (int)p.reason, (int)Reason::CapabilityAbsent);
    ck("c648 no cap no auto", (int)p.disposition, (int)Disposition::NoAutoRetry);
    ck("c648 no cap preserve", p.preserveIntent?1:0, 1);
    cks("c648 no cap key", std::string(p.sourceKey).c_str(), "inventory.verb.unavailable.capability");
    GateInput failed = base; failed.phase = Phase::Failed;
    p = gate(failed);
    ck("c648 failed unavailable", (int)p.outcome, (int)Outcome::Unavailable);
    ck("c648 failed reason", (int)p.reason, (int)Reason::RecoveryFailed);
    ck("c648 failed manual", (int)p.disposition, (int)Disposition::ManualRetry);
    ck("c648 failed give reconfirm", p.userReconfirm?1:0, 1);
    GateInput failedRead = failed; failedRead.verb = Verb::TaskInventoryRequest;
    ck("c648 failed read no reconfirm", gate(failedRead).userReconfirm?1:0, 0);
    GateInput det = base; det.phase = Phase::Detecting;
    p = gate(det);
    ck("c648 detecting unavailable", (int)p.outcome, (int)Outcome::Unavailable);
    ck("c648 detecting reason", (int)p.reason, (int)Reason::Recovering);
    ck("c648 detecting give held", (int)p.disposition, (int)Disposition::HoldForReconfirm);
    ck("c648 detecting give no auto", p.autoRetry?1:0, 0);
    ck("c648 detecting preserve", p.preserveIntent?1:0, 1);
    cks("c648 recovering key", std::string(p.sourceKey).c_str(), "inventory.verb.unavailable.recovering");
    GateInput off = base; off.phase = Phase::Reconnecting; off.isOnline = false;
    p = gate(off);
    ck("c648 offline reason", (int)p.reason, (int)Reason::Offline);
    cks("c648 offline key", std::string(p.sourceKey).c_str(), "inventory.verb.unavailable.offline");
    GateInput idleOff = base; idleOff.isOnline = false;
    ck("c648 idle offline unavailable", (int)gate(idleOff).outcome, (int)Outcome::Unavailable);
    ck("c648 idle offline reason", (int)gate(idleOff).reason, (int)Reason::Offline);
    /* Held disposition per verb while recovering. */
    const Verb verbs[5] = {Verb::TaskInventoryRequest, Verb::NotecardFetch, Verb::NotecardSave, Verb::NotecardCreate, Verb::GiveItem};
    const int wantDisp[5] = {(int)Disposition::AutoRetryOnRecovered, (int)Disposition::AutoRetryOnRecovered, (int)Disposition::HoldForReconfirm, (int)Disposition::HoldForReconfirm, (int)Disposition::HoldForReconfirm};
    for (int i = 0; i < 5; i++) {
      GateInput g = base; g.verb = verbs[i]; g.phase = Phase::Reconnecting;
      ck("c648 held disposition", (int)gate(g).disposition, wantDisp[i]);
      ck("c648 held never rejected", (int)gate(g).outcome, (int)Outcome::Unavailable); }
    ck("c648 never modal", gate(det).modal?1:0, 0);
    ck("c648 never focus steal", gate(det).focusSteal?1:0, 0);
    /* In-flight classification (D-C648-4). */
    ck("c648 flight valid 0", validFlightResult(0)?1:0, 1);
    ck("c648 flight valid 4", validFlightResult(4)?1:0, 1);
    ck("c648 flight valid 5", validFlightResult(5)?1:0, 0);
    ck("c648 flight valid -1", validFlightResult(-1)?1:0, 0);
    p = classify(Verb::GiveItem, FlightResult::Acked);
    ck("c648 acked dispatch", (int)p.outcome, (int)Outcome::Dispatch);
    p = classify(Verb::GiveItem, FlightResult::RefusedByGrid);
    ck("c648 refused rejected", (int)p.outcome, (int)Outcome::Rejected);
    ck("c648 refused reason", (int)p.reason, (int)Reason::RefusedByGrid);
    ck("c648 refused terminal", p.terminal?1:0, 1);
    ck("c648 refused no auto", p.autoRetry?1:0, 0);
    cks("c648 refused key", std::string(p.sourceKey).c_str(), "inventory.verb.rejected");
    p = classify(Verb::GiveItem, FlightResult::TransportLostBeforeSend);
    ck("c648 before-send unavailable", (int)p.outcome, (int)Outcome::Unavailable);
    ck("c648 before-send reason", (int)p.reason, (int)Reason::TransportLostBeforeSend);
    ck("c648 before-send give held", (int)p.disposition, (int)Disposition::HoldForReconfirm);
    p = classify(Verb::NotecardFetch, FlightResult::TransportLostBeforeSend);
    ck("c648 before-send fetch auto", p.autoRetry?1:0, 1);
    p = classify(Verb::GiveItem, FlightResult::TransportLostAfterSend);
    ck("c648 after-send unavailable", (int)p.outcome, (int)Outcome::Unavailable);
    ck("c648 after-send reason", (int)p.reason, (int)Reason::OutcomeUnknown);
    ck("c648 after-send verify", (int)p.disposition, (int)Disposition::VerifyBeforeRetry);
    ck("c648 after-send no auto", p.autoRetry?1:0, 0);
    ck("c648 after-send reconfirm", p.userReconfirm?1:0, 1);
    cks("c648 unknown key", std::string(p.sourceKey).c_str(), "inventory.verb.unknown_outcome");
    p = classify(Verb::NotecardCreate, FlightResult::TimedOut);
    ck("c648 timeout create verify", (int)p.disposition, (int)Disposition::VerifyBeforeRetry);
    p = classify(Verb::NotecardSave, FlightResult::TimedOut);
    ck("c648 timeout save verify", (int)p.disposition, (int)Disposition::VerifyBeforeRetry);
    p = classify(Verb::NotecardFetch, FlightResult::TimedOut);
    ck("c648 timeout fetch auto", p.autoRetry?1:0, 1);
    ck("c648 timeout fetch disposition", (int)p.disposition, (int)Disposition::AutoRetryOnRecovered);
    p = classify(Verb::TaskInventoryRequest, FlightResult::TransportLostAfterSend);
    ck("c648 after-send task auto", p.autoRetry?1:0, 1);
    /* Manifest / ABI audit. */
    auto countText7 = [](const std::string& text, const char* needle) {
      int n = 0; size_t pos = 0;
      while ((pos = text.find(needle, pos)) != std::string::npos) { n++; pos++; }
      return n; };
    ck("c648 cmake lists policy", countText7(slurp("CMakeLists.txt"), "InventoryVerbPolicy.h"), 1);
    ck("c648 stub includes policy", countText7(slurp("tools/linkpoint_base_stub.cpp"), "#include \"linkpoint_linux/InventoryVerbPolicy.h\""), 1);
    ck("c648 doc exists", countText7(slurp("docs/C648-INVENTORY-VERB-PARAMETERS.md"), "D-C648-4"), 1);
    int64_t v = 0;
    ck("c648 abi cycle rc", lp_c648_inventoryverb_constant(1, &v), LP_OK);
    ck("c648 abi cycle", v, 648);
    ck("c648 abi verbs rc", lp_c648_inventoryverb_constant(3, &v), LP_OK);
    ck("c648 abi verbs", v, 5);
    ck("c648 abi unavailable rc", lp_c648_inventoryverb_constant(4, &v), LP_OK);
    ck("c648 abi unavailable", v, 2);
    ck("c648 abi bad", lp_c648_inventoryverb_constant(99, &v), LP_INVALID_ARGUMENT);
    ck("c648 abi null", lp_c648_inventoryverb_constant(0, nullptr), LP_INVALID_ARGUMENT);
    const char* str = nullptr;
    ck("c648 abi string rc", lp_c648_inventoryverb_string(2, &str), LP_OK);
    cks("c648 abi recovering key", str, "inventory.verb.unavailable.recovering");
    ck("c648 abi string bad", lp_c648_inventoryverb_string(9, &str), LP_INVALID_ARGUMENT);
    int32_t dd = 0;
    for (int k = 0; k < 4; k++) {
      ck("c648 abi decision rc", lp_c648_inventoryverb_decision(k, &dd), LP_OK);
      ck("c648 abi decision", dd, 1); }
    ck("c648 abi decision bad", lp_c648_inventoryverb_decision(9, &dd), LP_INVALID_ARGUMENT);
    ck("c648 abi plan all", lp_c648_inventoryverb_plan(1,1,1,1,1,1,1,1,1,1,&dd), LP_OK);
    ck("c648 abi plan all val", dd, 1);
    ck("c648 abi plan missing", lp_c648_inventoryverb_plan(1,1,1,1,1,1,1,1,1,0,&dd), LP_OK);
    ck("c648 abi plan missing val", dd, 0); }
  /* C649 Qt consumer of inventory-verb gate. */
  { using namespace linkpoint::inventoryverbconsumer;
    namespace iv = linkpoint::inventoryverb;
    using linkpoint::sessionrecovery::Phase;
    ck("c649 ok649", inventoryVerbConsumerOk649()?1:0, 1);
    ck("c649 cycle", kCycle, 649);
    ck("c649 decisions", kDecisions, 4);
    ck("c649 catalogue keys", kCatalogueKeys, 7);
    const char* keys[] = {"inventory.verb.rejected",
      "inventory.verb.unavailable.logged_out",
      "inventory.verb.unavailable.capability",
      "inventory.verb.unavailable.recovery_failed",
      "inventory.verb.unavailable.recovering",
      "inventory.verb.unavailable.offline",
      "inventory.verb.unknown_outcome"};
    for (const char* k : keys)
      ck("c649 catalogue text", sourceText(k).empty()?0:1, 1);
    ck("c649 catalogue unknown", sourceText("bogus").empty()?1:0, 1);
    ck("c649 catalogue empty", sourceText("").empty()?1:0, 1);
    for (int v = 0; v < iv::kVerbCount; v++)
      ck("c649 verb label", verbLabel(static_cast<iv::Verb>(v)).empty()?0:1, 1);
    ck("c649 label unknown", verbLabel(static_cast<iv::Verb>(9)).empty()?1:0, 1);
    ck("c649 queueable auto", queueable(iv::Disposition::AutoRetryOnRecovered)?1:0, 1);
    ck("c649 queueable reconfirm", queueable(iv::Disposition::HoldForReconfirm)?1:0, 1);
    ck("c649 queueable manual", queueable(iv::Disposition::ManualRetry)?1:0, 1);
    ck("c649 queueable verify", queueable(iv::Disposition::VerifyBeforeRetry)?1:0, 1);
    ck("c649 queueable terminal", queueable(iv::Disposition::Terminal)?1:0, 0);
    ck("c649 queueable expire", queueable(iv::Disposition::ExpireIntent)?1:0, 0);
    ck("c649 queueable noauto", queueable(iv::Disposition::NoAutoRetry)?1:0, 0);
    ck("c649 queueable dispatch", queueable(iv::Disposition::DispatchNow)?1:0, 0);
    iv::GateInput rec{iv::Verb::GiveItem,true,true,true,true,Phase::Reconnecting,true};
    iv::GateInput rd = rec; rd.verb = iv::Verb::TaskInventoryRequest;
    iv::GateInput ok = rec; ok.phase = Phase::Idle;
    iv::GateInput nc = ok; nc.capabilityPresent = false;
    iv::GateInput lo = ok; lo.loggedIn = false;
    iv::GateInput bad = rec; bad.argumentsValid = false;
    iv::GateInput failed = rec; failed.phase = Phase::Failed;
    HeldQueue q;
    ck("c649 submit dispatch", (int)q.submit(iv::Verb::GiveItem,"a",iv::gate(ok)), (int)QueueAction::DispatchNow);
    ck("c649 dispatch not held", (int)q.size(), 0);
    ck("c649 submit give held", (int)q.submit(iv::Verb::GiveItem,"a",iv::gate(rec)), (int)QueueAction::QueuedAwaitingUser);
    ck("c649 submit read held", (int)q.submit(iv::Verb::TaskInventoryRequest,"t",iv::gate(rd)), (int)QueueAction::QueuedAutoRetry);
    ck("c649 submit dup replaces", (int)q.submit(iv::Verb::GiveItem,"a",iv::gate(rec)), (int)QueueAction::ReplacedHeld);
    ck("c649 dup size", (int)q.size(), 2);
    ck("c649 submit nocap", (int)q.submit(iv::Verb::GiveItem,"b",iv::gate(nc)), (int)QueueAction::NotQueued);
    ck("c649 submit loggedout", (int)q.submit(iv::Verb::GiveItem,"b",iv::gate(lo)), (int)QueueAction::NotQueued);
    ck("c649 submit rejected", (int)q.submit(iv::Verb::GiveItem,"b",iv::gate(bad)), (int)QueueAction::NotQueued);
    ck("c649 notqueued size", (int)q.size(), 2);
    ck("c649 awaiting", q.anyAwaitingUser()?1:0, 1);
    auto drained = q.drainOnRecovered();
    ck("c649 drain count", (int)drained.size(), 1);
    ck("c649 drain verb", (int)drained[0].verb, (int)iv::Verb::TaskInventoryRequest);
    ck("c649 drain keeps give", (int)q.size(), 1);
    ck("c649 drain again empty", (int)q.drainOnRecovered().size(), 0);
    ck("c649 confirm still recovering", q.confirm(iv::Verb::GiveItem,"a",iv::gate(rec))?1:0, 0);
    ck("c649 confirm kept held", (int)q.size(), 1);
    ck("c649 confirm wrong target", q.confirm(iv::Verb::GiveItem,"zz",iv::gate(ok))?1:0, 0);
    ck("c649 confirm dispatch", q.confirm(iv::Verb::GiveItem,"a",iv::gate(ok))?1:0, 1);
    ck("c649 confirm empties", (int)q.size(), 0);
    ck("c649 confirm gone", q.confirm(iv::Verb::GiveItem,"a",iv::gate(ok))?1:0, 0);
    q.submit(iv::Verb::GiveItem,"a",iv::gate(failed));
    ck("c649 failed held manual", (int)q.held()[0].disposition, (int)iv::Disposition::ManualRetry);
    ck("c649 failed no drain", (int)q.drainOnRecovered().size(), 0);
    ck("c649 discard", q.discard(iv::Verb::GiveItem,"a")?1:0, 1);
    ck("c649 discard gone", q.discard(iv::Verb::GiveItem,"a")?1:0, 0);
    q.submit(iv::Verb::GiveItem,"a",iv::gate(rec));
    q.submit(iv::Verb::NotecardSave,"n",iv::gate(rec));
    ck("c649 expire count", (int)q.expireAll(), 2);
    ck("c649 expire empties", (int)q.size(), 0);
    ck("c649 expire again", (int)q.expireAll(), 0);
    iv::Plan verify = iv::classify(iv::Verb::GiveItem, iv::FlightResult::TimedOut);
    ck("c649 verify queued", (int)q.submit(iv::Verb::GiveItem,"a",verify), (int)QueueAction::QueuedAwaitingUser);
    ck("c649 verify no drain", (int)q.drainOnRecovered().size(), 0);
    ck("c649 submitEnabled idle", submitEnabled(true,true,Phase::Idle)?1:0, 1);
    ck("c649 submitEnabled recovering", submitEnabled(true,true,Phase::Reconnecting)?1:0, 1);
    ck("c649 submitEnabled detecting", submitEnabled(true,true,Phase::Detecting)?1:0, 1);
    ck("c649 submitEnabled failed", submitEnabled(true,true,Phase::Failed)?1:0, 0);
    ck("c649 submitEnabled nocap", submitEnabled(true,false,Phase::Idle)?1:0, 0);
    ck("c649 submitEnabled loggedout", submitEnabled(false,true,Phase::Idle)?1:0, 0);
    auto countText8 = [](const std::string& text, const char* needle) {
      int n = 0; size_t pos = 0;
      while ((pos = text.find(needle, pos)) != std::string::npos) { n++; pos++; }
      return n; };
    const std::string sch = slurp("include/linkpoint_linux/SessionController.h");
    const std::string scc = slurp("src/SessionController.cpp");
    const std::string mn = slurp("src/main.cpp");
    ck("c649 cmake lists consumer", countText8(slurp("CMakeLists.txt"), "InventoryVerbConsumer.h"), 1);
    ck("c649 stub includes consumer", countText8(slurp("tools/linkpoint_base_stub.cpp"), "#include \"linkpoint_linux/InventoryVerbConsumer.h\""), 1);
    ck("c649 doc exists", countText8(slurp("docs/C649-INVENTORY-VERB-CONSUMER-PARAMETERS.md"), "D-C649-4"), 1);
    ck("c649 prop capability", countText8(sch, "Q_PROPERTY(bool inventoryVerbCapability"), 1);
    ck("c649 prop held count", countText8(sch, "Q_PROPERTY(int heldInventoryVerbCount"), 1);
    ck("c649 prop awaiting", countText8(sch, "Q_PROPERTY(bool inventoryVerbAwaitingUser"), 1);
    ck("c649 slot request", countText8(sch, "void requestInventoryVerb(int verb"), 1);
    ck("c649 slot confirm", countText8(sch, "void confirmHeldInventoryVerb();"), 1);
    ck("c649 slot discard", countText8(sch, "void discardHeldInventoryVerb();"), 1);
    ck("c649 signal notice", countText8(sch, "void inventoryVerbNotice(int outcome"), 1);
    ck("c649 signal dispatch", countText8(sch, "void inventoryVerbDispatchRequested("), 1);
    ck("c649 cpp gate", countText8(scc, "iv::gate(in)"), 2);
    ck("c649 cpp submit", countText8(scc, "m_heldInventoryVerbs.submit("), 1);
    ck("c649 cpp drain", countText8(scc, "drainOnRecovered()"), 1);
    ck("c649 cpp expire", countText8(scc, "m_heldInventoryVerbs.expireAll()"), 2);
    ck("c649 main confirm action", countText8(mn, "inventory_confirm_held"), 1);
    ck("c649 main discard action", countText8(mn, "inventory_discard_held"), 1);
    ck("c649 main sourceText", countText8(mn, "sourceText(inventoryNoticeKey"), 2);
    ck("c649 main project held", countText8(mn, "auto projectHeldInventory"), 1);
    int64_t v = 0;
    ck("c649 abi cycle rc", lp_c649_inventoryverbconsumer_constant(1, &v), LP_OK);
    ck("c649 abi cycle", v, 649);
    ck("c649 abi keys rc", lp_c649_inventoryverbconsumer_constant(3, &v), LP_OK);
    ck("c649 abi keys", v, 7);
    ck("c649 abi bad", lp_c649_inventoryverbconsumer_constant(99, &v), LP_INVALID_ARGUMENT);
    ck("c649 abi null", lp_c649_inventoryverbconsumer_constant(0, nullptr), LP_INVALID_ARGUMENT);
    const char* str = nullptr;
    ck("c649 abi string rc", lp_c649_inventoryverbconsumer_string(2, &str), LP_OK);
    cks("c649 abi capability key", str, "inventory.verb.unavailable.capability");
    ck("c649 abi string bad", lp_c649_inventoryverbconsumer_string(9, &str), LP_INVALID_ARGUMENT);
    int32_t dd = 0;
    for (int k = 0; k < 4; k++) {
      ck("c649 abi decision rc", lp_c649_inventoryverbconsumer_decision(k, &dd), LP_OK);
      ck("c649 abi decision", dd, 1); }
    ck("c649 abi decision bad", lp_c649_inventoryverbconsumer_decision(9, &dd), LP_INVALID_ARGUMENT);
    ck("c649 abi plan all", lp_c649_inventoryverbconsumer_plan(1,1,1,1,1,1,1,1,1,1,&dd), LP_OK);
    ck("c649 abi plan all val", dd, 1);
    ck("c649 abi plan missing", lp_c649_inventoryverbconsumer_plan(1,1,1,1,1,1,1,1,1,0,&dd), LP_OK);
    ck("c649 abi plan missing val", dd, 0); }

  /* C650 inventory-verb lifecycle. */
  { using namespace linkpoint::inventoryverblifecycle;
    namespace ivc = linkpoint::inventoryverbconsumer;
    namespace iv = linkpoint::inventoryverb;
    using linkpoint::sessionrecovery::Phase;
    ck("c650 ok650", inventoryVerbLifecycleOk650()?1:0, 1);
    ck("c650 cycle", kCycle, 650);
    ck("c650 decisions", kDecisions, 4);
    iv::GateInput rec{iv::Verb::GiveItem,true,true,true,true,Phase::Reconnecting,true};
    iv::GateInput ok = rec; ok.phase = Phase::Idle;
    iv::GateInput nc = ok; nc.capabilityPresent = false;
    iv::GateInput lo = ok; lo.loggedIn = false;
    iv::GateInput bad = rec; bad.argumentsValid = false;
    iv::GateInput rd = rec; rd.verb = iv::Verb::TaskInventoryRequest;
    ivc::HeldQueue q;
    q.submit(iv::Verb::GiveItem,"a",iv::gate(rec));
    ck("c650 held before dispatch", (int)q.size(), 1);
    ck("c650 dispatch supersedes", (int)q.submit(iv::Verb::GiveItem,"a",iv::gate(ok)), (int)ivc::QueueAction::DispatchNow);
    ck("c650 stale twin dropped", (int)q.size(), 0);
    ck("c650 confirm after dispatch gone", (int)q.confirmOutcome(iv::Verb::GiveItem,"a",iv::gate(ok)), (int)ivc::ConfirmOutcome::NotFound);
    q.submit(iv::Verb::GiveItem,"a",iv::gate(rec));
    ck("c650 nocap supersedes", (int)q.submit(iv::Verb::GiveItem,"a",iv::gate(nc)), (int)ivc::QueueAction::NotQueued);
    ck("c650 nocap twin dropped", (int)q.size(), 0);
    q.submit(iv::Verb::GiveItem,"a",iv::gate(rec));
    q.submit(iv::Verb::GiveItem,"b",iv::gate(rec));
    ck("c650 rejected supersedes own", (int)q.submit(iv::Verb::GiveItem,"a",iv::gate(bad)), (int)ivc::QueueAction::NotQueued);
    ck("c650 other target kept", (int)q.size(), 1);
    ck("c650 empty refused", (int)q.submit(iv::Verb::GiveItem,"",iv::gate(rec)), (int)ivc::QueueAction::NotQueued);
    ck("c650 empty touches nothing", (int)q.size(), 1);
    ck("c650 confirm kept held", (int)q.confirmOutcome(iv::Verb::GiveItem,"b",iv::gate(rec)), (int)ivc::ConfirmOutcome::KeptHeld);
    ck("c650 kept size", (int)q.size(), 1);
    ck("c650 confirm dropped nocap", (int)q.confirmOutcome(iv::Verb::GiveItem,"b",iv::gate(nc)), (int)ivc::ConfirmOutcome::DroppedExpired);
    ck("c650 dropped size", (int)q.size(), 0);
    q.submit(iv::Verb::GiveItem,"b",iv::gate(rec));
    ck("c650 confirm dropped loggedout", (int)q.confirmOutcome(iv::Verb::GiveItem,"b",iv::gate(lo)), (int)ivc::ConfirmOutcome::DroppedExpired);
    q.submit(iv::Verb::TaskInventoryRequest,"t",iv::gate(rd));
    ck("c650 confirm not awaiting", (int)q.confirmOutcome(iv::Verb::TaskInventoryRequest,"t",iv::gate(ok)), (int)ivc::ConfirmOutcome::NotAwaiting);
    ck("c650 drain gated nocap", (int)q.drainOnRecoveredGated(true,false).size(), 0);
    ck("c650 drain gated kept", (int)q.size(), 1);
    ck("c650 drain gated loggedout", (int)q.drainOnRecoveredGated(false,true).size(), 0);
    ck("c650 drain gated ok", (int)q.drainOnRecoveredGated(true,true).size(), 1);
    ck("c650 drain empties", (int)q.size(), 0);
    q.submit(iv::Verb::GiveItem,"a",iv::gate(rec));
    q.submit(iv::Verb::NotecardSave,"n",iv::gate(rec));
    HeldState hs = heldState(q);
    ck("c650 state count", hs.count, 2);
    ck("c650 state awaiting", hs.awaiting?1:0, 1);
    ck("c650 state oldest verb", hs.oldestAwaitingVerb, (int)iv::Verb::GiveItem);
    ck("c650 state oldest target", hs.oldestAwaitingTarget=="a"?1:0, 1);
    ck("c650 notify identical quiet", notifyPlan(hs,hs).any()?1:0, 0);
    HeldState hs2 = hs; hs2.count = 1;
    NotifyPlan np = notifyPlan(hs,hs2);
    ck("c650 notify count only", (np.count&&!np.awaiting&&!np.verb&&!np.target)?1:0, 1);
    HeldState empty;
    ck("c650 empty verb -1", empty.oldestAwaitingVerb, -1);
    NotifyPlan np2 = notifyPlan(hs,empty);
    ck("c650 notify all", (np2.count&&np2.awaiting&&np2.verb&&np2.target)?1:0, 1);
    ck("c650 clears dispatch", clearsNotice(NoticeEvent::Dispatch)?1:0, 1);
    ck("c650 clears discard", clearsNotice(NoticeEvent::Discard)?1:0, 1);
    ck("c650 clears session end", clearsNotice(NoticeEvent::SessionEnd)?1:0, 1);
    ck("c650 keeps kept-held", clearsNotice(NoticeEvent::KeptHeld)?1:0, 0);
    ck("c650 keeps dropped", clearsNotice(NoticeEvent::DroppedExpired)?1:0, 0);
    ck("c650 keeps queued", clearsNotice(NoticeEvent::Queued)?1:0, 0);
    auto countText9 = [](const std::string& text, const char* needle) {
      int n = 0; size_t pos = 0;
      while ((pos = text.find(needle, pos)) != std::string::npos) { n++; pos++; }
      return n; };
    const std::string sch = slurp("include/linkpoint_linux/SessionController.h");
    const std::string scc = slurp("src/SessionController.cpp");
    const std::string mn = slurp("src/main.cpp");
    ck("c650 cmake lists lifecycle", countText9(slurp("CMakeLists.txt"), "InventoryVerbLifecyclePolicy.h"), 1);
    ck("c650 stub includes lifecycle", countText9(slurp("tools/linkpoint_base_stub.cpp"), "#include \"linkpoint_linux/InventoryVerbLifecyclePolicy.h\""), 1);
    ck("c650 doc exists", countText9(slurp("docs/C650-INVENTORY-VERB-LIFECYCLE-PARAMETERS.md"), "D-C650-4"), 1);
    ck("c650 prop verb", countText9(sch, "Q_PROPERTY(int heldInventoryVerb\n"), 1);
    ck("c650 prop target", countText9(sch, "Q_PROPERTY(QString heldInventoryTarget"), 1);
    ck("c650 cpp confirmOutcome", countText9(scc, "confirmOutcome("), 1);
    ck("c650 cpp gated drain", countText9(scc, "drainOnRecoveredGated("), 1);
    ck("c650 cpp notifyPlan", countText9(scc, "notifyPlan(m_lastHeldInventoryState"), 1);
    ck("c650 main named confirm", countText9(mn, "Confirm held inventory action: "), 1);
    ck("c650 main clears notice", countText9(mn, "inventoryNoticeKey.clear()"), 3);
    int64_t v = 0;
    ck("c650 abi cycle rc", lp_c650_inventoryverblifecycle_constant(1, &v), LP_OK);
    ck("c650 abi cycle", v, 650);
    ck("c650 abi decisions rc", lp_c650_inventoryverblifecycle_constant(2, &v), LP_OK);
    ck("c650 abi decisions", v, 4);
    ck("c650 abi bad", lp_c650_inventoryverblifecycle_constant(99, &v), LP_INVALID_ARGUMENT);
    ck("c650 abi null", lp_c650_inventoryverblifecycle_constant(0, nullptr), LP_INVALID_ARGUMENT);
    const char* str = nullptr;
    ck("c650 abi string rc", lp_c650_inventoryverblifecycle_string(3, &str), LP_OK);
    cks("c650 abi string val", str, "heldInventoryVerb");
    ck("c650 abi string bad", lp_c650_inventoryverblifecycle_string(9, &str), LP_INVALID_ARGUMENT);
    int32_t dd = 0;
    for (int k = 0; k < 4; k++) {
      ck("c650 abi decision rc", lp_c650_inventoryverblifecycle_decision(k, &dd), LP_OK);
      ck("c650 abi decision", dd, 1); }
    ck("c650 abi decision bad", lp_c650_inventoryverblifecycle_decision(9, &dd), LP_INVALID_ARGUMENT);
    ck("c650 abi plan all", lp_c650_inventoryverblifecycle_plan(1,1,1,1,1,1,1,1,1,1,&dd), LP_OK);
    ck("c650 abi plan all val", dd, 1);
    ck("c650 abi plan missing", lp_c650_inventoryverblifecycle_plan(1,1,1,1,1,1,1,1,1,0,&dd), LP_OK);
    ck("c650 abi plan missing val", dd, 0); }

  /* C651 base tarball pre-extraction gate. */
  { using namespace linkpoint::basetarball;
    ck("c651 ok651", baseTarballExtractionOk651()?1:0, 1);
    ck("c651 cycle", kCycle, 651);
    ck("c651 decisions", kDecisions, 4);
    ck("c651 so cap mib", (long long)(kMaxSoBytes/1048576), 512);
    ck("c651 header cap mib", (long long)(kMaxHeaderBytes/1048576), 32);
    ck("c651 total cap mib", (long long)(kMaxTotalBytes/1048576), 544);
    auto mem = [](const char* n, MemberKind k, std::uint64_t sz,
                  std::uint32_t mode, const char* lt = "") {
      return Member{n, k, sz, mode, lt}; };
    const Member so = mem("liblinkpointbase.so", MemberKind::Regular, 1048576, 0755);
    const Member hdr = mem("liblinkpointbase_api.h", MemberKind::Regular, 4096, 0644);
    ck("c651 good pair", (int)validateMembers({so, hdr}), (int)Defect::None);
    ck("c651 dot-slash pair", (int)validateMembers(
        {mem("./liblinkpointbase.so", MemberKind::Regular, 10, 0755),
         mem("./liblinkpointbase_api.h", MemberKind::Regular, 10, 0644)}),
       (int)Defect::None);
    ck("c651 reversed pair", (int)validateMembers({hdr, so}), (int)Defect::None);
    ck("c651 empty archive", (int)validateMembers({}), (int)Defect::EmptyArchive);
    ck("c651 too many", (int)validateMembers({so, hdr, so}), (int)Defect::TooManyMembers);
    ck("c651 missing header", (int)validateMembers({so}), (int)Defect::MissingCanonical);
    ck("c651 duplicate so", (int)validateMembers({so, so}), (int)Defect::DuplicateEntry);
    ck("c651 unexpected", (int)validateMembers(
        {so, mem("README", MemberKind::Regular, 10, 0644)}),
       (int)Defect::UnexpectedEntry);
    ck("c651 legacy so", (int)validateMembers(
        {mem("liblinkpoint_base.so", MemberKind::Regular, 10, 0755), hdr}),
       (int)Defect::LegacyNames);
    ck("c651 legacy header", (int)validateMembers(
        {so, mem("linkpoint_base.h", MemberKind::Regular, 10, 0644)}),
       (int)Defect::LegacyNames);
    ck("c651 traversal", (int)validateMembers(
        {mem("../liblinkpointbase.so", MemberKind::Regular, 10, 0755), hdr}),
       (int)Defect::UnsafePath);
    ck("c651 absolute", (int)validateMembers(
        {mem("/liblinkpointbase.so", MemberKind::Regular, 10, 0755), hdr}),
       (int)Defect::UnsafePath);
    ck("c651 backslash", (int)validateMembers(
        {mem("..\\liblinkpointbase.so", MemberKind::Regular, 10, 0755), hdr}),
       (int)Defect::UnsafePath);
    ck("c651 double slash", (int)validateMembers(
        {mem(".//liblinkpointbase.so", MemberKind::Regular, 10, 0755), hdr}),
       (int)Defect::UnsafePath);
    ck("c651 trailing slash", (int)validateMembers(
        {mem("liblinkpointbase.so/", MemberKind::Regular, 10, 0755), hdr}),
       (int)Defect::UnsafePath);
    ck("c651 double dot-slash", (int)validateMembers(
        {mem("././liblinkpointbase.so", MemberKind::Regular, 10, 0755), hdr}),
       (int)Defect::UnsafePath);
    ck("c651 bare dotdot", (int)validateMembers(
        {mem("..", MemberKind::Regular, 10, 0755), hdr}),
       (int)Defect::UnsafePath);
    ck("c651 nested", (int)validateMembers(
        {mem("lib/liblinkpointbase.so", MemberKind::Regular, 10, 0755), hdr}),
       (int)Defect::NestedPath);
    ck("c651 nested dot-slash", (int)validateMembers(
        {mem("./lib/liblinkpointbase.so", MemberKind::Regular, 10, 0755), hdr}),
       (int)Defect::NestedPath);
    for (MemberKind k : {MemberKind::Directory, MemberKind::Symlink,
                         MemberKind::Hardlink, MemberKind::Device,
                         MemberKind::Fifo, MemberKind::Other})
      ck("c651 non-regular", (int)validateMembers(
          {mem("liblinkpointbase.so", k, 10, 0755), hdr}),
         (int)Defect::NonRegularMember);
    ck("c651 link target", (int)validateMembers(
        {mem("liblinkpointbase.so", MemberKind::Regular, 10, 0755, "/etc/passwd"), hdr}),
       (int)Defect::LinkTargetPresent);
    ck("c651 setuid", (int)validateMembers(
        {mem("liblinkpointbase.so", MemberKind::Regular, 10, 04755), hdr}),
       (int)Defect::PrivilegedMode);
    ck("c651 setgid", (int)validateMembers(
        {mem("liblinkpointbase.so", MemberKind::Regular, 10, 02755), hdr}),
       (int)Defect::PrivilegedMode);
    ck("c651 sticky", (int)validateMembers(
        {so, mem("liblinkpointbase_api.h", MemberKind::Regular, 10, 01644)}),
       (int)Defect::PrivilegedMode);
    ck("c651 world-writable so", (int)validateMembers(
        {mem("liblinkpointbase.so", MemberKind::Regular, 10, 0777), hdr}),
       (int)Defect::WorldWritable);
    ck("c651 world-writable header", (int)validateMembers(
        {so, mem("liblinkpointbase_api.h", MemberKind::Regular, 10, 0666)}),
       (int)Defect::WorldWritable);
    ck("c651 executable header", (int)validateMembers(
        {so, mem("liblinkpointbase_api.h", MemberKind::Regular, 10, 0755)}),
       (int)Defect::ExecutableHeader);
    ck("c651 executable so ok", (int)validateMembers(
        {mem("liblinkpointbase.so", MemberKind::Regular, 10, 0700), hdr}),
       (int)Defect::None);
    ck("c651 empty so", (int)validateMembers(
        {mem("liblinkpointbase.so", MemberKind::Regular, 0, 0755), hdr}),
       (int)Defect::EmptyMember);
    ck("c651 empty header", (int)validateMembers(
        {so, mem("liblinkpointbase_api.h", MemberKind::Regular, 0, 0644)}),
       (int)Defect::EmptyMember);
    ck("c651 oversize so", (int)validateMembers(
        {mem("liblinkpointbase.so", MemberKind::Regular, kMaxSoBytes + 1, 0755), hdr}),
       (int)Defect::OversizeMember);
    ck("c651 so at cap ok", (int)validateMembers(
        {mem("liblinkpointbase.so", MemberKind::Regular, kMaxSoBytes, 0755), hdr}),
       (int)Defect::None);
    ck("c651 oversize header", (int)validateMembers(
        {so, mem("liblinkpointbase_api.h", MemberKind::Regular, kMaxHeaderBytes + 1, 0644)}),
       (int)Defect::OversizeMember);
    ck("c651 header at cap ok", (int)validateMembers(
        {so, mem("liblinkpointbase_api.h", MemberKind::Regular, kMaxHeaderBytes, 0644)}),
       (int)Defect::None);
    cks("c651 defect name unsafe", std::string(defectName(Defect::UnsafePath)).c_str(), "unsafe-path");
    cks("c651 defect name nonregular", std::string(defectName(Defect::NonRegularMember)).c_str(), "non-regular-member");
    cks("c651 defect name oversize", std::string(defectName(Defect::OversizeMember)).c_str(), "oversize-member");
    const std::string dig(64, 'a');
    const std::string tar = "linkpoint-base-0.1.0-linux-x64.tar.gz";
    ck("c651 sums ok", (int)verifyChecksumFile(dig + "  " + tar + "\n", tar, dig),
       (int)ChecksumVerdict::Ok);
    ck("c651 sums uppercase ok", (int)verifyChecksumFile(
        std::string(64, 'A') + "  " + tar + "\n", tar, dig),
       (int)ChecksumVerdict::Ok);
    ck("c651 sums binary marker", (int)verifyChecksumFile(
        dig + " *" + tar + "\n", tar, dig), (int)ChecksumVerdict::Ok);
    ck("c651 sums missing", (int)verifyChecksumFile(
        dig + "  other.tar.gz\n", tar, dig), (int)ChecksumVerdict::MissingEntry);
    ck("c651 sums duplicate", (int)verifyChecksumFile(
        dig + "  " + tar + "\n" + dig + "  " + tar + "\n", tar, dig),
       (int)ChecksumVerdict::DuplicateEntry);
    ck("c651 sums malformed entry", (int)verifyChecksumFile(
        "abc  " + tar + "\n", tar, dig), (int)ChecksumVerdict::MalformedEntry);
    ck("c651 sums mismatch", (int)verifyChecksumFile(
        std::string(64, 'b') + "  " + tar + "\n", tar, dig),
       (int)ChecksumVerdict::DigestMismatch);
    ck("c651 sums crlf refused", (int)verifyChecksumFile(
        dig + "  " + tar + "\r\n", tar, dig), (int)ChecksumVerdict::MalformedFile);
    ck("c651 sums blank interior", (int)verifyChecksumFile(
        dig + "  " + tar + "\n\n" + dig + "  other.tar.gz\n", tar, dig),
       (int)ChecksumVerdict::MalformedFile);
    ck("c651 sums other ignored", (int)verifyChecksumFile(
        dig + "  other.tar.gz\n" + dig + "  " + tar + "\n", tar, dig),
       (int)ChecksumVerdict::Ok);
    ck("c651 sums no trailing nl", (int)verifyChecksumFile(
        dig + "  " + tar, tar, dig), (int)ChecksumVerdict::Ok);
    ck("c651 sums bad computed", (int)verifyChecksumFile(
        dig + "  " + tar + "\n", tar, "abc"), (int)ChecksumVerdict::MalformedFile);
    cks("c651 verdict name ok", std::string(checksumVerdictName(ChecksumVerdict::Ok)).c_str(), "ok");
    cks("c651 verdict name dup", std::string(checksumVerdictName(ChecksumVerdict::DuplicateEntry)).c_str(), "duplicate-entry");
    const StagingState ready{true, true, true, true, false, false};
    ck("c651 plan ready", (int)planExtraction({so, hdr}, ready),
       (int)ExtractPlan::ExtractToStaging);
    StagingState s = ready; s.checksumVerified = false;
    ck("c651 plan checksum", (int)planExtraction({so, hdr}, s),
       (int)ExtractPlan::ChecksumUnverified);
    s = ready; s.attestationVerified = false;
    ck("c651 plan attestation", (int)planExtraction({so, hdr}, s),
       (int)ExtractPlan::AttestationUnverified);
    ck("c651 plan members refused", (int)planExtraction({so}, ready),
       (int)ExtractPlan::MembersRefused);
    s = ready; s.stagingSymlink = true;
    ck("c651 plan staging symlink", (int)planExtraction({so, hdr}, s),
       (int)ExtractPlan::StagingIsSymlink);
    s = ready; s.stagingFresh = false;
    ck("c651 plan staging not fresh", (int)planExtraction({so, hdr}, s),
       (int)ExtractPlan::StagingNotFresh);
    s = ready; s.stagingEmpty = false;
    ck("c651 plan staging not empty", (int)planExtraction({so, hdr}, s),
       (int)ExtractPlan::StagingNotEmpty);
    s = ready; s.destinationExists = true;
    ck("c651 plan destination exists", (int)planExtraction({so, hdr}, s),
       (int)ExtractPlan::DestinationExists);
    cks("c651 plan name extract", std::string(extractPlanName(ExtractPlan::ExtractToStaging)).c_str(), "extract-to-staging");
    cks("c651 plan name dest", std::string(extractPlanName(ExtractPlan::DestinationExists)).c_str(), "destination-exists");
    auto countText10 = [](const std::string& text, const char* needle) {
      int n = 0; size_t pos = 0;
      while ((pos = text.find(needle, pos)) != std::string::npos) { n++; pos++; }
      return n; };
    ck("c651 cmake lists policy", countText10(slurp("CMakeLists.txt"), "BaseTarballExtractionPolicy.h"), 1);
    ck("c651 stub includes policy", countText10(slurp("tools/linkpoint_base_stub.cpp"), "#include \"linkpoint_linux/BaseTarballExtractionPolicy.h\""), 1);
    ck("c651 doc exists", countText10(slurp("docs/C651-BASE-TARBALL-EXTRACTION-PARAMETERS.md"), "D-C651-4"), 1);
    int64_t v = 0;
    ck("c651 abi cycle rc", lp_c651_basetarball_constant(1, &v), LP_OK);
    ck("c651 abi cycle", v, 651);
    ck("c651 abi decisions rc", lp_c651_basetarball_constant(2, &v), LP_OK);
    ck("c651 abi decisions", v, 4);
    ck("c651 abi total cap rc", lp_c651_basetarball_constant(4, &v), LP_OK);
    ck("c651 abi total cap", v, 544);
    ck("c651 abi bad", lp_c651_basetarball_constant(99, &v), LP_INVALID_ARGUMENT);
    ck("c651 abi null", lp_c651_basetarball_constant(0, nullptr), LP_INVALID_ARGUMENT);
    const char* str = nullptr;
    ck("c651 abi string rc", lp_c651_basetarball_string(3, &str), LP_OK);
    cks("c651 abi string val", str, "SHA256SUMS.txt");
    ck("c651 abi string bad", lp_c651_basetarball_string(9, &str), LP_INVALID_ARGUMENT);
    int32_t dd = 0;
    for (int k = 0; k < 4; k++) {
      ck("c651 abi decision rc", lp_c651_basetarball_decision(k, &dd), LP_OK);
      ck("c651 abi decision", dd, 1); }
    ck("c651 abi decision bad", lp_c651_basetarball_decision(9, &dd), LP_INVALID_ARGUMENT);
    ck("c651 abi plan all", lp_c651_basetarball_plan(1,1,1,1,1,1,1,1,1,1,&dd), LP_OK);
    ck("c651 abi plan all val", dd, 1);
    ck("c651 abi plan missing", lp_c651_basetarball_plan(1,1,1,1,1,1,1,1,1,0,&dd), LP_OK);
    ck("c651 abi plan missing val", dd, 0); }


  { using namespace linkpoint::connectresult;
    ck("c652 ok652", connectResultRetentionOk652()?1:0, 1);
    ck("c652 cycle", kCycle, 652);
    ck("c652 decisions", kDecisions, 4);
    ck("c652 outcome none", (int)Outcome::None, 0);
    ck("c652 outcome pending", (int)Outcome::Pending, 1);
    ck("c652 outcome succeeded", (int)Outcome::Succeeded, 2);
    ck("c652 outcome failed", (int)Outcome::Failed, 3);
    ck("c652 terminal succ", isTerminal(Outcome::Succeeded)?1:0, 1);
    ck("c652 terminal fail", isTerminal(Outcome::Failed)?1:0, 1);
    ck("c652 terminal pend", isTerminal(Outcome::Pending)?1:0, 0);
    ck("c652 terminal none", isTerminal(Outcome::None)?1:0, 0);
    Retained r;
    ck("c652 initial none", (int)r.outcome, 0);
    ck("c652 initial attempt", r.attempt, 0);
    r = begin(r, 1);
    ck("c652 begin pending", (int)r.outcome, 1);
    ck("c652 begin attempt", r.attempt, 1);
    ck("c652 begin code empty", r.errorCode.empty()?1:0, 1);
    ck("c652 begin no session", r.hasSession?1:0, 0);
    ck("c652 begin same refused", begin(r,1)==r?1:0, 1);
    ck("c652 begin lower refused", begin(r,0)==r?1:0, 1);
    ck("c652 begin negative refused", begin(r,-5)==r?1:0, 1);
    Retained r2 = begin(r, 2);
    ck("c652 begin newer pending", (int)r2.outcome, 1);
    ck("c652 begin newer attempt", r2.attempt, 2);
    auto stale = complete(r2, 1, true, "");
    ck("c652 stale dropped", (int)stale.verdict, 1);
    ck("c652 stale untouched", stale.retained==r2?1:0, 1);
    auto future = complete(r2, 3, true, "");
    ck("c652 future dropped", (int)future.verdict, 1);
    auto ok = complete(r2, 2, true, "ignored_code");
    ck("c652 success applied", (int)ok.verdict, 0);
    ck("c652 success outcome", (int)ok.retained.outcome, 2);
    ck("c652 success code cleared", ok.retained.errorCode.empty()?1:0, 1);
    ck("c652 success has session", ok.retained.hasSession?1:0, 1);
    ck("c652 success attempt kept", ok.retained.attempt, 2);
    auto dup = complete(ok.retained, 2, false, "x");
    ck("c652 duplicate dropped", (int)dup.verdict, 1);
    ck("c652 duplicate untouched", dup.retained==ok.retained?1:0, 1);
    auto noneDone = complete(Retained{}, 1, true, "");
    ck("c652 nothing pending dropped", (int)noneDone.verdict, 1);
    Retained f = begin(Retained{}, 5);
    auto fail = complete(f, 5, false, "invalid_password");
    ck("c652 fail outcome", (int)fail.retained.outcome, 3);
    cks("c652 fail code kept", fail.retained.errorCode.c_str(), "invalid_password");
    ck("c652 fail no session", fail.retained.hasSession?1:0, 0);
    cks("c652 code empty sanitised", sanitiseCode("").c_str(), "login_failed");
    cks("c652 code pipe sanitised", sanitiseCode("a|b").c_str(), "login_failed");
    cks("c652 code space sanitised", sanitiseCode("bad code").c_str(), "login_failed");
    cks("c652 code upper sanitised", sanitiseCode("Bad").c_str(), "login_failed");
    cks("c652 code long sanitised", sanitiseCode(std::string(65,'a')).c_str(), "login_failed");
    cks("c652 code dot dash ok", sanitiseCode("grid.error-1_x").c_str(), "grid.error-1_x");
    cks("c652 code digits ok", sanitiseCode("401").c_str(), "401");
    ck("c652 delivery none", (int)deliveryFor(Retained{},0), 0);
    ck("c652 delivery pending wait", (int)deliveryFor(r2,0), 1);
    ck("c652 delivery pending seen", (int)deliveryFor(r2,2), 0);
    ck("c652 delivery success new window", (int)deliveryFor(ok.retained,0), 2);
    ck("c652 delivery success seen window", (int)deliveryFor(ok.retained,2), 0);
    ck("c652 delivery fail other window", (int)deliveryFor(fail.retained,4), 2);
    ck("c652 delivery fail seen", (int)deliveryFor(fail.retained,5), 0);
    Retained cleared = clear(ok.retained, 3);
    ck("c652 clear outcome none", (int)cleared.outcome, 0);
    ck("c652 clear generation", cleared.attempt, 3);
    ck("c652 clear code empty", cleared.errorCode.empty()?1:0, 1);
    ck("c652 clear no session", cleared.hasSession?1:0, 0);
    ck("c652 clear lower gen keeps", clear(ok.retained,1).attempt, 2);
    auto lateAfterClear = complete(cleared, 2, true, "");
    ck("c652 late after clear dropped", (int)lateAfterClear.verdict, 1);
    Retained afterClear = begin(cleared, 4);
    ck("c652 begin after clear", (int)afterClear.outcome, 1);
    auto plan0 = notifyPlan(r2, r2);
    ck("c652 plan equal none", plan0.any()?1:0, 0);
    auto plan1 = notifyPlan(r2, ok.retained);
    ck("c652 plan outcome", plan1.outcome?1:0, 1);
    ck("c652 plan attempt same", plan1.attempt?1:0, 0);
    ck("c652 plan session", plan1.hasSession?1:0, 1);
    auto plan2 = notifyPlan(ok.retained, cleared);
    ck("c652 plan clear outcome", plan2.outcome?1:0, 1);
    ck("c652 plan clear attempt", plan2.attempt?1:0, 1);
    cks("c652 name none", outcomeName(Outcome::None), "none");
    cks("c652 name pending", outcomeName(Outcome::Pending), "pending");
    cks("c652 name succeeded", outcomeName(Outcome::Succeeded), "succeeded");
    cks("c652 name failed", outcomeName(Outcome::Failed), "failed");
    cks("c652 key failed", sourceKey(Outcome::Failed), "connect.result.failed");
    cks("c652 key pending", sourceKey(Outcome::Pending), "connect.result.pending");
    auto countText11 = [](const std::string& text, const char* needle) {
      int n = 0; size_t pos = 0;
      while ((pos = text.find(needle, pos)) != std::string::npos) { n++; pos++; }
      return n; };
    ck("c652 cmake lists policy", countText11(slurp("CMakeLists.txt"), "ConnectResultRetentionPolicy.h"), 1);
    ck("c652 stub includes policy", countText11(slurp("tools/linkpoint_base_stub.cpp"), "#include \"linkpoint_linux/ConnectResultRetentionPolicy.h\""), 1);
    ck("c652 doc exists", countText11(slurp("docs/C652-CONNECT-RESULT-RETENTION-PARAMETERS.md"), "D-C652-4"), 1);
    ck("c652 controller property", countText11(slurp("include/linkpoint_linux/SessionController.h"), "lastConnectOutcome"), 5);
    ck("c652 controller retains", countText11(slurp("src/SessionController.cpp"), "connectresult::complete"), 2);
    int64_t v = 0;
    ck("c652 abi cycle rc", lp_c652_connectresult_constant(1, &v), LP_OK);
    ck("c652 abi cycle", v, 652);
    ck("c652 abi decisions rc", lp_c652_connectresult_constant(2, &v), LP_OK);
    ck("c652 abi decisions", v, 4);
    ck("c652 abi bad", lp_c652_connectresult_constant(99, &v), LP_INVALID_ARGUMENT);
    ck("c652 abi null", lp_c652_connectresult_constant(0, nullptr), LP_INVALID_ARGUMENT);
    const char* str = nullptr;
    ck("c652 abi string rc", lp_c652_connectresult_string(2, &str), LP_OK);
    cks("c652 abi string val", str, "connect.result.failed");
    ck("c652 abi string bad", lp_c652_connectresult_string(9, &str), LP_INVALID_ARGUMENT);
    int32_t dd = 0;
    for (int k = 0; k < 4; k++) {
      ck("c652 abi decision rc", lp_c652_connectresult_decision(k, &dd), LP_OK);
      ck("c652 abi decision", dd, 1); }
    ck("c652 abi decision bad", lp_c652_connectresult_decision(9, &dd), LP_INVALID_ARGUMENT);
    ck("c652 abi plan all", lp_c652_connectresult_plan(1,1,1,1,1,1,1,1,1,1,&dd), LP_OK);
    ck("c652 abi plan all val", dd, 1);
    ck("c652 abi plan missing", lp_c652_connectresult_plan(1,1,1,1,1,1,1,1,1,0,&dd), LP_OK);
    ck("c652 abi plan missing val", dd, 0); }

  { using namespace linkpoint::connectfailurenotice;
    namespace cr = linkpoint::connectresult;
    namespace sr = linkpoint::sessionrecovery;
    ck("c653 ok653", connectFailureNoticeOk653()?1:0, 1);
    ck("c653 cycle", kCycle, 653);
    ck("c653 decisions", kDecisions, 4);
    ck("c653 kind none", (int)Kind::None, 0);
    ck("c653 kind connect", (int)Kind::ConnectFailed, 1);
    ck("c653 kind recovery", (int)Kind::RecoveryFailed, 2);
    ck("c653 kind exhausted", (int)Kind::RecoveryExhausted, 3);
    ck("c653 verdict render", (int)Verdict::Render, 0);
    ck("c653 verdict hidden", (int)Verdict::Hidden, 1);
    ck("c653 verdict dropped", (int)Verdict::DroppedSuperseded, 2);
    Notice blank;
    ck("c653 blank hidden", blank.visible()?1:0, 0);
    ck("c653 blank no retry", blank.retryVisible?1:0, 0);
    ck("c653 blank not modal", blank.modal?1:0, 0);
    ck("c653 blank no focus steal", blank.focusSteal?1:0, 0);
    ck("c653 recovery kind failed", isRecoveryKind(Kind::RecoveryFailed)?1:0, 1);
    ck("c653 recovery kind exhausted", isRecoveryKind(Kind::RecoveryExhausted)?1:0, 1);
    ck("c653 recovery kind connect", isRecoveryKind(Kind::ConnectFailed)?1:0, 0);
    ck("c653 recovery kind none", isRecoveryKind(Kind::None)?1:0, 0);
    auto failed = cr::complete(cr::begin(cr::Retained{},2),2,false,"invalid_password").retained;
    auto n1 = evaluate(failed, sr::Snapshot{}, 2);
    ck("c653 connect renders", (int)n1.verdict, 0);
    ck("c653 connect kind", (int)n1.notice.kind, 1);
    ck("c653 connect attempt", n1.notice.attempt, 2);
    cks("c653 connect code kept", n1.notice.code.c_str(), "invalid_password");
    ck("c653 connect no retry", n1.notice.retryVisible?1:0, 0);
    ck("c653 connect not exhausted", n1.notice.exhausted?1:0, 0);
    ck("c653 connect visible", n1.notice.visible()?1:0, 1);
    auto badCode = cr::complete(cr::begin(cr::Retained{},2),2,false,"bad code|secret").retained;
    cks("c653 code sanitised", evaluate(badCode,sr::Snapshot{},2).notice.code.c_str(), "login_failed");
    auto emptyCode = cr::complete(cr::begin(cr::Retained{},2),2,false,"").retained;
    cks("c653 empty code sanitised", evaluate(emptyCode,sr::Snapshot{},2).notice.code.c_str(), "login_failed");
    ck("c653 superseded presented dropped", (int)evaluate(failed,sr::Snapshot{},1).verdict, 2);
    ck("c653 future presented dropped", (int)evaluate(failed,sr::Snapshot{},3).verdict, 2);
    ck("c653 seen watermark dropped", (int)evaluate(failed,sr::Snapshot{},2,2).verdict, 2);
    ck("c653 seen older renders", (int)evaluate(failed,sr::Snapshot{},2,1).verdict, 0);
    ck("c653 dropped renders nothing", evaluate(failed,sr::Snapshot{},1).notice.visible()?1:0, 0);
    auto pending = cr::begin(cr::Retained{},2);
    ck("c653 pending hidden", (int)evaluate(pending,sr::Snapshot{},2).verdict, 1);
    ck("c653 none hidden", (int)evaluate(cr::Retained{},sr::Snapshot{},0).verdict, 1);
    auto ok = cr::complete(cr::begin(cr::Retained{},3),3,true,"").retained;
    ck("c653 succeeded hidden", (int)evaluate(ok,sr::Snapshot{},3).verdict, 1);
    sr::Snapshot recon{sr::Phase::Reconnecting,1,3,true,true};
    ck("c653 reconnecting hidden", (int)evaluate(ok,recon,3).verdict, 1);
    sr::Snapshot exhausted{sr::Phase::Failed,3,3,true,true};
    auto n2 = evaluate(ok, exhausted, 3);
    ck("c653 exhausted renders", (int)n2.verdict, 0);
    ck("c653 exhausted kind", (int)n2.notice.kind, 3);
    ck("c653 exhausted flag", n2.notice.exhausted?1:0, 1);
    ck("c653 exhausted retry iff canRetry", n2.notice.retryVisible?1:0, 1);
    cks("c653 recovery code fixed", n2.notice.code.c_str(), "recovery_failed");
    sr::Snapshot exhaustedNoRetry{sr::Phase::Failed,3,3,true,false};
    ck("c653 exhausted no canRetry no retry", evaluate(ok,exhaustedNoRetry,3).notice.retryVisible?1:0, 0);
    ck("c653 exhausted no canRetry still renders", (int)evaluate(ok,exhaustedNoRetry,3).verdict, 0);
    sr::Snapshot failedEarly{sr::Phase::Failed,1,3,true,true};
    ck("c653 failed early kind", (int)evaluate(ok,failedEarly,3).notice.kind, 2);
    ck("c653 failed early not exhausted", evaluate(ok,failedEarly,3).notice.exhausted?1:0, 0);
    ck("c653 failed early retry", evaluate(ok,failedEarly,3).notice.retryVisible?1:0, 1);
    sr::Snapshot failedNoBudget{sr::Phase::Failed,0,0,true,false};
    ck("c653 failed no budget kind", (int)evaluate(ok,failedNoBudget,3).notice.kind, 2);
    ck("c653 recovery seen dropped", (int)evaluate(ok,exhausted,3,0,true).verdict, 2);
    ck("c653 recovery superseded dropped", (int)evaluate(ok,exhausted,2).verdict, 2);
    ck("c653 recovery outranks connect", (int)evaluate(failed,exhausted,2).notice.kind, 3);
    ck("c653 exhausted helper true", recoveryExhausted(exhausted)?1:0, 1);
    ck("c653 exhausted helper early", recoveryExhausted(failedEarly)?1:0, 0);
    ck("c653 exhausted helper recon", recoveryExhausted(recon)?1:0, 0);
    cks("c653 name connect", kindName(Kind::ConnectFailed), "connect_failed");
    cks("c653 name exhausted", kindName(Kind::RecoveryExhausted), "recovery_exhausted");
    ck("c653 key connect", sourceKey(Kind::ConnectFailed)=="connect.failure.failed"?1:0, 1);
    ck("c653 key recovery", sourceKey(Kind::RecoveryFailed)=="session.recovery.failed"?1:0, 1);
    ck("c653 key exhausted", sourceKey(Kind::RecoveryExhausted)=="session.recovery.exhausted"?1:0, 1);
    ck("c653 key none empty", sourceKey(Kind::None).empty()?1:0, 1);
    ck("c653 text connect", sourceText("connect.failure.failed")=="Connection failed"?1:0, 1);
    ck("c653 text exhausted", sourceText("session.recovery.exhausted")=="Reconnection attempts exhausted"?1:0, 1);
    ck("c653 text unknown empty", sourceText("nope").empty()?1:0, 1);
    auto plan0 = notifyPlan(n1.notice, n1.notice);
    ck("c653 plan equal none", plan0.any()?1:0, 0);
    auto plan1 = notifyPlan(Notice{}, n1.notice);
    ck("c653 plan kind", plan1.kind?1:0, 1);
    ck("c653 plan attempt", plan1.attempt?1:0, 1);
    ck("c653 plan code", plan1.code?1:0, 1);
    ck("c653 plan retry same", plan1.retryVisible?1:0, 0);
    auto plan2 = notifyPlan(n1.notice, n2.notice);
    ck("c653 plan retry changes", plan2.retryVisible?1:0, 1);
    auto countText12 = [](const std::string& text, const char* needle) {
      int n = 0; size_t pos = 0;
      while ((pos = text.find(needle, pos)) != std::string::npos) { n++; pos++; }
      return n; };
    ck("c653 cmake lists policy", countText12(slurp("CMakeLists.txt"), "ConnectFailureNoticePolicy.h"), 1);
    ck("c653 stub includes policy", countText12(slurp("tools/linkpoint_base_stub.cpp"), "#include \"linkpoint_linux/ConnectFailureNoticePolicy.h\""), 1);
    ck("c653 doc exists", countText12(slurp("docs/C653-CONNECT-FAILURE-NOTICE-PARAMETERS.md"), "D-C653-4"), 1);
    ck("c653 controller property", countText12(slurp("include/linkpoint_linux/SessionController.h"), "connectFailureNoticeKind"), 5);
    ck("c653 controller refreshes", countText12(slurp("src/SessionController.cpp"), "refreshConnectFailureNotice()"), 6);
    ck("c653 main projects", countText12(slurp("src/main.cpp"), "connectFailureKey"), 5);
    int64_t v = 0;
    ck("c653 abi cycle rc", lp_c653_connectfailure_constant(1, &v), LP_OK);
    ck("c653 abi cycle", v, 653);
    ck("c653 abi decisions rc", lp_c653_connectfailure_constant(2, &v), LP_OK);
    ck("c653 abi decisions", v, 4);
    ck("c653 abi bad", lp_c653_connectfailure_constant(99, &v), LP_INVALID_ARGUMENT);
    ck("c653 abi null", lp_c653_connectfailure_constant(0, nullptr), LP_INVALID_ARGUMENT);
    const char* str = nullptr;
    ck("c653 abi string rc", lp_c653_connectfailure_string(2, &str), LP_OK);
    cks("c653 abi string val", str, "connect.failure.failed");
    ck("c653 abi string bad", lp_c653_connectfailure_string(9, &str), LP_INVALID_ARGUMENT);
    int32_t dd = 0;
    for (int k = 0; k < 4; k++) {
      ck("c653 abi decision rc", lp_c653_connectfailure_decision(k, &dd), LP_OK);
      ck("c653 abi decision", dd, 1); }
    ck("c653 abi decision bad", lp_c653_connectfailure_decision(9, &dd), LP_INVALID_ARGUMENT);
    ck("c653 abi plan all", lp_c653_connectfailure_plan(1,1,1,1,1,1,1,1,1,1,&dd), LP_OK);
    ck("c653 abi plan all val", dd, 1);
    ck("c653 abi plan missing", lp_c653_connectfailure_plan(1,1,1,1,1,1,1,1,1,0,&dd), LP_OK);
    ck("c653 abi plan missing val", dd, 0); }


  { using namespace linkpoint::reconnectretry;
    namespace cfn = linkpoint::connectfailurenotice;
    namespace sr = linkpoint::sessionrecovery;
    ck("c654 ok654", reconnectRetryTokenOk654()?1:0, 1);
    ck("c654 cycle", kCycle, 654);
    ck("c654 decisions", kDecisions, 4);
    ck("c654 verdict issued", (int)Verdict::Issued, 0);
    ck("c654 verdict duplicate", (int)Verdict::DuplicatePending, 1);
    ck("c654 verdict not retryable", (int)Verdict::RefusedNotRetryable, 2);
    ck("c654 verdict stale", (int)Verdict::RefusedStaleNotice, 3);
    State blank;
    ck("c654 blank not pending", blank.pending()?1:0, 0);
    ck("c654 blank token zero", blank.pendingToken, 0);
    ck("c654 blank sequence one", blank.nextSequence, 1);
    cfn::Notice exhausted;
    exhausted.kind = cfn::Kind::RecoveryExhausted;
    exhausted.attempt = 3;
    exhausted.code = "recovery_failed";
    exhausted.retryVisible = true;
    exhausted.exhausted = true;
    sr::Snapshot failed{sr::Phase::Failed,3,3,true,true};
    auto first = issue(blank, exhausted, failed, 3);
    ck("c654 first issued", (int)first.verdict, 0);
    ck("c654 first token", first.token, 1);
    ck("c654 first pending", first.state.pending()?1:0, 1);
    ck("c654 first pending token", first.state.pendingToken, 1);
    ck("c654 first sequence advanced", first.state.nextSequence, 2);
    ck("c654 episode attempt", first.state.episode.connectAttempt, 3);
    ck("c654 episode attempts", first.state.episode.attempts, 3);
    ck("c654 episode max", first.state.episode.maxRetries, 3);
    ck("c654 episode exhausted", first.state.episode.exhausted?1:0, 1);
    auto dup = issue(first.state, exhausted, failed, 3);
    ck("c654 duplicate verdict", (int)dup.verdict, 1);
    ck("c654 duplicate mints nothing", dup.token, 0);
    ck("c654 duplicate state unchanged", dup.state==first.state?1:0, 1);
    ck("c654 stale presented", (int)issue(blank, exhausted, failed, 2).verdict, 3);
    ck("c654 future presented", (int)issue(blank, exhausted, failed, 4).verdict, 3);
    ck("c654 stale mints nothing", issue(blank, exhausted, failed, 2).state==blank?1:0, 1);
    cfn::Notice connectFailed;
    connectFailed.kind = cfn::Kind::ConnectFailed;
    connectFailed.attempt = 3;
    ck("c654 connect failure refused", (int)issue(blank, connectFailed, failed, 3).verdict, 2);
    cfn::Notice hidden;
    hidden.attempt = 3;
    ck("c654 hidden refused", (int)issue(blank, hidden, failed, 3).verdict, 2);
    sr::Snapshot noRetry{sr::Phase::Failed,3,3,true,false};
    ck("c654 no canRetry refused", (int)issue(blank, exhausted, noRetry, 3).verdict, 2);
    sr::Snapshot recon{sr::Phase::Reconnecting,1,3,true,true};
    ck("c654 reconnecting refused", (int)issue(blank, exhausted, recon, 3).verdict, 2);
    cfn::Notice early;
    early.kind = cfn::Kind::RecoveryFailed;
    early.attempt = 3;
    early.code = "recovery_failed";
    early.retryVisible = true;
    sr::Snapshot failedEarly{sr::Phase::Failed,1,3,true,true};
    ck("c654 kind mismatch stale", (int)issue(blank, early, failed, 3).verdict, 3);
    ck("c654 exhausted mismatch stale", (int)issue(blank, exhausted, failedEarly, 3).verdict, 3);
    auto earlyFirst = issue(blank, early, failedEarly, 3);
    ck("c654 early issued", (int)earlyFirst.verdict, 0);
    ck("c654 early not exhausted", earlyFirst.state.episode.exhausted?1:0, 0);
    ck("c654 observe unchanged keeps", observe(first.state, exhausted, failed)==first.state?1:0, 1);
    ck("c654 observe reconnecting clears", observe(first.state, exhausted, recon).pending()?1:0, 0);
    ck("c654 observe noRetry clears", observe(first.state, exhausted, noRetry).pending()?1:0, 0);
    sr::Snapshot recovered{sr::Phase::Recovered,3,3,true,false};
    ck("c654 observe recovered clears", observe(first.state, exhausted, recovered).pending()?1:0, 0);
    ck("c654 observe keeps sequence", observe(first.state, exhausted, recon).nextSequence, 2);
    ck("c654 observe blank noop", observe(blank, exhausted, failed)==blank?1:0, 1);
    ck("c654 release exact clears", release(first.state, 1).pending()?1:0, 0);
    ck("c654 release stale ignored", release(first.state, 9)==first.state?1:0, 1);
    ck("c654 release zero ignored", release(first.state, 0)==first.state?1:0, 1);
    auto second = issue(release(first.state, 1), exhausted, failed, 3);
    ck("c654 reissue after release", (int)second.verdict, 0);
    ck("c654 token never reused", second.token, 2);
    ck("c654 cancel clears", cancel(second.state).pending()?1:0, 0);
    ck("c654 cancel keeps sequence", cancel(second.state).nextSequence, 3);
    ck("c654 cancel blank noop", cancel(blank)==blank?1:0, 1);
    auto third = issue(cancel(second.state), exhausted, failed, 3);
    ck("c654 token after cancel", third.token, 3);
    ck("c654 action enabled fresh", actionEnabled(blank, exhausted, failed)?1:0, 1);
    ck("c654 action disabled pending", actionEnabled(first.state, exhausted, failed)?1:0, 0);
    ck("c654 action disabled noRetry", actionEnabled(blank, exhausted, noRetry)?1:0, 0);
    ck("c654 action disabled connect", actionEnabled(blank, connectFailed, failed)?1:0, 0);
    cks("c654 name issued", verdictName(Verdict::Issued), "issued");
    cks("c654 name duplicate", verdictName(Verdict::DuplicatePending), "duplicate_pending");
    cks("c654 name not retryable", verdictName(Verdict::RefusedNotRetryable), "refused_not_retryable");
    cks("c654 name stale", verdictName(Verdict::RefusedStaleNotice), "refused_stale_notice");
    auto plan0 = notifyPlan(blank, blank);
    ck("c654 plan equal none", plan0.any()?1:0, 0);
    auto plan1 = notifyPlan(blank, first.state);
    ck("c654 plan pending", plan1.pending?1:0, 1);
    ck("c654 plan token", plan1.token?1:0, 1);
    auto plan2 = notifyPlan(first.state, second.state);
    ck("c654 plan pending same", plan2.pending?1:0, 0);
    ck("c654 plan token changes", plan2.token?1:0, 1);
    auto countText13 = [](const std::string& text, const char* needle) {
      int n = 0; size_t pos = 0;
      while ((pos = text.find(needle, pos)) != std::string::npos) { n++; pos++; }
      return n; };
    ck("c654 cmake lists policy", countText13(slurp("CMakeLists.txt"), "ReconnectRetryTokenPolicy.h"), 1);
    ck("c654 stub includes policy", countText13(slurp("tools/linkpoint_base_stub.cpp"), "#include \"linkpoint_linux/ReconnectRetryTokenPolicy.h\""), 1);
    ck("c654 doc exists", countText13(slurp("docs/C654-RECONNECT-RETRY-TOKEN-PARAMETERS.md"), "D-C654-4"), 1);
    ck("c654 controller property", countText13(slurp("include/linkpoint_linux/SessionController.h"), "reconnectRetryPending"), 5);
    ck("c654 controller latch writes", countText13(slurp("src/SessionController.cpp"), "setReconnectRetry"), 6);
    ck("c654 main gates pending", countText13(slurp("src/main.cpp"), "reconnectRetryPending"), 2);
    int64_t v = 0;
    ck("c654 abi cycle rc", lp_c654_reconnectretry_constant(1, &v), LP_OK);
    ck("c654 abi cycle", v, 654);
    ck("c654 abi decisions rc", lp_c654_reconnectretry_constant(2, &v), LP_OK);
    ck("c654 abi decisions", v, 4);
    ck("c654 abi bad", lp_c654_reconnectretry_constant(99, &v), LP_INVALID_ARGUMENT);
    ck("c654 abi null", lp_c654_reconnectretry_constant(0, nullptr), LP_INVALID_ARGUMENT);
    const char* str = nullptr;
    ck("c654 abi string rc", lp_c654_reconnectretry_string(2, &str), LP_OK);
    cks("c654 abi string val", str, "duplicate_pending");
    ck("c654 abi string bad", lp_c654_reconnectretry_string(9, &str), LP_INVALID_ARGUMENT);
    int32_t dd = 0;
    for (int k = 0; k < 4; k++) {
      ck("c654 abi decision rc", lp_c654_reconnectretry_decision(k, &dd), LP_OK);
      ck("c654 abi decision", dd, 1); }
    ck("c654 abi decision bad", lp_c654_reconnectretry_decision(9, &dd), LP_INVALID_ARGUMENT);
    ck("c654 abi plan all", lp_c654_reconnectretry_plan(1,1,1,1,1,1,1,1,1,1,&dd), LP_OK);
    ck("c654 abi plan all val", dd, 1);
    ck("c654 abi plan missing", lp_c654_reconnectretry_plan(1,1,1,1,1,1,1,1,1,0,&dd), LP_OK);
    ck("c654 abi plan missing val", dd, 0); }


  { using namespace linkpoint::reconnectretryresolution;
    namespace cfn = linkpoint::connectfailurenotice;
    namespace sr = linkpoint::sessionrecovery;
    ck("c655 ok655", reconnectRetryResolutionOk655()?1:0, 1);
    ck("c655 cycle", kCycle, 655);
    ck("c655 decisions", kDecisions, 4);
    ck("c655 outcome none", (int)Outcome::None, 0);
    ck("c655 outcome accepted", (int)Outcome::Accepted, 1);
    ck("c655 outcome retryable", (int)Outcome::RefusedRetryable, 2);
    ck("c655 outcome terminal", (int)Outcome::RefusedTerminal, 3);
    ck("c655 valid 1", validOutcome(1)?1:0, 1);
    ck("c655 valid 3", validOutcome(3)?1:0, 1);
    ck("c655 valid 0 refused", validOutcome(0)?1:0, 0);
    ck("c655 valid 4 refused", validOutcome(4)?1:0, 0);
    ck("c655 valid negative refused", validOutcome(-1)?1:0, 0);
    State blank;
    ck("c655 blank not pending", blank.pending()?1:0, 0);
    ck("c655 blank not blocked", blank.blocked?1:0, 0);
    ck("c655 blank outcome none", (int)blank.lastOutcome, 0);
    ck("c655 blank outcome token", blank.lastToken, 0);
    cfn::Notice exhausted;
    exhausted.kind = cfn::Kind::RecoveryExhausted;
    exhausted.attempt = 3;
    exhausted.code = "recovery_failed";
    exhausted.retryVisible = true;
    exhausted.exhausted = true;
    sr::Snapshot failed{sr::Phase::Failed,3,3,true,true};
    auto first = issue(blank, exhausted, failed, 3);
    ck("c655 first issued", (int)first.verdict, 0);
    ck("c655 first token", first.token, 1);
    ck("c655 first pending", first.state.pending()?1:0, 1);
    ck("c655 first outcome cleared", (int)first.state.lastOutcome, 0);
    ck("c655 first outcome token", first.state.lastToken, 1);
    ck("c655 duplicate same episode", (int)issue(first.state, exhausted, failed, 3).verdict, 1);
    cfn::Notice other = exhausted; other.attempt = 4;
    ck("c655 duplicate other episode no overwrite", (int)issue(first.state, other, failed, 4).verdict, 1);
    ck("c655 duplicate state unchanged", issue(first.state, other, failed, 4).state==first.state?1:0, 1);
    ck("c655 stale presented", (int)issue(blank, exhausted, failed, 2).verdict, 3);
    sr::Snapshot noRetry{sr::Phase::Failed,3,3,true,false};
    ck("c655 not retryable", (int)issue(blank, exhausted, noRetry, 3).verdict, 2);
    auto acc = resolve(first.state, 1, Outcome::Accepted);
    ck("c655 accepted resolved", (int)acc.verdict, 0);
    ck("c655 accepted keeps pending", acc.state.pending()?1:0, 1);
    ck("c655 accepted retained", (int)acc.state.lastOutcome, 1);
    ck("c655 accepted retained token", acc.state.lastToken, 1);
    ck("c655 accepted re-resolve", (int)resolve(acc.state, 1, Outcome::Accepted).verdict, 4);
    ck("c655 accepted then refusal refused", (int)resolve(acc.state, 1, Outcome::RefusedRetryable).verdict, 4);
    ck("c655 accepted refusal unchanged", resolve(acc.state, 1, Outcome::RefusedTerminal).state==acc.state?1:0, 1);
    sr::Snapshot recon{sr::Phase::Reconnecting,1,3,true,true};
    ck("c655 observe accepted clears", observe(acc.state, exhausted, recon).pending()?1:0, 0);
    ck("c655 observe keeps retained", (int)observe(acc.state, exhausted, recon).lastOutcome, 1);
    auto retryable = resolve(first.state, 1, Outcome::RefusedRetryable);
    ck("c655 retryable resolved", (int)retryable.verdict, 0);
    ck("c655 retryable clears", retryable.state.pending()?1:0, 0);
    ck("c655 retryable not blocked", retryable.state.blocked?1:0, 0);
    ck("c655 retryable retained", (int)retryable.state.lastOutcome, 2);
    auto second = issue(retryable.state, exhausted, failed, 3);
    ck("c655 reissue after retryable", (int)second.verdict, 0);
    ck("c655 reissue token fresh", second.token, 2);
    ck("c655 reissue outcome cleared", (int)second.state.lastOutcome, 0);
    auto term = resolve(second.state, 2, Outcome::RefusedTerminal);
    ck("c655 terminal resolved", (int)term.verdict, 0);
    ck("c655 terminal clears", term.state.pending()?1:0, 0);
    ck("c655 terminal blocked", term.state.blocked?1:0, 1);
    ck("c655 terminal retained", (int)term.state.lastOutcome, 3);
    ck("c655 terminal retained token", term.state.lastToken, 2);
    ck("c655 blocked reissue refused", (int)issue(term.state, exhausted, failed, 3).verdict, 4);
    ck("c655 blocked mints nothing", issue(term.state, exhausted, failed, 3).token, 0);
    ck("c655 blocked state unchanged", issue(term.state, exhausted, failed, 3).state==term.state?1:0, 1);
    ck("c655 blocked other episode issues", (int)issue(term.state, other, failed, 4).verdict, 0);
    ck("c655 observe same keeps block", observe(term.state, exhausted, failed).blocked?1:0, 1);
    ck("c655 observe recon lifts block", observe(term.state, exhausted, recon).blocked?1:0, 0);
    ck("c655 observe noRetry lifts block", observe(term.state, exhausted, noRetry).blocked?1:0, 0);
    ck("c655 observe other lifts block", observe(term.state, other, failed).blocked?1:0, 0);
    auto third = issue(observe(term.state, exhausted, recon), exhausted, failed, 3);
    ck("c655 issue after lift", (int)third.verdict, 0);
    ck("c655 token after lift fresh", third.token, 3);
    ck("c655 stale token", (int)resolve(first.state, 9, Outcome::Accepted).verdict, 1);
    ck("c655 zero token stale", (int)resolve(first.state, 0, Outcome::Accepted).verdict, 1);
    ck("c655 stale unchanged", resolve(first.state, 9, Outcome::RefusedTerminal).state==first.state?1:0, 1);
    ck("c655 no pending", (int)resolve(blank, 1, Outcome::Accepted).verdict, 2);
    ck("c655 invalid none outcome", (int)resolve(first.state, 1, Outcome::None).verdict, 3);
    ck("c655 invalid cast outcome", (int)resolve(first.state, 1, static_cast<Outcome>(9)).verdict, 3);
    ck("c655 invalid unchanged", resolve(first.state, 1, Outcome::None).state==first.state?1:0, 1);
    State ceiling; ceiling.latch.nextSequence = 9223372036854775807LL;
    ck("c655 sequence ceiling refused", (int)issue(ceiling, exhausted, failed, 3).verdict, 5);
    ck("c655 ceiling unchanged", issue(ceiling, exhausted, failed, 3).state==ceiling?1:0, 1);
    State negative; negative.latch.nextSequence = -5;
    ck("c655 sequence negative refused", (int)issue(negative, exhausted, failed, 3).verdict, 5);
    auto cancelled = cancel(term.state);
    ck("c655 cancel clears block", cancelled.blocked?1:0, 0);
    ck("c655 cancel clears outcome", (int)cancelled.lastOutcome, 0);
    ck("c655 cancel clears outcome token", cancelled.lastToken, 0);
    ck("c655 cancel keeps sequence", cancelled.latch.nextSequence, 3);
    ck("c655 cancel pending clears", cancel(first.state).pending()?1:0, 0);
    ck("c655 action enabled fresh", actionEnabled(blank, exhausted, failed)?1:0, 1);
    ck("c655 action disabled pending", actionEnabled(first.state, exhausted, failed)?1:0, 0);
    ck("c655 action disabled blocked", actionEnabled(term.state, exhausted, failed)?1:0, 0);
    ck("c655 action disabled noRetry", actionEnabled(blank, exhausted, noRetry)?1:0, 0);
    cks("c655 name accepted", outcomeName(Outcome::Accepted), "accepted");
    cks("c655 name retryable", outcomeName(Outcome::RefusedRetryable), "refused_retryable");
    cks("c655 name terminal", outcomeName(Outcome::RefusedTerminal), "refused_terminal");
    cks("c655 name none", outcomeName(Outcome::None), "none");
    ck("c655 key accepted", sourceKey(Outcome::Accepted)=="session.recovery.retry_accepted"?1:0, 1);
    ck("c655 key retryable", sourceKey(Outcome::RefusedRetryable)=="session.recovery.retry_refused"?1:0, 1);
    ck("c655 key terminal", sourceKey(Outcome::RefusedTerminal)=="session.recovery.retry_blocked"?1:0, 1);
    ck("c655 key none empty", sourceKey(Outcome::None).empty()?1:0, 1);
    auto plan0 = notifyPlan(blank, blank);
    ck("c655 plan equal none", plan0.any()?1:0, 0);
    auto plan1 = notifyPlan(blank, first.state);
    ck("c655 plan pending", plan1.pending?1:0, 1);
    ck("c655 plan token", plan1.token?1:0, 1);
    ck("c655 plan outcome token", plan1.outcomeToken?1:0, 1);
    ck("c655 plan outcome same", plan1.outcome?1:0, 0);
    auto plan2 = notifyPlan(first.state, term.state);
    ck("c655 plan blocked", plan2.blocked?1:0, 1);
    ck("c655 plan outcome", plan2.outcome?1:0, 1);
    auto countText14 = [](const std::string& text, const char* needle) {
      int n = 0; size_t pos = 0;
      while ((pos = text.find(needle, pos)) != std::string::npos) { n++; pos++; }
      return n; };
    ck("c655 cmake lists policy", countText14(slurp("CMakeLists.txt"), "ReconnectRetryResolutionPolicy.h"), 1);
    ck("c655 stub includes policy", countText14(slurp("tools/linkpoint_base_stub.cpp"), "#include \"linkpoint_linux/ReconnectRetryResolutionPolicy.h\""), 1);
    ck("c655 doc exists", countText14(slurp("docs/C655-RECONNECT-RETRY-RESOLUTION-PARAMETERS.md"), "D-C655-4"), 1);
    ck("c655 controller blocked property", countText14(slurp("include/linkpoint_linux/SessionController.h"), "reconnectRetryBlocked"), 5);
    ck("c655 controller resolve slot", countText14(slurp("src/SessionController.cpp"), "resolveReconnectRetry"), 2);
    ck("c655 main gates blocked", countText14(slurp("src/main.cpp"), "reconnectRetryBlocked"), 2);
    int64_t v = 0;
    ck("c655 abi cycle rc", lp_c655_reconnectresolution_constant(1, &v), LP_OK);
    ck("c655 abi cycle", v, 655);
    ck("c655 abi decisions rc", lp_c655_reconnectresolution_constant(2, &v), LP_OK);
    ck("c655 abi decisions", v, 4);
    ck("c655 abi bad", lp_c655_reconnectresolution_constant(99, &v), LP_INVALID_ARGUMENT);
    ck("c655 abi null", lp_c655_reconnectresolution_constant(0, nullptr), LP_INVALID_ARGUMENT);
    const char* str = nullptr;
    ck("c655 abi string rc", lp_c655_reconnectresolution_string(2, &str), LP_OK);
    cks("c655 abi string val", str, "refused_terminal");
    ck("c655 abi string bad", lp_c655_reconnectresolution_string(9, &str), LP_INVALID_ARGUMENT);
    int32_t dd = 0;
    for (int k = 0; k < 4; k++) {
      ck("c655 abi decision rc", lp_c655_reconnectresolution_decision(k, &dd), LP_OK);
      ck("c655 abi decision", dd, 1); }
    ck("c655 abi decision bad", lp_c655_reconnectresolution_decision(9, &dd), LP_INVALID_ARGUMENT);
    ck("c655 abi plan all", lp_c655_reconnectresolution_plan(1,1,1,1,1,1,1,1,1,1,&dd), LP_OK);
    ck("c655 abi plan all val", dd, 1);
    ck("c655 abi plan missing", lp_c655_reconnectresolution_plan(1,1,1,1,1,1,1,1,1,0,&dd), LP_OK);
    ck("c655 abi plan missing val", dd, 0); }

  { using namespace linkpoint::reconnectretrybudget;
    namespace cfn = linkpoint::connectfailurenotice;
    namespace sr = linkpoint::sessionrecovery;
    ck("c656 ok656", reconnectRetryBudgetOk656()?1:0, 1);
    ck("c656 cycle", kCycle, 656);
    ck("c656 decisions", kDecisions, 4);
    ck("c656 budget max", kMaxRetryableRefusals, 3);
    ck("c656 verdict issued", (int)IssueVerdict::Issued, 0);
    ck("c656 verdict duplicate", (int)IssueVerdict::DuplicatePending, 1);
    ck("c656 verdict not retryable", (int)IssueVerdict::RefusedNotRetryable, 2);
    ck("c656 verdict stale", (int)IssueVerdict::RefusedStaleNotice, 3);
    ck("c656 verdict blocked", (int)IssueVerdict::RefusedBlockedTerminal, 4);
    ck("c656 verdict ceiling", (int)IssueVerdict::RefusedSequenceExhausted, 5);
    ck("c656 verdict budget", (int)IssueVerdict::RefusedBudgetExhausted, 6);
    State blank;
    ck("c656 blank remaining", blank.budgetRemaining(), 3);
    ck("c656 blank not exhausted", blank.budgetExhausted()?1:0, 0);
    ck("c656 blank not pending", blank.pending()?1:0, 0);
    ck("c656 blank refusals", blank.retryableRefusals, 0);
    cfn::Notice exhausted;
    exhausted.kind = cfn::Kind::RecoveryExhausted;
    exhausted.attempt = 3;
    exhausted.code = "recovery_failed";
    exhausted.retryVisible = true;
    exhausted.exhausted = true;
    sr::Snapshot failed{sr::Phase::Failed,3,3,true,true};
    auto first = issue(blank, exhausted, failed, 3);
    ck("c656 first issued", (int)first.verdict, 0);
    ck("c656 first token", first.token, 1);
    ck("c656 issue spends nothing", first.state.budgetRemaining(), 3);
    ck("c656 duplicate verdict", (int)issue(first.state, exhausted, failed, 3).verdict, 1);
    ck("c656 duplicate spends nothing", issue(first.state, exhausted, failed, 3).state.budgetRemaining(), 3);
    ck("c656 stale presented", (int)issue(blank, exhausted, failed, 2).verdict, 3);
    sr::Snapshot noRetry{sr::Phase::Failed,3,3,true,false};
    ck("c656 not retryable", (int)issue(blank, exhausted, noRetry, 3).verdict, 2);
    auto r1 = resolve(first.state, 1, Outcome::RefusedRetryable);
    ck("c656 refusal1 resolved", (int)r1.verdict, 0);
    ck("c656 refusal1 remaining", r1.state.budgetRemaining(), 2);
    ck("c656 refusal1 clears pending", r1.state.pending()?1:0, 0);
    ck("c656 refusal1 retained", (int)r1.state.inner.lastOutcome, 2);
    auto second = issue(r1.state, exhausted, failed, 3);
    ck("c656 second issued", (int)second.verdict, 0);
    ck("c656 second token fresh", second.token, 2);
    auto r2 = resolve(second.state, 2, Outcome::RefusedRetryable);
    ck("c656 refusal2 remaining", r2.state.budgetRemaining(), 1);
    auto third = issue(r2.state, exhausted, failed, 3);
    ck("c656 third issued", (int)third.verdict, 0);
    ck("c656 third token fresh", third.token, 3);
    auto r3 = resolve(third.state, 3, Outcome::RefusedRetryable);
    ck("c656 refusal3 remaining", r3.state.budgetRemaining(), 0);
    ck("c656 refusal3 exhausted", r3.state.budgetExhausted()?1:0, 1);
    auto denied = issue(r3.state, exhausted, failed, 3);
    ck("c656 budget denied verdict", (int)denied.verdict, 6);
    ck("c656 budget denied mints nothing", denied.token, 0);
    ck("c656 budget denied unchanged", denied.state==r3.state?1:0, 1);
    ck("c656 budget denied sequence kept", denied.state.inner.latch.nextSequence, 4);
    ck("c656 action disabled exhausted", actionEnabled(r3.state, exhausted, failed)?1:0, 0);
    ck("c656 action enabled fresh", actionEnabled(blank, exhausted, failed)?1:0, 1);
    cfn::Notice other = exhausted; other.attempt = 4;
    auto otherIssue = issue(r3.state, other, failed, 4);
    ck("c656 other episode issues", (int)otherIssue.verdict, 0);
    ck("c656 other episode budget reset", otherIssue.state.budgetRemaining(), 3);
    auto otherRefusal = resolve(otherIssue.state, otherIssue.token, Outcome::RefusedRetryable);
    ck("c656 other refusal counts from one", otherRefusal.state.budgetRemaining(), 2);
    sr::Snapshot recon{sr::Phase::Reconnecting,1,3,true,false};
    ck("c656 observe recon resets", observe(r3.state, exhausted, recon).budgetRemaining(), 3);
    ck("c656 observe noRetry resets", observe(r3.state, exhausted, noRetry).budgetRemaining(), 3);
    ck("c656 observe other resets", observe(r3.state, other, failed).budgetRemaining(), 3);
    ck("c656 observe same keeps spend", observe(r3.state, exhausted, failed).budgetRemaining(), 0);
    auto cancelled = cancel(r3.state);
    ck("c656 cancel resets budget", cancelled.budgetRemaining(), 3);
    ck("c656 cancel keeps sequence", cancelled.inner.latch.nextSequence, 4);
    ck("c656 cancel clears outcome", (int)cancelled.inner.lastOutcome, 0);
    auto acc = resolve(first.state, 1, Outcome::Accepted);
    ck("c656 accepted spends nothing", acc.state.budgetRemaining(), 3);
    ck("c656 accepted keeps pending", acc.state.pending()?1:0, 1);
    ck("c656 already resolved spends nothing", resolve(acc.state, 1, Outcome::RefusedRetryable).state.budgetRemaining(), 3);
    auto term = resolve(first.state, 1, Outcome::RefusedTerminal);
    ck("c656 terminal spends nothing", term.state.budgetRemaining(), 3);
    ck("c656 terminal blocked", term.state.blocked()?1:0, 1);
    ck("c656 terminal verdict precedence", (int)issue(term.state, exhausted, failed, 3).verdict, 4);
    ck("c656 stale token spends nothing", resolve(first.state, 9, Outcome::RefusedRetryable).state.budgetRemaining(), 3);
    ck("c656 stale verdict", (int)resolve(first.state, 9, Outcome::RefusedRetryable).verdict, 1);
    ck("c656 no pending spends nothing", resolve(blank, 1, Outcome::RefusedRetryable).state.budgetRemaining(), 3);
    ck("c656 invalid outcome spends nothing", resolve(first.state, 1, Outcome::None).state.budgetRemaining(), 3);
    State over; over.retryableRefusals = 99;
    ck("c656 over-spend remaining floored", over.budgetRemaining(), 0);
    ck("c656 over-spend exhausted", over.budgetExhausted()?1:0, 1);
    ck("c656 catalogue size", (long long)(sizeof(kCatalogue)/sizeof(kCatalogue[0])), 4);
    ck("c656 key budget", budgetExhaustedKey()=="session.recovery.retry_budget_exhausted"?1:0, 1);
    ck("c656 text accepted", sourceText("session.recovery.retry_accepted")=="Reconnect retry accepted."?1:0, 1);
    ck("c656 text refused", !sourceText("session.recovery.retry_refused").empty()?1:0, 1);
    ck("c656 text blocked", !sourceText("session.recovery.retry_blocked").empty()?1:0, 1);
    ck("c656 text budget", !sourceText(budgetExhaustedKey()).empty()?1:0, 1);
    ck("c656 text unknown empty", sourceText("session.recovery.nope").empty()?1:0, 1);
    ck("c656 text empty key empty", sourceText("").empty()?1:0, 1);
    ck("c656 outcome text accepted", outcomeSourceText(Outcome::Accepted)==sourceText("session.recovery.retry_accepted")?1:0, 1);
    ck("c656 outcome text none empty", outcomeSourceText(Outcome::None).empty()?1:0, 1);
    auto plan0 = notifyPlan(blank, blank);
    ck("c656 plan equal none", plan0.any()?1:0, 0);
    auto plan1 = notifyPlan(r2.state, r3.state);
    ck("c656 plan remaining", plan1.budgetRemaining?1:0, 1);
    ck("c656 plan exhausted", plan1.budgetExhausted?1:0, 1);
    auto plan2 = notifyPlan(blank, first.state);
    ck("c656 plan issue pending", plan2.inner.pending?1:0, 1);
    ck("c656 plan issue budget same", plan2.budgetRemaining?1:0, 0);
    auto countText15 = [](const std::string& text, const char* needle) {
      int n = 0; size_t pos = 0;
      while ((pos = text.find(needle, pos)) != std::string::npos) { n++; pos++; }
      return n; };
    ck("c656 cmake lists policy", countText15(slurp("CMakeLists.txt"), "ReconnectRetryBudgetPolicy.h"), 1);
    ck("c656 stub includes policy", countText15(slurp("tools/linkpoint_base_stub.cpp"), "#include \"linkpoint_linux/ReconnectRetryBudgetPolicy.h\""), 1);
    ck("c656 doc exists", countText15(slurp("docs/C656-RECONNECT-RETRY-BUDGET-PARAMETERS.md"), "D-C656-4"), 1);
    ck("c656 controller remaining property", countText15(slurp("include/linkpoint_linux/SessionController.h"), "reconnectRetryBudgetRemaining"), 5);
    ck("c656 controller exhausted property", countText15(slurp("include/linkpoint_linux/SessionController.h"), "reconnectRetryBudgetExhausted"), 5);
    ck("c656 controller budget gate", countText15(slurp("src/SessionController.cpp"), "reconnectretrybudget::issue("), 1);
    ck("c656 main gates exhausted", countText15(slurp("src/main.cpp"), "reconnectRetryBudgetExhausted"), 2);
    int64_t v = 0;
    ck("c656 abi cycle rc", lp_c656_reconnectbudget_constant(1, &v), LP_OK);
    ck("c656 abi cycle", v, 656);
    ck("c656 abi decisions rc", lp_c656_reconnectbudget_constant(2, &v), LP_OK);
    ck("c656 abi decisions", v, 4);
    ck("c656 abi budget rc", lp_c656_reconnectbudget_constant(3, &v), LP_OK);
    ck("c656 abi budget", v, 3);
    ck("c656 abi bad", lp_c656_reconnectbudget_constant(99, &v), LP_INVALID_ARGUMENT);
    ck("c656 abi null", lp_c656_reconnectbudget_constant(0, nullptr), LP_INVALID_ARGUMENT);
    const char* str = nullptr;
    ck("c656 abi string rc", lp_c656_reconnectbudget_string(2, &str), LP_OK);
    cks("c656 abi string val", str, "refused_budget_exhausted");
    ck("c656 abi string bad", lp_c656_reconnectbudget_string(9, &str), LP_INVALID_ARGUMENT);
    int32_t dd = 0;
    for (int k = 0; k < 4; k++) {
      ck("c656 abi decision rc", lp_c656_reconnectbudget_decision(k, &dd), LP_OK);
      ck("c656 abi decision", dd, 1); }
    ck("c656 abi decision bad", lp_c656_reconnectbudget_decision(9, &dd), LP_INVALID_ARGUMENT);
    ck("c656 abi plan all", lp_c656_reconnectbudget_plan(1,1,1,1,1,1,1,1,1,1,&dd), LP_OK);
    ck("c656 abi plan all val", dd, 1);
    ck("c656 abi plan missing", lp_c656_reconnectbudget_plan(1,1,1,1,1,1,1,1,1,0,&dd), LP_OK);
    ck("c656 abi plan missing val", dd, 0); }

  { using namespace linkpoint::localedecimalparse;
    ck("c657 ok657", localeDecimalParseOk657()?1:0, 1);
    ck("c657 cycle", kCycle, 657);
    ck("c657 decisions", kDecisions, 4);
    ck("c657 max bytes", (long long)kMaxInputBytes, 128);
    ck("c657 verdict ok", (int)Verdict::Ok, 0);
    ck("c657 verdict blank", (int)Verdict::Blank, 1);
    ck("c657 verdict malformed", (int)Verdict::Malformed, 2);
    ck("c657 verdict multiple", (int)Verdict::MultipleSeparators, 3);
    ck("c657 verdict nonfinite", (int)Verdict::NonFinite, 4);
    ck("c657 verdict utf8", (int)Verdict::InvalidUtf8, 5);
    ck("c657 verdict toolong", (int)Verdict::TooLong, 6);
    ck("c657 parse dot ok", parseDecimal("1.5").ok()?1:0, 1);
    ck("c657 parse dot val", (long long)(parseDecimal("1.5").value*1000), 1500);
    ck("c657 parse comma ok", parseDecimal("1,5").ok()?1:0, 1);
    ck("c657 parse comma val", (long long)(parseDecimal("1,5").value*1000), 1500);
    ck("c657 parse int ok", parseDecimal("42").ok()?1:0, 1);
    ck("c657 parse int val", (long long)(parseDecimal("42").value*1000), 42000);
    ck("c657 parse neg ok", parseDecimal("-2.25").ok()?1:0, 1);
    ck("c657 parse neg val", (long long)(parseDecimal("-2.25").value*1000), -2250);
    ck("c657 parse plus ok", parseDecimal("+3").ok()?1:0, 1);
    ck("c657 parse plus val", (long long)(parseDecimal("+3").value*1000), 3000);
    ck("c657 parse lead dot ok", parseDecimal(".5").ok()?1:0, 1);
    ck("c657 parse lead dot val", (long long)(parseDecimal(".5").value*1000), 500);
    ck("c657 parse trail dot ok", parseDecimal("5.").ok()?1:0, 1);
    ck("c657 parse trail dot val", (long long)(parseDecimal("5.").value*1000), 5000);
    ck("c657 parse exp ok", parseDecimal("1e3").ok()?1:0, 1);
    ck("c657 parse exp val", (long long)(parseDecimal("1e3").value*1000), 1000000);
    ck("c657 parse exp neg ok", parseDecimal("1.5e-1").ok()?1:0, 1);
    ck("c657 parse exp neg val", (long long)(parseDecimal("1.5e-1").value*1000), 150);
    ck("c657 parse trim ok", parseDecimal("  2,5  ").ok()?1:0, 1);
    ck("c657 parse trim val", (long long)(parseDecimal("  2,5  ").value*1000), 2500);
    ck("c657 parse grouping comma ok", parseDecimal("1,000").ok()?1:0, 1);
    ck("c657 parse grouping comma val", (long long)(parseDecimal("1,000").value*1000), 1000);
    ck("c657 parse zero ok", parseDecimal("0").ok()?1:0, 1);
    ck("c657 parse zero val", (long long)(parseDecimal("0").value*1000), 0);
    ck("c657 parse neg zero ok ok", parseDecimal("-0").ok()?1:0, 1);
    ck("c657 parse neg zero ok val", (long long)(parseDecimal("-0").value*1000), 0);
    ck("c657 parse arabic digits ok", parseDecimal("\xD9\xA1\xD9\xAB\xD9\xA5").ok()?1:0, 1);
    ck("c657 parse arabic digits val", (long long)(parseDecimal("\xD9\xA1\xD9\xAB\xD9\xA5").value*1000), 1500);
    ck("c657 parse arabic sep ascii ok", parseDecimal("1\xD9\xAB""5").ok()?1:0, 1);
    ck("c657 parse arabic sep ascii val", (long long)(parseDecimal("1\xD9\xAB""5").value*1000), 1500);
    ck("c657 parse unicode minus ok", parseDecimal("\xE2\x88\x92""2.25").ok()?1:0, 1);
    ck("c657 parse unicode minus val", (long long)(parseDecimal("\xE2\x88\x92""2.25").value*1000), -2250);
    ck("c657 parse lrm ok", parseDecimal("\xE2\x80\x8E""3,5").ok()?1:0, 1);
    ck("c657 parse lrm val", (long long)(parseDecimal("\xE2\x80\x8E""3,5").value*1000), 3500);
    ck("c657 parse rlm ok", parseDecimal("3,5\xE2\x80\x8F").ok()?1:0, 1);
    ck("c657 parse rlm val", (long long)(parseDecimal("3,5\xE2\x80\x8F").value*1000), 3500);
    ck("c657 parse devanagari ok", parseDecimal("\xE0\xA5\xA7.\xE0\xA5\xAB").ok()?1:0, 1);
    ck("c657 parse devanagari val", (long long)(parseDecimal("\xE0\xA5\xA7.\xE0\xA5\xAB").value*1000), 1500);
    ck("c657 parse nbsp trim ok", parseDecimal("\xC2\xA0""2,5\xC2\xA0").ok()?1:0, 1);
    ck("c657 parse nbsp trim val", (long long)(parseDecimal("\xC2\xA0""2,5\xC2\xA0").value*1000), 2500);
    ck("c657 parse locale sep ok", parseDecimal("1;5", 0x3B).ok()?1:0, 1);
    ck("c657 parse locale sep val", (long long)(parseDecimal("1;5", 0x3B).value*1000), 1500);
    ck("c657 parse locale minus ok", parseDecimal("~2", 0, 0x7E).ok()?1:0, 1);
    ck("c657 parse locale minus val", (long long)(parseDecimal("~2", 0, 0x7E).value*1000), -2000);
    ck("c657 reject empty", (int)parseDecimal("").verdict, (int)Verdict::Blank);
    ck("c657 reject spaces", (int)parseDecimal("   ").verdict, (int)Verdict::Blank);
    ck("c657 reject alpha", (int)parseDecimal("abc").verdict, (int)Verdict::Malformed);
    ck("c657 reject two dots", (int)parseDecimal("1.2.3").verdict, (int)Verdict::MultipleSeparators);
    ck("c657 reject dot comma", (int)parseDecimal("1.,5").verdict, (int)Verdict::MultipleSeparators);
    ck("c657 reject two commas", (int)parseDecimal("1,2,3").verdict, (int)Verdict::MultipleSeparators);
    ck("c657 reject lone minus", (int)parseDecimal("-").verdict, (int)Verdict::Malformed);
    ck("c657 reject lone dot", (int)parseDecimal(".").verdict, (int)Verdict::Malformed);
    ck("c657 reject interior space", (int)parseDecimal("1 5").verdict, (int)Verdict::Malformed);
    ck("c657 reject trailing junk", (int)parseDecimal("1.5x").verdict, (int)Verdict::Malformed);
    ck("c657 reject inf", (int)parseDecimal("inf").verdict, (int)Verdict::Malformed);
    ck("c657 reject nan", (int)parseDecimal("nan").verdict, (int)Verdict::Malformed);
    ck("c657 reject overflow", (int)parseDecimal("1e999").verdict, (int)Verdict::NonFinite);
    ck("c657 reject neg overflow", (int)parseDecimal("-1e999").verdict, (int)Verdict::NonFinite);
    ck("c657 reject bad utf8", (int)parseDecimal("\xFF""1").verdict, (int)Verdict::InvalidUtf8);
    ck("c657 reject overlong", (int)parseDecimal("\xC0\xAF").verdict, (int)Verdict::InvalidUtf8);
    ck("c657 reject surrogate", (int)parseDecimal("\xED\xA0\x80").verdict, (int)Verdict::InvalidUtf8);
    ck("c657 reject fullwidth dot", (int)parseDecimal("\xEF\xBC\x91\xEF\xBC\x8E\xEF\xBC\x95").verdict, (int)Verdict::Malformed);
    ck("c657 reject double sign", (int)parseDecimal("--1").verdict, (int)Verdict::Malformed);
    ck("c657 reject exp junk", (int)parseDecimal("1e").verdict, (int)Verdict::Malformed);
    ck("c657 reject hex", (int)parseDecimal("0x10").verdict, (int)Verdict::Malformed);
    ck("c657 too long", (int)parseDecimal(std::string(129,'1')).verdict, (int)Verdict::TooLong);
    ck("c657 max ok", parseDecimal(std::string(128,'1')).ok()?1:0, 1);
    ck("c657 normalized", parseDecimal("1,5").normalized=="1.5"?1:0, 1);
    ck("c657 normalized arabic", parseDecimal("\xD9\xA1\xD9\xAB\xD9\xA5").normalized=="1.5"?1:0, 1);
    ck("c657 float ok", parseDecimalFloat("1,5").ok()?1:0, 1);
    ck("c657 float val", (long long)(parseDecimalFloat("1,5").value*1000), 1500);
    ck("c657 float overflow", (int)parseDecimalFloat("1e300").verdict, (int)Verdict::NonFinite);
    ck("c657 double big ok", parseDecimal("1e300").ok()?1:0, 1);
    ck("c657 key", std::string(invalidKey())=="numeric.invalid"?1:0, 1);
    ck("c657 source text", sourceText(invalidKey()).empty()?0:1, 1);
    ck("c657 source unknown", sourceText("nope").empty()?1:0, 1);
    ck("c657 digit ascii", decimalDigit('7'), 7);
    ck("c657 digit arabic", decimalDigit(0x0665), 5);
    ck("c657 digit none", decimalDigit('x'), -1);
    ck("c657 mark lrm", isDirectionalMark(0x200E)?1:0, 1);
    ck("c657 mark digit", isDirectionalMark('1')?1:0, 0);
    auto countText16 = [](const std::string& text, const char* needle) { int n=0; std::size_t pos=0; while ((pos=text.find(needle,pos))!=std::string::npos) { n++; pos+=std::strlen(needle); } return n; };
    ck("c657 cmake lists policy", countText16(slurp("CMakeLists.txt"), "LocaleDecimalParsePolicy.h"), 1);
    ck("c657 stub includes policy", countText16(slurp("tools/linkpoint_base_stub.cpp"), "#include \"linkpoint_linux/LocaleDecimalParsePolicy.h\""), 1);
    ck("c657 doc exists", slurp("docs/C657-LOCALE-DECIMAL-PARSE-PARAMETERS.md").empty()?0:1, 1);
    int64_t v = 0;
    ck("c657 abi cycle rc", lp_c657_localedecimal_constant(1, &v), LP_OK);
    ck("c657 abi cycle", v, 657);
    ck("c657 abi decisions rc", lp_c657_localedecimal_constant(2, &v), LP_OK);
    ck("c657 abi decisions", v, 4);
    ck("c657 abi max rc", lp_c657_localedecimal_constant(3, &v), LP_OK);
    ck("c657 abi max", v, 128);
    ck("c657 abi bad", lp_c657_localedecimal_constant(99, &v), LP_INVALID_ARGUMENT);
    ck("c657 abi null", lp_c657_localedecimal_constant(0, nullptr), LP_INVALID_ARGUMENT);
    const char* str = nullptr;
    ck("c657 abi string rc", lp_c657_localedecimal_string(2, &str), LP_OK);
    cks("c657 abi string val", str, "multiple_separators");
    ck("c657 abi string bad", lp_c657_localedecimal_string(9, &str), LP_INVALID_ARGUMENT);
    int32_t dd = 0;
    for (int k = 0; k < 4; k++) {
      ck("c657 abi decision rc", lp_c657_localedecimal_decision(k, &dd), LP_OK);
      ck("c657 abi decision", dd, 1); }
    ck("c657 abi decision bad", lp_c657_localedecimal_decision(9, &dd), LP_INVALID_ARGUMENT);
    ck("c657 abi plan all", lp_c657_localedecimal_plan(1,1,1,1,1,1,1,1,1,1,&dd), LP_OK);
    ck("c657 abi plan all val", dd, 1);
    ck("c657 abi plan missing", lp_c657_localedecimal_plan(1,1,1,1,1,1,1,1,1,0,&dd), LP_OK);
    ck("c657 abi plan missing val", dd, 0); }

  { using namespace linkpoint::localedecimalformat;
    ck("c658 ok658", localeDecimalFormatOk658()?1:0, 1);
    ck("c658 cycle", kCycle, 658);
    ck("c658 decisions", kDecisions, 4);
    ck("c658 max frac", kMaxFractionDigits, 6);
    ck("c658 verdict ok", (int)Verdict::Ok, 0);
    ck("c658 verdict nonfinite", (int)Verdict::NonFinite, 1);
    ck("c658 verdict toolarge", (int)Verdict::TooLarge, 2);
    ck("c658 verdict frac", (int)Verdict::InvalidFractionDigits, 3);
    ck("c658 verdict sep", (int)Verdict::InvalidSeparator, 4);
    ck("c658 verdict minus", (int)Verdict::InvalidMinus, 5);
    ck("c658 verdict zero", (int)Verdict::InvalidDigitZero, 6);
    ck("c658 dot default ok", formatDecimal(1.5,2).ok()?1:0, 1);
    cks("c658 dot default text", formatDecimal(1.5,2).text.c_str(), "1.50");
    ck("c658 comma ok", formatDecimal(1.5,2,',').ok()?1:0, 1);
    cks("c658 comma text", formatDecimal(1.5,2,',').text.c_str(), "1,50");
    ck("c658 comma 1dp ok", formatDecimal(1.5,1,',').ok()?1:0, 1);
    cks("c658 comma 1dp text", formatDecimal(1.5,1,',').text.c_str(), "1,5");
    ck("c658 int 0dp ok", formatDecimal(42,0,',').ok()?1:0, 1);
    cks("c658 int 0dp text", formatDecimal(42,0,',').text.c_str(), "42");
    ck("c658 neg ok", formatDecimal(-2.25,2,',').ok()?1:0, 1);
    cks("c658 neg text", formatDecimal(-2.25,2,',').text.c_str(), "-2,25");
    ck("c658 unicode minus ok", formatDecimal(-2.25,2,',',0x2212).ok()?1:0, 1);
    ck("c658 unicode minus text", formatDecimal(-2.25,2,',',0x2212).text=="\xE2\x88\x92" "2,25"?1:0, 1);
    ck("c658 arabic ok", formatDecimal(1.5,1,0x066B,0,0x0660).ok()?1:0, 1);
    ck("c658 arabic text", formatDecimal(1.5,1,0x066B,0,0x0660).text=="\xD9\xA1\xD9\xAB\xD9\xA5"?1:0, 1);
    ck("c658 arabic neg ok", formatDecimal(-12.5,1,0x066B,0,0x0660).ok()?1:0, 1);
    cks("c658 arabic neg text", formatDecimal(-12.5,1,0x066B,0,0x0660).text.c_str(), "-\xD9\xA1\xD9\xA2\xD9\xAB\xD9\xA5");
    ck("c658 devanagari zero ok", formatDecimal(3.5,1,',',0,0x0966).ok()?1:0, 1);
    ck("c658 devanagari zero text", formatDecimal(3.5,1,',',0,0x0966).text=="\xE0\xA5\xA9,\xE0\xA5\xAB"?1:0, 1);
    ck("c658 no grouping ok", formatDecimal(1234567.5,1,',').ok()?1:0, 1);
    cks("c658 no grouping text", formatDecimal(1234567.5,1,',').text.c_str(), "1234567,5");
    ck("c658 no grouping dot ok", formatDecimal(1234567.5,1).ok()?1:0, 1);
    cks("c658 no grouping dot text", formatDecimal(1234567.5,1).text.c_str(), "1234567.5");
    ck("c658 zero ok", formatDecimal(0,2,',').ok()?1:0, 1);
    cks("c658 zero text", formatDecimal(0,2,',').text.c_str(), "0,00");
    ck("c658 neg zero ok", formatDecimal(-0.0,2,',').ok()?1:0, 1);
    cks("c658 neg zero text", formatDecimal(-0.0,2,',').text.c_str(), "0,00");
    ck("c658 rounds to zero ok", formatDecimal(-0.001,2,',').ok()?1:0, 1);
    cks("c658 rounds to zero text", formatDecimal(-0.001,2,',').text.c_str(), "0,00");
    ck("c658 rounds to zero pos ok", formatDecimal(0.001,2,',').ok()?1:0, 1);
    cks("c658 rounds to zero pos text", formatDecimal(0.001,2,',').text.c_str(), "0,00");
    ck("c658 half even down ok", formatDecimal(2.5,0).ok()?1:0, 1);
    cks("c658 half even down text", formatDecimal(2.5,0).text.c_str(), "2");
    ck("c658 half even up ok", formatDecimal(3.5,0).ok()?1:0, 1);
    cks("c658 half even up text", formatDecimal(3.5,0).text.c_str(), "4");
    ck("c658 half even neg ok", formatDecimal(-2.5,0).ok()?1:0, 1);
    cks("c658 half even neg text", formatDecimal(-2.5,0).text.c_str(), "-2");
    ck("c658 round up ok", formatDecimal(1.26,1,',').ok()?1:0, 1);
    cks("c658 round up text", formatDecimal(1.26,1,',').text.c_str(), "1,3");
    ck("c658 round down ok", formatDecimal(1.24,1,',').ok()?1:0, 1);
    cks("c658 round down text", formatDecimal(1.24,1,',').text.c_str(), "1,2");
    ck("c658 carry ok", formatDecimal(9.99,1,',').ok()?1:0, 1);
    cks("c658 carry text", formatDecimal(9.99,1,',').text.c_str(), "10,0");
    ck("c658 six dp ok", formatDecimal(0.123456,6,',').ok()?1:0, 1);
    cks("c658 six dp text", formatDecimal(0.123456,6,',').text.c_str(), "0,123456");
    ck("c658 pad zeros ok", formatDecimal(2,6,',').ok()?1:0, 1);
    cks("c658 pad zeros text", formatDecimal(2,6,',').text.c_str(), "2,000000");
    ck("c658 small ok", formatDecimal(0.000001,6,',').ok()?1:0, 1);
    cks("c658 small text", formatDecimal(0.000001,6,',').text.c_str(), "0,000001");
    ck("c658 max magnitude ok", formatDecimal(1e15,0).ok()?1:0, 1);
    cks("c658 max magnitude text", formatDecimal(1e15,0).text.c_str(), "1000000000000000");
    ck("c658 max neg ok", formatDecimal(-1e15,0).ok()?1:0, 1);
    cks("c658 max neg text", formatDecimal(-1e15,0).text.c_str(), "-1000000000000000");
    ck("c658 semicolon sep ok", formatDecimal(1.5,1,';').ok()?1:0, 1);
    cks("c658 semicolon sep text", formatDecimal(1.5,1,';').text.c_str(), "1;5");
    ck("c658 custom minus ok", formatDecimal(-2,0,',','~').ok()?1:0, 1);
    cks("c658 custom minus text", formatDecimal(-2,0,',','~').text.c_str(), "~2");
    ck("c658 fullwidth zero ok", formatDecimal(5,0,',',0,0xFF10).ok()?1:0, 1);
    ck("c658 fullwidth zero text", formatDecimal(5,0,',',0,0xFF10).text=="\xEF\xBC\x95"?1:0, 1);
    ck("c658 reject inf", (int)formatDecimal(std::numeric_limits<double>::infinity(),2).verdict, (int)Verdict::NonFinite);
    ck("c658 reject inf empty", formatDecimal(std::numeric_limits<double>::infinity(),2).text.empty()?1:0, 1);
    ck("c658 reject nan", (int)formatDecimal(std::numeric_limits<double>::quiet_NaN(),2).verdict, (int)Verdict::NonFinite);
    ck("c658 reject nan empty", formatDecimal(std::numeric_limits<double>::quiet_NaN(),2).text.empty()?1:0, 1);
    ck("c658 reject too large", (int)formatDecimal(1.1e15,2).verdict, (int)Verdict::TooLarge);
    ck("c658 reject too large empty", formatDecimal(1.1e15,2).text.empty()?1:0, 1);
    ck("c658 reject too large neg", (int)formatDecimal(-2e15,2).verdict, (int)Verdict::TooLarge);
    ck("c658 reject too large neg empty", formatDecimal(-2e15,2).text.empty()?1:0, 1);
    ck("c658 reject frac neg", (int)formatDecimal(1.5,-1).verdict, (int)Verdict::InvalidFractionDigits);
    ck("c658 reject frac neg empty", formatDecimal(1.5,-1).text.empty()?1:0, 1);
    ck("c658 reject frac seven", (int)formatDecimal(1.5,7).verdict, (int)Verdict::InvalidFractionDigits);
    ck("c658 reject frac seven empty", formatDecimal(1.5,7).text.empty()?1:0, 1);
    ck("c658 reject sep digit", (int)formatDecimal(1.5,2,'5').verdict, (int)Verdict::InvalidSeparator);
    ck("c658 reject sep digit empty", formatDecimal(1.5,2,'5').text.empty()?1:0, 1);
    ck("c658 reject sep minus sign", (int)formatDecimal(1.5,2,'-').verdict, (int)Verdict::InvalidSeparator);
    ck("c658 reject sep minus sign empty", formatDecimal(1.5,2,'-').text.empty()?1:0, 1);
    ck("c658 reject sep plus", (int)formatDecimal(1.5,2,'+').verdict, (int)Verdict::InvalidSeparator);
    ck("c658 reject sep plus empty", formatDecimal(1.5,2,'+').text.empty()?1:0, 1);
    ck("c658 reject sep e", (int)formatDecimal(1.5,2,'e').verdict, (int)Verdict::InvalidSeparator);
    ck("c658 reject sep e empty", formatDecimal(1.5,2,'e').text.empty()?1:0, 1);
    ck("c658 reject sep space", (int)formatDecimal(1.5,2,' ').verdict, (int)Verdict::InvalidSeparator);
    ck("c658 reject sep space empty", formatDecimal(1.5,2,' ').text.empty()?1:0, 1);
    ck("c658 reject sep surrogate", (int)formatDecimal(1.5,2,0xD800).verdict, (int)Verdict::InvalidSeparator);
    ck("c658 reject sep surrogate empty", formatDecimal(1.5,2,0xD800).text.empty()?1:0, 1);
    ck("c658 reject sep too big", (int)formatDecimal(1.5,2,0x110000).verdict, (int)Verdict::InvalidSeparator);
    ck("c658 reject sep too big empty", formatDecimal(1.5,2,0x110000).text.empty()?1:0, 1);
    ck("c658 reject sep arabic digit", (int)formatDecimal(1.5,2,0x0665).verdict, (int)Verdict::InvalidSeparator);
    ck("c658 reject sep arabic digit empty", formatDecimal(1.5,2,0x0665).text.empty()?1:0, 1);
    ck("c658 reject minus dot", (int)formatDecimal(-1.5,2,',','.').verdict, (int)Verdict::InvalidMinus);
    ck("c658 reject minus dot empty", formatDecimal(-1.5,2,',','.').text.empty()?1:0, 1);
    ck("c658 reject minus comma", (int)formatDecimal(-1.5,2,'.',',').verdict, (int)Verdict::InvalidMinus);
    ck("c658 reject minus comma empty", formatDecimal(-1.5,2,'.',',').text.empty()?1:0, 1);
    ck("c658 reject minus arabic sep", (int)formatDecimal(-1.5,2,',',0x066B).verdict, (int)Verdict::InvalidMinus);
    ck("c658 reject minus arabic sep empty", formatDecimal(-1.5,2,',',0x066B).text.empty()?1:0, 1);
    ck("c658 reject minus equals sep", (int)formatDecimal(-1.5,2,';',';').verdict, (int)Verdict::InvalidMinus);
    ck("c658 reject minus equals sep empty", formatDecimal(-1.5,2,';',';').text.empty()?1:0, 1);
    ck("c658 reject minus digit", (int)formatDecimal(-1.5,2,',','3').verdict, (int)Verdict::InvalidMinus);
    ck("c658 reject minus digit empty", formatDecimal(-1.5,2,',','3').text.empty()?1:0, 1);
    ck("c658 reject minus plus", (int)formatDecimal(-1.5,2,',','+').verdict, (int)Verdict::InvalidMinus);
    ck("c658 reject minus plus empty", formatDecimal(-1.5,2,',','+').text.empty()?1:0, 1);
    ck("c658 reject zero not zero", (int)formatDecimal(1.5,2,',',0,'1').verdict, (int)Verdict::InvalidDigitZero);
    ck("c658 reject zero not zero empty", formatDecimal(1.5,2,',',0,'1').text.empty()?1:0, 1);
    ck("c658 reject zero letter", (int)formatDecimal(1.5,2,',',0,'x').verdict, (int)Verdict::InvalidDigitZero);
    ck("c658 reject zero letter empty", formatDecimal(1.5,2,',',0,'x').text.empty()?1:0, 1);
    ck("c658 reject zero arabic five", (int)formatDecimal(1.5,2,',',0,0x0665).verdict, (int)Verdict::InvalidDigitZero);
    ck("c658 reject zero arabic five empty", formatDecimal(1.5,2,',',0,0x0665).text.empty()?1:0, 1);
    ck("c658 roundtrip comma", roundTrips(1.5,2,',')?1:0, 1);
    ck("c658 roundtrip neg comma", roundTrips(-2.25,2,',')?1:0, 1);
    ck("c658 roundtrip unicode minus", roundTrips(-2.25,2,',',0x2212)?1:0, 1);
    ck("c658 roundtrip arabic", roundTrips(1.5,1,0x066B,0,0x0660)?1:0, 1);
    ck("c658 roundtrip big", roundTrips(1234567.5,1,',')?1:0, 1);
    ck("c658 roundtrip zero dp", roundTrips(42,0,',')?1:0, 1);
    ck("c658 roundtrip semicolon", roundTrips(1.5,1,';')?1:0, 1);
    ck("c658 roundtrip custom minus", roundTrips(-2,0,',','~')?1:0, 1);
    ck("c658 roundtrip six dp", roundTrips(0.123456,6,',')?1:0, 1);
    ck("c658 roundtrip rounded", roundTrips(1.26,1,',')?1:0, 1);
    ck("c658 roundtrip max", roundTrips(1e15,0)?1:0, 1);
    ck("c658 roundtrip reject inf", roundTrips(std::numeric_limits<double>::infinity(),2)?1:0, 0);
    ck("c658 encode ascii", encodeUtf8(0x2C)==","?1:0, 1);
    ck("c658 encode arabic sep", encodeUtf8(0x066B)=="\xD9\xAB"?1:0, 1);
    ck("c658 encode minus", encodeUtf8(0x2212)=="\xE2\x88\x92"?1:0, 1);
    ck("c658 valid cp zero", validCodePoint(0)?1:0, 0);
    ck("c658 valid cp max", validCodePoint(0x10FFFF)?1:0, 1);
    ck("c658 key", std::string(invalidKey())=="numeric.invalid"?1:0, 1);
    ck("c658 source text", sourceText(invalidKey()).empty()?0:1, 1);
    ck("c658 source unknown", sourceText("nope").empty()?1:0, 1);
    auto countText17 = [](const std::string& text, const char* needle) { int n=0; std::size_t pos=0; while ((pos=text.find(needle,pos))!=std::string::npos) { n++; pos+=std::strlen(needle); } return n; };
    ck("c658 cmake lists policy", countText17(slurp("CMakeLists.txt"), "LocaleDecimalFormatPolicy.h"), 1);
    ck("c658 stub includes policy", countText17(slurp("tools/linkpoint_base_stub.cpp"), "#include \"linkpoint_linux/LocaleDecimalFormatPolicy.h\""), 1);
    ck("c658 doc exists", slurp("docs/C658-LOCALE-DECIMAL-FORMAT-PARAMETERS.md").empty()?0:1, 1);
    int64_t v = 0;
    ck("c658 abi cycle rc", lp_c658_localedecimalformat_constant(1, &v), LP_OK);
    ck("c658 abi cycle", v, 658);
    ck("c658 abi decisions rc", lp_c658_localedecimalformat_constant(2, &v), LP_OK);
    ck("c658 abi decisions", v, 4);
    ck("c658 abi max rc", lp_c658_localedecimalformat_constant(3, &v), LP_OK);
    ck("c658 abi max", v, 6);
    ck("c658 abi bad", lp_c658_localedecimalformat_constant(99, &v), LP_INVALID_ARGUMENT);
    ck("c658 abi null", lp_c658_localedecimalformat_constant(0, nullptr), LP_INVALID_ARGUMENT);
    const char* str = nullptr;
    ck("c658 abi string rc", lp_c658_localedecimalformat_string(2, &str), LP_OK);
    cks("c658 abi string val", str, "round_trip");
    ck("c658 abi string bad", lp_c658_localedecimalformat_string(9, &str), LP_INVALID_ARGUMENT);
    int32_t dd = 0;
      for (int k = 0; k < 4; k++) {
    ck("c658 abi decision rc", lp_c658_localedecimalformat_decision(k, &dd), LP_OK);
      ck("c658 abi decision", dd, 1); }
    ck("c658 abi decision bad", lp_c658_localedecimalformat_decision(9, &dd), LP_INVALID_ARGUMENT);
    ck("c658 abi plan all", lp_c658_localedecimalformat_plan(1,1,1,1,1,1,1,1,1,1,&dd), LP_OK);
    ck("c658 abi plan all val", dd, 1);
    ck("c658 abi plan missing", lp_c658_localedecimalformat_plan(1,1,1,1,1,1,1,1,1,0,&dd), LP_OK);
    ck("c658 abi plan missing val", dd, 0); }

  { using namespace linkpoint::dockedpanereopen;
    ck("c659 cycle", kCycle, 659);
    ck("c659 decisions", kDecisions, 4);
    ck("c659 min target", kMinTargetPx, 48);
    cks("c659 identifier", kIdentifier, "world_cockpit_reopen_button");
    ck("c659 ok659", dockedPaneReopenOk659() ? 1 : 0, 1);
    cks("c659 label chat", paneLabel(Pane::Chat), "Chat");
    cks("c659 label people", paneLabel(Pane::People), "People");
    cks("c659 label inventory", paneLabel(Pane::Inventory), "Inventory");
    cks("c659 label map", paneLabel(Pane::Map), "Map");
    cks("c659 label search", paneLabel(Pane::Search), "Search");
    cks("c659 label outfits", paneLabel(Pane::Outfits), "Outfits");
    cks("c659 label voice", paneLabel(Pane::Voice), "Voice");
    cks("c659 label objects", paneLabel(Pane::Objects), "Objects");
    cks("c659 label parcel", paneLabel(Pane::Parcel), "Parcel");
    cks("c659 label sound", paneLabel(Pane::Sound), "Sound");
    ck("c659 a11y chat", accessibilityLabel(Pane::Chat) == "Reopen Chat pane" ? 1 : 0, 1);
    ck("c659 a11y inventory", accessibilityLabel(Pane::Inventory) == "Reopen Inventory pane" ? 1 : 0, 1);
    ck("c659 a11y voice", accessibilityLabel(Pane::Voice) == "Reopen Voice pane" ? 1 : 0, 1);
    ck("c659 a11y sound", accessibilityLabel(Pane::Sound) == "Reopen Sound pane" ? 1 : 0, 1);
    cks("c659 format key", accessibilityFormatKey(), "cockpit.reopen.accessibility_format");
    ck("c659 source text", sourceText(accessibilityFormatKey()) == "Reopen %1 pane" ? 1 : 0, 1);
    ck("c659 source unknown", sourceText("nope").empty() ? 1 : 0, 1);
    ck("c659 source empty key", sourceText("").empty() ? 1 : 0, 1);
    Facts base{false, true, Pane::Chat, true};
    ck("c659 shown verdict", (int)verdict(base), (int)Verdict::Shown);
    ck("c659 shown bool", shown(base) ? 1 : 0, 1);
    Facts f = base; f.zen = true;
    ck("c659 zen", (int)verdict(f), (int)Verdict::HiddenZen);
    f = base; f.cockpitDocked = false;
    ck("c659 not docked", (int)verdict(f), (int)Verdict::HiddenNotDocked);
    f = base; f.collapsedPane.reset();
    ck("c659 no pane", (int)verdict(f), (int)Verdict::HiddenNoCollapsedPane);
    f = base; f.hasHandler = false;
    ck("c659 no handler", (int)verdict(f), (int)Verdict::HiddenNoHandler);
    f = Facts{true, false, std::nullopt, false};
    ck("c659 zen precedence", (int)verdict(f), (int)Verdict::HiddenZen);
    f = Facts{false, false, std::nullopt, false};
    ck("c659 docked precedence", (int)verdict(f), (int)Verdict::HiddenNotDocked);
    f = Facts{false, true, std::nullopt, false};
    ck("c659 pane precedence", (int)verdict(f), (int)Verdict::HiddenNoCollapsedPane);
    ck("c659 default facts hidden", shown(Facts{}) ? 1 : 0, 0);
    ck("c659 default verdict", (int)verdict(Facts{}), (int)Verdict::HiddenNotDocked);
    for (Pane p : {Pane::Chat, Pane::People, Pane::Inventory, Pane::Map,
                   Pane::Search, Pane::Outfits, Pane::Voice,
                   Pane::Objects, Pane::Parcel, Pane::Sound}) {
      Facts pf{false, true, p, true};
      ck("c659 pane shown", shown(pf) ? 1 : 0, 1);
      ck("c659 pane label nonempty", paneLabel(p)[0] != '\0' ? 1 : 0, 1);
      ck("c659 pane a11y prefix", accessibilityLabel(p).rfind("Reopen ", 0) == 0 ? 1 : 0, 1);
    }
    ck("c659 mutex enabled", mutuallyExclusive(false, 1024, true, base) ? 1 : 0, 1);
    ck("c659 mutex conflict", mutuallyExclusive(false, 1024, false, base) ? 1 : 0, 0);
    ck("c659 mutex narrow", mutuallyExclusive(false, 800, false, base) ? 1 : 0, 1);
    ck("c659 mutex zen", mutuallyExclusive(true, 1024, false, base) ? 1 : 0, 1);
    State s; s.facts = base;
    ck("c659 state current", (int)s.current(), (int)Verdict::Shown);
    auto once = s.activate();
    ck("c659 activate has", once.has_value() ? 1 : 0, 1);
    ck("c659 activate pane", once.has_value() && *once == Pane::Chat ? 1 : 0, 1);
    ck("c659 activate twice", s.activate().has_value() ? 1 : 0, 0);
    ck("c659 after activate verdict", (int)s.current(), (int)Verdict::HiddenNoCollapsedPane);
    State s2; s2.facts = Facts{false, true, std::nullopt, true};
    ck("c659 no default chat", s2.activate().has_value() ? 1 : 0, 0);
    s2.collapse(Pane::Map);
    ck("c659 collapse shown", (int)s2.current(), (int)Verdict::Shown);
    s2.setZen(true);
    ck("c659 zen hides", (int)s2.current(), (int)Verdict::HiddenZen);
    ck("c659 zen activate refused", s2.activate().has_value() ? 1 : 0, 0);
    s2.setZen(false);
    ck("c659 zen retains pane", (int)s2.current(), (int)Verdict::Shown);
    s2.setDocked(false);
    ck("c659 undock hides", (int)s2.current(), (int)Verdict::HiddenNotDocked);
    s2.setDocked(true);
    ck("c659 undock retains", (int)s2.current(), (int)Verdict::Shown);
    s2.setHandler(false);
    ck("c659 handler hides", (int)s2.current(), (int)Verdict::HiddenNoHandler);
    ck("c659 handler activate refused", s2.activate().has_value() ? 1 : 0, 0);
    s2.setHandler(true);
    auto mp = s2.activate();
    ck("c659 retained pane identity", mp.has_value() && *mp == Pane::Map ? 1 : 0, 1);
    State s3; s3.facts = base; s3.collapse(Pane::Voice);
    auto vp = s3.activate();
    ck("c659 recollapse replaces", vp.has_value() && *vp == Pane::Voice ? 1 : 0, 1);
    Presentation pr = present(base);
    ck("c659 present visible", pr.visible ? 1 : 0, 1);
    ck("c659 present label", pr.label == "Chat" ? 1 : 0, 1);
    ck("c659 present a11y", pr.accessibility == "Reopen Chat pane" ? 1 : 0, 1);
    ck("c659 present target", pr.minTargetPx, 48);
    cks("c659 present identifier", pr.identifier, "world_cockpit_reopen_button");
    Presentation hid = present(Facts{true, true, Pane::Chat, true});
    ck("c659 hidden invisible", hid.visible ? 1 : 0, 0);
    ck("c659 hidden label empty", hid.label.empty() ? 1 : 0, 1);
    ck("c659 hidden a11y empty", hid.accessibility.empty() ? 1 : 0, 1);
    ck("c659 hidden target zero", hid.minTargetPx, 0);
    ck("c659 hidden identifier empty", hid.identifier[0] == '\0' ? 1 : 0, 1);
    NotifyPlan np = notifyPlan(hid, pr);
    ck("c659 notify visibility", np.visibility ? 1 : 0, 1);
    ck("c659 notify label", np.label ? 1 : 0, 1);
    ck("c659 notify a11y", np.accessibility ? 1 : 0, 1);
    NotifyPlan same = notifyPlan(pr, pr);
    ck("c659 notify same visibility", same.visibility ? 1 : 0, 0);
    ck("c659 notify same label", same.label ? 1 : 0, 0);
    ck("c659 notify same a11y", same.accessibility ? 1 : 0, 0);
    Presentation pr2 = present(Facts{false, true, Pane::Map, true});
    NotifyPlan swap = notifyPlan(pr, pr2);
    ck("c659 notify swap visibility", swap.visibility ? 1 : 0, 0);
    ck("c659 notify swap label", swap.label ? 1 : 0, 1);
    ck("c659 notify swap a11y", swap.accessibility ? 1 : 0, 1);
    auto countText18 = [](const std::string& text, const char* needle) { int n=0; std::size_t pos=0; while ((pos=text.find(needle,pos))!=std::string::npos) { n++; pos+=std::strlen(needle); } return n; };
    ck("c659 cmake lists policy", countText18(slurp("CMakeLists.txt"), "DockedPaneReopenPolicy.h"), 1);
    ck("c659 stub includes policy", countText18(slurp("tools/linkpoint_base_stub.cpp"), "#include \"linkpoint_linux/DockedPaneReopenPolicy.h\""), 1);
    ck("c659 doc exists", slurp("docs/C659-DOCKED-PANE-REOPEN-PARAMETERS.md").empty() ? 0 : 1, 1);
    int64_t v = 0;
    ck("c659 abi cycle rc", lp_c659_dockedpanereopen_constant(1, &v), LP_OK);
    ck("c659 abi cycle", v, 659);
    ck("c659 abi decisions rc", lp_c659_dockedpanereopen_constant(2, &v), LP_OK);
    ck("c659 abi decisions", v, 4);
    ck("c659 abi target rc", lp_c659_dockedpanereopen_constant(3, &v), LP_OK);
    ck("c659 abi target", v, 48);
    ck("c659 abi bad", lp_c659_dockedpanereopen_constant(99, &v), LP_INVALID_ARGUMENT);
    ck("c659 abi null", lp_c659_dockedpanereopen_constant(0, nullptr), LP_INVALID_ARGUMENT);
    const char* str = nullptr;
    ck("c659 abi string rc", lp_c659_dockedpanereopen_string(2, &str), LP_OK);
    cks("c659 abi string val", str, "world_cockpit_reopen_button");
    ck("c659 abi string bad", lp_c659_dockedpanereopen_string(9, &str), LP_INVALID_ARGUMENT);
    int32_t dd = 0;
      for (int k = 0; k < 4; k++) {
    ck("c659 abi decision rc", lp_c659_dockedpanereopen_decision(k, &dd), LP_OK);
      ck("c659 abi decision", dd, 1); }
    ck("c659 abi decision bad", lp_c659_dockedpanereopen_decision(9, &dd), LP_INVALID_ARGUMENT);
    ck("c659 abi plan all", lp_c659_dockedpanereopen_plan(1,1,1,1,1,1,1,1,1,1,&dd), LP_OK);
    ck("c659 abi plan all val", dd, 1);
    ck("c659 abi plan missing", lp_c659_dockedpanereopen_plan(1,1,1,1,1,1,1,1,1,0,&dd), LP_OK);
    ck("c659 abi plan missing val", dd, 0); }


  { /* c660 docked-pane reopen consumer */
    using namespace linkpoint::dockedpanereopenconsumer;
    namespace dr = linkpoint::dockedpanereopen;
    ck("c660 ok660", dockedPaneReopenConsumerOk660() ? 1 : 0, 1);
    ck("c660 cycle", kCycle, 660);
    ck("c660 decisions", kDecisions, 4);
    ck("c660 dock count", kDockCount, 2);
    cks("c660 toolbar name", kToolbarObjectName, "world_cockpit_reopen_toolbar");
    const auto* fd = descriptorForObjectName("friends_dock");
    ck("c660 friends descriptor", fd ? 1 : 0, 1);
    ck("c660 friends pane", fd ? (int)fd->pane : -1, (int)dr::Pane::People);
    cks("c660 friends label", fd ? fd->labelKey : "", "Friends");
    cks("c660 friends domain", fd ? fd->domain : "", "social");
    const auto* wd = descriptorForObjectName("world_tools_dock");
    ck("c660 world descriptor", wd ? 1 : 0, 1);
    ck("c660 world pane", wd ? (int)wd->pane : -1, (int)dr::Pane::Objects);
    cks("c660 world label", wd ? wd->labelKey : "", "World tools");
    cks("c660 world domain", wd ? wd->domain : "", "world");
    ck("c660 unknown object", descriptorForObjectName("chat_dock") ? 1 : 0, 0);
    ck("c660 empty object", descriptorForObjectName("") ? 1 : 0, 0);
    ck("c660 chat no descriptor", descriptorForPane(dr::Pane::Chat) ? 1 : 0, 0);
    ck("c660 map no descriptor", descriptorForPane(dr::Pane::Map) ? 1 : 0, 0);
    ck("c660 classify collapse", (int)classifyVisibility(false, true, false, false), (int)VisibilityEffect::RetainCollapsed);
    ck("c660 classify tab hidden", (int)classifyVisibility(false, true, true, false), (int)VisibilityEffect::Ignore);
    ck("c660 classify window hidden", (int)classifyVisibility(false, false, false, false), (int)VisibilityEffect::Ignore);
    ck("c660 classify both hidden", (int)classifyVisibility(false, false, true, true), (int)VisibilityEffect::Ignore);
    ck("c660 classify reopen same", (int)classifyVisibility(true, true, false, true), (int)VisibilityEffect::ClearRetained);
    ck("c660 classify open other", (int)classifyVisibility(true, true, false, false), (int)VisibilityEffect::Ignore);
    auto shownFacts = deriveFacts(false, dr::Pane::People, false, true, true);
    ck("c660 facts shown", dr::shown(shownFacts) ? 1 : 0, 1);
    ck("c660 facts floating hides", (int)dr::verdict(deriveFacts(false, dr::Pane::People, true, true, true)), (int)dr::Verdict::HiddenNotDocked);
    ck("c660 facts none collapsed", (int)dr::verdict(deriveFacts(false, std::nullopt, false, true, true)), (int)dr::Verdict::HiddenNoCollapsedPane);
    ck("c660 facts none docked", (int)dr::verdict(deriveFacts(false, std::nullopt, false, false, true)), (int)dr::Verdict::HiddenNotDocked);
    ck("c660 facts zen", (int)dr::verdict(deriveFacts(true, dr::Pane::People, false, true, true)), (int)dr::Verdict::HiddenZen);
    ck("c660 facts no handler", (int)dr::verdict(deriveFacts(false, dr::Pane::People, false, true, false)), (int)dr::Verdict::HiddenNoHandler);
    auto pres = presentConsumer(shownFacts);
    ck("c660 present visible", pres.visible ? 1 : 0, 1);
    ck("c660 present label", pres.labelKey == "Friends" ? 1 : 0, 1);
    cks("c660 present domain", pres.domain, "social");
    ck("c660 present a11y key", pres.accessibilityKey == "Reopen %1 pane" ? 1 : 0, 1);
    ck("c660 present target", pres.minTargetPx, 48);
    cks("c660 present identifier", pres.identifier, "world_cockpit_reopen_button");
    auto presW = presentConsumer(deriveFacts(false, dr::Pane::Objects, false, true, true));
    ck("c660 present world label", presW.labelKey == "World tools" ? 1 : 0, 1);
    auto presHidden = presentConsumer(deriveFacts(true, dr::Pane::People, false, true, true));
    ck("c660 hidden invisible", presHidden.visible ? 1 : 0, 0);
    ck("c660 hidden label empty", presHidden.labelKey.empty() ? 1 : 0, 1);
    ck("c660 hidden a11y empty", presHidden.accessibilityKey.empty() ? 1 : 0, 1);
    auto presNoDesc = presentConsumer(dr::Facts{false, true, dr::Pane::Chat, true});
    ck("c660 no-descriptor hidden", presNoDesc.visible ? 1 : 0, 0);
    auto np = notifyPlanConsumer(presHidden, pres, false);
    ck("c660 notify visibility", np.visibility ? 1 : 0, 1);
    ck("c660 notify label", np.label ? 1 : 0, 1);
    ck("c660 notify a11y", np.accessibility ? 1 : 0, 1);
    auto npSame = notifyPlanConsumer(pres, pres, false);
    ck("c660 notify same visibility", npSame.visibility ? 1 : 0, 0);
    ck("c660 notify same label", npSame.label ? 1 : 0, 0);
    ck("c660 notify same a11y", npSame.accessibility ? 1 : 0, 0);
    auto npForce = notifyPlanConsumer(pres, pres, true);
    ck("c660 notify force label", npForce.label ? 1 : 0, 1);
    ck("c660 notify force a11y", npForce.accessibility ? 1 : 0, 1);
    ck("c660 notify force visibility", npForce.visibility ? 1 : 0, 0);
    dr::State st; st.facts = shownFacts;
    auto plan = planActivation(st, false);
    ck("c660 activate effect", (int)plan.effect, (int)ActivationEffect::ReopenAndFocus);
    ck("c660 activate pane", plan.pane && *plan.pane == dr::Pane::People ? 1 : 0, 1);
    ck("c660 activate show", plan.show ? 1 : 0, 1);
    ck("c660 activate raise", plan.raise ? 1 : 0, 1);
    ck("c660 activate focus", plan.focus ? 1 : 0, 1);
    ck("c660 activate consumed", st.facts.collapsedPane ? 1 : 0, 0);
    auto planAgain = planActivation(st, false);
    ck("c660 activate twice noop", (int)planAgain.effect, (int)ActivationEffect::NoOp);
    dr::State stale; stale.facts = shownFacts;
    auto stalePlan = planActivation(stale, true);
    ck("c660 stale effect", (int)stalePlan.effect, (int)ActivationEffect::ClearStale);
    ck("c660 stale no focus", stalePlan.focus ? 1 : 0, 0);
    ck("c660 stale cleared", stale.facts.collapsedPane ? 1 : 0, 0);
    dr::State zenSt; zenSt.facts = deriveFacts(true, dr::Pane::People, false, true, true);
    auto zenPlan = planActivation(zenSt, false);
    ck("c660 zen activate noop", (int)zenPlan.effect, (int)ActivationEffect::NoOp);
    ck("c660 zen retained", zenSt.facts.collapsedPane ? 1 : 0, 1);
    dr::State chatSt; chatSt.facts = dr::Facts{false, true, dr::Pane::Chat, true};
    ck("c660 nodesc activate noop", (int)planActivation(chatSt, false).effect, (int)ActivationEffect::NoOp);
    auto countText19 = [](const std::string& text, const char* needle) { int n=0; std::size_t pos=0; while ((pos=text.find(needle,pos))!=std::string::npos) { n++; pos+=std::strlen(needle); } return n; };
    std::string mainCpp = slurp("src/main.cpp");
    ck("c660 cmake lists consumer", countText19(slurp("CMakeLists.txt"), "DockedPaneReopenConsumerPolicy.h"), 1);
    ck("c660 stub includes consumer", countText19(slurp("tools/linkpoint_base_stub.cpp"), "#include \"linkpoint_linux/DockedPaneReopenConsumerPolicy.h\""), 1);
    ck("c660 main includes consumer", countText19(mainCpp, "#include \"linkpoint_linux/DockedPaneReopenConsumerPolicy.h\""), 1);
    ck("c660 main wires visibility", countText19(mainCpp, "visibilityChanged"), 2);
    ck("c660 main wires toplevel", countText19(mainCpp, "topLevelChanged"), 1);
    ck("c660 main classify call", countText19(mainCpp, "classifyVisibility("), 1);
    ck("c660 main present call", countText19(mainCpp, "presentConsumer("), 1);
    ck("c660 main activation call", countText19(mainCpp, "planActivation("), 1);
    ck("c660 main project def", countText19(mainCpp, "auto projectReopen"), 1);
    ck("c660 main relocalize", countText19(mainCpp, "projectReopen(true)"), 1);
    ck("c660 main toolbar name", countText19(mainCpp, "kToolbarObjectName"), 1);
    ck("c660 main a11y set", countText19(mainCpp, "setAccessibleName("), 2);
    ck("c660 main focus into dock", countText19(mainCpp, "dock->widget()->setFocus("), 1);
    ck("c660 doc exists", slurp("docs/C660-DOCKED-PANE-REOPEN-CONSUMER-PARAMETERS.md").empty() ? 0 : 1, 1);
    int64_t v = 0;
    ck("c660 abi cycle rc", lp_c660_reopenconsumer_constant(1, &v), LP_OK);
    ck("c660 abi cycle", v, 660);
    ck("c660 abi decisions rc", lp_c660_reopenconsumer_constant(2, &v), LP_OK);
    ck("c660 abi decisions", v, 4);
    ck("c660 abi target rc", lp_c660_reopenconsumer_constant(3, &v), LP_OK);
    ck("c660 abi target", v, 48);
    ck("c660 abi docks rc", lp_c660_reopenconsumer_constant(4, &v), LP_OK);
    ck("c660 abi docks", v, 2);
    ck("c660 abi bad", lp_c660_reopenconsumer_constant(99, &v), LP_INVALID_ARGUMENT);
    ck("c660 abi null", lp_c660_reopenconsumer_constant(0, nullptr), LP_INVALID_ARGUMENT);
    const char* str = nullptr;
    ck("c660 abi string rc", lp_c660_reopenconsumer_string(2, &str), LP_OK);
    cks("c660 abi string val", str, "world_cockpit_reopen_toolbar");
    ck("c660 abi string bad", lp_c660_reopenconsumer_string(9, &str), LP_INVALID_ARGUMENT);
    int32_t dd = 0;
    for (int k = 0; k < 4; k++) {
      ck("c660 abi decision rc", lp_c660_reopenconsumer_decision(k, &dd), LP_OK);
      ck("c660 abi decision", dd, 1); }
    ck("c660 abi decision bad", lp_c660_reopenconsumer_decision(9, &dd), LP_INVALID_ARGUMENT);
    ck("c660 abi plan all", lp_c660_reopenconsumer_plan(1,1,1,1,1,1,1,1,1,1,&dd), LP_OK);
    ck("c660 abi plan all val", dd, 1);
    ck("c660 abi plan missing", lp_c660_reopenconsumer_plan(1,1,1,1,1,1,1,1,1,0,&dd), LP_OK);
    ck("c660 abi plan missing val", dd, 0);
  }


  { /* c661 docked-pane reopen lifecycle */
    using namespace linkpoint::dockedpanereopenlifecycle;
    namespace dr = linkpoint::dockedpanereopen;
    ck("c661 ok661", dockedPaneReopenLifecycleOk661() ? 1 : 0, 1);
    ck("c661 cycle", kCycle, 661);
    ck("c661 decisions", kDecisions, 4);
    ck("c661 max stack", kMaxStack, 2);
    cks("c661 shortcut", kShortcut, "Ctrl+Shift+O");
    cks("c661 settings key", kSettingsKey, "cockpit/reopen_collapsed_stack");
    Stack s;
    ck("c661 empty", s.empty() ? 1 : 0, 1);
    ck("c661 empty top", s.top() ? 1 : 0, 0);
    ck("c661 collapse people", s.collapse(dr::Pane::People) ? 1 : 0, 1);
    ck("c661 top people", s.top() && *s.top() == dr::Pane::People ? 1 : 0, 1);
    ck("c661 collapse objects", s.collapse(dr::Pane::Objects) ? 1 : 0, 1);
    ck("c661 size both", s.size(), 2);
    ck("c661 top objects", s.top() && *s.top() == dr::Pane::Objects ? 1 : 0, 1);
    ck("c661 contains people", s.contains(dr::Pane::People) ? 1 : 0, 1);
    ck("c661 contains chat", s.contains(dr::Pane::Chat) ? 1 : 0, 0);
    ck("c661 recollapse people", s.collapse(dr::Pane::People) ? 1 : 0, 1);
    ck("c661 recollapse top", s.top() && *s.top() == dr::Pane::People ? 1 : 0, 1);
    ck("c661 recollapse size", s.size(), 2);
    ck("c661 collapse chat refused", s.collapse(dr::Pane::Chat) ? 1 : 0, 0);
    ck("c661 collapse map refused", s.collapse(dr::Pane::Map) ? 1 : 0, 0);
    ck("c661 refused size", s.size(), 2);
    auto popped = s.popTop();
    ck("c661 pop people", popped && *popped == dr::Pane::People ? 1 : 0, 1);
    ck("c661 reveals objects", s.top() && *s.top() == dr::Pane::Objects ? 1 : 0, 1);
    ck("c661 clear objects", s.clear(dr::Pane::Objects) ? 1 : 0, 1);
    ck("c661 clear again", s.clear(dr::Pane::Objects) ? 1 : 0, 0);
    ck("c661 pop empty", s.popTop() ? 1 : 0, 0);
    Stack both; both.collapse(dr::Pane::People); both.collapse(dr::Pane::Objects);
    ck("c661 clear nontop", both.clear(dr::Pane::People) ? 1 : 0, 1);
    ck("c661 nontop top stays", both.top() && *both.top() == dr::Pane::Objects ? 1 : 0, 1);
    ck("c661 nontop size", both.size(), 1);
    auto shownChrome = chromePlan(true);
    ck("c661 chrome shown toolbar", shownChrome.toolbarVisible ? 1 : 0, 1);
    ck("c661 chrome shown action", shownChrome.actionVisible ? 1 : 0, 1);
    ck("c661 chrome shown enabled", shownChrome.actionEnabled ? 1 : 0, 1);
    cks("c661 chrome shortcut", shownChrome.shortcut, "Ctrl+Shift+O");
    auto hiddenChrome = chromePlan(false);
    ck("c661 chrome hidden toolbar", hiddenChrome.toolbarVisible ? 1 : 0, 0);
    ck("c661 chrome hidden action", hiddenChrome.actionVisible ? 1 : 0, 0);
    ck("c661 chrome hidden enabled", hiddenChrome.actionEnabled ? 1 : 0, 0);
    auto cn = chromeNotify(hiddenChrome, shownChrome);
    ck("c661 chrome notify toolbar", cn.toolbar ? 1 : 0, 1);
    ck("c661 chrome notify enabled", cn.enabled ? 1 : 0, 1);
    auto cnSame = chromeNotify(shownChrome, shownChrome);
    ck("c661 chrome notify same toolbar", cnSame.toolbar ? 1 : 0, 0);
    ck("c661 chrome notify same enabled", cnSame.enabled ? 1 : 0, 0);
    cks("c661 token people", paneToken(dr::Pane::People), "people");
    cks("c661 token objects", paneToken(dr::Pane::Objects), "objects");
    cks("c661 token chat", paneToken(dr::Pane::Chat), "");
    ck("c661 from token people", paneFromToken("people") && *paneFromToken("people") == dr::Pane::People ? 1 : 0, 1);
    ck("c661 from token bad", paneFromToken("chat") ? 1 : 0, 0);
    ck("c661 from token empty", paneFromToken("") ? 1 : 0, 0);
    Stack enc; enc.collapse(dr::Pane::Objects); enc.collapse(dr::Pane::People);
    ck("c661 encode both", encodeStack(enc) == "v1:people,objects" ? 1 : 0, 1);
    ck("c661 encode empty", encodeStack(Stack{}) == "v1:" ? 1 : 0, 1);
    auto dec = decodeStack("v1:people,objects");
    ck("c661 decode ok", dec.ok ? 1 : 0, 1);
    ck("c661 decode size", dec.stack.size(), 2);
    ck("c661 decode top", dec.stack.top() && *dec.stack.top() == dr::Pane::People ? 1 : 0, 1);
    ck("c661 decode second", dec.stack.panes.size() == 2 && dec.stack.panes[1] == dr::Pane::Objects ? 1 : 0, 1);
    ck("c661 decode empty ok", decodeStack("v1:").ok ? 1 : 0, 1);
    ck("c661 decode empty size", decodeStack("v1:").stack.size(), 0);
    ck("c661 decode v2", decodeStack("v2:people").ok ? 1 : 0, 0);
    ck("c661 decode bare", decodeStack("people").ok ? 1 : 0, 0);
    ck("c661 decode chat", decodeStack("v1:chat").ok ? 1 : 0, 0);
    ck("c661 decode dup", decodeStack("v1:people,people").ok ? 1 : 0, 0);
    ck("c661 decode trailing", decodeStack("v1:people,").ok ? 1 : 0, 0);
    ck("c661 decode leading comma", decodeStack("v1:,people").ok ? 1 : 0, 0);
    ck("c661 decode space", decodeStack("v1: people").ok ? 1 : 0, 0);
    ck("c661 decode case", decodeStack("v1:People").ok ? 1 : 0, 0);
    ck("c661 decode empty string", decodeStack("").ok ? 1 : 0, 0);
    ck("c661 decode bad empty stack", decodeStack("v1:chat").stack.empty() ? 1 : 0, 1);
    Stack persisted; persisted.collapse(dr::Pane::People); persisted.collapse(dr::Pane::Objects);
    auto restoreAll = planRestore(persisted, true, true);
    ck("c661 restore all dropped", restoreAll.dropped, 0);
    ck("c661 restore all size", restoreAll.stack.size(), 2);
    ck("c661 restore all hide", (int)restoreAll.hideDocks.size(), 2);
    ck("c661 restore hide top first", restoreAll.hideDocks[0] == dr::Pane::Objects ? 1 : 0, 1);
    auto restorePeople = planRestore(persisted, true, false);
    ck("c661 restore dropped objects", restorePeople.dropped, 1);
    ck("c661 restore survivors", restorePeople.stack.size(), 1);
    ck("c661 restore survivor pane", restorePeople.stack.top() && *restorePeople.stack.top() == dr::Pane::People ? 1 : 0, 1);
    auto restoreNone = planRestore(persisted, false, false);
    ck("c661 restore none dropped", restoreNone.dropped, 2);
    ck("c661 restore none empty", restoreNone.stack.empty() ? 1 : 0, 1);
    ck("c661 restore empty hide", (int)restoreNone.hideDocks.size(), 0);
    ck("c661 focus stays next chip", focusStaysInReopenedDock(true, true) ? 1 : 0, 1);
    ck("c661 focus stays no next", focusStaysInReopenedDock(true, false) ? 1 : 0, 1);
    ck("c661 focus not reopened", focusStaysInReopenedDock(false, true) ? 1 : 0, 0);
    auto countText20 = [](const std::string& text, const char* needle) { int n=0; std::size_t pos=0; while ((pos=text.find(needle,pos))!=std::string::npos) { n++; pos+=std::strlen(needle); } return n; };
    std::string mainCpp = slurp("src/main.cpp");
    ck("c661 cmake lists lifecycle", countText20(slurp("CMakeLists.txt"), "DockedPaneReopenLifecyclePolicy.h"), 1);
    ck("c661 stub includes lifecycle", countText20(slurp("tools/linkpoint_base_stub.cpp"), "#include \"linkpoint_linux/DockedPaneReopenLifecyclePolicy.h\""), 1);
    ck("c661 main includes lifecycle", countText20(mainCpp, "#include \"linkpoint_linux/DockedPaneReopenLifecyclePolicy.h\""), 1);
    ck("c661 main stack", countText20(mainCpp, "drl::Stack reopenStack"), 1);
    ck("c661 main shortcut bind", countText20(mainCpp, "setShortcut("), 3); /* +c663 prepare, +c664 save */
    ck("c661 main chrome plan", countText20(mainCpp, "chromePlan("), 1);
    ck("c661 main encode persist", countText20(mainCpp, "encodeStack("), 1);
    ck("c661 main decode restore", countText20(mainCpp, "decodeStack("), 1);
    ck("c661 main restore plan", countText20(mainCpp, "planRestore("), 1);
    ck("c661 main restore guard", countText20(mainCpp, "restoringReopen"), 4);
    ck("c661 main toolbar hide", countText20(mainCpp, "reopenToolBar->setVisible("), 2);
    ck("c661 doc exists", slurp("docs/C661-DOCKED-PANE-REOPEN-LIFECYCLE-PARAMETERS.md").empty() ? 0 : 1, 1);
    int64_t v = 0;
    ck("c661 abi cycle rc", lp_c661_reopenlifecycle_constant(1, &v), LP_OK);
    ck("c661 abi cycle", v, 661);
    ck("c661 abi decisions rc", lp_c661_reopenlifecycle_constant(2, &v), LP_OK);
    ck("c661 abi decisions", v, 4);
    ck("c661 abi target rc", lp_c661_reopenlifecycle_constant(3, &v), LP_OK);
    ck("c661 abi target", v, 48);
    ck("c661 abi stack rc", lp_c661_reopenlifecycle_constant(4, &v), LP_OK);
    ck("c661 abi stack", v, 2);
    ck("c661 abi bad", lp_c661_reopenlifecycle_constant(99, &v), LP_INVALID_ARGUMENT);
    ck("c661 abi null", lp_c661_reopenlifecycle_constant(0, nullptr), LP_INVALID_ARGUMENT);
    const char* str = nullptr;
    ck("c661 abi string rc", lp_c661_reopenlifecycle_string(2, &str), LP_OK);
    cks("c661 abi string val", str, "Ctrl+Shift+O");
    ck("c661 abi string bad", lp_c661_reopenlifecycle_string(9, &str), LP_INVALID_ARGUMENT);
    int32_t dd = 0;
    for (int k = 0; k < 4; k++) {
      ck("c661 abi decision rc", lp_c661_reopenlifecycle_decision(k, &dd), LP_OK);
      ck("c661 abi decision", dd, 1); }
    ck("c661 abi decision bad", lp_c661_reopenlifecycle_decision(9, &dd), LP_INVALID_ARGUMENT);
    ck("c661 abi plan all", lp_c661_reopenlifecycle_plan(1,1,1,1,1,1,1,1,1,1,&dd), LP_OK);
    ck("c661 abi plan all val", dd, 1);
    ck("c661 abi plan missing", lp_c661_reopenlifecycle_plan(1,1,1,1,1,1,1,1,1,0,&dd), LP_OK);
    ck("c661 abi plan missing val", dd, 0);
  }


  { /* c662 snapshot renderer */ 
    using namespace linkpoint::snapshotrenderer;
    namespace sn = linkpoint::snap;
    ck("c662 ok662", snapshotRendererOk662() ? 1 : 0, 1);
    ck("c662 cycle", kCycle, 662);
    ck("c662 decisions", kDecisions, 4);
    ck("c662 quality", kJ2kQualityPercent, 88);
    ck("c662 max dim", kMaxUploadDimension, 1024);
    cks("c662 invalid key", kInvalidImageKey, "snapshot.renderer.invalid_image");
    cks("c662 encoder key", kEncoderUnavailableKey, "snapshot.renderer.encoder_unavailable");
    cks("c662 j2k key", kInvalidJ2kKey, "snapshot.renderer.invalid_j2k");
    auto largest = pixelDimensions({{512,512,1024,1024},{2048,1024,1024,512}});
    ck("c662 largest rep", largest && largest->w == 2048 && largest->h == 1024 ? 1 : 0, 1);
    auto logical = pixelDimensions({{0,0,800.4,600.6}});
    ck("c662 logical fallback", logical && logical->w == 800 && logical->h == 601 ? 1 : 0, 1);
    ck("c662 empty reps", pixelDimensions({}) ? 1 : 0, 0);
    ck("c662 zero rep", pixelDimensions({{0,0,0,0}}) ? 1 : 0, 0);
    ck("c662 negative rep", pixelDimensions({{-4,10,-1,10}}) ? 1 : 0, 0);
    auto tiny = pixelDimensions({{0,0,0.4,0.4}});
    ck("c662 tiny logical floor", tiny && tiny->w == 1 && tiny->h == 1 ? 1 : 0, 1);
    auto be32 = [](std::vector<uint8_t>& v, uint32_t x) {
      v.push_back((x >> 24) & 0xff); v.push_back((x >> 16) & 0xff);
      v.push_back((x >> 8) & 0xff); v.push_back(x & 0xff); };
    auto makeCodestream = [&](uint32_t w, uint32_t h, uint32_t xo = 0, uint32_t yo = 0) {
      std::vector<uint8_t> v = {0xff,0x4f,0xff,0x51,0,41,0,0};
      be32(v, w + xo); be32(v, h + yo); be32(v, xo); be32(v, yo);
      be32(v, 256); be32(v, 256); be32(v, 0); be32(v, 0);
      v.push_back(0); v.push_back(3);
      for (int i = 0; i < 9; i++) v.push_back(7);
      return v; };
    auto cs = makeCodestream(1024, 512);
    ck("c662 siz dims", sizDimensions(cs.data(), cs.size()) &&
       sizDimensions(cs.data(), cs.size())->w == 1024 &&
       sizDimensions(cs.data(), cs.size())->h == 512 ? 1 : 0, 1);
    auto csOff = makeCodestream(512, 512, 10, 20);
    ck("c662 siz offsets", sizDimensions(csOff.data(), csOff.size()) &&
       sizDimensions(csOff.data(), csOff.size())->w == 512 ? 1 : 0, 1);
    ck("c662 valid payload", isValidJ2kPayload(cs.data(), cs.size(), 1024, 512) ? 1 : 0, 1);
    ck("c662 wrong dims payload", isValidJ2kPayload(cs.data(), cs.size(), 512, 512) ? 1 : 0, 0);
    auto csOdd = makeCodestream(1000, 512);
    ck("c662 non-pot payload", isValidJ2kPayload(csOdd.data(), csOdd.size(), 1000, 512) ? 1 : 0, 0);
    auto csBig = makeCodestream(2048, 512);
    ck("c662 oversize payload", isValidJ2kPayload(csBig.data(), csBig.size(), 2048, 512) ? 1 : 0, 0);
    ck("c662 truncated siz", sizDimensions(cs.data(), 20) ? 1 : 0, 0);
    std::vector<uint8_t> jpeg = {0xff,0xd8,0xff,0xe0,0,16};
    ck("c662 jpeg not siz", sizDimensions(jpeg.data(), jpeg.size()) ? 1 : 0, 0);
    auto rawExtract = extractJ2kCodestream(cs);
    ck("c662 raw passthrough", rawExtract && *rawExtract == cs ? 1 : 0, 1);
    std::vector<uint8_t> jp2;
    be32(jp2, 12); jp2.insert(jp2.end(), {'j','P',' ',' '});
    be32(jp2, 0x0d0a870a);
    be32(jp2, 8 + (uint32_t)cs.size());
    jp2.insert(jp2.end(), {'j','p','2','c'});
    jp2.insert(jp2.end(), cs.begin(), cs.end());
    auto jp2Extract = extractJ2kCodestream(jp2);
    ck("c662 jp2c extract", jp2Extract && *jp2Extract == cs ? 1 : 0, 1);
    std::vector<uint8_t> jp2Xl;
    be32(jp2Xl, 1); jp2Xl.insert(jp2Xl.end(), {'j','p','2','c'});
    be32(jp2Xl, 0); be32(jp2Xl, 16 + (uint32_t)cs.size());
    jp2Xl.insert(jp2Xl.end(), cs.begin(), cs.end());
    ck("c662 jp2c xlbox", extractJ2kCodestream(jp2Xl) &&
       *extractJ2kCodestream(jp2Xl) == cs ? 1 : 0, 1);
    std::vector<uint8_t> jp2Eof;
    be32(jp2Eof, 0); jp2Eof.insert(jp2Eof.end(), {'j','p','2','c'});
    jp2Eof.insert(jp2Eof.end(), cs.begin(), cs.end());
    ck("c662 jp2c to-eof", extractJ2kCodestream(jp2Eof) &&
       *extractJ2kCodestream(jp2Eof) == cs ? 1 : 0, 1);
    std::vector<uint8_t> jp2BadLen;
    be32(jp2BadLen, 4); jp2BadLen.insert(jp2BadLen.end(), {'j','p','2','c'});
    jp2BadLen.insert(jp2BadLen.end(), cs.begin(), cs.end());
    ck("c662 jp2 bad length", extractJ2kCodestream(jp2BadLen) ? 1 : 0, 0);
    std::vector<uint8_t> jp2PastEof;
    be32(jp2PastEof, 9999); jp2PastEof.insert(jp2PastEof.end(), {'j','p','2','c'});
    jp2PastEof.insert(jp2PastEof.end(), cs.begin(), cs.end());
    ck("c662 jp2 past eof", extractJ2kCodestream(jp2PastEof) ? 1 : 0, 0);
    std::vector<uint8_t> jp2NoCs;
    be32(jp2NoCs, 12); jp2NoCs.insert(jp2NoCs.end(), {'f','t','y','p'});
    be32(jp2NoCs, 0x6a703220);
    ck("c662 jp2 no codestream", extractJ2kCodestream(jp2NoCs) ? 1 : 0, 0);
    ck("c662 extract empty", extractJ2kCodestream(std::vector<uint8_t>{}) ? 1 : 0, 0);
    ck("c662 decode existing", decodePlan(jp2, false) == DecodeVerdict::UseExistingCodestream ? 1 : 0, 1);
    ck("c662 decode platform", decodePlan(jpeg, true) == DecodeVerdict::DecodePlatformImage ? 1 : 0, 1);
    ck("c662 decode invalid", decodePlan(jpeg, false) == DecodeVerdict::InvalidImagePayload ? 1 : 0, 1);
    std::vector<uint8_t> badCs = {0xff,0x4f,0xff,0x51,0,41};
    ck("c662 decode bad siz invalid", decodePlan(badCs, true) == DecodeVerdict::InvalidImagePayload ? 1 : 0, 1);
    auto cropPlan = encodePlan({2048,1024}, sn::Resolution::Native, sn::Framing::Crop, true);
    ck("c662 crop ready", cropPlan.verdict == EncodeVerdict::Ready ? 1 : 0, 1);
    ck("c662 crop upload w", cropPlan.upload.w, 1024);
    ck("c662 crop upload h", cropPlan.upload.h, 512);
    ck("c662 crop dest full", cropPlan.destRect.w == 1024 && cropPlan.destRect.h == 512 ? 1 : 0, 1);
    ck("c662 crop no black", cropPlan.blackFill ? 1 : 0, 0);
    ck("c662 crop quality", cropPlan.qualityPercent, 88);
    cks("c662 crop no error", cropPlan.errorKey, "");
    auto fitPlan = encodePlan({2048,1024}, sn::Resolution::Square1080, sn::Framing::Fit, true);
    ck("c662 fit black", fitPlan.blackFill ? 1 : 0, 1);
    ck("c662 fit source full", fitPlan.sourceRect.w == 2048 && fitPlan.sourceRect.h == 1024 ? 1 : 0, 1);
    ck("c662 fit dest inside", fitPlan.destRect.left >= 0 && fitPlan.destRect.top > 0 &&
       fitPlan.destRect.left + fitPlan.destRect.w <= fitPlan.upload.w ? 1 : 0, 1);
    auto noEnc = encodePlan({2048,1024}, sn::Resolution::Native, sn::Framing::Crop, false);
    ck("c662 no encoder verdict", noEnc.verdict == EncodeVerdict::EncoderUnavailable ? 1 : 0, 1);
    cks("c662 no encoder key", noEnc.errorKey, "snapshot.renderer.encoder_unavailable");
    auto badSrc = encodePlan({0,1024}, sn::Resolution::Native, sn::Framing::Crop, true);
    ck("c662 bad source verdict", badSrc.verdict == EncodeVerdict::InvalidSource ? 1 : 0, 1);
    cks("c662 bad source key", badSrc.errorKey, "snapshot.renderer.invalid_image");
    ck("c662 encoded accepted", encodedPayloadAccepted(cropPlan, cs.data(), cs.size()) ? 1 : 0, 1);
    ck("c662 encoded wrong dims", encodedPayloadAccepted(fitPlan, cs.data(), cs.size()) ? 1 : 0, 0);
    ck("c662 encoded no-encoder plan", encodedPayloadAccepted(noEnc, cs.data(), cs.size()) ? 1 : 0, 0);
    ck("c662 source text invalid", std::string(errorSourceText(kInvalidImageKey)).empty() ? 0 : 1, 1);
    ck("c662 source text encoder", std::string(errorSourceText(kEncoderUnavailableKey)).find("JPEG 2000") != std::string::npos ? 1 : 0, 1);
    ck("c662 source text j2k", std::string(errorSourceText(kInvalidJ2kKey)).empty() ? 0 : 1, 1);
    cks("c662 source text unknown", errorSourceText("snapshot.renderer.nope"), "");
    auto countText21 = [](const std::string& text, const char* needle) { int n=0; std::size_t pos=0; while ((pos=text.find(needle,pos))!=std::string::npos) { n++; pos+=std::strlen(needle); } return n; };
    ck("c662 cmake lists renderer", countText21(slurp("CMakeLists.txt"), "SnapshotRendererPolicy.h"), 1);
    ck("c662 stub includes renderer", countText21(slurp("tools/linkpoint_base_stub.cpp"), "#include \"linkpoint_linux/SnapshotRendererPolicy.h\""), 1);
    ck("c662 doc exists", slurp("docs/C662-SNAPSHOT-RENDERER-PARAMETERS.md").empty() ? 0 : 1, 1);
    int64_t v = 0;
    ck("c662 abi cycle rc", lp_c662_snapshotrenderer_constant(1, &v), LP_OK);
    ck("c662 abi cycle", v, 662);
    ck("c662 abi decisions rc", lp_c662_snapshotrenderer_constant(2, &v), LP_OK);
    ck("c662 abi decisions", v, 4);
    ck("c662 abi quality rc", lp_c662_snapshotrenderer_constant(3, &v), LP_OK);
    ck("c662 abi quality", v, 88);
    ck("c662 abi maxdim rc", lp_c662_snapshotrenderer_constant(4, &v), LP_OK);
    ck("c662 abi maxdim", v, 1024);
    ck("c662 abi bad", lp_c662_snapshotrenderer_constant(99, &v), LP_INVALID_ARGUMENT);
    ck("c662 abi null", lp_c662_snapshotrenderer_constant(0, nullptr), LP_INVALID_ARGUMENT);
    const char* str = nullptr;
    ck("c662 abi string rc", lp_c662_snapshotrenderer_string(2, &str), LP_OK);
    cks("c662 abi string val", str, "snapshot.renderer.encoder_unavailable");
    ck("c662 abi string bad", lp_c662_snapshotrenderer_string(9, &str), LP_INVALID_ARGUMENT);
    int32_t dd = 0;
    for (int k = 0; k < 4; k++) {
      ck("c662 abi decision rc", lp_c662_snapshotrenderer_decision(k, &dd), LP_OK);
      ck("c662 abi decision", dd, 1); }
    ck("c662 abi decision bad", lp_c662_snapshotrenderer_decision(9, &dd), LP_INVALID_ARGUMENT);
    ck("c662 abi plan all", lp_c662_snapshotrenderer_plan(1,1,1,1,1,1,1,1,1,1,&dd), LP_OK);
    ck("c662 abi plan all val", dd, 1);
    ck("c662 abi plan missing", lp_c662_snapshotrenderer_plan(1,1,1,1,1,1,1,1,1,0,&dd), LP_OK);
    ck("c662 abi plan missing val", dd, 0);
  }


  { /* c663 snapshot renderer consumer */
    using namespace linkpoint::snapshotrendererconsumer;
    namespace sr = linkpoint::snapshotrenderer;
    namespace sn = linkpoint::snap;
    ck("c663 ok663", snapshotRendererConsumerOk663() ? 1 : 0, 1);
    ck("c663 cycle", kCycle, 663);
    ck("c663 decisions", kDecisions, 4);
    ck("c663 max input", (long long)kMaxInputBytes, 64LL*1024*1024);
    cks("c663 action name", kActionObjectName, "inventory_prepare_image_upload");
    cks("c663 shortcut", kShortcut, "Ctrl+Shift+U");
    cks("c663 preparing key", kPreparingKey, "snapshot.renderer.consumer.preparing");
    cks("c663 ready key", kReadyKey, "snapshot.renderer.consumer.ready");
    cks("c663 cancelled key", kCancelledKey, "snapshot.renderer.consumer.cancelled");
    cks("c663 too large key", kTooLargeKey, "snapshot.renderer.consumer.too_large");
    cks("c663 busy key", kBusyKey, "snapshot.renderer.consumer.busy");
    auto be32 = [](std::vector<uint8_t>& v, uint32_t x) {
      v.push_back((x >> 24) & 0xff); v.push_back((x >> 16) & 0xff);
      v.push_back((x >> 8) & 0xff); v.push_back(x & 0xff); };
    auto makeCs = [&](uint32_t w, uint32_t h) {
      std::vector<uint8_t> v = {0xff,0x4f,0xff,0x51,0,41,0,0};
      be32(v,w); be32(v,h); be32(v,0); be32(v,0);
      be32(v,256); be32(v,256); be32(v,0); be32(v,0);
      v.push_back(0); v.push_back(3);
      for (int i=0;i<9;i++) v.push_back(7);
      return v; };
    auto cs = makeCs(1024,512);
    Consumer c;
    ck("c663 idle stage", c.stage()==Stage::Idle ? 1:0, 1);
    ck("c663 idle enabled", c.actionEnabled() ? 1:0, 1);
    ck("c663 idle not busy", c.busy() ? 1:0, 0);
    ck("c663 idle no token", (long long)c.activeToken(), 0);
    cks("c663 idle status", c.statusKey().c_str(), "");
    ck("c663 idle not ready", c.ready() ? 1:0, 0);
    ck("c663 idle cancel", c.cancel(1) ? 1:0, 0);
    ck("c663 begin platform", c.beginPlatform({2048,1024},sn::Resolution::Native,sn::Framing::Crop,true)==BeginVerdict::Started ? 1:0, 1);
    uint64_t tok = c.activeToken();
    ck("c663 token minted", tok!=0 ? 1:0, 1);
    ck("c663 encoding stage", c.stage()==Stage::Encoding ? 1:0, 1);
    ck("c663 busy", c.busy() ? 1:0, 1);
    ck("c663 action disabled busy", c.actionEnabled() ? 1:0, 0);
    cks("c663 preparing status", c.statusKey().c_str(), kPreparingKey);
    ck("c663 active plan", c.activePlan() && c.activePlan()->upload.w==1024 && c.activePlan()->upload.h==512 ? 1:0, 1);
    ck("c663 second begin busy", c.beginPlatform({512,512},sn::Resolution::Native,sn::Framing::Crop,true)==BeginVerdict::Busy ? 1:0, 1);
    ck("c663 busy keeps token", c.activeToken()==tok ? 1:0, 1);
    ck("c663 busy existing refused", c.beginExisting(cs)==BeginVerdict::Busy ? 1:0, 1);
    ck("c663 busy invalid refused", c.beginInvalid({1})==BeginVerdict::Busy ? 1:0, 1);
    ck("c663 busy oversize refused", c.beginOversize()==BeginVerdict::Busy ? 1:0, 1);
    ck("c663 stale complete", c.completeEncode(tok+9,cs)==CompleteVerdict::Stale ? 1:0, 1);
    ck("c663 zero token stale", c.completeEncode(0,cs)==CompleteVerdict::Stale ? 1:0, 1);
    ck("c663 wrong stage existing", c.completeExisting(tok)==CompleteVerdict::WrongStage ? 1:0, 1);
    ck("c663 stale cancel", c.cancel(tok+9) ? 1:0, 0);
    c.reset();
    ck("c663 reset keeps active", c.busy() && c.activeToken()==tok ? 1:0, 1);
    ck("c663 complete accepted", c.completeEncode(tok,cs)==CompleteVerdict::Accepted ? 1:0, 1);
    ck("c663 ready stage", c.stage()==Stage::Ready ? 1:0, 1);
    ck("c663 ready flag", c.ready() ? 1:0, 1);
    cks("c663 ready status", c.statusKey().c_str(), kReadyKey);
    ck("c663 payload retained", c.terminal() && c.terminal()->payload==cs ? 1:0, 1);
    ck("c663 ready dims", c.terminal() && c.terminal()->plan.upload.w==1024 ? 1:0, 1);
    ck("c663 action re-enabled", c.actionEnabled() ? 1:0, 1);
    ck("c663 late complete stale", c.completeEncode(tok,cs)==CompleteVerdict::Stale ? 1:0, 1);
    c.reset();
    ck("c663 reset clears terminal", c.stage()==Stage::Idle && !c.terminal() ? 1:0, 1);
    c.reset();
    ck("c663 reset idempotent", c.stage()==Stage::Idle ? 1:0, 1);
    Consumer bad;
    ck("c663 bad encode begin", bad.beginPlatform({2048,1024},sn::Resolution::Native,sn::Framing::Crop,true)==BeginVerdict::Started ? 1:0, 1);
    ck("c663 bad encode rejected", bad.completeEncode(bad.activeToken(),{0xff,0xd8})==CompleteVerdict::RejectedInvalidJ2k ? 1:0, 1);
    ck("c663 bad encode failed", bad.stage()==Stage::Failed ? 1:0, 1);
    cks("c663 bad encode key", bad.statusKey().c_str(), sr::kInvalidJ2kKey);
    ck("c663 bad encode no payload", bad.terminal() && bad.terminal()->payload.empty() ? 1:0, 1);
    Consumer noEnc;
    ck("c663 no encoder immediate", noEnc.beginPlatform({2048,1024},sn::Resolution::Native,sn::Framing::Crop,false)==BeginVerdict::FailedImmediately ? 1:0, 1);
    cks("c663 no encoder key", noEnc.statusKey().c_str(), sr::kEncoderUnavailableKey);
    ck("c663 no encoder not busy", noEnc.busy() ? 1:0, 0);
    Consumer badSrc;
    ck("c663 bad source immediate", badSrc.beginPlatform({0,512},sn::Resolution::Native,sn::Framing::Crop,true)==BeginVerdict::FailedImmediately ? 1:0, 1);
    cks("c663 bad source key", badSrc.statusKey().c_str(), sr::kInvalidImageKey);
    Consumer ex;
    ck("c663 existing begin", ex.beginExisting(cs)==BeginVerdict::Started ? 1:0, 1);
    ck("c663 existing validating", ex.stage()==Stage::Validating ? 1:0, 1);
    ck("c663 existing flag", ex.activePlan() && ex.activePlan()->upload.w==1024 ? 1:0, 1);
    ck("c663 existing wrong stage encode", ex.completeEncode(ex.activeToken(),cs)==CompleteVerdict::WrongStage ? 1:0, 1);
    ck("c663 existing accepted", ex.completeExisting(ex.activeToken())==CompleteVerdict::Accepted ? 1:0, 1);
    ck("c663 existing ready", ex.ready() && ex.terminal()->payload==cs ? 1:0, 1);
    ck("c663 existing source dims", ex.terminal() && ex.terminal()->source.w==1024 && ex.terminal()->source.h==512 ? 1:0, 1);
    std::vector<uint8_t> jp2;
    be32(jp2,12); jp2.insert(jp2.end(),{'j','P',' ',' '}); be32(jp2,0x0d0a870a);
    be32(jp2,8+(uint32_t)cs.size()); jp2.insert(jp2.end(),{'j','p','2','c'});
    jp2.insert(jp2.end(),cs.begin(),cs.end());
    Consumer jp2c;
    ck("c663 jp2 begin", jp2c.beginExisting(jp2)==BeginVerdict::Started ? 1:0, 1);
    ck("c663 jp2 accepted", jp2c.completeExisting(jp2c.activeToken())==CompleteVerdict::Accepted ? 1:0, 1);
    ck("c663 jp2 payload codestream", jp2c.terminal() && jp2c.terminal()->payload==cs ? 1:0, 1);
    auto csOdd = makeCs(1000,512);
    Consumer odd;
    ck("c663 non-pot existing begin", odd.beginExisting(csOdd)==BeginVerdict::Started ? 1:0, 1);
    ck("c663 non-pot existing rejected", odd.completeExisting(odd.activeToken())==CompleteVerdict::RejectedInvalidJ2k ? 1:0, 1);
    cks("c663 non-pot key", odd.statusKey().c_str(), sr::kInvalidJ2kKey);
    Consumer notCs;
    ck("c663 not codestream immediate", notCs.beginExisting({0xff,0xd8,0xff})==BeginVerdict::FailedImmediately ? 1:0, 1);
    cks("c663 not codestream key", notCs.statusKey().c_str(), sr::kInvalidJ2kKey);
    Consumer inv;
    ck("c663 invalid immediate", inv.beginInvalid({1,2,3})==BeginVerdict::FailedImmediately ? 1:0, 1);
    cks("c663 invalid key", inv.statusKey().c_str(), sr::kInvalidImageKey);
    Consumer empty;
    ck("c663 empty immediate", empty.beginInvalid({})==BeginVerdict::FailedImmediately ? 1:0, 1);
    cks("c663 empty key", empty.statusKey().c_str(), sr::kInvalidImageKey);
    Consumer over;
    ck("c663 oversize immediate", over.beginOversize()==BeginVerdict::FailedImmediately ? 1:0, 1);
    cks("c663 oversize key", over.statusKey().c_str(), kTooLargeKey);
    Consumer cancel;
    cancel.beginPlatform({512,512},sn::Resolution::Native,sn::Framing::Fit,true);
    uint64_t ctok = cancel.activeToken();
    ck("c663 cancel ok", cancel.cancel(ctok) ? 1:0, 1);
    ck("c663 cancelled stage", cancel.stage()==Stage::Cancelled ? 1:0, 1);
    cks("c663 cancelled status", cancel.statusKey().c_str(), kCancelledKey);
    ck("c663 cancelled late stale", cancel.completeEncode(ctok,cs)==CompleteVerdict::Stale ? 1:0, 1);
    ck("c663 cancelled action enabled", cancel.actionEnabled() ? 1:0, 1);
    Consumer tokens;
    tokens.beginPlatform({512,512},sn::Resolution::Native,sn::Framing::Crop,true);
    uint64_t t1 = tokens.activeToken();
    tokens.cancel(t1);
    tokens.beginPlatform({512,512},sn::Resolution::Native,sn::Framing::Crop,true);
    ck("c663 tokens monotonic", tokens.activeToken()>t1 ? 1:0, 1);
    ck("c663 source text ready", std::string(sourceText(kReadyKey)).find("ready")!=std::string::npos ? 1:0, 1);
    ck("c663 source text encoder", std::string(sourceText(sr::kEncoderUnavailableKey)).find("JPEG 2000")!=std::string::npos ? 1:0, 1);
    ck("c663 source text too large", std::string(sourceText(kTooLargeKey)).empty() ? 0:1, 1);
    cks("c663 source text unknown", sourceText("snapshot.renderer.consumer.nope"), "");
    auto countText22 = [](const std::string& text, const char* needle) { int n=0; std::size_t pos=0; while ((pos=text.find(needle,pos))!=std::string::npos) { n++; pos+=std::strlen(needle); } return n; };
    std::string mainCpp663 = slurp("src/main.cpp");
    ck("c663 cmake lists consumer", countText22(slurp("CMakeLists.txt"), "SnapshotRendererConsumerPolicy.h"), 1);
    ck("c663 stub includes consumer", countText22(slurp("tools/linkpoint_base_stub.cpp"), "#include \"linkpoint_linux/SnapshotRendererConsumerPolicy.h\""), 1);
    ck("c663 main includes consumer", countText22(mainCpp663, "#include \"linkpoint_linux/SnapshotRendererConsumerPolicy.h\""), 1);
    ck("c663 main picker", countText22(mainCpp663, "QFileDialog::getOpenFileName"), 1);
    ck("c663 main jp2 writer", countText22(mainCpp663, "QImageWriter writer(&out, \"jp2\")"), 1);
    ck("c663 main codestream extract", countText22(mainCpp663, "extractJ2kCodestream"), 1);
    ck("c663 doc exists", slurp("docs/C663-SNAPSHOT-RENDERER-CONSUMER-PARAMETERS.md").empty() ? 0:1, 1);
    int64_t v = 0;
    ck("c663 abi cycle rc", lp_c663_snapshotconsumer_constant(1, &v), LP_OK);
    ck("c663 abi cycle", v, 663);
    ck("c663 abi decisions rc", lp_c663_snapshotconsumer_constant(2, &v), LP_OK);
    ck("c663 abi decisions", v, 4);
    ck("c663 abi maxmb rc", lp_c663_snapshotconsumer_constant(3, &v), LP_OK);
    ck("c663 abi maxmb", v, 64);
    ck("c663 abi quality rc", lp_c663_snapshotconsumer_constant(4, &v), LP_OK);
    ck("c663 abi quality", v, 88);
    ck("c663 abi bad", lp_c663_snapshotconsumer_constant(99, &v), LP_INVALID_ARGUMENT);
    ck("c663 abi null", lp_c663_snapshotconsumer_constant(0, nullptr), LP_INVALID_ARGUMENT);
    const char* str = nullptr;
    ck("c663 abi string rc", lp_c663_snapshotconsumer_string(2, &str), LP_OK);
    cks("c663 abi string val", str, "Ctrl+Shift+U");
    ck("c663 abi string bad", lp_c663_snapshotconsumer_string(9, &str), LP_INVALID_ARGUMENT);
    int32_t dd = 0;
    for (int k = 0; k < 4; k++) {
      ck("c663 abi decision rc", lp_c663_snapshotconsumer_decision(k, &dd), LP_OK);
      ck("c663 abi decision", dd, 1); }
    ck("c663 abi decision bad", lp_c663_snapshotconsumer_decision(9, &dd), LP_INVALID_ARGUMENT);
    ck("c663 abi plan all", lp_c663_snapshotconsumer_plan(1,1,1,1,1,1,1,1,1,1,&dd), LP_OK);
    ck("c663 abi plan all val", dd, 1);
    ck("c663 abi plan missing", lp_c663_snapshotconsumer_plan(1,1,1,1,1,1,1,1,1,0,&dd), LP_OK);
    ck("c663 abi plan missing val", dd, 0);
  }

  { /* c664 snapshot ready-payload lifecycle */
    using namespace linkpoint::snapshotreadypayload;
    namespace sc = linkpoint::snapshotrendererconsumer;
    namespace sn = linkpoint::snap;
    ck("c664 ok664", snapshotReadyPayloadOk664() ? 1 : 0, 1);
    ck("c664 cycle", kCycle, 664);
    ck("c664 decisions", kDecisions, 4);
    cks("c664 save action", kSaveActionObjectName, "inventory_save_prepared_image");
    cks("c664 discard action", kDiscardActionObjectName, "inventory_discard_prepared_image");
    cks("c664 save shortcut", kSaveShortcut, "Ctrl+Alt+S");
    cks("c664 saved key", kSavedKey, "snapshot.ready_payload.saved");
    cks("c664 save failed key", kSaveFailedKey, "snapshot.ready_payload.save_failed");
    cks("c664 discarded key", kDiscardedKey, "snapshot.ready_payload.discarded");
    cks("c664 no ready key", kNoReadyKey, "snapshot.ready_payload.no_ready");
    cks("c664 wrong ext key", kWrongExtensionKey, "snapshot.ready_payload.wrong_extension");
    ck("c664 no persist payload", kPersistsPayload ? 1 : 0, 0);
    ck("c664 no persist descriptor", kPersistsDescriptor ? 1 : 0, 0);
    auto be32 = [](std::vector<uint8_t>& v, uint32_t x) {
      v.push_back((x >> 24) & 0xff); v.push_back((x >> 16) & 0xff);
      v.push_back((x >> 8) & 0xff); v.push_back(x & 0xff); };
    auto makeCs = [&](uint32_t w, uint32_t h) {
      std::vector<uint8_t> v = {0xff,0x4f,0xff,0x51,0,41,0,0};
      be32(v,w); be32(v,h); be32(v,0); be32(v,0);
      be32(v,256); be32(v,256); be32(v,0); be32(v,0);
      v.push_back(0); v.push_back(3);
      for (int i=0;i<9;i++) v.push_back(7);
      return v; };
    auto cs = makeCs(1024,512);
    sc::Consumer idle; Lifecycle life;
    ck("c664 idle no descriptor", describe(idle).has_value() ? 1 : 0, 0);
    ck("c664 idle actions off", life.actionsEnabled(idle) ? 1 : 0, 0);
    ck("c664 idle discard noop", life.discard(idle)==DiscardVerdict::NothingReady ? 1 : 0, 1);
    ck("c664 idle save no ready", classifySave(idle,"x.j2c")==SaveVerdict::NoReadyPayload ? 1 : 0, 1);
    ck("c664 idle save cancel first", classifySave(idle,"")==SaveVerdict::Cancelled ? 1 : 0, 1);
    cks("c664 idle status", life.statusKey(idle).c_str(), "");
    sc::Consumer c;
    ck("c664 begin", c.beginPlatform({2048,1024},sn::Resolution::Native,sn::Framing::Crop,true)==sc::BeginVerdict::Started ? 1 : 0, 1);
    ck("c664 busy no descriptor", describe(c).has_value() ? 1 : 0, 0);
    ck("c664 busy discard refused", life.discard(c)==DiscardVerdict::BusyRefused ? 1 : 0, 1);
    ck("c664 busy discard keeps job", c.busy() ? 1 : 0, 1);
    ck("c664 complete", c.completeEncode(c.activeToken(),cs)==sc::CompleteVerdict::Accepted ? 1 : 0, 1);
    auto d = describe(c);
    ck("c664 descriptor", d.has_value() ? 1 : 0, 1);
    ck("c664 desc upload w", d ? d->upload.w : 0, 1024);
    ck("c664 desc upload h", d ? d->upload.h : 0, 512);
    ck("c664 desc source w", d ? d->source.w : 0, 2048);
    ck("c664 desc source h", d ? d->source.h : 0, 1024);
    ck("c664 desc bytes", d ? (long long)d->byteCount : 0, (long long)cs.size());
    ck("c664 desc origin encoded", d && d->origin==Origin::EncodedPlatform ? 1 : 0, 1);
    ck("c664 desc fingerprint", d && d->fingerprint==fingerprintBytes(cs.data(),cs.size()) ? 1 : 0, 1);
    ck("c664 fingerprint empty basis", fingerprintBytes(nullptr,0)==14695981039346656037ull ? 1 : 0, 1);
    auto cs2 = cs; cs2.back() ^= 1;
    ck("c664 fingerprint differs", fingerprintBytes(cs2.data(),cs2.size())!=fingerprintBytes(cs.data(),cs.size()) ? 1 : 0, 1);
    std::string name = d ? suggestedFileName(*d) : "";
    ck("c664 suggested prefix", name.rfind("linkpoint-upload-1024x512-",0)==0 ? 1 : 0, 1);
    ck("c664 suggested ext", hasJ2cExtension(name) ? 1 : 0, 1);
    ck("c664 suggested len", (long long)name.size(), 38);
    ck("c664 suggested deterministic", d && suggestedFileName(*d)==name ? 1 : 0, 1);
    ck("c664 actions on", life.actionsEnabled(c) ? 1 : 0, 1);
    ck("c664 save ready", classifySave(c,"/tmp/x.j2c")==SaveVerdict::ReadyToWrite ? 1 : 0, 1);
    ck("c664 save upper ext", classifySave(c,"x.J2C")==SaveVerdict::ReadyToWrite ? 1 : 0, 1);
    ck("c664 save jp2 refused", classifySave(c,"x.jp2")==SaveVerdict::WrongExtension ? 1 : 0, 1);
    ck("c664 save png refused", classifySave(c,"x.png")==SaveVerdict::WrongExtension ? 1 : 0, 1);
    ck("c664 save no ext refused", classifySave(c,"xj2c")==SaveVerdict::WrongExtension ? 1 : 0, 1);
    ck("c664 save bare ext refused", classifySave(c,".j2c")==SaveVerdict::WrongExtension ? 1 : 0, 1);
    ck("c664 save cancel", classifySave(c,"")==SaveVerdict::Cancelled ? 1 : 0, 1);
    life.recordSaveOutcome(SaveVerdict::Cancelled,false);
    cks("c664 cancel keeps ready status", life.statusKey(c).c_str(), sc::kReadyKey);
    life.recordSaveOutcome(SaveVerdict::WrongExtension,false);
    cks("c664 wrong ext status", life.statusKey(c).c_str(), kWrongExtensionKey);
    ck("c664 wrong ext retains", c.ready() && describe(c).has_value() ? 1 : 0, 1);
    life.recordSaveOutcome(SaveVerdict::ReadyToWrite,false);
    cks("c664 save failed status", life.statusKey(c).c_str(), kSaveFailedKey);
    ck("c664 save failed retains", c.ready() && c.terminal()->payload==cs ? 1 : 0, 1);
    life.recordSaveOutcome(SaveVerdict::ReadyToWrite,true);
    cks("c664 saved status", life.statusKey(c).c_str(), kSavedKey);
    ck("c664 saved retains payload", c.ready() && c.terminal()->payload==cs ? 1 : 0, 1);
    life.onPrepareAttempt();
    cks("c664 prepare clears notice", life.statusKey(c).c_str(), sc::kReadyKey);
    ck("c664 discard", life.discard(c)==DiscardVerdict::Discarded ? 1 : 0, 1);
    ck("c664 discarded idle", c.stage()==sc::Stage::Idle && !c.terminal() ? 1 : 0, 1);
    cks("c664 discarded status", life.statusKey(c).c_str(), kDiscardedKey);
    ck("c664 discarded actions off", life.actionsEnabled(c) ? 1 : 0, 0);
    ck("c664 second discard noop", life.discard(c)==DiscardVerdict::NothingReady ? 1 : 0, 1);
    sc::Consumer ex;
    ex.beginExisting(cs); ex.completeExisting(ex.activeToken());
    auto de = describe(ex);
    ck("c664 existing origin", de && de->origin==Origin::ExistingCodestream ? 1 : 0, 1);
    ck("c664 existing source dims", de && de->source.w==1024 && de->source.h==512 ? 1 : 0, 1);
    sc::Consumer failed;
    failed.beginOversize();
    ck("c664 failed no descriptor", describe(failed).has_value() ? 1 : 0, 0);
    Lifecycle fl;
    ck("c664 failed discard noop", fl.discard(failed)==DiscardVerdict::NothingReady ? 1 : 0, 1);
    fl.recordSaveOutcome(SaveVerdict::NoReadyPayload,false);
    cks("c664 no ready status", fl.statusKey(failed).c_str(), kNoReadyKey);
    ck("c664 source saved", std::string(sourceText(kSavedKey)).find("saved")!=std::string::npos ? 1 : 0, 1);
    ck("c664 source discarded", std::string(sourceText(kDiscardedKey)).find("discarded")!=std::string::npos ? 1 : 0, 1);
    ck("c664 source delegates ready", std::string(sourceText(sc::kReadyKey)).find("ready")!=std::string::npos ? 1 : 0, 1);
    cks("c664 source unknown", sourceText("snapshot.ready_payload.nope"), "");
    auto countText23 = [](const std::string& text, const char* needle) { int n=0; std::size_t pos=0; while ((pos=text.find(needle,pos))!=std::string::npos) { n++; pos+=std::strlen(needle); } return n; };
    std::string mainCpp664 = slurp("src/main.cpp");
    ck("c664 cmake lists policy", countText23(slurp("CMakeLists.txt"), "SnapshotReadyPayloadPolicy.h"), 1);
    ck("c664 stub includes policy", countText23(slurp("tools/linkpoint_base_stub.cpp"), "#include \"linkpoint_linux/SnapshotReadyPayloadPolicy.h\""), 1);
    ck("c664 main includes policy", countText23(mainCpp664, "#include \"linkpoint_linux/SnapshotReadyPayloadPolicy.h\""), 1);
    ck("c664 main save dialog", countText23(mainCpp664, "QFileDialog::getSaveFileName"), 1);
    ck("c664 main classify save", countText23(mainCpp664, "classifySave("), 1);
    ck("c664 main discard wire", countText23(mainCpp664, "snapshotLifecycle.discard(snapshotConsumer)"), 1);
    ck("c664 main no settings payload", countText23(mainCpp664, "snapshotLifecycle.onPrepareAttempt()"), 1);
    ck("c664 doc exists", slurp("docs/C664-SNAPSHOT-READY-PAYLOAD-PARAMETERS.md").empty() ? 0 : 1, 1);
    int64_t v = 0;
    ck("c664 abi cycle rc", lp_c664_snapshotready_constant(1, &v), LP_OK);
    ck("c664 abi cycle", v, 664);
    ck("c664 abi decisions rc", lp_c664_snapshotready_constant(2, &v), LP_OK);
    ck("c664 abi decisions", v, 4);
    ck("c664 abi persist rc", lp_c664_snapshotready_constant(3, &v), LP_OK);
    ck("c664 abi persist", v, 0);
    ck("c664 abi bad", lp_c664_snapshotready_constant(99, &v), LP_INVALID_ARGUMENT);
    ck("c664 abi null", lp_c664_snapshotready_constant(0, nullptr), LP_INVALID_ARGUMENT);
    const char* str = nullptr;
    ck("c664 abi string rc", lp_c664_snapshotready_string(2, &str), LP_OK);
    cks("c664 abi string val", str, "Ctrl+Alt+S");
    ck("c664 abi string bad", lp_c664_snapshotready_string(9, &str), LP_INVALID_ARGUMENT);
    int32_t dd = 0;
    for (int k = 0; k < 4; k++) {
      ck("c664 abi decision rc", lp_c664_snapshotready_decision(k, &dd), LP_OK);
      ck("c664 abi decision", dd, 1); }
    ck("c664 abi decision bad", lp_c664_snapshotready_decision(9, &dd), LP_INVALID_ARGUMENT);
    ck("c664 abi plan all", lp_c664_snapshotready_plan(1,1,1,1,1,1,1,1,1,1,&dd), LP_OK);
    ck("c664 abi plan all val", dd, 1);
    ck("c664 abi plan missing", lp_c664_snapshotready_plan(1,1,1,1,1,1,1,1,1,0,&dd), LP_OK);
    ck("c664 abi plan missing val", dd, 0);
  }


  { /* c665 flexible prim step policy */
    namespace fp = linkpoint::flexibleprimstep;
    namespace eb = linkpoint::effectsbudgets;
    ck("c665 cycle", fp::kCycle, 665);
    ck("c665 decisions", fp::kDecisions, 4);
    ck("c665 ok665", fp::flexiblePrimStepOk665() ? 1 : 0, 1);
    ck("c665 divisor full", fp::kFullStepDivisor, 1);
    ck("c665 divisor balanced", fp::kBalancedStepDivisor, 2);
    ck("c665 divisor conserve", fp::kConserveStepDivisor, 3);
    ck("c665 divisor saver", fp::kPowerSaverStepDivisor, 4);
    ck("c665 max dist", (long long)fp::kMaxFlexiDistanceMeters, 48);
    ck("c665 max dist sq", (long long)fp::kMaxFlexiDistanceSq, 2304);
    ck("c665 near guard sq", (long long)fp::kNearCameraGuardDistSq, 64);
    ck("c665 tier full", fp::tierStepDivisor(eb::GovernorTier::Full), 1);
    ck("c665 tier balanced", fp::tierStepDivisor(eb::GovernorTier::Balanced), 2);
    ck("c665 tier conserve", fp::tierStepDivisor(eb::GovernorTier::Conserve), 3);
    ck("c665 resolve full", fp::resolveStepDivisor(eb::GovernorTier::Full,false,eb::Thermal::None), 1);
    ck("c665 resolve elevated no-op", fp::resolveStepDivisor(eb::GovernorTier::Full,false,eb::Thermal::Elevated), 1);
    ck("c665 resolve throttling", fp::resolveStepDivisor(eb::GovernorTier::Full,false,eb::Thermal::Throttling), 3);
    ck("c665 resolve balanced throttling", fp::resolveStepDivisor(eb::GovernorTier::Balanced,false,eb::Thermal::Throttling), 3);
    ck("c665 resolve conserve throttling", fp::resolveStepDivisor(eb::GovernorTier::Conserve,false,eb::Thermal::Throttling), 3);
    ck("c665 resolve saver", fp::resolveStepDivisor(eb::GovernorTier::Full,true,eb::Thermal::None), 4);
    ck("c665 resolve saver outranks thermal", fp::resolveStepDivisor(eb::GovernorTier::Conserve,true,eb::Thermal::Throttling), 4);
    ck("c665 budget default divisor", fp::Budget{}.flexiStepDivisor, 1);
    ck("c665 budget default dist", (long long)fp::Budget{}.maxFlexiDistanceMeters, 48);
    ck("c665 budget governor wins", fp::resolveBudget(3,eb::GovernorTier::Full,false,eb::Thermal::None).flexiStepDivisor, 3);
    ck("c665 budget resolved wins", fp::resolveBudget(1,eb::GovernorTier::Full,true,eb::Thermal::None).flexiStepDivisor, 4);
    ck("c665 budget floor 1", fp::resolveBudget(0,eb::GovernorTier::Full,false,eb::Thermal::None).flexiStepDivisor, 1);
    ck("c665 budget dist fixed", (long long)fp::resolveBudget(2,eb::GovernorTier::Balanced,false,eb::Thermal::None).maxFlexiDistanceMeters, 48);
    /* stagger: even spread + once per cycle, divisors 1..4 */
    for (int d = 1; d <= 4; d++) {
      int perFrameOk = 1, onceOk = 1;
      for (int frame = 0; frame < d; frame++) {
        int hits = 0;
        for (int id = 1; id <= 120; id++) if (fp::shouldStepOnFrame(id, frame, d)) hits++;
        if (hits != 120 / d) perFrameOk = 0;
      }
      for (int id = 1; id <= 120; id++) {
        int hits = 0;
        for (int frame = 0; frame < d; frame++) if (fp::shouldStepOnFrame(id, frame, d)) hits++;
        if (hits != 1) onceOk = 0;
      }
      ck("c665 stagger even", perFrameOk, 1);
      ck("c665 stagger once", onceOk, 1);
    }
    ck("c665 stagger divisor clamp", fp::shouldStepOnFrame(7, 3, 0) ? 1 : 0, 1);
    ck("c665 stagger negative id slot", fp::shouldStepOnFrame(-1, 3, 4) ? 1 : 0, 1);
    ck("c665 stagger negative id off", fp::shouldStepOnFrame(-1, 0, 4) ? 1 : 0, 0);
    ck("c665 stagger negative frame", fp::shouldStepOnFrame(3, -1, 4) ? 1 : 0, 1);
    ck("c665 floormod neg", (long long)fp::floorMod(-5, 4), 3);
    ck("c665 floormod pos", (long long)fp::floorMod(5, 4), 1);
    /* expanded radius */
    fp::FlexParams still{}; still.tension = 1.0f;
    float rStill = fp::expandedBoundingRadius({0.5f,0.5f,0.5f},{1,1,1},still);
    ck("c665 radius still above base", rStill > 0.86f && rStill < 0.88f ? 1 : 0, 1);
    fp::FlexParams windy{}; windy.softness=3; windy.gravity=1.0f; windy.wind=3.0f; windy.tension=0.5f;
    float rWindy = fp::expandedBoundingRadius({0.5f,0.5f,0.5f},{1,1,1},windy);
    ck("c665 radius windy expands", rWindy > rStill + 0.5f ? 1 : 0, 1);
    ck("c665 radius floor", fp::expandedBoundingRadius({0,0,0},{0,0,0},still) == 0.5f ? 1 : 0, 1);
    fp::FlexParams softOver = windy; softOver.softness = 99;
    ck("c665 radius softness clamp", fp::expandedBoundingRadius({0.5f,0.5f,0.5f},{1,1,1},softOver) == rWindy ? 1 : 0, 1);
    fp::FlexParams softUnder = windy; softUnder.softness = -5;
    fp::FlexParams softZero = windy; softZero.softness = 0;
    ck("c665 radius softness floor", fp::expandedBoundingRadius({0.5f,0.5f,0.5f},{1,1,1},softUnder) == fp::expandedBoundingRadius({0.5f,0.5f,0.5f},{1,1,1},softZero) ? 1 : 0, 1);
    fp::FlexParams tense = windy; tense.tension = 0.01f;
    fp::FlexParams tenseFloor = windy; tenseFloor.tension = 0.25f;
    ck("c665 radius tension floor", fp::expandedBoundingRadius({0.5f,0.5f,0.5f},{1,1,1},tense) == fp::expandedBoundingRadius({0.5f,0.5f,0.5f},{1,1,1},tenseFloor) ? 1 : 0, 1);
    ck("c665 radius scale grows", fp::expandedBoundingRadius({0.5f,0.5f,0.5f},{4,1,1},windy) > rWindy ? 1 : 0, 1);
    ck("c665 radius neg scale abs", fp::expandedBoundingRadius({0.5f,0.5f,0.5f},{-4,1,1},windy) == fp::expandedBoundingRadius({0.5f,0.5f,0.5f},{4,1,1},windy) ? 1 : 0, 1);
    /* evaluate gate order */
    using fp::Verdict;
    fp::Vec3 half{0.5f,0.5f,0.5f}, one{1,1,1}, cam{0,0,0};
    ck("c665 eval near step", fp::evaluate(1,{10,0,0},half,one,still,cam,std::nullopt,0,1)==Verdict::Step ? 1 : 0, 1);
    ck("c665 eval 47.9 step", fp::evaluate(1,{47.9f,0,0},half,one,still,cam,std::nullopt,0,1)==Verdict::Step ? 1 : 0, 1);
    ck("c665 eval 48 inclusive", fp::evaluate(1,{48,0,0},half,one,still,cam,std::nullopt,0,1)==Verdict::Step ? 1 : 0, 1);
    ck("c665 eval beyond culled", fp::evaluate(1,{48.05f,0,0},half,one,still,cam,std::nullopt,0,1)==Verdict::CulledDistance ? 1 : 0, 1);
    ck("c665 eval near guard bypass", fp::evaluate(1,{-5,0,0},half,one,windy,cam,false,0,1)==Verdict::Step ? 1 : 0, 1);
    ck("c665 eval guard edge bypass", fp::evaluate(1,{-8,0,0},half,one,windy,cam,false,0,1)==Verdict::Step ? 1 : 0, 1);
    ck("c665 eval frustum culled", fp::evaluate(1,{-12,0,0},half,one,windy,cam,false,0,1)==Verdict::CulledFrustum ? 1 : 0, 1);
    ck("c665 eval frustum hit steps", fp::evaluate(1,{12,0,0},half,one,windy,cam,true,0,1)==Verdict::Step ? 1 : 0, 1);
    ck("c665 eval no culler steps", fp::evaluate(1,{-12,0,0},half,one,windy,cam,std::nullopt,0,1)==Verdict::Step ? 1 : 0, 1);
    ck("c665 eval cadence deferred", fp::evaluate(1,{10,0,0},half,one,still,cam,std::nullopt,0,2)==Verdict::DeferredCadence ? 1 : 0, 1);
    ck("c665 eval cadence slot", fp::evaluate(1,{10,0,0},half,one,still,cam,std::nullopt,1,2)==Verdict::Step ? 1 : 0, 1);
    ck("c665 eval distance before cadence", fp::evaluate(1,{60,0,0},half,one,still,cam,std::nullopt,0,2)==Verdict::CulledDistance ? 1 : 0, 1);
    ck("c665 eval frustum before cadence", fp::evaluate(1,{-12,0,0},half,one,windy,cam,false,0,2)==Verdict::CulledFrustum ? 1 : 0, 1);
    float nan = std::numeric_limits<float>::quiet_NaN();
    ck("c665 eval nan center rejected", fp::evaluate(1,{nan,0,0},half,one,still,cam,std::nullopt,0,1)==Verdict::RejectedInvalid ? 1 : 0, 1);
    ck("c665 eval nan camera rejected", fp::evaluate(1,{10,0,0},half,one,still,{nan,0,0},std::nullopt,0,1)==Verdict::RejectedInvalid ? 1 : 0, 1);
    fp::FlexParams nanFlex = still; nanFlex.wind = nan;
    ck("c665 eval nan flex rejected", fp::evaluate(1,{10,0,0},half,one,nanFlex,cam,std::nullopt,0,1)==Verdict::RejectedInvalid ? 1 : 0, 1);
    ck("c665 eval neg maxdist rejected", fp::evaluate(1,{10,0,0},half,one,still,cam,std::nullopt,0,1,-1.0f)==Verdict::RejectedInvalid ? 1 : 0, 1);
    ck("c665 eval custom maxdist", fp::evaluate(1,{20,0,0},half,one,still,cam,std::nullopt,0,1,16.0f)==Verdict::CulledDistance ? 1 : 0, 1);
    ck("c665 shouldUpdate true", fp::shouldUpdate(1,{10,0,0},half,one,still,cam,std::nullopt,0,1) ? 1 : 0, 1);
    ck("c665 shouldUpdate false", fp::shouldUpdate(1,{60,0,0},half,one,still,cam,std::nullopt,0,1) ? 1 : 0, 0);
    /* scratch pool */
    fp::ScratchBuffers scratch;
    ck("c665 scratch empty", (long long)scratch.capacityVertices(), 0);
    ck("c665 scratch grow", scratch.ensureCapacity(10) ? 1 : 0, 1);
    ck("c665 scratch capacity", (long long)scratch.capacityVertices(), 10);
    ck("c665 scratch equal buffers", scratch.positions.size()==scratch.normals.size() ? 1 : 0, 1);
    ck("c665 scratch no shrink", scratch.ensureCapacity(4) && scratch.capacityVertices()==10 ? 1 : 0, 1);
    ck("c665 scratch grow more", scratch.ensureCapacity(25) && scratch.capacityVertices()==25 ? 1 : 0, 1);
    ck("c665 scratch overflow refused", scratch.ensureCapacity(std::numeric_limits<std::size_t>::max()) ? 1 : 0, 0);
    ck("c665 scratch overflow keeps capacity", (long long)scratch.capacityVertices(), 25);
    ck("c665 scratch zero ok", scratch.ensureCapacity(0) ? 1 : 0, 1);
    /* FrameGate consumer */
    fp::FrameGate gate;
    ck("c665 gate frame0", (long long)gate.frameIndex, 0);
    gate.setBudget(fp::resolveBudget(1,eb::GovernorTier::Balanced,false,eb::Thermal::None));
    ck("c665 gate budget divisor", gate.budget.flexiStepDivisor, 2);
    ck("c665 gate deferred id1 f0", gate.evaluatePrim(1,{10,0,0},half,one,still,cam,std::nullopt)==Verdict::DeferredCadence ? 1 : 0, 1);
    ck("c665 gate step id2 f0", gate.evaluatePrim(2,{10,0,0},half,one,still,cam,std::nullopt)==Verdict::Step ? 1 : 0, 1);
    ck("c665 gate culled distance", gate.evaluatePrim(2,{60,0,0},half,one,still,cam,std::nullopt)==Verdict::CulledDistance ? 1 : 0, 1);
    ck("c665 gate culled frustum", gate.evaluatePrim(2,{-12,0,0},half,one,windy,cam,false)==Verdict::CulledFrustum ? 1 : 0, 1);
    ck("c665 gate rejected", gate.evaluatePrim(2,{nan,0,0},half,one,still,cam,std::nullopt)==Verdict::RejectedInvalid ? 1 : 0, 1);
    ck("c665 gate frame stepped", (long long)gate.frameStepped, 1);
    ck("c665 gate frame deferred", (long long)gate.frameDeferred, 1);
    ck("c665 gate frame dist", (long long)gate.frameCulledDistance, 1);
    ck("c665 gate frame frustum", (long long)gate.frameCulledFrustum, 1);
    ck("c665 gate frame rejected", (long long)gate.frameRejected, 1);
    ck("c665 gate total evaluated", (long long)gate.totalEvaluated, 5);
    ck("c665 gate total stepped", (long long)gate.totalStepped, 1);
    gate.advanceFrame();
    ck("c665 gate frame1", (long long)gate.frameIndex, 1);
    ck("c665 gate frame counters reset", (long long)(gate.frameStepped+gate.frameDeferred+gate.frameCulledDistance+gate.frameCulledFrustum+gate.frameRejected), 0);
    ck("c665 gate id1 steps f1", gate.evaluatePrim(1,{10,0,0},half,one,still,cam,std::nullopt)==Verdict::Step ? 1 : 0, 1);
    ck("c665 gate totals accumulate", (long long)gate.totalStepped, 2);
    gate.resetTotals();
    ck("c665 gate totals reset", (long long)(gate.totalStepped+gate.totalEvaluated), 0);
    ck("c665 gate scratch independent", gate.scratch.ensureCapacity(7) && gate.scratch.capacityVertices()==7 ? 1 : 0, 1);
    /* wiring pins */
    auto countText665 = [](const std::string& text, const char* needle) { int n=0; std::size_t pos=0; while ((pos=text.find(needle,pos))!=std::string::npos) { n++; pos+=std::strlen(needle); } return n; };
    std::string mainCpp665 = slurp("src/main.cpp");
    ck("c665 cmake lists policy", countText665(slurp("CMakeLists.txt"), "FlexiblePrimStepPolicy.h"), 1);
    ck("c665 stub includes policy", countText665(slurp("tools/linkpoint_base_stub.cpp"), "#include \"linkpoint_linux/FlexiblePrimStepPolicy.h\""), 1);
    ck("c665 main includes policy", countText665(mainCpp665, "#include \"linkpoint_linux/FlexiblePrimStepPolicy.h\""), 1);
    ck("c665 main constructs gate", countText665(mainCpp665, "flexibleprimstep::FrameGate flexiGate"), 0); /* c666 consumer owns gate */
    ck("c665 doc exists", slurp("docs/C665-FLEXIBLE-PRIM-STEP-PARAMETERS.md").empty() ? 0 : 1, 1);
    int64_t v = 0;
    ck("c665 abi cycle rc", lp_c665_flexiprim_constant(1, &v), LP_OK);
    ck("c665 abi cycle", v, 665);
    ck("c665 abi decisions rc", lp_c665_flexiprim_constant(2, &v), LP_OK);
    ck("c665 abi decisions", v, 4);
    ck("c665 abi maxdist rc", lp_c665_flexiprim_constant(3, &v), LP_OK);
    ck("c665 abi maxdist", v, 48);
    ck("c665 abi guard rc", lp_c665_flexiprim_constant(4, &v), LP_OK);
    ck("c665 abi guard", v, 8);
    ck("c665 abi bad", lp_c665_flexiprim_constant(99, &v), LP_INVALID_ARGUMENT);
    ck("c665 abi null", lp_c665_flexiprim_constant(0, nullptr), LP_INVALID_ARGUMENT);
    const char* str = nullptr;
    ck("c665 abi string rc", lp_c665_flexiprim_string(2, &str), LP_OK);
    cks("c665 abi string val", str, "flexi.step");
    ck("c665 abi string bad", lp_c665_flexiprim_string(9, &str), LP_INVALID_ARGUMENT);
    int32_t dd = 0;
    for (int k = 0; k < 4; k++) {
      ck("c665 abi decision rc", lp_c665_flexiprim_decision(k, &dd), LP_OK);
      ck("c665 abi decision", dd, 1); }
    ck("c665 abi decision bad", lp_c665_flexiprim_decision(9, &dd), LP_INVALID_ARGUMENT);
    ck("c665 abi plan all", lp_c665_flexiprim_plan(1,1,1,1,1,1,1,1,1,1,&dd), LP_OK);
    ck("c665 abi plan all val", dd, 1);
    ck("c665 abi plan missing", lp_c665_flexiprim_plan(1,1,1,1,1,1,1,1,1,0,&dd), LP_OK);
    ck("c665 abi plan missing val", dd, 0);
  }


  { /* c666 flexible prim consumer policy */
    namespace fc = linkpoint::flexibleprimconsumer;
    namespace fp = linkpoint::flexibleprimstep;
    using fc::Action;
    ck("c666 cycle", fc::kCycle, 666);
    ck("c666 decisions", fc::kDecisions, 4);
    ck("c666 ok666", fc::flexiblePrimConsumerOk666() ? 1 : 0, 1);
    ck("c666 bytes per stream", (long long)fc::kBytesPerVertexStream, 12);
    /* D1 job plan */
    auto step = fc::planJob(fp::Verdict::Step, 24, false);
    ck("c666 step uploads", step.uploads() ? 1 : 0, 1);
    ck("c666 step action", step.action == Action::DeformAndUpload ? 1 : 0, 1);
    ck("c666 step vertex count", (long long)step.vertexCount, 24);
    ck("c666 step pos bytes", (long long)step.positionBytes, 288);
    ck("c666 step normal bytes", (long long)step.normalBytes, 288);
    ck("c666 step token unset", step.token.valid() ? 1 : 0, 0);
    ck("c666 step one vertex bytes", (long long)fc::planJob(fp::Verdict::Step, 1, false).positionBytes, 12);
    ck("c666 culled dist retain", fc::planJob(fp::Verdict::CulledDistance, 24, true).action == Action::RetainLastPose ? 1 : 0, 1);
    ck("c666 culled dist no pose rest", fc::planJob(fp::Verdict::CulledDistance, 24, false).action == Action::RestPose ? 1 : 0, 1);
    ck("c666 culled frustum retain", fc::planJob(fp::Verdict::CulledFrustum, 24, true).action == Action::RetainLastPose ? 1 : 0, 1);
    ck("c666 deferred retain", fc::planJob(fp::Verdict::DeferredCadence, 24, true).action == Action::RetainLastPose ? 1 : 0, 1);
    ck("c666 deferred no pose rest", fc::planJob(fp::Verdict::DeferredCadence, 24, false).action == Action::RestPose ? 1 : 0, 1);
    ck("c666 rejected rest despite pose", fc::planJob(fp::Verdict::RejectedInvalid, 24, true).action == Action::RestPose ? 1 : 0, 1);
    ck("c666 retain no bytes", (long long)fc::planJob(fp::Verdict::CulledDistance, 24, true).positionBytes, 0);
    ck("c666 empty refused", fc::planJob(fp::Verdict::Step, 0, false).action == Action::RefusedEmpty ? 1 : 0, 1);
    ck("c666 empty culled retains", fc::planJob(fp::Verdict::CulledDistance, 0, true).action == Action::RetainLastPose ? 1 : 0, 1);
    ck("c666 overflow refused", fc::planJob(fp::Verdict::Step, std::numeric_limits<std::size_t>::max(), false).action == Action::RefusedCapacity ? 1 : 0, 1);
    ck("c666 overflow no bytes", (long long)fc::planJob(fp::Verdict::Step, std::numeric_limits<std::size_t>::max(), false).positionBytes, 0);
    /* D2 bounds */
    float pos[] = {-1, 2, 0, 3, -4, 5, 0, 0, -2};
    fc::Bounds b = fc::computeBounds(pos, 3);
    ck("c666 bounds valid", b.valid ? 1 : 0, 1);
    ck("c666 bounds min x", b.minMax[0] == -1 ? 1 : 0, 1);
    ck("c666 bounds min y", b.minMax[1] == -4 ? 1 : 0, 1);
    ck("c666 bounds min z", b.minMax[2] == -2 ? 1 : 0, 1);
    ck("c666 bounds max x", b.minMax[3] == 3 ? 1 : 0, 1);
    ck("c666 bounds max y", b.minMax[4] == 2 ? 1 : 0, 1);
    ck("c666 bounds max z", b.minMax[5] == 5 ? 1 : 0, 1);
    ck("c666 bounds sane", fc::boundsSane(b) ? 1 : 0, 1);
    ck("c666 bounds single", fc::computeBounds(pos, 1).minMax[3] == -1 ? 1 : 0, 1);
    ck("c666 bounds empty invalid", fc::computeBounds(pos, 0).valid ? 1 : 0, 0);
    ck("c666 bounds null invalid", fc::computeBounds(nullptr, 3).valid ? 1 : 0, 0);
    float nanPos[] = {0, 0, std::numeric_limits<float>::quiet_NaN()};
    ck("c666 bounds nan invalid", fc::computeBounds(nanPos, 1).valid ? 1 : 0, 0);
    float infPos[] = {0, std::numeric_limits<float>::infinity(), 0};
    ck("c666 bounds inf invalid", fc::computeBounds(infPos, 1).valid ? 1 : 0, 0);
    fc::Bounds inverted = b; inverted.minMax[0] = 99;
    ck("c666 bounds inverted insane", fc::boundsSane(inverted) ? 1 : 0, 0);
    fc::Bounds invalid{};
    ck("c666 bounds default insane", fc::boundsSane(invalid) ? 1 : 0, 0);
    ck("c666 upload ready", fc::uploadReady(step, b) ? 1 : 0, 1);
    ck("c666 upload not ready invalid bounds", fc::uploadReady(step, invalid) ? 1 : 0, 0);
    ck("c666 upload not ready retain", fc::uploadReady(fc::planJob(fp::Verdict::CulledDistance, 24, true), b) ? 1 : 0, 0);
    /* D3 frame budget */
    fc::FrameBudget budget;
    ck("c666 budget unlimited default", (long long)budget.maxSteppedPerFrame, 0);
    for (int i = 0; i < 50; i++) budget.admit(i, fc::planJob(fp::Verdict::Step, 4, false));
    ck("c666 budget unlimited admits", (long long)budget.steppedThisFrame, 50);
    ck("c666 budget unlimited no defer", (long long)budget.totalDeferred, 0);
    budget.beginFrame();
    ck("c666 budget begin resets", (long long)budget.steppedThisFrame, 0);
    budget.maxSteppedPerFrame = 2;
    auto a1 = budget.admit(10, fc::planJob(fp::Verdict::Step, 4, false));
    auto a2 = budget.admit(11, fc::planJob(fp::Verdict::Step, 4, false));
    auto a3 = budget.admit(12, fc::planJob(fp::Verdict::Step, 4, false));
    ck("c666 budget first admitted", a1.uploads() ? 1 : 0, 1);
    ck("c666 budget second admitted", a2.uploads() ? 1 : 0, 1);
    ck("c666 budget excess deferred", a3.action == Action::DeferredFrameBudget ? 1 : 0, 1);
    ck("c666 budget deferred bytes zero", (long long)(a3.positionBytes + a3.normalBytes), 0);
    ck("c666 budget deferred token invalid", a3.token.valid() ? 1 : 0, 0);
    ck("c666 budget deferred counted frame", (long long)budget.deferredThisFrame, 1);
    ck("c666 budget deferred counted total", (long long)budget.totalDeferred, 1);
    ck("c666 budget pending remembered", budget.isPending(12) ? 1 : 0, 1);
    ck("c666 budget pending not admitted id", budget.isPending(10) ? 1 : 0, 0);
    auto a4 = budget.admit(12, fc::planJob(fp::Verdict::Step, 4, false));
    ck("c666 budget same frame still deferred", a4.action == Action::DeferredFrameBudget ? 1 : 0, 1);
    ck("c666 budget pending no duplicate", (long long)budget.pendingRetry.size(), 1);
    auto retain = budget.admit(13, fc::planJob(fp::Verdict::CulledDistance, 4, true));
    ck("c666 budget retain untouched", retain.action == Action::RetainLastPose ? 1 : 0, 1);
    ck("c666 budget retain consumes none", (long long)budget.steppedThisFrame, 2);
    budget.beginFrame();
    ck("c666 budget deferred frame reset", (long long)budget.deferredThisFrame, 0);
    ck("c666 budget pending survives frame", budget.isPending(12) ? 1 : 0, 1);
    auto a5 = budget.admit(12, fc::planJob(fp::Verdict::Step, 4, false));
    ck("c666 budget pending admitted next", a5.uploads() ? 1 : 0, 1);
    ck("c666 budget pending cleared on admit", budget.isPending(12) ? 1 : 0, 0);
    ck("c666 budget total deferred kept", (long long)budget.totalDeferred, 2);
    /* pending list bounded by cap */
    fc::FrameBudget small; small.maxSteppedPerFrame = 1;
    small.admit(1, fc::planJob(fp::Verdict::Step, 4, false));
    small.admit(2, fc::planJob(fp::Verdict::Step, 4, false));
    small.admit(3, fc::planJob(fp::Verdict::Step, 4, false));
    ck("c666 budget pending bounded", (long long)small.pendingRetry.size(), 1);
    ck("c666 budget pending first kept", small.isPending(2) ? 1 : 0, 1);
    /* D4 consumer lifecycle */
    fc::Consumer consumer;
    fp::Vec3 half{0.5f,0.5f,0.5f}, one{1,1,1}, cam{0,0,0};
    fp::FlexParams still{};
    ck("c666 consumer generation 1", (long long)consumer.generation, 1);
    auto p1 = consumer.planPrim(2, {10,0,0}, half, one, still, cam, std::nullopt, 24, false);
    ck("c666 consumer uploads", p1.uploads() ? 1 : 0, 1);
    ck("c666 consumer token valid", p1.token.valid() ? 1 : 0, 1);
    ck("c666 consumer token generation", (long long)p1.token.generation, 1);
    ck("c666 consumer token sequence", (long long)p1.token.sequence, 1);
    ck("c666 consumer scratch grown", (long long)consumer.gate.scratch.capacityVertices(), 24);
    ck("c666 consumer gate stepped", (long long)consumer.gate.frameStepped, 1);
    auto p2 = consumer.planPrim(4, {10,0,0}, half, one, still, cam, std::nullopt, 8, false);
    ck("c666 consumer second sequence", (long long)p2.token.sequence, 2);
    ck("c666 consumer stale complete refused", consumer.completeUpload(p1.token) ? 1 : 0, 0);
    ck("c666 consumer latest complete", consumer.completeUpload(p2.token) ? 1 : 0, 1);
    ck("c666 consumer complete exactly once", consumer.completeUpload(p2.token) ? 1 : 0, 0);
    ck("c666 consumer invalid token refused", consumer.completeUpload(fc::UploadToken{}) ? 1 : 0, 0);
    auto culled = consumer.planPrim(4, {60,0,0}, half, one, still, cam, std::nullopt, 8, true);
    ck("c666 consumer culled retains", culled.action == Action::RetainLastPose ? 1 : 0, 1);
    ck("c666 consumer culled no token", culled.token.valid() ? 1 : 0, 0);
    float nan = std::numeric_limits<float>::quiet_NaN();
    auto rejected = consumer.planPrim(4, {nan,0,0}, half, one, still, cam, std::nullopt, 8, true);
    ck("c666 consumer rejected rest", rejected.action == Action::RestPose ? 1 : 0, 1);
    auto empty = consumer.planPrim(4, {10,0,0}, half, one, still, cam, std::nullopt, 0, false);
    ck("c666 consumer empty refused", empty.action == Action::RefusedEmpty ? 1 : 0, 1);
    consumer.beginFrame();
    ck("c666 consumer frame advanced", (long long)consumer.gate.frameIndex, 1);
    ck("c666 consumer frame counters reset", (long long)consumer.gate.frameStepped, 0);
    ck("c666 consumer budget reset", (long long)consumer.budget.steppedThisFrame, 0);
    /* budget through consumer */
    consumer.budget.maxSteppedPerFrame = 1;
    auto b1 = consumer.planPrim(2, {10,0,0}, half, one, still, cam, std::nullopt, 8, false);
    auto b2 = consumer.planPrim(4, {10,0,0}, half, one, still, cam, std::nullopt, 8, false);
    ck("c666 consumer budget first uploads", b1.uploads() ? 1 : 0, 1);
    ck("c666 consumer budget excess deferred", b2.action == Action::DeferredFrameBudget ? 1 : 0, 1);
    ck("c666 consumer budget pending", consumer.budget.isPending(4) ? 1 : 0, 1);
    /* reset */
    consumer.gate.scratch.positions[0] = 7.0f;
    uint64_t totalsBefore = consumer.gate.totalEvaluated;
    uint64_t gen = consumer.resetForRegionChange();
    ck("c666 reset generation bumped", (long long)gen, 2);
    ck("c666 reset pending cleared", consumer.budget.isPending(4) ? 1 : 0, 0);
    ck("c666 reset scratch capacity kept", (long long)consumer.gate.scratch.capacityVertices(), 24);
    ck("c666 reset scratch zeroed", consumer.gate.scratch.positions[0] == 0.0f ? 1 : 0, 1);
    ck("c666 reset totals kept", consumer.gate.totalEvaluated == totalsBefore ? 1 : 0, 1);
    ck("c666 reset stale token refused", consumer.completeUpload(b1.token) ? 1 : 0, 0);
    consumer.budget.maxSteppedPerFrame = 0;
    auto p3 = consumer.planPrim(2, {10,0,0}, half, one, still, cam, std::nullopt, 8, false);
    ck("c666 post-reset token generation", (long long)p3.token.generation, 2);
    ck("c666 post-reset complete", consumer.completeUpload(p3.token) ? 1 : 0, 1);
    /* wiring pins */
    auto countText666 = [](const std::string& text, const char* needle) { int n=0; std::size_t pos=0; while ((pos=text.find(needle,pos))!=std::string::npos) { n++; pos+=std::strlen(needle); } return n; };
    std::string mainCpp666 = slurp("src/main.cpp");
    ck("c666 cmake lists policy", countText666(slurp("CMakeLists.txt"), "FlexiblePrimConsumerPolicy.h"), 1);
    ck("c666 stub includes policy", countText666(slurp("tools/linkpoint_base_stub.cpp"), "#include \"linkpoint_linux/FlexiblePrimConsumerPolicy.h\""), 1);
    ck("c666 main includes policy", countText666(mainCpp666, "#include \"linkpoint_linux/FlexiblePrimConsumerPolicy.h\""), 1);
    ck("c666 main constructs consumer", countText666(mainCpp666, "flexibleprimconsumer::Consumer flexiConsumer"), 1);
    ck("c666 doc exists", slurp("docs/C666-FLEXIBLE-PRIM-CONSUMER-PARAMETERS.md").empty() ? 0 : 1, 1);
    int64_t v = 0;
    ck("c666 abi cycle rc", lp_c666_flexiconsumer_constant(1, &v), LP_OK);
    ck("c666 abi cycle", v, 666);
    ck("c666 abi decisions rc", lp_c666_flexiconsumer_constant(2, &v), LP_OK);
    ck("c666 abi decisions", v, 4);
    ck("c666 abi bytes rc", lp_c666_flexiconsumer_constant(3, &v), LP_OK);
    ck("c666 abi bytes", v, 12);
    ck("c666 abi bad", lp_c666_flexiconsumer_constant(99, &v), LP_INVALID_ARGUMENT);
    ck("c666 abi null", lp_c666_flexiconsumer_constant(0, nullptr), LP_INVALID_ARGUMENT);
    const char* str = nullptr;
    ck("c666 abi string rc", lp_c666_flexiconsumer_string(2, &str), LP_OK);
    cks("c666 abi string val", str, "flexi.consumer");
    ck("c666 abi string bad", lp_c666_flexiconsumer_string(9, &str), LP_INVALID_ARGUMENT);
    int32_t dd = 0;
    for (int k = 0; k < 4; k++) {
      ck("c666 abi decision rc", lp_c666_flexiconsumer_decision(k, &dd), LP_OK);
      ck("c666 abi decision", dd, 1); }
    ck("c666 abi decision bad", lp_c666_flexiconsumer_decision(9, &dd), LP_INVALID_ARGUMENT);
    ck("c666 abi plan all", lp_c666_flexiconsumer_plan(1,1,1,1,1,1,1,1,1,1,&dd), LP_OK);
    ck("c666 abi plan all val", dd, 1);
    ck("c666 abi plan missing", lp_c666_flexiconsumer_plan(1,1,1,1,1,1,1,1,1,0,&dd), LP_OK);
    ck("c666 abi plan missing val", dd, 0);
  }


  { /* c667 UI audio cue policy */
    namespace ua = linkpoint::uiaudiocue;
    using ua::Cue;
    ck("c667 cycle", ua::kCycle, 667);
    ck("c667 decisions", ua::kDecisions, 4);
    ck("c667 cue kinds", ua::kCueKinds, 7);
    ck("c667 ok667", ua::uiAudioCueOk667() ? 1 : 0, 1);
    /* D1 semantic cues + toggle direction */
    ck("c667 none inaudible", ua::isAudible(Cue::None) ? 1 : 0, 0);
    ck("c667 tap audible", ua::isAudible(Cue::ButtonTap) ? 1 : 0, 1);
    ck("c667 close audible", ua::isAudible(Cue::DrawerClose) ? 1 : 0, 1);
    cks("c667 name none", ua::cueName(Cue::None), "none");
    cks("c667 name tap", ua::cueName(Cue::ButtonTap), "button_tap");
    cks("c667 name tick", ua::cueName(Cue::SelectionTick), "selection_tick");
    cks("c667 name tab", ua::cueName(Cue::TabSwitch), "tab_switch");
    cks("c667 name on", ua::cueName(Cue::ToggleOn), "toggle_on");
    cks("c667 name off", ua::cueName(Cue::ToggleOff), "toggle_off");
    cks("c667 name open", ua::cueName(Cue::DrawerOpen), "drawer_open");
    cks("c667 name close", ua::cueName(Cue::DrawerClose), "drawer_close");
    ck("c667 toggle on rises", ua::toggleCue(true) == Cue::ToggleOn ? 1 : 0, 1);
    ck("c667 toggle off falls", ua::toggleCue(false) == Cue::ToggleOff ? 1 : 0, 1);
    ck("c667 inverted on falls", ua::toggleCue(true, true) == Cue::ToggleOff ? 1 : 0, 1);
    ck("c667 inverted off rises", ua::toggleCue(false, true) == Cue::ToggleOn ? 1 : 0, 1);
    ck("c667 mute falls", ua::muteCue(true) == Cue::ToggleOff ? 1 : 0, 1);
    ck("c667 unmute rises", ua::muteCue(false) == Cue::ToggleOn ? 1 : 0, 1);
    ck("c667 bell tap", ua::buttonTapCue() == Cue::ButtonTap ? 1 : 0, 1);
    /* D2 exactly-once surface cues */
    ck("c667 close affordance semantic", ua::closeAffordanceCue() == Cue::DrawerClose ? 1 : 0, 1);
    ck("c667 close affordance not tap", ua::closeAffordanceCue() == Cue::ButtonTap ? 1 : 0, 0);
    ck("c667 open affordance semantic", ua::openAffordanceCue() == Cue::DrawerOpen ? 1 : 0, 1);
    ua::SurfaceCueGate gate;
    ck("c667 gate starts closed", gate.isOpen() ? 1 : 0, 0);
    auto closeClosed = gate.planClose();
    ck("c667 close closed silent", closeClosed.cue == Cue::None ? 1 : 0, 1);
    ck("c667 close closed no transition", closeClosed.transitioned ? 1 : 0, 0);
    auto opened = gate.planOpen();
    ck("c667 open cue", opened.cue == Cue::DrawerOpen ? 1 : 0, 1);
    ck("c667 open transitioned", opened.transitioned ? 1 : 0, 1);
    ck("c667 gate open", gate.isOpen() ? 1 : 0, 1);
    auto openAgain = gate.planOpen();
    ck("c667 duplicate open silent", openAgain.cue == Cue::None ? 1 : 0, 1);
    ck("c667 duplicate open no transition", openAgain.transitioned ? 1 : 0, 0);
    auto closed = gate.planClose();
    ck("c667 close cue exactly drawer", closed.cue == Cue::DrawerClose ? 1 : 0, 1);
    ck("c667 close transitioned", closed.transitioned ? 1 : 0, 1);
    ck("c667 gate closed", gate.isOpen() ? 1 : 0, 0);
    ck("c667 duplicate close silent", gate.planClose().cue == Cue::None ? 1 : 0, 1);
    gate.planOpen();
    gate.reset();
    ck("c667 reset closes", gate.isOpen() ? 1 : 0, 0);
    ck("c667 reset then close silent", gate.planClose().cue == Cue::None ? 1 : 0, 1);
    ck("c667 reset then open cues", gate.planOpen().cue == Cue::DrawerOpen ? 1 : 0, 1);
    /* three surfaces independent (quickprefs/phototools/places) */
    ua::SurfaceCueGate g1, g2, g3;
    g1.planOpen(); g2.planOpen(); g3.planOpen();
    ck("c667 surface1 close", g1.planClose().cue == Cue::DrawerClose ? 1 : 0, 1);
    ck("c667 surface2 still open", g2.isOpen() ? 1 : 0, 1);
    ck("c667 surface3 close", g3.planClose().cue == Cue::DrawerClose ? 1 : 0, 1);
    ck("c667 surface2 close", g2.planClose().cue == Cue::DrawerClose ? 1 : 0, 1);
    /* D3 selection only on change */
    auto fSame = ua::planSelection(ua::SelectionKind::Filter, 0, 0);
    ck("c667 filter reselect silent", fSame.cue == Cue::None ? 1 : 0, 1);
    ck("c667 filter reselect unchanged", fSame.changed ? 1 : 0, 0);
    ck("c667 filter reselect delivers", fSame.deliverAction ? 1 : 0, 1);
    auto fNext = ua::planSelection(ua::SelectionKind::Filter, 0, 1);
    ck("c667 filter change ticks", fNext.cue == Cue::SelectionTick ? 1 : 0, 1);
    ck("c667 filter change changed", fNext.changed ? 1 : 0, 1);
    ck("c667 filter change delivers", fNext.deliverAction ? 1 : 0, 1);
    ck("c667 filter back ticks", ua::planSelection(ua::SelectionKind::Filter, 1, 0).cue == Cue::SelectionTick ? 1 : 0, 1);
    ck("c667 filter far ticks", ua::planSelection(ua::SelectionKind::Filter, 0, 2).cue == Cue::SelectionTick ? 1 : 0, 1);
    auto tSame = ua::planSelection(ua::SelectionKind::Tab, 1, 1);
    ck("c667 tab reselect silent", tSame.cue == Cue::None ? 1 : 0, 1);
    ck("c667 tab reselect unchanged", tSame.changed ? 1 : 0, 0);
    ck("c667 tab reselect delivers", tSame.deliverAction ? 1 : 0, 1);
    auto tNext = ua::planSelection(ua::SelectionKind::Tab, 0, 1);
    ck("c667 tab change switches", tNext.cue == Cue::TabSwitch ? 1 : 0, 1);
    ck("c667 tab change changed", tNext.changed ? 1 : 0, 1);
    ck("c667 tab negative ids", ua::planSelection(ua::SelectionKind::Tab, -1, 0).cue == Cue::TabSwitch ? 1 : 0, 1);
    /* D4 settings + performer */
    ua::AudioCueSettings def;
    ck("c667 default unmuted", def.masterMuted ? 1 : 0, 0);
    ck("c667 default ui on", def.uiSoundsOn ? 1 : 0, 1);
    ck("c667 default interaction on", def.uiInteractionSoundsOn ? 1 : 0, 1);
    ck("c667 default effective", def.effectiveUiOn() ? 1 : 0, 1);
    ck("c667 default switch enabled", def.interactionSwitchEnabled() ? 1 : 0, 1);
    ck("c667 default performer enabled", def.performerEnabled() ? 1 : 0, 1);
    ua::AudioCueSettings noUi = def; noUi.uiSoundsOn = false;
    ck("c667 ui off ineffective", noUi.effectiveUiOn() ? 1 : 0, 0);
    ck("c667 ui off switch disabled", noUi.interactionSwitchEnabled() ? 1 : 0, 0);
    ck("c667 ui off performer disabled", noUi.performerEnabled() ? 1 : 0, 0);
    ua::AudioCueSettings muted = def; muted.masterMuted = true;
    ck("c667 muted ineffective", muted.effectiveUiOn() ? 1 : 0, 0);
    ck("c667 muted switch disabled", muted.interactionSwitchEnabled() ? 1 : 0, 0);
    ua::AudioCueSettings noInteract = def; noInteract.uiInteractionSoundsOn = false;
    ck("c667 interaction off effective", noInteract.effectiveUiOn() ? 1 : 0, 1);
    ck("c667 interaction off switch enabled", noInteract.interactionSwitchEnabled() ? 1 : 0, 1);
    ck("c667 interaction off performer disabled", noInteract.performerEnabled() ? 1 : 0, 0);
    ua::Performer perf;
    ck("c667 perf tap", perf.perform(ua::buttonTapCue()) ? 1 : 0, 1);
    ck("c667 perf counted", (long long)perf.performed, 1);
    ck("c667 perf last tap", perf.lastCue == Cue::ButtonTap ? 1 : 0, 1);
    ck("c667 perf none refused", perf.perform(Cue::None) ? 1 : 0, 0);
    ck("c667 perf none not counted", (long long)perf.performed, 1);
    ck("c667 perf none not suppressed", (long long)perf.suppressed, 0);
    ck("c667 perf dnd on", perf.performToggle(true) ? 1 : 0, 1);
    ck("c667 perf dnd cue on", perf.lastCue == Cue::ToggleOn ? 1 : 0, 1);
    ck("c667 perf dnd off", perf.performToggle(false) ? 1 : 0, 1);
    ck("c667 perf dnd cue off", perf.lastCue == Cue::ToggleOff ? 1 : 0, 1);
    ck("c667 perf zen on", perf.performToggle(true) ? 1 : 0, 1);
    ck("c667 perf count so far", (long long)perf.performed, 4);
    /* mute gate travel */
    ck("c667 mute audible falling", perf.setMasterMuted(true) ? 1 : 0, 1);
    ck("c667 mute cue falling", perf.lastCue == Cue::ToggleOff ? 1 : 0, 1);
    ck("c667 muted tap suppressed", perf.perform(ua::buttonTapCue()) ? 1 : 0, 0);
    ck("c667 suppressed counted", (long long)perf.suppressed, 1);
    ck("c667 muted toggle suppressed", perf.performToggle(true) ? 1 : 0, 0);
    ck("c667 suppressed counted 2", (long long)perf.suppressed, 2);
    ck("c667 unmute audible rising", perf.setMasterMuted(false) ? 1 : 0, 1);
    ck("c667 unmute cue rising", perf.lastCue == Cue::ToggleOn ? 1 : 0, 1);
    ck("c667 tap after unmute", perf.perform(ua::buttonTapCue()) ? 1 : 0, 1);
    /* interaction gate travel */
    ck("c667 interaction off falling", perf.setInteractionSounds(false) ? 1 : 0, 1);
    ck("c667 interaction off cue", perf.lastCue == Cue::ToggleOff ? 1 : 0, 1);
    ck("c667 interaction off tap suppressed", perf.perform(ua::buttonTapCue()) ? 1 : 0, 0);
    ck("c667 interaction on rising", perf.setInteractionSounds(true) ? 1 : 0, 1);
    ck("c667 interaction on cue", perf.lastCue == Cue::ToggleOn ? 1 : 0, 1);
    /* ui sounds gate travel */
    ck("c667 ui off falling", perf.setUiSounds(false) ? 1 : 0, 1);
    ck("c667 ui off switch disabled", perf.settings.interactionSwitchEnabled() ? 1 : 0, 0);
    ck("c667 ui off tap suppressed", perf.perform(ua::buttonTapCue()) ? 1 : 0, 0);
    ck("c667 ui on rising", perf.setUiSounds(true) ? 1 : 0, 1);
    ck("c667 ui on cue", perf.lastCue == Cue::ToggleOn ? 1 : 0, 1);
    /* gate toggle while another gate closed: silent */
    ua::Performer perf2;
    perf2.settings.uiInteractionSoundsOn = false;
    ck("c667 mute while interaction off silent", perf2.setMasterMuted(true) ? 1 : 0, 0);
    ck("c667 mute silent suppressed", (long long)perf2.suppressed, 1);
    ck("c667 unmute while interaction off silent", perf2.setMasterMuted(false) ? 1 : 0, 0);
    ck("c667 interaction on after mute cycle", perf2.setInteractionSounds(true) ? 1 : 0, 1);
    /* wiring pins */
    auto countText667 = [](const std::string& text, const char* needle) { int n=0; std::size_t pos=0; while ((pos=text.find(needle,pos))!=std::string::npos) { n++; pos+=std::strlen(needle); } return n; };
    std::string mainCpp667 = slurp("src/main.cpp");
    ck("c667 cmake lists policy", countText667(slurp("CMakeLists.txt"), "UiAudioCuePolicy.h"), 1);
    ck("c667 stub includes policy", countText667(slurp("tools/linkpoint_base_stub.cpp"), "#include \"linkpoint_linux/UiAudioCuePolicy.h\""), 1);
    ck("c667 main includes policy", countText667(mainCpp667, "#include \"linkpoint_linux/UiAudioCuePolicy.h\""), 1);
    ck("c667 main constructs performer", countText667(mainCpp667, "uiaudiocue::Performer uiCuePerformer"), 0);
    ck("c667 doc exists", slurp("docs/C667-UI-AUDIO-CUE-PARAMETERS.md").empty() ? 0 : 1, 1);
    int64_t v = 0;
    ck("c667 abi cycle rc", lp_c667_uiaudiocue_constant(1, &v), LP_OK);
    ck("c667 abi cycle", v, 667);
    ck("c667 abi decisions rc", lp_c667_uiaudiocue_constant(2, &v), LP_OK);
    ck("c667 abi decisions", v, 4);
    ck("c667 abi kinds rc", lp_c667_uiaudiocue_constant(3, &v), LP_OK);
    ck("c667 abi kinds", v, 7);
    ck("c667 abi bad", lp_c667_uiaudiocue_constant(99, &v), LP_INVALID_ARGUMENT);
    ck("c667 abi null", lp_c667_uiaudiocue_constant(0, nullptr), LP_INVALID_ARGUMENT);
    const char* str = nullptr;
    ck("c667 abi string rc", lp_c667_uiaudiocue_string(2, &str), LP_OK);
    cks("c667 abi string val", str, "ui.audio.cue");
    ck("c667 abi string bad", lp_c667_uiaudiocue_string(9, &str), LP_INVALID_ARGUMENT);
    int32_t dd = 0;
    for (int k = 0; k < 4; k++) {
      ck("c667 abi decision rc", lp_c667_uiaudiocue_decision(k, &dd), LP_OK);
      ck("c667 abi decision", dd, 1); }
    ck("c667 abi decision bad", lp_c667_uiaudiocue_decision(9, &dd), LP_INVALID_ARGUMENT);
    ck("c667 abi plan all", lp_c667_uiaudiocue_plan(1,1,1,1,1,1,1,1,1,1,&dd), LP_OK);
    ck("c667 abi plan all val", dd, 1);
    ck("c667 abi plan missing", lp_c667_uiaudiocue_plan(1,1,1,1,1,1,1,1,1,0,&dd), LP_OK);
    ck("c667 abi plan missing val", dd, 0);
  }

  { /* c668 UI audio cue consumer */
    namespace uac = linkpoint::uiaudiocueconsumer;
    namespace ua = linkpoint::uiaudiocue;
    using ua::Cue;
    ck("c668 cycle", uac::kCycle, 668);
    ck("c668 decisions", uac::kDecisions, 4);
    ck("c668 surfaces", uac::kSurfaces, 2);
    ck("c668 ok668", uac::uiAudioCueConsumerOk668() ? 1 : 0, 1);
    cks("c668 settings key", uac::kSettingsKey, "audio/ui_cues");
    cks("c668 mute action", uac::kMuteActionObjectName, "audio_master_mute");
    cks("c668 ui action", uac::kUiSoundsActionObjectName, "audio_ui_sounds");
    cks("c668 interaction action", uac::kInteractionActionObjectName, "audio_ui_interaction_sounds");
    /* D1 routing */
    ck("c668 world surface", uac::surfaceForObjectName("world_tools_dock") == uac::Surface::WorldTools ? 1 : 0, 1);
    ck("c668 friends surface", uac::surfaceForObjectName("friends_dock") == uac::Surface::Friends ? 1 : 0, 1);
    ck("c668 unknown surface", uac::surfaceForObjectName("chat_dock") == uac::Surface::Unknown ? 1 : 0, 1);
    ck("c668 empty surface unknown", uac::surfaceForObjectName("") == uac::Surface::Unknown ? 1 : 0, 1);
    uac::Consumer cons;
    ck("c668 sink starts unavailable", cons.sink.state() == uac::SinkState::Unavailable ? 1 : 0, 1);
    ck("c668 world starts closed", cons.surfaceOpen(uac::Surface::WorldTools) ? 1 : 0, 0);
    cons.seedSurface(uac::Surface::WorldTools, true);
    cons.seedSurface(uac::Surface::Friends, true);
    ck("c668 seed world open", cons.surfaceOpen(uac::Surface::WorldTools) ? 1 : 0, 1);
    ck("c668 seed friends open", cons.surfaceOpen(uac::Surface::Friends) ? 1 : 0, 1);
    ck("c668 seed silent routed", (long long)cons.routed, 0);
    ck("c668 seed silent unavailable", (long long)cons.unavailable, 0);
    auto closePlan = cons.routeVisibility(uac::Surface::WorldTools, false, uac::Origin::User, false);
    ck("c668 close cue drawer", closePlan.cue == Cue::DrawerClose ? 1 : 0, 1);
    ck("c668 close sink unavailable", closePlan.verdict == uac::RouteVerdict::SinkUnavailable ? 1 : 0, 1);
    ck("c668 close delivers", closePlan.deliverAction ? 1 : 0, 1);
    ck("c668 close not performed", (long long)cons.performer.performed, 0);
    ck("c668 unavailable counted", (long long)cons.unavailable, 1);
    auto dupClose = cons.routeVisibility(uac::Surface::WorldTools, false, uac::Origin::User, false);
    ck("c668 duplicate close silent", dupClose.verdict == uac::RouteVerdict::SilentNoChange ? 1 : 0, 1);
    ck("c668 duplicate close no cue", dupClose.cue == Cue::None ? 1 : 0, 1);
    auto churn = cons.routeVisibility(uac::Surface::Friends, false, uac::Origin::User, true);
    ck("c668 tab churn silent", churn.verdict == uac::RouteVerdict::SilentNoChange ? 1 : 0, 1);
    ck("c668 churn keeps friends open", cons.surfaceOpen(uac::Surface::Friends) ? 1 : 0, 1);
    auto prog = cons.routeVisibility(uac::Surface::WorldTools, true, uac::Origin::Restore, false);
    ck("c668 restore silent", prog.verdict == uac::RouteVerdict::SilentProgrammatic ? 1 : 0, 1);
    ck("c668 restore syncs open", cons.surfaceOpen(uac::Surface::WorldTools) ? 1 : 0, 1);
    auto unknownPlan = cons.routeVisibility(uac::Surface::Unknown, false, uac::Origin::User, false);
    ck("c668 unknown verdict", unknownPlan.verdict == uac::RouteVerdict::UnknownSurface ? 1 : 0, 1);
    ck("c668 unknown delivers", unknownPlan.deliverAction ? 1 : 0, 1);
    auto actionPlan = cons.routeSurfaceAction();
    ck("c668 surface action tap suppressed", actionPlan.tapSuppressed ? 1 : 0, 1);
    ck("c668 surface action no cue", actionPlan.cue == Cue::None ? 1 : 0, 1);
    ck("c668 surface action delivers", actionPlan.deliverAction ? 1 : 0, 1);
    auto tapPlan = cons.routePlainAction();
    ck("c668 plain tap cue", tapPlan.cue == Cue::ButtonTap ? 1 : 0, 1);
    ck("c668 plain tap unavailable", tapPlan.verdict == uac::RouteVerdict::SinkUnavailable ? 1 : 0, 1);
    ck("c668 toggle on cue", cons.routeToggle(true, false).cue == Cue::ToggleOn ? 1 : 0, 1);
    ck("c668 toggle inverted cue", cons.routeToggle(true, true).cue == Cue::ToggleOff ? 1 : 0, 1);
    /* selection memory */
    cons.seedSelection(ua::SelectionKind::Tab, 0);
    ck("c668 tab reselect silent", cons.routeSelection(ua::SelectionKind::Tab, 0, uac::Origin::User).verdict == uac::RouteVerdict::SilentNoChange ? 1 : 0, 1);
    ck("c668 tab change cue", cons.routeSelection(ua::SelectionKind::Tab, 1, uac::Origin::User).cue == Cue::TabSwitch ? 1 : 0, 1);
    ck("c668 tab programmatic silent", cons.routeSelection(ua::SelectionKind::Tab, 2, uac::Origin::Programmatic).verdict == uac::RouteVerdict::SilentProgrammatic ? 1 : 0, 1);
    ck("c668 tab after programmatic reselect", cons.routeSelection(ua::SelectionKind::Tab, 2, uac::Origin::User).cue == Cue::None ? 1 : 0, 1);
    ck("c668 filter first change ticks", cons.routeSelection(ua::SelectionKind::Filter, 3, uac::Origin::User).cue == Cue::SelectionTick ? 1 : 0, 1);
    ck("c668 filter reselect silent", cons.routeSelection(ua::SelectionKind::Filter, 3, uac::Origin::User).cue == Cue::None ? 1 : 0, 1);
    /* D2 persistence */
    ua::AudioCueSettings def;
    cks("c668 encode default", uac::encodeSettings(def).c_str(), "v1:m=0,u=1,i=1");
    ua::AudioCueSettings custom; custom.masterMuted = true; custom.uiSoundsOn = false; custom.uiInteractionSoundsOn = false;
    cks("c668 encode custom", uac::encodeSettings(custom).c_str(), "v1:m=1,u=0,i=0");
    auto decoded = uac::decodeSettings("v1:m=1,u=0,i=1");
    ck("c668 decode ok", decoded.has_value() ? 1 : 0, 1);
    ck("c668 decode muted", decoded && decoded->masterMuted ? 1 : 0, 1);
    ck("c668 decode ui off", decoded && !decoded->uiSoundsOn ? 1 : 0, 1);
    ck("c668 decode interaction on", decoded && decoded->uiInteractionSoundsOn ? 1 : 0, 1);
    ck("c668 decode empty refused", uac::decodeSettings("").has_value() ? 1 : 0, 0);
    ck("c668 decode bad bit refused", uac::decodeSettings("v1:m=2,u=1,i=1").has_value() ? 1 : 0, 0);
    ck("c668 decode v2 refused", uac::decodeSettings("v2:m=0,u=1,i=1").has_value() ? 1 : 0, 0);
    ck("c668 decode trailing refused", uac::decodeSettings("v1:m=0,u=1,i=1x").has_value() ? 1 : 0, 0);
    ck("c668 decode reordered refused", uac::decodeSettings("v1:u=1,m=0,i=1").has_value() ? 1 : 0, 0);
    ck("c668 round trip", uac::decodeSettings(uac::encodeSettings(custom)).has_value() ? 1 : 0, 1);
    /* D3 sink */
    cks("c668 resource tap", uac::cueResourceName(Cue::ButtonTap), ":/linkpoint/ui/button_tap.wav");
    cks("c668 resource close", uac::cueResourceName(Cue::DrawerClose), ":/linkpoint/ui/drawer_close.wav");
    cks("c668 resource none empty", uac::cueResourceName(Cue::None), "");
    uac::Consumer ready;
    auto gen = ready.sink.beginLoad();
    ck("c668 sink loading", ready.sink.state() == uac::SinkState::Loading ? 1 : 0, 1);
    ck("c668 stale ready refused", ready.sink.markReady(gen + 9) ? 1 : 0, 0);
    ck("c668 ready accepted", ready.sink.markReady(gen) ? 1 : 0, 1);
    ck("c668 double ready refused", ready.sink.markReady(gen) ? 1 : 0, 0);
    auto routedTap = ready.routePlainAction();
    ck("c668 routed verdict", routedTap.verdict == uac::RouteVerdict::CueRouted ? 1 : 0, 1);
    ck("c668 routed counted", (long long)ready.routed, 1);
    ck("c668 performed counted", (long long)ready.performer.performed, 1);
    ck("c668 tap playing", ready.sink.isPlaying(Cue::ButtonTap) ? 1 : 0, 1);
    ready.routePlainAction();
    ck("c668 retrigger restart counted", (long long)ready.sink.restarts(), 1);
    ready.routeToggle(true, false);
    ck("c668 overlap other cue", ready.sink.isPlaying(Cue::ToggleOn) ? 1 : 0, 1);
    ready.sink.finish(Cue::ButtonTap);
    ck("c668 finish clears", ready.sink.isPlaying(Cue::ButtonTap) ? 1 : 0, 0);
    ck("c668 finish keeps other", ready.sink.isPlaying(Cue::ToggleOn) ? 1 : 0, 1);
    ready.sink.markUnavailable();
    ck("c668 unavailable clears playing", ready.sink.isPlaying(Cue::ToggleOn) ? 1 : 0, 0);
    ck("c668 start unavailable refused", ready.sink.start(Cue::ButtonTap) ? 1 : 0, 0);
    /* D4 settings gate travel + suppression */
    uac::Consumer gated;
    auto mutePlan = gated.setMasterMuted(true);
    ck("c668 mute cue falling", mutePlan.cue == Cue::ToggleOff ? 1 : 0, 1);
    ck("c668 mute travel unavailable", mutePlan.verdict == uac::RouteVerdict::SinkUnavailable ? 1 : 0, 1);
    ck("c668 muted state", gated.performer.settings.masterMuted ? 1 : 0, 1);
    ck("c668 muted interaction disabled", gated.interactionSwitchEnabled() ? 1 : 0, 0);
    auto suppressedTap = gated.routePlainAction();
    ck("c668 muted tap suppressed verdict", suppressedTap.verdict == uac::RouteVerdict::SuppressedBySettings ? 1 : 0, 1);
    ck("c668 suppressed counted", (long long)gated.performer.suppressed, 1);
    auto unmutePlan = gated.setMasterMuted(false);
    ck("c668 unmute cue rising", unmutePlan.cue == Cue::ToggleOn ? 1 : 0, 1);
    ck("c668 unmute travel unavailable", unmutePlan.verdict == uac::RouteVerdict::SinkUnavailable ? 1 : 0, 1);
    ck("c668 interaction enabled again", gated.interactionSwitchEnabled() ? 1 : 0, 1);
    gated.performer.settings.uiInteractionSoundsOn = false;
    auto silentMute = gated.setMasterMuted(true);
    ck("c668 mute while interaction off suppressed", silentMute.verdict == uac::RouteVerdict::SuppressedBySettings ? 1 : 0, 1);
    ck("c668 silent mute suppression counted", (long long)gated.performer.suppressed, 2);
    ck("c668 ui off travel", gated.setUiSounds(false).cue == Cue::ToggleOff ? 1 : 0, 1);
    /* teardown */
    uac::Consumer torn;
    torn.seedSurface(uac::Surface::Friends, true);
    torn.seedSelection(ua::SelectionKind::Tab, 1);
    torn.teardown();
    ck("c668 teardown closes gate", torn.surfaceOpen(uac::Surface::Friends) ? 1 : 0, 0);
    ck("c668 teardown sink unavailable", torn.sink.state() == uac::SinkState::Unavailable ? 1 : 0, 1);
    ck("c668 teardown close silent", torn.routeVisibility(uac::Surface::Friends, false, uac::Origin::User, false).cue == Cue::None ? 1 : 0, 1);
    /* wiring pins */
    auto countText668 = [](const std::string& text, const char* needle) { int n=0; std::size_t pos=0; while ((pos=text.find(needle,pos))!=std::string::npos) { n++; pos+=std::strlen(needle); } return n; };
    std::string mainCpp668 = slurp("src/main.cpp");
    ck("c668 cmake lists policy", countText668(slurp("CMakeLists.txt"), "UiAudioCueConsumerPolicy.h"), 1);
    ck("c668 stub includes policy", countText668(slurp("tools/linkpoint_base_stub.cpp"), "#include \"linkpoint_linux/UiAudioCueConsumerPolicy.h\""), 1);
    ck("c668 main includes policy", countText668(mainCpp668, "#include \"linkpoint_linux/UiAudioCueConsumerPolicy.h\""), 1);
    ck("c668 main constructs consumer", countText668(mainCpp668, "uav::VolumeConsumer uiCueConsumer"), 1);
    ck("c668 main restores settings", countText668(mainCpp668, "uac::decodeSettings"), 1);
    ck("c668 main persists settings", countText668(mainCpp668, "uac::encodeSettings"), 1);
    ck("c668 main wires dock visibility", countText668(mainCpp668, "uiCueConsumer.routeVisibility"), 1);
    ck("c668 main tap suppressed action", countText668(mainCpp668, "routeSurfaceAction"), 1);
    ck("c668 main language tap", countText668(mainCpp668, "routePlainAction"), 1);
    ck("c668 main mute action", countText668(mainCpp668, "kMuteActionObjectName"), 1);
    ck("c668 main interaction projection", countText668(mainCpp668, "interactionSwitchEnabled()"), 1);
    ck("c668 doc exists", slurp("docs/C668-UI-AUDIO-CUE-CONSUMER-PARAMETERS.md").empty() ? 0 : 1, 1);
    int64_t v = 0;
    ck("c668 abi cycle rc", lp_c668_uiaudiocueconsumer_constant(1, &v), LP_OK);
    ck("c668 abi cycle", v, 668);
    ck("c668 abi decisions rc", lp_c668_uiaudiocueconsumer_constant(2, &v), LP_OK);
    ck("c668 abi decisions", v, 4);
    ck("c668 abi surfaces rc", lp_c668_uiaudiocueconsumer_constant(3, &v), LP_OK);
    ck("c668 abi surfaces", v, 2);
    ck("c668 abi bad", lp_c668_uiaudiocueconsumer_constant(99, &v), LP_INVALID_ARGUMENT);
    ck("c668 abi null", lp_c668_uiaudiocueconsumer_constant(0, nullptr), LP_INVALID_ARGUMENT);
    const char* str = nullptr;
    ck("c668 abi string rc", lp_c668_uiaudiocueconsumer_string(2, &str), LP_OK);
    cks("c668 abi string val", str, "audio/ui_cues");
    ck("c668 abi string bad", lp_c668_uiaudiocueconsumer_string(9, &str), LP_INVALID_ARGUMENT);
    int32_t dd = 0;
    for (int k = 0; k < 4; k++) {
      ck("c668 abi decision rc", lp_c668_uiaudiocueconsumer_decision(k, &dd), LP_OK);
      ck("c668 abi decision", dd, 1); }
    ck("c668 abi decision bad", lp_c668_uiaudiocueconsumer_decision(9, &dd), LP_INVALID_ARGUMENT);
    ck("c668 abi plan all", lp_c668_uiaudiocueconsumer_plan(1,1,1,1,1,1,1,1,1,1,&dd), LP_OK);
    ck("c668 abi plan all val", dd, 1);
    ck("c668 abi plan missing", lp_c668_uiaudiocueconsumer_plan(1,1,1,1,1,1,1,1,1,0,&dd), LP_OK);
    ck("c668 abi plan missing val", dd, 0);
  }


  { /* c669 group snooze consumer */
    namespace gsc = linkpoint::groupsnoozeconsumer;
    const std::string grp = "11111111-2222-3333-4444-555555555555";
    const std::string grp2 = "aaaaaaaa-bbbb-cccc-dddd-eeeeeeeeeeee";
    ck("c669 cycle", gsc::kCycle, 669);
    ck("c669 decisions", gsc::kDecisions, 4);
    ck("c669 one hour", (long long)gsc::kOneHourMs, 3600000);
    ck("c669 eight hours", (long long)gsc::kEightHoursMs, 28800000);
    ck("c669 ok669", gsc::groupSnoozeConsumerOk669() ? 1 : 0, 1);
    cks("c669 header", gsc::kHeader, "# linkpoint-group-snooze v1");
    ck("c669 id valid", gsc::isGroupId(grp) ? 1 : 0, 1);
    ck("c669 id short refused", gsc::isGroupId("1111") ? 1 : 0, 0);
    ck("c669 id bad dash refused", gsc::isGroupId("111111112222-3333-4444-555555555555") ? 1 : 0, 0);
    ck("c669 id nonhex refused", gsc::isGroupId("gggggggg-2222-3333-4444-555555555555") ? 1 : 0, 0);
    /* D1 bind/load/prune/parse */
    gsc::Consumer cons;
    ck("c669 unbound starts", cons.bound() ? 1 : 0, 0);
    ck("c669 empty grid refused", cons.bindAccount("", "Avatar", "", 1000) ? 1 : 0, 0);
    ck("c669 empty name refused", cons.bindAccount("grid", "", "", 1000) ? 1 : 0, 0);
    std::string persisted = std::string(gsc::kHeader) + "\n" + grp + "=500\n" + grp2 + "=" + std::to_string(gsc::kIndefiniteMs) + "\n";
    ck("c669 bind ok", cons.bindAccount("grid", "Avatar", persisted, 1000) ? 1 : 0, 1);
    ck("c669 bound", cons.bound() ? 1 : 0, 1);
    cks("c669 account name", cons.accountName().c_str(), "Avatar");
    ck("c669 expired pruned at bind", (long long)cons.snoozeCount(), 1);
    ck("c669 indefinite survives", cons.isGroupSnoozed(grp2, 1000) ? 1 : 0, 1);
    ck("c669 expired not snoozed", cons.isGroupSnoozed(grp, 1000) ? 1 : 0, 0);
    auto parsed = gsc::parseSnoozes(std::string(gsc::kHeader) + "\n\n# comment\nnoequals\nbad=123\n" + grp + "=abc\n" + grp + "=2000\n" + grp + "=3000\n");
    ck("c669 parse dup one entry", (long long)parsed.size(), 1);
    ck("c669 parse dup last wins", parsed.empty() ? 0 : (long long)parsed[0].second, 3000);
    ck("c669 parse empty", (long long)gsc::parseSnoozes("").size(), 0);
    ck("c669 parse overflow skipped", (long long)gsc::parseSnoozes(grp + "=99999999999999999999\n").size(), 0);
    cks("c669 serialize sorted", gsc::serializeSnoozes({{grp2, 5}, {grp, 7}}).c_str(),
        (std::string(gsc::kHeader) + "\n" + grp + "=7\n" + grp2 + "=5\n").c_str());
    ck("c669 live before expiry", gsc::isLive(2000, 1999) ? 1 : 0, 1);
    ck("c669 dead at expiry", gsc::isLive(2000, 2000) ? 1 : 0, 0);
    ck("c669 indefinite live", gsc::isLive(gsc::kIndefiniteMs, 999999) ? 1 : 0, 1);
    /* D2 unread suppression */
    auto in1 = cons.ingest(1, grp, false, false, 1000);
    ck("c669 incoming counted", in1.verdict == gsc::IngestVerdict::Counted ? 1 : 0, 1);
    ck("c669 incoming raised", in1.raisedUnread ? 1 : 0, 1);
    ck("c669 raw unread 1", (long long)cons.rawUnread(grp), 1);
    ck("c669 visible unread 1", (long long)cons.visibleUnread(grp, 1000), 1);
    auto snoozedIn = cons.ingest(2, grp2, false, false, 1000);
    ck("c669 snoozed suppressed", snoozedIn.verdict == gsc::IngestVerdict::SuppressedSnoozed ? 1 : 0, 1);
    ck("c669 snoozed still delivered", snoozedIn.deliverToTranscript ? 1 : 0, 1);
    ck("c669 snoozed not raised", snoozedIn.raisedUnread ? 1 : 0, 0);
    ck("c669 snoozed raw 0", (long long)cons.rawUnread(grp2), 0);
    ck("c669 suppressed counted", (long long)cons.suppressedSnoozed, 1);
    ck("c669 outgoing suppressed", cons.ingest(3, grp, true, false, 1000).verdict == gsc::IngestVerdict::SuppressedOutgoing ? 1 : 0, 1);
    ck("c669 history suppressed", cons.ingest(4, grp, false, true, 1000).verdict == gsc::IngestVerdict::SuppressedHistory ? 1 : 0, 1);
    ck("c669 duplicate stale", cons.ingest(4, grp, false, false, 1000).verdict == gsc::IngestVerdict::DuplicateOrStale ? 1 : 0, 1);
    ck("c669 out of order stale", cons.ingest(2, grp, false, false, 1000).verdict == gsc::IngestVerdict::DuplicateOrStale ? 1 : 0, 1);
    ck("c669 stale counted", (long long)cons.stale, 2);
    ck("c669 invalid group ingest", cons.ingest(5, "nope", false, false, 1000).verdict == gsc::IngestVerdict::InvalidGroup ? 1 : 0, 1);
    ck("c669 invalid does not move cursor", cons.ingest(5, grp, false, false, 1000).verdict == gsc::IngestVerdict::Counted ? 1 : 0, 1);
    ck("c669 counted total", (long long)cons.counted, 2);
    ck("c669 raw unread 2", (long long)cons.rawUnread(grp), 2);
    cons.markRead(grp);
    ck("c669 mark read clears", (long long)cons.rawUnread(grp), 0);
    /* visible suppression with existing raw */
    cons.ingest(6, grp, false, false, 1000);
    auto snoozePlan = cons.snooze(grp, gsc::kOneHourMs, 1000);
    ck("c669 visible zero while snoozed", (long long)cons.visibleUnread(grp, 2000), 0);
    ck("c669 raw kept while snoozed", (long long)cons.rawUnread(grp), 1);
    ck("c669 visible back at expiry", (long long)cons.visibleUnread(grp, 1000 + gsc::kOneHourMs), 1);
    /* D3 verbs */
    ck("c669 snooze verdict", snoozePlan.verdict == gsc::SnoozeVerdict::Snoozed ? 1 : 0, 1);
    ck("c669 snooze until", (long long)snoozePlan.untilMs, 1000 + 3600000);
    ck("c669 snooze changed", snoozePlan.changed ? 1 : 0, 1);
    ck("c669 snooze persists bound", snoozePlan.persist ? 1 : 0, 1);
    ck("c669 persist text header", snoozePlan.persistText.rfind(gsc::kHeader, 0) == 0 ? 1 : 0, 1);
    auto resnooze = cons.snooze(grp, gsc::kEightHoursMs, 1000);
    ck("c669 resnooze replaces", (long long)resnooze.untilMs, 1000 + 28800000);
    ck("c669 resnooze no duplicate", (long long)cons.snoozeCount(), 2);
    auto sameSnooze = cons.snooze(grp, gsc::kEightHoursMs, 1000);
    ck("c669 same snooze unchanged", sameSnooze.changed ? 1 : 0, 0);
    ck("c669 same snooze no persist", sameSnooze.persist ? 1 : 0, 0);
    ck("c669 arbitrary duration refused", cons.snooze(grp, 12345, 1000).verdict == gsc::SnoozeVerdict::InvalidDuration ? 1 : 0, 1);
    ck("c669 zero duration refused", cons.snooze(grp, 0, 1000).verdict == gsc::SnoozeVerdict::InvalidDuration ? 1 : 0, 1);
    ck("c669 negative duration refused", cons.snooze(grp, -3600000, 1000).verdict == gsc::SnoozeVerdict::InvalidDuration ? 1 : 0, 1);
    ck("c669 invalid group snooze", cons.snooze("nope", gsc::kOneHourMs, 1000).verdict == gsc::SnoozeVerdict::InvalidGroup ? 1 : 0, 1);
    auto unsnooze = cons.unsnooze(grp);
    ck("c669 unsnooze verdict", unsnooze.verdict == gsc::SnoozeVerdict::Unsnoozed ? 1 : 0, 1);
    ck("c669 unsnooze persists", unsnooze.persist ? 1 : 0, 1);
    ck("c669 unsnooze again noop", cons.unsnooze(grp).verdict == gsc::SnoozeVerdict::AlreadyUnsnoozed ? 1 : 0, 1);
    ck("c669 unsnooze noop no persist", cons.unsnooze(grp).persist ? 1 : 0, 0);
    ck("c669 prune drops expired", (long long)cons.pruneExpired(gsc::kIndefiniteMs - 1), 0);
    /* unbound: in-memory only */
    gsc::Consumer unbound;
    auto unboundPlan = unbound.snooze(grp, gsc::kIndefiniteMs, 1000);
    ck("c669 unbound snooze kept", unbound.isGroupSnoozed(grp, 1000) ? 1 : 0, 1);
    ck("c669 unbound never persists", unboundPlan.persist ? 1 : 0, 0);
    /* rebind is fresh load */
    ck("c669 rebind ok", cons.bindAccount("grid", "Other", "", 1000) ? 1 : 0, 1);
    ck("c669 rebind clears snoozes", (long long)cons.snoozeCount(), 0);
    ck("c669 rebind clears unread", (long long)cons.rawUnread(grp), 0);
    ck("c669 rebind resets cursor", cons.ingest(1, grp, false, false, 1000).verdict == gsc::IngestVerdict::Counted ? 1 : 0, 1);
    /* teardown */
    cons.teardown();
    ck("c669 teardown unbinds", cons.bound() ? 1 : 0, 0);
    ck("c669 teardown clears unread", (long long)cons.rawUnread(grp), 0);
    /* wiring pins */
    auto countText669 = [](const std::string& text, const char* needle) { int n=0; std::size_t pos=0; while ((pos=text.find(needle,pos))!=std::string::npos) { n++; pos+=std::strlen(needle); } return n; };
    std::string mainCpp669 = slurp("src/main.cpp");
    ck("c669 cmake lists policy", countText669(slurp("CMakeLists.txt"), "GroupSnoozeConsumerPolicy.h"), 1);
    ck("c669 stub includes policy", countText669(slurp("tools/linkpoint_base_stub.cpp"), "#include \"linkpoint_linux/GroupSnoozeConsumerPolicy.h\""), 1);
    ck("c669 main includes policy", countText669(mainCpp669, "#include \"linkpoint_linux/GroupSnoozeConsumerPolicy.h\""), 1);
    ck("c669 main constructs consumer", countText669(mainCpp669, "gsl::Lifecycle groupSnoozeLifecycle"), 1);
    ck("c669 doc exists", slurp("docs/C669-GROUP-SNOOZE-CONSUMER-PARAMETERS.md").empty() ? 0 : 1, 1);
    int64_t v = 0;
    ck("c669 abi cycle rc", lp_c669_groupsnoozeconsumer_constant(1, &v), LP_OK);
    ck("c669 abi cycle", v, 669);
    ck("c669 abi decisions rc", lp_c669_groupsnoozeconsumer_constant(2, &v), LP_OK);
    ck("c669 abi decisions", v, 4);
    ck("c669 abi hour rc", lp_c669_groupsnoozeconsumer_constant(3, &v), LP_OK);
    ck("c669 abi hour", v, 3600000);
    ck("c669 abi bad", lp_c669_groupsnoozeconsumer_constant(99, &v), LP_INVALID_ARGUMENT);
    ck("c669 abi null", lp_c669_groupsnoozeconsumer_constant(0, nullptr), LP_INVALID_ARGUMENT);
    const char* str = nullptr;
    ck("c669 abi string rc", lp_c669_groupsnoozeconsumer_string(2, &str), LP_OK);
    cks("c669 abi string val", str, "# linkpoint-group-snooze v1");
    ck("c669 abi string bad", lp_c669_groupsnoozeconsumer_string(9, &str), LP_INVALID_ARGUMENT);
    int32_t dd = 0;
    for (int k = 0; k < 4; k++) {
      ck("c669 abi decision rc", lp_c669_groupsnoozeconsumer_decision(k, &dd), LP_OK);
      ck("c669 abi decision", dd, 1); }
    ck("c669 abi decision bad", lp_c669_groupsnoozeconsumer_decision(9, &dd), LP_INVALID_ARGUMENT);
    ck("c669 abi plan all", lp_c669_groupsnoozeconsumer_plan(1,1,1,1,1,1,1,1,1,1,&dd), LP_OK);
    ck("c669 abi plan all val", dd, 1);
    ck("c669 abi plan missing", lp_c669_groupsnoozeconsumer_plan(1,1,1,1,1,1,1,1,1,0,&dd), LP_OK);
    ck("c669 abi plan missing val", dd, 0);
  }


  { /* c670 group snooze lifecycle */
    namespace gsl = linkpoint::groupsnoozelifecycle;
    namespace gsc2 = linkpoint::groupsnoozeconsumer;
    namespace ua2 = linkpoint::uiaudiocue;
    const std::string grp = "11111111-2222-3333-4444-555555555555";
    const std::string grp2 = "aaaaaaaa-bbbb-cccc-dddd-eeeeeeeeeeee";
    const std::string grp3 = "12345678-1234-1234-1234-123456789abc";
    ck("c670 cycle", gsl::kCycle, 670);
    ck("c670 decisions", gsl::kDecisions, 4);
    ck("c670 max wake delay", (long long)gsl::kMaxWakeDelayMs, 3600000);
    ck("c670 retry base", (long long)gsl::kRetryBaseDelayMs, 1000);
    ck("c670 retry max", (long long)gsl::kRetryMaxDelayMs, 60000);
    ck("c670 ok670", gsl::groupSnoozeLifecycleOk670() ? 1 : 0, 1);
    cks("c670 menu object", gsl::kMenuObjectName, "group_snooze_menu");
    cks("c670 unsnooze object", gsl::kUnsnoozeObjectName, "group_snooze_unsnooze_action");
    /* D1 expiry tick */
    gsl::Lifecycle life;
    ck("c670 bind", life.consumer.bindAccount("grid", "Avatar", "", 1000) ? 1 : 0, 1);
    life.consumer.ingest(1, grp, false, false, 1000);
    life.consumer.ingest(2, grp, false, false, 1000);
    life.consumer.ingest(3, grp2, false, false, 1000);
    auto snooze1 = life.snooze(grp, gsc2::kOneHourMs, 1000);
    ck("c670 snooze queues persist", life.writer.pending() ? 1 : 0, 1);
    ck("c670 snooze persist plan", snooze1.persist ? 1 : 0, 1);
    life.snooze(grp2, gsc2::kEightHoursMs, 1000);
    life.snooze(grp3, gsc2::kIndefiniteMs, 1000);
    auto early = life.tick(2000);
    ck("c670 early nothing expired", early.verdict == gsl::TickVerdict::NothingExpired ? 1 : 0, 1);
    ck("c670 early no cue", early.cue == ua2::Cue::None ? 1 : 0, 1);
    ck("c670 early has wake", early.hasWake ? 1 : 0, 1);
    ck("c670 early wake is earliest", (long long)early.nextWakeMs, 1000 + 3600000);
    ck("c670 wake delay exact under cap", (long long)early.wakeDelayMs, 3599000);
    auto atExpiry = life.tick(1000 + gsc2::kOneHourMs);
    ck("c670 expiry verdict", atExpiry.verdict == gsl::TickVerdict::Expired ? 1 : 0, 1);
    ck("c670 expiry one group", (long long)atExpiry.expiredGroups.size(), 1);
    cks("c670 expiry group id", atExpiry.expiredGroups.empty() ? "" : atExpiry.expiredGroups[0].c_str(), grp.c_str());
    ck("c670 resurfaced unread", (long long)atExpiry.resurfacedUnread, 2);
    ck("c670 resurfaced groups", (long long)atExpiry.groupsWithResurfaced, 1);
    ck("c670 resurface cue toggle on", atExpiry.cue == ua2::Cue::ToggleOn ? 1 : 0, 1);
    ck("c670 expiry persists bound", atExpiry.persist ? 1 : 0, 1);
    ck("c670 expiry persist drops group", atExpiry.persistText.find(grp) == std::string::npos ? 1 : 0, 1);
    ck("c670 expiry persist keeps others", atExpiry.persistText.find(grp2) != std::string::npos ? 1 : 0, 1);
    ck("c670 next wake eight hour", (long long)atExpiry.nextWakeMs, 1000 + 28800000);
    ck("c670 pruned from consumer", life.consumer.isGroupSnoozed(grp, 1000 + gsc2::kOneHourMs) ? 1 : 0, 0);
    ck("c670 visible resurfaced", (long long)life.consumer.visibleUnread(grp, 1000 + gsc2::kOneHourMs), 2);
    auto again = life.tick(1000 + gsc2::kOneHourMs);
    ck("c670 second tick nothing", again.verdict == gsl::TickVerdict::NothingExpired ? 1 : 0, 1);
    ck("c670 second tick no cue", again.cue == ua2::Cue::None ? 1 : 0, 1);
    ck("c670 second tick no persist", again.persist ? 1 : 0, 0);
    auto backwards = life.tick(500);
    ck("c670 backwards verdict", backwards.verdict == gsl::TickVerdict::ClockWentBackwards ? 1 : 0, 1);
    ck("c670 backwards no cue", backwards.cue == ua2::Cue::None ? 1 : 0, 1);
    ck("c670 backwards prunes nothing", (long long)life.consumer.snoozeCount(), 2);
    auto silent = life.tick(1000 + gsc2::kEightHoursMs);
    ck("c670 eight-hour expiry verdict", silent.verdict == gsl::TickVerdict::Expired ? 1 : 0, 1);
    ck("c670 eight-hour resurfaced raw kept", (long long)silent.resurfacedUnread, 1);
    life.consumer.markRead(grp3);
    auto indefTick = life.tick(1000 + gsc2::kEightHoursMs + 999999);
    ck("c670 indefinite never expires", indefTick.verdict == gsl::TickVerdict::NothingExpired ? 1 : 0, 1);
    ck("c670 indefinite no wake", indefTick.hasWake ? 1 : 0, 0);
    ck("c670 expired total", (long long)life.expiredTotal, 2);
    ck("c670 cues raised", (long long)life.cuesRaised, 2);
    /* unbound expiry: prunes, never persists */
    gsl::Lifecycle unbound;
    unbound.snooze(grp, gsc2::kOneHourMs, 1000);
    auto unboundTick = unbound.tick(1000 + gsc2::kOneHourMs);
    ck("c670 unbound expiry prunes", unboundTick.verdict == gsl::TickVerdict::Expired ? 1 : 0, 1);
    ck("c670 unbound expiry no persist", unboundTick.persist ? 1 : 0, 0);
    ck("c670 unbound writer empty", unbound.writer.pending() ? 1 : 0, 0);
    /* D2 menu projection */
    gsl::Lifecycle menu;
    auto unboundMenu = gsl::menuPlan(menu.consumer, grp, 1000);
    ck("c670 menu unbound snooze disabled", unboundMenu.snoozeItemsEnabled ? 1 : 0, 0);
    ck("c670 menu unbound unsnooze disabled", unboundMenu.unsnoozeEnabled ? 1 : 0, 0);
    ck("c670 menu not snoozed bucket", unboundMenu.bucket == gsl::RemainingBucket::NotSnoozed ? 1 : 0, 1);
    cks("c670 menu none key", unboundMenu.statusKey, "group.snooze.status.none");
    menu.consumer.bindAccount("grid", "Avatar", "", 1000);
    auto boundMenu = gsl::menuPlan(menu.consumer, grp, 1000);
    ck("c670 menu bound snooze enabled", boundMenu.snoozeItemsEnabled ? 1 : 0, 1);
    ck("c670 menu bound unsnooze disabled", boundMenu.unsnoozeEnabled ? 1 : 0, 0);
    menu.snooze(grp, gsc2::kOneHourMs, 1000);
    auto hourMenu = gsl::menuPlan(menu.consumer, grp, 1000 + 1800000);
    ck("c670 menu snoozed", hourMenu.snoozed ? 1 : 0, 1);
    ck("c670 menu unsnooze enabled", hourMenu.unsnoozeEnabled ? 1 : 0, 1);
    ck("c670 menu under hour bucket", hourMenu.bucket == gsl::RemainingBucket::UnderHour ? 1 : 0, 1);
    ck("c670 menu remaining honest", (long long)hourMenu.remainingMs, 1800000);
    cks("c670 menu under hour key", hourMenu.statusKey, "group.snooze.status.under_hour");
    menu.snooze(grp, gsc2::kEightHoursMs, 1000);
    ck("c670 menu under eight bucket", gsl::menuPlan(menu.consumer, grp, 2000).bucket == gsl::RemainingBucket::UnderEightHours ? 1 : 0, 1);
    menu.snooze(grp, gsc2::kIndefiniteMs, 1000);
    auto indefMenu = gsl::menuPlan(menu.consumer, grp, 2000);
    ck("c670 menu indefinite bucket", indefMenu.bucket == gsl::RemainingBucket::Indefinite ? 1 : 0, 1);
    cks("c670 menu indefinite key", indefMenu.statusKey, "group.snooze.status.indefinite");
    auto invalidMenu = gsl::menuPlan(menu.consumer, "nope", 2000);
    ck("c670 menu invalid group", invalidMenu.validGroup ? 1 : 0, 0);
    ck("c670 menu invalid disabled", invalidMenu.snoozeItemsEnabled ? 1 : 0, 0);
    gsl::Lifecycle staleMenu;
    staleMenu.consumer.bindAccount("grid", "Avatar", "", 1000);
    staleMenu.snooze(grp, gsc2::kOneHourMs, 1000);
    ck("c670 menu expired unpruned not snoozed", gsl::menuPlan(staleMenu.consumer, grp, 1000 + gsc2::kOneHourMs).snoozed ? 1 : 0, 0);
    /* D3 persist writer */
    cks("c670 file name", gsl::snoozeFileName("grid", "Avatar").c_str(), "linkpoint-group-snooze-grid-Avatar.properties");
    cks("c670 file name sanitised", gsl::snoozeFileName("gr/id", "Av Atar!").c_str(), "linkpoint-group-snooze-gr_id-Av_Atar_.properties");
    ck("c670 file name empty grid refused", gsl::snoozeFileName("", "Avatar").empty() ? 1 : 0, 1);
    ck("c670 file name empty name refused", gsl::snoozeFileName("grid", "").empty() ? 1 : 0, 1);
    gsl::PersistWriter writer;
    ck("c670 writer starts empty", writer.pending() ? 1 : 0, 0);
    ck("c670 writer empty text refused", (long long)writer.queue(""), 0);
    auto gen1 = writer.queue("v1-a");
    ck("c670 writer pending", writer.pending() ? 1 : 0, 1);
    auto write1 = writer.beginWrite();
    ck("c670 write plan writes", write1.write ? 1 : 0, 1);
    cks("c670 write plan text", write1.text.c_str(), "v1-a");
    ck("c670 write temp same dir", write1.tempInSameDirectory ? 1 : 0, 1);
    ck("c670 write fsync rename", write1.fsyncBeforeRename ? 1 : 0, 1);
    auto gen2 = writer.queue("v1-b");
    ck("c670 supersede counted", (long long)writer.superseded, 1);
    ck("c670 stale success ignored", writer.complete(gen1, true) ? 1 : 0, 0);
    ck("c670 stale success keeps pending", writer.pending() ? 1 : 0, 1);
    ck("c670 failure retained", writer.complete(gen2, false) ? 1 : 0, 1);
    ck("c670 failure keeps pending", writer.pending() ? 1 : 0, 1);
    ck("c670 retry count", writer.retryCount(), 1);
    ck("c670 retry delay doubles", (long long)writer.retryDelayMs(), 2000);
    writer.complete(gen2, false);
    ck("c670 retry delay doubles again", (long long)writer.retryDelayMs(), 4000);
    ck("c670 success clears", writer.complete(gen2, true) ? 1 : 0, 1);
    ck("c670 success not pending", writer.pending() ? 1 : 0, 0);
    ck("c670 success resets retries", writer.retryCount(), 0);
    ck("c670 written counted", (long long)writer.written, 1);
    ck("c670 failures counted", (long long)writer.failures, 2);
    ck("c670 complete when empty ignored", writer.complete(gen2, true) ? 1 : 0, 0);
    gsl::PersistWriter backoff;
    auto bgen = backoff.queue("x");
    for (int i = 0; i < 10; i++) backoff.complete(bgen, false);
    ck("c670 retry delay capped", (long long)backoff.retryDelayMs(), 60000);
    /* D4 aggregate verbs + teardown */
    gsl::Lifecycle agg;
    agg.consumer.bindAccount("grid", "Avatar", "", 1000);
    agg.snooze(grp, gsc2::kOneHourMs, 1000);
    ck("c670 agg snooze queued", agg.writer.pending() ? 1 : 0, 1);
    auto aggGen = agg.writer.generation();
    agg.unsnooze(grp);
    ck("c670 agg unsnooze supersedes", agg.writer.generation() > aggGen ? 1 : 0, 1);
    agg.unsnooze(grp);
    ck("c670 agg noop unsnooze no queue", (long long)agg.writer.queued, 2);
    agg.teardown();
    ck("c670 teardown unbinds", agg.consumer.bound() ? 1 : 0, 0);
    ck("c670 teardown clears writer", agg.writer.pending() ? 1 : 0, 0);
    ck("c670 teardown first tick not backwards", agg.tick(10).verdict == gsl::TickVerdict::NothingExpired ? 1 : 0, 1);
    /* wiring pins */
    auto countText670 = [](const std::string& text, const char* needle) { int n=0; std::size_t pos=0; while ((pos=text.find(needle,pos))!=std::string::npos) { n++; pos+=std::strlen(needle); } return n; };
    std::string mainCpp670 = slurp("src/main.cpp");
    ck("c670 cmake lists policy", countText670(slurp("CMakeLists.txt"), "GroupSnoozeLifecyclePolicy.h"), 1);
    ck("c670 stub includes policy", countText670(slurp("tools/linkpoint_base_stub.cpp"), "#include \"linkpoint_linux/GroupSnoozeLifecyclePolicy.h\""), 1);
    ck("c670 main includes policy", countText670(mainCpp670, "#include \"linkpoint_linux/GroupSnoozeLifecyclePolicy.h\""), 1);
    ck("c670 main constructs lifecycle", countText670(mainCpp670, "gsl::Lifecycle groupSnoozeLifecycle"), 1);
    ck("c670 doc exists", slurp("docs/C670-GROUP-SNOOZE-LIFECYCLE-PARAMETERS.md").empty() ? 0 : 1, 1);
    int64_t v = 0;
    ck("c670 abi cycle rc", lp_c670_groupsnoozelifecycle_constant(1, &v), LP_OK);
    ck("c670 abi cycle", v, 670);
    ck("c670 abi decisions rc", lp_c670_groupsnoozelifecycle_constant(2, &v), LP_OK);
    ck("c670 abi decisions", v, 4);
    ck("c670 abi wake rc", lp_c670_groupsnoozelifecycle_constant(3, &v), LP_OK);
    ck("c670 abi wake", v, 3600000);
    ck("c670 abi bad", lp_c670_groupsnoozelifecycle_constant(99, &v), LP_INVALID_ARGUMENT);
    ck("c670 abi null", lp_c670_groupsnoozelifecycle_constant(0, nullptr), LP_INVALID_ARGUMENT);
    const char* str = nullptr;
    ck("c670 abi string rc", lp_c670_groupsnoozelifecycle_string(2, &str), LP_OK);
    cks("c670 abi string val", str, "group_snooze_menu");
    ck("c670 abi string bad", lp_c670_groupsnoozelifecycle_string(9, &str), LP_INVALID_ARGUMENT);
    int32_t dd = 0;
    for (int k = 0; k < 4; k++) {
      ck("c670 abi decision rc", lp_c670_groupsnoozelifecycle_decision(k, &dd), LP_OK);
      ck("c670 abi decision", dd, 1); }
    ck("c670 abi decision bad", lp_c670_groupsnoozelifecycle_decision(9, &dd), LP_INVALID_ARGUMENT);
    ck("c670 abi plan all", lp_c670_groupsnoozelifecycle_plan(1,1,1,1,1,1,1,1,1,1,&dd), LP_OK);
    ck("c670 abi plan all val", dd, 1);
    ck("c670 abi plan missing", lp_c670_groupsnoozelifecycle_plan(1,1,1,1,1,1,1,1,1,0,&dd), LP_OK);
    ck("c670 abi plan missing val", dd, 0);
  }


  { /* c671 UI audio cue volume */
    namespace uav = linkpoint::uiaudiocuevolume;
    namespace uac2 = linkpoint::uiaudiocueconsumer;
    namespace ua3 = linkpoint::uiaudiocue;
    ck("c671 cycle", uav::kCycle, 671);
    ck("c671 decisions", uav::kDecisions, 4);
    ck("c671 default percent", uav::kDefaultPercent, 80);
    ck("c671 step percent", uav::kStepPercent, 5);
    ck("c671 gain max", uav::kGainPermilleMax, 1000);
    ck("c671 ok671", uav::uiAudioCueVolumeOk671() ? 1 : 0, 1);
    cks("c671 slider object", uav::kSliderObjectName, "audio_cue_volume_slider");
    cks("c671 settings key", uav::kVolumeSettingsKey, "audio/ui_cue_volume");
    /* D1 volume model */
    ck("c671 clamp low", uav::clampPercent(-5), 0);
    ck("c671 clamp high", uav::clampPercent(140), 100);
    ck("c671 gain zero", uav::gainPermilleFor(0), 0);
    ck("c671 gain default", uav::gainPermilleFor(80), 800);
    ck("c671 gain full", uav::gainPermilleFor(100), 1000);
    ck("c671 audible zero", uav::audiblePercent(0) ? 1 : 0, 0);
    ck("c671 audible one", uav::audiblePercent(1) ? 1 : 0, 1);
    ck("c671 fraction half", uav::percentFromFraction(0.5).value_or(-1), 50);
    ck("c671 fraction rounds", uav::percentFromFraction(0.666).value_or(-1), 67);
    ck("c671 fraction clamps", uav::percentFromFraction(1.4).value_or(-1), 100);
    ck("c671 fraction nan refused", uav::percentFromFraction(std::numeric_limits<double>::quiet_NaN()).has_value() ? 1 : 0, 0);
    ck("c671 fraction inf refused", uav::percentFromFraction(std::numeric_limits<double>::infinity()).has_value() ? 1 : 0, 0);
    ck("c671 bucket zero", uav::bucketFor(0) == uav::VolumeBucket::Zero ? 1 : 0, 1);
    ck("c671 bucket low edge", uav::bucketFor(33) == uav::VolumeBucket::Low ? 1 : 0, 1);
    ck("c671 bucket medium edge", uav::bucketFor(66) == uav::VolumeBucket::Medium ? 1 : 0, 1);
    ck("c671 bucket high", uav::bucketFor(67) == uav::VolumeBucket::High ? 1 : 0, 1);
    cks("c671 bucket zero key", uav::bucketKey(uav::VolumeBucket::Zero), "audio.cue_volume.zero");
    uav::Volume vol;
    ck("c671 volume starts default", vol.percent(), 80);
    auto setSame = vol.set(80);
    ck("c671 set same unchanged", setSame.changed ? 1 : 0, 0);
    auto setZero = vol.set(0);
    ck("c671 set zero changed", setZero.changed ? 1 : 0, 1);
    ck("c671 set zero inaudible", setZero.audible ? 1 : 0, 0);
    ck("c671 step down clamped", vol.step(-1).percent, 0);
    ck("c671 step up", vol.step(1).percent, 5);
    ck("c671 step zero dir", vol.step(0).changed ? 1 : 0, 0);
    vol.set(98);
    ck("c671 step up clamped", vol.step(1).percent, 100);
    /* D2 persistence */
    cks("c671 encode default", uav::encodeVolume(80).c_str(), "v1:vol=80");
    cks("c671 encode zero", uav::encodeVolume(0).c_str(), "v1:vol=0");
    cks("c671 encode clamped", uav::encodeVolume(140).c_str(), "v1:vol=100");
    ck("c671 decode roundtrip", uav::decodeVolume(uav::encodeVolume(42)).value_or(-1), 42);
    ck("c671 decode zero", uav::decodeVolume("v1:vol=0").value_or(-1), 0);
    ck("c671 decode over refused", uav::decodeVolume("v1:vol=101").has_value() ? 1 : 0, 0);
    ck("c671 decode leading zero refused", uav::decodeVolume("v1:vol=042").has_value() ? 1 : 0, 0);
    ck("c671 decode empty refused", uav::decodeVolume("v1:vol=").has_value() ? 1 : 0, 0);
    ck("c671 decode junk refused", uav::decodeVolume("v1:vol=42x").has_value() ? 1 : 0, 0);
    ck("c671 decode foreign refused", uav::decodeVolume("v1:m=0,u=1,i=1").has_value() ? 1 : 0, 0);
    ck("c671 decode negative refused", uav::decodeVolume("v1:vol=-1").has_value() ? 1 : 0, 0);
    /* D3 gate + preview + regain */
    uav::VolumeConsumer vc;
    ck("c671 aggregate default", vc.percent(), 80);
    ck("c671 gate starts audible", vc.consumer.volumeAudible ? 1 : 0, 1);
    vc.setVolume(0);
    ck("c671 gate synced zero", vc.consumer.volumeAudible ? 1 : 0, 0);
    auto zeroTap = vc.routePlainAction();
    ck("c671 zero tap suppressed by volume", zeroTap.verdict == uac2::RouteVerdict::SuppressedByVolume ? 1 : 0, 1);
    ck("c671 zero tap action delivered", zeroTap.deliverAction ? 1 : 0, 1);
    ck("c671 volume suppressed counted", (long long)vc.consumer.volumeSuppressed, 1);
    ck("c671 zero tap not performed", (long long)vc.consumer.performer.performed, 0);
    ck("c671 zero tap not unavailable", (long long)vc.consumer.unavailable, 0);
    ck("c671 zero is not mute", vc.consumer.performer.settings.masterMuted ? 1 : 0, 0);
    auto zeroMute = vc.setMasterMuted(true);
    ck("c671 mute travel at zero by volume", zeroMute.verdict == uac2::RouteVerdict::SuppressedByVolume ? 1 : 0, 1);
    auto zeroUnmute = vc.setMasterMuted(false);
    ck("c671 unmute does not resurrect zero", zeroUnmute.verdict == uac2::RouteVerdict::SuppressedByVolume ? 1 : 0, 1);
    vc.seedSurface(uac2::Surface::WorldTools, true);
    auto zeroClose = vc.routeVisibility(uac2::Surface::WorldTools, false, uac2::Origin::User, false);
    ck("c671 drawer close at zero by volume", zeroClose.verdict == uac2::RouteVerdict::SuppressedByVolume ? 1 : 0, 1);
    ck("c671 drawer gate still transitioned", vc.consumer.surfaceOpen(uac2::Surface::WorldTools) ? 1 : 0, 0);
    vc.setVolume(80);
    auto loudTap = vc.routePlainAction();
    ck("c671 restored level unavailable not volume", loudTap.verdict == uac2::RouteVerdict::SinkUnavailable ? 1 : 0, 1);
    /* settings suppression outranks volume */
    vc.setVolume(0);
    vc.consumer.performer.settings.masterMuted = true;
    auto bothOff = vc.routePlainAction();
    ck("c671 settings suppression first", bothOff.verdict == uac2::RouteVerdict::SuppressedBySettings ? 1 : 0, 1);
    vc.consumer.performer.settings.masterMuted = false;
    vc.setVolume(80);
    /* drag/commit preview exactly once */
    vc.dragVolume(40);
    vc.dragVolume(60);
    ck("c671 drag no preview", (long long)vc.previewsAttempted, 0);
    ck("c671 drag uncommitted", vc.committedPercent(), 80);
    auto commit = vc.commitVolume();
    ck("c671 commit changed", commit.volume.changed ? 1 : 0, 1);
    ck("c671 commit preview attempted", commit.previewAttempted ? 1 : 0, 1);
    ck("c671 preview is selection tick", commit.preview.cue == ua3::Cue::SelectionTick ? 1 : 0, 1);
    ck("c671 preview unavailable honest", commit.preview.verdict == uac2::RouteVerdict::SinkUnavailable ? 1 : 0, 1);
    ck("c671 commit gain", commit.regain.gainPermille, 600);
    auto recommit = vc.commitVolume();
    ck("c671 recommit silent", recommit.previewAttempted ? 1 : 0, 0);
    vc.dragVolume(90);
    vc.dragVolume(60);
    ck("c671 drag back to commit silent", vc.commitVolume().previewAttempted ? 1 : 0, 0);
    auto step = vc.stepVolume(1);
    ck("c671 step previews once", step.previewAttempted ? 1 : 0, 1);
    ck("c671 step level", vc.percent(), 65);
    vc.setVolume(100);
    ck("c671 step at max silent", vc.stepVolume(1).previewAttempted ? 1 : 0, 0);
    vc.setVolume(0);
    auto zeroCommit = vc.stepVolume(1);
    ck("c671 step from zero previews", zeroCommit.previewAttempted ? 1 : 0, 1);
    /* preview suppressed by settings stays distinct */
    vc.consumer.performer.settings.masterMuted = true;
    auto mutedStep = vc.stepVolume(1);
    ck("c671 muted preview by settings", mutedStep.preview.verdict == uac2::RouteVerdict::SuppressedBySettings ? 1 : 0, 1);
    vc.consumer.performer.settings.masterMuted = false;
    /* regain names playing cues only */
    uav::VolumeConsumer playing;
    auto gen = playing.consumer.sink.beginLoad();
    ck("c671 sink ready", playing.consumer.sink.markReady(gen) ? 1 : 0, 1);
    playing.routePlainAction();
    playing.routeToggle(true, false);
    auto regain = playing.regain();
    ck("c671 regain playing count", (long long)regain.cues.size(), 2);
    ck("c671 regain gain", regain.gainPermille, 800);
    playing.consumer.sink.finish(ua3::Cue::ButtonTap);
    ck("c671 regain drops finished", (long long)playing.regain().cues.size(), 1);
    auto routedPreview = playing.stepVolume(-1);
    ck("c671 preview routed when ready", routedPreview.preview.verdict == uac2::RouteVerdict::CueRouted ? 1 : 0, 1);
    ck("c671 previews routed counted", (long long)playing.previewsRouted, 1);
    /* D4 slider projection + teardown */
    ua3::AudioCueSettings settings;
    auto plan80 = uav::sliderPlan(settings, 80);
    ck("c671 slider enabled", plan80.enabled ? 1 : 0, 1);
    ck("c671 slider value", plan80.value, 80);
    ck("c671 slider preview would sound", plan80.previewWouldSound ? 1 : 0, 1);
    cks("c671 slider high key", plan80.statusKey, "audio.cue_volume.high");
    settings.masterMuted = true;
    auto planMuted = uav::sliderPlan(settings, 80);
    ck("c671 slider enabled while muted", planMuted.enabled ? 1 : 0, 1);
    ck("c671 muted preview would not sound", planMuted.previewWouldSound ? 1 : 0, 0);
    settings.masterMuted = false;
    settings.uiSoundsOn = false;
    ck("c671 slider disabled ui off", uav::sliderPlan(settings, 80).enabled ? 1 : 0, 0);
    settings.uiSoundsOn = true;
    ck("c671 step down disabled at zero", uav::sliderPlan(settings, 0).stepDownEnabled ? 1 : 0, 0);
    ck("c671 step up disabled at max", uav::sliderPlan(settings, 100).stepUpEnabled ? 1 : 0, 0);
    ck("c671 zero preview would not sound", uav::sliderPlan(settings, 0).previewWouldSound ? 1 : 0, 0);
    uav::VolumeConsumer td;
    td.setVolume(55);
    td.dragVolume(20);
    td.teardown();
    ck("c671 teardown abandons drag", td.percent(), 55);
    ck("c671 teardown keeps committed", td.committedPercent(), 55);
    ck("c671 teardown gate audible", td.consumer.volumeAudible ? 1 : 0, 1);
    /* wiring pins */
    auto countText671 = [](const std::string& text, const char* needle) { int n=0; std::size_t pos=0; while ((pos=text.find(needle,pos))!=std::string::npos) { n++; pos+=std::strlen(needle); } return n; };
    std::string mainCpp671 = slurp("src/main.cpp");
    ck("c671 cmake lists policy", countText671(slurp("CMakeLists.txt"), "UiAudioCueVolumePolicy.h"), 1);
    ck("c671 stub includes policy", countText671(slurp("tools/linkpoint_base_stub.cpp"), "#include \"linkpoint_linux/UiAudioCueVolumePolicy.h\""), 1);
    ck("c671 main includes policy", countText671(mainCpp671, "#include \"linkpoint_linux/UiAudioCueVolumePolicy.h\""), 1);
    ck("c671 main constructs volume consumer", countText671(mainCpp671, "uav::VolumeConsumer uiCueConsumer"), 1);
    ck("c671 main slider object", countText671(mainCpp671, "kSliderObjectName"), 1);
    ck("c671 main commits on release", countText671(mainCpp671, "sliderReleased"), 1);
    ck("c671 doc exists", slurp("docs/C671-UI-AUDIO-CUE-VOLUME-PARAMETERS.md").empty() ? 0 : 1, 1);
    int64_t v = 0;
    ck("c671 abi cycle rc", lp_c671_uiaudiocuevolume_constant(1, &v), LP_OK);
    ck("c671 abi cycle", v, 671);
    ck("c671 abi decisions rc", lp_c671_uiaudiocuevolume_constant(2, &v), LP_OK);
    ck("c671 abi decisions", v, 4);
    ck("c671 abi default rc", lp_c671_uiaudiocuevolume_constant(3, &v), LP_OK);
    ck("c671 abi default", v, 80);
    ck("c671 abi bad", lp_c671_uiaudiocuevolume_constant(99, &v), LP_INVALID_ARGUMENT);
    ck("c671 abi null", lp_c671_uiaudiocuevolume_constant(0, nullptr), LP_INVALID_ARGUMENT);
    const char* str = nullptr;
    ck("c671 abi string rc", lp_c671_uiaudiocuevolume_string(2, &str), LP_OK);
    cks("c671 abi string val", str, "audio_cue_volume_slider");
    ck("c671 abi string bad", lp_c671_uiaudiocuevolume_string(9, &str), LP_INVALID_ARGUMENT);
    int32_t dd = 0;
    for (int k = 0; k < 4; k++) {
      ck("c671 abi decision rc", lp_c671_uiaudiocuevolume_decision(k, &dd), LP_OK);
      ck("c671 abi decision", dd, 1); }
    ck("c671 abi decision bad", lp_c671_uiaudiocuevolume_decision(9, &dd), LP_INVALID_ARGUMENT);
    ck("c671 abi plan all", lp_c671_uiaudiocuevolume_plan(1,1,1,1,1,1,1,1,1,1,&dd), LP_OK);
    ck("c671 abi plan all val", dd, 1);
    ck("c671 abi plan missing", lp_c671_uiaudiocuevolume_plan(1,1,1,1,1,1,1,1,1,0,&dd), LP_OK);
    ck("c671 abi plan missing val", dd, 0);
  }

  { /* c672 IK constraint arbitration */
    namespace ika = linkpoint::ikconstraintarbitration;
    const float nan672 = std::numeric_limits<float>::quiet_NaN();
    const float inf672 = std::numeric_limits<float>::infinity();
    ck("c672 cycle", ika::kCycle, 672);
    ck("c672 decisions", ika::kDecisions, 4);
    ck("c672 default priority", ika::kDefaultPriority, 0);
    ck("c672 default sequence", ika::kDefaultSequenceId, 0);
    ck("c672 default track permille", ika::kDefaultTrackWeightPermille, 1000);
    ck("c672 max chain joints", ika::kMaxChainJoints, 4);
    ck("c672 ok672", ika::ikConstraintArbitrationOk672() ? 1 : 0, 1);
    cks("c672 diagnostics object", ika::kDiagnosticsObjectName, "ik_constraint_arbitration_status");
    cks("c672 status key", ika::kStatusTextKey, "avatar.ik_arbitration.status");
    /* D1 metadata + order */
    ika::ApplicationMeta def672;
    ck("c672 meta default priority", def672.priority, 0);
    ck("c672 meta default sequence", def672.sequenceId, 0);
    ck("c672 meta default track", ika::weightPermille(ika::effectiveTrackWeight(def672)), 1000);
    ck("c672 sanitize clamps high", ika::weightPermille(ika::sanitizeWeight(1.4f)), 1000);
    ck("c672 sanitize clamps low", ika::weightPermille(ika::sanitizeWeight(-0.5f)), 0);
    ck("c672 sanitize nan refused", ika::weightPermille(ika::sanitizeWeight(nan672)), 0);
    ck("c672 sanitize inf refused", ika::weightPermille(ika::sanitizeWeight(inf672)), 0);
    ck("c672 permille rounds", ika::weightPermille(0.6666f), 667);
    auto order672 = ika::stableSolveOrder({{2,7,1.0f},{5,3,1.0f},{5,9,1.0f},{5,9,1.0f},{-1,99,1.0f}});
    ck("c672 order size", (long long)order672.size(), 5);
    ck("c672 order first seq desc", order672[0], 2);
    ck("c672 order stable tie", order672[1], 3);
    ck("c672 order then lower seq", order672[2], 1);
    ck("c672 order then lower priority", order672[3], 0);
    ck("c672 order negative last", order672[4], 4);
    ck("c672 order empty", (long long)ika::stableSolveOrder({}).size(), 0);
    /* D2 leftover weight */
    ika::JointClaim none672;
    ck("c672 avail unclaimed", ika::weightPermille(ika::availableJointWeight(2,7,none672,none672)), 1000);
    ika::JointClaim kfHigh672{5,0,0.75f};
    ck("c672 avail kf higher blocks", ika::weightPermille(ika::availableJointWeight(2,7,kfHigh672,none672)), 250);
    ck("c672 avail kf equal shares", ika::weightPermille(ika::availableJointWeight(5,7,kfHigh672,none672)), 1000);
    ck("c672 avail kf lower ignored", ika::weightPermille(ika::availableJointWeight(9,7,kfHigh672,none672)), 1000);
    ika::JointClaim cHigh672{5,3,0.5f};
    ck("c672 avail constraint higher blocks", ika::weightPermille(ika::availableJointWeight(2,7,none672,cHigh672)), 500);
    ck("c672 avail same pri higher seq blocks", ika::weightPermille(ika::availableJointWeight(5,1,none672,cHigh672)), 500);
    ck("c672 avail same pri same seq shares", ika::weightPermille(ika::availableJointWeight(5,3,none672,cHigh672)), 1000);
    ck("c672 avail same pri lower seq shares", ika::weightPermille(ika::availableJointWeight(5,9,none672,cHigh672)), 1000);
    ck("c672 avail same-pri claims max not sum", ika::weightPermille(ika::availableJointWeight(2,7,kfHigh672,cHigh672)), 250);
    ika::JointClaim kfOther672{6,0,0.5f};
    ck("c672 avail distinct pri claims sum", ika::weightPermille(ika::availableJointWeight(2,7,kfOther672,cHigh672)), 0);
    ika::JointClaim kfNan672{9,0,nan672};
    ck("c672 avail nan claim ignored", ika::weightPermille(ika::availableJointWeight(2,7,kfNan672,none672)), 1000);
    /* D3 claim recording */
    ika::JointClaim claim672;
    ika::recordConstraintClaim(claim672, 5, 3, 0.5f);
    ck("c672 claim recorded pri", claim672.priority, 5);
    ck("c672 claim recorded seq", claim672.sequenceId, 3);
    ck("c672 claim recorded weight", ika::weightPermille(claim672.weight), 500);
    ika::recordConstraintClaim(claim672, 5, 3, 0.25f);
    ck("c672 claim same key keeps larger", ika::weightPermille(claim672.weight), 500);
    ika::recordConstraintClaim(claim672, 5, 3, 0.8f);
    ck("c672 claim same key grows", ika::weightPermille(claim672.weight), 800);
    ika::recordConstraintClaim(claim672, 2, 7, 0.5f);
    ck("c672 claim other key adds clamped", ika::weightPermille(claim672.weight), 1000);
    ika::recordConstraintClaim(claim672, 9, 1, 0.3f);
    ck("c672 claim higher replaces pri", claim672.priority, 9);
    ck("c672 claim higher replaces weight", ika::weightPermille(claim672.weight), 300);
    ika::recordConstraintClaim(claim672, 9, 2, nan672);
    ck("c672 claim nan records nothing", ika::weightPermille(claim672.weight), 300);
    ika::recordConstraintClaim(claim672, 9, 2, 0.0f);
    ck("c672 claim zero records nothing", ika::weightPermille(claim672.weight), 300);
    ika::JointClaim own672;
    ika::recordKeyframeOwnership(own672, 5, 0.75f);
    ck("c672 ownership recorded", ika::weightPermille(own672.weight), 750);
    ika::recordKeyframeOwnership(own672, 3, 1.0f);
    ck("c672 ownership lower ignored", ika::weightPermille(own672.weight), 750);
    ck("c672 ownership lower pri kept", own672.priority, 5);
    ika::recordKeyframeOwnership(own672, 5, 0.9f);
    ck("c672 ownership equal keeps larger", ika::weightPermille(own672.weight), 900);
    ika::recordKeyframeOwnership(own672, 5, 0.1f);
    ck("c672 ownership equal smaller ignored", ika::weightPermille(own672.weight), 900);
    ika::recordKeyframeOwnership(own672, 9, 0.00005f);
    ck("c672 ownership below threshold ignored", own672.priority, 5);
    ika::recordKeyframeOwnership(own672, 9, nan672);
    ck("c672 ownership nan ignored", own672.priority, 5);
    ck("c672 effective ease x track", ika::weightPermille(ika::effectiveConstraintWeight(0.8f,0.5f,1.0f)), 400);
    ck("c672 effective capped by leftover", ika::weightPermille(ika::effectiveConstraintWeight(1.0f,1.0f,0.25f)), 250);
    ck("c672 effective nan ease zero", ika::weightPermille(ika::effectiveConstraintWeight(nan672,1.0f,1.0f)), 0);
    ck("c672 effective nan track zero", ika::weightPermille(ika::effectiveConstraintWeight(1.0f,nan672,1.0f)), 0);
    /* D4 frame consumer */
    ika::FrameArbitrator frame672;
    frame672.beginFrame(4);
    ck("c672 frame joint count", frame672.jointCount(), 4);
    ck("c672 ownership oob refused", frame672.recordOwnership(9,5,1.0f) ? 1 : 0, 0);
    ck("c672 ownership negative refused", frame672.recordOwnership(-1,5,1.0f) ? 1 : 0, 0);
    ck("c672 available oob zero", ika::weightPermille(frame672.availableAt(9,0,0)), 0);
    frame672.recordOwnership(1, 5, 0.75f);
    ika::ChainRequest low672; low672.meta={2,7,1.0f}; low672.easeWeight=1.0f; low672.chainJoints={0,1};
    ika::ChainRequest high672; high672.meta={5,3,0.5f}; high672.easeWeight=1.0f; high672.chainJoints={0,1};
    auto res672 = frame672.arbitrate({low672, high672});
    ck("c672 high applied first weight", res672[1].weightPermille, 500);
    ck("c672 low capped by leftover", res672[0].weightPermille, 250);
    ck("c672 low min available", res672[0].minAvailablePermille, 250);
    ck("c672 both applied", frame672.appliedCount(), 2);
    ck("c672 contention quiet", frame672.contention()==ika::FrameArbitrator::Contention::Quiet ? 1 : 0, 1);
    ck("c672 claim on chain joint adds", ika::weightPermille(frame672.constraintClaimAt(0).weight), 750);
    ika::FrameArbitrator full672;
    full672.beginFrame(2);
    full672.recordOwnership(1, 5, 1.0f);
    ika::ChainRequest blocked672; blocked672.meta={2,1,1.0f}; blocked672.easeWeight=1.0f; blocked672.chainJoints={0,1};
    auto resFull672 = full672.arbitrate({blocked672});
    ck("c672 fully claimed suppressed", resFull672[0].verdict==ika::Verdict::SuppressedByPriority ? 1 : 0, 1);
    ck("c672 suppressed weight zero", resFull672[0].weightPermille, 0);
    ck("c672 contention fully suppressed", full672.contention()==ika::FrameArbitrator::Contention::FullySuppressed ? 1 : 0, 1);
    ck("c672 suppressed counted", full672.suppressedPriorityCount(), 1);
    ika::ChainRequest fading672; fading672.meta={9,1,0.0f}; fading672.easeWeight=1.0f; fading672.chainJoints={0};
    auto resFade672 = full672.arbitrate({fading672});
    ck("c672 ease-out zero suppressed", resFade672[0].verdict==ika::Verdict::SuppressedZeroWeight ? 1 : 0, 1);
    ck("c672 fading counted", full672.suppressedZeroCount(), 1);
    ika::ChainRequest nanReq672; nanReq672.meta={9,2,nan672}; nanReq672.easeWeight=1.0f; nanReq672.chainJoints={0};
    ck("c672 nan track suppressed zero", full672.arbitrate({nanReq672})[0].verdict==ika::Verdict::SuppressedZeroWeight ? 1 : 0, 1);
    ika::FrameArbitrator decay672;
    decay672.beginFrame(1);
    ika::ChainRequest decayReq672; decayReq672.meta={3,1,0.25f}; decayReq672.easeWeight=0.8f; decayReq672.chainJoints={0};
    ck("c672 ease-out scales weight", decay672.arbitrate({decayReq672})[0].weightPermille, 200);
    ika::FrameArbitrator invalid672;
    invalid672.beginFrame(4);
    ika::ChainRequest empty672; empty672.easeWeight=1.0f;
    ck("c672 empty chain invalid", invalid672.arbitrate({empty672})[0].verdict==ika::Verdict::InvalidChain ? 1 : 0, 1);
    ika::ChainRequest big672; big672.easeWeight=1.0f; big672.chainJoints={0,1,2,3,0};
    ck("c672 oversize chain invalid", invalid672.arbitrate({big672})[0].verdict==ika::Verdict::InvalidChain ? 1 : 0, 1);
    ika::ChainRequest dup672; dup672.easeWeight=1.0f; dup672.chainJoints={1,1};
    ck("c672 duplicate joint invalid", invalid672.arbitrate({dup672})[0].verdict==ika::Verdict::InvalidChain ? 1 : 0, 1);
    ika::ChainRequest oob672; oob672.easeWeight=1.0f; oob672.chainJoints={7};
    ck("c672 oob joint invalid", invalid672.arbitrate({oob672})[0].verdict==ika::Verdict::InvalidChain ? 1 : 0, 1);
    ck("c672 invalid counted", invalid672.invalidCount(), 4);
    ck("c672 invalid applies nothing", invalid672.appliedCount(), 0);
    ika::FrameArbitrator share672;
    share672.beginFrame(1);
    ika::ChainRequest shareA672; shareA672.meta={4,1,1.0f}; shareA672.easeWeight=0.6f; shareA672.chainJoints={0};
    ika::ChainRequest shareB672; shareB672.meta={4,1,1.0f}; shareB672.easeWeight=0.6f; shareB672.chainJoints={0};
    auto resShare672 = share672.arbitrate({shareA672, shareB672});
    ck("c672 same key first full ease", resShare672[0].weightPermille, 600);
    ck("c672 same key second shares joint", resShare672[1].weightPermille, 600);
    cks("c672 status line", share672.statusLine().c_str(), "avatar.ik_arbitration.status: applied=2 suppressed=0 fading=0 invalid=0");
    share672.beginFrame(1);
    ck("c672 new frame clears counts", share672.appliedCount(), 0);
    ck("c672 new frame clears claims", ika::weightPermille(share672.constraintClaimAt(0).weight), 0);
    share672.teardown();
    ck("c672 teardown clears joints", share672.jointCount(), 0);
    /* wiring pins */
    auto countText672 = [](const std::string& text, const char* needle) { int n=0; std::size_t pos=0; while ((pos=text.find(needle,pos))!=std::string::npos) { n++; pos+=std::strlen(needle); } return n; };
    ck("c672 cmake lists policy", countText672(slurp("CMakeLists.txt"), "IkConstraintArbitrationPolicy.h"), 1);
    ck("c672 stub includes policy", countText672(slurp("tools/linkpoint_base_stub.cpp"), "#include \"linkpoint_linux/IkConstraintArbitrationPolicy.h\""), 1);
    ck("c672 harness includes policy", countText672(slurp("tools/build_manifest_harness.cpp"), "#include \"linkpoint_linux/IkConstraintArbitrationPolicy.h\""), 1);
    ck("c672 doc exists", slurp("docs/C672-IK-CONSTRAINT-ARBITRATION-PARAMETERS.md").empty() ? 0 : 1, 1);
    int64_t v = 0;
    ck("c672 abi cycle rc", lp_c672_ikconstraintarbitration_constant(1, &v), LP_OK);
    ck("c672 abi cycle", v, 672);
    ck("c672 abi decisions rc", lp_c672_ikconstraintarbitration_constant(2, &v), LP_OK);
    ck("c672 abi decisions", v, 4);
    ck("c672 abi track rc", lp_c672_ikconstraintarbitration_constant(3, &v), LP_OK);
    ck("c672 abi track", v, 1000);
    ck("c672 abi bad", lp_c672_ikconstraintarbitration_constant(99, &v), LP_INVALID_ARGUMENT);
    ck("c672 abi null", lp_c672_ikconstraintarbitration_constant(0, nullptr), LP_INVALID_ARGUMENT);
    const char* str = nullptr;
    ck("c672 abi string rc", lp_c672_ikconstraintarbitration_string(2, &str), LP_OK);
    cks("c672 abi string val", str, "ik_constraint_arbitration_status");
    ck("c672 abi string bad", lp_c672_ikconstraintarbitration_string(9, &str), LP_INVALID_ARGUMENT);
    int32_t dd = 0;
    for (int k = 0; k < 4; k++) {
      ck("c672 abi decision rc", lp_c672_ikconstraintarbitration_decision(k, &dd), LP_OK);
      ck("c672 abi decision", dd, 1); }
    ck("c672 abi decision bad", lp_c672_ikconstraintarbitration_decision(9, &dd), LP_INVALID_ARGUMENT);
    ck("c672 abi plan all", lp_c672_ikconstraintarbitration_plan(1,1,1,1,1,1,1,1,1,1,&dd), LP_OK);
    ck("c672 abi plan all val", dd, 1);
    ck("c672 abi plan missing", lp_c672_ikconstraintarbitration_plan(1,1,1,1,1,1,1,1,1,0,&dd), LP_OK);
    ck("c672 abi plan missing val", dd, 0);
  }

  { /* c673 Places switch rows */
    namespace psr = linkpoint::placesswitchrow;
    ck("c673 cycle", psr::kCycle, 673);
    ck("c673 decisions", psr::kDecisions, 4);
    ck("c673 min height", psr::kMinRowHeightPx, 48);
    ck("c673 row count", psr::kRowCount, 2);
    ck("c673 ok673", psr::placesSwitchRowOk673() ? 1 : 0, 1);
    cks("c673 favorites object", psr::kFavoritesObjectName, "places_favorites_bar_switch");
    cks("c673 pin object", psr::kPinObjectName, "places_create_landmark_pin_switch");
    cks("c673 favorites label", psr::kFavoritesLabelKey, "world.places.favorites_bar_toggle");
    cks("c673 pin label", psr::kPinLabelKey, "world.map.bookmark_pin_to_favorites");
    cks("c673 status key", psr::kStatusTextKey, "world.places.switch_rows_status");
    /* D1 descriptors + visibility */
    auto favD673 = psr::descriptorFor(psr::RowKind::FavoritesBar);
    ck("c673 fav descriptor valid", favD673.valid ? 1 : 0, 1);
    ck("c673 fav host owned", favD673.ownership == psr::Ownership::HostOwned ? 1 : 0, 1);
    ck("c673 fav height", favD673.minHeightPx, 48);
    auto pinD673 = psr::descriptorFor(psr::RowKind::CreateLandmarkPin);
    ck("c673 pin descriptor valid", pinD673.valid ? 1 : 0, 1);
    ck("c673 pin draft local", pinD673.ownership == psr::Ownership::DraftLocal ? 1 : 0, 1);
    ck("c673 pin height", pinD673.minHeightPx, 48);
    auto unkD673 = psr::descriptorFor(psr::RowKind::Unknown);
    ck("c673 unknown invalid", unkD673.valid ? 1 : 0, 0);
    ck("c673 unknown height zero", unkD673.minHeightPx, 0);
    cks("c673 unknown object empty", unkD673.objectName, "");
    ck("c673 bar shown plain", psr::favoritesBarShown(false, true, false, false) ? 1 : 0, 1);
    ck("c673 bar hidden zen", psr::favoritesBarShown(true, true, false, true) ? 1 : 0, 0);
    ck("c673 bar hidden pref off", psr::favoritesBarShown(false, false, false, true) ? 1 : 0, 0);
    ck("c673 bar hidden rlva no tp", psr::favoritesBarShown(false, true, true, false) ? 1 : 0, 0);
    ck("c673 bar shown rlva tp ok", psr::favoritesBarShown(false, true, true, true) ? 1 : 0, 1);
    /* D2 single activation owner */
    psr::SwitchRow fav673(psr::RowKind::FavoritesBar);
    ck("c673 fav starts off", fav673.checked() ? 1 : 0, 0);
    auto sync673 = fav673.sync(true);
    ck("c673 sync verdict", sync673.verdict == psr::Verdict::Synced ? 1 : 0, 1);
    ck("c673 sync checked", sync673.checked ? 1 : 0, 1);
    ck("c673 sync no cue", sync673.cue == psr::Cue::None ? 1 : 0, 1);
    ck("c673 sync no intent", sync673.intentEmitted ? 1 : 0, 0);
    ck("c673 sync counted", fav673.syncCount(), 1);
    ck("c673 sync not toggle", fav673.toggleCount(), 0);
    auto off673 = fav673.activate(psr::ActivationSource::SwitchClick, 11);
    ck("c673 switch click toggles", off673.verdict == psr::Verdict::Toggled ? 1 : 0, 1);
    ck("c673 toggled off", off673.checked ? 1 : 0, 0);
    ck("c673 cue toggle off", off673.cue == psr::Cue::ToggleOff ? 1 : 0, 1);
    ck("c673 host intent emitted", off673.intentEmitted ? 1 : 0, 1);
    auto dup673 = fav673.activate(psr::ActivationSource::RowClick, 11);
    ck("c673 same gesture suppressed", dup673.verdict == psr::Verdict::SuppressedDuplicateGesture ? 1 : 0, 1);
    ck("c673 dup no cue", dup673.cue == psr::Cue::None ? 1 : 0, 1);
    ck("c673 dup still off", fav673.checked() ? 1 : 0, 0);
    ck("c673 suppressed counted", fav673.suppressedCount(), 1);
    ck("c673 toggle count one", fav673.toggleCount(), 1);
    auto on673 = fav673.activate(psr::ActivationSource::RowClick, 12);
    ck("c673 row click toggles on", on673.checked ? 1 : 0, 1);
    ck("c673 cue toggle on", on673.cue == psr::Cue::ToggleOn ? 1 : 0, 1);
    auto space673 = fav673.activate(psr::ActivationSource::KeyboardSpace, 13);
    ck("c673 space toggles off", space673.checked ? 1 : 0, 0);
    auto enter673 = fav673.activate(psr::ActivationSource::KeyboardEnter, 14);
    ck("c673 enter toggles on", enter673.checked ? 1 : 0, 1);
    auto prog673 = fav673.activate(psr::ActivationSource::ProgrammaticSync, 15);
    ck("c673 programmatic syncs", prog673.verdict == psr::Verdict::Synced ? 1 : 0, 1);
    ck("c673 programmatic keeps state", prog673.checked ? 1 : 0, 1);
    ck("c673 programmatic no cue", prog673.cue == psr::Cue::None ? 1 : 0, 1);
    ck("c673 zero token toggles", fav673.activate(psr::ActivationSource::RowClick, 0).verdict == psr::Verdict::Toggled ? 1 : 0, 1);
    ck("c673 zero token again toggles", fav673.activate(psr::ActivationSource::RowClick, 0).verdict == psr::Verdict::Toggled ? 1 : 0, 1);
    fav673.setEnabled(false);
    auto dis673 = fav673.activate(psr::ActivationSource::RowClick, 16);
    ck("c673 disabled refused", dis673.verdict == psr::Verdict::RefusedDisabled ? 1 : 0, 1);
    ck("c673 disabled no cue", dis673.cue == psr::Cue::None ? 1 : 0, 1);
    ck("c673 refused counted", fav673.refusedCount(), 1);
    ck("c673 disabled sync still works", fav673.sync(false).verdict == psr::Verdict::Synced ? 1 : 0, 1);
    ck("c673 disabled sync applied", fav673.checked() ? 1 : 0, 0);
    psr::SwitchRow unk673(psr::RowKind::Unknown);
    ck("c673 unknown activate refused", unk673.activate(psr::ActivationSource::RowClick, 1).verdict == psr::Verdict::RefusedUnknownRow ? 1 : 0, 1);
    ck("c673 unknown sync refused", unk673.sync(true).verdict == psr::Verdict::RefusedUnknownRow ? 1 : 0, 1);
    ck("c673 unknown never checked", unk673.checked() ? 1 : 0, 0);
    /* D3 pin draft lifecycle */
    psr::PinDraft draft673;
    ck("c673 draft starts closed", draft673.isOpen() ? 1 : 0, 0);
    ck("c673 closed toggle refused", draft673.toggle(psr::ActivationSource::RowClick, 1).verdict == psr::Verdict::RefusedDisabled ? 1 : 0, 1);
    draft673.openDialog(true);
    ck("c673 draft open", draft673.isOpen() ? 1 : 0, 1);
    ck("c673 draft reset to default on", draft673.pinToFavorites() ? 1 : 0, 1);
    auto pinOff673 = draft673.toggle(psr::ActivationSource::SwitchClick, 21);
    ck("c673 pin toggles off", pinOff673.checked ? 1 : 0, 0);
    ck("c673 pin cue off", pinOff673.cue == psr::Cue::ToggleOff ? 1 : 0, 1);
    ck("c673 pin no host intent", pinOff673.intentEmitted ? 1 : 0, 0);
    ck("c673 pin dup suppressed", draft673.toggle(psr::ActivationSource::RowClick, 21).verdict == psr::Verdict::SuppressedDuplicateGesture ? 1 : 0, 1);
    ck("c673 consume reads draft", draft673.consumeForCreate() ? 1 : 0, 0);
    ck("c673 consume closes", draft673.isOpen() ? 1 : 0, 0);
    draft673.openDialog(false);
    ck("c673 reopen resets draft", draft673.pinToFavorites() ? 1 : 0, 0);
    draft673.toggle(psr::ActivationSource::KeyboardSpace, 22);
    ck("c673 draft edited on", draft673.pinToFavorites() ? 1 : 0, 1);
    draft673.cancel();
    ck("c673 cancel closes", draft673.isOpen() ? 1 : 0, 0);
    draft673.openDialog(false);
    ck("c673 cancelled draft not leaked", draft673.pinToFavorites() ? 1 : 0, 0);
    ck("c673 consume on value", [&]{ draft673.toggle(psr::ActivationSource::RowClick, 23); return draft673.consumeForCreate(); }() ? 1 : 0, 1);
    /* D4 consumer aggregate */
    psr::PlacesSwitchRows rows673;
    rows673.favorites().sync(true);
    rows673.favorites().activate(psr::ActivationSource::RowClick, 31);
    rows673.favorites().activate(psr::ActivationSource::SwitchClick, 31);
    rows673.pinDraft().openDialog(false);
    rows673.pinDraft().toggle(psr::ActivationSource::KeyboardEnter, 32);
    ck("c673 total toggles", rows673.totalToggles(), 2);
    ck("c673 total suppressed", rows673.totalSuppressed(), 1);
    cks("c673 status line", rows673.statusLine().c_str(),
        "world.places.switch_rows_status: toggles=2 suppressed=1 favorites=off pin=on");
    auto pres673 = psr::presentationFor(rows673.favorites());
    ck("c673 presentation shown", pres673.shown ? 1 : 0, 1);
    cks("c673 presentation object", pres673.objectName, "places_favorites_bar_switch");
    cks("c673 presentation label", pres673.labelKey, "world.places.favorites_bar_toggle");
    ck("c673 presentation height", pres673.minHeightPx, 48);
    ck("c673 presentation checked", pres673.checked ? 1 : 0, 0);
    ck("c673 presentation enabled", pres673.enabled ? 1 : 0, 1);
    auto presPin673 = psr::presentationFor(rows673.pinDraft().row());
    cks("c673 pin presentation object", presPin673.objectName, "places_create_landmark_pin_switch");
    ck("c673 pin presentation checked", presPin673.checked ? 1 : 0, 1);
    auto presUnk673 = psr::presentationFor(unk673);
    ck("c673 unknown presentation hidden", presUnk673.shown ? 1 : 0, 0);
    cks("c673 unknown presentation empty", presUnk673.objectName, "");
    rows673.teardown();
    ck("c673 teardown toggles zero", rows673.totalToggles(), 0);
    ck("c673 teardown favorites off", rows673.favorites().checked() ? 1 : 0, 0);
    ck("c673 teardown draft closed", rows673.pinDraft().isOpen() ? 1 : 0, 0);
    ck("c673 teardown pin off", rows673.pinDraft().pinToFavorites() ? 1 : 0, 0);
    /* wiring pins */
    auto countText673 = [](const std::string& text, const char* needle) { int n=0; std::size_t pos=0; while ((pos=text.find(needle,pos))!=std::string::npos) { n++; pos+=std::strlen(needle); } return n; };
    ck("c673 cmake lists policy", countText673(slurp("CMakeLists.txt"), "PlacesSwitchRowPolicy.h"), 1);
    ck("c673 stub includes policy", countText673(slurp("tools/linkpoint_base_stub.cpp"), "#include \"linkpoint_linux/PlacesSwitchRowPolicy.h\""), 1);
    ck("c673 harness includes policy", countText673(slurp("tools/build_manifest_harness.cpp"), "#include \"linkpoint_linux/PlacesSwitchRowPolicy.h\""), 1);
    ck("c673 doc exists", slurp("docs/C673-PLACES-SWITCH-ROW-PARAMETERS.md").empty() ? 0 : 1, 1);
    int64_t v = 0;
    ck("c673 abi cycle rc", lp_c673_placesswitchrow_constant(1, &v), LP_OK);
    ck("c673 abi cycle", v, 673);
    ck("c673 abi decisions rc", lp_c673_placesswitchrow_constant(2, &v), LP_OK);
    ck("c673 abi decisions", v, 4);
    ck("c673 abi height rc", lp_c673_placesswitchrow_constant(3, &v), LP_OK);
    ck("c673 abi height", v, 48);
    ck("c673 abi bad", lp_c673_placesswitchrow_constant(99, &v), LP_INVALID_ARGUMENT);
    ck("c673 abi null", lp_c673_placesswitchrow_constant(0, nullptr), LP_INVALID_ARGUMENT);
    const char* str = nullptr;
    ck("c673 abi string rc", lp_c673_placesswitchrow_string(2, &str), LP_OK);
    cks("c673 abi string val", str, "places_favorites_bar_switch");
    ck("c673 abi string bad", lp_c673_placesswitchrow_string(9, &str), LP_INVALID_ARGUMENT);
    int32_t dd = 0;
    for (int k = 0; k < 4; k++) {
      ck("c673 abi decision rc", lp_c673_placesswitchrow_decision(k, &dd), LP_OK);
      ck("c673 abi decision", dd, 1); }
    ck("c673 abi decision bad", lp_c673_placesswitchrow_decision(9, &dd), LP_INVALID_ARGUMENT);
    ck("c673 abi plan all", lp_c673_placesswitchrow_plan(1,1,1,1,1,1,1,1,1,1,&dd), LP_OK);
    ck("c673 abi plan all val", dd, 1);
    ck("c673 abi plan missing", lp_c673_placesswitchrow_plan(1,1,1,1,1,1,1,1,1,0,&dd), LP_OK);
    ck("c673 abi plan missing val", dd, 0);
  }

  { /* c674 precision slider + studio undo */
    namespace psl = linkpoint::precisionslider;
    ck("c674 cycle", psl::kCycle, 674);
    ck("c674 decisions", psl::kDecisions, 4);
    ck("c674 capacity", psl::kHistoryCapacity, 50);
    ck("c674 stepper px", psl::kStepperPx, 48);
    ck("c674 ok674", psl::precisionSliderOk674() ? 1 : 0, 1);
    cks("c674 status key", psl::kStatusTextKey, "world.studio.precision_slider_status");
    cks("c674 decrease key", psl::kDecreaseLabelKey, "shell.slider.decrease");
    cks("c674 increase key", psl::kIncreaseLabelKey, "shell.slider.increase");
    cks("c674 reset key", psl::kResetLabelKey, "shell.slider.reset_default");
    cks("c674 undo key", psl::kUndoLabelKey, "shell.studio.undo");
    cks("c674 redo key", psl::kRedoLabelKey, "shell.studio.redo");
    /* D1 step/clamp/snap */
    psl::SliderRange unit674{0.0, 1.0};
    ck("c674 range valid", unit674.valid() ? 1 : 0, 1);
    ck("c674 range inverted invalid", psl::SliderRange({1.0, 0.0}).valid() ? 1 : 0, 0);
    ck("c674 clamp below", psl::clampValue(-2.0, unit674).value_or(-9) == 0.0 ? 1 : 0, 1);
    ck("c674 clamp above", psl::clampValue(2.0, unit674).value_or(-9) == 1.0 ? 1 : 0, 1);
    ck("c674 clamp inside", psl::clampValue(0.25, unit674).value_or(-9) == 0.25 ? 1 : 0, 1);
    ck("c674 clamp nan refused", psl::clampValue(std::nan(""), unit674).has_value() ? 1 : 0, 0);
    ck("c674 step up", psl::stepValue(0.5, 0.01, unit674).value_or(-9) == 0.51 ? 1 : 0, 1);
    ck("c674 step down", psl::stepValue(0.5, -0.01, unit674).value_or(-9) == 0.49 ? 1 : 0, 1);
    ck("c674 step snaps to grid", psl::stepValue(0.504, 0.01, unit674).value_or(-9) == 0.51 ? 1 : 0, 1);
    ck("c674 step clamps at end", psl::stepValue(1.0, 0.01, unit674).value_or(-9) == 1.0 ? 1 : 0, 1);
    ck("c674 step clamps at start", psl::stepValue(0.0, -0.01, unit674).value_or(-9) == 0.0 ? 1 : 0, 1);
    ck("c674 zero delta keeps clamped", psl::stepValue(0.5, 0.0, unit674).value_or(-9) == 0.5 ? 1 : 0, 1);
    ck("c674 stepper mid dec", psl::stepperState(true, 0.5, unit674).canDecrease ? 1 : 0, 1);
    ck("c674 stepper mid inc", psl::stepperState(true, 0.5, unit674).canIncrease ? 1 : 0, 1);
    ck("c674 stepper at start no dec", psl::stepperState(true, 0.0, unit674).canDecrease ? 1 : 0, 0);
    ck("c674 stepper at end no inc", psl::stepperState(true, 1.0, unit674).canIncrease ? 1 : 0, 0);
    ck("c674 stepper disabled dec", psl::stepperState(false, 0.5, unit674).canDecrease ? 1 : 0, 0);
    ck("c674 stepper epsilon dec", psl::stepperState(true, 0.000005, unit674).canDecrease ? 1 : 0, 0);
    /* D2 numeric entry */
    ck("c674 decimals percent", psl::entryDecimals(100.0, unit674), 0);
    ck("c674 decimals wide span", psl::entryDecimals(1.0, {0.0, 50.0}), 0);
    ck("c674 decimals narrow", psl::entryDecimals(1.0, unit674), 2);
    auto e674 = psl::parseEntry("50", 100.0, unit674);
    ck("c674 entry percent verdict", e674.verdict == psl::EntryVerdict::Accepted ? 1 : 0, 1);
    ck("c674 entry percent value", e674.value == 0.5 ? 1 : 0, 1);
    ck("c674 entry comma", psl::parseEntry("0,25", 1.0, unit674).value == 0.25 ? 1 : 0, 1);
    ck("c674 entry spaces", psl::parseEntry(" 0.75 ", 1.0, unit674).value == 0.75 ? 1 : 0, 1);
    auto ec674 = psl::parseEntry("150", 100.0, unit674);
    ck("c674 entry clamped verdict", ec674.verdict == psl::EntryVerdict::AcceptedClamped ? 1 : 0, 1);
    ck("c674 entry clamped value", ec674.value == 1.0 ? 1 : 0, 1);
    ck("c674 entry junk invalid", psl::parseEntry("junk", 1.0, unit674).verdict == psl::EntryVerdict::Invalid ? 1 : 0, 1);
    ck("c674 entry empty invalid", psl::parseEntry("", 1.0, unit674).verdict == psl::EntryVerdict::Invalid ? 1 : 0, 1);
    ck("c674 entry trailing junk invalid", psl::parseEntry("0.5x", 1.0, unit674).verdict == psl::EntryVerdict::Invalid ? 1 : 0, 1);
    ck("c674 entry bad scale invalid", psl::parseEntry("0.5", 0.0, unit674).verdict == psl::EntryVerdict::Invalid ? 1 : 0, 1);
    /* D3 edit history */
    psl::EditHistory h674;
    ck("c674 history valid", h674.valid() ? 1 : 0, 1);
    ck("c674 history empty", h674.isEmpty() ? 1 : 0, 1);
    ck("c674 history no current", h674.current().has_value() ? 1 : 0, 0);
    ck("c674 history undo empty", h674.undo().has_value() ? 1 : 0, 0);
    h674.recordTransition(1.0, 2.0);
    ck("c674 transition seeds baseline undo", h674.undoCount(), 1);
    ck("c674 transition current", h674.current().value_or(-9) == 2.0 ? 1 : 0, 1);
    h674.recordTransition(2.0, 2.0);
    ck("c674 no-change transition ignored", h674.undoCount(), 1);
    h674.push(2.0);
    ck("c674 duplicate push ignored", h674.undoCount(), 1);
    h674.recordTransition(2.0, 3.0);
    ck("c674 second transition undo", h674.undoCount(), 2);
    ck("c674 undo returns prior", h674.undo().value_or(-9) == 2.0 ? 1 : 0, 1);
    ck("c674 can redo after undo", h674.canRedo() ? 1 : 0, 1);
    ck("c674 redo count", h674.redoCount(), 1);
    ck("c674 redo returns next", h674.redo().value_or(-9) == 3.0 ? 1 : 0, 1);
    ck("c674 redo at end empty", h674.redo().has_value() ? 1 : 0, 0);
    h674.undo();
    h674.push(9.0);
    ck("c674 push truncates redo", h674.redoCount(), 0);
    ck("c674 truncated current", h674.current().value_or(-9) == 9.0 ? 1 : 0, 1);
    psl::EditHistory cap674;
    for (int i = 0; i <= 60; ++i) cap674.push(i);
    ck("c674 capacity undo capped 50", cap674.undoCount(), 50);
    ck("c674 capacity current newest", cap674.current().value_or(-9) == 60.0 ? 1 : 0, 1);
    for (int i = 0; i < 50; ++i) cap674.undo();
    ck("c674 oldest retained is 10", cap674.current().value_or(-9) == 10.0 ? 1 : 0, 1);
    ck("c674 undo exhausted at baseline", cap674.canUndo() ? 1 : 0, 0);
    psl::EditHistory bad674(0);
    ck("c674 zero capacity invalid", bad674.valid() ? 1 : 0, 0);
    bad674.push(1.0);
    ck("c674 zero capacity inert", bad674.isEmpty() ? 1 : 0, 1);
    h674.clear();
    ck("c674 clear empties", h674.isEmpty() ? 1 : 0, 1);
    ck("c674 clear undo zero", h674.undoCount(), 0);
    /* D4 consumer aggregate */
    psl::PrecisionSlider s674(unit674, 0.01, 0.5);
    ck("c674 slider valid", s674.valid() ? 1 : 0, 1);
    ck("c674 slider starts default", s674.value() == 0.5 ? 1 : 0, 1);
    ck("c674 step applied", s674.stepBy(1) == psl::EditVerdict::Applied ? 1 : 0, 1);
    ck("c674 stepped value", s674.value() == 0.51 ? 1 : 0, 1);
    ck("c674 undo projection count", s674.undoRedo().undoCount, 1);
    ck("c674 undo projection enabled", s674.undoRedo().undoEnabled ? 1 : 0, 1);
    ck("c674 slider undo value", s674.undo().value_or(-9) == 0.5 ? 1 : 0, 1);
    ck("c674 slider redo value", s674.redo().value_or(-9) == 0.51 ? 1 : 0, 1);
    ck("c674 entry applied", s674.applyEntry("25", 100.0) == psl::EditVerdict::Applied ? 1 : 0, 1);
    ck("c674 entry value", s674.value() == 0.25 ? 1 : 0, 1);
    ck("c674 entry junk refused", s674.applyEntry("junk", 1.0) == psl::EditVerdict::RefusedInvalid ? 1 : 0, 1);
    ck("c674 reset applied", s674.resetToDefault() == psl::EditVerdict::Applied ? 1 : 0, 1);
    ck("c674 reset value", s674.value() == 0.5 ? 1 : 0, 1);
    ck("c674 reset at default nochange", s674.resetToDefault() == psl::EditVerdict::NoChange ? 1 : 0, 1);
    ck("c674 reset undoable", s674.undo().value_or(-9) == 0.25 ? 1 : 0, 1);
    s674.redo();
    s674.beginDrag();
    s674.dragTo(0.6);
    s674.dragTo(0.7);
    ck("c674 drag intermediate no history", s674.undoRedo().undoCount, 3);
    ck("c674 drag end applied", s674.endDrag() == psl::EditVerdict::Applied ? 1 : 0, 1);
    ck("c674 drag one transition", s674.undoRedo().undoCount, 4);
    ck("c674 drag undo to predrag", s674.undo().value_or(-9) == 0.5 ? 1 : 0, 1);
    s674.setEnabled(false);
    ck("c674 disabled step refused", s674.stepBy(1) == psl::EditVerdict::RefusedDisabled ? 1 : 0, 1);
    ck("c674 disabled steppers off", s674.steppers().canIncrease ? 1 : 0, 0);
    s674.setEnabled(true);
    cks("c674 status line", s674.statusLine().c_str(),
        "world.studio.precision_slider_status: undo=3 redo=1 at_default=yes");
    ck("c674 step zero direction nochange", s674.stepBy(0) == psl::EditVerdict::NoChange ? 1 : 0, 1);
    ck("c674 invalid slider refused", psl::PrecisionSlider({1.0,0.0},0.01,0.5).valid() ? 1 : 0, 0);
    s674.teardown();
    ck("c674 teardown undo zero", s674.undoRedo().undoCount, 0);
    ck("c674 teardown redo zero", s674.undoRedo().redoCount, 0);
    /* wiring pins */
    auto countText674 = [](const std::string& text, const char* needle) { int n=0; std::size_t pos=0; while ((pos=text.find(needle,pos))!=std::string::npos) { n++; pos+=std::strlen(needle); } return n; };
    ck("c674 cmake lists policy", countText674(slurp("CMakeLists.txt"), "PrecisionSliderPolicy.h"), 1);
    ck("c674 stub includes policy", countText674(slurp("tools/linkpoint_base_stub.cpp"), "#include \"linkpoint_linux/PrecisionSliderPolicy.h\""), 1);
    ck("c674 harness includes policy", countText674(slurp("tools/build_manifest_harness.cpp"), "#include \"linkpoint_linux/PrecisionSliderPolicy.h\""), 1);
    ck("c674 doc exists", slurp("docs/C674-PRECISION-SLIDER-PARAMETERS.md").empty() ? 0 : 1, 1);
    int64_t v = 0;
    ck("c674 abi cycle rc", lp_c674_precisionslider_constant(1, &v), LP_OK);
    ck("c674 abi cycle", v, 674);
    ck("c674 abi capacity rc", lp_c674_precisionslider_constant(3, &v), LP_OK);
    ck("c674 abi capacity", v, 50);
    ck("c674 abi bad", lp_c674_precisionslider_constant(99, &v), LP_INVALID_ARGUMENT);
    ck("c674 abi null", lp_c674_precisionslider_constant(0, nullptr), LP_INVALID_ARGUMENT);
    const char* str = nullptr;
    ck("c674 abi string rc", lp_c674_precisionslider_string(2, &str), LP_OK);
    cks("c674 abi string val", str, "shell.studio.undo");
    ck("c674 abi string bad", lp_c674_precisionslider_string(9, &str), LP_INVALID_ARGUMENT);
    int32_t dd = 0;
    for (int k = 0; k < 4; k++) {
      ck("c674 abi decision rc", lp_c674_precisionslider_decision(k, &dd), LP_OK);
      ck("c674 abi decision", dd, 1); }
    ck("c674 abi decision bad", lp_c674_precisionslider_decision(9, &dd), LP_INVALID_ARGUMENT);
    ck("c674 abi plan all", lp_c674_precisionslider_plan(1,1,1,1,1,1,1,1,1,1,&dd), LP_OK);
    ck("c674 abi plan all val", dd, 1);
    ck("c674 abi plan missing", lp_c674_precisionslider_plan(1,1,1,1,1,1,1,1,1,0,&dd), LP_OK);
    ck("c674 abi plan missing val", dd, 0);
  }


  { /* c675 places unified travel */
    namespace ptr = linkpoint::placestravel;
    ck("c675 cycle", ptr::kCycle, 675);
    ck("c675 decisions", ptr::kDecisions, 4);
    ck("c675 tab count", ptr::kTabCount, 4);
    ck("c675 default x", ptr::kDefaultX, 128);
    ck("c675 default y", ptr::kDefaultY, 128);
    ck("c675 default z", ptr::kDefaultZ, 25);
    ck("c675 history capacity", (long long)ptr::kHistoryCapacity, 100);
    ck("c675 ok675", ptr::placesTravelOk675() ? 1 : 0, 1);
    cks("c675 status key", ptr::kStatusTextKey, "world.places.travel_status");
    cks("c675 quick key", ptr::kQuickTeleportLabelKey, "world.places.quick_teleport");
    cks("c675 back key", ptr::kBackLabelKey, "world.places.teleport_back");
    cks("c675 forward key", ptr::kForwardLabelKey, "world.places.teleport_forward");
    /* D1 tabs */
    ck("c675 tab0 favorites", ptr::tabAt(0) == ptr::Tab::Favorites ? 1 : 0, 1);
    ck("c675 tab1 landmarks", ptr::tabAt(1) == ptr::Tab::Landmarks ? 1 : 0, 1);
    ck("c675 tab2 history", ptr::tabAt(2) == ptr::Tab::History ? 1 : 0, 1);
    ck("c675 tab3 destinations", ptr::tabAt(3) == ptr::Tab::Destinations ? 1 : 0, 1);
    ck("c675 tab4 unknown", ptr::tabAt(4) == ptr::Tab::Unknown ? 1 : 0, 1);
    ck("c675 tab negative unknown", ptr::tabAt(-1) == ptr::Tab::Unknown ? 1 : 0, 1);
    cks("c675 favorites object", ptr::descriptorFor(ptr::Tab::Favorites).objectName, "places_tab_favorites");
    cks("c675 destinations persisted", ptr::descriptorFor(ptr::Tab::Destinations).persistedValue, "destinations");
    ck("c675 unknown descriptor invalid", ptr::descriptorFor(ptr::Tab::Unknown).valid ? 1 : 0, 0);
    ck("c675 restore history", ptr::tabFromPersisted("history").tab == ptr::Tab::History ? 1 : 0, 1);
    ck("c675 restore recognized", ptr::tabFromPersisted("landmarks").recognized ? 1 : 0, 1);
    ck("c675 restore junk falls back", ptr::tabFromPersisted("junk").tab == ptr::Tab::Favorites ? 1 : 0, 1);
    ck("c675 restore junk unrecognized", ptr::tabFromPersisted("junk").recognized ? 1 : 0, 0);
    ck("c675 destinations full width", ptr::layoutFor(ptr::Tab::Destinations, false).destinationsFullWidth ? 1 : 0, 1);
    ck("c675 destinations slim bar", ptr::layoutFor(ptr::Tab::Destinations, false).slimBrowserTopBar ? 1 : 0, 1);
    ck("c675 destinations animated", ptr::layoutFor(ptr::Tab::Destinations, false).expansionAnimated ? 1 : 0, 1);
    ck("c675 reduced motion no animate", ptr::layoutFor(ptr::Tab::Destinations, true).expansionAnimated ? 1 : 0, 0);
    ck("c675 favorites not full width", ptr::layoutFor(ptr::Tab::Favorites, false).destinationsFullWidth ? 1 : 0, 0);
    /* D2 parser */
    auto bare675 = ptr::parseQuickTeleport("Da Boom");
    ck("c675 bare accepted defaults", bare675.verdict == ptr::ParseVerdict::AcceptedWithDefaults ? 1 : 0, 1);
    cks("c675 bare region", bare675.destination.region.c_str(), "Da Boom");
    ck("c675 bare x default", bare675.destination.x, 128);
    ck("c675 bare z default 25", bare675.destination.z, 25);
    ck("c675 bare defaulted all", (bare675.defaultedX && bare675.defaultedY && bare675.defaultedZ) ? 1 : 0, 1);
    auto full675 = ptr::parseQuickTeleport("Region/10/20/30");
    ck("c675 full accepted", full675.verdict == ptr::ParseVerdict::Accepted ? 1 : 0, 1);
    ck("c675 full x", full675.destination.x, 10);
    ck("c675 full z", full675.destination.z, 30);
    ck("c675 full no defaults", (full675.defaultedX || full675.defaultedY || full675.defaultedZ) ? 1 : 0, 0);
    auto sl675 = ptr::parseQuickTeleport("secondlife://Da%20Boom/1/2/3");
    ck("c675 slurl accepted", sl675.accepted() ? 1 : 0, 1);
    cks("c675 slurl region decoded", sl675.destination.region.c_str(), "Da Boom");
    ck("c675 slurl flagged", sl675.fromSlurl ? 1 : 0, 1);
    ck("c675 hop accepted", ptr::parseQuickTeleport("hop://grid.example/Region/5/6/7").destination.x, 5);
    ck("c675 maps accepted", ptr::parseQuickTeleport("https://maps.secondlife.com/secondlife/Region/5/6/7").destination.y, 6);
    ck("c675 app teleport accepted", ptr::parseQuickTeleport("secondlife:///app/teleport/Region/5/6/7").destination.z, 7);
    ck("c675 app bad malformed", ptr::parseQuickTeleport("secondlife:///app/chat/Region").verdict == ptr::ParseVerdict::RejectedMalformed ? 1 : 0, 1);
    ck("c675 grid qualified", ptr::parseQuickTeleport("secondlife://grid.example/secondlife/Region/9/9/9").destination.x, 9);
    ck("c675 empty rejected", ptr::parseQuickTeleport("  ").verdict == ptr::ParseVerdict::RejectedEmpty ? 1 : 0, 1);
    ck("c675 empty region rejected", ptr::parseQuickTeleport("/1/2/3").verdict == ptr::ParseVerdict::RejectedEmptyRegion ? 1 : 0, 1);
    auto junk675 = ptr::parseQuickTeleport("Region/abc/20/xyz");
    ck("c675 junk coords default verdict", junk675.verdict == ptr::ParseVerdict::AcceptedWithDefaults ? 1 : 0, 1);
    ck("c675 junk x defaulted", junk675.defaultedX ? 1 : 0, 1);
    ck("c675 junk y kept", junk675.destination.y, 20);
    ck("c675 junk z defaulted", junk675.defaultedZ ? 1 : 0, 1);
    auto part675 = ptr::parseQuickTeleport("Region/10");
    ck("c675 partial y default", part675.destination.y, 128);
    ck("c675 partial z default", part675.destination.z, 25);
    auto clamp675 = ptr::parseQuickTeleport("Region/999/-5/99999");
    ck("c675 clamp x", clamp675.destination.x, 255);
    ck("c675 clamp y", clamp675.destination.y, 0);
    ck("c675 clamp z", clamp675.destination.z, 4095);
    ck("c675 extra segments malformed", ptr::parseQuickTeleport("Region/1/2/3/4").verdict == ptr::ParseVerdict::RejectedMalformed ? 1 : 0, 1);
    ck("c675 query stripped", ptr::parseQuickTeleport("Region/1/2/3?x=1").destination.z, 3);
    ck("c675 trailing slash ok", ptr::parseQuickTeleport("Region/1/2/3/").accepted() ? 1 : 0, 1);
    /* D3 history + gate */
    ptr::TeleportHistory hist675;
    ck("c675 history empty no current", hist675.hasCurrent() ? 1 : 0, 0);
    ck("c675 history empty region refused", hist675.recordArrival(ptr::Destination{"", 1, 2, 3}) ? 1 : 0, 0);
    ck("c675 record first", hist675.recordArrival(ptr::Destination{"A", 1, 1, 1}) ? 1 : 0, 1);
    ck("c675 duplicate suppressed", hist675.recordArrival(ptr::Destination{"A", 1, 1, 1}) ? 1 : 0, 0);
    ck("c675 size after duplicate", (long long)hist675.size(), 1);
    hist675.recordArrival(ptr::Destination{"B", 2, 2, 2});
    hist675.recordArrival(ptr::Destination{"C", 3, 3, 3});
    ck("c675 can back", hist675.canBack() ? 1 : 0, 1);
    ck("c675 cannot forward at end", hist675.canForward() ? 1 : 0, 0);
    cks("c675 back target", hist675.backTarget().value().region.c_str(), "B");
    ck("c675 commit back", hist675.commitBack().value().region == "B" ? 1 : 0, 1);
    ck("c675 can forward after back", hist675.canForward() ? 1 : 0, 1);
    cks("c675 forward target", hist675.forwardTarget().value().region.c_str(), "C");
    hist675.recordArrival(ptr::Destination{"D", 4, 4, 4});
    ck("c675 new arrival truncates forward", hist675.canForward() ? 1 : 0, 0);
    ck("c675 truncated size", (long long)hist675.size(), 3);
    ptr::TeleportHistory cap675;
    for (int i = 0; i < 105; i++) cap675.recordArrival(ptr::Destination{"R", i, 1, 1});
    ck("c675 capacity capped", (long long)cap675.size(), 100);
    ck("c675 capacity newest kept", cap675.current().value().x, 104);
    ck("c675 gate logged out", ptr::canExecuteLocationTeleport(ptr::TravelGate{false, false, false}) ? 1 : 0, 0);
    ck("c675 gate plain ok", ptr::canExecuteLocationTeleport(ptr::TravelGate{true, false, false}) ? 1 : 0, 1);
    ck("c675 gate rlva blocked", ptr::canExecuteLocationTeleport(ptr::TravelGate{true, true, false}) ? 1 : 0, 0);
    ck("c675 gate rlva allowed", ptr::canExecuteLocationTeleport(ptr::TravelGate{true, true, true}) ? 1 : 0, 1);
    ck("c675 plan back execute", ptr::planHistoryMove(true, hist675, ptr::TravelGate{true, false, false}).verdict == ptr::TravelVerdict::Execute ? 1 : 0, 1);
    ck("c675 plan rlva refused", ptr::planHistoryMove(true, hist675, ptr::TravelGate{true, true, false}).verdict == ptr::TravelVerdict::RefusedRlva ? 1 : 0, 1);
    ck("c675 plan logged out refused", ptr::planHistoryMove(true, hist675, ptr::TravelGate{false, false, false}).verdict == ptr::TravelVerdict::RefusedNotLoggedIn ? 1 : 0, 1);
    ck("c675 plan no target refused", ptr::planHistoryMove(false, hist675, ptr::TravelGate{true, false, false}).verdict == ptr::TravelVerdict::RefusedNoTarget ? 1 : 0, 1);
    /* D4 consumer */
    ptr::PlacesTravel travel675;
    ptr::TravelGate gate675{true, false, false};
    ck("c675 consumer starts favorites", travel675.selectedTab() == ptr::Tab::Favorites ? 1 : 0, 1);
    ck("c675 select destinations", travel675.selectTab(ptr::Tab::Destinations) ? 1 : 0, 1);
    cks("c675 persisted value", travel675.persistedTabValue().c_str(), "destinations");
    ck("c675 tab changes counted", travel675.tabChangeCount(), 1);
    ck("c675 select unknown refused", travel675.selectTab(ptr::Tab::Unknown) ? 1 : 0, 0);
    ck("c675 restore unrecognized", travel675.restorePersistedTab("junk") ? 1 : 0, 0);
    ck("c675 restore fallback tab", travel675.selectedTab() == ptr::Tab::Favorites ? 1 : 0, 1);
    ck("c675 submit execute", travel675.submitQuickTeleport("A/1/1/1", gate675).verdict == ptr::TravelVerdict::Execute ? 1 : 0, 1);
    ck("c675 pending before arrival", travel675.hasPending() ? 1 : 0, 1);
    ck("c675 history untouched pre-arrival", (long long)travel675.history().size(), 0);
    ck("c675 confirm arrival", travel675.confirmArrival() ? 1 : 0, 1);
    ck("c675 history after arrival", (long long)travel675.history().size(), 1);
    travel675.submitQuickTeleport("B/2/2/2", gate675);
    travel675.confirmArrival();
    ck("c675 submit parse refused", travel675.submitQuickTeleport("", gate675).verdict == ptr::TravelVerdict::RefusedParse ? 1 : 0, 1);
    ck("c675 submit rlva refused", travel675.submitQuickTeleport("C/3/3/3", ptr::TravelGate{true, true, false}).verdict == ptr::TravelVerdict::RefusedRlva ? 1 : 0, 1);
    ck("c675 request back execute", travel675.requestBack(gate675).verdict == ptr::TravelVerdict::Execute ? 1 : 0, 1);
    travel675.failArrival();
    cks("c675 failed back keeps current", travel675.history().current().value().region.c_str(), "B");
    travel675.requestBack(gate675);
    ck("c675 confirmed back arrival", travel675.confirmArrival() ? 1 : 0, 1);
    cks("c675 back landed", travel675.history().current().value().region.c_str(), "A");
    travel675.requestForward(gate675);
    travel675.confirmArrival();
    cks("c675 forward landed", travel675.history().current().value().region.c_str(), "B");
    ck("c675 arrivals counted", travel675.arrivalCount(), 4);
    cks("c675 status line", travel675.statusLine().c_str(),
        "world.places.travel_status: tab=favorites history=2 back=yes forward=no");
    travel675.teardown();
    ck("c675 teardown submit refused", travel675.submitQuickTeleport("A/1/1/1", gate675).verdict == ptr::TravelVerdict::RefusedTeardown ? 1 : 0, 1);
    ck("c675 teardown back refused", travel675.requestBack(gate675).verdict == ptr::TravelVerdict::RefusedTeardown ? 1 : 0, 1);
    /* wiring pins */
    auto countText675 = [](const std::string& text, const char* needle) { int n=0; std::size_t pos=0; while ((pos=text.find(needle,pos))!=std::string::npos) { n++; pos+=std::strlen(needle); } return n; };
    ck("c675 cmake lists policy", countText675(slurp("CMakeLists.txt"), "PlacesTravelPolicy.h"), 1);
    ck("c675 stub includes policy", countText675(slurp("tools/linkpoint_base_stub.cpp"), "#include \"linkpoint_linux/PlacesTravelPolicy.h\""), 1);
    ck("c675 harness includes policy", countText675(slurp("tools/build_manifest_harness.cpp"), "#include \"linkpoint_linux/PlacesTravelPolicy.h\""), 1);
    ck("c675 doc exists", slurp("docs/C675-PLACES-TRAVEL-PARAMETERS.md").empty() ? 0 : 1, 1);
    int64_t v = 0;
    ck("c675 abi cycle rc", lp_c675_placestravel_constant(1, &v), LP_OK);
    ck("c675 abi cycle", v, 675);
    ck("c675 abi default z rc", lp_c675_placestravel_constant(3, &v), LP_OK);
    ck("c675 abi default z", v, 25);
    ck("c675 abi bad", lp_c675_placestravel_constant(99, &v), LP_INVALID_ARGUMENT);
    ck("c675 abi null", lp_c675_placestravel_constant(0, nullptr), LP_INVALID_ARGUMENT);
    const char* str = nullptr;
    ck("c675 abi string rc", lp_c675_placestravel_string(2, &str), LP_OK);
    cks("c675 abi string val", str, "world.places.quick_teleport");
    ck("c675 abi string bad", lp_c675_placestravel_string(9, &str), LP_INVALID_ARGUMENT);
    int32_t dd = 0;
    for (int k = 0; k < 4; k++) {
      ck("c675 abi decision rc", lp_c675_placestravel_decision(k, &dd), LP_OK);
      ck("c675 abi decision", dd, 1); }
    ck("c675 abi decision bad", lp_c675_placestravel_decision(9, &dd), LP_INVALID_ARGUMENT);
    ck("c675 abi plan all", lp_c675_placestravel_plan(1,1,1,1,1,1,1,1,1,1,&dd), LP_OK);
    ck("c675 abi plan all val", dd, 1);
    ck("c675 abi plan missing", lp_c675_placestravel_plan(1,1,1,1,1,1,1,1,1,0,&dd), LP_OK);
    ck("c675 abi plan missing val", dd, 0);
  }

  { /* c676 settings localized search */
    namespace ssr = linkpoint::settingssearch;
    ck("c676 cycle", ssr::kCycle, 676);
    ck("c676 decisions", ssr::kDecisions, 4);
    ck("c676 panel count const", ssr::kPanelCount, 18);
    ck("c676 panels size", (long long)ssr::panels().size(), 18);
    ck("c676 catalogue sound", ssr::descriptorCatalogueSound() ? 1 : 0, 1);
    ck("c676 ok676", ssr::settingsSearchOk676() ? 1 : 0, 1);
    cks("c676 first key", ssr::panels()[0].key, "brand_header");
    cks("c676 last key", ssr::panels()[17].key, "diagnostics");
    ck("c676 brand not collapsible", ssr::panels()[0].collapsible ? 1 : 0, 0);
    ck("c676 lovense collapsed default", ssr::panels()[12].defaultExpanded ? 1 : 0, 0);
    ck("c676 graphics expanded default", ssr::panels()[8].defaultExpanded ? 1 : 0, 1);
    ck("c676 graphics category", ssr::panels()[8].category == ssr::Category::Graphics ? 1 : 0, 1);
    ck("c676 security category", ssr::panels()[15].category == ssr::Category::Security ? 1 : 0, 1);
    auto adv676 = ssr::panelForKey("advanced");
    ck("c676 advanced found", adv676.has_value() ? 1 : 0, 1);
    cks("c676 advanced keywords key", adv676->keywordsKey, "settings_search_keywords_advanced");
    cks("c676 advanced fallback", adv676->fallbackKeywords, "advanced rlva rlv restrained");
    ck("c676 unknown panel", ssr::panelForKey("nope").has_value() ? 1 : 0, 0);
    for (const auto& p : ssr::panels()) {
      ck("c676 panel keywords key prefix",
         std::string(p.keywordsKey).rfind("settings_search_keywords_", 0) == 0 ? 1 : 0, 1);
      ck("c676 panel fallback nonempty", p.fallbackKeywords[0] ? 1 : 0, 1);
    }
    /* D2 normalization */
    cks("c676 norm fr upper", ssr::normalize("SÉCURITÉ", "fr").c_str(), "securite");
    cks("c676 norm es accent", ssr::normalize("notificación", "es").c_str(), "notificacion");
    cks("c676 norm es plain", ssr::normalize("notificacion", "es").c_str(), "notificacion");
    cks("c676 norm pt cedilla", ssr::normalize("segurança", "pt-BR").c_str(), "seguranca");
    cks("c676 norm de umlaut", ssr::normalize("übersicht", "de").c_str(), "ubersicht");
    cks("c676 norm de sharp s kept", ssr::normalize("straße", "de").c_str(), "straße");
    cks("c676 norm nordic o kept", ssr::normalize("Øresund", "da").c_str(), "øresund");
    cks("c676 norm combining strip", ssr::normalize("e\xcc\x81", "fr").c_str(), "e");
    ck("c676 norm dakuten distinct", ssr::normalize("が", "ja") == ssr::normalize("か", "ja") ? 1 : 0, 0);
    ck("c676 norm hangul stable", ssr::normalize("그림자", "ko") == ssr::normalize("그림자", "ko") ? 1 : 0, 1);
    ck("c676 norm hangul decomposed", ssr::normalize("그림자", "ko") == "그림자" ? 1 : 0, 0);
    cks("c676 norm zh identity", ssr::normalize("阴影", "zh-CN").c_str(), "阴影");
    ck("c676 norm ar nonempty", ssr::normalize("الظلال", "ar").empty() ? 1 : 0, 0);
    cks("c676 norm ru yo", ssr::normalize("Ёлка", "ru").c_str(), "елка");
    cks("c676 norm ru upper", ssr::normalize("ТЕНИ", "ru").c_str(), "тени");
    cks("c676 norm greek tonos", ssr::normalize("Άλφα", "el").c_str(), "αλφα");
    ck("c676 norm tr dotless match", ssr::normalize("ISIK", "tr") == ssr::normalize("Işık", "tr") ? 1 : 0, 1);
    ck("c676 norm tr dotted match", ssr::normalize("İLETİŞİM", "tr") == ssr::normalize("İletişim", "tr") ? 1 : 0, 1);
    ck("c676 norm en dotted match", ssr::normalize("ILETISIM", "en") == ssr::normalize("İletişim", "en") ? 1 : 0, 1);
    ck("c676 norm tr not en", ssr::normalize("I", "tr") == ssr::normalize("I", "en") ? 1 : 0, 0);
    ck("c676 turkic tr", ssr::isTurkicLocale("tr-TR") ? 1 : 0, 1);
    ck("c676 turkic az", ssr::isTurkicLocale("az") ? 1 : 0, 1);
    ck("c676 turkic en no", ssr::isTurkicLocale("en") ? 1 : 0, 0);
    ck("c676 norm invalid byte", ssr::normalize("\xff", "en").size() == 3 ? 1 : 0, 1);
    cks("c676 norm ascii lower", ssr::normalize("RLVa FPS", "en").c_str(), "rlva fps");
    auto toks676 = ssr::queryTokens("  copia   de\tseguridad ", "es");
    ck("c676 tokens count", (long long)toks676.size(), 3);
    cks("c676 token first", toks676[0].c_str(), "copia");
    ck("c676 tokens empty", (long long)ssr::queryTokens("   ", "en").size(), 0);
    /* D3 filter */
    std::vector<ssr::PanelText> texts676(ssr::panels().size());
    texts676[8].localizedKeywords = "sombras calidad";
    texts676[15].localizedKeywords = "sécurité huella";
    texts676[16].localizedKeywords = "copia de seguridad";
    auto has676 = [](const std::vector<ssr::PanelDescriptor>& v, const char* key) {
      for (const auto& p : v) if (std::string_view(p.key) == key) return 1;
      return 0; };
    ck("c676 filter empty all", (long long)ssr::filterPanels("", "es", texts676).size(), 18);
    ck("c676 filter blank all", (long long)ssr::filterPanels("  ", "es", texts676).size(), 18);
    ck("c676 filter es sombras", has676(ssr::filterPanels("sombras", "es", texts676), "graphics"), 1);
    ck("c676 filter fr accented", has676(ssr::filterPanels("sécurité", "fr", texts676), "security"), 1);
    ck("c676 filter fr unaccented", has676(ssr::filterPanels("securite", "fr", texts676), "security"), 1);
    ck("c676 filter multi token and", has676(ssr::filterPanels("copia seguridad", "es", texts676), "backup_restore_reset"), 1);
    ck("c676 filter multi token miss", has676(ssr::filterPanels("copia sombras", "es", texts676), "backup_restore_reset"), 0);
    ck("c676 filter fallback rlva", has676(ssr::filterPanels("RLVa", "es", texts676), "advanced"), 1);
    ck("c676 filter fallback fps", has676(ssr::filterPanels("FPS", "ja", texts676), "graphics"), 1);
    ck("c676 filter fallback hud", has676(ssr::filterPanels("HUD", "ar", texts676), "hud_overlay_layout"), 1);
    ck("c676 filter no match empty", (long long)ssr::filterPanels("zzzznope", "en", texts676).size(), 0);
    ck("c676 filter order kept", ssr::filterPanels("", "en", texts676)[0].key == std::string("brand_header") ? 1 : 0, 1);
    texts676[8].title = "Gráficos";
    ck("c676 filter title accent", has676(ssr::filterPanels("graficos", "es", texts676), "graphics"), 1);
    texts676[8].subtitle = "30 FPS Eco";
    ck("c676 filter subtitle", has676(ssr::filterPanels("eco", "es", texts676), "graphics"), 1);
    ck("c676 missing count", ssr::missingTextCount(texts676), 15);
    ck("c676 missing short vector", ssr::missingTextCount({}), 18);
    std::vector<ssr::PanelText> full676(ssr::panels().size(), ssr::PanelText{"t", "s", "k"});
    ck("c676 missing none", ssr::missingTextCount(full676), 0);
    /* D4 consumer */
    ssr::SettingsSearch search676;
    search676.setTexts(texts676);
    ck("c676 consumer all results", (long long)search676.results().size(), 18);
    ck("c676 consumer set query", search676.setQuery("sombras") == ssr::SearchVerdict::Applied ? 1 : 0, 1);
    ck("c676 consumer filtered", has676(search676.results(), "graphics"), 1);
    ck("c676 consumer escape clears", search676.escapeClears() ? 1 : 0, 1);
    ck("c676 consumer clear", search676.clear() == ssr::SearchVerdict::Cleared ? 1 : 0, 1);
    ck("c676 consumer cleared all", (long long)search676.results().size(), 18);
    ck("c676 consumer empty clear refused", search676.clear() == ssr::SearchVerdict::RefusedEmptyClear ? 1 : 0, 1);
    ck("c676 consumer escape empty no", search676.escapeClears() ? 1 : 0, 0);
    search676.setQuery("zzzznope");
    ck("c676 consumer empty state", search676.showEmptyState() ? 1 : 0, 1);
    search676.setLocale("fr");
    cks("c676 consumer locale kept query", search676.query().c_str(), "zzzznope");
    cks("c676 consumer locale", search676.locale().c_str(), "fr");
    ck("c676 consumer edits counted", search676.editCount(), 2);
    ck("c676 consumer clears counted", search676.clearCount(), 1);
    ck("c676 consumer missing", search676.missingKeywords(), 15);
    cks("c676 consumer status", search676.statusLine().c_str(),
        "shell.settings.search_status: locale=fr results=0 missing=15");
    search676.teardown();
    ck("c676 consumer teardown query refused",
       search676.setQuery("x") == ssr::SearchVerdict::RefusedTeardown ? 1 : 0, 1);
    ck("c676 consumer teardown clear refused",
       search676.clear() == ssr::SearchVerdict::RefusedTeardown ? 1 : 0, 1);
    ck("c676 consumer teardown locale refused",
       search676.setLocale("en") == ssr::SearchVerdict::RefusedTeardown ? 1 : 0, 1);
    /* wiring pins */
    auto countText676 = [](const std::string& text, const char* needle) { int n=0; std::size_t pos=0; while ((pos=text.find(needle,pos))!=std::string::npos) { n++; pos+=std::strlen(needle); } return n; };
    ck("c676 cmake lists policy", countText676(slurp("CMakeLists.txt"), "SettingsSearchPolicy.h"), 1);
    ck("c676 stub includes policy", countText676(slurp("tools/linkpoint_base_stub.cpp"), "#include \"linkpoint_linux/SettingsSearchPolicy.h\""), 1);
    ck("c676 harness includes policy", countText676(slurp("tools/build_manifest_harness.cpp"), "#include \"linkpoint_linux/SettingsSearchPolicy.h\""), 1);
    ck("c676 doc exists", slurp("docs/C676-SETTINGS-SEARCH-PARAMETERS.md").empty() ? 0 : 1, 1);
    int64_t v = 0;
    ck("c676 abi cycle rc", lp_c676_settingssearch_constant(1, &v), LP_OK);
    ck("c676 abi cycle", v, 676);
    ck("c676 abi panels rc", lp_c676_settingssearch_constant(3, &v), LP_OK);
    ck("c676 abi panels", v, 18);
    ck("c676 abi bad", lp_c676_settingssearch_constant(99, &v), LP_INVALID_ARGUMENT);
    ck("c676 abi null", lp_c676_settingssearch_constant(0, nullptr), LP_INVALID_ARGUMENT);
    const char* str = nullptr;
    ck("c676 abi string rc", lp_c676_settingssearch_string(2, &str), LP_OK);
    cks("c676 abi string val", str, "settings_search_input");
    ck("c676 abi string bad", lp_c676_settingssearch_string(9, &str), LP_INVALID_ARGUMENT);
    int32_t dd = 0;
    for (int k = 0; k < 4; k++) {
      ck("c676 abi decision rc", lp_c676_settingssearch_decision(k, &dd), LP_OK);
      ck("c676 abi decision", dd, 1); }
    ck("c676 abi decision bad", lp_c676_settingssearch_decision(9, &dd), LP_INVALID_ARGUMENT);
    ck("c676 abi plan all", lp_c676_settingssearch_plan(1,1,1,1,1,1,1,1,1,1,&dd), LP_OK);
    ck("c676 abi plan all val", dd, 1);
    ck("c676 abi plan missing", lp_c676_settingssearch_plan(1,1,1,1,1,1,1,1,1,0,&dd), LP_OK);
    ck("c676 abi plan missing val", dd, 0);
  }

  { /* c677 inventory share picker */
    namespace shp = linkpoint::sharepicker;
    ck("c677 cycle", shp::kCycle, 677);
    ck("c677 decisions", shp::kDecisions, 4);
    ck("c677 entry surfaces", shp::kEntrySurfaceCount, 3);
    ck("c677 ok677", shp::sharePickerOk677() ? 1 : 0, 1);
    cks("c677 dialog object", shp::kDialogObjectName, "inventory_share_picker_dialog");
    cks("c677 title key", shp::kTitleKey, "inventory_share_picker_title");
    /* D1 recipient / entry / feedback */
    ck("c677 can open peer", shp::canOpenForRecipient(true, "self", "peer") ? 1 : 0, 1);
    ck("c677 can open disconnected", shp::canOpenForRecipient(false, "self", "peer") ? 1 : 0, 0);
    ck("c677 can open self", shp::canOpenForRecipient(true, "self", "self") ? 1 : 0, 0);
    ck("c677 can open null", shp::canOpenForRecipient(true, "self", shp::kNullUuid) ? 1 : 0, 0);
    ck("c677 can open empty", shp::canOpenForRecipient(true, "self", "") ? 1 : 0, 0);
    ck("c677 im visible peer", shp::entryVisible(shp::EntrySurface::Im, "self", "peer") ? 1 : 0, 1);
    ck("c677 friend visible self", shp::entryVisible(shp::EntrySurface::Friend, "self", "self") ? 1 : 0, 0);
    ck("c677 profile visible self defect not copied", shp::entryVisible(shp::EntrySurface::Profile, "self", "self") ? 1 : 0, 0);
    ck("c677 profile enabled peer", shp::entryEnabled(shp::EntrySurface::Profile, true, "self", "peer") ? 1 : 0, 1);
    ck("c677 profile enabled disconnected", shp::entryEnabled(shp::EntrySurface::Profile, false, "self", "peer") ? 1 : 0, 0);
    cks("c677 name supplied", shp::resolveRecipientName("Taylor", "Known").c_str(), "Taylor");
    cks("c677 name known fallback", shp::resolveRecipientName(" ", "Known").c_str(), "Known");
    cks("c677 name resident fallback", shp::resolveRecipientName("", "").c_str(), "Resident");
    ck("c677 guard disconnected first", shp::guardFor(false, "self", "self") == shp::Guard::Disconnected ? 1 : 0, 1);
    ck("c677 guard invalid", shp::guardFor(true, "self", "self") == shp::Guard::InvalidRecipient ? 1 : 0, 1);
    ck("c677 guard none", shp::guardFor(true, "self", "peer") == shp::Guard::None ? 1 : 0, 1);
    shp::FeedbackChannel chan677;
    shp::FeedbackCursor cur677;
    cur677.seed(chan677);
    auto fb1 = chan677.report("peer", "Offered", false);
    ck("c677 feedback seq1", (long long)fb1.seq, 1);
    ck("c677 feedback consume own", cur677.consume(chan677, "peer").has_value() ? 1 : 0, 1);
    ck("c677 feedback no replay", cur677.consume(chan677, "peer").has_value() ? 1 : 0, 0);
    chan677.report("other", "Elsewhere", false);
    ck("c677 feedback other recipient ignored", cur677.consume(chan677, "peer").has_value() ? 1 : 0, 0);
    shp::FeedbackCursor late677;
    late677.seed(chan677);
    ck("c677 feedback stale seeded out", late677.consume(chan677, "other").has_value() ? 1 : 0, 0);
    auto fb3 = chan677.report("peer", "Failed", true);
    ck("c677 feedback seq monotonic", (long long)fb3.seq, 3);
    auto got677 = cur677.consume(chan677, "peer");
    ck("c677 feedback error flag", got677 && got677->isError ? 1 : 0, 1);
    /* fixture mirroring Android logic tests */
    shp::Inventory inv677;
    inv677.rootId = "root"; inv677.libraryRootId = "lib";
    inv677.folders = {
      {"root", "", "My Inventory", 8}, {"gifts", "root", "Gifts", -1},
      {"trash", "root", "Trash", 14}, {"cof", "root", "Current Outfit", 46},
      {"lib", "", "Library", 8}, {"landmarks", "root", "Landmarks", 3},
      {"notes", "root", "Notecards", 7}, {"clean", "root", "Gift Box", -1},
      {"pending", "root", "Pending Pack", -1}, {"nested", "pending", "Nested", -1},
      {"mixed", "root", "Mixed Pack", -1}, {"linkpack", "root", "Link Pack", -1}};
    const std::uint32_t full677 = shp::kPermCopy | shp::kPermTransfer;
    shp::Item ok677{"i-ok", "gifts", "Welcome Landmark", "", shp::kAssetLandmark, full677};
    shp::Item nocopy677{"i-nc", "gifts", "Rare Sculpture", "", 6, shp::kPermTransfer};
    shp::Item notrans677{"i-nt", "gifts", "Personal HUD", "", 6, shp::kPermCopy};
    shp::Item link677{"i-link", "gifts", "Outfit Link", "", shp::kAssetLink, full677};
    shp::Item trash677{"i-trash", "trash", "Old Notecard", "", shp::kAssetNotecard, full677};
    shp::Item cof677{"i-cof", "cof", "Worn Jacket", "", 5, full677};
    shp::Item lib677{"i-lib", "lib", "Library Texture", "", shp::kAssetTexture, full677};
    inv677.items = {ok677, nocopy677, notrans677, link677, trash677, cof677, lib677,
      {"i-beach", "landmarks", "Sunset Beach", "Tropical cove", shp::kAssetLandmark, full677},
      {"i-club", "notes", "Club Rules", "Welcome info", shp::kAssetNotecard, full677},
      {"i-token", "clean", "Unique Token", "", 6, shp::kPermTransfer},
      {"i-bound", "mixed", "Bound Item", "", 6, shp::kPermCopy},
      {"i-flink", "linkpack", "Inner Link", "", shp::kAssetLink, full677}};
    inv677.loadedFolderIds = {"root", "gifts", "trash", "cof", "lib",
      "landmarks", "notes", "clean", "pending", "mixed", "linkpack"};
    /* D2 browse / search */
    auto browse677 = shp::filterEntries(inv677, "root", "");
    ck("c677 browse not global", browse677.isGlobalSearch ? 1 : 0, 0);
    ck("c677 browse folders", (long long)browse677.folders.size(), 9);
    ck("c677 browse items empty", (long long)browse677.items.size(), 0);
    auto browseGifts = shp::filterEntries(inv677, "gifts", "  ");
    ck("c677 browse gifts items", (long long)browseGifts.items.size(), 4);
    cks("c677 browse sorted first", browseGifts.items[0].name.c_str(), "Outfit Link");
    auto searchBeach = shp::filterEntries(inv677, "root", "sunset");
    ck("c677 search global", searchBeach.isGlobalSearch ? 1 : 0, 1);
    ck("c677 search beach items", (long long)searchBeach.items.size(), 1);
    cks("c677 search beach name", searchBeach.items[0].name.c_str(), "Sunset Beach");
    auto searchDesc = shp::filterEntries(inv677, "root", "TROPICAL");
    ck("c677 search description case", (long long)searchDesc.items.size(), 1);
    auto searchFolder = shp::filterEntries(inv677, "root", "notecard");
    ck("c677 search folder count", (long long)searchFolder.folders.size(), 1);
    cks("c677 search folder name", searchFolder.folders[0].name.c_str(), "Notecards");
    auto searchRoot = shp::filterEntries(inv677, "gifts", "my inventory");
    ck("c677 search excludes root", (long long)searchRoot.folders.size(), 0);
    ck("c677 fetch unloaded", shp::shouldFetchFolder(true, false, 0) ? 1 : 0, 1);
    ck("c677 fetch loaded no", shp::shouldFetchFolder(true, true, 0) ? 1 : 0, 0);
    ck("c677 fetch refresh forces", shp::shouldFetchFolder(true, true, 1) ? 1 : 0, 1);
    ck("c677 fetch disconnected no", shp::shouldFetchFolder(false, false, 1) ? 1 : 0, 0);
    ck("c677 icon texture", shp::iconForAssetType(shp::kAssetTexture) == shp::RowIcon::Texture ? 1 : 0, 1);
    ck("c677 icon material", shp::iconForAssetType(shp::kAssetMaterial) == shp::RowIcon::Material ? 1 : 0, 1);
    ck("c677 icon landmark", shp::iconForAssetType(shp::kAssetLandmark) == shp::RowIcon::Landmark ? 1 : 0, 1);
    ck("c677 icon notecard", shp::iconForAssetType(shp::kAssetNotecard) == shp::RowIcon::Notecard ? 1 : 0, 1);
    ck("c677 icon generic", shp::iconForAssetType(6) == shp::RowIcon::Generic ? 1 : 0, 1);
    auto crumbs677 = inv677.breadcrumbNames("nested");
    ck("c677 breadcrumb depth", (long long)crumbs677.size(), 3);
    cks("c677 breadcrumb leaf", crumbs677[2].c_str(), "Nested");
    /* D3 item evaluation */
    auto evOk = shp::evaluateItem(inv677, ok677);
    ck("c677 item ok can", evOk.canShare ? 1 : 0, 1);
    ck("c677 item ok nocopy no", evOk.requiresNoCopyConfirm ? 1 : 0, 0);
    ck("c677 item ok blocked none", evOk.blocked == shp::BlockReason::None ? 1 : 0, 1);
    auto evNc = shp::evaluateItem(inv677, nocopy677);
    ck("c677 item nocopy can", evNc.canShare ? 1 : 0, 1);
    ck("c677 item nocopy confirm", evNc.requiresNoCopyConfirm ? 1 : 0, 1);
    ck("c677 item notransfer blocked", shp::evaluateItem(inv677, notrans677).blocked == shp::BlockReason::NotTransferable ? 1 : 0, 1);
    ck("c677 item link blocked", shp::evaluateItem(inv677, link677).blocked == shp::BlockReason::LinkItem ? 1 : 0, 1);
    ck("c677 item trash blocked", shp::evaluateItem(inv677, trash677).blocked == shp::BlockReason::TrashItem ? 1 : 0, 1);
    ck("c677 item cof blocked", shp::evaluateItem(inv677, cof677).blocked == shp::BlockReason::CurrentOutfitItem ? 1 : 0, 1);
    ck("c677 item library blocked", shp::evaluateItem(inv677, lib677).blocked == shp::BlockReason::LibraryItem ? 1 : 0, 1);
    cks("c677 link reason text", shp::blockReasonText(shp::BlockReason::LinkItem),
        "Inventory links cannot be shared directly.");
    /* D3 folder evaluation */
    auto evClean = shp::evaluateFolder(inv677, *inv677.folder("clean"));
    ck("c677 folder clean can", evClean.canShare ? 1 : 0, 1);
    ck("c677 folder clean nocopy", evClean.requiresNoCopyConfirm ? 1 : 0, 1);
    ck("c677 folder clean loaded", evClean.hasUnloadedSubtree ? 1 : 0, 0);
    auto evPend = shp::evaluateFolder(inv677, *inv677.folder("pending"));
    ck("c677 folder pending can", evPend.canShare ? 1 : 0, 1);
    ck("c677 folder pending unloaded", evPend.hasUnloadedSubtree ? 1 : 0, 1);
    ck("c677 folder mixed blocked", shp::evaluateFolder(inv677, *inv677.folder("mixed")).blocked == shp::BlockReason::FolderContainsNonTransferable ? 1 : 0, 1);
    ck("c677 folder link blocked", shp::evaluateFolder(inv677, *inv677.folder("linkpack")).blocked == shp::BlockReason::FolderContainsLink ? 1 : 0, 1);
    ck("c677 folder library blocked", shp::evaluateFolder(inv677, *inv677.folder("lib")).canShare ? 1 : 0, 0);
    ck("c677 folder trash blocked", shp::evaluateFolder(inv677, *inv677.folder("trash")).canShare ? 1 : 0, 0);
    ck("c677 folder cof blocked", shp::evaluateFolder(inv677, *inv677.folder("cof")).canShare ? 1 : 0, 0);
    ck("c677 folder root blocked", shp::evaluateFolder(inv677, *inv677.folder("root")).blocked == shp::BlockReason::ProtectedFolder ? 1 : 0, 1);
    ck("c677 folder landmarks protected", shp::evaluateFolder(inv677, *inv677.folder("landmarks")).blocked == shp::BlockReason::ProtectedFolder ? 1 : 0, 1);
    /* D4 consumer */
    shp::SharePicker picker677;
    shp::FeedbackChannel out677;
    ck("c677 open refused disconnected",
       picker677.open(false, "self", "peer", "Taylor", "root") == shp::PickerVerdict::RefusedGuard ? 1 : 0, 1);
    ck("c677 open peer",
       picker677.open(true, "self", "peer", "Taylor", "root") == shp::PickerVerdict::Opened ? 1 : 0, 1);
    ck("c677 open twice refused",
       picker677.open(true, "self", "peer", "Taylor", "root") == shp::PickerVerdict::RefusedAlreadyOpen ? 1 : 0, 1);
    ck("c677 visible browse", (long long)picker677.visible(inv677).folders.size(), 9);
    picker677.setQuery("sunset");
    ck("c677 visible search", (long long)picker677.visible(inv677).items.size(), 1);
    ck("c677 navigate gifts",
       picker677.navigate(inv677, "gifts") == shp::PickerVerdict::Navigated ? 1 : 0, 1);
    cks("c677 navigate clears query", picker677.query().c_str(), "");
    ck("c677 navigate unknown refused",
       picker677.navigate(inv677, "nope") == shp::PickerVerdict::RefusedUnknownFolder ? 1 : 0, 1);
    ck("c677 navigate up",
       picker677.navigateUp(inv677) == shp::PickerVerdict::Navigated ? 1 : 0, 1);
    cks("c677 up at root folder", picker677.currentFolderId().c_str(), "root");
    ck("c677 refresh ok", picker677.refresh() == shp::PickerVerdict::Refreshed ? 1 : 0, 1);
    ck("c677 refresh nonce", picker677.refreshNonce(), 1);
    ck("c677 select blocked item",
       picker677.selectItem(inv677, notrans677) == shp::PickerVerdict::Blocked ? 1 : 0, 1);
    cks("c677 blocked inline", picker677.inlineError().c_str(), "This item is not transferable.");
    ck("c677 select nocopy confirm",
       picker677.selectItem(inv677, nocopy677) == shp::PickerVerdict::ConfirmRequired ? 1 : 0, 1);
    ck("c677 confirm enabled", picker677.confirmEnabled(inv677) ? 1 : 0, 1);
    ck("c677 cancel pending",
       picker677.cancelPending() == shp::PickerVerdict::Cancelled ? 1 : 0, 1);
    ck("c677 select ok dispatch",
       picker677.selectItem(inv677, ok677) == shp::PickerVerdict::DispatchReady ? 1 : 0, 1);
    ck("c677 sending single flight", picker677.sending() ? 1 : 0, 1);
    ck("c677 select while sending refused",
       picker677.selectItem(inv677, ok677) == shp::PickerVerdict::RefusedSending ? 1 : 0, 1);
    ck("c677 cancel while sending refused",
       picker677.cancelPending() == shp::PickerVerdict::RefusedCancelWhileSending ? 1 : 0, 1);
    ck("c677 dispatch failure kept open",
       picker677.completeDispatch(false, "boom", out677) == shp::PickerVerdict::FailedKeptOpen ? 1 : 0, 1);
    ck("c677 failure picker open", picker677.isOpen() ? 1 : 0, 1);
    cks("c677 failure inline", picker677.inlineError().c_str(), "boom");
    ck("c677 failure feedback error", out677.latest && out677.latest->isError ? 1 : 0, 1);
    ck("c677 select folder prefetch",
       picker677.selectFolder(inv677, *inv677.folder("pending")) == shp::PickerVerdict::PrefetchRequired ? 1 : 0, 1);
    ck("c677 verifying", picker677.verifying() ? 1 : 0, 1);
    ck("c677 confirm disabled verifying", picker677.confirmEnabled(inv677) ? 1 : 0, 0);
    ck("c677 confirm refused verifying",
       picker677.confirm(inv677) == shp::PickerVerdict::RefusedVerifying ? 1 : 0, 1);
    ck("c677 prefetch error blocked",
       picker677.completePrefetch(inv677, false, "") == shp::PickerVerdict::Blocked ? 1 : 0, 1);
    cks("c677 prefetch error key", picker677.prefetchError().c_str(),
        "inventory_share_subtree_load_failed");
    ck("c677 cancel after prefetch error",
       picker677.cancelPending() == shp::PickerVerdict::Cancelled ? 1 : 0, 1);
    ck("c677 select folder again prefetch",
       picker677.selectFolder(inv677, *inv677.folder("pending")) == shp::PickerVerdict::PrefetchRequired ? 1 : 0, 1);
    shp::Inventory invLoaded = inv677;
    invLoaded.loadedFolderIds.push_back("nested");
    ck("c677 prefetch complete confirm",
       picker677.completePrefetch(invLoaded, true, "") == shp::PickerVerdict::ConfirmRequired ? 1 : 0, 1);
    shp::Inventory invPoisoned = invLoaded;
    invPoisoned.items.push_back({"i-late", "nested", "Late Bound", "", 6, shp::kPermCopy});
    ck("c677 confirm re-evaluates blocked", picker677.confirmEnabled(invPoisoned) ? 1 : 0, 0);
    ck("c677 confirm poisoned blocked",
       picker677.confirm(invPoisoned) == shp::PickerVerdict::Blocked ? 1 : 0, 1);
    ck("c677 cancel poisoned",
       picker677.cancelPending() == shp::PickerVerdict::Cancelled ? 1 : 0, 1);
    ck("c677 select clean folder confirm",
       picker677.selectFolder(inv677, *inv677.folder("clean")) == shp::PickerVerdict::ConfirmRequired ? 1 : 0, 1);
    ck("c677 confirm dispatch",
       picker677.confirm(inv677) == shp::PickerVerdict::DispatchReady ? 1 : 0, 1);
    ck("c677 dispatch success closes",
       picker677.completeDispatch(true, "Offered \"Gift Box\" to Taylor.", out677) == shp::PickerVerdict::Completed ? 1 : 0, 1);
    ck("c677 closed after success", picker677.isOpen() ? 1 : 0, 0);
    ck("c677 success feedback", out677.latest && !out677.latest->isError ? 1 : 0, 1);
    ck("c677 reopen after close",
       picker677.open(true, "self", "peer", "", "root") == shp::PickerVerdict::Opened ? 1 : 0, 1);
    cks("c677 reopen name resident", picker677.recipientName().c_str(), "Resident");
    picker677.setConnected(false);
    ck("c677 refresh disconnected refused",
       picker677.refresh() == shp::PickerVerdict::RefusedDisconnected ? 1 : 0, 1);
    ck("c677 select guard banner",
       picker677.selectItem(inv677, ok677) == shp::PickerVerdict::GuardBanner ? 1 : 0, 1);
    picker677.teardown(out677);
    ck("c677 teardown closed", picker677.isOpen() ? 1 : 0, 0);
    ck("c677 teardown feedback cleared", out677.latest.has_value() ? 1 : 0, 0);
    cks("c677 status line", picker677.statusLine(inv677).c_str(),
        "shell.inventory.share_picker_status: open=0 folders=0 items=0 sending=0");
    /* wiring pins */
    auto countText677 = [](const std::string& text, const char* needle) { int n=0; std::size_t pos=0; while ((pos=text.find(needle,pos))!=std::string::npos) { n++; pos+=std::strlen(needle); } return n; };
    ck("c677 cmake lists policy", countText677(slurp("CMakeLists.txt"), "InventorySharePickerPolicy.h"), 1);
    ck("c677 stub includes policy", countText677(slurp("tools/linkpoint_base_stub.cpp"), "#include \"linkpoint_linux/InventorySharePickerPolicy.h\""), 1);
    ck("c677 harness includes policy", countText677(slurp("tools/build_manifest_harness.cpp"), "#include \"linkpoint_linux/InventorySharePickerPolicy.h\""), 1);
    ck("c677 doc exists", slurp("docs/C677-INVENTORY-SHARE-PICKER-PARAMETERS.md").empty() ? 0 : 1, 1);
    int64_t v = 0;
    ck("c677 abi cycle rc", lp_c677_sharepicker_constant(1, &v), LP_OK);
    ck("c677 abi cycle", v, 677);
    ck("c677 abi surfaces rc", lp_c677_sharepicker_constant(3, &v), LP_OK);
    ck("c677 abi surfaces", v, 3);
    ck("c677 abi bad", lp_c677_sharepicker_constant(99, &v), LP_INVALID_ARGUMENT);
    ck("c677 abi null", lp_c677_sharepicker_constant(0, nullptr), LP_INVALID_ARGUMENT);
    const char* str = nullptr;
    ck("c677 abi string rc", lp_c677_sharepicker_string(2, &str), LP_OK);
    cks("c677 abi string val", str, "inventory_share_picker_dialog");
    ck("c677 abi string bad", lp_c677_sharepicker_string(9, &str), LP_INVALID_ARGUMENT);
    int32_t dd = 0;
    for (int k = 0; k < 4; k++) {
      ck("c677 abi decision rc", lp_c677_sharepicker_decision(k, &dd), LP_OK);
      ck("c677 abi decision", dd, 1); }
    ck("c677 abi decision bad", lp_c677_sharepicker_decision(9, &dd), LP_INVALID_ARGUMENT);
    ck("c677 abi plan all", lp_c677_sharepicker_plan(1,1,1,1,1,1,1,1,1,1,&dd), LP_OK);
    ck("c677 abi plan all val", dd, 1);
    ck("c677 abi plan missing", lp_c677_sharepicker_plan(1,1,1,1,1,1,1,1,1,0,&dd), LP_OK);
    ck("c677 abi plan missing val", dd, 0);
  }


  { /* c678 outfit inline item actions */
    namespace oi = linkpoint::outfititem;
    ck("c678 cycle", oi::kCycle, 678);
    ck("c678 decisions", oi::kDecisions, 4);
    ck("c678 primary count", oi::kPrimaryActionCount, 5);
    ck("c678 overflow max", oi::kOverflowEntryMax, 4);
    ck("c678 body part asset", oi::kAssetBodyPart, 13);
    ck("c678 link folder asset", oi::kAssetLinkFolder, 25);
    ck("c678 min target", oi::kMinTargetPx, 36);
    ck("c678 ok678", oi::outfitItemOk678() ? 1 : 0, 1);
    cks("c678 list object", oi::kListObjectName, "outfit_contents_list");
    cks("c678 primary object", oi::kPrimaryObjectName, "outfit_item_primary");
    cks("c678 overflow object", oi::kOverflowObjectName, "outfit_item_overflow");
    cks("c678 badge object", oi::kWornBadgeObjectName, "outfit_item_worn_badge");
    cks("c678 status key", oi::kStatusKey, "shell.outfits.item_status");
    cks("c678 key add", oi::primaryActionKey(oi::PrimaryAction::Add), "add");
    cks("c678 key wear", oi::primaryActionKey(oi::PrimaryAction::Wear), "wear");
    cks("c678 key takeoff", oi::primaryActionKey(oi::PrimaryAction::TakeOff), "take_off");
    cks("c678 key detach", oi::primaryActionKey(oi::PrimaryAction::Detach), "detach");
    cks("c678 key none", oi::primaryActionKey(oi::PrimaryAction::None), "none");
    /* D1 resolution */
    oi::ItemInputs shirt; shirt.linkId="l1"; shirt.resolvedTargetId="t1";
    shirt.itemName="Shirt"; shirt.typeLabel="Shirt"; shirt.isWearable=true;
    shirt.wearableLayering=true;
    auto a = oi::resolve(shirt);
    cks("c678 name fallback", a.resolvedName.c_str(), "Shirt");
    cks("c678 type label", a.typeLabel.c_str(), "Shirt");
    ck("c678 shirt wearable", a.isWearable?1:0, 1);
    ck("c678 shirt not attachment", a.isAttachment?1:0, 0);
    ck("c678 shirt not worn", a.isWorn?1:0, 0);
    ck("c678 shirt layering", a.supportsLayering?1:0, 1);
    ck("c678 shirt can add", a.canAdd?1:0, 1);
    ck("c678 shirt can replace", a.canWearReplace?1:0, 1);
    ck("c678 shirt cannot takeoff", a.canTakeOffOrDetach?1:0, 0);
    ck("c678 shirt primary add", (int)a.primaryAction, (int)oi::PrimaryAction::Add);
    ck("c678 shirt can remove", a.canRemoveFromOutfit?1:0, 1);
    oi::ItemInputs named = shirt; named.resolvedName="  Blue Shirt ";
    cks("c678 resolved name wins", oi::resolve(named).resolvedName.c_str(), "  Blue Shirt ");
    oi::ItemInputs blank = shirt; blank.resolvedName="   ";
    cks("c678 blank resolved fallback", oi::resolve(blank).resolvedName.c_str(), "Shirt");
    oi::ItemInputs wornShirt = shirt; wornShirt.wornWearableFound=true;
    auto wa = oi::resolve(wornShirt);
    ck("c678 worn shirt worn", wa.isWorn?1:0, 1);
    ck("c678 worn shirt primary takeoff", (int)wa.primaryAction, (int)oi::PrimaryAction::TakeOff);
    ck("c678 worn shirt can takeoff", wa.canTakeOffOrDetach?1:0, 1);
    ck("c678 worn layering can add", wa.canAdd?1:0, 1);
    ck("c678 worn layering can replace", wa.canWearReplace?1:0, 1);
    oi::ItemInputs shape; shape.linkId="l2"; shape.itemName="Shape";
    shape.isWearable=true; shape.wornWearableFound=true;
    shape.effectiveAssetType=oi::kAssetBodyPart;
    auto b = oi::resolve(shape);
    ck("c678 shape mandatory inferred", b.isMandatoryBodyPart?1:0, 1);
    ck("c678 shape no layering", b.supportsLayering?1:0, 0);
    ck("c678 shape cannot takeoff", b.canTakeOffOrDetach?1:0, 0);
    ck("c678 shape primary takeoff", (int)b.primaryAction, (int)oi::PrimaryAction::TakeOff);
    ck("c678 shape cannot add", b.canAdd?1:0, 0);
    ck("c678 worn nolayer cannot replace", b.canWearReplace?1:0, 0);
    oi::ItemInputs shape2 = shape; shape2.wornWearableFound=false;
    auto b2 = oi::resolve(shape2);
    ck("c678 unworn shape primary wear", (int)b2.primaryAction, (int)oi::PrimaryAction::Wear);
    ck("c678 unworn shape can replace", b2.canWearReplace?1:0, 1);
    oi::ItemInputs typed = shape; typed.wearableMandatory=false;
    typed.wearableLayering=false;
    ck("c678 typed nonmandatory wins", oi::resolve(typed).isMandatoryBodyPart?1:0, 0);
    ck("c678 typed can takeoff", oi::resolve(typed).canTakeOffOrDetach?1:0, 1);
    oi::ItemInputs hud; hud.linkId="l3"; hud.resolvedTargetId="t9";
    hud.itemName="HUD"; hud.attachableObject=true; hud.itemAttached=true;
    auto c = oi::resolve(hud);
    ck("c678 hud attachment", c.isAttachment?1:0, 1);
    ck("c678 hud worn", c.isWorn?1:0, 1);
    ck("c678 hud layering", c.supportsLayering?1:0, 1);
    ck("c678 hud primary detach", (int)c.primaryAction, (int)oi::PrimaryAction::Detach);
    ck("c678 hud can detach", c.canTakeOffOrDetach?1:0, 1);
    oi::ItemInputs hud2 = hud; hud2.itemAttached=false;
    ck("c678 unworn hud primary add", (int)oi::resolve(hud2).primaryAction, (int)oi::PrimaryAction::Add);
    oi::ItemInputs both = hud; both.isWearable=true; both.wornWearableFound=false;
    auto bo = oi::resolve(both);
    ck("c678 wearable beats attachable", bo.isAttachment?1:0, 0);
    ck("c678 wearable worn via wearable", bo.isWorn?1:0, 0);
    oi::ItemInputs note; note.linkId="l4"; note.itemName="Note";
    auto n = oi::resolve(note);
    ck("c678 note primary none", (int)n.primaryAction, (int)oi::PrimaryAction::None);
    ck("c678 note cannot add", n.canAdd?1:0, 0);
    ck("c678 note can remove", n.canRemoveFromOutfit?1:0, 1);
    /* D2 row + overflow */
    ck("c678 mutations connected", oi::mutationsEnabled(true,false)?1:0, 1);
    ck("c678 mutations busy", oi::mutationsEnabled(true,true)?1:0, 0);
    ck("c678 mutations disconnected", oi::mutationsEnabled(false,false)?1:0, 0);
    auto rowA = oi::projectRow(a, true);
    ck("c678 row add visible", rowA.primaryVisible?1:0, 1);
    ck("c678 row add enabled", rowA.primaryEnabled?1:0, 1);
    ck("c678 row add inactive", rowA.primaryActive?1:0, 0);
    ck("c678 row add no badge", rowA.wornBadgeVisible?1:0, 0);
    ck("c678 row overflow enabled", rowA.overflowEnabled?1:0, 1);
    auto rowB = oi::projectRow(b, true);
    ck("c678 row shape badge", rowB.wornBadgeVisible?1:0, 1);
    ck("c678 row shape primary disabled", rowB.primaryEnabled?1:0, 0);
    ck("c678 row shape mandatory announced", rowB.mandatoryStateAnnounced?1:0, 1);
    auto rowC = oi::projectRow(c, false);
    ck("c678 row gated primary disabled", rowC.primaryEnabled?1:0, 0);
    ck("c678 row gated overflow disabled", rowC.overflowEnabled?1:0, 0);
    ck("c678 row none hidden", oi::projectRow(n,true).primaryVisible?1:0, 0);
    auto menuC = oi::overflowMenu(c, true);
    ck("c678 menu hud size", (long long)menuC.size(), 4);
    ck("c678 menu hud first add", (int)menuC[0].entry, (int)oi::OverflowEntry::Add);
    ck("c678 menu hud replace label", menuC[1].replaceLabel?1:0, 1);
    ck("c678 menu hud detach label", menuC[2].detachLabel?1:0, 1);
    ck("c678 menu hud remove destructive", menuC[3].destructive?1:0, 1);
    ck("c678 menu hud all enabled", (menuC[0].enabled&&menuC[1].enabled&&menuC[2].enabled&&menuC[3].enabled)?1:0, 1);
    auto menuB = oi::overflowMenu(b, true);
    ck("c678 menu shape size", (long long)menuB.size(), 2);
    ck("c678 menu shape unequip disabled", menuB[0].enabled?1:0, 0);
    ck("c678 menu shape remove enabled", menuB[1].enabled?1:0, 1);
    auto menuN = oi::overflowMenu(n, true);
    ck("c678 menu note size", (long long)menuN.size(), 1);
    ck("c678 menu note remove only", (int)menuN[0].entry, (int)oi::OverflowEntry::Remove);
    auto menuGated = oi::overflowMenu(c, false);
    ck("c678 menu gated all disabled", (!menuGated[0].enabled&&!menuGated[3].enabled)?1:0, 1);
    /* D3 contents */
    std::vector<oi::ContentEntry> entries={{"a",24},{"b",oi::kAssetLinkFolder},{"c",5},{"d",oi::kAssetLinkFolder}};
    ck("c678 visible contents", (long long)oi::visibleContents(entries).size(), 2);
    ck("c678 contents loading", (int)oi::contentsState(true,0), (int)oi::ContentsState::Loading);
    ck("c678 contents loading wins", (int)oi::contentsState(true,3), (int)oi::ContentsState::Loading);
    ck("c678 contents empty", (int)oi::contentsState(false,0), (int)oi::ContentsState::Empty);
    ck("c678 contents rows", (int)oi::contentsState(false,2), (int)oi::ContentsState::Rows);
    /* D4 dispatch */
    auto planRemove = oi::planDispatch(hud, c, oi::OverflowEntry::Remove, true);
    ck("c678 plan remove kind", (int)planRemove.dispatch, (int)oi::Dispatch::Remove);
    cks("c678 plan remove link id", planRemove.targetId.c_str(), "l3");
    ck("c678 plan gated refused", (int)oi::planDispatch(hud,c,oi::OverflowEntry::Remove,false).dispatch, (int)oi::Dispatch::Refused);
    ck("c678 plan add kind", (int)oi::planPrimary(shirt,a,true).dispatch, (int)oi::Dispatch::WearAdd);
    ck("c678 plan add not replace", oi::planPrimary(shirt,a,true).replace?1:0, 0);
    ck("c678 plan wear replace", oi::planPrimary(shape2,b2,true).replace?1:0, 1);
    ck("c678 plan detach kind", (int)oi::planPrimary(hud,c,true).dispatch, (int)oi::Dispatch::Unequip);
    ck("c678 plan mandatory refused", (int)oi::planPrimary(shape,b,true).dispatch, (int)oi::Dispatch::Refused);
    ck("c678 plan none refused", (int)oi::planPrimary(note,n,true).dispatch, (int)oi::Dispatch::Refused);
    cks("c678 outcome wearing", oi::outcomeText("",oi::Dispatch::WearReplace,"Shirt").c_str(), "Wearing Shirt");
    cks("c678 outcome added", oi::outcomeText("",oi::Dispatch::WearAdd,"Shirt").c_str(), "Added Shirt");
    cks("c678 outcome detail wins", oi::outcomeText("Done",oi::Dispatch::WearAdd,"Shirt").c_str(), "Done");
    cks("c678 outcome detached", oi::unequipOutcomeText("",true,"HUD").c_str(), "Detached HUD");
    cks("c678 outcome took off", oi::unequipOutcomeText("",false,"Shirt").c_str(), "Took off Shirt");
    /* manifest + ABI */
    auto countText678 = [](const std::string& hay, const std::string& needle){
      long long cnt=0; size_t pos=0;
      while((pos=hay.find(needle,pos))!=std::string::npos){cnt++;pos+=needle.size();}
      return cnt; };
    ck("c678 cmake lists policy", countText678(slurp("CMakeLists.txt"), "OutfitItemActionsPolicy.h"), 1);
    ck("c678 stub includes policy", countText678(slurp("tools/linkpoint_base_stub.cpp"), "#include \"linkpoint_linux/OutfitItemActionsPolicy.h\""), 1);
    ck("c678 harness includes policy", countText678(slurp("tools/build_manifest_harness.cpp"), "#include \"linkpoint_linux/OutfitItemActionsPolicy.h\""), 1);
    ck("c678 doc exists", slurp("docs/C678-OUTFIT-ITEM-ACTIONS-PARAMETERS.md").empty()?0:1, 1);
    int64_t v=0;
    ck("c678 abi cycle rc", lp_c678_outfititem_constant(1,&v), LP_OK);
    ck("c678 abi cycle", v, 678);
    ck("c678 abi primaries rc", lp_c678_outfititem_constant(3,&v), LP_OK);
    ck("c678 abi primaries", v, 5);
    ck("c678 abi bad", lp_c678_outfititem_constant(99,&v), LP_INVALID_ARGUMENT);
    ck("c678 abi null", lp_c678_outfititem_constant(0,nullptr), LP_INVALID_ARGUMENT);
    const char* str=nullptr;
    ck("c678 abi string rc", lp_c678_outfititem_string(2,&str), LP_OK);
    cks("c678 abi string val", str, "outfit_contents_list");
    ck("c678 abi string bad", lp_c678_outfititem_string(9,&str), LP_INVALID_ARGUMENT);
    int32_t dd=0;
    for (int k=0;k<4;k++){
      ck("c678 abi decision rc", lp_c678_outfititem_decision(k,&dd), LP_OK);
      ck("c678 abi decision", dd, 1); }
    ck("c678 abi decision bad", lp_c678_outfititem_decision(9,&dd), LP_INVALID_ARGUMENT);
    ck("c678 abi plan all", lp_c678_outfititem_plan(1,1,1,1,1,1,1,1,1,1,&dd), LP_OK);
    ck("c678 abi plan all val", dd, 1);
    ck("c678 abi plan missing", lp_c678_outfititem_plan(1,1,1,1,1,1,1,1,1,0,&dd), LP_OK);
    ck("c678 abi plan missing val", dd, 0);
  }


  { /* c679 J2K SIZ guard + cap re-decode */
    namespace j2 = linkpoint::j2ksiz;
    ck("c679 cycle", j2::kCycle, 679);
    ck("c679 decisions", j2::kDecisions, 4);
    ck("c679 max components", j2::kMaxComponents, 4);
    ck("c679 max precision", j2::kMaxPrecision, 16);
    ck("c679 max tiles", (long long)j2::kMaxTiles, 4096);
    ck("c679 default pixels", (long long)j2::kDefaultMaxPixels, 16LL*1024*1024);
    ck("c679 ok679", j2::j2kSizOk679()?1:0, 1);
    cks("c679 status key", j2::kStatusKey, "shell.texture.j2k_status");
    cks("c679 diag object", j2::kDiagnosticsObjectName, "texture_diagnostics");
    cks("c679 key ok", j2::statusKey(j2::Status::Ok), "ok");
    cks("c679 key invalid", j2::statusKey(j2::Status::InvalidInput), "invalid_input");
    cks("c679 key unsupported", j2::statusKey(j2::Status::Unsupported), "unsupported");
    cks("c679 key large", j2::statusKey(j2::Status::ImageTooLarge), "image_too_large");
    cks("c679 key decode", j2::statusKey(j2::Status::DecodeError), "decode_error");
    auto be16=[](std::vector<uint8_t>&o,uint16_t v){o.push_back(uint8_t(v>>8));o.push_back(uint8_t(v));};
    auto be32=[](std::vector<uint8_t>&o,uint32_t v){o.push_back(uint8_t(v>>24));o.push_back(uint8_t(v>>16));o.push_back(uint8_t(v>>8));o.push_back(uint8_t(v));};
    auto siz=[&](uint32_t xs,uint32_t ys,uint32_t xo,uint32_t yo,uint32_t xt,uint32_t yt,
                 uint32_t xto,uint32_t yto,uint16_t cs,uint8_t prec,uint8_t dx,uint8_t dy,
                 int entries=-1){
      int e = entries<0?cs:entries;
      std::vector<uint8_t> o; be16(o,0xFF4F); be16(o,0xFF51);
      be16(o,uint16_t(38+e*3)); be16(o,0);
      be32(o,xs);be32(o,ys);be32(o,xo);be32(o,yo);be32(o,xt);be32(o,yt);be32(o,xto);be32(o,yto);
      be16(o,cs);
      for(int i=0;i<e;i++){o.push_back(uint8_t((prec-1)&0x7F));o.push_back(dx);o.push_back(dy);}
      be16(o,0xFFD9); return o; };
    const int64_t LIM=j2::kDefaultMaxPixels;
    auto good=siz(128,64,0,0,128,64,0,0,3,8,1,1);
    j2::SizDescriptor d;
    ck("c679 good ok",(int)j2::validateSiz(good,LIM,&d),(int)j2::Status::Ok);
    ck("c679 good w",(long long)d.width,128);
    ck("c679 good h",(long long)d.height,64);
    ck("c679 good tiles x",(long long)d.tilesX,1);
    ck("c679 good tiles y",(long long)d.tilesY,1);
    ck("c679 good comps",d.components,3);
    ck("c679 good prec",d.maxPrecision,8);
    ck("c679 offset ok",(int)j2::validateSiz(siz(160,96,32,32,128,64,0,0,4,16,1,1),LIM,&d),(int)j2::Status::Ok);
    ck("c679 offset w",(long long)d.width,128);
    ck("c679 offset tiles",(long long)(d.tilesX*d.tilesY),4);
    ck("c679 offset prec16",d.maxPrecision,16);
    ck("c679 1 comp ok",(int)j2::validateSiz(siz(64,64,0,0,64,64,0,0,1,8,1,1),LIM),(int)j2::Status::Ok);
    ck("c679 tiles 4096 ok",(int)j2::validateSiz(siz(64,64,0,0,1,1,0,0,3,8,1,1),LIM),(int)j2::Status::Ok);
    /* hostile: tiles */
    ck("c679 tiles 65x65",(int)j2::validateSiz(siz(65,65,0,0,1,1,0,0,3,8,1,1),LIM),(int)j2::Status::Unsupported);
    ck("c679 tiles 128",(int)j2::validateSiz(siz(128,128,0,0,1,1,0,0,3,8,1,1),LIM),(int)j2::Status::Unsupported);
    /* hostile: components / precision / subsample */
    ck("c679 0 comps",(int)j2::validateSiz(siz(64,64,0,0,64,64,0,0,0,8,1,1,0),LIM),(int)j2::Status::Unsupported);
    ck("c679 5 comps",(int)j2::validateSiz(siz(64,64,0,0,64,64,0,0,5,8,1,1),LIM),(int)j2::Status::Unsupported);
    ck("c679 65535 comps",(int)j2::validateSiz(siz(64,64,0,0,64,64,0,0,65535,8,1,1,3),LIM),(int)j2::Status::Unsupported);
    ck("c679 short table",(int)j2::validateSiz(siz(64,64,0,0,64,64,0,0,3,8,1,1,2),LIM),(int)j2::Status::InvalidInput);
    ck("c679 prec17",(int)j2::validateSiz(siz(64,64,0,0,64,64,0,0,3,17,1,1),LIM),(int)j2::Status::Unsupported);
    ck("c679 dx2",(int)j2::validateSiz(siz(64,64,0,0,64,64,0,0,3,8,2,1),LIM),(int)j2::Status::Unsupported);
    ck("c679 dy2",(int)j2::validateSiz(siz(64,64,0,0,64,64,0,0,3,8,1,2),LIM),(int)j2::Status::Unsupported);
    /* hostile: pixels */
    ck("c679 5000sq",(int)j2::validateSiz(siz(5000,5000,0,0,5000,5000,0,0,3,8,1,1),LIM),(int)j2::Status::ImageTooLarge);
    ck("c679 65536sq",(int)j2::validateSiz(siz(65536,65536,0,0,65536,65536,0,0,3,8,1,1),LIM),(int)j2::Status::ImageTooLarge);
    ck("c679 extreme",(int)j2::validateSiz(siz(0x7FFFFFFFu,0x7FFFFFFFu,0,0,0x7FFFFFFFu,0x7FFFFFFFu,0,0,3,8,1,1),LIM),(int)j2::Status::ImageTooLarge);
    ck("c679 exact limit ok",(int)j2::validateSiz(siz(4096,4096,0,0,4096,4096,0,0,3,8,1,1),LIM),(int)j2::Status::Ok);
    ck("c679 limit+1",(int)j2::validateSiz(siz(4097,4096,0,0,4097,4096,0,0,3,8,1,1),LIM),(int)j2::Status::ImageTooLarge);
    ck("c679 zero limit collapses",(int)j2::validateSiz(good,0),(int)j2::Status::ImageTooLarge);
    ck("c679 neg limit collapses",(int)j2::validateSiz(good,-5),(int)j2::Status::ImageTooLarge);
    /* geometry */
    ck("c679 zero tile x",(int)j2::validateSiz(siz(64,64,0,0,0,64,0,0,3,8,1,1),LIM),(int)j2::Status::InvalidInput);
    ck("c679 zero tile y",(int)j2::validateSiz(siz(64,64,0,0,64,0,0,0,3,8,1,1),LIM),(int)j2::Status::InvalidInput);
    ck("c679 xo>=xs",(int)j2::validateSiz(siz(64,64,64,0,64,64,0,0,3,8,1,1),LIM),(int)j2::Status::InvalidInput);
    ck("c679 yo>=ys",(int)j2::validateSiz(siz(64,64,0,64,64,64,0,0,3,8,1,1),LIM),(int)j2::Status::InvalidInput);
    ck("c679 xto>xo",(int)j2::validateSiz(siz(128,64,32,0,128,64,64,0,3,8,1,1),LIM),(int)j2::Status::InvalidInput);
    ck("c679 origin past first tile",(int)j2::validateSiz(siz(256,64,128,0,128,64,0,0,3,8,1,1),LIM),(int)j2::Status::InvalidInput);
    /* framing */
    ck("c679 empty",(int)j2::validateSiz(std::vector<uint8_t>{},LIM),(int)j2::Status::InvalidInput);
    ck("c679 null",(int)j2::validateSiz(nullptr,10,LIM),(int)j2::Status::InvalidInput);
    ck("c679 bad soc",(int)j2::validateSiz(std::vector<uint8_t>{1,2,3,4},LIM),(int)j2::Status::InvalidInput);
    ck("c679 soc only",(int)j2::validateSiz(std::vector<uint8_t>{0xFF,0x4F},LIM),(int)j2::Status::InvalidInput);
    ck("c679 eoc before siz",(int)j2::validateSiz(std::vector<uint8_t>{0xFF,0x4F,0xFF,0xD9},LIM),(int)j2::Status::InvalidInput);
    ck("c679 sot before siz",(int)j2::validateSiz(std::vector<uint8_t>{0xFF,0x4F,0xFF,0x90,0,0},LIM),(int)j2::Status::InvalidInput);
    { auto t=good; t[4]=0; t[5]=1;
      ck("c679 seglen<2",(int)j2::validateSiz(t,LIM),(int)j2::Status::InvalidInput); }
    { auto t=good; t[4]=0xFF; t[5]=0xFF;
      ck("c679 seglen past end",(int)j2::validateSiz(t,LIM),(int)j2::Status::InvalidInput); }
    { std::vector<uint8_t> t={0xFF,0x4F,0xFF,0x01,0xFF,0x30};
      t.insert(t.end(),good.begin()+2,good.end());
      ck("c679 tem+reserved skipped",(int)j2::validateSiz(t,LIM),(int)j2::Status::Ok); }
    { std::vector<uint8_t> t={0xFF,0x4F,0xFF,0x52,0,4,1,2};
      t.insert(t.end(),good.begin()+2,good.end());
      ck("c679 cod before siz skipped",(int)j2::validateSiz(t,LIM),(int)j2::Status::Ok); }
    /* D2 cap re-decode */
    j2::CacheEntry e; e.present=true; e.targetMaxDimension=64; e.hasRawBytes=true;
    auto dec=j2::decideRequest(e,128,std::nullopt);
    ck("c679 cap raise redecode",(int)dec.action,(int)j2::RequestAction::RedecodeFromRaw);
    ck("c679 cap raise records",dec.recordRequestedTarget?1:0,1);
    dec=j2::decideRequest(e,64,std::nullopt);
    ck("c679 at cap serves",(int)dec.action,(int)j2::RequestAction::ServeExisting);
    ck("c679 first record",dec.recordRequestedTarget?1:0,1);
    dec=j2::decideRequest(e,32,64);
    ck("c679 below prev serves",(int)dec.action,(int)j2::RequestAction::ServeExisting);
    ck("c679 no record on decrease",dec.recordRequestedTarget?1:0,0);
    dec=j2::decideRequest(e,64,32);
    ck("c679 record on increase",dec.recordRequestedTarget?1:0,1);
    j2::CacheEntry prev=e; prev.isPreviewMip=true;
    ck("c679 preview redecode",(int)j2::decideRequest(prev,64,std::nullopt).action,(int)j2::RequestAction::RedecodeFromRaw);
    j2::CacheEntry noraw=e; noraw.hasRawBytes=false;
    ck("c679 below cap no raw fetch",(int)j2::decideRequest(noraw,128,std::nullopt).action,(int)j2::RequestAction::Fetch);
    j2::CacheEntry fail=e; fail.completedFailure=true;
    dec=j2::decideRequest(fail,128,std::nullopt);
    ck("c679 failure short-circuits",(int)dec.action,(int)j2::RequestAction::ServeFailure);
    ck("c679 failure no record",dec.recordRequestedTarget?1:0,0);
    ck("c679 absent fetch",(int)j2::decideRequest(j2::CacheEntry{},128,std::nullopt).action,(int)j2::RequestAction::Fetch);
    /* D3 plan + finish */
    auto plan=j2::planDecode(good,-3,LIM);
    ck("c679 plan ok",(int)plan.sizStatus,(int)j2::Status::Ok);
    ck("c679 plan decoder runs",plan.decoderMayRun?1:0,1);
    ck("c679 discard clamps",plan.effectiveDiscardLevels,0);
    ck("c679 discard keeps",j2::planDecode(good,2,LIM).effectiveDiscardLevels,2);
    auto badPlan=j2::planDecode(siz(65,65,0,0,1,1,0,0,3,8,1,1),0,LIM);
    ck("c679 bad plan status",(int)badPlan.sizStatus,(int)j2::Status::Unsupported);
    ck("c679 bad plan decoder blocked",badPlan.decoderMayRun?1:0,0);
    j2::DecodeMeta meta{128,64,3};
    ck("c679 finish ok",(int)j2::finishDecode(false,true,&meta),(int)j2::Status::Ok);
    ck("c679 finish ok meta",meta.width,128);
    ck("c679 finish threw",(int)j2::finishDecode(true,true,&meta),(int)j2::Status::DecodeError);
    ck("c679 threw meta zeroed",meta.width+meta.height+meta.components,0);
    meta={9,9,9};
    ck("c679 finish failed",(int)j2::finishDecode(false,false,&meta),(int)j2::Status::DecodeError);
    ck("c679 failed meta zeroed",meta.width,0);
    ck("c679 finish null meta",(int)j2::finishDecode(true,false,nullptr),(int)j2::Status::DecodeError);
    /* D4 consumer */
    j2::J2kGuardConsumer cons;
    ck("c679 cons ok",(int)cons.guard(good,LIM),(int)j2::Status::Ok);
    ck("c679 cons unsupported",(int)cons.guard(siz(65,65,0,0,1,1,0,0,3,8,1,1),LIM),(int)j2::Status::Unsupported);
    ck("c679 cons large",(int)cons.guard(siz(5000,5000,0,0,5000,5000,0,0,3,8,1,1),LIM),(int)j2::Status::ImageTooLarge);
    ck("c679 cons invalid",(int)cons.guard(std::vector<uint8_t>{1,2},LIM),(int)j2::Status::InvalidInput);
    ck("c679 cons counts",(long long)(cons.validatedOk+cons.rejectedUnsupported+cons.rejectedTooLarge+cons.rejectedInvalid),4);
    cons.request(e,128,std::nullopt);
    cons.request(j2::CacheEntry{},128,std::nullopt);
    ck("c679 cons redecode count",(long long)cons.redecodeFromRaw,1);
    ck("c679 cons fetch count",(long long)cons.fetches,1);
    ck("c679 status line",cons.statusLine().find("ok=1")!=std::string::npos?1:0,1);
    ck("c679 status line key",cons.statusLine().find(j2::kStatusKey)!=std::string::npos?1:0,1);
    cons.teardown();
    ck("c679 teardown refuses",(int)cons.guard(good,LIM),(int)j2::Status::DecodeError);
    /* manifest + ABI */
    auto countText679=[](const std::string& hay,const std::string& needle){
      long long cnt=0; size_t pos=0;
      while((pos=hay.find(needle,pos))!=std::string::npos){cnt++;pos+=needle.size();}
      return cnt; };
    ck("c679 cmake lists policy",countText679(slurp("CMakeLists.txt"),"J2kSizGuardPolicy.h"),1);
    ck("c679 stub includes policy",countText679(slurp("tools/linkpoint_base_stub.cpp"),"#include \"linkpoint_linux/J2kSizGuardPolicy.h\""),1);
    ck("c679 harness includes policy",countText679(slurp("tools/build_manifest_harness.cpp"),"#include \"linkpoint_linux/J2kSizGuardPolicy.h\""),1);
    ck("c679 doc exists",slurp("docs/C679-J2K-SIZ-GUARD-PARAMETERS.md").empty()?0:1,1);
    int64_t v=0;
    ck("c679 abi cycle rc",lp_c679_j2ksiz_constant(1,&v),LP_OK);
    ck("c679 abi cycle",v,679);
    ck("c679 abi tiles rc",lp_c679_j2ksiz_constant(3,&v),LP_OK);
    ck("c679 abi tiles",v,4096);
    ck("c679 abi bad",lp_c679_j2ksiz_constant(99,&v),LP_INVALID_ARGUMENT);
    ck("c679 abi null",lp_c679_j2ksiz_constant(0,nullptr),LP_INVALID_ARGUMENT);
    const char* str=nullptr;
    ck("c679 abi string rc",lp_c679_j2ksiz_string(2,&str),LP_OK);
    cks("c679 abi string val",str,"texture_diagnostics");
    ck("c679 abi string bad",lp_c679_j2ksiz_string(9,&str),LP_INVALID_ARGUMENT);
    int32_t dd=0;
    for(int k=0;k<4;k++){
      ck("c679 abi decision rc",lp_c679_j2ksiz_decision(k,&dd),LP_OK);
      ck("c679 abi decision",dd,1); }
    ck("c679 abi decision bad",lp_c679_j2ksiz_decision(9,&dd),LP_INVALID_ARGUMENT);
    ck("c679 abi plan all",lp_c679_j2ksiz_plan(1,1,1,1,1,1,1,1,1,1,&dd),LP_OK);
    ck("c679 abi plan all val",dd,1);
    ck("c679 abi plan missing",lp_c679_j2ksiz_plan(1,1,1,1,1,1,1,1,1,0,&dd),LP_OK);
    ck("c679 abi plan missing val",dd,0);
  }


  { /* c680 outfit remove link guard */
    namespace orm = linkpoint::outfitremove;
    namespace oi2 = linkpoint::outfititem;
    ck("c680 cycle", orm::kCycle, 680);
    ck("c680 decisions", orm::kDecisions, 4);
    ck("c680 asset link", orm::kAssetLink, 24);
    ck("c680 asset link folder", orm::kAssetLinkFolder, 25);
    ck("c680 asset notecard", orm::kAssetNotecard, 7);
    ck("c680 ok680", orm::outfitRemoveOk680()?1:0, 1);
    cks("c680 status key", orm::kStatusKey, "shell.outfits.remove_status");
    cks("c680 overflow object", orm::kOverflowObjectName, "outfit_item_overflow");
    cks("c680 remove object", orm::kRemoveObjectName, "outfit_item_menu_remove");
    /* D1 classification */
    ck("c680 classify link", (int)orm::classify(24), (int)orm::EntryKind::Link);
    ck("c680 classify folder", (int)orm::classify(25), (int)orm::EntryKind::LinkFolder);
    ck("c680 classify clothing", (int)orm::classify(5), (int)orm::EntryKind::Original);
    ck("c680 classify notecard", (int)orm::classify(7), (int)orm::EntryKind::Original);
    ck("c680 classify bodypart", (int)orm::classify(13), (int)orm::EntryKind::Original);
    ck("c680 classify unknown", (int)orm::classify(-1), (int)orm::EntryKind::Unknown);
    cks("c680 kind link", orm::entryKindKey(orm::EntryKind::Link), "link");
    cks("c680 kind folder", orm::entryKindKey(orm::EntryKind::LinkFolder), "link_folder");
    cks("c680 kind original", orm::entryKindKey(orm::EntryKind::Original), "original");
    cks("c680 kind unknown", orm::entryKindKey(orm::EntryKind::Unknown), "unknown");
    ck("c680 can remove link", orm::canRemoveFromOutfit(24)?1:0, 1);
    ck("c680 can remove folder", orm::canRemoveFromOutfit(25)?1:0, 0);
    ck("c680 can remove clothing", orm::canRemoveFromOutfit(5)?1:0, 0);
    ck("c680 can remove unknown", orm::canRemoveFromOutfit(-1)?1:0, 0);
    /* D1 resolution: original wearable (Android case 10) */
    oi2::ItemInputs jacket; jacket.linkId="orig1";
    jacket.resolvedTargetId="tgt1"; jacket.itemName="Jacket";
    jacket.isWearable=true; jacket.wearableLayering=true;
    auto orig = orm::resolveGuarded(jacket, 5);
    ck("c680 orig wearable", orig.isWearable?1:0, 1);
    ck("c680 orig primary add", (int)orig.primaryAction, (int)oi2::PrimaryAction::Add);
    ck("c680 orig can add", orig.canAdd?1:0, 1);
    ck("c680 orig can wear replace", orig.canWearReplace?1:0, 1);
    ck("c680 orig cannot remove", orig.canRemoveFromOutfit?1:0, 0);
    ck("c680 orig has overflow", orm::hasOverflowActions(orig)?1:0, 1);
    ck("c680 orig state overflow", orig.hasOverflowActions()?1:0, 1);
    /* D1 resolution: link entry to same jacket */
    auto link = orm::resolveGuarded(jacket, 24);
    ck("c680 link can remove", link.canRemoveFromOutfit?1:0, 1);
    ck("c680 link primary add", (int)link.primaryAction, (int)oi2::PrimaryAction::Add);
    ck("c680 link has overflow", orm::hasOverflowActions(link)?1:0, 1);
    /* resolved target type never authorises */
    oi2::ItemInputs sneaky=jacket; sneaky.effectiveAssetType=24;
    ck("c680 target type no auth", orm::resolveGuarded(sneaky,5).canRemoveFromOutfit?1:0, 0);
    oi2::ItemInputs sneaky2=jacket; sneaky2.effectiveAssetType=5;
    ck("c680 link entry auth", orm::resolveGuarded(sneaky2,24).canRemoveFromOutfit?1:0, 1);
    /* D2 non-wearable original (Android case 11) */
    oi2::ItemInputs note; note.linkId="note1"; note.itemName="Instructions";
    auto n = orm::resolveGuarded(note, orm::kAssetNotecard);
    ck("c680 note not wearable", n.isWearable?1:0, 0);
    ck("c680 note not attachment", n.isAttachment?1:0, 0);
    ck("c680 note primary none", (int)n.primaryAction, (int)oi2::PrimaryAction::None);
    ck("c680 note cannot add", n.canAdd?1:0, 0);
    ck("c680 note cannot wear", n.canWearReplace?1:0, 0);
    ck("c680 note cannot unequip", n.canTakeOffOrDetach?1:0, 0);
    ck("c680 note cannot remove", n.canRemoveFromOutfit?1:0, 0);
    ck("c680 note no overflow", orm::hasOverflowActions(n)?1:0, 0);
    auto noteRow = orm::projectRowGuard(n, true);
    ck("c680 note primary hidden", noteRow.primaryVisible?1:0, 0);
    ck("c680 note overflow hidden", noteRow.overflowVisible?1:0, 0);
    ck("c680 note overflow disabled", noteRow.overflowEnabled?1:0, 0);
    ck("c680 note remove hidden", noteRow.removeEntryVisible?1:0, 0);
    ck("c680 note menu empty", (long long)noteRow.overflowEntryCount, 0);
    /* D2 row projection original wearable */
    auto origRow = orm::projectRowGuard(orig, true);
    ck("c680 orig primary visible", origRow.primaryVisible?1:0, 1);
    ck("c680 orig overflow visible", origRow.overflowVisible?1:0, 1);
    ck("c680 orig overflow enabled", origRow.overflowEnabled?1:0, 1);
    ck("c680 orig remove hidden", origRow.removeEntryVisible?1:0, 0);
    ck("c680 orig menu count", (long long)origRow.overflowEntryCount, 2);
    auto origMenu = oi2::overflowMenu(orig, true);
    ck("c680 orig menu add first", (int)origMenu[0].entry, (int)oi2::OverflowEntry::Add);
    ck("c680 orig menu wear second", (int)origMenu[1].entry, (int)oi2::OverflowEntry::WearReplace);
    /* D2 link row */
    auto linkRow = orm::projectRowGuard(link, true);
    ck("c680 link overflow visible", linkRow.overflowVisible?1:0, 1);
    ck("c680 link remove visible", linkRow.removeEntryVisible?1:0, 1);
    ck("c680 link menu count", (long long)linkRow.overflowEntryCount, 3);
    auto linkMenu = oi2::overflowMenu(link, true);
    ck("c680 link menu remove last", (int)linkMenu[2].entry, (int)oi2::OverflowEntry::Remove);
    ck("c680 link menu remove destructive", linkMenu[2].destructive?1:0, 1);
    /* mutations gate: visible but disabled */
    auto gatedRow = orm::projectRowGuard(link, false);
    ck("c680 gated overflow visible", gatedRow.overflowVisible?1:0, 1);
    ck("c680 gated overflow disabled", gatedRow.overflowEnabled?1:0, 0);
    /* worn original: overflow via isWorn, still no remove */
    oi2::ItemInputs worn=jacket; worn.wornWearableFound=true;
    auto wornOrig = orm::resolveGuarded(worn, 5);
    ck("c680 worn orig is worn", wornOrig.isWorn?1:0, 1);
    ck("c680 worn orig cannot remove", wornOrig.canRemoveFromOutfit?1:0, 0);
    ck("c680 worn orig has overflow", orm::hasOverflowActions(wornOrig)?1:0, 1);
    /* c678 amendment: default entry type is link */
    oi2::ItemInputs legacy=jacket;
    ck("c680 legacy default link", oi2::resolve(legacy).canRemoveFromOutfit?1:0, 1);
    legacy.entryAssetType=5;
    ck("c680 legacy explicit original", oi2::resolve(legacy).canRemoveFromOutfit?1:0, 0);
    ck("c680 c678 row overflow hidden", oi2::projectRow(n,true).overflowVisible?1:0, 0);
    ck("c680 c678 dispatch remove original refused",
       (int)oi2::planDispatch(legacy, oi2::resolve(legacy), oi2::OverflowEntry::Remove, true).dispatch,
       (int)oi2::Dispatch::Refused);
    oi2::ItemInputs linkIn=jacket; linkIn.entryAssetType=24;
    auto linkPlan = oi2::planDispatch(linkIn, oi2::resolve(linkIn), oi2::OverflowEntry::Remove, true);
    ck("c680 c678 dispatch remove link", (int)linkPlan.dispatch, (int)oi2::Dispatch::Remove);
    cks("c680 c678 dispatch link id", linkPlan.targetId.c_str(), "orig1");
    /* D3 execution guard */
    auto rej = orm::planRemove("orig1", 5, true, "Removed", "Could not remove");
    ck("c680 rej outcome", (int)rej.outcome, (int)orm::RemoveOutcome::RejectedNonLink);
    ck("c680 rej no invoke", rej.invokeRemove?1:0, 0);
    ck("c680 rej is error", rej.isError?1:0, 1);
    cks("c680 rej text", rej.statusText.c_str(), "Could not remove");
    auto rejOff = orm::planRemove("orig1", 5, false, "Removed", "Could not remove");
    ck("c680 rej before connected", (int)rejOff.outcome, (int)orm::RemoveOutcome::RejectedNonLink);
    auto ok = orm::planRemove("link9", 24, true, "Removed", "Could not remove");
    ck("c680 ok outcome", (int)ok.outcome, (int)orm::RemoveOutcome::Removed);
    ck("c680 ok invoke", ok.invokeRemove?1:0, 1);
    cks("c680 ok id", ok.removeId.c_str(), "link9");
    ck("c680 ok not error", ok.isError?1:0, 0);
    cks("c680 ok text", ok.statusText.c_str(), "Removed");
    auto nc = orm::planRemove("link9", 24, false, "Removed", "Could not remove");
    ck("c680 nc outcome", (int)nc.outcome, (int)orm::RemoveOutcome::NotConnected);
    ck("c680 nc no invoke", nc.invokeRemove?1:0, 0);
    auto empty = orm::planRemove("", 24, true, "Removed", "Could not remove");
    ck("c680 empty refused", (int)empty.outcome, (int)orm::RemoveOutcome::RefusedStale);
    ck("c680 empty no invoke", empty.invokeRemove?1:0, 0);
    auto folder = orm::planRemove("fold1", 25, true, "Removed", "Could not remove");
    ck("c680 folder rejected", (int)folder.outcome, (int)orm::RemoveOutcome::RejectedNonLink);
    cks("c680 key removed", orm::removeOutcomeKey(orm::RemoveOutcome::Removed), "removed");
    cks("c680 key rejected", orm::removeOutcomeKey(orm::RemoveOutcome::RejectedNonLink), "rejected_non_link");
    cks("c680 key nc", orm::removeOutcomeKey(orm::RemoveOutcome::NotConnected), "not_connected");
    cks("c680 key stale", orm::removeOutcomeKey(orm::RemoveOutcome::RefusedStale), "refused_stale");
    /* stale row re-check */
    ck("c680 stale link to original", orm::dispatchStillValid(link, 5)?1:0, 0);
    ck("c680 stale link stays link", orm::dispatchStillValid(link, 24)?1:0, 1);
    ck("c680 stale original any", orm::dispatchStillValid(orig, 5)?1:0, 1);
    /* D4 consumer */
    orm::Consumer cons;
    cons.resolve(jacket, 24);
    cons.resolve(jacket, 5);
    cons.resolve(note, orm::kAssetNotecard);
    ck("c680 cons rows", (long long)cons.resolvedRows, 3);
    ck("c680 cons links", (long long)cons.linkRows, 1);
    ck("c680 cons originals", (long long)cons.originalRows, 2);
    ck("c680 cons hidden", (long long)cons.hiddenOverflow, 1);
    auto cr = cons.remove("orig1", 5, true, "Removed", "No");
    ck("c680 cons rej no invoke", cr.invokeRemove?1:0, 0);
    ck("c680 cons rejected count", (long long)cons.rejectedNonLink, 1);
    auto cok = cons.remove("link9", 24, true, "Removed", "No");
    ck("c680 cons ok invoke", cok.invokeRemove?1:0, 1);
    ck("c680 cons removal count", (long long)cons.removals, 1);
    ck("c680 cons status line", cons.statusLine().find("rejected=1")!=std::string::npos?1:0, 1);
    ck("c680 cons status key", cons.statusLine().find(orm::kStatusKey)!=std::string::npos?1:0, 1);
    cons.teardown();
    auto after = cons.remove("link9", 24, true, "Removed", "No");
    ck("c680 teardown no invoke", after.invokeRemove?1:0, 0);
    ck("c680 teardown count frozen", (long long)cons.removals, 1);
    /* manifest + ABI */
    auto countText680=[](const std::string& hay,const std::string& needle){
      long long cnt=0; size_t pos=0;
      while((pos=hay.find(needle,pos))!=std::string::npos){cnt++;pos+=needle.size();}
      return cnt; };
    ck("c680 cmake lists policy",countText680(slurp("CMakeLists.txt"),"OutfitRemoveLinkGuardPolicy.h"),1);
    ck("c680 stub includes policy",countText680(slurp("tools/linkpoint_base_stub.cpp"),"#include \"linkpoint_linux/OutfitRemoveLinkGuardPolicy.h\""),1);
    ck("c680 harness includes policy",countText680(slurp("tools/build_manifest_harness.cpp"),"#include \"linkpoint_linux/OutfitRemoveLinkGuardPolicy.h\""),1);
    ck("c680 doc exists",slurp("docs/C680-OUTFIT-REMOVE-LINK-GUARD-PARAMETERS.md").empty()?0:1,1);
    int64_t v=0;
    ck("c680 abi cycle rc",lp_c680_outfitremove_constant(1,&v),LP_OK);
    ck("c680 abi cycle",v,680);
    ck("c680 abi link rc",lp_c680_outfitremove_constant(3,&v),LP_OK);
    ck("c680 abi link",v,24);
    ck("c680 abi bad",lp_c680_outfitremove_constant(99,&v),LP_INVALID_ARGUMENT);
    ck("c680 abi null",lp_c680_outfitremove_constant(0,nullptr),LP_INVALID_ARGUMENT);
    const char* str=nullptr;
    ck("c680 abi string rc",lp_c680_outfitremove_string(2,&str),LP_OK);
    cks("c680 abi string val",str,"outfit_item_overflow");
    ck("c680 abi string bad",lp_c680_outfitremove_string(9,&str),LP_INVALID_ARGUMENT);
    int32_t dd=0;
    for(int k=0;k<4;k++){
      ck("c680 abi decision rc",lp_c680_outfitremove_decision(k,&dd),LP_OK);
      ck("c680 abi decision",dd,1); }
    ck("c680 abi decision bad",lp_c680_outfitremove_decision(9,&dd),LP_INVALID_ARGUMENT);
    ck("c680 abi plan all",lp_c680_outfitremove_plan(1,1,1,1,1,1,1,1,1,1,&dd),LP_OK);
    ck("c680 abi plan all val",dd,1);
    ck("c680 abi plan missing",lp_c680_outfitremove_plan(1,1,1,1,1,1,1,1,1,0,&dd),LP_OK);
    ck("c680 abi plan missing val",dd,0);
  }

  { /* c681 empty lost and found */
    namespace elf = linkpoint::emptylostfound;
    ck("c681 cycle", elf::kCycle, 681);
    ck("c681 decisions", elf::kDecisions, 4);
    ck("c681 ft trash", elf::kFtTrash, 14);
    ck("c681 ft lost", elf::kFtLostAndFound, 16);
    ck("c681 ok681", elf::emptyLostFoundOk681()?1:0, 1);
    cks("c681 status key", elf::kStatusKey, "shell.inventory.empty_lost_and_found_status");
    cks("c681 toolbar object", elf::kToolbarObjectName, "inventory_empty_lost_and_found");
    cks("c681 dialog object", elf::kDialogObjectName, "inventory_empty_lost_and_found_dialog");
    std::vector<elf::Folder> fs = {
      {"root","",8,false,true},{"trash","root",14,false,true},
      {"lost","root",16,false,true},{"lostsub","lost",-1,false,false},
      {"custom","root",-1,false,false},{"lib","",8,true,true},
      {"liblost","lib",16,true,true}};
    /* D1 identity resolution */
    cks("c681 resolve lost", elf::lostAndFoundFolderId(fs).c_str(), "lost");
    cks("c681 resolve trash", elf::trashFolderId(fs).c_str(), "trash");
    std::vector<elf::Folder> libOnly = {fs[0],fs[5],fs[6]};
    ck("c681 library only none", elf::lostAndFoundFolderId(libOnly).empty()?1:0, 1);
    std::vector<elf::Folder> noLost = {fs[0],fs[1],fs[4]};
    ck("c681 absent none", elf::lostAndFoundFolderId(noLost).empty()?1:0, 1);
    ck("c681 root identity", elf::isLostAndFoundRoot(fs[2],"lost")?1:0, 1);
    ck("c681 root by type", elf::isLostAndFoundRoot(fs[2],"")?1:0, 1);
    ck("c681 subfolder not root", elf::isLostAndFoundRoot(fs[3],"lost")?1:0, 0);
    ck("c681 library not root", elf::isLostAndFoundRoot(fs[6],"lost")?1:0, 0);
    ck("c681 trash not lost", elf::isLostAndFoundRoot(fs[1],"lost")?1:0, 0);
    ck("c681 custom not lost", elf::isLostAndFoundRoot(fs[4],"lost")?1:0, 0);
    /* D1 caps: personal root */
    auto caps = elf::capabilitiesFor(fs[2], fs, false, false);
    ck("c681 caps protected", caps.isProtectedSystemFolder?1:0, 1);
    ck("c681 caps not trash", caps.isTrashRootFolder?1:0, 0);
    ck("c681 caps lost root", caps.isLostAndFoundRootFolder?1:0, 1);
    ck("c681 caps can empty lost", caps.canEmptyLostAndFoundWithConfirm?1:0, 1);
    ck("c681 caps cannot empty trash", caps.canEmptyTrashWithConfirm?1:0, 0);
    ck("c681 caps can create", caps.canCreateSubfolder?1:0, 1);
    ck("c681 caps no rename", caps.canRename?1:0, 0);
    ck("c681 caps no move", caps.canMove?1:0, 0);
    ck("c681 caps no to trash", caps.canMoveToTrash?1:0, 0);
    ck("c681 caps no perm delete", caps.canDeletePermanentlyWithConfirm?1:0, 0);
    ck("c681 caps bulk protected", caps.protectedForBulkDelete?1:0, 1);
    /* D1 caps: others */
    auto sub = elf::capabilitiesFor(fs[3], fs, false, false);
    ck("c681 sub not root cap", sub.isLostAndFoundRootFolder?1:0, 0);
    ck("c681 sub cannot empty", sub.canEmptyLostAndFoundWithConfirm?1:0, 0);
    auto lib = elf::capabilitiesFor(fs[6], fs, false, false);
    ck("c681 lib protected", lib.isProtectedSystemFolder?1:0, 1);
    ck("c681 lib not root cap", lib.isLostAndFoundRootFolder?1:0, 0);
    ck("c681 lib cannot empty", lib.canEmptyLostAndFoundWithConfirm?1:0, 0);
    ck("c681 lib no create", lib.canCreateSubfolder?1:0, 0);
    auto tr = elf::capabilitiesFor(fs[1], fs, false, false);
    ck("c681 trash root cap", tr.isTrashRootFolder?1:0, 1);
    ck("c681 trash can empty trash", tr.canEmptyTrashWithConfirm?1:0, 1);
    ck("c681 trash cannot empty lost", tr.canEmptyLostAndFoundWithConfirm?1:0, 0);
    auto cu = elf::capabilitiesFor(fs[4], fs, false, false);
    ck("c681 custom cannot empty", cu.canEmptyLostAndFoundWithConfirm?1:0, 0);
    ck("c681 custom can rename", cu.canRename?1:0, 1);
    /* D2 tab context */
    auto direct = elf::resolveTabContext(elf::Tab::All, fs[2], fs, false, false, false, false);
    ck("c681 direct root", direct.isLostAndFoundRoot?1:0, 1);
    ck("c681 direct can empty", direct.canEmptyLostAndFound?1:0, 1);
    ck("c681 direct cannot empty trash", direct.canEmptyTrash?1:0, 0);
    ck("c681 direct can create", direct.canCreateInFolder?1:0, 1);
    auto search = elf::resolveTabContext(elf::Tab::All, fs[2], fs, true, false, false, false);
    ck("c681 search root kept", search.isLostAndFoundRoot?1:0, 1);
    ck("c681 search cannot empty", search.canEmptyLostAndFound?1:0, 0);
    auto recent = elf::resolveTabContext(elf::Tab::Recent, fs[2], fs, false, true, false, false);
    ck("c681 recent no root", recent.isLostAndFoundRoot?1:0, 0);
    ck("c681 recent cannot empty", recent.canEmptyLostAndFound?1:0, 0);
    auto libCtx = elf::resolveTabContext(elf::Tab::Library, fs[6], fs, false, false, false, false);
    ck("c681 lib ctx no root", libCtx.isLostAndFoundRoot?1:0, 0);
    ck("c681 lib ctx cannot empty", libCtx.canEmptyLostAndFound?1:0, 0);
    auto trashCtx = elf::resolveTabContext(elf::Tab::All, fs[1], fs, false, false, false, false);
    ck("c681 trash ctx can empty trash", trashCtx.canEmptyTrash?1:0, 1);
    ck("c681 trash ctx cannot empty lost", trashCtx.canEmptyLostAndFound?1:0, 0);
    /* D3 execution guard */
    auto ask = elf::planEmpty(fs[2], fs, false, true, "Emptied", "No");
    ck("c681 ask outcome", (int)ask.outcome, (int)elf::Outcome::NeedsConfirm);
    ck("c681 ask opens confirm", ask.openConfirm?1:0, 1);
    ck("c681 ask no purge", ask.invokePurge?1:0, 0);
    ck("c681 ask not error", ask.isError?1:0, 0);
    auto go = elf::planEmpty(fs[2], fs, true, true, "Emptied", "No");
    ck("c681 go outcome", (int)go.outcome, (int)elf::Outcome::Purged);
    ck("c681 go purge", go.invokePurge?1:0, 1);
    cks("c681 go purge id", go.purgeFolderId.c_str(), "lost");
    ck("c681 go not trash id", go.purgeFolderId=="trash"?1:0, 0);
    cks("c681 go text", go.statusText.c_str(), "Emptied");
    auto nc = elf::planEmpty(fs[2], fs, true, false, "Emptied", "No");
    ck("c681 nc outcome", (int)nc.outcome, (int)elf::Outcome::NotConnected);
    ck("c681 nc no purge", nc.invokePurge?1:0, 0);
    auto rejLib = elf::planEmpty(fs[6], fs, true, false, "Emptied", "No");
    ck("c681 rej lib before connected", (int)rejLib.outcome, (int)elf::Outcome::RejectedNotRoot);
    ck("c681 rej lib no purge", rejLib.invokePurge?1:0, 0);
    auto rejSub = elf::planEmpty(fs[3], fs, true, true, "Emptied", "No");
    ck("c681 rej sub outcome", (int)rejSub.outcome, (int)elf::Outcome::RejectedNotRoot);
    auto rejTrash = elf::planEmpty(fs[1], fs, true, true, "Emptied", "No");
    ck("c681 rej trash outcome", (int)rejTrash.outcome, (int)elf::Outcome::RejectedNotRoot);
    cks("c681 key purged", elf::outcomeKey(elf::Outcome::Purged), "purged");
    cks("c681 key rejected", elf::outcomeKey(elf::Outcome::RejectedNotRoot), "rejected_not_root");
    cks("c681 key confirm", elf::outcomeKey(elf::Outcome::NeedsConfirm), "needs_confirm");
    cks("c681 key nc", elf::outcomeKey(elf::Outcome::NotConnected), "not_connected");
    cks("c681 key stale", elf::outcomeKey(elf::Outcome::RefusedStale), "refused_stale");
    ck("c681 stale still valid", elf::dispatchStillValid("lost", fs)?1:0, 1);
    ck("c681 stale removed invalid", elf::dispatchStillValid("lost", noLost)?1:0, 0);
    ck("c681 stale empty invalid", elf::dispatchStillValid("", fs)?1:0, 0);
    /* D4 projection + consumer */
    auto proj = elf::project(direct, caps, true);
    ck("c681 proj toolbar", proj.toolbarVisible?1:0, 1);
    ck("c681 proj menu", proj.menuEntryVisible?1:0, 1);
    ck("c681 proj dialog", proj.dialogVisible?1:0, 1);
    ck("c681 proj destructive", proj.confirmDestructive?1:0, 1);
    auto projSearch = elf::project(search, caps, false);
    ck("c681 proj search toolbar hidden", projSearch.toolbarVisible?1:0, 0);
    ck("c681 proj search menu kept", projSearch.menuEntryVisible?1:0, 1);
    elf::Consumer cons;
    cons.context(elf::Tab::All, fs[2], fs, false, false);
    cons.context(elf::Tab::All, fs[2], fs, true, false);
    ck("c681 cons contexts", (long long)cons.contexts, 2);
    ck("c681 cons emptyable", (long long)cons.emptyable, 1);
    auto cask = cons.empty(fs[2], fs, false, true, "Emptied", "No");
    ck("c681 cons ask no purge", cask.invokePurge?1:0, 0);
    ck("c681 cons confirms", (long long)cons.confirms, 1);
    auto cgo = cons.empty(fs[2], fs, true, true, "Emptied", "No");
    ck("c681 cons go purge", cgo.invokePurge?1:0, 1);
    ck("c681 cons purges", (long long)cons.purges, 1);
    auto crej = cons.empty(fs[6], fs, true, true, "Emptied", "No");
    ck("c681 cons rej no purge", crej.invokePurge?1:0, 0);
    ck("c681 cons rejected", (long long)cons.rejected, 1);
    ck("c681 cons status line", cons.statusLine().find("purged=1")!=std::string::npos?1:0, 1);
    ck("c681 cons status key", cons.statusLine().find(elf::kStatusKey)!=std::string::npos?1:0, 1);
    cons.teardown();
    auto after = cons.empty(fs[2], fs, true, true, "Emptied", "No");
    ck("c681 teardown no purge", after.invokePurge?1:0, 0);
    ck("c681 teardown count frozen", (long long)cons.purges, 1);
    /* manifest + ABI */
    auto countText681=[](const std::string& hay,const std::string& needle){
      long long cnt=0; size_t pos=0;
      while((pos=hay.find(needle,pos))!=std::string::npos){cnt++;pos+=needle.size();}
      return cnt; };
    ck("c681 cmake lists policy",countText681(slurp("CMakeLists.txt"),"EmptyLostAndFoundPolicy.h"),1);
    ck("c681 stub includes policy",countText681(slurp("tools/linkpoint_base_stub.cpp"),"#include \"linkpoint_linux/EmptyLostAndFoundPolicy.h\""),1);
    ck("c681 harness includes policy",countText681(slurp("tools/build_manifest_harness.cpp"),"#include \"linkpoint_linux/EmptyLostAndFoundPolicy.h\""),1);
    ck("c681 doc exists",slurp("docs/C681-EMPTY-LOST-AND-FOUND-PARAMETERS.md").empty()?0:1,1);
    int64_t v=0;
    ck("c681 abi cycle rc",lp_c681_emptylostfound_constant(1,&v),LP_OK);
    ck("c681 abi cycle",v,681);
    ck("c681 abi ft rc",lp_c681_emptylostfound_constant(3,&v),LP_OK);
    ck("c681 abi ft",v,16);
    ck("c681 abi bad",lp_c681_emptylostfound_constant(99,&v),LP_INVALID_ARGUMENT);
    ck("c681 abi null",lp_c681_emptylostfound_constant(0,nullptr),LP_INVALID_ARGUMENT);
    const char* str=nullptr;
    ck("c681 abi string rc",lp_c681_emptylostfound_string(2,&str),LP_OK);
    cks("c681 abi string val",str,"inventory_empty_lost_and_found");
    ck("c681 abi string bad",lp_c681_emptylostfound_string(9,&str),LP_INVALID_ARGUMENT);
    int32_t dd=0;
    for(int k=0;k<4;k++){
      ck("c681 abi decision rc",lp_c681_emptylostfound_decision(k,&dd),LP_OK);
      ck("c681 abi decision",dd,1); }
    ck("c681 abi decision bad",lp_c681_emptylostfound_decision(9,&dd),LP_INVALID_ARGUMENT);
    ck("c681 abi plan all",lp_c681_emptylostfound_plan(1,1,1,1,1,1,1,1,1,1,&dd),LP_OK);
    ck("c681 abi plan all val",dd,1);
    ck("c681 abi plan missing",lp_c681_emptylostfound_plan(1,1,1,1,1,1,1,1,1,0,&dd),LP_OK);
    ck("c681 abi plan missing val",dd,0);
  }

  { /* c682 linden spend guardrails */
    namespace sg = linkpoint::spendguardrail;
    ck("c682 cycle", sg::kCycle, 682);
    ck("c682 decisions", sg::kDecisions, 4);
    ck("c682 dup default", sg::kDefaultDuplicateWindowSeconds, 60);
    ck("c682 dup max", sg::kMaxDuplicateWindowSeconds, 3600);
    ck("c682 max limit", sg::kMaxLindenLimit, 10000000);
    ck("c682 ok682", sg::spendGuardrailOk682()?1:0, 1);
    cks("c682 status key", sg::kStatusKey, "shell.payment.spend_guardrail_status");
    cks("c682 banner object", sg::kBannerObjectName, "payment_spend_guardrail_banner");
    cks("c682 ack object", sg::kAcknowledgeObjectName, "payment_spend_guardrail_acknowledge");
    cks("c682 ack accel", sg::kAcknowledgeAccelerator, "Alt+A");
    cks("c682 confirm accel", sg::kConfirmAccelerator, "Ctrl+Return");
    /* D1 config clamp + mode */
    sg::Config raw; raw.dailyCapLinden=-5; raw.singlePaymentThresholdLinden=99999999;
    raw.duplicateWindowSeconds=99999; raw.mode=sg::Mode::HardBlock;
    auto cl=raw.clamped();
    ck("c682 clamp daily floor", cl.dailyCapLinden, 0);
    ck("c682 clamp single cap", cl.singlePaymentThresholdLinden, 10000000);
    ck("c682 clamp window cap", cl.duplicateWindowSeconds, 3600);
    ck("c682 clamp mode kept", cl.mode==sg::Mode::HardBlock?1:0, 1);
    sg::Config neg; neg.duplicateWindowSeconds=-1;
    ck("c682 clamp window floor", neg.clamped().duplicateWindowSeconds, 0);
    cks("c682 wire soft", sg::modeWireName(sg::Mode::SoftWarning), "SOFT_WARNING");
    cks("c682 wire hard", sg::modeWireName(sg::Mode::HardBlock), "HARD_BLOCK");
    ck("c682 mode parse hard", sg::modeFromWireName(" hard_block ")==sg::Mode::HardBlock?1:0, 1);
    ck("c682 mode parse soft", sg::modeFromWireName("SOFT_WARNING")==sg::Mode::SoftWarning?1:0, 1);
    ck("c682 mode parse corrupt soft", sg::modeFromWireName("garbage")==sg::Mode::SoftWarning?1:0, 1);
    ck("c682 mode parse empty soft", sg::modeFromWireName("")==sg::Mode::SoftWarning?1:0, 1);
    /* D1 JSON round-trip + tolerance */
    sg::Config cfg; cfg.dailyCapLinden=5000; cfg.singlePaymentThresholdLinden=1000;
    cfg.mode=sg::Mode::HardBlock; cfg.duplicateWindowSeconds=120;
    std::string js=sg::configToJson(cfg);
    ck("c682 json daily key", js.find("\"daily_cap_linden\":5000")!=std::string::npos?1:0, 1);
    ck("c682 json single key", js.find("\"single_payment_threshold_linden\":1000")!=std::string::npos?1:0, 1);
    ck("c682 json mode key", js.find("\"mode\":\"HARD_BLOCK\"")!=std::string::npos?1:0, 1);
    ck("c682 json window key", js.find("\"duplicate_window_seconds\":120")!=std::string::npos?1:0, 1);
    ck("c682 json roundtrip", sg::configFromJson(js)==cfg?1:0, 1);
    auto def=sg::configFromJson("");
    ck("c682 json blank daily", def.dailyCapLinden, 0);
    ck("c682 json blank window default", def.duplicateWindowSeconds, 60);
    ck("c682 json blank soft", def.mode==sg::Mode::SoftWarning?1:0, 1);
    auto junk=sg::configFromJson("not json");
    ck("c682 json junk window default", junk.duplicateWindowSeconds, 60);
    auto partial=sg::configFromJson("{\"daily_cap_linden\":250}");
    ck("c682 json partial daily", partial.dailyCapLinden, 250);
    ck("c682 json partial single zero", partial.singlePaymentThresholdLinden, 0);
    ck("c682 json partial window default", partial.duplicateWindowSeconds, 60);
    auto over=sg::configFromJson("{\"daily_cap_linden\":99999999,\"duplicate_window_seconds\":-3}");
    ck("c682 json over clamped", over.dailyCapLinden, 10000000);
    ck("c682 json window floored", over.duplicateWindowSeconds, 0);
    /* D1 scope + XDG path */
    cks("c682 scope sanitize", sg::sanitizeScope(" Alice Resident! ").c_str(), "alice_resident_");
    cks("c682 scope empty default", sg::sanitizeScope("  ").c_str(), "default");
    cks("c682 scope dots kept", sg::sanitizeScope("a.b-c_d").c_str(), "a.b-c_d");
    cks("c682 config key", sg::configKey("Alice").c_str(), "linden_spend_guardrails_v1_alice");
    cks("c682 xdg path", sg::configPath("/home/joe/.config","/home/joe","Alice").c_str(),
        "/home/joe/.config/linkpoint/spend-guardrails/linden_spend_guardrails_v1_alice.json");
    cks("c682 xdg fallback home", sg::configPath("","/home/joe","Bob").c_str(),
        "/home/joe/.config/linkpoint/spend-guardrails/linden_spend_guardrails_v1_bob.json");
    ck("c682 xdg per account differs",
       sg::configPath("/c","/h","alice")!=sg::configPath("/c","/h","bob")?1:0, 1);
    /* D2 evaluator */
    const std::int64_t now=1700000000000LL; /* 2023-11-14T22:13:20Z */
    std::vector<sg::Notice> ledger={
      {sg::Direction::Outgoing,sg::NoticeStatus::Sent,400,"u1","Alice",now-30000},
      {sg::Direction::Outgoing,sg::NoticeStatus::Pending,100,"u2","Bob",now-20000},
      {sg::Direction::Incoming,sg::NoticeStatus::Sent,9999,"u3","Carol",now-1000},
      {sg::Direction::Outgoing,sg::NoticeStatus::Failed,9999,"u1","Alice",now-1000},
      {sg::Direction::Outgoing,sg::NoticeStatus::Sent,700,"u4","Dan",now-86400000LL}};
    ck("c682 today outflow", (long long)sg::computeTodayOutflow(ledger,now,0), 500);
    ck("c682 today outflow offset day", (long long)sg::computeTodayOutflow(ledger,now,-600), 500);
    std::vector<sg::Notice> negAmt={{sg::Direction::Outgoing,sg::NoticeStatus::Sent,-50,"u1","A",now}};
    ck("c682 today negative zero", (long long)sg::computeTodayOutflow(negAmt,now,0), 0);
    sg::Config caps; caps.dailyCapLinden=600; caps.singlePaymentThresholdLinden=250;
    auto ev=sg::evaluate(100,"u9","Eve",ledger,caps,true,now,0);
    ck("c682 eval today", (long long)ev.todayOutflowLinden, 500);
    ck("c682 eval projected", (long long)ev.projectedDailyOutflowLinden, 600);
    ck("c682 daily equal not exceed", ev.exceedsDailyCap?1:0, 0);
    ck("c682 single below", ev.exceedsSinglePaymentThreshold?1:0, 0);
    ck("c682 no duplicate", ev.duplicateIndex, -1);
    ck("c682 no alert", ev.hasAnyAlert()?1:0, 0);
    auto ev2=sg::evaluate(250,"u9","Eve",ledger,caps,true,now,0);
    ck("c682 daily strict greater", ev2.exceedsDailyCap?1:0, 1);
    ck("c682 single greater equal", ev2.exceedsSinglePaymentThreshold?1:0, 1);
    ck("c682 alert lines count", (long long)ev2.alertLines(ledger).size(), 2);
    ck("c682 alert daily first", ev2.alertLines(ledger)[0].find("Daily spend cap")==0?1:0, 1);
    ck("c682 alert single second", ev2.alertLines(ledger)[1].find("Large payment")==0?1:0, 1);
    sg::Config off; /* zero caps disable, duplicate still on */
    auto ev3=sg::evaluate(999999,"u9","Eve",ledger,off,true,now,0);
    ck("c682 zero daily disabled", ev3.exceedsDailyCap?1:0, 0);
    ck("c682 zero single disabled", ev3.exceedsSinglePaymentThreshold?1:0, 0);
    auto ev0=sg::evaluate(0,"u9","Eve",ledger,caps,true,now,0);
    ck("c682 zero amount no daily", ev0.exceedsDailyCap?1:0, 0);
    /* D2 duplicate detection */
    ck("c682 dup by uuid", sg::findRecentDuplicate(ledger,"u1","Whoever",400,60,now), 0);
    ck("c682 dup by name ci", sg::findRecentDuplicate(ledger,""," alice ",400,60,now), 0);
    ck("c682 dup amount differs", sg::findRecentDuplicate(ledger,"u1","Alice",401,60,now), -1);
    ck("c682 dup window expired", sg::findRecentDuplicate(ledger,"u1","Alice",400,10,now), -1);
    ck("c682 dup window zero off", sg::findRecentDuplicate(ledger,"u1","Alice",400,0,now), -1);
    ck("c682 dup zero amount off", sg::findRecentDuplicate(ledger,"u1","Alice",0,60,now), -1);
    ck("c682 dup incoming ignored", sg::findRecentDuplicate(ledger,"u3","Carol",9999,60,now), -1);
    std::vector<sg::Notice> future={{sg::Direction::Outgoing,sg::NoticeStatus::Sent,400,"u1","Alice",now+5000}};
    ck("c682 dup future never", sg::findRecentDuplicate(future,"u1","Alice",400,60,now), -1);
    std::vector<sg::Notice> two={
      {sg::Direction::Outgoing,sg::NoticeStatus::Sent,400,"u1","Alice",now-50000},
      {sg::Direction::Outgoing,sg::NoticeStatus::Sent,400,"u1","Alice",now-5000}};
    ck("c682 dup most recent wins", sg::findRecentDuplicate(two,"u1","Alice",400,60,now), 1);
    ck("c682 dup uuid mismatch no name fallback",
       sg::findRecentDuplicate(ledger,"uZZZ","Alice",400,60,now), -1);
    auto evDup=sg::evaluate(400,"u1","Alice",ledger,off,true,now,0);
    ck("c682 dup default on no caps", evDup.duplicateIndex, 0);
    ck("c682 dup requires confirm", evDup.requiresExplicitConfirmation()?1:0, 1);
    ck("c682 dup alert line", evDup.alertLines(ledger)[0].find("Possible duplicate")==0?1:0, 1);
    auto evNoDup=sg::evaluate(400,"u1","Alice",ledger,off,false,now,0);
    ck("c682 dup check off", evNoDup.duplicateIndex, -1);
    /* D3 dispatch guard: duplicate alone never hard-blocks */
    sg::Config hardDup; hardDup.mode=sg::Mode::HardBlock;
    auto dupPlan=sg::planSend(400,"u1","Alice",ledger,hardDup,"",true,now,0);
    ck("c682 dup alone not hard", dupPlan.evaluation.isHardBlocked()?1:0, 0);
    ck("c682 dup alone needs ack", (int)dupPlan.outcome, (int)sg::Outcome::NeedsAcknowledgement);
    ck("c682 dup alone no send", dupPlan.invokeSend?1:0, 0);
    ck("c682 dup banner shown", dupPlan.showBanner?1:0, 1);
    auto dupAck=sg::planSend(400,"u1","Alice",ledger,hardDup,dupPlan.signature,true,now,0);
    ck("c682 dup acked allowed", (int)dupAck.outcome, (int)sg::Outcome::Allowed);
    ck("c682 dup acked sends", dupAck.invokeSend?1:0, 1);
    /* D3 hard block before connected, seam never invoked */
    sg::Config hard; hard.dailyCapLinden=600; hard.mode=sg::Mode::HardBlock;
    auto blocked=sg::planSend(200,"u9","Eve",ledger,hard,"",false,now,0);
    ck("c682 hard outcome", (int)blocked.outcome, (int)sg::Outcome::HardBlocked);
    ck("c682 hard before connected", blocked.outcome==sg::Outcome::NotConnected?1:0, 0);
    ck("c682 hard no send", blocked.invokeSend?1:0, 0);
    ck("c682 hard is error", blocked.isError?1:0, 1);
    auto blockedAck=sg::planSend(200,"u9","Eve",ledger,hard,blocked.signature,true,now,0);
    ck("c682 hard ack cannot override", blockedAck.invokeSend?1:0, 0);
    /* D3 soft warning signature re-arm */
    sg::Config soft; soft.singlePaymentThresholdLinden=250;
    auto softPlan=sg::planSend(300,"u9","Eve",ledger,soft,"",true,now,0);
    ck("c682 soft needs ack", (int)softPlan.outcome, (int)sg::Outcome::NeedsAcknowledgement);
    ck("c682 soft no send unacked", softPlan.invokeSend?1:0, 0);
    ck("c682 soft not error", softPlan.isError?1:0, 0);
    auto softAck=sg::planSend(300,"u9","Eve",ledger,soft,softPlan.signature,true,now,0);
    ck("c682 soft acked sends", softAck.invokeSend?1:0, 1);
    auto edited=sg::planSend(301,"u9","Eve",ledger,soft,softPlan.signature,true,now,0);
    ck("c682 edit amount re-arms", (int)edited.outcome, (int)sg::Outcome::NeedsAcknowledgement);
    auto retarget=sg::planSend(300,"u8","Frank",ledger,soft,softPlan.signature,true,now,0);
    ck("c682 edit target re-arms", (int)retarget.outcome, (int)sg::Outcome::NeedsAcknowledgement);
    auto clean=sg::planSend(10,"u9","Eve",ledger,soft,"",true,now,0);
    ck("c682 clean allowed", clean.invokeSend?1:0, 1);
    ck("c682 clean no banner", clean.showBanner?1:0, 0);
    auto nc=sg::planSend(10,"u9","Eve",ledger,soft,"",false,now,0);
    ck("c682 not connected outcome", (int)nc.outcome, (int)sg::Outcome::NotConnected);
    ck("c682 not connected no send", nc.invokeSend?1:0, 0);
    cks("c682 key allowed", sg::outcomeKey(sg::Outcome::Allowed), "allowed");
    cks("c682 key needs ack", sg::outcomeKey(sg::Outcome::NeedsAcknowledgement), "needs_acknowledgement");
    cks("c682 key hard", sg::outcomeKey(sg::Outcome::HardBlocked), "hard_blocked");
    cks("c682 key nc", sg::outcomeKey(sg::Outcome::NotConnected), "not_connected");
    /* D4 projection + consumer */
    auto projHard=sg::project(blocked.evaluation,blocked.signature,"",true);
    ck("c682 proj hard banner", projHard.bannerVisible?1:0, 1);
    ck("c682 proj hard no ack box", projHard.acknowledgeVisible?1:0, 0);
    ck("c682 proj hard confirm off", projHard.confirmEnabled?1:0, 0);
    auto projSoft=sg::project(softPlan.evaluation,softPlan.signature,"",true);
    ck("c682 proj soft ack box", projSoft.acknowledgeVisible?1:0, 1);
    ck("c682 proj soft confirm off unacked", projSoft.confirmEnabled?1:0, 0);
    auto projAck=sg::project(softPlan.evaluation,softPlan.signature,softPlan.signature,true);
    ck("c682 proj soft confirm on acked", projAck.confirmEnabled?1:0, 1);
    auto projClean=sg::project(clean.evaluation,clean.signature,"",true);
    ck("c682 proj clean no banner", projClean.bannerVisible?1:0, 0);
    ck("c682 proj clean confirm on", projClean.confirmEnabled?1:0, 1);
    auto projInvalid=sg::project(clean.evaluation,clean.signature,"",false);
    ck("c682 proj invalid draft off", projInvalid.confirmEnabled?1:0, 0);
    sg::Consumer cons;
    cons.send(10,"u9","Eve",ledger,soft,"",true,now,0);
    cons.send(300,"u9","Eve",ledger,soft,"",true,now,0);
    cons.send(200,"u9","Eve",ledger,hard,"",true,now,0);
    cons.send(400,"u1","Alice",ledger,off,"",true,now,0);
    ck("c682 cons evaluations", (long long)cons.evaluations, 4);
    ck("c682 cons allowed", (long long)cons.allowed, 1);
    ck("c682 cons needs ack", (long long)cons.needsAck, 2);
    ck("c682 cons hard", (long long)cons.hardBlocked, 1);
    ck("c682 cons duplicates", (long long)cons.duplicates, 1);
    ck("c682 cons status line", cons.statusLine().find("hard_blocked=1")!=std::string::npos?1:0, 1);
    ck("c682 cons status key", cons.statusLine().find(sg::kStatusKey)!=std::string::npos?1:0, 1);
    cons.teardown();
    auto after=cons.send(10,"u9","Eve",ledger,soft,"",true,now,0);
    ck("c682 teardown no send", after.invokeSend?1:0, 0);
    ck("c682 teardown count frozen", (long long)cons.evaluations, 4);
    /* manifest + ABI */
    auto countText682=[](const std::string& hay,const std::string& needle){
      long long cnt=0; size_t pos=0;
      while((pos=hay.find(needle,pos))!=std::string::npos){cnt++;pos+=needle.size();}
      return cnt; };
    ck("c682 cmake lists policy",countText682(slurp("CMakeLists.txt"),"LindenSpendGuardrailPolicy.h"),1);
    ck("c682 stub includes policy",countText682(slurp("tools/linkpoint_base_stub.cpp"),"#include \"linkpoint_linux/LindenSpendGuardrailPolicy.h\""),1);
    ck("c682 harness includes policy",countText682(slurp("tools/build_manifest_harness.cpp"),"#include \"linkpoint_linux/LindenSpendGuardrailPolicy.h\""),1);
    ck("c682 doc exists",slurp("docs/C682-LINDEN-SPEND-GUARDRAILS-PARAMETERS.md").empty()?0:1,1);
    int64_t v=0;
    ck("c682 abi cycle rc",lp_c682_spendguardrail_constant(1,&v),LP_OK);
    ck("c682 abi cycle",v,682);
    ck("c682 abi window rc",lp_c682_spendguardrail_constant(3,&v),LP_OK);
    ck("c682 abi window",v,60);
    ck("c682 abi bad",lp_c682_spendguardrail_constant(99,&v),LP_INVALID_ARGUMENT);
    ck("c682 abi null",lp_c682_spendguardrail_constant(0,nullptr),LP_INVALID_ARGUMENT);
    const char* str=nullptr;
    ck("c682 abi string rc",lp_c682_spendguardrail_string(2,&str),LP_OK);
    cks("c682 abi string val",str,"payment_spend_guardrail_banner");
    ck("c682 abi string bad",lp_c682_spendguardrail_string(9,&str),LP_INVALID_ARGUMENT);
    int32_t dd=0;
    for(int k=0;k<4;k++){
      ck("c682 abi decision rc",lp_c682_spendguardrail_decision(k,&dd),LP_OK);
      ck("c682 abi decision",dd,1); }
    ck("c682 abi decision bad",lp_c682_spendguardrail_decision(9,&dd),LP_INVALID_ARGUMENT);
    ck("c682 abi plan all",lp_c682_spendguardrail_plan(1,1,1,1,1,1,1,1,1,1,&dd),LP_OK);
    ck("c682 abi plan all val",dd,1);
    ck("c682 abi plan missing",lp_c682_spendguardrail_plan(1,1,1,1,1,1,1,1,1,0,&dd),LP_OK);
    ck("c682 abi plan missing val",dd,0);
  }

  { /* c684 linden ledger store + settings consumer */
    namespace ls = linkpoint::ledgerstore;
    namespace sg = linkpoint::spendguardrail;
    const std::int64_t now = 1700000000000LL;
    ck("c684 cycle", ls::kCycle, 684);
    ck("c684 decisions", ls::kDecisions, 4);
    ck("c684 retention", ls::kRetentionDays, 90);
    ck("c684 max entries", (long long)ls::kMaxEntries, 5000);
    ck("c684 ok684", ls::ledgerStoreOk684()?1:0, 1);
    cks("c684 status key", ls::kStatusKey, "shell.payment.ledger_store_status");
    cks("c684 pane object", ls::kSettingsPaneObjectName, "settings_spend_guardrail_pane");
    cks("c684 daily object", ls::kDailyCapObjectName, "settings_spend_daily_cap");
    cks("c684 single object", ls::kSingleThresholdObjectName, "settings_spend_single_threshold");
    cks("c684 mode object", ls::kModeObjectName, "settings_spend_mode");
    cks("c684 window object", ls::kDuplicateWindowObjectName, "settings_spend_duplicate_window");
    cks("c684 apply object", ls::kApplyObjectName, "settings_spend_apply");
    cks("c684 apply accel", ls::kApplyAccelerator, "Ctrl+S");
    /* D1 format + path */
    cks("c684 ledger key", ls::ledgerKey("Alice Resident!").c_str(), "linden_ledger_v1_alice_resident_");
    ck("c684 xdg path", ls::ledgerPath("/data","/home/x","Alice")=="/data/linkpoint/linden-ledger/linden_ledger_v1_alice.jsonl"?1:0, 1);
    ck("c684 home fallback", ls::ledgerPath("","/home/x","Alice")=="/home/x/.local/share/linkpoint/linden-ledger/linden_ledger_v1_alice.jsonl"?1:0, 1);
    ck("c684 trailing slash", ls::ledgerPath("/data/","/h","Bob").find("/data/linkpoint/")!=std::string::npos?1:0, 1);
    ck("c684 scope isolation", ls::ledgerPath("/d","/h","Alice")!=ls::ledgerPath("/d","/h","Bob")?1:0, 1);
    sg::Notice e1{sg::Direction::Outgoing,sg::NoticeStatus::Sent,400,"u1","Alice, \"A\"",now-30000};
    std::string line=ls::entryToJsonLine(e1);
    ck("c684 json amount", line.find("\"amount\":400")!=std::string::npos?1:0, 1);
    ck("c684 json direction", line.find("\"direction\":\"outgoing\"")!=std::string::npos?1:0, 1);
    ck("c684 json status", line.find("\"status\":\"sent\"")!=std::string::npos?1:0, 1);
    ck("c684 json ts", line.find("\"timestamp_ms\":")!=std::string::npos?1:0, 1);
    sg::Notice back;
    ck("c684 roundtrip ok", ls::entryFromJsonLine(line,back)?1:0, 1);
    ck("c684 roundtrip amount", back.amount, 400);
    cks("c684 roundtrip name", back.targetName.c_str(), "Alice, \"A\"");
    cks("c684 roundtrip id", back.targetId.c_str(), "u1");
    ck("c684 roundtrip ts", (long long)(back.timestampMs==(now-30000)), 1);
    sg::Notice junk;
    ck("c684 corrupt blank", ls::entryFromJsonLine("",junk)?0:1, 1);
    ck("c684 corrupt text", ls::entryFromJsonLine("hello",junk)?0:1, 1);
    ck("c684 corrupt zero amount", ls::entryFromJsonLine("{\"amount\":0,\"direction\":\"outgoing\",\"status\":\"sent\",\"timestamp_ms\":1}",junk)?0:1, 1);
    ck("c684 corrupt neg amount", ls::entryFromJsonLine("{\"amount\":-5,\"direction\":\"outgoing\",\"status\":\"sent\",\"timestamp_ms\":1}",junk)?0:1, 1);
    ck("c684 corrupt huge amount", ls::entryFromJsonLine("{\"amount\":99999999,\"direction\":\"outgoing\",\"status\":\"sent\",\"timestamp_ms\":1}",junk)?0:1, 1);
    ck("c684 corrupt direction", ls::entryFromJsonLine("{\"amount\":5,\"direction\":\"sideways\",\"status\":\"sent\",\"timestamp_ms\":1}",junk)?0:1, 1);
    ck("c684 corrupt status", ls::entryFromJsonLine("{\"amount\":5,\"direction\":\"outgoing\",\"status\":\"maybe\",\"timestamp_ms\":1}",junk)?0:1, 1);
    ck("c684 corrupt no ts", ls::entryFromJsonLine("{\"amount\":5,\"direction\":\"outgoing\",\"status\":\"sent\"}",junk)?0:1, 1);
    ck("c684 incoming ok", ls::entryFromJsonLine("{\"amount\":5,\"direction\":\"incoming\",\"status\":\"pending\",\"timestamp_ms\":1}",junk)?1:0, 1);
    ck("c684 incoming dir", junk.direction==sg::Direction::Incoming?1:0, 1);
    ck("c684 pending status", junk.status==sg::NoticeStatus::Pending?1:0, 1);
    /* D2 store consumer */
    ls::Store st;
    ck("c684 append unbound refused", st.append(e1,now)?0:1, 1);
    st.bind("Alice Resident");
    cks("c684 bind scope", st.scope.c_str(), "alice_resident");
    ck("c684 append ok", st.append(e1,now)?1:0, 1);
    ck("c684 append replay deduped", st.append(e1,now)?0:1, 1);
    ck("c684 deduped count", (long long)st.deduped, 1);
    ck("c684 entries one", (long long)st.entries.size(), 1);
    ck("c684 dirty after append", st.dirty?1:0, 1);
    sg::Notice bad=e1; bad.amount=0; bad.timestampMs=now-1;
    ck("c684 append zero refused", st.append(bad,now)?0:1, 1);
    sg::Notice pend{sg::Direction::Outgoing,sg::NoticeStatus::Pending,250,"u2","Bob",now-20000};
    ck("c684 append pending", st.append(pend,now)?1:0, 1);
    ck("c684 outcome sent", st.recordOutcome(250,"u2","",sg::NoticeStatus::Sent)?1:0, 1);
    ck("c684 outcome status", st.entries.back().status==sg::NoticeStatus::Sent?1:0, 1);
    ck("c684 outcome again no pending", st.recordOutcome(250,"u2","",sg::NoticeStatus::Failed)?0:1, 1);
    ck("c684 outcome pending refused", st.recordOutcome(250,"u2","",sg::NoticeStatus::Pending)?0:1, 1);
    ck("c684 transitions", (long long)st.transitions, 1);
    ck("c684 today outflow", (long long)sg::computeTodayOutflow(st.notices(),now,0), 650);
    auto plan=st.persistPlan("/data","/home/x");
    ck("c684 persist write", plan.write?1:0, 1);
    ck("c684 persist path", plan.path=="/data/linkpoint/linden-ledger/linden_ledger_v1_alice_resident.jsonl"?1:0, 1);
    ck("c684 persist temp same dir", plan.tempPath==plan.path+".tmp"?1:0, 1);
    ck("c684 persist fsync", plan.fsyncBeforeRename?1:0, 1);
    ck("c684 persist contents lines", plan.contents.find("\"amount\":400")!=std::string::npos?1:0, 1);
    ck("c684 persist stale gen ignored", st.persistDone(plan.generation+9,true)?0:1, 1);
    ck("c684 persist failure retained", st.persistDone(plan.generation,false)?1:0, 1);
    ck("c684 still dirty after failure", st.dirty?1:0, 1);
    auto plan2=st.persistPlan("/data","/home/x");
    ck("c684 retry new generation", plan2.generation>plan.generation?1:0, 1);
    ck("c684 persist ok", st.persistDone(plan2.generation,true)?1:0, 1);
    ck("c684 clean after persist", st.dirty?0:1, 1);
    ck("c684 no plan when clean", st.persistPlan("/data","/home/x").write?0:1, 1);
    ls::Store st2; st2.bind("Alice Resident");
    auto lr=st2.load(st.serialize()+"garbage line\n\n{\"amount\":-1}\n",now);
    ck("c684 load count", (long long)lr.loaded, 2);
    ck("c684 load corrupt counted", (long long)lr.corruptSkipped, 2);
    ck("c684 load outflow survives", (long long)sg::computeTodayOutflow(st2.notices(),now,0), 650);
    ck("c684 load clean when no prune", st2.dirty?0:1, 1);
    ls::Store st3; st3.bind("Alice");
    sg::Notice old{sg::Direction::Outgoing,sg::NoticeStatus::Sent,10,"u9","Old",now-(std::int64_t)91*86400000LL};
    sg::Notice fresh{sg::Direction::Outgoing,sg::NoticeStatus::Sent,20,"u9","New",now-1000};
    auto lr3=st3.load(ls::entryToJsonLine(old)+"\n"+ls::entryToJsonLine(fresh)+"\n",now);
    ck("c684 retention prunes old", (long long)lr3.loaded, 1);
    ck("c684 retention count", (long long)lr3.pruned, 1);
    ck("c684 prune marks dirty", st3.dirty?1:0, 1);
    ck("c684 clear needs token", st3.clear("yes")?0:1, 1);
    ck("c684 clear with token", st3.clear("CLEAR")?1:0, 1);
    ck("c684 clear empties", (long long)st3.entries.size(), 0);
    ck("c684 status line", st.statusLine().find("entries=2")!=std::string::npos?1:0, 1);
    ck("c684 status key in line", st.statusLine().find(ls::kStatusKey)!=std::string::npos?1:0, 1);
    /* guardrail integration: persisted ledger blocks at dispatch */
    sg::Config hard; hard.dailyCapLinden=600; hard.mode=sg::Mode::HardBlock;
    auto blocked=sg::planSend(100,"u7","Carol",st2.notices(),hard,"",true,now,0);
    ck("c684 persisted ledger hard blocks", (int)blocked.outcome, (int)sg::Outcome::HardBlocked);
    ck("c684 hard block no send seam", blocked.invokeSend?0:1, 1);
    /* D3 CSV */
    std::string csv=ls::toCsv(st2.notices());
    ck("c684 csv header", csv.rfind(std::string(ls::kCsvHeader)+"\r\n",0)==0?1:0, 1);
    ck("c684 csv quoted name", csv.find("\"Alice, \"\"A\"\"\"")!=std::string::npos?1:0, 1);
    ck("c684 csv row amount", csv.find(",400,u1,")!=std::string::npos?1:0, 1);
    ck("c684 csv empty header only", ls::toCsv({})==std::string(ls::kCsvHeader)+"\r\n"?1:0, 1);
    cks("c684 csv formula guard", ls::csvField("=cmd").c_str(), "'=cmd");
    cks("c684 csv at guard", ls::csvField("@x").c_str(), "'@x");
    cks("c684 csv plain", ls::csvField("Alice").c_str(), "Alice");
    cks("c684 csv comma quote", ls::csvField("a,b").c_str(), "\"a,b\"");
    cks("c684 csv filename", ls::csvFilename("Alice Resident","2026-12-16").c_str(), "linden_ledger_v1_alice_resident_2026-12-16.csv");
    cks("c684 csv filename sanitized", ls::csvFilename("Alice","../etc").c_str(), "linden_ledger_v1_alice_etc.csv");
    /* D4 settings consumer */
    auto fblank=ls::parseLimitField("",1000);
    ck("c684 field blank valid", fblank.valid?1:0, 1);
    ck("c684 field blank zero", fblank.value, 0);
    ck("c684 field commas", ls::parseLimitField("5,000",10000000).value, 5000);
    ck("c684 field junk refused", ls::parseLimitField("12x",1000).valid?0:1, 1);
    ck("c684 field negative refused", ls::parseLimitField("-5",1000).valid?0:1, 1);
    ck("c684 field decimal refused", ls::parseLimitField("1.5",1000).valid?0:1, 1);
    auto fclamp=ls::parseLimitField("99999999",10000000);
    ck("c684 field clamp value", fclamp.value, 10000000);
    ck("c684 field clamp reported", fclamp.clamped?1:0, 1);
    ls::SettingsConsumer sc;
    sg::Config seed; seed.dailyCapLinden=1000;
    sc.seed(seed);
    ck("c684 settings seeded clean", sc.dirty()?0:1, 1);
    ck("c684 settings nochange apply", (int)sc.apply("/c","/h","Alice",true).outcome, (int)ls::ApplyOutcome::NoChange);
    bool clamped=false;
    ck("c684 settings set daily", sc.setDailyCapText("5,000",clamped)?1:0, 1);
    ck("c684 settings daily value", sc.draft.dailyCapLinden, 5000);
    ck("c684 settings dirty", sc.dirty()?1:0, 1);
    ck("c684 settings junk refused", sc.setSingleThresholdText("abc",clamped)?0:1, 1);
    ck("c684 settings junk keeps draft", sc.draft.singlePaymentThresholdLinden, 0);
    ck("c684 settings window clamp", sc.setDuplicateWindowText("7200",clamped)?1:0, 1);
    ck("c684 settings window clamped flag", clamped?1:0, 1);
    ck("c684 settings window value", sc.draft.duplicateWindowSeconds, 3600);
    sc.setMode(sg::Mode::HardBlock);
    auto need=sc.apply("/c","/h","Alice Resident",false);
    ck("c684 hardblock needs confirm", (int)need.outcome, (int)ls::ApplyOutcome::NeedsHardBlockConfirm);
    ck("c684 hardblock unconfirmed no write", need.writeConfig?0:1, 1);
    auto done=sc.apply("/c","/h","Alice Resident",true);
    ck("c684 apply applied", (int)done.outcome, (int)ls::ApplyOutcome::Applied);
    ck("c684 apply writes", done.writeConfig?1:0, 1);
    ck("c684 apply reread at dispatch", done.rereadAtDispatch?1:0, 1);
    ck("c684 apply path", done.path.find("linden_spend_guardrails_v1_alice_resident.json")!=std::string::npos?1:0, 1);
    ck("c684 apply contents roundtrip", sg::configFromJson(done.contents).dailyCapLinden, 5000);
    ck("c684 apply contents mode", sg::configFromJson(done.contents).mode==sg::Mode::HardBlock?1:0, 1);
    ck("c684 clean after apply", sc.dirty()?0:1, 1);
    ck("c684 applies count", (long long)sc.applies, 1);
    sc.setDailyCapText("1",clamped);
    sc.revert();
    ck("c684 revert restores", sc.draft.dailyCapLinden, 5000);
    ck("c684 revert clean", sc.dirty()?0:1, 1);
    ck("c684 summary line", sc.summaryLine(st2,now,0).find("today_outflow_linden=650")!=std::string::npos?1:0, 1);
    ck("c684 settings status", sc.statusLine().find("applies=1")!=std::string::npos?1:0, 1);
    st.teardown(); sc.teardown();
    ck("c684 teardown append refused", st.append(fresh,now)?0:1, 1);
    ck("c684 teardown apply refused", (int)sc.apply("/c","/h","Alice",true).outcome, (int)ls::ApplyOutcome::TornDown);
    /* manifest + ABI */
    auto countText684=[](const std::string& hay,const std::string& needle){
      long long cnt=0; size_t pos=0;
      while((pos=hay.find(needle,pos))!=std::string::npos){cnt++;pos+=needle.size();}
      return cnt; };
    ck("c684 cmake lists policy",countText684(slurp("CMakeLists.txt"),"LindenLedgerStorePolicy.h"),1);
    ck("c684 stub includes policy",countText684(slurp("tools/linkpoint_base_stub.cpp"),"#include \"linkpoint_linux/LindenLedgerStorePolicy.h\""),1);
    ck("c684 harness includes policy",countText684(slurp("tools/build_manifest_harness.cpp"),"#include \"linkpoint_linux/LindenLedgerStorePolicy.h\""),1);
    ck("c684 doc exists",slurp("docs/C684-LINDEN-LEDGER-STORE-SETTINGS-PARAMETERS.md").empty()?0:1,1);
    int64_t v=0;
    ck("c684 abi cycle rc",lp_c684_ledgerstore_constant(1,&v),LP_OK);
    ck("c684 abi cycle",v,684);
    ck("c684 abi retention rc",lp_c684_ledgerstore_constant(3,&v),LP_OK);
    ck("c684 abi retention",v,90);
    ck("c684 abi bad",lp_c684_ledgerstore_constant(99,&v),LP_INVALID_ARGUMENT);
    ck("c684 abi null",lp_c684_ledgerstore_constant(0,nullptr),LP_INVALID_ARGUMENT);
    const char* str=nullptr;
    ck("c684 abi string rc",lp_c684_ledgerstore_string(2,&str),LP_OK);
    cks("c684 abi string val",str,"settings_spend_guardrail_pane");
    ck("c684 abi string bad",lp_c684_ledgerstore_string(9,&str),LP_INVALID_ARGUMENT);
    int32_t dd=0;
    for(int k=0;k<4;k++){
      ck("c684 abi decision rc",lp_c684_ledgerstore_decision(k,&dd),LP_OK);
      ck("c684 abi decision",dd,1); }
    ck("c684 abi decision bad",lp_c684_ledgerstore_decision(9,&dd),LP_INVALID_ARGUMENT);
    ck("c684 abi plan all",lp_c684_ledgerstore_plan(1,1,1,1,1,1,1,1,1,1,&dd),LP_OK);
    ck("c684 abi plan all val",dd,1);
    ck("c684 abi plan missing",lp_c684_ledgerstore_plan(1,1,1,1,1,1,1,1,1,0,&dd),LP_OK);
    ck("c684 abi plan missing val",dd,0);
  }


  /* C687 verified peer gate */
  { namespace vp = linkpoint::verifiedpeer;
    ck("c687 cycle", vp::kCycle, 687);
    ck("c687 decisions", vp::kDecisions, 4);
    ck("c687 min body", vp::kMinAgentSessionBody, 32);
    ck("c687 msg count", vp::kAgentSessionMessages, 20);
    cks("c687 status key", vp::kStatusKey, "shell.net.verified_peer_status");
    cks("c687 pane", vp::kPaneObjectName, "diagnostics_verified_peer_pane");
    cks("c687 label key", vp::kLabelKey, "diagnostics.verified_peer");
    ck("c687 norm mapped", vp::normalizeAddress("::ffff:127.0.0.1")=="127.0.0.1"?1:0,1);
    ck("c687 norm case", vp::normalizeAddress("FE80::ABCD")=="fe80::abcd"?1:0,1);
    ck("c687 norm bracket", vp::normalizeAddress("[::1]")=="::1"?1:0,1);
    ck("c687 norm plain", vp::normalizeAddress("10.0.0.9")=="10.0.0.9"?1:0,1);
    ck("c687 norm v6 mapped keep", vp::normalizeAddress("::ffff:0:1")=="::ffff:0:1"?1:0,1);
    vp::Peer p{"a1","s1",4242,"127.0.0.1",5001};
    vp::Claim good{"a1","s1",false,0,"127.0.0.1",5001};
    ck("c687 verify ok",(int)vp::verify(&p,good),(int)vp::Reject::None);
    ck("c687 verify null",(int)vp::verify(nullptr,good),(int)vp::Reject::UnknownAgent);
    { auto c=good;c.agent="";ck("c687 verify empty agent",(int)vp::verify(&p,c),(int)vp::Reject::EmptyIdentity); }
    { auto c=good;c.session="";ck("c687 verify empty session",(int)vp::verify(&p,c),(int)vp::Reject::EmptyIdentity); }
    { auto c=good;c.agent="a2";ck("c687 verify wrong agent",(int)vp::verify(&p,c),(int)vp::Reject::UnknownAgent); }
    { auto c=good;c.session="s2";ck("c687 verify wrong session",(int)vp::verify(&p,c),(int)vp::Reject::SessionMismatch); }
    { auto c=good;c.hasCircuit=true;c.circuitCode=4242;ck("c687 verify circuit ok",(int)vp::verify(&p,c),(int)vp::Reject::None); }
    { auto c=good;c.hasCircuit=true;c.circuitCode=9999;ck("c687 verify circuit bad",(int)vp::verify(&p,c),(int)vp::Reject::CircuitMismatch); }
    { auto c=good;c.circuitCode=9999;ck("c687 verify circuit unsupplied ignored",(int)vp::verify(&p,c),(int)vp::Reject::None); }
    { vp::Peer u=p;u.port=0;ck("c687 verify unbound",(int)vp::verify(&u,good),(int)vp::Reject::UnboundPort); }
    { auto c=good;c.address="127.0.0.2";ck("c687 verify addr",(int)vp::verify(&p,c),(int)vp::Reject::AddressMismatch); }
    { auto c=good;c.address="::ffff:127.0.0.1";ck("c687 verify mapped addr",(int)vp::verify(&p,c),(int)vp::Reject::None); }
    { auto c=good;c.port=5002;ck("c687 verify port",(int)vp::verify(&p,c),(int)vp::Reject::PortMismatch); }
    { auto c=good;c.port=0;ck("c687 verify zero port",(int)vp::verify(&p,c),(int)vp::Reject::PortMismatch); }
    vp::Claim bind{"a1","s1",true,4242,"127.0.0.1",5001};
    { vp::Peer u=p;u.port=0;ck("c687 bind unbound",(int)vp::planBind(&u,bind),(int)vp::BindOutcome::Bound); }
    ck("c687 bind same",(int)vp::planBind(&p,bind),(int)vp::BindOutcome::AlreadyBoundSame);
    { auto c=bind;c.port=5002;ck("c687 bind rebind refused",(int)vp::planBind(&p,c),(int)vp::BindOutcome::PortMismatch); }
    ck("c687 bind unknown",(int)vp::planBind(nullptr,bind),(int)vp::BindOutcome::UnknownCircuit);
    { auto c=bind;c.agent="";ck("c687 bind empty",(int)vp::planBind(&p,c),(int)vp::BindOutcome::EmptyIdentity); }
    { auto c=bind;c.agent="a2";ck("c687 bind agent",(int)vp::planBind(&p,c),(int)vp::BindOutcome::AgentMismatch); }
    { auto c=bind;c.session="s2";ck("c687 bind session",(int)vp::planBind(&p,c),(int)vp::BindOutcome::SessionMismatch); }
    { auto c=bind;c.address="10.0.0.1";ck("c687 bind addr",(int)vp::planBind(&p,c),(int)vp::BindOutcome::AddressMismatch); }
    { vp::Peer u=p;u.port=0;auto c=bind;c.port=0;ck("c687 bind zero port",(int)vp::planBind(&u,c),(int)vp::BindOutcome::PortMismatch); }
    ck("c687 classify ucc",(int)vp::classify("UseCircuitCode"),(int)vp::MessageKind::UseCircuitCode);
    ck("c687 classify cam",(int)vp::classify("CompleteAgentMovement"),(int)vp::MessageKind::CompleteAgentMovement);
    ck("c687 classify ping",(int)vp::classify("StartPingCheck"),(int)vp::MessageKind::StartPingCheck);
    ck("c687 classify chat",(int)vp::classify("ChatFromViewer"),(int)vp::MessageKind::AgentSession);
    ck("c687 classify logout",(int)vp::classify("LogoutRequest"),(int)vp::MessageKind::AgentSession);
    ck("c687 classify unknown",(int)vp::classify("ObjectUpdate"),(int)vp::MessageKind::Unknown);
    ck("c687 classify empty",(int)vp::classify(""),(int)vp::MessageKind::Unknown);
    const char* names[]={"RegionHandshakeReply","ChatFromViewer","AgentUpdate","SetAlwaysRun","AgentRequestSit","AgentSit","MapBlockRequest","MapNameRequest","MapItemRequest","CreateInventoryFolder","UpdateInventoryFolder","MoveInventoryFolder","RemoveInventoryFolder","PurgeInventoryDescendents","MoveInventoryItem","CopyInventoryItem","RemoveInventoryItem","LinkInventoryItem","FetchInventoryDescendents","LogoutRequest"};
    for (const char* n: names) ck("c687 classify agent-session",(int)vp::classify(n),(int)vp::MessageKind::AgentSession);
    { auto g=vp::planGate(vp::MessageKind::AgentSession,&p,good,64,true);ck("c687 gate handle",g.handle?1:0,1);ck("c687 gate ack",g.ack?1:0,1); }
    { auto g=vp::planGate(vp::MessageKind::AgentSession,&p,good,64,false);ck("c687 gate unreliable no ack",g.ack?0:1,1); }
    { auto g=vp::planGate(vp::MessageKind::AgentSession,&p,good,31,true);ck("c687 gate short",(int)g.reject,(int)vp::Reject::ShortBody);ck("c687 gate short no ack",g.ack?0:1,1); }
    { auto g=vp::planGate(vp::MessageKind::AgentSession,&p,good,32,true);ck("c687 gate exact32",g.handle?1:0,1); }
    { vp::Claim m{"a1","s1",true,4242,"127.0.0.1",5001};auto g=vp::planGate(vp::MessageKind::CompleteAgentMovement,&p,m,40,true);ck("c687 gate cam ok",g.handle?1:0,1); }
    { vp::Claim m{"a1","s1",false,9999,"127.0.0.1",5001};auto g=vp::planGate(vp::MessageKind::CompleteAgentMovement,&p,m,40,true);ck("c687 gate cam circuit forced",g.handle?0:1,1);ck("c687 gate cam no ack",g.ack?0:1,1); }
    { vp::Claim m{"x","y",false,0,"127.0.0.1",5001};auto g=vp::planGate(vp::MessageKind::StartPingCheck,&p,m,8,true);ck("c687 gate ping endpoint",g.handle?1:0,1); }
    { vp::Claim m{"x","y",false,0,"127.0.0.1",5002};auto g=vp::planGate(vp::MessageKind::StartPingCheck,&p,m,8,true);ck("c687 gate ping port",(int)g.reject,(int)vp::Reject::PortMismatch); }
    { vp::Claim m{"x","y",false,0,"127.0.0.2",5001};auto g=vp::planGate(vp::MessageKind::StartPingCheck,&p,m,8,true);ck("c687 gate ping addr",(int)g.reject,(int)vp::Reject::AddressMismatch); }
    { auto g=vp::planGate(vp::MessageKind::Unknown,&p,good,64,true);ck("c687 gate unknown drop",g.handle?0:1,1);ck("c687 gate unknown reject",(int)g.reject,(int)vp::Reject::UnknownMessage); }
    vp::Consumer cons;
    vp::Peer unbound{"a1","s1",4242,"127.0.0.1",0};
    ck("c687 consumer add",cons.addPeer(unbound)?1:0,1);
    ck("c687 consumer add empty",cons.addPeer(vp::Peer{"","s",1,"127.0.0.1",0})?0:1,1);
    ck("c687 consumer find agent",cons.findByAgent("a1")?1:0,1);
    ck("c687 consumer find circuit",cons.findByCircuit(4242)?1:0,1);
    ck("c687 consumer find circuit miss",cons.findByCircuit(7)?0:1,1);
    ck("c687 consumer endpoint unbound",cons.findByEndpoint("127.0.0.1",5001)?0:1,1);
    { auto g=cons.gate("ChatFromViewer",good,64,true);ck("c687 consumer pre-bind drop",g.handle?0:1,1); }
    ck("c687 consumer bind",(int)cons.bind(bind),(int)vp::BindOutcome::Bound);
    ck("c687 consumer binds",(long long)cons.binds,1);
    ck("c687 consumer endpoint bound",cons.findByEndpoint("::ffff:127.0.0.1",5001)?1:0,1);
    { auto g=cons.gate("ChatFromViewer",good,64,true);ck("c687 consumer chat ok",g.handle?1:0,1);ck("c687 consumer chat ack",g.ack?1:0,1); }
    { auto c=good;c.port=5002;auto g=cons.gate("ChatFromViewer",c,64,true);ck("c687 consumer spoof port drop",g.handle?0:1,1); }
    { auto g=cons.gate("UseCircuitCode",bind,40,true);ck("c687 consumer ucc same",g.handle?1:0,1); }
    { auto c=bind;c.port=5002;auto g=cons.gate("UseCircuitCode",c,40,true);ck("c687 consumer ucc rebind drop",g.handle?0:1,1); }
    { auto g=cons.gate("StartPingCheck",vp::Claim{"x","y",false,0,"127.0.0.1",5001},8,false);ck("c687 consumer ping ok",g.handle?1:0,1); }
    { auto g=cons.gate("BogusMessage",good,64,true);ck("c687 consumer bogus drop",g.handle?0:1,1); }
    ck("c687 consumer accepted",(long long)cons.accepted,3);
    ck("c687 status peers",cons.statusLine().find("peers=1")!=std::string::npos?1:0,1);
    ck("c687 status key",cons.statusLine().find("shell.net.verified_peer_status")!=std::string::npos?1:0,1);
    ck("c687 ok687",vp::verifiedPeerOk687()?1:0,1);
    cons.teardown();
    ck("c687 teardown gate",(int)cons.gate("ChatFromViewer",good,64,true).reject,(int)vp::Reject::TornDown);
    ck("c687 teardown bind",(int)cons.bind(bind),(int)vp::BindOutcome::TornDown);
    ck("c687 teardown add",cons.addPeer(unbound)?0:1,1);
    auto countText687=[](const std::string& hay,const std::string& needle){
      long long cnt=0; size_t pos=0;
      while((pos=hay.find(needle,pos))!=std::string::npos){cnt++;pos+=needle.size();}
      return cnt; };
    ck("c687 cmake lists policy",countText687(slurp("CMakeLists.txt"),"VerifiedPeerPolicy.h"),1);
    ck("c687 stub includes policy",countText687(slurp("tools/linkpoint_base_stub.cpp"),"#include \"linkpoint_linux/VerifiedPeerPolicy.h\""),1);
    ck("c687 harness includes policy",countText687(slurp("tools/build_manifest_harness.cpp"),"#include \"linkpoint_linux/VerifiedPeerPolicy.h\""),1);
    ck("c687 doc exists",slurp("docs/C687-VERIFIED-PEER-PARAMETERS.md").empty()?0:1,1);
    int64_t v=0;
    ck("c687 abi cycle rc",lp_c687_verifiedpeer_constant(1,&v),LP_OK);
    ck("c687 abi cycle",v,687);
    ck("c687 abi msgs rc",lp_c687_verifiedpeer_constant(3,&v),LP_OK);
    ck("c687 abi msgs",v,20);
    ck("c687 abi bad",lp_c687_verifiedpeer_constant(99,&v),LP_INVALID_ARGUMENT);
    ck("c687 abi null",lp_c687_verifiedpeer_constant(0,nullptr),LP_INVALID_ARGUMENT);
    const char* str=nullptr;
    ck("c687 abi string rc",lp_c687_verifiedpeer_string(2,&str),LP_OK);
    cks("c687 abi string val",str,"diagnostics_verified_peer_pane");
    ck("c687 abi string bad",lp_c687_verifiedpeer_string(9,&str),LP_INVALID_ARGUMENT);
    int32_t dd=0;
    for(int k=0;k<4;k++){
      ck("c687 abi decision rc",lp_c687_verifiedpeer_decision(k,&dd),LP_OK);
      ck("c687 abi decision",dd,1); }
    ck("c687 abi decision bad",lp_c687_verifiedpeer_decision(9,&dd),LP_INVALID_ARGUMENT);
    ck("c687 abi plan all",lp_c687_verifiedpeer_plan(1,1,1,1,1,1,1,1,1,1,&dd),LP_OK);
    ck("c687 abi plan all val",dd,1);
    ck("c687 abi plan missing",lp_c687_verifiedpeer_plan(1,1,1,1,1,1,1,1,1,0,&dd),LP_OK);
    ck("c687 abi plan missing val",dd,0);
  }


  /* C688 HUD shared-media sheet */
  { namespace hm = linkpoint::hudsharedmedia;
    ck("c688 cycle", hm::kCycle, 688);
    ck("c688 decisions", hm::kDecisions, 4);
    ck("c688 controls std", hm::kControlsStandard, 0);
    ck("c688 controls mini", hm::kControlsMini, 1);
    ck("c688 perm owner", hm::kPermOwner, 1);
    ck("c688 perm group", hm::kPermGroup, 2);
    ck("c688 perm anyone", hm::kPermAnyone, 4);
    ck("c688 perm all", hm::kPermAll, 7);
    cks("c688 status key", hm::kStatusKey, "shell.media.shared_media_status");
    cks("c688 pane", hm::kPaneObjectName, "hud_shared_media_pane");
    cks("c688 label key", hm::kLabelKey, "hud.shared_media");
    cks("c688 addr shortcut", hm::kAddressShortcut, "Ctrl+L");
    cks("c688 back shortcut", hm::kBackShortcut, "Alt+Left");
    cks("c688 fwd shortcut", hm::kForwardShortcut, "Alt+Right");
    cks("c688 reload shortcut", hm::kReloadShortcut, "F5");
    cks("c688 close shortcut", hm::kCloseShortcut, "Esc");
    hm::Entry mini; mini.present=true; mini.controls=hm::kControlsMini;
    hm::Entry stdE; stdE.present=true; stdE.homeUrl="https://example.org/home";
    stdE.currentUrl="https://example.org/cur";
    std::vector<hm::Entry> faces={hm::Entry{},mini,hm::Entry{},stdE};
    auto media=hm::listMediaFaces(faces);
    ck("c688 media count",(long long)media.size(),2);
    ck("c688 media first",media[0],1);
    ck("c688 media second",media[1],3);
    ck("c688 media empty",(long long)hm::listMediaFaces({hm::Entry{}}).size(),0);
    auto r0=hm::resolveMediaFace(faces,0);
    ck("c688 resolve fallback found",r0.found?1:0,1);
    ck("c688 resolve fallback face",r0.faceIndex,1);
    ck("c688 resolve fallback not picked",r0.isPickedFace?1:0,0);
    auto r3=hm::resolveMediaFace(faces,3);
    ck("c688 resolve picked face",r3.faceIndex,3);
    ck("c688 resolve picked flag",r3.isPickedFace?1:0,1);
    ck("c688 resolve oob fallback",hm::resolveMediaFace(faces,99).faceIndex,1);
    ck("c688 resolve neg fallback",hm::resolveMediaFace(faces,-1).faceIndex,1);
    ck("c688 resolve none",hm::resolveMediaFace({hm::Entry{}},0).found?1:0,0);
    std::vector<std::vector<hm::Entry>> members={{hm::Entry{}},{hm::Entry{},stdE},{mini}};
    auto lm=hm::findFirstLinksetMediaFace(members);
    ck("c688 linkset found",lm.found?1:0,1);
    ck("c688 linkset member",lm.memberIndex,1);
    ck("c688 linkset face",lm.faceIndex,1);
    ck("c688 linkset none",hm::findFirstLinksetMediaFace({{hm::Entry{}}}).found?1:0,0);
    ck("c688 firstclick focused",hm::firstClickShouldInteract(true,false,false)?1:0,1);
    ck("c688 firstclick flag+setting",hm::firstClickShouldInteract(false,true,true)?1:0,1);
    ck("c688 firstclick flag only",hm::firstClickShouldInteract(false,true,false)?1:0,0);
    ck("c688 firstclick setting only",hm::firstClickShouldInteract(false,false,true)?1:0,0);
    ck("c688 open firstclick nonmedia",hm::shouldOpenOnFirstClick(faces,0,true,true).found?1:0,0);
    ck("c688 open firstclick focused",hm::shouldOpenOnFirstClick(faces,3,true,false).faceIndex,3);
    { auto f2=faces; f2[3].firstClickInteract=true;
      ck("c688 open firstclick flag",hm::shouldOpenOnFirstClick(f2,3,false,true).found?1:0,1);
      ck("c688 open firstclick denied",hm::shouldOpenOnFirstClick(f2,3,false,false).found?1:0,0); }
    ck("c688 permits anyone",hm::permits(hm::kPermAnyone,false,false)?1:0,1);
    ck("c688 permits owner",hm::permits(hm::kPermOwner,true,false)?1:0,1);
    ck("c688 permits owner denied",hm::permits(hm::kPermOwner,false,true)?1:0,0);
    ck("c688 permits group",hm::permits(hm::kPermGroup,false,true)?1:0,1);
    ck("c688 permits group denied",hm::permits(hm::kPermGroup,true,false)?1:0,0);
    ck("c688 permits none",hm::permits(0,true,true)?1:0,0);
    ck("c688 can control default",hm::canControlMedia(stdE,false,false)?1:0,1);
    ck("c688 edit std",hm::canEditUrlOrNavigate(stdE,false,false)?1:0,1);
    ck("c688 edit mini never",hm::canEditUrlOrNavigate(mini,true,true)?1:0,0);
    { auto e=stdE; e.permsControl=hm::kPermOwner;
      ck("c688 edit owner-only denied",hm::canEditUrlOrNavigate(e,false,true)?1:0,0);
      ck("c688 edit owner-only ok",hm::canEditUrlOrNavigate(e,true,false)?1:0,1); }
    ck("c688 effective current",hm::effectiveUrl(stdE)=="https://example.org/cur"?1:0,1);
    { auto e=stdE; e.currentUrl="";
      ck("c688 effective home",hm::effectiveUrl(e)=="https://example.org/home"?1:0,1); }
    ck("c688 active impl",hm::activeUrlFor(stdE,"https://impl.example/")=="https://impl.example/"?1:0,1);
    ck("c688 active blank impl",hm::activeUrlFor(stdE,"  ")=="https://example.org/cur"?1:0,1);
    { auto e=stdE; e.whitelistEnable=true; e.whitelist={"","https://ok.example/"};
      ck("c688 whitelist match",hm::passesWhitelist(e,"https://ok.example/x")?1:0,1);
      ck("c688 whitelist empty no match",hm::passesWhitelist(e,"https://evil.example/")?1:0,0);
      ck("c688 nav allowed",hm::isNavigationAllowed(e,"https://ok.example/x",false,false)?1:0,1);
      e.permsInteract=hm::kPermOwner;
      ck("c688 nav interact denied",hm::isNavigationAllowed(e,"https://ok.example/x",false,false)?1:0,0); }
    ck("c688 whitelist off",hm::passesWhitelist(stdE,"https://anything.example/")?1:0,1);
    ck("c688 about blank",hm::isAboutBlank(" About:Blank ")?1:0,1);
    ck("c688 about not blank",hm::isAboutBlank("about:config")?1:0,0);
    ck("c688 http ok",hm::isHttpOrHttps("http://e.org")?1:0,1);
    ck("c688 https ok",hm::isHttpOrHttps("HTTPS://e.org/x")?1:0,1);
    ck("c688 https no host",hm::isHttpOrHttps("https://")?1:0,0);
    ck("c688 https slash host",hm::isHttpOrHttps("https:///x")?1:0,0);
    ck("c688 file not http",hm::isHttpOrHttps("file:///etc/passwd")?1:0,0);
    ck("c688 allowed scheme blank",hm::isAllowedWebViewScheme("about:blank")?1:0,1);
    ck("c688 allowed scheme data",hm::isAllowedWebViewScheme("data:text/html,x")?1:0,0);
    ck("c688 normalize bare",hm::normalizeUserUrl(" example.org/x ")=="https://example.org/x"?1:0,1);
    ck("c688 normalize blank",hm::normalizeUserUrl("  ").empty()?1:0,1);
    ck("c688 normalize https keep",hm::normalizeUserUrl("https://e.org")=="https://e.org"?1:0,1);
    ck("c688 normalize http keep",hm::normalizeUserUrl("http://e.org")=="http://e.org"?1:0,1);
    ck("c688 normalize scheme-relative",hm::normalizeUserUrl("//e.org/a")=="https://e.org/a"?1:0,1);
    ck("c688 normalize hostport",hm::normalizeUserUrl("e.org:8080/a")=="https://e.org:8080/a"?1:0,1);
    ck("c688 normalize data refused",hm::normalizeUserUrl("data:text/html,x").empty()?1:0,1);
    ck("c688 normalize file refused",hm::normalizeUserUrl("file:///etc/passwd").empty()?1:0,1);
    ck("c688 normalize js refused",hm::normalizeUserUrl("javascript:alert(1)").empty()?1:0,1);
    ck("c688 normalize about blank",hm::normalizeUserUrl("about:blank")=="about:blank"?1:0,1);
    ck("c688 normalize space refused",hm::normalizeUserUrl("e.org/a b").empty()?1:0,1);
    ck("c688 ctype hls",hm::normalizeContentTypeForPlugin("application/vnd.apple.mpegurl")=="video/x-mpegurl"?1:0,1);
    ck("c688 ctype hls2",hm::normalizeContentTypeForPlugin("application/x-mpegurl; charset=utf-8")=="video/x-mpegurl"?1:0,1);
    ck("c688 ctype xhtml",hm::normalizeContentTypeForPlugin("application/xhtml+xml")=="text/html"?1:0,1);
    ck("c688 ctype blank",hm::normalizeContentTypeForPlugin(" ").empty()?1:0,1);
    ck("c688 ctype passthrough",hm::normalizeContentTypeForPlugin("Video/MP4")=="Video/MP4"?1:0,1);
    ck("c688 fallback mp4",hm::fallbackContentTypeForUrl("https://e.org/a.mp4?x=1")=="video/mp4"?1:0,1);
    ck("c688 fallback m3u8",hm::fallbackContentTypeForUrl("https://e.org/a.m3u8")=="video/mp4"?1:0,1);
    ck("c688 fallback mp3",hm::fallbackContentTypeForUrl("https://e.org/a.mp3")=="audio/mpeg"?1:0,1);
    ck("c688 fallback html",hm::fallbackContentTypeForUrl("https://e.org/page")=="text/html"?1:0,1);
    ck("c688 fallback nonhttp",hm::fallbackContentTypeForUrl("file:///a.mp4").empty()?1:0,1);
    ck("c688 plugin html",(int)hm::resolvePlugin("https://e.org/",true,"text/html; charset=utf-8"),(int)hm::Plugin::Web);
    ck("c688 plugin video",(int)hm::resolvePlugin("https://e.org/",true,"video/mp4"),(int)hm::Plugin::Video);
    ck("c688 plugin audio",(int)hm::resolvePlugin("https://e.org/",true,"audio/ogg"),(int)hm::Plugin::Video);
    ck("c688 plugin unknown ctype",(int)hm::resolvePlugin("https://e.org/",true,"image/png"),(int)hm::Plugin::Unknown);
    ck("c688 plugin http noprobe",(int)hm::resolvePlugin("https://e.org/a.mp4",false,""),(int)hm::Plugin::Unknown);
    ck("c688 plugin data blocked",(int)hm::resolvePlugin("data:text/html,x",false,""),(int)hm::Plugin::Unknown);
    ck("c688 plugin libvlc",(int)hm::resolvePlugin("libvlc://stream",false,""),(int)hm::Plugin::Video);
    ck("c688 plugin blank web",(int)hm::resolvePlugin("about:blank",false,""),(int)hm::Plugin::Web);
    ck("c688 plugin fallback video",(int)hm::resolvePluginWithFallback("https://e.org/a.webm",false,"").first,(int)hm::Plugin::Video);
    ck("c688 plugin fallback mime",hm::resolvePluginWithFallback("https://e.org/a.webm",false,"").second=="video/mp4"?1:0,1);
    ck("c688 plugin fallback hls",(int)hm::resolvePluginWithFallback("https://e.org/",true,"application/x-mpegurl").first,(int)hm::Plugin::Video);
    ck("c688 plugin fallback blocked",(int)hm::resolvePluginWithFallback("file:///a.mp4",false,"").first,(int)hm::Plugin::Unknown);
    cks("c688 state loading",hm::playbackStateKey(hm::PlaybackState::Loading),"shell.media.state_loading");
    cks("c688 state playing",hm::playbackStateKey(hm::PlaybackState::Playing),"shell.media.state_playing");
    cks("c688 state idle",hm::playbackStateKey(hm::PlaybackState::Idle),"shell.media.state_idle");
    ck("c688 display strip",hm::formatDisplayUrl("https://e.org/x")=="e.org/x"?1:0,1);
    ck("c688 display strip case",hm::formatDisplayUrl("HTTP://e.org")=="e.org"?1:0,1);
    ck("c688 display blank",hm::formatDisplayUrl(" ").empty()?1:0,1);
    ck("c688 gesture no mute",hm::mediaPlaybackRequiresUserGesture(false)?1:0,1);
    ck("c688 gesture mute ok",hm::mediaPlaybackRequiresUserGesture(true)?1:0,0);
    ck("c688 mute script",hm::muteFallbackScript(true).find("el.muted=true")!=std::string::npos?1:0,1);
    ck("c688 unmute script",hm::muteFallbackScript(false).find("el.muted=false")!=std::string::npos?1:0,1);
    hm::Consumer cons;
    ck("c688 consumer nav not open",(int)cons.planNavigate("e.org",true,true).refusal,(int)hm::Refusal::NotOpen);
    ck("c688 consumer open bad",cons.open(hm::Resolved{},stdE)?0:1,1);
    ck("c688 consumer open",cons.open(r3,stdE)?1:0,1);
    ck("c688 consumer is open",cons.isOpen()?1:0,1);
    auto nav=cons.planNavigate("example.org/new",false,false);
    ck("c688 consumer nav allowed",nav.allowed?1:0,1);
    ck("c688 consumer nav url",nav.url=="https://example.org/new"?1:0,1);
    ck("c688 consumer nav bad",(int)cons.planNavigate("data:text/html,x",false,false).refusal,(int)hm::Refusal::BadUrl);
    ck("c688 consumer allowed count",cons.allowed(),1);
    ck("c688 consumer bad count",cons.refusals(hm::Refusal::BadUrl),1);
    ck("c688 consumer status",cons.statusLine().find("shell.media.shared_media_status")!=std::string::npos?1:0,1);
    hm::Consumer miniCons; miniCons.open(hm::resolveMediaFace(faces,1),mini);
    ck("c688 consumer mini refused",(int)miniCons.planNavigate("e.org",true,true).refusal,(int)hm::Refusal::ControlsMini);
    { hm::Consumer c2; auto e=stdE; e.whitelistEnable=true; e.whitelist={"https://ok.example/"};
      c2.open(r3,e);
      ck("c688 consumer whitelist refused",(int)c2.planNavigate("https://evil.example/",false,false).refusal,(int)hm::Refusal::WhitelistBlocked);
      e.permsInteract=hm::kPermOwner; hm::Consumer c3; c3.open(r3,e);
      ck("c688 consumer interact refused",(int)c3.planNavigate("https://ok.example/x",false,false).refusal,(int)hm::Refusal::NoInteract); }
    ck("c688 ok688",hm::hudSharedMediaOk688()?1:0,1);
    cons.teardown();
    ck("c688 teardown nav",(int)cons.planNavigate("e.org",true,true).refusal,(int)hm::Refusal::TornDown);
    ck("c688 teardown open",cons.open(r3,stdE)?0:1,1);
    auto countText688=[](const std::string& hay,const std::string& needle){
      long long cnt=0; size_t pos=0;
      while((pos=hay.find(needle,pos))!=std::string::npos){cnt++;pos+=needle.size();}
      return cnt; };
    ck("c688 cmake lists policy",countText688(slurp("CMakeLists.txt"),"HudSharedMediaPolicy.h"),1);
    ck("c688 stub includes policy",countText688(slurp("tools/linkpoint_base_stub.cpp"),"#include \"linkpoint_linux/HudSharedMediaPolicy.h\""),1);
    ck("c688 harness includes policy",countText688(slurp("tools/build_manifest_harness.cpp"),"#include \"linkpoint_linux/HudSharedMediaPolicy.h\""),1);
    ck("c688 doc exists",slurp("docs/C688-HUD-SHARED-MEDIA-PARAMETERS.md").empty()?0:1,1);
    int64_t v=0;
    ck("c688 abi cycle rc",lp_c688_hudsharedmedia_constant(1,&v),LP_OK);
    ck("c688 abi cycle",v,688);
    ck("c688 abi perm rc",lp_c688_hudsharedmedia_constant(3,&v),LP_OK);
    ck("c688 abi perm",v,7);
    ck("c688 abi bad",lp_c688_hudsharedmedia_constant(99,&v),LP_INVALID_ARGUMENT);
    ck("c688 abi null",lp_c688_hudsharedmedia_constant(0,nullptr),LP_INVALID_ARGUMENT);
    const char* str=nullptr;
    ck("c688 abi string rc",lp_c688_hudsharedmedia_string(2,&str),LP_OK);
    cks("c688 abi string val",str,"hud_shared_media_pane");
    ck("c688 abi string bad",lp_c688_hudsharedmedia_string(9,&str),LP_INVALID_ARGUMENT);
    int32_t dd=0;
    for(int k=0;k<4;k++){
      ck("c688 abi decision rc",lp_c688_hudsharedmedia_decision(k,&dd),LP_OK);
      ck("c688 abi decision",dd,1); }
    ck("c688 abi decision bad",lp_c688_hudsharedmedia_decision(9,&dd),LP_INVALID_ARGUMENT);
    ck("c688 abi plan all",lp_c688_hudsharedmedia_plan(1,1,1,1,1,1,1,1,1,1,&dd),LP_OK);
    ck("c688 abi plan all val",dd,1);
    ck("c688 abi plan missing",lp_c688_hudsharedmedia_plan(1,1,1,1,1,1,1,1,1,0,&dd),LP_OK);
    ck("c688 abi plan missing val",dd,0);
  }


  { namespace io = linkpoint::incomingoffer;
    ck("c689 cycle", io::kCycle, 689);
    ck("c689 decisions", io::kDecisions, 4);
    cks("c689 dock", io::kDockObjectName, "incoming_offer_dock");
    cks("c689 label", io::kLabelKey, "im.incoming_offer");
    cks("c689 status", io::kStatusKey, "shell.im.incoming_offer_status");
    const int offers[]={3,4,9,22,25,26,27,38};
    for(int d:offers) ck("c689 offer dialog", io::isOfferDialog(d)?1:0, 1);
    const int non[]={0,1,2,5,6,7,10,11,23,24,28,29,30,31,39,40,41,42,-1,99};
    for(int d:non) ck("c689 non-offer dialog", io::isOfferDialog(d)?1:0, 0);
    ck("c689 kind inv", (int)io::classify(4), (int)io::Kind::Inventory);
    ck("c689 kind task", (int)io::classify(9), (int)io::Kind::TaskInventory);
    ck("c689 kind group", (int)io::classify(3), (int)io::Kind::GroupInvitation);
    ck("c689 kind friend", (int)io::classify(38), (int)io::Kind::Friendship);
    ck("c689 kind lure", (int)io::classify(22), (int)io::Kind::Lure);
    ck("c689 kind godlike", (int)io::classify(25), (int)io::Kind::GodlikeLure);
    ck("c689 kind teleport", (int)io::classify(26), (int)io::Kind::TeleportRequest);
    ck("c689 kind notice", (int)io::classify(27), (int)io::Kind::GroupNotice);
    struct R{io::Kind k;int a;int d;};
    const R rs[]={{io::Kind::Inventory,5,6},{io::Kind::TaskInventory,10,11},
      {io::Kind::GroupInvitation,30,31},{io::Kind::Friendship,39,40},
      {io::Kind::Lure,23,24},{io::Kind::GroupNotice,28,29},
      {io::Kind::GodlikeLure,-1,-1},{io::Kind::TeleportRequest,-1,-1},
      {io::Kind::NotOffer,-1,-1}};
    for(auto&x:rs){ ck("c689 reply accept", io::replyDialog(x.k,true), x.a);
                    ck("c689 reply decline", io::replyDialog(x.k,false), x.d); }
    ck("c689 dnd godlike", io::bypassesDnd(io::Kind::GodlikeLure)?1:0, 1);
    ck("c689 dnd inv", io::bypassesDnd(io::Kind::Inventory)?1:0, 0);
    ck("c689 dnd lure", io::bypassesDnd(io::Kind::Lure)?1:0, 0);
    io::Bucket inv(17,0); inv[0]=7; inv[16]=1;
    auto p=io::parseBucket(io::Kind::Inventory,inv);
    ck("c689 bucket inv ok", p.ok?1:0, 1);
    ck("c689 bucket inv type", p.assetType, 7);
    ck("c689 bucket inv id", p.id[15], 1);
    ck("c689 bucket inv hasid", p.hasId?1:0, 1);
    ck("c689 bucket short", io::parseBucket(io::Kind::Inventory,io::Bucket(16,1)).ok?1:0, 0);
    ck("c689 bucket long", io::parseBucket(io::Kind::Inventory,io::Bucket(18,1)).ok?1:0, 0);
    ck("c689 bucket zero id", io::parseBucket(io::Kind::Inventory,io::Bucket(17,0)).ok?1:0, 0);
    ck("c689 bucket task", io::parseBucket(io::Kind::TaskInventory,inv).ok?1:0, 1);
    ck("c689 bucket notice", io::parseBucket(io::Kind::GroupNotice,inv).ok?1:0, 1);
    io::Bucket grp(16,0); grp[0]=3;
    ck("c689 bucket group", io::parseBucket(io::Kind::GroupInvitation,grp).ok?1:0, 1);
    ck("c689 bucket group zero", io::parseBucket(io::Kind::GroupInvitation,io::Bucket(16,0)).ok?1:0, 0);
    ck("c689 bucket group 17", io::parseBucket(io::Kind::GroupInvitation,inv).ok?1:0, 0);
    ck("c689 bucket friend empty", io::parseBucket(io::Kind::Friendship,{}).ok?1:0, 1);
    ck("c689 bucket friend junk", io::parseBucket(io::Kind::Friendship,io::Bucket{1}).ok?1:0, 0);
    ck("c689 bucket lure opaque", io::parseBucket(io::Kind::Lure,io::Bucket{9,9,9}).ok?1:0, 1);
    ck("c689 bucket lure empty", io::parseBucket(io::Kind::Lure,{}).ok?1:0, 1);
    ck("c689 bucket noto", io::parseBucket(io::Kind::NotOffer,inv).ok?1:0, 0);
    io::Consumer c;
    io::Offer o{"o1","s1","Sender",4,inv,"hi"};
    auto i1=c.intake(o,false,false);
    ck("c689 intake queued", i1.queued?1:0, 1);
    ck("c689 intake surface", i1.surface?1:0, 1);
    ck("c689 intake refusal", (int)i1.refusal, (int)io::Refusal::None);
    ck("c689 pending 1", (long long)c.pendingCount(), 1);
    ck("c689 dup", (int)c.intake(o,false,false).refusal, (int)io::Refusal::Duplicate);
    ck("c689 pending still 1", (long long)c.pendingCount(), 1);
    io::Offer dnd{"o2","s2","Two",38,{},"x"};
    auto i2=c.intake(dnd,false,true);
    ck("c689 dnd queued", i2.queued?1:0, 1);
    ck("c689 dnd no surface", i2.surface?1:0, 0);
    io::Offer god{"o3","s3","God",25,{1,2},"x"};
    ck("c689 godlike surfaces dnd", c.intake(god,false,true).surface?1:0, 1);
    io::Offer mut{"o4","s4","Muted",38,{},"x"};
    auto mi=c.intake(mut,true,false);
    ck("c689 muted autodecline", mi.autoDecline?1:0, 1);
    ck("c689 muted no queue", mi.queued?1:0, 0);
    ck("c689 muted no surface", mi.surface?1:0, 0);
    ck("c689 muted reply", mi.replyDialogCode, 40);
    ck("c689 muted refusal", (int)mi.refusal, (int)io::Refusal::MutedSender);
    io::Offer mutInv{"o5","s5","MutedInv",4,inv,"x"};
    auto miv=c.intake(mutInv,true,false);
    ck("c689 muted inv reply", miv.replyDialogCode, 6);
    ck("c689 muted inv bucket echo", (long long)miv.replyBucket.size(), 17);
    io::Offer bad{"o6","s6","Bad",4,io::Bucket(3,1),"x"};
    ck("c689 malformed", (int)c.intake(bad,false,false).refusal, (int)io::Refusal::MalformedBucket);
    io::Offer plain{"o7","s7","Plain",0,{},"x"};
    ck("c689 plain not offer", (int)c.intake(plain,false,false).refusal, (int)io::Refusal::NotOffer);
    io::Offer nosend{"o8","","NoSender",38,{},"x"};
    ck("c689 empty sender", (int)c.intake(nosend,false,false).refusal, (int)io::Refusal::EmptySender);
    auto rp=c.respond("o1",true);
    ck("c689 accept send", rp.send?1:0, 1);
    ck("c689 accept dialog", rp.dialog, 5);
    cks("c689 accept to", rp.toId.c_str(), "s1");
    ck("c689 accept bucket echo", (long long)rp.bucket.size(), 17);
    ck("c689 stale accept", (int)c.respond("o1",true).refusal, (int)io::Refusal::NotPending);
    auto rd=c.respond("o2",false);
    ck("c689 decline dialog", rd.dialog, 40);
    auto rg=c.respond("o3",true);
    ck("c689 godlike no im reply", rg.send?1:0, 0);
    ck("c689 godlike dialog -1", rg.dialog, -1);
    ck("c689 pending 0", (long long)c.pendingCount(), 0);
    ck("c689 queued count", c.queued(), 3);
    ck("c689 accepted count", c.accepted(), 2);
    ck("c689 declined count", c.declined(), 1);
    ck("c689 autodeclined count", c.autoDeclined(), 2);
    ck("c689 refused count", c.refused(), 5);
    cks("c689 consumer status", c.statusKey().c_str(), "shell.im.incoming_offer_status");
    ck("c689 ok689", io::incomingOfferOk689()?1:0, 1);
    c.teardown();
    ck("c689 teardown intake", (int)c.intake(o,false,false).refusal, (int)io::Refusal::TornDown);
    ck("c689 teardown respond", (int)c.respond("o1",true).refusal, (int)io::Refusal::TornDown);
    auto countText689=[](const std::string& hay,const std::string& needle){
      long long cnt=0; size_t pos=0;
      while((pos=hay.find(needle,pos))!=std::string::npos){cnt++;pos+=needle.size();}
      return cnt; };
    ck("c689 cmake lists policy",countText689(slurp("CMakeLists.txt"),"IncomingOfferPolicy.h"),1);
    ck("c689 stub includes policy",countText689(slurp("tools/linkpoint_base_stub.cpp"),"#include \"linkpoint_linux/IncomingOfferPolicy.h\""),1);
    ck("c689 harness includes policy",countText689(slurp("tools/build_manifest_harness.cpp"),"#include \"linkpoint_linux/IncomingOfferPolicy.h\""),1);
    ck("c689 doc exists",slurp("docs/C689-INCOMING-OFFER-PARAMETERS.md").empty()?0:1,1);
    int64_t v=0;
    ck("c689 abi cycle rc",lp_c689_incomingoffer_constant(1,&v),LP_OK);
    ck("c689 abi cycle",v,689);
    ck("c689 abi friend rc",lp_c689_incomingoffer_constant(3,&v),LP_OK);
    ck("c689 abi friend",v,38);
    ck("c689 abi bad",lp_c689_incomingoffer_constant(99,&v),LP_INVALID_ARGUMENT);
    ck("c689 abi null",lp_c689_incomingoffer_constant(0,nullptr),LP_INVALID_ARGUMENT);
    const char* str=nullptr;
    ck("c689 abi string rc",lp_c689_incomingoffer_string(2,&str),LP_OK);
    cks("c689 abi string val",str,"incoming_offer_dock");
    ck("c689 abi string bad",lp_c689_incomingoffer_string(9,&str),LP_INVALID_ARGUMENT);
    int32_t dd=0;
    for(int k=0;k<4;k++){
      ck("c689 abi decision rc",lp_c689_incomingoffer_decision(k,&dd),LP_OK);
      ck("c689 abi decision",dd,1); }
    ck("c689 abi decision bad",lp_c689_incomingoffer_decision(9,&dd),LP_INVALID_ARGUMENT);
    ck("c689 abi plan all",lp_c689_incomingoffer_plan(1,1,1,1,1,1,1,1,1,1,&dd),LP_OK);
    ck("c689 abi plan all val",dd,1);
    ck("c689 abi plan missing",lp_c689_incomingoffer_plan(1,1,1,1,1,1,1,1,1,0,&dd),LP_OK);
    ck("c689 abi plan missing val",dd,0);
  }

  { namespace lb = linkpoint::localizedbanner;
    ck("c690 cycle", lb::kCycle, 690);
    ck("c690 decisions", lb::kDecisions, 4);
    cks("c690 dock", lb::kDockObjectName, "localized_message_banner_dock");
    cks("c690 label", lb::kLabelKey, "notices.banner");
    cks("c690 status", lb::kStatusKey, "shell.notices.localized_banner_status");
    struct K{const char* key; lb::Action a;};
    const K ks[]={{"session.caps.unreachable",lb::Action::Retry},
      {"session.circuit.no_answer",lb::Action::Retry},
      {"session.disconnected.by_simulator",lb::Action::AcknowledgeToLogin},
      {"session.disconnected.no_response",lb::Action::AcknowledgeToLogin},
      {"inventory.offer_received",lb::Action::View},
      {"chat.session.closed_reason",lb::Action::None},
      {"chat.invite.failed",lb::Action::None},
      {"unknown.key",lb::Action::None},{"",lb::Action::None}};
    for(auto&x:ks) ck("c690 key action",(int)lb::actionForKey(x.key),(int)x.a);
    ck("c690 mapped retry",lb::isMappedKey("session.caps.unreachable")?1:0,1);
    ck("c690 mapped chat",lb::isMappedKey("chat.invite.failed")?1:0,1);
    ck("c690 mapped unknown",lb::isMappedKey("unknown.key")?1:0,0);
    ck("c690 mapped raw",lb::isMappedKey("")?1:0,0);
    auto retry=lb::controlsForKey("session.caps.unreachable");
    ck("c690 retry primary",(int)retry.primary,(int)lb::Action::Retry);
    cks("c690 retry label",retry.primaryLabelKey,"common.retry");
    ck("c690 retry dismiss",retry.showsDismiss?1:0,1);
    ck("c690 retry keeps",retry.dismissesOnPrimary?1:0,0);
    ck("c690 circuit equals retry",lb::controlsForKey("session.circuit.no_answer")==retry?1:0,1);
    auto view=lb::controlsForKey("inventory.offer_received");
    ck("c690 view primary",(int)view.primary,(int)lb::Action::View);
    ck("c690 view no label",view.primaryLabelKey==nullptr?1:0,1);
    ck("c690 view dismiss",view.showsDismiss?1:0,1);
    ck("c690 view dismisses",view.dismissesOnPrimary?1:0,1);
    for(const char* key:{"session.disconnected.by_simulator","session.disconnected.no_response"}){
      auto ack=lb::controlsForKey(key);
      ck("c690 ack primary",(int)ack.primary,(int)lb::Action::AcknowledgeToLogin);
      cks("c690 ack label",ack.primaryLabelKey,"common.dismiss");
      ck("c690 ack no duplicate",ack.showsDismiss?1:0,0);
      ck("c690 ack dismisses",ack.dismissesOnPrimary?1:0,1);
      ck("c690 ack esc refused",lb::escDismisses(ack)?1:0,0);
    }
    for(const char* key:{"chat.session.closed_reason","chat.invite.failed","unknown.key",""}){
      ck("c690 dismiss only",lb::controlsForKey(key)==lb::dismissOnly()?1:0,1);
      ck("c690 esc dismisses",lb::escDismisses(lb::controlsForKey(key))?1:0,1);
    }
    ck("c690 retry renders with handler",lb::renderPlan(retry,true,false).renderPrimary?1:0,1);
    ck("c690 retry hidden no handler",lb::renderPlan(retry,false,false).renderPrimary?1:0,0);
    ck("c690 retry dismiss renders",lb::renderPlan(retry,false,false).renderDismiss?1:0,1);
    cks("c690 retry render label",lb::renderPlan(retry,true,false).primaryLabelKey,"common.retry");
    ck("c690 view never renders",lb::renderPlan(view,true,true).renderPrimary?1:0,0);
    ck("c690 view dismiss renders",lb::renderPlan(view,true,true).renderDismiss?1:0,1);
    auto ack=lb::controlsForKey("session.disconnected.no_response");
    ck("c690 ack renders no hook",lb::renderPlan(ack,false,false).renderPrimary?1:0,1);
    ck("c690 ack no dismiss render",lb::renderPlan(ack,false,false).renderDismiss?1:0,0);
    lb::Consumer c;
    ck("c690 present retry",(int)c.present({"r1","session.caps.unreachable"}),(int)lb::Refusal::None);
    ck("c690 present dup",(int)c.present({"r1","session.caps.unreachable"}),(int)lb::Refusal::Duplicate);
    ck("c690 present ack",(int)c.present({"a1","session.disconnected.by_simulator"}),(int)lb::Refusal::None);
    ck("c690 present view",(int)c.present({"v1","inventory.offer_received"}),(int)lb::Refusal::None);
    ck("c690 present raw",(int)c.present({"u1",""}),(int)lb::Refusal::None);
    ck("c690 pending 4",(long long)c.pendingCount(),4);
    auto noHandler=c.activatePrimary("r1",false,false);
    ck("c690 retry no handler refused",(int)noHandler.refusal,(int)lb::Refusal::PrimaryNotRendered);
    auto fired=c.activatePrimary("r1",true,false);
    ck("c690 retry fired",fired.ok?1:0,1);
    ck("c690 retry steps",(long long)fired.steps.size(),1);
    ck("c690 retry step",(int)fired.steps[0],(int)lb::Step::FireRetryHook);
    ck("c690 retry stays pending",(long long)c.pendingCount(),4);
    ck("c690 view activate refused",(int)c.activatePrimary("v1",true,true).refusal,(int)lb::Refusal::PrimaryNotRendered);
    ck("c690 raw no primary",(int)c.activatePrimary("u1",true,true).refusal,(int)lb::Refusal::NoPrimary);
    ck("c690 missing activate",(int)c.activatePrimary("zz",true,true).refusal,(int)lb::Refusal::NotPresent);
    ck("c690 ack esc refused",(int)c.dismiss("a1",true).refusal,(int)lb::Refusal::EscRefused);
    ck("c690 ack still pending",(long long)c.pendingCount(),4);
    auto acked=c.activatePrimary("a1",false,true);
    ck("c690 ack ok",acked.ok?1:0,1);
    ck("c690 ack steps",(long long)acked.steps.size(),2);
    ck("c690 ack hook first",(int)acked.steps[0],(int)lb::Step::FireAcknowledgeHook);
    ck("c690 ack dismiss second",(int)acked.steps[1],(int)lb::Step::DismissNotice);
    ck("c690 ack removed",(long long)c.pendingCount(),3);
    ck("c690 stale ack",(int)c.activatePrimary("a1",false,true).refusal,(int)lb::Refusal::NotPresent);
    auto esc=c.dismiss("u1",true);
    ck("c690 raw esc ok",esc.ok?1:0,1);
    ck("c690 raw esc step",(int)esc.steps[0],(int)lb::Step::DismissNotice);
    ck("c690 dismiss missing",(int)c.dismiss("u1",false).refusal,(int)lb::Refusal::NotPresent);
    ck("c690 presented count",c.presented(),4);
    ck("c690 activated count",c.activated(),2);
    ck("c690 dismissed count",c.dismissed(),1);
    ck("c690 refused count",c.refused(),8);
    cks("c690 consumer status",c.statusKey(),"shell.notices.localized_banner_status");
    ck("c690 ok690",lb::localizedBannerOk690()?1:0,1);
    c.teardown();
    ck("c690 teardown present",(int)c.present({"x1","session.caps.unreachable"}),(int)lb::Refusal::TornDown);
    ck("c690 teardown activate",(int)c.activatePrimary("r1",true,true).refusal,(int)lb::Refusal::TornDown);
    ck("c690 teardown dismiss",(int)c.dismiss("r1",false).refusal,(int)lb::Refusal::TornDown);
    auto countText690=[](const std::string& hay,const std::string& needle){
      long long cnt=0; size_t pos=0;
      while((pos=hay.find(needle,pos))!=std::string::npos){cnt++;pos+=needle.size();}
      return cnt; };
    ck("c690 cmake lists policy",countText690(slurp("CMakeLists.txt"),"LocalizedMessageBannerPolicy.h"),1);
    ck("c690 stub includes policy",countText690(slurp("tools/linkpoint_base_stub.cpp"),"#include \"linkpoint_linux/LocalizedMessageBannerPolicy.h\""),1);
    ck("c690 harness includes policy",countText690(slurp("tools/build_manifest_harness.cpp"),"#include \"linkpoint_linux/LocalizedMessageBannerPolicy.h\""),1);
    ck("c690 doc exists",slurp("docs/C690-LOCALIZED-MESSAGE-BANNER-PARAMETERS.md").empty()?0:1,1);
    int64_t v=0;
    ck("c690 abi cycle rc",lp_c690_localizedbanner_constant(1,&v),LP_OK);
    ck("c690 abi cycle",v,690);
    ck("c690 abi keys rc",lp_c690_localizedbanner_constant(3,&v),LP_OK);
    ck("c690 abi keys",v,7);
    ck("c690 abi bad",lp_c690_localizedbanner_constant(99,&v),LP_INVALID_ARGUMENT);
    ck("c690 abi null",lp_c690_localizedbanner_constant(0,nullptr),LP_INVALID_ARGUMENT);
    const char* str=nullptr;
    ck("c690 abi string rc",lp_c690_localizedbanner_string(2,&str),LP_OK);
    cks("c690 abi string val",str,"localized_message_banner_dock");
    ck("c690 abi string bad",lp_c690_localizedbanner_string(9,&str),LP_INVALID_ARGUMENT);
    int32_t dd=0;
    for(int k=0;k<4;k++){
      ck("c690 abi decision rc",lp_c690_localizedbanner_decision(k,&dd),LP_OK);
      ck("c690 abi decision",dd,1); }
    ck("c690 abi decision bad",lp_c690_localizedbanner_decision(9,&dd),LP_INVALID_ARGUMENT);
    ck("c690 abi plan all",lp_c690_localizedbanner_plan(1,1,1,1,1,1,1,1,1,1,&dd),LP_OK);
    ck("c690 abi plan all val",dd,1);
    ck("c690 abi plan missing",lp_c690_localizedbanner_plan(1,1,1,1,1,1,1,1,1,0,&dd),LP_OK);
    ck("c690 abi plan missing val",dd,0);
  }

  { namespace fo = linkpoint::findoriginal;
    ck("c691 cycle", fo::kCycle, 691);
    ck("c691 decisions", fo::kDecisions, 4);
    ck("c691 max depth", fo::kMaxChainDepth, 16);
    cks("c691 dock", fo::kDockObjectName, "inventory_find_original_action");
    cks("c691 label", fo::kLabelKey, "inventory.find_original");
    cks("c691 status", fo::kStatusKey, "shell.inventory.find_original_status");
    cks("c691 shortcut", fo::kShortcut, "Ctrl+Shift+O");
    ck("c691 zero empty", fo::isZeroId("")?1:0, 1);
    ck("c691 zero uuid", fo::isZeroId("00000000-0000-0000-0000-000000000000")?1:0, 1);
    ck("c691 zero real", fo::isZeroId("orig")?1:0, 0);
    fo::Index ix;
    ix["root"]={"root","",fo::EntryKind::Original,"",false};
    ix["folder"]={"folder","root",fo::EntryKind::Original,"",false};
    ix["orig"]={"orig","folder",fo::EntryKind::Original,"",false};
    ix["link"]={"link","root",fo::EntryKind::ItemLink,"orig",false};
    ix["flink"]={"flink","root",fo::EntryKind::FolderLink,"folder",false};
    ix["hop"]={"hop","root",fo::EntryKind::ItemLink,"link",false};
    ix["broken"]={"broken","root",fo::EntryKind::ItemLink,"gone",false};
    ix["trashorig"]={"trashorig","root",fo::EntryKind::Original,"",true};
    ix["trashlink"]={"trashlink","root",fo::EntryKind::ItemLink,"trashorig",false};
    ix["cy1"]={"cy1","root",fo::EntryKind::ItemLink,"cy2",false};
    ix["cy2"]={"cy2","root",fo::EntryKind::ItemLink,"cy1",false};
    ck("c691 elig link", fo::eligible(ix["link"])?1:0, 1);
    ck("c691 elig flink", fo::eligible(ix["flink"])?1:0, 1);
    ck("c691 elig orig", (int)fo::eligibility(ix["orig"]), (int)fo::Refusal::NotALink);
    ck("c691 elig missing", (int)fo::eligibility({"z","root",fo::EntryKind::ItemLink,"",false}), (int)fo::Refusal::MissingLinkedId);
    ck("c691 elig zero", (int)fo::eligibility({"z","root",fo::EntryKind::ItemLink,"0000-0000",false}), (int)fo::Refusal::MissingLinkedId);
    ck("c691 elig self", (int)fo::eligibility({"s","root",fo::EntryKind::FolderLink,"s",false}), (int)fo::Refusal::SelfLink);
    auto r1=fo::resolve(ix,"link");
    ck("c691 resolve ok", r1.ok?1:0, 1);
    cks("c691 resolve id", r1.originalId.c_str(), "orig");
    ck("c691 resolve hops", r1.hops, 1);
    auto r2=fo::resolve(ix,"hop");
    ck("c691 resolve chain ok", r2.ok?1:0, 1);
    ck("c691 resolve chain hops", r2.hops, 2);
    cks("c691 resolve chain id", r2.originalId.c_str(), "orig");
    auto rf=fo::resolve(ix,"flink");
    ck("c691 resolve folder ok", rf.ok?1:0, 1);
    cks("c691 resolve folder id", rf.originalId.c_str(), "folder");
    auto rb=fo::resolve(ix,"broken");
    ck("c691 broken not ok", rb.ok?1:0, 0);
    ck("c691 broken refusal", (int)rb.refusal, (int)fo::Refusal::BrokenLink);
    cks("c691 broken at", rb.brokenAtId.c_str(), "gone");
    auto rc=fo::resolve(ix,"cy1");
    ck("c691 cycle refusal", (int)rc.refusal, (int)fo::Refusal::Cycle);
    auto rt=fo::resolve(ix,"trashlink");
    ck("c691 trash refusal", (int)rt.refusal, (int)fo::Refusal::OriginalInTrash);
    cks("c691 trash id known", rt.originalId.c_str(), "trashorig");
    ck("c691 trash allowed", fo::resolve(ix,"trashlink",true).ok?1:0, 1);
    ck("c691 resolve orig refused", (int)fo::resolve(ix,"orig").refusal, (int)fo::Refusal::NotALink);
    ck("c691 resolve absent", (int)fo::resolve(ix,"nope").refusal, (int)fo::Refusal::NotPresent);
    fo::Index deep; deep["o"]={"o","",fo::EntryKind::Original,"",false};
    for(int i=0;i<20;i++){ std::string id="d"+std::to_string(i);
      std::string tgt=i==19?"o":"d"+std::to_string(i+1);
      deep[id]={id,"",fo::EntryKind::ItemLink,tgt,false}; }
    ck("c691 too deep", (int)fo::resolve(deep,"d0").refusal, (int)fo::Refusal::TooDeep);
    ck("c691 deep enough ok", fo::resolve(deep,"d10").ok?1:0, 1);
    auto anc=fo::ancestors(ix,"orig");
    ck("c691 ancestors n", (long long)anc.size(), 2);
    cks("c691 ancestors root first", anc[0].c_str(), "root");
    cks("c691 ancestors parent last", anc[1].c_str(), "folder");
    ck("c691 ancestors root none", (long long)fo::ancestors(ix,"root").size(), 0);
    ck("c691 ancestors absent none", (long long)fo::ancestors(ix,"nope").size(), 0);
    fo::Index pc; pc["a"]={"a","b",fo::EntryKind::Original,"",false};
    pc["b"]={"b","a",fo::EntryKind::Original,"",false};
    ck("c691 ancestors cycle stops", (long long)fo::ancestors(pc,"a").size(), 1);
    auto p1=fo::revealPlan(ix,"link",false);
    ck("c691 plan ok", p1.ok?1:0, 1);
    ck("c691 plan expand n", (long long)p1.expandIds.size(), 2);
    ck("c691 plan steps n", (long long)p1.steps.size(), 5);
    ck("c691 plan step expand", (int)p1.steps[0], (int)fo::Step::ExpandAncestor);
    ck("c691 plan step select", (int)p1.steps[2], (int)fo::Step::SelectOriginal);
    ck("c691 plan step scroll", (int)p1.steps[3], (int)fo::Step::ScrollIntoView);
    ck("c691 plan step focus", (int)p1.steps[4], (int)fo::Step::FocusTree);
    auto p2=fo::revealPlan(ix,"link",true);
    ck("c691 plan filter steps n", (long long)p2.steps.size(), 6);
    ck("c691 plan filter first", (int)p2.steps[0], (int)fo::Step::ClearFilter);
    auto p3=fo::revealPlan(ix,"broken",true);
    ck("c691 plan broken not ok", p3.ok?1:0, 0);
    ck("c691 plan broken steps n", (long long)p3.steps.size(), 1);
    ck("c691 plan broken report only", (int)p3.steps[0], (int)fo::Step::ReportStatus);
    ck("c691 plan broken no expand", (long long)p3.expandIds.size(), 0);
    fo::Consumer c;
    for(auto&kv:ix) c.upsert(kv.second);
    ck("c691 consumer size", (long long)c.size(), 11);
    ck("c691 consumer reveal", c.findOriginal("link",false).ok?1:0, 1);
    ck("c691 consumer broken", (int)c.findOriginal("broken",false).refusal, (int)fo::Refusal::BrokenLink);
    ck("c691 consumer revealed", c.revealed(), 1);
    ck("c691 consumer refused", c.refused(), 1);
    c.erase("link");
    ck("c691 consumer erased absent", (int)c.findOriginal("link",false).refusal, (int)fo::Refusal::NotPresent);
    cks("c691 consumer status", c.statusKey(), "shell.inventory.find_original_status");
    ck("c691 ok691", fo::findOriginalOk691()?1:0, 1);
    c.teardown();
    ck("c691 teardown size", (long long)c.size(), 0);
    ck("c691 teardown refusal", (int)c.findOriginal("hop",false).refusal, (int)fo::Refusal::TornDown);
    c.upsert(ix["link"]);
    ck("c691 teardown upsert ignored", (long long)c.size(), 0);
    auto countText691=[](const std::string& hay,const std::string& needle){
      long long cnt=0; size_t pos=0;
      while((pos=hay.find(needle,pos))!=std::string::npos){cnt++;pos+=needle.size();}
      return cnt; };
    ck("c691 cmake lists policy",countText691(slurp("CMakeLists.txt"),"FindOriginalPolicy.h"),1);
    ck("c691 stub includes policy",countText691(slurp("tools/linkpoint_base_stub.cpp"),"#include \"linkpoint_linux/FindOriginalPolicy.h\""),1);
    ck("c691 harness includes policy",countText691(slurp("tools/build_manifest_harness.cpp"),"#include \"linkpoint_linux/FindOriginalPolicy.h\""),1);
    ck("c691 doc exists",slurp("docs/C691-FIND-ORIGINAL-PARAMETERS.md").empty()?0:1,1);
    int64_t v=0;
    ck("c691 abi cycle rc",lp_c691_findoriginal_constant(1,&v),LP_OK);
    ck("c691 abi cycle",v,691);
    ck("c691 abi depth rc",lp_c691_findoriginal_constant(3,&v),LP_OK);
    ck("c691 abi depth",v,16);
    ck("c691 abi bad",lp_c691_findoriginal_constant(99,&v),LP_INVALID_ARGUMENT);
    ck("c691 abi null",lp_c691_findoriginal_constant(0,nullptr),LP_INVALID_ARGUMENT);
    const char* str=nullptr;
    ck("c691 abi string rc",lp_c691_findoriginal_string(2,&str),LP_OK);
    cks("c691 abi string val",str,"inventory_find_original_action");
    ck("c691 abi string bad",lp_c691_findoriginal_string(9,&str),LP_INVALID_ARGUMENT);
    int32_t dd=0;
    for(int k=0;k<4;k++){
      ck("c691 abi decision rc",lp_c691_findoriginal_decision(k,&dd),LP_OK);
      ck("c691 abi decision",dd,1); }
    ck("c691 abi decision bad",lp_c691_findoriginal_decision(9,&dd),LP_INVALID_ARGUMENT);
    ck("c691 abi plan all",lp_c691_findoriginal_plan(1,1,1,1,1,1,1,1,1,1,&dd),LP_OK);
    ck("c691 abi plan all val",dd,1);
    ck("c691 abi plan missing",lp_c691_findoriginal_plan(1,1,1,1,1,1,1,1,1,0,&dd),LP_OK);
    ck("c691 abi plan missing val",dd,0);
  }


  { namespace tr = linkpoint::teleportrecovery;
    ck("c692 cycle", tr::kCycle, 692);
    ck("c692 decisions", tr::kDecisions, 4);
    ck("c692 stale ms", (long long)tr::kStaleAfterMs, 120000);
    cks("c692 dock", tr::kDockObjectName, "teleport_recovery_dock");
    cks("c692 label", tr::kLabelKey, "teleport.recovery.title");
    cks("c692 status", tr::kStatusKey, "shell.teleport.recovery_status");
    cks("c692 retry shortcut", tr::kRetryShortcut, "Alt+R");
    cks("c692 home shortcut", tr::kHomeShortcut, "Alt+H");
    tr::HeldData unknown;
    ck("c692 unknown verdict", (int)tr::verdict(unknown), (int)tr::Verdict::Unknown);
    ck("c692 unknown proceeds", tr::proceeds(tr::verdict(unknown))?1:0, 1);
    ck("c692 unknown no badge", tr::badgeShown(tr::Verdict::Unknown)?1:0, 0);
    cks("c692 unknown badge text", tr::badgeText(tr::Verdict::Unknown), "UNKNOWN");
    tr::HeldData stale; stale.presenceKnown=true; stale.regionOnline=false; stale.ageMs=120001;
    ck("c692 stale unknown", (int)tr::verdict(stale), (int)tr::Verdict::Unknown);
    tr::HeldData edge=stale; edge.ageMs=120000;
    ck("c692 fresh edge offline", (int)tr::verdict(edge), (int)tr::Verdict::Offline);
    tr::HeldData neg=stale; neg.ageMs=-1;
    ck("c692 negative age unknown", (int)tr::verdict(neg), (int)tr::Verdict::Unknown);
    tr::HeldData on; on.presenceKnown=true; on.regionOnline=true; on.agentCount=3; on.capacity=40;
    ck("c692 online", (int)tr::verdict(on), (int)tr::Verdict::Online);
    ck("c692 online proceeds", tr::proceeds(tr::Verdict::Online)?1:0, 1);
    cks("c692 online badge", tr::badgeText(tr::Verdict::Online), "ONLINE");
    ck("c692 online badge shown", tr::badgeShown(tr::Verdict::Online)?1:0, 1);
    tr::HeldData full=on; full.agentCount=40;
    ck("c692 full at capacity", (int)tr::verdict(full), (int)tr::Verdict::Full);
    ck("c692 full blocked", tr::proceeds(tr::Verdict::Full)?1:0, 0);
    cks("c692 full badge", tr::badgeText(tr::Verdict::Full), "FULL");
    cks("c692 full icon", tr::badgeIcon(tr::Verdict::Full), "users");
    tr::HeldData nocap=on; nocap.agentCount=999; nocap.capacity=0;
    ck("c692 unknown capacity online", (int)tr::verdict(nocap), (int)tr::Verdict::Online);
    tr::HeldData noagent=on; noagent.agentCount=-1;
    ck("c692 unknown agents online", (int)tr::verdict(noagent), (int)tr::Verdict::Online);
    tr::HeldData coord; coord.coordinateOnly=true;
    ck("c692 coord only online", (int)tr::verdict(coord), (int)tr::Verdict::Online);
    tr::HeldData nodest; nodest.destinationSpecified=false;
    ck("c692 no dest unreachable", (int)tr::verdict(nodest), (int)tr::Verdict::Unreachable);
    tr::HeldData coff; coff.clientOnline=false; coff.coordinateOnly=true;
    ck("c692 client offline wins", (int)tr::verdict(coff), (int)tr::Verdict::ClientOffline);
    cks("c692 offline badge", tr::badgeText(tr::Verdict::Offline), "OFFLINE");
    ck("c692 code offline", (int)*tr::codeForVerdict(tr::Verdict::Offline), (int)tr::Code::RegionOffline);
    ck("c692 code full", (int)*tr::codeForVerdict(tr::Verdict::Full), (int)tr::Code::RegionFull);
    ck("c692 code unknown none", tr::codeForVerdict(tr::Verdict::Unknown).has_value()?1:0, 0);
    ck("c692 code online none", tr::codeForVerdict(tr::Verdict::Online).has_value()?1:0, 0);
    cks("c692 code name timeout", tr::codeName(tr::Code::TransferTimeout), "TRANSFER_TIMEOUT");
    cks("c692 code name client", tr::codeName(tr::Code::ClientOffline), "CLIENT_OFFLINE");
    cks("c692 title key full", tr::titleKey(tr::Code::RegionFull).c_str(), "teleport.recovery.region_full.title");
    cks("c692 reason key full", tr::reasonKey(tr::Code::RegionFull).c_str(), "teleport.recovery.region_full.reason");
    cks("c692 title key timeout", tr::titleKey(tr::Code::TransferTimeout).c_str(), "teleport.recovery.timeout.title");
    cks("c692 icon timeout", tr::iconName(tr::Code::TransferTimeout), "wifi-off");
    cks("c692 icon offline", tr::iconName(tr::Code::RegionOffline), "alert-triangle");
    cks("c692 severity full", tr::severity(tr::Code::RegionFull), "warn");
    cks("c692 severity offline", tr::severity(tr::Code::RegionOffline), "err");
    tr::Sheet sh; sh.attempt=1;
    ck("c692 attempt1 hidden", tr::showAttempt(sh)?1:0, 0);
    sh.attempt=2;
    ck("c692 attempt2 shown", tr::showAttempt(sh)?1:0, 1);
    ck("c692 coords not defaulted", sh.target.coords.has_value()?1:0, 0);
    tr::Consumer c;
    ck("c692 precheck unknown proceeds", c.preCheck(unknown,{"Nowhere",std::nullopt})?1:0, 1);
    ck("c692 inflight", c.inFlight()?1:0, 1);
    ck("c692 no sheet on proceed", c.hasSheet()?1:0, 0);
    c.genuineFailure(tr::Code::TransferTimeout,{"Nowhere",std::string("<1,2,3>")},"sim <b>verbatim</b>");
    ck("c692 genuine sheet", c.hasSheet()?1:0, 1);
    ck("c692 genuine code", (int)c.sheet()->code, (int)tr::Code::TransferTimeout);
    cks("c692 sim reason verbatim", c.sheet()->simulatorReason.c_str(), "sim <b>verbatim</b>");
    ck("c692 genuine attempt", c.sheet()->attempt, 1);
    ck("c692 focus retry direct", c.focusRetry()?1:0, 1);
    ck("c692 announced once", c.announced(), 1);
    ck("c692 failed count", c.failed(), 1);
    auto rp=c.retry(full);
    ck("c692 retry recheck blocks full", rp.ok?1:0, 0);
    ck("c692 retry attempt2 sheet", c.sheet()->attempt, 2);
    ck("c692 retry blocked count", c.blocked(), 1);
    ck("c692 retry steps recheck only", (long long)rp.steps.size(), 1);
    auto rp2=c.retry(unknown);
    ck("c692 retry unknown proceeds", rp2.ok?1:0, 1);
    ck("c692 retry attempt3", rp2.attempt, 3);
    ck("c692 retry base call", rp2.baseCall?1:0, 1);
    ck("c692 retry steps", (long long)rp2.steps.size(), 2);
    ck("c692 retry dispatch step", (int)rp2.steps[1], (int)tr::Step::DispatchTarget);
    cks("c692 retry same target", rp2.target.region.c_str(), "Nowhere");
    ck("c692 retry sheet cleared", c.hasSheet()?1:0, 0);
    ck("c692 retried count", c.retried(), 1);
    ck("c692 retry no sheet refused", (int)c.retry(unknown).refusal, (int)tr::Refusal::NoSheet);
    tr::Consumer c2;
    ck("c692 precheck full blocked", c2.preCheck(full,{"Packed",std::nullopt})?1:0, 0);
    ck("c692 blocked sheet code", (int)c2.sheet()->code, (int)tr::Code::RegionFull);
    ck("c692 home available", c2.homeAvailable("HomeRegion")?1:0, 1);
    ck("c692 home unset unavailable", c2.homeAvailable("")?1:0, 0);
    ck("c692 home unset refused", (int)c2.teleportHome("").refusal, (int)tr::Refusal::HomeUnset);
    ck("c692 home unset sheet kept", c2.hasSheet()?1:0, 1);
    c2.windowClosed();
    ck("c692 window close keeps sheet", c2.hasSheet()?1:0, 1);
    auto hp=c2.teleportHome("HomeRegion");
    ck("c692 home ok", hp.ok?1:0, 1);
    ck("c692 home steps", (long long)hp.steps.size(), 2);
    ck("c692 home clear first", (int)hp.steps[0], (int)tr::Step::ClearSheet);
    ck("c692 home dispatch second", (int)hp.steps[1], (int)tr::Step::DispatchHome);
    cks("c692 home target", hp.target.region.c_str(), "HomeRegion");
    ck("c692 home sheet cleared", c2.hasSheet()?1:0, 0);
    ck("c692 homed count", c2.homed(), 1);
    tr::Consumer c3;
    c3.genuineFailure(tr::Code::RegionOffline,{"Gone",std::nullopt},"",false);
    ck("c692 background no focus theft", c3.focusRetry()?1:0, 0);
    auto dp=c3.dismiss();
    ck("c692 dismiss ok", dp.ok?1:0, 1);
    ck("c692 dismiss no base call", dp.baseCall?1:0, 0);
    ck("c692 dismissed count", c3.dismissed(), 1);
    ck("c692 dismiss again refused", (int)c3.dismiss().refusal, (int)tr::Refusal::NoSheet);
    tr::Consumer c4;
    ck("c692 client offline blocked", c4.preCheck(coff,{"Far",std::nullopt})?1:0, 0);
    ck("c692 client offline code", (int)c4.sheet()->code, (int)tr::Code::ClientOffline);
    ck("c692 reconnect offered", c4.reconnectOffered()?1:0, 1);
    ck("c692 client offline no focus retry", c4.focusRetry()?1:0, 0);
    ck("c692 client offline home unavailable", c4.homeAvailable("HomeRegion")?1:0, 0);
    auto cr=c4.retry(unknown);
    ck("c692 client offline retry refused", (int)cr.refusal, (int)tr::Refusal::ClientOffline);
    ck("c692 client offline reconnect step", (int)cr.steps[0], (int)tr::Step::OfferReconnect);
    ck("c692 client offline home refused", (int)c4.teleportHome("HomeRegion").refusal, (int)tr::Refusal::ClientOffline);
    tr::Consumer c5;
    c5.preCheck(unknown,{"A",std::nullopt});
    c5.genuineFailure(tr::Code::RegionUnreachable,{"A",std::nullopt},"no route");
    ck("c692 supersede setup sheet", c5.hasSheet()?1:0, 1);
    ck("c692 newer attempt supersedes", c5.preCheck(unknown,{"B",std::nullopt})?1:0, 1);
    ck("c692 superseded sheet gone", c5.hasSheet()?1:0, 0);
    cks("c692 consumer status", c5.statusKey(), "shell.teleport.recovery_status");
    ck("c692 ok692", tr::teleportRecoveryOk692()?1:0, 1);
    c5.teardown();
    ck("c692 teardown precheck refused", c5.preCheck(unknown,{"B",std::nullopt})?1:0, 0);
    ck("c692 teardown retry refusal", (int)c5.retry(unknown).refusal, (int)tr::Refusal::TornDown);
    auto countText692=[](const std::string& hay,const std::string& needle){
      long long cnt=0; size_t pos=0;
      while((pos=hay.find(needle,pos))!=std::string::npos){cnt++;pos+=needle.size();}
      return cnt; };
    ck("c692 cmake lists policy",countText692(slurp("CMakeLists.txt"),"TeleportRecoveryPolicy.h"),1);
    ck("c692 stub includes policy",countText692(slurp("tools/linkpoint_base_stub.cpp"),"#include \"linkpoint_linux/TeleportRecoveryPolicy.h\""),1);
    ck("c692 harness includes policy",countText692(slurp("tools/build_manifest_harness.cpp"),"#include \"linkpoint_linux/TeleportRecoveryPolicy.h\""),1);
    ck("c692 doc exists",slurp("docs/C692-TELEPORT-RECOVERY-PARAMETERS.md").empty()?0:1,1);
    int64_t v=0;
    ck("c692 abi cycle rc",lp_c692_teleportrecovery_constant(1,&v),LP_OK);
    ck("c692 abi cycle",v,692);
    ck("c692 abi stale rc",lp_c692_teleportrecovery_constant(3,&v),LP_OK);
    ck("c692 abi stale",v,120000);
    ck("c692 abi bad",lp_c692_teleportrecovery_constant(99,&v),LP_INVALID_ARGUMENT);
    ck("c692 abi null",lp_c692_teleportrecovery_constant(0,nullptr),LP_INVALID_ARGUMENT);
    const char* str=nullptr;
    ck("c692 abi string rc",lp_c692_teleportrecovery_string(2,&str),LP_OK);
    cks("c692 abi string val",str,"teleport_recovery_dock");
    ck("c692 abi string bad",lp_c692_teleportrecovery_string(9,&str),LP_INVALID_ARGUMENT);
    int32_t dd=0;
    for(int k=0;k<4;k++){
      ck("c692 abi decision rc",lp_c692_teleportrecovery_decision(k,&dd),LP_OK);
      ck("c692 abi decision",dd,1); }
    ck("c692 abi decision bad",lp_c692_teleportrecovery_decision(9,&dd),LP_INVALID_ARGUMENT);
    ck("c692 abi plan all",lp_c692_teleportrecovery_plan(1,1,1,1,1,1,1,1,1,1,&dd),LP_OK);
    ck("c692 abi plan all val",dd,1);
    ck("c692 abi plan missing",lp_c692_teleportrecovery_plan(1,1,1,1,1,1,1,1,1,0,&dd),LP_OK);
    ck("c692 abi plan missing val",dd,0);
  }


  { namespace mv = linkpoint::mediavram;
    auto countText693 = [](const std::string& text, const char* needle) {
      int n = 0; size_t pos = 0;
      while ((pos = text.find(needle, pos)) != std::string::npos) { ++n; ++pos; }
      return n; };
    ck("c693 cycle", mv::kCycle, 693);
    ck("c693 decisions", mv::kDecisions, 4);
    ck("c693 inactive ms", (long long)mv::kMaxInactiveMs, 30000);
    cks("c693 dock", mv::kDockObjectName, "media_vram_dock");
    cks("c693 label", mv::kLabelKey, "media.vram.title");
    cks("c693 status", mv::kStatusKey, "shell.media.vram_status");
    cks("c693 shortcut", mv::kFocusShortcut, "Alt+M");
    ck("c693 dim constrained", mv::maxMediaDimension(mv::Tier::Constrained), 256);
    ck("c693 dim standard", mv::maxMediaDimension(mv::Tier::Standard), 1024);
    ck("c693 dim high", mv::maxMediaDimension(mv::Tier::HighEnd), 2048);
    ck("c693 queue constrained", (long long)mv::frameQueueMaxBytes(mv::Tier::Constrained), 4LL*1024*1024);
    ck("c693 queue standard", (long long)mv::frameQueueMaxBytes(mv::Tier::Standard), 16LL*1024*1024);
    ck("c693 queue high", (long long)mv::frameQueueMaxBytes(mv::Tier::HighEnd), 32LL*1024*1024);
    ck("c693 queue order", mv::frameQueueMaxBytes(mv::Tier::Constrained) < mv::frameQueueMaxBytes(mv::Tier::Standard) &&
       mv::frameQueueMaxBytes(mv::Tier::Standard) < mv::frameQueueMaxBytes(mv::Tier::HighEnd) ? 1 : 0, 1);
    ck("c693 cap backend over", mv::effectiveCap(mv::Tier::Standard, 4096), 1024);
    ck("c693 cap backend under", mv::effectiveCap(mv::Tier::HighEnd, 512), 512);
    ck("c693 cap backend zero", mv::effectiveCap(mv::Tier::Standard, 0), 1);
    ck("c693 cap backend neg", mv::effectiveCap(mv::Tier::Constrained, -5), 1);
    ck("c693 clamp over", mv::clampDim(2048, 256), 256);
    ck("c693 clamp under", mv::clampDim(128, 256), 128);
    ck("c693 clamp zero", mv::clampDim(0, 256), 1);
    ck("c693 clamp neg", mv::clampDim(-3, 256), 1);
    ck("c693 estimate", (long long)mv::estimateBytes(256, 256, 2), 256LL*256*4*2);
    ck("c693 estimate zero var", (long long)mv::estimateBytes(256, 256, 0), 0);
    ck("c693 estimate neg", (long long)mv::estimateBytes(-1, 256, 1), 0);
    ck("c693 subrect ok", mv::subRectFits(256,256,0,0,16,16,1024)?1:0, 1);
    ck("c693 subrect edge", mv::subRectFits(256,256,240,240,16,16,1024)?1:0, 1);
    ck("c693 subrect over x", mv::subRectFits(256,256,241,0,16,16,1024)?1:0, 0);
    ck("c693 subrect over y", mv::subRectFits(256,256,0,241,16,16,1024)?1:0, 0);
    ck("c693 subrect short payload", mv::subRectFits(256,256,0,0,16,16,1023)?1:0, 0);
    ck("c693 subrect neg origin", mv::subRectFits(256,256,-1,0,16,16,1024)?1:0, 0);
    ck("c693 subrect zero dirty", mv::subRectFits(256,256,0,0,0,16,1024)?1:0, 0);
    ck("c693 subrect zero tex", mv::subRectFits(0,256,0,0,16,16,1024)?1:0, 0);
    ck("c693 subrect clamped tex", mv::subRectFits(256,256,0,0,512,512,512LL*512*4)?1:0, 0);
    { mv::FrameQueue q(mv::Tier::Constrained, 64); q.setBudget(2148);
      ck("c693 q budget", (long long)q.budget(), 2148);
      ck("c693 q submit1", q.submit({"a",1024,1})?1:0, 1);
      ck("c693 q bytes1", (long long)q.bytesUsed(), 1024);
      ck("c693 q submit2", q.submit({"b",1024,2})?1:0, 1);
      ck("c693 q bytes2", (long long)q.bytesUsed(), 2048);
      ck("c693 q submit3 drops oldest", q.submit({"c",1024,3})?1:0, 1);
      ck("c693 q bytes3", (long long)q.bytesUsed(), 2048);
      ck("c693 q dropped", q.dropped(), 1);
      ck("c693 q oversize refused", q.submit({"x",4096,99})?1:0, 0);
      ck("c693 q oversize undisturbed", (long long)q.bytesUsed(), 2048);
      ck("c693 q refused count", q.refused(), 1);
      ck("c693 q zero refused", q.submit({"z",0,0})?1:0, 0);
      auto d = q.drain();
      ck("c693 q drain size", (long long)d.size(), 2);
      ck("c693 q drain fifo0", d[0].tag, 2);
      ck("c693 q drain fifo1", d[1].tag, 3);
      ck("c693 q drain resets", (long long)q.bytesUsed(), 0);
      ck("c693 q accepted", q.accepted(), 3); }
    { mv::FrameQueue q(mv::Tier::HighEnd, 2);
      q.submit({"a",10,1}); q.submit({"b",10,2}); q.submit({"c",10,3});
      ck("c693 q count cap", (long long)q.size(), 2);
      ck("c693 q count dropped", q.dropped(), 1);
      auto d = q.drain(); ck("c693 q count fifo", d[0].tag, 2); }
    { mv::FrameQueue q(mv::Tier::HighEnd, 64);
      q.submit({"a",3000000,1}); q.submit({"b",3000000,2});
      q.setTier(mv::Tier::Constrained);
      ck("c693 q tier shrink budget", (long long)q.budget(), 4LL*1024*1024);
      ck("c693 q tier shrink size", (long long)q.size(), 1);
      ck("c693 q tier shrink bytes", (long long)q.bytesUsed(), 3000000);
      q.clear(); ck("c693 q clear bytes", (long long)q.bytesUsed(), 0);
      ck("c693 q clear size", (long long)q.size(), 0); }
    ck("c693 delta positive", (long long)mv::replacementDelta(500, 200), 300);
    ck("c693 delta shrink floored", (long long)mv::replacementDelta(100, 200), 0);
    ck("c693 delta equal", (long long)mv::replacementDelta(200, 200), 0);
    { std::vector<mv::Entry> es = {{"old",400,100,false},{"mid",400,200,false},
                                   {"bound",400,50,true},{"self",400,10,false}};
      auto plan = mv::evictPlan(es, 1600, 0, 800, "self");
      ck("c693 evict count", (long long)plan.size(), 2);
      cks("c693 evict oldest first", plan[0].c_str(), "old");
      cks("c693 evict next", plan[1].c_str(), "mid");
      ck("c693 evict within budget", (long long)mv::evictPlan(es, 700, 0, 800, "").size(), 0);
      ck("c693 evict incoming", (long long)mv::evictPlan(es, 700, 500, 800, "self").size(), 1);
      auto all = mv::evictPlan(es, 1600, 0, 0, "self");
      ck("c693 evict protects bound+self", (long long)all.size(), 2); }
    ck("c693 trim moderate", (long long)mv::trimTarget(mv::Trim::Moderate, 1000), 750);
    ck("c693 trim normal", (long long)mv::trimTarget(mv::Trim::Normal, 1000), 500);
    ck("c693 trim aggressive", (long long)mv::trimTarget(mv::Trim::Aggressive, 1000), 0);
    ck("c693 trim zero budget", (long long)mv::trimTarget(mv::Trim::Moderate, 0), 0);
    { std::vector<mv::Entry> es = {{"bound",100,0,true},{"fresh",100,90000,false},
                                   {"stale",100,0,false},{"edge",100,70000,false}};
      auto fg = mv::prunePlan(es, mv::Trim::Aggressive, true, 100000);
      ck("c693 prune fg count", (long long)fg.size(), 3);
      ck("c693 prune fg keeps bound",
         std::find(fg.begin(), fg.end(), "bound") == fg.end() ? 1 : 0, 1);
      ck("c693 prune bg all", (long long)mv::prunePlan(es, mv::Trim::Aggressive, false, 100000).size(), 4);
      auto mod = mv::prunePlan(es, mv::Trim::Moderate, true, 100000);
      ck("c693 prune stale only", (long long)mod.size(), 1);
      cks("c693 prune stale id", mod[0].c_str(), "stale");
      ck("c693 prune edge not stale",
         std::find(mod.begin(), mod.end(), "edge") == mod.end() ? 1 : 0, 1); }
    { mv::Consumer c(mv::Tier::Standard);
      ck("c693 consumer tier budget", (long long)c.queue().budget(), 16LL*1024*1024);
      c.upsert({"bound",100,0,true}); c.upsert({"idle",100,0,false});
      ck("c693 consumer total", (long long)c.totalBytes(), 200);
      c.upsert({"idle",300,0,false});
      ck("c693 consumer upsert replaces", (long long)c.totalBytes(), 400);
      auto gone = c.trim(mv::Trim::Aggressive, true, 1000, 100000);
      ck("c693 consumer trim gone", (long long)gone.size(), 1);
      ck("c693 consumer entries left", (long long)c.entries(), 1);
      ck("c693 consumer trimmed count", c.trimmed(), 1);
      ck("c693 consumer submit", c.submit({"f",1024,7})?1:0, 1);
      c.setTier(mv::Tier::Constrained);
      ck("c693 consumer tier shrink", (long long)c.queue().budget(), 4LL*1024*1024);
      ck("c693 consumer status prefix",
         c.status().rfind("shell.media.vram_status:", 0) == 0 ? 1 : 0, 1);
      c.teardown();
      ck("c693 consumer teardown entries", (long long)c.entries(), 0);
      ck("c693 consumer teardown queue", (long long)c.queue().bytesUsed(), 0); }
    ck("c693 ok693", mv::mediaVramOk693()?1:0, 1);
    ck("c693 cmake lists policy", countText693(slurp("CMakeLists.txt"), "MediaVramPolicy.h"), 1);
    ck("c693 stub includes policy", countText693(slurp("tools/linkpoint_base_stub.cpp"),
       "#include \"linkpoint_linux/MediaVramPolicy.h\""), 1);
    ck("c693 harness includes policy", countText693(slurp("tools/build_manifest_harness.cpp"),
       "#include \"linkpoint_linux/MediaVramPolicy.h\""), 1);
    ck("c693 doc exists", slurp("docs/C693-MEDIA-VRAM-PARAMETERS.md").empty()?0:1, 1);
    int64_t v = 0;
    ck("c693 abi cycle rc", lp_c693_mediavram_constant(1, &v), LP_OK);
    ck("c693 abi cycle", v, 693);
    ck("c693 abi inactive rc", lp_c693_mediavram_constant(3, &v), LP_OK);
    ck("c693 abi inactive", v, 30000);
    ck("c693 abi bad", lp_c693_mediavram_constant(99, &v), LP_INVALID_ARGUMENT);
    ck("c693 abi null", lp_c693_mediavram_constant(0, nullptr), LP_INVALID_ARGUMENT);
    const char* str = nullptr;
    ck("c693 abi string rc", lp_c693_mediavram_string(2, &str), LP_OK);
    cks("c693 abi string val", str, "media_vram_dock");
    ck("c693 abi string bad", lp_c693_mediavram_string(9, &str), LP_INVALID_ARGUMENT);
    int32_t dd = 0;
    for (int k = 0; k < 4; k++) {
      ck("c693 abi decision rc", lp_c693_mediavram_decision(k, &dd), LP_OK);
      ck("c693 abi decision", dd, 1); }
    ck("c693 abi decision bad", lp_c693_mediavram_decision(9, &dd), LP_INVALID_ARGUMENT);
    ck("c693 abi plan all", lp_c693_mediavram_plan(1,1,1,1,1,1,1,1,1,1,&dd), LP_OK);
    ck("c693 abi plan all val", dd, 1);
    ck("c693 abi plan missing", lp_c693_mediavram_plan(1,1,1,1,1,1,1,1,1,0,&dd), LP_OK);
    ck("c693 abi plan missing val", dd, 0);
  }

  { namespace sc = linkpoint::stagedclear;
    auto countText694 = [](const std::string& text, const char* needle) {
      int n = 0; size_t pos = 0;
      while ((pos = text.find(needle, pos)) != std::string::npos) { ++n; ++pos; }
      return n; };
    ck("c694 cycle", sc::kCycle, 694);
    ck("c694 decisions", sc::kDecisions, 4);
    cks("c694 dock", sc::kDockObjectName, "staged_sound_clear_dock");
    cks("c694 label", sc::kLabelKey, "sound.staged_clear.title");
    cks("c694 status", sc::kStatusKey, "shell.sound.staged_clear_status");
    cks("c694 shortcut", sc::kFocusShortcut, "Alt+S");
    cks("c694 staged dir", sc::kStagedDirName, "sound_stage");
    cks("c694 staged suffix", sc::kStagedSuffix, ".ogg");
    ck("c694 clear await default", sc::kClearStagedAwaitDefault?1:0, 1);
    ck("c694 switch await default", sc::kGridSwitchAwaitDefault?1:0, 0);
    ck("c694 preserve in place", sc::preserveInUse(false)?1:0, 1);
    ck("c694 preserve switch", sc::preserveInUse(true)?1:0, 0);
    { auto p = sc::hostClearPlan();
      ck("c694 host stops preview", p.stopPreview?1:0, 1);
      ck("c694 host no duplicate clear", p.hostCallsClear?1:0, 0);
      ck("c694 cache layer clears", p.cacheLayerClears?1:0, 1);
      ck("c694 single clear owner", p.clearOwners(), 1); }
    ck("c694 io flag", sc::isIoThread(true,false)?1:0, 1);
    ck("c694 io last worker", sc::isIoThread(false,true)?1:0, 1);
    ck("c694 io neither", sc::isIoThread(false,false)?1:0, 0);
    ck("c694 io both", sc::isIoThread(true,true)?1:0, 1);
    ck("c694 mode inline", (int)sc::executionMode(true,true), (int)sc::Mode::Inline);
    ck("c694 mode submit await", (int)sc::executionMode(true,false), (int)sc::Mode::SubmitAwait);
    ck("c694 mode no wait", (int)sc::executionMode(false,false), (int)sc::Mode::SubmitNoWait);
    ck("c694 mode no wait on io", (int)sc::executionMode(false,true), (int)sc::Mode::SubmitNoWait);
    ck("c694 records worker", sc::recordsWorker(false)?1:0, 1);
    ck("c694 no record caller", sc::recordsWorker(true)?1:0, 0);
    ck("c694 flag restored nested", sc::flagAfterRun(true)?1:0, 1);
    ck("c694 flag cleared", sc::flagAfterRun(false)?1:0, 0);
    ck("c694 rejected cleans", sc::clearsPending(sc::Failure::Rejected,true,true,false,false)?1:0, 1);
    ck("c694 rejected started cleans", sc::clearsPending(sc::Failure::Rejected,true,true,true,false)?1:0, 1);
    ck("c694 rejected no preserve", sc::clearsPending(sc::Failure::Rejected,false,true,false,false)?1:0, 0);
    ck("c694 rejected gen mismatch", sc::clearsPending(sc::Failure::Rejected,true,false,false,false)?1:0, 0);
    ck("c694 interrupt cancelled unstarted", sc::clearsPending(sc::Failure::Interrupted,true,true,false,true)?1:0, 1);
    ck("c694 interrupt cancel failed", sc::clearsPending(sc::Failure::Interrupted,true,true,false,false)?1:0, 0);
    ck("c694 interrupt started kept", sc::clearsPending(sc::Failure::Interrupted,true,true,true,true)?1:0, 0);
    ck("c694 cancelled unstarted", sc::clearsPending(sc::Failure::Cancelled,true,true,false,false)?1:0, 1);
    ck("c694 cancelled started kept", sc::clearsPending(sc::Failure::Cancelled,true,true,true,false)?1:0, 0);
    ck("c694 execution cleans", sc::clearsPending(sc::Failure::Execution,true,true,true,false)?1:0, 1);
    ck("c694 execution no preserve", sc::clearsPending(sc::Failure::Execution,false,true,true,false)?1:0, 0);
    ck("c694 interrupt flag restored", sc::restoresInterruptFlag(sc::Failure::Interrupted)?1:0, 1);
    ck("c694 rejected no flag", sc::restoresInterruptFlag(sc::Failure::Rejected)?1:0, 0);
    ck("c694 cancel never interrupts", sc::cancelMayInterruptRunning()?1:0, 0);
    { sc::Consumer c; c.stage(256); c.stage(128);
      ck("c694 staged bytes", (long long)c.stagedBytesUsed(), 384);
      auto m = c.clearStaged(true, false, 1);
      ck("c694 awaited mode", (int)m, (int)sc::Mode::SubmitAwait);
      ck("c694 awaited bytes zero", (long long)c.stagedBytesUsed(), 0);
      ck("c694 overview zero immediate", (long long)c.overviewSoundsBytes(), 0);
      ck("c694 pending done", c.pendingGeneration()?1:0, 0);
      ck("c694 clears count", c.clears(), 1);
      c.gridSwitch();
      ck("c694 switch no orphans", (long long)c.stagedBytesUsed(), 0);
      ck("c694 switches", c.switches(), 1); }
    { sc::Consumer c; c.stage(512);
      auto m = c.clearStaged(true, true, 2);
      ck("c694 inline mode", (int)m, (int)sc::Mode::Inline);
      ck("c694 inline bytes zero", (long long)c.stagedBytesUsed(), 0); }
    { sc::Consumer c; c.stage(180);
      auto m = c.clearStaged(false, false, 3);
      ck("c694 no-wait mode", (int)m, (int)sc::Mode::SubmitNoWait);
      ck("c694 no-wait bytes remain", (long long)c.stagedBytesUsed(), 180);
      ck("c694 pending armed", c.pendingGeneration() && *c.pendingGeneration()==3 ?1:0, 1);
      ck("c694 queued runs", c.runQueuedTask()?1:0, 1);
      ck("c694 queued bytes zero", (long long)c.stagedBytesUsed(), 0);
      ck("c694 queued runs once", c.runQueuedTask()?1:0, 0); }
    { sc::Consumer c; c.stage(180); c.clearStaged(false, false, 4);
      c.onFailure(sc::Failure::Interrupted, 4, false, true);
      ck("c694 failure pending cleared", c.pendingGeneration()?1:0, 0);
      ck("c694 pending cleared count", c.pendingCleared(), 1);
      ck("c694 failures count", c.failures(), 1);
      ck("c694 failure bytes remain", (long long)c.stagedBytesUsed(), 180); }
    { sc::Consumer c; c.stage(180); c.clearStaged(false, false, 5);
      c.onFailure(sc::Failure::Interrupted, 99, false, true);
      ck("c694 newer gen not clobbered", c.pendingGeneration() && *c.pendingGeneration()==5 ?1:0, 1);
      ck("c694 mismatch no clear count", c.pendingCleared(), 0); }
    { sc::Consumer c; c.stage(64); c.clearStaged(true, false, 6);
      ck("c694 status prefix", c.status().rfind("shell.sound.staged_clear_status:", 0) == 0 ? 1 : 0, 1);
      c.stage(10); c.teardown();
      ck("c694 teardown bytes", (long long)c.stagedBytesUsed(), 0);
      ck("c694 teardown pending", c.pendingGeneration()?1:0, 0); }
    ck("c694 ok694", sc::stagedClearOk694()?1:0, 1);
    ck("c694 cmake lists policy", countText694(slurp("CMakeLists.txt"), "StagedSoundClearPolicy.h"), 1);
    ck("c694 stub includes policy", countText694(slurp("tools/linkpoint_base_stub.cpp"),
       "#include \"linkpoint_linux/StagedSoundClearPolicy.h\""), 1);
    ck("c694 harness includes policy", countText694(slurp("tools/build_manifest_harness.cpp"),
       "#include \"linkpoint_linux/StagedSoundClearPolicy.h\""), 1);
    ck("c694 doc exists", slurp("docs/C694-STAGED-SOUND-CLEAR-PARAMETERS.md").empty()?0:1, 1);
    int64_t v = 0;
    ck("c694 abi cycle rc", lp_c694_stagedclear_constant(1, &v), LP_OK);
    ck("c694 abi cycle", v, 694);
    ck("c694 abi await rc", lp_c694_stagedclear_constant(3, &v), LP_OK);
    ck("c694 abi await default", v, 1);
    ck("c694 abi bad", lp_c694_stagedclear_constant(99, &v), LP_INVALID_ARGUMENT);
    ck("c694 abi null", lp_c694_stagedclear_constant(0, nullptr), LP_INVALID_ARGUMENT);
    const char* str = nullptr;
    ck("c694 abi string rc", lp_c694_stagedclear_string(2, &str), LP_OK);
    cks("c694 abi string val", str, "staged_sound_clear_dock");
    ck("c694 abi string bad", lp_c694_stagedclear_string(9, &str), LP_INVALID_ARGUMENT);
    int32_t dd = 0;
    for (int k = 0; k < 4; k++) {
      ck("c694 abi decision rc", lp_c694_stagedclear_decision(k, &dd), LP_OK);
      ck("c694 abi decision", dd, 1); }
    ck("c694 abi decision bad", lp_c694_stagedclear_decision(9, &dd), LP_INVALID_ARGUMENT);
    ck("c694 abi plan all", lp_c694_stagedclear_plan(1,1,1,1,1,1,1,1,1,1,&dd), LP_OK);
    ck("c694 abi plan all val", dd, 1);
    ck("c694 abi plan missing", lp_c694_stagedclear_plan(1,1,1,1,1,1,1,1,1,0,&dd), LP_OK);
    ck("c694 abi plan missing val", dd, 0);
  }

  { namespace as = linkpoint::accstatus;
    auto countText695 = [](const std::string& text, const char* needle) {
      int n = 0; size_t pos = 0;
      while ((pos = text.find(needle, pos)) != std::string::npos) { ++n; ++pos; }
      return n; };
    ck("c695 cycle", as::kCycle, 695);
    ck("c695 decisions", as::kDecisions, 4);
    cks("c695 dock", as::kDockObjectName, "accessible_status_dock");
    cks("c695 label", as::kLabelKey, "a11y.status.title");
    cks("c695 status", as::kStatusKey, "shell.a11y.status_status");
    cks("c695 shortcut", as::kFocusShortcut, "Alt+A");
    cks("c695 trim", as::trim("  Connected. ").c_str(), "Connected.");
    cks("c695 trim blank", as::trim("   ").c_str(), "");
    { auto l = as::statusLabel("Initial placeholder");
      ck("c695 label kind", (int)l.kind(), (int)as::Kind::Label);
      ck("c695 label silent ctor", (long long)l.announcements().size(), 0);
      ck("c695 label nonfocusable", l.focusable()?1:0, 0);
      ck("c695 label no wrap", l.lineWrap()?1:0, 0);
      ck("c695 identical initial suppressed",
         (int)l.setText(std::string("Initial placeholder")), (int)as::Politeness::None);
      ck("c695 blank suppressed", (int)l.setText(std::string(" ")), (int)as::Politeness::None);
      ck("c695 empty suppressed", (int)l.setText(std::string("")), (int)as::Politeness::None);
      ck("c695 still silent", (long long)l.announcements().size(), 0);
      ck("c695 blank count", l.suppressedBlank(), 2);
      ck("c695 connected polite", (int)l.setText(std::string("Connected.")), (int)as::Politeness::Polite);
      ck("c695 duplicate suppressed", (int)l.setText(std::string("Connected.")), (int)as::Politeness::None);
      ck("c695 dup count", l.suppressedDuplicate(), 2);
      l.setText(std::string("   "));
      ck("c695 reannounce after blank", (int)l.setText(std::string("Connected.")), (int)as::Politeness::Polite);
      ck("c695 heard twice", (long long)l.announcements().size(), 2);
      ck("c695 polite kind", (int)l.announcements()[0].second, (int)as::Politeness::Polite);
      ck("c695 still nonfocusable", l.focusable()?1:0, 0);
      ck("c695 null text blank", (int)l.setText(std::nullopt), (int)as::Politeness::None);
      cks("c695 visible blank", l.text().c_str(), ""); }
    { auto b = as::errorBanner("", std::string("Payment error"));
      ck("c695 banner kind", (int)b.kind(), (int)as::Kind::Banner);
      ck("c695 banner preserve", b.preserveName()?1:0, 1);
      ck("c695 banner polite", (int)b.setText(std::string("Enter an amount above L$ 0.")), (int)as::Politeness::Polite);
      ck("c695 banner dup", (int)b.setText(std::string("Enter an amount above L$ 0.")), (int)as::Politeness::None);
      ck("c695 banner heard once", (long long)b.announcements().size(), 1);
      cks("c695 banner name kept", b.accessibleName().c_str(), "Payment error");
      ck("c695 banner not focusable polite", b.focusable()?1:0, 0);
      ck("c695 assertive error", (int)b.announceError("Disconnected.", true), (int)as::Politeness::Assertive);
      ck("c695 assertive focusable", b.focusable()?1:0, 1);
      ck("c695 focus requests", b.focusRequests(), 1);
      cks("c695 name kept assertive", b.accessibleName().c_str(), "Payment error");
      ck("c695 assertive reannounces identical",
         (int)b.announceError("Disconnected.", true), (int)as::Politeness::Assertive);
      ck("c695 polite dup after assertive",
         (int)b.announceError("Disconnected.", false), (int)as::Politeness::None);
      ck("c695 blank error silent", (int)b.announceError("  ", true), (int)as::Politeness::None); }
    { auto a = as::statusArea("Reading voice state");
      ck("c695 area kind", (int)a.kind(), (int)as::Kind::Area);
      ck("c695 area readonly", a.editable()?1:0, 0);
      ck("c695 area line wrap", a.lineWrap()?1:0, 1);
      ck("c695 area word wrap", a.wrapStyleWord()?1:0, 1);
      ck("c695 area silent ctor", (long long)a.announcements().size(), 0);
      ck("c695 area identical suppressed",
         (int)a.setText(std::string("Reading voice state")), (int)as::Politeness::None);
      a.setText(std::string(" "));
      ck("c695 area change polite",
         (int)a.setText(std::string("Microphone check failed.")), (int)as::Politeness::Polite);
      ck("c695 area dup suppressed",
         (int)a.setText(std::string("Microphone check failed.")), (int)as::Politeness::None);
      ck("c695 area heard once", (long long)a.announcements().size(), 1);
      ck("c695 area nonfocusable", a.focusable()?1:0, 0); }
    { as::ChatAnnouncer im("Instant message transcript", 5000);
      im.onSnapshot({{1,"Alice","Old IM",false,false}}, 1000);
      ck("c695 scrollback silent", (long long)im.heard().size(), 0);
      im.onSnapshot({{1,"Alice","Old IM",false,false},{2,"Alice","Hello!",false,false}}, 2000);
      ck("c695 live im heard", (long long)im.heard().size(), 1);
      cks("c695 im format", im.heard()[0].c_str(), "Incoming message from Alice: Hello!");
      im.onSnapshot({{2,"Alice","Hello!",false,false},{3,"Alice","Second msg",false,false}}, 2100);
      ck("c695 burst timer armed", im.hasActiveTimer()?1:0, 1);
      ck("c695 burst pending", (long long)im.pending(), 1);
      ck("c695 burst not yet heard", (long long)im.heard().size(), 1);
      cks("c695 pane name kept", im.paneName().c_str(), "Instant message transcript");
      im.stop();
      ck("c695 stop kills timer", im.hasActiveTimer()?1:0, 0);
      ck("c695 stop drops pending", (long long)im.pending(), 0);
      ck("c695 stopped flag", im.stopped()?1:0, 1);
      im.onSnapshot({{4,"Alice","After close",false,false}}, 9000);
      ck("c695 silent after stop", (long long)im.heard().size(), 1); }
    { as::ChatAnnouncer g("Group chat transcript", 5000);
      g.onSnapshot({}, 0);
      g.onSnapshot({{10,"Bob","Group hello",false,false}}, 3000);
      ck("c695 group heard", (long long)g.heard().size(), 1);
      cks("c695 group format", g.heard()[0].c_str(), "Incoming message from Bob: Group hello");
      g.onSnapshot({{11,"Bob","muted one",false,true},{12,"Me","mine",true,false}}, 3100);
      ck("c695 muted/outgoing filtered", (long long)g.heard().size(), 1);
      ck("c695 no timer filtered", g.hasActiveTimer()?1:0, 0);
      g.onSnapshot({{13,"Bob","burst",false,false}}, 3200);
      ck("c695 group timer armed", g.hasActiveTimer()?1:0, 1);
      ck("c695 flush too early", g.flushTimer(4000)?1:0, 0);
      ck("c695 flush after throttle", g.flushTimer(8100)?1:0, 1);
      ck("c695 flushed heard", (long long)g.heard().size(), 2);
      ck("c695 timer disarmed", g.hasActiveTimer()?1:0, 0);
      g.stop(); }
    { as::Consumer c;
      c.label().setText(std::string("Connected."));
      c.area().setText(std::string("Voice ready"));
      ck("c695 consumer total", c.totalAnnouncements(), 2);
      ck("c695 consumer status prefix",
         c.status().rfind("shell.a11y.status_status:", 0) == 0 ? 1 : 0, 1);
      c.teardown();
      ck("c695 teardown announcer stopped", c.announcer().stopped()?1:0, 1);
      ck("c695 teardown total", c.totalAnnouncements(), 0); }
    ck("c695 ok695", as::accessibleStatusOk695()?1:0, 1);
    ck("c695 cmake lists policy", countText695(slurp("CMakeLists.txt"), "AccessibleStatusPolicy.h"), 1);
    ck("c695 stub includes policy", countText695(slurp("tools/linkpoint_base_stub.cpp"),
       "#include \"linkpoint_linux/AccessibleStatusPolicy.h\""), 1);
    ck("c695 harness includes policy", countText695(slurp("tools/build_manifest_harness.cpp"),
       "#include \"linkpoint_linux/AccessibleStatusPolicy.h\""), 1);
    ck("c695 doc exists", slurp("docs/C695-ACCESSIBLE-STATUS-PARAMETERS.md").empty()?0:1, 1);
    int64_t v = 0;
    ck("c695 abi cycle rc", lp_c695_accstatus_constant(1, &v), LP_OK);
    ck("c695 abi cycle", v, 695);
    ck("c695 abi kinds rc", lp_c695_accstatus_constant(3, &v), LP_OK);
    ck("c695 abi kinds", v, 3);
    ck("c695 abi bad", lp_c695_accstatus_constant(99, &v), LP_INVALID_ARGUMENT);
    ck("c695 abi null", lp_c695_accstatus_constant(0, nullptr), LP_INVALID_ARGUMENT);
    const char* str = nullptr;
    ck("c695 abi string rc", lp_c695_accstatus_string(2, &str), LP_OK);
    cks("c695 abi string val", str, "accessible_status_dock");
    ck("c695 abi string bad", lp_c695_accstatus_string(9, &str), LP_INVALID_ARGUMENT);
    int32_t dd = 0;
    for (int k = 0; k < 4; k++) {
      ck("c695 abi decision rc", lp_c695_accstatus_decision(k, &dd), LP_OK);
      ck("c695 abi decision", dd, 1); }
    ck("c695 abi decision bad", lp_c695_accstatus_decision(9, &dd), LP_INVALID_ARGUMENT);
    ck("c695 abi plan all", lp_c695_accstatus_plan(1,1,1,1,1,1,1,1,1,1,&dd), LP_OK);
    ck("c695 abi plan all val", dd, 1);
    ck("c695 abi plan missing", lp_c695_accstatus_plan(1,1,1,1,1,1,1,1,1,0,&dd), LP_OK);
    ck("c695 abi plan missing val", dd, 0);
  }

  {
    namespace ws = linkpoint::wearsave;
    auto countText696 = [](const std::string& text, const char* needle) {
      int n = 0; size_t pos = 0;
      while ((pos = text.find(needle, pos)) != std::string::npos) { ++n; ++pos; }
      return n; };
    ck("c696 cycle", ws::kCycle, 696);
    ck("c696 decisions", ws::kDecisions, 4);
    cks("c696 dock", ws::kDockObjectName, "wearable_save_dock");
    cks("c696 label", ws::kLabelKey, "appearance.save.title");
    cks("c696 status", ws::kStatusKey, "shell.appearance.wearable_save_status");
    cks("c696 save shortcut", ws::kSaveShortcut, "Ctrl+S");
    cks("c696 copy shortcut", ws::kCopyShortcut, "Ctrl+Shift+S");
    ck("c696 switch idle", ws::switchEnabled(false,false)?1:0, 1);
    ck("c696 switch saving", ws::switchEnabled(true,false)?1:0, 0);
    ck("c696 switch sync", ws::switchEnabled(false,true)?1:0, 0);
    ck("c696 switch both", ws::switchEnabled(true,true)?1:0, 0);
    cks("c696 copy name draft", ws::chosenCopyName("  New Look ","Shape").c_str(), "New Look");
    cks("c696 copy name blank", ws::chosenCopyName("   ","Shape").c_str(), "Shape (Copy)");
    cks("c696 copy name empty", ws::chosenCopyName("","Skin").c_str(), "Skin (Copy)");
    cks("c696 trim", ws::trim("  a b \n").c_str(), "a b");
    { ws::Editor e;
      e.setLive(0,"item-shape","Test Shape",{1,2,3});
      ck("c696 chips idle", e.slotChipsEnabled()?1:0, 1);
      ck("c696 layers idle", e.layerChipsEnabled()?1:0, 1);
      ck("c696 select idle", e.selectSlot(4)?1:0, 1);
      ck("c696 selected", e.selectedSlot(), 4);
      ck("c696 select back", e.selectSlot(0)?1:0, 1);
      ck("c696 layer select", e.selectLayer(4,"layer-a")?1:0, 1);
      cks("c696 layer kept", e.selectedLayer(4).c_str(), "layer-a");
      cks("c696 layer absent", e.selectedLayer(9).c_str(), "");
      auto s = e.beginSaveInPlace();
      ck("c696 begin ok", s.has_value()?1:0, 1);
      ck("c696 snap slot", s->slot, 0);
      cks("c696 snap item", s->itemId.c_str(), "item-shape");
      cks("c696 snap name", s->displayName.c_str(), "Test Shape");
      ck("c696 snap params size", (long long)s->params.size(), 3);
      ck("c696 snap params val", s->params[1], 2);
      ck("c696 snap not copy", s->copy?1:0, 0);
      ck("c696 saving flag", e.saving()?1:0, 1);
      ck("c696 chips locked", e.slotChipsEnabled()?1:0, 0);
      ck("c696 layers locked", e.layerChipsEnabled()?1:0, 0);
      ck("c696 switch refused", e.selectSlot(1)?1:0, 0);
      ck("c696 selection unmoved", e.selectedSlot(), 0);
      ck("c696 layer refused", e.selectLayer(4,"layer-b")?1:0, 0);
      cks("c696 layer unmoved", e.selectedLayer(4).c_str(), "layer-a");
      ck("c696 refused counted", e.refusedSwitches(), 2);
      ck("c696 rebegin refused", e.beginSaveInPlace().has_value()?1:0, 0);
      ck("c696 copy refused pending", e.beginSaveAsCopy("X").has_value()?1:0, 0);
      ck("c696 refused begins", e.refusedBegins(), 2);
      e.mutateLiveParams({9,9,9,9});
      e.renameLive("Renamed Live");
      ck("c696 snap params independent", e.pending()->params[0], 1);
      ck("c696 snap params size kept", (long long)e.pending()->params.size(), 3);
      cks("c696 snap name independent", e.pending()->displayName.c_str(), "Test Shape");
      auto c = e.complete(true);
      ck("c696 routed", c.routed?1:0, 1);
      ck("c696 saved", c.saved?1:0, 1);
      ck("c696 completion slot", c.slot, 0);
      cks("c696 completion item", c.itemId.c_str(), "item-shape");
      ck("c696 draft marked", c.draftMarked?1:0, 1);
      ck("c696 no layer update inplace", c.layerUpdated?1:0, 0);
      cks("c696 status saved", c.status.c_str(), "Saved Test Shape");
      ck("c696 lock released", e.slotChipsEnabled()?1:0, 1);
      ck("c696 pending cleared", e.pending().has_value()?1:0, 0);
      ck("c696 saves started", e.savesStarted(), 1);
      ck("c696 completions", e.completions(), 1);
      ck("c696 draft marks", e.draftMarks(), 1);
      ck("c696 failures zero", e.failures(), 0);
      ck("c696 status prefix", e.status().rfind("shell.appearance.wearable_save_status:",0)==0?1:0, 1);
      auto c2 = e.complete(true);
      ck("c696 complete no pending", c2.routed?1:0, 0);
      ck("c696 completions kept", e.completions(), 1); }
    { ws::Editor e;
      e.setLive(4,"shirt-0","Base Tee",{5,6});
      e.selectLayer(4,"shirt-0");
      auto s = e.beginSaveAsCopy("   ");
      ck("c696 copy begin", s.has_value()?1:0, 1);
      ck("c696 copy flag", s->copy?1:0, 1);
      cks("c696 copy chosen default", s->chosenName.c_str(), "Base Tee (Copy)");
      ck("c696 copy slot", s->slot, 4);
      e.setLive(1,"item-skin","Skin",{7}); /* programmatic move past lock */
      auto c = e.complete(true,"Base Tee (Copy)","shirt-new");
      ck("c696 copy routed slot", c.slot, 4);
      cks("c696 copy routed item", c.itemId.c_str(), "shirt-0");
      cks("c696 copy new item", c.newItemId.c_str(), "shirt-new");
      ck("c696 copy layer updated", c.layerUpdated?1:0, 1);
      cks("c696 copy layer snapshot slot", e.selectedLayer(4).c_str(), "shirt-new");
      cks("c696 copy layer not live slot", e.selectedLayer(1).c_str(), "");
      cks("c696 copy status", c.status.c_str(), "Saved and wearing \"Base Tee (Copy)\"");
      ck("c696 copies started", e.copiesStarted(), 1); }
    { ws::Editor e;
      e.setLive(1,"item-skin","Skin",{3});
      auto s = e.beginSaveAsCopy("  Evening Skin ");
      cks("c696 copy chosen trimmed", s->chosenName.c_str(), "Evening Skin");
      auto c = e.complete(false,"","","Upload failed");
      ck("c696 fail routed", c.routed?1:0, 1);
      ck("c696 fail not saved", c.saved?1:0, 0);
      ck("c696 fail no draft", c.draftMarked?1:0, 0);
      ck("c696 fail no layer", c.layerUpdated?1:0, 0);
      cks("c696 fail status", c.status.c_str(), "Upload failed");
      ck("c696 fail counted", e.failures(), 1);
      ck("c696 fail lock released", e.slotChipsEnabled()?1:0, 1);
      ck("c696 fail draft marks", e.draftMarks(), 0); }
    { ws::Editor e;
      e.setLive(0,"item-shape","Shape",{1});
      e.beginSaveInPlace();
      auto c = e.complete(false);
      cks("c696 fail default status", c.status.c_str(), "Could not save wearable"); }
    { ws::Editor e;
      e.setLive(0,"item-shape","Shape",{1});
      e.setSyncActive(true);
      ck("c696 sync locks chips", e.slotChipsEnabled()?1:0, 0);
      ck("c696 sync locks layers", e.layerChipsEnabled()?1:0, 0);
      ck("c696 sync switch refused", e.selectSlot(2)?1:0, 0);
      ck("c696 sync begin refused", e.beginSaveInPlace().has_value()?1:0, 0);
      ck("c696 sync copy refused", e.beginSaveAsCopy("").has_value()?1:0, 0);
      e.setSyncActive(false);
      ck("c696 sync clear unlocks", e.slotChipsEnabled()?1:0, 1);
      ck("c696 begin after sync", e.beginSaveInPlace().has_value()?1:0, 1);
      e.teardown();
      ck("c696 teardown pending", e.pending().has_value()?1:0, 0);
      ck("c696 teardown saving", e.saving()?1:0, 0);
      ck("c696 teardown counters", e.savesStarted()+e.refusedSwitches(), 0); }
    { ws::Editor e;
      e.setLive(0,"","No Item",{1});
      ck("c696 empty item refused", e.beginSaveInPlace().has_value()?1:0, 0);
      ck("c696 empty item copy refused", e.beginSaveAsCopy("").has_value()?1:0, 0);
      ck("c696 empty refused counted", e.refusedBegins(), 2); }
    ck("c696 ok696", ws::wearableSaveOk696()?1:0, 1);
    ck("c696 cmake lists policy", countText696(slurp("CMakeLists.txt"), "WearableSaveSnapshotPolicy.h"), 1);
    ck("c696 stub includes policy", countText696(slurp("tools/linkpoint_base_stub.cpp"),
       "#include \"linkpoint_linux/WearableSaveSnapshotPolicy.h\""), 1);
    ck("c696 harness includes policy", countText696(slurp("tools/build_manifest_harness.cpp"),
       "#include \"linkpoint_linux/WearableSaveSnapshotPolicy.h\""), 1);
    ck("c696 doc exists", slurp("docs/C696-WEARABLE-SAVE-SNAPSHOT-PARAMETERS.md").empty()?0:1, 1);
    int64_t v = 0;
    ck("c696 abi cycle rc", lp_c696_wearsave_constant(1, &v), LP_OK);
    ck("c696 abi cycle", v, 696);
    ck("c696 abi decisions rc", lp_c696_wearsave_constant(2, &v), LP_OK);
    ck("c696 abi decisions", v, 4);
    ck("c696 abi bad", lp_c696_wearsave_constant(99, &v), LP_INVALID_ARGUMENT);
    ck("c696 abi null", lp_c696_wearsave_constant(0, nullptr), LP_INVALID_ARGUMENT);
    const char* str = nullptr;
    ck("c696 abi string rc", lp_c696_wearsave_string(2, &str), LP_OK);
    cks("c696 abi string val", str, "wearable_save_dock");
    ck("c696 abi string bad", lp_c696_wearsave_string(9, &str), LP_INVALID_ARGUMENT);
    int32_t dd = 0;
    for (int k = 0; k < 4; k++) {
      ck("c696 abi decision rc", lp_c696_wearsave_decision(k, &dd), LP_OK);
      ck("c696 abi decision", dd, 1); }
    ck("c696 abi decision bad", lp_c696_wearsave_decision(9, &dd), LP_INVALID_ARGUMENT);
    ck("c696 abi plan all", lp_c696_wearsave_plan(1,1,1,1,1,1,1,1,1,1,&dd), LP_OK);
    ck("c696 abi plan all val", dd, 1);
    ck("c696 abi plan missing", lp_c696_wearsave_plan(1,1,1,1,1,1,1,1,1,0,&dd), LP_OK);
    ck("c696 abi plan missing val", dd, 0);
  }


  {
    namespace pd = linkpoint::parceldraft;
    auto countText697 = [](const std::string& text, const char* needle) {
      int n = 0; size_t pos = 0;
      while ((pos = text.find(needle, pos)) != std::string::npos) { ++n; ++pos; }
      return n; };
    ck("c697 cycle", pd::kCycle, 697);
    ck("c697 decisions", pd::kDecisions, 4);
    ck("c697 fields", pd::kFieldCount, 11);
    cks("c697 dock", pd::kDockObjectName, "parcel_admin_dock");
    cks("c697 label", pd::kLabelKey, "parcel.admin.title");
    cks("c697 status key", pd::kStatusKey, "shell.parcel.draft_status");
    cks("c697 shortcut", pd::kSaveShortcut, "Ctrl+S");
    ck("c697 upd flags bit", (long long)pd::kUpdParcelFlags, 0x01);
    ck("c697 upd name bit", (long long)pd::kUpdName, 0x04);
    ck("c697 upd landing bit", (long long)pd::kUpdLandingType, 0x10000);
    cks("c697 pass hours zero", pd::formatPassHours(0).c_str(), "0");
    cks("c697 pass hours neg", pd::formatPassHours(-2).c_str(), "0");
    cks("c697 pass hours nan", pd::formatPassHours(std::nan("")).c_str(), "0");
    cks("c697 pass hours int", pd::formatPassHours(4).c_str(), "4");
    cks("c697 pass hours frac", pd::formatPassHours(1.5f).c_str(), "1.5");
    auto base697 = [] {
      pd::Parcel p; p.localId = 7; p.name = "Home";
      p.description = "desc"; p.musicUrl = "m1"; p.mediaUrl = "v1";
      p.parcelFlags = 0x10; p.landingType = 1;
      p.userLocation = {10, 20, 30}; p.userLookAt = {1, 0, 0};
      p.otherCleanTime = 60; p.passPrice = 25; p.passHours = 2;
      return p; };
    { pd::Draft d(base697());
      ck("c697 clean", d.hasDirtyFields()?1:0, 0);
      ck("c697 local id", d.localId(), 7);
      cks("c697 name init", d.name().c_str(), "Home");
      cks("c697 auto init", d.autoReturnText().c_str(), "60");
      cks("c697 price init", d.passPriceText().c_str(), "25");
      cks("c697 hours init", d.passHoursText().c_str(), "2");
      ck("c697 flags init", (long long)d.flags(), 0x10);
      ck("c697 landing init", d.landingType(), 1);
      d.withName("Mine");
      ck("c697 name dirty", d.isDirty(pd::Field::Name)?1:0, 1);
      ck("c697 desc clean", d.isDirty(pd::Field::Description)?1:0, 0);
      d.withName("Home");
      ck("c697 name reverted clean", d.hasDirtyFields()?1:0, 0);
      d.withDescription("new"); d.withMusicUrl("m2");
      d.withMediaUrl("v2"); d.withFlags(0x20);
      d.withLandingType(2);
      d.withLandingLocation({11, 20, 30});
      d.withLandingLookAt({0, 1, 0});
      d.withAutoReturnText("90"); d.withPassPriceText("30");
      d.withPassHoursText("3.5");
      ck("c697 ten dirty", (long long)d.dirtyMask(),
         (long long)((1u << 11) - 2));
      d.withFlags(0x10);
      ck("c697 flags reverted", d.isDirty(pd::Field::Flags)?1:0, 0); }
    { auto p = base697(); p.passPrice = -5;
      pd::Draft d(p);
      cks("c697 price clamped", d.passPriceText().c_str(), "0");
      d.withPassPriceText("0");
      ck("c697 price zero clean", d.hasDirtyFields()?1:0, 0); }
    { pd::Draft d(base697());
      d.withName("Mine");
      auto inc = base697(); inc.name = "Theirs";
      inc.description = "desc2"; inc.musicUrl = "m9";
      d.reconcile(inc);
      cks("c697 dirty preserved", d.name().c_str(), "Mine");
      cks("c697 clean synced desc", d.description().c_str(), "desc2");
      cks("c697 clean synced music", d.musicUrl().c_str(), "m9");
      ck("c697 conflict raised", d.serverChangedWhileDirty()?1:0, 1);
      cks("c697 baseline moved", d.baseline().name.c_str(), "Theirs");
      d.keepLocalEdits();
      ck("c697 conflict acked", d.serverChangedWhileDirty()?1:0, 0);
      cks("c697 edits kept", d.name().c_str(), "Mine");
      d.reloadServerValues();
      cks("c697 reloaded", d.name().c_str(), "Theirs");
      ck("c697 reload clean", d.hasDirtyFields()?1:0, 0); }
    { pd::Draft d(base697());
      d.withName("Same");
      auto inc = base697(); inc.name = "Same";
      d.reconcile(inc);
      ck("c697 matching server no conflict",
         d.serverChangedWhileDirty()?1:0, 0);
      ck("c697 still dirty vs new baseline",
         d.isDirty(pd::Field::Name)?1:0, 1); }
    { pd::Draft d(base697());
      auto other = base697(); other.localId = 8; other.name = "Next";
      d.reconcile(other);
      ck("c697 clean switch id", d.localId(), 8);
      cks("c697 clean switch name", d.name().c_str(), "Next"); }
    { pd::Draft d(base697());
      d.withName("Mine");
      auto other = base697(); other.localId = 8; other.name = "Next";
      d.reconcile(other);
      ck("c697 pending held", d.pendingParcelSwitch().has_value()?1:0, 1);
      ck("c697 pending id", d.pendingParcelSwitch()->localId, 8);
      ck("c697 draft kept id", d.localId(), 7);
      cks("c697 draft kept name", d.name().c_str(), "Mine");
      d.keepEditingAfterParcelSwitch();
      ck("c697 pending dismissed", d.pendingParcelSwitch().has_value()?1:0, 0);
      ck("c697 dismissed id", d.dismissedSwitchLocalId().value_or(-1), 8);
      d.reconcile(other);
      ck("c697 dismissed no re-banner",
         d.pendingParcelSwitch().has_value()?1:0, 0);
      auto third = base697(); third.localId = 9;
      d.reconcile(third);
      ck("c697 third parcel pending",
         d.pendingParcelSwitch().has_value()?1:0, 1);
      ck("c697 discard loads", d.discardAndLoadPendingParcel()?1:0, 1);
      ck("c697 loaded id", d.localId(), 9);
      ck("c697 loaded clean", d.hasDirtyFields()?1:0, 0);
      ck("c697 discard no pending", d.discardAndLoadPendingParcel()?1:0, 0); }
    { pd::Draft d(base697());
      d.withName("Mine"); d.withDescription("d2");
      d.withAutoReturnText("90");
      ck("c697 fields for name flag",
         (long long)pd::Draft::fieldsForUpdateFlags(pd::kUpdName),
         (long long)pd::fieldBit(pd::Field::Name));
      ck("c697 auto not in flags",
         (long long)(pd::Draft::fieldsForUpdateFlags(0x1ffff) &
                     pd::fieldBit(pd::Field::AutoReturn)), 0);
      d.clearDirtyForUpdateFlags(pd::kUpdName | pd::kUpdDesc);
      ck("c697 name cleared", d.isDirty(pd::Field::Name)?1:0, 0);
      ck("c697 desc cleared", d.isDirty(pd::Field::Description)?1:0, 0);
      ck("c697 auto still dirty", d.isDirty(pd::Field::AutoReturn)?1:0, 1);
      cks("c697 cleared snaps baseline", d.name().c_str(), "Home");
      d.clearDirtyForAutoReturn();
      ck("c697 auto cleared", d.hasDirtyFields()?1:0, 0);
      cks("c697 auto snapped", d.autoReturnText().c_str(), "60"); }
    { pd::Draft d(base697());
      d.withName("Mine");
      auto conf = base697(); conf.name = "Mine";
      conf.description = "confirmed desc";
      d.clearDirtyForUpdateFlags(pd::kUpdName, conf);
      cks("c697 confirmed name", d.name().c_str(), "Mine");
      cks("c697 confirmed desc synced", d.description().c_str(),
          "confirmed desc");
      ck("c697 confirmed clean", d.hasDirtyFields()?1:0, 0);
      cks("c697 confirmed baseline", d.baseline().name.c_str(), "Mine"); }
    { pd::Draft d(base697());
      d.withName("Mine");
      auto other = base697(); other.localId = 8; other.name = "Other";
      d.clearDirtyForUpdateFlags(pd::kUpdName, other);
      ck("c697 foreign confirmed ignored id", d.localId(), 7);
      cks("c697 foreign confirmed ignored name", d.name().c_str(), "Home"); }
    { auto b = pd::retryBoundsForPosition(std::nullopt);
      ck("c697 bounds fallback west", (long long)b.west, 124);
      ck("c697 bounds fallback east", (long long)b.east, 128);
      auto b2 = pd::retryBoundsForPosition(pd::Vec3{10.5f, 21.9f, 0});
      ck("c697 bounds snapped west", (long long)b2.west, 8);
      ck("c697 bounds snapped south", (long long)b2.south, 20);
      ck("c697 bounds width", (long long)(b2.east - b2.west), 4);
      auto b3 = pd::retryBoundsForPosition(pd::Vec3{300, -5, 0});
      ck("c697 bounds clamped west", (long long)b3.west, 252);
      ck("c697 bounds clamped south", (long long)b3.south, 0);
      auto b4 = pd::retryBoundsForPosition(
          pd::Vec3{std::nan(""), 10, 0});
      ck("c697 bounds nan fallback", (long long)b4.west, 124); }
    { pd::Consumer c;
      ck("c697 consumer empty", c.draft() == nullptr ? 1 : 0, 1);
      c.feed(base697());
      ck("c697 consumer fed", c.draft() != nullptr ? 1 : 0, 1);
      c.draft()->withName("Mine");
      auto inc = base697(); inc.name = "Theirs";
      c.feed(inc);
      ck("c697 consumer reconciles", c.reconciles(), 1);
      ck("c697 consumer conflicts", c.conflicts(), 1);
      auto other = base697(); other.localId = 8;
      c.feed(other);
      ck("c697 consumer pending", c.pendingSwitches(), 1);
      ck("c697 consumer status dirty",
         c.status().find("dirty") != std::string::npos ? 1 : 0, 1);
      c.teardown();
      ck("c697 teardown draft", c.draft() == nullptr ? 1 : 0, 1);
      ck("c697 teardown counters", c.reconciles() + c.conflicts(), 0); }
    { pd::Consumer c;
      c.feed(base697());
      auto other = base697(); other.localId = 8;
      c.feed(other);
      ck("c697 consumer clean switch", c.cleanSwitches(), 1); }
    ck("c697 ok697", pd::parcelDraftOk697()?1:0, 1);
    ck("c697 cmake lists policy", countText697(slurp("CMakeLists.txt"), "ParcelEditDraftPolicy.h"), 1);
    ck("c697 stub includes policy", countText697(slurp("tools/linkpoint_base_stub.cpp"),
       "#include \"linkpoint_linux/ParcelEditDraftPolicy.h\""), 1);
    ck("c697 harness includes policy", countText697(slurp("tools/build_manifest_harness.cpp"),
       "#include \"linkpoint_linux/ParcelEditDraftPolicy.h\""), 1);
    ck("c697 doc exists", slurp("docs/C697-PARCEL-EDIT-DRAFT-PARAMETERS.md").empty()?0:1, 1);
    int64_t v = 0;
    ck("c697 abi cycle rc", lp_c697_parceldraft_constant(1, &v), LP_OK);
    ck("c697 abi cycle", v, 697);
    ck("c697 abi fields rc", lp_c697_parceldraft_constant(3, &v), LP_OK);
    ck("c697 abi fields", v, 11);
    ck("c697 abi bad", lp_c697_parceldraft_constant(99, &v), LP_INVALID_ARGUMENT);
    ck("c697 abi null", lp_c697_parceldraft_constant(0, nullptr), LP_INVALID_ARGUMENT);
    const char* str = nullptr;
    ck("c697 abi string rc", lp_c697_parceldraft_string(2, &str), LP_OK);
    cks("c697 abi string val", str, "parcel_admin_dock");
    ck("c697 abi string bad", lp_c697_parceldraft_string(9, &str), LP_INVALID_ARGUMENT);
    int32_t dd = 0;
    for (int k = 0; k < 4; k++) {
      ck("c697 abi decision rc", lp_c697_parceldraft_decision(k, &dd), LP_OK);
      ck("c697 abi decision", dd, 1); }
    ck("c697 abi decision bad", lp_c697_parceldraft_decision(9, &dd), LP_INVALID_ARGUMENT);
    ck("c697 abi plan all", lp_c697_parceldraft_plan(1,1,1,1,1,1,1,1,1,1,&dd), LP_OK);
    ck("c697 abi plan all val", dd, 1);
    ck("c697 abi plan missing", lp_c697_parceldraft_plan(1,1,1,1,1,1,1,1,1,0,&dd), LP_OK);
    ck("c697 abi plan missing val", dd, 0);
  }


  {
    namespace bs = linkpoint::boundedswitcher;
    auto countText698 = [](const std::string& text, const char* needle) {
      int n = 0; size_t pos = 0;
      while ((pos = text.find(needle, pos)) != std::string::npos) { ++n; ++pos; }
      return n; };
    auto eq698 = [](const std::vector<int>& a, std::vector<int> b) {
      return a == b ? 1 : 0; };
    ck("c698 cycle", bs::kCycle, 698);
    ck("c698 decisions", bs::kDecisions, 4);
    ck("c698 max inline", bs::kMaxInline, 6);
    ck("c698 log max inline", bs::kChatLogMaxInline, 6);
    ck("c698 surfaces", bs::kSurfaceCount, 5);
    cks("c698 dock", bs::kDockObjectName, "chat_switcher_dock");
    cks("c698 status key", bs::kStatusKey,
        "shell.chat.switcher_overflow_status");
    cks("c698 blank fallback", bs::displayLabel("").c_str(), "\xE2\x80\x94");
    cks("c698 blank spaces", bs::displayLabel("  ").c_str(), "\xE2\x80\x94");
    cks("c698 label kept", bs::displayLabel("Guild 1").c_str(), "Guild 1");
    { auto p = bs::partitionSwitcher(0, std::nullopt);
      ck("c698 empty inline", (long long)p.inlineIdx.size(), 0);
      ck("c698 empty overflow", (long long)p.overflowIdx.size(), 0); }
    { auto p = bs::partitionSwitcher(-3, 1);
      ck("c698 negative empty", (long long)p.inlineIdx.size(), 0); }
    { auto p = bs::partitionSwitcher(4, 2);
      ck("c698 small inline", eq698(p.inlineIdx, {0,1,2,3}), 1);
      ck("c698 small no overflow", (long long)p.overflowIdx.size(), 0); }
    { auto p = bs::partitionSwitcher(6, 5);
      ck("c698 at cap inline", (long long)p.inlineIdx.size(), 6);
      ck("c698 at cap no overflow", (long long)p.overflowIdx.size(), 0); }
    { auto p = bs::partitionSwitcher(8, std::nullopt);
      ck("c698 eight inline", eq698(p.inlineIdx, {0,1,2,3,4,5}), 1);
      ck("c698 eight overflow", eq698(p.overflowIdx, {6,7}), 1); }
    { auto p = bs::partitionSwitcher(9, 7);
      ck("c698 active pinned", eq698(p.inlineIdx, {0,1,2,3,4,7}), 1);
      ck("c698 active overflow", eq698(p.overflowIdx, {5,6,8}), 1); }
    { auto p = bs::partitionSwitcher(9, 2);
      ck("c698 active inside", eq698(p.inlineIdx, {0,1,2,3,4,5}), 1);
      ck("c698 active inside overflow", eq698(p.overflowIdx, {6,7,8}), 1); }
    { auto p = bs::partitionSwitcher(9, 99);
      ck("c698 active oob ignored", eq698(p.inlineIdx, {0,1,2,3,4,5}), 1); }
    { auto p = bs::partitionSwitcher(9, -1);
      ck("c698 active neg ignored", eq698(p.overflowIdx, {6,7,8}), 1); }
    { auto p = bs::partitionSwitcher(9, 8, 0);
      ck("c698 cap zero all inline", (long long)p.inlineIdx.size(), 9);
      ck("c698 cap zero no overflow", (long long)p.overflowIdx.size(), 0); }
    { auto p = bs::partitionSwitcher(5, 4, 3);
      ck("c698 custom cap", eq698(p.inlineIdx, {0,1,4}), 1);
      ck("c698 custom cap overflow", eq698(p.overflowIdx, {2,3}), 1); }
    { std::vector<std::pair<std::string,std::string>> ch = {
        {"all","All"},{"local","Local"},{"im:1","Alice"},{"im:2","Bob"},
        {"im:3","Carol"},{"im:4","Dave"},{"im:5","Eve"},{"im:6","Frank"},
        {"im:7","Grace"}};
      auto p = bs::partitionChannels(ch, "all", "im:6");
      ck("c698 log inline", eq698(p.inlineIdx, {0,1,2,3,4,7}), 1);
      ck("c698 log overflow", eq698(p.overflowIdx, {5,6,8}), 1); }
    { std::vector<std::pair<std::string,std::string>> ch = {
        {"local","Local"},{"im:1","Alice"},{"im:2","Bob"},{"im:3","Carol"},
        {"im:4","Dave"},{"im:5","Eve"},{"im:6","Frank"},{"im:7","Grace"},
        {"all","All"}};
      auto p = bs::partitionChannels(ch, "all", "im:7");
      ck("c698 log both pinned size", (long long)p.inlineIdx.size(), 6);
      ck("c698 log all pinned",
         std::find(p.inlineIdx.begin(), p.inlineIdx.end(), 8) !=
             p.inlineIdx.end() ? 1 : 0, 1);
      ck("c698 log selected pinned",
         std::find(p.inlineIdx.begin(), p.inlineIdx.end(), 7) !=
             p.inlineIdx.end() ? 1 : 0, 1);
      ck("c698 log both overflow", eq698(p.overflowIdx, {4,5,6}), 1); }
    { std::vector<std::pair<std::string,std::string>> ch = {
        {"all","All"},{"local","Local"}};
      auto p = bs::partitionChannels(ch, "all", "local");
      ck("c698 log small", eq698(p.inlineIdx, {0,1}), 1);
      ck("c698 log small overflow", (long long)p.overflowIdx.size(), 0); }
    { auto p = bs::partitionChannels({}, "all", "all");
      ck("c698 log empty", (long long)p.inlineIdx.size(), 0); }
    { std::vector<std::pair<std::string,std::string>> ch = {
        {"a","A"},{"b","B"},{"c","C"},{"d","D"},{"e","E"},{"f","F"},
        {"g","G"}};
      auto p = bs::partitionChannels(ch, "all", "zzz");
      ck("c698 log no pins", eq698(p.inlineIdx, {0,1,2,3,4,5}), 1);
      ck("c698 log no pins overflow", eq698(p.overflowIdx, {6}), 1); }
    cks("c698 group strip",
        bs::surfaceInfo(bs::Surface::GroupSwitcher).stripObjectName,
        "group_thread_switcher_strip");
    cks("c698 group trigger",
        bs::surfaceInfo(bs::Surface::GroupSwitcher).triggerObjectName,
        "group_thread_switcher_overflow_button");
    cks("c698 group more key",
        bs::surfaceInfo(bs::Surface::GroupSwitcher).moreKey,
        "chat_group_switcher_more_cd");
    cks("c698 im more key",
        bs::surfaceInfo(bs::Surface::ImSwitcher).moreKey,
        "chat_im_switcher_more_cd");
    cks("c698 pd im more key",
        bs::surfaceInfo(bs::Surface::PostDisconnectIm).moreKey,
        "login_disconnect_chat_im_threads_more_cd");
    cks("c698 pd group more key",
        bs::surfaceInfo(bs::Surface::PostDisconnectGroup).moreKey,
        "login_disconnect_chat_group_threads_more_cd");
    cks("c698 log more key",
        bs::surfaceInfo(bs::Surface::ChatLogChannels).moreKey,
        "chat_logs_channels_more_cd");
    cks("c698 log trigger",
        bs::surfaceInfo(bs::Surface::ChatLogChannels).triggerObjectName,
        "chat_logs_channels_overflow_button");
    { std::vector<bs::Entry> e;
      for (int i = 1; i <= 8; i++)
        e.push_back({"g" + std::to_string(i),
                     "Guild " + std::to_string(i), i == 7});
      auto plan = bs::planEntries(e, std::nullopt, "More groups");
      ck("c698 entries inline", (long long)plan.inlineIdx.size(), 6);
      ck("c698 entries overflow", eq698(plan.overflowIdx, {6,7}), 1);
      cks("c698 entries first label", plan.inlineLabels[0].c_str(),
          "Guild 1");
      cks("c698 entries overflow label", plan.overflowLabels[1].c_str(),
          "Guild 8");
      ck("c698 overflow session kept",
         plan.overflowActiveSession[0] ? 1 : 0, 1);
      ck("c698 trigger shown", plan.trigger.showTrigger ? 1 : 0, 1);
      ck("c698 trigger count", plan.trigger.overflowCount, 2);
      cks("c698 trigger label", plan.trigger.accessibleLabel.c_str(),
          "More groups (2)");
      ck("c698 none selected",
         std::find(plan.inlineSelected.begin(),
                   plan.inlineSelected.end(), true) ==
             plan.inlineSelected.end() ? 1 : 0, 1);
      auto sel = bs::planEntries(e, 6, "More groups");
      ck("c698 overflow pick inline",
         std::find(sel.inlineIdx.begin(), sel.inlineIdx.end(), 6) !=
             sel.inlineIdx.end() ? 1 : 0, 1);
      ck("c698 overflow pick selected",
         sel.inlineSelected[5] ? 1 : 0, 1); }
    { std::vector<bs::Entry> e = {{"a",""},{"b","Bee"}};
      auto plan = bs::planEntries(e, 1, "More");
      cks("c698 blank entry label", plan.inlineLabels[0].c_str(),
          "\xE2\x80\x94");
      ck("c698 small no trigger", plan.trigger.showTrigger ? 1 : 0, 0);
      ck("c698 small trigger count", plan.trigger.overflowCount, 0); }
    ck("c698 chip wraps", (long long)bs::classifyStrip(
        bs::StripKind::ChipStrip), (long long)bs::StripMode::WrapFlow);
    ck("c698 button wraps", (long long)bs::classifyStrip(
        bs::StripKind::ButtonStrip), (long long)bs::StripMode::WrapFlow);
    ck("c698 switcher bounded", (long long)bs::classifyStrip(
        bs::StripKind::SwitcherStrip),
        (long long)bs::StripMode::BoundedOverflow);
    ck("c698 carousel allowlisted", (long long)bs::classifyStrip(
        bs::StripKind::NonChipCarousel),
        (long long)bs::StripMode::AllowlistedHScroll);
    ck("c698 allowlist sites", bs::kAllowlistedHScrollSites, 11);
    ck("c698 migrated strips", (long long)bs::migratedStrips().size(), 3);
    cks("c698 migrated estate", bs::migratedStrips()[0].name,
        "estate_access_list_kinds");
    ck("c698 estate spacing", bs::migratedStrips()[0].hSpacing, 8);
    ck("c698 cockpit spacing", bs::migratedStrips()[1].hSpacing, 6);
    ck("c698 cockpit pad", bs::migratedStrips()[1].padH, 8);
    { auto s = bs::areaSearchScrollPlan();
      ck("c698 area one scroll", s.oneVerticalScroll ? 1 : 0, 1);
      ck("c698 area no hscroll", s.horizontalScroll ? 1 : 0, 0);
      ck("c698 area no nested", s.nestedScroll ? 1 : 0, 0);
      ck("c698 area filters together",
         s.filtersScrollWithResults ? 1 : 0, 1);
      ck("c698 area ensure visible", s.ensureVisibleTarget ? 1 : 0, 1); }
    { auto e = bs::planElide("A very long group name", 200, 120);
      ck("c698 elide over bound", e.elide ? 1 : 0, 1);
      cks("c698 elide keeps name", e.accessibleName.c_str(),
          "A very long group name");
      cks("c698 elide tooltip", e.toolTip.c_str(),
          "A very long group name");
      auto f = bs::planElide("Short", 40, 120);
      ck("c698 no elide fits", f.elide ? 1 : 0, 0);
      ck("c698 no elide tooltip", f.toolTip.empty() ? 1 : 0, 1); }
    { bs::Consumer c;
      std::vector<bs::Entry> e;
      for (int i = 0; i < 8; i++) e.push_back({"x", "N", false});
      c.feed(bs::Surface::GroupSwitcher, e, 7, "More groups");
      c.feed(bs::Surface::ImSwitcher, e, std::nullopt, "More");
      ck("c698 consumer feeds", c.feeds(), 2);
      ck("c698 consumer overflow", c.overflowShown(), 2);
      ck("c698 consumer active inline", c.activeInline(), 1);
      ck("c698 consumer status",
         c.status().find("feeds=2") != std::string::npos ? 1 : 0, 1);
      c.teardown();
      ck("c698 consumer teardown", c.feeds() + c.overflowShown(), 0); }
    ck("c698 ok698", bs::boundedSwitcherOk698() ? 1 : 0, 1);
    ck("c698 cmake lists policy", countText698(slurp("CMakeLists.txt"),
        "BoundedSwitcherOverflowPolicy.h"), 1);
    ck("c698 stub includes policy",
       countText698(slurp("tools/linkpoint_base_stub.cpp"),
        "#include \"linkpoint_linux/BoundedSwitcherOverflowPolicy.h\""), 1);
    ck("c698 harness includes policy",
       countText698(slurp("tools/build_manifest_harness.cpp"),
        "#include \"linkpoint_linux/BoundedSwitcherOverflowPolicy.h\""), 1);
    ck("c698 doc exists",
       slurp("docs/C698-BOUNDED-SWITCHER-OVERFLOW-PARAMETERS.md")
           .empty() ? 0 : 1, 1);
    int64_t v = 0;
    ck("c698 abi cycle rc", lp_c698_switcher_constant(1, &v), LP_OK);
    ck("c698 abi cycle", v, 698);
    ck("c698 abi cap rc", lp_c698_switcher_constant(3, &v), LP_OK);
    ck("c698 abi cap", v, 6);
    ck("c698 abi bad", lp_c698_switcher_constant(99, &v),
       LP_INVALID_ARGUMENT);
    ck("c698 abi null", lp_c698_switcher_constant(0, nullptr),
       LP_INVALID_ARGUMENT);
    const char* str = nullptr;
    ck("c698 abi string rc", lp_c698_switcher_string(2, &str), LP_OK);
    cks("c698 abi string val", str, "chat_switcher_dock");
    ck("c698 abi string bad", lp_c698_switcher_string(9, &str),
       LP_INVALID_ARGUMENT);
    int32_t dd = 0;
    for (int k = 0; k < 4; k++) {
      ck("c698 abi decision rc", lp_c698_switcher_decision(k, &dd), LP_OK);
      ck("c698 abi decision", dd, 1); }
    ck("c698 abi decision bad", lp_c698_switcher_decision(9, &dd),
       LP_INVALID_ARGUMENT);
    ck("c698 abi plan all",
       lp_c698_switcher_plan(1,1,1,1,1,1,1,1,1,1,&dd), LP_OK);
    ck("c698 abi plan all val", dd, 1);
    ck("c698 abi plan missing",
       lp_c698_switcher_plan(1,1,1,1,1,1,1,1,1,0,&dd), LP_OK);
    ck("c698 abi plan missing val", dd, 0);
  }


  {
    namespace ol = linkpoint::outfitlookbook;
    auto countText699 = [](const std::string& text, const char* needle) {
      int n = 0; size_t pos = 0;
      while ((pos = text.find(needle, pos)) != std::string::npos) { ++n; ++pos; }
      return n; };
    const std::string A = "11111111-1111-4111-8111-111111111111";
    const std::string B = "22222222-2222-4222-8222-222222222222";
    const std::string C = "33333333-3333-4333-8333-333333333333";
    const std::string D = "44444444-4444-4444-8444-444444444444";
    ck("c699 cycle", ol::kCycle, 699);
    ck("c699 decisions", ol::kDecisions, 4);
    ck("c699 max cached", ol::kMaxCachedOutfits, 128);
    ck("c699 thumb w", ol::kMaxThumbWidth, 256);
    ck("c699 thumb h", ol::kMaxThumbHeight, 320);
    ck("c699 thumb quality", ol::kThumbQuality, 80);
    cks("c699 dock", ol::kDockObjectName, "outfit_lookbook_dock");
    cks("c699 status key", ol::kStatusKey, "shell.outfit.lookbook_status");
    cks("c699 pinned prefix", ol::kPinnedKeyPrefix, "outfit_pinned_v1_");
    cks("c699 metadata prefix", ol::kMetadataKeyPrefix, "outfit_metadata_v1_");
    ck("c699 uuid ok", ol::normalizeUuid(A).has_value() ? 1 : 0, 1);
    cks("c699 uuid lower", ol::normalizeUuid(
        "AAAAAAAA-AAAA-4AAA-8AAA-AAAAAAAAAAAA").value_or("").c_str(),
        "aaaaaaaa-aaaa-4aaa-8aaa-aaaaaaaaaaaa");
    ck("c699 uuid zero refused", ol::normalizeUuid(
        "00000000-0000-0000-0000-000000000000").has_value() ? 1 : 0, 0);
    ck("c699 uuid junk refused", ol::normalizeUuid("nope").has_value() ? 1 : 0, 0);
    ck("c699 uuid bad dash", ol::normalizeUuid(
        "111111111111-4111-8111-111111111111").has_value() ? 1 : 0, 0);
    { std::string wire = ol::encodeMetadata({{A, " Gala | Night \\ ", 12}});
      cks("c699 encode escapes", wire.c_str(),
          "11111111-1111-4111-8111-111111111111|Gala \\p Night \\\\|12");
      auto back = ol::decodeMetadata(wire);
      ck("c699 decode count", (long long)back.entries.size(), 1);
      cks("c699 decode name", back.entries[0].name.c_str(), "Gala | Night \\");
      ck("c699 decode items", back.entries[0].itemCount.value_or(-1), 12);
      ck("c699 decode clean", back.malformed, 0); }
    { std::string wire = ol::encodeMetadata(
          {{A, "First", 1}, {A, "Dupe", 2}, {B, "  ", 3}, {C, "NoCount", std::nullopt}});
      auto back = ol::decodeMetadata(wire);
      ck("c699 dedupe+blank drop", (long long)back.entries.size(), 2);
      cks("c699 first wins", back.entries[0].name.c_str(), "First");
      ck("c699 no count empty", back.entries[1].itemCount.has_value() ? 1 : 0, 0); }
    { auto back = ol::decodeMetadata("");
      ck("c699 decode empty", (long long)back.entries.size(), 0);
      ck("c699 decode empty malformed", back.malformed, 0); }
    { auto back = ol::decodeMetadata("   \n\n");
      ck("c699 decode blank", (long long)back.entries.size(), 0); }
    { auto back = ol::decodeMetadata(
          "junk\n" + A + "|Alpha|5\n" + B + "\n" + C + "|Gamma|zz\n" +
          D + "|Delta|1|extra\n00000000-0000-0000-0000-000000000000|Zero|1");
      ck("c699 tolerant kept", (long long)back.entries.size(), 1);
      ck("c699 tolerant malformed", back.malformed, 5);
      cks("c699 tolerant name", back.entries[0].name.c_str(), "Alpha"); }
    { auto back = ol::decodeMetadata(A + "|Neg|-4");
      ck("c699 negative count clamps", back.entries[0].itemCount.value_or(-9), 0); }
    { std::vector<ol::CachedOutfit> many;
      for (int i = 0; i < 140; i++) {
        char buf[64];
        std::snprintf(buf, sizeof buf, "%08x-1111-4111-8111-%012x", i + 1, i + 1);
        many.push_back({buf, "Outfit", 1});
      }
      auto back = ol::decodeMetadata(ol::encodeMetadata(many));
      ck("c699 cap 128", (long long)back.entries.size(), 128); }
    { auto p = ol::togglePinned({}, A);
      ck("c699 toggle on", (long long)p.size(), 1);
      ck("c699 toggle off", (long long)ol::togglePinned(p, A).size(), 0);
      ck("c699 toggle junk noop", (long long)ol::togglePinned(p, "junk").size(), 1); }
    { auto p = ol::setPinned({}, A, true);
      ck("c699 set pinned", (long long)p.size(), 1);
      ck("c699 set pinned idempotent", (long long)ol::setPinned(p, A, true).size(), 1);
      ck("c699 set unpinned", (long long)ol::setPinned(p, A, false).size(), 0);
      ck("c699 remove unpinned noop", (long long)ol::removePinned(p, B).size(), 1);
      ck("c699 remove pinned", (long long)ol::removePinned(p, A).size(), 0); }
    { auto s = ol::sortPinnedFirst({A, B, C, D}, {C, D});
      ck("c699 pinned first order", s == std::vector<std::string>({C, D, A, B}) ? 1 : 0, 1);
      auto t = ol::sortPinnedFirst({A, B, C}, {});
      ck("c699 no pins unchanged", t == std::vector<std::string>({A, B, C}) ? 1 : 0, 1);
      auto u = ol::sortPinnedFirst({A}, {A});
      ck("c699 single unchanged", (long long)u.size(), 1); }
    { std::vector<ol::OfflineEntry> e = {
          {A, "beta", 1, false, false}, {B, "Alpha", 2, false, true},
          {C, std::nullopt, std::nullopt, false, false},
          {D, "zulu", 3, true, false}};
      auto s = ol::sortOffline(e);
      cks("c699 offline pinned first", s[0].folderId.c_str(), D.c_str());
      cks("c699 offline thumb second", s[1].folderId.c_str(), B.c_str());
      cks("c699 offline named third", s[2].folderId.c_str(), A.c_str());
      cks("c699 offline unnamed last", s[3].folderId.c_str(), C.c_str()); }
    cks("c699 scope kept", ol::sanitizeScope("agni_alice-1").value_or("").c_str(),
        "agni_alice-1");
    cks("c699 scope sanitized", ol::sanitizeScope("agni/Alice Resident").value_or("").c_str(),
        "agni_Alice_Resident");
    ck("c699 scope empty refused", ol::sanitizeScope("  ").has_value() ? 1 : 0, 0);
    ck("c699 scope dot refused", ol::sanitizeScope(".").has_value() ? 1 : 0, 0);
    ck("c699 scope dotdot refused", ol::sanitizeScope("..").has_value() ? 1 : 0, 0);
    cks("c699 thumb filename", ol::thumbnailFileName(A).value_or("").c_str(),
        "11111111-1111-4111-8111-111111111111.webp");
    ck("c699 thumb filename junk", ol::thumbnailFileName("junk").has_value() ? 1 : 0, 0);
    { auto ids = ol::thumbnailIdsFromListing(
          {A + ".webp", B + ".WEBP", C + ".png", "junk.webp",
           "00000000-0000-0000-0000-000000000000.webp", ".webp"});
      ck("c699 listing ids", (long long)ids.size(), 2);
      ck("c699 listing has A", ids.count(A) ? 1 : 0, 1);
      ck("c699 listing has B", ids.count(B) ? 1 : 0, 1); }
    { auto p = ol::planThumbnail(1920, 1080);
      ck("c699 landscape accept", p.accept ? 1 : 0, 1);
      ck("c699 landscape w", p.dstWidth, 256);
      ck("c699 landscape h", p.dstHeight, 144);
      ck("c699 landscape scaled", p.scaled ? 1 : 0, 1); }
    { auto p = ol::planThumbnail(1080, 1920);
      ck("c699 portrait w", p.dstWidth, 180);
      ck("c699 portrait h", p.dstHeight, 320); }
    { auto p = ol::planThumbnail(120, 90);
      ck("c699 fits unscaled", p.scaled ? 1 : 0, 0);
      ck("c699 fits w", p.dstWidth, 120);
      ck("c699 fits h", p.dstHeight, 90); }
    ck("c699 thumb zero refused", ol::planThumbnail(0, 90).accept ? 1 : 0, 0);
    ck("c699 thumb neg refused", ol::planThumbnail(120, -1).accept ? 1 : 0, 0);
    ck("c699 thumb empty encoded refused",
       ol::planThumbnail(120, 90, 80, true).accept ? 1 : 0, 0);
    ck("c699 quality clamp hi", ol::planThumbnail(120, 90, 500).quality, 100);
    ck("c699 quality clamp lo", ol::planThumbnail(120, 90, 0).quality, 1);
    ck("c699 atomic unique temp", ol::planThumbnail(120, 90).atomicUniqueTemp ? 1 : 0, 1);
    { auto m = ol::mergeOffline({{A, "Alpha", 2}}, {B}, {C});
      ck("c699 merge union", (long long)m.size(), 3);
      cks("c699 merge pinned first", m[0].folderId.c_str(), C.c_str());
      ck("c699 merge pinned flag", m[0].isPinned ? 1 : 0, 1);
      ck("c699 merge pinned unnamed", m[0].name.has_value() ? 1 : 0, 0);
      cks("c699 merge thumb second", m[1].folderId.c_str(), B.c_str());
      ck("c699 merge thumb flag", m[1].hasThumbnail ? 1 : 0, 1);
      cks("c699 merge named third", m[2].name.value_or("").c_str(), "Alpha");
      ck("c699 merge count kept", m[2].itemCount.value_or(-1), 2); }
    ck("c699 merge empty", (long long)ol::mergeOffline({}, {}, {}).size(), 0);
    ck("c699 has any none", ol::hasAnyOffline({}, {}, {}) ? 1 : 0, 0);
    ck("c699 has any pin", ol::hasAnyOffline({}, {}, {A}) ? 1 : 0, 1);
    ck("c699 has any thumb", ol::hasAnyOffline({}, {A}, {}) ? 1 : 0, 1);
    ck("c699 has any meta", ol::hasAnyOffline({{A, "X", 1}}, {}, {}) ? 1 : 0, 1);
    { auto p = ol::planDeleteOutfit({{A, "Alpha", 2}}, A);
      ck("c699 delete thumb", p.deleteThumbnail ? 1 : 0, 1);
      ck("c699 delete metadata present", p.dropMetadata ? 1 : 0, 1);
      ck("c699 delete pin", p.removePin ? 1 : 0, 1);
      auto q = ol::planDeleteOutfit({{A, "Alpha", 2}}, B);
      ck("c699 delete metadata absent", q.dropMetadata ? 1 : 0, 0); }
    ck("c699 grid exact dir", ol::dirBelongsToGrid("agni", "agni") ? 1 : 0, 1);
    ck("c699 grid account dir", ol::dirBelongsToGrid("agni_abc123", "agni") ? 1 : 0, 1);
    ck("c699 grid other refused", ol::dirBelongsToGrid("beta_abc123", "agni") ? 1 : 0, 0);
    ck("c699 grid prefix no underscore", ol::dirBelongsToGrid("agni2", "agni") ? 1 : 0, 0);
    ck("c699 grid empty scope", ol::dirBelongsToGrid("agni", "") ? 1 : 0, 0);
    { ol::Consumer c;
      auto e = c.feed({{A, "Alpha", 2}}, {B}, {C});
      ck("c699 consumer entries", (long long)e.size(), 3);
      ck("c699 consumer feeds", c.feeds(), 1);
      ck("c699 consumer count", c.lastCount(), 3);
      ck("c699 consumer pinned", c.lastPinned(), 1);
      ck("c699 consumer thumbs", c.lastThumbs(), 1);
      ck("c699 consumer status",
         c.status().find("feeds=1") != std::string::npos ? 1 : 0, 1);
      c.teardown();
      ck("c699 consumer teardown", c.feeds() + c.lastCount(), 0); }
    ck("c699 ok699", ol::outfitLookbookOk699() ? 1 : 0, 1);
    ck("c699 cmake lists policy", countText699(slurp("CMakeLists.txt"),
        "OutfitLookbookPolicy.h"), 1);
    ck("c699 stub includes policy",
       countText699(slurp("tools/linkpoint_base_stub.cpp"),
        "#include \"linkpoint_linux/OutfitLookbookPolicy.h\""), 1);
    ck("c699 harness includes policy",
       countText699(slurp("tools/build_manifest_harness.cpp"),
        "#include \"linkpoint_linux/OutfitLookbookPolicy.h\""), 1);
    ck("c699 doc exists",
       slurp("docs/C699-OUTFIT-LOOKBOOK-PARAMETERS.md").empty() ? 0 : 1, 1);
    int64_t v = 0;
    ck("c699 abi cycle rc", lp_c699_lookbook_constant(1, &v), LP_OK);
    ck("c699 abi cycle", v, 699);
    ck("c699 abi cap rc", lp_c699_lookbook_constant(3, &v), LP_OK);
    ck("c699 abi cap", v, 128);
    ck("c699 abi bad", lp_c699_lookbook_constant(99, &v), LP_INVALID_ARGUMENT);
    ck("c699 abi null", lp_c699_lookbook_constant(0, nullptr), LP_INVALID_ARGUMENT);
    const char* str = nullptr;
    ck("c699 abi string rc", lp_c699_lookbook_string(2, &str), LP_OK);
    cks("c699 abi string val", str, "outfit_lookbook_dock");
    ck("c699 abi string bad", lp_c699_lookbook_string(9, &str), LP_INVALID_ARGUMENT);
    int32_t dd = 0;
    for (int k = 0; k < 4; k++) {
      ck("c699 abi decision rc", lp_c699_lookbook_decision(k, &dd), LP_OK);
      ck("c699 abi decision", dd, 1); }
    ck("c699 abi decision bad", lp_c699_lookbook_decision(9, &dd), LP_INVALID_ARGUMENT);
    ck("c699 abi plan all", lp_c699_lookbook_plan(1,1,1,1,1,1,1,1,1,1,&dd), LP_OK);
    ck("c699 abi plan all val", dd, 1);
    ck("c699 abi plan missing", lp_c699_lookbook_plan(1,1,1,1,1,1,1,1,1,0,&dd), LP_OK);
    ck("c699 abi plan missing val", dd, 0);
  }


  {
    namespace rp = linkpoint::reconnectpreserve;
    auto countText700 = [](const std::string& text, const char* needle) {
      int n = 0; size_t pos = 0;
      while ((pos = text.find(needle, pos)) != std::string::npos) { ++n; ++pos; }
      return n; };
    ck("c700 cycle", rp::kCycle, 700);
    ck("c700 decisions", rp::kDecisions, 4);
    ck("c700 max snoozes", rp::kMaxUntilRelogSnoozes, 512);
    cks("c700 status object", rp::kStatusObjectName, "reconnect_transient_status");
    cks("c700 status key", rp::kStatusKey, "shell.session.reconnect_transient_status");
    cks("c700 normalize", rp::normalizeKey("  AGNI ").c_str(), "agni");
    ck("c700 changed same", rp::sessionChanged("agni","agni","s1","s1")?1:0, 0);
    ck("c700 changed grid", rp::sessionChanged("agni","beta","s1","s1")?1:0, 1);
    ck("c700 changed self", rp::sessionChanged("agni","agni","s1","s2")?1:0, 1);
    ck("c700 changed case only", rp::sessionChanged("AGNI","agni","S1","s1")?1:0, 0);
    ck("c700 changed unknown prior", rp::sessionChanged("","agni","","s1")?1:0, 0);
    ck("c700 proven grid", rp::identityProven("agni","agni","","")?1:0, 1);
    ck("c700 proven self", rp::identityProven("","","s1","s1")?1:0, 1);
    ck("c700 proven none", rp::identityProven("","agni","","s1")?1:0, 0);
    ck("c700 proven changed", rp::identityProven("agni","beta","s1","s1")?1:0, 0);
    ck("c700 clear auto same", rp::shouldClearOnLogin(true,false)?1:0, 0);
    ck("c700 clear auto changed", rp::shouldClearOnLogin(true,true)?1:0, 1);
    ck("c700 clear manual same", rp::shouldClearOnLogin(false,false)?1:0, 1);
    ck("c700 clear manual changed", rp::shouldClearOnLogin(false,true)?1:0, 1);
    { auto p=rp::planLogin(true,"agni","agni","s1","s1");
      ck("c700 login preserve", p.preserve?1:0, 1);
      ck("c700 login preserve metered", p.clearMetered?1:0, 0);
      ck("c700 login preserve snoozes", p.clearSnoozes?1:0, 0);
      cks("c700 login preserve reason", p.reason.c_str(), "same-session-auto-reconnect"); }
    { auto p=rp::planLogin(false,"agni","agni","s1","s1");
      ck("c700 login manual clears", p.preserve?1:0, 0);
      cks("c700 login manual reason", p.reason.c_str(), "manual-relog"); }
    { auto p=rp::planLogin(true,"agni","beta","s1","s1");
      ck("c700 login grid changed clears", p.clearSnoozes?1:0, 1);
      cks("c700 login changed reason", p.reason.c_str(), "session-changed"); }
    { auto p=rp::planLogin(true,"agni","agni","s1","s2");
      ck("c700 login self changed clears", p.clearMetered?1:0, 1); }
    { auto p=rp::planLogin(true,"","agni","","s1");
      ck("c700 login unproven clears", p.preserve?1:0, 0);
      cks("c700 login unproven reason", p.reason.c_str(), "identity-unproven"); }
    { auto p=rp::planDisconnect(false,false,false);
      ck("c700 disconnect initial noop", p.action==rp::DisconnectAction::NoOpInitial?1:0, 1);
      ck("c700 disconnect initial metered", p.clearMetered?1:0, 0);
      ck("c700 disconnect initial snoozes", p.clearSnoozes?1:0, 0);
      cks("c700 disconnect initial reason", p.reason.c_str(), "initial-disconnected"); }
    { auto p=rp::planDisconnect(false,true,true);
      ck("c700 disconnect initial wins", p.action==rp::DisconnectAction::NoOpInitial?1:0, 1); }
    { auto p=rp::planDisconnect(true,true,false);
      ck("c700 disconnect preserve", p.action==rp::DisconnectAction::Preserve?1:0, 1);
      cks("c700 disconnect preserve reason", p.reason.c_str(), "auto-reconnect-pending"); }
    { auto p=rp::planDisconnect(true,false,false);
      ck("c700 disconnect clear", p.action==rp::DisconnectAction::Clear?1:0, 1);
      ck("c700 disconnect clear metered", p.clearMetered?1:0, 1);
      cks("c700 disconnect clear reason", p.reason.c_str(), "no-auto-reconnect"); }
    { auto p=rp::planDisconnect(true,true,true);
      ck("c700 disconnect logout clears", p.action==rp::DisconnectAction::Clear?1:0, 1);
      cks("c700 disconnect logout reason", p.reason.c_str(), "user-logout"); }
    ck("c700 callback retry", rp::planReconnectCallback(rp::ReconnectCallback::Retry).preserve?1:0, 1);
    cks("c700 callback retry reason", rp::planReconnectCallback(rp::ReconnectCallback::Retry).reason.c_str(), "transient-retry");
    ck("c700 callback mfa", rp::planReconnectCallback(rp::ReconnectCallback::NeedsMfa).clearSnoozes?1:0, 1);
    cks("c700 callback mfa reason", rp::planReconnectCallback(rp::ReconnectCallback::NeedsMfa).reason.c_str(), "mfa-abort");
    ck("c700 callback permanent", rp::planReconnectCallback(rp::ReconnectCallback::PermanentFailure).clearMetered?1:0, 1);
    cks("c700 callback permanent reason", rp::planReconnectCallback(rp::ReconnectCallback::PermanentFailure).reason.c_str(), "permanent-failure");
    ck("c700 callback exhausted", rp::planReconnectCallback(rp::ReconnectCallback::Exhausted).preserve?1:0, 0);
    cks("c700 callback exhausted reason", rp::planReconnectCallback(rp::ReconnectCallback::Exhausted).reason.c_str(), "reconnect-exhausted");
    ck("c700 callback timeout", rp::planReconnectCallback(rp::ReconnectCallback::TimeoutCleanup).clearSnoozes?1:0, 1);
    cks("c700 callback timeout reason", rp::planReconnectCallback(rp::ReconnectCallback::TimeoutCleanup).reason.c_str(), "timeout-cleanup");
    { auto p=rp::planGridSwitch(false,"agni","agni");
      ck("c700 grid same preserve snoozes", p.effectiveClearSnoozes?1:0, 0);
      ck("c700 grid same resets metered", p.clearMetered?1:0, 1);
      cks("c700 grid same reason", p.reason.c_str(), "same-grid-preserve"); }
    { auto p=rp::planGridSwitch(true,"agni","agni");
      ck("c700 grid requested clear", p.effectiveClearSnoozes?1:0, 1);
      cks("c700 grid requested reason", p.reason.c_str(), "clear-requested"); }
    { auto p=rp::planGridSwitch(false,"beta","agni");
      ck("c700 grid changed clear", p.effectiveClearSnoozes?1:0, 1);
      cks("c700 grid changed reason", p.reason.c_str(), "grid-changed"); }
    ck("c700 grid case same", rp::planGridSwitch(false,"AGNI","agni").effectiveClearSnoozes?1:0, 0);
    ck("c700 grid empty active clears", rp::planGridSwitch(false,"agni","").effectiveClearSnoozes?1:0, 1);
    ck("c700 teardown logout", rp::planTeardown(rp::TeardownKind::Logout).clearSnoozes?1:0, 1);
    cks("c700 teardown kick reason", rp::planTeardown(rp::TeardownKind::Kick).reason.c_str(), "kick");
    cks("c700 teardown switch reason", rp::planTeardown(rp::TeardownKind::AccountSwitch).reason.c_str(), "account-switch");
    cks("c700 teardown clear reason", rp::planTeardown(rp::TeardownKind::ClearAccount).reason.c_str(), "clear-account");
    cks("c700 teardown manual reason", rp::planTeardown(rp::TeardownKind::ManualLoginStart).reason.c_str(), "manual-login-start");
    { rp::Consumer c;
      ck("c700 consumer starts clean", c.meteredOverride()?1:0, 0);
      c.setMeteredOverride(true);
      ck("c700 consumer metered set", c.meteredOverride()?1:0, 1);
      ck("c700 consumer add snooze", c.addUntilRelogSnooze(" group-1 ")?1:0, 1);
      ck("c700 consumer snooze trimmed", c.isSnoozedUntilRelog("group-1")?1:0, 1);
      ck("c700 consumer add dupe", c.addUntilRelogSnooze("group-1")?1:0, 1);
      ck("c700 consumer dupe count", c.snoozeCount(), 1);
      ck("c700 consumer empty refused", c.addUntilRelogSnooze("  ")?1:0, 0);
      ck("c700 consumer add second", c.addUntilRelogSnooze("group-2")?1:0, 1);
      ck("c700 consumer count two", c.snoozeCount(), 2);
      ck("c700 consumer remove", c.removeUntilRelogSnooze("group-2")?1:0, 1);
      ck("c700 consumer remove absent", c.removeUntilRelogSnooze("group-2")?1:0, 0);
      c.setPersistedSnoozeCount(3);
      ck("c700 consumer persisted", c.persistedSnoozeCount(), 3);
      c.setPersistedSnoozeCount(-1);
      ck("c700 consumer persisted clamp", c.persistedSnoozeCount(), 0);
      c.setPersistedSnoozeCount(3);
      auto d=c.applyDisconnect(true,true,false);
      ck("c700 consumer disconnect preserve", d.action==rp::DisconnectAction::Preserve?1:0, 1);
      ck("c700 consumer preserved metered", c.meteredOverride()?1:0, 1);
      ck("c700 consumer preserved snooze", c.snoozeCount(), 1);
      ck("c700 consumer preserved events", c.preservedEvents(), 1);
      auto l=c.applyLogin(true,"agni","agni","s1","s1");
      ck("c700 consumer login preserve", l.preserve?1:0, 1);
      ck("c700 consumer preserved events 2", c.preservedEvents(), 2);
      auto r=c.applyCallback(rp::ReconnectCallback::Retry);
      ck("c700 consumer retry preserve", r.preserve?1:0, 1);
      ck("c700 consumer still snoozed", c.isSnoozedUntilRelog("group-1")?1:0, 1);
      auto n=c.applyDisconnect(false,false,false);
      ck("c700 consumer initial noop", n.action==rp::DisconnectAction::NoOpInitial?1:0, 1);
      ck("c700 consumer noop events", c.noOpEvents(), 1);
      ck("c700 consumer noop keeps metered", c.meteredOverride()?1:0, 1);
      auto t=c.applyCallback(rp::ReconnectCallback::Exhausted);
      ck("c700 consumer exhausted clears", t.preserve?1:0, 0);
      ck("c700 consumer metered cleared", c.meteredOverride()?1:0, 0);
      ck("c700 consumer snoozes cleared", c.snoozeCount(), 0);
      ck("c700 consumer persisted untouched", c.persistedSnoozeCount(), 3);
      ck("c700 consumer cleared events", c.clearedEvents(), 1);
      cks("c700 consumer last reason", c.lastReason().c_str(), "reconnect-exhausted");
      ck("c700 consumer status", c.status().find("persisted=3")!=std::string::npos?1:0, 1);
      c.setMeteredOverride(true); c.addUntilRelogSnooze("group-9");
      auto g=c.applyGridSwitch(false,"agni","agni");
      ck("c700 consumer grid same snooze kept", c.snoozeCount(), 1);
      ck("c700 consumer grid same metered reset", c.meteredOverride()?1:0, 0);
      ck("c700 consumer grid plan", g.effectiveClearSnoozes?1:0, 0);
      c.applyTeardown(rp::TeardownKind::Logout);
      ck("c700 consumer teardown snoozes", c.snoozeCount(), 0);
      c.teardown();
      ck("c700 consumer teardown counters", c.preservedEvents()+c.clearedEvents()+c.noOpEvents(), 0);
      ck("c700 consumer teardown persisted", c.persistedSnoozeCount(), 0); }
    { rp::Consumer c;
      for (int i=0;i<rp::kMaxUntilRelogSnoozes;i++)
        c.addUntilRelogSnooze("g"+std::to_string(i));
      ck("c700 consumer cap", c.snoozeCount(), 512);
      ck("c700 consumer cap refuses", c.addUntilRelogSnooze("overflow")?1:0, 0);
      ck("c700 consumer cap dupe ok", c.addUntilRelogSnooze("g0")?1:0, 1); }
    ck("c700 ok700", rp::reconnectPreserveOk700()?1:0, 1);
    ck("c700 cmake lists policy", countText700(slurp("CMakeLists.txt"),
        "ReconnectTransientPreservePolicy.h"), 1);
    ck("c700 stub includes policy",
       countText700(slurp("tools/linkpoint_base_stub.cpp"),
        "#include \"linkpoint_linux/ReconnectTransientPreservePolicy.h\""), 1);
    ck("c700 harness includes policy",
       countText700(slurp("tools/build_manifest_harness.cpp"),
        "#include \"linkpoint_linux/ReconnectTransientPreservePolicy.h\""), 1);
    ck("c700 doc exists",
       slurp("docs/C700-RECONNECT-TRANSIENT-PRESERVE-PARAMETERS.md")
           .empty() ? 0 : 1, 1);
    int64_t v = 0;
    ck("c700 abi cycle rc", lp_c700_reconnect_constant(1, &v), LP_OK);
    ck("c700 abi cycle", v, 700);
    ck("c700 abi cap rc", lp_c700_reconnect_constant(3, &v), LP_OK);
    ck("c700 abi cap", v, 512);
    ck("c700 abi bad", lp_c700_reconnect_constant(99, &v), LP_INVALID_ARGUMENT);
    ck("c700 abi null", lp_c700_reconnect_constant(0, nullptr), LP_INVALID_ARGUMENT);
    const char* str = nullptr;
    ck("c700 abi string rc", lp_c700_reconnect_string(2, &str), LP_OK);
    cks("c700 abi string val", str, "reconnect_transient_status");
    ck("c700 abi string bad", lp_c700_reconnect_string(9, &str), LP_INVALID_ARGUMENT);
    int32_t dd = 0;
    for (int k = 0; k < 4; k++) {
      ck("c700 abi decision rc", lp_c700_reconnect_decision(k, &dd), LP_OK);
      ck("c700 abi decision", dd, 1); }
    ck("c700 abi decision bad", lp_c700_reconnect_decision(9, &dd), LP_INVALID_ARGUMENT);
    ck("c700 abi plan all", lp_c700_reconnect_plan(1,1,1,1,1,1,1,1,1,1,&dd), LP_OK);
    ck("c700 abi plan all val", dd, 1);
    ck("c700 abi plan missing", lp_c700_reconnect_plan(1,1,1,1,1,1,1,1,1,0,&dd), LP_OK);
    ck("c700 abi plan missing val", dd, 0);
  }


  {
    namespace cc = linkpoint::commerceconfirm;
    auto countText701 = [](const std::string& text, const char* needle) {
      int n = 0; size_t pos = 0;
      while ((pos = text.find(needle, pos)) != std::string::npos) { ++n; ++pos; }
      return n; };
    ck("c701 cycle", cc::kCycle, 701);
    ck("c701 decisions", cc::kDecisions, 4);
    ck("c701 flows", cc::kFlowCount, 4);
    ck("c701 min width", cc::kMinWidth, 280);
    ck("c701 margin", cc::kViewportMargin, 24);
    ck("c701 narrow cap", cc::kNarrowCap, 440);
    ck("c701 tablet cap", cc::kTabletCap, 440);
    ck("c701 desktop cap", cc::kDesktopCap, 460);
    ck("c701 max height", cc::kMaxHeight, 680);
    ck("c701 warn border", cc::kWarnBorder, 2);
    cks("c701 status object", cc::kStatusObjectName, "commerce_confirmation_status");
    cks("c701 status key", cc::kStatusKey, "shell.commerce.confirmation_status");
    cks("c701 ledger amount key", cc::kLedgerAmountKey, "commerce.ledger.amount");
    cks("c701 ledger current key", cc::kLedgerCurrentKey, "commerce.ledger.current_balance");
    cks("c701 ledger projected key", cc::kLedgerProjectedKey, "commerce.ledger.projected_balance");
    cks("c701 flow buy land", cc::flowKey(cc::Flow::BuyLand), "commerce.flow.buy_land");
    cks("c701 flow sell land", cc::flowKey(cc::Flow::SellLand), "commerce.flow.sell_land");
    cks("c701 flow pay", cc::flowKey(cc::Flow::Pay), "commerce.flow.pay");
    cks("c701 flow buy object", cc::flowKey(cc::Flow::BuyObject), "commerce.flow.buy_object");
    ck("c701 all shared shell", cc::allFlowsUseSharedShell()?1:0, 1);
    ck("c701 can dismiss idle", cc::effectiveCanDismiss(false,true)?1:0, 1);
    ck("c701 can dismiss submitting", cc::effectiveCanDismiss(true,true)?1:0, 0);
    ck("c701 can dismiss caller false", cc::effectiveCanDismiss(false,false)?1:0, 0);
    ck("c701 backdrop never", cc::planDismiss(cc::DismissSource::Backdrop,false).dismiss?1:0, 0);
    ck("c701 backdrop not blocked cb", cc::planDismiss(cc::DismissSource::Backdrop,false).blocked?1:0, 0);
    cks("c701 backdrop reason", cc::planDismiss(cc::DismissSource::Backdrop,true).reason.c_str(), "backdrop-never-dismisses");
    ck("c701 escape dismisses", cc::planDismiss(cc::DismissSource::Escape,false).dismiss?1:0, 1);
    ck("c701 close dismisses", cc::planDismiss(cc::DismissSource::CloseButton,false).dismiss?1:0, 1);
    ck("c701 back dismisses", cc::planDismiss(cc::DismissSource::Back,false).dismiss?1:0, 1);
    ck("c701 escape in flight blocked", cc::planDismiss(cc::DismissSource::Escape,true).blocked?1:0, 1);
    ck("c701 close in flight blocked", cc::planDismiss(cc::DismissSource::CloseButton,true).blocked?1:0, 1);
    ck("c701 back in flight blocked", cc::planDismiss(cc::DismissSource::Back,true).blocked?1:0, 1);
    cks("c701 in flight reason", cc::planDismiss(cc::DismissSource::Escape,true).reason.c_str(), "submission-in-flight");
    ck("c701 caller false blocked", cc::planDismiss(cc::DismissSource::Escape,false,false).blocked?1:0, 1);
    cks("c701 caller false reason", cc::planDismiss(cc::DismissSource::Escape,false,false).reason.c_str(), "caller-can-dismiss-false");
    { auto p = cc::planChrome("  Buy object  ", "");
      ck("c701 chrome valid", p.valid?1:0, 1);
      cks("c701 chrome visible trimmed", p.visibleTitle.c_str(), "Buy object");
      cks("c701 pane defaults title", p.paneTitle.c_str(), "Buy object");
      cks("c701 atspi is pane", p.atSpiName.c_str(), "Buy object");
      ck("c701 warn border plan", p.warnBorder, 2);
      cks("c701 warn accent", p.warnAccentKey.c_str(), "theme.warn");
      ck("c701 icon decorative", p.warningIconDecorative?1:0, 1);
      ck("c701 icon no name", p.warningIconAccessibleName.empty()?1:0, 1); }
    { auto p = cc::planChrome("Confirm purchase", "Wooden chair");
      cks("c701 pane explicit", p.paneTitle.c_str(), "Wooden chair");
      cks("c701 visible kept", p.visibleTitle.c_str(), "Confirm purchase"); }
    ck("c701 chrome blank invalid", cc::planChrome("  ","").valid?1:0, 0);
    ck("c701 width 360", cc::dialogWidth(360), 336);
    ck("c701 width min", cc::dialogWidth(300), 280);
    ck("c701 width tiny min", cc::dialogWidth(200), 280);
    ck("c701 width 599 capped", cc::dialogWidth(599), 440);
    ck("c701 width 600 continuous", cc::dialogWidth(600), 440);
    ck("c701 width tablet", cc::dialogWidth(800), 440);
    ck("c701 width desktop", cc::dialogWidth(1200), 460);
    ck("c701 width 840", cc::dialogWidth(840), 460);
    ck("c701 height short", cc::planHeight(400).height, 400);
    ck("c701 height short no scroll", cc::planHeight(400).scrollableBody?1:0, 0);
    ck("c701 height capped", cc::planHeight(900).height, 680);
    ck("c701 height scrolls", cc::planHeight(900).scrollableBody?1:0, 1);
    ck("c701 height negative", cc::planHeight(-5).height, 0);
    cks("c701 fmt zero", cc::formatSignedLinden(0).c_str(), "L$ 0");
    cks("c701 fmt small", cc::formatSignedLinden(42).c_str(), "L$ 42");
    cks("c701 fmt grouped", cc::formatSignedLinden(1234567).c_str(), "L$ 1,234,567");
    cks("c701 fmt negative", cc::formatSignedLinden(-1234).c_str(), "-L$ 1,234");
    cks("c701 fmt never linden minus", cc::formatSignedLinden(-5).c_str(), "-L$ 5");
    cks("c701 fmt int64 min", cc::formatSignedLinden(INT64_MIN).c_str(), "-L$ 9,223,372,036,854,775,808");
    cks("c701 fmt no sep", cc::formatSignedLinden(1234,'\0').c_str(), "L$ 1234");
    ck("c701 clamp add over", cc::clampAdd(INT64_MAX,1)==INT64_MAX?1:0, 1);
    ck("c701 clamp add under", cc::clampAdd(INT64_MIN,-1)==INT64_MIN?1:0, 1);
    { auto l = cc::planLedger(500,2000,-500);
      ck("c701 ledger rows", (long long)l.rows.size(), 3);
      ck("c701 ledger projected", l.projected, 1500);
      cks("c701 ledger amount fmt", l.rows[0].formatted.c_str(), "L$ 500");
      cks("c701 ledger current fmt", l.rows[1].formatted.c_str(), "L$ 2,000");
      cks("c701 ledger projected fmt", l.rows[2].formatted.c_str(), "L$ 1,500");
      ck("c701 ledger no warning", l.warningCallout?1:0, 0);
      ck("c701 ledger no trailing", l.balanceTrailingAction?1:0, 0);
      ck("c701 ledger no tint", (l.rows[0].errorTint||l.rows[1].errorTint||l.rows[2].errorTint)?1:0, 0);
      ck("c701 ledger group has keys", l.accessibilityGroup.find("commerce.ledger.projected_balance")!=std::string::npos?1:0, 1); }
    { auto l = cc::planLedger(500,200,-500);
      ck("c701 shortfall projected", l.projected, -300);
      ck("c701 shortfall warning", l.warningCallout?1:0, 1);
      ck("c701 shortfall trailing", l.balanceTrailingAction?1:0, 1);
      ck("c701 shortfall amount tint", l.rows[0].errorTint?1:0, 1);
      ck("c701 shortfall projected tint", l.rows[2].errorTint?1:0, 1);
      cks("c701 shortfall fmt", l.rows[2].formatted.c_str(), "-L$ 300"); }
    { auto l = cc::planLedger(1000,2000,1000);
      ck("c701 sell credit projected", l.projected, 3000);
      ck("c701 sell no tint", l.rows[0].errorTint?1:0, 0); }
    { cc::Consumer c;
      ck("c701 consumer closed", c.isOpen()?1:0, 0);
      ck("c701 consumer open", c.open(cc::Flow::BuyObject,"Buy object","Wooden chair",500,2000,-500)?1:0, 1);
      ck("c701 consumer reopen refused", c.open(cc::Flow::Pay,"Pay","",1,1,-1)?1:0, 0);
      ck("c701 consumer opened count", c.opened(), 1);
      cks("c701 consumer pane", c.chrome().paneTitle.c_str(), "Wooden chair");
      ck("c701 consumer can confirm", c.canConfirm()?1:0, 1);
      ck("c701 consumer backdrop held", c.tryDismiss(cc::DismissSource::Backdrop).dismiss?1:0, 0);
      ck("c701 consumer still open", c.isOpen()?1:0, 1);
      ck("c701 consumer submit", c.beginSubmit()?1:0, 1);
      ck("c701 consumer resubmit refused", c.beginSubmit()?1:0, 0);
      ck("c701 consumer escape blocked", c.tryDismiss(cc::DismissSource::Escape).blocked?1:0, 1);
      ck("c701 consumer close blocked", c.tryDismiss(cc::DismissSource::CloseButton).blocked?1:0, 1);
      ck("c701 consumer blocked count", c.blockedDismissals(), 2);
      ck("c701 consumer cannot confirm busy", c.canConfirm()?1:0, 0);
      c.endSubmit();
      ck("c701 consumer escape dismisses", c.tryDismiss(cc::DismissSource::Escape).dismiss?1:0, 1);
      ck("c701 consumer dismissed count", c.dismissed(), 1);
      ck("c701 consumer dismiss closed noop", c.tryDismiss(cc::DismissSource::Escape).dismiss?1:0, 0);
      cks("c701 consumer last reason", c.lastReason().c_str(), "escape");
      ck("c701 consumer status flow", c.status().find("commerce.flow.buy_object")!=std::string::npos?1:0, 1); }
    { cc::Consumer c;
      ck("c701 consumer blank title refused", c.open(cc::Flow::Pay," ","",100,1000,-100)?1:0, 0);
      ck("c701 consumer zero amount refused", c.open(cc::Flow::Pay,"Pay","",0,1000,0)?1:0, 0);
      ck("c701 consumer negative amount refused", c.open(cc::Flow::Pay,"Pay","",-5,1000,5)?1:0, 0);
      ck("c701 consumer buy land opens", c.open(cc::Flow::BuyLand,"Buy land","",100,1000,-100)?1:0, 1);
      c.teardown();
      ck("c701 consumer teardown closed", c.isOpen()?1:0, 0);
      ck("c701 consumer teardown counters", c.opened()+c.submitted()+c.dismissed()+c.blockedDismissals(), 0); }
    ck("c701 ok701", cc::commerceConfirmOk701()?1:0, 1);
    ck("c701 cmake lists policy", countText701(slurp("CMakeLists.txt"),
        "CommerceConfirmationPolicy.h"), 1);
    ck("c701 stub includes policy",
       countText701(slurp("tools/linkpoint_base_stub.cpp"),
        "#include \"linkpoint_linux/CommerceConfirmationPolicy.h\""), 1);
    ck("c701 harness includes policy",
       countText701(slurp("tools/build_manifest_harness.cpp"),
        "#include \"linkpoint_linux/CommerceConfirmationPolicy.h\""), 1);
    ck("c701 doc exists",
       slurp("docs/C701-COMMERCE-CONFIRMATION-PARAMETERS.md")
           .empty() ? 0 : 1, 1);
    int64_t v = 0;
    ck("c701 abi cycle rc", lp_c701_commerce_constant(1, &v), LP_OK);
    ck("c701 abi cycle", v, 701);
    ck("c701 abi flows rc", lp_c701_commerce_constant(3, &v), LP_OK);
    ck("c701 abi flows", v, 4);
    ck("c701 abi bad", lp_c701_commerce_constant(99, &v), LP_INVALID_ARGUMENT);
    ck("c701 abi null", lp_c701_commerce_constant(0, nullptr), LP_INVALID_ARGUMENT);
    const char* str = nullptr;
    ck("c701 abi string rc", lp_c701_commerce_string(2, &str), LP_OK);
    cks("c701 abi string val", str, "commerce_confirmation_status");
    ck("c701 abi string bad", lp_c701_commerce_string(9, &str), LP_INVALID_ARGUMENT);
    int32_t dd = 0;
    for (int k = 0; k < 4; k++) {
      ck("c701 abi decision rc", lp_c701_commerce_decision(k, &dd), LP_OK);
      ck("c701 abi decision", dd, 1); }
    ck("c701 abi decision bad", lp_c701_commerce_decision(9, &dd), LP_INVALID_ARGUMENT);
    ck("c701 abi plan all", lp_c701_commerce_plan(1,1,1,1,1,1,1,1,1,1,&dd), LP_OK);
    ck("c701 abi plan all val", dd, 1);
    ck("c701 abi plan missing", lp_c701_commerce_plan(1,1,1,1,1,1,1,1,1,0,&dd), LP_OK);
    ck("c701 abi plan missing val", dd, 0);
  }

  {
    namespace sh = linkpoint::stylushover;
    auto countText702 = [](const std::string& text, const char* needle) {
      int n = 0; size_t pos = 0;
      while ((pos = text.find(needle, pos)) != std::string::npos) { ++n; ++pos; }
      return n; };
    ck("c702 cycle", sh::kCycle, 702);
    ck("c702 decisions", sh::kDecisions, 4);
    ck("c702 interval", (long long)sh::kMinIntervalMs, 34);
    ck("c702 delta px", (long long)(sh::kMinMoveDeltaPx * 10), 30);
    ck("c702 max hz", sh::kMaxHoverHz, 30);
    cks("c702 status object", sh::kStatusObjectName, "stylus_hover_status");
    cks("c702 status key", sh::kStatusKey, "shell.viewport.stylus_hover_status");
    cks("c702 reticle key", sh::kReticleKey, "viewport.stylus.reticle");
    cks("c702 menu key", sh::kContextMenuKey, "viewport.stylus.context_menu");
    ck("c702 pen is stylus", sh::isStylusTool(sh::Tool::Pen)?1:0, 1);
    ck("c702 eraser is stylus", sh::isStylusTool(sh::Tool::Eraser)?1:0, 1);
    ck("c702 mouse not stylus", sh::isStylusTool(sh::Tool::Mouse)?1:0, 0);
    ck("c702 touch not stylus", sh::isStylusTool(sh::Tool::Touch)?1:0, 0);
    ck("c702 unknown not stylus", sh::isStylusTool(sh::Tool::Unknown)?1:0, 0);
    cks("c702 pen key", sh::toolKey(sh::Tool::Pen), "viewport.stylus.tool.pen");
    cks("c702 eraser key", sh::toolKey(sh::Tool::Eraser), "viewport.stylus.tool.eraser");
    cks("c702 mouse key", sh::toolKey(sh::Tool::Mouse), "viewport.stylus.tool.mouse");
    { sh::Tracker t;
      auto d = t.onHover(sh::HoverAction::Enter, sh::Tool::Pen, 100, 100, false, 1000, true);
      ck("c702 at exploration wins", d.dispatched?1:0, 0);
      cks("c702 at reason", d.reason.c_str(), "accessibility-exploration-first");
      ck("c702 at counter", t.suppressedAccessibility(), 1);
      ck("c702 at no hover state", t.hovering()?1:0, 0); }
    { sh::Tracker t;
      ck("c702 mouse refused", t.onHover(sh::HoverAction::Enter, sh::Tool::Mouse, 0, 0, false, 0).dispatched?1:0, 0);
      ck("c702 touch refused", t.onHover(sh::HoverAction::Move, sh::Tool::Touch, 0, 0, false, 0).dispatched?1:0, 0);
      ck("c702 refused tool count", t.refusedTool(), 2);
      ck("c702 nan refused", t.onHover(sh::HoverAction::Enter, sh::Tool::Pen, NAN, 0, false, 0).dispatched?1:0, 0);
      ck("c702 inf refused", t.onHover(sh::HoverAction::Enter, sh::Tool::Pen, 0, INFINITY, false, 0).dispatched?1:0, 0);
      ck("c702 nonfinite count", t.refusedNonFinite(), 2);
      ck("c702 refusals no state", t.hovering()?1:0, 0); }
    { sh::Tracker t;
      auto e = t.onHover(sh::HoverAction::Enter, sh::Tool::Pen, 100, 100, false, 1000);
      ck("c702 enter dispatches", e.dispatched?1:0, 1);
      cks("c702 enter reason", e.reason.c_str(), "hover-enter");
      ck("c702 hovering after enter", t.hovering()?1:0, 1);
      ck("c702 jitter throttled", t.onHover(sh::HoverAction::Move, sh::Tool::Pen, 101, 100, false, 1010).dispatched?1:0, 0);
      ck("c702 interval throttled far", t.onHover(sh::HoverAction::Move, sh::Tool::Pen, 200, 100, false, 1020).dispatched?1:0, 0);
      ck("c702 delta throttled late", t.onHover(sh::HoverAction::Move, sh::Tool::Pen, 101, 100, false, 2000).dispatched?1:0, 0);
      cks("c702 delta reason", t.onHover(sh::HoverAction::Move, sh::Tool::Pen, 102, 100, false, 2100).reason.c_str(), "throttled-delta");
      ck("c702 exact bounds dispatch", t.onHover(sh::HoverAction::Move, sh::Tool::Pen, 103, 100, false, 1034).dispatched?1:0, 1);
      ck("c702 move dispatches", t.onHover(sh::HoverAction::Move, sh::Tool::Pen, 110, 100, false, 2200).dispatched?1:0, 1);
      ck("c702 dispatched count", t.dispatched(), 3);
      ck("c702 throttled count", t.throttled(), 4); }
    { sh::Tracker t;
      ck("c702 first move dispatches", t.onHover(sh::HoverAction::Move, sh::Tool::Eraser, 5, 5, false, 0).dispatched?1:0, 1);
      ck("c702 hovering from move", t.hovering()?1:0, 1); }
    { sh::Tracker t;
      t.onHover(sh::HoverAction::Enter, sh::Tool::Pen, 100, 100, false, 1000);
      auto edge = t.onHover(sh::HoverAction::Move, sh::Tool::Pen, 100, 100, true, 1001);
      ck("c702 edge bypasses throttle", edge.dispatched?1:0, 1);
      ck("c702 edge flagged", edge.primaryButtonPressedEdge?1:0, 1);
      cks("c702 edge reason", edge.reason.c_str(), "primary-button-edge");
      ck("c702 primary down", t.primaryDown()?1:0, 1);
      auto held = t.onHover(sh::HoverAction::Move, sh::Tool::Pen, 100, 100, true, 1002);
      ck("c702 held no repeat", held.dispatched?1:0, 0);
      ck("c702 held no edge flag", held.primaryButtonPressedEdge?1:0, 0);
      ck("c702 edge count one", t.edges(), 1);
      t.onHover(sh::HoverAction::Move, sh::Tool::Pen, 100, 100, false, 2000);
      ck("c702 release clears", t.primaryDown()?1:0, 0);
      auto edge2 = t.onHover(sh::HoverAction::Move, sh::Tool::Pen, 100, 100, true, 2001);
      ck("c702 re-press edges again", edge2.primaryButtonPressedEdge?1:0, 1);
      ck("c702 edge count two", t.edges(), 2); }
    { sh::Tracker t;
      ck("c702 generic press", t.onGenericButtonPress(sh::Tool::Pen, true)?1:0, 1);
      ck("c702 generic press held refused", t.onGenericButtonPress(sh::Tool::Pen, true)?1:0, 0);
      ck("c702 generic mouse refused", t.onGenericButtonPress(sh::Tool::Mouse, true)?1:0, 0);
      ck("c702 generic secondary refused", t.onGenericButtonPress(sh::Tool::Pen, false)?1:0, 0);
      t.onGenericButtonRelease(sh::Tool::Mouse, true);
      ck("c702 mouse release ignored", t.primaryDown()?1:0, 1);
      t.onGenericButtonRelease(sh::Tool::Pen, false);
      ck("c702 secondary release ignored", t.primaryDown()?1:0, 1);
      t.onGenericButtonRelease(sh::Tool::Eraser, true);
      ck("c702 eraser release clears", t.primaryDown()?1:0, 0);
      ck("c702 generic re-press", t.onGenericButtonPress(sh::Tool::Eraser, true)?1:0, 1); }
    { auto p = sh::planPrimaryButtonPress(true, true);
      ck("c702 plan opens menu", p.openContextMenu?1:0, 1);
      ck("c702 plan swallows", p.swallowGesture?1:0, 1);
      ck("c702 plan no orbit", p.cameraOrbit?1:0, 0);
      ck("c702 plan no tap", p.tapToClick?1:0, 0);
      cks("c702 plan reason", p.reason.c_str(), "stylus-primary-context-menu");
      ck("c702 plan mouse no menu", sh::planPrimaryButtonPress(false, true).openContextMenu?1:0, 0);
      ck("c702 plan held no menu", sh::planPrimaryButtonPress(true, false).openContextMenu?1:0, 0);
      ck("c702 plan held no swallow", sh::planPrimaryButtonPress(true, false).swallowGesture?1:0, 0); }
    { sh::Tracker t;
      ck("c702 exit without hover", t.onHover(sh::HoverAction::Exit, sh::Tool::Pen, 0, 0, false, 0).dispatched?1:0, 0);
      t.onHover(sh::HoverAction::Enter, sh::Tool::Pen, 10, 10, true, 100);
      auto x = t.onHover(sh::HoverAction::Exit, sh::Tool::Pen, 10, 10, true, 110);
      ck("c702 exit dispatches", x.dispatched?1:0, 1);
      ck("c702 exit no edge", x.primaryButtonPressedEdge?1:0, 0);
      ck("c702 exit clears hover", t.hovering()?1:0, 0);
      ck("c702 exit clears button", t.primaryDown()?1:0, 0);
      ck("c702 second exit refused", t.onHover(sh::HoverAction::Exit, sh::Tool::Pen, 10, 10, false, 120).dispatched?1:0, 0);
      ck("c702 other action refused", t.onHover(sh::HoverAction::Other, sh::Tool::Pen, 10, 10, false, 130).dispatched?1:0, 0); }
    { sh::Tracker t;
      t.onHover(sh::HoverAction::Enter, sh::Tool::Pen, 100, 100, false, 5000);
      ck("c702 backwards clock throttled", t.onHover(sh::HoverAction::Move, sh::Tool::Pen, 200, 100, false, 4000).dispatched?1:0, 0);
      t.reset();
      ck("c702 reset clears hover", t.hovering()?1:0, 0);
      ck("c702 reset keeps counters", t.dispatched(), 1);
      ck("c702 move after reset dispatches", t.onHover(sh::HoverAction::Move, sh::Tool::Pen, 0, 0, false, 0).dispatched?1:0, 1);
      ck("c702 status has key", t.status().find("shell.viewport.stylus_hover_status")!=std::string::npos?1:0, 1);
      ck("c702 status hovering", t.status().find("hovering=1")!=std::string::npos?1:0, 1);
      t.teardown();
      ck("c702 teardown counters", t.dispatched()+t.throttled()+t.edges()+t.refusedTool()+t.refusedNonFinite()+t.suppressedAccessibility(), 0);
      ck("c702 teardown hover", t.hovering()?1:0, 0); }
    ck("c702 ok702", sh::stylusHoverOk702()?1:0, 1);
    ck("c702 cmake lists policy", countText702(slurp("CMakeLists.txt"),
        "StylusHoverPolicy.h"), 1);
    ck("c702 stub includes policy",
       countText702(slurp("tools/linkpoint_base_stub.cpp"),
        "#include \"linkpoint_linux/StylusHoverPolicy.h\""), 1);
    ck("c702 harness includes policy",
       countText702(slurp("tools/build_manifest_harness.cpp"),
        "#include \"linkpoint_linux/StylusHoverPolicy.h\""), 1);
    ck("c702 doc exists",
       slurp("docs/C702-STYLUS-HOVER-PARAMETERS.md")
           .empty() ? 0 : 1, 1);
    int64_t v = 0;
    ck("c702 abi cycle rc", lp_c702_stylus_constant(1, &v), LP_OK);
    ck("c702 abi cycle", v, 702);
    ck("c702 abi interval rc", lp_c702_stylus_constant(3, &v), LP_OK);
    ck("c702 abi interval", v, 34);
    ck("c702 abi bad", lp_c702_stylus_constant(99, &v), LP_INVALID_ARGUMENT);
    ck("c702 abi null", lp_c702_stylus_constant(0, nullptr), LP_INVALID_ARGUMENT);
    const char* str = nullptr;
    ck("c702 abi string rc", lp_c702_stylus_string(2, &str), LP_OK);
    cks("c702 abi string val", str, "stylus_hover_status");
    ck("c702 abi string bad", lp_c702_stylus_string(9, &str), LP_INVALID_ARGUMENT);
    int32_t dd = 0;
    for (int k = 0; k < 4; k++) {
      ck("c702 abi decision rc", lp_c702_stylus_decision(k, &dd), LP_OK);
      ck("c702 abi decision", dd, 1); }
    ck("c702 abi decision bad", lp_c702_stylus_decision(9, &dd), LP_INVALID_ARGUMENT);
    ck("c702 abi plan all", lp_c702_stylus_plan(1,1,1,1,1,1,1,1,1,1,&dd), LP_OK);
    ck("c702 abi plan all val", dd, 1);
    ck("c702 abi plan missing", lp_c702_stylus_plan(1,1,1,1,1,1,1,1,1,0,&dd), LP_OK);
    ck("c702 abi plan missing val", dd, 0);
  }


  {
    namespace cd = linkpoint::cockpitdrag;
    auto countText703 = [](const std::string& text, const char* needle) {
      int n = 0; size_t pos = 0;
      while ((pos = text.find(needle, pos)) != std::string::npos) { ++n; ++pos; }
      return n; };
    ck("c703 cycle", cd::kCycle, 703);
    ck("c703 decisions", cd::kDecisions, 4);
    ck("c703 threshold", cd::kDragThresholdPx, 4);
    cks("c703 mime", cd::kMimeType, "application/x-linkpoint-inventory-item");
    cks("c703 status object", cd::kStatusObjectName, "cockpit_drag_drop_status");
    cks("c703 status key", cd::kStatusKey, "shell.cockpit.drag_drop_status");
    ck("c703 enabled", cd::dragEnabled(true,false,false)?1:0, 1);
    ck("c703 not covisible", cd::dragEnabled(false,false,false)?1:0, 0);
    ck("c703 multiselect off", cd::dragEnabled(true,true,false)?1:0, 0);
    ck("c703 busy off", cd::dragEnabled(true,false,true)?1:0, 0);
    ck("c703 threshold under", cd::dragThresholdMet(2,1)?1:0, 0);
    ck("c703 threshold exact", cd::dragThresholdMet(2,2)?1:0, 1);
    ck("c703 threshold negative", cd::dragThresholdMet(-4,0)?1:0, 1);
    cd::Payload obj{"id-1", cd::AssetKind::Object, "Box"};
    cd::Payload tex{"id-2", cd::AssetKind::Texture, "Tex"};
    cd::Payload wear{"id-3", cd::AssetKind::Wearable, "Hat"};
    cd::Payload lm{"id-4", cd::AssetKind::Landmark, "Home"};
    cd::Payload other{"id-5", cd::AssetKind::Other, "Thing"};
    cd::Restrictions none;
    ck("c703 payload valid", obj.valid()?1:0, 1);
    ck("c703 empty id invalid", cd::Payload{"",cd::AssetKind::Object,"Box"}.valid()?1:0, 0);
    ck("c703 blank name invalid", cd::Payload{"id",cd::AssetKind::Object,"  \t"}.valid()?1:0, 0);
    ck("c703 external invalid", cd::Payload{"id",cd::AssetKind::Object,"Box",true}.valid()?1:0, 0);
    ck("c703 proposed copy", cd::proposedAction(obj,false)==cd::ProposedAction::Copy?1:0, 1);
    ck("c703 proposed link", cd::proposedAction(lm,true)==cd::ProposedAction::Link?1:0, 1);
    ck("c703 proposed external ignore", cd::proposedAction(cd::Payload{"id",cd::AssetKind::Object,"Box",true},false)==cd::ProposedAction::Ignore?1:0, 1);
    ck("c703 move refused", cd::proposedActionAccepted(cd::ProposedAction::Move)?1:0, 0);
    ck("c703 copy accepted", cd::proposedActionAccepted(cd::ProposedAction::Copy)?1:0, 1);
    cks("c703 kind key", cd::kindKey(cd::AssetKind::Wearable), "drag.kind.wearable");
    ck("c703 world rez", cd::worldDropAction(obj,none,false)==cd::WorldAction::Rez?1:0, 1);
    { cd::Restrictions r; r.rezBlocked=true;
      ck("c703 world rez rlva", cd::worldDropAction(obj,r,false)==cd::WorldAction::Rejected?1:0, 1); }
    ck("c703 world texture modify", cd::worldDropAction(tex,none,true)==cd::WorldAction::ApplyTexture?1:0, 1);
    ck("c703 world texture nomodify", cd::worldDropAction(tex,none,false)==cd::WorldAction::Rejected?1:0, 1);
    { cd::Restrictions r; r.editBlocked=true;
      ck("c703 world texture rlva", cd::worldDropAction(tex,r,true)==cd::WorldAction::Rejected?1:0, 1); }
    ck("c703 world wear", cd::worldDropAction(wear,none,false)==cd::WorldAction::Wear?1:0, 1);
    { cd::Restrictions r; r.addOutfitBlocked=true;
      ck("c703 world wear outfit rlva", cd::worldDropAction(wear,r,false)==cd::WorldAction::Rejected?1:0, 1); }
    { cd::Restrictions r; r.addAttachBlocked=true;
      ck("c703 world wear attach rlva", cd::worldDropAction(wear,r,false)==cd::WorldAction::Rejected?1:0, 1); }
    ck("c703 world landmark rejected", cd::worldDropAction(lm,none,true)==cd::WorldAction::Rejected?1:0, 1);
    ck("c703 world other rejected", cd::worldDropAction(other,none,true)==cd::WorldAction::Rejected?1:0, 1);
    cks("c703 world key", cd::worldActionKey(cd::WorldAction::ApplyTexture), "drag.world.apply_texture");
    ck("c703 chat landmark", cd::chatDropAction(lm,none,true,false,false)==cd::ChatAction::InsertLandmarkLink?1:0, 1);
    ck("c703 chat share", cd::chatDropAction(obj,none,true,true,true)==cd::ChatAction::ConfirmShare?1:0, 1);
    ck("c703 chat no thread", cd::chatDropAction(obj,none,false,true,true)==cd::ChatAction::Rejected?1:0, 1);
    ck("c703 chat no transfer", cd::chatDropAction(obj,none,true,false,true)==cd::ChatAction::Rejected?1:0, 1);
    ck("c703 chat no copy", cd::chatDropAction(obj,none,true,true,false)==cd::ChatAction::Rejected?1:0, 1);
    { cd::Restrictions r; r.shareBlocked=true;
      ck("c703 chat share rlva", cd::chatDropAction(obj,r,true,true,true)==cd::ChatAction::Rejected?1:0, 1); }
    ck("c703 chat invalid rejected", cd::chatDropAction(cd::Payload{"",cd::AssetKind::Landmark,"Home"},none,true,true,true)==cd::ChatAction::Rejected?1:0, 1);
    cks("c703 chat key", cd::chatActionKey(cd::ChatAction::ConfirmShare), "drag.chat.confirm_share");
    ck("c703 pending survives", cd::pendingDropSurvives(false,false,false)?1:0, 1);
    ck("c703 pending disconnect", cd::pendingDropSurvives(true,false,false)?1:0, 0);
    ck("c703 pending logout", cd::pendingDropSurvives(false,true,false)?1:0, 0);
    ck("c703 pending switch", cd::pendingDropSurvives(false,false,true)?1:0, 0);
    ck("c703 keyboard world", cd::keyboardAlternative(cd::WorldAction::Rez).available?1:0, 1);
    ck("c703 keyboard chat", cd::keyboardAlternative(cd::ChatAction::InsertLandmarkLink).available?1:0, 1);
    ck("c703 keyboard rejected none", cd::keyboardAlternative(cd::WorldAction::Rejected).available?1:0, 0);
    { cd::Consumer c;
      ck("c703 consumer rez", c.onWorldDrop(obj,none,false)==cd::WorldAction::Rez?1:0, 1);
      ck("c703 consumer rejected", c.onWorldDrop(lm,none,true)==cd::WorldAction::Rejected?1:0, 1);
      ck("c703 consumer share", c.onChatDrop(obj,none,true,true,true)==cd::ChatAction::ConfirmShare?1:0, 1);
      ck("c703 consumer pending", c.pending()?1:0, 1);
      c.onSessionBoundary(false,false,false);
      ck("c703 pending kept in session", c.pending()?1:0, 1);
      c.onSessionBoundary(true,false,false);
      ck("c703 pending cleared disconnect", c.pending()?1:0, 0);
      ck("c703 counters", c.worldDrops()+c.chatDrops()+c.rejected(), 3);
      ck("c703 status key present", c.status().find("shell.cockpit.drag_drop_status")!=std::string::npos?1:0, 1);
      c.teardown();
      ck("c703 teardown counters", c.worldDrops()+c.chatDrops()+c.rejected(), 0);
      ck("c703 teardown pending", c.pending()?1:0, 0); }
    ck("c703 ok703", cd::cockpitDragOk703()?1:0, 1);
    ck("c703 cmake lists policy", countText703(slurp("CMakeLists.txt"),
        "CockpitDragDropPolicy.h"), 1);
    ck("c703 stub includes policy",
       countText703(slurp("tools/linkpoint_base_stub.cpp"),
        "#include \"linkpoint_linux/CockpitDragDropPolicy.h\""), 1);
    ck("c703 harness includes policy",
       countText703(slurp("tools/build_manifest_harness.cpp"),
        "#include \"linkpoint_linux/CockpitDragDropPolicy.h\""), 1);
    ck("c703 doc exists",
       slurp("docs/C703-COCKPIT-DRAG-DROP-PARAMETERS.md")
           .empty() ? 0 : 1, 1);
    int64_t v = 0;
    ck("c703 abi cycle rc", lp_c703_drag_constant(1, &v), LP_OK);
    ck("c703 abi cycle", v, 703);
    ck("c703 abi threshold rc", lp_c703_drag_constant(3, &v), LP_OK);
    ck("c703 abi threshold", v, 4);
    ck("c703 abi bad", lp_c703_drag_constant(99, &v), LP_INVALID_ARGUMENT);
    ck("c703 abi null", lp_c703_drag_constant(0, nullptr), LP_INVALID_ARGUMENT);
    const char* str = nullptr;
    ck("c703 abi string rc", lp_c703_drag_string(2, &str), LP_OK);
    cks("c703 abi string val", str, "cockpit_drag_drop_status");
    ck("c703 abi string bad", lp_c703_drag_string(9, &str), LP_INVALID_ARGUMENT);
    int32_t dd = 0;
    for (int k = 0; k < 4; k++) {
      ck("c703 abi decision rc", lp_c703_drag_decision(k, &dd), LP_OK);
      ck("c703 abi decision", dd, 1); }
    ck("c703 abi decision bad", lp_c703_drag_decision(9, &dd), LP_INVALID_ARGUMENT);
    ck("c703 abi plan all", lp_c703_drag_plan(1,1,1,1,1,1,1,1,1,1,&dd), LP_OK);
    ck("c703 abi plan all val", dd, 1);
    ck("c703 abi plan missing", lp_c703_drag_plan(1,1,1,1,1,1,1,1,1,0,&dd), LP_OK);
    ck("c703 abi plan missing val", dd, 0);
  }

  {
    namespace ts = linkpoint::togglesemantics;
    auto countText704 = [](const std::string& text, const char* needle) {
      int n = 0; size_t pos = 0;
      while ((pos = text.find(needle, pos)) != std::string::npos) { ++n; ++pos; }
      return n; };
    ck("c704 cycle", ts::kCycle, 704);
    ck("c704 decisions", ts::kDecisions, 4);
    ck("c704 audited", ts::kAuditedControls, 21);
    ck("c704 findings", ts::kFindings, 22);
    ck("c704 window back", ts::kAuditWindowBack, 90);
    ck("c704 window fwd", ts::kAuditWindowForward, 45);
    cks("c704 status object", ts::kStatusObjectName, "toggle_selection_semantics_status");
    cks("c704 status key", ts::kStatusKey, "shell.a11y.toggle_selection_status");
    ck("c704 menu channel", ts::requiredChannel(ts::Kind::MenuToggle)==ts::Channel::Selected?1:0, 1);
    ck("c704 minimap channel", ts::requiredChannel(ts::Kind::MinimapToggle)==ts::Channel::Selected?1:0, 1);
    ck("c704 variant channel", ts::requiredChannel(ts::Kind::VariantButton)==ts::Channel::Selected?1:0, 1);
    ck("c704 icon channel", ts::requiredChannel(ts::Kind::IconToggle)==ts::Channel::Checked?1:0, 1);
    ck("c704 switch channel", ts::requiredChannel(ts::Kind::SwitchRow)==ts::Channel::Checked?1:0, 1);
    ck("c704 expander channel", ts::requiredChannel(ts::Kind::ExpanderRow)==ts::Channel::Expanded?1:0, 1);
    ck("c704 attach channel", ts::requiredChannel(ts::Kind::AttachButton)==ts::Channel::EnabledOnly?1:0, 1);
    ck("c704 menu role", ts::requiredRole(ts::Kind::MenuToggle)==ts::Role::MenuItem?1:0, 1);
    ck("c704 expander role", ts::requiredRole(ts::Kind::ExpanderRow)==ts::Role::Button?1:0, 1);
    ck("c704 switch role", ts::requiredRole(ts::Kind::SwitchRow)==ts::Role::Switch?1:0, 1);
    cks("c704 kind key", ts::kindKey(ts::Kind::SwitchRow), "a11y.toggle.switch");
    { ts::Control c{ts::Kind::MenuToggle,true,true,"",true,false}; auto e=ts::exposurePlan(c);
      ck("c704 menu expose selected", e.exposeSelected?1:0, 1);
      ck("c704 menu selected on", e.selected?1:0, 1);
      ck("c704 menu no checked", e.exposeChecked?1:0, 0);
      ck("c704 glyph hidden", e.decorativeGlyphHidden?1:0, 1);
      ck("c704 menu constant emphasis", e.constantEmphasis?1:0, 1); }
    { ts::Control c{ts::Kind::MinimapToggle,false,true,"",false,false}; auto e=ts::exposurePlan(c);
      ck("c704 minimap selected off", e.selected?1:0, 0);
      ck("c704 minimap expose", e.exposeSelected?1:0, 1); }
    { ts::Control c{ts::Kind::IconToggle,true,true,"",false,false}; auto e=ts::exposurePlan(c);
      ck("c704 icon checked", e.exposeChecked&&e.checked?1:0, 1);
      ck("c704 icon no selected", e.exposeSelected?1:0, 0); }
    { ts::Control c{ts::Kind::SwitchRow,true,true,"Always run",false,false}; auto e=ts::exposurePlan(c);
      ck("c704 switch checked", e.exposeChecked&&e.checked?1:0, 1);
      cks("c704 switch name", e.accessibleName.c_str(), "Always run"); }
    { ts::Control c{ts::Kind::SwitchRow,false,true,"  ",false,false}; auto e=ts::exposurePlan(c);
      ck("c704 blank switch no name", e.accessibleName.empty()?1:0, 1);
      ck("c704 switch unchecked", e.checked?1:0, 0); }
    { ts::Control c{ts::Kind::ExpanderRow,true,true,"Sound",false,false}; auto e=ts::exposurePlan(c);
      ck("c704 expander expanded", e.exposeExpanded&&e.expanded?1:0, 1);
      ck("c704 expander button role", e.role==ts::Role::Button?1:0, 1); }
    { ts::Control c{ts::Kind::AttachButton,false,false,"",false,true}; auto e=ts::exposurePlan(c);
      ck("c704 attach no selected", e.exposeSelected?1:0, 0);
      ck("c704 attach no checked", e.exposeChecked?1:0, 0);
      ck("c704 attach constant emphasis", e.constantEmphasis?1:0, 1); }
    { ts::AsBuilt b; b.checkGlyphOnly=true;
      ck("c704 audit glyph only", ts::audit(b).visualOnlyState?1:0, 1); }
    { ts::AsBuilt b; b.exposesSelected=true; b.checkGlyphOnly=true;
      ck("c704 audit glyph+selected clean", ts::audit(b).clean()?1:0, 1); }
    { ts::AsBuilt b; b.kind=ts::Kind::VariantButton; b.variantSwapOnly=true;
      ck("c704 audit variant only", ts::audit(b).visualOnlyState?1:0, 1); }
    { ts::AsBuilt b; b.kind=ts::Kind::IconToggle; b.tintSwapOnly=true;
      ck("c704 audit tint only", ts::audit(b).visualOnlyState?1:0, 1); }
    { ts::AsBuilt b; b.kind=ts::Kind::IconToggle; b.exposesChecked=true; b.tintSwapOnly=true;
      ck("c704 audit tint+checked clean", ts::audit(b).clean()?1:0, 1); }
    { ts::AsBuilt b; b.kind=ts::Kind::SwitchRow; b.exposesChecked=true;
      ck("c704 audit unlabelled switch", ts::audit(b).unlabelledSwitch?1:0, 1);
      ck("c704 audit switch count", ts::audit(b).count(), 1); }
    { ts::AsBuilt b; b.kind=ts::Kind::SwitchRow; b.exposesChecked=true; b.hasAccessibleName=true;
      ck("c704 audit labelled switch clean", ts::audit(b).clean()?1:0, 1); }
    { ts::AsBuilt b; b.kind=ts::Kind::ExpanderRow; b.exposesExpanded=true;
      ck("c704 audit roleless row", ts::audit(b).rolelessClickable?1:0, 1); }
    { ts::AsBuilt b; b.kind=ts::Kind::ExpanderRow; b.exposesExpanded=true; b.hasRole=true;
      ck("c704 audit roled row clean", ts::audit(b).clean()?1:0, 1); }
    { ts::AsBuilt b; b.kind=ts::Kind::AttachButton; b.emphasisSwapsWithEnabled=true;
      ck("c704 audit attach emphasis", ts::audit(b).emphasisDuplicatesEnabled?1:0, 1); }
    { ts::AsBuilt b; b.kind=ts::Kind::AttachButton;
      ck("c704 audit attach clean", ts::audit(b).clean()?1:0, 1); }
    ck("c704 window 75 above", ts::semanticsWithinAuditWindow(75,-1)?1:0, 1);
    ck("c704 window 90 above", ts::semanticsWithinAuditWindow(90,-1)?1:0, 1);
    ck("c704 window 91 above", ts::semanticsWithinAuditWindow(91,-1)?1:0, 0);
    ck("c704 window 45 below", ts::semanticsWithinAuditWindow(-1,45)?1:0, 1);
    ck("c704 window 46 below", ts::semanticsWithinAuditWindow(-1,46)?1:0, 0);
    ck("c704 window none", ts::semanticsWithinAuditWindow(-1,-1)?1:0, 0);
    { ts::Consumer c; ts::AsBuilt bad; bad.checkGlyphOnly=true;
      ck("c704 consumer audit finding", c.onAudit(bad).count(), 1);
      ts::AsBuilt good; good.exposesSelected=true;
      ck("c704 consumer audit clean", c.onAudit(good).count(), 0);
      ts::Control m{ts::Kind::MenuToggle,true,true,"",true,false};
      ck("c704 consumer expose", c.onExpose(m).selected?1:0, 1);
      ck("c704 consumer counters", c.audited()+c.findings()+c.exposed(), 4);
      ck("c704 consumer status", c.status().find("shell.a11y.toggle_selection_status")!=std::string::npos?1:0, 1);
      c.teardown();
      ck("c704 teardown counters", c.audited()+c.findings()+c.exposed(), 0); }
    ck("c704 ok704", ts::toggleSemanticsOk704()?1:0, 1);
    ck("c704 cmake lists policy", countText704(slurp("CMakeLists.txt"), "ToggleSelectionSemanticsPolicy.h"), 1);
    ck("c704 stub includes policy", countText704(slurp("tools/linkpoint_base_stub.cpp"), "#include \"linkpoint_linux/ToggleSelectionSemanticsPolicy.h\""), 1);
    ck("c704 harness includes policy", countText704(slurp("tools/build_manifest_harness.cpp"), "#include \"linkpoint_linux/ToggleSelectionSemanticsPolicy.h\""), 1);
    ck("c704 doc exists", slurp("docs/C704-TOGGLE-SELECTION-SEMANTICS-PARAMETERS.md").empty() ? 0 : 1, 1);
    int64_t v = 0;
    ck("c704 abi cycle rc", lp_c704_toggle_constant(1, &v), LP_OK);
    ck("c704 abi cycle", v, 704);
    ck("c704 abi audited rc", lp_c704_toggle_constant(3, &v), LP_OK);
    ck("c704 abi audited", v, 21);
    ck("c704 abi bad", lp_c704_toggle_constant(99, &v), LP_INVALID_ARGUMENT);
    ck("c704 abi null", lp_c704_toggle_constant(0, nullptr), LP_INVALID_ARGUMENT);
    const char* str = nullptr;
    ck("c704 abi string rc", lp_c704_toggle_string(2, &str), LP_OK);
    cks("c704 abi string val", str, "toggle_selection_semantics_status");
    ck("c704 abi string bad", lp_c704_toggle_string(9, &str), LP_INVALID_ARGUMENT);
    int32_t dd = 0;
    for (int k = 0; k < 4; k++) {
      ck("c704 abi decision rc", lp_c704_toggle_decision(k, &dd), LP_OK);
      ck("c704 abi decision", dd, 1); }
    ck("c704 abi decision bad", lp_c704_toggle_decision(9, &dd), LP_INVALID_ARGUMENT);
    ck("c704 abi plan all", lp_c704_toggle_plan(1,1,1,1,1,1,1,1,1,1,&dd), LP_OK);
    ck("c704 abi plan all val", dd, 1);
    ck("c704 abi plan missing", lp_c704_toggle_plan(1,1,1,1,1,1,1,1,1,0,&dd), LP_OK);
    ck("c704 abi plan missing val", dd, 0);
  }

  {
    namespace rh = linkpoint::rlvadrophost;
    namespace cd = linkpoint::cockpitdrag;
    auto countText705 = [](const std::string& text, const char* needle) {
      int n = 0; size_t pos = 0;
      while ((pos = text.find(needle, pos)) != std::string::npos) { ++n; ++pos; }
      return n; };
    ck("c705 cycle", rh::kCycle, 705);
    ck("c705 decisions", rh::kDecisions, 4);
    ck("c705 gates", rh::kGateCount, 5);
    cks("c705 status object", rh::kStatusObjectName, "rlva_drop_host_status");
    cks("c705 status key", rh::kStatusKey, "shell.cockpit.rlva_drop_host_status");
    cks("c705 gate share", rh::gateKey(4), "drag.rlva.share");
    cks("c705 gate bad", rh::gateKey(9), "drag.rlva.none");
    { linkpoint::rlva::Engine e(true);
      e.processCommand("collar","Collar","@share=n,rez=n,edit=n,addattach=n,addoutfit=n");
      auto r = rh::restrictionsFromEngine(e);
      ck("c705 map rez", r.rezBlocked?1:0, 1);
      ck("c705 map edit", r.editBlocked?1:0, 1);
      ck("c705 map outfit", r.addOutfitBlocked?1:0, 1);
      ck("c705 map attach", r.addAttachBlocked?1:0, 1);
      ck("c705 map share", r.shareBlocked?1:0, 1);
      ck("c705 map count", rh::blockedCount(r), 5);
      ck("c705 map any", rh::anyBlocked(r)?1:0, 1);
      e.enabled = false;
      auto d = rh::restrictionsFromEngine(e);
      ck("c705 disabled allow-all", rh::blockedCount(d), 0);
      ck("c705 disabled equal empty", rh::restrictionsEqual(d, rh::Restrictions{})?1:0, 1); }
    { linkpoint::rlva::Engine e(true);
      auto r = rh::restrictionsFromEngine(e);
      ck("c705 open engine allow-all", rh::blockedCount(r), 0); }
    { linkpoint::rlva::Engine e(true);
      e.processCommand("collar","Collar","@addoutfit:shirt=n");
      ck("c705 layer outfit scoped", e.canAddOutfit("shirt")?1:0, 0);
      ck("c705 layer not blanket", rh::restrictionsFromEngine(e).addOutfitBlocked?1:0, 0); }
    { rh::Host h; linkpoint::rlva::Engine shut(true);
      shut.processCommand("collar","Collar","@share=n");
      rh::Payload p{"id-1", cd::AssetKind::Object, "Chair"};
      ck("c705 share drop rejected", h.onChatDrop(p,shut,true,true,true)==rh::ChatAction::Rejected?1:0, 1);
      ck("c705 share drop no pending", h.pending()?1:0, 0);
      ck("c705 share drop no confirm", h.confirmShown(), 0);
      ck("c705 share drop rejected count", h.rejected(), 1);
      rh::Payload lm{"id-2", cd::AssetKind::Landmark, "Home"};
      ck("c705 landmark under share", h.onChatDrop(lm,shut,true,false,false)==rh::ChatAction::InsertLandmarkLink?1:0, 1);
      ck("c705 landmark count", h.landmarkLinks(), 1); }
    { rh::Host h; linkpoint::rlva::Engine open(true);
      rh::Payload p{"id-1", cd::AssetKind::Object, "Chair"};
      ck("c705 open drop confirm", h.onChatDrop(p,open,true,true,true)==rh::ChatAction::ConfirmShare?1:0, 1);
      ck("c705 pending held", h.pending()?1:0, 1);
      cks("c705 pending id", h.pendingItemId().c_str(), "id-1");
      ck("c705 confirm send", h.confirmShare(open)==rh::ConfirmOutcome::Send?1:0, 1);
      ck("c705 sent count", h.sent(), 1);
      ck("c705 pending cleared", h.pending()?1:0, 0);
      ck("c705 confirm no pending", h.confirmShare(open)==rh::ConfirmOutcome::NoPending?1:0, 1); }
    { rh::Host h; linkpoint::rlva::Engine open(true);
      linkpoint::rlva::Engine shut(true);
      shut.processCommand("collar","Collar","@share=n");
      rh::Payload p{"id-1", cd::AssetKind::Object, "Chair"};
      ck("c705 mid-dialog shown", h.onChatDrop(p,open,true,true,true)==rh::ChatAction::ConfirmShare?1:0, 1);
      ck("c705 mid-dialog refused", h.confirmShare(shut)==rh::ConfirmOutcome::RefusedRestricted?1:0, 1);
      ck("c705 refused count", h.refusedAtConfirm(), 1);
      ck("c705 refused not sent", h.sent(), 0);
      ck("c705 refused pending cleared", h.pending()?1:0, 0);
      ck("c705 refused not rearmed", h.confirmShare(open)==rh::ConfirmOutcome::NoPending?1:0, 1); }
    { rh::Host h; linkpoint::rlva::Engine open(true);
      rh::Payload p{"id-1", cd::AssetKind::Object, "Chair"};
      h.onChatDrop(p,open,true,true,true);
      h.cancelShare();
      ck("c705 cancel clears", h.pending()?1:0, 0);
      h.onChatDrop(p,open,true,true,true);
      h.onSessionBoundary(true,false,false);
      ck("c705 boundary clears", h.pending()?1:0, 0);
      h.onChatDrop(p,open,true,true,true);
      h.onSessionBoundary(false,false,false);
      ck("c705 no boundary keeps", h.pending()?1:0, 1); }
    { rh::Host h; linkpoint::rlva::Engine e(true);
      e.processCommand("collar","Collar","@rez=n,edit=n,addoutfit=n");
      rh::Payload obj{"id-1", cd::AssetKind::Object, "Box"};
      rh::Payload tex{"id-2", cd::AssetKind::Texture, "Tex"};
      rh::Payload wear{"id-3", cd::AssetKind::Wearable, "Shirt"};
      ck("c705 world rez blocked", h.onWorldDrop(obj,e,false)==rh::WorldAction::Rejected?1:0, 1);
      ck("c705 world edit blocked", h.onWorldDrop(tex,e,true)==rh::WorldAction::Rejected?1:0, 1);
      ck("c705 world wear blocked", h.onWorldDrop(wear,e,false)==rh::WorldAction::Rejected?1:0, 1);
      linkpoint::rlva::Engine open(true);
      ck("c705 world rez open", h.onWorldDrop(obj,open,false)==rh::WorldAction::Rez?1:0, 1);
      ck("c705 world wear open", h.onWorldDrop(wear,open,false)==rh::WorldAction::Wear?1:0, 1);
      ck("c705 world count", h.worldDrops(), 2);
      ck("c705 status key in status", h.status().find("shell.cockpit.rlva_drop_host_status")!=std::string::npos?1:0, 1);
      h.teardown();
      ck("c705 teardown counters", h.worldDrops()+h.rejected()+h.sent(), 0); }
    cks("c705 confirm key refused", rh::confirmKey(rh::ConfirmOutcome::RefusedRestricted), "drag.share.refused_restricted");
    ck("c705 ok705", rh::rlvaDropHostOk705()?1:0, 1);
    ck("c705 cmake lists policy", countText705(slurp("CMakeLists.txt"), "RlvaDropHostPolicy.h"), 1);
    ck("c705 stub includes policy", countText705(slurp("tools/linkpoint_base_stub.cpp"), "#include \"linkpoint_linux/RlvaDropHostPolicy.h\""), 1);
    ck("c705 harness includes policy", countText705(slurp("tools/build_manifest_harness.cpp"), "#include \"linkpoint_linux/RlvaDropHostPolicy.h\""), 1);
    ck("c705 doc exists", slurp("docs/C705-RLVA-DROP-HOST-PARAMETERS.md").empty() ? 0 : 1, 1);
    int64_t v = 0;
    ck("c705 abi cycle rc", lp_c705_rlvahost_constant(1, &v), LP_OK);
    ck("c705 abi cycle", v, 705);
    ck("c705 abi gates rc", lp_c705_rlvahost_constant(3, &v), LP_OK);
    ck("c705 abi gates", v, 5);
    ck("c705 abi bad", lp_c705_rlvahost_constant(99, &v), LP_INVALID_ARGUMENT);
    ck("c705 abi null", lp_c705_rlvahost_constant(0, nullptr), LP_INVALID_ARGUMENT);
    const char* str = nullptr;
    ck("c705 abi string rc", lp_c705_rlvahost_string(2, &str), LP_OK);
    cks("c705 abi string val", str, "rlva_drop_host_status");
    ck("c705 abi string bad", lp_c705_rlvahost_string(9, &str), LP_INVALID_ARGUMENT);
    int32_t dd = 0;
    for (int k = 0; k < 4; k++) {
      ck("c705 abi decision rc", lp_c705_rlvahost_decision(k, &dd), LP_OK);
      ck("c705 abi decision", dd, 1); }
    ck("c705 abi decision bad", lp_c705_rlvahost_decision(9, &dd), LP_INVALID_ARGUMENT);
    ck("c705 abi plan all", lp_c705_rlvahost_plan(1,1,1,1,1,1,1,1,1,1,&dd), LP_OK);
    ck("c705 abi plan all val", dd, 1);
    ck("c705 abi plan missing", lp_c705_rlvahost_plan(1,1,1,1,1,1,1,1,1,0,&dd), LP_OK);
    ck("c705 abi plan missing val", dd, 0);
  }

  {
    namespace oi = linkpoint::openthreadim;
    auto countText706 = [](const std::string& text, const char* needle) {
      int n = 0; size_t pos = 0;
      while ((pos = text.find(needle, pos)) != std::string::npos) { ++n; ++pos; }
      return n; };
    ck("c706 cycle", oi::kCycle, 706);
    ck("c706 decisions", oi::kDecisions, 4);
    ck("c706 live px", oi::kLiveRegionPx, 1);
    cks("c706 live object", oi::kLiveRegionObjectName, "im_chat_live_region");
    cks("c706 status object", oi::kStatusObjectName, "open_thread_im_announcer_status");
    cks("c706 status key", oi::kStatusKey, "shell.chat.open_thread_im_announcer_status");
    cks("c706 session key", oi::sessionKey("me", "alice").c_str(), "im:me:alice");
    ck("c706 session blank me", oi::sessionKey("", "alice").empty() ? 1 : 0, 1);
    ck("c706 session blank partner", oi::sessionKey("me", " ").empty() ? 1 : 0, 1);
    ck("c706 session trims", oi::sessionKey(" me ", " alice ") == "im:me:alice" ? 1 : 0, 1);
    std::set<std::string> none;
    oi::Announcer a;
    ck("c706 closed ingest", a.ingest({{1,"","Alice","x",false,false,false,""}}, none, 0) ? 1 : 0, 0);
    ck("c706 open alice", a.open("me", "alice") ? 1 : 0, 1);
    ck("c706 is open", a.isOpen() ? 1 : 0, 1);
    cks("c706 partner", a.partner().c_str(), "alice");
    cks("c706 key", a.key().c_str(), "im:me:alice");
    ck("c706 switches 1", a.switches(), 1);
    ck("c706 baseline silent", a.ingest({{1,"","Alice","old",false,false,false,""}}, none, 0) ? 1 : 0, 0);
    ck("c706 baseline no announcement", a.announcement().empty() ? 1 : 0, 1);
    ck("c706 live absent blank", a.liveRegion().present ? 1 : 0, 0);
    ck("c706 immediate publish", a.ingest({{2,"","Alice","hi",false,false,false,""}}, none, 1000) ? 1 : 0, 1);
    cks("c706 announcement", a.announcement().c_str(), "Incoming from Alice: hi");
    ck("c706 announced 1", a.announced(), 1);
    ck("c706 live present", a.liveRegion().present ? 1 : 0, 1);
    ck("c706 live polite", a.liveRegion().politeness == oi::Politeness::Polite ? 1 : 0, 1);
    ck("c706 live size", a.liveRegion().sizePx, 1);
    ck("c706 live not focusable", a.liveRegion().focusable ? 1 : 0, 0);
    cks("c706 live name", a.liveRegion().objectName.c_str(), "im_chat_live_region");
    cks("c706 live text", a.liveRegion().text.c_str(), "Incoming from Alice: hi");
    ck("c706 burst throttled", a.ingest({{3,"","Alice","again",false,false,false,""}}, none, 1100) ? 1 : 0, 0);
    ck("c706 pending version 1", a.pendingVersion(), 1);
    ck("c706 has pending", a.hasPending() ? 1 : 0, 1);
    ck("c706 remaining delay", a.remainingDelayMs(1100), 1400);
    ck("c706 burst second", a.ingest({{4,"","Alice","more",false,false,false,""}}, none, 1200) ? 1 : 0, 0);
    ck("c706 pending version 2", a.pendingVersion(), 2);
    ck("c706 timer force", a.onTimer(2000) ? 1 : 0, 1);
    cks("c706 coalesced", a.announcement().c_str(), "2 new messages. Latest from Alice: more");
    ck("c706 announced 2", a.announced(), 2);
    ck("c706 pending drained", a.hasPending() ? 1 : 0, 0);
    ck("c706 timer idle", a.onTimer(3000) ? 1 : 0, 0);
    std::set<std::string> muted{"Mallory"};
    ck("c706 muted filtered", a.ingest({{5,"","Mallory","spam",false,false,false,""}}, muted, 2050) ? 1 : 0, 0);
    ck("c706 muted no pending bump", a.pendingVersion(), 2);
    ck("c706 outgoing filtered", a.ingest({{6,"","Me","mine",true,false,false,""}}, none, 2060) ? 1 : 0, 0);
    ck("c706 blank filtered", a.ingest({{7,"","Alice","",false,false,false,""}}, none, 2070) ? 1 : 0, 0);
    ck("c706 queue pending", a.ingest({{8,"","Alice","queued",false,false,false,""}}, none, 2100) ? 1 : 0, 0);
    ck("c706 queued pending", a.hasPending() ? 1 : 0, 1);
    ck("c706 same partner reopen", a.open("me", "alice") ? 1 : 0, 1);
    ck("c706 same partner no switch", a.switches(), 1);
    ck("c706 same partner preserves pending", a.hasPending() ? 1 : 0, 1);
    ck("c706 preserved flush", a.onTimer(6000) ? 1 : 0, 1);
    cks("c706 preserved text", a.announcement().c_str(), "Incoming from Alice: queued");
    ck("c706 switch bob", a.open("me", "bob") ? 1 : 0, 1);
    ck("c706 switches 2", a.switches(), 2);
    ck("c706 switch clears announcement", a.announcement().empty() ? 1 : 0, 1);
    ck("c706 switch live absent", a.liveRegion().present ? 1 : 0, 0);
    ck("c706 bob baseline", a.ingest({{1,"","Bob","scroll",false,false,false,""}}, none, 7000) ? 1 : 0, 0);
    ck("c706 bob baseline silent", a.announcement().empty() ? 1 : 0, 1);
    ck("c706 bob publish", a.ingest({{2,"","Bob","yo",false,false,false,""}}, none, 7100) ? 1 : 0, 1);
    cks("c706 bob text", a.announcement().c_str(), "Incoming from Bob: yo");
    ck("c706 bob queue", a.ingest({{3,"","Bob","wait",false,false,false,""}}, none, 7200) ? 1 : 0, 0);
    ck("c706 dropped before close", a.droppedPending(), 0);
    a.close();
    ck("c706 close drops pending", a.droppedPending(), 1);
    ck("c706 closed", a.isOpen() ? 1 : 0, 0);
    ck("c706 close clears announcement", a.announcement().empty() ? 1 : 0, 1);
    ck("c706 conference refused", a.open("me", "conf", oi::ThreadKind::Conference) ? 1 : 0, 0);
    ck("c706 conference counted", a.conferenceRefused(), 1);
    ck("c706 blank partner refused", a.open("me", "") ? 1 : 0, 0);
    ck("c706 status key in status", a.status().find("shell.chat.open_thread_im_announcer_status") != std::string::npos ? 1 : 0, 1);
    ck("c706 ok706", oi::openThreadImOk706() ? 1 : 0, 1);
    { oi::Consumer c;
      ck("c706 consumer open", c.announcer().open("me", "alice") ? 1 : 0, 1);
      c.teardown();
      ck("c706 consumer teardown", c.announcer().isOpen() ? 1 : 0, 0);
      ck("c706 consumer counters reset", c.announcer().switches() + c.announcer().announced(), 0); }
    ck("c706 cmake lists policy", countText706(slurp("CMakeLists.txt"), "OpenThreadImAnnouncerPolicy.h"), 1);
    ck("c706 stub includes policy", countText706(slurp("tools/linkpoint_base_stub.cpp"), "#include \"linkpoint_linux/OpenThreadImAnnouncerPolicy.h\""), 1);
    ck("c706 harness includes policy", countText706(slurp("tools/build_manifest_harness.cpp"), "#include \"linkpoint_linux/OpenThreadImAnnouncerPolicy.h\""), 1);
    ck("c706 doc exists", slurp("docs/C706-OPEN-THREAD-IM-ANNOUNCER-PARAMETERS.md").empty() ? 0 : 1, 1);
    int64_t v = 0;
    ck("c706 abi cycle rc", lp_c706_imannouncer_constant(1, &v), LP_OK);
    ck("c706 abi cycle", v, 706);
    ck("c706 abi decisions rc", lp_c706_imannouncer_constant(2, &v), LP_OK);
    ck("c706 abi decisions", v, 4);
    ck("c706 abi bad", lp_c706_imannouncer_constant(99, &v), LP_INVALID_ARGUMENT);
    ck("c706 abi null", lp_c706_imannouncer_constant(0, nullptr), LP_INVALID_ARGUMENT);
    const char* str = nullptr;
    ck("c706 abi string rc", lp_c706_imannouncer_string(2, &str), LP_OK);
    cks("c706 abi string val", str, "open_thread_im_announcer_status");
    ck("c706 abi string bad", lp_c706_imannouncer_string(9, &str), LP_INVALID_ARGUMENT);
    int32_t dd = 0;
    for (int k = 0; k < 4; k++) {
      ck("c706 abi decision rc", lp_c706_imannouncer_decision(k, &dd), LP_OK);
      ck("c706 abi decision", dd, 1); }
    ck("c706 abi decision bad", lp_c706_imannouncer_decision(9, &dd), LP_INVALID_ARGUMENT);
    ck("c706 abi plan all", lp_c706_imannouncer_plan(1,1,1,1,1,1,1,1,1,1,&dd), LP_OK);
    ck("c706 abi plan all val", dd, 1);
    ck("c706 abi plan missing", lp_c706_imannouncer_plan(1,1,1,1,1,1,1,1,1,0,&dd), LP_OK);
    ck("c706 abi plan missing val", dd, 0);
  }


  {
    namespace isw = linkpoint::inthreadswitcher;
    auto countText707 = [](const std::string& text, const char* needle) {
      int n = 0; size_t pos = 0;
      while ((pos = text.find(needle, pos)) != std::string::npos) { ++n; ++pos; }
      return n; };
    ck("c707 cycle", isw::kCycle, 707);
    ck("c707 decisions", isw::kDecisions, 4);
    ck("c707 max inline", isw::kMaxInline, 6);
    cks("c707 strip object", isw::kStripObjectName, "im_thread_switcher_strip");
    cks("c707 status object", isw::kStatusObjectName, "in_thread_im_switcher_status");
    cks("c707 status key", isw::kStatusKey, "shell.chat.in_thread_im_switcher_status");
    // Android visibility vectors verbatim
    ck("c707 lone in-thread hidden", isw::stripVisible(1,true,true)?1:0, 0);
    ck("c707 in-thread chips-off shown", isw::stripVisible(2,true,false)?1:0, 1);
    ck("c707 list chips-on shown", isw::stripVisible(1,false,true)?1:0, 1);
    ck("c707 list chips-off hidden", isw::stripVisible(3,false,false)?1:0, 0);
    ck("c707 empty hidden", isw::stripVisible(0,false,true)?1:0, 0);
    ck("c707 empty in-thread hidden", isw::stripVisible(0,true,true)?1:0, 0);
    ck("c707 negative hidden", isw::stripVisible(-2,true,true)?1:0, 0);
    ck("c707 many in-thread shown", isw::stripVisible(9,true,false)?1:0, 1);
    ck("c707 inThread conf", isw::inThread("c1","")?1:0, 1);
    ck("c707 inThread peer", isw::inThread("","p1")?1:0, 1);
    ck("c707 inThread none", isw::inThread("","")?1:0, 0);
    ck("c707 inThread blank", isw::inThread(" "," ")?1:0, 0);
    // Android active-index vectors verbatim
    std::vector<std::string> conf{"confA","confB"}, peers{"peerA","peerB"};
    ck("c707 active peerB", isw::activeIndex(conf,peers,"","peerB").value_or(-1), 3);
    ck("c707 active confB", isw::activeIndex(conf,peers,"confB","").value_or(-1), 1);
    ck("c707 active none", isw::activeIndex(conf,peers,"","").has_value()?1:0, 0);
    ck("c707 active missing conf no fallback", isw::activeIndex(conf,peers,"zzz","peerA").has_value()?1:0, 0);
    ck("c707 active conf precedence", isw::activeIndex(conf,peers,"confA","peerB").value_or(-1), 0);
    ck("c707 active missing peer", isw::activeIndex(conf,peers,"","zzz").has_value()?1:0, 0);
    ck("c707 active blank conf falls to peer", isw::activeIndex(conf,peers," ","peerA").value_or(-1), 2);
    std::vector<std::string> dup{"x","x"};
    ck("c707 active first duplicate", isw::activeIndex(dup,peers,"x","").value_or(-1), 0);
    std::vector<std::string> blankE{"","b"};
    ck("c707 blank entry never matches", isw::activeIndex(blankE,peers,"","").has_value()?1:0, 0);
    ck("c707 active trims", isw::activeIndex(conf,peers," confB ","").value_or(-1), 1);
    // Strip plan: 2 conf + 6 threads, open last thread past cap
    std::vector<isw::Entry> entries{
      {"confA","Conf A",isw::EntryKind::Conference,false},
      {"confB","Conf B",isw::EntryKind::Conference,true},
      {"peerA","Alice",isw::EntryKind::Thread,false},
      {"peerB","Bob",isw::EntryKind::Thread,true},
      {"peerC","Carol",isw::EntryKind::Thread,false},
      {"peerD","Dave",isw::EntryKind::Thread,false},
      {"peerE","Erin",isw::EntryKind::Thread,false},
      {"peerF","Frank",isw::EntryKind::Thread,false}};
    auto plan = isw::planStrip(entries,"","peerF",false);
    ck("c707 plan visible chips-off in-thread", plan.visible?1:0, 1);
    ck("c707 plan inThread", plan.inThread?1:0, 1);
    ck("c707 plan active", plan.active.value_or(-1), 7);
    ck("c707 plan inline count", (long long)plan.inlineChips.size(), 6);
    ck("c707 plan overflow count", (long long)plan.overflowChips.size(), 2);
    ck("c707 plan overflow trigger", plan.overflowTrigger?1:0, 1);
    cks("c707 plan object", plan.objectName.c_str(), "im_thread_switcher_strip");
    ck("c707 active pinned inline last", plan.inlineChips.back().index, 7);
    ck("c707 active selected", plan.inlineChips.back().selected?1:0, 1);
    ck("c707 active role tab", plan.inlineChips.back().role==isw::ChipRole::Tab?1:0, 1);
    int selCount=0; for(auto&c:plan.inlineChips) if(c.selected) ++selCount;
    for(auto&c:plan.overflowChips) if(c.selected) ++selCount;
    ck("c707 exactly one selected", selCount, 1);
    ck("c707 overflow first index", plan.overflowChips[0].index, 5);
    ck("c707 overflow second index", plan.overflowChips[1].index, 6);
    ck("c707 overflow not inline flag", plan.overflowChips[0].inlineChip?1:0, 0);
    // pending TP: thread Bob labelled+accent, conference Conf B neither
    const isw::Chip* bob=nullptr; const isw::Chip* confB=nullptr;
    for(auto&c:plan.inlineChips){ if(c.id=="peerB") bob=&c; if(c.id=="confB") confB=&c; }
    ck("c707 bob chip present", bob?1:0, 1);
    ck("c707 bob tp accent", bob&&bob->accentPendingTp?1:0, 1);
    ck("c707 bob tp label", bob&&bob->label.find("TP")!=std::string::npos?1:0, 1);
    ck("c707 conf tp ignored accent", confB&&confB->accentPendingTp?1:0, 0);
    cks("c707 conf label plain", confB?confB->label.c_str():"", "Conf B");
    // list plan: chips on, nothing selected, no active
    auto list = isw::planStrip(entries,"","",true);
    ck("c707 list visible", list.visible?1:0, 1);
    ck("c707 list not inThread", list.inThread?1:0, 0);
    ck("c707 list no active", list.active.has_value()?1:0, 0);
    int listSel=0; for(auto&c:list.inlineChips) if(c.selected) ++listSel;
    ck("c707 list none selected", listSel, 0);
    ck("c707 list inline first six", list.inlineChips.back().index, 5);
    auto listOff = isw::planStrip(entries,"","",false);
    ck("c707 list chips-off hidden", listOff.visible?1:0, 0);
    ck("c707 hidden plan empty", (long long)listOff.inlineChips.size(), 0);
    // lone open thread hides even chips-on
    std::vector<isw::Entry> lone{{"peerA","Alice",isw::EntryKind::Thread,false}};
    auto lonePlan = isw::planStrip(lone,"","peerA",true);
    ck("c707 lone plan hidden", lonePlan.visible?1:0, 0);
    ck("c707 lone active reported", lonePlan.active.value_or(-1), 0);
    // open conference selected, peer not
    auto confPlan = isw::planStrip(entries,"confA","peerA",false);
    ck("c707 conf plan active", confPlan.active.value_or(-1), 0);
    ck("c707 conf selected", confPlan.inlineChips[0].selected?1:0, 1);
    int confSel=0; for(auto&c:confPlan.inlineChips) if(c.selected) ++confSel;
    ck("c707 conf exactly one selected", confSel, 1);
    // routing
    auto r1 = isw::routeFor(entries[0]);
    ck("c707 route conf", r1&&r1->openConferenceId=="confA"&&r1->openPeerId.empty()?1:0, 1);
    auto r2 = isw::routeFor(entries[2]);
    ck("c707 route peer", r2&&r2->openPeerId=="peerA"&&r2->openConferenceId.empty()?1:0, 1);
    ck("c707 route blank refused", isw::routeFor({"","x",isw::EntryKind::Thread,false}).has_value()?1:0, 0);
    // consumer
    isw::Consumer cons;
    auto cp = cons.update(entries,"","peerF",false);
    ck("c707 consumer shown", cons.shown(), 1);
    ck("c707 consumer shown in-thread", cons.shownInThread(), 1);
    ck("c707 consumer overflow shown", cons.overflowShown(), 1);
    ck("c707 consumer updates", cons.updates(), 1);
    cks("c707 consumer open peer", cons.openPeerId().c_str(), "peerF");
    auto cr = cons.choose(entries[0]);
    ck("c707 consumer route conf", cr&&cons.openConferenceId()=="confA"&&cons.openPeerId().empty()?1:0, 1);
    ck("c707 consumer routes", cons.routes(), 1);
    ck("c707 consumer blank refused", cons.choose({"","x",isw::EntryKind::Thread,false}).has_value()?1:0, 0);
    ck("c707 consumer refused counted", cons.refusedRoutes(), 1);
    ck("c707 consumer status key", cons.status().find("shell.chat.in_thread_im_switcher_status")!=std::string::npos?1:0, 1);
    cons.teardown();
    ck("c707 teardown clears identity", cons.openConferenceId().empty()&&cons.openPeerId().empty()?1:0, 1);
    ck("c707 teardown counters", cons.updates()+cons.shown()+cons.routes(), 0);
    ck("c707 ok707", isw::inThreadSwitcherOk707()?1:0, 1);
    ck("c707 cmake lists policy", countText707(slurp("CMakeLists.txt"), "InThreadImSwitcherPolicy.h"), 1);
    ck("c707 stub includes policy", countText707(slurp("tools/linkpoint_base_stub.cpp"), "#include \"linkpoint_linux/InThreadImSwitcherPolicy.h\""), 1);
    ck("c707 harness includes policy", countText707(slurp("tools/build_manifest_harness.cpp"), "#include \"linkpoint_linux/InThreadImSwitcherPolicy.h\""), 1);
    ck("c707 doc exists", slurp("docs/C707-IN-THREAD-IM-SWITCHER-PARAMETERS.md").empty()?0:1, 1);
    int64_t v = 0;
    ck("c707 abi cycle rc", lp_c707_imswitcher_constant(1,&v), LP_OK);
    ck("c707 abi cycle", v, 707);
    ck("c707 abi decisions rc", lp_c707_imswitcher_constant(2,&v), LP_OK);
    ck("c707 abi decisions", v, 4);
    ck("c707 abi maxinline rc", lp_c707_imswitcher_constant(3,&v), LP_OK);
    ck("c707 abi maxinline", v, 6);
    ck("c707 abi bad", lp_c707_imswitcher_constant(99,&v), LP_INVALID_ARGUMENT);
    ck("c707 abi null", lp_c707_imswitcher_constant(0,nullptr), LP_INVALID_ARGUMENT);
    const char* str = nullptr;
    ck("c707 abi string rc", lp_c707_imswitcher_string(2,&str), LP_OK);
    cks("c707 abi string val", str, "in_thread_im_switcher_status");
    ck("c707 abi string bad", lp_c707_imswitcher_string(9,&str), LP_INVALID_ARGUMENT);
    int32_t dd = 0;
    for (int k = 0; k < 4; k++) {
      ck("c707 abi decision rc", lp_c707_imswitcher_decision(k,&dd), LP_OK);
      ck("c707 abi decision", dd, 1); }
    ck("c707 abi decision bad", lp_c707_imswitcher_decision(9,&dd), LP_INVALID_ARGUMENT);
    ck("c707 abi plan all", lp_c707_imswitcher_plan(1,1,1,1,1,1,1,1,1,1,&dd), LP_OK);
    ck("c707 abi plan all val", dd, 1);
    ck("c707 abi plan missing", lp_c707_imswitcher_plan(1,1,1,1,1,1,1,1,1,0,&dd), LP_OK);
    ck("c707 abi plan missing val", dd, 0);
  }


  {
    namespace ocf = linkpoint::openconference;
    auto countText708 = [](const std::string& text, const char* needle) {
      int n = 0; size_t pos = 0;
      while ((pos = text.find(needle, pos)) != std::string::npos) { ++n; ++pos; }
      return n; };
    ck("c708 cycle", ocf::kCycle, 708);
    ck("c708 decisions", ocf::kDecisions, 4);
    ck("c708 throttle", (long long)ocf::kThrottleMs, 1500);
    ck("c708 live px", ocf::kLiveRegionPx, 1);
    cks("c708 live object", ocf::kLiveRegionObjectName, "conference_chat_live_region");
    cks("c708 status object", ocf::kStatusObjectName, "conference_chat_announcer_status");
    cks("c708 status key", ocf::kStatusKey, "shell.chat.conference_chat_announcer_status");
    // Formats verbatim (Android formatCoalescedConferenceChatAnnouncement)
    std::map<std::string,std::string> titles{{"conf","Weekend Plans"}};
    cks("c708 fmt empty", ocf::formatCoalesced({},titles).c_str(), "");
    cks("c708 fmt single titled",
        ocf::formatCoalesced({{1,"conf","Alice","a","hi",false,0}},titles).c_str(),
        "Incoming in Weekend Plans from Alice: hi");
    cks("c708 fmt single untitled",
        ocf::formatCoalesced({{1,"conf","Alice","a","hi",false,0}},{}).c_str(),
        "Incoming conference message from Alice: hi");
    cks("c708 fmt blank title untitled",
        ocf::formatCoalesced({{1,"conf","Alice","a","hi",false,0}},{{"conf","  "}}).c_str(),
        "Incoming conference message from Alice: hi");
    cks("c708 fmt unknown sender",
        ocf::formatCoalesced({{1,"conf","","a","hi",false,0}},{}).c_str(),
        "Incoming conference message from Unknown: hi");
    cks("c708 fmt coalesced titled",
        ocf::formatCoalesced({{1,"conf","Bob","b","Line 1",false,0},
                              {2,"conf","Bob","b","Line 2",false,0}},titles).c_str(),
        "2 new conference messages. Latest in Weekend Plans from Bob: Line 2");
    cks("c708 fmt coalesced untitled",
        ocf::formatCoalesced({{1,"conf","Bob","b","Line 1",false,0},
                              {2,"conf","Bob","b","Line 2",false,0}},{}).c_str(),
        "2 new conference messages. Latest from Bob: Line 2");
    // Android AccessibleControlsTest conference vectors verbatim
    ocf::Coalescer c(1500);
    std::set<std::string> muted{"spammer"};
    std::vector<ocf::Entry> lines{{100,"conf","History","alice","Earlier conference chat",false,1000}};
    ck("c708 baseline silent", c.ingestConferenceChat(lines,titles)?1:0, 0);
    ck("c708 baseline no flush", c.flush(1000).has_value()?1:0, 0);
    lines.push_back({101,"conf","Me","me","My reply",true,1100});
    lines.push_back({102,"conf","Spammer","spammer","Blocked conference spam",false,1150});
    ck("c708 outgoing+muted ignored", c.ingestConferenceChat(lines,titles,muted)?1:0, 0);
    ck("c708 ignored no flush", c.flush(1200).has_value()?1:0, 0);
    lines.push_back({103,"conf","Alice","alice","Welcome to the conference!",false,2000});
    ck("c708 first incoming added", c.ingestConferenceChat(lines,titles,muted)?1:0, 1);
    cks("c708 first announcement", c.flush(2000).value_or("").c_str(),
        "Incoming in Weekend Plans from Alice: Welcome to the conference!");
    lines.push_back({104,"conf","Bob","bob","Line 1",false,2300});
    lines.push_back({105,"conf","Bob","bob","Line 2",false,2500});
    ck("c708 burst added", c.ingestConferenceChat(lines,titles,muted)?1:0, 1);
    ck("c708 burst pending", (long long)c.pendingCount(), 2);
    ck("c708 burst throttled", c.flush(2600).has_value()?1:0, 0);
    ck("c708 remaining delay", (long long)c.remainingDelayMs(2600), 900);
    cks("c708 burst announcement", c.flush(3500).value_or("").c_str(),
        "2 new conference messages. Latest in Weekend Plans from Bob: Line 2");
    lines.push_back({106,"conf","Alice","alice","Should not replay",false,4000});
    ck("c708 suppress returns false", c.ingestConferenceChat(lines,titles,muted,true)?1:0, 0);
    ck("c708 suppress no flush", c.flush(6000).has_value()?1:0, 0);
    ck("c708 suppress no replay", c.ingestConferenceChat(lines,titles,muted,false)?1:0, 0);
    ck("c708 replay no flush", c.flush(7000).has_value()?1:0, 0);
    // Blank text filtered, mark advances; duplicate id ignored
    ocf::Coalescer c2;
    c2.ingestConferenceChat({{1,"x","A","a","old",false,0}});
    ck("c708 blank filtered", c2.ingestConferenceChat({{1,"x","A","a","old",false,0},{2,"x","A","a","   ",false,0}})?1:0, 0);
    ck("c708 duplicate id ignored", c2.ingestConferenceChat({{2,"x","A","a","real now",false,0}})?1:0, 0);
    ck("c708 next id added", c2.ingestConferenceChat({{3,"x","A","a","real",false,0}})?1:0, 1);
    cks("c708 untitled flush", c2.flush(0).value_or("").c_str(),
        "Incoming conference message from A: real");
    // Per-conference high-water: second conference baselines separately
    ocf::Coalescer c3;
    c3.ingestConferenceChat({{5,"a","A","a","old a",false,0},{9,"b","B","b","old b",false,0}});
    ck("c708 per-conf marks", c3.ingestConferenceChat({{6,"a","A","a","new a",false,0},{9,"b","B","b","old b",false,0}})?1:0, 1);
    ck("c708 per-conf pending one", (long long)c3.pendingCount(), 1);
    // Suppress drops an existing pending burst
    ocf::Coalescer c4;
    c4.ingestConferenceChat({{1,"x","A","a","old",false,0}});
    c4.ingestConferenceChat({{2,"x","A","a","new",false,0}});
    ck("c708 pending before suppress", c4.hasPending()?1:0, 1);
    ck("c708 suppress drops pending", c4.ingestConferenceChat({{3,"x","A","a","more",false,0}},{},{},true)?1:0, 0);
    ck("c708 pending cleared", c4.hasPending()?1:0, 0);
    // Force flush inside throttle (timer path)
    ocf::Coalescer c5;
    c5.ingestConferenceChat({{1,"x","A","a","old",false,0}});
    c5.ingestConferenceChat({{2,"x","A","a","one",false,0}});
    c5.flush(1000);
    c5.ingestConferenceChat({{3,"x","A","a","two",false,0}});
    ck("c708 force flush", c5.flush(1100,true).has_value()?1:0, 1);
    // Announcer identity binding
    ocf::Announcer a;
    std::set<std::string> none;
    ck("c708 blank open refused", a.open("  ")?1:0, 0);
    ck("c708 ingest closed refused", a.ingest({{1,"conf","A","a","x",false,0}},none,0)?1:0, 0);
    ck("c708 open", a.open("conf","Weekend Plans")?1:0, 1);
    ck("c708 switches one", a.switches(), 1);
    a.ingest({{100,"conf","History","alice","Earlier",false,0}},none,0);
    cks("c708 scrollback silent", a.announcement().c_str(), "");
    ck("c708 live region absent blank", a.liveRegion().present?1:0, 0);
    ck("c708 foreign ignored ingest",
       a.ingest({{101,"other","Eve","eve","foreign",false,0}},none,500)?1:0, 0);
    ck("c708 foreign counted", a.foreignIgnored(), 1);
    ck("c708 incoming published",
       a.ingest({{101,"conf","Alice","alice","Welcome!",false,0}},none,2000)?1:0, 1);
    cks("c708 announcement", a.announcement().c_str(),
        "Incoming in Weekend Plans from Alice: Welcome!");
    ck("c708 announced count", a.announced(), 1);
    auto lr = a.liveRegion();
    ck("c708 live present", lr.present?1:0, 1);
    ck("c708 live polite", lr.politeness==ocf::Politeness::Polite?1:0, 1);
    ck("c708 live 1px", lr.sizePx, 1);
    ck("c708 live not focusable", lr.focusable?1:0, 0);
    cks("c708 live object", lr.objectName.c_str(), "conference_chat_live_region");
    cks("c708 live text", lr.text.c_str(), a.announcement().c_str());
    // Burst inside throttle arms timer; onTimer force-flushes
    ck("c708 burst not immediate",
       a.ingest({{102,"conf","Bob","bob","Line 1",false,0},
                 {103,"conf","Bob","bob","Line 2",false,0}},none,2300)?1:0, 0);
    ck("c708 pending version armed", a.pendingVersion(), 1);
    ck("c708 has pending", a.hasPending()?1:0, 1);
    ck("c708 timer flush", a.onTimer(3500)?1:0, 1);
    cks("c708 timer announcement", a.announcement().c_str(),
        "2 new conference messages. Latest in Weekend Plans from Bob: Line 2");
    ck("c708 timer no pending", a.onTimer(3600)?1:0, 0);
    // Same conference preserves + title refresh
    ck("c708 reopen same", a.open("conf","Renamed")?1:0, 1);
    ck("c708 reopen no switch", a.switches(), 1);
    cks("c708 title refreshed", a.title().c_str(), "Renamed");
    cks("c708 announcement preserved", a.announcement().c_str(),
        "2 new conference messages. Latest in Weekend Plans from Bob: Line 2");
    // Switch drops pending + re-baselines
    a.ingest({{104,"conf","Bob","bob","Line 3",false,0}},none,3700);
    ck("c708 pending before switch", a.hasPending()?1:0, 1);
    ck("c708 switch", a.open("other")?1:0, 1);
    ck("c708 switches two", a.switches(), 2);
    ck("c708 dropped pending counted", a.droppedPending(), 1);
    cks("c708 announcement cleared on switch", a.announcement().c_str(), "");
    ck("c708 pending version reset", a.pendingVersion(), 0);
    a.ingest({{1,"other","Bob","bob","scrollback",false,0}},none,4000);
    cks("c708 switch scrollback silent", a.announcement().c_str(), "");
    ck("c708 untitled incoming",
       a.ingest({{2,"other","Bob","bob","hello",false,0}},none,5000)?1:0, 1);
    cks("c708 untitled announcement", a.announcement().c_str(),
        "Incoming conference message from Bob: hello");
    // Muted set through announcer
    ck("c708 muted through announcer",
       a.ingest({{3,"other","Spam","spammer","junk",false,0}},muted,7000)?1:0, 0);
    // Close clears identity
    a.close();
    ck("c708 closed", a.isOpen()?1:0, 0);
    cks("c708 close clears id", a.conferenceId().c_str(), "");
    cks("c708 close clears announcement", a.announcement().c_str(), "");
    // Consumer
    ocf::Consumer cons;
    cons.announcer().open("conf","Plans");
    cons.announcer().ingest({{1,"conf","A","a","old",false,0}},none,0);
    cons.announcer().ingest({{2,"conf","A","a","hi",false,0}},none,1000);
    ck("c708 consumer status key",
       cons.status().find("shell.chat.conference_chat_announcer_status")!=std::string::npos?1:0, 1);
    cons.teardown();
    ck("c708 teardown closed", cons.announcer().isOpen()?1:0, 0);
    ck("c708 teardown counters",
       cons.announcer().announced()+cons.announcer().switches(), 0);
    ck("c708 ok708", ocf::conferenceChatOk708()?1:0, 1);
    ck("c708 cmake lists policy", countText708(slurp("CMakeLists.txt"), "ConferenceChatAnnouncerPolicy.h"), 1);
    ck("c708 stub includes policy", countText708(slurp("tools/linkpoint_base_stub.cpp"), "#include \"linkpoint_linux/ConferenceChatAnnouncerPolicy.h\""), 1);
    ck("c708 harness includes policy", countText708(slurp("tools/build_manifest_harness.cpp"), "#include \"linkpoint_linux/ConferenceChatAnnouncerPolicy.h\""), 1);
    ck("c708 doc exists", slurp("docs/C708-CONFERENCE-CHAT-ANNOUNCER-PARAMETERS.md").empty()?0:1, 1);
    int64_t v = 0;
    ck("c708 abi cycle rc", lp_c708_confannouncer_constant(1,&v), LP_OK);
    ck("c708 abi cycle", v, 708);
    ck("c708 abi decisions rc", lp_c708_confannouncer_constant(2,&v), LP_OK);
    ck("c708 abi decisions", v, 4);
    ck("c708 abi throttle rc", lp_c708_confannouncer_constant(3,&v), LP_OK);
    ck("c708 abi throttle", v, 1500);
    ck("c708 abi bad", lp_c708_confannouncer_constant(99,&v), LP_INVALID_ARGUMENT);
    ck("c708 abi null", lp_c708_confannouncer_constant(0,nullptr), LP_INVALID_ARGUMENT);
    const char* str = nullptr;
    ck("c708 abi string rc", lp_c708_confannouncer_string(2,&str), LP_OK);
    cks("c708 abi string val", str, "conference_chat_announcer_status");
    ck("c708 abi string bad", lp_c708_confannouncer_string(9,&str), LP_INVALID_ARGUMENT);
    int32_t dd = 0;
    for (int k = 0; k < 4; k++) {
      ck("c708 abi decision rc", lp_c708_confannouncer_decision(k,&dd), LP_OK);
      ck("c708 abi decision", dd, 1); }
    ck("c708 abi decision bad", lp_c708_confannouncer_decision(9,&dd), LP_INVALID_ARGUMENT);
    ck("c708 abi plan all", lp_c708_confannouncer_plan(1,1,1,1,1,1,1,1,1,1,&dd), LP_OK);
    ck("c708 abi plan all val", dd, 1);
    ck("c708 abi plan missing", lp_c708_confannouncer_plan(1,1,1,1,1,1,1,1,1,0,&dd), LP_OK);
    ck("c708 abi plan missing val", dd, 0);
  }


  {
    namespace bg = linkpoint::biometricgate;
    auto countText709 = [](const std::string& text, const char* needle) {
      int n = 0; size_t pos = 0;
      while ((pos = text.find(needle, pos)) != std::string::npos) { ++n; ++pos; }
      return n; };
    ck("c709 cycle", bg::kCycle, 709);
    ck("c709 decisions", bg::kDecisions, 4);
    cks("c709 status object", bg::kStatusObjectName, "biometric_dismissal_gate_status");
    cks("c709 status key", bg::kStatusKey, "shell.commerce.biometric_dismissal_gate_status");
    cks("c709 modal object", bg::kModalObjectName, "linden_payment_modal");
    cks("c709 cancel object", bg::kCancelObjectName, "payment_cancel_button");
    cks("c709 back object", bg::kBackObjectName, "payment_back_button");
    cks("c709 blocked key", bg::kBlockedNoticeKey, "commerce_linden_payment_biometric_required_notice");
    cks("c709 processing key", bg::kObjectBuyProcessingKey, "commerce_object_buy_processing");
    // D-C709-1 guard (Android vectors)
    bg::AttemptGuard g;
    ck("c709 guard gen0", (long long)g.generation(), 0);
    ck("c709 guard zero not current", g.isCurrent(0)?1:0, 0);
    auto first = g.begin();
    ck("c709 first current", g.isCurrent(first)?1:0, 1);
    auto second = g.begin();
    ck("c709 superseded dropped", g.isCurrent(first)?1:0, 0);
    ck("c709 second current", g.isCurrent(second)?1:0, 1);
    g.invalidate();
    ck("c709 invalidated flag", g.invalidated()?1:0, 1);
    ck("c709 post-invalidate dropped", g.isCurrent(second)?1:0, 0);
    ck("c709 begin after invalidate dropped", g.isCurrent(g.begin())?1:0, 0);
    g.invalidate();
    ck("c709 double invalidate dropped", g.isCurrent(second)?1:0, 0);
    // D-C709-3 Escape truth table (Android vectors + extras)
    ck("c709 esc back+can", bg::shouldRouteEscapeToDismissHandler(bg::Key::Escape,bg::KeyType::Down,true,true)?1:0, 1);
    ck("c709 esc locked no-back", bg::shouldRouteEscapeToDismissHandler(bg::Key::Escape,bg::KeyType::Down,false,false)?1:0, 1);
    ck("c709 esc no-back can unrouted", bg::shouldRouteEscapeToDismissHandler(bg::Key::Escape,bg::KeyType::Down,false,true)?1:0, 0);
    ck("c709 esc keyup unrouted", bg::shouldRouteEscapeToDismissHandler(bg::Key::Escape,bg::KeyType::Up,false,false)?1:0, 0);
    ck("c709 esc back locked", bg::shouldRouteEscapeToDismissHandler(bg::Key::Escape,bg::KeyType::Down,true,false)?1:0, 1);
    ck("c709 other key unrouted", bg::shouldRouteEscapeToDismissHandler(bg::Key::Other,bg::KeyType::Down,true,false)?1:0, 0);
    ck("c709 other keyup unrouted", bg::shouldRouteEscapeToDismissHandler(bg::Key::Other,bg::KeyType::Up,false,false)?1:0, 0);
    auto lockedProps = bg::dialogProperties(false);
    ck("c709 locked outside", lockedProps.dismissOnClickOutside?1:0, 0);
    ck("c709 locked back", lockedProps.dismissOnBackPress?1:0, 0);
    auto openProps = bg::dialogProperties(true);
    ck("c709 open outside never", openProps.dismissOnClickOutside?1:0, 0);
    ck("c709 open back", openProps.dismissOnBackPress?1:0, 1);
    // Blocked feedback plans
    auto fb = bg::lindenBlockedFeedback(true, 500);
    ck("c709 fb present", fb.present?1:0, 1);
    cks("c709 fb key", fb.messageKey.c_str(), "commerce_linden_payment_biometric_required_notice");
    ck("c709 fb amount", (long long)fb.amountArg, 500);
    ck("c709 fb has amount", fb.hasAmountArg?1:0, 1);
    ck("c709 fb polite", fb.politeLiveRegion?1:0, 1);
    ck("c709 fb no focus theft", fb.focusTheft?1:0, 0);
    cks("c709 fb region", fb.liveRegionObjectName.c_str(), "commerce_confirm_error_live_region");
    ck("c709 fb amount null zero", (long long)bg::lindenBlockedFeedback(true, std::nullopt).amountArg, 0);
    ck("c709 fb absent idle", bg::lindenBlockedFeedback(false, 500).present?1:0, 0);
    auto ob = bg::objectBuyBlockedFeedback(true);
    ck("c709 ob present", ob.present?1:0, 1);
    cks("c709 ob key", ob.messageKey.c_str(), "commerce_object_buy_processing");
    ck("c709 ob no amount", ob.hasAmountArg?1:0, 0);
    ck("c709 ob absent idle", bg::objectBuyBlockedFeedback(false).present?1:0, 0);
    // D-C709-2 modal gate lifecycle
    bg::ModalGate m;
    ck("c709 idle can dismiss", m.canDismiss()?1:0, 1);
    ck("c709 idle back enabled", m.backEnabled()?1:0, 1);
    ck("c709 idle cancel enabled", m.cancelEnabled()?1:0, 1);
    ck("c709 idle confirm enabled", m.confirmEnabled()?1:0, 1);
    auto backdrop = m.attemptDismiss(bg::DismissSource::Backdrop);
    ck("c709 backdrop never", backdrop.dismissed?1:0, 0);
    ck("c709 backdrop not blocked", backdrop.blocked?1:0, 0);
    m.setEffectiveAmount(500);
    auto attempt = m.beginAuth();
    ck("c709 authenticating", m.authenticating()?1:0, 1);
    ck("c709 locked canDismiss", m.canDismiss()?1:0, 0);
    ck("c709 locked back disabled", m.backEnabled()?1:0, 0);
    ck("c709 locked cancel disabled", m.cancelEnabled()?1:0, 0);
    ck("c709 locked confirm disabled", m.confirmEnabled()?1:0, 0);
    ck("c709 locked props back", m.properties().dismissOnBackPress?1:0, 0);
    ck("c709 route escape locked", m.routeEscape(bg::Key::Escape,bg::KeyType::Down,false)?1:0, 1);
    auto escBlocked = m.attemptDismiss(bg::DismissSource::Escape);
    ck("c709 escape blocked", escBlocked.blocked?1:0, 1);
    ck("c709 escape not dismissed", escBlocked.dismissed?1:0, 0);
    ck("c709 escape routed", escBlocked.routedToHandler?1:0, 1);
    cks("c709 escape reason", escBlocked.reason.c_str(), "biometric-authenticating");
    ck("c709 escape fb amount", (long long)escBlocked.feedback.amountArg, 500);
    auto closeBlocked = m.attemptDismiss(bg::DismissSource::CloseButton);
    ck("c709 close blocked", closeBlocked.blocked?1:0, 1);
    auto backBlocked = m.attemptDismiss(bg::DismissSource::BackButton);
    ck("c709 back blocked", backBlocked.blocked?1:0, 1);
    auto cancelBlocked = m.attemptDismiss(bg::DismissSource::CancelButton);
    ck("c709 cancel blocked", cancelBlocked.blocked?1:0, 1);
    ck("c709 blocked counter", m.blocked(), 4);
    ck("c709 still authenticating", m.authenticating()?1:0, 1);
    auto stale = m.onAuthResult(attempt - 1, bg::AuthResult::Succeeded);
    ck("c709 stale dropped", stale.droppedStale?1:0, 1);
    ck("c709 stale no transmit", stale.transmit?1:0, 0);
    ck("c709 stale keeps flag", m.authenticating()?1:0, 1);
    auto okCb = m.onAuthResult(attempt, bg::AuthResult::Succeeded);
    ck("c709 current cb", okCb.current?1:0, 1);
    ck("c709 success transmits", okCb.transmit?1:0, 1);
    ck("c709 flag cleared", m.authenticating()?1:0, 0);
    ck("c709 transmitted counter", m.transmitted(), 1);
    ck("c709 unlocked after cb", m.canDismiss()?1:0, 1);
    auto dismissed = m.attemptDismiss(bg::DismissSource::Escape);
    ck("c709 dismiss after auth", dismissed.dismissed?1:0, 1);
    ck("c709 dismissed flag", m.dismissed()?1:0, 1);
    // Cancelled / failed / not-available
    bg::ModalGate mc; auto ac = mc.beginAuth();
    auto canc = mc.onAuthResult(ac, bg::AuthResult::Cancelled);
    ck("c709 cancelled no transmit", canc.transmit?1:0, 0);
    cks("c709 cancelled key", canc.errorKey.c_str(), "commerce_linden_payment_biometric_cancelled");
    ck("c709 cancelled counter", mc.cancelled(), 1);
    ck("c709 cancelled unlocks", mc.canDismiss()?1:0, 1);
    bg::ModalGate mf; auto af = mf.beginAuth();
    auto fail = mf.onAuthResult(af, bg::AuthResult::Failed, "no match");
    cks("c709 failed key", fail.errorKey.c_str(), "commerce_linden_payment_biometric_failed");
    cks("c709 failed detail", fail.errorDetail.c_str(), "no match");
    ck("c709 failed counter", mf.failed(), 1);
    bg::ModalGate mn; auto an = mn.beginAuth();
    ck("c709 not-available transmits", mn.onAuthResult(an, bg::AuthResult::NotAvailable).transmit?1:0, 1);
    // Superseded prompt + post-disposal success dropped
    bg::ModalGate ms; auto a1 = ms.beginAuth(); auto a2 = ms.beginAuth();
    ck("c709 superseded cb dropped", ms.onAuthResult(a1, bg::AuthResult::Succeeded).droppedStale?1:0, 1);
    ck("c709 superseding cb transmits", ms.onAuthResult(a2, bg::AuthResult::Succeeded).transmit?1:0, 1);
    bg::ModalGate md; auto ad = md.beginAuth(); md.dispose();
    auto late = md.onAuthResult(ad, bg::AuthResult::Succeeded);
    ck("c709 post-dispose dropped", late.droppedStale?1:0, 1);
    ck("c709 post-dispose no transmit", late.transmit?1:0, 0);
    ck("c709 stale counter", md.staleDropped(), 1);
    bg::ModalGate mx; auto ax = mx.beginAuth(); mx.dismiss();
    ck("c709 post-dismiss dropped", mx.onAuthResult(ax, bg::AuthResult::Succeeded).droppedStale?1:0, 1);
    // Submitting composition (c701) + ObjectBuy feedback
    bg::ModalGate msub; msub.setSubmitting(true);
    ck("c709 submitting locked", msub.canDismiss()?1:0, 0);
    auto subBlocked = msub.attemptDismiss(bg::DismissSource::Escape);
    cks("c709 submitting reason", subBlocked.reason.c_str(), "submission-in-flight");
    cks("c709 submitting fb key", subBlocked.feedback.messageKey.c_str(), "commerce_object_buy_processing");
    // Consumer / status / teardown
    bg::Consumer cons;
    cons.gate().setEffectiveAmount(10);
    cons.gate().beginAuth();
    cons.gate().attemptDismiss(bg::DismissSource::Escape);
    ck("c709 consumer status key", cons.status().find("shell.commerce.biometric_dismissal_gate_status")!=std::string::npos?1:0, 1);
    cons.teardown();
    ck("c709 teardown counters", cons.gate().blocked()+cons.gate().transmitted()+cons.gate().staleDropped(), 0);
    ck("c709 teardown idle", cons.gate().authenticating()?1:0, 0);
    ck("c709 ok709", bg::biometricGateOk709()?1:0, 1);
    ck("c709 cmake lists policy", countText709(slurp("CMakeLists.txt"), "BiometricDismissalGatePolicy.h"), 1);
    ck("c709 stub includes policy", countText709(slurp("tools/linkpoint_base_stub.cpp"), "#include \"linkpoint_linux/BiometricDismissalGatePolicy.h\""), 1);
    ck("c709 harness includes policy", countText709(slurp("tools/build_manifest_harness.cpp"), "#include \"linkpoint_linux/BiometricDismissalGatePolicy.h\""), 1);
    ck("c709 doc exists", slurp("docs/C709-BIOMETRIC-DISMISSAL-GATE-PARAMETERS.md").empty()?0:1, 1);
    int64_t v = 0;
    ck("c709 abi cycle rc", lp_c709_biogate_constant(1,&v), LP_OK);
    ck("c709 abi cycle", v, 709);
    ck("c709 abi decisions rc", lp_c709_biogate_constant(2,&v), LP_OK);
    ck("c709 abi decisions", v, 4);
    ck("c709 abi bad", lp_c709_biogate_constant(99,&v), LP_INVALID_ARGUMENT);
    ck("c709 abi null", lp_c709_biogate_constant(0,nullptr), LP_INVALID_ARGUMENT);
    const char* str = nullptr;
    ck("c709 abi string rc", lp_c709_biogate_string(2,&str), LP_OK);
    cks("c709 abi string val", str, "biometric_dismissal_gate_status");
    ck("c709 abi string bad", lp_c709_biogate_string(9,&str), LP_INVALID_ARGUMENT);
    int32_t dd = 0;
    for (int k = 0; k < 4; k++) {
      ck("c709 abi decision rc", lp_c709_biogate_decision(k,&dd), LP_OK);
      ck("c709 abi decision", dd, 1); }
    ck("c709 abi decision bad", lp_c709_biogate_decision(9,&dd), LP_INVALID_ARGUMENT);
    ck("c709 abi plan all", lp_c709_biogate_plan(1,1,1,1,1,1,1,1,1,1,&dd), LP_OK);
    ck("c709 abi plan all val", dd, 1);
    ck("c709 abi plan missing", lp_c709_biogate_plan(1,1,1,1,1,1,1,1,1,0,&dd), LP_OK);
    ck("c709 abi plan missing val", dd, 0);
  }

  {
    namespace kb = linkpoint::kickedbanner;
    auto countText710 = [](const std::string& text, const char* needle) {
      int n = 0; size_t pos = 0;
      while ((pos = text.find(needle, pos)) != std::string::npos) { ++n; ++pos; }
      return n; };
    ck("c710 cycle", kb::kCycle, 710);
    ck("c710 decisions", kb::kDecisions, 4);
    cks("c710 status object", kb::kStatusObjectName, "kicked_disconnect_banner_status");
    cks("c710 status key", kb::kStatusKey, "shell.login.kicked_disconnect_banner_status");
    cks("c710 banner object", kb::kBannerObjectName, "login_disconnect_banner");
    cks("c710 ack object", kb::kAcknowledgeObjectName, "login_disconnect_acknowledge");
    cks("c710 kicked title", kb::kKickedTitleKey, "login_disconnect_kicked_title");
    cks("c710 title", kb::kTitleKey, "login_disconnect_title");
    cks("c710 ack key", kb::kAcknowledgeKey, "login_disconnect_acknowledge");
    ck("c710 min target", kb::kMinTargetPx, 48);
    // D-C710-1 Android vectors verbatim
    auto kicked = kb::disconnectBannerActions(true, true);
    ck("c710 kicked no reconnect", kicked.showReconnect?1:0, 0);
    ck("c710 kicked no dismiss", kicked.showDismiss?1:0, 0);
    ck("c710 kicked ack", kicked.showAcknowledge?1:0, 1);
    ck("c710 kicked no chat", kicked.showViewChat?1:0, 0);
    auto kickedNoChat = kb::disconnectBannerActions(true, false);
    ck("c710 kicked nochat ack", kickedNoChat.showAcknowledge?1:0, 1);
    ck("c710 kicked nochat no chat", kickedNoChat.showViewChat?1:0, 0);
    auto dropped = kb::disconnectBannerActions(false, true);
    ck("c710 dropped reconnect", dropped.showReconnect?1:0, 1);
    ck("c710 dropped dismiss", dropped.showDismiss?1:0, 1);
    ck("c710 dropped no ack", dropped.showAcknowledge?1:0, 0);
    ck("c710 dropped chat", dropped.showViewChat?1:0, 1);
    ck("c710 dropped nochat", kb::disconnectBannerActions(false,false).showViewChat?1:0, 0);
    ck("c710 notice default not kicked", kb::Notice{}.kicked?1:0, 0);
    kb::Notice kn; kn.reason = "x"; kn.kicked = true;
    ck("c710 notice kicked", kn.kicked?1:0, 1);
    cks("c710 title kicked", kb::titleKey(true), "login_disconnect_kicked_title");
    cks("c710 title dropped", kb::titleKey(false), "login_disconnect_title");
    // D-C710-2 canReconnect composition
    kb::LoginFormState ready; ready.name = "Resident";
    ready.passwordPresent = true; ready.tosAccepted = true;
    ck("c710 can reconnect dropped", kb::canReconnect(dropped, ready)?1:0, 1);
    ck("c710 can reconnect kicked never", kb::canReconnect(kicked, ready)?1:0, 0);
    auto working = ready; working.working = true;
    ck("c710 working blocks", kb::canReconnect(dropped, working)?1:0, 0);
    auto blank = ready; blank.name = "  ";
    ck("c710 blank name blocks", kb::canReconnect(dropped, blank)?1:0, 0);
    auto empty = ready; empty.name = "";
    ck("c710 empty name blocks", kb::canReconnect(dropped, empty)?1:0, 0);
    auto nopw = ready; nopw.passwordPresent = false;
    ck("c710 no password blocks", kb::canReconnect(dropped, nopw)?1:0, 0);
    auto optpw = nopw; optpw.passwordOptional = true;
    ck("c710 optional password ok", kb::canReconnect(dropped, optpw)?1:0, 1);
    auto notos = ready; notos.tosAccepted = false;
    ck("c710 no tos blocks", kb::canReconnect(dropped, notos)?1:0, 0);
    cks("c710 label region", kb::reconnectLabelKey("Agni"), "login_reconnect_region");
    cks("c710 label generic", kb::reconnectLabelKey(""), "login_reconnect_generic");
    cks("c710 label blank generic", kb::reconnectLabelKey(" "), "login_reconnect_generic");
    ck("c710 isBlank spaces", kb::isBlank(" \t\n")?1:0, 1);
    ck("c710 isBlank text", kb::isBlank(" x ")?1:0, 0);
    // D-C710-3 routing
    auto ackOut = kb::routeGesture(kicked, kb::BannerGesture::AcknowledgeButton, false);
    ck("c710 ack dismisses", ackOut.dismissNotice?1:0, 1);
    ck("c710 ack no reconnect", ackOut.reconnect?1:0, 0);
    ck("c710 ack no chat", ackOut.openRetainedChat?1:0, 0);
    ck("c710 ack not refused", ackOut.refused?1:0, 0);
    cks("c710 ack reason", ackOut.reason.c_str(), "acknowledged");
    ck("c710 enter ack", kb::routeGesture(kicked, kb::BannerGesture::EnterKey, false).dismissNotice?1:0, 1);
    ck("c710 enter dropped refused", kb::routeGesture(dropped, kb::BannerGesture::EnterKey, true).refused?1:0, 1);
    auto escK = kb::routeGesture(kicked, kb::BannerGesture::EscapeKey, false);
    ck("c710 escape kicked refused", escK.refused?1:0, 1);
    ck("c710 escape kicked no dismiss", escK.dismissNotice?1:0, 0);
    cks("c710 escape kicked reason", escK.reason.c_str(), "acknowledge-only");
    ck("c710 dismiss kicked refused", kb::routeGesture(kicked, kb::BannerGesture::DismissButton, false).refused?1:0, 1);
    ck("c710 reconnect kicked refused", kb::routeGesture(kicked, kb::BannerGesture::ReconnectButton, true).refused?1:0, 1);
    ck("c710 viewchat kicked refused", kb::routeGesture(kicked, kb::BannerGesture::ViewChatButton, false).refused?1:0, 1);
    ck("c710 escape dropped dismisses", kb::routeGesture(dropped, kb::BannerGesture::EscapeKey, true).dismissNotice?1:0, 1);
    ck("c710 dismiss dropped", kb::routeGesture(dropped, kb::BannerGesture::DismissButton, true).dismissNotice?1:0, 1);
    ck("c710 reconnect dropped", kb::routeGesture(dropped, kb::BannerGesture::ReconnectButton, true).reconnect?1:0, 1);
    auto recDis = kb::routeGesture(dropped, kb::BannerGesture::ReconnectButton, false);
    ck("c710 reconnect disabled refused", recDis.refused?1:0, 1);
    cks("c710 reconnect disabled reason", recDis.reason.c_str(), "reconnect-disabled");
    ck("c710 viewchat dropped", kb::routeGesture(dropped, kb::BannerGesture::ViewChatButton, true).openRetainedChat?1:0, 1);
    ck("c710 ack dropped refused", kb::routeGesture(dropped, kb::BannerGesture::AcknowledgeButton, true).refused?1:0, 1);
    auto fpK = kb::focusPlan(kicked);
    ck("c710 focus ack", fpK.focusAcknowledge?1:0, 1);
    ck("c710 focus not banner kicked", fpK.focusBanner?1:0, 0);
    ck("c710 ack full width", fpK.acknowledgeFullWidth?1:0, 1);
    ck("c710 focus target", fpK.minTargetPx, 48);
    auto fpD = kb::focusPlan(dropped);
    ck("c710 focus banner dropped", fpD.focusBanner?1:0, 1);
    ck("c710 no ack focus dropped", fpD.focusAcknowledge?1:0, 0);
    // D-C710-4 consumer lifecycle
    kb::Consumer c;
    ck("c710 hidden initially", c.visible()?1:0, 0);
    ck("c710 hidden gesture refused", c.gesture(kb::BannerGesture::AcknowledgeButton, ready).refused?1:0, 1);
    c.show(kb::Notice{"Kicked by estate", "Region", 5, true}, true);
    ck("c710 visible", c.visible()?1:0, 1);
    ck("c710 shown counter", c.shown(), 1);
    ck("c710 kicked shown", c.kickedShown(), 1);
    ck("c710 consumer actions ack", c.actions().showAcknowledge?1:0, 1);
    ck("c710 consumer escape refused", c.gesture(kb::BannerGesture::EscapeKey, ready).refused?1:0, 1);
    ck("c710 still visible after escape", c.visible()?1:0, 1);
    ck("c710 consumer reconnect refused", c.gesture(kb::BannerGesture::ReconnectButton, ready).refused?1:0, 1);
    ck("c710 refused counter", c.refused(), 2);
    ck("c710 ack outcome", c.gesture(kb::BannerGesture::AcknowledgeButton, ready).dismissNotice?1:0, 1);
    ck("c710 hidden after ack", c.visible()?1:0, 0);
    ck("c710 acknowledged counter", c.acknowledged(), 1);
    ck("c710 dismissed counter zero", c.dismissed(), 0);
    ck("c710 status key present", c.status().find("shell.login.kicked_disconnect_banner_status")!=std::string::npos?1:0, 1);
    kb::Consumer c2;
    c2.show(kb::Notice{"Dropped", "", 6, false}, true);
    ck("c710 dropped kickedShown zero", c2.kickedShown(), 0);
    ck("c710 view chat opens", c2.gesture(kb::BannerGesture::ViewChatButton, ready).openRetainedChat?1:0, 1);
    ck("c710 chat counter", c2.chatOpens(), 1);
    ck("c710 still visible after chat", c2.visible()?1:0, 1);
    ck("c710 reconnect outcome", c2.gesture(kb::BannerGesture::ReconnectButton, ready).reconnect?1:0, 1);
    ck("c710 reconnect counter", c2.reconnects(), 1);
    ck("c710 escape dismisses dropped", c2.gesture(kb::BannerGesture::EscapeKey, ready).dismissNotice?1:0, 1);
    ck("c710 dismissed counter", c2.dismissed(), 1);
    c2.teardown();
    ck("c710 teardown counters", c2.shown()+c2.dismissed()+c2.reconnects()+c2.chatOpens()+c2.refused(), 0);
    ck("c710 teardown hidden", c2.visible()?1:0, 0);
    ck("c710 teardown notice reset", c2.notice().kicked?1:0, 0);
    ck("c710 ok710", kb::kickedBannerOk710()?1:0, 1);
    ck("c710 cmake lists policy", countText710(slurp("CMakeLists.txt"), "KickedDisconnectBannerPolicy.h"), 1);
    ck("c710 stub includes policy", countText710(slurp("tools/linkpoint_base_stub.cpp"), "#include \"linkpoint_linux/KickedDisconnectBannerPolicy.h\""), 1);
    ck("c710 harness includes policy", countText710(slurp("tools/build_manifest_harness.cpp"), "#include \"linkpoint_linux/KickedDisconnectBannerPolicy.h\""), 1);
    ck("c710 doc exists", slurp("docs/C710-KICKED-DISCONNECT-BANNER-PARAMETERS.md").empty()?0:1, 1);
    int64_t v = 0;
    ck("c710 abi cycle rc", lp_c710_kickbanner_constant(1,&v), LP_OK);
    ck("c710 abi cycle", v, 710);
    ck("c710 abi decisions rc", lp_c710_kickbanner_constant(2,&v), LP_OK);
    ck("c710 abi decisions", v, 4);
    ck("c710 abi target rc", lp_c710_kickbanner_constant(3,&v), LP_OK);
    ck("c710 abi target", v, 48);
    ck("c710 abi bad", lp_c710_kickbanner_constant(99,&v), LP_INVALID_ARGUMENT);
    ck("c710 abi null", lp_c710_kickbanner_constant(0,nullptr), LP_INVALID_ARGUMENT);
    const char* str = nullptr;
    ck("c710 abi string rc", lp_c710_kickbanner_string(2,&str), LP_OK);
    cks("c710 abi string val", str, "kicked_disconnect_banner_status");
    ck("c710 abi string bad", lp_c710_kickbanner_string(9,&str), LP_INVALID_ARGUMENT);
    int32_t dd = 0;
    for (int k = 0; k < 4; k++) {
      ck("c710 abi decision rc", lp_c710_kickbanner_decision(k,&dd), LP_OK);
      ck("c710 abi decision", dd, 1); }
    ck("c710 abi decision bad", lp_c710_kickbanner_decision(9,&dd), LP_INVALID_ARGUMENT);
    ck("c710 abi plan all", lp_c710_kickbanner_plan(1,1,1,1,1,1,1,1,1,1,&dd), LP_OK);
    ck("c710 abi plan all val", dd, 1);
    ck("c710 abi plan missing", lp_c710_kickbanner_plan(1,1,1,1,1,1,1,1,1,0,&dd), LP_OK);
    ck("c710 abi plan missing val", dd, 0);
  }


  {
    namespace db = linkpoint::desthealthbadge;
    auto countText711 = [](const std::string& text, const char* needle) {
      int n = 0; size_t pos = 0;
      while ((pos = text.find(needle, pos)) != std::string::npos) { ++n; ++pos; }
      return n; };
    ck("c711 cycle", db::kCycle, 711);
    ck("c711 decisions", db::kDecisions, 4);
    ck("c711 max age", (long long)db::kMaxAgeMs, 120000);
    cks("c711 status object", db::kStatusObjectName, "destination_health_badge_status");
    cks("c711 status key", db::kStatusKey, "shell.teleport.destination_health_badge_status");
    cks("c711 badge object", db::kBadgeObjectName, "teleport-region-health-badge");
    ck("c711 pad h", db::kPaddingHPx, 8);
    ck("c711 pad v", db::kPaddingVPx, 3);
    // D-C711-1 held-map verdict
    db::HeldMapBlock on; on.region = "Ahern";
    on.presenceKnown = true; on.regionOnline = true;
    ck("c711 online", db::healthFor("Ahern", on) == db::Verdict::Online ? 1 : 0, 1);
    ck("c711 trimmed region", db::healthFor(" Ahern ", on) == db::Verdict::Online ? 1 : 0, 1);
    auto off = on; off.regionOnline = false;
    ck("c711 offline", db::healthFor("Ahern", off) == db::Verdict::Offline ? 1 : 0, 1);
    ck("c711 no block unknown", db::healthFor("Ahern", std::nullopt) == db::Verdict::Unknown ? 1 : 0, 1);
    ck("c711 blank unknown", db::healthFor("  ", on) == db::Verdict::Unknown ? 1 : 0, 1);
    ck("c711 mismatch unknown", db::healthFor("Other", on) == db::Verdict::Unknown ? 1 : 0, 1);
    auto nopres = on; nopres.presenceKnown = false;
    ck("c711 no presence unknown", db::healthFor("Ahern", nopres) == db::Verdict::Unknown ? 1 : 0, 1);
    auto edge = on; edge.ageMs = 120000;
    ck("c711 fresh edge", db::healthFor("Ahern", edge) == db::Verdict::Online ? 1 : 0, 1);
    auto stale = on; stale.ageMs = 120001;
    ck("c711 stale unknown", db::healthFor("Ahern", stale) == db::Verdict::Unknown ? 1 : 0, 1);
    auto neg = on; neg.ageMs = -1;
    ck("c711 negative age unknown", db::healthFor("Ahern", neg) == db::Verdict::Unknown ? 1 : 0, 1);
    auto crowded = on; crowded.agentCount = 99999;
    ck("c711 never full from map", db::healthFor("Ahern", crowded) == db::Verdict::Online ? 1 : 0, 1);
    ck("c711 fresh fn", db::fresh(on) ? 1 : 0, 1);
    ck("c711 stale fn", db::fresh(stale) ? 1 : 0, 0);
    ck("c711 isBlank", db::isBlank(" \t") ? 1 : 0, 1);
    cks("c711 trim", db::trim(" Ahern ").c_str(), "Ahern");
    // D-C711-2 badge plan
    ck("c711 shows online", db::showsDestinationBadge(db::Verdict::Online) ? 1 : 0, 1);
    ck("c711 shows full", db::showsDestinationBadge(db::Verdict::Full) ? 1 : 0, 1);
    ck("c711 shows offline", db::showsDestinationBadge(db::Verdict::Offline) ? 1 : 0, 1);
    ck("c711 hides unknown", db::showsDestinationBadge(db::Verdict::Unknown) ? 1 : 0, 0);
    ck("c711 hides clientoffline", db::showsDestinationBadge(db::Verdict::ClientOffline) ? 1 : 0, 0);
    ck("c711 hides unreachable", db::showsDestinationBadge(db::Verdict::Unreachable) ? 1 : 0, 0);
    auto bp = db::badgePlan(db::Verdict::Online);
    ck("c711 plan shown", bp.shown ? 1 : 0, 1);
    cks("c711 plan icon", bp.icon.c_str(), "check-circle");
    cks("c711 plan label", bp.labelKey.c_str(), "teleport.region.health.online");
    cks("c711 plan tint", bp.tint.c_str(), "green");
    ck("c711 icon plus label", bp.iconPlusLabel ? 1 : 0, 1);
    ck("c711 never colour alone", bp.colourAlone ? 1 : 0, 0);
    ck("c711 not focusable", bp.focusable ? 1 : 0, 0);
    ck("c711 plan pad h", bp.paddingH, 8);
    ck("c711 plan pad v", bp.paddingV, 3);
    auto bf = db::badgePlan(db::Verdict::Full);
    cks("c711 full icon", bf.icon.c_str(), "users");
    cks("c711 full label", bf.labelKey.c_str(), "teleport.region.health.full");
    cks("c711 full tint", bf.tint.c_str(), "orange");
    auto bo = db::badgePlan(db::Verdict::Offline);
    cks("c711 offline icon", bo.icon.c_str(), "alert-triangle");
    cks("c711 offline label", bo.labelKey.c_str(), "teleport.region.health.offline");
    cks("c711 offline tint", bo.tint.c_str(), "red");
    auto bu = db::badgePlan(db::Verdict::Unknown);
    ck("c711 unknown hidden", bu.shown ? 1 : 0, 0);
    ck("c711 unknown no icon", bu.icon.empty() ? 1 : 0, 1);
    ck("c711 unknown no label", bu.labelKey.empty() ? 1 : 0, 1);
    cks("c711 unknown tint", bu.tint.c_str(), "secondary");
    cks("c711 labelkey unknown", db::labelKey(db::Verdict::Unknown), "teleport.region.health.unknown");
    cks("c711 tint unknown", db::tintName(db::Verdict::Unknown), "secondary");
    // D-C711-3 row host
    db::Row guide; guide.hasParsedDestination = true;
    guide.parsedRegion = "Ahern";
    auto gp = db::rowPlan(guide, on);
    ck("c711 guide consulted", gp.consulted ? 1 : 0, 1);
    ck("c711 guide shown", gp.badge.shown ? 1 : 0, 1);
    cks("c711 guide region", gp.region.c_str(), "Ahern");
    ck("c711 guide not visual only", gp.visualOnly ? 1 : 0, 0);
    ck("c711 guide at exposed", gp.badgeExposedToAt ? 1 : 0, 1);
    ck("c711 guide label unchanged", gp.rowButtonLabelUnchanged ? 1 : 0, 1);
    db::Row unparsed; unparsed.parsedRegion = "Ahern";
    auto up = db::rowPlan(unparsed, on);
    ck("c711 unparsed not consulted", up.consulted ? 1 : 0, 0);
    ck("c711 unparsed hidden", up.badge.shown ? 1 : 0, 0);
    db::Row hist; hist.kind = db::RowKind::History;
    hist.entryRegion = "Ahern";
    auto hp = db::rowPlan(hist, off);
    ck("c711 history shown", hp.badge.shown ? 1 : 0, 1);
    ck("c711 history offline", hp.badge.verdict == db::Verdict::Offline ? 1 : 0, 1);
    ck("c711 history visual only", hp.visualOnly ? 1 : 0, 1);
    ck("c711 history at hidden", hp.badgeExposedToAt ? 1 : 0, 0);
    ck("c711 history label unchanged", hp.rowButtonLabelUnchanged ? 1 : 0, 1);
    db::Row histBlank; histBlank.kind = db::RowKind::History;
    ck("c711 history blank hidden", db::rowPlan(histBlank, on).badge.shown ? 1 : 0, 0);
    db::Row lm; lm.kind = db::RowKind::Landmark;
    lm.entryRegion = "Ahern"; lm.parsedRegion = "Ahern";
    lm.hasParsedDestination = true;
    auto lp = db::rowPlan(lm, on);
    ck("c711 landmark no badge", lp.badge.shown ? 1 : 0, 0);
    ck("c711 landmark not consulted", lp.consulted ? 1 : 0, 0);
    ck("c711 guide unknown hidden", db::rowPlan(guide, std::nullopt).badge.shown ? 1 : 0, 0);
    // D-C711-4 consumer
    db::Consumer c;
    ck("c711 consumer unknown no data", c.regionHealth("Ahern") == db::Verdict::Unknown ? 1 : 0, 1);
    ck("c711 unknown counter", (long long)c.unknown(), 1);
    c.setHeldBlocks({on, off, db::HeldMapBlock{}});
    ck("c711 dedupe last wins count", (long long)c.heldCount(), 1);
    ck("c711 last wins offline", c.regionHealth("Ahern") == db::Verdict::Offline ? 1 : 0, 1);
    auto cp = c.badgeForRow(hist);
    ck("c711 consumer history shown", cp.badge.shown ? 1 : 0, 1);
    ck("c711 shown counter", (long long)c.shown(), 1);
    db::Row other; other.hasParsedDestination = true;
    other.parsedRegion = "Nowhere";
    ck("c711 other hidden", c.badgeForRow(other).badge.shown ? 1 : 0, 0);
    ck("c711 hidden counter", (long long)c.hidden(), 1);
    ck("c711 status key", c.status().find("shell.teleport.destination_health_badge_status") != std::string::npos ? 1 : 0, 1);
    c.gridSwitched();
    ck("c711 grid switch clears", (long long)c.heldCount(), 0);
    ck("c711 after switch unknown", c.regionHealth("Ahern") == db::Verdict::Unknown ? 1 : 0, 1);
    c.teardown();
    ck("c711 teardown counters", (long long)(c.shown() + c.hidden() + c.unknown()), 0);
    ck("c711 torn down", c.tornDown() ? 1 : 0, 1);
    c.setHeldBlocks({on});
    ck("c711 teardown refuses blocks", (long long)c.heldCount(), 0);
    ck("c711 ok711", db::destinationHealthBadgeOk711() ? 1 : 0, 1);
    ck("c711 cmake lists policy", countText711(slurp("CMakeLists.txt"), "DestinationHealthBadgePolicy.h"), 1);
    ck("c711 stub includes policy", countText711(slurp("tools/linkpoint_base_stub.cpp"), "#include \"linkpoint_linux/DestinationHealthBadgePolicy.h\""), 1);
    ck("c711 harness includes policy", countText711(slurp("tools/build_manifest_harness.cpp"), "#include \"linkpoint_linux/DestinationHealthBadgePolicy.h\""), 1);
    ck("c711 doc exists", slurp("docs/C711-DESTINATION-HEALTH-BADGE-PARAMETERS.md").empty() ? 0 : 1, 1);
    int64_t v = 0;
    ck("c711 abi cycle rc", lp_c711_destbadge_constant(1, &v), LP_OK);
    ck("c711 abi cycle", v, 711);
    ck("c711 abi decisions rc", lp_c711_destbadge_constant(2, &v), LP_OK);
    ck("c711 abi decisions", v, 4);
    ck("c711 abi age rc", lp_c711_destbadge_constant(3, &v), LP_OK);
    ck("c711 abi age", v, 120000);
    ck("c711 abi bad", lp_c711_destbadge_constant(99, &v), LP_INVALID_ARGUMENT);
    ck("c711 abi null", lp_c711_destbadge_constant(0, nullptr), LP_INVALID_ARGUMENT);
    const char* str = nullptr;
    ck("c711 abi string rc", lp_c711_destbadge_string(2, &str), LP_OK);
    cks("c711 abi string val", str, "destination_health_badge_status");
    ck("c711 abi string bad", lp_c711_destbadge_string(9, &str), LP_INVALID_ARGUMENT);
    int32_t dd = 0;
    for (int k = 0; k < 4; k++) {
      ck("c711 abi decision rc", lp_c711_destbadge_decision(k, &dd), LP_OK);
      ck("c711 abi decision", dd, 1); }
    ck("c711 abi decision bad", lp_c711_destbadge_decision(9, &dd), LP_INVALID_ARGUMENT);
    ck("c711 abi plan all", lp_c711_destbadge_plan(1,1,1,1,1,1,1,1,1,1,&dd), LP_OK);
    ck("c711 abi plan all val", dd, 1);
    ck("c711 abi plan missing", lp_c711_destbadge_plan(1,1,1,1,1,1,1,1,1,0,&dd), LP_OK);
    ck("c711 abi plan missing val", dd, 0);
  }

  {
    namespace bp = linkpoint::biometricpref;
    auto countText712 = [](const std::string& text, const char* needle) {
      int n = 0; size_t pos = 0;
      while ((pos = text.find(needle, pos)) != std::string::npos) { ++n; ++pos; }
      return n; };
    ck("c712 cycle", bp::kCycle, 712);
    ck("c712 decisions", bp::kDecisions, 4);
    ck("c712 default threshold", (long long)bp::kDefaultThresholdLinden, 100);
    ck("c712 min threshold", (long long)bp::kMinThresholdLinden, 0);
    ck("c712 max threshold", (long long)bp::kMaxThresholdLinden, 100000);
    ck("c712 preset count", bp::kThresholdPresetCount, 6);
    cks("c712 status object", bp::kStatusObjectName, "biometric_preference_status");
    cks("c712 status key", bp::kStatusKey, "shell.commerce.biometric_preference_status");
    cks("c712 toggle object", bp::kToggleObjectName, "biometric_payment_confirm_toggle");
    cks("c712 picker object", bp::kPickerObjectName, "biometric_payment_threshold_picker");
    cks("c712 enabled key", bp::kEnabledKey, "commerce/biometricPaymentConfirmEnabled");
    cks("c712 threshold key", bp::kThresholdKey, "commerce/biometricPaymentThresholdLinden");
    // D-C712-1 clamp/presets
    ck("c712 clamp low", (long long)bp::clampThreshold(-5), 0);
    ck("c712 clamp zero", (long long)bp::clampThreshold(0), 0);
    ck("c712 clamp mid", (long long)bp::clampThreshold(250), 250);
    ck("c712 clamp max edge", (long long)bp::clampThreshold(100000), 100000);
    ck("c712 clamp high", (long long)bp::clampThreshold(999999), 100000);
    const long long presets712[6] = {0, 50, 100, 250, 500, 1000};
    for (int i = 0; i < 6; i++) {
      ck("c712 preset value", (long long)bp::kThresholdPresetsLinden[i], presets712[i]);
      ck("c712 is preset", bp::isPreset(presets712[i]) ? 1 : 0, 1);
      ck("c712 preset index", bp::presetIndex(presets712[i]), i); }
    ck("c712 custom not preset", bp::isPreset(123) ? 1 : 0, 0);
    ck("c712 custom index", bp::presetIndex(123), -1);
    ck("c712 negative not preset", bp::isPreset(-50) ? 1 : 0, 0);
    // D-C712-2 evaluate
    using Cap = bp::Capability; using Dec = bp::Decision;
    ck("c712 cap available", bp::capabilityAvailable(Cap::Available) ? 1 : 0, 1);
    ck("c712 cap none", bp::capabilityAvailable(Cap::NoneEnrolled) ? 1 : 0, 0);
    ck("c712 cap nohw", bp::capabilityAvailable(Cap::NoHardware) ? 1 : 0, 0);
    ck("c712 cap unavailable", bp::capabilityAvailable(Cap::Unavailable) ? 1 : 0, 0);
    ck("c712 disabled allows", bp::evaluate(false, 999999, 0, Cap::Available).decision == Dec::AllowDirectly ? 1 : 0, 1);
    ck("c712 below allows", bp::evaluate(true, 99, 100, Cap::Available).decision == Dec::AllowDirectly ? 1 : 0, 1);
    ck("c712 at threshold prompts", bp::evaluate(true, 100, 100, Cap::Available).decision == Dec::RequirePrompt ? 1 : 0, 1);
    ck("c712 above prompts", bp::evaluate(true, 5000, 100, Cap::Available).decision == Dec::RequirePrompt ? 1 : 0, 1);
    ck("c712 zero gates zero", bp::evaluate(true, 0, 0, Cap::Available).decision == Dec::RequirePrompt ? 1 : 0, 1);
    ck("c712 zero gates flag", bp::evaluate(true, 0, 0, Cap::Available).gatesEveryPayment ? 1 : 0, 1);
    ck("c712 nonzero not gates-all", bp::evaluate(true, 0, 100, Cap::Available).gatesEveryPayment ? 1 : 0, 0);
    ck("c712 negative threshold clamps", bp::evaluate(true, 0, -10, Cap::Available).decision == Dec::RequirePrompt ? 1 : 0, 1);
    ck("c712 effective threshold", (long long)bp::evaluate(true, 0, 999999, Cap::Available).effectiveThreshold, 100000);
    ck("c712 huge threshold below allows", bp::evaluate(true, 99999, 999999, Cap::Available).decision == Dec::AllowDirectly ? 1 : 0, 1);
    auto fb712 = bp::evaluate(true, 100, 100, Cap::NoneEnrolled);
    ck("c712 fallback none", fb712.decision == Dec::FallbackUnavailable ? 1 : 0, 1);
    ck("c712 fallback carries cap", fb712.capability == Cap::NoneEnrolled ? 1 : 0, 1);
    ck("c712 fallback nohw", bp::evaluate(true, 100, 100, Cap::NoHardware).decision == Dec::FallbackUnavailable ? 1 : 0, 1);
    ck("c712 fallback unavailable", bp::evaluate(true, 100, 100, Cap::Unavailable).decision == Dec::FallbackUnavailable ? 1 : 0, 1);
    ck("c712 disabled incapable allows", bp::evaluate(false, 100, 100, Cap::NoneEnrolled).decision == Dec::AllowDirectly ? 1 : 0, 1);
    ck("c712 below incapable allows", bp::evaluate(true, 50, 100, Cap::NoneEnrolled).decision == Dec::AllowDirectly ? 1 : 0, 1);
    // D-C712-3 load/save seam (Apple 1448 vectors)
    bp::Store store712;
    auto initial712 = bp::load(store712);
    ck("c712 unwritten disabled", initial712.enabled ? 1 : 0, 0);
    ck("c712 unwritten threshold", (long long)initial712.thresholdLinden, 100);
    auto persisted712 = bp::save(bp::Preference{true, 250}, store712);
    ck("c712 persisted enabled", persisted712.enabled ? 1 : 0, 1);
    ck("c712 persisted threshold", (long long)persisted712.thresholdLinden, 250);
    auto saved712 = bp::load(store712);
    ck("c712 roundtrip enabled", saved712.enabled ? 1 : 0, 1);
    ck("c712 roundtrip threshold", (long long)saved712.thresholdLinden, 250);
    ck("c712 roundtrip equal", saved712 == persisted712 ? 1 : 0, 1);
    bp::save(bp::Preference{true, 999999}, store712);
    ck("c712 write clamps stored", (long long)store712.thresholdLinden.value_or(-1), 100000);
    ck("c712 write clamps loaded", (long long)bp::load(store712).thresholdLinden, 100000);
    bp::save(bp::Preference{false, -5}, store712);
    ck("c712 write clamps low", (long long)bp::load(store712).thresholdLinden, 0);
    ck("c712 saved disabled", bp::load(store712).enabled ? 1 : 0, 0);
    bp::Store raw712; raw712.enabled = true; raw712.thresholdLinden = 999999;
    ck("c712 read clamps", (long long)bp::load(raw712).thresholdLinden, 100000);
    bp::Store corrupt712; corrupt712.corruptEnabled = true;
    corrupt712.corruptThreshold = true; corrupt712.enabled = true;
    corrupt712.thresholdLinden = 5;
    ck("c712 corrupt disabled", bp::load(corrupt712).enabled ? 1 : 0, 0);
    ck("c712 corrupt threshold default", (long long)bp::load(corrupt712).thresholdLinden, 100);
    bp::save(bp::Preference{true, 100}, corrupt712);
    ck("c712 save clears corrupt", corrupt712.corruptEnabled || corrupt712.corruptThreshold ? 1 : 0, 0);
    // D-C712-4 consumer
    bp::Consumer c712;
    ck("c712 consumer default off", c712.preference().enabled ? 1 : 0, 0);
    ck("c712 consumer default threshold", (long long)c712.preference().thresholdLinden, 100);
    c712.setEnabled(true);
    ck("c712 toggle on", c712.preference().enabled ? 1 : 0, 1);
    ck("c712 toggle counter", c712.toggles(), 1);
    c712.setThreshold(999999);
    ck("c712 picker clamps", (long long)c712.preference().thresholdLinden, 100000);
    ck("c712 picker counter", c712.pickerWrites(), 1);
    c712.setThreshold(250);
    ck("c712 picker preset", (long long)c712.preference().thresholdLinden, 250);
    ck("c712 consumer prompt", c712.evaluatePayment(250, Cap::Available).decision == Dec::RequirePrompt ? 1 : 0, 1);
    ck("c712 prompted counter", c712.prompted(), 1);
    ck("c712 consumer allow", c712.evaluatePayment(10, Cap::Available).decision == Dec::AllowDirectly ? 1 : 0, 1);
    ck("c712 allowed counter", c712.allowed(), 1);
    ck("c712 consumer fallback", c712.evaluatePayment(300, Cap::NoHardware).decision == Dec::FallbackUnavailable ? 1 : 0, 1);
    ck("c712 fallback counter", c712.fallbacks(), 1);
    bp::Store cstore712;
    c712.saveTo(cstore712);
    ck("c712 consumer save counter", c712.saves(), 1);
    bp::Consumer c712b;
    auto loaded712 = c712b.loadFrom(cstore712);
    ck("c712 consumer load counter", c712b.loads(), 1);
    ck("c712 consumer loaded enabled", loaded712.enabled ? 1 : 0, 1);
    ck("c712 consumer loaded threshold", (long long)loaded712.thresholdLinden, 250);
    ck("c712 status key", c712.status().find("shell.commerce.biometric_preference_status") != std::string::npos ? 1 : 0, 1);
    ck("c712 status on", c712.status().find(":on/250/") != std::string::npos ? 1 : 0, 1);
    c712.teardown();
    ck("c712 teardown off", c712.preference().enabled ? 1 : 0, 0);
    ck("c712 teardown threshold", (long long)c712.preference().thresholdLinden, 100);
    ck("c712 teardown counters", c712.prompted() + c712.allowed() + c712.fallbacks(), 0);
    ck("c712 torn down", c712.tornDown() ? 1 : 0, 1);
    ck("c712 ok712", bp::biometricPreferenceOk712() ? 1 : 0, 1);
    ck("c712 cmake lists policy", countText712(slurp("CMakeLists.txt"), "BiometricPreferencePolicy.h"), 1);
    ck("c712 stub includes policy", countText712(slurp("tools/linkpoint_base_stub.cpp"), "#include \"linkpoint_linux/BiometricPreferencePolicy.h\""), 1);
    ck("c712 harness includes policy", countText712(slurp("tools/build_manifest_harness.cpp"), "#include \"linkpoint_linux/BiometricPreferencePolicy.h\""), 1);
    ck("c712 doc exists", slurp("docs/C712-BIOMETRIC-PREFERENCE-PARAMETERS.md").empty() ? 0 : 1, 1);
    int64_t v712 = 0;
    ck("c712 abi cycle rc", lp_c712_biopref_constant(1, &v712), LP_OK);
    ck("c712 abi cycle", v712, 712);
    ck("c712 abi decisions rc", lp_c712_biopref_constant(2, &v712), LP_OK);
    ck("c712 abi decisions", v712, 4);
    ck("c712 abi threshold rc", lp_c712_biopref_constant(3, &v712), LP_OK);
    ck("c712 abi threshold", v712, 100);
    ck("c712 abi bad", lp_c712_biopref_constant(99, &v712), LP_INVALID_ARGUMENT);
    ck("c712 abi null", lp_c712_biopref_constant(0, nullptr), LP_INVALID_ARGUMENT);
    const char* str712 = nullptr;
    ck("c712 abi string rc", lp_c712_biopref_string(2, &str712), LP_OK);
    cks("c712 abi string val", str712, "biometric_preference_status");
    ck("c712 abi string bad", lp_c712_biopref_string(9, &str712), LP_INVALID_ARGUMENT);
    int32_t dd712 = 0;
    for (int k = 0; k < 4; k++) {
      ck("c712 abi decision rc", lp_c712_biopref_decision(k, &dd712), LP_OK);
      ck("c712 abi decision", dd712, 1); }
    ck("c712 abi decision bad", lp_c712_biopref_decision(9, &dd712), LP_INVALID_ARGUMENT);
    ck("c712 abi plan all", lp_c712_biopref_plan(1,1,1,1,1,1,1,1,1,1,&dd712), LP_OK);
    ck("c712 abi plan all val", dd712, 1);
    ck("c712 abi plan missing", lp_c712_biopref_plan(1,1,1,1,1,1,1,1,1,0,&dd712), LP_OK);
    ck("c712 abi plan missing val", dd712, 0);
  }

  {
    namespace ba = linkpoint::badgea11y;
    auto countText713 = [](const std::string& text, const char* needle) {
      int n = 0; size_t pos = 0;
      while ((pos = text.find(needle, pos)) != std::string::npos) { ++n; ++pos; }
      return n; };
    ck("c713 cycle", ba::kCycle, 713);
    ck("c713 decisions", ba::kDecisions, 4);
    ck("c713 shown announcements", ba::kAnnouncementsWhenShown, 1);
    ck("c713 hidden announcements", ba::kAnnouncementsWhenHidden, 0);
    cks("c713 status object", ba::kStatusObjectName, "badge_a11y_exactly_once_status");
    cks("c713 status key", ba::kStatusKey, "shell.teleport.badge_a11y_exactly_once_status");
    cks("c713 test tag", ba::kBadgeTestTag, "teleport_region_health_badge");
    cks("c713 object name", ba::kBadgeObjectName, "teleport-region-health-badge");
    cks("c713 role", ba::kRole, "static_text");
    // D-C713-1 node plan
    using V = ba::Verdict;
    auto on713 = ba::planFor(V::Online, "Online");
    ck("c713 online shown", on713.shown ? 1 : 0, 1);
    ck("c713 online nodes", on713.atNodeCount, 1);
    cks("c713 online name", on713.accessibleName.c_str(), "Online");
    ck("c713 children suppressed", on713.childrenSuppressed ? 1 : 0, 1);
    ck("c713 icon decorative", on713.iconDecorative ? 1 : 0, 1);
    ck("c713 text cleared", on713.textChildCleared ? 1 : 0, 1);
    ck("c713 not focusable", on713.focusable ? 1 : 0, 0);
    ck("c713 traversal skips", on713.keyboardTraversalSkips ? 1 : 0, 1);
    ck("c713 row label unchanged", on713.rowButtonLabelUnchanged ? 1 : 0, 1);
    ck("c713 not appended", on713.healthAppendedToRowLabel ? 1 : 0, 0);
    ck("c713 exactly once", ba::announcesExactlyOnce(on713) ? 1 : 0, 1);
    ck("c713 full shown", ba::planFor(V::Full, "Full").shown ? 1 : 0, 1);
    ck("c713 offline nodes", ba::planFor(V::Offline, "Offline").atNodeCount, 1);
    ck("c713 unknown hidden", ba::planFor(V::Unknown, "Online").shown ? 1 : 0, 0);
    ck("c713 unknown nodes", ba::planFor(V::Unknown, "Online").atNodeCount, 0);
    ck("c713 blank label hidden", ba::planFor(V::Online, "  ").shown ? 1 : 0, 0);
    ck("c713 empty label hidden", ba::planFor(V::Online, "").shown ? 1 : 0, 0);
    cks("c713 label trimmed", ba::planFor(V::Online, " Online ").accessibleName.c_str(), "Online");
    ck("c713 hidden not exactly once", ba::announcesExactlyOnce(ba::planFor(V::Unknown, "Online")) ? 1 : 0, 0);
    // D-C713-2 audit (Android 36038b74 defect + fix)
    ck("c713 legacy duplicate", ba::announcementCount("Online", {"Online"}, false), 2);
    ck("c713 cleared once", ba::announcementCount("Online", {"Online"}, true), 1);
    ck("c713 legacy icon+text", ba::announcementCount("Online", {"", "Online"}, false), 2);
    ck("c713 cleared many children", ba::announcementCount("Online", {"a", "b", "c"}, true), 1);
    ck("c713 blank container legacy", ba::announcementCount("", {"Online"}, false), 1);
    ck("c713 blank container cleared", ba::announcementCount("", {"Online"}, true), 0);
    ck("c713 blank all", ba::announcementCount(" ", {" "}, false), 0);
    ck("c713 no children", ba::announcementCount("Online", {}, false), 1);
    ck("c713 is exactly once", ba::isExactlyOnce(1) ? 1 : 0, 1);
    ck("c713 zero not once", ba::isExactlyOnce(0) ? 1 : 0, 0);
    ck("c713 two not once", ba::isExactlyOnce(2) ? 1 : 0, 0);
    ck("c713 duplicate flag", ba::isDuplicateAnnouncement(2) ? 1 : 0, 1);
    ck("c713 single not duplicate", ba::isDuplicateAnnouncement(1) ? 1 : 0, 0);
    // D-C713-3 row composition
    using RK = ba::RowKind;
    ck("c713 guide once", ba::rowAnnouncesExactlyOnce(RK::Guide, V::Online, "Online") ? 1 : 0, 1);
    ck("c713 history once", ba::rowAnnouncesExactlyOnce(RK::History, V::Offline, "Offline") ? 1 : 0, 1);
    ck("c713 history full once", ba::rowAnnouncesExactlyOnce(RK::History, V::Full, "Full") ? 1 : 0, 1);
    ck("c713 landmark hidden", ba::planForRow(RK::Landmark, V::Online, "Online").shown ? 1 : 0, 0);
    ck("c713 landmark nodes", ba::planForRow(RK::Landmark, V::Online, "Online").atNodeCount, 0);
    ck("c713 guide unknown hidden", ba::planForRow(RK::Guide, V::Unknown, "Online").shown ? 1 : 0, 0);
    ck("c713 history unknown hidden", ba::planForRow(RK::History, V::Unknown, "Online").shown ? 1 : 0, 0);
    // D-C713-4 consumer
    ba::Consumer c713;
    ck("c713 consumer starts hidden", c713.shown() ? 1 : 0, 0);
    c713.applyRow(RK::History, V::Online, "Online");
    ck("c713 consumer shown", c713.shown() ? 1 : 0, 1);
    ck("c713 first announcement", c713.announcements(), 1);
    ck("c713 identity minted", c713.nodeIdentity(), 1);
    cks("c713 current name", c713.currentName().c_str(), "Online");
    c713.applyRow(RK::History, V::Online, "Online");
    ck("c713 unchanged no reannounce", c713.announcements(), 1);
    ck("c713 unchanged identity", c713.nodeIdentity(), 1);
    ck("c713 unchanged no update", c713.labelUpdates(), 0);
    c713.applyRow(RK::History, V::Offline, "Offline");
    ck("c713 change announces", c713.announcements(), 2);
    ck("c713 change updates", c713.labelUpdates(), 1);
    ck("c713 change same identity", c713.nodeIdentity(), 1);
    cks("c713 changed name", c713.currentName().c_str(), "Offline");
    ck("c713 plans counted", c713.plans(), 3);
    ck("c713 suppressed counted", c713.suppressed(), 3);
    c713.applyRow(RK::History, V::Unknown, "Offline");
    ck("c713 hide shown off", c713.shown() ? 1 : 0, 0);
    ck("c713 hide counted", c713.hidden(), 1);
    ck("c713 hide no announcement", c713.announcements(), 2);
    c713.applyRow(RK::History, V::Unknown, "Offline");
    ck("c713 rehide not counted", c713.hidden(), 1);
    c713.applyRow(RK::Guide, V::Online, "Online");
    ck("c713 reshow identity fresh", c713.nodeIdentity(), 2);
    ck("c713 reshow announces", c713.announcements(), 3);
    ck("c713 status key", c713.status().find("shell.teleport.badge_a11y_exactly_once_status") != std::string::npos ? 1 : 0, 1);
    ck("c713 status shown", c713.status().find("shown=1") != std::string::npos ? 1 : 0, 1);
    c713.teardown();
    ck("c713 teardown hidden", c713.shown() ? 1 : 0, 0);
    ck("c713 teardown counters", c713.announcements() + c713.plans() + c713.labelUpdates(), 0);
    ck("c713 torn down", c713.tornDown() ? 1 : 0, 1);
    ck("c713 ok713", ba::badgeA11yExactlyOnceOk713() ? 1 : 0, 1);
    ck("c713 cmake lists policy", countText713(slurp("CMakeLists.txt"), "BadgeA11yExactlyOncePolicy.h"), 1);
    ck("c713 stub includes policy", countText713(slurp("tools/linkpoint_base_stub.cpp"), "#include \"linkpoint_linux/BadgeA11yExactlyOncePolicy.h\""), 1);
    ck("c713 harness includes policy", countText713(slurp("tools/build_manifest_harness.cpp"), "#include \"linkpoint_linux/BadgeA11yExactlyOncePolicy.h\""), 1);
    ck("c713 doc exists", slurp("docs/C713-BADGE-A11Y-EXACTLY-ONCE-PARAMETERS.md").empty() ? 0 : 1, 1);
    int64_t v713 = 0;
    ck("c713 abi cycle rc", lp_c713_badgea11y_constant(1, &v713), LP_OK);
    ck("c713 abi cycle", v713, 713);
    ck("c713 abi decisions rc", lp_c713_badgea11y_constant(2, &v713), LP_OK);
    ck("c713 abi decisions", v713, 4);
    ck("c713 abi once rc", lp_c713_badgea11y_constant(3, &v713), LP_OK);
    ck("c713 abi once", v713, 1);
    ck("c713 abi bad", lp_c713_badgea11y_constant(99, &v713), LP_INVALID_ARGUMENT);
    ck("c713 abi null", lp_c713_badgea11y_constant(0, nullptr), LP_INVALID_ARGUMENT);
    const char* str713 = nullptr;
    ck("c713 abi string rc", lp_c713_badgea11y_string(2, &str713), LP_OK);
    cks("c713 abi string val", str713, "badge_a11y_exactly_once_status");
    ck("c713 abi string bad", lp_c713_badgea11y_string(9, &str713), LP_INVALID_ARGUMENT);
    int32_t dd713 = 0;
    for (int k = 0; k < 4; k++) {
      ck("c713 abi decision rc", lp_c713_badgea11y_decision(k, &dd713), LP_OK);
      ck("c713 abi decision", dd713, 1); }
    ck("c713 abi decision bad", lp_c713_badgea11y_decision(9, &dd713), LP_INVALID_ARGUMENT);
    ck("c713 abi plan all", lp_c713_badgea11y_plan(1,1,1,1,1,1,1,1,1,1,&dd713), LP_OK);
    ck("c713 abi plan all val", dd713, 1);
    ck("c713 abi plan missing", lp_c713_badgea11y_plan(1,1,1,1,1,1,1,1,1,0,&dd713), LP_OK);
    ck("c713 abi plan missing val", dd713, 0);
  }

  {
    namespace lf = linkpoint::landmarkfavorites;
    auto countText714 = [](const std::string& text, const char* needle) {
      int n = 0; size_t pos = 0;
      while ((pos = text.find(needle, pos)) != std::string::npos) { ++n; ++pos; }
      return n; };
    const std::string a714 = "11111111-1111-1111-1111-111111111111";
    const std::string b714 = "22222222-2222-2222-2222-222222222222";
    const std::string c714 = "cccccccc-cccc-cccc-cccc-cccccccccccc";
    ck("c714 cycle", lf::kCycle, 714);
    ck("c714 decisions", lf::kDecisions, 4);
    ck("c714 cap", lf::kMaxPinned, 128);
    cks("c714 status object", lf::kStatusObjectName, "landmark_favorites_status");
    cks("c714 status key", lf::kStatusKey, "shell.places.landmark_favorites_status");
    cks("c714 key prefix", lf::kKeyPrefix, "linkpoint.landmarkFavorites.v1.");
    // D-C714-1 normalization
    cks("c714 grid trim lower", lf::normalizedGridKey(" Agni ").c_str(), "agni");
    cks("c714 grid empty default", lf::normalizedGridKey("").c_str(), "default");
    cks("c714 grid blank default", lf::normalizedGridKey("   ").c_str(), "default");
    cks("c714 grid host kept", lf::normalizedGridKey("opensim.local").c_str(), "opensim.local");
    cks("c714 grid sanitize", lf::normalizedGridKey("My Grid!").c_str(), "my_grid_");
    cks("c714 storage key", lf::storageKey("agni").c_str(), "linkpoint.landmarkFavorites.v1.agni");
    cks("c714 id lower", lf::normalizedLandmarkId(" CCCCCCCC-CCCC-CCCC-CCCC-CCCCCCCCCCCC ").c_str(), c714.c_str());
    ck("c714 id valid", lf::isValidLandmarkId(a714) ? 1 : 0, 1);
    ck("c714 zero refused", lf::normalizedLandmarkId(lf::kZeroUuid).empty() ? 1 : 0, 1);
    ck("c714 short refused", lf::normalizedLandmarkId("abc").empty() ? 1 : 0, 1);
    ck("c714 nonhex refused", lf::normalizedLandmarkId("gggggggg-gggg-gggg-gggg-gggggggggggg").empty() ? 1 : 0, 1);
    ck("c714 nodash refused", lf::normalizedLandmarkId("11111111111111111111111111111111").empty() ? 1 : 0, 1);
    ck("c714 empty refused", lf::normalizedLandmarkId("  ").empty() ? 1 : 0, 1);
    // D-C714-2 pin store (Apple testPinUnpinAndPersistPerGrid)
    lf::PersistedStore p714;
    lf::Store s714;
    ck("c714 unbound pin refused", s714.pin(a714, p714) ? 1 : 0, 0);
    ck("c714 unbound refused counted", s714.refused(), 1);
    s714.bindGrid("agni", p714);
    ck("c714 bound", s714.bound() ? 1 : 0, 1);
    cks("c714 active grid", s714.activeGridKey().c_str(), "agni");
    ck("c714 pin a", s714.pin(a714, p714) ? 1 : 0, 1);
    ck("c714 pin b", s714.pin(b714, p714) ? 1 : 0, 1);
    ck("c714 dup pin idempotent", s714.pin(a714, p714) ? 1 : 0, 1);
    ck("c714 dup no growth", static_cast<long long>(s714.pinned().size()), 2);
    ck("c714 dup no persist", s714.persists(), 2);
    ck("c714 is pinned upper", s714.isPinned("11111111-1111-1111-1111-111111111111") ? 1 : 0, 1);
    ck("c714 zero pin refused", s714.pin(lf::kZeroUuid, p714) ? 1 : 0, 0);
    ck("c714 invalid pin refused", s714.pin("not-a-uuid", p714) ? 1 : 0, 0);
    s714.bindGrid("opensim.local", p714);
    ck("c714 other grid empty", static_cast<long long>(s714.pinned().size()), 0);
    ck("c714 other grid no leak", s714.isPinned(a714) ? 1 : 0, 0);
    lf::Store reload714;
    reload714.bindGrid("agni", p714);
    ck("c714 reload size", static_cast<long long>(reload714.pinned().size()), 2);
    cks("c714 reload order0", reload714.pinned()[0].c_str(), a714.c_str());
    cks("c714 reload order1", reload714.pinned()[1].c_str(), b714.c_str());
    ck("c714 toggle unpins", reload714.togglePin(a714, p714) ? 1 : 0, 0);
    ck("c714 toggle size", static_cast<long long>(reload714.pinned().size()), 1);
    ck("c714 toggle repins", reload714.togglePin(a714, p714) ? 1 : 0, 1);
    ck("c714 unpin missing", reload714.unpin(c714, p714) ? 1 : 0, 0);
    // tolerant load: dup/invalid/zero dropped, first slot kept
    lf::PersistedStore dirty714;
    dirty714[lf::storageKey("agni")] = {b714, "junk", b714, lf::kZeroUuid, a714};
    lf::Store dirtyStore714;
    dirtyStore714.bindGrid("agni", dirty714);
    ck("c714 dirty load size", static_cast<long long>(dirtyStore714.pinned().size()), 2);
    cks("c714 dirty load first", dirtyStore714.pinned()[0].c_str(), b714.c_str());
    // D-C714-3 order (Apple testReorderAndMovePersistOrder)
    lf::PersistedStore p714b;
    lf::Store r714;
    r714.bindGrid("agni", p714b);
    r714.pin(a714, p714b); r714.pin(b714, p714b); r714.pin(c714, p714b);
    ck("c714 move earlier", r714.moveEarlier(c714, p714b) ? 1 : 0, 1);
    cks("c714 earlier order", r714.pinned()[1].c_str(), c714.c_str());
    ck("c714 move later", r714.moveLater(a714, p714b) ? 1 : 0, 1);
    cks("c714 later order", r714.pinned()[0].c_str(), c714.c_str());
    ck("c714 move to front", r714.move(b714, 0, p714b) ? 1 : 0, 1);
    cks("c714 front order", r714.pinned()[0].c_str(), b714.c_str());
    ck("c714 reorder to end", r714.reorder({0}, 3, p714b) ? 1 : 0, 1);
    cks("c714 reorder order0", r714.pinned()[0].c_str(), c714.c_str());
    cks("c714 reorder order2", r714.pinned()[2].c_str(), b714.c_str());
    ck("c714 move clamp high", r714.move(c714, 99, p714b) ? 1 : 0, 1);
    cks("c714 clamp high order", r714.pinned()[2].c_str(), c714.c_str());
    ck("c714 move same noop", r714.move(c714, 2, p714b) ? 1 : 0, 0);
    ck("c714 earlier at front noop", r714.moveEarlier(r714.pinned()[0], p714b) ? 1 : 0, 0);
    ck("c714 later at end noop", r714.moveLater(r714.pinned()[2], p714b) ? 1 : 0, 0);
    ck("c714 reorder empty noop", r714.reorder({}, 1, p714b) ? 1 : 0, 0);
    ck("c714 reorder invalid noop", r714.reorder({7, -1}, 1, p714b) ? 1 : 0, 0);
    ck("c714 reorder clamped dest", r714.reorder({2}, 99, p714b) ? 1 : 0, 0);
    ck("c714 moves counted", r714.moves(), 5);
    // ordered resolution + prune (Apple vectors)
    const std::string stale714 = "99999999-9999-9999-9999-999999999999";
    lf::PersistedStore p714c;
    lf::Store o714;
    o714.bindGrid("agni", p714c);
    o714.pin(b714, p714c); o714.pin(stale714, p714c); o714.pin(a714, p714c);
    auto resolved714 = o714.orderedPinned({{a714, "Alpha"}, {b714, "Beta"}, {a714, "AlphaDup"}});
    ck("c714 resolved size", static_cast<long long>(resolved714.size()), 2);
    cks("c714 resolved first", resolved714[0].name.c_str(), "Beta");
    cks("c714 resolved second", resolved714[1].name.c_str(), "Alpha");
    ck("c714 prune orphans", o714.pruneOrphans({a714, b714}, p714c) ? 1 : 0, 1);
    ck("c714 pruned size", static_cast<long long>(o714.pinned().size()), 2);
    ck("c714 pruned counted", o714.pruned(), 1);
    ck("c714 prune noop", o714.pruneOrphans({a714, b714}, p714c) ? 1 : 0, 0);
    // unbind keeps persisted, clear deletes (Apple vector)
    o714.unbindGrid();
    ck("c714 unbound", o714.bound() ? 1 : 0, 0);
    ck("c714 unbind empties", static_cast<long long>(o714.pinned().size()), 0);
    o714.bindGrid("agni", p714c);
    ck("c714 unbind kept persisted", static_cast<long long>(o714.pinned().size()), 2);
    o714.clearGridData("agni", p714c);
    ck("c714 clear empties", static_cast<long long>(o714.pinned().size()), 0);
    lf::Store afterClear714;
    afterClear714.bindGrid("agni", p714c);
    ck("c714 clear persisted gone", static_cast<long long>(afterClear714.pinned().size()), 0);
    // D-C714-4 consumer
    ck("c714 status key present", o714.status().find("shell.places.landmark_favorites_status") != std::string::npos ? 1 : 0, 1);
    ck("c714 binds counted", o714.binds(), 2);
    ck("c714 unbinds counted", o714.unbinds(), 1);
    ck("c714 clears counted", o714.clears(), 1);
    o714.teardown();
    ck("c714 teardown counters", o714.binds() + o714.pins() + o714.persists(), 0);
    ck("c714 torn down", o714.tornDown() ? 1 : 0, 1);
    ck("c714 ok714", lf::landmarkFavoritesOk714() ? 1 : 0, 1);
    ck("c714 cmake lists policy", countText714(slurp("CMakeLists.txt"), "LandmarkFavoritesPolicy.h"), 1);
    ck("c714 stub includes policy", countText714(slurp("tools/linkpoint_base_stub.cpp"), "#include \"linkpoint_linux/LandmarkFavoritesPolicy.h\""), 1);
    ck("c714 harness includes policy", countText714(slurp("tools/build_manifest_harness.cpp"), "#include \"linkpoint_linux/LandmarkFavoritesPolicy.h\""), 1);
    ck("c714 doc exists", slurp("docs/C714-LANDMARK-FAVORITES-PARAMETERS.md").empty() ? 0 : 1, 1);
    int64_t v714 = 0;
    ck("c714 abi cycle rc", lp_c714_landmarkfav_constant(1, &v714), LP_OK);
    ck("c714 abi cycle", v714, 714);
    ck("c714 abi decisions rc", lp_c714_landmarkfav_constant(2, &v714), LP_OK);
    ck("c714 abi decisions", v714, 4);
    ck("c714 abi cap rc", lp_c714_landmarkfav_constant(3, &v714), LP_OK);
    ck("c714 abi cap", v714, 128);
    ck("c714 abi bad", lp_c714_landmarkfav_constant(99, &v714), LP_INVALID_ARGUMENT);
    ck("c714 abi null", lp_c714_landmarkfav_constant(0, nullptr), LP_INVALID_ARGUMENT);
    const char* str714 = nullptr;
    ck("c714 abi string rc", lp_c714_landmarkfav_string(2, &str714), LP_OK);
    cks("c714 abi string val", str714, "landmark_favorites_status");
    ck("c714 abi string bad", lp_c714_landmarkfav_string(9, &str714), LP_INVALID_ARGUMENT);
    int32_t dd714 = 0;
    for (int k = 0; k < 4; k++) {
      ck("c714 abi decision rc", lp_c714_landmarkfav_decision(k, &dd714), LP_OK);
      ck("c714 abi decision", dd714, 1); }
    ck("c714 abi decision bad", lp_c714_landmarkfav_decision(9, &dd714), LP_INVALID_ARGUMENT);
    ck("c714 abi plan all", lp_c714_landmarkfav_plan(1,1,1,1,1,1,1,1,1,1,&dd714), LP_OK);
    ck("c714 abi plan all val", dd714, 1);
    ck("c714 abi plan missing", lp_c714_landmarkfav_plan(1,1,1,1,1,1,1,1,1,0,&dd714), LP_OK);
    ck("c714 abi plan missing val", dd714, 0);
  }

  {
    namespace ag = linkpoint::activegrid;
    auto countText715 = [](const std::string& text, const char* needle) {
      int n = 0; size_t pos = 0;
      while ((pos = text.find(needle, pos)) != std::string::npos) { ++n; ++pos; }
      return n; };
    ck("c715 cycle", ag::kCycle, 715);
    ck("c715 decisions", ag::kDecisions, 4);
    ck("c715 cap", ag::kMaxRegisteredGrids, 256);
    cks("c715 status object", ag::kStatusObjectName, "active_grid_selection_status");
    cks("c715 status key", ag::kStatusKey, "shell.login.active_grid_selection_status");
    cks("c715 default key", ag::kDefaultGridKey, "agni");
    // D-C715-1 normalization + resolution
    cks("c715 key trim lower", ag::normalizedKey(" OSgrid ").c_str(), "osgrid");
    ck("c715 key empty invalid", ag::normalizedKey("").empty() ? 1 : 0, 1);
    ck("c715 key blank invalid", ag::normalizedKey("   ").empty() ? 1 : 0, 1);
    ck("c715 key slash invalid", ag::normalizedKey("a/b").empty() ? 1 : 0, 1);
    ck("c715 key space invalid", ag::normalizedKey("my grid").empty() ? 1 : 0, 1);
    cks("c715 key host kept", ag::normalizedKey("opensim.local").c_str(), "opensim.local");
    cks("c715 cache key", ag::cacheKeyFor({"Kitely", "Kitely", ag::Kind::Linden}).c_str(), "kitely");
    ag::Coordinator c715 = ag::seededCoordinator();
    ck("c715 registered", static_cast<long long>(c715.registered()), 4);
    cks("c715 default effective", c715.effectiveGrid().key.c_str(), "agni");
    cks("c715 default persisted", c715.persistedKey().c_str(), "agni");
    ck("c715 known", c715.known(" OSGRID ") ? 1 : 0, 1);
    ck("c715 unknown", c715.known("nope") ? 1 : 0, 0);
    ck("c715 register custom", c715.registerGrid({"my-grid", "My Grid", ag::Kind::Linden}) ? 1 : 0, 1);
    ck("c715 register invalid refused", c715.registerGrid({"bad/key", "Bad", ag::Kind::Linden}) ? 1 : 0, 0);
    ck("c715 register blank label key", c715.registerGrid({"blanklabel", "  ", ag::Kind::Linden}) ? 1 : 0, 1);
    // D-C715-2 centralized select
    ag::SyncResult r715;
    ck("c715 select osgrid", c715.selectActiveGrid("osgrid", false, &r715) ? 1 : 0, 1);
    cks("c715 select effective", r715.effective.key.c_str(), "osgrid");
    cks("c715 select cache key", r715.cacheKey.c_str(), "osgrid");
    ck("c715 select reloads scoped", r715.reloadScopedPrefs ? 1 : 0, 1);
    ck("c715 select clears snoozes on change", r715.clearUntilRelogSnoozes ? 1 : 0, 1);
    ck("c715 select switch pending", r715.cacheSwitchPending ? 1 : 0, 1);
    cks("c715 persisted osgrid", c715.persistedKey().c_str(), "osgrid");
    cks("c715 label osgrid", c715.displayLabel().c_str(), "OSgrid");
    ck("c715 complete switch changed", c715.completeCacheSwitch(r715.generation) ? 1 : 0, 1);
    cks("c715 active cache osgrid", c715.activeCacheKey().c_str(), "osgrid");
    ck("c715 linden updated", c715.lastSwitchUpdatedLindenSession() ? 1 : 0, 1);
    ck("c715 reselect same", c715.selectActiveGrid("osgrid", false, &r715) ? 1 : 0, 1);
    ck("c715 same no snooze clear", r715.clearUntilRelogSnoozes ? 1 : 0, 0);
    ck("c715 explicit snooze clear", c715.selectActiveGrid("osgrid", true, &r715) && r715.clearUntilRelogSnoozes ? 1 : 0, 1);
    ck("c715 complete same unchanged", c715.completeCacheSwitch(r715.generation) ? 1 : 0, 0);
    // refused selects leave persisted untouched
    ck("c715 select unknown refused", c715.selectActiveGrid("nope") ? 1 : 0, 0);
    ck("c715 select blank refused", c715.selectActiveGrid("  ") ? 1 : 0, 0);
    ck("c715 select invalid refused", c715.selectActiveGrid("a/b") ? 1 : 0, 0);
    cks("c715 persisted untouched", c715.persistedKey().c_str(), "osgrid");
    ck("c715 refused counted", c715.refused(), 3);
    // D-C715-3 retained session pin + re-sync on end
    c715.setRetainedGrid("osgrid", true);
    ck("c715 select kitely while connected", c715.selectActiveGrid("kitely", false, &r715) ? 1 : 0, 1);
    cks("c715 persisted kitely", c715.persistedKey().c_str(), "kitely");
    cks("c715 effective pinned osgrid", r715.effective.key.c_str(), "osgrid");
    ck("c715 pinned no snooze clear", r715.clearUntilRelogSnoozes ? 1 : 0, 0);
    ck("c715 pinned switch unchanged", c715.completeCacheSwitch(r715.generation) ? 1 : 0, 0);
    cks("c715 cache still osgrid", c715.activeCacheKey().c_str(), "osgrid");
    r715 = c715.onSessionEnded();
    cks("c715 ended effective kitely", r715.effective.key.c_str(), "kitely");
    ck("c715 ended clears snoozes", r715.clearUntilRelogSnoozes ? 1 : 0, 1);
    ck("c715 ended switch changed", c715.completeCacheSwitch(r715.generation) ? 1 : 0, 1);
    cks("c715 cache kitely", c715.activeCacheKey().c_str(), "kitely");
    // stale generation dropped
    ck("c715 select agni", c715.selectActiveGrid("agni", false, &r715) ? 1 : 0, 1);
    long long staleGen715 = r715.generation;
    ck("c715 select osgrid again", c715.selectActiveGrid("osgrid", false, &r715) ? 1 : 0, 1);
    ck("c715 stale completion dropped", c715.completeCacheSwitch(staleGen715) ? 1 : 0, 0);
    ck("c715 stale counted", c715.staleSwitches(), 1);
    cks("c715 stale cache untouched", c715.activeCacheKey().c_str(), "kitely");
    ck("c715 fresh completion", c715.completeCacheSwitch(r715.generation) ? 1 : 0, 1);
    cks("c715 cache osgrid again", c715.activeCacheKey().c_str(), "osgrid");
    ck("c715 double completion stale", c715.completeCacheSwitch(r715.generation) ? 1 : 0, 0);
    // world wins, never updates Linden, leave re-syncs
    c715.enterWorld("local-world");
    cks("c715 world effective", c715.effectiveGrid().key.c_str(), "local-world");
    ck("c715 select kitely in world", c715.selectActiveGrid("kitely", false, &r715) ? 1 : 0, 1);
    cks("c715 world still effective", r715.effective.key.c_str(), "local-world");
    ck("c715 world switch", c715.completeCacheSwitch(r715.generation) ? 1 : 0, 1);
    ck("c715 world no linden update", c715.lastSwitchUpdatedLindenSession() ? 1 : 0, 0);
    r715 = c715.leaveWorld();
    cks("c715 leave effective kitely", r715.effective.key.c_str(), "kitely");
    ck("c715 leave switch", c715.completeCacheSwitch(r715.generation) ? 1 : 0, 1);
    ck("c715 leave linden update", c715.lastSwitchUpdatedLindenSession() ? 1 : 0, 1);
    // enterWorld refuses non-world / unknown
    c715.enterWorld("agni");
    cks("c715 enter linden refused", c715.effectiveGrid().key.c_str(), "kitely");
    c715.enterWorld("nope");
    cks("c715 enter unknown refused", c715.effectiveGrid().key.c_str(), "kitely");
    // retained inactive does not pin
    c715.setRetainedGrid("osgrid", false);
    cks("c715 inactive retained no pin", c715.effectiveGrid().key.c_str(), "kitely");
    c715.setRetainedGrid("nope", true);
    cks("c715 unknown retained no pin", c715.effectiveGrid().key.c_str(), "kitely");
    // D-C715-4 consumer
    ck("c715 status key present", c715.status().find("shell.login.active_grid_selection_status") != std::string::npos ? 1 : 0, 1);
    ck("c715 selects counted", c715.selects(), 7);
    ck("c715 switches counted", c715.cacheSwitches(), 5);
    ck("c715 syncs positive", c715.syncs() > 0 ? 1 : 0, 1);
    ck("c715 reloads positive", c715.scopedReloads() > 0 ? 1 : 0, 1);
    ck("c715 ok715", ag::activeGridSelectionOk715() ? 1 : 0, 1);
    ck("c715 cmake lists policy", countText715(slurp("CMakeLists.txt"), "ActiveGridSelectionPolicy.h"), 1);
    ck("c715 stub includes policy", countText715(slurp("tools/linkpoint_base_stub.cpp"), "#include \"linkpoint_linux/ActiveGridSelectionPolicy.h\""), 1);
    ck("c715 harness includes policy", countText715(slurp("tools/build_manifest_harness.cpp"), "#include \"linkpoint_linux/ActiveGridSelectionPolicy.h\""), 1);
    ck("c715 doc exists", slurp("docs/C715-ACTIVE-GRID-SELECTION-PARAMETERS.md").empty() ? 0 : 1, 1);
    int64_t v715 = 0;
    ck("c715 abi cycle rc", lp_c715_activegrid_constant(1, &v715), LP_OK);
    ck("c715 abi cycle", v715, 715);
    ck("c715 abi decisions rc", lp_c715_activegrid_constant(2, &v715), LP_OK);
    ck("c715 abi decisions", v715, 4);
    ck("c715 abi cap rc", lp_c715_activegrid_constant(3, &v715), LP_OK);
    ck("c715 abi cap", v715, 256);
    ck("c715 abi bad", lp_c715_activegrid_constant(99, &v715), LP_INVALID_ARGUMENT);
    ck("c715 abi null", lp_c715_activegrid_constant(0, nullptr), LP_INVALID_ARGUMENT);
    const char* str715 = nullptr;
    ck("c715 abi string rc", lp_c715_activegrid_string(2, &str715), LP_OK);
    cks("c715 abi string val", str715, "active_grid_selection_status");
    ck("c715 abi string bad", lp_c715_activegrid_string(9, &str715), LP_INVALID_ARGUMENT);
    int32_t dd715 = 0;
    for (int k = 0; k < 4; k++) {
      ck("c715 abi decision rc", lp_c715_activegrid_decision(k, &dd715), LP_OK);
      ck("c715 abi decision", dd715, 1); }
    ck("c715 abi decision bad", lp_c715_activegrid_decision(9, &dd715), LP_INVALID_ARGUMENT);
    ck("c715 abi plan all", lp_c715_activegrid_plan(1,1,1,1,1,1,1,1,1,1,&dd715), LP_OK);
    ck("c715 abi plan all val", dd715, 1);
    ck("c715 abi plan missing", lp_c715_activegrid_plan(1,1,1,1,1,1,1,1,1,0,&dd715), LP_OK);
    ck("c715 abi plan missing val", dd715, 0);
    c715.teardown();
    ck("c715 teardown counters", c715.selects() + c715.refused() + c715.cacheSwitches(), 0);
    ck("c715 torn down", c715.tornDown() ? 1 : 0, 1);
    ck("c715 select after teardown refused", c715.selectActiveGrid("agni") ? 1 : 0, 0);
  }

  {
    namespace pd = linkpoint::postdirty;
    auto countText716 = [](const std::string& text, const char* needle) {
      int n = 0; size_t pos = 0;
      while ((pos = text.find(needle, pos)) != std::string::npos) { ++n; ++pos; }
      return n; };
    ck("c716 cycle", pd::kCycle, 716);
    ck("c716 decisions", pd::kDecisions, 4);
    ck("c716 settle ns", pd::kUltraSettleWindowNanos, 200000000LL);
    ck("c716 threshold milli", static_cast<long long>(pd::kGradeActivityThreshold * 1000), 20);
    cks("c716 status object", pd::kStatusObjectName, "post_process_dirty_key_status");
    cks("c716 status key", pd::kStatusKey, "shell.viewport.post_process_dirty_key_status");
    // D-C716-1 activity split
    pd::GradeInputs neutral716;
    ck("c716 neutral not grading", pd::colorGradingActive(neutral716) ? 1 : 0, 0);
    ck("c716 neutral not active", pd::gradeActive(neutral716) ? 1 : 0, 0);
    pd::GradeInputs dof716; dof716.dofEnabled = true;
    dof716.dofFocusDistanceMeters = 12.0f; dof716.dofApertureFStop = 1.8f;
    ck("c716 dof-only active", pd::gradeActive(dof716) ? 1 : 0, 1);
    ck("c716 dof-only not grading", pd::colorGradingActive(dof716) ? 1 : 0, 0);
    pd::GradeInputs g716 = neutral716; g716.exposureEv = 0.021f;
    ck("c716 exposure over threshold", pd::colorGradingActive(g716) ? 1 : 0, 1);
    g716 = neutral716; g716.exposureEv = 0.02f;
    ck("c716 exposure at threshold", pd::colorGradingActive(g716) ? 1 : 0, 0);
    g716 = neutral716; g716.contrast = 1.021f;
    ck("c716 contrast over", pd::colorGradingActive(g716) ? 1 : 0, 1);
    g716 = neutral716; g716.saturation = 0.979f;
    ck("c716 saturation under", pd::colorGradingActive(g716) ? 1 : 0, 1);
    g716 = neutral716; g716.temperature = -0.021f;
    ck("c716 temperature over", pd::colorGradingActive(g716) ? 1 : 0, 1);
    g716 = neutral716; g716.tint = 0.021f;
    ck("c716 tint over", pd::colorGradingActive(g716) ? 1 : 0, 1);
    g716 = neutral716; g716.shadowsBalance = 0.021f;
    ck("c716 shadows over", pd::colorGradingActive(g716) ? 1 : 0, 1);
    g716 = neutral716; g716.midtonesBalance = -0.021f;
    ck("c716 midtones over", pd::colorGradingActive(g716) ? 1 : 0, 1);
    g716 = neutral716; g716.highlightsBalance = 0.021f;
    ck("c716 highlights over", pd::colorGradingActive(g716) ? 1 : 0, 1);
    g716 = neutral716; g716.lookFilterNeutral = false;
    ck("c716 look filter grading", pd::colorGradingActive(g716) ? 1 : 0, 1);
    g716 = neutral716; g716.toneMapper = pd::ToneMapper::Aces;
    ck("c716 tone mapper grading", pd::colorGradingActive(g716) ? 1 : 0, 1);
    // sanitization: non-finite neutral, -0.0 normalized
    g716 = neutral716; g716.exposureEv = std::nan("");
    ck("c716 nan exposure inactive", pd::colorGradingActive(g716) ? 1 : 0, 0);
    ck("c716 nan key neutral", pd::buildColorGradingKey(g716, pd::LutQuality::High, true) ==
       pd::buildColorGradingKey(neutral716, pd::LutQuality::High, true) ? 1 : 0, 1);
    g716 = neutral716; g716.tint = -0.0f;
    ck("c716 neg zero key neutral", pd::buildColorGradingKey(g716, pd::LutQuality::High, true) ==
       pd::buildColorGradingKey(neutral716, pd::LutQuality::High, true) ? 1 : 0, 1);
    g716 = neutral716; g716.contrast = std::numeric_limits<float>::infinity();
    ck("c716 inf contrast neutral", pd::colorGradingActive(g716) ? 1 : 0, 0);
    // D-C716-2 exact build key
    auto neutralKey716 = pd::buildColorGradingKey(neutral716, pd::LutQuality::High, true);
    ck("c716 dof key unchanged", pd::buildColorGradingKey(dof716, pd::LutQuality::High, true) == neutralKey716 ? 1 : 0, 1);
    auto ultraKey716 = pd::buildColorGradingKey(neutral716, pd::LutQuality::Ultra, true);
    ck("c716 lut changes key", ultraKey716 != neutralKey716 ? 1 : 0, 1);
    ck("c716 same inputs ignores lut", ultraKey716.hasSameGradingInputs(neutralKey716) ? 1 : 0, 1);
    auto narrowKey716 = pd::buildColorGradingKey(neutral716, pd::LutQuality::High, false);
    ck("c716 gamut changes key", narrowKey716 != neutralKey716 ? 1 : 0, 1);
    ck("c716 same inputs ignores gamut", narrowKey716.hasSameGradingInputs(neutralKey716) ? 1 : 0, 1);
    g716 = neutral716; g716.exposureEv = 0.5f;
    ck("c716 exposure changes inputs", pd::buildColorGradingKey(g716, pd::LutQuality::High, true)
       .hasSameGradingInputs(neutralKey716) ? 1 : 0, 0);
    // D-C716-3 interactive LUT resolution
    using pd::LutQuality;
    ck("c716 medium never promotes", pd::resolveInteractiveLutQuality(LutQuality::Medium, true, 10000000000LL, 0LL) == LutQuality::Medium ? 1 : 0, 1);
    ck("c716 high never promotes", pd::resolveInteractiveLutQuality(LutQuality::High, false, 0, std::nullopt) == LutQuality::High ? 1 : 0, 1);
    ck("c716 first frame ultra", pd::resolveInteractiveLutQuality(LutQuality::Ultra, false, 1000, 1000LL) == LutQuality::Ultra ? 1 : 0, 1);
    ck("c716 no last change ultra", pd::resolveInteractiveLutQuality(LutQuality::Ultra, true, 1000, std::nullopt) == LutQuality::Ultra ? 1 : 0, 1);
    ck("c716 at change capped", pd::resolveInteractiveLutQuality(LutQuality::Ultra, true, 1000, 1000LL) == LutQuality::High ? 1 : 0, 1);
    ck("c716 settle minus one capped", pd::resolveInteractiveLutQuality(LutQuality::Ultra, true, 1000 + pd::kUltraSettleWindowNanos - 1, 1000LL) == LutQuality::High ? 1 : 0, 1);
    ck("c716 settle promotes", pd::resolveInteractiveLutQuality(LutQuality::Ultra, true, 1000 + pd::kUltraSettleWindowNanos, 1000LL) == LutQuality::Ultra ? 1 : 0, 1);
    ck("c716 negative elapsed ultra", pd::resolveInteractiveLutQuality(LutQuality::Ultra, true, 500, 1000LL) == LutQuality::Ultra ? 1 : 0, 1);
    ck("c716 custom settle capped", pd::resolveInteractiveLutQuality(LutQuality::Ultra, true, 1500, 1000LL, 1000LL) == LutQuality::High ? 1 : 0, 1);
    // tracker: drag, bloom-only, settle promotion
    pd::Tracker t716;
    pd::FrameInputs in716;
    in716.grade.exposureEv = 0.5f;
    in716.requestedLutQuality = LutQuality::Ultra;
    in716.wideColorGamutEnabled = true;
    in716.nowNanos = 1000000000LL;
    pd::ApplyPlan p716 = t716.plan(in716);
    ck("c716 first grading dirty", p716.gradingDirty ? 1 : 0, 1);
    ck("c716 first ultra effective", p716.effectiveLutQuality == LutQuality::Ultra ? 1 : 0, 1);
    ck("c716 first gamut mapping off", p716.gamutMapping ? 1 : 0, 0);
    ck("c716 first bloom dirty", p716.bloomDirty ? 1 : 0, 1);
    ck("c716 first dof dirty init", p716.dofDirty ? 1 : 0, 1);
    ck("c716 first not pending", p716.pendingUltraPromotion ? 1 : 0, 0);
    t716.commit();
    ck("c716 applied after first", t716.hasAppliedColorGrading() ? 1 : 0, 1);
    in716.grade.exposureEv = 0.6f;
    in716.nowNanos += 50000000LL;
    p716 = t716.plan(in716);
    ck("c716 drag capped high", p716.effectiveLutQuality == LutQuality::High ? 1 : 0, 1);
    ck("c716 drag pending", p716.pendingUltraPromotion ? 1 : 0, 1);
    ck("c716 drag grading dirty", p716.gradingDirty ? 1 : 0, 1);
    ck("c716 drag bloom clean", p716.bloomDirty ? 1 : 0, 0);
    t716.commit();
    in716.bloomKey = 7;
    in716.nowNanos += 50000000LL;
    p716 = t716.plan(in716);
    ck("c716 bloom-only grading clean", p716.gradingDirty ? 1 : 0, 0);
    ck("c716 bloom-only bloom dirty", p716.bloomDirty ? 1 : 0, 1);
    ck("c716 bloom-only still pending", p716.pendingUltraPromotion ? 1 : 0, 1);
    t716.commit();
    in716.nowNanos += pd::kUltraSettleWindowNanos;
    p716 = t716.plan(in716);
    ck("c716 settled ultra", p716.effectiveLutQuality == LutQuality::Ultra ? 1 : 0, 1);
    ck("c716 settled grading dirty", p716.gradingDirty ? 1 : 0, 1);
    ck("c716 settled not pending", p716.pendingUltraPromotion ? 1 : 0, 0);
    t716.commit();
    ck("c716 rebuilds", t716.gradingRebuilds(), 3);
    ck("c716 destroys", t716.gradingDestroys(), 2);
    ck("c716 bloom applies", t716.bloomApplies(), 2);
    ck("c716 dof applies", t716.dofApplies(), 1);
    ck("c716 deferred frames", t716.deferredUltraFrames(), 2);
    ck("c716 promotions", t716.ultraPromotions(), 1);
    ck("c716 settle clock cleared", t716.lastInputChangeNanos().has_value() ? 1 : 0, 0);
    // steady frame: nothing dirty
    in716.nowNanos += 16000000LL;
    p716 = t716.plan(in716);
    ck("c716 steady nothing dirty", p716.anyDirty() ? 1 : 0, 0);
    t716.commit();
    ck("c716 steady no rebuild", t716.gradingRebuilds(), 3);
    // dof key decoupling
    in716.grade.dofEnabled = true;
    in716.postRequiredByPasses = true;
    in716.grade.dofFocusDistanceMeters = 5.0f;
    in716.nowNanos += 16000000LL;
    p716 = t716.plan(in716);
    ck("c716 dof on dirty", p716.dofDirty ? 1 : 0, 1);
    ck("c716 dof on grading clean", p716.gradingDirty ? 1 : 0, 0);
    ck("c716 dof enabled plan", p716.dofEnabled ? 1 : 0, 1);
    t716.commit();
    in716.grade.dofFocusDistanceMeters = 6.0f;
    in716.nowNanos += 16000000LL;
    p716 = t716.plan(in716);
    ck("c716 dof focus dirty", p716.dofDirty ? 1 : 0, 1);
    t716.commit();
    in716.capOptionalPostFx = true;
    in716.nowNanos += 16000000LL;
    p716 = t716.plan(in716);
    ck("c716 dof capped off", p716.dofEnabled ? 1 : 0, 0);
    ck("c716 dof cap dirty", p716.dofDirty ? 1 : 0, 1);
    t716.commit();
    in716.grade.dofFocusDistanceMeters = 9.0f;
    in716.nowNanos += 16000000LL;
    p716 = t716.plan(in716);
    ck("c716 dof focus while off clean", p716.dofDirty ? 1 : 0, 0);
    t716.commit();
    // dithering + post toggles decoupled
    in716.dithering = pd::Dithering::Temporal;
    in716.nowNanos += 16000000LL;
    p716 = t716.plan(in716);
    ck("c716 dithering dirty", p716.ditheringDirty ? 1 : 0, 1);
    ck("c716 dithering grading clean", p716.gradingDirty ? 1 : 0, 0);
    t716.commit();
    in716.postProcessingEnabled = true;
    in716.nowNanos += 16000000LL;
    p716 = t716.plan(in716);
    ck("c716 post dirty", p716.postProcessingDirty ? 1 : 0, 1);
    ck("c716 post grading clean", p716.gradingDirty ? 1 : 0, 0);
    t716.commit();
    ck("c716 dithering applies", t716.ditheringApplies(), 2);
    ck("c716 post toggles", t716.postToggles(), 2);
    // gamut flip rebuilds grading only
    in716.wideColorGamutEnabled = false;
    in716.nowNanos += 16000000LL;
    p716 = t716.plan(in716);
    ck("c716 gamut flip grading dirty", p716.gradingDirty ? 1 : 0, 1);
    ck("c716 gamut mapping on", p716.gamutMapping ? 1 : 0, 1);
    ck("c716 gamut flip bloom clean", p716.bloomDirty ? 1 : 0, 0);
    t716.commit();
    // D-C716-4 consumer
    ck("c716 status key present", t716.status().find("shell.viewport.post_process_dirty_key_status") != std::string::npos ? 1 : 0, 1);
    ck("c716 ok716", pd::postProcessDirtyKeyOk716() ? 1 : 0, 1);
    ck("c716 cmake lists policy", countText716(slurp("CMakeLists.txt"), "PostProcessDirtyKeyPolicy.h"), 1);
    ck("c716 stub includes policy", countText716(slurp("tools/linkpoint_base_stub.cpp"), "#include \"linkpoint_linux/PostProcessDirtyKeyPolicy.h\""), 1);
    ck("c716 harness includes policy", countText716(slurp("tools/build_manifest_harness.cpp"), "#include \"linkpoint_linux/PostProcessDirtyKeyPolicy.h\""), 1);
    ck("c716 doc exists", slurp("docs/C716-POST-PROCESS-DIRTY-KEY-PARAMETERS.md").empty() ? 0 : 1, 1);
    int64_t v716 = 0;
    ck("c716 abi cycle rc", lp_c716_postdirty_constant(1, &v716), LP_OK);
    ck("c716 abi cycle", v716, 716);
    ck("c716 abi decisions rc", lp_c716_postdirty_constant(2, &v716), LP_OK);
    ck("c716 abi decisions", v716, 4);
    ck("c716 abi settle rc", lp_c716_postdirty_constant(3, &v716), LP_OK);
    ck("c716 abi settle", v716, 200000000LL);
    ck("c716 abi bad", lp_c716_postdirty_constant(99, &v716), LP_INVALID_ARGUMENT);
    ck("c716 abi null", lp_c716_postdirty_constant(0, nullptr), LP_INVALID_ARGUMENT);
    const char* str716 = nullptr;
    ck("c716 abi string rc", lp_c716_postdirty_string(2, &str716), LP_OK);
    cks("c716 abi string val", str716, "post_process_dirty_key_status");
    ck("c716 abi string bad", lp_c716_postdirty_string(9, &str716), LP_INVALID_ARGUMENT);
    int32_t dd716 = 0;
    for (int k = 0; k < 4; k++) {
      ck("c716 abi decision rc", lp_c716_postdirty_decision(k, &dd716), LP_OK);
      ck("c716 abi decision", dd716, 1); }
    ck("c716 abi decision bad", lp_c716_postdirty_decision(9, &dd716), LP_INVALID_ARGUMENT);
    ck("c716 abi plan all", lp_c716_postdirty_plan(1,1,1,1,1,1,1,1,1,1,&dd716), LP_OK);
    ck("c716 abi plan all val", dd716, 1);
    ck("c716 abi plan missing", lp_c716_postdirty_plan(1,1,1,1,1,1,1,1,1,0,&dd716), LP_OK);
    ck("c716 abi plan missing val", dd716, 0);
    t716.teardown();
    ck("c716 teardown counters", t716.gradingRebuilds() + t716.bloomApplies() + t716.deferredUltraFrames(), 0);
    ck("c716 torn down", t716.tornDown() ? 1 : 0, 1);
    ck("c716 teardown applied cleared", t716.hasAppliedColorGrading() ? 1 : 0, 0);
  }


  {
    namespace sr = linkpoint::sealedreason;
    auto countText717 = [](const std::string& text, const char* needle) {
      int n = 0; size_t pos = 0;
      while ((pos = text.find(needle, pos)) != std::string::npos) { ++n; ++pos; }
      return n; };
    ck("c717 cycle", sr::kCycle, 717);
    ck("c717 decisions", sr::kDecisions, 4);
    ck("c717 detail cap", sr::kDetailCapChars, 240);
    ck("c717 login variants", sr::kLoginVariantCount, 27);
    cks("c717 status object", sr::kStatusObjectName, "sealed_reason_status");
    cks("c717 status key", sr::kStatusKey, "shell.session.sealed_reason_status");
    // D-C717-1 taxonomy: stable codes, unknown=0, append-only ends
    ck("c717 login unknown 0", static_cast<int>(sr::LoginCode::Unknown), 0);
    ck("c717 login generic 27", static_cast<int>(sr::LoginCode::Generic), 27);
    ck("c717 disconnect other end", static_cast<int>(sr::DisconnectCode::Other), 8);
    ck("c717 notice generic end", static_cast<int>(sr::NoticeCode::Generic), 10);
    ck("c717 recovery custom end", static_cast<int>(sr::RecoveryCode::Custom), 2);
    ck("c717 upload custom end", static_cast<int>(sr::UploadCode::Custom), 3);
    ck("c717 max login", sr::maxKnownCode(sr::Family::Login), 27);
    ck("c717 max disconnect", sr::maxKnownCode(sr::Family::Disconnect), 8);
    ck("c717 known login", sr::isKnown(sr::login(sr::LoginCode::Timeout)) ? 1 : 0, 1);
    ck("c717 future login", sr::isFutureCode({sr::Family::Login, 28, {}}) ? 1 : 0, 1);
    ck("c717 negative not known", sr::isKnown({sr::Family::Login, -1, {}}) ? 1 : 0, 0);
    cks("c717 family login", sr::familyName(sr::Family::Login), "login");
    cks("c717 family upload", sr::familyName(sr::Family::Upload), "upload");
    // D-C717-2 exhaustive mapper keys/actions/placeholders
    auto key717 = [](sr::Reason r) { return sr::render(r).messageKey; };
    cks("c717 key mfa", key717(sr::login(sr::LoginCode::MfaChallenge)).c_str(), "reason.login.mfa_challenge");
    cks("c717 key bad cred", key717(sr::login(sr::LoginCode::BadCredentials)).c_str(), "reason.login.bad_credentials");
    cks("c717 key tos not accepted", key717(sr::login(sr::LoginCode::TosNotAccepted)).c_str(), "reason.login.tos_not_accepted");
    cks("c717 key kicked", key717(sr::disconnect(sr::DisconnectCode::KickedByGrid)).c_str(), "reason.disconnect.kicked_by_grid");
    cks("c717 key rlva", key717(sr::notice(sr::NoticeCode::RlvaRestriction)).c_str(), "reason.notice.rlva_restriction");
    cks("c717 key retries", key717(sr::recovery(sr::RecoveryCode::RetriesExhausted)).c_str(), "reason.recovery.retries_exhausted");
    cks("c717 key upload quote", key717(sr::upload(sr::UploadCode::Quote)).c_str(), "reason.upload.quote");
    cks("c717 key unknown", key717(sr::login(sr::LoginCode::Unknown)).c_str(), "reason.login.unknown");
    ck("c717 action mfa", sr::render(sr::login(sr::LoginCode::MfaFailed)).action == sr::Action::MfaFlow ? 1 : 0, 1);
    ck("c717 action tos", sr::render(sr::login(sr::LoginCode::TosRequired)).action == sr::Action::TosFlow ? 1 : 0, 1);
    ck("c717 action update", sr::render(sr::login(sr::LoginCode::UpdateRequired)).action == sr::Action::UpdateFlow ? 1 : 0, 1);
    ck("c717 action focus validation", sr::render(sr::login(sr::LoginCode::ValidationPassword)).action == sr::Action::FocusField ? 1 : 0, 1);
    ck("c717 action retry timeout", sr::render(sr::login(sr::LoginCode::Timeout)).action == sr::Action::Retry ? 1 : 0, 1);
    ck("c717 action dismiss kicked", sr::render(sr::disconnect(sr::DisconnectCode::KickedByGrid)).action == sr::Action::Dismiss ? 1 : 0, 1);
    ck("c717 ph http", sr::render(sr::login(sr::LoginCode::HttpStatus)).placeholderMask, sr::kPhStatus | sr::kPhHost);
    ck("c717 ph timeout", sr::render(sr::login(sr::LoginCode::Timeout)).placeholderMask, sr::kPhSeconds | sr::kPhHost);
    ck("c717 ph too large", sr::render(sr::login(sr::LoginCode::ResponseTooLarge)).placeholderMask, sr::kPhMaxBytes);
    ck("c717 ph tos grid", sr::render(sr::login(sr::LoginCode::TosNotAccepted)).placeholderMask, sr::kPhGridLabel);
    ck("c717 ph redirect host", sr::render(sr::login(sr::LoginCode::RedirectCrossDomain)).placeholderMask, sr::kPhHost);
    ck("c717 ph none bad cred", sr::render(sr::login(sr::LoginCode::BadCredentials)).placeholderMask, 0);
    // every known variant maps to a distinct non-empty key
    for (int fam = 0; fam < 5; fam++) {
      auto f717 = static_cast<sr::Family>(fam);
      std::string seen717;
      int distinct717 = 1;
      for (int code = 0; code <= sr::maxKnownCode(f717); code++) {
        std::string k = key717({f717, code, {}});
        if (k.empty() || seen717.find("|" + k + "|") != std::string::npos) distinct717 = 0;
        seen717 += "|" + k + "|";
      }
      ck("c717 distinct keys per family", distinct717, 1);
    }
    // future/negative code -> family generic, D1
    sr::Params p717; p717.detail = "raw english detail"; p717.debugMessage = "dbg";
    auto fut717 = sr::render({sr::Family::Disconnect, 99, p717});
    cks("c717 future generic key", fut717.messageKey.c_str(), "reason.disconnect.generic");
    ck("c717 future flag", fut717.futureCode ? 1 : 0, 1);
    ck("c717 future detail diagnostics", fut717.detailPlacement == sr::DetailPlacement::DiagnosticsOnly ? 1 : 0, 1);
    ck("c717 future debug not rendered", fut717.debugRendered ? 1 : 0, 0);
    ck("c717 future action dismiss", fut717.action == sr::Action::Dismiss ? 1 : 0, 1);
    cks("c717 negative generic", key717({sr::Family::Notice, -3, {}}).c_str(), "reason.notice.generic");
    auto gen717 = sr::render(sr::login(sr::LoginCode::Generic, p717));
    cks("c717 generic key", gen717.messageKey.c_str(), "reason.login.generic");
    ck("c717 generic detail diagnostics", gen717.detailPlacement == sr::DetailPlacement::DiagnosticsOnly ? 1 : 0, 1);
    auto cust717 = sr::render(sr::recovery(sr::RecoveryCode::Custom, p717));
    ck("c717 custom detail diagnostics", cust717.detailPlacement == sr::DetailPlacement::DiagnosticsOnly ? 1 : 0, 1);
    // D-C717-3 detail discipline
    auto kicked717 = sr::render(sr::disconnect(sr::DisconnectCode::KickedByGrid, p717));
    ck("c717 kicked detail quoted", kicked717.detailPlacement == sr::DetailPlacement::QuotedSecondary ? 1 : 0, 1);
    cks("c717 kicked detail kept", kicked717.detail.c_str(), "raw english detail");
    ck("c717 kicked debug not rendered", kicked717.debugRendered ? 1 : 0, 0);
    auto crit717 = sr::render(sr::login(sr::LoginCode::CriticalMessage, p717));
    ck("c717 critical detail quoted", crit717.detailPlacement == sr::DetailPlacement::QuotedSecondary ? 1 : 0, 1);
    auto refused717 = sr::render(sr::login(sr::LoginCode::GridRefused, p717));
    ck("c717 refused detail quoted", refused717.detailPlacement == sr::DetailPlacement::QuotedSecondary ? 1 : 0, 1);
    auto plain717 = sr::render(sr::login(sr::LoginCode::BadCredentials, p717));
    ck("c717 plain detail diagnostics", plain717.detailPlacement == sr::DetailPlacement::DiagnosticsOnly ? 1 : 0, 1);
    ck("c717 detail never drives action", plain717.action == sr::Action::FocusField ? 1 : 0, 1);
    sr::Params blank717; blank717.detail = "   ";
    auto blankPlan717 = sr::render(sr::disconnect(sr::DisconnectCode::KickedByGrid, blank717));
    ck("c717 blank detail none", blankPlan717.detailPlacement == sr::DetailPlacement::None ? 1 : 0, 1);
    ck("c717 blank detail empty", blankPlan717.detail.empty() ? 1 : 0, 1);
    cks("c717 sanitize controls", sr::sanitizeDetail("a\tb\nc").c_str(), "a b c");
    cks("c717 sanitize trim", sr::sanitizeDetail("  hi  ").c_str(), "hi");
    ck("c717 sanitize cap", static_cast<long long>(sr::sanitizeDetail(std::string(500, 'x')).size()), 240);
    ck("c717 sanitize empty", sr::sanitizeDetail(" \t ").empty() ? 1 : 0, 1);
    // legacy shim D2/D3
    ck("c717 legacy empty unknown", sr::classifyLegacyDisconnect("").code, 0);
    ck("c717 legacy blank unknown", sr::classifyLegacyDisconnect("   ").code, 0);
    ck("c717 legacy sim", sr::classifyLegacyDisconnect("Simulator is not responding").code,
       static_cast<int>(sr::DisconnectCode::SimulatorUnresponsive));
    ck("c717 legacy region", sr::classifyLegacyDisconnect("Region is not responding").code,
       static_cast<int>(sr::DisconnectCode::SimulatorUnresponsive));
    ck("c717 legacy event queue", sr::classifyLegacyDisconnect("Event queue stalled").code,
       static_cast<int>(sr::DisconnectCode::EventQueueUnresponsive));
    ck("c717 legacy caps", sr::classifyLegacyDisconnect("Capabilities unreachable").code,
       static_cast<int>(sr::DisconnectCode::CapabilitiesUnreachable));
    ck("c717 legacy kicked", sr::classifyLegacyDisconnect("You have been kicked from the region").code,
       static_cast<int>(sr::DisconnectCode::KickedByGrid));
    ck("c717 legacy other", sr::classifyLegacyDisconnect("something else entirely").code,
       static_cast<int>(sr::DisconnectCode::Other));
    ck("c717 legacy family", sr::classifyLegacyDisconnect("Kicked").family == sr::Family::Disconnect ? 1 : 0, 1);
    // D-C717-4 consumer
    sr::Consumer c717;
    c717.present(sr::disconnect(sr::DisconnectCode::KickedByGrid, p717));
    c717.present({sr::Family::Login, 999, p717});
    c717.presentLegacy("Event queue stalled");
    ck("c717 presented", c717.presented(), 3);
    ck("c717 future count", c717.future(), 1);
    ck("c717 quoted count", c717.quoted(), 1);
    ck("c717 diagnostics count", c717.diagnostics(), 2);
    ck("c717 legacy count", c717.legacy(), 1);
    ck("c717 status key present", c717.status().find("shell.session.sealed_reason_status") != std::string::npos ? 1 : 0, 1);
    ck("c717 ok717", sr::sealedReasonOk717() ? 1 : 0, 1);
    ck("c717 cmake lists policy", countText717(slurp("CMakeLists.txt"), "SealedReasonPolicy.h"), 1);
    ck("c717 stub includes policy", countText717(slurp("tools/linkpoint_base_stub.cpp"), "#include \"linkpoint_linux/SealedReasonPolicy.h\""), 1);
    ck("c717 harness includes policy", countText717(slurp("tools/build_manifest_harness.cpp"), "#include \"linkpoint_linux/SealedReasonPolicy.h\""), 1);
    ck("c717 doc exists", slurp("docs/C717-SEALED-REASON-PARAMETERS.md").empty() ? 0 : 1, 1);
    int64_t v717 = 0;
    ck("c717 abi cycle rc", lp_c717_sealedreason_constant(1, &v717), LP_OK);
    ck("c717 abi cycle", v717, 717);
    ck("c717 abi decisions rc", lp_c717_sealedreason_constant(2, &v717), LP_OK);
    ck("c717 abi decisions", v717, 4);
    ck("c717 abi cap rc", lp_c717_sealedreason_constant(3, &v717), LP_OK);
    ck("c717 abi cap", v717, 240);
    ck("c717 abi bad", lp_c717_sealedreason_constant(99, &v717), LP_INVALID_ARGUMENT);
    ck("c717 abi null", lp_c717_sealedreason_constant(0, nullptr), LP_INVALID_ARGUMENT);
    const char* str717 = nullptr;
    ck("c717 abi string rc", lp_c717_sealedreason_string(2, &str717), LP_OK);
    cks("c717 abi string val", str717, "sealed_reason_status");
    ck("c717 abi string bad", lp_c717_sealedreason_string(9, &str717), LP_INVALID_ARGUMENT);
    int32_t dd717 = 0;
    for (int k = 0; k < 4; k++) {
      ck("c717 abi decision rc", lp_c717_sealedreason_decision(k, &dd717), LP_OK);
      ck("c717 abi decision", dd717, 1); }
    ck("c717 abi decision bad", lp_c717_sealedreason_decision(9, &dd717), LP_INVALID_ARGUMENT);
    ck("c717 abi plan all", lp_c717_sealedreason_plan(1,1,1,1,1,1,1,1,1,1,&dd717), LP_OK);
    ck("c717 abi plan all val", dd717, 1);
    ck("c717 abi plan missing", lp_c717_sealedreason_plan(1,1,1,1,1,1,1,1,1,0,&dd717), LP_OK);
    ck("c717 abi plan missing val", dd717, 0);
    c717.teardown();
    ck("c717 teardown counters", c717.presented() + c717.future() + c717.legacy(), 0);
    ck("c717 torn down", c717.tornDown() ? 1 : 0, 1);
    ck("c717 present after teardown", c717.present(sr::login(sr::LoginCode::Generic)).messageKey.empty() ? 1 : 0, 1);
  }

  {
    namespace af = linkpoint::accfmt;
    auto countText718 = [](const std::string& text, const char* needle) {
      int n = 0; size_t pos = 0;
      while ((pos = text.find(needle, pos)) != std::string::npos) { ++n; ++pos; }
      return n; };
    const double nan718 = std::numeric_limits<double>::quiet_NaN();
    const double inf718 = std::numeric_limits<double>::infinity();
    ck("c718 cycle", af::kCycle, 718);
    ck("c718 decisions", af::kDecisions, 4);
    ck("c718 max places", af::kMaxDecimalPlaces, 9);
    cks("c718 status object", af::kStatusObjectName, "accessible_value_formatter_status");
    cks("c718 status key", af::kStatusKey, "shell.a11y.accessible_value_formatter_status");
    // D-C718-1 saturating core
    ck("c718 round down", af::saturatingRoundedInt(128.4).value, 128);
    ck("c718 round up", af::saturatingRoundedInt(128.6).value, 129);
    ck("c718 round half away pos", af::saturatingRoundedInt(2.5).value, 3);
    ck("c718 round half away neg", af::saturatingRoundedInt(-2.5).value, -3);
    ck("c718 round zero", af::saturatingRoundedInt(0.0).value, 0);
    ck("c718 round neg zero", af::saturatingRoundedInt(-0.0).value, 0);
    ck("c718 nan value", af::saturatingRoundedInt(nan718).value, 0);
    ck("c718 nan class", af::saturatingRoundedInt(nan718).cls == af::Class::NaN ? 1 : 0, 1);
    ck("c718 inf high", af::saturatingRoundedInt(inf718).value, std::numeric_limits<int64_t>::max());
    ck("c718 inf high class", af::saturatingRoundedInt(inf718).cls == af::Class::SaturatedHigh ? 1 : 0, 1);
    ck("c718 inf low", af::saturatingRoundedInt(-inf718).value, std::numeric_limits<int64_t>::min());
    ck("c718 inf low class", af::saturatingRoundedInt(-inf718).cls == af::Class::SaturatedLow ? 1 : 0, 1);
    ck("c718 huge finite high", af::saturatingRoundedInt(1e30).cls == af::Class::SaturatedHigh ? 1 : 0, 1);
    ck("c718 huge finite low", af::saturatingRoundedInt(-1e30).cls == af::Class::SaturatedLow ? 1 : 0, 1);
    ck("c718 in-range large normal", af::saturatingRoundedInt(4.0e18).cls == af::Class::Normal ? 1 : 0, 1);
    ck("c718 in-range large value", af::saturatingRoundedInt(4.0e18).value, 4000000000000000000LL);
    cks("c718 class name nan", af::className(af::Class::NaN), "nan");
    cks("c718 class name high", af::className(af::Class::SaturatedHigh), "saturated_high");
    // D-C718-2 integer formatters (Apple 9296a0a8 vectors verbatim)
    cks("c718 percent 75", af::formatPercent(0.75).text.c_str(), "75%");
    cks("c718 percent 0", af::formatPercent(0.0).text.c_str(), "0%");
    cks("c718 percent 100", af::formatPercent(1.0).text.c_str(), "100%");
    cks("c718 percent nan", af::formatPercent(nan718).text.c_str(), "0%");
    ck("c718 percent nan class", af::formatPercent(nan718).cls == af::Class::NaN ? 1 : 0, 1);
    cks("c718 percent inf saturated", af::formatPercent(inf718).text.c_str(),
        (std::to_string(std::numeric_limits<int64_t>::max()) + "%").c_str());
    cks("c718 degrees 15", af::formatDegrees(15.0).text.c_str(), "15\xC2\xB0");
    cks("c718 degrees neg", af::formatDegrees(-28.4).text.c_str(), "-28\xC2\xB0");
    ck("c718 degrees inf class", af::formatDegrees(inf718).cls == af::Class::SaturatedHigh ? 1 : 0, 1);
    cks("c718 megabytes", af::formatMegabytes(256.0).text.c_str(), "256 MB");
    ck("c718 megabytes neg inf class", af::formatMegabytes(-inf718).cls == af::Class::SaturatedLow ? 1 : 0, 1);
    cks("c718 integer raw", af::formatInteger(120000.0).text.c_str(), "120000");
    ck("c718 integer 1e30 class", af::formatInteger(1e30).cls == af::Class::SaturatedHigh ? 1 : 0, 1);
    cks("c718 whole meters down", af::formatWholeMeters(128.4).text.c_str(), "128 m");
    cks("c718 whole meters up", af::formatWholeMeters(128.6).text.c_str(), "129 m");
    cks("c718 whole meters nan", af::formatWholeMeters(nan718).text.c_str(), "0 m");
    // D-C718-3 decimal formatters
    ck("c718 clamp places hi", af::clampPlaces(100), 9);
    ck("c718 clamp places lo", af::clampPlaces(-3), 0);
    ck("c718 clamp places mid", af::clampPlaces(3), 3);
    cks("c718 decimal default", af::formatDecimal(0.5).text.c_str(), "0.500");
    cks("c718 decimal places 100", af::formatDecimal(0.5, 100).text.c_str(), "0.500000000");
    ck("c718 decimal places clamped flag", af::formatDecimal(0.5, 100).placesClamped ? 1 : 0, 1);
    ck("c718 decimal places unclamped flag", af::formatDecimal(0.5, 3).placesClamped ? 1 : 0, 0);
    cks("c718 decimal places 0", af::formatDecimal(0.6, 0).text.c_str(), "1");
    cks("c718 decimal neg places", af::formatDecimal(0.6, -2).text.c_str(), "1");
    cks("c718 decimal nan zero", af::formatDecimal(nan718, 2).text.c_str(), "0.00");
    ck("c718 decimal nan class", af::formatDecimal(nan718, 2).cls == af::Class::NaN ? 1 : 0, 1);
    cks("c718 decimal inf zero", af::formatDecimal(inf718, 1).text.c_str(), "0.0");
    ck("c718 decimal inf class", af::formatDecimal(inf718, 1).cls == af::Class::SaturatedHigh ? 1 : 0, 1);
    cks("c718 decimal neg inf zero", af::formatDecimal(-inf718, 1).text.c_str(), "0.0");
    ck("c718 decimal neg inf class", af::formatDecimal(-inf718, 1).cls == af::Class::SaturatedLow ? 1 : 0, 1);
    cks("c718 decimal neg zero", af::formatDecimal(-0.0, 2).text.c_str(), "0.00");
    cks("c718 decimal tiny neg", af::formatDecimal(-0.001, 2).text.c_str(), "0.00");
    cks("c718 millimeters", af::formatMillimeters(64.04).text.c_str(), "64.0 mm");
    cks("c718 seconds", af::formatSeconds(1.54).text.c_str(), "1.5 s");
    cks("c718 degrees decimal", af::formatDegreesDecimal(45.3).text.c_str(), "45.3\xC2\xB0");
    cks("c718 signed meters zero", af::formatSignedMeters(0.0).text.c_str(), "+0.00 m");
    cks("c718 signed meters pos", af::formatSignedMeters(0.25).text.c_str(), "+0.25 m");
    cks("c718 signed meters neg", af::formatSignedMeters(-0.15).text.c_str(), "-0.15 m");
    cks("c718 signed meters nan", af::formatSignedMeters(nan718).text.c_str(), "+0.00 m");
    // D-C718-4 consumer
    af::Consumer c718;
    c718.present(af::formatPercent(0.5));
    c718.present(af::formatPercent(nan718));
    c718.present(af::formatDegrees(inf718));
    c718.present(af::formatDecimal(0.5, 100));
    ck("c718 formatted count", c718.formatted(), 4);
    ck("c718 nan count", c718.nan(), 1);
    ck("c718 saturated count", c718.saturated(), 1);
    ck("c718 places clamped count", c718.placesClamped(), 1);
    ck("c718 status key present", c718.status().find("shell.a11y.accessible_value_formatter_status") != std::string::npos ? 1 : 0, 1);
    ck("c718 ok718", af::accessibleValueFormatterOk718() ? 1 : 0, 1);
    ck("c718 cmake lists policy", countText718(slurp("CMakeLists.txt"), "AccessibleValueFormatterPolicy.h"), 1);
    ck("c718 stub includes policy", countText718(slurp("tools/linkpoint_base_stub.cpp"), "#include \"linkpoint_linux/AccessibleValueFormatterPolicy.h\""), 1);
    ck("c718 harness includes policy", countText718(slurp("tools/build_manifest_harness.cpp"), "#include \"linkpoint_linux/AccessibleValueFormatterPolicy.h\""), 1);
    ck("c718 doc exists", slurp("docs/C718-ACCESSIBLE-VALUE-FORMATTER-PARAMETERS.md").empty() ? 0 : 1, 1);
    int64_t v718 = 0;
    ck("c718 abi cycle rc", lp_c718_accfmt_constant(1, &v718), LP_OK);
    ck("c718 abi cycle", v718, 718);
    ck("c718 abi decisions rc", lp_c718_accfmt_constant(2, &v718), LP_OK);
    ck("c718 abi decisions", v718, 4);
    ck("c718 abi places rc", lp_c718_accfmt_constant(3, &v718), LP_OK);
    ck("c718 abi places", v718, 9);
    ck("c718 abi bad", lp_c718_accfmt_constant(99, &v718), LP_INVALID_ARGUMENT);
    ck("c718 abi null", lp_c718_accfmt_constant(0, nullptr), LP_INVALID_ARGUMENT);
    const char* str718 = nullptr;
    ck("c718 abi string rc", lp_c718_accfmt_string(2, &str718), LP_OK);
    cks("c718 abi string val", str718, "accessible_value_formatter_status");
    ck("c718 abi string bad", lp_c718_accfmt_string(9, &str718), LP_INVALID_ARGUMENT);
    int32_t dd718 = 0;
    for (int k = 0; k < 4; k++) {
      ck("c718 abi decision rc", lp_c718_accfmt_decision(k, &dd718), LP_OK);
      ck("c718 abi decision", dd718, 1); }
    ck("c718 abi decision bad", lp_c718_accfmt_decision(9, &dd718), LP_INVALID_ARGUMENT);
    ck("c718 abi plan all", lp_c718_accfmt_plan(1,1,1,1,1,1,1,1,1,1,&dd718), LP_OK);
    ck("c718 abi plan all val", dd718, 1);
    ck("c718 abi plan missing", lp_c718_accfmt_plan(1,1,1,1,1,1,1,1,1,0,&dd718), LP_OK);
    ck("c718 abi plan missing val", dd718, 0);
    c718.teardown();
    ck("c718 teardown counters", c718.formatted() + c718.nan() + c718.saturated(), 0);
    ck("c718 torn down", c718.tornDown() ? 1 : 0, 1);
    ck("c718 present after teardown", c718.present(af::formatPercent(0.5)).text.empty() ? 1 : 0, 1);
  }

  {
    namespace bl = linkpoint::boundedloader;
    auto countText719 = [](const std::string& text, const char* needle) {
      int n = 0; size_t pos = 0;
      while ((pos = text.find(needle, pos)) != std::string::npos) { ++n; ++pos; }
      return n; };
    ck("c719 cycle", bl::kCycle, 719);
    ck("c719 decisions", bl::kDecisions, 4);
    ck("c719 max bounded", bl::kMaxBoundedMs, 4499);
    ck("c719 crystal cycle", bl::kCrystalCycleMs, 2600);
    cks("c719 status object", bl::kStatusObjectName, "bounded_loader_close_guard_status");
    cks("c719 status key", bl::kStatusKey, "shell.appearance.bounded_loader_close_guard_status");
    // D-C719-1 site plan (Android ffd685ee three sites)
    bl::SiteContext beside719;
    for (bl::Site s : {bl::Site::SyncButton, bl::Site::HydratingBanner,
                       bl::Site::SyncProgressBanner}) {
      bl::LoaderPlan p = bl::planLoader(s, beside719);
      ck("c719 site bounded", p.bounded ? 1 : 0, 1);
      ck("c719 site iterations", p.iterations, 1);
      ck("c719 site cycle", p.cycleMs, 2600);
      ck("c719 site settle", p.settleConverged ? 1 : 0, 1);
      ck("c719 site animate", p.animate ? 1 : 0, 1);
      ck("c719 site unclamped", p.clampedCycle ? 1 : 0, 0);
    }
    ck("c719 body shape site", bl::isBodyShapeSite(bl::Site::SyncButton) ? 1 : 0, 1);
    ck("c719 splash not body shape", bl::isBodyShapeSite(bl::Site::SplashNonInteractive) ? 1 : 0, 0);
    bl::SiteContext splash719; splash719.besideInteractive = false; splash719.persistent = false;
    bl::LoaderPlan sp719 = bl::planLoader(bl::Site::SplashNonInteractive, splash719);
    ck("c719 splash unbounded", sp719.bounded ? 1 : 0, 0);
    ck("c719 splash loops", sp719.iterations, -1);
    cks("c719 splash reason", sp719.reason, "unbounded_noninteractive_splash");
    bl::LoaderPlan ob719 = bl::planLoader(bl::Site::OtherBesideInteractive, beside719);
    ck("c719 other beside bounded", ob719.bounded ? 1 : 0, 1);
    bl::SiteContext persist719; persist719.besideInteractive = false; persist719.persistent = true;
    ck("c719 persistent bounded", bl::planLoader(bl::Site::OtherPersistentBanner, persist719).bounded ? 1 : 0, 1);
    bl::SiteContext long719; long719.requestedCycleMs = 9000;
    bl::LoaderPlan lp719 = bl::planLoader(bl::Site::SyncButton, long719);
    ck("c719 long cycle clamped ms", lp719.cycleMs, 4499);
    ck("c719 long cycle clamped flag", lp719.clampedCycle ? 1 : 0, 1);
    bl::SiteContext zero719; zero719.requestedCycleMs = 0;
    ck("c719 zero cycle default", bl::planLoader(bl::Site::SyncButton, zero719).cycleMs, 2600);
    ck("c719 zero cycle flag", bl::planLoader(bl::Site::SyncButton, zero719).clampedCycle ? 1 : 0, 1);
    bl::SiteContext neg719; neg719.requestedCycleMs = -5;
    ck("c719 neg cycle default", bl::planLoader(bl::Site::SyncButton, neg719).cycleMs, 2600);
    bl::SiteContext rm719; rm719.reducedMotion = true;
    bl::LoaderPlan rmp719 = bl::planLoader(bl::Site::HydratingBanner, rm719);
    ck("c719 reduced no animate", rmp719.animate ? 1 : 0, 0);
    ck("c719 reduced iterations", rmp719.iterations, 0);
    ck("c719 reduced settled frame", rmp719.settleConverged ? 1 : 0, 1);
    cks("c719 reduced reason", rmp719.reason, "reduced_motion_converged");
    // D-C719-2 bounded run lifecycle
    bl::BoundedRun run719;
    run719.plan = bl::planLoader(bl::Site::SyncProgressBanner, beside719);
    ck("c719 run idle before", run719.isIdle() ? 1 : 0, 1);
    ck("c719 run start", run719.start(7, 1000) ? 1 : 0, 1);
    ck("c719 run running", run719.isIdle() ? 1 : 0, 0);
    ck("c719 run same gen no restart", run719.start(7, 2000) ? 1 : 0, 0);
    ck("c719 run tick early", run719.tick(3599) ? 1 : 0, 0);
    ck("c719 run tick settle", run719.tick(3600) ? 1 : 0, 1);
    ck("c719 run idle after", run719.isIdle() ? 1 : 0, 1);
    ck("c719 run settle once", run719.tick(9999) ? 1 : 0, 0);
    ck("c719 run new gen restart", run719.start(8, 10000) ? 1 : 0, 1);
    ck("c719 run clock skew no settle", run719.tick(9000) ? 1 : 0, 0);
    run719.reset();
    ck("c719 run reset idle", run719.isIdle() ? 1 : 0, 1);
    ck("c719 run reset gen", run719.generation, 0);
    bl::BoundedRun rmRun719;
    rmRun719.plan = rmp719;
    ck("c719 reduced run start", rmRun719.start(1, 0) ? 1 : 0, 1);
    ck("c719 reduced run settled", rmRun719.isIdle() ? 1 : 0, 1);
    // D-C719-3 live close guard
    bl::CloseGuard g719;
    bl::LiveCloseState clean719;
    ck("c719 clean closes", g719.requestClose(clean719).outcome == bl::CloseOutcome::Close ? 1 : 0, 1);
    bl::LiveCloseState dirty719; dirty719.dirtyShape = true;
    ck("c719 dirty confirms", g719.requestClose(dirty719).outcome == bl::CloseOutcome::ConfirmDiscard ? 1 : 0, 1);
    ck("c719 confirm pending", g719.confirmPending() ? 1 : 0, 1);
    ck("c719 confirm dedupe", g719.requestClose(dirty719).outcome == bl::CloseOutcome::ConfirmAlreadyPending ? 1 : 0, 1);
    ck("c719 cancel clears", g719.answerCancel() ? 1 : 0, 1);
    ck("c719 cancel twice", g719.answerCancel() ? 1 : 0, 0);
    ck("c719 dirty confirms again", g719.requestClose(dirty719).outcome == bl::CloseOutcome::ConfirmDiscard ? 1 : 0, 1);
    ck("c719 discard clears", g719.answerDiscard() ? 1 : 0, 1);
    bl::LiveCloseState sync719; sync719.syncActive = true; sync719.dirtyShape = true;
    bl::CloseDecision sd719 = g719.requestClose(sync719);
    ck("c719 sync outranks dirty", sd719.outcome == bl::CloseOutcome::BlockedSyncActive ? 1 : 0, 1);
    ck("c719 blocked announced", sd719.announceBlocked ? 1 : 0, 1);
    ck("c719 blocked no confirm", g719.confirmPending() ? 1 : 0, 0);
    bl::LiveCloseState stale719;
    stale719.dirtyShape = true; stale719.liveGeneration = 2;
    stale719.snapshotGeneration = 1; stale719.snapshotDirtyShape = false;
    bl::CloseDecision std719 = g719.requestClose(stale719);
    ck("c719 live dirty wins over snapshot", std719.outcome == bl::CloseOutcome::ConfirmDiscard ? 1 : 0, 1);
    ck("c719 stale counted in decision", std719.staleSnapshotIgnored ? 1 : 0, 1);
    g719.answerCancel();
    bl::LiveCloseState staleClean719;
    staleClean719.liveGeneration = 3; staleClean719.snapshotGeneration = 2;
    staleClean719.snapshotDirtyShape = true;
    bl::CloseDecision sc719 = g719.requestClose(staleClean719);
    ck("c719 live clean wins over snapshot", sc719.outcome == bl::CloseOutcome::Close ? 1 : 0, 1);
    ck("c719 stale clean flagged", sc719.staleSnapshotIgnored ? 1 : 0, 1);
    bl::LiveCloseState same719; same719.liveGeneration = 4; same719.snapshotGeneration = 4;
    ck("c719 same gen not stale", g719.requestClose(same719).staleSnapshotIgnored ? 1 : 0, 0);
    cks("c719 outcome name blocked", bl::closeOutcomeName(bl::CloseOutcome::BlockedSyncActive), "blocked_sync_active");
    cks("c719 outcome name confirm", bl::closeOutcomeName(bl::CloseOutcome::ConfirmDiscard), "confirm_discard");
    // D-C719-4 consumer
    bl::Consumer c719;
    c719.present(bl::Site::SyncButton, beside719);
    c719.present(bl::Site::SplashNonInteractive, splash719);
    c719.present(bl::Site::HydratingBanner, long719);
    c719.present(bl::Site::SyncProgressBanner, rm719);
    ck("c719 planned count", c719.planned(), 4);
    ck("c719 bounded count", c719.bounded(), 3);
    ck("c719 clamped count", c719.clamped(), 1);
    ck("c719 reduced count", c719.reducedMotion(), 1);
    c719.requestClose(sync719);
    c719.requestClose(dirty719);
    c719.requestClose(dirty719);
    c719.answerDiscard();
    c719.requestClose(clean719);
    ck("c719 close requests", c719.closeRequests(), 4);
    ck("c719 blocked count", c719.blockedSync(), 1);
    ck("c719 confirms count", c719.confirms(), 1);
    ck("c719 confirm dupes", c719.confirmDupes(), 1);
    ck("c719 closed count", c719.closed(), 1);
    ck("c719 status key present", c719.status().find("shell.appearance.bounded_loader_close_guard_status") != std::string::npos ? 1 : 0, 1);
    ck("c719 ok719", bl::boundedLoaderCloseGuardOk719() ? 1 : 0, 1);
    ck("c719 cmake lists policy", countText719(slurp("CMakeLists.txt"), "BoundedLoaderCloseGuardPolicy.h"), 1);
    ck("c719 stub includes policy", countText719(slurp("tools/linkpoint_base_stub.cpp"), "#include \"linkpoint_linux/BoundedLoaderCloseGuardPolicy.h\""), 1);
    ck("c719 harness includes policy", countText719(slurp("tools/build_manifest_harness.cpp"), "#include \"linkpoint_linux/BoundedLoaderCloseGuardPolicy.h\""), 1);
    ck("c719 doc exists", slurp("docs/C719-BOUNDED-LOADER-CLOSE-GUARD-PARAMETERS.md").empty() ? 0 : 1, 1);
    int64_t v719 = 0;
    ck("c719 abi cycle rc", lp_c719_boundedloader_constant(1, &v719), LP_OK);
    ck("c719 abi cycle", v719, 719);
    ck("c719 abi decisions rc", lp_c719_boundedloader_constant(2, &v719), LP_OK);
    ck("c719 abi decisions", v719, 4);
    ck("c719 abi max rc", lp_c719_boundedloader_constant(3, &v719), LP_OK);
    ck("c719 abi max", v719, 4499);
    ck("c719 abi bad", lp_c719_boundedloader_constant(99, &v719), LP_INVALID_ARGUMENT);
    ck("c719 abi null", lp_c719_boundedloader_constant(0, nullptr), LP_INVALID_ARGUMENT);
    const char* str719 = nullptr;
    ck("c719 abi string rc", lp_c719_boundedloader_string(2, &str719), LP_OK);
    cks("c719 abi string val", str719, "bounded_loader_close_guard_status");
    ck("c719 abi string bad", lp_c719_boundedloader_string(9, &str719), LP_INVALID_ARGUMENT);
    int32_t dd719 = 0;
    for (int k = 0; k < 4; k++) {
      ck("c719 abi decision rc", lp_c719_boundedloader_decision(k, &dd719), LP_OK);
      ck("c719 abi decision", dd719, 1); }
    ck("c719 abi decision bad", lp_c719_boundedloader_decision(9, &dd719), LP_INVALID_ARGUMENT);
    ck("c719 abi plan all", lp_c719_boundedloader_plan(1,1,1,1,1,1,1,1,1,1,&dd719), LP_OK);
    ck("c719 abi plan all val", dd719, 1);
    ck("c719 abi plan missing", lp_c719_boundedloader_plan(1,1,1,1,1,1,1,1,1,0,&dd719), LP_OK);
    ck("c719 abi plan missing val", dd719, 0);
    c719.teardown();
    ck("c719 teardown counters", c719.planned() + c719.closeRequests() + c719.blockedSync(), 0);
    ck("c719 torn down", c719.tornDown() ? 1 : 0, 1);
    ck("c719 close after teardown blocked", c719.requestClose(clean719).outcome == bl::CloseOutcome::BlockedSyncActive ? 1 : 0, 1);
  }


  { /* c720 locale collation sort */
    namespace lc = linkpoint::localecollation;
    ck("c720 cycle", lc::kCycle, 720);
    ck("c720 decisions", lc::kDecisions, 4);
    ck("c720 sites", lc::kSorterSites, 19);
    ck("c720 strength", lc::kStrengthSecondary, 2);
    cks("c720 status object", lc::kStatusObjectName, "locale_collation_sort_status");
    cks("c720 status key", lc::kStatusKey, "shell.i18n.locale_collation_sort_status");
    ck("c720 ok720", lc::localeCollationOk720() ? 1 : 0, 1);
    /* D-C720-1 comparator pairs: {a,b,sign} */
    struct Pair720 { const char* a; const char* b; int sign; };
    const Pair720 pairs720[] = {
      {"apple","Apple",0},{"APPLE","apple",0},{"apple","banana",-1},
      {"banana","apple",1},{"resume","r\xC3\xA9sum\xC3\xA9",-1},
      {"r\xC3\xA9sum\xC3\xA9","resume",1},
      {"\xC3\x84ra","Beta",-1},{"Beta","\xC3\x84ra",1},
      {"Apfel","\xC3\x84pfel",-1},{"Zebra","\xC3\x84ra",1},
      {"oeuvre","\xC5\x93uvre",-1},{"strasse","stra\xC3\x9F" "e",-1},
      {"nino","ni\xC3\xB1o",-1},{"cote","c\xC3\xB4t\xC3\xA9",-1},
      {"","a",-1},{"a","",1},{"","",0},{"a2","a10",1},
      {"\xC3\x89mile","Emma",-1},{"Lodz","\xC5\x81\xC3\xB3" "d\xC5\xBA",-1},
    };
    for (const auto& pr : pairs720) {
      const int got = lc::compareNames(pr.a, pr.b);
      ck("c720 pair sign", got < 0 ? -1 : got > 0 ? 1 : 0, pr.sign);
      const int rev = lc::compareNames(pr.b, pr.a);
      ck("c720 pair antisym", rev < 0 ? -1 : rev > 0 ? 1 : 0, -pr.sign);
    }
    ck("c720 key primary ara", lc::sortKey("\xC3\x84ra").primary == "ara" ? 1 : 0, 1);
    ck("c720 key secondary size", (long long)lc::sortKey("\xC3\x84ra").secondary.size(), 3);
    ck("c720 key accent rank", lc::sortKey("\xC3\x84ra").secondary[0] > 0 ? 1 : 0, 1);
    ck("c720 key case folded", lc::sortKey("AbC").primary == "abc" ? 1 : 0, 1);
    ck("c720 key ligature", lc::sortKey("\xC3\xA6sop").primary == "aesop" ? 1 : 0, 1);
    /* D-C720-2 ordering */
    const std::vector<lc::Entry> in720 = {
      {"Beta","2",0},{"\xC3\x84ra","1",0},{"alpha","3",0},
      {"Alpha","0",0},{"zulu","4",1},{"aardvark","5",1}};
    const auto asc720 = lc::sortEntries(in720);
    ck("c720 asc size", (long long)asc720.size(), 6);
    cks("c720 asc0 id tie", asc720[0].id.c_str(), "0");
    cks("c720 asc1 id tie", asc720[1].id.c_str(), "3");
    cks("c720 asc2 accented", asc720[2].id.c_str(), "1");
    cks("c720 asc3 beta", asc720[3].id.c_str(), "2");
    cks("c720 asc4 group", asc720[4].id.c_str(), "5");
    cks("c720 asc5 group", asc720[5].id.c_str(), "4");
    const auto desc720 = lc::sortEntries(in720, true);
    cks("c720 desc0 group kept", desc720[0].id.c_str(), "2");
    cks("c720 desc1 accented", desc720[1].id.c_str(), "1");
    cks("c720 desc2 tie asc", desc720[2].id.c_str(), "0");
    cks("c720 desc3 tie asc", desc720[3].id.c_str(), "3");
    cks("c720 desc4 group", desc720[4].id.c_str(), "4");
    cks("c720 desc5 group", desc720[5].id.c_str(), "5");
    const auto top720 = lc::topN(in720, 3);
    ck("c720 top size", (long long)top720.size(), 3);
    cks("c720 top keeps accented", top720[2].id.c_str(), "1");
    ck("c720 top zero", (long long)lc::topN(in720, 0).size(), 0);
    ck("c720 top over", (long long)lc::topN(in720, 99).size(), 6);
    ck("c720 compare group", lc::compareEntries({"z","1",0},{"a","2",1}), -1);
    ck("c720 compare id", lc::compareEntries({"a","1",0},{"A","2",0}), -1);
    ck("c720 compare equal", lc::compareEntries({"a","1",0},{"A","1",0}), 0);
    /* D-C720-3 session + audit */
    lc::LocaleCollationConsumer c720;
    ck("c720 gen start", c720.session().generation(), 1);
    ck("c720 locale same gen", c720.session().setLocale("en"), 1);
    ck("c720 locale change gen", c720.session().setLocale("de"), 2);
    cks("c720 locale tag", c720.session().locale().c_str(), "de");
    ck("c720 stale refused", (long long)c720.sort(in720, 1).size(), 0);
    ck("c720 refused counted", c720.refused(), 1);
    ck("c720 fresh sort", (long long)c720.sort(in720, 2).size(), 6);
    ck("c720 sorts counted", c720.sorts(), 1);
    ck("c720 audit collator", c720.audit("QCollator c(locale); std::sort") == lc::SorterKind::Collated ? 1 : 0, 1);
    ck("c720 audit comparator", c720.audit("stringComparator(locale)") == lc::SorterKind::Collated ? 1 : 0, 1);
    ck("c720 audit lowercase", c720.audit("sortedBy { it.name.lowercase() }") == lc::SorterKind::RawLowercase ? 1 : 0, 1);
    ck("c720 audit raw", c720.audit("std::sort by name") == lc::SorterKind::RawCodeUnit ? 1 : 0, 1);
    ck("c720 audit unknown", c720.audit("shuffle") == lc::SorterKind::Unknown ? 1 : 0, 1);
    ck("c720 violations", c720.violations(), 2);
    cks("c720 status ready", c720.status(), "ready");
    /* ABI */
    int64_t v720 = 0;
    ck("c720 abi const rc", lp_c720_localecollation_constant(1, &v720), LP_OK);
    ck("c720 abi cycle", v720, 720);
    ck("c720 abi sites rc", lp_c720_localecollation_constant(3, &v720), LP_OK);
    ck("c720 abi sites", v720, 19);
    ck("c720 abi bad", lp_c720_localecollation_constant(99, &v720), LP_INVALID_ARGUMENT);
    ck("c720 abi null", lp_c720_localecollation_constant(0, nullptr), LP_INVALID_ARGUMENT);
    const char* str720 = nullptr;
    ck("c720 abi string rc", lp_c720_localecollation_string(2, &str720), LP_OK);
    cks("c720 abi string val", str720, "locale_collation_sort_status");
    ck("c720 abi string bad", lp_c720_localecollation_string(9, &str720), LP_INVALID_ARGUMENT);
    int32_t dd720 = 0;
    for (int k = 0; k < 4; k++) {
      ck("c720 abi decision rc", lp_c720_localecollation_decision(k, &dd720), LP_OK);
      ck("c720 abi decision", dd720, 1); }
    ck("c720 abi decision bad", lp_c720_localecollation_decision(9, &dd720), LP_INVALID_ARGUMENT);
    ck("c720 abi plan all", lp_c720_localecollation_plan(1,1,1,1,1,1,1,1,1,1,&dd720), LP_OK);
    ck("c720 abi plan all val", dd720, 1);
    ck("c720 abi plan missing", lp_c720_localecollation_plan(1,1,1,1,1,1,1,1,1,0,&dd720), LP_OK);
    ck("c720 abi plan missing val", dd720, 0);
    c720.teardown();
    ck("c720 teardown counters", c720.sorts() + c720.refused() + c720.violations(), 0);
    ck("c720 torn down", c720.tornDown() ? 1 : 0, 1);
    cks("c720 status torn", c720.status(), "torn_down");
    ck("c720 sort after teardown", (long long)c720.sort(in720, 2).size(), 0);
  }


  { /* c721 camera bookmark boolean decode */
    namespace bb = linkpoint::camerabookmarkbool;
    namespace cb721 = linkpoint::camerabookmark;
    ck("c721 cycle", bb::kCycle, 721);
    ck("c721 decisions", bb::kDecisions, 4);
    ck("c721 numeric fields", bb::kNumericFields, 9);
    cks("c721 status object", bb::kStatusObjectName, "camera_bookmark_bool_decode_status");
    cks("c721 status key", bb::kStatusKey, "shell.camera.camera_bookmark_bool_decode_status");
    ck("c721 ok721", bb::cameraBookmarkBoolOk721() ? 1 : 0, 1);
    /* D-C721-1 Qt type order + finiteFloat */
    const bb::ValueKind qt721[] = {bb::ValueKind::Null, bb::ValueKind::Boolean,
      bb::ValueKind::Number, bb::ValueKind::String, bb::ValueKind::Other,
      bb::ValueKind::Other, bb::ValueKind::Other};
    for (int t = 0; t < 7; t++)
      ck("c721 qt type", bb::fromQtJsonType(t) == qt721[t] ? 1 : 0, 1);
    ck("c721 bool true absent", bb::finiteFloat(bb::ValueKind::Boolean, 1).has_value() ? 1 : 0, 0);
    ck("c721 bool false absent", bb::finiteFloat(bb::ValueKind::Boolean, 0).has_value() ? 1 : 0, 0);
    ck("c721 genuine 1", bb::finiteFloat(bb::ValueKind::Number, 1).value_or(-9) == 1.0f ? 1 : 0, 1);
    ck("c721 genuine 0", bb::finiteFloat(bb::ValueKind::Number, 0).value_or(-9) == 0.0f ? 1 : 0, 1);
    ck("c721 number -2.5", bb::finiteFloat(bb::ValueKind::Number, -2.5).value_or(0) == -2.5f ? 1 : 0, 1);
    ck("c721 string absent", bb::finiteFloat(bb::ValueKind::String, 1).has_value() ? 1 : 0, 0);
    ck("c721 null absent", bb::finiteFloat(bb::ValueKind::Null, 0).has_value() ? 1 : 0, 0);
    ck("c721 absent absent", bb::finiteFloat(bb::ValueKind::Absent, 0).has_value() ? 1 : 0, 0);
    ck("c721 other absent", bb::finiteFloat(bb::ValueKind::Other, 1).has_value() ? 1 : 0, 0);
    ck("c721 nan absent", bb::finiteFloat(bb::ValueKind::Number, NAN).has_value() ? 1 : 0, 0);
    ck("c721 inf absent", bb::finiteFloat(bb::ValueKind::Number, INFINITY).has_value() ? 1 : 0, 0);
    ck("c721 -inf absent", bb::finiteFloat(bb::ValueKind::Number, -INFINITY).has_value() ? 1 : 0, 0);
    /* D-C721-2 role decisions */
    ck("c721 required bool skip", bb::decide(bb::FieldRole::Required, bb::ValueKind::Boolean, 1) == bb::Outcome::SkipBookmark ? 1 : 0, 1);
    ck("c721 required string skip", bb::decide(bb::FieldRole::Required, bb::ValueKind::String, 1) == bb::Outcome::SkipBookmark ? 1 : 0, 1);
    ck("c721 required number accept", bb::decide(bb::FieldRole::Required, bb::ValueKind::Number, 1) == bb::Outcome::Accept ? 1 : 0, 1);
    ck("c721 fov bool fallback", bb::decide(bb::FieldRole::OptionalFov, bb::ValueKind::Boolean, 1) == bb::Outcome::FallbackLegacyOrDefault ? 1 : 0, 1);
    ck("c721 fov absent fallback", bb::decide(bb::FieldRole::OptionalFov, bb::ValueKind::Absent, 0) == bb::Outcome::FallbackLegacyOrDefault ? 1 : 0, 1);
    ck("c721 roll bool zero", bb::decide(bb::FieldRole::OptionalRoll, bb::ValueKind::Boolean, 0) == bb::Outcome::FallbackZero ? 1 : 0, 1);
    ck("c721 vector bool drop", bb::decide(bb::FieldRole::VectorComponent, bb::ValueKind::Boolean, 1) == bb::Outcome::DropVector ? 1 : 0, 1);
    ck("c721 vector number accept", bb::decide(bb::FieldRole::VectorComponent, bb::ValueKind::Number, 0) == bb::Outcome::Accept ? 1 : 0, 1);
    ck("c721 fov number accept", bb::decide(bb::FieldRole::OptionalFov, bb::ValueKind::Number, 45) == bb::Outcome::Accept ? 1 : 0, 1);
    ck("c721 roll number accept", bb::decide(bb::FieldRole::OptionalRoll, bb::ValueKind::Number, 1) == bb::Outcome::Accept ? 1 : 0, 1);
    /* Apple vectors through c525 codec */
    const auto out721 = cb721::decode(bb::appleVectorPayload());
    ck("c721 apple kept", (long long)out721.size(), 2);
    cks("c721 apple name0", out721[0].name.c_str(), "BoolOptionals");
    cks("c721 apple name1", out721[1].name.c_str(), "Genuine");
    ck("c721 apple fov legacy", out721[0].fovDegrees == 45.0f ? 1 : 0, 1);
    ck("c721 apple roll zero", out721[0].rollDegrees == 0.0f ? 1 : 0, 1);
    ck("c721 apple focus dropped", out721[0].focusTarget.has_value() ? 1 : 0, 0);
    ck("c721 apple free x zero", out721[0].freeOffset.x == 0.0f ? 1 : 0, 1);
    ck("c721 apple free y zero", out721[0].freeOffset.y == 0.0f ? 1 : 0, 1);
    ck("c721 apple free z zero", out721[0].freeOffset.z == 0.0f ? 1 : 0, 1);
    ck("c721 genuine yaw", out721[1].yaw == 1.0f ? 1 : 0, 1);
    ck("c721 genuine pitch", out721[1].pitch == 0.0f ? 1 : 0, 1);
    ck("c721 genuine distance clamp", out721[1].distance == cb721::kMinDistance ? 1 : 0, 1);
    ck("c721 genuine fov clamp", out721[1].fovDegrees == cb721::kMinFovDegrees ? 1 : 0, 1);
    ck("c721 genuine roll", out721[1].rollDegrees == 1.0f ? 1 : 0, 1);
    ck("c721 genuine focus x", out721[1].focusTarget && out721[1].focusTarget->x == 1.0f ? 1 : 0, 1);
    ck("c721 genuine focus y", out721[1].focusTarget && out721[1].focusTarget->y == 0.0f ? 1 : 0, 1);
    ck("c721 genuine focus z", out721[1].focusTarget && out721[1].focusTarget->z == 1.0f ? 1 : 0, 1);
    /* D-C721-3 audit */
    const bb::Audit a721 = bb::auditPayload(bb::appleVectorPayload());
    ck("c721 audit entries", a721.entries, 3);
    ck("c721 audit kept", a721.kept, 2);
    ck("c721 audit bool required", a721.boolRequired, 1);
    ck("c721 audit bool optional", a721.boolOptional, 2);
    ck("c721 audit bool vector", a721.boolVector, 2);
    ck("c721 audit bool total", a721.boolTotal(), 5);
    ck("c721 audit genuine", a721.genuineZeroOne, 9);
    /* extra payloads */
    ck("c721 bool pitch skips", (long long)cb721::decode("[{\"name\":\"A\",\"yaw\":0,\"pitch\":true,\"distance\":8}]").size(), 0);
    ck("c721 bool distance skips", (long long)cb721::decode("[{\"name\":\"A\",\"yaw\":0,\"pitch\":0,\"distance\":false}]").size(), 0);
    ck("c721 bool fov default", cb721::decode("[{\"name\":\"A\",\"yaw\":0,\"pitch\":0,\"distance\":8,\"fovDegrees\":true}]")[0].fovDegrees == 60.0f ? 1 : 0, 1);
    ck("c721 false fov legacy", cb721::decode("[{\"name\":\"A\",\"yaw\":0,\"pitch\":0,\"distance\":8,\"fovDegrees\":false,\"fov\":30}]")[0].fovDegrees == 30.0f ? 1 : 0, 1);
    ck("c721 string yaw skips", (long long)cb721::decode("[{\"name\":\"A\",\"yaw\":\"1\",\"pitch\":0,\"distance\":8}]").size(), 0);
    ck("c721 null roll zero", cb721::decode("[{\"name\":\"A\",\"yaw\":0,\"pitch\":0,\"distance\":8,\"rollDegrees\":null}]")[0].rollDegrees == 0.0f ? 1 : 0, 1);
    ck("c721 wrapper bool skips", (long long)cb721::decode("{\"items\":[{\"name\":\"A\",\"yaw\":true,\"pitch\":0,\"distance\":8}]}").size(), 0);
    ck("c721 malformed empty", (long long)cb721::decode("[{\"name\":").size(), 0);
    ck("c721 genuine 0 distance clamp", cb721::decode("[{\"name\":\"A\",\"yaw\":0,\"pitch\":0,\"distance\":0}]")[0].distance == cb721::kMinDistance ? 1 : 0, 1);
    ck("c721 bool focus only dropped", cb721::decode("[{\"name\":\"A\",\"yaw\":0,\"pitch\":0,\"distance\":8,\"focusTarget\":{\"x\":0,\"y\":false,\"z\":0}}]")[0].focusTarget.has_value() ? 1 : 0, 0);
    ck("c721 audit empty", bb::auditPayload("").entries + bb::auditPayload("").kept, 0);
    ck("c721 audit malformed", bb::auditPayload("nope").boolTotal(), 0);
    /* D-C721-4 consumer */
    bb::CameraBookmarkBoolConsumer c721;
    ck("c721 consumer kept", (long long)c721.decode(bb::appleVectorPayload()).size(), 2);
    ck("c721 consumer decodes", c721.decodes(), 1);
    ck("c721 consumer bool absent", c721.boolAbsent(), 5);
    ck("c721 consumer skipped", c721.skipped(), 1);
    ck("c721 consumer fallbacks", c721.fallbacks(), 4);
    cks("c721 consumer status", c721.status(), "ready");
    ck("c721 consumer second kept", (long long)c721.decode("[]").size(), 0);
    ck("c721 consumer decodes 2", c721.decodes(), 2);
    ck("c721 consumer bool cumulative", c721.boolAbsent(), 5);
    ck("c721 plan all direct", bb::planOk721(1,1,1,1,1,1,1,1,1,1) ? 1 : 0, 1);
    ck("c721 plan missing direct", bb::planOk721(1,1,1,1,1,1,1,1,1,0) ? 1 : 0, 0);
    ck("c721 doc exists", slurp("docs/C721-CAMERA-BOOKMARK-BOOL-DECODE-PARAMETERS.md").empty() ? 0 : 1, 1);
    ck("c721 cmake lists policy", slurp("CMakeLists.txt").find("CameraBookmarkBoolDecodePolicy.h") != std::string::npos ? 1 : 0, 1);
    ck("c721 harness includes policy", slurp("tools/build_manifest_harness.cpp").find("CameraBookmarkBoolDecodePolicy.h") != std::string::npos ? 1 : 0, 1);
    /* ABI */
    int64_t v721 = 0;
    ck("c721 abi const rc", lp_c721_bookmarkbool_constant(1, &v721), LP_OK);
    ck("c721 abi cycle", v721, 721);
    ck("c721 abi fields rc", lp_c721_bookmarkbool_constant(3, &v721), LP_OK);
    ck("c721 abi fields", v721, 9);
    ck("c721 abi bad", lp_c721_bookmarkbool_constant(99, &v721), LP_INVALID_ARGUMENT);
    ck("c721 abi null", lp_c721_bookmarkbool_constant(0, nullptr), LP_INVALID_ARGUMENT);
    const char* str721 = nullptr;
    ck("c721 abi string rc", lp_c721_bookmarkbool_string(2, &str721), LP_OK);
    cks("c721 abi string val", str721, "camera_bookmark_bool_decode_status");
    ck("c721 abi string bad", lp_c721_bookmarkbool_string(9, &str721), LP_INVALID_ARGUMENT);
    int32_t dd721 = 0;
    for (int k = 0; k < 4; k++) {
      ck("c721 abi decision rc", lp_c721_bookmarkbool_decision(k, &dd721), LP_OK);
      ck("c721 abi decision", dd721, 1); }
    ck("c721 abi decision bad", lp_c721_bookmarkbool_decision(9, &dd721), LP_INVALID_ARGUMENT);
    ck("c721 abi plan all", lp_c721_bookmarkbool_plan(1,1,1,1,1,1,1,1,1,1,&dd721), LP_OK);
    ck("c721 abi plan all val", dd721, 1);
    ck("c721 abi plan missing", lp_c721_bookmarkbool_plan(1,1,1,1,1,1,1,1,1,0,&dd721), LP_OK);
    ck("c721 abi plan missing val", dd721, 0);
    c721.teardown();
    ck("c721 teardown counters", c721.decodes() + c721.boolAbsent() + c721.skipped() + c721.fallbacks(), 0);
    ck("c721 torn down", c721.tornDown() ? 1 : 0, 1);
    cks("c721 status torn", c721.status(), "torn_down");
    ck("c721 decode after teardown", (long long)c721.decode(bb::appleVectorPayload()).size(), 0);
  }


  { /* c723 RLVa HUD visibility/touch gates */
    namespace hg = linkpoint::rlvahudgate;
    ck("c723 cycle", hg::kCycle, 723);
    ck("c723 decisions", hg::kDecisions, 4);
    ck("c723 gate behaviours", hg::kGateBehaviours, 3);
    cks("c723 status object", hg::kStatusObjectName, "rlva_hud_gate_status");
    cks("c723 status key", hg::kStatusKey, "shell.rlva.rlva_hud_gate_status");
    cks("c723 hidden notice key", hg::kHiddenNoticeKey, "world_hud_rlva_hidden_notice");
    cks("c723 touch notice key", hg::kTouchNoticeKey, "world_hud_rlva_touch_locked_notice");
    ck("c723 ok723", hg::rlvaHudGateOk723() ? 1 : 0, 1);
    /* D-C723-1 gates */
    linkpoint::rlva::Engine off723(false);
    off723.processCommand("o1", "Collar", "@showhud=n,touchall=n");
    ck("c723 disabled show", hg::canShowHud(off723) ? 1 : 0, 1);
    ck("c723 disabled touch", hg::canTouchHud(off723, "h1") ? 1 : 0, 1);
    ck("c723 disabled notice", hg::notice(off723) == hg::Notice::None ? 1 : 0, 1);
    linkpoint::rlva::Engine e723(true);
    ck("c723 free show", hg::canShowHud(e723) ? 1 : 0, 1);
    ck("c723 free touch", hg::canTouchHud(e723, "h1") ? 1 : 0, 1);
    ck("c723 free touch empty id", hg::canTouchHud(e723, "") ? 1 : 0, 1);
    ck("c723 free notice", hg::notice(e723) == hg::Notice::None ? 1 : 0, 1);
    cks("c723 notice none key", hg::noticeKey(hg::Notice::None), "");
    e723.processCommand("o1", "Collar", "@touchhud=n,touchhud:h1=add");
    ck("c723 touchhud show still", hg::canShowHud(e723) ? 1 : 0, 1);
    ck("c723 touchhud restricted", hg::touchRestricted(e723) ? 1 : 0, 1);
    ck("c723 exception h1", hg::canTouchHud(e723, "h1") ? 1 : 0, 1);
    ck("c723 no exception h2", hg::canTouchHud(e723, "h2") ? 1 : 0, 0);
    ck("c723 empty id no exception", hg::canTouchHud(e723, "") ? 1 : 0, 0);
    ck("c723 touch notice", hg::notice(e723) == hg::Notice::TouchLocked ? 1 : 0, 1);
    cks("c723 touch notice key val", hg::noticeKey(hg::notice(e723)), "world_hud_rlva_touch_locked_notice");
    e723.processCommand("o2", "Ring", "@showhud=n");
    ck("c723 showhud hides", hg::canShowHud(e723) ? 1 : 0, 0);
    ck("c723 hidden overrides exception", hg::canTouchHud(e723, "h1") ? 1 : 0, 0);
    ck("c723 hidden notice wins", hg::notice(e723) == hg::Notice::Hidden ? 1 : 0, 1);
    cks("c723 hidden notice key val", hg::noticeKey(hg::notice(e723)), "world_hud_rlva_hidden_notice");
    e723.processCommand("o2", "Ring", "@showhud=y");
    ck("c723 showhud release", hg::canShowHud(e723) ? 1 : 0, 1);
    ck("c723 exception back", hg::canTouchHud(e723, "h1") ? 1 : 0, 1);
    e723.processCommand("o1", "Collar", "@touchhud=y");
    ck("c723 touchhud release", hg::canTouchHud(e723, "h2") ? 1 : 0, 1);
    e723.processCommand("o1", "Collar", "@touchall=n");
    ck("c723 touchall blocks h2", hg::canTouchHud(e723, "h2") ? 1 : 0, 0);
    ck("c723 touchall exception h1", hg::canTouchHud(e723, "h1") ? 1 : 0, 1);
    e723.releaseObject("o1");
    ck("c723 release object frees", hg::canTouchHud(e723, "h2") ? 1 : 0, 1);
    /* D-C723-2 durable vs effective + sync */
    linkpoint::rlva::Engine h723(true);
    hg::HudGateState s723{{7, 9}, 42, true, 7, "h1"};
    ck("c723 effective free", (long long)s723.effectiveVisible(h723).size(), 2);
    ck("c723 shown free", s723.isShown(h723, 7) ? 1 : 0, 1);
    ck("c723 not shown free", s723.isShown(h723, 8) ? 1 : 0, 0);
    ck("c723 sync free no change", s723.sync(h723) ? 1 : 0, 0);
    h723.processCommand("o1", "Collar", "@showhud=n");
    ck("c723 effective hidden empty", (long long)s723.effectiveVisible(h723).size(), 0);
    ck("c723 badge hidden", s723.isShown(h723, 7) ? 1 : 0, 0);
    ck("c723 sync hidden changed", s723.sync(h723) ? 1 : 0, 1);
    ck("c723 edit cancelled", s723.editLayout ? 1 : 0, 0);
    ck("c723 grab cancelled", s723.grabRoot.has_value() ? 1 : 0, 0);
    ck("c723 durable kept", (long long)s723.durableVisible.size(), 2);
    ck("c723 durable first", s723.durableVisible[0], 7);
    ck("c723 revision kept", s723.revision, 42);
    ck("c723 sync hidden again no change", s723.sync(h723) ? 1 : 0, 0);
    h723.processCommand("o1", "Collar", "@showhud=y");
    ck("c723 slots restore", (long long)s723.effectiveVisible(h723).size(), 2);
    ck("c723 badge restore", s723.isShown(h723, 9) ? 1 : 0, 1);
    s723.grabRoot = 7; s723.grabUuid = "h2";
    h723.processCommand("o1", "Collar", "@touchhud=n");
    ck("c723 sync untouchable grab", s723.sync(h723) ? 1 : 0, 1);
    ck("c723 grab gone touch", s723.grabRoot.has_value() ? 1 : 0, 0);
    s723.grabRoot = 7; s723.grabUuid = "h1";
    h723.processCommand("o1", "Collar", "@touchhud:h1=add");
    ck("c723 sync excepted grab kept", s723.sync(h723) ? 1 : 0, 0);
    ck("c723 grab kept", s723.grabRoot.has_value() ? 1 : 0, 1);
    /* mutations */
    const hg::Mutation muts723[] = {hg::Mutation::ShowAll, hg::Mutation::HideAll,
      hg::Mutation::Toggle, hg::Mutation::SetVisible, hg::Mutation::StartEdit};
    for (auto m : muts723)
      ck("c723 mutation touch-locked ok", hg::mutationAllowed(h723, m, "h2") ? 1 : 0, 1);
    ck("c723 media touch blocked", hg::mutationAllowed(h723, hg::Mutation::OpenMedia, "h2") ? 1 : 0, 0);
    ck("c723 media excepted", hg::mutationAllowed(h723, hg::Mutation::OpenMedia, "h1") ? 1 : 0, 1);
    ck("c723 activate blocked", hg::mutationAllowed(h723, hg::Mutation::Activate, "h2") ? 1 : 0, 0);
    ck("c723 activate excepted", hg::mutationAllowed(h723, hg::Mutation::Activate, "h1") ? 1 : 0, 1);
    h723.processCommand("o1", "Collar", "@showhud=n");
    for (auto m : muts723)
      ck("c723 mutation hidden refused", hg::mutationAllowed(h723, m, "h1") ? 1 : 0, 0);
    ck("c723 media hidden refused", hg::mutationAllowed(h723, hg::Mutation::OpenMedia, "h1") ? 1 : 0, 0);
    /* D-C723-3 dock enablement */
    linkpoint::rlva::Engine d723(true);
    auto dock723 = hg::dockEnablement(d723, 2, "h1", true);
    ck("c723 dock showall", dock723.showAll ? 1 : 0, 1);
    ck("c723 dock hideall", dock723.hideAll ? 1 : 0, 1);
    ck("c723 dock toggle", dock723.toggle ? 1 : 0, 1);
    ck("c723 dock adjust", dock723.adjust ? 1 : 0, 1);
    ck("c723 dock media", dock723.media ? 1 : 0, 1);
    ck("c723 dock notice none", dock723.noticeKind == hg::Notice::None ? 1 : 0, 1);
    dock723 = hg::dockEnablement(d723, 0, "h1", true);
    ck("c723 dock empty showall off", dock723.showAll ? 1 : 0, 0);
    ck("c723 dock empty toggle on", dock723.toggle ? 1 : 0, 1);
    dock723 = hg::dockEnablement(d723, 2, "h1", false);
    ck("c723 dock no media off", dock723.media ? 1 : 0, 0);
    d723.processCommand("o1", "Collar", "@touchhud=n");
    dock723 = hg::dockEnablement(d723, 2, "h1", true);
    ck("c723 dock touch showall on", dock723.showAll ? 1 : 0, 1);
    ck("c723 dock touch media off", dock723.media ? 1 : 0, 0);
    ck("c723 dock touch notice", dock723.noticeKind == hg::Notice::TouchLocked ? 1 : 0, 1);
    d723.processCommand("o1", "Collar", "@showhud=n");
    dock723 = hg::dockEnablement(d723, 2, "h1", true);
    ck("c723 dock hidden showall off", dock723.showAll ? 1 : 0, 0);
    ck("c723 dock hidden hideall off", dock723.hideAll ? 1 : 0, 0);
    ck("c723 dock hidden toggle off", dock723.toggle ? 1 : 0, 0);
    ck("c723 dock hidden adjust off", dock723.adjust ? 1 : 0, 0);
    ck("c723 dock hidden media off", dock723.media ? 1 : 0, 0);
    ck("c723 dock hidden notice", dock723.noticeKind == hg::Notice::Hidden ? 1 : 0, 1);
    /* D-C723-4 consumer */
    hg::RlvaHudGateConsumer c723;
    linkpoint::rlva::Engine g723(true);
    ck("c723 consumer allowed", c723.mutate(g723, hg::Mutation::ShowAll) ? 1 : 0, 1);
    ck("c723 consumer allowed count", c723.allowed(), 1);
    g723.processCommand("o1", "Collar", "@touchhud=n");
    ck("c723 consumer touch refused", c723.mutate(g723, hg::Mutation::OpenMedia, "h2") ? 1 : 0, 0);
    ck("c723 consumer touch count", c723.refusedTouch(), 1);
    g723.processCommand("o1", "Collar", "@showhud=n");
    ck("c723 consumer hidden refused", c723.mutate(g723, hg::Mutation::Toggle, "h1") ? 1 : 0, 0);
    ck("c723 consumer hidden count", c723.refusedHidden(), 1);
    hg::HudGateState gs723{{7}, 5, true, 7, "h1"};
    ck("c723 consumer sync changed", c723.sync(g723, gs723) ? 1 : 0, 1);
    ck("c723 consumer sync count", c723.syncCancels(), 1);
    ck("c723 consumer sync durable", (long long)gs723.durableVisible.size(), 1);
    cks("c723 consumer status", c723.status(), "ready");
    ck("c723 plan all", hg::planOk723(1,1,1,1,1,1,1,1,1,1) ? 1 : 0, 1);
    ck("c723 plan missing", hg::planOk723(1,1,1,1,1,1,1,1,1,0) ? 1 : 0, 0);
    ck("c723 doc exists", slurp("docs/C723-RLVA-HUD-GATE-PARAMETERS.md").empty() ? 0 : 1, 1);
    ck("c723 cmake lists policy", slurp("CMakeLists.txt").find("RlvaHudGatePolicy.h") != std::string::npos ? 1 : 0, 1);
    ck("c723 harness includes policy", slurp("tools/build_manifest_harness.cpp").find("RlvaHudGatePolicy.h") != std::string::npos ? 1 : 0, 1);
    /* ABI */
    int64_t v723 = 0;
    ck("c723 abi const rc", lp_c723_rlvahudgate_constant(1, &v723), LP_OK);
    ck("c723 abi cycle", v723, 723);
    ck("c723 abi behaviours rc", lp_c723_rlvahudgate_constant(3, &v723), LP_OK);
    ck("c723 abi behaviours", v723, 3);
    ck("c723 abi bad", lp_c723_rlvahudgate_constant(99, &v723), LP_INVALID_ARGUMENT);
    ck("c723 abi null", lp_c723_rlvahudgate_constant(0, nullptr), LP_INVALID_ARGUMENT);
    const char* str723 = nullptr;
    ck("c723 abi string rc", lp_c723_rlvahudgate_string(2, &str723), LP_OK);
    cks("c723 abi string val", str723, "rlva_hud_gate_status");
    ck("c723 abi string bad", lp_c723_rlvahudgate_string(9, &str723), LP_INVALID_ARGUMENT);
    int32_t dd723 = 0;
    for (int k = 0; k < 4; k++) {
      ck("c723 abi decision rc", lp_c723_rlvahudgate_decision(k, &dd723), LP_OK);
      ck("c723 abi decision", dd723, 1); }
    ck("c723 abi decision bad", lp_c723_rlvahudgate_decision(9, &dd723), LP_INVALID_ARGUMENT);
    ck("c723 abi plan all", lp_c723_rlvahudgate_plan(1,1,1,1,1,1,1,1,1,1,&dd723), LP_OK);
    ck("c723 abi plan all val", dd723, 1);
    ck("c723 abi plan missing", lp_c723_rlvahudgate_plan(1,1,1,1,1,1,1,1,1,0,&dd723), LP_OK);
    ck("c723 abi plan missing val", dd723, 0);
    c723.teardown();
    ck("c723 teardown counters", c723.allowed() + c723.refusedHidden() + c723.refusedTouch() + c723.syncCancels(), 0);
    ck("c723 torn down", c723.tornDown() ? 1 : 0, 1);
    cks("c723 status torn", c723.status(), "torn_down");
    ck("c723 mutate after teardown", c723.mutate(g723, hg::Mutation::ShowAll) ? 1 : 0, 0);
  }

  { /* c724 RLVa @standtp=n + forced-sit origin */
    namespace st = linkpoint::rlvastandtp;
    ck("c724 cycle", st::kCycle, 724);
    ck("c724 decisions", st::kDecisions, 4);
    ck("c724 capture sources", st::kCaptureSources, 3);
    cks("c724 status object", st::kStatusObjectName, "rlva_stand_teleport_status");
    cks("c724 status key", st::kStatusKey, "shell.rlva.rlva_stand_teleport_status");
    cks("c724 unsit notice key", st::kUnsitNoticeKey, "rlva_unsit_restricted_notice");
    ck("c724 ok724", st::rlvaStandTpOk724() ? 1 : 0, 1);
    /* D-C724-1 origin store */
    linkpoint::rlva::Engine e724(true);
    st::OriginStore store724;
    ck("c724 record first", store724.record(7, st::StandVec3{1,2,3}) ? 1 : 0, 1);
    ck("c724 record second refused", store724.record(8, st::StandVec3{9,9,9}) ? 1 : 0, 0);
    ck("c724 first wins handle", (long long)store724.origin->regionHandle, 7);
    ck("c724 first wins x", store724.origin->local.x == 1.0f ? 1 : 0, 1);
    ck("c724 requires off", st::requiresStandTeleport(e724) ? 1 : 0, 0);
    ck("c724 consume no standtp none", store724.consume(e724).has_value() ? 1 : 0, 0);
    ck("c724 consume cleared anyway", store724.origin.has_value() ? 1 : 0, 0);
    ck("c724 record handle0 refused", store724.record(0, st::StandVec3{1,2,3}) ? 1 : 0, 0);
    ck("c724 record nan refused", store724.record(7, st::StandVec3{NAN,2,3}) ? 1 : 0, 0);
    ck("c724 record inf refused", store724.record(7, st::StandVec3{1,INFINITY,3}) ? 1 : 0, 0);
    ck("c724 still empty", store724.origin.has_value() ? 1 : 0, 0);
    e724.processCommand("o1", "Collar", "@standtp=n");
    ck("c724 requires on", st::requiresStandTeleport(e724) ? 1 : 0, 1);
    ck("c724 record again", store724.record(11, st::StandVec3{4,5,6}) ? 1 : 0, 1);
    auto tp724 = store724.consume(e724);
    ck("c724 consume teleport", tp724.has_value() ? 1 : 0, 1);
    ck("c724 teleport handle", (long long)tp724->regionHandle, 11);
    ck("c724 teleport y", tp724->local.y == 5.0f ? 1 : 0, 1);
    ck("c724 teleport z", tp724->local.z == 6.0f ? 1 : 0, 1);
    ck("c724 consume twice none", store724.consume(e724).has_value() ? 1 : 0, 0);
    linkpoint::rlva::Engine off724(false);
    off724.processCommand("o1", "Collar", "@standtp=n");
    ck("c724 disabled requires off", st::requiresStandTeleport(off724) ? 1 : 0, 0);
    store724.record(7, st::StandVec3{1,2,3});
    store724.clear();
    ck("c724 clear drops", store724.origin.has_value() ? 1 : 0, 0);
    /* D-C724-2 capture resolution */
    st::OriginStore cap724;
    st::CaptureInputs in724;
    in724.selfPresent = true; in724.selfParented = false;
    in724.selfWorldPos = st::StandVec3{10,20,30};
    in724.lastUnparentedPos = st::StandVec3{1,1,1};
    in724.lastUnparentedHandle = 55;
    in724.agentPos = st::StandVec3{2,2,2};
    in724.currentHandle = 77;
    auto cr724 = st::capturePreSitOrigin(cap724, in724);
    ck("c724 capture live source", cr724.source == st::CaptureSource::LiveUnparented ? 1 : 0, 1);
    ck("c724 capture live recorded", cr724.recorded ? 1 : 0, 1);
    ck("c724 capture live handle", (long long)cap724.origin->regionHandle, 77);
    ck("c724 capture live x", cap724.origin->local.x == 10.0f ? 1 : 0, 1);
    cap724.clear();
    in724.selfParented = true;
    cr724 = st::capturePreSitOrigin(cap724, in724);
    ck("c724 capture last source", cr724.source == st::CaptureSource::LastUnparented ? 1 : 0, 1);
    ck("c724 capture last handle", (long long)cap724.origin->regionHandle, 55);
    ck("c724 capture last x", cap724.origin->local.x == 1.0f ? 1 : 0, 1);
    cap724.clear();
    in724.lastUnparentedHandle = 0;
    cr724 = st::capturePreSitOrigin(cap724, in724);
    ck("c724 capture last handle fallback", (long long)cap724.origin->regionHandle, 77);
    cap724.clear();
    in724.lastUnparentedPos.reset();
    cr724 = st::capturePreSitOrigin(cap724, in724);
    ck("c724 capture fallback source", cr724.source == st::CaptureSource::Fallback ? 1 : 0, 1);
    ck("c724 capture fallback self x", cap724.origin->local.x == 10.0f ? 1 : 0, 1);
    cap724.clear();
    in724.selfWorldPos.reset();
    cr724 = st::capturePreSitOrigin(cap724, in724);
    ck("c724 capture fallback agent x", cap724.origin->local.x == 2.0f ? 1 : 0, 1);
    cap724.clear();
    in724.agentPos.reset(); in724.currentHandle = 0;
    cr724 = st::capturePreSitOrigin(cap724, in724);
    ck("c724 capture none source", cr724.source == st::CaptureSource::None ? 1 : 0, 1);
    ck("c724 capture none recorded", cr724.recorded ? 1 : 0, 0);
    /* first-wins across seat switch capture */
    cap724.record(7, st::StandVec3{1,2,3});
    in724.selfParented = false;
    in724.selfWorldPos = st::StandVec3{50,50,50};
    in724.currentHandle = 88;
    cr724 = st::capturePreSitOrigin(cap724, in724);
    ck("c724 capture switch not recorded", cr724.recorded ? 1 : 0, 0);
    ck("c724 capture switch keeps first", (long long)cap724.origin->regionHandle, 7);
    /* last-unparented tracking */
    st::CaptureInputs tr724;
    ck("c724 track unparented", st::trackUnparented(tr724, true, false, st::StandVec3{3,4,5}, 66) ? 1 : 0, 1);
    ck("c724 track handle", (long long)tr724.lastUnparentedHandle, 66);
    ck("c724 track parented no", st::trackUnparented(tr724, true, true, st::StandVec3{9,9,9}, 99) ? 1 : 0, 0);
    ck("c724 track parented keeps x", tr724.lastUnparentedPos->x == 3.0f ? 1 : 0, 1);
    ck("c724 track absent no", st::trackUnparented(tr724, false, false, st::StandVec3{9,9,9}, 99) ? 1 : 0, 0);
    ck("c724 track nopos no", st::trackUnparented(tr724, true, false, std::nullopt, 99) ? 1 : 0, 0);
    /* D-C724-3 stand transitions */
    ck("c724 detect flag", st::detectWasObjectSeated(true,false,false,false,false) ? 1 : 0, 1);
    ck("c724 detect seated", st::detectWasObjectSeated(false,true,false,false,false) ? 1 : 0, 1);
    ck("c724 detect ground no", st::detectWasObjectSeated(false,true,true,false,false) ? 1 : 0, 0);
    ck("c724 detect pending", st::detectWasObjectSeated(false,false,false,true,false) ? 1 : 0, 1);
    ck("c724 detect parented", st::detectWasObjectSeated(false,false,false,false,true) ? 1 : 0, 1);
    ck("c724 detect none", st::detectWasObjectSeated(false,false,false,false,false) ? 1 : 0, 0);
    st::SitTransitionState s724;
    s724.store.record(7, st::StandVec3{1,2,3});
    auto sr724 = st::standUp(s724, e724, true, false, false, true);
    ck("c724 stand teleport", sr724.teleportTriggered ? 1 : 0, 1);
    ck("c724 stand teleport handle", (long long)sr724.teleport->regionHandle, 7);
    ck("c724 stand clears was", s724.wasObjectSeated ? 1 : 0, 0);
    ck("c724 ground suppressed", st::armGroundSitAfterStand(s724, sr724) ? 1 : 0, 0);
    ck("c724 ground flag off", s724.pendingGroundSitAfterStand ? 1 : 0, 0);
    s724.store.record(7, st::StandVec3{1,2,3});
    sr724 = st::standUp(s724, e724, true, true, false, false);
    ck("c724 ground stand no teleport", sr724.teleportTriggered ? 1 : 0, 0);
    ck("c724 ground stand keeps origin", s724.store.origin.has_value() ? 1 : 0, 1);
    ck("c724 ground armed", st::armGroundSitAfterStand(s724, sr724) ? 1 : 0, 1);
    /* sim-observed parenting */
    st::SitTransitionState o724;
    o724.pendingGroundSitAfterStand = true;
    st::CaptureInputs oc724;
    oc724.selfPresent = true; oc724.selfParented = true;
    oc724.lastUnparentedPos = st::StandVec3{8,8,8};
    oc724.lastUnparentedHandle = 44;
    oc724.currentHandle = 77;
    sr724 = st::observeParenting(o724, e724, true, false, false, oc724);
    ck("c724 observe parented no tp", sr724.teleportTriggered ? 1 : 0, 0);
    ck("c724 observe parented was", o724.wasObjectSeated ? 1 : 0, 1);
    ck("c724 observe captured handle", (long long)o724.store.origin->regionHandle, 44);
    sr724 = st::observeParenting(o724, e724, true, false, false, oc724);
    ck("c724 observe parented again no tp", sr724.teleportTriggered ? 1 : 0, 0);
    sr724 = st::observeParenting(o724, e724, false, true, false, oc724);
    ck("c724 observe grace no tp", sr724.teleportTriggered ? 1 : 0, 0);
    ck("c724 observe grace keeps was", o724.wasObjectSeated ? 1 : 0, 1);
    sr724 = st::observeParenting(o724, e724, false, false, true, oc724);
    ck("c724 observe awaiting no tp", sr724.teleportTriggered ? 1 : 0, 0);
    sr724 = st::observeParenting(o724, e724, false, false, false, oc724);
    ck("c724 observe unparent tp", sr724.teleportTriggered ? 1 : 0, 1);
    ck("c724 observe tp handle", (long long)sr724.teleport->regionHandle, 44);
    ck("c724 observe ground suppressed", o724.pendingGroundSitAfterStand ? 1 : 0, 0);
    ck("c724 observe was cleared", o724.wasObjectSeated ? 1 : 0, 0);
    sr724 = st::observeParenting(o724, e724, false, false, false, oc724);
    ck("c724 observe unparent again none", sr724.teleportTriggered ? 1 : 0, 0);
    /* timeout / clear / reset drops */
    st::SitTransitionState t724;
    t724.store.record(7, st::StandVec3{1,2,3});
    st::onObjectSitTimeout(t724, true, false);
    ck("c724 timeout drops origin", t724.store.origin.has_value() ? 1 : 0, 0);
    t724.store.record(7, st::StandVec3{1,2,3});
    t724.wasObjectSeated = true;
    st::onObjectSitTimeout(t724, true, false);
    ck("c724 timeout seated keeps", t724.store.origin.has_value() ? 1 : 0, 1);
    st::onObjectSitTimeout(t724, false, false);
    ck("c724 timeout nonpending keeps", t724.store.origin.has_value() ? 1 : 0, 1);
    st::onClearSeatedState(t724);
    ck("c724 clear seated drops", t724.store.origin.has_value() ? 1 : 0, 0);
    ck("c724 clear seated was off", t724.wasObjectSeated ? 1 : 0, 0);
    t724.capture.lastUnparentedPos = st::StandVec3{1,1,1};
    t724.capture.lastUnparentedHandle = 55;
    t724.pendingGroundSitAfterStand = true;
    st::onSessionReset(t724);
    ck("c724 reset tracker pos", t724.capture.lastUnparentedPos.has_value() ? 1 : 0, 0);
    ck("c724 reset tracker handle", (long long)t724.capture.lastUnparentedHandle, 0);
    ck("c724 reset ground off", t724.pendingGroundSitAfterStand ? 1 : 0, 0);
    /* D-C724-4 forced sit */
    auto p724 = st::makePendingSit(true);
    ck("c724 pending forced", p724.rlvaForced ? 1 : 0, 1);
    ck("c724 pending not autopilot", p724.awaitingAutoPilot ? 1 : 0, 0);
    p724 = st::toAutoPilot(p724);
    ck("c724 autopilot forced kept", p724.rlvaForced ? 1 : 0, 1);
    ck("c724 autopilot flag", p724.awaitingAutoPilot ? 1 : 0, 1);
    ck("c724 pending manual", st::makePendingSit(false).rlvaForced ? 1 : 0, 0);
    linkpoint::rlva::Engine u724(true);
    ck("c724 switch free", st::seatSwitchDecision(u724, true, false) == st::SeatSwitch::Proceed ? 1 : 0, 1);
    u724.processCommand("o1", "Collar", "@unsit=n");
    ck("c724 switch manual refused", st::seatSwitchDecision(u724, true, false) == st::SeatSwitch::RefusedUnsit ? 1 : 0, 1);
    ck("c724 switch forced bypass", st::seatSwitchDecision(u724, true, true) == st::SeatSwitch::Proceed ? 1 : 0, 1);
    ck("c724 switch unseated proceeds", st::seatSwitchDecision(u724, false, false) == st::SeatSwitch::Proceed ? 1 : 0, 1);
    /* consumer */
    st::RlvaStandTpConsumer c724;
    st::SitTransitionState cs724;
    ck("c724 consumer record", c724.record(cs724.store, 7, st::StandVec3{1,2,3}) ? 1 : 0, 1);
    ck("c724 consumer record refused", c724.record(cs724.store, 8, st::StandVec3{9,9,9}) ? 1 : 0, 0);
    ck("c724 consumer recorded count", c724.recorded(), 1);
    ck("c724 consumer refused count", c724.recordRefused(), 1);
    sr724 = c724.stand(cs724, e724, true, false, false, true);
    ck("c724 consumer stand tp", sr724.teleportTriggered ? 1 : 0, 1);
    ck("c724 consumer teleports", c724.teleports(), 1);
    ck("c724 consumer discarded 0", c724.discarded(), 0);
    linkpoint::rlva::Engine free724(true);
    cs724.store.record(7, st::StandVec3{1,2,3});
    sr724 = c724.stand(cs724, free724, true, false, false, true);
    ck("c724 consumer stand no tp", sr724.teleportTriggered ? 1 : 0, 0);
    ck("c724 consumer discarded counted", c724.discarded(), 1);
    ck("c724 consumer switch refused", c724.seatSwitch(u724, true, false) == st::SeatSwitch::RefusedUnsit ? 1 : 0, 1);
    ck("c724 consumer refused unsit", c724.refusedUnsit(), 1);
    ck("c724 consumer switch forced", c724.seatSwitch(u724, true, true) == st::SeatSwitch::Proceed ? 1 : 0, 1);
    ck("c724 consumer bypass counted", c724.forcedBypasses(), 1);
    cks("c724 consumer status", c724.status(), "ready");
    ck("c724 plan all", st::planOk724(1,1,1,1,1,1,1,1,1,1) ? 1 : 0, 1);
    ck("c724 plan missing", st::planOk724(1,1,1,1,1,1,1,1,1,0) ? 1 : 0, 0);
    ck("c724 doc exists", slurp("docs/C724-RLVA-STAND-TELEPORT-PARAMETERS.md").empty() ? 0 : 1, 1);
    ck("c724 cmake lists policy", slurp("CMakeLists.txt").find("RlvaStandTeleportPolicy.h") != std::string::npos ? 1 : 0, 1);
    ck("c724 harness includes policy", slurp("tools/build_manifest_harness.cpp").find("RlvaStandTeleportPolicy.h") != std::string::npos ? 1 : 0, 1);
    /* ABI */
    int64_t v724 = 0;
    ck("c724 abi const rc", lp_c724_rlvastandtp_constant(1, &v724), LP_OK);
    ck("c724 abi cycle", v724, 724);
    ck("c724 abi sources rc", lp_c724_rlvastandtp_constant(3, &v724), LP_OK);
    ck("c724 abi sources", v724, 3);
    ck("c724 abi bad", lp_c724_rlvastandtp_constant(99, &v724), LP_INVALID_ARGUMENT);
    ck("c724 abi null", lp_c724_rlvastandtp_constant(0, nullptr), LP_INVALID_ARGUMENT);
    const char* str724 = nullptr;
    ck("c724 abi string rc", lp_c724_rlvastandtp_string(2, &str724), LP_OK);
    cks("c724 abi string val", str724, "rlva_stand_teleport_status");
    ck("c724 abi string bad", lp_c724_rlvastandtp_string(9, &str724), LP_INVALID_ARGUMENT);
    int32_t dd724 = 0;
    for (int k = 0; k < 4; k++) {
      ck("c724 abi decision rc", lp_c724_rlvastandtp_decision(k, &dd724), LP_OK);
      ck("c724 abi decision", dd724, 1); }
    ck("c724 abi decision bad", lp_c724_rlvastandtp_decision(9, &dd724), LP_INVALID_ARGUMENT);
    ck("c724 abi plan all", lp_c724_rlvastandtp_plan(1,1,1,1,1,1,1,1,1,1,&dd724), LP_OK);
    ck("c724 abi plan all val", dd724, 1);
    ck("c724 abi plan missing", lp_c724_rlvastandtp_plan(1,1,1,1,1,1,1,1,1,0,&dd724), LP_OK);
    ck("c724 abi plan missing val", dd724, 0);
    c724.teardown();
    ck("c724 teardown counters", c724.recorded() + c724.recordRefused() + c724.teleports() + c724.discarded() + c724.refusedUnsit() + c724.forcedBypasses(), 0);
    ck("c724 torn down", c724.tornDown() ? 1 : 0, 1);
    cks("c724 status torn", c724.status(), "torn_down");
    ck("c724 record after teardown", c724.record(cs724.store, 7, st::StandVec3{1,2,3}) ? 1 : 0, 0);
    ck("c724 switch after teardown", c724.seatSwitch(u724, false, true) == st::SeatSwitch::RefusedUnsit ? 1 : 0, 1);
  }


  { /* c726 notecard draft persistence + guards */
    namespace nd = linkpoint::notecarddraft;
    ck("c726 cycle", nd::kCycle, 726);
    ck("c726 decisions", nd::kDecisions, 4);
    ck("c726 max bytes", (long long)nd::kMaxBodyBytes, 65536);
    ck("c726 stride", nd::kEmbeddedStride, 8);
    ck("c726 locales", nd::kLocales, 3);
    cks("c726 status object", nd::kStatusObjectName, "notecard_draft_status");
    cks("c726 status key", nd::kStatusKey, "shell.notecard.notecard_draft_status");
    cks("c726 over limit key", nd::kOverLimitKey, "notecard_body_over_limit");
    cks("c726 disconnected key", nd::kDisconnectedKey, "notecard_save_disconnected_notice");
    ck("c726 ok726", nd::notecardDraftOk726() ? 1 : 0, 1);
    /* D-C726-1 identity + persistence */
    ck("c726 create key", nd::draftKey(nd::DraftMode::Create, "f1") == "create:f1" ? 1 : 0, 1);
    ck("c726 edit key", nd::draftKey(nd::DraftMode::Edit, "i1") == "edit:i1" ? 1 : 0, 1);
    ck("c726 empty id key", nd::draftKey(nd::DraftMode::Edit, "").empty() ? 1 : 0, 1);
    nd::Draft d726; d726.mode = nd::DraftMode::Edit; d726.targetId = "i1";
    d726.accountGeneration = 3; d726.title = "T"; d726.body = "hello";
    ck("c726 draft key", nd::draftKey(d726) == "edit:i1" ? 1 : 0, 1);
    ck("c726 persist atomic", nd::persistPlan(d726) == nd::PersistPlan::WriteAtomic ? 1 : 0, 1);
    nd::Draft bad726 = d726; bad726.targetId = "";
    ck("c726 persist no key", nd::persistPlan(bad726) == nd::PersistPlan::RefuseNoKey ? 1 : 0, 1);
    bad726 = d726; bad726.title = std::string(256, 'x');
    ck("c726 persist title", nd::persistPlan(bad726) == nd::PersistPlan::RefuseTitleTooLong ? 1 : 0, 1);
    bad726.title = std::string(255, 'x');
    ck("c726 persist title edge", nd::persistPlan(bad726) == nd::PersistPlan::WriteAtomic ? 1 : 0, 1);
    bad726 = d726; bad726.attachmentIds.assign(65, "a");
    ck("c726 persist attachments", nd::persistPlan(bad726) == nd::PersistPlan::RefuseTooManyAttachments ? 1 : 0, 1);
    bad726.attachmentIds.assign(64, "a");
    ck("c726 persist attachments edge", nd::persistPlan(bad726) == nd::PersistPlan::WriteAtomic ? 1 : 0, 1);
    bad726 = d726; bad726.body = std::string(4 * 65536 + 1, 'b');
    ck("c726 persist body local cap", nd::persistPlan(bad726) == nd::PersistPlan::RefuseBodyTooLargeLocally ? 1 : 0, 1);
    bad726.body = std::string(65537, 'b'); bad726.overLimitFlag = true;
    ck("c726 over-limit still persists", nd::persistPlan(bad726) == nd::PersistPlan::WriteAtomic ? 1 : 0, 1);
    /* embedded stride-8 + quarantine */
    auto emb726 = nd::decodeEmbedded({"id1","1","Name","d","c","0","0","0",
                                      "id2","2","Two","d","c","0","0","0"});
    ck("c726 embedded items", (long long)emb726.items.size(), 2);
    ck("c726 embedded quarantined 0", emb726.quarantined, 0);
    ck("c726 embedded not malformed", emb726.malformed ? 1 : 0, 0);
    ck("c726 embedded name kept", emb726.items[1][2] == "Two" ? 1 : 0, 1);
    emb726 = nd::decodeEmbedded({"id1","1","Name","d","c","0","0","0","partial"});
    ck("c726 embedded tail items", (long long)emb726.items.size(), 1);
    ck("c726 embedded tail quarantined", emb726.quarantined, 1);
    ck("c726 embedded tail malformed", emb726.malformed ? 1 : 0, 1);
    emb726 = nd::decodeEmbedded({"","1","NoId","d","c","0","0","0",
                                 "id2","2","Two","d","c","0","0","0"});
    ck("c726 embedded idless quarantined", emb726.quarantined, 1);
    ck("c726 embedded idless keeps rest", (long long)emb726.items.size(), 1);
    emb726 = nd::decodeEmbedded({});
    ck("c726 embedded empty", (long long)emb726.items.size(), 0);
    ck("c726 embedded empty clean", emb726.malformed ? 1 : 0, 0);
    /* restore outcomes */
    ck("c726 restore edit", nd::restoreOutcome(d726, true, true, 3) == nd::RestoreOutcome::RestoredEdit ? 1 : 0, 1);
    ck("c726 restore deleted offers create", nd::restoreOutcome(d726, true, false, 3) == nd::RestoreOutcome::DeletedOfferCreate ? 1 : 0, 1);
    ck("c726 restore account mismatch", nd::restoreOutcome(d726, true, true, 4) == nd::RestoreOutcome::AccountMismatch ? 1 : 0, 1);
    ck("c726 restore none", nd::restoreOutcome(d726, false, true, 3) == nd::RestoreOutcome::NoDraft ? 1 : 0, 1);
    nd::Draft cd726 = d726; cd726.mode = nd::DraftMode::Create; cd726.targetId = "f1";
    ck("c726 restore create", nd::restoreOutcome(cd726, true, false, 3) == nd::RestoreOutcome::RestoredCreate ? 1 : 0, 1);
    ck("c726 autosave edit dirty", nd::autosaveOn(nd::AutosaveTrigger::EditDebounced, true) ? 1 : 0, 1);
    ck("c726 autosave deactivate dirty", nd::autosaveOn(nd::AutosaveTrigger::WindowDeactivate, true) ? 1 : 0, 1);
    ck("c726 autosave close dirty", nd::autosaveOn(nd::AutosaveTrigger::CloseRequest, true) ? 1 : 0, 1);
    ck("c726 autosave clean no", nd::autosaveOn(nd::AutosaveTrigger::EditDebounced, false) ? 1 : 0, 0);
    /* D-C726-2 byte limit, bytes not chars */
    ck("c726 ascii count", (long long)nd::utf8ByteCount("abc"), 3);
    ck("c726 e-acute 2 bytes", (long long)nd::utf8ByteCount("\xc3\xa9"), 2);
    ck("c726 emoji 4 bytes", (long long)nd::utf8ByteCount("\xf0\x9f\x98\x80"), 4);
    ck("c726 valid ascii", nd::validUtf8("abc") ? 1 : 0, 1);
    ck("c726 valid e-acute", nd::validUtf8("\xc3\xa9") ? 1 : 0, 1);
    ck("c726 valid emoji", nd::validUtf8("\xf0\x9f\x98\x80") ? 1 : 0, 1);
    ck("c726 invalid lone cont", nd::validUtf8("\x80") ? 1 : 0, 0);
    ck("c726 invalid overlong", nd::validUtf8("\xc0\x80") ? 1 : 0, 0);
    ck("c726 invalid truncated", nd::validUtf8("\xe2\x82") ? 1 : 0, 0);
    ck("c726 invalid surrogate", nd::validUtf8("\xed\xa0\x80") ? 1 : 0, 0);
    ck("c726 invalid 0xff", nd::validUtf8("\xff") ? 1 : 0, 0);
    auto bg726 = nd::byteGate(std::string(65536, 'a'));
    ck("c726 exact limit ok", bg726.withinLimit ? 1 : 0, 1);
    ck("c726 exact overage 0", (long long)bg726.overage, 0);
    ck("c726 counter exact", bg726.counterText == "65536 / 65536 bytes" ? 1 : 0, 1);
    bg726 = nd::byteGate(std::string(65537, 'a'));
    ck("c726 over by one blocked", bg726.withinLimit ? 1 : 0, 0);
    ck("c726 overage one", (long long)bg726.overage, 1);
    ck("c726 counter over", bg726.counterText == "65537 / 65536 bytes" ? 1 : 0, 1);
    std::string e726; for (int i = 0; i < 32768; i++) e726 += "\xc3\xa9";
    ck("c726 32768 e-acute bytes", (long long)nd::utf8ByteCount(e726), 65536);
    ck("c726 32768 e-acute ok", nd::byteGate(e726).withinLimit ? 1 : 0, 1);
    e726 += "\xc3\xa9";
    ck("c726 32769 e-acute blocked", nd::byteGate(e726).withinLimit ? 1 : 0, 0);
    ck("c726 empty gate ok", nd::byteGate("").withinLimit ? 1 : 0, 1);
    ck("c726 empty counter", nd::byteGate("").counterText == "0 / 65536 bytes" ? 1 : 0, 1);
    /* D-C726-3 save gate */
    nd::SaveGateInputs in726{10, nd::ConnectionState::Connected, false};
    ck("c726 save ok", nd::saveDecision(in726) == nd::SaveDecision::Save ? 1 : 0, 1);
    ck("c726 render enabled", nd::saveEnabledAtRender(in726) ? 1 : 0, 1);
    in726.wireBytes = 65536;
    ck("c726 save at limit", nd::saveDecision(in726) == nd::SaveDecision::Save ? 1 : 0, 1);
    in726.wireBytes = 65537;
    ck("c726 save over limit", nd::saveDecision(in726) == nd::SaveDecision::BlockedOverLimit ? 1 : 0, 1);
    in726.wireBytes = 10; in726.connection = nd::ConnectionState::Reconnecting;
    ck("c726 save reconnecting blocked", nd::saveDecision(in726) == nd::SaveDecision::BlockedDisconnected ? 1 : 0, 1);
    ck("c726 reconnecting banner", nd::reconnectingBanner(in726.connection) ? 1 : 0, 1);
    in726.connection = nd::ConnectionState::Disconnected;
    ck("c726 save disconnected blocked", nd::saveDecision(in726) == nd::SaveDecision::BlockedDisconnected ? 1 : 0, 1);
    ck("c726 no banner disconnected", nd::reconnectingBanner(in726.connection) ? 1 : 0, 0);
    ck("c726 no banner connected", nd::reconnectingBanner(nd::ConnectionState::Connected) ? 1 : 0, 0);
    in726.connection = nd::ConnectionState::Connected; in726.readOnlyWindow = true;
    ck("c726 save read-only blocked", nd::saveDecision(in726) == nd::SaveDecision::BlockedReadOnly ? 1 : 0, 1);
    in726.readOnlyWindow = false;
    auto click726 = nd::clickSave(in726);
    ck("c726 click save", click726.decision == nd::SaveDecision::Save ? 1 : 0, 1);
    ck("c726 click no notice", click726.showDisconnectedNotice ? 1 : 0, 0);
    /* drop between render and click */
    nd::SaveGateInputs drop726 = in726;
    drop726.connection = nd::ConnectionState::Reconnecting;
    click726 = nd::clickSave(drop726);
    ck("c726 click recheck blocks", click726.decision == nd::SaveDecision::BlockedDisconnected ? 1 : 0, 1);
    ck("c726 click notice", click726.showDisconnectedNotice ? 1 : 0, 1);
    ck("c726 click draft kept", click726.draftKept ? 1 : 0, 1);
    ck("c726 ctrl-s gated", nd::ctrlSSave(drop726).decision == nd::SaveDecision::BlockedDisconnected ? 1 : 0, 1);
    ck("c726 ctrl-s ok", nd::ctrlSSave(in726).decision == nd::SaveDecision::Save ? 1 : 0, 1);
    /* dirty vs localized default */
    nd::Draft nd726; nd726.mode = nd::DraftMode::Create; nd726.targetId = "f1";
    nd726.title = "New Notecard"; nd726.body = "";
    ck("c726 create clean default", nd::isDirty(nd726, "", "New Notecard", "") ? 1 : 0, 0);
    nd726.title = "Mine";
    ck("c726 create dirty title", nd::isDirty(nd726, "", "New Notecard", "") ? 1 : 0, 1);
    nd726.title = "New Notecard"; nd726.body = "x";
    ck("c726 create dirty body", nd::isDirty(nd726, "", "New Notecard", "") ? 1 : 0, 1);
    nd726.body = ""; nd726.attachmentIds = {"a1"};
    ck("c726 dirty attachment", nd::isDirty(nd726, "", "New Notecard", "") ? 1 : 0, 1);
    nd726.attachmentIds.clear();
    ck("c726 back to clean", nd::isDirty(nd726, "", "New Notecard", "") ? 1 : 0, 0);
    ck("c726 edit clean", nd::isDirty(d726, "hello", "New Notecard", "T") ? 1 : 0, 0);
    ck("c726 edit dirty body", nd::isDirty(d726, "orig", "New Notecard", "T") ? 1 : 0, 1);
    ck("c726 escape dirty confirm", nd::escapeAction(true) == nd::EscapeAction::ConfirmDiscard ? 1 : 0, 1);
    ck("c726 escape clean closes", nd::escapeAction(false) == nd::EscapeAction::CloseClean ? 1 : 0, 1);
    ck("c726 second window ro", nd::secondWindowReadOnly("edit:i1", "edit:i1") ? 1 : 0, 1);
    ck("c726 other draft writable", nd::secondWindowReadOnly("edit:i1", "edit:i2") ? 1 : 0, 0);
    ck("c726 no open writable", nd::secondWindowReadOnly("", "edit:i1") ? 1 : 0, 0);
    /* consumer */
    nd::NotecardDraftConsumer c726;
    ck("c726 consumer persist", c726.persist(d726) == nd::PersistPlan::WriteAtomic ? 1 : 0, 1);
    ck("c726 consumer persisted", c726.persisted(), 1);
    ck("c726 consumer persist refused", c726.persist(bad726) == nd::PersistPlan::WriteAtomic ? 1 : 0, 1);
    ck("c726 consumer over-limit persisted", c726.overLimitPersisted(), 1);
    nd::Draft noKey726; 
    ck("c726 consumer refuse", c726.persist(noKey726) == nd::PersistPlan::RefuseNoKey ? 1 : 0, 1);
    ck("c726 consumer refused count", c726.persistRefused(), 1);
    ck("c726 consumer restore", c726.restore(d726, true, true, 3) == nd::RestoreOutcome::RestoredEdit ? 1 : 0, 1);
    ck("c726 consumer restored", c726.restored(), 1);
    ck("c726 consumer deleted", c726.restore(d726, true, false, 3) == nd::RestoreOutcome::DeletedOfferCreate ? 1 : 0, 1);
    ck("c726 consumer deleted count", c726.deletedOffered(), 1);
    ck("c726 consumer mismatch", c726.restore(d726, true, true, 9) == nd::RestoreOutcome::AccountMismatch ? 1 : 0, 1);
    ck("c726 consumer mismatch count", c726.accountMismatch(), 1);
    ck("c726 consumer save", c726.save(in726).decision == nd::SaveDecision::Save ? 1 : 0, 1);
    ck("c726 consumer saved", c726.saved(), 1);
    nd::SaveGateInputs over726{65537, nd::ConnectionState::Connected, false};
    ck("c726 consumer over", c726.save(over726).decision == nd::SaveDecision::BlockedOverLimit ? 1 : 0, 1);
    ck("c726 consumer over count", c726.blockedOverLimit(), 1);
    ck("c726 consumer disc", c726.save(drop726).decision == nd::SaveDecision::BlockedDisconnected ? 1 : 0, 1);
    ck("c726 consumer disc count", c726.blockedDisconnected(), 1);
    nd::SaveGateInputs ro726{10, nd::ConnectionState::Connected, true};
    ck("c726 consumer ro", c726.save(ro726).decision == nd::SaveDecision::BlockedReadOnly ? 1 : 0, 1);
    ck("c726 consumer ro count", c726.blockedReadOnly(), 1);
    cks("c726 consumer status", c726.status(), "ready");
    ck("c726 plan all", nd::planOk726(1,1,1,1,1,1,1,1,1,1) ? 1 : 0, 1);
    ck("c726 plan missing", nd::planOk726(1,1,1,1,1,1,1,1,1,0) ? 1 : 0, 0);
    ck("c726 doc exists", slurp("docs/C726-NOTECARD-DRAFT-PARAMETERS.md").empty() ? 0 : 1, 1);
    ck("c726 cmake lists policy", slurp("CMakeLists.txt").find("NotecardDraftPolicy.h") != std::string::npos ? 1 : 0, 1);
    ck("c726 harness includes policy", slurp("tools/build_manifest_harness.cpp").find("NotecardDraftPolicy.h") != std::string::npos ? 1 : 0, 1);
    /* ABI */
    int64_t v726 = 0;
    ck("c726 abi const rc", lp_c726_notecarddraft_constant(1, &v726), LP_OK);
    ck("c726 abi cycle", v726, 726);
    ck("c726 abi max rc", lp_c726_notecarddraft_constant(3, &v726), LP_OK);
    ck("c726 abi max bytes", v726, 65536);
    ck("c726 abi bad", lp_c726_notecarddraft_constant(99, &v726), LP_INVALID_ARGUMENT);
    ck("c726 abi null", lp_c726_notecarddraft_constant(0, nullptr), LP_INVALID_ARGUMENT);
    const char* str726 = nullptr;
    ck("c726 abi string rc", lp_c726_notecarddraft_string(2, &str726), LP_OK);
    cks("c726 abi string val", str726, "notecard_draft_status");
    ck("c726 abi string bad", lp_c726_notecarddraft_string(9, &str726), LP_INVALID_ARGUMENT);
    int32_t dd726 = 0;
    for (int k = 0; k < 4; k++) {
      ck("c726 abi decision rc", lp_c726_notecarddraft_decision(k, &dd726), LP_OK);
      ck("c726 abi decision", dd726, 1); }
    ck("c726 abi decision bad", lp_c726_notecarddraft_decision(9, &dd726), LP_INVALID_ARGUMENT);
    ck("c726 abi plan all", lp_c726_notecarddraft_plan(1,1,1,1,1,1,1,1,1,1,&dd726), LP_OK);
    ck("c726 abi plan all val", dd726, 1);
    ck("c726 abi plan missing", lp_c726_notecarddraft_plan(1,1,1,1,1,1,1,1,1,0,&dd726), LP_OK);
    ck("c726 abi plan missing val", dd726, 0);
    c726.teardown();
    ck("c726 teardown counters", c726.persisted() + c726.persistRefused() + c726.saved() + c726.blockedOverLimit() + c726.blockedDisconnected() + c726.blockedReadOnly(), 0);
    ck("c726 torn down", c726.tornDown() ? 1 : 0, 1);
    cks("c726 status torn", c726.status(), "torn_down");
    ck("c726 persist after teardown", c726.persist(d726) == nd::PersistPlan::RefuseNoKey ? 1 : 0, 1);
    ck("c726 save after teardown", c726.save(in726).decision == nd::SaveDecision::BlockedDisconnected ? 1 : 0, 1);
  }

  { /* c727 saved-account unlock fail-closed */
    namespace su = linkpoint::savedunlock;
    ck("c727 cycle", su::kCycle, 727);
    ck("c727 decisions", su::kDecisions, 4);
    cks("c727 status object", su::kStatusObjectName, "saved_account_unlock_status");
    cks("c727 status key", su::kStatusKey, "shell.login.saved_account_unlock_status");
    cks("c727 password object", su::kPasswordObjectName, "login_password_field");
    cks("c727 unlock object", su::kUnlockObjectName, "saved_account_unlock_button");
    cks("c727 notice object", su::kNoticeObjectName, "saved_account_unlock_notice");
    cks("c727 unavailable key", su::kUnavailableNoticeKey, "login_saved_unlock_unavailable_notice");
    cks("c727 prompt key", su::kPromptNoticeKey, "login_saved_unlock_prompt_notice");
    cks("c727 manual key", su::kManualEntryKey, "login_saved_unlock_manual_entry");
    ck("c727 ok727", su::savedUnlockOk727() ? 1 : 0, 1);
    /* D-C727-1 evaluate truth table */
    ck("c727 cap available", su::capabilityAvailable(su::Capability::Available) ? 1 : 0, 1);
    ck("c727 cap none-enrolled", su::capabilityAvailable(su::Capability::NoneEnrolled) ? 1 : 0, 0);
    ck("c727 cap no-hardware", su::capabilityAvailable(su::Capability::NoHardware) ? 1 : 0, 0);
    ck("c727 cap sec-update", su::capabilityAvailable(su::Capability::SecurityUpdateRequired) ? 1 : 0, 0);
    ck("c727 cap unavailable", su::capabilityAvailable(su::Capability::Unavailable) ? 1 : 0, 0);
    auto e727 = su::evaluate(true, true, su::Capability::Available);
    ck("c727 prompt decision", e727.decision == su::Decision::RequirePrompt ? 1 : 0, 1);
    ck("c727 prompt blocks release", e727.blocksCredentialRelease ? 1 : 0, 1);
    ck("c727 prompt not proceed", e727.shouldProceedWithoutPrompt ? 1 : 0, 0);
    ck("c727 prompt capability kept", e727.capability == su::Capability::Available ? 1 : 0, 1);
    e727 = su::evaluate(true, true, su::Capability::NoneEnrolled);
    ck("c727 none-enrolled fallback", e727.decision == su::Decision::FallbackUnavailable ? 1 : 0, 1);
    ck("c727 none-enrolled fail closed", e727.blocksCredentialRelease ? 1 : 0, 1);
    ck("c727 none-enrolled payment proceeds", e727.shouldProceedWithoutPrompt ? 1 : 0, 1);
    ck("c727 none-enrolled capability kept", e727.capability == su::Capability::NoneEnrolled ? 1 : 0, 1);
    e727 = su::evaluate(true, true, su::Capability::NoHardware);
    ck("c727 no-hardware fallback", e727.decision == su::Decision::FallbackUnavailable ? 1 : 0, 1);
    ck("c727 no-hardware fail closed", e727.blocksCredentialRelease ? 1 : 0, 1);
    e727 = su::evaluate(true, true, su::Capability::SecurityUpdateRequired);
    ck("c727 sec-update fallback", e727.decision == su::Decision::FallbackUnavailable ? 1 : 0, 1);
    ck("c727 sec-update fail closed", e727.blocksCredentialRelease ? 1 : 0, 1);
    e727 = su::evaluate(true, true, su::Capability::Unavailable);
    ck("c727 unavailable fallback", e727.decision == su::Decision::FallbackUnavailable ? 1 : 0, 1);
    ck("c727 unavailable fail closed", e727.blocksCredentialRelease ? 1 : 0, 1);
    e727 = su::evaluate(false, true, su::Capability::Available);
    ck("c727 disabled allows", e727.decision == su::Decision::AllowDirectly ? 1 : 0, 1);
    ck("c727 disabled releases", e727.blocksCredentialRelease ? 1 : 0, 0);
    ck("c727 disabled proceeds", e727.shouldProceedWithoutPrompt ? 1 : 0, 1);
    e727 = su::evaluate(false, true, su::Capability::NoneEnrolled);
    ck("c727 disabled unenrolled allows", e727.decision == su::Decision::AllowDirectly ? 1 : 0, 1);
    ck("c727 disabled unenrolled releases", e727.blocksCredentialRelease ? 1 : 0, 0);
    e727 = su::evaluate(true, false, su::Capability::Available);
    ck("c727 nothing stored allows", e727.decision == su::Decision::AllowDirectly ? 1 : 0, 1);
    ck("c727 nothing stored releases", e727.blocksCredentialRelease ? 1 : 0, 0);
    e727 = su::evaluate(true, false, su::Capability::NoHardware);
    ck("c727 nothing stored no-hw allows", e727.decision == su::Decision::AllowDirectly ? 1 : 0, 1);
    e727 = su::evaluate(false, false, su::Capability::Unavailable);
    ck("c727 off+empty allows", e727.decision == su::Decision::AllowDirectly ? 1 : 0, 1);
    /* D-C727-3 form plan */
    auto p727 = su::formPlan(su::evaluate(false, true, su::Capability::Available));
    ck("c727 allow prefills", p727.prefillSavedPassword ? 1 : 0, 1);
    ck("c727 allow no prompt offer", p727.offerUnlockPrompt ? 1 : 0, 0);
    ck("c727 allow no notice", p727.noticeKey.empty() ? 1 : 0, 1);
    ck("c727 allow manual entry", p727.manualEntryAvailable ? 1 : 0, 1);
    p727 = su::formPlan(su::evaluate(true, true, su::Capability::Available));
    ck("c727 prompt no prefill", p727.prefillSavedPassword ? 1 : 0, 0);
    ck("c727 prompt offered", p727.offerUnlockPrompt ? 1 : 0, 1);
    ck("c727 prompt notice", p727.noticeKey == su::kPromptNoticeKey ? 1 : 0, 1);
    ck("c727 prompt manual entry", p727.manualEntryAvailable ? 1 : 0, 1);
    p727 = su::formPlan(su::evaluate(true, true, su::Capability::NoneEnrolled));
    ck("c727 fallback NO prefill", p727.prefillSavedPassword ? 1 : 0, 0);
    ck("c727 fallback no prompt offer", p727.offerUnlockPrompt ? 1 : 0, 0);
    ck("c727 fallback notice", p727.noticeKey == su::kUnavailableNoticeKey ? 1 : 0, 1);
    ck("c727 fallback manual entry", p727.manualEntryAvailable ? 1 : 0, 1);
    ck("c727 fallback keeps stored", p727.keepStoredCredential ? 1 : 0, 1);
    ck("c727 fallback keeps gate", p727.keepGateEnabled ? 1 : 0, 1);
    /* D-C727-2 account key + attempt guard */
    ck("c727 account key", su::accountKey("agni", "Alice Resident") == "agni|Alice Resident" ? 1 : 0, 1);
    ck("c727 account key empty grid", su::accountKey("", "Alice Resident").empty() ? 1 : 0, 1);
    ck("c727 account key empty name", su::accountKey("agni", "").empty() ? 1 : 0, 1);
    ck("c727 account key both empty", su::accountKey("", "").empty() ? 1 : 0, 1);
    su::AttemptGuard g727;
    ck("c727 guard idle", g727.inFlight() ? 1 : 0, 0);
    ck("c727 guard gen 0", (long long)g727.generation(), 0);
    ck("c727 guard empty key refused", g727.begin("").has_value() ? 1 : 0, 0);
    ck("c727 guard still idle", g727.inFlight() ? 1 : 0, 0);
    auto a727 = g727.begin("agni|Alice Resident");
    ck("c727 guard begin", a727.has_value() ? 1 : 0, 1);
    ck("c727 guard gen 1", (long long)*a727, 1);
    ck("c727 guard in flight", g727.inFlight() ? 1 : 0, 1);
    ck("c727 guard in-flight key", g727.inFlightKey() == "agni|Alice Resident" ? 1 : 0, 1);
    ck("c727 double launch refused", g727.begin("agni|Alice Resident").has_value() ? 1 : 0, 0);
    ck("c727 second window refused", g727.begin("agni|Bob Resident").has_value() ? 1 : 0, 0);
    ck("c727 wrong gen refused", g727.complete(99, "agni|Alice Resident") ? 1 : 0, 0);
    ck("c727 wrong gen keeps flight", g727.inFlight() ? 1 : 0, 1);
    ck("c727 stale account refused", g727.complete(*a727, "agni|Bob Resident") ? 1 : 0, 0);
    ck("c727 stale clears flight", g727.inFlight() ? 1 : 0, 0);
    auto b727 = g727.begin("agni|Bob Resident");
    ck("c727 second begin", b727.has_value() ? 1 : 0, 1);
    ck("c727 generation advances", *b727 != *a727 ? 1 : 0, 1);
    ck("c727 superseded refused", g727.complete(*a727, "agni|Bob Resident") ? 1 : 0, 0);
    ck("c727 superseded keeps flight", g727.inFlight() ? 1 : 0, 1);
    ck("c727 current accepted", g727.complete(*b727, "agni|Bob Resident") ? 1 : 0, 1);
    ck("c727 accepted clears flight", g727.inFlight() ? 1 : 0, 0);
    ck("c727 exactly once", g727.complete(*b727, "agni|Bob Resident") ? 1 : 0, 0);
    auto c727a = g727.begin("agni|Alice Resident");
    ck("c727 third begin", c727a.has_value() ? 1 : 0, 1);
    g727.cancel();
    ck("c727 cancel clears", g727.inFlight() ? 1 : 0, 0);
    ck("c727 cancelled callback refused", g727.complete(*c727a, "agni|Alice Resident") ? 1 : 0, 0);
    /* callback plan */
    auto cb727 = su::callbackPlan(true, true);
    ck("c727 cb unlocked writes pw", cb727.writePassword ? 1 : 0, 1);
    ck("c727 cb unlocked feedback", cb727.writeFeedback ? 1 : 0, 1);
    ck("c727 cb unlocked clears fb", cb727.clearFeedback ? 1 : 0, 1);
    cb727 = su::callbackPlan(true, false);
    ck("c727 cb failed no pw", cb727.writePassword ? 1 : 0, 0);
    ck("c727 cb failed feedback", cb727.writeFeedback ? 1 : 0, 1);
    ck("c727 cb failed keeps fb", cb727.clearFeedback ? 1 : 0, 0);
    cb727 = su::callbackPlan(false, true);
    ck("c727 cb stale no pw", cb727.writePassword ? 1 : 0, 0);
    ck("c727 cb stale no feedback", cb727.writeFeedback ? 1 : 0, 0);
    ck("c727 cb stale no clear", cb727.clearFeedback ? 1 : 0, 0);
    /* consumer */
    su::Consumer cons727;
    ck("c727 consumer allow", cons727.evaluateGate(false, true, su::Capability::Available).decision == su::Decision::AllowDirectly ? 1 : 0, 1);
    ck("c727 consumer allowed", cons727.allowed(), 1);
    ck("c727 consumer prompt", cons727.evaluateGate(true, true, su::Capability::Available).decision == su::Decision::RequirePrompt ? 1 : 0, 1);
    ck("c727 consumer prompted", cons727.prompted(), 1);
    ck("c727 consumer fail closed", cons727.evaluateGate(true, true, su::Capability::NoneEnrolled).blocksCredentialRelease ? 1 : 0, 1);
    ck("c727 consumer failedClosed", cons727.failedClosed(), 1);
    auto att727 = cons727.beginUnlock("agni", "Alice Resident");
    ck("c727 consumer begin", att727.has_value() ? 1 : 0, 1);
    ck("c727 consumer begun", cons727.begun(), 1);
    ck("c727 consumer double refused", cons727.beginUnlock("agni", "Alice Resident").has_value() ? 1 : 0, 0);
    ck("c727 consumer refusedLaunch", cons727.refusedLaunch(), 1);
    ck("c727 consumer empty refused", cons727.beginUnlock("", "").has_value() ? 1 : 0, 0);
    ck("c727 consumer refusedLaunch 2", cons727.refusedLaunch(), 2);
    auto done727 = cons727.completeUnlock(*att727, "agni", "Bob Resident", true);
    ck("c727 consumer stale no pw", done727.writePassword ? 1 : 0, 0);
    ck("c727 consumer staleDropped", cons727.staleDropped(), 1);
    att727 = cons727.beginUnlock("agni", "Bob Resident");
    done727 = cons727.completeUnlock(*att727, "agni", "Bob Resident", true);
    ck("c727 consumer released pw", done727.writePassword ? 1 : 0, 1);
    ck("c727 consumer released", cons727.released(), 1);
    done727 = cons727.completeUnlock(*att727, "agni", "Bob Resident", true);
    ck("c727 consumer second cb dropped", done727.writePassword ? 1 : 0, 0);
    ck("c727 consumer staleDropped 2", cons727.staleDropped(), 2);
    att727 = cons727.beginUnlock("agni", "Bob Resident");
    done727 = cons727.completeUnlock(*att727, "agni", "Bob Resident", false);
    ck("c727 consumer failed feedback", done727.writeFeedback ? 1 : 0, 1);
    ck("c727 consumer feedbackOnly", cons727.feedbackOnly(), 1);
    att727 = cons727.beginUnlock("agni", "Bob Resident");
    ck("c727 consumer in flight", cons727.inFlight() ? 1 : 0, 1);
    cons727.cancelUnlock();
    ck("c727 consumer cancelled", cons727.cancelled(), 1);
    ck("c727 consumer idle after cancel", cons727.inFlight() ? 1 : 0, 0);
    cons727.cancelUnlock();
    ck("c727 consumer cancel idle no count", cons727.cancelled(), 1);
    ck("c727 consumer status", cons727.status() == "shell.login.saved_account_unlock_status:1/1/2" ? 1 : 0, 1);
    ck("c727 plan all", su::planOk727(1,1,1,1,1,1,1,1,1,1) ? 1 : 0, 1);
    ck("c727 plan missing", su::planOk727(1,1,1,1,1,1,1,1,1,0) ? 1 : 0, 0);
    ck("c727 doc exists", slurp("docs/C727-SAVED-ACCOUNT-UNLOCK-PARAMETERS.md").empty() ? 0 : 1, 1);
    ck("c727 cmake lists policy", slurp("CMakeLists.txt").find("SavedAccountUnlockPolicy.h") != std::string::npos ? 1 : 0, 1);
    ck("c727 harness includes policy", slurp("tools/build_manifest_harness.cpp").find("SavedAccountUnlockPolicy.h") != std::string::npos ? 1 : 0, 1);
    /* ABI */
    int64_t v727 = 0;
    ck("c727 abi const rc", lp_c727_savedunlock_constant(1, &v727), LP_OK);
    ck("c727 abi cycle", v727, 727);
    ck("c727 abi decisions rc", lp_c727_savedunlock_constant(2, &v727), LP_OK);
    ck("c727 abi decisions", v727, 4);
    ck("c727 abi capabilities rc", lp_c727_savedunlock_constant(3, &v727), LP_OK);
    ck("c727 abi capabilities", v727, 5);
    ck("c727 abi bad", lp_c727_savedunlock_constant(99, &v727), LP_INVALID_ARGUMENT);
    ck("c727 abi null", lp_c727_savedunlock_constant(0, nullptr), LP_INVALID_ARGUMENT);
    const char* str727 = nullptr;
    ck("c727 abi string rc", lp_c727_savedunlock_string(2, &str727), LP_OK);
    cks("c727 abi string val", str727, "saved_account_unlock_status");
    ck("c727 abi string bad", lp_c727_savedunlock_string(9, &str727), LP_INVALID_ARGUMENT);
    int32_t dd727 = 0;
    for (int k = 0; k < 4; k++) {
      ck("c727 abi decision rc", lp_c727_savedunlock_decision(k, &dd727), LP_OK);
      ck("c727 abi decision", dd727, 1); }
    ck("c727 abi decision bad", lp_c727_savedunlock_decision(9, &dd727), LP_INVALID_ARGUMENT);
    ck("c727 abi plan all", lp_c727_savedunlock_plan(1,1,1,1,1,1,1,1,1,1,&dd727), LP_OK);
    ck("c727 abi plan all val", dd727, 1);
    ck("c727 abi plan missing", lp_c727_savedunlock_plan(1,1,1,1,1,1,1,1,1,0,&dd727), LP_OK);
    ck("c727 abi plan missing val", dd727, 0);
    cons727.teardown();
    ck("c727 teardown counters", cons727.allowed() + cons727.prompted() + cons727.failedClosed() + cons727.begun() + cons727.released() + cons727.staleDropped(), 0);
    ck("c727 torn down", cons727.tornDown() ? 1 : 0, 1);
    ck("c727 status torn", cons727.status() == "torn_down" ? 1 : 0, 1);
    ck("c727 idle after teardown", cons727.inFlight() ? 1 : 0, 0);
  }

  { /* c729 region-restart countdown + evacuation */
    namespace rr = linkpoint::regionrestart;
    ck("c729 cycle", rr::kCycle, 729);
    ck("c729 decisions", rr::kDecisions, 4);
    ck("c729 cap", rr::kMaxRestartSeconds, 86400);
    ck("c729 tick", rr::kTickMs, 1000);
    cks("c729 status object", rr::kStatusObjectName, "region_restart_status");
    cks("c729 status key", rr::kStatusKey, "shell.session.region_restart_status");
    cks("c729 dialog object", rr::kDialogObjectName, "region_restart_dialog");
    cks("c729 countdown object", rr::kCountdownObjectName, "region_restart_countdown");
    cks("c729 landmark object", rr::kLandmarkListObjectName, "region_restart_landmark_list");
    cks("c729 title key", rr::kTitleKey, "region_restart_title");
    cks("c729 countdown key", rr::kCountdownKey, "region_restart_countdown");
    cks("c729 unknown key", rr::kUnknownDurationKey, "region_restart_unknown_duration");
    cks("c729 tp landmark key", rr::kTeleportLandmarkKey, "region_restart_teleport_landmark");
    cks("c729 tp home key", rr::kTeleportHomeKey, "region_restart_teleport_home");
    cks("c729 stay key", rr::kStayKey, "region_restart_stay");
    cks("c729 dismiss key", rr::kDismissKey, "region_restart_dismiss");
    cks("c729 cancelled key", rr::kCancelledNoticeKey, "region_restart_cancelled_notice");
    ck("c729 ok729", rr::regionRestartOk729() ? 1 : 0, 1);
    ck("c729 plan ok", rr::planOk729(1,1,1,1,1,1,1,1,1,1) ? 1 : 0, 1);
    ck("c729 plan missing", rr::planOk729(1,1,1,1,1,1,1,1,1,0) ? 1 : 0, 0);
    /* D-C729-1 classification */
    rr::AlertInput in729;
    in729.body = "Region 'Foo' will restart in 5:00";
    in729.currentRegion = "Bar";
    auto p729 = rr::classify(in729);
    ck("c729 restarting", p729.kind == rr::Kind::Restarting ? 1 : 0, 1);
    cks("c729 named region wins", p729.region.c_str(), "Foo");
    ck("c729 region named", p729.regionNamed ? 1 : 0, 1);
    ck("c729 colon duration", p729.seconds.value_or(-1), 300);
    in729.body = "The region will restart in 1:02:03";
    in729.currentRegion = "Foo";
    p729 = rr::classify(in729);
    ck("c729 hms duration", p729.seconds.value_or(-1), 3723);
    cks("c729 unnamed falls back", p729.region.c_str(), "Foo");
    ck("c729 unnamed flag", p729.regionNamed ? 1 : 0, 0);
    in729.body = "Region restart in 1h 5m 30s";
    ck("c729 composite", rr::classify(in729).seconds.value_or(-1), 3930);
    in729.body = "Simulator is restarting in 5 minutes";
    ck("c729 minutes text", rr::classify(in729).seconds.value_or(-1), 300);
    in729.body = "Region restarting in 90 seconds";
    ck("c729 seconds text", rr::classify(in729).seconds.value_or(-1), 90);
    in729.body = "Region restart soon";
    ck("c729 unknown duration", rr::classify(in729).seconds.has_value() ? 1 : 0, 0);
    in729.body = "The server is shutting down soon";
    ck("c729 broad shutdown none", rr::classify(in729).kind == rr::Kind::None ? 1 : 0, 1);
    in729.body = "Going down for maintenance, restarting in 5:00";
    ck("c729 broad going-down none", rr::classify(in729).kind == rr::Kind::None ? 1 : 0, 1);
    in729.body = "Region restart cancelled";
    ck("c729 cancel first", rr::classify(in729).kind == rr::Kind::Cancelled ? 1 : 0, 1);
    in729.body = "Region will not restart";
    ck("c729 will-not cancel", rr::classify(in729).kind == rr::Kind::Cancelled ? 1 : 0, 1);
    in729.body = "Hello resident";
    ck("c729 plain none", rr::classify(in729).kind == rr::Kind::None ? 1 : 0, 1);
    in729.body = "Region 'Foo' will restart";
    in729.senderIsObject = true;
    ck("c729 object excluded", rr::classify(in729).kind == rr::Kind::None ? 1 : 0, 1);
    in729.senderIsObject = false;
    /* structured params: explicit > text > generic */
    in729.params = {{"restart_seconds", "120"}, {"time", "999"}};
    ck("c729 explicit beats generic", rr::classify(in729).seconds.value_or(-1), 120);
    in729.params = {{"restart_minutes", "3"}};
    ck("c729 explicit minutes", rr::classify(in729).seconds.value_or(-1), 180);
    in729.params = {{"restart_seconds", "-30"}};
    ck("c729 negative unknown", rr::classify(in729).seconds.has_value() ? 1 : 0, 0);
    in729.params = {{"restart_seconds", "999999999"}};
    ck("c729 over-cap unknown", rr::classify(in729).seconds.has_value() ? 1 : 0, 0);
    in729.params = {{"restart_seconds", "86400"}};
    ck("c729 at cap", rr::classify(in729).seconds.value_or(-1), 86400);
    in729.params = {{"restart_seconds", "86401"}};
    ck("c729 past cap unknown", rr::classify(in729).seconds.has_value() ? 1 : 0, 0);
    in729.params = {{"restart_seconds", "90.2"}};
    ck("c729 fractional ceils", rr::classify(in729).seconds.value_or(-1), 91);
    in729.params = {{"restart_seconds", "abc"}};
    ck("c729 garbage unknown", rr::classify(in729).seconds.has_value() ? 1 : 0, 0);
    in729.params = {{"restart_seconds", "inf"}};
    ck("c729 inf unknown", rr::classify(in729).seconds.has_value() ? 1 : 0, 0);
    in729.params = {{"time", "45"}};
    ck("c729 generic last resort", rr::classify(in729).seconds.value_or(-1), 45);
    in729.body = "Region 'Foo' will restart in 2:00";
    ck("c729 text beats generic", rr::classify(in729).seconds.value_or(-1), 120);
    in729.params = {{"region_name", "Baz"}, {"restart_seconds", "60"}};
    p729 = rr::classify(in729);
    cks("c729 param region wins", p729.region.c_str(), "Baz");
    ck("c729 param region named", p729.regionNamed ? 1 : 0, 1);
    in729.params.clear();
    in729.body = "Region Foo will restart in 60 seconds";
    cks("c729 bare region", rr::classify(in729).region.c_str(), "Foo");
    /* D-C729-2 state machine */
    rr::Tracker tr729;
    rr::AlertInput a729;
    a729.body = "Region 'Foo' will restart in 5:00";
    a729.currentRegion = "Foo";
    ck("c729 started", tr729.apply(rr::classify(a729), a729.body, false, 1000, 7) == rr::Outcome::Started ? 1 : 0, 1);
    ck("c729 active", tr729.active().has_value() ? 1 : 0, 1);
    ck("c729 remaining", rr::remainingSeconds(*tr729.active(), 1000).value_or(-1), 300);
    ck("c729 remaining ceil", rr::remainingSeconds(*tr729.active(), 1500).value_or(-1), 300);
    ck("c729 remaining tick", rr::remainingSeconds(*tr729.active(), 2001).value_or(-1), 299);
    ck("c729 remaining past", rr::remainingSeconds(*tr729.active(), 999999).value_or(-1), 0);
    cks("c729 format mmss", rr::formatCountdown(300).c_str(), "05:00");
    cks("c729 format hmmss", rr::formatCountdown(3723).c_str(), "1:02:03");
    cks("c729 format zero", rr::formatCountdown(0).c_str(), "00:00");
    cks("c729 format negative", rr::formatCountdown(-5).c_str(), "00:00");
    ck("c729 announce 60", rr::announceAt(60) ? 1 : 0, 1);
    ck("c729 announce 10", rr::announceAt(10) ? 1 : 0, 1);
    ck("c729 no announce 59", rr::announceAt(59) ? 1 : 0, 0);
    a729.body = "Region 'Foo' will restart in 4:00";
    ck("c729 update in place", tr729.apply(rr::classify(a729), a729.body, true, 61000, 99) == rr::Outcome::UpdatedInPlace ? 1 : 0, 1);
    ck("c729 same notif id", tr729.active()->notificationId, 7);
    ck("c729 modal or-ed", tr729.active()->modal ? 1 : 0, 1);
    ck("c729 updated remaining", rr::remainingSeconds(*tr729.active(), 61000).value_or(-1), 240);
    ck("c729 strict id hit", tr729.stateFor(7) ? 1 : 0, 1);
    ck("c729 strict id stale", tr729.stateFor(99) ? 1 : 0, 0);
    a729.body = "Region 'Bar' restart cancelled";
    ck("c729 cancel mismatch", tr729.apply(rr::classify(a729), a729.body, false, 62000, 8) == rr::Outcome::CancelIgnoredMismatch ? 1 : 0, 1);
    ck("c729 mismatch keeps state", tr729.active().has_value() ? 1 : 0, 1);
    a729.body = "Region 'Bar' will restart in 3:00";
    ck("c729 supersede", tr729.apply(rr::classify(a729), a729.body, false, 63000, 8) == rr::Outcome::Superseded ? 1 : 0, 1);
    cks("c729 superseded region", tr729.active()->region.c_str(), "Bar");
    ck("c729 superseded id", tr729.active()->notificationId, 8);
    ck("c729 handshake same keeps", tr729.onHandshake("Bar") == rr::Outcome::Ignored ? 1 : 0, 1);
    ck("c729 handshake away clears", tr729.onHandshake("Foo") == rr::Outcome::ClearedLeftRegion ? 1 : 0, 1);
    ck("c729 cleared", tr729.active().has_value() ? 1 : 0, 0);
    a729.body = "Region 'Foo' will restart soon";
    tr729.apply(rr::classify(a729), a729.body, false, 0, 9);
    ck("c729 unknown no countdown", rr::remainingSeconds(*tr729.active(), 0).has_value() ? 1 : 0, 0);
    a729.body = "Region restart cancelled";
    a729.currentRegion = "Foo";
    ck("c729 unnamed cancel clears", tr729.apply(rr::classify(a729), a729.body, false, 1000, 10) == rr::Outcome::CancelledCleared ? 1 : 0, 1);
    a729.body = "Region 'Foo' will restart in 1:00";
    tr729.apply(rr::classify(a729), a729.body, false, 0, 11);
    ck("c729 disconnect clears", tr729.onDisconnect() == rr::Outcome::ClearedDisconnect ? 1 : 0, 1);
    ck("c729 disconnect idle", tr729.onDisconnect() == rr::Outcome::Ignored ? 1 : 0, 1);
    /* D-C729-3 evacuation */
    std::vector<rr::Landmark> lm729 = {
        {"i1", "a1", "Link label", false},
        {"i2", "a1", "Favorite label", true},
        {"i3", "", "Null asset", true},
        {"i4", "a2", "Other", false},
        {"i4", "a3", "Dup item", false},
        {"i5", "a4", "Fav two", true}};
    auto ev729 = rr::evacuationLandmarks(lm729);
    ck("c729 evac count", (long long)ev729.size(), 3);
    cks("c729 favorite label kept", ev729[0].label.c_str(), "Favorite label");
    ck("c729 favorite first", ev729[0].favorite ? 1 : 0, 1);
    cks("c729 fav two second", ev729[1].label.c_str(), "Fav two");
    cks("c729 other third", ev729[2].label.c_str(), "Other");
    ck("c729 evac empty", (long long)rr::evacuationLandmarks({}).size(), 0);
    auto plan729 = rr::evacuationPlan(rr::Surface::Dialog, rr::Action::Stay, true, true, true, 7);
    ck("c729 dialog stay markread", plan729.markRead ? 1 : 0, 1);
    ck("c729 dialog stay keepcard", plan729.keepCard ? 1 : 0, 1);
    ck("c729 dialog no dismisscard", plan729.dismissCard ? 1 : 0, 0);
    ck("c729 tp landmark enabled", plan729.teleportLandmarkEnabled ? 1 : 0, 1);
    ck("c729 tp home enabled", plan729.teleportHomeEnabled ? 1 : 0, 1);
    ck("c729 replaces id", plan729.replacesId, 7);
    ck("c729 freedesktop", plan729.useFreedesktopNotification ? 1 : 0, 1);
    ck("c729 arrows navigate", plan729.arrowKeysNavigateList ? 1 : 0, 1);
    cks("c729 enter action", plan729.enterAction, "teleport_selected_landmark");
    cks("c729 escape action", plan729.escapeAction, "dismiss_dialog_only");
    ck("c729 loaded no lazy", plan729.lazyLoadLandmarks ? 1 : 0, 0);
    plan729 = rr::evacuationPlan(rr::Surface::NotificationCard, rr::Action::TeleportHome, false, false, false, 7);
    ck("c729 card dismisses", plan729.dismissCard ? 1 : 0, 1);
    ck("c729 disconnected tp landmark off", plan729.teleportLandmarkEnabled ? 1 : 0, 0);
    ck("c729 disconnected tp home off", plan729.teleportHomeEnabled ? 1 : 0, 0);
    ck("c729 stay still enabled", plan729.stayEnabled ? 1 : 0, 1);
    ck("c729 lazy load empty", plan729.lazyLoadLandmarks ? 1 : 0, 1);
    plan729 = rr::evacuationPlan(rr::Surface::Dialog, rr::Action::Dismiss, true, false, true, 7);
    ck("c729 no selection tp off", plan729.teleportLandmarkEnabled ? 1 : 0, 0);
    ck("c729 dialog dismiss no markread", plan729.markRead ? 1 : 0, 0);
    /* D-C729-4 consumer + ABI */
    rr::Consumer cons729;
    rr::AlertInput c729;
    c729.body = "Region 'Foo' will restart in 5:00";
    c729.currentRegion = "Foo";
    ck("c729 consumer started", cons729.applyAlert(c729, 0, 7) == rr::Outcome::Started ? 1 : 0, 1);
    c729.body = "Region 'Foo' will restart in 4:00";
    ck("c729 consumer updated", cons729.applyAlert(c729, 60000, 99) == rr::Outcome::UpdatedInPlace ? 1 : 0, 1);
    c729.body = "Region 'Bar' restart cancelled";
    ck("c729 consumer mismatch", cons729.applyAlert(c729, 61000, 8) == rr::Outcome::CancelIgnoredMismatch ? 1 : 0, 1);
    c729.senderIsObject = true;
    c729.body = "Region 'Foo' will restart in 1:00";
    ck("c729 consumer object", cons729.applyAlert(c729, 62000, 9) == rr::Outcome::Ignored ? 1 : 0, 1);
    c729.senderIsObject = false;
    c729.body = "Region 'Foo' restart cancelled";
    ck("c729 consumer cancelled", cons729.applyAlert(c729, 63000, 10) == rr::Outcome::CancelledCleared ? 1 : 0, 1);
    ck("c729 count started", cons729.started(), 1);
    ck("c729 count updated", cons729.updated(), 1);
    ck("c729 count mismatch", cons729.cancelMismatch(), 1);
    ck("c729 count object", cons729.objectExcluded(), 1);
    ck("c729 count cancelled", cons729.cancelled(), 1);
    ck("c729 status", cons729.status() == "shell.session.region_restart_status:1/1/1" ? 1 : 0, 1);
    int64_t v729 = 0;
    ck("c729 abi cycle rc", lp_c729_regionrestart_constant(1, &v729), LP_OK);
    ck("c729 abi cycle", v729, 729);
    ck("c729 abi decisions rc", lp_c729_regionrestart_constant(2, &v729), LP_OK);
    ck("c729 abi decisions", v729, 4);
    ck("c729 abi cap rc", lp_c729_regionrestart_constant(3, &v729), LP_OK);
    ck("c729 abi cap", v729, 86400);
    ck("c729 abi bad", lp_c729_regionrestart_constant(99, &v729), LP_INVALID_ARGUMENT);
    ck("c729 abi null", lp_c729_regionrestart_constant(0, nullptr), LP_INVALID_ARGUMENT);
    const char* str729 = nullptr;
    ck("c729 abi string rc", lp_c729_regionrestart_string(2, &str729), LP_OK);
    cks("c729 abi string val", str729, "region_restart_status");
    ck("c729 abi string bad", lp_c729_regionrestart_string(9, &str729), LP_INVALID_ARGUMENT);
    int32_t dd729 = 0;
    for (int k = 0; k < 4; k++) {
      ck("c729 abi decision rc", lp_c729_regionrestart_decision(k, &dd729), LP_OK);
      ck("c729 abi decision", dd729, 1); }
    ck("c729 abi decision bad", lp_c729_regionrestart_decision(9, &dd729), LP_INVALID_ARGUMENT);
    ck("c729 abi plan all", lp_c729_regionrestart_plan(1,1,1,1,1,1,1,1,1,1,&dd729), LP_OK);
    ck("c729 abi plan all val", dd729, 1);
    ck("c729 abi plan missing", lp_c729_regionrestart_plan(1,1,1,1,1,1,1,1,1,0,&dd729), LP_OK);
    ck("c729 abi plan missing val", dd729, 0);
    cons729.teardown();
    ck("c729 teardown counters", cons729.started() + cons729.updated() + cons729.cancelled() + cons729.cancelMismatch() + cons729.objectExcluded(), 0);
    ck("c729 torn down", cons729.tornDown() ? 1 : 0, 1);
    ck("c729 status torn", cons729.status() == "torn_down" ? 1 : 0, 1);
    ck("c729 idle after teardown", cons729.tracker().active().has_value() ? 1 : 0, 0);
  }

  /* C730 outfit prefetch queue (Android 99550b9d). */
  { namespace op = linkpoint::outfitprefetch;
    ck("c730 ok730", op::outfitPrefetchOk730() ? 1 : 0, 1);
    ck("c730 cycle", op::kCycle, 730);
    ck("c730 decisions", op::kDecisions, 4);
    cks("c730 status obj", op::kStatusObjectName, "outfit_prefetch_status");
    cks("c730 status key", op::kStatusKey, "shell.outfit.prefetch_status");
    cks("c730 busy key", op::kBusyReasonKey, "shell.outfit.busy_in_progress");
    cks("c730 queued key", op::kQueuedKey, "shell.outfit.prefetch_queued");
    /* D-C730-1 classification */
    ck("c730 wear queueable", op::canQueueWearPrefetch(true, true) ? 1 : 0, 1);
    ck("c730 wear no cap", op::canQueueWearPrefetch(false, true) ? 1 : 0, 0);
    ck("c730 wear no need", op::canQueueWearPrefetch(true, false) ? 1 : 0, 0);
    ck("c730 wear neither", op::canQueueWearPrefetch(false, false) ? 1 : 0, 0);
    ck("c730 attach needsfetch", op::canQueueAttachPrefetch(true, op::LinkResolution::NeedsFetch) ? 1 : 0, 1);
    ck("c730 attach resolved", op::canQueueAttachPrefetch(true, op::LinkResolution::Resolved) ? 1 : 0, 0);
    ck("c730 attach unresolvable", op::canQueueAttachPrefetch(true, op::LinkResolution::Unresolvable) ? 1 : 0, 0);
    ck("c730 attach no cap", op::canQueueAttachPrefetch(false, op::LinkResolution::NeedsFetch) ? 1 : 0, 0);
    ck("c730 admit notconn first", op::admitWear(false, true, true, true) == op::Admission::NotConnected ? 1 : 0, 1);
    ck("c730 admit notconn idle", op::admitWear(false, false, true, true) == op::Admission::NotConnected ? 1 : 0, 1);
    ck("c730 admit idle queueable", op::admitWear(true, false, true, true) == op::Admission::ProceedImmediate ? 1 : 0, 1);
    ck("c730 admit idle resolved", op::admitAttach(true, false, true, op::LinkResolution::Resolved) == op::Admission::ProceedImmediate ? 1 : 0, 1);
    ck("c730 admit busy wear queues", op::admitWear(true, true, true, true) == op::Admission::QueuePrefetch ? 1 : 0, 1);
    ck("c730 admit busy attach queues", op::admitAttach(true, true, true, op::LinkResolution::NeedsFetch) == op::Admission::QueuePrefetch ? 1 : 0, 1);
    ck("c730 admit busy resolved fails", op::admitAttach(true, true, true, op::LinkResolution::Resolved) == op::Admission::FailBusy ? 1 : 0, 1);
    ck("c730 admit busy wear resolved fails", op::admitWear(true, true, true, false) == op::Admission::FailBusy ? 1 : 0, 1);
    ck("c730 admit busy no cap fails", op::admitWear(true, true, false, true) == op::Admission::FailBusy ? 1 : 0, 1);
    ck("c730 admit busy attach no cap", op::admitAttach(true, true, false, op::LinkResolution::NeedsFetch) == op::Admission::FailBusy ? 1 : 0, 1);
    ck("c730 admit busy unresolvable", op::admitAttach(true, true, true, op::LinkResolution::Unresolvable) == op::Admission::FailBusy ? 1 : 0, 1);
    auto r730 = op::resultFor(op::Admission::QueuePrefetch);
    ck("c730 queued success", r730.success ? 1 : 0, 1);
    ck("c730 queued pending", r730.pending ? 1 : 0, 1);
    ck("c730 queued no error notice", r730.noticeError ? 1 : 0, 0);
    cks("c730 queued reason key", r730.reasonKey, "shell.outfit.prefetch_queued");
    r730 = op::resultFor(op::Admission::FailBusy);
    ck("c730 busy not success", r730.success ? 1 : 0, 0);
    ck("c730 busy not pending", r730.pending ? 1 : 0, 0);
    ck("c730 busy error notice", r730.noticeError ? 1 : 0, 1);
    cks("c730 busy reason key", r730.reasonKey, "shell.outfit.busy_in_progress");
    r730 = op::resultFor(op::Admission::NotConnected);
    ck("c730 notconn not success", r730.success ? 1 : 0, 0);
    cks("c730 notconn key", r730.reasonKey, "shell.outfit.not_connected");
    r730 = op::resultFor(op::Admission::ProceedImmediate);
    ck("c730 immediate success", r730.success ? 1 : 0, 1);
    ck("c730 immediate not pending", r730.pending ? 1 : 0, 0);
    /* D-C730-2 generation guard */
    op::MutationGuard g730;
    ck("c730 guard idle initially", g730.idle() ? 1 : 0, 1);
    ck("c730 guard gen0", (long long)g730.generation(), 0);
    auto gen730a = g730.acquire("folderA");
    ck("c730 acquire gen", gen730a ? (long long)*gen730a : -1, 1);
    ck("c730 busy after acquire", g730.busy() ? 1 : 0, 1);
    ck("c730 mutex after acquire", g730.mutexLocked() ? 1 : 0, 1);
    ck("c730 not idle held", g730.idle() ? 1 : 0, 0);
    cks("c730 active folder", g730.activeFolder().c_str(), "folderA");
    g730.unlockMutex();
    ck("c730 mutex unlocked first", g730.mutexLocked() ? 1 : 0, 0);
    ck("c730 busy survives unlock", g730.busy() ? 1 : 0, 1);
    ck("c730 not idle before clear", g730.idle() ? 1 : 0, 0);
    auto gen730b = g730.acquire("folderB");
    ck("c730 successor gen", gen730b ? (long long)*gen730b : -1, 2);
    ck("c730 stale clear refused", g730.clearIfCurrent(*gen730a) ? 1 : 0, 0);
    ck("c730 successor busy kept", g730.busy() ? 1 : 0, 1);
    cks("c730 successor folder kept", g730.activeFolder().c_str(), "folderB");
    ck("c730 successor release clears", g730.release(*gen730b) ? 1 : 0, 1);
    ck("c730 idle after release", g730.idle() ? 1 : 0, 1);
    ck("c730 folder cleared", g730.activeFolder().empty() ? 1 : 0, 1);
    auto gen730c = g730.acquire("");
    ck("c730 gen monotonic", gen730c ? (long long)*gen730c : -1, 3);
    ck("c730 release current", g730.release(*gen730c) ? 1 : 0, 1);
    ck("c730 double clear stale", g730.clearIfCurrent(*gen730b) ? 1 : 0, 0);
    /* D-C730-3 queue serialization */
    op::Consumer cons730;
    auto op730 = cons730.beginOperation("outfitA");
    ck("c730 begin op", op730 ? 1 : 0, 1);
    ck("c730 begin op twice refused", cons730.beginOperation("outfitB") ? 1 : 0, 0);
    auto q730 = cons730.wear(true, true, true, "link1", "target1", false);
    ck("c730 queued wear success", q730.success ? 1 : 0, 1);
    ck("c730 queued wear pending", q730.pending ? 1 : 0, 1);
    ck("c730 queue size 1", (long long)cons730.queued(), 1);
    ck("c730 no rez while held", cons730.completeQueued(true, true, true) == op::Completion::BlockedByGuard ? 1 : 0, 1);
    ck("c730 still queued held", (long long)cons730.queued(), 1);
    auto f730 = cons730.attach(true, true, op::LinkResolution::Resolved, "sword", "sword");
    ck("c730 resolved attach fails busy", f730.success ? 1 : 0, 0);
    cks("c730 resolved busy key", f730.reasonKey, "shell.outfit.busy_in_progress");
    ck("c730 failbusy leaves queue", (long long)cons730.queued(), 1);
    auto q730b = cons730.attach(true, true, op::LinkResolution::NeedsFetch, "link2", "target2");
    ck("c730 queued attach success", q730b.success ? 1 : 0, 1);
    ck("c730 queue size 2 fifo", (long long)cons730.queued(), 2);
    auto dup730 = cons730.wear(true, true, true, "link1", "target1", false);
    ck("c730 duplicate queues counted", dup730.success ? 1 : 0, 1);
    ck("c730 queue size 3 dup", (long long)cons730.queued(), 3);
    ck("c730 end op clears", cons730.endOperation(*op730) ? 1 : 0, 1);
    ck("c730 idle after op", cons730.guard().idle() ? 1 : 0, 1);
    ck("c730 complete mutated", cons730.completeQueued(true, true, true) == op::Completion::Mutated ? 1 : 0, 1);
    ck("c730 queue drains one", (long long)cons730.queued(), 2);
    ck("c730 guard idle between", cons730.guard().idle() ? 1 : 0, 1);
    ck("c730 complete disconnect drop", cons730.completeQueued(false, true, true) == op::Completion::DroppedDisconnected ? 1 : 0, 1);
    ck("c730 complete fetchfail drop", cons730.completeQueued(true, false, true) == op::Completion::DroppedFetchFailed ? 1 : 0, 1);
    ck("c730 queue empty drained", (long long)cons730.queued(), 0);
    ck("c730 complete empty blocked", cons730.completeQueued(true, true, true) == op::Completion::BlockedByGuard ? 1 : 0, 1);
    /* unresolved drop + not-connected admission */
    auto op730b = cons730.beginOperation("outfitC");
    cons730.wear(true, true, true, "link3", "target3", true);
    cons730.endOperation(*op730b);
    ck("c730 unresolved drop", cons730.completeQueued(true, true, false) == op::Completion::DroppedUnresolved ? 1 : 0, 1);
    auto nc730 = cons730.wear(false, true, true, "link4", "target4", false);
    ck("c730 notconn wear refused", nc730.success ? 1 : 0, 0);
    ck("c730 notconn not queued", (long long)cons730.queued(), 0);
    auto idle730 = cons730.wear(true, true, true, "link5", "target5", false);
    ck("c730 idle wear immediate", idle730.admission == op::Admission::ProceedImmediate ? 1 : 0, 1);
    ck("c730 idle wear not queued", (long long)cons730.queued(), 0);
    /* D-C730-4 plan + counters + ABI */
    auto plan730 = op::shellPlan(op::Admission::QueuePrefetch);
    ck("c730 plan enabled queued", plan730.wearAttachEnabled ? 1 : 0, 1);
    ck("c730 plan pending", plan730.showPending ? 1 : 0, 1);
    ck("c730 plan polite", plan730.politeAnnounce ? 1 : 0, 1);
    ck("c730 plan not assertive", plan730.assertiveAnnounce ? 1 : 0, 0);
    ck("c730 plan no focus steal", plan730.stealFocus ? 1 : 0, 0);
    ck("c730 plan esc no cancel", plan730.escCancelsQueue ? 1 : 0, 0);
    cks("c730 plan obj", plan730.statusObjectName, "outfit_prefetch_status");
    plan730 = op::shellPlan(op::Admission::FailBusy);
    ck("c730 plan busy reason", plan730.showBusyReason ? 1 : 0, 1);
    ck("c730 plan busy disabled", plan730.wearAttachEnabled ? 1 : 0, 0);
    plan730 = op::shellPlan(op::Admission::NotConnected);
    ck("c730 plan notconn disabled", plan730.wearAttachEnabled ? 1 : 0, 0);
    ck("c730 count operations", (long long)cons730.operations(), 2);
    ck("c730 count queued", (long long)cons730.queuedCount(), 4);
    ck("c730 count failbusy", (long long)cons730.failBusyCount(), 1);
    ck("c730 count notconn", (long long)cons730.notConnectedCount(), 1);
    ck("c730 count mutated", (long long)cons730.mutatedCount(), 1);
    ck("c730 count dropped", (long long)cons730.droppedCount(), 3);
    ck("c730 status", cons730.status() == "shell.outfit.prefetch_status:4/1/1" ? 1 : 0, 1);
    int64_t v730 = 0;
    ck("c730 abi cycle rc", lp_c730_outfitprefetch_constant(1, &v730), LP_OK);
    ck("c730 abi cycle", (long long)v730, 730);
    ck("c730 abi decisions rc", lp_c730_outfitprefetch_constant(2, &v730), LP_OK);
    ck("c730 abi decisions", (long long)v730, 4);
    ck("c730 abi link rc", lp_c730_outfitprefetch_constant(3, &v730), LP_OK);
    ck("c730 abi link asset", (long long)v730, 24);
    ck("c730 abi bad", lp_c730_outfitprefetch_constant(99, &v730), LP_INVALID_ARGUMENT);
    ck("c730 abi null", lp_c730_outfitprefetch_constant(0, nullptr), LP_INVALID_ARGUMENT);
    const char* str730 = nullptr;
    ck("c730 abi string rc", lp_c730_outfitprefetch_string(2, &str730), LP_OK);
    cks("c730 abi string val", str730, "outfit_prefetch_status");
    ck("c730 abi string bad", lp_c730_outfitprefetch_string(9, &str730), LP_INVALID_ARGUMENT);
    int32_t dd730 = 0;
    for (int k = 0; k < 4; k++) {
      ck("c730 abi decision rc", lp_c730_outfitprefetch_decision(k, &dd730), LP_OK);
      ck("c730 abi decision", dd730, 1); }
    ck("c730 abi decision bad", lp_c730_outfitprefetch_decision(9, &dd730), LP_INVALID_ARGUMENT);
    ck("c730 abi plan all", lp_c730_outfitprefetch_plan(1,1,1,1,1,1,1,1,1,1,&dd730), LP_OK);
    ck("c730 abi plan all val", dd730, 1);
    ck("c730 abi plan missing", lp_c730_outfitprefetch_plan(1,1,1,1,1,1,1,1,1,0,&dd730), LP_OK);
    ck("c730 abi plan missing val", dd730, 0);
    cons730.teardown();
    ck("c730 teardown counters", (long long)(cons730.queuedCount() + cons730.mutatedCount() + cons730.failBusyCount() + cons730.droppedCount()), 0);
    ck("c730 torn down", cons730.tornDown() ? 1 : 0, 1);
    ck("c730 status torn", cons730.status() == "torn_down" ? 1 : 0, 1);
    ck("c730 idle after teardown", cons730.guard().idle() ? 1 : 0, 1);
    ck("c730 queue after teardown", (long long)cons730.queued(), 0);
  }

  /* C731 RLVa @shownames/@showloc host (Apple 4add998d/3b349bf6). */
  { namespace nl = linkpoint::rlvanameloc;
    ck("c731 ok731", nl::rlvaNameLocationOk731() ? 1 : 0, 1);
    ck("c731 cycle", nl::kCycle, 731);
    ck("c731 decisions", nl::kDecisions, 4);
    cks("c731 status obj", nl::kStatusObjectName, "rlva_name_location_status");
    cks("c731 status key", nl::kStatusKey, "shell.rlva.name_location_status");
    cks("c731 resident fallback key", nl::kResidentFallbackKey, "shell.rlva.resident_fallback");
    cks("c731 location fallback key", nl::kLocationFallbackKey, "shell.rlva.location_unknown");
    cks("c731 copy help key", nl::kCopyGatedHelpKey, "shell.rlva.copy_gated_help");
    ck("c731 harness includes policy", slurp("tools/build_manifest_harness.cpp").find("RlvaNameLocationHostPolicy.h") != std::string::npos ? 1 : 0, 1);
    ck("c731 cmake lists policy", slurp("CMakeLists.txt").find("RlvaNameLocationHostPolicy.h") != std::string::npos ? 1 : 0, 1);
    ck("c731 doc exists", exists("docs/C731-RLVA-NAME-LOCATION-HOST-PARAMETERS.md") ? 1 : 0, 1);
    /* D-C731-1 gate snapshot */
    nl::RestrictionSnapshot s731{7, true, true, false, true};
    ck("c731 shownames hides", nl::hideNames(s731) ? 1 : 0, 1);
    ck("c731 showloc hides", nl::hideLocation(s731) ? 1 : 0, 1);
    s731 = {7, true, false, true, false};
    ck("c731 tags alone hides names", nl::hideNames(s731) ? 1 : 0, 1);
    ck("c731 tags alone loc shown", nl::hideLocation(s731) ? 1 : 0, 0);
    s731 = {7, true, false, false, false};
    ck("c731 both lifted names shown", nl::hideNames(s731) ? 1 : 0, 0);
    s731 = {7, false, true, true, true};
    ck("c731 rlva off names shown", nl::hideNames(s731) ? 1 : 0, 0);
    ck("c731 rlva off loc shown", nl::hideLocation(s731) ? 1 : 0, 0);
    s731 = {7, true, true, false, true};
    ck("c731 current gen", nl::isCurrent(s731, 7) ? 1 : 0, 1);
    ck("c731 stale gen", nl::isCurrent(s731, 8) ? 1 : 0, 0);
    ck("c731 gen zero never current", nl::isCurrent({0, true, false, false, false}, 0) ? 1 : 0, 0);
    auto g731 = nl::effectiveGate(s731, 7);
    ck("c731 gate hidden names", g731.hideNames ? 1 : 0, 1);
    ck("c731 gate hidden loc", g731.hideLocation ? 1 : 0, 1);
    ck("c731 gate not stale", g731.stale ? 1 : 0, 0);
    auto stale731 = nl::effectiveGate({7, true, false, false, false}, 8);
    ck("c731 stale fails closed names", stale731.hideNames ? 1 : 0, 1);
    ck("c731 stale fails closed loc", stale731.hideLocation ? 1 : 0, 1);
    ck("c731 stale flagged", stale731.stale ? 1 : 0, 1);
    nl::EffectiveGate shown731{false, false, false};
    nl::EffectiveGate hidden731{true, true, false};
    /* D-C731-2 projection at source */
    ck("c731 resident hidden nullopt", nl::displayResidentName(hidden731, "Ada Lovelace").has_value() ? 1 : 0, 0);
    ck("c731 resident shown", nl::displayResidentName(shown731, "Ada Lovelace") == std::optional<std::string>("Ada Lovelace") ? 1 : 0, 1);
    ck("c731 resident trimmed", nl::displayResidentName(shown731, "  Ada  ") == std::optional<std::string>("Ada") ? 1 : 0, 1);
    ck("c731 resident blank shown nullopt", nl::displayResidentName(shown731, "   ").has_value() ? 1 : 0, 0);
    ck("c731 resident empty hidden nullopt", nl::displayResidentName(hidden731, "").has_value() ? 1 : 0, 0);
    ck("c731 sender other hidden", nl::chatSenderDisplayName(hidden731, nl::SenderKind::OtherResident, "Ada").has_value() ? 1 : 0, 0);
    ck("c731 sender other shown", nl::chatSenderDisplayName(shown731, nl::SenderKind::OtherResident, "Ada") == std::optional<std::string>("Ada") ? 1 : 0, 1);
    ck("c731 sender self exempt", nl::chatSenderDisplayName(hidden731, nl::SenderKind::Self, "Me") == std::optional<std::string>("Me") ? 1 : 0, 1);
    ck("c731 sender object exempt", nl::chatSenderDisplayName(hidden731, nl::SenderKind::Object, "Door") == std::optional<std::string>("Door") ? 1 : 0, 1);
    ck("c731 sender self empty fallback", nl::chatSenderDisplayName(hidden731, nl::SenderKind::Self, "").has_value() ? 1 : 0, 0);
    ck("c731 sender object blank fallback", nl::chatSenderDisplayName(shown731, nl::SenderKind::Object, "  ").has_value() ? 1 : 0, 0);
    ck("c731 location hidden nullopt", nl::displayLocationName(hidden731, "Region").has_value() ? 1 : 0, 0);
    ck("c731 location shown trimmed", nl::displayLocationName(shown731, " Region ") == std::optional<std::string>("Region") ? 1 : 0, 1);
    ck("c731 location blank nullopt", nl::displayLocationName(shown731, " ").has_value() ? 1 : 0, 0);
    ck("c731 search real suppressed", nl::residentNameMatches(hidden731, "ada lovelace", "ada", "resident") ? 1 : 0, 0);
    ck("c731 search fallback matches", nl::residentNameMatches(hidden731, "ada lovelace", "resid", "resident") ? 1 : 0, 1);
    ck("c731 search shown real matches", nl::residentNameMatches(shown731, "ada lovelace", "ada", "resident") ? 1 : 0, 1);
    ck("c731 search shown miss", nl::residentNameMatches(shown731, "ada lovelace", "bob", "resident") ? 1 : 0, 0);
    ck("c731 search empty query", nl::residentNameMatches(hidden731, "ada", "", "resident") ? 1 : 0, 1);
    ck("c731 mention suppressed hidden", nl::mentionCandidatesSuppressed(hidden731) ? 1 : 0, 1);
    ck("c731 mention allowed shown", nl::mentionCandidatesSuppressed(shown731) ? 1 : 0, 0);
    ck("c731 name sort hidden fallback", nl::effectiveRadarSort(hidden731, nl::RadarSort::Name) == nl::RadarSort::DistanceThenId ? 1 : 0, 1);
    ck("c731 distance sort preserved", nl::effectiveRadarSort(hidden731, nl::RadarSort::Distance) == nl::RadarSort::Distance ? 1 : 0, 1);
    ck("c731 name sort shown kept", nl::effectiveRadarSort(shown731, nl::RadarSort::Name) == nl::RadarSort::Name ? 1 : 0, 1);
    /* D-C731-3 surfaces + copy */
    const nl::Surface nameSurfaces[] = {nl::Surface::RadarLabel, nl::Surface::MinimapLabel, nl::Surface::ResidentList, nl::Surface::ContextHeader, nl::Surface::ProfileTitle, nl::Surface::ChatSenderHeader, nl::Surface::MentionBanner, nl::Surface::InlineLinkSender, nl::Surface::AccessibleName, nl::Surface::Announcement, nl::Surface::WindowTitle, nl::Surface::Toast};
    for (auto sf : nameSurfaces) {
      auto p = nl::surfacePlan(hidden731, sf);
      ck("c731 name surface gated", p.gated ? 1 : 0, 1);
      ck("c731 name surface fallback key", std::string(p.fallbackKey) == nl::kResidentFallbackKey ? 1 : 0, 1);
      ck("c731 name surface transcript untouched", p.storedTranscriptTouched ? 1 : 0, 0);
      auto q = nl::surfacePlan(shown731, sf);
      ck("c731 name surface shown ungated", q.gated ? 1 : 0, 0);
    }
    ck("c731 accessible name gated", nl::surfacePlan(hidden731, nl::Surface::AccessibleName).accessibleNameGated ? 1 : 0, 1);
    ck("c731 announcement at ingest", nl::surfacePlan(hidden731, nl::Surface::Announcement).announcementAtIngest ? 1 : 0, 1);
    auto tp731 = nl::surfacePlan(hidden731, nl::Surface::TeleportRegionRow);
    ck("c731 teleport row gated", tp731.gated ? 1 : 0, 1);
    ck("c731 teleport fallback key", std::string(tp731.fallbackKey) == nl::kLocationFallbackKey ? 1 : 0, 1);
    ck("c731 teleport shown ungated", nl::surfacePlan(shown731, nl::Surface::TeleportRegionRow).gated ? 1 : 0, 0);
    auto cn731 = nl::surfacePlan(hidden731, nl::Surface::CopyName);
    ck("c731 copy name gated", cn731.gated ? 1 : 0, 1);
    ck("c731 copy name disabled hidden", cn731.enabled ? 1 : 0, 0);
    ck("c731 copy name help key", std::string(cn731.helpKey) == nl::kCopyGatedHelpKey ? 1 : 0, 1);
    ck("c731 copy name enabled shown", nl::surfacePlan(shown731, nl::Surface::CopyName).enabled ? 1 : 0, 1);
    auto cs731 = nl::surfacePlan(hidden731, nl::Surface::CopySlurl);
    ck("c731 copy slurl disabled hidden", cs731.enabled ? 1 : 0, 0);
    ck("c731 copy slurl loc fallback", std::string(cs731.fallbackKey) == nl::kLocationFallbackKey ? 1 : 0, 1);
    auto ex731 = nl::surfacePlan(hidden731, nl::Surface::TranscriptExport);
    ck("c731 export gated labels", ex731.gated ? 1 : 0, 1);
    ck("c731 export enabled hidden", ex731.enabled ? 1 : 0, 1);
    ck("c731 export transcript untouched", ex731.storedTranscriptTouched ? 1 : 0, 0);
    /* D-C731-4 consumer + Qt plan */
    auto plan731 = nl::shellPlan();
    ck("c731 plan polite toggle", plan731.politeAnnounceOnToggle ? 1 : 0, 1);
    ck("c731 plan not assertive", plan731.assertiveAnnounce ? 1 : 0, 0);
    ck("c731 plan no per-row storm", plan731.perRowAnnounce ? 1 : 0, 0);
    ck("c731 plan no focus steal", plan731.stealFocus ? 1 : 0, 0);
    ck("c731 plan selection unmoved", plan731.moveSelection ? 1 : 0, 0);
    ck("c731 plan opaque row name", plan731.opaqueRowObjectName ? 1 : 0, 1);
    ck("c731 plan keys only", plan731.keysOnly ? 1 : 0, 1);
    nl::Consumer cons731;
    ck("c731 consumer starts fail-closed", cons731.gate().hideNames ? 1 : 0, 1);
    const char* ann731 = cons731.adoptSnapshot({7, true, false, false, false}, 7);
    cks("c731 adopt shown announce key", ann731, "shell.rlva.names_shown");
    ck("c731 resident shown via consumer", cons731.residentName("Ada") == std::optional<std::string>("Ada") ? 1 : 0, 1);
    ann731 = cons731.adoptSnapshot({7, true, true, false, true}, 7);
    cks("c731 toggle hidden announce key", ann731, "shell.rlva.names_hidden");
    ck("c731 resident anonymised", cons731.residentName("Ada").has_value() ? 1 : 0, 0);
    ck("c731 sender other anonymised", cons731.senderName(nl::SenderKind::OtherResident, "Ada").has_value() ? 1 : 0, 0);
    ck("c731 sender self exempt consumer", cons731.senderName(nl::SenderKind::Self, "Me") == std::optional<std::string>("Me") ? 1 : 0, 1);
    ck("c731 location hidden consumer", cons731.locationName("Region").has_value() ? 1 : 0, 0);
    ck("c731 copy gated consumer", cons731.plan(nl::Surface::CopyName).enabled ? 1 : 0, 0);
    ann731 = cons731.adoptSnapshot({7, true, true, false, true}, 7);
    ck("c731 readopt same gate silent", std::string(ann731).empty() ? 1 : 0, 1);
    ann731 = cons731.adoptSnapshot({8, true, false, false, false}, 8);
    cks("c731 account switch shown key", ann731, "shell.rlva.names_shown");
    ck("c731 prior gate not carried", cons731.gate().hideNames ? 1 : 0, 0);
    ann731 = cons731.adoptSnapshot({8, true, false, false, false}, 9);
    ck("c731 stale adopt fail closed", cons731.gate().hideNames ? 1 : 0, 1);
    ck("c731 adoptions counted", (long long)cons731.adoptions(), 5);
    ck("c731 stale adoptions counted", (long long)cons731.staleAdoptions(), 1);
    ck("c731 toggles counted", (long long)cons731.toggles(), 4);
    ck("c731 shown counted", (long long)cons731.shown(), 1);
    ck("c731 anonymised counted", (long long)cons731.anonymised(), 2);
    ck("c731 exempt counted", (long long)cons731.exempt(), 1);
    ck("c731 location hidden counted", (long long)cons731.locationHidden(), 1);
    ck("c731 copy gated counted", (long long)cons731.copyGated(), 1);
    ck("c731 status shape", cons731.status().rfind("shell.rlva.name_location_status:", 0) == 0 ? 1 : 0, 1);
    /* ABI */
    int64_t v731 = 0;
    ck("c731 abi const rc", lp_c731_rlvanameloc_constant(0, &v731), LP_OK);
    ck("c731 abi const link", (long long)v731, 1);
    ck("c731 abi cycle rc", lp_c731_rlvanameloc_constant(1, &v731), LP_OK);
    ck("c731 abi cycle", (long long)v731, 731);
    ck("c731 abi decisions rc", lp_c731_rlvanameloc_constant(2, &v731), LP_OK);
    ck("c731 abi decisions", (long long)v731, 4);
    ck("c731 abi surfaces rc", lp_c731_rlvanameloc_constant(3, &v731), LP_OK);
    ck("c731 abi surfaces", (long long)v731, 16);
    ck("c731 abi bad", lp_c731_rlvanameloc_constant(99, &v731), LP_INVALID_ARGUMENT);
    ck("c731 abi null", lp_c731_rlvanameloc_constant(0, nullptr), LP_INVALID_ARGUMENT);
    const char* str731 = nullptr;
    ck("c731 abi string rc", lp_c731_rlvanameloc_string(2, &str731), LP_OK);
    cks("c731 abi string val", str731, "rlva_name_location_status");
    ck("c731 abi string bad", lp_c731_rlvanameloc_string(9, &str731), LP_INVALID_ARGUMENT);
    int32_t dd731 = 0;
    for (int k = 0; k < 4; k++) {
      ck("c731 abi decision rc", lp_c731_rlvanameloc_decision(k, &dd731), LP_OK);
      ck("c731 abi decision", dd731, 1); }
    ck("c731 abi decision bad", lp_c731_rlvanameloc_decision(9, &dd731), LP_INVALID_ARGUMENT);
    ck("c731 abi plan all", lp_c731_rlvanameloc_plan(1,1,1,1,1,1,1,1,1,1,&dd731), LP_OK);
    ck("c731 abi plan all val", dd731, 1);
    ck("c731 abi plan missing", lp_c731_rlvanameloc_plan(1,1,1,1,1,1,1,1,1,0,&dd731), LP_OK);
    ck("c731 abi plan missing val", dd731, 0);
    cons731.teardown();
    ck("c731 teardown counters", (long long)(cons731.shown() + cons731.anonymised() + cons731.toggles() + cons731.copyGated()), 0);
    ck("c731 torn down", cons731.tornDown() ? 1 : 0, 1);
    ck("c731 status torn", cons731.status() == "torn_down" ? 1 : 0, 1);
    ck("c731 gate fail-closed after teardown", cons731.gate().hideNames ? 1 : 0, 1);
  }

  { namespace bf = linkpoint::biofail;
    ck("c732 ok732", bf::biometricFailureOk732() ? 1 : 0, 1);
    ck("c732 cycle", bf::kCycle, 732);
    ck("c732 decisions", bf::kDecisions, 4);
    ck("c732 categories", bf::kCategories, 4);
    ck("c732 diag cap", (long long)bf::kDiagnosticsCap, 240);
    cks("c732 status obj", bf::kStatusObjectName, "biometric_failure_status");
    cks("c732 status key", bf::kStatusKey, "shell.biometric.failure_status");
    cks("c732 lockout key", bf::kLockoutKey, "shell.biometric.failure.lockout");
    cks("c732 timeout key", bf::kTimeoutKey, "shell.biometric.failure.timeout");
    cks("c732 hardware key", bf::kHardwareKey, "shell.biometric.failure.hardware_unavailable");
    cks("c732 generic key", bf::kGenericKey, "shell.biometric.failure.generic");
    /* D-C732-1 mapping: every kind */
    ck("c732 map lockout", bf::categoryFor(bf::AuthErrorKind::Lockout) == bf::FailureCategory::Lockout ? 1 : 0, 1);
    ck("c732 map lockout perm", bf::categoryFor(bf::AuthErrorKind::LockoutPermanent) == bf::FailureCategory::Lockout ? 1 : 0, 1);
    ck("c732 map timeout", bf::categoryFor(bf::AuthErrorKind::Timeout) == bf::FailureCategory::Timeout ? 1 : 0, 1);
    ck("c732 map hw unavail", bf::categoryFor(bf::AuthErrorKind::HardwareUnavailable) == bf::FailureCategory::HardwareUnavailable ? 1 : 0, 1);
    ck("c732 map hw absent", bf::categoryFor(bf::AuthErrorKind::HardwareNotPresent) == bf::FailureCategory::HardwareUnavailable ? 1 : 0, 1);
    ck("c732 map no biometrics", bf::categoryFor(bf::AuthErrorKind::NoBiometrics) == bf::FailureCategory::HardwareUnavailable ? 1 : 0, 1);
    ck("c732 map no credential", bf::categoryFor(bf::AuthErrorKind::NoDeviceCredential) == bf::FailureCategory::HardwareUnavailable ? 1 : 0, 1);
    ck("c732 map security update", bf::categoryFor(bf::AuthErrorKind::SecurityUpdateRequired) == bf::FailureCategory::HardwareUnavailable ? 1 : 0, 1);
    ck("c732 map unknown generic", bf::categoryFor(bf::AuthErrorKind::Unknown) == bf::FailureCategory::Generic ? 1 : 0, 1);
    ck("c732 map none generic", bf::categoryFor(bf::AuthErrorKind::None) == bf::FailureCategory::Generic ? 1 : 0, 1);
    ck("c732 map cancel generic cat", bf::categoryFor(bf::AuthErrorKind::UserCancelled) == bf::FailureCategory::Generic ? 1 : 0, 1);
    cks("c732 key lockout", bf::categoryKey(bf::FailureCategory::Lockout), bf::kLockoutKey);
    cks("c732 key timeout", bf::categoryKey(bf::FailureCategory::Timeout), bf::kTimeoutKey);
    cks("c732 key hardware", bf::categoryKey(bf::FailureCategory::HardwareUnavailable), bf::kHardwareKey);
    cks("c732 key generic", bf::categoryKey(bf::FailureCategory::Generic), bf::kGenericKey);
    ck("c732 cancel user", bf::isCancellation(bf::AuthErrorKind::UserCancelled) ? 1 : 0, 1);
    ck("c732 cancel system", bf::isCancellation(bf::AuthErrorKind::SystemCancelled) ? 1 : 0, 1);
    ck("c732 cancel lockout no", bf::isCancellation(bf::AuthErrorKind::Lockout) ? 1 : 0, 0);
    /* token classification */
    ck("c732 tok empty", bf::classifyToken("") == bf::AuthErrorKind::Unknown ? 1 : 0, 1);
    ck("c732 tok cancel", bf::classifyToken("user-cancelled") == bf::AuthErrorKind::UserCancelled ? 1 : 0, 1);
    ck("c732 tok dismiss", bf::classifyToken("DISMISSED") == bf::AuthErrorKind::UserCancelled ? 1 : 0, 1);
    ck("c732 tok cancel beats timeout", bf::classifyToken("cancelled after timeout") == bf::AuthErrorKind::UserCancelled ? 1 : 0, 1);
    ck("c732 tok lockout", bf::classifyToken("ERROR_LOCKOUT") == bf::AuthErrorKind::Lockout ? 1 : 0, 1);
    ck("c732 tok lockout perm", bf::classifyToken("lockout-permanent") == bf::AuthErrorKind::LockoutPermanent ? 1 : 0, 1);
    ck("c732 tok too many", bf::classifyToken("too many attempts") == bf::AuthErrorKind::Lockout ? 1 : 0, 1);
    ck("c732 tok timeout", bf::classifyToken("verify-timeout") == bf::AuthErrorKind::Timeout ? 1 : 0, 1);
    ck("c732 tok timed out", bf::classifyToken("Timed Out") == bf::AuthErrorKind::Timeout ? 1 : 0, 1);
    ck("c732 tok security update", bf::classifyToken("security_update_required") == bf::AuthErrorKind::SecurityUpdateRequired ? 1 : 0, 1);
    ck("c732 tok not enrolled", bf::classifyToken("not-enrolled") == bf::AuthErrorKind::NoBiometrics ? 1 : 0, 1);
    ck("c732 tok no fingerprints", bf::classifyToken("no fingerprints enrolled") == bf::AuthErrorKind::NoBiometrics ? 1 : 0, 1);
    ck("c732 tok no credential", bf::classifyToken("no_device_credential") == bf::AuthErrorKind::NoDeviceCredential ? 1 : 0, 1);
    ck("c732 tok not present", bf::classifyToken("device-not-present") == bf::AuthErrorKind::HardwareNotPresent ? 1 : 0, 1);
    ck("c732 tok no device", bf::classifyToken("no device found") == bf::AuthErrorKind::HardwareNotPresent ? 1 : 0, 1);
    ck("c732 tok unavailable", bf::classifyToken("hardware-unavailable") == bf::AuthErrorKind::HardwareUnavailable ? 1 : 0, 1);
    ck("c732 tok fprintd", bf::classifyToken("fprintd-error") == bf::AuthErrorKind::HardwareUnavailable ? 1 : 0, 1);
    ck("c732 tok unknown", bf::classifyToken("mystery") == bf::AuthErrorKind::Unknown ? 1 : 0, 1);
    /* D-C732-2 diagnostics sanitize */
    ck("c732 diag empty", bf::sanitizeDiagnostics("").has_value() ? 1 : 0, 0);
    ck("c732 diag blank", bf::sanitizeDiagnostics("   ").has_value() ? 1 : 0, 0);
    ck("c732 diag trim", bf::sanitizeDiagnostics("  vendor text  ") == std::optional<std::string>("vendor text") ? 1 : 0, 1);
    ck("c732 diag control stripped", bf::sanitizeDiagnostics(std::string("a\x01\x1f" "b\nc")) == std::optional<std::string>("abc") ? 1 : 0, 1);
    ck("c732 diag cap", (long long)bf::sanitizeDiagnostics(std::string(400, 'x'))->size(), 240);
    /* D-C732-4 plan */
    ck("c732 plan lockout no retry", bf::planFor(bf::FailureCategory::Lockout).retryEnabled ? 1 : 0, 0);
    ck("c732 plan hardware no retry", bf::planFor(bf::FailureCategory::HardwareUnavailable).retryEnabled ? 1 : 0, 0);
    ck("c732 plan timeout retry", bf::planFor(bf::FailureCategory::Timeout).retryEnabled ? 1 : 0, 1);
    ck("c732 plan generic retry", bf::planFor(bf::FailureCategory::Generic).retryEnabled ? 1 : 0, 1);
    ck("c732 plan manual always", bf::planFor(bf::FailureCategory::Lockout).manualEntryEnabled ? 1 : 0, 1);
    ck("c732 plan polite", bf::planFor(bf::FailureCategory::Generic).politeAnnounce ? 1 : 0, 1);
    ck("c732 plan not assertive", bf::planFor(bf::FailureCategory::Generic).assertive ? 1 : 0, 0);
    ck("c732 plan no focus steal", bf::planFor(bf::FailureCategory::Generic).focusSteal ? 1 : 0, 0);
    cks("c732 plan object", bf::planFor(bf::FailureCategory::Generic).objectName, "biometric_failure_status");
    /* consumer flow */
    bf::Consumer cons732;
    auto b732 = cons732.presentFailure(bf::AuthErrorKind::Lockout, "vendor raw lockout text", 7);
    ck("c732 banner shown", b732.showBanner ? 1 : 0, 1);
    ck("c732 banner announce", b732.announce ? 1 : 0, 1);
    cks("c732 banner key not vendor", b732.key, bf::kLockoutKey);
    ck("c732 banner diag kept", b732.diagnostics == std::optional<std::string>("vendor raw lockout text") ? 1 : 0, 1);
    ck("c732 token 1", (long long)b732.token, 1);
    ck("c732 consume once", cons732.consumeAnnounce(b732.token) ? 1 : 0, 1);
    ck("c732 rerender silent", cons732.consumeAnnounce(b732.token) ? 1 : 0, 0);
    ck("c732 wrong token silent", cons732.consumeAnnounce(99) ? 1 : 0, 0);
    auto b732b = cons732.presentFailure(bf::AuthErrorKind::Lockout, "again", 7);
    ck("c732 identical token advances", (long long)b732b.token, 2);
    ck("c732 identical reannounces", b732b.announce && cons732.consumeAnnounce(b732b.token) ? 1 : 0, 1);
    ck("c732 identical counted", (long long)cons732.identicalRepeats(), 1);
    auto b732c = cons732.presentFailure(bf::AuthErrorKind::UserCancelled, "user bailed", 7);
    ck("c732 cancel no banner", b732c.showBanner ? 1 : 0, 0);
    ck("c732 cancel no announce", b732c.announce ? 1 : 0, 0);
    ck("c732 cancel suppressed counted", (long long)cons732.suppressedCancels(), 1);
    ck("c732 cancel keeps prior banner", cons732.state().active && cons732.state().category == bf::FailureCategory::Lockout ? 1 : 0, 1);
    auto b732d = cons732.presentFailure(bf::AuthErrorKind::Timeout, "", 7);
    cks("c732 timeout banner key", b732d.key, bf::kTimeoutKey);
    ck("c732 timeout diag none", b732d.diagnostics.has_value() ? 1 : 0, 0);
    ck("c732 failures counted", (long long)cons732.failures(), 3);
    ck("c732 lockouts counted", (long long)cons732.lockouts(), 2);
    ck("c732 timeouts counted", (long long)cons732.timeouts(), 1);
    ck("c732 announcements counted", (long long)cons732.announcements(), 2);
    /* restored silent */
    bf::Consumer cons732r;
    auto rb732 = cons732r.restoreBanner(bf::FailureCategory::HardwareUnavailable, 5, 7);
    ck("c732 restored shown", rb732.showBanner ? 1 : 0, 1);
    ck("c732 restored silent", rb732.announce ? 1 : 0, 0);
    ck("c732 restored token kept", (long long)rb732.token, 5);
    ck("c732 restored consume silent", cons732r.consumeAnnounce(5) ? 1 : 0, 0);
    auto rb732b = cons732r.presentFailure(bf::AuthErrorKind::HardwareUnavailable, "still gone", 7);
    ck("c732 post-restore token advances", (long long)rb732b.token, 6);
    ck("c732 post-restore announces", rb732b.announce && cons732r.consumeAnnounce(6) ? 1 : 0, 1);
    ck("c732 restored counted", (long long)cons732r.restoredSilent(), 1);
    /* dismiss + account switch */
    cons732r.dismiss();
    ck("c732 dismiss clears", cons732r.state().active ? 1 : 0, 0);
    ck("c732 dismiss counted", (long long)cons732r.dismissals(), 1);
    cons732r.presentFailure(bf::AuthErrorKind::Unknown, "?", 7);
    cons732r.accountSwitch(8);
    ck("c732 account switch clears", cons732r.state().active ? 1 : 0, 0);
    ck("c732 account switch counted", (long long)cons732r.accountSwitchClears(), 1);
    cons732r.accountSwitch(8);
    ck("c732 account switch idle no count", (long long)cons732r.accountSwitchClears(), 1);
    /* saturating token */
    bf::Consumer cons732s;
    cons732s.restoreBanner(bf::FailureCategory::Generic, INT64_MAX, 7);
    auto sb732 = cons732s.presentFailure(bf::AuthErrorKind::Unknown, "x", 7);
    ck("c732 token saturates", sb732.token == INT64_MAX ? 1 : 0, 1);
    ck("c732 saturated still announces", sb732.announce && cons732s.consumeAnnounce(INT64_MAX) ? 1 : 0, 1);
    ck("c732 status shape", cons732.status().rfind("shell.biometric.failure_status:", 0) == 0 ? 1 : 0, 1);
    ck("c732 plan via consumer", cons732.plan().retryEnabled ? 1 : 0, 1);
    /* ABI */
    int64_t v732 = 0;
    ck("c732 abi const rc", lp_c732_biofail_constant(0, &v732), LP_OK);
    ck("c732 abi const link", (long long)v732, 1);
    ck("c732 abi cycle rc", lp_c732_biofail_constant(1, &v732), LP_OK);
    ck("c732 abi cycle", (long long)v732, 732);
    ck("c732 abi decisions rc", lp_c732_biofail_constant(2, &v732), LP_OK);
    ck("c732 abi decisions", (long long)v732, 4);
    ck("c732 abi categories rc", lp_c732_biofail_constant(3, &v732), LP_OK);
    ck("c732 abi categories", (long long)v732, 4);
    ck("c732 abi bad", lp_c732_biofail_constant(99, &v732), LP_INVALID_ARGUMENT);
    ck("c732 abi null", lp_c732_biofail_constant(0, nullptr), LP_INVALID_ARGUMENT);
    const char* str732 = nullptr;
    ck("c732 abi string rc", lp_c732_biofail_string(2, &str732), LP_OK);
    cks("c732 abi string val", str732, "biometric_failure_status");
    ck("c732 abi string bad", lp_c732_biofail_string(9, &str732), LP_INVALID_ARGUMENT);
    int32_t dd732 = 0;
    for (int k = 0; k < 4; k++) {
      ck("c732 abi decision rc", lp_c732_biofail_decision(k, &dd732), LP_OK);
      ck("c732 abi decision", dd732, 1); }
    ck("c732 abi decision bad", lp_c732_biofail_decision(9, &dd732), LP_INVALID_ARGUMENT);
    ck("c732 abi plan all", lp_c732_biofail_plan(1,1,1,1,1,1,1,1,1,1,&dd732), LP_OK);
    ck("c732 abi plan all val", dd732, 1);
    ck("c732 abi plan missing", lp_c732_biofail_plan(1,1,1,1,1,1,1,1,1,0,&dd732), LP_OK);
    ck("c732 abi plan missing val", dd732, 0);
    cons732.teardown();
    ck("c732 teardown counters", (long long)(cons732.failures() + cons732.announcements() + cons732.lockouts()), 0);
    ck("c732 torn down", cons732.tornDown() ? 1 : 0, 1);
    ck("c732 status torn", cons732.status() == "torn_down" ? 1 : 0, 1);
    ck("c732 state cleared teardown", cons732.state().active ? 1 : 0, 0);
  }

  { namespace rt = linkpoint::rlvatelemetry;
    ck("c733 ok733", rt::rlvaTelemetryOk733() ? 1 : 0, 1);
    ck("c733 cycle", rt::kCycle, 733);
    ck("c733 decisions", rt::kDecisions, 4);
    ck("c733 gated surfaces", rt::kGatedSurfaces, 7);
    ck("c733 exempt surfaces", rt::kExemptSurfaces, 3);
    ck("c733 region cap", (long long)rt::kRegionCap, 128);
    cks("c733 status obj", rt::kStatusObjectName, "rlva_telemetry_region_status");
    cks("c733 status key", rt::kStatusKey, "shell.rlva.telemetry_region_status");
    cks("c733 hidden key", rt::kHiddenKey, "shell.rlva.showloc.telemetry_hidden");
    cks("c733 not connected key", rt::kNotConnectedKey, "shell.help.not_connected");
    cks("c733 region label key", rt::kRegionLabelKey, "shell.diagnostics.region");
    /* D-C733-1 Apple vectors exact */
    ck("c733 apple shown trimmed", rt::telemetryRegion("  Beta  ", false).display == std::optional<std::string>("Beta") ? 1 : 0, 1);
    ck("c733 apple shown kind", rt::telemetryRegion("  Beta  ", false).kind == rt::RegionKind::Shown ? 1 : 0, 1);
    ck("c733 apple hidden kind", rt::telemetryRegion("Beta", true).kind == rt::RegionKind::Hidden ? 1 : 0, 1);
    ck("c733 apple hidden no display", rt::telemetryRegion("Beta", true).display.has_value() ? 1 : 0, 0);
    cks("c733 apple hidden key", rt::telemetryRegion("Beta", true).key, rt::kHiddenKey);
    ck("c733 apple blank locked", rt::telemetryRegion("   ", true).kind == rt::RegionKind::Blank ? 1 : 0, 1);
    ck("c733 apple blank unlocked", rt::telemetryRegion("", false).kind == rt::RegionKind::Blank ? 1 : 0, 1);
    cks("c733 blank key not hidden", rt::telemetryRegion("", true).key, rt::kNotConnectedKey);
    ck("c733 hidden not blank", rt::telemetryRegion("Beta", true).kind != rt::telemetryRegion("", true).kind ? 1 : 0, 1);
    ck("c733 sanitize control", rt::sanitizeRegionName(std::string("Be\x01ta\n")) == "Beta" ? 1 : 0, 1);
    ck("c733 sanitize tabs", rt::sanitizeRegionName("\t Beta \t") == "Beta" ? 1 : 0, 1);
    ck("c733 sanitize cap", (long long)rt::sanitizeRegionName(std::string(300, 'x')).size(), 128);
    ck("c733 sanitize inner space", rt::sanitizeRegionName("  Beta Prime  ") == "Beta Prime" ? 1 : 0, 1);
    /* D-C733-2 snapshot */
    ck("c733 gate locked", rt::effectiveGate({7, true, true}, 7).hideLocation ? 1 : 0, 1);
    ck("c733 gate locked not stale", rt::effectiveGate({7, true, true}, 7).stale ? 1 : 0, 0);
    ck("c733 gate unlocked", rt::effectiveGate({7, true, false}, 7).hideLocation ? 1 : 0, 0);
    ck("c733 gate disabled shows", rt::effectiveGate({7, false, true}, 7).hideLocation ? 1 : 0, 0);
    ck("c733 gate stale closed", rt::effectiveGate({7, true, false}, 8).hideLocation ? 1 : 0, 1);
    ck("c733 gate stale flagged", rt::effectiveGate({7, true, false}, 8).stale ? 1 : 0, 1);
    ck("c733 gate stale disabled closed", rt::effectiveGate({7, false, false}, 8).hideLocation ? 1 : 0, 1);
    /* D-C733-3 surface audit */
    ck("c733 surf diag gated", rt::isGatedSurface(rt::Surface::DiagnosticsSummary) ? 1 : 0, 1);
    ck("c733 surf snapshot gated", rt::isGatedSurface(rt::Surface::TelemetrySnapshot) ? 1 : 0, 1);
    ck("c733 surf help row gated", rt::isGatedSurface(rt::Surface::HelpRegionRow) ? 1 : 0, 1);
    ck("c733 surf sysinfo gated", rt::isGatedSurface(rt::Surface::HelpSystemInfo) ? 1 : 0, 1);
    ck("c733 surf copy summary gated", rt::isGatedSurface(rt::Surface::CopySummary) ? 1 : 0, 1);
    ck("c733 surf copy telemetry gated", rt::isGatedSurface(rt::Surface::CopyTelemetry) ? 1 : 0, 1);
    ck("c733 surf share gated", rt::isGatedSurface(rt::Surface::ShareExport) ? 1 : 0, 1);
    ck("c733 surf bug exempt", rt::isGatedSurface(rt::Surface::BugReportContext) ? 1 : 0, 0);
    ck("c733 surf abuse exempt", rt::isGatedSurface(rt::Surface::AbuseReportPrefill) ? 1 : 0, 0);
    ck("c733 surf session exempt", rt::isGatedSurface(rt::Surface::SessionState) ? 1 : 0, 0);
    ck("c733 export copy summary", rt::isExportSurface(rt::Surface::CopySummary) ? 1 : 0, 1);
    ck("c733 export copy telemetry", rt::isExportSurface(rt::Surface::CopyTelemetry) ? 1 : 0, 1);
    ck("c733 export share", rt::isExportSurface(rt::Surface::ShareExport) ? 1 : 0, 1);
    ck("c733 export sysinfo", rt::isExportSurface(rt::Surface::HelpSystemInfo) ? 1 : 0, 1);
    ck("c733 export diag no", rt::isExportSurface(rt::Surface::DiagnosticsSummary) ? 1 : 0, 0);
    ck("c733 plan gated uses value", rt::planFor(rt::Surface::ShareExport).usesGatedValue ? 1 : 0, 1);
    ck("c733 plan exempt no value", rt::planFor(rt::Surface::BugReportContext).usesGatedValue ? 1 : 0, 0);
    ck("c733 plan session untouched", rt::planFor(rt::Surface::DiagnosticsSummary).touchesSessionState ? 1 : 0, 0);
    cks("c733 plan object", rt::planFor(rt::Surface::HelpRegionRow).objectName, "rlva_telemetry_region_status");
    /* consumer flow: locked */
    rt::Consumer cons733;
    cons733.adoptSnapshot({7, true, true}, 7);
    ck("c733 cons gate hidden", cons733.gate().hideLocation ? 1 : 0, 1);
    ck("c733 cons diag hidden", cons733.regionFor(rt::Surface::DiagnosticsSummary, "Beta").kind == rt::RegionKind::Hidden ? 1 : 0, 1);
    ck("c733 cons snapshot hidden", cons733.regionFor(rt::Surface::TelemetrySnapshot, "Beta").kind == rt::RegionKind::Hidden ? 1 : 0, 1);
    ck("c733 cons help hidden", cons733.regionFor(rt::Surface::HelpRegionRow, "Beta").kind == rt::RegionKind::Hidden ? 1 : 0, 1);
    ck("c733 cons sysinfo hidden", cons733.regionFor(rt::Surface::HelpSystemInfo, "Beta").kind == rt::RegionKind::Hidden ? 1 : 0, 1);
    ck("c733 cons copy hidden", cons733.regionFor(rt::Surface::CopySummary, "Beta").kind == rt::RegionKind::Hidden ? 1 : 0, 1);
    ck("c733 cons copy tel hidden", cons733.regionFor(rt::Surface::CopyTelemetry, "Beta").kind == rt::RegionKind::Hidden ? 1 : 0, 1);
    ck("c733 cons share hidden", cons733.regionFor(rt::Surface::ShareExport, "Beta").kind == rt::RegionKind::Hidden ? 1 : 0, 1);
    ck("c733 cons hidden counted", (long long)cons733.hidden(), 7);
    ck("c733 cons exports gated", (long long)cons733.exportsGated(), 4);
    ck("c733 cons blank locked", cons733.regionFor(rt::Surface::DiagnosticsSummary, "  ").kind == rt::RegionKind::Blank ? 1 : 0, 1);
    ck("c733 cons blank counted", (long long)cons733.blank(), 1);
    ck("c733 cons bug exempt shown", cons733.regionFor(rt::Surface::BugReportContext, "Beta").display == std::optional<std::string>("Beta") ? 1 : 0, 1);
    ck("c733 cons abuse exempt shown", cons733.regionFor(rt::Surface::AbuseReportPrefill, "Beta").kind == rt::RegionKind::Shown ? 1 : 0, 1);
    ck("c733 cons exempt counted", (long long)cons733.exempt(), 2);
    ck("c733 cons status shape", cons733.status().rfind("shell.rlva.telemetry_region_status:hidden:", 0) == 0 ? 1 : 0, 1);
    /* consumer flow: unlocked + stale + switch */
    rt::Consumer cons733u;
    cons733u.adoptSnapshot({7, true, false}, 7);
    ck("c733 cons shown", cons733u.regionFor(rt::Surface::DiagnosticsSummary, " Beta ").display == std::optional<std::string>("Beta") ? 1 : 0, 1);
    ck("c733 cons shown counted", (long long)cons733u.shown(), 1);
    ck("c733 cons status shown", cons733u.status().rfind("shell.rlva.telemetry_region_status:shown:", 0) == 0 ? 1 : 0, 1);
    rt::Consumer cons733s;
    cons733s.adoptSnapshot({7, true, false}, 8);
    ck("c733 cons stale hidden", cons733s.regionFor(rt::Surface::HelpRegionRow, "Beta").kind == rt::RegionKind::Hidden ? 1 : 0, 1);
    cons733u.accountSwitch(8);
    ck("c733 switch counted", (long long)cons733u.accountSwitchClears(), 1);
    ck("c733 switch gate shows blank acct", cons733u.gate().hideLocation ? 1 : 0, 0);
    cons733u.accountSwitch(8);
    ck("c733 switch idle no count", (long long)cons733u.accountSwitchClears(), 1);
    /* ABI */
    int64_t v733 = 0;
    ck("c733 abi const rc", lp_c733_rlvatelemetry_constant(0, &v733), LP_OK);
    ck("c733 abi const link", (long long)v733, 1);
    ck("c733 abi cycle rc", lp_c733_rlvatelemetry_constant(1, &v733), LP_OK);
    ck("c733 abi cycle", (long long)v733, 733);
    ck("c733 abi decisions rc", lp_c733_rlvatelemetry_constant(2, &v733), LP_OK);
    ck("c733 abi decisions", (long long)v733, 4);
    ck("c733 abi surfaces rc", lp_c733_rlvatelemetry_constant(3, &v733), LP_OK);
    ck("c733 abi surfaces", (long long)v733, 7);
    ck("c733 abi bad", lp_c733_rlvatelemetry_constant(99, &v733), LP_INVALID_ARGUMENT);
    ck("c733 abi null", lp_c733_rlvatelemetry_constant(0, nullptr), LP_INVALID_ARGUMENT);
    const char* str733 = nullptr;
    ck("c733 abi string rc", lp_c733_rlvatelemetry_string(2, &str733), LP_OK);
    cks("c733 abi string val", str733, "rlva_telemetry_region_status");
    ck("c733 abi string bad", lp_c733_rlvatelemetry_string(9, &str733), LP_INVALID_ARGUMENT);
    int32_t dd733 = 0;
    for (int k = 0; k < 4; k++) {
      ck("c733 abi decision rc", lp_c733_rlvatelemetry_decision(k, &dd733), LP_OK);
      ck("c733 abi decision", dd733, 1); }
    ck("c733 abi decision bad", lp_c733_rlvatelemetry_decision(9, &dd733), LP_INVALID_ARGUMENT);
    ck("c733 abi plan all", lp_c733_rlvatelemetry_plan(1,1,1,1,1,1,1,1,1,1,&dd733), LP_OK);
    ck("c733 abi plan all val", dd733, 1);
    ck("c733 abi plan missing", lp_c733_rlvatelemetry_plan(1,1,1,1,1,1,1,1,1,0,&dd733), LP_OK);
    ck("c733 abi plan missing val", dd733, 0);
    cons733.teardown();
    ck("c733 teardown counters", (long long)(cons733.hidden() + cons733.shown() + cons733.exportsGated()), 0);
    ck("c733 torn down", cons733.tornDown() ? 1 : 0, 1);
    ck("c733 status torn", cons733.status() == "torn_down" ? 1 : 0, 1);
    ck("c733 gate fail-closed teardown", cons733.gate().hideLocation ? 1 : 0, 1);
    ck("c733 region hidden teardown", cons733.regionFor(rt::Surface::ShareExport, "Beta").kind == rt::RegionKind::Hidden ? 1 : 0, 1);
  }

  { namespace ll = linkpoint::loclint;
    ck("c734 ok734", ll::localizationLintOk734() ? 1 : 0, 1);
    ck("c734 cycle", ll::kCycle, 734);
    ck("c734 decisions", ll::kDecisions, 4);
    ck("c734 locales", ll::kLocaleCount, 11);
    ck("c734 origin unused", ll::kOriginUnusedKeys, 33);
    ck("c734 origin ellipsis", ll::kOriginEllipsis, 33);
    ck("c734 origin plurals", ll::kOriginPluralsConverted, 20);
    cks("c734 status obj", ll::kStatusObjectName, "localization_lint_status");
    cks("c734 status key", ll::kStatusKey, "shell.localization.lint_status");
    cks("c734 summary key", ll::kSummaryKey, "shell.localization.lint_summary");
    /* D-C734-1 prune */
    ll::CatalogEntry dead; dead.key = "dead_key"; dead.inAllowlist = true;
    ck("c734 prune verdict", ll::prunePlan(dead).verdict == ll::PruneVerdict::PruneAtomic ? 1 : 0, 1);
    ck("c734 prune locales", ll::prunePlan(dead).localesToRemove, 11);
    ck("c734 prune atomic", ll::prunePlan(dead).atomic ? 1 : 0, 1);
    ck("c734 prune allowlist co", ll::prunePlan(dead).allowlistCoPrune ? 1 : 0, 1);
    ll::CatalogEntry deadNoAllow; deadNoAllow.key = "dead2";
    ck("c734 prune no allowlist", ll::prunePlan(deadNoAllow).allowlistCoPrune ? 1 : 0, 0);
    ll::CatalogEntry ref = dead; ref.referencedDirect = true;
    ck("c734 keep referenced", ll::prunePlan(ref).verdict == ll::PruneVerdict::KeepReferenced ? 1 : 0, 1);
    ck("c734 keep ref no remove", ll::prunePlan(ref).localesToRemove, 0);
    ll::CatalogEntry dyn = dead; dyn.referencedDynamic = true;
    ck("c734 keep dynamic", ll::prunePlan(dyn).verdict == ll::PruneVerdict::KeepDynamic ? 1 : 0, 1);
    ck("c734 keep dyn no remove", ll::prunePlan(dyn).localesToRemove, 0);
    ll::CatalogEntry partial = dead; partial.localesPresent = 10;
    ck("c734 partial blocked", ll::prunePlan(partial).verdict == ll::PruneVerdict::BlockedParity ? 1 : 0, 1);
    ck("c734 partial no remove", ll::prunePlan(partial).localesToRemove, 0);
    ll::CatalogEntry over = dead; over.localesPresent = 12;
    ck("c734 over blocked", ll::prunePlan(over).verdict == ll::PruneVerdict::BlockedParity ? 1 : 0, 1);
    ll::CatalogEntry refPartial = partial; refPartial.referencedDirect = true;
    ck("c734 ref partial kept", ll::prunePlan(refPartial).verdict == ll::PruneVerdict::KeepReferenced ? 1 : 0, 1);
    /* D-C734-2 plurals */
    ck("c734 q ar", (long long)ll::quantitiesFor("ar").size(), 6);
    ck("c734 q ru", (long long)ll::quantitiesFor("ru").size(), 4);
    ck("c734 q es many", (long long)ll::quantitiesFor("es").size(), 3);
    ck("c734 q fr", (long long)ll::quantitiesFor("fr").size(), 3);
    ck("c734 q it", (long long)ll::quantitiesFor("it").size(), 3);
    ck("c734 q pt-BR", (long long)ll::quantitiesFor("pt-BR").size(), 3);
    ck("c734 q ja", (long long)ll::quantitiesFor("ja").size(), 1);
    ck("c734 q ko", (long long)ll::quantitiesFor("ko").size(), 1);
    ck("c734 q zh-CN", (long long)ll::quantitiesFor("zh-CN").size(), 1);
    ck("c734 q en", (long long)ll::quantitiesFor("en").size(), 2);
    ck("c734 q de", (long long)ll::quantitiesFor("de").size(), 2);
    ck("c734 q unknown", (long long)ll::quantitiesFor("xx").size(), 0);
    cks("c734 q es many name", ll::quantitiesFor("es")[1].c_str(), "many");
    cks("c734 q ar first", ll::quantitiesFor("ar")[0].c_str(), "zero");
    ll::PluralSignals conv; conv.hasCountPlaceholder = true;
    conv.nounGovernedByCount = true; conv.governingCount = 0;
    ck("c734 convert", ll::pluralPlan(conv).verdict == ll::PluralVerdict::ConvertToNumerus ? 1 : 0, 1);
    ck("c734 convert cldr", ll::pluralPlan(conv).emitFullCldrSet ? 1 : 0, 1);
    ck("c734 convert callsite", ll::pluralPlan(conv).callSiteMovesToNumerus ? 1 : 0, 1);
    ck("c734 convert preserve", ll::pluralPlan(conv).preservePlaceholders ? 1 : 0, 1);
    ll::PluralSignals already = conv; already.alreadyNumerus = true;
    ck("c734 already numerus", ll::pluralPlan(already).verdict == ll::PluralVerdict::AlreadyNumerus ? 1 : 0, 1);
    ll::PluralSignals fixed; fixed.hasCountPlaceholder = true;
    ck("c734 fixed label exempt", ll::pluralPlan(fixed).verdict == ll::PluralVerdict::ExemptFixedLabel ? 1 : 0, 1);
    ll::PluralSignals noCount; noCount.nounGovernedByCount = true;
    ck("c734 no count exempt", ll::pluralPlan(noCount).verdict == ll::PluralVerdict::ExemptFixedLabel ? 1 : 0, 1);
    ll::PluralSignals multi = conv; multi.independentCounts = 3; multi.governingCount = -1;
    ck("c734 multi review", ll::pluralPlan(multi).verdict == ll::PluralVerdict::NeedsReview ? 1 : 0, 1);
    ll::PluralSignals multiGov = multi; multiGov.governingCount = 0;
    ck("c734 multi governed converts", ll::pluralPlan(multiGov).verdict == ll::PluralVerdict::ConvertToNumerus ? 1 : 0, 1);
    ck("c734 placeholders count", (long long)ll::placeholdersOf("%1 links in %2").size(), 2);
    cks("c734 placeholder first", ll::placeholdersOf("%1 links")[0].c_str(), "%1");
    ck("c734 placeholders percent literal", (long long)ll::placeholdersOf("100%% done").size(), 0);
    cks("c734 placeholder numerus", ll::placeholdersOf("%n links")[0].c_str(), "%n");
    ck("c734 placeholders none", (long long)ll::placeholdersOf("plain").size(), 0);
    /* D-C734-3 ellipsis */
    ck("c734 ellipsis basic", ll::normalizeEllipsis("Loading...").replacements, 1);
    ck("c734 ellipsis char", ll::normalizeEllipsis("Loading...").text == "Loading\xe2\x80\xa6" ? 1 : 0, 1);
    ck("c734 ellipsis four dots", ll::normalizeEllipsis("Wait....").text == "Wait\xe2\x80\xa6." ? 1 : 0, 1);
    ck("c734 ellipsis two dots kept", ll::normalizeEllipsis("a..b").replacements, 0);
    ck("c734 ellipsis existing kept", ll::normalizeEllipsis("Wait\xe2\x80\xa6").replacements, 0);
    ck("c734 ellipsis url protected", ll::normalizeEllipsis("see https://x.example/a...b now").replacements, 0);
    ck("c734 ellipsis path protected", ll::normalizeEllipsis("open /tmp/a...b now").replacements, 0);
    ck("c734 ellipsis code protected", ll::normalizeEllipsis("run `cmd...` now").replacements, 0);
    ck("c734 ellipsis mixed", ll::normalizeEllipsis("Loading... https://x.example/a...b").replacements, 1);
    ck("c734 ellipsis two prose", ll::normalizeEllipsis("Wait... go...").replacements, 2);
    ck("c734 ellipsis finding", ll::hasEllipsisFinding("Wait...") ? 1 : 0, 1);
    ck("c734 ellipsis no finding", ll::hasEllipsisFinding("Wait\xe2\x80\xa6") ? 1 : 0, 0);
    ck("c734 protected url", ll::protectedToken("https://x.example") ? 1 : 0, 1);
    ck("c734 protected path", ll::protectedToken("/etc/linkpoint") ? 1 : 0, 1);
    ck("c734 protected prose no", ll::protectedToken("Loading...") ? 1 : 0, 0);
    /* D-C734-4 audit consumer */
    ll::Consumer cons734;
    ll::AuditItem iDead; iDead.entry = dead;
    iDead.plural = conv; iDead.sourceText = "Dead...";
    ll::AuditItem iConv; iConv.entry = ref; iConv.plural = conv;
    iConv.sourceText = "Loading...";
    ll::AuditItem iBlocked; iBlocked.entry = partial;
    ll::AuditItem iReview; iReview.entry = dyn; iReview.plural = multi;
    auto rep734 = cons734.audit({iDead, iConv, iBlocked, iReview});
    ck("c734 audit prune", (long long)rep734.prune, 1);
    ck("c734 audit allowlist co", (long long)rep734.allowlistCoPrune, 1);
    ck("c734 audit blocked", (long long)rep734.blocked, 1);
    ck("c734 audit convert", (long long)rep734.convert, 1);
    ck("c734 audit review", (long long)rep734.review, 1);
    ck("c734 audit ellipsis skips pruned", (long long)rep734.ellipsis, 1);
    ck("c734 audit kept", (long long)rep734.kept, 2);
    ck("c734 audit not clean", rep734.clean() ? 1 : 0, 0);
    ll::AuditItem iClean; iClean.entry = ref; iClean.plural = already;
    iClean.sourceText = "Ready\xe2\x80\xa6";
    auto repClean = cons734.audit({iClean});
    ck("c734 audit clean", repClean.clean() ? 1 : 0, 1);
    ck("c734 audits counted", (long long)cons734.audits(), 2);
    ck("c734 clean audits", (long long)cons734.cleanAudits(), 1);
    ck("c734 consumer prune total", (long long)cons734.prune(), 1);
    ck("c734 consumer convert total", (long long)cons734.convert(), 1);
    ck("c734 status shape", cons734.status().rfind("shell.localization.lint_status:1/1/1", 0) == 0 ? 1 : 0, 1);
    cks("c734 qt object", ll::qtPlan().objectName, "localization_lint_status");
    cks("c734 qt summary key", ll::qtPlan().summaryKey, "shell.localization.lint_summary");
    ck("c734 qt polite", ll::qtPlan().politeAnnounce ? 1 : 0, 1);
    ck("c734 qt no focus steal", ll::qtPlan().focusSteal ? 1 : 0, 0);
    ck("c734 qt numerus linguist", ll::qtPlan().numerusViaLinguist ? 1 : 0, 1);
    /* ABI */
    int64_t v734 = 0;
    ck("c734 abi const rc", lp_c734_loclint_constant(0, &v734), LP_OK);
    ck("c734 abi const link", (long long)v734, 1);
    ck("c734 abi cycle rc", lp_c734_loclint_constant(1, &v734), LP_OK);
    ck("c734 abi cycle", (long long)v734, 734);
    ck("c734 abi decisions rc", lp_c734_loclint_constant(2, &v734), LP_OK);
    ck("c734 abi decisions", (long long)v734, 4);
    ck("c734 abi locales rc", lp_c734_loclint_constant(3, &v734), LP_OK);
    ck("c734 abi locales", (long long)v734, 11);
    ck("c734 abi bad", lp_c734_loclint_constant(99, &v734), LP_INVALID_ARGUMENT);
    ck("c734 abi null", lp_c734_loclint_constant(0, nullptr), LP_INVALID_ARGUMENT);
    const char* str734 = nullptr;
    ck("c734 abi string rc", lp_c734_loclint_string(2, &str734), LP_OK);
    cks("c734 abi string val", str734, "localization_lint_status");
    ck("c734 abi string bad", lp_c734_loclint_string(9, &str734), LP_INVALID_ARGUMENT);
    int32_t dd734 = 0;
    for (int k = 0; k < 4; k++) {
      ck("c734 abi decision rc", lp_c734_loclint_decision(k, &dd734), LP_OK);
      ck("c734 abi decision", dd734, 1); }
    ck("c734 abi decision bad", lp_c734_loclint_decision(9, &dd734), LP_INVALID_ARGUMENT);
    ck("c734 abi plan all", lp_c734_loclint_plan(1,1,1,1,1,1,1,1,1,1,&dd734), LP_OK);
    ck("c734 abi plan all val", dd734, 1);
    ck("c734 abi plan missing", lp_c734_loclint_plan(1,1,1,1,1,1,1,1,1,0,&dd734), LP_OK);
    ck("c734 abi plan missing val", dd734, 0);
    cons734.teardown();
    ck("c734 teardown counters", (long long)(cons734.prune() + cons734.convert() + cons734.ellipsis()), 0);
    ck("c734 torn down", cons734.tornDown() ? 1 : 0, 1);
    cks("c734 status torn", cons734.status().c_str(), "torn_down");
    ck("c734 audit after teardown clean-empty", cons734.audit({iDead}).clean() ? 1 : 0, 1);
  }

  { namespace rh = linkpoint::regionhandoff;
    ck("c735 ok735", rh::regionHandoffOk735() ? 1 : 0, 1);
    ck("c735 cycle", rh::kCycle, 735);
    ck("c735 decisions", rh::kDecisions, 4);
    ck("c735 key fields", rh::kKeyFields, 3);
    cks("c735 status obj", rh::kStatusObjectName, "region_handoff_status");
    cks("c735 status key", rh::kStatusKey, "shell.region.handoff_status");
    cks("c735 summary key", rh::kSummaryKey, "shell.region.handoff_summary");
    rh::Destination a{"10.0.0.1", 9000, "seed-a"};
    rh::Destination b{"10.0.0.2", 9000, "seed-b"};
    rh::Destination c{"10.0.0.3", 9001, "seed-c"};
    ck("c735 valid a", a.valid() ? 1 : 0, 1);
    ck("c735 self equal", a == a ? 1 : 0, 1);
    ck("c735 diff ip", a != b ? 1 : 0, 1);
    rh::Destination aSeed2 = a; aSeed2.seedCapability = "seed-a2";
    ck("c735 diff seed diff dest", a != aSeed2 ? 1 : 0, 1);
    rh::Destination aPort2 = a; aPort2.port = 9001;
    ck("c735 diff port diff dest", a != aPort2 ? 1 : 0, 1);
    ck("c735 empty ip invalid", rh::Destination{"", 9000, "s"}.valid() ? 1 : 0, 0);
    ck("c735 port0 invalid", rh::Destination{"10.0.0.1", 0, "s"}.valid() ? 1 : 0, 0);
    ck("c735 empty seed invalid", rh::Destination{"10.0.0.1", 9000, ""}.valid() ? 1 : 0, 0);
    /* D-C735-2 truth table */
    ck("c735 idle new starts", rh::decide(a, std::nullopt, b).verdict == rh::Verdict::Start ? 1 : 0, 1);
    ck("c735 idle new no prior", rh::decide(a, std::nullopt, b).cancelsPrior() ? 1 : 0, 0);
    ck("c735 idle new consumes seed", rh::decide(a, std::nullopt, b).consumeSeed() ? 1 : 0, 1);
    ck("c735 active idle suppressed", rh::decide(a, std::nullopt, a).verdict == rh::Verdict::SuppressAlreadyActive ? 1 : 0, 1);
    ck("c735 active idle no seed", rh::decide(a, std::nullopt, a).consumeSeed() ? 1 : 0, 0);
    ck("c735 inflight dup suppressed", rh::decide(a, b, b).verdict == rh::Verdict::SuppressInFlight ? 1 : 0, 1);
    ck("c735 inflight dup no seed", rh::decide(a, b, b).consumeSeed() ? 1 : 0, 0);
    ck("c735 inflight dup no cancel", rh::decide(a, b, b).cancelsPrior() ? 1 : 0, 0);
    auto back735 = rh::decide(a, b, a);
    ck("c735 cross-back starts", back735.verdict == rh::Verdict::StartCrossBack ? 1 : 0, 1);
    ck("c735 cross-back started", back735.started() ? 1 : 0, 1);
    ck("c735 cross-back cancels b", back735.cancelledPrior && *back735.cancelledPrior == b ? 1 : 0, 1);
    ck("c735 cross-back consumes seed", back735.consumeSeed() ? 1 : 0, 1);
    auto third735 = rh::decide(a, b, c);
    ck("c735 third starts", third735.verdict == rh::Verdict::Start ? 1 : 0, 1);
    ck("c735 third cancels b", third735.cancelledPrior && *third735.cancelledPrior == b ? 1 : 0, 1);
    ck("c735 no active starts", rh::decide(std::nullopt, std::nullopt, a).verdict == rh::Verdict::Start ? 1 : 0, 1);
    ck("c735 invalid refused", rh::decide(a, std::nullopt, rh::Destination{"", 0, ""}).verdict == rh::Verdict::RefuseInvalid ? 1 : 0, 1);
    ck("c735 invalid no seed", rh::decide(a, b, rh::Destination{"10.0.0.9", 9000, ""}).consumeSeed() ? 1 : 0, 0);
    /* D-C735-3 lifecycle: origin scenario */
    rh::Coordinator coord735;
    coord735.setActive(a);
    ck("c735 coord active a", coord735.active() && *coord735.active() == a ? 1 : 0, 1);
    auto first735 = coord735.submit(b);
    ck("c735 first started", first735.started() ? 1 : 0, 1);
    ck("c735 first gen", (long long)first735.generation, 1);
    ck("c735 inflight b", coord735.inFlight() && *coord735.inFlight() == b ? 1 : 0, 1);
    auto dup735 = coord735.submit(b);
    ck("c735 dup suppressed", dup735.verdict == rh::Verdict::SuppressInFlight ? 1 : 0, 1);
    ck("c735 dup gen zero", (long long)dup735.generation, 0);
    auto cross735 = coord735.submit(a);
    ck("c735 cross verdict", cross735.verdict == rh::Verdict::StartCrossBack ? 1 : 0, 1);
    ck("c735 cross cancelled b", cross735.cancelledPrior && *cross735.cancelledPrior == b ? 1 : 0, 1);
    ck("c735 cross gen", (long long)cross735.generation, 2);
    ck("c735 inflight now a", coord735.inFlight() && *coord735.inFlight() == a ? 1 : 0, 1);
    ck("c735 stale first ignored", coord735.complete(first735.generation, true) ? 1 : 0, 0);
    ck("c735 stale counted", (long long)coord735.stale(), 1);
    ck("c735 inflight survives stale", coord735.inFlight() && *coord735.inFlight() == a ? 1 : 0, 1);
    ck("c735 cross completes", coord735.complete(cross735.generation, true) ? 1 : 0, 1);
    ck("c735 active back to a", coord735.active() && *coord735.active() == a ? 1 : 0, 1);
    ck("c735 inflight cleared", coord735.inFlight() ? 1 : 0, 0);
    auto dupAfter735 = coord735.submit(a);
    ck("c735 dup after complete active", dupAfter735.verdict == rh::Verdict::SuppressAlreadyActive ? 1 : 0, 1);
    ck("c735 started count", (long long)coord735.started(), 2);
    ck("c735 suppressed count", (long long)coord735.suppressed(), 2);
    ck("c735 crossback count", (long long)coord735.crossBack(), 1);
    ck("c735 cancelled count", (long long)coord735.cancelled(), 1);
    ck("c735 completed count", (long long)coord735.completed(), 1);
    /* failure keeps active, retry proceeds */
    auto fail735 = coord735.submit(b);
    ck("c735 retry-to-b starts", fail735.started() ? 1 : 0, 1);
    ck("c735 fail settles", coord735.fail(fail735.generation) ? 1 : 0, 1);
    ck("c735 active kept on fail", coord735.active() && *coord735.active() == a ? 1 : 0, 1);
    ck("c735 failed count", (long long)coord735.failed(), 1);
    auto retry735 = coord735.submit(b);
    ck("c735 retry after fail starts", retry735.started() ? 1 : 0, 1);
    ck("c735 retry completes", coord735.complete(retry735.generation, true) ? 1 : 0, 1);
    ck("c735 active now b", coord735.active() && *coord735.active() == b ? 1 : 0, 1);
    ck("c735 double settle stale", coord735.complete(retry735.generation, true) ? 1 : 0, 0);
    /* saturation + qt plan */
    rh::Coordinator sat735;
    sat735.setActive(a);
    sat735.setNextGenerationForTest(9223372036854775807LL);
    ck("c735 generation saturates", sat735.submit(b).verdict == rh::Verdict::RefuseGenerationSaturated ? 1 : 0, 1);
    ck("c735 saturation no inflight", sat735.inFlight() ? 1 : 0, 0);
    cks("c735 qt object", rh::qtPlan().objectName, "region_handoff_status");
    cks("c735 qt summary key", rh::qtPlan().summaryKey, "shell.region.handoff_summary");
    ck("c735 qt polite", rh::qtPlan().politeAnnounce ? 1 : 0, 1);
    ck("c735 qt no focus steal", rh::qtPlan().focusSteal ? 1 : 0, 0);
    ck("c735 qt single mutex", rh::qtPlan().singleMutexSlots ? 1 : 0, 1);
    ck("c735 status shape", coord735.status().rfind("shell.region.handoff_status:4/2/1", 0) == 0 ? 1 : 0, 1);
    /* ABI */
    int64_t v735 = 0;
    ck("c735 abi const rc", lp_c735_handoff_constant(0, &v735), LP_OK);
    ck("c735 abi const link", (long long)v735, 1);
    ck("c735 abi cycle rc", lp_c735_handoff_constant(1, &v735), LP_OK);
    ck("c735 abi cycle", (long long)v735, 735);
    ck("c735 abi decisions rc", lp_c735_handoff_constant(2, &v735), LP_OK);
    ck("c735 abi decisions", (long long)v735, 4);
    ck("c735 abi keyfields rc", lp_c735_handoff_constant(3, &v735), LP_OK);
    ck("c735 abi keyfields", (long long)v735, 3);
    ck("c735 abi bad", lp_c735_handoff_constant(99, &v735), LP_INVALID_ARGUMENT);
    ck("c735 abi null", lp_c735_handoff_constant(0, nullptr), LP_INVALID_ARGUMENT);
    const char* str735 = nullptr;
    ck("c735 abi string rc", lp_c735_handoff_string(2, &str735), LP_OK);
    cks("c735 abi string val", str735, "region_handoff_status");
    ck("c735 abi string bad", lp_c735_handoff_string(9, &str735), LP_INVALID_ARGUMENT);
    int32_t dd735 = 0;
    for (int k = 0; k < 4; k++) {
      ck("c735 abi decision rc", lp_c735_handoff_decision(k, &dd735), LP_OK);
      ck("c735 abi decision", dd735, 1); }
    ck("c735 abi decision bad", lp_c735_handoff_decision(9, &dd735), LP_INVALID_ARGUMENT);
    ck("c735 abi plan all", lp_c735_handoff_plan(1,1,1,1,1,1,1,1,1,1,&dd735), LP_OK);
    ck("c735 abi plan all val", dd735, 1);
    ck("c735 abi plan missing", lp_c735_handoff_plan(1,1,1,1,1,1,1,1,1,0,&dd735), LP_OK);
    ck("c735 abi plan missing val", dd735, 0);
    coord735.teardown();
    ck("c735 teardown counters", (long long)(coord735.started() + coord735.suppressed() + coord735.crossBack()), 0);
    ck("c735 torn down", coord735.tornDown() ? 1 : 0, 1);
    cks("c735 status torn", coord735.status().c_str(), "torn_down");
    ck("c735 submit after teardown refused", coord735.submit(b).verdict == rh::Verdict::RefuseTornDown ? 1 : 0, 1);
    ck("c735 slots cleared teardown", !coord735.active() && !coord735.inFlight() ? 1 : 0, 1);
  }

  { namespace uc = linkpoint::uisoundcache;
    ck("c739 ok739", uc::uiSoundCacheOk739() ? 1 : 0, 1);
    ck("c739 cycle", uc::kCycle, 739);
    ck("c739 decisions", uc::kDecisions, 4);
    ck("c739 max key", uc::kMaxKeyChars, 64);
    cks("c739 status obj", uc::kStatusObjectName, "ui_sound_cache_status");
    cks("c739 status key", uc::kStatusKey, "shell.audio.ui_sound_cache_status");
    cks("c739 summary key", uc::kSummaryKey, "shell.audio.ui_sound_cache_summary");
    /* D-C739-2 key sanitisation */
    ck("c739 key click", uc::effectKeyValid("click") ? 1 : 0, 1);
    ck("c739 key dash underscore digits", uc::effectKeyValid("ui_click-2") ? 1 : 0, 1);
    ck("c739 key empty invalid", uc::effectKeyValid("") ? 1 : 0, 0);
    ck("c739 key traversal invalid", uc::effectKeyValid("../evil") ? 1 : 0, 0);
    ck("c739 key slash invalid", uc::effectKeyValid("a/b") ? 1 : 0, 0);
    ck("c739 key dot invalid", uc::effectKeyValid("a.wav") ? 1 : 0, 0);
    ck("c739 key space invalid", uc::effectKeyValid("a b") ? 1 : 0, 0);
    ck("c739 key upper invalid", uc::effectKeyValid("Click") ? 1 : 0, 0);
    ck("c739 key 64 ok", uc::effectKeyValid(std::string(64, 'a')) ? 1 : 0, 1);
    ck("c739 key 65 invalid", uc::effectKeyValid(std::string(65, 'a')) ? 1 : 0, 0);
    /* D-C739-1 ordering validator */
    using S = uc::Step;
    ck("c739 steps with prune atomic", uc::stepsHonourAtomicity({S::SynthesizeOutsideLock, S::AcquirePublishLock, S::PruneOnce, S::WriteTemp, S::RenamePublish, S::ReleasePublishLock}) ? 1 : 0, 1);
    ck("c739 steps no prune atomic", uc::stepsHonourAtomicity({S::SynthesizeOutsideLock, S::AcquirePublishLock, S::WriteTemp, S::RenamePublish, S::ReleasePublishLock}) ? 1 : 0, 1);
    ck("c739 synth inside lock rejected", uc::stepsHonourAtomicity({S::AcquirePublishLock, S::SynthesizeOutsideLock, S::WriteTemp, S::RenamePublish, S::ReleasePublishLock}) ? 1 : 0, 0);
    ck("c739 prune before lock rejected", uc::stepsHonourAtomicity({S::SynthesizeOutsideLock, S::PruneOnce, S::AcquirePublishLock, S::WriteTemp, S::RenamePublish, S::ReleasePublishLock}) ? 1 : 0, 0);
    ck("c739 prune after write rejected", uc::stepsHonourAtomicity({S::SynthesizeOutsideLock, S::AcquirePublishLock, S::WriteTemp, S::PruneOnce, S::RenamePublish, S::ReleasePublishLock}) ? 1 : 0, 0);
    ck("c739 rename before write rejected", uc::stepsHonourAtomicity({S::SynthesizeOutsideLock, S::AcquirePublishLock, S::RenamePublish, S::WriteTemp, S::ReleasePublishLock}) ? 1 : 0, 0);
    ck("c739 rename after release rejected", uc::stepsHonourAtomicity({S::SynthesizeOutsideLock, S::AcquirePublishLock, S::WriteTemp, S::ReleasePublishLock, S::RenamePublish}) ? 1 : 0, 0);
    ck("c739 missing write rejected", uc::stepsHonourAtomicity({S::SynthesizeOutsideLock, S::AcquirePublishLock, S::RenamePublish, S::ReleasePublishLock}) ? 1 : 0, 0);
    ck("c739 double prune rejected", uc::stepsHonourAtomicity({S::SynthesizeOutsideLock, S::AcquirePublishLock, S::PruneOnce, S::PruneOnce, S::WriteTemp, S::RenamePublish, S::ReleasePublishLock}) ? 1 : 0, 0);
    ck("c739 double rename rejected", uc::stepsHonourAtomicity({S::SynthesizeOutsideLock, S::AcquirePublishLock, S::WriteTemp, S::RenamePublish, S::RenamePublish, S::ReleasePublishLock}) ? 1 : 0, 0);
    ck("c739 empty steps rejected", uc::stepsHonourAtomicity({}) ? 1 : 0, 0);
    /* D-C739-2 planning lifecycle */
    uc::Policy pol739;
    auto cancel739 = pol739.planPublish("click", true);
    ck("c739 cancel abandons", cancel739.verdict == uc::Verdict::AbandonedCancelledBeforeLock ? 1 : 0, 1);
    ck("c739 cancel no steps", (long long)cancel739.steps.size(), 0);
    ck("c739 cancel gen zero", (long long)cancel739.generation, 0);
    ck("c739 cancel keeps prune", pol739.prunePlanned() ? 1 : 0, 0);
    ck("c739 abandoned counted", (long long)pol739.abandoned(), 1);
    auto first739 = pol739.planPublish("click", false);
    ck("c739 first publishes", first739.publishes() ? 1 : 0, 1);
    ck("c739 first prunes", first739.prunes() ? 1 : 0, 1);
    ck("c739 first gen one", (long long)first739.generation, 1);
    cks("c739 first temp derived", first739.tempName.c_str(), "click.tmp-1");
    cks("c739 first dest", first739.destinationName.c_str(), "click.wav");
    ck("c739 first steps atomic", uc::stepsHonourAtomicity(first739.steps) ? 1 : 0, 1);
    ck("c739 first step synth", first739.steps.front() == S::SynthesizeOutsideLock ? 1 : 0, 1);
    ck("c739 last step release", first739.steps.back() == S::ReleasePublishLock ? 1 : 0, 1);
    auto second739 = pol739.planPublish("click", false);
    ck("c739 second no prune", second739.prunes() ? 1 : 0, 0);
    ck("c739 second gen two", (long long)second739.generation, 2);
    ck("c739 temp unique per attempt", first739.tempName != second739.tempName ? 1 : 0, 1);
    ck("c739 same dest last wins", first739.destinationName == second739.destinationName ? 1 : 0, 1);
    ck("c739 planned counted", (long long)pol739.planned(), 2);
    ck("c739 pruned once counted", (long long)pol739.pruned(), 1);
    auto bad739 = pol739.planPublish("../evil", false);
    ck("c739 bad key refused", bad739.verdict == uc::Verdict::RefuseInvalidKey ? 1 : 0, 1);
    ck("c739 bad key no gen", (long long)bad739.generation, 0);
    ck("c739 refused counted", (long long)pol739.refused(), 1);
    /* settle exactly once, any order */
    ck("c739 settle second first", pol739.settle(second739.generation, true) ? 1 : 0, 1);
    ck("c739 settle first after", pol739.settle(first739.generation, true) ? 1 : 0, 1);
    ck("c739 published two", (long long)pol739.published(), 2);
    ck("c739 double settle stale", pol739.settle(first739.generation, true) ? 1 : 0, 0);
    ck("c739 double settle other stale", pol739.settle(second739.generation, false) ? 1 : 0, 0);
    ck("c739 unknown settle stale", pol739.settle(99, true) ? 1 : 0, 0);
    ck("c739 zero settle stale", pol739.settle(0, true) ? 1 : 0, 0);
    ck("c739 stale counted", (long long)pol739.stale(), 4);
    ck("c739 failed still zero", (long long)pol739.failed(), 0);
    auto third739 = pol739.planPublish("ding", false);
    ck("c739 third gen three", (long long)third739.generation, 3);
    ck("c739 settle failure", pol739.settle(third739.generation, false) ? 1 : 0, 1);
    ck("c739 failed counted", (long long)pol739.failed(), 1);
    auto fourth739 = pol739.planPublish("ding", false);
    ck("c739 failure consumed prune no re-prune", fourth739.prunes() ? 1 : 0, 0);
    /* D-C739-3 duplicate pool identity */
    int poolA739 = 0, poolB739 = 0;
    ck("c739 chosen never released", uc::shouldReleaseDuplicate(&poolA739, &poolA739) ? 1 : 0, 0);
    ck("c739 distinct duplicate released", uc::shouldReleaseDuplicate(&poolA739, &poolB739) ? 1 : 0, 1);
    ck("c739 absent duplicate not released", uc::shouldReleaseDuplicate(&poolA739, nullptr) ? 1 : 0, 0);
    ck("c739 no chosen duplicate released", uc::shouldReleaseDuplicate(nullptr, &poolB739) ? 1 : 0, 1);
    ck("c739 both absent not released", uc::shouldReleaseDuplicate(nullptr, nullptr) ? 1 : 0, 0);
    ck("c739 policy keeps chosen", pol739.releaseDuplicate(&poolA739, &poolA739) ? 1 : 0, 0);
    ck("c739 policy releases distinct", pol739.releaseDuplicate(&poolA739, &poolB739) ? 1 : 0, 1);
    ck("c739 policy absent no-op", pol739.releaseDuplicate(&poolA739, nullptr) ? 1 : 0, 0);
    ck("c739 duplicate released counted", (long long)pol739.duplicateReleased(), 1);
    ck("c739 duplicate kept counted", (long long)pol739.duplicateKept(), 1);
    /* saturation + qt plan */
    uc::Policy sat739;
    sat739.setNextGenerationForTest(9223372036854775807LL);
    ck("c739 generation saturates", sat739.planPublish("click", false).verdict == uc::Verdict::RefuseGenerationSaturated ? 1 : 0, 1);
    ck("c739 saturation keeps prune", sat739.prunePlanned() ? 1 : 0, 0);
    cks("c739 qt object", uc::qtPlan().objectName, "ui_sound_cache_status");
    cks("c739 qt summary key", uc::qtPlan().summaryKey, "shell.audio.ui_sound_cache_summary");
    ck("c739 qt polite", uc::qtPlan().politeAnnounce ? 1 : 0, 1);
    ck("c739 qt no focus steal", uc::qtPlan().focusSteal ? 1 : 0, 0);
    ck("c739 qt single mutex", uc::qtPlan().singlePublishMutex ? 1 : 0, 1);
    ck("c739 qt same-dir rename", uc::qtPlan().sameDirectoryRename ? 1 : 0, 1);
    ck("c739 qt xdg cache", uc::qtPlan().xdgCacheDir ? 1 : 0, 1);
    ck("c739 status shape", pol739.status().rfind("shell.audio.ui_sound_cache_status:2/1/1", 0) == 0 ? 1 : 0, 1);
    /* ABI */
    int64_t v739 = 0;
    ck("c739 abi const rc", lp_c739_uisound_constant(0, &v739), LP_OK);
    ck("c739 abi const link", (long long)v739, 1);
    ck("c739 abi cycle rc", lp_c739_uisound_constant(1, &v739), LP_OK);
    ck("c739 abi cycle", (long long)v739, 739);
    ck("c739 abi decisions rc", lp_c739_uisound_constant(2, &v739), LP_OK);
    ck("c739 abi decisions", (long long)v739, 4);
    ck("c739 abi maxkey rc", lp_c739_uisound_constant(3, &v739), LP_OK);
    ck("c739 abi maxkey", (long long)v739, 64);
    ck("c739 abi bad", lp_c739_uisound_constant(99, &v739), LP_INVALID_ARGUMENT);
    ck("c739 abi null", lp_c739_uisound_constant(0, nullptr), LP_INVALID_ARGUMENT);
    const char* str739 = nullptr;
    ck("c739 abi string rc", lp_c739_uisound_string(2, &str739), LP_OK);
    cks("c739 abi string val", str739, "ui_sound_cache_status");
    ck("c739 abi string bad", lp_c739_uisound_string(9, &str739), LP_INVALID_ARGUMENT);
    int32_t dd739 = 0;
    for (int k = 0; k < 4; k++) {
      ck("c739 abi decision rc", lp_c739_uisound_decision(k, &dd739), LP_OK);
      ck("c739 abi decision", dd739, 1); }
    ck("c739 abi decision bad", lp_c739_uisound_decision(9, &dd739), LP_INVALID_ARGUMENT);
    ck("c739 abi plan all", lp_c739_uisound_plan(1,1,1,1,1,1,1,1,1,1,&dd739), LP_OK);
    ck("c739 abi plan all val", dd739, 1);
    ck("c739 abi plan missing", lp_c739_uisound_plan(1,1,1,1,1,1,1,1,1,0,&dd739), LP_OK);
    ck("c739 abi plan missing val", dd739, 0);
    pol739.teardown();
    ck("c739 teardown counters", (long long)(pol739.published() + pol739.abandoned() + pol739.pruned()), 0);
    ck("c739 torn down", pol739.tornDown() ? 1 : 0, 1);
    cks("c739 status torn", pol739.status().c_str(), "torn_down");
    ck("c739 plan after teardown refused", pol739.planPublish("click", false).verdict == uc::Verdict::RefuseTornDown ? 1 : 0, 1);
    ck("c739 settle after teardown refused", pol739.settle(1, true) ? 1 : 0, 0);
  }

  std::printf("build_manifest_harness: %d checks, %d failures\n",
    checks, failures);
  return failures ? 1 : 0;
}
