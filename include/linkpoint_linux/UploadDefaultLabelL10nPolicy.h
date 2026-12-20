/* UploadDefaultLabelL10nPolicy - c839.
 * Origin: Android 24cffd6e..37b0f4cb
 * (1c/24f) 37b0f4cb "localized upload
 * default name/description and
 * thumbnail asset labels": upload
 * studio prefilled description with
 * hardcoded English and fell back to
 * a hardcoded English name when the
 * name field was blank; thumbnail
 * sheet named the uploaded texture
 * "<target> Thumbnail" with
 * description "Thumbnail for
 * <target>" in English. New keys
 * commerce_upload_default_asset_
 * description / _name and
 * thumbnail_upload_asset_name /
 * _description, x11 locales sorted,
 * English values byte-identical to
 * the previous literals. Apple
 * b279356a..b3ee779f s1667 is the
 * c838 typed-validation facet,
 * already landed on Linux.
 * Linux gap grep-verified: none of
 * the 4 keys in this tree (only the
 * legacy LP_UPLOAD_DEFAULT_
 * DESCRIPTION English macro).
 * Translated to Linux parameters:
 * Qt6 desktop upload studio +
 * thumbnail sheet (mouse+keyboard,
 * multi-window), stable unlocalized
 * objectNames, Filament Vulkan over
 * base linuxX64/linuxArm64 C ABI.
 * No Compose stringResource surface
 * copied.
 *
 * D-C839-1 catalogue: 4 keys x11
 *   KEY-only sorted (2 commerce_
 *   upload_default_* + 2 thumbnail_
 *   upload_*). Default name/
 *   description carry no conversion;
 *   both thumbnail templates carry
 *   %1$s exactly once. Malformed
 *   template invalid, never half-
 *   formatted. No English production
 *   default (legacy macro not used
 *   as a user-facing fallback).
 * D-C839-2 upload defaults mirror
 *   Android: description field seeds
 *   from the localized default;
 *   blank (whitespace-only) user
 *   name falls back to the localized
 *   default name, a non-blank user
 *   name is kept verbatim (untrimmed,
 *   template not consulted). Upload-
 *   bound name capped at 63 and
 *   description at 127 characters
 *   (Android take(63)/take(127)),
 *   capped on UTF-8 code-point
 *   boundaries, never splitting a
 *   sequence.
 * D-C839-3 thumbnail labels: name
 *   template argument is the target
 *   name capped at 48 characters
 *   (Android take(48)); description
 *   argument is the full target
 *   name. Argument verbatim single-
 *   pass ("%1$s" in a target name
 *   stays literal). Blank target
 *   name refused whole.
 * D-C839-4 consumer: missing/blank
 *   template or unknown locale shows
 *   the KEY itself; stable
 *   objectNames upload_asset_name_
 *   field / thumbnail_asset_name_
 *   label; counters renders/
 *   refusals/key-shown; teardown
 *   refuses.
 * Defects not copied: hardcoded
 * English defaults carried into
 * uploaded assets, blank-target
 * " Thumbnail" label, localized
 * objectNames.
 */
#pragma once
#include <array>
#include <cstdint>
#include <cstring>
#include <optional>
#include <string>

namespace linkpoint::uploaddefaultlabel {

inline constexpr int kCycle = 839;
inline constexpr int kDecisions = 4;
inline constexpr int kKeyCount = 4;
inline constexpr int kLocaleCount = 11;
inline constexpr int kNameCap = 63;
inline constexpr int kDescriptionCap = 127;
inline constexpr int kThumbnailTargetCap = 48;
inline constexpr const char* kUploadObjectName =
    "upload_asset_name_field";
inline constexpr const char* kThumbnailObjectName =
    "thumbnail_asset_name_label";

inline constexpr std::array<const char*, 11> kLocales = {
    "en", "ar", "de", "es", "fr", "it",
    "ja", "ko", "pt-rBR", "ru", "zh-rCN"};
inline constexpr std::array<const char*, 4> kKeys = {
    "commerce_upload_default_asset_description",
    "commerce_upload_default_asset_name",
    "thumbnail_upload_asset_description",
    "thumbnail_upload_asset_name"};

enum class Kind {
  DefaultDescription,
  DefaultName,
  ThumbnailDescription,
  ThumbnailName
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
inline int argCount(Kind k) {
  return (k == Kind::ThumbnailDescription ||
          k == Kind::ThumbnailName)
             ? 1
             : 0;
}
// Cap at n UTF-8 code points; continuation bytes
// (10xxxxxx) never start a counted character, so a
// sequence is never split.
inline std::string capChars(const std::string& s, int n) {
  std::string out;
  int seen = 0;
  for (std::size_t i = 0; i < s.size(); ++i) {
    const auto c = static_cast<unsigned char>(s[i]);
    if ((c & 0xC0) != 0x80) {
      if (seen >= n) break;
      ++seen;
    }
    out += s[i];
  }
  return out;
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
      const std::string& arg, const std::string& tmpl) {
    if (tornDown_ ||
        (argCount(kind) == 1 && blank(arg))) {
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
    return substitute(tmpl, arg);
  }
  // Upload-bound default description (seed value,
  // capped as at submit).
  std::optional<std::string> defaultDescription(
      const std::string& locale, const std::string& tmpl) {
    auto r = render(locale, Kind::DefaultDescription, "",
                    tmpl);
    if (!r) return r;
    return capChars(*r, kDescriptionCap);
  }
  // Blank user name -> localized default; non-blank
  // kept verbatim, template not consulted.
  std::optional<std::string> uploadName(
      const std::string& locale,
      const std::string& userName,
      const std::string& defaultTmpl) {
    if (tornDown_) {
      ++refusals_;
      return std::nullopt;
    }
    if (!blank(userName)) {
      ++renders_;
      return capChars(userName, kNameCap);
    }
    auto r = render(locale, Kind::DefaultName, "",
                    defaultTmpl);
    if (!r) return r;
    return capChars(*r, kNameCap);
  }
  std::optional<std::string> thumbnailName(
      const std::string& locale,
      const std::string& targetName,
      const std::string& tmpl) {
    return render(locale, Kind::ThumbnailName,
                  capChars(targetName, kThumbnailTargetCap),
                  tmpl);
  }
  std::optional<std::string> thumbnailDescription(
      const std::string& locale,
      const std::string& targetName,
      const std::string& tmpl) {
    return render(locale, Kind::ThumbnailDescription,
                  targetName, tmpl);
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

inline bool uploadDefaultLabelOk839() {
  Policy p;
  auto desc = p.defaultDescription(
      "en", "Uploaded from Linkpoint");
  auto fallback = p.uploadName("de", "   ",
                               "Hochgeladenes Asset");
  auto kept = p.uploadName("de", "  My Mesh  ", " ");
  auto thumb = p.thumbnailName("en", "Castle %1$s",
                               "%1$s Thumbnail");
  auto thumbDesc = p.thumbnailDescription(
      "fr", "Castle", "Miniature pour %1$s");
  const std::string longTarget(60, 'x');
  auto capped = p.thumbnailName("en", longTarget,
                                "%1$s Thumbnail");
  auto cappedName = p.uploadName(
      "en", std::string(70, 'y'), "Uploaded Asset");
  auto missing = p.defaultDescription("ja", " ");
  auto unknown = p.uploadName("xx", "", "Uploaded Asset");
  auto malformed = p.thumbnailName("en", "Castle",
                                   "Thumbnail");
  auto blankTarget = p.thumbnailDescription(
      "en", "  ", "Thumbnail for %1$s");
  bool ordered = true;
  for (int i = 1; i < kKeyCount; ++i)
    ordered = ordered &&
              std::strcmp(kKeys[i - 1], kKeys[i]) < 0;
  const int r = p.renders(), f = p.refusals(),
            ks = p.keyShown();
  p.teardown();
  auto after = p.uploadName("en", "Mesh", "x");
  return kCycle == 839 && kDecisions == 4 &&
         kKeyCount == 4 && kLocaleCount == 11 &&
         kNameCap == 63 && kDescriptionCap == 127 &&
         kThumbnailTargetCap == 48 && ordered &&
         desc && *desc == "Uploaded from Linkpoint" &&
         fallback && *fallback == "Hochgeladenes Asset" &&
         kept && *kept == "  My Mesh  " && thumb &&
         *thumb == "Castle %1$s Thumbnail" && thumbDesc &&
         *thumbDesc == "Miniature pour Castle" && capped &&
         *capped == std::string(48, 'x') + " Thumbnail" &&
         cappedName && cappedName->size() == 63 &&
         missing && *missing == kKeys[0] && unknown &&
         *unknown == kKeys[1] && !malformed &&
         !blankTarget && r == 9 && f == 2 && ks == 2 &&
         !after;
}

}  // namespace linkpoint::uploaddefaultlabel
