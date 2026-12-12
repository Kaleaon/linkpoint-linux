#include "linkpoint_linux/FlowReflow.h"
#include "linkpoint_base.h"
#include <cmath>
#include <cstdio>
#include <cstring>
#include <limits>
using namespace linkpoint::flowreflow;
static int fails=0;
static void ck(const char*n,bool c){printf("%s %s\n",c?"[ok]":"[FAIL]",n);if(!c)fails++;}
int main(){
 ck("pr files",kPrFiles==23);ck("pr add",kPrAdd==1149);ck("pr del",kPrDel==649);
 ck("collapse width 420",kCollapseWidth==420);
 ck("collapse scale 1.3",kCollapseFontScale==1.3);
 ck("compact 320x640",kCompactWidth==320&&kCompactHeight==640);
 ck("min target 48",kMinTarget==48);
 ck("flow spacing 8/6",kFlowHSpacing==8&&kFlowVSpacing==6);
 ck("topbar min 58",kTopBarMinHeight==58);
 ck("preview 6",kPreviewLines==6);
 ck("swatch 15/2",kSwatchVisual==15&&kSwatchSpacing==2);
 // collapse boundaries (Android test vectors, exact)
 ck("320 collapse",shouldCollapse(320,1.0));
 ck("360 collapse",shouldCollapse(360,1.0));
 ck("419 collapse",shouldCollapse(419,1.0));
 ck("480@1.35 collapse",shouldCollapse(480,1.35));
 ck("840@2.0 collapse",shouldCollapse(840,2.0));
 ck("420 expanded",!shouldCollapse(420,1.0));
 ck("420@1.3 expanded",!shouldCollapse(420,1.3));
 ck("720@1.15 expanded",!shouldCollapse(720,1.15));
 ck("421@1.31 collapse",shouldCollapse(421,1.31));
 ck("zero width safe",shouldCollapse(0,1.0));
 ck("neg width safe",shouldCollapse(-5,1.0));
 ck("zero scale safe",shouldCollapse(800,0));
 ck("nan scale safe",shouldCollapse(800,std::numeric_limits<double>::quiet_NaN()));
 ck("inf scale safe",shouldCollapse(800,std::numeric_limits<double>::infinity()));
 // header plan
 {auto p=planHeader(320,1.0,true,true,true);
  ck("collapsed flag",p.collapsed);ck("balance visible",p.balanceVisible);
  ck("balance inline only",p.inlineItems.size()==1&&p.inlineItems[0]==HeaderItem::BalancePill);
  ck("overflow 5",p.overflowItems.size()==5);
  ck("overflow order",p.overflowItems[0]==HeaderItem::Notifications&&
     p.overflowItems[1]==HeaderItem::ThemeLayout&&
     p.overflowItems[2]==HeaderItem::AccountHub&&
     p.overflowItems[3]==HeaderItem::TeleportBack&&
     p.overflowItems[4]==HeaderItem::TeleportForward);}
 {auto p=planHeader(800,1.0,true,false,false);
  ck("expanded flag",!p.collapsed);ck("expanded no overflow",p.overflowItems.empty());
  ck("expanded inline 4",p.inlineItems.size()==4);}
 {auto p=planHeader(320,1.0,false,false,false);
  ck("no host overflow 2",p.overflowItems.size()==2&&
     p.overflowItems[0]==HeaderItem::ThemeLayout);}
 {auto p=planHeader(320,2.0,true,true,false);
  ck("back only",p.overflowItems.size()==4&&
     p.overflowItems.back()==HeaderItem::TeleportBack);}
 {auto p=planHeader(320,2.0,true,false,true);
  ck("forward only",p.overflowItems.size()==4&&
     p.overflowItems.back()==HeaderItem::TeleportForward);}
 // flow layout
 {auto r=layoutFlow({},320);ck("flow empty rows",r.rows==0);
  ck("flow empty height",r.totalHeight==0);ck("flow empty placed",r.placed.empty());}
 {auto r=layoutFlow({{100,48}},320);ck("flow single row",r.rows==1);
  ck("flow single height",r.totalHeight==48);
  ck("flow single x0",r.placed[0].x==0&&r.placed[0].y==0);}
 {auto r=layoutFlow({{100,48},{100,48},{100,48}},320);
  ck("flow 3 fit one row",r.rows==1);
  ck("flow x spacing",r.placed[1].x==108&&r.placed[2].x==216);}
 {auto r=layoutFlow({{150,48},{150,40},{150,48}},320);
  ck("flow wraps 2 rows",r.rows==2);
  ck("flow wrap row idx",r.placed[2].row==1&&r.placed[2].x==0);
  ck("flow wrap y",r.placed[2].y==48+6);
  ck("flow total height",r.totalHeight==48+6+48);}
 {auto r=layoutFlow({{500,48}},320);ck("flow oversize clamped",r.clampedAny);
  ck("flow oversize width",r.placed[0].w==320);ck("flow oversize own row",r.rows==1);}
 {auto r=layoutFlow({{100,48},{500,48},{100,48}},320);
  ck("flow oversize mid rows",r.rows==3);}
 {auto r=layoutFlow({{312,48},{8,48}},320);
  ck("flow exact fit then wrap",r.rows==2);}
 {auto r=layoutFlow({{156,48},{156,48}},320);
  ck("flow exact 320 fits",r.rows==1);}
 {auto r=layoutFlow({{0,0},{100,48}},320);
  ck("flow zero item ok",r.rows==1&&r.placed.size()==2);}
 {auto r=layoutFlow({{100,20},{100,60}},320,8,6);
  ck("flow row height max",r.totalHeight==60);}
 {auto r=layoutFlow({{100,48},{100,48}},0);
  ck("flow zero container safe",r.rows==2&&r.clampedAny);}
 {std::vector<FlowItem> chips(10,{90,48});
  auto r=layoutFlow(chips,320);ck("flow 10 chips rows",r.rows==4);
  ck("flow order preserved",r.placed[9].index==9);}
 // overflow menu
 {auto p=planOverflow({});ck("empty no trigger",!p.showTrigger);
  ck("empty trigger size 0",p.triggerSize==0);}
 {OverflowAction a;a.labelKey="more";auto p=planOverflow({a});
  ck("trigger shown",p.showTrigger);ck("trigger 48",p.triggerSize==48);
  ck("item min 48",p.itemMinHeight==48);
  ck("close before invoke",p.closeBeforeInvoke);
  ck("defaults enabled",a.enabled);ck("defaults not destructive",!a.destructive);
  ck("colour normal",colourOf(a)==ActionColour::Normal);}
 {OverflowAction a;a.destructive=true;
  ck("colour destructive",colourOf(a)==ActionColour::Destructive);
  a.enabled=false;ck("disabled beats destructive",colourOf(a)==ActionColour::Disabled);}
 {OverflowAction a;a.badge=3;
  ck("badge label",accessibleLabel("Notifications",a)=="Notifications (3)");
  a.badge=0;ck("no badge label",accessibleLabel("Notifications",a)=="Notifications");
  a.statusSuffix="Online";
  ck("status label",accessibleLabel("Account Hub",a)=="Account Hub (Online)");
  a.badge=2;
  ck("badge+status label",accessibleLabel("Account Hub",a)=="Account Hub (2) (Online)");}
 // scroll plan
 ck("static default",planBody(false,10)==BodyMode::Static);
 ck("scrollable opt-in",planBody(true,10)==BodyMode::SingleVerticalScroll);
 ck("virtualize big",planBody(true,201)==BodyMode::VirtualizedList);
 ck("virtualize boundary",planBody(true,200)==BodyMode::SingleVerticalScroll);
 ck("virtualize even static",planBody(false,500)==BodyMode::VirtualizedList);
 {ScrollPlan s;ck("vertical as needed",s.verticalAsNeeded);
  ck("horizontal off",s.horizontalAlwaysOff);
  ck("no nested scroll",s.nestedScrollAreas==0);}
 ck("detail needed 7",needsDetailButton(7));
 ck("detail not needed 6",!needsDetailButton(6));
 ck("preview cap",previewLines(100)==6);
 ck("preview short",previewLines(3)==3);
 ck("preview negative",previewLines(-2)==0);
 // text caps / intrinsic
 ck("panel title 2",maxLines(TextRole::PanelTitle)==2);
 ck("radio title 2",maxLines(TextRole::RadioTitle)==2);
 ck("radio summary 3",maxLines(TextRole::RadioSummary)==3);
 ck("heading 2",maxLines(TextRole::Heading)==2);
 ck("status 4",maxLines(TextRole::Status)==4);
 ck("preview role 6",maxLines(TextRole::Preview)==6);
 ck("topbar floor",topBarHeight(40)==58);
 ck("topbar grows",topBarHeight(84)==84);
 ck("topbar exact",topBarHeight(58)==58);
 ck("swatch hit 48",swatchHitSize()==48);
 // surfaces
 ck("surfaces 16",surfaces().size()==16);
 ck("surface header overflow",surfaces()[0].mode==SurfaceMode::Overflow);
 ck("surface lcars intrinsic",surfaces()[2].mode==SurfaceMode::IntrinsicBar);
 {int flow=0,over=0,scroll=0;
  for(auto&s:surfaces()){ if(s.mode==SurfaceMode::Flow)flow++;
    if(s.mode==SurfaceMode::Overflow||s.mode==SurfaceMode::FlowOverflow)over++;
    if(s.mode==SurfaceMode::Scroll||s.mode==SurfaceMode::ScrollFlow)scroll++; }
  ck("flow surfaces >=5",flow>=5);ck("overflow surfaces >=3",over>=3);
  ck("scroll surfaces >=5",scroll>=5);}
 ck("planOk all",planOk(1,1,1,1,1,1,1,1,1,1));
 ck("planOk gap",!planOk(1,1,1,1,1,1,1,1,1,0));
 // C ABI
 int64_t v=0;const char*str=nullptr;int32_t out=0;
 ck("abi constant",lp_c498_flow_constant(0,&v)==LP_OK&&v==420);
 ck("abi constant target",lp_c498_flow_constant(1,&v)==LP_OK&&v==48);
 ck("abi constant oob",lp_c498_flow_constant(99,&v)!=LP_OK);
 ck("abi string",lp_c498_flow_string(0,&str)==LP_OK&&str&&std::strstr(str,"FlowReflow"));
 ck("abi decision collapse",lp_c498_flow_decision(320,100,0,0,&out)==LP_OK&&out==1);
 ck("abi decision expanded",lp_c498_flow_decision(800,100,0,0,&out)==LP_OK&&out==0);
 ck("abi plan",lp_c498_flow_plan(1,1,1,1,1,1,1,1,1,1,&out)==LP_OK&&out==1);
 ck("abi plan gap",lp_c498_flow_plan(1,1,1,1,1,1,1,1,1,0,&out)==LP_OK&&out==0);
 printf("fails=%d\n",fails);return fails?1:0;
}
