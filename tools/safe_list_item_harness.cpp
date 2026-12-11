/*
 * safe_list_item_harness — non-Qt check of mirror
 * cycle-428 sub-chunk C (Android e2584fd5 #55: remaining
 * raw Material3 ListItem rows migrated to SafeListItem,
 * source-scan ban widened to any raw ListItem/import).
 * Pure resolvers computed FOR REAL by the stub; no
 * Qt/session/socket verb (D-C428-1). Linux translation:
 * future Qt 6 delegate in logical px, mouse+keyboard.
 */
#include <cstdio>
#include <cstring>
#include <string>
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
static LpSafeListInput in360() {
    LpSafeListInput in{};
    in.min_width = 360; in.max_width = 360;
    in.min_height = 0; in.max_height = LP_SAFE_LIST_INFINITY;
    in.has_leading = 1; in.leading_w = 12; in.leading_h = 12;
    in.has_content = 1; in.content_w = 220; in.content_h = 40;
    in.has_trailing = 1; in.trailing_w = 368; in.trailing_h = 48;
    return in;
}
int main() {
    LpSafeListParams p{};
    ck("defaults st", lp_safe_list_default_params(&p), LP_OK);
    ck("default h pad 16", p.h_pad_px, 16);
    ck("default v pad 10", p.v_pad_px, 10);
    ck("default spacing 12", p.spacing_px, 12);
    ck("default min height 56", p.min_height_px, 56);
    ck("defaults null", lp_safe_list_default_params(nullptr),
       LP_INVALID_ARGUMENT);
    cks("slot leading", lp_safe_list_slot_name(0), "safe_list_leading");
    cks("slot content", lp_safe_list_slot_name(1), "safe_list_content");
    cks("slot trailing", lp_safe_list_slot_name(2), "safe_list_trailing");
    ck("slot bad null", lp_safe_list_slot_name(3) == nullptr, 1);
    ck("migrated total 26", LP_SAFE_LIST_MIGRATED_ROWS_TOTAL, 26);

    /* Android vector: normal 400 width budget allocation */
    LpSafeListInput in{};
    in.min_width = 400; in.max_width = 400;
    in.min_height = 0; in.max_height = LP_SAFE_LIST_INFINITY;
    in.has_leading = 1; in.leading_w = 24; in.leading_h = 24;
    in.has_content = 1; in.content_w = 500; in.content_h = 32;
    in.has_trailing = 1; in.trailing_w = 80; in.trailing_h = 40;
    LpSafeListResult r{};
    ck("normal st", lp_safe_list_measure(&p, &in, &r), LP_OK);
    ck("normal available 368", r.available_width, 368);
    ck("normal leading budget", r.leading_budget, 368);
    ck("normal trailing budget 332", r.trailing_budget, 332);
    ck("normal content budget 240", r.content_budget, 240);
    ck("normal content clamped 240", r.content_measured_w, 240);
    ck("normal layout width 400", r.layout_width, 400);
    ck("normal layout height 60", r.layout_height, 60);
    ck("normal leading x 16", r.leading_x, 16);
    ck("normal content x 52", r.content_x, 52);
    ck("normal trailing x 304", r.trailing_x, 400 - 16 - 80);
    ck("normal leading y centred", r.leading_y, 18);
    ck("normal content y centred", r.content_y, 14);
    ck("normal trailing y centred", r.trailing_y, 10);
    ck("normal intrinsic 400", r.intrinsic_width, 400);

    /* Android #46 vector: 360, trailing overflows, font scales */
    const float scales[4] = {1.0f, 1.5f, 2.0f, 2.5f};
    for (int i = 0; i < 4; i++) {
        LpSafeListInput a = in360();
        a.content_h = (int)(40 * scales[i]);
        a.trailing_w = (int)(368 * scales[i]);
        ck("overflow st", lp_safe_list_measure(&p, &a, &r), LP_OK);
        ck("overflow layout 360", r.layout_width, 360);
        ck("overflow height >= 56", r.layout_height >= 56, 1);
        ck("overflow content budget clamps 0", r.content_budget, 0);
        ck("overflow content measured 0", r.content_measured_w, 0);
        ck("overflow budgets non-negative",
           r.leading_budget >= 0 && r.trailing_budget >= 0, 1);
        ck("overflow trailing clamped to budget",
           r.trailing_measured_w, r.trailing_budget);
    }

    /* Android narrow-width sweep: densities x widths */
    const int widths[10] = {0, 8, 16, 32, 48, 120, 200, 240, 320, 411};
    const float dens[3] = {1.0f, 2.625f, 3.0f};
    for (int d = 0; d < 3; d++) {
        LpSafeListParams dp;
        dp.h_pad_px = (int)(16 * dens[d] + 0.5f);
        dp.v_pad_px = (int)(10 * dens[d] + 0.5f);
        dp.spacing_px = (int)(12 * dens[d] + 0.5f);
        dp.min_height_px = (int)(56 * dens[d] + 0.5f);
        for (int w = 0; w < 10; w++) {
            LpSafeListInput a{};
            a.min_width = 0; a.max_width = widths[w];
            a.min_height = 0; a.max_height = LP_SAFE_LIST_INFINITY;
            a.has_leading = 1;
            a.leading_w = (int)(24 * dens[d]);
            a.leading_h = (int)(24 * dens[d]);
            a.has_content = 1;
            a.content_w = (int)(180 * dens[d]);
            a.content_h = (int)(44 * dens[d]);
            a.has_trailing = 1;
            a.trailing_w = (int)(200 * dens[d]);
            a.trailing_h = (int)(48 * dens[d]);
            const LpStatus st = lp_safe_list_measure(&dp, &a, &r);
            ck("narrow st+width+invariants",
               st == LP_OK && r.layout_width == widths[w] &&
               r.layout_height >= 0 && r.leading_budget >= 0 &&
               r.trailing_budget >= 0 && r.content_budget >= 0 &&
               r.leading_x >= 0 && r.content_x >= 0 &&
               r.trailing_x >= 0 && r.leading_y >= 0 &&
               r.content_y >= 0 && r.trailing_y >= 0, 1);
        }
    }

    /* Android unbounded + tight height */
    in.min_width = 0; in.max_width = LP_SAFE_LIST_INFINITY;
    in.content_w = 140; in.content_h = 36;
    in.trailing_w = 80; in.trailing_h = 48;
    ck("unbounded st", lp_safe_list_measure(&p, &in, &r), LP_OK);
    ck("unbounded width 300", r.layout_width, 300);
    ck("unbounded height 68", r.layout_height, 68);
    ck("unbounded budgets infinity",
       r.content_budget == LP_SAFE_LIST_INFINITY &&
       r.available_width == LP_SAFE_LIST_INFINITY, 1);
    in.min_width = 360; in.max_width = 360;
    in.min_height = 40; in.max_height = 40;
    ck("tight st", lp_safe_list_measure(&p, &in, &r), LP_OK);
    ck("tight width 360", r.layout_width, 360);
    ck("tight height 40", r.layout_height, 40);
    ck("tight child max height 20", r.child_max_height, 20);
    ck("tight trailing h clamped 20", r.trailing_measured_h, 20);

    /* Absent slots occupy 0, no spacing charged */
    in = in360();
    in.min_width = 0; in.max_width = 400;
    in.has_leading = 0; in.has_trailing = 0;
    in.content_w = 500; in.content_h = 32;
    lp_safe_list_measure(&p, &in, &r);
    ck("content-only budget 368", r.content_budget, 368);
    ck("content-only x is h pad", r.content_x, 16);
    ck("absent leading x -1", r.leading_x, -1);
    ck("absent trailing x -1", r.trailing_x, -1);
    ck("absent measured 0",
       r.leading_measured_w + r.trailing_measured_w, 0);
    in.has_content = 0;
    lp_safe_list_measure(&p, &in, &r);
    ck("empty intrinsic is pads", r.intrinsic_width, 32);
    ck("empty height is min 56", r.layout_height, 56);
    ck("empty content x -1", r.content_x, -1);

    /* Negative params coerce to 0; invalid inputs refused */
    LpSafeListParams neg{-5, -1, -2, -9};
    in = in360();
    ck("negative params st", lp_safe_list_measure(&neg, &in, &r), LP_OK);
    ck("negative params avail full", r.available_width, 360);
    in.min_width = 500;
    ck("min>max invalid", lp_safe_list_measure(&p, &in, &r),
       LP_INVALID_ARGUMENT);
    in = in360(); in.content_w = -1;
    ck("negative desired invalid", lp_safe_list_measure(&p, &in, &r),
       LP_INVALID_ARGUMENT);
    ck("null params invalid", lp_safe_list_measure(nullptr, &in, &r),
       LP_INVALID_ARGUMENT);
    ck("null out invalid", lp_safe_list_measure(&p, &in, nullptr),
       LP_INVALID_ARGUMENT);

    /* bottomContent plan */
    LpSafeListBottomPlan b{};
    ck("bottom st", lp_safe_list_bottom_plan(1, 400, &b), LP_OK);
    ck("bottom present", b.present, 1);
    ck("bottom full width", b.width, 400);
    ck("bottom headline full width", b.headline_full_width, 1);
    ck("bottom scrollable actions", b.scrollable_action_row, 1);
    lp_safe_list_bottom_plan(0, 400, &b);
    ck("no bottom absent", b.present + b.width, 0);
    ck("bottom negative invalid",
       lp_safe_list_bottom_plan(1, -1, &b), LP_INVALID_ARGUMENT);

    /* Source-scan ban classifier (exact Android rule) */
    LpSafeListScan s{};
    ck("scan st", lp_safe_list_scan_source(
        "SafeListItem(headlineContent = {})\n", &s), LP_OK);
    ck("safe call counted", s.safe_list_item_calls, 1);
    ck("safe is not raw", s.raw_list_item_calls, 0);
    ck("safe no violations", s.violations, 0);
    lp_safe_list_scan_source("ListItem(headlineContent = {})\n", &s);
    ck("raw counted", s.raw_list_item_calls, 1);
    ck("raw violation", s.violations, 1);
    ck("raw first line 1", s.first_raw_line, 1);
    lp_safe_list_scan_source(
        "import androidx.compose.material3.ListItem\n"
        "SafeListItem (headlineContent = {})\n"
        "  ListItem  (headlineContent = {})\n"
        "xListItem(headlineContent = {})\n"
        "_ListItem(headlineContent = {})\n", &s);
    ck("scan import flagged", s.material3_list_item_import, 1);
    ck("scan safe with space counted", s.safe_list_item_calls, 1);
    ck("scan only bare raw counts", s.raw_list_item_calls, 1);
    ck("scan violations raw+import", s.violations, 2);
    ck("scan first raw line 3", s.first_raw_line, 3);
    lp_safe_list_scan_source(
        "ListItemDefaults.colors(containerColor = Color.Transparent)\n"
        "val x = ListItem\n", &s);
    ck("defaults/no-paren not raw", s.raw_list_item_calls, 0);
    lp_safe_list_scan_source("", &s);
    ck("empty source clean", s.violations, 0);
    ck("scan null invalid", lp_safe_list_scan_source(nullptr, &s),
       LP_INVALID_ARGUMENT);

    /* Linux analogue: no raw row call in Qt src/ yet */
    const char* srcs[3] = {"src/LoginDialog.cpp",
                           "src/SessionController.cpp", "src/main.cpp"};
    for (int i = 0; i < 3; i++) {
        std::FILE* f = std::fopen(srcs[i], "rb");
        ck("linux src readable from repo root", f != nullptr, 1);
        if (!f) continue;
        std::string body;
        char buf[4096]; std::size_t n;
        while ((n = std::fread(buf, 1, sizeof buf, f)) > 0)
            body.append(buf, n);
        std::fclose(f);
        lp_safe_list_scan_source(body.c_str(), &s);
        ck("linux src no raw ListItem ban hit", s.violations, 0);
    }

    /* Migration surfaces (26 rows) */
    LpSafeListMigrationPlan m{};
    int total = 0;
    ck("info st", lp_safe_list_migration_plan(
        LP_SAFE_LIST_SURFACE_INFO, &m), LP_OK);
    ck("info 22 rows", m.rows_migrated, 22); total += m.rows_migrated;
    ck("info import already present", m.import_action, 0);
    lp_safe_list_migration_plan(LP_SAFE_LIST_SURFACE_OUTFITS, &m);
    ck("outfits 2 rows", m.rows_migrated, 2); total += m.rows_migrated;
    ck("outfits import replaced", m.import_action, 1);
    lp_safe_list_migration_plan(LP_SAFE_LIST_SURFACE_ROOT, &m);
    ck("root 1 row", m.rows_migrated, 1); total += m.rows_migrated;
    ck("root import added", m.import_action, 2);
    ck("root dropped transparent colors",
       m.dropped_transparent_colors_arg, 1);
    ck("safe default transparent",
       m.safe_default_container_transparent, 1);
    lp_safe_list_migration_plan(LP_SAFE_LIST_SURFACE_WORLD_AO, &m);
    ck("world ao 1 row", m.rows_migrated, 1); total += m.rows_migrated;
    ck("world ao import replaced", m.import_action, 1);
    ck("migration total 26", total, LP_SAFE_LIST_MIGRATED_ROWS_TOTAL);
    ck("bad surface invalid", lp_safe_list_migration_plan(9, &m),
       LP_INVALID_ARGUMENT);
    ck("migration null invalid",
       lp_safe_list_migration_plan(0, nullptr), LP_INVALID_ARGUMENT);

    std::printf("safe_list_item_harness: %d checks, %d failures\n",
                checks, failures);
    return failures ? 1 : 0;
}
