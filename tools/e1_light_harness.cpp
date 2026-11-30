/*
 * e1_light_harness — non-Qt check of the linkpoint-base C ABI
 * sun/moon light surface (E-1, design §6).
 *
 * SPDX-License-Identifier: MIT
 *
 * Calls every lp_env_* declaration in include/linkpoint_base.h
 * (light state, light diffuse, light direction, water light
 * colour, scene light strength) against the labelled stub and
 * reports what each returns. Against the stub every call must
 * report base_not_linked (rc 1) — that is the expected result and
 * proves the header, the request shapes and the link all work.
 * The stub fills the neither-up values (black diffuse, direction
 * (0,0,-1)) alongside the failure code, exactly as the viewer does
 * when neither body is up; the harness checks those fills match
 * the neither-up rule while insisting the return code is failure,
 * so a caller that ignored rc would still light nothing — but no
 * caller may treat them as live values.
 *
 * Against the real linkpoint-base.so (once the base exports the
 * ABI) the same binary shape exercises the real surface; run it
 * then after a login against the local OpenSim
 * (http://127.0.0.1:9000/) across a day-cycle step, checking the
 * up-body rule (sun diffuse by day, moon diffuse by night, black
 * + (0,0,-1) in the neither-up window) and the 3.0f intensity
 * constant.
 *
 * The 3.0f sun intensity is NOT a gap to probe for a fix: it
 * matches the official viewer's non-classic ×3.0
 * (deferredUtil:615). The harness asserts the constant is 3.0f
 * when the base is linked; against the stub it asserts only the
 * failure code.
 */
#include <cstdio>

#include "linkpoint_base.h"

static int failures = 0;

static void check(const char* name, int condition) {
    std::printf("  [%s] %s\n", condition ? "ok" : "FAIL", name);
    if (!condition) failures++;
}

int main() {
    std::printf("lp_base_version: %s\n", lp_base_version());

    LpEnvLightState st{};
    int rc = lp_env_light_state(&st);
    std::printf("lp_env_light_state: rc=%d (expect 1 vs stub)\n", rc);
    std::printf("  sun_up=%d moon_up=%d\n", st.sun_up, st.moon_up);
    std::printf("  light_direction=(%.2f, %.2f, %.2f) "
                "(expect (0, 0, -1) neither-up fill)\n",
                st.light_direction[0], st.light_direction[1],
                st.light_direction[2]);
    std::printf("  light_diffuse=(%.2f, %.2f, %.2f) "
                "(expect (0, 0, 0) black fill)\n",
                st.light_diffuse[0], st.light_diffuse[1],
                st.light_diffuse[2]);
    std::printf("  scene_light_strength=%.2f sun_intensity=%.2f "
                "(expect 3.00 / 3.00 fills)\n",
                st.scene_light_strength, st.sun_intensity);
    check("state rc is failure vs stub", rc != 0);
    check("stub fill: neither-up direction (0,0,-1)",
          st.light_direction[0] == 0.0f && st.light_direction[1] == 0.0f &&
          st.light_direction[2] == -1.0f);
    check("stub fill: neither-up diffuse black",
          st.light_diffuse[0] == 0.0f && st.light_diffuse[1] == 0.0f &&
          st.light_diffuse[2] == 0.0f);
    check("stub fill: sun_intensity is the 3.0f constant",
          st.sun_intensity == 3.0f);

    float rgb[3] = {};
    rc = lp_env_light_diffuse(rgb);
    std::printf("lp_env_light_diffuse: rc=%d rgb=(%.2f, %.2f, %.2f) "
                "(expect rc 1, black)\n",
                rc, rgb[0], rgb[1], rgb[2]);
    check("diffuse rc is failure vs stub", rc != 0);
    check("diffuse fill is black",
          rgb[0] == 0.0f && rgb[1] == 0.0f && rgb[2] == 0.0f);

    float xyz[3] = {};
    rc = lp_env_light_direction(xyz);
    std::printf("lp_env_light_direction: rc=%d xyz=(%.2f, %.2f, %.2f) "
                "(expect rc 1, (0, 0, -1))\n",
                rc, xyz[0], xyz[1], xyz[2]);
    check("direction rc is failure vs stub", rc != 0);
    check("direction fill is (0,0,-1)",
          xyz[0] == 0.0f && xyz[1] == 0.0f && xyz[2] == -1.0f);

    float wcol[3] = {};
    rc = lp_env_water_light_color(wcol);
    std::printf("lp_env_water_light_color: rc=%d rgb=(%.2f, %.2f, %.2f) "
                "(expect rc 1, black)\n",
                rc, wcol[0], wcol[1], wcol[2]);
    check("water light colour rc is failure vs stub", rc != 0);
    check("water light colour fill is black",
          wcol[0] == 0.0f && wcol[1] == 0.0f && wcol[2] == 0.0f);
    check("water colour equals light diffuse (same up body)",
          wcol[0] == rgb[0] && wcol[1] == rgb[1] && wcol[2] == rgb[2]);

    float sls = 0.0f;
    rc = lp_env_scene_light_strength(&sls);
    std::printf("lp_env_scene_light_strength: rc=%d value=%.2f "
                "(expect rc 1, 3.00 fill)\n", rc, sls);
    check("scene light strength rc is failure vs stub", rc != 0);
    check("scene light strength fill is the 3.0f member default",
          sls == 3.0f);

    std::printf("E-1 surface: base_not_linked (stub) — "
                "header/request shape proven, no live link claimed\n");
    if (failures != 0) {
        std::printf("e1_light_harness: %d check(s) FAILED\n", failures);
        return 1;
    }
    std::printf("e1_light_harness: all stub checks passed\n");
    return 0;
}
