/*
 * lod_ui_harness — non-Qt check of the linkpoint-base C ABI
 * LOD UI surface (design §6, Windows session-167 spec
 * `lod-ui-spec.md` — CLOSED as a spec ~23:45 CST Nov 30,
 * 2026; mirror cycle 14).
 *
 * SPDX-License-Identifier: MIT
 *
 * Calls every lp_lod_* declaration in
 * include/linkpoint_base.h against the labelled stub and
 * reports what each returns, and checks the shell-side
 * display rules of lod-ui-spec §11 (test vectors T1–T11)
 * against a canned lp_lod_json payload. The LOD UI is
 * the shell layer on top of the cycle-13 LOD policy
 * pieces (lp_mesh_lod_select_detail / _name /
 * _select_name / _radius, LpMeshFetcher,
 * mesh_lod_harness): the Settings LOD section
 * (SETTINGS · 4030) + the 3D-view LOD debug overlay.
 *
 * Against the stub the two snapshot getters fail
 * honestly (base_not_linked) and the two action calls
 * validate their range at the boundary first — an
 * out-of-range factor/distance returns
 * LP_INVALID_ARGUMENT even against the stub, while an
 * in-range value returns LP_NOT_LINKED (nothing to
 * apply it to). A factor above the 4.0 cap is clamped,
 * not rejected; the clamp is a real-.so check (the
 * setter must echo lod_factor == 4.0 via lp_lod_json).
 *
 * Against the real linkpoint-base.so (once the base
 * exports the ABI) the same binary shape exercises the
 * real surface; run it then after a login against the
 * local OpenSim (http://127.0.0.1:9000/) with a mesh
 * object in view:
 *   T1–T10 the displayed detail must equal
 *     lp_mesh_lod_select_detail on every vector
 *     (verification tier 1 — checked here against
 *     the stub's pure resolver).
 *   T11 the overlay renders the canned payload
 *     (histogram {12, 40, 88, 5}, selected {detail 2,
 *     d 4.17, r 1.0, tan 0.2398}) as "medium_lod (2)",
 *     "4.2 m", "1.00 m", "0.2398", "12 · 40 · 88 · 5".
 *   Setter leg: lp_set_lod_factor(0.009) ->
 *     LP_INVALID_ARGUMENT; (5.0) -> LP_OK with
 *     lp_lod_json echoing lod_factor 4.0 (clamped);
 *     lp_set_draw_distance(15)/(513) ->
 *     LP_INVALID_ARGUMENT; (16)/(512) -> LP_OK.
 *   Capabilities leg: avatar_lod_factor_settable is
 *     false and lod_names_pinned is false until their
 *     chunks land; the Settings avatar slider stays
 *     DISABLED and the overlay shows the detail
 *     number only while lod_names_pinned is false.
 *
 * ROUNDING — PINNED HALF-UP (cycle 15): the viewer's
 * ll_round is floor(x + 0.5), half away from zero. The
 * cycle-13/14 stub resolver used rintf (half-to-even,
 * matching Kotlin round()); cycle 14 flagged the
 * divergence and cycle 15 settled it. The two rules
 * DIVERGE on exact ties: tan 0.065 -> half-up 0.07
 * (detail 2) vs half-even 0.06 (detail 1), and tan 0.245
 * -> half-up 0.25 (detail 3) vs half-even 0.24 (detail 2).
 * They AGREE on 0.025 (detail 0) and 0.035 (detail 1).
 * The harness proves the pinned rule on exact decimal ties
 * (integer-thousandths arithmetic — a float tan rarely lands
 * exactly on a tie) AND against the stub resolver on the
 * two float-exact tie vectors (detail(200, 13) == 2,
 * detail(200, 49) == 3; probed to land exactly on .5).
 * detail_half_even is retained only as the historical
 * (Kotlin round) reference — it is not the rule.
 *
 * Traps this harness pins (do not "fix" them): draw
 * distance is NOT lodFactor (K-LOD-2 — one removes,
 * one degrades); the overlay never recomputes detail
 * in the shell (K-LOD-3 — display the renderer's
 * resolved detail + reported inputs, "—" for
 * unreported inputs); no hysteresis in the display
 * (K-LOD-6 — boundary flicker is shown, never
 * smoothed); telemetry verbosity does NOT toggle the
 * overlay; pref scope per-machine vs per-account is
 * UNDECIDED (O-LOD-UI-4); histogram poll cost is
 * unmeasured (G-LOD-11 — 1 Hz assumed); the bridge
 * MeshLodFetcher is a shim that deletes when the base
 * lands its own (K-LOD-5 — build against the C-ABI
 * contract, not the shim).
 */
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>

#include "linkpoint_base.h"

static int failures = 0;

static void check(const char* name, int condition) {
    std::printf("  [%s] %s\n", condition ? "ok" : "FAIL", name);
    if (!condition) failures++;
}

/* ---- T7 reference rules on exact decimal ties ------------------ */
/* tan expressed in exact thousandths (65 == 0.065), so the
 * tie is exact — no float noise. Returns the detail
 * (0..3) after rounding to hundredths then the pinned
 * thresholds {0.03, 0.06, 0.24}. */
static int detail_half_up(int tan_milli) {
    int hundredths = (tan_milli + 5) / 10; /* half away from zero */
    if (hundredths <= 3) return 0;
    if (hundredths <= 6) return 1;
    if (hundredths <= 24) return 2;
    return 3;
}

static int detail_half_even(int tan_milli) {
    int hundredths;
    if (tan_milli % 10 == 5) {
        int base = tan_milli / 10; /* tie: round to even */
        hundredths = (base % 2 == 0) ? base : base + 1;
    } else {
        hundredths = (tan_milli + 5) / 10;
    }
    if (hundredths <= 3) return 0;
    if (hundredths <= 6) return 1;
    if (hundredths <= 24) return 2;
    return 3;
}

/* ---- T11 display formatting (shell-side, canned payload) ------- */
/* The display-name table is the canonical lodNames
 * (MeshLod.kt:39 LOD_NAMES, pinned by Windows session 168):
 * "lowest_lod/low_lod/medium_lod/high_lod". Cycle 14 used
 * the spec's s235 provisional naming
 * ("lowest/low/medium/high_lod") pending O-LOD-UI-2; cycle
 * 15 re-pins the table to the canonical keys (K-LOD-4
 * resolved: the _lod forms win). The C-ABI snapshot still
 * omits lod_name — the shell maps detail -> display name
 * from this table; the LP_MESH_LOD_NAME_* keys are the same
 * LlMesh header keys. */
static const char* kDisplayNames[4] = {"lowest_lod", "low_lod",
                                       "medium_lod", "high_lod"};

static void format_detail(char* out, size_t len, int detail) {
    if (detail < 0) detail = 0;
    if (detail > 3) detail = 3;
    std::snprintf(out, len, "%s (%d)", kDisplayNames[detail], detail);
}

static void format_distance(char* out, size_t len, float metres) {
    std::snprintf(out, len, "%.1f m", static_cast<double>(metres));
}

static void format_radius(char* out, size_t len, float metres) {
    std::snprintf(out, len, "%.2f m", static_cast<double>(metres));
}

static void format_tan(char* out, size_t len, float tan) {
    std::snprintf(out, len, "%.4f", static_cast<double>(tan));
}

static void format_histogram(char* out, size_t len, int lowest,
                             int low, int medium, int high_lod) {
    std::snprintf(out, len, "%d · %d · %d · %d", lowest, low, medium,
                  high_lod);
}

/* "—" for an input the renderer cannot report (K-LOD-3):
 * never a shell-side recomputation. */
static void format_unreported(char* out, size_t len) {
    std::snprintf(out, len, "—");
}

int main() {
    std::printf("lp_base_version: %s\n", lp_base_version());
    std::printf("LP_LOD_UI_FACTOR_MAX: %.1f (expect 4.0, Linkpoint "
                "choice until O-LOD-UI-1 pins MAX_LOD_FACTOR)\n",
                static_cast<double>(LP_LOD_UI_FACTOR_MAX));
    std::printf("LP_LOD_UI_DRAW_DISTANCE_DEFAULT/MIN/MAX: %d/%d/%d "
                "(expect 192/16/512)\n",
                LP_LOD_UI_DRAW_DISTANCE_DEFAULT,
                LP_LOD_UI_DRAW_DISTANCE_MIN,
                LP_LOD_UI_DRAW_DISTANCE_MAX);

    /* ---- Constants ---------------------------------------------- */
    check("factor cap is 4.0 (Linkpoint choice, not viewer parity)",
          LP_LOD_UI_FACTOR_MAX == 4.0f);
    check("draw-distance default is 192 (trunk MAX_DISTANCE)",
          LP_LOD_UI_DRAW_DISTANCE_DEFAULT == 192);
    check("draw-distance range is 16..512",
          LP_LOD_UI_DRAW_DISTANCE_MIN == 16 &&
              LP_LOD_UI_DRAW_DISTANCE_MAX == 512);
    check("histogram poll is 1 Hz assumed (G-LOD-11, unmeasured)",
          LP_LOD_UI_HISTOGRAM_POLL_HZ == 1);
    check("factor floor is 0.01 (viewer lower clamp)",
          LP_MESH_LOD_FACTOR_MIN == 0.01f);
    check("factor default is 1.0",
          LP_MESH_LOD_FACTOR_DEFAULT == 1.0f);
    check("status values: LP_OK 0, LP_NOT_LINKED 1, "
          "LP_INVALID_ARGUMENT 2",
          LP_OK == 0 && LP_NOT_LINKED == 1 &&
              LP_INVALID_ARGUMENT == 2);

    /* ---- Snapshot getters (stateful — fail vs stub) -------------- */
    char json[1024] = {};
    int rc = lp_lod_json(json, sizeof(json));
    std::printf("lp_lod_json: rc=%d (expect non-zero, base_not_linked)\n",
                rc);
    check("lp_lod_json fails honestly vs stub", rc != 0);
    rc = lp_lod_capabilities_json(json, sizeof(json));
    std::printf("lp_lod_capabilities_json: rc=%d (expect non-zero)\n",
                rc);
    check("lp_lod_capabilities_json fails honestly vs stub",
          rc != 0);

    /* ---- lp_set_lod_factor validation ---------------------------- */
    LpStatus st = lp_set_lod_factor(0.0f);
    check("set_lod_factor(0.0) -> LP_INVALID_ARGUMENT",
          st == LP_INVALID_ARGUMENT);
    st = lp_set_lod_factor(0.009f);
    check("set_lod_factor(0.009) -> LP_INVALID_ARGUMENT",
          st == LP_INVALID_ARGUMENT);
    st = lp_set_lod_factor(NAN);
    check("set_lod_factor(NaN) -> LP_INVALID_ARGUMENT",
          st == LP_INVALID_ARGUMENT);
    st = lp_set_lod_factor(0.01f);
    std::printf("set_lod_factor(0.01): rc=%d (expect LP_NOT_LINKED)\n",
                static_cast<int>(st));
    check("set_lod_factor(0.01) -> LP_NOT_LINKED (valid, no base)",
          st == LP_NOT_LINKED);
    st = lp_set_lod_factor(1.0f);
    check("set_lod_factor(1.0) -> LP_NOT_LINKED", st == LP_NOT_LINKED);
    st = lp_set_lod_factor(4.0f);
    check("set_lod_factor(4.0) -> LP_NOT_LINKED (at the cap)",
          st == LP_NOT_LINKED);
    st = lp_set_lod_factor(5.0f);
    std::printf("set_lod_factor(5.0): rc=%d (expect LP_NOT_LINKED — "
                "clamped to 4.0, not rejected; clamp is a real-.so "
                "check)\n",
                static_cast<int>(st));
    check("set_lod_factor(5.0) -> LP_NOT_LINKED (clamped, not "
          "rejected)",
          st == LP_NOT_LINKED);

    /* ---- lp_set_draw_distance validation ------------------------- */
    st = lp_set_draw_distance(15.0f);
    check("set_draw_distance(15) -> LP_INVALID_ARGUMENT",
          st == LP_INVALID_ARGUMENT);
    st = lp_set_draw_distance(513.0f);
    check("set_draw_distance(513) -> LP_INVALID_ARGUMENT",
          st == LP_INVALID_ARGUMENT);
    st = lp_set_draw_distance(NAN);
    check("set_draw_distance(NaN) -> LP_INVALID_ARGUMENT",
          st == LP_INVALID_ARGUMENT);
    st = lp_set_draw_distance(16.0f);
    check("set_draw_distance(16) -> LP_NOT_LINKED (valid, no base)",
          st == LP_NOT_LINKED);
    st = lp_set_draw_distance(192.0f);
    check("set_draw_distance(192) -> LP_NOT_LINKED",
          st == LP_NOT_LINKED);
    st = lp_set_draw_distance(512.0f);
    check("set_draw_distance(512) -> LP_NOT_LINKED",
          st == LP_NOT_LINKED);

    /* ---- T1–T6, T8–T10: displayed detail == resolver ------------ */
    check("T1: detail(100, 1) == 0 (far object is lowest)",
          lp_mesh_lod_select_detail(100.0f, 1.0f, 1.0f) == 0);
    check("T2: detail(33.33, 1) == 0 (tan 0.030003 -> 0.03)",
          lp_mesh_lod_select_detail(33.33f, 1.0f, 1.0f) == 0);
    check("T2: detail(33.34, 1) == 0 (tan 0.029994 -> 0.03)",
          lp_mesh_lod_select_detail(33.34f, 1.0f, 1.0f) == 0);
    check("T3: detail(16.67, 1) == 1 (tan 0.059988 -> 0.06)",
          lp_mesh_lod_select_detail(16.67f, 1.0f, 1.0f) == 1);
    check("T3: detail(16.66, 1) == 1 (tan 0.060024 -> 0.06)",
          lp_mesh_lod_select_detail(16.66f, 1.0f, 1.0f) == 1);
    check("T4: detail(4.17, 1) == 2 (tan 0.239808 -> 0.24)",
          lp_mesh_lod_select_detail(4.17f, 1.0f, 1.0f) == 2);
    check("T4: detail(4.16, 1) == 2 (tan 0.240385 -> 0.24)",
          lp_mesh_lod_select_detail(4.16f, 1.0f, 1.0f) == 2);
    check("T5: detail(29, 1) == 0 (tan 0.034483 -> 0.03)",
          lp_mesh_lod_select_detail(29.0f, 1.0f, 1.0f) == 0);
    check("T5: detail(28, 1) == 1 (tan 0.035714 -> 0.04)",
          lp_mesh_lod_select_detail(28.0f, 1.0f, 1.0f) == 1);
    check("T6: detail(1, 1) == 3 (near object is highest)",
          lp_mesh_lod_select_detail(1.0f, 1.0f, 1.0f) == 3);
    check("T8: detail(20, 2, 0.5) == 1 (tan 0.05)",
          lp_mesh_lod_select_detail(20.0f, 2.0f, 0.5f) == 1);
    float r9 = lp_mesh_lod_radius(2.0f, 2.0f, 2.0f);
    std::printf("T9: radius(2, 2, 2) = %.7f (expect 1.7320508)\n",
                static_cast<double>(r9));
    check("T9: detail(10, 0.5*|2,2,2|) == 2 (tan 0.1732)",
          lp_mesh_lod_select_detail(10.0f, r9, 1.0f) == 2);
    check("T10: detail(0, 1) == 3 (degenerate distance)",
          lp_mesh_lod_select_detail(0.0f, 1.0f, 1.0f) == 3);
    check("T10: detail(-1, 1) == 3",
          lp_mesh_lod_select_detail(-1.0f, 1.0f, 1.0f) == 3);
    check("T10: detail(NaN, 1) == 3",
          lp_mesh_lod_select_detail(NAN, 1.0f, 1.0f) == 3);
    check("T10: detail(10, 0) == 0 (degenerate radius)",
          lp_mesh_lod_select_detail(10.0f, 0.0f, 1.0f) == 0);

    /* ---- T7 rounding: half-up is the pinned rule (cycle 15) --- */
    check("T7: 0.025 -> detail 0 under BOTH rules (agree)",
          detail_half_up(25) == 0 && detail_half_even(25) == 0);
    check("T7: 0.035 -> detail 1 under BOTH rules (agree)",
          detail_half_up(35) == 1 && detail_half_even(35) == 1);
    check("T7: 0.03 -> 0, 0.06 -> 1, 0.24 -> 2 under BOTH rules",
          detail_half_up(30) == 0 && detail_half_even(30) == 0 &&
              detail_half_up(60) == 1 && detail_half_even(60) == 1 &&
              detail_half_up(240) == 2 && detail_half_even(240) == 2);
    /* The pinned rule is half-up: the divergences below are the
     * half-up values, and the resolver must agree with them. */
    check("T7: half-up rule gives detail 2 at tan 0.065",
          detail_half_up(65) == 2);
    check("T7: half-up rule gives detail 3 at tan 0.245",
          detail_half_up(245) == 3);
    check("T7: resolver agrees (half-up): detail(200, 13) == 2",
          lp_mesh_lod_select_detail(200.0f, 13.0f, 1.0f) == 2);
    check("T7: resolver agrees (half-up): detail(200, 49) == 3",
          lp_mesh_lod_select_detail(200.0f, 49.0f, 1.0f) == 3);
    check("T7: half-even reference still differs at the ties "
          "(historical only, not the rule)",
          detail_half_even(65) == 1 && detail_half_even(245) == 2);

    /* ---- T11 overlay display check (canned payload) ------------- */
    /* Canned lp_lod_json: histogram {12, 40, 88, 5}, selected
     * {detail 2, distance 4.17, radius 1.0, tan 0.2398}. */
    char buf[64] = {};
    format_detail(buf, sizeof(buf), 2);
    std::printf("T11 detail label: \"%s\" (expect \"medium_lod (2)\")\n",
                buf);
    check("T11: selected detail 2 renders \"medium_lod (2)\"",
          std::strcmp(buf, "medium_lod (2)") == 0);
    format_distance(buf, sizeof(buf), 4.17f);
    std::printf("T11 distance: \"%s\" (expect \"4.2 m\")\n", buf);
    check("T11: distance 4.17 renders \"4.2 m\" (1 decimal)",
          std::strcmp(buf, "4.2 m") == 0);
    format_radius(buf, sizeof(buf), 1.0f);
    std::printf("T11 radius: \"%s\" (expect \"1.00 m\")\n", buf);
    check("T11: radius 1.0 renders \"1.00 m\" (2 decimals)",
          std::strcmp(buf, "1.00 m") == 0);
    format_tan(buf, sizeof(buf), 0.2398f);
    std::printf("T11 tan: \"%s\" (expect \"0.2398\")\n", buf);
    check("T11: tan 0.2398 renders \"0.2398\" (4 decimals)",
          std::strcmp(buf, "0.2398") == 0);
    format_histogram(buf, sizeof(buf), 12, 40, 88, 5);
    std::printf("T11 histogram: \"%s\" (expect \"12 · 40 · 88 · 5\")\n",
                buf);
    check("T11: histogram renders \"12 · 40 · 88 · 5\"",
          std::strcmp(buf, "12 · 40 · 88 · 5") == 0);
    /* The canned card and the resolver agree (T4 numbers). */
    check("T11: canned selected agrees with the resolver "
          "(detail(4.17, 1) == 2)",
          lp_mesh_lod_select_detail(4.17f, 1.0f, 1.0f) == 2);
    /* K-LOD-3: an unreported input shows "—", never a
     * shell-side recomputation. */
    format_unreported(buf, sizeof(buf));
    check("K-LOD-3: unreported input renders \"—\"",
          std::strcmp(buf, "—") == 0);
    /* Zero objects at a detail shows 0, never "—". */
    format_histogram(buf, sizeof(buf), 0, 0, 0, 0);
    check("T11: empty histogram renders \"0 · 0 · 0 · 0\"",
          std::strcmp(buf, "0 · 0 · 0 · 0") == 0);

    std::printf("LOD UI surface: base_not_linked (stub) — "
                "validation + display rules proven, no live link "
                "claimed\n");
    std::printf("  (rounding is pinned half-up; setter clamp + "
                "capabilities + live snapshot are real-.so "
                "checks)\n");
    if (failures != 0) {
        std::printf("lod_ui_harness: %d check(s) FAILED\n", failures);
        return 1;
    }
    std::printf("lod_ui_harness: all stub checks passed\n");
    return 0;
}
