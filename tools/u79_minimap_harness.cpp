/*
 * u79_minimap_harness — non-Qt check of the linkpoint-base C ABI
 * live-minimap + waypoint contract (U-79, mirror cycle 44;
 * design §14, Windows WinUI 3 shell spec Session 222 §§0–17).
 *
 * SPDX-License-Identifier: MIT
 *
 * The contract (include/linkpoint_base.h, "Live minimap +
 * waypoints" section): the zoom spans (CLOSE 64 / MEDIUM 128 /
 * FAR 256 m), the north-up projection, bearing + distance, the
 * 8-way direction word, the edge-clamp, the region-handle math,
 * the 4 m arrival rule, the 10 m altitude-mark threshold, the
 * `# linkpoint-waypoint v1` per-account file format, and the four
 * counted session verbs (PROPOSED-ONLY — the C-ABI claim freezes
 * the count): lp_minimap_capabilities_json,
 * lp_minimap_waypoint_set / lp_minimap_waypoint_clear /
 * lp_minimap_waypoint_teleport (+4 → 220 standalone / 230
 * standing order).
 *
 * Pure helpers are computed for real by the stub (they are
 * shell-side math pinned by the survey vectors T1–T7); the four
 * session verbs fail honestly (LP_NOT_LINKED; the capabilities
 * getter echoes the all-false JSON, never a live value). No live
 * leg is claimed — the base has NO exported C ABI yet (no @CName
 * exports, no `.so`), there is no Qt 6 on this VM, and the header
 * remains a documented target contract the base-side export must
 * satisfy. The live legs (L1–L6 in
 * docs/U79-MINIMAP-WAYPOINTS-PARAMETERS.md) wait on the `.so`
 * link + a live session on the local OpenSim.
 *
 * Traps this harness pins (do not "fix" them): there is NO
 * lp_minimap_waypoint_get — the waypoint is read from
 * lp_ping_json's `waypoint` field (U-75 §8, audit C10), and Linux
 * has no lp_ping_json yet, so the read path is a U-75 dependency,
 * not a second getter; lp_teleport(region_name, …) is NEVER the
 * waypoint teleport — the verb takes the region handle directly
 * (D-U79-S6); ROTATE is M3-gated and the minimap stays north-up
 * in M2 (no heading symbol exists); the self marker is a plain
 * dot in M2 (no arrow, no FOV wedge — D-U79-5); the 4 m arrival
 * radius and the 10 m altitude threshold are PROPOSED, unpinned
 * (O353.4 / O353.3); the zoom spans are the shell's stand-in,
 * never presented as the SL values (O353.2); a corrupt waypoint
 * file means NO waypoint, never a guessed position.
 *
 * NOTE on the check count: this harness counts checks live (the
 * `checks` counter, printed at the end) instead of a hardcoded
 * literal — the hardcoded-literal form miscounted twice in prior
 * cycles (director pace_delete_keyframe, script-dialogs
 * validation counts), and a live counter cannot drift from the
 * checks actually run.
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

static int feq(float a, float b, float eps) {
    float d = a - b;
    if (d < 0.0f) d = -d;
    return d < eps ? 1 : 0;
}

int main() {
    float px = 0.0f, py = 0.0f, cx = 0.0f, cy = 0.0f;
    char buf[1024];
    size_t required = 0;
    LpMinimapWaypoint wp{};
    LpMinimapWaypoint parsed{};
    int rc = 0;

    std::printf("u79 minimap + waypoint harness (cycle 44)\n");

    /* --- Zoom spans (spec §4.2, D-U79-3) --- */
    check("zoom CLOSE span is 64 m",
          feq(lp_minimap_zoom_span_m(LP_MINIMAP_ZOOM_CLOSE),
              64.0f, 0.001f));
    check("zoom MEDIUM span is 128 m",
          feq(lp_minimap_zoom_span_m(LP_MINIMAP_ZOOM_MEDIUM),
              128.0f, 0.001f));
    check("zoom FAR span is 256 m",
          feq(lp_minimap_zoom_span_m(LP_MINIMAP_ZOOM_FAR),
              256.0f, 0.001f));
    check("zoom default is MEDIUM",
          LP_MINIMAP_ZOOM_DEFAULT == LP_MINIMAP_ZOOM_MEDIUM);
    check("zoom unknown returns -1",
          feq(lp_minimap_zoom_span_m(99), -1.0f, 0.001f));
    check("zoom CLOSE < MEDIUM < FAR constants",
          LP_MINIMAP_ZOOM_CLOSE_SPAN_M <
              LP_MINIMAP_ZOOM_MEDIUM_SPAN_M &&
              LP_MINIMAP_ZOOM_MEDIUM_SPAN_M <
              LP_MINIMAP_ZOOM_FAR_SPAN_M);

    /* --- Bearing + distance (spec §4.1, survey T4) --- */
    check("bearing (72,72) is 45 deg NE",
          feq(lp_minimap_bearing_degrees(72.0f, 72.0f), 45.0f,
              0.001f));
    check("bearing due west is 270 deg",
          feq(lp_minimap_bearing_degrees(-1.0f, 0.0f), 270.0f,
              0.001f));
    check("bearing due north is 0 deg",
          feq(lp_minimap_bearing_degrees(0.0f, 1.0f), 0.0f,
              0.001f));
    check("bearing due east is 90 deg",
          feq(lp_minimap_bearing_degrees(1.0f, 0.0f), 90.0f,
              0.001f));
    check("bearing due south is 180 deg",
          feq(lp_minimap_bearing_degrees(0.0f, -1.0f), 180.0f,
              0.001f));
    check("bearing NaN returns -1",
          feq(lp_minimap_bearing_degrees(NAN, 1.0f), -1.0f,
              0.001f));
    check("distance (72,72) is 101.82 m",
          feq(lp_minimap_distance_m(72.0f, 72.0f), 101.82f,
              0.01f));
    check("distance (3,4) is 5 m",
          feq(lp_minimap_distance_m(3.0f, 4.0f), 5.0f, 0.001f));
    check("distance NaN returns -1",
          feq(lp_minimap_distance_m(NAN, 1.0f), -1.0f, 0.001f));

    /* --- Direction words (spec §10) --- */
    check("direction 0 deg is N",
          std::strcmp(lp_minimap_direction_word(0.0f), "N") == 0);
    check("direction 45 deg is NE",
          std::strcmp(lp_minimap_direction_word(45.0f), "NE") == 0);
    check("direction 90 deg is E",
          std::strcmp(lp_minimap_direction_word(90.0f), "E") == 0);
    check("direction 135 deg is SE",
          std::strcmp(lp_minimap_direction_word(135.0f), "SE") ==
          0);
    check("direction 180 deg is S",
          std::strcmp(lp_minimap_direction_word(180.0f), "S") ==
          0);
    check("direction 225 deg is SW",
          std::strcmp(lp_minimap_direction_word(225.0f), "SW") ==
          0);
    check("direction 270 deg is W",
          std::strcmp(lp_minimap_direction_word(270.0f), "W") ==
          0);
    check("direction 315 deg is NW",
          std::strcmp(lp_minimap_direction_word(315.0f), "NW") ==
          0);
    check("direction 22.4 deg is N (sector edge)",
          std::strcmp(lp_minimap_direction_word(22.4f), "N") == 0);
    check("direction 22.5 deg is NE (sector edge)",
          std::strcmp(lp_minimap_direction_word(22.5f), "NE") ==
          0);
    check("direction NaN is ?",
          std::strcmp(lp_minimap_direction_word(NAN), "?") == 0);

    /* --- North-up projection (spec §4.1, survey T1) --- */
    rc = lp_minimap_project(64.0f, -64.0f, 256.0f, 200.0f, &px,
                            &py);
    check("T1 marker (192,64) projects to (150,150)",
          rc == 1 && feq(px, 150.0f, 0.001f) &&
              feq(py, 150.0f, 0.001f));
    rc = lp_minimap_project(0.0f, 64.0f, 256.0f, 200.0f, &px, &py);
    check("T1 marker (128,192) south projects to (100,50)",
          rc == 1 && feq(px, 100.0f, 0.001f) &&
              feq(py, 50.0f, 0.001f));
    rc = lp_minimap_project(0.0f, 0.0f, 256.0f, 200.0f, &px, &py);
    check("T1 self projects to centre (100,100)",
          rc == 1 && feq(px, 100.0f, 0.001f) &&
              feq(py, 100.0f, 0.001f));
    rc = lp_minimap_project(100.0f, 0.0f, 64.0f, 200.0f, &px, &py);
    check("T3 marker 100 m east is outside the span",
          rc == 0 && feq(px, 412.5f, 0.001f) &&
              feq(py, 100.0f, 0.001f));
    rc = lp_minimap_project(20.0f, 0.0f, 64.0f, 200.0f, &px, &py);
    check("T3 marker 20 m east stays unclamped at (162.5,100)",
          rc == 1 && feq(px, 162.5f, 0.001f) &&
              feq(py, 100.0f, 0.001f));
    check("project rejects span <= 0",
          lp_minimap_project(1.0f, 1.0f, 0.0f, 200.0f, &px,
                             &py) == -1);
    check("project rejects NULL out",
          lp_minimap_project(1.0f, 1.0f, 256.0f, 200.0f, nullptr,
                             &py) == -1);

    /* --- Edge clamp (spec §5.5, survey T3) --- */
    rc = lp_minimap_edge_clamp(412.5f, 100.0f, 200.0f, &cx, &cy);
    check("T3 100 m east clamps to edge circle (200,100)",
          rc == 1 && feq(cx, 200.0f, 0.001f) &&
              feq(cy, 100.0f, 0.001f));
    rc = lp_minimap_edge_clamp(162.5f, 100.0f, 200.0f, &cx, &cy);
    check("T3 20 m east is not clamped",
          rc == 0 && feq(cx, 162.5f, 0.001f) &&
              feq(cy, 100.0f, 0.001f));
    rc = lp_minimap_edge_clamp(100.0f, 100.0f, 200.0f, &cx, &cy);
    check("edge clamp leaves the centre alone",
          rc == 0 && feq(cx, 100.0f, 0.001f) &&
              feq(cy, 100.0f, 0.001f));
    check("edge clamp rejects canvas <= 0",
          lp_minimap_edge_clamp(100.0f, 100.0f, 0.0f, &cx, &cy) ==
          -1);

    /* --- Region handle (spec §4.1, survey T6) --- */
    check("T6 block (1000,1000) handle is 1099511628032000",
          lp_minimap_region_handle(1000, 1000) ==
              1099511628032000LL);
    check("T6 block (0,0) handle is 0",
          lp_minimap_region_handle(0, 0) == 0);
    check("handle block (1,0) is 256<<32",
          lp_minimap_region_handle(1, 0) == 1099511627776LL);
    check("handle block (0,1) is 256",
          lp_minimap_region_handle(0, 1) == 256);

    /* --- Arrival (spec §6.1, survey T7) --- */
    check("arrival 3.61 m < 4 m clears",
          lp_minimap_arrival(3.61f) == 1);
    check("arrival 5 m keeps",
          lp_minimap_arrival(5.0f) == 0);
    check("arrival exactly 4 m keeps (strictly below)",
          lp_minimap_arrival(4.0f) == 0);
    check("arrival 0 m clears",
          lp_minimap_arrival(0.0f) == 1);
    check("arrival negative distance is invalid",
          lp_minimap_arrival(-1.0f) == -1);
    check("arrival radius constant is 4 m (proposed)",
          feq(LP_MINIMAP_ARRIVAL_RADIUS_M, 4.0f, 0.001f));

    /* --- Altitude marks (spec §4.5, survey T7) --- */
    check("altitude dz +12 is ^",
          lp_minimap_altitude_mark(12.0f) == '^');
    check("altitude dz -15 is v",
          lp_minimap_altitude_mark(-15.0f) == 'v');
    check("altitude dz +5 is plain dot (0)",
          lp_minimap_altitude_mark(5.0f) == 0);
    check("altitude dz +10 is ^ (threshold inclusive)",
          lp_minimap_altitude_mark(10.0f) == '^');
    check("altitude dz -10 is v (threshold inclusive)",
          lp_minimap_altitude_mark(-10.0f) == 'v');
    check("altitude threshold constant is 10 m (proposed)",
          feq(LP_MINIMAP_ALTITUDE_THRESHOLD_M, 10.0f, 0.001f));

    /* --- Marker-kind table (spec §5) --- */
    check("marker kinds are distinct enum values",
          LP_MINIMAP_MARKER_SELF != LP_MINIMAP_MARKER_FRIEND &&
              LP_MINIMAP_MARKER_FRIEND !=
                  LP_MINIMAP_MARKER_OTHER &&
              LP_MINIMAP_MARKER_OTHER != LP_MINIMAP_MARKER_PARTY &&
              LP_MINIMAP_MARKER_PARTY !=
                  LP_MINIMAP_MARKER_PING_PIN &&
              LP_MINIMAP_MARKER_PING_PIN !=
                  LP_MINIMAP_MARKER_WAYPOINT_FLAG &&
              LP_MINIMAP_MARKER_WAYPOINT_FLAG !=
                  LP_MINIMAP_MARKER_EDGE_ARROW);
    check("ping TTL is 8 s (U-75 survey)",
          LP_MINIMAP_PING_TTL_MS == 8000);

    /* --- Waypoint file format (spec §6.6, proposed) --- */
    wp.region_handle = 1099511628032000LL;
    std::strncpy(wp.region_name, "Linkpoint Test",
                 sizeof(wp.region_name) - 1);
    wp.x = 200.0f;
    wp.y = 200.0f;
    wp.z = 25.0f;
    wp.source = LP_MINIMAP_WAYPOINT_CHAT_LINK;
    wp.created_ms = 1738870000000LL;
    wp.sender[0] = '\0';
    wp.type[0] = '\0';
    rc = lp_minimap_waypoint_serialize(&wp, buf, sizeof(buf),
                                       &required);
    check("waypoint serialize succeeds",
          rc == 0 && required > 0);
    check("waypoint serialize writes the v1 header",
          std::strstr(buf, "# linkpoint-waypoint v1\n") == buf);
    check("waypoint serialize writes the handle",
          std::strstr(buf, "region_handle=1099511628032000\n") !=
              nullptr);
    check("waypoint serialize writes source chat-link",
          std::strstr(buf, "source=chat-link\n") != nullptr);
    check("waypoint serialize too-small buffer returns 1",
          lp_minimap_waypoint_serialize(&wp, buf, 10,
                                        &required) == 1 &&
              required > 10);
    check("waypoint serialize rejects NULL waypoint",
          lp_minimap_waypoint_serialize(nullptr, buf, sizeof(buf),
                                        &required) == -1);
    rc = lp_minimap_waypoint_parse(buf, &parsed);
    check("waypoint parse round-trips",
          rc == 0 && parsed.region_handle == wp.region_handle &&
              std::strcmp(parsed.region_name, "Linkpoint Test") ==
                  0 &&
              feq(parsed.x, 200.0f, 0.001f) &&
              feq(parsed.y, 200.0f, 0.001f) &&
              feq(parsed.z, 25.0f, 0.001f) &&
              parsed.source == LP_MINIMAP_WAYPOINT_CHAT_LINK &&
              parsed.created_ms == 1738870000000LL);
    check("waypoint parse rejects corrupt text (no waypoint)",
          lp_minimap_waypoint_parse(
              "# linkpoint-waypoint v1\nregion_handle=abc\n",
              &parsed) == 1);
    check("waypoint parse rejects empty text (no waypoint)",
          lp_minimap_waypoint_parse("", &parsed) == 1);
    check("waypoint parse rejects missing handle",
          lp_minimap_waypoint_parse(
              "# linkpoint-waypoint v1\nx=200.0\ny=200.0\nz=25.0\n",
              &parsed) == 1);
    check("waypoint parse rejects NULL text",
          lp_minimap_waypoint_parse(nullptr, &parsed) == -1);
    check("waypoint parse ignores unknown fields",
          lp_minimap_waypoint_parse(
              "# linkpoint-waypoint v1\n"
              "region_handle=256\n"
              "region_name=R\nx=1.0\ny=2.0\nz=3.0\n"
              "source=map-tap\nfuture_field=zzz\n",
              &parsed) == 0 &&
              parsed.region_handle == 256 &&
              parsed.source == LP_MINIMAP_WAYPOINT_MAP_TAP);

    /* --- Session verbs (PROPOSED-ONLY — fail honestly) --- */
    rc = (int)lp_minimap_capabilities_json(buf, sizeof(buf));
    check("capabilities getter echoes all-false JSON",
          rc == LP_NOT_LINKED &&
              std::strstr(buf, "\"minimap\":false") != nullptr &&
              std::strstr(buf, "\"waypoint_teleport\":false") !=
                  nullptr &&
              std::strstr(buf, "\"rotate\":false") != nullptr);
    check("capabilities getter rejects NULL out",
          (int)lp_minimap_capabilities_json(nullptr,
                                            sizeof(buf)) ==
              LP_INVALID_ARGUMENT);
    check("waypoint set fails honestly base_not_linked",
          (int)lp_minimap_waypoint_set(
              1099511628032000LL, "Linkpoint Test", 200.0f,
              200.0f, 25.0f, LP_MINIMAP_WAYPOINT_CHAT_LINK) ==
              LP_NOT_LINKED);
    check("waypoint set rejects NULL region name",
          (int)lp_minimap_waypoint_set(0, nullptr, 200.0f,
                                       200.0f, 25.0f,
                                       LP_MINIMAP_WAYPOINT_MAP_TAP) ==
              LP_INVALID_ARGUMENT);
    check("waypoint set rejects out-of-range source",
          (int)lp_minimap_waypoint_set(0, "R", 200.0f, 200.0f,
                                       25.0f, 99) ==
              LP_INVALID_ARGUMENT);
    check("waypoint set rejects NaN coordinate",
          (int)lp_minimap_waypoint_set(0, "R", NAN, 200.0f,
                                       25.0f,
                                       LP_MINIMAP_WAYPOINT_MAP_TAP) ==
              LP_INVALID_ARGUMENT);
    check("waypoint clear fails honestly base_not_linked",
          (int)lp_minimap_waypoint_clear() == LP_NOT_LINKED);
    check("waypoint teleport fails honestly (claim-gated)",
          (int)lp_minimap_waypoint_teleport() == LP_NOT_LINKED);

    std::printf("u79 minimap: %d checks, %d failures\n", checks,
                failures);
    return failures == 0 ? 0 : 1;
}
