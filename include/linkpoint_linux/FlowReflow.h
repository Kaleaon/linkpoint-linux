#pragma once
// Mirror cycle 498 (Linux): Android PR #257 FlowRow reflow, overflow
// menus, single-axis scrollable panels (WCAG 2.2 SC 1.4.4 Resize Text,
// SC 1.4.10 Reflow, technique C31). Qt-free contract; Qt wiring pending.
// Translation, not copy: Android dp/fontScale -> Qt logical px +
// effective font-scale ratio; FlowRow -> custom QLayout (Qt has no
// FlowLayout in Widgets) preserving tab order = visual order;
// DropdownMenu -> QMenu/QToolBar extension; verticalScroll ->
// single QScrollArea (ScrollBarAsNeeded vertical, AlwaysOff horiz.).
// Credits: c497 live regions/focus, c484 HUD slots, FONT-SCALING.
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>
namespace linkpoint::flowreflow {
inline constexpr int kPrFiles=23, kPrAdd=1149, kPrDel=649;
inline constexpr int kCollapseWidth=420;      // collapse if width < 420
inline constexpr double kCollapseFontScale=1.3; // collapse if > 1.3
inline constexpr int kCompactWidth=320, kCompactHeight=640;
inline constexpr int kMinTarget=48;           // trigger + menu item
inline constexpr int kFlowHSpacing=8, kFlowVSpacing=6;
inline constexpr int kTopBarMinHeight=58;     // min, never fixed
inline constexpr int kPreviewLines=6;
inline constexpr int kSwatchVisual=15, kSwatchSpacing=2;

// D-C498-1 header collapse. Android: shouldCollapseHeaderActions(
// widthDp,fontScale)=width<420||fontScale>1.3 (exact boundaries:
// 420/1.3 stay expanded). Linux: measure AVAILABLE toolbar width,
// not whole window (defect a: docked side panels shrink the header
// without shrinking the window); invalid/non-finite inputs collapse
// (fail-safe toward reachable controls, never clipped ones).
inline bool shouldCollapse(int width,double fontScale){
  if(width<=0||!std::isfinite(fontScale)||fontScale<=0) return true;
  return width<kCollapseWidth||fontScale>kCollapseFontScale; }
enum class HeaderItem { BalancePill, Notifications, ThemeLayout,
  AccountHub, TeleportBack, TeleportForward };
struct HeaderPlan { bool collapsed=false; bool balanceVisible=true;
  std::vector<HeaderItem> inlineItems, overflowItems; };
// Balance pill ALWAYS inline; secondary order preserved in overflow;
// teleport back/forward only when history allows (either mode).
inline HeaderPlan planHeader(int width,double fontScale,bool hasHost,
    bool canBack,bool canForward){
  HeaderPlan p; p.collapsed=shouldCollapse(width,fontScale);
  p.inlineItems.push_back(HeaderItem::BalancePill);
  std::vector<HeaderItem> sec;
  if(hasHost) sec.push_back(HeaderItem::Notifications);
  sec.push_back(HeaderItem::ThemeLayout);
  sec.push_back(HeaderItem::AccountHub);
  if(hasHost&&canBack) sec.push_back(HeaderItem::TeleportBack);
  if(hasHost&&canForward) sec.push_back(HeaderItem::TeleportForward);
  if(p.collapsed) p.overflowItems=sec;
  else p.inlineItems.insert(p.inlineItems.end(),sec.begin(),sec.end());
  return p; }

// D-C498-2 flow wrap (ThemedFlowActionRow: FlowRow fillMaxWidth,
// h=8 v=6 defaults). Greedy rows; an item wider than the container
// gets its own row clamped to container width (never horizontal
// scroll); row height = tallest item; total = rows + v-spacing.
// Qt: custom QLayout; keyboard/AT-SPI order == item order; RTL
// mirrors x within row (Qt layoutDirection), order unchanged.
struct FlowItem { int w=0,h=0; };
struct FlowPlacement { int index=0,row=0,x=0,y=0,w=0,h=0; };
struct FlowResult { std::vector<FlowPlacement> placed;
  int rows=0,totalHeight=0; bool clampedAny=false; };
inline FlowResult layoutFlow(const std::vector<FlowItem>& items,
    int containerW,int hSpacing=kFlowHSpacing,
    int vSpacing=kFlowVSpacing){
  FlowResult r; if(containerW<=0) containerW=1;
  int x=0,y=0,rowH=0,row=0;
  for(int i=0;i<(int)items.size();i++){
    int w=std::max(0,items[i].w), h=std::max(0,items[i].h);
    if(w>containerW){ w=containerW; r.clampedAny=true; }
    if(x>0&&x+w>containerW){ y+=rowH+vSpacing; x=0; rowH=0; row++; }
    r.placed.push_back({i,row,x,y,w,h});
    x+=w+hSpacing; rowH=std::max(rowH,h); }
  if(!items.empty()){ r.rows=row+1; r.totalHeight=y+rowH; }
  return r; }

// D-C498-3 overflow menu (OverflowMenuAction/ThemedOverflowActionMenu:
// empty list => no trigger at all; 48 trigger + 48 items; disabled
// colour beats destructive; menu closes BEFORE the action runs;
// testTag preserved). Linux: objectName = testTag; labels come from
// the i18n catalogue (defect b: Android hardcodes "More actions" /
// "Notifications (n)" / "Theme & Layout" / "Account Hub (status)");
// unread count + presence stay in label AND accessibleName (defect
// c: collapsed Android loses bell badge + presence dot visuals).
struct OverflowAction { std::string labelKey; bool enabled=true;
  bool destructive=false; std::string objectName;
  int badge=0; std::string statusSuffix; };
enum class ActionColour { Normal, Destructive, Disabled };
inline ActionColour colourOf(const OverflowAction& a){
  if(!a.enabled) return ActionColour::Disabled;
  return a.destructive?ActionColour::Destructive:ActionColour::Normal; }
struct OverflowPlan { bool showTrigger=false; int triggerSize=0;
  int itemMinHeight=0; bool closeBeforeInvoke=true; };
inline OverflowPlan planOverflow(const std::vector<OverflowAction>& a){
  OverflowPlan p; if(a.empty()) return p;
  p.showTrigger=true; p.triggerSize=kMinTarget;
  p.itemMinHeight=kMinTarget; return p; }
inline std::string accessibleLabel(const std::string& localized,
    const OverflowAction& a){
  std::string s=localized;
  if(a.badge>0) s+=" ("+std::to_string(a.badge)+")";
  if(!a.statusSuffix.empty()) s+=" ("+a.statusSuffix+")";
  return s; }

// D-C498-4 single-axis scroll (ThemedToolPanel scrollableBody opt-in,
// default false; weight(1f,fill=false)+verticalScroll; nested
// LazyColumn/verticalScroll/horizontalScroll traps removed in voice,
// error-recovery, bug-report, diagnostics, grid-splash, people).
// Linux: exactly one vertical QScrollArea per panel; horizontal
// scrollbar AlwaysOff; inner lists are plain layouts. Virtualization
// guard (defect d: Android LazyColumn->Column loses recycling):
// above kVirtualizeThreshold rows keep a QListView/model instead.
inline constexpr int kVirtualizeThreshold=200;
enum class BodyMode { Static, SingleVerticalScroll, VirtualizedList };
inline BodyMode planBody(bool scrollableBody,int rowCount){
  if(rowCount>kVirtualizeThreshold) return BodyMode::VirtualizedList;
  return scrollableBody?BodyMode::SingleVerticalScroll:BodyMode::Static; }
struct ScrollPlan { bool verticalAsNeeded=true;
  bool horizontalAlwaysOff=true; int nestedScrollAreas=0; };
// Compact preview replaces nested scroll (bug report): 6 lines +
// 48px detail button opening the full text/scene in a dialog.
inline bool needsDetailButton(int contentLines){
  return contentLines>kPreviewLines; }
inline int previewLines(int contentLines){
  return std::min(std::max(0,contentLines),kPreviewLines); }

// D-C498-5 text wrap caps + intrinsic sizing. Android caps: panel
// title 2, radio title 2 / summary 3, headings/names 2, teleport
// status 4, previews 6; LCARS top bar heightIn(min=58)+IntrinsicSize
// (never fixed 58); milestone labels labelSmall (no hardcoded
// 10.sp); palette swatch visual 15/spacing 2. Linux: ellipsis only
// AFTER the cap, full text in toolTip + accessibleName (defect e:
// Android ellipsis silently drops the rest); no hardcoded point
// sizes (QFont from theme, scaled); swatch HIT area stays 48 even
// though the visual is 15 (defect f: 15dp swatches as targets).
enum class TextRole { PanelTitle, RadioTitle, RadioSummary, Heading,
  Status, Preview };
inline int maxLines(TextRole r){
  switch(r){ case TextRole::PanelTitle: return 2;
    case TextRole::RadioTitle: return 2;
    case TextRole::RadioSummary: return 3;
    case TextRole::Heading: return 2;
    case TextRole::Status: return 4;
    case TextRole::Preview: return 6; } return 2; }
inline int topBarHeight(int contentHeight){
  return std::max(kTopBarMinHeight,contentHeight); }
inline int swatchHitSize(){ return kMinTarget; }

// D-C498-6 surface catalogue: every PR #257 surface and its mode.
// Qt wiring (pending, contract-only): QToolBar+QMenu overflow,
// QDockWidget panels with one QScrollArea, FlowLayout for chip/
// action bars, QAccessible names/roles, c497 focus restore on menu
// close (Esc returns focus to trigger), Ctrl+Tab order == visual.
enum class SurfaceMode { Flow, Overflow, Scroll, FlowOverflow,
  ScrollFlow, IntrinsicBar };
struct Surface { const char* name; SurfaceMode mode; };
inline const std::vector<Surface>& surfaces(){
  static const std::vector<Surface> v={
    {"header-actions",SurfaceMode::Overflow},
    {"account-hub-sheet",SurfaceMode::ScrollFlow},
    {"lcars-top-bar",SurfaceMode::IntrinsicBar},
    {"presence-settings",SurfaceMode::Scroll},
    {"friends-rows",SurfaceMode::FlowOverflow},
    {"radar-rows",SurfaceMode::FlowOverflow},
    {"map-history-anchors",SurfaceMode::Flow},
    {"voice-controls",SurfaceMode::ScrollFlow},
    {"teleport-milestones",SurfaceMode::Flow},
    {"error-recovery",SurfaceMode::ScrollFlow},
    {"crash-dialog",SurfaceMode::ScrollFlow},
    {"bug-report-card",SurfaceMode::ScrollFlow},
    {"world-diagnostics",SurfaceMode::ScrollFlow},
    {"grid-splash-tabs",SurfaceMode::Flow},
    {"palette-swatches",SurfaceMode::Flow},
    {"radio-rows",SurfaceMode::Flow}};
  return v; }
inline bool planOk(bool a,bool b,bool c,bool d,bool e,bool f,bool g,
    bool h,bool i,bool j){ return a&&b&&c&&d&&e&&f&&g&&h&&i&&j; }
} // namespace linkpoint::flowreflow
