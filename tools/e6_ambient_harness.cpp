/*
 * e6_ambient_harness — non-Qt check of the linkpoint-base C ABI
 * SH-ambient surface (E-6, design §6).
 *
 * SPDX-License-Identifier: MIT
 *
 * Calls every lp_env_* ambient declaration in
 * include/linkpoint_base.h (ambient state, scene ambient, water
 * ambient, sun ambient, the sun-ambient raise helper) against the
 * labelled stub and reports what each returns. Against the stub
 * every session call must report base_not_linked (rc 1) — that is
 * the expected result and proves the header, the request shapes
 * and the link all work. The raise helper is PURE and is computed
 * for real by the stub: the harness pins the trunk golden
 * (ambient 0.25, cloudShadow 0.5 → 0.4375) plus the formula's
 * boundary values. The stub fills black scene + sun ambient, the
 * viewer's FIXED moonAmbient (0.00825, 0.00825, 0.015), cloudShadow
 * 0, sun_up 0; the harness checks those fills match while
 * insisting the return code is failure, so a caller that ignored
 * rc would still light nothing — but no caller may treat them as
 * live values. The raise NEVER reaches the scene ambient fill:
 * that was the s225 error.
 *
 * Against the real linkpoint-base.so (once the base exports the
 * ABI) the same binary shape exercises the real surface; run it
 * then after a login against the local OpenSim
 * (http://127.0.0.1:9000/) across a day-cycle step with a
 * cloudShadow-bearing sky, checking the split: scene ambient is
 * the RAW sky ambient by day (moonAmbient by night) while water
 * ambient keeps the raised sunAmbient, and the golden
 * (0.4375 raised / 0.25 raw at cloudShadow 0.5) reproduces.
 *
 * Deliberately NOT probed here: no amblit symbol exists (the
 * session-260 remainder decision — diffuse IBL =
 * (1-s)·amblit + s²·probe, Filament expression decided, material
 * wiring is the next chunk). Its Linux uniform contract
 * (uAmblitGrey / uAmblitLightDir / uAmblitProbeScale +
 * postLightingColor additive) is the wiring follow-up, not this
 * harness.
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

    /* The pure raise helper is computed for real — pin the golden
     * and the formula boundaries. */
    float raised = lp_env_sun_ambient_raise(0.25f, 0.5f);
    std::printf("lp_env_sun_ambient_raise(0.25, 0.5) = %.4f "
                "(expect 0.4375, the trunk golden)\n", raised);
    check("raise golden: 0.25 @ cloudShadow 0.5 -> 0.4375",
          raised == 0.4375f);
    check("raise identity: 0.25 @ cloudShadow 0 -> 0.25",
          lp_env_sun_ambient_raise(0.25f, 0.0f) == 0.25f);
    check("raise boundary: 0.0 @ cloudShadow 1 -> 0.5",
          lp_env_sun_ambient_raise(0.0f, 1.0f) == 0.5f);
    check("raise ceiling: 1.0 @ cloudShadow 0.7 -> 1.0",
          lp_env_sun_ambient_raise(1.0f, 0.7f) == 1.0f);
    check("raise midpoint: 0.5 @ cloudShadow 1 -> 0.75",
          lp_env_sun_ambient_raise(0.5f, 1.0f) == 0.75f);

    LpEnvAmbientState st{};
    int rc = lp_env_ambient_state(&st);
    std::printf("lp_env_ambient_state: rc=%d (expect 1 vs stub)\n", rc);
    std::printf("  scene_ambient=(%.4f, %.4f, %.4f) "
                "(expect black fill)\n",
                st.scene_ambient[0], st.scene_ambient[1],
                st.scene_ambient[2]);
    std::printf("  sun_ambient=(%.4f, %.4f, %.4f) "
                "(expect black fill — the raise NEVER reaches a stub fill)\n",
                st.sun_ambient[0], st.sun_ambient[1], st.sun_ambient[2]);
    std::printf("  moon_ambient=(%.5f, %.5f, %.5f) "
                "(expect the fixed mMoonAmbient)\n",
                st.moon_ambient[0], st.moon_ambient[1],
                st.moon_ambient[2]);
    std::printf("  cloud_shadow=%.2f sun_up=%d (expect 0.00 / 0)\n",
                st.cloud_shadow, st.sun_up);
    check("state rc is failure vs stub", rc != 0);
    check("stub fill: scene ambient is black",
          st.scene_ambient[0] == 0.0f && st.scene_ambient[1] == 0.0f &&
          st.scene_ambient[2] == 0.0f);
    check("stub fill: sun ambient is black (no raise in a stub fill)",
          st.sun_ambient[0] == 0.0f && st.sun_ambient[1] == 0.0f &&
          st.sun_ambient[2] == 0.0f);
    check("stub fill: moon ambient is the fixed mMoonAmbient",
          st.moon_ambient[0] == 0.00825f &&
          st.moon_ambient[1] == 0.00825f &&
          st.moon_ambient[2] == 0.015f);
    check("stub fill: cloud_shadow 0, sun_up 0",
          st.cloud_shadow == 0.0f && st.sun_up == 0);

    float rgb[3] = {};
    rc = lp_env_scene_ambient(rgb);
    std::printf("lp_env_scene_ambient: rc=%d rgb=(%.2f, %.2f, %.2f) "
                "(expect rc 1, black)\n",
                rc, rgb[0], rgb[1], rgb[2]);
    check("scene ambient rc is failure vs stub", rc != 0);
    check("scene ambient fill is black",
          rgb[0] == 0.0f && rgb[1] == 0.0f && rgb[2] == 0.0f);

    float wamb[3] = {};
    rc = lp_env_water_ambient(wamb);
    std::printf("lp_env_water_ambient: rc=%d rgb=(%.2f, %.2f, %.2f) "
                "(expect rc 1, black)\n",
                rc, wamb[0], wamb[1], wamb[2]);
    check("water ambient rc is failure vs stub", rc != 0);
    check("water ambient fill is black",
          wamb[0] == 0.0f && wamb[1] == 0.0f && wamb[2] == 0.0f);

    float samb[3] = {};
    rc = lp_env_sun_ambient(samb);
    std::printf("lp_env_sun_ambient: rc=%d rgb=(%.2f, %.2f, %.2f) "
                "(expect rc 1, black)\n",
                rc, samb[0], samb[1], samb[2]);
    check("sun ambient rc is failure vs stub", rc != 0);
    check("sun ambient fill is black",
          samb[0] == 0.0f && samb[1] == 0.0f && samb[2] == 0.0f);
    check("water ambient equals sun ambient (same raised value)",
          wamb[0] == samb[0] && wamb[1] == samb[1] &&
          wamb[2] == samb[2]);

    /* NULL handling: every call fails honestly, never crashes. */
    check("ambient state NULL out fails honestly",
          lp_env_ambient_state(nullptr) != 0);
    check("scene ambient NULL out fails honestly",
          lp_env_scene_ambient(nullptr) != 0);
    check("water ambient NULL out fails honestly",
          lp_env_water_ambient(nullptr) != 0);
    check("sun ambient NULL out fails honestly",
          lp_env_sun_ambient(nullptr) != 0);

    std::printf("E-6 surface: base_not_linked (stub) — "
                "header/request shape proven, no live link claimed\n");
    if (failures != 0) {
        std::printf("e6_ambient_harness: %d check(s) FAILED\n", failures);
        return 1;
    }
    std::printf("e6_ambient_harness: all stub checks passed\n");
    return 0;
}
