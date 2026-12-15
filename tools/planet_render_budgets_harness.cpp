#include "linkpoint_linux/PlanetRenderBudgets.h"
#include "linkpoint_base.h"
#include <cstdio>
#include <string>
static int ok=0,bad=0;
static void ck(const char*n,long long got,long long want){
 if(got==want){++ok;std::printf("[ok] %s\n",n);}
 else{++bad;std::printf("[FAIL] %s got %lld want %lld\n",n,got,want);}}
static void cks(const char*n,const std::string&got,
    const std::string&want){ck(n,got==want?1:0,1);}
int main(){
 using namespace linkpoint::planetbudgets;
 ck("pr",kPr,798);ck("cycle",kCycle,597);
 ck("files",kChangedFiles,11);ck("additions",kAdditions,665);
 ck("deletions",kDeletions,55);ck("decisions",kDecisions,8);
 ck("surfaces",kSurfaces,4);
 /* D1/D2 constrained profile */
 auto c=resolveProfile(DeviceTier::Constrained,false,ThermalTier::Normal,false);
 ck("constrained terrain 24",c.terrainResolution,24);
 ck("constrained sea 16",c.seaResolution,16);
 ck("constrained min 600",c.minScalePermille,600);
 ck("constrained max 1000",c.maxScalePermille,1000);
 ck("constrained dynres on",c.dynamicResolutionEnabled,1);
 ck("constrained AA off",c.antiAliasingEnabled,0);
 ck("constrained dither off",c.temporalDitheringEnabled,0);
 ck("constrained post on",c.postProcessingEnabled,1);
 ck("constrained cap30",c.capTo30Fps,1);
 ck("constrained HQ upscale",c.highQualityUpscaling,1);
 /* standard/high normal */
 for(auto tier:{DeviceTier::Standard,DeviceTier::HighEnd}){
  auto p=resolveProfile(tier,false,ThermalTier::Normal,false);
  ck("std terrain 48",p.terrainResolution,48);
  ck("std sea 32",p.seaResolution,32);
  ck("std min 700",p.minScalePermille,700);
  ck("std max 1000",p.maxScalePermille,1000);
  ck("std AA on",p.antiAliasingEnabled,1);
  ck("std dither on",p.temporalDitheringEnabled,1);
  ck("std no cap",p.capTo30Fps,0);
  auto pre=resolveProfile(tier,false,ThermalTier::PreThrottle,false);
  ck("pre max 900",pre.maxScalePermille,900);
  ck("pre min 700",pre.minScalePermille,700);
  ck("pre AA kept",pre.antiAliasingEnabled,1);
  ck("pre no cap",pre.capTo30Fps,0);
  ck("pre dynres forced",pre.dynamicResolutionEnabled,1);
  auto th=resolveProfile(tier,false,ThermalTier::Throttled,false);
  ck("throttled min 500",th.minScalePermille,500);
  ck("throttled max 720",th.maxScalePermille,720);
  ck("throttled AA off",th.antiAliasingEnabled,0);
  ck("throttled dither off",th.temporalDitheringEnabled,0);
  ck("throttled cap30",th.capTo30Fps,1);
  ck("throttled lowQ upscale",th.highQualityUpscaling,0);
  auto bs=resolveProfile(tier,true,ThermalTier::Normal,false);
  ck("battery min 500",bs.minScalePermille,500);
  ck("battery max 720",bs.maxScalePermille,720);
  ck("battery cap30",bs.capTo30Fps,1);
  ck("battery AA kept",bs.antiAliasingEnabled,1);
  auto pip=resolveProfile(tier,false,ThermalTier::Normal,true);
  ck("pip min 500",pip.minScalePermille,500);
  ck("pip max 650",pip.maxScalePermille,650);
  ck("pip cap30",pip.capTo30Fps,1);
  ck("pip AA kept",pip.antiAliasingEnabled,1);
 }
 /* precedence: pip > battery/throttled > pre > constrained */
 auto pp=resolveProfile(DeviceTier::Constrained,true,ThermalTier::Throttled,true);
 ck("pip wins max 650",pp.maxScalePermille,650);
 auto pb=resolveProfile(DeviceTier::Constrained,false,ThermalTier::PreThrottle,false);
 ck("pre over constrained max 900",pb.maxScalePermille,900);
 ck("pre constrained min 600",pb.minScalePermille,600);
 auto pt=resolveProfile(DeviceTier::Constrained,false,ThermalTier::Throttled,false);
 ck("throttled constrained max 720",pt.maxScalePermille,720);
 /* user dynres toggle only in normal branch */
 ck("user dynres off honoured",
    resolveProfile(DeviceTier::Standard,false,ThermalTier::Normal,false,false)
        .dynamicResolutionEnabled,0);
 ck("user dynres off overridden by battery",
    resolveProfile(DeviceTier::Standard,true,ThermalTier::Normal,false,false)
        .dynamicResolutionEnabled,1);
 /* D2 vertex/index counts */
 ck("constrained terrain verts",terrainVertices(24),3750);
 ck("constrained sea verts",terrainVertices(16),1734);
 ck("constrained total verts",terrainVertices(24)+terrainVertices(16),5484);
 ck("full terrain verts",terrainVertices(48),14406);
 ck("full sea verts",terrainVertices(32),6534);
 ck("full total verts",terrainVertices(48)+terrainVertices(32),20940);
 ck("constrained indices",meshIndices(24)+meshIndices(16),29952);
 ck("full indices",meshIndices(48)+meshIndices(32),119808);
 ck("vert reduction >70%",
    (terrainVertices(24)+terrainVertices(16))*100 <
        (terrainVertices(48)+terrainVertices(32))*30,1);
 ck("height invariant",heightInvariantAcrossResolutions(),1);
 ck("regen on boundary",meshRegenRequired(48,32,24,16),1);
 ck("no regen same",meshRegenRequired(48,32,48,32),0);
 ck("regen sea only",meshRegenRequired(48,32,48,16),1);
 /* D3 AA apply */
 auto aaOff=applyAa(c,true,true,4,true);
 ck("AA off fxaa",aaOff.fxaa,0);ck("AA off taa",aaOff.taa,0);
 ck("AA off msaa 1",aaOff.msaaSamples,1);
 ck("AA off dither",aaOff.dithering,0);
 auto std=resolveProfile(DeviceTier::Standard,false,ThermalTier::Normal,false);
 auto aaOn=applyAa(std,true,false,4,true);
 ck("AA on fxaa kept",aaOn.fxaa,1);ck("AA on taa kept off",aaOn.taa,0);
 ck("AA on msaa kept",aaOn.msaaSamples,4);
 ck("AA on dither kept",aaOn.dithering,1);
 ck("msaa floor 1",applyAa(std,false,false,0,false).msaaSamples,1);
 /* D4 pacing: 60Hz capped -> 30/60, uncapped 60, 120Hz -> 30 */
 ck("interval ns",kFrameIntervalNs,33333333);
 ck("tolerance ns",kFrameToleranceNs,2000000);
 auto sim=[](long long step,int ticks,bool cap){
  int rendered=0;bool has=false;long long last=0;
  for(int t=0;t<ticks;++t){long long now=1000000000LL+t*step;
   auto d=shouldRenderFrame(now,has,last,cap);
   if(d.render){++rendered;last=now;has=true;}}
  return rendered;};
 ck("60Hz capped 30",sim(16666667,60,true),30);
 ck("60Hz uncapped 60",sim(16666667,60,false),60);
 ck("120Hz capped 30",sim(8333333,120,true),30);
 ck("90Hz capped 30",sim(11111111,90,true),30);
 ck("first frame renders",shouldRenderFrame(5,false,0,true).render,1);
 ck("epoch last not sentinel",
    shouldRenderFrame(16666667,true,0,true).render,0);
 ck("cubemap bypass",shouldRenderFrame(100,true,90,true,true).render,1);
 auto back=shouldRenderFrame(50,true,100,true);
 ck("backwards renders",back.render,1);
 ck("backwards rebases",back.rebase,1);
 ck("normal no rebase",shouldRenderFrame(40000000,true,0,true).rebase,0);
 ck("tolerance edge renders",
    shouldRenderFrame(kFrameIntervalNs-kFrameToleranceNs,true,0,true).render,1);
 ck("below tolerance skips",
    shouldRenderFrame(kFrameIntervalNs-kFrameToleranceNs-1,true,0,true).render,0);
 /* D5 preflight */
 auto vk=evaluatePreFlight(true,3,false,7);
 ck("vulkan backend",(long long)vk.backend,(long long)Backend::FilamentVulkan);
 ck("vulkan may init",vk.mayInitFilament(),1);
 ck("vulkan generation",vk.generation,7);
 auto gl=evaluatePreFlight(false,3,false,7);
 ck("gl backend",(long long)gl.backend,(long long)Backend::FilamentGl);
 ck("gl reason no-vulkan",(long long)gl.reason,(long long)FallbackReason::NoVulkan);
 auto g2=evaluatePreFlight(false,2,false,7);
 ck("gl2 fallback",(long long)g2.backend,(long long)Backend::Fallback);
 ck("gl2 no filament init",g2.mayInitFilament(),0);
 ck("gl2 reason",(long long)g2.reason,(long long)FallbackReason::GlTooLow);
 auto ie=evaluatePreFlight(true,3,true,7);
 ck("init error fallback",(long long)ie.backend,(long long)Backend::Fallback);
 ck("init error reason",(long long)ie.reason,
    (long long)FallbackReason::FilamentInitFailed);
 ck("init error no re-init",ie.mayInitFilament(),0);
 /* D6 registry */
 Registry r;
 ck("empty dispatch none",r.dispatchTrim(TrimTier::Moderate).has_value(),0);
 r.reg(10,1,RendererKind::PlanetFallback);
 ck("fallback trimmable",
    (long long)*r.dispatchTrim(TrimTier::Moderate),(long long)TrimTier::Moderate);
 ck("fallback no invalidate",r.dispatchInvalidateGpu(),0);
 ck("stale unreg rejected",r.unreg(10,0),0);
 ck("still active after stale",r.hasActive,1);
 r.reg(11,2,RendererKind::SlEngine);
 ck("old unreg no clobber",r.unreg(10,1),0);
 ck("sl invalidate ok",r.dispatchInvalidateGpu(),1);
 ck("exact unreg",r.unreg(11,2),1);
 ck("inactive after unreg",r.hasActive,0);
 ck("aggressive flag",trimIsAggressive(TrimTier::Aggressive),1);
 ck("moderate not aggressive",trimIsAggressive(TrimTier::Moderate),0);
 /* trim dispatcher */
 TrimDispatcher d; d.started=true;
 ck("started drains in frame",
    (long long)d.requestTrim(TrimTier::Moderate),
    (long long)TrimDispatcher::Action::DrainInFrame);
 auto dr=d.drain();
 ck("started drain tier",(long long)*dr.tier,(long long)TrimTier::Moderate);
 ck("started drain no flush",dr.flush,0);
 d.started=false;
 ck("stopped posts drain",
    (long long)d.requestTrim(TrimTier::Normal),
    (long long)TrimDispatcher::Action::PostDrain);
 ck("second coalesces",
    (long long)d.requestTrim(TrimTier::Aggressive),
    (long long)TrimDispatcher::Action::None);
 dr=d.drain();
 ck("coalesced max tier",(long long)*dr.tier,(long long)TrimTier::Aggressive);
 ck("stopped drain flushes",dr.flush,1);
 d.alreadyFlushed=true;
 d.requestTrim(TrimTier::Normal);
 ck("no double flush",d.drain().flush,0);
 d.started=true; d.requestTrim(TrimTier::Normal);
 ck("onStopped posts",(long long)d.onStopped(),
    (long long)TrimDispatcher::Action::PostDrain);
 d.cancel();
 ck("cancel drops pending",d.drain().tier.has_value(),0);
 ck("after destroy dropped",
    (long long)d.requestTrim(TrimTier::Aggressive),
    (long long)TrimDispatcher::Action::Dropped);
 ck("dropped counted",d.droppedAfterDestroy,1);
 ck("no pending after destroy",d.pending.has_value(),0);
 /* D7 apply state */
 ApplyState a;
 ck("pip before surface queued",a.updatePip(true),1);
 ck("queued flag",a.queuedPip,1);
 ck("no dirty before surface",a.qualityDirty,0);
 a.onSurfaceReady();
 ck("dirty after surface",a.qualityDirty&&a.vsyncDirty,1);
 ck("queue cleared",a.queuedPip,0);
 a.qualityDirty=a.vsyncDirty=false;
 ck("idempotent pip",a.updatePip(true),0);
 ck("idempotent no dirty",a.qualityDirty,0);
 ck("pip off changes",a.updatePip(false),1);
 for(int i=0;i<120;++i)a.onFrame();
 ck("frames counted",a.framesRendered,120);
 ck("options allocated once",a.optionAllocations,3);
 /* D8 status keys / defects / ABI */
 cks("status reduced capped",statusKey(c),"planet.budget.reduced_capped");
 cks("status full",statusKey(std),"planet.budget.full");
 cks("status capped",statusKey(resolveProfile(DeviceTier::Standard,true,
     ThermalTier::Normal,false)),"planet.budget.capped_30fps");
 cks("atspi name",kAtSpiName,"planet_budget_status");
 ck("u66 pending",kQtWiringPendingU66,1);
 ck("defects not copied",defectsNotCopied(),1);
 ck("plan ok",planOk(1,1,1,1,1,1,1,1,1,1),1);
 ck("plan rejects gap",planOk(1,1,1,1,1,1,1,1,1,0),0);
 int64_t v=0;const char*s=nullptr;int32_t o=0;
 ck("abi const pr",lp_c597_planetbudgets_constant(0,&v)==LP_OK&&v==798,1);
 ck("abi const cycle",lp_c597_planetbudgets_constant(1,&v)==LP_OK&&v==597,1);
 ck("abi const bad",lp_c597_planetbudgets_constant(99,&v)!=LP_OK,1);
 ck("abi const null",lp_c597_planetbudgets_constant(0,nullptr)!=LP_OK,1);
 ck("abi string",lp_c597_planetbudgets_string(1,&s)==LP_OK&&
    std::string(s)=="planet_render_budgets_harness",1);
 for(int k=0;k<4;++k)
  ck("abi decision",lp_c597_planetbudgets_decision(k,&o)==LP_OK&&o==1,1);
 ck("abi decision bad",lp_c597_planetbudgets_decision(9,&o)!=LP_OK,1);
 ck("abi plan",lp_c597_planetbudgets_plan(1,1,1,1,1,1,1,1,1,1,&o)==LP_OK&&o==1,1);
 std::printf("%d/%d planet_render_budgets checks passed\n",ok,ok+bad);
 return bad?1:0;
}
