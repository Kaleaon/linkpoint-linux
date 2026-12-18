/* McpConnectionBlockPolicy —
 * mirror cycle 760. Origin:
 * Android 5070772f "MCP: one
 * copy-paste connection block
 * for any agent" (c8901e5a..
 * 5070772f, 12c/41f exact via
 * PAT compare; quick-reply
 * controller/mapper/host wiring
 * in the same range queued as
 * the Qt mount follow-up, Apple
 * e5c9e55c..c7cc4d6c landed
 * c756/c758 policies Linux
 * already has). The MCP Control
 * Center exposed URL, Bearer
 * token, relay token, TLS
 * fingerprint and a JSON snippet
 * as five separate copies; Joe
 * asked for one paste-ready
 * block carrying transport,
 * endpoint, credentials and how
 * to speak to the server. Linux
 * had no connection-block
 * policy (grep-verified).
 * Translated, not copied: Qt6
 * desktop over base linuxX64/
 * linuxArm64 C ABI — one
 * explicit copy action puts the
 * block on the desktop
 * clipboard (Wayland/X11), the
 * on-phone approval wording
 * becomes on-desktop, and the
 * transport is an enum, never a
 * free-form string. No protocol
 * behaviour invented: endpoint
 * and tokens are inputs, only
 * the MCP Bearer/relay tokens
 * the screen already exposes
 * for copying ever enter the
 * block — no account
 * credentials, session keys or
 * grid passwords.
 *
 * D-C760-1 readiness, exact
 *   problem order: placeholder
 *   or invalid endpoint, missing
 *   or invalid Bearer token,
 *   missing or invalid relay
 *   token (relay transport
 *   only), invalid TLS
 *   fingerprint, server not
 *   running. No problems =
 *   READY; otherwise NOT READY
 *   YET with every problem named
 *   in that order, and the
 *   configured values still ride
 *   along so the same paste
 *   works once fixed (a stopped
 *   server keeps endpoint and
 *   token lines). Placeholder =
 *   blank or a screen stand-in
 *   marker (example.com,
 *   <wifi-ip>, your-relay,
 *   your-tunnel), case-
 *   insensitive.
 * D-C760-2 block shape: title,
 *   Status, Transport (relay =
 *   "Internet WSS relay
 *   (websocket)", direct =
 *   "Streamable HTTP (MCP
 *   2025-03-26)"), Endpoint,
 *   Authorization: Bearer line
 *   only when a valid token is
 *   present (never an empty
 *   Bearer line), relay token
 *   line only for the relay
 *   transport (a relay token
 *   supplied for direct HTTP is
 *   dropped, never printed),
 *   TLS SHA-256 line only when
 *   present and valid, blank
 *   line, how-to-connect
 *   (websocket relay envelope
 *   vs POST Streamable HTTP;
 *   both start initialize, then
 *   tools/list), rules line
 *   (MCP enabled, on-desktop
 *   permissions may wait for
 *   Joe's approval, kill switch,
 *   tokens are passwords — do
 *   not share or log them). No
 *   trailing newline.
 * D-C760-3 field hygiene: every
 *   field is trimmed; a field
 *   carrying whitespace/control
 *   inside (a newline could
 *   forge a fake Status/READY
 *   line) is invalid — named as
 *   a problem and its line
 *   omitted, never printed raw.
 *   The endpoint must match the
 *   transport's schemes (http/
 *   https direct, ws/wss relay)
 *   with a non-empty host, no
 *   userinfo credentials, and a
 *   numeric in-range port when
 *   present; the fingerprint is
 *   hex with colon/space
 *   grouping only.
 * D-C760-4 consumer: Qt
 *   objectName + localization
 *   KEY only, polite AT-SPI;
 *   copy happens only on the
 *   explicit user action, the
 *   block/tokens are never
 *   logged or retained by the
 *   policy (counters built/
 *   ready/not-ready only);
 *   teardown refuses more.
 * Defects not copied: free-form
 * transport string printed
 * verbatim and any non-relay
 * value silently treated as
 * HTTP, newline/control
 * injection through endpoint/
 * token/fingerprint forging
 * block lines, scheme-less or
 * userinfo-bearing endpoints
 * presented READY, unvalidated
 * fingerprint, English literal
 * UI labels (the block text
 * itself is the agent-facing
 * payload, kept verbatim).
 */
#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace linkpoint::mcpconn {

inline constexpr int kCycle = 760;
inline constexpr int kDecisions = 4;
inline constexpr const char* kTransportRelay =
    "Internet WSS relay (websocket)";
inline constexpr const char* kTransportHttp =
    "Streamable HTTP (MCP 2025-03-26)";
inline constexpr const char* kStatusObjectName =
    "mcp_connection_block_status";
inline constexpr const char* kStatusKey =
    "shell.mcp.connection_block_status";

enum class Transport { kHttp, kRelay };
enum class Problem {
  kPlaceholderEndpoint,
  kInvalidEndpoint,
  kMissingBearerToken,
  kInvalidBearerToken,
  kMissingRelayToken,
  kInvalidRelayToken,
  kInvalidFingerprint,
  kServerNotRunning,
};

struct Input {
  Transport transport = Transport::kHttp;
  std::string endpointUrl;
  std::string bearerToken;
  std::string relayToken;        /* relay only */
  std::string tlsFingerprintSha256;
  bool serverRunning = false;
};

struct Result {
  bool ready = false;
  std::vector<Problem> problems;
  std::string block;
  bool includesBearer = false;
  bool includesRelay = false;
  bool includesFingerprint = false;
};

inline std::string trim(const std::string& s) {
  auto ws = [](unsigned char c) {
    return c == ' ' || c == '\t' || c == '\n' || c == '\r';
  };
  std::size_t b = 0, e = s.size();
  while (b < e && ws((unsigned char)s[b])) ++b;
  while (e > b && ws((unsigned char)s[e - 1])) --e;
  return s.substr(b, e - b);
}

inline std::string lowerAscii(std::string s) {
  for (char& c : s)
    if (c >= 'A' && c <= 'Z') c = char(c - 'A' + 'a');
  return s;
}

inline bool hasWhitespaceOrControl(const std::string& s) {
  for (unsigned char c : s)
    if (c <= ' ' || c == 0x7f) return true;
  return false;
}

inline bool isPlaceholderEndpoint(const std::string& raw) {
  const std::string url = lowerAscii(trim(raw));
  if (url.empty()) return true;
  static const char* markers[] = {"example.com", "<wifi-ip>",
                                  "your-relay", "your-tunnel"};
  for (const char* m : markers)
    if (url.find(m) != std::string::npos) return true;
  return false;
}

/* Scheme must match the transport; host non-empty; no
 * userinfo; port numeric 1..65535 when present. */
inline bool endpointValid(Transport t,
                          const std::string& endpoint) {
  if (endpoint.empty() || hasWhitespaceOrControl(endpoint))
    return false;
  const std::size_t sep = endpoint.find("://");
  if (sep == std::string::npos || sep == 0) return false;
  const std::string scheme =
      lowerAscii(endpoint.substr(0, sep));
  const bool schemeOk =
      t == Transport::kRelay
          ? (scheme == "ws" || scheme == "wss")
          : (scheme == "http" || scheme == "https");
  if (!schemeOk) return false;
  const std::string rest = endpoint.substr(sep + 3);
  const std::size_t authEnd = rest.find_first_of("/?#");
  const std::string authority = rest.substr(0, authEnd);
  if (authority.empty() ||
      authority.find('@') != std::string::npos ||
      authority.find('\\') != std::string::npos)
    return false;
  std::string host = authority;
  std::string port;
  if (authority.front() == '[') { /* IPv6 literal */
    const std::size_t close = authority.find(']');
    if (close == std::string::npos || close == 1)
      return false;
    host = authority.substr(1, close - 1);
    if (close + 1 < authority.size()) {
      if (authority[close + 1] != ':') return false;
      port = authority.substr(close + 2);
    }
  } else {
    const std::size_t colon = authority.rfind(':');
    if (colon != std::string::npos) {
      host = authority.substr(0, colon);
      port = authority.substr(colon + 1);
    }
  }
  if (host.empty()) return false;
  if (!port.empty()) {
    long value = 0;
    for (char c : port) {
      if (c < '0' || c > '9') return false;
      value = value * 10 + (c - '0');
      if (value > 65535) return false;
    }
    if (value == 0) return false;
  }
  return true;
}

inline bool tokenValid(const std::string& token) {
  return !token.empty() && !hasWhitespaceOrControl(token);
}

inline bool fingerprintValid(const std::string& fp) {
  if (fp.empty()) return false;
  bool anyHex = false;
  for (unsigned char c : fp) {
    const bool hex = (c >= '0' && c <= '9') ||
                     (c >= 'a' && c <= 'f') ||
                     (c >= 'A' && c <= 'F');
    if (hex) { anyHex = true; continue; }
    if (c == ':' || c == ' ') continue;
    return false;
  }
  return anyHex;
}

inline const char* problemText(Problem p) {
  switch (p) {
    case Problem::kPlaceholderEndpoint:
      return "the endpoint below is still a placeholder - "
             "in Linkpoint, pick an access scope and set a "
             "real URL first";
    case Problem::kInvalidEndpoint:
      return "the endpoint is not a usable URL for this "
             "transport - check it in the MCP Control "
             "Center";
    case Problem::kMissingBearerToken:
      return "no Bearer token is loaded yet - reopen the "
             "MCP Control Center";
    case Problem::kInvalidBearerToken:
      return "the Bearer token contains whitespace or "
             "control characters - reload it in the MCP "
             "Control Center";
    case Problem::kMissingRelayToken:
      return "no relay registration token is loaded yet - "
             "reopen the MCP Control Center";
    case Problem::kInvalidRelayToken:
      return "the relay registration token contains "
             "whitespace or control characters - reload it "
             "in the MCP Control Center";
    case Problem::kInvalidFingerprint:
      return "the TLS fingerprint is not hex - reload it "
             "in the MCP Control Center";
    case Problem::kServerNotRunning:
      return "the MCP server is not started yet - start "
             "it in the MCP Control Center";
  }
  return "";
}

inline Result build(const Input& in) {
  Result r;
  const bool relay = in.transport == Transport::kRelay;
  const std::string endpoint = trim(in.endpointUrl);
  const std::string token = trim(in.bearerToken);
  const std::string relayToken = trim(in.relayToken);
  const std::string fingerprint =
      trim(in.tlsFingerprintSha256);

  const bool placeholder = isPlaceholderEndpoint(endpoint);
  const bool endpointOk =
      !placeholder && endpointValid(in.transport, endpoint);
  if (placeholder)
    r.problems.push_back(Problem::kPlaceholderEndpoint);
  else if (!endpointOk)
    r.problems.push_back(Problem::kInvalidEndpoint);
  const bool bearerOk = tokenValid(token);
  if (token.empty())
    r.problems.push_back(Problem::kMissingBearerToken);
  else if (!bearerOk)
    r.problems.push_back(Problem::kInvalidBearerToken);
  const bool relayOk = relay && tokenValid(relayToken);
  if (relay && relayToken.empty())
    r.problems.push_back(Problem::kMissingRelayToken);
  else if (relay && !relayOk)
    r.problems.push_back(Problem::kInvalidRelayToken);
  const bool fingerprintOk =
      !fingerprint.empty() && fingerprintValid(fingerprint);
  if (!fingerprint.empty() && !fingerprintOk)
    r.problems.push_back(Problem::kInvalidFingerprint);
  if (!in.serverRunning)
    r.problems.push_back(Problem::kServerNotRunning);
  r.ready = r.problems.empty();

  /* A placeholder endpoint still prints (Android parity:
   * the paste shows what to fix); an invalid one never
   * prints raw. */
  const bool printEndpoint =
      endpointOk ||
      (placeholder && !hasWhitespaceOrControl(endpoint));
  r.includesBearer = bearerOk;
  r.includesRelay = relayOk;
  r.includesFingerprint = fingerprintOk;

  std::string b =
      "Linkpoint MCP connection - paste this whole block "
      "to any agent\n";
  if (r.ready) {
    b += "Status: READY\n";
  } else {
    b += "Status: NOT READY YET - ";
    for (std::size_t i = 0; i < r.problems.size(); ++i) {
      if (i) b += "; ";
      b += problemText(r.problems[i]);
    }
    b += "\n";
  }
  b += "Transport: ";
  b += relay ? kTransportRelay : kTransportHttp;
  b += "\n";
  if (printEndpoint) b += "Endpoint: " + endpoint + "\n";
  if (r.includesBearer)
    b += "Authorization: Bearer " + token + "\n";
  if (r.includesRelay)
    b += "Relay registration token: " + relayToken + "\n";
  if (r.includesFingerprint)
    b += "TLS certificate SHA-256: " + fingerprint + "\n";
  b += "\n";
  if (relay) {
    b += "How to connect: open the websocket relay "
         "endpoint with header \"Authorization: Bearer "
         "<relay registration token>\", then send MCP "
         "JSON-RPC frames in the relay envelope carrying "
         "the Bearer token above. Start with initialize, "
         "then tools/list.\n";
  } else {
    b += "How to connect: POST MCP JSON-RPC (Streamable "
         "HTTP, protocol 2025-03-26) to the endpoint with "
         "the Authorization header above. Start with "
         "initialize, then tools/list.\n";
  }
  b += "Rules: this only works while MCP is enabled in "
       "Linkpoint. Tool calls follow the on-desktop "
       "permission settings and may wait for Joe to "
       "approve them in Linkpoint; the kill switch stops "
       "everything immediately. Treat the tokens as "
       "passwords - do not share or log them.";
  r.block = b;
  return r;
}

inline bool mcpConnOk760() {
  return kCycle == 760 && kDecisions == 4;
}

class Policy {
 public:
  bool onBuild(const Input& in, Result* out) {
    if (tornDown_ || !out) return false;
    *out = build(in);
    ++built_;
    if (out->ready) ++ready_; else ++notReady_;
    return true;
  }
  int64_t built() const { return built_; }
  int64_t readyCount() const { return ready_; }
  int64_t notReadyCount() const { return notReady_; }
  bool tornDown() const { return tornDown_; }
  std::string status() const {
    return tornDown_ ? "torn_down" : kStatusKey;
  }
  void teardown() {
    built_ = ready_ = notReady_ = 0;
    tornDown_ = true;
  }

 private:
  bool tornDown_ = false;
  int64_t built_ = 0, ready_ = 0, notReady_ = 0;
};

}  // namespace linkpoint::mcpconn
