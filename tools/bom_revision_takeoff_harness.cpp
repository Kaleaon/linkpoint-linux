/* Mirror cycle 538 harness: PR #379 BoM/revision/take-off
 * remainder. Behavioural, no source-string checks. */
#include "linkpoint_linux/BomRevisionTakeoff.h"
#include "linkpoint_base.h"
#include <cstdio>
#include <cstring>
#include <thread>
#include <vector>
using namespace linkpoint::bomrev;
static int fails = 0;
static void ck(const char* n, bool ok) {
  printf("[%s] %s\n", ok ? "ok" : "FAIL", n);
  if (!ok) fails++;
}
static const char* BOM_HEAD = "5a9f4a74-30f2-821c-b88d-70499d3e7a83";
static const char* BOM_UPPER = "ae2de45c-d252-50b8-5c6e-19f39ce79317";
static const char* BOM_LOWER = "24daea5f-0539-cfcf-047f-fbc40b2786ba";
int main() {
  ck("pr shape", kPrFiles == 15 && kPrAdd == 1069 && kPrDel == 298);
  ck("merge sha", std::strcmp(kMergeSha,
      "531c9dc7b5ddd32c2fed8878e4bec0d04b475a08") == 0);
  ck("head sha", std::strcmp(kHeadSha,
      "6a5890a454a0ee14318a9d5bf3ad17e1ed5798a0") == 0);
  ck("base sha", std::strcmp(kBaseSha,
      "5486102b2ab66db7e2cfcf6103d881f7788db06b") == 0);
  ck("plan ok", planOk(1,1,1,1,1,1,1,1,1,1) &&
                !planOk(0,1,1,1,1,1,1,1,1,1));
  ck("defects 8", kDefectCount == 8);
  ck("basecolor ordinal 0", kBaseColorOrdinal == 0);
  ck("min faces 8", kMinPbrFaces == 8);
  /* BOM map exact */
  ck("bom map size 11", bomUuidToSlot().size() == 11);
  ck("bom head 8", bomSlotFor(BOM_HEAD) == 8);
  ck("bom upper 9", bomSlotFor(BOM_UPPER) == 9);
  ck("bom lower 10", bomSlotFor(BOM_LOWER) == 10);
  ck("bom eyes 11", bomSlotFor(
      "52cc6bb6-2ee5-e632-d3ad-50197b1dcb8a") == 11);
  ck("bom skirt 19", bomSlotFor(
      "43529ce8-7faa-ad92-165a-bc4078371687") == 19);
  ck("bom hair 20", bomSlotFor(
      "09aac1fb-6bce-0bee-7d44-caac6dbb6c63") == 20);
  ck("bom leftarm 40", bomSlotFor(
      "ff62763f-d60a-9855-890b-0c96f8f8cd98") == 40);
  ck("bom leftleg 41", bomSlotFor(
      "8e915e25-31d1-cc95-ae08-d58a47489fd0") == 41);
  ck("bom aux1 42", bomSlotFor(
      "9742065b-19b5-297c-858a-29711d539043") == 42);
  ck("bom aux2 43", bomSlotFor(
      "03642e83-2bd1-4eb9-34b4-4c47ed586d2d") == 43);
  ck("bom aux3 44", bomSlotFor(
      "edd51b77-fc10-ce7a-4b3d-011dfc349e4f") == 44);
  ck("bom unknown none", !bomSlotFor("nope"));
  ck("bom null none", !bomSlotFor(kNullId));
  /* RevisionFlow */
  { RevisionFlow f;
    ck("flow starts 0", f.value() == 0);
    std::vector<int64_t> seen;
    auto sub = f.subscribe([&](int64_t v) { seen.push_back(v); });
    ck("subscribe replay current", sub.second == 0);
    ck("subscribe no emit yet", seen.empty());
    ck("bump 1", f.bump() == 1 && f.value() == 1);
    ck("observer got 1", seen.size() == 1 && seen[0] == 1);
    auto late = f.subscribe([](int64_t) {});
    ck("late subscriber replay 1", late.second == 1);
    ck("unsubscribe", f.unsubscribe(sub.first));
    ck("unsubscribe twice false", !f.unsubscribe(sub.first));
    f.bump();
    ck("no emit after unsub", seen.size() == 1);
    ck("flow monotonic 2", f.value() == 2); }
  { RevisionFlow f; /* concurrent bumps never lose count */
    std::vector<std::thread> ts;
    for (int t = 0; t < 4; t++)
      ts.emplace_back([&] { for (int i = 0; i < 250; i++) f.bump(); });
    for (auto& th : ts) th.join();
    ck("concurrent bumps exact 1000", f.value() == 1000); }
  /* Structural classification + Android test vector */
  ck("motion no structural", !bumpsStructural(SceneEvent::PureMotion));
  ck("override structural", bumpsStructural(SceneEvent::OverrideApply));
  ck("clear appearance", bumpsAppearance(SceneEvent::Clear));
  ck("motion no appearance", !bumpsAppearance(SceneEvent::PureMotion));
  { SceneRevisions s;
    int64_t initial = s.structural.value();
    s.apply(SceneEvent::ObjectReplaced); /* attach */
    ck("attach bumps structural", s.structural.value() > initial);
    ck("structural consistent", s.structuralConsistent(
        s.structural.value()));
    int64_t afterAttach = s.structural.value();
    s.apply(SceneEvent::OverrideApply);
    ck("override bumps structural",
       s.structural.value() > afterAttach);
    int64_t afterOverride = s.structural.value();
    s.apply(SceneEvent::PureMotion);
    ck("pure motion no bump",
       s.structural.value() == afterOverride);
    ck("motion still version", s.version.load() == 3);
    s.apply(SceneEvent::StructuralTail); /* kill/detach */
    ck("kill bumps structural",
       s.structural.value() > afterOverride);
    int64_t app0 = s.appearance.value();
    s.apply(SceneEvent::Clear);
    ck("clear bumps both", s.appearance.value() == app0 + 1 &&
       s.structural.value() == afterOverride + 2); }
  /* Completion revision */
  ck("job success bumps", bumpsCompletion(CacheEvent::JobSuccess));
  ck("job failure no", !bumpsCompletion(CacheEvent::JobFailure));
  ck("cancel no", !bumpsCompletion(CacheEvent::JobCancelled));
  ck("release removed bumps",
     bumpsCompletion(CacheEvent::ReleaseRemoved));
  ck("release miss no", !bumpsCompletion(CacheEvent::ReleaseMiss));
  ck("trim any bumps", bumpsCompletion(CacheEvent::TrimRemovedAny));
  ck("trim none no", !bumpsCompletion(CacheEvent::TrimRemovedNone));
  ck("clear nonempty bumps",
     bumpsCompletion(CacheEvent::ClearNonEmpty));
  ck("clear empty no", !bumpsCompletion(CacheEvent::ClearEmpty));
  ck("peek no bump", !bumpsCompletion(CacheEvent::Peek));
  { MaterialRevisions m;
    ck("completion starts 0", m.completionVersion() == 0);
    ck("apply success", m.apply(CacheEvent::JobSuccess) &&
       m.completionVersion() == 1);
    ck("apply failure no-op", !m.apply(CacheEvent::JobFailure) &&
       m.completionVersion() == 1);
    ck("fetcher delegation same flow",
       m.completion.value() == m.completionVersion()); }
  /* BASE_COLOR precedence + Android hidden-slot vector */
  { Attachment head; head.localId = 501; head.defaultTex = BOM_HEAD;
    Attachment pbr; pbr.localId = 502;
    pbr.materialIds = {std::string("mat-1")};
    Attachment ovr; ovr.localId = 503;
    Overrides ov; ov[503][0] = {std::string(BOM_LOWER)};
    auto peek = [](const std::string& id)
        -> std::optional<std::string> {
      if (id == "mat-1") return std::string(BOM_UPPER);
      return std::nullopt;
    };
    auto hidden = resolveBomHiddenClassicSlots(
        {head, pbr, ovr}, ov, peek);
    ck("classic head hidden", hidden.count(8) == 1);
    ck("gltf upper hidden", hidden.count(9) == 1);
    ck("override lower hidden", hidden.count(10) == 1);
    ck("hidden exactly 3", hidden.size() == 3);
    ck("has overrides 503", hasPbrOverrides(ovr, ov));
    ck("no overrides 501", !hasPbrOverrides(head, ov));
    /* override wins over material peek */
    Attachment both; both.localId = 504;
    both.materialIds = {std::string("mat-1")};
    Overrides ov2; ov2[504][0] = {std::string(BOM_LOWER)};
    ck("override precedence", resolveBaseColor(both, 0, ov2, peek)
       == std::optional<std::string>(BOM_LOWER));
    /* override null slot falls through to material */
    Overrides ov3; ov3[504][0] = {std::nullopt};
    ck("override null falls through",
       resolveBaseColor(both, 0, ov3, peek)
       == std::optional<std::string>(BOM_UPPER));
    /* override short list falls through */
    Overrides ov4; ov4[504][0] = {};
    ck("override short falls through",
       resolveBaseColor(both, 0, ov4, peek)
       == std::optional<std::string>(BOM_UPPER));
    /* NULL_ID material never peeked */
    Attachment nul; nul.localId = 505;
    nul.materialIds = {std::string(kNullId)};
    bool peeked = false;
    auto peek2 = [&](const std::string&)
        -> std::optional<std::string> { peeked = true;
                                        return BOM_HEAD; };
    ck("null material no resolve",
       !resolveBaseColor(nul, 0, {}, peek2) && !peeked);
    /* face out of range */
    ck("face oob none", !resolveBaseColor(pbr, 99, {}, peek));
    ck("negative face none", !resolveBaseColor(pbr, -1, {}, peek));
    /* HUD skipped, ready filter */
    Attachment hud = head; hud.hud = true;
    ck("hud skipped",
       resolveBomHiddenClassicSlots({hud}, {}, peek).empty());
    ck("ready filter excludes",
       resolveBomHiddenClassicSlots({head}, {}, peek,
           std::set<int64_t>{999}).empty());
    ck("ready filter includes",
       resolveBomHiddenClassicSlots({head}, {}, peek,
           std::set<int64_t>{501}).count(8) == 1);
    /* no-scan: explicit faces only */
    Attachment expl; expl.localId = 506;
    expl.explicitFaces[2] = BOM_UPPER;
    ck("explicit face hidden",
       resolveBomHiddenClassicSlots({expl}, {}, peek).count(9) == 1);
    /* scan: baseColor masks classic face (defect d, pinned) */
    Attachment mask; mask.localId = 507;
    mask.explicitFaces[0] = BOM_HEAD;
    mask.materialIds = {std::string("mat-x")};
    auto peekX = [](const std::string&)
        -> std::optional<std::string> {
      return std::string("plain-tex"); };
    ck("non-bom basecolor masks classic",
       resolveBomHiddenClassicSlots({mask}, {}, peekX).empty());
    /* scan: baseColor null falls back to face texture */
    auto peekNull = [](const std::string&)
        -> std::optional<std::string> { return std::nullopt; };
    ck("null basecolor face fallback",
       resolveBomHiddenClassicSlots({mask}, {}, peekNull)
           .count(8) == 1);
    /* empty attachments */
    ck("empty attachments empty",
       resolveBomHiddenClassicSlots({}, {}, peek).empty()); }
  /* Card recompute keys */
  { CardKeys a{"self", 1, 2, 3, 4};
    ck("same keys no attach recompute", !attachmentsRecompute(a, a));
    ck("same keys no hidden recompute", !hiddenRecompute(a, a));
    CardKeys motion = a; /* scene.version not a key */
    ck("motion no recompute", !attachmentsRecompute(a, motion) &&
       !hiddenRecompute(a, motion));
    CardKeys st = a; st.structural++;
    ck("structural attach recompute", attachmentsRecompute(a, st));
    ck("structural hidden recompute", hiddenRecompute(a, st));
    CardKeys ap = a; ap.appearance++;
    ck("appearance attach recompute", attachmentsRecompute(a, ap));
    ck("appearance no hidden recompute", !hiddenRecompute(a, ap));
    CardKeys mt = a; mt.material++;
    ck("material no attach recompute", !attachmentsRecompute(a, mt));
    ck("material hidden recompute", hiddenRecompute(a, mt));
    CardKeys sf = a; sf.selfId = "other";
    ck("self attach recompute", attachmentsRecompute(a, sf));
    CardKeys at = a; at.attachmentsToken++;
    ck("token hidden recompute", hiddenRecompute(a, at)); }
  { Attachment o; o.materialIds = {std::string("mat-1"),
                                    std::nullopt};
    ck("material affects referenced",
       materialAffectsCard("mat-1", {o}));
    ck("material unrelated no recompute",
       !materialAffectsCard("mat-9", {o})); }
  /* Chips + per-item take-off */
  { std::vector<WornItem> worn = {
        {"item-a", 4, "Shirt", 5, "Blue Shirt", "shirt", true},
        {"item-b", std::nullopt, "", 13, "", "Skin", true},
        {"item-c", std::nullopt, "", 5, "", "Hat", true},
        {"item-x", 1, "X", 5, "", "NotWearable", false},
        {"item-a", 4, "Shirt", 5, "Dupe", "dupe", true},
    };
    std::vector<LiveLayer> live = {
        {4, "Shirt", "item-d", "", "Layer Two"},
        {6, "Pants", "item-e", "", ""},
        {4, "Shirt", "item-d", "", "Dupe Layer"},
    };
    ChipBuild b = buildChips(worn, live);
    ck("chips count 5", b.entries.size() == 5);
    ck("chips suppressed 2", b.suppressedDuplicates == 2);
    ck("chip itemId worn path", b.entries[0].itemId == "item-a");
    ck("chip resolved name wins",
       b.entries[0].itemName == "Blue Shirt");
    ck("chip body part label", b.entries[1].slotLabel == "Body Part");
    ck("chip clothing label", b.entries[2].slotLabel == "Clothing");
    ck("chip live itemId", b.entries[3].itemId == "item-d");
    ck("chip live worn name", b.entries[3].itemName == "Layer Two");
    ck("chip live slot-label fallback",
       b.entries[4].itemName == "Pants");
    TakeOffPlan cb = planTakeOff(b.entries[3], true);
    ck("takeoff callback route", cb.route == TakeOffRoute::Callback);
    ck("takeoff callback itemId", cb.itemId == "item-d");
    ck("takeoff callback slot kept", cb.slot == 4);
    TakeOffPlan sess = planTakeOff(b.entries[3], false);
    ck("takeoff session item route",
       sess.route == TakeOffRoute::SessionItem);
    ck("takeoff never slot-keyed", sess.itemId == "item-d");
    ck("takeoff status", sess.successStatus == "Took off Layer Two");
    ChipEntry blank{"", 4, "Shirt", "X"};
    ck("takeoff blank id rejected",
       planTakeOff(blank, false).route ==
           TakeOffRoute::RejectBlankId);
    ChipEntry nullid{kNullId, 4, "Shirt", "X"};
    ck("takeoff null id rejected",
       planTakeOff(nullid, true).route ==
           TakeOffRoute::RejectBlankId); }
  /* Frame clock */
  { int64_t t = 100;
    FrameClock fc{[&] { return t; }};
    ck("begin epoch capture", fc.beginFrameEpoch() == 100);
    t = 150;
    ck("check fresh capture", fc.checkNow() == 150);
    t = 120; /* wall/backwards jump clamps */
    ck("backwards clamps", fc.checkNow() == 150);
    t = 200;
    ck("forward resumes", fc.checkNow() == 200); }
  /* C ABI */
  { int64_t v = 0;
    ck("abi constant pr", lp_c538_bomrev_constant(0, &v) == LP_OK &&
       v == 379);
    ck("abi constant cycle", lp_c538_bomrev_constant(5, &v) == LP_OK &&
       v == 538);
    ck("abi constant oob",
       lp_c538_bomrev_constant(99, &v) != LP_OK);
    ck("abi constant null", lp_c538_bomrev_constant(0, nullptr) != LP_OK);
    const char* s = nullptr;
    ck("abi string header", lp_c538_bomrev_string(0, &s) == LP_OK &&
       std::strstr(s, "BomRevisionTakeoff.h") != nullptr);
    ck("abi string oob", lp_c538_bomrev_string(99, &s) != LP_OK);
    int32_t out = -1;
    ck("abi decision override hidden",
       lp_c538_bomrev_decision(1, &out) == LP_OK && out == 10);
    ck("abi decision classic hidden",
       lp_c538_bomrev_decision(0, &out) == LP_OK && out == 8);
    ck("abi decision oob", lp_c538_bomrev_decision(9, &out) != LP_OK);
    ck("abi plan ok", lp_c538_bomrev_plan(1,1,1,1,1,1,1,1,1,1,&out)
       == LP_OK && out == 1);
    ck("abi plan bad", lp_c538_bomrev_plan(1,1,1,1,1,1,1,1,1,0,&out)
       == LP_OK && out == 0); }
  printf("%s bom_revision_takeoff fails=%d\n",
         fails ? "FAIL" : "PASS", fails);
  return fails ? 1 : 0;
}
