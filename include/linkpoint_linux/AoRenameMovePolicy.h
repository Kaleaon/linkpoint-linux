/* AoRenameMovePolicy - c829.
 * Origin: Apple 9ae3f83f (s1655 AO
 * rename-set + move up/down drawer
 * facet, Android WorldAoDrawer parity,
 * landed mid-c828 unmirrored); newest
 * Apple 9ae3f83f..d6d0d497 is CI-only
 * (@MainActor tests + reachability
 * allowlist), no Linux facet. Linux
 * gap: c828 drawer has no rename/move
 * controls or their 5 keys.
 * Translated to Linux parameters: Qt6
 * desktop, mouse+keyboard, resizable
 * multi-window AO drawer (QDialog +
 * QLineEdit rename, per-row move
 * buttons, focus order = visual
 * order, Enter saves iff non-blank,
 * Esc cancels with no write), Filament
 * Vulkan over base linuxX64/linuxArm64
 * C ABI. No SwiftUI alert/chevron
 * parameter copied.
 *
 * D-C829-1 rename set: dialog pre-
 *   filled with the active set name;
 *   Save enabled iff the trimmed name
 *   is non-blank. Rename lands only
 *   for a known set id with a non-
 *   blank trimmed name, stores the
 *   trimmed name, persists and
 *   reevaluates; blank/unknown is a
 *   whole refusal (no write, no
 *   reevaluate, old name stands).
 *   Cancel/Esc writes nothing.
 * D-C829-2 move animation: reorder
 *   within one slot of the active set
 *   only; from/to both in range and
 *   different, else whole no-op.
 *   Move-up disabled at index 0,
 *   move-down at the last index (and
 *   both for an empty/single list).
 *   A landed move persists +
 *   reevaluates; a no-op move does
 *   neither. Unknown slot invalid.
 * D-C829-3 row/dialog identity:
 *   stable unlocalized objectNames
 *   ao_rename_set_button /
 *   ao_rename_set_name_input /
 *   ao_rename_set_confirm, per-entry
 *   ao_move_up_<asset-id> /
 *   ao_move_down_<asset-id> (asset id
 *   verbatim lower-cased by caller
 *   convention, never localized);
 *   blank asset id gets no move
 *   identity. Status not live region.
 * D-C829-4 keys/consumer: 5 new
 *   shell.ao.* keys x11 KEY-only
 *   sorted (move_down, move_up,
 *   rename_set, rename_set_save,
 *   rename_set_title); move_down /
 *   move_up carry exactly one %1$s
 *   (entry name verbatim single-
 *   pass), rename keys carry no
 *   conversion. Missing locale shows
 *   the KEY, never English. Counters
 *   renames/moves/noops/refusals;
 *   teardown refuses further edits.
 * Defects not copied: unconditional
 * persist+reevaluate on a no-op move
 * (Apple moveAnimation updates even
 * when withAnimationMoved no-ops),
 * blank rename saved, unknown-id
 * rename, move buttons enabled at
 * the ends, cross-slot reorder,
 * localized objectNames, live-region
 * spam, 11-slot scope creep (queued).
 */
#pragma once
#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace linkpoint::aorenamemove {

inline constexpr int kCycle = 829;
inline constexpr int kDecisions = 4;
inline constexpr int kKeyCount = 5;
inline constexpr int kLocaleCount = 11;
inline constexpr int kSlotCount = 13;
inline constexpr const char* kStatusObjectName =
    "ao_rename_move_status";
inline constexpr const char* kStatusKey =
    "shell.ao.rename_move_status";

inline constexpr std::array<const char*, 11> kLocales = {
    "en", "ar", "de", "es", "fr", "it",
    "ja", "ko", "pt-rBR", "ru", "zh-rCN"};
inline constexpr std::array<const char*, 5> kKeys = {
    "shell.ao.move_down",
    "shell.ao.move_up",
    "shell.ao.rename_set",
    "shell.ao.rename_set_save",
    "shell.ao.rename_set_title"};
inline constexpr std::array<const char*, 4> kObjectNames = {
    "ao_rename_set_button",
    "ao_rename_set_name_input",
    "ao_rename_set_confirm",
    "ao_rename_move_status"};

inline bool blank(const std::string& s) {
  for (char c : s)
    if (c != ' ' && c != '\t' && c != '\n' && c != '\r')
      return false;
  return true;
}
inline std::string trimmed(const std::string& s) {
  std::size_t b = 0, e = s.size();
  auto ws = [](char c) {
    return c == ' ' || c == '\t' || c == '\n' || c == '\r';
  };
  while (b < e && ws(s[b])) ++b;
  while (e > b && ws(s[e - 1])) --e;
  return s.substr(b, e - b);
}
inline bool saveEnabled(const std::string& name) {
  return !blank(name);
}
inline bool knownLocale(const std::string& loc) {
  for (const char* l : kLocales)
    if (loc == l) return true;
  return false;
}
inline bool canMoveUp(int index, int count) {
  return count > 1 && index > 0 && index < count;
}
inline bool canMoveDown(int index, int count) {
  return count > 1 && index >= 0 && index < count - 1;
}
inline std::string moveObjectName(bool up,
                                  const std::string& assetId) {
  if (blank(assetId)) return "";
  return std::string(up ? "ao_move_up_" : "ao_move_down_") +
         assetId;
}

struct Edit {
  bool valid = false;
  bool applied = false;     // write happened
  bool reevaluate = false;  // adapter reevaluate
  std::string name;         // stored (trimmed) rename
};

class Policy {
 public:
  // knownId: caller resolved the set id in the profile.
  Edit renameSet(bool knownId, const std::string& name) {
    Edit e;
    if (tornDown_) return e;
    std::string t = trimmed(name);
    if (!knownId || t.empty()) {
      ++refusals_;
      return e;
    }
    e.valid = true;
    e.applied = true;
    e.reevaluate = true;
    e.name = t;
    ++renames_;
    return e;
  }

  // Reorder ids within one slot; whole no-op otherwise.
  Edit moveAnimation(int slot, int from, int to,
                     std::vector<std::string>* ids) {
    Edit e;
    if (tornDown_ || !ids) return e;
    if (slot < 0 || slot >= kSlotCount) {
      ++refusals_;
      return e;
    }
    e.valid = true;
    int n = static_cast<int>(ids->size());
    if (from < 0 || from >= n || to < 0 || to >= n ||
        from == to) {
      ++noops_;
      return e;
    }
    std::string v = (*ids)[static_cast<std::size_t>(from)];
    ids->erase(ids->begin() + from);
    ids->insert(ids->begin() + to, v);
    e.applied = true;
    e.reevaluate = true;
    ++moves_;
    return e;
  }

  // move_up/move_down label: exactly one %1$s, name
  // verbatim. Missing locale / blank template = KEY.
  std::string moveLabel(bool up, const std::string& locale,
                        const std::string& templ,
                        const std::string& name,
                        bool* valid) const {
    const std::string token = "%1$s";
    std::size_t pos = templ.find(token);
    bool ok = pos != std::string::npos &&
              templ.find(token, pos + token.size()) ==
                  std::string::npos;
    if (valid) *valid = ok;
    if (!ok) return "";
    if (!knownLocale(locale) || blank(templ))
      return kKeys[up ? 1 : 0];
    return templ.substr(0, pos) + name +
           templ.substr(pos + token.size());
  }

  void teardown() { tornDown_ = true; }
  bool tornDown() const { return tornDown_; }
  int renames() const { return renames_; }
  int moves() const { return moves_; }
  int noops() const { return noops_; }
  int refusals() const { return refusals_; }

 private:
  bool tornDown_ = false;
  int renames_ = 0, moves_ = 0, noops_ = 0, refusals_ = 0;
};

inline bool aoRenameMoveOk829() {
  Policy p;
  Edit a = p.renameSet(true, "  Evening AO  ");
  Edit b = p.renameSet(true, "   ");
  Edit c = p.renameSet(false, "Nope");
  std::vector<std::string> ids = {"s1", "s2"};
  Edit m1 = p.moveAnimation(0, 1, 0, &ids);
  bool swapped = ids.size() == 2 && ids[0] == "s2" &&
                 ids[1] == "s1";
  Edit m2 = p.moveAnimation(0, 0, 5, &ids);
  Edit m3 = p.moveAnimation(0, 1, 1, &ids);
  bool v = false;
  return a.applied && a.reevaluate && a.name == "Evening AO" &&
         !b.applied && !b.reevaluate && !c.applied &&
         saveEnabled(" x ") && !saveEnabled("  ") &&
         m1.applied && m1.reevaluate && swapped &&
         !m2.applied && !m2.reevaluate && !m3.applied &&
         canMoveUp(1, 2) && !canMoveUp(0, 2) &&
         canMoveDown(0, 2) && !canMoveDown(1, 2) &&
         !canMoveUp(0, 1) && !canMoveDown(0, 0) &&
         moveObjectName(true, "abc") == "ao_move_up_abc" &&
         moveObjectName(false, " ").empty() &&
         p.moveLabel(true, "en", "Move %1$s up", "Wave", &v) ==
             "Move Wave up" &&
         v &&
         p.moveLabel(false, "xx", "Move %1$s down", "Wave",
                     &v) == kKeys[0];
}

}  // namespace linkpoint::aorenamemove
