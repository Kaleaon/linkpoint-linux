/* Mirror cycle 501: PR #292 avatar BoM / ARC / VisualParams
 * version-token caching. Qt-free exact contract, Linux desktop
 * (mouse/keyboard, multi-window, Filament Vulkan over
 * linkpoint-base linuxX64/linuxArm64 .so C ABI) -- translation,
 * never copy. Android origin: merge
 * e8b0e8345c960059c8ef5822f6d5e376d58d603c, head
 * 5979d95e3c04122b6b37ae9e280ac96e5112d428, base
 * b1aaaf5ac91fbba69e351936caca54246f67ce43, 10 files +868/-78,
 * read exact via PAT (gh.py GET pulls/292 + files,
 * GH_LIMIT=1000000, uppercase). Target selection: briefed delta
 * 9173f6b6..bfc2a50d is 6 commits, PRs #311/#312/#313, 12 files
 * all CI/tooling (.github/workflows, tools/ci, tools/opensim,
 * AGENTS.md, docs/AUTO-PUBLISH.md) -- no viewer semantics, Linux
 * has no such workflows -- fell through per brief to burst
 * PR #292. Camera-bookmark Linux leg still owed separately.
 * Credits cycle-454 PoseCoordination (one coordinator, avatar
 * state, JellyDoll guard -- not duplicated), cycle-429 GPU
 * skinning, cycle-500 inventory batch fetch. This chunk fills
 * only the PR #292 delta: when BoM hidden-slot scans, ARC
 * evaluation and VisualParams decode may be skipped.
 *
 * D-C501-1: material completion version exact.
 * CapabilityAssetCache gains AtomicLong completionCounter=0,
 * exposed read-only as completionVersion, and on MaterialFetcher
 * as completionVersion delegating to its cache. Increments:
 * (a) job completion with cause==null AND success -- registered
 * via invokeOnCompletion BEFORE job.start(), so peek(id) is
 * populated before the version advances; failure/cancel never
 * increments. (b) release(id) only when a completed-success
 * entry is actually removed (compare-and-remove wins).
 * (c) trimMemory() once iff >=1 completed-success entry was
 * removed. (d) clear() once iff the snapshot was non-empty.
 * Linux: std::atomic<int64_t> in the base .so asset cache,
 * release-store after publishing the parsed material; the Qt
 * render thread only reads the token, never blocks on it.
 * D-C501-2: zero-allocation base-color lookup exact.
 * resolveBaseColorTexture(base, override) =
 * override.textures[BASE_COLOR.ordinal] if non-null, else
 * base.textures[BASE_COLOR], else null -- matching
 * ResolvedPbr.resolve(...).textures[BASE_COLOR] with no
 * ResolvedPbr/map allocation; an override present with a null
 * BASE_COLOR slot falls through to the base material.
 * Renderer resolveBaseColorNoFetch(obj, face): scene override
 * slot wins; else materialIds[face] absent or NULL_ID -> null;
 * else materialFetcher.peek(id).textures[BASE_COLOR] (no fetch).
 * Linux: same precedence in the Filament-Vulkan face binder;
 * peek-only, a miss never starts a download from the draw loop.
 * D-C501-3: hiddenClassicSlots scan gating exact. New params
 * baseColorResolver + hasPbrOverrides beside pbrResolver;
 * usePbr = either resolver present. Per attachment (HUD
 * skipped, ready-filter unchanged): default TextureEntry
 * texture always checked against BOM_UUID_TO_SLOT.
 * needsPbrScan = usePbr && (materialIds non-empty ||
 * (hasPbrOverrides ? hasPbrOverrides(obj) : true)). No scan:
 * only explicitFaces textures checked (and no-TextureEntry
 * attachments skipped). Scan: faceCount = max(8,
 * materialIds.size, maxExplicit+1); per face effective =
 * baseColorResolver(obj,face) ?: faceTextureId when the base-
 * color resolver is present, else effectiveBaseColorTexture(
 * pbrResolver(obj,face), faceTextureId). Linux: identical
 * gating in the coordinator; the 8-face floor is pinned, not
 * a tunable.
 * D-C501-4: complexity settings version exact. Coordinator
 * AtomicLong complexitySettingsCounter=0, exposed as
 * complexitySettingsVersion. maxAvatarComplexity and
 * avatarOverrides setters increment ONLY on an actual value
 * change (map equality for overrides); same-value assignment
 * is a no-op for the token. Linux: Preferences dialog writes
 * go through the same change-only setters; dragging a slider
 * that lands on the same value does not invalidate ARC.
 * D-C501-5: per-avatar cache tokens + dirty rules exact.
 * AvatarState adds cachedVisualParams (byte-array reference,
 * initially null), cachedBomStructuralVersion,
 * cachedArcStructuralVersion, cachedComplexitySettingsVersion,
 * cachedMaterialVersion, cachedReadyAttachmentsVersion (all
 * Long.MIN_VALUE initially) and cachedIsSelf=false.
 * Sentinels: UNVERSIONED=-1 (caller supplied no version),
 * NO_READY_FILTER_VERSION=-2 (readyAttachmentIds==null),
 * NO_PBR_VERSION=-3 (no PBR resolver). Effective ready =
 * ready==null ? -2 : readyAttachmentsVersion; effective
 * material = !hasPbr ? -3 : materialVersion.
 * readyDirty = (ready!=null && readyVersion<0) ||
 *   effectiveReady != cachedReadyAttachmentsVersion.
 * matDirty = (hasPbr && materialVersion<0) ||
 *   effectiveMaterial != cachedMaterialVersion.
 * bomDirty = structural != cachedBomStructural || readyDirty
 *   || matDirty.
 * arcDirty = structural != cachedArcStructural ||
 *   settings != cachedComplexitySettings || isSelf !=
 *   cachedIsSelf || fullId != existing.fullId.
 * Attachments are fetched (precomputed list, else
 * scene.bodyAttachmentsOf) ONLY for a new avatar or when
 * bomDirty||arcDirty; steady-state frames skip the attachment
 * walk, hiddenClassicSlots and AvatarComplexity.evaluate.
 * On recompute the matching tokens are stored; new avatars
 * store all tokens + cachedIsSelf + cachedVisualParams.
 * hasPbrOverrides is supplied only with baseColorResolver:
 * scene.overridesFor(localId) non-empty. Linux: one
 * coordinator on the render thread, tokens in the avatar
 * state struct; structural version from the base scene store.
 * D-C501-6: VisualParams + allocation reuse exact. vpBytes =
 * appearance.visualParams ?: EMPTY_BYTES (shared empty array,
 * no per-frame allocation). Decode only when the array
 * REFERENCE changed AND its contentHashCode differs from
 * cachedParamsHash; the reference is stored either way.
 * seen/seenAnimesh HashSets are coordinator fields, cleared
 * per updatePoses (not reallocated); retainAll pruning runs
 * only when the target map is non-empty. Linux: shared empty
 * span + reference-then-hash check in the morph path.
 * D-C501-7: renderer ready-attachments version exact (Filament
 * WorldRenderer; GLES leg translated to the single Linux
 * Filament renderer, no GLES surface here). readyAttachments-
 * Version starts 0, increments on: drawn entry destroyed for
 * signature change, drawn entry inserted, drawn entry pruned
 * (not in keep), and teardown clear (once). updatePoses
 * receives readyAttachmentsVersion + materialFetcher.
 * completionVersion + baseColorResolver. Post-sync
 * refreshHiddenClassicSlots runs ONLY when the ready version
 * changed during sync (GLES: drawSetMutated), then refreshes
 * textures for changed avatars. refreshHiddenClassicSlots
 * itself recomputes every tracked avatar, overwrites its BoM
 * tokens (structural, ready version as passed, effective
 * material) and returns the changed set. AvatarRenderer
 * pass-through defaults are -1/-1/null. Linux: same counter
 * in the Vulkan draw-set owner; BoM refresh stays same-frame
 * with the mesh becoming visible, skipped on steady frames.
 * D-C501-8: defects recorded, not copied: (a) completion
 * version is global -- ANY material completing/evicting
 * invalidates every avatar's BoM scan; Linux tracks per-avatar
 * material dependencies. (b) bomDirty omits identity: same
 * localId reused by a different fullId with unchanged
 * structural/ready/material tokens keeps stale hidden slots
 * (arcDirty does check fullId); Linux includes fullId in the
 * BoM token. (c) VisualParams reference+32-bit-hash: in-place
 * mutation of the same array is invisible and a hash collision
 * skips decode; the cached reference also retains the array;
 * Linux copies + 64-bit hash. (d) refreshHiddenClassicSlots
 * recomputes unconditionally and overwrites tokens with
 * UNVERSIONED=-1 when a caller omits versions, forcing the
 * next updatePoses to rescan (negative-version dirty rule);
 * Linux refresh checks dirty first. (e) ready version counts
 * every drawn mutation incl. non-attachments, so unrelated
 * objects trigger BoM refresh; teardown increment after clear
 * is dead. Linux counts attachment-relevant mutations only.
 * (f) structural version is coarse: any scene structural
 * change invalidates BoM+ARC for all avatars. (g) GLES leg
 * passes materialVersion=0 when its fetcher is null, vs the
 * -1 UNVERSIONED convention -- a fetcher appearing later at
 * version 0 compares equal to the cached 0; Linux uses -1.
 * (h) an override with explicit null BASE_COLOR cannot clear
 * the base texture (falls through, D-C501-2). (i) reused
 * seen sets make updatePoses non-reentrant and not thread-
 * safe; an exception mid-walk leaves them dirty until the
 * next clear. (j) no completion increment is shown for
 * byte-cap LRU eviction inside the cache -- only release/
 * trim/clear/completion; Linux increments on every eviction
 * path or BoM can hold a slot for an evicted material.
 * Qt/Filament/.so/live wiring PENDING (no avatar renderer
 * surface in src/): contract-only, labelled honestly. */
#pragma once
#include <cstdint>
#include <optional>
#include <set>
#include <string>
#include <vector>

namespace linkpoint::avcache {

inline constexpr const char* kMergeSha =
    "e8b0e8345c960059c8ef5822f6d5e376d58d603c";
inline constexpr const char* kHeadSha =
    "5979d95e3c04122b6b37ae9e280ac96e5112d428";
inline constexpr const char* kBaseSha =
    "b1aaaf5ac91fbba69e351936caca54246f67ce43";
inline constexpr int kPrFiles = 10, kPrAdd = 868, kPrDel = 78;
inline constexpr int64_t kUnversioned = -1;
inline constexpr int64_t kNoReadyFilterVersion = -2;
inline constexpr int64_t kNoPbrVersion = -3;
inline constexpr int kMinPbrFaces = 8;
inline constexpr int kDefectCount = 10;

/* D-C501-1: completion-version increment events. */
enum class CacheEvent {
  JobSuccess,      /* cause==null && success: increment */
  JobFailure,      /* no increment */
  JobCancelled,    /* no increment */
  ReleaseRemoved,  /* completed-success removed: increment */
  ReleaseMiss,     /* absent/incomplete: no increment */
  TrimRemovedAny,  /* >=1 removed: increment once */
  TrimRemovedNone, /* no increment */
  ClearNonEmpty,   /* increment once */
  ClearEmpty,      /* no increment */
};
inline bool completionIncrements(CacheEvent e) {
  return e == CacheEvent::JobSuccess ||
         e == CacheEvent::ReleaseRemoved ||
         e == CacheEvent::TrimRemovedAny ||
         e == CacheEvent::ClearNonEmpty;
}

/* D-C501-2: base-color precedence. Empty string = null UUID. */
inline std::string resolveBaseColor(
    const std::optional<std::string>& overrideSlot,
    const std::optional<std::string>& baseSlot) {
  if (overrideSlot && !overrideSlot->empty()) return *overrideSlot;
  if (baseSlot) return *baseSlot;
  return "";
}
/* Renderer form: override slot, else peeked material slot;
 * material absent/NULL_ID or not yet peekable -> null. */
inline std::string resolveBaseColorNoFetch(
    const std::optional<std::string>& overrideSlot,
    bool hasMaterialId, bool materialIsNullId,
    const std::optional<std::string>& peekedSlot) {
  if (overrideSlot && !overrideSlot->empty()) return *overrideSlot;
  if (!hasMaterialId || materialIsNullId) return "";
  if (peekedSlot) return *peekedSlot;
  return "";
}

/* D-C501-3: PBR scan gating + face count. */
inline bool needsPbrScan(bool usePbr, int materialIdCount,
                         std::optional<bool> hasOverrides) {
  if (!usePbr) return false;
  if (materialIdCount > 0) return true;
  return hasOverrides.value_or(true);
}
inline int pbrFaceCount(int materialIdCount, int maxExplicitFace) {
  int n = kMinPbrFaces;
  if (materialIdCount > n) n = materialIdCount;
  if (maxExplicitFace + 1 > n) n = maxExplicitFace + 1;
  return n;
}
/* Effective face texture: resolver result wins, else the
 * TextureEntry face texture (empty = none). */
inline std::string effectiveFaceTexture(
    const std::string& resolverTex, const std::string& faceTex) {
  return resolverTex.empty() ? faceTex : resolverTex;
}

/* D-C501-4: settings setters increment only on change. */
inline bool settingsVersionIncrements(bool valueChanged) {
  return valueChanged;
}

/* D-C501-5: effective versions + dirty rules. */
inline int64_t effectiveReadyVersion(bool hasReadyFilter,
                                     int64_t readyVersion) {
  return hasReadyFilter ? readyVersion : kNoReadyFilterVersion;
}
inline int64_t effectiveMaterialVersion(bool hasPbr,
                                        int64_t materialVersion) {
  return hasPbr ? materialVersion : kNoPbrVersion;
}
struct Tokens {
  int64_t bomStructural = INT64_MIN;
  int64_t arcStructural = INT64_MIN;
  int64_t complexitySettings = INT64_MIN;
  int64_t material = INT64_MIN;
  int64_t readyAttachments = INT64_MIN;
  bool isSelf = false;
};
struct FrameInputs {
  int64_t structural = 0;
  int64_t settings = 0;
  bool hasReadyFilter = true;
  int64_t readyVersion = 0;
  bool hasPbr = true;
  int64_t materialVersion = 0;
  bool isSelf = false;
  bool sameFullId = true;
};
inline bool readyDirty(const Tokens& t, const FrameInputs& f) {
  return (f.hasReadyFilter && f.readyVersion < 0) ||
         effectiveReadyVersion(f.hasReadyFilter, f.readyVersion) !=
             t.readyAttachments;
}
inline bool materialDirty(const Tokens& t, const FrameInputs& f) {
  return (f.hasPbr && f.materialVersion < 0) ||
         effectiveMaterialVersion(f.hasPbr, f.materialVersion) !=
             t.material;
}
inline bool bomDirty(const Tokens& t, const FrameInputs& f) {
  return f.structural != t.bomStructural || readyDirty(t, f) ||
         materialDirty(t, f);
}
inline bool arcDirty(const Tokens& t, const FrameInputs& f) {
  return f.structural != t.arcStructural ||
         f.settings != t.complexitySettings ||
         f.isSelf != t.isSelf || !f.sameFullId;
}
/* Attachments fetched only when a scan/evaluation will run. */
inline bool fetchAttachments(bool isNewAvatar, const Tokens& t,
                             const FrameInputs& f) {
  return isNewAvatar || bomDirty(t, f) || arcDirty(t, f);
}
inline Tokens storeTokens(const FrameInputs& f) {
  Tokens t;
  t.bomStructural = f.structural;
  t.arcStructural = f.structural;
  t.complexitySettings = f.settings;
  t.material = effectiveMaterialVersion(f.hasPbr, f.materialVersion);
  t.readyAttachments =
      effectiveReadyVersion(f.hasReadyFilter, f.readyVersion);
  t.isSelf = f.isSelf;
  return t;
}

/* D-C501-6: VisualParams decode gate. */
inline bool visualParamsDecode(bool sameReference, bool sameHash) {
  return !sameReference && !sameHash;
}

/* D-C501-7: ready-version mutation events + refresh gate. */
enum class DrawnEvent {
  SignatureDestroy,
  Insert,
  Prune,
  TeardownClear,
  SteadyFrame,
};
inline bool readyVersionIncrements(DrawnEvent e) {
  return e != DrawnEvent::SteadyFrame;
}
inline bool refreshHiddenSlots(int64_t versionBeforeSync,
                               int64_t versionAfterSync) {
  return versionBeforeSync != versionAfterSync;
}

inline bool planOk(bool a, bool b, bool c, bool d, bool e, bool f,
                   bool g, bool h, bool i, bool j) {
  return a && b && c && d && e && f && g && h && i && j;
}

} // namespace linkpoint::avcache
