/*
 * wearable_reconciliation_harness — non-Qt check of the
 * mirror-cycle-421 wearable reconciliation contract
 * (Dec 10, 2026: Android d5c1e82b PR #78 delta onto
 * cycle 420). Pure resolvers computed FOR REAL by the
 * stub; no session/circuit verb (D-C421-1).
 */
#include <cstdio>
#include <cstring>
#include <cstdint>

#include "linkpoint_base.h"

static int failures = 0;
static int checks = 0;
static void check_int(const char* name, long long got,
                      long long want) {
    checks++;
    const int ok = got == want;
    std::printf("  [%s] %s\n", ok ? "ok" : "FAIL", name);
    if (!ok) {
        std::printf("      got:  %lld\n      want: %lld\n",
                    got, want);
        failures++;
    }
}
static void check_str(const char* name, const char* got,
                      const char* want) {
    checks++;
    const int ok = got && want && std::strcmp(got, want) == 0;
    std::printf("  [%s] %s\n", ok ? "ok" : "FAIL", name);
    if (!ok) {
        std::printf("      got:  %s\n      want: %s\n",
                    got ? got : "(null)",
                    want ? want : "(null)");
        failures++;
    }
}
static LpWearableItem item(int32_t id, int32_t asset,
                           int32_t inv, int32_t flags,
                           int32_t asset_id,
                           const char* name = "n") {
    LpWearableItem it;
    it.id = id; it.asset_type = asset; it.inv_type = inv;
    it.flags = flags; it.asset_id = asset_id;
    it.name = name; it.description = "d";
    return it;
}

int main() {
    check_int("TOD refuse value appended",
              LP_TOD_REFUSE_BODY_PART, 3);
    check_int("TOD failed value appended",
              LP_TOD_TAKEOFF_FAILED, 4);
    check_int("TOD old values unchanged",
              LP_TOD_DETACH * 100 + LP_TOD_TAKEOFF_TARGET * 10 +
                  LP_TOD_TAKEOFF_ITEM,
              12);

    /* Universe:
     * 0 shirt(100,5,18,f4,a200) 1 shape(101,13,18,f0)
     * 2 link->100(102) 3 chain link->102(103)
     * 4 clothing f0(104) 5 clothing f1 skin-code(105)
     * 6 clothing f99(106) 7 bodypart f2 hair(107)
     * 8 bodypart f5 pants-code(108) 9 bodypart f99(109)
     * 10 unloaded link inv18 f5 ->999(110)
     * 11 unloaded link inv18 f0 ->998(111)
     * 12 unloaded link inv18 f1 ->997(112)
     * 13 unloaded link inv22 f5 ->996(113)
     * 14 link null asset inv18 f5(114)
     * 15 mesh(115,49) 16 link->115(116)
     * 17 cycleA->119(118,inv18,f6) 18 cycleB->118(119)
     * 19 unloaded link inv18 f17 ->995(120)
     * 20 link_folder(121,25) 21 object(122,6) */
    LpWearableItem items[22] = {
        item(100, 5, 18, 4, 200, "Shirt A"),
        item(101, 13, 18, 0, 201, "Shape A"),
        item(102, 24, 18, 4, 100, "Link Shirt"),
        item(103, 24, 18, 4, 102, "Chain Shirt"),
        item(104, 5, 18, 0, 204, "Cloth Zero"),
        item(105, 5, 18, 1, 205, "Cloth Skin"),
        item(106, 5, 18, 99, 206, "Cloth Bad"),
        item(107, 13, 18, 2, 207, "Hair A"),
        item(108, 13, 18, 5, 208, "Body Pants"),
        item(109, 13, 18, 99, 209, "Body Bad"),
        item(110, 24, 18, 5, 999, "Link Pants"),
        item(111, 24, 18, 0, 998, "Link Zero"),
        item(112, 24, 18, 1, 997, "Link Skin"),
        item(113, 24, 22, 5, 996, "Link MeshInv"),
        item(114, 24, 18, 5, -1, "Link Null"),
        item(115, 49, 22, 0, 215, "Mesh A"),
        item(116, 24, 22, 0, 115, "Link Mesh"),
        item(118, 24, 18, 6, 119, "Cycle A"),
        item(119, 24, 18, 6, 118, "Cycle B"),
        item(120, 24, 18, 17, 995, "Link BadCode"),
        item(121, 25, 25, 0, 221, "Folder"),
        item(122, 6, 6, 0, 222, "Object A"),
    };
    const int32_t n = 22;
    auto sess = [&](int32_t i, const LpWornWearable* w,
                    int32_t wc) {
        int32_t t = -99;
        LpStatus st = lp_wearable_session_resolve_type(
            items, n, i, w, wc, &t);
        return st == LP_OK ? t : -1000;
    };

    /* session resolveWearableType: 13/5 branches */
    check_int("sess shirt", sess(0, nullptr, 0), 4);
    check_int("sess shape", sess(1, nullptr, 0), 0);
    check_int("sess link shirt resolved", sess(2, nullptr, 0), 4);
    check_int("sess chain multi-hop (supersedes single-hop)",
              sess(3, nullptr, 0), 4);
    check_int("sess clothing f0 SHIRT guard", sess(4, nullptr, 0), 4);
    check_int("sess clothing skin-code SHIRT", sess(5, nullptr, 0), 4);
    check_int("sess clothing bad SHIRT", sess(6, nullptr, 0), 4);
    check_int("sess bodypart hair", sess(7, nullptr, 0), 2);
    check_int("sess bodypart pants-code SHAPE", sess(8, nullptr, 0), 0);
    check_int("sess bodypart bad SHAPE", sess(9, nullptr, 0), 0);
    check_int("sess mesh none", sess(15, nullptr, 0), -1);
    check_int("sess link mesh none", sess(16, nullptr, 0), -1);
    check_int("sess folder none", sess(20, nullptr, 0), -1);
    check_int("sess object none", sess(21, nullptr, 0), -1);

    /* AT_LINK branch: state resolver first */
    check_int("sess unloaded inv18 f5 pants", sess(10, nullptr, 0), 5);
    check_int("sess unloaded inv18 f1 skin", sess(12, nullptr, 0), 1);
    check_int("sess unloaded inv18 f0 none (code0 excluded)",
              sess(11, nullptr, 0), -1);
    check_int("sess unloaded inv22 none", sess(13, nullptr, 0), -1);
    check_int("sess null-asset link state pants",
              sess(14, nullptr, 0), 5);
    check_int("sess bad code17 none", sess(19, nullptr, 0), -1);
    check_int("sess cycle state shoes", sess(17, nullptr, 0), 6);

    /* AT_LINK branch: worn fallback, targetId only */
    {
        LpWornWearable w[1] = {{8, 998, 1, "Jacket"}};
        check_int("sess f0 worn target fallback", sess(11, w, 1), 8);
        LpWornWearable w2[1] = {{8, 111, 1, "Jacket"}};
        check_int("sess worn item.id NOT matched", sess(11, w2, 1), -1);
        LpWornWearable w3[1] = {{9, 996, 1, "Gloves"}};
        check_int("sess inv22 worn target fallback", sess(13, w3, 1), 9);
        LpWornWearable w4[2] = {{9, 995, 1, "Gloves"},
                                {10, 995, 1, "Under"}};
        check_int("sess worn first match wins", sess(19, w4, 2), 9);
        LpWornWearable w5[1] = {{3, 999, 1, "Eyes"}};
        check_int("sess state beats worn", sess(10, w5, 1), 5);
        LpWornWearable w6[1] = {{3, 115, 1, "Eyes"}};
        check_int("sess mesh worn ignored", sess(15, w6, 1), -1);
        LpWornWearable w7[1] = {{3, 100, 1, "Eyes"}};
        check_int("sess resolved clothing worn ignored",
                  sess(2, w7, 1), 4);
    }
    {
        int32_t dummy = 0;
        check_int("sess invalid index",
                  lp_wearable_session_resolve_type(
                      items, n, 99, nullptr, 0, &dummy),
                  LP_INVALID_ARGUMENT);
    }

    /* isBodyPartItem C421 clause */
    auto body = [&](int32_t i, const LpWornWearable* w,
                    int32_t wc) {
        int32_t o = -99;
        lp_wearable_is_body_part_item(items, n, i, w, wc, &o);
        return o;
    };
    check_int("body shape eff13", body(1, nullptr, 0), 1);
    check_int("body clothing skin-code clause", body(5, nullptr, 0), 1);
    check_int("body clothing f0 shape-code clause",
              body(4, nullptr, 0), 1);
    check_int("body shirt not", body(0, nullptr, 0), 0);
    check_int("body clothing bad not", body(6, nullptr, 0), 0);
    check_int("body unloaded skin link", body(12, nullptr, 0), 1);
    check_int("body unloaded pants link not", body(10, nullptr, 0), 0);
    check_int("body unloaded f0 link not (eff5, no clause)",
              body(11, nullptr, 0), 0);
    check_int("body mesh not", body(15, nullptr, 0), 0);
    {
        LpWornWearable w[1] = {{2, 100, 1, "Hair"}};
        check_int("body worn hair match still", body(0, w, 1), 1);
        LpWornWearable w2[1] = {{4, 100, 1, "Shirt"}};
        check_int("body worn shirt not", body(0, w2, 1), 0);
    }

    /* applied record: unresolved link NULL_UUID */
    {
        LpWearApplied ap;
        lp_wearable_applied_resolve(items, n, 10, 5, 0, 0, &ap);
        check_int("applied unloaded link itemId", ap.item_id, 999);
        check_int("applied unloaded link asset NULL_UUID",
                  ap.asset_id, -1);
        check_str("applied unloaded link name", ap.name, "Link Pants");
        lp_wearable_applied_resolve(items, n, 2, 4, 0, 0, &ap);
        check_int("applied resolved link asset kept", ap.asset_id, 200);
        lp_wearable_applied_resolve(items, n, 14, 5, 0, 0, &ap);
        check_int("applied null link asset NULL_UUID", ap.asset_id, -1);
        check_int("applied null link itemId own", ap.item_id, 114);
        lp_wearable_applied_resolve(items, n, 0, 4, 1, 777, &ap);
        check_int("applied direct asset kept", ap.asset_id, 200);
        check_int("applied removed prev kept", ap.removed_prev_id, 777);
    }

    /* takeOffOrDetach v2: pre-refusal + no double */
    auto tod = [&](int32_t i, const LpWornWearable* w,
                   int32_t wc, int32_t target_result,
                   LpTakeOffOrDetach* out) {
        return lp_wearable_takeoff_or_detach_resolve_v2(
            items, n, i, w, wc, target_result, out);
    };
    {
        LpTakeOffOrDetach o;
        tod(1, nullptr, 0, 1, &o);
        check_int("tod shape pre-refuse", o.action, 3);
        check_int("tod shape slot", o.slot, 0);
        check_str("tod shape label", o.label, "Shape");
        check_int("tod shape id target", o.id, 101);
        tod(5, nullptr, 0, 1, &o);
        check_int("tod cloth-skin pre-refuse (clause)", o.action, 3);
        check_int("tod cloth-skin slot", o.slot, 1);
        check_str("tod cloth-skin label", o.label, "Skin");
        tod(12, nullptr, 0, 0, &o);
        check_int("tod skin link pre-refuse", o.action, 3);
        check_str("tod skin link label", o.label, "Skin");
        tod(4, nullptr, 0, 1, &o);
        check_int("tod cloth f0 pre-refuse", o.action, 3);
        check_int("tod cloth f0 slot shape", o.slot, 0);
        /* wearable paths */
        tod(2, nullptr, 0, 1, &o);
        check_int("tod link target ok", o.action, 1);
        check_int("tod link target id", o.id, 100);
        check_int("tod ok slot none", o.slot, -1);
        check_int("tod ok label null", o.label == nullptr ? 1 : 0, 1);
        tod(2, nullptr, 0, 0, &o);
        check_int("tod link fallback item", o.action, 2);
        check_int("tod fallback id", o.id, 102);
        tod(0, nullptr, 0, 0, &o);
        check_int("tod direct failed no double", o.action, 4);
        check_int("tod direct failed id", o.id, 100);
        tod(0, nullptr, 0, 1, &o);
        check_int("tod direct ok", o.action, 1);
        tod(10, nullptr, 0, 0, &o);
        check_int("tod unloaded pants fallback", o.action, 2);
        check_int("tod unloaded fallback id", o.id, 110);
        /* detach paths */
        tod(16, nullptr, 0, 0, &o);
        check_int("tod mesh link detach", o.action, 0);
        check_int("tod mesh detach target", o.id, 115);
        tod(21, nullptr, 0, 0, &o);
        check_int("tod object detach", o.action, 0);
        /* worn body match pre-refuses a shirt */
        LpWornWearable w[1] = {{2, 100, 1, "Hair"}};
        tod(0, w, 1, 1, &o);
        check_int("tod worn-hair shirt pre-refuse", o.action, 3);
        check_str("tod worn-hair label", o.label, "Hair");
        /* v1 mirrors v2 action/id */
        LpTakeOffOrDetachAction a; int32_t id = -99;
        lp_wearable_takeoff_or_detach_resolve(
            items, n, 1, nullptr, 0, 1, &a, &id);
        check_int("tod v1 refuse", a, 3);
        lp_wearable_takeoff_or_detach_resolve(
            items, n, 0, nullptr, 0, 0, &a, &id);
        check_int("tod v1 failed no double", a, 4);
        check_int("tod v2 invalid",
                  tod(99, nullptr, 0, 0, &o),
                  LP_INVALID_ARGUMENT);
    }

    /* takeOff COF body clause via loaded target */
    {
        LpWearableItem cof[1] = {item(130, 24, 18, 1, 105, "LinkClothSkin")};
        LpTakeOff to;
        lp_wearable_takeoff_resolve(items, n, 130, cof, 1,
                                    nullptr, 0, 1, &to);
        check_int("takeoff cof cloth-skin refuse", to.action, 2);
        check_str("takeoff cof cloth-skin label", to.label, "Skin");
    }

    /* COF snapshot scan */
    {
        /* COF entries in snapshot order: folder-link,
         * shape, shirt, pants-link, mesh, notecard-ish
         * object, skin link. Incoming: shirt target. */
        int32_t cof_idx[7] = {20, 1, 2, 10, 15, 21, 12};
        int32_t incoming[1] = {100};
        LpCofScanEntry out[7];
        int32_t count = -99, stale = -99;
        LpStatus st = lp_wearable_cof_snapshot_scan(
            items, n, cof_idx, 7, nullptr, 0,
            incoming, 1, out, 7, &count, &stale);
        check_int("scan status", st, LP_OK);
        check_int("scan count", count, 7);
        check_int("scan stale count", stale, 4);
        check_int("scan[0] folder stale", out[0].action, 1);
        check_int("scan[0] entry id", out[0].entry_id, 121);
        check_int("scan[1] shape keep", out[1].action, 0);
        check_int("scan[2] incoming shirt keep", out[2].action, 0);
        check_int("scan[2] target", out[2].target_id, 100);
        check_int("scan[3] pants stale", out[3].action, 1);
        check_int("scan[3] target unloaded", out[3].target_id, 999);
        check_int("scan[4] mesh detach+stale", out[4].action, 2);
        check_int("scan[4] detach target", out[4].target_id, 115);
        check_int("scan[5] object detach+stale", out[5].action, 2);
        check_int("scan[6] skin link keep", out[6].action, 0);
        /* no incoming: shirt goes stale too */
        st = lp_wearable_cof_snapshot_scan(
            items, n, cof_idx, 7, nullptr, 0,
            nullptr, 0, out, 7, &count, &stale);
        check_int("scan no-incoming stale count", stale, 5);
        check_int("scan no-incoming shirt stale", out[2].action, 1);
        /* cap-bounded: counts still total */
        st = lp_wearable_cof_snapshot_scan(
            items, n, cof_idx, 7, nullptr, 0,
            incoming, 1, out, 2, &count, &stale);
        check_int("scan cap count totals", count, 7);
        check_int("scan cap stale totals", stale, 4);
        check_int("scan cap writes prefix", out[1].entry_id, 101);
        /* empty COF */
        st = lp_wearable_cof_snapshot_scan(
            items, n, nullptr, 0, nullptr, 0,
            nullptr, 0, nullptr, 0, &count, &stale);
        check_int("scan empty ok", st, LP_OK);
        check_int("scan empty count", count, 0);
        check_int("scan empty stale", stale, 0);
        /* bad index refused */
        int32_t bad[1] = {99};
        check_int("scan bad index",
                  lp_wearable_cof_snapshot_scan(
                      items, n, bad, 1, nullptr, 0,
                      nullptr, 0, out, 7, &count, &stale),
                  LP_INVALID_ARGUMENT);
    }

    std::printf("wearable_reconciliation_harness: %d checks, %d failures\n",
                checks, failures);
    return failures ? 1 : 0;
}
