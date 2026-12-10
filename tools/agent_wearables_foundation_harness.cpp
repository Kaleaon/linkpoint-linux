/*
 * agent_wearables_foundation_harness — non-Qt check of
 * the mirror-cycle-423 PR #59 foundation contract
 * (Dec 10, 2026: Android 46ea14d6). Pure resolvers
 * computed FOR REAL by the stub; no session/circuit
 * verb (D-C423-2).
 */
#include <cstdio>
#include <cstring>
#include <cstdint>
#include "linkpoint_base.h"
static int failures = 0, checks = 0;
static void ck(const char* n, long long got, long long want) {
    checks++; const int ok = got == want;
    std::printf("  [%s] %s\n", ok ? "ok" : "FAIL", n);
    if (!ok) { std::printf("      got %lld want %lld\n", got, want); failures++; }
}
static void cks(const char* n, const char* got, const char* want) {
    checks++; const int ok = got && want && !std::strcmp(got, want);
    std::printf("  [%s] %s\n", ok ? "ok" : "FAIL", n);
    if (!ok) { std::printf("      got %s want %s\n", got?got:"(null)", want?want:"(null)"); failures++; }
}
static LpWornWearable worn(int32_t t, int32_t id, const char* name="w") {
    LpWornWearable w; w.wearable_type=t; w.item_id=id; w.asset_id=id+1000; w.name=name; return w;
}
static LpWearableItem item(int32_t id,int32_t asset,int32_t asset_id,int32_t flags=0){
    LpWearableItem it; it.id=id; it.asset_type=asset; it.inv_type=18; it.flags=flags;
    it.asset_id=asset_id; it.name="n"; it.description="d"; return it;
}
int main(){
    /* Constants / wire */
    ck("msg request 381", LP_MSG_AGENT_WEARABLES_REQUEST, 381);
    ck("msg update 382", LP_MSG_AGENT_WEARABLES_UPDATE, 382);
    ck("msg now wearing 383", LP_MSG_AGENT_IS_NOW_WEARING, 383);
    ck("msg set appearance 84", LP_MSG_AGENT_SET_APPEARANCE, 84);
    ck("FT COF 46", LP_FT_CURRENT_OUTFIT, 46);
    ck("FT outfits 48", LP_FT_MY_OUTFITS, 48);
    LpAgentWearablesEncode enc;
    ck("encode 0 st", lp_agent_wearables_encode_plan(0,&enc), LP_OK);
    ck("encode 0 count", enc.encoded_count, 0);
    ck("encode 0 bytes", enc.total_bytes, 37);
    ck("encode msg", enc.msg_low, 382);
    ck("encode zerocoded", enc.zerocoded, 1);
    lp_agent_wearables_encode_plan(3,&enc);
    ck("encode 3 count", enc.encoded_count, 3);
    ck("encode 3 bytes", enc.total_bytes, 37+99);
    lp_agent_wearables_encode_plan(255,&enc);
    ck("encode 255 count", enc.encoded_count, 255);
    ck("encode 255 bytes", enc.total_bytes, 37+33*255);
    lp_agent_wearables_encode_plan(300,&enc);
    ck("encode 300 capped", enc.encoded_count, 255);
    ck("encode neg invalid", lp_agent_wearables_encode_plan(-1,&enc), LP_INVALID_ARGUMENT);
    ck("encode null invalid", lp_agent_wearables_encode_plan(1,nullptr), LP_INVALID_ARGUMENT);
    ck("type byte shape", lp_agent_wearables_entry_type_byte(0), 0);
    ck("type byte universal", lp_agent_wearables_entry_type_byte(16), 16);
    ck("type byte mask", lp_agent_wearables_entry_type_byte(0x1FF), 0xFF);
    ck("parse type 0", lp_agent_wearables_parse_type(0), 0);
    ck("parse type 16", lp_agent_wearables_parse_type(16), 16);
    ck("parse type 17 skip", lp_agent_wearables_parse_type(17), -1);
    ck("parse type 255 skip", lp_agent_wearables_parse_type(255), -1);

    /* Inbound worn update */
    LpWornWearable existing[2] = {worn(4,10,"Old Shirt"), worn(0,1,"Shapey")};
    LpAgentWearablesEntry entries[5];
    entries[0]={4,11,111,"","Inv Shirt"};
    entries[1]={0,1,101,"",nullptr};
    entries[2]={5,-1,0,"Null",nullptr};
    entries[3]={6,12,112,"Shoes",nullptr};
    entries[4]={6,13,113,"  ","Inv Shoes"};
    LpWornWearable out[8]; LpWornUpdate plan;
    ck("update other agent st", lp_worn_update_resolve(0,50,10,entries,5,existing,2,out,8,&plan), LP_OK);
    ck("update other rejected", plan.accepted, 0);
    ck("update other serial kept", (long long)plan.wearable_serial, 10);
    ck("update other no out", plan.out_count, 0);
    lp_worn_update_resolve(1,50,10,entries,5,existing,2,out,8,&plan);
    ck("update self accepted", plan.accepted, 1);
    ck("update serial serial+1", (long long)plan.wearable_serial, 51);
    ck("update out dedupe slot", plan.out_count, 3);
    ck("update skipped null", plan.skipped_null, 1);
    ck("update shirt id", out[0].item_id, 11);
    cks("update shirt inv name", out[0].name, "Inv Shirt");
    cks("update shape existing name", out[1].name, "Shapey");
    ck("update shoes last wins", out[2].item_id, 13);
    cks("update shoes blank->inv", out[2].name, "Inv Shoes");
    lp_worn_update_resolve(2,5,10,entries,0,existing,2,out,8,&plan);
    ck("update null agent accepted", plan.accepted, 1);
    ck("update serial never lowers", (long long)plan.wearable_serial, 10);
    ck("update empty replaces map", plan.out_count, 0);
    LpAgentWearablesEntry label_entry[1]={{8,20,120,"",nullptr}};
    lp_worn_update_resolve(1,60,10,label_entry,1,existing,2,out,8,&plan);
    cks("update label fallback", out[0].name, "Jacket");
    LpAgentWearablesEntry diff_item[1]={{4,99,199,"",nullptr}};
    lp_worn_update_resolve(1,60,10,diff_item,1,existing,2,out,8,&plan);
    cks("update diff item no existing name", out[0].name, "Shirt");
    ck("update invalid cap", lp_worn_update_resolve(1,1,1,entries,1,existing,2,out,-1,&plan), LP_INVALID_ARGUMENT);

    /* Request plan */
    LpWearablesRequest rq;
    lp_wearables_request_resolve(0,1,0,1,&rq);
    ck("auto request sends", rq.send_request, 1);
    ck("auto request synced after", rq.synced_after, 1);
    lp_wearables_request_resolve(0,1,0,0,&rq);
    ck("auto no circuit no send", rq.send_request, 0);
    ck("auto no circuit still synced", rq.synced_after, 1);
    lp_wearables_request_resolve(0,1,1,1,&rq);
    ck("auto already synced no send", rq.send_request, 0);
    lp_wearables_request_resolve(0,0,0,1,&rq);
    ck("auto disconnected no send", rq.send_request, 0);
    ck("auto disconnected unsynced", rq.synced_after, 0);
    lp_wearables_request_resolve(1,1,1,1,&rq);
    ck("explicit sends even synced", rq.send_request, 1);
    ck("explicit no illegal", rq.illegal_state, 0);
    lp_wearables_request_resolve(1,0,0,1,&rq);
    ck("explicit disconnected illegal", rq.illegal_state, 1);
    ck("explicit disconnected no send", rq.send_request, 0);

    /* Transmit */
    LpWornWearable unsorted[3]={worn(8,30),worn(0,10),worn(4,20)};
    LpWornWearable sorted[3]; LpTransmitWorn tx;
    lp_transmit_worn_resolve(0,unsorted,3,7,sorted,3,&tx);
    ck("tx no circuit no send", tx.sends, 0);
    ck("tx no circuit serial kept", (long long)tx.serial_after, 7);
    lp_transmit_worn_resolve(1,unsorted,3,7,sorted,3,&tx);
    ck("tx sends", tx.sends, 1);
    ck("tx serial used", (long long)tx.serial_used, 7);
    ck("tx serial after", (long long)tx.serial_after, 8);
    ck("tx first 382", tx.first_msg_low, 382);
    ck("tx second 383", tx.second_msg_low, 383);
    ck("tx sorted 0", sorted[0].wearable_type, 0);
    ck("tx sorted 1", sorted[1].wearable_type, 4);
    ck("tx sorted 2", sorted[2].wearable_type, 8);
    ck("tx count", tx.out_count, 3);
    lp_transmit_worn_resolve(1,unsorted,0,7,sorted,3,&tx);
    ck("tx empty still sends", tx.sends, 1);
    ck("tx empty serial increments", (long long)tx.serial_after, 8);

    /* Sync appearance */
    LpSyncAppearance sa;
    lp_sync_appearance_resolve(1,1,1,3,&sa);
    ck("appearance sends", sa.sends, 1);
    ck("appearance msg 84", sa.msg_low, 84);
    ck("appearance existing params", sa.uses_existing_params, 1);
    ck("appearance serial used", (long long)sa.serial_used, 3);
    ck("appearance serial after", (long long)sa.serial_after, 4);
    lp_sync_appearance_resolve(1,1,0,3,&sa);
    ck("appearance default params", sa.uses_existing_params, 0);
    lp_sync_appearance_resolve(0,1,1,3,&sa);
    ck("appearance disconnected noop", sa.sends, 0);
    ck("appearance disconnected serial kept", (long long)sa.serial_after, 3);
    lp_sync_appearance_resolve(1,0,1,3,&sa);
    ck("appearance no circuit noop", sa.sends, 0);

    /* RLVa outfit predicates */
    LpRlvaOutfit rv;
    lp_rlva_outfit_resolve(0,0,0,0,1,&rv);
    ck("rlva free add", rv.can_add, 1);
    ck("rlva free remove", rv.can_remove, 1);
    ck("rlva free modify", rv.can_modify, 1);
    lp_rlva_outfit_resolve(0,1,0,0,1,&rv);
    ck("rlva layer add blocked", rv.can_add, 0);
    ck("rlva layer add modify ok", rv.can_modify, 1);
    lp_rlva_outfit_resolve(0,1,0,1,0,&rv);
    ck("rlva no layer ignores layer", rv.can_add, 1);
    ck("rlva no layer remove ok", rv.can_remove, 1);
    lp_rlva_outfit_resolve(1,0,0,0,1,&rv);
    ck("rlva global add blocked", rv.can_add, 0);
    ck("rlva global add modify blocked", rv.can_modify, 0);
    lp_rlva_outfit_resolve(0,0,1,0,1,&rv);
    ck("rlva global rem blocked", rv.can_remove, 0);
    ck("rlva global rem modify blocked", rv.can_modify, 0);
    lp_rlva_outfit_resolve(0,0,0,1,1,&rv);
    ck("rlva layer rem blocked", rv.can_remove, 0);
    ck("rlva layer rem modify ok", rv.can_modify, 1);

    /* wearItem */
    LpWearItem wi;
    lp_wear_item_resolve(6,-1,50,0,-1,1,1,&wi);
    ck("wear object attach", wi.action, LP_WEAR_ITEM_ATTACH);
    ck("wear attach point 0", wi.attach_point, 0);
    lp_wear_item_resolve(49,-1,50,0,-1,1,1,&wi);
    ck("wear mesh attach", wi.action, LP_WEAR_ITEM_ATTACH);
    lp_wear_item_resolve(7,-1,50,0,-1,1,1,&wi);
    ck("wear notecard refuse", wi.action, LP_WEAR_ITEM_REFUSE);
    lp_wear_item_resolve(5,4,50,0,-1,0,1,&wi);
    ck("wear rlva add refuse", wi.action, LP_WEAR_ITEM_REFUSE_RLVA);
    ck("wear rlva notice only", wi.steps, LP_WEAR_STEP_NOTICE);
    lp_wear_item_resolve(5,4,50,1,40,1,0,&wi);
    ck("wear rlva replace refuse", wi.action, LP_WEAR_ITEM_REFUSE_RLVA);
    lp_wear_item_resolve(5,4,50,0,-1,1,0,&wi);
    ck("wear no existing rem ignored", wi.action, LP_WEAR_ITEM_WEAR);
    ck("wear replaced none", wi.replaced_id, -1);
    lp_wear_item_resolve(5,4,50,1,40,1,1,&wi);
    ck("wear replaced id", wi.replaced_id, 40);
    ck("wear steps all", wi.steps, 31);
    lp_wear_item_resolve(5,4,50,1,50,1,1,&wi);
    ck("wear same item no replaced", wi.replaced_id, -1);

    /* takeOffWearable slot */
    LpTakeOffSlot to;
    lp_takeoff_slot_resolve(0,0,0,0,0,&to);
    ck("takeoff body before rlva", to.action, LP_TAKEOFF_SLOT_REFUSE_BODY);
    cks("takeoff body label", to.label, "Shape");
    lp_takeoff_slot_resolve(4,0,0,0,0,&to);
    ck("takeoff rlva before existing", to.action, LP_TAKEOFF_SLOT_REFUSE_RLVA);
    lp_takeoff_slot_resolve(4,1,0,0,0,&to);
    ck("takeoff not found", to.action, LP_TAKEOFF_SLOT_NOT_FOUND);
    ck("takeoff not found no steps", to.steps, 0);
    lp_takeoff_slot_resolve(4,1,1,1,2,&to);
    ck("takeoff done", to.action, LP_TAKEOFF_SLOT_DONE);
    ck("takeoff steps with cof", to.steps, 31);
    lp_takeoff_slot_resolve(4,1,1,1,0,&to);
    ck("takeoff no stale no cof step", to.steps, 31-4);
    lp_takeoff_slot_resolve(4,1,1,0,2,&to);
    ck("takeoff no cof no cof step", to.steps, 31-4);
    ck("takeoff invalid slot", lp_takeoff_slot_resolve(17,1,1,0,0,&to), LP_INVALID_ARGUMENT);

    /* Worn display */
    LpWornWearable dw[3]={worn(0,10),worn(13,11),worn(4,12)};
    LpWearableItem cof[7]={
        item(20,25,30), item(21,6,-1), item(12,24,12),
        item(22,24,11), item(23,5,40), item(24,13,41),
        item(25,6,99)};
    int32_t att[8]; LpWornDisplay disp;
    lp_worn_display_resolve(dw,3,cof,7,att,8,&disp);
    ck("display wearable count", disp.wearable_count, 3);
    ck("display attachments", disp.attachment_count, 2);
    ck("display att 0", att[0], 21);
    ck("display att 1", att[1], 25);
    ck("display total", disp.total, 5);
    ck("display bom from worn", disp.bom_from_worn_map, 1);
    ck("display bom entries worn", disp.bom_entry_count, 3);
    ck("display bom count alpha", disp.bom_count, 1);
    LpWearableItem cof2[4]={item(1,5,0,14),item(2,13,0,0),item(3,6,-1),item(4,5,0,4)};
    lp_worn_display_resolve(nullptr,0,cof2,4,att,8,&disp);
    ck("display fallback flag", disp.bom_from_worn_map, 0);
    ck("display fallback entries", disp.bom_entry_count, 3);
    ck("display fallback bom tattoo", disp.bom_count, 1);
    ck("display fallback total att only", disp.total, 1);
    ck("display invalid", lp_worn_display_resolve(dw,-1,cof,7,att,8,&disp), LP_INVALID_ARGUMENT);

    std::printf("%s: %d checks, %d failures\n", failures?"FAIL":"PASS", checks, failures);
    return failures ? 1 : 0;
}
