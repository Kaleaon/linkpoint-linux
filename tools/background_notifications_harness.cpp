/* Mirror cycle 512 harness: PR #382 background notifications. */
#include "linkpoint_linux/BackgroundNotifications.h"
#include "linkpoint_base.h"
#include <cstdio>
#include <cstring>
using namespace linkpoint::bgnotify;
static int fails = 0;
static void ck(const char* n, bool ok) {
  printf("[%s] %s\n", ok ? "ok" : "FAIL", n);
  if (!ok) fails++;
}
static const char* U1 = "11111111-2222-3333-4444-555555555555";
int main() {
  ck("pr 382", kPr == 382);
  ck("cap 500", kMaxGroupChatPerSession == 500);
  ck("merge sha len", std::strlen(kMergeSha) == 40);
  ck("head sha len", std::strlen(kHeadSha) == 40);
  /* D-C512-1 channels */
  auto canon = canonicalChannelIds();
  ck("four canonical", canon.size() == 4);
  ck("private_im", canon[0] == "private_im");
  ck("group_chat", canon[1] == "group_chat");
  ck("local_chat", canon[2] == "local_chat");
  ck("world_alerts", canon[3] == "world_alerts");
  auto legacy = retiredLegacyChannelIds();
  ck("three legacy", legacy.size() == 3 && legacy[0] == "localChat" &&
     legacy[1] == "groupChat" && legacy[2] == "privateIM");
  auto plan = registrationPlan();
  ck("plan 7 steps", plan.size() == 7);
  ck("create before delete", plan[0].first == "create" &&
     plan[3].first == "create" && plan[4].first == "delete");
  ck("urgency world critical", channelUrgency(Channel::WorldAlerts) == 2);
  ck("urgency im normal", channelUrgency(Channel::PrivateIm) == 1);
  ck("category im", std::strcmp(channelCategory(Channel::GroupChat),
     "im.received") == 0);
  ck("channelFor notice group", channelFor(EventKind::GroupNotice) ==
     Channel::GroupChat);
  ck("channelFor object im", channelFor(EventKind::ObjectIm) ==
     Channel::PrivateIm);
  ck("local default off", !defaultEnabled(EventKind::LocalChat));
  ck("group default on", defaultEnabled(EventKind::GroupChat));
  /* D-C512-4 guards all six kinds */
  const EventKind kinds[6] = {EventKind::PrivateIm, EventKind::ObjectIm,
    EventKind::LocalChat, EventKind::GroupChat, EventKind::GroupNotice,
    EventKind::WorldAlert};
  for (int i = 0; i < 6; i++) {
    GuardInput in; in.doNotDisturb = true;
    auto r = guard(kinds[i], in);
    char buf[64]; std::snprintf(buf, sizeof buf, "dnd suppresses kind %d", i);
    ck(buf, !r.post && r.reason == Suppress::DoNotDisturb && r.recordUnread);
  }
  for (int i = 0; i < 6; i++) {
    GuardInput in; in.owningWindowFocused = true;
    char buf[64]; std::snprintf(buf, sizeof buf, "focus suppresses kind %d", i);
    ck(buf, !guard(kinds[i], in).post);
  }
  { GuardInput in; ck("background posts", guard(EventKind::PrivateIm, in).post); }
  { GuardInput in; in.outgoing = true;
    auto r = guard(EventKind::GroupChat, in);
    ck("outgoing suppressed no unread", !r.post && !r.recordUnread); }
  { GuardInput in; in.outgoing = true;
    ck("notice outgoing flag inert", guard(EventKind::GroupNotice, in).post); }
  { GuardInput in; in.prefEnabled = false;
    ck("pref off suppressed", guard(EventKind::LocalChat, in).reason ==
       Suppress::PrefOff); }
  { GuardInput in; in.doNotDisturb = true; in.outgoing = true;
    ck("dnd before outgoing", guard(EventKind::PrivateIm, in).reason ==
       Suppress::DoNotDisturb); }
  /* D-C512-2 group tracker */
  { GroupChatTracker t;
    auto f = t.onEmission({{"a", {1}}});
    ck("first emission baseline silent", f.empty());
    f = t.onEmission({{"a", {1, 2}}, {"b", {7}}});
    ck("new group first msg + next", f.size() == 2 && f[0].second == 2 &&
       f[1].first == "b" && f[1].second == 7); }
  { GroupChatTracker t; t.onEmission({});
    auto f = t.onEmission({{"a", {1}}});
    ck("empty first then first msg posts", f.size() == 1); }
  { GroupChatTracker t; t.onEmission({});
    std::vector<int64_t> cap;
    for (int i = 1; i <= 500; i++) cap.push_back(i);
    auto f = t.onEmission({{"a", cap}});
    ck("fill to cap notifies 500", f.size() == 500);
    std::vector<int64_t> slid;
    for (int i = 2; i <= 501; i++) slid.push_back(i);
    f = t.onEmission({{"a", slid}});
    ck("past cap sliding notifies 501", f.size() == 1 && f[0].second == 501); }
  { GroupChatTracker t; t.onEmission({{"a", {5, 9}}});
    auto f = t.onEmission({{"a", {9, 9, 10, 7}}});
    ck("dup/backfill once (defect d)", f.size() == 1 && f[0].second == 10); }
  { GroupChatTracker t; t.onEmission({{"a", {3}}});
    t.onEmission({{"a", {}}}); t.onEmission({});
    auto f = t.onEmission({{"a", {3}}});
    ck("empty retains lastId (defect c)", f.empty());
    f = t.onEmission({{"a", {4}}});
    ck("after empty new id posts", f.size() == 1); }
  { GroupChatTracker t; t.onEmission({{"a", {10}}, {"b", {2}}});
    auto f = t.onEmission({{"b", {3}}});
    ck("removed group no replay", f.size() == 1 && f[0].first == "b");
    f = t.onEmission({{"a", {10}}});
    ck("rejoin old ids silent", f.empty()); }
  /* D-C512-3 notices */
  { GroupNoticeTracker t;
    ck("notice baseline silent", t.onEmission({"n1", "n2"}).empty());
    auto f = t.onEmission({"n1", "n3"});
    ck("new notice posts", f.size() == 1 && f[0] == "n3");
    ck("dup notice silent", t.onEmission({"n3"}).empty());
    t.onEmission({});
    ck("empty retains seen (defect c)", t.onEmission({"n3"}).empty()); }
  { GroupNoticeTracker t; t.onEmission({});
    ck("empty first notice posts", t.onEmission({"n1"}).size() == 1); }
  /* D-C512-5 parse */
  { auto d = parseDeepLink("GROUP_CHAT", U1, "  Crew ", "true", false,
                           false, "TRUE");
    ck("parse group", d.valid && d.targetId == U1 &&
       d.displayName == "Crew" && d.showNotices && d.reconnect); }
  { auto d = parseDeepLink("PRIVATE_IM", "not-a-uuid", "Alice", "yes",
                           false, false, "1");
    ck("malformed target dropped link valid", d.valid &&
       d.targetId.empty() && !d.showNotices && !d.reconnect); }
  { auto d = parseDeepLink("GROUP_CHAT", U1, "", "", true, true, "");
    ck("typed boolean showNotices", d.showNotices); }
  { auto d = parseDeepLink("GROUP_CHAT", U1, "", "false", false, true, "");
    ck("typed false stays false", !d.showNotices); }
  { auto d = parseDeepLink("BOGUS", U1, "", "true", false, false, "");
    ck("bogus destination invalid", !d.valid); }
  ck("uuid ok", isUuid(U1));
  ck("uuid bad dash", !isUuid("111111112222-3333-4444-555555555555"));
  ck("uuid bad hex", !isUuid("gggggggg-2222-3333-4444-555555555555"));
  ck("boolTrue case", parseBoolTrue("TrUe") && !parseBoolTrue(" true"));
  /* D-C512-6 routing */
  { auto d = parseDeepLink("PRIVATE_IM", U1, "", "", false, false, "");
    auto r = route(d, "Alice", false);
    ck("route im known name", r.route == Route::OpenPrivateIm &&
       r.labelIsLiteral && r.labelKey == "Alice" && r.clearUnread); }
  { auto d = parseDeepLink("PRIVATE_IM", U1, "Bob", "", false, false, "");
    ck("route im display wins", route(d, "Alice", false).labelKey == "Bob"); }
  { auto d = parseDeepLink("PRIVATE_IM", U1, "", "", false, false, "");
    auto r = route(d, "", false);
    ck("route im fallback catalogue", !r.labelIsLiteral &&
       r.labelKey == "notify.fallback_resident"); }
  { auto d = parseDeepLink("PRIVATE_IM", "", "", "", false, false, "");
    ck("route im no target chat tab",
       route(d, "", false).route == Route::OpenChatTab); }
  { auto d = parseDeepLink("GROUP_CHAT", U1, "", "true", false, false, "");
    auto r = route(d, "Crew", false);
    ck("route group notices", r.route == Route::OpenGroup &&
       r.setNoticeTarget && r.clearUnread); }
  { auto d = parseDeepLink("GROUP_CHAT", U1, "", "", false, false, "");
    ck("route group no notices",
       !route(d, "Crew", false).setNoticeTarget); }
  { auto d = parseDeepLink("GROUP_CHAT", "", "", "true", false, false, "");
    auto r = route(d, "", false);
    ck("route group no target tab", r.route == Route::OpenChatTab &&
       !r.setNoticeTarget); }
  { auto d = parseDeepLink("LOCAL_CHAT", "", "", "", false, false, "");
    auto r = route(d, "", false);
    ck("route local mode 0", r.route == Route::OpenLocalChat &&
       r.localChatMode == 0 && r.clearUnread); }
  { auto d = parseDeepLink("WORLD_ALERTS", "", "", "", false, false, "");
    ck("route world drawer", route(d, "", false).route == Route::OpenDrawer); }
  { auto d = parseDeepLink("LOCAL_CHAT", "", "", "", false, false, "true");
    ck("reconnect only while reconnecting",
       route(d, "", true).retryRecovery && !route(d, "", false).retryRecovery); }
  { DeepLink d; ck("invalid route none", route(d, "", true).route == Route::None); }
  /* D-C512-7 keys/plan/strings */
  ck("im key", privateImKey("x") == "im:x");
  ck("group key", groupChatKey("x") == "group:x");
  ck("notice key distinct", groupNoticeKey("x") == "notice:x" &&
     groupNoticeKey("x") != groupChatKey("x"));
  ck("sender fallback catalogue",
     senderFallbackKey() == "notify.fallback_member");
  ck("plan ok", planOk(true, false, true, true, true, true, true, true,
                       true, true));
  ck("plan logger posts rejected", !planOk(true, true, true, true, true,
                                           true, true, true, true, true));
  ck("plan double owner rejected", !planOk(true, false, false, true, true,
                                           true, true, true, true, true));
  ck("string keys 7", stringKeys().size() == 7);
  /* C ABI */
  { int64_t v = 0;
    ck("abi constant pr", lp_c512_notify_constant(0, &v) == LP_OK && v == 382);
    ck("abi constant cap", lp_c512_notify_constant(1, &v) == LP_OK && v == 500);
    ck("abi constant oob", lp_c512_notify_constant(99, &v) != LP_OK);
    ck("abi constant null", lp_c512_notify_constant(0, nullptr) != LP_OK); }
  { const char* s = nullptr;
    ck("abi string header", lp_c512_notify_string(0, &s) == LP_OK &&
       std::strstr(s, "BackgroundNotifications.h") != nullptr);
    ck("abi string channel", lp_c512_notify_string(3, &s) == LP_OK &&
       std::strcmp(s, "group_chat") == 0); }
  { int32_t out = -1;
    /* kind=group(3), focused=0,dnd=1,outgoing=0,pref=1 -> suppress dnd(2) */
    ck("abi decision dnd", lp_c512_notify_decision(3, 0, 1, 0, 1, &out) ==
       LP_OK && out == 2);
    ck("abi decision post", lp_c512_notify_decision(3, 0, 0, 0, 1, &out) ==
       LP_OK && out == 0); }
  { int32_t out = 0;
    ck("abi plan", lp_c512_notify_plan(1,0,1,1,1,1,1,1,1,1,&out) == LP_OK &&
       out == 1); }
  printf("%s background_notifications\n", fails ? "FAIL" : "PASS");
  return fails ? 1 : 0;
}
