#include "linkpoint_linux/GridWebViewStorage.h"
#include "linkpoint_base.h"
#include <cstdio>
#include <string>
#include <vector>
static int ok=0,bad=0;
static void ck(const char*n,long long got,long long want){
 if(got==want){++ok;std::printf("[ok] %s\n",n);}
 else{++bad;std::printf("[FAIL] %s got %lld want %lld\n",n,got,want);}}
static void cks(const char*n,const std::string&got,
    const std::string&want){
 ck(n,got==want?1:0,1);
 if(got!=want)std::printf("  got %s want %s\n",
   got.c_str(),want.c_str());}
static bool has(const std::vector<
    linkpoint::gridwebstorage::Action>&a,
    linkpoint::gridwebstorage::Action x){
 for(auto v:a){if(v==x)return true;}
 return false;}
int main(){
 using namespace linkpoint::gridwebstorage;
 ck("pr",kPr,848);ck("cycle",kCycle,596);
 ck("files",kChangedFiles,11);ck("additions",kAdditions,875);
 ck("deletions",kDeletions,48);ck("decisions",kDecisions,8);
 ck("surfaces",kSurfaces,4);
 /* SHA-256 known answers (FIPS 180-4) */
 cks("sha256 empty",sha256Hex(""),
   "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855");
 cks("sha256 abc",sha256Hex("abc"),
   "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");
 /* D1 identity */
 cks("agni",profileNameForKey("agni"),"grid_agni");
 cks("aditi",profileNameForKey("aditi"),"grid_aditi");
 cks("osgrid",profileNameForKey("osgrid"),"grid_osgrid");
 cks("kitely",profileNameForKey("kitely"),"grid_kitely");
 cks("local",profileNameForKey("local"),"grid_local");
 cks("mock->local",profileNameForKey("mock"),"grid_local");
 cks("blank->default",profileNameForKey(""),"grid_default");
 cks("spaces->default",profileNameForKey("  "),"grid_default");
 cks("case/trim",profileNameForKey(" AGNI "),"grid_agni");
 cks("custom strict kept",sanitizeKey("custom_1234"),
   "custom_1234");
 ck("distinct grids distinct profiles",
   profileNameForKey("agni")!=profileNameForKey("osgrid"),1);
 auto unsafe1=sanitizeKey("../../etc/passwd");
 auto unsafe2=sanitizeKey("../../etc/shadow");
 ck("unsafe hashed strict",isStrictSegment(unsafe1),1);
 ck("unsafe no traversal",
   unsafe1.find('/')==std::string::npos&&
   unsafe1.find("..")==std::string::npos,1);
 ck("distinct unsafe distinct",unsafe1!=unsafe2,1);
 ck("unsafe deterministic",unsafe1==sanitizeKey("../../etc/passwd"),1);
 ck("unsafe length bounded",unsafe1.size()<=64,1);
 auto longKey=sanitizeKey(std::string(100,'a'));
 ck("overlong hashed strict",isStrictSegment(longKey),1);
 ck("overlong bounded",longKey.size()<=64,1);
 ck("isGrid agni",isGridProfileName("grid_agni"),1);
 ck("isGrid default",isGridProfileName("grid_default"),1);
 ck("isGrid custom",isGridProfileName("grid_custom_1234"),1);
 ck("isGrid bare prefix no",isGridProfileName("grid_"),0);
 ck("isGrid Default no",isGridProfileName("Default"),0);
 ck("isGrid other no",isGridProfileName("other_profile"),0);
 ck("isGrid traversal no",isGridProfileName("grid_../x"),0);
 ck("isGrid uppercase no",isGridProfileName("grid_AGNI"),0);
 ck("isGrid mock no",isGridProfileName("grid_mock"),0);
 ck("isGrid space no",isGridProfileName("grid_a b"),0);
 auto paths=profilePaths("/data","/cache","osgrid");
 cks("persistent path",paths.persistentDir,
   "/data/linkpoint/grids/osgrid/webengine");
 cks("cache path",paths.cacheDir,
   "/cache/linkpoint/grids/osgrid/webengine");
 cks("paths profile",paths.profile,"grid_osgrid");
 auto paths2=profilePaths("/data","/cache","agni");
 ck("paths isolated",paths.persistentDir!=paths2.persistentDir&&
   paths.cacheDir!=paths2.cacheDir,1);
 /* D2 attach before load */
 auto a1=planAttach(Surface::SharedMedia,"agni",true,true);
 ck("attach ready loads",a1.loadAllowed,1);
 ck("attach ready persistent",a1.offTheRecord,0);
 cks("attach profile",a1.profile,"grid_agni");
 auto a2=planAttach(Surface::GridSplash,"osgrid",false,true);
 ck("bind failure blocks load",a2.loadAllowed,0);
 cks("bind failure key",a2.errorKey,
   "web_storage_profile_unavailable");
 auto a3=planAttach(Surface::PlacesDestinations,"agni",
   false,false);
 ck("no webengine off-record loads",a3.loadAllowed,1);
 ck("no webengine off-record",a3.offTheRecord,1);
 auto a4=planAttach(Surface::MoreDestinations,"osgrid",
   true,true,"grid_agni");
 ck("rebind blocked",a4.loadAllowed,0);
 ck("rebind recreate",a4.recreate,1);
 auto a5=planAttach(Surface::SharedMedia,"agni",true,true,
   "grid_agni");
 ck("same profile reload ok",a5.loadAllowed,1);
 cks("object shared",surfaceObjectName(Surface::SharedMedia),
   "grid_webview_shared_media");
 cks("object splash",surfaceObjectName(Surface::GridSplash),
   "grid_webview_grid_splash");
 cks("object places",
   surfaceObjectName(Surface::PlacesDestinations),
   "grid_webview_places_destinations");
 cks("object more",surfaceObjectName(Surface::MoreDestinations),
   "grid_webview_more_destinations");
 /* D3 registry */
 Manager m("agni");
 uint64_t gen=m.generation();
 ck("attach v1",m.attach(1,"agni",gen),1);
 ck("attach v2 same grid",m.attach(2,"agni",gen),1);
 ck("attach v3 osgrid",m.attach(3,"osgrid",gen),1);
 ck("duplicate attach idempotent",m.attach(1,"agni",gen),1);
 ck("agni views",m.activeViews("agni"),2);
 ck("osgrid views",m.activeViews("osgrid"),1);
 ck("same view other grid rejected",m.attach(1,"osgrid",gen),0);
 ck("errors counted",m.errors(),1);
 auto dBad=m.detach(99,"agni");
 ck("unknown detach fails",dBad.ok,0);
 ck("unknown detach no delete",dBad.actions.empty(),1);
 auto dWrong=m.detach(3,"agni");
 ck("wrong-profile detach fails",dWrong.ok,0);
 ck("osgrid still live",m.activeViews("osgrid"),1);
 /* D5 delete deferred while live */
 auto del=m.deleteGrid("agni");
 ck("delete purges cookies",has(del.actions,Action::ClearCookies),1);
 ck("delete purges dom",has(del.actions,Action::ClearDomStorage),1);
 ck("delete purges cache",has(del.actions,Action::ClearHttpCache),1);
 ck("delete deferred live",has(del.actions,Action::DeferDelete),1);
 ck("delete not immediate",has(del.actions,Action::DeleteProfileDir),0);
 ck("pending deletion",m.pendingDeletion("agni"),1);
 auto d1=m.detach(1,"agni");
 ck("detach not last no delete",
   has(d1.actions,Action::DeleteProfileDir),0);
 ck("still pending",m.pendingDeletion("agni"),1);
 /* re-attach cancels pending delete */
 ck("reattach cancels",m.attach(4,"agni",gen),1);
 ck("pending cancelled",m.pendingDeletion("agni"),0);
 auto d2=m.detach(2,"agni");
 auto d4=m.detach(4,"agni");
 ck("last detach no delete after cancel",
   has(d4.actions,Action::DeleteProfileDir),0);
 /* delete again, now idle -> immediate */
 auto del2=m.deleteGrid("agni");
 ck("idle delete immediate",
   has(del2.actions,Action::DeleteProfileDir),1);
 ck("idle delete not deferred",has(del2.actions,Action::DeferDelete),0);
 ck("osgrid untouched by agni delete",m.activeViews("osgrid"),1);
 /* D5 clear-one keeps profile */
 auto clr=m.clearGrid("osgrid");
 ck("clear cookies",has(clr.actions,Action::ClearCookies),1);
 ck("clear dom",has(clr.actions,Action::ClearDomStorage),1);
 ck("clear cache",has(clr.actions,Action::ClearHttpCache),1);
 ck("clear never deletes",
   has(clr.actions,Action::DeleteProfileDir),0);
 ck("clear never defers",has(clr.actions,Action::DeferDelete),0);
 ck("clear no legacy",has(clr.actions,Action::ClearLegacyDefault),0);
 /* D4 switch generation + preservation */
 Manager m2("agni");
 uint64_t g1=m2.generation();
 ck("m2 attach",m2.attach(10,"agni",g1),1);
 uint64_t g2=m2.onGridSwitched("osgrid");
 ck("generation bumps",g2==g1+1,1);
 cks("active switched",m2.activeKey(),"osgrid");
 ck("stale attach rejected",m2.attach(11,"osgrid",g1),0);
 ck("fresh attach ok",m2.attach(11,"osgrid",g2),1);
 ck("previous grid views preserved",m2.activeViews("agni"),1);
 uint64_t g3=m2.onGridSwitched("agni");
 ck("switch back generation",g3==g2+1,1);
 ck("both preserved",m2.activeViews("agni")==1&&
   m2.activeViews("osgrid")==1,1);
 /* D6 clear-all scope */
 Manager m3("agni");
 uint64_t gm=m3.generation();
 m3.attach(20,"agni",gm);
 auto all=m3.clearAll({"grid_agni","grid_osgrid",
   "grid_custom_1234","Default","unrelated","grid_",
   "grid_../evil","grid_agni"});
 ck("clear-all count",all.size(),4); /* 3 grid + legacy */
 cks("clear-all sorted 0",all[0].profile,"grid_agni");
 cks("clear-all sorted 1",all[1].profile,"grid_custom_1234");
 cks("clear-all sorted 2",all[2].profile,"grid_osgrid");
 cks("clear-all legacy last",all[3].profile,"Default");
 ck("active deferred",has(all[0].actions,Action::DeferDelete),1);
 ck("idle deleted",has(all[1].actions,Action::DeleteProfileDir),1);
 ck("idle2 deleted",has(all[2].actions,Action::DeleteProfileDir),1);
 ck("legacy cleared once",
   has(all[3].actions,Action::ClearLegacyDefault),1);
 ck("pending after clear-all",m3.pendingDeletion("agni"),1);
 auto d20=m3.detach(20,"agni");
 ck("detach emits deferred delete",
   has(d20.actions,Action::DeleteProfileDir),1);
 ck("pending consumed",m3.pendingDeletion("agni"),0);
 /* D7 fallback scoped */
 auto fb=m3.fallbackPurge("kitely");
 ck("fallback purge action",has(fb.actions,Action::PurgeFallback),1);
 ck("fallback no legacy",has(fb.actions,Action::ClearLegacyDefault),0);
 ck("fallback no delete dir",
   has(fb.actions,Action::DeleteProfileDir),0);
 cks("fallback profile",fb.profile,"grid_kitely");
 /* ABI */
 int64_t vv=0;int32_t dd=0;const char*s=nullptr;
 ck("abi const pr",lp_c596_gridwebstorage_constant(0,&vv)==LP_OK&&vv==848,1);
 ck("abi const cycle",lp_c596_gridwebstorage_constant(1,&vv)==LP_OK&&vv==596,1);
 ck("abi const files",lp_c596_gridwebstorage_constant(2,&vv)==LP_OK&&vv==11,1);
 ck("abi const bad",lp_c596_gridwebstorage_constant(99,&vv)!=LP_OK,1);
 ck("abi const null",lp_c596_gridwebstorage_constant(0,nullptr)!=LP_OK,1);
 ck("abi string hdr",lp_c596_gridwebstorage_string(0,&s)==LP_OK&&
   std::string(s).find("GridWebViewStorage.h")!=std::string::npos,1);
 ck("abi string bad",lp_c596_gridwebstorage_string(99,&s)!=LP_OK,1);
 for(int kind=0;kind<4;++kind){
   char nm[32];std::snprintf(nm,sizeof nm,"abi decision %d",kind);
   ck(nm,lp_c596_gridwebstorage_decision(kind,&dd)==LP_OK&&dd==1,1);}
 ck("abi decision bad",lp_c596_gridwebstorage_decision(9,&dd)!=LP_OK,1);
 ck("abi plan all",lp_c596_gridwebstorage_plan(
   1,1,1,1,1,1,1,1,1,1,&dd)==LP_OK&&dd==1,1);
 ck("abi plan missing",lp_c596_gridwebstorage_plan(
   1,1,1,1,1,1,1,1,1,0,&dd)==LP_OK&&dd==0,1);
 ck("planOk",planOk(1,1,1,1,1,1,1,1,1,1),1);
 ck("defects not copied",defectsNotCopied(),1);
 /* c624 known registry + orphan reconcile, no pending gate */
 {Manager m("agni");m.seedKnownGridKeys({"agni","osgrid"," AGNI "});
  ck("c624 seed dedupes",(long long)m.knownGridKeys().size(),2);
  ck("c624 seed sorted",m.knownGridKeys()[0]=="agni"&&
     m.knownGridKeys()[1]=="osgrid",1);
  ck("c624 attach osgrid",m.attach(1,"osgrid",m.generation()),1);
  auto del=m.deleteGrid("osgrid");
  ck("c624 live delete deferred",has(del.actions,Action::DeferDelete),1);
  ck("c624 live known kept",m.isKnownGrid("osgrid"),1);
  auto out=m.reconcileOrphans({"grid_agni","grid_osgrid","grid_foreign"});
  ck("c624 reconcile one",(long long)out.size(),1);
  cks("c624 reconcile agni",out.empty()?"":out[0].profile,"grid_agni");
  ck("c624 reconcile delete action",
     !out.empty()&&has(out[0].actions,Action::DeleteProfileDir),1);
  ck("c624 agni no longer known",m.isKnownGrid("agni"),0);
  ck("c624 live osgrid untouched",m.isKnownGrid("osgrid"),1);
  ck("c624 reconcile idempotent",
     (long long)m.reconcileOrphans({"grid_agni"}).size(),0);
  auto d=m.detach(1,"osgrid");
  ck("c624 detach completes delete",
     has(d.actions,Action::DeleteProfileDir),1);
  ck("c624 osgrid known removed",m.isKnownGrid("osgrid"),0);}
 {Manager m("agni");m.seedKnownGridKeys({"kitely"});
  auto out=m.reconcileOrphans({"grid_foreign"});
  ck("c624 foreign untouched",(long long)out.size(),0);
  ck("c624 undiscovered stays known",m.isKnownGrid("kitely"),1);
  auto out2=m.reconcileOrphans({"grid_kitely"});
  ck("c624 later sweep deletes",(long long)out2.size(),1);}
 {Manager m("agni");
  ck("c624 attach registers known",
     m.attach(7,"aditi",m.generation())&&m.isKnownGrid("aditi"),1);
  m.clearGrid("aditi");
  ck("c624 clear keeps known",m.isKnownGrid("aditi"),1);
  m.detach(7,"aditi");
  auto out=m.reconcileOrphans({"grid_aditi"});
  ck("c624 known non-live present deletes",
     (long long)out.size(),1);}
 ck("c624 orphanReconcileOk",orphanReconcileOk(),1);
 {int64_t cv=0;ck("c624 abi constant",
   lp_c624_deadlineorphan_constant(1,&cv)==LP_OK&&cv==624,1);}
 {int32_t dv=0;ck("c624 abi decision2",
   lp_c624_deadlineorphan_decision(2,&dv)==LP_OK&&dv==1,1);}
 std::printf("grid_webview_storage: %d ok, %d bad\n",ok,bad);
 return bad?1:0;
}
