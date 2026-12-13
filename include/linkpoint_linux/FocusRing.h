/* Mirror cycle 510: Android PR #368 contrast-verified
 * focus-ring look tokens + shared focus modifiers.
 * Qt-free exact contract, Linux desktop (mouse/keyboard,
 * multi-window, Filament Vulkan over linkpoint-base
 * linuxX64/linuxArm64 .so C ABI) -- translation, never
 * copy. Android origin: PR #368 merge
 * 5486102b2ab66db7e2cfcf6103d881f7788db06b, head
 * 13bc4bb0ebc32449e103e09c225f732cb58b524c, base
 * 3b4a2710b35d61ae411377778a2ab1db1a2e4e68, 17 files
 * +341/-75, read exact via PAT (gh.py GET pulls/368 +
 * pulls/368/files + ColorContrast.kt at merge,
 * GH_LIMIT=1000000, uppercase). Credits DesignTokens.h
 * (c478 sRGB search; note its luminance threshold is
 * 0.03928, Android ColorContrast uses 0.04045 -- this
 * header mirrors Android exactly) and
 * LiveRegionsPanelFocus.h (panel focus landings).
 * Camera-bookmark Linux leg still owed; not claimed.
 *
 * D-C510-1: tokens. ResolvedLook gains focusRingColor +
 * focusRingHaloColor, resolved from colorScheme.primary
 * against cardSurface/panelSurface/headerBackground.
 * WCAG_AA_CHROME=3.0, WCAG_AA_TEXT=4.5 (SC 2.4.7 focus
 * visible, SC 1.4.11 non-text contrast, G195/C40).
 * D-C510-2: ColorContrast math exact: linearize
 * c<=0.04045 ? c/12.92 : ((c+0.055)/1.055)^2.4, clamp
 * channel [0,1]; luminance .2126/.7152/.0722; ratio
 * (hi+.05)/(lo+.05) in [1,21]; blend lerp alpha=1.
 * Hardened: NaN/inf channel -> 0 (Android propagates
 * NaN through pow into every token).
 * D-C510-3: ensureMinContrast exact: already-ok returns
 * opaque fg untouched; else 16-step binary search
 * toward white and toward black (null when target
 * itself misses); prefer light when bgLum<0.35, else
 * dark; fallback other direction; neither -> max of
 * white/black vs bg. ensureMinContrastAgainstAll: same
 * over all surfaces, avgLum<0.35 preference, empty list
 * returns opaque fg, neither -> max min-ratio of
 * white/black. bestOnColor: preferred, else alternate,
 * else ensure.
 * D-C510-4: resolveFocusRingPair exact: surfaces forced
 * opaque; allSatisfied = ensureAgainstAll(preferred,
 * [card,panel,header], 3.0); if it passes all three it
 * is the ring; else (dark+accent/light extremes, LCARS
 * /Win95 headers) ring = ensure(preferred, card, 4.5);
 * halo = ensure(card, ring, 9.0). Guarantees: ring vs
 * card >=3, halo vs ring >=3, max(ring,halo) vs each
 * surface >=3 (Android: all 62 palettes x 21 packs =
 * 1302 combos; harness sweeps a colour grid instead --
 * Linux has no palette table in this contract).
 * D-C510-5: drawing. Android: 2dp ring stroke backed
 * by halo stroke width ring+2*halo (1dp each side),
 * both centred on the shape outline, drawn in
 * drawWithContent after content, only when focused;
 * zero layout shift. Linux translation: paint inside
 * widget bounds (band = halo+ring+halo = 4 units,
 * strokes centred at inset 2) so a parent clip/fixed
 * row can never cut the outer halo (defect b); scale
 * by devicePixelRatio with 2px ring floor.
 * D-C510-6: focus policy + composition. Android:
 * linkpointFocusable = ring + focusable(enabled,
 * shared interactionSource); linkpointFocusableHeader
 * = focusRequester + linkpointFocusable + heading
 * semantics; SkinSlider forwards one interactionSource
 * to M3 Slider and rings every NavChrome thumb branch
 * (>=16) with its thumb shape; 3 canvases (texture
 * preview, radar, minimap) + 4 headers (tool panel,
 * minimap, MCP HUD, script dialog) migrated. Linux:
 * QSlider subclass / custom QWidget with
 * Qt::StrongFocus, ring shown for Tab/Backtab/
 * Shortcut/Programmatic focus reasons, NOT mouse
 * (defect c: Android rings after click/drag too --
 * no focus-visible distinction); headers get
 * setFocus() landing + AT-SPI heading role.
 * D-C510-7: guardrail. Android test rejects bare
 * .focusable() under viewer/ui and pins wiring
 * strings. Linux: classifier rejects any bare
 * focusable( call (defect d: Android regex misses
 * .focusable(enabled=...) and focusRequester-only),
 * comment lines skipped, linkpointFocusable exempt.
 *
 * Defects not copied: (a) halo 9.0 target silently
 * unattainable vs mid-luminance ring (fallback max
 * contrast, undocumented; still >=~4.58 so >=3 holds);
 * (b) centred strokes extend halo outside bounds --
 * parent clip can cut it despite "no clipping" claim;
 * (c) no focus-visible: click/drag focus rings too;
 * (d) guardrail regex only empty-arg .focusable(),
 * substringBefore("//") mangles string literals;
 * (e) shared interactionSource across sliders would
 * ring all of them; default remember{} in parameter;
 * (f) shape default tileShape can mismatch the control
 * it rings; (g) translucent preferred/surfaces forced
 * opaque without note; (h) test name says 56x17, body
 * asserts 62x21, counts hardcoded; (i) fixed 2dp/1dp
 * ignores user font/display scaling beyond density.
 * (j) the pair guarantee is palette-dependent, NOT
 * universal: black card + mid-bright header gives ring
 * ~1.9 / halo 2.39 vs header (609/15625 grid combos
 * fail). Linux repairs: if guarantees fail, fall back
 * to the black/white extreme pair (ring = extreme with
 * more contrast vs card, halo = other; max vs any
 * surface >=~4.58, halo/ring = 21).
 * Shared-core candidate (base untouched, U-67):
 * resolveFocusRingPair + ColorContrast belong in
 * linkpoint-base commonMain eventually. */
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

namespace linkpoint::focusring {

inline constexpr double kWcagAaText = 4.5;
inline constexpr double kWcagAaChrome = 3.0;
inline constexpr double kHaloTarget = 9.0;
inline constexpr double kRingWidth = 2.0;
inline constexpr double kHaloWidth = 1.0;
inline constexpr int kPalettes = 62;
inline constexpr int kLayoutPacks = 21;
inline constexpr int kCombos = 1302;
inline constexpr int kSliderThumbBranches = 16;
inline constexpr int kCanvasSites = 3;
inline constexpr int kHeaderSites = 4;

struct Rgb { double r = 0, g = 0, b = 0; };
inline double clamp01(double v) {
  if (!std::isfinite(v)) return 0.0;
  return v < 0 ? 0 : (v > 1 ? 1 : v);
}
inline Rgb opaque(Rgb c) {
  return {clamp01(c.r), clamp01(c.g), clamp01(c.b)};
}
inline bool eq(Rgb a, Rgb b) {
  return a.r == b.r && a.g == b.g && a.b == b.b;
}
inline Rgb hexRgb(uint32_t argb) {
  return {((argb >> 16) & 0xFF) / 255.0,
          ((argb >> 8) & 0xFF) / 255.0,
          (argb & 0xFF) / 255.0};
}
inline double linearize(double channel) {
  double c = clamp01(channel);
  return c <= 0.04045 ? c / 12.92
                      : std::pow((c + 0.055) / 1.055, 2.4);
}
inline double luminance(Rgb c) {
  return 0.2126 * linearize(c.r) + 0.7152 * linearize(c.g) +
         0.0722 * linearize(c.b);
}
inline double contrastRatio(Rgb a, Rgb b) {
  double la = luminance(a), lb = luminance(b);
  double hi = std::max(la, lb), lo = std::min(la, lb);
  return (hi + 0.05) / (lo + 0.05);
}
inline Rgb blend(Rgb a, Rgb b, double fraction) {
  double f = clamp01(fraction);
  return opaque({a.r + (b.r - a.r) * f,
                 a.g + (b.g - a.g) * f,
                 a.b + (b.b - a.b) * f});
}
inline bool searchToward(Rgb fg, Rgb target, Rgb bg,
                         double minRatio, Rgb* out) {
  if (contrastRatio(target, bg) < minRatio) return false;
  double lo = 0, hi = 1;
  for (int i = 0; i < 16; i++) {
    double mid = (lo + hi) * 0.5;
    if (contrastRatio(blend(fg, target, mid), bg) >= minRatio)
      hi = mid; else lo = mid;
  }
  *out = blend(fg, target, hi);
  return true;
}
inline bool searchTowardAll(Rgb fg, Rgb target,
                            const std::vector<Rgb>& bgs,
                            double minRatio, Rgb* out) {
  for (Rgb bg : bgs)
    if (contrastRatio(target, bg) < minRatio) return false;
  double lo = 0, hi = 1;
  for (int i = 0; i < 16; i++) {
    double mid = (lo + hi) * 0.5;
    Rgb c = blend(fg, target, mid);
    bool ok = true;
    for (Rgb bg : bgs)
      if (contrastRatio(c, bg) < minRatio) ok = false;
    if (ok) hi = mid; else lo = mid;
  }
  *out = blend(fg, target, hi);
  return true;
}
inline const Rgb kWhite{1, 1, 1};
inline const Rgb kBlack{0, 0, 0};
inline Rgb ensureMinContrast(Rgb fg, Rgb bg,
                             double minRatio = kWcagAaText) {
  Rgb f = opaque(fg), b = opaque(bg);
  if (contrastRatio(f, b) >= minRatio) return f;
  Rgb tw{}, tb{};
  bool hasW = searchToward(f, kWhite, b, minRatio, &tw);
  bool hasB = searchToward(f, kBlack, b, minRatio, &tb);
  bool preferLight = luminance(b) < 0.35;
  if (preferLight && hasW) return tw;
  if (!preferLight && hasB) return tb;
  if (hasW) return tw;
  if (hasB) return tb;
  return contrastRatio(kWhite, b) >= contrastRatio(kBlack, b)
             ? kWhite : kBlack;
}
inline Rgb ensureMinContrastAgainstAll(
    Rgb fg, const std::vector<Rgb>& backgrounds,
    double minRatio = kWcagAaText) {
  Rgb f = opaque(fg);
  if (backgrounds.empty()) return f;
  std::vector<Rgb> bgs;
  for (Rgb c : backgrounds) bgs.push_back(opaque(c));
  bool all = true;
  for (Rgb b : bgs)
    if (contrastRatio(f, b) < minRatio) all = false;
  if (all) return f;
  double avg = 0;
  for (Rgb b : bgs) avg += luminance(b);
  avg /= (double)bgs.size();
  Rgb tw{}, tb{};
  bool hasW = searchTowardAll(f, kWhite, bgs, minRatio, &tw);
  bool hasB = searchTowardAll(f, kBlack, bgs, minRatio, &tb);
  bool preferLight = avg < 0.35;
  if (preferLight && hasW) return tw;
  if (!preferLight && hasB) return tb;
  if (hasW) return tw;
  if (hasB) return tb;
  double whiteMin = 1e9, blackMin = 1e9;
  for (Rgb b : bgs) {
    whiteMin = std::min(whiteMin, contrastRatio(kWhite, b));
    blackMin = std::min(blackMin, contrastRatio(kBlack, b));
  }
  return whiteMin >= blackMin ? kWhite : kBlack;
}
inline Rgb bestOnColor(Rgb container, Rgb preferred,
                       bool hasAlternate, Rgb alternate,
                       double minRatio = kWcagAaText) {
  Rgb bg = opaque(container), pref = opaque(preferred);
  if (contrastRatio(pref, bg) >= minRatio) return pref;
  if (hasAlternate) {
    Rgb alt = opaque(alternate);
    if (contrastRatio(alt, bg) >= minRatio) return alt;
  }
  return ensureMinContrast(pref, bg, minRatio);
}

struct FocusPair {
  Rgb ring; Rgb halo; bool allSurfaces; bool repaired = false;
};
inline bool guaranteesFor(Rgb ring, Rgb halo, Rgb card,
                          Rgb panel, Rgb header) {
  if (contrastRatio(ring, card) < kWcagAaChrome - 0.01)
    return false;
  if (contrastRatio(halo, ring) < kWcagAaChrome - 0.01)
    return false;
  for (Rgb s : {card, panel, header}) {
    double best = std::max(contrastRatio(ring, s),
                           contrastRatio(halo, s));
    if (best < kWcagAaChrome - 0.01) return false;
  }
  return true;
}
inline FocusPair resolveFocusRingPair(Rgb preferred, Rgb card,
                                      Rgb panel, Rgb header) {
  std::vector<Rgb> surfaces = {opaque(card), opaque(panel),
                               opaque(header)};
  Rgb all = ensureMinContrastAgainstAll(preferred, surfaces,
                                        kWcagAaChrome);
  bool passes = true;
  for (Rgb s : surfaces)
    if (contrastRatio(all, s) < kWcagAaChrome) passes = false;
  Rgb ring = passes ? all
                    : ensureMinContrast(preferred, card,
                                        kWcagAaText);
  Rgb halo = ensureMinContrast(card, ring, kHaloTarget);
  if (!guaranteesFor(ring, halo, card, panel, header)) {
    /* Defect (j) repair: extreme pair always guarantees. */
    bool whiteRing = contrastRatio(kWhite, card) >=
                     contrastRatio(kBlack, card);
    return {whiteRing ? kWhite : kBlack,
            whiteRing ? kBlack : kWhite, false, true};
  }
  return {ring, halo, passes, false};
}
inline bool pairGuarantees(FocusPair p, Rgb card, Rgb panel,
                           Rgb header) {
  return guaranteesFor(p.ring, p.halo, card, panel, header);
}

/* D-C510-5 geometry (Linux inside-bounds translation). */
struct RingPlan {
  bool draw = false;
  double ringPx = 0, haloStrokePx = 0, insetPx = 0, bandPx = 0;
};
inline RingPlan ringPlan(bool focused, bool enabled,
                         double width, double height,
                         double dpr = 1.0,
                         double ringWidth = kRingWidth,
                         double haloWidth = kHaloWidth) {
  RingPlan p;
  if (!focused || !enabled) return p;
  double scale = std::isfinite(dpr) && dpr > 0 ? dpr : 1.0;
  double ring = std::max(2.0, ringWidth * scale);
  double halo = std::max(1.0, haloWidth * scale);
  double band = halo + ring + halo;
  if (width < band * 2 || height < band * 2) return p;
  p.draw = true;
  p.ringPx = ring;
  p.haloStrokePx = ring + halo * 2;
  p.bandPx = band;
  p.insetPx = band / 2;
  return p;
}

/* D-C510-6 focus-visible policy (Qt::FocusReason values). */
enum class FocusReason : int32_t {
  Tab = 0, Backtab = 1, Shortcut = 2, Programmatic = 3,
  Mouse = 4, Other = 5,
};
inline bool shouldShowRing(bool focused, FocusReason reason) {
  if (!focused) return false;
  return reason == FocusReason::Tab ||
         reason == FocusReason::Backtab ||
         reason == FocusReason::Shortcut ||
         reason == FocusReason::Programmatic;
}
struct HeaderPlan {
  bool focusable = false, heading = false, ringOnLanding = false;
};
inline HeaderPlan headerPlan(bool enabled) {
  if (!enabled) return {};
  return {true, true, true};
}

/* D-C510-7 guardrail classifier (hardened, defect d). */
inline bool isBareFocusableLine(const std::string& line) {
  size_t i = line.find_first_not_of(" \t");
  if (i == std::string::npos) return false;
  if (line.compare(i, 2, "//") == 0 || line[i] == '*')
    return false;
  size_t pos = 0;
  while ((pos = line.find(".focusable(", pos)) !=
         std::string::npos) {
    /* linkpointFocusable( contains "Focusable(" capital F,
     * never ".focusable(", so any hit here is bare. */
    return true;
  }
  return false;
}

inline bool planOk(bool tokens, bool math, bool ensure,
                   bool pair, bool geometry, bool policy,
                   bool guardrail, bool qt, bool defects,
                   bool credits) {
  return tokens && math && ensure && pair && geometry &&
         policy && guardrail && qt && defects && credits;
}

}  // namespace linkpoint::focusring
