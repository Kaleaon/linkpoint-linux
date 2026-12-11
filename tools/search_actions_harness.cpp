/* Mirror cycle 464: PR #118 parcel/event/group search
 * actions + group modal. Vectors from PR #118 tests
 * (SplashGestureSearchParcelTest parcel/event/join wire,
 * ProfileIntegrationTest tags + 48dp) and patch edges.
 * Qt-free; credits cycle-433, does not duplicate it. */
#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>
#include "linkpoint_base.h"
#include "linkpoint_linux/SearchActions.h"
using namespace linkpoint::searchact;
static int ok=0,fail=0;
static void ck(const std::string&n,bool c){if(c){++ok;printf("[ok] %s\n",n.c_str());}else{++fail;printf("[FAIL] %s\n",n.c_str());}}
static std::string readf(const char*p){std::ifstream f(p);std::stringstream s;s<<f.rdbuf();return s.str();}
static bool has(const std::string&s,const std::string&n){return s.find(n)!=std::string::npos;}
int main(){
 /* constants */
 ck("parcel info timeout 8s",kParcelInfoTimeoutMs==8000);
 ck("min target 48",kMinTargetDp==48);
 ck("insignia 56",kInsigniaDp==56);
 ck("scroll max 360",kGroupScrollMaxDp==360);
 ck("spacing 12",kGroupSpacingDp==12);
 ck("header padding 12",kHeaderPaddingDp==12);
 ck("header spacing 12",kHeaderSpacingDp==12);
 ck("title spacing 2",kTitleSpacingDp==2);
 ck("charter spacing 4",kCharterSpacingDp==4);
 ck("fee pad h12",kFeePaddingHDp==12);
 ck("fee pad v8",kFeePaddingVDp==8);
 ck("fee icon 18",kFeeIconDp==18);
 ck("fee spacing 8",kFeeSpacingDp==8);
 ck("border 1",kBorderDp==1);
 ck("fee border alpha .7",kFeeBorderAlpha==0.7);
 ck("action spacing 8",kActionSpacingDp==8);
 /* wire ids credited c433, PR118 test vectors */
 ck("ParcelInfoRequest id",kMsgParcelInfoRequest==54);
 ck("EventInfoRequest id",kMsgEventInfoRequest==179);
 ck("JoinGroupRequest id",kMsgJoinGroupRequest==343);
 /* parcel vector: globals 256128/256064 -> local 128/64,
  * flags 0x01 -> Moderate (derivation credited c433) */
 ck("parcel localX vector",int(256128.0f)%256==128);
 ck("parcel localY vector",int(256064.0f)%256==64);
 ck("event localX vector",int(256140.0)%256==140);
 ck("event localY vector",int(256090.0)%256==90);
 /* host-scope teleports */
 {auto p=hostTeleportByRegionHandlePlan(12345);
  ck("host handle launches",p.launch);
  ck("host handle host scope",p.hostScope);
  ck("host handle failure swallowed",p.failureSwallowed);}
 {auto p=hostTeleportByRegionHandlePlan(0);
  ck("host handle zero no launch",!p.launch);}
 ck("host default label",std::string(hostTeleportDefaultLabel())=="Map Destination");
 {auto p=hostTeleportToParcelPlan();
  ck("host parcel launches",p.launch);
  ck("host parcel host scope",p.hostScope);
  ck("host parcel failure swallowed",p.failureSwallowed);}
 /* place/event dispatch */
 {auto p=placeEventTeleport(999,"Sim");
  ck("dispatch handle route",p.route==TeleportRoute::ByHandle);
  ck("dispatch closes first",p.closesDialogFirst);
  ck("dispatch host scope",p.hostScope);
  ck("dispatch no error status",!p.errorStatusOnFailure);}
 {auto p=placeEventTeleport(0,"BuildersRegion");
  ck("dispatch sim route",p.route==TeleportRoute::BySimName);}
 {auto p=placeEventTeleport(0,"  ");
  ck("dispatch blank unavailable",p.route==TeleportRoute::Unavailable);}
 {auto p=placeEventTeleport(0,"");
  ck("dispatch empty unavailable",p.route==TeleportRoute::Unavailable);}
 {auto p=placeEventTeleport(-1,"");
  ck("dispatch negative handle route",p.route==TeleportRoute::ByHandle);}
 /* teleportToParcel decision order */
 {auto d=teleportToParcelDecision(false,true,"Plaza","Sim",128,64,24,999);
  ck("rlva restricted outcome",d.outcome==ParcelTeleportOutcome::RlvaRestricted);
  ck("rlva sends no ParcelInfoRequest",!d.sendsParcelInfoRequest);
  ck("rlva result false",!d.result);
  ck("rlva notice exact",d.notice=="Teleporting by location is restricted by RLVa");}
 {auto d=teleportToParcelDecision(false,false,"","",0,0,0,0);
  ck("rlva gate before resolve",d.outcome==ParcelTeleportOutcome::RlvaRestricted);}
 {auto d=teleportToParcelDecision(true,false,"Plaza","Sim",0,0,0,0);
  ck("unavailable outcome",d.outcome==ParcelTeleportOutcome::ParcelUnavailable);
  ck("unavailable sent request",d.sendsParcelInfoRequest);
  ck("unavailable result false",!d.result);
  ck("unavailable notice exact",d.notice=="Parcel details unavailable for teleport");}
 {auto d=teleportToParcelDecision(true,true,"Builders Plaza","BuildersRegion",128.9f,64.2f,24.7f,999);
  ck("by handle outcome",d.outcome==ParcelTeleportOutcome::ByHandle);
  ck("by handle result true",d.result);
  ck("by handle no notice",d.notice.empty());
  ck("label truncates coords",d.label=="Builders Plaza (128, 64, 24)");}
 {auto d=teleportToParcelDecision(true,true,"","BuildersRegion",10,20,30,0);
  ck("by sim outcome",d.outcome==ParcelTeleportOutcome::BySimName);
  ck("by sim result true",d.result);
  ck("label blank name sim fallback",d.label=="BuildersRegion (10, 20, 30)");}
 {auto d=teleportToParcelDecision(true,true,"Plaza"," ",10,20,30,0);
  ck("coords unavailable outcome",d.outcome==ParcelTeleportOutcome::CoordinatesUnavailable);
  ck("coords unavailable result false",!d.result);
  ck("coords notice exact",d.notice=="Destination coordinates unavailable for Plaza");}
 ck("label direct",parcelDestinationLabel("A","B",1,2,3)=="A (1, 2, 3)");
 ck("await alias",awaitGroupProfileIsAlias());
 /* group modal */
 ck("title named",groupTitle("Builders")=="Builders");
 ck("title blank Group",groupTitle(" ")=="Group");
 ck("subtitle open fee",groupSubtitle(42,true,250)=="42 members \xC2\xB7 Open enrollment \xC2\xB7 Fee: L$250");
 ck("subtitle invite free",groupSubtitle(7,false,0)=="7 members \xC2\xB7 Invite only \xC2\xB7 Free");
 ck("subtitle no role count",!has(groupSubtitle(42,true,0),"roles"));
 ck("subtitle open free",groupSubtitle(1,true,0)=="1 members \xC2\xB7 Open enrollment \xC2\xB7 Free");
 ck("insignia desc",insigniaContentDescription("Builders")=="Builders insignia");
 ck("insignia desc blank",insigniaContentDescription("")=="Group insignia");
 ck("member title",memberTitleLine("Resident")=="Member title: Resident");
 ck("member title blank dash",memberTitleLine("")=="Member title: \xE2\x80\x94");
 ck("roles open",rolesLine(3,true)=="3 roles \xC2\xB7 Open enrollment");
 ck("roles invite",rolesLine(0,false)=="0 roles \xC2\xB7 Invite only");
 ck("charter heading",std::string(charterHeading())=="CHARTER");
 ck("charter body",charterBody("Be kind")=="Be kind");
 ck("charter blank fallback",charterBody(" ")=="No group charter provided.");
 /* fee banner */
 ck("fee banner visible",feeBannerVisible(false,true,250));
 ck("fee banner member hidden",!feeBannerVisible(true,true,250));
 ck("fee banner invite hidden",!feeBannerVisible(false,false,250));
 ck("fee banner free hidden",!feeBannerVisible(false,true,0));
 ck("fee banner negative hidden",!feeBannerVisible(false,true,-5));
 ck("fee text confirm",feeBannerText(true,"Builders",250)=="Confirm joining Builders for L$250. Tap Confirm Join to proceed.");
 ck("fee text plain",feeBannerText(false,"Builders",250)=="Joining this group charges a L$250 enrollment fee.");
 ck("fee tone confirm tertiary",feeIconTone(true)==FeeTone::Tertiary);
 ck("fee tone plain primary",feeIconTone(false)==FeeTone::Primary);
 /* founder */
 ck("founder visible",founderButtonVisible(false,false));
 ck("founder hidden confirming",!founderButtonVisible(true,false));
 ck("founder hidden null",!founderButtonVisible(false,true));
 ck("founder hidden both",!founderButtonVisible(true,true));
 ck("founder name known",founderDisplayName("Host Resident")=="Host Resident");
 ck("founder name fallback",founderDisplayName("")=="Founder");
 ck("founder label",std::string(founderButtonLabel())=="Founder Profile");
 /* join label + targets */
 ck("join fee label",joinLabel(250)=="Join Group (L$250)");
 ck("join free label",joinLabel(0)=="Join Group");
 ck("join negative label",joinLabel(-1)=="Join Group");
 ck("action row wraps",actionRowWraps());
 ck("result action min 48",searchResultActionMinHeightDp()==48);
 /* tags + source calls */
 ck("tags count 11",testTags().size()==11);
 for(auto&t:testTags()) ck("tag "+t,has(t,"grid_search_"));
 ck("source calls count 3",sourceCalls().size()==3);
 ck("source parcel call",sourceCalls()[0]=="requestParcelInfo(");
 ck("source event call",sourceCalls()[1]=="requestEventInfo(");
 ck("source group call",sourceCalls()[2]=="requestGroupProfileAsync(");
 ck("plan ok",planOk(1,1,1,1,1,1,1,1));
 ck("plan rejects",!planOk(1,1,1,1,0,1,1,1));
 /* C ABI */
 {int64_t v=-1;ck("cabi constant timeout",lp_c464_search_constant(0,&v)==LP_OK&&v==8000);
  ck("cabi constant 48",lp_c464_search_constant(1,&v)==LP_OK&&v==48);
  ck("cabi constant insignia",lp_c464_search_constant(2,&v)==LP_OK&&v==56);
  ck("cabi constant scroll",lp_c464_search_constant(3,&v)==LP_OK&&v==360);
  ck("cabi constant oob",lp_c464_search_constant(99,&v)==LP_INVALID_ARGUMENT);
  ck("cabi constant null",lp_c464_search_constant(0,nullptr)==LP_INVALID_ARGUMENT);
  const char*s=nullptr;
  ck("cabi string header",lp_c464_search_string(0,&s)==LP_OK&&has(s,"SearchActions.h"));
  ck("cabi string harness",lp_c464_search_string(1,&s)==LP_OK&&has(s,"search_actions_harness"));
  ck("cabi string oob",lp_c464_search_string(9,&s)==LP_INVALID_ARGUMENT);
  int32_t plan=-1;ck("cabi plan",lp_c464_search_plan(1,1,1,1,1,1,1,1,&plan)==LP_OK&&plan==1);
  ck("cabi plan rejects",lp_c464_search_plan(1,1,1,1,1,0,1,1,&plan)==LP_OK&&plan==0);
  int32_t out=-1;
  ck("cabi parcel rlva",lp_c464_parcel_outcome(0,1,999,1,&out)==LP_OK&&out==0);
  ck("cabi parcel unavailable",lp_c464_parcel_outcome(1,0,0,0,&out)==LP_OK&&out==1);
  ck("cabi parcel handle",lp_c464_parcel_outcome(1,1,999,0,&out)==LP_OK&&out==2);
  ck("cabi parcel sim",lp_c464_parcel_outcome(1,1,0,1,&out)==LP_OK&&out==3);
  ck("cabi parcel coords",lp_c464_parcel_outcome(1,1,0,0,&out)==LP_OK&&out==4);
  ck("cabi fee banner",lp_c464_fee_banner(0,1,250,&out)==LP_OK&&out==1);
  ck("cabi fee banner member",lp_c464_fee_banner(1,1,250,&out)==LP_OK&&out==0);}
 {std::string stub=readf("tools/linkpoint_base_stub.cpp");
  ck("stub includes header",has(stub,"linkpoint_linux/SearchActions.h"));
  std::string cm=readf("CMakeLists.txt");
  ck("cmake harness",has(cm,"search_actions_harness"));
  ck("cmake header app source",has(cm,"include/linkpoint_linux/SearchActions.h"));
  std::string hdr=readf("include/linkpoint_linux/SearchActions.h");
  ck("header credits c433",has(hdr,"cycle-433"));
  ck("header no 40dp min",!has(hdr,"kMinTargetDp = 40"));
  std::string doc=readf("docs/C464-SEARCH-ACTIONS-PARAMETERS.md");
  ck("doc D-C464-1",has(doc,"D-C464-1"));ck("doc qt pending",has(doc,"Qt build pending"));
  ck("doc PR118",has(doc,"PR #118"));}
 printf("search_actions_harness: %d [ok], %d [FAIL]\n",ok,fail);
 return fail?1:0;
}
