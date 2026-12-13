#pragma once
/* Mirror cycle 534 (Linux): Android PR #370 "Split world tools
 * into dockable viewport and flat modal sheet hosts".
 * Contract only: Qt6 dock/dialog wiring + base linux .so +
 * live grid U-66 pending. D-C534-1..7; defects not copied.
 *
 * Origin (17f +1056/-769, merge f342236a): ActiveWorldTool
 * gains presentationMode. Live visual editors BODY_SHAPE,
 * PHOTOTOOLS, EEP_EDITOR, POSER, BUILD_STUDIO route to a
 * non-modal bottom-docked viewport host (no scrim, one drag
 * pill, nav+IME padding, max height 0.56*viewport floored
 * 240, width cap 560, bottom pad 12) so upper viewport
 * gestures reach the renderer; utility TOOLS_MENU,
 * QUICK_PREFS, AO, VOICE_MIXER, RLVA_AUDIT, LOVENSE_CONTROL
 * route to flat ModalBottomSheet. Both gated !zen, no pick,
 * !snapshotPreview; chat bar hidden only for docked.
 * ThemedToolPanel embeddedInSheet omits outer Surface/
 * border/shadow/outer padding, keeps paneTitle/header/
 * divider/focus/scrollableBody, close description override.
 * Six drawers drop fixed 420..460 caps, scrollableBody=true;
 * collapse toggles (48) on body-shape/phototools/poser/
 * build; body-shape standalone height 0.55, embedded none.
 * IME/nav padding: docked, modal, camera, shared-media;
 * IME: places, system dialog. System dialog max height
 * 0.65*window floored 240, fallback 480 if window unknown.
 */
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string>

namespace linkpoint::worldtoolhost {
inline constexpr int kPr=370;
inline constexpr const char* kMergeShaShort="f342236a";
inline constexpr double kDockHeightFraction=0.56;
inline constexpr double kDockMinMaxHeight=240.0;
inline constexpr double kDockWidthCap=560.0;
inline constexpr double kHudWidthCap=480.0;
inline constexpr double kDockBottomPad=12.0;
inline constexpr double kHudBottomPad=72.0;
inline constexpr double kDragPillWidth=36.0;
inline constexpr double kDragPillHeight=4.0;
inline constexpr double kToggleMinTarget=48.0;
inline constexpr double kBodyShapeStandaloneFraction=0.55;
inline constexpr double kSystemDialogFraction=0.65;
inline constexpr double kSystemDialogFallback=480.0;
inline bool planOk(bool a,bool b,bool c,bool d,bool e,bool f,bool g,
                   bool h,bool i,bool j){return a&&b&&c&&d&&e&&f&&g&&h&&i&&j;}

enum class Mode{None,DockedViewport,ModalSheet};
enum class Tool{None,ToolsMenu,QuickPrefs,Ao,Phototools,EepEditor,
  Poser,BodyShape,VoiceMixer,RlvaAudit,LovenseControl,BuildStudio};
inline constexpr int kToolCount=12;
inline constexpr int kDockedCount=5;
inline constexpr int kModalCount=6;

/* D-C534-1: exhaustive deterministic routing; unknown enum
 * values (ABI drift) fail closed to None, never a host. */
inline Mode presentationMode(Tool t){
  switch(t){
    case Tool::Phototools: case Tool::EepEditor: case Tool::Poser:
    case Tool::BodyShape: case Tool::BuildStudio:
      return Mode::DockedViewport;
    case Tool::ToolsMenu: case Tool::QuickPrefs: case Tool::Ao:
    case Tool::VoiceMixer: case Tool::RlvaAudit:
    case Tool::LovenseControl: return Mode::ModalSheet;
    case Tool::None: return Mode::None;
  } return Mode::None; }
inline bool validTool(int v){return v>=0&&v<kToolCount;}
inline Mode modeForIndex(int v){
  return validTool(v)?presentationMode(static_cast<Tool>(v)):Mode::None;}
inline const char* toolName(Tool t){
  switch(t){
    case Tool::None:return "NONE"; case Tool::ToolsMenu:return "TOOLS_MENU";
    case Tool::QuickPrefs:return "QUICK_PREFS"; case Tool::Ao:return "AO";
    case Tool::Phototools:return "PHOTOTOOLS";
    case Tool::EepEditor:return "EEP_EDITOR"; case Tool::Poser:return "POSER";
    case Tool::BodyShape:return "BODY_SHAPE";
    case Tool::VoiceMixer:return "VOICE_MIXER";
    case Tool::RlvaAudit:return "RLVA_AUDIT";
    case Tool::LovenseControl:return "LOVENSE_CONTROL";
    case Tool::BuildStudio:return "BUILD_STUDIO";
  } return "NONE"; }
inline const char* modeName(Mode m){
  return m==Mode::DockedViewport?"DOCKED_VIEWPORT":
         m==Mode::ModalSheet?"MODAL_SHEET":"NONE"; }
inline bool isLiveVisualEditor(Tool t){
  return presentationMode(t)==Mode::DockedViewport; }

/* D-C534-2: one gate for both hosts (origin: docked computed
 * inside, modal under outer !zen&&pick==null; same result).
 * Snapshot preview suppresses both; exactly one host max. */
struct HostPlan{bool docked=false,modal=false,chatBarVisible=true;
  bool bottomHudVisible=false;};
inline HostPlan hostPlan(Tool t,bool zen,bool pickActive,
                         bool snapshotPreview,bool seated,bool banner){
  HostPlan p; bool gate=!zen&&!pickActive&&!snapshotPreview;
  p.docked=gate&&presentationMode(t)==Mode::DockedViewport;
  p.modal=gate&&presentationMode(t)==Mode::ModalSheet;
  p.chatBarVisible=presentationMode(t)!=Mode::DockedViewport;
  p.bottomHudVisible=!zen&&(seated||banner||pickActive||p.docked);
  return p; }

/* D-C534-3: geometry. Origin floors (240) can exceed a tiny
 * viewport and 560 cap is widthIn max (safe); NaN/negative
 * viewport in origin yields floor/garbage. Linux: non-finite
 * or <=0 -> 0 (host not laid out), result clamped to the
 * viewport so the dock never covers the whole 3D view. */
inline double sane(double v){return std::isfinite(v)&&v>0?v:0.0;}
inline double dockMaxHeight(double viewportH){
  double v=sane(viewportH); if(v==0)return 0;
  return std::min(v,std::max(kDockMinMaxHeight,v*kDockHeightFraction)); }
inline double dockWidth(double viewportW){
  double v=sane(viewportW); return std::min(v,kDockWidthCap); }
inline double hudWidthCap(bool docked){return docked?kDockWidthCap:kHudWidthCap;}
inline double bottomPad(bool pickActive,bool docked){
  return (pickActive||docked)?kDockBottomPad:kHudBottomPad; }
inline double systemDialogMaxHeight(double windowH){
  double v=sane(windowH);
  if(v==0)return kSystemDialogFallback;
  return std::min(v,std::max(kDockMinMaxHeight,v*kSystemDialogFraction)); }
inline double bodyShapeHeight(double viewportH,bool embedded,bool expanded){
  if(!expanded||embedded)return 0; /* embedded: host bounds it */
  return sane(viewportH)*kBodyShapeStandaloneFraction; }

/* D-C534-4: flat embedded chrome = exactly one chrome layer.
 * Embedded keeps title/header/divider/focus/scroll; drops
 * surface/border/shadow/outer padding/spine duplication. */
struct ChromePlan{bool outerSurface,border,shadow,outerPadding;
  bool paneTitle,header,divider,focusRequester,scrollableBody;};
inline ChromePlan chromePlan(bool embedded,bool scrollable){
  return {!embedded,!embedded,!embedded,!embedded,
          true,true,true,true,scrollable}; }
inline int chromeLayers(bool embedded){return embedded?1:2;}
/* Origin: override ?: default -- a blank override stays
 * blank (unnamed close button). Linux: blank falls back. */
inline std::string closeDescription(const std::string& title,
                                    const std::string& overrideText){
  auto blank=[](const std::string&s){
    return s.find_first_not_of(" \t\r\n")==std::string::npos;};
  if(!blank(overrideText))return overrideText;
  return "Close "+(blank(title)?std::string("panel"):title); }

/* D-C534-5: formerly capped drawers: fixed caps removed,
 * scrollable body + embedded forwarding mandatory. */
struct DrawerInfo{const char* name;double formerCap;bool scrollable;
  bool embeddedParam;bool collapseToggle;const char* toggleTag;};
inline constexpr DrawerInfo kDrawers[]={
  {"QuickPrefsDrawer",440,true,true,false,""},
  {"WorldAoDrawer",430,true,true,false,""},
  {"PhototoolsDrawer",440,true,true,true,"phototools_collapse_toggle"},
  {"PoserDrawer",460,true,true,true,"poser_collapse_toggle"},
  {"BuildStudioSheet",420,true,true,true,"build_studio_collapse_toggle"},
  {"EepEditorDialog",420,true,true,false,""}};
inline constexpr int kDrawerCount=6;
inline bool isFormerFixedCap(double v){
  return v==420||v==430||v==440||v==460; }
inline bool hasCollapseToggle(Tool t){
  return t==Tool::BodyShape||t==Tool::Phototools||
         t==Tool::Poser||t==Tool::BuildStudio; }
inline const char* collapseToggleTag(Tool t){
  switch(t){case Tool::BodyShape:return "shape_sheet_toggle";
    case Tool::Phototools:return "phototools_collapse_toggle";
    case Tool::Poser:return "poser_collapse_toggle";
    case Tool::BuildStudio:return "build_studio_collapse_toggle";
    default:return "";} }
/* Expanded state: origin rememberSaveable default true,
 * header stays, body hidden when collapsed. Linux session
 * state only (no new XDG key invented). */
struct ExpandedState{bool expanded=true;
  void toggle(){expanded=!expanded;} bool showBody()const{return expanded;}};

/* D-C534-6: inset surfaces. Linux has no nav bar/IME sheet
 * padding: translation is QDockWidget/QDialog respecting
 * panel/taskbar geometry + on-screen keyboard (Qt input
 * method) -- recorded, not faked as Android insets. */
enum class Surface{DockedHost,ModalHost,CameraSheet,SharedMedia,
  Places,SystemDialog};
struct InsetPlan{bool navigationBars,ime;};
inline InsetPlan insetPlan(Surface s){
  switch(s){case Surface::Places:case Surface::SystemDialog:
      return {false,true};
    default:return {true,true};} }
inline bool embeddedForwarded(const char* surface){
  /* Voice/Rlva/Lovense/ToolsMenu/SharedMedia + all docked. */
  std::string s=surface?surface:"";
  return s=="VoiceControlsSheet"||s=="RlvaAuditSheet"||
    s=="LovenseControlSheet"||s=="ToolsMenu"||s=="SharedMediaSheet"||
    s=="PhototoolsDrawer"||s=="EepEditorDialog"||s=="PoserDrawer"||
    s=="BodyShapeStudioSheet"||s=="BuildStudioSheet"; }

/* D-C534-7: Linux translation: docked = non-modal bottom
 * QDockWidget (viewport above stays interactive, keyboard
 * focus in dock, Esc returns focus to viewport, AT-SPI
 * pane title, splitter resize); modal = QDialog sheet.
 * No scrim for docked; modal blocks viewport input. */
struct LinuxHostPlan{bool modal,scrim,viewportInteractive;
  bool splitterResizable,escReturnsFocus;const char* qtHost;};
inline LinuxHostPlan linuxHostPlan(Mode m){
  if(m==Mode::DockedViewport)
    return {false,false,true,true,true,"QDockWidget(bottom,non-modal)"};
  if(m==Mode::ModalSheet)
    return {true,true,false,false,true,"QDialog(modal)"};
  return {false,false,true,false,false,"none"}; }
} // namespace linkpoint::worldtoolhost
