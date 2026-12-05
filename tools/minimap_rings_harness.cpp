/*
 * minimap_rings_harness — non-Qt check of the linkpoint-base C ABI
 * minimap range-rings + camera-wedge contract (be19cf5b slice 4,
 * mirror cycle 141; linkpoint-pc remote main be19cf5b, local twin
 * c257520, tree ac5a4e02; Minimap.kt +83 lines + SelfTest.kt
 * runPass2Checks V-P2 minimap vectors).
 *
 * SPDX-License-Identifier: MIT
 *
 * ONLY slice 4 of the 13-file be19cf5b bundle: the three
 * chat-range rings (Whisper 10 m / Chat 20 m / Shout 100 m), the
 * ring radius at a zoom span, the visible-rings filter, the
 * camera bearing from the orbit camera's yaw (-yaw, 0 = north),
 * the bearing point on the north-up canvas, and the camera FOV
 * wedge (centre + two edge points at +/-30 deg). O7-a slice 1
 * (cycle 138), chat modernisation (cycle 139) and inventory
 * favourites (cycle 140) are NOT re-tested here; adaptive
 * quality (slice 5), font scaling (slice 6) and the O4 panels
 * (slice 7) are NOT in this harness.
 *
 * All six symbols are pure helpers computed for real by the
 * stub — no session verb exists in this section, so nothing
 * here reports base_not_linked. No live leg is claimed: the
 * base has NO exported C ABI yet (no @CName exports, no `.so`),
 * there is no Qt 6 on this VM, and the header remains a
 * documented target contract the base-side export must satisfy.
 * The live legs (L-MM-R1–L-MM-R4 in
 * docs/MINIMAP-RINGS-PARAMETERS.md) wait on the `.so` link +
 * a live session on the local OpenSim.
 *
 * Traps this harness pins (do not "fix" them): a ring larger
 * than the span is NOT drawn, never clipped into a lie
 * (radius <= canvas/2 is the draw test); the shout ring is
 * 100.0 m (K-MM-R1, RESOLVED cycle 146: Firestorm draws it
 * at LFSimFeatureHandler::shoutRange(), default 100 —
 * llnetmap.cpp:893 + lfsimfeaturehandler.cpp:39; the 96.0 m
 * as-shipped value was wrong and is corrected here, never
 * silently); the wedge comes
 * from the orbit camera's yaw, never from a guessed heading
 * — ROTATE stays M3-gated and there is no heading symbol;
 * the wedge radius is 0.55 x centre and the half-angle is
 * 30 deg (PC defaults, pinned, not knobs); the RINGS toggle
 * defaults ON and is shell-side state (no C-ABI symbol);
 * with no 3D view the yaw provider is NULL and no wedge is
 * drawn, never invented; a yaw of exactly +/-2PI lands at
 * 359.99999... deg (float residue — the input float is not
 * exactly 2PI), which is north within tolerance, so the
 * wrap check accepts 0 or 360.
 *
 * NOTE on the check count: this harness counts checks live
 * (the `checks` counter, printed at the end) instead of a
 * hardcoded literal — the hardcoded-literal form miscounted
 * twice in prior cycles, and a live counter cannot drift from
 * the checks actually run.
 */
#include <cmath>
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

static int deq(double a, double b, double eps) {
    double d = a - b;
    if (d < 0.0) d = -d;
    return d < eps ? 1 : 0;
}

int main() {
    LpMinimapRangeRing ring{};
    LpMinimapRangeRing rings[LP_MINIMAP_RING_COUNT];
    double xs[3];
    double ys[3];
    double px = 0.0, py = 0.0;
    int rc = 0;

    std::printf("minimap range rings + camera wedge (be19cf5b slice 4)\n");

    /* V-MM-R1 — the pinned ring table (PC MINIMAP_RANGE_RINGS). */
    rc = lp_minimap_range_ring(0, &ring);
    check("V-MM-R1a ring 0 is Whisper 10 m",
          rc == 1 && std::strcmp(ring.label, "Whisper") == 0 &&
              deq(ring.range_m, 10.0, 1e-9));
    rc = lp_minimap_range_ring(1, &ring);
    check("V-MM-R1b ring 1 is Chat 20 m",
          rc == 1 && std::strcmp(ring.label, "Chat") == 0 &&
              deq(ring.range_m, 20.0, 1e-9));
    rc = lp_minimap_range_ring(2, &ring);
    check("V-MM-R1c ring 2 is Shout 100 m (K-MM-R1 resolved cycle 146: Firestorm shoutRange() default 100)",
          rc == 1 && std::strcmp(ring.label, "Shout") == 0 &&
              deq(ring.range_m, 100.0, 1e-9));
    check("V-MM-R1d ring table has exactly 3 entries",
          LP_MINIMAP_RING_COUNT == 3);
    check("V-MM-R1e ring index 3 is out of range (rc 0, no fill)",
          lp_minimap_range_ring(3, &ring) == 0);
    check("V-MM-R1f ring index -1 is out of range (rc 0)",
          lp_minimap_range_ring(-1, &ring) == 0);
    check("V-MM-R1g ring with NULL out is invalid (rc -1)",
          lp_minimap_range_ring(0, nullptr) == -1);

    /* V-MM-R2 — ring radius scales with span (PC SelfTest golden). */
    check("V-MM-R2a radius(20 m, span 128 m, 300 px) == 46.875 px",
          deq(lp_minimap_ring_radius_px(20.0, 128.0f, 300), 46.875,
              0.01));
    check("V-MM-R2b radius(10 m, span 64 m, 300 px) == 46.875 px",
          deq(lp_minimap_ring_radius_px(10.0, 64.0f, 300), 46.875,
              0.01));
    check("V-MM-R2c radius(100 m, span 256 m, 300 px) == 117.1875 px",
          deq(lp_minimap_ring_radius_px(100.0, 256.0f, 300), 117.1875,
              0.01));
    check("V-MM-R2d radius(20 m, span 64 m, 300 px) == 93.75 px",
          deq(lp_minimap_ring_radius_px(20.0, 64.0f, 300), 93.75,
              0.01));
    check("V-MM-R2e radius(0 m) is 0 px",
          deq(lp_minimap_ring_radius_px(0.0, 128.0f, 300), 0.0, 1e-9));
    check("V-MM-R2f radius with span 0 is invalid (-1.0)",
          deq(lp_minimap_ring_radius_px(20.0, 0.0f, 300), -1.0, 1e-9));
    check("V-MM-R2g radius with canvas 0 is invalid (-1.0)",
          deq(lp_minimap_ring_radius_px(20.0, 128.0f, 0), -1.0, 1e-9));
    check("V-MM-R2h radius with negative range is invalid (-1.0)",
          deq(lp_minimap_ring_radius_px(-5.0, 128.0f, 300), -1.0, 1e-9));
    check("V-MM-R2i radius with NaN range is invalid (-1.0)",
          deq(lp_minimap_ring_radius_px(NAN, 128.0f, 300), -1.0, 1e-9));

    /* V-MM-R3 — visible rings per zoom (PC SelfTest vectors +
     * the MEDIUM case the PC vectors skip). */
    rc = lp_minimap_visible_rings(64.0f, 300, rings, 3);
    check("V-MM-R3a CLOSE (64 m, 300 px) shows Whisper + Chat only",
          rc == 2 && std::strcmp(rings[0].label, "Whisper") == 0 &&
              std::strcmp(rings[1].label, "Chat") == 0);
    rc = lp_minimap_visible_rings(128.0f, 300, rings, 3);
    check("V-MM-R3b MEDIUM (128 m, 300 px) shows Whisper + Chat only",
          rc == 2 && std::strcmp(rings[0].label, "Whisper") == 0 &&
              std::strcmp(rings[1].label, "Chat") == 0);
    rc = lp_minimap_visible_rings(256.0f, 300, rings, 3);
    check("V-MM-R3c FAR (256 m, 300 px) shows all three rings",
          rc == 3 && std::strcmp(rings[0].label, "Whisper") == 0 &&
              std::strcmp(rings[1].label, "Chat") == 0 &&
              std::strcmp(rings[2].label, "Shout") == 0);
    check("V-MM-R3d visible count uses the pinned zoom spans",
          deq(lp_minimap_zoom_span_m(LP_MINIMAP_ZOOM_CLOSE), 64.0f,
              1e-6) &&
              deq(lp_minimap_zoom_span_m(LP_MINIMAP_ZOOM_MEDIUM), 128.0f,
                  1e-6) &&
              deq(lp_minimap_zoom_span_m(LP_MINIMAP_ZOOM_FAR), 256.0f,
                  1e-6) &&
              lp_minimap_visible_rings(
                  lp_minimap_zoom_span_m(LP_MINIMAP_ZOOM_CLOSE), 300,
                  rings, 3) == 2 &&
              lp_minimap_visible_rings(
                  lp_minimap_zoom_span_m(LP_MINIMAP_ZOOM_FAR), 300,
                  rings, 3) == 3);
    check("V-MM-R3e visible with max_out 1 returns full count 2, fills 1",
          lp_minimap_visible_rings(64.0f, 300, rings, 1) == 2 &&
              std::strcmp(rings[0].label, "Whisper") == 0);
    check("V-MM-R3f visible with NULL out still returns the count",
          lp_minimap_visible_rings(256.0f, 300, nullptr, 0) == 3);
    check("V-MM-R3g visible with span 0 is invalid (-1)",
          lp_minimap_visible_rings(0.0f, 300, rings, 3) == -1);
    check("V-MM-R3h visible with canvas 0 is invalid (-1)",
          lp_minimap_visible_rings(128.0f, 0, rings, 3) == -1);
    check("V-MM-R3i shout ring at the edge: radius 150 px == canvas/2 is drawn",
          deq(lp_minimap_ring_radius_px(100.0, 200.0f, 300), 150.0,
              0.01) &&
              lp_minimap_visible_rings(200.0f, 300, rings, 3) == 3);

    /* V-MM-R4 — camera bearing is -yaw (PC SelfTest vectors). */
    check("V-MM-R4a bearing(yaw 0) == 0 deg (north)",
          deq(lp_minimap_camera_bearing_degrees(0.0f), 0.0, 1e-9));
    check("V-MM-R4b bearing(yaw -PI/2) == 90 deg (east)",
          deq(lp_minimap_camera_bearing_degrees(
                  static_cast<float>(-3.14159265358979323846 / 2.0)),
              90.0, 0.01));
    check("V-MM-R4c bearing(yaw +PI/2) == 270 deg (west)",
          deq(lp_minimap_camera_bearing_degrees(
                  static_cast<float>(3.14159265358979323846 / 2.0)),
              270.0, 0.01));
    check("V-MM-R4d bearing(yaw PI) == 180 deg (south)",
          deq(lp_minimap_camera_bearing_degrees(
                  static_cast<float>(3.14159265358979323846)),
              180.0, 0.01));
    check("V-MM-R4e bearing(yaw -PI) == 180 deg (south)",
          deq(lp_minimap_camera_bearing_degrees(
                  static_cast<float>(-3.14159265358979323846)),
              180.0, 0.01));
    check("V-MM-R4f bearing(yaw 2PI) wraps to north (0 or 360 within float residue)",
          deq(lp_minimap_camera_bearing_degrees(
                  static_cast<float>(2.0 * 3.14159265358979323846)),
              0.0, 0.01) ||
              deq(lp_minimap_camera_bearing_degrees(
                      static_cast<float>(2.0 * 3.14159265358979323846)),
                  360.0, 0.01));
    check("V-MM-R4g bearing(yaw -PI/4) == 45 deg (north-east)",
          deq(lp_minimap_camera_bearing_degrees(
                  static_cast<float>(-3.14159265358979323846 / 4.0)),
              45.0, 0.01));
    check("V-MM-R4h bearing(NaN yaw) is invalid (-1.0)",
          deq(lp_minimap_camera_bearing_degrees(NAN), -1.0, 1e-9));

    /* V-MM-R5 — bearing point on the north-up canvas. */
    rc = lp_minimap_bearing_point(150.0, 90.0, 80.0, &px, &py);
    check("V-MM-R5a bearing point (150, 90 deg, 80 px) == (230, 150)",
          rc == 1 && deq(px, 230.0, 0.01) && deq(py, 150.0, 0.01));
    rc = lp_minimap_bearing_point(150.0, 0.0, 80.0, &px, &py);
    check("V-MM-R5b bearing point (150, 0 deg, 80 px) == (150, 70) north",
          rc == 1 && deq(px, 150.0, 0.01) && deq(py, 70.0, 0.01));
    rc = lp_minimap_bearing_point(150.0, 180.0, 80.0, &px, &py);
    check("V-MM-R5c bearing point (150, 180 deg, 80 px) == (150, 230) south",
          rc == 1 && deq(px, 150.0, 0.01) && deq(py, 230.0, 0.01));
    rc = lp_minimap_bearing_point(150.0, 270.0, 80.0, &px, &py);
    check("V-MM-R5d bearing point (150, 270 deg, 80 px) == (70, 150) west",
          rc == 1 && deq(px, 70.0, 0.01) && deq(py, 150.0, 0.01));
    rc = lp_minimap_bearing_point(150.0, 45.0, 80.0, &px, &py);
    check("V-MM-R5e bearing point (150, 45 deg, 80 px) is north-east",
          rc == 1 && px > 150.0 && py < 150.0 &&
              deq(px, 150.0 + 80.0 * 0.7071067811865476, 0.01) &&
              deq(py, 150.0 - 80.0 * 0.7071067811865476, 0.01));
    check("V-MM-R5f bearing point with radius 0 is the centre",
          lp_minimap_bearing_point(150.0, 90.0, 0.0, &px, &py) == 1 &&
              deq(px, 150.0, 1e-9) && deq(py, 150.0, 1e-9));
    check("V-MM-R5g bearing point with negative radius is invalid (-1)",
          lp_minimap_bearing_point(150.0, 90.0, -1.0, &px, &py) == -1);
    check("V-MM-R5h bearing point with NULL out is invalid (-1)",
          lp_minimap_bearing_point(150.0, 90.0, 80.0, nullptr, &py) ==
              -1);
    check("V-MM-R5i bearing point with NaN bearing is invalid (-1)",
          lp_minimap_bearing_point(150.0, NAN, 80.0, &px, &py) == -1);

    /* V-MM-R6 — camera wedge (PC SelfTest vector + geometry). */
    rc = lp_minimap_camera_wedge(150.0, 90.0, 80.0,
                                 LP_MINIMAP_WEDGE_HALF_ANGLE_DEG, xs, ys);
    check("V-MM-R6a wedge(150, 90 deg, 80 px) has centre + two edge points",
          rc == 1 && deq(xs[0], 150.0, 1e-9) && deq(ys[0], 150.0, 1e-9));
    check("V-MM-R6b wedge east edge point is right of centre (PC vector)",
          xs[2] > 150.0);
    check("V-MM-R6c wedge edges sit at bearing +/-30 deg",
          deq(xs[1], 150.0 + 80.0 * std::sin(60.0 * 3.14159265358979323846 / 180.0), 0.01) &&
              deq(ys[1], 150.0 - 80.0 * std::cos(60.0 * 3.14159265358979323846 / 180.0), 0.01) &&
              deq(xs[2], 150.0 + 80.0 * std::sin(120.0 * 3.14159265358979323846 / 180.0), 0.01) &&
              deq(ys[2], 150.0 - 80.0 * std::cos(120.0 * 3.14159265358979323846 / 180.0), 0.01));
    check("V-MM-R6d wedge half-angle 30 deg is the pinned default",
          deq(LP_MINIMAP_WEDGE_HALF_ANGLE_DEG, 30.0, 1e-9));
    check("V-MM-R6e wedge radius fraction 0.55 is the pinned default",
          deq(LP_MINIMAP_WEDGE_RADIUS_FRACTION, 0.55, 1e-9));
    rc = lp_minimap_camera_wedge(150.0, 0.0,
                                 150.0 * LP_MINIMAP_WEDGE_RADIUS_FRACTION,
                                 LP_MINIMAP_WEDGE_HALF_ANGLE_DEG, xs, ys);
    check("V-MM-R6f wedge at the PC draw radius (centre * 0.55) points north",
          rc == 1 && ys[1] < 150.0 && ys[2] < 150.0 &&
              xs[1] < 150.0 && xs[2] > 150.0);
    check("V-MM-R6g wedge with half-angle 0 is invalid (-1)",
          lp_minimap_camera_wedge(150.0, 90.0, 80.0, 0.0, xs, ys) == -1);
    check("V-MM-R6h wedge with half-angle 91 is invalid (-1)",
          lp_minimap_camera_wedge(150.0, 90.0, 80.0, 91.0, xs, ys) == -1);
    check("V-MM-R6i wedge with negative radius is invalid (-1)",
          lp_minimap_camera_wedge(150.0, 90.0, -1.0, 30.0, xs, ys) == -1);
    check("V-MM-R6j wedge with NULL out is invalid (-1)",
          lp_minimap_camera_wedge(150.0, 90.0, 80.0, 30.0, nullptr, ys) == -1);

    /* V-MM-R7 — the PC draw pipeline end to end (rings + wedge,
     * as the Qt 6 minimap canvas will call them). */
    {
        double centre = 150.0;
        double wedge_r = centre * LP_MINIMAP_WEDGE_RADIUS_FRACTION;
        float span = lp_minimap_zoom_span_m(LP_MINIMAP_ZOOM_MEDIUM);
        int n = lp_minimap_visible_rings(span, 300, rings, 3);
        double bearing = lp_minimap_camera_bearing_degrees(
            static_cast<float>(-3.14159265358979323846 / 2.0));
        int wrc = lp_minimap_camera_wedge(centre, bearing, wedge_r,
                                          LP_MINIMAP_WEDGE_HALF_ANGLE_DEG,
                                          xs, ys);
        check("V-MM-R7a MEDIUM canvas: 2 rings, east bearing, wedge drawn",
              n == 2 && deq(bearing, 90.0, 0.01) && wrc == 1 &&
                  xs[2] > centre);
        check("V-MM-R7b ring radii grow with range (whisper < chat < shout)",
              lp_minimap_ring_radius_px(10.0, span, 300) <
                      lp_minimap_ring_radius_px(20.0, span, 300) &&
                  lp_minimap_ring_radius_px(20.0, span, 300) <
                      lp_minimap_ring_radius_px(100.0, span, 300));
        check("V-MM-R7c shout ring at MEDIUM is outside the edge circle",
              lp_minimap_ring_radius_px(100.0, span, 300) > 150.0);
    }

    std::printf("minimap_rings: %d checks, %d failures\n", checks, failures);
    return failures == 0 ? 0 : 1;
}
