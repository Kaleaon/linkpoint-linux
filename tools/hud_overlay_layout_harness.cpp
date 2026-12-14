#include "linkpoint_linux/HudOverlayLayout.h"
#include "linkpoint_base.h"
#include <cmath>
#include <cstdio>
#include <limits>
#include <string>
using namespace linkpoint::hudlayout;
static int ok=0,bad=0;
static void ck(const char*n,long long got,long long want){
  if(got==want){++ok;std::printf("[ok] %s\n",n);}
  else{++bad;std::printf("[FAIL] %s got %lld want %lld\n",n,got,want);}}
static void cks(const char*n,const std::string&got,const std::string&want){
  ck(n,got==want?1:0,1);}
static void ckd(const char*n,double got,double want){
  ck(n,std::abs(got-want)<1e-9?1:0,1);}
int main(){
  const double nan=std::numeric_limits<double>::quiet_NaN();
  const double inf=std::numeric_limits<double>::infinity();
  ck("cycle",kCycle,583);ck("decisions",kDecisions,8);
  ck("tip files",kTipFiles,40);ck("tip add",kTipAdd,3734);
  ck("tip del",kTipDel,282);ck("presets",kPresetCount,4);
  cks("tip sha",kTipSha,"764e98e0dbb5ac7a6b9874a4cdd124138e926502");
  cks("parent sha",kParentSha,"c2e179b2e4fe8f541df4f9c7e96d1c561be5dc0a");
  /* D1 presets */
  const double hv[4]={0,.04,.08,.14},tv[4]={0,.06,.12,.18},
    bv[4]={0,.08,.16,.22};
  const char* keys[4]={"none","compact","comfortable","safe_inset"};
  for(int i=0;i<4;++i){
    ckd("preset h",kPresets[i].h,hv[i]);
    ckd("preset top",kPresets[i].top,tv[i]);
    ckd("preset bottom",kPresets[i].bottom,bv[i]);
    cks("preset key",kPresets[i].key,keys[i]);
    Preset p;ck("fromKey",presetFromKey(keys[i],p),1);
    ck("fromKey id",int(p),i);}
  {Preset p;ck("fromKey case+trim",presetFromKey(" COMPACT ",p)
      &&p==Preset::Compact,1);
   ck("fromKey unknown",presetFromKey("wide",p),0);
   ck("fromKey empty",presetFromKey("",p),0);
   ck("fromKey blank",presetFromKey("  ",p),0);}
  /* D2 normalized/default/percent */
  ckd("norm scale lo",normalized({0.1,0,0,0}).globalScale,.5);
  ckd("norm scale hi",normalized({9,0,0,0}).globalScale,1.75);
  ckd("norm scale nan",normalized({nan,0,0,0}).globalScale,1);
  ckd("norm scale inf",normalized({inf,0,0,0}).globalScale,1);
  ckd("norm pad hi",normalized({1,.9,0,0}).horizontal,.30);
  ckd("norm pad neg",normalized({1,-.2,0,0}).horizontal,0);
  ckd("norm pad nan",normalized({1,nan,0,0}).horizontal,0);
  ck("isDefault true",isDefault(Settings{}),1);
  ck("isDefault neg pad",isDefault({1,-.2,0,0}),0);
  ck("isDefault scale",isDefault({1.1,0,0,0}),0);
  ck("percent scale",percent(1.25),125);
  ck("percent pad",percent(.14),14);
  ck("percent round",percent(.005),1);
  /* D3 matching/withPreset/reset */
  for(int i=0;i<4;++i){Preset p;
    Settings s=withPreset({1.4,0,0,0},Preset(i));
    ck("match preset",matchingPreset(s,p)&&int(p)==i,1);
    ckd("withPreset keeps scale",s.globalScale,1.4);}
  {Preset p;ck("custom no match",
     matchingPreset({1,.05,.06,.08},p),0);
   ck("tolerance match",
     matchingPreset({1,.045,.06,.08},p)&&p==Preset::Compact,1);
   ck("reset default",isDefault(resetSettings()),1);}
  /* D4 anchor */
  {Anchor a=anchorViewPosition(1,1,2,0,0,0);
   ckd("anchor zero-pad x",a.x,-2);ckd("anchor zero-pad y",a.y,1);}
  {Anchor a=anchorViewPosition(1,1,1,.1,.1,.2);
   ckd("anchor TL x",a.x,-.8);ckd("anchor TL y",a.y,.8);}
  {Anchor a=anchorViewPosition(-1,-1,1,.1,.1,.2);
   ckd("anchor BR x",a.x,.8);ckd("anchor BR y",a.y,-.6);}
  {Anchor a=anchorViewPosition(0,0,1.5,.1,.1,.22);
   ckd("anchor centre x",a.x,0);ckd("anchor centre y",a.y,.12);}
  {Anchor a=anchorViewPosition(1,1,1,9,9,9);
   ckd("anchor pad clamp x",a.x,-.3);ckd("anchor pad clamp y",a.y,.3);}
  {Anchor a=anchorViewPosition(1,1,nan,nan,nan,nan);
   ckd("anchor nan aspect x",a.x,-1);ckd("anchor nan pad y",a.y,1);}
  {Anchor a=anchorViewPosition(1,0,0.01,0,0,0);
   ckd("anchor aspect floor",a.x,-.1);}
  /* all 7 HUD points, padded, finite + inward */
  const double ay[7]={1,0,-1,0,1,0,-1},az[7]={1,1,1,0,-1,-1,-1};
  for(int i=0;i<7;++i){
    Anchor a=anchorViewPosition(ay[i],az[i],1.6,.12,.14,.18);
    ck("hud anchor finite",std::isfinite(a.x)&&std::isfinite(a.y),1);
    if(ay[i]!=0)ck("hud anchor inward x",
      std::abs(a.x)<1.6,1);
    if(az[i]!=0)ck("hud anchor inward y",std::abs(a.y)<1,1);}
  /* D5 fit/pick roundtrip */
  for(int i=0;i<7;++i){
    Anchor a=anchorViewPosition(ay[i],az[i],1.6,.12,.14,.18);
    ViewPt v=fitPoint(.11,-.07,.02,-.01,.8,.05,-.12,a);
    ViewPt p=pickPoint(v.x,v.y,.02,-.01,.8,.05,-.12,a);
    ckd("fit/pick y",p.x,.11);ckd("fit/pick z",p.y,-.07);}
  /* D6 global layout */
  {GlobalLayout g;ck("global first change",g.set(1.5,.1,.1,.1),1);
   ck("global no change",g.set(1.5,.1,.1,.1),0);
   ckd("effective raw*global",g.effectiveScale(1.0),1.5);
   ckd("effective clamp hi",g.effectiveScale(2.0),2.5);
   ckd("effective clamp lo",g.effectiveScale(.1),.25);
   ck("global nan",g.set(nan,nan,nan,nan),1);
   ckd("global nan scale",g.scale,1);ckd("global nan pad",g.h,0);
   g.set(9,.9,.9,.9);ckd("global scale clamp",g.scale,2.5);
   ckd("global pad renderer cap",g.h,.35);}
  /* D7 insets */
  ck("inset 0",extraInsetPx(0),0);
  ck("inset compact h",extraInsetPx(.04),3);
  ck("inset safe bottom",extraInsetPx(.22),18);
  ck("inset max",extraInsetPx(.30),24);
  ck("inset over cap",extraInsetPx(.9),24);
  ckd("safe rect pad",safeRectInset(1000,.14,8),140);
  ckd("safe rect min",safeRectInset(1000,0,8),8);
  ckd("safe rect half clamp",safeRectInset(20,.35,16),10);
  ckd("safe rect bad dim",safeRectInset(0,.2,8),0);
  ckd("safe rect nan dim",safeRectInset(nan,.2,8),0);
  /* D8 sliders/keys */
  ckd("quant scale grid",quantizeScale(1.02),1.0);
  ckd("quant scale step",quantizeScale(1.03),1.05);
  ckd("quant scale ends lo",quantizeScale(0),.5);
  ckd("quant scale ends hi",quantizeScale(9),1.75);
  ckd("quant scale nan",quantizeScale(nan),1);
  ckd("quant pad grid",quantizePadding(.05),.06);
  ckd("quant pad zero",quantizePadding(0),0);
  ckd("quant pad max",quantizePadding(.9),.30);
  ck("scale steps",kScaleSteps,24);ck("pad steps",kPaddingSteps,14);
  ck("string keys",kStringKeys,13);
  cks("xdg 0",xdgKey(0),"hud_global_scale");
  cks("xdg 1",xdgKey(1),"hud_padding_horizontal");
  cks("xdg 2",xdgKey(2),"hud_padding_top");
  cks("xdg 3",xdgKey(3),"hud_padding_bottom");
  cks("xdg oob",xdgKey(9),"");
  ck("defects not copied",defectsNotCopied(),1);
  ck("plan ok",planOk(1,1,1,1,1,1,1,1,1,1),1);
  ck("plan bad",planOk(1,1,1,1,1,1,1,1,1,0),0);
  /* ABI */
  for(int i=0;i<8;++i){int64_t v=0;
    ck("abi constant rc",lp_c583_hudlayout_constant(i,&v),LP_OK);
    ck("abi constant pos",v>0,1);}
  {int64_t v;ck("abi constant oob",
     lp_c583_hudlayout_constant(8,&v),LP_INVALID_ARGUMENT);
   ck("abi constant null",
     lp_c583_hudlayout_constant(0,nullptr),LP_INVALID_ARGUMENT);}
  for(int i=0;i<4;++i){const char*s=nullptr;
    ck("abi string rc",lp_c583_hudlayout_string(i,&s),LP_OK);
    ck("abi string nonempty",s&&s[0],1);}
  {const char*s;ck("abi string oob",
     lp_c583_hudlayout_string(4,&s),LP_INVALID_ARGUMENT);}
  for(int i=0;i<4;++i){int32_t v=0;
    ck("abi decision rc",lp_c583_hudlayout_decision(i,&v),LP_OK);
    ck("abi decision true",v,1);}
  {int32_t v;ck("abi decision oob",
     lp_c583_hudlayout_decision(4,&v),LP_INVALID_ARGUMENT);
   ck("abi plan rc",lp_c583_hudlayout_plan(1,1,1,1,1,1,1,1,1,1,&v),LP_OK);
   ck("abi plan true",v,1);
   ck("abi plan false rc",
     lp_c583_hudlayout_plan(1,1,1,1,1,1,1,1,1,0,&v),LP_OK);
   ck("abi plan false",v,0);}
  std::printf("%d [ok] checks, %d failures\n",ok,bad);
  return bad?1:0;
}
