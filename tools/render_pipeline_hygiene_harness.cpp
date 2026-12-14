/* Mirror cycle 558 harness: PR #554 render pipeline hygiene.
 * Behavioural, no sockets. */
#include "linkpoint_linux/RenderPipelineHygiene.h"
#include "linkpoint_base.h"
#include <cmath>
#include <cstdio>
#include <cstring>
#include <limits>
using namespace linkpoint::renderhygiene;
static int fails = 0;
static void ck(const char* n, bool ok) {
  printf("[%s] %s\n", ok ? "ok" : "FAIL", n);
  if (!ok) fails++;
}
static bool near(double a, double b) { return std::fabs(a-b) < 1e-6; }
static FormatProbe good() { return {true,true,true,true}; }
static FormatProbe bad() { return {false,false,false,false}; }
int main() {
  ck("pr 554", kPr == 554);
  ck("cycle 558", kCycle == 558);
  ck("files 8", kFiles == 8);
  ck("additions 806", kAdditions == 806);
  ck("deletions 117", kDeletions == 117);
  ck("near 0.1", near(kCameraNear, 0.1));
  ck("far 1000", near(kCameraFar, 1000.0));
  ck("horizon hi 0.04", near(kHorizonMaskHi, 0.04));
  ck("max recreate 3", kMaxDeviceRecreate == 3);
  /* D1 formats */
  { auto c = chooseOffscreen(true, good(), good(), bad());
    ck("modern depth24", c.depth == DepthFormat::Depth24);
    ck("modern rgba16f", c.color == ColorFormat::Rgba16f);
    ck("modern hdr", c.hdr);
    ck("modern not degraded", !c.degraded); }
  { auto c = chooseOffscreen(true, bad(), bad(), good());
    ck("fallback depth16", c.depth == DepthFormat::Depth16);
    ck("fallback r11g11b10", c.color == ColorFormat::R11fG11fB10f);
    ck("fallback hdr kept", c.hdr);
    ck("fallback degraded flagged", c.degraded); }
  { auto c = chooseOffscreen(true, good(), bad(), bad());
    ck("rgba8 last resort", c.color == ColorFormat::Rgba8);
    ck("rgba8 not hdr", !c.hdr);
    ck("rgba8 degraded", c.degraded); }
  { auto c = chooseOffscreen(false, good(), good(), good());
    ck("legacy depth16 only", c.depth == DepthFormat::Depth16);
    ck("legacy rgba8 only", c.color == ColorFormat::Rgba8);
    ck("legacy degraded", c.degraded); }
  { FormatProbe p = good(); p.blendable = false;
    ck("complete but not blendable unusable", !p.usable());
    auto c = chooseOffscreen(true, good(), p, good());
    ck("unblendable hdr skipped", c.color == ColorFormat::R11fG11fB10f); }
  { FormatProbe p = good(); p.filterable = false;
    ck("unfilterable unusable", !p.usable()); }
  { FormatProbe p = good(); p.complete = false;
    ck("incomplete unusable", !p.usable()); }
  /* D2 sky */
  { auto u = skyUpload(SkyPath::OffscreenPost);
    ck("offscreen raw linear", u.rawLinear);
    ck("offscreen not mapped here", !u.toneMappedHere);
    ck("sun uses sunDiffuse", u.sunUsesSunDiffuse);
    ck("light uses lightDiffuse", u.lightUsesLightDiffuse); }
  { auto u = skyUpload(SkyPath::DirectToScreen);
    ck("direct not raw", !u.rawLinear);
    ck("direct mapped here", u.toneMappedHere); }
  ck("offscreen+post once", toneMappedExactlyOnce(SkyPath::OffscreenPost, true));
  ck("offscreen no post zero", !toneMappedExactlyOnce(SkyPath::OffscreenPost, false));
  ck("direct no post once", toneMappedExactlyOnce(SkyPath::DirectToScreen, false));
  ck("direct+post double", !toneMappedExactlyOnce(SkyPath::DirectToScreen, true));
  /* D3 horizon */
  ck("mask below horizon 0", horizonMask(-0.1f) == 0.0f);
  ck("mask at horizon 0", horizonMask(0.0f) == 0.0f);
  ck("mask above band 1", horizonMask(0.04f) == 1.0f);
  ck("mask high 1", horizonMask(1.0f) == 1.0f);
  ck("mask midpoint half", near(horizonMask(0.02f), 0.5));
  ck("mask monotonic", horizonMask(0.01f) < horizonMask(0.02f) &&
                        horizonMask(0.02f) < horizonMask(0.03f));
  float nan = std::numeric_limits<float>::quiet_NaN();
  ck("mask nan 0", horizonMask(nan) == 0.0f);
  ck("mask inf 0", horizonMask(std::numeric_limits<float>::infinity()) == 0.0f);
  { auto d = gateDiscs({1,2,3,4}, -1.0f);
    ck("discs gated below", d.sunDisc==0 && d.sunHalo==0 &&
                             d.moonDisc==0 && d.moonGlow==0); }
  { auto d = gateDiscs({1,2,3,4}, 1.0f);
    ck("discs pass above", d.sunDisc==1 && d.sunHalo==2 &&
                            d.moonDisc==3 && d.moonGlow==4); }
  { auto d = gateDiscs({nan,2,3,4}, 1.0f);
    ck("disc nan sanitized", d.sunDisc==0 && d.sunHalo==2); }
  /* D4 recovery */
  { auto p = planRecovery(GpuStatus::Ok, 0, true);
    ck("ok no recovery", !p.recreate && !p.giveUp); }
  { auto p = planRecovery(GpuStatus::DeviceLost, 0, true);
    ck("lost drop no destroy", p.dropHandlesNoDestroy);
    ck("lost recreate", p.recreate);
    ck("lost reattach valid surface", p.reattachSurface);
    ck("lost reinit", p.reinit);
    ck("lost not give up", !p.giveUp); }
  { auto p = planRecovery(GpuStatus::SurfaceLost, 0, false);
    ck("surface invalid no reattach", !p.reattachSurface && p.recreate); }
  { auto p = planRecovery(GpuStatus::DeviceLost, 3, true);
    ck("bounded retries give up", p.giveUp && !p.recreate); }
  { auto p = planRecovery(GpuStatus::OtherError, 0, true);
    ck("other error no recreate", !p.recreate && !p.dropHandlesNoDestroy); }
  /* D5 per-view camera */
  { auto c = viewCamera(1,2,3,7);
    ck("camera valid", c.valid && c.x==1 && c.y==2 && c.z==3);
    ck("camera fresh same gen", cameraFresh(c,7));
    ck("camera stale other gen", !cameraFresh(c,8)); }
  { auto c = viewCamera(nan,2,3,7);
    ck("camera nan invalid", !c.valid && !cameraFresh(c,7)); }
  { auto a = viewCamera(1,0,0,1), b = viewCamera(9,0,0,1);
    ck("per-view independent", a.x==1 && b.x==9); }
  /* D6 fullbright */
  ck("fb pbr lit", resolveProgram({true,true,false,false}) == Program::PrimLit);
  ck("fb khr lit", resolveProgram({true,false,true,false}) == Program::PrimLit);
  ck("fb emissive lit", resolveProgram({true,false,false,true}) == Program::PrimLit);
  ck("fb plain unlit", resolveProgram({true,false,false,false}) == Program::PrimUnlit);
  ck("non-fb lit", resolveProgram({false,false,false,false}) == Program::PrimLit);
  ck("fb uniform 1", fullbrightUniform({true,true,false,false}) == 1.0f);
  ck("plain fb uniform 0", fullbrightUniform({true,false,false,false}) == 0.0f);
  ck("emissive after mix", near(composeFullbright(0.5f,0.25f,false),0.75));
  ck("emissive single owner", near(composeFullbright(0.5f,0.25f,true),0.5));
  ck("emissive nan sanitized", near(composeFullbright(0.5f,nan,false),0.5));
  ck("base nan sanitized", near(composeFullbright(nan,0.25f,false),0.25));
  /* D7 state guard */
  { RenderState s{9,9,true,3,42};
    { StateGuard g(s); s.blendSrc=7; s.cullFace=false;
      s.activeTextureUnit=5; s.boundTexture=99; }
    ck("guard blend restored", s.blendSrc==kBlendSrcAlpha &&
                                s.blendDst==kBlendOneMinusSrcAlpha);
    ck("guard cull prior restored", s.cullFace==true);
    ck("guard texture unit 0", s.activeTextureUnit==0);
    ck("guard texture unbound", s.boundTexture==0); }
  { RenderState s{9,9,false,3,42};
    StateGuard g(s); g.restore(); s.cullFace=true; g.restore();
    ck("guard restore idempotent", s.cullFace==true && g.restored()); }
  /* D8 plan + ABI */
  ck("plan all", planOk(1,1,1,1,1,1,1,1,1,1));
  ck("plan missing leg", !planOk(1,1,1,1,1,1,1,1,1,0));
  { int64_t v=0; ck("abi constant pr",
      lp_c558_renderhygiene_constant(0,&v)==LP_OK && v==554);
    ck("abi constant cycle",
      lp_c558_renderhygiene_constant(1,&v)==LP_OK && v==558);
    ck("abi constant oob",
      lp_c558_renderhygiene_constant(99,&v)!=LP_OK);
    ck("abi constant null", lp_c558_renderhygiene_constant(0,nullptr)!=LP_OK); }
  { const char* s=nullptr;
    ck("abi string header", lp_c558_renderhygiene_string(0,&s)==LP_OK &&
       std::strcmp(s,"include/linkpoint_linux/RenderPipelineHygiene.h")==0);
    ck("abi string harness", lp_c558_renderhygiene_string(1,&s)==LP_OK &&
       std::strcmp(s,"render_pipeline_hygiene_harness")==0); }
  { int32_t o=-1;
    ck("abi decision formats", lp_c558_renderhygiene_decision(0,&o)==LP_OK && o==1);
    ck("abi decision horizon", lp_c558_renderhygiene_decision(1,&o)==LP_OK && o==1);
    ck("abi decision recovery", lp_c558_renderhygiene_decision(2,&o)==LP_OK && o==1);
    ck("abi decision fullbright", lp_c558_renderhygiene_decision(3,&o)==LP_OK && o==1);
    ck("abi decision oob", lp_c558_renderhygiene_decision(9,&o)!=LP_OK); }
  { int32_t o=-1;
    ck("abi plan all", lp_c558_renderhygiene_plan(1,1,1,1,1,1,1,1,1,1,&o)==LP_OK && o==1);
    ck("abi plan missing", lp_c558_renderhygiene_plan(1,1,1,1,1,1,1,1,1,0,&o)==LP_OK && o==0); }
  printf("%s %d failures\n", fails ? "FAIL" : "PASS", fails);
  return fails ? 1 : 0;
}
