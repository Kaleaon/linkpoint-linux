/* http_response_cap_harness — mirror cycle 455.
 * Android PR #113 per-request HTTP response byte caps
 * (merge 39c53bfd, HEAD 052ce1a2) mirrored to Linux:
 * HttpResponseCapTest + OkHttpViewerHttpCapTest cases
 * as vectors over the real HttpResponseCap.h bounded
 * readers (no socket verb — in-memory streams only,
 * per the no-live-socket rule) plus the C455 contract.
 * No Qt build claimed; no HTTP surface in src/ yet. */
#include <cstdio>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <streambuf>
#include <string>
#include <vector>
#include "linkpoint_base.h"
#include "linkpoint_linux/HttpResponseCap.h"
using namespace linkpoint::httpcap;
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
/* Counting streambuf: proves early abort (PR #113's
 * countingStream assertion, read <= cap + 8 KiB). */
struct CountingBuf : std::streambuf {
  std::string data; size_t pos = 0; long long totalRead = 0;
  explicit CountingBuf(size_t n) : data(n, 'x') {}
  int_type underflow() override {
    if (pos >= data.size()) return traits_type::eof();
    size_t chunk = std::min<size_t>(8192, data.size() - pos);
    setg(&data[pos], &data[pos], &data[pos + chunk]);
    pos += chunk; totalRead += (long long)chunk;
    return traits_type::to_int_type(*gptr()); } };
template <typename F>
static std::string throwsMsg(F&& f) {
  try { f(); } catch (const std::exception& e) {
    return e.what(); }
  return ""; }
int main() {
  /* C455 contract constants/strings */
  { const int64_t want[] = {31,883,114,16777216,65536,
      65536,1048576,33554432,4194304,8192,65536,30000,0};
    for (int i = 0; i < 13; i++) { int64_t v = -1;
      ck("const rc", lp_c455_http_constant(i, &v), LP_OK);
      ck("const val", v, want[i]); }
    int64_t v; ck("const bad", lp_c455_http_constant(13, &v),
      LP_INVALID_ARGUMENT);
    ck("const null", lp_c455_http_constant(0, nullptr),
      LP_INVALID_ARGUMENT);
    ck("const neg", lp_c455_http_constant(-1, &v),
      LP_INVALID_ARGUMENT);
    const char* s = nullptr;
    for (int i = 0; i < 20; i++) {
      ck("str rc", lp_c455_http_string(i, &s), LP_OK);
      ck("str nonempty", s && s[0] ? 1 : 0, 1); }
    ck("str bad", lp_c455_http_string(20, &s),
      LP_INVALID_ARGUMENT);
    lp_c455_http_string(0, &s);
    cks("param name", s, "maxResponseBytes");
    lp_c455_http_string(6, &s);
    cks("reader name", s, "readBoundedBytes");
    lp_c455_http_string(19, &s);
    cks("harness name", s, "http_response_cap_harness"); }
  /* effectiveResponseCapCapsErrorsAt64KiB, exact */
  { ck("cap 200 default",
       effectiveResponseCap(200, kDefaultMaxResponseBytes),
       16 * 1024 * 1024);
    ck("cap 404", effectiveResponseCap(404,
       kDefaultMaxResponseBytes), 64 * 1024);
    ck("cap 500", effectiveResponseCap(500,
       kDefaultMaxResponseBytes), 64 * 1024);
    ck("cap 500 small caller", effectiveResponseCap(500, 1024),
       1024);
    ck("cap 399 not error", effectiveResponseCap(399, 999999),
       999999);
    ck("cap 400 boundary", effectiveResponseCap(400, 999999),
       65536);
    ck("cap 302 redirect", effectiveResponseCap(302, 999999),
       999999);
    ck("cap zero caller", effectiveResponseCap(500, 0), 0);
    cks("cap negative throws", throwsMsg([] {
          effectiveResponseCap(200, -1); }),
        "maxResponseBytes must be non-negative: -1");
    int32_t cap = -1;
    ck("abi cap rc", lp_c455_effective_cap(500, 16777216, &cap),
       LP_OK);
    ck("abi cap val", cap, 65536);
    ck("abi cap neg", lp_c455_effective_cap(200, -1, &cap),
       LP_INVALID_ARGUMENT);
    ck("abi cap null", lp_c455_effective_cap(200, 1, nullptr),
       LP_INVALID_ARGUMENT); }
  /* Domain caps at PR #113 call sites */
  { const int32_t want[] = {16777216,1048576,8388608,1048576,
      16777216,1048576,1048576,1048576,33554432,33554432,
      33554432,4194304,16777216};
    for (int d = 0; d < 13; d++) {
      ck("domain cap hdr", domainCap((Domain)d), want[d]);
      int32_t cap = -1;
      ck("domain cap abi rc", lp_c455_domain_cap(d, 4194304, &cap),
         LP_OK);
      ck("domain cap abi", cap, want[d]); }
    ck("sound custom forwards",
       domainCap(Domain::Sound, 32 * 1024), 32 * 1024);
    int32_t cap;
    ck("domain bad", lp_c455_domain_cap(14, 1, &cap),
       LP_INVALID_ARGUMENT);
    ck("domain neg", lp_c455_domain_cap(-1, 1, &cap),
       LP_INVALID_ARGUMENT); }
  /* Initial capacity: no spoofed pre-allocation */
  { ck("init declared small", initialCapacity(1000, 65536), 1000);
    ck("init declared capped", initialCapacity(100000000, 65536),
       65536);
    ck("init declared 65536", initialCapacity(65536, 999999),
       65536);
    ck("init unknown", initialCapacity(-1, 65536), 8192);
    ck("init unknown small cap", initialCapacity(-1, 100), 100);
    ck("init zero declared", initialCapacity(0, 65536), 8192);
    ck("init zero cap", initialCapacity(-1, 0), 0);
    int32_t c = -1;
    ck("abi init rc", lp_c455_initial_capacity(-1, 65536, &c),
       LP_OK);
    ck("abi init val", c, 8192);
    ck("abi init neg", lp_c455_initial_capacity(-1, -1, &c),
       LP_INVALID_ARGUMENT); }
  /* readBoundedBytesRejectsDeclaredLengthAndStreaming */
  { std::istringstream big(std::string(128 * 1024, 'a'));
    cks("declared 100MiB rejected", throwsMsg([&] {
          readBoundedBytes(big, 100LL * 1024 * 1024, 64 * 1024); }),
        "HTTP response body length 104857600 exceeds "
        "limit of 65536 bytes");
    ck("declared rejected unread", (long long)big.tellg(), 0);
    CountingBuf buf(1024 * 1024);
    std::istream counting(&buf);
    cks("streaming overflow", throwsMsg([&] {
          readBoundedBytes(counting, -1, 64 * 1024); }),
        "HTTP response body exceeded limit of 65536 bytes");
    ck("streaming aborts early",
       buf.totalRead <= 64 * 1024 + 8 * 1024 ? 1 : 0, 1);
    std::string exact(16 * 1024, '\0');
    for (size_t i = 0; i < exact.size(); i++)
      exact[i] = (char)(i % 251);
    std::istringstream exactIn(exact);
    auto got = readBoundedBytes(exactIn, (int64_t)exact.size(),
                                (int32_t)exact.size());
    ck("exact boundary size", (long long)got.size(), 16 * 1024);
    ck("exact boundary bytes",
       std::string(got.begin(), got.end()) == exact ? 1 : 0, 1);
    std::istringstream spoof(std::string(16 * 1024 + 1, 'b'));
    cks("spoofed small declared", throwsMsg([&] {
          readBoundedBytes(spoof, 1024, 16 * 1024); }),
        "HTTP response body exceeded limit of 16384 bytes");
    std::istringstream empty("");
    ck("empty ok", (long long)readBoundedBytes(empty, -1, 0).size(),
       0);
    std::istringstream one("x");
    cks("zero cap one byte", throwsMsg([&] {
          readBoundedBytes(one, -1, 0); }),
        "HTTP response body exceeded limit of 0 bytes");
    std::istringstream neg("");
    cks("negative maxBytes", throwsMsg([&] {
          readBoundedBytes(neg, -1, -5); }),
        "maxBytes must be non-negative: -5");
    /* ABI verdict model of the same reader */
    auto verdict = [](int64_t d, int64_t a, int32_t m,
                      int64_t* read) {
      int32_t v = -99;
      if (lp_c455_read_verdict(d, a, m, &v, read) != LP_OK)
        return -99;
      return (int)v; };
    int64_t read = -1;
    ck("verdict declared", verdict(104857600, 131072, 65536, &read), 1);
    ck("verdict declared unread", read, 0);
    ck("verdict streaming", verdict(-1, 1048576, 65536, &read), 2);
    ck("verdict streaming read", read, 73728);
    ck("verdict exact", verdict(16384, 16384, 16384, &read), 0);
    ck("verdict exact read", read, 16384);
    ck("verdict spoof", verdict(1024, 16385, 16384, &read), 2);
    ck("verdict spoof read", read, 16385);
    ck("verdict neg cap", verdict(-1, 0, -1, &read), -99); }
  /* UrlConnection/OkHttp 200+500 cap vectors (40KiB body) */
  { std::string payload(40 * 1024, 'A');
    std::istringstream ok(payload);
    ck("40KiB within 40KiB cap",
       (long long)readBoundedBytes(ok, 40 * 1024, 40 * 1024).size(),
       40 * 1024);
    std::istringstream fixed(payload);
    cks("40KiB fixed over 32KiB cap", throwsMsg([&] {
          readBoundedBytes(fixed, 40 * 1024, 32 * 1024); }),
        "HTTP response body length 40960 exceeds limit "
        "of 32768 bytes");
    std::istringstream chunked(payload);
    cks("40KiB chunked over 32KiB cap", throwsMsg([&] {
          readBoundedBytes(chunked, -1, 32 * 1024); }),
        "HTTP response body exceeded limit of 32768 bytes");
    std::string errBig(80 * 1024, 'E');
    int32_t errCap = effectiveResponseCap(
        500, kDefaultMaxResponseBytes);
    std::istringstream err(errBig);
    cks("500 80KiB over 64KiB error cap", throwsMsg([&] {
          readBoundedBytes(err, 80 * 1024, errCap); }),
        "HTTP response body length 81920 exceeds limit "
        "of 65536 bytes");
    std::istringstream smallErr("server error");
    auto small = readBoundedBytes(smallErr, 12, errCap);
    cks("500 small body served",
        std::string(small.begin(), small.end()), "server error");
    /* Upfront declared check: HEAD exempt (UrlConnection) */
    cks("declared upfront", throwsMsg([] {
          checkDeclaredLength(false, 100000, 32768); }),
        "HTTP response body length 100000 exceeds limit "
        "of 32768 bytes");
    ck("declared HEAD exempt", throwsMsg([] {
         checkDeclaredLength(true, 100000, 32768); }).empty()
         ? 1 : 0, 1);
    ck("declared equal ok", throwsMsg([] {
         checkDeclaredLength(false, 32768, 32768); }).empty()
         ? 1 : 0, 1); }
  /* Raw socket: body kind precedence + fixed length */
  { ck("kind HEAD empty", (int)bodyKind(true, 200, true, true), 0);
    ck("kind 204 empty", (int)bodyKind(false, 204, true, true), 0);
    ck("kind 304 empty", (int)bodyKind(false, 304, false, true), 0);
    ck("kind chunked beats CL",
       (int)bodyKind(false, 200, true, true), 1);
    ck("kind fixed", (int)bodyKind(false, 200, false, true), 2);
    ck("kind close", (int)bodyKind(false, 200, false, false), 3);
    int32_t kind = -1;
    ck("abi kind rc", lp_c455_body_kind(0, 200, 1, 1, &kind), LP_OK);
    ck("abi kind val", kind, 1);
    ck("abi kind null", lp_c455_body_kind(0, 200, 1, 1, nullptr),
       LP_INVALID_ARGUMENT);
    std::istringstream fixed(std::string(100000, 'x'));
    cks("raw CL 100000 over cap", throwsMsg([&] {
          readBoundedFixedLength(fixed, 100000, 32 * 1024); }),
        "HTTP response body length 100000 exceeds limit "
        "of 32768 bytes");
    std::istringstream trunc("hello");
    ck("fixed truncated EOF returns partial",
       (long long)readBoundedFixedLength(trunc, 100, 1024).size(), 5);
    std::istringstream never("hello world");
    auto five = readBoundedFixedLength(never, 5, 1024);
    cks("fixed reads only declared",
        std::string(five.begin(), five.end()), "hello");
    std::istringstream zero("hello");
    ck("fixed zero empty",
       (long long)readBoundedFixedLength(zero, 0, 1024).size(), 0); }
  /* Content-Length parsing */
  { auto cl = [](const char* h, int64_t* v) {
      int32_t e = -99;
      if (lp_c455_content_length(h, v, &e) != LP_OK) return -99;
      return (int)e; };
    int64_t v = -1;
    ck("cl ok", cl("100000", &v), 0); ck("cl val", v, 100000);
    ck("cl trimmed", cl(" 42 ", &v), 0); ck("cl trim val", v, 42);
    ck("cl plus", cl("+42", &v), 0); ck("cl plus val", v, 42);
    ck("cl malformed", cl("abc", &v), 1);
    ck("cl empty malformed", cl("", &v), 1);
    ck("cl overflow malformed",
       cl("99999999999999999999", &v), 1);
    ck("cl negative", cl("-5", &v), 2); ck("cl neg val", v, -5);
    ck("cl null", lp_c455_content_length(nullptr, &v,
       (int32_t*)&v), LP_INVALID_ARGUMENT); }
  /* Chunked body: valid, over cap, bad sizes, trailers */
  { std::istringstream valid("5\r\nhello\r\n0\r\n\r\n");
    auto body = readChunkedBody(valid, 1024);
    cks("chunked hello", std::string(body.begin(), body.end()),
        "hello");
    std::string bigChunk = "5000\r\n" +
        std::string(20 * 1024, 'B') + "\r\n0\r\n\r\n";
    std::istringstream big(bigChunk);
    cks("chunked 20KiB over 16KiB", throwsMsg([&] {
          readChunkedBody(big, 16 * 1024); }),
        "Chunked HTTP response exceeded limit of 16384 bytes");
    std::istringstream neg("-10\r\n0\r\n\r\n");
    cks("chunked negative size", throwsMsg([&] {
          readChunkedBody(neg, 64 * 1024); }),
        "Invalid HTTP chunk size: '-10'");
    std::istringstream over("FFFFFFFFFFFFFFFF\r\n0\r\n\r\n");
    cks("chunked overflow size", throwsMsg([&] {
          readChunkedBody(over, 64 * 1024); }),
        "Invalid or overflowed HTTP chunk size: "
        "'FFFFFFFFFFFFFFFF'");
    std::istringstream ext("5;foo=bar\r\nhello\r\n0\r\n\r\n");
    auto extBody = readChunkedBody(ext, 1024);
    cks("chunked extension dropped",
        std::string(extBody.begin(), extBody.end()), "hello");
    std::istringstream trailer(
        "5\r\nhello\r\n0\r\nX-T: 1\r\n\r\n");
    ck("chunked trailer ok",
       (long long)readChunkedBody(trailer, 1024).size(), 5);
    std::string giantTrailer = "5\r\nhello\r\n0\r\nX-T: " +
        std::string(70 * 1024, 'A') + "\r\n\r\n";
    std::istringstream gt(giantTrailer);
    cks("chunked trailer over 64KiB", throwsMsg([&] {
          readChunkedBody(gt, 1024); }),
        "HTTP response header exceeded limit of 65536 bytes");
    std::istringstream eofMid("5\r\nhel");
    cks("chunked EOF mid-chunk", throwsMsg([&] {
          readChunkedBody(eofMid, 1024); }),
        "Unexpected EOF while reading HTTP chunk");
    std::istringstream twoChunks(
        "3\r\nabc\r\n2\r\nde\r\n0\r\n\r\n");
    auto two = readChunkedBody(twoChunks, 5);
    cks("chunked exact total cap",
        std::string(two.begin(), two.end()), "abcde");
    std::istringstream twoOver(
        "3\r\nabc\r\n3\r\ndef\r\n0\r\n\r\n");
    cks("chunked cumulative over cap", throwsMsg([&] {
          readChunkedBody(twoOver, 5); }),
        "Chunked HTTP response exceeded limit of 5 bytes");
    /* Chunk-size parser matrix */
    auto cs = [](const char* l, int64_t* v) {
      int32_t e = -99;
      if (lp_c455_chunk_size(l, v, &e) != LP_OK) return -99;
      return (int)e; };
    int64_t v = -1;
    ck("cs hex", cs("a", &v), 0); ck("cs hex val", v, 10);
    ck("cs upper hex", cs("FF", &v), 0); ck("cs upper val", v, 255);
    ck("cs extension", cs("5;ext", &v), 0); ck("cs ext val", v, 5);
    ck("cs empty invalid", cs("", &v), 1);
    ck("cs plus invalid", cs("+5", &v), 1);
    ck("cs minus invalid", cs("-5", &v), 1);
    ck("cs nonhex overflowed", cs("xyz", &v), 2);
    ck("cs overflow", cs("FFFFFFFFFFFFFFFF", &v), 2);
    ck("cs int64 max", cs("7FFFFFFFFFFFFFFF", &v), 0);
    ck("cs int64 max val", v, INT64_MAX); }
  /* Header budget: status line + headers share 64 KiB */
  { std::istringstream head(
        "HTTP/1.1 200 OK\r\nContent-Length: 0\r\n\r\n");
    int32_t remaining = kMaxHeaderBytes;
    auto status = readAsciiLine(head, remaining);
    ck("status line present", status ? 1 : 0, 1);
    cks("status line text", status->first, "HTTP/1.1 200 OK");
    ck("status line bytes", status->second, 17);
    remaining -= status->second;
    auto cl = readAsciiLine(head, remaining);
    cks("header line text", cl->first, "Content-Length: 0");
    remaining -= cl->second;
    auto blank = readAsciiLine(head, remaining);
    ck("blank line empty", blank->first.empty() ? 1 : 0, 1);
    ck("blank line bytes", blank->second, 2);
    std::string giant = "HTTP/1.1 200 OK\r\nX-Giant: " +
        std::string(70 * 1024, 'A') + "\r\n\r\n";
    std::istringstream giantIn(giant);
    auto first = readAsciiLine(giantIn, kMaxHeaderBytes);
    int32_t rem2 = kMaxHeaderBytes - first->second;
    cks("giant header over budget", throwsMsg([&] {
          readAsciiLine(giantIn, rem2); }),
        "HTTP response header exceeded limit of 65536 bytes");
    std::istringstream eofEmpty("");
    ck("line EOF null", readAsciiLine(eofEmpty, 100) ? 1 : 0, 0);
    std::istringstream partial("abc");
    auto part = readAsciiLine(partial, 100);
    cks("line partial EOF", part->first, "abc");
    ck("line partial bytes", part->second, 3);
    int32_t ok = -1;
    ck("abi header ok rc", lp_c455_header_line_ok(65536, 65536, &ok),
       LP_OK);
    ck("abi header at budget", ok, 1);
    lp_c455_header_line_ok(65537, 65536, &ok);
    ck("abi header over budget", ok, 0);
    ck("abi header neg", lp_c455_header_line_ok(-1, 1, &ok),
       LP_INVALID_ARGUMENT); }
  /* CachingHttp: forward + cache-hit guard */
  { ck("cached within", throwsMsg([] {
         checkCachedSize(1024, 2048); }).empty() ? 1 : 0, 1);
    ck("cached equal serves", throwsMsg([] {
         checkCachedSize(1024, 1024); }).empty() ? 1 : 0, 1);
    cks("cached over caller cap", throwsMsg([] {
          checkCachedSize(1024, 512); }),
        "Cached HTTP response body (1024 bytes) exceeds "
        "limit of 512 bytes");
    int32_t ok = -1;
    lp_c455_cached_ok(1024, 512, &ok);
    ck("abi cached over", ok, 0);
    lp_c455_cached_ok(1024, 2048, &ok);
    ck("abi cached within", ok, 1);
    ck("abi cached neg", lp_c455_cached_ok(-1, 512, &ok),
       LP_INVALID_ARGUMENT); }
  /* SoundFetcher streaming rejection at 32 KiB cap */
  { CountingBuf buf(512 * 1024);
    std::istream sound(&buf);
    cks("sound stream over maxBytesPerSound", throwsMsg([&] {
          readBoundedBytes(sound, -1,
                           domainCap(Domain::Sound, 32 * 1024)); }),
        "HTTP response body exceeded limit of 32768 bytes");
    ck("sound aborts early",
       buf.totalRead <= 32 * 1024 + 8 * 1024 ? 1 : 0, 1); }
  /* Dispatch: forwarding routes, defaults, unknown */
  { ck("dispatch GET", (int)dispatchMethod("GET", false), 0);
    ck("dispatch post lower", (int)dispatchMethod("post", false), 1);
    ck("dispatch PUT", (int)dispatchMethod("PUT", false), 2);
    ck("dispatch DELETE", (int)dispatchMethod("DELETE", false), 3);
    ck("dispatch PATCH default unsupported",
       (int)dispatchMethod("PATCH", false), 5);
    ck("dispatch PATCH caching delegates",
       (int)dispatchMethod("PATCH", true), 4);
    int32_t d = -1;
    ck("abi dispatch rc", lp_c455_dispatch("patch", 1, &d), LP_OK);
    ck("abi dispatch val", d, 4);
    ck("abi dispatch null", lp_c455_dispatch(nullptr, 0, &d),
       LP_INVALID_ARGUMENT); }
  /* Plan matrix */
  { auto plan = [](int a,int b,int c,int d,int e,int f,int g,
                   int h) {
      int32_t ok = -1;
      if (lp_c455_http_plan(a,b,c,d,e,f,g,h,&ok) != LP_OK)
        return -99;
      return (int)ok; };
    ck("plan ok", plan(1,1,1,1,1,1,1,1), 1);
    ck("plan no param", plan(0,1,1,1,1,1,1,1), 0);
    ck("plan no error cap", plan(1,0,1,1,1,1,1,1), 0);
    ck("plan unbounded read", plan(1,1,0,1,1,1,1,1), 0);
    ck("plan cache unguarded", plan(1,1,1,0,1,1,1,1), 0);
    ck("plan no domain caps", plan(1,1,1,1,0,1,1,1), 0);
    ck("plan raw unhardened", plan(1,1,1,1,1,0,1,1), 0);
    ck("plan fakes drop cap", plan(1,1,1,1,1,1,0,1), 0);
    ck("plan unbounded remains", plan(1,1,1,1,1,1,1,0), 0);
    ck("plan null", lp_c455_http_plan(1,1,1,1,1,1,1,1,nullptr),
       LP_INVALID_ARGUMENT); }
  /* Linux audit pinned against real files */
  { std::string hdr = slurp(
      "include/linkpoint_linux/HttpResponseCap.h");
    ck("header exists", hdr.empty() ? 0 : 1, 1);
    ck("header qt-free", has(hdr, "#include <Q"), 0);
    ck("header default cap", has(hdr, "16 * 1024 * 1024"), 1);
    ck("header error cap", has(hdr, "kMaxErrorResponseBytes"), 1);
    std::string cm = slurp("CMakeLists.txt");
    ck("cmake harness", has(cm, "http_response_cap_harness"), 1);
    ck("cmake header in app",
       has(cm, "include/linkpoint_linux/HttpResponseCap.h"), 1);
    std::string doc = slurp(
      "docs/C455-HTTP-RESPONSE-CAP-PARAMETERS.md");
    ck("doc exists", doc.empty() ? 0 : 1, 1);
    ck("doc merge sha", has(doc, "39c53bfd"), 1);
    ck("doc head sha", has(doc, "052ce1a2"), 1);
    std::string main_cpp = slurp("src/main.cpp");
    ck("no http wiring in main",
       has(main_cpp, "QNetworkAccessManager"), 0);
    std::string base_h = slurp("include/linkpoint_base.h");
    ck("abi declared", has(base_h, "lp_c455_effective_cap"), 1); }

  /* c627 bounded collector forwarding (Apple 49b22629) */
  { ck("c627 cycle", kCycle627, 627);
    ck("c627 decisions", kDecisions627, 5);
    cks("c627 origin", kOriginSha627,
        "49b226295afbbf27100fc0f1e0300a4e8a1af64a");
    HandlerSet none;
    ck("c627 redirect default allow",
       (int)forwardDecision(CollectorEvent::Redirect, none).route, 3);
    ck("c627 challenge default perform",
       (int)forwardDecision(CollectorEvent::Challenge, none).route, 4);
    ck("c627 needstream default nil",
       (int)forwardDecision(CollectorEvent::NeedBodyStream, none).route, 5);
    ck("c627 progress drop",
       (int)forwardDecision(CollectorEvent::SendProgress, none).route, 6);
    ck("c627 metrics drop",
       (int)forwardDecision(CollectorEvent::Metrics, none).route, 6);
    ck("c627 complete drop",
       (int)forwardDecision(CollectorEvent::Complete, none).route, 6);
    HandlerSet presentOnly; presentOnly.taskPresent = true;
    presentOnly.sessionTaskPresent = true;
    presentOnly.sessionPresent = true;
    ck("c627 presence is not implements",
       (int)forwardDecision(CollectorEvent::Redirect, presentOnly).route, 3);
    ck("c627 present-only challenge default",
       (int)forwardDecision(CollectorEvent::Challenge, presentOnly).route, 4);
    HandlerSet sess; sess.sessionPresent = true;
    sess.sessionImplements = true;
    ck("c627 challenge session last",
       (int)forwardDecision(CollectorEvent::Challenge, sess).route, 2);
    ck("c627 session does not take redirect",
       (int)forwardDecision(CollectorEvent::Redirect, sess).route, 3);
    HandlerSet st; st.sessionTaskPresent = true;
    st.sessionTaskImplements = true;
    ck("c627 redirect session-task",
       (int)forwardDecision(CollectorEvent::Redirect, st).route, 1);
    HandlerSet both = st; both.taskPresent = true;
    both.taskImplements = true;
    ck("c627 redirect task first",
       (int)forwardDecision(CollectorEvent::Redirect, both).route, 0);
    auto comp = forwardDecision(CollectorEvent::Complete, both);
    ck("c627 complete both route", (int)comp.route, 7);
    ck("c627 complete both flags",
       comp.toTask && comp.toSessionTask && !comp.toSession, 1);
    HandlerSet taskNoImpl = both; taskNoImpl.taskImplements = false;
    ck("c627 complete falls to session-task",
       (int)forwardDecision(CollectorEvent::Complete, taskNoImpl).route, 1);
    BoundedCollector c(10);
    ck("c627 start", c.start(), 1);
    ck("c627 restart refused", c.start(), 0);
    ck("c627 retained after start", c.retained(), 1);
    ck("c627 headers exact declared",
       (int)c.onHeaders(200, 10), 0);
    ck("c627 limit", c.limit(), 10);
    ck("c627 data exact cap", (int)c.onData(10), 0);
    ck("c627 appended exact", (long long)c.appended(), 10);
    ck("c627 complete success",
       c.complete(CollectorError::None, false), 1);
    ck("c627 outcome success", (int)c.outcome(), 1);
    ck("c627 retained released", c.retained(), 0);
    ck("c627 second complete no finish",
       c.complete(CollectorError::Other, false), 0);
    ck("c627 finish once", c.finishCount(), 1);
    BoundedCollector over(10); over.start();
    ck("c627 declared over cancels headers",
       (int)over.onHeaders(200, 11), 1);
    ck("c627 declared outcome", (int)over.outcome(), 2);
    ck("c627 retained after early reject", over.retained(), 1);
    ck("c627 data after reject ignored", (int)over.onData(1), 3);
    ck("c627 nothing appended on reject",
       (long long)over.appended(), 0);
    ck("c627 complete after reject no refinish",
       over.complete(CollectorError::Cancelled, false), 0);
    ck("c627 reject outcome kept", (int)over.outcome(), 2);
    ck("c627 retained released at complete", over.retained(), 0);
    BoundedCollector streamed(10); streamed.start();
    streamed.onHeaders(200, -1);
    ck("c627 streamed part", (int)streamed.onData(6), 0);
    ck("c627 streamed over cancels", (int)streamed.onData(5), 1);
    ck("c627 offending chunk not appended",
       (long long)streamed.appended(), 6);
    ck("c627 streamed outcome", (int)streamed.outcome(), 3);
    BoundedCollector err(100000); err.start();
    err.onHeaders(500, 60000);
    ck("c627 error status effective cap", err.limit(), 65536);
    BoundedCollector neg(10); neg.start(); neg.onHeaders(200, -1);
    ck("c627 negative chunk invalid", (int)neg.onData(-1), 2);
    ck("c627 invalid outcome", (int)neg.outcome(), 4);
    BoundedCollector pre(10); pre.start();
    ck("c627 data before headers over zero limit",
       (int)pre.onData(1), 1);
    BoundedCollector cancel(10); cancel.start();
    cancel.onHeaders(200, -1); cancel.markCallerCancelled();
    ck("c627 caller cancel completes",
       cancel.complete(CollectorError::Cancelled, false), 1);
    ck("c627 caller cancel outcome", (int)cancel.outcome(), 5);
    BoundedCollector notCancel(10); notCancel.start();
    notCancel.onHeaders(200, -1);
    notCancel.complete(CollectorError::Cancelled, false);
    ck("c627 transport cancel not caller outcome",
       (int)notCancel.outcome(), 6);
    BoundedCollector noResp(10); noResp.start();
    noResp.complete(CollectorError::None, false);
    ck("c627 success without response bad",
       (int)noResp.outcome(), 7);
    BoundedCollector fallback(10); fallback.start();
    fallback.complete(CollectorError::None, true);
    ck("c627 fallback response success",
       (int)fallback.outcome(), 1);
    bool threw = false;
    try { BoundedCollector bad(-1); } catch (...) { threw = true; }
    ck("c627 negative cap refused", threw, 1);
    ck("c627 boundedCollector627Ok", boundedCollector627Ok(), 1);
    ck("c627 planOk",
       planOk627(1,1,1,1,1,1,1,1,1,1), 1);
    int64_t v = 0;
    ck("c627 abi constant",
       lp_c627_boundedcollector_constant(1, &v) == LP_OK && v == 627, 1);
    const char* st2 = nullptr;
    ck("c627 abi string",
       lp_c627_boundedcollector_string(2, &st2) == LP_OK &&
       std::string(st2).find("C627") != std::string::npos, 1);
    int32_t dv = 0;
    for (int i = 0; i < 4; i++)
      ck("c627 abi decision",
         lp_c627_boundedcollector_decision(i, &dv) == LP_OK && dv == 1, 1);
    ck("c627 abi bad",
       lp_c627_boundedcollector_decision(99, &dv) != LP_OK, 1); }

  /* c629 finish before cancel (Apple a1a0b974) */
  { ck("c629 cycle", kCycle629, 629);
    ck("c629 decisions", kDecisions629, 5);
    cks("c629 origin", kOriginSha629,
        "a1a0b9748387b4215bf330e69357175bcbfc4678");
    ck("c629 watchdog poll ms", kWatchdogPollMs629, 25);
    for (int s = 0; s < 3; s++) {
      auto site = (RejectionSite)s;
      ck("c629 step0 finish", (int)rejectionStep(site, 0), 0);
      ck("c629 step1 cancel", (int)rejectionStep(site, 1), 1);
      ck("c629 step2 ignore cancelled",
         (int)rejectionStep(site, 2), 2);
      ck("c629 finishBeforeCancel", finishBeforeCancel(site), 1);
    }
    ck("c629 step beyond stays ignore",
       (int)rejectionStep(RejectionSite::Watchdog, 9), 2);
    /* identity-only declared length */
    ck("c629 gzip expected ignored",
       (long long)declaredLength629(100, std::nullopt,
                                    std::string("gzip")), -1);
    ck("c629 gzip header ignored",
       (long long)declaredLength629(-1, std::string("100"),
                                    std::string("gzip")), -1);
    ck("c629 br ignored",
       (long long)declaredLength629(100, std::string("100"),
                                    std::string("br")), -1);
    ck("c629 identity expected",
       (long long)declaredLength629(100, std::string("42"),
                                    std::string("identity")), 100);
    ck("c629 identity case/space header fallback",
       (long long)declaredLength629(-1, std::string("42"),
                                    std::string(" Identity ")), 42);
    ck("c629 absent encoding header fallback",
       (long long)declaredLength629(-1, std::string("42"),
                                    std::nullopt), 42);
    ck("c629 empty encoding header fallback",
       (long long)declaredLength629(-1, std::string("42"),
                                    std::string("  ")), 42);
    ck("c629 no length anywhere",
       (long long)declaredLength629(-1, std::nullopt,
                                    std::nullopt), -1);
    ck("c629 malformed header unknown",
       (long long)declaredLength629(-1, std::string("x"),
                                    std::nullopt), -1);
    ck("c629 negative header unknown",
       (long long)declaredLength629(-1, std::string("-5"),
                                    std::nullopt), -1);
    ck("c629 zero identity declared",
       (long long)declaredLength629(0, std::nullopt,
                                    std::nullopt), 0);
    /* watchdog belt */
    ck("c629 watchdog no snapshot keeps polling",
       (int)watchdogDecision629(false, false, false, 200,
                                999, 10), 0);
    ck("c629 watchdog snapshot over rejects",
       (int)watchdogDecision629(false, false, true, 200,
                                11, 10), 3);
    ck("c629 watchdog snapshot in-cap keeps polling",
       (int)watchdogDecision629(false, false, true, 200,
                                10, 10), 0);
    ck("c629 watchdog error status 64k cap",
       (int)watchdogDecision629(false, false, true, 500,
                                70000, 100000), 3);
    ck("c629 watchdog delegate ran stops",
       (int)watchdogDecision629(true, false, true, 200,
                                999, 10), 1);
    ck("c629 watchdog finished stops",
       (int)watchdogDecision629(false, true, true, 200,
                                999, 10), 2);
    ck("c629 mock async legal", mockHeadersAsync629(false, true), 1);
    ck("c629 mock sync illegal", mockHeadersAsync629(true, true), 0);
    /* cap outcome survives the cancelled completion */
    BoundedCollector c(10); c.start();
    ck("c629 declared reject finishes first",
       (int)c.onHeaders(200, 11), 1);
    ck("c629 outcome is cap not cancel", (int)c.outcome(), 2);
    ck("c629 cancelled completion ignored",
       c.complete(CollectorError::Cancelled, false), 0);
    ck("c629 outcome kept after cancel", (int)c.outcome(), 2);
    ck("c629 finish once", c.finishCount(), 1);
    BoundedCollector streamed(10); streamed.start();
    streamed.onHeaders(200, -1); streamed.onData(6);
    ck("c629 streamed reject", (int)streamed.onData(5), 1);
    ck("c629 streamed outcome cap", (int)streamed.outcome(), 3);
    ck("c629 streamed cancel ignored",
       streamed.complete(CollectorError::Cancelled, false), 0);
    ck("c629 streamed outcome kept", (int)streamed.outcome(), 3);
    ck("c629 boundedCollector629Ok", boundedCollector629Ok(), 1);
    ck("c629 planOk", planOk629(1,1,1,1,1,1,1,1,1,1), 1);
    ck("c629 plan missing leg", planOk629(1,1,1,1,0,1,1,1,1,1), 0);
    int64_t v = 0;
    ck("c629 abi constant",
       lp_c629_finishbeforecancel_constant(1, &v) == LP_OK &&
       v == 629, 1);
    const char* st2 = nullptr;
    ck("c629 abi string",
       lp_c629_finishbeforecancel_string(2, &st2) == LP_OK &&
       std::string(st2).find("C629") != std::string::npos, 1);
    int32_t dv = 0;
    for (int i = 0; i < 4; i++)
      ck("c629 abi decision",
         lp_c629_finishbeforecancel_decision(i, &dv) == LP_OK &&
         dv == 1, 1);
    ck("c629 abi bad",
       lp_c629_finishbeforecancel_decision(99, &dv) != LP_OK, 1);
    std::string doc = slurp(
      "docs/C629-CAP-ERROR-FINISH-BEFORE-CANCEL-PARAMETERS.md");
    ck("c629 doc exists", doc.empty() ? 0 : 1, 1);
    ck("c629 doc origin", has(doc, "a1a0b974"), 1); }
  std::printf("http_response_cap_harness: %d checks, "
              "%d failures\n", checks, failures);
  return failures ? 1 : 0;
}
