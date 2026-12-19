/* PrimFlagL10nPolicy — c792.
 * Origin: Android c95240b4 "i18n(build):
 * localize prim flag toggle labels"
 * (2a53c48f..c95240b4, 6c/26f exact via
 * PAT compare; newest genuine bounded
 * delta — earlier software-GLES swapchain
 * / lit-PBR gate / terrain material
 * ownership commits queued; Apple
 * a1bd2816..3e6de836 = 3c/11f, D-pad
 * mirror of c791 + PoseRigged test fix +
 * intercardinal compass l10n queued).
 * Android exact: BuildStudioSheet prim
 * flags section hardcoded English labels
 * "Physical"/"Phantom"/"Temporary"/
 * "Shadows" on FlagToggle rows; they now
 * use stringResource keys
 * world_build_studio_flag_physical /
 * _phantom / _temporary / _shadows in
 * all 11 locales (sorted). checked stays
 * extendedFields.physics / .phantom /
 * .temporary / .castShadows, enabled
 * stays isConnected, testTags stay
 * build_flag_physical / _phantom /
 * _temporary / _shadows — only the label
 * source changed. (The Locked flag key
 * world_build_studio_flag_locked predates
 * this commit and is not claimed here.)
 * Linux gap grep-verified: none of the
 * four keys and no build_flag_* binding
 * anywhere in the tree.
 * Translated to Linux parameters: Qt6
 * desktop, mouse+keyboard, multi-window,
 * Filament Vulkan over base linuxX64/
 * linuxArm64 C ABI; QCheckBox/QSwitch
 * text + AT-SPI accessibleName are shell
 * concerns, the KEY + stable-id contract
 * is shared. Desktop build floater rows
 * bind the same four flags.
 *
 * D-C792-1 catalogue: exactly 4 keys, all
 *   new in this commit, 11 locales each,
 *   unique; KEY-only (no English Physical/
 *   Phantom/Temporary/Shadows literal in
 *   the shell). Stable ids never localize:
 *   build_flag_physical / _phantom /
 *   _temporary / _shadows (objectNames),
 *   field names physics / phantom /
 *   temporary / castShadows, section order
 *   Physical, Phantom, Temporary, Shadows.
 * D-C792-2 label: caller-resolved text,
 *   trimmed; empty/whitespace resolution
 *   (missing locale) shows the KEY itself,
 *   never silently English; an out-of-
 *   range flag is invalid, never an empty
 *   toggle row.
 * D-C792-3 toggle surface: plan =
 *   {label, stable objectName, field,
 *   checked passthrough, enabled =
 *   connected}. A toggle attempt flips
 *   only while connected; disconnected
 *   attempts never flip and never emit a
 *   change (state returned unchanged);
 *   checked state is never derived from
 *   the label or locale.
 * D-C792-4 consumer: Qt objectName + KEY
 *   only, reason ok/invalid/disconnected;
 *   polite AT-SPI, no focus steal, arrow-
 *   key row navigation; counters per
 *   reason; teardown clears counters and
 *   refuses until re-created.
 * Defects not copied: hardcoded English
 * flag labels; localizing testTags/
 * objectNames/field names; English
 * fallback masking a missing locale;
 * toggling while disconnected; deriving
 * checked state from label text; claiming
 * the pre-existing Locked key as new.
 */
#pragma once
#include <cstdint>
#include <cstring>
#include <string>

namespace linkpoint::primflag {

inline constexpr int kCycle = 792;
inline constexpr int kDecisions = 4;
inline constexpr int kKeyCount = 4;
inline constexpr int kNewKeyCount = 4;
inline constexpr int kLocaleCount = 11;
inline constexpr int kSurfaceCount = 1;
inline constexpr const char* kPhysicalKey =
    "world_build_studio_flag_physical";
inline constexpr const char* kPhantomKey =
    "world_build_studio_flag_phantom";
inline constexpr const char* kTemporaryKey =
    "world_build_studio_flag_temporary";
inline constexpr const char* kShadowsKey =
    "world_build_studio_flag_shadows";
inline constexpr const char* kStatusObjectName =
    "prim_flag_l10n_status";
inline constexpr const char* kStatusKey =
    "shell.build.prim_flag_l10n_status";
inline constexpr const char* kOkKey =
    "prim_flag_l10n_ok";
inline constexpr const char* kInvalidKey =
    "prim_flag_l10n_invalid";
inline constexpr const char* kDisconnectedKey =
    "prim_flag_l10n_disconnected";

enum class Flag : int {
  kPhysical = 0, kPhantom = 1,
  kTemporary = 2, kShadows = 3
};
enum class Reason : int {
  kOk = 0, kInvalid = 1, kDisconnected = 2
};

struct Row {
  Flag flag;
  const char* key;
  const char* stableId; /* never localizes */
  const char* field;    /* never localizes */
};
inline constexpr Row kRows[kKeyCount] = {
  {Flag::kPhysical, kPhysicalKey,
   "build_flag_physical", "physics"},
  {Flag::kPhantom, kPhantomKey,
   "build_flag_phantom", "phantom"},
  {Flag::kTemporary, kTemporaryKey,
   "build_flag_temporary", "temporary"},
  {Flag::kShadows, kShadowsKey,
   "build_flag_shadows", "castShadows"},
};

inline const char* reasonKey(Reason r) {
  switch (r) {
    case Reason::kOk: return kOkKey;
    case Reason::kInvalid: return kInvalidKey;
    case Reason::kDisconnected:
      return kDisconnectedKey;
  }
  return kInvalidKey;
}
inline bool flagValid(Flag f) {
  return f == Flag::kPhysical ||
         f == Flag::kPhantom ||
         f == Flag::kTemporary ||
         f == Flag::kShadows;
}
inline const Row* rowFor(Flag f) {
  if (!flagValid(f)) return nullptr;
  for (const Row& r : kRows)
    if (r.flag == f) return &r;
  return nullptr;
}
inline bool isKnownKey(const char* key) {
  if (!key) return false;
  for (const Row& r : kRows)
    if (std::strcmp(key, r.key) == 0) return true;
  return false;
}
inline bool catalogueValid() {
  for (int i = 0; i < kKeyCount; ++i)
    for (int j = i + 1; j < kKeyCount; ++j)
      if (std::strcmp(kRows[i].key, kRows[j].key) == 0 ||
          std::strcmp(kRows[i].stableId,
                      kRows[j].stableId) == 0 ||
          std::strcmp(kRows[i].field,
                      kRows[j].field) == 0)
        return false;
  return kNewKeyCount == kKeyCount &&
         std::strcmp(kRows[0].field, "physics") == 0 &&
         std::strcmp(kRows[3].field,
                     "castShadows") == 0;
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
  const char* key = nullptr;
  bool keyShown = false; /* locale missing */
  bool valid = false;
};

/* D-C792-2. */
inline Label resolveLabel(Flag f,
                          const std::string& resolved) {
  Label out;
  const Row* r = rowFor(f);
  if (!r) return out;
  out.valid = true;
  out.key = r->key;
  const std::string t = trim(resolved);
  if (!t.empty()) { out.text = t; return out; }
  out.text = r->key;
  out.keyShown = true;
  return out;
}

/* D-C792-3 toggle surface. */
struct TogglePlan {
  Label label;
  std::string objectName; /* stable, unlocalized */
  std::string field;      /* stable, unlocalized */
  bool checked = false;
  bool enabled = false;   /* == connected */
  bool valid = false;
};
inline TogglePlan togglePlan(
    Flag f, const std::string& resolved,
    bool checked, bool connected) {
  TogglePlan out;
  const Row* r = rowFor(f);
  if (!r) return out;
  out.label = resolveLabel(f, resolved);
  out.objectName = r->stableId;
  out.field = r->field;
  out.checked = checked;
  out.enabled = connected;
  out.valid = out.label.valid;
  return out;
}

struct ToggleResult {
  bool flipped = false;
  bool emitChange = false;
  bool checked = false; /* unchanged unless flipped */
  Reason reason = Reason::kInvalid;
};
inline ToggleResult attemptToggle(Flag f, bool checked,
                                  bool connected) {
  ToggleResult out;
  out.checked = checked;
  if (!flagValid(f)) return out;
  if (!connected) {
    out.reason = Reason::kDisconnected;
    return out;
  }
  out.flipped = true;
  out.emitChange = true;
  out.checked = !checked;
  out.reason = Reason::kOk;
  return out;
}

class Policy {
 public:
  Label labelFor(Flag f,
                 const std::string& resolved) {
    if (tornDown_) { Label l; return l; }
    Label l = resolveLabel(f, resolved);
    finish(l.valid ? Reason::kOk : Reason::kInvalid);
    return l;
  }
  ToggleResult toggleFor(Flag f, bool checked,
                         bool connected) {
    if (tornDown_) {
      ToggleResult t; t.checked = checked; return t;
    }
    ToggleResult t = attemptToggle(f, checked, connected);
    finish(t.reason);
    return t;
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
  int64_t disconnected() const { return disconnected_; }
  bool tornDown() const { return tornDown_; }
  std::string status() const {
    return tornDown_ ? "torn_down" : kStatusKey;
  }
  void teardown() {
    ok_ = invalid_ = disconnected_ = 0;
    tornDown_ = true;
  }

 private:
  void finish(Reason r) {
    if (tornDown_) return;
    if (r == Reason::kOk) ++ok_;
    else if (r == Reason::kInvalid) ++invalid_;
    else ++disconnected_;
  }
  bool tornDown_ = false;
  int64_t ok_ = 0, invalid_ = 0, disconnected_ = 0;
};

inline bool primFlagOk792() {
  Policy p;
  auto phys = togglePlan(Flag::kPhysical, "Physisch",
                         true, true);
  auto phan = togglePlan(Flag::kPhantom, "  ",
                         false, false);
  auto flip = p.toggleFor(Flag::kShadows, false, true);
  auto off = attemptToggle(Flag::kTemporary, true, false);
  return kCycle == 792 && kDecisions == 4 &&
         kKeyCount == 4 && kNewKeyCount == 4 &&
         kLocaleCount == 11 && catalogueValid() &&
         phys.valid && phys.checked && phys.enabled &&
         phys.objectName == "build_flag_physical" &&
         phys.field == "physics" &&
         phys.label.text == "Physisch" &&
         phan.valid && !phan.enabled &&
         phan.label.keyShown &&
         phan.label.text == std::string(kPhantomKey) &&
         flip.flipped && flip.emitChange &&
         flip.checked &&
         !off.flipped && !off.emitChange &&
         off.checked &&
         off.reason == Reason::kDisconnected &&
         p.ok() == 1;
}

}  // namespace linkpoint::primflag
