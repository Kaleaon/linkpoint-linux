/* ExpandableStateL10nPolicy - c823.
 * Origin: Android 19487cf3 "i18n(a11y):
 * localize expanded/collapsed TalkBack
 * state defaults" (newest c2bf41dc..
 * b4be5978; benchmark/GLES-scope/test
 * facets in range queued, Apple
 * cf76c499..3a3c17b9 is c822 mirror).
 * Android: ThemedDropdownSelector (only
 * caller BuyLandModal group selector, no
 * labels passed) and inventory recents
 * toggle via linkpointExpandableState
 * both fell back to hardcoded English
 * "Expanded"/"Collapsed". Selector now
 * defaults to existing a11y_state_*
 * resources (x11, English byte-identical);
 * non-composable modifier REQUIRES
 * explicit labels, no English default;
 * recents passes localized resources.
 * English builders stay pure-JVM seams.
 * Linux gap grep-verified: no a11y_state_*
 * key in tree. Translated: Qt6 desktop
 * mouse+keyboard, AT-SPI expanded state
 * + accessibleDescription, stable
 * unlocalized objectNames; no TalkBack/
 * Compose parameter copied. Missing
 * locale = KEY, never English.
 *
 * D-C823-1 catalogue: 2 existing keys
 *   sorted, KEY-only, 0 new, x11 locales
 *   (en ar de es fr it ja ko pt-rBR ru
 *   zh-rCN); neither template carries a
 *   conversion; expanded/collapsed labels
 *   must be distinct.
 * D-C823-2 defaults vs explicit (Android
 *   verbatim): composable-equivalent
 *   dropdown selector may default, and
 *   its default resolves a11y_state_*
 *   fresh per locale, never a literal;
 *   plain trigger helper requires BOTH
 *   explicit labels -- blank/missing on
 *   either side is invalid, never an
 *   English fallback for the other state.
 *   Selection is by expanded bool alone.
 * D-C823-3 surface: AT-SPI expanded state
 *   carries the bool, accessibleDescription
 *   carries the localized text, under the
 *   caller's stable objectName (dropdown
 *   selector / inventory recents toggle);
 *   not a live region (state-changed
 *   event, no polite-announcement spam);
 *   no extra focus, no layout change.
 * D-C823-4 consumer: missing/blank locale
 *   shows the KEY itself, never English;
 *   malformed (%-bearing) or identical
 *   pair invalid; counters expanded/
 *   collapsed/default/explicit/key-shown/
 *   unknown; teardown clears + refuses.
 * Defects not copied: hardcoded English
 * defaults, silent fallback on one side,
 * English masking, frozen locale, same
 * label both states, localized objectName,
 * live-region spam, bool/text mismatch.
 */
#pragma once
#include <cstdint>
#include <cstring>
#include <string>

namespace linkpoint::expandablestate {

inline constexpr int kCycle = 823;
inline constexpr int kDecisions = 4;
inline constexpr int kKeyCount = 2;
inline constexpr int kNewKeyCount = 0;
inline constexpr int kLocaleCount = 11;
inline constexpr const char* kCollapsedKey =
    "a11y_state_collapsed";
inline constexpr const char* kExpandedKey =
    "a11y_state_expanded";
inline constexpr const char* kDropdownObjectName =
    "themed_dropdown_selector";
inline constexpr const char* kRecentsObjectName =
    "inventory_quick_recents_toggle";
inline constexpr const char* kStatusObjectName =
    "expandable_state_l10n_status";
inline constexpr const char* kStatusKey =
    "shell.expandable_state.l10n_status";
inline constexpr const char* kUnknownKey =
    "expandable_state_l10n_unknown_key";

inline const char* const* catalogue() {
  static const char* keys[] = {kCollapsedKey,
                               kExpandedKey};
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
  return s.find_first_not_of(" \t\r\n\f\v") ==
         std::string::npos;
}
inline bool templateOk(const std::string& t) {
  return !blank(t) &&
         t.find('%') == std::string::npos;
}

struct Message {
  std::string text;
  const char* key = kUnknownKey;
  const char* objectName = kDropdownObjectName;
  bool valid = false;
  bool keyShown = false;
  bool expanded = false;
  bool explicitLabels = false;
  bool liveRegion = false;
  std::string accessibleDescription() const {
    return valid ? text : std::string();
  }
};

class Policy {
 public:
  // Selector default: resolved is the fresh
  // a11y_state_* value (blank = missing).
  Message describeDefault(
      bool expanded, const std::string& resolved,
      const char* objectName = kDropdownObjectName) {
    if (tornDown_) return refused(expanded);
    Message out = base(expanded, objectName, false);
    if (blank(resolved)) {
      out.text = out.key;
      out.keyShown = true;
      out.valid = true;
      ++keyShown_;
      count(expanded, false);
      return out;
    }
    if (!templateOk(resolved)) {
      ++unknown_;
      return out;
    }
    out.text = resolved;
    out.valid = true;
    count(expanded, false);
    return out;
  }
  // Plain trigger: both labels explicit and
  // required; no default on either side.
  Message describeExplicit(
      bool expanded,
      const std::string& expandedLabel,
      const std::string& collapsedLabel,
      const char* objectName = kRecentsObjectName) {
    if (tornDown_) return refused(expanded);
    Message out = base(expanded, objectName, true);
    if (!templateOk(expandedLabel) ||
        !templateOk(collapsedLabel) ||
        expandedLabel == collapsedLabel) {
      ++unknown_;
      return out;
    }
    out.text = expanded ? expandedLabel
                        : collapsedLabel;
    out.valid = true;
    count(expanded, true);
    return out;
  }
  const char* resolveKey(const char* key) {
    if (tornDown_ || !isKnownKey(key)) {
      if (!tornDown_) ++unknown_;
      return key ? key : kUnknownKey;
    }
    return key;
  }
  int64_t expandedCount() const { return expanded_; }
  int64_t collapsedCount() const {
    return collapsed_;
  }
  int64_t defaultCount() const { return default_; }
  int64_t explicitCount() const { return explicit_; }
  int64_t keyShownCount() const { return keyShown_; }
  int64_t unknown() const { return unknown_; }
  bool tornDown() const { return tornDown_; }
  std::string status() const {
    return tornDown_ ? "torn_down" : kStatusKey;
  }
  void teardown() {
    expanded_ = collapsed_ = default_ = 0;
    explicit_ = keyShown_ = unknown_ = 0;
    tornDown_ = true;
  }

 private:
  Message base(bool expanded,
               const char* objectName,
               bool explicitLabels) {
    Message out;
    out.expanded = expanded;
    out.explicitLabels = explicitLabels;
    out.key = expanded ? kExpandedKey
                       : kCollapsedKey;
    out.objectName = objectName ? objectName
                                : kUnknownKey;
    return out;
  }
  void count(bool expanded, bool explicitLabels) {
    if (expanded) ++expanded_; else ++collapsed_;
    if (explicitLabels) ++explicit_;
    else ++default_;
  }
  Message refused(bool expanded) {
    Message out;
    out.expanded = expanded;
    out.text = kUnknownKey;
    out.keyShown = true;
    return out;
  }
  bool tornDown_ = false;
  int64_t expanded_ = 0, collapsed_ = 0;
  int64_t default_ = 0, explicit_ = 0;
  int64_t keyShown_ = 0, unknown_ = 0;
};

inline bool expandableStateOk823() {
  Policy p;
  auto defExp = p.describeDefault(true, "Déplié");
  auto defCol = p.describeDefault(false, "Replié");
  auto missing = p.describeDefault(true, " ");
  auto exp = p.describeExplicit(true, "Déplié",
                                "Replié");
  auto col = p.describeExplicit(false, "Déplié",
                                "Replié");
  auto blankOne = p.describeExplicit(true, "Déplié",
                                     "");
  auto same = p.describeExplicit(false, "X", "X");
  auto pct = p.describeDefault(false, "%1$s");
  bool ordered =
      std::strcmp(catalogue()[0], catalogue()[1]) < 0 &&
      isKnownKey(kExpandedKey) &&
      isKnownKey(kCollapsedKey) &&
      !isKnownKey("a11y_state_unknown");
  int64_t e = p.expandedCount(), c = p.collapsedCount();
  int64_t d = p.defaultCount(), x = p.explicitCount();
  int64_t ks = p.keyShownCount(), unk = p.unknown();
  p.teardown();
  auto after = p.describeDefault(true, "Déplié");
  return kCycle == 823 && kDecisions == 4 &&
         kKeyCount == 2 && kNewKeyCount == 0 &&
         kLocaleCount == 11 && ordered &&
         defExp.valid && defExp.expanded &&
         defExp.key == kExpandedKey &&
         defExp.text == "Déplié" &&
         !defExp.liveRegion && !defExp.explicitLabels &&
         std::strcmp(defExp.objectName,
                     kDropdownObjectName) == 0 &&
         defCol.valid && !defCol.expanded &&
         defCol.key == kCollapsedKey &&
         defCol.text == "Replié" &&
         missing.valid && missing.keyShown &&
         missing.text == kExpandedKey &&
         exp.valid && exp.explicitLabels &&
         exp.text == "Déplié" &&
         std::strcmp(exp.objectName,
                     kRecentsObjectName) == 0 &&
         col.valid && col.text == "Replié" &&
         !blankOne.valid && !same.valid &&
         !pct.valid && e == 3 && c == 2 &&
         d == 3 && x == 2 && ks == 1 && unk == 3 &&
         p.expandedCount() == 0 && !after.valid;
}

}  // namespace linkpoint::expandablestate
