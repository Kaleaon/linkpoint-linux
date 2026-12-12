/* Mirror cycle 475: PR #306 Build Studio inventory asset
 * picker + transactional batch PBR commits.
 * Qt-free exact contract, translated to Linux desktop.
 * Android origin: merge 4fba852fbf97b1c7f738f32adf3ff05a16d25a43,
 * head 5e74083e2606e825624dbb9258cdb1cc64404540, base
 * c33aa3bd95d2e77b53967e9842694b5d6cfec808, 8 files +1501/-175,
 * read exact via PAT (gh.py GET pulls/306 + compare,
 * GH_LIMIT=1000000, uppercase). One bounded chunk: the pure
 * picker/face/batch/rollback logic + sheet plan; no Compose.
 * Credits cycle-461 InventoryStreaming, cycle-463
 * ShoppingSheets, cycle-473 InventoryTabs (inventory state,
 * tabs/filters/crawler -- not duplicated) and the material
 * editor harness (ModifyMaterialParams writer -- credited).
 *
 * D-C475-1: resolvedFaceCount exact. Positive decoded-mesh
 * face count wins; sculpt = 1; mesh without geometry =
 * max(materialIds.size, max explicit texture face + 1), or
 * DEFAULT_MAX_FACES 8 when inferred 0; parametric prim =
 * PrimVolume.build(params, detail=4).faces.size, at least 1.
 * Face chips are 0 until faceCount, never hardcoded 0..7.
 * Linux: QToolButton face row in a QDockWidget Build panel,
 * rebuilt when the selected object/mesh changes, AT-SPI
 * labelled, keyboard reachable; mesh decode stays base-side.
 * D-C475-2: face targeting + typed status + strict UUID.
 * resolveTargetFaces: count=max(1,faceCount); All (idx<0) =
 * 0..count-1, else single idx clamped 0..count-1.
 * resolveInspectionFaceIndex: explicit idx clamped; All =
 * first non-NIL materialId inside 0..count-1, else 0.
 * Label: "All Faces (N face|faces)" / "Face FN".
 * BuildStudioStatus{message,isError=false}; banner error =
 * errorContainer/onErrorContainer, success =
 * primaryContainer/onPrimaryContainer, border = error/
 * primary at 25% alpha. Legacy Apply parses the required
 * UUID first: malformed blocks updateObjectTextureEntry,
 * shows inline field error + error banner, reveals manual
 * entry. Linux: QFrame status banner from the desktop
 * palette (never hardcoded colours), QLineEdit validation
 * state; UUID entry is a collapsible row, Browse is primary.
 * D-C475-3: picker logic exact. Asset types: texture 0,
 * material 57. Default folder = first folder whose
 * typeDefault == assetType, else rootId. resolvePickerAssetId
 * unwraps AT_LINK via resolveItem; still-link or NIL asset
 * id = unpickable (null). Blank query: direct child folders
 * + matching items in current folder, name-sorted
 * (lowercase). Non-blank: global search over LOADED items
 * only, effective type + resolvable id + name/description
 * substring (case-insensitive), no folders, name-sorted.
 * Display name: NIL/null = none, BLANK_ID = "Blank Texture",
 * else first loaded item resolving to the asset id (blank
 * name = none). Breadcrumbs: cycle-safe parent walk,
 * root-first. Picker auto-fetches current folder when
 * unloaded or on Refresh, Up to parent, search field,
 * 48dp targets. Linux: modal QDialog (resizable, Esc
 * cancels, Enter picks), QTreeView/QListView + breadcrumb
 * QToolButtons, QLineEdit search; fetch off GUI thread.
 * D-C475-4: batch PBR commit exact. commitFaceMaterialEdit
 * delegates to commitFacesMaterialEdit(object, [side]).
 * Batch: requireConnected; if a commit is in flight return
 * false; valid sides = distinct, >= 0, order preserved;
 * empty = false; queueModify(object, side, gltfJson) per
 * side into MaterialWriter; none queued = false; exactly
 * ONE flushMaterialUpdates() = one ModifyMaterialParams
 * POST for all faces; in-flight flag cleared in finally.
 * Linux: same plan over the base .so C ABI; the shell never
 * issues per-face POSTs and disables Apply while in flight.
 * D-C475-5: transactional rollback + sheet surfaces exact.
 * commitPbrEdit snapshots editorState before the optimistic
 * update, calls commitFacesMaterialEdit once with
 * resolveTargetFaces(faceIdx, faceCount); success keeps
 * nextState, failure/exception restores the snapshot
 * (resolvePbrCommitOutcome). Browse + selected-name chip +
 * collapsible Manual UUID on six surfaces: Legacy Texture,
 * PBR Base Material, and the four PbrTextureSlotRows
 * (Base Color, Metallic-Roughness, Normal, Emissive).
 * Picking a Base Material applies immediately and unlocks
 * PBR override controls; prompt: "Pick a Base Material
 * from inventory or paste a Base Material UUID above to
 * unlock PBR override controls." Strings: Browse, Manual
 * UUID, Hide UUID, None selected, Custom UUID, invalid =
 * "Enter a valid 36-character UUID or pick from Inventory.",
 * Pick Texture / Pick PBR Material, search hint, Up,
 * Refresh folder, loading, empty. Linux: QPushButton
 * Browse + QLabel chip + collapsible QLineEdit per row in
 * the Build QDockWidget; gettext-style catalogue keys.
 * D-C475-6: defects NOT copied. (a) Android parseRequiredUuid
 * uses UUID.fromString, which accepts non-canonical short
 * forms despite the 36-character string -- Linux requires
 * canonical 8-4-4-4-12 hex. (b) Partial queueModify failure
 * still flushes the queued subset (queuedAny) -- Linux plan
 * flags partialQueue so the shell can warn; wire behaviour
 * unchanged until base rules. (c) Rollback restores only
 * local editorState, not any server-side partial apply.
 * (d) Picker search covers loaded inventory only -- the
 * empty text says so; no global-search claim. (e) Default
 * folder / display name take first map-order match -- Linux
 * keeps insertion order deterministic. (f) Out-of-range
 * face idx is clamped, not rejected -- pinned, labelled.
 * Qt build/wiring PENDING (no Qt6 on VM, no Build Studio
 * surface in src/): contract-only, labelled honestly. */
#pragma once
#include <algorithm>
#include <cstdint>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <vector>

namespace linkpoint::bspicker {

inline constexpr const char* kMergeSha =
    "4fba852fbf97b1c7f738f32adf3ff05a16d25a43";
inline constexpr const char* kHeadSha =
    "5e74083e2606e825624dbb9258cdb1cc64404540";
inline constexpr const char* kBaseSha =
    "c33aa3bd95d2e77b53967e9842694b5d6cfec808";
inline constexpr int kFiles = 8, kAdditions = 1501, kDeletions = 175;
inline constexpr int kDefaultMaxFaces = 8;
inline constexpr int kAssetTexture = 0, kAssetMaterial = 57;
inline constexpr int kAssetLink = 24;
inline constexpr int kMinTargetDp = 48;
inline constexpr int kBrowseSurfaces = 6; /* legacy+base+4 slots */
inline constexpr const char* kNilUuid =
    "00000000-0000-0000-0000-000000000000";
inline constexpr const char* kModifyMaterialParamsCap =
    "ModifyMaterialParams";
inline constexpr const char* kPbrSlotNames[] = {
    "Base Color", "Metallic-Roughness", "Normal", "Emissive"};

/* D-C475-1 resolved face count */
enum class SculptKind { None, Sculpt, Mesh };
inline int resolvedFaceCount(std::optional<int> meshFaceCount,
                             SculptKind kind, int materialIdCount,
                             const std::vector<int>& explicitFaces,
                             int primVolumeFaces) {
  if (meshFaceCount && *meshFaceCount > 0) return *meshFaceCount;
  if (kind == SculptKind::Sculpt) return 1;
  if (kind == SculptKind::Mesh) {
    int explicitMax = 0;
    for (int f : explicitFaces) explicitMax = std::max(explicitMax, f + 1);
    int inferred = std::max(materialIdCount, explicitMax);
    return inferred > 0 ? inferred : kDefaultMaxFaces;
  }
  return std::max(1, primVolumeFaces);
}

/* D-C475-2 targeting, label, status, UUID */
inline std::vector<int> resolveTargetFaces(
    int faceIdx, int faceCount = kDefaultMaxFaces) {
  int count = std::max(1, faceCount);
  if (faceIdx < 0) {
    std::vector<int> v;
    for (int i = 0; i < count; ++i) v.push_back(i);
    return v;
  }
  return {std::max(0, std::min(faceIdx, count - 1))};
}
inline int resolveInspectionFaceIndex(
    int faceIdx, const std::vector<std::string>& materialIds,
    int faceCount = kDefaultMaxFaces) {
  int count = std::max(1, faceCount);
  if (faceIdx >= 0) return std::max(0, std::min(faceIdx, count - 1));
  for (size_t i = 0; i < materialIds.size(); ++i)
    if (materialIds[i] != kNilUuid && !materialIds[i].empty())
      return (int)i < count ? (int)i : 0;
  return 0;
}
inline std::string formatTargetFaceLabel(
    int faceIdx, std::optional<int> faceCount = std::nullopt) {
  if (faceIdx >= 0) return "Face F" + std::to_string(faceIdx);
  if (faceCount && *faceCount > 0)
    return "All Faces (" + std::to_string(*faceCount) +
           (*faceCount == 1 ? " face)" : " faces)");
  return "All Faces";
}
struct Status { std::string message; bool isError = false; };
enum class BannerTone { Primary, Error };
inline BannerTone bannerTone(const Status& s) {
  return s.isError ? BannerTone::Error : BannerTone::Primary;
}
inline std::string trim(const std::string& s) {
  size_t b = s.find_first_not_of(" \t\r\n");
  if (b == std::string::npos) return "";
  size_t e = s.find_last_not_of(" \t\r\n");
  return s.substr(b, e - b + 1);
}
inline std::string lower(std::string s) {
  for (auto& c : s) if (c >= 'A' && c <= 'Z') c += 32;
  return s;
}
/* Canonical 36-char UUID only (defect (a) not copied). */
inline std::optional<std::string> parseRequiredUuid(
    const std::string& input) {
  std::string t = trim(input);
  if (t.size() != 36) return std::nullopt;
  for (size_t i = 0; i < 36; ++i) {
    char c = t[i];
    if (i == 8 || i == 13 || i == 18 || i == 23) {
      if (c != '-') return std::nullopt;
    } else if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f') ||
                 (c >= 'A' && c <= 'F'))) {
      return std::nullopt;
    }
  }
  return lower(t);
}

/* D-C475-3 picker logic */
struct Folder { std::string id, parentId, name; int typeDefault = -1; };
struct Item {
  std::string id, parentId, name, description, assetId;
  int assetType = 6, effType = 6;
  std::string linkTargetId; /* resolved item id for AT_LINK */
};
struct Inventory {
  std::string rootId;
  std::vector<Folder> folders; /* insertion order = deterministic */
  std::vector<Item> items;
  std::set<std::string> loaded;
  const Folder* folder(const std::string& id) const {
    for (auto& f : folders) if (f.id == id) return &f;
    return nullptr;
  }
  const Item* item(const std::string& id) const {
    for (auto& i : items) if (i.id == id) return &i;
    return nullptr;
  }
};
inline std::optional<std::string> defaultFolderIdForAssetType(
    const Inventory& inv, int assetType) {
  for (auto& f : inv.folders)
    if (f.typeDefault == assetType) return f.id;
  if (!inv.rootId.empty()) return inv.rootId;
  return std::nullopt;
}
inline const Item& resolveItem(const Inventory& inv, const Item& it) {
  if (it.assetType == kAssetLink && !it.linkTargetId.empty()) {
    if (const Item* t = inv.item(it.linkTargetId)) return *t;
  }
  return it;
}
inline std::optional<std::string> resolvePickerAssetId(
    const Inventory& inv, const Item& it) {
  const Item& r = resolveItem(inv, it);
  if (r.assetType == kAssetLink) return std::nullopt;
  if (r.assetId.empty() || r.assetId == kNilUuid) return std::nullopt;
  return r.assetId;
}
struct VisibleEntries {
  bool isGlobalSearch = false;
  std::vector<Folder> folders;
  std::vector<Item> items;
};
inline VisibleEntries filterPickerEntries(const Inventory& inv,
                                          const std::string& currentFolderId,
                                          int assetType,
                                          const std::string& query) {
  auto matches = [&](const Item& it) {
    return resolveItem(inv, it).effType == assetType &&
           resolvePickerAssetId(inv, it).has_value();
  };
  VisibleEntries out;
  std::string q = lower(trim(query));
  if (q.empty()) {
    out.isGlobalSearch = false;
    for (auto& f : inv.folders)
      if (f.parentId == currentFolderId) out.folders.push_back(f);
    for (auto& it : inv.items)
      if (it.parentId == currentFolderId && matches(it))
        out.items.push_back(it);
  } else {
    out.isGlobalSearch = true;
    for (auto& it : inv.items)
      if (matches(it) &&
          (lower(it.name).find(q) != std::string::npos ||
           lower(it.description).find(q) != std::string::npos))
        out.items.push_back(it);
  }
  std::sort(out.items.begin(), out.items.end(),
            [](const Item& a, const Item& b) {
              return lower(a.name) < lower(b.name);
            });
  return out;
}
inline std::optional<std::string> resolveAssetDisplayName(
    const Inventory& inv, const std::optional<std::string>& assetId,
    const std::string& blankId) {
  if (!assetId || assetId->empty() || *assetId == kNilUuid)
    return std::nullopt;
  if (*assetId == blankId) return std::string("Blank Texture");
  for (auto& it : inv.items) {
    auto rid = resolvePickerAssetId(inv, it);
    if (rid && *rid == *assetId)
      return it.name.empty() ? std::nullopt
                             : std::optional<std::string>(it.name);
  }
  return std::nullopt;
}
inline std::vector<Folder> breadcrumbPath(const Inventory& inv,
                                          const std::string& folderId) {
  std::vector<Folder> path;
  std::set<std::string> visited;
  std::string cur = folderId;
  while (!cur.empty() && visited.insert(cur).second) {
    const Folder* f = inv.folder(cur);
    if (!f) break;
    path.push_back(*f);
    cur = f->parentId;
  }
  std::reverse(path.begin(), path.end());
  return path;
}
inline bool pickerShouldFetch(const Inventory& inv,
                              const std::string& folderId,
                              int refreshNonce) {
  return refreshNonce > 0 || inv.loaded.count(folderId) == 0;
}

/* D-C475-4 batch commit plan */
struct BatchPlan {
  std::vector<int> validSides;
  bool canCommit = false;
  int flushCount = 0; /* exactly 1 when committing */
  bool partialQueue = false;
};
inline BatchPlan planBatchCommit(const std::vector<int>& sides,
                                 bool inFlight,
                                 const std::vector<bool>& queueResults) {
  BatchPlan p;
  for (int s : sides)
    if (s >= 0 && std::find(p.validSides.begin(), p.validSides.end(), s) ==
                      p.validSides.end())
      p.validSides.push_back(s);
  if (inFlight || p.validSides.empty()) return p;
  size_t queued = 0;
  for (bool q : queueResults) if (q) ++queued;
  if (queued == 0) return p;
  p.canCommit = true;
  p.flushCount = 1;
  p.partialQueue = queued < p.validSides.size();
  return p;
}

/* D-C475-5 rollback */
struct EditorState {
  float metallicFactor = 0.0f, roughnessFactor = 1.0f;
  std::string materialId;
  bool operator==(const EditorState& o) const {
    return metallicFactor == o.metallicFactor &&
           roughnessFactor == o.roughnessFactor &&
           materialId == o.materialId;
  }
};
inline EditorState resolvePbrCommitOutcome(const EditorState& previous,
                                           const EditorState& next,
                                           bool succeeded) {
  return succeeded ? next : previous;
}
inline constexpr const char* kPickerStrings[] = {
    "Browse", "Manual UUID", "Hide UUID", "None selected",
    "Custom UUID",
    "Enter a valid 36-character UUID or pick from Inventory.",
    "Pick Texture", "Pick PBR Material",
    "Search loaded inventory\xE2\x80\xA6", "Up", "Refresh folder",
    "Loading folder contents\xE2\x80\xA6",
    "No matching assets in this folder. Open a subfolder or "
    "search loaded inventory.",
    "Inventory", "All Faces (%1$d)", "Face F%1$d"};

inline bool planOk(int faces, int targeting, int picker, int batch,
                   int rollback, int surfaces, int desktop, int noCopy) {
  return faces && targeting && picker && batch && rollback &&
         surfaces && desktop && noCopy;
}

}  // namespace linkpoint::bspicker
