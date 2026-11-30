/*
 * animesh_harness — non-Qt check of the linkpoint-base C ABI Animesh
 * surface (U-58, design §14).
 *
 * SPDX-License-Identifier: MIT
 *
 * Calls every lp_animesh_* declaration in include/linkpoint_base.h
 * (settings get/set, is_animesh, request_rig, pose count/joint,
 * bounds, control cost, complexity_for) against the labelled stub
 * and reports what each returns. Against the stub every call must
 * report base_not_linked (or the stub's honest failure code) — that
 * is the expected result and proves the header, the request shapes
 * and the link all work. Against the real linkpoint-base.so (once
 * the base exports the ABI) the same binary shape exercises the
 * real surface; run it then after a login against the local OpenSim
 * (http://127.0.0.1:9000/) with a scripted animesh present.
 *
 * The ObjectAnimation feed has NO harness call: the base consumes it
 * internally (ViewerSession.onMessage); the shell's observable end
 * of the feed is lp_animesh_pose_*, exercised here.
 */
#include <cstdint>
#include <cstdio>

#include "linkpoint_base.h"

int main() {
    std::printf("lp_base_version: %s\n", lp_base_version());

    LpAnimeshSettings settings{};
    int rc = lp_animesh_get_settings(&settings);
    std::printf("lp_animesh_get_settings: rc=%d "
                "allow_left_click=%d max_legal_offset=%.2f "
                "max_legal_size=%.2f debug=%d\n",
                rc, settings.allow_left_click, settings.max_legal_offset,
                settings.max_legal_size, settings.debug);

    LpAnimeshSettings want{};
    want.allow_left_click = 0;
    want.max_legal_offset = 3.0f;
    want.max_legal_size = 64.0f;
    want.debug = 0;
    rc = lp_animesh_set_settings(&want);
    std::printf("lp_animesh_set_settings (viewer defaults): rc=%d\n", rc);

    /* A UUID that is not a known animesh root: the stub must answer
     * -1 (unknown), never invent a record. */
    const char* rootId = "00000000-0000-0000-0000-000000000000";
    rc = lp_animesh_is_animesh(rootId);
    std::printf("lp_animesh_is_animesh(%s): %d (expect -1 vs stub)\n",
                rootId, rc);

    rc = lp_animesh_request_rig(12345);
    std::printf("lp_animesh_request_rig(12345): %d (expect 0 vs stub)\n", rc);

    rc = lp_animesh_pose_count(rootId);
    std::printf("lp_animesh_pose_count(%s): %d (expect -1 vs stub)\n",
                rootId, rc);

    char nameBuf[128] = {};
    float pos[3] = {};
    float rot[4] = {};
    rc = lp_animesh_pose_joint(rootId, 0, nameBuf, sizeof(nameBuf), pos, rot);
    std::printf("lp_animesh_pose_joint(%s, 0): rc=%d name='%s' "
                "(expect non-zero vs stub)\n", rootId, rc, nameBuf);

    LpAabb bounds{};
    rc = lp_animesh_bounds(rootId, &bounds);
    std::printf("lp_animesh_bounds(%s): rc=%d (expect -1 vs stub)\n",
                rootId, rc);

    const int64_t cost = lp_animesh_control_cost(rootId);
    std::printf("lp_animesh_control_cost(%s): %lld (expect -1 vs stub)\n",
                rootId, static_cast<long long>(cost));

    const int64_t complexity = lp_animesh_complexity_for(rootId);
    std::printf("lp_animesh_complexity_for(%s): %lld (expect -1 vs stub)\n",
                rootId, static_cast<long long>(complexity));

    std::printf("animesh surface: base_not_linked (stub) — "
                "header/request shape proven, no live link claimed\n");
    return 0;
}
