#include "linkpoint_linux/LoginReplyLimit.h"
#include "linkpoint_base.h"
#include <cstdio>
#include <cstring>
#include <sstream>
using namespace linkpoint::loginreply;
namespace hc = linkpoint::httpcap;
namespace lc = linkpoint::logincaps;
static int fails = 0;
static void ck(const char* n, bool c) {
  printf("%s %s\n", c ? "[ok]" : "[FAIL]", n);
  if (!c) fails++;
}
template <typename F>
static bool throwsTooLarge(F&& f, int32_t max,
                          int64_t declared,
                          const char* msgPart) {
  try { f(); } catch (const hc::HttpResponseTooLarge& e) {
    return e.maxBytes == max &&
           e.declaredLength == declared &&
           std::strstr(e.what(), msgPart) != nullptr;
  } catch (...) { return false; }
  return false;
}
int main() {
  ck("pr 376", kPrNumber == 376);
  ck("slice files 7", kSliceFiles == 7);
  ck("additions 384", kAdditions == 384);
  ck("deletions 60", kDeletions == 60);
  ck("commits 4", kCommits == 4);
  ck("defects 9", kDefectCount == 9);
  ck("merge len", std::strlen(kMergeSha) == 40);
  ck("head len", std::strlen(kHeadSha) == 40);

  /* D-C506-1 caps unchanged, no 4 MiB regression */
  ck("login 16MiB", kLoginCapBytes == 16 * 1024 * 1024);
  ck("seed 8MiB", kSeedCapBytes == 8 * 1024 * 1024);
  ck("event 8MiB",
     kEventQueueCapBytes == 8 * 1024 * 1024);
  ck("seed not 4MiB", kSeedCapBytes != 4 * 1024 * 1024);
  ck("small 1MiB", kSmallCapBytes == 1024 * 1024);
  ck("gridinfo 1MiB", kGridInfoCapBytes == 1024 * 1024);
  ck("login=c503", kLoginCapBytes == lc::kLoginCapBytes);
  ck("seed=c503", kSeedCapBytes == lc::kSeedCapBytes);
  ck("login=http default",
     kLoginCapBytes == hc::kDefaultMaxResponseBytes);
  ck("domain login agrees",
     hc::domainCap(hc::Domain::LoginXmlRpc) ==
         kLoginCapBytes);
  ck("domain seed agrees",
     hc::domainCap(hc::Domain::Seed) == kSeedCapBytes);
  ck("domain event agrees",
     hc::domainCap(hc::Domain::EventQueue) ==
         kEventQueueCapBytes);

  /* D-C506-2 typed failure, fields + messages */
  {
    hc::HttpResponseTooLarge e(64 * 1024, 200000);
    ck("typed max", e.maxBytes == 64 * 1024);
    ck("typed declared", e.declaredLength == 200000);
    ck("typed declared msg",
       std::strcmp(e.what(),
                   "HTTP response body length 200000 "
                   "exceeds limit of 65536 bytes") == 0);
    hc::HttpResponseTooLarge s(64 * 1024);
    ck("typed streamed declared -1", s.declaredLength == -1);
    ck("typed streamed msg",
       std::strcmp(s.what(),
                   "HTTP response body exceeded limit of "
                   "65536 bytes") == 0);
    hc::HttpResponseTooLarge c(100, 50, "custom");
    ck("typed custom msg",
       std::strcmp(c.what(), "custom") == 0 &&
           c.maxBytes == 100 && c.declaredLength == 50);
    const std::runtime_error& base = e;
    ck("typed is runtime_error (IOException equiv)",
       std::strstr(base.what(), "200000") != nullptr);
  }
  ck("readBounded declared typed", throwsTooLarge(
      [] { std::istringstream in(std::string(32, 'x'));
           hc::readBoundedBytes(in, 200000, 64 * 1024); },
      64 * 1024, 200000, "length 200000 exceeds"));
  ck("readBounded streamed typed", throwsTooLarge(
      [] { std::istringstream in(std::string(80 * 1024, 'x'));
           hc::readBoundedBytes(in, -1, 64 * 1024); },
      64 * 1024, -1, "exceeded limit of 65536"));
  ck("readBounded spoofed declared still streamed",
     throwsTooLarge(
      [] { std::istringstream in(std::string(80 * 1024, 'x'));
           hc::readBoundedBytes(in, 10, 64 * 1024); },
      64 * 1024, -1, "exceeded limit"));
  ck("fixed typed", throwsTooLarge(
      [] { std::istringstream in("x");
           hc::readBoundedFixedLength(in, 200000, 65536); },
      65536, 200000, "length 200000"));
  ck("chunked typed custom", throwsTooLarge(
      [] { std::istringstream in("20000\r\n");
           hc::readChunkedBody(in, 65536); },
      65536, -1, "Chunked HTTP response exceeded"));
  ck("cached typed custom", throwsTooLarge(
      [] { hc::checkCachedSize(200000, 65536); },
      65536, 200000, "Cached HTTP response body (200000"));
  ck("declared-check typed", throwsTooLarge(
      [] { hc::checkDeclaredLength(false, 200000, 65536); },
      65536, 200000, "length 200000"));
  ck("declared-check HEAD exempt", [&] {
    try { hc::checkDeclaredLength(true, 200000, 65536);
          return true; } catch (...) { return false; } }());
  ck("cached equal serves", [&] {
    try { hc::checkCachedSize(65536, 65536);
          return true; } catch (...) { return false; } }());

  /* boundaries + large new-user reply (socket-free) */
  ck("exact cap accepts",
     accepts(200, kLoginCapBytes, kLoginCapBytes,
             kLoginCapBytes));
  ck("cap+1 declared rejects",
     verdict(200, kLoginCapBytes, kLoginCapBytes + 1, 0) ==
         Verdict::RejectDeclared);
  ck("cap+1 streamed rejects",
     verdict(200, kLoginCapBytes, -1,
             kLoginCapBytes + 1) ==
         Verdict::RejectStreamed);
  ck(">1MiB new-user reply accepts at 16MiB",
     accepts(200, kLoginCapBytes, 1536 * 1024,
             1536 * 1024));
  ck(">1MiB reply rejects at old 1MiB",
     !accepts(200, kSmallCapBytes, 1536 * 1024,
              1536 * 1024));
  ck("512KiB custom cap rejects large reply",
     !accepts(200, 512 * 1024, 1536 * 1024, 0));
  ck(">1MiB seed accepts at 8MiB",
     accepts(200, kSeedCapBytes, 1200000, 1200000));
  ck("seed cap+1 rejects",
     !accepts(200, kSeedCapBytes, kSeedCapBytes + 1, 0));
  ck("event cap+1 rejects",
     !accepts(200, kEventQueueCapBytes, -1,
              kEventQueueCapBytes + 1));
  ck("zero cap empty accepts", accepts(200, 0, 0, 0));
  ck("zero cap 1 byte rejects", !accepts(200, 0, 1, 0));
  ck("error status 64KiB effective",
     accepts(500, kLoginCapBytes, 64 * 1024, 64 * 1024) &&
         !accepts(500, kLoginCapBytes, 64 * 1024 + 1, 0));
  ck("3xx keeps caller cap",
     accepts(302, kLoginCapBytes, 2 * 1024 * 1024, 0));

  /* D-C506-3/5 parameters */
  {
    CapParams d;
    ck("param login default 16MiB", d.login == kLoginCapBytes);
    ck("param seed default 8MiB", d.seed == kSeedCapBytes);
    ck("param event default 8MiB",
       d.eventQueue == kEventQueueCapBytes);
    CapParams o{512 * 1024, 512 * 1024, 512 * 1024};
    ck("param override validates",
       validated(o).login == 512 * 1024);
    auto neg = [](CapParams p) {
      try { validated(p); return false; }
      catch (const std::invalid_argument& e) {
        return std::strstr(e.what(),
            "maxResponseBytes must be non-negative: -1") !=
               nullptr; } };
    ck("negative login rejected", neg({-1, 1, 1}));
    ck("negative seed rejected (defect2 fixed)",
       neg({1, -1, 1}));
    ck("negative event rejected (defect2 fixed)",
       neg({1, 1, -1}));
    ck("zero params allowed", validated({0, 0, 0}).login == 0);
  }

  /* D-C506-3 structured login failure */
  {
    auto f = loginFailureForTooLarge(
        hc::HttpResponseTooLarge(16 * 1024 * 1024,
                                 20 * 1024 * 1024));
    ck("failure reason", f.reason == "response_too_large");
    ck("failure code", f.code == "response_too_large");
    ck("failure no mfa", !f.mfaRequired);
    ck("failure message 16MiB",
       f.message == "The login server's response exceeded "
                    "the maximum supported size (16 MiB).");
    auto g = loginFailureForTooLarge(
        hc::HttpResponseTooLarge(64 * 1024));
    ck("failure message 64KiB",
       g.message.find("(64 KiB)") != std::string::npos);
    ck("no auto retry", !autoRetryOnTooLarge());
    ck("no mfa on too large", !mfaRequiredOnTooLarge());
  }

  /* D-C506-4 formatByteLimit table */
  ck("fmt 0", formatByteLimit(0) == "0 bytes");
  ck("fmt 512", formatByteLimit(512) == "512 bytes");
  ck("fmt 1023", formatByteLimit(1023) == "1023 bytes");
  ck("fmt 1KiB", formatByteLimit(1024) == "1 KiB");
  ck("fmt 64KiB", formatByteLimit(64 * 1024) == "64 KiB");
  ck("fmt 512KiB",
     formatByteLimit(512 * 1024) == "512 KiB");
  ck("fmt 1536 coarse bytes",
     formatByteLimit(1536) == "1536 bytes");
  ck("fmt 1025 bytes", formatByteLimit(1025) == "1025 bytes");
  ck("fmt 1MiB", formatByteLimit(1024 * 1024) == "1 MiB");
  ck("fmt 16MiB",
     formatByteLimit(16 * 1024 * 1024) == "16 MiB");
  ck("fmt 1.5MiB",
     formatByteLimit(1536 * 1024) == "1.5 MiB");
  ck("fmt 2.5MiB",
     formatByteLimit(2621440) == "2.5 MiB");
  ck("fmt just under 1MiB KiB",
     formatByteLimit(1023 * 1024) == "1023 KiB");
  ck("fmt negative bytes",
     formatByteLimit(-5) == "-5 bytes");

  ck("plan ok", planOk(1, 1, 1, 1, 1, 1, 1, 1, 1, 1));
  ck("plan false", !planOk(1, 1, 1, 1, 1, 1, 1, 1, 1, 0));

  /* C ABI */
  int64_t cv = -1;
  ck("abi constant pr",
     lp_c506_loginreply_constant(0, &cv) == LP_OK &&
         cv == 376);
  ck("abi constant login cap",
     lp_c506_loginreply_constant(1, &cv) == LP_OK &&
         cv == 16 * 1024 * 1024);
  ck("abi constant seed cap",
     lp_c506_loginreply_constant(2, &cv) == LP_OK &&
         cv == 8 * 1024 * 1024);
  ck("abi constant defects",
     lp_c506_loginreply_constant(3, &cv) == LP_OK && cv == 9);
  ck("abi constant bad index",
     lp_c506_loginreply_constant(99, &cv) ==
         LP_INVALID_ARGUMENT);
  ck("abi constant null out",
     lp_c506_loginreply_constant(0, nullptr) ==
         LP_INVALID_ARGUMENT);
  const char* sv = nullptr;
  ck("abi string header",
     lp_c506_loginreply_string(0, &sv) == LP_OK && sv &&
         std::strstr(sv, "LoginReplyLimit.h") != nullptr);
  ck("abi string code",
     lp_c506_loginreply_string(3, &sv) == LP_OK && sv &&
         std::strcmp(sv, "response_too_large") == 0);
  ck("abi string bad index",
     lp_c506_loginreply_string(9, &sv) ==
         LP_INVALID_ARGUMENT);
  int32_t dv = -1;
  ck("abi decision accept",
     lp_c506_loginreply_decision(200, 16777216, 100, 100,
                                 &dv) == LP_OK && dv == 0);
  ck("abi decision declared reject",
     lp_c506_loginreply_decision(200, 1024, 1025, 0, &dv) ==
             LP_OK && dv == 1);
  ck("abi decision streamed reject",
     lp_c506_loginreply_decision(200, 1024, -1, 1025, &dv) ==
             LP_OK && dv == 2);
  ck("abi decision negative cap invalid",
     lp_c506_loginreply_decision(200, -1, 0, 0, &dv) ==
         LP_INVALID_ARGUMENT);
  int32_t pv = -1;
  ck("abi plan ok",
     lp_c506_loginreply_plan(1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
                             &pv) == LP_OK && pv == 1);
  ck("abi plan false",
     lp_c506_loginreply_plan(1, 1, 1, 1, 1, 1, 1, 1, 1, 0,
                             &pv) == LP_OK && pv == 0);
  printf(fails ? "FAILURES %d\n" : "ALL OK\n", fails);
  return fails ? 1 : 0;
}
