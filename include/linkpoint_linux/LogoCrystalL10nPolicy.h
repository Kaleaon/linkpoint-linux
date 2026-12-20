/* LogoCrystalL10nPolicy - c819.
 * Origin: Android 0b4b2cfd "i18n(logo):
 * localize Linkpoint logo TalkBack
 * description" + c21e085e "i18n(crystal):
 * localize crystal TalkBack descriptions"
 * (badab971..c21e085e; b6db794e fixes /
 * timeout plurals queued or already c817;
 * Apple 6d3efa33..1a18c4e5 local-region
 * background/timeout + plurals already
 * Linux c814/c817, duplicate).
 * English DEFAULT_*_CONTENT_DESCRIPTION
 * constants stay as the pure-JVM test seam;
 * production composables resolve the
 * default from string resources so the
 * screen reader speaks it in the app
 * locale. Null (decorative) or caller-
 * supplied custom descriptions pass
 * through unchanged. Logo: default +
 * Full variant -> full description,
 * default otherwise -> short, full-
 * default -> full. Crystal loader / logo
 * / teleport hero: default -> own key.
 * Linux gap grep-verified: no
 * shell_*_content_description key in tree.
 * Translated to Linux parameters: Qt6
 * desktop, mouse+keyboard, multi-window,
 * Filament Vulkan over base linuxX64/
 * linuxArm64 C ABI; accessibleName via
 * AT-SPI, no TalkBack/Compose parameter
 * copied. Missing locale = KEY.
 *
 * D-C819-1 catalogue: 5 keys sorted,
 *   KEY-only, x11 locales; none takes a
 *   conversion; a template carrying any
 *   conversion is invalid. All five
 *   descriptions are distinct.
 * D-C819-2 selection (Android verbatim):
 *   null -> decorative, no accessible
 *   name; custom -> verbatim, never
 *   re-resolved; logo default+Full ->
 *   full key, logo default -> short key,
 *   logo full-default -> full key;
 *   crystal loader/logo/teleport-hero
 *   default -> their own key. Resolved
 *   fresh per mount/locale change, never
 *   frozen-locale.
 * D-C819-3 surface: accessibleName alone
 *   under stable unlocalized objectNames
 *   (brand_logo_image, crystal_loader_
 *   image, crystal_logo_image, teleport_
 *   crystal_hero_image); decorative
 *   surfaces expose no name; takes no
 *   focus, alters no layout, is not a
 *   live region (static image semantics).
 * D-C819-4 consumer: missing locale
 *   shows the KEY itself, never the
 *   English DEFAULT_* constant; stable
 *   Qt objectNames never localized;
 *   counters resolved/decorative/custom/
 *   unknown; teardown clears state/
 *   counters and refuses.
 * Defects not copied: hardcoded English,
 * English masking, decorative surface
 * gaining a name, custom description
 * overwritten, logo Full/short swap,
 * crystal surface swap, frozen-locale
 * capture, localized objectNames, live-
 * region announcement of static art.
 */
#pragma once
#include <cstdint>
#include <cstring>
#include <string>

namespace linkpoint::logocrystal {

inline constexpr int kCycle = 819;
inline constexpr int kDecisions = 4;
inline constexpr int kKeyCount = 5;
inline constexpr int kNewKeyCount = 5;
inline constexpr int kLocaleCount = 11;
inline constexpr const char* kLoaderKey =
    "shell_crystal_loader_content_description";
inline constexpr const char* kCrystalKey =
    "shell_crystal_logo_content_description";
inline constexpr const char* kLogoKey =
    "shell_logo_content_description";
inline constexpr const char* kLogoFullKey =
    "shell_logo_full_content_description";
inline constexpr const char* kHeroKey =
    "shell_teleport_crystal_hero_content_"
    "description";
inline constexpr const char* kStatusObjectName =
    "logo_crystal_l10n_status";
inline constexpr const char* kStatusKey =
    "shell.logo_crystal.l10n_status";
inline constexpr const char* kUnknownKey =
    "logo_crystal_l10n_unknown_key";

enum class Surface {
  Logo,
  CrystalLoader,
  CrystalLogo,
  TeleportHero,
  Unknown,
};
enum class Description {
  NullDecorative,
  Default,
  FullDefault,
  Custom,
};

inline const char* const* catalogue() {
  static const char* keys[] = {kLoaderKey, kCrystalKey,
                               kLogoKey, kLogoFullKey,
                               kHeroKey};
  return keys;
}
inline bool isKnownKey(const char* key) {
  if (!key) return false;
  for (int i = 0; i < kKeyCount; ++i)
    if (std::strcmp(key, catalogue()[i]) == 0)
      return true;
  return false;
}
inline bool blank(const std::string& s) {
  for (char c : s)
    if (c != ' ' && c != '\t' && c != '\r' &&
        c != '\n' && c != '\f' && c != '\v')
      return false;
  return true;
}
inline const char* objectNameFor(Surface s) {
  switch (s) {
    case Surface::Logo: return "brand_logo_image";
    case Surface::CrystalLoader:
      return "crystal_loader_image";
    case Surface::CrystalLogo:
      return "crystal_logo_image";
    case Surface::TeleportHero:
      return "teleport_crystal_hero_image";
    default: return kStatusObjectName;
  }
}

struct Message {
  std::string text;
  const char* key = kUnknownKey;
  const char* objectName = kStatusObjectName;
  bool valid = false;
  bool keyShown = false;
  bool decorative = false;
  bool custom = false;
  bool liveRegion = false;
  std::string accessibleName() const {
    return valid && !decorative ? text
                                : std::string();
  }
};

class Policy {
 public:
  // resolved = freshly resolved string for
  // the selected key (ignored for null /
  // custom); customText verbatim for Custom.
  Message describe(Surface surface,
                   Description description,
                   bool fullVariant,
                   const std::string& resolved,
                   const std::string& customText) {
    if (tornDown_) return refused();
    if (surface == Surface::Unknown) {
      ++unknown_;
      Message out;
      out.text = kUnknownKey;
      out.keyShown = true;
      return out;
    }
    Message out;
    out.objectName = objectNameFor(surface);
    if (description == Description::NullDecorative) {
      ++decorative_;
      out.valid = true;
      out.decorative = true;
      return out;
    }
    if (description == Description::Custom) {
      ++custom_;
      out.valid = true;
      out.custom = true;
      out.text = customText;
      return out;
    }
    const char* key = nullptr;
    switch (surface) {
      case Surface::Logo:
        key = (description ==
                   Description::FullDefault ||
               fullVariant)
                  ? kLogoFullKey
                  : kLogoKey;
        break;
      case Surface::CrystalLoader:
        key = kLoaderKey;
        break;
      case Surface::CrystalLogo:
        key = kCrystalKey;
        break;
      case Surface::TeleportHero:
        key = kHeroKey;
        break;
      default:
        break;
    }
    out.key = key;
    if (blank(resolved)) {
      out.text = key;
      out.keyShown = true;
      out.valid = true;
      ++resolved_;
      return out;
    }
    if (resolved.find('%') != std::string::npos)
      return out;
    out.text = resolved;
    out.valid = true;
    ++resolved_;
    return out;
  }
  Message label(const char* key,
                const std::string& resolved) {
    if (tornDown_) return refused();
    if (!isKnownKey(key)) {
      ++unknown_;
      Message out;
      out.text = key ? key : kUnknownKey;
      out.keyShown = true;
      return out;
    }
    Message out;
    out.key = key;
    if (blank(resolved)) {
      out.text = key;
      out.keyShown = true;
      out.valid = true;
      return out;
    }
    if (resolved.find('%') != std::string::npos)
      return out;
    out.text = resolved;
    out.valid = true;
    return out;
  }
  const char* resolveKey(const char* key) {
    if (tornDown_ || !isKnownKey(key)) {
      if (!tornDown_) ++unknown_;
      return key ? key : kUnknownKey;
    }
    return key;
  }
  int64_t resolvedCount() const { return resolved_; }
  int64_t decorativeCount() const {
    return decorative_;
  }
  int64_t customCount() const { return custom_; }
  int64_t unknown() const { return unknown_; }
  bool tornDown() const { return tornDown_; }
  std::string status() const {
    return tornDown_ ? "torn_down" : kStatusKey;
  }
  void teardown() {
    resolved_ = decorative_ = custom_ = unknown_ = 0;
    tornDown_ = true;
  }

 private:
  Message refused() {
    Message out;
    out.text = kUnknownKey;
    out.keyShown = true;
    return out;
  }
  bool tornDown_ = false;
  int64_t resolved_ = 0, decorative_ = 0;
  int64_t custom_ = 0, unknown_ = 0;
};

inline bool logoCrystalOk819() {
  Policy p;
  auto logo = p.describe(Surface::Logo,
                         Description::Default, false,
                         "Logotipo-x", "");
  auto full = p.describe(Surface::Logo,
                         Description::Default, true,
                         "Completo-x", "");
  auto fullDef = p.describe(
      Surface::Logo, Description::FullDefault,
      false, "Completo-x", "");
  auto loader = p.describe(Surface::CrystalLoader,
                           Description::Default,
                           false, "Cargando-x", "");
  auto crystal = p.describe(Surface::CrystalLogo,
                            Description::Default,
                            false, "Cristal-x", "");
  auto hero = p.describe(Surface::TeleportHero,
                         Description::Default, false,
                         "Transporte-x", "");
  auto deco = p.describe(Surface::Logo,
                         Description::NullDecorative,
                         true, "ignored", "");
  auto cust = p.describe(Surface::CrystalLogo,
                         Description::Custom, false,
                         "ignored", "Mine %1$s");
  auto missing = p.describe(Surface::Logo,
                            Description::Default,
                            false, " ", "");
  auto bad = p.describe(Surface::CrystalLoader,
                        Description::Default, false,
                        "Cargando %1$s", "");
  auto unk = p.describe(Surface::Unknown,
                        Description::Default, false,
                        "x", "");
  bool ordered = true;
  for (int i = 1; i < kKeyCount; ++i)
    ordered = ordered &&
              std::strcmp(catalogue()[i - 1],
                          catalogue()[i]) < 0 &&
              isKnownKey(catalogue()[i]);
  int64_t resolved = p.resolvedCount();
  p.teardown();
  auto after = p.describe(Surface::Logo,
                          Description::Default, false,
                          "x", "");
  return kCycle == 819 && kDecisions == 4 &&
         kKeyCount == 5 && kNewKeyCount == 5 &&
         kLocaleCount == 11 && ordered &&
         !isKnownKey("shell_logo_unknown") &&
         logo.valid && logo.key == kLogoKey &&
         logo.text == "Logotipo-x" &&
         !logo.liveRegion &&
         std::strcmp(logo.objectName,
                     "brand_logo_image") == 0 &&
         full.key == kLogoFullKey &&
         fullDef.key == kLogoFullKey &&
         loader.key == kLoaderKey &&
         crystal.key == kCrystalKey &&
         hero.key == kHeroKey &&
         deco.valid && deco.decorative &&
         deco.accessibleName().empty() &&
         cust.valid && cust.custom &&
         cust.text == "Mine %1$s" &&
         missing.valid && missing.keyShown &&
         missing.text == kLogoKey &&
         !bad.valid && !unk.valid &&
         resolved == 7 && p.resolvedCount() == 0 &&
         !after.valid;
}

}  // namespace linkpoint::logocrystal
