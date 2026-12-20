/* PlanetViewportL10nPolicy - c822.
 * Origin: Android c2bf41dc "i18n(planet):
 * localize planet viewport TalkBack
 * description" (newest 31194639..c2bf41dc;
 * AO per-slot/GLES/benchmark facets in the
 * same range queued, not duplicated here).
 * Android: PlanetScreen resolved a hardcoded
 * English "3D planet viewport[: name]" via
 * PlanetScreenAccessibility; now selector
 * viewportContentDescriptionRes picks the
 * named resource iff the trimmed planet name
 * is non-empty, resolves it with the trimmed
 * name as %1$s, and the unnamed resource has
 * no placeholder (extra arg ignored). English
 * values byte-identical; helper stays the
 * pure-JVM test seam. 2 keys x11 locales.
 * Linux gap grep-verified: no planet_viewport
 * key in tree. Translated to Linux
 * parameters: Qt6 desktop, mouse+keyboard,
 * multi-window, Filament Vulkan over base
 * linuxX64/linuxArm64 C ABI; accessibleName
 * via AT-SPI on the planet viewport widget,
 * no TalkBack/Compose parameter copied.
 * Missing locale = KEY, never English.
 *
 * D-C822-1 catalogue: 2 keys sorted, KEY-
 *   only, x11 locales (en ar de es fr it ja
 *   ko pt-rBR ru zh-rCN); unnamed template
 *   carries NO conversion, named carries
 *   exactly one %1$s and no other '%'.
 * D-C822-2 selection (Android verbatim):
 *   trimmed name non-empty -> named key,
 *   substituted once with the TRIMMED name
 *   (single pass: a name containing %1$s is
 *   data, never re-formatted); blank/
 *   whitespace-only -> unnamed key, name
 *   argument ignored whole. Resolved fresh
 *   per mount/locale/name change, never
 *   frozen-locale or frozen-name.
 * D-C822-3 surface: accessibleName alone
 *   under stable unlocalized objectName
 *   planet_viewport; not a live region
 *   (static viewport identity, readout
 *   changes announce elsewhere); takes no
 *   extra focus and alters no layout.
 * D-C822-4 consumer: missing/blank locale
 *   shows the KEY itself, never the English
 *   helper value; malformed template (wrong
 *   conversion count) is invalid, never
 *   half-substituted; counters named/
 *   unnamed/key-shown/unknown; teardown
 *   clears counters and refuses.
 * Defects not copied: hardcoded English,
 * English masking, untrimmed name in text,
 * named key for blank name, placeholder in
 * unnamed template, double-format of a
 * %-bearing name, frozen locale/name,
 * localized objectName, live-region spam.
 */
#pragma once
#include <cstdint>
#include <cstring>
#include <string>

namespace linkpoint::planetviewport {

inline constexpr int kCycle = 822;
inline constexpr int kDecisions = 4;
inline constexpr int kKeyCount = 2;
inline constexpr int kNewKeyCount = 2;
inline constexpr int kLocaleCount = 11;
inline constexpr const char* kKey =
    "planet_viewport_content_description";
inline constexpr const char* kNamedKey =
    "planet_viewport_content_description_named";
inline constexpr const char* kObjectName =
    "planet_viewport";
inline constexpr const char* kStatusObjectName =
    "planet_viewport_l10n_status";
inline constexpr const char* kStatusKey =
    "shell.planet_viewport.l10n_status";
inline constexpr const char* kUnknownKey =
    "planet_viewport_l10n_unknown_key";

inline const char* const* catalogue() {
  static const char* keys[] = {kKey, kNamedKey};
  return keys;
}
inline bool isKnownKey(const char* key) {
  if (!key) return false;
  for (int i = 0; i < kKeyCount; ++i)
    if (std::strcmp(key, catalogue()[i]) == 0)
      return true;
  return false;
}
inline std::string trimmed(const std::string& s) {
  const char* ws = " \t\r\n\f\v";
  std::size_t b = s.find_first_not_of(ws);
  if (b == std::string::npos) return std::string();
  std::size_t e = s.find_last_not_of(ws);
  return s.substr(b, e - b + 1);
}
inline bool blank(const std::string& s) {
  return trimmed(s).empty();
}
// Exactly the conversions D-C822-1 allows.
inline bool templateOk(const char* key,
                       const std::string& t) {
  if (blank(t)) return false;
  if (std::strcmp(key, kKey) == 0)
    return t.find('%') == std::string::npos;
  std::size_t at = t.find("%1$s");
  if (at == std::string::npos) return false;
  return t.find('%', at + 4) == std::string::npos &&
         t.find('%') == at;
}

struct Message {
  std::string text;
  const char* key = kUnknownKey;
  const char* objectName = kObjectName;
  bool valid = false;
  bool keyShown = false;
  bool named = false;
  bool liveRegion = false;
  std::string accessibleName() const {
    return valid ? text : std::string();
  }
};

class Policy {
 public:
  // resolved = freshly resolved template for
  // the selected key (blank = missing locale).
  Message describe(const std::string& planetName,
                   const std::string& resolved) {
    if (tornDown_) return refused();
    std::string name = trimmed(planetName);
    Message out;
    out.named = !name.empty();
    out.key = out.named ? kNamedKey : kKey;
    if (blank(resolved)) {
      out.text = out.key;
      out.keyShown = true;
      out.valid = true;
      ++keyShown_;
      count(out.named);
      return out;
    }
    if (!templateOk(out.key, resolved)) {
      ++unknown_;
      return out;
    }
    if (out.named) {
      std::size_t at = resolved.find("%1$s");
      out.text = resolved.substr(0, at) + name +
                 resolved.substr(at + 4);
    } else {
      out.text = resolved;
    }
    out.valid = true;
    count(out.named);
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
    // Catalogue seam: template shape only; the
    // named placeholder stays unsubstituted.
    Message out;
    out.key = key;
    out.named = std::strcmp(key, kNamedKey) == 0;
    if (blank(resolved)) {
      out.text = key;
      out.keyShown = true;
      out.valid = true;
      return out;
    }
    if (!templateOk(key, resolved)) return out;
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
  int64_t namedCount() const { return named_; }
  int64_t unnamedCount() const { return unnamed_; }
  int64_t keyShownCount() const { return keyShown_; }
  int64_t unknown() const { return unknown_; }
  bool tornDown() const { return tornDown_; }
  std::string status() const {
    return tornDown_ ? "torn_down" : kStatusKey;
  }
  void teardown() {
    named_ = unnamed_ = keyShown_ = unknown_ = 0;
    tornDown_ = true;
  }

 private:
  void count(bool named) {
    if (named) ++named_; else ++unnamed_;
  }
  Message refused() {
    Message out;
    out.text = kUnknownKey;
    out.keyShown = true;
    return out;
  }
  bool tornDown_ = false;
  int64_t named_ = 0, unnamed_ = 0;
  int64_t keyShown_ = 0, unknown_ = 0;
};

inline bool planetViewportOk822() {
  Policy p;
  auto named = p.describe("  My World  ",
                          "Vista: %1$s");
  auto unnamed = p.describe("   ", "Vista-x");
  auto empty = p.describe("", "Vista-x");
  auto pct = p.describe("%1$s", "Vista: %1$s");
  auto missing = p.describe("My World", " ");
  auto missingUnnamed = p.describe("", "");
  auto badNamed = p.describe("My World", "Vista-x");
  auto badUnnamed = p.describe("", "Vista: %1$s");
  auto badExtra = p.describe("W", "%1$s %2$s");
  bool ordered =
      std::strcmp(catalogue()[0], catalogue()[1]) < 0 &&
      isKnownKey(kKey) && isKnownKey(kNamedKey) &&
      !isKnownKey("planet_viewport_unknown");
  int64_t n = p.namedCount(), u = p.unnamedCount();
  int64_t ks = p.keyShownCount(), unk = p.unknown();
  p.teardown();
  auto after = p.describe("My World", "Vista: %1$s");
  return kCycle == 822 && kDecisions == 4 &&
         kKeyCount == 2 && kNewKeyCount == 2 &&
         kLocaleCount == 11 && ordered &&
         named.valid && named.named &&
         named.key == kNamedKey &&
         named.text == "Vista: My World" &&
         !named.liveRegion &&
         std::strcmp(named.objectName,
                     "planet_viewport") == 0 &&
         unnamed.valid && !unnamed.named &&
         unnamed.key == kKey &&
         unnamed.text == "Vista-x" &&
         empty.valid && empty.key == kKey &&
         pct.valid && pct.text == "Vista: %1$s" &&
         missing.valid && missing.keyShown &&
         missing.text == kNamedKey &&
         missingUnnamed.valid &&
         missingUnnamed.text == kKey &&
         !badNamed.valid && !badUnnamed.valid &&
         !badExtra.valid && n == 3 && u == 3 &&
         ks == 2 && unk == 3 &&
         p.namedCount() == 0 && !after.valid;
}

}  // namespace linkpoint::planetviewport
