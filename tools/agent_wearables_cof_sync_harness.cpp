/*
 * agent_wearables_cof_sync_harness — non-Qt check of
 * the mirror-cycle-422 AgentWearablesUpdate/COF-sync
 * delta contract (Dec 10, 2026: Android 16c129fb
 * PR #69, delta on PR #59). Pure resolvers computed
 * FOR REAL by the stub; no session/circuit/AIS verb
 * (D-C422-2).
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
    /* Mandatory body parts + RLVa names */
    for (int32_t t = 0; t <= 3; ++t)
        check_int("mandatory body part 0..3",
                  lp_wearable_is_mandatory_body_part(t), 1);
    check_int("shirt not mandatory",
              lp_wearable_is_mandatory_body_part(4), 0);
    check_int("jacket not mandatory",
              lp_wearable_is_mandatory_body_part(8), 0);
    check_int("tattoo not mandatory",
              lp_wearable_is_mandatory_body_part(14), 0);
    check_int("universal not mandatory",
              lp_wearable_is_mandatory_body_part(16), 0);
    check_int("none not mandatory",
              lp_wearable_is_mandatory_body_part(-1), 0);
    check_int("out of range not mandatory",
              lp_wearable_is_mandatory_body_part(17), 0);
    check_str("rlva shape", lp_wearable_rlva_name(0),
              "shape");
    check_str("rlva eyes", lp_wearable_rlva_name(3),
              "eyes");
    check_str("rlva undershirt",
              lp_wearable_rlva_name(10), "undershirt");
    check_str("rlva alpha", lp_wearable_rlva_name(13),
              "alpha");
    check_str("rlva universal",
              lp_wearable_rlva_name(16), "universal");
    check_int("rlva none null",
              lp_wearable_rlva_name(-1) == nullptr, 1);
    check_int("rlva oob null",
              lp_wearable_rlva_name(99) == nullptr, 1);

    /* Serial reset */
    check_int("serial initial", LP_WEARABLE_SERIAL_INITIAL,
              1);
    check_int("serial connect reset",
              lp_wearable_serial_after_reset(0), 1);
    check_int("serial logout reset",
              lp_wearable_serial_after_reset(1), 1);
    check_int("serial other event",
              lp_wearable_serial_after_reset(2), -1);

    /* AgentWearablesUpdate decode guard */
    check_int("entry bytes",
              LP_AGENT_WEARABLES_ENTRY_BYTES, 33);
    check_int("header bytes",
              LP_AGENT_WEARABLES_HEADER_BYTES, 36);
    {
        int32_t dec = -1, trunc = -1;
        check_int("decode full status",
                  lp_agent_wearables_decode_count(
                      1, 3, 99, &dec, &trunc), LP_OK);
        check_int("decode full count", dec, 3);
        check_int("decode full not truncated", trunc, 0);
        lp_agent_wearables_decode_count(1, 3, 66, &dec,
                                        &trunc);
        check_int("decode short tail keeps 2", dec, 2);
        check_int("decode short tail truncated", trunc, 1);
        lp_agent_wearables_decode_count(1, 3, 98, &dec,
                                        &trunc);
        check_int("decode 98 bytes keeps 2", dec, 2);
        lp_agent_wearables_decode_count(0, 3, 99, &dec,
                                        &trunc);
        check_int("missing count byte decodes 0", dec, 0);
        check_int("missing count not truncated", trunc, 0);
        lp_agent_wearables_decode_count(1, 0, 0, &dec,
                                        &trunc);
        check_int("zero count decodes 0", dec, 0);
        check_int("decode null out",
                  lp_agent_wearables_decode_count(
                      1, 1, 33, nullptr, &trunc),
                  LP_INVALID_ARGUMENT);
        check_int("decode negative remaining",
                  lp_agent_wearables_decode_count(
                      1, 1, -1, &dec, &trunc),
                  LP_INVALID_ARGUMENT);
    }

    /* resolveLinkedItem synthesis */
    {
        LpWearableItem items[6];
        items[0] = item(10, 5, 18, 4, 100, "Shirt");
        items[1] = item(11, 24, 18, 4, 10, "ShirtLink");
        items[2] = item(12, 24, 18, 0, 999, "ShapeLink");
        items[3] = item(13, 24, 18, 8, 998, "JacketLink");
        items[4] = item(14, 24, 6, 0, 997, "ObjLink");
        items[5] = item(15, 24, 7, 0, 996, "NoteLink");
        LpWornWearable worn[1] = {{8, 998, 555, "J"}};
        LpWearableItem out;
        lp_wearable_resolve_linked_item(items, 6, 0, worn,
                                        1, &out);
        check_int("non-link returns itself", out.id, 10);
        lp_wearable_resolve_linked_item(items, 6, 1, worn,
                                        1, &out);
        check_int("loaded target returned", out.id, 10);
        check_int("loaded target asset type",
                  out.asset_type, 5);
        lp_wearable_resolve_linked_item(items, 6, 2, worn,
                                        1, &out);
        check_int("unloaded shape id is target", out.id,
                  999);
        check_int("unloaded shape infers bodypart 13",
                  out.asset_type, 13);
        check_int("unloaded unknown asset null",
                  out.asset_id, -1);
        check_str("synth keeps link name", out.name,
                  "ShapeLink");
        lp_wearable_resolve_linked_item(items, 6, 3, worn,
                                        1, &out);
        check_int("unloaded jacket infers clothing 5",
                  out.asset_type, 5);
        check_int("synth asset from worn", out.asset_id,
                  555);
        lp_wearable_resolve_linked_item(items, 6, 4, worn,
                                        1, &out);
        check_int("inv6 infers object 6", out.asset_type,
                  6);
        lp_wearable_resolve_linked_item(items, 6, 5, worn,
                                        1, &out);
        check_int("other inv keeps link type",
                  out.asset_type, 24);
        LpWearableItem null_link[1] = {
            item(20, 24, 18, 4, -1, "NullLink")};
        lp_wearable_resolve_linked_item(null_link, 1, 0,
                                        worn, 1, &out);
        check_int("null asset link returns itself", out.id,
                  20);
        check_int("resolve linked bad index",
                  lp_wearable_resolve_linked_item(
                      items, 6, 9, worn, 1, &out),
                  LP_INVALID_ARGUMENT);
    }

    /* Link creation routing */
    {
        LpLinkCreatePlan plan;
        lp_link_create_resolve(0, LP_AIS_OK, 1, &plan);
        check_int("no AIS routes UDP", plan.route,
                  LP_LINK_CREATE_UDP);
        check_int("UDP returns target",
                  plan.returned_is_target, 1);
        check_int("UDP sends packet with sender",
                  plan.sends_udp_packet, 1);
        lp_link_create_resolve(0, LP_AIS_OK, 0, &plan);
        check_int("UDP no sender no packet",
                  plan.sends_udp_packet, 0);
        check_int("UDP no sender still target",
                  plan.returned_is_target, 1);
        lp_link_create_resolve(1, LP_AIS_OK, 1, &plan);
        check_int("AIS ok routes AIS", plan.route,
                  LP_LINK_CREATE_AIS);
        check_int("AIS ok not random",
                  plan.returned_is_random, 0);
        lp_link_create_resolve(
            1, LP_AIS_CAPABILITY_UNAVAILABLE, 1, &plan);
        check_int("cap unavailable falls to UDP",
                  plan.route, LP_LINK_CREATE_UDP);
        lp_link_create_resolve(1, LP_AIS_HTTP_405, 1,
                               &plan);
        check_int("405 falls to UDP", plan.route,
                  LP_LINK_CREATE_UDP);
        lp_link_create_resolve(1, LP_AIS_HTTP_501, 1,
                               &plan);
        check_int("501 falls to UDP", plan.route,
                  LP_LINK_CREATE_UDP);
        lp_link_create_resolve(1, LP_AIS_HTTP_OTHER, 1,
                               &plan);
        check_int("other HTTP fails random", plan.route,
                  LP_LINK_CREATE_FAILED_RANDOM);
        check_int("other HTTP random flag",
                  plan.returned_is_random, 1);
        lp_link_create_resolve(1, LP_AIS_EXCEPTION, 1,
                               &plan);
        check_int("exception fails random", plan.route,
                  LP_LINK_CREATE_FAILED_RANDOM);
        check_int("name never truncated",
                  plan.name_truncated, 0);
        check_int("link create bad outcome",
                  lp_link_create_resolve(
                      1, (LpAisOutcome)99, 1, &plan),
                  LP_INVALID_ARGUMENT);
    }

    /* COF sync mutex plan */
    {
        LpCofSyncPlan plan;
        lp_cof_sync_plan_resolve(LP_COF_OP_REMOVE_LINKS, 0,
                                 &plan);
        check_int("empty remove no lock",
                  plan.acquires_lock, 0);
        check_int("empty remove early return",
                  plan.early_return_no_lock, 1);
        lp_cof_sync_plan_resolve(LP_COF_OP_REMOVE_LINKS, 2,
                                 &plan);
        check_int("remove locks", plan.acquires_lock, 1);
        check_int("remove locked variant",
                  plan.uses_locked_variant, 1);
        lp_cof_sync_plan_resolve(LP_COF_OP_SYNC_LINKS, 0,
                                 &plan);
        check_int("sync always locks", plan.acquires_lock,
                  1);
        check_int("sync scan inside lock",
                  plan.scan_inside_lock, 1);
        lp_cof_sync_plan_resolve(LP_COF_OP_TAKEOFF_STALE,
                                 1, &plan);
        check_int("takeoff scan inside lock",
                  plan.scan_inside_lock, 1);
        lp_cof_sync_plan_resolve(LP_COF_OP_DETACH_STALE, 1,
                                 &plan);
        check_int("detach scan outside lock",
                  plan.scan_inside_lock, 0);
        check_int("detach remove locks",
                  plan.acquires_lock, 1);
        lp_cof_sync_plan_resolve(LP_COF_OP_DETACH_STALE, 0,
                                 &plan);
        check_int("detach empty no lock",
                  plan.acquires_lock, 0);
        check_int("cof plan bad op",
                  lp_cof_sync_plan_resolve(
                      (LpCofSyncOp)99, 1, &plan),
                  LP_INVALID_ARGUMENT);
    }

    /* detachInventoryItem routing */
    {
        LpWearableItem cof[4];
        cof[0] = item(50, 24, 18, 8, 60, "JacketLink");
        cof[1] = item(51, 24, 6, 0, 61, "VisorLink");
        cof[2] = item(52, 24, 6, 0, 61, "VisorLink2");
        cof[3] = item(61, 6, 6, 0, 600, "Visor");
        LpWornWearable worn[1] = {{8, 60, 500, "Jacket"}};
        LpDetachItem out;
        int32_t stale[4];
        lp_detach_inventory_item_resolve(
            60, cof, 4, worn, 1, 0, stale, 4, &out);
        check_int("direct worn routes takeoff",
                  out.action, LP_DETACH_ITEM_TAKEOFF);
        check_int("direct worn slot", out.slot, 8);
        lp_detach_inventory_item_resolve(
            50, cof, 4, worn, 1, 0, stale, 4, &out);
        check_int("COF link worn routes takeoff",
                  out.action, LP_DETACH_ITEM_TAKEOFF);
        check_int("COF link worn target", out.target_id,
                  60);
        lp_detach_inventory_item_resolve(
            51, cof, 4, worn, 1, 0, stale, 4, &out);
        check_int("RLVa detach refusal", out.action,
                  LP_DETACH_ITEM_REFUSE_RLVA);
        lp_detach_inventory_item_resolve(
            51, cof, 4, worn, 1, 1, stale, 4, &out);
        check_int("attachment detaches", out.action,
                  LP_DETACH_ITEM_DETACH);
        check_int("detach unwraps COF link",
                  out.target_id, 61);
        check_int("detach stale count", out.stale_count,
                  3);
        check_int("stale first is link", stale[0], 51);
        check_int("stale second duplicate link", stale[1],
                  52);
        check_int("stale third is target entry", stale[2],
                  61);
        lp_detach_inventory_item_resolve(
            777, cof, 4, worn, 1, 1, stale, 4, &out);
        check_int("unknown item detaches itself",
                  out.target_id, 777);
        check_int("unknown item no stale",
                  out.stale_count, 0);
    }

    /* Save-outfit worn pass + dead second pass */
    {
        LpWearableItem items[1] = {
            item(60, 5, 18, 8, 500, "Resolved Jacket")};
        items[0].description = "resolved desc";
        LpWornWearable worn[3] = {{8, 60, 500, ""},
                                  {4, 70, 501, "Tee"},
                                  {0, -1, -1, "Shape"}};
        int32_t linked[1] = {70};
        LpOutfitLink out[4];
        int32_t n = -1;
        lp_wearable_save_outfit_worn_pass(
            items, 1, linked, 1, worn, 3, out, 4, &n);
        check_int("worn pass emits unlinked only", n, 1);
        check_int("worn pass target", out[0].target_id,
                  60);
        check_int("worn pass inv 18", out[0].inv_type,
                  18);
        check_str("blank worn name uses resolved",
                  out[0].name, "Resolved Jacket");
        check_str("worn pass resolved desc",
                  out[0].description, "resolved desc");
        int32_t linked_all[2] = {60, 70};
        lp_wearable_save_outfit_worn_pass(
            items, 1, linked_all, 2, worn, 3, out, 4, &n);
        check_int("second worn pass emits zero (dead "
                  "duplicate)", n, 0);
        LpWornWearable worn2[1] = {{8, 88, 502, ""}};
        lp_wearable_save_outfit_worn_pass(
            items, 1, nullptr, 0, worn2, 1, out, 4, &n);
        check_str("unresolved blank name slot label",
                  out[0].name, "Jacket");
        check_str("unresolved desc empty",
                  out[0].description, "");
    }

    std::printf("agent_wearables_cof_sync_harness: "
                "%d checks, %d failures\n",
                checks, failures);
    return failures ? 1 : 0;
}
