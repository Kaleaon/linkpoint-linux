/*
 * director_harness — non-Qt check of the linkpoint-base C ABI
 * Director surface (design section 14, U-66; mirror cycle 33):
 * the keyframed machinima camera — track model, Catmull-Rom
 * sampler, pace model, playback constants, lock targets, roll-aware
 * lookAt, orbit controller, 'linkpoint-director' v1 persistence,
 * and the session playback machine.
 *
 * SPDX-License-Identifier: MIT
 *
 * Calls every lp_director_* / lp_camera_look_at* / lp_camera_roll_of /
 * lp_camera_with_roll / lp_camera_forward / lp_orbit_* declaration in
 * include/linkpoint_base.h against the labelled stub and reports what
 * each returns. The mapping is pinned from linkpoint-base (read-only,
 * do not modify it):
 *   core/scene/Director.kt — DirectorTrack / DirectorKeyframe /
 *     DirectorLockTarget, DirectorFormat, DirectorLens, validation,
 *     pace model (D66.1-D66.24)
 *   core/scene/DirectorSampler.kt — Catmull-Rom on segment-local u +
 *     straight lines; canonical vector (5, 11.25, 0)
 *   core/scene/DirectorPlayback.kt — idle -> 2 s delay -> playing ->
 *     last view held 1 s -> idle; lock smoothing 0.15 s
 *   core/scene/DirectorPersistence.kt — 'linkpoint-director' v1 LLSD
 *   core/scene/OrbitCamera.kt — pure orbit/dolly/pan controller
 *   core/scene/Camera.kt — roll-aware lookAt + withRoll + rollRadians
 *   core/scene/DirectorClock.kt — DirectorFrameClock
 *   core/scene/AvatarSkeleton.kt — joint rest offsets (chain sums)
 *   Landing record: linkpoint-base remote main 63b2ca34 (local
 *     de2298c, tree ea642a77; WORK-QUEUE.md:2416-2488); targeted
 *     85/85; LIVE-LEG-OK vs local OpenSim.
 *   The trunk tests reproduced below with the same names in the
 *   check labels: DirectorTest (validation, pace, sampler, frame
 *   clock, persistence, roll, orbit, lock targets) and
 *   DirectorPlaybackTest (state machine — session functions here,
 *   so only the constants + frame clock are probed; the machine
 *   itself is a session-honesty section).
 *
 * The PURE functions (catmull_rom, nlerp, sample_at, segment_length,
 * total_duration, segment_count, mean_speed, is_stop_segment,
 * validate, pace_*, lock_*, format_*, frame_index, frame_presentation,
 * look_at*, roll_of, with_roll, forward, orbit_*, track_to_text,
 * track_from_text) are computed by the stub — pure math over their
 * inputs, the same standing as the lp_water_fog_* pure functions —
 * so the harness checks the trunk goldens against them (the trunk's
 * tolerances: 1e-3 for vectors, 1e-4 for quaternions, 1e-9 for
 * times/durations). The SESSION functions (set_track,
 * get/set_track_text, play, stop, end_for_teleport, scrub_to, resume,
 * set_live_lock, tick, frame_index_at, resolve_lock) fail honestly
 * with LP_NOT_LINKED against the stub; playback_state echoes IDLE
 * and track_time echoes 0.0 (the viewer defaults — no playback
 * exists without the base). A caller that mistakes the stub's
 * sampler for a live Director is still wrong about every frame: no
 * track is ever stored, no camera ever moves, and no playback ever
 * runs through this surface.
 *
 * Against the real linkpoint-base.so (once the base exports the ABI)
 * the same binary shape exercises the real surface; run it then after
 * a login against the local OpenSim (http://127.0.0.1:9000/):
 *   L1 publish + scrub leg: publish the standard track, scrub to
 *     4.5 s, the sampled view is (5, 11.25, 0); capture appends a
 *     keyframe at 4.5 s; play moves the camera along the track live;
 *     AgentUpdate camera centre follows the playback camera on the
 *     wire; stop returns the camera to its pre-play view.
 *   L2 lock leg: a lock on the self avatar's head steers the camera
 *     at the avatar live; a teleport session ends playback.
 *   L3 persistence leg: the track round-trips through the
 *     per-account file under ~/.config/linkpoint/.
 *
 * Traps this harness pins (do not "fix" them): positions are GLOBAL
 * (D66.1) — region coordinates are never stored; the last keyframe's
 * duration is ignored (totalDuration sums traversal only); a segment's
 * duration IS the time to the next keyframe (D66.23); a time edit
 * moves only that keyframe (D66.20); addKeyframe places at the
 * keyframe's own time (D66.24); the lock steers rotation only
 * (D66.4); a missing lock target plays free, never aborts; the
 * frame clock repeats late frames (never skips); roll never changes
 * the forward direction; there is NO encoder symbol (ffmpeg is
 * user-supplied, never shipped), NO transport symbol, NO grid-send
 * symbol — the track/playback state never leaves the machine.
 */
#include <cmath>
#include <cstdio>
#include <cstring>

#include "linkpoint_base.h"

static int failures = 0;

static void check(const char* name, int condition) {
    std::printf("  [%s] %s\n", condition ? "ok" : "FAIL", name);
    if (!condition) failures++;
}

static int neard(double got, double want, double tol) {
    return std::fabs(got - want) < tol;
}

static int nearf(float got, float want, float tol) {
    return std::fabs(got - want) < tol;
}

static int vec3_near(const float got[3], const float want[3], float tol) {
    return nearf(got[0], want[0], tol) && nearf(got[1], want[1], tol) &&
           nearf(got[2], want[2], tol);
}

static int quat_near(const float got[4], const float want[4], float tol) {
    return nearf(got[0], want[0], tol) && nearf(got[1], want[1], tol) &&
           nearf(got[2], want[2], tol) && nearf(got[3], want[3], tol);
}

/* The trunk test's ids. */
static const char* kAvatarId = "11111111-2222-3333-4444-555555555555";
static const char* kObjectId = "22222222-3333-4444-5555-666666666666";

/* Copies a 36-char UUID into a 37-byte field WITH its NUL: a plain
 * strncpy(..., 36) of a 36-char id leaves the terminator unset on an
 * uninitialised struct, and the serializer then reads past the id. */
static void copy_uuid(char* dst, const char* src) {
    std::strncpy(dst, src, 36);
    dst[36] = '\0';
}

/* One keyframe: the view at `time` — position (GLOBAL), facing +X,
 * default fov, 3 s to the next unless told otherwise (DirectorTest.kf). */
static void make_kf(LpDirectorKeyframe& kf, const char* id, double time,
                    float x, float y, double duration = 3.0,
                    int stop = 0, const LpDirectorLockTarget* lock = nullptr) {
    std::memset(&kf, 0, sizeof(kf));
    std::strncpy(kf.id, id, sizeof(kf.id) - 1);
    kf.time_seconds = time;
    kf.position[0] = x; kf.position[1] = y; kf.position[2] = 0.0f;
    float eye[3] = {x, y, 0.0f};
    float target[3] = {x + 1.0f, y, 0.0f};
    lp_camera_look_at(eye, target, kf.rotation);
    kf.fov_radians = LP_DIRECTOR_DEFAULT_FOV_RADIANS;
    kf.duration_seconds = duration;
    kf.stop = stop;
    kf.has_lock = lock != nullptr ? 1 : 0;
    if (lock != nullptr) kf.lock = *lock;
}

/* The trunk test's standard track: (0,0,0) -> (0,10,0) -> (10,10,0) ->
 * (10,0,0), facing +X, 3 s apart. */
static void make_standard_track(LpDirectorTrack& track,
                                LpDirectorKeyframe kfs[4],
                                int curve = LP_DIRECTOR_CATMULL_ROM,
                                int stop_at1 = 0) {
    make_kf(kfs[0], "00000000-0000-4000-8000-000000000001", 0.0, 0.0f, 0.0f);
    make_kf(kfs[1], "00000000-0000-4000-8000-000000000002", 3.0, 0.0f, 10.0f,
            3.0, stop_at1);
    make_kf(kfs[2], "00000000-0000-4000-8000-000000000003", 6.0, 10.0f, 10.0f);
    make_kf(kfs[3], "00000000-0000-4000-8000-000000000004", 9.0, 10.0f, 0.0f,
            0.0);
    std::memset(&track, 0, sizeof(track));
    std::strncpy(track.name, "Test", sizeof(track.name) - 1);
    track.keyframes = kfs;
    track.keyframe_count = 4;
    track.curve = curve;
    track.even_speed = 0;
    track.smooth_start_end = 0;
    track.format = LP_DIRECTOR_FORMAT_16_9;
    track.lens.has_aperture = 0;
    track.lens.focus_mode = LP_DIRECTOR_FOCUS_LOCK_TARGET;
    track.lens.has_focus_distance = 0;
    track.isolation.mode = LP_DIRECTOR_ISOLATION_EVERYTHING;
    track.isolation.target_count = 0;
    track.isolation.background = LP_DIRECTOR_BACKGROUND_LIVE;
    std::strncpy(track.isolation.key_color, LP_DIRECTOR_KEY_COLOR_DEFAULT,
                 sizeof(track.isolation.key_color) - 1);
}

/* Rebuilds a track from edited times/durations (pace results). */
static void rebuild_track(const LpDirectorTrack& src,
                          const double* times, const double* durations,
                          LpDirectorKeyframe* buf, LpDirectorTrack& out) {
    for (int i = 0; i < src.keyframe_count; i++) {
        buf[i] = src.keyframes[i];
        buf[i].time_seconds = times[i];
        buf[i].duration_seconds = durations[i];
    }
    out = src;
    out.keyframes = buf;
    out.keyframe_count = src.keyframe_count;
}

/* Lock resolver for the sampler tests: mode 0 resolves the avatar
 * target to (100,100,100); mode 1 never resolves (target gone). */
struct ResolverCtx {
    int mode;
};
static int test_resolver(const LpDirectorLockTarget* target, void* ctx,
                         float out_pos[3]) {
    (void)target;
    ResolverCtx* c = static_cast<ResolverCtx*>(ctx);
    if (c->mode == 1) return 1;
    out_pos[0] = 100.0f; out_pos[1] = 100.0f; out_pos[2] = 100.0f;
    return 0;
}

/* Replaces the first occurrence of `from` with `to` in buf (lengths
 * may differ); returns 1 when `from` was not found. */
static int replace_once(char* buf, size_t buf_len, const char* from,
                        const char* to) {
    char* at = std::strstr(buf, from);
    if (at == nullptr) return 1;
    size_t flen = std::strlen(from), tlen = std::strlen(to);
    size_t tail = std::strlen(at + flen) + 1;
    if (static_cast<size_t>(at - buf) + tlen + tail > buf_len) return 1;
    std::memmove(at + tlen, at + flen, tail);
    std::memcpy(at, to, tlen);
    return 0;
}

int main() {
    std::printf("director_harness: U-66 Director vs stub\n");

    std::printf("constants:\n");
    check("FORMAT is linkpoint-director",
          std::strcmp(LP_DIRECTOR_FORMAT, "linkpoint-director") == 0);
    check("VERSION is 1", LP_DIRECTOR_VERSION == 1);
    check("DEFAULT_SEGMENT_SECONDS is 3.0",
          neard(LP_DIRECTOR_DEFAULT_SEGMENT_SECONDS, 3.0, 1e-9));
    check("DEFAULT_START_DELAY_MS is 2000",
          LP_DIRECTOR_DEFAULT_START_DELAY_MS == 2000L);
    check("END_HOLD_MS is 1000", LP_DIRECTOR_END_HOLD_MS == 1000L);
    check("LOCK_SMOOTHING_SECONDS is 0.15",
          neard(LP_DIRECTOR_LOCK_SMOOTHING_SECONDS, 0.15, 1e-9));
    check("DEFAULT_FOCUS_DISTANCE_METRES is 10.0",
          nearf(LP_DIRECTOR_DEFAULT_FOCUS_DISTANCE_METRES, 10.0f, 1e-6f));
    check("MIN_FOV_RADIANS is 30 degrees",
          nearf(LP_DIRECTOR_MIN_FOV_RADIANS, 0.5235987756f, 1e-6f));
    check("MAX_FOV_RADIANS is 120 degrees",
          nearf(LP_DIRECTOR_MAX_FOV_RADIANS, 2.0943951024f, 1e-6f));
    check("DEFAULT_FOV_RADIANS is 60 degrees",
          nearf(LP_DIRECTOR_DEFAULT_FOV_RADIANS, 1.0471975512f, 1e-6f));
    check("KEY_COLOR_DEFAULT is #00FF00",
          std::strcmp(LP_DIRECTOR_KEY_COLOR_DEFAULT, "#00FF00") == 0);
    check("UNDO_STEPS is 100", LP_DIRECTOR_UNDO_STEPS == 100);
    check("ISOLATION_MAX_TARGETS is 16",
          LP_DIRECTOR_ISOLATION_MAX_TARGETS == 16);

    LpDirectorKeyframe kfs[4];
    LpDirectorTrack track;
    make_standard_track(track, kfs);

    std::printf("validation (DirectorTest):\n");
    {
        char err[256];
        check("validTrackPassesValidation count is 0",
              lp_director_validate(&track, err, sizeof(err)) == 0);
        check("validTrackPassesValidation err is empty", err[0] == '\0');
        check("validTrackPassesValidation segmentCount is 3",
              lp_director_segment_count(&track) == 3);
        LpDirectorKeyframe bad[2];
        LpDirectorTrack t2;
        make_kf(bad[0], "00000000-0000-4000-8000-000000000001", 1.0, 0.0f, 0.0f);
        make_kf(bad[1], "00000000-0000-4000-8000-000000000002", 3.0, 0.0f, 10.0f);
        std::memset(&t2, 0, sizeof(t2));
        std::strncpy(t2.name, "Test", sizeof(t2.name) - 1);
        t2.keyframes = bad; t2.keyframe_count = 2;
        t2.curve = LP_DIRECTOR_CATMULL_ROM;
        t2.format = LP_DIRECTOR_FORMAT_16_9;
        std::strncpy(t2.isolation.key_color, "#00FF00",
                     sizeof(t2.isolation.key_color) - 1);
        check("firstKeyframeMustStayAtZero count is 2 (first + mismatch)",
              lp_director_validate(&t2, err, sizeof(err)) == 2);
        check("firstKeyframeMustStayAtZero err names first",
              std::strstr(err, "first") != nullptr);
        make_kf(bad[0], "00000000-0000-4000-8000-000000000001", 0.0, 0.0f, 0.0f);
        make_kf(bad[1], "00000000-0000-4000-8000-000000000002", 3.0, 0.0f, 10.0f);
        LpDirectorKeyframe bad3[3];
        make_kf(bad3[0], "00000000-0000-4000-8000-000000000001", 0.0, 0.0f, 0.0f);
        make_kf(bad3[1], "00000000-0000-4000-8000-000000000002", 3.0, 0.0f, 10.0f);
        make_kf(bad3[2], "00000000-0000-4000-8000-000000000003", 3.0, 10.0f, 10.0f);
        t2.keyframes = bad3; t2.keyframe_count = 3;
        check("timesMustStrictlyAscend is invalid",
              lp_director_validate(&t2, err, sizeof(err)) > 0);
        make_kf(bad3[0], "00000000-0000-4000-8000-000000000001", 0.0, 0.0f, 0.0f, 0.0);
        make_kf(bad3[1], "00000000-0000-4000-8000-000000000002", 3.0, 0.0f, 10.0f);
        t2.keyframes = bad3; t2.keyframe_count = 2;
        check("nonLastDurationMustBePositive count is 2 (rule + mismatch)",
              lp_director_validate(&t2, err, sizeof(err)) == 2);
        check("nonLastDurationMustBePositive err names duration",
              std::strstr(err, "duration") != nullptr);
        make_kf(bad3[0], "00000000-0000-4000-8000-000000000001", 0.0, 0.0f, 0.0f);
        bad3[0].fov_radians = 0.1f;
        t2.keyframes = bad3; t2.keyframe_count = 1;
        check("fovRangeEnforced 0.1 rad is invalid",
              lp_director_validate(&t2, err, sizeof(err)) > 0);
        bad3[0].fov_radians = 3.0f;
        check("fovRangeEnforced 3.0 rad is invalid",
              lp_director_validate(&t2, err, sizeof(err)) > 0);
        bad3[0].fov_radians = 0.6f;
        check("fovRangeEnforced 0.6 rad is valid",
              lp_director_validate(&t2, err, sizeof(err)) == 0);
        make_kf(bad3[0], "00000000-0000-4000-8000-000000000001", 0.0, 0.0f, 0.0f);
        bad3[0].rotation[0] = 1.0f; bad3[0].rotation[1] = 1.0f;
        bad3[0].rotation[2] = 1.0f; bad3[0].rotation[3] = 1.0f;
        make_kf(bad3[1], "00000000-0000-4000-8000-000000000002", 3.0, 0.0f, 10.0f);
        t2.keyframes = bad3; t2.keyframe_count = 2;
        check("quaternionMustBeUnit count is 1",
              lp_director_validate(&t2, err, sizeof(err)) == 1);
        LpDirectorLockTarget bad_lock;
        bad_lock.kind = LP_DIRECTOR_LOCK_AVATAR;
        copy_uuid(bad_lock.id, kAvatarId);
        bad_lock.joint = -1;
        make_kf(bad3[0], "00000000-0000-4000-8000-000000000001", 0.0, 0.0f, 0.0f,
                3.0, 0, &bad_lock);
        make_kf(bad3[1], "00000000-0000-4000-8000-000000000002", 3.0, 0.0f, 10.0f);
        t2.keyframes = bad3; t2.keyframe_count = 2;
        check("lockMustBeWellFormed avatar without joint is invalid",
              lp_director_validate(&t2, err, sizeof(err)) == 1);
        bad_lock.kind = LP_DIRECTOR_LOCK_OBJECT;
        bad_lock.joint = LP_DIRECTOR_JOINT_HEAD;
        copy_uuid(bad_lock.id, kObjectId);
        make_kf(bad3[0], "00000000-0000-4000-8000-000000000001", 0.0, 0.0f, 0.0f,
                3.0, 0, &bad_lock);
        check("lockMustBeWellFormed object with joint is invalid",
              lp_director_validate(&t2, err, sizeof(err)) == 1);
        make_standard_track(track, kfs);
        std::strncpy(track.name, "  ", sizeof(track.name) - 1);
        check("blankNameRejected is invalid",
              lp_director_validate(&track, err, sizeof(err)) == 1);
        make_standard_track(track, kfs);
        kfs[1].time_seconds = 5.0; /* duration stays 3.0: mismatch */
        check("durationTimeMismatch count is 2 (both adjacent gaps)",
              lp_director_validate(&track, err, sizeof(err)) == 2);
        check("durationTimeMismatch err names the gap",
              std::strstr(err, "does not match") != nullptr);
        make_standard_track(track, kfs);
        check("validate NULL track is -1",
              lp_director_validate(nullptr, err, sizeof(err)) == -1);
    }

    std::printf("pace (DirectorTest):\n");
    {
        double times[5], durations[5];
        make_standard_track(track, kfs);
        check("totalDurationSumsTraversalOnly is 9.0",
              neard(lp_director_total_duration(&track), 9.0, 1e-9));
        kfs[3].duration_seconds = 5.0; /* last duration is ignored */
        check("totalDurationSumsTraversalOnly ignores last duration",
              neard(lp_director_total_duration(&track), 9.0, 1e-9));
        make_standard_track(track, kfs, LP_DIRECTOR_CATMULL_ROM, 1);
        check("stopSegmentIsTheFollowingSegment seg1 holds",
              lp_director_is_stop_segment(&track, 1) == 1);
        check("stopSegmentIsTheFollowingSegment seg0 does not hold",
              lp_director_is_stop_segment(&track, 0) == 0);
        check("stopSegmentIsTheFollowingSegment seg2 does not hold",
              lp_director_is_stop_segment(&track, 2) == 0);
        check("stopSegment totalDuration is still 9.0",
              neard(lp_director_total_duration(&track), 9.0, 1e-9));
        make_standard_track(track, kfs);
        check("withTotalDurationStretches rc is 0",
              lp_director_pace_total_duration(&track, 18.0, times, durations, 4) == 0);
        check("withTotalDurationStretches times are 0,6,12,18",
              neard(times[0], 0.0, 1e-9) && neard(times[1], 6.0, 1e-9) &&
              neard(times[2], 12.0, 1e-9) && neard(times[3], 18.0, 1e-9));
        check("withTotalDurationStretches durations are 6,6,6",
              neard(durations[0], 6.0, 1e-9) && neard(durations[1], 6.0, 1e-9) &&
              neard(durations[2], 6.0, 1e-9));
        /* Uneven track: segment chords 30 m, ~22.36 m, 10 m. */
        LpDirectorKeyframe ukfs[4];
        LpDirectorTrack uneven;
        make_kf(ukfs[0], "00000000-0000-4000-8000-000000000001", 0.0, 0.0f, 0.0f);
        make_kf(ukfs[1], "00000000-0000-4000-8000-000000000002", 3.0, 0.0f, 30.0f);
        make_kf(ukfs[2], "00000000-0000-4000-8000-000000000003", 6.0, 10.0f, 10.0f);
        make_kf(ukfs[3], "00000000-0000-4000-8000-000000000004", 9.0, 10.0f, 0.0f, 0.0);
        std::memset(&uneven, 0, sizeof(uneven));
        std::strncpy(uneven.name, "Uneven", sizeof(uneven.name) - 1);
        uneven.keyframes = ukfs; uneven.keyframe_count = 4;
        uneven.curve = LP_DIRECTOR_CATMULL_ROM;
        uneven.format = LP_DIRECTOR_FORMAT_16_9;
        std::strncpy(uneven.isolation.key_color, "#00FF00",
                     sizeof(uneven.isolation.key_color) - 1);
        check("withEvenSpeedNormalisesByLength rc is 0",
              lp_director_pace_even_speed(&uneven, times, durations, 4) == 0);
        check("withEvenSpeedNormalisesByLength total stays 9.0",
              neard(durations[0] + durations[1] + durations[2], 9.0, 1e-9));
        check("withEvenSpeedNormalisesByLength first segment is longest",
              durations[0] > durations[2]);
        {
            LpDirectorKeyframe rbuf[4];
            LpDirectorTrack rt;
            rebuild_track(uneven, times, durations, rbuf, rt);
            double s0 = lp_director_mean_speed(&rt, 0);
            double s1 = lp_director_mean_speed(&rt, 1);
            double s2 = lp_director_mean_speed(&rt, 2);
            check("withEvenSpeedNormalisesByLength speeds are equal",
                  neard(s0, s1, 1e-6) && neard(s1, s2, 1e-6));
        }
        make_standard_track(track, kfs);
        check("withKeyframeTime rc is 0",
              lp_director_pace_move_keyframe(&track, 1, 5.0, times, durations, 4) == 0);
        check("withKeyframeTime times are 0,5,6,9",
              neard(times[0], 0.0, 1e-9) && neard(times[1], 5.0, 1e-9) &&
              neard(times[2], 6.0, 1e-9) && neard(times[3], 9.0, 1e-9));
        check("withKeyframeTime adjacent durations are 5 and 1",
              neard(durations[0], 5.0, 1e-9) && neard(durations[1], 1.0, 1e-9));
        check("withKeyframeTime clamp rc is 0",
              lp_director_pace_move_keyframe(&track, 1, 100.0, times, durations, 4) == 0);
        check("withKeyframeTime clamp stays between neighbours",
              times[1] > 0.0 && times[1] < 6.0);
        check("withKeyframeTime clamp leaves the tail",
              neard(times[2], 6.0, 1e-9) && neard(times[3], 9.0, 1e-9));
        check("withKeyframeTime first keyframe never moves",
              lp_director_pace_move_keyframe(&track, 0, 2.0, times, durations, 4) == 0 &&
              neard(times[0], 0.0, 1e-9));
        check("withSegmentDurationMovesTheTail rc is 0",
              lp_director_pace_segment_duration(&track, 0, 5.0, times, durations, 4) == 0);
        check("withSegmentDurationMovesTheTail times are 0,5,8,11",
              neard(times[0], 0.0, 1e-9) && neard(times[1], 5.0, 1e-9) &&
              neard(times[2], 8.0, 1e-9) && neard(times[3], 11.0, 1e-9));
        check("withSegmentDurationMovesTheTail total is 11.0",
              neard(durations[0] + durations[1] + durations[2], 11.0, 1e-9));
        check("addKeyframeKeepsTimeOrder rc is 0",
              lp_director_pace_add_keyframe(&track, 4.5, times, durations, 5) == 0);
        check("addKeyframeKeepsTimeOrder times are 0,3,4.5,6,9",
              neard(times[0], 0.0, 1e-9) && neard(times[1], 3.0, 1e-9) &&
              neard(times[2], 4.5, 1e-9) && neard(times[3], 6.0, 1e-9) &&
              neard(times[4], 9.0, 1e-9));
        check("addKeyframeKeepsTimeOrder split durations are 1.5 and 1.5",
              neard(durations[1], 1.5, 1e-9) && neard(durations[2], 1.5, 1e-9));
        check("addKeyframe colliding time returns 1",
              lp_director_pace_add_keyframe(&track, 3.0, times, durations, 5) == 1);
        check("addKeyframe negative time returns 1",
              lp_director_pace_add_keyframe(&track, -1.0, times, durations, 5) == 1);
        check("deletingFirstReZerosTimes rc is 0",
              lp_director_pace_delete_keyframe(&track, 0, times, durations, 3) == 0);
        check("deletingFirstReZerosTimes first time is 0",
              neard(times[0], 0.0, 1e-9));
        check("deletingFirstReZerosTimes durations are 3,3",
              neard(durations[0], 3.0, 1e-9) && neard(durations[1], 3.0, 1e-9));
        check("deleteMiddleMergesSegments rc is 0",
              lp_director_pace_delete_keyframe(&track, 1, times, durations, 3) == 0);
        check("deleteMiddleMergesSegments times are 0,6,9",
              neard(times[0], 0.0, 1e-9) && neard(times[1], 6.0, 1e-9) &&
              neard(times[2], 9.0, 1e-9));
        check("deleteMiddleMergesSegments merged duration is 6",
              neard(durations[0], 6.0, 1e-9));
        check("delete out of range returns 1",
              lp_director_pace_delete_keyframe(&track, 9, times, durations, 3) == 1);
    }

    std::printf("sampler (DirectorTest):\n");
    {
        float out3[3];
        const float p0[3] = {0.0f, 0.0f, 0.0f};
        const float p1[3] = {0.0f, 10.0f, 0.0f};
        const float p2[3] = {10.0f, 10.0f, 0.0f};
        const float p3[3] = {10.0f, 0.0f, 0.0f};
        check("catmullRomCanonicalVector rc is 0",
              lp_director_catmull_rom(p0, p1, p2, p3, 0.5f, out3) == 0);
        const float want_cr[3] = {5.0f, 11.25f, 0.0f};
        check("catmullRomCanonicalVector is (5, 11.25, 0)",
              vec3_near(out3, want_cr, 1e-3f));
        make_standard_track(track, kfs);
        LpDirectorFrame frame;
        check("samplerCatmullRomMidpoint rc is 0",
              lp_director_sample_at(&track, 4.5, nullptr, nullptr, &frame) == 0);
        check("samplerCatmullRomMidpoint is (5, 11.25, 0)",
              vec3_near(frame.position, want_cr, 1e-3f));
        check("sampler frame mode is Flycam",
              frame.camera_state.mode == LP_CAMERA_FLYCAM);
        make_standard_track(track, kfs, LP_DIRECTOR_STRAIGHT);
        check("samplerStraightMidpoint rc is 0",
              lp_director_sample_at(&track, 4.5, nullptr, nullptr, &frame) == 0);
        const float want_st[3] = {5.0f, 10.0f, 0.0f};
        check("samplerStraightMidpoint is (5, 10, 0)",
              vec3_near(frame.position, want_st, 1e-3f));
        make_standard_track(track, kfs);
        check("samplerClampsToEnds below is (0, 0, 0)",
              lp_director_sample_at(&track, -1.0, nullptr, nullptr, &frame) == 0 &&
              vec3_near(frame.position, p0, 1e-3f));
        check("samplerClampsToEnds above is (10, 0, 0)",
              lp_director_sample_at(&track, 99.0, nullptr, nullptr, &frame) == 0 &&
              vec3_near(frame.position, p3, 1e-3f));
        LpDirectorKeyframe fkfs[2];
        make_kf(fkfs[0], "00000000-0000-4000-8000-000000000001", 0.0, 0.0f, 0.0f);
        make_kf(fkfs[1], "00000000-0000-4000-8000-000000000002", 3.0, 0.0f, 10.0f);
        fkfs[0].fov_radians = 1.0f;
        fkfs[1].fov_radians = 1.5f;
        LpDirectorTrack ftrack;
        std::memset(&ftrack, 0, sizeof(ftrack));
        std::strncpy(ftrack.name, "Fov", sizeof(ftrack.name) - 1);
        ftrack.keyframes = fkfs; ftrack.keyframe_count = 2;
        ftrack.curve = LP_DIRECTOR_CATMULL_ROM;
        ftrack.format = LP_DIRECTOR_FORMAT_16_9;
        std::strncpy(ftrack.isolation.key_color, "#00FF00",
                     sizeof(ftrack.isolation.key_color) - 1);
        check("samplerFovLerps to 1.25 at 1.5 s",
              lp_director_sample_at(&ftrack, 1.5, nullptr, nullptr, &frame) == 0 &&
              nearf(frame.fov_radians, 1.25f, 1e-5f));
        make_standard_track(track, kfs);
        check("freeFrameFocusDefaultsTenMetresAhead rc is 0",
              lp_director_sample_at(&track, 0.0, nullptr, nullptr, &frame) == 0);
        const float want_focus[3] = {10.0f, 0.0f, 0.0f};
        check("freeFrameFocusDefaultsTenMetresAhead focus is (10, 0, 0)",
              vec3_near(frame.focus, want_focus, 1e-3f));
        check("freeFrameFocusDefaultsTenMetresAhead distance is unset",
              frame.has_focus_distance == 0);
        track.lens.has_focus_distance = 1;
        track.lens.focus_distance = 5.0f;
        const float want_focus5[3] = {5.0f, 0.0f, 0.0f};
        check("lensFocusDistanceOverridesDefault focus is (5, 0, 0)",
              lp_director_sample_at(&track, 0.0, nullptr, nullptr, &frame) == 0 &&
              vec3_near(frame.focus, want_focus5, 1e-3f));
        check("lensFocusDistanceOverridesDefault distance is 5",
              frame.has_focus_distance == 1 &&
              nearf(frame.focus_distance, 5.0f, 1e-5f));
        /* Locked frame: the avatar-head target resolves to (100,100,100). */
        LpDirectorLockTarget av_lock;
        av_lock.kind = LP_DIRECTOR_LOCK_AVATAR;
        copy_uuid(av_lock.id, kAvatarId);
        av_lock.joint = LP_DIRECTOR_JOINT_HEAD;
        LpDirectorKeyframe lkfs[2];
        make_kf(lkfs[0], "00000000-0000-4000-8000-000000000001", 0.0, 0.0f, 0.0f,
                3.0, 0, &av_lock);
        make_kf(lkfs[1], "00000000-0000-4000-8000-000000000002", 3.0, 0.0f, 10.0f);
        LpDirectorTrack ltrack;
        std::memset(&ltrack, 0, sizeof(ltrack));
        std::strncpy(ltrack.name, "Lock", sizeof(ltrack.name) - 1);
        ltrack.keyframes = lkfs; ltrack.keyframe_count = 2;
        ltrack.curve = LP_DIRECTOR_CATMULL_ROM;
        ltrack.format = LP_DIRECTOR_FORMAT_16_9;
        std::strncpy(ltrack.isolation.key_color, "#00FF00",
                     sizeof(ltrack.isolation.key_color) - 1);
        ResolverCtx ctx_ok{0};
        check("lockedFrameFocusIsTheTarget rc is 0",
              lp_director_sample_at(&ltrack, 1.5, test_resolver, &ctx_ok, &frame) == 0);
        const float want_lock[3] = {100.0f, 100.0f, 100.0f};
        check("lockedFrameFocusIsTheTarget focus is the target",
              vec3_near(frame.focus, want_lock, 1e-3f));
        check("lockedFrameFocusIsTheTarget lock is active",
              frame.has_lock == 1);
        LpDirectorLockTarget ob_lock;
        ob_lock.kind = LP_DIRECTOR_LOCK_OBJECT;
        copy_uuid(ob_lock.id, kObjectId);
        ob_lock.joint = -1;
        make_kf(lkfs[0], "00000000-0000-4000-8000-000000000001", 0.0, 0.0f, 0.0f,
                3.0, 0, &ob_lock);
        ResolverCtx ctx_gone{1};
        check("lockedFrameFallsBackFreeWhenTargetIsGone rc is 0",
              lp_director_sample_at(&ltrack, 1.5, test_resolver, &ctx_gone, &frame) == 0);
        const float want_free[3] = {10.0f, 5.0f, 0.0f};
        check("lockedFrameFallsBackFreeWhenTargetIsGone focus is (10, 5, 0)",
              vec3_near(frame.focus, want_free, 1e-3f));
        check("lockedFrameFallsBackFreeWhenTargetIsGone lock is inactive",
              frame.has_lock == 0);
        /* nlerp: identity holds; antipodal input takes the short way. */
        float qout[4];
        const float ident[4] = {0.0f, 0.0f, 0.0f, 1.0f};
        check("nlerp identity holds",
              lp_director_nlerp(ident, ident, 0.5f, qout) == 0 &&
              quat_near(qout, ident, 1e-6f));
        const float neg_ident[4] = {0.0f, 0.0f, 0.0f, -1.0f};
        check("nlerp antipodal takes the short way",
              lp_director_nlerp(ident, neg_ident, 0.5f, qout) == 0 &&
              quat_near(qout, ident, 1e-6f));
        /* Segment lengths: straight is exact; CR bows past the chord. */
        make_standard_track(track, kfs, LP_DIRECTOR_STRAIGHT);
        check("segmentLength straight is exactly 10.0",
              neard(lp_director_segment_length(&track, 0), 10.0, 1e-6));
        make_standard_track(track, kfs);
        check("segmentLength Catmull-Rom is 10.2016 +/- 1e-3",
              neard(lp_director_segment_length(&track, 0), 10.2015883, 1e-3));
        check("meanSpeed segment 0 is length / 3",
              neard(lp_director_mean_speed(&track, 0),
                    lp_director_segment_length(&track, 0) / 3.0, 1e-9));
        check("meanSpeed out of range is 0",
              neard(lp_director_mean_speed(&track, 9), 0.0, 1e-9));
    }

    std::printf("frame clock (DirectorTest):\n");
    check("frameClockRepeatsLateFrames index 0 at 0 ms",
          lp_director_frame_index(0L, 30) == 0L);
    check("frameClockRepeatsLateFrames index 0 at 33 ms",
          lp_director_frame_index(33L, 30) == 0L);
    check("frameClockRepeatsLateFrames index 1 at 34 ms",
          lp_director_frame_index(34L, 30) == 1L);
    check("frameClockRepeatsLateFrames index 3 at 100 ms",
          lp_director_frame_index(100L, 30) == 3L);
    check("frameClockRepeatsLateFrames index 30 at 1000 ms",
          lp_director_frame_index(1000L, 30) == 30L);
    check("frameClock presentationTimeMs 1 at 30 fps is 33",
          lp_director_frame_presentation_ms(1L, 30) == 33L);
    check("frameClock fps 0 returns -1",
          lp_director_frame_index(100L, 0) == -1L);

    std::printf("lock targets (DirectorTest):\n");
    {
        LpDirectorLockTarget t;
        t.kind = LP_DIRECTOR_LOCK_AVATAR;
        copy_uuid(t.id, kAvatarId);
        t.joint = -1;
        check("lockTargetWellFormedRules avatar without joint is malformed",
              lp_director_lock_well_formed(&t) == 0);
        t.joint = LP_DIRECTOR_JOINT_HEAD;
        check("lockTargetWellFormedRules avatar with joint is well-formed",
              lp_director_lock_well_formed(&t) == 1);
        t.kind = LP_DIRECTOR_LOCK_OBJECT;
        copy_uuid(t.id, kObjectId);
        t.joint = -1;
        check("lockTargetWellFormedRules object without joint is well-formed",
              lp_director_lock_well_formed(&t) == 1);
        t.joint = LP_DIRECTOR_JOINT_HEAD;
        check("lockTargetWellFormedRules object with joint is malformed",
              lp_director_lock_well_formed(&t) == 0);
        check("lockTargetWellFormedRules NULL is malformed",
              lp_director_lock_well_formed(nullptr) == 0);
        float off[3];
        const float want_head[3] = {-0.025f, 0.0f, 1.683f};
        check("jointOffset HEAD rc is 0",
              lp_director_lock_joint_offset(LP_DIRECTOR_JOINT_HEAD, off) == 0);
        check("jointOffset HEAD is (-0.025, 0, 1.683)",
              vec3_near(off, want_head, 1e-6f));
        check("headJointOffsetIsAboveTheRoot length > 0.1",
              std::sqrt(off[0] * off[0] + off[1] * off[1] + off[2] * off[2]) > 0.1f);
        check("headJointOffsetIsAboveTheRoot z > 0.1", off[2] > 0.1f);
        const float want_neck[3] = {-0.025f, 0.0f, 1.607f};
        check("jointOffset NECK is (-0.025, 0, 1.607)",
              lp_director_lock_joint_offset(LP_DIRECTOR_JOINT_NECK, off) == 0 &&
              vec3_near(off, want_neck, 1e-6f));
        const float want_chest[3] = {-0.015f, 0.0f, 1.356f};
        check("jointOffset CHEST is (-0.015, 0, 1.356)",
              lp_director_lock_joint_offset(LP_DIRECTOR_JOINT_CHEST, off) == 0 &&
              vec3_near(off, want_chest, 1e-6f));
        const float want_pelvis[3] = {0.0f, 0.0f, 1.067f};
        check("jointOffset PELVIS is (0, 0, 1.067)",
              lp_director_lock_joint_offset(LP_DIRECTOR_JOINT_PELVIS, off) == 0 &&
              vec3_near(off, want_pelvis, 1e-6f));
        const float want_hand_l[3] = {-0.036f, 0.617f, 1.521f};
        check("jointOffset HAND_LEFT is (-0.036, 0.617, 1.521)",
              lp_director_lock_joint_offset(LP_DIRECTOR_JOINT_HAND_LEFT, off) == 0 &&
              vec3_near(off, want_hand_l, 1e-6f));
        const float want_hand_r[3] = {-0.036f, -0.617f, 1.521f};
        check("jointOffset HAND_RIGHT is (-0.036, -0.617, 1.521)",
              lp_director_lock_joint_offset(LP_DIRECTOR_JOINT_HAND_RIGHT, off) == 0 &&
              vec3_near(off, want_hand_r, 1e-6f));
        check("jointOffset bad joint returns 1",
              lp_director_lock_joint_offset(9, off) == 1);
        char bone[32];
        check("jointBoneName HEAD is mHead",
              lp_director_joint_bone_name(LP_DIRECTOR_JOINT_HEAD, bone, sizeof(bone)) == 0 &&
              std::strcmp(bone, "mHead") == 0);
        check("jointBoneName NECK is mNeck",
              lp_director_joint_bone_name(LP_DIRECTOR_JOINT_NECK, bone, sizeof(bone)) == 0 &&
              std::strcmp(bone, "mNeck") == 0);
        check("jointBoneName CHEST is mChest",
              lp_director_joint_bone_name(LP_DIRECTOR_JOINT_CHEST, bone, sizeof(bone)) == 0 &&
              std::strcmp(bone, "mChest") == 0);
        check("jointBoneName PELVIS is mPelvis",
              lp_director_joint_bone_name(LP_DIRECTOR_JOINT_PELVIS, bone, sizeof(bone)) == 0 &&
              std::strcmp(bone, "mPelvis") == 0);
        check("jointBoneName HAND_LEFT is mWristLeft",
              lp_director_joint_bone_name(LP_DIRECTOR_JOINT_HAND_LEFT, bone, sizeof(bone)) == 0 &&
              std::strcmp(bone, "mWristLeft") == 0);
        check("jointBoneName HAND_RIGHT is mWristRight",
              lp_director_joint_bone_name(LP_DIRECTOR_JOINT_HAND_RIGHT, bone, sizeof(bone)) == 0 &&
              std::strcmp(bone, "mWristRight") == 0);
        check("lockSmoothingFactor at 1/60 s is 0.1052",
              neard(lp_director_lock_smoothing_factor(1.0 / 60.0, 0), 0.1052, 1e-4));
        check("lockSmoothingFactor dancing is 1.0",
              neard(lp_director_lock_smoothing_factor(1.0 / 60.0, 1), 1.0, 1e-9));
        check("lockSmoothingFactor negative dt is 0.0",
              neard(lp_director_lock_smoothing_factor(-1.0, 0), 0.0, 1e-9));
    }

    std::printf("picture formats:\n");
    check("formatAspect 16:9 is 16/9",
          neard(lp_director_format_aspect(LP_DIRECTOR_FORMAT_16_9), 16.0 / 9.0, 1e-9));
    check("formatAspect 2.39:1 is 2.39",
          neard(lp_director_format_aspect(LP_DIRECTOR_FORMAT_2_39), 2.39, 1e-9));
    check("formatAspect 9:16 is 9/16",
          neard(lp_director_format_aspect(LP_DIRECTOR_FORMAT_9_16), 9.0 / 16.0, 1e-9));
    check("formatAspect bad format is -1.0",
          neard(lp_director_format_aspect(9), -1.0, 1e-9));
    {
        char label[16];
        const char* want_labels[7] = {"16:9", "1.85:1", "2:1", "2.39:1",
                                      "4:3", "1:1", "9:16"};
        int labels_ok = 1;
        for (int i = 0; i < 7; i++) {
            if (lp_director_format_label(i, label, sizeof(label)) != 0 ||
                std::strcmp(label, want_labels[i]) != 0) labels_ok = 0;
        }
        check("formatLabel all seven labels match", labels_ok);
        check("formatLabel bad format returns 1",
              lp_director_format_label(9, label, sizeof(label)) == 1);
    }

    std::printf("roll (DirectorTest):\n");
    {
        const float eye[3] = {0.0f, 0.0f, 0.0f};
        const float target[3] = {1.0f, 0.0f, 0.0f};
        float q[4];
        const float roll = 3.141592653589793f / 4.0f;
        check("rollRoundTripsThroughLookAt rc is 0",
              lp_camera_look_at_roll(eye, target, roll, q) == 0);
        check("rollRoundTripsThroughLookAt roll reads back pi/4",
              nearf(lp_camera_roll_of(q), roll, 1e-5f));
        float q0[4], q1[4];
        const float target2[3] = {1.0f, 2.0f, 3.0f};
        lp_camera_look_at(eye, target2, q0);
        lp_camera_look_at_roll(eye, target2, 0.0f, q1);
        check("rollZeroReproducesPlainLookAt",
              quat_near(q0, q1, 1e-4f));
        LpCameraState state;
        state.position[0] = 0.0f; state.position[1] = 0.0f; state.position[2] = 0.0f;
        lp_camera_look_at(eye, target, state.rotation);
        state.focus[0] = 1.0f; state.focus[1] = 0.0f; state.focus[2] = 0.0f;
        state.fov_radians = LP_DIRECTOR_DEFAULT_FOV_RADIANS;
        state.mode = 0;
        float rolled[4];
        const float roll3 = 3.141592653589793f / 3.0f;
        check("withRollComposesAndRollRadiansReadsIt rc is 0",
              lp_camera_with_roll(state.rotation, roll3, rolled) == 0);
        check("withRollComposesAndRollRadiansReadsIt roll is pi/3",
              nearf(lp_camera_roll_of(rolled), roll3, 1e-5f));
        check("withRollComposesAndRollRadiansReadsIt base roll is 0",
              nearf(lp_camera_roll_of(state.rotation), 0.0f, 1e-5f));
        float fwd[3];
        lp_camera_forward(rolled, fwd);
        const float want_fwd[3] = {1.0f, 0.0f, 0.0f};
        check("withRollComposesAndRollRadiansReadsIt forward is unchanged",
              vec3_near(fwd, want_fwd, 1e-3f));
        float fwd2[3];
        lp_camera_forward(q0, fwd2);
        float len = std::sqrt(1.0f + 4.0f + 9.0f);
        const float want_fwd2[3] = {1.0f / len, 2.0f / len, 3.0f / len};
        check("lookAt forward is the normalized focus direction",
              vec3_near(fwd2, want_fwd2, 1e-3f));
        float ident[4];
        const float want_ident[4] = {0.0f, 0.0f, 0.0f, 1.0f};
        check("lookAt degenerate eye==target returns identity",
              lp_camera_look_at(eye, eye, ident) == 0 &&
              quat_near(ident, want_ident, 1e-6f));
        check("lookAt NULL eye returns 1",
              lp_camera_look_at(nullptr, target, ident) == 1);
        check("rollOf NULL quat is 0.0",
              nearf(lp_camera_roll_of(nullptr), 0.0f, 1e-9f));
        /* Keyframe capture shares the CmdLine spec (D66.16): the
         * captured keyframe keeps the roll (0.25 rad). */
        LpCameraState cap;
        cap.position[0] = 1.0f; cap.position[1] = 2.0f; cap.position[2] = 3.0f;
        const float cap_focus[3] = {4.0f, 5.0f, 6.0f};
        lp_camera_look_at(cap.position, cap_focus, cap.rotation);
        cap.focus[0] = 4.0f; cap.focus[1] = 5.0f; cap.focus[2] = 6.0f;
        cap.fov_radians = LP_DIRECTOR_DEFAULT_FOV_RADIANS;
        cap.mode = LP_CAMERA_FLYCAM;
        float cap_rolled[4];
        lp_camera_with_roll(cap.rotation, 0.25f, cap_rolled);
        check("keyframeCaptureSharesTheCmdLineSpec roll is 0.25",
              nearf(lp_camera_roll_of(cap_rolled), 0.25f, 1e-5f));
    }

    std::printf("orbit (DirectorTest):\n");
    {
        LpCameraState state;
        state.position[0] = 128.0f; state.position[1] = 128.0f; state.position[2] = 40.0f;
        state.focus[0] = 128.0f; state.focus[1] = 128.0f; state.focus[2] = 30.0f;
        state.fov_radians = LP_DIRECTOR_DEFAULT_FOV_RADIANS;
        state.mode = 0;
        /* A lookAt rotation for the state, as CameraPreset.resolve builds it. */
        lp_camera_look_at(state.position, state.focus, state.rotation);
        LpOrbitState orbit;
        check("orbitFromCameraStateRoundTrips rc is 0",
              lp_orbit_from_camera(&state, &orbit) == 0);
        LpCameraState back;
        check("orbitFromCameraStateRoundTrips cameraState rc is 0",
              lp_orbit_camera_state(&orbit, LP_DIRECTOR_DEFAULT_FOV_RADIANS, &back) == 0);
        check("orbitFromCameraStateRoundTrips position matches",
              vec3_near(back.position, state.position, 1e-3f));
        check("orbitFromCameraStateRoundTrips focus matches",
              vec3_near(back.focus, state.focus, 1e-3f));
        check("orbitFromCameraStateRoundTrips mode is Orbit",
              back.mode == LP_CAMERA_ORBIT);
        float before = orbit.distance_meters;
        check("orbitDollyChangesDistance rc is 0",
              lp_orbit_dolly(&orbit, 2.0f) == 0);
        check("orbitDollyChangesDistance adds 2",
              nearf(orbit.distance_meters, before + 2.0f, 1e-5f));
        check("orbitDollyChangesDistance clamps at 0.1",
              lp_orbit_dolly(&orbit, -100.0f) == 0 &&
              nearf(orbit.distance_meters, 0.1f, 1e-5f));
        LpOrbitState flat;
        flat.focus[0] = 128.0f; flat.focus[1] = 128.0f; flat.focus[2] = 30.0f;
        flat.azimuth_radians = 0.0f;
        flat.elevation_radians = 0.0f;
        flat.distance_meters = 5.0f;
        check("orbitElevationClamps rc is 0",
              lp_orbit_orbit(&flat, 0.0f, 10.0f) == 0);
        check("orbitElevationClamps at +89 degrees",
              nearf(flat.elevation_radians, 1.5533430343f, 1e-5f));
        float focus_before[3] = {flat.focus[0], flat.focus[1], flat.focus[2]};
        check("orbitPan rc is 0",
              lp_orbit_pan(&flat, 1.0f, 0.0f) == 0);
        check("orbitPan moves the focus",
              !vec3_near(flat.focus, focus_before, 1e-6f));
        check("orbitPan keeps the distance",
              nearf(flat.distance_meters, 5.0f, 1e-5f));
        check("orbitFromCamera NULL state returns 1",
              lp_orbit_from_camera(nullptr, &orbit) == 1);
        check("orbit NULL state returns 1",
              lp_orbit_orbit(nullptr, 0.0f, 0.0f) == 1);
    }

    std::printf("persistence (DirectorTest):\n");
    {
        /* The round-trip track: stop on kf1, an avatar-head lock on
         * kf0, DoF lens, chosen isolation on a flat red key, 2.39:1,
         * smooth start/end (DirectorTest.persistenceRoundTrip). */
        LpDirectorKeyframe rkfs[4];
        LpDirectorLockTarget av_lock;
        av_lock.kind = LP_DIRECTOR_LOCK_AVATAR;
        copy_uuid(av_lock.id, kAvatarId);
        av_lock.joint = LP_DIRECTOR_JOINT_HEAD;
        make_kf(rkfs[0], "00000000-0000-4000-8000-000000000001", 0.0, 0.0f, 0.0f,
                3.0, 0, &av_lock);
        make_kf(rkfs[1], "00000000-0000-4000-8000-000000000002", 3.0, 0.0f, 10.0f,
                3.0, 1);
        make_kf(rkfs[2], "00000000-0000-4000-8000-000000000003", 6.0, 10.0f, 10.0f);
        make_kf(rkfs[3], "00000000-0000-4000-8000-000000000004", 9.0, 10.0f, 0.0f,
                0.0);
        LpDirectorTrack original;
        std::memset(&original, 0, sizeof(original));
        std::strncpy(original.name, "Test", sizeof(original.name) - 1);
        original.keyframes = rkfs; original.keyframe_count = 4;
        original.curve = LP_DIRECTOR_CATMULL_ROM;
        original.smooth_start_end = 1;
        original.format = LP_DIRECTOR_FORMAT_2_39;
        original.lens.has_aperture = 1;
        original.lens.aperture = 2.8f;
        original.lens.focus_mode = LP_DIRECTOR_FOCUS_DISTANCE;
        original.lens.has_focus_distance = 1;
        original.lens.focus_distance = 7.5f;
        original.isolation.mode = LP_DIRECTOR_ISOLATION_CHOSEN;
        original.isolation.target_count = 1;
        copy_uuid(original.isolation.targets[0], kObjectId);
        original.isolation.background = LP_DIRECTOR_BACKGROUND_FLAT;
        std::strncpy(original.isolation.key_color, "#FF0000",
                     sizeof(original.isolation.key_color) - 1);
        char text[8192];
        check("persistenceRoundTrip serialize rc is 0",
              lp_director_track_to_text(&original, text, sizeof(text)) == 0);
        check("persistenceRoundTrip text names the format",
              std::strstr(text, "linkpoint-director") != nullptr);
        check("persistenceRoundTrip text carries version 1",
              std::strstr(text, "\"version\": 1") != nullptr);
        LpDirectorKeyframe loaded_kfs[8];
        LpDirectorTrack loaded;
        check("persistenceRoundTrip parse rc is 0",
              lp_director_track_from_text(text, &loaded, loaded_kfs, 8) == 0);
        check("persistenceRoundTrip name matches",
              std::strcmp(loaded.name, original.name) == 0);
        check("persistenceRoundTrip curve matches",
              loaded.curve == original.curve);
        check("persistenceRoundTrip format matches",
              loaded.format == original.format);
        check("persistenceRoundTrip smoothStartEnd matches",
              loaded.smooth_start_end == original.smooth_start_end);
        check("persistenceRoundTrip lens aperture matches",
              loaded.lens.has_aperture == 1 &&
              nearf(loaded.lens.aperture, 2.8f, 1e-5f));
        check("persistenceRoundTrip lens focus mode matches",
              loaded.lens.focus_mode == LP_DIRECTOR_FOCUS_DISTANCE);
        check("persistenceRoundTrip lens focus distance matches",
              loaded.lens.has_focus_distance == 1 &&
              nearf(loaded.lens.focus_distance, 7.5f, 1e-5f));
        check("persistenceRoundTrip isolation mode matches",
              loaded.isolation.mode == LP_DIRECTOR_ISOLATION_CHOSEN);
        check("persistenceRoundTrip isolation target matches",
              loaded.isolation.target_count == 1 &&
              std::strcmp(loaded.isolation.targets[0], kObjectId) == 0);
        check("persistenceRoundTrip isolation background matches",
              loaded.isolation.background == LP_DIRECTOR_BACKGROUND_FLAT);
        check("persistenceRoundTrip isolation key color matches",
              std::strcmp(loaded.isolation.key_color, "#FF0000") == 0);
        check("persistenceRoundTrip keyframe count matches",
              loaded.keyframe_count == original.keyframe_count);
        int kf_ok = 1;
        for (int i = 0; i < 4; i++) {
            const LpDirectorKeyframe& a = original.keyframes[i];
            const LpDirectorKeyframe& b = loaded.keyframes[i];
            if (!neard(a.time_seconds, b.time_seconds, 1e-9)) kf_ok = 0;
            if (!vec3_near(a.position, b.position, 1e-5f)) kf_ok = 0;
            if (!quat_near(a.rotation, b.rotation, 1e-5f)) kf_ok = 0;
            if (!nearf(a.fov_radians, b.fov_radians, 1e-5f)) kf_ok = 0;
            if (!neard(a.duration_seconds, b.duration_seconds, 1e-9)) kf_ok = 0;
            if (a.stop != b.stop) kf_ok = 0;
        }
        check("persistenceRoundTrip keyframes match (time/pos/rot/fov/duration/stop)",
              kf_ok);
        check("persistenceRoundTrip lock matches",
              loaded.keyframes[0].has_lock == 1 &&
              loaded.keyframes[0].lock.kind == LP_DIRECTOR_LOCK_AVATAR &&
              std::strcmp(loaded.keyframes[0].lock.id, kAvatarId) == 0 &&
              loaded.keyframes[0].lock.joint == LP_DIRECTOR_JOINT_HEAD);
        check("persistenceRoundTrip loaded track validates",
              lp_director_validate(&loaded, nullptr, 0) == 0);
        /* Rejections (DirectorTest.persistenceRejects*). */
        char mutated[8192];
        std::strncpy(mutated, text, sizeof(mutated) - 1);
        mutated[sizeof(mutated) - 1] = '\0';
        check("persistenceRejectsWrongFormat setup replaced",
              replace_once(mutated, sizeof(mutated), "linkpoint-director",
                           "linkpoint-pose") == 0);
        check("persistenceRejectsWrongFormat returns 1",
              lp_director_track_from_text(mutated, &loaded, loaded_kfs, 8) == 1);
        std::strncpy(mutated, text, sizeof(mutated) - 1);
        mutated[sizeof(mutated) - 1] = '\0';
        check("persistenceRejectsWrongVersion setup replaced",
              replace_once(mutated, sizeof(mutated), "\"version\": 1",
                           "\"version\": 2") == 0);
        check("persistenceRejectsWrongVersion returns 1",
              lp_director_track_from_text(mutated, &loaded, loaded_kfs, 8) == 1);
        std::strncpy(mutated, text, sizeof(mutated) - 1);
        mutated[sizeof(mutated) - 1] = '\0';
        check("persistenceRejectsUnknownCurve setup replaced",
              replace_once(mutated, sizeof(mutated), "catmull_rom",
                           "bezier") == 0);
        check("persistenceRejectsUnknownCurve returns 1",
              lp_director_track_from_text(mutated, &loaded, loaded_kfs, 8) == 1);
        {
            char* at = std::strstr(text, "\"keyframes\": [");
            check("persistenceRejectsMalformedKeyframe setup found keyframes",
                  at != nullptr);
            size_t prefix = static_cast<size_t>(at - text);
            std::memcpy(mutated, text, prefix);
            mutated[prefix] = '\0';
            std::strncat(mutated, "\"keyframes\": [{\"time\": 0.0}]] }",
                         sizeof(mutated) - std::strlen(mutated) - 1);
            check("persistenceRejectsMalformedKeyframe returns 1",
                  lp_director_track_from_text(mutated, &loaded, loaded_kfs, 8) == 1);
        }
        std::strncpy(mutated, text, sizeof(mutated) - 1);
        mutated[sizeof(mutated) - 1] = '\0';
        check("persistenceRejectsInvalidTrack setup replaced",
              replace_once(mutated, sizeof(mutated), "\"time\": 0,",
                           "\"time\": 1,") == 0);
        check("persistenceRejectsInvalidTrack returns 1",
              lp_director_track_from_text(mutated, &loaded, loaded_kfs, 8) == 1);
        check("persistenceRoundTrip capacity overflow returns 1",
              lp_director_track_from_text(text, &loaded, loaded_kfs, 2) == 1);
        check("trackToText NULL track returns 1",
              lp_director_track_to_text(nullptr, text, sizeof(text)) == 1);
        char tiny[10];
        check("trackToText small buffer returns 1",
              lp_director_track_to_text(&original, tiny, sizeof(tiny)) == 1);
        check("trackFromText NULL text returns 1",
              lp_director_track_from_text(nullptr, &loaded, loaded_kfs, 8) == 1);
        check("trackFromText garbage returns 1",
              lp_director_track_from_text("not json", &loaded, loaded_kfs, 8) == 1);
    }

    std::printf("session honesty (stub echoes defaults, never caller values):\n");
    {
        make_standard_track(track, kfs);
        check("setTrack returns LP_NOT_LINKED",
              lp_director_set_track(&track) == LP_NOT_LINKED);
        check("setTrack NULL returns LP_INVALID_ARGUMENT",
              lp_director_set_track(nullptr) == LP_INVALID_ARGUMENT);
        char buf[256];
        buf[0] = 'X';
        check("getTrackText returns LP_NOT_LINKED",
              lp_director_get_track_text(buf, sizeof(buf)) == LP_NOT_LINKED);
        check("getTrackText echoes an empty string",
              buf[0] == '\0');
        check("getTrackText NULL returns LP_INVALID_ARGUMENT",
              lp_director_get_track_text(nullptr, sizeof(buf)) == LP_INVALID_ARGUMENT);
        check("setTrackText returns LP_NOT_LINKED",
              lp_director_set_track_text("{\"format\": \"linkpoint-director\"}") == LP_NOT_LINKED);
        check("setTrackText NULL returns LP_INVALID_ARGUMENT",
              lp_director_set_track_text(nullptr) == LP_INVALID_ARGUMENT);
        LpCameraState view;
        view.position[0] = 0.0f; view.position[1] = 0.0f; view.position[2] = 0.0f;
        view.rotation[0] = 0.0f; view.rotation[1] = 0.0f;
        view.rotation[2] = 0.0f; view.rotation[3] = 1.0f;
        view.focus[0] = 1.0f; view.focus[1] = 0.0f; view.focus[2] = 0.0f;
        view.fov_radians = LP_DIRECTOR_DEFAULT_FOV_RADIANS;
        view.mode = LP_CAMERA_FLYCAM;
        check("play returns LP_NOT_LINKED",
              lp_director_play(&view, 0, LP_DIRECTOR_DEFAULT_START_DELAY_MS) == LP_NOT_LINKED);
        check("play NULL view returns LP_INVALID_ARGUMENT",
              lp_director_play(nullptr, 0, 2000L) == LP_INVALID_ARGUMENT);
        LpCameraState ret;
        check("stop returns LP_NOT_LINKED",
              lp_director_stop(&ret) == LP_NOT_LINKED);
        check("stop NULL returns LP_INVALID_ARGUMENT",
              lp_director_stop(nullptr) == LP_INVALID_ARGUMENT);
        check("endForTeleport returns LP_NOT_LINKED",
              lp_director_end_for_teleport(&ret) == LP_NOT_LINKED);
        check("endForTeleport NULL returns LP_INVALID_ARGUMENT",
              lp_director_end_for_teleport(nullptr) == LP_INVALID_ARGUMENT);
        check("playbackState echoes IDLE",
              lp_director_playback_state() == LP_DIRECTOR_IDLE);
        check("trackTime echoes 0.0",
              neard(lp_director_track_time(), 0.0, 1e-9));
        check("scrubTo returns LP_NOT_LINKED",
              lp_director_scrub_to(4.5, &view, &ret) == LP_NOT_LINKED);
        check("scrubTo NULL current returns LP_INVALID_ARGUMENT",
              lp_director_scrub_to(4.5, nullptr, &ret) == LP_INVALID_ARGUMENT);
        check("resume returns LP_NOT_LINKED",
              lp_director_resume() == LP_NOT_LINKED);
        LpDirectorLockTarget live;
        live.kind = LP_DIRECTOR_LOCK_AVATAR;
        copy_uuid(live.id, kAvatarId);
        live.joint = LP_DIRECTOR_JOINT_HEAD;
        check("setLiveLock returns LP_NOT_LINKED",
              lp_director_set_live_lock(&live) == LP_NOT_LINKED);
        live.joint = -1;
        check("setLiveLock malformed returns LP_INVALID_ARGUMENT",
              lp_director_set_live_lock(&live) == LP_INVALID_ARGUMENT);
        check("setLiveLock NULL (clear) returns LP_NOT_LINKED",
              lp_director_set_live_lock(nullptr) == LP_NOT_LINKED);
        int32_t changed = 99;
        check("tick returns LP_NOT_LINKED",
              lp_director_tick(&view, &ret, &changed) == LP_NOT_LINKED);
        check("tick NULL current returns LP_INVALID_ARGUMENT",
              lp_director_tick(nullptr, &ret, &changed) == LP_INVALID_ARGUMENT);
        check("frameIndexAt returns -1 when not playing",
              lp_director_frame_index_at(1000L, 30) == -1L);
        float pos[3];
        live.joint = LP_DIRECTOR_JOINT_HEAD;
        check("resolveLock returns LP_NOT_LINKED",
              lp_director_resolve_lock(&live, pos) == LP_NOT_LINKED);
        check("resolveLock NULL target returns LP_INVALID_ARGUMENT",
              lp_director_resolve_lock(nullptr, pos) == LP_INVALID_ARGUMENT);
        live.joint = -1;
        check("resolveLock malformed returns LP_INVALID_ARGUMENT",
              lp_director_resolve_lock(&live, pos) == LP_INVALID_ARGUMENT);
    }

    std::printf("guards:\n");
    {
        float out3[3];
        float out4[4];
        check("guard catmullRom NULL p0 returns 1",
              lp_director_catmull_rom(nullptr, out3, out3, out3, 0.5f, out3) == 1);
        check("guard nlerp NULL a returns 1",
              lp_director_nlerp(nullptr, out4, 0.5f, out4) == 1);
        LpDirectorFrame frame;
        check("guard sampleAt NULL track returns 1",
              lp_director_sample_at(nullptr, 0.0, nullptr, nullptr, &frame) == 1);
        LpDirectorTrack empty;
        std::memset(&empty, 0, sizeof(empty));
        std::strncpy(empty.name, "Empty", sizeof(empty.name) - 1);
        check("guard sampleAt empty track returns 1",
              lp_director_sample_at(&empty, 0.0, nullptr, nullptr, &frame) == 1);
        check("guard segmentLength NULL track is 0.0",
              neard(lp_director_segment_length(nullptr, 0), 0.0, 1e-9));
        check("guard totalDuration NULL track is 0.0",
              neard(lp_director_total_duration(nullptr), 0.0, 1e-9));
        check("guard segmentCount NULL track is 0",
              lp_director_segment_count(nullptr) == 0);
        check("guard meanSpeed NULL track is 0.0",
              neard(lp_director_mean_speed(nullptr, 0), 0.0, 1e-9));
        check("guard isStopSegment NULL track is 0",
              lp_director_is_stop_segment(nullptr, 0) == 0);
        double times[4], durations[4];
        make_standard_track(track, kfs);
        check("guard paceTotalDuration NULL track returns 1",
              lp_director_pace_total_duration(nullptr, 18.0, times, durations, 4) == 1);
        check("guard paceTotalDuration count mismatch returns 1",
              lp_director_pace_total_duration(&track, 18.0, times, durations, 3) == 1);
        check("guard paceEvenSpeed NULL track returns 1",
              lp_director_pace_even_speed(nullptr, times, durations, 4) == 1);
        check("guard paceMoveKeyframe NULL track returns 1",
              lp_director_pace_move_keyframe(nullptr, 1, 5.0, times, durations, 4) == 1);
        check("guard paceSegmentDuration NULL track returns 1",
              lp_director_pace_segment_duration(nullptr, 0, 5.0, times, durations, 4) == 1);
        check("guard paceAddKeyframe NULL track returns 1",
              lp_director_pace_add_keyframe(nullptr, 4.5, times, durations, 5) == 1);
        check("guard paceDeleteKeyframe NULL track returns 1",
              lp_director_pace_delete_keyframe(nullptr, 0, times, durations, 3) == 1);
        check("guard paceAddKeyframe wrong out_count returns 1",
              lp_director_pace_add_keyframe(&track, 4.5, times, durations, 4) == 1);
        check("guard paceDeleteKeyframe wrong out_count returns 1",
              lp_director_pace_delete_keyframe(&track, 0, times, durations, 4) == 1);
    }

    std::printf("director_harness: %d failure(s)\n", failures);
    return failures == 0 ? 0 : 1;
}
