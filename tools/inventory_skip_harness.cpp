/*
 * inventory_skip_harness — mirror cycle 432 (Android
 * 4c662201: skip ID-less inventory records instead of
 * failing the fetch; bug-report title code+category).
 * Pure resolvers computed FOR REAL by the stub; no
 * Qt/session/HTTP/socket verb (D-C432-1).
 */
#include <cstdio>
#include <cstring>
#include "linkpoint_base.h"
static int failures = 0, checks = 0;
static void ck(const char* n, long long got, long long want) {
    checks++; const int ok = got == want;
    std::printf("  [%s] %s\n", ok ? "ok" : "FAIL", n);
    if (!ok) { std::printf("      got %lld want %lld\n", got, want); failures++; }
}
static void cks(const char* n, const char* got, const char* want) {
    checks++; const int ok = got && std::strcmp(got, want) == 0;
    std::printf("  [%s] %s\n", ok ? "ok" : "FAIL", n);
    if (!ok) { std::printf("      got [%s] want [%s]\n", got ? got : "(null)", want); failures++; }
}
static LpInvSkipRecordStep rec(int kind, int is_map, int id, int parent) {
    LpInvSkipRecordStep s{}; lp_inv_skip_record(kind, is_map, id, parent, &s); return s;
}
int main() {
    ck("kind folder", LP_INV_SKIP_FOLDER, 0);
    ck("kind child", LP_INV_SKIP_CHILD, 1);
    ck("kind item", LP_INV_SKIP_ITEM, 2);
    ck("parent default", LP_INV_SKIP_PARENT_DEFAULT, 0);
    ck("parent match", LP_INV_SKIP_PARENT_MATCH, 1);
    ck("parent wrong", LP_INV_SKIP_PARENT_WRONG, 2);
    ck("fetch ok", LP_INV_SKIP_FETCH_OK, 0);
    ck("fetch no list", LP_INV_SKIP_FETCH_NO_FOLDER_LIST, 1);
    ck("fetch requested missing", LP_INV_SKIP_FETCH_REQUESTED_MISSING, 2);

    /* Record matrix: kind x (non-map, no-id, good) x parent. */
    for (int kind = 0; kind < 3; kind++) {
        char b[64]; LpInvSkipRecordStep s;
        s = rec(kind, 0, 1, LP_INV_SKIP_PARENT_MATCH);
        std::snprintf(b, sizeof b, "k%d non-map skipped", kind); ck(b, s.skipped, 1);
        std::snprintf(b, sizeof b, "k%d non-map count", kind); ck(b, s.count_increment, 1);
        std::snprintf(b, sizeof b, "k%d non-map no throw", kind); ck(b, s.throws, 0);
        std::snprintf(b, sizeof b, "k%d non-map not kept", kind); ck(b, s.keep, 0);
        s = rec(kind, 1, 0, LP_INV_SKIP_PARENT_MATCH);
        std::snprintf(b, sizeof b, "k%d no-id skipped", kind); ck(b, s.skipped, 1);
        std::snprintf(b, sizeof b, "k%d no-id count", kind); ck(b, s.count_increment, 1);
        s = rec(kind, 1, 1, LP_INV_SKIP_PARENT_MATCH);
        std::snprintf(b, sizeof b, "k%d good kept", kind); ck(b, s.keep, 1);
        std::snprintf(b, sizeof b, "k%d good no count", kind); ck(b, s.count_increment, 0);
        s = rec(kind, 1, 1, LP_INV_SKIP_PARENT_DEFAULT);
        std::snprintf(b, sizeof b, "k%d parent-default kept", kind); ck(b, s.keep, 1);
        s = rec(kind, 1, 1, LP_INV_SKIP_PARENT_WRONG);
        std::snprintf(b, sizeof b, "k%d wrong-parent", kind);
        ck(b, s.keep, kind == LP_INV_SKIP_FOLDER ? 1 : 0);
        std::snprintf(b, sizeof b, "k%d wrong-parent count", kind);
        ck(b, s.count_increment, kind == LP_INV_SKIP_FOLDER ? 0 : 1);
    }
    ck("kept folder processes children",
       rec(LP_INV_SKIP_FOLDER,1,1,0).process_children, 1);
    ck("skipped folder no children",
       rec(LP_INV_SKIP_FOLDER,1,0,0).process_children, 0);
    ck("kept child no process flag",
       rec(LP_INV_SKIP_CHILD,1,1,1).process_children, 0);
    ck("kept item no process flag",
       rec(LP_INV_SKIP_ITEM,1,1,1).process_children, 0);
    LpInvSkipRecordStep s{};
    ck("record null out", lp_inv_skip_record(0,1,1,0,nullptr), LP_INVALID_ARGUMENT);
    ck("record bad kind", lp_inv_skip_record(3,1,1,0,&s), LP_INVALID_ARGUMENT);
    ck("record neg kind", lp_inv_skip_record(-1,1,1,0,&s), LP_INVALID_ARGUMENT);
    ck("record bad parent", lp_inv_skip_record(0,1,1,3,&s), LP_INVALID_ARGUMENT);

    /* Zero UUID record ID kept (gap); missing/non-UUID not. */
    int32_t v = -1;
    lp_inv_skip_id_accepted(1, 0, &v); ck("uuid id accepted", v, 1);
    lp_inv_skip_id_accepted(1, 1, &v); ck("zero uuid id accepted gap", v, 1);
    lp_inv_skip_id_accepted(0, 0, &v); ck("no id rejected", v, 0);
    lp_inv_skip_id_accepted(0, 1, &v); ck("no id zero flag rejected", v, 0);
    ck("id null out", lp_inv_skip_id_accepted(1,0,nullptr), LP_INVALID_ARGUMENT);

    /* categories/items orEmpty: missing/non-list = 0, no error, no skip. */
    int32_t cnt = -1, err = -1;
    ck("list present rc", lp_inv_skip_list_count(1, 5, &cnt, &err), LP_OK);
    ck("list present count", cnt, 5); ck("list present no error", err, 0);
    lp_inv_skip_list_count(0, 5, &cnt, &err);
    ck("list absent empty gap", cnt, 0); ck("list absent no error", err, 0);
    lp_inv_skip_list_count(1, 0, &cnt, &err); ck("list empty count", cnt, 0);
    lp_inv_skip_list_count(0, 0, &cnt, &err); ck("list absent zero", cnt, 0);
    ck("list negative", lp_inv_skip_list_count(1,-1,&cnt,&err), LP_INVALID_ARGUMENT);
    ck("list null count", lp_inv_skip_list_count(1,1,nullptr,&err), LP_INVALID_ARGUMENT);
    ck("list null err", lp_inv_skip_list_count(1,1,&cnt,nullptr), LP_INVALID_ARGUMENT);

    /* Duplicates: no dedupe. */
    LpInvSkipDuplicateStep d{};
    ck("dup rc", lp_inv_skip_duplicate_folder(&d), LP_OK);
    ck("dup folder items last-wins", d.items_overwritten, 1);
    ck("dup folder updates append", d.folder_updates_append, 1);
    ck("dup category last-wins", d.category_last_wins, 1);
    ck("dup item both kept", d.item_both_kept, 1);
    ck("dup not a skip", d.skipped_increment, 0);
    ck("dup null", lp_inv_skip_duplicate_folder(nullptr), LP_INVALID_ARGUMENT);

    /* Asset id missing/zero: item kept, asset null. */
    int32_t kept = -1, anull = -1;
    lp_inv_skip_asset_id(1, 0, &kept, &anull);
    ck("asset present kept", kept, 1); ck("asset present non-null", anull, 0);
    lp_inv_skip_asset_id(1, 1, &kept, &anull);
    ck("asset zero kept", kept, 1); ck("asset zero null", anull, 1);
    lp_inv_skip_asset_id(0, 0, &kept, &anull);
    ck("asset missing kept", kept, 1); ck("asset missing null", anull, 1);
    ck("asset null out", lp_inv_skip_asset_id(1,0,nullptr,&anull), LP_INVALID_ARGUMENT);

    /* Fetch outcomes. */
    LpInvSkipFetchStep f{};
    lp_inv_skip_fetch_outcome(0, 0, 0, 1, &f);
    ck("no list error", f.error, LP_INV_SKIP_FETCH_NO_FOLDER_LIST);
    ck("no list no telemetry", f.telemetry, 0);
    ck("no list nothing lands", f.good_records_land, 0);
    lp_inv_skip_fetch_outcome(0, 1, 4, 1, &f);
    ck("no list wins over skips", f.error, LP_INV_SKIP_FETCH_NO_FOLDER_LIST);
    ck("no list skips no telemetry", f.telemetry, 0);
    lp_inv_skip_fetch_outcome(1, 1, 0, 1, &f);
    ck("clean fetch ok", f.error, LP_INV_SKIP_FETCH_OK);
    ck("clean no telemetry", f.telemetry, 0);
    ck("clean lands", f.good_records_land, 1);
    ck("clean loaded", f.requested_loaded, 1);
    ck("clean items replace", f.items_replace_list, 1);
    ck("clean prune unreturned", f.prune_unreturned_children, 1);
    ck("clean no ui notice", f.ui_notice, 0);
    lp_inv_skip_fetch_outcome(1, 1, 4, 1, &f);
    ck("skips fetch still ok", f.error, LP_INV_SKIP_FETCH_OK);
    ck("skips telemetry", f.telemetry, 1);
    ck("skips good land", f.good_records_land, 1);
    ck("skips loaded", f.requested_loaded, 1);
    ck("skips prune skipped known child", f.prune_unreturned_children, 1);
    ck("skips no ui notice", f.ui_notice, 0);
    lp_inv_skip_fetch_outcome(1, 1, 4, 0, &f);
    ck("null manager silent", f.telemetry, 0);
    ck("null manager still ok", f.error, LP_INV_SKIP_FETCH_OK);
    lp_inv_skip_fetch_outcome(1, 0, 4, 1, &f);
    ck("requested missing error", f.error, LP_INV_SKIP_FETCH_REQUESTED_MISSING);
    ck("requested missing telemetry first", f.telemetry, 1);
    ck("requested missing telemetry order", f.telemetry_before_error, 1);
    ck("requested missing siblings lost", f.good_records_land, 0);
    ck("requested missing not loaded", f.requested_loaded, 0);
    ck("requested missing no replace", f.items_replace_list, 0);
    ck("requested missing no prune", f.prune_unreturned_children, 0);
    lp_inv_skip_fetch_outcome(1, 0, 0, 1, &f);
    ck("requested missing clean error", f.error, LP_INV_SKIP_FETCH_REQUESTED_MISSING);
    ck("requested missing clean no telemetry", f.telemetry, 0);
    lp_inv_skip_fetch_outcome(1, 0, 1, 0, &f);
    ck("requested own record skipped silent w/o manager", f.telemetry, 0);
    ck("fetch negative skips", lp_inv_skip_fetch_outcome(1,1,-1,1,&f), LP_INVALID_ARGUMENT);
    ck("fetch null out", lp_inv_skip_fetch_outcome(1,1,0,1,nullptr), LP_INVALID_ARGUMENT);

    /* Android test vector malformedInventoryRecordsAreSkippedNotFatal:
     * good child + no-id child; good item + no-id item +
     * wrong-parent item; plus a folder record with no id.
     * True skip count 4 (Android asserts only telemetry code). */
    int skips = 0, good_items = 0, good_children = 0;
    skips += rec(LP_INV_SKIP_FOLDER,1,1,0).count_increment;
    good_children += rec(LP_INV_SKIP_CHILD,1,1,LP_INV_SKIP_PARENT_MATCH).keep;
    skips += rec(LP_INV_SKIP_CHILD,1,0,LP_INV_SKIP_PARENT_MATCH).count_increment;
    good_items += rec(LP_INV_SKIP_ITEM,1,1,LP_INV_SKIP_PARENT_MATCH).keep;
    skips += rec(LP_INV_SKIP_ITEM,1,0,LP_INV_SKIP_PARENT_MATCH).count_increment;
    skips += rec(LP_INV_SKIP_ITEM,1,1,LP_INV_SKIP_PARENT_WRONG).count_increment;
    skips += rec(LP_INV_SKIP_FOLDER,1,0,0).count_increment;
    ck("android vector skip count 4", skips, 4);
    ck("android vector good items 1", good_items, 1);
    ck("android vector good children 1", good_children, 1);
    lp_inv_skip_fetch_outcome(1, 1, skips, 1, &f);
    ck("android vector fetch ok", f.error, LP_INV_SKIP_FETCH_OK);
    ck("android vector telemetry", f.telemetry, 1);
    ck("android vector loaded", f.requested_loaded, 1);

    /* Telemetry aggregate. */
    lp_inv_skip_telemetry(0, 1, &v); ck("telemetry zero no", v, 0);
    lp_inv_skip_telemetry(1, 1, &v); ck("telemetry one yes", v, 1);
    lp_inv_skip_telemetry(4, 1, &v); ck("telemetry four once", v, 1);
    lp_inv_skip_telemetry(4, 0, &v); ck("telemetry null manager no", v, 0);
    ck("telemetry negative", lp_inv_skip_telemetry(-1,1,&v), LP_INVALID_ARGUMENT);
    ck("telemetry null out", lp_inv_skip_telemetry(1,1,nullptr), LP_INVALID_ARGUMENT);
    char buf[160];
    ck("telemetry msg rc", lp_inv_skip_telemetry_message(4, buf, sizeof buf), LP_OK);
    cks("telemetry msg 4", buf,
        "Skipped 4 malformed inventory record(s) without a usable ID/parent");
    lp_inv_skip_telemetry_message(1, buf, sizeof buf);
    cks("telemetry msg 1", buf,
        "Skipped 1 malformed inventory record(s) without a usable ID/parent");
    ck("telemetry msg small cap", lp_inv_skip_telemetry_message(4, buf, 8), LP_INVALID_ARGUMENT);
    ck("telemetry msg null buf", lp_inv_skip_telemetry_message(4, nullptr, 8), LP_INVALID_ARGUMENT);
    ck("telemetry msg negative", lp_inv_skip_telemetry_message(-1, buf, sizeof buf), LP_INVALID_ARGUMENT);

    /* Bug title: code+category only, no message suffix. */
    ck("title rc", lp_inv_skip_bug_title("CAPS_FETCH", "caps", buf, sizeof buf), LP_OK);
    cks("title caps", buf, "[CAPS_FETCH] caps");
    lp_inv_skip_bug_title("CIRCUIT_TIMEOUT", "network", buf, sizeof buf);
    cks("title circuit", buf, "[CIRCUIT_TIMEOUT] network");
    lp_inv_skip_bug_title("", "", buf, sizeof buf);
    cks("title empty interpolates", buf, "[] ");
    ck("title null code", lp_inv_skip_bug_title(nullptr,"caps",buf,sizeof buf), LP_INVALID_ARGUMENT);
    ck("title null category", lp_inv_skip_bug_title("X",nullptr,buf,sizeof buf), LP_INVALID_ARGUMENT);
    ck("title null buf", lp_inv_skip_bug_title("X","caps",nullptr,8), LP_INVALID_ARGUMENT);
    ck("title small cap", lp_inv_skip_bug_title("CAPS_FETCH","caps",buf,8), LP_INVALID_ARGUMENT);

    const char* want[] = {
        "inventory", "INVENTORY_RECORD_SKIPPED",
        "Skipped %d malformed inventory record(s) without a usable ID/parent",
        "Inventory service returned no folder list.",
        "Inventory service did not return the requested folder.",
        "[%s] %s", "NETWORK_ERROR", "attempts=%d; details=%s"};
    for (int i = 0; i < 8; i++) {
        const char* t = nullptr; char b[64];
        std::snprintf(b, sizeof b, "string %d rc", i);
        ck(b, lp_inv_skip_string(i, &t), LP_OK);
        std::snprintf(b, sizeof b, "string %d", i); cks(b, t, want[i]);
    }
    const char* t = nullptr;
    ck("string oob", lp_inv_skip_string(8, &t), LP_INVALID_ARGUMENT);
    ck("string negative", lp_inv_skip_string(-1, &t), LP_INVALID_ARGUMENT);
    ck("string null out", lp_inv_skip_string(0, nullptr), LP_INVALID_ARGUMENT);

    std::printf("%d checks, %d failures\n", checks, failures);
    return failures ? 1 : 0;
}
