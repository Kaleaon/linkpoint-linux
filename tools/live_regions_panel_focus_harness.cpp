#include "linkpoint_linux/LiveRegionsPanelFocus.h"
#include "linkpoint_base.h"
#include <cstdio>
#include <cstring>
#include <string>
using namespace linkpoint::liveregions;
static int fails=0;
static void ck(const char*n,bool c){printf("%s %s\n",c?"[ok]":"[FAIL]",n);if(!c)fails++;}
static Entry E(int64_t id,const char*s,const char*t){Entry e;e.id=id;e.sender=s;e.text=t;return e;}
static Entry G(int64_t id,const char*g,const char*s,const char*t,const char*gn=""){Entry e=E(id,s,t);e.group=g;e.groupName=gn;e.isGroup=true;return e;}
int main(){
 ck("throttle 1500",kThrottleMs==1500);ck("expiry 10",kMcpExpiryWarnSec==10);
 ck("pr files",kPrFiles==20);ck("pr add",kPrAdd==1455);ck("pr del",kPrDel==92);
 // coalescer chat
 {Coalescer c;ck("baseline no announce",!c.ingest({E(1,"A","hi")}));
  ck("new queued",c.ingest({E(1,"A","hi"),E(2,"B","yo")}));
  auto f=c.flush(1000);ck("flush single",f&&*f=="Incoming from B: yo");
  ck("throttled",c.ingest({E(3,"C","x")})&&!c.flush(2000));
  ck("remaining",c.remainingDelayMs(2000)==500);
  auto f2=c.flush(2500);ck("flush after throttle",f2&&*f2=="Incoming from C: x");}
 {Coalescer c;c.ingest({E(1,"A","a")});
  Entry out=E(2,"Me","mine");out.outgoing=true;
  Entry mut=E(3,"M","m");mut.muted=true;
  ck("filter out/muted/blank",!c.ingest({out,mut,E(4,"D","")}));
  ck("burst queued",c.ingest({E(5,"E","one"),E(6,"F","two")}));
  auto f=c.flush(0);ck("burst format",f&&*f=="2 new messages. Latest from F: two");}
 {Coalescer c;c.ingest({E(1,"A","a")});c.ingest({E(2,"B","b")});
  ck("suppress drops+no replay",!c.ingest({E(3,"C","c")},true)&&!c.hasPending()
     &&!c.ingest({E(3,"C","c")})&&!c.flush(99999));}
 {Coalescer c;c.ingest({E(1,"A","a")});c.ingest({E(2,"B","b")});
  c.discardPending();ck("discardPending",!c.hasPending()&&!c.flush(0));}
 // group
 {Coalescer c;ck("group baseline",!c.ingestGroup({G(1,"g1","A","hi","Builders")}));
  ck("group queued",c.ingestGroup({G(2,"g1","B","yo","Builders")}));
  auto f=c.flush(0);ck("group single label",f&&*f=="Incoming in Builders from B: yo");}
 {Coalescer c;c.ingestGroup({G(1,"g1","A","a")});
  ck("group unlabelled",c.ingestGroup({G(2,"g1","","hey")}));
  auto f=c.flush(0);ck("group unknown sender",f&&*f=="Incoming group message from Unknown: hey");}
 {Coalescer c;c.ingestGroup({G(5,"g1","A","a"),G(1,"g2","B","b")});
  ck("per-group highwater",c.ingestGroup({G(3,"g1","A","old"),G(2,"g2","B","new","G2")}));
  auto f=c.flush(0);ck("per-group flush",f&&*f=="Incoming in G2 from B: new");}
 {Coalescer c;c.ingestGroup({G(1,"g1","A","a")});
  c.ingestGroup({G(2,"g1","B","one","Grp"),G(3,"g1","C","two","Grp")});
  auto f=c.flush(0);ck("group burst",f&&*f=="2 new group messages. Latest in Grp from C: two");}
 {Coalescer c;c.ingest({E(1,"A","a")});c.ingestGroup({G(1,"g","B","b")});
  c.ingest({E(2,"A","chat")});c.ingestGroup({G(2,"g","B","grp","Grp")});
  auto f=c.flush(0);ck("mixed drops label",f&&*f=="2 new messages. Latest from B: grp");}
 ck("formatGroup empty",formatGroup({}).empty());
 ck("formatChat empty",formatChat({}).empty());
 // slash
 ck("ignored no clear",!slashIgnored().clearInput&&slashPoliteness(slashIgnored())==Politeness::None);
 ck("chatSent clears",slashChatSent().clearInput);
 ck("status polite+clear",slashPoliteness(slashStatus("Teleporting home"))==Politeness::Polite&&slashStatus("x").clearInput);
 ck("error assertive keep",slashPoliteness(slashError("x"))==Politeness::Assertive&&!slashError("x").clearInput);
 ck("error clear variant",slashError("x",true).clearInput);
 ck("no resident msg",noResident("Bob")=="No nearby resident matching \"Bob\"");
 // autopilot
 {TransitionTracker t;ck("idle first silent",!t.onTransition(snapIdle()));
  auto a=t.onTransition(snapFollowing("u1","Alice"));ck("following",a&&*a=="Following Alice");
  ck("distance tick silent",!t.onTransition(snapFollowing("u1","Alice")));
  auto s=t.onTransition(snapIdle());ck("stopped",s&&*s=="Auto-Pilot stopped");}
 {TransitionTracker t;auto a=t.onTransition(snapWalking("Home",10,20));
  ck("walking",a&&*a=="Walking to Home");
  auto s=t.onTransition(snapIdle());ck("arrived",s&&*s=="Arrived at Home");}
 {TransitionTracker t;auto a=t.onTransition(snapWaypoint("",3,4));
  ck("waypoint coords",a&&*a=="Walking to waypoint (3, 4)");
  auto s=t.onTransition(snapIdle());ck("waypoint ended",s&&*s=="Waypoint navigation ended");}
 ck("waypoint label key",snapWaypoint("Dock",1,2).key=="waypoint:Dock:1:2");
 ck("following key",snapFollowing("u9","Z").key=="autopilot:following:u9");
 // MCP
 ck("mcp request",mcpRequest("Agent","teleport","Movement",42)=="Agent action request: Agent wants to run teleport (Movement). Expires in 42 seconds.");
 ck("mcp request clamp",mcpRequest("A","t","C",-5).find("0 seconds")!=std::string::npos);
 ck("mcp expiry",mcpExpiry("teleport",10)=="10 seconds remaining to approve or deny teleport.");
 ck("mcp expiry clamp1",mcpExpiry("t",0).rfind("1 seconds",0)==0);
 ck("mcp kill",mcpKill().find("kill switch engaged")!=std::string::npos);
 ck("pending 0",mcpPending(0)=="No pending MCP approvals.");
 ck("pending 1",mcpPending(1)=="1 pending MCP approval.");
 ck("pending n",mcpPending(3)=="3 pending MCP approvals.");
 {ExpiryTracker t;ck("expiry above window",!t.onTick(11,"x"));
  auto w=t.onTick(10,"x");ck("expiry at 10",w&&w->rfind("10 seconds",0)==0);
  ck("expiry once only",!t.onTick(9,"x")&&!t.onTick(1,"x"));}
 {ExpiryTracker t;ck("expiry zero silent",!t.onTick(0,"x"));}
 // teleport silent
 ck("silent completed",silentLocal(true,TpPhase::Completed,"Home","","")==std::optional<std::string>("Arrived at Home"));
 ck("silent arriving dest",silentLocal(true,TpPhase::Arriving,"","Dest","")==std::optional<std::string>("Arriving at Dest"));
 ck("silent fallback region",silentLocal(true,TpPhase::Other,"","","")==std::optional<std::string>("Teleporting within current region"));
 ck("silent status passthrough",silentLocal(true,TpPhase::Other,"R","","Moving")==std::optional<std::string>("Moving"));
 ck("silent failed null",!silentLocal(true,TpPhase::Failed,"R","",""));
 ck("silent cancelled null",!silentLocal(true,TpPhase::Cancelled,"R","",""));
 ck("non-silent null",!silentLocal(false,TpPhase::Completed,"R","",""));
 // surfaces catalogue
 ck("surfaces 26",surfaces().size()==26);
 int polite=0,assertive=0,pane=0,heading=0,loading=0,merged=0;
 for(auto&s:surfaces()){polite+=s.politeness==Politeness::Polite;
  assertive+=s.politeness==Politeness::Assertive;pane+=s.paneTitle;
  heading+=s.heading;loading+=s.loading;merged+=s.mergedRow;
  ck("surface tag nonempty",s.tag&&s.tag[0]);}
 ck("polite count",polite==15);ck("assertive count",assertive==8);
 ck("pane count",pane==4);ck("heading count",heading==3);
 ck("loading count",loading==2);ck("merged count",merged==1);
 // focus plan
 auto fp=focusPlan();
 ck("transfer on mount",fp.transferOnMount);ck("restore on close",fp.restoreOnClose);
 ck("restore only inside",fp.restoreOnlyIfFocusInside);
 ck("nested reset",fp.nestedHeaderReset);ck("esc closes",fp.escapeCloses);
 ck("non-modal no trap",!fp.trapFocus);
 ck("shouldRestore inside",shouldRestore(true,true));
 ck("shouldRestore moved focus",!shouldRestore(false,true));
 ck("shouldRestore dead target",!shouldRestore(true,false));
 ck("planOk all",planOk(1,1,1,1,1,1,1,1,1,1));
 ck("planOk gap",!planOk(1,1,1,1,1,1,1,1,1,0));
 // C ABI
 int64_t v=0;const char*str=nullptr;int32_t out=0;
 ck("abi constant",lp_c497_live_constant(0,&v)==LP_OK&&v==1500);
 ck("abi constant expiry",lp_c497_live_constant(1,&v)==LP_OK&&v==10);
 ck("abi constant oob",lp_c497_live_constant(99,&v)!=LP_OK);
 ck("abi string",lp_c497_live_string(0,&str)==LP_OK&&str&&std::strstr(str,"LiveRegions"));
 ck("abi decision polite",lp_c497_live_decision(2,0,0,0,&out)==LP_OK&&out==(int32_t)Politeness::Polite);
 ck("abi decision assertive",lp_c497_live_decision(3,0,0,0,&out)==LP_OK&&out==(int32_t)Politeness::Assertive);
 ck("abi plan",lp_c497_live_plan(1,1,1,1,1,1,1,1,1,1,&out)==LP_OK&&out==1);
 ck("abi plan gap",lp_c497_live_plan(1,1,1,1,1,1,1,1,1,0,&out)==LP_OK&&out==0);
 printf("fails=%d\n",fails);return fails?1:0;
}
