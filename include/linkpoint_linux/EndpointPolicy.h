/* EndpointPolicy.h — mirror cycle 469 (Linux).
 *
 * Android PR #296 (merge 1cf86c09, head f6462b52)
 * hardened transport SSRF, login redirects and HTTPS:
 * a new core EndpointPolicy (PUBLIC_ONLY default /
 * ALLOW_LOCAL opt-in / dynamic), pinning-DNS + manual
 * bounded redirects in both HTTP transports, login
 * next_url + get_grid_info <login> redirect validation,
 * capability-URL filtering, UDP circuit address
 * validation, https grid URLs, splash https-only +
 * mixed-content-never, and cleartext off in the
 * manifest/network-security-config.
 *
 * Linux has no HTTP surface in src/ yet (main /
 * LoginDialog / SessionController; sole URL is the
 * OpenSim login default http://127.0.0.1:9000/, which
 * stays valid as exact loopback), so the exact policy
 * logic lands here Qt-free for the future Qt6
 * QNetworkAccessManager wiring to consume
 * (D-C469-1..6 in
 * docs/C469-ENDPOINT-POLICY-PARAMETERS.md). DNS is an
 * injected resolver: this header never resolves, never
 * opens a socket. Credits cycle-455 HttpResponseCap.h
 * (byte caps unchanged, not duplicated). */
#ifndef LINKPOINT_LINUX_ENDPOINT_POLICY_H
#define LINKPOINT_LINUX_ENDPOINT_POLICY_H

#include <algorithm>
#include <array>
#include <cctype>
#include <cstdint>
#include <functional>
#include <map>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace linkpoint {
namespace endpoint {

inline constexpr const char* kMergeSha =
    "1cf86c091fa79ee770cbce799b2a791463962d47";
inline constexpr const char* kHeadSha =
    "f6462b525372f51b88f9f5df0b00e3f950d13224";
inline constexpr int32_t kFiles = 71;
inline constexpr int32_t kAdditions = 1665;
inline constexpr int32_t kDeletions = 371;
/* Both transports: manual redirects, same bounds. */
inline constexpr int32_t kMaxRedirects = 5;
inline constexpr std::array<int32_t, 5> kRedirectStatuses{
    301, 302, 303, 307, 308};
/* LoginClient.login: repeat(4) indeterminate hops. */
inline constexpr int32_t kLoginRedirectHops = 4;
/* Manifest / network-security-config (release). */
inline constexpr bool kCleartextPermitted = false;
/* Debug config cleartext exceptions, exact (Android
 * emulator host 10.0.2.2 included; D-C469-5). */
inline constexpr std::array<const char*, 3>
    kDebugCleartextDomains{"127.0.0.1", "localhost",
                           "10.0.2.2"};
/* GridSplashPanel WebView: MIXED_CONTENT_NEVER_ALLOW. */
inline constexpr bool kMixedContentNeverAllow = true;
/* Grid URLs after PR #296 (https upgrades exact). */
inline constexpr const char* kOsgridLoginUrl =
    "https://login.osgrid.org/";
inline constexpr const char* kOsgridSplashUrl =
    "https://www.osgrid.org/index.php/welcome";
inline constexpr const char* kOsgridGridInfoUrl =
    "https://login.osgrid.org/get_grid_info";
inline constexpr const char* kKitelyLoginUrl =
    "https://login.kitely.com/";
inline constexpr const char* kKitelyGridInfoUrl =
    "https://login.kitely.com/get_grid_info";
/* Grid.LOCAL unchanged: exact loopback http. */
inline constexpr const char* kLocalLoginUrl =
    "http://127.0.0.1:9000/";

inline std::string lower(std::string s) {
  for (char& c : s)
    c = static_cast<char>(std::tolower(
        static_cast<unsigned char>(c)));
  return s;
}
inline std::string trim(const std::string& s) {
  size_t b = 0, e = s.size();
  while (b < e && std::isspace(
             static_cast<unsigned char>(s[b]))) ++b;
  while (e > b && std::isspace(
             static_cast<unsigned char>(s[e - 1]))) --e;
  return s.substr(b, e - b);
}
inline std::string unbracket(std::string h) {
  h = trim(h);
  if (h.size() >= 2 && h.front() == '[' &&
      h.back() == ']')
    h = h.substr(1, h.size() - 2);
  return h;
}

/* Exact loopback literals only; prefix-spoofed domains
 * (127.0.0.1.attacker.example) never match. */
inline bool isLoopbackHost(const std::string& raw) {
  std::string h = lower(unbracket(raw));
  return h == "localhost" || h == "127.0.0.1" ||
         h == "::1" || h == "0:0:0:0:0:0:0:1" ||
         h == "10.0.2.2";
}
inline bool isIpv4MappedIpv6Literal(
    const std::string& raw) {
  std::string h = lower(unbracket(raw));
  return h.rfind("::ffff:", 0) == 0 ||
         h.rfind("0:0:0:0:0:ffff:", 0) == 0 ||
         h.rfind("0000:0000:0000:0000:0000:ffff:", 0) ==
             0;
}
inline bool isIpLiteral(const std::string& raw) {
  std::string h = unbracket(raw);
  if (h.empty()) return false;
  if (h.find(':') != std::string::npos) return true;
  int parts = 0;
  size_t pos = 0;
  while (pos <= h.size()) {
    size_t dot = h.find('.', pos);
    std::string p = h.substr(
        pos, dot == std::string::npos ? dot : dot - pos);
    if (p.empty() || p.size() > 3) return false;
    int v = 0;
    for (char c : p) {
      if (!std::isdigit(static_cast<unsigned char>(c)))
        return false;
      v = v * 10 + (c - '0');
    }
    if (v > 255) return false;
    ++parts;
    if (dot == std::string::npos) break;
    pos = dot + 1;
  }
  return parts == 4;
}

struct IpAddr {
  std::vector<uint8_t> bytes; /* 4 or 16 */
};

inline std::optional<IpAddr> parseIpv4(
    const std::string& h) {
  std::vector<uint8_t> b;
  size_t pos = 0;
  while (pos <= h.size()) {
    size_t dot = h.find('.', pos);
    std::string p = h.substr(
        pos, dot == std::string::npos ? dot : dot - pos);
    if (p.empty() || p.size() > 3) return std::nullopt;
    int v = 0;
    for (char c : p) {
      if (!std::isdigit(static_cast<unsigned char>(c)))
        return std::nullopt;
      v = v * 10 + (c - '0');
    }
    if (v > 255) return std::nullopt;
    b.push_back(static_cast<uint8_t>(v));
    if (dot == std::string::npos) break;
    pos = dot + 1;
  }
  if (b.size() != 4) return std::nullopt;
  return IpAddr{b};
}

inline std::optional<IpAddr> parseIpLiteral(
    const std::string& raw) {
  std::string h = lower(unbracket(raw));
  if (h.find(':') == std::string::npos)
    return parseIpv4(h);
  /* IPv6, with optional embedded IPv4 tail. */
  std::vector<uint16_t> head, tail;
  std::string left = h, right;
  bool compressed = false;
  size_t dc = h.find("::");
  if (dc != std::string::npos) {
    compressed = true;
    left = h.substr(0, dc);
    right = h.substr(dc + 2);
    if (right.find("::") != std::string::npos)
      return std::nullopt;
  }
  auto parseSide = [](const std::string& s,
                      std::vector<uint16_t>& out) {
    if (s.empty()) return true;
    size_t pos = 0;
    while (pos <= s.size()) {
      size_t colon = s.find(':', pos);
      std::string p = s.substr(
          pos, colon == std::string::npos ? colon
                                          : colon - pos);
      if (p.find('.') != std::string::npos) {
        auto v4 = parseIpv4(p);
        if (!v4) return false;
        out.push_back(static_cast<uint16_t>(
            (v4->bytes[0] << 8) | v4->bytes[1]));
        out.push_back(static_cast<uint16_t>(
            (v4->bytes[2] << 8) | v4->bytes[3]));
      } else {
        if (p.empty() || p.size() > 4) return false;
        int v = 0;
        for (char c : p) {
          v <<= 4;
          if (c >= '0' && c <= '9') v += c - '0';
          else if (c >= 'a' && c <= 'f') v += c - 'a' + 10;
          else return false;
        }
        out.push_back(static_cast<uint16_t>(v));
      }
      if (colon == std::string::npos) break;
      pos = colon + 1;
    }
    return true;
  };
  if (!parseSide(left, head)) return std::nullopt;
  if (compressed && !parseSide(right, tail))
    return std::nullopt;
  std::vector<uint16_t> groups;
  if (compressed) {
    if (head.size() + tail.size() > 7)
      return std::nullopt;
    groups = head;
    groups.insert(groups.end(),
                  8 - head.size() - tail.size(), 0);
    groups.insert(groups.end(), tail.begin(), tail.end());
  } else {
    if (head.size() != 8) return std::nullopt;
    groups = head;
  }
  std::vector<uint8_t> b;
  for (uint16_t g : groups) {
    b.push_back(static_cast<uint8_t>(g >> 8));
    b.push_back(static_cast<uint8_t>(g & 0xFF));
  }
  return IpAddr{b};
}

/* Non-public ranges blocked under PUBLIC_ONLY, exact:
 * v4 0/8, 10/8, 100.64/10, 127/8, 169.254/16,
 * 172.16/12, 192.168/16, 224/4, 240/4; v6 ::, ::1,
 * ::ffff:0:0/96, fc00::/7, fe80::/10, fec0::/10,
 * ff00::/8. Anything malformed is disallowed. */
inline bool isDisallowedPublicAddress(const IpAddr& a) {
  const auto& b = a.bytes;
  if (b.size() == 4) {
    int b0 = b[0], b1 = b[1];
    return b0 == 0 || b0 == 10 ||
           (b0 == 100 && (b1 & 0xC0) == 64) ||
           b0 == 127 || (b0 == 169 && b1 == 254) ||
           (b0 == 172 && b1 >= 16 && b1 <= 31) ||
           (b0 == 192 && b1 == 168) ||
           (b0 & 0xF0) == 224 || (b0 & 0xF0) == 240;
  }
  if (b.size() != 16) return true;
  bool zeroPrefix = true;
  for (int i = 0; i < 15; ++i)
    if (b[i] != 0) zeroPrefix = false;
  if (zeroPrefix && (b[15] == 0 || b[15] == 1))
    return true;
  bool mapped = true;
  for (int i = 0; i < 10; ++i)
    if (b[i] != 0) mapped = false;
  if (mapped && b[10] == 0xFF && b[11] == 0xFF)
    return true;
  int b0 = b[0], b1 = b[1];
  return (b0 & 0xFE) == 0xFC ||
         (b0 == 0xFE && (b1 & 0xC0) == 0x80) ||
         (b0 == 0xFE && (b1 & 0xC0) == 0xC0) ||
         b0 == 0xFF;
}

struct ParsedUrl {
  std::string scheme; /* lowercased http/https */
  std::string host;   /* as written, unbracketed */
  int32_t port = -1;
  std::string path;   /* may be empty */
  std::string query;  /* without '?' */
  std::string ascii;  /* trimmed original */
};

/* Strict http(s) URI: non-blank host, no userinfo,
 * port 1..65535. Host charset mirrors java.net.URI
 * getHost (underscore hosts have no host -> invalid). */
inline std::optional<ParsedUrl> parseHttpUri(
    const std::string& raw) {
  std::string s = trim(raw);
  if (s.empty()) return std::nullopt;
  size_t sep = s.find("://");
  if (sep == std::string::npos) return std::nullopt;
  ParsedUrl u;
  u.scheme = lower(s.substr(0, sep));
  if (u.scheme != "http" && u.scheme != "https")
    return std::nullopt;
  std::string rest = s.substr(sep + 3);
  size_t authEnd = rest.find_first_of("/?#");
  std::string authority = rest.substr(0, authEnd);
  if (authority.empty() ||
      authority.find('@') != std::string::npos)
    return std::nullopt;
  std::string hostport = authority;
  if (hostport.front() == '[') {
    size_t close = hostport.find(']');
    if (close == std::string::npos) return std::nullopt;
    u.host = hostport.substr(1, close - 1);
    std::string tail = hostport.substr(close + 1);
    if (!tail.empty()) {
      if (tail.front() != ':') return std::nullopt;
      hostport = ":" + tail.substr(1);
    } else {
      hostport.clear();
    }
    if (!parseIpLiteral(u.host)) return std::nullopt;
  } else {
    size_t colon = hostport.rfind(':');
    if (colon != std::string::npos) {
      u.host = hostport.substr(0, colon);
      hostport = hostport.substr(colon);
    } else {
      u.host = hostport;
      hostport.clear();
    }
    if (u.host.empty()) return std::nullopt;
    for (char c : u.host) {
      bool ok = std::isalnum(
                    static_cast<unsigned char>(c)) ||
                c == '-' || c == '.';
      if (!ok) return std::nullopt;
    }
  }
  if (!hostport.empty()) {
    std::string p = hostport.substr(1);
    if (p.empty()) return std::nullopt;
    long v = 0;
    for (char c : p) {
      if (!std::isdigit(static_cast<unsigned char>(c)))
        return std::nullopt;
      v = v * 10 + (c - '0');
      if (v > 65535) return std::nullopt;
    }
    if (v < 1) return std::nullopt;
    u.port = static_cast<int32_t>(v);
  }
  if (u.host.empty()) return std::nullopt;
  std::string tail =
      authEnd == std::string::npos ? "" : rest.substr(authEnd);
  size_t hash = tail.find('#');
  if (hash != std::string::npos) tail = tail.substr(0, hash);
  size_t q = tail.find('?');
  if (q != std::string::npos) {
    u.path = tail.substr(0, q);
    u.query = tail.substr(q + 1);
  } else {
    u.path = tail;
  }
  u.ascii = s;
  return u;
}

/* HTTPS for every non-loopback host; cleartext only
 * for exact loopback literals when allowed. */
inline std::optional<ParsedUrl> requireHttpsOrLoopback(
    const std::string& raw, bool allowLoopback = true) {
  auto u = parseHttpUri(raw);
  if (!u) return std::nullopt;
  if (u->scheme == "https") return u;
  if (allowLoopback && isLoopbackHost(u->host)) return u;
  return std::nullopt;
}

/* Syntactic explicit-local check scoping ALLOW_LOCAL
 * strictly from user-entered grid URLs. */
inline bool isExplicitLocalUrl(const std::string& raw) {
  auto u = parseHttpUri(raw);
  if (!u) return false;
  if (isLoopbackHost(u->host)) return true;
  if (!isIpLiteral(u->host)) return false;
  auto addr = parseIpLiteral(u->host);
  return addr && isDisallowedPublicAddress(*addr);
}

/* Resolver seam: returns every A/AAAA record, empty =
 * unknown host. The Qt wiring resolves via
 * QHostInfo and connects to a validated address
 * (pinning; no second unchecked lookup). */
using Resolver =
    std::function<std::vector<IpAddr>(const std::string&)>;

enum class Block : int32_t {
  None = 0,
  EmptyHost,
  NonPublicHost,
  NonPublicAddress,
  UnknownHost,
  InvalidUrl,
  EmptyLocation,
  UnsupportedScheme,
  Userinfo,
  MissingHost,
  HttpsDowngrade,
  CrossOriginPost,
  TooManyRedirects,
  UnresolvedCircuit,
};

struct Policy {
  std::function<bool()> allowLocalProvider;
  bool allowsLocal() const {
    return allowLocalProvider && allowLocalProvider();
  }
  static Policy publicOnly() {
    return Policy{[] { return false; }};
  }
  static Policy allowLocal() {
    return Policy{[] { return true; }};
  }
  /* Delegates to provider() on each check. */
  static Policy dynamic(
      std::function<Policy()> provider) {
    return Policy{[provider] {
      return provider().allowsLocal();
    }};
  }
  bool isAllowed(const IpAddr& a) const {
    return allowsLocal() ||
           !isDisallowedPublicAddress(a);
  }
  Block validateAddress(const IpAddr& a) const {
    return isAllowed(a) ? Block::None
                        : Block::NonPublicAddress;
  }
  /* Every resolved address must be permitted; caller
   * connects to a returned address (anti-rebinding). */
  Block resolveAndValidate(
      const std::string& host, const Resolver& resolve,
      std::vector<IpAddr>* out = nullptr) const {
    std::string clean = unbracket(host);
    if (trim(clean).empty()) return Block::EmptyHost;
    if (!allowsLocal() &&
        (isLoopbackHost(clean) ||
         isIpv4MappedIpv6Literal(clean)))
      return Block::NonPublicHost;
    std::vector<IpAddr> addrs;
    if (auto lit = parseIpLiteral(clean)) {
      addrs = {*lit};
    } else if (resolve) {
      addrs = resolve(clean);
    }
    if (addrs.empty()) return Block::UnknownHost;
    for (const auto& a : addrs)
      if (validateAddress(a) != Block::None)
        return Block::NonPublicAddress;
    if (out) *out = addrs;
    return Block::None;
  }
  /* allowUnresolvedHost defers DNS failure to connect
   * time; literal violations still reject at once. */
  Block validateUrl(const std::string& raw,
                    const Resolver& resolve,
                    bool allowUnresolvedHost = false,
                    ParsedUrl* out = nullptr) const {
    auto u = parseHttpUri(raw);
    if (!u) return Block::InvalidUrl;
    Block b = resolveAndValidate(u->host, resolve);
    if (b == Block::UnknownHost && allowUnresolvedHost)
      b = Block::None;
    if (b == Block::None && out) *out = *u;
    return b;
  }
  bool isUrlAllowed(const std::string& raw,
                    const Resolver& resolve) const {
    return validateUrl(raw, resolve, true) == Block::None;
  }
};

/* Relative Location resolution (URI.resolve subset:
 * absolute, scheme-relative, absolute-path,
 * relative-path merge, query-only). */
inline std::string resolveLocation(
    const ParsedUrl& base, const std::string& loc) {
  std::string origin = base.scheme + "://" +
      (base.host.find(':') != std::string::npos
           ? "[" + base.host + "]"
           : base.host) +
      (base.port > 0 ? ":" + std::to_string(base.port)
                     : "");
  if (loc.find("://") != std::string::npos) return loc;
  size_t colon = loc.find(':');
  size_t slash = loc.find('/');
  if (colon != std::string::npos &&
      (slash == std::string::npos || colon < slash))
    return loc; /* foreign scheme: validator blocks */
  if (loc.rfind("//", 0) == 0)
    return base.scheme + ":" + loc;
  if (!loc.empty() && loc.front() == '/')
    return origin + loc;
  if (!loc.empty() && loc.front() == '?')
    return origin + base.path + loc;
  std::string dir = base.path;
  size_t last = dir.rfind('/');
  dir = last == std::string::npos
            ? "/"
            : dir.substr(0, last + 1);
  return origin + dir + loc;
}

struct RedirectVerdict {
  Block block = Block::None;
  ParsedUrl next;
  /* Cycle 505 (PR #369): the validated addresses for
   * `next`, resolved exactly once inside
   * validateRedirectHop. The transport connects only
   * to these (DNS-rebinding pinning); it must never
   * re-resolve next.host at connect time. */
  std::vector<IpAddr> addresses;
};

/* One 3xx hop: http(s) only, no userinfo, no
 * https->http downgrade, no cross-host/scheme POST,
 * target resolves only to permitted addresses. */
inline RedirectVerdict validateRedirectHop(
    const Policy& policy, const std::string& method,
    const ParsedUrl& current,
    const std::string& locationHeader,
    const Resolver& resolve) {
  RedirectVerdict v;
  std::string loc = trim(locationHeader);
  if (loc.empty()) {
    v.block = Block::EmptyLocation;
    return v;
  }
  std::string resolved = resolveLocation(current, loc);
  size_t sep = resolved.find("://");
  std::string scheme = sep == std::string::npos
      ? lower(resolved.substr(0, resolved.find(':')))
      : lower(resolved.substr(0, sep));
  if (scheme != "http" && scheme != "https") {
    v.block = Block::UnsupportedScheme;
    return v;
  }
  auto next = parseHttpUri(resolved);
  if (!next) {
    /* Distinguish userinfo for the exact block. */
    std::string rest = resolved.substr(sep + 3);
    std::string auth =
        rest.substr(0, rest.find_first_of("/?#"));
    v.block = auth.find('@') != std::string::npos
                  ? Block::Userinfo
                  : Block::MissingHost;
    return v;
  }
  if (current.scheme == "https" &&
      next->scheme != "https") {
    v.block = Block::HttpsDowngrade;
    return v;
  }
  if (lower(method) == "post" &&
      (current.scheme != next->scheme ||
       lower(current.host) != lower(next->host))) {
    v.block = Block::CrossOriginPost;
    return v;
  }
  v.block = policy.resolveAndValidate(next->host, resolve,
                                      &v.addresses);
  if (v.block == Block::None) {
    v.next = *next;
  } else {
    v.addresses.clear();
  }
  return v;
}

struct RedirectPlan {
  bool isRedirect = false;
  bool tooMany = false;
  bool stripAuthCookie = false;
  bool downgradeToGet = false; /* body+type dropped */
};

/* Transport loop rules shared by both Android HTTP
 * stacks: statuses 301/302/303/307/308 with a
 * non-blank Location, max 5 hops, Authorization +
 * Cookie stripped on cross-host hops, 303 (any
 * method) and 301/302 POST become GET without body;
 * 307/308 preserve method and body. */
inline RedirectPlan redirectPlan(
    int32_t status, const std::string& method,
    const std::string& location, int32_t redirectsSoFar,
    const std::string& currentHost,
    const std::string& nextHost) {
  RedirectPlan p;
  bool statusOk = std::find(kRedirectStatuses.begin(),
                            kRedirectStatuses.end(),
                            status) !=
                  kRedirectStatuses.end();
  if (!statusOk || trim(location).empty()) return p;
  p.isRedirect = true;
  if (redirectsSoFar >= kMaxRedirects) {
    p.tooMany = true;
    return p;
  }
  p.stripAuthCookie =
      lower(currentHost) != lower(nextHost);
  p.downgradeToGet =
      status == 303 ||
      ((status == 301 || status == 302) &&
       lower(method) == "post");
  return p;
}

/* Login redirect: registrable-domain same-site rule. */
inline const std::vector<std::string>&
multiLabelPublicSuffixes() {
  static const std::vector<std::string> s = {
      "co.uk", "org.uk", "ac.uk", "gov.uk", "me.uk",
      "net.uk", "com.au", "net.au", "org.au", "edu.au",
      "gov.au", "co.nz", "org.nz", "net.nz", "co.jp",
      "or.jp", "ne.jp", "ac.jp", "go.jp", "com.br",
      "org.br", "net.br", "gov.br", "com.mx", "org.mx",
      "com.cn", "org.cn", "net.cn", "co.kr", "co.in",
      "org.in", "net.in", "co.za", "com.sg", "com.hk",
      "com.tw"};
  return s;
}
inline std::string registrableDomain(
    const std::string& rawHost) {
  std::string host = lower(unbracket(rawHost));
  while (!host.empty() && host.back() == '.')
    host.pop_back();
  if (isIpLiteral(host) ||
      host.find('.') == std::string::npos)
    return host;
  std::vector<std::string> labels;
  size_t pos = 0;
  while (pos <= host.size()) {
    size_t dot = host.find('.', pos);
    labels.push_back(host.substr(
        pos, dot == std::string::npos ? dot : dot - pos));
    if (dot == std::string::npos) break;
    pos = dot + 1;
  }
  if (labels.size() <= 2) return host;
  std::string lastTwo = labels[labels.size() - 2] + "." +
                        labels[labels.size() - 1];
  const auto& suffixes = multiLabelPublicSuffixes();
  if (labels.size() >= 3 &&
      std::find(suffixes.begin(), suffixes.end(),
                lastTwo) != suffixes.end())
    return labels[labels.size() - 3] + "." + lastTwo;
  return lastTwo;
}
inline bool isLocalHostTarget(const std::string& raw) {
  std::string host = lower(unbracket(raw));
  if (isLoopbackHost(host)) return true;
  if (!isIpLiteral(host)) return false;
  auto addr = parseIpLiteral(host);
  return addr && isDisallowedPublicAddress(*addr);
}

/* validateLoginRedirectTarget: blocks malformed /
 * userinfo / downgrade / cross-site / non-public
 * targets unless the initial URL already targets
 * that local host. DNS: unknown host defers (null),
 * any non-public record blocks. Failure code on
 * Android is LoginFailure "redirect_blocked" with no
 * credentials in the detail. */
inline std::optional<std::string>
validateLoginRedirectTarget(
    const std::string& initialUrl,
    const std::string& candidateUrl,
    const Resolver& resolve) {
  auto initial = parseHttpUri(initialUrl);
  auto candidate = parseHttpUri(candidateUrl);
  if (!initial || !candidate) return std::nullopt;
  if (initial->scheme == "https" &&
      candidate->scheme != "https")
    return std::nullopt;
  std::string ih = lower(initial->host);
  std::string ch = lower(candidate->host);
  bool initialIsLocal = isLocalHostTarget(ih);
  bool sameSite;
  if (ih == ch) {
    sameSite = true;
  } else if (isIpLiteral(ih) || isIpLiteral(ch)) {
    sameSite = false;
  } else {
    sameSite = registrableDomain(ih) ==
               registrableDomain(ch);
  }
  if (!sameSite) return std::nullopt;
  if (!initialIsLocal) {
    if (isLoopbackHost(ch) ||
        isIpv4MappedIpv6Literal(ch))
      return std::nullopt;
    if (isIpLiteral(ch)) {
      auto addr = parseIpLiteral(ch);
      if (!addr || isDisallowedPublicAddress(*addr))
        return std::nullopt;
    } else if (resolve) {
      for (const auto& a : resolve(ch))
        if (isDisallowedPublicAddress(a))
          return std::nullopt;
    }
  }
  return candidate->ascii;
}

/* ViewerHost.endpointPolicyForGrid: ALLOW_LOCAL only
 * for Grid.LOCAL or a custom grid whose user-entered
 * login URL is explicitly local; PUBLIC_ONLY else.
 * Same scoping for grid-info fetch and custom-grid
 * probe (normalized URL decides the probe policy). */
inline bool gridAllowsLocal(const std::string& gridKey,
                           bool isCustom,
                           const std::string& loginUrl) {
  return gridKey == "local" ||
         (isCustom && isExplicitLocalUrl(loginUrl));
}

/* Caps: seed URL validated (unresolved deferred),
 * returned capability URLs filtered by isUrlAllowed. */
inline std::map<std::string, std::string>
filterCapabilityUrls(
    const Policy& policy,
    const std::map<std::string, std::string>& caps,
    const Resolver& resolve) {
  std::map<std::string, std::string> out;
  for (const auto& kv : caps)
    if (policy.isUrlAllowed(kv.second, resolve))
      out.insert(kv);
  return out;
}

/* Circuit: unresolved UDP address blocked outright;
 * resolved address validated at construction;
 * Circuit.to connects to the first validated record.
 * ViewerSession re-validates child/teleport IPs. */
inline Block validateCircuitAddress(
    const Policy& policy,
    const std::optional<IpAddr>& resolved) {
  if (!resolved) return Block::UnresolvedCircuit;
  return policy.validateAddress(*resolved);
}

/* Splash: first valid https (no userinfo) candidate,
 * else empty; navigation blocked unless https. */
inline std::string sanitizeOptionalHttpsUrl(
    const std::string& raw) {
  auto u = parseHttpUri(raw);
  if (!u || u->scheme != "https") return "";
  return u->ascii;
}
inline std::string selectHttpsSplashUrl(
    const std::vector<std::string>& candidates) {
  for (const auto& c : candidates) {
    std::string s = sanitizeOptionalHttpsUrl(c);
    if (!s.empty()) return s;
  }
  return "";
}
inline bool shouldBlockSplashNavigation(
    const std::string& target) {
  return sanitizeOptionalHttpsUrl(target).empty();
}

/* C ABI plan gate (D-C469-1..6 all required). */
inline bool planOk(int32_t policy, int32_t redirects,
                   int32_t login, int32_t capsCircuit,
                   int32_t httpsSplash,
                   int32_t cleartext, int32_t desktop,
                   int32_t noAndroidCopy) {
  return policy && redirects && login && capsCircuit &&
         httpsSplash && cleartext && desktop &&
         noAndroidCopy;
}

}  // namespace endpoint
}  // namespace linkpoint

#endif
