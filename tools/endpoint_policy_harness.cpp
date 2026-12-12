/* Mirror cycle 469: PR #296 transport SSRF / login
 * redirect / HTTPS hardening. No socket is opened;
 * DNS is an injected fake resolver. */
#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include "linkpoint_base.h"
#include "linkpoint_linux/EndpointPolicy.h"
using namespace linkpoint::endpoint;
static int ok = 0, fail = 0;
static void ck(const std::string& n, bool c) {
  if (c) { ++ok; printf("[ok] %s\n", n.c_str()); }
  else { ++fail; printf("[FAIL] %s\n", n.c_str()); }
}
static std::string readf(const std::string& p) {
  std::ifstream f(p, std::ios::binary);
  std::stringstream s; s << f.rdbuf(); return s.str();
}
static bool has(const std::string& s, const std::string& n) {
  return s.find(n) != std::string::npos;
}
static IpAddr ip(const char* s) {
  return *parseIpLiteral(s);
}
/* Fake DNS: public.example -> public, rebinding.example
 * -> one public + one private, unknown -> empty. */
static Resolver fakeDns = [](const std::string& h) {
  if (h == "public.example" || h == "login.example.com" ||
      h == "auth.example.com" ||
      h == "login.example.co.uk" ||
      h == "auth.example.co.uk")
    return std::vector<IpAddr>{ip("93.184.216.34")};
  if (h == "rebinding.example")
    return std::vector<IpAddr>{ip("93.184.216.34"),
                               ip("192.168.1.1")};
  if (h == "v6.example")
    return std::vector<IpAddr>{
        ip("2606:2800:220:1:248:1893:25c8:1946")};
  return std::vector<IpAddr>{};
};

int main() {
  ck("files 71", kFiles == 71);
  ck("additions 1665", kAdditions == 1665);
  ck("deletions 371", kDeletions == 371);
  ck("merge sha", std::string(kMergeSha) ==
     "1cf86c091fa79ee770cbce799b2a791463962d47");
  ck("head sha", std::string(kHeadSha) ==
     "f6462b525372f51b88f9f5df0b00e3f950d13224");
  ck("max redirects 5", kMaxRedirects == 5);
  ck("login hops 4", kLoginRedirectHops == 4);
  ck("cleartext off", !kCleartextPermitted);
  ck("mixed never", kMixedContentNeverAllow);
  ck("debug cleartext 3", kDebugCleartextDomains.size() == 3 &&
     std::string(kDebugCleartextDomains[2]) == "10.0.2.2");
  ck("osgrid https", std::string(kOsgridLoginUrl) ==
     "https://login.osgrid.org/");
  ck("kitely https", std::string(kKitelyLoginUrl) ==
     "https://login.kitely.com/");
  ck("local loopback http kept",
     std::string(kLocalLoginUrl) == "http://127.0.0.1:9000/");

  /* loopback literals exact, spoofs rejected */
  for (const char* h : {"localhost", "LOCALHOST",
                        "127.0.0.1", "::1", "[::1]",
                        "0:0:0:0:0:0:0:1", "10.0.2.2"})
    ck(std::string("loopback ") + h, isLoopbackHost(h));
  for (const char* h : {"127.0.0.1.attacker.example",
                        "localhost.attacker.example",
                        "127.0.0.2", "example.com", ""})
    ck(std::string("not loopback '") + h + "'",
       !isLoopbackHost(h));
  ck("mapped literal", isIpv4MappedIpv6Literal(
     "::ffff:127.0.0.1") &&
     isIpv4MappedIpv6Literal("0:0:0:0:0:ffff:7f00:1") &&
     !isIpv4MappedIpv6Literal("::fffe:127.0.0.1"));
  ck("ip literal forms", isIpLiteral("1.2.3.4") &&
     isIpLiteral("::1") && !isIpLiteral("1.2.3.256") &&
     !isIpLiteral("1.2.3") && !isIpLiteral("a.b.c.d"));

  /* disallowed ranges exact */
  for (const char* a : {"0.0.0.0", "0.1.2.3", "10.0.0.1",
                        "100.64.0.1", "100.127.255.255",
                        "127.0.0.1", "127.5.0.1",
                        "169.254.1.1", "172.16.0.1",
                        "172.31.255.1", "192.168.0.1",
                        "224.0.0.1", "239.1.1.1",
                        "240.0.0.1", "255.255.255.255",
                        "::", "::1", "::ffff:8.8.8.8",
                        "fc00::1", "fd00::1", "fe80::1",
                        "febf::1", "fec0::1", "ff02::1"})
    ck(std::string("disallowed ") + a,
       isDisallowedPublicAddress(ip(a)));
  for (const char* a : {"8.8.8.8", "93.184.216.34",
                        "100.63.0.1", "100.128.0.1",
                        "172.15.0.1", "172.32.0.1",
                        "192.167.0.1", "169.253.0.1",
                        "223.255.255.1",
                        "2606:2800:220:1:248:1893:25c8:1946",
                        "2001:db8::1"})
    ck(std::string("public ") + a,
       !isDisallowedPublicAddress(ip(a)));
  ck("malformed addr disallowed",
     isDisallowedPublicAddress(IpAddr{{1, 2, 3}}));

  /* parseHttpUri strictness */
  ck("parse https", parseHttpUri(
     "https://login.example.com:8443/path?q=1").has_value());
  ck("parse trims + lower scheme", parseHttpUri(
     "  HTTPS://example.com/ ")->scheme == "https");
  ck("parse v6 host", parseHttpUri(
     "http://[::1]:9000/")->host == "::1");
  for (const char* u : {"", "ftp://example.com/",
                        "example.com", "https://",
                        "https://user:pass@example.com/",
                        "https://example.com:0/",
                        "https://example.com:65536/",
                        "https://exa_mple.com/",
                        "https://example.com:abc/"})
    ck(std::string("parse rejects '") + u + "'",
       !parseHttpUri(u).has_value());

  /* requireHttpsOrLoopback */
  ck("https remote ok", requireHttpsOrLoopback(
     "https://login.example.com/").has_value());
  ck("http remote blocked", !requireHttpsOrLoopback(
     "http://login.example.com/").has_value());
  ck("http loopback ok", requireHttpsOrLoopback(
     "http://127.0.0.1:9000/").has_value());
  ck("http localhost ok", requireHttpsOrLoopback(
     "http://localhost:9000/").has_value());
  ck("http private blocked (not loopback)",
     !requireHttpsOrLoopback("http://192.168.1.5:9000/")
          .has_value());
  ck("loopback disallowed when flag off",
     !requireHttpsOrLoopback("http://127.0.0.1/", false)
          .has_value());

  /* explicit local scoping */
  ck("explicit local loopback",
     isExplicitLocalUrl("http://127.0.0.1:9000/"));
  ck("explicit local rfc1918",
     isExplicitLocalUrl("http://192.168.1.5:9000/"));
  ck("explicit local ula",
     isExplicitLocalUrl("http://[fd00::1]:9000/"));
  ck("hostname not explicit local",
     !isExplicitLocalUrl("https://login.example.com/"));
  ck("public ip not explicit local",
     !isExplicitLocalUrl("https://8.8.8.8/"));
  ck("grid local allows", gridAllowsLocal(
     "local", false, kLocalLoginUrl));
  ck("grid custom local allows", gridAllowsLocal(
     "custom:x", true, "http://192.168.1.5:9000/"));
  ck("grid custom public no", !gridAllowsLocal(
     "custom:x", true, "https://login.example.com/"));
  ck("grid builtin public no", !gridAllowsLocal(
     "osgrid", false, kOsgridLoginUrl));
  ck("grid non-custom local-url no", !gridAllowsLocal(
     "osgrid", false, "http://127.0.0.1:9000/"));

  /* policy resolve/validate */
  Policy pub = Policy::publicOnly();
  Policy loc = Policy::allowLocal();
  ck("public only default", !pub.allowsLocal() &&
     loc.allowsLocal());
  bool dynLocal = false;
  Policy dyn = Policy::dynamic([&] {
    return dynLocal ? Policy::allowLocal()
                    : Policy::publicOnly();
  });
  ck("dynamic follows provider", !dyn.allowsLocal());
  dynLocal = true;
  ck("dynamic flips", dyn.allowsLocal());
  dynLocal = false;
  std::vector<IpAddr> out;
  ck("resolve public ok", pub.resolveAndValidate(
     "public.example", fakeDns, &out) == Block::None &&
     out.size() == 1);
  ck("resolve rebinding blocked (any record)",
     pub.resolveAndValidate("rebinding.example", fakeDns) ==
         Block::NonPublicAddress);
  ck("resolve loopback host blocked",
     pub.resolveAndValidate("localhost", fakeDns) ==
         Block::NonPublicHost);
  ck("resolve mapped literal blocked",
     pub.resolveAndValidate("::ffff:127.0.0.1", fakeDns) ==
         Block::NonPublicHost);
  ck("resolve private literal blocked",
     pub.resolveAndValidate("10.0.0.5", fakeDns) ==
         Block::NonPublicAddress);
  ck("resolve empty blocked",
     pub.resolveAndValidate(" ", fakeDns) ==
         Block::EmptyHost);
  ck("resolve unknown", pub.resolveAndValidate(
     "nope.invalid", fakeDns) == Block::UnknownHost);
  ck("allow local resolves private",
     loc.resolveAndValidate("192.168.1.5", fakeDns) ==
         Block::None);
  ck("validateUrl public", pub.validateUrl(
     "https://public.example/cap", fakeDns) == Block::None);
  ck("validateUrl private literal", pub.validateUrl(
     "https://192.168.1.5/cap", fakeDns) ==
         Block::NonPublicAddress);
  ck("validateUrl unresolved deferred", pub.validateUrl(
     "https://nope.invalid/cap", fakeDns, true) ==
         Block::None);
  ck("validateUrl unresolved strict", pub.validateUrl(
     "https://nope.invalid/cap", fakeDns) ==
         Block::UnknownHost);
  ck("isUrlAllowed caps style",
     pub.isUrlAllowed("https://public.example/c", fakeDns) &&
     !pub.isUrlAllowed("https://127.0.0.1/c", fakeDns) &&
     !pub.isUrlAllowed("ftp://public.example/c", fakeDns));

  /* redirect hop validation */
  auto cur = *parseHttpUri("https://login.example.com/a");
  ck("hop same host ok", validateRedirectHop(
     pub, "GET", cur, "/b", fakeDns).block == Block::None);
  ck("hop relative ok", validateRedirectHop(
     pub, "GET", cur, "b", fakeDns).next.path == "/b");
  ck("hop downgrade blocked", validateRedirectHop(
     pub, "GET", cur, "http://login.example.com/b",
     fakeDns).block == Block::HttpsDowngrade);
  ck("hop cross-host GET ok", validateRedirectHop(
     pub, "GET", cur, "https://public.example/b",
     fakeDns).block == Block::None);
  ck("hop cross-host POST blocked", validateRedirectHop(
     pub, "POST", cur, "https://public.example/b",
     fakeDns).block == Block::CrossOriginPost);
  ck("hop same-host POST ok", validateRedirectHop(
     pub, "POST", cur, "https://login.example.com/b",
     fakeDns).block == Block::None);
  ck("hop private target blocked", validateRedirectHop(
     pub, "GET", cur, "https://192.168.1.5/b",
     fakeDns).block == Block::NonPublicAddress);
  ck("hop rebinding blocked", validateRedirectHop(
     pub, "GET", cur, "https://rebinding.example/b",
     fakeDns).block == Block::NonPublicAddress);
  ck("hop userinfo blocked", validateRedirectHop(
     pub, "GET", cur, "https://u:p@public.example/b",
     fakeDns).block == Block::Userinfo);
  ck("hop scheme blocked", validateRedirectHop(
     pub, "GET", cur, "file:///etc/passwd",
     fakeDns).block == Block::UnsupportedScheme);
  ck("hop empty blocked", validateRedirectHop(
     pub, "GET", cur, "  ", fakeDns).block ==
         Block::EmptyLocation);
  auto curHttp = *parseHttpUri("http://127.0.0.1:9000/a");
  ck("hop local upgrade GET ok", validateRedirectHop(
     loc, "GET", curHttp, "https://127.0.0.1:9000/b",
     fakeDns).block == Block::None);
  ck("hop cross-scheme POST blocked", validateRedirectHop(
     loc, "POST", curHttp, "https://127.0.0.1:9000/b",
     fakeDns).block == Block::CrossOriginPost);

  /* transport redirect plan */
  for (int s : {301, 302, 303, 307, 308})
    ck("status " + std::to_string(s) + " redirect",
       redirectPlan(s, "GET", "/x", 0, "a.example",
                    "a.example").isRedirect);
  ck("200 not redirect", !redirectPlan(
     200, "GET", "/x", 0, "a", "a").isRedirect);
  ck("blank location not redirect", !redirectPlan(
     302, "GET", " ", 0, "a", "a").isRedirect);
  ck("6th hop too many", redirectPlan(
     302, "GET", "/x", 5, "a", "a").tooMany);
  ck("5th hop ok", !redirectPlan(
     302, "GET", "/x", 4, "a", "a").tooMany);
  ck("cross-host strips auth+cookie", redirectPlan(
     302, "GET", "/x", 0, "a.example", "b.example")
         .stripAuthCookie);
  ck("same-host keeps headers", !redirectPlan(
     302, "GET", "/x", 0, "a.example", "A.EXAMPLE")
         .stripAuthCookie);
  ck("303 POST -> GET", redirectPlan(
     303, "POST", "/x", 0, "a", "a").downgradeToGet);
  ck("301 POST -> GET", redirectPlan(
     301, "POST", "/x", 0, "a", "a").downgradeToGet);
  ck("302 GET stays", !redirectPlan(
     302, "GET", "/x", 0, "a", "a").downgradeToGet);
  ck("307 POST preserved", !redirectPlan(
     307, "POST", "/x", 0, "a", "a").downgradeToGet);
  ck("308 POST preserved", !redirectPlan(
     308, "POST", "/x", 0, "a", "a").downgradeToGet);

  /* registrable domain + login redirect */
  ck("reg domain plain",
     registrableDomain("login.example.com") == "example.com");
  ck("reg domain co.uk",
     registrableDomain("login.example.co.uk") ==
         "example.co.uk");
  ck("reg domain ip", registrableDomain("1.2.3.4") ==
     "1.2.3.4");
  ck("reg domain trailing dot",
     registrableDomain("login.example.com.") ==
         "example.com");
  ck("suffix table 36",
     multiLabelPublicSuffixes().size() == 36);
  ck("login same-site subdomain ok",
     validateLoginRedirectTarget(
         "https://login.example.com/",
         "https://auth.example.com/next", fakeDns)
         .has_value());
  ck("login co.uk same-site ok",
     validateLoginRedirectTarget(
         "https://login.example.co.uk/",
         "https://auth.example.co.uk/next", fakeDns)
         .has_value());
  ck("login cross-domain blocked",
     !validateLoginRedirectTarget(
          "https://login.example.com/",
          "https://public.example/next", fakeDns)
          .has_value());
  ck("login downgrade blocked",
     !validateLoginRedirectTarget(
          "https://login.example.com/",
          "http://auth.example.com/next", fakeDns)
          .has_value());
  ck("login userinfo blocked",
     !validateLoginRedirectTarget(
          "https://login.example.com/",
          "https://u:p@auth.example.com/next", fakeDns)
          .has_value());
  ck("login ip candidate cross-site blocked",
     !validateLoginRedirectTarget(
          "https://login.example.com/",
          "https://93.184.216.34/next", fakeDns)
          .has_value());
  ck("login same ip ok",
     validateLoginRedirectTarget(
         "https://93.184.216.34/",
         "https://93.184.216.34/next", fakeDns)
         .has_value());
  ck("login local initial stays local",
     validateLoginRedirectTarget(
         "http://127.0.0.1:9000/",
         "http://127.0.0.1:9000/next", fakeDns)
         .has_value());
  ck("login public to loopback blocked",
     !validateLoginRedirectTarget(
          "https://login.example.com/",
          "https://localhost/next", fakeDns)
          .has_value());
  ck("login rebinding candidate blocked",
     !validateLoginRedirectTarget(
          "https://login.example.com/",
          "https://auth.example.com/next",
          [](const std::string&) {
            return std::vector<IpAddr>{ip("10.0.0.1")};
          })
          .has_value());
  ck("login unknown dns defers",
     validateLoginRedirectTarget(
         "https://login.example.com/",
         "https://auth.example.com/next",
         [](const std::string&) {
           return std::vector<IpAddr>{};
         })
         .has_value());

  /* caps filter + circuit */
  auto filtered = filterCapabilityUrls(
      pub,
      {{"EventQueueGet", "https://public.example/eq"},
       {"Seed", "https://192.168.1.5/seed"},
       {"Bad", "not a url"},
       {"Deferred", "https://nope.invalid/cap"}},
      fakeDns);
  ck("caps filter keeps public+deferred",
     filtered.size() == 2 &&
     filtered.count("EventQueueGet") &&
     filtered.count("Deferred"));
  ck("circuit unresolved blocked",
     validateCircuitAddress(pub, std::nullopt) ==
         Block::UnresolvedCircuit);
  ck("circuit private blocked",
     validateCircuitAddress(pub, ip("192.168.1.5")) ==
         Block::NonPublicAddress);
  ck("circuit public ok",
     validateCircuitAddress(pub, ip("8.8.8.8")) ==
         Block::None);
  ck("circuit local policy ok",
     validateCircuitAddress(loc, ip("127.0.0.1")) ==
         Block::None);

  /* splash https-only */
  ck("splash picks first https", selectHttpsSplashUrl(
     {"http://www.osgrid.org/welcome",
      "https://www.osgrid.org/welcome"}) ==
         "https://www.osgrid.org/welcome");
  ck("splash none -> empty", selectHttpsSplashUrl(
     {"http://x.example/", ""}).empty());
  ck("splash nav http blocked",
     shouldBlockSplashNavigation("http://x.example/"));
  ck("splash nav https ok",
     !shouldBlockSplashNavigation("https://x.example/"));
  ck("splash nav userinfo blocked",
     shouldBlockSplashNavigation(
         "https://u:p@x.example/"));

  /* C ABI + plan */
  ck("plan ok", planOk(1, 1, 1, 1, 1, 1, 1, 1));
  ck("plan needs all", !planOk(1, 1, 1, 1, 1, 1, 1, 0) &&
     !planOk(0, 1, 1, 1, 1, 1, 1, 1));
  int64_t c = 0; const char* s = nullptr; int32_t o = 0;
  ck("abi constant", lp_c469_endpoint_constant(0, &c) ==
     LP_OK && c == 71);
  ck("abi constant redirects",
     lp_c469_endpoint_constant(3, &c) == LP_OK && c == 5);
  ck("abi constant bad", lp_c469_endpoint_constant(9, &c) ==
     LP_INVALID_ARGUMENT);
  ck("abi string", lp_c469_endpoint_string(0, &s) == LP_OK &&
     std::string(s) ==
         "include/linkpoint_linux/EndpointPolicy.h");
  ck("abi plan", lp_c469_endpoint_plan(
     1, 1, 1, 1, 1, 1, 1, 1, &o) == LP_OK && o == 1);
  ck("abi disallowed", lp_c469_endpoint_disallowed(
     "192.168.1.5", &o) == LP_OK && o == 1);
  ck("abi public", lp_c469_endpoint_disallowed(
     "8.8.8.8", &o) == LP_OK && o == 0);
  ck("abi disallowed bad", lp_c469_endpoint_disallowed(
     "nope", &o) == LP_INVALID_ARGUMENT);
  ck("abi login redirect ok",
     lp_c469_endpoint_login_redirect(
         "https://login.example.com/",
         "https://auth.example.com/next", &o) == LP_OK &&
         o == 1);
  ck("abi login redirect blocked",
     lp_c469_endpoint_login_redirect(
         "https://login.example.com/",
         "http://auth.example.com/next", &o) == LP_OK &&
         o == 0);

  /* docs + wiring honesty */
  std::string doc = readf(
      "docs/C469-ENDPOINT-POLICY-PARAMETERS.md");
  ck("doc present", has(doc, "D-C469-1") &&
     has(doc, "D-C469-6") && has(doc, "QNetworkAccessManager"));
  std::string cmake = readf("CMakeLists.txt");
  ck("cmake target", has(cmake, "endpoint_policy_harness"));
  std::string src = readf("src/LoginDialog.cpp");
  ck("src loopback default still valid",
     has(src, "http://127.0.0.1:9000/") &&
     requireHttpsOrLoopback("http://127.0.0.1:9000/")
         .has_value());

  printf("endpoint_policy: %d [ok], %d [FAIL]\n", ok, fail);
  return fail ? 1 : 0;
}
