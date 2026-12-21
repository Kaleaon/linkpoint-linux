/* UuidClipClassifiedTitleL10nPolicy - c846.
 * Origin: Android 4474993e "feat(i18n):
 * localized UUID clip labels and
 * classified-ad fallback title". The
 * upload-receipt copy action labelled
 * its clip "Asset UUID", the profile
 * copy action labelled its clip
 * "Resident UUID", and a classified
 * saved with a blank title fell back
 * to English "Classified Ad" -- all
 * hardcoded. Asset clip now reuses
 * inventory_properties_asset_uuid;
 * resident clip + fallback title use
 * new social_profile_resident_uuid_
 * clip_label and social_profile_
 * classified_ad_default_title keys,
 * all 11 locales, sorted, English
 * byte-identical to previous strings.
 * Linux gap grep-verified: none of
 * the three keys in this tree.
 * Translated to Linux parameters:
 * Qt6 desktop QClipboard plain-text
 * clip label (mouse+keyboard, X11/
 * Wayland selection owner), profile
 * dialog + classifieds list, stable
 * unlocalized objectNames, AT-SPI
 * polite announcement, base linuxX64/
 * linuxArm64 C ABI. No Compose/
 * ClipData surface copied; clipboard
 * plumbing is the Qt mount's (U-66).
 *
 * D-C846-1 asset clip: label is the
 *   caller-resolved reused key
 *   inventory_properties_asset_uuid
 *   (no new key minted for it);
 *   payload is the UUID verbatim,
 *   refused whole if not canonical
 *   8-4-4-4-12 hex form.
 * D-C846-2 resident clip: label is
 *   caller-resolved new key
 *   social_profile_resident_uuid_
 *   clip_label (x11, sorted); same
 *   verbatim-payload / refusal rule.
 *   The two labels never substitute
 *   for each other.
 * D-C846-3 classified title: input
 *   trimmed; non-blank trimmed title
 *   preserved verbatim; blank input
 *   renders caller-resolved new key
 *   social_profile_classified_ad_
 *   default_title (x11, sorted).
 * D-C846-4 consumer/fallback: blank
 *   or '%'-bearing label/title, or
 *   unknown locale, shows the KEY
 *   itself -- never the English seam
 *   strings, which exist here only
 *   as byte-identical test seams.
 *   objectNames asset_uuid_copy /
 *   resident_uuid_copy /
 *   classified_title; counters asset/
 *   resident/default/preserved/key-
 *   shown/refusals; teardown refuses.
 * Defects not copied: hardcoded
 * English clip labels and fallback
 * title reaching non-English UI.
 */
#pragma once
#include <array>
#include <cstdint>
#include <cstring>
#include <optional>
#include <string>

namespace linkpoint::uuidclipclassified {

inline constexpr int kCycle = 846;
inline constexpr int kDecisions = 4;
inline constexpr int kNewKeyCount = 2;
inline constexpr int kKeyCount = 3;
inline constexpr int kLocaleCount = 11;
inline constexpr const char* kAssetKey =
    "inventory_properties_asset_uuid";
inline constexpr const char* kResidentKey =
    "social_profile_resident_uuid_clip_label";
inline constexpr const char* kClassifiedKey =
    "social_profile_classified_ad_default_title";
inline constexpr const char* kEnglishResidentSeam =
    "Resident UUID";
inline constexpr const char* kEnglishClassifiedSeam =
    "Classified Ad";
inline constexpr std::array<const char*, 11> kLocales = {
    "en", "ar", "de", "es", "fr", "it",
    "ja", "ko", "pt-rBR", "ru", "zh-rCN"};
// Sorted key order as landed in catalogs.
inline constexpr std::array<const char*, 3> kKeys = {
    kAssetKey, kClassifiedKey, kResidentKey};
inline constexpr std::array<const char*, 3> kObjectNames = {
    "asset_uuid_copy", "resident_uuid_copy",
    "classified_title"};

enum class ClipKind : int { Asset = 0, Resident = 1 };

struct Clip {
  std::string label;
  std::string payload;  // UUID verbatim
};

inline bool blank(const std::string& s) {
  return s.find_first_not_of(" \t\r\n\f\v") ==
         std::string::npos;
}
inline std::string trim(const std::string& s) {
  const auto b = s.find_first_not_of(" \t\r\n\f\v");
  if (b == std::string::npos) return "";
  const auto e = s.find_last_not_of(" \t\r\n\f\v");
  return s.substr(b, e - b + 1);
}
inline bool knownLocale(const std::string& locale) {
  for (const char* l : kLocales)
    if (locale == l) return true;
  return false;
}
inline bool canonicalUuid(const std::string& s) {
  if (s.size() != 36) return false;
  for (std::size_t i = 0; i < s.size(); ++i) {
    const bool hyphen = (i == 8 || i == 13 || i == 18 ||
                         i == 23);
    const char c = s[i];
    const bool hex = (c >= '0' && c <= '9') ||
                     (c >= 'a' && c <= 'f') ||
                     (c >= 'A' && c <= 'F');
    if (hyphen ? c != '-' : !hex) return false;
  }
  return true;
}

class Policy {
 public:
  // D-C846-1/2: localized clip label, verbatim UUID.
  std::optional<Clip> clip(ClipKind kind,
                           const std::string& locale,
                           const std::string& label,
                           const std::string& uuid) {
    if (tornDown_ || !canonicalUuid(uuid)) {
      ++refusals_;
      return std::nullopt;
    }
    const char* key = kind == ClipKind::Asset
                          ? kAssetKey
                          : kResidentKey;
    if (kind == ClipKind::Asset) ++assetClips_;
    else ++residentClips_;
    return Clip{resolve(locale, label, key), uuid};
  }

  // D-C846-3: trimmed title, blank -> default-title key.
  std::optional<std::string> classifiedTitle(
      const std::string& locale,
      const std::string& input,
      const std::string& defaultLabel) {
    if (tornDown_) {
      ++refusals_;
      return std::nullopt;
    }
    const std::string t = trim(input);
    if (!t.empty()) {
      ++preservedTitles_;
      return t;
    }
    ++defaultTitles_;
    return resolve(locale, defaultLabel, kClassifiedKey);
  }

  void teardown() { tornDown_ = true; }
  int assetClips() const { return assetClips_; }
  int residentClips() const { return residentClips_; }
  int defaultTitles() const { return defaultTitles_; }
  int preservedTitles() const { return preservedTitles_; }
  int keyShown() const { return keyShown_; }
  int refusals() const { return refusals_; }

 private:
  std::string resolve(const std::string& locale,
                      const std::string& label,
                      const char* key) {
    if (!knownLocale(locale) || blank(label) ||
        label.find('%') != std::string::npos) {
      ++keyShown_;
      return key;
    }
    return label;
  }
  bool tornDown_ = false;
  int assetClips_ = 0, residentClips_ = 0;
  int defaultTitles_ = 0, preservedTitles_ = 0;
  int keyShown_ = 0, refusals_ = 0;
};

inline bool uuidClipClassifiedOk846() {
  Policy p;
  const std::string uuid =
      "123e4567-e89b-12d3-a456-426614174000";
  auto asset = p.clip(ClipKind::Asset, "de",
                      "Asset-UUID", uuid);
  auto resident = p.clip(ClipKind::Resident, "de",
                         "Bewohner-UUID", uuid);
  auto badUuid = p.clip(ClipKind::Asset, "de", "x",
                        "not-a-uuid");
  auto blankLabel = p.clip(ClipKind::Resident, "de",
                           "  ", uuid);
  auto unknown = p.clip(ClipKind::Asset, "xx",
                        "Asset-UUID", uuid);
  auto pct = p.clip(ClipKind::Resident, "de",
                    "UUID %1$s", uuid);
  auto kept = p.classifiedTitle("de", "  Verkauf  ",
                                "Kleinanzeige");
  auto blankTitle = p.classifiedTitle("de", "   ",
                                      "Kleinanzeige");
  auto blankDefault = p.classifiedTitle("de", "", " ");
  const int ac = p.assetClips(), rc = p.residentClips(),
            dt = p.defaultTitles(),
            pt = p.preservedTitles(), ks = p.keyShown(),
            rf = p.refusals();
  p.teardown();
  auto after = p.classifiedTitle("de", "", "x");
  return kCycle == 846 && kDecisions == 4 &&
         kNewKeyCount == 2 && kKeyCount == 3 &&
         kLocaleCount == 11 &&
         std::strcmp(kKeys[0], kAssetKey) == 0 &&
         std::strcmp(kKeys[1], kClassifiedKey) == 0 &&
         std::strcmp(kKeys[2], kResidentKey) == 0 &&
         asset && asset->label == "Asset-UUID" &&
         asset->payload == uuid && resident &&
         resident->label == "Bewohner-UUID" &&
         resident->payload == uuid && !badUuid &&
         blankLabel && blankLabel->label == kResidentKey &&
         unknown && unknown->label == kAssetKey && pct &&
         pct->label == kResidentKey && kept &&
         *kept == "Verkauf" && blankTitle &&
         *blankTitle == "Kleinanzeige" && blankDefault &&
         *blankDefault == kClassifiedKey &&
         std::string(kEnglishResidentSeam) ==
             "Resident UUID" &&
         std::string(kEnglishClassifiedSeam) ==
             "Classified Ad" &&
         ac == 2 && rc == 3 && dt == 2 && pt == 1 &&
         ks == 4 && rf == 1 && !after;
}

}  // namespace linkpoint::uuidclipclassified
