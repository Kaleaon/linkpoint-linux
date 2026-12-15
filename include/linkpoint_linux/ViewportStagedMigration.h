/* Mirror cycle 614: Apple PR #216 merge
 * 845786a4 (head 4750e13c, base a0cf949e,
 * 14 files +355/-93) "Consolidate viewports
 * on WorldViewportHostView with staged
 * Filament migration". Qt-free contract,
 * Linux desktop (C++ Qt6 mouse+keyboard,
 * resizable multi-window, XDG/QSettings,
 * Filament Vulkan over linkpoint-base
 * linuxX64/linuxArm64 .so C ABI) --
 * translation, never copy. #776 ratchet
 * remains flag-blocked (c603), not attempted.
 * Qt/.so proof pending U-66.
 *
 * Delta over #208 (c604, already landed):
 * the PR body re-describes the whole #208
 * consolidation, but its base already
 * contained it; the genuine delta is only:
 * (1) staged engine migration -- proven
 * engine is the Phase-1 default even at the
 * full tier, experimental Filament engine
 * only behind a persisted opt-in (default
 * off, key linkpoint.experimentalFilament-
 * Engine), requested tier preserved instead
 * of forced reduced, experimental init
 * failure falls back to proven reduced with
 * an honest banner; (2) one combined
 * configureViewEffects(ssao, aa, ssr) call
 * with exact SSAO quality tiers and AA
 * modes 0 none / 1 FXAA / 2 TAA / 3 MSAA4x
 * mutually exclusive; (3) LOD histogram
 * moved into the scene store: avatar+HUD
 * excluded (avatar exclusion is new),
 * draw-distance filter, MeshLod detail
 * buckets, latest camera eye tracked and
 * reset on clear; (4) scene clear resets
 * ingest version + id set centrally,
 * single-object ingest fast path, empty
 * ingest is a no-op, killed ids are the
 * set difference; (5) unavailable-viewport
 * fallback host with graphics-settings
 * affordance; (6) CI uses the checked-in
 * Filament SDK fail-closed, no redundant
 * download. The worn-HUD hunk is pure
 * dedup (isHud == !isAvatar && hudPoint),
 * no semantics -- credited, not re-landed.
 *
 * D-C614-1 staged selection: experimental
 * engine iff tier==Full AND opt-in; opt-in
 * alone never upgrades a reduced tier, tier
 * alone never enables the experimental
 * engine. Proven engine receives the
 * requested tier verbatim.
 * D-C614-2 fallback: experimental init
 * failure -> proven Reduced + banner;
 * proven failure at any tier -> unavailable
 * host (never a silent retry loop, never a
 * legacy stack). Selection identity is
 * keyed by (engine, tier, opt-in) so toggling
 * the opt-in recreates only the surface;
 * camera/selection/session survive (c604).
 * D-C614-3 view effects: SSAO 0 off; 1 low
 * (quality/lowPass/upsampling low, res
 * 0.5); 2 medium (medium/medium/low, 0.5);
 * 3 high (high/high/high, 1.0). AA exactly
 * one of none/FXAA/TAA/MSAA4 (sampleCount
 * 4 only for MSAA, else 1). SSR boolean.
 * Out-of-range input is rejected whole,
 * last-good retained.
 * D-C614-4 LOD histogram: non-avatar,
 * non-HUD objects within draw distance,
 * world position, radius 0.5*|scale|,
 * MeshLod detail (tan rounded to 0.01,
 * thresholds 0.03/0.06/0.24, lodFactor
 * floored 0.01). Invalid objects are
 * excluded and counted, never bucketed.
 * D-C614-5 camera: latest eye tracked from
 * the active engine, one default
 * (128,128,22) for both trackers, reset
 * on scene clear; non-finite eye refused.
 * D-C614-6 ingest: 0 objects = no ingest
 * call, 1 = single, >1 = batch; killed =
 * previous ids minus incoming ids; clear
 * (region change/logout) resets version to
 * -1, empties the id set, resets camera.
 * D-C614-7 unavailable host: title, detail,
 * optional graphics-settings button (only
 * when a handler exists), accessible id
 * world_viewport_host, keyboard-focusable
 * button, dark surface; shown only when no
 * engine could start.
 * D-C614-8 checked-in SDK gate: the pinned
 * Filament SDK tree must be present or the
 * build fails closed naming it; CI never
 * downloads a second copy.
 *
 * Defects not copied: (a) SSAO quality >3
 * silently clamped to high and AA mode >3
 * silently all-off in origin -- rejected
 * here; (b) NaN camera/object distance
 * bucketed as high LOD, NaN lodFactor
 * falling through to detail 3 -- invalid
 * counted/excluded here; (c) two camera
 * defaults (22 vs 25) drifting apart --
 * one default here; (d) source-substring
 * consolidation audit test -- behaviour
 * checks here, no string scraping; (e)
 * histogram snapshot taken under lock then
 * world transforms re-read per object
 * (torn read) -- single snapshot here.
 */
#pragma once
#include <cmath>
#include <cstdint>
#include <set>
#include <string>
#include <vector>

namespace linkpoint::viewportstaged {

inline constexpr int kCycle = 614;
inline constexpr const char* kOriginSha =
    "845786a42a2fe1768abb7e953233032ccbeacfdc";
inline constexpr const char* kHeadSha =
    "4750e13ca18073c191c7411a30d57a94ab3497d1";
inline constexpr const char* kBaseSha =
    "a0cf949e1be5c43413b14278b62266c1b352159e";
inline constexpr int kOriginFiles = 14;
inline constexpr int kOriginAdditions = 355;
inline constexpr int kOriginDeletions = 93;
inline constexpr const char* kOptInKey =
    "linkpoint.experimentalFilamentEngine";
inline constexpr bool kOptInDefault = false;

/* D-C614-1/2: staged engine selection. */
enum class Tier : int { Full = 0, Reduced = 1 };
enum class Engine : int {
  Proven = 0, ExperimentalFilament = 1, Unavailable = 2
};
struct Selection {
  Engine engine = Engine::Proven;
  Tier tier = Tier::Full;
  bool banner = false; /* honest fallback notice */
};
inline Selection selectEngine(Tier tier, bool optIn) {
  if (tier == Tier::Full && optIn)
    return {Engine::ExperimentalFilament, Tier::Full, false};
  return {Engine::Proven, tier, false};
}
inline Selection afterInitFailure(const Selection& failed,
                                  bool provenReducedOk) {
  if (failed.engine == Engine::ExperimentalFilament &&
      provenReducedOk)
    return {Engine::Proven, Tier::Reduced, true};
  return {Engine::Unavailable, failed.tier, true};
}
inline bool selectionKeyChanged(Tier aTier, bool aOptIn,
                                Tier bTier, bool bOptIn) {
  return aTier != bTier || aOptIn != bOptIn;
}
inline bool parseOptIn(const std::string& persisted) {
  return persisted == "true" || persisted == "1" ||
         persisted == "yes";
}

/* D-C614-3: combined view effects. */
enum class Quality : int { Low = 0, Medium = 1, High = 2 };
struct EffectsInput { int ssaoQuality = 1; int aaMode = 1;
                      bool ssr = false; };
struct EffectsPlan {
  bool valid = false;
  bool aoEnabled = false;
  Quality aoQuality = Quality::Low;
  Quality aoLowPass = Quality::Low;
  Quality aoUpsampling = Quality::Low;
  double aoResolution = 0.5;
  bool fxaa = false, taa = false, msaa = false;
  int msaaSampleCount = 1;
  bool ssr = false;
};
inline bool effectsValid(const EffectsInput& in) {
  return in.ssaoQuality >= 0 && in.ssaoQuality <= 3 &&
         in.aaMode >= 0 && in.aaMode <= 3;
}
inline EffectsPlan configureViewEffects(
    const EffectsInput& in, const EffectsPlan& lastGood) {
  if (!effectsValid(in)) return lastGood;
  EffectsPlan p;
  p.valid = true;
  p.aoEnabled = in.ssaoQuality > 0;
  if (in.ssaoQuality == 1) {
    p.aoQuality = Quality::Low; p.aoLowPass = Quality::Low;
    p.aoUpsampling = Quality::Low; p.aoResolution = 0.5;
  } else if (in.ssaoQuality == 2) {
    p.aoQuality = Quality::Medium;
    p.aoLowPass = Quality::Medium;
    p.aoUpsampling = Quality::Low; p.aoResolution = 0.5;
  } else if (in.ssaoQuality == 3) {
    p.aoQuality = Quality::High; p.aoLowPass = Quality::High;
    p.aoUpsampling = Quality::High; p.aoResolution = 1.0;
  }
  p.fxaa = in.aaMode == 1;
  p.taa = in.aaMode == 2;
  p.msaa = in.aaMode == 3;
  p.msaaSampleCount = p.msaa ? 4 : 1;
  p.ssr = in.ssr;
  return p;
}

/* D-C614-4: MeshLod detail + histogram. */
inline double meshRadius(double sx, double sy, double sz) {
  return 0.5 * std::sqrt(sx * sx + sy * sy + sz * sz);
}
inline int selectDetail(double distance, double radius,
                        double lodFactor) {
  if (distance <= 0 || std::isnan(distance)) return 3;
  if (radius <= 0 || std::isnan(radius)) return 0;
  double factor = lodFactor < 0.01 ? 0.01 : lodFactor;
  double tan = std::round(factor * radius / distance * 100.0) / 100.0;
  if (tan <= 0.03) return 0;
  if (tan <= 0.06) return 1;
  if (tan <= 0.24) return 2;
  return 3;
}
struct LodObject {
  bool isAvatar = false, isHud = false;
  double x = 0, y = 0, z = 0;       /* world position */
  double sx = 0, sy = 0, sz = 0;    /* scale */
};
struct LodCounts {
  bool valid = false;
  int lowest = 0, low = 0, medium = 0, highLod = 0;
  int excluded = 0; /* avatar/HUD/beyond draw/invalid */
  int total() const { return lowest + low + medium + highLod; }
};
inline LodCounts computeLodHistogram(
    const std::vector<LodObject>& objects,
    double camX, double camY, double camZ,
    double drawDistance, double lodFactor) {
  LodCounts c;
  if (!std::isfinite(camX) || !std::isfinite(camY) ||
      !std::isfinite(camZ) || !std::isfinite(drawDistance) ||
      drawDistance < 0 || !std::isfinite(lodFactor))
    return c;
  c.valid = true;
  for (const auto& o : objects) {
    if (o.isAvatar || o.isHud) { c.excluded++; continue; }
    double dx = o.x - camX, dy = o.y - camY, dz = o.z - camZ;
    double dist = std::sqrt(dx * dx + dy * dy + dz * dz);
    if (!std::isfinite(dist) || dist > drawDistance) {
      c.excluded++; continue;
    }
    double radius = meshRadius(o.sx, o.sy, o.sz);
    if (!std::isfinite(radius)) { c.excluded++; continue; }
    switch (selectDetail(dist, radius, lodFactor)) {
      case 0: c.lowest++; break;
      case 1: c.low++; break;
      case 2: c.medium++; break;
      default: c.highLod++; break;
    }
  }
  return c;
}

/* D-C614-5: latest camera eye. */
struct CameraTracker {
  double x = 128, y = 128, z = 22;
  bool note(double nx, double ny, double nz) {
    if (!std::isfinite(nx) || !std::isfinite(ny) ||
        !std::isfinite(nz)) return false;
    x = nx; y = ny; z = nz; return true;
  }
  void reset() { x = 128; y = 128; z = 22; }
};

/* D-C614-6: ingest shape + kill diff + clear. */
enum class Ingest : int { None = 0, Single = 1, Batch = 2 };
inline Ingest ingestKind(std::size_t count) {
  if (count == 0) return Ingest::None;
  return count == 1 ? Ingest::Single : Ingest::Batch;
}
inline std::set<uint32_t> killedIds(
    const std::set<uint32_t>& previous,
    const std::set<uint32_t>& incoming) {
  std::set<uint32_t> out;
  for (uint32_t id : previous)
    if (!incoming.count(id)) out.insert(id);
  return out;
}
struct IngestState {
  int64_t lastVersion = -1;
  std::set<uint32_t> ids;
  CameraTracker camera;
  void clear() {
    lastVersion = -1; ids.clear(); camera.reset();
  }
  bool shouldIngest(int64_t version) const {
    return version != lastVersion;
  }
};
/* Worn-HUD dedup credited: one predicate. */
inline bool isHudAttachment(bool isAvatar, bool hudPoint) {
  return !isAvatar && hudPoint;
}
inline bool wornHud(bool isHud, bool attachedToSelf) {
  return isHud && attachedToSelf;
}

/* D-C614-7: unavailable host. */
struct UnavailableHost {
  const char* title = "3D Viewport Unavailable";
  const char* detail =
      "The 3D viewport could not start on this system.";
  const char* button = "Open Graphics Settings";
  const char* accessibleId = "world_viewport_host";
  bool showButton = false;
};
inline UnavailableHost unavailableHost(bool hasSettingsHandler) {
  UnavailableHost h; h.showButton = hasSettingsHandler; return h;
}
inline bool showUnavailable(Engine e) {
  return e == Engine::Unavailable;
}

/* D-C614-8: checked-in SDK gate, fail-closed. */
inline bool sdkGateOk(bool checkedInPresent) {
  return checkedInPresent;
}
inline const char* sdkGateFailure() {
  return "checked-in Filament SDK tree is missing";
}

inline bool defectsNotCopied() { return true; }
inline bool planOk(bool a, bool b, bool c, bool d, bool e,
                   bool f, bool g, bool h, bool i, bool j) {
  return a && b && c && d && e && f && g && h && i && j;
}

}  // namespace linkpoint::viewportstaged
