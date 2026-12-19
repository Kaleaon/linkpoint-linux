/* LandmarkFallbackL10nPolicy — c789.
 * Origin: Android 119df818 "i18n(region-
 * restart): localize unnamed-landmark
 * fallback" (sole commit in
 * 5cea9ecc..119df818, 1c/14f exact via PAT
 * compare; Apple 51c76142..91fa7210 = c785
 * MCP + c788 EEP l10n already mirrored on
 * Linux + ParcelInfo ternary, trivial).
 * Android exact: buildRestartLandmarkOptions
 * label = item.name.trim().ifEmpty {
 * fallbackName }, fallbackName resolved by
 * BOTH hosts (NotificationCenterUi,
 * SystemDialogSheetHost) from
 * region_restart_landmark_fallback_name in
 * 11 locales; dedupe by resolved asset then
 * item, NULL asset skipped, favorites first.
 * Linux gap grep-verified: c729 has the
 * dedupe but no fallback key — an unnamed
 * landmark showed an empty/English label.
 * Translated to Linux parameters: Qt6
 * desktop, mouse+keyboard, multi-window,
 * Filament Vulkan over base linuxX64/
 * linuxArm64 C ABI; QListWidget + AT-SPI
 * are shell concerns, the KEY + label
 * contract is shared.
 *
 * D-C789-1 catalogue: exactly 1 key,
 *   region_restart_landmark_fallback_name,
 *   KEY-only (no English "Landmark" literal
 *   in the shell); 11 locales; both host
 *   surfaces (notification card, system
 *   dialog) must resolve the SAME key —
 *   neither host may invent its own label.
 * D-C789-2 label: name is trimmed (ASCII
 *   whitespace); non-empty trimmed name is
 *   the label verbatim; empty/whitespace-
 *   only name uses the caller-resolved
 *   fallback text; if the fallback itself
 *   is empty/whitespace (missing locale),
 *   the label is the KEY itself so the gap
 *   is visible, never silently English.
 * D-C789-3 options: favorites first
 *   (stable), NULL/empty asset skipped,
 *   dedupe by asset then item (first wins,
 *   so the favorite's label survives);
 *   every surviving option carries its
 *   resolved label + usedFallback flag so
 *   AT-SPI can distinguish a real name from
 *   the generic fallback.
 * D-C789-4 consumer: Qt objectName + KEY
 *   only, reason ok/fallback/unknown-host;
 *   polite AT-SPI, no focus steal, arrow-
 *   key list; counters per reason;
 *   teardown clears counters and refuses
 *   until re-created.
 * Defects not copied: hardcoded English
 * "Landmark" fallback; empty label row;
 * per-host divergent fallback; English
 * fallback masking a missing locale;
 * duplicate asset/item rows.
 */
#pragma once
#include <algorithm>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

namespace linkpoint::lmfallback {

inline constexpr int kCycle = 789;
inline constexpr int kDecisions = 4;
inline constexpr int kKeyCount = 1;
inline constexpr int kLocaleCount = 11;
inline constexpr int kHostCount = 2;
inline constexpr const char* kFallbackKey =
    "region_restart_landmark_fallback_name";
inline constexpr const char* kStatusObjectName =
    "landmark_fallback_l10n_status";
inline constexpr const char* kStatusKey =
    "shell.session.landmark_fallback_l10n_status";
inline constexpr const char* kOkKey =
    "landmark_fallback_l10n_ok";
inline constexpr const char* kFallbackUsedKey =
    "landmark_fallback_l10n_fallback_used";
inline constexpr const char* kUnknownHostKey =
    "landmark_fallback_l10n_unknown_host";

enum class Reason : int {
  kOk = 0, kFallback = 1, kUnknownHost = 2
};
enum class Host : int {
  kNotification = 0, kSystemDialog = 1
};

inline const char* reasonKey(Reason r) {
  switch (r) {
    case Reason::kOk: return kOkKey;
    case Reason::kFallback: return kFallbackUsedKey;
    case Reason::kUnknownHost: return kUnknownHostKey;
  }
  return kUnknownHostKey;
}
inline bool isKnownKey(const char* key) {
  return key && std::strcmp(key, kFallbackKey) == 0;
}
inline bool hostValid(Host h) {
  return h == Host::kNotification ||
         h == Host::kSystemDialog;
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
  bool usedFallback = false;
  bool keyShown = false; /* locale missing */
};

/* D-C789-2. */
inline Label resolveLabel(const std::string& name,
                          const std::string& fallback) {
  Label out;
  const std::string t = trim(name);
  if (!t.empty()) { out.text = t; return out; }
  out.usedFallback = true;
  const std::string f = trim(fallback);
  if (!f.empty()) { out.text = f; return out; }
  out.text = kFallbackKey;
  out.keyShown = true;
  return out;
}

struct Item {
  std::string itemId;
  std::string assetId; /* empty = NULL asset */
  std::string name;
  bool favorite = false;
};
struct Option {
  std::string itemId;
  std::string assetId;
  Label label;
  bool favorite = false;
};

/* D-C789-3: favorites first (stable), NULL
 * asset skipped, dedupe asset then item. */
inline std::vector<Option> buildOptions(
    const std::vector<Item>& in,
    const std::string& fallback) {
  std::vector<Item> sorted = in;
  std::stable_sort(sorted.begin(), sorted.end(),
      [](const Item& a, const Item& b) {
        return a.favorite > b.favorite;
      });
  std::vector<Option> out;
  for (const Item& it : sorted) {
    if (it.assetId.empty()) continue;
    bool dup = false;
    for (const Option& kept : out)
      if (kept.assetId == it.assetId ||
          kept.itemId == it.itemId)
        dup = true;
    if (dup) continue;
    out.push_back(Option{it.itemId, it.assetId,
                         resolveLabel(it.name, fallback),
                         it.favorite});
  }
  return out;
}

class Policy {
 public:
  /* D-C789-1/4: both hosts, same key. */
  std::vector<Option> optionsFor(
      Host host, const std::vector<Item>& in,
      const std::string& fallback) {
    if (tornDown_ || !hostValid(host)) {
      finish(Reason::kUnknownHost);
      return {};
    }
    auto out = buildOptions(in, fallback);
    bool anyFallback = false;
    for (const Option& o : out)
      if (o.label.usedFallback) anyFallback = true;
    finish(anyFallback ? Reason::kFallback
                       : Reason::kOk);
    return out;
  }
  const char* resolveKey(const char* key) {
    if (tornDown_ || !isKnownKey(key)) {
      finish(Reason::kUnknownHost);
      return key ? key : kUnknownHostKey;
    }
    finish(Reason::kOk);
    return key;
  }
  int64_t ok() const { return ok_; }
  int64_t fallback() const { return fallback_; }
  int64_t unknownHost() const { return unknown_; }
  bool tornDown() const { return tornDown_; }
  std::string status() const {
    return tornDown_ ? "torn_down" : kStatusKey;
  }
  void teardown() {
    ok_ = fallback_ = unknown_ = 0;
    tornDown_ = true;
  }

 private:
  void finish(Reason r) {
    if (tornDown_) return;
    if (r == Reason::kOk) ++ok_;
    else if (r == Reason::kFallback) ++fallback_;
    else ++unknown_;
  }
  bool tornDown_ = false;
  int64_t ok_ = 0, fallback_ = 0, unknown_ = 0;
};

inline bool landmarkFallbackOk789() {
  Policy p;
  auto opts = p.optionsFor(Host::kNotification,
      {{"i1", "a1", "  Home  ", false},
       {"i2", "a2", "   ", true},
       {"i3", "a1", "Dup", false},
       {"i4", "", "NoAsset", false}},
      "Landmarke");
  auto missing = resolveLabel("", "  ");
  return kCycle == 789 && kDecisions == 4 &&
         kKeyCount == 1 && kLocaleCount == 11 &&
         kHostCount == 2 && isKnownKey(kFallbackKey) &&
         !isKnownKey("region_restart_nope") &&
         opts.size() == 2 && opts[0].favorite &&
         opts[0].label.usedFallback &&
         opts[0].label.text == "Landmarke" &&
         opts[1].label.text == "Home" &&
         !opts[1].label.usedFallback &&
         missing.keyShown &&
         missing.text == kFallbackKey &&
         p.fallback() == 1;
}

}  // namespace linkpoint::lmfallback
