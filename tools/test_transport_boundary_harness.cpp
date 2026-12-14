#include "linkpoint_linux/TestTransportBoundary.h"
#include "linkpoint_base.h"
#include <cstdio>
#include <string>
static int ok=0,bad=0;
static void ck(const char*n,long long got,long long want){
 if(got==want){++ok;std::printf("[ok] %s\n",n);}
 else{++bad;std::printf("[FAIL] %s got %lld want %lld\n",n,got,want);}}
int main(){
 using namespace linkpoint::testtransport;
 using SS=SourceSet; using SK=SymbolKind;
 ck("pr",756,756); ck("cycle",588,588);
 ck("relocated lines",kRelocatedLines,494);
 ck("files",kChangedFiles,11);
 ck("additions",kAdditions,563);
 ck("deletions",kDeletions,557);
 ck("fake callers",kFakeAisCallersUpdated,5);
 /* D-C588-1 classification */
 const char* prodIface[]={"Http","AisTransport",
  "HttpAisTransport","EndpointPolicy","HttpResponse",
  "effectiveResponseCap","readBoundedBytes"};
 for(auto n:prodIface)
  ck("prod interface",(long long)classifySymbol(n),
     (long long)SK::ProductionInterface);
 ck("prod transport android",
    (long long)classifySymbol("OkHttpViewerHttp"),
    (long long)SK::ProductionTransport);
 ck("prod transport qt",
    (long long)classifySymbol("QtSslHttpTransport"),
    (long long)SK::ProductionTransport);
 ck("urlconnection test-only",
    (long long)classifySymbol("UrlConnectionHttp"),
    (long long)SK::TestOnlyTransport);
 ck("fake ais test-only",
    (long long)classifySymbol("FakeAisTransport"),
    (long long)SK::TestOnlyTransport);
 ck("retired name test-only",
    (long long)classifySymbol("OkHttpAisTransport"),
    (long long)SK::TestOnlyTransport);
 ck("helper remaining",
    (long long)classifySymbol("remainingTimeoutMs"),
    (long long)SK::TestHelper);
 ck("helper host header",
    (long long)classifySymbol("formatHostHeader"),
    (long long)SK::TestHelper);
 ck("unknown",(long long)classifySymbol("Nope"),
    (long long)SK::Unknown);
 ck("retired flag",isRetiredName("OkHttpAisTransport"),1);
 ck("fake not retired",isRetiredName("FakeAisTransport"),0);
 /* placement */
 ck("iface in prod",placementAllowed("Http",SS::Production),1);
 ck("bridge in prod",
    placementAllowed("HttpAisTransport",SS::Production),1);
 ck("prod transport in prod",
    placementAllowed("QtSslHttpTransport",SS::Production),1);
 ck("urlconn not prod",
    placementAllowed("UrlConnectionHttp",SS::Production),0);
 ck("urlconn fixtures",
    placementAllowed("UrlConnectionHttp",SS::TestFixtures),1);
 ck("fake not prod",
    placementAllowed("FakeAisTransport",SS::Production),0);
 ck("fake in test",
    placementAllowed("FakeAisTransport",SS::Test),1);
 ck("fake harness",
    placementAllowed("FakeAisTransport",SS::HarnessTools),1);
 ck("retired nowhere test",
    placementAllowed("OkHttpAisTransport",SS::Test),0);
 ck("retired docs history",
    placementAllowed("OkHttpAisTransport",SS::Docs),1);
 ck("helper not prod",
    placementAllowed("remainingTimeoutMs",SS::Production),0);
 ck("helper fixtures",
    placementAllowed("remainingTimeoutMs",SS::TestFixtures),1);
 ck("unknown not prod",placementAllowed("Nope",SS::Production),0);
 ck("unknown not test",placementAllowed("Nope",SS::Test),0);
 ck("docs mention urlconn",
    placementAllowed("UrlConnectionHttp",SS::Docs),1);
 /* link gate */
 ck("app links iface",linkAllowed(true,SK::ProductionInterface),1);
 ck("app links prod transport",
    linkAllowed(true,SK::ProductionTransport),1);
 ck("app never test transport",
    linkAllowed(true,SK::TestOnlyTransport),0);
 ck("app never helper",linkAllowed(true,SK::TestHelper),0);
 ck("app never unknown",linkAllowed(true,SK::Unknown),0);
 ck("harness links fake",linkAllowed(false,SK::TestOnlyTransport),1);
 ck("harness links helper",linkAllowed(false,SK::TestHelper),1);
 /* reference gate */
 ck("prod code ref fake violation",
    referenceViolation("FakeAisTransport",SS::Production,
                       false,false),1);
 ck("prod string ref violation",
    referenceViolation("UrlConnectionHttp",SS::Production,
                       false,true),1);
 ck("prod comment mention ok",
    referenceViolation("UrlConnectionHttp",SS::Production,
                       true,false),0);
 ck("prod comment+string violation",
    referenceViolation("UrlConnectionHttp",SS::Production,
                       true,true),1);
 ck("test ref fake ok",
    referenceViolation("FakeAisTransport",SS::Test,
                       false,false),0);
 ck("prod ref iface ok",
    referenceViolation("HttpAisTransport",SS::Production,
                       false,false),0);
 ck("prod ref retired violation",
    referenceViolation("OkHttpAisTransport",SS::Production,
                       false,false),1);
 /* honest naming */
 ck("okhttp name no okhttp",
    nameHonest("OkHttpAisTransport",false),0);
 ck("okhttp name with okhttp",
    nameHonest("OkHttpViewerHttp",true),1);
 ck("fake honest",nameHonest("FakeAisTransport",false),1);
 ck("qt name no qt",nameHonest("QtSslHttpTransport",false),0);
 ck("qt name with qt",nameHonest("QtSslHttpTransport",true),1);
 ck("urlconn name honest",
    nameHonest("UrlConnectionHttp",true),1);
 ck("iface honest",nameHonest("Http",false),1);
 /* shared AIS mapping */
 ck("200 ok",(long long)aisVerdict(200),(long long)AisVerdict::Ok);
 ck("201 ok",(long long)aisVerdict(201),(long long)AisVerdict::Ok);
 ck("204 ok",(long long)aisVerdict(204),(long long)AisVerdict::Ok);
 ck("299 ok",(long long)aisVerdict(299),(long long)AisVerdict::Ok);
 ck("405 capability",(long long)aisVerdict(405),
    (long long)AisVerdict::CapabilityUnavailable);
 ck("501 capability",(long long)aisVerdict(501),
    (long long)AisVerdict::CapabilityUnavailable);
 const int errs[]={199,300,301,400,401,403,404,409,500,502,503};
 for(int s:errs)
  ck("non2xx error",(long long)aisVerdict(s),
     (long long)AisVerdict::HttpError);
 ck("retry-after on 503",retryAfterApplies(503),1);
 ck("retry-after on 429",retryAfterApplies(429),1);
 ck("no retry-after 405",retryAfterApplies(405),0);
 ck("no retry-after 501",retryAfterApplies(501),0);
 ck("no retry-after 200",retryAfterApplies(200),0);
 /* includes / visibility / ABI */
 ck("socket include prod iface no",
    socketIncludeAllowed(SS::Production,false),0);
 ck("socket include prod transport tu",
    socketIncludeAllowed(SS::Production,true),1);
 ck("socket include fixtures",
    socketIncludeAllowed(SS::TestFixtures,false),1);
 ck("widen in fixtures",
    helperVisibilityWideningAllowed(SS::TestFixtures),1);
 ck("widen in test",helperVisibilityWideningAllowed(SS::Test),1);
 ck("widen not prod",
    helperVisibilityWideningAllowed(SS::Production),0);
 ck("widen not docs",helperVisibilityWideningAllowed(SS::Docs),0);
 ck("abi iface",abiExportAllowed(SK::ProductionInterface),1);
 ck("abi test transport no",
    abiExportAllowed(SK::TestOnlyTransport),0);
 ck("abi helper no",abiExportAllowed(SK::TestHelper),0);
 ck("abi unknown no",abiExportAllowed(SK::Unknown),0);
 /* ABI */
 {int64_t v=0; const char*s=nullptr; int32_t d=0;
  ck("abi const pr",lp_c588_testtransport_constant(0,&v)==LP_OK&&v==756,1);
  ck("abi const cycle",lp_c588_testtransport_constant(1,&v)==LP_OK&&v==588,1);
  ck("abi const lines",lp_c588_testtransport_constant(2,&v)==LP_OK&&v==494,1);
  ck("abi const bad",lp_c588_testtransport_constant(99,&v)!=LP_OK,1);
  ck("abi const null",lp_c588_testtransport_constant(0,nullptr)!=LP_OK,1);
  ck("abi string 0",lp_c588_testtransport_string(0,&s)==LP_OK&&
     std::string(s)=="include/linkpoint_linux/TestTransportBoundary.h",1);
  ck("abi string 1",lp_c588_testtransport_string(1,&s)==LP_OK&&
     std::string(s)=="test_transport_boundary_harness",1);
  ck("abi string 3",lp_c588_testtransport_string(3,&s)==LP_OK&&
     std::string(s)=="FakeAisTransport",1);
  ck("abi string bad",lp_c588_testtransport_string(9,&s)!=LP_OK,1);
  for(int k=0;k<4;++k)
   ck("abi decision",lp_c588_testtransport_decision(k,&d)==LP_OK&&d==1,1);
  ck("abi decision bad",lp_c588_testtransport_decision(9,&d)!=LP_OK,1);
  ck("abi plan all",lp_c588_testtransport_plan(1,1,1,1,1,1,1,1,1,1,&d)==LP_OK&&d==1,1);
  ck("abi plan one off",lp_c588_testtransport_plan(1,1,1,1,1,1,1,1,1,0,&d)==LP_OK&&d==0,1);}
 ck("defects",defectsNotCopied(),1);
 std::printf("%d [ok] %d fail\n",ok,bad);
 return bad?1:0;
}
