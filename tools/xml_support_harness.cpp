/* xml_support_harness — mirror cycle 453.
 * Android PR #90 XmlSupport XXE consolidation
 * (merge f089254e, commit 90d3ee76) mirrored to Linux:
 *  - exact PR #90 XmlSupportTest vectors: five XXE
 *    payloads (LLSD, XML-RPC response/call, grid-info,
 *    Collada) + simple DOCTYPE + HTML DOCTYPE, all
 *    rejected by the shell guard;
 *  - escapeXml default/quote modes exact;
 *  - direct-children traversal exact;
 *  - Linux audit pinned against real files: no XML
 *    parser in src/include/CMake, QSettings not XML,
 *    i18n .ts DOCTYPE is build-time exception.
 * Tests the real XmlGuard.h + C453 contract (stub).
 * No Qt build claimed; no socket/session verb. */
#include <cstdio>
#include <cstring>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include "linkpoint_base.h"
#include "linkpoint_linux/XmlGuard.h"
using linkpoint::xml::Verdict;
static int failures = 0, checks = 0;
static void ck(const char* n, long long got, long long want) {
  checks++; int ok = got == want;
  std::printf("  [%s] %s\n", ok ? "ok" : "FAIL", n);
  if (!ok) { std::printf("      got %lld want %lld\n", got, want);
    failures++; } }
static void cks(const char* n, const std::string& got,
                const char* want) {
  checks++; int ok = got == want;
  std::printf("  [%s] %s\n", ok ? "ok" : "FAIL", n);
  if (!ok) { std::printf("      got [%s] want [%s]\n",
    got.c_str(), want); failures++; } }
static std::string slurp(const std::string& path) {
  std::ifstream in(path); std::stringstream ss;
  ss << in.rdbuf(); return ss.str(); }
static int has(const std::string& hay, const char* needle) {
  return hay.find(needle) != std::string::npos ? 1 : 0; }
static long long verdict(const char* xml) {
  int32_t v = -1;
  if (lp_c453_xml_guard(xml, &v) != LP_OK) return -99;
  return v; }
int main() {
  /* C453 contract constants/strings */
  { const int64_t want[] = {7,341,172,221,5,3,0,0,0,4,5};
    for (int i = 0; i < 11; i++) { int64_t v = -1;
      ck("const rc", lp_c453_xml_constant(i, &v), LP_OK);
      ck("const val", v, want[i]); }
    int64_t v; ck("const bad", lp_c453_xml_constant(11, &v),
      LP_INVALID_ARGUMENT);
    ck("const null", lp_c453_xml_constant(0, nullptr),
      LP_INVALID_ARGUMENT);
    const char* s = nullptr;
    for (int i = 0; i < 17; i++) {
      ck("str rc", lp_c453_xml_string(i, &s), LP_OK);
      ck("str nonempty", s && s[0] ? 1 : 0, 1); }
    ck("str bad", lp_c453_xml_string(17, &s),
      LP_INVALID_ARGUMENT);
    lp_c453_xml_string(0, &s);
    cks("doctype feature", s,
      "http://apache.org/xml/features/disallow-doctype-decl");
    lp_c453_xml_string(9, &s);
    cks("xmlrpc wrap", s,
      "The server's response was not valid XML");
    lp_c453_xml_string(10, &s);
    cks("collada wrap", s, "Invalid Collada (.dae) XML: "); }
  /* PR #90 XmlSupportTest XXE payloads, exact shapes */
  ck("xxe llsd", verdict(
    "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
    "<!DOCTYPE llsd [\n"
    "  <!ENTITY xxe SYSTEM \"file:///etc/passwd\">\n]>\n"
    "<llsd><string>&xxe;</string></llsd>"),
    (long long)Verdict::Doctype);
  ck("xxe xmlrpc response", verdict(
    "<?xml version=\"1.0\"?>\n"
    "<!DOCTYPE methodResponse [\n"
    "  <!ENTITY xxe SYSTEM \"file:///etc/passwd\">\n]>\n"
    "<methodResponse><params><param><value><string>"
    "&xxe;</string></value></param></params>"
    "</methodResponse>"), (long long)Verdict::Doctype);
  ck("xxe xmlrpc call", verdict(
    "<?xml version=\"1.0\"?>\n"
    "<!DOCTYPE methodCall [\n"
    "  <!ENTITY xxe SYSTEM \"file:///etc/passwd\">\n]>\n"
    "<methodCall><methodName>login_to_simulator"
    "</methodName><params><param><value><string>&xxe;"
    "</string></value></param></params></methodCall>"),
    (long long)Verdict::Doctype);
  ck("xxe gridinfo", verdict(
    "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
    "<!DOCTYPE gridinfo [\n"
    "  <!ENTITY xxe SYSTEM \"file:///etc/passwd\">\n]>\n"
    "<gridinfo><gridnick>&xxe;</gridnick>"
    "<login>https://grid.example.com/</login></gridinfo>"),
    (long long)Verdict::Doctype);
  ck("xxe collada", verdict(
    "<?xml version=\"1.0\" encoding=\"utf-8\"?>\n"
    "<!DOCTYPE COLLADA [\n"
    "  <!ENTITY xxe SYSTEM \"file:///etc/passwd\">\n]>\n"
    "<COLLADA version=\"1.4.1\"><asset><contributor>"
    "<authoring_tool>&xxe;</authoring_tool></contributor>"
    "</asset></COLLADA>"), (long long)Verdict::Doctype);
  ck("simple doctype", verdict("<!DOCTYPE root><root/>"),
    (long long)Verdict::Doctype);
  ck("html doctype (gridinfo fallback)",
    verdict("<!DOCTYPE html>\n<html><body><form "
      "action=\"/mfa\"></form></body></html>"),
    (long long)Verdict::Doctype);
  /* Billion-laughs needs DOCTYPE: covered by the ban;
   * a bare internal-entity reference is undefined. */
  ck("undefined entity", verdict("<r>&lol9;</r>"),
    (long long)Verdict::UndefinedEntity);
  ck("undefined in attribute",
    verdict("<r a=\"&xxe;\"/>"),
    (long long)Verdict::UndefinedEntity);
  ck("bare ampersand", verdict("<r>a & b</r>"),
    (long long)Verdict::MalformedEntity);
  ck("unterminated entity", verdict("<r>&amp</r>"),
    (long long)Verdict::MalformedEntity);
  ck("bad char ref", verdict("<r>&#xZZ;</r>"),
    (long long)Verdict::MalformedEntity);
  ck("empty char ref", verdict("<r>&#;</r>"),
    (long long)Verdict::MalformedEntity);
  /* Legitimate documents pass */
  ck("plain llsd", verdict(
    "<?xml version=\"1.0\" encoding=\"UTF-8\"?>"
    "<llsd><map><key>k</key><string>v</string></map></llsd>"),
    (long long)Verdict::Ok);
  ck("predefined entities", verdict(
    "<r>&amp;&lt;&gt;&quot;&apos;</r>"),
    (long long)Verdict::Ok);
  ck("char refs", verdict("<r>&#65;&#x42;&#X43;</r>"),
    (long long)Verdict::Ok);
  ck("doctype in comment", verdict(
    "<r><!-- <!DOCTYPE x> &xxe; --></r>"),
    (long long)Verdict::Ok);
  ck("doctype in cdata", verdict(
    "<r><![CDATA[<!DOCTYPE x> &xxe;]]></r>"),
    (long long)Verdict::Ok);
  ck("doctype in pi", verdict(
    "<?pi <!DOCTYPE x>?><r/>"), (long long)Verdict::Ok);
  ck("minimal collada", verdict(
    "<?xml version=\"1.0\" encoding=\"utf-8\"?>"
    "<COLLADA xmlns=\"http://www.collada.org/2005/11/"
    "COLLADASchema\" version=\"1.4.1\"><asset>"
    "<up_axis>Y_UP</up_axis></asset></COLLADA>"),
    (long long)Verdict::Ok);
  ck("valid gridinfo", verdict(
    "<gridinfo><gridnick>osgrid</gridnick>"
    "<login>https://login.osgrid.org/</login></gridinfo>"),
    (long long)Verdict::Ok);
  ck("empty doc", verdict(""), (long long)Verdict::Ok);
  { int32_t v;
    ck("guard null xml", lp_c453_xml_guard(nullptr, &v),
      LP_INVALID_ARGUMENT);
    ck("guard null out", lp_c453_xml_guard("<r/>", nullptr),
      LP_INVALID_ARGUMENT); }
  /* escapeXml exact (PR #90 test vectors) */
  cks("escape empty", linkpoint::xml::escapeXml(""), "");
  cks("escape plain",
    linkpoint::xml::escapeXml("plain text 123"),
    "plain text 123");
  cks("escape default quotes literal",
    linkpoint::xml::escapeXml("a & b <tag> \"quoted\" 'single'"),
    "a &amp; b &lt;tag&gt; \"quoted\" 'single'");
  cks("escape quote mode",
    linkpoint::xml::escapeXml(
      "a & b <tag> \"quoted\" 'single'", true),
    "a &amp; b &lt;tag&gt; &quot;quoted&quot; "
    "&apos;single&apos;");
  cks("escape double-escapes",
    linkpoint::xml::escapeXml("&amp;"), "&amp;amp;");
  cks("escape llsd key",
    linkpoint::xml::escapeXml("key<&>"), "key&lt;&amp;&gt;");
  { char buf[128]; int32_t len = -1;
    ck("abi escape rc", lp_c453_xml_escape(
      "a & b <tag> \"q\"", 0, buf, sizeof buf, &len), LP_OK);
    cks("abi escape val", buf,
      "a &amp; b &lt;tag&gt; \"q\"");
    ck("abi escape len", len, (long long)std::strlen(buf));
    ck("abi escape small cap", lp_c453_xml_escape(
      "a & b", 0, buf, 4, &len), LP_INVALID_ARGUMENT);
    ck("abi escape needed len", len, 9);
    ck("abi escape null text", lp_c453_xml_escape(
      nullptr, 0, buf, sizeof buf, &len),
      LP_INVALID_ARGUMENT);
    ck("abi escape null len", lp_c453_xml_escape(
      "x", 0, buf, sizeof buf, nullptr),
      LP_INVALID_ARGUMENT); }
  /* Direct-children traversal (PR #90 test shape:
   * comment/text ignored, nested item not a child) */
  { std::vector<linkpoint::xml::Node> nodes = {
      {"item", 1}, {"item", 2}, {"other", 1}, {"item", 1}};
    auto all = linkpoint::xml::childElements(&nodes);
    ck("children count", (long long)all.size(), 3);
    cks("child 0", all[0], "item");
    cks("child 1", all[1], "other");
    cks("child 2", all[2], "item");
    const std::string* first =
      linkpoint::xml::firstChildByTag(&nodes, "item");
    ck("first item present", first ? 1 : 0, 1);
    ck("first missing null",
      linkpoint::xml::firstChildByTag(&nodes, "missing")
        ? 1 : 0, 0);
    ck("first case-sensitive",
      linkpoint::xml::firstChildByTag(&nodes, "Item")
        ? 1 : 0, 0);
    auto items =
      linkpoint::xml::childElementsByTag(&nodes, "item");
    ck("items direct only", (long long)items.size(), 2);
    ck("null children empty",
      (long long)linkpoint::xml::childElements(nullptr)
        .size(), 0);
    ck("null first null",
      linkpoint::xml::firstChildByTag(nullptr, "item")
        ? 1 : 0, 0);
    ck("null bytag empty",
      (long long)linkpoint::xml::childElementsByTag(
        nullptr, "item").size(), 0); }
  /* Site plan */
  { int32_t ok = -1;
    ck("plan rc", lp_c453_xml_plan(5,5,0,0,1,1,&ok), LP_OK);
    ck("plan ok", ok, 1);
    lp_c453_xml_plan(4,5,0,0,1,1,&ok);
    ck("plan unguarded site", ok, 0);
    lp_c453_xml_plan(5,5,1,0,1,1,&ok);
    ck("plan resolver not ok", ok, 0);
    lp_c453_xml_plan(5,5,0,1,1,1,&ok);
    ck("plan external not ok", ok, 0);
    lp_c453_xml_plan(5,5,0,0,0,1,&ok);
    ck("plan unshared escape not ok", ok, 0);
    lp_c453_xml_plan(0,0,0,0,1,1,&ok);
    ck("plan zero sites not ok", ok, 0);
    ck("plan null", lp_c453_xml_plan(5,5,0,0,1,1,nullptr),
      LP_INVALID_ARGUMENT); }
  /* Real-file audit, from the repo root */
  std::string cm = slurp("CMakeLists.txt");
  std::string main_cpp = slurp("src/main.cpp");
  std::string session_cpp = slurp("src/SessionController.cpp");
  std::string login_cpp = slurp("src/LoginDialog.cpp");
  std::string guard_h =
    slurp("include/linkpoint_linux/XmlGuard.h");
  const char* parsers[] = {"QXmlStreamReader",
    "QDomDocument", "tinyxml", "pugixml", "libxml",
    "expat", "QXmlStreamEntityResolver"};
  for (const char* p : parsers) {
    /* XmlGuard.h names them in its rule comment only;
     * shell sources + CMake must not use them. */
    ck("no parser in main", has(main_cpp, p), 0);
    ck("no parser in session", has(session_cpp, p), 0);
    ck("no parser in login", has(login_cpp, p), 0);
    ck("no parser in cmake", has(cm, p), 0); }
  ck("guard header exists", guard_h.empty() ? 0 : 1, 1);
  ck("guard bans doctype", has(guard_h, "Verdict::Doctype"), 1);
  ck("guard in app sources",
    has(cm, "include/linkpoint_linux/XmlGuard.h"), 1);
  ck("harness target in cmake",
    has(cm, "xml_support_harness"), 1);
  ck("qsettings session (not xml)",
    has(session_cpp, "QSettings"), 1);
  ck("qsettings login (not xml)",
    has(login_cpp, "QSettings"), 1);
  ck("qtranslator qm load", has(main_cpp, "QTranslator"), 1);
  /* Build-time exception pinned, not hidden: .ts
   * sources DO carry a DOCTYPE and must stay exempt. */
  ck("ts doctype exception",
    has(slurp("i18n/linkpoint_en.ts"), "<!DOCTYPE TS>"), 1);
  std::printf("xml_support_harness: %d checks, %d failures\n",
    checks, failures);
  return failures ? 1 : 0;
}
