#include "linkpoint_linux/SharedStateParity.h"
#include "linkpoint_base.h"
#include <cmath>
#include <cstdio>
#include <limits>
#include <string>
static int ok=0,bad=0;
static void ck(const char*n,long long got,long long want){
  if(got==want){++ok;std::printf("[ok] %s\n",n);}
  else{++bad;std::printf("[FAIL] %s got %lld want %lld\n",n,got,want);}}
static void cks(const char*n,const std::string&got,const char*want){
  ck(n,got==want?1:0,1);}
static void ckd(const char*n,double got,double want){
  ck(n,std::fabs(got-want)<1e-9?1:0,1);}
int main(){
  using namespace linkpoint::sharedstate;
  ck("pr",kPr,540);ck("cycle",kCycle,567);ck("files",kFiles,56);
  ck("add",kAdditions,3696);ck("del",kDeletions,488);
  ck("decisions",kDecisions,8);ck("screens",kScreens,22);
  ck("bare empty replaced",kBareEmptyReplaced,12);
  ck("raw progress replaced",kRawProgressReplaced,8);
  ck("android cta",kAndroidCtaDp,48);
  ck("linux cta",kLinuxCtaMinPx,36);
  ck("max width",kStateMaxWidth,520);
  ck("live error",(int)liveRegion(Kind::Error),(int)Live::Assertive);
  ck("live empty",(int)liveRegion(Kind::Empty),(int)Live::Polite);
  ck("live loading",(int)liveRegion(Kind::Loading),(int)Live::Polite);
  ck("live offline",(int)liveRegion(Kind::Offline),(int)Live::Polite);
  cks("icon empty",defaultIcon(Kind::Empty),"inbox");
  cks("icon loading",defaultIcon(Kind::Loading),"hourglass-empty");
  cks("icon error",defaultIcon(Kind::Error),"error-outline");
  cks("icon offline",defaultIcon(Kind::Offline),"cloud-off");
  cks("accent error",accentRole(Kind::Error),"error");
  cks("accent offline",accentRole(Kind::Offline),"warn");
  cks("accent empty",accentRole(Kind::Empty),"primary");
  ckd("progress clamp lo",clampProgress(-.5),0);
  ckd("progress mid",clampProgress(.42),.42);
  ckd("progress clamp hi",clampProgress(1.75),1);
  ck("progress nan indeterminate",
     hasProgress(true,std::numeric_limits<double>::quiet_NaN()),0);
  ck("progress inf indeterminate",
     hasProgress(true,std::numeric_limits<double>::infinity()),0);
  ck("loader no progress",showLoader(Kind::Loading,false,0),1);
  ck("loader with progress",showLoader(Kind::Loading,true,.5),0);
  ck("loader empty kind",showLoader(Kind::Empty,false,0),0);
  ck("title blank hidden",showText("  "),0);
  ck("title shown",showText("Hi"),1);
  ck("cta both",showCta("Retry",true),1);
  ck("cta no handler",showCta("Retry",false),0);
  ck("cta blank label",showCta(" ",true),0);
  ckd("shimmer reduced midpoint",shimmerAlpha(true,.9),.55);
  ckd("shimmer min",shimmerAlpha(false,0),.32);
  ckd("shimmer max",shimmerAlpha(false,1),.78);
  ck("shimmer ms",kShimmerMs,1050);
  ck("card default",kCardDefault,3);ck("tree default",kTreeDefault,5);
  ck("skeleton min",skeletonCount(0),1);
  ckd("card bar even",cardBar(0,false),.62);
  ckd("card bar odd second",cardBar(1,true),.52);
  ck("tree indent 0",treeIndent(0),0);
  ck("tree indent 1",treeIndent(1),18);
  ck("tree indent 2",treeIndent(2),36);
  ckd("tree bar 2",treeBar(2),.64);
  ckd("detail bar 0",detailBar(0),.52);
  ckd("detail bar 1",detailBar(1),.92);
  ckd("detail bar 2",detailBar(2),.78);
  ck("migration clean",migrationGate(0,0),1);
  ck("migration bare",migrationGate(1,0),0);
  ck("migration raw",migrationGate(0,1),0);
  Notice out{1,Direction::Outgoing,"Alice Resident","Mesh outfit","",
    "",150,PayStatus::Confirmed,true,850};
  Notice in{2,Direction::Incoming,"Bob Builder","Tip jar","","",
    400,PayStatus::Received,true,1250};
  Notice failed{3,Direction::Outgoing,"Failed Vendor","",
    "Insufficient funds","",999,PayStatus::Failed,false,0};
  std::vector<Notice> ns={out,in,failed};
  Totals t=computeTotals(ns);
  ck("totals inflow",t.inflow,400);ck("totals outflow",t.outflow,150);
  ck("filter all",noticeMatches(out,"all",""),1);
  ck("filter payments out",noticeMatches(out,"payments",""),1);
  ck("filter payments in",noticeMatches(in,"payments",""),0);
  ck("filter receipts in",noticeMatches(in,"receipts",""),1);
  ck("filter unknown all",noticeMatches(in,"bogus",""),1);
  ck("search ci",noticeMatches(in,"all","TIP JAR"),1);
  ck("search id",noticeMatches(in,"all","2"),1);
  ck("search miss",noticeMatches(in,"all","zzz"),0);
  cks("signed out",signedAmount(out),"-L$ 150");
  cks("signed in",signedAmount(in),"+L$ 400");
  std::string r=receiptText(out,"2023-11-14 22:13:20");
  ck("receipt id",r.find("Transaction ID: 1")!=std::string::npos,1);
  ck("receipt counterparty",
     r.find("Alice Resident")!=std::string::npos,1);
  ck("receipt amount",r.find("-L$ 150")!=std::string::npos,1);
  ck("receipt balance",
     r.find("Balance After: L$ 850")!=std::string::npos,1);
  ck("receipt details",r.find("Details: Mesh outfit")!=std::string::npos,1);
  Notice sys{9,Direction::System,"","","","",0,PayStatus::Pending,false,0};
  ck("receipt no balance line",
     receiptText(sys,"t").find("Balance After")==std::string::npos,1);
  cks("lindex url",kLindexUrl,
      "https://secondlife.com/my/lindex/buy.php");
  ck("simstats low",kSimStatsLow,140);
  ck("stat dilation id",StatDilation,0);
  ck("stat fps id",StatSimFps,1);
  ck("stat physics id",StatPhysicsFps,2);
  ck("stat agents id",StatAgents,13);
  ck("stat scripts id",StatActiveScripts,15);
  ck("encode cap",encodeStatCount(300),255);
  ck("encode neg",encodeStatCount(-1),0);
  ck("fps ok",statValueOk(StatSimFps,44.5),1);
  ck("fps nan rejected",
     statValueOk(StatSimFps,std::numeric_limits<double>::quiet_NaN()),0);
  ck("fps negative rejected",statValueOk(StatSimFps,-1),0);
  ck("fps huge rejected",statValueOk(StatSimFps,100000),0);
  ck("dilation ok",statValueOk(StatDilation,.98),1);
  ck("dilation over rejected",statValueOk(StatDilation,1.5),0);
  ck("agents integer",statValueOk(StatAgents,12),1);
  ck("agents fractional rejected",statValueOk(StatAgents,12.5),0);
  ck("agents negative rejected",statValueOk(StatAgents,-3),0);
  ck("telemetry first due",telemetryDue(0,1000),1);
  ck("telemetry throttled",telemetryDue(1000,1500),0);
  ck("telemetry at 1000 due",telemetryDue(1000,2000),1);
  ck("live fresh",isLive(5000,6000),1);
  ck("live stale not live",isLive(5000,9000),0);
  ck("live never",isLive(0,6000),0);
  ck("region match",regionMatches(1000,1001,1000,1001),1);
  ck("region mismatch dropped",regionMatches(1,2,1000,1001),0);
  ckd("loss none",packetLossRatio(100,0),0);
  ckd("loss windowed",packetLossRatio(200,3),.015);
  ckd("loss no sent",packetLossRatio(0,5),0);
  ckd("loss clamped",packetLossRatio(10,50),1);
  std::string snap=snapshot("Sandbox",true,44.8,true,.99,true,42,.015);
  ck("snapshot region",snap.find("Region: Sandbox")!=std::string::npos,1);
  ck("snapshot fps",snap.find("Sim FPS: 44.8")!=std::string::npos,1);
  ck("snapshot dilation",
     snap.find("Time Dilation: 0.99")!=std::string::npos,1);
  ck("snapshot ping",snap.find("Ping RTT: 42 ms")!=std::string::npos,1);
  ck("snapshot loss",snap.find("Packet Loss: 1.5%")!=std::string::npos,1);
  std::string empty=snapshot("",false,0,false,0,false,-1,0);
  ck("snapshot unknown dash",
     empty.find("Sim FPS: \xE2\x80\x94")!=std::string::npos,1);
  cks("normalize spaces",normalizeName(" Ada Lovelace ","Resident"),
      "AdaLovelace");
  cks("normalize pipe",normalizeName("a|b","Resident"),"a_b");
  cks("normalize fallback",normalizeName("  ","Visitor"),"Visitor");
  cks("account key",accountKey("Ada","Lovelace"),"ada lovelace");
  ck("legacy line ok",accountLineOk(4,true,true),1);
  ck("extended line ok",accountLineOk(5,true,true),1);
  ck("short line rejected",accountLineOk(3,true,true),0);
  ck("hash not exposed",hashExposedToUi(),0);
  ck("malformed preserved",preserveMalformed(),1);
  AccountUi ui{"id1","Ada","Lovelace",true};
  ck("account ui has-custom",ui.hasCustomPassword,1);
  ckd("oar pos clamp",oarClampPos(300,128),256);
  ckd("oar pos fallback",
      oarClampPos(std::numeric_limits<double>::quiet_NaN(),128),128);
  ckd("oar z clamp",oarClampZ(9999,25),4096);
  ckd("oar scale clamp lo",oarClampScale(.001),.05);
  ckd("oar scale clamp hi",oarClampScale(100),64);
  ckd("oar scale fallback",
      oarClampScale(std::numeric_limits<double>::quiet_NaN()),1);
  ck("oar entry cap",oarEntryOk(kOarEntryCap),1);
  ck("oar entry over",oarEntryOk(kOarEntryCap+1),0);
  ck("oar real xml",oarUsesRealXmlParser(),1);
  ck("oar entities roundtrip",oarEntitiesRoundTrip(),1);
  cks("xml escape",xmlEscape("A & <B> \"C\""),
      "A &amp; &lt;B&gt; &quot;C&quot;");
  cks("xml unescape roundtrip",
      xmlUnescape(xmlEscape("A & <B> \"C\" 'D'")),
      "A & <B> \"C\" 'D'");
  ck("oar major",kOarMajor,0);ck("oar minor",kOarMinor,8);
  ck("oar first local id",kOarFirstLocalId,100);
  ck("offline account tab",offlineTabKnown("account"),1);
  ck("offline oar tab",offlineTabKnown("oar"),1);
  ck("offline assets tab",offlineTabKnown("assets"),1);
  ck("offline cache tab",offlineTabKnown("cache"),1);
  ck("offline bogus tab",offlineTabKnown("bogus"),0);
  cks("route cache",resolveRoute("CACHE"),"SCREEN_CACHE");
  cks("route notices",resolveRoute("NOTICES"),"SCREEN_NOTICES");
  cks("route profile",resolveRoute("PROFILE"),"SCREEN_PROFILE");
  cks("route unknown",resolveRoute("BOGUS"),"");
  ck("notices im",noticesSubKnown("im"),1);
  ck("notices system",noticesSubKnown("system"),1);
  ck("profile 2nd life",profileSubKnown("2nd_life"),1);
  ck("profile picks",profileSubKnown("picks"),1);
  ck("tx receipts sub",txSubKnown("receipts"),1);
  ck("plan ok",planOk(1,1,1,1,1,1,1,1,1,1),1);
  ck("plan gap",planOk(1,1,1,1,1,1,1,1,1,0),0);
  int64_t v=0;const char*s=nullptr;int32_t d=0;
  ck("abi constant rc",lp_c567_shared_constant(0,&v),LP_OK);
  ck("abi constant pr",(long long)v,540);
  ck("abi constant oob",lp_c567_shared_constant(99,&v),
     LP_INVALID_ARGUMENT);
  ck("abi string rc",lp_c567_shared_string(1,&s),LP_OK);
  cks("abi string harness",s?s:"","shared_state_parity_harness");
  ck("abi decision rc",lp_c567_shared_decision(0,&d),LP_OK);
  ck("abi decision state",d,1);
  ck("abi decision simstats rc",lp_c567_shared_decision(2,&d),LP_OK);
  ck("abi decision simstats",d,1);
  ck("abi plan rc",
     lp_c567_shared_plan(1,1,1,1,1,1,1,1,1,1,&d),LP_OK);
  ck("abi plan",d,1);
  std::printf("%d checks, %d bad\n",ok,bad);
  return bad?1:0;
}
