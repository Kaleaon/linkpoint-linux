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
#include <cstring>
#include <filesystem>
#include <fstream>
#include <map>
#include <set>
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
    ck("plan rc", lp_c451_manifest_plan(179,179,179,1,178,0,0,
      &refs, &ok), LP_OK);
    ck("plan refs 359", refs, 359); ck("plan ok", ok, 1);
    lp_c451_manifest_plan(178,178,178,1,177,0,0, &refs, &ok);
    ck("plan c450 refs 357", refs, 357);
    ck("plan c450 ok", ok, 1);
    lp_c451_manifest_plan(179,178,179,1,178,0,1, &refs, &ok);
    ck("plan dup not ok", ok, 0);
    lp_c451_manifest_plan(179,179,179,1,178,1,0, &refs, &ok);
    ck("plan missing not ok", ok, 0);
    lp_c451_manifest_plan(179,179,178,1,178,0,0, &refs, &ok);
    ck("plan include-gap not ok", ok, 0);
    ck("plan null", lp_c451_manifest_plan(179,179,179,1,178,0,0,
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
  for (auto& kv : add_count) if (kv.second > 1) duplicates++;
  ck("targets 195", (long long)adds.size(), 195);
  ck("unique targets 195", (long long)add_count.size(), 195);
  ck("duplicate targets 0", duplicates, 0);
  ck("include refs 195", (long long)incs.size(), 195);
  ck("link refs 1", (long long)links.size(), 1);
  ck("harness targets 194", harness_targets, 194);
  ck("app target present", add_count.count("linkpoint"), 1);
  ck("this harness target present",
    add_count.count("build_manifest_harness"), 1);
  { int32_t refs = -1, ok = -1;
    lp_c451_manifest_plan((int32_t)adds.size(),
      (int32_t)add_count.size(), (int32_t)incs.size(),
      (int32_t)links.size(), harness_targets, 0, duplicates,
      &refs, &ok);
    ck("manifest refs 391", refs, 391);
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
      ck("harness links labelled stub",
        toks.count("tools/linkpoint_base_stub.cpp"), 1);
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
    ck("harness files 194", files, 194); }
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
  std::printf("build_manifest_harness: %d checks, %d failures\n",
    checks, failures);
  return failures ? 1 : 0;
}
