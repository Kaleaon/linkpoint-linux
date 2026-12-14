#pragma once
/* Mirror cycle 569: Android PR #531 "Promote QuickPrefs
 * and Camera Controls to unified draggable docked
 * viewport host". Qt-free exact contract, Linux desktop
 * (C++ + Qt6, mouse+keyboard, resizable multi-window).
 * Origin merge 4f85235d83c64093a18c471a0380b25972631563,
 * head 8f94556717af99379c4c2a4afe1b1e57a92d8e8e, base
 * e00c5c5b5cd744d1fb92a841f964a781e8c071d5, 23 files
 * +1273/-777, read exact via PAT gh.py pulls/531+files
 * (WorldScreen patch omitted by API size; body+tests+
 * coordinator math read). Supersedes c534 routing for
 * QUICK_PREFS/Camera. Qt6 wiring + base linux .so U-66
 * pending, contract-only, labelled.
 *
 * D-C569-1 routing: docked (non-modal, no scrim, upper
 * 3D viewport interactive) = QUICK_PREFS, CAMERA,
 * PHOTOTOOLS, EEP_EDITOR, POSER, BODY_SHAPE,
 * BUILD_STUDIO (7). Modal sheet/dialog = TOOLS_MENU,
 * AO, VOICE_MIXER, RLVA_AUDIT, LOVENSE_CONTROL (5).
 * C572 AO alignment: Android head routes AO docked
 * (#531 modal claim stale) -- AO moves to docked (8),
 * modal is TOOLS_MENU/VOICE_MIXER/RLVA_AUDIT/
 * LOVENSE_CONTROL (4); see LocalizedContext.h D-C572-8.
 * Unknown enum fails closed to None. Linux: bottom
 * QDockWidget/QSplitter pane in QMainWindow (tear-off
 * to own window allowed, detent state follows), modal
 * tools are QDialogs; never a bottom sheet.
 * D-C569-2 detents: PEEK header-only (default 112,
 * min 72), COMPACT 36% (min 180), EXPANDED 56%
 * (min 240) of viewport height; exact at 800:
 * 112/288/448. Android floors can exceed a tiny
 * viewport and unknown height falls back 420/280
 * covering it -- defects not copied: Linux clamps
 * every detent to the viewport, invalid/non-finite
 * viewport -> 0 (host not laid out), peek<=compact
 * <=expanded always, peek request sanitized.
 * D-C569-3 snap: release nearest by midpoints;
 * velocity threshold 600 logical px/s (Android mixes
 * px/s velocity with dp heights -- density defect not
 * copied; Qt logical pixels throughout). Up (negative)
 * fling: below peek/compact midpoint -> COMPACT else
 * EXPANDED; down fling mirrored. NaN velocity = 0,
 * NaN/negative height -> COMPACT fail-safe (Android
 * NaN comparisons fall through to EXPANDED).
 * D-C569-4 cycle/toggle: handle click cycles
 * EXPANDED->COMPACT->PEEK->EXPANDED (origin order);
 * header chevron togglePeek: non-peek->PEEK,
 * PEEK->lastNonPeek (PEEK/unknown last -> EXPANDED).
 * One PeekSync source of truth: detent + lastNonPeek
 * updated together on every path (drag, click, chevron,
 * keyboard) so header collapse and host PEEK can never
 * desync; collapsed() == (detent==PEEK).
 * D-C569-5 drag handle: "world_docked_drag_handle",
 * accessible name "Resize docked tool panel", state
 * "Peek header"/"Compact height"/"Expanded height",
 * 3 detent dots, vertical mouse drag on splitter.
 * Desktop min height 24 logical px + focus ring
 * (48dp is touch-only); keyboard-first: Up/Down step
 * detent, Home=PEEK, End=EXPANDED, Enter/Space cycle,
 * AT-SPI slider role value 0/1/2 with value text.
 * D-C569-6 peek sync + chevrons: panels QUICK_PREFS,
 * PHOTOTOOLS, EEP_EDITOR, POSER, BODY_SHAPE,
 * BUILD_STUDIO take collapsedOverride from host;
 * standalone (no override) keeps local collapsed.
 * Chevron: collapsed -> ExpandLess (up, grows dock),
 * expanded -> ExpandMore; Visibility icons retired
 * (EEP). Tags quick_prefs/phototools/eep/poser/
 * body_shape/build collapse toggles preserved.
 * AO collapse toggle: meaningless while AO was modal
 * (c569); adopted at c572 now AO is docked.
 * D-C569-7 chrome + action cap: Camera + Places +
 * QuickPrefs render ThemedToolPanel embedded (single
 * chrome, title/subtitle, focus order, close button
 * desktop 32, tags world_cam_bottom_sheet,
 * world_camera_controls_panel, places_drawer,
 * places_drawer_close preserved; Places teleport
 * dismisses only after connected action succeeds).
 * Action sheet max height = 56% window, floor 240,
 * clamped to window; invalid window -> 0 (Android
 * 420 fallback + 240 floor can exceed window).
 * Long lists scroll internally, upper viewport free.
 * D-C569-8 gates/keys: docked+modal gated !zen, no
 * pick, !snapshotPreview; exactly one host; chat bar
 * hidden only for docked; Esc closes docked before
 * modal before zen-exit (BackHandler order translated);
 * focus returns to invoking control on close; strings
 * world_tool_dock_drag_handle_cd/detent_peek/
 * detent_compact/detent_expanded + collapse/expand.
 * XDG QSettings persists detent per tool, restored
 * clamped to current window size.
 */
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string>

namespace linkpoint::dockedviewport {
inline constexpr int kPr=531;
inline constexpr int kCycle=569;
inline constexpr double kCompactFraction=0.36;
inline constexpr double kExpandedFraction=0.56;
inline constexpr double kDefaultPeek=112.0;
inline constexpr double kMinPeek=72.0;
inline constexpr double kMinCompact=180.0;
inline constexpr double kMinExpanded=240.0;
inline constexpr double kFlingThreshold=600.0;
inline constexpr int kDetentDots=3;
inline constexpr double kHandleMinHeightDesktop=24.0;
inline constexpr double kHandleMinHeightTouch=48.0;
inline constexpr double kCloseButtonDesktop=32.0;
inline bool planOk(bool a,bool b,bool c,bool d,bool e,bool f,bool g,
                   bool h,bool i,bool j){return a&&b&&c&&d&&e&&f&&g&&h&&i&&j;}

enum class Detent{Peek=0,Compact=1,Expanded=2};
enum class Mode{None,DockedViewport,ModalSheet};
enum class Tool{None,ToolsMenu,QuickPrefs,Camera,Ao,Phototools,
  EepEditor,Poser,BodyShape,VoiceMixer,RlvaAudit,LovenseControl,
  BuildStudio,Places,ActionSheet};
inline constexpr int kToolCount=15;
inline constexpr int kDockedCount=8;
inline constexpr int kModalCount=4;

/* D-C569-1 */
inline Mode presentationMode(Tool t){
  switch(t){
    case Tool::QuickPrefs: case Tool::Camera:
    case Tool::Phototools: case Tool::EepEditor:
    case Tool::Poser: case Tool::BodyShape: case Tool::Ao:
    case Tool::BuildStudio: return Mode::DockedViewport;
    case Tool::ToolsMenu:
    case Tool::VoiceMixer: case Tool::RlvaAudit:
    case Tool::LovenseControl: return Mode::ModalSheet;
    case Tool::None: case Tool::Places:
    case Tool::ActionSheet: return Mode::None;
  } return Mode::None; }
inline bool validTool(int v){return v>=0&&v<kToolCount;}
inline Mode modeForIndex(int v){
  return validTool(v)?presentationMode(static_cast<Tool>(v)):Mode::None;}
inline const char* toolName(Tool t){
  switch(t){
    case Tool::None:return "NONE";
    case Tool::ToolsMenu:return "TOOLS_MENU";
    case Tool::QuickPrefs:return "QUICK_PREFS";
    case Tool::Camera:return "CAMERA";
    case Tool::Ao:return "AO";
    case Tool::Phototools:return "PHOTOTOOLS";
    case Tool::EepEditor:return "EEP_EDITOR";
    case Tool::Poser:return "POSER";
    case Tool::BodyShape:return "BODY_SHAPE";
    case Tool::VoiceMixer:return "VOICE_MIXER";
    case Tool::RlvaAudit:return "RLVA_AUDIT";
    case Tool::LovenseControl:return "LOVENSE_CONTROL";
    case Tool::BuildStudio:return "BUILD_STUDIO";
    case Tool::Places:return "PLACES";
    case Tool::ActionSheet:return "ACTION_SHEET";
  } return "NONE"; }
inline const char* modeName(Mode m){
  return m==Mode::DockedViewport?"DOCKED_VIEWPORT":
         m==Mode::ModalSheet?"MODAL_SHEET":"NONE"; }
inline bool isLivePreview(Tool t){
  return presentationMode(t)==Mode::DockedViewport; }
inline bool validDetent(int v){return v>=0&&v<=2;}
inline Detent detentForIndex(int v){
  return validDetent(v)?static_cast<Detent>(v):Detent::Compact; }
inline const char* detentName(Detent d){
  return d==Detent::Peek?"PEEK":
         d==Detent::Expanded?"EXPANDED":"COMPACT"; }
inline const char* detentStateText(Detent d){
  return d==Detent::Peek?"Peek header":
         d==Detent::Expanded?"Expanded height":"Compact height"; }
inline const char* detentStringKey(Detent d){
  return d==Detent::Peek?"world_tool_dock_detent_peek":
         d==Detent::Expanded?"world_tool_dock_detent_expanded":
         "world_tool_dock_detent_compact"; }

/* D-C569-2 */
inline double saneViewport(double v){
  return std::isfinite(v)&&v>0?v:0.0; }
inline double heightForDetent(Detent d,double viewportH,
                              double peekH=kDefaultPeek){
  double v=saneViewport(viewportH); if(v==0)return 0.0;
  double peekReq=std::isfinite(peekH)?peekH:kDefaultPeek;
  double expanded=std::min(v,std::max(kMinExpanded,
                                       v*kExpandedFraction));
  double compact=std::min(expanded,std::max(kMinCompact,
                                             v*kCompactFraction));
  double peek=std::min(compact,std::max(kMinPeek,peekReq));
  peek=std::min(peek,v);
  return d==Detent::Peek?peek:
         d==Detent::Expanded?expanded:compact; }
inline double actionSheetMaxHeight(double windowH){
  double v=saneViewport(windowH); if(v==0)return 0.0;
  return std::min(v,std::max(kMinExpanded,v*kExpandedFraction)); }

/* D-C569-3 */
inline Detent resolveSnapDetent(double currentH,double velocity,
                                double viewportH,
                                double peekH=kDefaultPeek){
  if(!std::isfinite(currentH)||currentH<0)return Detent::Compact;
  double vel=std::isfinite(velocity)?velocity:0.0;
  double peek=heightForDetent(Detent::Peek,viewportH,peekH);
  double compact=heightForDetent(Detent::Compact,viewportH,peekH);
  double expanded=heightForDetent(Detent::Expanded,viewportH,peekH);
  if(vel<=-kFlingThreshold)
    return currentH<(peek+compact)*0.5?Detent::Compact
                                      :Detent::Expanded;
  if(vel>=kFlingThreshold)
    return currentH>(compact+expanded)*0.5?Detent::Compact
                                          :Detent::Peek;
  if(currentH<(peek+compact)*0.5)return Detent::Peek;
  if(currentH<(compact+expanded)*0.5)return Detent::Compact;
  return Detent::Expanded; }

/* D-C569-4 */
inline Detent nextCycleDetent(Detent c){
  return c==Detent::Expanded?Detent::Compact:
         c==Detent::Compact?Detent::Peek:Detent::Expanded; }
inline Detent togglePeek(Detent c,Detent lastNonPeek){
  if(c!=Detent::Peek)return Detent::Peek;
  return lastNonPeek==Detent::Peek?Detent::Expanded:lastNonPeek; }
struct PeekSync{
  Detent detent=Detent::Compact;
  Detent lastNonPeek=Detent::Compact;
  bool collapsed()const{return detent==Detent::Peek;}
  void setDetent(Detent d){detent=d;
    if(d!=Detent::Peek)lastNonPeek=d;}
  void toggleHeader(){setDetent(togglePeek(detent,lastNonPeek));}
  void cycleHandle(){setDetent(nextCycleDetent(detent));}
  void snap(double h,double vel,double vp){
    setDetent(resolveSnapDetent(h,vel,vp));}
  void stepUp(){setDetent(detent==Detent::Peek?Detent::Compact
                                              :Detent::Expanded);}
  void stepDown(){setDetent(detent==Detent::Expanded
                              ?Detent::Compact:Detent::Peek);}
};

/* D-C569-5 */
inline const char* handleTag(){return "world_docked_drag_handle";}
inline const char* handleName(){return "Resize docked tool panel";}
inline const char* handleStringKey(){
  return "world_tool_dock_drag_handle_cd"; }
inline int sliderValue(Detent d){return static_cast<int>(d);}
inline const char* handleRole(){return "slider";}
inline bool handleKeyboardFirst(){return true;}

/* D-C569-6 */
inline bool panelTakesCollapsedOverride(Tool t){
  switch(t){case Tool::QuickPrefs:case Tool::Phototools:
    case Tool::EepEditor:case Tool::Poser:case Tool::Ao:
    case Tool::BodyShape:case Tool::BuildStudio:return true;
    default:return false;} }
inline bool aoPeekAdopted(){return true;}
inline const char* chevronIcon(bool collapsed){
  return collapsed?"ExpandLess":"ExpandMore"; }
inline const char* collapseToggleTag(Tool t){
  switch(t){
    case Tool::QuickPrefs:return "quick_prefs_collapse_toggle";
    case Tool::Phototools:return "phototools_collapse_toggle";
    case Tool::EepEditor:return "eep_peek_toggle";
    case Tool::Poser:return "poser_collapse_toggle";
    case Tool::BodyShape:return "body_shape_collapse_toggle";
    case Tool::BuildStudio:return "build_studio_collapse_toggle";
    case Tool::Ao:return "ao_collapse_toggle";
    default:return "";} }
inline bool resolveCollapsed(bool hasOverride,bool overrideValue,
                             bool localValue){
  return hasOverride?overrideValue:localValue; }
inline const char* collapseStringKey(bool collapsed){
  return collapsed?"world_tool_dock_expand"
                  :"world_tool_dock_collapse"; }

/* D-C569-7 */
inline bool themedEmbeddedChrome(Tool t){
  return t==Tool::Camera||t==Tool::Places||
         t==Tool::QuickPrefs||isLivePreview(t); }
inline const char* chromeTag(Tool t){
  switch(t){
    case Tool::Camera:return "world_cam_bottom_sheet";
    case Tool::Places:return "places_drawer";
    case Tool::QuickPrefs:return "world_quick_prefs_drawer";
    default:return "";} }
inline const char* cameraPanelTag(){
  return "world_camera_controls_panel"; }
inline const char* placesCloseTag(){return "places_drawer_close";}
inline bool placesDismissOnlyAfterSuccess(){return true;}
inline bool actionListScrollsInternally(double contentH,
                                        double windowH){
  double cap=actionSheetMaxHeight(windowH);
  return cap>0&&std::isfinite(contentH)&&contentH>cap; }

/* D-C569-8 */
struct HostPlan{bool docked=false,modal=false,chatBarVisible=true,
  scrim=false,viewportInteractive=true;};
inline HostPlan hostPlan(Tool t,bool zen,bool pickActive,
                         bool snapshotPreview){
  HostPlan p; bool gate=!zen&&!pickActive&&!snapshotPreview;
  p.docked=gate&&presentationMode(t)==Mode::DockedViewport;
  p.modal=gate&&presentationMode(t)==Mode::ModalSheet;
  p.chatBarVisible=presentationMode(t)!=Mode::DockedViewport;
  p.scrim=p.modal; p.viewportInteractive=!p.modal;
  return p; }
enum class EscTarget{None,Docked,Modal,ZenExit};
inline EscTarget escTarget(bool dockedOpen,bool modalOpen,bool zen){
  if(dockedOpen)return EscTarget::Docked;
  if(modalOpen)return EscTarget::Modal;
  if(zen)return EscTarget::ZenExit;
  return EscTarget::None; }
inline bool focusReturnsToInvoker(){return true;}
inline bool detentPersistedPerTool(){return true;}
inline const char* detentSettingsKey(){
  return "docked_viewport_detent"; }
}  // namespace linkpoint::dockedviewport
