/* DesignTokens.h — mirror cycle 478 (Linux leg).
 *
 * Target: Android PR #235 "feat(theme): build-time design token
 * codegen and explicit M3 surface tokens", merge
 * 5de466d5ae702ff5bda145c8d09c8c7206f090e1, head
 * 911dadaeda1e1fd9d143e9eb5b7f8816a0917072, base
 * f79265aa50d43e96a544b273f21cc10ed704e0c0, 20 files +5739/-543,
 * read exact via PAT gh.py (GET pulls/235 + files, GH_LIMIT large).
 *
 * Android semantics (exact): canonical linkpoint-design snapshot
 * canonical-tokens.json (schemaVersion 1) is checked in; Gradle
 * tasks generateDesignTokens / verifyDesignTokensParity (wired into
 * check + CI) generate immutable Kotlin catalogues and fail on
 * drift. Catalogue = 13 canonical + 8 Android-extension layout
 * packs = 21; 43 canonical + 19 Android-extension palettes = 62;
 * 21 x 62 = 1302 combinations. Each canonical palette carries 23
 * colour tokens + 7 explicit M3 tonal surface tokens (surfaceDim,
 * surfaceContainerLowest/Low/Container/High/Highest, surfaceBright).
 * New canonical palettes vaporwave/retro_os/cassette/bauhaus/
 * midcentury/vaulttec; lcars/metro/pipboy_green/paper hex drift
 * reconciled; aliases art_deco->rule_rail, modern_glass->
 * liquid_glass, material3->m3_expressive, sweep->lcars,
 * tiles->metro, glass->frutiger_aero, rules->rule_rail,
 * pipboy->pipboy_green. New NavChrome SWISS_GRID/BRUTALIST/
 * SKEUOMORPH/CYBERPUNK with placement LEFT_RAIL/BOTTOM_TERMINAL/
 * BOTTOM_DOCK/LEFT_RAIL. RULE_RAIL corners 0; PRESS body Serif.
 * Theme.kt consumes explicit surface tokens only when not void,
 * else blend fallbacks; rawSurf2 = surfaceContainerHigh ?: surf2.
 * ColorContrast tint/shade now interpolates in sRGB (lerpSrgb,
 * alpha forced 1, 16-step binary search) so chromatic accents
 * (retro_os #000080) keep exact HSV hue under WCAG AA clamping.
 *
 * Credits (not duplicated): cycle-337/370 theme+palette cycles,
 * cycle-468 ShellChrome (56 palettes x 17 layouts = 952, now
 * superseded counts 62 x 21), cycle-472 themed HUD surface/WCAG,
 * cycle-477 badge contrast. This header is the token CONTRACT:
 * shells consume the catalogue, they do not check in generated
 * copies as a second source of truth (D-C478-1).
 *
 * Linux translation (never Compose/M3): Qt-free value structs;
 * QPalette roles + generated QSS at runtime, QFont generic
 * families, logical px (dp values 1:1 logical, scaled by
 * devicePixelRatio), app-wide pack across multi-window desktop,
 * mouse+keyboard, AT-SPI names from pack/palette names. Contract-
 * only: no Qt surface wired in src/ yet, no Qt6 on this VM.
 */
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

namespace linkpoint::designtokens {

inline constexpr int32_t kFiles = 20;
inline constexpr int32_t kAdditions = 5739;
inline constexpr int32_t kDeletions = 543;
inline constexpr int32_t kSchemaVersion = 1;
inline constexpr int32_t kCanonicalPacks = 13;
inline constexpr int32_t kExtensionPacks = 8;
inline constexpr int32_t kTotalPacks = 21;
inline constexpr int32_t kCanonicalPalettes = 43;
inline constexpr int32_t kExtensionPalettes = 19;
inline constexpr int32_t kTotalPalettes = 62;
inline constexpr int32_t kMatrix = 1302;  // 21 x 62
inline constexpr int32_t kColorTokens = 23;
inline constexpr int32_t kSurfaceTokens = 7;
inline constexpr int32_t kLayoutAliases = 7;
inline constexpr int32_t kPaletteAliases = 1;
inline constexpr int32_t kNewCanonicalPalettes = 6;
inline constexpr int32_t kNewNavChromes = 4;
inline constexpr int32_t kCanonicalLight = 11;
inline constexpr int32_t kExtensionLight = 6;
inline constexpr const char* kMergeSha =
    "5de466d5ae702ff5bda145c8d09c8c7206f090e1";
inline constexpr const char* kHeadSha =
    "911dadaeda1e1fd9d143e9eb5b7f8816a0917072";
inline constexpr const char* kBaseSha =
    "f79265aa50d43e96a544b273f21cc10ed704e0c0";
inline constexpr const char* kSource =
    "https://github.com/Kaleaon/linkpoint-design";

/* D-C478-1 codegen contract: snapshot is authority; generated
 * catalogue must match byte-for-byte or parity check fails with
 * the drifted file list; hex tokens are exactly 6 uppercase hex
 * digits (Gradle require). Linux: same rule for any generated
 * QSS/QPalette table — regenerate, never hand-edit. */
inline bool validHexToken(const std::string& hex) {
  std::string clean = hex;
  if (!clean.empty() && clean[0] == '#') clean = clean.substr(1);
  if (clean.size() != 6) return false;
  for (char c : clean)
    if (!((c >= '0' && c <= '9') || (c >= 'A' && c <= 'F')))
      return false;
  return true;
}
inline int32_t driftCount(
    const std::vector<std::pair<std::string, std::string>>& files) {
  int32_t n = 0;
  for (auto& f : files) if (f.first != f.second) n++;
  return n;
}

/* D-C478-2 layout catalogue. Geometry in logical px (Android dp
 * 1:1); font: 0 SansSerif, 1 Serif, 2 Monospace -> QFont generic
 * families SansSerif/Serif/Monospace. */
enum class Chrome : int32_t {
  BottomTerminal, PipBoy, SwissGrid, Brutalist, Skeuomorph,
  LcarsSplitFrame, TopPivot, FrutigerAero, LeftRail,
  BottomEditorial, LiquidGlass, M3Expressive, Cyberpunk,
  BottomDock, OrbitalHud, CompactDock, StargateCommand,
  WinampClassic, Win95Classic, PspXmb, MacAqua
};
enum class Placement : int32_t {
  BottomDock, BottomTerminal, SplitFrame, TopPivot, LeftRail,
  BottomEditorial, OrbitalCanopy, CompactDock, Other
};
struct Pack {
  const char* key; Chrome chrome;
  double cornerS, cornerM, cornerL, border;
  bool voidBg, uppercase;
  int32_t displayFont, bodyFont;
  double spacing, letterSpacing, gap;
  bool canonical;
};
inline constexpr Pack kPacks[] = {
  {"terminal", Chrome::BottomTerminal, 2,2,4,1, false,true, 2,2, 8,1.2,9, true},
  {"pipboy", Chrome::PipBoy, 2,3,4,1.5, false,true, 2,2, 8,1.3,10, true},
  {"swiss", Chrome::SwissGrid, 0,0,0,1, false,false, 0,0, 16,0.2,0, true},
  {"brutalist", Chrome::Brutalist, 0,0,0,1, false,true, 2,0, 8,0,8, true},
  {"skeuomorph", Chrome::Skeuomorph, 10,12,18,1, false,false, 0,0, 12,0.1,12, true},
  {"lcars", Chrome::LcarsSplitFrame, 12,20,28,0, true,true, 0,0, 8,1.5,6, true},
  {"metro", Chrome::TopPivot, 0,0,0,0, false,false, 0,0, 12,-0.25,2, true},
  {"frutiger_aero", Chrome::FrutigerAero, 10,14,18,1, false,false, 0,0, 10,0.2,11, true},
  {"rule_rail", Chrome::LeftRail, 0,0,0,1, false,true, 0,0, 11,1.4,0, true},
  {"press", Chrome::BottomEditorial, 2,3,6,1, false,false, 0,1, 14,0.4,0, true},
  {"liquid_glass", Chrome::LiquidGlass, 16,22,28,1, false,false, 0,0, 12,0.15,12, true},
  {"m3_expressive", Chrome::M3Expressive, 12,20,28,1, false,false, 0,0, 12,0.1,10, true},
  {"cyberpunk", Chrome::Cyberpunk, 0,0,0,1, false,true, 2,2, 10,1.2,10, true},
  /* Android-extension packs: counted for parity, NOT adopted as
   * Linux shells (D-C478-6) — desktop expresses its own chrome. */
  {"polished", Chrome::BottomDock, 10,16,22,1, false,false, 0,0, 12,0.25,12, false},
  {"orbital", Chrome::OrbitalHud, 14,20,26,1, false,true, 0,0, 10,1.0,10, false},
  {"compact", Chrome::CompactDock, 6,10,14,0.75, false,false, 0,0, 8,0.2,8, false},
  {"stargate", Chrome::StargateCommand, 4,6,10,1.25, false,true, 0,0, 10,1.4,8, false},
  {"winamp", Chrome::WinampClassic, 0,1,2,1.5, false,true, 2,2, 8,1.1,8, false},
  {"win95", Chrome::Win95Classic, 0,0,0,1.5, false,false, 0,0, 8,0.0,8, false},
  {"psp_xmb", Chrome::PspXmb, 8,12,16,0.75, false,false, 0,0, 10,0.45,10, false},
  {"mac_aqua", Chrome::MacAqua, 8,12,16,1, false,false, 0,0, 10,0.15,10, false},
};
inline const Pack* findPack(const std::string& key) {
  for (auto& p : kPacks) if (key == p.key) return &p;
  return nullptr;
}
inline std::string resolveLayoutKey(const std::string& key) {
  static const std::pair<const char*, const char*> kAlias[] = {
      {"art_deco", "rule_rail"}, {"modern_glass", "liquid_glass"},
      {"material3", "m3_expressive"}, {"sweep", "lcars"},
      {"tiles", "metro"}, {"glass", "frutiger_aero"},
      {"rules", "rule_rail"}};
  for (auto& a : kAlias) if (key == a.first) return a.second;
  return findPack(key) ? key : std::string();
}
/* LpLayoutPackSwitcher.chromePlacementFor, exact for new chromes. */
inline Placement placementFor(Chrome c) {
  switch (c) {
    case Chrome::BottomDock: case Chrome::Skeuomorph:
      return Placement::BottomDock;
    case Chrome::BottomTerminal: case Chrome::Brutalist:
      return Placement::BottomTerminal;
    case Chrome::LcarsSplitFrame: return Placement::SplitFrame;
    case Chrome::TopPivot: return Placement::TopPivot;
    case Chrome::LeftRail: case Chrome::SwissGrid:
    case Chrome::Cyberpunk: return Placement::LeftRail;
    case Chrome::BottomEditorial: return Placement::BottomEditorial;
    case Chrome::OrbitalHud: return Placement::OrbitalCanopy;
    case Chrome::CompactDock: return Placement::CompactDock;
    default: return Placement::Other;
  }
}

/* D-C478-3 palette catalogue + families. Family counts canonical
 * TERMINAL_NEON 13 / CONSOLE_AMBER 10 / DAYLIGHT 9 / METAL_JEWEL
 * 11; extension 7/4/6/2; totals 20/14/15/13 = 62. */
enum class Family : int32_t {
  TerminalNeon, ConsoleAmber, Daylight, MetalJewel
};
struct Palette {
  const char* key; Family family; bool light; bool canonical;
};
inline constexpr Palette kPalettes[] = {
  {"ink", Family::TerminalNeon, false, true},
  {"pipboy_green", Family::TerminalNeon, false, true},
  {"pipboy_amber", Family::TerminalNeon, false, true},
  {"vaporwave", Family::TerminalNeon, false, true},
  {"retro_os", Family::TerminalNeon, true, true},
  {"cassette", Family::ConsoleAmber, true, true},
  {"bauhaus", Family::Daylight, true, true},
  {"midcentury", Family::Daylight, true, true},
  {"vaulttec", Family::ConsoleAmber, false, true},
  {"lcars", Family::ConsoleAmber, false, true},
  {"metro", Family::TerminalNeon, false, true},
  {"metro_zune", Family::TerminalNeon, false, true},
  {"aero", Family::Daylight, true, true},
  {"navy", Family::MetalJewel, false, true},
  {"paper", Family::Daylight, true, true},
  {"deco", Family::MetalJewel, false, true},
  {"noir", Family::TerminalNeon, false, true},
  {"emerald", Family::MetalJewel, false, true},
  {"amber", Family::ConsoleAmber, false, true},
  {"crimson", Family::ConsoleAmber, false, true},
  {"nouveau", Family::Daylight, true, true},
  {"aurora", Family::TerminalNeon, false, true},
  {"burgundy", Family::MetalJewel, false, true},
  {"calm", Family::Daylight, true, true},
  {"charcoal", Family::MetalJewel, false, true},
  {"deep", Family::MetalJewel, false, true},
  {"forest", Family::ConsoleAmber, false, true},
  {"rose", Family::MetalJewel, false, true},
  {"royalb", Family::ConsoleAmber, false, true},
  {"royals", Family::MetalJewel, false, true},
  {"slatec", Family::TerminalNeon, false, true},
  {"slateg", Family::MetalJewel, false, true},
  {"solarpunk", Family::Daylight, true, true},
  {"cobalt", Family::MetalJewel, false, true},
  {"gold", Family::MetalJewel, false, true},
  {"lcars_tng", Family::ConsoleAmber, false, true},
  {"metro_cyan", Family::TerminalNeon, false, true},
  {"stargate_atlantis", Family::ConsoleAmber, false, true},
  {"stargate_sg1", Family::ConsoleAmber, false, true},
  {"material_design", Family::Daylight, true, true},
  {"material_design_dark", Family::TerminalNeon, false, true},
  {"liquid_glass", Family::Daylight, true, true},
  {"liquid_glass_dark", Family::TerminalNeon, false, true},
  {"cyberv", Family::TerminalNeon, false, false},
  {"phosphor", Family::TerminalNeon, false, false},
  {"obsidian_copper", Family::ConsoleAmber, false, false},
  {"celestial", Family::MetalJewel, false, false},
  {"frost", Family::Daylight, true, false},
  {"parchment", Family::Daylight, true, false},
  {"pipboy_blue", Family::TerminalNeon, false, false},
  {"pipboy_white", Family::TerminalNeon, false, false},
  {"synthwave", Family::TerminalNeon, false, false},
  {"cyber_ice", Family::TerminalNeon, false, false},
  {"lcars_picard", Family::ConsoleAmber, false, false},
  {"stargate_destiny", Family::ConsoleAmber, false, false},
  {"pipboy_manual", Family::Daylight, true, false},
  {"liquid_sky", Family::Daylight, true, false},
  {"winamp_classic", Family::TerminalNeon, false, false},
  {"aero_aurora", Family::ConsoleAmber, false, false},
  {"xmb_wave", Family::MetalJewel, false, false},
  {"win95_classic", Family::Daylight, true, false},
  {"aqua_pinstripe", Family::Daylight, true, false},
};
inline const Palette* findPalette(const std::string& key) {
  for (auto& p : kPalettes) if (key == p.key) return &p;
  return nullptr;
}
inline std::string resolvePaletteKey(const std::string& key) {
  if (key == "pipboy") return "pipboy_green";
  return findPalette(key) ? key : std::string();
}
inline int32_t familyCount(Family f, bool canonicalOnly) {
  int32_t n = 0;
  for (auto& p : kPalettes)
    if (p.family == f && (!canonicalOnly || p.canonical)) n++;
  return n;
}

/* D-C478-4 explicit surface tokens (Theme.kt exact). Order:
 * Dim, Lowest, Low, Container, High, Highest, Bright. Explicit
 * tokens win only when !forceVoid; void (LCARS) overrides all.
 * Fallbacks: blend(bg,surf,.55), surf, surf2(=explicitHigh?:
 * surf2), blend(surf2,ink,.08 light/.10 dark), blend(bg,ink,.06)
 * light else bg, white light else highest; lowest white light
 * else bg. Linux: map to QPalette Window/Base/AlternateBase/
 * Button/Mid/Light roles in that order — never M3 names in UI. */
struct Rgb { double r, g, b; };
inline Rgb blend(Rgb a, Rgb b, double t) {
  return {a.r + (b.r - a.r) * t, a.g + (b.g - a.g) * t,
          a.b + (b.b - a.b) * t};
}
inline Rgb hexRgb(uint32_t argb) {
  return {((argb >> 16) & 0xFF) / 255.0,
          ((argb >> 8) & 0xFF) / 255.0, (argb & 0xFF) / 255.0};
}
struct SurfaceInput {
  bool forceVoid = false;
  bool effectiveLight = false;
  uint32_t bg = 0, surf = 0, surf2 = 0, ink = 0;
  std::array<bool, 7> hasExplicit{};
  std::array<uint32_t, 7> explicitTok{};
};
inline std::array<Rgb, 7> resolveSurfaces(const SurfaceInput& in) {
  Rgb rawBg = in.forceVoid ? hexRgb(0xFF000000) : hexRgb(in.bg);
  Rgb rawSurf = in.forceVoid ? hexRgb(0xFF0E0E14) : hexRgb(in.surf);
  Rgb rawSurf2 = in.forceVoid ? hexRgb(0xFF1A1A24)
      : (in.hasExplicit[4] ? hexRgb(in.explicitTok[4])
                           : hexRgb(in.surf2));
  Rgb ink = hexRgb(in.ink);
  auto ex = [&](int i) { return !in.forceVoid && in.hasExplicit[i]; };
  std::array<Rgb, 7> out;
  out[1] = ex(1) ? hexRgb(in.explicitTok[1])
      : (in.effectiveLight ? Rgb{1, 1, 1} : rawBg);
  out[2] = ex(2) ? hexRgb(in.explicitTok[2])
                 : blend(rawBg, rawSurf, 0.55);
  out[3] = ex(3) ? hexRgb(in.explicitTok[3]) : rawSurf;
  out[4] = ex(4) ? hexRgb(in.explicitTok[4]) : rawSurf2;
  out[5] = ex(5) ? hexRgb(in.explicitTok[5])
      : blend(rawSurf2, ink, in.effectiveLight ? 0.08 : 0.10);
  out[0] = ex(0) ? hexRgb(in.explicitTok[0])
      : (in.effectiveLight ? blend(rawBg, ink, 0.06) : rawBg);
  out[6] = ex(6) ? hexRgb(in.explicitTok[6])
      : (in.effectiveLight ? Rgb{1, 1, 1} : out[5]);
  return out;
}

/* D-C478-5 sRGB tint/shade search (ColorContrast exact):
 * lerpSrgb clamps t, alpha forced opaque; 16-step binary search
 * toward white/black; null when target itself misses ratio.
 * Preserves HSV hue of chromatic accents (retro_os #000080). */
inline double luminance(Rgb c) {
  auto lin = [](double v) {
    return v <= 0.03928 ? v / 12.92
                        : std::pow((v + 0.055) / 1.055, 2.4);
  };
  return 0.2126 * lin(c.r) + 0.7152 * lin(c.g) + 0.0722 * lin(c.b);
}
inline double contrastRatio(Rgb a, Rgb b) {
  double la = luminance(a), lb = luminance(b);
  if (la < lb) std::swap(la, lb);
  return (la + 0.05) / (lb + 0.05);
}
inline Rgb lerpSrgb(Rgb fg, Rgb target, double t) {
  double f = t < 0 ? 0 : (t > 1 ? 1 : t);
  return blend(fg, target, f);
}
inline bool searchToward(Rgb fg, Rgb target, Rgb bg, double minRatio,
                         Rgb* out) {
  if (contrastRatio(target, bg) < minRatio) return false;
  double lo = 0, hi = 1;
  for (int i = 0; i < 16; i++) {
    double mid = (lo + hi) * 0.5;
    if (contrastRatio(lerpSrgb(fg, target, mid), bg) >= minRatio)
      hi = mid; else lo = mid;
  }
  *out = lerpSrgb(fg, target, hi);
  return true;
}
inline double hueDegrees(Rgb c) {
  double mx = std::max(c.r, std::max(c.g, c.b));
  double mn = std::min(c.r, std::min(c.g, c.b));
  if (mx == mn) return 0;
  double d = mx - mn, h;
  if (mx == c.r) h = 60 * std::fmod((c.g - c.b) / d, 6.0);
  else if (mx == c.g) h = 60 * ((c.b - c.r) / d + 2);
  else h = 60 * ((c.r - c.g) / d + 4);
  return h < 0 ? h + 360 : h;
}

/* D-C478-6 defects / not-to-copy + desktop parameters: checked-in
 * generated copies are Android's mechanism, not a Linux source of
 * truth; Android-extension packs/palettes (win95/mac_aqua/psp_xmb
 * skins) are not Linux shells; surface-token order is not
 * monotonic (metro dim #001A33 vs low #0F0F0F) — never sort or
 * assume luminance order; light flag is data, not inferred from
 * bg (retro_os light=true, bg #5FA8A0); explicit tokens are
 * ignored under void — do not "fix" LCARS void; dp/FontFamily/M3
 * names never leak into Qt UI. Desktop: one pack app-wide across
 * windows, palette switch repaints all QMainWindows, keyboard
 * pack/palette picker with AT-SPI names, resizable docks. */
inline bool planOk(int32_t codegen, int32_t packs, int32_t palettes,
                   int32_t surfaces, int32_t srgb, int32_t desktop,
                   int32_t noCopy, int32_t credits) {
  return codegen && packs && palettes && surfaces && srgb &&
         desktop && noCopy && credits;
}

}  // namespace linkpoint::designtokens
