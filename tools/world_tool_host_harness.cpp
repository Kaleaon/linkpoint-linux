/* Mirror cycle 534 harness: world tool host split. */
#include "linkpoint_linux/WorldToolHost.h"
#include "linkpoint_base.h"
#include <cmath>
#include <cstdio>
#include <cstring>
using namespace linkpoint::worldtoolhost;
static int fails=0;
static void ck(const char*n,bool ok){printf("[%s] %s\n",ok?"ok":"FAIL",n);if(!ok)fails++;}
static bool near(double a,double b){return std::fabs(a-b)<1e-9;}
int main(){
  ck("pr 370",kPr==370);
  ck("merge short",std::strcmp(kMergeShaShort,"f342236a")==0);
  ck("plan ok",planOk(1,1,1,1,1,1,1,1,1,1)&&!planOk(1,1,1,1,1,1,1,1,1,0));
  ck("tool count 12",kToolCount==12&&kDockedCount==5&&kModalCount==6);
  ck("counts sum",1+kDockedCount+kModalCount==kToolCount);
  /* routing exhaustive */
  ck("none mode",presentationMode(Tool::None)==Mode::None);
  ck("body docked",presentationMode(Tool::BodyShape)==Mode::DockedViewport);
  ck("photo docked",presentationMode(Tool::Phototools)==Mode::DockedViewport);
  ck("eep docked",presentationMode(Tool::EepEditor)==Mode::DockedViewport);
  ck("poser docked",presentationMode(Tool::Poser)==Mode::DockedViewport);
  ck("build docked",presentationMode(Tool::BuildStudio)==Mode::DockedViewport);
  ck("tools modal",presentationMode(Tool::ToolsMenu)==Mode::ModalSheet);
  ck("quick modal",presentationMode(Tool::QuickPrefs)==Mode::ModalSheet);
  ck("ao modal",presentationMode(Tool::Ao)==Mode::ModalSheet);
  ck("voice modal",presentationMode(Tool::VoiceMixer)==Mode::ModalSheet);
  ck("rlva modal",presentationMode(Tool::RlvaAudit)==Mode::ModalSheet);
  ck("lovense modal",presentationMode(Tool::LovenseControl)==Mode::ModalSheet);
  {int d=0,m=0,n=0;for(int i=0;i<kToolCount;i++){
     auto md=modeForIndex(i); if(md==Mode::DockedViewport)d++;
     else if(md==Mode::ModalSheet)m++; else n++;}
   ck("routing tally 5/6/1",d==5&&m==6&&n==1);}
  ck("invalid index none",modeForIndex(-1)==Mode::None&&modeForIndex(12)==Mode::None);
  ck("valid tool bounds",validTool(0)&&validTool(11)&&!validTool(12)&&!validTool(-1));
  ck("live visual",isLiveVisualEditor(Tool::Poser)&&!isLiveVisualEditor(Tool::Ao));
  ck("tool names",std::strcmp(toolName(Tool::BodyShape),"BODY_SHAPE")==0&&
     std::strcmp(toolName(Tool::LovenseControl),"LOVENSE_CONTROL")==0);
  ck("mode names",std::strcmp(modeName(Mode::DockedViewport),"DOCKED_VIEWPORT")==0&&
     std::strcmp(modeName(Mode::ModalSheet),"MODAL_SHEET")==0&&
     std::strcmp(modeName(Mode::None),"NONE")==0);
  /* host gates */
  {auto p=hostPlan(Tool::Poser,false,false,false,false,false);
   ck("docked active",p.docked&&!p.modal); ck("chat hidden docked",!p.chatBarVisible);
   ck("hud visible docked",p.bottomHudVisible);}
  {auto p=hostPlan(Tool::Ao,false,false,false,false,false);
   ck("modal active",p.modal&&!p.docked); ck("chat visible modal",p.chatBarVisible);}
  ck("zen suppresses docked",!hostPlan(Tool::Poser,true,false,false,false,false).docked);
  ck("zen suppresses modal",!hostPlan(Tool::Ao,true,false,false,false,false).modal);
  ck("pick suppresses docked",!hostPlan(Tool::Poser,false,true,false,false,false).docked);
  ck("pick suppresses modal",!hostPlan(Tool::Ao,false,true,false,false,false).modal);
  ck("snapshot suppresses docked",!hostPlan(Tool::Poser,false,false,true,false,false).docked);
  ck("snapshot suppresses modal",!hostPlan(Tool::Ao,false,false,true,false,false).modal);
  {auto p=hostPlan(Tool::None,false,false,false,false,false);
   ck("none no host",!p.docked&&!p.modal&&p.chatBarVisible&&!p.bottomHudVisible);}
  ck("hud seated",hostPlan(Tool::None,false,false,false,true,false).bottomHudVisible);
  ck("hud banner",hostPlan(Tool::None,false,false,false,false,true).bottomHudVisible);
  ck("hud pick",hostPlan(Tool::None,false,true,false,false,false).bottomHudVisible);
  ck("hud zen off",!hostPlan(Tool::None,true,false,false,true,true).bottomHudVisible);
  {bool one=true;for(int i=0;i<kToolCount;i++){
     auto p=hostPlan(static_cast<Tool>(i),false,false,false,false,false);
     if(p.docked&&p.modal)one=false;}
   ck("exactly one host max",one);}
  /* geometry */
  ck("dock height 1000",near(dockMaxHeight(1000),560));
  ck("dock height floor",near(dockMaxHeight(300),240));
  ck("dock height tiny clamped",near(dockMaxHeight(200),200));
  ck("dock height zero",dockMaxHeight(0)==0&&dockMaxHeight(-5)==0);
  ck("dock height nan",dockMaxHeight(NAN)==0);
  ck("dock height inf",dockMaxHeight(INFINITY)==0);
  ck("dock width cap",near(dockWidth(1920),560)&&near(dockWidth(400),400));
  ck("dock width nan",dockWidth(NAN)==0);
  ck("hud width caps",near(hudWidthCap(true),560)&&near(hudWidthCap(false),480));
  ck("bottom pads",near(bottomPad(false,true),12)&&near(bottomPad(true,false),12)&&
     near(bottomPad(false,false),72));
  ck("drag pill",near(kDragPillWidth,36)&&near(kDragPillHeight,4));
  ck("system dialog 1000",near(systemDialogMaxHeight(1000),650));
  ck("system dialog floor",near(systemDialogMaxHeight(300),240));
  ck("system dialog tiny clamped",near(systemDialogMaxHeight(200),200));
  ck("system dialog fallback",near(systemDialogMaxHeight(0),480)&&
     near(systemDialogMaxHeight(NAN),480));
  ck("body standalone 55",near(bodyShapeHeight(1000,false,true),550));
  ck("body embedded host-bound",bodyShapeHeight(1000,true,true)==0);
  ck("body collapsed zero",bodyShapeHeight(1000,false,false)==0);
  /* chrome */
  {auto c=chromePlan(true,true);
   ck("embedded flat",!c.outerSurface&&!c.border&&!c.shadow&&!c.outerPadding);
   ck("embedded keeps header",c.paneTitle&&c.header&&c.divider&&c.focusRequester);
   ck("embedded scrollable",c.scrollableBody);}
  {auto c=chromePlan(false,false);
   ck("standalone surface",c.outerSurface&&c.border&&c.shadow&&c.outerPadding);
   ck("standalone no scroll",!c.scrollableBody);}
  ck("chrome layers",chromeLayers(true)==1&&chromeLayers(false)==2);
  ck("close default",closeDescription("Poser","")=="Close Poser");
  ck("close override",closeDescription("Poser","Close pose sheet")=="Close pose sheet");
  ck("close blank override fallback",closeDescription("Poser","  ")=="Close Poser");
  ck("close blank title",closeDescription("","")=="Close panel");
  /* drawers */
  ck("drawer count 6",kDrawerCount==6);
  {bool all=true;for(auto&d:kDrawers)
     if(!d.scrollable||!d.embeddedParam||!isFormerFixedCap(d.formerCap))all=false;
   ck("drawers scrollable embedded capped-formerly",all);}
  ck("former caps",isFormerFixedCap(420)&&isFormerFixedCap(430)&&
     isFormerFixedCap(440)&&isFormerFixedCap(460)&&!isFormerFixedCap(450));
  ck("toggle tools",hasCollapseToggle(Tool::BodyShape)&&hasCollapseToggle(Tool::Phototools)&&
     hasCollapseToggle(Tool::Poser)&&hasCollapseToggle(Tool::BuildStudio));
  ck("no toggle others",!hasCollapseToggle(Tool::Ao)&&!hasCollapseToggle(Tool::EepEditor)&&
     !hasCollapseToggle(Tool::QuickPrefs));
  ck("toggle tags",std::strcmp(collapseToggleTag(Tool::BodyShape),"shape_sheet_toggle")==0&&
     std::strcmp(collapseToggleTag(Tool::BuildStudio),"build_studio_collapse_toggle")==0&&
     collapseToggleTag(Tool::Ao)[0]=='\0');
  ck("toggle target 48",near(kToggleMinTarget,48));
  {ExpandedState e; ck("expanded default",e.expanded&&e.showBody());
   e.toggle(); ck("collapsed hides body",!e.expanded&&!e.showBody());
   e.toggle(); ck("re-expanded",e.showBody());}
  /* insets + forwarding */
  ck("inset docked",insetPlan(Surface::DockedHost).navigationBars&&insetPlan(Surface::DockedHost).ime);
  ck("inset modal",insetPlan(Surface::ModalHost).navigationBars&&insetPlan(Surface::ModalHost).ime);
  ck("inset camera",insetPlan(Surface::CameraSheet).navigationBars&&insetPlan(Surface::CameraSheet).ime);
  ck("inset shared media",insetPlan(Surface::SharedMedia).navigationBars&&insetPlan(Surface::SharedMedia).ime);
  ck("inset places ime only",!insetPlan(Surface::Places).navigationBars&&insetPlan(Surface::Places).ime);
  ck("inset system ime only",!insetPlan(Surface::SystemDialog).navigationBars&&insetPlan(Surface::SystemDialog).ime);
  ck("forward voice",embeddedForwarded("VoiceControlsSheet"));
  ck("forward rlva lovense",embeddedForwarded("RlvaAuditSheet")&&embeddedForwarded("LovenseControlSheet"));
  ck("forward tools shared",embeddedForwarded("ToolsMenu")&&embeddedForwarded("SharedMediaSheet"));
  ck("forward docked set",embeddedForwarded("PoserDrawer")&&embeddedForwarded("BodyShapeStudioSheet"));
  ck("forward unknown no",!embeddedForwarded("Nope")&&!embeddedForwarded(nullptr));
  /* linux host */
  {auto p=linuxHostPlan(Mode::DockedViewport);
   ck("linux dock non-modal",!p.modal&&!p.scrim&&p.viewportInteractive);
   ck("linux dock splitter esc",p.splitterResizable&&p.escReturnsFocus);
   ck("linux dock qt",std::strstr(p.qtHost,"QDockWidget")!=nullptr);}
  {auto p=linuxHostPlan(Mode::ModalSheet);
   ck("linux modal blocks",p.modal&&p.scrim&&!p.viewportInteractive);
   ck("linux modal qt",std::strstr(p.qtHost,"QDialog")!=nullptr);}
  {auto p=linuxHostPlan(Mode::None);
   ck("linux none inert",!p.modal&&!p.scrim&&p.viewportInteractive);}
  /* C ABI */
  {int64_t v=0;ck("abi const pr",lp_c534_tool_constant(0,&v)==LP_OK&&v==370);
   ck("abi const docked",lp_c534_tool_constant(1,&v)==LP_OK&&v==5);
   ck("abi const modal",lp_c534_tool_constant(2,&v)==LP_OK&&v==6);
   ck("abi const cycle",lp_c534_tool_constant(5,&v)==LP_OK&&v==534);
   ck("abi const bad",lp_c534_tool_constant(99,&v)!=LP_OK);
   ck("abi const null",lp_c534_tool_constant(0,nullptr)!=LP_OK);}
  {const char*s=nullptr;ck("abi string header",lp_c534_tool_string(0,&s)==LP_OK&&
     std::strstr(s,"WorldToolHost.h")!=nullptr);
   ck("abi string harness",lp_c534_tool_string(1,&s)==LP_OK&&
     std::strcmp(s,"world_tool_host_harness")==0);
   ck("abi string bad",lp_c534_tool_string(9,&s)!=LP_OK);}
  {int32_t o=-1;ck("abi decision docked",lp_c534_tool_decision(6,&o)==LP_OK&&o==1);
   ck("abi decision modal",lp_c534_tool_decision(3,&o)==LP_OK&&o==2);
   ck("abi decision none",lp_c534_tool_decision(0,&o)==LP_OK&&o==0);
   ck("abi decision bad",lp_c534_tool_decision(99,&o)!=LP_OK);}
  {int32_t o=0;ck("abi plan",lp_c534_tool_plan(1,1,1,1,1,1,1,1,1,1,&o)==LP_OK&&o==1);
   ck("abi plan false",lp_c534_tool_plan(1,1,1,1,1,1,1,1,1,0,&o)==LP_OK&&o==0);}
  printf("%s world_tool_host fails=%d\n",fails?"FAIL":"PASS",fails);
  return fails?1:0;
}
