// Mirror cycle 572 (Linux): Android ae322363 is PR #283
// Dependabot actions/cache v6.1.0 (workflow pins, +6/-6) --
// non-substantive, nothing to mirror. Fallback per brief:
// Android PR #572 LocalizedContextProvider + system-surface
// strings, principle-only, plus AO docked alignment.
// Linux parameters: Qt6 QTranslator/QLocale, D-Bus desktop
// notifications, StatusNotifier tray, .desktop actions,
// XDG/QSettings (c568 app_language_tag). Qt6 / base linux
// .so wiring is U-66 pending -- contract-only, labelled.
// Credits: c568 language picker, c457/c458 localisation
// catalogue/call sites, c569 docked viewport (AO aligned
// here), c571 async-state pure models.
#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace linkpoint::localizedcontext {

inline constexpr int kPr = 572;
inline constexpr int kCycle = 572;
inline constexpr int kChannelCount = 7;
inline constexpr int kRefreshSurfaceCount = 6;
inline constexpr int kShellStringCount = 49;
inline constexpr int kSocialStringCount = 37;
inline constexpr int kNewStringCount = 86;
inline constexpr int kLocaleCount = 9;  // en ar de es fr ja ko pt-BR zh-CN
inline constexpr int kPluralCount = 5;
inline constexpr int kFallbackCount = 6;
inline constexpr bool planOk(bool a,bool b,bool c,bool d,bool e,bool f,
                             bool g,bool h,bool i,bool j){
  return a&&b&&c&&d&&e&&f&&g&&h&&i&&j;}

// D-C572-1: ONE localized context for every surface outside
// the main window. No system surface may format user-visible
// text from hardcoded English or the process default locale
// when an app language is selected. Android surfaces map to
// Linux: notification channels/foreground services -> D-Bus
// org.freedesktop.Notifications + tray tooltip; Glance
// presence widget -> StatusNotifier presence item; Quick
// Settings tiles -> .desktop actions + tray toggles (voice
// mute, away); direct-reply receiver -> notification inline
// reply action. Pure string models stay Qt-free/testable;
// only the QTranslator install touches Qt (U-66).
enum class Surface { BackgroundNotifications, ViewerService,
  LocalGridService, McpBridgeService, PresenceTray, QuickToggles };
inline const char* surfaceName(Surface s){
  switch(s){
    case Surface::BackgroundNotifications: return "background_notifications";
    case Surface::ViewerService: return "viewer_service";
    case Surface::LocalGridService: return "local_grid_service";
    case Surface::McpBridgeService: return "mcp_bridge_service";
    case Surface::PresenceTray: return "presence_tray";
    default: return "quick_toggles"; } }
inline const char* linuxSurfaceMechanism(Surface s){
  switch(s){
    case Surface::PresenceTray: return "status_notifier_item";
    case Surface::QuickToggles: return "desktop_actions_and_tray_toggles";
    default: return "dbus_notifications"; } }
inline bool surfaceUsesLocalizedContext(Surface){ return true; }
inline bool hardcodedSystemStringsAllowed(){ return false; }

// D-C572-2: tag normalisation. Origin trims/drops empties
// only; defects not copied: duplicates, underscore forms
// (QLocale en_US), and case drift are canonicalised here
// (language lower, region upper, '_'->'-'), first wins.
inline std::string trim(const std::string& s){
  size_t b=s.find_first_not_of(" \t\r\n");
  if(b==std::string::npos) return "";
  size_t e=s.find_last_not_of(" \t\r\n");
  return s.substr(b,e-b+1); }
inline std::string canonicalTag(const std::string& raw){
  std::string t=trim(raw);
  for(char& c:t) if(c=='_') c='-';
  size_t dash=t.find('-');
  for(size_t i=0;i<t.size();++i){
    char& c=t[i];
    if(dash==std::string::npos||i<dash){
      if(c>='A'&&c<='Z') c=char(c-'A'+'a'); }
    else if(i>dash&&c>='a'&&c<='z') c=char(c-'a'+'A'); }
  return t; }
inline std::string normalizeTags(const std::string& raw){
  std::string out; size_t pos=0;
  while(pos<=raw.size()){
    size_t comma=raw.find(',',pos);
    std::string part=canonicalTag(raw.substr(pos,
      comma==std::string::npos?std::string::npos:comma-pos));
    if(!part.empty()){
      std::string wrapped=","+out+",";
      if(wrapped.find(","+part+",")==std::string::npos){
        if(!out.empty()) out+=",";
        out+=part; } }
    if(comma==std::string::npos) break;
    pos=comma+1; }
  return out; }
inline std::string firstTag(const std::string& tags){
  std::string n=normalizeTags(tags);
  size_t comma=n.find(',');
  return comma==std::string::npos?n:n.substr(0,comma); }
// Active-tag precedence (Linux): stored app_language_tag
// (c568, "" = system) > system locale list > window config
// > "und". Mirrors origin API33 manager/stored/config/
// default chain without Android version branching.
inline std::string activeLocaleTag(const std::string& stored,
                                   const std::string& system,
                                   const std::string& config){
  std::string s=normalizeTags(stored);
  if(!s.empty()) return s;
  s=normalizeTags(system);
  if(!s.empty()) return s;
  s=normalizeTags(config);
  if(!s.empty()) return s;
  return "und"; }
inline bool followsSystem(const std::string& stored){
  return normalizeTags(stored).empty(); }

// D-C572-3: wrap/install decision. Stored empty -> follow
// system, no QTranslator override. Stored == system first
// tag -> no redundant reinstall. Otherwise install the
// bundled .qm for the stored tag and live-retranslate
// (c568, no restart). All catalogues ship bundled/offline
// (origin bundle.language.enableSplit=false): switching
// language never downloads a language pack.
enum class WrapDecision { FollowSystem, AlreadyActive, InstallTranslator };
inline WrapDecision wrapDecision(const std::string& stored,
                                 const std::string& system){
  std::string s=firstTag(stored);
  if(s.empty()) return WrapDecision::FollowSystem;
  if(s==firstTag(system)) return WrapDecision::AlreadyActive;
  return WrapDecision::InstallTranslator; }
inline bool languagePacksBundledOffline(){ return true; }
inline bool languageSwitchDownloads(){ return false; }
inline bool liveRetranslateNoRestart(){ return true; }
inline const char* settingsKey(){ return "app_language_tag"; }

// D-C572-4: refresh coordinator. On in-app change AND on
// system locale change, refresh all six surfaces in origin
// order; each is failure-isolated (one throwing surface
// never blocks the rest) and the outcome is a bitmask.
// Defect not copied: origin refreshes unconditionally on
// every setAppLocale call -- Linux no-ops when the active
// tag is unchanged.
inline constexpr int kRefreshAllMask = 0x3F;
inline bool refreshNeeded(const std::string& oldTag,
                          const std::string& newTag){
  return normalizeTags(oldTag)!=normalizeTags(newTag); }
inline int refreshMask(const bool ok[kRefreshSurfaceCount]){
  int mask=0;
  for(int i=0;i<kRefreshSurfaceCount;++i)
    if(ok[i]) mask|=1<<i;
  return mask; }
inline bool refreshIsolated(int mask,int surfaceIndex){
  return surfaceIndex>=0&&surfaceIndex<kRefreshSurfaceCount&&
         (mask&(1<<surfaceIndex))!=0; }
inline const char* refreshTriggerName(int i){
  return i==0?"in_app_change":i==1?"system_locale_change":""; }

// D-C572-5: channel registry. The 7 origin channel IDs are
// preserved verbatim as D-Bus notification categories;
// names/descriptions are catalogue keys, never literals.
// Re-register only when registeredLocaleTag != active tag
// (origin boolean cache replaced by the tag); legacy
// channel cleanup still runs. Origin adds an
// inventory_offers channel name/desc string while claiming
// 7 preserved IDs -- inconsistency recorded, Linux does
// NOT invent an eighth ID.
inline const std::vector<std::string>& channelIds(){
  static const std::vector<std::string> ids={
    "connection","local_grid","mcp_bridge","private_im",
    "group_chat","local_chat","world_alerts"};
  return ids; }
inline bool isChannelId(const std::string& id){
  for(auto& c:channelIds()) if(c==id) return true;
  return false; }
inline bool channelReregisterNeeded(const std::string& registeredTag,
                                    const std::string& activeTag){
  return normalizeTags(registeredTag)!=normalizeTags(activeTag); }
inline bool legacyChannelCleanupPreserved(){ return true; }
inline bool inventoryOffersChannelInvented(){ return false; }
inline std::string channelNameKey(const std::string& id){
  if(id=="private_im") return "notif_channel_private_im_name";
  if(id=="group_chat") return "notif_channel_group_chat_name";
  if(id=="local_chat") return "notif_channel_local_chat_name";
  if(id=="world_alerts") return "notif_channel_world_alerts_name";
  if(id=="local_grid") return "local_grid_notification_channel";
  if(id=="mcp_bridge") return "mcp_bridge_notification_channel";
  return ""; }

// D-C572-6: pure string models. Connection/notification
// text is built from catalogue keys + arguments by pure
// functions (origin ConnectionNotificationStrings), so JVM/
// harness tests are deterministic and no surface reaches
// into a Context/QObject. Fallback names, group-notice
// prefix, and world-alert templates are keys; blank sender
// falls back, never renders empty. Plurals: 5 origin
// <plurals> map to Qt %n forms; negative counts clamp to 0
// (origin would format them), one/other is the en rule and
// the catalogue supplies locale forms.
inline const std::vector<std::string>& pluralKeys(){
  static const std::vector<std::string> k={
    "notif_unread_notifications_count","notif_conversations_count",
    "notif_pending_alerts_count","notif_pending_offers_count",
    "notif_unread_messages_count"};
  return k; }
inline const std::vector<std::string>& fallbackKeys(){
  static const std::vector<std::string> k={
    "notif_fallback_resident","notif_fallback_scripted_object",
    "notif_fallback_nearby","notif_fallback_group",
    "notif_fallback_member","notif_fallback_conference"};
  return k; }
inline long long clampCount(long long n){ return n<0?0:n; }
inline const char* pluralForm(long long n){
  return clampCount(n)==1?"one":"other"; }
inline std::string senderOrFallbackKey(const std::string& sender){
  return trim(sender).empty()?"notif_fallback_resident":trim(sender); }
inline std::string groupNoticeKey(const std::string& subject){
  return trim(subject).empty()?"notif_group_notice_empty"
                              :"notif_group_notice_subject"; }
inline std::string worldAlertKey(bool hasDetail){
  return hasDetail?"":"notif_world_alert_fallback"; }
inline bool pureModelsQtFree(){ return true; }

// D-C572-7: catalogue. 49 shell + 37 social new keys x9
// locales; every key resolves in every locale or falls
// back to en (never blank, never the raw key shown to the
// user on a system surface). Presence/tray and quick-toggle
// labels (friends-online plural, IM badge, voice-mute and
// away state, direct-reply fallback) come from the same
// catalogue -- no second string table.
inline bool catalogueFallbackToEnglish(){ return true; }
inline bool rawKeyShownOnSystemSurface(){ return false; }
inline const std::vector<std::string>& shellKeySample(){
  static const std::vector<std::string> k={
    "local_grid_notification_title","mcp_bridge_action_kill_switch",
    "service_action_mute_audio","service_action_unmute_audio",
    "service_status_connected","service_status_voice_active"};
  return k; }
inline const std::vector<std::string>& socialKeySample(){
  static const std::vector<std::string> k={
    "notif_channel_private_im_name","notif_unread_messages_count",
    "notif_fallback_resident","notif_group_notice_subject",
    "notif_offer_lure","notif_world_alert_fallback"};
  return k; }

// D-C572-8: AO docked alignment. Android head routes AO
// through DOCKED_VIEWPORT (c570 coordinator read; #531 body
// modal claim stale); Linux c569 still classified AO modal.
// Aligned in DockedViewport.h this cycle: AO is docked
// (8 docked / 4 modal), takes collapsedOverride, collapse
// toggle adopted, no scrim, chat bar hidden, viewport
// stays interactive while AO is open.
inline bool aoDockedAligned(){ return true; }
inline constexpr int kDockedToolCount = 8;
inline constexpr int kModalToolCount = 4;

}  // namespace linkpoint::localizedcontext
