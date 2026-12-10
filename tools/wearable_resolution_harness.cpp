/*
 * wearable_resolution_harness — non-Qt check of the
 * mirror-cycle-420 wearable type/slot resolution
 * contract (Dec 10, 2026: Android d9639795 ViewerSession
 * + Models dependencies). Pure resolvers computed FOR
 * REAL by the stub; no session/circuit verb (D-C420-1).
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
                           const char* name = "n",
                           const char* desc = "d") {
    LpWearableItem it;
    it.id = id; it.asset_type = asset; it.inv_type = inv;
    it.flags = flags; it.asset_id = asset_id;
    it.name = name; it.description = desc;
    return it;
}

int main() {
    /* constants */
    check_int("clothing 5", LP_ASSET_CLOTHING, 5);
    check_int("object 6", LP_ASSET_OBJECT, 6);
    check_int("bodypart 13", LP_ASSET_BODYPART, 13);
    check_int("AT_LINK 24", LP_ASSET_LINK, 24);
    check_int("AT_LINK_FOLDER 25", LP_ASSET_LINK_FOLDER, 25);
    check_int("mesh 49", LP_ASSET_MESH, 49);
    check_int("wearable invType 18", LP_INV_WEARABLE, 18);
    check_int("wearFolder attach pt 0x80",
              LP_WEAR_FOLDER_ATTACH_PT, 0x80);

    /* WearableType table 0..16 */
    static const char* labels[17] = {
        "Shape", "Skin", "Hair", "Eyes", "Shirt", "Pants",
        "Shoes", "Socks", "Jacket", "Gloves", "Undershirt",
        "Underpants", "Skirt", "Alpha Mask", "Tattoo",
        "Physics", "Universal BoM"};
    for (int32_t c = 0; c <= 16; ++c) {
        char buf[64];
        std::snprintf(buf, sizeof buf, "fromCode %d", c);
        check_int(buf, lp_wearable_from_code(c), c);
        std::snprintf(buf, sizeof buf, "label %d", c);
        check_str(buf, lp_wearable_label(c), labels[c]);
        std::snprintf(buf, sizeof buf, "isBodyPart %d", c);
        check_int(buf, lp_wearable_is_body_part(c),
                  c <= 3 ? 1 : 0);
        std::snprintf(buf, sizeof buf, "isBomLayer %d", c);
        check_int(buf, lp_wearable_is_bom_layer(c),
                  (c == 13 || c == 14 || c == 16) ? 1 : 0);
    }
    check_int("fromCode -1 none", lp_wearable_from_code(-1), -1);
    check_int("fromCode 17 none", lp_wearable_from_code(17), -1);
    check_int("fromCode 255 none",
              lp_wearable_from_code(255), -1);
    check_int("label none null",
              lp_wearable_label(-1) == nullptr ? 1 : 0, 1);
    check_int("label 17 null",
              lp_wearable_label(17) == nullptr ? 1 : 0, 1);

    /* InventoryItem.wearableType */
    check_int("clothing flags shirt",
              lp_wearable_item_type(5, 4), 4);
    check_int("bodypart flags skin",
              lp_wearable_item_type(13, 1), 1);
    check_int("flags masked 0xFF",
              lp_wearable_item_type(5, 0x104), 4);
    check_int("clothing bad code none",
              lp_wearable_item_type(5, 99), -1);
    check_int("object no wearable type",
              lp_wearable_item_type(6, 4), -1);
    check_int("link no wearable type",
              lp_wearable_item_type(24, 4), -1);

    /* Inventory universe:
     * 0 shirt(100,cloth,inv18,flags4) 1 shape(101,body,0)
     * 2 link->100 (102) 3 link->999 unloaded inv18 flags5
     * 4 link->102 chain (103) 5 cycleA->106 (105)
     * 6 cycleB->105 (106) 7 link null asset (107)
     * 8 mesh (108,49) 9 object (109,6)
     * 10 link->108 (110) 11 skin-as-clothing flags1 (111)
     * 12 pants-as-bodypart flags5 (112)
     * 13 clothing bad flags99 (113) 14 bodypart bad (114)
     * 15 link inv18 flags0 unloaded (115->998)
     * 16 link inv18 flags2 unloaded (116->997)
     * 17 notecard (117,7) 18 link_folder (118,25) */
    LpWearableItem items[19] = {
        item(100, 5, 18, 4, 200, "Shirt A"),
        item(101, 13, 18, 0, 201, "Shape A"),
        item(102, 24, 18, 4, 100, "Link Shirt"),
        item(103, 24, 18, 5, 999, "Link Pants"),
        item(104, 24, 18, 4, 102, "Chain Link"),
        item(105, 24, 18, 4, 106, "Cycle A"),
        item(106, 24, 18, 4, 105, "Cycle B"),
        item(107, 24, 18, 4, -1, "Null Link"),
        item(108, 49, 22, 0, 208, "Mesh"),
        item(109, 6, 6, 0, 209, "Object"),
        item(110, 24, 22, 0, 108, "Link Mesh"),
        item(111, 5, 18, 1, 211, "Skin Cloth"),
        item(112, 13, 18, 5, 212, "Pants Body"),
        item(113, 5, 18, 99, 213, "Bad Cloth"),
        item(114, 13, 18, 99, 214, "Bad Body"),
        item(115, 24, 18, 0, 998, "Link Shape"),
        item(116, 24, 18, 2, 997, "Link Hair"),
        item(117, 7, 7, 0, 217, "Note"),
        item(118, 25, 25, 0, 218, "Folder Link"),
    };
    const int32_t n = 19;
    int32_t out = -99;
    auto resolve_idx = [&](int32_t i) {
        int32_t o = -99;
        lp_wearable_resolve_item(items, n, i, &o);
        return o;
    };
    auto target_id = [&](int32_t i) {
        int32_t o = -99;
        lp_wearable_link_target_id(items, n, i, &o);
        return o;
    };
    auto eff = [&](int32_t i) {
        int32_t o = -99;
        lp_wearable_effective_asset_type(items, n, i, &o);
        return o;
    };
    auto rtype = [&](int32_t i) {
        int32_t o = -99;
        lp_wearable_resolve_type(items, n, i, &o);
        return o;
    };

    /* resolveItem / linkTargetId */
    check_int("resolve direct", resolve_idx(0), 0);
    check_int("resolve link loaded", resolve_idx(2), 0);
    check_int("resolve chain", resolve_idx(4), 0);
    check_int("resolve unloaded stays link", resolve_idx(3), 3);
    check_int("resolve null asset stays", resolve_idx(7), 7);
    check_int("resolve cycle terminates at A",
              resolve_idx(5), 5);
    check_int("target direct own id", target_id(0), 100);
    check_int("target link", target_id(2), 100);
    check_int("target chain", target_id(4), 100);
    check_int("target unloaded yields id", target_id(3), 999);
    check_int("target null asset own id", target_id(7), 107);
    check_int("target cycle", target_id(5), 105);
    check_int("resolve bad index invalid",
              lp_wearable_resolve_item(items, n, 99, &out),
              LP_INVALID_ARGUMENT);
    check_int("resolve null out invalid",
              lp_wearable_resolve_item(items, n, 0, nullptr),
              LP_INVALID_ARGUMENT);

    /* effectiveAssetType: resolved + invType map */
    check_int("eff clothing", eff(0), 5);
    check_int("eff bodypart", eff(1), 13);
    check_int("eff loaded link clothing", eff(2), 5);
    check_int("eff loaded link mesh", eff(10), 49);
    check_int("eff unloaded inv18 pants clothing", eff(3), 5);
    check_int("eff unloaded inv18 shape code0 clothing",
              eff(15), 5);
    check_int("eff unloaded inv18 hair bodypart", eff(16), 13);
    static const int32_t invmap[][2] = {
        {0,0},{15,0},{1,1},{2,2},{3,3},{6,6},{17,6},{7,7},
        {10,10},{19,20},{20,21},{22,49},{25,56},{26,57},
        {4,24},{99,24}};
    for (auto& p : invmap) {
        LpWearableItem one[1] = {item(1, 24, p[0], 0, 999)};
        int32_t o = -99;
        lp_wearable_effective_asset_type(one, 1, 0, &o);
        char buf[64];
        std::snprintf(buf, sizeof buf, "eff inv %d->%d",
                      p[0], p[1]);
        check_int(buf, o, p[1]);
    }
    {   /* inv18 body codes 1..3 ->13, clothing ->5, bad->5 */
        static const int32_t codes[][2] = {
            {1,13},{2,13},{3,13},{4,5},{16,5},{99,5}};
        for (auto& p : codes) {
            LpWearableItem one[1] = {item(1, 24, 18, p[0], 999)};
            int32_t o = -99;
            lp_wearable_effective_asset_type(one, 1, 0, &o);
            char buf[64];
            std::snprintf(buf, sizeof buf,
                          "eff inv18 code %d->%d", p[0], p[1]);
            check_int(buf, o, p[1]);
        }
    }

    /* resolveWearableType (Models) */
    check_int("rtype clothing", rtype(0), 4);
    check_int("rtype shape", rtype(1), 0);
    check_int("rtype loaded link", rtype(2), 4);
    check_int("rtype unloaded link pants", rtype(3), 5);
    check_int("rtype unloaded link hair", rtype(16), 2);
    check_int("rtype unloaded link shape excluded",
              rtype(15), -1);
    check_int("rtype mesh none", rtype(8), -1);
    check_int("rtype bad clothing none", rtype(13), -1);
    check_int("rtype link mesh none", rtype(10), -1);

    /* resolveWearableSlot (ViewerSession, new) */
    LpWornWearable worn[3] = {
        {5, 999, 300, "Worn Pants"},   /* target of idx3 */
        {8, 100, 301, "Worn Jacket"},  /* direct shirt id */
        {1, 555, 302, "Worn Skin"},
    };
    auto slot = [&](int32_t i, const LpWornWearable* w,
                    int32_t wc) {
        int32_t o = -99;
        lp_wearable_resolve_slot(items, n, i, w, wc, &o);
        return o;
    };
    check_int("slot worn target beats type", slot(3, worn, 3), 5);
    check_int("slot worn direct beats type", slot(0, worn, 3), 8);
    check_int("slot worn via link target", slot(2, worn, 3), 8);
    check_int("slot no worn clothing", slot(0, nullptr, 0), 4);
    check_int("slot shape", slot(1, nullptr, 0), 0);
    check_int("slot skin-as-clothing via rtype",
              slot(11, nullptr, 0), 1);
    check_int("slot pants-as-bodypart via rtype",
              slot(12, nullptr, 0), 5);
    check_int("slot bad clothing falls SHIRT",
              slot(13, nullptr, 0), 4);
    check_int("slot bad bodypart falls SHAPE",
              slot(14, nullptr, 0), 0);
    check_int("slot unloaded link shape code0",
              slot(15, nullptr, 0), 0);
    check_int("slot unloaded link hair", slot(16, nullptr, 0), 2);
    check_int("slot mesh none", slot(8, nullptr, 0), -1);
    check_int("slot notecard none", slot(17, nullptr, 0), -1);
    check_int("slot folder link none", slot(18, nullptr, 0), -1);
    {   /* first worn match wins */
        LpWornWearable two[2] = {{8, 100, 1, "a"},
                                 {9, 100, 2, "b"}};
        check_int("slot first worn wins", slot(0, two, 2), 8);
    }

    /* isWearableItem / isBodyPartItem */
    auto is_w = [&](int32_t i, const LpWornWearable* w,
                    int32_t wc) {
        int32_t o = -99;
        lp_wearable_is_wearable_item(items, n, i, w, wc, &o);
        return o;
    };
    auto is_b = [&](int32_t i, const LpWornWearable* w,
                    int32_t wc) {
        int32_t o = -99;
        lp_wearable_is_body_part_item(items, n, i, w, wc, &o);
        return o;
    };
    check_int("isWearable clothing", is_w(0, nullptr, 0), 1);
    check_int("isWearable bodypart", is_w(1, nullptr, 0), 1);
    check_int("isWearable unloaded link pants",
              is_w(3, nullptr, 0), 1);
    check_int("isWearable mesh no", is_w(8, nullptr, 0), 0);
    check_int("isWearable mesh worn match",
              is_w(8, worn, 3), 0);
    { LpWornWearable w[1] = {{8, 108, 1, "x"}};
      check_int("isWearable worn object yes", is_w(8, w, 1), 1);
      check_int("isBody worn jacket no", is_b(8, w, 1), 0); }
    check_int("isBody bodypart", is_b(1, nullptr, 0), 1);
    /* C421 d5c1e82b clause supersedes cycle-420 "no" */
    check_int("isBody clothing skin-code yes (C421)",
              is_b(11, nullptr, 0), 1);
    check_int("isBody unloaded hair link", is_b(16, nullptr, 0), 1);
    check_int("isBody unloaded shape link eff5 no",
              is_b(15, nullptr, 0), 0);
    { LpWornWearable w[1] = {{1, 108, 1, "x"}};
      check_int("isBody worn skin match", is_b(8, w, 1), 1); }

    /* link invType + already-linked */
    auto link_inv = [&](int32_t i) {
        int32_t o = -99;
        lp_wearable_link_inv_type(items, n, i, &o);
        return o;
    };
    check_int("linkInv clothing 18", link_inv(0), 18);
    check_int("linkInv bodypart 18", link_inv(1), 18);
    check_int("linkInv mesh resolved inv", link_inv(10), 22);
    check_int("linkInv notecard inv", link_inv(17), 7);
    check_int("linkInv unloaded pants 18", link_inv(3), 18);
    {
        LpWearableItem cof[2] = {item(102, 24, 18, 4, 100),
                                 item(109, 6, 6, 0, 209)};
        int32_t o = -99;
        lp_wearable_already_linked(cof, 2, 100, &o);
        check_int("alreadyLinked via assetId", o, 1);
        lp_wearable_already_linked(cof, 2, 109, &o);
        check_int("alreadyLinked via id", o, 1);
        lp_wearable_already_linked(cof, 2, 777, &o);
        check_int("alreadyLinked no", o, 0);
    }

    /* folder classify */
    auto classify = [&](int32_t i) {
        LpWearFolderClass c = LP_WEAR_FOLDER_IGNORE;
        int32_t s = -99;
        lp_wearable_folder_classify(items, n, i, nullptr, 0,
                                    &c, &s);
        return (int32_t)c * 100 + (s + 1);
    };
    check_int("classify shirt wearable slot4",
              classify(0), 100 + 5);
    check_int("classify mesh attachment", classify(8), 200);
    check_int("classify object attachment", classify(9), 200);
    check_int("classify link mesh attachment",
              classify(10), 200);
    check_int("classify notecard ignore", classify(17), 0);
    check_int("classify bad clothing wearable SHIRT",
              classify(13), 100 + 5);

    /* COF stale decisions, order matters */
    auto stale = [&](int32_t i, int32_t incoming) {
        LpCofStaleAction a = LP_COF_KEEP;
        int32_t t = -99;
        lp_wearable_cof_stale_resolve(items, n, i, nullptr, 0,
                                      incoming, &a, &t);
        return (int32_t)a;
    };
    check_int("cof folder-link stale", stale(18, 0), 1);
    check_int("cof folder-link stale even incoming",
              stale(18, 1), 1);
    check_int("cof body part keep", stale(1, 0), 0);
    check_int("cof body keep even not incoming",
              stale(16, 0), 0);
    check_int("cof incoming keep", stale(0, 1), 0);
    check_int("cof clothing stale", stale(0, 0), 1);
    check_int("cof unloaded pants stale", stale(3, 0), 1);
    check_int("cof mesh detach+stale", stale(8, 0), 2);
    check_int("cof object detach+stale", stale(9, 0), 2);
    check_int("cof notecard keep", stale(17, 0), 0);
    {
        LpCofStaleAction a; int32_t t = -99;
        lp_wearable_cof_stale_resolve(items, n, 2, nullptr, 0,
                                      0, &a, &t);
        check_int("cof stale target unwrapped", t, 100);
    }

    /* applied record */
    {
        LpWearApplied ap;
        lp_wearable_applied_resolve(items, n, 2, 4, 1, 777, &ap);
        check_int("applied itemId target", ap.item_id, 100);
        check_int("applied assetId resolved", ap.asset_id, 200);
        check_str("applied name resolved", ap.name, "Shirt A");
        check_int("applied removed prev", ap.removed_prev_id, 777);
        check_int("applied no unremove", ap.unremove_target, 0);
        lp_wearable_applied_resolve(items, n, 2, 4, 1, 100, &ap);
        check_int("applied same target no removed",
                  ap.removed_prev_id, -1);
        check_int("applied same target unremove",
                  ap.unremove_target, 1);
        lp_wearable_applied_resolve(items, n, 0, 4, 0, 0, &ap);
        check_int("applied no prev", ap.removed_prev_id, -1);
        LpWearableItem blank[1] = {
            item(1, 5, 18, 4, -1, "  ")};
        lp_wearable_applied_resolve(blank, 1, 0, 4, 0, 0, &ap);
        check_str("applied blank name slot label",
                  ap.name, "Shirt");
        check_int("applied null asset -1", ap.asset_id, -1);
    }

    /* takeOff decision */
    {
        LpWearableItem cof[3] = {
            item(102, 24, 18, 4, 100, "Link Shirt"),
            item(120, 24, 18, 0, 101, "Link Shape"),
            item(121, 24, 18, 5, 999, "Link Pants"),
        };
        LpWornWearable w[1] = {{4, 100, 200, "Shirt A"}};
        LpTakeOff to;
        lp_wearable_takeoff_resolve(items, n, 100, cof, 3,
                                    w, 1, 1, &to);
        check_int("takeoff direct worn", to.action, 1);
        check_int("takeoff direct slot", to.slot, 4);
        lp_wearable_takeoff_resolve(items, n, 102, cof, 3,
                                    w, 1, 1, &to);
        check_int("takeoff unwrapped worn", to.action, 1);
        check_int("takeoff unwrapped slot", to.slot, 4);
        lp_wearable_takeoff_resolve(items, n, 120, cof, 3,
                                    nullptr, 0, 1, &to);
        check_int("takeoff body refuse", to.action, 2);
        check_str("takeoff body label", to.label, "Shape");
        lp_wearable_takeoff_resolve(items, n, 121, cof, 3,
                                    nullptr, 0, 0, &to);
        check_int("takeoff rlva refuse", to.action, 3);
        check_str("takeoff rlva label", to.label, "Pants");
        lp_wearable_takeoff_resolve(items, n, 121, cof, 3,
                                    nullptr, 0, 1, &to);
        check_int("takeoff cof slot", to.action, 1);
        check_int("takeoff cof slot pants", to.slot, 5);
        lp_wearable_takeoff_resolve(items, n, 4242, cof, 3,
                                    nullptr, 0, 1, &to);
        check_int("takeoff not found", to.action, 0);
        /* body-part via worn skin on a clothing COF entry */
        LpWearableItem cof2[1] = {
            item(130, 24, 18, 4, 888, "Odd")};
        LpWornWearable w2[1] = {{1, 888, 1, "Skin"}};
        lp_wearable_takeoff_resolve(items, n, 130, cof2, 1,
                                    w2, 1, 1, &to);
        check_int("takeoff worn skin direct first",
                  to.action, 1);
    }

    /* takeOffOrDetach */
    {
        LpTakeOffOrDetachAction a; int32_t id = -99;
        lp_wearable_takeoff_or_detach_resolve(
            items, n, 2, nullptr, 0, 1, &a, &id);
        check_int("tod wearable target ok", a, 1);
        check_int("tod target id", id, 100);
        lp_wearable_takeoff_or_detach_resolve(
            items, n, 2, nullptr, 0, 0, &a, &id);
        check_int("tod wearable fallback item", a, 2);
        check_int("tod fallback id", id, 102);
        lp_wearable_takeoff_or_detach_resolve(
            items, n, 10, nullptr, 0, 1, &a, &id);
        check_int("tod mesh detach", a, 0);
        check_int("tod detach target", id, 108);
    }

    /* attach gate */
    {
        LpAttachAction a; int32_t t = -99;
        lp_wearable_attach_resolve(items, n, 0, 1, &a, &t);
        check_int("attach clothing wears", a, 1);
        lp_wearable_attach_resolve(items, n, 2, 0, &a, &t);
        check_int("attach link clothing wears pre-rlva", a, 1);
        lp_wearable_attach_resolve(items, n, 8, 0, &a, &t);
        check_int("attach mesh rlva refuse", a, 2);
        lp_wearable_attach_resolve(items, n, 10, 1, &a, &t);
        check_int("attach link mesh rez", a, 0);
        check_int("attach rez target", t, 108);
    }

    /* save-outfit link planning */
    {
        LpWearableItem cof[5] = {
            item(118, 25, 25, 0, 218, "Folder"),
            item(102, 24, 18, 4, 100, "Link Shirt"),
            item(140, 24, 18, 4, 100, "Dup Shirt"),
            item(141, 24, 22, 0, 108, "Link Mesh"),
            item(142, 24, 18, 5, 999, ""),
        };
        LpWornWearable w[4] = {
            {4, 100, 200, "Shirt A"},      /* dup of cof */
            {5, -1, 0, "Null"},            /* NULL_UUID skip */
            {8, 555, 1, ""},               /* label fallback */
            {9, 109, 209, "  "},           /* resolved name */
        };
        LpOutfitLink links[8];
        int32_t count = -99;
        LpStatus st = lp_wearable_save_outfit_links(
            items, n, cof, 5, w, 4, links, 8, &count);
        check_int("save status ok", st, LP_OK);
        check_int("save count deduped", count, 5);
        check_int("save[0] shirt target", links[0].target_id, 100);
        check_int("save[0] inv 18", links[0].inv_type, 18);
        check_str("save[0] resolved name", links[0].name,
                  "Shirt A");
        check_int("save[1] mesh target", links[1].target_id, 108);
        check_int("save[1] mesh inv", links[1].inv_type, 22);
        check_str("save[1] mesh name", links[1].name, "Mesh");
        check_int("save[2] pants target", links[2].target_id, 999);
        check_int("save[2] pants inv 18", links[2].inv_type, 18);
        check_int("save[3] worn jacket target",
                  links[3].target_id, 555);
        check_int("save[3] worn inv 18", links[3].inv_type, 18);
        check_str("save[3] worn label name", links[3].name,
                  "Jacket");
        check_int("save[4] worn gloves target",
                  links[4].target_id, 109);
        check_str("save[4] worn resolved name", links[4].name,
                  "Object");
    }

    std::printf("wearable_resolution_harness: %d checks, %d failures\n",
                checks, failures);
    return failures ? 1 : 0;
}
