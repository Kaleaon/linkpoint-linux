#include "linkpoint_linux/DnsPinning.h"
#include "linkpoint_base.h"
#include <cstdio>
#include <cstring>
using namespace linkpoint::dnspin;
namespace ep = linkpoint::endpoint;
static int fails = 0;
static void ck(const char* n, bool c) {
  printf("%s %s\n", c ? "[ok]" : "[FAIL]", n);
  if (!c) fails++;
}
static ep::IpAddr v4(int a, int b, int c, int d) {
  return ep::IpAddr{{(uint8_t)a, (uint8_t)b, (uint8_t)c,
                     (uint8_t)d}};
}
int main() {
  ck("delta commits 16", kDeltaCommits == 16);
  ck("slice files 3", kSliceFiles == 3);
  ck("additions 430", kAdditions == 430);
  ck("deletions 120", kDeletions == 120);
  ck("commit len", std::strlen(kAndroidCommit) == 40);
  ck("merge len", std::strlen(kMergeSha) == 40);
  ck("defects 9", kDefectCount == 9);
  ck("max redirects = c469", kMaxRedirects == ep::kMaxRedirects);
  ck("max redirects 5", kMaxRedirects == 5);

  /* D-C505-1 resolve once / rebinding */
  {
    int lookups = 0;
    ep::Resolver rebind = [&](const std::string&) {
      ++lookups;
      return lookups == 1
                 ? std::vector<ep::IpAddr>{v4(192, 0, 2, 1)}
                 : std::vector<ep::IpAddr>{v4(127, 0, 0, 1)};
    };
    Hop h = resolveHopOnce(ep::Policy::publicOnly(),
                           "rebind.example.invalid", rebind);
    ck("rebind hop ok", h.block == ep::Block::None);
    ck("rebind exactly one lookup", lookups == 1);
    ck("rebind pinned public addr",
       h.addresses.size() == 1 &&
           h.addresses[0].bytes == v4(192, 0, 2, 1).bytes);
    ck("rebind never loopback",
       h.addresses[0].bytes != v4(127, 0, 0, 1).bytes);
    ck("peer host original",
       h.peerHost == "rebind.example.invalid");
  }
  {
    int lookups = 0;
    ep::Resolver priv = [&](const std::string&) {
      ++lookups;
      return std::vector<ep::IpAddr>{v4(10, 0, 0, 5)};
    };
    Hop h = resolveHopOnce(ep::Policy::publicOnly(),
                           "priv.example.invalid", priv);
    ck("private blocked public-only",
       h.block == ep::Block::NonPublicAddress);
    ck("blocked hop no addresses", h.addresses.empty());
    Hop h2 = resolveHopOnce(ep::Policy::allowLocal(),
                            "priv.example.invalid", priv);
    ck("private ok allow-local",
       h2.block == ep::Block::None &&
           h2.addresses.size() == 1);
    ck("one lookup per hop call", lookups == 2);
  }
  {
    /* Mixed public+private answer: every address must
     * be permitted (c469), so the hop blocks whole. */
    ep::Resolver mixed = [](const std::string&) {
      return std::vector<ep::IpAddr>{v4(192, 0, 2, 1),
                                     v4(127, 0, 0, 1)};
    };
    Hop h = resolveHopOnce(ep::Policy::publicOnly(),
                           "mixed.example.invalid", mixed);
    ck("mixed answer blocked",
       h.block == ep::Block::NonPublicAddress &&
           h.addresses.empty());
    ep::Resolver empty = [](const std::string&) {
      return std::vector<ep::IpAddr>{};
    };
    Hop e = resolveHopOnce(ep::Policy::publicOnly(),
                           "gone.example.invalid", empty);
    ck("empty answer unknown host",
       e.block == ep::Block::UnknownHost);
    Hop lit = resolveHopOnce(ep::Policy::allowLocal(),
                             "[::1]", empty);
    ck("literal needs no resolver",
       lit.block == ep::Block::None &&
           lit.addresses.size() == 1 &&
           lit.addresses[0].bytes.size() == 16);
    ck("literal peer unbracketed", lit.peerHost == "::1");
    ck("peer trims", peerHostOf("  example.org ") ==
                          "example.org");
  }

  /* D-C505-2 connect fallback, no requery */
  {
    std::vector<ep::IpAddr> addrs{v4(192, 0, 2, 1),
                                  v4(127, 0, 0, 1)};
    auto o = connectPinned(
        addrs, [](size_t i) { return i == 1; },
        [] { return true; });
    ck("fallback connects second", o.connectedIndex == 1);
    ck("fallback attempts 2", o.attempts == 2);
    ck("fallback not cancelled", !o.cancelled);
    auto first = connectPinned(
        addrs, [](size_t) { return true; },
        [] { return true; });
    ck("first addr wins", first.connectedIndex == 0 &&
                               first.attempts == 1);
    auto none = connectPinned(
        addrs, [](size_t) { return false; },
        [] { return true; });
    ck("all fail -1", none.connectedIndex == -1 &&
                          none.attempts == 2);
    auto empty = connectPinned(
        {}, [](size_t) { return true; },
        [] { return true; });
    ck("empty list -1 zero attempts",
       empty.connectedIndex == -1 && empty.attempts == 0);
    int calls = 0;
    auto cancelBefore = connectPinned(
        addrs,
        [&](size_t) { ++calls; return true; },
        [] { return false; });
    ck("cancel before attempt",
       cancelBefore.cancelled && calls == 0 &&
           cancelBefore.attempts == 0);
    bool active = true;
    auto cancelAfterFail = connectPinned(
        addrs,
        [&](size_t) { active = false; return false; },
        [&] { return active; });
    ck("cancel after failure stops fallback",
       cancelAfterFail.cancelled &&
           cancelAfterFail.attempts == 1);
    /* Order is resolver order, never sorted. */
    std::vector<size_t> seen;
    connectPinned(addrs,
                  [&](size_t i) {
                    seen.push_back(i);
                    return false;
                  },
                  [] { return true; });
    ck("attempt order preserved",
       seen.size() == 2 && seen[0] == 0 && seen[1] == 1);
  }

  /* D-C505-3 Host header (Android vectors verbatim) */
  ck("host http default",
     formatHostHeader("example.org", 80, false) ==
         "example.org");
  ck("host https default",
     formatHostHeader("example.org", 443, true) ==
         "example.org");
  ck("host nondefault port",
     formatHostHeader("example.org", 8080, false) ==
         "example.org:8080");
  ck("host 443 over http shown",
     formatHostHeader("example.org", 443, false) ==
         "example.org:443");
  ck("host 80 over https shown",
     formatHostHeader("example.org", 80, true) ==
         "example.org:80");
  ck("host v6 bracketed in",
     formatHostHeader("[::1]", 80, false) == "[::1]");
  ck("host v6 bare in",
     formatHostHeader("::1", 443, true) == "[::1]");
  ck("host v6 port",
     formatHostHeader("[::1]", 8443, true) == "[::1]:8443");
  ck("port default http", effectivePort(-1, false) == 80);
  ck("port default https", effectivePort(-1, true) == 443);
  ck("port explicit kept", effectivePort(9000, false) == 9000);

  /* D-C505-4 request framing */
  ck("caller Host dropped", !callerHeaderAllowed("Host"));
  ck("caller host lower dropped",
     !callerHeaderAllowed("host"));
  ck("caller Connection dropped",
     !callerHeaderAllowed("Connection"));
  ck("caller Content-Length dropped",
     !callerHeaderAllowed("content-length"));
  ck("caller Authorization kept",
     callerHeaderAllowed("Authorization"));
  ck("caller Content-Type kept",
     callerHeaderAllowed("Content-Type"));
  ck("cl with body", sendContentLength("GET", true));
  ck("cl empty post", sendContentLength("POST", false));
  ck("cl empty put", sendContentLength("PUT", false));
  ck("cl empty patch", sendContentLength("PATCH", false));
  ck("no cl bare get", !sendContentLength("GET", false));
  ck("no cl bare delete",
     !sendContentLength("DELETE", false));
  ck("no cl bare head", !sendContentLength("HEAD", false));
  ck("default ct body unsupplied",
     defaultContentType(true, false));
  ck("no default ct supplied",
     !defaultContentType(true, true));
  ck("no default ct no body",
     !defaultContentType(false, false));

  /* D-C505-5 response framing */
  ck("100 skipped", skipInformational(100));
  ck("103 skipped", skipInformational(103));
  ck("199 skipped", skipInformational(199));
  ck("101 not skipped", !skipInformational(101));
  ck("200 not skipped", !skipInformational(200));
  ck("99 not skipped", !skipInformational(99));
  for (int s : {301, 302, 303, 307, 308})
    ck("redirect status hop", isRedirectHop(s, "/next"));
  ck("redirect blank location final",
     !isRedirectHop(302, "  "));
  ck("redirect empty location final",
     !isRedirectHop(301, ""));
  ck("200 not redirect", !isRedirectHop(200, "/next"));
  ck("304 not redirect hop", !isRedirectHop(304, "/next"));
  ck("head empty body", emptyBody("HEAD", 200));
  ck("204 empty body", emptyBody("GET", 204));
  ck("304 empty body", emptyBody("GET", 304));
  ck("200 get body", !emptyBody("GET", 200));
  ck("201 post body", !emptyBody("POST", 201));

  /* D-C505-6 redirect loop */
  ck("limit at 5", redirectLimitExceeded(5));
  ck("limit not at 4", !redirectLimitExceeded(4));
  ck("strip cross-host",
     stripSecrets("hop1.example.invalid",
                  "hop2.example.invalid"));
  ck("keep same host",
     !stripSecrets("example.org", "example.org"));
  ck("keep same host case",
     !stripSecrets("Example.ORG", "example.org"));
  ck("303 post to get",
     methodAfterRedirect(303, "POST") == "GET");
  ck("303 put to get",
     methodAfterRedirect(303, "PUT") == "GET");
  ck("301 post to get",
     methodAfterRedirect(301, "POST") == "GET");
  ck("302 post to get",
     methodAfterRedirect(302, "POST") == "GET");
  ck("301 put preserved",
     methodAfterRedirect(301, "PUT") == "PUT");
  ck("307 post preserved",
     methodAfterRedirect(307, "POST") == "POST");
  ck("308 post preserved",
     methodAfterRedirect(308, "POST") == "POST");
  ck("body dropped 302 post",
     !bodyAfterRedirect(302, "POST", true));
  ck("body kept 307 post",
     bodyAfterRedirect(307, "POST", true));
  ck("no body stays none",
     !bodyAfterRedirect(307, "POST", false));
  {
    /* Redirect verdict carries validated addresses,
     * resolved once (c469 integration). */
    int lookups = 0;
    ep::Resolver r = [&](const std::string& host) {
      ++lookups;
      return host == "hop2.example.invalid"
                 ? std::vector<ep::IpAddr>{v4(127, 0, 0, 1)}
                 : std::vector<ep::IpAddr>{v4(192, 0, 2, 99)};
    };
    auto cur = ep::parseHttpUri(
        "http://hop1.example.invalid:9000/start");
    ck("current uri parses", cur.has_value());
    auto v = ep::validateRedirectHop(
        ep::Policy::allowLocal(), "GET", *cur,
        "http://hop2.example.invalid:9000/final", r);
    ck("redirect verdict ok", v.block == ep::Block::None);
    ck("redirect resolved once", lookups == 1);
    ck("redirect addresses carried",
       v.addresses.size() == 1 &&
           v.addresses[0].bytes == v4(127, 0, 0, 1).bytes);
    ck("redirect next host",
       v.next.host == "hop2.example.invalid");
    auto bad = ep::validateRedirectHop(
        ep::Policy::publicOnly(), "GET", *cur,
        "http://hop2.example.invalid:9000/final", r);
    ck("redirect private blocked public-only",
       bad.block == ep::Block::NonPublicAddress &&
           bad.addresses.empty());
  }

  /* D-C505-7 plan + C ABI */
  ck("plan all true",
     planOk(1, 1, 1, 1, 1, 1, 1, 1, 1, 1));
  for (int i = 0; i < 10; i++) {
    bool b[10] = {1, 1, 1, 1, 1, 1, 1, 1, 1, 1};
    b[i] = false;
    ck("plan any false fails",
       !planOk(b[0], b[1], b[2], b[3], b[4], b[5], b[6],
               b[7], b[8], b[9]));
  }
  int64_t cv = 0;
  ck("abi constant max redirects",
     lp_c505_dnspin_constant(0, &cv) == LP_OK && cv == 5);
  ck("abi constant slice files",
     lp_c505_dnspin_constant(1, &cv) == LP_OK && cv == 3);
  ck("abi constant additions",
     lp_c505_dnspin_constant(2, &cv) == LP_OK && cv == 430);
  ck("abi constant bad index",
     lp_c505_dnspin_constant(99, &cv) ==
         LP_INVALID_ARGUMENT);
  ck("abi constant null out",
     lp_c505_dnspin_constant(0, nullptr) ==
         LP_INVALID_ARGUMENT);
  const char* sv = nullptr;
  ck("abi string header",
     lp_c505_dnspin_string(0, &sv) == LP_OK && sv &&
         std::strstr(sv, "DnsPinning.h") != nullptr);
  ck("abi string bad index",
     lp_c505_dnspin_string(9, &sv) == LP_INVALID_ARGUMENT);
  int32_t dv = -1;
  ck("abi decision redirect 302 loc",
     lp_c505_dnspin_decision(302, 1, 0, 0, &dv) == LP_OK &&
         dv == 1);
  ck("abi decision redirect 302 blank",
     lp_c505_dnspin_decision(302, 0, 0, 0, &dv) == LP_OK &&
         dv == 0);
  ck("abi decision bad status",
     lp_c505_dnspin_decision(99, 1, 0, 0, &dv) ==
         LP_INVALID_ARGUMENT);
  int32_t pv = -1;
  ck("abi plan ok",
     lp_c505_dnspin_plan(1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
                         &pv) == LP_OK &&
         pv == 1);
  ck("abi plan false",
     lp_c505_dnspin_plan(1, 1, 1, 1, 1, 1, 1, 1, 1, 0,
                         &pv) == LP_OK &&
         pv == 0);
  printf(fails ? "FAILURES %d\n" : "ALL OK\n", fails);
  return fails ? 1 : 0;
}
