#pragma once
/* Mirror cycle 532 (Linux): Android PR #381 inline direct-reply to
 * IM / group-chat notifications (RemoteInput on Android; freedesktop
 * inline-reply capability on Linux). Contract only: Qt6/D-Bus
 * org.freedesktop.Notifications + base linux .so + live grid U-66.
 * D-C532-1..7; defects in origin not copied (see docs/C532). */
#include <algorithm>
#include <cctype>
#include <cstdint>
#include <deque>
#include <functional>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace linkpoint::chatdirectreply {
inline constexpr int kPr = 381;
inline constexpr const char* kMergeShaShort = "3bb6ed93";
inline constexpr const char* kKeyTextReply = "key_direct_reply_text";
inline constexpr const char* kActionDirectReply =
    "app.linkpoint.viewer.action.CHAT_DIRECT_REPLY";
inline constexpr const char* kTypePrivateIm = "private_im";
inline constexpr const char* kTypeGroupChat = "group_chat";
inline constexpr const char* kChannelPrivateIm = "private_im";
inline constexpr const char* kChannelGroupChat = "group_chat";
inline constexpr const char* kGroupKeyMessages = "linkpoint.messages";
inline constexpr std::size_t kMaxReplyChars = 1024;
inline constexpr std::size_t kMaxTitleChars = 128;
inline constexpr std::size_t kMaxLineChars = 512;
inline constexpr std::size_t kMaxThreadLines = 5;
inline constexpr int kRequestCodeOffset = 200000;
inline constexpr int kRequestCodeSpan = 100000;
inline constexpr int kFallbackNotifBase = 2100;
inline constexpr int kFallbackNotifSpan = 100000;

inline bool planOk(bool a,bool b,bool c,bool d,bool e,bool f,bool g,
                   bool h,bool i,bool j){
  return a&&b&&c&&d&&e&&f&&g&&h&&i&&j; }

inline std::string trim(const std::string& s){
  std::size_t a=0,b=s.size();
  while(a<b && std::isspace((unsigned char)s[a])) a++;
  while(b>a && std::isspace((unsigned char)s[b-1])) b--;
  return s.substr(a,b-a); }
/* Strip C0/C1-style controls (keep \n only where allowed), collapse
 * other whitespace runs to one space when flatten=true. */
inline std::string cleanText(const std::string& raw, std::size_t cap,
                             bool keepNewlines, bool* truncated=nullptr){
  std::string out; bool pendingSpace=false;
  for(unsigned char c : raw){
    if(c=='\n' && keepNewlines){
      if(!out.empty() && out.back()!='\n') out+='\n';
      pendingSpace=false; continue; }
    if((c<0x20 && !std::isspace(c)) || c==0x7f) continue; /* drop controls */
    if(std::isspace(c)){ pendingSpace=true; continue; }
    if(pendingSpace && !out.empty() && out.back()!='\n') out+=' ';
    pendingSpace=false; out+=(char)c; }
  out=trim(out);
  if(truncated) *truncated = out.size()>cap;
  if(out.size()>cap) out=trim(out.substr(0,cap));
  return out; }

/* D-C532-1: target model + sanitization. Origin trimmed only, with
 * no cap and controls kept; here reply/title/line are bounded and
 * control-stripped, truncation is reported, never silent. */
inline std::optional<std::string> sanitizeReplyText(
    const std::string& raw, bool* truncated=nullptr){
  std::string t=cleanText(raw,kMaxReplyChars,true,truncated);
  if(t.empty()) return std::nullopt;
  return t; }
inline std::string cleanTitle(const std::string& raw){
  return cleanText(raw,kMaxTitleChars,false); }
inline bool isValidUuid(const std::string& raw){
  std::string s=trim(raw);
  if(s.size()!=36) return false;
  bool anyNonZero=false;
  for(std::size_t i=0;i<s.size();i++){
    if(i==8||i==13||i==18||i==23){ if(s[i]!='-') return false; }
    else { if(!std::isxdigit((unsigned char)s[i])) return false;
           if(s[i]!='0') anyNonZero=true; } }
  return anyNonZero; }  /* NULL_UUID is not a reply target */
inline std::string normalizeUuid(const std::string& raw){
  std::string s=trim(raw);
  for(char& c:s) c=(char)std::tolower((unsigned char)c);
  return s; }

enum class TargetKind { PrivateIm, GroupChat };
struct Target {
  TargetKind kind=TargetKind::PrivateIm;
  std::string peerId, sessionId, groupId, title;  /* title cleaned */
  bool isGroup() const { return kind==TargetKind::GroupChat; }
  std::string conversationTitle() const {
    if(!title.empty()) return title;
    return isGroup() ? "Group" : "Resident"; }
  std::string titleFallbackKey() const {
    return isGroup() ? "notify.fallback_group"
                     : "notify.fallback_resident"; }
  std::string primaryId() const {
    return isGroup() ? groupId
                     : (!peerId.empty() ? peerId : sessionId); }
  std::optional<std::string> conversationKey() const {
    if(isGroup()){
      if(groupId.empty()) return std::nullopt;
      return "group:"+groupId; }
    std::string id=primaryId();
    if(id.empty()) return std::nullopt;
    return "im:"+id; }
  const char* channelId() const {
    return isGroup() ? kChannelGroupChat : kChannelPrivateIm; }
};
inline std::optional<Target> privateImTarget(
    const std::string& peerId, const std::string& sessionId,
    const std::string& title){
  Target t; t.kind=TargetKind::PrivateIm; t.title=cleanTitle(title);
  if(!trim(peerId).empty()){
    if(!isValidUuid(peerId)) return std::nullopt;
    t.peerId=normalizeUuid(peerId); }
  if(!trim(sessionId).empty()){
    if(!isValidUuid(sessionId)) return std::nullopt;
    t.sessionId=normalizeUuid(sessionId); }
  if(t.peerId.empty() && t.sessionId.empty()) return std::nullopt;
  return t; }
inline std::optional<Target> groupChatTarget(
    const std::string& groupId, const std::string& title){
  if(!isValidUuid(groupId)) return std::nullopt;
  Target t; t.kind=TargetKind::GroupChat;
  t.groupId=normalizeUuid(groupId); t.title=cleanTitle(title);
  return t; }

/* Reply eligibility: channel AND destination AND target must agree
 * for BOTH kinds (origin checked destination only for private IM). */
inline bool replyEligible(const std::string& channel,
                          const std::string& destination,
                          bool hasTargetId){
  if(!hasTargetId) return false;
  if(channel==kChannelPrivateIm) return destination=="PRIVATE_IM";
  if(channel==kChannelGroupChat) return destination=="GROUP_CHAT";
  return false; }

struct DeepLink {
  std::string destination, targetId, displayName;
  bool reconnect=false, showNotices=false;
};
inline DeepLink toDeepLink(const Target& t, bool reconnect=false){
  DeepLink d;
  d.destination=t.isGroup() ? "GROUP_CHAT" : "PRIVATE_IM";
  d.targetId=t.primaryId();
  d.displayName=t.conversationTitle();
  d.reconnect=reconnect;
  return d; }
inline std::map<std::string,std::string> deepLinkExtras(
    const DeepLink& d){
  std::map<std::string,std::string> m;
  m["app.linkpoint.extra.NOTIFICATION_DESTINATION"]=d.destination;
  if(!d.targetId.empty())
    m["app.linkpoint.extra.NOTIFICATION_TARGET_ID"]=d.targetId;
  if(!trim(d.displayName).empty())
    m["app.linkpoint.extra.NOTIFICATION_DISPLAY_NAME"]=d.displayName;
  if(d.showNotices)
    m["app.linkpoint.extra.NOTIFICATION_SHOW_NOTICES"]="true";
  if(d.reconnect)
    m["app.linkpoint.extra.NOTIFICATION_RECONNECT"]="true";
  return m; }
inline bool parseBoolExtra(const std::string& s){
  std::string t=trim(s);
  for(char& c:t) c=(char)std::tolower((unsigned char)c);
  return t=="true"; }

/* D-C532-2: extras codec. Origin accepted any channel/group key and
 * silently dropped a malformed peer id when a session id parsed;
 * here present-but-malformed fields and channel/group mismatches
 * reject the whole request. A per-notification nonce (absent in
 * origin) makes redelivered replies dedupeable. */
struct Request {
  Target target;
  std::string replyText;
  bool replyTruncated=false;
  int notificationId=0;
  std::string channelId, groupKey, nonce;
};
inline std::map<std::string,std::string> toExtrasMap(
    const Target& t, int notificationId, const std::string& nonce=""){
  std::map<std::string,std::string> m;
  m["linkpoint_direct_reply_notification_id"]=
      std::to_string(notificationId);
  m["linkpoint_direct_reply_channel_id"]=t.channelId();
  m["linkpoint_direct_reply_group_key"]=kGroupKeyMessages;
  m["linkpoint_direct_reply_target_type"]=
      t.isGroup() ? kTypeGroupChat : kTypePrivateIm;
  if(!t.peerId.empty()) m["linkpoint_direct_reply_peer_id"]=t.peerId;
  if(!t.sessionId.empty())
    m["linkpoint_direct_reply_session_id"]=t.sessionId;
  if(!t.groupId.empty()) m["linkpoint_direct_reply_group_id"]=t.groupId;
  if(!t.title.empty()) m["linkpoint_direct_reply_title"]=t.title;
  if(!trim(nonce).empty())
    m["linkpoint_direct_reply_nonce"]=cleanText(nonce,64,false);
  return m; }
inline std::uint32_t fnv1a(const std::string& s){
  std::uint32_t h=2166136261u;
  for(unsigned char c:s){ h^=c; h*=16777619u; }
  return h; }
inline int fallbackNotificationId(const Target& t){
  auto key=t.conversationKey();
  if(!key) return 0;
  return kFallbackNotifBase +
      (int)(fnv1a(*key)%(std::uint32_t)kFallbackNotifSpan); }
inline std::optional<Request> parseExtras(
    const std::map<std::string,std::string>& m,
    const std::string& rawReplyText){
  auto get=[&](const char* k)->std::string{
    auto it=m.find(k); return it==m.end() ? "" : it->second; };
  bool trunc=false;
  auto reply=sanitizeReplyText(rawReplyText,&trunc);
  if(!reply) return std::nullopt;
  std::string type=trim(get("linkpoint_direct_reply_target_type"));
  std::optional<Target> target;
  if(type==kTypePrivateIm)
    target=privateImTarget(get("linkpoint_direct_reply_peer_id"),
                           get("linkpoint_direct_reply_session_id"),
                           get("linkpoint_direct_reply_title"));
  else if(type==kTypeGroupChat)
    target=groupChatTarget(get("linkpoint_direct_reply_group_id"),
                           get("linkpoint_direct_reply_title"));
  else return std::nullopt;
  if(!target) return std::nullopt;
  std::string channel=trim(get("linkpoint_direct_reply_channel_id"));
  if(channel.empty()) channel=target->channelId();
  if(channel!=target->channelId()) return std::nullopt;
  std::string group=trim(get("linkpoint_direct_reply_group_key"));
  if(group.empty()) group=kGroupKeyMessages;
  if(group!=kGroupKeyMessages) return std::nullopt;
  int notifId=0;
  std::string rawId=trim(get("linkpoint_direct_reply_notification_id"));
  if(!rawId.empty()){
    try{ std::size_t used=0; notifId=std::stoi(rawId,&used);
         if(used!=rawId.size()) return std::nullopt; }
    catch(...){ return std::nullopt; } }
  if(notifId<=0) notifId=fallbackNotificationId(*target);
  if(notifId<=0) return std::nullopt;
  Request r; r.target=*target; r.replyText=*reply;
  r.replyTruncated=trunc; r.notificationId=notifId;
  r.channelId=channel; r.groupKey=group;
  r.nonce=cleanText(get("linkpoint_direct_reply_nonce"),64,false);
  return r; }

/* Deterministic request code in origin's offset/span, but FNV-1a
 * over the canonical key (origin used platform hashCode) and a
 * registry that probes on collision instead of assuming distinct. */
inline int requestCodeFor(const Target& t, int notificationId){
  std::string key=std::string(t.isGroup()?"reply:group:":"reply:im:")+
      t.primaryId()+":"+std::to_string(notificationId);
  return kRequestCodeOffset +
      (int)(fnv1a(key)%(std::uint32_t)kRequestCodeSpan); }
struct RequestCodeRegistry {
  std::map<std::string,int> byKey;
  std::set<int> used;
  int allocate(const Target& t, int notificationId){
    std::string key=(t.isGroup()?"g:":"i:")+t.primaryId()+":"+
        std::to_string(notificationId);
    auto it=byKey.find(key);
    if(it!=byKey.end()) return it->second;
    int base=requestCodeFor(t,notificationId);
    for(int i=0;i<kRequestCodeSpan;i++){
      int code=kRequestCodeOffset+
          ((base-kRequestCodeOffset+i)%kRequestCodeSpan);
      if(!used.count(code)){ used.insert(code); byKey[key]=code;
                             return code; } }
    return -1; }
};

/* D-C532-3: dispatcher. Origin: unresolved session => Ignored with
 * NO callback (reply spinner stuck forever), only
 * IllegalStateException caught, null-host send lambdas silently
 * no-opped yet reported Sent, no redelivery dedupe. Here every
 * terminal path fires exactly one callback, any send failure is
 * Disconnected, and a repeated nonce is a duplicate. */
enum class Outcome { Sent, Disconnected, Ignored, Unresolved,
                     Duplicate };
struct Hooks {
  std::function<bool()> isConnected;
  std::function<std::optional<std::string>(const std::string&)>
      resolvePeerIdForSession;
  /* Return false (or throw) when the send did not happen. */
  std::function<bool(const std::string&,const std::string&,
                     const std::string&)> sendPrivateIm;
  std::function<bool(const std::string&,const std::string&)>
      sendGroupChat;
  std::function<void(const Request&)> onReplySent;
  std::function<void(const Request&)> onReplyDisconnected;
  std::function<void(const Request&)> onReplyUnresolved;
};
struct Dispatcher {
  Hooks hooks;
  std::set<std::string> seenNonces;
  static constexpr std::size_t kMaxSeenNonces = 256;
  Outcome dispatch(const std::optional<Request>& req){
    if(!req) return Outcome::Ignored;
    const Request& r=*req;
    if(!r.nonce.empty() && seenNonces.count(r.nonce))
      return Outcome::Duplicate;
    auto finish=[&](Outcome o,
                    const std::function<void(const Request&)>& cb){
      if(!r.nonce.empty()){
        if(seenNonces.size()>=kMaxSeenNonces) seenNonces.clear();
        seenNonces.insert(r.nonce); }
      if(cb) cb(r);
      return o; };
    bool connected=false;
    try{ connected=hooks.isConnected && hooks.isConnected(); }
    catch(...){ connected=false; }
    if(!connected)
      return finish(Outcome::Disconnected,hooks.onReplyDisconnected);
    bool dispatched=false;
    try{
      if(r.target.isGroup()){
        dispatched=hooks.sendGroupChat &&
            hooks.sendGroupChat(r.target.groupId,r.replyText);
      } else {
        std::string peer=r.target.peerId;
        if(peer.empty() && !r.target.sessionId.empty() &&
           hooks.resolvePeerIdForSession){
          auto resolved=
              hooks.resolvePeerIdForSession(r.target.sessionId);
          if(resolved && isValidUuid(*resolved))
            peer=normalizeUuid(*resolved); }
        if(peer.empty())
          return finish(Outcome::Unresolved,hooks.onReplyUnresolved);
        dispatched=hooks.sendPrivateIm &&
            hooks.sendPrivateIm(peer,r.replyText,r.target.title);
      }
    } catch(...){ dispatched=false; }
    if(!dispatched)
      return finish(Outcome::Disconnected,hooks.onReplyDisconnected);
    return finish(Outcome::Sent,hooks.onReplySent); }
};

/* D-C532-4: tracked thread. Outgoing reply appends WITHOUT
 * inflating unread (origin behaviour kept); unknown conversation
 * and blank text return nullopt so the caller falls back to a
 * standalone sent-update; lines bounded, sender cleaned. */
struct ThreadLine {
  std::string text, senderName;
  std::int64_t timestampMs=0;
  bool outgoing=false;
};
struct Conversation {
  std::string key, title, channelId;
  int notificationId=0;
  int totalUnreadCount=0;
  std::deque<ThreadLine> lines;
};
struct Snapshot {
  std::string key, title;
  int notificationId=0, totalUnreadCount=0;
  std::vector<ThreadLine> messages;
  std::vector<std::string> inboxLines;
  std::string latestLine;
  std::int64_t latestTimestampMs=0;
};
inline Snapshot snapshotOf(const Conversation& c){
  Snapshot s; s.key=c.key; s.title=c.title;
  s.notificationId=c.notificationId;
  s.totalUnreadCount=c.totalUnreadCount;
  for(auto& l:c.lines){
    s.messages.push_back(l);
    s.inboxLines.push_back(l.outgoing
        ? (l.senderName.empty()?"You":l.senderName)+": "+l.text
        : l.text); }
  if(!s.inboxLines.empty()){
    s.latestLine=s.inboxLines.back();
    s.latestTimestampMs=c.lines.back().timestampMs; }
  return s; }
struct ThreadStore {
  std::map<std::string,Conversation> conversations;
  std::optional<Snapshot> recordIncoming(
      const std::string& key, const std::string& title,
      const std::string& channelId, int notificationId,
      const std::string& senderName, const std::string& text,
      std::int64_t timestampMs){
    std::string clean=cleanText(text,kMaxLineChars,false);
    if(clean.empty() || key.empty()) return std::nullopt;
    auto& c=conversations[key];
    c.key=key; c.title=cleanTitle(title); c.channelId=channelId;
    c.notificationId=notificationId;
    c.totalUnreadCount++;
    c.lines.push_back({clean,cleanTitle(senderName),timestampMs,false});
    while(c.lines.size()>kMaxThreadLines) c.lines.pop_front();
    return snapshotOf(c); }
  std::optional<Snapshot> recordOutgoingReply(
      const std::string& key, const std::string& senderName,
      const std::string& text, std::int64_t timestampMs){
    auto it=conversations.find(key);
    if(it==conversations.end()) return std::nullopt;
    std::string clean=cleanText(text,kMaxLineChars,false);
    if(clean.empty()) return std::nullopt;
    std::string sender=cleanTitle(senderName);
    if(sender.empty()) sender="You";
    auto& c=it->second;
    /* Monotonic display time: a stale clock never reorders thread. */
    std::int64_t ts=timestampMs;
    if(!c.lines.empty()) ts=std::max(ts,c.lines.back().timestampMs);
    c.lines.push_back({clean,sender,ts,true});
    while(c.lines.size()>kMaxThreadLines) c.lines.pop_front();
    return snapshotOf(c); }
};

/* D-C532-5: presentation plans. Sent update re-posts the whole
 * tracked thread when available (origin fallback dropped prior
 * messages); disconnected plan PRESERVES the reply text for retry
 * and the unread count instead of replacing the thread with a
 * bare error (origin lost both). */
struct SentUpdatePlan {
  std::string title, contentText, channelId, groupKey;
  int notificationId=0;
  bool groupConversation=false, onlyAlertOnce=true, autoCancel=true;
  bool threadPreserved=false;
  std::vector<ThreadLine> messages;
  bool replyActionAttached=true;
};
inline SentUpdatePlan sentUpdatePlan(
    const Request& r, const std::string& senderName,
    std::int64_t timestampMs,
    const std::optional<Snapshot>& tracked){
  SentUpdatePlan p;
  p.title=r.target.conversationTitle();
  p.contentText=r.replyText;
  p.channelId=r.channelId; p.groupKey=r.groupKey;
  p.notificationId=r.notificationId;
  p.groupConversation=r.target.isGroup();
  if(tracked && !tracked->messages.empty()){
    p.messages=tracked->messages; p.threadPreserved=true; }
  else {
    std::string sender=cleanTitle(senderName);
    p.messages.push_back({cleanText(r.replyText,kMaxLineChars,false),
                          sender.empty()?"You":sender,
                          timestampMs,true}); }
  return p; }
struct DisconnectedPlan {
  std::string title, failureTextKey, reconnectLabelKey;
  std::string preservedReplyText, channelId, groupKey;
  int notificationId=0;
  bool onlyAlertOnce=true, autoCancel=true, isErrorCategory=true;
  DeepLink reconnectLink;
};
inline DisconnectedPlan disconnectedPlan(const Request& r){
  DisconnectedPlan p;
  p.title=r.target.conversationTitle();
  p.failureTextKey="notif_direct_reply_disconnected_text";
  p.reconnectLabelKey="notif_direct_reply_disconnected_action";
  p.preservedReplyText=r.replyText;
  p.channelId=r.channelId; p.groupKey=r.groupKey;
  p.notificationId=r.notificationId;
  p.reconnectLink=toDeepLink(r.target,true);
  return p; }

/* D-C532-6: reconnect deep-link handling (ViewerHost slice). */
enum class ConnState { Connected, Connecting, Reconnecting,
                       Disconnected, LoggedOut };
enum class ReconnectAction { None, RetryActiveRecovery,
                             ScheduleAutoReconnect };
struct ReconnectDecision {
  ReconnectAction action=ReconnectAction::None;
  bool userWantsConnected=false, resetIfExhausted=false;
};
inline ReconnectDecision reconnectDecision(bool reconnect,
                                           ConnState state){
  ReconnectDecision d;
  if(!reconnect) return d;
  if(state==ConnState::Reconnecting)
    d.action=ReconnectAction::RetryActiveRecovery;
  else if(state==ConnState::Disconnected){
    d.action=ReconnectAction::ScheduleAutoReconnect;
    d.userWantsConnected=true; d.resetIfExhausted=true; }
  return d; }

/* D-C532-7: Linux/Qt6 translation. freedesktop inline-reply is a
 * server capability, not a given: attach the reply action only
 * when advertised, else the notification opens the conversation
 * (default action) where the docked chat panel takes the reply.
 * Generated/suggested replies stay OFF (origin enabled them);
 * no new XDG keys; strings via catalogue keys below. */
struct ReplyActionPlan {
  bool attachInlineReply=false;
  std::string actionId="inline-reply";
  std::string placeholderHint="x-kde-reply-placeholder-text";
  std::string submitHint="x-kde-reply-submit-button-text";
  std::string labelKey="notif_action_reply";
  bool showsUserInterface=false;
  bool allowGeneratedReplies=false;
  std::string fallbackActionId="default";
};
inline ReplyActionPlan replyActionPlan(
    const std::vector<std::string>& serverCapabilities,
    bool channelReplyEligible){
  ReplyActionPlan p;
  bool capable=std::find(serverCapabilities.begin(),
                         serverCapabilities.end(),
                         "inline-reply")!=serverCapabilities.end();
  p.attachInlineReply=capable && channelReplyEligible;
  return p; }
inline std::vector<std::string> stringKeys(){
  return {"notif_action_reply","notif_direct_reply_you",
          "notif_direct_reply_disconnected_text",
          "notif_direct_reply_disconnected_action"}; }
}  // namespace linkpoint::chatdirectreply
