/* chat_links_harness — cycle 485 (PR #276). */
#include "linkpoint_base.h"
#include "linkpoint_linux/ChatLinks.h"
#include <cstdio>
#include <string>
using namespace linkpoint::chatlinks;
static int checks = 0, failures = 0;
static void ck(const char* n, long long got, long long want) {
  checks++;
  if (got != want) { failures++;
    std::printf("[FAIL] %s got %lld want %lld\n", n, got, want); }
  else std::printf("[ok] %s\n", n);
}
static void cks(const char* n, std::string_view got, const char* want) {
  ck(n, got == want ? 1 : 0, 1);
}
int main() {
  ck("pr files", kPrFiles, 10);
  ck("pr additions", kPrAdditions, 806);
  ck("pr deletions", kPrDeletions, 43);
  ck("retention cap", kChatRetentionCap, 1000);

  /* Android ChatLinkParserTest vectors, reproduced */
  {
    std::string t = "Meet at secondlife://Ahern/128/128/30 or "
        "sl://Sandbox%20Cordova/64/64/25 or "
        "hop://hg.osgrid.org:80/Wright%20Plaza/128/128/23";
    auto s = parseChatLinks(t);
    ck("schemes count", (long long)s.size(), 3);
    ck("s0 kind", (int)s[0].kind, (int)ChatLinkKind::Slurl);
    cks("s0 raw", s[0].rawText, "secondlife://Ahern/128/128/30");
    cks("s0 region", s[0].slurl->region, "Ahern");
    ck("s0 x", s[0].slurl->x, 128); ck("s0 y", s[0].slurl->y, 128);
    ck("s0 z", s[0].slurl->z, 30);
    ck("s0 span text", t.substr(s[0].start,
       s[0].endExclusive - s[0].start) == s[0].rawText, 1);
    cks("s1 region", s[1].slurl->region, "Sandbox Cordova");
    ck("s1 x", s[1].slurl->x, 64); ck("s1 z", s[1].slurl->z, 25);
    cks("s2 region", s[2].slurl->region, "Wright Plaza");
    cks("s2 grid host", s[2].slurl->gridHost, "hg.osgrid.org:80");
  }
  {
    auto s = parseChatLinks(
        "Links: https://maps.secondlife.com/secondlife/Ahern/10/20/30, "
        "http://slurl.com/secondlife/Morris/40/50/60, and "
        "maps.secondlife.com/secondlife/Dore/12/34/56.");
    ck("web slurls count", (long long)s.size(), 3);
    ck("web slurls all slurl",
       s[0].kind == ChatLinkKind::Slurl &&
       s[1].kind == ChatLinkKind::Slurl &&
       s[2].kind == ChatLinkKind::Slurl, 1);
    cks("w0 region", s[0].slurl->region, "Ahern");
    cks("w1 region", s[1].slurl->region, "Morris");
    cks("w2 region", s[2].slurl->region, "Dore");
    cks("w2 url", s[2].url,
        "https://maps.secondlife.com/secondlife/Dore/12/34/56");
    cks("w2 raw", s[2].rawText,
        "maps.secondlife.com/secondlife/Dore/12/34/56");
  }
  {
    auto s = parseChatLinks(
        "Docs at https://community.secondlife.com/forums/ and "
        "http://example.org/guide?page=2#top!");
    ck("web count", (long long)s.size(), 2);
    ck("web0 kind", (int)s[0].kind, (int)ChatLinkKind::Web);
    cks("web0 url", s[0].url, "https://community.secondlife.com/forums/");
    ck("web0 no slurl", s[0].slurl.has_value(), 0);
    cks("web1 url", s[1].url, "http://example.org/guide?page=2#top");
  }
  {
    std::string t = "See (secondlife://Ahern/128/128/30), "
        "[https://example.com/path], "
        "https://en.wikipedia.org/wiki/Second_Life_(game)!, and "
        "https://example.org/faq?a=1?";
    auto s = parseChatLinks(t);
    ck("punct count", (long long)s.size(), 4);
    cks("p0 raw", s[0].rawText, "secondlife://Ahern/128/128/30");
    ck("p0 z", s[0].slurl->z, 30);
    cks("p1 raw", s[1].rawText, "https://example.com/path");
    cks("p2 raw", s[2].rawText,
        "https://en.wikipedia.org/wiki/Second_Life_(game)");
    cks("p3 raw", s[3].rawText, "https://example.org/faq?a=1");
    int allSpan = 1;
    for (auto& sp : s)
      if (t.substr(sp.start, sp.endExclusive - sp.start) != sp.rawText)
        allSpan = 0;
    ck("punct spans exact", allSpan, 1);
  }
  ck("empty", (long long)parseChatLinks("").size(), 0);
  ck("plain region", (long long)parseChatLinks(
      "Just normal chat with Ahern/128/128/30.").size(), 0);
  ck("broken schemes", (long long)parseChatLinks(
      "Broken secondlife:// and https:// alone").size(), 0);
  ck("js/mailto", (long long)parseChatLinks(
      "javascript:alert(1) mailto:test@example.com").size(), 0);

  /* defect pins (Linux diverges deliberately) */
  ck("mid-word scheme no link", (long long)parseChatLinks(
      "xhttps://example.org asecondlife://Ahern").size(), 0);
  ck("bad maps slurl dropped not web", (long long)parseChatLinks(
      "go https://maps.secondlife.com/secondlife/Bad%ZZ/1/2/3 now")
      .size(), 0);
  {
    auto s = parseChatLinks("**https://example.org/a** `https://x.io/b`");
    ck("markdown trim count", (long long)s.size(), 2);
    cks("markdown star trim", s[0].rawText, "https://example.org/a");
    cks("markdown tick trim", s[1].rawText, "https://x.io/b");
  }
  /* slurl semantics inherited from cycle 74 */
  {
    auto s = parseChatLinks("secondlife:///app/teleport/Ahern/300/999/5000");
    ck("app teleport count", (long long)s.size(), 1);
    ck("clamp x", s[0].slurl->x, 255);
    ck("clamp y", s[0].slurl->y, 255);
    ck("clamp z", s[0].slurl->z, 4095);
  }
  ck("app agent rejected", (long long)parseChatLinks(
      "secondlife:///app/agent/xyz").size(), 0);
  {
    auto s = parseChatLinks("secondlife://Ahern");
    ck("defaults count", (long long)s.size(), 1);
    ck("default x", s[0].slurl->x, 128);
    ck("default z", s[0].slurl->z, 30);
  }
  ck("hop hostless rejected",
     (long long)parseChatLinks("hop:///Ahern/1/2/3").size(), 0);
  ck("action slurl", (int)actionFor(ChatLinkKind::Slurl),
     (int)LinkAction::TeleportConfirm);
  ck("action web", (int)actionFor(ChatLinkKind::Web),
     (int)LinkAction::WebCaution);
  ck("web validator host blank", validWebUrl("https:///path"), 0);
  ck("web validator ok", validWebUrl("https://example.org:8443/a"), 1);
  ck("web validator bad port", validWebUrl("https://example.org:x/a"), 0);

  /* Android ChatReadCursorTest scenario, reproduced */
  {
    ChatUnreadTracker tr;
    tr.setSelf("self");
    tr.setMuted({"muted"});
    std::vector<ChatEntryLite> chat;
    auto add = [&](int64_t id, ChatChannelKind k, const char* from,
                   const char* sess, bool out, bool track = true) {
      ChatEntryLite e; e.id = id; e.kind = k;
      if (from) e.fromId = from;
      if (sess) e.sessionId = sess;
      e.outgoing = out; e.trackUnread = track;
      chat.push_back(e);
    };
    add(1, ChatChannelKind::System, nullptr, nullptr, false, false);
    tr.noteNonUnreadLocal(1);
    tr.markLocalRead(chat);
    std::map<std::string, std::vector<GroupEntryLite>> groups;
    ck("welcome total 0", tr.recompute(chat, groups).totalCount(), 0);
    add(2, ChatChannelKind::Local, "elena", nullptr, false);
    add(3, ChatChannelKind::Local, "self", nullptr, false);
    add(4, ChatChannelKind::Local, "muted", nullptr, false);
    add(5, ChatChannelKind::Im, "alice", "aliceS", false);
    add(6, ChatChannelKind::Im, "alice", "aliceS", false);
    add(7, ChatChannelKind::Im, "bob", "bobS", false);
    add(8, ChatChannelKind::Im, "self", "bobS", true);
    add(9, ChatChannelKind::Im, "muted", "mutedS", false);
    groups["g1"] = {{10, "alice", false}, {11, "alice", false}};
    auto st = tr.recompute(chat, groups);
    ck("local 1", st.localCount, 1);
    ck("im total 3", st.imTotal(), 3);
    ck("group total 2", st.groupTotal(), 2);
    ck("total 6", st.totalCount(), 6);
    ck("muted session absent", (long long)st.imCounts.count("mutedS"), 0);
    tr.markImRead(chat, "aliceS");
    st = tr.recompute(chat, groups);
    ck("after alice local", st.localCount, 1);
    ck("after alice im", st.imTotal(), 1);
    ck("alice absent", (long long)st.imCounts.count("aliceS"), 0);
    ck("bob still 1", st.imCounts["bobS"], 1);
    ck("after alice total", st.totalCount(), 4);
    tr.setMuted({"muted", "bob"});
    st = tr.recompute(chat, groups);
    ck("mute bob im 0", st.imTotal(), 0);
    ck("mute bob total 3", st.totalCount(), 3);
    tr.markGroupRead(groups, "g1");
    st = tr.recompute(chat, groups);
    ck("group read total 1", st.totalCount(), 1);
    tr.markLocalRead(chat);
    ck("all read 0", tr.recompute(chat, groups).totalCount(), 0);
    add(12, ChatChannelKind::Im, "alice", "aliceS", false);
    st = tr.recompute(chat, groups);
    ck("post-cursor alice 1", st.imCounts["aliceS"], 1);
    ck("post-cursor total 1", st.totalCount(), 1);
    /* cursor monotonic + mark-all + reset */
    tr.markImRead(chat, "aliceS");
    add(13, ChatChannelKind::Im, "bob", "bobS", false);
    tr.setMuted({"muted"});
    st = tr.recompute(chat, groups);
    ck("unmute restores bob x2", st.imCounts["bobS"], 2);
    tr.markAllImsRead(chat);
    ck("mark all ims", tr.recompute(chat, groups).imTotal(), 0);
    add(14, ChatChannelKind::ObjectIm, "object", nullptr, false);
    ck("object im counts local",
       tr.recompute(chat, groups).localCount, 1);
    tr.markAllGroupsRead(groups);
    tr.reset();
    ck("reset local cursor", (long long)tr.localCursor(), 0);
    ck("reset state total", tr.state().totalCount(), 0);
    /* null-UUID sender never mute-excluded; sessionless IM skipped */
    ChatUnreadTracker tr2;
    tr2.setMuted({kNullUuid});
    std::vector<ChatEntryLite> c2 = {
        {1, ChatChannelKind::Local, kNullUuid, std::nullopt, false, true},
        {2, ChatChannelKind::Im, "alice", std::nullopt, false, true}};
    auto st2 = tr2.recompute(c2, {});
    ck("null uuid counts", st2.localCount, 1);
    ck("sessionless im skipped", st2.imTotal(), 0);
    tr2.markImRead(c2, "never-seen");
    ck("mark empty channel noop",
       tr2.recompute(c2, {}).localCount, 1);
  }
  cks("badge hidden", badgeLabel(0), "");
  cks("badge count", badgeLabel(7), "7");
  cks("badge cap", badgeLabel(150), "99+");
  ck("plan ok", planOk(1, true, true, true, true), 1);
  ck("plan dual source rejected", planOk(1, false, true, true, true), 0);

  /* C ABI */
  {
    int64_t v = 0; const char* s = nullptr; int32_t o = 0;
    ck("abi constant files",
       lp_c485_chatlinks_constant(0, &v) == LP_OK && v == 10, 1);
    ck("abi constant cap",
       lp_c485_chatlinks_constant(3, &v) == LP_OK && v == 1000, 1);
    ck("abi constant oob",
       lp_c485_chatlinks_constant(99, &v) == LP_INVALID_ARGUMENT, 1);
    ck("abi string header",
       lp_c485_chatlinks_string(0, &s) == LP_OK &&
       std::string(s) == "include/linkpoint_linux/ChatLinks.h", 1);
    ck("abi plan", lp_c485_chatlinks_plan(1, 1, 1, 1, 1, &o) == LP_OK &&
       o == 1, 1);
    ck("abi parse slurl",
       lp_c485_chatlinks_parse(0, &o) == LP_OK && o == 3, 1);
    ck("abi parse web",
       lp_c485_chatlinks_parse(1, &o) == LP_OK && o == 2, 1);
    ck("abi unread scenario",
       lp_c485_chatlinks_unread(&o) == LP_OK && o == 6, 1);
    ck("abi null out",
       lp_c485_chatlinks_unread(nullptr) == LP_INVALID_ARGUMENT, 1);
  }
  std::printf("chat_links_harness: %d checks, %d failures\n",
              checks, failures);
  return failures ? 1 : 0;
}
