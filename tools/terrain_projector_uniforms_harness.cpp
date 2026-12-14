#include "linkpoint_linux/TerrainProjectorUniforms.h"
#include "linkpoint_base.h"
#include <cmath>
#include <cstdio>
#include <limits>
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
  using namespace linkpoint::terrainproj;
  const double NaN=std::numeric_limits<double>::quiet_NaN();
  ck("cycle",kCycle,576); ck("origin files",kOriginFileCount,5);
  ck("origin adds",kOriginAdditions,219);
  ck("origin dels",kOriginDeletions,17);
  ck("shadow size",kShadowMapSize,512);
  ck("bundles",kBundleCount,18);
  /* D1 declarations */
  cks("param use",paramUseShadowMap(),"uUseProjShadowMap");
  cks("param matrix",paramLightSpaceMatrix(),"uProjLightSpaceMatrix");
  cks("param map",paramShadowMap(),"uProjShadowMap");
  cks("param fallback",paramShadowFallback(),"uProjShadow");
  cks("param projector",paramUseProjector(),"uUseProjector");
  ck("decl count",(long long)terrainDecls().size(),5);
  std::string mat="{ type : float,  name : uUseProjector },"
    "{ type : float,  name : uProjShadow },"
    "{ type : float,  name : uUseProjShadowMap },"
    "{ type : mat4,   name : uProjLightSpaceMatrix },"
    "{ type : sampler2d, name : uProjShadowMap },";
  ck("terrain mat ok",terrainMatOk(mat),1);
  ck("declares float use",declares(mat,"float","uUseProjShadowMap"),1);
  ck("declares mat4",declares(mat,"mat4","uProjLightSpaceMatrix"),1);
  ck("declares sampler",declares(mat,"sampler2d","uProjShadowMap"),1);
  ck("wrong type rejected",declares(mat,"float","uProjShadowMap"),0);
  ck("missing rejected",terrainMatOk(
    "{ type : float, name : uUseProjector }"),0);
  ck("whitespace variant ok",terrainMatOk(
    "{type:float,name:uUseProjector}{type:float,name:uProjShadow}"
    "{type:float,name:uUseProjShadowMap}"
    "{type:mat4,name:uProjLightSpaceMatrix}"
    "{type:sampler2d,name:uProjShadowMap}"),1);
  ck("empty mat rejected",terrainMatOk(""),0);
  /* D2 bundle parity */
  ck("lit bundles",(long long)litBundles().size(),4);
  cks("bundle0",litBundles()[0],"prim_lit.filamat");
  cks("bundle1",litBundles()[1],"prim_lit_mask.filamat");
  cks("bundle2",litBundles()[2],"prim_lit_blend.filamat");
  cks("bundle3",litBundles()[3],"terrain.filamat");
  ck("required",(long long)requiredUniforms().size(),4);
  std::string good="xx uUseProjShadowMap yy uProjLightSpaceMatrix zz"
                   " uProjShadowMap ww uProjShadow end";
  ck("bundle ok",bundleOk(good),1);
  ck("bundle missing one",bundleOk(
    "uUseProjShadowMap uProjLightSpaceMatrix uProjShadow"),0);
  ck("bundle empty",bundleOk(""),0);
  ck("substring not token",bundleOk(
    "xuUseProjShadowMap uProjLightSpaceMatrix uProjShadowMap uProjShadow"),0);
  ck("suffix not token",bundleOk(
    "uUseProjShadowMap2 uProjLightSpaceMatrix uProjShadowMap uProjShadow"),0);
  ck("all bundles ok",allBundlesOk({good,good,good,good}),1);
  ck("one stale fails",allBundlesOk({good,good,good,"uProjShadow"}),0);
  ck("short scan fails",allBundlesOk({good,good,good}),0);
  ck("empty scan fails",allBundlesOk({}),0);
  /* D3 PCF sampling */
  ckd("texel",texel(),1.0/512.0);
  ckd("bias nl0",shadowBias(0,1),0.005);
  ckd("bias nl1",shadowBias(1,1),0.001);
  ckd("bias nl half",shadowBias(0.5,2),0.005);
  ckd("bias clamp nl",shadowBias(2,1),0.001);
  Sample base{1,1,0.5,0.5,0.5,1,1,{0.4,0.4,0.4,0.4}};
  ckd("pcf all lit",projShadow(base),1);
  Sample dark=base; dark.depths[0]=dark.depths[1]=dark.depths[2]=dark.depths[3]=0.9;
  ckd("pcf all shadow",projShadow(dark),0);
  Sample half=base; half.depths[2]=0.9; half.depths[3]=0.9;
  ckd("pcf half",projShadow(half),0.5);
  Sample quarter=base; quarter.depths[1]=quarter.depths[2]=quarter.depths[3]=0.9;
  ckd("pcf quarter",projShadow(quarter),0.25);
  Sample off=base; off.useShadowMap=0; off.fallback=0.7;
  ckd("gate off fallback",projShadow(off),0.7);
  Sample gateEdge=base; gateEdge.useShadowMap=0.5; gateEdge.fallback=0.3;
  ckd("gate 0.5 fallback",projShadow(gateEdge),0.3);
  Sample w0=base; w0.clipW=0; w0.fallback=0.6;
  ckd("w0 fallback",projShadow(w0),0.6);
  Sample wneg=base; wneg.clipW=-2; wneg.fallback=0.6;
  ckd("wneg fallback",projShadow(wneg),0.6);
  Sample uvOut=base; uvOut.uvX=1.01; uvOut.fallback=0.4;
  ckd("uv out fallback",projShadow(uvOut),0.4);
  Sample uvEdge=base; uvEdge.uvX=0; uvEdge.uvY=1;
  ckd("uv edge sampled",projShadow(uvEdge),1);
  Sample nanD=base; nanD.depths[0]=NaN; nanD.fallback=0.8;
  ckd("nan depth fallback",projShadow(nanD),0.8);
  Sample nanGate=base; nanGate.useShadowMap=NaN;
  ckd("nan gate safe",projShadow(nanGate),1);
  Sample fbClamp=off; fbClamp.fallback=2;
  ckd("fallback clamped",projShadow(fbClamp),1);
  ckd("diffuse scale",projDiffuseScale(1,1,1),3.25*2/3.14159265);
  ckd("diffuse shadow0",projDiffuseScale(1,0,1),0);
  ckd("diffuse nan",projDiffuseScale(NaN,1,1),0);
  /* D4/5 guarded binding */
  std::vector<double> ident(16,0); ident[0]=ident[5]=ident[10]=ident[15]=1;
  Declared all{true,true,true,true};
  auto en=applyShadowParams(all,true,ident);
  ck("enabled wrote use",en.wroteUse,1); ckd("enabled use 1",en.useValue,1);
  ck("enabled matrix",en.wroteMatrix,1);
  ck("enabled map",en.wroteMap,1); cks("enabled tex",en.mapTexture,"depth");
  ck("enabled fallback",en.wroteFallback,1);
  ckd("enabled fallback 1",en.fallbackValue,1);
  ck("enabled only declared",writesOnlyDeclared(all,en),1);
  auto dis=applyShadowParams(all,false,{});
  ckd("disabled use 0",dis.useValue,0);
  ck("disabled no matrix",dis.wroteMatrix,0);
  cks("disabled white",dis.mapTexture,"white");
  ckd("disabled fallback 1",dis.fallbackValue,1);
  auto shortM=applyShadowParams(all,true,std::vector<double>(15,0));
  ckd("short matrix disables",shortM.useValue,0);
  cks("short matrix white",shortM.mapTexture,"white");
  auto nanM=ident; nanM[3]=NaN;
  ckd("nan matrix disables",applyShadowParams(all,true,nanM).useValue,0);
  ck("matrix usable",matrixUsable(ident),1);
  ck("matrix short",matrixUsable({1,2}),0);
  Declared onlyFb{false,false,false,true};
  auto miss=applyShadowParams(onlyFb,true,ident);
  ck("missing no use",miss.wroteUse,0);
  ck("missing no matrix",miss.wroteMatrix,0);
  ck("missing no map",miss.wroteMap,0);
  ckd("missing fallback 1",miss.fallbackValue,1);
  ck("missing only declared",writesOnlyDeclared(onlyFb,miss),1);
  Declared partial{true,false,true,true};
  auto part=applyShadowParams(partial,true,ident);
  ck("partial no use",part.wroteUse,0);
  ck("partial no map",part.wroteMap,0);
  ck("partial fallback",part.wroteFallback,1);
  Declared none{false,false,false,false};
  auto nw=applyShadowParams(none,true,ident);
  ck("none no writes",nw.wroteUse||nw.wroteMatrix||nw.wroteMap||nw.wroteFallback,0);
  /* D6 call sites */
  ck("site destroy guard",siteUsesGuard(CallSite::TextureDestroy),1);
  ck("site register guard",siteUsesGuard(CallSite::RegisterTerrain),1);
  ck("site lit guard",siteUsesGuard(CallSite::ApplyLitParams),1);
  ck("site bind guard",siteUsesGuard(CallSite::BindProjector),1);
  ck("unguarded banned",directUnguardedWriteAllowed(),0);
  ck("terrain white on register",terrainRegisteredWithWhiteFallback(),1);
  /* D7 bundles */
  cks("matc pin",pinnedMatcVersion(),"1.81.1");
  ck("only terrain changed",onlyTerrainBundleChanged({"terrain.filamat"}),1);
  ck("extra changed fails",
     onlyTerrainBundleChanged({"terrain.filamat","prim_lit.filamat"}),0);
  ck("none changed fails",onlyTerrainBundleChanged({}),0);
  ck("stale not shippable",staleBundleShippable(),0);
  /* D8 pending */
  ck("qt pending",qtWiringPending(),1);
  ck("no live parity",liveParityClaimed(),0);
  ck("defects not copied",defectsNotCopied(),1);
  ck("plan ok",planOk(1,1,1,1,1,1,1,1,1,1),1);
  ck("plan gap",planOk(1,1,1,1,1,1,1,1,1,0),0);
  /* ABI stub */
  int64_t v=0; int32_t d=0; const char* s=nullptr;
  ck("abi const cycle",lp_c576_terrain_constant(0,&v)==LP_OK&&v==576,1);
  ck("abi const size",lp_c576_terrain_constant(4,&v)==LP_OK&&v==512,1);
  ck("abi const bad",lp_c576_terrain_constant(99,&v)!=LP_OK,1);
  ck("abi string",lp_c576_terrain_string(3,&s)==LP_OK&&
     std::string(s)=="uUseProjShadowMap",1);
  for(int k=0;k<4;k++){
    ck("abi decision",lp_c576_terrain_decision(k,&d)==LP_OK&&d==1,1); }
  ck("abi plan",lp_c576_terrain_plan(1,1,1,1,1,1,1,1,1,1,&d)==LP_OK&&d==1,1);
  ck("abi plan gap",lp_c576_terrain_plan(1,1,1,1,1,1,1,1,1,0,&d)==LP_OK&&d==0,1);
  std::printf("%d ok, %d bad\n",ok,bad);
  return bad?1:0;
}
