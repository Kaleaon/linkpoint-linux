/* Mirror cycle 518 harness: PR #393 presence slice. */
#include "linkpoint_linux/PresenceSnapshot.h"
#include "linkpoint_base.h"
#include <cstdio>
#include <cstring>
using namespace linkpoint::presence;
static int fails = 0;
static void ck(const char* n, bool ok) {
  printf("[%s] %s\n", ok ? "ok" : "FAIL", n);
  if (!ok) fails++;
}
static Snapshot conn() {
  Snapshot s; s.connected = true; s.regionName = "Ahern";
  s.onlineFriendsCount = 3; s.unreadImCount = 2;
  return s;
}
int main() {
  ck("pr 393", kPr == 393);
  ck("merge sha len", std::strlen(kMergeSha) == 40);
  ck("head sha len", std::strlen(kHeadSha) == 40);
  ck("constants exact", kDefaultMinIntervalMs == 750 &&
     kUnreadBadgeCap == 99 && kRegionMaxBytes == 128);
  ck("store name", std::strcmp(kStoreName,
     "linkpoint_session_presence") == 0);
  /* D-C518-1 normalization */
  { Snapshot s = conn(); s.connected = false;
    s.voiceActive = true; s.voiceMuted = true;
    s.presenceStatus = Status::Busy;
    Snapshot n = s.normalized();
    ck("offline collapses wholesale", !n.connected &&
       !n.regionName && n.onlineFriendsCount == 0 &&
       n.unreadImCount == 0 && !n.voiceActive &&
       !n.voiceMuted && n.presenceStatus == Status::Online);
    ck("offline not away", !n.isAway()); }
  { Snapshot s = conn(); s.regionName = "  Ahern  ";
    ck("region trimmed", s.normalized().regionName &&
       *s.normalized().regionName == "Ahern"); }
  { Snapshot s = conn(); s.regionName = "   ";
    ck("blank region null", !s.normalized().regionName); }
  { Snapshot s = conn(); s.onlineFriendsCount = -4;
    s.unreadImCount = -1;
    Snapshot n = s.normalized();
    ck("counts clamp zero", n.onlineFriendsCount == 0 &&
       n.unreadImCount == 0); }
  { Snapshot s = conn(); s.voiceMuted = true;
    ck("muted cleared voice inactive",
       !s.normalized().voiceMuted);
    s.voiceActive = true;
    ck("muted kept voice active", s.normalized().voiceMuted); }
  { Snapshot s = conn();
    s.regionName = std::string("Ah\x01" "ern\x7f");
    ck("region control stripped",
       *s.normalized().regionName == "Ahern");
    s.regionName = std::string(300, 'x');
    ck("region capped 128",
       s.normalized().regionName->size() == 128); }
  { Snapshot s = conn(); s.presenceStatus = Status::Away;
    ck("away isAway", s.isAway());
    s.presenceStatus = Status::Busy;
    ck("busy isAway pinned", s.isAway());
    s.presenceStatus = Status::Online;
    ck("online not away", !s.isAway()); }
  ck("status keys", std::strcmp(statusKey(Status::Online),
     "ONLINE") == 0 && std::strcmp(statusKey(Status::Busy),
     "BUSY") == 0);
  ck("status fromKey case", statusFromKey("away") ==
     Status::Away && statusFromKey(" Busy ") == Status::Busy);
  ck("status fromKey default", statusFromKey("bogus") ==
     Status::Online && statusFromKey("") == Status::Online);
  /* D-C518-2 throttler */
  { Throttler t;
    auto r = t.submit(conn(), 1000);
    ck("first publish immediate", r && r->connected);
    ck("duplicate suppressed", !t.submit(conn(), 1100));
    Snapshot s = conn(); s.onlineFriendsCount = 4;
    ck("friend churn throttled", !t.submit(s, 1200));
    ck("pending retained", t.hasPending());
    ck("pending deadline", t.pendingDeadlineMs() == 1750);
    ck("flush early no-op", !t.flushIfDue(1749));
    r = t.flushIfDue(1750);
    ck("flush at deadline", r && r->onlineFriendsCount == 4);
    ck("pending cleared", !t.hasPending() &&
       t.pendingDeadlineMs() == -1); }
  { Throttler t; t.submit(conn(), 0);
    Snapshot s = conn(); s.onlineFriendsCount = 9;
    t.submit(s, 100);
    ck("duplicate clears pending",
       !t.submit(conn(), 200) && !t.hasPending()); }
  { Throttler t; t.submit(conn(), 0);
    Snapshot s = conn(); s.onlineFriendsCount = 9;
    t.submit(s, 100);
    auto r = t.flushIfDue(200, true);
    ck("forced flush", r && r->onlineFriendsCount == 9); }
  { Throttler t; t.minIntervalMs = 5000; t.submit(conn(), 0);
    Snapshot s = conn(); s.regionName = "Da Boom";
    ck("region bypass", t.submit(s, 10).has_value());
    s.unreadImCount = 5;
    ck("unread arrival bypass", t.submit(s, 20).has_value());
    s.unreadImCount = 1;
    ck("unread decrease throttled", !t.submit(s, 30));
    s = conn(); s.regionName = "Da Boom";
    s.unreadImCount = 5; s.voiceActive = true;
    ck("voice active bypass", t.submit(s, 40).has_value());
    s.voiceMuted = true;
    ck("voice mute bypass", t.submit(s, 50).has_value());
    s.presenceStatus = Status::Away;
    ck("presence bypass", t.submit(s, 60).has_value());
    ck("offline bypass",
       t.submit(offlineSnapshot(), 70).has_value()); }
  { Throttler t; t.submit(conn(), 0);
    Snapshot s = conn(); s.onlineFriendsCount = 8;
    ck("cooldown elapsed immediate",
       t.submit(s, 750).has_value()); }
  { Throttler t; t.submit(conn(), 0);
    Snapshot s = conn(); s.onlineFriendsCount = 8;
    ck("force immediate", t.submit(s, 10, true).has_value()); }
  { Throttler t; t.minIntervalMs = 0;
    ck("zero interval falls back", t.interval() == 750);
    t.minIntervalMs = -5;
    ck("negative interval falls back", t.interval() == 750); }
  { Throttler t; t.submit(conn(), 0);
    Snapshot s = conn(); s.onlineFriendsCount = 8;
    t.submit(s, 100); t.reset();
    ck("reset clears", !t.hasPending() &&
       !t.lastPublished.has_value());
    ck("after reset first immediate",
       t.submit(s, 110).has_value()); }
  ck("immediate predicate friends no",
     !isImmediatePriorityChange(conn(), [] {
       Snapshot s = conn(); s.onlineFriendsCount = 9;
       return s; }()));
  /* D-C518-3 presentation */
  { Presentation p = present(offlineSnapshot());
    ck("offline presentation", !p.isConnected &&
       p.regionTitle == "Offline" &&
       p.statusBadge == "Offline" &&
       p.onlineFriendsCount == 0 && !p.unreadImBadge &&
       p.accent == Accent::Offline); }
  { Presentation p = present(conn());
    ck("connected presentation", p.isConnected &&
       p.regionTitle == "Ahern" && p.statusBadge == "Online" &&
       p.onlineFriendsCount == 3 && p.unreadImBadge &&
       *p.unreadImBadge == "2" && p.accent == Accent::Online); }
  { Snapshot s = conn(); s.regionName.reset();
    ck("unknown region em dash",
       present(s).regionTitle == "\xE2\x80\x94"); }
  { Snapshot s = conn(); s.unreadImCount = 0;
    ck("badge absent zero", !present(s).unreadImBadge);
    s.unreadImCount = 99;
    ck("badge 99", *present(s).unreadImBadge == "99");
    s.unreadImCount = 100;
    ck("badge 99plus", *present(s).unreadImBadge == "99+"); }
  { Snapshot s = conn(); s.presenceStatus = Status::Busy;
    Presentation p = present(s);
    ck("busy badge distinct away accent",
       p.statusBadge == "Busy" && p.isAway &&
       p.accent == Accent::Away); }
  ck("destinations wire tab label",
     std::strcmp(destinationWire(Destination::Chat),
       "chat") == 0 &&
     std::strcmp(destinationTab(Destination::People),
       "PEOPLE") == 0 &&
     std::strcmp(destinationLabel(Destination::World),
       "World") == 0);
  ck("destination parse", parseDestination("people") ==
     Destination::People && !parseDestination("bogus") &&
     !parseDestination(""));
  /* D-C518-4 tiles/toggles */
  ck("voice tile offline", voiceTile(offlineSnapshot()).state ==
     TileState::Unavailable &&
     voiceTile(offlineSnapshot()).subtitle == "Offline");
  ck("voice tile voice off", voiceTile(conn()).subtitle ==
     "Voice off");
  { Snapshot s = conn(); s.voiceActive = true;
    ck("voice tile mic live", voiceTile(s).state ==
       TileState::Active && voiceTile(s).subtitle == "Mic live");
    s.voiceMuted = true;
    ck("voice tile muted", voiceTile(s).state ==
       TileState::Inactive && voiceTile(s).subtitle == "Muted");
    ck("can toggle voice", canToggleVoice(s)); }
  ck("cannot toggle voice offline",
     !canToggleVoice(offlineSnapshot()) &&
     !canToggleVoice(conn()));
  ck("away tile offline", awayTile(offlineSnapshot()).state ==
     TileState::Unavailable);
  ck("away tile online", awayTile(conn()).state ==
     TileState::Inactive && awayTile(conn()).subtitle ==
     "Online");
  { Snapshot s = conn(); s.presenceStatus = Status::Away;
    ck("away tile away", awayTile(s).state == TileState::Active &&
       awayTile(s).label == "Linkpoint Away");
    s.presenceStatus = Status::Busy;
    ck("away tile busy label", awayTile(s).state ==
       TileState::Active && awayTile(s).label ==
       "Linkpoint Busy" && awayTile(s).subtitle == "Busy"); }
  ck("next away toggle", nextAwayToggleStatus(Status::Online) ==
     Status::Away && nextAwayToggleStatus(Status::Away) ==
     Status::Online && nextAwayToggleStatus(Status::Busy) ==
     Status::Online);
  ck("away toggle guard", !awayToggleTarget(offlineSnapshot()) &&
     awayToggleTarget(conn()) == Status::Away);
  /* D-C518-5 persistence */
  ck("persistence keys 7", persistenceKeys().size() == 7 &&
     persistenceKeys()[0] == "connected" &&
     persistenceKeys()[6] == "presence_status");
  ck("persisted unconfirmed offline",
     !sanitizePersisted(conn(), false).connected);
  ck("persisted confirmed kept",
     sanitizePersisted(conn(), true).connected);
  ck("plan ok", planOk(1,1,1,1,1,1,1,1,1,1));
  ck("plan rejects stale trusted",
     !planOk(1,1,1,1,1,1,1,0,1,1));
  ck("plan rejects polling", !planOk(1,1,1,1,1,1,0,1,1,1));
  ck("plan rejects unscheduled flush",
     !planOk(1,1,1,0,1,1,1,1,1,1));
  /* C ABI */
  { int64_t v = -1;
    ck("abi constant pr",
       lp_c518_presence_constant(0, &v) == LP_OK && v == 393);
    ck("abi constant interval",
       lp_c518_presence_constant(1, &v) == LP_OK && v == 750);
    ck("abi constant badge cap",
       lp_c518_presence_constant(2, &v) == LP_OK && v == 99);
    ck("abi constant bad",
       lp_c518_presence_constant(99, &v) != LP_OK);
    ck("abi constant null",
       lp_c518_presence_constant(0, nullptr) != LP_OK); }
  { const char* s = nullptr;
    ck("abi string header", lp_c518_presence_string(0, &s) ==
       LP_OK && std::strstr(s, "PresenceSnapshot.h"));
    ck("abi string bad", lp_c518_presence_string(99, &s) !=
       LP_OK); }
  { int32_t out = -1;
    /* packed voiceTile*10 + awayTile */
    ck("abi decision offline",
       lp_c518_presence_decision(0,0,0,0,&out) == LP_OK &&
       out == 0);
    ck("abi decision mic live online",
       lp_c518_presence_decision(1,1,0,0,&out) == LP_OK &&
       out == 21);
    ck("abi decision muted busy",
       lp_c518_presence_decision(1,1,1,2,&out) == LP_OK &&
       out == 12);
    ck("abi decision bad status",
       lp_c518_presence_decision(1,1,0,9,&out) != LP_OK); }
  { int32_t out = -1;
    ck("abi plan", lp_c518_presence_plan(1,1,1,1,1,1,1,1,1,1,
       &out) == LP_OK && out == 1);
    ck("abi plan reject", lp_c518_presence_plan(1,1,1,1,1,1,1,0,
       1,1,&out) == LP_OK && out == 0); }
  printf("%s presence_snapshot_harness\n",
         fails ? "FAIL" : "PASS");
  return fails ? 1 : 0;
}
