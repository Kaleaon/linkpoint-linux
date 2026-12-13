/* Mirror cycle 538: Android PR #379 remainder deferred in
 * cycle 531 -- reactive BoM BASE_COLOR precedence in the
 * wearables status card, structural/completion revision
 * flows, per-item take-off, plus the SharedTextureCache
 * monotonic-clock stray. Qt-free exact contract, Linux
 * desktop (resizable multi-window, keyboard-first, XDG
 * config, Filament Vulkan over linkpoint-base
 * linuxX64/linuxArm64 .so C ABI) -- translation, never copy.
 * Android origin: merge
 * 531c9dc7b5ddd32c2fed8878e4bec0d04b475a08, head
 * 6a5890a454a0ee14318a9d5bf3ad17e1ed5798a0, base
 * 5486102b2ab66db7e2cfcf6103d881f7788db06b, 15 files
 * +1069/-298, read exact via PAT (gh.py GET pulls/379/files
 * GH_LIMIT=1000000 uppercase; AvatarAppearance.kt at merge
 * for BOM_UUID_TO_SLOT + hiddenClassicSlots). Cycle 531
 * landed the unified editor/load state; this chunk is ONLY
 * the recorded remainder. Credits c501 (hidden-slot scan
 * gating + completion-version events, renderer side), c493
 * (takeOffWearableItemResult outcome), c531. Camera-
 * bookmark CLOSED c525; stale owed notes ignored.
 *
 * D-C538-1: structural revision flow exact. SceneStore
 * gains _structuralRevision=MutableStateFlow(0) exposed
 * read-only; every former structuralVersion++ site routes
 * through bumpStructuralVersion() (owner change, object
 * replaced, clear, stamped replace, appearance apply,
 * media/water record, applyOverride, structuralChanged
 * tail). Pure motion (ImprovedTerseObjectUpdate) bumps
 * neither structuralVersion nor the flow. Test vector:
 * attach bumps, PBR override bumps, motion does not,
 * kill/detach bumps, structuralVersion==flow value.
 * Linux: ONE atomic counter is both version and revision
 * (no dual counters to diverge), saturating at INT64_MAX,
 * observers notified outside the lock in subscription
 * order; Qt side bridges to a queued signal on the GUI
 * thread, never blocks the scene/UDP thread.
 * D-C538-2: completion revision flow exact.
 * CapabilityAssetCache gains _completionRevision=
 * MutableStateFlow(0); bumpCompletionVersion() replaces
 * every completionCounter.incrementAndGet() site (release
 * removed, trim removed-any, job success, clear
 * non-empty -- event set credited c501, not re-derived).
 * MaterialFetcher.completionRevision delegates to its
 * cache; completionVersion stays as the plain read.
 * Linux: same single-atomic RevisionFlow; peek() never
 * bumps; a late subscriber immediately sees the current
 * value (StateFlow replay-1), equal values never emit.
 * D-C538-3: BoM BASE_COLOR precedence (card wiring) exact.
 * resolveBomHiddenClassicSlots(attachments, scene,
 * peekBaseColorMaterial) calls hiddenClassicSlots with
 * baseColorResolver(obj,face) =
 *   scene.overridesFor(localId)[face]
 *     ?.textures.getOrNull(BASE_COLOR.ordinal)
 *   ?: obj.materialIds.getOrNull(face)
 *        ?.takeUnless(NULL_ID)?.let(peekBaseColorMaterial)
 * and hasPbrOverrides(obj) =
 * !scene.overridesFor(localId).isNullOrEmpty(). The
 * MaterialFetcher overload peeks
 * materials.peek(id)?.textures[BASE_COLOR] (no fetch).
 * Scan semantics credited c501: HUD skipped, default
 * TextureEntry always checked, needsPbrScan =
 * materialIds non-empty || hasPbrOverrides, no-scan checks
 * explicit faces only, scan faceCount =
 * max(8, materialIds.size, maxExplicit+1), effective =
 * baseColorResolver ?: faceTextureId. BOM sentinel ->
 * classic slot: HEAD 8, UPPER 9, LOWER 10, EYES 11,
 * SKIRT 19, HAIR 20, LEFTARM 40, LEFTLEG 41, AUX1 42,
 * AUX2 43, AUX3 44. Android test vector: classic HEAD +
 * glTF-material UPPER + override LOWER all detected.
 * Linux: identical precedence in the Qt card model;
 * peek-only, resolving hidden slots never starts a
 * download; BASE_COLOR ordinal is a named constant
 * (override payload tex[0] in the Android test).
 * D-C538-4: card recompute keys exact. BomWearablesStatus
 * Card collects appearanceRevision, structuralRevision
 * and materials.completionRevision; selfAttachments
 * remembers on (selfId, structuralRevision,
 * appearanceRevision) -- scene.version (motion) no longer
 * a key -- and hiddenClassicSlots remembers on
 * (selfAttachments, structuralRevision, materialRevision).
 * Linux: QML/Qt model invalidates attachments only on
 * self/structural/appearance change and hidden slots only
 * on attachment/structural/material change; pure motion
 * and unrelated scene churn never recompute the card.
 * D-C538-5: per-item take-off exact. WornWearableChipEntry
 * gains itemId: worn-items path uses item.id, live-
 * wearables path uses worn.itemId (name fallback resolved
 * > worn > slot label; slot-label fallback assetType 13
 * "Body Part" else "Clothing"; seenIds dedupe kept).
 * onTakeOffWearable becomes (itemId, slot, itemName); the
 * card fallback and OutfitsAppearanceScreen both call
 * takeOffWearableItemResult(itemId) -- never the slot-
 * keyed takeOffWearableResult, so one layer of a multi-
 * layer slot is removed, not the whole slot. Success
 * status "Took off <name>" via the c493 formatter.
 * Linux: chip is a keyboard-focusable Qt delegate carrying
 * itemId; Delete/Enter activates take-off for that item
 * only; AT-SPI name includes item + slot.
 * D-C538-6: SharedTexture monotonic clock stray exact.
 * Coordinator gains clockNs (System.nanoTime default);
 * beginFrameBudget captures ONE nowNs and passes it to
 * uploadBudget.beginFrame in both budget/null branches;
 * canAcceptForegroundUpload, drain canPreload (twice),
 * offer (one capture for preload/upload branch),
 * uploadDecoded and offerDecoded each pass a FRESH
 * clockNs() -- frame time is not cached across calls.
 * Linux: CLOCK_MONOTONIC via std::chrono::steady_clock,
 * injected for tests; wall-clock jumps never widen or
 * shrink a frame budget.
 * D-C538-7: Linux translation. Qt6 card is a resizable
 * dock/dialog section, full keyboard traversal, AT-SPI
 * live-region for hidden-slot/take-off status, no new
 * XDG keys (revisions and hidden slots are session state,
 * never persisted), Filament Vulkan face binder consumes
 * the same hidden-slot set as the card (one resolver).
 * D-C538-8: defects recorded, not copied: (a) Android
 * structuralVersion++ is a non-atomic volatile increment
 * beside _structuralRevision.update -- concurrent bumps
 * can lose a version increment and diverge version from
 * flow; Linux single atomic. (b) _completionRevision
 * .value = completionCounter.incrementAndGet() races:
 * two threads can assign out of order, flow goes
 * backwards and can end != counter; Linux serialized
 * publish from the atomic. (c) materialRevision is
 * global -- ANY material completing recomposes the card
 * (global recompose); Linux dependency-scopes to
 * materialIds/overrides the card actually references.
 * (d) override BASE_COLOR present but non-BoM masks a
 * classic face BoM texture (effective precedence), and
 * an override null BASE_COLOR cannot clear the base
 * material (falls through); Linux records both, matches
 * renderer precedence deliberately. (e) seenIds dedupe
 * silently suppresses a second chip with the same
 * itemId, making per-item take-off ambiguous across
 * layers; Linux keeps first and counts suppressed.
 * (f) source-string tests assert contains(
 * "structuralRevision") etc.; Linux behavioural harness.
 * (g) clockNs() called per check can straddle a budget
 * boundary mid-drain; Linux one capture per decision
 * point is kept, but beginFrame's single capture is the
 * frame epoch. (h) revision flows conflate: a slow
 * collector skips intermediate values -- fine for
 * recompute keys, never use as an event log.
 * Qt/Filament/.so/live wiring PENDING U-66: contract-only,
 * labelled honestly. Shared candidates (revision flow,
 * BoM resolver) noted for base U-67, not claimed. */
#pragma once
#include <algorithm>
#include <atomic>
#include <cstdint>
#include <functional>
#include <map>
#include <mutex>
#include <optional>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace linkpoint::bomrev {

inline constexpr const char* kMergeSha =
    "531c9dc7b5ddd32c2fed8878e4bec0d04b475a08";
inline constexpr const char* kHeadSha =
    "6a5890a454a0ee14318a9d5bf3ad17e1ed5798a0";
inline constexpr const char* kBaseSha =
    "5486102b2ab66db7e2cfcf6103d881f7788db06b";
inline constexpr int kPrFiles = 15, kPrAdd = 1069, kPrDel = 298;
inline constexpr int kBaseColorOrdinal = 0; /* tex[0] test */
inline constexpr int kMinPbrFaces = 8;
inline constexpr int kDefectCount = 8;
inline constexpr const char* kNullId =
    "00000000-0000-0000-0000-000000000000";

/* D-C538-3: BOM sentinel UUID -> classic TE slot. */
inline const std::map<std::string, int>& bomUuidToSlot() {
  static const std::map<std::string, int> m = {
      {"5a9f4a74-30f2-821c-b88d-70499d3e7a83", 8},   /* HEAD */
      {"ae2de45c-d252-50b8-5c6e-19f39ce79317", 9},   /* UPPER */
      {"24daea5f-0539-cfcf-047f-fbc40b2786ba", 10},  /* LOWER */
      {"52cc6bb6-2ee5-e632-d3ad-50197b1dcb8a", 11},  /* EYES */
      {"43529ce8-7faa-ad92-165a-bc4078371687", 19},  /* SKIRT */
      {"09aac1fb-6bce-0bee-7d44-caac6dbb6c63", 20},  /* HAIR */
      {"ff62763f-d60a-9855-890b-0c96f8f8cd98", 40},  /* LEFTARM */
      {"8e915e25-31d1-cc95-ae08-d58a47489fd0", 41},  /* LEFTLEG */
      {"9742065b-19b5-297c-858a-29711d539043", 42},  /* AUX1 */
      {"03642e83-2bd1-4eb9-34b4-4c47ed586d2d", 43},  /* AUX2 */
      {"edd51b77-fc10-ce7a-4b3d-011dfc349e4f", 44},  /* AUX3 */
  };
  return m;
}
inline std::optional<int> bomSlotFor(const std::string& id) {
  auto it = bomUuidToSlot().find(id);
  if (it == bomUuidToSlot().end()) return std::nullopt;
  return it->second;
}

/* D-C538-1/2: single-atomic revision flow (StateFlow-like:
 * replay-1 on subscribe, conflated, monotonic, saturating;
 * version and revision are the same counter). */
class RevisionFlow {
 public:
  using Observer = std::function<void(int64_t)>;
  int64_t value() const { return value_.load(); }
  /* Subscribe: returns {id, current value} (replay-1). */
  std::pair<int, int64_t> subscribe(Observer ob) {
    std::lock_guard<std::mutex> lk(mu_);
    int id = nextId_++;
    observers_[id] = std::move(ob);
    return {id, value_.load()};
  }
  bool unsubscribe(int id) {
    std::lock_guard<std::mutex> lk(mu_);
    return observers_.erase(id) > 0;
  }
  /* Bump: saturates, never wraps/backwards; notifies a
   * snapshot outside the lock, in subscription order. */
  int64_t bump() {
    int64_t cur = value_.load();
    while (cur < INT64_MAX &&
           !value_.compare_exchange_weak(cur, cur + 1)) {
    }
    int64_t now = value_.load();
    if (now == cur && cur >= INT64_MAX) return now;
    std::vector<Observer> snap;
    {
      std::lock_guard<std::mutex> lk(mu_);
      for (auto& kv : observers_) snap.push_back(kv.second);
    }
    for (auto& ob : snap) ob(now);
    return now;
  }

 private:
  std::atomic<int64_t> value_{0};
  std::mutex mu_;
  std::map<int, Observer> observers_;
  int nextId_ = 1;
};

/* D-C538-1: structural event classification. */
enum class SceneEvent {
  OwnerChange, ObjectReplaced, Clear, StampedReplace,
  AppearanceApply, MediaRecord, OverrideApply,
  StructuralTail, PureMotion, VersionOnly,
};
inline bool bumpsStructural(SceneEvent e) {
  return e != SceneEvent::PureMotion &&
         e != SceneEvent::VersionOnly;
}
inline bool bumpsAppearance(SceneEvent e) {
  return e == SceneEvent::Clear ||
         e == SceneEvent::AppearanceApply;
}
struct SceneRevisions {
  RevisionFlow structural;
  RevisionFlow appearance;
  std::atomic<int64_t> version{0};
  void apply(SceneEvent e) {
    if (bumpsAppearance(e)) appearance.bump();
    if (bumpsStructural(e)) structural.bump();
    version.fetch_add(1);
  }
  /* Invariant the Android test pins: version counter for
   * structural changes equals the flow value. */
  bool structuralConsistent(int64_t structuralVersion) const {
    return structuralVersion == structural.value();
  }
};

/* D-C538-2: completion events (set credited c501). */
enum class CacheEvent {
  JobSuccess, JobFailure, JobCancelled, ReleaseRemoved,
  ReleaseMiss, TrimRemovedAny, TrimRemovedNone,
  ClearNonEmpty, ClearEmpty, Peek,
};
inline bool bumpsCompletion(CacheEvent e) {
  return e == CacheEvent::JobSuccess ||
         e == CacheEvent::ReleaseRemoved ||
         e == CacheEvent::TrimRemovedAny ||
         e == CacheEvent::ClearNonEmpty;
}
struct MaterialRevisions {
  RevisionFlow completion;
  /* MaterialFetcher delegation: same flow, plain read. */
  int64_t completionVersion() const { return completion.value(); }
  bool apply(CacheEvent e) {
    if (!bumpsCompletion(e)) return false;
    completion.bump();
    return true;
  }
};

/* D-C538-3: attachment + override model for the card. */
struct Attachment {
  int64_t localId = 0;
  bool hud = false;
  std::optional<std::string> defaultTex;
  std::map<int, std::string> explicitFaces; /* face -> tex */
  std::vector<std::optional<std::string>> materialIds;
};
/* overrides: localId -> face -> textures by slot ordinal */
using Overrides =
    std::map<int64_t, std::map<int, std::vector<
                          std::optional<std::string>>>>;
using PeekBaseColor =
    std::function<std::optional<std::string>(const std::string&)>;

inline bool hasPbrOverrides(const Attachment& o,
                            const Overrides& ov) {
  auto it = ov.find(o.localId);
  return it != ov.end() && !it->second.empty();
}
/* BASE_COLOR precedence: override slot, else material
 * peek (NULL_ID/absent material never peeked), else null. */
inline std::optional<std::string> resolveBaseColor(
    const Attachment& o, int face, const Overrides& ov,
    const PeekBaseColor& peek,
    int baseColorOrdinal = kBaseColorOrdinal) {
  auto oit = ov.find(o.localId);
  if (oit != ov.end()) {
    auto fit = oit->second.find(face);
    if (fit != oit->second.end() && baseColorOrdinal >= 0 &&
        baseColorOrdinal < (int)fit->second.size()) {
      auto& t = fit->second[(size_t)baseColorOrdinal];
      if (t && !t->empty()) return t;
    }
  }
  if (face >= 0 && face < (int)o.materialIds.size()) {
    auto& mid = o.materialIds[(size_t)face];
    if (mid && !mid->empty() && *mid != kNullId)
      return peek(*mid);
  }
  return std::nullopt;
}
inline std::set<int> resolveBomHiddenClassicSlots(
    const std::vector<Attachment>& attachments,
    const Overrides& ov, const PeekBaseColor& peek,
    const std::optional<std::set<int64_t>>& ready = std::nullopt) {
  std::set<int> hidden;
  for (const auto& o : attachments) {
    if (o.hud) continue;
    if (ready && !ready->count(o.localId)) continue;
    if (o.defaultTex)
      if (auto s = bomSlotFor(*o.defaultTex)) hidden.insert(*s);
    bool needsPbrScan =
        !o.materialIds.empty() || hasPbrOverrides(o, ov);
    if (!needsPbrScan) {
      for (auto& kv : o.explicitFaces)
        if (auto s = bomSlotFor(kv.second)) hidden.insert(*s);
    } else {
      int maxExplicit = o.explicitFaces.empty()
                            ? -1
                            : o.explicitFaces.rbegin()->first;
      int faceCount = std::max(
          {kMinPbrFaces, (int)o.materialIds.size(),
           maxExplicit + 1});
      for (int face = 0; face < faceCount; face++) {
        auto eff = resolveBaseColor(o, face, ov, peek);
        if (!eff) {
          auto fit = o.explicitFaces.find(face);
          if (fit != o.explicitFaces.end()) eff = fit->second;
        }
        if (eff)
          if (auto s = bomSlotFor(*eff)) hidden.insert(*s);
      }
    }
  }
  return hidden;
}

/* D-C538-4: card recompute keys + dependency scoping. */
struct CardKeys {
  std::string selfId;
  int64_t structural = 0, appearance = 0, material = 0;
  int64_t attachmentsToken = 0;
};
inline bool attachmentsRecompute(const CardKeys& a,
                                 const CardKeys& b) {
  return a.selfId != b.selfId ||
         a.structural != b.structural ||
         a.appearance != b.appearance;
}
inline bool hiddenRecompute(const CardKeys& a,
                            const CardKeys& b) {
  return a.attachmentsToken != b.attachmentsToken ||
         a.structural != b.structural ||
         a.material != b.material;
}
/* Defect (c) fix: a completion only invalidates the card
 * if the material is referenced by its attachments. */
inline bool materialAffectsCard(
    const std::string& materialId,
    const std::vector<Attachment>& attachments) {
  for (const auto& o : attachments)
    for (auto& mid : o.materialIds)
      if (mid && *mid == materialId) return true;
  return false;
}

/* D-C538-5: chip entries + per-item take-off plan. */
struct ChipEntry {
  std::string itemId;
  std::optional<int> slot; /* WearableType code */
  std::string slotLabel;
  std::string itemName;
};
struct WornItem {
  std::string id;
  std::optional<int> slot;
  std::string slotLabel; /* empty -> fallback */
  int assetType = 0;
  std::string resolvedName, name;
  bool isWearable = true;
};
struct LiveLayer {
  int slot = 0;
  std::string slotLabel, itemId, resolvedName, wornName;
};
struct ChipBuild {
  std::vector<ChipEntry> entries;
  int suppressedDuplicates = 0;
};
inline ChipBuild buildChips(const std::vector<WornItem>& worn,
                            const std::vector<LiveLayer>& live) {
  ChipBuild out;
  std::set<std::string> seen;
  for (const auto& item : worn) {
    if (!item.isWearable) continue;
    if (!seen.insert(item.id).second) {
      out.suppressedDuplicates++;
      continue;
    }
    std::string label = !item.slotLabel.empty()
                            ? item.slotLabel
                            : (item.assetType == 13
                                   ? "Body Part"
                                   : "Clothing");
    std::string name = !item.resolvedName.empty()
                           ? item.resolvedName
                           : item.name;
    out.entries.push_back({item.id, item.slot, label, name});
  }
  for (const auto& w : live) { /* caller sorts by slot code */
    if (!seen.insert(w.itemId).second) {
      out.suppressedDuplicates++;
      continue;
    }
    std::string name = !w.resolvedName.empty()
                           ? w.resolvedName
                           : (!w.wornName.empty() ? w.wornName
                                                  : w.slotLabel);
    out.entries.push_back({w.itemId, w.slot, w.slotLabel, name});
  }
  return out;
}
enum class TakeOffRoute { Callback, SessionItem, RejectBlankId };
struct TakeOffPlan {
  TakeOffRoute route;
  std::string itemId; /* never slot-keyed */
  std::optional<int> slot;
  std::string itemName;
  std::string successStatus; /* "Took off <name>" */
};
inline TakeOffPlan planTakeOff(const ChipEntry& e,
                               bool hasCallback) {
  if (e.itemId.empty() || e.itemId == kNullId)
    return {TakeOffRoute::RejectBlankId, e.itemId, e.slot,
            e.itemName, ""};
  return {hasCallback ? TakeOffRoute::Callback
                      : TakeOffRoute::SessionItem,
          e.itemId, e.slot, e.itemName,
          "Took off " + e.itemName};
}

/* D-C538-6: monotonic frame-clock captures. */
struct FrameClock {
  std::function<int64_t()> clockNs;
  int64_t last = INT64_MIN;
  /* Monotonic guard: a backwards/wrapped reading clamps
   * to the last value, never reopens budget. */
  int64_t now() {
    int64_t t = clockNs();
    if (t < last) t = last;
    last = t;
    return t;
  }
  /* beginFrameBudget: ONE capture for both branches. */
  int64_t beginFrameEpoch() { return now(); }
  /* Per-check sites capture fresh, not the frame epoch. */
  int64_t checkNow() { return now(); }
};

inline bool planOk(bool a, bool b, bool c, bool d, bool e,
                   bool f, bool g, bool h, bool i, bool j) {
  return a && b && c && d && e && f && g && h && i && j;
}

}  // namespace linkpoint::bomrev
