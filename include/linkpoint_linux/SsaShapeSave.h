/* SsaShapeSave.h — mirror cycle 479 (Linux leg).
 *
 * Target: Android PR #304 "Save edited shapes to SSA grids with
 * live bake status", merge 259a70ea1466eed53c544404cff69161e2b1552f,
 * head dc38899c20593a86b4a53e5bf895e987f9978be3, base
 * f79265aa50d43e96a544b273f21cc10ed704e0c0, 11 files +1831/-81,
 * read exact via PAT gh.py (GET pulls/304 + files, GH_LIMIT large,
 * uppercase). Android HEAD at cycle start 5bdff57c; semantics are
 * the PR #304 diff/HEAD form.
 *
 * Android semantics (exact): Caps.WANTED gains
 * "UpdateAgentInventory" immediately after "NewFileAgentInventory".
 * AppearanceSyncState = Idle / Uploading("Uploading Shape
 * wearable…") / Baking("Requesting grid bake…") /
 * Succeeded("Appearance synced to grid") / Failed(message,
 * requiresSaveAsNew=false, retryable=true); isActive = Uploading
 * or Baking. ViewerSession.appearanceSyncState StateFlow, reset
 * Idle on connect/logout cleanup; clearAppearanceSyncStatus only
 * when not active. Disconnected saveAndSyncShape /
 * syncAvatarAppearance / syncAppearanceToGrid / rebakeAvatarTextures
 * emit Failed("Not connected to a grid.", retryable) instead of
 * throwing. Legacy bake job: Baking -> Succeeded("Appearance
 * synced to grid") / Failed(msg ?: "Appearance bake failed.");
 * cancellation rethrown. AppearanceBakeCoordinator.onBakeState:
 * Baking before SSA loop, Succeeded("Appearance baked on grid"),
 * Failed retryable on exhausted IO (msg ?: "Grid bake request
 * failed. Please try again."), exhausted/non-retryable HTTP
 * ("Grid bake request failed (HTTP <s>). Please try again."),
 * exhausted mismatch (errorText ?: same generic).
 *
 * WearableAssetParser now preserves version (regex on line 0,
 * default 22), permissions and sale_info blocks.
 * WearableAssetSerializer.serializeShape: LLWearable version
 * <existing|22>, name (arg > existing > "My Shape", CR/LF->space,
 * trim, take 63), blank line, permissions block (existing, else
 * default masks base/owner 7fffffff, group/everyone 00000000,
 * next_owner 00082000, creator/owner ids, last_owner/group NULL),
 * sale_info (existing, else sale_type not / sale_price 10),
 * "type 0" (SHAPE), parameters = existing merged with
 * VisualParams.EDITABLE_SLIDERS readSlider values (sliders win),
 * sorted by id, "%.4f" Locale.US; textures = existing sorted.
 *
 * saveAndSyncShape(visualParams, saveAsNew, newShapeName):
 * local preview applied first (version/cof/hover preserved,
 * defaults 1/1/ZERO). No UpdateAvatarAppearance cap -> legacy:
 * Baking("Syncing body shape to grid…"), AgentSetAppearance
 * (serial++, computeAvatarSize, cached TE), Succeeded("Synced
 * body shape to grid"). SSA: worn Shape resolved worn-item first
 * (resolveItem), else COF entry resolving to SHAPE; canModify =
 * PERM_MODIFY (0x4000) on owner mask. !saveAsNew + item +
 * !canModify -> Failed("Worn Shape is no-modify. Use Save as New
 * Shape to create an editable copy.", requiresSaveAsNew=true,
 * retryable=false), never overwritten. Existing asset fetched
 * via ViewerAsset ?bodypart_id= (clothing_id otherwise, & if cap
 * already has ?), 15 s, failure -> null. Name = item > worn >
 * asset > "My Shape"; saveAsNew name = trimmed arg ?: "<base>
 * (Edited)", take 63. Creator = agent if saveAsNew else item
 * creator ?: agent; owner = agent. In-place iff !saveAsNew +
 * itemId + UpdateAgentInventory cap: Uploading("Uploading Shape
 * wearable…"), two-step cap POST {item_id} LLSD (30 s) ->
 * uploader URL (error chain error.message > message > state >
 * "Shape upload denied by region.") -> POST payload octet-stream
 * (45 s), state must be "complete" if present, new_asset ?:
 * asset_id adopted into inventory item + worn Shape (matching
 * itemId or index 0). Else NewFileAgentInventory create:
 * Uploading("Saving new Shape wearable…" if saveAsNew), quote
 * bodypart/wearable codes 13/18, folder type 13, description
 * "Edited in Linkpoint Body Shape Studio", expectedCost 0; new
 * item flags=SHAPE code 0, masks 0x7fffffff; worn Shape replaced,
 * transmitWornWearables, COF syncAddItems(replaced={old},
 * requestBake=false). Missing caps -> IOException ("This region
 * does not advertise NewFileAgentInventory to save a new Shape."
 * / "...UpdateAgentInventory or NewFileAgentInventory.").
 * Then Baking, await requestServerSideBake: success ->
 * Succeeded(saveAsNew ? "Saved \"<name>\" and baked on grid" :
 * "Saved and synced Shape to grid"); failure -> Failed("Shape
 * uploaded, but the grid bake request failed. Tap Retry to
 * rebake.", retryable). Generic failure -> Failed(msg ?:
 * "Shape sync failed."). syncAvatarAppearance launches it on
 * appearanceBakeJob (superseding). saveWearableInPlace/AsCopy
 * now sync via syncWearableAppearanceToGrid (SSA bake or legacy
 * AgentSetAppearance, no Shape re-upload; messages "Saved
 * <slot> \"<name>\"" / "Saved copy \"<name>\" and baked on
 * grid"; bake-fail "Wearable uploaded, but the grid bake
 * request failed. Tap Retry to rebake.").
 *
 * UI: Body Shape Studio live banner (uploading/baking loader,
 * Succeeded confirmation, Failed + Retry, or Save as New Shape
 * when requiresSaveAsNew on SHAPE slot), duplicate-tap guard
 * while isSyncActive, canSaveInPlace = worn && canModify &&
 * (UpdateWearableAgentInventory || (SHAPE &&
 * UpdateAgentInventory)), SaveShapeAsDialog (name field, Save &
 * Wear / Cancel), executeShapeSyncAction/executeRebakeAction
 * disconnected guards (CancellationException propagates).
 * BomWearablesStatusCard: live rebake state + Retry, Rebake
 * disabled with loader while active, tappable worn chips ->
 * detail sheet (slot, BoM badge, Modifiable/No-modify, required
 * body part note, Edit in Body Shape Studio for Shape, Take Off
 * for non-mandatory, Close). 18 new strings, >=48dp targets.
 *
 * Credits (not duplicated): c350 appearance picker, c420
 * wearable resolution, c421 reconciliation, c422 COF sync,
 * c423 AgentWearables foundation (Low 84 syncAppearance),
 * c476 wearable link fetch / shape code 0, c473 inventory masks
 * (PERM_MODIFY). PR #292/#259 queued.
 *
 * Linux translation (never Compose): Qt-free value logic here;
 * Appearance dock QDockWidget + QTreeView worn list, Body Shape
 * Studio QDialog (sliders, keyboard focus order), status banner
 * QLabel + QProgressBar (indeterminate), Save-as-New QDialog
 * with QLineEdit, worn-chip detail as QDialog/QMenu (mouse +
 * keyboard, never bottom sheet), AT-SPI name/state/live-region
 * for sync state, app-wide single sync state across multi-window
 * desktop, Ctrl+S save / Ctrl+Shift+S save-as-new. Contract-only:
 * no appearance Qt surface in src/ yet, no Qt6 on this VM, base
 * .so has no such export (U-67).
 *
 * Defects NOT copied (D-C479-6): (1) no-modify guard skipped
 * when shape item not loaded yet worn itemId exists -> in-place
 * overwrite attempted; Linux requires known canModify for
 * in-place. (2) fetchWearableAsset failure silently defaults
 * full masks + agent creator, widening perms/losing metadata;
 * Linux surfaces fetch failure before in-place upload.
 * (3) local preview applied with no rollback on upload/bake
 * failure. (4) UpdateAgentInventory state absent + new_asset
 * absent accepted as success, bake proceeds on stale asset;
 * Linux requires complete state or a new asset id.
 * (5) non-retryable HTTP labelled retryable=true.
 * (6) Baking state can stick on early return/cancellation in
 * coordinator; syncAvatarAppearance shares appearanceBakeJob so
 * it can cancel an unrelated bake; concurrent saveAndSyncShape
 * unguarded. (7) parser strips leading tab of permissions/
 * sale_info header lines on round-trip; name take(63) counts
 * UTF-16 units, unknown wearable blocks dropped.
 * (8) UI onRebake error path calls rebakeAvatarTextures() a
 * second time to set Failed state. (9) !saveAsNew with no
 * UpdateAgentInventory cap silently creates+wears a new item
 * instead of telling the user.
 */
#pragma once
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <map>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace linkpoint::ssashape {

inline constexpr int32_t kFiles = 11;
inline constexpr int32_t kAdditions = 1831;
inline constexpr int32_t kDeletions = 81;
inline constexpr int32_t kWearableVersion = 22;
inline constexpr int32_t kShapeTypeCode = 0;
inline constexpr int32_t kAssetTypeBodypart = 13;
inline constexpr int32_t kInvTypeWearable = 18;
inline constexpr int32_t kFolderTypeBodypart = 13;
inline constexpr int32_t kNameMax = 63;
inline constexpr int64_t kPermModify = 0x00004000LL;
inline constexpr int64_t kFullMask = 0x7FFFFFFFLL;
inline constexpr int32_t kFetchTimeoutMs = 15000;
inline constexpr int32_t kUpdateStep1TimeoutMs = 30000;
inline constexpr int32_t kUpdateStep2TimeoutMs = 45000;
inline constexpr int32_t kNewStrings = 18;
inline constexpr const char* kMergeSha =
    "259a70ea1466eed53c544404cff69161e2b1552f";
inline constexpr const char* kHeadSha =
    "dc38899c20593a86b4a53e5bf895e987f9978be3";
inline constexpr const char* kNullUuid =
    "00000000-0000-0000-0000-000000000000";
inline constexpr const char* kDescription =
    "Edited in Linkpoint Body Shape Studio";

inline bool planOk(int32_t caps, int32_t serializer, int32_t state,
                   int32_t route, int32_t nomodify, int32_t ui,
                   int32_t desktop, int32_t noCopy) {
  return caps && serializer && state && route && nomodify && ui &&
         desktop && noCopy;
}

/* ---- D-C479-1: AppearanceSyncState ---- */
enum class SyncKind { Idle, Uploading, Baking, Succeeded, Failed };
struct SyncState {
  SyncKind kind = SyncKind::Idle;
  std::string message;
  bool requiresSaveAsNew = false;
  bool retryable = true;
  bool isActive() const {
    return kind == SyncKind::Uploading || kind == SyncKind::Baking;
  }
};
inline SyncState idle() { return {}; }
inline SyncState uploading(
    std::string m = "Uploading Shape wearable\xE2\x80\xA6") {
  return {SyncKind::Uploading, std::move(m), false, true};
}
inline SyncState baking(
    std::string m = "Requesting grid bake\xE2\x80\xA6") {
  return {SyncKind::Baking, std::move(m), false, true};
}
inline SyncState succeeded(
    std::string m = "Appearance synced to grid") {
  return {SyncKind::Succeeded, std::move(m), false, true};
}
inline SyncState failed(std::string m, bool reqNew = false,
                        bool retry = true) {
  return {SyncKind::Failed, std::move(m), reqNew, retry};
}
inline SyncState disconnected() {
  return failed("Not connected to a grid.", false, true);
}
inline SyncState clearStatus(const SyncState& cur) {
  return cur.isActive() ? cur : idle();
}
inline std::string msgOr(const std::string& m, const char* fallback) {
  bool blank = m.find_first_not_of(" \t\r\n") == std::string::npos;
  return blank ? std::string(fallback) : m;
}
inline SyncState bakeHttpFailed(int32_t status) {
  return failed("Grid bake request failed (HTTP " +
                std::to_string(status) + "). Please try again.");
}
inline SyncState bakeIoFailed(const std::string& m) {
  return failed(msgOr(m, "Grid bake request failed. Please try again."));
}

/* ---- D-C479-2: LLWearable parse + serialize ---- */
struct ParsedWearable {
  std::string name;
  int32_t typeCode = -1;
  std::map<int32_t, float> parameters;
  std::map<int32_t, std::string> textures;
  int32_t version = kWearableVersion;
  std::optional<std::string> permissionsBlock;
  std::optional<std::string> saleInfoBlock;
};
inline std::string trim(const std::string& s) {
  size_t b = s.find_first_not_of(" \t\r\n");
  if (b == std::string::npos) return "";
  return s.substr(b, s.find_last_not_of(" \t\r\n") - b + 1);
}
inline std::optional<ParsedWearable> parseWearable(
    const std::string& text) {
  std::vector<std::string> lines;
  size_t pos = 0;
  while (pos <= text.size()) {
    size_t nl = text.find('\n', pos);
    std::string t = trim(text.substr(
        pos, nl == std::string::npos ? std::string::npos : nl - pos));
    if (!t.empty()) lines.push_back(t);
    if (nl == std::string::npos) break;
    pos = nl + 1;
  }
  if (lines.empty() ||
      lines[0].rfind("LLWearable", 0) != 0) return std::nullopt;
  ParsedWearable out;
  size_t vp = lines[0].find("version");
  if (vp != std::string::npos) {
    int v = std::atoi(lines[0].c_str() + vp + 7);
    if (v > 0) out.version = v;
  }
  out.name = lines.size() > 1 ? lines[1] : "";
  auto block = [&](size_t& i) {
    /* Canonical tab prefix restored (defect 7 not copied). */
    std::string b = "\t" + lines[i++];
    if (i < lines.size() && lines[i] == "{") {
      b += "\n\t{";
      i++;
      while (i < lines.size() && lines[i] != "}")
        b += "\n\t\t" + lines[i++];
      if (i < lines.size()) { b += "\n\t}"; i++; }
    }
    return b;
  };
  for (size_t i = 2; i < lines.size();) {
    const std::string& l = lines[i];
    if (l.rfind("permissions", 0) == 0) out.permissionsBlock = block(i);
    else if (l.rfind("sale_info", 0) == 0) out.saleInfoBlock = block(i);
    else if (l.rfind("type ", 0) == 0) {
      out.typeCode = std::atoi(l.c_str() + 5); i++;
    } else if (l.rfind("parameters ", 0) == 0 ||
               l.rfind("textures ", 0) == 0) {
      bool tex = l[0] == 't';
      int32_t n = std::atoi(l.c_str() + (tex ? 9 : 11));
      i++;
      for (int32_t k = 0; k < n && i < lines.size(); k++, i++) {
        size_t sp = lines[i].find(' ');
        if (sp == std::string::npos) continue;
        int32_t id = std::atoi(lines[i].c_str());
        if (tex) out.textures[id] = trim(lines[i].substr(sp + 1));
        else out.parameters[id] =
            std::strtof(lines[i].c_str() + sp + 1, nullptr);
      }
    } else i++;
  }
  return out;
}
inline std::string sanitizeName(const std::string& raw) {
  std::string s = raw;
  std::replace(s.begin(), s.end(), '\r', ' ');
  std::replace(s.begin(), s.end(), '\n', ' ');
  s = trim(s);
  if ((int32_t)s.size() > kNameMax) s.resize(kNameMax);
  return s;
}
inline std::string defaultPermissions(const std::string& creator,
                                      const std::string& owner) {
  return "\tpermissions 0\n\t{\n"
         "\t\tbase_mask\t7fffffff\n\t\towner_mask\t7fffffff\n"
         "\t\tgroup_mask\t00000000\n\t\teveryone_mask\t00000000\n"
         "\t\tnext_owner_mask\t00082000\n\t\tcreator_id\t" + creator +
         "\n\t\towner_id\t" + owner + "\n\t\tlast_owner_id\t" +
         kNullUuid + "\n\t\tgroup_id\t" + kNullUuid + "\n\t}";
}
inline std::string defaultSaleInfo() {
  return "\tsale_info\t0\n\t{\n\t\tsale_type\tnot\n"
         "\t\tsale_price\t10\n\t}";
}
/* editableSliders: (paramId, readSlider value); sliders win. */
inline std::string serializeShape(
    const std::vector<std::pair<int32_t, float>>& editableSliders,
    const std::string& name = "",
    const ParsedWearable* existing = nullptr,
    const std::string& ownerId = kNullUuid,
    const std::string& creatorId = kNullUuid) {
  int32_t version = existing ? existing->version : kWearableVersion;
  std::string eff = sanitizeName(
      !trim(name).empty() ? name
      : (existing && !trim(existing->name).empty() ? existing->name
                                                  : "My Shape"));
  std::map<int32_t, float> params;
  if (existing) params = existing->parameters;
  for (auto& s : editableSliders) params[s.first] = s.second;
  std::string out = "LLWearable version " + std::to_string(version) +
                    "\n" + eff + "\n\n";
  out += (existing && existing->permissionsBlock
              ? *existing->permissionsBlock
              : defaultPermissions(creatorId, ownerId)) + "\n";
  out += (existing && existing->saleInfoBlock
              ? *existing->saleInfoBlock
              : defaultSaleInfo()) + "\n";
  out += "type " + std::to_string(kShapeTypeCode) + "\n";
  out += "parameters " + std::to_string(params.size()) + "\n";
  char buf[64];
  for (auto& kv : params) {
    std::snprintf(buf, sizeof buf, "%d %.4f\n", kv.first,
                  (double)kv.second);
    out += buf;
  }
  size_t ntex = existing ? existing->textures.size() : 0;
  out += "textures " + std::to_string(ntex) + "\n";
  if (existing)
    for (auto& kv : existing->textures)
      out += std::to_string(kv.first) + " " + kv.second + "\n";
  return out;
}

/* ---- D-C479-3: save route decision ---- */
enum class Route { Disconnected, Legacy, NoModify, UpdateInPlace,
                   CreateNew, MissingCaps };
struct RouteInput {
  bool connected = false;
  bool hasSsaCap = false;       /* UpdateAvatarAppearance */
  bool saveAsNew = false;
  bool hasShapeItem = false;    /* resolved inventory item */
  bool canModify = false;
  bool hasWornItemId = false;
  bool hasUpdateCap = false;    /* UpdateAgentInventory */
  bool hasNewFileCap = false;   /* NewFileAgentInventory */
};
struct RouteResult {
  Route route;
  SyncState state;              /* terminal state if decided here */
  std::string uploadingMessage;
};
inline RouteResult decideRoute(const RouteInput& in) {
  if (!in.connected)
    return {Route::Disconnected, disconnected(), ""};
  if (!in.hasSsaCap)
    return {Route::Legacy,
            baking("Syncing body shape to grid\xE2\x80\xA6"), ""};
  if (!in.saveAsNew && in.hasShapeItem && !in.canModify)
    return {Route::NoModify,
            failed("Worn Shape is no-modify. Use Save as New Shape "
                   "to create an editable copy.", true, false), ""};
  /* Defect 1 not copied: unknown modify permission never updates
   * in place; fall through to create-new only with consent
   * (saveAsNew) or missing-cap error, never silent overwrite. */
  bool inPlace = !in.saveAsNew && in.hasShapeItem && in.canModify &&
                 in.hasUpdateCap;
  if (inPlace)
    return {Route::UpdateInPlace, idle(),
            "Uploading Shape wearable\xE2\x80\xA6"};
  if (!in.hasNewFileCap)
    return {Route::MissingCaps,
            failed(in.saveAsNew
                ? "This region does not advertise "
                  "NewFileAgentInventory to save a new Shape."
                : "This region does not advertise "
                  "UpdateAgentInventory or NewFileAgentInventory."),
            ""};
  return {Route::CreateNew, idle(),
          in.saveAsNew ? "Saving new Shape wearable\xE2\x80\xA6"
                       : "Uploading Shape wearable\xE2\x80\xA6"};
}
inline std::string targetName(const std::string& base,
                              bool saveAsNew,
                              const std::string& requested) {
  std::string n = saveAsNew
      ? (!trim(requested).empty() ? trim(requested)
                                  : base + " (Edited)")
      : base;
  if ((int32_t)n.size() > kNameMax) n.resize(kNameMax);
  return n;
}
inline std::string baseName(const std::string& item,
                            const std::string& worn,
                            const std::string& asset) {
  if (!trim(item).empty()) return item;
  if (!trim(worn).empty()) return worn;
  if (!trim(asset).empty()) return asset;
  return "My Shape";
}
inline bool canModifyMask(int64_t ownerMask) {
  return (ownerMask & kPermModify) != 0;
}
/* Worn-item first, else COF shape entry (indices, -1 = none). */
inline int32_t resolveWornShape(bool wornItemFound, int32_t cofIndex) {
  return wornItemFound ? 0 : (cofIndex >= 0 ? 1 : -1);
}
inline std::string viewerAssetUrl(const std::string& cap,
                                  const std::string& assetId,
                                  bool isBodyPart) {
  if (cap.empty() || assetId == kNullUuid) return "";
  return cap + (cap.find('?') != std::string::npos ? "&" : "?") +
         (isBodyPart ? "bodypart_id=" : "clothing_id=") + assetId;
}

/* ---- D-C479-4: UpdateAgentInventory two-step ---- */
struct Step1 { bool ok; int32_t status; std::string uploader;
               std::string errorMessage, message, state; };
struct StepResult { bool ok; std::string error; std::string assetId; };
inline StepResult evalStep1(const Step1& s) {
  if (!s.ok)
    return {false, "Shape update request failed (HTTP " +
                   std::to_string(s.status) + ").", ""};
  if (trim(s.uploader).empty()) {
    std::string e = !s.errorMessage.empty() ? s.errorMessage
                    : !s.message.empty() ? s.message
                    : !s.state.empty() ? s.state
                    : "Shape upload denied by region.";
    return {false, e, ""};
  }
  return {true, "", s.uploader};
}
struct Step2 { bool ok; int32_t status; std::string state;
               std::string errorMessage, message;
               std::string newAsset, assetId; };
inline StepResult evalStep2(const Step2& s) {
  if (!s.ok)
    return {false, "Shape asset upload failed (HTTP " +
                   std::to_string(s.status) + ").", ""};
  std::string asset = !s.newAsset.empty() ? s.newAsset : s.assetId;
  bool complete = s.state == "complete";
  if (!s.state.empty() && !complete) {
    std::string e = !s.errorMessage.empty() ? s.errorMessage
                    : !s.message.empty() ? s.message
                    : "Shape upload failed (" + s.state + ").";
    return {false, e, ""};
  }
  /* Defect 4 not copied: absent state needs a new asset id. */
  if (!complete && (asset.empty() || asset == kNullUuid))
    return {false, "Shape upload failed (no completion state).", ""};
  return {true, "", asset};
}
inline SyncState afterBake(bool saveAsNew, const std::string& name,
                           bool baked) {
  if (!baked)
    return failed("Shape uploaded, but the grid bake request "
                  "failed. Tap Retry to rebake.");
  return succeeded(saveAsNew
      ? "Saved \"" + name + "\" and baked on grid"
      : "Saved and synced Shape to grid");
}

/* ---- D-C479-5: UI guards / strings ---- */
inline bool canSaveInPlace(bool worn, bool canModify,
                           bool hasWearableUpdateCap, bool isShape,
                           bool hasShapeUpdateCap) {
  return worn && canModify &&
         (hasWearableUpdateCap || (isShape && hasShapeUpdateCap));
}
inline bool saveEnabled(bool dirty, bool canInPlace, bool saving,
                        bool syncActive, bool loading) {
  return dirty && canInPlace && !saving && !syncActive && !loading;
}
/* executeShapeSyncAction / executeRebakeAction guard. */
inline std::optional<std::string> guardError(
    bool connected,
    const char* disconnectedMsg =
        "Disconnected from grid. Reconnect to save and sync your "
        "shape.") {
  if (!connected) return std::string(disconnectedMsg);
  return std::nullopt;
}
inline bool showSaveAsNew(const SyncState& s, bool isShapeSlot) {
  return s.kind == SyncKind::Failed && s.requiresSaveAsNew &&
         isShapeSlot;
}
inline bool chipTakeOff(bool isMandatoryBodyPart) {
  return !isMandatoryBodyPart;
}
inline const char* stringAt(int32_t i) {
  static const char* s[kNewStrings] = {
    "Rebaking\xE2\x80\xA6", "Save as New Shape",
    "Creates a new modifiable Shape wearable in Body Parts, wears "
    "it, and requests a Server-Side Appearance bake.",
    "Shape Name", "Save & Wear", "Slot: %1$s",
    "Bakes on Mesh layer",
    "Required body part \xE2\x80\x94 wear a replacement to change "
    "this slot.",
    "No-modify permission", "Modifiable",
    "Edit in Body Shape Studio", "Take Off", "Close",
    "Save as New Shape",
    "Uploading Shape wearable and requesting grid bake\xE2\x80\xA6",
    "Requesting grid bake\xE2\x80\xA6",
    "Disconnected from grid. Reconnect to save and sync your "
    "shape.",
    "Retry"};
  return (i >= 0 && i < kNewStrings) ? s[i] : "";
}
inline bool capsWantedHasUpdate(const std::vector<std::string>& w) {
  for (size_t i = 0; i < w.size(); i++)
    if (w[i] == "UpdateAgentInventory")
      return i > 0 && w[i - 1] == "NewFileAgentInventory";
  return false;
}

}  // namespace linkpoint::ssashape
