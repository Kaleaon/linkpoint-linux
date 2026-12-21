/* McpRelayStatusL10nPolicy - c842.
 * Origin: queued Android
 * 97b913b3d9178395fb62d94c29b093b0bedb73e2
 * "feat(i18n): typed MCP relay
 * status, localized at consumers"
 * (in e3a9e266..97b913b3, queued
 * since c837). Relay client has no
 * Context, so it published hardcoded
 * English statusText and every
 * consumer showed that English inside
 * localized templates. Now
 * McpRelayConnectionState also carries
 * sealed McpRelayStatus (Off /
 * Connecting / Connected /
 * Disconnected / ClosedRetry(code,
 * delay) / ReconnectingRetry(detail,
 * delay) / Detail(text)); statusText
 * keeps exact historical English via
 * englishText() as test/log seam.
 * Consumers map typed status through
 * 6 mcp_bridge_relay_status_* keys
 * x11 locales sorted; notification +
 * control-center summary + relay
 * field all use the mapping. Custom
 * statusText with no typed status
 * still wins over the Off label.
 * HTTP 302 relay test asserts typed
 * ReconnectingRetry detail "HTTP 302"
 * and statusText == englishText().
 * Linux gap grep-verified: the 6 keys
 * appear only as a queued mention in
 * c837 policy/docs.
 * Translated to Linux parameters:
 * Qt6 desktop MCP control center +
 * relay status (mouse+keyboard,
 * multi-window), AT-SPI polite status,
 * stable unlocalized objectName,
 * Filament Vulkan over base
 * linuxX64/linuxArm64 C ABI. No
 * Compose/Context surface copied.
 *
 * D-C842-1 catalogue: 6 keys x11
 *   KEY-only sorted. closed_retry
 *   carries %1$d + %2$d, reconnecting_
 *   retry %1$s + %2$d, each exactly
 *   once in order; connected /
 *   connecting / disconnected / off
 *   no conversion. Malformed template
 *   invalid whole, never half-
 *   formatted. No English production
 *   default.
 * D-C842-2 typed status: 7 kinds as
 *   Android. ClosedRetry code verbatim
 *   integer, ReconnectingRetry detail
 *   non-blank verbatim single-pass
 *   (a detail "%1$s" stays literal);
 *   delay seconds must lie in the
 *   scheduleReconnect coerce range
 *   2..30 (attempt capped at 5 gives
 *   2/2/4/8/16), outside refused.
 *   Detail carries an already-
 *   formatted message (core validation
 *   reason or pre-localized off-scope
 *   label) shown as-is, blank refused.
 * D-C842-3 Off precedence + seam:
 *   Off with a custom non-blank
 *   statusText other than the seam
 *   "Off" renders that custom text
 *   verbatim (test seams win); Off
 *   with seam/blank statusText renders
 *   the localized off key. englishSeam
 *   reproduces historical English for
 *   tests/logs only, never as the
 *   consumer default.
 * D-C842-4 consumer: one mapping for
 *   notification / control-center
 *   summary / relay field; missing/
 *   blank template or unknown locale
 *   shows the KEY itself; stable
 *   objectName mcp_bridge_relay_status,
 *   polite AT-SPI, counters renders/
 *   refusals/key-shown; teardown
 *   refuses.
 * Defects not copied: hardcoded
 * English status in localized UI,
 * blank custom Off label rendered
 * blank, blank Detail shown empty.
 */
#pragma once
#include <array>
#include <cstdint>
#include <cstring>
#include <optional>
#include <string>
#include <vector>

namespace linkpoint::mcprelaystatus {

inline constexpr int kCycle = 842;
inline constexpr int kDecisions = 4;
inline constexpr int kKeyCount = 6;
inline constexpr int kLocaleCount = 11;
inline constexpr int kKindCount = 7;
inline constexpr int kMinDelaySec = 2;
inline constexpr int kMaxDelaySec = 30;
inline constexpr int kMaxAttempt = 5;
inline constexpr const char* kObjectName =
    "mcp_bridge_relay_status";

inline constexpr std::array<const char*, 11> kLocales = {
    "en", "ar", "de", "es", "fr", "it",
    "ja", "ko", "pt-rBR", "ru", "zh-rCN"};
inline constexpr std::array<const char*, 6> kKeys = {
    "mcp_bridge_relay_status_closed_retry",
    "mcp_bridge_relay_status_connected",
    "mcp_bridge_relay_status_connecting",
    "mcp_bridge_relay_status_disconnected",
    "mcp_bridge_relay_status_off",
    "mcp_bridge_relay_status_reconnecting_retry"};

enum class Kind {
  Off,
  Connecting,
  Connected,
  Disconnected,
  ClosedRetry,
  ReconnectingRetry,
  Detail
};
// Catalogue index per kind; Detail has none (-1).
inline int keyIndex(Kind k) {
  switch (k) {
    case Kind::ClosedRetry: return 0;
    case Kind::Connected: return 1;
    case Kind::Connecting: return 2;
    case Kind::Disconnected: return 3;
    case Kind::Off: return 4;
    case Kind::ReconnectingRetry: return 5;
    case Kind::Detail: return -1;
  }
  return -1;
}

struct Status {
  Kind kind = Kind::Off;
  int code = 0;              // ClosedRetry
  long delaySec = 0;         // retry kinds
  std::string detail;        // ReconnectingRetry / Detail
  std::string statusText;    // seam / custom Off text
};

inline bool blank(const std::string& s) {
  return s.find_first_not_of(" \t\r\n\f\v") ==
         std::string::npos;
}
inline bool knownLocale(const std::string& locale) {
  for (const char* l : kLocales)
    if (locale == l) return true;
  return false;
}
// scheduleReconnect: attempt capped at 5,
// delay = (1 << (attempt-1)) coerced 2..30.
inline std::optional<long> retryDelaySec(int attempt) {
  if (attempt < 1) return std::nullopt;
  if (attempt > kMaxAttempt) attempt = kMaxAttempt;
  long d = 1L << (attempt - 1);
  if (d < kMinDelaySec) d = kMinDelaySec;
  if (d > kMaxDelaySec) d = kMaxDelaySec;
  return d;
}
inline bool validDelay(long delaySec) {
  return delaySec >= kMinDelaySec &&
         delaySec <= kMaxDelaySec;
}
// Historical English, test/log seam only.
inline std::string englishSeam(const Status& s) {
  switch (s.kind) {
    case Kind::Off: return "Off";
    case Kind::Connecting:
      return "Connecting to internet relay\xe2\x80\xa6";
    case Kind::Connected:
      return "Connected via encrypted WSS relay";
    case Kind::Disconnected: return "Disconnected";
    case Kind::ClosedRetry:
      return "Relay closed (" + std::to_string(s.code) +
             ") \xc2\xb7 retry in " +
             std::to_string(s.delaySec) + "s";
    case Kind::ReconnectingRetry:
      return "Reconnecting (" + s.detail +
             ")\xe2\x80\xa6 \xc2\xb7 retry in " +
             std::to_string(s.delaySec) + "s";
    case Kind::Detail: return s.detail;
  }
  return "";
}
// Expected conversions in order, e.g. {"%1$d","%2$d"}.
inline std::vector<std::string> conversions(Kind k) {
  switch (k) {
    case Kind::ClosedRetry: return {"%1$d", "%2$d"};
    case Kind::ReconnectingRetry: return {"%1$s", "%2$d"};
    default: return {};
  }
}
inline bool validTemplate(const std::string& t, Kind k) {
  if (blank(t)) return false;
  auto want = conversions(k);
  std::size_t next = 0;
  for (std::size_t i = 0; i < t.size(); ++i) {
    if (t[i] != '%') continue;
    if (next >= want.size() ||
        t.compare(i, want[next].size(), want[next]) != 0)
      return false;
    i += want[next].size() - 1;
    ++next;
  }
  return next == want.size();
}
inline std::string substitute(
    const std::string& t,
    const std::vector<std::string>& args) {
  std::string out;
  std::size_t next = 0;
  for (std::size_t i = 0; i < t.size();) {
    if (t[i] == '%' && next < args.size() && i + 3 < t.size() &&
        t[i + 2] == '$' &&
        (t[i + 3] == 's' || t[i + 3] == 'd')) {
      out += args[next++];
      i += 4;
    } else {
      out += t[i++];
    }
  }
  return out;
}

class Policy {
 public:
  std::optional<std::string> render(
      const std::string& locale, const Status& s,
      const std::string& tmpl) {
    if (tornDown_) {
      ++refusals_;
      return std::nullopt;
    }
    if (s.kind == Kind::Detail) {
      if (blank(s.detail)) {
        ++refusals_;
        return std::nullopt;
      }
      ++renders_;
      return s.detail;
    }
    if (s.kind == Kind::Off && !blank(s.statusText) &&
        s.statusText != "Off") {
      ++renders_;
      return s.statusText;
    }
    if ((s.kind == Kind::ClosedRetry ||
         s.kind == Kind::ReconnectingRetry) &&
        !validDelay(s.delaySec)) {
      ++refusals_;
      return std::nullopt;
    }
    if (s.kind == Kind::ReconnectingRetry &&
        blank(s.detail)) {
      ++refusals_;
      return std::nullopt;
    }
    const char* key = kKeys[keyIndex(s.kind)];
    if (!knownLocale(locale) || blank(tmpl)) {
      ++renders_;
      ++keyShown_;
      return std::string(key);
    }
    if (!validTemplate(tmpl, s.kind)) {
      ++refusals_;
      return std::nullopt;
    }
    std::vector<std::string> args;
    if (s.kind == Kind::ClosedRetry) {
      args = {std::to_string(s.code),
              std::to_string(s.delaySec)};
    } else if (s.kind == Kind::ReconnectingRetry) {
      args = {s.detail, std::to_string(s.delaySec)};
    }
    ++renders_;
    return substitute(tmpl, args);
  }

  void teardown() { tornDown_ = true; }
  bool tornDown() const { return tornDown_; }
  int renders() const { return renders_; }
  int refusals() const { return refusals_; }
  int keyShown() const { return keyShown_; }

 private:
  bool tornDown_ = false;
  int renders_ = 0;
  int refusals_ = 0;
  int keyShown_ = 0;
};

inline bool mcpRelayStatusOk842() {
  Policy p;
  Status off;
  off.statusText = "Off";
  auto offR = p.render("de", off, "Aus");
  Status custom;
  custom.statusText = "Off (scope)";
  auto customR = p.render("de", custom, "Aus");
  Status blankOff;
  auto blankOffR = p.render("de", blankOff, "Aus");
  Status conn;
  conn.kind = Kind::Connecting;
  auto connR = p.render("en", conn, "Connecting\xe2\x80\xa6");
  Status closed;
  closed.kind = Kind::ClosedRetry;
  closed.code = 1006;
  closed.delaySec = 4;
  auto closedR =
      p.render("en", closed, "Closed (%1$d) retry %2$ds");
  Status recon;
  recon.kind = Kind::ReconnectingRetry;
  recon.detail = "HTTP 302";
  recon.delaySec = 2;
  auto reconR =
      p.render("en", recon, "Reconnecting (%1$s) retry %2$ds");
  Status literal = recon;
  literal.detail = "%1$s";
  auto literalR =
      p.render("en", literal, "Reconnecting (%1$s) retry %2$ds");
  Status detail;
  detail.kind = Kind::Detail;
  detail.detail = "Off (loopback)";
  auto detailR = p.render("xx", detail, "");
  Status badDelay = closed;
  badDelay.delaySec = 31;
  auto badDelayR =
      p.render("en", badDelay, "Closed (%1$d) retry %2$ds");
  Status blankDetail;
  blankDetail.kind = Kind::Detail;
  blankDetail.detail = "  ";
  auto blankDetailR = p.render("en", blankDetail, "x");
  auto missing = p.render("ja", conn, " ");
  auto unknown = p.render("xx", conn, "Connecting");
  auto malformed = p.render("en", closed, "Closed %1$s %2$d");
  bool ordered = true;
  for (int i = 1; i < kKeyCount; ++i)
    ordered = ordered &&
              std::strcmp(kKeys[i - 1], kKeys[i]) < 0;
  const int r = p.renders(), f = p.refusals(),
            ks = p.keyShown();
  p.teardown();
  auto after = p.render("en", conn, "Connecting");
  return kCycle == 842 && kDecisions == 4 &&
         kKeyCount == 6 && kLocaleCount == 11 &&
         kKindCount == 7 && ordered &&
         retryDelaySec(1) == std::optional<long>(2) &&
         retryDelaySec(2) == std::optional<long>(2) &&
         retryDelaySec(3) == std::optional<long>(4) &&
         retryDelaySec(5) == std::optional<long>(16) &&
         retryDelaySec(9) == std::optional<long>(16) &&
         !retryDelaySec(0) &&
         englishSeam(recon) ==
             "Reconnecting (HTTP 302)\xe2\x80\xa6 "
             "\xc2\xb7 retry in 2s" &&
         offR && *offR == "Aus" && customR &&
         *customR == "Off (scope)" && blankOffR &&
         *blankOffR == "Aus" && connR && closedR &&
         *closedR == "Closed (1006) retry 4s" && reconR &&
         *reconR == "Reconnecting (HTTP 302) retry 2s" &&
         literalR &&
         *literalR == "Reconnecting (%1$s) retry 2s" &&
         detailR && *detailR == "Off (loopback)" &&
         !badDelayR && !blankDetailR && missing &&
         *missing == kKeys[2] && unknown &&
         *unknown == kKeys[2] && !malformed && r == 10 &&
         f == 3 && ks == 2 && !after;
}

}  // namespace linkpoint::mcprelaystatus
