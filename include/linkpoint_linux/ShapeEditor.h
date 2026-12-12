/* Mirror cycle 486 (Linux): Android PR #223 merge
 * 47ac9a4cd8fc40869419410c1b33a12edc70d389 (head
 * 0b3f86ed, base 8741f096, 6f +286/-57) identified
 * first: localized-string restore + coverage ratchet
 * — already-mirrored territory on Linux (c457
 * LocalizationCatalog + c458 call sites; no new
 * protocol/surface semantics), so per brief this leg
 * fell through to PR #192 merge
 * 48c5234575c85df9d58439e7ae7fe68b035681f6 (head
 * d1c79096, base 16132805, 14f +2301/-13): LLWearable
 * v22 shape persistence + categorized visual params
 * + Body Shape editor logic. Read exact via PAT
 * gh.py (pulls/223, pulls/192, pulls/192/files,
 * GH_LIMIT large). Credits: c479 SsaShapeSave (PR
 * #304 codec/route/two-step — NOT duplicated here),
 * c456 RlvaEngine, c422 COF sync, c457/c458
 * localization, c476 wearable link fetch. This chunk
 * is the #192 residual c479 did not carry:
 * categorized slider contract, editor decision
 * logic, RLVa shape gating, UDP-fallback plan,
 * ShapeSaveResult. Qt-free exact contract; Qt
 * wiring pending (no appearance surface in src/).
 *
 * D-C486-1 CATEGORIZED SLIDERS: ShapeSliderSpec
 *   gains wearableParamId (default = id, the
 *   avatar_lad.xml parameter id persisted in the
 *   v22 asset), valueMin/valueMax (lad float range,
 *   defaults 0/1) populated from the parsed wire
 *   params by id (missing wire param -> 0/1).
 *   SLIDER_CATEGORIES aliases SHAPE_CATEGORIES;
 *   EDITABLE_SLIDERS is the wearable="shape" set
 *   (>=80 specs; code comment says 83 — the PR body
 *   claim of 70 sliders / 11 categories is WRONG,
 *   defect (a): tests pin 9 categories Body, Torso,
 *   Legs, Head, Eyes, Ears, Nose, Mouth, Chin, in
 *   that order, each non-empty). Unique id and
 *   unique paramIndex; paramIndex in
 *   [0, STANDARD_PARAM_COUNT); valueMax > valueMin
 *   for every spec. IDX_EGG_HEAD = 102 (id 646).
 *   slidersForCategory filters by exact category
 *   string (unknown -> empty).
 * D-C486-2 FLOAT CONVERSION: normalizedToWearable
 *   Float clamps normalized to [0,1] then
 *   valueMin + n*(valueMax-valueMin) (negative
 *   ranges preserved, e.g. head params below 0).
 *   wearableFloatToNormalized returns
 *   defaultNormalized when span <= 0 or value is
 *   non-finite, else clamps (v-min)/span to [0,1].
 *   Round-trip read/write slider byte within 0.01,
 *   float round-trip within 0.005 (Android test
 *   tolerances). Unedited/unknown v22 parameters
 *   (e.g. 9999, 12345) survive an edit untouched
 *   (codec itself is c479, credited).
 * D-C486-3 EDITOR LOGIC (BodyShapeEditorLogic):
 *   hasUnsavedChanges compares ONLY editable-slider
 *   paramIndex bytes (unsigned), out-of-range index
 *   reads -1 on either side (short arrays differ
 *   from present bytes). canSaveInPlace = dirty &&
 *   canModify && !saving. shouldHighlightSaveAs =
 *   !canModify || !dirty (defect (b): the screen
 *   itself uses highlightSaveAs = !canModifyShape
 *   only — logic/screen divergence recorded, Linux
 *   follows the pure logic + notes it).
 *   defaultSaveAsName: trim; blank -> "Custom
 *   Shape"; else first 56 chars + " Copy" (61 max).
 *   sanitizeSaveAsName: trim, take 63, blank ->
 *   null. shouldPromptOnTabSwitch = leaving the
 *   shape tab to a different tab while dirty.
 *   PendingShapeLeaveAction = SwitchTab(target) |
 *   ResetNeutral; after a successful save the
 *   pending action completes, on Blocked/NotMod/
 *   Error a pending tab switch is cancelled.
 *   categoryLabelRes maps the 9 categories to
 *   string keys; unknown falls back to Body
 *   (defect (c): silent mislabel — Linux returns
 *   no key for unknown instead).
 * D-C486-4 SAVE GATING + RESULT: ShapeSaveResult =
 *   Success(item, assetId, usedUdpFallback=false) |
 *   BlockedByRlva(reason) | NotModifiable(reason) |
 *   Error(reason). RLVa gate runs FIRST in both
 *   save paths: blocked unless canModifyOutfit()
 *   && canAddOutfit("shape") &&
 *   canRemoveOutfit("shape") (c456 engine credited;
 *   defect (d): Save-As arguably needs add/remove
 *   only, but Android applies the same triple gate
 *   — recorded, mirrored as-is). canModifyWornShape
 *   = worn shape item exists && owner-mask modify
 *   bit. No worn item -> Error "No worn shape found
 *   to update. Use Save As to create a new shape.";
 *   no-modify -> NotModifiable "The currently worn
 *   shape is no-modify. Use Save As to create an
 *   editable copy." Save-As: name trim/blank ->
 *   "Custom Shape", cap 63; description cap 127;
 *   missing Body Parts folder -> Error "Body Parts
 *   inventory folder is not available yet."; then
 *   create AT_BODYPART item, upload, equip via
 *   transmitWornWearables, COF link replace
 *   (syncCofAddItems, c422), syncAppearanceToGrid.
 *   Errors also emit a notice. wornShapeItem falls
 *   back to a synthetic item in Body Parts/root/
 *   NULL folder when inventory lookup misses
 *   (defect (e): synthetic item can mask a missing
 *   inventory entry — Linux flags it).
 * D-C486-5 UPLOAD ROUTES: Caps.WANTED gains
 *   "UpdateAgentInventory". Preferred: two-step cap
 *   (POST {item_id} -> uploader URL -> POST raw v22
 *   payload -> new_asset; malformed step-1 ->
 *   IOException "Malformed UpdateAgentInventory
 *   response."; error.message surfaced; missing
 *   new_asset falls back to old assetId, then a
 *   random UUID — defect (f): fabricated asset id
 *   on success path, recorded not copied: Linux
 *   treats missing new_asset as Error). Fallback
 *   when cap absent: legacy UDP AssetUploadRequest
 *   (Low 333) + AssetUploadComplete (Low 334) +
 *   UpdateInventoryItem (Low 266); waiter queue is
 *   FIFO ConcurrentLinkedQueue, reply assetId NULL
 *   -> transaction id (defect (g): same fabrication
 *   class; also FIFO matching can misassign under
 *   concurrent uploads — Linux keys by transaction
 *   id). Not connected -> IOException "Not connected
 *   to simulator." fetchWornShapeAsset: disk cache
 *   key "wearable_<assetId>", else ViewerAsset cap
 *   + bodypart_id query; missing cap/asset -> null,
 *   and save then starts from a fresh default asset
 *   (defect (h): fetch failure silently discards
 *   unedited params/permissions — c479 recorded the
 *   same class; Linux requires explicit confirm).
 * D-C486-6 LINUX TRANSLATION: resizable desktop,
 *   keyboard-first — appearance QDockWidget with
 *   QTabWidget (shape tab index stable), category
 *   QListWidget/QToolButton row with per-category
 *   counts, QSlider+QDoubleSpinBox pairs (spinbox
 *   shows lad float, slider normalized), search
 *   filter across categories, Ctrl+S save-in-place,
 *   Ctrl+Shift+S Save As, unsaved badge in dock
 *   title + window modified dot, QMessageBox
 *   unsaved-changes guard on tab switch/reset/
 *   dock close, AT-SPI names from the same string
 *   keys (c457 catalogue), XDG config for last
 *   category/search. No touch chips, no single-
 *   window assumption; multi-window docks share
 *   one editor state object. Qt6 absent here —
 *   contract only, wiring is standing catch-up.
 * Defects-not-to-copy: (a) PR-body 70/11 vs test
 *   83/9; (b) highlightSaveAs divergence; (c)
 *   unknown category -> Body label; (d) triple RLVa
 *   gate on Save-As; (e) synthetic worn item; (f)
 *   fabricated new_asset UUID; (g) FIFO upload
 *   matching + tx-id asset fallback; (h) fetch-
 *   failure fresh-asset overwrite. Base untouched
 *   (U-67; C ABI export still base-side owed). */
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace linkpoint::shapeeditor {

inline constexpr int kPr223Files = 6;
inline constexpr int kPr223Additions = 286;
inline constexpr int kPr223Deletions = 57;
inline constexpr int kPrFiles = 14;
inline constexpr int kPrAdditions = 2301;
inline constexpr int kPrDeletions = 13;
inline constexpr int kCategoryCount = 9;
inline constexpr int kMinSliderCount = 80;
inline constexpr int kClaimedSliderCount = 83;
inline constexpr int kIdxEggHead = 102;
inline constexpr int kEggHeadParamId = 646;
inline constexpr int kNameCap = 63;
inline constexpr int kDefaultNameStemCap = 56;
inline constexpr int kDescriptionCap = 127;
inline constexpr int kMsgUpdateInventoryItem = 266;
inline constexpr int kMsgAssetUploadRequest = 333;
inline constexpr int kMsgAssetUploadComplete = 334;
inline constexpr int kStringCount = 34;

inline const std::vector<std::string_view>& categories() {
  static const std::vector<std::string_view> c = {
      "Body", "Torso", "Legs", "Head", "Eyes",
      "Ears", "Nose", "Mouth", "Chin"};
  return c;
}
inline bool isCategory(std::string_view c) {
  const auto& v = categories();
  return std::find(v.begin(), v.end(), c) != v.end();
}
/* D-C486-3(c): unknown category yields NO key on
 * Linux (Android silently falls back to Body). */
inline std::optional<std::string_view> categoryLabelKey(
    std::string_view c) {
  if (c == "Body") return "settings_outfits_appearance_shape_cat_body";
  if (c == "Torso") return "settings_outfits_appearance_shape_cat_torso";
  if (c == "Legs") return "settings_outfits_appearance_shape_cat_legs";
  if (c == "Head") return "settings_outfits_appearance_shape_cat_head";
  if (c == "Eyes") return "settings_outfits_appearance_shape_cat_eyes";
  if (c == "Ears") return "settings_outfits_appearance_shape_cat_ears";
  if (c == "Nose") return "settings_outfits_appearance_shape_cat_nose";
  if (c == "Mouth") return "settings_outfits_appearance_shape_cat_mouth";
  if (c == "Chin") return "settings_outfits_appearance_shape_cat_chin";
  return std::nullopt;
}

struct SliderSpec {
  int id = 0;
  int paramIndex = 0;
  std::string_view category;
  double defaultNormalized = 0.0;
  int wearableParamId = -1; /* -1 => default = id */
  double valueMin = 0.0;
  double valueMax = 1.0;
  int effectiveWearableParamId() const {
    return wearableParamId >= 0 ? wearableParamId : id;
  }
};
inline bool specValid(const SliderSpec& s, int standardParamCount) {
  return s.paramIndex >= 0 && s.paramIndex < standardParamCount &&
         s.valueMax > s.valueMin && isCategory(s.category);
}
inline std::vector<SliderSpec> slidersForCategory(
    const std::vector<SliderSpec>& all, std::string_view cat) {
  std::vector<SliderSpec> out;
  for (const auto& s : all)
    if (s.category == cat) out.push_back(s);
  return out;
}
inline double normalizedToWearableFloat(const SliderSpec& s,
                                        double normalized) {
  const double n = std::clamp(normalized, 0.0, 1.0);
  return s.valueMin + n * (s.valueMax - s.valueMin);
}
inline double wearableFloatToNormalized(const SliderSpec& s,
                                        double value) {
  const double span = s.valueMax - s.valueMin;
  if (span <= 0.0 || !std::isfinite(value))
    return s.defaultNormalized;
  return std::clamp((value - s.valueMin) / span, 0.0, 1.0);
}

/* D-C486-3 editor logic */
inline bool hasUnsavedChanges(const std::vector<SliderSpec>& specs,
                              const std::vector<uint8_t>& current,
                              const std::vector<uint8_t>& baseline) {
  for (const auto& spec : specs) {
    const int idx = spec.paramIndex;
    const int cur = (idx >= 0 && idx < (int)current.size())
                        ? (int)current[(size_t)idx] : -1;
    const int base = (idx >= 0 && idx < (int)baseline.size())
                         ? (int)baseline[(size_t)idx] : -1;
    if (cur != base) return true;
  }
  return false;
}
inline bool canSaveInPlace(bool dirty, bool canModify, bool saving) {
  return dirty && canModify && !saving;
}
inline bool shouldHighlightSaveAs(bool canModify, bool dirty) {
  return !canModify || !dirty;
}
inline std::string trim(std::string_view s) {
  size_t b = 0, e = s.size();
  while (b < e && (s[b] == ' ' || s[b] == '\t' || s[b] == '\n' ||
                   s[b] == '\r')) ++b;
  while (e > b && (s[e - 1] == ' ' || s[e - 1] == '\t' ||
                   s[e - 1] == '\n' || s[e - 1] == '\r')) --e;
  return std::string(s.substr(b, e - b));
}
inline std::string defaultSaveAsName(
    const std::optional<std::string>& currentShapeName) {
  const std::string clean =
      currentShapeName ? trim(*currentShapeName) : "";
  if (clean.empty()) return "Custom Shape";
  return clean.substr(0, kDefaultNameStemCap) + " Copy";
}
inline std::optional<std::string> sanitizeSaveAsName(
    std::string_view raw) {
  std::string t = trim(raw).substr(0, kNameCap);
  if (t.empty()) return std::nullopt;
  return t;
}
inline std::string sanitizeSaveAsNameOrDefault(std::string_view raw) {
  auto s = sanitizeSaveAsName(raw);
  return s ? *s : std::string("Custom Shape");
}
inline std::string sanitizeDescription(std::string_view raw) {
  return trim(raw).substr(0, kDescriptionCap);
}
inline bool shouldPromptOnTabSwitch(int currentTab, int targetTab,
                                    int bodyShapeTabIndex,
                                    bool dirty) {
  return currentTab == bodyShapeTabIndex &&
         targetTab != bodyShapeTabIndex && dirty;
}
enum class PendingLeaveKind { None, SwitchTab, ResetNeutral };
struct PendingLeave {
  PendingLeaveKind kind = PendingLeaveKind::None;
  int targetTab = -1;
};
/* After save: success completes the pending action;
 * any failure cancels a pending tab switch. */
inline bool pendingCompletes(bool saveSuccess,
                             const PendingLeave& p) {
  return saveSuccess && p.kind != PendingLeaveKind::None;
}
inline bool pendingCancels(bool saveSuccess,
                           const PendingLeave& p) {
  return !saveSuccess && p.kind == PendingLeaveKind::SwitchTab;
}

/* D-C486-4 gating + result */
enum class ShapeSaveKind { Success, BlockedByRlva, NotModifiable,
                           Error };
struct ShapeSaveResult {
  ShapeSaveKind kind = ShapeSaveKind::Error;
  bool usedUdpFallback = false;
  std::string reason;
};
inline bool rlvaShapeBlocked(bool canModifyOutfit, bool canAddShape,
                             bool canRemoveShape) {
  return !(canModifyOutfit && canAddShape && canRemoveShape);
}
inline ShapeSaveResult gateSave(bool rlvaBlocked, bool hasWornItem,
                                bool canModify) {
  if (rlvaBlocked)
    return {ShapeSaveKind::BlockedByRlva, false, "rlva"};
  if (!hasWornItem)
    return {ShapeSaveKind::Error, false,
            "No worn shape found to update. Use Save As to "
            "create a new shape."};
  if (!canModify)
    return {ShapeSaveKind::NotModifiable, false,
            "The currently worn shape is no-modify. Use Save "
            "As to create an editable copy."};
  return {ShapeSaveKind::Success, false, ""};
}
inline ShapeSaveResult gateSaveAs(bool rlvaBlocked,
                                  bool hasBodyPartsFolder) {
  if (rlvaBlocked)
    return {ShapeSaveKind::BlockedByRlva, false, "rlva"};
  if (!hasBodyPartsFolder)
    return {ShapeSaveKind::Error, false,
            "Body Parts inventory folder is not available yet."};
  return {ShapeSaveKind::Success, false, ""};
}

/* D-C486-5 upload route plan */
enum class UploadRoute { UpdateAgentInventoryCap, UdpFallback,
                         NotConnected };
inline UploadRoute uploadRoute(bool capPresent, bool connected) {
  if (capPresent) return UploadRoute::UpdateAgentInventoryCap;
  if (connected) return UploadRoute::UdpFallback;
  return UploadRoute::NotConnected;
}
/* Linux hardening vs defects (f)/(g): a missing or
 * NULL new asset id is an Error, never fabricated. */
inline bool acceptNewAssetId(bool present, bool isNullUuid) {
  return present && !isNullUuid;
}
inline std::string wearableCacheKey(std::string_view assetId) {
  return "wearable_" + std::string(assetId);
}
inline std::string viewerAssetUrl(std::string_view cap,
                                  std::string_view assetId) {
  const char sep = cap.find('?') != std::string_view::npos ? '&' : '?';
  return std::string(cap) + sep + "bodypart_id=" +
         std::string(assetId);
}

/* D-C486-6 desktop plan gate */
inline bool planOk(int windows, bool dock, bool keyboardSave,
                   bool atSpi, bool xdgState) {
  return windows >= 1 && dock && keyboardSave && atSpi && xdgState;
}

}  // namespace linkpoint::shapeeditor
