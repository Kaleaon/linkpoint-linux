/* PeopleResidentFallbackPolicy — mirror cycle 766.
 * Origin: Android c719f72a "Localize resident
 * fallbacks and friend action in People screens"
 * (8cc982d4..c719f72a audit; rest merge/CI/test/
 * Compose-decompose, Apple 93a1133f test-import
 * only), translated to Linux: Qt6 desktop,
 * mouse+keyboard, resizable People/radar panes
 * over base linuxX64/linuxArm64 C ABI. Names/
 * friendship/connection arrive from base; this
 * governs only fallback + friend-action KEYs.
 *
 * D-C766-1 three new KEYs, one reused: exact
 *   social_people_a_resident_fallback (hidden-
 *   name display), social_people_resident_fallback
 *   (unknown owner, walk-to label, remove-friend
 *   confirm name, and the entity-kind argument
 *   of every formatEntityActionLabel site across
 *   Friends / radar avatar / radar moderation),
 *   social_people_unfriend; Add Friend REUSES
 *   existing social_profile_extras_add_friend,
 *   never a duplicate. Never hardcoded English
 *   "A resident"/"Resident"/"resident"/"Unfriend"/
 *   "Add Friend" in localised UI/a11y labels.
 * D-C766-2 hidden vs unknown stay distinct:
 *   hideNames -> a_resident KEY regardless of a
 *   known name (name never leaks); shown + known
 *   non-blank name -> name verbatim; shown +
 *   missing/blank name -> resident KEY. The two
 *   fallbacks are never conflated/swapped.
 * D-C766-3 fallback sites resolve once: object
 *   owner (knownName miss), walk-to label and
 *   remove-friend confirm each take known name
 *   else resident KEY; entity-kind arg is always
 *   resident KEY (even when display name known/
 *   hidden), resolved once per card/row so Qt
 *   signal lambdas stay non-re-resolving.
 * D-C766-4 friend action + consumer: isFriend ->
 *   unfriend KEY + person-remove icon, else
 *   add_friend KEY + person-add; chip enabled
 *   only when connected. Qt objectName + KEY
 *   only, polite AT-SPI, no focus steal, keyboard-
 *   first; counters hidden/unknown/friendAction;
 *   teardown clears + refuses (fallbacks still
 *   safe KEYs, uncounted).
 * Defects not copied: English fallback in
 * localised label; lowercase entity arg; hidden
 * name leaking; a_resident/resident conflation;
 * duplicate Add Friend string; enabled friend
 * chip while disconnected; per-lambda re-resolve.
 */
#pragma once
#include <cstdint>
#include <string>

namespace linkpoint::peoplefallback {

inline constexpr int kCycle = 766;
inline constexpr int kDecisions = 4;
inline constexpr int kNewKeyCount = 3;
inline constexpr int kSiteGroupCount = 5;
inline constexpr const char* kStatusObjectName =
    "people_fallback_status";
inline constexpr const char* kStatusKey =
    "shell.social.people_fallback_status";
inline constexpr const char* kAResidentKey =
    "social_people_a_resident_fallback";
inline constexpr const char* kResidentKey =
    "social_people_resident_fallback";
inline constexpr const char* kUnfriendKey =
    "social_people_unfriend";
inline constexpr const char* kAddFriendKey =
    "social_profile_extras_add_friend";

inline bool isBlank(const std::string& s) {
  for (char c : s)
    if (c != ' ' && c != '\t' && c != '\n' && c != '\r')
      return false;
  return true;
}

struct DisplayName {
  bool isKey = false;      /* true: text is a KEY */
  std::string text;        /* KEY or verbatim name */
  bool hidden = false;
};

/* D-C766-2. */
inline DisplayName displayName(bool hideNames,
                               const std::string& name) {
  if (hideNames) return {true, kAResidentKey, true};
  if (!isBlank(name)) return {false, name, false};
  return {true, kResidentKey, false};
}

/* D-C766-3: owner / walk-to / remove-confirm. */
inline DisplayName nameOrResident(
    const std::string& name) {
  if (!isBlank(name)) return {false, name, false};
  return {true, kResidentKey, false};
}

/* D-C766-1/3: entity-kind arg, always resident. */
inline const char* entityKindKey() { return kResidentKey; }

enum class FriendIcon : int { kPersonAdd = 0,
                              kPersonRemove = 1 };
struct FriendAction {
  const char* labelKey = nullptr;
  FriendIcon icon = FriendIcon::kPersonAdd;
  bool enabled = false;
};

/* D-C766-4. */
inline FriendAction friendAction(bool isFriend,
                                 bool isConnected) {
  return {isFriend ? kUnfriendKey : kAddFriendKey,
          isFriend ? FriendIcon::kPersonRemove
                   : FriendIcon::kPersonAdd,
          isConnected};
}

inline bool peopleFallbackOk766() {
  return kCycle == 766 && kDecisions == 4 &&
         kNewKeyCount == 3 && kSiteGroupCount == 5;
}

class Policy {
 public:
  DisplayName display(bool hideNames,
                      const std::string& name) {
    DisplayName d = displayName(hideNames, name);
    if (!tornDown_) {
      if (d.hidden) ++hidden_;
      else if (d.isKey) ++unknown_;
    }
    return d;
  }
  FriendAction action(bool isFriend, bool isConnected) {
    if (!tornDown_) ++friendAction_;
    return friendAction(isFriend, isConnected);
  }
  int64_t hidden() const { return hidden_; }
  int64_t unknown() const { return unknown_; }
  int64_t friendActions() const { return friendAction_; }
  bool tornDown() const { return tornDown_; }
  std::string status() const {
    return tornDown_ ? "torn_down" : kStatusKey;
  }
  void teardown() {
    hidden_ = unknown_ = friendAction_ = 0;
    tornDown_ = true;
  }
 private:
  bool tornDown_ = false;
  int64_t hidden_ = 0, unknown_ = 0, friendAction_ = 0;
};

}  // namespace linkpoint::peoplefallback
