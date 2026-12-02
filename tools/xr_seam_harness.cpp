/*
 * xr_seam_harness — non-Qt check of the linkpoint-base C ABI
 * Phase 6 XR seam surface (design §9 / §14 U-33), mirror cycle 71.
 *
 * SPDX-License-Identifier: MIT
 *
 * Calls the lp_xr_* pure resolvers, the honest no-runtime probe and
 * the XrSessionController state machine against the labelled stub
 * and reports what they return. The vectors are transcribed from
 * the Android trunk's XrCameraRigTest (9 tests) and XrSessionTest
 * (7 tests, session 274) — the design spec (§9) is the authority
 * and the trunk files were read read-only as a reference for exact
 * constants and vectors only; the trunk seam code was still
 * in flight / uncommitted when this contract was written, so cycle
 * 72 re-verifies against the landed trunk.
 *
 * The stub computes the pure seam for real (it is pure math + a
 * pure state machine, no native handle); the probe answers Absent
 * honestly because no OpenXR runtime exists on this machine. Against
 * the real linkpoint-base.so (once the base exports the ABI) the
 * same binary shape exercises the real surface; the live legs are
 * specified in docs/XR-SEAM-PARAMETERS.md.
 *
 * Traps this harness pins (do not "fix" them): the default IPD
 * 0.064 m is the trunk FALLBACK ONLY — the live path uses per-eye
 * poses from xrLocateViews verbatim; a zero-norm quaternion is the
 * identity, not a crash; a non-unit quaternion rotates like the
 * unit one (normalisation first); the flat mode is a second
 * presentation of the one world (both eyes identical), never a
 * second pipeline; the rig never re-derives the flat projection
 * (the symmetric helper is the per-eye fallback only); NDC z is
 * NOT 0 at mid-depth — perspective depth is nonlinear; a probe
 * that fails latches ERROR as state, never throws; an Absent probe
 * carries NO XrResult code (has_xr_result == 0) because no native
 * probe ran; no native session / swapchain / controller-profile /
 * loader symbol exists here — bridge step 2 is device-gated.
 * Flat views are two independent value copies (cycle 72): unlike
 * the trunk's shared-instance `flatEyeViews`, mutating one C
 * LpXrEyeView can never move the other — T6 proves it.
 * No Cardboard / GVR anywhere.
 * Cycle 73: T12 pins the scaled-yaw normalisation check (the
 * trunk's (0,0,0,2) test does not expose a missing normalisation
 * on non-zero xyz — a scaled yaw does); T13 pins the
 * OpenXrSessionManager recenter / yaw-pitch math (multiply,
 * conjugate, yaw/pitch extraction); T14 pins the no-runtime
 * status shape. No fix was needed: the stub already normalises
 * first (zero-norm -> identity) — the checks prove it.
 */

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <limits>

#include "linkpoint_base.h"

static int failures = 0;

static void check(const char* name, int condition) {
    std::printf("  [%s] %s\n", condition ? "ok" : "FAIL", name);
    if (!condition) failures++;
}

static int near_eq(double a, double b, double tol = 1e-9) {
    return std::fabs(a - b) <= tol;
}

static void check_vec(const char* name, const double expected[3],
                      const double actual[3]) {
    char buf[128];
    std::snprintf(buf, sizeof(buf), "%s == (%.6f, %.6f, %.6f)", name,
                  expected[0], expected[1], expected[2]);
    check(buf, near_eq(expected[0], actual[0]) &&
                   near_eq(expected[1], actual[1]) &&
                   near_eq(expected[2], actual[2]));
}

static int vec_equal(const double a[3], const double b[3]) {
    return near_eq(a[0], b[0]) && near_eq(a[1], b[1]) &&
           near_eq(a[2], b[2]);
}

/* --- Probe callbacks for the controller tests. --- */
static LpXrProbeResult xr_probe_present(void* ctx) {
    LpXrProbeResult r;
    r.kind = LP_XR_PROBE_PRESENT;
    const char* name = static_cast<const char*>(ctx);
    std::strncpy(r.runtime_name, name, sizeof(r.runtime_name) - 1);
    r.runtime_name[sizeof(r.runtime_name) - 1] = '\0';
    r.reason[0] = '\0';
    r.has_xr_result = 0;
    r.xr_result = 0;
    return r;
}

static LpXrProbeResult xr_probe_absent(void* ctx) {
    (void)ctx;
    LpXrProbeResult r;
    r.kind = LP_XR_PROBE_ABSENT;
    r.runtime_name[0] = '\0';
    std::strncpy(r.reason, LP_XR_NO_RUNTIME_REASON,
                 sizeof(r.reason) - 1);
    r.reason[sizeof(r.reason) - 1] = '\0';
    /* An arbitrary native code — the value is carried, never
     * interpreted; no spec constant is asserted here. */
    r.has_xr_result = 1;
    r.xr_result = 123;
    return r;
}

static LpXrProbeResult xr_probe_loader_missing(void* ctx) {
    (void)ctx;
    LpXrProbeResult r;
    r.kind = LP_XR_PROBE_LOADER_MISSING;
    r.runtime_name[0] = '\0';
    std::strncpy(r.reason, "libopenxr_loader.so not found",
                 sizeof(r.reason) - 1);
    r.reason[sizeof(r.reason) - 1] = '\0';
    r.has_xr_result = 0;
    r.xr_result = 0;
    return r;
}

static LpXrProbeResult xr_probe_error(void* ctx) {
    (void)ctx;
    LpXrProbeResult r;
    r.kind = LP_XR_PROBE_ERROR;
    r.runtime_name[0] = '\0';
    std::strncpy(r.reason, "loader segfault", sizeof(r.reason) - 1);
    r.reason[sizeof(r.reason) - 1] = '\0';
    r.has_xr_result = 0;
    r.xr_result = 0;
    return r;
}

/* The shipped stub probe, as a controller probe function. */
static LpXrProbeResult xr_probe_no_runtime(void* ctx) {
    (void)ctx;
    LpXrProbeResult r;
    if (lp_xr_probe_no_runtime(&r) != LP_OK) {
        r.kind = LP_XR_PROBE_ERROR;
        std::strncpy(r.reason, "probe call failed",
                     sizeof(r.reason) - 1);
        r.reason[sizeof(r.reason) - 1] = '\0';
    }
    return r;
}

static LpStatus xr_state(LpXrSessionController* c,
                         LpXrSessionState* out) {
    return lp_xr_controller_state(c, out);
}

int main() {
    LpStatus rc;
    const double identity_q[4] = {0.0, 0.0, 0.0, 1.0};
    const double nan_d = std::numeric_limits<double>::quiet_NaN();

    /* --- T1: identityPoseSplitsEyesAlongRight. --- */
    {
        const double head[3] = {0.0, 0.0, 0.0};
        LpXrEyeView left, right;
        rc = lp_xr_eye_view(head, identity_q, LP_XR_EYE_LEFT,
                            LP_XR_DEFAULT_IPD_METERS, &left);
        check("T1: left rc LP_OK", rc == LP_OK);
        rc = lp_xr_eye_view(head, identity_q, LP_XR_EYE_RIGHT,
                            LP_XR_DEFAULT_IPD_METERS, &right);
        check("T1: right rc LP_OK", rc == LP_OK);
        /* IPD 0.064 -> half 0.032 along +Y (right), left -, right +. */
        const double exp_le[3] = {0.0, -0.032, 0.0};
        const double exp_re[3] = {0.0, 0.032, 0.0};
        const double exp_lt[3] = {1.0, -0.032, 0.0};
        const double exp_rt[3] = {1.0, 0.032, 0.0};
        const double exp_up[3] = {0.0, 0.0, 1.0};
        check_vec("T1: left eye", exp_le, left.eye);
        check_vec("T1: right eye", exp_re, right.eye);
        check_vec("T1: left target (looks +X)", exp_lt, left.target);
        check_vec("T1: right target (looks +X)", exp_rt, right.target);
        check_vec("T1: left up +Z", exp_up, left.up);
        check_vec("T1: right up +Z", exp_up, right.up);
    }

    /* --- T2: ninetyDegreeYawTurnsForwardToPlusY. --- */
    {
        const double s = std::sqrt(2.0) / 2.0;
        const double yaw90[4] = {0.0, 0.0, s, s};
        const double head[3] = {10.0, 20.0, 1.7};
        LpXrEyeView left, right;
        rc = lp_xr_eye_view(head, yaw90, LP_XR_EYE_LEFT,
                            LP_XR_DEFAULT_IPD_METERS, &left);
        check("T2: left rc LP_OK", rc == LP_OK);
        rc = lp_xr_eye_view(head, yaw90, LP_XR_EYE_RIGHT,
                            LP_XR_DEFAULT_IPD_METERS, &right);
        check("T2: right rc LP_OK", rc == LP_OK);
        /* Forward +X -> +Y; right +Y -> -X; left eye is head -
         * half·right. */
        const double exp_le[3] = {10.032, 20.0, 1.7};
        const double exp_re[3] = {9.968, 20.0, 1.7};
        const double exp_lt[3] = {10.032, 21.0, 1.7};
        const double exp_rt[3] = {9.968, 21.0, 1.7};
        const double exp_up[3] = {0.0, 0.0, 1.0};
        check_vec("T2: left eye", exp_le, left.eye);
        check_vec("T2: right eye", exp_re, right.eye);
        check_vec("T2: left target", exp_lt, left.target);
        check_vec("T2: right target", exp_rt, right.target);
        check_vec("T2: left up +Z", exp_up, left.up);
        check_vec("T2: right up +Z", exp_up, right.up);
    }

    /* --- T3: zeroIpdCollapsesBothEyesToHead. --- */
    {
        const double head[3] = {1.0, 2.0, 3.0};
        LpXrEyeView left, right;
        rc = lp_xr_eye_view(head, identity_q, LP_XR_EYE_LEFT, 0.0,
                            &left);
        check("T3: left rc LP_OK", rc == LP_OK);
        rc = lp_xr_eye_view(head, identity_q, LP_XR_EYE_RIGHT, 0.0,
                            &right);
        check("T3: right rc LP_OK", rc == LP_OK);
        check_vec("T3: left eye == head", head, left.eye);
        check_vec("T3: right eye == head", head, right.eye);
        check("T3: left == right at IPD 0",
              vec_equal(left.eye, right.eye) &&
                  vec_equal(left.target, right.target) &&
                  vec_equal(left.up, right.up));
    }

    /* --- T4: nonUnitQuaternionRotatesLikeUnit. --- */
    {
        const double head[3] = {0.0, 0.0, 0.0};
        const double scaled_q[4] = {0.0, 0.0, 0.0, 2.0};
        const double zero_q[4] = {0.0, 0.0, 0.0, 0.0};
        LpXrEyeView scaled, unit, zero;
        rc = lp_xr_eye_view(head, scaled_q, LP_XR_EYE_LEFT,
                            LP_XR_DEFAULT_IPD_METERS, &scaled);
        check("T4: scaled-quat rc LP_OK", rc == LP_OK);
        rc = lp_xr_eye_view(head, identity_q, LP_XR_EYE_LEFT,
                            LP_XR_DEFAULT_IPD_METERS, &unit);
        check("T4: unit-quat rc LP_OK", rc == LP_OK);
        check("T4: (0,0,0,2) == identity after normalise",
              vec_equal(scaled.eye, unit.eye) &&
                  vec_equal(scaled.target, unit.target) &&
                  vec_equal(scaled.up, unit.up));
        rc = lp_xr_eye_view(head, zero_q, LP_XR_EYE_LEFT,
                            LP_XR_DEFAULT_IPD_METERS, &zero);
        check("T4: zero-norm rc LP_OK (identity, not a crash)",
              rc == LP_OK);
        check("T4: zero-norm == identity",
              vec_equal(zero.eye, unit.eye) &&
                  vec_equal(zero.target, unit.target) &&
                  vec_equal(zero.up, unit.up));
    }

    /* --- T5: rotateVectorAgreesWithDirectionFromOnPlusX. --- */
    {
        const double s = std::sqrt(2.0) / 2.0;
        const double yaw90[4] = {0.0, 0.0, s, s};
        const double px[3] = {1.0, 0.0, 0.0};
        const double pz[3] = {0.0, 0.0, 1.0};
        double out[3];
        rc = lp_xr_rotate_vector(yaw90, px, out);
        check("T5: rotate +X rc LP_OK", rc == LP_OK);
        const double exp_y[3] = {0.0, 1.0, 0.0};
        check_vec("T5: 90deg yaw takes +X to +Y", exp_y, out);
        rc = lp_xr_rotate_vector(yaw90, pz, out);
        check("T5: rotate +Z rc LP_OK", rc == LP_OK);
        check_vec("T5: 90deg yaw leaves +Z", pz, out);
    }

    /* --- T12: scaledYawQuaternionNormalises (cycle 73). --- */
    /* The cycle-72 close queued this check: the trunk's non-unit
     * test uses (0,0,0,2), which does NOT expose a missing
     * normalisation on a quaternion with non-zero xyz. A scaled
     * yaw (0,0,2s,2s), s = sin(45deg), DOES: without the
     * normalise-first rule it rotates +X to (-3,4,0) (the bug
     * macOS + Windows both found and fixed in cycle 72); with it,
     * +X goes to (0,1,0) exactly like the unit yaw. */
    {
        const double s = std::sqrt(2.0) / 2.0;
        const double scaled_yaw[4] = {0.0, 0.0, 2.0 * s, 2.0 * s};
        const double px[3] = {1.0, 0.0, 0.0};
        const double pz[3] = {0.0, 0.0, 1.0};
        double out[3];
        rc = lp_xr_rotate_vector(scaled_yaw, px, out);
        check("T12: scaled yaw rc LP_OK", rc == LP_OK);
        const double exp_y[3] = {0.0, 1.0, 0.0};
        check_vec("T12: scaled yaw takes +X to +Y (not (-3,4,0))",
                  exp_y, out);
        rc = lp_xr_rotate_vector(scaled_yaw, pz, out);
        check("T12: scaled yaw +Z rc LP_OK", rc == LP_OK);
        check_vec("T12: scaled yaw leaves +Z", pz, out);
        const double head[3] = {0.0, 0.0, 0.0};
        LpXrEyeView left;
        rc = lp_xr_eye_view(head, scaled_yaw, LP_XR_EYE_LEFT,
                            LP_XR_DEFAULT_IPD_METERS, &left);
        check("T12: eye_view scaled yaw rc LP_OK", rc == LP_OK);
        const double fwd[3] = {left.target[0] - left.eye[0],
                               left.target[1] - left.eye[1],
                               left.target[2] - left.eye[2]};
        check_vec("T12: eye_view scaled yaw forward is +Y", exp_y,
                  fwd);
    }

    /* --- T6: flatEyeViewsAreIdenticalLeftAndRight. --- */
    {
        const double eye[3] = {5.0, 6.0, 7.0};
        const double target[3] = {5.0, 6.0, 6.0};
        const double up[3] = {0.0, 0.0, 1.0};
        LpXrEyeView left, right;
        rc = lp_xr_flat_eye_views(eye, target, up, &left, &right);
        check("T6: flat rc LP_OK", rc == LP_OK);
        check("T6: left == right (one world, two eyes)",
              vec_equal(left.eye, right.eye) &&
                  vec_equal(left.target, right.target) &&
                  vec_equal(left.up, right.up));
        check_vec("T6: left eye == orbit eye", eye, left.eye);
        check_vec("T6: left target == orbit target", target,
                  left.target);
        check_vec("T6: left up == orbit up", up, left.up);
        /* Drift item 1 (cycle 72): the trunk's flatEyeViews returns
         * `view to view` — one shared EyeView instance, so a caller
         * mutating left.eye would mutate right.eye too. C structs
         * are copied by value: lp_xr_flat_eye_views writes the
         * triple into two SEPARATE LpXrEyeView structs, so the two
         * eyes are independent. Prove it — mutate left, right must
         * not move. */
        left.eye[0] += 100.0;
        left.up[2] = -1.0;
        check("T6: left/right are independent copies (mutating left "
              "leaves right)",
              near_eq(right.eye[0], 5.0) && near_eq(right.up[2], 1.0));
        check("T6: mutated left kept its own values",
              near_eq(left.eye[0], 105.0) && near_eq(left.up[2], -1.0));
    }

    /* --- T10: ninetyDegreePitchLooksStraightDown (cycle 72). --- */
    {
        const double s = std::sqrt(2.0) / 2.0;
        const double pitch90[4] = {0.0, s, 0.0, s};
        const double head[3] = {10.0, 20.0, 1.7};
        LpXrEyeView left, right;
        rc = lp_xr_eye_view(head, pitch90, LP_XR_EYE_LEFT,
                            LP_XR_DEFAULT_IPD_METERS, &left);
        check("T10: left rc LP_OK", rc == LP_OK);
        rc = lp_xr_eye_view(head, pitch90, LP_XR_EYE_RIGHT,
                            LP_XR_DEFAULT_IPD_METERS, &right);
        check("T10: right rc LP_OK", rc == LP_OK);
        /* Forward +X -> (0,0,-1) (straight down); up +Z -> (1,0,0);
         * right +Y unchanged; left eye is head - half·right. */
        const double exp_le[3] = {10.0, 19.968, 1.7};
        const double exp_re[3] = {10.0, 20.032, 1.7};
        const double exp_lt[3] = {10.0, 19.968, 0.7};
        const double exp_rt[3] = {10.0, 20.032, 0.7};
        const double exp_up[3] = {1.0, 0.0, 0.0};
        check_vec("T10: left eye", exp_le, left.eye);
        check_vec("T10: right eye", exp_re, right.eye);
        check_vec("T10: left target (straight down)", exp_lt,
                  left.target);
        check_vec("T10: right target (straight down)", exp_rt,
                  right.target);
        check_vec("T10: left up +X", exp_up, left.up);
        check_vec("T10: right up +X", exp_up, right.up);
    }

    /* --- T11: ninetyDegreeRollTiltsUpToMinusY (cycle 72). --- */
    {
        const double s = std::sqrt(2.0) / 2.0;
        const double roll90[4] = {s, 0.0, 0.0, s};
        const double head[3] = {10.0, 20.0, 1.7};
        LpXrEyeView left, right;
        rc = lp_xr_eye_view(head, roll90, LP_XR_EYE_LEFT,
                            LP_XR_DEFAULT_IPD_METERS, &left);
        check("T11: left rc LP_OK", rc == LP_OK);
        rc = lp_xr_eye_view(head, roll90, LP_XR_EYE_RIGHT,
                            LP_XR_DEFAULT_IPD_METERS, &right);
        check("T11: right rc LP_OK", rc == LP_OK);
        /* Forward +X unchanged; up +Z -> (0,-1,0); right +Y ->
         * (0,0,1); left eye is head - half·right. */
        const double exp_le[3] = {10.0, 20.0, 1.668};
        const double exp_re[3] = {10.0, 20.0, 1.732};
        const double exp_lt[3] = {11.0, 20.0, 1.668};
        const double exp_rt[3] = {11.0, 20.0, 1.732};
        const double exp_up[3] = {0.0, -1.0, 0.0};
        check_vec("T11: left eye", exp_le, left.eye);
        check_vec("T11: right eye", exp_re, right.eye);
        check_vec("T11: left target", exp_lt, left.target);
        check_vec("T11: right target", exp_rt, right.target);
        check_vec("T11: left up -Y", exp_up, left.up);
        check_vec("T11: right up -Y", exp_up, right.up);
    }

    /* --- T13: quatMultiplyConjugateAndYawPitch (cycle 73). --- */
    /* The OpenXrSessionManager step-2 math (remote cb2c91d2):
     * recenter sets baseOrientationInv = conjugate(lastRaw) and
     * the live delta is normalize(invBase * raw); every sensor
     * event publishes yaw/pitch from the delta quaternion. */
    {
        const double s = std::sqrt(2.0) / 2.0;
        const double yaw90[4] = {0.0, 0.0, s, s};
        const double identity_q[4] = {0.0, 0.0, 0.0, 1.0};
        const double pitch90[4] = {0.0, s, 0.0, s};
        double out_q[4];
        rc = lp_xr_quat_multiply(yaw90, yaw90, out_q);
        check("T13: multiply rc LP_OK", rc == LP_OK);
        check("T13: yaw90 (x) yaw90 is 180deg yaw (0,0,1,0)",
              near_eq(out_q[0], 0.0) && near_eq(out_q[1], 0.0) &&
                  near_eq(out_q[2], 1.0) &&
                  near_eq(out_q[3], 0.0));
        rc = lp_xr_quat_multiply(yaw90, identity_q, out_q);
        check("T13: multiply by identity is the same quat",
              rc == LP_OK && near_eq(out_q[0], yaw90[0]) &&
                  near_eq(out_q[1], yaw90[1]) &&
                  near_eq(out_q[2], yaw90[2]) &&
                  near_eq(out_q[3], yaw90[3]));
        rc = lp_xr_quat_conjugate(yaw90, out_q);
        check("T13: conjugate rc LP_OK", rc == LP_OK);
        check("T13: conjugate(yaw90) is (0,0,-s,s)",
              near_eq(out_q[0], 0.0) && near_eq(out_q[1], 0.0) &&
                  near_eq(out_q[2], -s) && near_eq(out_q[3], s));
        double conj_q[4];
        rc = lp_xr_quat_conjugate(yaw90, conj_q);
        check("T13: recenter conjugate rc LP_OK", rc == LP_OK);
        rc = lp_xr_quat_multiply(conj_q, yaw90, out_q);
        check("T13: conjugate(q) (x) q is identity (recenter)",
              rc == LP_OK && near_eq(out_q[0], 0.0) &&
                  near_eq(out_q[1], 0.0) &&
                  near_eq(out_q[2], 0.0) &&
                  near_eq(out_q[3], 1.0));
        rc = lp_xr_quat_multiply(nullptr, yaw90, out_q);
        check("T13: multiply NULL -> LP_INVALID_ARGUMENT",
              rc == LP_INVALID_ARGUMENT);
        rc = lp_xr_quat_conjugate(nullptr, out_q);
        check("T13: conjugate NULL -> LP_INVALID_ARGUMENT",
              rc == LP_INVALID_ARGUMENT);
        double yaw_deg = 0.0;
        double pitch_deg = 0.0;
        rc = lp_xr_head_yaw_pitch(yaw90, &yaw_deg, &pitch_deg);
        check("T13: yaw_pitch yaw90 rc LP_OK", rc == LP_OK);
        check("T13: yaw90 yaw is 90deg", near_eq(yaw_deg, 90.0));
        check("T13: yaw90 pitch is 0deg", near_eq(pitch_deg, 0.0));
        rc = lp_xr_head_yaw_pitch(identity_q, &yaw_deg, &pitch_deg);
        check("T13: yaw_pitch identity rc LP_OK", rc == LP_OK);
        check("T13: identity yaw is 0deg", near_eq(yaw_deg, 0.0));
        check("T13: identity pitch is 0deg",
              near_eq(pitch_deg, 0.0));
        rc = lp_xr_head_yaw_pitch(pitch90, &yaw_deg, &pitch_deg);
        check("T13: yaw_pitch pitch90 rc LP_OK", rc == LP_OK);
        /* Gimbal lock: yaw is DEFINED as 0 at pitch +/-90deg
         * (the raw atan2 denominator vanishes there — see the
         * header note — so the stub defines it instead of
         * returning a rounding-dependent 0 or 180). */
        check("T13: pitch90 yaw is 0deg", near_eq(yaw_deg, 0.0));
        check("T13: pitch90 pitch is 90deg",
              near_eq(pitch_deg, 90.0));
        rc = lp_xr_head_yaw_pitch(nullptr, &yaw_deg, &pitch_deg);
        check("T13: yaw_pitch NULL -> LP_INVALID_ARGUMENT",
              rc == LP_INVALID_ARGUMENT);
    }

    /* --- T14: runtimeStatusNoRuntime (cycle 73). --- */
    /* The OpenXrSessionManager status shape with no runtime and
     * no sensor (the Linux case: no phone IMU, no loader staged). */
    {
        LpXrRuntimeStatus st;
        rc = lp_xr_runtime_status_no_runtime(&st);
        check("T14: no-runtime status rc LP_OK", rc == LP_OK);
        check("T14: openxr_detected is 0", st.openxr_detected == 0);
        check("T14: runtime name is the no-runtime reason",
              std::strcmp(st.runtime_name,
                          LP_XR_NO_RUNTIME_REASON) == 0);
        check("T14: has_rotation_sensor is 0 (no Linux IMU)",
              st.has_rotation_sensor == 0);
        check("T14: tracking_active is 0", st.tracking_active == 0);
        check("T14: yaw/pitch are 0",
              st.head_yaw_deg == 0.0f && st.head_pitch_deg == 0.0f);
        rc = lp_xr_runtime_status_no_runtime(nullptr);
        check("T14: NULL -> LP_INVALID_ARGUMENT",
              rc == LP_INVALID_ARGUMENT);
    }

    /* --- T7: symmetricProjectionMapsNearToMinusOneFarToPlusOne. --- */
    {
        double m[16];
        /* 90 deg vertical, aspect 1, near 0.1, far 100. */
        rc = lp_xr_symmetric_projection(3.14159265358979323846 / 2.0,
                                        1.0, 0.1, 100.0, m);
        check("T7: symmetric rc LP_OK", rc == LP_OK);
        check("T7: m[0] == 1.0", near_eq(m[0], 1.0));
        check("T7: m[5] == 1.0", near_eq(m[5], 1.0));
        check("T7: m[2] == 0.0", near_eq(m[2], 0.0));
        check("T7: m[6] == 0.0", near_eq(m[6], 0.0));
        double ndc[3];
        rc = lp_xr_project(m, 0.0, 0.0, -0.1, ndc);
        check("T7: project near rc LP_OK", rc == LP_OK);
        check("T7: near maps to NDC z -1", near_eq(ndc[2], -1.0));
        rc = lp_xr_project(m, 0.0, 0.0, -100.0, ndc);
        check("T7: project far rc LP_OK", rc == LP_OK);
        check("T7: far maps to NDC z +1", near_eq(ndc[2], 1.0));
        rc = lp_xr_project(m, 0.0, 0.0, -1.0, ndc);
        check("T7: project centre rc LP_OK", rc == LP_OK);
        check("T7: centre x stays 0", near_eq(ndc[0], 0.0));
        check("T7: centre y stays 0", near_eq(ndc[1], 0.0));
        /* NDC z is NOT 0 at mid-depth — perspective depth is
         * nonlinear (z = -1 -> 0.8018... here). */
        check("T7: centre z == 0.8018018018018018",
              near_eq(ndc[2], 0.8018018018018018));
        /* The 60 deg flat-world shape: tan(30 deg) on a unit near
         * plane. */
        double flat[16];
        rc = lp_xr_symmetric_projection(
            60.0 * 3.14159265358979323846 / 180.0, 16.0 / 9.0, 0.1,
            1000.0, flat);
        check("T7: flat 60deg rc LP_OK", rc == LP_OK);
        check("T7: flat m[0] == 1/tan(30deg)/(16/9)",
              near_eq(flat[0], 1.0 / std::tan(30.0 *
                                             3.14159265358979323846 /
                                             180.0) /
                                 (16.0 / 9.0)));
        check("T7: flat m[5] == 1/tan(30deg)",
              near_eq(flat[5], 1.0 / std::tan(30.0 *
                                             3.14159265358979323846 /
                                             180.0)));
    }

    /* --- T8: asymmetricFovMapsFrustumEdgesToNdcEdges. --- */
    {
        LpXrFov fov;
        const double deg = 3.14159265358979323846 / 180.0;
        fov.angle_left = -30.0 * deg;
        fov.angle_right = 20.0 * deg;
        fov.angle_up = 45.0 * deg;
        fov.angle_down = -45.0 * deg;
        double m[16];
        rc = lp_xr_fov_to_projection(&fov, 0.1, 100.0, m);
        check("T8: fov rc LP_OK", rc == LP_OK);
        check("T8: asymmetric frustum shifts the centre (m[2] != 0)",
              m[2] != 0.0);
        const double near = 0.1;
        double ndc[3];
        rc = lp_xr_project(m, near * std::tan(-30.0 * deg), 0.0, -near,
                           ndc);
        check("T8: left plane rc LP_OK", rc == LP_OK);
        check("T8: left plane at near -> NDC x -1",
              near_eq(ndc[0], -1.0));
        rc = lp_xr_project(m, near * std::tan(20.0 * deg), 0.0, -near,
                           ndc);
        check("T8: right plane rc LP_OK", rc == LP_OK);
        check("T8: right plane at near -> NDC x +1",
              near_eq(ndc[0], 1.0));
        rc = lp_xr_project(m, 0.0, near * std::tan(45.0 * deg), -near,
                           ndc);
        check("T8: top plane rc LP_OK", rc == LP_OK);
        check("T8: top plane at near -> NDC y +1",
              near_eq(ndc[1], 1.0));
        rc = lp_xr_project(m, 0.0, near * std::tan(-45.0 * deg), -near,
                           ndc);
        check("T8: bottom plane rc LP_OK", rc == LP_OK);
        check("T8: bottom plane at near -> NDC y -1",
              near_eq(ndc[1], -1.0));
    }

    /* --- T9: invalid inputs -> LP_INVALID_ARGUMENT. --- */
    {
        const double head[3] = {0.0, 0.0, 0.0};
        const double nan_head[3] = {0.0, nan_d, 0.0};
        const double nan_q[4] = {0.0, 0.0, nan_d, 1.0};
        LpXrEyeView view;
        double out3[3];
        double out16[16];
        LpXrFov fov = {-0.5, 0.5, 0.5, -0.5};
        LpXrProbeResult probe_out;
        LpXrSessionController* c = nullptr;
        rc = lp_xr_eye_view(head, identity_q, LP_XR_EYE_LEFT, -0.01,
                            &view);
        check("T9: negative IPD -> LP_INVALID_ARGUMENT",
              rc == LP_INVALID_ARGUMENT);
        rc = lp_xr_eye_view(nan_head, identity_q, LP_XR_EYE_LEFT,
                            LP_XR_DEFAULT_IPD_METERS, &view);
        check("T9: NaN head -> LP_INVALID_ARGUMENT",
              rc == LP_INVALID_ARGUMENT);
        rc = lp_xr_eye_view(head, nan_q, LP_XR_EYE_LEFT,
                            LP_XR_DEFAULT_IPD_METERS, &view);
        check("T9: NaN quaternion -> LP_INVALID_ARGUMENT",
              rc == LP_INVALID_ARGUMENT);
        rc = lp_xr_eye_view(head, identity_q,
                            static_cast<LpXrEye>(7),
                            LP_XR_DEFAULT_IPD_METERS, &view);
        check("T9: bogus eye enum -> LP_INVALID_ARGUMENT",
              rc == LP_INVALID_ARGUMENT);
        rc = lp_xr_eye_view(head, identity_q, LP_XR_EYE_LEFT,
                            LP_XR_DEFAULT_IPD_METERS, nullptr);
        check("T9: NULL out -> LP_INVALID_ARGUMENT",
              rc == LP_INVALID_ARGUMENT);
        rc = lp_xr_rotate_vector(nullptr, head, out3);
        check("T9: rotate NULL q -> LP_INVALID_ARGUMENT",
              rc == LP_INVALID_ARGUMENT);
        rc = lp_xr_flat_eye_views(nullptr, head, head, &view, &view);
        check("T9: flat NULL eye -> LP_INVALID_ARGUMENT",
              rc == LP_INVALID_ARGUMENT);
        rc = lp_xr_fov_to_projection(&fov, 0.0, 100.0, out16);
        check("T9: near 0 -> LP_INVALID_ARGUMENT",
              rc == LP_INVALID_ARGUMENT);
        rc = lp_xr_fov_to_projection(&fov, 0.1, 0.1, out16);
        check("T9: far == near -> LP_INVALID_ARGUMENT",
              rc == LP_INVALID_ARGUMENT);
        LpXrFov inverted = {0.5, -0.5, 0.5, -0.5};
        rc = lp_xr_fov_to_projection(&inverted, 0.1, 100.0, out16);
        check("T9: inverted FOV -> LP_INVALID_ARGUMENT",
              rc == LP_INVALID_ARGUMENT);
        rc = lp_xr_fov_to_projection(nullptr, 0.1, 100.0, out16);
        check("T9: NULL fov -> LP_INVALID_ARGUMENT",
              rc == LP_INVALID_ARGUMENT);
        rc = lp_xr_symmetric_projection(0.0, 1.0, 0.1, 100.0, out16);
        check("T9: vertical FOV 0 -> LP_INVALID_ARGUMENT",
              rc == LP_INVALID_ARGUMENT);
        rc = lp_xr_symmetric_projection(1.0, 0.0, 0.1, 100.0, out16);
        check("T9: aspect 0 -> LP_INVALID_ARGUMENT",
              rc == LP_INVALID_ARGUMENT);
        rc = lp_xr_symmetric_projection(1.0, 1.0, 0.1, 100.0, nullptr);
        check("T9: symmetric NULL out -> LP_INVALID_ARGUMENT",
              rc == LP_INVALID_ARGUMENT);
        const double zero_m[16] = {0.0};
        rc = lp_xr_project(zero_m, 0.0, 0.0, -1.0, out3);
        check("T9: projection w == 0 -> LP_INVALID_ARGUMENT",
              rc == LP_INVALID_ARGUMENT);
        rc = lp_xr_probe_no_runtime(nullptr);
        check("T9: probe NULL out -> LP_INVALID_ARGUMENT",
              rc == LP_INVALID_ARGUMENT);
        rc = lp_xr_controller_create(nullptr, nullptr, &c);
        check("T9: create NULL probe -> LP_INVALID_ARGUMENT",
              rc == LP_INVALID_ARGUMENT);
        rc = lp_xr_controller_create(xr_probe_present,
                                     (void*)"Mock XR Runtime", nullptr);
        check("T9: create NULL out -> LP_INVALID_ARGUMENT",
              rc == LP_INVALID_ARGUMENT);
        (void)probe_out;
    }

    /* --- S1: happyPathRunsTheFullGraph. --- */
    {
        LpXrSessionController* c = nullptr;
        rc = lp_xr_controller_create(xr_probe_present,
                                     (void*)"Mock XR Runtime", &c);
        check("S1: create rc LP_OK", rc == LP_OK);
        LpXrSessionState state = LP_XR_STATE_ERROR;
        rc = xr_state(c, &state);
        check("S1: starts IDLE", rc == LP_OK &&
                                     state == LP_XR_STATE_IDLE);
        rc = lp_xr_controller_probe_runtime(c);
        check("S1: probe rc LP_OK", rc == LP_OK);
        rc = xr_state(c, &state);
        check("S1: probe lands READY",
              rc == LP_OK && state == LP_XR_STATE_READY);
        char name[256];
        rc = lp_xr_controller_runtime_name(c, name, sizeof(name));
        check("S1: runtime name is Mock XR Runtime",
              rc == LP_OK &&
                  std::strcmp(name, "Mock XR Runtime") == 0);
        rc = lp_xr_controller_begin_session(c);
        check("S1: begin rc LP_OK", rc == LP_OK);
        rc = xr_state(c, &state);
        check("S1: begin lands SESSION_RUNNING",
              rc == LP_OK && state == LP_XR_STATE_SESSION_RUNNING);
        rc = lp_xr_controller_end_session(c);
        check("S1: end rc LP_OK", rc == LP_OK);
        rc = xr_state(c, &state);
        check("S1: end lands SESSION_STOPPED",
              rc == LP_OK && state == LP_XR_STATE_SESSION_STOPPED);
        rc = lp_xr_controller_reset(c);
        check("S1: reset rc LP_OK", rc == LP_OK);
        rc = xr_state(c, &state);
        check("S1: reset lands IDLE",
              rc == LP_OK && state == LP_XR_STATE_IDLE);
        rc = lp_xr_controller_runtime_name(c, name, sizeof(name));
        check("S1: reset clears runtime name",
              rc == LP_OK && name[0] == '\0');
        char err[512];
        rc = lp_xr_controller_last_error(c, err, sizeof(err));
        check("S1: reset clears last error",
              rc == LP_OK && err[0] == '\0');
        rc = lp_xr_controller_destroy(c);
        check("S1: destroy rc LP_OK", rc == LP_OK);
    }

    /* --- S2: absentProbeLandsNoRuntimeAndResets. --- */
    {
        LpXrSessionController* c = nullptr;
        rc = lp_xr_controller_create(xr_probe_absent, nullptr, &c);
        check("S2: create rc LP_OK", rc == LP_OK);
        rc = lp_xr_controller_probe_runtime(c);
        check("S2: probe rc LP_OK", rc == LP_OK);
        LpXrSessionState state = LP_XR_STATE_ERROR;
        rc = xr_state(c, &state);
        check("S2: absent probe lands NO_RUNTIME",
              rc == LP_OK && state == LP_XR_STATE_NO_RUNTIME);
        char name[256];
        rc = lp_xr_controller_runtime_name(c, name, sizeof(name));
        check("S2: no runtime name after Absent",
              rc == LP_OK && name[0] == '\0');
        rc = lp_xr_controller_begin_session(c);
        check("S2: begin from NO_RUNTIME -> LP_ILLEGAL_STATE",
              rc == LP_ILLEGAL_STATE);
        rc = lp_xr_controller_reset(c);
        check("S2: reset rc LP_OK", rc == LP_OK);
        rc = xr_state(c, &state);
        check("S2: reset lands IDLE",
              rc == LP_OK && state == LP_XR_STATE_IDLE);
        rc = lp_xr_controller_destroy(c);
        check("S2: destroy rc LP_OK", rc == LP_OK);
    }

    /* --- S3: loaderMissingLandsNoRuntime. --- */
    {
        LpXrSessionController* c = nullptr;
        rc = lp_xr_controller_create(xr_probe_loader_missing, nullptr,
                                     &c);
        check("S3: create rc LP_OK", rc == LP_OK);
        rc = lp_xr_controller_probe_runtime(c);
        check("S3: probe rc LP_OK", rc == LP_OK);
        LpXrSessionState state = LP_XR_STATE_ERROR;
        rc = xr_state(c, &state);
        check("S3: loader-missing lands NO_RUNTIME",
              rc == LP_OK && state == LP_XR_STATE_NO_RUNTIME);
        rc = lp_xr_controller_reset(c);
        check("S3: reset rc LP_OK", rc == LP_OK);
        rc = xr_state(c, &state);
        check("S3: reset lands IDLE",
              rc == LP_OK && state == LP_XR_STATE_IDLE);
        rc = lp_xr_controller_destroy(c);
        check("S3: destroy rc LP_OK", rc == LP_OK);
    }

    /* --- S4: throwingProbeLatchesErrorInsteadOfPropagating. --- */
    {
        LpXrSessionController* c = nullptr;
        rc = lp_xr_controller_create(xr_probe_error, nullptr, &c);
        check("S4: create rc LP_OK", rc == LP_OK);
        rc = lp_xr_controller_probe_runtime(c);
        check("S4: probe rc LP_OK (latched, not propagated)",
              rc == LP_OK);
        LpXrSessionState state = LP_XR_STATE_IDLE;
        rc = xr_state(c, &state);
        check("S4: error probe latches ERROR",
              rc == LP_OK && state == LP_XR_STATE_ERROR);
        char err[512];
        rc = lp_xr_controller_last_error(c, err, sizeof(err));
        check("S4: last error is the probe failure",
              rc == LP_OK && std::strcmp(err, "loader segfault") == 0);
        rc = lp_xr_controller_reset(c);
        check("S4: reset rc LP_OK", rc == LP_OK);
        rc = xr_state(c, &state);
        check("S4: reset lands IDLE",
              rc == LP_OK && state == LP_XR_STATE_IDLE);
        rc = lp_xr_controller_last_error(c, err, sizeof(err));
        check("S4: reset clears last error",
              rc == LP_OK && err[0] == '\0');
        rc = lp_xr_controller_destroy(c);
        check("S4: destroy rc LP_OK", rc == LP_OK);
    }

    /* --- S5: illegalTransitionsThrow (LP_ILLEGAL_STATE). --- */
    {
        LpXrSessionController* c = nullptr;
        rc = lp_xr_controller_create(xr_probe_present,
                                     (void*)"Test Runtime", &c);
        check("S5: create rc LP_OK", rc == LP_OK);
        rc = lp_xr_controller_begin_session(c);
        check("S5: begin from IDLE -> LP_ILLEGAL_STATE",
              rc == LP_ILLEGAL_STATE);
        rc = lp_xr_controller_end_session(c);
        check("S5: end from IDLE -> LP_ILLEGAL_STATE",
              rc == LP_ILLEGAL_STATE);
        rc = lp_xr_controller_reset(c);
        check("S5: reset from IDLE -> LP_ILLEGAL_STATE",
              rc == LP_ILLEGAL_STATE);
        rc = lp_xr_controller_probe_runtime(c);
        check("S5: probe from IDLE rc LP_OK", rc == LP_OK);
        LpXrSessionState state = LP_XR_STATE_ERROR;
        rc = xr_state(c, &state);
        check("S5: probe lands READY",
              rc == LP_OK && state == LP_XR_STATE_READY);
        rc = lp_xr_controller_probe_runtime(c);
        check("S5: probe from READY -> LP_ILLEGAL_STATE",
              rc == LP_ILLEGAL_STATE);
        rc = lp_xr_controller_end_session(c);
        check("S5: end from READY -> LP_ILLEGAL_STATE",
              rc == LP_ILLEGAL_STATE);
        rc = lp_xr_controller_reset(c);
        check("S5: reset from READY -> LP_ILLEGAL_STATE",
              rc == LP_ILLEGAL_STATE);
        rc = lp_xr_controller_begin_session(c);
        check("S5: begin from READY rc LP_OK", rc == LP_OK);
        rc = lp_xr_controller_begin_session(c);
        check("S5: begin from RUNNING -> LP_ILLEGAL_STATE",
              rc == LP_ILLEGAL_STATE);
        rc = lp_xr_controller_probe_runtime(c);
        check("S5: probe from RUNNING -> LP_ILLEGAL_STATE",
              rc == LP_ILLEGAL_STATE);
        rc = lp_xr_controller_reset(c);
        check("S5: reset from RUNNING -> LP_ILLEGAL_STATE",
              rc == LP_ILLEGAL_STATE);
        rc = lp_xr_controller_end_session(c);
        check("S5: end from RUNNING rc LP_OK", rc == LP_OK);
        rc = lp_xr_controller_probe_runtime(c);
        check("S5: probe from STOPPED -> LP_ILLEGAL_STATE",
              rc == LP_ILLEGAL_STATE);
        rc = lp_xr_controller_begin_session(c);
        check("S5: begin from STOPPED -> LP_ILLEGAL_STATE",
              rc == LP_ILLEGAL_STATE);
        rc = lp_xr_controller_destroy(c);
        check("S5: destroy rc LP_OK", rc == LP_OK);
        /* NULL-handle validation. */
        LpXrSessionState st = LP_XR_STATE_IDLE;
        rc = lp_xr_controller_state(nullptr, &st);
        check("S5: state NULL handle -> LP_INVALID_ARGUMENT",
              rc == LP_INVALID_ARGUMENT);
        rc = lp_xr_controller_probe_runtime(nullptr);
        check("S5: probe NULL handle -> LP_INVALID_ARGUMENT",
              rc == LP_INVALID_ARGUMENT);
        rc = lp_xr_controller_begin_session(nullptr);
        check("S5: begin NULL handle -> LP_INVALID_ARGUMENT",
              rc == LP_INVALID_ARGUMENT);
        rc = lp_xr_controller_end_session(nullptr);
        check("S5: end NULL handle -> LP_INVALID_ARGUMENT",
              rc == LP_INVALID_ARGUMENT);
        rc = lp_xr_controller_reset(nullptr);
        check("S5: reset NULL handle -> LP_INVALID_ARGUMENT",
              rc == LP_INVALID_ARGUMENT);
        char buf[64];
        rc = lp_xr_controller_runtime_name(nullptr, buf, sizeof(buf));
        check("S5: runtime_name NULL handle -> LP_INVALID_ARGUMENT",
              rc == LP_INVALID_ARGUMENT);
        rc = lp_xr_controller_last_error(nullptr, buf, sizeof(buf));
        check("S5: last_error NULL handle -> LP_INVALID_ARGUMENT",
              rc == LP_INVALID_ARGUMENT);
        rc = lp_xr_controller_destroy(nullptr);
        check("S5: destroy NULL is a no-op LP_OK", rc == LP_OK);
    }

    /* --- S6: noRuntimeProbeDegradesHonestly. --- */
    {
        LpXrProbeResult result;
        rc = lp_xr_probe_no_runtime(&result);
        check("S6: probe rc LP_OK", rc == LP_OK);
        check("S6: kind is ABSENT",
              result.kind == LP_XR_PROBE_ABSENT);
        check("S6: reason is the oracle's line",
              std::strcmp(result.reason, LP_XR_NO_RUNTIME_REASON) == 0);
        check("S6: no XrResult code invented (has_xr_result == 0)",
              result.has_xr_result == 0);
    }

    /* --- S7: presentProbeResultCarriesRuntimeName. --- */
    {
        LpXrSessionController* c = nullptr;
        rc = lp_xr_controller_create(xr_probe_present,
                                     (void*)"Quest Link", &c);
        check("S7: create rc LP_OK", rc == LP_OK);
        rc = lp_xr_controller_probe_runtime(c);
        check("S7: probe rc LP_OK", rc == LP_OK);
        LpXrSessionState state = LP_XR_STATE_ERROR;
        rc = xr_state(c, &state);
        check("S7: present probe lands READY",
              rc == LP_OK && state == LP_XR_STATE_READY);
        char name[256];
        rc = lp_xr_controller_runtime_name(c, name, sizeof(name));
        check("S7: runtime name carried through",
              rc == LP_OK && std::strcmp(name, "Quest Link") == 0);
        rc = lp_xr_controller_destroy(c);
        check("S7: destroy rc LP_OK", rc == LP_OK);
    }

    /* --- S8: the shipped stub probe drives the controller too. --- */
    {
        LpXrSessionController* c = nullptr;
        rc = lp_xr_controller_create(xr_probe_no_runtime, nullptr, &c);
        check("S8: create rc LP_OK", rc == LP_OK);
        rc = lp_xr_controller_probe_runtime(c);
        check("S8: probe rc LP_OK", rc == LP_OK);
        LpXrSessionState state = LP_XR_STATE_ERROR;
        rc = xr_state(c, &state);
        check("S8: no-runtime probe lands NO_RUNTIME",
              rc == LP_OK && state == LP_XR_STATE_NO_RUNTIME);
        rc = lp_xr_controller_reset(c);
        check("S8: reset rc LP_OK", rc == LP_OK);
        rc = xr_state(c, &state);
        check("S8: reset lands IDLE",
              rc == LP_OK && state == LP_XR_STATE_IDLE);
        rc = lp_xr_controller_destroy(c);
        check("S8: destroy rc LP_OK", rc == LP_OK);
    }

    /* --- Constants: the pinned seam facts. --- */
    check("C1: default IPD 0.064 m (fallback only)",
          near_eq(LP_XR_DEFAULT_IPD_METERS, 0.064));
    check("C2: loader version 1.1.65",
          std::strcmp(LP_XR_LOADER_VERSION, "1.1.65") == 0);
    check("C3: flat vertical FOV 60 degrees",
          near_eq(LP_XR_FLAT_VERTICAL_FOV_DEGREES, 60.0));
    check("C4: graphics binding is Vulkan",
          lp_xr_graphics_binding() == LP_XR_GRAPHICS_BINDING_VULKAN);
    check("C5: reference space is LOCAL",
          lp_xr_reference_space() == LP_XR_REFERENCE_SPACE_LOCAL);
    check("C6: no-runtime reason string",
          std::strcmp(LP_XR_NO_RUNTIME_REASON,
                      "No XR runtime found on this device") == 0);

    std::printf("xr_seam_harness: %s (%d failures)\n",
                failures == 0 ? "PASS" : "FAIL", failures);
    return failures == 0 ? 0 : 1;
}
