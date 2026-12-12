/* Mirror cycle 487 (Linux): owed PR #223 delta check.
 * Cycle 486 judged Android PR #223 (merge
 * 47ac9a4cd8fc40869419410c1b33a12edc70d389, head
 * 0b3f86ed, 6f +286/-57) already-mirrored via c457
 * LocalizationCatalog + c458 call sites and fell
 * through to PR #192. Re-checked against the exact
 * #223 delta this cycle: the c457/c458 guardrail
 * (>=0.95 coverage) is present, but NONE of the 37
 * new string keys + 1 plural, the contents plural, the teleport
 * key-domain fix, the 4 zero-literal surfaces, or
 * the <=488 wrapper ratchet existed on Linux
 * (grep: zero hits). Real gap — this header lands
 * it. Read exact via PAT gh.py (pulls/223/files,
 * strings_social/commerce at head, GH_LIMIT large).
 * Credits c457/c458 (catalog/coverage algorithm,
 * reused, not duplicated), c463 ShoppingSheets
 * (buy surface), U-76 self-update. Base untouched.
 *
 * D-C487-1 COMMERCE KEYS (ObjectBuySheet): 17 new
 *   strings + 1 plural in strings_commerce.xml,
 *   exact English below. Contents header: plural
 *   commerce_object_buy_contents_count (one/other)
 *   when contents loaded, _contents_unavailable on
 *   error, _contents_loading otherwise (loaded
 *   wins over error). Empty-contents copy splits
 *   on saleType==3. Delivery summary: saleType 1
 *   original / 3 contents-folder / else Received
 *   Items; folder name = props.name, else display
 *   name, else purchased_contents_folder literal
 *   key. Feedback: purchased / insufficient-short
 *   (L$%1$d have, L$%2$d need) / disconnected /
 *   failed (exception message wins when present);
 *   InvalidSale reason passes through unlocalized
 *   (server text, defect-not-to-copy (a) recorded,
 *   not silently "fixed"). Confirm button:
 *   processing vs confirm-with-price; cancel uses
 *   commerce-domain key, NOT action_cancel; close
 *   a11y label is commerce_object_buy_close_preview.
 * D-C487-2 SHELL UPDATE KEYS (UpdateGate): 20 new
 *   shell_update_* strings, exact English below.
 *   States Available / Downloading (non-dismissible,
 *   determinate progress %1$d%% + tag, else
 *   indeterminate) / NeedsInstallPermission /
 *   Failed (message passes through) + settings row
 *   check/checking/up-to-date. Later key is shared
 *   by Available + Permission dialogs. Linux
 *   translation: QDialog (modal, Esc = Later where
 *   dismissible, disabled while downloading),
 *   QProgressBar, AT-SPI roles; the Android
 *   install-permission body is catalogued verbatim
 *   for parity but the Linux surface maps that
 *   state to the distro package/AppImage prompt —
 *   no Android Settings copy is shown on Linux.
 * D-C487-3 TELEPORT KEY DOMAIN: landmark-teleport
 *   confirm in InfoScreens moves from
 *   commerce_grid_search_teleport to
 *   social_info_teleport (both English "Teleport";
 *   domain ownership fix only, no copy change).
 *   Linux rule: a key's domain is its surface's
 *   domain; borrowing across domains is a defect.
 * D-C487-4 GUARDRAIL WIDENING: coverage scan root
 *   widens ui/ -> whole viewer tree, >=55 files,
 *   coverage = localized/(localized+hardcoded)
 *   >= 0.95 (c457 algorithm credited). Four
 *   zero-literal surfaces (InfoScreens,
 *   GridSplashPanel, ObjectBuySheet, UpdateGate):
 *   must contain stringResource( and zero
 *   non-exempt hardcoded Text literals. Linux
 *   equivalents named below; Qt tr()/QT_TR_NOOP
 *   is the localized call, bare QStringLiteral
 *   English in a widget ctor is the hardcoded form.
 * D-C487-5 WRAPPER RATCHET: hardcoded non-exempt
 *   literals in wrapper call args
 *   (ThemedSwitchRow/ThemedRadioRow title+summary,
 *   ThemedSectionTitle title, ThemedHudChip label,
 *   showSnackbar message+actionLabel; named arg in
 *   the param set, or positional arg 0) plus
 *   contentDescription= literals, counted over the
 *   whole viewer tree, must stay <= 488. Scanner
 *   below ports extractCallArgs/splitTopLevelArgs
 *   exactly (paren depth, string/escape aware,
 *   fun-decl excluded). Ratchet only tightens.
 * D-C487-6 LINUX PARAMETERS: QTranslator contexts
 *   "commerce"/"shell" (c457), Qt %1/%2 + .arg()
 *   for %1$s/%1$d, numerus %n for the contents
 *   plural, fallback English source never blank/
 *   never key, pseudo-locale debug-only. No new
 *   translations invented (en source only, as
 *   c457). Defects-not-to-copy: (a) InvalidSale
 *   reason + Failed message unlocalized passthrough
 *   is Android behaviour, recorded not endorsed;
 *   (b) contents-loaded silently wins over a
 *   contents error; (c) ratchet 488 is an Android
 *   tree count — Linux adopts the ceiling + method,
 *   not the Android breakdown numbers.
 */
#ifndef LINKPOINT_LINUX_LOCALIZATION_RESTORE_H
#define LINKPOINT_LINUX_LOCALIZATION_RESTORE_H

#include "linkpoint_linux/LocalizationCatalog.h"

#include <cctype>
#include <string>
#include <utility>
#include <vector>

namespace linkpoint {
namespace l10nrestore {

inline constexpr int kPrFiles = 6;
inline constexpr int kPrAdditions = 286;
inline constexpr int kPrDeletions = 57;
inline constexpr int kCommerceNewStrings = 17;
inline constexpr int kCommerceNewPlurals = 1;
inline constexpr int kShellNewStrings = 20;
inline constexpr int kRatchetCeiling = 488;
inline constexpr int kZeroLiteralSurfaces = 4;

struct Key { const char* domain; const char* name;
  const char* english; };
// Exact #223 additions, in patch order.
inline const std::vector<Key>& newKeys() {
  static const std::vector<Key> v = {
    {"commerce","commerce_object_buy_close_preview",
     "Close purchase preview"},
    {"commerce","commerce_object_buy_contents_loading",
     "Contents (loading\xE2\x80\xA6)"},
    {"commerce","commerce_object_buy_contents_unavailable",
     "Contents (unavailable)"},
    {"commerce","commerce_object_buy_loading_contents",
     "Loading object contents\xE2\x80\xA6"},
    {"commerce","commerce_object_buy_no_contained_items",
     "No contained items reported for this object."},
    {"commerce","commerce_object_buy_no_extra_items",
     "No extra items inside; purchases the object itself."},
    {"commerce","commerce_object_buy_delivery_original",
     "Transfers original object in-world"},
    {"commerce","commerce_object_buy_delivery_contents",
     "Delivers live to \"%1$s\" folder"},
    {"commerce","commerce_object_buy_purchased_contents_folder",
     "Purchased Contents"},
    {"commerce","commerce_object_buy_delivery_received_items",
     "Delivers live to Received Items folder"},
    {"commerce","commerce_object_buy_cancel","Cancel"},
    {"commerce","commerce_object_buy_processing",
     "Processing\xE2\x80\xA6"},
    {"commerce","commerce_object_buy_confirm",
     "Confirm Buy %1$s"},
    {"commerce","commerce_object_buy_purchased",
     "Purchased %1$s (%2$s)"},
    {"commerce","commerce_object_buy_insufficient_balance_short",
     "Insufficient balance (have L$%1$d, need L$%2$d)."},
    {"commerce","commerce_object_buy_disconnected",
     "Not connected to simulator."},
    {"commerce","commerce_object_buy_failed",
     "Purchase failed."},
    {"shell","shell_update_available_title",
     "Update available"},
    {"shell","shell_update_ready_to_install",
     "Linkpoint %1$s is ready to install."},
    {"shell","shell_update_available_body",
     "You're on v%1$s. The new build downloads from "
     "the project's GitHub releases and installs over "
     "this one \xE2\x80\x94 your settings are kept."},
    {"shell","shell_update_now","Update now"},
    {"shell","shell_update_skip_version",
     "Skip this version"},
    {"shell","shell_update_later","Later"},
    {"shell","shell_update_downloading_title",
     "Downloading update"},
    {"shell","shell_update_downloading_progress",
     "%1$d%% of Linkpoint %2$s"},
    {"shell","shell_update_downloading_indeterminate",
     "Downloading Linkpoint %1$s\xE2\x80\xA6"},
    {"shell","shell_update_please_wait","Please wait"},
    {"shell","shell_update_permission_title",
     "Allow Linkpoint to install updates"},
    {"shell","shell_update_permission_body",
     "The update is downloaded, but Android needs "
     "your OK before Linkpoint can install it. Open "
     "Settings, turn on \"Allow from this source\" "
     "for Linkpoint, then come back here and tap "
     "Install."},
    {"shell","shell_update_open_settings",
     "Open Settings"},
    {"shell","shell_update_install","Install"},
    {"shell","shell_update_failed_title",
     "Update failed"},
    {"shell","shell_update_retry","Retry"},
    {"shell","shell_update_dismiss","Dismiss"},
    {"shell","shell_update_check_for_updates",
     "Check for updates"},
    {"shell","shell_update_checking",
     "Checking for updates\xE2\x80\xA6"},
    {"shell","shell_update_up_to_date",
     "You're on the latest version \xE2\x80\x94 v%1$s"},
  };
  return v;
}
// Patch accounting: strings_commerce.xml +21 lines
// = 17 strings + 4-line plural block below;
// strings_shell.xml +20 = 20 strings.
inline const l10n::Plural& contentsPlural() {
  static const l10n::Plural p = {"commerce",
    "commerce_object_buy_contents_count",
    "Contents (%1$d item)", "Contents (%1$d items)"};
  return p;
}
inline const Key* findKey(const std::string& name) {
  for (auto& k : newKeys())
    if (name == k.name) return &k;
  return nullptr;
}
inline int countDomain(const char* domain) {
  int n = 0;
  for (auto& k : newKeys())
    if (std::string(domain) == k.domain) ++n;
  return n;
}

// ---- D-C487-1 ObjectBuy selection logic ----
enum class ContentsHeader { Plural, Unavailable, Loading };
inline ContentsHeader contentsHeader(bool loaded,
    bool hasError) {
  if (loaded) return ContentsHeader::Plural;
  if (hasError) return ContentsHeader::Unavailable;
  return ContentsHeader::Loading;
}
inline const char* emptyContentsKey(int saleType) {
  return saleType == 3
    ? "commerce_object_buy_no_contained_items"
    : "commerce_object_buy_no_extra_items";
}
inline const char* deliveryKey(int saleType) {
  if (saleType == 1)
    return "commerce_object_buy_delivery_original";
  if (saleType == 3)
    return "commerce_object_buy_delivery_contents";
  return "commerce_object_buy_delivery_received_items";
}
// Folder fallback chain; "" means use the
// purchased_contents_folder key's English.
inline std::string deliveryFolderName(
    const std::string& propsName,
    const std::string& displayName) {
  if (!propsName.empty()) return propsName;
  if (!displayName.empty()) return displayName;
  return findKey(
    "commerce_object_buy_purchased_contents_folder")
    ->english;
}
enum class BuyFeedback { Purchased, Insufficient,
  InvalidSale, Disconnected, Failed };
inline const char* feedbackKey(BuyFeedback f) {
  switch (f) {
    case BuyFeedback::Purchased:
      return "commerce_object_buy_purchased";
    case BuyFeedback::Insufficient:
      return "commerce_object_buy_insufficient_balance_short";
    case BuyFeedback::Disconnected:
      return "commerce_object_buy_disconnected";
    case BuyFeedback::Failed:
      return "commerce_object_buy_failed";
    case BuyFeedback::InvalidSale:
      return "";  // server reason passthrough (a)
  }
  return "";
}
inline const char* confirmKey(bool submitting) {
  return submitting ? "commerce_object_buy_processing"
                    : "commerce_object_buy_confirm";
}

// ---- D-C487-2 UpdateGate logic ----
enum class UpdateState { Available, Downloading,
  NeedsInstallPermission, Failed, Checking, UpToDate,
  Idle };
inline bool updateDismissible(UpdateState s) {
  return s != UpdateState::Downloading;
}
inline const char* updateTitleKey(UpdateState s) {
  switch (s) {
    case UpdateState::Available:
      return "shell_update_available_title";
    case UpdateState::Downloading:
      return "shell_update_downloading_title";
    case UpdateState::NeedsInstallPermission:
      return "shell_update_permission_title";
    case UpdateState::Failed:
      return "shell_update_failed_title";
    default: return "";
  }
}
inline const char* downloadProgressKey(long long total) {
  return total > 0
    ? "shell_update_downloading_progress"
    : "shell_update_downloading_indeterminate";
}

// ---- D-C487-3 teleport key domain ----
inline constexpr const char* kLandmarkTeleportKey =
  "social_info_teleport";
inline constexpr const char* kLandmarkTeleportOldKey =
  "commerce_grid_search_teleport";
inline constexpr const char* kTeleportEnglish = "Teleport";
inline std::string keyDomain(const std::string& name) {
  auto pos = name.find('_');
  return pos == std::string::npos ? name
                                  : name.substr(0, pos);
}

// ---- D-C487-4/5 guardrail scanner (exact port) ----
inline const std::vector<std::string>&
zeroLiteralSurfaces() {
  static const std::vector<std::string> v = {
    "ui/InfoScreens.kt", "ui/GridSplashPanel.kt",
    "ui/ObjectBuySheet.kt", "update/UpdateGate.kt"};
  return v;
}
struct WrapperSpec { const char* call;
  std::vector<std::string> params; };
inline const std::vector<WrapperSpec>& wrapperSpecs() {
  static const std::vector<WrapperSpec> v = {
    {"ThemedSwitchRow", {"title", "summary"}},
    {"ThemedRadioRow", {"title", "summary"}},
    {"ThemedSectionTitle", {"title"}},
    {"ThemedHudChip", {"label"}},
    {"showSnackbar", {"message", "actionLabel"}},
  };
  return v;
}
inline bool identChar(char c) {
  return std::isalnum((unsigned char)c) || c == '_';
}
// Port of extractCallArgs: arg-list bodies for calls
// to callName, fun declarations excluded.
inline std::vector<std::string> extractCallArgs(
    const std::string& src, const std::string& callName) {
  std::vector<std::string> results;
  for (size_t at = 0;;) {
    size_t m = src.find(callName, at);
    if (m == std::string::npos) break;
    at = m + 1;
    if (m > 0 && identChar(src[m - 1])) continue;
    size_t open = m + callName.size();
    while (open < src.size() &&
           std::isspace((unsigned char)src[open])) ++open;
    if (open >= src.size() || src[open] != '(') continue;
    // fun-decl exclusion: "fun " in the 10 chars before
    size_t pfx = m >= 10 ? m - 10 : 0;
    std::string prefix = src.substr(pfx, m - pfx);
    bool isDecl = false;
    for (size_t i = 0; i + 3 <= prefix.size(); ++i) {
      if (prefix.compare(i, 3, "fun") == 0 &&
          (i == 0 || !identChar(prefix[i - 1]))) {
        size_t j = i + 3;
        bool ws = j < prefix.size() &&
          std::isspace((unsigned char)prefix[j]);
        while (j < prefix.size() &&
               std::isspace((unsigned char)prefix[j])) ++j;
        if (ws && j == prefix.size()) isDecl = true;
      }
    }
    if (isDecl) continue;
    size_t i = open + 1; int depth = 1; bool inStr = false;
    while (i < src.size() && depth > 0) {
      char c = src[i];
      if (inStr) {
        if (c == '\\') { i += 2; continue; }
        if (c == '"') inStr = false;
      } else {
        if (c == '"') inStr = true;
        else if (c == '(') ++depth;
        else if (c == ')') --depth;
      }
      ++i;
    }
    if (depth == 0)
      results.push_back(
        src.substr(open + 1, i - open - 2));
  }
  return results;
}
// Port of splitTopLevelArgs.
inline std::vector<std::string> splitTopLevelArgs(
    const std::string& argStr) {
  std::vector<std::string> args;
  int dp = 0, db = 0, dc = 0; bool inStr = false;
  size_t start = 0;
  for (size_t i = 0; i < argStr.size(); ++i) {
    char c = argStr[i];
    if (inStr) {
      if (c == '\\') { ++i; continue; }
      if (c == '"') inStr = false;
    } else {
      if (c == '"') inStr = true;
      else if (c == '(') ++dp;
      else if (c == ')') --dp;
      else if (c == '[') ++db;
      else if (c == ']') --db;
      else if (c == '{') ++dc;
      else if (c == '}') --dc;
      else if (c == ',' && dp == 0 && db == 0 && dc == 0) {
        args.push_back(l10n::trim(
          argStr.substr(start, i - start)));
        start = i + 1;
      }
    }
  }
  if (start < argStr.size()) {
    std::string tail = l10n::trim(argStr.substr(start));
    if (!tail.empty()) args.push_back(tail);
  }
  return args;
}
// Raw literal body if arg is exactly "...." (or
// name = "...." with name returned), else "" + false.
inline std::pair<bool, std::string> stringArg(
    const std::string& arg, std::string* namedOut) {
  std::string a = l10n::trim(arg);
  if (namedOut) *namedOut = "";
  size_t eq = a.find('=');
  if (eq != std::string::npos && eq > 0 &&
      a.find('"') > eq) {
    std::string name = l10n::trim(a.substr(0, eq));
    bool ident = !name.empty() &&
      (std::isalpha((unsigned char)name[0]) ||
       name[0] == '_');
    for (char c : name) ident = ident && identChar(c);
    if (ident) {
      if (namedOut) *namedOut = name;
      a = l10n::trim(a.substr(eq + 1));
    }
  }
  if (a.size() >= 2 && a.front() == '"' &&
      a.back() == '"')
    return {true, a.substr(1, a.size() - 2)};
  return {false, ""};
}
struct Ratchet { int total; int perWrapper[5];
  int contentDescription; bool pass; };
inline Ratchet ratchetCount(const std::string& src) {
  Ratchet r{0, {0, 0, 0, 0, 0}, 0, false};
  auto& specs = wrapperSpecs();
  for (size_t s = 0; s < specs.size(); ++s) {
    for (auto& argList :
         extractCallArgs(src, specs[s].call)) {
      auto args = splitTopLevelArgs(argList);
      for (size_t idx = 0; idx < args.size(); ++idx) {
        std::string named;
        auto [isStr, raw] = stringArg(args[idx], &named);
        if (!isStr) continue;
        bool counts = false;
        if (!named.empty()) {
          for (auto& p : specs[s].params)
            if (p == named) counts = true;
        } else if (idx == 0) counts = true;
        if (counts &&
            l10n::isNonExemptEnglishLiteral(raw)) {
          ++r.total; ++r.perWrapper[s];
        }
      }
    }
  }
  const std::string needle = "contentDescription";
  for (size_t at = 0;;) {
    size_t m = src.find(needle, at);
    if (m == std::string::npos) break;
    at = m + 1;
    size_t i = m + needle.size();
    while (i < src.size() &&
           std::isspace((unsigned char)src[i])) ++i;
    if (i >= src.size() || src[i] != '=') continue;
    ++i;
    while (i < src.size() &&
           std::isspace((unsigned char)src[i])) ++i;
    if (i >= src.size() || src[i] != '"') continue;
    std::string raw;
    for (size_t j = i + 1; j < src.size(); ++j) {
      if (src[j] == '\\' && j + 1 < src.size()) {
        raw += src[j]; raw += src[j + 1]; ++j; continue;
      }
      if (src[j] == '"') break;
      raw += src[j];
    }
    if (l10n::isNonExemptEnglishLiteral(raw)) {
      ++r.total; ++r.contentDescription;
    }
  }
  r.pass = r.total <= kRatchetCeiling;
  return r;
}
// Zero-literal surface check (D-C487-4): localized
// call present + zero non-exempt Text("...") literals.
inline int hardcodedTextLiterals(const std::string& src) {
  int n = 0;
  for (auto& argList : extractCallArgs(src, "Text")) {
    auto args = splitTopLevelArgs(argList);
    if (args.empty()) continue;
    std::string named;
    auto [isStr, raw] = stringArg(args[0], &named);
    if (isStr && (named.empty() || named == "text") &&
        l10n::isNonExemptEnglishLiteral(raw)) ++n;
  }
  return n;
}
inline bool zeroLiteralSurfaceOk(const std::string& src) {
  return src.find("stringResource(") !=
           std::string::npos &&
         hardcodedTextLiterals(src) == 0;
}
inline bool planOk(int windows, bool commerceKeys,
    bool shellKeys, bool teleportDomain,
    bool guardrail, bool qtContexts) {
  return windows >= 1 && commerceKeys && shellKeys &&
         teleportDomain && guardrail && qtContexts;
}

}  // namespace l10nrestore
}  // namespace linkpoint
#endif
