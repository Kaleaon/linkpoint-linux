/* Mirror cycle 532 harness: chat direct reply. */
#include "linkpoint_linux/ChatDirectReply.h"
#include "linkpoint_base.h"
#include <cstdio>
#include <cstring>
#include <stdexcept>
using namespace linkpoint::chatdirectreply;
static int fails=0;
static void ck(const char*n,bool ok){printf("[%s] %s\n",ok?"ok":"FAIL",n);if(!ok)fails++;}
static const char* PEER="11111111-2222-3333-4444-555555555555";
static const char* SESS="aaaaaaaa-bbbb-cccc-dddd-eeeeeeeeeeee";
static const char* GROUP="12345678-1234-1234-1234-123456789abc";
int main(){
  ck("pr 381",kPr==381);
  ck("merge short",std::strcmp(kMergeShaShort,"3bb6ed93")==0);
  ck("key",std::strcmp(kKeyTextReply,"key_direct_reply_text")==0);
  ck("plan ok",planOk(1,1,1,1,1,1,1,1,1,1)&&!planOk(1,1,1,1,1,1,1,1,1,0));
  /* sanitize */
  ck("sanitize trim",sanitizeReplyText("  Hello there! \n").value()=="Hello there!");
  ck("sanitize null-ish blank",!sanitizeReplyText(""));
  ck("sanitize ws blank",!sanitizeReplyText("   \t\n  "));
  ck("sanitize controls stripped",sanitizeReplyText("a\x01\x02 b").value()=="a b");
  ck("sanitize keeps newline",sanitizeReplyText("a\nb").value()=="a\nb");
  { bool tr=false; auto v=sanitizeReplyText(std::string(2000,'x'),&tr);
    ck("sanitize cap",v&&v->size()==kMaxReplyChars);
    ck("sanitize truncation flagged",tr); }
  { bool tr=true; sanitizeReplyText("hi",&tr); ck("no truncation flag",!tr); }
  ck("title clean cap",cleanTitle("  A\x07lice  ").size()==5);
  ck("title flatten",cleanTitle("a\n b")=="a b");
  /* uuid */
  ck("uuid valid",isValidUuid(PEER)&&isValidUuid(SESS));
  ck("uuid null rejected",!isValidUuid("00000000-0000-0000-0000-000000000000"));
  ck("uuid malformed",!isValidUuid("not-a-uuid")&&!isValidUuid(""));
  ck("uuid normalize",normalizeUuid("AAAAAAAA-BBBB-CCCC-DDDD-EEEEEEEEEEEE")==SESS);
  /* targets */
  auto im=privateImTarget(PEER,SESS,"Alice Resident");
  ck("im target",im&&im->peerId==PEER&&im->sessionId==SESS);
  ck("im title",im->conversationTitle()=="Alice Resident");
  ck("im key",im->conversationKey().value()==std::string("im:")+PEER);
  ck("im channel",std::strcmp(im->channelId(),"private_im")==0);
  auto sessOnly=privateImTarget("",SESS,"");
  ck("session only ok",sessOnly&&sessOnly->primaryId()==SESS);
  ck("blank title fallback",sessOnly->conversationTitle()=="Resident");
  ck("blank title key",sessOnly->titleFallbackKey()=="notify.fallback_resident");
  ck("im no ids rejected",!privateImTarget("","","x"));
  ck("im malformed peer rejected even with session",!privateImTarget("bad",SESS,"x"));
  auto grp=groupChatTarget(GROUP,"Builders Brewery");
  ck("group target",grp&&grp->isGroup()&&grp->groupId==GROUP);
  ck("group key",grp->conversationKey().value()==std::string("group:")+GROUP);
  ck("group channel",std::strcmp(grp->channelId(),"group_chat")==0);
  ck("group blank title",groupChatTarget(GROUP,"")->conversationTitle()=="Group");
  ck("group malformed rejected",!groupChatTarget("nope","x"));
  /* eligibility */
  ck("eligible im",replyEligible("private_im","PRIVATE_IM",true));
  ck("eligible group",replyEligible("group_chat","GROUP_CHAT",true));
  ck("ineligible group wrong dest",!replyEligible("group_chat","PRIVATE_IM",true));
  ck("ineligible im wrong dest",!replyEligible("private_im","GROUP_CHAT",true));
  ck("ineligible no target",!replyEligible("private_im","PRIVATE_IM",false));
  ck("ineligible local",!replyEligible("local_chat","LOCAL_CHAT",true));
  /* deep link */
  auto dl=toDeepLink(*im,true);
  ck("deeplink im",dl.destination=="PRIVATE_IM"&&dl.targetId==PEER&&dl.reconnect);
  auto dle=deepLinkExtras(dl);
  ck("deeplink reconnect extra",dle["app.linkpoint.extra.NOTIFICATION_RECONNECT"]=="true");
  ck("deeplink no notices extra",!dle.count("app.linkpoint.extra.NOTIFICATION_SHOW_NOTICES"));
  ck("bool extra",parseBoolExtra("TRUE")&&!parseBoolExtra("yes")&&!parseBoolExtra(""));
  ck("deeplink group",toDeepLink(*grp).destination=="GROUP_CHAT");
  /* extras round trip */
  auto extras=toExtrasMap(*im,2100,"nonce-1");
  auto parsed=parseExtras(extras,"  On my way! ");
  ck("parse im",parsed&&parsed->target.peerId==PEER&&parsed->replyText=="On my way!");
  ck("parse im ids",parsed->notificationId==2100&&parsed->channelId=="private_im");
  ck("parse nonce",parsed->nonce=="nonce-1");
  auto gparsed=parseExtras(toExtrasMap(*grp,2101),"See you!");
  ck("parse group",gparsed&&gparsed->target.groupId==GROUP&&gparsed->channelId=="group_chat");
  ck("parse blank reply rejected",!parseExtras(extras,"   "));
  { auto m=extras; m["linkpoint_direct_reply_target_type"]="unknown";
    ck("parse unknown type rejected",!parseExtras(m,"hi")); }
  { auto m=toExtrasMap(*grp,2101); m["linkpoint_direct_reply_group_id"]="not-a-uuid";
    ck("parse bad group rejected",!parseExtras(m,"hi")); }
  { auto m=extras; m["linkpoint_direct_reply_channel_id"]="group_chat";
    ck("parse channel mismatch rejected",!parseExtras(m,"hi")); }
  { auto m=extras; m["linkpoint_direct_reply_group_key"]="evil";
    ck("parse group key mismatch rejected",!parseExtras(m,"hi")); }
  { auto m=extras; m.erase("linkpoint_direct_reply_channel_id");
    m.erase("linkpoint_direct_reply_group_key");
    auto p=parseExtras(m,"hi");
    ck("parse defaults channel/group",p&&p->channelId=="private_im"&&p->groupKey==kGroupKeyMessages); }
  { auto m=extras; m["linkpoint_direct_reply_notification_id"]="-5";
    auto p=parseExtras(m,"hi");
    ck("parse fallback notif id",p&&p->notificationId>=kFallbackNotifBase); }
  { auto m=extras; m["linkpoint_direct_reply_notification_id"]="12x";
    ck("parse bad notif id rejected",!parseExtras(m,"hi")); }
  ck("fallback id deterministic",fallbackNotificationId(*im)==fallbackNotificationId(*im));
  /* request codes */
  int code=requestCodeFor(*im,2100);
  ck("request code range",code>=kRequestCodeOffset&&code<kRequestCodeOffset+kRequestCodeSpan);
  ck("request code deterministic",code==requestCodeFor(*im,2100));
  ck("request code differs group",code!=requestCodeFor(*grp,2101));
  { RequestCodeRegistry reg;
    int a=reg.allocate(*im,2100), b=reg.allocate(*im,2100);
    ck("registry stable",a==b);
    int c=reg.allocate(*grp,2101);
    ck("registry distinct",c!=a&&c>=kRequestCodeOffset); }
  /* dispatcher */
  { int sentIm=0,sentGrp=0,sentCb=0,discCb=0,unresCb=0;
    std::string lastPeer,lastText;
    Dispatcher d; d.hooks.isConnected=[]{return true;};
    d.hooks.resolvePeerIdForSession=[](const std::string&s)->std::optional<std::string>{
      if(s==SESS) return std::string(PEER);
      return std::nullopt; };
    d.hooks.sendPrivateIm=[&](const std::string&p,const std::string&t,const std::string&){
      sentIm++; lastPeer=p; lastText=t; return true; };
    d.hooks.sendGroupChat=[&](const std::string&,const std::string&){sentGrp++;return true;};
    d.hooks.onReplySent=[&](const Request&){sentCb++;};
    d.hooks.onReplyDisconnected=[&](const Request&){discCb++;};
    d.hooks.onReplyUnresolved=[&](const Request&){unresCb++;};
    ck("dispatch null ignored",d.dispatch(std::nullopt)==Outcome::Ignored);
    ck("dispatch im sent",d.dispatch(parsed)==Outcome::Sent);
    ck("dispatch im routed",sentIm==1&&lastPeer==PEER&&lastText=="On my way!");
    ck("dispatch duplicate nonce",d.dispatch(parsed)==Outcome::Duplicate);
    ck("duplicate not resent",sentIm==1&&sentCb==1);
    auto so=parseExtras(toExtrasMap(*sessOnly,2102),"Resolved");
    ck("dispatch session resolved",d.dispatch(so)==Outcome::Sent&&sentIm==2);
    auto ghost=privateImTarget("","99999999-8888-7777-6666-555555555555","Ghost");
    auto gr=parseExtras(toExtrasMap(*ghost,2103),"Hello?");
    ck("dispatch unresolved outcome",d.dispatch(gr)==Outcome::Unresolved);
    ck("unresolved callback fires",unresCb==1&&discCb==0);
    ck("dispatch group sent",d.dispatch(gparsed)==Outcome::Sent&&sentGrp==1);
    ck("sent callbacks",sentCb==3); }
  { int discCb=0,sentCb=0;
    Dispatcher d; bool connected=false; bool throwSend=false;
    d.hooks.isConnected=[&]{return connected;};
    d.hooks.sendPrivateIm=[&](const std::string&,const std::string&,const std::string&)->bool{
      if(throwSend) throw std::runtime_error("boom");
      return true; };
    d.hooks.sendGroupChat=[&](const std::string&,const std::string&)->bool{
      if(throwSend) throw 42;
      return true; };
    d.hooks.onReplySent=[&](const Request&){sentCb++;};
    d.hooks.onReplyDisconnected=[&](const Request&){discCb++;};
    auto r1=parseExtras(toExtrasMap(*im,4300),"online?");
    ck("dispatch disconnected",d.dispatch(r1)==Outcome::Disconnected);
    ck("disconnected callback",discCb==1&&sentCb==0);
    connected=true; throwSend=true;
    auto r2=parseExtras(toExtrasMap(*grp,4301),"fallback");
    ck("dispatch any throw disconnected",d.dispatch(r2)==Outcome::Disconnected);
    ck("throw callback",discCb==2);
    Dispatcher d2; /* no hooks at all: never false-Sent */
    auto r3=parseExtras(toExtrasMap(*im,4302),"hi");
    ck("no hooks disconnected",d2.dispatch(r3)==Outcome::Disconnected); }
  /* thread store */
  { ThreadStore store;
    std::string key=im->conversationKey().value();
    auto s1=store.recordIncoming(key,"Alice","private_im",2100,"Alice","Hey, free?",1000);
    ck("incoming unread 1",s1&&s1->totalUnreadCount==1&&s1->messages.size()==1);
    auto s2=store.recordOutgoingReply(key,"You","Yes, jumping in!",2000);
    ck("outgoing unread unchanged",s2&&s2->totalUnreadCount==1);
    ck("outgoing appended",s2->messages.size()==2&&s2->messages[1].outgoing);
    ck("latest prefixed",s2->latestLine=="You: Yes, jumping in!");
    ck("outgoing unknown convo null",!store.recordOutgoingReply("im:nope","You","hi",3000));
    ck("outgoing blank null",!store.recordOutgoingReply(key,"You","  ",3000));
    auto s3=store.recordOutgoingReply(key,"","again",1500);
    ck("sender fallback you",s3->messages.back().senderName=="You");
    ck("timestamp monotonic",s3->messages.back().timestampMs>=2000);
    for(int i=0;i<6;i++) store.recordIncoming(key,"Alice","private_im",2100,"Alice","m",4000+i);
    auto s4=store.recordOutgoingReply(key,"You","last",5000);
    ck("thread capped",s4->messages.size()==kMaxThreadLines);
    ck("inbox lines match",s4->inboxLines.size()==s4->messages.size()); }
  /* plans */
  { ThreadStore store; std::string key=im->conversationKey().value();
    store.recordIncoming(key,"Alice Resident","private_im",2100,"Alice","Hey?",1000);
    auto snap=store.recordOutgoingReply(key,"You","On my way!",2000);
    auto plan=sentUpdatePlan(*parsed,"You",2000,snap);
    ck("sent plan thread preserved",plan.threadPreserved&&plan.messages.size()==2);
    ck("sent plan fields",plan.title=="Alice Resident"&&plan.onlyAlertOnce&&plan.replyActionAttached);
    auto solo=sentUpdatePlan(*parsed,"",2000,std::nullopt);
    ck("sent plan solo fallback",!solo.threadPreserved&&solo.messages.size()==1&&solo.messages[0].senderName=="You");
    auto dp=disconnectedPlan(*parsed);
    ck("disconnected preserves reply",dp.preservedReplyText=="On my way!");
    ck("disconnected reconnect link",dp.reconnectLink.reconnect&&dp.reconnectLink.destination=="PRIVATE_IM");
    ck("disconnected keys",dp.failureTextKey=="notif_direct_reply_disconnected_text"&&dp.reconnectLabelKey=="notif_direct_reply_disconnected_action");
    ck("disconnected error category",dp.isErrorCategory&&dp.notificationId==2100); }
  /* reconnect decision */
  ck("reconnect off none",reconnectDecision(false,ConnState::Disconnected).action==ReconnectAction::None);
  ck("reconnect retry",reconnectDecision(true,ConnState::Reconnecting).action==ReconnectAction::RetryActiveRecovery);
  { auto d=reconnectDecision(true,ConnState::Disconnected);
    ck("reconnect schedule",d.action==ReconnectAction::ScheduleAutoReconnect&&d.userWantsConnected&&d.resetIfExhausted); }
  ck("reconnect connected none",reconnectDecision(true,ConnState::Connected).action==ReconnectAction::None);
  ck("reconnect loggedout none",reconnectDecision(true,ConnState::LoggedOut).action==ReconnectAction::None);
  /* linux capability plan + strings */
  { auto p=replyActionPlan({"actions","inline-reply"},true);
    ck("inline reply capable",p.attachInlineReply&&p.actionId=="inline-reply");
    ck("no generated replies",!p.allowGeneratedReplies&&!p.showsUserInterface); }
  ck("inline reply incapable fallback",!replyActionPlan({"actions"},true).attachInlineReply);
  ck("inline reply ineligible",!replyActionPlan({"inline-reply"},false).attachInlineReply);
  ck("string keys 4",stringKeys().size()==4);
  /* ABI */
  { int64_t v=0; ck("abi constant",lp_c532_reply_constant(0,&v)==LP_OK&&v==381);
    ck("abi constant cycle",lp_c532_reply_constant(5,&v)==LP_OK&&v==532);
    ck("abi constant bad",lp_c532_reply_constant(99,&v)!=LP_OK);
    const char* s=nullptr;
    ck("abi string",lp_c532_reply_string(1,&s)==LP_OK&&std::strcmp(s,"chat_direct_reply_harness")==0);
    int32_t out=-1;
    ck("abi decision im",lp_c532_reply_decision(0,&out)==LP_OK&&out==1);
    ck("abi decision group",lp_c532_reply_decision(1,&out)==LP_OK&&out==1);
    ck("abi decision bad",lp_c532_reply_decision(7,&out)!=LP_OK);
    ck("abi plan",lp_c532_reply_plan(1,1,1,1,1,1,1,1,1,1,&out)==LP_OK&&out==1);
    ck("abi plan false",lp_c532_reply_plan(1,1,1,1,1,1,1,1,1,0,&out)==LP_OK&&out==0); }
  printf("%s chat_direct_reply\n",fails?"FAIL":"PASS");
  return fails?1:0;
}
