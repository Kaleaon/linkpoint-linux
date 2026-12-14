#include "linkpoint_linux/ModalOverlayGating.h"
#include "linkpoint_base.h"
#include <cmath>
#include <cstdio>
#include <limits>
#include <string>
using namespace linkpoint::modalgating;
static int ok=0,bad=0;
static void ck(const char*n,long long got,long long want){
  if(got==want){++ok;std::printf("[ok] %s\n",n);}
  else{++bad;std::printf("[FAIL] %s got %lld want %lld\n",n,got,want);}}
static void cks(const char*n,const std::string&got,const std::string&want){
  ck(n,got==want?1:0,1);}
int main(){
  ck("cycle",kCycle,582);ck("pr",kPr,645);ck("decisions",kDecisions,8);
  ck("pr files",kPrFiles,4);ck("pr add",kPrAdd,133);ck("pr del",kPrDel,4);
  ck("tools",kToolCount,13);ck("docked count",kDockedCount,7);
  ck("modal count",kModalCount,5);ck("blocking terms",kBlockingTerms,13);
  cks("merge sha",kMergeSha,"906752ac59808d556857972eed1b54d83dc83da7");
  cks("head sha",kHeadSha,"f96e0097ce5ba29f343bb80caf41631d01c61a1d");
  cks("base sha",kBaseSha,"e0929e22a441adff029bda546979da04e0205bbb");
  /* D1 table */
  const Tool docked[]={Tool::QuickPrefs,Tool::Ao,Tool::Phototools,
    Tool::EepEditor,Tool::Poser,Tool::BodyShape,Tool::BuildStudio};
  for(Tool t:docked){
    ck("docked mode",presentationMode(t)==Mode::DockedViewport,1);
    ck("docked no gate",toolGatesInput(t),0);
    OverlayTerms o;o.activeTool=t;
    ck("docked overlay open false",anyOverlayOpen(o),0);
    ck("docked legacy gated",legacyAnyOverlayOpen(o),1);}
  const Tool modal[]={Tool::ToolsMenu,Tool::VoiceMixer,Tool::RlvaAudit,
    Tool::LovenseControl,Tool::AvatarHealth};
  for(Tool t:modal){
    ck("modal mode",presentationMode(t)==Mode::ModalSheet,1);
    ck("modal gates",toolGatesInput(t),1);
    OverlayTerms o;o.activeTool=t;
    ck("modal overlay open",anyOverlayOpen(o),1);}
  ck("none mode",presentationMode(Tool::None)==Mode::None,1);
  ck("none no gate",toolGatesInput(Tool::None),0);
  cks("avatar health name",toolName(Tool::AvatarHealth),"AVATAR_HEALTH");
  cks("tools menu name",toolName(Tool::ToolsMenu),"TOOLS_MENU");
  cks("quick prefs name",toolName(Tool::QuickPrefs),"QUICK_PREFS");
  cks("modal mode name",modeName(Mode::ModalSheet),"MODAL_SHEET");
  cks("docked mode name",modeName(Mode::DockedViewport),"DOCKED_VIEWPORT");
  cks("none mode name",modeName(Mode::None),"NONE");
  ck("camera no gate",cameraControlsGateInput(),0);
  ck("docked panel no gate",dockedPanelGatesInput(),0);
  ck("unknown fails closed",modeForIndex(999)==Mode::ModalSheet,1);
  ck("negative fails closed",modeForIndex(-1)==Mode::ModalSheet,1);
  ck("index0 none",modeForIndex(0)==Mode::None,1);
  /* D2 terms */
  {OverlayTerms o;ck("empty no overlay",anyOverlayOpen(o),0);
   ck("empty term count",blockingTermCount(o),0);}
  {OverlayTerms o;o.camControlsExpanded=true;
   ck("camera excluded",anyOverlayOpen(o),0);
   ck("camera legacy gated",legacyAnyOverlayOpen(o),1);}
  {OverlayTerms o;o.diagnosticPickMode=true;
   ck("diagnostic excluded",anyOverlayOpen(o),0);}
  {OverlayTerms o;o.hoverPopover=true;
   ck("hover excluded",anyOverlayOpen(o),0);}
  {OverlayTerms o;o.activeTool=Tool::Ao;o.camControlsExpanded=true;
   o.diagnosticPickMode=true;o.hoverPopover=true;
   ck("all excluded together",anyOverlayOpen(o),0);}
  bool OverlayTerms::*fields[]={&OverlayTerms::selectedPick,
    &OverlayTerms::sharedMediaTarget,&OverlayTerms::hudMenuOpen,
    &OverlayTerms::hudEditLayoutMode,&OverlayTerms::chatMiniFeedExpanded,
    &OverlayTerms::showSnapshotPreview,&OverlayTerms::capturing360,
    &OverlayTerms::pendingTeleportPrompt,
    &OverlayTerms::pendingChatCommandPrompt,&OverlayTerms::groupInspector,
    &OverlayTerms::parcelInspector,&OverlayTerms::activeTeleport,
    &OverlayTerms::activeError};
  for(auto f:fields){OverlayTerms o;o.*f=true;
    ck("blocking term gates",anyOverlayOpen(o),1);
    ck("blocking term count1",blockingTermCount(o),1);
    o.activeTool=Tool::Phototools;o.camControlsExpanded=true;
    ck("blocking term gates with docked",anyOverlayOpen(o),1);}
  {OverlayTerms o;o.selectedPick=true;o.activeError=true;
   ck("term count2",blockingTermCount(o),2);}
  /* D3 propagation */
  {OverlayTerms o;o.activeTool=Tool::ToolsMenu;
   ck("active propagates",propagatedOverlayOpen(true,o),1);
   ck("inactive clears",propagatedOverlayOpen(false,o),0);
   o.activeTool=Tool::Ao;
   ck("active docked false",propagatedOverlayOpen(true,o),0);}
  /* D4 gate */
  {InputGate g;ck("live default",g.locomotionLive(),1);
   ck("axis dispatch",g.dispatchAxis(1,-1,1),1);
   ck("fwd held",g.moveForward>0.5,1);
   ck("yaw held",g.turnYaw<-0.5,1);
   ck("up held",g.moveUp>0.5,1);
   g.setOverlayOpen(true);
   ck("modal clears axes",g.moveForward==0&&g.turnYaw==0&&g.moveUp==0,1);
   ck("modal blocks axis",g.dispatchAxis(1,0,0),0);
   g.setOverlayOpen(false);
   ck("modal close relives",g.locomotionLive(),1);
   ck("axis after close",g.dispatchAxis(0.5,0,0),1);}
  {InputGate g;g.dispatchAxis(1,1,1);g.setViewportFocused(false);
   ck("focus loss clears",g.moveForward==0&&g.turnYaw==0,1);
   ck("unfocused blocks",g.dispatchAxis(1,0,0),0);
   g.setViewportFocused(true);
   ck("viewport click restores",g.dispatchAxis(1,0,0),1);}
  {InputGate g;g.dispatchAxis(1,0,0);g.setTextInputFocused(true);
   ck("text clears",g.moveForward==0,1);
   ck("text blocks kb",worldConsumesKey(g,"W"),0);
   ck("text blocks stick",worldConsumesKey(g,"LeftStick"),0);
   ck("text blocks gamepad",worldConsumesKey(g,"GamepadA"),0);
   g.setTextInputFocused(false);
   ck("text blur relives",worldConsumesKey(g,"W"),1);}
  {InputGate g;g.dispatchAxis(1,0,0);g.setWorldActive(false);
   ck("deactivate clears",g.moveForward==0,1);
   ck("inactive blocks",g.locomotionLive(),0);}
  {InputGate g;const double nan=std::numeric_limits<double>::quiet_NaN();
   ck("nan axis dispatch",g.dispatchAxis(nan,nan,nan),1);
   ck("nan sanitized",g.moveForward==0&&g.turnYaw==0&&g.moveUp==0,1);}
  /* D5 keys */
  {InputGate g;
   const char* loco[]={"W","A","S","D","E","C","F","Shift+Ctrl+S",
     "GamepadA","LeftStick"};
   for(auto k:loco)ck("locomotion consumed docked-open",
     worldConsumesKey(g,k),1);
   const char* nav[]={"Tab","Shift+Tab","Enter","Space","Escape",
     "Up","Down","Left","Right"};
   for(auto k:nav){ck("nav class",classifyKey(k)==KeyClass::PanelNav,1);
     ck("nav not consumed focused",worldConsumesKey(g,k),0);}
   g.setViewportFocused(false);
   for(auto k:nav)ck("nav to panel",panelReceivesKey(g,k),1);
   for(auto k:loco)ck("loco blocked unfocused",
     worldConsumesKey(g,k),0);
   ck("other class",classifyKey("Q")==KeyClass::Other,1);}
  /* D6 esc order */
  ck("esc diagnostic",escTarget(1,1,1,1,1,1,1,Tool::Ao)==
     EscTarget::Diagnostic,1);
  ck("esc edit",escTarget(0,1,1,1,1,1,1,Tool::Ao)==EscTarget::HudEdit,1);
  ck("esc hover",escTarget(0,0,1,1,1,1,1,Tool::Ao)==EscTarget::Hover,1);
  ck("esc menu",escTarget(0,0,0,1,1,1,1,Tool::Ao)==EscTarget::HudMenu,1);
  ck("esc camera still",escTarget(0,0,0,0,1,1,1,Tool::Ao)==
     EscTarget::Camera,1);
  ck("esc shared",escTarget(0,0,0,0,0,1,1,Tool::Ao)==
     EscTarget::SharedMedia,1);
  ck("esc pick",escTarget(0,0,0,0,0,0,1,Tool::Ao)==EscTarget::Pick,1);
  ck("esc docked tool",escTarget(0,0,0,0,0,0,0,Tool::Ao)==
     EscTarget::Tool,1);
  ck("esc none",escTarget(0,0,0,0,0,0,0,Tool::None)==EscTarget::None,1);
  ck("focus returns",focusReturnsToInvoker(),1);
  /* D7/D8 */
  cks("docked host",dockedHostKind(),"QDockWidget");
  cks("modal host",modalHostKind(),"QDialog");
  ck("no scrim",dockedScrim(),0);
  ck("click restores",viewportClickRestoresFocus(),1);
  ck("not persisted",overlayStatePersisted(),0);
  ck("defects not copied",defectsNotCopied(),1);
  /* ABI */
  {int64_t v=0;ck("abi const cycle",
     lp_c582_modalgating_constant(0,&v)==LP_OK&&v==582,1);
   ck("abi const pr",lp_c582_modalgating_constant(1,&v)==LP_OK&&v==645,1);
   ck("abi const modal",lp_c582_modalgating_constant(3,&v)==LP_OK&&v==5,1);
   ck("abi const bad",lp_c582_modalgating_constant(99,&v)!=LP_OK,1);
   ck("abi const null",lp_c582_modalgating_constant(0,nullptr)!=LP_OK,1);
   const char*s=nullptr;
   ck("abi string",lp_c582_modalgating_string(1,&s)==LP_OK&&
      std::string(s)=="modal_overlay_gating_harness",1);
   ck("abi string bad",lp_c582_modalgating_string(99,&s)!=LP_OK,1);
   int32_t d=0;
   for(int i=0;i<4;i++)ck("abi decision",
     lp_c582_modalgating_decision(i,&d)==LP_OK&&d==1,1);
   ck("abi decision bad",lp_c582_modalgating_decision(99,&d)!=LP_OK,1);
   ck("abi plan",lp_c582_modalgating_plan(1,1,1,1,1,1,1,1,1,1,&d)==LP_OK&&d==1,1);
   ck("abi plan false",lp_c582_modalgating_plan(1,1,1,1,1,1,1,1,1,0,&d)==LP_OK&&d==0,1);}
  std::printf("%d checks, %d failures\n",ok+bad,bad);
  return bad?1:0;
}
