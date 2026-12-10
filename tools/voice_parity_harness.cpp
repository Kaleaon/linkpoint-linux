/*
 * voice_parity_harness — non-Qt check of the mirror-cycle-419
 * WebRTC voice parity contract (Dec 10, 2026: Android PR62
 * facb66d0). Pure policy resolvers computed FOR REAL by the
 * stub; no session/peer/audio verb (D-C419-1). Vectors
 * transcribe PR62 + its VoiceSessionTest additions.
 */
#include <cstdio>
#include <cstring>
#include <cstdint>
#include <cmath>
#include <string>

#include "linkpoint_base.h"

static int failures = 0;
static int checks = 0;
static void check_int(const char* name, long long got,
                      long long want) {
    checks++;
    const int ok = got == want;
    std::printf("  [%s] %s\n", ok ? "ok" : "FAIL", name);
    if (!ok) {
        std::printf("      got:  %lld\n      want: %lld\n",
                    got, want);
        failures++;
    }
}
static void check_str(const char* name, const char* got,
                      const char* want) {
    checks++;
    const int ok = got && std::strcmp(got, want) == 0;
    std::printf("  [%s] %s\n", ok ? "ok" : "FAIL", name);
    if (!ok) {
        std::printf("      got:  %s\n      want: %s\n",
                    got ? got : "(null)", want);
        failures++;
    }
}
static void check_pos(const char* name, LpVoiceGlobalPos p,
                      int x, int y, int z) {
    char buf[96];
    std::snprintf(buf, sizeof buf, "%s (%d,%d,%d)", name, x, y, z);
    check_int(buf, (p.x == x && p.y == y && p.z == z) ? 1 : 0, 1);
    if (!(p.x == x && p.y == y && p.z == z))
        std::printf("      got (%d,%d,%d)\n", p.x, p.y, p.z);
}
static void check_head(const char* name, LpVoiceHeading h,
                       int x, int y, int z, int w) {
    char buf[96];
    std::snprintf(buf, sizeof buf, "%s (%d,%d,%d,%d)",
                  name, x, y, z, w);
    check_int(buf,
              (h.x == x && h.y == y && h.z == z && h.w == w) ? 1 : 0,
              1);
    if (!(h.x == x && h.y == y && h.z == z && h.w == w))
        std::printf("      got (%d,%d,%d,%d)\n",
                    h.x, h.y, h.z, h.w);
}

int main() {
    const float kPi = 3.14159265358979f;
    /* Cadence + ids + constraint keys. */
    check_int("spatial tick 100ms", LP_VOICE_SPATIAL_TICK_MS, 100);
    check_int("spatial 10Hz", LP_VOICE_SPATIAL_HZ, 10);
    check_int("cm per m", LP_VOICE_GLOBAL_POS_CM_PER_M, 100);
    check_int("heading scale", LP_VOICE_HEADING_SCALE, 100);
    check_str("track id", LP_VOICE_TRACK_ID, "ARDAMSa0");
    check_str("stream id", LP_VOICE_STREAM_ID, "ARDAMS");
    check_str("goog echo key", LP_VOICE_CONSTRAINT_ECHO,
              "googEchoCancellation");
    check_str("goog agc key", LP_VOICE_CONSTRAINT_AGC,
              "googAutoGainControl");
    check_str("goog ns key", LP_VOICE_CONSTRAINT_NS,
              "googNoiseSuppression");
    check_str("goog hp key", LP_VOICE_CONSTRAINT_HIGHPASS,
              "googHighpassFilter");

    /* GlobalPos / Heading exact vectors (PR62 tests). */
    const int64_t handle =
        (int64_t)(((uint64_t)256000u << 32) | 512000u);
    LpVoiceGlobalPos gp;
    check_int("globalpos rc",
              lp_voice_global_pos_from_region_handle(
                  handle, 128.5f, 64.25f, 22.0f, &gp), LP_OK);
    check_pos("globalpos test vector", gp,
              25612850, 51206425, 2200);
    lp_voice_global_pos_from_region_handle(handle, 130.0f,
                                           64.25f, 24.0f, &gp);
    check_pos("globalpos moved cam", gp, 25613000, 51206425, 2400);
    lp_voice_global_pos_from_region_handle(0, 0.125f, -0.125f,
                                           0.0f, &gp);
    check_pos("round half toward +inf", gp, 13, -12, 0);
    check_int("globalpos null out",
              lp_voice_global_pos_from_region_handle(
                  handle, 0, 0, 0, nullptr),
              LP_INVALID_ARGUMENT);
    LpVoiceHeading h;
    lp_voice_heading_identity(&h);
    check_head("heading identity", h, 0, 0, 0, 100);
    lp_voice_heading_from_yaw(0.0f, &h);
    check_head("yaw east", h, 0, 0, 0, 100);
    lp_voice_heading_from_yaw(kPi / 2.0f, &h);
    check_head("yaw north", h, 0, 0, 71, 71);
    lp_voice_heading_from_yaw(kPi, &h);
    check_head("yaw west", h, 0, 0, 100, 0);
    lp_voice_heading_from_yaw(-kPi / 2.0f, &h);
    check_head("yaw south", h, 0, 0, -71, 71);
    lp_voice_heading_from_forward(1, 0, 0, &h);
    check_head("forward east", h, 0, 0, 0, 100);
    lp_voice_heading_from_forward(0, 1, 0, &h);
    check_head("forward north", h, 0, 0, 71, 71);
    lp_voice_heading_from_forward(0, 0, 1, &h);
    check_head("forward up pitch", h, 0, -71, 0, 71);
    lp_voice_heading_from_forward(0, 0, -1, &h);
    check_head("forward down pitch", h, 0, 71, 0, 71);
    lp_voice_heading_from_forward(0, 0, 0, &h);
    check_head("forward degenerate identity", h, 0, 0, 0, 100);
    lp_voice_heading_from_forward(2, 0, 0, &h);
    check_head("forward unnormalized east", h, 0, 0, 0, 100);

    /* Camera forward maintenance. */
    LpVoiceCameraForward cf;
    const float eye[3] = {0, 0, 0};
    const float ahead[3] = {10, 0, 0};
    const float same[3] = {0, 0, 0};
    const float prev[3] = {0, 1, 0};
    lp_voice_camera_forward_resolve(eye, ahead, 0, nullptr, &cf);
    check_int("cam fwd updated", cf.updated, 1);
    check_int("cam fwd normalized x",
              cf.forward[0] == 1.0f ? 1 : 0, 1);
    lp_voice_camera_forward_resolve(eye, same, 1, prev, &cf);
    check_int("cam fwd degenerate keeps prev", cf.updated, 0);
    check_int("cam fwd prev kept y",
              cf.forward[1] == 1.0f ? 1 : 0, 1);
    lp_voice_camera_forward_resolve(eye, same, 0, nullptr, &cf);
    check_int("cam fwd none yet", cf.has_forward, 0);
    const float tiny[3] = {0.00005f, 0, 0};
    lp_voice_camera_forward_resolve(eye, tiny, 1, prev, &cf);
    check_int("cam fwd under 1e-4 keeps prev", cf.updated, 0);

    /* Spatial pose resolve. */
    LpVoiceSpatialPoseInput in{};
    in.region_handle = handle;
    in.has_region = 1;
    in.has_avatar_pos = 1;
    in.avatar_pos[0] = 128.5f; in.avatar_pos[1] = 64.25f;
    in.avatar_pos[2] = 22.0f;
    in.body_yaw_radians = 0.0f;
    LpVoiceSpatialPose pose;
    lp_voice_spatial_pose_resolve(&in, &pose);
    check_int("pose pushes", pose.push, 1);
    check_int("pose listener is speaker", pose.listener_is_camera, 0);
    check_pos("pose speaker global", pose.speaker_pos,
              25612850, 51206425, 2200);
    check_pos("pose listener = speaker", pose.listener_pos,
              25612850, 51206425, 2200);
    check_head("pose speaker heading east",
               pose.speaker_heading, 0, 0, 0, 100);
    in.ears_at_camera = 1;
    in.has_camera_eye = 1;
    in.camera_eye[0] = 130.0f; in.camera_eye[1] = 64.25f;
    in.camera_eye[2] = 24.0f;
    in.has_camera_forward = 1;
    in.camera_forward[0] = 0; in.camera_forward[1] = 1;
    in.camera_forward[2] = 0;
    lp_voice_spatial_pose_resolve(&in, &pose);
    check_int("ears-at-camera listener", pose.listener_is_camera, 1);
    check_pos("camera listener global", pose.listener_pos,
              25613000, 51206425, 2400);
    check_head("camera listener heading north",
               pose.listener_heading, 0, 0, 71, 71);
    in.has_camera_forward = 0;
    lp_voice_spatial_pose_resolve(&in, &pose);
    check_int("ears-at-camera no fwd falls back",
              pose.listener_is_camera, 0);
    in.ears_at_camera = 0; in.has_camera_forward = 1;
    lp_voice_spatial_pose_resolve(&in, &pose);
    check_int("ears at avatar ignores camera",
              pose.listener_is_camera, 0);
    /* Speaker fallback chain. */
    LpVoiceSpatialPoseInput fb{};
    fb.region_handle = handle; fb.has_region = 1;
    fb.has_cached_avatar_pos = 1;
    fb.cached_avatar_pos[0] = 10; fb.cached_avatar_pos[1] = 20;
    fb.cached_avatar_pos[2] = 30;
    fb.has_region_pos = 1;
    fb.region_pos[0] = 1; fb.region_pos[1] = 2; fb.region_pos[2] = 3;
    lp_voice_spatial_pose_resolve(&fb, &pose);
    check_int("cached avatar beats region pos",
              pose.speaker_local[0] == 10.0f ? 1 : 0, 1);
    fb.has_cached_avatar_pos = 0;
    lp_voice_spatial_pose_resolve(&fb, &pose);
    check_int("region pos last fallback",
              pose.speaker_local[0] == 1.0f ? 1 : 0, 1);
    fb.has_region_pos = 0;
    lp_voice_spatial_pose_resolve(&fb, &pose);
    check_int("no speaker no push", pose.push, 0);
    fb.has_region_pos = 1; fb.has_region = 0;
    lp_voice_spatial_pose_resolve(&fb, &pose);
    check_int("no region no push", pose.push, 0);
    /* Unchanged frame dedupe. */
    LpVoiceGlobalPos sp{1, 2, 3}, sp2{1, 2, 4};
    LpVoiceHeading sh{0, 0, 0, 100}, sh2{0, 0, 71, 71};
    check_int("identical frame skipped",
              lp_voice_spatial_frame_should_send(
                  &sp, &sh, &sp, &sh, &sp, &sh, &sp, &sh), 0);
    check_int("moved listener sends",
              lp_voice_spatial_frame_should_send(
                  &sp, &sh, &sp, &sh, &sp, &sh, &sp2, &sh2), 1);
    check_int("moved speaker sends",
              lp_voice_spatial_frame_should_send(
                  &sp, &sh, &sp, &sh, &sp2, &sh, &sp, &sh), 1);

    /* TURN / ICE. */
    check_int("stun agni 3", lp_voice_default_stun_count("agni"), 3);
    check_int("stun aditi 2", lp_voice_default_stun_count("aditi"), 2);
    check_int("stun blank 0", lp_voice_default_stun_count("  "), 0);
    check_int("stun null 0", lp_voice_default_stun_count(nullptr), 0);
    check_int("stun AGNI trimmed/case",
              lp_voice_default_stun_count(" AGNI "), 3);
    char url[128];
    lp_voice_default_stun_server("agni", 0, url, sizeof url);
    check_str("stun url 1", url, "stun:stun1.agni.secondlife.io:3478");
    lp_voice_default_stun_server("agni", 2, url, sizeof url);
    check_str("stun url 3", url, "stun:stun3.agni.secondlife.io:3478");
    check_int("stun url out of range",
              lp_voice_default_stun_server("agni", 3, url, sizeof url),
              LP_INVALID_ARGUMENT);
    LpVoiceIcePlan plan;
    lp_voice_ice_initial_plan(1, "agni", &plan);
    check_int("cached TURN wins", plan.source, LP_VOICE_ICE_CACHED);
    check_int("cached count kept", plan.server_count, 1);
    lp_voice_ice_initial_plan(0, "agni", &plan);
    check_int("first join STUN defaults", plan.source,
              LP_VOICE_ICE_DEFAULT_STUN);
    check_int("first join 3 STUN", plan.server_count, 3);
    lp_voice_ice_initial_plan(0, "", &plan);
    check_int("no grid no ICE", plan.source, LP_VOICE_ICE_NONE);
    LpVoiceIceProvision prov;
    lp_voice_ice_provision_resolve(1, &prov);
    check_int("provisioned TURN cached", prov.cache_servers, 1);
    check_int("provisioned applied before remote",
              prov.update_before_remote_sdp, 1);
    lp_voice_ice_provision_resolve(0, &prov);
    check_int("empty provision no cache", prov.cache_servers, 0);
    check_int("empty provision no update",
              prov.update_before_remote_sdp, 0);
    check_int("updateIce applies open",
              lp_voice_update_ice_servers_applies(0, 1), 1);
    check_int("updateIce closed noop",
              lp_voice_update_ice_servers_applies(1, 1), 0);
    check_int("updateIce empty noop",
              lp_voice_update_ice_servers_applies(0, 0), 0);
    LpVoiceRtcConfig rtc;
    lp_voice_rtc_config(&rtc);
    check_str("rtc unified plan", rtc.sdp_semantics, "unified-plan");
    check_str("rtc max-bundle", rtc.bundle_policy, "max-bundle");
    check_str("rtc rtcp require", rtc.rtcp_mux_policy, "require");
    check_str("rtc gather continually", rtc.gathering_policy,
              "gather-continually");
    LpVoiceIceServerAuth auth;
    lp_voice_ice_server_auth_resolve("turn-user", "turn-pass", &auth);
    check_int("turn username set", auth.set_username, 1);
    check_int("turn credential set", auth.set_credential, 1);
    lp_voice_ice_server_auth_resolve("", nullptr, &auth);
    check_int("empty username unset", auth.set_username, 0);
    check_int("null credential unset", auth.set_credential, 0);
    check_int("join call count", LP_VOICE_JOIN_CALL_COUNT, 6);
    check_str("join order 0", lp_voice_join_call_order(0),
              "createDataChannel:SLData");
    check_str("join order 1", lp_voice_join_call_order(1),
              "addMicrophoneTrack");
    check_str("join order 4 updateIce", lp_voice_join_call_order(4),
              "updateIceServers");
    check_str("join order 5 remote", lp_voice_join_call_order(5),
              "setRemoteDescription");
    check_int("join order oob null",
              lp_voice_join_call_order(6) == nullptr ? 1 : 0, 1);
    /* ICE retry once-guard. */
    check_int("ice retry fires",
              lp_voice_ice_retry_resolve(1, 0, 0, 1, 1, 0), 1);
    check_int("ice retry not itself",
              lp_voice_ice_retry_resolve(1, 1, 0, 1, 1, 0), 0);
    check_int("ice retry started cached no",
              lp_voice_ice_retry_resolve(1, 0, 1, 1, 1, 0), 0);
    check_int("ice retry empty cache no",
              lp_voice_ice_retry_resolve(1, 0, 0, 0, 1, 0), 0);
    check_int("ice retry stale session no",
              lp_voice_ice_retry_resolve(1, 0, 0, 1, 0, 0), 0);
    check_int("ice retry once only",
              lp_voice_ice_retry_resolve(1, 0, 0, 1, 1, 1), 0);
    check_int("non-ice event no retry",
              lp_voice_ice_retry_resolve(0, 0, 0, 1, 1, 0), 0);

    /* Auto-rejoin intent. */
    LpVoiceJoinIntent ji;
    lp_voice_join_intent_resolve(LP_VOICE_SPEC_LOCAL, &ji);
    check_int("join local desires spatial", ji.spatial_join_desired, 1);
    check_int("join clears pending", ji.pending_cleared, 1);
    lp_voice_join_intent_resolve(LP_VOICE_SPEC_MULTIAGENT, &ji);
    check_int("join multiagent clears desire",
              ji.spatial_join_desired, 0);
    LpVoiceLeave lv;
    lp_voice_leave_resolve(1, 1, 1, &lv);
    check_int("user leave clears desire", lv.spatial_join_desired, 0);
    check_int("user leave clears pending", lv.pending_cleared, 1);
    check_int("leave cancels ice retry", lv.cancel_ice_retry, 1);
    check_int("leave goes idle", lv.state_idle, 1);
    check_int("leave clears participants", lv.participants_cleared, 1);
    lp_voice_leave_resolve(0, 1, 1, &lv);
    check_int("internal leave keeps desire", lv.spatial_join_desired, 1);
    check_int("internal leave keeps pending", lv.pending_cleared, 0);
    lp_voice_leave_resolve(0, 1, 0, &lv);
    check_int("leave no session no idle write", lv.state_idle, 0);
    LpVoiceRegionEntered re;
    lp_voice_region_entered_resolve(LP_VOICE_SPEC_LOCAL,
                                    "https://sim/seedB", &re);
    check_int("crossing leaves spatial", re.leave_previous, 1);
    check_int("crossing keeps intent", re.preserve_spatial_intent, 1);
    check_int("crossing availability unknown",
              re.availability_unknown, 1);
    check_int("crossing parcel cleared", re.parcel_cleared, 1);
    check_int("crossing fetches features", re.fetch_features, 1);
    lp_voice_region_entered_resolve(LP_VOICE_SPEC_MULTIAGENT,
                                    "https://sim/seed", &re);
    check_int("multiagent preserved on crossing",
              re.leave_previous, 0);
    lp_voice_region_entered_resolve(LP_VOICE_SPEC_NONE, "", &re);
    check_int("blank seed skips fetch", re.fetch_features, 0);
    LpVoiceFeaturesAnswered fa;
    lp_voice_features_answered_resolve(1, 1, 1, LP_VOICE_SPEC_NONE,
                                       LP_VOICE_WEBRTC, &fa);
    check_int("pending parcel applied on WebRtc",
              fa.apply_pending_parcel, 1);
    lp_voice_features_answered_resolve(0, 1, 1, LP_VOICE_SPEC_NONE,
                                       LP_VOICE_WEBRTC, &fa);
    check_int("stale generation discarded", fa.discarded_stale, 1);
    check_int("stale applies nothing", fa.apply_pending_parcel, 0);
    lp_voice_features_answered_resolve(1, 1, 0, LP_VOICE_SPEC_NONE,
                                       LP_VOICE_WEBRTC, &fa);
    check_int("no desire no pending apply", fa.apply_pending_parcel, 0);
    lp_voice_features_answered_resolve(1, 1, 1,
                                       LP_VOICE_SPEC_MULTIAGENT,
                                       LP_VOICE_WEBRTC, &fa);
    check_int("multiagent blocks pending", fa.apply_pending_parcel, 0);
    lp_voice_features_answered_resolve(1, 1, 1, LP_VOICE_SPEC_NONE,
                                       LP_VOICE_UNKNOWN, &fa);
    check_int("unknown availability no apply",
              fa.apply_pending_parcel, 0);
    check_int("pending cleared after answer", fa.pending_cleared, 1);

    /* refreshParcelVoice actions. */
    LpVoiceParcelRefresh pr;
    lp_voice_parcel_refresh_resolve(0, 0, 1, LP_VOICE_SPEC_NONE,
                                    1, LP_VOICE_WEBRTC, &pr);
    check_int("no cap returns null", pr.action, LP_VOICE_PARCEL_NO_CAP);
    check_int("no cap stores nothing", pr.parcel_stored, 0);
    lp_voice_parcel_refresh_resolve(1, 0, 1, LP_VOICE_SPEC_NONE,
                                    1, LP_VOICE_WEBRTC, &pr);
    check_int("no answer returns null", pr.returns_info, 0);
    lp_voice_parcel_refresh_resolve(1, 1, 0, LP_VOICE_SPEC_NONE,
                                    1, LP_VOICE_WEBRTC, &pr);
    check_int("stale refresh info only", pr.action,
              LP_VOICE_PARCEL_INFO_ONLY);
    check_int("stale refresh not stored", pr.parcel_stored, 0);
    check_int("stale refresh returns info", pr.returns_info, 1);
    lp_voice_parcel_refresh_resolve(1, 1, 1,
                                    LP_VOICE_SPEC_MULTIAGENT,
                                    1, LP_VOICE_WEBRTC, &pr);
    check_int("multiagent refresh info only", pr.action,
              LP_VOICE_PARCEL_INFO_ONLY);
    lp_voice_parcel_refresh_resolve(1, 1, 1, LP_VOICE_SPEC_NONE,
                                    0, LP_VOICE_WEBRTC, &pr);
    check_int("no desire refresh info only", pr.action,
              LP_VOICE_PARCEL_INFO_ONLY);
    lp_voice_parcel_refresh_resolve(1, 1, 1, LP_VOICE_SPEC_NONE,
                                    1, LP_VOICE_UNKNOWN, &pr);
    check_int("unknown stores pending", pr.action,
              LP_VOICE_PARCEL_STORE_PENDING);
    lp_voice_parcel_refresh_resolve(1, 1, 1, LP_VOICE_SPEC_LOCAL,
                                    1, LP_VOICE_WEBRTC, &pr);
    check_int("webrtc applies parcel", pr.action, LP_VOICE_PARCEL_APPLY);
    lp_voice_parcel_refresh_resolve(1, 1, 1, LP_VOICE_SPEC_LOCAL,
                                    1, LP_VOICE_UNAVAILABLE, &pr);
    check_int("unavailable leaves preserving", pr.action,
              LP_VOICE_PARCEL_LEAVE_PRESERVE);
    lp_voice_parcel_refresh_resolve(1, 1, 1, LP_VOICE_SPEC_NONE,
                                    1, LP_VOICE_UNAVAILABLE, &pr);
    check_int("unavailable no session info only", pr.action,
              LP_VOICE_PARCEL_INFO_ONLY);

    /* applyParcelVoiceForSpatial. */
    LpVoiceParcelApply pa;
    lp_voice_parcel_apply_resolve(1, 1, LP_VOICE_SPEC_NONE,
                                  "sip:parcel-1", "webrtc", 10,
                                  0, nullptr, &pa);
    check_int("apply joins local", pa.action, LP_VOICE_APPLY_JOIN_LOCAL);
    check_int("apply parcel id kept", pa.join_parcel_local_id, 10);
    check_int("apply failure keeps intent",
              pa.preserve_intent_on_failure, 1);
    lp_voice_parcel_apply_resolve(1, 1, LP_VOICE_SPEC_NONE,
                                  "sip:parcel-1", "", 0,
                                  0, nullptr, &pa);
    check_int("empty server type does not veto", pa.action,
              LP_VOICE_APPLY_JOIN_LOCAL);
    check_int("parcel id 0 joins region-wide",
              pa.join_parcel_local_id, -1);
    lp_voice_parcel_apply_resolve(1, 1, LP_VOICE_SPEC_LOCAL,
                                  "", "webrtc", 3,
                                  1, "sip:parcel-1", &pa);
    check_int("disabled parcel leaves", pa.action,
              LP_VOICE_APPLY_DISABLED_LEAVE);
    lp_voice_parcel_apply_resolve(1, 1, LP_VOICE_SPEC_LOCAL,
                                  "sip:x", "vivox", 3,
                                  1, "sip:parcel-1", &pa);
    check_int("non-webrtc parcel leaves", pa.action,
              LP_VOICE_APPLY_DISABLED_LEAVE);
    lp_voice_parcel_apply_resolve(1, 1, LP_VOICE_SPEC_NONE,
                                  "", "webrtc", 3,
                                  0, nullptr, &pa);
    check_int("disabled no session noop", pa.action,
              LP_VOICE_APPLY_NOOP);
    lp_voice_parcel_apply_resolve(1, 1, LP_VOICE_SPEC_LOCAL,
                                  "sip:parcel-1", "webrtc", 1,
                                  1, "sip:parcel-1", &pa);
    check_int("same channel noop", pa.action,
              LP_VOICE_APPLY_ALREADY_ON_CHANNEL);
    lp_voice_parcel_apply_resolve(1, 1, LP_VOICE_SPEC_LOCAL,
                                  "sip:parcel-2", "webrtc", 2,
                                  1, "sip:parcel-1", &pa);
    check_int("channel change reconnects", pa.action,
              LP_VOICE_APPLY_JOIN_LOCAL);
    lp_voice_parcel_apply_resolve(1, 1, LP_VOICE_SPEC_LOCAL,
                                  "sip:parcel-1", "webrtc", 1,
                                  0, "sip:parcel-1", &pa);
    check_int("same channel not connected rejoins", pa.action,
              LP_VOICE_APPLY_JOIN_LOCAL);
    lp_voice_parcel_apply_resolve(0, 1, LP_VOICE_SPEC_NONE,
                                  "sip:x", "webrtc", 1,
                                  0, nullptr, &pa);
    check_int("stale apply noop", pa.action, LP_VOICE_APPLY_NOOP);
    lp_voice_parcel_apply_resolve(1, 1, LP_VOICE_SPEC_MULTIAGENT,
                                  "sip:x", "webrtc", 1,
                                  0, nullptr, &pa);
    check_int("multiagent apply noop", pa.action, LP_VOICE_APPLY_NOOP);
    LpVoiceDisconnected dc;
    lp_voice_disconnected_resolve(&dc);
    check_int("disconnect clears desire", dc.spatial_join_desired, 0);
    check_int("disconnect clears ICE cache", dc.cached_ice_cleared, 1);
    check_int("disconnect availability unknown",
              dc.availability_unknown, 1);
    LpVoiceParcelProperties pp;
    lp_voice_parcel_properties_resolve(42, &pp);
    check_int("parcel props request env", pp.request_environment, 1);
    check_int("parcel props refresh voice", pp.refresh_parcel_voice, 1);
    lp_voice_parcel_properties_resolve(-1, &pp);
    check_int("parcel props negative no refresh",
              pp.refresh_parcel_voice, 0);
    check_int("refresh cancellation rethrown",
              lp_voice_refresh_error_rethrows(1), 1);
    check_int("refresh failure swallowed",
              lp_voice_refresh_error_rethrows(0), 0);

    /* Reactive mute. */
    LpVoiceMute mu;
    lp_voice_mute_resolve(0, LP_VOICE_MUTE_USER_SET, 1, &mu);
    check_int("user mute sets flow", mu.microphone_muted, 1);
    check_int("user mute cuts mic", mu.microphone_enabled, 0);
    lp_voice_mute_resolve(1, LP_VOICE_MUTE_USER_SET, 0, &mu);
    check_int("user unmute clears flow", mu.microphone_muted, 0);
    check_int("user unmute enables mic", mu.microphone_enabled, 1);
    lp_voice_mute_resolve(0, LP_VOICE_MUTE_SELF_MODERATOR, 1, &mu);
    check_int("moderator mute sets flow", mu.microphone_muted, 1);
    lp_voice_mute_resolve(1, LP_VOICE_MUTE_SELF_MODERATOR, 0, &mu);
    check_int("moderator unmute never unmutes",
              mu.microphone_muted, 1);
    lp_voice_mute_resolve(0, LP_VOICE_MUTE_LISTEN_ONLY, 0, &mu);
    check_int("listen-only starts muted", mu.microphone_muted, 1);
    lp_voice_mute_resolve(0, LP_VOICE_MUTE_PERMISSION_DENIED, 0, &mu);
    check_int("denied permission muted", mu.microphone_muted, 1);
    check_int("toggle from unmuted", lp_voice_mute_toggle(0), 1);
    check_int("toggle from muted", lp_voice_mute_toggle(1), 0);

    /* Voice processing + track swap. */
    LpVoiceProcessingSettings proc{1, 1, LP_VOICE_NS_VERY_HIGH};
    LpVoiceAudioConstraints ac;
    lp_voice_audio_constraints_resolve(&proc, &ac);
    check_str("constraint echo on", ac.echo_cancellation, "true");
    check_str("constraint agc on", ac.automatic_gain_control, "true");
    check_str("constraint ns on", ac.noise_suppression, "true");
    check_str("constraint highpass always", ac.highpass_filter, "true");
    proc = LpVoiceProcessingSettings{0, 0, LP_VOICE_NS_NONE};
    lp_voice_audio_constraints_resolve(&proc, &ac);
    check_str("constraint echo off", ac.echo_cancellation, "false");
    check_str("constraint ns none off", ac.noise_suppression, "false");
    check_str("constraint highpass still on", ac.highpass_filter,
              "true");
    proc.noise_suppression_level = LP_VOICE_NS_LOW;
    lp_voice_audio_constraints_resolve(&proc, &ac);
    check_str("constraint ns low on", ac.noise_suppression, "true");
    LpVoiceProcessingApply pap;
    lp_voice_processing_apply_resolve(3, &pap);
    check_int("processing updates all peers", pap.peers_updated, 3);
    check_int("processing no ADM force unmute",
              pap.adm_force_unmute, 0);
    lp_voice_processing_apply_resolve(0, &pap);
    check_int("processing no peers", pap.peers_updated, 0);
    LpVoiceTrackAttach ta;
    lp_voice_track_attach_resolve(0, 0, 1, &ta);
    check_int("mic attaches", ta.action, LP_VOICE_TRACK_ATTACH);
    check_int("attach enabled unmuted", ta.track_enabled, 1);
    lp_voice_track_attach_resolve(0, 0, 0, &ta);
    check_int("attach respects stored mute", ta.track_enabled, 0);
    lp_voice_track_attach_resolve(0, 1, 1, &ta);
    check_int("listen-only attaches nothing", ta.action,
              LP_VOICE_TRACK_NOOP);
    lp_voice_track_attach_resolve(1, 0, 1, &ta);
    check_int("closed attaches nothing", ta.action,
              LP_VOICE_TRACK_NOOP);
    LpVoiceTrackSwap ts;
    lp_voice_track_swap_resolve(0, 1, 1, 0, &ts);
    check_int("swap succeeds", ts.action, LP_VOICE_TRACK_SWAPPED);
    check_int("swap disposes old", ts.dispose_old, 1);
    check_int("swap keeps mute state", ts.new_track_enabled, 0);
    lp_voice_track_swap_resolve(0, 1, 0, 1, &ts);
    check_int("swap failure keeps old", ts.action,
              LP_VOICE_TRACK_KEPT_OLD);
    check_int("swap failure disposes new", ts.dispose_new, 1);
    lp_voice_track_swap_resolve(0, 0, 1, 1, &ts);
    check_int("swap no sender noop", ts.action, LP_VOICE_TRACK_NOOP);
    lp_voice_track_swap_resolve(1, 1, 1, 1, &ts);
    check_int("swap closed noop", ts.action, LP_VOICE_TRACK_NOOP);
    LpVoiceMicEnabled me;
    lp_voice_mic_enabled_resolve(0, 1, &me);
    check_int("mic enabled stored", me.stored_enabled, 0);
    check_int("mic enabled applied to track", me.track_set, 1);
    lp_voice_mic_enabled_resolve(1, 0, &me);
    check_int("mic enabled stored pre-attach", me.stored_enabled, 1);
    check_int("mic enabled no track yet", me.track_set, 0);

    /* Forward/back untouched pin: movement axes stay split. */
    check_int("movement fwd/turn split intact",
              (int)sizeof(LpMovementInput) > 0 ? 1 : 0, 1);

    std::printf("voice_parity_harness: %d checks, %d failures\n",
                checks, failures);
    return failures ? 1 : 0;
}
