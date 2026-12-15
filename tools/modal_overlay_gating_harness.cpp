#include "linkpoint_linux/ModalOverlayGating.h"
#include "linkpoint_linux/SessionModalCoordinator.h"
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
  /* c625 session modal coordinator (Apple 87da9e78) */
  {using namespace linkpoint::sessionmodal;
   ck("c625 cycle",linkpoint::sessionmodal::kCycle,625);ck("c625 decisions",linkpoint::sessionmodal::kDecisions,5);
   cks("c625 origin",kOriginSha,"87da9e7840b4a97213c82f75454532ef7b61a1b6");
   cks("c625 slurl key",kSlurlTitleKey,"shell.app_shell.teleport_to_slurl_title");
   ResidentProfileTarget bare{"self","Resident Test",ProfileLoadState::PendingBaseVerb,"",false};
   ck("c625 bare pending",bare.loadState==ProfileLoadState::PendingBaseVerb,1);
   cks("c625 pending name",loadStateName(bare.loadState),"pending_base_verb");
   Coordinator c;c.showAccountHub();
   ck("c625 hub active",c.activeModal()==ActiveModal::AccountHub,1);
   auto t=c.openMyProfile("self","Resident Test",false,true);
   ck("c625 opened",t.has_value(),1);
   ck("c625 opened loading",t&&t->loadState==ProfileLoadState::Loading,1);
   cks("c625 loading name",loadStateName(ProfileLoadState::Loading),"loading");
   ck("c625 bare ne opened",t&&bare!=*t,1);
   ck("c625 stored target",c.profileTarget()&&t&&*c.profileTarget()==*t,1);
   ck("c625 hub dismissed first",c.activeModal()==ActiveModal::None,1);
   ck("c625 pending is profile",c.pendingTransition()&&t&&*c.pendingTransition()==*t,1);
   ck("c625 complete dismissal",c.completeDismissal(),1);
   ck("c625 profile active",c.activeModal()==ActiveModal::ResidentProfile,1);
   ck("c625 pending cleared",c.pendingTransition().has_value(),0);
   ck("c625 second dismissal noop",c.completeDismissal(),0);
   Coordinator c2;auto t2=c2.openMyProfile("self","More Hub User",false,true);
   ck("c625 direct loading",t2&&t2->loadState==ProfileLoadState::Loading,1);
   ck("c625 direct active",c2.activeModal()==ActiveModal::ResidentProfile,1);
   ck("c625 direct no pending",c2.pendingTransition().has_value(),0);
   ck("c625 direct not hub",c2.activeModal()!=ActiveModal::HubAccountsAndLogs,1);
   Coordinator c3;auto t3=c3.openMyProfile("self","Cached",true,true);
   ck("c625 cached loaded",t3&&t3->loadState==ProfileLoadState::Loaded,1);
   Coordinator c4;c4.showAccountHub();
   ck("c626 empty id refused",c4.openMyProfile("","X",false,false).has_value(),0);
   ck("c626 refused dismisses hub",c4.activeModal()==ActiveModal::None,1);
   ck("c626 refused no pending",c4.pendingTransition().has_value(),0);
   Coordinator c5;c5.showAccountHub();c5.openMyProfile("a","A",false,true);
   c5.openMyProfile("b","B",false,true);
   ck("c625 latest pending wins",c5.pendingTransition()&&c5.pendingTransition()->id=="b",1);
   c5.sessionEnded();
   ck("c625 session end clears",c5.activeModal()==ActiveModal::None&&!c5.pendingTransition()&&!c5.profileTarget(),1);
   ck("c625 no resurrection",c5.completeDismissal(),0);
   Coordinator c6;c6.showHubAccountsAndLogs();
   ck("c625 slurl request",c6.requestSlurlTeleport("Region/1/2/3"),1);
   ck("c625 slurl shown",c6.slurlAlertShown(),1);
   ck("c625 slurl keeps modal",c6.activeModal()==ActiveModal::HubAccountsAndLogs,1);
   ck("c625 slurl not header sheet",c6.slurlAlertAttachesToHeader(),0);
   ck("c625 slurl not replacing",c6.slurlAlertReplacesModal(),0);
   cks("c625 slurl title key",c6.slurlAlertTitleKey(),kSlurlTitleKey);
   c6.requestSlurlTeleport("Other/4/5/6");
   auto d=c6.confirmSlurlTeleport();
   ck("c625 slurl latest confirm",d&&*d=="Other/4/5/6",1);
   ck("c625 slurl cleared",c6.slurlAlertShown(),0);
   ck("c625 slurl reconfirm none",c6.confirmSlurlTeleport().has_value(),0);
   Coordinator c7;c7.requestSlurlTeleport("R/1/2/3");c7.dismissSlurlTeleport();
   ck("c625 slurl dismiss none",c7.confirmSlurlTeleport().has_value(),0);
   ck("c625 slurl empty refused",c7.requestSlurlTeleport(""),0);
   ck("c625 sessionModalOk",sessionModalOk(),1);
   ck("c625 planOk",linkpoint::sessionmodal::planOk(1,1,1,1,1,1,1,1,1,1),1);
   int64_t v=0;ck("c625 abi constant",lp_c625_sessionmodal_constant(1,&v)==LP_OK&&v==625,1);
   const char*s=nullptr;ck("c625 abi string",lp_c625_sessionmodal_string(3,&s)==LP_OK&&std::string(s)==kSlurlTitleKey,1);
   int32_t dv=0;for(int i=0;i<4;i++)ck("c625 abi decision",lp_c625_sessionmodal_decision(i,&dv)==LP_OK&&dv==1,1);
   ck("c625 abi bad",lp_c625_sessionmodal_decision(99,&dv)!=LP_OK,1);}
  /* c626 disconnected profile unavailable (Apple 5afa436e) */
  {using namespace linkpoint::sessionmodal;
   ck("c626 cycle",kCycle626,626);ck("c626 decisions",kDecisions626,5);
   cks("c626 origin",kOriginSha626,"5afa436e777e21e2a74fd3a9386b850f806eac71");
   cks("c626 reason key",kNotConnectedReasonKey,"profile.load_state.not_connected");
   cks("c626 unavailable name",loadStateName(ProfileLoadState::Unavailable),"unavailable");
   Coordinator c;c.showAccountHub();
   auto t=c.openMyProfile("self","Resident Test",false,false);
   ck("c626 disconnected opened",t.has_value(),1);
   ck("c626 disconnected unavailable",t&&t->loadState==ProfileLoadState::Unavailable,1);
   ck("c626 not loading offline",t&&t->loadState!=ProfileLoadState::Loading,1);
   cks("c626 reason is key",t?t->unavailableReasonKey.c_str():"",kNotConnectedReasonKey);
   ck("c626 reason not english",t&&t->unavailableReasonKey.find("Not connected")==std::string::npos,1);
   ck("c626 uncached flag",t&&!t->hasCachedDetails,1);
   ck("c626 no fetch offline",c.lastProfileFetchIssued(),0);
   ck("c626 hub dismissed first",c.activeModal()==ActiveModal::None,1);
   ck("c626 pending unavailable",c.pendingTransition()&&t&&*c.pendingTransition()==*t,1);
   ck("c626 stored unavailable",c.profileTarget()&&t&&*c.profileTarget()==*t,1);
   ck("c626 complete dismissal",c.completeDismissal(),1);
   ck("c626 profile active offline",c.activeModal()==ActiveModal::ResidentProfile,1);
   Coordinator c2;auto t2=c2.openMyProfile("self","More Hub User",false,false);
   ck("c626 direct unavailable",t2&&t2->loadState==ProfileLoadState::Unavailable,1);
   ck("c626 direct active",c2.activeModal()==ActiveModal::ResidentProfile,1);
   ck("c626 direct no pending",c2.pendingTransition().has_value(),0);
   ck("c626 direct not hub",c2.activeModal()!=ActiveModal::HubAccountsAndLogs,1);
   Coordinator c3;auto t3=c3.openMyProfile("self","Cached",true,false);
   ck("c626 cached offline unavailable",t3&&t3->loadState==ProfileLoadState::Unavailable,1);
   ck("c626 cached retained",t3&&t3->hasCachedDetails,1);
   ck("c626 cached offline no fetch",c3.lastProfileFetchIssued(),0);
   Coordinator c4;auto t4=c4.openMyProfile("self","Cached",true,true);
   ck("c626 cached online loaded",t4&&t4->loadState==ProfileLoadState::Loaded,1);
   cks("c626 loaded no reason",t4?t4->unavailableReasonKey.c_str():"x","");
   ck("c626 online fetch issued",c4.lastProfileFetchIssued(),1);
   Coordinator c5;auto t5=c5.openMyProfile("self","",false,false);
   cks("c626 empty name resident",t5?t5->name.c_str():"","Resident");
   Coordinator c6;c6.showHubAccountsAndLogs();
   ck("c626 empty id other modal",c6.openMyProfile("","X",false,true).has_value(),0);
   ck("c626 other modal untouched",c6.activeModal()==ActiveModal::HubAccountsAndLogs,1);
   Coordinator c7;c7.openMyProfile("self","A",false,true);
   ck("c626 stale before",c7.profileTarget().has_value(),1);
   c7.showAccountHub();c7.openMyProfile("","X",false,false);
   ck("c626 stale target cleared",c7.profileTarget().has_value(),0);
   ck("c626 stale hub dismissed",c7.activeModal()==ActiveModal::None,1);
   Coordinator c8;int g0=c8.fetchGeneration();
   c8.openMyProfile("self","A",false,true);int g1=c8.fetchGeneration();
   c8.openMyProfile("self","A",false,false);
   ck("c626 generation bumps",g1==g0+1&&c8.fetchGeneration()==g1+1,1);
   ck("c626 reconnect fetch gate",c8.lastProfileFetchIssued(),0);
   ResidentProfileTarget un{"self","A",ProfileLoadState::Unavailable,kNotConnectedReasonKey,false};
   ResidentProfileTarget ld{"self","A",ProfileLoadState::Loading,"",false};
   ck("c626 equality includes state",un!=ld,1);
   ck("c626 sessionModal626Ok",sessionModal626Ok(),1);
   ck("c626 planOk",linkpoint::sessionmodal::planOk(1,1,1,1,1,1,1,1,1,1),1);
   int64_t v=0;ck("c626 abi constant",lp_c626_sessionmodal_constant(1,&v)==LP_OK&&v==626,1);
   const char*st=nullptr;ck("c626 abi string",lp_c626_sessionmodal_string(3,&st)==LP_OK&&std::string(st)==kNotConnectedReasonKey,1);
   int32_t dv=0;for(int i=0;i<4;i++)ck("c626 abi decision",lp_c626_sessionmodal_decision(i,&dv)==LP_OK&&dv==1,1);
   ck("c626 abi bad",lp_c626_sessionmodal_decision(99,&dv)!=LP_OK,1);}
  std::printf("%d checks, %d failures\n",ok+bad,bad);
  return bad?1:0;
}
