#pragma once
/* Mirror cycle 582: Android PR #645 "separate modal
 * overlay gating from docked viewport panels".
 * Qt-free exact contract, Linux desktop (C++ + Qt6,
 * mouse+keyboard, resizable multi-window).
 * Origin merge 906752ac59808d556857972eed1b54d83dc83da7,
 * head f96e0097ce5ba29f343bb80caf41631d01c61a1d, base
 * e0929e22a441adff029bda546979da04e0205bbb, 4 files
 * +133/-4, read exact via PAT gh.py pulls/645+files +
 * WorldScreen.kt at merge (GH_LIMIT=1000000, uppercase).
 * Range e63c6fe3..906752ac also carries PR #619
 * login-draft -- queued separately, not mirrored here.
 * Not shipped: latest release v2.0.0.574 target
 * ae322363 predates #645. Qt6 wiring + base linux .so
 * U-66 pending, contract-only, labelled.
 *
 * D-C582-1 tool table (Android ActiveWorldTool exact):
 * modal sheet (5) TOOLS_MENU, VOICE_MIXER, RLVA_AUDIT,
 * LOVENSE_CONTROL, AVATAR_HEALTH; docked viewport (7)
 * QUICK_PREFS, AO, PHOTOTOOLS, EEP_EDITOR, POSER,
 * BODY_SHAPE, BUILD_STUDIO; NONE. Camera Controls is a
 * separate non-modal docked panel (camControlsExpanded),
 * never a tool term. Linux: modal = QDialog (application-
 * modal within the world window), docked = QDockWidget/
 * QSplitter pane, camera = docked pane; never a sheet.
 * AVATAR_HEALTH is new to the Linux table (c569 had 4
 * modal, no AvatarHealth) -- added here, c569 credited.
 * D-C582-2 anyOverlayOpen = selectedPick, sharedMedia,
 * modal-sheet tool, hudMenu, hudEditLayout,
 * chatMiniFeed, snapshotPreview, capturing360,
 * pendingTeleportPrompt, pendingChatCommandPrompt,
 * groupInspector, parcelInspector, activeTeleport,
 * activeError (13 blocking terms + modal tool).
 * Excluded by design: every docked tool,
 * camControlsExpanded, diagnosticPickMode, hover
 * popover. Old rule (any tool != NONE || camera) is
 * retired: it froze locomotion behind docked panels.
 * D-C582-3 propagation: overlayOpen = isActive ?
 * anyOverlayOpen : false. Inactive world never holds
 * the gate; reactivation recomputes from live terms,
 * never a stale latched value.
 * D-C582-4 hardware locomotion gate: keyboard + gamepad
 * world bindings live iff worldActive && viewportFocused
 * && !textInputFocused && !overlayOpen. Docked panel or
 * Camera Controls open alone changes nothing: W/D/E/C,
 * F fly, Shift+Ctrl+S sit, left stick, gamepad A all
 * stay live. Any gate closing (focus loss, text focus,
 * modal opens, world deactivates) clears held axes --
 * no stuck movement. Clicking the viewport restores
 * focus and locomotion with the docked panel still open.
 * D-C582-5 focus passthrough: viewport unfocused (focus
 * inside docked panel) passes Tab, Shift+Tab, Enter,
 * Space, Escape, arrow keys to the panel (Qt focus
 * chain / AT-SPI), axes cleared. Text-field focus
 * suppresses keyboard AND gamepad world bindings.
 * D-C582-6 dismissal unchanged: Esc order diagnostic,
 * hud-edit, hover, hud-menu, camera, shared-media,
 * pick, tool. Non-gating is not non-dismissible:
 * Camera Controls and docked tools still close on Esc
 * and focus returns to the invoking control.
 * D-C582-7 Qt6 parameters: QDockWidget non-modal (no
 * scrim, viewport stays interactive, tear-off allowed),
 * modal QDialog blocks world input only, viewport
 * QWidget StrongFocus + click-to-focus, panel widgets
 * keep their own Tab order, AT-SPI roles unchanged,
 * no XDG persistence of overlay state (session-only).
 * D-C582-8 defects not copied: Android locks this with
 * source-substring assertions (brittle to formatting /
 * renaming) -- Linux pins the semantic table + gate
 * instead; unknown tool index fails CLOSED (treated
 * modal, gate held) rather than silently non-modal;
 * non-finite axis values sanitize to 0; gate transitions
 * clear axes exactly once, no per-frame re-clear that
 * would eat a fresh keypress after refocus.
 */
#include <cmath>
#include <cstdint>
#include <string>

namespace linkpoint::modalgating {
inline constexpr int kCycle=582;
inline constexpr int kPr=645;
inline constexpr int kDecisions=8;
inline constexpr int kPrFiles=4;
inline constexpr int kPrAdd=133;
inline constexpr int kPrDel=4;
inline constexpr const char* kMergeSha=
  "906752ac59808d556857972eed1b54d83dc83da7";
inline constexpr const char* kHeadSha=
  "f96e0097ce5ba29f343bb80caf41631d01c61a1d";
inline constexpr const char* kBaseSha=
  "e0929e22a441adff029bda546979da04e0205bbb";
inline bool planOk(bool a,bool b,bool c,bool d,bool e,bool f,bool g,
                   bool h,bool i,bool j){return a&&b&&c&&d&&e&&f&&g&&h&&i&&j;}

/* D-C582-1 */
enum class Mode{None,DockedViewport,ModalSheet};
enum class Tool{None,ToolsMenu,QuickPrefs,Ao,Phototools,
  EepEditor,Poser,BodyShape,VoiceMixer,RlvaAudit,
  LovenseControl,AvatarHealth,BuildStudio};
inline constexpr int kToolCount=13;
inline constexpr int kDockedCount=7;
inline constexpr int kModalCount=5;
inline constexpr int kBlockingTerms=13;
inline Mode presentationMode(Tool t){
  switch(t){
    case Tool::QuickPrefs: case Tool::Ao:
    case Tool::Phototools: case Tool::EepEditor:
    case Tool::Poser: case Tool::BodyShape:
    case Tool::BuildStudio: return Mode::DockedViewport;
    case Tool::ToolsMenu: case Tool::VoiceMixer:
    case Tool::RlvaAudit: case Tool::LovenseControl:
    case Tool::AvatarHealth: return Mode::ModalSheet;
    case Tool::None: return Mode::None;
  } return Mode::ModalSheet; }
inline bool validTool(int v){return v>=0&&v<kToolCount;}
/* Unknown index fails closed: modal (D-C582-8). */
inline Mode modeForIndex(int v){
  return validTool(v)?presentationMode(static_cast<Tool>(v))
                     :Mode::ModalSheet; }
inline const char* toolName(Tool t){
  switch(t){
    case Tool::None:return "NONE";
    case Tool::ToolsMenu:return "TOOLS_MENU";
    case Tool::QuickPrefs:return "QUICK_PREFS";
    case Tool::Ao:return "AO";
    case Tool::Phototools:return "PHOTOTOOLS";
    case Tool::EepEditor:return "EEP_EDITOR";
    case Tool::Poser:return "POSER";
    case Tool::BodyShape:return "BODY_SHAPE";
    case Tool::VoiceMixer:return "VOICE_MIXER";
    case Tool::RlvaAudit:return "RLVA_AUDIT";
    case Tool::LovenseControl:return "LOVENSE_CONTROL";
    case Tool::AvatarHealth:return "AVATAR_HEALTH";
    case Tool::BuildStudio:return "BUILD_STUDIO";
  } return "UNKNOWN"; }
inline const char* modeName(Mode m){
  return m==Mode::DockedViewport?"DOCKED_VIEWPORT":
         m==Mode::ModalSheet?"MODAL_SHEET":"NONE"; }
inline bool toolGatesInput(Tool t){
  return presentationMode(t)==Mode::ModalSheet; }
inline bool cameraControlsGateInput(){return false;}
inline bool dockedPanelGatesInput(){return false;}

/* D-C582-2 */
struct OverlayTerms{
  Tool activeTool=Tool::None;
  bool camControlsExpanded=false;
  bool diagnosticPickMode=false;
  bool hoverPopover=false;
  bool selectedPick=false;
  bool sharedMediaTarget=false;
  bool hudMenuOpen=false;
  bool hudEditLayoutMode=false;
  bool chatMiniFeedExpanded=false;
  bool showSnapshotPreview=false;
  bool capturing360=false;
  bool pendingTeleportPrompt=false;
  bool pendingChatCommandPrompt=false;
  bool groupInspector=false;
  bool parcelInspector=false;
  bool activeTeleport=false;
  bool activeError=false;
};
inline bool anyOverlayOpen(const OverlayTerms& t){
  return t.selectedPick||t.sharedMediaTarget||
    toolGatesInput(t.activeTool)||t.hudMenuOpen||
    t.hudEditLayoutMode||t.chatMiniFeedExpanded||
    t.showSnapshotPreview||t.capturing360||
    t.pendingTeleportPrompt||t.pendingChatCommandPrompt||
    t.groupInspector||t.parcelInspector||
    t.activeTeleport||t.activeError; }
inline int blockingTermCount(const OverlayTerms& t){
  const bool terms[]={t.selectedPick,t.sharedMediaTarget,
    t.hudMenuOpen,t.hudEditLayoutMode,t.chatMiniFeedExpanded,
    t.showSnapshotPreview,t.capturing360,
    t.pendingTeleportPrompt,t.pendingChatCommandPrompt,
    t.groupInspector,t.parcelInspector,t.activeTeleport,
    t.activeError};
  int n=0; for(bool b:terms) if(b)n++; return n; }
/* Retired pre-#645 rule, kept only to prove the delta. */
inline bool legacyAnyOverlayOpen(const OverlayTerms& t){
  return t.selectedPick||t.sharedMediaTarget||
    t.activeTool!=Tool::None||t.camControlsExpanded||
    t.hudMenuOpen||t.hudEditLayoutMode||
    t.chatMiniFeedExpanded||t.showSnapshotPreview||
    t.capturing360||t.pendingTeleportPrompt||
    t.pendingChatCommandPrompt||t.groupInspector||
    t.parcelInspector||t.activeTeleport||t.activeError; }

/* D-C582-3 */
inline bool propagatedOverlayOpen(bool isActive,
                                  const OverlayTerms& t){
  return isActive?anyOverlayOpen(t):false; }

/* D-C582-4/5 */
struct InputGate{
  bool worldActive=true;
  bool viewportFocused=true;
  bool textInputFocused=false;
  bool overlayOpen=false;
  double moveForward=0,turnYaw=0,moveUp=0;
  bool locomotionLive()const{
    return worldActive&&viewportFocused&&
           !textInputFocused&&!overlayOpen; }
  void clearAxes(){moveForward=0;turnYaw=0;moveUp=0;}
  /* Apply a gate change; closing the gate clears axes. */
  void setOverlayOpen(bool v){
    if(v&&!overlayOpen)clearAxes();
    overlayOpen=v; }
  void setViewportFocused(bool v){
    if(!v&&viewportFocused)clearAxes();
    viewportFocused=v; }
  void setTextInputFocused(bool v){
    if(v&&!textInputFocused)clearAxes();
    textInputFocused=v; }
  void setWorldActive(bool v){
    if(!v&&worldActive)clearAxes();
    worldActive=v; }
  bool dispatchAxis(double fwd,double yaw,double up){
    if(!locomotionLive())return false;
    moveForward=std::isfinite(fwd)?fwd:0;
    turnYaw=std::isfinite(yaw)?yaw:0;
    moveUp=std::isfinite(up)?up:0;
    return true; }
};
enum class KeyClass{Locomotion,PanelNav,Other};
inline KeyClass classifyKey(const std::string& k){
  if(k=="W"||k=="A"||k=="S"||k=="D"||k=="E"||k=="C"||
     k=="F"||k=="Shift+Ctrl+S"||k=="GamepadA"||
     k=="LeftStick")return KeyClass::Locomotion;
  if(k=="Tab"||k=="Shift+Tab"||k=="Enter"||k=="Space"||
     k=="Escape"||k=="Up"||k=="Down"||k=="Left"||
     k=="Right")return KeyClass::PanelNav;
  return KeyClass::Other; }
/* True = world consumed the key; false = passes through
 * to the focused panel / text field. */
inline bool worldConsumesKey(const InputGate& g,
                             const std::string& k){
  return classifyKey(k)==KeyClass::Locomotion&&
         g.locomotionLive(); }
inline bool panelReceivesKey(const InputGate& g,
                             const std::string& k){
  return classifyKey(k)==KeyClass::PanelNav&&
         !g.viewportFocused; }

/* D-C582-6 */
enum class EscTarget{None,Diagnostic,HudEdit,Hover,HudMenu,
  Camera,SharedMedia,Pick,Tool};
inline EscTarget escTarget(bool diagnostic,bool hudEdit,
    bool hover,bool hudMenu,bool camera,bool sharedMedia,
    bool pick,Tool tool){
  if(diagnostic)return EscTarget::Diagnostic;
  if(hudEdit)return EscTarget::HudEdit;
  if(hover)return EscTarget::Hover;
  if(hudMenu)return EscTarget::HudMenu;
  if(camera)return EscTarget::Camera;
  if(sharedMedia)return EscTarget::SharedMedia;
  if(pick)return EscTarget::Pick;
  if(tool!=Tool::None)return EscTarget::Tool;
  return EscTarget::None; }
inline bool focusReturnsToInvoker(){return true;}

/* D-C582-7 */
inline const char* dockedHostKind(){return "QDockWidget";}
inline const char* modalHostKind(){return "QDialog";}
inline bool dockedScrim(){return false;}
inline bool viewportClickRestoresFocus(){return true;}
inline bool overlayStatePersisted(){return false;}

/* D-C582-8 */
inline bool defectsNotCopied(){
  OverlayTerms docked; docked.activeTool=Tool::QuickPrefs;
  docked.camControlsExpanded=true;
  return !anyOverlayOpen(docked)&&legacyAnyOverlayOpen(docked)&&
         modeForIndex(999)==Mode::ModalSheet&&
         modeForIndex(-1)==Mode::ModalSheet; }
}  // namespace linkpoint::modalgating
