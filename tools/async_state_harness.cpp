#include "linkpoint_linux/AsyncState.h"
#include "linkpoint_base.h"
#include <cstdio>
#include <string>
static int ok=0,bad=0;
static void ck(const char*n,long long got,long long want){
  if(got==want){++ok;std::printf("[ok] %s\n",n);}
  else{++bad;std::printf("[FAIL] %s got %lld want %lld\n",n,got,want);}}
static void cks(const char*n,const std::string&got,const std::string&want){
  ck(n,got==want?1:0,1);}
int main(){
  using namespace linkpoint::asyncstate;
  ck("pr",kPr,523); ck("cycle",kCycle,571);
  ck("load states",kLoadStateCount,6); ck("action states",kActionStateCount,4);
  ck("workflows",kWorkflowCount,6); ck("grid tabs",kGridTabCount,6);
  ck("timeout ms",(long long)kGridSearchTimeoutMs,8000);
  ck("min target",kMinActionTargetPx,48); ck("icon px",kFailureIconPx,20);
  ck("strings",kNewStringCount,19); ck("locales",kLocaleCount,9);
  ck("attach sites",kAttachCallSites,3); ck("ao pickers",kAoPickerCount,2);
  /* D1 state families */
  const LoadState loads[]={LoadState::Idle,LoadState::Loading,
    LoadState::Loaded,LoadState::Empty,LoadState::TimedOut,LoadState::Error};
  const char* lnames[]={"idle","loading","loaded","empty","timed_out","error"};
  for(int i=0;i<6;i++)cks("load name",loadStateName(loads[i]),lnames[i]);
  const ActionState acts[]={ActionState::Idle,ActionState::Running,
    ActionState::Success,ActionState::Error};
  const char* anames[]={"idle","running","success","error"};
  for(int i=0;i<4;i++)cks("action name",actionStateName(acts[i]),anames[i]);
  ck("terminal loaded",isLoadTerminal(LoadState::Loaded),1);
  ck("terminal empty",isLoadTerminal(LoadState::Empty),1);
  ck("terminal timeout",isLoadTerminal(LoadState::TimedOut),1);
  ck("terminal error",isLoadTerminal(LoadState::Error),1);
  ck("not terminal idle",isLoadTerminal(LoadState::Idle),0);
  ck("not terminal loading",isLoadTerminal(LoadState::Loading),0);
  ck("retry timeout",loadShowsRetry(LoadState::TimedOut),1);
  ck("retry error",loadShowsRetry(LoadState::Error),1);
  ck("no retry empty",loadShowsRetry(LoadState::Empty),0);
  ck("no retry loaded",loadShowsRetry(LoadState::Loaded),0);
  ck("content loaded",loadShowsContent(LoadState::Loaded),1);
  ck("no content empty",loadShowsContent(LoadState::Empty),0);
  ck("banner success",actionShowsBanner(ActionState::Success),1);
  ck("banner error",actionShowsBanner(ActionState::Error),1);
  ck("no banner idle",actionShowsBanner(ActionState::Idle),0);
  ck("no banner running",actionShowsBanner(ActionState::Running),0);
  ck("action retry error",actionShowsRetry(ActionState::Error),1);
  ck("no action retry success",actionShowsRetry(ActionState::Success),0);
  ck("spinner running",actionShowsSpinner(ActionState::Running),1);
  ck("no spinner success",actionShowsSpinner(ActionState::Success),0);
  cks("msg primary",resolveMessage("  hi ","ov","fb"),"hi");
  cks("msg override",resolveMessage("  "," ov ","fb"),"ov");
  cks("msg fallback trimmed",resolveMessage("",""," fb "),"fb");
  cks("msg all blank default",resolveMessage(" ",""," "),
      "async_state_error_default");
  cks("trim",trim("\t x y \n"),"x y");
  cks("trim blank",trim("   "),"");
  cks("default empty",defaultMessageKey(LoadState::Empty),
      "async_state_empty_default");
  cks("default timeout",defaultMessageKey(LoadState::TimedOut),
      "async_state_timeout_default");
  cks("default error",defaultMessageKey(LoadState::Error),
      "async_state_error_default");
  cks("default loaded none",defaultMessageKey(LoadState::Loaded),"");
  /* D2 grid search */
  const GridTab tabs[]={GridTab::Places,GridTab::LandSales,GridTab::People,
    GridTab::Events,GridTab::Groups,GridTab::Classifieds};
  const char* tnames[]={"places","land_sales","people","events","groups",
    "classifieds"};
  for(int i=0;i<6;i++)cks("tab name",gridTabName(tabs[i]),tnames[i]);
  GridSearchSnapshot s=onSearchStart(GridTab::People);
  ck("start searching",s.searching,1); ck("start not searched",s.hasSearched,0);
  ck("start not timed out",s.timedOut,0);
  ck("resolve loading",resolveGridSearch(s,GridTab::People).state==
     LoadState::Loading,1);
  ck("resolve tab mismatch idle",resolveGridSearch(s,GridTab::Places).state==
     LoadState::Idle,1);
  GridSearchSnapshot stale=s; stale.itemCount=5;
  ck("loading stale flagged",resolveGridSearch(stale,GridTab::People)
     .staleItems,1);
  ck("timeout at 8000",timeoutMarksTimedOut(true,true,8000),1);
  ck("no timeout 7999",timeoutMarksTimedOut(true,true,7999),0);
  ck("no timeout other query",timeoutMarksTimedOut(false,true,9000),0);
  ck("no timeout not searching",timeoutMarksTimedOut(true,false,9000),0);
  GridSearchSnapshot to=s; to.searching=false; to.hasSearched=true;
  to.timedOut=true;
  ck("resolve timed out",resolveGridSearch(to,GridTab::People).state==
     LoadState::TimedOut,1);
  GridSearchSnapshot toStale=to; toStale.itemCount=3;
  ResolvedLoad r=resolveGridSearch(toStale,GridTab::People);
  ck("timeout not masked by stale",r.state==LoadState::TimedOut,1);
  ck("timeout stale flagged",r.staleItems,1);
  for(auto t:tabs){GridSearchSnapshot q=onSearchStart(t);
    q.timedOut=true; q=onDirReply(q,2);
    ck("reply clears timeout",q.timedOut,0);
    ck("reply searched",q.hasSearched,1);
    ck("reply not searching",q.searching,0);
    ck("reply loaded",resolveGridSearch(q,t).state==LoadState::Loaded,1);}
  GridSearchSnapshot empty=onDirReply(onSearchStart(GridTab::Groups),0);
  ck("resolve empty",resolveGridSearch(empty,GridTab::Groups).state==
     LoadState::Empty,1);
  GridSearchSnapshot idle; idle.tab=GridTab::Events;
  ck("resolve idle",resolveGridSearch(idle,GridTab::Events).state==
     LoadState::Idle,1);
  cks("grid timeout key",gridTimeoutKey(),"grid_search_timed_out");
  cks("grid failed key",gridFailedKey(),"grid_search_failed");
  /* D3 profile */
  ck("profile start idle",profileLoadShouldStart(LoadState::Idle),1);
  ck("profile start error retry",profileLoadShouldStart(LoadState::Error),1);
  ck("profile no start loaded",profileLoadShouldStart(LoadState::Loaded),0);
  ck("profile no start empty cached",profileLoadShouldStart(LoadState::Empty),0);
  ck("profile no start loading",profileLoadShouldStart(LoadState::Loading),0);
  ck("profile success empty",profileOnSuccess(0)==LoadState::Empty,1);
  ck("profile success loaded",profileOnSuccess(4)==LoadState::Loaded,1);
  ck("profile failure error not empty",profileOnFailure()==LoadState::Error,1);
  ck("profile cancel keeps loading",
     profileOnCancelled(LoadState::Loading)==LoadState::Loading,1);
  ck("profile cancel keeps idle",
     profileOnCancelled(LoadState::Idle)==LoadState::Idle,1);
  cks("picks key",profileFailureKey(ProfileTab::Picks),
      "profile_picks_load_failed");
  cks("classifieds key",profileFailureKey(ProfileTab::Classifieds),
      "profile_classifieds_load_failed");
  cks("notes key",profileFailureKey(ProfileTab::Notes),
      "profile_notes_load_failed");
  cks("about key default",profileFailureKey(ProfileTab::About),
      "async_state_error_default");
  /* D4 voice */
  ck("voice failure error",voiceOnFailure()==ActionState::Error,1);
  ck("voice dismiss idle",voiceOnDismiss()==ActionState::Idle,1);
  cks("mute key",voiceFailureKey(VoiceAction::MuteAll),
      "voice_moderation_mute_all_failed");
  cks("unmute key",voiceFailureKey(VoiceAction::UnmuteAll),
      "voice_moderation_unmute_all_failed");
  cks("call key",voiceFailureKey(VoiceAction::StartImCall),
      "voice_call_start_failed");
  /* D5 inventory */
  ck("sheet stays open error",propertiesSheetStaysOpen(ActionState::Error),1);
  ck("sheet stays open running",propertiesSheetStaysOpen(ActionState::Running),1);
  ck("sheet closes success",propertiesSheetStaysOpen(ActionState::Success),0);
  ck("bool ok success",boolActionFeedback(true)==ActionState::Success,1);
  ck("bool false error",boolActionFeedback(false)==ActionState::Error,1);
  cks("attach key",attachFailureKey(),"inventory_attach_failed");
  cks("takeoff key",takeoffFailureKey(),"inventory_takeoff_failed");
  ck("attach names item",failureNamesItem(attachFailureKey()),1);
  ck("takeoff names item",failureNamesItem(takeoffFailureKey()),1);
  ck("other key no item",failureNamesItem("grid_search_failed"),0);
  /* D6 copy & wear */
  ck("copy working running",copyWearFeedback(CopyWearStage::Working,false)==
     ActionState::Running,1);
  ck("copy done success",copyWearFeedback(CopyWearStage::Done,false)==
     ActionState::Success,1);
  ck("copy unconfirmed error not success",
     copyWearFeedback(CopyWearStage::Unconfirmed,false)==ActionState::Error,1);
  ck("copy failed error",copyWearFeedback(CopyWearStage::Failed,false)==
     ActionState::Error,1);
  ck("copy idle local error",copyWearFeedback(CopyWearStage::Idle,true)==
     ActionState::Error,1);
  ck("copy idle clean",copyWearFeedback(CopyWearStage::Idle,false)==
     ActionState::Idle,1);
  cks("copying key",copyWearKey("copying"),
      "world_build_studio_copying_contents");
  cks("folder create key",copyWearKey("folder_create"),
      "world_build_studio_copy_folder_create_failed");
  cks("folder refresh key",copyWearKey("folder_refresh"),
      "world_build_studio_copy_folder_refresh_failed");
  cks("wear key",copyWearKey("wear"),
      "world_build_studio_copy_wear_failed");
  cks("unknown stage key",copyWearKey("bogus"),"");
  /* D7 AO pickers */
  cks("ao anim key",aoFailureKey(AoPicker::Animations),
      "world_ao_load_animations_failed");
  cks("ao notecard key",aoFailureKey(AoPicker::Notecards),
      "world_ao_load_notecards_failed");
  ck("ao cancel idle",aoOnCancelled()==LoadState::Idle,1);
  ck("picker loading",resolveInventoryPicker(LoadState::Loading,0).state==
     LoadState::Loading,1);
  ck("picker error",resolveInventoryPicker(LoadState::Error,0).state==
     LoadState::Error,1);
  ck("picker error stale",resolveInventoryPicker(LoadState::Error,2)
     .staleItems,1);
  ck("picker timeout",resolveInventoryPicker(LoadState::TimedOut,0).state==
     LoadState::TimedOut,1);
  ck("picker idle stays idle not empty",
     resolveInventoryPicker(LoadState::Idle,0).state==LoadState::Idle,1);
  ck("picker loaded empty",resolveInventoryPicker(LoadState::Loaded,0).state==
     LoadState::Empty,1);
  ck("picker loaded items",resolveInventoryPicker(LoadState::Loaded,3).state==
     LoadState::Loaded,1);
  ck("picker empty state",resolveInventoryPicker(LoadState::Empty,0).state==
     LoadState::Empty,1);
  /* D8 Qt presentation + i18n */
  ck("icon timeout schedule",loadIcon(LoadState::TimedOut)==
     BannerIcon::Schedule,1);
  ck("icon error",loadIcon(LoadState::Error)==BannerIcon::ErrorOutline,1);
  ck("icon empty none",loadIcon(LoadState::Empty)==BannerIcon::None,1);
  ck("icon success check",actionIcon(ActionState::Success)==
     BannerIcon::CheckCircle,1);
  ck("icon action error",actionIcon(ActionState::Error)==
     BannerIcon::ErrorOutline,1);
  ck("icon running none",actionIcon(ActionState::Running)==BannerIcon::None,1);
  cks("polite",liveRegionPoliteness(),"polite");
  ck("live region pre-existing",liveRegionPreExisting(),1);
  ck("banner hidden idle",bannerVisible(ActionState::Idle),0);
  ck("banner visible running",bannerVisible(ActionState::Running),1);
  cks("object name",objectName("grid_people",LoadState::TimedOut),
      "grid_people_timed_out");
  cks("object name empty prefix",objectName("",LoadState::Error),"");
  cks("retry object name",retryObjectName("grid_people"),"grid_people_retry");
  cks("retry label",retryLabelKey(),"action_retry");
  cks("dismiss label",dismissLabelKey(),"social_info_dismiss");
  ck("target 48 ok",actionTargetOk(48,48),1);
  ck("target 47 no",actionTargetOk(47,48),0);
  ck("target tall no",actionTargetOk(48,20),0);
  ck("key table size",(long long)newStringKeys().size(),19);
  for(auto&k:newStringKeys())ck("key known",isNewStringKey(k),1);
  ck("key unknown",isNewStringKey("async_state_bogus"),0);
  ck("plan ok",planOk(1,1,1,1,1,1,1,1,1,1),1);
  ck("plan needs silent-failure ban",planOk(1,1,1,1,1,1,1,1,1,0),0);
  ck("plan needs qt",planOk(1,1,1,1,1,1,1,0,1,1),0);
  /* ABI */
  int64_t v=0; int32_t d=0; const char*str=nullptr;
  ck("abi const pr",lp_c571_async_constant(0,&v)==LP_OK&&v==523,1);
  ck("abi const cycle",lp_c571_async_constant(1,&v)==LP_OK&&v==571,1);
  ck("abi const timeout",lp_c571_async_constant(2,&v)==LP_OK&&v==8000,1);
  ck("abi const bad",lp_c571_async_constant(99,&v)!=LP_OK,1);
  ck("abi const null",lp_c571_async_constant(0,nullptr)!=LP_OK,1);
  ck("abi string header",lp_c571_async_string(0,&str)==LP_OK&&
     std::string(str)=="include/linkpoint_linux/AsyncState.h",1);
  ck("abi string harness",lp_c571_async_string(1,&str)==LP_OK&&
     std::string(str)=="async_state_harness",1);
  ck("abi string bad",lp_c571_async_string(9,&str)!=LP_OK,1);
  for(int i=0;i<4;i++)ck("abi decision",lp_c571_async_decision(i,&d)==LP_OK&&d==1,1);
  ck("abi decision bad",lp_c571_async_decision(9,&d)!=LP_OK,1);
  ck("abi plan",lp_c571_async_plan(1,1,1,1,1,1,1,1,1,1,&d)==LP_OK&&d==1,1);
  ck("abi plan incomplete",lp_c571_async_plan(1,1,1,1,1,1,1,1,1,0,&d)==LP_OK&&d==0,1);
  std::printf("%d ok, %d bad\n",ok,bad);
  return bad?1:0;
}
