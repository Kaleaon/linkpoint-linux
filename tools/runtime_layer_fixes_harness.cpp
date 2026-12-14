#include "linkpoint_linux/RuntimeLayerFixes.h"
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
  using namespace linkpoint::runtimelayer;
  ck("cycle",kCycle,575); ck("origin files",kOriginFileCount,3);
  ck("origin adds",kOriginAdditions,6);
  ck("origin dels",kOriginDeletions,3);
  /* D1 gyro chip scaled font */
  cks("chip label",gyroChipLabel(),"Recenter gyro");
  cks("chip icon",gyroChipIcon(),"gyroscope");
  cks("chip role",gyroChipFontRole(),"footnote");
  ck("chip scaled",gyroChipUsesScaledFont(),1);
  ck("raw banned",rawFontAllowed(),0);
  ck("chip padding",kGyroChipHorizontalPadding,10);
  ck("chip min target",kGyroChipMinTarget,44);
  ck("chip focusable",gyroChipKeyboardFocusable(),1);
  ck("chip atspi button",gyroChipAtSpiButtonRole(),1);
  ckd("factor system",scaleFactor(TextScale::System),1.0);
  ckd("factor large",scaleFactor(TextScale::Large),1.25);
  ckd("factor xlarge",scaleFactor(TextScale::ExtraLarge),1.50);
  ckd("scaled 12 system",scaledSize(12,TextScale::System),12);
  ckd("scaled 12 large",scaledSize(12,TextScale::Large),15);
  ckd("scaled 12 xlarge",scaledSize(12,TextScale::ExtraLarge),18);
  ckd("scaled 16 large",scaledSize(16,TextScale::Large),20);
  ckd("scaled 16 xlarge",scaledSize(16,TextScale::ExtraLarge),24);
  ckd("scaled 0",scaledSize(0,TextScale::Large),0);
  ckd("scaled negative",scaledSize(-4,TextScale::Large),-1);
  /* D2 raw-font audit */
  ck("raw swift font",lineIsRawFontViolation("  .font(.footnote)"),1);
  ck("scaled swift font",
     lineIsRawFontViolation("  .linkpointFont(.footnote)"),0);
  ck("raw qt point size",
     lineIsRawFontViolation("font.setPointSize(11);"),1);
  ck("walk qt point size",
     lineIsRawFontViolation(
       "setPointSizeF(scaledSize(base,scale))"),0);
  ck("base capture line",
     lineIsRawFontViolation(
       "linkpointBasePointSize setPointSize(12)"),0);
  ck("plain line",lineIsRawFontViolation("button->show();"),0);
  ck("violations mixed",rawFontViolations(
       {".font(.footnote)",".linkpointFont(.footnote)",
        "setPointSize(9)"}),2);
  ck("violations clean",rawFontViolations(
       {".linkpointFont(.footnote)","show()"}),0);
  ck("audit ok clean",rawFontAuditOk(
       {".linkpointFont(.footnote)"}),1);
  ck("audit fails raw",rawFontAuditOk({".font(.footnote)"}),0);
  ck("audit empty not pass",rawFontAuditOk({}),0);
  ck("vacuous banned",vacuousRawFontAuditPassAllowed(),0);
  /* D3 retired skybox lifecycle: origin vector shape.
     initialFlat skybox 1 / texture 10 installed first. */
  {ReflectionsLifecycle m;
   ck("initial not installed",m.installed(),0);
   ck("first update",m.update(100,1,10),1);
   ck("installed after first",m.installed(),1);
   ck("rebuilds 1",m.rebuilds,1);
   ck("no retired sky yet",m.retiredSkybox,0);
   /* rebuild replaces initialFlat: retired, NOT destroyed */
   ck("second update",m.update(200,2,20),1);
   ck("rebuilds 2",m.rebuilds,2);
   ck("initial sky retired",m.retiredSkybox,1);
   ck("initial tex retired",m.retiredTexture,10);
   ck("initial sky not destroyed",m.containsSky(1),0);
   ck("initial tex not destroyed",m.containsTex(10),0);
   ck("new sky installed",m.installedSkybox,2);
   ck("new tex installed",m.installedTexture,20);
   /* unchanged fingerprint: no-op, identity + retired kept */
   ck("noop update",m.update(200,99,99),0);
   ck("noop rebuilds held",m.rebuilds,2);
   ck("noop sky identity",m.installedSkybox,2);
   ck("noop retired held",m.retiredSkybox,1);
   ck("noop nothing destroyed",m.containsSky(1),0);
   /* destroyRetired flushes both */
   m.destroyRetired();
   ck("retired sky destroyed",m.containsSky(1),1);
   ck("retired tex destroyed",m.containsTex(10),1);
   ck("retired cleared",m.retiredSkybox,0);
   ck("installed survives flush",m.installedSkybox,2);
   m.destroyRetired();
   ck("destroyRetired idempotent",
      (long long)m.destroyedSkyboxes.size(),1);}
  /* second rebuild flushes prior retired (no explicit call) */
  {ReflectionsLifecycle m;
   m.update(1,1,10); m.update(2,2,20);
   ck("prior retired pending",m.containsSky(1),0);
   m.update(3,3,30);
   ck("second rebuild flushed sky",m.containsSky(1),1);
   ck("second rebuild flushed tex",m.containsTex(10),1);
   ck("new retired is 2",m.retiredSkybox,2);
   ck("sky 2 not destroyed",m.containsSky(2),0);
   ck("rebuilds 3",m.rebuilds,3);
   /* uninstall destroys installed + retired, resets fp */
   m.uninstall();
   ck("uninstall retired destroyed",m.containsSky(2),1);
   ck("uninstall installed destroyed",m.containsSky(3),1);
   ck("uninstall tex destroyed",m.containsTex(30),1);
   ck("uninstall not installed",m.installed(),0);
   ck("uninstall fp reset update",m.update(3,4,40),1);}
  ck("immediate destroy banned",immediateSkyboxDestroyAllowed(),0);
  ck("not destroyed at install",retiredSkyboxDestroyedAtInstall(),0);
  /* D4 ordering */
  ck("install before retire",installBeforeRetire(),1);
  ck("destroy after rebinds",destroyRetiredAfterRebinds(),1);
  ck("skybox not own texture",skyboxOwnsTexture(),0);
  ck("separate retirement",skyboxTextureRetireSeparately(),1);
  ck("showSun false",showSunOnCubemapSkybox(),0);
  /* D5 header trait whitespace-insensitive */
  cks("header text",lightingHeaderText(),"Lighting & Shadows");
  ck("indent 20 passes",lightingHeaderHasTrait(
       "Text(\"Lighting & Shadows\")\n                    "
       ".accessibilityAddTraits(.isHeader)"),1);
  ck("indent 24 passes",lightingHeaderHasTrait(
       "Text(\"Lighting & Shadows\")\n                        "
       ".accessibilityAddTraits(.isHeader)"),1);
  ck("indent 0 passes",lightingHeaderHasTrait(
       "Text(\"Lighting & Shadows\")\n"
       ".accessibilityAddTraits(.isHeader)"),1);
  ck("tabs pass",lightingHeaderHasTrait(
       "Text(\"Lighting & Shadows\")\n\t\t"
       ".accessibilityAddTraits(.isHeader)"),1);
  ck("missing trait fails",lightingHeaderHasTrait(
       "Text(\"Lighting & Shadows\")"),0);
  ck("trait other text fails",lightingHeaderHasTrait(
       "Text(\"Other\")\n                    "
       ".accessibilityAddTraits(.isHeader)"),0);
  ck("empty fails",lightingHeaderHasTrait(""),0);
  cks("normalize",normalizeWhitespace("  a \n\t b  "),"a b");
  cks("normalize empty",normalizeWhitespace(" \n "),"");
  ck("whitespace pin banned",
     whitespaceSensitiveExpectationAllowed(),0);
  ck("atspi heading",lightingHeaderAtSpiHeadingRole(),1);
  /* D6/D7/D8 */
  ck("chip in walk",gyroChipInWholeTreeFontWalk(),1);
  ck("no second bookkeeping",secondFontBookkeepingAllowed(),0);
  ck("engine thread only",destroyRetiredOnEngineThreadOnly(),1);
  ck("wiring not claimed",runtimeLayerWiringClaimed(),0);
  ck("defects not copied",defectsNotCopied(),1);
  ck("plan complete",planComplete(),1);
  ck("plan all",planOk(1,1,1,1,1,1,1,1,1,1),1);
  ck("plan one false",planOk(1,1,1,1,1,1,1,1,1,0),0);
  /* ABI */
  {int64_t v=0; ck("abi const rc",lp_c575_runtime_constant(0,&v),LP_OK);
   ck("abi const cycle",v,575);
   ck("abi const oob",lp_c575_runtime_constant(99,&v),
      LP_INVALID_ARGUMENT);
   ck("abi const null",lp_c575_runtime_constant(0,nullptr),
      LP_INVALID_ARGUMENT);}
  {const char*s=nullptr;
   ck("abi str rc",lp_c575_runtime_string(0,&s),LP_OK);
   cks("abi str0",s?s:"",
       "include/linkpoint_linux/RuntimeLayerFixes.h");
   ck("abi str oob",lp_c575_runtime_string(99,&s),
      LP_INVALID_ARGUMENT);}
  for(int k=0;k<4;k++){int32_t d=0;
    ck("abi decision rc",lp_c575_runtime_decision(k,&d),LP_OK);
    ck("abi decision true",d,1);}
  {int32_t d=0; ck("abi decision oob",
     lp_c575_runtime_decision(9,&d),LP_INVALID_ARGUMENT);}
  {int32_t p=0; ck("abi plan rc",
     lp_c575_runtime_plan(1,1,1,1,1,1,1,1,1,1,&p),LP_OK);
   ck("abi plan true",p,1);
   ck("abi plan false rc",
      lp_c575_runtime_plan(1,1,1,1,1,1,1,1,1,0,&p),LP_OK);
   ck("abi plan false",p,0);}
  std::printf("%s runtime_layer_fixes %d/%d\n",
              bad?"[FAIL]":"[ok]",ok,ok+bad);
  return bad?1:0;
}
