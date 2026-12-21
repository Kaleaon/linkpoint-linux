/* PeoplePresenceFollowL10nPolicy - c847.
 * Origin: Android 9926675d "feat(i18n):
 * localized people presence and follow
 * labels" (iOS 880b3600 same contract).
 * Friend presence "Online"/"Offline"/
 * "Status unknown", blocked suffix on
 * friend-detail status, and radar
 * "Follow" chip were hardcoded English
 * in PeopleScreens. Online/Offline reuse
 * presence_status_online/offline, blocked
 * suffix reuses social_people_badge_
 * blocked, following state reuses
 * social_people_stop; "Status unknown"
 * and "Follow" use new social_people_
 * status_unknown and social_people_
 * follow, all 11 locales, sorted,
 * English byte-identical. 6 keys total.
 * Linux gap grep-verified: none of the
 * six keys in this tree.
 * Translated to Linux parameters: Qt6
 * desktop people/friends list + friend
 * detail dialog + radar panel (mouse+
 * keyboard), stable unlocalized
 * objectNames, AT-SPI polite presence
 * announcement, base linuxX64/
 * linuxArm64 C ABI. No Compose surface
 * copied; list/radar plumbing is the
 * Qt mount's (U-66).
 *
 * D-C847-1 presence: tri-state only --
 *   Online/Offline/Unknown map to
 *   presence_status_online /
 *   presence_status_offline /
 *   social_people_status_unknown.
 *   Unknown is never collapsed to
 *   Offline. Caller-resolved label.
 * D-C847-2 detail status: presence
 *   label plus, iff blocked, " · " +
 *   caller-resolved social_people_
 *   badge_blocked. Unblocked detail
 *   never consults the blocked label.
 * D-C847-3 radar follow chip: not
 *   following -> social_people_follow
 *   with Walk icon; following ->
 *   social_people_stop with Stop icon.
 *   Label and icon switch together.
 * D-C847-4 consumer/fallback: blank
 *   or '%'-bearing label, or unknown
 *   locale, shows the KEY itself --
 *   never the English seam strings,
 *   which exist here only as byte-
 *   identical test seams. objectNames
 *   friend_presence / friend_detail_
 *   status / radar_follow_chip;
 *   counters online/offline/unknown/
 *   blocked/follow/stop/key-shown/
 *   refusals; teardown refuses.
 * Defects not copied: hardcoded English
 * presence/blocked/follow labels, and
 * unknown presence shown as offline.
 */
#pragma once
#include <array>
#include <cstdint>
#include <cstring>
#include <optional>
#include <string>

namespace linkpoint::peoplepresencefollow {

inline constexpr int kCycle = 847;
inline constexpr int kDecisions = 4;
inline constexpr int kNewKeyCount = 2;
inline constexpr int kKeyCount = 6;
inline constexpr int kLocaleCount = 11;
inline constexpr const char* kOnlineKey =
    "presence_status_online";
inline constexpr const char* kOfflineKey =
    "presence_status_offline";
inline constexpr const char* kUnknownKey =
    "social_people_status_unknown";
inline constexpr const char* kBlockedKey =
    "social_people_badge_blocked";
inline constexpr const char* kFollowKey =
    "social_people_follow";
inline constexpr const char* kStopKey =
    "social_people_stop";
inline constexpr const char* kEnglishOnlineSeam = "Online";
inline constexpr const char* kEnglishOfflineSeam = "Offline";
inline constexpr const char* kEnglishUnknownSeam =
    "Status unknown";
inline constexpr const char* kEnglishBlockedSeam = "Blocked";
inline constexpr const char* kEnglishFollowSeam = "Follow";
inline constexpr const char* kEnglishStopSeam = "Stop";
inline constexpr std::array<const char*, 11> kLocales = {
    "en", "ar", "de", "es", "fr", "it",
    "ja", "ko", "pt-rBR", "ru", "zh-rCN"};
// Sorted key order as landed in catalogs.
inline constexpr std::array<const char*, 6> kKeys = {
    kOfflineKey, kOnlineKey, kBlockedKey,
    kFollowKey, kUnknownKey, kStopKey};
inline constexpr std::array<const char*, 3> kObjectNames = {
    "friend_presence", "friend_detail_status",
    "radar_follow_chip"};

enum class Presence : int {
  Online = 0,
  Offline = 1,
  Unknown = 2
};
enum class FollowIcon : int { Walk = 0, Stop = 1 };

struct FollowChip {
  std::string label;
  FollowIcon icon;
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

class Policy {
 public:
  // D-C847-1: tri-state presence label.
  std::optional<std::string> presence(
      const std::string& locale, Presence state,
      const std::string& label) {
    if (tornDown_) {
      ++refusals_;
      return std::nullopt;
    }
    const char* key = state == Presence::Online
                          ? kOnlineKey
                          : state == Presence::Offline
                                ? kOfflineKey
                                : kUnknownKey;
    if (state == Presence::Online) ++online_;
    else if (state == Presence::Offline) ++offline_;
    else ++unknown_;
    return resolve(locale, label, key);
  }

  // D-C847-2: detail status, blocked suffix iff blocked.
  std::optional<std::string> detailStatus(
      const std::string& locale, Presence state,
      const std::string& presenceLabel, bool blocked,
      const std::string& blockedLabel) {
    auto base = presence(locale, state, presenceLabel);
    if (!base) return std::nullopt;
    if (!blocked) return base;
    ++blockedSuffixes_;
    return *base + " \xC2\xB7 " +
           resolve(locale, blockedLabel, kBlockedKey);
  }

  // D-C847-3: follow/stop chip, label+icon together.
  std::optional<FollowChip> followChip(
      const std::string& locale, bool following,
      const std::string& label) {
    if (tornDown_) {
      ++refusals_;
      return std::nullopt;
    }
    if (following) ++stopChips_;
    else ++followChips_;
    return FollowChip{
        resolve(locale, label,
                following ? kStopKey : kFollowKey),
        following ? FollowIcon::Stop : FollowIcon::Walk};
  }

  void teardown() { tornDown_ = true; }
  int online() const { return online_; }
  int offline() const { return offline_; }
  int unknown() const { return unknown_; }
  int blockedSuffixes() const { return blockedSuffixes_; }
  int followChips() const { return followChips_; }
  int stopChips() const { return stopChips_; }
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
  int online_ = 0, offline_ = 0, unknown_ = 0;
  int blockedSuffixes_ = 0, followChips_ = 0;
  int stopChips_ = 0, keyShown_ = 0, refusals_ = 0;
};

inline bool peoplePresenceFollowOk847() {
  Policy p;
  auto on = p.presence("de", Presence::Online, "Online");
  auto off = p.presence("de", Presence::Offline, "Offline");
  auto unk = p.presence("de", Presence::Unknown,
                        "Status unbekannt");
  auto detail = p.detailStatus("de", Presence::Online,
                               "Online", true, "Blockiert");
  auto plain = p.detailStatus("de", Presence::Offline,
                              "Offline", false, "");
  auto follow = p.followChip("de", false, "Folgen");
  auto stop = p.followChip("de", true, "Stoppen");
  auto blankUnknown = p.presence("de", Presence::Unknown, " ");
  auto unknownLocale = p.followChip("xx", false, "Folgen");
  auto pct = p.detailStatus("de", Presence::Online, "Online",
                            true, "%1$s");
  const int onC = p.online(), offC = p.offline(),
            unkC = p.unknown(), blk = p.blockedSuffixes(),
            fol = p.followChips(), stp = p.stopChips(),
            ks = p.keyShown(), rf = p.refusals();
  p.teardown();
  auto after = p.presence("de", Presence::Online, "Online");
  return kCycle == 847 && kDecisions == 4 &&
         kNewKeyCount == 2 && kKeyCount == 6 &&
         kLocaleCount == 11 &&
         std::strcmp(kKeys[0], kOfflineKey) == 0 &&
         std::strcmp(kKeys[1], kOnlineKey) == 0 &&
         std::strcmp(kKeys[2], kBlockedKey) == 0 &&
         std::strcmp(kKeys[3], kFollowKey) == 0 &&
         std::strcmp(kKeys[4], kUnknownKey) == 0 &&
         std::strcmp(kKeys[5], kStopKey) == 0 &&
         on && *on == "Online" && off && *off == "Offline" &&
         unk && *unk == "Status unbekannt" && detail &&
         *detail == "Online \xC2\xB7 Blockiert" && plain &&
         *plain == "Offline" && follow &&
         follow->label == "Folgen" &&
         follow->icon == FollowIcon::Walk && stop &&
         stop->label == "Stoppen" &&
         stop->icon == FollowIcon::Stop && blankUnknown &&
         *blankUnknown == kUnknownKey && unknownLocale &&
         unknownLocale->label == kFollowKey && pct &&
         *pct == std::string("Online \xC2\xB7 ") + kBlockedKey &&
         std::string(kEnglishUnknownSeam) == "Status unknown" &&
         std::string(kEnglishFollowSeam) == "Follow" &&
         onC == 3 && offC == 2 && unkC == 2 && blk == 2 &&
         fol == 2 && stp == 1 && ks == 3 && rf == 0 &&
         !after;
}

}  // namespace linkpoint::peoplepresencefollow
