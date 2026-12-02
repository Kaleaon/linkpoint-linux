/*
 * u51_area_search_harness — non-Qt check of the linkpoint-base C ABI
 * Area Search + permanent derender contract (U-51, mirror cycle 50;
 * design §14, CORE LANDED in linkpoint-base remote main cdd5a778).
 *
 * SPDX-License-Identifier: MIT
 *
 * The contract (include/linkpoint_base.h, "Area Search + permanent
 * derender" section): ObjectProperties (the ObjectPropertiesFamily
 * reply, field for field — NO creator field), AreaQuery with the
 * defaults rootOnly = true / includeAvatars = includeAttachments =
 * false, the structural-candidates-first search (a no-property-
 * filter search fetches NOTHING for the region), the TWO hiding
 * mechanisms (session-only temporary derender keyed by OBJECT
 * instance UUID + the permanent Asset Blacklist keyed by ASSET
 * UUID, `# linkpoint-asset-blacklist v1`, one asset UUID per line,
 * sorted), isHidden as the Pass-1 draw-loop predicate, the 15 s
 * properties timeout and the 762 in-flight cap, and the twelve
 * counted session verbs (PROPOSED-ONLY — the C-ABI claim freezes
 * the count): lp_properties_request, lp_area_search, lp_derender /
 * lp_underender / lp_is_derendered, lp_blacklist_asset /
 * lp_unblacklist_asset / lp_is_blacklisted / lp_is_hidden,
 * lp_blacklist_load / lp_blacklist_text / lp_blacklist_list
 * (+12 -> 234 standalone / 244 standing order).
 *
 * Pure helpers are computed for real by the stub (query defaults,
 * the blacklist line format round-trip: serialize sorts, deserialize
 * is tolerant); the twelve session verbs fail honestly
 * (LP_NOT_LINKED; the getters echo the defined empty form, never a
 * live value). No live leg is claimed — the base has NO exported C
 * ABI yet (no @CName exports, no `.so`), there is no Qt 6 on this
 * VM, and the header remains a documented target contract the
 * base-side export must satisfy. The live legs (property fetch
 * against the local OpenSim, search with/without property filters,
 * derender + blacklist round-trip, file persistence) wait on the
 * `.so` link + a live session.
 *
 * Traps this harness pins (do not "fix" them): derender takes an
 * OBJECT uuid and blacklist takes an ASSET uuid — never swap the
 * keys; avatars are NOT searchable (the sim sends no
 * ObjectPropertiesFamily for them); a no-property-filter search
 * fetches nothing and its hits carry has_properties = 0; unknown
 * distance drops a hit ONLY when a distance bound is set; the
 * blacklist file carries NO names/types/dates; a foreign header
 * (a Firestorm file dropped in by mistake) deserializes to an
 * EMPTY set, never an error; properties come from
 * RequestObjectPropertiesFamily, NOT Firestorm's ObjectSelect.
 *
 * NOTE on the check count: this harness counts checks live (the
 * `checks` counter, printed at the end) instead of a hardcoded
 * literal — the hardcoded-literal form miscounted twice in prior
 * cycles, and a live counter cannot drift from the checks
 * actually run.
 */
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

int main() {
    LpAreaQuery query{};
    LpObjectProperties props[4]{};
    LpAreaHit hits[4]{};
    char ids[4][64]{};
    char text[1024];
    char small[8];
    int32_t count = -1;
    int32_t written = -1;
    int rc = 0;
    LpStatus st = LP_OK;

    /* Two well-formed UUIDs: one object instance, one asset. */
    const char* object_id = "11111111-2222-3333-4444-555555555555";
    const char* asset_a = "aaaaaaaa-bbbb-cccc-dddd-eeeeeeeeeeee";
    const char* asset_b = "00000000-1111-2222-3333-444444444444";
    const char* asset_c = "ffffffff-0000-1111-2222-333333333333";
    const char* const assets3[3] = { asset_c, asset_a, asset_b };
    const char* const objects1[1] = { object_id };
    const char* const candidates2[2] = { asset_a, asset_b };

    std::printf("u51 area search + derender harness (cycle 50)\n");

    /* --- Pinned constants (ViewerSession.kt:84,91) --- */
    check("properties timeout is 15 s",
          LP_PROPERTIES_TIMEOUT_MS == 15000);
    check("max properties in flight is 762",
          LP_MAX_PROPERTIES_IN_FLIGHT == 762);
    check("blacklist header is the v1 line",
          std::strcmp(LP_AREA_SEARCH_BLACKLIST_HEADER,
                      "# linkpoint-asset-blacklist v1") == 0);

    /* --- Query defaults (AreaSearch.kt AreaQuery) --- */
    check("query defaults returns 0",
          lp_area_query_defaults(&query) == 0);
    check("query default root_only is 1",
          query.root_only == 1);
    check("query default include_avatars is 0",
          query.include_avatars == 0);
    check("query default include_attachments is 0",
          query.include_attachments == 0);
    check("query default has no min distance bound",
          query.has_min_distance == 0);
    check("query default has no max distance bound",
          query.has_max_distance == 0);
    check("query default name is empty (no filter)",
          query.name[0] == '\0');
    check("query default owner_id is empty (any owner)",
          query.owner_id[0] == '\0');
    check("query defaults NULL out returns -1",
          lp_area_query_defaults(nullptr) == -1);

    /* --- Blacklist serialize (AssetBlacklist.serialize) --- */
    std::memset(text, 0, sizeof(text));
    check("serialize NULL ids returns -1",
          lp_blacklist_serialize(nullptr, 0, text, sizeof(text)) ==
              -1);
    check("serialize NULL out returns -1",
          lp_blacklist_serialize(assets3, 3, nullptr, sizeof(text)) ==
              -1);
    check("serialize negative count returns -1",
          lp_blacklist_serialize(assets3, -1, text, sizeof(text)) ==
              -1);
    check("serialize three ids returns 0",
          lp_blacklist_serialize(assets3, 3, text, sizeof(text)) ==
              0);
    check("serialize sorts the ids (b < a < c)",
          std::strcmp(text,
                      "# linkpoint-asset-blacklist v1\n"
                      "00000000-1111-2222-3333-444444444444\n"
                      "aaaaaaaa-bbbb-cccc-dddd-eeeeeeeeeeee\n"
                      "ffffffff-0000-1111-2222-333333333333\n") == 0);
    std::memset(small, 'X', sizeof(small));
    check("serialize too-small buffer returns -2",
          lp_blacklist_serialize(assets3, 3, small, sizeof(small)) ==
              -2);
    check("serialize too-small buffer writes nothing",
          small[0] == 'X');
    check("serialize empty list writes header only",
          lp_blacklist_serialize(assets3, 0, text, sizeof(text)) ==
                  0 &&
              std::strcmp(text, "# linkpoint-asset-blacklist v1\n") ==
                  0);
    const char* const with_empty[1] = { "" };
    check("serialize empty id returns -1",
          lp_blacklist_serialize(with_empty, 1, text,
                                 sizeof(text)) == -1);

    /* --- Blacklist deserialize (AssetBlacklist.deserialize) --- */
    check("deserialize NULL text returns -1",
          lp_blacklist_deserialize(nullptr, ids, 4, &count) == -1);
    check("deserialize NULL out returns -1",
          lp_blacklist_deserialize(text, nullptr, 4, &count) == -1);
    check("deserialize NULL count returns -1",
          lp_blacklist_deserialize(text, ids, 4, nullptr) == -1);
    check("deserialize negative capacity returns -1",
          lp_blacklist_deserialize(text, ids, -1, &count) == -1);
    count = -1;
    check("deserialize empty text is 0 with count 0",
          lp_blacklist_deserialize("", ids, 4, &count) == 0 &&
              count == 0);
    /* Round-trip: the sorted serialize output parses back whole. */
    check("serialize for round-trip returns 0",
          lp_blacklist_serialize(assets3, 3, text, sizeof(text)) ==
              0);
    count = -1;
    check("deserialize round-trip returns 0 with count 3",
          lp_blacklist_deserialize(text, ids, 4, &count) == 0 &&
              count == 3);
    check("round-trip first id is the sorted first",
          std::strcmp(ids[0], asset_b) == 0);
    check("round-trip second id is the sorted second",
          std::strcmp(ids[1], asset_a) == 0);
    check("round-trip third id is the sorted third",
          std::strcmp(ids[2], asset_c) == 0);
    /* Tolerant: blanks, comments, malformed lines skipped. */
    count = -1;
    rc = lp_blacklist_deserialize(
        "# linkpoint-asset-blacklist v1\n"
        "\n"
        "  # a comment with leading spaces\n"
        "not-a-uuid\n"
        "aaaaaaaa-bbbb-cccc-dddd-eeeeeeeeeeee\n"
        "   \n"
        "ffffffff-0000-1111-2222-333333333333",
        ids, 4, &count);
    check("deserialize tolerant text returns 0 with count 2",
          rc == 0 && count == 2);
    check("tolerant first id is the asset",
          std::strcmp(ids[0], asset_a) == 0);
    check("tolerant second id is the last line, no newline",
          std::strcmp(ids[1], asset_c) == 0);
    /* A foreign header (Firestorm file) yields an empty set. */
    count = -1;
    check("deserialize foreign file is 0 with count 0",
          lp_blacklist_deserialize(
              "<?xml version=\"1.0\"?>\n<llsd><array><string>"
              "aaaaaaaa-bbbb-cccc-dddd-eeeeeeeeeeee</string>"
              "</array></llsd>\n",
              ids, 4, &count) == 0 &&
              count == 0);
    /* Capacity too small: -2, total count reported, first kept. */
    count = -1;
    check("deserialize over capacity returns -2",
          lp_blacklist_deserialize(text, ids, 1, &count) == -2);
    check("deserialize over capacity reports total 3",
          count == 3);
    check("deserialize over capacity keeps the first id",
          std::strcmp(ids[0], asset_b) == 0);
    /* Duplicates are kept as written (the core's set dedupes). */
    count = -1;
    check("deserialize duplicate ids are kept (count 2)",
          lp_blacklist_deserialize(
              "aaaaaaaa-bbbb-cccc-dddd-eeeeeeeeeeee\n"
              "aaaaaaaa-bbbb-cccc-dddd-eeeeeeeeeeee\n",
              ids, 4, &count) == 0 &&
              count == 2);

    /* --- Session verbs vs the stub: all fail honestly --- */
    check("properties_request NULL ids is invalid",
          lp_properties_request(nullptr, 1, 0, props, 4, &count) ==
              LP_INVALID_ARGUMENT);
    check("properties_request NULL out is invalid",
          lp_properties_request(objects1, 1, 0, nullptr, 4,
                                &count) == LP_INVALID_ARGUMENT);
    check("properties_request NULL count is invalid",
          lp_properties_request(objects1, 1, 0, props, 4,
                                nullptr) == LP_INVALID_ARGUMENT);
    check("properties_request negative count is invalid",
          lp_properties_request(objects1, -1, 0, props, 4,
                                &count) == LP_INVALID_ARGUMENT);
    count = -1;
    check("properties_request vs stub is NOT_LINKED, count 0",
          lp_properties_request(objects1, 1, 0, props, 4,
                                &count) == LP_NOT_LINKED &&
              count == 0);

    check("area_search NULL query is invalid",
          lp_area_search(nullptr, hits, 4, &count) ==
              LP_INVALID_ARGUMENT);
    check("area_search NULL out is invalid",
          lp_area_search(&query, nullptr, 4, &count) ==
              LP_INVALID_ARGUMENT);
    check("area_search NULL count is invalid",
          lp_area_search(&query, hits, 4, nullptr) ==
              LP_INVALID_ARGUMENT);
    count = -1;
    check("area_search vs stub is NOT_LINKED, count 0",
          lp_area_search(&query, hits, 4, &count) ==
                  LP_NOT_LINKED &&
              count == 0);

    check("derender NULL id is invalid",
          lp_derender(nullptr) == LP_INVALID_ARGUMENT);
    check("derender empty id is invalid",
          lp_derender("") == LP_INVALID_ARGUMENT);
    check("derender vs stub is NOT_LINKED",
          lp_derender(object_id) == LP_NOT_LINKED);
    check("underender NULL id is invalid",
          lp_underender(nullptr) == LP_INVALID_ARGUMENT);
    check("underender empty id is invalid",
          lp_underender("") == LP_INVALID_ARGUMENT);
    check("underender vs stub is NOT_LINKED",
          lp_underender(object_id) == LP_NOT_LINKED);
    check("is_derendered NULL id is -1",
          lp_is_derendered(nullptr) == -1);
    check("is_derendered vs stub is -1 (unknown)",
          lp_is_derendered(object_id) == -1);

    check("blacklist_asset NULL id is invalid",
          lp_blacklist_asset(nullptr) == LP_INVALID_ARGUMENT);
    check("blacklist_asset empty id is invalid",
          lp_blacklist_asset("") == LP_INVALID_ARGUMENT);
    check("blacklist_asset vs stub is NOT_LINKED",
          lp_blacklist_asset(asset_a) == LP_NOT_LINKED);
    check("unblacklist_asset NULL id is invalid",
          lp_unblacklist_asset(nullptr) == LP_INVALID_ARGUMENT);
    check("unblacklist_asset empty id is invalid",
          lp_unblacklist_asset("") == LP_INVALID_ARGUMENT);
    check("unblacklist_asset vs stub is NOT_LINKED",
          lp_unblacklist_asset(asset_a) == LP_NOT_LINKED);
    check("is_blacklisted NULL id is -1",
          lp_is_blacklisted(nullptr) == -1);
    check("is_blacklisted vs stub is -1 (unknown)",
          lp_is_blacklisted(asset_a) == -1);

    check("is_hidden NULL object is -1",
          lp_is_hidden(nullptr, candidates2, 2) == -1);
    check("is_hidden empty object is -1",
          lp_is_hidden("", candidates2, 2) == -1);
    check("is_hidden NULL list with count is -1",
          lp_is_hidden(object_id, nullptr, 2) == -1);
    check("is_hidden negative count is -1",
          lp_is_hidden(object_id, candidates2, -1) == -1);
    check("is_hidden vs stub is -1 (unknown)",
          lp_is_hidden(object_id, candidates2, 2) == -1);
    check("is_hidden no candidates vs stub is -1 (unknown)",
          lp_is_hidden(object_id, nullptr, 0) == -1);

    check("blacklist_load NULL text is invalid",
          lp_blacklist_load(nullptr) == LP_INVALID_ARGUMENT);
    check("blacklist_load vs stub is NOT_LINKED",
          lp_blacklist_load("# linkpoint-asset-blacklist v1\n") ==
              LP_NOT_LINKED);
    check("blacklist_text NULL out is invalid",
          lp_blacklist_text(nullptr, sizeof(text)) ==
              LP_INVALID_ARGUMENT);
    check("blacklist_text zero length is invalid",
          lp_blacklist_text(text, 0) == LP_INVALID_ARGUMENT);
    std::memset(text, 0, sizeof(text));
    st = lp_blacklist_text(text, sizeof(text));
    check("blacklist_text vs stub is NOT_LINKED",
          st == LP_NOT_LINKED);
    check("blacklist_text echoes the empty form (header only)",
          std::strcmp(text, "# linkpoint-asset-blacklist v1\n") ==
              0);
    std::memset(small, 'X', sizeof(small));
    check("blacklist_text too-small buffer is invalid",
          lp_blacklist_text(small, sizeof(small)) ==
              LP_INVALID_ARGUMENT);
    check("blacklist_text too-small buffer writes nothing",
          small[0] == 'X');

    check("blacklist_list NULL out is invalid",
          lp_blacklist_list(nullptr, 4, &count) ==
              LP_INVALID_ARGUMENT);
    check("blacklist_list NULL count is invalid",
          lp_blacklist_list(ids, 4, nullptr) ==
              LP_INVALID_ARGUMENT);
    check("blacklist_list negative capacity is invalid",
          lp_blacklist_list(ids, -1, &count) ==
              LP_INVALID_ARGUMENT);
    count = -1;
    check("blacklist_list vs stub is NOT_LINKED, count 0",
          lp_blacklist_list(ids, 4, &count) == LP_NOT_LINKED &&
              count == 0);

    /* --- The struct shapes the shell consumes --- */
    check("LpObjectProperties carries the reply fields",
          sizeof(LpObjectProperties) > 0 &&
              sizeof(((LpObjectProperties*)nullptr)->name) == 256 &&
              sizeof(((LpObjectProperties*)nullptr)->description) ==
                  512);
    check("LpAreaHit carries distance + properties flags",
          sizeof(LpAreaHit) > 0 &&
              sizeof(((LpAreaHit*)nullptr)->object_id) == 64);
    (void)written;

    std::printf("u51 area search: %d checks, %d failures\n", checks,
                failures);
    return failures == 0 ? 0 : 1;
}
