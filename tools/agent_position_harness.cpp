/* Mirror cycle 465: PR #119 agentPosition decouple. */
#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>
#include "linkpoint_base.h"
#include "linkpoint_linux/AgentPosition.h"
using namespace linkpoint::agentpos;
static int ok=0,fail=0;
static void ck(const std::string&n,bool c){if(c){++ok;printf("[ok] %s\n",n.c_str());}else{++fail;printf("[FAIL] %s\n",n.c_str());}}
static std::string readf(const char*p){std::ifstream f(p);std::stringstream s;s<<f.rdbuf();return s.str();}
static bool has(const std::string&s,const std::string&n){return s.find(n)!=std::string::npos;}
int main(){
 ck("cadence 100ms",kCadenceMs==100);
 ck("threshold 0.01m",kThresholdM==0.01f);
 ck("reader count 10",kReaderCount==10);
 ck("source count 4",kSourceCount==4);
 ck("region has no position field",!RegionMetadata::kHasPositionField);
 /* sources */
 ck("enter immediate",isImmediate(Source::EnterSimulator));
 ck("movement-complete immediate",isImmediate(Source::AgentMovementComplete));
 ck("teleport-local immediate",isImmediate(Source::TeleportLocal));
 ck("follow not immediate",!isImmediate(Source::FollowOwnAvatar));
 /* readers: all scoped to position channel */
 for(int i=0;i<kReaderCount;i++){
   Reader r=(Reader)i;
   ck(std::string("reader ")+readerName(r)+" uses channel",readerUsesPositionChannel(r));
   ck(std::string("reader ")+readerName(r)+" not metadata",!readerUsesMetadataForPosition(r));
   ck(std::string("reader ")+readerName(r)+" named",readerName(r)[0]!='\0');}
 ck("reader out of range unnamed",readerName((Reader)99)[0]=='\0');
 /* shouldEmit decision table */
 ck("null->value emits",shouldEmit(false,0,0,Source::FollowOwnAvatar));
 ck("equal conflates follow",!shouldEmit(true,0,1000,Source::FollowOwnAvatar));
 ck("equal conflates teleport",!shouldEmit(true,0,1000,Source::TeleportLocal));
 ck("walk below threshold suppressed",!shouldEmit(true,0.009f,1000,Source::FollowOwnAvatar));
 ck("walk at threshold emits",shouldEmit(true,0.01f,100,Source::FollowOwnAvatar));
 ck("walk above threshold emits",shouldEmit(true,1.f,100,Source::FollowOwnAvatar));
 ck("walk inside cadence suppressed",!shouldEmit(true,1.f,99,Source::FollowOwnAvatar));
 ck("walk at cadence emits",shouldEmit(true,1.f,100,Source::FollowOwnAvatar));
 ck("walk past cadence emits",shouldEmit(true,1.f,500,Source::FollowOwnAvatar));
 ck("enter bypasses cadence+threshold",shouldEmit(true,0.001f,0,Source::EnterSimulator));
 ck("movement-complete bypasses",shouldEmit(true,0.001f,0,Source::AgentMovementComplete));
 ck("teleport-local bypasses",shouldEmit(true,0.001f,0,Source::TeleportLocal));
 /* channel behaviour */
 AgentPositionChannel ch;
 ck("starts null",!ch.current.has_value());
 ck("reset when null conflates",!ch.resetOnConnect()&&ch.positionEmissions==0);
 ck("enter sets position",ch.update({128,128,22},Source::EnterSimulator,0));
 ck("position value",ch.current&&ch.current->x==128&&ch.current->z==22);
 ck("one emission",ch.positionEmissions==1);
 ck("no metadata emission yet",ch.metadataEmissions==0);
 ch.setRegion({"Plaza",12345,256,256});
 ck("region set emits metadata once",ch.metadataEmissions==1);
 ck("region static fields",ch.region.name=="Plaza"&&ch.region.handle==12345);
 /* walk: position only, never metadata */
 int64_t metaBefore=ch.metadataEmissions;
 ck("walk small step suppressed",!ch.update({128.005f,128,22},Source::FollowOwnAvatar,200));
 ck("walk step emits",ch.update({129,128,22},Source::FollowOwnAvatar,300));
 ck("walk inside cadence suppressed",!ch.update({130,128,22},Source::FollowOwnAvatar,350));
 ck("walk after cadence emits",ch.update({130,128,22},Source::FollowOwnAvatar,400));
 ck("walk never emits metadata",ch.metadataEmissions==metaBefore);
 ck("teleport local immediate",ch.update({10,10,22},Source::TeleportLocal,410));
 ck("movement complete immediate",ch.update({11,10,22},Source::AgentMovementComplete,420));
 ck("metadata still untouched",ch.metadataEmissions==metaBefore);
 /* teardown / reconnect null reset */
 ck("teardown resets to null",ch.resetOnTeardown()&&!ch.current);
 ck("double teardown conflates",!ch.resetOnTeardown());
 ck("reconnect enter re-establishes",ch.update({5,5,22},Source::EnterSimulator,1000));
 ck("connect reset clears",ch.resetOnConnect()&&!ch.current);
 /* distance */
 ck("distance 3-4-5",distance({0,0,0},{3,4,0})==5.f);
 ck("distance zero",distance({1,2,3},{1,2,3})==0.f);
 /* plan */
 ck("plan ok",planOk(1,1,1,1,1,1,1,1));
 for(int i=0;i<8;i++){int32_t f[8]={1,1,1,1,1,1,1,1};f[i]=0;
   ck("plan rejects missing flag "+std::to_string(i),
      !planOk(f[0],f[1],f[2],f[3],f[4],f[5],f[6],f[7]));}
 /* C ABI */
 int64_t c=0; const char* s=nullptr; int32_t o=0;
 ck("c465 const cadence",lp_c465_agentpos_constant(0,&c)==LP_OK&&c==100);
 ck("c465 const threshold mm",lp_c465_agentpos_constant(1,&c)==LP_OK&&c==10);
 ck("c465 const readers",lp_c465_agentpos_constant(2,&c)==LP_OK&&c==10);
 ck("c465 const sources",lp_c465_agentpos_constant(3,&c)==LP_OK&&c==4);
 ck("c465 const bad index",lp_c465_agentpos_constant(99,&c)!=LP_OK);
 ck("c465 const null out",lp_c465_agentpos_constant(0,nullptr)!=LP_OK);
 ck("c465 string header",lp_c465_agentpos_string(0,&s)==LP_OK&&has(s,"AgentPosition.h"));
 ck("c465 string harness",lp_c465_agentpos_string(1,&s)==LP_OK&&has(s,"agent_position_harness"));
 ck("c465 string bad",lp_c465_agentpos_string(99,&s)!=LP_OK);
 ck("c465 plan",lp_c465_agentpos_plan(1,1,1,1,1,1,1,1,&o)==LP_OK&&o==1);
 ck("c465 plan rejects",lp_c465_agentpos_plan(1,1,1,1,1,1,0,1,&o)==LP_OK&&o==0);
 ck("c465 should emit walk",lp_c465_agentpos_should_emit(1,1000,100,3,&o)==LP_OK&&o==1);
 ck("c465 should suppress cadence",lp_c465_agentpos_should_emit(1,1000,50,3,&o)==LP_OK&&o==0);
 ck("c465 should suppress threshold",lp_c465_agentpos_should_emit(1,5,1000,3,&o)==LP_OK&&o==0);
 ck("c465 teleport immediate",lp_c465_agentpos_should_emit(1,1,0,2,&o)==LP_OK&&o==1);
 ck("c465 null emits",lp_c465_agentpos_should_emit(0,0,0,3,&o)==LP_OK&&o==1);
 ck("c465 reader scoped",lp_c465_agentpos_reader_scoped(0,&o)==LP_OK&&o==1);
 ck("c465 reader renderer scoped",lp_c465_agentpos_reader_scoped(9,&o)==LP_OK&&o==1);
 ck("c465 reader bad",lp_c465_agentpos_reader_scoped(99,&o)!=LP_OK);
 /* source honesty: no Qt/session surface claimed */
 std::string hdr=readf("include/linkpoint_linux/AgentPosition.h");
 ck("header credits PR119",has(hdr,"PR #119"));
 ck("header base candidate",has(hdr,"Base candidate"));
 ck("header qt pending honest",has(hdr,"Qt wiring pending"));
 printf("%d [ok] %d [FAIL]\n",ok,fail);
 return fail?1:0;
}
