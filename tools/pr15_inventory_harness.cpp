/*
 * pr15_inventory_harness — non-Qt check of the PR #15 AISv3
 * inventory mutations + item actions surface (mirror cycle
 * 83, Dec 2, 2026).
 *
 * Sources pinned via the GitHub API (PAT route) at
 * Linkpoint-Android remote main, merge e2a91ee2 (PR #15,
 * 2026-12-03T01:27:39Z): core net/Http.kt / net/Caps.kt /
 * inventory/AisClient.kt / inventory/InventoryRepository.kt /
 * inventory/UdpInventoryDataSource.kt /
 * inventory/NotecardParser.kt / model/Models.kt /
 * ViewerSession.kt / cache/CachingHttp.kt /
 * app net/OkHttpViewerHttp.kt / ui/InventoryActionLogic.kt /
 * ui/InfoScreens.kt, and AisClientTest.kt /
 * InventoryMutationsSessionTest.kt /
 * InventoryRepositoryTest.kt / NotecardParserTest.kt /
 * InventoryActionLogicTest.kt. The full diff is saved in
 * goal hidden_files scratch-c83/pr15.diff. Every vector
 * below is transcribed from those tests or from the diff
 * hunks; nothing is invented.
 *
 * SPDX-License-Identifier: MIT
 *
 * Pure helpers (HTTP method dispatch, AIS URL building,
 * AIS id extraction, inventory-state helpers, action
 * capabilities, name cleaning, notecard parse/encode) are
 * computed FOR REAL by the stub — a failure is a real
 * contract failure. Session verbs return LP_NOT_LINKED
 * against the stub (the base export is the follow-up);
 * the harness asserts exactly that, never a faked live
 * result. The Qt 6 consumption (InventoryScreen workspace,
 * search field, breadcrumb, action sheet, rename/move
 * dialogs, landmark confirm, notecard reader modal,
 * keyboard-first Tab/Enter/Esc, resizable window, XDG
 * config) is specified in
 * docs/PR15-INVENTORY-PARAMETERS.md, not probed here
 * (no Qt 6 on this VM).
 *
 * Traps this harness pins (do not "fix" them):
 * - the AIS base URL is trimEnd('/') — a trailing slash
 *   on the capability URL builds the SAME category URL;
 * - HttpAisTransport throws AisCapabilityUnavailable on
 *   405/501 ONLY; any other non-2xx is an AisHttpException
 *   that propagates (the repository falls back on 405/501
 *   too, never on e.g. 404/500);
 * - the trunk routes moves over AIS (MOVE verb); base U-22
 *   says moves ALWAYS ride UDP and removed the MOVE-verb
 *   shape as a lineage invention — the contract pins the
 *   TRUNK shape, the divergence is BF-PR15-1/BF-PR15-2 in
 *   the parameters doc;
 * - a folder is protected when typeDefault != -1 (the
 *   trunk's OLD guard was >= 0 — same result, since -1 is
 *   the only non-system value), and the ROOT is protected
 *   even though its typeDefault (8) is already != -1;
 * - purge is allowed on a protected folder ONLY when its
 *   typeDefault is 14 (Trash) or 16 (Lost and Found);
 * - a blank rename is an ERROR; a blank create becomes
 *   "New Folder"; names are take(63);
 * - the FetchInventoryDescendents2 merge keeps the
 *   skeleton typeDefault when a fetch reports -1 (Trash
 *   stays 14, Textures stays 0);
 * - search is case-insensitive across ALL loaded folders
 *   and items, but a blank query matches NOTHING (not
 *   everything) — blank means "show this folder";
 * - eligible move targets exclude Trash AND its subtree
 *   and, for a folder move, the folder and ITS subtree
 *   (no cycles); the root sorts first, then breadcrumbs;
 * - "Text length" is a UTF-8 BYTE count, and only the
 *   OUTER one at braceDepth <= 1 counts — an embedded
 *   item's description never matches;
 * - notecard decode strips trailing NULs and turns CRLF
 *   into LF; a raw UTF-8 asset with no Linden header is
 *   returned whole (BOM skipped);
 * - the .ics golden from cycle 82 is untouched here, but
 *   the merge diff also moves the group-chat echo append
 *   BEFORE the circuit send and widens the self-echo dedup
 *   window to -2000..10000 ms — session-internal, noted
 *   in the parameters doc, no symbol.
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

/* Sample state from InventoryActionLogicTest.kt (the same
 * skeleton the session test uses, with the session test's
 * "Projects"/"Drafts" user folders renamed to the action
 * test's "Builds"/"Skyboxes" — same shapes, same
 * typeDefaults). */
static const char* ROOT = "00000000-0000-4000-8000-000000000001";
static const char* TEXTURES = "00000000-0000-4000-8000-000000000002";
static const char* NOTECARDS = "00000000-0000-4000-8000-000000000003";
static const char* LANDMARKS = "00000000-0000-4000-8000-000000000004";
static const char* TRASH = "00000000-0000-4000-8000-00000000000e";
static const char* BUILDS = "00000000-0000-4000-8000-0000000000aa";
static const char* SKYBOXES = "00000000-0000-4000-8000-0000000000bb";
static const char* OLD_BUILDS = "00000000-0000-4000-8000-0000000000cc";

static LpInventoryFolder FOLDERS[8];
static LpInventoryItem ITEMS[3];

static void fill_folder(LpInventoryFolder* f, const char* id, const char* parent,
                        const char* name, int32_t type_default) {
    std::memset(f, 0, sizeof(*f));
    std::strncpy(f->id, id, sizeof(f->id) - 1);
    if (parent != nullptr) {
        f->has_parent = 1;
        std::strncpy(f->parent_id, parent, sizeof(f->parent_id) - 1);
    }
    std::strncpy(f->name, name, sizeof(f->name) - 1);
    f->type_default = type_default;
    f->version = 1;
}

static void fill_item(LpInventoryItem* it, const char* id, const char* parent,
                      const char* name, int32_t asset_type, const char* desc,
                      const char* asset_id) {
    std::memset(it, 0, sizeof(*it));
    std::strncpy(it->id, id, sizeof(it->id) - 1);
    std::strncpy(it->parent_id, parent, sizeof(it->parent_id) - 1);
    std::strncpy(it->name, name, sizeof(it->name) - 1);
    it->asset_type = asset_type;
    it->inv_type = asset_type;
    if (desc != nullptr) std::strncpy(it->description, desc, sizeof(it->description) - 1);
    if (asset_id != nullptr) {
        it->has_asset_id = 1;
        std::strncpy(it->asset_id, asset_id, sizeof(it->asset_id) - 1);
    }
}

static void build_sample_state() {
    fill_folder(&FOLDERS[0], ROOT, nullptr, "My Inventory", 8);
    fill_folder(&FOLDERS[1], TEXTURES, ROOT, "Textures", 0);
    fill_folder(&FOLDERS[2], NOTECARDS, ROOT, "Notecards", 7);
    fill_folder(&FOLDERS[3], LANDMARKS, ROOT, "Landmarks", 3);
    fill_folder(&FOLDERS[4], TRASH, ROOT, "Trash", 14);
    fill_folder(&FOLDERS[5], BUILDS, ROOT, "Builds", -1);
    fill_folder(&FOLDERS[6], SKYBOXES, BUILDS, "Skyboxes", -1);
    fill_folder(&FOLDERS[7], OLD_BUILDS, TRASH, "Old Builds", -1);
    fill_item(&ITEMS[0], "10000000-0000-4000-8000-000000000001", LANDMARKS,
              "clubhub Arrival", 3, "Live music venue",
              "20000000-0000-4000-8000-000000000001");
    fill_item(&ITEMS[1], "10000000-0000-4000-8000-000000000002", SKYBOXES,
              "Builder Notes", 7, "UTF-8 instructions for skybox",
              "20000000-0000-4000-8000-000000000002");
    fill_item(&ITEMS[2], "10000000-0000-4000-8000-000000000003", OLD_BUILDS,
              "Discarded Texture", 0, "",
              "20000000-0000-4000-8000-000000000003");
}

static int ids_equal(char (*a)[37], size_t n, const char** want, size_t want_n) {
    if (n != want_n) return 0;
    for (size_t i = 0; i < n; i++) {
        if (std::strcmp(a[i], want[i]) != 0) return 0;
    }
    return 1;
}

int main() {
    char buf[512];
    char big[8192];
    char out_ids[16][37];
    size_t out_count = 0;
    build_sample_state();

    std::printf("pr15_inventory_harness — PR #15 AISv3 inventory mutations + item actions\n");

    /* ---- S1: constants ----------------------------------- */
    std::printf("S1: constants\n");
    check_str("cap InventoryAPIv3", LP_CAP_INVENTORY_API_V3, "InventoryAPIv3");
    check("405 is the AIS method-not-allowed status",
          LP_AIS_HTTP_STATUS_METHOD_NOT_ALLOWED == 405);
    check("501 is the AIS not-implemented status",
          LP_AIS_HTTP_STATUS_NOT_IMPLEMENTED == 501);
    check("name max is 63", LP_INVENTORY_NAME_MAX == 63);
    check("FT_TRASH is 14", LP_INVENTORY_FT_TRASH == 14);
    check("FT_LOST_AND_FOUND is 16", LP_INVENTORY_FT_LOST_AND_FOUND == 16);
    check("asset landmark is 3", LP_INVENTORY_ASSET_LANDMARK == 3);
    check("asset clothing is 5", LP_INVENTORY_ASSET_CLOTHING == 5);
    check("asset object is 6", LP_INVENTORY_ASSET_OBJECT == 6);
    check("asset notecard is 7", LP_INVENTORY_ASSET_NOTECARD == 7);
    check("asset body part is 13", LP_INVENTORY_ASSET_BODY_PART == 13);
    check("asset gesture is 21", LP_INVENTORY_ASSET_GESTURE == 21);
    check("HTTP default timeout is 30000 ms", LP_HTTP_TIMEOUT_MS_DEFAULT == 30000);
    check("notecard fetch timeout is 25000 ms", LP_NOTECARD_FETCH_TIMEOUT_MS == 25000);

    /* ---- S2: HTTP method dispatch ------------------------ */
    std::printf("S2: HTTP method dispatch\n");
    {
        LpHttpMethod m = LP_HTTP_METHOD_UNSUPPORTED;
        check("kind(get) == GET",
              lp_http_method_kind("get", &m) == 0 && m == LP_HTTP_METHOD_GET);
        check("kind(POST) == POST",
              lp_http_method_kind("POST", &m) == 0 && m == LP_HTTP_METHOD_POST);
        check("kind(Put) == PUT (case-insensitive)",
              lp_http_method_kind("Put", &m) == 0 && m == LP_HTTP_METHOD_PUT);
        check("kind(DELETE) == DELETE",
              lp_http_method_kind("DELETE", &m) == 0 && m == LP_HTTP_METHOD_DELETE);
        check("kind(patch) == PATCH",
              lp_http_method_kind("patch", &m) == 0 && m == LP_HTTP_METHOD_PATCH);
        check("kind(MOVE) == MOVE",
              lp_http_method_kind("MOVE", &m) == 0 && m == LP_HTTP_METHOD_MOVE);
        check("kind(Copy) == COPY",
              lp_http_method_kind("Copy", &m) == 0 && m == LP_HTTP_METHOD_COPY);
        check("kind(OPTIONS) fails as UNSUPPORTED",
              lp_http_method_kind("OPTIONS", &m) != 0 && m == LP_HTTP_METHOD_UNSUPPORTED);
        check("kind(\"\") fails", lp_http_method_kind("", &m) != 0);
        check("kind(NULL) fails", lp_http_method_kind(nullptr, &m) != 0);
        check("kind(NULL out) fails", lp_http_method_kind("GET", nullptr) != 0);
        check("PATCH needs the JVM raw socket", lp_http_method_needs_raw_socket(LP_HTTP_METHOD_PATCH) == 1);
        check("MOVE needs the JVM raw socket", lp_http_method_needs_raw_socket(LP_HTTP_METHOD_MOVE) == 1);
        check("COPY needs the JVM raw socket", lp_http_method_needs_raw_socket(LP_HTTP_METHOD_COPY) == 1);
        check("GET does not need the raw socket", lp_http_method_needs_raw_socket(LP_HTTP_METHOD_GET) == 0);
        check("POST does not need the raw socket", lp_http_method_needs_raw_socket(LP_HTTP_METHOD_POST) == 0);
        check("PUT does not need the raw socket", lp_http_method_needs_raw_socket(LP_HTTP_METHOD_PUT) == 0);
        check("DELETE does not need the raw socket", lp_http_method_needs_raw_socket(LP_HTTP_METHOD_DELETE) == 0);
    }

    /* ---- S3: AIS URL building ---------------------------- */
    std::printf("S3: AIS URL building\n");
    check("category URL (trailing-slash base)",
          lp_ais_category_url("http://grid.example/ais/", "parent-1", buf, sizeof(buf)) == 0);
    check_str("category URL value", buf, "http://grid.example/ais/category/parent-1");
    check("category URL (no trailing slash) is identical",
          lp_ais_category_url("http://grid.example/ais", "parent-1", buf, sizeof(buf)) == 0);
    check_str("category URL value, slash-free base", buf, "http://grid.example/ais/category/parent-1");
    check("item URL",
          lp_ais_item_url("http://grid.example/ais/", "item-42", buf, sizeof(buf)) == 0);
    check_str("item URL value", buf, "http://grid.example/ais/item/item-42");
    check("children URL (purge target)",
          lp_ais_category_children_url("http://grid.example/ais/", "trash-folder-14", buf, sizeof(buf)) == 0);
    check_str("children URL value", buf, "http://grid.example/ais/category/trash-folder-14/children");
    check("Destination header is the target category URL",
          lp_ais_destination_url("http://grid.example/ais/", "target-folder-9", buf, sizeof(buf)) == 0);
    check_str("Destination value", buf, "http://grid.example/ais/category/target-folder-9");
    check("category URL rejects NULL base",
          lp_ais_category_url(nullptr, "x", buf, sizeof(buf)) != 0);
    check("category URL rejects empty id",
          lp_ais_category_url("http://grid.example/ais/", "", buf, sizeof(buf)) != 0);

    /* ---- S4: AIS id extraction --------------------------- */
    std::printf("S4: AIS id extraction\n");
    check("extract category_id from _embedded categories",
          lp_ais_extract_id(
              "{\"_embedded\":{\"categories\":[{\"category_id\":\"created-cat-001\",\"name\":\"Quotes \\\" & \\\\ Folder\"}]}}",
              buf, sizeof(buf)) == 0);
    check_str("extracted created-cat-001", buf, "created-cat-001");
    check("extract id from {\"id\":\"ok-id\"}",
          lp_ais_extract_id("{\"id\":\"ok-id\"}", buf, sizeof(buf)) == 0);
    check_str("extracted ok-id", buf, "ok-id");
    check("extract category_id from LLSD-XML golden",
          lp_ais_extract_id(
              "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n<llsd>\n  <map>\n    <key>_embedded</key>\n    <map>\n      <key>categories</key>\n      <map>\n        <key>11111111-2222-3333-4444-555555555555</key>\n        <map>\n          <key>category_id</key>\n          <uuid>11111111-2222-3333-4444-555555555555</uuid>\n          <key>name</key>\n          <string>SL Subfolder</string>\n        </map>\n      </map>\n    </map>\n  </map>\n</llsd>\n",
              buf, sizeof(buf)) == 0);
    check_str("extracted LLSD category id", buf, "11111111-2222-3333-4444-555555555555");
    check("empty item_id is skipped, category_id wins",
          lp_ais_extract_id("{\"item_id\":\"\",\"category_id\":\"cat-9\"}", buf, sizeof(buf)) == 0);
    check_str("extracted cat-9", buf, "cat-9");
    check("top-level item_id beats _embedded category_id",
          lp_ais_extract_id(
              "{\"item_id\":\"top-item\",\"_embedded\":{\"categories\":[{\"category_id\":\"cat-1\"}]}}",
              buf, sizeof(buf)) == 0);
    check_str("extracted top-item", buf, "top-item");
    check("map-form _embedded resolves category_id",
          lp_ais_extract_id(
              "{\"_embedded\":{\"11111111-2222-3333-4444-555555555555\":{\"category_id\":\"11111111-2222-3333-4444-555555555555\"}}}",
              buf, sizeof(buf)) == 0);
    check_str("extracted map-form id", buf, "11111111-2222-3333-4444-555555555555");
    check("{\"status\":\"ok\"} has no id",
          lp_ais_extract_id("{\"status\":\"ok\"}", buf, sizeof(buf)) != 0);
    check("blank body has no id",
          lp_ais_extract_id("   ", buf, sizeof(buf)) != 0);
    check("NULL body fails", lp_ais_extract_id(nullptr, buf, sizeof(buf)) != 0);

    /* ---- S5: inventory state helpers --------------------- */
    std::printf("S5: inventory state helpers\n");
    check("typeDefault -1 is not protected", lp_inventory_is_protected_default(-1) == 0);
    check("typeDefault 0 is protected", lp_inventory_is_protected_default(0) == 1);
    check("typeDefault 14 is protected", lp_inventory_is_protected_default(14) == 1);
    check("root is protected",
          lp_inventory_is_protected_folder(ROOT, FOLDERS, 8, ROOT) == 1);
    check("Textures is protected",
          lp_inventory_is_protected_folder(ROOT, FOLDERS, 8, TEXTURES) == 1);
    check("Builds is not protected",
          lp_inventory_is_protected_folder(ROOT, FOLDERS, 8, BUILDS) == 0);
    check("unknown folder is not protected",
          lp_inventory_is_protected_folder(ROOT, FOLDERS, 8,
              "99999999-9999-9999-9999-999999999999") == 0);
    check("trashFolderId finds Trash",
          lp_inventory_trash_folder_id(FOLDERS, 8, buf) == 0);
    check_str("trash id", buf, TRASH);
    check("isInSubtree: Skyboxes in Builds", lp_inventory_is_in_subtree(FOLDERS, 8, SKYBOXES, BUILDS) == 1);
    check("isInSubtree: Builds NOT in Skyboxes", lp_inventory_is_in_subtree(FOLDERS, 8, BUILDS, SKYBOXES) == 0);
    check("isInSubtree: folder in itself", lp_inventory_is_in_subtree(FOLDERS, 8, BUILDS, BUILDS) == 1);
    check("isInSubtree: unknown folder is not in Builds",
          lp_inventory_is_in_subtree(FOLDERS, 8, "99999999-9999-9999-9999-999999999999", BUILDS) == 0);
    {
        /* Cycle safety: A <-> B must terminate. */
        LpInventoryFolder cyc[2];
        fill_folder(&cyc[0], "aaaaaaaa-0000-4000-8000-000000000001",
                    "aaaaaaaa-0000-4000-8000-000000000002", "Cycle A", -1);
        fill_folder(&cyc[1], "aaaaaaaa-0000-4000-8000-000000000002",
                    "aaaaaaaa-0000-4000-8000-000000000001", "Cycle B", -1);
        check("isInSubtree terminates on a parent cycle (A in B)",
              lp_inventory_is_in_subtree(cyc, 2,
                  "aaaaaaaa-0000-4000-8000-000000000001",
                  "aaaaaaaa-0000-4000-8000-000000000002") == 1);
        check("breadcrumb terminates on a parent cycle",
              lp_inventory_folder_breadcrumb(cyc, 2, ROOT,
                  "aaaaaaaa-0000-4000-8000-000000000001", buf, sizeof(buf)) == 0);
        check_str("cycle breadcrumb walks both names", buf, "Cycle B / Cycle A");
    }
    check("trashed item is in Trash",
          lp_inventory_is_item_in_trash(FOLDERS, 8, &ITEMS[2]) == 1);
    check("notecard item is not in Trash",
          lp_inventory_is_item_in_trash(FOLDERS, 8, &ITEMS[1]) == 0);
    check("Old Builds is in Trash (below the root)",
          lp_inventory_is_folder_in_trash(FOLDERS, 8, OLD_BUILDS) == 1);
    check("Trash itself is NOT 'in Trash'",
          lp_inventory_is_folder_in_trash(FOLDERS, 8, TRASH) == 0);
    check("Builds is not in Trash",
          lp_inventory_is_folder_in_trash(FOLDERS, 8, BUILDS) == 0);
    check("subtree(BUILDS) has 2 ids",
          lp_inventory_subtree_folder_ids(FOLDERS, 8, BUILDS, out_ids, 16, &out_count) == 0 &&
          out_count == 2);
    {
        const char* want[] = {BUILDS, SKYBOXES};
        check("subtree(BUILDS) is Builds + Skyboxes",
              ids_equal(out_ids, out_count, want, 2));
    }
    check("subtree(ROOT) has all 8 ids",
          lp_inventory_subtree_folder_ids(FOLDERS, 8, ROOT, out_ids, 16, &out_count) == 0 &&
          out_count == 8);
    check("breadcrumb(Skyboxes) is the full path",
          lp_inventory_folder_breadcrumb(FOLDERS, 8, ROOT, SKYBOXES, buf, sizeof(buf)) == 0);
    check_str("breadcrumb value", buf, "My Inventory / Builds / Skyboxes");
    check("breadcrumb(root) is just the root name",
          lp_inventory_folder_breadcrumb(FOLDERS, 8, ROOT, ROOT, buf, sizeof(buf)) == 0);
    check_str("breadcrumb root value", buf, "My Inventory");
    check("breadcrumb(unknown) is an em-dash",
          lp_inventory_folder_breadcrumb(FOLDERS, 8, ROOT,
              "99999999-9999-9999-9999-999999999999", buf, sizeof(buf)) == 0);
    check_str("breadcrumb unknown value", buf, "\xE2\x80\x94");
    check("navigationPathTo(Skyboxes) has 2 steps",
          lp_inventory_navigation_path_to(FOLDERS, 8, ROOT, SKYBOXES, out_ids, 16, &out_count) == 0 &&
          out_count == 2);
    {
        const char* want[] = {BUILDS, SKYBOXES};
        check("navigation path is Builds then Skyboxes",
              ids_equal(out_ids, out_count, want, 2));
    }
    check("navigationPathTo(root) is empty",
          lp_inventory_navigation_path_to(FOLDERS, 8, ROOT, ROOT, out_ids, 16, &out_count) == 0 &&
          out_count == 0);
    check("children(root) has 5 folders",
          lp_inventory_children(FOLDERS, 8, ROOT, out_ids, 16, &out_count) == 0 &&
          out_count == 5);
    {
        const char* want[] = {BUILDS, LANDMARKS, NOTECARDS, TEXTURES, TRASH};
        check("children(root) sorted by name",
              ids_equal(out_ids, out_count, want, 5));
    }
    check("searchFolders(skybox) finds Skyboxes",
          lp_inventory_search_folders(FOLDERS, 8, ROOT, "skybox", out_ids, 16, &out_count) == 0 &&
          out_count == 1);
    check("searchFolders is case-insensitive (SKYBOX)",
          lp_inventory_search_folders(FOLDERS, 8, ROOT, "SKYBOX", out_ids, 16, &out_count) == 0 &&
          out_count == 1);
    check("searchFolders(builds) finds Builds + Old Builds",
          lp_inventory_search_folders(FOLDERS, 8, ROOT, "builds", out_ids, 16, &out_count) == 0 &&
          out_count == 2);
    check("searchFolders(blank) matches nothing",
          lp_inventory_search_folders(FOLDERS, 8, ROOT, "   ", out_ids, 16, &out_count) == 0 &&
          out_count == 0);
    check("searchFolders never returns the root",
          lp_inventory_search_folders(FOLDERS, 8, ROOT, "inventory", out_ids, 16, &out_count) == 0 &&
          out_count == 0);
    check("searchItems(skybox) finds Builder Notes by description",
          lp_inventory_search_items(ITEMS, 3, "skybox", out_ids, 16, &out_count) == 0 &&
          out_count == 1);
    check("searchItems(venue) finds the landmark by description",
          lp_inventory_search_items(ITEMS, 3, "venue", out_ids, 16, &out_count) == 0 &&
          out_count == 1);
    check("searchItems(blank) matches nothing",
          lp_inventory_search_items(ITEMS, 3, "", out_ids, 16, &out_count) == 0 &&
          out_count == 0);
    check("items_in_folder(Landmarks) has the landmark",
          lp_inventory_items_in_folder(ITEMS, 3, LANDMARKS, out_ids, 16, &out_count) == 0 &&
          out_count == 1);
    check("items_in_folder(root) is empty",
          lp_inventory_items_in_folder(ITEMS, 3, ROOT, out_ids, 16, &out_count) == 0 &&
          out_count == 0);
    check("eligibleMoveTargets(moving Skyboxes) has 5",
          lp_inventory_eligible_move_targets(FOLDERS, 8, ROOT, SKYBOXES, out_ids, 16, &out_count) == 0 &&
          out_count == 5);
    {
        const char* want[] = {ROOT, BUILDS, LANDMARKS, NOTECARDS, TEXTURES};
        check("move targets exclude Trash subtree + the folder itself, root first",
              ids_equal(out_ids, out_count, want, 5));
    }
    check("eligibleMoveTargets(moving an item) has 6",
          lp_inventory_eligible_move_targets(FOLDERS, 8, ROOT, nullptr, out_ids, 16, &out_count) == 0 &&
          out_count == 6);
    {
        const char* want[] = {ROOT, BUILDS, SKYBOXES, LANDMARKS, NOTECARDS, TEXTURES};
        check("item move targets exclude only the Trash subtree, breadcrumb order",
              ids_equal(out_ids, out_count, want, 6));
    }

    /* ---- S6: action logic -------------------------------- */
    std::printf("S6: action logic\n");
    {
        LpInventoryPrimaryTap tap;
        check("landmark taps to teleport confirm",
              lp_inventory_primary_tap_decision(3, &tap) == 0 &&
              tap == LP_INVENTORY_TAP_LANDMARK_TELEPORT_CONFIRM);
        check("notecard taps to the reader",
              lp_inventory_primary_tap_decision(7, &tap) == 0 &&
              tap == LP_INVENTORY_TAP_NOTECARD_READER);
        check("object taps to the action sheet",
              lp_inventory_primary_tap_decision(6, &tap) == 0 &&
              tap == LP_INVENTORY_TAP_ACTION_SHEET);
        /* C342: a60b1d1c routes texture taps to the preview, not
         * the action sheet — mirrors the Android test change in
         * the same commit (InventoryActionLogicTest). */
        check("texture taps to the texture preview",
              lp_inventory_primary_tap_decision(0, &tap) == 0 &&
              tap == LP_INVENTORY_TAP_TEXTURE_PREVIEW);
        check("primary tap rejects NULL out",
              lp_inventory_primary_tap_decision(3, nullptr) != 0);
    }
    check_str("label Texture", (lp_inventory_asset_type_label(0, buf, sizeof(buf)) == 0 ? buf : "?"), "Texture");
    check_str("label Sound", (lp_inventory_asset_type_label(1, buf, sizeof(buf)) == 0 ? buf : "?"), "Sound");
    check_str("label Calling card", (lp_inventory_asset_type_label(2, buf, sizeof(buf)) == 0 ? buf : "?"), "Calling card");
    check_str("label Landmark", (lp_inventory_asset_type_label(3, buf, sizeof(buf)) == 0 ? buf : "?"), "Landmark");
    check_str("label Clothing", (lp_inventory_asset_type_label(5, buf, sizeof(buf)) == 0 ? buf : "?"), "Clothing");
    check_str("label Object", (lp_inventory_asset_type_label(6, buf, sizeof(buf)) == 0 ? buf : "?"), "Object");
    check_str("label Notecard", (lp_inventory_asset_type_label(7, buf, sizeof(buf)) == 0 ? buf : "?"), "Notecard");
    check_str("label Script", (lp_inventory_asset_type_label(10, buf, sizeof(buf)) == 0 ? buf : "?"), "Script");
    check_str("label Body part", (lp_inventory_asset_type_label(13, buf, sizeof(buf)) == 0 ? buf : "?"), "Body part");
    check_str("label Animation", (lp_inventory_asset_type_label(20, buf, sizeof(buf)) == 0 ? buf : "?"), "Animation");
    check_str("label Gesture", (lp_inventory_asset_type_label(21, buf, sizeof(buf)) == 0 ? buf : "?"), "Gesture");
    check_str("label Mesh", (lp_inventory_asset_type_label(49, buf, sizeof(buf)) == 0 ? buf : "?"), "Mesh");
    check_str("label Settings", (lp_inventory_asset_type_label(56, buf, sizeof(buf)) == 0 ? buf : "?"), "Settings");
    check_str("label unknown type", (lp_inventory_asset_type_label(99, buf, sizeof(buf)) == 0 ? buf : "?"), "Item (99)");
    {
        LpInventoryActionCapabilities caps;
        check("caps(root) computes",
              lp_inventory_capabilities_for_folder(FOLDERS, 8, ROOT, &FOLDERS[0], &caps) == 0);
        check("root is protected", caps.is_protected_system_folder == 1);
        check("root cannot be renamed", caps.can_rename == 0);
        check("root cannot be moved", caps.can_move == 0);
        check("root cannot move to Trash", caps.can_move_to_trash == 0);
        check("root cannot be deleted permanently", caps.can_delete_permanently_with_confirm == 0);
        check("root cannot be emptied", caps.can_empty_trash_with_confirm == 0);
        check("caps(Textures) computes",
              lp_inventory_capabilities_for_folder(FOLDERS, 8, ROOT, &FOLDERS[1], &caps) == 0);
        check("Textures is protected", caps.is_protected_system_folder == 1);
        check("Textures cannot be renamed", caps.can_rename == 0);
        check("caps(Trash) computes",
              lp_inventory_capabilities_for_folder(FOLDERS, 8, ROOT, &FOLDERS[4], &caps) == 0);
        check("Trash is protected", caps.is_protected_system_folder == 1);
        check("Trash is the trash root", caps.is_trash_root_folder == 1);
        check("Trash can be emptied with confirm", caps.can_empty_trash_with_confirm == 1);
        check("Trash cannot be renamed", caps.can_rename == 0);
        check("Trash cannot be deleted permanently", caps.can_delete_permanently_with_confirm == 0);
        check("no subfolder under Trash", caps.can_create_subfolder == 0);
        check("caps(Builds) computes",
              lp_inventory_capabilities_for_folder(FOLDERS, 8, ROOT, &FOLDERS[5], &caps) == 0);
        check("Builds is not protected", caps.is_protected_system_folder == 0);
        check("Builds can be renamed", caps.can_rename == 1);
        check("Builds can be moved", caps.can_move == 1);
        check("Builds can move to Trash", caps.can_move_to_trash == 1);
        check("Builds cannot be deleted permanently yet", caps.can_delete_permanently_with_confirm == 0);
        check("Builds cannot be emptied", caps.can_empty_trash_with_confirm == 0);
        check("caps(Old Builds, in Trash) computes",
              lp_inventory_capabilities_for_folder(FOLDERS, 8, ROOT, &FOLDERS[7], &caps) == 0);
        check("Old Builds cannot move to Trash again", caps.can_move_to_trash == 0);
        check("Old Builds can be deleted permanently", caps.can_delete_permanently_with_confirm == 1);
        check("caps(notecard item) computes",
              lp_inventory_capabilities_for_item(FOLDERS, 8, ROOT, &ITEMS[1], &caps) == 0);
        check("items are never protected", caps.is_protected_system_folder == 0);
        check("notecard can be renamed", caps.can_rename == 1);
        check("notecard can be moved", caps.can_move == 1);
        check("notecard can move to Trash", caps.can_move_to_trash == 1);
        check("notecard cannot be deleted permanently yet", caps.can_delete_permanently_with_confirm == 0);
        check("notecard cannot empty Trash", caps.can_empty_trash_with_confirm == 0);
        check("caps(trashed item) computes",
              lp_inventory_capabilities_for_item(FOLDERS, 8, ROOT, &ITEMS[2], &caps) == 0);
        check("trashed item cannot move to Trash again", caps.can_move_to_trash == 0);
        check("trashed item can be deleted permanently", caps.can_delete_permanently_with_confirm == 1);
        check("no subfolder under a trashed item", caps.can_create_subfolder == 0);
    }
    {
        int global = -1;
        check("blank query is not a global search",
              lp_inventory_visible_is_global_search("", &global) == 0 && global == 0);
        check("whitespace query is not a global search",
              lp_inventory_visible_is_global_search("   ", &global) == 0 && global == 0);
        check("non-blank query is a global search",
              lp_inventory_visible_is_global_search("sky", &global) == 0 && global == 1);
        check("visible mode rejects NULL", lp_inventory_visible_is_global_search(nullptr, &global) != 0);
    }
    check("clean_name trims",
          lp_inventory_clean_name("  My Folder  ", 1, buf, sizeof(buf)) == 0);
    check_str("cleaned name", buf, "My Folder");
    check("blank create becomes New Folder",
          lp_inventory_clean_name("   ", 1, buf, sizeof(buf)) == 0);
    check_str("blank create value", buf, "New Folder");
    check("blank rename is an error",
          lp_inventory_clean_name("   ", 0, buf, sizeof(buf)) != 0);
    {
        char long_name[80];
        std::memset(long_name, 'x', sizeof(long_name) - 1);
        long_name[sizeof(long_name) - 1] = '\0';
        check("70-char name is taken to 63",
              lp_inventory_clean_name(long_name, 1, buf, sizeof(buf)) == 0 &&
              std::strlen(buf) == 63);
    }

    /* ---- S7: notecard parsing ---------------------------- */
    std::printf("S7: notecard parsing\n");
    {
        const char* body_text = "Caf\xC3\xA9 na\xC3\xAFve \xE2\x80\x94 \xE6\x9D\xB1\xE4\xBA\xAC\xE3\x82\xBF\xE3\x83\xAF\xE3\x83\xBC \xE2\x80\x94 \xF0\x9F\x9A\x80\xE2\x9C\xA8\nSecond line with } braces { inside body!";
        check("encode round-trips the multi-byte golden",
              lp_notecard_encode_linden(body_text, std::strlen(body_text), big, sizeof(big)) == 0);
        check("encoded payload states the UTF-8 byte count",
              std::strstr(big, "Text length 85\n") != nullptr);
        check("encoded payload opens Linden text version 2",
              std::strncmp(big, "Linden text version 2\n", 22) == 0);
        check("extract recovers the multi-byte body",
              lp_notecard_extract_body_text(
                  reinterpret_cast<const uint8_t*>(big), std::strlen(big),
                  buf, sizeof(buf)) == 0);
        check_str("multi-byte body", buf, body_text);
    }
    {
        const char* wire =
            "Linden text version 2\n{\nLLEmbeddedItems version 1\n{\ncount 1\n{\next char index 0\ninv_item\t0\n\t{\nitem_id\t11111111-2222-3333-4444-555555555555\nname\tEmbedded Landmark|\n\t}\n}\n}\nText length 45\nRules of the region:\n1. Be kind.\n2. Have fun!\n}\n";
        check("embedded-items block does not hijack Text length",
              lp_notecard_extract_body_text(
                  reinterpret_cast<const uint8_t*>(wire), std::strlen(wire),
                  buf, sizeof(buf)) == 0);
        check_str("embedded-items body", buf, "Rules of the region:\n1. Be kind.\n2. Have fun!");
    }
    check("CRLF empty notecard extracts empty",
          lp_notecard_extract_body_text(
              reinterpret_cast<const uint8_t*>("Linden text version 1\r\n{\r\nText length 0\r\n}\r\n"),
              std::strlen("Linden text version 1\r\n{\r\nText length 0\r\n}\r\n"),
              buf, sizeof(buf)) == 0);
    check_str("empty body", buf, "");
    {
        const char* crlf_wire =
            "Linden text version 2\r\n{\r\nLLEmbeddedItems version 1\r\n{\r\ncount 0\r\n}\r\nText length 14\r\nLine A\r\nLine B\r\n}\r\n";
        check("CRLF body extracts with LF endings",
              lp_notecard_extract_body_text(
                  reinterpret_cast<const uint8_t*>(crlf_wire), std::strlen(crlf_wire),
                  buf, sizeof(buf)) == 0);
        check_str("CRLF body", buf, "Line A\nLine B");
    }
    {
        static const uint8_t plain[] = {
            0xEF, 0xBB, 0xBF,
            'P', 'l', 'a', 'i', 'n', ' ', 'O', 'p', 'e', 'n', 'S', 'i', 'm', ' ',
            't', 'e', 'x', 't', ' ', 'a', 's', 's', 'e', 't', ' ', 0xE2, 0x80, 0x94,
            ' ', 0xD0, 0xBF, 0xD1, 0x80, 0xD0, 0xB8, 0xD0, 0xB2, 0xD0, 0xB5, 0xD1, 0x82, '!',
        };
        check("plain UTF-8 asset with BOM falls back to the whole text",
              lp_notecard_extract_body_text(plain, sizeof(plain), buf, sizeof(buf)) == 0);
        check_str("plain fallback body", buf, "Plain OpenSim text asset \xE2\x80\x94 \xD0\xBF\xD1\x80\xD0\xB8\xD0\xB2\xD0\xB5\xD1\x82!");
    }
    check("empty byte array extracts empty",
          lp_notecard_extract_body_text(reinterpret_cast<const uint8_t*>(""), 0, buf, sizeof(buf)) == 0);
    check_str("empty extraction", buf, "");

    /* ---- S8: session verbs fail honestly ------------------ */
    std::printf("S8: session verbs fail honestly\n");
    {
        char new_id[37];
        check("lp_inventory_create_folder -> LP_NOT_LINKED",
              lp_inventory_create_folder(ROOT, "New Folder", new_id) == LP_NOT_LINKED);
        check("lp_inventory_rename_folder -> LP_NOT_LINKED",
              lp_inventory_rename_folder(BUILDS, "Renamed") == LP_NOT_LINKED);
        check("lp_inventory_move_folder -> LP_NOT_LINKED",
              lp_inventory_move_folder(BUILDS, ROOT) == LP_NOT_LINKED);
        check("lp_inventory_trash_folder -> LP_NOT_LINKED",
              lp_inventory_trash_folder(BUILDS) == LP_NOT_LINKED);
        check("lp_inventory_remove_folder -> LP_NOT_LINKED",
              lp_inventory_remove_folder(BUILDS) == LP_NOT_LINKED);
        check("lp_inventory_rename_item -> LP_NOT_LINKED",
              lp_inventory_rename_item("10000000-0000-4000-8000-000000000002", "Renamed") == LP_NOT_LINKED);
        check("lp_inventory_move_item -> LP_NOT_LINKED",
              lp_inventory_move_item("10000000-0000-4000-8000-000000000002", BUILDS, "") == LP_NOT_LINKED);
        check("lp_inventory_trash_item -> LP_NOT_LINKED",
              lp_inventory_trash_item("10000000-0000-4000-8000-000000000002") == LP_NOT_LINKED);
        check("lp_inventory_remove_item -> LP_NOT_LINKED",
              lp_inventory_remove_item("10000000-0000-4000-8000-000000000002") == LP_NOT_LINKED);
        check("lp_inventory_purge_folder -> LP_NOT_LINKED",
              lp_inventory_purge_folder(TRASH) == LP_NOT_LINKED);
        check("lp_inventory_fetch_notecard_text -> LP_NOT_LINKED",
              lp_inventory_fetch_notecard_text(
                  "10000000-0000-4000-8000-000000000002",
                  "20000000-0000-4000-8000-000000000002", buf, sizeof(buf)) == LP_NOT_LINKED);
    }

    std::printf("pr15_inventory_harness: %s (%d checks, %d failures)\n",
                failures == 0 ? "all stub checks passed (PR #15 vectors "
                                "from AisClientTest.kt / "
                                "InventoryMutationsSessionTest.kt / "
                                "InventoryRepositoryTest.kt / "
                                "NotecardParserTest.kt / "
                                "InventoryActionLogicTest.kt, pure helpers "
                                "computed for real, session verbs "
                                "LP_NOT_LINKED — no live leg claimed)"
                              : "FAILED",
                checks, failures);
    if (failures != 0) {
        std::printf("pr15_inventory_harness: %d check(s) FAILED\n", failures);
        return 1;
    }
    return 0;
}
