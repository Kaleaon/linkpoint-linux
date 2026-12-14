#include "linkpoint_linux/DockedViewport.h"
#include "linkpoint_base.h"
#include <cmath>
#include <cstdio>
#include <limits>
#include <string>
static int ok=0,bad=0;
static void ck(const char*n,long long got,long long want){
  if(got==want){++ok;std::printf("[ok] %s\n",n);}
  else{++bad;std::printf("[FAIL] %s got %lld want %lld\n",n,got,want);}}
static void cks(const char*n,const std::string&got,const std::string&want){
  ck(n,got==want?1:0,1);}
static void ckd(const char*n,double got,double want){
  ck(n,std::fabs(got-want)<1e-9?1:0,1);}
int main(){
  using namespace linkpoint::dockedviewport;
  const double nan=std::numeric_limits<double>::quiet_NaN();
  const double inf=std::numeric_limits<double>::infinity();
  ck("pr",kPr,531); ck("cycle",kCycle,569);
  ck("docked count",kDockedCount,8); ck("modal count",kModalCount,4);
  /* routing */
  const Tool docked[]={Tool::QuickPrefs,Tool::Camera,Tool::Phototools,
    Tool::EepEditor,Tool::Poser,Tool::BodyShape,Tool::BuildStudio,
    Tool::Ao};
  for(Tool t:docked){ck("docked routing",
    presentationMode(t)==Mode::DockedViewport,1);
    ck("live preview",isLivePreview(t),1);
    ck("themed chrome",themedEmbeddedChrome(t),1);}
  const Tool modal[]={Tool::ToolsMenu,Tool::VoiceMixer,
    Tool::RlvaAudit,Tool::LovenseControl};
  for(Tool t:modal){ck("modal routing",
    presentationMode(t)==Mode::ModalSheet,1);
    ck("not live",isLivePreview(t),0);}
  ck("none mode",presentationMode(Tool::None)==Mode::None,1);
  ck("places no host",presentationMode(Tool::Places)==Mode::None,1);
  ck("unknown fails closed",modeForIndex(99)==Mode::None,1);
  ck("negative fails closed",modeForIndex(-1)==Mode::None,1);
  ck("valid tool",validTool(14)&&!validTool(15),1);
  cks("quickprefs name",toolName(Tool::QuickPrefs),"QUICK_PREFS");
  cks("camera name",toolName(Tool::Camera),"CAMERA");
  cks("docked mode name",modeName(Mode::DockedViewport),"DOCKED_VIEWPORT");
  cks("modal mode name",modeName(Mode::ModalSheet),"MODAL_SHEET");
  /* detent heights exact origin at 800 */
  ckd("peek 800",heightForDetent(Detent::Peek,800),112);
  ckd("compact 800",heightForDetent(Detent::Compact,800),288);
  ckd("expanded 800",heightForDetent(Detent::Expanded,800),448);
  ckd("compact floor",heightForDetent(Detent::Compact,400),180);
  ckd("expanded floor",heightForDetent(Detent::Expanded,400),240);
  ckd("peek custom",heightForDetent(Detent::Peek,800,150),150);
  ckd("peek min",heightForDetent(Detent::Peek,800,10),72);
  ckd("peek nan request",heightForDetent(Detent::Peek,800,nan),112);
  /* defects not copied: clamp to tiny viewport */
  ckd("expanded clamped tiny",heightForDetent(Detent::Expanded,200),200);
  ckd("compact clamped tiny",heightForDetent(Detent::Compact,200),180);
  ckd("peek clamped tiny",heightForDetent(Detent::Peek,100),100);
  ck("order tiny",heightForDetent(Detent::Peek,150)<=
     heightForDetent(Detent::Compact,150)&&
     heightForDetent(Detent::Compact,150)<=
     heightForDetent(Detent::Expanded,150),1);
  ckd("zero viewport",heightForDetent(Detent::Expanded,0),0);
  ckd("nan viewport",heightForDetent(Detent::Compact,nan),0);
  ckd("inf viewport",heightForDetent(Detent::Peek,inf),0);
  ckd("negative viewport",heightForDetent(Detent::Peek,-800),0);
  /* snap */
  ck("snap peek",resolveSnapDetent(150,0,800)==Detent::Peek,1);
  ck("snap compact",resolveSnapDetent(300,0,800)==Detent::Compact,1);
  ck("snap expanded",resolveSnapDetent(410,0,800)==Detent::Expanded,1);
  ck("fling up peek->compact",
     resolveSnapDetent(140,-900,800)==Detent::Compact,1);
  ck("fling up compact->expanded",
     resolveSnapDetent(290,-900,800)==Detent::Expanded,1);
  ck("fling down expanded->compact",
     resolveSnapDetent(420,900,800)==Detent::Compact,1);
  ck("fling down compact->peek",
     resolveSnapDetent(280,900,800)==Detent::Peek,1);
  ck("threshold exact up",
     resolveSnapDetent(140,-600,800)==Detent::Compact,1);
  ck("below threshold nearest",
     resolveSnapDetent(140,-599,800)==Detent::Peek,1);
  ck("nan velocity nearest",
     resolveSnapDetent(300,nan,800)==Detent::Compact,1);
  ck("nan height failsafe",
     resolveSnapDetent(nan,0,800)==Detent::Compact,1);
  ck("negative height failsafe",
     resolveSnapDetent(-5,-900,800)==Detent::Compact,1);
  /* cycle / toggle / sync */
  ck("cycle E->C",nextCycleDetent(Detent::Expanded)==Detent::Compact,1);
  ck("cycle C->P",nextCycleDetent(Detent::Compact)==Detent::Peek,1);
  ck("cycle P->E",nextCycleDetent(Detent::Peek)==Detent::Expanded,1);
  ck("toggle C->P",togglePeek(Detent::Compact,Detent::Compact)==Detent::Peek,1);
  ck("toggle P->last C",togglePeek(Detent::Peek,Detent::Compact)==Detent::Compact,1);
  ck("toggle P->E stale",togglePeek(Detent::Peek,Detent::Peek)==Detent::Expanded,1);
  {PeekSync s; ck("sync default compact",s.detent==Detent::Compact&&!s.collapsed(),1);
   s.toggleHeader(); ck("sync collapsed peek",s.collapsed(),1);
   s.toggleHeader(); ck("sync restored compact",s.detent==Detent::Compact,1);
   s.setDetent(Detent::Expanded); s.toggleHeader();
   ck("sync peek after expanded",s.collapsed()&&s.lastNonPeek==Detent::Expanded,1);
   s.toggleHeader(); ck("sync restored expanded",s.detent==Detent::Expanded,1);
   s.cycleHandle(); ck("sync cycle to compact",s.detent==Detent::Compact,1);
   s.stepUp(); ck("step up expanded",s.detent==Detent::Expanded,1);
   s.stepUp(); ck("step up clamps",s.detent==Detent::Expanded,1);
   s.stepDown(); s.stepDown(); ck("step down peek",s.collapsed(),1);
   s.stepDown(); ck("step down clamps",s.collapsed(),1);
   s.snap(420,900,800); ck("snap sync compact",s.detent==Detent::Compact,1);}
  ck("detent index",detentForIndex(2)==Detent::Expanded&&
     detentForIndex(9)==Detent::Compact,1);
  cks("detent peek text",detentStateText(Detent::Peek),"Peek header");
  cks("detent compact text",detentStateText(Detent::Compact),"Compact height");
  cks("detent expanded text",detentStateText(Detent::Expanded),"Expanded height");
  cks("detent key",detentStringKey(Detent::Peek),"world_tool_dock_detent_peek");
  /* handle */
  cks("handle tag",handleTag(),"world_docked_drag_handle");
  cks("handle name",handleName(),"Resize docked tool panel");
  cks("handle key",handleStringKey(),"world_tool_dock_drag_handle_cd");
  ck("dots",kDetentDots,3);
  ck("slider values",sliderValue(Detent::Peek)==0&&
     sliderValue(Detent::Compact)==1&&sliderValue(Detent::Expanded)==2,1);
  cks("handle role",handleRole(),"slider");
  ck("keyboard first",handleKeyboardFirst(),1);
  ckd("handle desktop min",kHandleMinHeightDesktop,24);
  ckd("handle touch origin",kHandleMinHeightTouch,48);
  /* peek override panels */
  const Tool panels[]={Tool::QuickPrefs,Tool::Phototools,Tool::EepEditor,
    Tool::Poser,Tool::BodyShape,Tool::BuildStudio,Tool::Ao};
  for(Tool t:panels){ck("override panel",panelTakesCollapsedOverride(t),1);
    ck("toggle tag nonempty",collapseToggleTag(t)[0]!=0,1);}
  ck("ao override c572",panelTakesCollapsedOverride(Tool::Ao),1);
  ck("ao peek adopted c572",aoPeekAdopted(),1);
  cks("quickprefs tag",collapseToggleTag(Tool::QuickPrefs),
      "quick_prefs_collapse_toggle");
  cks("eep tag",collapseToggleTag(Tool::EepEditor),"eep_peek_toggle");
  cks("chevron collapsed",chevronIcon(true),"ExpandLess");
  cks("chevron expanded",chevronIcon(false),"ExpandMore");
  ck("override wins",resolveCollapsed(true,true,false),1);
  ck("override false wins",resolveCollapsed(true,false,true),0);
  ck("local standalone",resolveCollapsed(false,true,true),1);
  cks("expand key",collapseStringKey(true),"world_tool_dock_expand");
  cks("collapse key",collapseStringKey(false),"world_tool_dock_collapse");
  /* chrome + action cap */
  ck("camera themed",themedEmbeddedChrome(Tool::Camera),1);
  ck("places themed",themedEmbeddedChrome(Tool::Places),1);
  cks("camera tag",chromeTag(Tool::Camera),"world_cam_bottom_sheet");
  cks("camera panel tag",cameraPanelTag(),"world_camera_controls_panel");
  cks("places tag",chromeTag(Tool::Places),"places_drawer");
  cks("places close",placesCloseTag(),"places_drawer_close");
  ck("places dismiss after success",placesDismissOnlyAfterSuccess(),1);
  ckd("close desktop",kCloseButtonDesktop,32);
  ckd("action cap 800",actionSheetMaxHeight(800),448);
  ckd("action cap floor",actionSheetMaxHeight(300),240);
  ckd("action cap clamped",actionSheetMaxHeight(200),200);
  ckd("action cap zero",actionSheetMaxHeight(0),0);
  ckd("action cap nan",actionSheetMaxHeight(nan),0);
  ck("action scrolls",actionListScrollsInternally(900,800),1);
  ck("action fits",actionListScrollsInternally(400,800),0);
  /* gates */
  {auto p=hostPlan(Tool::QuickPrefs,false,false,false);
   ck("quickprefs docked plan",p.docked&&!p.modal&&!p.scrim,1);
   ck("docked viewport interactive",p.viewportInteractive,1);
   ck("docked chat hidden",p.chatBarVisible,0);}
  {auto p=hostPlan(Tool::Ao,false,false,false);
   ck("ao docked plan c572",p.docked&&!p.modal&&!p.scrim,1);
   ck("ao docked chat hidden",p.chatBarVisible,0);}
  ck("zen gates",!hostPlan(Tool::Camera,true,false,false).docked,1);
  ck("pick gates",!hostPlan(Tool::Camera,false,true,false).docked,1);
  ck("snapshot gates",!hostPlan(Tool::Camera,false,false,true).docked,1);
  ck("esc docked first",escTarget(true,true,true)==EscTarget::Docked,1);
  ck("esc modal",escTarget(false,true,true)==EscTarget::Modal,1);
  ck("esc zen",escTarget(false,false,true)==EscTarget::ZenExit,1);
  ck("esc none",escTarget(false,false,false)==EscTarget::None,1);
  ck("focus returns",focusReturnsToInvoker(),1);
  ck("persist per tool",detentPersistedPerTool(),1);
  cks("settings key",detentSettingsKey(),"docked_viewport_detent");
  ck("planOk",planOk(1,1,1,1,1,1,1,1,1,1),1);
  ck("planOk false",planOk(1,1,1,1,1,1,1,1,1,0),0);
  /* ABI */
  {int64_t v=0; ck("abi const pr",
     lp_c569_docked_constant(0,&v)==LP_OK&&v==531,1);
   ck("abi const cycle",lp_c569_docked_constant(1,&v)==LP_OK&&v==569,1);
   ck("abi const bad",lp_c569_docked_constant(99,&v)!=LP_OK,1);
   ck("abi const null",lp_c569_docked_constant(0,nullptr)!=LP_OK,1);
   const char*s=nullptr;
   ck("abi string",lp_c569_docked_string(1,&s)==LP_OK&&
      std::string(s)=="docked_viewport_harness",1);
   int32_t d=0;
   for(int k=0;k<4;++k)ck("abi decision",
     lp_c569_docked_decision(k,&d)==LP_OK&&d==1,1);
   ck("abi decision bad",lp_c569_docked_decision(9,&d)!=LP_OK,1);
   ck("abi plan",lp_c569_docked_plan(1,1,1,1,1,1,1,1,1,1,&d)==LP_OK&&d==1,1);}
  std::printf("%d/%d [ok]\n",ok,ok+bad);
  return bad?1:0;
}
