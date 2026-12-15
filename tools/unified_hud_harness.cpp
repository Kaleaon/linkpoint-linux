#include "linkpoint_linux/UnifiedHud.h"
#include "linkpoint_base.h"
#include <cmath>
#include <cstdio>
#include <limits>
#include <string>
static int ok=0,bad=0;
static void ck(const char*n,long long got,long long want){
 if(got==want){++ok;std::printf("[ok] %s\n",n);}
 else{++bad;std::printf("[FAIL] %s got %lld want %lld\n",n,got,want);}}
static void ckf(const char*n,double got,double want){
 ck(n,std::fabs(got-want)<0.0001?1:0,1);}
int main(){
 using namespace linkpoint::unifiedhud;
 const double nan=std::numeric_limits<double>::quiet_NaN();
 const double inf=std::numeric_limits<double>::infinity();
 ck("pr",kPr,842);ck("cycle",kCycle,595);
 ck("files",kChangedFiles,18);ck("additions",kAdditions,865);
 ck("deletions",kDeletions,92);ck("decisions",kDecisions,8);
 /* D1 native scale: 1m = full height, no bounds fit */
 ckf("native 1",*nativeScale(1),2.0);
 ckf("native half",*nativeScale(0.5),1.0);
 ckf("native floor",*nativeScale(0.01),0.1);
 ckf("native ceil",*nativeScale(99),20.0);
 ckf("native negative clamps not mirror",*nativeScale(-3),0.1);
 ck("native nan rejected",nativeScale(nan).has_value(),0);
 ck("native inf rejected",nativeScale(inf).has_value(),0);
 ckf("aspect floor",safeAspect(0.01),0.1);
 ckf("aspect ceil",safeAspect(1e9),10.0);
 ckf("aspect nan",safeAspect(nan),1.0);
 auto a0=anchorViewPosition(1,1,2,0,0,0);
 ckf("anchor left x",a0->x,-2.0);ckf("anchor top y",a0->y,1.0);
 auto a1=anchorViewPosition(-1,-1,2,0.1,0,0.2);
 ckf("anchor right padded x",a1->x,1.6);
 ckf("anchor bottom padded y",a1->y,-0.6);
 auto a2=anchorViewPosition(0,0,1,0,0.1,0.3);
 ckf("anchor centre recentre",a2->y,0.2);
 ck("anchor nan rejected",
    anchorViewPosition(nan,0,1,0,0,0).has_value(),0);
 auto a3=anchorViewPosition(5,-5,1,9,nan,inf);
 ckf("anchor clamped x",a3->x,-0.3);
 ckf("anchor clamped y",a3->y,-1.0);
 /* D2 extents */
 Prim unit{{0,0,0},{1,1,1},{0,0,0,1}};
 auto e1=extents({unit});
 ckf("ext min y",e1->min.y,-0.5);ckf("ext max z",e1->max.z,0.5);
 ck("ext not saturated",e1->saturated,0);
 Prim slid{{0,0.25,-0.1},{0.5,0.5,0.5},{0,0,0,1}};
 auto e2=extents({slid});
 ckf("ext root pos preserved y",e2->max.y,0.5);
 ckf("ext root pos preserved z",e2->min.z,-0.35);
 Prim huge{{1000,0,0},{200,1,1},{0,0,0,1}};
 auto e3=extents({huge});
 ck("ext saturated flagged",e3->saturated,1);
 ckf("ext clamped max x",e3->max.x,64.0);
 ck("neg scale rejected",sanitize(
    Prim{{0,0,0},{-1,1,1},{0,0,0,1}}).has_value(),0);
 ck("zero scale rejected",sanitize(
    Prim{{0,0,0},{0,1,1},{0,0,0,1}}).has_value(),0);
 ck("nan scale rejected",sanitize(
    Prim{{0,0,0},{nan,1,1},{0,0,0,1}}).has_value(),0);
 ck("nan pos rejected",sanitize(
    Prim{{nan,0,0},{1,1,1},{0,0,0,1}}).has_value(),0);
 ck("nan quat rejected",sanitize(
    Prim{{0,0,0},{1,1,1},{nan,0,0,1}}).has_value(),0);
 ck("zero quat rejected",sanitize(
    Prim{{0,0,0},{1,1,1},{0,0,0,0}}).has_value(),0);
 auto e4=extents({unit,Prim{{0,0,0},{-1,1,1},{0,0,0,1}}});
 ck("invalid counted",e4->invalid,1);
 ck("all invalid no extents",extents(
    {Prim{{0,0,0},{-1,1,1},{0,0,0,1}}}).has_value(),0);
 ck("empty no extents",extents({}).has_value(),0);
 double h=std::sqrt(0.5);
 Prim rot{{0,0,0},{2,1,1},{0,0,h,h}}; /* +90deg about z */
 auto e5=extents({rot});
 ckf("rot ext y",e5->max.y,1.0);ckf("rot ext x",e5->max.x,0.5);
 /* D3 matrix/pick */
 Layout lay;lay.anchorY=1;lay.anchorZ=1;lay.aspect=2;
 auto m=fitMatrix(*e2,lay);
 Vec3 top=applyMatrix(*m,{0,0,0.4});
 ckf("matrix native z to viewY",top.y,1.8);
 Vec3 left=applyMatrix(*m,{0,0.5,0});
 ckf("matrix y left",left.x,-3.0);
 ckf("matrix w",(*m)[15],1.0);
 Layout lay2;lay2.layerOrder=2;
 auto m2=fitMatrix(*e1,lay2);
 Vec3 c=applyMatrix(*m2,{0.5,0,0});
 ckf("layer z slab front",c.z,0.025);
 ck("slab under step",kLayerZSlab<kLayerZStep,1);
 ckf("depth scale thin",depthScale(*e1,0.015),0.015);
 ckf("depth scale nan slab",depthScale(*e1,nan),0.015);
 ckf("depth scale neg slab",depthScale(*e1,-1),0.015);
 auto ray=pickRay(*e2,lay,0,0);
 ckf("pick origin x",ray->origin.x,e2->min.x-1);
 ckf("pick dir x",ray->dir.x,1.0);
 /* inverse: view point of prim centre picks back to it */
 Vec3 vc=applyMatrix(*m,{0,0.25,-0.1});
 auto ray2=pickRay(*e2,lay,vc.x/2,vc.y);
 ckf("pick inverse y",ray2->origin.y,0.25);
 ckf("pick inverse z",ray2->origin.z,-0.1);
 ck("pick nan ndc rejected",
    pickRay(*e2,lay,nan,0).has_value(),0);
 auto ray3=pickRay(*e2,lay,99,99);
 ck("pick ndc clamped finite",
    std::isfinite(ray3->origin.y),1);
 Layout badLay;badLay.userScale=nan;
 ck("matrix nan scale rejected",
    fitMatrix(*e1,badLay).has_value(),0);
 Layout panLay;panLay.offsetH=1e9;
 auto mp=fitMatrix(*e1,panLay);
 ckf("pan bounded",(*mp)[12],-4.0);
 /* D4 animated textures */
 AnimFace hudAnim{7,0,true,true,true};
 ck("hud anim isolated",isolationKey(hudAnim),7);
 ck("non-anim shared",isolationKey(
    AnimFace{7,0,false,true,true}),0);
 ck("wrong face shared",isolationKey(
    AnimFace{7,1,true,false,true}),0);
 auto ids=animMemberIds({hudAnim,hudAnim,
    AnimFace{8,0,true,true,true},
    AnimFace{9,0,false,true,true}});
 ck("anim ids deduped",ids.size(),2);
 ck("anim ids order",ids[0]==7&&ids[1]==8,1);
 AnimClock clock;
 ck("clock first",clock.accept(1.0),1);
 ck("clock forward",clock.accept(1.5),1);
 ck("clock backwards holds",clock.accept(1.2),0);
 ck("clock nan holds",clock.accept(nan),0);
 ck("clock neg holds",clock.accept(-1),0);
 ck("step ok",stepFace(hudAnim),1);
 ck("step no base skipped",stepFace(
    AnimFace{7,0,true,true,false}),0);
 ck("retire rebuild",retireOn(Retire::OnRebuild,1,0),1);
 ck("retire detach",retireOn(Retire::OnDetach,0,1),1);
 ck("retire none",retireOn(Retire::None,1,1),0);
 /* D5 hovertext */
 HoverCandidate back{1,0,false,false,false,1,100,200,50,80};
 HoverCandidate front{2,3,false,false,false,1,300,400,20,40};
 HoverCandidate blank{3,9,true,false,false,1,0,10,0,10};
 HoverCandidate water{4,9,false,true,false,1,0,10,0,10};
 HoverCandidate body{5,9,false,false,true,1,0,10,0,10};
 HoverCandidate alpha{6,9,false,false,false,0,0,10,0,10};
 HoverCandidate off{7,9,false,false,false,1,-50,-10,0,10};
 auto labels=hoverLabels({back,front,blank,water,body,
    alpha,off,front},true,false,false,800,600);
 ck("hover count",labels.size(),2);
 ck("hover front first",labels[0].localId,2);
 ckf("hover centre x",labels[0].screenX,350);
 ckf("hover top y",labels[0].screenY,20);
 ck("hover gated off",hoverLabels({front},false,false,
    false,800,600).size(),0);
 ck("hover gated stereo",hoverLabels({front},true,true,
    false,800,600).size(),0);
 ck("hover gated suppressed",hoverLabels({front},true,
    false,true,800,600).size(),0);
 ck("hover bad viewport",hoverLabels({front},true,false,
    false,0,600).size(),0);
 HoverCandidate nanB=front;nanB.minPx=nan;
 ck("hover nan bounds dropped",hoverLabels({nanB},true,
    false,false,800,600).size(),0);
 /* D6 suppression */
 Visibility v;v.visible={1,2,3};v.worn={1,2,3};
 v.activeEdit=2;v.editMode=true;
 auto snap=v.suppress();
 ck("suppress token",snap.has_value(),1);
 ck("suppress hides",v.visible.size(),0);
 ck("suppress clears active",v.activeEdit.has_value(),0);
 ck("nested suppress rejected",v.suppress().has_value(),0);
 ck("restore changed",v.restore(*snap),1);
 ck("restore order",v.visible.size()==3&&v.visible[1]==2,1);
 ck("restore active",v.activeEdit&&*v.activeEdit==2,1);
 ck("restore edit mode",v.editMode,1);
 ck("stale restore rejected",v.restore(*snap),0);
 Visibility d;d.visible={1,2};d.worn={1,2};d.activeEdit=1;
 auto ds=d.suppress();d.worn.clear();
 d.restore(*ds);
 ck("detach-all no resurrect",d.visible.size(),0);
 ck("no invented active",d.activeEdit.has_value(),0);
 Visibility mh;mh.visible={1,2};mh.worn={1,2};
 auto ms=mh.suppress();mh.manuallyHidden.insert(2);
 mh.restore(*ms);
 ck("manual hide during capture honoured",
    mh.visible.size()==1&&mh.visible[0]==1,1);
 Visibility na;na.visible={5};na.worn={5};
 auto ns=na.suppress();na.restore(*ns);
 ck("null active stays null",na.activeEdit.has_value(),0);
 Visibility empty;auto es=empty.suppress();
 ck("empty suppress ok",es.has_value(),1);
 ck("empty restore no change",empty.restore(*es),0);
 ck("capture plan hide+finally",capturePlan(1,1,1),1);
 ck("capture plan no finally",capturePlan(1,1,0),0);
 ck("capture plan no hide",capturePlan(0,0,0),1);
 /* D7 input guard */
 ck("mouse ok",activationAllowed(InputPath::MouseClick,
    0,0,0,1),1);
 ck("mouse stereo blocked",activationAllowed(
    InputPath::MouseClick,1,0,0,1),0);
 ck("keyboard stereo blocked",activationAllowed(
    InputPath::KeyboardActivate,1,0,0,1),0);
 ck("atspi stereo blocked",activationAllowed(
    InputPath::AtSpiAction,1,0,0,1),0);
 ck("diagnostic blocked",activationAllowed(
    InputPath::MouseClick,0,1,0,1),0);
 ck("suppressed blocked",activationAllowed(
    InputPath::MouseClick,0,0,1,1),0);
 ck("none visible blocked",activationAllowed(
    InputPath::MouseClick,0,0,0,0),0);
 ck("hover still allowed",activationAllowed(
    InputPath::Hover,1,0,0,0),1);
 /* D8 names */
 ck("object name layer",std::string(objectName(0))
    .find("unified_hud")!=std::string::npos,1);
 ck("object name bad",std::string(objectName(9)).empty(),1);
 ck("xdg key",std::string(xdgKey())=="hud_user_scale",1);
 /* ABI */
 int64_t vv=0;const char*s=nullptr;int32_t dd=0;
 ck("abi const pr",lp_c595_unifiedhud_constant(0,&vv)==LP_OK&&vv==842,1);
 ck("abi const cycle",lp_c595_unifiedhud_constant(1,&vv)==LP_OK&&vv==595,1);
 ck("abi const files",lp_c595_unifiedhud_constant(2,&vv)==LP_OK&&vv==18,1);
 ck("abi const bad",lp_c595_unifiedhud_constant(99,&vv)!=LP_OK,1);
 ck("abi const null",lp_c595_unifiedhud_constant(0,nullptr)!=LP_OK,1);
 ck("abi string hdr",lp_c595_unifiedhud_string(0,&s)==LP_OK&&
    std::string(s).find("UnifiedHud.h")!=std::string::npos,1);
 ck("abi string bad",lp_c595_unifiedhud_string(99,&s)!=LP_OK,1);
 for(int kind=0;kind<4;++kind){
   char nm[32];std::snprintf(nm,sizeof nm,"abi decision %d",kind);
   ck(nm,lp_c595_unifiedhud_decision(kind,&dd)==LP_OK&&dd==1,1);}
 ck("abi decision bad",lp_c595_unifiedhud_decision(9,&dd)!=LP_OK,1);
 ck("abi plan all",lp_c595_unifiedhud_plan(
    1,1,1,1,1,1,1,1,1,1,&dd)==LP_OK&&dd==1,1);
 ck("abi plan missing",lp_c595_unifiedhud_plan(
    1,1,1,1,1,1,1,1,1,0,&dd)==LP_OK&&dd==0,1);
 ck("planOk",planOk(1,1,1,1,1,1,1,1,1,1),1);
 ck("defects not copied",defectsNotCopied(),1);
 std::printf("unified_hud: %d ok, %d bad\n",ok,bad);
 return bad?1:0;
}
