/* McpRelayEndpointHostPolicy - c840.
 * Origin: Apple 9d2c6820..fb2d1445
 * (merge PR #445, 3f): reject MCP
 * relay HTTP redirects whole and
 * enforce EndpointSecurityPolicy
 * host checks in validateRelayUrl /
 * validatePublicEndpointUrl (before:
 * only the 5 metadata hosts + IPv4
 * link-local were blocked, so mapped
 * IPv6, non-canonical/numeric IPv4,
 * private/CGNAT/multicast, ULA and
 * *.localhost hosts passed). Android
 * ffdde8be..d2334b7b is the GLES
 * IBL/projector renderer merge,
 * queued as catch-up.
 * Linux gap grep-verified: c838
 * landed the typed reasons + l10n
 * keys only; no relay/public URL
 * host validation and no relay
 * redirect refusal existed here.
 * Translated to Linux parameters:
 * Qt6 desktop MCP control center
 * (mouse+keyboard, multi-window),
 * QNetworkAccessManager/QWebSocket
 * transport contract, Filament
 * Vulkan over base linuxX64/
 * linuxArm64 C ABI. No URLSession
 * delegate surface is copied; the
 * typed Reason enum is reused from
 * c838 McpRelayValidationL10nPolicy
 * and address ranges from c469
 * EndpointPolicy, never duplicated.
 *
 * D-C840-1 host normalization +
 *   blocked set: trim, lowercase,
 *   unbracket, strip trailing dots;
 *   the 5 metadata hosts and any
 *   IPv4-mapped IPv6 literal are
 *   blocked whole. Exact loopback is
 *   only 127.0.0.1 / localhost / ::1.
 * D-C840-2 relay URL (ws/wss):
 *   empty/malformed/scheme/
 *   credentials/host-missing typed
 *   reasons in Apple order, then
 *   blocked-host: non-canonical IPv4
 *   (0177.0.0.1, 127.1, 08.0.0.1),
 *   numeric-lookalike hosts
 *   (2852039166, 0xa9fea9fe,
 *   127.0.0.256), disallowed IPv4
 *   (private, CGNAT, 0/8, multicast,
 *   reserved, link-local) and IPv6
 *   (ULA, link-local, site-local,
 *   multicast, ::, expanded ::1),
 *   *.localhost and 10.0.2.2 are
 *   BlockedMetadataHost; plain ws
 *   only to exact loopback. Default
 *   port 443 wss / 80 ws.
 * D-C840-3 public endpoint URL
 *   (http/https): same blocked set
 *   except explicit RFC1918 LAN is
 *   allowed; plain http only to
 *   exact loopback or RFC1918 LAN;
 *   empty or "/" path normalizes to
 *   /mcp (trailing slashes stripped
 *   first). Default port 443/80.
 * D-C840-4 transport: HTTP redirects
 *   (301/302/303/307/308) on the
 *   relay transport are refused
 *   whole - never followed, target
 *   never revalidated-then-followed,
 *   Authorization/cookies never
 *   forwarded; ephemeral config with
 *   cache disabled, cookie storage
 *   disabled, cookies never set.
 *   Counters validations/refusals/
 *   redirect-refusals; teardown
 *   refuses further validation.
 * Defects not copied: following a
 * redirect to a metadata/private
 * host, forwarding credentials on
 * redirect, cache/cookie persistence
 * on the relay transport, treating
 * *.localhost or expanded ::1 as
 * exact loopback.
 */
#pragma once
#include <array>
#include <cctype>
#include <cstdint>
#include <optional>
#include <string>

#include "linkpoint_linux/EndpointPolicy.h"
#include "linkpoint_linux/McpRelayValidationL10nPolicy.h"

namespace linkpoint::mcprelayhost {

inline constexpr int kCycle = 840;
inline constexpr int kDecisions = 4;
inline constexpr int kMetadataHostCount = 5;
inline constexpr const char* kObjectName =
    "mcp_bridge_relay_validation_error";
inline constexpr std::array<const char*, 5>
    kBlockedMetadataHosts = {
        "169.254.169.254",
        "metadata.google.internal",
        "metadata.goog",
        "100.100.100.200",
        "fd00:ec2::254"};
inline constexpr std::array<int, 5> kRedirectStatuses = {
    301, 302, 303, 307, 308};
// D-C840-4 transport contract (Qt wiring consumes).
inline constexpr bool kFollowRedirects = false;
inline constexpr bool kCacheEnabled = false;
inline constexpr bool kCookieStorageEnabled = false;
inline constexpr bool kShouldSetCookies = false;
inline constexpr bool kEphemeralConfig = true;

using Reason = mcprelayvalidation::Reason;

inline std::string trim(const std::string& s) {
  std::size_t b = 0, e = s.size();
  while (b < e && std::isspace(
             static_cast<unsigned char>(s[b]))) ++b;
  while (e > b && std::isspace(
             static_cast<unsigned char>(s[e - 1]))) --e;
  return s.substr(b, e - b);
}
inline std::string normalizedHost(const std::string& raw) {
  std::string h = endpoint::lower(trim(raw));
  if (h.size() >= 2 && h.front() == '[' && h.back() == ']')
    h = h.substr(1, h.size() - 2);
  while (!h.empty() && h.back() == '.') h.pop_back();
  return h;
}
inline bool isExactLoopbackHost(const std::string& h) {
  return h == "127.0.0.1" || h == "localhost" ||
         h == "::1";
}
inline bool isPrivateLanIpv4(const std::string& h) {
  auto v4 = endpoint::parseIpv4(h);
  if (!v4) return false;
  const auto& b = v4->bytes;
  return b[0] == 10 ||
         (b[0] == 172 && b[1] >= 16 && b[1] <= 31) ||
         (b[0] == 192 && b[1] == 168);
}
inline bool looksLikeNumericIpv4Host(
    const std::string& h) {
  std::size_t dot = h.rfind('.');
  std::string last =
      dot == std::string::npos ? h : h.substr(dot + 1);
  if (last.empty()) return false;
  bool digits = true;
  for (char c : last)
    digits = digits &&
             std::isdigit(static_cast<unsigned char>(c));
  if (digits) return true;
  if (last.rfind("0x", 0) == 0) {
    for (std::size_t i = 2; i < last.size(); ++i) {
      char c = last[i];
      if (!std::isdigit(static_cast<unsigned char>(c)) &&
          !(c >= 'a' && c <= 'f'))
        return false;
    }
    return true;
  }
  return false;
}
// D-C840-1/2/3 blocked-host predicate.
inline bool isBlockedEndpointHost(
    const std::string& normalized,
    bool allowPrivateLanIpv4) {
  for (const char* m : kBlockedMetadataHosts)
    if (normalized == m) return true;
  if (endpoint::isIpv4MappedIpv6Literal(normalized))
    return true;
  const bool loopback = isExactLoopbackHost(normalized);
  if (auto v4 = endpoint::parseIpv4(normalized)) {
    const auto& b = v4->bytes;
    std::string canonical =
        std::to_string(b[0]) + "." + std::to_string(b[1]) +
        "." + std::to_string(b[2]) + "." +
        std::to_string(b[3]);
    if (normalized != canonical) return true;
    if (endpoint::isDisallowedPublicAddress(*v4)) {
      if (loopback) return false;
      if (allowPrivateLanIpv4 &&
          isPrivateLanIpv4(normalized))
        return false;
      return true;
    }
    return false;
  }
  if (normalized.find(':') != std::string::npos) {
    if (loopback) return false;
    auto v6 = endpoint::parseIpLiteral(normalized);
    if (!v6) return true;
    return endpoint::isDisallowedPublicAddress(*v6);
  }
  if (looksLikeNumericIpv4Host(normalized)) return true;
  // *.localhost / expanded ::1 / 10.0.2.2 are loopback-
  // like but not exact loopback: blocked, never local.
  const std::string suffix = ".localhost";
  if (!loopback &&
      (endpoint::isLoopbackHost(normalized) ||
       (normalized.size() > suffix.size() &&
        normalized.compare(normalized.size() -
                               suffix.size(),
                           suffix.size(), suffix) == 0)))
    return true;
  return false;
}

struct Parsed {
  std::string scheme;
  std::string host;  // normalized
  int port = -1;
  bool hasUserInfo = false;
  std::string path;
};
inline std::optional<Parsed> parseUrl(
    const std::string& trimmed) {
  for (char c : trimmed)
    if (std::isspace(static_cast<unsigned char>(c)) ||
        static_cast<unsigned char>(c) < 0x20)
      return std::nullopt;
  std::size_t sep = trimmed.find("://");
  if (sep == std::string::npos || sep == 0)
    return std::nullopt;
  Parsed p;
  p.scheme = endpoint::lower(trimmed.substr(0, sep));
  for (char c : p.scheme)
    if (!std::isalnum(static_cast<unsigned char>(c)) &&
        c != '+' && c != '-' && c != '.')
      return std::nullopt;
  std::string rest = trimmed.substr(sep + 3);
  std::size_t authEnd = rest.find_first_of("/?#");
  std::string authority = rest.substr(0, authEnd);
  if (authEnd != std::string::npos && rest[authEnd] == '/') {
    std::size_t pathEnd = rest.find_first_of("?#", authEnd);
    p.path = rest.substr(authEnd, pathEnd - authEnd);
  }
  std::size_t at = authority.rfind('@');
  std::string hostport = authority;
  if (at != std::string::npos) {
    std::string userinfo = authority.substr(0, at);
    std::size_t colon = userinfo.find(':');
    std::string user = userinfo.substr(0, colon);
    bool hasPassword = colon != std::string::npos;
    p.hasUserInfo = !(user.empty() && !hasPassword);
    hostport = authority.substr(at + 1);
  }
  std::string portText;
  if (!hostport.empty() && hostport.front() == '[') {
    std::size_t close = hostport.find(']');
    if (close == std::string::npos) return std::nullopt;
    p.host = normalizedHost(hostport.substr(0, close + 1));
    std::string tail = hostport.substr(close + 1);
    if (!tail.empty()) {
      if (tail.front() != ':') return std::nullopt;
      portText = tail.substr(1);
    }
  } else {
    std::size_t colon = hostport.rfind(':');
    if (colon != std::string::npos) {
      p.host = normalizedHost(hostport.substr(0, colon));
      portText = hostport.substr(colon + 1);
    } else {
      p.host = normalizedHost(hostport);
    }
    for (char c : p.host)
      if (!std::isalnum(static_cast<unsigned char>(c)) &&
          c != '-' && c != '.' && c != '_')
        return std::nullopt;
  }
  if (!portText.empty()) {
    long v = 0;
    for (char c : portText) {
      if (!std::isdigit(static_cast<unsigned char>(c)))
        return std::nullopt;
      v = v * 10 + (c - '0');
      if (v > 65535) return std::nullopt;
    }
    p.port = static_cast<int>(v);
  }
  return p;
}

struct Validation {
  bool valid = false;
  Reason reason = Reason::RelayMalformed;
  std::string normalizedUrl;
  std::string host;
  int port = 0;
  bool isTls = false;
};

enum class RedirectDecision {
  NotRedirect,
  RefuseRedirect  // never follow, never forward auth
};
inline bool isRedirectStatus(int status) {
  for (int s : kRedirectStatuses)
    if (status == s) return true;
  return false;
}

class Policy {
 public:
  // D-C840-2 relay URL.
  std::optional<Validation> validateRelayUrl(
      const std::string& raw) {
    return validate(raw, true);
  }
  // D-C840-3 public endpoint URL.
  std::optional<Validation> validatePublicEndpointUrl(
      const std::string& raw) {
    return validate(raw, false);
  }
  // D-C840-4: target/auth never consulted.
  RedirectDecision redirectDecision(
      int status, const std::string& /*location*/,
      bool /*hasAuthorization*/) {
    if (!isRedirectStatus(status))
      return RedirectDecision::NotRedirect;
    ++redirectRefusals_;
    return RedirectDecision::RefuseRedirect;
  }
  void teardown() { tornDown_ = true; }
  bool tornDown() const { return tornDown_; }
  int validations() const { return validations_; }
  int refusals() const { return refusals_; }
  int redirectRefusals() const {
    return redirectRefusals_;
  }

 private:
  std::optional<Validation> validate(
      const std::string& raw, bool relay) {
    if (tornDown_) {
      ++refusals_;
      return std::nullopt;
    }
    ++validations_;
    Validation v;
    auto invalid = [&](Reason r) {
      ++refusals_;
      v.valid = false;
      v.reason = r;
      return std::optional<Validation>(v);
    };
    std::string trimmed = trim(raw);
    if (trimmed.empty())
      return invalid(relay ? Reason::RelayEmpty
                           : Reason::PublicEmpty);
    auto uri = parseUrl(trimmed);
    if (!uri)
      return invalid(relay ? Reason::RelayMalformed
                           : Reason::PublicMalformed);
    const bool schemeOk =
        relay ? (uri->scheme == "wss" ||
                 uri->scheme == "ws")
              : (uri->scheme == "https" ||
                 uri->scheme == "http");
    if (!schemeOk)
      return invalid(relay ? Reason::RelayScheme
                           : Reason::PublicScheme);
    if (uri->hasUserInfo)
      return invalid(relay ? Reason::RelayCredentials
                           : Reason::PublicCredentials);
    if (uri->host.empty())
      return invalid(relay ? Reason::RelayHostMissing
                           : Reason::PublicHostMissing);
    if (isBlockedEndpointHost(uri->host, !relay))
      return invalid(Reason::BlockedMetadataHost);
    const bool loopback = isExactLoopbackHost(uri->host);
    const bool tls =
        uri->scheme == "wss" || uri->scheme == "https";
    if (relay && uri->scheme == "ws" && !loopback)
      return invalid(Reason::RelayPlainWs);
    if (!relay && uri->scheme == "http" && !loopback &&
        !isPrivateLanIpv4(uri->host))
      return invalid(Reason::PublicPlainHttp);
    v.valid = true;
    v.host = uri->host;
    v.isTls = tls;
    v.port = uri->port > 0 ? uri->port : (tls ? 443 : 80);
    v.normalizedUrl = trimmed;
    if (!relay &&
        (uri->path.empty() || uri->path == "/")) {
      while (!v.normalizedUrl.empty() &&
             v.normalizedUrl.back() == '/')
        v.normalizedUrl.pop_back();
      v.normalizedUrl += "/mcp";
    }
    return v;
  }
  bool tornDown_ = false;
  int validations_ = 0;
  int refusals_ = 0;
  int redirectRefusals_ = 0;
};

inline bool mcpRelayEndpointHostOk840() {
  Policy p;
  const char* blockedRelay[] = {
      "wss://[::ffff:169.254.169.254]/relay",
      "wss://[::ffff:192.168.1.10]/relay",
      "wss://2852039166/relay",
      "wss://0xa9fea9fe/relay",
      "wss://0177.0.0.1/relay",
      "wss://127.1/relay",
      "wss://08.0.0.1/relay",
      "wss://127.0.0.256/relay",
      "wss://metadata.google.internal./relay",
      "wss://metadata.goog./relay",
      "wss://[fe80::1]/relay",
      "wss://[fd00::1]/relay",
      "wss://[fc00::1]/relay",
      "wss://192.168.1.10/relay",
      "wss://10.0.0.5/relay",
      "wss://172.16.0.1/relay",
      "wss://100.64.0.1/relay",
      "wss://0.0.0.0/relay",
      "wss://224.0.0.1/relay",
      "wss://240.0.0.1/relay",
      "wss://sub.localhost/relay"};
  bool ok = true;
  for (const char* u : blockedRelay) {
    auto r = p.validateRelayUrl(u);
    ok = ok && r && !r->valid &&
         r->reason == Reason::BlockedMetadataHost;
  }
  const char* blockedPublic[] = {
      "https://[::ffff:169.254.169.254]/latest",
      "https://2852039166/latest",
      "https://0xc0a80114/mcp",
      "https://0177.0.0.1/mcp",
      "https://127.1/mcp",
      "https://metadata.google.internal./",
      "https://[fe80::1]/mcp",
      "https://[fd00::1]/mcp",
      "https://100.64.0.1/mcp",
      "https://0.0.0.0/mcp",
      "https://224.0.0.1/mcp",
      "https://sub.localhost/mcp"};
  for (const char* u : blockedPublic) {
    auto r = p.validatePublicEndpointUrl(u);
    ok = ok && r && !r->valid &&
         r->reason == Reason::BlockedMetadataHost;
  }
  auto local = p.validateRelayUrl("ws://localhost:8765/ws");
  auto local6 = p.validateRelayUrl("ws://[::1]:8765/ws");
  auto pub = p.validateRelayUrl("wss://8.8.8.8/relay");
  auto lan = p.validatePublicEndpointUrl(
      "http://10.0.0.5:8765/mcp");
  auto lanRelay = p.validateRelayUrl("wss://10.0.0.5/relay");
  auto plain = p.validateRelayUrl("ws://relay.example.com/ws");
  auto plainHttp =
      p.validatePublicEndpointUrl("http://8.8.8.8/mcp");
  auto mcpPath =
      p.validatePublicEndpointUrl("https://example.com/");
  auto creds = p.validateRelayUrl(
      "wss://user:pass@relay.example.com/ws");
  auto redir = p.redirectDecision(
      302, "http://169.254.169.254/latest/meta-data/",
      true);
  auto redirSame = p.redirectDecision(
      307, "https://relay.example.com/other", true);
  auto notRedir = p.redirectDecision(200, "", false);
  const int vals = p.validations(), refs = p.refusals(),
            rrefs = p.redirectRefusals();
  p.teardown();
  auto after = p.validateRelayUrl("wss://8.8.8.8/relay");
  return kCycle == 840 && kDecisions == 4 &&
         kMetadataHostCount == 5 && !kFollowRedirects &&
         !kCacheEnabled && !kCookieStorageEnabled &&
         !kShouldSetCookies && kEphemeralConfig && ok &&
         local && local->valid && local->port == 8765 &&
         !local->isTls && local6 && local6->valid &&
         local6->host == "::1" && pub && pub->valid &&
         pub->port == 443 && pub->isTls && lan &&
         lan->valid && lanRelay && !lanRelay->valid &&
         plain && !plain->valid &&
         plain->reason == Reason::RelayPlainWs &&
         plainHttp && !plainHttp->valid &&
         plainHttp->reason == Reason::PublicPlainHttp &&
         mcpPath && mcpPath->valid &&
         mcpPath->normalizedUrl ==
             "https://example.com/mcp" &&
         creds && !creds->valid &&
         creds->reason == Reason::RelayCredentials &&
         redir == RedirectDecision::RefuseRedirect &&
         redirSame == RedirectDecision::RefuseRedirect &&
         notRedir == RedirectDecision::NotRedirect &&
         vals == 42 && refs == 37 && rrefs == 2 &&
         !after;
}

}  // namespace linkpoint::mcprelayhost
