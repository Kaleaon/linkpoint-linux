/* inventory_fetch_fallback_harness — cycle 495
 * PR #159 AIS->UDP fallback + breaker. */
#include "linkpoint_base.h"
#include "linkpoint_linux/InventoryFetchFallback.h"
#include <cstdio>
#include <string>
#include <vector>
using namespace linkpoint::invfallback;
static int checks=0,failures=0;
static void ck(const char*n,long long got,long long want){
  checks++;if(got!=want){failures++;
    std::printf("[FAIL] %s got %lld want %lld\n",n,got,want);}
  else std::printf("[ok] %s\n",n);}
static void cks(const char*n,const std::string&got,
                const char*want){ck(n,got==want?1:0,1);}
int main(){
  ck("defects",kDefectCount,5);
  ck("threshold",kBreakerThreshold,3);
  ck("cooldown",kBreakerCooldownMs,60000);
  ck("inflight ttl",kInFlightTtlMs,30000);
  ck("cache ttl",kCacheTtlMs,30000);
  ck("max per msg",kMaxFoldersPerMessage,255);
  cks("udp msg",kUdpMessage,"FetchInventoryDescendents");
  cks("ais cap",kAisCap,"FetchInventoryDescendents2");
  /* request identity: owner/sort pass-through */
  Request r{"folder1","owner1",7,true};
  ck("valid",validRequest(r)?1:0,1);
  ck("empty folder invalid",
     validRequest(Request{"","o",0,false})?1:0,0);
  ck("empty owner invalid",
     validRequest(Request{"f","",0,false})?1:0,0);
  cks("key",requestKey(r),"owner1|folder1|7|1");
  Request otherOwner=r;otherOwner.ownerId="owner2";
  ck("owner changes key",
     requestKey(otherOwner)!=requestKey(r)?1:0,1);
  Request otherSort=r;otherSort.sortFlags=8;
  ck("sort changes key",
     requestKey(otherSort)!=requestKey(r)?1:0,1);
  Request otherRec=r;otherRec.recursive=false;
  ck("recursive changes key",
     requestKey(otherRec)!=requestKey(r)?1:0,1);
  /* fallback decision */
  ck("success no fallback",
     shouldFallback(AisOutcome::Success)?1:0,0);
  ck("cap missing fallback",
     shouldFallback(AisOutcome::CapMissing)?1:0,1);
  ck("http fallback",
     shouldFallback(AisOutcome::HttpError)?1:0,1);
  ck("timeout fallback",
     shouldFallback(AisOutcome::Timeout)?1:0,1);
  ck("malformed fallback",
     shouldFallback(AisOutcome::Malformed)?1:0,1);
  ck("not attempted no fallback",
     shouldFallback(AisOutcome::NotAttempted)?1:0,0);
  ck("cap missing not breaker failure",
     countsTowardBreaker(AisOutcome::CapMissing)?1:0,0);
  ck("success not breaker failure",
     countsTowardBreaker(AisOutcome::Success)?1:0,0);
  ck("http counts",
     countsTowardBreaker(AisOutcome::HttpError)?1:0,1);
  ck("timeout counts",
     countsTowardBreaker(AisOutcome::Timeout)?1:0,1);
  ck("malformed counts",
     countsTowardBreaker(AisOutcome::Malformed)?1:0,1);
  /* breaker: threshold, cooldown, half-open */
  Breaker b;
  ck("closed initially",(int)b.stateAt(0),0);
  ck("closed routes ais",(int)b.route(0),0);
  b.onAisOutcome(AisOutcome::HttpError,0);
  ck("1 failure",b.consecutiveFailures(),1);
  ck("still closed",(int)b.stateAt(0),0);
  b.onAisOutcome(AisOutcome::Timeout,1000);
  ck("2 failures",b.consecutiveFailures(),2);
  ck("still closed 2",(int)b.stateAt(1000),0);
  b.onAisOutcome(AisOutcome::Malformed,2000);
  ck("3 failures",b.consecutiveFailures(),3);
  ck("open at threshold",(int)b.stateAt(2000),1);
  ck("open routes udp",(int)b.route(2000),1);
  ck("open before cooldown end",
     (int)b.stateAt(2000+kBreakerCooldownMs-1),1);
  ck("half-open at cooldown",
     (int)b.stateAt(2000+kBreakerCooldownMs),2);
  int64_t t=2000+kBreakerCooldownMs;
  ck("half-open admits probe",(int)b.route(t),2);
  ck("second concurrent goes udp",(int)b.route(t),1);
  b.onAisOutcome(AisOutcome::Success,t+10);
  ck("probe success closes",(int)b.stateAt(t+10),0);
  ck("failures reset",b.consecutiveFailures(),0);
  ck("closed routes ais again",(int)b.route(t+10),0);
  /* probe failure re-opens with fresh cooldown */
  Breaker b2;
  for(int i=0;i<3;i++)
    b2.onAisOutcome(AisOutcome::HttpError,i);
  ck("b2 open",(int)b2.stateAt(2),1);
  int64_t t2=2+kBreakerCooldownMs;
  ck("b2 probe",(int)b2.route(t2),2);
  b2.onAisOutcome(AisOutcome::Timeout,t2+5);
  ck("probe failure reopens",(int)b2.stateAt(t2+5),1);
  ck("fresh cooldown not half-open early",
     (int)b2.stateAt(t2+5+kBreakerCooldownMs-1),1);
  ck("half-open after fresh cooldown",
     (int)b2.stateAt(t2+5+kBreakerCooldownMs),2);
  /* success mid-streak resets; cap-missing neutral */
  Breaker b3;
  b3.onAisOutcome(AisOutcome::HttpError,0);
  b3.onAisOutcome(AisOutcome::HttpError,1);
  b3.onAisOutcome(AisOutcome::CapMissing,2);
  ck("cap missing keeps streak",b3.consecutiveFailures(),2);
  ck("cap missing keeps closed",(int)b3.stateAt(2),0);
  b3.onAisOutcome(AisOutcome::Success,3);
  ck("success resets streak",b3.consecutiveFailures(),0);
  /* dedupe + TTL + cache */
  FetchTracker tr;
  ck("begin started",(int)tr.begin(r,0),0);
  ck("duplicate in flight",(int)tr.begin(r,100),1);
  ck("other owner not duplicate",
     (int)tr.begin(otherOwner,100),0);
  ck("other sort not duplicate",
     (int)tr.begin(otherSort,100),0);
  ck("invalid rejected",
     (int)tr.begin(Request{"","o",0,false},100),3);
  ck("generation 1",tr.generation(r),1);
  ck("stale in-flight reissued after ttl",
     (int)tr.begin(r,kInFlightTtlMs),0);
  ck("generation bumped",tr.generation(r),2);
  /* idempotent replay guard */
  ck("stale generation ignored",
     tr.applyResult(r,1,kInFlightTtlMs+1)?1:0,0);
  ck("current generation applies",
     tr.applyResult(r,2,kInFlightTtlMs+1)?1:0,1);
  ck("replay same token ignored",
     tr.applyResult(r,2,kInFlightTtlMs+2)?1:0,0);
  ck("cache served within ttl",
     (int)tr.begin(r,kInFlightTtlMs+100),2);
  ck("cache expired refetches",
     (int)tr.begin(r,kInFlightTtlMs+1+kCacheTtlMs),0);
  ck("generation 3",tr.generation(r),3);
  tr.abandon(r);
  ck("abandon allows restart",
     (int)tr.begin(r,kInFlightTtlMs+1+kCacheTtlMs+1),0);
  /* batching: no silent truncation */
  ck("batches 0",batchCount(0),0);
  ck("batches negative",batchCount(-5),0);
  ck("batches 1",batchCount(1),1);
  ck("batches 255",batchCount(255),1);
  ck("batches 256",batchCount(256),2);
  ck("batches 510",batchCount(510),2);
  ck("batches 511",batchCount(511),3);
  ck("batches 1000",batchCount(1000),4);
  ck("size 256 first",batchSize(256,0),255);
  ck("size 256 remainder",batchSize(256,1),1);
  ck("size 511 last",batchSize(511,2),1);
  ck("size out of range",batchSize(511,3),0);
  ck("size negative batch",batchSize(511,-1),0);
  std::vector<Request> many;
  for(int i=0;i<600;i++)
    many.push_back(Request{"f"+std::to_string(i),
                           "owner1",3,false});
  auto batches=planBatches(many);
  ck("plan batches 600",(long long)batches.size(),3);
  ck("plan batch0",(long long)batches[0].size(),255);
  ck("plan batch1",(long long)batches[1].size(),255);
  ck("plan batch2 remainder",
     (long long)batches[2].size(),90);
  long long total=0;
  for(auto&bt:batches)total+=(long long)bt.size();
  ck("plan sends every folder",total,600);
  cks("plan order first",batches[0][0].folderId,"f0");
  cks("plan order boundary",batches[1][0].folderId,"f255");
  cks("plan order last",batches[2][89].folderId,"f599");
  ck("plan owner pass-through",
     batches[2][89].ownerId=="owner1"?1:0,1);
  ck("plan sort pass-through",batches[2][89].sortFlags,3);
  ck("plan empty",(long long)planBatches({}).size(),0);
  /* planOk + C ABI */
  ck("plan ok",planOk(1,1,1,1,1,1,1,1,1,1)?1:0,1);
  ck("plan not ok",planOk(1,1,1,1,1,1,1,1,1,0)?1:0,0);
  int64_t v=0;const char*s=nullptr;int32_t o=0;
  ck("abi const rc",lp_c495_invfb_constant(0,&v),0);
  ck("abi const threshold",v,3);
  ck("abi const cooldown rc",lp_c495_invfb_constant(1,&v),0);
  ck("abi const cooldown",v,60000);
  ck("abi const max rc",lp_c495_invfb_constant(4,&v),0);
  ck("abi const max",v,255);
  ck("abi const oob",lp_c495_invfb_constant(99,&v)!=0?1:0,1);
  ck("abi const null",lp_c495_invfb_constant(0,nullptr)!=0?1:0,1);
  ck("abi string rc",lp_c495_invfb_string(0,&s),0);
  cks("abi string header",s,
      "include/linkpoint_linux/InventoryFetchFallback.h");
  ck("abi string harness rc",lp_c495_invfb_string(1,&s),0);
  cks("abi string harness",s,
      "inventory_fetch_fallback_harness");
  ck("abi fallback rc",lp_c495_invfb_fallback(2,&o),0);
  ck("abi fallback http",o,1);
  ck("abi fallback success rc",lp_c495_invfb_fallback(0,&o),0);
  ck("abi fallback success",o,0);
  ck("abi batches rc",lp_c495_invfb_batches(511,&o),0);
  ck("abi batches 511",o,3);
  ck("abi plan rc",
     lp_c495_invfb_plan(1,1,1,1,1,1,1,1,1,1,&o),0);
  ck("abi plan",o,1);
  std::printf("%d checks, %d failures\n",checks,failures);
  return failures?1:0;
}
