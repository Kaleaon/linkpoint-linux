/* EstateToolsL10nPolicy — c800.
 * Origin: Android 7344d743 "i18n(estate):
 * localize estate-tools dialogs, fallbacks,
 * and notices" exact via PAT commit read
 * (12f: EstateToolsSection + strings_settings
 * x11 locales), newest genuine landing in
 * Android 45c3ab7d..d6b0eda3 (213c/283f;
 * Apple 1da8d1a7..750e4b5a is SwiftLint
 * spaceAroundOperators format-only, no
 * Linux contract).
 * Android exact: EstateToolsSection still
 * hardcoded English in the deed-group
 * chooser fallback, estate-manager sender
 * fallback, parcel-name fallback (abandon
 * dialog, buy-pass body, reclaim/deed
 * bodies), reclaim/deed/restart confirm
 * title+body (bodies carry the parcel name
 * as %1$s), the not-connected buy-pass
 * error argument, and six success notices
 * (covenant requested, broadcast sent,
 * restart cancel requested, restart
 * scheduled, reclaim sent, deed sent).
 * Sixteen new settings_estate_tools_ keys
 * x11 locales, sorted.
 * Linux gap grep-verified: none of the
 * 16 keys in the tree.
 * Translated to Linux parameters: Qt6
 * desktop, resizable multi-window shell,
 * keyboard-first estate-tools panel +
 * modal confirm dialogs, AT-SPI polite
 * announcements, XDG config; KEY +
 * stable-id + selection contract is
 * shared, rendering is shell. Filament/
 * Vulkan and the base linuxX64/linuxArm64
 * C ABI are untouched.
 *
 * D-C800-1 catalogue: exactly 16 keys,
 *   11 locales each, unique, KEY-only;
 *   only reclaim_body and deed_body take
 *   one %1$s argument, all others zero;
 *   stable objectNames estate_tools_*
 *   never localize.
 * D-C800-2 selection: each surface maps
 *   to exactly its own key; the parcel
 *   fallback is the one shared fallback
 *   (abandon, buy-pass, reclaim, deed all
 *   resolve the same key, as Android's
 *   single parcelFallback value did);
 *   reclaim vs deed vs restart dialogs
 *   never borrow each other's title/body;
 *   an unknown dialog action is invalid —
 *   Android's else-branch silently showed
 *   the restart dialog for any unknown
 *   action, not copied.
 * D-C800-3 formatting: a non-blank parcel
 *   / group / manager name is preserved
 *   verbatim (Android ifBlank / ?: kept
 *   the original); a blank or absent name
 *   resolves through its fallback key —
 *   a present-but-blank group/manager
 *   name also falls back, where Android
 *   would have shown/sent the blank;
 *   caller-resolved text trimmed; missing
 *   locale shows the KEY itself, never
 *   English; reclaim/deed body templates
 *   must carry %1$s exactly once and the
 *   substituted label is the resolved
 *   parcel label, never a hardcoded
 *   "Parcel". The manager fallback is a
 *   wire sender argument
 *   (sendEstateOwnerMessage
 *   "simulatormessage"), localized exactly
 *   as Android now sends it.
 * D-C800-4 consumer: Qt objectName + KEY
 *   only, polite AT-SPI announcement for
 *   notices, modal confirm for dialogs,
 *   no focus steal beyond the modal the
 *   user opened; reasons ok/invalid;
 *   counters per reason; teardown
 *   clears/refuses.
 * Defects not copied: hardcoded English;
 * English masking missing locale; unknown
 * action defaulting to restart dialog;
 * blank group/manager name shown or sent
 * on the wire; parcel name dropped or
 * duplicated by a body template without /
 * with repeated %1$s; localized
 * objectNames; reclaim/deed/restart key
 * borrowing.
 */
#pragma once
#include <cstdint>
#include <cstring>
#include <string>

namespace linkpoint::estatetools {

inline constexpr int kCycle = 800;
inline constexpr int kDecisions = 4;
inline constexpr int kKeyCount = 16;
inline constexpr int kLocaleCount = 11;
inline constexpr int kSurfaceCount = 16;
inline constexpr const char* kStatusObjectName =
    "estate_tools_l10n_status";
inline constexpr const char* kStatusKey =
    "shell.estate_tools.l10n_status";
inline constexpr const char* kOkKey =
    "estate_tools_l10n_ok";
inline constexpr const char* kInvalidKey =
    "estate_tools_l10n_invalid";

enum class Surface : int {
  kChooseGroup = 0,
  kCovenantRequested = 1,
  kManagerFallback = 2,
  kBroadcastSent = 3,
  kRestartCancelRequested = 4,
  kParcelFallback = 5,
  kReclaimTitle = 6,
  kReclaimBody = 7,
  kDeedTitle = 8,
  kDeedBody = 9,
  kRestartTitle = 10,
  kRestartBody = 11,
  kNotConnected = 12,
  kReclaimSent = 13,
  kDeedSent = 14,
  kRestartScheduled = 15
};
enum class Action : int {
  kReclaim = 0,
  kDeed = 1,
  kRestart = 2,
  kUnknown = 3
};
enum class Reason : int { kOk = 0, kInvalid = 1 };

struct Row {
  Surface surface;
  const char* key;
  const char* stableId; /* never localizes */
  int argCount;
};
inline constexpr Row kRows[kSurfaceCount] = {
  {Surface::kChooseGroup,
   "settings_estate_tools_choose_group",
   "estate_tools_choose_group", 0},
  {Surface::kCovenantRequested,
   "settings_estate_tools_covenant_requested",
   "estate_tools_covenant_requested", 0},
  {Surface::kManagerFallback,
   "settings_estate_tools_manager_fallback",
   "estate_tools_manager_fallback", 0},
  {Surface::kBroadcastSent,
   "settings_estate_tools_broadcast_sent",
   "estate_tools_broadcast_sent", 0},
  {Surface::kRestartCancelRequested,
   "settings_estate_tools_restart_cancel_requested",
   "estate_tools_restart_cancel_requested", 0},
  {Surface::kParcelFallback,
   "settings_estate_tools_parcel_fallback",
   "estate_tools_parcel_fallback", 0},
  {Surface::kReclaimTitle,
   "settings_estate_tools_reclaim_title",
   "estate_tools_reclaim_title", 0},
  {Surface::kReclaimBody,
   "settings_estate_tools_reclaim_body",
   "estate_tools_reclaim_body", 1},
  {Surface::kDeedTitle,
   "settings_estate_tools_deed_title",
   "estate_tools_deed_title", 0},
  {Surface::kDeedBody,
   "settings_estate_tools_deed_body",
   "estate_tools_deed_body", 1},
  {Surface::kRestartTitle,
   "settings_estate_tools_restart_title",
   "estate_tools_restart_title", 0},
  {Surface::kRestartBody,
   "settings_estate_tools_restart_body",
   "estate_tools_restart_body", 0},
  {Surface::kNotConnected,
   "settings_estate_tools_not_connected",
   "estate_tools_not_connected", 0},
  {Surface::kReclaimSent,
   "settings_estate_tools_reclaim_sent",
   "estate_tools_reclaim_sent", 0},
  {Surface::kDeedSent,
   "settings_estate_tools_deed_sent",
   "estate_tools_deed_sent", 0},
  {Surface::kRestartScheduled,
   "settings_estate_tools_restart_scheduled",
   "estate_tools_restart_scheduled", 0},
};

inline const char* reasonKey(Reason r) {
  return r == Reason::kOk ? kOkKey : kInvalidKey;
}
inline const Row* rowFor(Surface s) {
  for (const Row& r : kRows)
    if (r.surface == s) return &r;
  return nullptr;
}
inline bool isKnownKey(const char* key) {
  if (!key) return false;
  for (const Row& r : kRows)
    if (std::strcmp(key, r.key) == 0) return true;
  return false;
}
inline bool catalogueValid() {
  int args = 0;
  for (int i = 0; i < kSurfaceCount; ++i) {
    args += kRows[i].argCount;
    for (int j = i + 1; j < kSurfaceCount; ++j)
      if (std::strcmp(kRows[i].key, kRows[j].key) == 0 ||
          std::strcmp(kRows[i].stableId,
                      kRows[j].stableId) == 0)
        return false;
  }
  return kSurfaceCount == kKeyCount && args == 2;
}
inline std::string trim(const std::string& s) {
  const char* ws = " \t\r\n\f\v";
  const size_t b = s.find_first_not_of(ws);
  if (b == std::string::npos) return "";
  const size_t e = s.find_last_not_of(ws);
  return s.substr(b, e - b + 1);
}
inline bool isBlank(const std::string& s) {
  return trim(s).empty();
}

/* D-C800-2 dialog action: exact names only;
 * unknown never defaults to restart. BUY_PASS
 * keeps its pre-existing keys, not this set. */
inline Action actionFor(const std::string& act) {
  if (act == "RECLAIM") return Action::kReclaim;
  if (act == "DEED") return Action::kDeed;
  if (act == "RESTART") return Action::kRestart;
  return Action::kUnknown;
}
inline Surface titleSurface(Action a) {
  return a == Action::kReclaim
             ? Surface::kReclaimTitle
             : a == Action::kDeed
                   ? Surface::kDeedTitle
                   : Surface::kRestartTitle;
}
inline Surface bodySurface(Action a) {
  return a == Action::kReclaim
             ? Surface::kReclaimBody
             : a == Action::kDeed
                   ? Surface::kDeedBody
                   : Surface::kRestartBody;
}

struct Text {
  std::string text;
  const char* key = nullptr;
  const char* stableId = nullptr;
  bool keyShown = false;
  bool fallbackUsed = false;
  bool shown = false;
  bool valid = false;
  Reason reason = Reason::kInvalid;
};

/* D-C800-3 plain surface: resolved text
 * trimmed; missing locale shows KEY. */
inline Text formatSurface(
    Surface s, const std::string& resolved) {
  Text out;
  const Row* r = rowFor(s);
  if (!r || r->argCount != 0) return out;
  out.key = r->key;
  out.stableId = r->stableId;
  const std::string t = trim(resolved);
  if (t.empty()) {
    out.text = r->key;
    out.keyShown = true;
  } else {
    out.text = t;
  }
  out.shown = true;
  out.valid = true;
  out.reason = Reason::kOk;
  return out;
}

/* D-C800-3 name-or-fallback: non-blank name
 * verbatim; blank/absent resolves the
 * fallback surface (parcel / choose-group /
 * manager), KEY shown if locale missing. */
inline Text nameOrFallback(
    Surface fallback, const std::string& name,
    const std::string& resolvedFallback) {
  if (fallback != Surface::kParcelFallback &&
      fallback != Surface::kChooseGroup &&
      fallback != Surface::kManagerFallback)
    return Text{};
  if (!isBlank(name)) {
    Text out;
    const Row* r = rowFor(fallback);
    out.key = r->key;
    out.stableId = r->stableId;
    out.text = name;
    out.shown = true;
    out.valid = true;
    out.reason = Reason::kOk;
    return out;
  }
  Text out = formatSurface(fallback, resolvedFallback);
  out.fallbackUsed = out.valid;
  return out;
}
inline Text parcelLabel(
    const std::string& parcelName,
    const std::string& resolvedFallback) {
  return nameOrFallback(Surface::kParcelFallback,
                        parcelName, resolvedFallback);
}

/* D-C800-2/3 confirm dialog: title + body
 * from the action's own keys; reclaim/deed
 * body substitutes the resolved parcel
 * label for exactly one %1$s; restart body
 * takes no argument; unknown invalid. */
struct Dialog {
  Text title;
  Text body;
  bool valid = false;
  Reason reason = Reason::kInvalid;
};
inline Dialog dialogFor(
    Action a, const std::string& resolvedTitle,
    const std::string& resolvedBody,
    const std::string& parcelName = "",
    const std::string& resolvedParcelFallback = "") {
  Dialog out;
  if (a == Action::kUnknown) return out;
  out.title = formatSurface(titleSurface(a),
                            resolvedTitle);
  const Surface bs = bodySurface(a);
  const Row* r = rowFor(bs);
  if (r->argCount == 0) {
    out.body = formatSurface(bs, resolvedBody);
  } else {
    Text body;
    body.key = r->key;
    body.stableId = r->stableId;
    const std::string t = trim(resolvedBody);
    if (t.empty()) {
      body.text = r->key;
      body.keyShown = true;
      body.shown = true;
      body.valid = true;
      body.reason = Reason::kOk;
    } else {
      const std::string ph = "%1$s";
      const size_t at = t.find(ph);
      if (at == std::string::npos ||
          t.find(ph, at + ph.size()) !=
              std::string::npos)
        return out;
      const Text label =
          parcelLabel(parcelName,
                      resolvedParcelFallback);
      body.text = t.substr(0, at) + label.text +
                  t.substr(at + ph.size());
      body.fallbackUsed = label.fallbackUsed;
      body.shown = true;
      body.valid = true;
      body.reason = Reason::kOk;
    }
    out.body = body;
  }
  out.valid = out.title.valid && out.body.valid;
  out.reason = out.valid ? Reason::kOk
                         : Reason::kInvalid;
  return out;
}

class Policy {
 public:
  Text textFor(Surface s,
               const std::string& resolved) {
    if (tornDown_) return Text{};
    Text t = formatSurface(s, resolved);
    finish(t.reason);
    return t;
  }
  Text nameFor(Surface fallback,
               const std::string& name,
               const std::string& resolvedFallback) {
    if (tornDown_) return Text{};
    Text t = nameOrFallback(fallback, name,
                            resolvedFallback);
    finish(t.reason);
    return t;
  }
  Dialog dialog(
      Action a, const std::string& resolvedTitle,
      const std::string& resolvedBody,
      const std::string& parcelName = "",
      const std::string& resolvedParcelFallback = "") {
    if (tornDown_) return Dialog{};
    Dialog d = dialogFor(a, resolvedTitle,
                         resolvedBody, parcelName,
                         resolvedParcelFallback);
    finish(d.reason);
    return d;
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
  int64_t invalid() const { return invalid_; }
  bool tornDown() const { return tornDown_; }
  std::string status() const {
    return tornDown_ ? "torn_down" : kStatusKey;
  }
  void teardown() {
    ok_ = invalid_ = 0;
    tornDown_ = true;
  }

 private:
  void finish(Reason r) {
    if (tornDown_) return;
    if (r == Reason::kOk) ++ok_;
    else ++invalid_;
  }
  bool tornDown_ = false;
  int64_t ok_ = 0, invalid_ = 0;
};

inline bool estateToolsOk800() {
  Policy p;
  auto label = p.nameFor(Surface::kParcelFallback,
                         "  ", "Parzelle");
  auto deed = p.dialog(Action::kDeed, "Übertragen?",
                       "„%1$s“ übertragen?", "",
                       "Parzelle");
  auto group = p.nameFor(Surface::kChooseGroup,
                         "Owners", "Gruppe wählen");
  auto bad = p.dialog(actionFor("BOGUS"), "x", "y");
  auto dup = dialogFor(Action::kReclaim, "t",
                       "%1$s %1$s", "Home", "Parcel");
  return kCycle == 800 && kDecisions == 4 &&
         kKeyCount == 16 && kLocaleCount == 11 &&
         catalogueValid() && label.fallbackUsed &&
         label.text == "Parzelle" && deed.valid &&
         deed.body.text == "„Parzelle“ übertragen?" &&
         !group.fallbackUsed &&
         group.text == "Owners" && !bad.valid &&
         !dup.valid && p.ok() == 3 &&
         p.invalid() == 1;
}

}  // namespace linkpoint::estatetools
