#include "linkpoint_linux/EffectsBudgets.h"
#include "linkpoint_base.h"
#include <cmath>
#include <cstdio>
#include <limits>
#include <string>
static int ok=0,bad=0;
static void ck(const char*n,long long got,long long want){
 if(got==want){++ok;std::printf("[ok] %s\n",n);}
 else{++bad;std::printf("[FAIL] %s got %lld want %lld\n",n,got,want);}}
static void cks(const char*n,const std::string&got,
    const std::string&want){ck(n,got==want?1:0,1);}
int main(){
 using namespace linkpoint::effectsbudgets;
 ck("pr",kPr,765);ck("cycle",kCycle,598);
 ck("files",kChangedFiles,13);ck("additions",kAdditions,725);
 ck("deletions",kDeletions,34);ck("decisions",kDecisions,8);
 ck("surfaces",kSurfaces,4);
 /* D1 preset table exact */
 const int want[7][4]={{6,2,256,256},{10,4,512,384},{16,6,1024,640},
  {20,7,1280,768},{24,8,1536,1024},{24,8,1536,1024},{24,8,1536,1024}};
 for(int i=0;i<7;++i){auto c=presetCaps(i);
  ck("preset filament",c.filamentLights,want[i][0]);
  ck("preset gl",c.glLights,want[i][1]);
  ck("preset particles",c.particles,want[i][2]);
  ck("preset weather",c.weatherDrops,want[i][3]);}
 ck("preset monotonic",presetMonotonic(),1);
 ck("preset clamp low",presetCaps(-3).filamentLights,6);
 ck("preset clamp high",presetCaps(99).filamentLights,24);
 /* D2 tier table + base = min(preset,tier) every tier */
 ck("tier constrained filament",tierCaps(DeviceTier::Constrained).filamentLights,6);
 ck("tier standard gl",tierCaps(DeviceTier::Standard).glLights,6);
 ck("tier highend particles",tierCaps(DeviceTier::HighEnd).particles,1536);
 ck("tier highend weather",tierCaps(DeviceTier::HighEnd).weatherDrops,1024);
 auto b1=baseCaps(6,DeviceTier::Constrained);
 ck("ultra constrained filament 6",b1.filamentLights,6);
 ck("ultra constrained weather 256",b1.weatherDrops,256);
 auto b2=baseCaps(6,DeviceTier::Standard);
 ck("ultra standard filament 16 (tier ceiling live)",b2.filamentLights,16);
 ck("ultra standard particles 1024",b2.particles,1024);
 auto b3=baseCaps(0,DeviceTier::HighEnd);
 ck("low highend filament 6",b3.filamentLights,6);
 auto b4=baseCaps(6,DeviceTier::HighEnd);
 ck("ultra highend full 24",b4.filamentLights,24);
 /* D3 governor scales */
 auto gf=governorFor(GovernorTier::Full);
 ck("gov full light 1000",gf.localLightScalePermille,1000);
 ck("gov full weather 1000",gf.weatherDropScalePermille,1000);
 ck("gov full shelter 1000",gf.shelterIntervalScalePermille,1000);
 ck("gov full prefetch",gf.allowProjectorPrefetch,1);
 auto gb=governorFor(GovernorTier::Balanced);
 ck("gov balanced light 500",gb.localLightScalePermille,500);
 ck("gov balanced weather 500",gb.weatherDropScalePermille,500);
 ck("gov balanced shelter 2000",gb.shelterIntervalScalePermille,2000);
 ck("gov balanced prefetch",gb.allowProjectorPrefetch,1);
 auto gc=governorFor(GovernorTier::Conserve);
 ck("gov conserve light 250",gc.localLightScalePermille,250);
 ck("gov conserve weather 0",gc.weatherDropScalePermille,0);
 ck("gov conserve shelter 4000",gc.shelterIntervalScalePermille,4000);
 ck("gov conserve no prefetch",gc.allowProjectorPrefetch,0);
 /* D4 resolver: LOW/standard frame-one caps, range 64 */
 Input low;low.presetLevel=0;low.deviceTier=DeviceTier::Standard;
 low.drawDistanceMeters=64;
 auto rl=resolve(low);
 ck("low filament 6",rl.maxFilamentLocalLights,6);
 ck("low gl 2",rl.maxGlLocalLights,2);
 ck("low range 64",llround(rl.maxLightRangeMeters),64);
 ck("low particles 256",rl.maxParticles,256);
 ck("low weather 256",rl.maxWeatherDrops,256);
 ck("low weather allowed",rl.allowWeather,1);
 ck("low shelter query",rl.allowWeatherShelterQuery,1);
 ck("low shelter interval",rl.weatherShelterCheckIntervalNs,350000000LL);
 ck("low prefetch",rl.allowProjectorPrefetch,1);
 ck("low not sanitized",rl.inputSanitized,0);
 /* ULTRA/highend full fidelity */
 Input ultra;ultra.presetLevel=6;ultra.deviceTier=DeviceTier::HighEnd;
 ultra.drawDistanceMeters=512;
 auto ru=resolve(ultra);
 ck("ultra filament 24",ru.maxFilamentLocalLights,24);
 ck("ultra gl 8",ru.maxGlLocalLights,8);
 ck("ultra particles 1536",ru.maxParticles,1536);
 ck("ultra weather 1024",ru.maxWeatherDrops,1024);
 ck("ultra range far-clip 256",llround(ru.maxLightRangeMeters),256);
 /* balanced halves lights/weather, shelter x2 */
 Input bal=ultra;bal.governor=governorFor(GovernorTier::Balanced);
 auto rb=resolve(bal);
 ck("balanced filament 12",rb.maxFilamentLocalLights,12);
 ck("balanced gl 4",rb.maxGlLocalLights,4);
 ck("balanced weather 512",rb.maxWeatherDrops,512);
 ck("balanced shelter 700ms",rb.weatherShelterCheckIntervalNs,700000000LL);
 ck("balanced prefetch kept",rb.allowProjectorPrefetch,1);
 /* conserve quarters lights, weather off, shelter x4 */
 Input con=ultra;con.governor=governorFor(GovernorTier::Conserve);
 auto rc=resolve(con);
 ck("conserve filament 6",rc.maxFilamentLocalLights,6);
 ck("conserve gl 2",rc.maxGlLocalLights,2);
 ck("conserve weather 0",rc.maxWeatherDrops,0);
 ck("conserve weather off",rc.allowWeather,0);
 ck("conserve shelter query off",rc.allowWeatherShelterQuery,0);
 ck("conserve shelter 1.4s",rc.weatherShelterCheckIntervalNs,1400000000LL);
 ck("conserve no prefetch",rc.allowProjectorPrefetch,0);
 /* hard throttle: battery + throttling, elevated is not hard */
 Input bat=ultra;bat.batterySaver=true;
 auto rbat=resolve(bat);
 ck("battery hard",rbat.hardThrottle,1);
 ck("battery filament 6",rbat.maxFilamentLocalLights,6);
 ck("battery weather 0",rbat.maxWeatherDrops,0);
 ck("battery particles cap 384",rbat.maxParticles,384);
 ck("battery divisor 3",rbat.particleStepDivisor,3);
 ck("battery shelter 1.4s",rbat.weatherShelterCheckIntervalNs,1400000000LL);
 ck("battery no prefetch",rbat.allowProjectorPrefetch,0);
 Input thr=ultra;thr.thermal=Thermal::Throttling;
 ck("throttling hard",resolve(thr).hardThrottle,1);
 ck("throttling weather 0",resolve(thr).maxWeatherDrops,0);
 Input ele=ultra;ele.thermal=Thermal::Elevated;
 ck("elevated not hard",resolve(ele).hardThrottle,0);
 ck("elevated weather full",resolve(ele).maxWeatherDrops,1024);
 /* governor particle cap/divisor inputs honoured, floored */
 Input gp=ultra;gp.governor.maxParticles=500;gp.governor.particleStepDivisor=2;
 ck("gov particles 500",resolve(gp).maxParticles,500);
 ck("gov divisor 2",resolve(gp).particleStepDivisor,2);
 Input gn=ultra;gn.governor.maxParticles=-5;gn.governor.particleStepDivisor=0;
 auto rgn=resolve(gn);
 ck("negative gov particles 0",rgn.maxParticles,0);
 ck("zero divisor floored 1",rgn.particleStepDivisor,1);
 ck("negative inputs sanitized",rgn.inputSanitized,1);
 /* rounding half up + min-1 on positive scale, zero scale = 0 */
 ck("scaled 10*500",scaledCount(10,500),5);
 ck("scaled 7*500 half up",scaledCount(7,500),4);
 ck("scaled zero base",scaledCount(0,1000),0);
 ck("scaled zero scale",scaledCount(24,0),0);
 Input tiny;tiny.presetLevel=0;tiny.governor.localLightScalePermille=10;
 ck("tiny positive scale min 1",resolve(tiny).maxFilamentLocalLights,1);
 Input zero;zero.governor.localLightScalePermille=0;
 ck("zero scale zero lights",resolve(zero).maxFilamentLocalLights,0);
 ck("zero scale zero gl",resolve(zero).maxGlLocalLights,0);
 /* scale clamps */
 Input over=ultra;over.governor.localLightScalePermille=5000;
 auto rov=resolve(over);
 ck("over scale clamped 24",rov.maxFilamentLocalLights,24);
 ck("over scale sanitized",rov.inputSanitized,1);
 /* D5 range: draw scale, far clip floor, NaN/inf sanitized */
 Input ds=ultra;ds.drawDistanceMeters=200;
 ds.governor.drawDistanceScalePermille=500;
 ck("range draw-scaled 100",llround(resolve(ds).maxLightRangeMeters),100);
 Input fc=ultra;fc.lightFarClipMeters=0.2;
 ck("range far-clip floor 1",llround(resolve(fc).maxLightRangeMeters),1);
 Input nan=ultra;
 nan.drawDistanceMeters=std::numeric_limits<double>::quiet_NaN();
 auto rnan=resolve(nan);
 ck("nan draw range 0",llround(rnan.maxLightRangeMeters),0);
 ck("nan draw sanitized",rnan.inputSanitized,1);
 Input inf=ultra;
 inf.lightFarClipMeters=std::numeric_limits<double>::infinity();
 ck("inf far clip default 256",llround(resolve(inf).maxLightRangeMeters),256);
 /* shelter saturation */
 Input big;big.baseShelterIntervalNs=
  std::numeric_limits<int64_t>::max()/2;
 big.governor=governorFor(GovernorTier::Conserve);
 ck("shelter saturates",resolve(big).weatherShelterCheckIntervalNs,
    std::numeric_limits<int64_t>::max());
 Input neg;neg.baseShelterIntervalNs=-100;
 ck("shelter base floored",resolve(neg).weatherShelterCheckIntervalNs,1);
 /* monotonic across governor for all preset x tier */
 int mono=0;
 for(int p=0;p<7;++p)for(auto t:{DeviceTier::Constrained,
   DeviceTier::Standard,DeviceTier::HighEnd})
  if(monotonicAcrossGovernor(p,t,256))++mono;
 ck("monotonic 21 combos",mono,21);
 /* determinism */
 ck("deterministic",resolve(ultra).maxParticles==resolve(ultra).maxParticles,1);
 /* D6 weather draw state */
 ck("active drops clamp",resolveActiveDropCount(2000,1024),1024);
 ck("active drops negative",resolveActiveDropCount(-1,1024),0);
 ck("active drops neg capacity",resolveActiveDropCount(10,-5),0);
 WeatherDrawState w;
 ck("weather full indices",w.update(1024,true),6144);
 ck("weather no geometry set at capacity",w.geometrySets,0);
 ck("weather scaled indices",w.update(256,true),1536);
 ck("weather geometry set once",w.geometrySets,1);
 ck("weather same count no set",w.update(256,true),1536);
 ck("weather still one set",w.geometrySets,1);
 ck("weather zero skips",w.update(0,true),-1);
 ck("weather failed set skips",w.update(512,false),-1);
 ck("weather applied unchanged on fail",w.appliedDropCount,256);
 ck("weather retry succeeds",w.update(512,true),3072);
 ck("weather no reallocations",w.reallocations,0);
 w.destroy();
 ck("weather destroyed skips",w.update(512,true),-1);
 ck("weather destroy resets applied",w.appliedDropCount,1024);
 w.recreate();
 ck("weather recreate draws",w.update(1024,true),6144);
 /* D7 frame cache: one resolve per generation */
 FrameBudgetCache cache;
 cache.forFrame(7,ultra);cache.forFrame(7,low);cache.forFrame(7,con);
 ck("cache one resolve",cache.resolveCount,1);
 ck("cache shared snapshot",cache.resolved.maxFilamentLocalLights,24);
 cache.forFrame(8,low);
 ck("cache new generation resolves",cache.resolveCount,2);
 ck("cache new snapshot",cache.resolved.maxFilamentLocalLights,6);
 /* D8 status keys / defects / ABI */
 cks("status full",statusKey(ru),"effects.budget.full");
 cks("status hard throttle",statusKey(rbat),"effects.budget.hard_throttle");
 cks("status weather off",statusKey(rc),"effects.budget.weather_off");
 cks("atspi name",kAtSpiName,"effects_budget_status");
 cks("xdg key",kXdgPresetKey,"graphics/preset_level");
 ck("u66 pending",kQtWiringPendingU66,1);
 ck("defects not copied",defectsNotCopied(),1);
 ck("plan ok",planOk(1,1,1,1,1,1,1,1,1,1),1);
 ck("plan rejects gap",planOk(1,1,1,1,1,1,1,1,1,0),0);
 int64_t v=0;const char*s=nullptr;int32_t o=0;
 ck("abi const pr",lp_c598_effectsbudgets_constant(0,&v)==LP_OK&&v==765,1);
 ck("abi const cycle",lp_c598_effectsbudgets_constant(1,&v)==LP_OK&&v==598,1);
 ck("abi const bad",lp_c598_effectsbudgets_constant(99,&v)!=LP_OK,1);
 ck("abi const null",lp_c598_effectsbudgets_constant(0,nullptr)!=LP_OK,1);
 ck("abi string",lp_c598_effectsbudgets_string(1,&s)==LP_OK&&
    std::string(s)=="effects_budgets_harness",1);
 for(int k=0;k<4;++k)
  ck("abi decision",lp_c598_effectsbudgets_decision(k,&o)==LP_OK&&o==1,1);
 ck("abi decision bad",lp_c598_effectsbudgets_decision(9,&o)!=LP_OK,1);
 ck("abi plan",lp_c598_effectsbudgets_plan(1,1,1,1,1,1,1,1,1,1,&o)==LP_OK&&o==1,1);
 std::printf("%d/%d effects_budgets checks passed\n",ok,ok+bad);
 return bad?1:0;
}
