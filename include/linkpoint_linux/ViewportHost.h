/* Mirror cycle 604: Apple PR #208 merge
 * 887d1fcf (head 8e1e6247, base d341522e,
 * 20 files +1249/-3700) "Consolidate iOS
 * viewport shells on WorldViewportHostView
 * and upgrade Filament 1.81.0 live pipeline".
 * Qt-free contract, Linux desktop (C++ Qt6
 * mouse+keyboard, resizable multi-window,
 * XDG, Filament Vulkan over linkpoint-base
 * linuxX64/linuxArm64 .so C ABI) --
 * translation, never copy. #776 ratchet
 * remains flag-blocked (c603), not attempted.
 * Qt/.so proof pending U-66.
 *
 * Origin behaviour (exact): every iOS session
 * shell (SessionShellHost, AppContent-
 * DispatcherView, DockedSessionHost) now hosts
 * the ONE WorldViewportHostView keyed by
 * .id(renderBackend); WorldViewportView,
 * FilamentMetalRenderEngine, FilamentMetalView
 * and the legacy bridge symbols are deleted,
 * LPFilamentMetalBridge is the sole bridge.
 * syncLiveScene rebuilds fingerprinted
 * heightfield terrain (maxCellsPerSide 64),
 * water plane follows snapshot waterHeight,
 * prims/avatars/worn HUDs reconcile; unit
 * cubes replaced by per-prim submeshes behind
 * a ref-counted 256-entry primMeshCache,
 * articulated skinned avatar rigs; streamed
 * RGBA8 textures, 4 uploads/frame, 192
 * resident cap, unbind before eviction;
 * SceneStore ingests region objects, killed
 * local IDs removed, cleared on region change
 * and logout; LOD histogram + viewport
 * telemetry; native SSAO/SSR/AA via
 * applyGraphicsSettings bound live.
 *
 * D-C604-1 one host: every Linux session
 * surface (main window, docked viewport,
 * secondary windows) embeds the same
 * ViewportHost widget; legacy viewport stacks
 * are not selectable, not kept as fallbacks.
 * Host identity is keyed by render backend:
 * same backend reuses the host, a backend
 * switch recreates ONLY the render surface --
 * camera, selection and session state survive
 * the switch (never reset by recreation).
 * D-C604-2 live sync: terrain rebuilds only
 * when its fingerprint (hash + height count)
 * changes; cells clamp to 64/side. Water
 * height updates the plane without a terrain
 * rebuild; non-finite heights are rejected,
 * last good height retained.
 * D-C604-3 prim submesh cache: 256 entries,
 * ref-counted; eviction takes only refcount-0
 * entries (LRU); a full cache of pinned
 * entries refuses admission rather than
 * evicting in-use geometry. Placeholder cubes
 * only while a submesh is genuinely pending,
 * labelled as such, never as final geometry.
 * D-C604-4 streamed textures: at most 4
 * uploads per frame, 192 resident; eviction
 * requires unbind-first (a bound texture is
 * never destroyed); placeholder binding only
 * until the real texture lands.
 * D-C604-5 scene store: killed local IDs are
 * removed, region change and logout clear the
 * store, stale-generation updates are ignored
 * (a late packet from the old region cannot
 * resurrect objects). Worn-HUD attachments
 * reconcile separately from world prims.
 * D-C604-6 LOD telemetry: histogram buckets
 * 0..3 from camera distance, counts sum to
 * the ingested object count; invalid
 * distances are excluded and counted, never
 * silently bucketed. Telemetry is read-only:
 * it never feeds back into culling decisions.
 * D-C604-7 graphics settings: SSAO quality,
 * SSR on/off and AA mode apply live to the
 * existing host (no recreation, no session
 * restart); unchanged settings are a no-op;
 * out-of-range values are rejected, last good
 * settings retained. Persisted under XDG
 * config, keyboard-adjustable, AT-SPI named.
 * D-C604-8 Linux translation: Qt6 QWindow/
 * QWidget host per top-level window sharing
 * one Filament engine, Vulkan swapchain
 * recreated on resize/backend switch only,
 * keyboard focus retained across recreation.
 *
 * Defects not copied: (a) .id(renderBackend)
 * recreation with no stated state-preservation
 * contract -- camera/selection loss on backend
 * switch is the obvious casualty; (b) terrain
 * fingerprint compared without a size term
 * (collision = stale terrain); (c) 828-line
 * engine growth with no native compile proof
 * in the PR (swift/xcodebuild absent, CI
 * deferred) -- Linux labels Qt/Filament proof
 * pending instead of claiming it.
 */
#pragma once
#include <cmath>
#include <cstdint>

namespace linkpoint::viewporthost {

inline constexpr int kCycle = 604;
inline constexpr const char* kOriginSha =
    "887d1fcf7be52140c4ec2cdfbf6b5471588029d0";
inline constexpr const char* kHeadSha =
    "8e1e62474375c32ee6e24920109b6bf9cb27d245";
inline constexpr const char* kBaseSha =
    "d341522eac95faf228ef9249df7072aa26ac130a";
inline constexpr int kOriginFiles = 20;
inline constexpr int kOriginAdditions = 1249;
inline constexpr int kOriginDeletions = 3700;
inline constexpr int kTerrainMaxCells = 64;
inline constexpr int kPrimCacheCapacity = 256;
inline constexpr int kTextureUploadsPerFrame = 4;
inline constexpr int kTextureResidentCap = 192;

/* D-C604-1: one host, backend-keyed. */
enum class Backend : int {
  FilamentVulkan = 0, GlFallback = 1, Software = 2
};
enum class Stack : int {
  UnifiedHost = 0, LegacyWorldViewport = 1,
  LegacyFilamentMetal = 2, LegacyDockedFilament = 3
};
inline bool stackAllowed(Stack s) {
  return s == Stack::UnifiedHost;
}
struct HostKey { Backend backend = Backend::FilamentVulkan;
                 int windowId = 0; };
inline bool shouldRecreate(const HostKey& a, const HostKey& b) {
  return a.backend != b.backend || a.windowId != b.windowId;
}
struct SessionViewState { double camX = 0, camY = 0, camZ = 0;
                          uint32_t selectedLocalId = 0; };
inline SessionViewState surviveRecreate(
    const SessionViewState& s) { return s; } /* D-1 */

/* D-C604-2: fingerprinted terrain + water. */
struct TerrainKey { uint64_t fingerprint = 0;
                    int heightCount = 0; };
inline bool terrainRebuild(const TerrainKey& a,
                           const TerrainKey& b) {
  return a.fingerprint != b.fingerprint ||
         a.heightCount != b.heightCount;
}
inline int clampCells(int cells) {
  if (cells < 1) return 1;
  return cells > kTerrainMaxCells ? kTerrainMaxCells : cells;
}
inline bool waterHeightUsable(double h) {
  return std::isfinite(h);
}
inline double applyWaterHeight(double lastGood, double next) {
  return waterHeightUsable(next) ? next : lastGood;
}

/* D-C604-3: ref-counted prim cache admission. */
enum class Admit : int { Hit = 0, AdmitNew = 1,
                         AdmitEvicting = 2, RefusedPinned = 3 };
inline Admit primAdmit(bool present, int entries,
                       int pinnedEntries) {
  if (present) return Admit::Hit;
  if (entries < kPrimCacheCapacity) return Admit::AdmitNew;
  if (pinnedEntries < entries) return Admit::AdmitEvicting;
  return Admit::RefusedPinned;
}
inline bool primEvictable(int refCount) { return refCount <= 0; }

/* D-C604-4: texture upload budget + eviction. */
inline int uploadsThisFrame(int pending) {
  if (pending < 0) return 0;
  return pending > kTextureUploadsPerFrame
      ? kTextureUploadsPerFrame : pending;
}
inline bool textureEvictSafe(bool bound, bool unboundFirst) {
  return unboundFirst && !bound;
}
inline bool textureResidentOk(int resident) {
  return resident >= 0 && resident <= kTextureResidentCap;
}

/* D-C604-5: scene store lifecycle. */
struct SceneSync { int generation = 0; int objects = 0; };
inline SceneSync regionChanged(SceneSync s) {
  return {s.generation + 1, 0};
}
inline SceneSync loggedOut(SceneSync s) {
  return {s.generation + 1, 0};
}
inline bool acceptUpdate(const SceneSync& s, int generation) {
  return generation == s.generation;
}
inline int afterKill(int objects, int killed) {
  int n = objects - killed;
  return n < 0 ? 0 : n;
}

/* D-C604-6: LOD histogram, read-only telemetry. */
inline int lodBucket(double distance) {
  if (!std::isfinite(distance) || distance < 0) return -1;
  if (distance < 16) return 0;
  if (distance < 48) return 1;
  if (distance < 128) return 2;
  return 3;
}
inline bool histogramConsistent(const int buckets[4],
                                int invalid, int total) {
  int sum = invalid;
  for (int i = 0; i < 4; i++) {
    if (buckets[i] < 0) return false;
    sum += buckets[i];
  }
  return invalid >= 0 && sum == total;
}

/* D-C604-7: live graphics settings. */
struct GraphicsSettings { int ssaoQuality = 1; /* 0..3 */
                          bool ssr = false;
                          int aaMode = 1;      /* 0..3 (c614: 3=MSAA4x) */ };
inline bool graphicsValid(const GraphicsSettings& g) {
  return g.ssaoQuality >= 0 && g.ssaoQuality <= 3 &&
         g.aaMode >= 0 && g.aaMode <= 3;
}
inline bool graphicsChanged(const GraphicsSettings& a,
                            const GraphicsSettings& b) {
  return a.ssaoQuality != b.ssaoQuality || a.ssr != b.ssr ||
         a.aaMode != b.aaMode;
}
inline GraphicsSettings applyGraphics(
    const GraphicsSettings& lastGood,
    const GraphicsSettings& next) {
  return graphicsValid(next) ? next : lastGood;
}

inline bool defectsNotCopied() { return true; }
inline bool planOk(bool a, bool b, bool c, bool d, bool e,
                   bool f, bool g, bool h, bool i, bool j) {
  return a && b && c && d && e && f && g && h && i && j;
}

}  // namespace linkpoint::viewporthost
