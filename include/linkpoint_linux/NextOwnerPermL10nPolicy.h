/* NextOwnerPermL10nPolicy - c843.
 * Origin: Android
 * e3e2b16a8c745b19838eac8397128c63bf927c83
 * "feat(i18n): localized object-buy
 * next-owner permission labels"
 * (newest in cd66523e..e3e2b16a).
 * ObjectBuySheetLogic.formatNextOwnerPerms
 * hardcoded English Copy/Modify/
 * Transfer/No transfer under each
 * contained item in the purchase
 * preview. The helper now takes label
 * parameters (English defaults kept as
 * the test seam) and the in-dialog
 * caller passes the existing
 * upload_perm_copy/modify/transfer keys
 * plus the new
 * commerce_object_buy_perm_no_transfer
 * key, all 11 locales, sorted, English
 * byte-identical to the old labels.
 * Linux gap grep-verified:
 * ShoppingSheets.h formatNextOwnerPerms
 * still hardcoded the four English
 * labels and none of the 4 keys
 * appeared in include/docs/tools.
 * Translated to Linux parameters:
 * Qt6 desktop object-buy QDialog
 * contained-item rows (mouse+keyboard,
 * resizable multi-window), stable
 * unlocalized objectName, static row
 * text (not a live region), Filament
 * Vulkan over base linuxX64/linuxArm64
 * C ABI. No Compose surface copied.
 *
 * D-C843-1 catalogue: 4 keys x11
 *   KEY-only sorted (1 new
 *   commerce_object_buy_perm_no_
 *   transfer + 3 existing upload_perm_*
 *   reused, never duplicated under a
 *   commerce alias). No conversion in
 *   any label; a label carrying '%'
 *   is malformed and refused whole,
 *   never half-formatted. No English
 *   production default.
 * D-C843-2 mask semantics: PERM_COPY
 *   0x8000 / PERM_MODIFY 0x4000 /
 *   PERM_TRANSFER 0x2000 (the
 *   ShoppingSheets constants); parts
 *   render in Copy, Modify, Transfer
 *   order joined by " \xc2\xb7 "
 *   regardless of bit order; unrelated
 *   bits (including sign) are ignored;
 *   no relevant bit renders the
 *   no-transfer label alone, never an
 *   empty string.
 * D-C843-3 label injection + seam:
 *   the caller supplies the four
 *   resolved labels aligned to the
 *   catalogue; only labels the mask
 *   actually needs are consulted; a
 *   needed blank label shows its KEY
 *   (never an empty part, never an
 *   English fallback).
 *   englishSeam reproduces the
 *   historical English for tests/logs
 *   only, byte-identical to the old
 *   hardcoded output, never as the
 *   consumer default.
 * D-C843-4 consumer: contained-item
 *   row renders "typeLabel \xc2\xb7
 *   perms"; missing/blank template or
 *   unknown locale shows the KEY
 *   itself for that part; stable
 *   objectName
 *   object_buy_next_owner_perms,
 *   counters renders/refusals/
 *   key-shown; teardown refuses.
 * Defects not copied: hardcoded
 * English perm labels inside a
 * localized dialog, blank resolved
 * label rendered as an empty part.
 */
#pragma once
#include <array>
#include <cstdint>
#include <cstring>
#include <optional>
#include <string>
#include <vector>

namespace linkpoint::nextownerperm {

inline constexpr int kCycle = 843;
inline constexpr int kDecisions = 4;
inline constexpr int kKeyCount = 4;
inline constexpr int kLocaleCount = 11;
inline constexpr int64_t kPermCopy = 0x00008000;
inline constexpr int64_t kPermModify = 0x00004000;
inline constexpr int64_t kPermTransfer = 0x00002000;
inline constexpr const char* kObjectName =
    "object_buy_next_owner_perms";

inline constexpr std::array<const char*, 11> kLocales = {
    "en", "ar", "de", "es", "fr", "it",
    "ja", "ko", "pt-rBR", "ru", "zh-rCN"};
// Sorted catalogue; index 0 is the new key, 1..3 the
// pre-existing upload_perm_* keys Android reuses.
inline constexpr std::array<const char*, 4> kKeys = {
    "commerce_object_buy_perm_no_transfer",
    "upload_perm_copy",
    "upload_perm_modify",
    "upload_perm_transfer"};

// Catalogue index of each label slot.
inline constexpr int kNoTransfer = 0;
inline constexpr int kCopy = 1;
inline constexpr int kModify = 2;
inline constexpr int kTransfer = 3;

inline bool blank(const std::string& s) {
  return s.find_first_not_of(" \t\r\n\f\v") ==
         std::string::npos;
}
inline bool knownLocale(const std::string& locale) {
  for (const char* l : kLocales)
    if (locale == l) return true;
  return false;
}
// Label slots the mask needs, in render order.
inline std::vector<int> neededSlots(int64_t mask) {
  std::vector<int> slots;
  if (mask & kPermCopy) slots.push_back(kCopy);
  if (mask & kPermModify) slots.push_back(kModify);
  if (mask & kPermTransfer) slots.push_back(kTransfer);
  if (slots.empty()) slots.push_back(kNoTransfer);
  return slots;
}
// Historical English, test/log seam only; byte-identical
// to the pre-c843 hardcoded ShoppingSheets output.
inline std::string englishSeam(int64_t mask) {
  static const char* kEnglish[4] = {
      "No transfer", "Copy", "Modify", "Transfer"};
  std::string out;
  for (int slot : neededSlots(mask)) {
    if (!out.empty()) out += " \xc2\xb7 ";
    out += kEnglish[slot];
  }
  return out;
}

class Policy {
 public:
  // labels are the caller-resolved catalogue values,
  // aligned to kKeys. Only needed slots are consulted.
  std::optional<std::string> render(
      const std::string& locale, int64_t mask,
      const std::array<std::string, 4>& labels) {
    if (tornDown_) {
      ++refusals_;
      return std::nullopt;
    }
    std::string out;
    for (int slot : neededSlots(mask)) {
      const std::string& label = labels[size_t(slot)];
      std::string part;
      if (!knownLocale(locale) || blank(label)) {
        part = kKeys[slot];
        ++keyShown_;
      } else if (label.find('%') != std::string::npos) {
        ++refusals_;
        return std::nullopt;
      } else {
        part = label;
      }
      if (!out.empty()) out += " \xc2\xb7 ";
      out += part;
    }
    ++renders_;
    return out;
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

inline bool nextOwnerPermOk843() {
  Policy p;
  const std::array<std::string, 4> de = {
      "Keine \xc3\x9c" "bertragung", "Kopieren",
      "Bearbeiten", "Weitergeben"};
  auto all = p.render("de", 0xE000, de);
  auto copyModify = p.render("de", 0xC000, de);
  auto none = p.render("de", 0, de);
  auto unrelated = p.render(
      "de", int64_t(0x7FFFFFFF) & ~int64_t(0xE000), de);
  auto modifyOnly = p.render("de", 0x4000, de);
  // Unneeded blank labels are never consulted.
  const std::array<std::string, 4> sparse = {
      "", "Copy", "", ""};
  auto sparseCopy = p.render("en", 0x8000, sparse);
  // Needed blank label shows its KEY, never empty.
  auto blankNeeded = p.render("en", 0x4000, sparse);
  // A label carrying a conversion is malformed whole.
  const std::array<std::string, 4> malformed = {
      "No transfer", "Copy %1$s", "Modify", "Transfer"};
  auto badLabel = p.render("en", 0x8000, malformed);
  // Unknown locale shows the KEY for each needed part.
  auto unknown = p.render("xx", 0xA000, de);
  bool ordered = true;
  for (int i = 1; i < kKeyCount; ++i)
    ordered = ordered &&
              std::strcmp(kKeys[i - 1], kKeys[i]) < 0;
  const int r = p.renders(), f = p.refusals(),
            ks = p.keyShown();
  p.teardown();
  auto after = p.render("de", 0xE000, de);
  return kCycle == 843 && kDecisions == 4 &&
         kKeyCount == 4 && kLocaleCount == 11 &&
         ordered &&
         englishSeam(0xE000) ==
             "Copy \xc2\xb7 Modify \xc2\xb7 Transfer" &&
         englishSeam(0xC000) == "Copy \xc2\xb7 Modify" &&
         englishSeam(0) == "No transfer" &&
         englishSeam(-1) ==
             "Copy \xc2\xb7 Modify \xc2\xb7 Transfer" &&
         all && *all == "Kopieren \xc2\xb7 Bearbeiten "
                         "\xc2\xb7 Weitergeben" &&
         copyModify &&
         *copyModify == "Kopieren \xc2\xb7 Bearbeiten" &&
         none && *none == de[0] && unrelated &&
         *unrelated == de[0] && modifyOnly &&
         *modifyOnly == "Bearbeiten" && sparseCopy &&
         *sparseCopy == "Copy" && blankNeeded &&
         *blankNeeded == "upload_perm_modify" &&
         !badLabel && unknown &&
         *unknown == "upload_perm_copy \xc2\xb7 "
                     "upload_perm_transfer" &&
         r == 8 && f == 1 && ks == 3 && !after;
}

}  // namespace linkpoint::nextownerperm
