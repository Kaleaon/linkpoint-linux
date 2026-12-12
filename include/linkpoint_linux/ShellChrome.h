/* Mirror cycle 468: PR #122 ShellChromeState / shell slots /
 * single-skeleton ThemedToolPanel extraction. Qt-free exact
 * contract, translated to Linux desktop parameters.
 * Android origin: merge 34ca9f657e12c16ea4b6c12e98e3ae0d9ef0a3cf,
 * head 6e7104717337a0f3e78217bec73da70e23eae13c, 9 files
 * +2249/-2702, read exact via PAT at head form (Root.kt,
 * DesignPackShells.kt, ClassicAppShells.kt,
 * ThemedToolChrome.kt, ThemedToolPanelStyleTest.kt).
 * Credits cycle-348/370 Linux NavChrome enum (values 1..17
 * below keep those numbers; the c370 design-gated panel
 * resolvers for chromes 13..17 are superseded by the exact
 * token table here) and cycle-458 localization call sites.
 * No Android Compose is copied into this shell.
 *
 * D-C468-1: state exact. ShellChromeState is one immutable
 * value: title, subtitle, balance, selectedTab (6 tabs
 * Chat/People/Radar/Map/World/More), isWide (maxWidth >=
 * 680dp), snack host, viewer host, and 5 callbacks
 * (onSelectTab, onOpenBalance, onOpenMyProfile,
 * onOpenAppearance, onLogout). Main builds ONE state plus
 * one shellContent lambda and dispatches all 17 NavChrome
 * branches as (state, content); movableContentOf keeps the
 * live WorldScreen/engine and per-screen state across shell
 * switches. Linux: one value struct handed to the
 * QMainWindow shell; content is a single QWidget/QStacked
 * page reparented (never recreated) on chrome switch, so
 * the Filament viewport and page state survive; snack ->
 * QStatusBar message + freedesktop notification for
 * persistent notices; host is an opaque session handle.
 * D-C468-2: shared slots exact, exceptions included.
 * ShellScaffoldFrame: SnackbarHost(snack), body =
 * keyboardSafeScaffoldBody (scaffold padding + consume
 * insets + IME padding + fill), bottomBar shown iff
 * present AND (!hideBottomBarOnWide || !isWide) AND
 * !imeVisible (hideOnWide defaults true), optional
 * ErrorRecoveryBanner column above weighted content.
 * 16/17 shells use it; LCARS_SPLIT_FRAME does not.
 * ShellHeaderRow: optional leading, weight-1 title column
 * (heading semantics, 1 line, ellipsis; subtitle only when
 * non-blank, 1 line ellipsis), trailing default
 * HeaderActionIcons(state); 14/17 use it (PolishedGlass,
 * M3Expressive, Win95Classic keep custom headers).
 * NavTabItem: minimumInteractive + defaultMinSize 48x48dp,
 * optional clip/background/border/chrome, selectable
 * Role.Tab, testTag nav_tab_<tab lowercase>; 16/17 use it
 * (M3Expressive keeps its Material navigation items).
 * HeaderActionIcons(state) delegates balance + 4 action
 * callbacks + host: balance pill (topbar_balance_pill,
 * Role.Button, "Refresh L$ balance and view payments"),
 * notification bell iff host non-null, appearance
 * (topbar_appearance_button, "Theme and layout"), account
 * hub (topbar_account_hub_button, presence dot
 * online/away/busy, account_hub_sheet). Linux: menu bar +
 * toolbar carry these actions (freedesktop conventions,
 * keyboard shortcuts, tooltips = content descriptions);
 * no IME exists, so the bottomBar/IME rule maps to a
 * dock/toolbar visibility rule with imeVisible=false;
 * objectName carries the test tags; QAccessible role
 * PageTab / heading via accessibleName; 48 logical px
 * minimum hit area retained for accessibility, scaled by
 * devicePixelRatio/font scaling, never raw device px.
 * D-C468-3: ThemedToolPanel single skeleton exact. Public
 * signature (title, modifier, subtitle?, accent=primary,
 * onClose?, headerActions?, content) preserved; ONE
 * Surface + Column (Row with left spine iff spine !=
 * NONE), optional top strip, header row (leading badge,
 * weight-1 heading title 1-line ellipsis, in-header
 * subtitle unless BELOW_HEADER, headerActions, close iff
 * onClose), divider rule, below-header subtitle, body
 * column (bodyPadding, spacedBy bodySpacing). Close:
 * single ToolPanelCloseButton, testTag tool_panel_close,
 * description "Close <title>", 48dp minimum; ICON_BUTTON
 * icon = closeIconSize or Material default 24dp;
 * BEVELED_SQUARE = 22dp raised bevel (1.5dp) box, icon
 * 13dp. Surface modifiers: LIQUID_GLASS liquid glass
 * (cornerLarge, alpha 0.82, refraction 0.95), PIP_BOY
 * corner brackets, WINAMP/WIN95 bevel frame 2dp,
 * FRUTIGER_AERO gloss (14dp), else none. Elevated chrome
 * (BOTTOM_DOCK, ORBITAL_HUD, FRUTIGER_AERO, MAC_AQUA,
 * M3_EXPRESSIVE) = tonal 6dp + shadow 8dp, else 0/0.
 * Linux: one QDockWidget/QFrame skeleton for every tool
 * panel (detachable, multi-window, resizable, Esc closes,
 * focus returns to invoker); tokens below drive QPalette
 * roles + stylesheet geometry, never hardcoded colours.
 * D-C468-4: panel token table exact for all 17 chromes
 * (panelChromeStyle): shape, container role+alpha, border
 * width/role+alpha, elevated, outer/top-strip, spine,
 * leading badge, header background/padding/spacing, title
 * style class/letter-spacing/weight/formatter, subtitle
 * placement/formatter/single-line, divider, close
 * style/icon size, body padding/spacing. Formatters:
 * identity, uppercase, lowercase, "[ UPPER ]",
 * diamond+uppercase; subtitle identity, uppercase, "// ".
 * Test matrix: 56 palettes x 17 layouts = 952; beveled
 * close only WINAMP/WIN95 (13dp), 18dp icon for LCARS,
 * BOTTOM_TERMINAL, PIP_BOY, LEFT_RAIL, COMPACT_DOCK,
 * STARGATE_COMMAND, MAC_AQUA, default (null->24dp) else;
 * spine LCARS elbow / LEFT_RAIL deco rule only; divider
 * DOUBLE_EDITORIAL only BOTTOM_EDITORIAL, NONE for LCARS,
 * TOP_PIVOT, WIN95; badge ORBITAL/STARGATE/WINAMP/
 * MAC_AQUA/M3/PSP only; top strip TOP_PIVOT 4dp, PIP_BOY
 * 2dp; subtitle BELOW_HEADER LCARS, BOTTOM_TERMINAL,
 * PIP_BOY, WINAMP only.
 * D-C468-5: decoration geometry exact. Spine: LCARS
 * column 14dp wide, vertical padding 4dp, spacing 3dp,
 * weights 1.4/0.6/0.8, corner radius 20dp top/bottom
 * start; ART_DECO rule 3dp accent. Badges: orbital dot
 * 10x10 r999, stargate chevron 14x6 r2, winamp bar 12x4
 * accent alpha 0.7, mac-aqua traffic lights (close wired),
 * M3 pill 4x22 r999 + 10dp spacer, PSP dot 8dp circle +
 * 8dp spacer. Divider: SINGLE thickness dividerThickness
 * (1dp, STARGATE 1.25dp); DOUBLE = 1.5dp onSurface
 * alpha 0.7, 2dp spacer, 0.5dp outlineVariant.
 * D-C468-6: contract-only honestly. src/ has only
 * LoginDialog/SessionController/main — no shell, tab, or
 * tool-panel Qt surface exists and no Qt6 is on this VM,
 * so no Qt build or native parity is claimed. Catch-up:
 * QMainWindow shell + 17 chrome layouts, QDockWidget
 * tool panels, toolbar/menu wiring, AT-SPI check, base
 * .so link. Base untouched (U-67). */
#pragma once
#include <cstdint>
#include <functional>
#include <string>
namespace linkpoint::shellchrome {
inline constexpr int32_t kFiles = 9;
inline constexpr int32_t kAdditions = 2249;
inline constexpr int32_t kDeletions = 2702;
inline constexpr int32_t kChromes = 17;
inline constexpr int32_t kTabs = 6;
inline constexpr int32_t kCallbacks = 5;
inline constexpr int32_t kPalettes = 56;
inline constexpr int32_t kMatrix = 952;  // 56 x 17
inline constexpr int32_t kWideBreakpointDp = 680;
inline constexpr int32_t kMinTargetDp = 48;
inline constexpr int32_t kCloseDefaultDp = 24;
inline constexpr int32_t kTonalElevationDp = 6;
inline constexpr int32_t kShadowElevationDp = 8;
inline constexpr const char* kMergeSha =
  "34ca9f657e12c16ea4b6c12e98e3ae0d9ef0a3cf";
inline constexpr const char* kHeadSha =
  "6e7104717337a0f3e78217bec73da70e23eae13c";

enum class Tab : int32_t { Chat, People, Radar, Map, World, More };
inline const char* tabLabel(Tab t) {
  static const char* k[] = {"Chat","People","Radar","Map","World","More"};
  return k[(int32_t)t];
}
inline std::string navTabTag(Tab t) {
  static const char* k[] = {"chat","people","radar","map","world","more"};
  return std::string("nav_tab_") + k[(int32_t)t];
}
inline bool isWide(int32_t maxWidthDp) { return maxWidthDp >= kWideBreakpointDp; }

/* Immutable shell state (D-C468-1). snack/host are opaque
 * handles (0 = absent); callbacks may be empty in tests. */
struct ShellChromeState {
  std::string title, subtitle, balance;
  Tab selectedTab = Tab::World;
  bool isWide = false;
  int64_t snack = 0, host = 0;
  std::function<void(Tab)> onSelectTab;
  std::function<void()> onOpenBalance, onOpenMyProfile,
      onOpenAppearance, onLogout;
  bool complete() const {
    return onSelectTab && onOpenBalance && onOpenMyProfile &&
           onOpenAppearance && onLogout;
  }
};

/* Scaffold bottomBar rule (D-C468-2), exact. */
inline bool bottomBarVisible(bool present, bool hideOnWide,
                             bool wide, bool imeVisible) {
  return present && (!hideOnWide || !wide) && !imeVisible;
}
inline bool subtitleShown(const std::string& s) {
  for (char c : s) if (c != ' ' && c != '\t' && c != '\n' && c != '\r')
    return true;
  return false;
}

/* Chrome ids keep cycle-348/370 LpLayoutNavChrome numbers. */
enum class Chrome : int32_t {
  BottomDock = 1, BottomTerminal, LcarsSplitFrame, TopPivot,
  LeftRail, BottomEditorial, PipBoy, StargateCommand,
  LiquidGlass, M3Expressive, OrbitalHud, CompactDock,
  WinampClassic, Win95Classic, FrutigerAero, PspXmb, MacAqua
};
enum class ShellFile : int32_t { Root, DesignPack, Classic };
struct ShellDispatch {
  Chrome chrome; const char* shell; ShellFile file;
  bool scaffold, headerRow, navTabItem, iconsDirect;
};
inline constexpr ShellDispatch kDispatch[] = {
  {Chrome::BottomDock,"PolishedGlassShell",ShellFile::Root,true,false,true,true},
  {Chrome::BottomTerminal,"TerminalWireframeShell",ShellFile::Root,true,true,true,false},
  {Chrome::LcarsSplitFrame,"LcarsSplitFrameShell",ShellFile::Root,false,true,true,false},
  {Chrome::TopPivot,"MetroPivotShell",ShellFile::Root,true,true,true,false},
  {Chrome::LeftRail,"RuleAndRailShell",ShellFile::Root,true,true,true,false},
  {Chrome::BottomEditorial,"PressEditorialShell",ShellFile::Root,true,true,true,false},
  {Chrome::PipBoy,"PipBoyConsoleShell",ShellFile::DesignPack,true,true,true,false},
  {Chrome::StargateCommand,"StargateCommandShell",ShellFile::DesignPack,true,true,true,false},
  {Chrome::LiquidGlass,"LiquidGlassShell",ShellFile::DesignPack,true,true,true,false},
  {Chrome::M3Expressive,"M3ExpressiveShell",ShellFile::DesignPack,true,false,false,true},
  {Chrome::OrbitalHud,"OrbitalHudShell",ShellFile::Root,true,true,true,false},
  {Chrome::CompactDock,"CompactDockShell",ShellFile::Root,true,true,true,false},
  {Chrome::WinampClassic,"WinampClassicShell",ShellFile::Classic,true,true,true,false},
  {Chrome::Win95Classic,"Win95ClassicShell",ShellFile::Classic,true,false,true,true},
  {Chrome::FrutigerAero,"FrutigerAeroShell",ShellFile::Classic,true,true,true,false},
  {Chrome::PspXmb,"PspXmbShell",ShellFile::Classic,true,true,true,false},
  {Chrome::MacAqua,"MacAquaShell",ShellFile::Classic,true,true,true,false},
};
inline const ShellDispatch* dispatchFor(Chrome c) {
  for (auto& d : kDispatch) if (d.chrome == c) return &d;
  return nullptr;
}

enum class ShapeKind : int32_t { Rectangle, Rounded, Chamfered, LcarsAsym };
enum class ColorRole : int32_t {
  Transparent, Black, Background, Surface, SurfaceContainer,
  SurfaceContainerLow, SurfaceContainerHigh,
  SurfaceContainerHighest, Accent, Primary, OutlineVariant, White
};
enum class Spine : int32_t { None, LcarsElbow, ArtDecoRule };
enum class Badge : int32_t {
  None, OrbitalDot, StargateChevron, WinampBar,
  MacAquaTrafficLights, M3Pill, PspDot
};
enum class Divider : int32_t { None, Single, DoubleEditorial };
enum class SubtitlePlace : int32_t { InHeader, BelowHeader };
enum class CloseStyle : int32_t { IconButton, BeveledSquare };
enum class Format : int32_t {
  Identity, Upper, Lower, BracketUpper, DiamondUpper, SlashSlash
};
enum class TitleClass : int32_t {
  LabelLarge, LabelMedium, TitleSmall, TitleMedium,
  TitleLarge, HeadlineSmall
};
enum class Weight : int32_t { Light, Normal, SemiBold, Bold, Black };
enum class HeaderBg : int32_t {
  Transparent, Accent, Accent14, Accent10,
  SurfaceContainerHighest, MacAquaPinstripe
};
enum class SurfaceMod : int32_t {
  None, LiquidGlass, PipBrackets, BevelFrame, AeroGloss
};
struct Pad { int32_t l, t, r, b; };
/* Token row (D-C468-4). radius: -1 cornerLarge, -2
 * cornerMedium, else dp (LcarsAsym: 24 with 10 secondary).
 * closeIconDp 0 = null -> Material default 24. Alphas and
 * widths in milli-units. */
struct PanelStyle {
  Chrome chrome;
  ShapeKind shape; int32_t radiusDp;
  ColorRole container; int32_t containerAlphaMilli;
  int32_t borderWidthMilli; ColorRole borderRole;
  int32_t borderAlphaMilli;
  bool elevated;
  int32_t outerDp, topStripDp;
  Spine spine; Badge badge; HeaderBg headerBg;
  Pad headerPad; int32_t headerSpacingDp;
  TitleClass titleClass; int32_t titleSpacingMilli; Weight titleWeight;
  Format titleFormat;
  SubtitlePlace subtitlePlace; Format subtitleFormat;
  bool subtitleSingleLine; Pad subtitleBelowPad;
  Divider divider; int32_t dividerThickMilli;
  CloseStyle closeStyle; int32_t closeIconDp;
  Pad bodyPad; int32_t bodySpacingDp;
  SurfaceMod surfaceMod;
};
inline constexpr PanelStyle kPanel[] = {
 {Chrome::BottomDock,ShapeKind::Rounded,-1,ColorRole::SurfaceContainerHigh,920,1000,ColorRole::OutlineVariant,550,true,0,0,Spine::None,Badge::None,HeaderBg::Transparent,{16,12,8,8},0,TitleClass::TitleMedium,0,Weight::Normal,Format::Identity,SubtitlePlace::InHeader,Format::Identity,false,{10,4,10,4},Divider::Single,1000,CloseStyle::IconButton,0,{14,14,14,14},10,SurfaceMod::None},
 {Chrome::BottomTerminal,ShapeKind::Rounded,2,ColorRole::Background,950,1000,ColorRole::Accent,700,false,0,0,Spine::None,Badge::None,HeaderBg::Accent14,{10,6,10,6},0,TitleClass::LabelLarge,1100,Weight::Normal,Format::BracketUpper,SubtitlePlace::BelowHeader,Format::SlashSlash,false,{10,4,10,4},Divider::Single,1000,CloseStyle::IconButton,18,{10,10,10,10},8,SurfaceMod::None},
 {Chrome::LcarsSplitFrame,ShapeKind::LcarsAsym,24,ColorRole::Black,940,0,ColorRole::Transparent,0,false,0,0,Spine::LcarsElbow,Badge::None,HeaderBg::Accent,{12,6,12,6},0,TitleClass::LabelLarge,1600,Weight::Bold,Format::Upper,SubtitlePlace::BelowHeader,Format::Upper,false,{12,4,12,4},Divider::None,1000,CloseStyle::IconButton,18,{12,12,12,12},8,SurfaceMod::None},
 {Chrome::TopPivot,ShapeKind::Rectangle,0,ColorRole::Surface,970,0,ColorRole::Transparent,0,false,0,4,Spine::None,Badge::None,HeaderBg::Transparent,{14,10,6,4},0,TitleClass::HeadlineSmall,0,Weight::Light,Format::Lower,SubtitlePlace::InHeader,Format::Identity,false,{10,4,10,4},Divider::None,1000,CloseStyle::IconButton,0,{14,10,14,10},10,SurfaceMod::None},
 {Chrome::LeftRail,ShapeKind::Rounded,6,ColorRole::SurfaceContainer,960,1000,ColorRole::OutlineVariant,1000,false,0,0,Spine::ArtDecoRule,Badge::None,HeaderBg::Transparent,{12,8,6,6},0,TitleClass::LabelLarge,1500,Weight::Normal,Format::DiamondUpper,SubtitlePlace::InHeader,Format::Identity,false,{10,4,10,4},Divider::Single,1000,CloseStyle::IconButton,18,{12,12,12,12},8,SurfaceMod::None},
 {Chrome::BottomEditorial,ShapeKind::Rounded,2,ColorRole::SurfaceContainer,960,1000,ColorRole::OutlineVariant,1000,false,0,0,Spine::None,Badge::None,HeaderBg::Transparent,{14,10,6,6},0,TitleClass::TitleLarge,0,Weight::Normal,Format::Identity,SubtitlePlace::InHeader,Format::Identity,false,{10,4,10,4},Divider::DoubleEditorial,1000,CloseStyle::IconButton,0,{14,14,14,14},10,SurfaceMod::None},
 {Chrome::PipBoy,ShapeKind::Rounded,2,ColorRole::Background,950,1500,ColorRole::Accent,850,false,0,2,Spine::None,Badge::None,HeaderBg::Accent14,{10,6,10,6},0,TitleClass::LabelLarge,1100,Weight::Normal,Format::BracketUpper,SubtitlePlace::BelowHeader,Format::SlashSlash,false,{10,4,10,4},Divider::Single,1000,CloseStyle::IconButton,18,{10,10,10,10},8,SurfaceMod::PipBrackets},
 {Chrome::StargateCommand,ShapeKind::Chamfered,8,ColorRole::SurfaceContainerLow,950,1250,ColorRole::Accent,650,false,0,0,Spine::None,Badge::StargateChevron,HeaderBg::Accent14,{12,8,6,6},8,TitleClass::LabelLarge,1400,Weight::Bold,Format::Upper,SubtitlePlace::InHeader,Format::Upper,false,{10,4,10,4},Divider::Single,1250,CloseStyle::IconButton,18,{12,12,12,12},8,SurfaceMod::None},
 {Chrome::LiquidGlass,ShapeKind::Rounded,-1,ColorRole::Transparent,0,0,ColorRole::Transparent,0,false,0,0,Spine::None,Badge::None,HeaderBg::Transparent,{16,12,8,8},0,TitleClass::TitleMedium,0,Weight::Normal,Format::Identity,SubtitlePlace::InHeader,Format::Identity,false,{10,4,10,4},Divider::Single,1000,CloseStyle::IconButton,0,{14,14,14,14},10,SurfaceMod::LiquidGlass},
 {Chrome::M3Expressive,ShapeKind::Rounded,-1,ColorRole::SurfaceContainerHigh,960,1000,ColorRole::OutlineVariant,500,true,0,0,Spine::None,Badge::M3Pill,HeaderBg::Transparent,{16,12,8,8},0,TitleClass::TitleMedium,0,Weight::Bold,Format::Identity,SubtitlePlace::InHeader,Format::Identity,false,{10,4,10,4},Divider::Single,1000,CloseStyle::IconButton,0,{14,14,14,14},10,SurfaceMod::None},
 {Chrome::OrbitalHud,ShapeKind::Rounded,-1,ColorRole::SurfaceContainerHigh,890,1000,ColorRole::Accent,480,true,0,0,Spine::None,Badge::OrbitalDot,HeaderBg::Accent10,{14,10,8,8},8,TitleClass::TitleSmall,1100,Weight::Normal,Format::Upper,SubtitlePlace::InHeader,Format::Identity,false,{10,4,10,4},Divider::Single,1000,CloseStyle::IconButton,0,{14,14,14,14},10,SurfaceMod::None},
 {Chrome::CompactDock,ShapeKind::Rounded,-2,ColorRole::SurfaceContainer,940,750,ColorRole::OutlineVariant,650,false,0,0,Spine::None,Badge::None,HeaderBg::Transparent,{12,8,6,6},0,TitleClass::TitleSmall,0,Weight::Normal,Format::Identity,SubtitlePlace::InHeader,Format::Identity,false,{10,4,10,4},Divider::Single,1000,CloseStyle::IconButton,18,{10,10,10,10},8,SurfaceMod::None},
 {Chrome::WinampClassic,ShapeKind::Rectangle,0,ColorRole::SurfaceContainer,960,0,ColorRole::Transparent,0,false,0,0,Spine::None,Badge::WinampBar,HeaderBg::SurfaceContainerHighest,{8,5,8,5},6,TitleClass::LabelMedium,1200,Weight::Black,Format::Upper,SubtitlePlace::BelowHeader,Format::Upper,false,{10,3,10,3},Divider::Single,1000,CloseStyle::BeveledSquare,13,{10,10,10,10},8,SurfaceMod::BevelFrame},
 {Chrome::Win95Classic,ShapeKind::Rectangle,0,ColorRole::SurfaceContainer,980,0,ColorRole::Transparent,0,false,3,0,Spine::None,Badge::None,HeaderBg::Accent,{8,4,4,4},6,TitleClass::LabelLarge,0,Weight::Bold,Format::Identity,SubtitlePlace::InHeader,Format::Identity,true,{10,4,10,4},Divider::None,1000,CloseStyle::BeveledSquare,13,{10,10,10,10},8,SurfaceMod::BevelFrame},
 {Chrome::FrutigerAero,ShapeKind::Rounded,14,ColorRole::SurfaceContainerHigh,860,1000,ColorRole::White,420,true,0,0,Spine::None,Badge::None,HeaderBg::Transparent,{16,12,8,8},0,TitleClass::TitleMedium,0,Weight::Normal,Format::Identity,SubtitlePlace::InHeader,Format::Identity,false,{10,4,10,4},Divider::Single,1000,CloseStyle::IconButton,0,{14,14,14,14},10,SurfaceMod::AeroGloss},
 {Chrome::PspXmb,ShapeKind::Rounded,10,ColorRole::SurfaceContainerLow,820,750,ColorRole::Primary,360,false,0,0,Spine::None,Badge::PspDot,HeaderBg::Transparent,{16,12,8,8},0,TitleClass::TitleMedium,0,Weight::Normal,Format::Identity,SubtitlePlace::InHeader,Format::Identity,false,{10,4,10,4},Divider::Single,1000,CloseStyle::IconButton,0,{14,14,14,14},10,SurfaceMod::None},
 {Chrome::MacAqua,ShapeKind::Rounded,14,ColorRole::Surface,960,1000,ColorRole::OutlineVariant,750,true,0,0,Spine::None,Badge::MacAquaTrafficLights,HeaderBg::MacAquaPinstripe,{12,6,12,6},10,TitleClass::TitleSmall,0,Weight::SemiBold,Format::Identity,SubtitlePlace::InHeader,Format::Identity,true,{10,4,10,4},Divider::Single,1000,CloseStyle::IconButton,18,{12,12,12,12},10,SurfaceMod::None},
};
inline const PanelStyle* panelStyle(Chrome c) {
  for (auto& p : kPanel) if (p.chrome == c) return &p;
  return nullptr;
}
inline int32_t effectiveCloseIconDp(const PanelStyle& p) {
  return p.closeIconDp ? p.closeIconDp : kCloseDefaultDp;
}
/* ASCII case mapping; Qt shell uses QString::toUpper/
 * toLower for full Unicode (D-C468-4). */
inline std::string formatText(Format f, const std::string& s) {
  std::string u = s;
  for (auto& c : u) {
    if (f == Format::Lower) { if (c >= 'A' && c <= 'Z') c += 32; }
    else if (c >= 'a' && c <= 'z') c -= 32;
  }
  switch (f) {
    case Format::Identity: return s;
    case Format::Upper: case Format::Lower: return u;
    case Format::BracketUpper: return "[ " + u + " ]";
    case Format::DiamondUpper: return "\xE2\x97\x86 " + u;
    case Format::SlashSlash: return "// " + s;
  }
  return s;
}
/* Single-skeleton plan (D-C468-3): exactly one surface and
 * one close affordance; spine row iff spine != None. */
inline bool planOk(bool state, bool slots, bool skeleton,
                   bool tokens, bool close, bool decorations,
                   bool desktop, bool noComposeCopy) {
  return state && slots && skeleton && tokens && close &&
         decorations && desktop && noComposeCopy;
}
}  // namespace linkpoint::shellchrome
