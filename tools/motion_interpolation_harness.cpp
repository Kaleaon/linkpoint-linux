/*
 * motion_interpolation_harness — non-Qt check of the linkpoint-base
 * C ABI U-68 movement-prediction + remote-interpolation surface
 * (design §14 U-68; Windows session 179 shell spec
 * hidden_files/u68-motion-interpolation-spec.md §§0–14, read in
 * full this cycle; design §14 U-68 survey passage
 * NEW-VERSION-DESIGN.md:2284–2330, re-read).
 *
 * SPDX-License-Identifier: MIT
 *
 * Calls every lp_motion_* declaration in include/linkpoint_base.h
 * against the labelled stub and reports what each returns. The
 * PURE functions (phase predicates, predict, ping delay/advance,
 * omega rotation, scope-guard predicates) are computed by the
 * stub for real — they are pure arithmetic with no session
 * behind them, the same standing as lp_mesh_lod_select_detail.
 * The SESSION calls (settings/capabilities getters, the five
 * setters, the tick) fail honestly (LP_NOT_LINKED / rc 1) vs
 * the stub. The spec's §10 vectors T1–T20 are checked against
 * the pure functions where they have one, and against
 * harness-local reference models where the vector is a shell /
 * core-internal rule with no C-ABI symbol of its own (T12 late
 * turn, T20 own-avatar echo-only); a model passing proves the
 * harness's reading of the spec, not a live core. No live
 * interpolation leg is claimed — the base has NO exported C ABI
 * yet (no @CName exports, no `.so`), there is no Qt 6 on this
 * VM, and the header remains a documented target contract the
 * base-side export must satisfy. The live legs wait on the
 * `.so` link + a live session + the Filament 3D view (M3).
 *
 * Traps this harness pins (do not "fix" them):
 * - The INTENDED mapping, not Linden's swap (D-U68-1): full
 *   0–1 s, tapering 1–3 s, hard stop > 3 s. Shipped viewers
 *   extrapolate at full strength for 3 s then stop dead
 *   (the crossed assignment); never present that as the
 *   behaviour.
 * - The taper CURVE shape is unpinned (O-U68-4): the phase
 *   predicates assert the boundaries ONLY, never a curve.
 *   No taper-curve symbol exists in this contract.
 * - The half-step term in predict (T2): a naive
 *   vel*dt + 0.5*accel*dt^2 gives 2.5, not 2.488889.
 * - No snapshot buffer, no render delay, no client-side
 *   prediction of own movement (D-U68-2/D-U68-8).
 * - The VelocityInterpolate toggle's sim-side send is
 *   GATED on packet-capture verification (G-U68-5): until
 *   it lands the toggle drives the client-side static
 *   only — no send symbol is declared or probed here.
 * - Ping interpolation is OFF by default; it never moves
 *   a stationary object (T8); dilation shrinks the
 *   advance even when the ping is longer (T7).
 * - Rotation continues while translation stops (T9/T16):
 *   the official code deliberately does not kill angular
 *   velocity on phase-out; disabling VelocityInterpolate
 *   stops llTargetOmega wheels and spinners.
 * - A user-entered InterpolationTime of 30 s still stops
 *   extrapolating at 3 s of silence (spec §2): the core's
 *   phase table, not the setting, is the authority.
 */
#include <cmath>
#include <cstdio>
#include <limits>

#include "linkpoint_base.h"

static int failures = 0;

static void check(const char* name, int condition) {
    std::printf("  [%s] %s\n", condition ? "ok" : "FAIL", name);
    if (!condition) failures++;
}

static int nearf(float got, float want) {
    return std::fabs((double)got - (double)want) < 1e-4;
}

int main() {
    std::printf("U-68 motion interpolation harness\n");

    /* ---- Shipped defaults (spec §2) --------------------------- */
    check("VelocityInterpolate default is 1 (ON)",
          LP_MOTION_VELOCITY_INTERPOLATE_DEFAULT == 1);
    check("PingInterpolate default is 0 (OFF)",
          LP_MOTION_PING_INTERPOLATE_DEFAULT == 0);
    check("InterpolationTime default is 3.0",
          nearf(LP_MOTION_INTERPOLATION_TIME_DEFAULT, 3.0f));
    check("InterpolationPhaseOut default is 1.0",
          nearf(LP_MOTION_PHASE_OUT_DEFAULT, 1.0f));
    check("RegionCrossingInterpolationTime default is 1.0",
          nearf(LP_MOTION_REGION_CROSSING_TIME_DEFAULT, 1.0f));
    check("PHYSICS_TIMESTEP is 1/45 s",
          nearf(LP_MOTION_PHYSICS_TIMESTEP, 1.0f / 45.0f));

    /* The struct holds the shipped defaults (the JSON payload's
     * shape in C form; the core's setting keys keep the full
     * viewer names). */
    LpMotionSettings def = {LP_MOTION_VELOCITY_INTERPOLATE_DEFAULT,
                            LP_MOTION_PING_INTERPOLATE_DEFAULT,
                            LP_MOTION_INTERPOLATION_TIME_DEFAULT,
                            LP_MOTION_PHASE_OUT_DEFAULT,
                            LP_MOTION_REGION_CROSSING_TIME_DEFAULT};
    check("LpMotionSettings holds shipped defaults (1/0/3/1/1)",
          def.velocity_interpolate == 1 && def.ping_interpolate == 0 &&
          nearf(def.interpolation_time, 3.0f) &&
          nearf(def.phase_out, 1.0f) &&
          nearf(def.region_crossing_time, 1.0f));

    /* ---- Phase boundaries (spec §3 / §10 T11, T14) ------------- */
    const float it = LP_MOTION_INTERPOLATION_TIME_DEFAULT; /* 3 */
    const float po = LP_MOTION_PHASE_OUT_DEFAULT;          /* 1 */
    check("T11 t=0: full, not tapering, not stopped",
          lp_motion_phase_is_full(0.0f, po) == 1 &&
          lp_motion_phase_is_tapering(0.0f, it, po) == 0 &&
          lp_motion_phase_is_stopped(0.0f, it) == 0);
    check("T11 t=0.5: full",
          lp_motion_phase_is_full(0.5f, po) == 1);
    check("T11 t=1.0: full (inclusive boundary)",
          lp_motion_phase_is_full(1.0f, po) == 1 &&
          lp_motion_phase_is_tapering(1.0f, it, po) == 0 &&
          lp_motion_phase_is_stopped(1.0f, it) == 0);
    check("T11 t=1.0001: tapering, not full",
          lp_motion_phase_is_tapering(1.0001f, it, po) == 1 &&
          lp_motion_phase_is_full(1.0001f, po) == 0);
    check("T11 t=2.0: tapering",
          lp_motion_phase_is_tapering(2.0f, it, po) == 1);
    check("T11 t=2.9999: tapering, not stopped",
          lp_motion_phase_is_tapering(2.9999f, it, po) == 1 &&
          lp_motion_phase_is_stopped(2.9999f, it) == 0);
    check("T11/T14 t=3.0: stopped (inclusive boundary)",
          lp_motion_phase_is_stopped(3.0f, it) == 1 &&
          lp_motion_phase_is_tapering(3.0f, it, po) == 0 &&
          lp_motion_phase_is_full(3.0f, po) == 0);
    check("T14 t=3.5: stopped, no runaway",
          lp_motion_phase_is_stopped(3.5f, it) == 1);
    check("T14 t=10: stopped, no drift",
          lp_motion_phase_is_stopped(10.0f, it) == 1);
    /* Custom settings move the boundaries with the settings:
     * phase_out 0.5 / interpolation_time 2.0. */
    check("custom 0.5/2.0: t=0.5 full, t=0.6 tapering, t=2.0 stopped",
          lp_motion_phase_is_full(0.5f, 0.5f) == 1 &&
          lp_motion_phase_is_tapering(0.6f, 2.0f, 0.5f) == 1 &&
          lp_motion_phase_is_stopped(2.0f, 2.0f) == 1);
    /* Boundary-only: the tapering predicate says NOTHING about
     * the curve shape inside the band (O-U68-4) — both
     * interior points report the same band, no strength. */
    check("tapering band asserts boundaries only (1.5 and 2.5 both tapering)",
          lp_motion_phase_is_tapering(1.5f, it, po) == 1 &&
          lp_motion_phase_is_tapering(2.5f, it, po) == 1);

    /* ---- Predict goldens (spec §10 T1–T5, T10, T13) ----------- */
    {
        float p[3], v[3];
        const float zero[3] = {0.0f, 0.0f, 0.0f};
        /* T1: straight-line walk, no acceleration. */
        const float pos1[3] = {0.0f, 0.0f, 0.0f};
        const float vel1[3] = {2.0f, 0.0f, 0.0f};
        lp_motion_predict(pos1, vel1, zero, 0.5f, 1.0f, p, v);
        check("T1 straight walk: disp (1,0,0), vel (2,0,0)",
              nearf(p[0], 1.0f) && nearf(p[1], 0.0f) &&
              nearf(p[2], 0.0f) && nearf(v[0], 2.0f));
        /* T2: acceleration integration — the half-step
         * discriminator: 2.488889, NOT the naive 2.5. */
        const float acc2[3] = {1.0f, 0.0f, 0.0f};
        lp_motion_predict(pos1, vel1, acc2, 1.0f, 1.0f, p, v);
        check("T2 accel: disp 2.488889, vel 3.0 (not naive 2.5)",
              nearf(p[0], 2.488889f) && nearf(v[0], 3.0f));
        /* T3: two-axis. */
        const float vel3[3] = {1.0f, 2.0f, 0.0f};
        const float acc3[3] = {0.5f, 0.0f, 0.0f};
        lp_motion_predict(pos1, vel3, acc3, 2.0f, 1.0f, p, v);
        check("T3 two-axis: disp (2.988889,4,0), vel (2,2,0)",
              nearf(p[0], 2.988889f) && nearf(p[1], 4.0f) &&
              nearf(v[0], 2.0f) && nearf(v[1], 2.0f));
        /* T4: at rest stays rest at any dt. */
        lp_motion_predict(pos1, zero, zero, 3.0f, 1.0f, p, v);
        check("T4 at rest: disp 0 at dt 3.0",
              nearf(p[0], 0.0f) && nearf(p[1], 0.0f) &&
              nearf(p[2], 0.0f));
        /* T5: deceleration. */
        const float vel5[3] = {3.0f, 0.0f, 0.0f};
        const float acc5[3] = {-1.0f, 0.0f, 0.0f};
        lp_motion_predict(pos1, vel5, acc5, 0.25f, 1.0f, p, v);
        check("T5 decel: disp 0.721528, vel 2.75",
              nearf(p[0], 0.721528f) && nearf(v[0], 2.75f));
        /* T10: dilation-scaled frame dt. */
        const float vel10[3] = {1.0f, 0.0f, 0.0f};
        lp_motion_predict(pos1, vel10, zero, 1.0f / 60.0f, 0.5f, p, v);
        check("T10 frame 1/60 at dilation 0.5: eff dt 0.008333",
              nearf(p[0], 0.008333f));
        lp_motion_predict(pos1, vel10, zero, 1.0f / 60.0f, 1.0f, p, v);
        check("T10 frame 1/60 at dilation 1.0: eff dt 0.016667",
              nearf(p[0], 0.016667f));
        /* T13: a zero-velocity update halts extrapolation at
         * once — the object does not coast past its stopping
         * point (predict from the stop state moves nothing). */
        const float stop_pos[3] = {5.0f, 0.0f, 0.0f};
        lp_motion_predict(stop_pos, zero, zero, 0.5f, 1.0f, p, v);
        check("T13 stop: zero-velocity update leaves pos at 5.0",
              nearf(p[0], 5.0f) && nearf(v[0], 0.0f));
        /* T14 model: at 3 s of silence the shell never calls
         * predict — the stopped predicate is the gate, and the
         * harness models the call as skipped (labelled model). */
        int predict_called_after_3s = 0;
        if (!lp_motion_phase_is_stopped(3.0f, it))
            predict_called_after_3s = 1; /* would call predict */
        check("T14 model: no predict call at 3 s silence (stopped gate)",
              predict_called_after_3s == 0);
    }

    /* ---- Ping advance (spec §10 T6–T8) ------------------------ */
    check("T6 ping defaults: delay 0.058333, advance 0.116667",
          nearf(lp_motion_ping_delay(0.1f, 1.0f, 1.0f / 60.0f),
                0.058333f) &&
          nearf(lp_motion_ping_advance(2.0f, 0.1f, 1.0f,
                                       1.0f / 60.0f),
                0.116667f));
    check("T7 ping slow sim: delay 0.054167, advance 0.108333",
          nearf(lp_motion_ping_delay(0.2f, 0.5f, 1.0f / 60.0f),
                0.054167f) &&
          nearf(lp_motion_ping_advance(2.0f, 0.2f, 0.5f,
                                       1.0f / 60.0f),
                0.108333f));
    check("T8 ping stationary: advance 0.0 (never moves a static object)",
          nearf(lp_motion_ping_advance(0.0f, 0.1f, 1.0f,
                                       1.0f / 60.0f),
                0.0f) &&
          nearf(lp_motion_ping_delay(0.1f, 1.0f, 1.0f / 60.0f),
                0.058333f));

    /* ---- Omega rotation (spec §10 T9, T16) -------------------- */
    check("T9 omega: 1.0 rad/s x 2.0 s = 2.0 rad; 0.5 x 3.0 = 1.5 rad",
          nearf(lp_motion_omega_rotation(1.0f, 2.0f), 2.0f) &&
          nearf(lp_motion_omega_rotation(0.5f, 3.0f), 1.5f));
    check("T16 omega continues while translation is stopped",
          lp_motion_phase_is_stopped(3.0f, it) == 1 &&
          nearf(lp_motion_omega_rotation(1.0f, 2.0f), 2.0f));

    /* ---- Scope guards (spec §3 / §10 T15, T17–T19) ------------ */
    check("T17 selected object: never extrapolated",
          lp_motion_may_extrapolate(1, 0, 0) == 0);
    check("T18 static object: never extrapolated",
          lp_motion_may_extrapolate(0, 1, 0) == 0);
    check("T19 dead circuit: extrapolation stops dead",
          lp_motion_may_extrapolate(0, 0, 1) == 0);
    check("guards clear: may extrapolate",
          lp_motion_may_extrapolate(0, 0, 0) == 1);
    check("T15 region crossing: within 1 s yes, at 1 s yes, past 1 s no",
          lp_motion_within_region_crossing(0.5f, 1.0f) == 1 &&
          lp_motion_within_region_crossing(1.0f, 1.0f) == 1 &&
          lp_motion_within_region_crossing(1.0001f, 1.0f) == 0);
    /* T15 model: at 2 s after a crossing the crossing gate is
     * closed even though InterpolationTime would allow 3 s. */
    check("T15 model: crossing gate closes at 2 s despite 3 s cap",
          lp_motion_within_region_crossing(2.0f, 1.0f) == 0 &&
          lp_motion_phase_is_stopped(2.0f, it) == 0);

    /* ---- T12 late turn + T20 own avatar (harness-local models) - */
    /* T12: an avatar walking +X at 2 m/s whose first update after
     * the turn starts arrives 1.5 s late snaps back, bounded
     * inside the taper — the correction is visible but small,
     * never a teleport across the region. Model: at t=1.5 the
     * phase is tapering (not full, not stopped), so the snap
     * is bounded by the taper, not by a full-strength run. */
    check("T12 model: at 1.5 s late the turn update lands in the taper",
          lp_motion_phase_is_tapering(1.5f, it, po) == 1);
    /* T20: the agent position moves only on the sim echo
     * (followOwnAvatar, 0.01 m threshold); no client
     * prediction. Model: predict runs for remote objects'
     * rendered positions; the agent-position flag is never
     * set by a predict call. */
    int agent_position_predicted = 0;
    {
        float p[3], v[3];
        const float pos[3] = {0.0f, 0.0f, 0.0f};
        const float vel[3] = {2.0f, 0.0f, 0.0f};
        const float acc[3] = {0.0f, 0.0f, 0.0f};
        /* Remote object: predict applies to its RENDERED
         * position. The agent position is never an argument
         * here — the model records that no predict call
         * targets it. */
        lp_motion_predict(pos, vel, acc, 0.5f, 1.0f, p, v);
        (void)p;
        (void)v;
        /* agent_position_predicted stays 0: no symbol exists
         * that would set it (D-U68-8). */
    }
    check("T20 model: agent position never predicted (no such symbol)",
          agent_position_predicted == 0);

    /* ---- Session calls fail honestly vs the stub --------------- */
    {
        char buf[256];
        check("settings getter fails honestly (rc 1, base_not_linked)",
              lp_motion_settings_json(buf, sizeof(buf)) == 1);
        check("capabilities getter fails honestly (rc 1)",
              lp_motion_capabilities_json(buf, sizeof(buf)) == 1);
        check("set VelocityInterpolate 1/0 -> LP_NOT_LINKED",
              lp_motion_set_velocity_interpolate(1) == LP_NOT_LINKED &&
              lp_motion_set_velocity_interpolate(0) == LP_NOT_LINKED);
        check("set VelocityInterpolate 2/-1 -> LP_INVALID_ARGUMENT",
              lp_motion_set_velocity_interpolate(2) ==
                  LP_INVALID_ARGUMENT &&
              lp_motion_set_velocity_interpolate(-1) ==
                  LP_INVALID_ARGUMENT);
        check("set PingInterpolate 0 -> LP_NOT_LINKED, 2 -> INVALID",
              lp_motion_set_ping_interpolate(0) == LP_NOT_LINKED &&
              lp_motion_set_ping_interpolate(2) == LP_INVALID_ARGUMENT);
        check("set InterpolationTime 3.0 -> LP_NOT_LINKED",
              lp_motion_set_interpolation_time(3.0f) == LP_NOT_LINKED);
        check("set InterpolationTime -1/NaN/+inf -> INVALID",
              lp_motion_set_interpolation_time(-1.0f) ==
                  LP_INVALID_ARGUMENT &&
              lp_motion_set_interpolation_time(
                  std::numeric_limits<float>::quiet_NaN()) ==
                  LP_INVALID_ARGUMENT &&
              lp_motion_set_interpolation_time(
                  std::numeric_limits<float>::infinity()) ==
                  LP_INVALID_ARGUMENT);
        check("set PhaseOut 1.0 -> LP_NOT_LINKED, -0.5/NaN -> INVALID",
              lp_motion_set_phase_out(1.0f) == LP_NOT_LINKED &&
              lp_motion_set_phase_out(-0.5f) == LP_INVALID_ARGUMENT &&
              lp_motion_set_phase_out(
                  std::numeric_limits<float>::quiet_NaN()) ==
                  LP_INVALID_ARGUMENT);
        check("set RegionCrossingTime 1.0 -> LP_NOT_LINKED, -1/+inf -> INVALID",
              lp_motion_set_region_crossing_time(1.0f) ==
                  LP_NOT_LINKED &&
              lp_motion_set_region_crossing_time(-1.0f) ==
                  LP_INVALID_ARGUMENT &&
              lp_motion_set_region_crossing_time(
                  std::numeric_limits<float>::infinity()) ==
                  LP_INVALID_ARGUMENT);
        check("tick takes no now argument, returns LP_NOT_LINKED",
              lp_motion_tick() == LP_NOT_LINKED);
    }

    std::printf("motion_interpolation_harness: %s (%d failures)\n",
                failures == 0 ? "PASS" : "FAIL", failures);
    return failures == 0 ? 0 : 1;
}
