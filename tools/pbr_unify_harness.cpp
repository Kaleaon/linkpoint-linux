#include "linkpoint_linux/PbrUnify.h"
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
int main(){
  using namespace linkpoint::pbrunify;
  const double nan=std::numeric_limits<double>::quiet_NaN();
  ck("pr",kPr,527); ck("cycle",kCycle,570);
  ck("canonical",kCanonicalCount,5); ck("retired",kRetiredCount,4);
  ck("includes",kIncludeCount,8); ck("filamat",kRemainingFilamat,18);
  /* D1 canonical set */
  const char* canon[]={"prim_lit","prim_lit_mask","prim_lit_blend",
                       "prim","prim_blend"};
  for(auto n:canon){ck("canonical name",isCanonical(materialForName(n)),1);
    ck("preloads",preloadsMaterial(n),1);
    cks("roundtrip",materialName(materialForName(n)),n);}
  const char* retired[]={"prim_lit_skinned","prim_lit_skinned_mask",
                         "prim_lit_skinned_blend","prim_unlit_skinned"};
  for(auto n:retired){ck("retired",materialForName(n)==Material::Retired,1);
    ck("not preload",preloadsMaterial(n),0);
    ck("replacement canonical",isCanonical(canonicalReplacement(n)),1);}
  cks("repl lit",materialName(canonicalReplacement("prim_lit_skinned")),"prim_lit");
  cks("repl mask",materialName(canonicalReplacement("prim_lit_skinned_mask")),"prim_lit_mask");
  cks("repl blend",materialName(canonicalReplacement("prim_lit_skinned_blend")),"prim_lit_blend");
  cks("repl unlit",materialName(canonicalReplacement("prim_unlit_skinned")),"prim_blend");
  ck("unknown",materialForName("prim_lit_v2")==Material::Unknown,1);
  ck("empty unknown",materialForName("")==Material::Unknown,1);
  ck("lit count",isLit(Material::PrimLit)&&isLit(Material::PrimLitMask)&&
     isLit(Material::PrimLitBlend)&&!isLit(Material::Prim)&&
     !isLit(Material::PrimBlend),1);
  /* D2 skinning variant */
  cks("vertexDomain",vertexDomain(),"object");
  ck("no variantFilter",variantFilterExcludesSkinning(),0);
  for(auto n:canon)ck("skinning variant",skinningVariantCompiled(materialForName(n)),1);
  ck("retired no variant",skinningVariantCompiled(Material::Retired),0);
  ck("gpu default on",gpuSkinningDefaultEnabled(),1);
  cks("pref key",gpuSkinningPrefKey(),"gpu_skinning_enabled");
  ck("copy clean",copyNamesRetiredMaterial(gpuSkinningCopy()),0);
  ck("copy dirty detected",copyNamesRetiredMaterial("via prim_lit_skinned.filamat"),1);
  /* D3 routing */
  ck("opaque lit",selectShader(AlphaKind::Opaque,false,0,false,false,1.0,true)==Shader::OpaqueLit,1);
  ck("opaque fullbright",selectShader(AlphaKind::Opaque,true,0,false,false,1.0,true)==Shader::UnlitOpaque,1);
  ck("mask lit",selectShader(AlphaKind::Mask,false,0,false,false,1.0,true)==Shader::MaskedLit,1);
  ck("glowing mask stays masked",selectShader(AlphaKind::Mask,false,0.5,false,false,1.0,true)==Shader::MaskedLit,1);
  ck("glowing mask blendflag masked",selectShader(AlphaKind::Mask,false,0.5,false,true,0.5,true)==Shader::MaskedLit,1);
  ck("mask fullbright unlit blend",selectShader(AlphaKind::Mask,true,0.5,false,false,1.0,true)==Shader::UnlitBlend,1);
  ck("blend lit",selectShader(AlphaKind::Blend,false,0,false,false,0.5,true)==Shader::BlendLit,1);
  ck("blend conserve fallback",selectShader(AlphaKind::Blend,false,0,false,false,0.5,false)==Shader::UnlitBlend,1);
  ck("blend fullbright",selectShader(AlphaKind::Blend,true,0,false,false,0.5,true)==Shader::UnlitBlend,1);
  ck("semi opaque blend lit",selectShader(AlphaKind::Opaque,false,0,false,false,0.5,true)==Shader::BlendLit,1);
  ck("semi conserve unlit",selectShader(AlphaKind::Opaque,false,0,false,false,0.5,false)==Shader::UnlitBlend,1);
  ck("alpha 0.98 blend",selectShader(AlphaKind::Opaque,false,0,false,false,0.98,true)==Shader::BlendLit,1);
  ck("alpha 0.99 opaque",selectShader(AlphaKind::Opaque,false,0,false,false,0.99,true)==Shader::OpaqueLit,1);
  ck("blendflag opaque-kind blend",selectShader(AlphaKind::Opaque,false,0,false,true,1.0,true)==Shader::BlendLit,1);
  ck("hidden masked",selectShader(AlphaKind::Hidden,false,0,false,false,0,true)==Shader::MaskedLit,1);
  ck("hud unlit",selectShader(AlphaKind::Opaque,false,0,true,false,1.0,true)==Shader::UnlitOpaque,1);
  ck("hud blend unlit blend",selectShader(AlphaKind::Mask,false,0,true,true,0.5,true)==Shader::UnlitBlend,1);
  ck("nan alpha not opaque-lit",selectShader(AlphaKind::Opaque,false,0,false,false,nan,true)==Shader::BlendLit,1);
  ck("shader material blend",materialForShader(Shader::BlendLit)==Material::PrimLitBlend,1);
  cks("shader name",shaderName(Shader::MaskedLit),"MASKED_LIT");
  /* D4 glow */
  for(auto m:{Material::PrimLit,Material::PrimLitMask,Material::PrimLitBlend}){
    ck("uGlow declared",declaresUGlow(m),1);
    std::string src=std::string(glowAdditiveLine(m))+"\n"+emissiveAssignLine();
    ck("glow precedes assign",glowAdditivePrecedesAssign(src,m),1);}
  ck("unlit no uGlow",declaresUGlow(Material::PrimBlend),0);
  cks("blend glow premultiply",glowAdditiveLine(Material::PrimLitBlend),
      "emissive += c.rgb * c.a * materialParams.uGlow;");
  cks("mask glow line",glowAdditiveLine(Material::PrimLitMask),
      "emissive += c.rgb * materialParams.uGlow;");
  ck("emissive weight 0",emissiveWeight()==0.0,1);
  ck("reversed glow rejected",glowAdditivePrecedesAssign(
     std::string(emissiveAssignLine())+glowAdditiveLine(Material::PrimLit),
     Material::PrimLit),0);
  /* D5 keys */
  LitKey a; a.masked=true; a.cutoff=0.5; a.glow=0.0;
  LitKey b; b.masked=true; b.cutoff=0.0; b.glow=0.5;
  ck("cutoff/glow split no collision",a!=b,1);
  LitKey c=a; ck("key equal",a==c,1);
  c.doubleSided=true; ck("lit doubleSided in key",a!=c,1);
  c=a; c.isolationKey=7; ck("isolation in key",a!=c,1);
  ck("valid masked key",litKeyValid(a),1);
  LitKey bad1; bad1.cutoff=nan; ck("nan cutoff invalid",litKeyValid(bad1),0);
  LitKey bad2; bad2.masked=true; bad2.blended=true;
  ck("masked+blended invalid",litKeyValid(bad2),0);
  UnlitKey u1,u2; u2.doubleSided=true;
  ck("unlit doubleSided in key",u1!=u2,1);
  ck("no skinned keys",skinnedKeyClassesRemain(),0);
  ck("no skinned caches",skinnedCachesRemain(),0);
  /* D6 includes */
  ck("include list size",(long long)includeFiles().size(),8);
  for(auto&n:includeFiles())ck("include name safe",includeNameSafe(n),1);
  ck("traversal unsafe",includeNameSafe("../secret.glsl"),0);
  ck("absolute unsafe",includeNameSafe("/etc/passwd"),0);
  ck("space unsafe",includeNameSafe("a b.glsl"),0);
  std::map<std::string,std::string> files={
    {"a.glsl","A1\n//!include b.glsl\nA2\n"},
    {"b.glsl","B1\n"}};
  auto r=expandIncludes("top\n//!include a.glsl\nend\n",files);
  ck("expand ok",r.ok,1);
  ck("nested expanded",r.text.find("B1")!=std::string::npos,1);
  ck("no directive left",r.text.find("//!include")==std::string::npos,1);
  ck("order kept",r.text.find("top")<r.text.find("A1")&&
     r.text.find("A2")<r.text.find("end"),1);
  auto q=expandIncludes("//!include \"b.glsl\"\n",files);
  ck("quoted include",q.ok&&q.text.find("B1")!=std::string::npos,1);
  auto miss=expandIncludes("//!include nope.glsl\n",files);
  ck("missing fails",!miss.ok&&miss.error=="missing",1);
  std::map<std::string,std::string> cyc={{"x.glsl","//!include y.glsl\n"},
                                         {"y.glsl","//!include x.glsl\n"}};
  auto cy=expandIncludes("//!include x.glsl\n",cyc);
  ck("cycle fails",!cy.ok&&cy.error=="cycle",1);
  auto trav=expandIncludes("//!include ../x.glsl\n",files);
  ck("traversal fails",!trav.ok&&trav.error=="unsafe",1);
  auto plain=expandIncludes("no includes\n",files);
  ck("plain passthrough",plain.ok&&plain.text=="no includes\n",1);
  /* D7 renderer */
  ck("no skinned uv branch",usesLitSkinnedUvParamsBranch(),0);
  for(auto m:{Material::PrimLit,Material::PrimLitMask,Material::PrimLitBlend}){
    ck("refog broadcast",refogBroadcasts(m),1);
    ck("forEach broadcast",forEachLitInstance(m),1);}
  ck("unlit no refog",refogBroadcasts(Material::Prim),0);
  ck("avatar skin metallic 0",avatarSkinPbrMetallic(false)==0.0,1);
  ck("pbr metallic resolved",avatarSkinPbrMetallic(true)==-1.0,1);
  /* D8 diagnostics */
  ck("blend white check",unlitWhiteCheckApplies("prim_lit_blend"),1);
  ck("mask no white check",unlitWhiteCheckApplies("prim_lit_mask"),0);
  ck("blend not alpha-blend label",unlitAlphaBlendLabel("prim_lit_blend"),0);
  ck("prim_blend alpha label",unlitAlphaBlendLabel("prim_blend"),1);
  ck("white untextured fires",unlitWhiteUntextured("prim_lit_blend",false,1,1,1,0.5),1);
  ck("textured no fire",unlitWhiteUntextured("prim_lit_blend",true,1,1,1,0.5),0);
  ck("dim no fire",unlitWhiteUntextured("prim_lit_blend",false,0.9,1,1,0.5),0);
  ck("low alpha no fire",unlitWhiteUntextured("prim_lit_blend",false,1,1,1,0.25),0);
  ck("nan no fire",unlitWhiteUntextured("prim_lit",false,nan,1,1,0.5),0);
  cks("matc pin",matcPin(),"1.81.1");
  ck("linux bundles owed U-66",linuxBundlesRecompiled(),0);
  ck("planOk",planOk(1,1,1,1,1,1,1,1,1,1),1);
  ck("planOk false",planOk(1,1,1,1,1,1,1,1,1,0),0);
  /* ABI */
  {int64_t v=0; ck("abi const pr",lp_c570_pbr_constant(0,&v)==LP_OK&&v==527,1);
   ck("abi const cycle",lp_c570_pbr_constant(1,&v)==LP_OK&&v==570,1);
   ck("abi const bad",lp_c570_pbr_constant(99,&v)!=LP_OK,1);
   ck("abi const null",lp_c570_pbr_constant(0,nullptr)!=LP_OK,1);
   const char*s=nullptr;
   ck("abi string",lp_c570_pbr_string(1,&s)==LP_OK&&
      std::string(s)=="pbr_unify_harness",1);
   int32_t d=0;
   for(int k=0;k<4;++k)ck("abi decision",
     lp_c570_pbr_decision(k,&d)==LP_OK&&d==1,1);
   ck("abi decision bad",lp_c570_pbr_decision(9,&d)!=LP_OK,1);
   ck("abi plan",lp_c570_pbr_plan(1,1,1,1,1,1,1,1,1,1,&d)==LP_OK&&d==1,1);}
  std::printf("%d/%d [ok]\n",ok,ok+bad);
  return bad?1:0;
}
