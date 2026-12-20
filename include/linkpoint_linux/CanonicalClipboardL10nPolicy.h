/* CanonicalClipboardL10nPolicy — c794.
 * Origin: Android 2b85f794 "i18n(shell):
 * localize canonical badge and clipboard
 * labels" (678987b5..75767650 = 88c/156f
 * exact via PAT compare, mostly CI/merges;
 * Apple f2cbcb26..21f015ba = 1c/4f macOS
 * InventoryView layer, platform).
 * Android exact: AppearancePicker showed
 * a hardcoded English "Canonical" badge
 * iff LayoutPacks.isCanonical(activeLayout
 * .key); DestinationScreens grid-console,
 * GridSplashPanel grid link,
 * NotificationCenterUi web link and
 * ScriptDebugConsoleSheet hardcoded their
 * ClipData labels in English. Five new
 * shell_ keys in all 11 locales (sorted,
 * strings_shell): badge via stringResource,
 * labels via getString in copy handlers;
 * payloads unchanged.
 * Linux gap grep-verified: none of the
 * 5 keys in the tree.
 * Translated to Linux parameters: Qt6
 * desktop, mouse+keyboard, multi-window,
 * Filament Vulkan over base linuxX64/
 * linuxArm64 C ABI; appearance window
 * badge + QClipboard copy actions are
 * shell concerns, KEY + stable-id +
 * payload contract is shared. Qt has no
 * ClipData label, so the resolved label
 * is the copy action's accessible name /
 * mime-owner description, never payload.
 *
 * D-C794-1 catalogue: exactly 5 keys, all
 *   new, 11 locales each, unique, KEY-only,
 *   zero arguments; stable objectNames
 *   canonical_clipboard_* never localize;
 *   one badge surface + four clipboard.
 * D-C794-2 selection: badge shown iff the
 *   active layout is canonical (family /
 *   large-type badges are separate, never
 *   imply canonical); each clipboard
 *   surface maps to exactly its own key,
 *   unknown surface invalid, never a
 *   generic label borrowed across surfaces.
 * D-C794-3 formatting/copy: caller-resolved
 *   label trimmed; missing locale shows
 *   KEY itself, never English; payload is
 *   verbatim data, never localized, never
 *   in the label or announcement; empty /
 *   whitespace payload refused (never
 *   clobber the clipboard with nothing).
 * D-C794-4 consumer: Qt objectName + KEY
 *   only, polite AT-SPI announcement of
 *   the label key, no focus steal, payload
 *   never announced; reasons ok/invalid/
 *   hidden; counters per reason; teardown
 *   clears and refuses.
 * Defects not copied: hardcoded English
 * badge/labels; English masking missing
 * locale; badge on non-canonical layout;
 * cross-surface generic label; localizing
 * payload/objectNames; empty-payload
 * clipboard clobber; payload in a11y text.
 */
#pragma once
#include <cstdint>
#include <cstring>
#include <string>

namespace linkpoint::canonclip {

inline constexpr int kCycle = 794;
inline constexpr int kDecisions = 4;
inline constexpr int kKeyCount = 5;
inline constexpr int kNewKeyCount = 5;
inline constexpr int kLocaleCount = 11;
inline constexpr int kSurfaceCount = 5;
inline constexpr int kClipboardCount = 4;
inline constexpr const char* kStatusObjectName =
    "canonical_clipboard_l10n_status";
inline constexpr const char* kStatusKey =
    "shell.canonical_clipboard.l10n_status";
inline constexpr const char* kOkKey =
    "canonical_clipboard_l10n_ok";
inline constexpr const char* kInvalidKey =
    "canonical_clipboard_l10n_invalid";
inline constexpr const char* kHiddenKey =
    "canonical_clipboard_l10n_hidden";

enum class Surface : int {
  kCanonicalBadge = 0, kGridConsoleLogs = 1,
  kGridLink = 2, kWebLink = 3,
  kScriptDebug = 4
};
enum class Reason : int {
  kOk = 0, kInvalid = 1, kHidden = 2
};

struct Row {
  Surface surface;
  const char* key;
  const char* stableId; /* never localizes */
  bool clipboard;
};
inline constexpr Row kRows[kKeyCount] = {
  {Surface::kCanonicalBadge,
   "shell_appearance_canonical_badge",
   "canonical_clipboard_badge", false},
  {Surface::kGridConsoleLogs,
   "shell_grid_console_logs_clipboard_label",
   "canonical_clipboard_grid_console_logs", true},
  {Surface::kGridLink,
   "shell_grid_splash_link_clipboard_label",
   "canonical_clipboard_grid_link", true},
  {Surface::kWebLink,
   "shell_notification_web_link_clipboard_label",
   "canonical_clipboard_web_link", true},
  {Surface::kScriptDebug,
   "shell_script_debug_clipboard_label",
   "canonical_clipboard_script_debug", true},
};

inline const char* reasonKey(Reason r) {
  switch (r) {
    case Reason::kOk: return kOkKey;
    case Reason::kInvalid: return kInvalidKey;
    case Reason::kHidden: return kHiddenKey;
  }
  return kInvalidKey;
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
  int clip = 0;
  for (int i = 0; i < kKeyCount; ++i) {
    if (kRows[i].clipboard) ++clip;
    for (int j = i + 1; j < kKeyCount; ++j)
      if (std::strcmp(kRows[i].key, kRows[j].key) == 0 ||
          std::strcmp(kRows[i].stableId,
                      kRows[j].stableId) == 0)
        return false;
  }
  return kNewKeyCount == kKeyCount &&
         clip == kClipboardCount &&
         !kRows[0].clipboard;
}
inline std::string trim(const std::string& s) {
  const char* ws = " \t\r\n\f\v";
  const size_t b = s.find_first_not_of(ws);
  if (b == std::string::npos) return "";
  const size_t e = s.find_last_not_of(ws);
  return s.substr(b, e - b + 1);
}

/* D-C794-2 selection. */
inline bool badgeShown(bool layoutCanonical) {
  return layoutCanonical;
}

struct Label {
  std::string text;
  const char* key = nullptr;
  const char* stableId = nullptr;
  bool keyShown = false;
  bool shown = false;
  bool valid = false;
  Reason reason = Reason::kInvalid;
};

/* D-C794-3 label resolution (badge + clipboard). */
inline Label formatLabel(
    Surface s, const std::string& resolved) {
  Label out;
  const Row* r = rowFor(s);
  if (!r) return out;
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

struct CopyPlan {
  Label label;
  std::string payload; /* verbatim, never announced */
  bool copy = false;
  bool valid = false;
  Reason reason = Reason::kInvalid;
};

class Policy {
 public:
  Label badgeFor(bool layoutCanonical,
                 const std::string& resolved) {
    if (tornDown_) { Label l; return l; }
    if (!badgeShown(layoutCanonical)) {
      Label l;
      const Row* r = rowFor(Surface::kCanonicalBadge);
      l.key = r->key;
      l.stableId = r->stableId;
      l.valid = true;
      l.reason = Reason::kHidden;
      finish(l.reason);
      return l;
    }
    Label l = formatLabel(Surface::kCanonicalBadge,
                          resolved);
    finish(l.reason);
    return l;
  }
  CopyPlan copyFor(Surface s,
                   const std::string& resolvedLabel,
                   const std::string& payload) {
    CopyPlan p;
    if (tornDown_) return p;
    const Row* r = rowFor(s);
    if (!r || !r->clipboard ||
        trim(payload).empty()) {
      finish(Reason::kInvalid);
      return p;
    }
    p.label = formatLabel(s, resolvedLabel);
    p.payload = payload;
    p.copy = true;
    p.valid = true;
    p.reason = Reason::kOk;
    finish(p.reason);
    return p;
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
  int64_t hidden() const { return hidden_; }
  bool tornDown() const { return tornDown_; }
  std::string status() const {
    return tornDown_ ? "torn_down" : kStatusKey;
  }
  void teardown() {
    ok_ = invalid_ = hidden_ = 0;
    tornDown_ = true;
  }

 private:
  void finish(Reason r) {
    if (tornDown_) return;
    if (r == Reason::kOk) ++ok_;
    else if (r == Reason::kInvalid) ++invalid_;
    else ++hidden_;
  }
  bool tornDown_ = false;
  int64_t ok_ = 0, invalid_ = 0, hidden_ = 0;
};

inline bool canonClipOk794() {
  Policy p;
  auto badge = p.badgeFor(true, " Kanonisch ");
  auto hidden = p.badgeFor(false, "Kanonisch");
  auto copy = p.copyFor(Surface::kWebLink, " ",
                        "https://example.invalid/x");
  auto empty = p.copyFor(Surface::kGridLink,
                         "Grid-Link", "  ");
  return kCycle == 794 && kDecisions == 4 &&
         kKeyCount == 5 && kLocaleCount == 11 &&
         catalogueValid() &&
         badge.shown && badge.text == "Kanonisch" &&
         !hidden.shown &&
         hidden.reason == Reason::kHidden &&
         copy.copy && copy.label.keyShown &&
         copy.label.text ==
             "shell_notification_web_link_clipboard_label" &&
         copy.payload ==
             "https://example.invalid/x" &&
         !empty.copy && p.ok() == 2 &&
         p.hidden() == 1 && p.invalid() == 1;
}

}  // namespace linkpoint::canonclip
