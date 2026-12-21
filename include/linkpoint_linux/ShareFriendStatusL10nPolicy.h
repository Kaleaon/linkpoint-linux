/* ShareFriendStatusL10nPolicy - c851.
 * Origin: Android e3891584 "feat(i18n):
 * localized friend online/offline status
 * in share picker" (4df79d87..81be326f;
 * 81be326f is a Compose lifecycle CI
 * migration, no Linux facet). Resident
 * picker friend rows hardcoded English
 * "Online"/"Offline" subtitles and sorted
 * by comparing the subtitle to the
 * "Online" literal. New keys
 * inventory_share_friend_status_online /
 * _offline, all 11 locales, sorted,
 * English byte-identical, wording matching
 * presence_status_*.
 * Linux gap grep-verified: neither key in
 * this tree; c677 owns the share picker,
 * c847 owns presence_status_* for people
 * surfaces -- distinct keys, untouched.
 * Apple a62d8259 HUD visibility catalog
 * x11 queued for a later cycle.
 * Translated to Linux parameters: Qt6
 * desktop inventory share QDialog friend
 * list (mouse+keyboard, QListView rows),
 * stable unlocalized objectName, AT-SPI
 * row name "name, status", base
 * linuxX64/linuxArm64 C ABI. No Compose
 * surface copied; list plumbing is the
 * Qt mount's (U-66).
 *
 * D-C851-1 status subtitle: online ->
 *   inventory_share_friend_status_online,
 *   offline -> ..._offline. Caller-
 *   resolved label; no third state is
 *   invented for this picker row.
 * D-C851-2 sort: online friends first,
 *   then name (ASCII case-insensitive),
 *   then id for a stable deterministic
 *   desktop order. Sort keys on the
 *   boolean presence flag, NEVER on the
 *   localized subtitle text -- a locale
 *   whose online/offline words sort the
 *   other way, or a KEY fallback, must
 *   not reorder recipients.
 * D-C851-3 row accessibility: AT-SPI
 *   name joins non-blank friend name and
 *   resolved status with ", "; blank
 *   name is refused (no anonymous
 *   recipient row). objectName
 *   inventory_share_friend_status.
 * D-C851-4 consumer/fallback: blank,
 *   '%'-bearing or control-bearing
 *   label, or unknown locale, shows the
 *   KEY itself -- never the English seam
 *   strings, which exist here only as
 *   byte-identical test seams. Counters
 *   online/offline/sorts/rows/key-shown/
 *   refusals; teardown refuses.
 * Defects not copied: hardcoded English
 * subtitles, and sorting by comparing
 * display text to a literal.
 */
#pragma once
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstring>
#include <optional>
#include <string>
#include <vector>

namespace linkpoint::sharefriendstatus {

inline constexpr int kCycle = 851;
inline constexpr int kDecisions = 4;
inline constexpr int kKeyCount = 2;
inline constexpr int kLocaleCount = 11;
inline constexpr const char* kOnlineKey =
    "inventory_share_friend_status_online";
inline constexpr const char* kOfflineKey =
    "inventory_share_friend_status_offline";
inline constexpr const char* kEnglishOnlineSeam = "Online";
inline constexpr const char* kEnglishOfflineSeam = "Offline";
inline constexpr const char* kObjectName =
    "inventory_share_friend_status";
inline constexpr std::array<const char*, 11> kLocales = {
    "en", "ar", "de", "es", "fr", "it",
    "ja", "ko", "pt-rBR", "ru", "zh-rCN"};
// Sorted key order as landed in catalogs.
inline constexpr std::array<const char*, 2> kKeys = {
    kOfflineKey, kOnlineKey};

struct Row {
  std::string id;
  std::string name;
  bool online = false;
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
inline std::string lowerAscii(std::string s) {
  for (char& c : s)
    if (c >= 'A' && c <= 'Z') c = char(c - 'A' + 'a');
  return s;
}

class Policy {
 public:
  // D-C851-1: friend-row status subtitle.
  std::optional<std::string> statusLabel(
      const std::string& locale, bool online,
      const std::string& label) {
    if (tornDown_) {
      ++refusals_;
      return std::nullopt;
    }
    if (online) ++online_; else ++offline_;
    return resolve(locale, label,
                   online ? kOnlineKey : kOfflineKey);
  }

  // D-C851-2: online first, then name, then id.
  std::optional<std::vector<Row>> sortRows(
      std::vector<Row> rows) {
    if (tornDown_) {
      ++refusals_;
      return std::nullopt;
    }
    ++sorts_;
    std::stable_sort(rows.begin(), rows.end(),
                     [](const Row& a, const Row& b) {
                       if (a.online != b.online)
                         return a.online > b.online;
                       const std::string an =
                           lowerAscii(a.name);
                       const std::string bn =
                           lowerAscii(b.name);
                       if (an != bn) return an < bn;
                       return a.id < b.id;
                     });
    return rows;
  }

  // D-C851-3: AT-SPI row name.
  std::optional<std::string> rowAccessibleName(
      const std::string& locale, const Row& row,
      const std::string& label) {
    if (tornDown_ || blank(row.name)) {
      ++refusals_;
      return std::nullopt;
    }
    auto status = statusLabel(locale, row.online, label);
    if (!status) return std::nullopt;
    ++rows_;
    return row.name + ", " + *status;
  }

  void teardown() { tornDown_ = true; }
  int online() const { return online_; }
  int offline() const { return offline_; }
  int sorts() const { return sorts_; }
  int rows() const { return rows_; }
  int keyShown() const { return keyShown_; }
  int refusals() const { return refusals_; }

 private:
  std::string resolve(const std::string& locale,
                      const std::string& label,
                      const char* key) {
    bool bad = !knownLocale(locale) || blank(label) ||
               label.find('%') != std::string::npos;
    for (unsigned char c : label)
      if (c < 0x20 || c == 0x7f) bad = true;
    if (bad) {
      ++keyShown_;
      return key;
    }
    return label;
  }
  bool tornDown_ = false;
  int online_ = 0, offline_ = 0, sorts_ = 0;
  int rows_ = 0, keyShown_ = 0, refusals_ = 0;
};

inline bool shareFriendStatusOk851() {
  Policy p;
  auto on = p.statusLabel("de", true, "Online");
  auto off = p.statusLabel("de", false, "Offline");
  auto sorted = p.sortRows({{"2", "bob", false},
                            {"3", "Alice", true},
                            {"1", "alice", true},
                            {"4", "Zed", false}});
  auto row = p.rowAccessibleName(
      "fr", {"9", "Mina", true}, "En ligne");
  auto anon = p.rowAccessibleName(
      "fr", {"9", "  ", true}, "En ligne");
  auto blankLabel = p.statusLabel("de", true, " ");
  auto pct = p.statusLabel("de", false, "%1$s");
  auto unknownLocale = p.statusLabel("xx", true, "Online");
  const int onC = p.online(), offC = p.offline(),
            so = p.sorts(), rw = p.rows(),
            ks = p.keyShown(), rf = p.refusals();
  p.teardown();
  auto after = p.statusLabel("de", true, "Online");
  auto afterSort = p.sortRows({});
  return kCycle == 851 && kDecisions == 4 &&
         kKeyCount == 2 && kLocaleCount == 11 &&
         std::strcmp(kKeys[0], kOfflineKey) == 0 &&
         std::strcmp(kKeys[1], kOnlineKey) == 0 &&
         std::strcmp(kObjectName,
                     "inventory_share_friend_status") == 0 &&
         on && *on == "Online" && off && *off == "Offline" &&
         sorted && sorted->size() == 4 &&
         (*sorted)[0].id == "1" && (*sorted)[1].id == "3" &&
         (*sorted)[2].id == "2" && (*sorted)[3].id == "4" &&
         row && *row == "Mina, En ligne" && !anon &&
         blankLabel && *blankLabel == kOnlineKey && pct &&
         *pct == kOfflineKey && unknownLocale &&
         *unknownLocale == kOnlineKey &&
         std::string(kEnglishOnlineSeam) == "Online" &&
         std::string(kEnglishOfflineSeam) == "Offline" &&
         onC == 4 && offC == 2 && so == 1 && rw == 1 &&
         ks == 3 && rf == 1 && !after && !afterSort;
}

}  // namespace linkpoint::sharefriendstatus
