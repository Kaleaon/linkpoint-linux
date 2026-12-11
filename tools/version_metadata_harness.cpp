/* version_metadata_harness — mirror cycle 452.
 * Version / release-metadata integrity audit of the
 * Linux shell, pinned as checks against the real files
 * (run from the repo root, like the other file-reading
 * harnesses):
 *  - canonical shell version = CMake project VERSION,
 *    stamped as LINKPOINT_VERSION, read via
 *    include/linkpoint_linux/Version.h;
 *  - no hardcoded copy of the canonical literal in
 *    shell sources (main.cpp carried one; removed);
 *  - login sends viewer_version (was NULL, silently
 *    using the base 2.0.0 fallback; now stamped);
 *  - .desktop Version=1.0 is the Desktop Entry spec
 *    version, NOT the app version (pinned, not bumped);
 *  - README release claim honest (none published);
 *  - install() rules exist for binary + desktop entry;
 *  - no AppStream metainfo / CHANGELOG invented.
 * Pure file/contract check; no Qt build is claimed
 * (Qt 6 is absent on this VM), no socket/session verb. */
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include "linkpoint_base.h"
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
static int count_of(const std::string& hay, const std::string& needle) {
  int n = 0; size_t pos = 0;
  while ((pos = hay.find(needle, pos)) != std::string::npos) {
    n++; pos += needle.size(); }
  return n; }
static int has(const std::string& hay, const char* needle) {
  return hay.find(needle) != std::string::npos ? 1 : 0; }
int main() {
  /* C452 contract (stub, for real) */
  { const int64_t want[] = {0,1,0,0,1,0,2,1,0,0,0,2};
    for (int i = 0; i < 12; i++) { int64_t v = -1;
      ck("const rc", lp_c452_version_constant(i, &v), LP_OK);
      ck("const val", v, want[i]); }
    int64_t v; ck("const bad", lp_c452_version_constant(12, &v),
      LP_INVALID_ARGUMENT);
    ck("const null", lp_c452_version_constant(0, nullptr),
      LP_INVALID_ARGUMENT);
    const char* s = nullptr;
    for (int i = 0; i < 11; i++) {
      ck("str rc", lp_c452_version_string(i, &s), LP_OK);
      ck("str nonempty", s && s[0] ? 1 : 0, 1); }
    ck("str bad", lp_c452_version_string(11, &s),
      LP_INVALID_ARGUMENT);
    lp_c452_version_string(0, &s);
    cks("canonical version", s, "0.1.0");
    int32_t ok = -1;
    ck("plan rc", lp_c452_version_plan(1,1,1,1,1,0,&ok), LP_OK);
    ck("plan ok", ok, 1);
    lp_c452_version_plan(1,1,0,1,1,0,&ok);
    ck("plan login-gap not ok", ok, 0);
    lp_c452_version_plan(1,1,1,1,1,1,&ok);
    ck("plan hardcoded copy not ok", ok, 0);
    lp_c452_version_plan(0,1,1,1,1,0,&ok);
    ck("plan noncanonical not ok", ok, 0);
    ck("plan null", lp_c452_version_plan(1,1,1,1,1,0,nullptr),
      LP_INVALID_ARGUMENT);
    ck("plan negative copies",
      lp_c452_version_plan(1,1,1,1,1,-1,&ok),
      LP_INVALID_ARGUMENT);
    struct { const char* a; const char* b; int want; } cmp[] = {
      {"0.1.0","0.1.0",0},{"0.1.0","0.2.0",-1},
      {"1.0.0","0.9.9",1},{"2.0.0","0.1.0",1},
      {"1.0","1.0.0",0},{"0.1","0.1.1",-1},
      {"10.0.0","9.9.9",1},{"0.0.0","0.0.0",0}};
    for (auto& c : cmp) { int32_t r = 99;
      ck("cmp rc", lp_c452_version_compare(c.a, c.b, &r), LP_OK);
      ck("cmp val", r, c.want); }
    int32_t r;
    ck("cmp null", lp_c452_version_compare(nullptr,"1.0",&r),
      LP_INVALID_ARGUMENT);
    ck("cmp empty", lp_c452_version_compare("","1.0",&r),
      LP_INVALID_ARGUMENT);
    ck("cmp junk", lp_c452_version_compare("1.x","1.0",&r),
      LP_INVALID_ARGUMENT);
    ck("cmp negative", lp_c452_version_compare("-1.0","1.0",&r),
      LP_INVALID_ARGUMENT);
    ck("cmp trailing dot", lp_c452_version_compare("1.0.","1.0",&r),
      LP_INVALID_ARGUMENT);
    ck("cmp four parts", lp_c452_version_compare("1.0.0.0","1.0",&r),
      LP_INVALID_ARGUMENT);
    ck("cmp null out", lp_c452_version_compare("1.0","1.0",nullptr),
      LP_INVALID_ARGUMENT); }
  /* Distinct look-alike versions stay distinct owners */
  cks("abi version macro", LINKPOINT_BASE_ABI_VERSION, "0.1.0");
  cks("fallback version macro",
    LP_VIEWER_IDENTITY_FALLBACK_VERSION, "2.0.0");
  { char buf[64];
    ck("effective canonical rc",
      lp_login_effective_version("0.1.0", buf, sizeof buf), 0);
    cks("effective canonical kept", buf, "0.1.0");
    lp_login_effective_version("", buf, sizeof buf);
    cks("effective blank falls back", buf, "2.0.0");
    lp_login_effective_version(nullptr, buf, sizeof buf);
    cks("effective null falls back", buf, "2.0.0"); }
  /* Real files, from the repo root */
  std::string cm = slurp("CMakeLists.txt");
  std::string main_cpp = slurp("src/main.cpp");
  std::string session_cpp = slurp("src/SessionController.cpp");
  std::string version_h = slurp("include/linkpoint_linux/Version.h");
  std::string desktop = slurp("packaging/linkpoint.desktop");
  std::string readme = slurp("README.md");
  ck("manifest readable", cm.empty() ? 0 : 1, 1);
  ck("main readable", main_cpp.empty() ? 0 : 1, 1);
  ck("session readable", session_cpp.empty() ? 0 : 1, 1);
  ck("version header readable", version_h.empty() ? 0 : 1, 1);
  ck("desktop readable", desktop.empty() ? 0 : 1, 1);
  ck("readme readable", readme.empty() ? 0 : 1, 1);
  if (cm.empty() || main_cpp.empty() || desktop.empty()) {
    std::printf("version_metadata_harness: %d checks, %d failures\n",
      checks, failures); return 1; }
  /* Canonical source: exactly one project VERSION, stamped */
  ck("one project declaration",
    count_of(cm, "project(linkpoint-linux VERSION"), 1);
  ck("canonical project version",
    has(cm, "project(linkpoint-linux VERSION 0.1.0 LANGUAGES CXX)"), 1);
  ck("stamped compile definition",
    has(cm, "LINKPOINT_VERSION=\"${PROJECT_VERSION}\""), 1);
  ck("compile definition on app target",
    has(cm, "target_compile_definitions(linkpoint PRIVATE"), 1);
  ck("version header in app sources",
    has(cm, "include/linkpoint_linux/Version.h"), 1);
  ck("install binary rule",
    has(cm, "install(TARGETS linkpoint RUNTIME DESTINATION bin)"), 1);
  ck("install desktop rule",
    has(cm, "install(FILES packaging/linkpoint.desktop"), 1);
  ck("install desktop destination",
    has(cm, "DESTINATION share/applications"), 1);
  /* Consumers read the macro; no literal copies remain */
  ck("main includes Version.h",
    has(main_cpp, "linkpoint_linux/Version.h"), 1);
  ck("main sets app version from macro",
    has(main_cpp, "setApplicationVersion(LINKPOINT_VERSION)"), 1);
  ck("main desktop file name matches entry",
    has(main_cpp, "setDesktopFileName(\"linkpoint\")"), 1);
  ck("session includes Version.h",
    has(session_cpp, "linkpoint_linux/Version.h"), 1);
  ck("login sends viewer_version",
    has(session_cpp, "req.viewer_version = LINKPOINT_VERSION;"), 1);
  ck("tos not hardcoded on",
    has(session_cpp, "req.tos_accepted = 1"), 0);
  ck("critical not hardcoded on",
    has(session_cpp, "req.critical_read = 1"), 0);
  int hardcoded = 0;
  for (const std::string* f :
       {&main_cpp, &session_cpp, &version_h, &desktop})
    hardcoded += count_of(*f, "\"0.1.0\"");
  ck("zero hardcoded canonical copies", hardcoded, 0);
  ck("dev fallback labelled non-release",
    has(version_h, "#define LINKPOINT_VERSION \"0.0.0-dev\""), 1);
  ck("canonical source documented in header",
    has(version_h, "CANONICAL SOURCE"), 1);
  /* Desktop entry: spec version pinned, identity coherent */
  ck("desktop spec version 1.0", has(desktop, "\nVersion=1.0\n"), 1);
  ck("desktop spec version explained",
    has(desktop, "Desktop Entry SPECIFICATION version"), 1);
  ck("desktop name", has(desktop, "Name=Linkpoint Viewer"), 1);
  ck("desktop exec", has(desktop, "Exec=linkpoint %u"), 1);
  ck("desktop icon", has(desktop, "Icon=linkpoint"), 1);
  ck("desktop no app version literal",
    count_of(desktop, "0.1.0"), 0);
  /* README: release claim + canonical source + counts */
  ck("readme no release published",
    has(readme, "Current release:** none published yet"), 1);
  ck("readme canonical version source",
    has(readme, "canonical shell version"), 1);
  ck("readme harness count current",
    has(readme, "186\n"), 1);
  /* Absent metadata stays absent (nothing invented) */
  { int metainfo = 0, changelog = 0;
    std::error_code ec;
    for (auto& e : fs::directory_iterator("packaging", ec)) {
      std::string n = e.path().filename().string();
      if (n.find("metainfo") != std::string::npos ||
          n.find("appdata") != std::string::npos) metainfo++; }
    for (auto& e : fs::directory_iterator(".", ec)) {
      std::string n = e.path().filename().string();
      if (n.rfind("CHANGELOG", 0) == 0) changelog++; }
    ck("no invented AppStream metainfo", metainfo, 0);
    ck("no invented CHANGELOG", changelog, 0); }
  /* Plan over the audited facts */
  { int32_t ok = -1;
    lp_c452_version_plan(
      has(cm, "VERSION 0.1.0"),
      has(main_cpp, "setApplicationVersion(LINKPOINT_VERSION)"),
      has(session_cpp, "req.viewer_version = LINKPOINT_VERSION;"),
      has(desktop, "\nVersion=1.0\n"),
      has(readme, "none published yet"), hardcoded, &ok);
    ck("audited plan ok", ok, 1); }
  std::printf("version_metadata_harness: %d checks, %d failures\n",
    checks, failures);
  return failures ? 1 : 0;
}
