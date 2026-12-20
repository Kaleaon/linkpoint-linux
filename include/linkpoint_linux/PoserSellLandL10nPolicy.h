/* PoserSellLandL10nPolicy — c804.
 * Origin: Android c5e2ceba "i18n(world):
 * localize poser export and sell-land parcel
 * labels" (newest of Android
 * 274eda7a..c5e2ceba = 11c/49f exact via PAT
 * compare; Land/Estate Experiences tabs,
 * chat-log i18n and BuildStudio decompose in
 * that range queued). Android exact:
 * PoserDrawer hardcoded the .anim export
 * destination-open error and the I/O error
 * fallback; both now resolve through
 * world_poser_export_open_failed /
 * world_poser_export_io_error in 11 locales.
 * SellLandModal hardcoded the blank-parcel
 * fallback; it now reuses the existing
 * settings_estate_tools_parcel_fallback key.
 * Linux gap grep-verified: neither new key
 * existed; parcel fallback exists from c800.
 * Translated to Linux parameters: Qt6
 * desktop, mouse+keyboard, multi-window,
 * Filament Vulkan over base linuxX64/
 * linuxArm64 C ABI; poser export is a Qt
 * file-dialog write, sell-land a Qt modal,
 * the KEY + fallback contract is shared.
 *
 * D-C804-1 catalogue: exactly 4 keys,
 *   settings_estate_tools_parcel_fallback
 *     (reused, c800),
 *   world_poser_export_failed (pre-existing,
 *     exactly one %1$s),
 *   world_poser_export_io_error (new, x11),
 *   world_poser_export_open_failed (new,
 *     x11); KEY-only, sorted, other keys zero
 *   args; no English literal in shell.
 * D-C804-2 open failure: a destination that
 *   cannot be opened for writing resolves
 *   the open_failed key alone — never the
 *   io_error key, never the failed template;
 *   resolved text verbatim when non-blank,
 *   missing locale shows the KEY itself.
 * D-C804-3 I/O fallback: a non-blank error
 *   message is the %1$s argument verbatim
 *   (never localized); a blank/absent one
 *   substitutes the resolved io_error text
 *   (KEY itself when locale missing); the
 *   failed template must carry %1$s exactly
 *   once or the surface is invalid.
 * D-C804-4 sell-land title + consumer:
 *   non-blank parcel name verbatim (Android
 *   ifBlank: whitespace-only is blank, a
 *   padded real name is kept as-is); blank
 *   resolves the SHARED estate-tools parcel
 *   fallback key (no sell-land duplicate);
 *   stable Qt objectNames never localized,
 *   polite AT-SPI, counters per surface plus
 *   unknown-key; teardown clears counters
 *   and refuses until re-created.
 * Defects not copied: hardcoded English
 * open/I/O/Parcel literals; English masking
 * a missing locale; open-failure borrowing
 * the I/O key; blank error message shown;
 * dropped/duplicated %1$s; duplicate
 * sell-land fallback key; localized
 * objectNames.
 */
#pragma once
#include <cstdint>
#include <cstring>
#include <string>

namespace linkpoint::posersellland {

inline constexpr int kCycle = 804;
inline constexpr int kDecisions = 4;
inline constexpr int kKeyCount = 4;
inline constexpr int kNewKeyCount = 2;
inline constexpr int kLocaleCount = 11;
inline constexpr const char* kParcelFallbackKey =
    "settings_estate_tools_parcel_fallback";
inline constexpr const char* kExportFailedKey =
    "world_poser_export_failed";
inline constexpr const char* kIoErrorKey =
    "world_poser_export_io_error";
inline constexpr const char* kOpenFailedKey =
    "world_poser_export_open_failed";
inline constexpr const char* kStatusObjectName =
    "poser_sell_land_l10n_status";
inline constexpr const char* kStatusKey =
    "shell.poser_sell_land.l10n_status";
inline constexpr const char* kUnknownKey =
    "poser_sell_land_l10n_unknown_key";

enum class Surface : int {
  kParcelTitle = 0, kExportFailed = 1,
  kIoError = 2, kOpenFailed = 3
};

inline bool isKnownKey(const char* key) {
  return key &&
         (std::strcmp(key, kParcelFallbackKey) == 0 ||
          std::strcmp(key, kExportFailedKey) == 0 ||
          std::strcmp(key, kIoErrorKey) == 0 ||
          std::strcmp(key, kOpenFailedKey) == 0);
}
inline const char* keyFor(Surface s) {
  switch (s) {
    case Surface::kParcelTitle:
      return kParcelFallbackKey;
    case Surface::kExportFailed:
      return kExportFailedKey;
    case Surface::kIoError: return kIoErrorKey;
    case Surface::kOpenFailed:
      return kOpenFailedKey;
  }
  return kUnknownKey;
}
/* D-C804-4: stable, never localized. */
inline const char* objectNameFor(Surface s) {
  switch (s) {
    case Surface::kParcelTitle:
      return "sell_land_parcel_title";
    case Surface::kExportFailed:
      return "poser_export_failed";
    case Surface::kIoError:
      return "poser_export_io_error";
    case Surface::kOpenFailed:
      return "poser_export_open_failed";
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

struct Label {
  std::string text;
  const char* key = kUnknownKey;
  bool valid = false;
  bool keyShown = false; /* locale missing */
  bool usedFallback = false;
};

inline Label resolvedOrKey(Surface s,
                           const std::string& r) {
  Label out;
  out.key = keyFor(s);
  out.valid = true;
  if (!blank(r)) {
    out.text = r;
    return out;
  }
  out.text = out.key;
  out.keyShown = true;
  return out;
}

/* D-C804-2: open failure is its own key. */
inline Label openFailed(const std::string& r) {
  return resolvedOrKey(Surface::kOpenFailed, r);
}

/* D-C804-3: message verbatim, else io_error. */
inline Label exportFailed(
    const std::string& tmpl,
    const std::string& message,
    const std::string& ioResolved) {
  Label out;
  out.key = kExportFailedKey;
  const std::string ph = "%1$s";
  std::size_t at = tmpl.find(ph);
  if (at == std::string::npos ||
      tmpl.find(ph, at + ph.size()) !=
          std::string::npos)
    return out; /* invalid template */
  std::string arg = message;
  if (blank(arg)) {
    Label io =
        resolvedOrKey(Surface::kIoError, ioResolved);
    arg = io.text;
    out.keyShown = io.keyShown;
    out.usedFallback = true;
  }
  out.text = tmpl.substr(0, at) + arg +
             tmpl.substr(at + ph.size());
  out.valid = true;
  return out;
}

/* D-C804-4: ifBlank name, shared fallback. */
inline Label parcelTitle(
    const std::string& name,
    const std::string& fallbackResolved) {
  if (!blank(name)) {
    Label out;
    out.key = kParcelFallbackKey;
    out.text = name;
    out.valid = true;
    return out;
  }
  Label out = resolvedOrKey(Surface::kParcelTitle,
                            fallbackResolved);
  out.usedFallback = true;
  return out;
}

class Policy {
 public:
  Label open(const std::string& r) {
    if (tornDown_) return refused();
    ++open_;
    return openFailed(r);
  }
  Label failed(const std::string& tmpl,
               const std::string& message,
               const std::string& ioResolved) {
    if (tornDown_) return refused();
    Label out = exportFailed(tmpl, message,
                             ioResolved);
    if (out.valid) ++failed_;
    return out;
  }
  Label title(const std::string& name,
              const std::string& fb) {
    if (tornDown_) return refused();
    ++title_;
    return parcelTitle(name, fb);
  }
  const char* resolveKey(const char* key) {
    if (tornDown_ || !isKnownKey(key)) {
      if (!tornDown_) ++unknown_;
      return key ? key : kUnknownKey;
    }
    return key;
  }
  int64_t openCount() const { return open_; }
  int64_t failedCount() const { return failed_; }
  int64_t titleCount() const { return title_; }
  int64_t unknown() const { return unknown_; }
  bool tornDown() const { return tornDown_; }
  std::string status() const {
    return tornDown_ ? "torn_down" : kStatusKey;
  }
  void teardown() {
    open_ = failed_ = title_ = unknown_ = 0;
    tornDown_ = true;
  }

 private:
  Label refused() {
    Label out;
    out.text = kUnknownKey;
    out.key = kUnknownKey;
    out.keyShown = true;
    return out;
  }
  bool tornDown_ = false;
  int64_t open_ = 0, failed_ = 0;
  int64_t title_ = 0, unknown_ = 0;
};

inline bool poserSellLandOk804() {
  Policy p;
  auto o = p.open("Ziel nicht zu oeffnen.");
  auto oMissing = openFailed("  ");
  auto f = p.failed("Export: %1$s", "disk full",
                    "E/A-Fehler");
  auto fFb = exportFailed("Export: %1$s", " ",
                          "E/A-Fehler");
  auto fKey = exportFailed("Export: %1$s", "",
                           "");
  auto bad = exportFailed("Export", "x", "y");
  auto dup = exportFailed("%1$s %1$s", "x", "y");
  auto t = p.title("  Beach  ", "Parzelle");
  auto tFb = parcelTitle(" \t", "Parzelle");
  auto tKey = parcelTitle("", "");
  return kCycle == 804 && kDecisions == 4 &&
         kKeyCount == 4 && kNewKeyCount == 2 &&
         kLocaleCount == 11 &&
         isKnownKey(kParcelFallbackKey) &&
         isKnownKey(kExportFailedKey) &&
         isKnownKey(kIoErrorKey) &&
         isKnownKey(kOpenFailedKey) &&
         !isKnownKey("world_poser_export_nope") &&
         std::strcmp(kParcelFallbackKey,
                     kExportFailedKey) < 0 &&
         std::strcmp(kExportFailedKey,
                     kIoErrorKey) < 0 &&
         std::strcmp(kIoErrorKey,
                     kOpenFailedKey) < 0 &&
         o.valid && !o.keyShown &&
         std::strcmp(o.key, kOpenFailedKey) == 0 &&
         oMissing.keyShown &&
         oMissing.text == kOpenFailedKey &&
         f.valid && f.text == "Export: disk full" &&
         !f.usedFallback &&
         fFb.text == "Export: E/A-Fehler" &&
         fFb.usedFallback && !fFb.keyShown &&
         fKey.text ==
             std::string("Export: ") + kIoErrorKey &&
         fKey.keyShown && !bad.valid && !dup.valid &&
         t.text == "  Beach  " && !t.usedFallback &&
         tFb.text == "Parzelle" && tFb.usedFallback &&
         tKey.keyShown &&
         tKey.text == kParcelFallbackKey &&
         p.openCount() == 1 &&
         p.failedCount() == 1 &&
         p.titleCount() == 1 && p.unknown() == 0;
}

}  // namespace linkpoint::posersellland
