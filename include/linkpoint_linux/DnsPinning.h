/* DnsPinning.h — mirror cycle 505 (Linux).
 *
 * Android PR #369 (feature 0c3739fc, merge 8f6955cd,
 * in delta 30a0456e..44013776) pins validated IPs in
 * UrlConnectionHttp: the HttpURLConnection path (which
 * re-resolved DNS at connect time, after EndpointPolicy
 * validation — a DNS-rebinding TOCTOU) is deleted; every
 * verb now goes over a raw socket connected to an
 * address from the single resolveAndValidate result for
 * that hop. Redirect hops resolve exactly once (inside
 * validateRedirectHop) and the returned addresses are
 * carried into the next hop, never re-queried.
 *
 * Linux has no HTTP surface in src/ yet, so the exact
 * policy lands Qt-free here (D-C505-1..7 in
 * docs/C505-DNS-PINNING-PARAMETERS.md), on top of the
 * cycle-469 EndpointPolicy.h (validation unchanged, not
 * duplicated; its RedirectVerdict now also carries the
 * validated addresses). This header never resolves and
 * never opens a socket: DNS and connect are injected.
 * Qt wiring is pending and labelled: QNetworkAccess-
 * Manager re-resolves by hostname and therefore CANNOT
 * honour pinning; the Qt translation is QTcpSocket /
 * QSslSocket connectToHost(QHostAddress, port) with
 * setPeerVerifyName(original host). */
#ifndef LINKPOINT_LINUX_DNS_PINNING_H
#define LINKPOINT_LINUX_DNS_PINNING_H

#include "linkpoint_linux/EndpointPolicy.h"

#include <cstdint>
#include <functional>
#include <string>
#include <vector>

namespace linkpoint {
namespace dnspin {

inline constexpr const char* kAndroidCommit =
    "0c3739fc5d57f45308e98f9ad7516f2ad72db05a";
inline constexpr const char* kMergeSha =
    "8f6955cd0f75e8f5ece720ec06e4765dbd2b8dc4";
inline constexpr int32_t kDeltaCommits = 16;
inline constexpr int32_t kSliceFiles = 3;
inline constexpr int32_t kAdditions = 430; /* 53+135+242 */
inline constexpr int32_t kDeletions = 120; /* 20+100 */
inline constexpr int32_t kDefectCount = 9;
/* Redirect bounds shared with cycle 469 (not redefined
 * as new numbers; asserted equal in the harness). */
inline constexpr int32_t kMaxRedirects =
    endpoint::kMaxRedirects;

/* D-C505-1: one validated hop. `addresses` is the exact
 * resolveAndValidate output for `host`; the transport
 * connects ONLY to these, in order. `peerHost` is the
 * original hostname (trimmed, unbracketed) used for TLS
 * SNI + hostname verification and the Host header —
 * never the connected IP. */
struct Hop {
  std::string host;
  std::string peerHost;
  std::vector<endpoint::IpAddr> addresses;
  endpoint::Block block = endpoint::Block::None;
};

inline std::string peerHostOf(const std::string& raw) {
  return endpoint::unbracket(raw);
}

/* Resolve + validate exactly once for a hop. The
 * injected resolver stands in for getAllByName (Android
 * EndpointPolicy.withResolver test seam; production
 * default is the platform resolver). A second call for
 * the same hop is a defect: callers carry Hop.addresses
 * (initial hop) / RedirectVerdict.addresses (later hops)
 * instead of resolving again. */
inline Hop resolveHopOnce(const endpoint::Policy& policy,
                          const std::string& host,
                          const endpoint::Resolver& resolve) {
  Hop h;
  h.host = host;
  h.peerHost = peerHostOf(host);
  h.block = policy.resolveAndValidate(host, resolve,
                                      &h.addresses);
  if (h.block != endpoint::Block::None) h.addresses.clear();
  return h;
}

/* D-C505-2: connect attempts. Try validated addresses
 * in resolver order; an IOException on connect falls
 * through to the next validated address WITHOUT
 * re-querying DNS; cancellation is checked before each
 * attempt and after a failure; empty list / all-failed
 * surfaces the last connect error (modelled as -1 with
 * `attempts` == addresses tried). Returns the index
 * connected, or -1. TLS handshake failure does NOT fall
 * back on Android (only connect IOException does) —
 * recorded as defect 3, not copied as a feature: the
 * Linux plan requires the same no-fallback rule to be
 * a conscious, documented choice at wiring time. */
struct ConnectOutcome {
  int32_t connectedIndex = -1;
  int32_t attempts = 0;
  bool cancelled = false;
};
inline ConnectOutcome connectPinned(
    const std::vector<endpoint::IpAddr>& addresses,
    const std::function<bool(size_t)>& tryConnect,
    const std::function<bool()>& isActive) {
  ConnectOutcome o;
  for (size_t i = 0; i < addresses.size(); ++i) {
    if (isActive && !isActive()) {
      o.cancelled = true;
      return o;
    }
    ++o.attempts;
    if (tryConnect(i)) {
      o.connectedIndex = static_cast<int32_t>(i);
      return o;
    }
    if (isActive && !isActive()) {
      o.cancelled = true;
      return o;
    }
  }
  return o;
}

/* D-C505-3: Host header, exact Android formatHostHeader:
 * unbracket, re-bracket iff the host contains ':',
 * omit the port only for the scheme default
 * (http 80 / https 443); a non-default port that equals
 * the other scheme's default is still shown. */
inline std::string formatHostHeader(const std::string& host,
                                    int32_t port, bool isHttps) {
  std::string clean = peerHostOf(host);
  std::string formatted =
      clean.find(':') != std::string::npos
          ? "[" + clean + "]"
          : clean;
  if ((isHttps && port == 443) || (!isHttps && port == 80))
    return formatted;
  return formatted + ":" + std::to_string(port);
}
inline int32_t effectivePort(int32_t urlPort, bool isHttps) {
  if (urlPort != -1) return urlPort;
  return isHttps ? 443 : 80;
}

/* D-C505-4: request framing. Caller Host / Connection /
 * Content-Length headers are dropped (case-insensitive)
 * so they cannot spoof the pinned peer or desync
 * framing; Content-Type defaults to
 * application/octet-stream only when a body exists and
 * none was supplied; Content-Length is sent iff a body
 * exists OR the method is POST/PUT/PATCH (even empty),
 * and omitted otherwise. Connection: close, HTTP/1.1. */
inline bool callerHeaderAllowed(const std::string& name) {
  std::string n = endpoint::lower(endpoint::trim(name));
  return n != "host" && n != "connection" &&
         n != "content-length";
}
inline bool sendContentLength(const std::string& method,
                              bool hasBody) {
  std::string m = endpoint::lower(method);
  return hasBody || m == "post" || m == "put" ||
         m == "patch";
}
inline bool defaultContentType(bool hasBody,
                               bool callerSupplied) {
  return hasBody && !callerSupplied;
}

/* D-C505-5: response framing. 1xx except 101 is
 * informational: headers are discarded and the next
 * status line is read (shared header-byte budget).
 * 301/302/303/307/308 with a non-blank Location is a
 * redirect hop (body not read; socket closes). HEAD,
 * 204 and 304 have an empty body regardless of any
 * Content-Length. Otherwise chunked, then
 * Content-Length, then read-to-EOF — all under the
 * cycle-455/503 effective cap (not duplicated here). */
inline bool skipInformational(int32_t status) {
  return status >= 100 && status <= 199 && status != 101;
}
inline bool isRedirectHop(int32_t status,
                          const std::string& location) {
  for (int32_t s : endpoint::kRedirectStatuses)
    if (s == status)
      return !endpoint::trim(location).empty();
  return false;
}
inline bool emptyBody(const std::string& method,
                      int32_t status) {
  return endpoint::lower(method) == "head" ||
         status == 204 || status == 304;
}

/* D-C505-6: redirect loop. Max 5 hops (the 6th redirect
 * response throws "Too many HTTP redirects"); each hop
 * is revalidated (scheme/userinfo/downgrade/cross-
 * origin-POST/address policy, cycle 469) and resolves
 * exactly once, addresses carried forward; cross-host
 * (case-insensitive) strips Authorization + Cookie;
 * 303 (any method) and 301/302 POST become GET with
 * body + content type dropped; 307/308 preserve both. */
inline bool redirectLimitExceeded(int32_t redirectsSoFar) {
  return redirectsSoFar >= kMaxRedirects;
}
inline bool stripSecrets(const std::string& currentHost,
                         const std::string& nextHost) {
  return endpoint::lower(currentHost) !=
         endpoint::lower(nextHost);
}
inline std::string methodAfterRedirect(
    int32_t status, const std::string& method) {
  if (status == 303 ||
      ((status == 301 || status == 302) &&
       endpoint::lower(method) == "post"))
    return "GET";
  return method;
}
inline bool bodyAfterRedirect(int32_t status,
                              const std::string& method,
                              bool hasBody) {
  return hasBody &&
         methodAfterRedirect(status, method) == method;
}

/* D-C505-7: Linux/Qt translation plan. All ten must
 * hold before this may be called wired: (a) resolve
 * once per hop via QHostInfo, validate every address
 * with cycle-469 policy; (b) connect only to a
 * validated QHostAddress (never hostname overload,
 * never QNetworkAccessManager for pinned traffic);
 * (c) QSslSocket peer verify name + SNI = original
 * host, HTTPS endpoint identification on; (d) Host
 * header from formatHostHeader; (e) caller framing
 * headers dropped; (f) redirect hops revalidated +
 * resolved once, secrets stripped cross-host;
 * (g) multi-address fallback in order, no requery;
 * (h) cancellation closes the active socket (desktop
 * Esc / dialog cancel), no hostname reconnect;
 * (i) system-proxy bypass is explicit and surfaced
 * (pinned direct sockets ignore proxy settings);
 * (j) no Authorization/Cookie/host secrets in logs or
 * status bar. */
inline bool planOk(bool a, bool b, bool c, bool d, bool e,
                   bool f, bool g, bool h, bool i, bool j) {
  return a && b && c && d && e && f && g && h && i && j;
}

}  // namespace dnspin
}  // namespace linkpoint

#endif /* LINKPOINT_LINUX_DNS_PINNING_H */
