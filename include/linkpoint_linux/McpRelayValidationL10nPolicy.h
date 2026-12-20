/* McpRelayValidationL10nPolicy - c838.
 * Origin: Android ddeabf2b..24cffd6e
 * (10c/78f); newest 24cffd6e typed
 * MCP URL validation reasons: core
 * McpUrlValidation.Invalid carries a
 * typed McpUrlValidationReason kind
 * (14 reasons) + optional detail,
 * English reason kept as test/log/
 * exception seam only; consumers map
 * kinds through 15 new
 * mcp_bridge_relay_validation_* keys
 * x11 locales (blocked non-public
 * host detail passes through a %1$s
 * template). Relay token failures
 * typed TokenTooShort /
 * TokenMatchesBearer, 2 new
 * mcp_bridge_relay_token_* keys.
 * Linux gap grep-verified: none of
 * the 17 keys in this tree.
 * Translated to Linux parameters:
 * Qt6 desktop MCP control center +
 * relay status (mouse+keyboard,
 * multi-window), AT-SPI polite field
 * error, stable unlocalized
 * objectName, Filament Vulkan over
 * base linuxX64/linuxArm64 C ABI.
 * No Compose stringResource surface
 * copied.
 *
 * D-C838-1 catalogue: 17 keys x11
 *   KEY-only sorted (2 token + 15
 *   validation, mcp_bridge_relay_
 *   prefixed). Only
 *   validation_blocked_non_public_
 *   host_detail carries %1$s, exactly
 *   once; all others no conversion.
 *   Malformed template invalid, never
 *   half-formatted. No English
 *   production default.
 * D-C838-2 reason selection mirrors
 *   Android: 14 typed reasons map
 *   1:1 to validation keys, except
 *   BLOCKED_NON_PUBLIC_HOST with a
 *   non-blank detail selects the
 *   _detail key (detail verbatim
 *   single-pass), blank/absent detail
 *   selects the plain blocked key.
 *   BLOCKED_METADATA_HOST is its own
 *   key, never the detail template.
 * D-C838-3 token failures are typed,
 *   never free-text Detail: too-short
 *   (registration token < 16 chars)
 *   and matches-bearer select their
 *   own keys; Detail carries only
 *   pre-localized off-scope labels.
 * D-C838-4 consumer: missing/blank
 *   template or unknown locale shows
 *   the KEY itself, never the English
 *   seam; stable objectName
 *   mcp_bridge_relay_validation_error;
 *   polite AT-SPI announcement,
 *   counters renders/refusals/
 *   key-shown; teardown refuses.
 * Defects not copied: hardcoded
 * English validation/token prose in
 * localized UI, English seam shown
 * to users, localized objectNames.
 */
#pragma once
#include <array>
#include <cstdint>
#include <cstring>
#include <optional>
#include <string>

namespace linkpoint::mcprelayvalidation {

inline constexpr int kCycle = 838;
inline constexpr int kDecisions = 4;
inline constexpr int kKeyCount = 17;
inline constexpr int kLocaleCount = 11;
inline constexpr int kReasonCount = 14;
inline constexpr int kMinTokenLength = 16;
inline constexpr const char* kObjectName =
    "mcp_bridge_relay_validation_error";

inline constexpr std::array<const char*, 11> kLocales = {
    "en", "ar", "de", "es", "fr", "it",
    "ja", "ko", "pt-rBR", "ru", "zh-rCN"};
inline constexpr std::array<const char*, 17> kKeys = {
    "mcp_bridge_relay_token_matches_bearer",
    "mcp_bridge_relay_token_too_short",
    "mcp_bridge_relay_validation_blocked_metadata_host",
    "mcp_bridge_relay_validation_blocked_non_public_host",
    "mcp_bridge_relay_validation_blocked_non_public_host_detail",
    "mcp_bridge_relay_validation_public_credentials",
    "mcp_bridge_relay_validation_public_empty",
    "mcp_bridge_relay_validation_public_host_missing",
    "mcp_bridge_relay_validation_public_malformed",
    "mcp_bridge_relay_validation_public_plain_http",
    "mcp_bridge_relay_validation_public_scheme",
    "mcp_bridge_relay_validation_relay_credentials",
    "mcp_bridge_relay_validation_relay_empty",
    "mcp_bridge_relay_validation_relay_host_missing",
    "mcp_bridge_relay_validation_relay_malformed",
    "mcp_bridge_relay_validation_relay_plain_ws",
    "mcp_bridge_relay_validation_relay_scheme"};

enum class Kind {
  TokenMatchesBearer,
  TokenTooShort,
  BlockedMetadataHost,
  BlockedNonPublicHost,
  BlockedNonPublicHostDetail,
  PublicCredentials,
  PublicEmpty,
  PublicHostMissing,
  PublicMalformed,
  PublicPlainHttp,
  PublicScheme,
  RelayCredentials,
  RelayEmpty,
  RelayHostMissing,
  RelayMalformed,
  RelayPlainWs,
  RelayScheme
};
// Typed core reasons, Android order.
enum class Reason {
  RelayEmpty,
  RelayMalformed,
  RelayScheme,
  RelayCredentials,
  RelayHostMissing,
  RelayPlainWs,
  PublicEmpty,
  PublicMalformed,
  PublicScheme,
  PublicCredentials,
  PublicHostMissing,
  PublicPlainHttp,
  BlockedMetadataHost,
  BlockedNonPublicHost
};
enum class TokenFailure { TooShort, MatchesBearer };

inline bool blank(const std::string& s) {
  return s.find_first_not_of(" \t\r\n\f\v") ==
         std::string::npos;
}
inline bool knownLocale(const std::string& locale) {
  for (const char* l : kLocales)
    if (locale == l) return true;
  return false;
}
inline Kind reasonKind(Reason r, bool hasDetail) {
  switch (r) {
    case Reason::RelayEmpty: return Kind::RelayEmpty;
    case Reason::RelayMalformed:
      return Kind::RelayMalformed;
    case Reason::RelayScheme: return Kind::RelayScheme;
    case Reason::RelayCredentials:
      return Kind::RelayCredentials;
    case Reason::RelayHostMissing:
      return Kind::RelayHostMissing;
    case Reason::RelayPlainWs: return Kind::RelayPlainWs;
    case Reason::PublicEmpty: return Kind::PublicEmpty;
    case Reason::PublicMalformed:
      return Kind::PublicMalformed;
    case Reason::PublicScheme: return Kind::PublicScheme;
    case Reason::PublicCredentials:
      return Kind::PublicCredentials;
    case Reason::PublicHostMissing:
      return Kind::PublicHostMissing;
    case Reason::PublicPlainHttp:
      return Kind::PublicPlainHttp;
    case Reason::BlockedMetadataHost:
      return Kind::BlockedMetadataHost;
    case Reason::BlockedNonPublicHost:
      return hasDetail ? Kind::BlockedNonPublicHostDetail
                       : Kind::BlockedNonPublicHost;
  }
  return Kind::RelayMalformed;
}
inline Kind tokenKind(TokenFailure f) {
  return f == TokenFailure::TooShort
             ? Kind::TokenTooShort
             : Kind::TokenMatchesBearer;
}
inline bool tokenTooShort(std::size_t length) {
  return length < static_cast<std::size_t>(kMinTokenLength);
}
inline int argCount(Kind k) {
  return k == Kind::BlockedNonPublicHostDetail ? 1 : 0;
}
inline bool validTemplate(const std::string& t, int n) {
  if (blank(t)) return false;
  int seen = 0;
  for (std::size_t i = 0; i < t.size(); ++i) {
    if (t[i] != '%') continue;
    if (i + 3 >= t.size() || t[i + 1] != '1' ||
        t[i + 2] != '$' || t[i + 3] != 's')
      return false;
    if (++seen > 1) return false;
    i += 3;
  }
  return seen == n;
}
inline std::string substitute(const std::string& t,
                              const std::string& arg) {
  std::string out;
  for (std::size_t i = 0; i < t.size();) {
    if (t[i] == '%' && i + 3 < t.size() &&
        t[i + 1] == '1' && t[i + 2] == '$' &&
        t[i + 3] == 's') {
      out += arg;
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
      const std::string& locale, Kind kind,
      const std::string& detail, const std::string& tmpl) {
    if (tornDown_ ||
        (kind == Kind::BlockedNonPublicHostDetail &&
         blank(detail))) {
      ++refusals_;
      return std::nullopt;
    }
    const char* key = kKeys[static_cast<int>(kind)];
    if (!knownLocale(locale) || blank(tmpl)) {
      ++renders_;
      ++keyShown_;
      return std::string(key);
    }
    if (!validTemplate(tmpl, argCount(kind))) {
      ++refusals_;
      return std::nullopt;
    }
    ++renders_;
    return substitute(tmpl, detail);
  }
  std::optional<std::string> validation(
      const std::string& locale, Reason reason,
      const std::string& detail, const std::string& tmpl) {
    return render(locale,
                  reasonKind(reason, !blank(detail)),
                  detail, tmpl);
  }
  std::optional<std::string> token(
      const std::string& locale, TokenFailure failure,
      const std::string& tmpl) {
    return render(locale, tokenKind(failure), "", tmpl);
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

inline bool mcpRelayValidationOk838() {
  Policy p;
  auto empty = p.validation("en", Reason::RelayEmpty, "",
                            "Enter a wss:// relay URL.");
  auto plainWs = p.validation(
      "de", Reason::RelayPlainWs, "",
      "Plain ws:// only on loopback.");
  auto blocked = p.validation(
      "en", Reason::BlockedNonPublicHost,
      "Blocked host 127.0.0.1 %1$s", "%1$s");
  auto blockedPlain = p.validation(
      "en", Reason::BlockedNonPublicHost, "  ",
      "Blocked non-public relay host.");
  auto metadata = p.validation(
      "ja", Reason::BlockedMetadataHost, "169.254.169.254",
      "Blocked metadata host.");
  auto tooShort = p.token("en", TokenFailure::TooShort,
                          "Token at least 16 characters.");
  auto matches = p.token("fr",
                         TokenFailure::MatchesBearer,
                         "Token must be separate.");
  auto missing = p.validation("ja", Reason::PublicEmpty,
                              "", " ");
  auto unknown = p.token("xx", TokenFailure::TooShort,
                         "Token at least 16 characters.");
  auto malformed = p.validation("en", Reason::RelayScheme,
                                "", "Scheme %1$s");
  auto malformedDetail = p.validation(
      "en", Reason::BlockedNonPublicHost, "host", "Blocked");
  bool ordered = true;
  for (int i = 1; i < kKeyCount; ++i)
    ordered = ordered &&
              std::strcmp(kKeys[i - 1], kKeys[i]) < 0;
  const int r = p.renders(), f = p.refusals(),
            ks = p.keyShown();
  p.teardown();
  auto after = p.token("en", TokenFailure::TooShort, "x");
  return kCycle == 838 && kDecisions == 4 &&
         kKeyCount == 17 && kLocaleCount == 11 &&
         kReasonCount == 14 && kMinTokenLength == 16 &&
         ordered && tokenTooShort(15) &&
         !tokenTooShort(16) &&
         reasonKind(Reason::BlockedNonPublicHost, true) ==
             Kind::BlockedNonPublicHostDetail &&
         reasonKind(Reason::BlockedNonPublicHost, false) ==
             Kind::BlockedNonPublicHost &&
         empty && plainWs && blocked &&
         *blocked == "Blocked host 127.0.0.1 %1$s" &&
         blockedPlain && metadata &&
         *metadata == "Blocked metadata host." &&
         tooShort && matches && missing &&
         *missing == kKeys[6] && unknown &&
         *unknown == kKeys[1] && !malformed &&
         !malformedDetail && r == 9 && f == 2 && ks == 2 &&
         !after;
}

}  // namespace linkpoint::mcprelayvalidation
