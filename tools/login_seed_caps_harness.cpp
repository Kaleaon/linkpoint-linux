#include "linkpoint_linux/LoginSeedCaps.h"
#include "linkpoint_base.h"
#include <cstdio>
#include <cstring>
#include <sstream>
using namespace linkpoint::logincaps;
namespace hc = linkpoint::httpcap;
static int fails=0;
static void ck(const char*n,bool c){printf("%s %s\n",c?"[ok]":"[FAIL]",n);if(!c)fails++;}
int main(){
 ck("slice files 3",kSliceFiles==3);
 ck("commit len",std::strlen(kAndroidCommit)==40);
 ck("old cap 1MiB",kOldCapBytes==1048576);
 ck("login 16MiB",kLoginCapBytes==16777216);
 ck("seed 8MiB",kSeedCapBytes==8388608);
 ck("event 8MiB",kEventQueueCapBytes==8388608);
 ck("small 1MiB",kSmallCapBytes==1048576);
 ck("grid info 1MiB",kGridInfoCapBytes==1048576);
 ck("seed timeout 30s",kSeedTimeoutMs==30000);
 ck("event poll 45s",kEventPollTimeoutMs==45000);
 ck("defects 8",kDefectCount==8);
 // D-C503-1/2/3 caps per kind
 ck("cap login",capFor(ReplyKind::LoginXmlRpc)==16777216);
 ck("cap seed",capFor(ReplyKind::Seed)==8388608);
 ck("cap event",capFor(ReplyKind::EventQueue)==8388608);
 ck("cap grid",capFor(ReplyKind::GridInfo)==1048576);
 ck("cap small",capFor(ReplyKind::SmallCapability)==1048576);
 ck("login matches default",kLoginCapBytes==hc::kDefaultMaxResponseBytes);
 ck("login scaled",isAccountScaled(ReplyKind::LoginXmlRpc));
 ck("seed scaled",isAccountScaled(ReplyKind::Seed));
 ck("event scaled",isAccountScaled(ReplyKind::EventQueue));
 ck("grid not scaled",!isAccountScaled(ReplyKind::GridInfo));
 ck("small not scaled",!isAccountScaled(ReplyKind::SmallCapability));
 ck("login raised",raisedAboveOldCap(ReplyKind::LoginXmlRpc));
 ck("seed raised",raisedAboveOldCap(ReplyKind::Seed));
 ck("event raised",raisedAboveOldCap(ReplyKind::EventQueue));
 ck("grid not raised",!raisedAboveOldCap(ReplyKind::GridInfo));
 ck("small not raised",!raisedAboveOldCap(ReplyKind::SmallCapability));
 // domain table agreement (cycle 455 updated)
 for(int i=0;i<5;i++) ck("domain agrees",domainAgrees((ReplyKind)i));
 ck("domain login 16",hc::domainCap(hc::Domain::LoginXmlRpc)==16777216);
 ck("domain seed 8",hc::domainCap(hc::Domain::Seed)==8388608);
 ck("domain event 8",hc::domainCap(hc::Domain::EventQueue)==8388608);
 ck("domain capability 1",hc::domainCap(hc::Domain::Capability)==1048576);
 ck("domain gridinfo 1",hc::domainCap(hc::Domain::GridInfo)==1048576);
 ck("seed domain value 13",(int32_t)hc::Domain::Seed==13);
 // D-C503-5 Android vectors: >1MiB now proceeds
 ck("login >1MiB ok",accepts(200,ReplyKind::LoginXmlRpc,1200*1024,1200*1024));
 ck("seed >1MiB ok",accepts(200,ReplyKind::Seed,1200*1024,1200*1024));
 ck("event >1MiB ok",accepts(200,ReplyKind::EventQueue,1200*1024,1200*1024));
 ck("small >1MiB rejected",!accepts(200,ReplyKind::SmallCapability,1048577,1048577));
 ck("grid >1MiB rejected",!accepts(200,ReplyKind::GridInfo,1048577,1048577));
 // exact boundaries Android omitted
 ck("login exact cap",accepts(200,ReplyKind::LoginXmlRpc,kLoginCapBytes,kLoginCapBytes));
 ck("login cap+1 declared",verdict(200,ReplyKind::LoginXmlRpc,kLoginCapBytes+1,0)==Verdict::RejectDeclared);
 ck("login cap+1 streamed",verdict(200,ReplyKind::LoginXmlRpc,-1,kLoginCapBytes+1)==Verdict::RejectStreamed);
 ck("seed exact cap",accepts(200,ReplyKind::Seed,kSeedCapBytes,kSeedCapBytes));
 ck("seed cap+1",!accepts(200,ReplyKind::Seed,kSeedCapBytes+1,kSeedCapBytes+1));
 ck("event exact cap",accepts(200,ReplyKind::EventQueue,kEventQueueCapBytes,kEventQueueCapBytes));
 ck("event cap+1 streamed",verdict(200,ReplyKind::EventQueue,-1,kEventQueueCapBytes+1)==Verdict::RejectStreamed);
 ck("small exact cap",accepts(200,ReplyKind::SmallCapability,1048576,1048576));
 ck("zero body ok",accepts(200,ReplyKind::LoginXmlRpc,0,0));
 ck("unknown declared small ok",accepts(200,ReplyKind::Seed,-1,12345));
 ck("spoofed declared streamed catches",verdict(200,ReplyKind::Seed,10,kSeedCapBytes+1)==Verdict::RejectStreamed);
 ck("declared judged first",verdict(200,ReplyKind::Seed,kSeedCapBytes+1,kSeedCapBytes+1)==Verdict::RejectDeclared);
 // D-C503-4 error bodies 64KiB regardless
 ck("eff login 200",effectiveCap(200,ReplyKind::LoginXmlRpc)==16777216);
 ck("eff login 500",effectiveCap(500,ReplyKind::LoginXmlRpc)==65536);
 ck("eff seed 404",effectiveCap(404,ReplyKind::Seed)==65536);
 ck("eff event 502",effectiveCap(502,ReplyKind::EventQueue)==65536);
 ck("eff small 400",effectiveCap(400,ReplyKind::SmallCapability)==65536);
 ck("eff login 399",effectiveCap(399,ReplyKind::LoginXmlRpc)==16777216);
 ck("error body >64k rejected",!accepts(500,ReplyKind::LoginXmlRpc,65537,65537));
 ck("error body 64k ok",accepts(500,ReplyKind::LoginXmlRpc,65536,65536));
 // bounded reader integration (real HttpResponseCap reader)
 {std::istringstream in(std::string(1200*1024,'x'));
  auto v=hc::readBoundedBytes(in,1200*1024,capFor(ReplyKind::Seed));
  ck("reader seed >1MiB",(int64_t)v.size()==1200*1024);}
 {std::istringstream in(std::string(1048577,'x'));bool threw=false;
  try{hc::readBoundedBytes(in,1048577,capFor(ReplyKind::SmallCapability));}
  catch(const std::exception&){threw=true;}
  ck("reader small cap+1 throws",threw);}
 {std::istringstream in(std::string(2048,'x'));bool threw=false;
  try{hc::readBoundedBytes(in,kLoginCapBytes+1,capFor(ReplyKind::LoginXmlRpc));}
  catch(const std::exception&){threw=true;}
  ck("reader declared login cap+1 throws",threw);}
 // D-C503-6 translation
 ck("no auto retry",!autoRetryOnCapReject());
 ck("name login",std::strcmp(kindName(ReplyKind::LoginXmlRpc),"login")==0);
 ck("name seed",std::strcmp(kindName(ReplyKind::Seed),"seed")==0);
 ck("name event",std::strcmp(kindName(ReplyKind::EventQueue),"event-queue")==0);
 ck("reject msg cap",rejectMessage(ReplyKind::LoginXmlRpc,20000000).find("16777216")!=std::string::npos);
 ck("reject msg declared",rejectMessage(ReplyKind::Seed,9000000).find("9000000")!=std::string::npos);
 ck("reject msg unknown omits",rejectMessage(ReplyKind::Seed,-1).find("declared")==std::string::npos);
 // C ABI
 {int64_t v=0;ck("abi const login",lp_c503_caps_constant(0,&v)==LP_OK&&v==16777216);
  ck("abi const seed",lp_c503_caps_constant(1,&v)==LP_OK&&v==8388608);
  ck("abi const event",lp_c503_caps_constant(2,&v)==LP_OK&&v==8388608);
  ck("abi const small",lp_c503_caps_constant(3,&v)==LP_OK&&v==1048576);
  ck("abi const bad",lp_c503_caps_constant(99,&v)==LP_INVALID_ARGUMENT);
  ck("abi const null",lp_c503_caps_constant(0,nullptr)==LP_INVALID_ARGUMENT);}
 {const char*s=nullptr;ck("abi str",lp_c503_caps_string(1,&s)==LP_OK&&std::strcmp(s,"login_seed_caps_harness")==0);
  ck("abi str bad",lp_c503_caps_string(9,&s)==LP_INVALID_ARGUMENT);}
 {int32_t out=0;ck("abi decision login",lp_c503_caps_decision(0,0,0,0,&out)==LP_OK&&out==16777216);
  ck("abi decision seed",lp_c503_caps_decision(2,0,0,0,&out)==LP_OK&&out==8388608);
  ck("abi decision bad",lp_c503_caps_decision(9,0,0,0,&out)==LP_INVALID_ARGUMENT);}
 {int32_t out=0;ck("abi plan ok",lp_c503_caps_plan(1,1,1,1,1,1,1,1,1,1,&out)==LP_OK&&out==1);
  ck("abi plan missing",lp_c503_caps_plan(1,1,1,1,1,1,1,1,1,0,&out)==LP_OK&&out==0);}
 ck("planOk all",planOk(true,true,true,true,true,true,true,true,true,true));
 ck("planOk missing",!planOk(true,true,true,true,true,true,true,true,true,false));
 printf("login_seed_caps_harness: %s\n",fails?"FAIL":"PASS");
 return fails?1:0;
}
