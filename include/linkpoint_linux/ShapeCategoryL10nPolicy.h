/* ShapeCategoryL10nPolicy — c790.
 * Origin: Android ffef99ec "i18n(shape):
 * localize shape-editor category labels" +
 * 037a55b8 Torso es/it cognate allowlist
 * (119df818..037a55b8, 2c/14f exact via PAT
 * compare; Apple b4a4c629..fd97cbca = 1c/9f
 * test-import guards + drop unwired key,
 * platform-trivial).
 * Android exact: shapeCategoryLabel maps the
 * 9 stable English category ids Body/Chin/
 * Ears/Eyes/Head/Legs/Mouth/Nose/Torso to
 * settings_outfits_appearance_shape_
 * category_<id> in 11 locales, unknown ->
 * the category itself. Both hosts
 * (BodyShapeStudio, OutfitsAppearanceScreen)
 * use it for category chips "label (count)",
 * section titles, and search-result slider
 * suffix "base (label)" only while a trimmed
 * search query is non-empty; category keys,
 * state and testTags stay the stable ids.
 * "Torso" is a genuine es/it cognate,
 * allowlisted for those two locales only.
 * Linux gap grep-verified: no
 * settings_outfits_appearance_shape_
 * category_* keys (the older shape_cat_*
 * keys are a different surface, not reused).
 * Translated to Linux parameters: Qt6
 * desktop, mouse+keyboard, multi-window,
 * Filament Vulkan over base linuxX64/
 * linuxArm64 C ABI; QTabBar/QGroupBox +
 * AT-SPI are shell concerns, the KEY +
 * stable-id contract is shared.
 *
 * D-C790-1 catalogue: exactly 9 keys,
 *   settings_outfits_appearance_shape_
 *   category_{body,chin,ears,eyes,head,legs,
 *   mouth,nose,torso}, KEY-only (no English
 *   label literal in the shell), 11 locales,
 *   unique; exact case-sensitive id match
 *   (no trim, no case-fold — "body"/" Body"
 *   are unknown); Torso cognate passthrough
 *   allowed in es+it only, never blanket.
 * D-C790-2 label: known id -> caller-resolved
 *   text for its key; empty/whitespace
 *   resolution (missing locale) shows the
 *   KEY itself, never silently English;
 *   unknown non-empty id shows the id itself
 *   (Android else-branch), flagged unknown;
 *   empty id is invalid, never an empty row.
 * D-C790-3 surfaces: chip = "label (count)"
 *   (count >= 0, negative refused); section
 *   title = "label (size)" in BodyShape host,
 *   bare label in Outfits host; search suffix
 *   "base (label)" only when trimmed query
 *   non-empty, else base verbatim. Stable
 *   ids never localize: chip objectName
 *   shape_cat_chip_<id> /
 *   appearance_shape_cat_chip_<id>, section
 *   key shape_cat_<id> /
 *   appearance_cat_<slot>_<id>.
 * D-C790-4 consumer: Qt objectName + KEY
 *   only, reason ok/unknown/invalid; polite
 *   AT-SPI, no focus steal, arrow-key tabs;
 *   counters per reason; teardown clears
 *   counters and refuses until re-created.
 * Defects not copied: raw English category
 * id as display label; localizing state/
 * testTag/section keys; English fallback
 * masking a missing locale; blanket Torso
 * passthrough in every locale; negative
 * count chip; suffix shown with no search.
 */
#pragma once
#include <cstdint>
#include <cstring>
#include <string>

namespace linkpoint::shapecat {

inline constexpr int kCycle = 790;
inline constexpr int kDecisions = 4;
inline constexpr int kKeyCount = 9;
inline constexpr int kLocaleCount = 11;
inline constexpr int kHostCount = 2;
inline constexpr const char* kKeyPrefix =
    "settings_outfits_appearance_shape_category_";
inline constexpr const char* kStatusObjectName =
    "shape_category_l10n_status";
inline constexpr const char* kStatusKey =
    "shell.appearance.shape_category_l10n_status";
inline constexpr const char* kOkKey =
    "shape_category_l10n_ok";
inline constexpr const char* kUnknownKey =
    "shape_category_l10n_unknown_category";
inline constexpr const char* kInvalidKey =
    "shape_category_l10n_invalid";

struct Row { const char* id; const char* key; };
inline constexpr Row kRows[kKeyCount] = {
  {"Body",  "settings_outfits_appearance_shape_category_body"},
  {"Chin",  "settings_outfits_appearance_shape_category_chin"},
  {"Ears",  "settings_outfits_appearance_shape_category_ears"},
  {"Eyes",  "settings_outfits_appearance_shape_category_eyes"},
  {"Head",  "settings_outfits_appearance_shape_category_head"},
  {"Legs",  "settings_outfits_appearance_shape_category_legs"},
  {"Mouth", "settings_outfits_appearance_shape_category_mouth"},
  {"Nose",  "settings_outfits_appearance_shape_category_nose"},
  {"Torso", "settings_outfits_appearance_shape_category_torso"},
};

enum class Reason : int {
  kOk = 0, kUnknown = 1, kInvalid = 2
};
enum class Host : int {
  kBodyShapeStudio = 0, kOutfitsAppearance = 1
};

inline const char* reasonKey(Reason r) {
  switch (r) {
    case Reason::kOk: return kOkKey;
    case Reason::kUnknown: return kUnknownKey;
    case Reason::kInvalid: return kInvalidKey;
  }
  return kInvalidKey;
}
inline bool hostValid(Host h) {
  return h == Host::kBodyShapeStudio ||
         h == Host::kOutfitsAppearance;
}
/* D-C790-1: exact, case-sensitive, no trim. */
inline const Row* rowForId(const std::string& id) {
  for (const Row& r : kRows)
    if (id == r.id) return &r;
  return nullptr;
}
inline bool isKnownKey(const char* key) {
  if (!key) return false;
  for (const Row& r : kRows)
    if (std::strcmp(key, r.key) == 0) return true;
  return false;
}
inline bool catalogueValid() {
  for (int i = 0; i < kKeyCount; ++i) {
    if (std::strncmp(kRows[i].key, kKeyPrefix,
                     std::strlen(kKeyPrefix)) != 0)
      return false;
    for (int j = i + 1; j < kKeyCount; ++j)
      if (std::strcmp(kRows[i].id, kRows[j].id) == 0 ||
          std::strcmp(kRows[i].key, kRows[j].key) == 0)
        return false;
  }
  return true;
}
/* Torso cognate: es/it only (037a55b8). */
inline bool cognatePassthroughAllowed(
    const std::string& id, const std::string& locale) {
  return id == "Torso" &&
         (locale == "es" || locale == "it");
}

inline std::string trim(const std::string& s) {
  const char* ws = " \t\r\n\f\v";
  const size_t b = s.find_first_not_of(ws);
  if (b == std::string::npos) return "";
  const size_t e = s.find_last_not_of(ws);
  return s.substr(b, e - b + 1);
}

struct Label {
  std::string text;
  const char* key = nullptr; /* null if unknown */
  bool known = false;
  bool keyShown = false; /* locale missing */
  bool valid = false;
};

/* D-C790-2. */
inline Label resolveLabel(const std::string& id,
                          const std::string& resolved) {
  Label out;
  if (id.empty()) return out;
  out.valid = true;
  const Row* r = rowForId(id);
  if (!r) { out.text = id; return out; }
  out.known = true;
  out.key = r->key;
  const std::string t = trim(resolved);
  if (!t.empty()) { out.text = t; return out; }
  out.text = r->key;
  out.keyShown = true;
  return out;
}

/* D-C790-3 surfaces. */
inline std::string chipLabel(const Label& l, int64_t count,
                             bool* valid) {
  const bool ok = l.valid && count >= 0;
  if (valid) *valid = ok;
  if (!ok) return "";
  return l.text + " (" + std::to_string(count) + ")";
}
inline std::string sectionTitle(Host host, const Label& l,
                                int64_t size, bool* valid) {
  const bool ok = l.valid && hostValid(host) && size >= 0;
  if (valid) *valid = ok;
  if (!ok) return "";
  if (host == Host::kOutfitsAppearance) return l.text;
  return l.text + " (" + std::to_string(size) + ")";
}
inline std::string sliderLabel(const std::string& base,
                               const std::string& query,
                               const Label& l) {
  if (trim(query).empty() || !l.valid) return base;
  return base + " (" + l.text + ")";
}
/* Stable ids never localize. */
inline std::string chipObjectName(Host host,
                                  const std::string& id) {
  if (!hostValid(host) || id.empty()) return "";
  return std::string(host == Host::kBodyShapeStudio
                         ? "shape_cat_chip_"
                         : "appearance_shape_cat_chip_") + id;
}
inline std::string sectionKey(Host host,
                              const std::string& slotCode,
                              const std::string& id) {
  if (!hostValid(host) || id.empty()) return "";
  if (host == Host::kBodyShapeStudio)
    return "shape_cat_" + id;
  if (slotCode.empty()) return "";
  return "appearance_cat_" + slotCode + "_" + id;
}

class Policy {
 public:
  Label labelFor(const std::string& id,
                 const std::string& resolved) {
    if (tornDown_) { Label l; return l; }
    Label l = resolveLabel(id, resolved);
    finish(!l.valid ? Reason::kInvalid
           : l.known ? Reason::kOk : Reason::kUnknown);
    return l;
  }
  const char* resolveKey(const char* key) {
    if (tornDown_ || !isKnownKey(key)) {
      finish(Reason::kInvalid);
      return key ? key : kInvalidKey;
    }
    finish(Reason::kOk);
    return key;
  }
  int64_t ok() const { return ok_; }
  int64_t unknown() const { return unknown_; }
  int64_t invalid() const { return invalid_; }
  bool tornDown() const { return tornDown_; }
  std::string status() const {
    return tornDown_ ? "torn_down" : kStatusKey;
  }
  void teardown() {
    ok_ = unknown_ = invalid_ = 0;
    tornDown_ = true;
  }

 private:
  void finish(Reason r) {
    if (tornDown_) return;
    if (r == Reason::kOk) ++ok_;
    else if (r == Reason::kUnknown) ++unknown_;
    else ++invalid_;
  }
  bool tornDown_ = false;
  int64_t ok_ = 0, unknown_ = 0, invalid_ = 0;
};

inline bool shapeCategoryOk790() {
  Policy p;
  auto torso = p.labelFor("Torso", "Torso");
  auto missing = resolveLabel("Head", "  ");
  auto unknown = p.labelFor("Wings", "ignored");
  bool v = false;
  return kCycle == 790 && kDecisions == 4 &&
         kKeyCount == 9 && kLocaleCount == 11 &&
         kHostCount == 2 && catalogueValid() &&
         torso.known && torso.text == "Torso" &&
         missing.keyShown &&
         missing.text == std::string(kRows[4].key) &&
         !unknown.known && unknown.text == "Wings" &&
         cognatePassthroughAllowed("Torso", "es") &&
         cognatePassthroughAllowed("Torso", "it") &&
         !cognatePassthroughAllowed("Torso", "de") &&
         chipLabel(torso, 3, &v) == "Torso (3)" && v &&
         sectionTitle(Host::kOutfitsAppearance, torso, 3, &v) ==
             "Torso" && v &&
         sliderLabel("Height", "  ", torso) == "Height" &&
         sliderLabel("Height", "hei", torso) ==
             "Height (Torso)" &&
         chipObjectName(Host::kBodyShapeStudio, "Torso") ==
             "shape_cat_chip_Torso" &&
         p.ok() == 1 && p.unknown() == 1;
}

}  // namespace linkpoint::shapecat
