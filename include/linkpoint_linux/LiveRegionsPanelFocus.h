#pragma once
// Mirror cycle 497 (Linux): Android PR #268 local live regions +
// non-modal panel focus. Qt-free contract; Qt/AT-SPI wiring pending.
// Prior credit: LP_A11Y_* (PR7 a11y, throttle 1500ms), c434/c457,
// WorldHudSlots. Translation: polite=QAccessible polite/status role,
// assertive=alert role, paneTitle=accessibleName on QDockWidget/
// QDialog, heading=heading role, focus via QWidget::setFocus with
// restore only if focus still inside panel (defect fix, see D6).
#include <algorithm>
#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <vector>
namespace linkpoint::liveregions {
inline constexpr int64_t kThrottleMs = 1500;
inline constexpr int64_t kMcpExpiryWarnSec = 10;
inline constexpr int kPrFiles = 20, kPrAdd = 1455, kPrDel = 92;

enum class Politeness { None, Polite, Assertive };
struct Entry { int64_t id=0; std::string group; std::string sender;
  std::string text; bool outgoing=false, muted=false, isGroup=false;
  std::string groupName; };
inline std::string senderOr(const Entry& e){
  return e.sender.empty() ? "Unknown" : e.sender; }
inline std::string formatGroup(const std::vector<Entry>& v){
  if(v.empty()) return "";
  const Entry& l=v.back();
  if(v.size()==1) return l.groupName.empty()
    ? "Incoming group message from "+senderOr(l)+": "+l.text
    : "Incoming in "+l.groupName+" from "+senderOr(l)+": "+l.text;
  return std::to_string(v.size())+" new group messages. Latest "+
    (l.groupName.empty()?"from ":"in "+l.groupName+" from ")+
    senderOr(l)+": "+l.text; }
inline std::string formatChat(const std::vector<Entry>& v){
  if(v.empty()) return "";
  const Entry& l=v.back();
  if(v.size()==1) return "Incoming from "+senderOr(l)+": "+l.text;
  return std::to_string(v.size())+" new messages. Latest from "+
    senderOr(l)+": "+l.text; }

// D-C497-1 coalescer: baseline scrollback never announced; per-group
// high-water; suppress advances marks + drops pending, never replays;
// outgoing/muted/blank filtered; throttle gate on flush.
class Coalescer {
 public:
  explicit Coalescer(int64_t throttle=kThrottleMs):throttle_(throttle){}
  bool ingest(const std::vector<Entry>& v,bool suppress=false){
    if(!init_){init_=true;for(auto&e:v)seen_=std::max(seen_,e.id);
      return false;}
    bool added=false;
    for(auto&e:v){ if(e.id<=seen_)continue; seen_=e.id;
      if(suppress||e.outgoing||e.muted||e.text.empty())continue;
      pending_.push_back(e); added=true; }
    if(suppress){pending_.clear();return false;} return added; }
  bool ingestGroup(const std::vector<Entry>& v,bool suppress=false){
    if(!initGroup_){initGroup_=true;
      for(auto&e:v)groupSeen_[e.group]=
        std::max(groupSeen_[e.group],e.id); return false;}
    bool added=false;
    for(auto&e:v){ int64_t prev=groupSeen_.count(e.group)?
        groupSeen_[e.group]:INT64_MIN;
      if(e.id<=prev)continue;
      groupSeen_[e.group]=e.id;
      if(suppress||e.outgoing||e.muted||e.text.empty())continue;
      Entry g=e; g.isGroup=true; pending_.push_back(g); added=true; }
    if(suppress){pending_.clear();return false;} return added; }
  void discardPending(){pending_.clear();}
  bool hasPending()const{return !pending_.empty();}
  int64_t remainingDelayMs(int64_t now)const{
    if(lastEmit_==INT64_MIN)return 0;
    return std::max<int64_t>(0,throttle_-(now-lastEmit_)); }
  std::optional<std::string> flush(int64_t now,bool force=false){
    if(pending_.empty())return std::nullopt;
    if(!force&&remainingDelayMs(now)>0)return std::nullopt;
    auto snap=pending_; pending_.clear(); lastEmit_=now;
    bool allChat=std::all_of(snap.begin(),snap.end(),
      [](const Entry&e){return !e.isGroup;});
    bool allGroup=std::all_of(snap.begin(),snap.end(),
      [](const Entry&e){return e.isGroup;});
    if(allChat)return formatChat(snap);
    if(allGroup)return formatGroup(snap);
    const Entry& l=snap.back();  // mixed: Android drops group label
    return std::to_string(snap.size())+" new messages. Latest from "+
      senderOr(l)+": "+l.text; }
 private:
  int64_t throttle_,seen_=INT64_MIN,lastEmit_=INT64_MIN;
  bool init_=false,initGroup_=false;
  std::map<std::string,int64_t> groupSeen_;
  std::vector<Entry> pending_;
};

// D-C497-2 slash dispatch result: clearInput + politeness mapping.
enum class SlashKind { Ignored, ChatSent, Status, Error };
struct SlashResult { SlashKind kind; std::string message;
  bool clearInput=false; };
inline SlashResult slashIgnored(){return {SlashKind::Ignored,"",false};}
inline SlashResult slashChatSent(){return {SlashKind::ChatSent,"",true};}
inline SlashResult slashStatus(std::string m){
  return {SlashKind::Status,m,true};}
inline SlashResult slashError(std::string m,bool clear=false){
  return {SlashKind::Error,m,clear};}
inline Politeness slashPoliteness(const SlashResult& r){
  if(r.kind==SlashKind::Status)return Politeness::Polite;
  if(r.kind==SlashKind::Error)return Politeness::Assertive;
  return Politeness::None; }
inline std::string noResident(const std::string& q){
  return "No nearby resident matching \""+q+"\""; }

// D-C497-3 autopilot/waypoint transition-keyed announcer: distance
// ticks (same key) never re-announce; stop speaks last stopped text.
struct Snapshot { std::string key; bool active=false;
  std::string activeMsg, stoppedMsg; };
inline Snapshot snapIdle(){return {"autopilot:idle",false,"",
  "Auto-Pilot stopped"};}
inline Snapshot snapFollowing(const std::string&id,
  const std::string&name){return {"autopilot:following:"+id,true,
  "Following "+name,"Auto-Pilot stopped"};}
inline Snapshot snapWalking(const std::string&label,long x,long y){
  return {"autopilot:walking:"+label+":"+std::to_string(x)+":"+
    std::to_string(y),true,"Walking to "+label,"Arrived at "+label};}
inline Snapshot snapWaypoint(const std::string&label,long x,long y){
  std::string d=label.empty()?"("+std::to_string(x)+", "+
    std::to_string(y)+")":label;
  return {"waypoint:"+d+":"+std::to_string(x)+":"+std::to_string(y),
    true,"Walking to waypoint "+d,"Waypoint navigation ended"};}
class TransitionTracker {
 public:
  std::optional<std::string> onTransition(const Snapshot& s){
    if(lastKey_&&*lastKey_==s.key)return std::nullopt;
    bool prev=wasActive_; lastKey_=s.key; wasActive_=s.active;
    if(s.active){lastStopped_=s.stoppedMsg;return s.activeMsg;}
    if(prev)return lastStopped_;
    return std::nullopt; }
 private:
  std::optional<std::string> lastKey_; bool wasActive_=false;
  std::string lastStopped_="Auto-Pilot stopped";
};

// D-C497-4 MCP HUD: request/expiry/kill/pending formats; expiry
// tracker emits at most once per approval (keyed by pending.id).
inline std::string mcpRequest(const std::string&client,
  const std::string&tool,const std::string&cat,int64_t sec){
  return "Agent action request: "+client+" wants to run "+tool+" ("+
    cat+"). Expires in "+std::to_string(std::max<int64_t>(0,sec))+
    " seconds."; }
inline std::string mcpExpiry(const std::string&tool,int64_t sec){
  return std::to_string(std::max<int64_t>(1,sec))+
    " seconds remaining to approve or deny "+tool+"."; }
inline std::string mcpKill(){
  return "MCP emergency kill switch engaged. All agent actions halted.";}
inline std::string mcpPending(int n){
  if(n<=0)return "No pending MCP approvals.";
  if(n==1)return "1 pending MCP approval.";
  return std::to_string(n)+" pending MCP approvals."; }
class ExpiryTracker {
 public:
  std::optional<std::string> onTick(int64_t sec,
    const std::string&tool){
    if(warned_||sec<=0||sec>kMcpExpiryWarnSec)return std::nullopt;
    warned_=true; return mcpExpiry(tool,sec); }
 private: bool warned_=false;
};

// D-C497-5 silent-local teleport + surface catalogue.
enum class TpPhase { Other, Arriving, Completed, Failed, Cancelled };
inline std::optional<std::string> silentLocal(bool silent,TpPhase p,
  const std::string&region,const std::string&dest,
  const std::string&status){
  if(!silent||p==TpPhase::Failed||p==TpPhase::Cancelled)
    return std::nullopt;
  std::string t=!region.empty()?region:
    (!dest.empty()?dest:"current region");
  if(p==TpPhase::Completed)return "Arrived at "+t;
  if(p==TpPhase::Arriving)return "Arriving at "+t;
  return status.empty()?"Teleporting within "+t:status; }
struct Surface { const char* tag; Politeness politeness;
  bool paneTitle, heading, mergedRow, loading; };
inline const std::vector<Surface>& surfaces(){
  static const std::vector<Surface> v={
    {"world_chat_live_region",Politeness::Polite,0,0,0,0},
    {"group_chat_live_region",Politeness::Polite,0,0,0,0},
    {"world_chat_slash_status",Politeness::Polite,0,0,0,0},
    {"world_chat_slash_error",Politeness::Assertive,0,0,0,0},
    {"local_chat_slash_status",Politeness::Polite,0,0,0,0},
    {"local_chat_slash_error",Politeness::Assertive,0,0,0,0},
    {"mcp_approval_live_alert",Politeness::Assertive,1,1,0,0},
    {"mcp_approval_expiry_warning",Politeness::Assertive,0,0,0,0},
    {"mcp_kill_switch_live_alert",Politeness::Assertive,0,0,0,0},
    {"mcp_pending_count_live_status",Politeness::Polite,0,0,0,0},
    {"autopilot_live_status",Politeness::Polite,0,0,0,0},
    {"waypoint_autopilot_live_status",Politeness::Polite,0,0,0,0},
    {"teleport_silent_local_announcement",Politeness::Polite,0,0,0,0},
    {"teleport_status_banner",Politeness::None,1,0,0,0},
    {"script_dialog_card",Politeness::None,1,1,0,0},
    {"script_dialog_live_status",Politeness::Polite,0,0,0,0},
    {"login_post_crash_alert",Politeness::Assertive,0,0,0,0},
    {"slurl_webview_error_alert",Politeness::Assertive,0,0,0,0},
    {"settings_local_region_error",Politeness::Assertive,0,0,0,0},
    {"settings_local_region_live_status",Politeness::Polite,0,0,0,0},
    {"settings_local_region_clipboard_status",Politeness::Polite,0,0,0,0},
    {"settings_render_engine_status",Politeness::Polite,0,0,1,0},
    {"world_quick_touch_banner",Politeness::Polite,0,0,0,0},
    {"world_hover_popover",Politeness::None,1,1,0,0},
    {"grid_info_loading_state",Politeness::Polite,0,0,0,1},
    {"connecting_status_loader",Politeness::Polite,0,0,0,1},
  }; return v; }

// D-C497-6 non-modal panel focus plan (desktop translation).
struct FocusPlan { bool transferOnMount=true, restoreOnClose=true;
  bool restoreOnlyIfFocusInside=true;  // Android restores blindly
  bool nestedHeaderReset=true;         // LocalPanelHeaderFocusRequester
  bool escapeCloses=true, trapFocus=false; };  // non-modal: no trap
inline FocusPlan focusPlan(){return {};}
inline bool shouldRestore(bool focusInside,bool restoreTargetAlive){
  return focusInside&&restoreTargetAlive; }
inline bool planOk(bool a,bool b,bool c,bool d,bool e,bool f,bool g,
  bool h,bool i,bool j){return a&&b&&c&&d&&e&&f&&g&&h&&i&&j;}
}  // namespace linkpoint::liveregions
