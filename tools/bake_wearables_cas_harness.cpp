/* Mirror cycle 536 harness: PR #382 bake/wearables CAS. */
#include "linkpoint_linux/BakeWearablesCas.h"
#include "linkpoint_base.h"
#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <set>
#include <thread>
using namespace linkpoint::bakecas;
static int fails=0;
static void ck(const char*n,bool ok){
  printf("[%s] %s\n",ok?"ok":"FAIL",n);if(!ok)fails++;}
int main(){
  ck("pr 382",kPr==382&&kCycle==536);
  ck("pr shape",kPrFiles==7&&kPrAdditions==584&&kPrDeletions==71);
  ck("slice files",kSliceProdFiles==2&&kSliceTestFiles==1);
  ck("merge sha",std::strcmp(kMergeSha,
    "fea8865c9b9f31272fa3ee10196a6c05cac631ca")==0);
  ck("plan ok",planOk(1,1,1,1,1,1,1,1,1,1)&&
               !planOk(1,1,1,1,1,1,1,1,1,0));
  ck("test timing pins",kTestDebounceMs==80&&kTestWaitMs==180);
  ck("index bounds",validBakedIndex(0)&&validBakedIndex(10)&&
                    !validBakedIndex(-1)&&!validBakedIndex(11));
  ck("messages",std::strcmp(kSucceededMessage,
       "Appearance synced to grid")==0&&
     std::strcmp(kFailedFallback,"Appearance bake failed.")==0);
  ck("syncing notice",std::strstr(kSyncingNotice,
       "Syncing current wearables")!=nullptr);
  /* coordinator: Android test vector exactly */
  {BakeCoordinator c;c.configureRegion(false);
   ck("ssa off",!c.ssaEnabled());
   auto s=c.scheduleDebounced(false,{});
   ck("debounced no dispatch",!s.dispatch&&c.hasPending());
   auto d=c.requestSync(false,true,{0});
   ck("immediate dispatches",d.dispatch);
   ck("immediate cancelled debounced",d.cancelledDebounced);
   ck("immediate not rebake",!d.isRebake);
   ck("immediate indices {0}",d.indices==std::set<int>{0});
   ck("pending cleared",!c.hasPending()&&
      c.pendingIndices().empty()&&!c.pendingRebake());
   auto f=c.fireDebounced();
   ck("superseded debounce never fires",!f.dispatch);}
  /* merge semantics */
  {BakeCoordinator c;
   c.scheduleDebounced(true,{1,2});
   c.scheduleDebounced(false,{2,3});
   ck("pending rebake OR",c.pendingRebake());
   ck("pending union",c.pendingIndices()==std::set<int>({1,2,3}));
   auto d=c.requestSync(false,true,{3,4});
   ck("effective rebake from pending",d.isRebake);
   ck("combined union",d.indices==std::set<int>({1,2,3,4}));}
  {BakeCoordinator c;
   auto d=c.requestSync(true,true,{5});
   ck("immediate no pending",d.dispatch&&!d.cancelledDebounced);
   ck("immediate rebake passthrough",d.isRebake&&
      d.indices==std::set<int>{5});}
  {BakeCoordinator c;
   c.scheduleDebounced(false,{1});
   auto d=c.requestSync(false,false,{2});
   ck("non-immediate schedules",!d.dispatch&&c.hasPending());
   auto f=c.fireDebounced();
   ck("debounce fire dispatch",f.dispatch&&
      f.indices==std::set<int>({1,2}));
   ck("debounce fire once",!c.fireDebounced().dispatch);}
  {BakeCoordinator c;c.configureRegion(true);
   ck("ssa on",c.ssaEnabled());
   auto d=c.requestSync(false,true,{0});
   ck("ssa immediate takes schedule path",!d.dispatch&&
      c.hasPending());
   auto f=c.fireDebounced();
   ck("ssa scheduled fires",f.dispatch&&f.indices==std::set<int>{0});}
  {BakeCoordinator c;
   auto s=c.scheduleDebounced(false,{-1,0,10,11,99});
   ck("invalid dropped counted",s.droppedInvalid==3);
   ck("valid kept",c.pendingIndices()==std::set<int>({0,10}));
   auto d=c.requestSync(false,true,{-5,7,42});
   ck("immediate invalid dropped",d.droppedInvalid==2);
   ck("immediate merged valid",d.indices==std::set<int>({0,7,10}));}
  {BakeCoordinator c;c.scheduleDebounced(true,{1});
   c.onDisconnected();
   ck("disconnect drops pending",!c.hasPending()&&
      !c.fireDebounced().dispatch);}
  {BakeCoordinator c;
   ck("empty fire no dispatch",!c.fireDebounced().dispatch);}
  /* serializer: happy / failure / cancellation */
  {LegacyBakeSerializer s;
   ck("idle initially",s.state().kind==SyncKind::Idle&&
      !s.state().isActive());
   auto g=s.beginRequest();
   ck("gen current",s.isCurrent(g)&&g==1);
   bool sawBaking=false;
   auto r=s.run(g,[&]{sawBaking=
     s.state().kind==SyncKind::Baking;});
   ck("ran",r.ran&&r.published);
   ck("baking during run",sawBaking);
   ck("succeeded published",s.state().kind==SyncKind::Succeeded&&
      s.state().message==kSucceededMessage&&!s.state().retryable);}
  {LegacyBakeSerializer s;auto g=s.beginRequest();
   auto r=s.run(g,[]{throw std::runtime_error("grid said no");});
   ck("failed published",r.ran&&r.published&&
      s.state().kind==SyncKind::Failed);
   ck("failed message",s.state().message=="grid said no");
   ck("failed retryable",s.state().retryable);}
  {LegacyBakeSerializer s;auto g=s.beginRequest();
   auto r=s.run(g,[]{throw std::runtime_error("   ");});
   ck("blank error fallback",r.state.message==kFailedFallback);}
  {LegacyBakeSerializer s;auto g=s.beginRequest();
   bool rethrown=false;
   try{s.run(g,[]{throw BakeCancelled{};});}
   catch(const BakeCancelled&){rethrown=true;}
   ck("cancellation rethrown",rethrown);
   ck("cancellation not failed",s.state().kind==SyncKind::Idle);}
  {LegacyBakeSerializer s;auto g1=s.beginRequest();
   auto g2=s.beginRequest();
   ck("supersede gen",!s.isCurrent(g1)&&s.isCurrent(g2));
   bool ran=false;
   auto r=s.run(g1,[&]{ran=true;});
   ck("stale queued never runs",!ran&&!r.ran&&!r.published);
   ck("stale cancelled state",r.state.kind==SyncKind::Cancelled);
   ck("stale no baking published",s.state().kind==SyncKind::Idle);}
  {LegacyBakeSerializer s;auto g=s.beginRequest();
   auto r=s.run(g,[&]{s.beginRequest();});
   ck("superseded mid-run ran",r.ran);
   ck("superseded mid-run unpublished",!r.published&&
      s.state().kind==SyncKind::Baking);}
  {LegacyBakeSerializer s;auto g=s.beginRequest();
   s.reset();
   ck("reset invalidates",!s.isCurrent(g)&&
      s.state().kind==SyncKind::Idle);}
  /* serializer: real mutex exclusion + queued supersede */
  {LegacyBakeSerializer s;
   std::atomic<int> inside{0},maxInside{0};
   std::atomic<bool> release{false};
   auto g1=s.beginRequest();
   std::thread t1([&]{s.run(g1,[&]{
     int n=++inside;int m=maxInside.load();
     while(n>m&&!maxInside.compare_exchange_weak(m,n)){}
     while(!release.load())
       std::this_thread::sleep_for(std::chrono::milliseconds(1));
     --inside;});});
   while(inside.load()==0)
     std::this_thread::sleep_for(std::chrono::milliseconds(1));
   auto g2=s.beginRequest();
   std::atomic<bool> t2ran{false};
   std::thread t2([&]{auto r=s.run(g2,[&]{t2ran=true;});
     (void)r;});
   std::this_thread::sleep_for(std::chrono::milliseconds(20));
   auto g3=s.beginRequest(); /* supersedes queued g2 */
   std::atomic<bool> t3ran{false};
   std::thread t3([&]{s.run(g3,[&]{
     int n=++inside;int m=maxInside.load();
     while(n>m&&!maxInside.compare_exchange_weak(m,n)){}
     t3ran=true;--inside;});});
   release=true;t1.join();t2.join();t3.join();
   ck("mutex max one inside",maxInside.load()==1);
   ck("queued superseded skipped",!t2ran.load());
   ck("latest queued ran",t3ran.load());
   ck("latest published success",
      s.state().kind==SyncKind::Succeeded);}
  /* outfit CAS gate */
  {OutfitWearablesGate g;
   ck("unsynced initially",!g.synced()&&!g.requestSent());
   auto d=g.decide(OutfitPath::WearItem,true);
   ck("wear blocked",d.blockedSyncing);
   ck("wear notice",d.noticeError&&
      std::strcmp(d.noticeKey,kSyncingNoticeKey)==0);
   ck("wear CAS winner sends",d.sendWearablesRequest&&
      g.requestSent());
   auto d2=g.decide(OutfitPath::WearItem,true);
   ck("wear second blocked no resend",d2.blockedSyncing&&
      !d2.sendWearablesRequest);
   auto d3=g.decide(OutfitPath::WearOutfitFolder,true);
   ck("folder blocked no notice",d3.blockedSyncing&&
      !d3.noticeError);
   ck("folder no resend shared latch",!d3.sendWearablesRequest);}
  {OutfitWearablesGate g;
   auto d=g.decide(OutfitPath::WearOutfitFolder,false);
   ck("folder no wearables not blocked",!d.blockedSyncing&&
      !d.sendWearablesRequest&&!g.requestSent());
   auto d2=g.decide(OutfitPath::WearOutfitFolder,true);
   ck("folder with wearables sends",d2.blockedSyncing&&
      d2.sendWearablesRequest);}
  {OutfitWearablesGate g;
   g.decide(OutfitPath::WearItem,true);
   g.markSynced();
   ck("synced re-arms latch",g.synced()&&!g.requestSent());
   auto d=g.decide(OutfitPath::WearItem,true);
   ck("synced not blocked",!d.blockedSyncing&&
      !d.sendWearablesRequest);
   g.onDisconnected();
   ck("disconnect resets",!g.synced()&&!g.requestSent());
   auto d2=g.decide(OutfitPath::WearItem,true);
   ck("after reset CAS sends again",d2.sendWearablesRequest);}
  {OutfitWearablesGate g;std::atomic<int> sends{0};
   std::thread ts[8];
   for(auto&t:ts)t=std::thread([&]{
     if(g.decide(OutfitPath::WearItem,true).sendWearablesRequest)
       sends++;});
   for(auto&t:ts)t.join();
   ck("concurrent CAS exactly one send",sends.load()==1);}
  /* translation pins */
  ck("qt timer single shot",kDebounceTimerSingleShot);
  ck("immediate stops timer",kImmediateStopsTimerFirst);
  ck("queued signal status",kStatusViaQueuedSignal);
  ck("atspi live region",kAtSpiLiveRegion);
  ck("no xdg persistence",!kPersistsToXdg);
  /* C ABI */
  {int64_t v=0;const char*str=nullptr;int32_t out=-1;
   ck("abi const pr",lp_c536_bakecas_constant(0,&v)==LP_OK&&v==382);
   ck("abi const cycle",lp_c536_bakecas_constant(5,&v)==LP_OK&&
      v==536);
   ck("abi const range",lp_c536_bakecas_constant(99,&v)!=LP_OK);
   ck("abi const null",lp_c536_bakecas_constant(0,nullptr)!=LP_OK);
   ck("abi string header",lp_c536_bakecas_string(0,&str)==LP_OK&&
      std::strstr(str,"BakeWearablesCas.h")!=nullptr);
   ck("abi string harness",lp_c536_bakecas_string(1,&str)==LP_OK&&
      std::strcmp(str,"bake_wearables_cas_harness")==0);
   ck("abi decision immediate",lp_c536_bakecas_decision(1,&out)==
      LP_OK&&out==1);
   ck("abi decision debounce",lp_c536_bakecas_decision(0,&out)==
      LP_OK&&out==0);
   ck("abi decision range",lp_c536_bakecas_decision(9,&out)!=LP_OK);
   ck("abi plan",lp_c536_bakecas_plan(1,1,1,1,1,1,1,1,1,1,&out)==
      LP_OK&&out==1);
   ck("abi plan false",lp_c536_bakecas_plan(1,1,1,1,1,1,1,1,1,0,
      &out)==LP_OK&&out==0);}
  printf("%s bake_wearables_cas_harness\n",fails?"FAIL":"PASS");
  return fails?1:0;
}
