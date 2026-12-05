/*
 * pr22_inventory_harness — non-Qt check of the PR #22 inventory
 * consistency / mutations surface (mirror cycle 179, Dec 5, 2026).
 *
 * Sources pinned via the GitHub API (PAT route) at
 * Linkpoint-Android remote main, merge e70ddb41 (PR #22,
 * 2026-12-05T18:36:57Z): core ViewerSession.kt (+163/-31),
 * inventory/AisClient.kt (+5/-1),
 * inventory/UdpInventoryDataSource.kt (+23/-40),
 * app ui/InfoScreens.kt (+35/-13), and AisClientTest.kt /
 * InventoryMutationsSessionTest.kt / InventoryRepositoryTest.kt.
 * The full diff is saved in goal hidden_files
 * scratch-c179-linux/ (pr22-compare.json + c179-patch-*.txt);
 * the s462 audit
 * (hidden_files/s462-pr22-inventory-audit.md) was read as a
 * cross-check. Every vector below is transcribed from those
 * tests or from the diff hunks; nothing is invented.
 *
 * SPDX-License-Identifier: MIT
 *
 * Pure helpers (strict UUID parse, fabricated-id detection,
 * type-name tables, default type, asset-id resolution,
 * created-id validation, sync-create guard, fetch parent
 * rule, stale-descendant purge, delete packet order, load
 * retry rule) are computed FOR REAL by the stub — a failure
 * is a real contract failure. Session verbs return
 * LP_NOT_LINKED against the stub (the base export is the
 * follow-up); the harness asserts exactly that, never a
 * faked live result. The Qt 6 consumption (InventoryScreen
 * Retry button, keyboard-first Tab/Enter/Esc, resizable
 * window, XDG config) is specified in
 * docs/PR22-INVENTORY-PARAMETERS.md, not probed here
 * (no Qt 6 on this VM).
 *
 * Traps this harness pins (do not "fix" them):
 * - the pending-id fallback is GONE: a create reply that
 *   does not parse as a UUID different from the parent
 *   FAILS (it used to fall back to the client-generated
 *   pending id — PR #15 text, now superseded);
 * - AisClient.extractIdFromResponse is now called with a
 *   BLANK fallback (""), so a reply with no id yields ""
 *   and fails — it no longer silently falls back to the
 *   parent id;
 * - the two type-name tables DISAGREE on purpose:
 *   "gesture" is asset 21 but inventory type 20, "mesh"
 *   asset 49 but inventory type 22, "animation" asset 20
 *   but inventory type 19, "settings" asset 56 but
 *   inventory type 25, "material" asset 57 but inventory
 *   type 26 — never use one table for the other field;
 * - "wearable" / "root" / "script" are inventory-type
 *   names only (asset table returns -1); "txtr_tga" /
 *   "lsltext" / "link" / "link_f" / "simstate" are asset
 *   names only (inventory table returns -1);
 * - linked_id present-but-zero resolves to NONE, with NO
 *   fallback to asset_id (the `when` picks the linked_id
 *   branch, then takeUnless zeroes it);
 * - a shadow_id of the zero UUID is skipped BEFORE the
 *   XOR, and a zero result after resolution is dropped;
 * - UDP folder copy is a 501 refusal, never an emulated
 *   move, and the operation log stays EMPTY after a
 *   rejected copy — no "udp-copy-..." id exists anymore;
 * - deleteFolder purges descendants FIRST
 *   (PurgeInventoryDescendents, then RemoveInventoryFolder);
 * - a malformed FetchInventoryDescendents2 response fails
 *   the WHOLE folder load (deliberate Aurora alignment),
 *   and the Retry button is the mitigation — never a
 *   partial listing;
 * - the "udp-folder-$name-$parentId" null-sender return
 *   is the PR #22 RESIDUAL (known gap, not a symbol):
 *   the shell detects such ids with
 *   lp_inventory_id_is_fabricated_udp and must refuse
 *   them;
 * - numeric type values arrive as integer text; a decimal
 *   string such as "3.7" follows the trunk STRING branch
 *   (toIntOrNull -> name table -> -1), not the Number
 *   branch — the C helper takes strings only.
 */
#include <cstdint>
#include <cstdio>
#include <cstring>

#include "linkpoint_base.h"

static int failures = 0;
static int checks = 0;

static void check(const char* name, int condition) {
    checks++;
    std::printf("  [%s] %s\n", condition ? "ok" : "FAIL", name);
    if (!condition) failures++;
}

static void check_str(const char* name, const char* got, const char* want) {
    checks++;
    int ok = got != nullptr && want != nullptr && std::strcmp(got, want) == 0;
    std::printf("  [%s] %s (got \"%s\", want \"%s\")\n",
                ok ? "ok" : "FAIL", name,
                got != nullptr ? got : "<null>",
                want != nullptr ? want : "<null>");
    if (!ok) failures++;
}

/* Session-test skeleton (InventoryMutationsSessionTest.kt):
 * root + system folders + Projects/Drafts user folders. */
static const char* ROOT = "00000000-0000-4000-8000-000000000001";
static const char* TEXTURES = "00000000-0000-4000-8000-000000000002";
static const char* NOTECARDS = "00000000-0000-4000-8000-000000000003";
static const char* LANDMARKS = "00000000-0000-4000-8000-000000000004";
static const char* TRASH = "00000000-0000-4000-8000-00000000000e";
static const char* CURRENT_OUTFIT = "00000000-0000-4000-8000-000000000046";
static const char* MY_OUTFITS = "00000000-0000-4000-8000-000000000048";
static const char* PROJECTS = "00000000-0000-4000-8000-0000000000aa";
static const char* DRAFTS = "00000000-0000-4000-8000-0000000000bb";

static LpInventoryFolder FOLDERS[9];

static void init_folders() {
    std::memset(FOLDERS, 0, sizeof(FOLDERS));
    struct Row { const char* id; const char* parent; int has_parent; const char* name; int32_t type; };
    static const Row rows[9] = {
        {ROOT, "", 0, "My Inventory", 8},
        {TEXTURES, ROOT, 1, "Textures", 0},
        {NOTECARDS, ROOT, 1, "Notecards", 7},
        {LANDMARKS, ROOT, 1, "Landmarks", 3},
        {TRASH, ROOT, 1, "Trash", 14},
        {CURRENT_OUTFIT, ROOT, 1, "Current Outfit", 46},
        {MY_OUTFITS, ROOT, 1, "My Outfits", 48},
        {PROJECTS, ROOT, 1, "Projects", -1},
        {DRAFTS, PROJECTS, 1, "Drafts", -1},
    };
    for (int i = 0; i < 9; i++) {
        std::strncpy(FOLDERS[i].id, rows[i].id, sizeof(FOLDERS[i].id) - 1);
        std::strncpy(FOLDERS[i].parent_id, rows[i].parent, sizeof(FOLDERS[i].parent_id) - 1);
        FOLDERS[i].has_parent = rows[i].has_parent;
        std::strncpy(FOLDERS[i].name, rows[i].name, sizeof(FOLDERS[i].name) - 1);
        FOLDERS[i].type_default = rows[i].type;
        FOLDERS[i].version = 1;
    }
}

static bool contains_id(const char (*ids)[37], size_t n, const char* want) {
    for (size_t i = 0; i < n; i++) {
        if (std::strcmp(ids[i], want) == 0) return true;
    }
    return false;
}

int main() {
    init_folders();
    char buf[64];
    char out[37];
    int v;

    /* ---- V-UUID: strict UUID parsing (parseUuid) ---- */
    check("V-UUID-1 valid lowercase parses",
          lp_inventory_parse_uuid("00000000-0000-4000-8000-0000000000aa", out) == 0);
    check_str("V-UUID-1 canonical form", out, "00000000-0000-4000-8000-0000000000aa");
    check("V-UUID-2 uppercase input canonicalises to lowercase",
          lp_inventory_parse_uuid("00000000-0000-4000-8000-0000000000AA", out) == 0);
    check_str("V-UUID-2 canonical form", out, "00000000-0000-4000-8000-0000000000aa");
    check("V-UUID-3 \"not-a-uuid\" rejected",
          lp_inventory_parse_uuid("not-a-uuid", out) == 1);
    check("V-UUID-4 empty string rejected",
          lp_inventory_parse_uuid("", out) == 1);
    check("V-UUID-5 NULL rejected",
          lp_inventory_parse_uuid(nullptr, out) == 1);
    check("V-UUID-6 wrong hyphen placement rejected",
          lp_inventory_parse_uuid("000000000000-4000-8000-000000000001", out) == 1);
    check("V-UUID-7 non-hex character rejected",
          lp_inventory_parse_uuid("g0000000-0000-4000-8000-000000000001", out) == 1);
    check("V-UUID-8 too short rejected",
          lp_inventory_parse_uuid("00000000-0000-4000-8000-0000000000a", out) == 1);
    check("V-UUID-9 fabricated udp-folder id is not a UUID",
          lp_inventory_parse_uuid("udp-folder-Shirt-00000000-0000-4000-8000-000000000001", out) == 1);
    check("V-UUID-10 zero UUID parses (it IS a UUID)",
          lp_inventory_parse_uuid("00000000-0000-0000-0000-000000000000", out) == 0);
    check_str("V-UUID-10 zero canonical form", out, "00000000-0000-0000-0000-000000000000");
    check("V-UUID-11 trailing space rejected (strict, no trim)",
          lp_inventory_parse_uuid("00000000-0000-4000-8000-0000000000aa ", out) == 1);

    /* ---- V-FAB: fabricated UDP id detection (the residual) ---- */
    check("V-FAB-1 udp-folder- placeholder detected",
          lp_inventory_id_is_fabricated_udp("udp-folder-Shirt-00000000-0000-4000-8000-000000000001") == 1);
    check("V-FAB-2 udp-copy- fabrication detected",
          lp_inventory_id_is_fabricated_udp("udp-copy-folder-1") == 1);
    check("V-FAB-3 real UUID is not fabricated",
          lp_inventory_id_is_fabricated_udp("00000000-0000-4000-8000-0000000000aa") == 0);
    check("V-FAB-4 empty id is not fabricated",
          lp_inventory_id_is_fabricated_udp("") == 0);
    check("V-FAB-5 NULL id is not fabricated",
          lp_inventory_id_is_fabricated_udp(nullptr) == 0);

    /* ---- V-TYPE-A: inventoryAssetType name table ---- */
    check("V-TYPE-A1 texture -> 0",
          lp_inventory_asset_type_from_name("texture", &v) == 0 && v == 0);
    check("V-TYPE-A2 landmark -> 3",
          lp_inventory_asset_type_from_name("landmark", &v) == 0 && v == 3);
    check("V-TYPE-A3 wearable is NOT an asset name -> -1",
          lp_inventory_asset_type_from_name("wearable", &v) == 0 && v == -1);
    check("V-TYPE-A4 root is NOT an asset name -> -1",
          lp_inventory_asset_type_from_name("root", &v) == 0 && v == -1);
    check("V-TYPE-A5 script is NOT an asset name -> -1",
          lp_inventory_asset_type_from_name("script", &v) == 0 && v == -1);
    check("V-TYPE-A6 txtr_tga -> 12",
          lp_inventory_asset_type_from_name("txtr_tga", &v) == 0 && v == 12);
    check("V-TYPE-A7 mesh -> 49",
          lp_inventory_asset_type_from_name("mesh", &v) == 0 && v == 49);
    check("V-TYPE-A8 settings -> 56",
          lp_inventory_asset_type_from_name("settings", &v) == 0 && v == 56);
    check("V-TYPE-A9 material -> 57",
          lp_inventory_asset_type_from_name("material", &v) == 0 && v == 57);
    check("V-TYPE-A10 LANDMARK uppercases to 3 (lowercased)",
          lp_inventory_asset_type_from_name("LANDMARK", &v) == 0 && v == 3);
    check("V-TYPE-A11 bogus name -> -1",
          lp_inventory_asset_type_from_name("bogus", &v) == 0 && v == -1);

    /* ---- V-TYPE-I: inventoryType name table ---- */
    check("V-TYPE-I1 texture -> 0",
          lp_inventory_type_from_name("texture", &v) == 0 && v == 0);
    check("V-TYPE-I2 landmark -> 3",
          lp_inventory_type_from_name("landmark", &v) == 0 && v == 3);
    check("V-TYPE-I3 wearable -> 18",
          lp_inventory_type_from_name("wearable", &v) == 0 && v == 18);
    check("V-TYPE-I4 root -> 9",
          lp_inventory_type_from_name("root", &v) == 0 && v == 9);
    check("V-TYPE-I5 script -> 10",
          lp_inventory_type_from_name("script", &v) == 0 && v == 10);
    check("V-TYPE-I6 gesture -> 20 (asset table says 21 — tables differ)",
          lp_inventory_type_from_name("gesture", &v) == 0 && v == 20);
    check("V-TYPE-I7 mesh -> 22 (asset table says 49 — tables differ)",
          lp_inventory_type_from_name("mesh", &v) == 0 && v == 22);
    check("V-TYPE-I8 settings -> 25 (asset table says 56 — tables differ)",
          lp_inventory_type_from_name("settings", &v) == 0 && v == 25);
    check("V-TYPE-I9 material -> 26 (asset table says 57 — tables differ)",
          lp_inventory_type_from_name("material", &v) == 0 && v == 26);
    check("V-TYPE-I10 animation -> 19",
          lp_inventory_type_from_name("animation", &v) == 0 && v == 19);
    check("V-TYPE-I11 bogus name -> -1",
          lp_inventory_type_from_name("bogus", &v) == 0 && v == -1);

    /* ---- V-PARSE: parseInventoryType (number or name) ---- */
    check("V-PARSE-1 numeric \"3\" asset -> 3",
          lp_inventory_parse_type_value("3", 1, &v) == 0 && v == 3);
    check("V-PARSE-2 numeric \"3\" inv -> 3",
          lp_inventory_parse_type_value("3", 0, &v) == 0 && v == 3);
    check("V-PARSE-3 name \"landmark\" asset -> 3",
          lp_inventory_parse_type_value("landmark", 1, &v) == 0 && v == 3);
    check("V-PARSE-4 name \"landmark\" inv -> 3",
          lp_inventory_parse_type_value("landmark", 0, &v) == 0 && v == 3);
    check("V-PARSE-5 name \"wearable\" asset -> -1",
          lp_inventory_parse_type_value("wearable", 1, &v) == 0 && v == -1);
    check("V-PARSE-6 name \"wearable\" inv -> 18",
          lp_inventory_parse_type_value("wearable", 0, &v) == 0 && v == 18);
    check("V-PARSE-7 padded numeric \"  20  \" asset -> 20",
          lp_inventory_parse_type_value("  20  ", 1, &v) == 0 && v == 20);
    check("V-PARSE-8 name \"mesh\" asset -> 49",
          lp_inventory_parse_type_value("mesh", 1, &v) == 0 && v == 49);
    check("V-PARSE-9 name \"mesh\" inv -> 22",
          lp_inventory_parse_type_value("mesh", 0, &v) == 0 && v == 22);
    check("V-PARSE-10 NULL value -> -1",
          lp_inventory_parse_type_value(nullptr, 1, &v) == 0 && v == -1);
    check("V-PARSE-11 empty value -> -1",
          lp_inventory_parse_type_value("", 0, &v) == 0 && v == -1);
    check("V-PARSE-12 overflowing numeric -> -1 (toIntOrNull)",
          lp_inventory_parse_type_value("99999999999", 1, &v) == 0 && v == -1);

    /* ---- V-DEFAULT: defaultInventoryType table ---- */
    static const struct { int32_t asset; int want; } kDefaults[] = {
        {0, 0}, {12, 0}, {1, 1}, {17, 1}, {2, 2}, {3, 3}, {6, 6}, {7, 7},
        {4, 10}, {10, 10}, {11, 10}, {5, 18}, {13, 18}, {8, 8}, {16, 8},
        {20, 19}, {21, 20}, {40, 23}, {45, 24}, {49, 22}, {56, 25},
        {57, 26}, {58, 27}, {59, 28}, {9, 8}, {22, -1}, {100, -1},
    };
    for (size_t i = 0; i < sizeof(kDefaults) / sizeof(kDefaults[0]); i++) {
        char name[48];
        std::snprintf(name, sizeof(name), "V-DEFAULT asset %d -> %d",
                      kDefaults[i].asset, kDefaults[i].want);
        check(name, lp_inventory_default_type(kDefaults[i].asset) == kDefaults[i].want);
    }

    /* ---- V-ASSETID: inventoryAssetId resolution ---- */
    check("V-ASSETID-1 linked_id wins over asset_id and shadow_id",
          lp_inventory_resolve_asset_id("30000000-0000-4000-8000-000000000003",
                                        "20000000-0000-4000-8000-000000000002",
                                        "1c115e51-04f4-123c-1fa6-98aff1034731", out) == 0);
    check_str("V-ASSETID-1 linked value", out, "30000000-0000-4000-8000-000000000003");
    check("V-ASSETID-2 asset_id wins when no linked_id",
          lp_inventory_resolve_asset_id(nullptr,
                                        "20000000-0000-4000-8000-000000000002",
                                        "1c115e51-04f4-123c-1fa6-98aff1034731", out) == 0);
    check_str("V-ASSETID-2 asset value", out, "20000000-0000-4000-8000-000000000002");
    check("V-ASSETID-3 shadow_id XOR link key recovers the asset id",
          lp_inventory_resolve_asset_id(nullptr, nullptr,
                                        "1c115e51-04f4-123c-1fa6-98aff1034731", out) == 0);
    check_str("V-ASSETID-3 shadow round-trip", out, "20000000-0000-4000-8000-000000000001");
    check("V-ASSETID-4 zero linked_id -> NONE, no fallback to asset_id (trunk quirk)",
          lp_inventory_resolve_asset_id("00000000-0000-0000-0000-000000000000",
                                        "20000000-0000-4000-8000-000000000002",
                                        nullptr, out) == 1 && out[0] == '\0');
    check("V-ASSETID-5 zero asset_id -> NONE",
          lp_inventory_resolve_asset_id(nullptr,
                                        "00000000-0000-0000-0000-000000000000",
                                        nullptr, out) == 1 && out[0] == '\0');
    check("V-ASSETID-6 zero shadow_id -> NONE",
          lp_inventory_resolve_asset_id(nullptr, nullptr,
                                        "00000000-0000-0000-0000-000000000000", out) == 1);
    check("V-ASSETID-7 all absent -> NONE",
          lp_inventory_resolve_asset_id(nullptr, nullptr, nullptr, out) == 1);
    check("V-ASSETID-8 malformed linked_id -> NONE",
          lp_inventory_resolve_asset_id("not-a-uuid", nullptr, nullptr, out) == 1);
    check("V-ASSETID-9 uppercase shadow canonicalises",
          lp_inventory_resolve_asset_id(nullptr, nullptr,
                                        "1C115E51-04F4-123C-1FA6-98AFF1034731", out) == 0);
    check_str("V-ASSETID-9 shadow canonical form", out, "20000000-0000-4000-8000-000000000001");
    check("V-ASSETID-10 zero linked_id + valid shadow -> NONE (linked branch wins)",
          lp_inventory_resolve_asset_id("00000000-0000-0000-0000-000000000000", nullptr,
                                        "1c115e51-04f4-123c-1fa6-98aff1034731", out) == 1);

    /* ---- V-CREATEID: created-folder-id validation ---- */
    check("V-CREATEID-1 new id != parent -> ok",
          lp_inventory_validate_created_folder_id("00000000-0000-4000-8000-0000000000cc",
                                                  "00000000-0000-4000-8000-0000000000aa") == 0);
    check("V-CREATEID-2 blank created id -> reject",
          lp_inventory_validate_created_folder_id("", "00000000-0000-4000-8000-0000000000aa") == 1);
    check("V-CREATEID-3 NULL created id -> reject",
          lp_inventory_validate_created_folder_id(nullptr, "00000000-0000-4000-8000-0000000000aa") == 1);
    check("V-CREATEID-4 created == parent -> reject",
          lp_inventory_validate_created_folder_id("00000000-0000-4000-8000-0000000000aa",
                                                  "00000000-0000-4000-8000-0000000000aa") == 1);
    check("V-CREATEID-5 created == parent, different case -> reject (ignoreCase)",
          lp_inventory_validate_created_folder_id("00000000-0000-4000-8000-0000000000AA",
                                                  "00000000-0000-4000-8000-0000000000aa") == 1);
    check("V-CREATEID-6 NULL parent, valid created -> ok",
          lp_inventory_validate_created_folder_id("00000000-0000-4000-8000-0000000000cc", nullptr) == 0);

    /* ---- V-SYNC: sync-create guard ---- */
    check("V-SYNC-1 AISv3 present -> must use async",
          lp_inventory_sync_create_must_use_async(1) == 1);
    check("V-SYNC-2 AISv3 absent -> sync path may run",
          lp_inventory_sync_create_must_use_async(0) == 0);

    /* ---- V-STALE: stale-descendant purge on refresh ---- */
    {
        char removed[16][37];
        size_t removed_count = 0;
        /* Root refresh, server omits Projects: Projects + Drafts go. */
        char returned1[8][37];
        const char* kids1[8] = {TEXTURES, NOTECARDS, LANDMARKS, TRASH,
                                CURRENT_OUTFIT, MY_OUTFITS};
        for (int i = 0; i < 6; i++) std::strncpy(returned1[i], kids1[i], 37);
        check("V-STALE-1 refresh root hiding Projects -> rc 0",
              lp_inventory_stale_descendant_ids(FOLDERS, 9, ROOT, returned1, 6,
                                               removed, 16, &removed_count) == 0);
        check("V-STALE-1 removed count is 2 (Projects + Drafts)",
              removed_count == 2);
        check("V-STALE-1 Projects removed",
              contains_id(removed, removed_count, PROJECTS));
        check("V-STALE-1 Drafts removed with its subtree",
              contains_id(removed, removed_count, DRAFTS));
        /* Root refresh, everything returned: nothing removed. */
        char returned2[9][37];
        const char* kids2[7] = {TEXTURES, NOTECARDS, LANDMARKS, TRASH,
                                CURRENT_OUTFIT, MY_OUTFITS, PROJECTS};
        for (int i = 0; i < 7; i++) std::strncpy(returned2[i], kids2[i], 37);
        check("V-STALE-2 refresh root with all children -> nothing removed",
              lp_inventory_stale_descendant_ids(FOLDERS, 9, ROOT, returned2, 7,
                                               removed, 16, &removed_count) == 0 &&
              removed_count == 0);
        /* Projects refresh, Drafts hidden: Drafts goes. */
        check("V-STALE-3 refresh Projects hiding Drafts -> Drafts removed",
              lp_inventory_stale_descendant_ids(FOLDERS, 9, PROJECTS, nullptr, 0,
                                               removed, 16, &removed_count) == 0 &&
              removed_count == 1 && contains_id(removed, removed_count, DRAFTS));
        /* Projects refresh, Drafts returned: nothing removed. */
        char returned4[1][37];
        std::strncpy(returned4[0], DRAFTS, 37);
        check("V-STALE-4 refresh Projects with Drafts -> nothing removed",
              lp_inventory_stale_descendant_ids(FOLDERS, 9, PROJECTS, returned4, 1,
                                               removed, 16, &removed_count) == 0 &&
              removed_count == 0);
        /* Trash has no children: nothing removed. */
        check("V-STALE-5 refresh Trash (childless) -> nothing removed",
              lp_inventory_stale_descendant_ids(FOLDERS, 9, TRASH, nullptr, 0,
                                               removed, 16, &removed_count) == 0 &&
              removed_count == 0);
        /* Unknown parent: no local children, nothing removed. */
        check("V-STALE-6 refresh unknown folder -> nothing removed",
              lp_inventory_stale_descendant_ids(FOLDERS, 9,
                                               "00000000-0000-4000-8000-0000000000ff",
                                               nullptr, 0, removed, 16,
                                               &removed_count) == 0 && removed_count == 0);
        /* Bad arguments. */
        check("V-STALE-7 NULL refreshed parent -> 1",
              lp_inventory_stale_descendant_ids(FOLDERS, 9, nullptr, nullptr, 0,
                                               removed, 16, &removed_count) == 1);
        check("V-STALE-7 NULL out_count -> 1",
              lp_inventory_stale_descendant_ids(FOLDERS, 9, ROOT, nullptr, 0,
                                               removed, 16, nullptr) == 1);
    }

    /* ---- V-PARENT: fetch child-parent rule ---- */
    check("V-PARENT-1 child parent == folder -> belongs",
          lp_inventory_fetch_child_parent_matches(LANDMARKS, LANDMARKS) == 1);
    check("V-PARENT-2 child parent != folder -> wrong parent",
          lp_inventory_fetch_child_parent_matches(NOTECARDS, LANDMARKS) == 0);
    check("V-PARENT-3 missing parent defaults to the folder -> belongs",
          lp_inventory_fetch_child_parent_matches(nullptr, LANDMARKS) == 1);
    check("V-PARENT-4 empty parent defaults to the folder -> belongs",
          lp_inventory_fetch_child_parent_matches("", LANDMARKS) == 1);

    /* ---- V-DELETE: deleteFolder packet order ---- */
    check("V-DELETE-1 step 0 is PurgeInventoryDescendents",
          lp_inventory_delete_folder_packet_order(0, buf, sizeof(buf)) == 0);
    check_str("V-DELETE-1 packet name", buf, "PurgeInventoryDescendents");
    check("V-DELETE-2 step 1 is RemoveInventoryFolder",
          lp_inventory_delete_folder_packet_order(1, buf, sizeof(buf)) == 0);
    check_str("V-DELETE-2 packet name", buf, "RemoveInventoryFolder");
    check("V-DELETE-3 step 2 -> error",
          lp_inventory_delete_folder_packet_order(2, buf, sizeof(buf)) == 1);
    check("V-DELETE-4 step -1 -> error",
          lp_inventory_delete_folder_packet_order(-1, buf, sizeof(buf)) == 1);

    /* ---- V-RETRY: inventory load retry rule ---- */
    check("V-RETRY-1 failed + not loaded + not cancelled -> Retry offered",
          lp_inventory_load_retry_offered(1, 0, 0) == 1);
    check("V-RETRY-2 folder loaded -> no Retry",
          lp_inventory_load_retry_offered(1, 1, 0) == 0);
    check("V-RETRY-3 cancelled -> no Retry (rethrow, not an error)",
          lp_inventory_load_retry_offered(1, 0, 1) == 0);
    check("V-RETRY-4 no failure -> no Retry",
          lp_inventory_load_retry_offered(0, 0, 0) == 0);
    check("V-RETRY-5 failed + loaded + cancelled -> no Retry",
          lp_inventory_load_retry_offered(1, 1, 1) == 0);

    /* ---- V-AIS: AisClientTest golden (blank fallback) ---- */
    check("V-AIS-1 blank body extracts no id (PR #22 fallback is \"\")",
          lp_ais_extract_id("", out, sizeof(out)) == 1);
    check("V-AIS-2 body with category_id == parent extracts it",
          lp_ais_extract_id("{\"category_id\":\"parent-1\"}", out, sizeof(out)) == 0);
    check_str("V-AIS-2 extracted id", out, "parent-1");
    check("V-AIS-3 extracted id == parent -> create REJECTED (201, \"new folder ID\")",
          lp_inventory_validate_created_folder_id("parent-1", "parent-1") == 1);
    check("V-AIS-4 server-assigned id != parent -> create accepted",
          lp_inventory_validate_created_folder_id("00000000-0000-4000-8000-0000000000cc",
                                                  "parent-1") == 0);

    /* ---- V-LANDMARK: session-test landmark chain, end to end ---- */
    check("V-LANDMARK-1 type \"landmark\" -> assetType 3",
          lp_inventory_parse_type_value("landmark", 1, &v) == 0 && v == 3);
    check("V-LANDMARK-2 missing inv_type -> defaultInventoryType(3) -> 3",
          lp_inventory_parse_type_value(nullptr, 0, &v) == 0 &&
          lp_inventory_default_type(3) == 3);
    check("V-LANDMARK-3 shadow_id resolves to the landmark asset id",
          lp_inventory_resolve_asset_id(nullptr, nullptr,
                                        "1c115e51-04f4-123c-1fa6-98aff1034731", out) == 0);
    check_str("V-LANDMARK-3 asset id", out, "20000000-0000-4000-8000-000000000001");
    check("V-LANDMARK-4 item parent == Landmarks folder -> belongs",
          lp_inventory_fetch_child_parent_matches(LANDMARKS, LANDMARKS) == 1);
    check("V-LANDMARK-5 item parent == Notecards folder, fetch Landmarks -> wrong parent",
          lp_inventory_fetch_child_parent_matches(NOTECARDS, LANDMARKS) == 0);

    /* ---- V-SESSION: session verbs fail honestly ---- */
    check("V-SESSION-1 lp_inventory_fetch_folder -> LP_NOT_LINKED",
          lp_inventory_fetch_folder(ROOT) == LP_NOT_LINKED);
    check("V-SESSION-2 lp_inventory_copy_folder -> LP_NOT_LINKED (real export: 501)",
          lp_inventory_copy_folder("00000000-0000-4000-8000-0000000000aa",
                                   "00000000-0000-4000-8000-0000000000bb") == LP_NOT_LINKED);
    check("V-SESSION-3 lp_inventory_save_outfit -> LP_NOT_LINKED",
          lp_inventory_save_outfit("Saved Outfit", out) == LP_NOT_LINKED);
    check("V-SESSION-4 lp_inventory_create_folder (PR #15) still LP_NOT_LINKED",
          lp_inventory_create_folder(ROOT, "New Folder", out) == LP_NOT_LINKED);

    /* ---- V-CONST: constants ---- */
    check_str("V-CONST-1 link key", LP_INVENTORY_LINK_KEY,
              "3c115e51-04f4-523c-9fa6-98aff1034730");
    check("V-CONST-2 UDP copy refusal status is 501",
          LP_INVENTORY_COPY_OVER_UDP_STATUS == 501);
    check("V-CONST-3 copy status equals the AIS 501 (same refusal class)",
          LP_INVENTORY_COPY_OVER_UDP_STATUS == LP_AIS_HTTP_STATUS_NOT_IMPLEMENTED);

    std::printf("pr22_inventory_harness: %s (%d checks, %d failures)\n",
                failures == 0 ? "all stub checks passed (PR #22 vectors "
                                "from AisClientTest.kt / "
                                "InventoryMutationsSessionTest.kt / "
                                "InventoryRepositoryTest.kt, pure helpers "
                                "computed for real, session verbs "
                                "LP_NOT_LINKED — no live leg claimed)"
                              : "FAILED",
                checks, failures);
    if (failures != 0) {
        std::printf("pr22_inventory_harness: %d check(s) FAILED\n", failures);
        return 1;
    }
    return 0;
}
