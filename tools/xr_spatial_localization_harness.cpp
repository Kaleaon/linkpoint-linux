#include "linkpoint_linux/XrSpatialLocalization.h"
#include "linkpoint_base.h"
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>
static int ok=0,bad=0;
static void ck(const char*n,long long got,long long want){
  if(got==want){++ok;std::printf("[ok] %s\n",n);}
  else{++bad;std::printf("[FAIL] %s got %lld want %lld\n",n,got,want);}}
static void cks(const char*n,const std::string&got,const std::string&want){
  ck(n,got==want?1:0,1);}
static void ckd(const char*n,double got,double want){
  ck(n,std::fabs(got-want)<1e-9?1:0,1);}
int main(){
  using namespace linkpoint::xrspatial;
  ck("cycle",kCycle,574); ck("keys",kKeyCount,2);
  ck("catalog locales",kCatalogLocaleCount,3);
  ck("origin files",kOriginFileCount,5);
  /* D1 keys, no hardcoded */
  cks("spatial key",spatialWorldKey(),"shell_xr_spatial_world");
  cks("return key",returnToWindowKey(),"shell_xr_return_to_window");
  ck("known spatial",isXrSpatialKey(spatialWorldKey()),1);
  ck("known return",isXrSpatialKey(returnToWindowKey()),1);
  ck("unknown key",isXrSpatialKey("shell_xr_bogus"),0);
  ck("empty key",isXrSpatialKey(""),0);
  ck("no hardcoded",hardcodedXrStringsAllowed(),0);
  cks("translator ctx",translatorContext(),"shell_xr");
  /* D2 catalogue values + fallback flagging */
  cks("primary fr-CA",primaryLanguage("fr-CA"),"fr");
  cks("primary JA_jp",primaryLanguage("JA_jp"),"ja");
  cks("primary en",primaryLanguage("en"),"en");
  cks("primary empty",primaryLanguage(""),"");
  ck("catalog en",catalogHasLocale("en-US"),1);
  ck("catalog fr",catalogHasLocale("fr"),1);
  ck("catalog ja",catalogHasLocale("ja-JP"),1);
  ck("catalog de absent",catalogHasLocale("de"),0);
  ck("catalog empty absent",catalogHasLocale(""),0);
  {auto r=resolveXrString(spatialWorldKey(),"en");
   cks("en spatial",r.text,"Linkpoint Spatial World");
   ck("en spatial no fallback",r.fallback,0); ck("en known",r.knownKey,1);}
  {auto r=resolveXrString(returnToWindowKey(),"en-GB");
   cks("en return",r.text,"Return to Window");
   ck("en return no fallback",r.fallback,0);}
  {auto r=resolveXrString(spatialWorldKey(),"fr");
   cks("fr spatial",r.text,"Monde spatial Linkpoint");
   ck("fr no fallback",r.fallback,0);}
  {auto r=resolveXrString(returnToWindowKey(),"fr-CA");
   ck("fr-CA resolves fr",r.text.size()>10&&!r.fallback,1);
   ck("fr return differs en",r.text!="Return to Window",1);}
  {auto r=resolveXrString(spatialWorldKey(),"ja");
   ck("ja spatial nonempty",r.text.size()>10,1);
   ck("ja no fallback",r.fallback,0);
   ck("ja differs en",r.text!="Linkpoint Spatial World",1);}
  {auto r=resolveXrString(returnToWindowKey(),"ja-JP");
   ck("ja return nonempty",r.text.size()>5,1);
   ck("ja return no fallback",r.fallback,0);}
  {auto r=resolveXrString(spatialWorldKey(),"de");
   cks("de falls back en",r.text,"Linkpoint Spatial World");
   ck("de fallback flagged",r.fallback,1); ck("de known key",r.knownKey,1);}
  {auto r=resolveXrString(returnToWindowKey(),"");
   cks("empty locale en",r.text,"Return to Window");
   ck("empty fallback flagged",r.fallback,1);}
  {auto r=resolveXrString("bogus","fr");
   cks("bogus empty",r.text,""); ck("bogus unknown",r.knownKey,0);
   ck("bogus no fallback flag",r.fallback,0);}
  /* D3 locale propagation */
  ck("app injected ok",xrLocaleAcceptable(LocaleSource::AppInjected,1),1);
  ck("system w/ app lang bad",
     xrLocaleAcceptable(LocaleSource::SystemDefault,1),0);
  ck("system no app lang ok",
     xrLocaleAcceptable(LocaleSource::SystemDefault,0),1);
  ck("missing always bad",xrLocaleAcceptable(LocaleSource::Missing,0),0);
  ck("missing w/ app bad",xrLocaleAcceptable(LocaleSource::Missing,1),0);
  ck("app injected no lang ok",
     xrLocaleAcceptable(LocaleSource::AppInjected,0),1);
  ck("retranslate on change",localeChangeRetranslatesXr(),1);
  ck("no process locale",xrSurfaceUsesProcessLocale(),0);
  /* D4 extraction: extension / namespace / enum scopes */
  {std::vector<std::string> src={
     "extension LocalizedStrings.Shell {",
     "  case spatial = \"shell_xr_spatial_world\"",
     "  case back = \"shell_xr_return_to_window\"",
     "}"};
   auto keys=extractTypedKeys(src);
   ck("extension keys",keys.size(),2);
   cks("extension key0",keys[0],
       "LocalizedStrings.Shell.shell_xr_spatial_world");
   cks("extension key1",keys[1],
       "LocalizedStrings.Shell.shell_xr_return_to_window");
   ck("shell scope count",keysInScope(keys,"LocalizedStrings.Shell"),2);
   ck("extraction ok",extractionOk(keys,"LocalizedStrings.Shell"),1);}
  {std::vector<std::string> src={
     "namespace linkpoint::shell {",
     "  static constexpr const char* kA = \"shell_xr_spatial_world\";",
     "}"};
   auto keys=extractTypedKeys(src);
   ck("namespace keys",keys.size(),1);
   cks("namespace key0",keys[0],"linkpoint.shell.shell_xr_spatial_world");}
  {std::vector<std::string> src={
     "enum Login {",
     "  case name = \"login_avatar_name\"",
     "}",
     "extension LocalizedStrings.Shell {",
     "  case back = \"shell_xr_return_to_window\"",
     "}",
     "case stray = \"after_scope\""};
   auto keys=extractTypedKeys(src);
   ck("mixed keys",keys.size(),3);
   cks("enum key",keys[0],"Login.login_avatar_name");
   cks("shell after enum",keys[1],
       "LocalizedStrings.Shell.shell_xr_return_to_window");
   cks("scope popped",keys[2],"after_scope");}
  {std::vector<std::string> src={"case lone = \"only_key\""};
   auto keys=extractTypedKeys(src);
   ck("unscoped keys",keys.size(),1); cks("unscoped key",keys[0],"only_key");}
  {std::vector<std::string> src={"// nothing","int x = 3;"};
   ck("no keys",extractTypedKeys(src).size(),0);}
  /* D5 vacuous pass banned */
  {std::vector<std::string> keys={"Login.login_avatar_name"};
   ck("zero shell scope",keysInScope(keys,"LocalizedStrings.Shell"),0);
   ck("zero shell extraction fails",
      extractionOk(keys,"LocalizedStrings.Shell"),0);
   ck("login extraction ok",extractionOk(keys,"Login"),1);}
  ck("vacuous banned",vacuousZeroKeyPassAllowed(),0);
  /* D6 single extractor */
  ck("one extractor",extractorImplementationCount(),1);
  ck("no duplicates",duplicatedExtractorAllowed(),0);
  /* D7 binaural inverse sign */
  cks("axes",earAxisConvention(),"+x right,+y forward,+z up");
  {bool good=false; auto v=applyingInverseHeadRotation(
     {0,0,0,1},{1,0,0},&good);
   ck("identity ok",good,1); ckd("identity x",v.x,1);
   ckd("identity y",v.y,0); ckd("identity z",v.z,0);}
  {double s=std::sqrt(0.5); bool good=false;
   auto v=applyingInverseHeadRotation({0,0,s,s},{0,1,0},&good);
   ck("turned ok",good,1);
   ckd("front to RIGHT +x",v.x,1); ckd("front y zero",v.y,0);
   ckd("front z zero",v.z,0);
   ck("not left",v.x>0.9,1);}
  {double s=std::sqrt(0.5); bool good=false;
   auto v=applyingInverseHeadRotation({0,0,s,s},{1,0,0},&good);
   ckd("right to back -y",v.y,-1); ckd("right x zero",v.x,0);}
  {bool good=true; auto v=applyingInverseHeadRotation(
     {0,0,0,0},{0,1,0},&good);
   ck("zero quat rejected",good,0); ckd("zero quat x",v.x,0);}
  ck("zero quat unusable",quatUsable({0,0,0,0}),0);
  ck("identity usable",quatUsable({0,0,0,1}),1);
  {bool good=false; auto v=applyingInverseHeadRotation(
     {0,0,0,2},{0,0,1},&good);  // unnormalised w
   ck("unnorm ok",good,1); ckd("unnorm z",v.z,1);}
  /* D8 consumption + ABI */
  ck("return focusable",returnActionKeyboardFocusable(),1);
  ck("atspi same keys",atSpiNamesFromSameKeys(),1);
  ck("wiring not claimed",xrWiringClaimed(),0);
  ck("plan all",planOk(1,1,1,1,1,1,1,1,1,1),1);
  ck("plan one false",planOk(1,1,1,1,1,1,1,1,1,0),0);
  {int64_t v=0; ck("abi const rc",lp_c574_xr_constant(0,&v),LP_OK);
   ck("abi const cycle",v,574);
   ck("abi const oob",lp_c574_xr_constant(99,&v),LP_INVALID_ARGUMENT);
   ck("abi const null",lp_c574_xr_constant(0,nullptr),
      LP_INVALID_ARGUMENT);}
  {const char*s=nullptr; ck("abi str rc",lp_c574_xr_string(0,&s),LP_OK);
   cks("abi str0",s?s:"","include/linkpoint_linux/XrSpatialLocalization.h");
   ck("abi str oob",lp_c574_xr_string(99,&s),LP_INVALID_ARGUMENT);}
  for(int k=0;k<4;k++){int32_t d=0;
    ck("abi decision rc",lp_c574_xr_decision(k,&d),LP_OK);
    ck("abi decision true",d,1);}
  {int32_t d=0; ck("abi decision oob",lp_c574_xr_decision(9,&d),
                   LP_INVALID_ARGUMENT);}
  {int32_t p=0; ck("abi plan rc",
     lp_c574_xr_plan(1,1,1,1,1,1,1,1,1,1,&p),LP_OK);
   ck("abi plan true",p,1);
   ck("abi plan false rc",
      lp_c574_xr_plan(1,1,1,1,1,1,1,1,1,0,&p),LP_OK);
   ck("abi plan false",p,0);}
  std::printf("%s xr_spatial_localization %d/%d\n",
              bad?"[FAIL]":"[ok]",ok,ok+bad);
  return bad?1:0;
}
