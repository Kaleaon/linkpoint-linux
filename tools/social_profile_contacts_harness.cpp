/* Mirror cycle 613 harness: SocialProfileContacts. */
#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>
#include "linkpoint_linux/SocialProfileContacts.h"
#include "linkpoint_base.h"
using namespace linkpoint::socialprofile;
static int ok = 0, fail = 0;
static void ck(const char* n, long long got, long long want) {
  if (got == want) { ok++; std::printf("  [ok] %s\n", n); }
  else { fail++; std::printf("  [FAIL] %s got=%lld want=%lld\n", n, got, want); }
}
static std::string slurp(const char* p) {
  std::ifstream in(p); std::stringstream ss; ss << in.rdbuf(); return ss.str();
}
static const char* kA = "aaaaaaaa-0000-4000-8000-000000000001";
static const char* kB = "bbbbbbbb-0000-4000-8000-000000000002";
static const char* kC = "cccccccc-0000-4000-8000-000000000003";
int main() {
  ck("cycle", kCycle, 613);
  ck("verbs", kVerbCount, 8);
  ck("textbox max", (long long)kTextBoxMaxBytes, 254);
  ck("mute flags", kMuteFlagsDefault, 15);
  ck("nil invalid", hasValidUuid(kNilUuid), 0);
  ck("nil upper invalid",
     hasValidUuid("00000000-0000-0000-0000-000000000000"), 0);
  ck("real valid", hasValidUuid(kA), 1);
  ck("empty invalid", hasValidUuid(""), 0);
  /* D-1 gateway: every verb, no session / pending / nil */
  for (int i = 0; i < kVerbCount; ++i) {
    Verb v = static_cast<Verb>(i);
    auto no = pendingOutcome(v, false, kA);
    ck("no-session failed", (int)no.kind, (int)OutcomeKind::Failed);
    ck("no-session reason",
       no.reason == "Not connected to Second Life.", 1);
    auto pend = pendingOutcome(v, true, kA);
    ck("pending unsupported", (int)pend.kind,
       (int)OutcomeKind::Unsupported);
    ck("pending reason nonempty", !pend.reason.empty(), 1);
    ck("pending never live", pend.live(), 0);
    if (verbNeedsId(v)) {
      auto nil = pendingOutcome(v, true, kNilUuid);
      ck("nil refused failed", (int)nil.kind,
         (int)OutcomeKind::Failed);
    }
  }
  ck("fetch reason", pendingOutcome(Verb::FetchProfile, true, kA)
       .reason == "Grid profile service is not connected.", 1);
  ck("mute reason", pendingOutcome(Verb::MuteResident, true, kA)
       .reason.find("Muting residents") == 0, 1);
  ck("cap absent unsupported",
     (int)agentProfileCapOutcome(false, true).kind,
     (int)OutcomeKind::Unsupported);
  ck("cap bad url failed",
     (int)agentProfileCapOutcome(true, false).kind,
     (int)OutcomeKind::Failed);
  ck("cap ok live", agentProfileCapOutcome(true, true).live(), 1);
  /* D-3 load resolution + late fetch */
  ck("live loaded", (int)resolveLoad({OutcomeKind::Live, ""}, false).state,
     (int)LoadState::Loaded);
  ck("unsup pending", (int)resolveLoad(
       {OutcomeKind::Unsupported, "x"}, true).state,
     (int)LoadState::PendingBaseVerb);
  ck("unsup live-gw unavailable", (int)resolveLoad(
       {OutcomeKind::Unsupported, "x"}, false).state,
     (int)LoadState::Unavailable);
  ck("failed unavailable", (int)resolveLoad(
       {OutcomeKind::Failed, "y"}, true).state,
     (int)LoadState::Unavailable);
  ck("failed cached only", resolveLoad(
       {OutcomeKind::Failed, "y"}, true).useCachedOnly, 1);
  ck("late same applies", lateFetchApplies(kA, kA), 1);
  ck("late other dropped", lateFetchApplies(kA, kB), 0);
  ck("late nil dropped", lateFetchApplies(kNilUuid, kNilUuid), 0);
  /* details normalize + groups + asset gate */
  ProfileDetails d;
  d.bio = "Builder"; d.bornOn = "2018-04-12";
  d.imageId = kNilUuid; d.firstLifeImageId = kB;
  d.partnerId = kNilUuid; d.allowPublish = true;
  d.picks = {{kC, "Home", "desc", "Sandbox", kNilUuid}};
  d.groups = {{kB, "Builders United", "Member", kNilUuid},
              {kC, "", "", std::nullopt}};
  auto n = normalize(d);
  ck("nil image absent", n.imageId.has_value(), 0);
  ck("real image kept", n.firstLifeImageId.has_value(), 1);
  ck("nil partner absent", n.partnerId.has_value(), 0);
  ck("nil snapshot absent", n.picks[0].snapshotId.has_value(), 0);
  ck("nil insignia absent", n.groups[0].insigniaId.has_value(), 0);
  ck("group names filtered", (long long)groupNames(n, {}).size(), 1);
  ck("shared groups win",
     groupNames(n, {"Shared"})[0] == "Shared", 1);
  ck("asset allowed+id", mayFetchProfileAsset(true, kB), 1);
  ck("no-asset-fetch honoured", mayFetchProfileAsset(false, kB), 0);
  ck("asset nil id no fetch", mayFetchProfileAsset(true, kNilUuid), 0);
  /* D-4 codec exact */
  std::string xml = encodeAgentProfile(
      {"Hi <world> & \"friends\" 'ok'", "RL > SL", true});
  ck("codec decl", xml.find("<?xml version=\"1.0\" "
       "encoding=\"UTF-8\"?>") == 0, 1);
  ck("codec sl", xml.find("<key>sl_about_text</key><string>"
       "Hi &lt;world&gt; &amp; &quot;friends&quot; "
       "&apos;ok&apos;</string>") != std::string::npos, 1);
  ck("codec fl", xml.find("<key>fl_about_text</key><string>"
       "RL &gt; SL</string>") != std::string::npos, 1);
  ck("codec publish 1", xml.find(
       "<key>allow_publish</key><boolean>1</boolean>") !=
       std::string::npos, 1);
  ck("codec publish 0", encodeAgentProfile({"", "", false})
       .find("<boolean>0</boolean>") != std::string::npos, 1);
  ck("codec closes", xml.rfind("</map></llsd>") ==
       xml.size() - 13, 1);
  /* D-5 merger: origin test shape */
  std::vector<FriendRow> friends = {
      {kA, "Alice Resident", true}, {kB, "Bob Resident", false}};
  std::vector<LocalContact> locals = {
      {"11111111-0000-4000-8000-000000000001", "Alice",
       "Met at sandbox", "secondlife://Sandbox/128/128/25", kA},
      {"22222222-0000-4000-8000-000000000002", "Cara Local",
       "", "", kC}};
  auto all = mergeContacts(friends, locals);
  ck("merge count", (long long)all.size(), 3);
  ck("merge alice first", all[0].displayName == "Alice Resident", 1);
  ck("merge alice friend+online", all[0].isFriend && all[0].isOnline, 1);
  ck("merge notes preserved", all[0].notes() == "Met at sandbox", 1);
  ck("merge slurl preserved",
     all[0].slurl() == "secondlife://Sandbox/128/128/25", 1);
  ck("merge bob offline second",
     all[1].displayName == "Bob Resident" && !all[1].isOnline, 1);
  ck("merge bob no local", all[1].local.has_value(), 0);
  ck("merge cara local last",
     all[2].displayName == "Cara Local" && !all[2].isFriend, 1);
  ck("merge cara resident", all[2].residentId.value_or("") == kC, 1);
  ck("merge entry id", all[0].id == std::string("friend-") + kA, 1);
  auto byNote = mergeContacts(friends, locals, "sandbox");
  ck("filter notes", (long long)byNote.size(), 1);
  ck("filter notes alice",
     byNote[0].displayName == "Alice Resident", 1);
  ck("filter uuid", (long long)mergeContacts(
       friends, locals, "bbbbbbbb").size(), 1);
  ck("filter slurl", (long long)mergeContacts(
       friends, locals, "secondlife://").size(), 1);
  ck("filter blank query all", (long long)mergeContacts(
       friends, locals, "  ").size(), 3);
  ck("filter no match", (long long)mergeContacts(
       friends, locals, "zzz").size(), 0);
  /* name fallback + blank name + sort */
  auto byName = mergeContacts({{kA, "Dana", true}},
      {{"l9", "dana", "hi", "", std::nullopt}});
  ck("name merge", (long long)byName.size(), 1);
  ck("name merge notes", byName[0].notes() == "hi", 1);
  auto blank = mergeContacts({{kA, "  ", true}},
      {{"l9", "Dana Local", "", "", kA}});
  ck("blank friend name local fallback",
     blank[0].displayName == "Dana Local", 1);
  auto blank2 = mergeContacts({{kA, "", true}}, {});
  ck("blank friend name uuid fallback",
     blank2[0].displayName == kA, 1);
  auto sorted = mergeContacts(
      {{kB, "zeta", true}, {kA, "Alpha", true},
       {kC, "mid", false}}, {});
  ck("sort online alpha first", sorted[0].displayName == "Alpha", 1);
  ck("sort online zeta second", sorted[1].displayName == "zeta", 1);
  ck("sort offline last", sorted[2].displayName == "mid", 1);
  ck("defects not copied", defectsNotCopied(), 1);
  /* D-6 actions */
  ck("invalid no actions", (long long)profileActions(
       false, false, false, false), 0);
  ck("self edit+copy", (long long)profileActions(
       true, true, false, false),
     (long long)(ActEditProfile | ActCopyUuid));
  unsigned other = profileActions(true, false, false, false);
  ck("other message", (other & ActMessage) != 0, 1);
  ck("other add friend", (other & ActAddFriend) != 0, 1);
  ck("other no remove", (other & ActRemoveFriend) != 0, 0);
  ck("other pay", (other & ActPay) != 0, 1);
  ck("other offer", (other & ActOfferTeleport) != 0, 1);
  ck("other mute", (other & ActMute) != 0, 1);
  unsigned fr = profileActions(true, false, true, true);
  ck("friend remove", (fr & ActRemoveFriend) != 0, 1);
  ck("muted unmute", (fr & ActUnmute) != 0, 1);
  ck("muted no mute", (fr & ActMute) != 0, 0);
  /* D-7 state mutates only on Live */
  SocialState s; s.friendIds = {kA}; s.profileIsFriend = true;
  ck("unsupported no mutate", applyVerbOutcome(s,
       Verb::RemoveFriend, kA,
       {OutcomeKind::Unsupported, "x"}), 0);
  ck("still friend", (long long)s.friendIds.size(), 1);
  ck("failed no mutate", applyVerbOutcome(s,
       Verb::MuteResident, kA, {OutcomeKind::Failed, "x"}), 0);
  ck("live mute", applyVerbOutcome(s, Verb::MuteResident, kA,
       {OutcomeKind::Live, ""}), 1);
  ck("muted set+profile", s.profileIsMuted &&
       containsId(s.mutedIds, kA), 1);
  ck("live unmute", applyVerbOutcome(s,
       Verb::UnmuteResident, kA, {OutcomeKind::Live, ""}), 1);
  ck("unmuted", !s.profileIsMuted && s.mutedIds.empty(), 1);
  ck("live remove friend", applyVerbOutcome(s,
       Verb::RemoveFriend, kA, {OutcomeKind::Live, ""}), 1);
  ck("friend dropped", s.friendIds.empty() &&
       !s.profileIsFriend, 1);
  ck("live add friend", applyVerbOutcome(s,
       Verb::SendFriendRequest, kB, {OutcomeKind::Live, ""}), 1);
  ck("nil live no mutate", applyVerbOutcome(s,
       Verb::MuteResident, kNilUuid, {OutcomeKind::Live, ""}), 0);
  applyMuteSync(s, {{kA, "Alice"}, {kNilUuid, "Ghost"},
                    {kB, "Bob", 3}}, kA);
  ck("mute sync replaces", (long long)s.mutedIds.size(), 2);
  ck("mute sync profile", s.profileIsMuted, 1);
  /* D-8 llTextBox */
  auto sent = validateTextBox(true, "hello");
  ck("textbox sent", (int)sent.outcome, (int)TextBoxOutcome::Sent);
  ck("textbox dequeue", sent.dequeue, 1);
  ck("textbox 254 sent", (int)validateTextBox(
       true, std::string(254, 'x')).outcome,
     (int)TextBoxOutcome::Sent);
  auto over = validateTextBox(true, std::string(255, 'x'));
  ck("textbox 255 refused", (int)over.outcome,
     (int)TextBoxOutcome::Refused);
  ck("textbox over stays queued", over.dequeue, 0);
  ck("textbox over reason", over.reason ==
     "That text is too long to send (254 bytes at most).", 1);
  ck("textbox empty refused", (int)validateTextBox(true, "").outcome,
     (int)TextBoxOutcome::Refused);
  auto btn = validateTextBox(false, "hello");
  ck("button dialog refused", (int)btn.outcome,
     (int)TextBoxOutcome::Refused);
  ck("button reason", btn.reason.find("has buttons") !=
     std::string::npos, 1);
  /* ABI + source pins */
  int64_t v = 0; const char* str = nullptr; int32_t dec = 0;
  ck("abi constant", lp_c613_socialprofile_constant(1, &v), 0);
  ck("abi cycle val", (long long)v, 613);
  ck("abi string", lp_c613_socialprofile_string(0, &str), 0);
  ck("abi string hdr", std::string(str).find(
       "SocialProfileContacts.h") != std::string::npos, 1);
  for (int k = 0; k < 4; ++k) {
    ck("abi decision rc",
       lp_c613_socialprofile_decision(k, &dec), 0);
    ck("abi decision ok", dec, 1);
  }
  ck("abi plan", lp_c613_socialprofile_plan(
       1,1,1,1,1,1,1,1,1,1, &dec), 0);
  ck("abi plan ok", dec, 1);
  ck("abi bad index", lp_c613_socialprofile_constant(99, &v) != 0, 1);
  std::string hdr = slurp(
      "include/linkpoint_linux/SocialProfileContacts.h");
  ck("hdr D613", hdr.find("D-C613-9") != std::string::npos, 1);
  std::string sc = slurp("src/SessionController.cpp");
  ck("qt entry wired", sc.find("openResidentProfile") !=
     std::string::npos, 1);
  std::string main_cpp = slurp("src/main.cpp");
  ck("main notice wired", main_cpp.find(
       "residentProfileNotice") != std::string::npos, 1);
  std::printf("social_profile_contacts: %d/%d\n", ok, ok + fail);
  return fail ? 1 : 0;
}
