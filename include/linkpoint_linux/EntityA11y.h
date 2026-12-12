/* Mirror cycle 477: PR #182 inline entity-qualified controls,
 * non-color status badges, geometric radar markers. Qt-free
 * exact contract, translated to Linux desktop (AT-SPI).
 * Android origin: merge 97ce9b903bce4328a74f01fa5f96c7215f3e6da1
 * (PR #182), parents e8b0e8345c960059c8ef5822f6d5e376d58d603c +
 * 9709e37b1b4a511098914343d2b4bfbc29ad86e9, 19 files +1342/-376,
 * read exact via PAT (gh.py GET commits, GH_LIMIT=10000000;
 * compare e8b0e834...d92d55df truncated at 1000000, re-read).
 * Bounded chunk of e8b0e834..d92d55df: PR #292 BoM/ARC cache,
 * PR #235 design-token codegen, PR #304 SSA shape save/bake,
 * PR #259 AISv3 batch/COF are QUEUED, not this cycle.
 * Credits c43/U-74 accessibility pack, c337/c370/c468 theme
 * tokens + WCAG, c472 HudSlotCoordinator contrast/min-target,
 * c464 search actions, c473/c475 inventory/Build rows.
 *
 * D-C477-1: entity label exact. formatEntityActionLabel:
 * trim action/entity/fallback; entity blank or exactly the
 * em dash "—" (after trim) falls back; resolved entity empty
 * -> clean action; clean action empty -> resolved entity;
 * action already ending with entity (case-insensitive) ->
 * action unchanged; else "<action>, <entity>". Visible label
 * is ALWAYS the prefix (WCAG 2.2 SC 2.5.3/G208) while repeat
 * row actions stay distinguishable (SC 2.4.6/G131). Linux:
 * AT-SPI accessible name = this string, visible QAction/
 * QPushButton text = clean action only; never the reverse.
 * D-C477-2: status semantics + badge exact. buildStatus
 * Semantics: name set only when trimmed label non-empty,
 * state ALWAYS set to trimmed state (even blank). Badge
 * tones NEUTRAL/PRIMARY/POSITIVE/WARNING/ERROR map accent
 * onSurfaceVariant/primary/ok/warn/error; blend 0.35 neutral
 * (tint surfaceVariant) else 0.16 (tint accent); container =
 * tint at blend alpha over surface, effectiveBg = blend
 * (surface,tint,blend); raw border outlineVariant (neutral)
 * else accent, raw text onSurface (neutral) else accent;
 * border ensured >=3.0 vs BOTH surface and effectiveBg, icon
 * >=3.0 vs effectiveBg, text >=4.5 vs effectiveBg (G207).
 * Pill: CircleShape, 1dp border, padding 8x3, spacing 4,
 * optional 14dp decorative icon, labelSmall SemiBold, 1 line
 * ellipsis, merged semantics name=label state=stateText?:
 * label. Non-color: icon+text+border+state, never hue alone
 * (SC 1.4.1/G14/G182). Linux: QLabel/QFrame pill in dock
 * rows, AT-SPI name+description; badge is NOT a target.
 * D-C477-3: entity controls exact. IconButton: min 48x48,
 * icon 20 default, spoken label on icon. ActionButton: min
 * 48x48, merged semantics name=spoken label, visible text
 * 1-line ellipsis with semantics cleared, optional 16dp
 * decorative icon + 4dp spacer; styles FILLED/TONAL/
 * OUTLINED/TEXT -> PRIMARY/TONAL/OUTLINED/TEXT variants,
 * OUTLINED default. FilterChip: minHeight 48, merged name,
 * visible label cleared, selected+showCheck -> 16dp check
 * (non-color selected cue), showCheck default true. Call
 * sites in merge: 23 icon, 13 action (+1 test guardrail),
 * 1 chip, 8 badge, 23 direct format calls outside the
 * component file (People 19, Outfits 4) across AreaSearch,
 * AssetUpload, BugReport, GridSearch, Info, Mcp, More,
 * Outfits, ParcelAdmin, People, Phototools, Presence,
 * Sound, Voice, WorldDiagnostics. ThemedToolChrome: spoken
 * name = contentDescription ?: accessibilityLabel if
 * non-blank; semantics node only if name or state present.
 * Linux: QToolButton/QPushButton/QCheckBox-chip in docks,
 * >=48 logical px targets, keyboard focus visible, AT-SPI.
 * D-C477-4: radar markers exact. Kind precedence BLOCKED
 * (muted) > FRIEND > RESIDENT, blocked wins friend+muted.
 * Geometry (canvas px): friend diamond halo half 10, inner
 * 7.5, stroke 1.25, ok fill; blocked square halo half 9,
 * inner half 7, stroke 2, cross half 4.5, outline colour;
 * resident circle halo r9, fill r7 primary; self ring r8
 * stroke 2.25 + dot r3.5. Shape legend always shown beside
 * radar (friend/resident/blocked colours). Summary: role
 * breakdown only from non-empty sets, friend count excludes
 * muted, blocked count includes friend+muted, "1 friend"/
 * "N friends", "N blocked", suffix ", <roles>"; forms
 * "Region radar: <count>[, nearest <m> <unit>[ at current
 * position| <bearing>]][, <roles>]" (role suffix after
 * nearest in observed returns; no-self/no-nearest keeps it
 * after count). Presence badge POSITIVE+check online else
 * NEUTRAL, blocked badge ERROR+Block icon "Blocked"; voice
 * Speaking PRIMARY / Muted ERROR; bug shader Compiled OK/
 * Shader error, mesh Healthy/Flagged. Linux: QPainter
 * radar in People QDockWidget, legend row, AT-SPI summary
 * as radar accessible description, mouse hover + keyboard
 * list mirror (canvas alone is never the only path).
 * D-C477-5: Linux desktop translation. QMainWindow docks
 * (People/Search/Build/Diagnostics), resizable, mouse+
 * keyboard, AT-SPI name/state, freedesktop icon theme with
 * text fallback, HiDPI logical px (48 target, not 48dp
 * copied as device px). No Compose/TalkBack shape; Voice
 * Access label-in-name becomes AT-SPI + visible-text match
 * for speech control. Contract-only: no Qt surface in src/.
 * D-C477-6: defects NOT copied. (a) Dedupe endsWith has no
 * word boundary ("Remove Alice"/"lice" dedupes) — Linux
 * requires boundary (space/comma) before dedupe, recorded
 * divergence, Android vectors still pass. (b) Empty action
 * returns bare entity (label-in-name vacuous) and blank
 * state is still published — Linux callers must pass a
 * visible action and non-blank state; contract flags both.
 * (c) Chip minHeight-only can be <48 wide; badge pill is
 * <48 tall — chip gets min width 48 on Linux, badge stays
 * non-interactive and is never counted as a target.
 * (d) Android contrast test tolerates 4.45/2.95, below its
 * own 4.5/3.0 claim — Linux asserts the full ratios.
 * (e) Avatar-row marker kind is FRIEND for every non-blocked
 * friend-row avatar (colour alone splits online/offline) —
 * Linux uses resolveMarkerKind everywhere. (f) Summary
 * roles vanish when a set is empty even if avatars match
 * the other role — kept exact, callers pass both sets. */
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <optional>
#include <set>
#include <string>
#include <vector>

namespace linkpoint::entitya11y {

inline constexpr int32_t kFiles = 19;
inline constexpr int32_t kAdditions = 1342;
inline constexpr int32_t kDeletions = 376;
inline constexpr const char* kMergeSha =
    "97ce9b903bce4328a74f01fa5f96c7215f3e6da1";
inline constexpr const char* kQueuedSha =
    "d92d55df7a0a33e9bc695bebff4e8322c852df00";
inline constexpr int32_t kMinTarget = 48;
inline constexpr int32_t kIconButtonIcon = 20;
inline constexpr int32_t kActionIcon = 16;
inline constexpr int32_t kActionIconSpacer = 4;
inline constexpr int32_t kChipCheckIcon = 16;
inline constexpr int32_t kBadgeIcon = 14;
inline constexpr int32_t kBadgeBorder = 1;
inline constexpr int32_t kBadgePadX = 8;
inline constexpr int32_t kBadgePadY = 3;
inline constexpr int32_t kBadgeSpacing = 4;
inline constexpr double kWcagText = 4.5;
inline constexpr double kWcagChrome = 3.0;
inline constexpr int32_t kCallIcon = 23;
inline constexpr int32_t kCallAction = 13;
inline constexpr int32_t kCallChip = 1;
inline constexpr int32_t kCallBadge = 8;
inline constexpr int32_t kCallFormatDirect = 23;

inline bool planOk(int32_t label, int32_t badge, int32_t controls,
                   int32_t radar, int32_t desktop, int32_t noCopy,
                   int32_t queued, int32_t credits) {
  return label && badge && controls && radar && desktop &&
         noCopy && queued && credits;
}

/* D-C477-1 */
inline std::string trim(const std::string& s) {
  size_t b = 0, e = s.size();
  while (b < e && (unsigned char)s[b] <= ' ') b++;
  while (e > b && (unsigned char)s[e - 1] <= ' ') e--;
  return s.substr(b, e - b);
}
inline bool endsWithCi(const std::string& s, const std::string& suf) {
  if (suf.size() > s.size()) return false;
  for (size_t i = 0; i < suf.size(); i++) {
    char a = s[s.size() - suf.size() + i], b = suf[i];
    if (a >= 'A' && a <= 'Z') a += 32;
    if (b >= 'A' && b <= 'Z') b += 32;
    if (a != b) return false;
  }
  return true;
}
/* exact=true reproduces Android; exact=false applies D-C477-6a
 * word-boundary dedupe (Linux shipping rule). */
inline std::string formatEntityActionLabel(
    const std::string& action,
    const std::optional<std::string>& entity,
    const std::string& fallbackEntity = "", bool exact = false) {
  std::string cleanAction = trim(action);
  std::string rawEntity = entity ? trim(*entity) : "";
  std::string resolved =
      (!rawEntity.empty() && rawEntity != "\xE2\x80\x94")
          ? rawEntity
          : trim(fallbackEntity);
  if (resolved.empty()) return cleanAction;
  if (cleanAction.empty()) return resolved;
  if (endsWithCi(cleanAction, resolved)) {
    if (exact) return cleanAction;
    size_t at = cleanAction.size() - resolved.size();
    if (at == 0 || cleanAction[at - 1] == ' ' ||
        cleanAction[at - 1] == ',')
      return cleanAction;
  }
  return cleanAction + ", " + resolved;
}
inline bool labelInNameOk(const std::string& action,
                          const std::string& spoken) {
  std::string a = trim(action);
  return !a.empty() && spoken.rfind(a, 0) == 0;
}

/* D-C477-2 */
struct StatusSemantics {
  std::optional<std::string> name;
  std::string state;
  bool statePublished = true; /* always, even blank (exact) */
};
inline StatusSemantics buildStatusSemantics(const std::string& label,
                                            const std::string& state) {
  StatusSemantics s;
  std::string clean = trim(label);
  if (!clean.empty()) s.name = clean;
  s.state = trim(state);
  return s;
}
enum class StatusBadgeTone : int32_t {
  Neutral, Primary, Positive, Warning, Error
};
enum class EntityActionStyle : int32_t {
  Filled, Tonal, Outlined, Text
};
inline int32_t variantFor(EntityActionStyle s) {
  /* PRIMARY=0 TONAL=1 OUTLINED=2 TEXT=3 */
  return (int32_t)s;
}
struct Rgb { int32_t r, g, b; };
inline bool operator==(Rgb a, Rgb b) {
  return a.r == b.r && a.g == b.g && a.b == b.b;
}
inline double linearChannel(int32_t v) {
  double c = v / 255.0;
  return c <= 0.03928 ? c / 12.92
                      : std::pow((c + 0.055) / 1.055, 2.4);
}
inline double luminance(Rgb c) {
  return 0.2126 * linearChannel(c.r) +
         0.7152 * linearChannel(c.g) +
         0.0722 * linearChannel(c.b);
}
inline double contrastRatio(Rgb a, Rgb b) {
  double la = luminance(a), lb = luminance(b);
  return (std::max(la, lb) + 0.05) / (std::min(la, lb) + 0.05);
}
inline Rgb blend(Rgb bg, Rgb fg, double f) {
  auto m = [&](int32_t x, int32_t y) {
    return (int32_t)std::lround(x + (y - x) * f);
  };
  return {m(bg.r, fg.r), m(bg.g, fg.g), m(bg.b, fg.b)};
}
inline Rgb ensureMinContrast(Rgb fg, Rgb bg, double minRatio) {
  if (contrastRatio(fg, bg) >= minRatio) return fg;
  Rgb black{0, 0, 0}, white{255, 255, 255};
  Rgb end = contrastRatio(black, bg) >= contrastRatio(white, bg)
                ? black : white;
  for (int32_t i = 1; i <= 256; i++) {
    Rgb c = blend(fg, end, i / 256.0);
    if (contrastRatio(c, bg) >= minRatio) return c;
  }
  return end;
}
inline Rgb ensureMinContrastAgainstBoth(Rgb fg, Rgb bg1, Rgb bg2,
                                        double minRatio) {
  auto score = [&](Rgb c) {
    return std::min(contrastRatio(c, bg1), contrastRatio(c, bg2));
  };
  if (score(fg) >= minRatio) return fg;
  Rgb best = fg;
  double bestScore = score(fg);
  for (Rgb end : {Rgb{0, 0, 0}, Rgb{255, 255, 255}}) {
    for (int32_t i = 1; i <= 256; i++) {
      Rgb c = blend(fg, end, i / 256.0);
      if (score(c) > bestScore) { bestScore = score(c); best = c; }
      if (bestScore >= minRatio) return best;
    }
  }
  return best;
}
struct BadgePalette {
  Rgb surface, surfaceVariant, onSurface, onSurfaceVariant;
  Rgb primary, error, ok, warn, outlineVariant;
};
struct StatusBadgeColors {
  Rgb effectiveBackground, containerTint, border, icon, text;
  double blendFraction;
  bool containerIsAlphaTint = true;
};
inline StatusBadgeColors resolveStatusBadgeColors(
    StatusBadgeTone tone, const BadgePalette& p) {
  Rgb accent = tone == StatusBadgeTone::Neutral ? p.onSurfaceVariant
      : tone == StatusBadgeTone::Primary ? p.primary
      : tone == StatusBadgeTone::Positive ? p.ok
      : tone == StatusBadgeTone::Warning ? p.warn : p.error;
  bool neutral = tone == StatusBadgeTone::Neutral;
  double f = neutral ? 0.35 : 0.16;
  Rgb tint = neutral ? p.surfaceVariant : accent;
  Rgb eff = blend(p.surface, tint, f);
  StatusBadgeColors c;
  c.effectiveBackground = eff;
  c.containerTint = tint;
  c.blendFraction = f;
  c.border = ensureMinContrastAgainstBoth(
      neutral ? p.outlineVariant : accent, p.surface, eff,
      kWcagChrome);
  c.icon = ensureMinContrast(accent, eff, kWcagChrome);
  c.text = ensureMinContrast(neutral ? p.onSurface : accent, eff,
                             kWcagText);
  return c;
}

/* D-C477-3 control plans */
struct ControlPlan {
  int32_t minWidth, minHeight, iconSize;
  bool mergedSemantics, visibleTextCleared, decorativeIcon;
};
inline ControlPlan iconButtonPlan(int32_t iconSize = kIconButtonIcon) {
  return {kMinTarget, kMinTarget, iconSize, false, false, false};
}
inline ControlPlan actionButtonPlan(bool hasIcon) {
  return {kMinTarget, kMinTarget, hasIcon ? kActionIcon : 0,
          true, true, hasIcon};
}
inline ControlPlan filterChipPlan(bool selected, bool showCheck) {
  /* Linux minWidth 48 per D-C477-6c; Android minHeight only. */
  return {kMinTarget, kMinTarget,
          (selected && showCheck) ? kChipCheckIcon : 0,
          true, true, selected && showCheck};
}
inline std::optional<std::string> toolChromeName(
    const std::optional<std::string>& contentDescription,
    const std::optional<std::string>& accessibilityLabel) {
  if (contentDescription) return contentDescription;
  if (accessibilityLabel && !trim(*accessibilityLabel).empty())
    return accessibilityLabel;
  return std::nullopt;
}

/* D-C477-4 radar */
enum class RadarMarkerKind : int32_t { Friend, Blocked, Resident };
inline RadarMarkerKind resolveMarkerKind(
    const std::string& id, const std::set<std::string>& friends,
    const std::set<std::string>& muted) {
  if (muted.count(id)) return RadarMarkerKind::Blocked;
  if (friends.count(id)) return RadarMarkerKind::Friend;
  return RadarMarkerKind::Resident;
}
struct MarkerGeometry {
  double halo, inner, stroke, cross;
  int32_t shape; /* 0 diamond 1 square-cross 2 circle */
};
inline MarkerGeometry markerGeometry(RadarMarkerKind k) {
  if (k == RadarMarkerKind::Friend) return {10, 7.5, 1.25, 0, 0};
  if (k == RadarMarkerKind::Blocked) return {9, 7, 2, 4.5, 1};
  return {9, 7, 0, 0, 2};
}
struct Nearby { std::string id; double x, y, z; };
inline std::string roleBreakdown(
    const std::vector<Nearby>& nearby,
    const std::set<std::string>& friends,
    const std::set<std::string>& muted) {
  std::string out;
  if (!friends.empty()) {
    int32_t n = 0;
    for (auto& a : nearby)
      if (friends.count(a.id) && !muted.count(a.id)) n++;
    if (n > 0) out = n == 1 ? "1 friend"
                             : std::to_string(n) + " friends";
  }
  if (!muted.empty()) {
    int32_t n = 0;
    for (auto& a : nearby) if (muted.count(a.id)) n++;
    if (n > 0) {
      if (!out.empty()) out += ", ";
      out += std::to_string(n) + " blocked";
    }
  }
  return out;
}
inline const char* bearing8(double dx, double dy) {
  double deg = std::atan2(dx, dy) * 180.0 / 3.141592653589793;
  if (deg < 0) deg += 360;
  static const char* names[] = {"North", "North-East", "East",
      "South-East", "South", "South-West", "West", "North-West"};
  return names[(int32_t)std::lround(deg / 45.0) % 8];
}
inline std::string summarizeRadar(
    const std::string& countLabel,
    const std::vector<Nearby>& nearby,
    const std::optional<std::array<double, 3>>& self,
    const std::set<std::string>& friends,
    const std::set<std::string>& muted) {
  std::string roles = roleBreakdown(nearby, friends, muted);
  std::string suffix = roles.empty() ? "" : ", " + roles;
  std::string base = "Region radar: " + countLabel;
  if (!self || nearby.empty()) return base + suffix;
  const Nearby* nearest = nullptr;
  double best = 1e30;
  for (auto& a : nearby) {
    double dx = a.x - (*self)[0], dy = a.y - (*self)[1],
           dz = a.z - (*self)[2];
    double d = std::sqrt(dx * dx + dy * dy + dz * dz);
    if (d < best) { best = d; nearest = &a; }
  }
  int64_t meters = std::llround(best);
  std::string near = ", nearest " + std::to_string(meters) +
                     (meters == 1 ? " meter" : " meters");
  double dx = nearest->x - (*self)[0],
         dy = nearest->y - (*self)[1];
  if (dx == 0 && dy == 0)
    return base + near + " at current position" + suffix;
  return base + near + " " + bearing8(dx, dy) + suffix;
}

}  // namespace linkpoint::entitya11y
