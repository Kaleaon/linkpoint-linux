/* Mirror cycle 467: PR #121 glTF PBR + PCF shadows. */
#include <cmath>
#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>
#include "linkpoint_base.h"
#include "linkpoint_linux/GltfPbrShadow.h"
using namespace linkpoint::pbrshadow;
static int ok=0,fail=0;
static void ck(const std::string&n,bool c){if(c){++ok;printf("[ok] %s\n",n.c_str());}else{++fail;printf("[FAIL] %s\n",n.c_str());}}
static bool near(float a,float b,float e=1e-5f){return std::fabs(a-b)<=e;}
static std::string readf(const std::string&p){std::ifstream f(p,std::ios::binary);std::stringstream s;s<<f.rdbuf();return s.str();}
static bool has(const std::string&s,const std::string&n){return s.find(n)!=std::string::npos;}
int main(){
 ck("files 8",kFiles==8); ck("additions 1100",kAdditions==1100);
 ck("deletions 77",kDeletions==77);
 ck("programs 10->12",kProgramsBefore==10&&kProgramsAfter==12);
 ck("slots 4",kSlots==4); ck("pcf taps 4",kPcfTaps==4);
 ck("cascades filament 4 gles 1",kCascadesFilament==4&&kCascadesGles==1);
 ck("strides 32/64",kStaticStride==32&&kRiggedStride==64);
 ck("merge sha",std::string(kMergeSha)=="08aa6ce93ec6a4066e2900e8476d6347047603fb");
 ck("feature sha",std::string(kFeatureSha)=="738da60bec156a6c8f8e36a5c28d9eff4d0ab29c");
 /* defaults + clamps */
 ck("default metallic 0",kDefaultMetallic==0.0f);
 ck("default roughness 0.85",near(kDefaultRoughness,0.85f));
 ck("roughness floor 0.04",near(clampRoughness(0.0f),0.04f)&&near(clampRoughness(2.0f),1.0f)&&near(clampRoughness(0.5f),0.5f));
 ck("metallic clamp",clampMetallic(-1)==0&&clampMetallic(2)==1&&near(clampMetallic(0.3f),0.3f));
 {Orm o=resolveOrm(0.7f,0.5f,0.25f,0.8f,0.6f);
  ck("orm ao=r",near(o.ao,0.7f));
  ck("orm roughness g*factor",near(o.roughness,0.4f));
  ck("orm metallic b*factor",near(o.metallic,0.15f));}
 {Orm o=resolveOrm(1,0,1,1,1);
  ck("orm roughness floored",near(o.roughness,0.04f));
  ck("orm metallic full",near(o.metallic,1.0f));}
 /* sRGB piecewise */
 ck("srgb 0",srgbToLinear(0)==0);
 ck("srgb low segment",near(srgbToLinear(0.04045f),0.04045f/12.92f,1e-6f));
 ck("srgb 1",near(srgbToLinear(1.0f),1.0f,1e-6f));
 ck("srgb mid",near(srgbToLinear(0.5f),0.2140f,1e-3f));
 /* KHR transform */
 {Vec2 v=khrUv({0.25f,0.5f},0,0,1,1,1,0);
  ck("khr identity",near(v.x,0.25f)&&near(v.y,0.5f));}
 {Vec2 v=khrUv({0.5f,0.5f},0.1f,0.2f,2,4,1,0);
  ck("khr scale+offset",near(v.x,1.1f)&&near(v.y,2.2f));}
 {Vec2 v=khrUv({1,0},0,0,1,1,0,1);
  ck("khr rot90",near(v.x,0)&&near(v.y,1));}
 /* GGX pieces */
 ck("f0 dielectric",near(f0(0.9f,0),0.04f));
 ck("f0 metal=albedo",near(f0(0.9f,1),0.9f));
 ck("f0 half",near(f0(0.84f,0.5f),0.44f));
 ck("ggxD positive",ggxD(0.5f,1.0f)>0);
 ck("ggxD rougher lower peak",ggxD(0.9f,1.0f)<ggxD(0.2f,1.0f));
 ck("geomK r=1",near(geomK(1.0f),0.5f));
 ck("geomK r=0",near(geomK(0.0f),0.125f));
 ck("geomG head-on",near(geomG(0.5f,1,1),1.0f,1e-6f));
 ck("fresnel normal",near(fresnel(0.04f,1),0.04f));
 ck("fresnel grazing",near(fresnel(0.04f,0),1.0f));
 ck("direct scale 2.2",near(kDirectScale,2.2f));
 /* alpha + cull */
 {auto d=alphaDecision(AlphaMode::Opaque,0.3f,0.5f);
  ck("opaque not transparent cutoff0 alpha1",!d.transparent&&d.cutoff==0&&d.effectiveAlpha==1);}
 {auto d=alphaDecision(AlphaMode::Mask,0.3f,0.42f);
  ck("mask cutoff kept",!d.transparent&&near(d.cutoff,0.42f)&&near(d.effectiveAlpha,0.3f));}
 {auto d=alphaDecision(AlphaMode::Blend,0.3f,0.42f);
  ck("blend transparent cutoff0",d.transparent&&d.cutoff==0&&near(d.effectiveAlpha,0.3f));}
 ck("face alpha multiply clamp",near(faceAlpha(0.5f,0.5f),0.25f)&&faceAlpha(2,2)==1&&faceAlpha(-1,1)==0);
 ck("cull opaque single-sided",wantCull(false,false));
 ck("no cull double-sided",!wantCull(false,true));
 ck("no cull transparent pass",!wantCull(true,false)&&!wantCull(true,true));
 ck("shadow cull unless double",shadowWantCull(false)&&!shadowWantCull(true));
 /* shadow sizing */
 ck("blurHappy 1024x1",blurHappySize(1024,1.0f)==1040);
 ck("blurHappy rounds down 16",blurHappySize(1000,1.0f)==1008);
 ck("blurHappy scale",blurHappySize(1024,0.5f)==528);
 ck("blurHappy odd",blurHappySize(513,1.0f)==528);
 ck("size viewport clamp low",shadowMapSize(100,50,1.0f)==528);
 ck("size viewport clamp high",shadowMapSize(4096,2160,1.0f)==2048);
 ck("size scale down floor 256",shadowMapSize(512,512,0.25f)==256);
 ck("size scale up cap 2048",shadowMapSize(2048,2048,2.0f)==2048);
 ck("size typical 1920",shadowMapSize(1920,1080,1.0f)==1936);
 ck("sun detail gate",!sunShadowsEnabled(0)&&sunShadowsEnabled(1)&&sunShadowsEnabled(2));
 /* shadow gate matrix */
 ck("gate open",shadowGate(true,1,false,true,1.0f,0.5f));
 ck("gate es2 closed",!shadowGate(false,1,false,true,1.0f,0.5f));
 ck("gate detail0 closed",!shadowGate(true,0,false,true,1.0f,0.5f));
 ck("gate power saver closed",!shadowGate(true,2,true,true,1.0f,0.5f));
 ck("gate no program closed",!shadowGate(true,1,false,false,1.0f,0.5f));
 ck("gate tiny light closed",!shadowGate(true,1,false,true,1e-5f,0.5f));
 ck("gate low sun closed",!shadowGate(true,1,false,true,1.0f,0.03f));
 ck("gate sun just up open",shadowGate(true,1,false,true,1.0f,0.031f));
 /* PCF */
 ck("bias consts",near(kShadowBias,0.0025f)&&near(kShadowStrength,0.68f));
 ck("bias grazing full",near(pcfBias(0.0025f,0),0.0025f));
 ck("bias head-on floor 0.35",near(pcfBias(0.0025f,1),0.000875f));
 ck("texel",near(texelSize(1024),1.0f/1024)&&near(texelSize(0),0.001f));
 {float d[4]={1,1,1,1};
  ck("pcf all lit centre",near(pcfFactor(true,0.5f,0.5f,0.5f,1,d),1.0f));}
 {float d[4]={0,0,0,0};
  ck("pcf all shadow centre",near(pcfFactor(true,0.5f,0.5f,0.5f,1,d),1.0f-0.68f));}
 {float d[4]={1,1,0,0};
  ck("pcf half centre",near(pcfFactor(true,0.5f,0.5f,0.5f,1,d),1.0f-0.34f));}
 {float d[4]={0,0,0,0};
  ck("pcf inactive=1",pcfFactor(false,0.5f,0.5f,0.5f,1,d)==1.0f);
  ck("pcf outside x=1",pcfFactor(true,1.1f,0.5f,0.5f,1,d)==1.0f);
  ck("pcf outside z=1",pcfFactor(true,0.5f,0.5f,-0.1f,1,d)==1.0f);
  ck("pcf edge faded to 1",near(pcfFactor(true,1.0f,0.5f,0.5f,1,d),1.0f,1e-6f));}
 ck("edge fade centre 1",near(edgeFade(0.5f,0.5f),1.0f));
 ck("edge fade rim 0",near(edgeFade(0.0f,0.5f),0.0f,1e-6f));
 ck("ortho consts",kHalfExtent==48&&kLightDist==96&&kShadowNear==2&&kShadowFar==240);
 ck("polygon offset 2/4",kPolygonOffsetFactor==2&&kPolygonOffsetUnits==4);
 ck("texel world",near(texelWorld(1024),96.0f/1024));
 ck("snap texel",near(snapTexel(1.0f,96),1.0f)&&near(snapTexel(1.4f,96),1.0f)&&near(snapTexel(-0.4f,96),-1.0f));
 /* capability table exact */
 {auto c=capability(Backend::Filament);
  ck("filament row",!c.isGles&&!c.isGles2Only&&c.sunMoon&&c.projectors);
  ck("filament summaries",std::string(c.sunMoonSummary)==kFilamentSummary&&std::string(c.projectorsSummary)==kProjectorsFilament);
  ck("filament no badges",!c.sunMoonBadge&&!c.projectorsBadge);
  ck("filament detail 2 kept",effectiveDetail(Backend::Filament,2)==2);
  ck("filament detail clamp",effectiveDetail(Backend::Filament,9)==2&&effectiveDetail(Backend::Filament,-1)==0);}
 {auto c=capability(Backend::Gles3);
  ck("gles3 row",c.isGles&&!c.isGles2Only&&c.sunMoon&&!c.projectors);
  ck("gles3 summaries",std::string(c.sunMoonSummary)==kGlesSummary&&std::string(c.projectorsSummary)==kProjectorsGles);
  ck("gles3 badges",!c.sunMoonBadge&&std::string(c.projectorsBadge)=="Filament only");
  ck("gles3 detail 2->1",effectiveDetail(Backend::Gles3,2)==1&&effectiveDetail(Backend::Gles3,0)==0);}
 {auto c=capability(Backend::Gles2);
  ck("gles2 row",c.isGles&&c.isGles2Only&&!c.sunMoon&&!c.projectors);
  ck("gles2 summaries",std::string(c.sunMoonSummary)==kGles2Summary);
  ck("gles2 badges",std::string(c.sunMoonBadge)=="ES 3.0+"&&std::string(c.projectorsBadge)=="Filament only");
  ck("gles2 detail forced 0",effectiveDetail(Backend::Gles2,2)==0&&effectiveDetail(Backend::Gles2,1)==0);}
 ck("options filament",optionEnabled(Backend::Filament,0)&&optionEnabled(Backend::Filament,1)&&optionEnabled(Backend::Filament,2));
 ck("options gles3",optionEnabled(Backend::Gles3,1)&&!optionEnabled(Backend::Gles3,2));
 ck("options gles2",optionEnabled(Backend::Gles2,0)&&!optionEnabled(Backend::Gles2,1));
 ck("slider filament detail1",resolutionSliderVisible(Backend::Filament,1));
 ck("slider hidden detail0",!resolutionSliderVisible(Backend::Filament,0));
 ck("slider hidden gles2",!resolutionSliderVisible(Backend::Gles2,2));
 ck("slider gles3 clamped visible",resolutionSliderVisible(Backend::Gles3,2));
 /* units */
 ck("units base/normal/mr/emissive",textureUnit("base")==0&&textureUnit("normal")==1&&textureUnit("mr")==2&&textureUnit("emissive")==3);
 ck("units shadow 4 terrain 5",textureUnit("shadow")==4&&textureUnit("terrainShadow")==5);
 ck("unit unknown -1",textureUnit("nope")==-1);
 /* C ABI */
 {int64_t v=0;ck("abi constant taps",lp_c467_pbrshadow_constant(0,&v)==LP_OK&&v==4);
  ck("abi constant cascades",lp_c467_pbrshadow_constant(1,&v)==LP_OK&&v==4);
  ck("abi constant programs",lp_c467_pbrshadow_constant(2,&v)==LP_OK&&v==12);
  ck("abi constant slots",lp_c467_pbrshadow_constant(3,&v)==LP_OK&&v==4);
  ck("abi constant oob",lp_c467_pbrshadow_constant(9,&v)!=LP_OK);
  ck("abi constant null",lp_c467_pbrshadow_constant(0,nullptr)!=LP_OK);}
 {const char*s=nullptr;ck("abi string header",lp_c467_pbrshadow_string(0,&s)==LP_OK&&has(s,"GltfPbrShadow.h"));
  ck("abi string harness",lp_c467_pbrshadow_string(1,&s)==LP_OK&&has(s,"gltf_pbr_shadow_harness"));
  ck("abi string doc",lp_c467_pbrshadow_string(2,&s)==LP_OK&&has(s,"C467"));
  ck("abi string oob",lp_c467_pbrshadow_string(9,&s)!=LP_OK);}
 {int32_t o=0;ck("abi plan all",lp_c467_pbrshadow_plan(1,1,1,1,1,1,1,1,&o)==LP_OK&&o==1);
  ck("abi plan missing leg",lp_c467_pbrshadow_plan(1,1,1,1,1,1,1,0,&o)==LP_OK&&o==0);
  ck("abi plan null",lp_c467_pbrshadow_plan(1,1,1,1,1,1,1,1,nullptr)!=LP_OK);}
 {int32_t o=0;ck("abi size",lp_c467_pbrshadow_shadow_size(1920,1080,1000,&o)==LP_OK&&o==1936);
  ck("abi size floor",lp_c467_pbrshadow_shadow_size(100,50,1000,&o)==LP_OK&&o==528);
  ck("abi detail gles3",lp_c467_pbrshadow_effective_detail(1,2,&o)==LP_OK&&o==1);
  ck("abi detail filament",lp_c467_pbrshadow_effective_detail(0,2,&o)==LP_OK&&o==2);
  ck("abi detail oob backend",lp_c467_pbrshadow_effective_detail(9,2,&o)!=LP_OK);}
 /* source pins: no GLES GLSL copied, c466 credit */
 {std::string h=readf("include/linkpoint_linux/GltfPbrShadow.h");
  ck("header credits c466",has(h,"cycle-466"));
  ck("header no glsl main",!has(h,"void main()"));
  ck("header no sampler2D",!has(h,"sampler2D"));
  ck("header desktop vulkan",has(h,"Filament Vulkan"));
  ck("header base untouched",has(h,"U-67"));}
 {std::string d=readf("docs/C467-GLTF-PBR-SHADOW-PARAMETERS.md");
  ck("doc present",has(d,"C467")&&has(d,"PR #121"));
  ck("doc pending honest",has(d,"PENDING"));}
 printf("[ok] gltf_pbr_shadow_harness %d/%d\n",ok,ok+fail);
 return fail?1:0;
}
