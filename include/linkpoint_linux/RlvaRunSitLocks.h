/* Mirror cycle 591: Android PR #796 "Enforce RLVa run
 * and sit locks end-to-end (@alwaysrun, @temprun,
 * @sitground, @sittp)" merge
 * 1eac544c27780af37606c581f1a23910529f813d head
 * d365f747f1e861c03d9858f6322274f729ac47b2 base
 * a5f9cf0776d2e32738e1c674f5dca1beb1f150bb, 21f +510/-45
 * (11 locale files x5 strings + 1 unrelated
 * InventoryRepositoryTest FakeAisTransport hunk, c588).
 * Linux gap was genuine: RlvaEngine.h (c456) had
 * canSit/canUnsit/maxTouchDistance but none of the four
 * new gates; they now live there, this header is the
 * session/UI contract over them. Qt-free; Qt6 + base
 * linux .so U-66 pending, contract-only labelled.
 * D-C591-1 gates: canAlwaysRun=!alwaysrun,
 *   canTempRun=!temprun, canSitGround=!sitground;
 *   disabled engine ignores commands, all allow.
 * D-C591-2 maxSitDistance: bare @sittp = 1.5 m;
 *   @sittp:<dist> minimum finite >=0 wins across
 *   objects (0 allowed); looser later rule never
 *   weakens; releaseObject/clearAll restore; negative,
 *   NaN, Inf, unparsable ignored (Android accepted
 *   Inf -- defect not copied).
 * D-C591-3 owner-say re-evaluation: !canAlwaysRun
 *   clears persistent alwaysRun, !canTempRun clears
 *   transientRun; effectiveRun = (always&&canAlways)
 *   || (transient&&canTemp); if !effectiveRun strip
 *   FAST_AT|FAST_LEFT|FAST_UP and clear isRunning;
 *   sync SetAlwaysRun when cleared or !effective
 *   (deduped by lastSent, connected-only); AgentUpdate
 *   only when flags actually stripped (or fly cleared)
 *   and connected. Restrictions/vision publish after
 *   clearing, before effects dispatch.
 * D-C591-4 setAlwaysRun(true) under @alwaysrun=n is
 *   rejected, state unchanged, notice exactly "Always
 *   Run is restricted by RLVa"; disabling always
 *   allowed. sync effectiveRun as D-C591-3, no packet
 *   when disconnected or lastSent already effective.
 * D-C591-5 movement: allowedTransient = fast &&
 *   canTempRun; allowedAlways = alwaysRun &&
 *   canAlwaysRun; transientRunActive = allowedTransient
 *   && movingHorizontally; runActive = (allowedTransient
 *   || allowedAlways) && movingHorizontally. Autopilot
 *   fast = horizDist > 8.0 && canTempRun (temprun only;
 *   alwaysrun lock alone does not slow autopilot sprint,
 *   matching origin). Joystick runDetent likewise
 *   suppressed only by !canTempRun; TOGGLE_RUN to on
 *   guarded by canAlwaysRun, to off never guarded.
 * D-C591-6 sitOn order: connected, circuit, canSit
 *   ("Sitting is restricted by RLVa"), sittp 3D
 *   avatar->target distance > max + 1e-3 rejected
 *   ("Object is too far to sit (RLVa limit: %.1f m)"),
 *   seated&&!canUnsit ("Standing up is restricted by
 *   RLVa"). NaN/Inf/unknown distance FAILS CLOSED under
 *   a limit (Android fail-open -- defect not copied);
 *   UI chip uses the same avatar->target distance, not
 *   pick/hit distance (origin mismatch not copied).
 * D-C591-7 sitOnGround order: connected, canSit,
 *   canSitGround ("Ground sitting is restricted by
 *   RLVa"), (seated||parented)&&!canUnsit. @sit:<uuid>
 *   =force bypasses canSit+sittp only -- never
 *   connected/circuit/unsit.
 * D-C591-8 Linux UI parameters (Qt6 desktop, mouse+
 *   keyboard): Always Run toggle (both placements)
 *   enabled = !rlvaEnabled || canAlwaysRun, locked =
 *   dimmed + lock badge + stateDescription; ground-sit
 *   chip enabled = !rlvaEnabled || (canSit &&
 *   canSitGround); action-sheet Sit enabled =
 *   canSit && within sittp, inline notice row only
 *   when !seated && target && blocked; audit flags in
 *   order Fly/Always Run/Sprint/Sit/Ground sit/
 *   "Sit <= X.Xm" then pre-existing flags; emergency
 *   clear + disable RLVa ALWAYS enabled. Five string
 *   keys (en pinned below) across 11 Android locales;
 *   Linux .ts wiring pending U-66/i18n, hard-coded
 *   English audit strings not copied as final. */
#pragma once
#include <cmath>
#include <cstdio>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>
namespace linkpoint::rlvarunsit {

inline constexpr int kChangedFiles = 21;
inline constexpr int kAdditions = 510;
inline constexpr int kDeletions = 45;
inline constexpr int kLocaleFolders = 11;
inline constexpr int kNewStringKeys = 5;
inline constexpr float kBareSittpMeters = 1.5f;
inline constexpr float kSitEpsilonMeters = 1e-3f;
inline constexpr float kAutopilotFastMeters = 8.0f;
/* AgentControl FAST bits are base-owned; contract uses
 * opaque mask slots, shell maps to real bits via .so. */
inline constexpr std::uint64_t kFastAt = 1ull << 0;
inline constexpr std::uint64_t kFastLeft = 1ull << 1;
inline constexpr std::uint64_t kFastUp = 1ull << 2;
inline constexpr std::uint64_t kFastMask =
    kFastAt | kFastLeft | kFastUp;

inline constexpr std::string_view kNoticeAlwaysRun =
    "Always Run is restricted by RLVa";
inline constexpr std::string_view kNoticeSit =
    "Sitting is restricted by RLVa";
inline constexpr std::string_view kNoticeGroundSit =
    "Ground sitting is restricted by RLVa";
inline constexpr std::string_view kNoticeUnsit =
    "Standing up is restricted by RLVa";

struct RunState {
  bool alwaysRun = false;
  bool transientRun = false;
  bool isRunning = false;
  std::uint64_t controlFlags = 0;
};
struct OwnerSayResult {
  RunState state;
  bool runStateCleared = false;
  bool effectiveRun = false;
  bool syncAlwaysRun = false;
  bool sendAgentUpdate = false;
};
inline OwnerSayResult onRestrictionsChanged(
    RunState s, bool canAlways, bool canTemp,
    bool flyCleared, bool connected) {
  OwnerSayResult r;
  if (!canAlways && s.alwaysRun) {
    s.alwaysRun = false; r.runStateCleared = true; }
  if (!canTemp && s.transientRun) {
    s.transientRun = false; r.runStateCleared = true; }
  r.effectiveRun = (s.alwaysRun && canAlways) ||
                   (s.transientRun && canTemp);
  bool stripped = false;
  if (!r.effectiveRun) {
    if (s.controlFlags & kFastMask) {
      s.controlFlags &= ~kFastMask; stripped = true; }
    s.isRunning = false;
  }
  r.state = s;
  r.syncAlwaysRun = r.runStateCleared || !r.effectiveRun;
  r.sendAgentUpdate =
      connected && (stripped || flyCleared);
  return r;
}

struct SetAlwaysResult {
  bool accepted = false;
  bool alwaysRun = false;
  std::string_view notice;
};
inline SetAlwaysResult setAlwaysRun(bool enabled,
    bool current, bool canAlways) {
  if (enabled && !canAlways)
    return {false, current, kNoticeAlwaysRun};
  return {true, enabled, {}};
}
/* SetAlwaysRun packet decision: connected + changed. */
inline std::optional<bool> syncPacket(bool alwaysRun,
    bool transientRun, bool canAlways, bool canTemp,
    bool connected, std::optional<bool> lastSent) {
  bool effective = (alwaysRun && canAlways) ||
                   (transientRun && canTemp);
  if (!connected) return std::nullopt;
  if (lastSent && *lastSent == effective)
    return std::nullopt;
  return effective;
}

struct MovementResult {
  bool transientRunActive = false;
  bool fastRequested = false;
  bool runActive = false;
};
inline MovementResult movement(bool fast, bool alwaysRun,
    bool canAlways, bool canTemp, bool movingHoriz) {
  bool allowedTransient = fast && canTemp;
  bool allowedAlways = alwaysRun && canAlways;
  MovementResult r;
  r.transientRunActive = allowedTransient && movingHoriz;
  r.fastRequested = allowedTransient || allowedAlways;
  r.runActive = r.fastRequested && movingHoriz;
  return r;
}
inline bool autopilotFast(float horizDist, bool canTemp) {
  return std::isfinite(horizDist) &&
         horizDist > kAutopilotFastMeters && canTemp;
}
inline bool toggleRunAllowed(bool nextRun, bool rlvaOn,
                             bool canAlways) {
  return !nextRun || !rlvaOn || canAlways;
}

enum class SitVerdict { Allow, NotConnected, NoCircuit,
  SitLocked, TooFar, UnsitLocked, GroundLocked };
struct SitInput {
  bool connected = true;
  bool hasCircuit = true;
  bool canSit = true;
  bool canUnsit = true;
  bool seated = false;
  std::optional<float> maxSitMeters;
  std::optional<float> distanceMeters; /* avatar->target */
  bool forceSit = false;
};
inline SitVerdict sitOn(const SitInput& in) {
  if (!in.connected) return SitVerdict::NotConnected;
  if (!in.hasCircuit) return SitVerdict::NoCircuit;
  if (!in.forceSit) {
    if (!in.canSit) return SitVerdict::SitLocked;
    if (in.maxSitMeters) {
      if (!in.distanceMeters ||
          !std::isfinite(*in.distanceMeters) ||
          *in.distanceMeters >
              *in.maxSitMeters + kSitEpsilonMeters)
        return SitVerdict::TooFar;
    }
  }
  if (in.seated && !in.canUnsit)
    return SitVerdict::UnsitLocked;
  return SitVerdict::Allow;
}
inline SitVerdict sitOnGround(bool connected, bool canSit,
    bool canSitGround, bool seatedOrParented,
    bool canUnsit) {
  if (!connected) return SitVerdict::NotConnected;
  if (!canSit) return SitVerdict::SitLocked;
  if (!canSitGround) return SitVerdict::GroundLocked;
  if (seatedOrParented && !canUnsit)
    return SitVerdict::UnsitLocked;
  return SitVerdict::Allow;
}
inline std::string tooFarNotice(float maxMeters) {
  char buf[96];
  std::snprintf(buf, sizeof buf,
      "Object is too far to sit (RLVa limit: %.1f m)",
      double(maxMeters));
  return buf;
}
inline std::string_view noticeFor(SitVerdict v) {
  switch (v) {
    case SitVerdict::SitLocked: return kNoticeSit;
    case SitVerdict::GroundLocked: return kNoticeGroundSit;
    case SitVerdict::UnsitLocked: return kNoticeUnsit;
    default: return {};
  }
}

/* UI gates (D-C591-8). */
inline bool alwaysRunToggleEnabled(bool rlvaOn,
                                   bool canAlways) {
  return !rlvaOn || canAlways;
}
inline bool groundChipEnabled(bool rlvaOn, bool canSit,
                              bool canSitGround) {
  return !rlvaOn || (canSit && canSitGround);
}
inline bool actionSitEnabled(bool canSit,
    std::optional<float> maxSit,
    std::optional<float> distance) {
  if (!canSit) return false;
  if (!maxSit) return true;
  return distance && std::isfinite(*distance) &&
         *distance <= *maxSit + kSitEpsilonMeters;
}
inline bool sitNoticeRowVisible(bool seated, bool hasTarget,
                                bool sitBlocked) {
  return !seated && hasTarget && sitBlocked;
}
inline std::vector<std::string> auditFlags(bool canFly,
    bool canAlways, bool canTemp, bool canSit,
    bool canSitGround, std::optional<float> maxSit) {
  std::vector<std::string> out;
  if (!canFly) out.push_back("Fly locked");
  if (!canAlways) out.push_back("Always Run locked");
  if (!canTemp) out.push_back("Sprint locked");
  if (!canSit) out.push_back("Sit locked");
  if (!canSitGround) out.push_back("Ground sit locked");
  if (maxSit) {
    char buf[48];
    std::snprintf(buf, sizeof buf, "Sit \xE2\x89\xA4 %.1fm",
                  double(*maxSit));
    out.push_back(buf);
  }
  return out;
}
inline constexpr bool emergencyAlwaysEnabled() {
  return true;
}
/* Five new string keys, en values exact (origin). */
inline constexpr std::string_view kStringKeys[5] = {
    "world_always_run_locked_cd",
    "world_always_run_state_locked",
    "world_rlva_locked_state",
    "world_action_sit_blocked_rlva",
    "world_action_sit_blocked_rlva_max"};
inline constexpr std::string_view kStringEn[5] = {
    "Always Run locked by RLVa", "Locked by RLVa",
    "Locked by RLVa", "Sit blocked by RLVa",
    "Sit blocked by RLVa (max %1$.1f m)"};

inline bool defectsNotCopied() {
  SitInput in; in.maxSitMeters = 1.5f;
  in.distanceMeters = std::nan("");
  bool nanClosed = sitOn(in) == SitVerdict::TooFar;
  in.distanceMeters.reset();
  bool unknownClosed = sitOn(in) == SitVerdict::TooFar;
  return nanClosed && unknownClosed &&
         emergencyAlwaysEnabled() &&
         !autopilotFast(std::nan(""), true);
}
inline bool planOk(bool a, bool b, bool c, bool d, bool e,
                   bool f, bool g, bool h, bool i, bool j) {
  return a && b && c && d && e && f && g && h && i && j;
}
}  // namespace linkpoint::rlvarunsit
