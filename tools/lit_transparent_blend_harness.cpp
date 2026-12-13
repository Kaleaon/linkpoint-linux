/* Mirror cycle 519 harness: PR #392 lit blend slice. */
#include "linkpoint_linux/LitTransparentBlend.h"
#include "linkpoint_base.h"
#include <cmath>
#include <cstdio>
#include <cstring>
using namespace linkpoint::litblend;
static int fails = 0;
static void ck(const char* n, bool ok) {
  printf("[%s] %s\n", ok ? "ok" : "FAIL", n);
  if (!ok) fails++;
}
static bool near(float a, float b) { return std::fabs(a - b) < 1e-6f; }
int main() {
  ck("pr 392", kPr == 392);
  ck("merge sha len", std::strlen(kMergeSha) == 40);
  ck("head sha len", std::strlen(kHeadSha) == 40);
  ck("base sha len", std::strlen(kBaseSha) == 40);
  ck("files/add/del", kFiles == 16 && kAdditions == 709 && kDeletions == 53);
  ck("registry counts", kCoreCount == 14 && kOptionalCount == 8);
  ck("cache caps", kMaxLitBlendInstances == 256 &&
     kMaxLitSkinnedBlendInstances == 128);
  ck("filament version", std::strcmp(kFilamentVersion, "1.81.1") == 0);
  /* D-C519-1 registry/defs */
  ck("lit blend core", isCore("prim_lit_blend") && !isOptional("prim_lit_blend"));
  ck("skinned blend optional", isOptional("prim_lit_skinned_blend") &&
     !isCore("prim_lit_skinned_blend"));
  { bool overlap = false;
    for (auto* c : kCoreMaterials) if (isOptional(c)) overlap = true;
    ck("registry no overlap", !overlap); }
  ck("attach resync skinned blend", attachForcesResync("prim_lit_skinned_blend"));
  ck("attach no resync core", !attachForcesResync("prim_lit_blend"));
  { auto d = litBlendDef();
    ck("lit blend def", d.core && d.lit && d.transparent && !d.depthWrite);
    ck("lit blend terms", d.projector && d.amblit && d.fog && d.glow); }
  { auto d = litSkinnedBlendDef();
    ck("skinned blend def", !d.core && d.lit && d.transparent && !d.depthWrite);
    ck("skinned blend no proj/fog", !d.projector && !d.amblit && !d.fog && d.glow); }
  /* D-C519-2 routing */
  ck("blend lit variant", litVariant(false,false,AlphaMode::Blend,true,0,1) == LitVariant::Blend);
  ck("blend lit variant blend flag", litVariant(false,true,AlphaMode::Blend,true,0,0.5f) == LitVariant::Blend);
  ck("blend glow stays lit", litVariant(false,true,AlphaMode::Blend,true,0.5f,0.5f) == LitVariant::Blend);
  ck("blend fullbright unlit", litVariant(true,true,AlphaMode::Blend,true,0,0.5f) == LitVariant::Unlit);
  ck("blend disallowed unlit", litVariant(false,true,AlphaMode::Blend,false,0,0.5f) == LitVariant::Unlit);
  ck("mask masked", litVariant(false,false,AlphaMode::Mask,true,0,1) == LitVariant::Masked);
  ck("mask glow unlit", litVariant(false,false,AlphaMode::Mask,true,0.5f,1) == LitVariant::Unlit);
  ck("opaque lit", litVariant(false,false,AlphaMode::Opaque,true,0,1) == LitVariant::Opaque);
  ck("opaque alpha boundary", litVariant(false,false,AlphaMode::Opaque,true,0,0.99f) == LitVariant::Opaque);
  ck("opaque low alpha unlit", litVariant(false,false,AlphaMode::Opaque,true,0,0.98f) == LitVariant::Unlit);
  ck("opaque blend flag unlit", litVariant(false,true,AlphaMode::Opaque,true,0,1) == LitVariant::Unlit);
  ck("nan glow mask lit", litVariant(false,false,AlphaMode::Mask,true,NAN,1) == LitVariant::Masked);
  ck("shader blend lit", selectShader(ResolvedKind::Blend,true,false,0,false,true) == FaceShader::BlendLit);
  ck("shader blend fullbright", selectShader(ResolvedKind::Blend,true,true,0,false,true) == FaceShader::UnlitBlend);
  ck("shader blend disallowed", selectShader(ResolvedKind::Blend,true,false,0,false,false) == FaceShader::UnlitBlend);
  ck("shader blend glow lit", selectShader(ResolvedKind::Blend,true,false,0.5f,false,true) == FaceShader::BlendLit);
  ck("shader hud blend", selectShader(ResolvedKind::Blend,true,false,0,true,true) == FaceShader::UnlitBlend);
  ck("shader hud opaque", selectShader(ResolvedKind::Opaque,false,false,0,true,true) == FaceShader::UnlitOpaque);
  ck("shader hidden", selectShader(ResolvedKind::Hidden,false,false,0,false,true) == FaceShader::Hidden);
  ck("shader opaque lit", selectShader(ResolvedKind::Opaque,false,false,0,false,true) == FaceShader::OpaqueLit);
  ck("shader opaque fullbright", selectShader(ResolvedKind::Opaque,false,true,0,false,true) == FaceShader::UnlitOpaque);
  ck("shader mask lit", selectShader(ResolvedKind::Mask,false,false,0,false,true) == FaceShader::MaskedLit);
  ck("shader mask glow", selectShader(ResolvedKind::Mask,false,false,0.5f,false,true) == FaceShader::UnlitBlend);
  /* D-C519-3 fallback/skinning */
  ck("allow normal", isLitBlendAllowed(false, BudgetTier::Balanced));
  ck("allow quality", isLitBlendAllowed(false, BudgetTier::Quality));
  ck("disallow battery", !isLitBlendAllowed(true, BudgetTier::Quality));
  ck("disallow conserve", !isLitBlendAllowed(false, BudgetTier::Conserve));
  ck("cpu blend both absent", needsCpuSkinning(FaceShader::BlendLit,true,false,false));
  ck("cpu blend shader present", !needsCpuSkinning(FaceShader::BlendLit,true,true,false));
  ck("cpu blend unlit fallback", !needsCpuSkinning(FaceShader::BlendLit,true,false,true));
  ck("cpu masked absent", needsCpuSkinning(FaceShader::MaskedLit,false,true,true));
  ck("cpu opaque never", !needsCpuSkinning(FaceShader::OpaqueLit,false,false,false));
  ck("skinned path blend", std::strcmp(skinnedBlendPath(true,true),"prim_lit_skinned_blend")==0);
  ck("skinned path fallback", std::strcmp(skinnedBlendPath(false,true),"prim_unlit_skinned")==0);
  ck("skinned path none", std::strcmp(skinnedBlendPath(false,false),"")==0);
  ck("resync tier flip blend", blendTierResync(true,false,"prim_lit_blend",false));
  ck("resync tier flip back", blendTierResync(false,true,"prim_blend",false));
  ck("no resync same policy", !blendTierResync(true,true,"prim_lit_blend",false));
  ck("no resync opaque path", !blendTierResync(true,false,"prim_lit",false));
  ck("no resync hud hardened", !blendTierResync(true,false,"prim_blend",true));
  /* D-C519-4 colour */
  { auto c = effectiveColor({1,0.5f,0,0.5f},{0.5f,1,1,0.5f});
    ck("effective colour incl alpha", near(c.r,0.5f)&&near(c.g,0.5f)&&near(c.b,0)&&near(c.a,0.25f)); }
  { auto c = effectiveColor({0.5f},{});
    ck("effective short defaults", near(c.r,0.5f)&&near(c.g,1)&&near(c.a,1)); }
  { auto c = effectiveColor({2,-1,NAN,2},{1,1,1,1});
    ck("effective clamped finite", near(c.r,1)&&near(c.g,0)&&near(c.b,0)&&near(c.a,1)); }
  { auto c = premultiply({1,0.5f,0,0.5f});
    ck("premultiply", near(c.r,0.5f)&&near(c.g,0.25f)&&near(c.b,0)&&near(c.a,0.5f)); }
  { auto c = premultiply({1,1,1,0});
    ck("premultiply clear glass", near(c.r,0)&&near(c.a,0)); }
  { auto e = glowEmissive({1,0.5f,0,0.5f},0.4f);
    ck("glow emissive alpha scaled", near(e[0],0.2f)&&near(e[1],0.1f)&&near(e[2],0)); }
  ck("glow nan zero", near(glowEmissive({1,1,1,1},NAN)[0],0));
  /* D-C519-5/6 caches/transparency */
  ck("key blend valid", cacheKeyValid(false,true));
  ck("key masked valid", cacheKeyValid(true,false));
  ck("key both invalid", !cacheKeyValid(true,true));
  ck("trim half blend", trimTarget(256)==128);
  ck("trim half skinned", trimTarget(128)==64);
  ck("transparency default", parseTransparency("default")==TransparencyMode::Default);
  ck("transparency empty default", parseTransparency("")==TransparencyMode::Default);
  ck("transparency one side", parseTransparency("twoPassesOneSide")==TransparencyMode::TwoPassesOneSide);
  ck("transparency two sides snake", parseTransparency("two_passes_two_sides")==TransparencyMode::TwoPassesTwoSides);
  ck("transparency case trim", parseTransparency(" TwoPassesOneSide ")==TransparencyMode::TwoPassesOneSide);
  ck("transparency typo invalid", !parseTransparency("twoPassesOneSid"));
  /* D-C519-7 camera/priority */
  ck("blend path lit", isBlendShaderPath("prim_lit_blend"));
  ck("blend path skinned lit", isBlendShaderPath("prim_lit_skinned_blend"));
  ck("blend path opaque no", !isBlendShaderPath("prim_lit"));
  ck("priority blend", transparentPriority(false,{"prim_lit","prim_lit_blend"}));
  ck("priority hud no", !transparentPriority(true,{"prim_blend"}));
  ck("priority opaque no", !transparentPriority(false,{"prim_lit"}));
  ck("camera hide lit blend", cameraInsideShouldHide({"prim_lit_blend"},false,true));
  ck("camera hide skinned blend hardened", cameraInsideShouldHide({"prim_lit_skinned_blend"},false,true));
  ck("camera hide mixed hidden", cameraInsideShouldHide({"prim_blend","hidden"},false,true));
  ck("camera no hide opaque mixed", !cameraInsideShouldHide({"prim_blend","prim_lit"},false,true));
  ck("camera no hide avatar", !cameraInsideShouldHide({"prim_lit_blend"},true,true));
  ck("camera no hide outside", !cameraInsideShouldHide({"prim_lit_blend"},false,false));
  ck("camera no hide empty", !cameraInsideShouldHide({},false,true));
  ck("camera no hide all hidden", !cameraInsideShouldHide({"hidden"},false,true));
  ck("plan ok", planOk(1,1,1,1,1,1,1,1,1,1));
  ck("plan rejects mobile filamat", !planOk(1,1,1,1,1,1,1,0,1,1));
  ck("plan rejects hud resync", !planOk(1,1,1,1,1,1,1,1,0,1));
  /* C ABI */
  { int64_t v=-1;
    ck("abi constant pr", lp_c519_litblend_constant(0,&v)==LP_OK && v==392);
    ck("abi constant core", lp_c519_litblend_constant(1,&v)==LP_OK && v==14);
    ck("abi constant cache", lp_c519_litblend_constant(2,&v)==LP_OK && v==256);
    ck("abi constant bad", lp_c519_litblend_constant(99,&v)!=LP_OK);
    ck("abi constant null", lp_c519_litblend_constant(0,nullptr)!=LP_OK); }
  { const char* s=nullptr;
    ck("abi string header", lp_c519_litblend_string(0,&s)==LP_OK && std::strstr(s,"LitTransparentBlend.h"));
    ck("abi string material", lp_c519_litblend_string(3,&s)==LP_OK && std::strcmp(s,"prim_lit_blend")==0);
    ck("abi string bad", lp_c519_litblend_string(99,&s)!=LP_OK); }
  { int32_t out=-1;
    /* packed litVariant*10+faceShader; blend lit = 3*10+3 */
    ck("abi decision blend lit", lp_c519_litblend_decision(0,2,1,0,&out)==LP_OK && out==33);
    ck("abi decision blend disallowed", lp_c519_litblend_decision(0,2,0,0,&out)==LP_OK && out==5);
    ck("abi decision fullbright", lp_c519_litblend_decision(1,2,1,0,&out)==LP_OK && out==5);
    ck("abi decision bad mode", lp_c519_litblend_decision(0,9,1,0,&out)!=LP_OK); }
  { int32_t out=-1;
    ck("abi plan", lp_c519_litblend_plan(1,1,1,1,1,1,1,1,1,1,&out)==LP_OK && out==1);
    ck("abi plan reject", lp_c519_litblend_plan(1,1,1,1,1,1,1,0,1,1,&out)==LP_OK && out==0); }
  printf("%s lit_transparent_blend_harness\n", fails ? "FAIL" : "PASS");
  return fails ? 1 : 0;
}
