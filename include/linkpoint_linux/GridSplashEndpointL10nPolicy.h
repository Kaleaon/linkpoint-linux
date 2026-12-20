/* GridSplashEndpointL10nPolicy — c805.
 * Origin: Android 69c54c16 "i18n(shell):
 * localize grid-splash endpoint labels"
 * (sole commit of Android
 * c5e2ceba..69c54c16 = 1c/12f exact via PAT
 * compare; Apple 9555a89a..6b98e27e chat
 * history/labels queued). Android exact:
 * GridSplashPanel GridInfoDetails hardcoded
 * "Login URI" / "Splash URL" /
 * "Destinations"; all three now resolve
 * through shell_grid_splash_endpoint_*
 * keys in 11 locales. Login row always
 * shows grid.loginUrl; splash/destinations
 * rows are links (stable testTags
 * grid_info_splash_link /
 * grid_info_destinations_link) when the
 * sanitized URL is non-empty, else an
 * em-dash value row. Linux gap
 * grep-verified at fcf38495: none of the
 * three keys existed. Translated to Linux
 * parameters: Qt6 desktop, mouse+keyboard,
 * multi-window, Filament Vulkan over base
 * linuxX64/linuxArm64 C ABI; grid info is a
 * Qt details pane, URLs open via the
 * desktop handler, the KEY + row contract
 * is shared. URL sanitization itself stays
 * base-side (sanitizeOptionalHttpUrl); this
 * policy consumes the sanitized result.
 *
 * D-C805-1 catalogue: exactly 3 keys, all
 *   new x11, KEY-only, sorted, zero args:
 *   shell_grid_splash_endpoint_destinations,
 *   shell_grid_splash_endpoint_login_uri,
 *   shell_grid_splash_endpoint_splash_url;
 *   no English literal in shell, help /
 *   sign-up / reset-password keys are NOT
 *   duplicated here (earlier cycles).
 * D-C805-2 login row: always present,
 *   label resolved verbatim when non-blank,
 *   missing locale shows the KEY itself;
 *   value is the grid login URL verbatim
 *   (never localized, never announced),
 *   never a link row, blank stays blank
 *   (Android shows grid.loginUrl as-is).
 * D-C805-3 splash/destinations rows:
 *   non-blank sanitized URL is a link row
 *   with value verbatim; blank/absent is a
 *   value row showing the em dash, no
 *   link. Label rule as D-C805-2; a
 *   whitespace-only URL is not a link.
 * D-C805-4 consumer: stable Qt objectNames
 *   grid_info_login_uri /
 *   grid_info_splash_link /
 *   grid_info_destinations_link never
 *   localized (link names match Android
 *   testTags); polite AT-SPI announcement
 *   is the label alone, URL never spoken;
 *   counters per endpoint plus unknown-key;
 *   teardown clears counters and refuses
 *   until re-created.
 * Defects not copied: hardcoded English
 * Login URI/Splash URL/Destinations
 * literals; English masking a missing
 * locale; blank URL rendered as a link;
 * em dash dropped for absent endpoints;
 * URL localized or announced; duplicate
 * help/sign-up/reset keys; localized
 * objectNames.
 */
#pragma once
#include <cstdint>
#include <cstring>
#include <string>

namespace linkpoint::gridsplashendpoint {

inline constexpr int kCycle = 805;
inline constexpr int kDecisions = 4;
inline constexpr int kKeyCount = 3;
inline constexpr int kNewKeyCount = 3;
inline constexpr int kLocaleCount = 11;
inline constexpr const char* kDestinationsKey =
    "shell_grid_splash_endpoint_destinations";
inline constexpr const char* kLoginUriKey =
    "shell_grid_splash_endpoint_login_uri";
inline constexpr const char* kSplashUrlKey =
    "shell_grid_splash_endpoint_splash_url";
inline constexpr const char* kBlankValue =
    "\xe2\x80\x94"; /* em dash, as Android */
inline constexpr const char* kStatusObjectName =
    "grid_splash_endpoint_l10n_status";
inline constexpr const char* kStatusKey =
    "shell.grid_splash_endpoint.l10n_status";
inline constexpr const char* kUnknownKey =
    "grid_splash_endpoint_l10n_unknown_key";

enum class Endpoint : int {
  kDestinations = 0, kLoginUri = 1,
  kSplashUrl = 2
};

inline bool isKnownKey(const char* key) {
  return key &&
         (std::strcmp(key, kDestinationsKey) == 0 ||
          std::strcmp(key, kLoginUriKey) == 0 ||
          std::strcmp(key, kSplashUrlKey) == 0);
}
inline const char* keyFor(Endpoint e) {
  switch (e) {
    case Endpoint::kDestinations:
      return kDestinationsKey;
    case Endpoint::kLoginUri: return kLoginUriKey;
    case Endpoint::kSplashUrl: return kSplashUrlKey;
  }
  return kUnknownKey;
}
/* D-C805-4: stable, never localized. */
inline const char* objectNameFor(Endpoint e) {
  switch (e) {
    case Endpoint::kDestinations:
      return "grid_info_destinations_link";
    case Endpoint::kLoginUri:
      return "grid_info_login_uri";
    case Endpoint::kSplashUrl:
      return "grid_info_splash_link";
  }
  return kStatusObjectName;
}

inline bool blank(const std::string& s) {
  for (char c : s)
    if (c != ' ' && c != '\t' && c != '\r' &&
        c != '\n' && c != '\f' && c != '\v')
      return false;
  return true;
}

struct Row {
  std::string label;
  std::string value;
  const char* key = kUnknownKey;
  const char* objectName = kStatusObjectName;
  bool valid = false;
  bool keyShown = false; /* locale missing */
  bool isLink = false;
  /* D-C805-4: label alone, URL never spoken. */
  std::string announcement() const {
    return label;
  }
};

inline Row endpointRow(Endpoint e,
                       const std::string& resolved,
                       const std::string& url) {
  Row out;
  out.key = keyFor(e);
  out.objectName = objectNameFor(e);
  out.valid = true;
  if (!blank(resolved)) {
    out.label = resolved;
  } else {
    out.label = out.key;
    out.keyShown = true;
  }
  if (e == Endpoint::kLoginUri) {
    /* D-C805-2: verbatim, never a link. */
    out.value = url;
    return out;
  }
  /* D-C805-3: link iff sanitized URL present. */
  if (!blank(url)) {
    out.value = url;
    out.isLink = true;
  } else {
    out.value = kBlankValue;
  }
  return out;
}

class Policy {
 public:
  Row row(Endpoint e, const std::string& resolved,
          const std::string& url) {
    if (tornDown_) return refused();
    switch (e) {
      case Endpoint::kDestinations: ++dest_; break;
      case Endpoint::kLoginUri: ++login_; break;
      case Endpoint::kSplashUrl: ++splash_; break;
    }
    return endpointRow(e, resolved, url);
  }
  const char* resolveKey(const char* key) {
    if (tornDown_ || !isKnownKey(key)) {
      if (!tornDown_) ++unknown_;
      return key ? key : kUnknownKey;
    }
    return key;
  }
  int64_t destinationsCount() const { return dest_; }
  int64_t loginCount() const { return login_; }
  int64_t splashCount() const { return splash_; }
  int64_t unknown() const { return unknown_; }
  bool tornDown() const { return tornDown_; }
  std::string status() const {
    return tornDown_ ? "torn_down" : kStatusKey;
  }
  void teardown() {
    dest_ = login_ = splash_ = unknown_ = 0;
    tornDown_ = true;
  }

 private:
  Row refused() {
    Row out;
    out.label = kUnknownKey;
    out.keyShown = true;
    return out;
  }
  bool tornDown_ = false;
  int64_t dest_ = 0, login_ = 0;
  int64_t splash_ = 0, unknown_ = 0;
};

inline bool gridSplashEndpointOk805() {
  Policy p;
  auto login = p.row(Endpoint::kLoginUri,
                     "Login-URI",
                     "https://login.example/");
  auto loginKey =
      endpointRow(Endpoint::kLoginUri, " ", "");
  auto splash = p.row(Endpoint::kSplashUrl,
                      "Splash-URL",
                      "https://splash.example/");
  auto splashBlank =
      endpointRow(Endpoint::kSplashUrl, "", " \t");
  auto dest = p.row(Endpoint::kDestinations,
                    "Ziele", "");
  auto destLink = endpointRow(
      Endpoint::kDestinations, "Ziele",
      "https://dest.example/");
  return kCycle == 805 && kDecisions == 4 &&
         kKeyCount == 3 && kNewKeyCount == 3 &&
         kLocaleCount == 11 &&
         isKnownKey(kDestinationsKey) &&
         isKnownKey(kLoginUriKey) &&
         isKnownKey(kSplashUrlKey) &&
         !isKnownKey(
             "shell_grid_splash_endpoint_help") &&
         std::strcmp(kDestinationsKey,
                     kLoginUriKey) < 0 &&
         std::strcmp(kLoginUriKey,
                     kSplashUrlKey) < 0 &&
         login.valid && !login.keyShown &&
         !login.isLink &&
         login.label == "Login-URI" &&
         login.value == "https://login.example/" &&
         login.announcement() == "Login-URI" &&
         std::strcmp(login.objectName,
                     "grid_info_login_uri") == 0 &&
         loginKey.keyShown &&
         loginKey.label == kLoginUriKey &&
         loginKey.value.empty() &&
         splash.isLink &&
         splash.value == "https://splash.example/" &&
         std::strcmp(splash.objectName,
                     "grid_info_splash_link") == 0 &&
         splashBlank.keyShown &&
         splashBlank.label == kSplashUrlKey &&
         !splashBlank.isLink &&
         splashBlank.value == kBlankValue &&
         !dest.isLink && dest.value == kBlankValue &&
         destLink.isLink &&
         std::strcmp(destLink.objectName,
                     "grid_info_destinations_link") ==
             0 &&
         p.loginCount() == 1 &&
         p.splashCount() == 1 &&
         p.destinationsCount() == 1 &&
         p.unknown() == 0;
}

}  // namespace linkpoint::gridsplashendpoint
