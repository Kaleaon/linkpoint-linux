#include "linkpoint_linux/SharedStateRemainder.h"
#include "linkpoint_base.h"
#include <cstdio>
#include <string>
#include <vector>
static int ok=0,bad=0;
static void ck(const char*n,long long got,long long want){
  if(got==want){++ok;std::printf("[ok] %s\n",n);}
  else{++bad;std::printf("[FAIL] %s got %lld want %lld\n",n,got,want);}}
static void cks(const char*n,const std::string&got,const std::string&want){
  ck(n,got==want?1:0,1);}
int main(){
  using namespace linkpoint::sharedremainder;
  ck("pr",kPr,540);ck("cycle",kCycle,577);ck("files",kFiles,56);
  ck("adds",kAdditions,3696);ck("dels",kDeletions,488);
  ck("decisions",kDecisions,8);ck("offline tabs",kOfflineTabs,5);
  ck("linux min px",kLinuxMinPx,36);ck("android dp",kAndroidDp,48);
  cks("residents path",kResidentsRelPath,"local-grid/residents.properties");
  cks("oar filter",kOarFilter,"*.oar");
  cks("oar mime",kOarMime,"application/gzip");
  /* D1 offline tabs */
  ck("tab status",offlineTabKnown("status"),1);
  ck("tab account",offlineTabKnown("account"),1);
  ck("tab oar",offlineTabKnown("oar"),1);
  ck("tab assets",offlineTabKnown("assets"),1);
  ck("tab cache",offlineTabKnown("cache"),1);
  ck("tab bogus",offlineTabKnown("bogus"),0);
  cks("resolve default",resolveOfflineTab(""),"status");
  cks("resolve unknown",resolveOfflineTab("nope"),"status");
  cks("resolve oar",resolveOfflineTab("oar"),"oar");
  ck("refresh account",(long long)tabRefresh("account"),
     (long long)TabRefresh::Accounts);
  ck("refresh assets",(long long)tabRefresh("assets"),
     (long long)TabRefresh::Scene);
  ck("refresh cache",(long long)tabRefresh("cache"),
     (long long)TabRefresh::CacheOverview);
  ck("refresh status",(long long)tabRefresh("status"),
     (long long)TabRefresh::None);
  ck("refresh oar",(long long)tabRefresh("oar"),
     (long long)TabRefresh::None);
  ck("refresh unknown",(long long)tabRefresh("x"),
     (long long)TabRefresh::None);
  /* D2 delegation */
  ck("route hosting",(long long)accountRoute(true),
     (long long)AccountRoute::LiveServer);
  ck("route store",(long long)accountRoute(false),
     (long long)AccountRoute::StoreFile);
  ck("scene empty not hosting",sceneSnapshotEmpty(false),1);
  ck("scene live hosting",sceneSnapshotEmpty(true),0);
  ck("import applied hosting",(long long)importApply(true),
     (long long)OarApply::AppliedToScene);
  ck("import parsed not hosting",(long long)importApply(false),
     (long long)OarApply::ParsedNotApplied);
  ck("claim applied hosting",importNoticeMayClaimApplied(true),1);
  ck("claim applied not hosting",importNoticeMayClaimApplied(false),0);
  ck("export empty not hosting",exportIsEmptyRegion(false),1);
  ck("export labelled",exportMustLabelEmpty(false),1);
  ck("export not empty hosting",exportIsEmptyRegion(true),0);
  {OarWork w=oarStart();ck("oar working",w.working,1);
   cks("oar notice cleared",w.notice,"");
   ck("oar buttons disabled",oarButtonsEnabled(w),0);
   w.working=false;ck("oar buttons enabled",oarButtonsEnabled(w),1);}
  cks("import failure",oarFailureNotice(true,"bad tar"),
      "OAR import failed: bad tar");
  cks("export failure blank",oarFailureNotice(false,"  "),
      "OAR export failed: unknown error");
  /* D3 notices */
  cks("import notice",importNotice(2,5,"Dev Sandbox"),
      "Imported 2 prims (5 archive entries) from Dev Sandbox.");
  cks("import notice blank region",importNotice(0,0,""),
      "Imported 0 prims (0 archive entries) from \xE2\x80\x94.");
  cks("import notice negative",importNotice(-3,-1,"R"),
      "Imported 0 prims (0 archive entries) from R.");
  cks("bytes B",formatBytes(512),"512 B");
  cks("bytes KiB",formatBytes(1536),"1.5 KiB");
  cks("bytes MiB",formatBytes(3*1024*1024),"3.0 MiB");
  cks("bytes negative",formatBytes(-9),"0 B");
  cks("export notice",exportNotice(2,2048),
      "Exported 2 prims (2.0 KiB).");
  ck("clamp count",clampCount(-1),0);
  /* D4 account form */
  ck("password optional",passwordOptional(),1);
  ck("custom pw set",hasCustomPassword("secret"),1);
  ck("custom pw blank",hasCustomPassword("  "),0);
  ck("pw masked",passwordFieldMasked(),1);
  ck("pw cleared",passwordClearedAfterSubmit(),1);
  ck("hash not in ui",hashExposedToUi(),0);
  ck("malformed preserved",preserveMalformed(),1);
  ck("list refresh",listRefreshAfterCreateReset(),1);
  /* D5 notices */
  ck("sub im",noticesSubKnown("im"),1);
  ck("sub system",noticesSubKnown("system"),1);
  ck("sub bogus",noticesSubKnown("bogus"),0);
  cks("resolve im",resolveNoticesSub("im"),"im");
  cks("resolve unknown system",resolveNoticesSub("x"),"system");
  ck("im offer",noticeInTab(NoticeKind::Offer,"im"),1);
  ck("im web link",noticeInTab(NoticeKind::WebLink,"im"),1);
  ck("im alert no",noticeInTab(NoticeKind::SimulatorAlert,"im"),0);
  ck("sys alert",noticeInTab(NoticeKind::SimulatorAlert,"system"),1);
  ck("sys dialog",noticeInTab(NoticeKind::ScriptDialog,"system"),1);
  ck("sys permission",noticeInTab(NoticeKind::ScriptPermission,"system"),1);
  ck("sys offer no",noticeInTab(NoticeKind::Offer,"system"),0);
  ck("other nowhere im",noticeInTab(NoticeKind::Other,"im"),0);
  ck("other nowhere sys",noticeInTab(NoticeKind::Other,"system"),0);
  ck("group system only",groupNoticesShown("system"),1);
  ck("group not im",groupNoticesShown("im"),0);
  ck("mark all unread",markAllVisible(3),1);
  ck("mark all none",markAllVisible(0),0);
  ck("empty im",noticesEmptyShown(0,"im",5),1);
  ck("empty sys no group",noticesEmptyShown(0,"system",0),1);
  ck("empty sys with group",noticesEmptyShown(0,"system",2),0);
  ck("not empty filtered",noticesEmptyShown(1,"im",0),0);
  cks("empty key im",noticesEmptyKey("im"),"notices_empty_im");
  cks("empty key sys",noticesEmptyKey("system"),"notices_empty_system");
  /* D6 profile */
  ck("profile sub 2nd",profileSubKnown("2nd_life"),1);
  ck("profile sub picks",profileSubKnown("picks"),1);
  cks("profile default",resolveProfileSub(""),"2nd_life");
  cks("profile picks",resolveProfileSub("picks"),"picks");
  ck("fetch with self",profileFetchDue(true),1);
  ck("no fetch signed out",profileFetchDue(false),0);
  ck("picks loading",(long long)picksState(true,false,0),
     (long long)LoadState::Loading);
  ck("picks failed",(long long)picksState(false,true,0),
     (long long)LoadState::Failed);
  ck("picks empty",(long long)picksState(false,false,0),
     (long long)LoadState::Empty);
  ck("picks loaded",(long long)picksState(false,false,2),
     (long long)LoadState::Loaded);
  ck("failure not empty",failureShownAsEmpty(),0);
  ck("editor always",editorAlwaysAvailable(),1);
  {auto d=dedupePicks({"a","b","a","c","b"});
   ck("picks dedupe",(long long)d.size(),3);
   cks("picks order",d[1],"b");}
  /* D7 cache */
  ck("cache single source",cacheSingleSource(),1);
  ck("cache refresh entry",cacheRefreshOnEntry(),1);
  ck("clear confirm",clearNeedsConfirmation(),1);
  ck("clear enabled",clearEnabled(10),1);
  ck("clear disabled zero",clearEnabled(0),0);
  ck("sizes refresh",sizesRefreshAfterClear(),1);
  /* D8 registry + objectNames */
  {auto v=txSubViews();ck("tx subviews",(long long)v.size(),3);
   cks("tx all code",v[0].code,"01");
   cks("tx payments code",v[1].code,"02");
   cks("tx receipts code",v[2].code,"03");
   cks("tx receipts short",v[2].shortLabel,"RECEIPTS");
   cks("tx receipts id",v[2].id,"receipts");}
  cks("route cache",resolveRoute("CACHE"),"SCREEN_CACHE");
  cks("route notices",resolveRoute("NOTICES"),"SCREEN_NOTICES");
  cks("route profile",resolveRoute("PROFILE"),"SCREEN_PROFILE");
  cks("route unknown",resolveRoute("BOGUS"),"");
  {auto n=objectNames();ck("objectNames",(long long)n.size(),32);
   bool dup=false;
   for(size_t i=0;i<n.size();i++)for(size_t j=i+1;j<n.size();j++)
     if(std::string(n[i])==n[j])dup=true;
   ck("objectNames unique",dup?1:0,0);}
  ck("defects not copied",defectsNotCopied(),1);
  ck("plan ok",planOk(1,1,1,1,1,1,1,1,1,1),1);
  ck("plan bad",planOk(1,1,1,1,1,1,1,1,1,0),0);
  /* ABI */
  {int64_t v=0;ck("abi const rc",
     lp_c577_remainder_constant(0,&v)==LP_OK?1:0,1);
   ck("abi const cycle",v,577);
   const char*s=nullptr;
   ck("abi string rc",lp_c577_remainder_string(3,&s)==LP_OK?1:0,1);
   cks("abi string",s?s:"","SCREEN_CACHE");
   int32_t d=0;
   for(int k=0;k<4;k++){
     ck("abi decision rc",lp_c577_remainder_decision(k,&d)==LP_OK?1:0,1);
     ck("abi decision ok",d,1);}
   ck("abi decision bad",
     lp_c577_remainder_decision(9,&d)==LP_OK?1:0,0);
   int32_t p=0;
   ck("abi plan rc",
     lp_c577_remainder_plan(1,1,1,1,1,1,1,1,1,1,&p)==LP_OK?1:0,1);
   ck("abi plan ok",p,1);}
  std::printf("shared_state_remainder: %d ok, %d bad\n",ok,bad);
  return bad?1:0;
}
