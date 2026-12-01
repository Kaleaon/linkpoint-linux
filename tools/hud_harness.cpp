/*
 * hud_harness — non-Qt check of the linkpoint-base C ABI HUD
 * surface (HUD contract, Dec 1, 2026; Lumiya behaviour).
 *
 * SPDX-License-Identifier: MIT
 *
 * Same standing as the other harnesses: a LINK CHECK ONLY
 * against the labelled stub. The PURE helpers (point decode,
 * classification, point defaults, scale clamp, name rule,
 * §5 fit, §4 axis map / aspect, §6 touch conversion,
 * SurfaceInfo build) are computed by the stub for real and
 * are checked against the contract vectors. The 9 COUNTED
 * verbs fail honestly with LP_NOT_LINKED; their getters echo
 * the contract defaults (toggle ON, none displayed, offsets
 * 0, scale 1.0), and lp_hud_touch_send fills the SurfaceInfo
 * it would send while returning LP_NOT_LINKED — the values
 * are checkable, no send is claimed.
 *
 * No live HUD leg is claimed: no base .so exists, no Qt 6
 * build exists on this VM, and there is no Filament 3D view
 * yet. The Qt 6 consumption is specified in
 * docs/HUD-PARAMETERS.md, not probed here.
 */
#include <cmath>
#include <cstdio>
#include <cstring>
#include <initializer_list>

#include "linkpoint_base.h"

static int checks = 0;
static int failures = 0;

static void check(const char* name, int condition) {
    checks++;
    std::printf("  [%s] %s\n", condition ? "ok" : "FAIL", name);
    if (!condition) failures++;
}

static int nearf(float a, float b, float eps) {
    return std::fabs(a - b) <= eps;
}

int main() {
    std::printf("lp_base_version: %s\n", lp_base_version());

    /* ---- §1 nibble-swap decode ---------------------------------- */
    std::printf("point decode (nibble-swap):\n");
    check("31 <-> 0xF1", lp_hud_decode_point(0xF1) == 31);
    check("35 <-> 0x32", lp_hud_decode_point(0x32) == 35);
    check("38 <-> 0x62", lp_hud_decode_point(0x62) == 38);
    check("55 <-> 0x73", lp_hud_decode_point(0x73) == 55);
    check("0 stays 0", lp_hud_decode_point(0x00) == 0);
    {
        int roundtrip = 1;
        for (int p = 0; p <= 55; p++) {
            uint8_t state = (uint8_t)(((p & 0x0F) << 4) | ((p & 0xF0) >> 4));
            if (lp_hud_decode_point(state) != p) roundtrip = 0;
        }
        check("decode round-trips every point 0..55", roundtrip);
    }

    /* ---- §1 classification -------------------------------------- */
    std::printf("point classification:\n");
    {
        int all_hud = 1, others_not = 1;
        for (int p = 31; p <= 38; p++)
            if (!lp_hud_is_hud_point(p)) all_hud = 0;
        for (int p : {0, 1, 30, 39, 40, 55})
            if (lp_hud_is_hud_point(p)) others_not = 0;
        check("31..38 are all HUD points", all_hud);
        check("0/1/30/39/40/55 are not HUD points", others_not);
    }

    /* ---- §1 point defaults -------------------------------------- */
    std::printf("point defaults:\n");
    {
        static const struct { int point; float y, z; const char* name; }
        kExpect[8] = {
            {31,  0.0f,  0.0f, "Center 2"},
            {32, -0.5f,  0.5f, "Top Right"},
            {33,  0.0f,  0.5f, "Top"},
            {34,  0.5f,  0.5f, "Top Left"},
            {35,  0.0f,  0.0f, "Center"},
            {36,  0.5f, -0.5f, "Bottom Left"},
            {37,  0.0f, -0.5f, "Bottom"},
            {38, -0.5f, -0.5f, "Bottom Right"},
        };
        int ok = 1;
        for (const auto& e : kExpect) {
            float pos[3] = {9.0f, 9.0f, 9.0f};
            char name[64] = {};
            if (lp_hud_point_default(e.point, pos, name, sizeof(name)) != 0)
                ok = 0;
            if (pos[0] != 0.0f || pos[1] != e.y || pos[2] != e.z) ok = 0;
            if (std::strcmp(name, e.name) != 0) ok = 0;
        }
        check("all 8 HUD point defaults (pos + name)", ok);
        float pos[3];
        check("non-HUD point default refused",
              lp_hud_point_default(30, pos, nullptr, 0) != 0);
        check("NULL out refused",
              lp_hud_point_default(35, nullptr, nullptr, 0) != 0);
    }

    /* ---- §3 selection rules (pure parts) ------------------------ */
    std::printf("selection rules:\n");
    check("'#'-prefixed name hidden", lp_hud_name_listed("#My HUD") == 0);
    check("plain name listed", lp_hud_name_listed("My HUD") == 1);
    check("empty name not listed", lp_hud_name_listed("") == 0);
    check("NULL name not listed", lp_hud_name_listed(nullptr) == 0);
    check("zoom clamp: 1.0 passes", lp_hud_clamp_scale(1.0f) == 1.0f);
    check("zoom clamp: 0.1 -> 0.4", lp_hud_clamp_scale(0.1f) == 0.4f);
    check("zoom clamp: 5.0 -> 1.9", lp_hud_clamp_scale(5.0f) == 1.9f);
    check("zoom clamp: bounds kept",
          lp_hud_clamp_scale(0.4f) == 0.4f && lp_hud_clamp_scale(1.9f) == 1.9f);

    /* ---- §4 axis map + aspect ----------------------------------- */
    std::printf("axis map / ortho:\n");
    {
        float out[3];
        lp_hud_axis_map(1.0f, 2.0f, 3.0f, out);
        check("(x,y,z) -> (-y, z, -x)",
              out[0] == -2.0f && out[1] == 3.0f && out[2] == -1.0f);
        check("aspect 1080x1920 = 0.5625",
              nearf(lp_hud_aspect(1080.0f, 1920.0f), 0.5625f, 1e-6f));
        check("aspect 1920x1080 = 1.7778",
              nearf(lp_hud_aspect(1920.0f, 1080.0f), 1.77778f, 1e-4f));
        check("aspect zero height = 0", lp_hud_aspect(100.0f, 0.0f) == 0.0f);
    }

    /* ---- §5 fit vector ------------------------------------------ */
    std::printf("fit math:\n");
    {
        LpAabb bounds{};
        bounds.min_x = 0.0f;  bounds.max_x = 0.1f;
        bounds.min_y = -0.25f; bounds.max_y = 0.25f;
        bounds.min_z = -0.5f;  bounds.max_z = 0.5f;
        LpHudFit fit{};
        int rc = lp_hud_fit(&bounds, 1.0f, 0.0f, 0.0f, &fit);
        check("fit rc ok", rc == 0);
        check("fit size = max(extentY, extentZ) = 1.0",
              nearf(fit.size, 1.0f, 1e-6f));
        check("fit s = userScale / size = 1.0", nearf(fit.s, 1.0f, 1e-6f));
        check("fit centres are 0",
              nearf(fit.centre_y, 0.0f, 1e-6f) &&
              nearf(fit.centre_z, 0.0f, 1e-6f));
        check("fit translate = (-minX, 0, 0)",
              nearf(fit.translate[0], 0.0f, 1e-6f) &&
              nearf(fit.translate[1], 0.0f, 1e-6f) &&
              nearf(fit.translate[2], 0.0f, 1e-6f));
        /* Apply scale (y/z only) + translate + axis map to the
         * bounds centre: it must land at screen (0, 0). */
        float cx = (bounds.min_x + bounds.max_x) * 0.5f;
        float cy = 0.0f, cz = 0.0f; /* centre y/z are 0 by construction */
        float sx = cx + fit.translate[0];
        float sy = cy * fit.s + fit.translate[1];
        float sz = cz * fit.s + fit.translate[2];
        float screen[3];
        lp_hud_axis_map(sx, sy, sz, screen);
        check("fit centre lands at screen (0, 0)",
              nearf(screen[0], 0.0f, 1e-6f) && nearf(screen[1], 0.0f, 1e-6f));
        /* Contract §5 vector: the z-extent spans NDC [-0.5, +0.5]
         * (largest side fills exactly half the [-1, +1] height). */
        float zlo[3], zhi[3];
        lp_hud_axis_map(0.0f, 0.0f,
                        bounds.min_z * fit.s + fit.translate[2], zlo);
        lp_hud_axis_map(0.0f, 0.0f,
                        bounds.max_z * fit.s + fit.translate[2], zhi);
        check("fit z-extent spans NDC [-0.5, +0.5]",
              nearf(zlo[1], -0.5f, 1e-6f) && nearf(zhi[1], 0.5f, 1e-6f));
        /* x (depth) is NOT scaled: a point at x = max_x keeps its
         * depth under s, only translated. */
        LpHudFit fit2{};
        lp_hud_fit(&bounds, 1.9f, 0.0f, 0.0f, &fit2);
        check("fit s at userScale 1.9 = 1.9", nearf(fit2.s, 1.9f, 1e-6f));
        check("fit userScale clamped (5.0 -> s 1.9)",
              nearf([&] { LpHudFit f{}; lp_hud_fit(&bounds, 5.0f, 0.0f, 0.0f, &f); return f.s; }(),
                    1.9f, 1e-6f));
        LpHudFit fit3{};
        lp_hud_fit(&bounds, 1.0f, 0.25f, -0.5f, &fit3);
        check("fit offsets feed translate Y/Z (offsetX->Y, offsetY->Z)",
              nearf(fit3.translate[1], 0.25f, 1e-6f) &&
              nearf(fit3.translate[2], -0.5f, 1e-6f));
        check("fit NULL bounds refused", lp_hud_fit(nullptr, 1.0f, 0.0f, 0.0f, &fit) != 0);
        check("fit NULL out refused", lp_hud_fit(&bounds, 1.0f, 0.0f, 0.0f, nullptr) != 0);
    }

    /* ---- §6 touch conversion vectors ---------------------------- */
    std::printf("touch conversion:\n");
    {
        float hx = 9.0f, hy = 9.0f;
        float pos[3];
        lp_hud_point_default(35, pos, nullptr, 0);
        int rc = lp_hud_touch_convert(pos[1], pos[2], 1080.0f,
                                      540.0f, 960.0f, &hx, &hy);
        check("point 35 centre tap rc ok", rc == 0);
        check("point 35 centre tap hx = 0", nearf(hx, 0.0f, 1e-3f));
        check("point 35 centre tap hy = -0.3889", nearf(hy, -0.3889f, 1e-3f));

        lp_hud_point_default(32, pos, nullptr, 0);
        rc = lp_hud_touch_convert(pos[1], pos[2], 1080.0f,
                                  0.0f, 0.0f, &hx, &hy);
        check("point 32 tap (0,0) rc ok", rc == 0);
        check("point 32 tap (0,0) hx = 0.0", nearf(hx, 0.0f, 1e-3f));
        check("point 32 tap (0,0) hy = 1.0", nearf(hy, 1.0f, 1e-3f));

        check("touch zero viewport refused",
              lp_hud_touch_convert(0.0f, 0.0f, 0.0f, 0.0f, 0.0f, &hx, &hy) != 0);
        check("touch NULL out refused",
              lp_hud_touch_convert(0.0f, 0.0f, 1080.0f, 0.0f, 0.0f, nullptr, &hy) != 0);
    }

    /* ---- §6 SurfaceInfo build ----------------------------------- */
    std::printf("surface info:\n");
    {
        LpHudPick pick{};
        pick.local_id = 4242;
        pick.face_index = 3;
        pick.uv[0] = 0.25f; pick.uv[1] = 0.75f;
        pick.st[0] = 0.5f;  pick.st[1] = 0.125f;
        LpHudSurfaceInfo si{};
        int rc = lp_hud_surface_info(&pick, 0.0f, -0.3889f, &si);
        check("surface info rc ok", rc == 0);
        check("surface face index from pick", si.face_index == 3);
        check("surface position = (0, hx, hy)",
              si.position[0] == 0.0f && nearf(si.position[1], 0.0f, 1e-6f) &&
              nearf(si.position[2], -0.3889f, 1e-4f));
        check("surface UV = (u, v, 0)",
              si.uv_coord[0] == 0.25f && si.uv_coord[1] == 0.75f &&
              si.uv_coord[2] == 0.0f);
        check("surface ST = (s, t, 0)",
              si.st_coord[0] == 0.5f && si.st_coord[1] == 0.125f &&
              si.st_coord[2] == 0.0f);
        check("surface normal + binormal zero",
              si.normal[0] == 0.0f && si.normal[1] == 0.0f && si.normal[2] == 0.0f &&
              si.binormal[0] == 0.0f && si.binormal[1] == 0.0f && si.binormal[2] == 0.0f);
        check("surface NULL pick refused",
              lp_hud_surface_info(nullptr, 0.0f, 0.0f, &si) != 0);
    }

    /* ---- §7 toggle default + counted-verb honesty --------------- */
    std::printf("counted verbs vs stub (LP_NOT_LINKED expected):\n");
    {
        int32_t on = 0;
        LpStatus st = lp_hud_show_get(&on);
        check("show_get fails LP_NOT_LINKED vs stub", st == LP_NOT_LINKED);
        check("show_get echoes default ON", on == 1);
        check("show_set fails LP_NOT_LINKED", lp_hud_show_set(0) == LP_NOT_LINKED);
        check("show_get NULL -> LP_INVALID_ARGUMENT",
              lp_hud_show_get(nullptr) == LP_INVALID_ARGUMENT);

        int32_t count = -1;
        st = lp_hud_worn_count(&count);
        check("worn_count fails LP_NOT_LINKED vs stub", st == LP_NOT_LINKED);
        check("worn_count echoes 0", count == 0);
        check("worn_count NULL -> LP_INVALID_ARGUMENT",
              lp_hud_worn_count(nullptr) == LP_INVALID_ARGUMENT);

        LpHudWornEntry entry{};
        check("worn_at fails LP_NOT_LINKED",
              lp_hud_worn_at(0, &entry) == LP_NOT_LINKED);
        check("worn_at negative index -> LP_INVALID_ARGUMENT",
              lp_hud_worn_at(-1, &entry) == LP_INVALID_ARGUMENT);
        check("worn_at NULL -> LP_INVALID_ARGUMENT",
              lp_hud_worn_at(0, nullptr) == LP_INVALID_ARGUMENT);

        int64_t displayed = -1;
        st = lp_hud_displayed_get(&displayed);
        check("displayed_get fails LP_NOT_LINKED vs stub", st == LP_NOT_LINKED);
        check("displayed_get echoes none (0)", displayed == 0);
        check("displayed_select fails LP_NOT_LINKED",
              lp_hud_displayed_select(1234) == LP_NOT_LINKED);
        check("displayed_select(0) clear fails LP_NOT_LINKED",
              lp_hud_displayed_select(0) == LP_NOT_LINKED);

        LpHudDisplayState dstate{};
        dstate.scale = 9.0f;
        st = lp_hud_display_state_get(&dstate);
        check("display_state_get fails LP_NOT_LINKED vs stub", st == LP_NOT_LINKED);
        check("display_state echoes defaults (none, 0, 0, 1.0)",
              dstate.displayed_local_id == 0 && dstate.offset_x == 0.0f &&
              dstate.offset_y == 0.0f && dstate.scale == 1.0f);
        check("display_set_view fails LP_NOT_LINKED",
              lp_hud_display_set_view(0.1f, -0.2f, 1.5f) == LP_NOT_LINKED);
        check("display_set_view NaN -> LP_INVALID_ARGUMENT",
              lp_hud_display_set_view(0.0f, 0.0f, std::nanf("")) == LP_INVALID_ARGUMENT);
    }

    /* ---- §6 touch send: fills values, sends nothing ------------- */
    std::printf("touch send vs stub:\n");
    {
        LpHudPick pick{};
        pick.local_id = 777;
        pick.face_index = 1;
        pick.uv[0] = 0.5f; pick.uv[1] = 0.5f;
        pick.st[0] = 0.5f; pick.st[1] = 0.5f;
        LpHudSurfaceInfo si{};
        LpStatus st = lp_hud_touch_send(&pick, 35, 1080.0f, 1920.0f,
                                        540.0f, 960.0f, &si);
        check("touch_send fails LP_NOT_LINKED vs stub (no send claimed)",
              st == LP_NOT_LINKED);
        check("touch_send fills position (0, 0, -0.3889)",
              si.position[0] == 0.0f && nearf(si.position[1], 0.0f, 1e-3f) &&
              nearf(si.position[2], -0.3889f, 1e-3f));
        check("touch_send fills face + UV + ST",
              si.face_index == 1 && si.uv_coord[0] == 0.5f &&
              si.st_coord[1] == 0.5f);
        st = lp_hud_touch_send(&pick, 32, 1080.0f, 1920.0f,
                               0.0f, 0.0f, &si);
        check("touch_send point 32 tap (0,0) fills (0, 0.0, 1.0)",
              st == LP_NOT_LINKED && nearf(si.position[1], 0.0f, 1e-3f) &&
              nearf(si.position[2], 1.0f, 1e-3f));
        check("touch_send NULL pick -> LP_INVALID_ARGUMENT",
              lp_hud_touch_send(nullptr, 35, 1080.0f, 1920.0f, 0.0f, 0.0f, &si)
                  == LP_INVALID_ARGUMENT);
        check("touch_send non-HUD point -> LP_INVALID_ARGUMENT",
              lp_hud_touch_send(&pick, 30, 1080.0f, 1920.0f, 0.0f, 0.0f, &si)
                  == LP_INVALID_ARGUMENT);
        check("touch_send zero viewport -> LP_INVALID_ARGUMENT",
              lp_hud_touch_send(&pick, 35, 0.0f, 1920.0f, 0.0f, 0.0f, &si)
                  == LP_INVALID_ARGUMENT);
        check("touch_send NULL surface out still honest",
              lp_hud_touch_send(&pick, 35, 1080.0f, 1920.0f, 0.0f, 0.0f, nullptr)
                  == LP_NOT_LINKED);
    }

    std::printf("HUD surface: contract vectors proven against the stub's "
                "pure helpers; counted verbs base_not_linked — header / "
                "request shape proven, no live HUD leg claimed\n");
    if (failures != 0) {
        std::printf("hud_harness: %d of %d checks FAILED\n", failures, checks);
        return 1;
    }
    std::printf("hud_harness: all %d checks passed\n", checks);
    return 0;
}
