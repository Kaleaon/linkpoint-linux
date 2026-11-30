/*
 * linkpoint_base STUB — for the login_harness link-check ONLY.
 *
 * SPDX-License-Identifier: MIT
 *
 * Implements include/linkpoint_base.h with functions that always fail
 * honestly (lp_login returns 1, "base not linked"). This exists so the
 * harness proves the ABI signatures compile, link and run — it NEVER
 * performs a login, never touches the network, and MUST NEVER SHIP.
 * The real implementation is the linkpoint-base linuxX64 shared
 * library, once the base exports this ABI (base-side work, not this
 * repo). Any test that passes against this stub proves the harness,
 * not the login.
 */
#include "linkpoint_base.h"

#include <cstring>

extern "C" {

int lp_login(const LpLoginRequest* request, LpLoginResult* out,
             char* error_buf, size_t error_buf_len,
             char* error_code, size_t error_code_len) {
    (void)request;
    (void)out;
    if (error_buf != nullptr && error_buf_len > 0) {
        const char* msg = "linkpoint-base shared library not linked (stub)";
        std::strncpy(error_buf, msg, error_buf_len - 1);
        error_buf[error_buf_len - 1] = '\0';
    }
    if (error_code != nullptr && error_code_len > 0) {
        const char* code = "base_not_linked";
        std::strncpy(error_code, code, error_code_len - 1);
        error_code[error_code_len - 1] = '\0';
    }
    return 1;
}

void lp_logout(void) {
    /* Stub: no session exists. */
}

const char* lp_base_version(void) {
    return LINKPOINT_BASE_ABI_VERSION "-stub";
}

/* ---- Animesh (U-58) — stub: every call fails honestly. ---------- */

int lp_animesh_get_settings(LpAnimeshSettings* out) {
    /* No base linked: report the viewer defaults the shell would
     * have received, but return failure so no caller mistakes the
     * stub for the real core. */
    if (out != nullptr) {
        out->allow_left_click = 0;
        out->max_legal_offset = 3.0f;
        out->max_legal_size = 64.0f;
        out->debug = 0;
    }
    return 1; /* base_not_linked */
}

int lp_animesh_set_settings(const LpAnimeshSettings* settings) {
    (void)settings;
    return 1; /* base_not_linked */
}

int lp_animesh_is_animesh(const char* object_id) {
    (void)object_id;
    return -1; /* unknown / base not linked */
}

int lp_animesh_request_rig(int64_t local_id) {
    (void)local_id;
    return 0; /* no fetch started */
}

int lp_animesh_pose_count(const char* root_id) {
    (void)root_id;
    return -1; /* unknown / base not linked */
}

int lp_animesh_pose_joint(const char* root_id, int32_t index,
                          char* name_buf, size_t name_buf_len,
                          float pos_xyz[3], float rot_xyzw[4]) {
    (void)root_id;
    (void)index;
    if (name_buf != nullptr && name_buf_len > 0) name_buf[0] = '\0';
    if (pos_xyz != nullptr) {
        pos_xyz[0] = pos_xyz[1] = pos_xyz[2] = 0.0f;
    }
    if (rot_xyzw != nullptr) {
        rot_xyzw[0] = rot_xyzw[1] = rot_xyzw[2] = 0.0f;
        rot_xyzw[3] = 1.0f;
    }
    return 1; /* base_not_linked */
}

int lp_animesh_bounds(const char* root_id, LpAabb* out) {
    (void)root_id;
    if (out != nullptr) {
        out->min_x = out->min_y = out->min_z = 0.0f;
        out->max_x = out->max_y = out->max_z = 0.0f;
    }
    return -1; /* unknown / base not linked */
}

int64_t lp_animesh_control_cost(const char* root_id) {
    (void)root_id;
    return -1; /* unknown / base not linked */
}

int64_t lp_animesh_complexity_for(const char* object_id) {
    (void)object_id;
    return -1; /* unknown / base not linked */
}

/* ---- Sun/moon light at night (E-1, design §6) — stub. ----------- */
/* Every call fails honestly (rc 1). The neither-up values are the
 * only safe fill: black diffuse + direction (0,0,-1) is what the
 * viewer itself uses when neither body is up, so a caller that
 * ignores the return code still lights nothing — but callers must
 * check the return code; these are NOT live values. */

int lp_env_light_state(LpEnvLightState* out) {
    if (out != nullptr) {
        out->sun_up = 0;
        out->moon_up = 0;
        out->light_direction[0] = 0.0f;
        out->light_direction[1] = 0.0f;
        out->light_direction[2] = -1.0f;
        out->light_diffuse[0] = 0.0f;
        out->light_diffuse[1] = 0.0f;
        out->light_diffuse[2] = 0.0f;
        out->sun_direction[0] = 0.0f;
        out->sun_direction[1] = 0.0f;
        out->sun_direction[2] = 1.0f;
        out->moon_direction[0] = 0.0f;
        out->moon_direction[1] = 0.0f;
        out->moon_direction[2] = -1.0f;
        out->sun_diffuse[0] = 0.0f;
        out->sun_diffuse[1] = 0.0f;
        out->sun_diffuse[2] = 0.0f;
        out->moon_diffuse[0] = 0.0f;
        out->moon_diffuse[1] = 0.0f;
        out->moon_diffuse[2] = 0.0f;
        out->scene_light_strength = 3.0f; /* member default, llsettingsvo.h:119 */
        out->sun_intensity = 3.0f;        /* non-classic ×3.0, deferredUtil:615 */
    }
    return 1; /* base_not_linked */
}

int lp_env_light_diffuse(float rgb[3]) {
    if (rgb != nullptr) {
        rgb[0] = rgb[1] = rgb[2] = 0.0f; /* black — neither-up value */
    }
    return 1; /* base_not_linked */
}

int lp_env_light_direction(float xyz[3]) {
    if (xyz != nullptr) {
        xyz[0] = 0.0f;
        xyz[1] = 0.0f;
        xyz[2] = -1.0f; /* neither-up direction */
    }
    return 1; /* base_not_linked */
}

int lp_env_water_light_color(float rgb[3]) {
    if (rgb != nullptr) {
        rgb[0] = rgb[1] = rgb[2] = 0.0f; /* black — neither-up value */
    }
    return 1; /* base_not_linked */
}

int lp_env_scene_light_strength(float* out) {
    if (out != nullptr) *out = 3.0f; /* member default, llsettingsvo.h:119 */
    return 1; /* base_not_linked */
}

} // extern "C"
