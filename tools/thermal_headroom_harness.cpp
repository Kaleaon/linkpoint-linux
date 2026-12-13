/* Mirror cycle 509 harness: PR #389 thermal headroom. */
#include "linkpoint_linux/ThermalHeadroom.h"
#include "linkpoint_base.h"
#include <cmath>
#include <cstdio>
#include <cstring>
#include <deque>
#include <limits>
#include <stdexcept>
using namespace linkpoint::thermal;
static int fails = 0;
static void ck(const char* n, bool ok) {
  printf("[%s] %s\n", ok ? "ok" : "FAIL", n);
  if (!ok) fails++;
}
static bool near(float a, float b) { return std::fabs(a - b) < 0.001f; }
struct FakeSession : HintSession {
  std::deque<int64_t> reported, updated; int closes = 0;
  bool failReport=false, failUpdate=false, failClose=false;
  void report(int64_t v) override { if(failReport) throw std::runtime_error("r"); reported.push_back(v); }
  void updateTarget(int64_t v) override { if(failUpdate) throw std::runtime_error("u"); updated.push_back(v); }
  void close() override { closes++; if(failClose) throw std::runtime_error("c"); }
};
int main() {
  const float nan = std::numeric_limits<float>::quiet_NaN();
  const float inf = std::numeric_limits<float>::infinity();
  /* D-C509-1 */
  ck("sanitize null", !sanitizeHeadroom(std::nullopt));
  ck("sanitize nan", !sanitizeHeadroom(nan));
  ck("sanitize inf", !sanitizeHeadroom(inf));
  ck("sanitize neg", !sanitizeHeadroom(-0.5f));
  ck("sanitize zero ok", sanitizeHeadroom(0.0f) == 0.0f);
  ck("sanitize 1.15 ok", near(*sanitizeHeadroom(1.15f), 1.15f));
  ck("sanitize implausible rejected (defect c)", !sanitizeHeadroom(1e30f));
  ck("tier 0.5 normal", tier(false, 0.5f) == Tier::Normal);
  ck("tier 0.749 normal", tier(false, 0.749f) == Tier::Normal);
  ck("tier 0.75 pre exact", tier(false, 0.75f) == Tier::PreThrottle);
  ck("tier 0.89 pre", tier(false, 0.89f) == Tier::PreThrottle);
  ck("tier 0.90 throttled exact", tier(false, 0.90f) == Tier::Throttled);
  ck("tier 1.15 throttled", tier(false, 1.15f) == Tier::Throttled);
  ck("tier nan normal", tier(false, nan) == Tier::Normal);
  ck("tier null normal", tier(false, std::nullopt) == Tier::Normal);
  ck("tier OS overrides cool", tier(true, 0.5f) == Tier::Throttled);
  ck("tier OS overrides nan", tier(true, nan) == Tier::Throttled);
  ck("protection only throttled", protectionActive(Tier::Throttled) &&
     !protectionActive(Tier::PreThrottle) && !protectionActive(Tier::Normal));
  ck("pre flag", preThrottle(Tier::PreThrottle) && !preThrottle(Tier::Normal));
  ck("constrained throttled", powerConstrained(false,false,Tier::Throttled,true,90));
  ck("pre not constrained", !powerConstrained(false,false,Tier::PreThrottle,true,90));
  ck("constrained saver", powerConstrained(true,false,Tier::Normal,true,90));
  ck("constrained os saver", powerConstrained(false,true,Tier::Normal,true,90));
  ck("constrained low batt 20", powerConstrained(false,false,Tier::Normal,false,20));
  ck("batt 21 not constrained", !powerConstrained(false,false,Tier::Normal,false,21));
  ck("batt 0 not low", !powerConstrained(false,false,Tier::Normal,false,0));
  ck("charging low batt ok", !powerConstrained(false,false,Tier::Normal,true,5));
  /* hysteresis defect d */
  ck("hyst pre holds 0.72", tierWithHysteresis(Tier::PreThrottle,false,0.72f)==Tier::PreThrottle);
  ck("hyst pre exits 0.69", tierWithHysteresis(Tier::PreThrottle,false,0.69f)==Tier::Normal);
  ck("hyst throttled holds 0.87", tierWithHysteresis(Tier::Throttled,false,0.87f)==Tier::Throttled);
  ck("hyst throttled exits to pre 0.84", tierWithHysteresis(Tier::Throttled,false,0.84f)==Tier::PreThrottle);
  ck("hyst normal 0.72 stays", tierWithHysteresis(Tier::Normal,false,0.72f)==Tier::Normal);
  ck("hyst OS wins", tierWithHysteresis(Tier::Normal,true,0.1f)==Tier::Throttled);
  /* D-C509-2 poller */
  { int64_t now=0; std::deque<std::optional<float>> vals={0.5f,0.8f,0.95f};
    int seenForecast=0;
    Poller p; p.clockMs=[&]{return now;};
    p.provider=[&](int f){seenForecast=f; auto v=vals.front(); vals.pop_front(); return v;};
    ck("poll first 0.5", near(*p.poll(),0.5f));
    ck("poll forecast 10", seenForecast==10);
    now=9999; ck("poll inside interval cached", near(*p.poll(),0.5f) && p.providerCalls==1);
    now=10000; ck("poll at interval 0.8", near(*p.poll(),0.8f) && p.providerCalls==2);
    now=20000; ck("poll next 0.95", near(*p.poll(),0.95f)); }
  { int64_t now=0; std::optional<float> next=nan; bool throws=false;
    Poller p; p.clockMs=[&]{return now;};
    p.provider=[&](int)->std::optional<float>{ if(throws) throw std::runtime_error("x"); return next; };
    ck("poll nan null", !p.poll());
    now=10000; next=-0.25f; ck("poll neg null", !p.poll());
    now=20000; next=inf; ck("poll inf null", !p.poll());
    now=30000; next=0.8f; ck("poll valid 0.8", near(*p.poll(),0.8f));
    now=40000; next=nan; ck("poll invalid keeps cache", near(*p.poll(),0.8f));
    now=50000; throws=true; ck("poll throw keeps cache", near(*p.poll(),0.8f));
    now=60001; ck("poll stale cache expires (defect a)", !p.poll()); }
  { Poller p; p.supported=false; p.clockMs=[] {return (int64_t)0;};
    p.provider=[](int){ return std::optional<float>(0.85f); };
    ck("poll unsupported null no call", !p.poll() && p.providerCalls==0); }
  { int64_t now=50000; Poller p; p.clockMs=[&]{return now;};
    p.provider=[](int){ return std::optional<float>(0.6f); };
    p.poll(); now=1000; /* clock backwards: due again (defect b) */
    ck("poll clock backwards due", near(*p.poll(),0.6f) && p.providerCalls==2); }
  { Poller p; p.minIntervalMs=-5; p.forecastSeconds=0;
    int seen=0; p.clockMs=[] {return (int64_t)0;};
    p.provider=[&](int f){seen=f; return std::optional<float>(0.5f);};
    p.poll(); p.poll();
    ck("poll bad params defaulted (defect b)", seen==10 && p.providerCalls==1); }
  /* D-C509-3 profile */
  { auto r=resolveProfile(true,0.80f,false,Tier::Normal);
    ck("profile normal", r.enabled && near(r.minScale,0.80f) && near(r.maxScale,1.0f) && r.highQualityUpscaling && !r.capOptionalPostFx); }
  { auto r=resolveProfile(false,0.80f,false,Tier::Normal);
    ck("profile normal respects toggle off", !r.enabled); }
  { auto r=resolveProfile(false,0.80f,false,Tier::PreThrottle);
    ck("profile pre forced on", r.enabled && near(r.minScale,0.80f) && near(r.maxScale,0.90f) && r.highQualityUpscaling && r.capOptionalPostFx); }
  { auto r=resolveProfile(true,0.95f,false,Tier::PreThrottle);
    ck("profile pre min clamped 0.90", near(r.minScale,0.90f)); }
  { auto r=resolveProfile(true,0.80f,false,Tier::Throttled);
    ck("profile throttled", r.enabled && near(r.minScale,0.50f) && near(r.maxScale,0.72f) && !r.highQualityUpscaling && r.capOptionalPostFx); }
  { auto r=resolveProfile(true,0.80f,true,Tier::Normal);
    ck("profile battery saver same protect", near(r.minScale,0.50f) && near(r.maxScale,0.72f) && r.capOptionalPostFx); }
  ck("baseMin nan sanitized (defect j)", near(sanitizeBaseMin(nan),0.80f));
  ck("baseMin clamp low", near(sanitizeBaseMin(-1.0f),0.10f));
  ck("baseMin clamp high", near(sanitizeBaseMin(2.0f),1.0f));
  /* D-C509-4 post-FX */
  ck("cap pre", capOptionalPostFx(Tier::PreThrottle,false));
  ck("cap throttled", capOptionalPostFx(Tier::Throttled,false));
  ck("cap battery unified (defect e)", capOptionalPostFx(Tier::Normal,true));
  ck("no cap normal", !capOptionalPostFx(Tier::Normal,false));
  { auto g=postFxGate(true,true,true,false,false,true);
    ck("gate capped glow/dof off lowbudget", !g.glow && !g.dof && g.lowBudget); }
  { auto g=postFxGate(true,true,true,false,false,false);
    ck("gate uncapped", g.glow && g.dof && !g.lowBudget); }
  { auto g=postFxGate(false,true,false,true,false,false);
    ck("gate needsPost false dof off", !g.glow && !g.dof && g.lowBudget); }
  { TierApplier a; ck("applier same no-op", !a.apply(Tier::Normal));
    ck("applier change dirty", a.apply(Tier::PreThrottle) && a.applied==Tier::PreThrottle);
    ck("applier repeat no-op", !a.apply(Tier::PreThrottle)); }
  /* D-C509-6 fps */
  ck("fps 120->30", near(constrainedTargetFps(120.0f),30.0f));
  ck("fps 60->30", near(constrainedTargetFps(60.0f),30.0f));
  ck("fps 90->30", near(constrainedTargetFps(90.0f),30.0f));
  ck("fps 144->28.8", near(constrainedTargetFps(144.0f),28.8f));
  ck("fps nan default 60->30", near(constrainedTargetFps(nan),30.0f));
  ck("reason thermal priority", std::strcmp(stepDownReason(Tier::Throttled,true),"thermal")==0);
  ck("reason saver", std::strcmp(stepDownReason(Tier::Normal,true),"saver")==0);
  ck("reason low-bat", std::strcmp(stepDownReason(Tier::PreThrottle,false),"low-bat")==0);
  /* D-C509-5 hint */
  ck("target 30fps exact", targetWorkDurationNanos(30.0f)==33333333LL);
  ck("target 120fps exact", targetWorkDurationNanos(120.0f)==8333333LL);
  ck("target 60fps", targetWorkDurationNanos(60.0f)==16666666LL);
  ck("target nan default60", targetWorkDurationNanos(nan)==16666666LL);
  ck("target clamp low 24", targetWorkDurationNanos(1.0f)==41666666LL);
  ck("target clamp high 240", targetWorkDurationNanos(999.0f)==4166666LL);
  ck("sanitize refresh inf", near(sanitizeRefreshHz(inf),60.0f));
  { FakeSession fake; HintController c;
    c.tidProvider=[] {return 42;};
    c.factory=[&](int,int64_t){ return (HintSession*)&fake; };
    c.updateTargetFps(60.0f);
    ck("hint created active", c.isActive() && c.createAttempts==1);
    ck("hint no update on create", fake.updated.empty());
    c.updateTargetFps(60.0f);
    ck("hint same target no update", fake.updated.empty());
    c.reportActual(0); c.reportActual(-100);
    ck("hint nonpositive ignored", fake.reported.empty());
    c.reportActual(9500000); c.reportActual(11200000);
    ck("hint reported exact", fake.reported.size()==2 && fake.reported[0]==9500000);
    c.updateTargetFps(30.0f);
    ck("hint target update 30", fake.updated.size()==1 && fake.updated[0]==33333333LL);
    c.updateTargetFps(120.0f);
    ck("hint target update 120", fake.updated.size()==2 && fake.updated[1]==8333333LL);
    c.close(); c.close();
    ck("hint close idempotent", fake.closes==1 && !c.isActive());
    c.reportActual(5000000); c.updateTargetFps(60.0f);
    ck("hint closed ignores", fake.reported.size()==2 && fake.updated.size()==2); }
  { FakeSession fake; HintController c; c.tidProvider=[] {return 7;};
    c.factory=[&](int,int64_t){ return (HintSession*)&fake; };
    c.reportActual(12000000, 60.0f);
    ck("hint lazy create via report", c.isActive() && fake.reported.size()==1);
    c.reportActual(12000000, 30.0f);
    ck("hint report applies target change (defect g)",
       fake.updated.size()==1 && fake.updated[0]==33333333LL); }
  { HintController c; c.tidProvider=[] {return 7;};
    c.factory=[](int,int64_t)->HintSession*{ return nullptr; };
    c.reportActual(8000000, 60.0f);
    ck("hint null factory inactive", !c.isActive());
    FakeSession fake;
    c.factory=[&](int,int64_t){ return (HintSession*)&fake; };
    c.updateTargetFps(60.0f);
    ck("hint transient failure retries (defect f)", c.isActive() && c.createAttempts==2); }
  { HintController c; c.supported=false; c.tidProvider=[] {return 7;};
    c.factory=[](int,int64_t)->HintSession*{ throw std::runtime_error("x"); };
    c.updateTargetFps(60.0f); c.reportActual(8000000,60.0f); c.close();
    ck("hint unsupported no-op", !c.isActive() && c.createAttempts==0); }
  { FakeSession fake; fake.failReport=true; fake.failUpdate=true; fake.failClose=true;
    HintController c; c.tidProvider=[] {return 7;};
    c.factory=[&](int,int64_t){ return (HintSession*)&fake; };
    c.updateTargetFps(60.0f); c.reportActual(8000000);
    c.updateTargetFps(30.0f);
    ck("hint throwing session swallowed", c.isActive() && fake.updated.empty());
    fake.failUpdate=false; c.updateTargetFps(30.0f);
    ck("hint failed update retried", fake.updated.size()==1);
    c.close(); ck("hint throwing close swallowed", fake.closes==1); }
  { HintController c; c.tidProvider=[] {return 0;};
    c.factory=[](int,int64_t)->HintSession*{ return nullptr; };
    c.updateTargetFps(60.0f);
    ck("hint bad tid no session", !c.isActive() && c.createAttempts==1); }
  /* plan + ABI */
  ck("plan ok", planOk(true,true,true,true,true,true,true,true,true,true));
  ck("plan needs provider", !planOk(true,true,true,true,true,false,true,true,true,true));
  { int64_t v=0;
    ck("abi constant pr", lp_c509_thermal_constant(0,&v)==LP_OK && v==389);
    ck("abi constant fallthrough", lp_c509_thermal_constant(1,&v)==LP_OK && v==316);
    ck("abi constant oob", lp_c509_thermal_constant(99,&v)!=LP_OK);
    const char* s=nullptr;
    ck("abi string header", lp_c509_thermal_string(0,&s)==LP_OK &&
       std::strstr(s,"ThermalHeadroom.h")!=nullptr);
    int32_t out=-1;
    ck("abi decision pre", lp_c509_thermal_decision(750,0,0,0,&out)==LP_OK && out==1);
    ck("abi decision throttled", lp_c509_thermal_decision(900,0,0,0,&out)==LP_OK && out==2);
    ck("abi decision os", lp_c509_thermal_decision(100,1,0,0,&out)==LP_OK && out==2);
    ck("abi decision normal", lp_c509_thermal_decision(500,0,0,0,&out)==LP_OK && out==0);
    ck("abi plan", lp_c509_thermal_plan(1,1,1,1,1,1,1,1,1,1,&out)==LP_OK && out==1);
    ck("abi plan incomplete", lp_c509_thermal_plan(1,1,1,1,1,0,1,1,1,1,&out)==LP_OK && out==0); }
  printf(fails ? "FAILURES %d\n" : "ALL OK\n", fails);
  return fails ? 1 : 0;
}
