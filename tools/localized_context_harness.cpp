#include "linkpoint_linux/LocalizedContext.h"
#include "linkpoint_linux/DockedViewport.h"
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
  using namespace linkpoint::localizedcontext;
  ck("pr",kPr,572); ck("cycle",kCycle,572);
  ck("channels",kChannelCount,7); ck("surfaces",kRefreshSurfaceCount,6);
  ck("shell strings",kShellStringCount,49);
  ck("social strings",kSocialStringCount,37);
  ck("new strings",kNewStringCount,86); ck("locales",kLocaleCount,9);
  ck("plurals",kPluralCount,5); ck("fallbacks",kFallbackCount,6);
  ck("docked tools",kDockedToolCount,8); ck("modal tools",kModalToolCount,4);
  /* D1 surfaces */
  const Surface surfaces[]={Surface::BackgroundNotifications,
    Surface::ViewerService,Surface::LocalGridService,
    Surface::McpBridgeService,Surface::PresenceTray,Surface::QuickToggles};
  const char* snames[]={"background_notifications","viewer_service",
    "local_grid_service","mcp_bridge_service","presence_tray",
    "quick_toggles"};
  for(int i=0;i<6;i++){cks("surface name",surfaceName(surfaces[i]),snames[i]);
    ck("surface localized",surfaceUsesLocalizedContext(surfaces[i]),1);}
  cks("tray mechanism",linuxSurfaceMechanism(Surface::PresenceTray),
      "status_notifier_item");
  cks("toggles mechanism",linuxSurfaceMechanism(Surface::QuickToggles),
      "desktop_actions_and_tray_toggles");
  cks("notif mechanism",
      linuxSurfaceMechanism(Surface::BackgroundNotifications),
      "dbus_notifications");
  ck("no hardcoded",hardcodedSystemStringsAllowed(),0);
  /* D2 normalisation + precedence */
  cks("trim",trim("  de "), "de"); cks("trim blank",trim("  "),"");
  cks("canonical region",canonicalTag("pt_br"),"pt-BR");
  cks("canonical case",canonicalTag("ZH-cn"),"zh-CN");
  cks("canonical plain",canonicalTag("FR"),"fr");
  cks("normalize list",normalizeTags(" de, fr ,,de "),"de,fr");
  cks("normalize dedupe case",normalizeTags("de,DE"),"de");
  cks("normalize empty",normalizeTags(" , ,"),"");
  cks("first tag",firstTag("ja,ko"),"ja");
  cks("first empty",firstTag(""),"");
  cks("active stored wins",activeLocaleTag("de","fr","es"),"de");
  cks("active system",activeLocaleTag("","fr_CA","es"),"fr-CA");
  cks("active config",activeLocaleTag("","","es"),"es");
  cks("active und",activeLocaleTag("","",""),"und");
  ck("follows system",followsSystem(""),1);
  ck("not follows",followsSystem("de"),0);
  /* D3 wrap decision */
  ck("wrap follow",wrapDecision("","de")==WrapDecision::FollowSystem,1);
  ck("wrap already",wrapDecision("de","de_DE")==WrapDecision::AlreadyActive,0);
  ck("wrap already exact",wrapDecision("de-DE","de_DE")==WrapDecision::AlreadyActive,1);
  ck("wrap install",wrapDecision("fr","de")==WrapDecision::InstallTranslator,1);
  ck("bundled offline",languagePacksBundledOffline(),1);
  ck("no download",languageSwitchDownloads(),0);
  ck("live retranslate",liveRetranslateNoRestart(),1);
  cks("settings key",settingsKey(),"app_language_tag");
  /* D4 refresh */
  ck("refresh mask all",kRefreshAllMask,63);
  ck("refresh needed",refreshNeeded("de","fr"),1);
  ck("refresh noop same",refreshNeeded("de"," DE "),0);
  {bool all[6]={1,1,1,1,1,1}; ck("mask all",refreshMask(all),63);}
  {bool some[6]={1,0,1,0,1,0}; ck("mask some",refreshMask(some),21);
   ck("isolated ok",refreshIsolated(21,0),1);
   ck("isolated failed",refreshIsolated(21,1),0);
   ck("isolated oob",refreshIsolated(21,6),0);
   ck("isolated neg",refreshIsolated(21,-1),0);}
  cks("trigger app",refreshTriggerName(0),"in_app_change");
  cks("trigger system",refreshTriggerName(1),"system_locale_change");
  cks("trigger bad",refreshTriggerName(9),"");
  /* D5 channels */
  ck("channel ids size",(long long)channelIds().size(),7);
  for(auto& id:channelIds())ck("channel known",isChannelId(id),1);
  ck("inventory offers not channel",isChannelId("inventory_offers"),0);
  ck("bogus channel",isChannelId("bogus"),0);
  ck("reregister on change",channelReregisterNeeded("de","fr"),1);
  ck("no reregister same",channelReregisterNeeded("de","DE"),0);
  ck("reregister first",channelReregisterNeeded("","de"),1);
  ck("legacy cleanup",legacyChannelCleanupPreserved(),1);
  ck("no eighth channel",inventoryOffersChannelInvented(),0);
  cks("im name key",channelNameKey("private_im"),
      "notif_channel_private_im_name");
  cks("grid name key",channelNameKey("local_grid"),
      "local_grid_notification_channel");
  cks("mcp name key",channelNameKey("mcp_bridge"),
      "mcp_bridge_notification_channel");
  cks("connection no name key",channelNameKey("connection"),"");
  /* D6 pure models */
  ck("plural keys",(long long)pluralKeys().size(),5);
  ck("fallback keys",(long long)fallbackKeys().size(),6);
  ck("clamp negative",(long long)clampCount(-3),0);
  ck("clamp positive",(long long)clampCount(4),4);
  cks("plural one",pluralForm(1),"one");
  cks("plural other",pluralForm(2),"other");
  cks("plural zero",pluralForm(0),"other");
  cks("plural negative",pluralForm(-1),"other");
  cks("sender kept",senderOrFallbackKey("  Ada "),"Ada");
  cks("sender fallback",senderOrFallbackKey(" "),
      "notif_fallback_resident");
  cks("group notice subject",groupNoticeKey("Party"),
      "notif_group_notice_subject");
  cks("group notice empty",groupNoticeKey(""),
      "notif_group_notice_empty");
  cks("world alert fallback",worldAlertKey(false),
      "notif_world_alert_fallback");
  cks("world alert detail",worldAlertKey(true),"");
  ck("pure qt free",pureModelsQtFree(),1);
  /* D7 catalogue */
  ck("fallback en",catalogueFallbackToEnglish(),1);
  ck("no raw key",rawKeyShownOnSystemSurface(),0);
  ck("shell sample",(long long)shellKeySample().size(),6);
  ck("social sample",(long long)socialKeySample().size(),6);
  for(auto& k:shellKeySample())ck("shell key nonempty",!k.empty(),1);
  for(auto& k:socialKeySample())ck("social key nonempty",!k.empty(),1);
  /* D8 AO docked alignment */
  ck("ao aligned",aoDockedAligned(),1);
  using namespace linkpoint::dockedviewport;
  ck("ao docked",presentationMode(Tool::Ao)==Mode::DockedViewport,1);
  ck("ao live preview",isLivePreview(Tool::Ao),1);
  ck("ao override",panelTakesCollapsedOverride(Tool::Ao),1);
  ck("ao peek adopted",aoPeekAdopted(),1);
  cks("ao toggle tag",collapseToggleTag(Tool::Ao),"ao_collapse_toggle");
  ck("docked count aligned",kDockedCount,8);
  ck("modal count aligned",kModalCount,4);
  {auto p=hostPlan(Tool::Ao,false,false,false);
   ck("ao host docked",p.docked&&!p.modal&&!p.scrim,1);
   ck("ao viewport interactive",p.viewportInteractive,1);
   ck("ao chat hidden",p.chatBarVisible,0);}
  ck("plan ok",linkpoint::localizedcontext::planOk(1,1,1,1,1,1,1,1,1,1),1);
  ck("plan needs ao",linkpoint::localizedcontext::planOk(1,1,1,1,1,1,1,1,1,0),0);
  /* ABI */
  int64_t v=0; int32_t d=0; const char*str=nullptr;
  ck("abi const pr",lp_c572_localized_constant(0,&v)==LP_OK&&v==572,1);
  ck("abi const cycle",lp_c572_localized_constant(1,&v)==LP_OK&&v==572,1);
  ck("abi const strings",lp_c572_localized_constant(2,&v)==LP_OK&&v==86,1);
  ck("abi const bad",lp_c572_localized_constant(99,&v)!=LP_OK,1);
  ck("abi const null",lp_c572_localized_constant(0,nullptr)!=LP_OK,1);
  ck("abi string header",lp_c572_localized_string(0,&str)==LP_OK&&
     std::string(str)=="include/linkpoint_linux/LocalizedContext.h",1);
  ck("abi string harness",lp_c572_localized_string(1,&str)==LP_OK&&
     std::string(str)=="localized_context_harness",1);
  ck("abi string bad",lp_c572_localized_string(9,&str)!=LP_OK,1);
  for(int i=0;i<4;i++)ck("abi decision",
    lp_c572_localized_decision(i,&d)==LP_OK&&d==1,1);
  ck("abi decision bad",lp_c572_localized_decision(9,&d)!=LP_OK,1);
  ck("abi plan",lp_c572_localized_plan(1,1,1,1,1,1,1,1,1,1,&d)==LP_OK&&d==1,1);
  ck("abi plan incomplete",
     lp_c572_localized_plan(1,1,1,1,1,1,1,1,1,0,&d)==LP_OK&&d==0,1);
  std::printf("%d ok, %d bad\n",ok,bad);
  return bad?1:0;
}
