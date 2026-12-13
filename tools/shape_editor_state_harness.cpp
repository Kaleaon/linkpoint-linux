/* Mirror cycle 531 harness: unified shape editor state. */
#include "linkpoint_linux/ShapeEditorState.h"
#include "linkpoint_base.h"
#include <cmath>
#include <cstdio>
#include <cstring>
using namespace linkpoint::shapeeditorstate;
static int fails=0;
static void ck(const char*n,bool ok){printf("[%s] %s\n",ok?"ok":"FAIL",n);if(!ok)fails++;}
static bool near(double a,double b){return std::fabs(a-b)<1e-6;}
static SliderSpec sp(int id,const char*label,const char*cat,const char*sex,int slot=0,int idx=-1){
  SliderSpec s;s.id=id;s.label=label;s.category=cat;s.sex=sex;s.slot=slot;s.paramIndex=idx;return s;}
int main(){
  ck("pr 379",kPr==379);
  ck("merge short",std::strcmp(kMergeShaShort,"531c9dc7")==0);
  ck("constants",kStandardParamCount==249&&kIdxMale==31&&kMaleParamId==80);
  ck("hover constants",kIdxHover==248&&kHoverParamId==11001);
  ck("plan ok",planOk(1,1,1,1,1,1,1,1,1,1)&&!planOk(1,1,1,1,1,1,1,1,1,0));
  /* sex */
  ck("male weight hi",isMaleWeight(0.5)&&isMaleWeight(1));
  ck("male weight lo",!isMaleWeight(0.49)&&!isMaleWeight(0));
  ck("male weight nan",!isMaleWeight(std::nan("")));
  std::vector<std::uint8_t> p(249,128);
  ck("byte 128 male",isMaleAvatar(p));
  p[31]=127; ck("byte 127 female",!isMaleAvatar(p));
  ck("short female",!isMaleAvatar({1,2,3}));
  ck("matches male",matchesSex("male",true)&&!matchesSex("male",false));
  ck("matches female",matchesSex("female",false)&&!matchesSex("female",true));
  ck("matches both empty",matchesSex("",true)&&matchesSex("",false));
  ck("matches both other",matchesSex("both",true)&&matchesSex("x",false));
  ck("matches case trim",matchesSex(" Male ",true));
  ck("caption male",std::strstr(sexFilterCaptionKey(true),"male_sliders")!=nullptr);
  ck("caption female",std::strstr(sexFilterCaptionKey(false),"female_sliders")!=nullptr);
  std::vector<SliderSpec> all={
    sp(1,"Height","Body",""),sp(2,"Breast Size","Body","female"),
    sp(3,"Package","Body","male"),sp(4,"Head Size","Head",""),
    sp(5,"Skin Tone","Skin","",1),sp(6,"Hover","Body","",0,248)};
  ck("filter male",filterSlidersForSex(all,true).size()==5);
  ck("filter female",filterSlidersForSex(all,false).size()==5);
  p[31]=255; ck("filter params male",filterSlidersForParams(all,p).size()==5);
  ck("slot sex shape male",slidersForSlotAndSex(all,0,true).size()==4);
  ck("slot sex skin",slidersForSlotAndSex(all,1,true).size()==1);
  /* visible */
  ck("visible shape body male",visibleSliders(all,0,"Body","",true).size()==3);
  ck("visible shape body female",visibleSliders(all,0,"Body","",false).size()==3);
  ck("visible shape head",visibleSliders(all,0,"Head","",true).size()==1);
  ck("visible nonshape all",visibleSliders(all,1,"Body","",true).size()==1);
  ck("visible query label",visibleSliders(all,0,"Head","breast",false).size()==1);
  ck("visible query sex filtered",visibleSliders(all,0,"Body","breast",true).empty());
  ck("visible query category",visibleSliders(all,0,"Head","body",true).size()==3);
  ck("visible query trim case",visibleSliders(all,0,"Head","  HOVER ",true).size()==1);
  ck("visible query blank spaces",visibleSliders(all,0,"Head","   ",true).size()==1);
  ck("visible unknown category",visibleSliders(all,0,"Nope","",true).empty());
  ck("grouped body",visibleGroupedSliders(all,0,"Body","",true)["Body"].size()==3);
  ck("grouped query",visibleGroupedSliders(all,0,"Head","body",true).size()==1);
  ck("grouped nonshape",visibleGroupedSliders(all,1,"Body","",true)["Skin"].size()==1);
  /* hover */
  std::vector<std::uint8_t> hp(249,128);
  ck("hover neutral 128",hoverHeightZ(hp)==0);
  hp[248]=127; ck("hover neutral 127",hoverHeightZ(hp)==0);
  hp[248]=255; ck("hover max",near(hoverHeightZ(hp),2.0));
  hp[248]=0; ck("hover min",near(hoverHeightZ(hp),-2.0));
  hp[248]=191; ck("hover mid hi",near(hoverHeightZ(hp),-2.0+191/255.0*4));
  ck("hover absent",hoverHeightZ({1,2})==0);
  hp[248]=255;
  auto hov=sp(11001,"Hover","Body","",0,248);
  ck("preview hover edit",near(resolvePreviewHoverHeight(hov,hp,{1,2,3}).z,2.0));
  ck("preview hover xy kept",resolvePreviewHoverHeight(hov,hp,{1,2,3}).x==1);
  auto other=sp(33,"Height","Body","",0,0);
  ck("preview other preserves",resolvePreviewHoverHeight(other,hp,{1,2,3}).z==3);
  ck("preview null recomputes",near(resolvePreviewHoverHeight(std::nullopt,hp,{1,2,3}).z,2.0));
  auto byId=sp(11001,"Hover","Body","",0,-1);
  ck("preview by id",near(resolvePreviewHoverHeight(byId,hp,{0,0,9}).z,2.0));
  auto plan=planShapePreview(true,true,other,hp,{1,2,3},5,7,true);
  ck("plan apply",plan.apply&&plan.authoritative&&plan.preserveTextureEntry);
  ck("plan versions",plan.appearanceVersion==5&&plan.cofVersion==7);
  ck("plan no self",!planShapePreview(false,true,other,hp,{},1,1,false).apply);
  ck("plan no prev hardened",!planShapePreview(true,false,other,hp,{},1,1,false).apply);
  /* can save */
  ck("save loaded dirty",canSaveWearableInPlace(LoadKind::Loaded,true,true,true,false,false));
  ck("save blocked failed",!canSaveWearableInPlace(LoadKind::LoadFailed,true,true,true,false,false));
  ck("save blocked loading",!canSaveWearableInPlace(LoadKind::Loading,true,true,true,false,false));
  ck("save blocked none",!canSaveWearableInPlace(LoadKind::None,true,true,true,false,false));
  ck("save blocked clean",!canSaveWearableInPlace(LoadKind::Loaded,false,true,true,false,false));
  ck("save blocked nomodify",!canSaveWearableInPlace(LoadKind::Loaded,true,false,true,false,false));
  ck("save blocked nocap",!canSaveWearableInPlace(LoadKind::Loaded,true,true,false,false,false));
  ck("save blocked saving",!canSaveWearableInPlace(LoadKind::Loaded,true,true,true,true,false));
  ck("save blocked sync",!canSaveWearableInPlace(LoadKind::Loaded,true,true,true,false,true));
  ck("copy enabled failed",canSaveAsCopy(LoadKind::LoadFailed,true,false));
  ck("copy blocked loading",!canSaveAsCopy(LoadKind::Loading,true,false));
  /* state hydration */
  EditorState st;
  ck("initial clean",!st.hasAnyDirty()&&!st.canRevert()&&!st.hydrated);
  ck("null appearance noop",!st.onAppearanceUpdate(std::nullopt,1).hydrated);
  ck("empty appearance noop",!st.onAppearanceUpdate(std::vector<std::uint8_t>{},1).hydrated);
  std::vector<std::uint8_t> inc(249,100); inc[31]=255;
  auto h=st.onAppearanceUpdate(inc,10);
  ck("hydrate",h.hydrated&&h.params[0]==100&&h.isMale()&&h.lastRevision==10);
  std::vector<std::uint8_t> inc2(249,50);
  auto h2=h.onAppearanceUpdate(inc2,11);
  ck("clean rehydrate",h2.params[0]==50&&h2.baseline[0]==50);
  ck("same revision noop",h.onAppearanceUpdate(inc2,10).params[0]==100);
  Wearable w{"shape",{{0,200},{31,255}}};
  auto edited=h.onWearableEdited(0,w,inc);
  ck("edited dirty",edited.hasAnyDirty()&&edited.isSlotDirty(0));
  ck("dirty blocks hydrate",edited.onAppearanceUpdate(inc2,12).params[0]==100);
  ck("active draft",edited.activeWearable(0)&&edited.activeWearable(0)->name=="shape");
  /* load lifecycle */
  auto loading=h.onWearableLoading(0);
  ck("loading state",loading.loadKind(0)==LoadKind::Loading);
  auto loaded=loading.onWearableLoaded(0,w);
  ck("loaded state",loaded.loadKind(0)==LoadKind::Loaded&&loaded.saved.count(0));
  ck("loaded params applied",loaded.params[0]==200&&loaded.baseline[0]==200);
  auto failed=loaded.onWearableLoadFailed(0,"grid 503");
  ck("failed state",failed.loadKind(0)==LoadKind::LoadFailed);
  ck("failed keeps saved hardened",failed.saved.count(0)==1);
  ck("failed clean draft dropped",failed.draft.count(0)==0);
  ck("failed banner",showLoadBanner(failed.loadKind(0))&&!showLoadBanner(LoadKind::Loaded));
  auto dirtyFailed=edited.onWearableLoadFailed(0,std::string(999,'x'));
  ck("failed dirty draft kept",dirtyFailed.draft.count(0)==1);
  ck("reason capped",dirtyFailed.loadStates.at(0).reason.size()==kMaxReason);
  auto dirtyLoaded=edited.onWearableLoaded(0,Wearable{"new",{{0,9}}});
  ck("loaded dirty draft preserved",dirtyLoaded.draft.at(0).name=="shape");
  ck("loaded dirty params preserved",dirtyLoaded.params[0]==100);
  /* save / discard / snapshot */
  auto two=edited.onWearableEdited(1,Wearable{"skin",{{5,7}}},inc);
  auto savedOne=two.onWearableSaved(0,w);
  ck("saved one still dirty",savedOne.hasAnyDirty()&&!savedOne.isSlotDirty(0)&&savedOne.isSlotDirty(1));
  ck("saved baseline held hardened",savedOne.baseline[0]==100);
  auto savedBoth=savedOne.onWearableSaved(1,Wearable{"skin",{{5,7}}});
  ck("saved both clean",!savedBoth.hasAnyDirty()&&savedBoth.baseline==savedBoth.params);
  auto discarded=two.onWearableDiscarded(0);
  ck("discard slot dirty cleared",!discarded.isSlotDirty(0)&&discarded.isSlotDirty(1));
  auto snap=two.restoreSlotSnapshot(0,std::nullopt,inc2,false);
  ck("snapshot restore",snap.params[0]==50&&!snap.isSlotDirty(0)&&snap.draft.count(0)==0);
  /* sync */
  auto syncing=edited.onSyncStarted();
  ck("sync pending",syncing.syncPending);
  ck("sync uploading keeps",syncing.onSyncStateChanged(SyncKind::Uploading).syncPending);
  ck("sync baking dirty kept",syncing.onSyncStateChanged(SyncKind::Baking).hasAnyDirty());
  auto synced=syncing.onSyncStateChanged(SyncKind::Succeeded);
  ck("sync succeeded clears",!synced.hasAnyDirty()&&!synced.syncPending&&synced.baseline==synced.params);
  ck("sync succeeded not pending noop",edited.onSyncStateChanged(SyncKind::Succeeded).hasAnyDirty());
  auto syncFailed=syncing.onSyncStateChanged(SyncKind::Failed);
  ck("sync failed preserves",syncFailed.hasAnyDirty()&&!syncFailed.syncPending);
  ck("sync idle clears pending hardened",!syncing.onSyncStateChanged(SyncKind::Idle).syncPending);
  ck("sync progress keys",showSyncProgress(SyncKind::Uploading)&&showSyncProgress(SyncKind::Baking)&&!showSyncProgress(SyncKind::Failed));
  ck("banner keys",std::strcmp(loadErrorBannerKey(),"appearance_load_error_banner")==0&&
     std::strcmp(loadRetryKey(),"appearance_load_retry_button")==0&&
     std::strcmp(syncRetryKey(),"shape_studio_sync_retry")==0);
  /* ABI */
  int64_t v=0; const char* s=nullptr; int32_t d=0;
  ck("abi constant",lp_c531_editor_constant(0,&v)==LP_OK&&v==379);
  ck("abi constant hover",lp_c531_editor_constant(3,&v)==LP_OK&&v==11001);
  ck("abi constant bad",lp_c531_editor_constant(99,&v)!=LP_OK);
  ck("abi string",lp_c531_editor_string(1,&s)==LP_OK&&std::strcmp(s,"shape_editor_state_harness")==0);
  ck("abi decision loaded",lp_c531_editor_decision(2,&d)==LP_OK&&d==1);
  ck("abi decision failed",lp_c531_editor_decision(3,&d)==LP_OK&&d==0);
  ck("abi plan",lp_c531_editor_plan(1,1,1,1,1,1,1,1,1,1,&d)==LP_OK&&d==1);
  printf(fails?"FAILURES %d\n":"ALL OK\n",fails);
  return fails?1:0;
}
