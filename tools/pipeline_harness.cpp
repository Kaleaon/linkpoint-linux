/* pipeline_harness.cpp — adaptive-optimization pipeline contract
 * harness (cycle 185, Android trunk c6c98df0 remainder).
 *
 * Mirrors the trunk goldens of AdaptiveOptimizationPipelineTest,
 * SharedRenderResourcePoolTest and SpatialOctreeAndSceneIndexTest
 * against the C ABI in include/linkpoint_base.h, as computed FOR
 * REAL by tools/linkpoint_base_stub.cpp. Two deliberate stub
 * boundaries are asserted as such, not worked around:
 *  - the streamer has NO fetcher: pumped tracks stay STREAMING
 *    and streams_completed / prefetches_completed stay 0;
 *  - the prep worker prepares SYNCHRONOUSLY on schedule() (no
 *    thread in the stub); the busy-drop rule is recorded, not
 *    verified here.
 * The local-light budgeter is exercised through the EXISTING
 * cycle-178 functions (lp_local_lights_select_top, plural):
 * c6c98df0 only relocates that object into SharedSceneCuller.kt.
 *
 * Build: g++ -std=c++17 -Wall -Wextra tools/pipeline_harness.cpp \
 *          tools/linkpoint_base_stub.cpp -Iinclude -o /tmp/pipeline_harness
 * Run from the repo root; prints " [ok]" / "[FAIL]" per check and
 * a summary line. Exit code 0 only when every check passes.
 */
#include <cmath>
#include <cstdio>
#include <cstring>

#include "linkpoint_base.h"

static int g_pass = 0;
static int g_fail = 0;

static void check(int cond, const char* name) {
    if (cond) {
        g_pass++;
        std::printf(" [ok] %s\n", name);
    } else {
        g_fail++;
        std::printf("[FAIL] %s\n", name);
    }
}

static int feq(float a, float b, float eps) {
    return std::fabs(a - b) <= eps;
}

/* ---- frustum plane builder -------------------------------------- */
/* Build the 6 planes (24 floats: 6 x {nx, ny, nz, d}) from
 * eye / center / fovY / aspect / near / far, the same
 * construction the trunk's FrustumCuller uses (PerspectiveCamera
 * frustum): forward = normalize(center - eye), right =
 * normalize(cross(forward, +Z)), up = cross(right, forward);
 * side planes from the half-angles, near n = +forward, far
 * n = -forward; d = -dot(n, point-on-plane). */
static void build_planes(float ex, float ey, float ez,
    float cx, float cy, float cz, float fov_y_deg, float aspect,
    float near_m, float far_m, float* planes) {
    float fx = cx - ex, fy = cy - ey, fz = cz - ez;
    float fl = std::sqrt(fx * fx + fy * fy + fz * fz);
    fx /= fl; fy /= fl; fz /= fl;
    /* right = normalize(cross(forward, +Z)) */
    float rx = fy * 1.0f - fz * 0.0f;
    float ry = fz * 0.0f - fx * 1.0f;
    float rz = fx * 0.0f - fy * 0.0f;
    float rl = std::sqrt(rx * rx + ry * ry + rz * rz);
    rx /= rl; ry /= rl; rz /= rl;
    /* up = cross(right, forward) */
    float ux = ry * fz - rz * fy;
    float uy = rz * fx - rx * fz;
    float uz = rx * fy - ry * fx;
    const float pi = 3.14159265358979323846f;
    float tan_v = std::tan(fov_y_deg * 0.5f * pi / 180.0f);
    float tan_h = tan_v * aspect;
    float ang_v = std::atan(tan_v);
    float ang_h = std::atan(tan_h);
    float cv = std::cos(ang_v), sv = std::sin(ang_v);
    float ch = std::cos(ang_h), sh = std::sin(ang_h);
    /* left: e = f*cosH - r*sinH; n = cross(e, up) */
    float exx = fx * ch - rx * sh, exy = fy * ch - ry * sh,
          exz = fz * ch - rz * sh;
    float nx = exy * uz - exz * uy;
    float ny = exz * ux - exx * uz;
    float nz = exx * uy - exy * ux;
    planes[0] = nx; planes[1] = ny; planes[2] = nz;
    planes[3] = -(nx * ex + ny * ey + nz * ez);
    /* right: e = f*cosH + r*sinH; n = cross(up, e) */
    exx = fx * ch + rx * sh; exy = fy * ch + ry * sh;
    exz = fz * ch + rz * sh;
    nx = uy * exz - uz * exy;
    ny = uz * exx - ux * exz;
    nz = ux * exy - uy * exx;
    planes[4] = nx; planes[5] = ny; planes[6] = nz;
    planes[7] = -(nx * ex + ny * ey + nz * ez);
    /* top: e = f*cosV + u*sinV; n = cross(e, right) */
    exx = fx * cv + ux * sv; exy = fy * cv + uy * sv;
    exz = fz * cv + uz * sv;
    nx = exy * rz - exz * ry;
    ny = exz * rx - exx * rz;
    nz = exx * ry - exy * rx;
    planes[8] = nx; planes[9] = ny; planes[10] = nz;
    planes[11] = -(nx * ex + ny * ey + nz * ez);
    /* bottom: e = f*cosV - u*sinV; n = cross(right, e) */
    exx = fx * cv - ux * sv; exy = fy * cv - uy * sv;
    exz = fz * cv - uz * sv;
    nx = ry * exz - rz * exy;
    ny = rz * exx - rx * exz;
    nz = rx * exy - ry * exx;
    planes[12] = nx; planes[13] = ny; planes[14] = nz;
    planes[15] = -(nx * ex + ny * ey + nz * ez);
    /* near: n = +forward, point = eye + f*near */
    planes[16] = fx; planes[17] = fy; planes[18] = fz;
    planes[19] = -(fx * (ex + fx * near_m) + fy * (ey + fy * near_m) +
                   fz * (ez + fz * near_m));
    /* far: n = -forward, point = eye + f*far */
    planes[20] = -fx; planes[21] = -fy; planes[22] = -fz;
    planes[23] = fx * (ex + fx * far_m) + fy * (ey + fy * far_m) +
                 fz * (ez + fz * far_m);
}

static int has_id(const int64_t* ids, size_t count, int64_t id) {
    for (size_t i = 0; i < count; i++)
        if (ids[i] == id) return 1;
    return 0;
}

static LpSceneCullObject cull_obj(int64_t id, int64_t parent,
    int32_t point, int32_t avatar, float x, float y, float z,
    float sx, float sy, float sz) {
    LpSceneCullObject o;
    std::memset(&o, 0, sizeof(o));
    o.local_id = id;
    o.parent_id = parent;
    o.attachment_point = point;
    o.is_avatar = avatar;
    o.position.x = x; o.position.y = y; o.position.z = z;
    o.rotation.x = 0.0f; o.rotation.y = 0.0f;
    o.rotation.z = 0.0f; o.rotation.w = 1.0f;
    o.scale.x = sx; o.scale.y = sy; o.scale.z = sz;
    return o;
}

/* ---- A. Frustum primitives -------------------------------------- */
static void section_frustum(void) {
    std::printf("== frustum ==\n");
    float planes[24];
    build_planes(128.0f, 120.0f, 25.0f, 128.0f, 150.0f, 25.0f,
        60.0f, 1.5f, 0.1f, 45.0f, planes);
    check(feq(planes[19], -120.1f, 0.01f), "frustum: near plane d");
    check(feq(planes[0], 0.756f, 0.01f) &&
          feq(planes[1], 0.655f, 0.01f) &&
          feq(planes[3], -175.32f, 0.05f), "frustum: left plane");
    check(feq(planes[23], 165.0f, 0.01f), "frustum: far plane d");
    check(lp_frustum_intersects_sphere(planes, 128.0f, 150.0f,
              25.0f, 1.0f) == 1, "frustum: sphere ahead intersects");
    check(lp_frustum_intersects_sphere(planes, 128.0f, 90.0f,
              25.0f, 1.0f) == 0, "frustum: sphere behind rejected");
    check(lp_frustum_intersects_sphere(planes, 128.0f, 120.0f,
              25.0f, 1.0f) == 1, "frustum: sphere at camera intersects");
    check(lp_frustum_intersects_aabb(planes, 127.0f, 149.0f, 24.0f,
              129.0f, 151.0f, 26.0f) == 1, "frustum: aabb ahead");
    check(lp_frustum_intersects_aabb(planes, 127.0f, 89.0f, 24.0f,
              129.0f, 91.0f, 26.0f) == 0, "frustum: aabb behind");
    check(lp_frustum_intersects_sphere(nullptr, 0.0f, 0.0f, 0.0f,
              1.0f) == 1, "frustum: NULL planes means no culler");
    check(lp_frustum_intersects_aabb(nullptr, 0.0f, 0.0f, 0.0f,
              1.0f, 1.0f, 1.0f) == 1, "frustum: NULL planes aabb");
}

/* ---- B. Spatial octree (trunk SpatialOctreeAndSceneIndexTest) --- */
static void section_octree(void) {
    std::printf("== octree ==\n");
    LpSpatialOctree* tree = lp_octree_create(-128.0f, 384.0f,
        -64.0f, 4096.0f);
    check(tree != nullptr, "octree: create");
    check(lp_octree_size(tree) == 0, "octree: empty at start");
    check(lp_octree_upsert(tree, 1, 128.0f, 128.0f, 25.0f, 1.5f) ==
          LP_OK, "octree: insert 1");
    lp_octree_upsert(tree, 2, 128.0f, 150.0f, 25.0f, 1.5f);
    lp_octree_upsert(tree, 3, 128.0f, 80.0f, 25.0f, 1.5f);
    lp_octree_upsert(tree, 4, 128.0f, 240.0f, 25.0f, 1.5f);
    lp_octree_upsert(tree, 5, 5000.0f, 5000.0f, 5000.0f, 2.0f);
    lp_octree_upsert(tree, 6, 128.0f, 95.0f, 25.0f, 1.5f);
    check(lp_octree_size(tree) == 6, "octree: size 6 after inserts");
    float planes[24];
    build_planes(128.0f, 120.0f, 25.0f, 128.0f, 150.0f, 25.0f,
        60.0f, 1.5f, 0.1f, 45.0f, planes);
    int64_t ids[16];
    size_t count = 0;
    int culled = 0;
    check(lp_octree_query(tree, 128.0f, 120.0f, 25.0f, 45.0f,
              planes, LP_OCTREE_NEAR_GUARD_DIST_SQ, ids, 16,
              &count, &culled) == LP_OK, "octree: query ok");
    check(count == 2 && ids[0] == 1 && ids[1] == 2,
        "octree: frustum query returns 1,2");
    check(!has_id(ids, count, 3) && !has_id(ids, count, 4) &&
          !has_id(ids, count, 5) && !has_id(ids, count, 6),
        "octree: 3,4,5,6 out of frustum query");
    check(culled >= 2, "octree: culled >= 2");
    /* Distance-only query: 1,2,3,6 within 45 m; 4 and the
     * overflow entry 5 are beyond it. */
    check(lp_octree_query(tree, 128.0f, 120.0f, 25.0f, 45.0f,
              nullptr, LP_OCTREE_NEAR_GUARD_DIST_SQ, ids, 16,
              &count, &culled) == LP_OK, "octree: distance query ok");
    check(count == 4 && has_id(ids, count, 1) &&
          has_id(ids, count, 2) && has_id(ids, count, 3) &&
          has_id(ids, count, 6), "octree: distance query 1,2,3,6");
    check(culled == 0, "octree: distance query culled 0");
    /* Move 4 into view, then 5 out of the overflow bucket. */
    lp_octree_upsert(tree, 4, 128.0f, 132.0f, 25.0f, 1.5f);
    lp_octree_query(tree, 128.0f, 120.0f, 25.0f, 45.0f, planes,
        LP_OCTREE_NEAR_GUARD_DIST_SQ, ids, 16, &count, &culled);
    check(count == 3 && has_id(ids, count, 4),
        "octree: moved 4 into frustum query");
    lp_octree_upsert(tree, 5, 128.0f, 135.0f, 25.0f, 2.0f);
    lp_octree_query(tree, 128.0f, 120.0f, 25.0f, 45.0f, planes,
        LP_OCTREE_NEAR_GUARD_DIST_SQ, ids, 16, &count, &culled);
    check(count == 4 && has_id(ids, count, 5),
        "octree: moved 5 out of overflow into query");
    check(lp_octree_remove(tree, 5) == LP_OK, "octree: remove 5");
    check(lp_octree_size(tree) == 5, "octree: size 5 after remove");
    lp_octree_query(tree, 128.0f, 120.0f, 25.0f, 45.0f, planes,
        LP_OCTREE_NEAR_GUARD_DIST_SQ, ids, 16, &count, &culled);
    check(count == 3 && !has_id(ids, count, 5),
        "octree: removed 5 out of query");
    /* No-op upsert (same position/radius within EPSILON) and
     * non-finite coordinates change nothing. */
    lp_octree_upsert(tree, 1, 128.0f, 128.0f, 25.0f, 1.5f);
    check(lp_octree_size(tree) == 5, "octree: no-op upsert keeps size");
    lp_octree_upsert(tree, 99, NAN, 128.0f, 25.0f, 1.5f);
    check(lp_octree_size(tree) == 5, "octree: NaN insert ignored");
    /* Truncated query: capacity 2 with 3 matching. */
    lp_octree_query(tree, 128.0f, 120.0f, 25.0f, 45.0f, planes,
        LP_OCTREE_NEAR_GUARD_DIST_SQ, ids, 2, &count, &culled);
    check(count == 2, "octree: query truncates at capacity");
    /* Radius reach: a large prim whose centre is past draw
     * distance is still returned when its radius reaches in. */
    LpSpatialOctree* reach = lp_octree_create(-128.0f, 384.0f,
        -64.0f, 4096.0f);
    lp_octree_upsert(reach, 7, 128.0f, 180.0f, 25.0f, 20.0f);
    lp_octree_query(reach, 128.0f, 120.0f, 25.0f, 45.0f, planes,
        LP_OCTREE_NEAR_GUARD_DIST_SQ, ids, 16, &count, &culled);
    check(count == 1 && ids[0] == 7, "octree: radius reach admits 7");
    lp_octree_destroy(reach);
    /* Split: 40 entries in one octant stay queryable. */
    LpSpatialOctree* dense = lp_octree_create(-128.0f, 384.0f,
        -64.0f, 4096.0f);
    for (int i = 0; i < 40; i++) {
        float x = 200.0f + static_cast<float>(i % 5);
        float y = 200.0f + static_cast<float>((i / 5) % 5);
        lp_octree_upsert(dense, 100 + i, x, y, 25.0f, 0.5f);
    }
    check(lp_octree_size(dense) == 40, "octree: dense size 40");
    lp_octree_query(dense, 200.0f, 200.0f, 25.0f, 45.0f, nullptr,
        LP_OCTREE_NEAR_GUARD_DIST_SQ, ids, 64, &count, &culled);
    /* ids[] holds 16; the call truncates — query again sized. */
    int64_t big[64];
    lp_octree_query(dense, 200.0f, 200.0f, 25.0f, 45.0f, nullptr,
        LP_OCTREE_NEAR_GUARD_DIST_SQ, big, 64, &count, &culled);
    check(count == 40, "octree: split tree queries all 40");
    lp_octree_clear(dense);
    check(lp_octree_size(dense) == 0, "octree: clear empties");
    lp_octree_destroy(dense);
    check(lp_octree_upsert(nullptr, 1, 0.0f, 0.0f, 0.0f, 1.0f) ==
          LP_INVALID_ARGUMENT, "octree: upsert NULL fails honestly");
    check(lp_octree_query(nullptr, 0.0f, 0.0f, 0.0f, 1.0f, nullptr,
              64.0f, ids, 16, &count, &culled) ==
          LP_INVALID_ARGUMENT, "octree: query NULL fails honestly");
    lp_octree_destroy(tree);
}

/* ---- C. Frame governor (trunk AdaptiveOptimizationPipelineTest) -- */
static void section_governor(void) {
    std::printf("== governor ==\n");
    LpFrameGovernor gov;
    lp_frame_governor_init(&gov, 4, 6);
    check(gov.tier == LP_BUDGET_FULL, "governor: starts FULL");
    check(feq(gov.ema_ms, 16.0f, 0.001f), "governor: EMA starts 16.0");
    check(gov.step_down_frames == 4 && gov.step_up_frames == 6,
        "governor: thresholds 4/6");
    LpFrameGovernor defaults;
    lp_frame_governor_init(&defaults, 0, 0);
    check(defaults.step_down_frames == 10 &&
          defaults.step_up_frames == 45,
        "governor: 0 thresholds mean defaults 10/45");
    LpBudgetSnapshot snap;
    for (int i = 0; i < 8; i++)
        lp_frame_governor_record(&gov, 28000000LL, 60.0f, 0, &snap);
    check(gov.tier == LP_BUDGET_BALANCED,
        "governor: 8x28ms steps down to BALANCED");
    check(snap.tier == LP_BUDGET_BALANCED &&
          snap.upload_time_budget_ns == 1800000LL &&
          snap.max_uploads_per_frame == 4 &&
          snap.max_preload_uploads_per_frame == 2 &&
          snap.max_upload_bytes_per_frame == 2097152LL &&
          snap.max_create_per_sync == 14 &&
          feq(snap.lod_scale_multiplier, 0.84f, 0.001f) &&
          snap.max_particles == 768 &&
          snap.particle_step_divisor == 2 &&
          snap.distant_discard_boost == 1 &&
          snap.prefer_compact_opaque_rgb565 == 0 &&
          snap.predictive_preloads_allowed == 1,
        "governor: BALANCED snapshot table");
    for (int i = 0; i < 10; i++)
        lp_frame_governor_record(&gov, 28000000LL, 60.0f, 0, &snap);
    check(gov.tier == LP_BUDGET_CONSERVE,
        "governor: +10x28ms steps down to CONSERVE");
    check(snap.upload_time_budget_ns == 900000LL &&
          snap.max_uploads_per_frame == 2 &&
          snap.max_preload_uploads_per_frame == 0 &&
          snap.max_upload_bytes_per_frame == 1048576LL &&
          snap.max_create_per_sync == 8 &&
          feq(snap.lod_scale_multiplier, 0.68f, 0.001f) &&
          snap.max_particles == 384 &&
          snap.particle_step_divisor == 3 &&
          snap.distant_discard_boost == 2 &&
          snap.prefer_compact_opaque_rgb565 == 1 &&
          snap.predictive_preloads_allowed == 0,
        "governor: CONSERVE snapshot table");
    for (int i = 0; i < 16; i++)
        lp_frame_governor_record(&gov, 8000000LL, 60.0f, 0, &snap);
    check(gov.tier == LP_BUDGET_BALANCED,
        "governor: 16x8ms recovers to BALANCED");
    for (int i = 0; i < 20; i++)
        lp_frame_governor_record(&gov, 8000000LL, 60.0f, 0, &snap);
    check(gov.tier == LP_BUDGET_FULL,
        "governor: +20x8ms recovers to FULL");
    check(snap.upload_time_budget_ns == 4000000LL &&
          snap.max_uploads_per_frame == 8 &&
          snap.max_preload_uploads_per_frame == 4 &&
          snap.max_upload_bytes_per_frame == 4194304LL &&
          snap.max_create_per_sync == 28 &&
          feq(snap.lod_scale_multiplier, 1.00f, 0.001f) &&
          snap.max_particles == 1536 &&
          snap.particle_step_divisor == 1 &&
          snap.distant_discard_boost == 0 &&
          snap.prefer_compact_opaque_rgb565 == 0 &&
          snap.predictive_preloads_allowed == 1,
        "governor: FULL snapshot table");
    /* Battery saver forces CONSERVE at once, then recovery. */
    lp_frame_governor_record(&gov, 8000000LL, 60.0f, 1, &snap);
    check(gov.tier == LP_BUDGET_CONSERVE &&
          gov.overloaded_frames == 0 && gov.healthy_frames == 0,
        "governor: battery saver forces CONSERVE immediately");
    for (int i = 0; i < 6; i++)
        lp_frame_governor_record(&gov, 8000000LL, 60.0f, 0, &snap);
    check(gov.tier == LP_BUDGET_BALANCED,
        "governor: recovers from battery saver in 6 healthy frames");
    /* Pure tier table, out-of-range samples, target FPS clamp. */
    check(lp_frame_governor_snapshot_for(LP_BUDGET_FULL, 16.0f,
              16.6667f, &snap) == LP_OK &&
          snap.upload_time_budget_ns == 4000000LL,
        "governor: snapshot_for FULL");
    check(lp_frame_governor_snapshot_for(
              static_cast<LpBudgetTier>(3), 16.0f, 16.6667f,
              &snap) == LP_INVALID_ARGUMENT,
        "governor: snapshot_for bad tier fails honestly");
    check(lp_frame_governor_snapshot_for(LP_BUDGET_FULL, 16.0f,
              16.6667f, nullptr) == LP_INVALID_ARGUMENT,
        "governor: snapshot_for NULL out fails honestly");
    LpFrameGovernor fresh;
    lp_frame_governor_init(&fresh, 4, 6);
    lp_frame_governor_record(&fresh, 0, 60.0f, 0, &snap);
    check(feq(fresh.ema_ms, 16.0f, 0.001f),
        "governor: 0 ns sample ignored for EMA");
    lp_frame_governor_record(&fresh, 300000000LL, 60.0f, 0, &snap);
    check(feq(fresh.ema_ms, 16.0f, 0.001f),
        "governor: 300 ms sample ignored for EMA");
    check(fresh.tier == LP_BUDGET_FULL,
        "governor: ignored samples keep tier FULL");
    lp_frame_governor_record(&fresh, 16000000LL, 200.0f, 0, &snap);
    check(feq(snap.target_frame_ms, 1000.0f / 144.0f, 0.001f),
        "governor: target FPS clamps to 144");
    lp_frame_governor_record(&fresh, 16000000LL, 10.0f, 0, &snap);
    check(feq(snap.target_frame_ms, 1000.0f / 24.0f, 0.001f),
        "governor: target FPS clamps to 24");
    check(lp_frame_governor_record(nullptr, 16000000LL, 60.0f, 0,
              &snap) == LP_INVALID_ARGUMENT,
        "governor: record NULL fails honestly");
}

/* ---- D. Priority texture load queue (trunk test) ----------------- */
static void section_queue(void) {
    std::printf("== queue ==\n");
    LpPriorityTextureQueue* q = lp_priority_queue_create();
    check(q != nullptr, "queue: create");
    check(lp_priority_queue_count(q) == 0, "queue: empty at start");
    check(lp_priority_queue_enqueue(q, "far-uuid-000000000000000000000001",
              3, 900.0f, 128, 0) == LP_OK, "queue: enqueue far");
    lp_priority_queue_enqueue(q, "near-uuid-000000000000000000000002",
        2, 25.0f, 512, 0);
    lp_priority_queue_enqueue(q, "otherav-uuid-0000000000000000000003",
        1, 64.0f, 512, 1);
    lp_priority_queue_enqueue(q, "self-uuid-000000000000000000000004",
        0, 4.0f, 512, 1);
    check(lp_priority_queue_count(q) == 4, "queue: count 4");
    /* Promote far to tier 2 at distance 9: merge keeps 4. */
    lp_priority_queue_enqueue(q, "far-uuid-000000000000000000000001",
        2, 9.0f, 512, 0);
    check(lp_priority_queue_count(q) == 4,
        "queue: promotion merges, count stays 4");
    LpPriorityTextureRequest out[4];
    int n = lp_priority_queue_drain(q, 3, 4, out, 4);
    check(n == 3, "queue: drain 3 returns 3");
    check(std::strcmp(out[0].id,
              "self-uuid-000000000000000000000004") == 0 &&
          out[0].tier == 0, "queue: drain first is self avatar");
    check(std::strcmp(out[1].id,
              "otherav-uuid-0000000000000000000003") == 0 &&
          out[1].tier == 1, "queue: drain second is other avatar");
    check(std::strcmp(out[2].id,
              "far-uuid-000000000000000000000001") == 0 &&
          out[2].tier == 2 && feq(out[2].dist_sq, 9.0f, 0.001f),
        "queue: drain third is promoted far");
    check(lp_priority_queue_count(q) == 1, "queue: one left");
    LpPriorityTextureRequest last;
    check(lp_priority_queue_poll(q, 4, &last) == 1 &&
          std::strcmp(last.id,
              "near-uuid-000000000000000000000002") == 0,
        "queue: poll last is near");
    check(lp_priority_queue_count(q) == 0, "queue: empty after poll");
    check(lp_priority_queue_poll(q, 4, &last) == 0,
        "queue: poll empty returns 0");
    /* Dedupe-keep: a worse re-enqueue keeps the existing entry. */
    lp_priority_queue_enqueue(q, "keep-uuid-000000000000000000000005",
        2, 100.0f, 256, 0);
    lp_priority_queue_enqueue(q, "keep-uuid-000000000000000000000005",
        3, 200.0f, 128, 0);
    check(lp_priority_queue_count(q) == 1, "queue: dedupe keeps one");
    check(lp_priority_queue_poll(q, 4, &last) == 1 &&
          last.tier == 2 && feq(last.dist_sq, 100.0f, 0.001f) &&
          last.target_max_dim == 256,
        "queue: dedupe kept the better entry");
    /* Max-tier poll: nothing at or below tier 1 stays queued. */
    lp_priority_queue_enqueue(q, "distant-uuid-0000000000000000000006",
        3, 100.0f, 128, 0);
    check(lp_priority_queue_poll(q, 1, &last) == 0,
        "queue: poll max_tier 1 skips tier 3");
    check(lp_priority_queue_count(q) == 1,
        "queue: skipped entry stays queued");
    check(lp_priority_queue_poll(q, 3, &last) == 1,
        "queue: poll max_tier 3 pops it");
    lp_priority_queue_clear(q);
    check(lp_priority_queue_count(q) == 0, "queue: clear empties");
    check(lp_priority_queue_enqueue(nullptr, "x", 0, 0.0f, 128,
              0) == LP_INVALID_ARGUMENT,
        "queue: enqueue NULL fails honestly");
    check(lp_priority_queue_poll(nullptr, 4, &last) == -1,
        "queue: poll NULL fails honestly");
    check(lp_priority_queue_drain(nullptr, 1, 4, out, 4) == -1,
        "queue: drain NULL fails honestly");
    lp_priority_queue_destroy(q);
}

/* ---- E. Render resource pool (trunk SharedRenderResourcePoolTest) - */
static void section_pool(void) {
    std::printf("== pool ==\n");
    LpRenderResourcePool* pool = lp_render_pool_create(0, 0);
    check(pool != nullptr, "pool: create with defaults");
    LpPoolStats stats;
    lp_render_pool_stats(pool, &stats);
    check(stats.texture_budget_bytes == 128LL * 1024 * 1024 &&
          stats.geometry_budget_bytes == 96LL * 1024 * 1024,
        "pool: default budgets 128 MiB / 96 MiB");
    /* Byte estimates (trunk goldens). */
    int64_t one_level[1] = {1024};
    check(lp_render_pool_estimate_texture_bytes(one_level, 1) == 1152,
        "pool: 16x16 RGBA estimates 1152 bytes");
    int64_t three_levels[3] = {1024, 256, 64};
    check(lp_render_pool_estimate_texture_bytes(three_levels, 3) ==
          1472, "pool: three levels estimate 128 + sum");
    check(lp_render_pool_estimate_texture_bytes(nullptr, 1) == -1,
        "pool: estimate NULL sizes fails honestly");
    LpMeshFaceCounts tri[1] = {{0, 9, 9, 6, 3, 12, 12}};
    check(lp_render_pool_estimate_geometry_bytes(tri, 1) == 332,
        "pool: sample triangle face estimates 332 bytes");
    /* Texture put / get / peek, preview vs full. */
    const char* tex_a = "aaaaaaaa-0000-0000-0000-000000000001";
    int64_t bytes = 0;
    int32_t is_preview = -1;
    check(lp_render_pool_put_texture(pool, tex_a, one_level, 1, 0,
              512, 0, &bytes) == 1 && bytes == 1152,
        "pool: put texture stores 1152");
    check(lp_render_pool_get_texture(pool, tex_a, &bytes,
              &is_preview) == 1 && bytes == 1152 && is_preview == 0,
        "pool: get texture hits full");
    check(lp_render_pool_peek_texture(pool, tex_a, &bytes,
              &is_preview) == 1, "pool: peek hits without stats");
    lp_render_pool_stats(pool, &stats);
    check(stats.texture_hits == 1 && stats.texture_misses == 0,
        "pool: peek does not move hit/miss stats");
    check(lp_render_pool_get_texture(pool,
              "aaaaaaaa-0000-0000-0000-000000000099", &bytes,
              &is_preview) == 0, "pool: get unknown misses");
    lp_render_pool_stats(pool, &stats);
    check(stats.texture_misses == 1, "pool: miss counted");
    const char* tex_b = "bbbbbbbb-0000-0000-0000-000000000002";
    int64_t preview_level[1] = {256};
    check(lp_render_pool_put_texture(pool, tex_b, preview_level, 1,
              1, 128, 0, &bytes) == 1 && bytes == 384,
        "pool: preview put stores 384");
    check(lp_render_pool_get_texture(pool, tex_b, &bytes,
              &is_preview) == 1 && is_preview == 1,
        "pool: preview entry reads back as preview");
    int64_t full_level[1] = {4096};
    check(lp_render_pool_put_texture(pool, tex_b, full_level, 1, 0,
              512, 0, &bytes) == 1 && bytes == 4224,
        "pool: full put replaces preview in place");
    check(lp_render_pool_get_texture(pool, tex_b, &bytes,
              &is_preview) == 1 && is_preview == 0 && bytes == 4224,
        "pool: full entry reads back as full");
    int64_t small_preview[1] = {64};
    check(lp_render_pool_put_texture(pool, tex_b, small_preview, 1,
              1, 64, 0, &bytes) == 1 && bytes == 4224,
        "pool: preview put never downgrades a full entry");
    check(lp_render_pool_attach_top_down(pool, tex_b, 4096) ==
          LP_OK, "pool: attach top-down slab");
    check(lp_render_pool_get_texture(pool, tex_b, &bytes,
              &is_preview) == 1 && bytes == 8320,
        "pool: top-down slab adds 4096 bytes");
    check(lp_render_pool_attach_top_down(pool, tex_b, 4096) ==
          LP_OK, "pool: second attach is a no-op");
    check(lp_render_pool_get_texture(pool, tex_b, &bytes,
              &is_preview) == 1 && bytes == 8320,
        "pool: second attach adds nothing");
    /* Oversize entry: returned, not stored. */
    LpRenderResourcePool* small = lp_render_pool_create(2500, 2500);
    int64_t huge[1] = {3000};
    check(lp_render_pool_put_texture(small,
              "cccccccc-0000-0000-0000-000000000003", huge, 1, 0,
              512, 0, &bytes) == 0,
        "pool: oversize entry returned unstored");
    check(lp_render_pool_peek_texture(small,
              "cccccccc-0000-0000-0000-000000000003", &bytes,
              &is_preview) == 0, "pool: oversize entry not pooled");
    /* LRU eviction (trunk golden): budget 2500, three 1152
     * entries; touching A evicts B when C lands. */
    const char* ev_a = "aaaaaaaa-1111-1111-1111-111111111111";
    const char* ev_b = "bbbbbbbb-2222-2222-2222-222222222222";
    const char* ev_c = "cccccccc-3333-3333-3333-333333333333";
    lp_render_pool_put_texture(small, ev_a, one_level, 1, 0, 512, 0,
        &bytes);
    lp_render_pool_put_texture(small, ev_b, one_level, 1, 0, 512, 0,
        &bytes);
    lp_render_pool_get_texture(small, ev_a, &bytes, &is_preview);
    lp_render_pool_put_texture(small, ev_c, one_level, 1, 0, 512, 0,
        &bytes);
    check(lp_render_pool_peek_texture(small, ev_b, &bytes,
              &is_preview) == 0, "pool: LRU evicts untouched B");
    check(lp_render_pool_peek_texture(small, ev_a, &bytes,
              &is_preview) == 1, "pool: touched A survives");
    check(lp_render_pool_peek_texture(small, ev_c, &bytes,
              &is_preview) == 1, "pool: new C survives");
    check(lp_render_pool_texture_bytes(small) == 2304,
        "pool: A + C total 2304 within 2500");
    check(lp_render_pool_trim_memory(small, 0) == LP_OK,
        "pool: gentle trim ok");
    check(lp_render_pool_texture_count(small) == 1 &&
          lp_render_pool_texture_bytes(small) <= 1250,
        "pool: gentle trim leaves one entry under half budget");
    check(lp_render_pool_trim_memory(small, 1) == LP_OK,
        "pool: aggressive trim ok");
    check(lp_render_pool_texture_count(small) == 0 &&
          lp_render_pool_texture_bytes(small) == 0,
        "pool: aggressive trim empties the pool");
    lp_render_pool_destroy(small);
    /* Geometry put / get / packed slabs (trunk goldens). */
    LpGeometryKey key;
    std::memset(&key, 0, sizeof(key));
    key.kind = LP_GEOM_MESH;
    std::snprintf(key.asset_id, sizeof(key.asset_id), "%s",
        "dddddddd-0000-0000-0000-000000000004");
    std::snprintf(key.lod, sizeof(key.lod), "%s", "high_lod");
    check(lp_render_pool_put_geometry(pool, &key, tri, 1, &bytes) ==
          1 && bytes == 332, "pool: put geometry stores 332");
    check(lp_render_pool_get_geometry(pool, &key, &bytes) == 1 &&
          bytes == 332, "pool: get geometry hits");
    check(lp_render_pool_put_geometry(pool, &key, tri, 1, &bytes) ==
          1 && bytes == 332, "pool: put existing geometry reuses");
    /* The caller folds the per-face packed overhead into the
     * totals (header contract): GLES 84 vertex + 6 index + 96
     * overhead = 186; Filament 84 + 0 skin + 6 index + 112 = 202. */
    check(lp_render_pool_attach_gles_packed(pool, &key, tri, 1, 180,
              6) == LP_OK, "pool: attach GLES packed slabs");
    check(lp_render_pool_get_geometry(pool, &key, &bytes) == 1 &&
          bytes == 518, "pool: GLES packed adds 186 (84+6+96)");
    check(lp_render_pool_attach_gles_packed(pool, &key, tri, 1, 180,
              6) == LP_OK, "pool: second GLES attach is a no-op");
    check(lp_render_pool_get_geometry(pool, &key, &bytes) == 1 &&
          bytes == 518, "pool: second GLES attach adds nothing");
    check(lp_render_pool_attach_filament_packed(pool, &key, tri, 1,
              196, 0, 6) == LP_OK, "pool: attach Filament packed");
    check(lp_render_pool_get_geometry(pool, &key, &bytes) == 1 &&
          bytes == 720, "pool: Filament packed adds 202 (84+0+6+112)");
    lp_render_pool_record_packed_hit(pool);
    lp_render_pool_record_packed_hit(pool);
    lp_render_pool_stats(pool, &stats);
    check(stats.packed_hits == 2, "pool: packed hits counted");
    check(stats.geometry_entries == 1 &&
          stats.geometry_pool_bytes == 720,
        "pool: geometry stats match");
    /* VRAM budget updates (trunk goldens). */
    check(lp_render_pool_update_vram_budget(pool, 256) == LP_OK,
        "pool: update VRAM budget 256 MB");
    lp_render_pool_stats(pool, &stats);
    check(stats.texture_budget_bytes == 128LL * 1024 * 1024 &&
          stats.geometry_budget_bytes == 85LL * 1024 * 1024,
        "pool: 256 MB VRAM -> tex 128 MiB, geom 85 MiB");
    check(lp_render_pool_update_vram_budget(pool, 64) == LP_OK,
        "pool: update VRAM budget 64 MB");
    lp_render_pool_stats(pool, &stats);
    check(stats.texture_budget_bytes == 32LL * 1024 * 1024 &&
          stats.geometry_budget_bytes == 32LL * 1024 * 1024,
        "pool: 64 MB VRAM -> tex 32 MiB, geom 32 MiB");
    check(lp_render_pool_update_vram_budget(pool, 1024) == LP_OK,
        "pool: update VRAM budget 1024 MB");
    lp_render_pool_stats(pool, &stats);
    check(stats.texture_budget_bytes == 256LL * 1024 * 1024 &&
          stats.geometry_budget_bytes == 192LL * 1024 * 1024,
        "pool: 1024 MB VRAM -> tex 256 MiB, geom 192 MiB");
    check(lp_render_pool_update_vram_budget(nullptr, 256) ==
          LP_INVALID_ARGUMENT, "pool: update NULL fails honestly");
    lp_render_pool_clear(pool);
    check(lp_render_pool_texture_count(pool) == 0 &&
          lp_render_pool_geometry_count(pool) == 0,
        "pool: clear empties both pools");
    check(lp_render_pool_put_texture(nullptr, tex_a, one_level, 1,
              0, 512, 0, &bytes) == -1,
        "pool: put NULL fails honestly");
    lp_render_pool_destroy(pool);
}

/* ---- F. Texture streamer (trunk test, stub-adapted) ------------- */
/* The trunk test drives a real fetcher; the stub has none, so
 * pumped tracks stay STREAMING and completion counters stay 0.
 * What the stub proves: dispatch order, tier caps, prefetch
 * pause, ready-for-GPU drain order. */
static void section_streamer(void) {
    std::printf("== streamer ==\n");
    LpRenderResourcePool* pool = lp_render_pool_create(0, 0);
    const char* pre = "eeeeeeee-0000-0000-0000-000000000005";
    const char* vis = "ffffffff-0000-0000-0000-000000000006";
    const char* self = "11111111-0000-0000-0000-000000000007";
    check(lp_texture_streamer_prefetch(pool, pre, 128, 100.0f, 0) ==
          1, "streamer: prefetch newly queued");
    check(lp_texture_streamer_prefetch(pool, pre, 128, 100.0f, 0) ==
          0, "streamer: prefetch never duplicates");
    check(lp_texture_streamer_stream_state(pool, pre) ==
          LP_STREAM_QUEUED, "streamer: prefetch state QUEUED");
    check(lp_texture_streamer_request(pool, vis, 2, 25.0f, 64, 0, 0,
              0) == LP_STREAM_QUEUED,
        "streamer: world-near request QUEUED");
    check(lp_texture_streamer_request(pool, self, 0, 1.0f, 128, 1, 0,
              0) == LP_STREAM_QUEUED,
        "streamer: self-avatar request QUEUED");
    LpTextureStreamerStats st;
    lp_texture_streamer_stats(pool, &st);
    check(st.queued == 3, "streamer: 3 tracks queued");
    check(lp_texture_streamer_pump(pool, 1, 6, 0) == 1,
        "streamer: pump maxDispatches 1 dispatches 1");
    check(lp_texture_streamer_stream_state(pool, self) ==
          LP_STREAM_STREAMING,
        "streamer: self avatar wins first dispatch");
    check(lp_texture_streamer_pump(pool, 8, 6, 0) == 2,
        "streamer: pump dispatches visible + prefetch");
    check(lp_texture_streamer_stream_state(pool, vis) ==
          LP_STREAM_STREAMING &&
          lp_texture_streamer_stream_state(pool, pre) ==
          LP_STREAM_STREAMING,
        "streamer: world-near and prefetch now STREAMING");
    lp_texture_streamer_stats(pool, &st);
    check(st.queued == 0 && st.active == 3,
        "streamer: nothing queued, 3 active");
    check(st.streams_completed == 0 &&
          st.prefetches_completed == 0,
        "streamer: stub has no fetcher, completions stay 0");
    /* Prefetch pause: 6 active prefetches block a 7th. */
    LpRenderResourcePool* pause = lp_render_pool_create(0, 0);
    for (int i = 0; i < 6; i++) {
        char id[37];
        std::snprintf(id, sizeof(id),
            "22222222-0000-0000-0000-000000000%03d", 100 + i);
        check(lp_texture_streamer_prefetch(pause, id, 64,
                  100.0f + i, 0) == 1, "streamer: pause setup prefetch");
    }
    check(lp_texture_streamer_pump(pause, 16, 6, 0) == 6,
        "streamer: 6 prefetches dispatch");
    const char* seventh = "22222222-0000-0000-0000-000000000106";
    check(lp_texture_streamer_prefetch(pause, seventh, 64, 700.0f,
              0) == 1, "streamer: 7th prefetch queued");
    check(lp_texture_streamer_pump(pause, 16, 6, 0) == 0,
        "streamer: 7th prefetch pauses at 6 active");
    check(lp_texture_streamer_stream_state(pause, seventh) ==
          LP_STREAM_QUEUED, "streamer: paused prefetch stays QUEUED");
    lp_texture_streamer_stats(pause, &st);
    check(st.queued == 1 && st.active == 6,
        "streamer: pause stats 1 queued / 6 active");
    lp_render_pool_destroy(pause);
    /* Ready-for-GPU drain: pooled full entries stage in
     * (tier, distance) order; prefetch tier 4 drains last. */
    LpRenderResourcePool* ready = lp_render_pool_create(0, 0);
    int64_t level[1] = {1024};
    int64_t entry_bytes = 0;
    const char* d1 = "33333333-0000-0000-0000-000000000008";
    const char* d2 = "44444444-0000-0000-0000-000000000009";
    const char* d4 = "55555555-0000-0000-0000-000000000010";
    lp_render_pool_put_texture(ready, d1, level, 1, 0, 512, 0,
        &entry_bytes);
    lp_render_pool_put_texture(ready, d2, level, 1, 0, 512, 0,
        &entry_bytes);
    lp_render_pool_put_texture(ready, d4, level, 1, 0, 512, 0,
        &entry_bytes);
    check(lp_texture_streamer_prefetch(ready, d1, 128, 1.0f, 0) ==
          0, "streamer: prefetch of pooled id returns 0");
    check(lp_texture_streamer_request(ready, d1, 0, 1.0f, 128, 1, 0,
              1) == LP_STREAM_POOLED_FULL,
        "streamer: pooled full self returns POOLED_FULL");
    check(lp_texture_streamer_request(ready, d2, 2, 25.0f, 128, 0,
              0, 1) == LP_STREAM_POOLED_FULL,
        "streamer: pooled full world-near returns POOLED_FULL");
    check(lp_texture_streamer_request(ready, d4, 4, 900.0f, 128, 0,
              0, 1) == LP_STREAM_POOLED_FULL,
        "streamer: pooled full prefetch returns POOLED_FULL");
    char drained[8][37];
    int nd = lp_texture_streamer_drain_ready(ready, 10, 3, drained,
        8);
    check(nd == 2 && std::strcmp(drained[0], d1) == 0 &&
          std::strcmp(drained[1], d2) == 0,
        "streamer: drain max_tier 3 returns self, world-near");
    check(lp_texture_streamer_drain_ready(ready, 10, 3, drained,
              8) == 0,
        "streamer: drain max_tier 3 leaves prefetch queued");
    nd = lp_texture_streamer_drain_ready(ready, 10, 4, drained, 8);
    check(nd == 1 && std::strcmp(drained[0], d4) == 0,
        "streamer: drain max_tier 4 returns the prefetch");
    check(lp_texture_streamer_enqueue_ready_if_pooled(ready, d1, 0,
              1.0f, 1) == 1, "streamer: re-enqueue pooled d1");
    check(lp_texture_streamer_enqueue_ready_if_pooled(ready,
              "66666666-0000-0000-0000-000000000011", 0, 1.0f, 1) ==
          0, "streamer: enqueue unknown returns 0");
    check(lp_texture_streamer_drain_ready(ready, 10, 4, drained,
              8) == 1, "streamer: drain returns re-enqueued d1");
    check(lp_texture_streamer_stream_state(ready,
              "66666666-0000-0000-0000-000000000011") == -1,
        "streamer: unknown id has no track");
    check(lp_texture_streamer_request(nullptr, d1, 0, 1.0f, 128, 1,
              0, 0) == -1, "streamer: request NULL fails honestly");
    check(lp_texture_streamer_pump(nullptr, 1, 6, 0) == -1,
        "streamer: pump NULL fails honestly");
    lp_render_pool_destroy(ready);
    lp_render_pool_destroy(pool);
}

/* ---- G. Scene culler (trunk flat-vs-indexed test) --------------- */
static void section_culler(void) {
    std::printf("== culler ==\n");
    /* Priority tiers (WorldRenderOptimization). */
    check(lp_culler_priority_tier(1, 1, 0, 0, 64.0f) == 0,
        "culler: self avatar tier 0");
    check(lp_culler_priority_tier(1, 0, 0, 0, 256.0f) == 1,
        "culler: other avatar within 32 m tier 1");
    check(lp_culler_priority_tier(1, 0, 0, 0, 1600.0f) == 2,
        "culler: other avatar beyond 32 m tier 2");
    check(lp_culler_priority_tier(0, 0, 1, 1, 64.0f) == 0,
        "culler: self body attachment tier 0");
    check(lp_culler_priority_tier(0, 0, 1, 0, 256.0f) == 1,
        "culler: other body attachment within 32 m tier 1");
    check(lp_culler_priority_tier(0, 0, 1, 0, 1600.0f) == 2,
        "culler: other body attachment beyond 32 m tier 2");
    check(lp_culler_priority_tier(0, 0, 0, 0, 100.0f) == 2,
        "culler: near prim tier 2");
    check(lp_culler_priority_tier(0, 0, 0, 0, 10000.0f) == 2,
        "culler: distant prim tier 2 (tier 3 is a queue tier)");
    /* Primitive visibility rules. */
    check(lp_culler_avatar_visible(64.0f, 4096.0f, 0, 1, 64.0f, 0) ==
          1, "culler: self avatar inside near guard visible");
    check(lp_culler_avatar_visible(256.0f, 4096.0f, 1, 0, 64.0f,
              0) == 1, "culler: avatar in frustum visible");
    check(lp_culler_avatar_visible(256.0f, 4096.0f, 0, 0, 64.0f,
              0) == 0, "culler: avatar out of frustum culled");
    check(lp_culler_avatar_visible(10000.0f, 4096.0f, 1, 0, 64.0f,
              0) == 0, "culler: avatar out of range culled");
    check(lp_culler_avatar_visible(10000.0f, 4096.0f, 1, 0, 64.0f,
              1) == 1, "culler: isolated avatar bypasses range");
    check(lp_culler_avatar_visible(10000.0f, 4096.0f, 0, 0, 64.0f,
              1) == 1,
        "culler: isolated avatar bypasses range and frustum");
    check(lp_culler_world_visible(256.0f, 4096.0f, 1.732f, 1, 64.0f,
              0) == 1, "culler: world object in frustum visible");
    check(lp_culler_world_visible(256.0f, 4096.0f, 1.732f, 0, 64.0f,
              0) == 0, "culler: world object out of frustum culled");
    check(lp_culler_world_visible(64.0f, 4096.0f, 1.732f, 0, 64.0f,
              0) == 1, "culler: world object inside near guard visible");
    check(lp_culler_world_visible(10000.0f, 4096.0f, 1.732f, 1,
              64.0f, 1) == 1,
        "culler: isolated world object bypasses range");
    check(lp_scene_sync_interval_ns(1) == 120000000LL,
        "culler: streaming sync interval 120 ms");
    check(lp_scene_sync_interval_ns(0) == 500000000LL,
        "culler: idle sync interval 500 ms");
    /* The trunk scenario: self avatar 10 at (128,128,25), HUD 11
     * (point 35, parent 10), shirt 12 (point 5 Chest, parent 10),
     * nearPrim 20 at (128,136,25), behindPrim 21 at (128,90,25);
     * camera (128,120,25), draw 64, frustum fovY 60 / aspect 1.5 /
     * near 0.1 / far 64. Candidates [10, 12, 20] either way. */
    LpSceneCullObject objects[5];
    objects[0] = cull_obj(10, 0, 0, 1, 128.0f, 128.0f, 25.0f,
        0.45f, 0.6f, 1.8f);
    objects[1] = cull_obj(11, 10, 35, 0, 0.0f, 0.0f, 0.0f,
        1.0f, 1.0f, 1.0f);
    objects[2] = cull_obj(12, 10, 5, 0, 0.0f, 0.0f, 0.0f,
        1.0f, 1.0f, 1.0f);
    objects[3] = cull_obj(20, 0, 0, 0, 128.0f, 136.0f, 25.0f,
        2.0f, 2.0f, 2.0f);
    objects[4] = cull_obj(21, 0, 0, 0, 128.0f, 90.0f, 25.0f,
        2.0f, 2.0f, 2.0f);
    float planes[24];
    build_planes(128.0f, 120.0f, 25.0f, 128.0f, 150.0f, 25.0f,
        60.0f, 1.5f, 0.1f, 64.0f, planes);
    LpSceneDrawCandidate cand[16];
    size_t cand_count = 0;
    LpSceneCullCounts counts;
    int64_t culled_avatars[8];
    /* FLAT path (octree NULL). */
    check(lp_scene_culler_collect(objects, 5, nullptr, 128.0f,
              120.0f, 25.0f, 64.0f, planes, nullptr, 0, nullptr, 0,
              -1, 10, 0, cand, 16, &cand_count, &counts,
              culled_avatars, 8) == LP_OK, "culler: flat collect ok");
    check(cand_count == 3 && cand[0].local_id == 10 &&
          cand[1].local_id == 12 && cand[2].local_id == 20,
        "culler: flat candidates [10, 12, 20]");
    check(cand[0].priority_tier == 0 && cand[1].priority_tier == 0 &&
          cand[2].priority_tier == 2,
        "culler: flat candidate tiers 0, 0, 2");
    check(counts.avatars == 1 && counts.attachments == 1 &&
          counts.culled == 1, "culler: flat counts 1/1/1");
    /* INDEXED path (octree with the world objects). */
    LpSpatialOctree* tree = lp_octree_create(-128.0f, 384.0f,
        -64.0f, 4096.0f);
    lp_octree_upsert(tree, 20, 128.0f, 136.0f, 25.0f, 1.732f);
    lp_octree_upsert(tree, 21, 128.0f, 90.0f, 25.0f, 1.732f);
    size_t idx_count = 0;
    LpSceneCullCounts idx_counts;
    check(lp_scene_culler_collect(objects, 5, tree, 128.0f, 120.0f,
              25.0f, 64.0f, planes, nullptr, 0, nullptr, 0, -1, 10,
              0, cand, 16, &idx_count, &idx_counts, culled_avatars,
              8) == LP_OK, "culler: indexed collect ok");
    check(idx_count == 3 && cand[0].local_id == 10 &&
          cand[1].local_id == 12 && cand[2].local_id == 20,
        "culler: indexed candidates [10, 12, 20]");
    check(idx_counts.avatars == 1 && idx_counts.attachments == 1,
        "culler: indexed counts agree with flat");
    check(idx_counts.culled >= 1, "culler: indexed culled >= 1");
    /* Water-hidden: 20 drops out of both paths. */
    int64_t water[1] = {20};
    lp_scene_culler_collect(objects, 5, nullptr, 128.0f, 120.0f,
        25.0f, 64.0f, planes, water, 1, nullptr, 0, -1, 10, 0, cand,
        16, &cand_count, &counts, culled_avatars, 8);
    check(cand_count == 2 && cand[0].local_id == 10 &&
          cand[1].local_id == 12, "culler: water-hidden drops 20");
    lp_scene_culler_collect(objects, 5, tree, 128.0f, 120.0f, 25.0f,
        64.0f, planes, water, 1, nullptr, 0, -1, 10, 0, cand, 16,
        &idx_count, &idx_counts, culled_avatars, 8);
    check(idx_count == 2 && cand[0].local_id == 10 &&
          cand[1].local_id == 12,
        "culler: indexed water-hidden drops 20");
    /* JellyDolled owner: the shirt is skipped either way, but
     * the two paths COUNT it differently — the trunk's own
     * asymmetry, recorded in the header, asserted per path. */
    int64_t jelly[1] = {10};
    lp_scene_culler_collect(objects, 5, nullptr, 128.0f, 120.0f,
        25.0f, 64.0f, planes, nullptr, 0, jelly, 1, -1, 10, 0, cand,
        16, &cand_count, &counts, culled_avatars, 8);
    check(cand_count == 2 && cand[0].local_id == 10 &&
          cand[1].local_id == 20 && counts.attachments == 0,
        "culler: flat JellyDoll counts 0 attachments");
    lp_scene_culler_collect(objects, 5, tree, 128.0f, 120.0f, 25.0f,
        64.0f, planes, nullptr, 0, jelly, 1, -1, 10, 0, cand, 16,
        &idx_count, &idx_counts, culled_avatars, 8);
    check(idx_count == 2 && cand[0].local_id == 10 &&
          cand[1].local_id == 20 && idx_counts.attachments == 1,
        "culler: indexed JellyDoll counts 1 attachment");
    /* Isolated fast path: 20 alone; missing id is empty. */
    lp_scene_culler_collect(objects, 5, tree, 128.0f, 120.0f, 25.0f,
        64.0f, planes, nullptr, 0, nullptr, 0, 20, 10, 0, cand, 16,
        &idx_count, &idx_counts, culled_avatars, 8);
    check(idx_count == 1 && cand[0].local_id == 20 &&
          idx_counts.avatars == 0 && idx_counts.attachments == 0,
        "culler: isolated 20 returns only 20");
    lp_scene_culler_collect(objects, 5, tree, 128.0f, 120.0f, 25.0f,
        64.0f, planes, nullptr, 0, nullptr, 0, 999, 10, 0, cand, 16,
        &idx_count, &idx_counts, culled_avatars, 8);
    check(idx_count == 0, "culler: isolated missing id is empty");
    check(lp_scene_culler_collect(nullptr, 1, nullptr, 0.0f, 0.0f,
              0.0f, 64.0f, nullptr, nullptr, 0, nullptr, 0, -1, -1,
              0, cand, 16, &cand_count, &counts, culled_avatars,
              8) == LP_INVALID_ARGUMENT,
        "culler: NULL objects fails honestly");
    lp_octree_destroy(tree);
}

/* ---- H. Texture helpers (trunk TextureData / J2K goldens) ------- */
static void section_texture_helpers(void) {
    std::printf("== texture helpers ==\n");
    check(lp_texture_expected_gpu_mip_levels(4, 4) == 3,
        "tex: 4x4 expects 3 mip levels");
    check(lp_texture_expected_gpu_mip_levels(1, 1) == 1,
        "tex: 1x1 expects 1 mip level");
    check(lp_texture_expected_gpu_mip_levels(512, 256) == 10,
        "tex: 512x256 expects 10 mip levels");
    check(lp_texture_expected_gpu_mip_levels(0, 4) == -1,
        "tex: bad dimensions fail honestly");
    int64_t one[1] = {64};
    check(lp_texture_gpu_bytes_dims(4, 4, one, 1) == 84,
        "tex: 4x4 single level accounts 84 bytes");
    int64_t three[3] = {64, 16, 4};
    check(lp_texture_gpu_bytes_dims(4, 4, three, 3) == 84,
        "tex: 4x4 three levels sum to 84");
    int64_t one_px[1] = {4};
    check(lp_texture_gpu_bytes_dims(1, 1, one_px, 1) == 4,
        "tex: 1x1 accounts 4 bytes");
    check(lp_texture_gpu_bytes_dims(8, 8, nullptr, 0) == 340,
        "tex: 8x8 hardware pyramid accounts 340 bytes");
    check(lp_texture_gpu_bytes_dims(0, 4, nullptr, 0) == -1,
        "tex: gpu bytes bad dimensions fail honestly");
    uint8_t rgba[16] = {255, 0, 0, 255, 0, 255, 0, 255,
                        0, 0, 255, 255, 255, 255, 255, 255};
    uint8_t packed[8] = {0};
    check(lp_texture_pack_rgb565(rgba, 4, packed) == LP_OK,
        "tex: pack RGB565 ok");
    check(packed[0] == 0x00 && packed[1] == 0xF8,
        "tex: red packs 0xF800");
    check(packed[2] == 0xE0 && packed[3] == 0x07,
        "tex: green packs 0x07E0");
    check(packed[4] == 0x1F && packed[5] == 0x00,
        "tex: blue packs 0x001F");
    check(packed[6] == 0xFF && packed[7] == 0xFF,
        "tex: white packs 0xFFFF");
    check(lp_texture_pack_rgb565(nullptr, 1, packed) ==
          LP_INVALID_ARGUMENT, "tex: pack NULL fails honestly");
    check(lp_j2k_recommended_target_dimension(18.0f, 0.8f, 512, 2,
              1) == 512, "j2k: avatar at 18 m decodes full 512");
    check(lp_j2k_recommended_target_dimension(8.0f, 1.0f, 512, 0,
              0) == 512, "j2k: 8 m decodes full 512");
    check(lp_j2k_recommended_target_dimension(30.0f, 1.0f, 512, 0,
              0) == 256, "j2k: 30 m decodes 256");
    /* Trunk asserts only <= 64 here (SpatialOctreeAndSceneIndex-
     * Test); the exact value is 32: 512 >> 5 = 16, floored to the
     * 32 px preload minimum by the trunk's coerceIn. */
    check(lp_j2k_recommended_target_dimension(100.0f, 1.0f, 512, 2,
              0) == 32, "j2k: 100 m with boost 2 decodes 32 (floor)");
    check(lp_j2k_recommended_target_dimension(100.0f, 1.0f, 512, 0,
              0) == 64, "j2k: 100 m without boost decodes 64");
    check(lp_j2k_recommended_target_dimension(5.0f, 1.0f, 512, 0,
              0) == 512, "j2k: 5 m decodes full 512");
}

/* ---- I. Background frame prep worker (trunk test) --------------- */
static void section_prep_worker(void) {
    std::printf("== prep worker ==\n");
    LpPreparedScene stored;
    std::memset(&stored, 0, sizeof(stored));
    stored.scene_version = 7;
    stored.cam_pos.x = 128.0f; stored.cam_pos.y = 120.0f;
    stored.cam_pos.z = 25.0f;
    stored.draw_distance_m = 64.0f;
    stored.is_mouselook = 0;
    stored.isolated_local_id = -1;
    stored.self_local_id = -1;
    LpPreparedScene same = stored;
    check(lp_frame_prep_snapshot_matches(&stored, &same) == 1,
        "prep: identical snapshot matches");
    LpPreparedScene moved1 = stored;
    moved1.cam_pos.y = 121.0f;
    check(lp_frame_prep_snapshot_matches(&stored, &moved1) == 1,
        "prep: camera moved 1 m still matches");
    LpPreparedScene moved2 = stored;
    moved2.cam_pos.y = 122.0f;
    check(lp_frame_prep_snapshot_matches(&stored, &moved2) == 0,
        "prep: camera moved 2 m is stale");
    LpPreparedScene versioned = stored;
    versioned.scene_version = 8;
    check(lp_frame_prep_snapshot_matches(&stored, &versioned) == 0,
        "prep: version change is stale");
    LpPreparedScene drawn = stored;
    drawn.draw_distance_m = 32.0f;
    check(lp_frame_prep_snapshot_matches(&stored, &drawn) == 0,
        "prep: draw distance change is stale");
    LpPreparedScene moused = stored;
    moused.is_mouselook = 1;
    check(lp_frame_prep_snapshot_matches(&stored, &moused) == 0,
        "prep: mouselook change is stale");
    LpPreparedScene selfed = stored;
    selfed.self_local_id = 10;
    check(lp_frame_prep_snapshot_matches(&stored, &selfed) == 0,
        "prep: self change is stale");
    LpPreparedScene isolated = stored;
    isolated.isolated_local_id = 20;
    check(lp_frame_prep_snapshot_matches(&stored, &isolated) == 0,
        "prep: isolated change is stale");
    LpFramePrepWorker* worker = lp_frame_prep_create();
    check(worker != nullptr, "prep: create");
    LpSceneCullObject objects[1];
    objects[0] = cull_obj(1, 0, 0, 0, 128.0f, 130.0f, 25.0f,
        1.0f, 1.0f, 1.0f);
    LpSpatialOctree* tree = lp_octree_create(-128.0f, 384.0f,
        -64.0f, 4096.0f);
    lp_octree_upsert(tree, 1, 128.0f, 130.0f, 25.0f, 1.0f);
    float planes[24];
    build_planes(128.0f, 120.0f, 25.0f, 128.0f, 150.0f, 25.0f,
        60.0f, 1.5f, 0.1f, 64.0f, planes);
    check(lp_frame_prep_schedule(worker, objects, 1, tree, 7,
              128.0f, 120.0f, 25.0f, 64.0f, planes, nullptr, 0,
              nullptr, 0, -1, -1, 0) == LP_OK,
        "prep: schedule ok");
    LpSceneDrawCandidate cand[16];
    size_t cand_count = 0;
    LpSceneCullCounts counts;
    check(lp_frame_prep_consume_if_fresh(worker, 7, 128.0f, 120.0f,
              25.0f, 64.0f, 0, -1, -1, cand, 16, &cand_count,
              &counts) == 1 && cand_count == 1 &&
          cand[0].local_id == 1,
        "prep: consume fresh returns the prepared prim");
    check(lp_frame_prep_consume_if_fresh(worker, 7, 128.0f, 120.0f,
              25.0f, 64.0f, 0, -1, -1, cand, 16, &cand_count,
              &counts) == 0, "prep: second consume finds nothing");
    lp_frame_prep_schedule(worker, objects, 1, tree, 7, 128.0f,
        120.0f, 25.0f, 64.0f, planes, nullptr, 0, nullptr, 0, -1,
        -1, 0);
    check(lp_frame_prep_consume_if_fresh(worker, 7, 128.0f, 121.0f,
              25.0f, 64.0f, 0, -1, -1, cand, 16, &cand_count,
              &counts) == 1,
        "prep: consume within 1.5 m still fresh");
    lp_frame_prep_schedule(worker, objects, 1, tree, 7, 128.0f,
        120.0f, 25.0f, 64.0f, planes, nullptr, 0, nullptr, 0, -1,
        -1, 0);
    check(lp_frame_prep_consume_if_fresh(worker, 7, 128.0f, 122.0f,
              25.0f, 64.0f, 0, -1, -1, cand, 16, &cand_count,
              &counts) == 0, "prep: consume past 1.5 m is stale");
    lp_frame_prep_schedule(worker, objects, 1, tree, 7, 128.0f,
        120.0f, 25.0f, 64.0f, planes, nullptr, 0, nullptr, 0, -1,
        -1, 0);
    lp_frame_prep_invalidate(worker);
    check(lp_frame_prep_consume_if_fresh(worker, 7, 128.0f, 120.0f,
              25.0f, 64.0f, 0, -1, -1, cand, 16, &cand_count,
              &counts) == 0, "prep: invalidate drops the result");
    lp_frame_prep_shutdown(worker);
    lp_frame_prep_schedule(worker, objects, 1, tree, 7, 128.0f,
        120.0f, 25.0f, 64.0f, planes, nullptr, 0, nullptr, 0, -1,
        -1, 0);
    check(lp_frame_prep_consume_if_fresh(worker, 7, 128.0f, 120.0f,
              25.0f, 64.0f, 0, -1, -1, cand, 16, &cand_count,
              &counts) == 0,
        "prep: schedule after shutdown is dropped");
    check(lp_frame_prep_schedule(nullptr, objects, 1, tree, 7,
              128.0f, 120.0f, 25.0f, 64.0f, planes, nullptr, 0,
              nullptr, 0, -1, -1, 0) == LP_INVALID_ARGUMENT,
        "prep: schedule NULL fails honestly");
    lp_frame_prep_destroy(worker);
    lp_octree_destroy(tree);
}

/* ---- J. Local-light budgeter (existing cycle-178 functions) ----- */
static void section_lights(void) {
    std::printf("== lights ==\n");
    check(feq(lp_local_light_score(100.0f, 5.0f, 1.0f), 87.5f,
              0.001f), "lights: score (100, 5, 1) is 87.5");
    check(feq(lp_local_light_score(25.0f, 2.0f, 2.0f), 11.5f,
              0.001f), "lights: score (25, 2, 2) is 11.5");
    check(feq(lp_local_light_score(0.0f, 1.0f, 0.05f), 0.0f,
              0.001f), "lights: score clamps negative to 0");
    check(lp_local_light_is_eligible(0.01f, 1.0f) == 0,
        "lights: radius 0.01 ineligible");
    check(lp_local_light_is_eligible(5.0f, 0.0005f) == 0,
        "lights: intensity 0.0005 ineligible");
    check(lp_local_light_is_eligible(5.0f, 1.0f) == 1,
        "lights: radius 5 intensity 1 eligible");
    check(feq(lp_local_light_reach_sq(32.0f, 8.0f), 1600.0f, 0.001f),
        "lights: reach (32 + 8)^2 is 1600");
    LpLocalLightCandidate cands[5];
    std::memset(cands, 0, sizeof(cands));
    cands[0].id = 1; cands[0].pos.x = 10.0f;
    cands[0].radius = 5.0f; cands[0].intensity = 1.0f;
    cands[1].id = 2; cands[1].pos.x = 5.0f;
    cands[1].radius = 2.0f; cands[1].intensity = 2.0f;
    cands[2].id = 3; cands[2].pos.x = 20.0f;
    cands[2].radius = 8.0f; cands[2].intensity = 0.5f;
    cands[3].id = 4; cands[3].pos.x = 3.0f;
    cands[3].radius = 0.01f; cands[3].intensity = 1.0f;
    cands[4].id = 5; cands[4].pos.x = 40.0f;
    cands[4].radius = 1.0f; cands[4].intensity = 1.0f;
    LpVec3 cam;
    cam.x = 0.0f; cam.y = 0.0f; cam.z = 0.0f;
    int64_t selected[24];
    int32_t selected_count = -1;
    check(lp_local_lights_select_top(cands, 5, cam, 2, 32.0f,
              selected, 24, &selected_count) == LP_OK &&
          selected_count == 2 && selected[0] == 2 &&
          selected[1] == 1,
        "lights: select top 2 returns [2, 1] by score");
    check(lp_local_lights_select_top(cands, 5, cam, 24, 32.0f,
              selected, 24, &selected_count) == LP_OK &&
          selected_count == 3 && selected[0] == 2 &&
          selected[1] == 1 && selected[2] == 3,
        "lights: select all eligible returns [2, 1, 3]");
    check(lp_local_lights_select_top(nullptr, 0, cam, 2, 32.0f,
              selected, 24, &selected_count) == LP_OK &&
          selected_count == 0,
        "lights: empty select returns 0");
    check(lp_local_lights_select_top(cands, 5, cam, 2, 32.0f,
              selected, 1, &selected_count) == LP_INVALID_ARGUMENT,
        "lights: capacity below max_lights fails honestly");
}

int main(void) {
    section_frustum();
    section_octree();
    section_governor();
    section_queue();
    section_pool();
    section_streamer();
    section_culler();
    section_texture_helpers();
    section_prep_worker();
    section_lights();
    std::printf("pipeline_harness: %d passed, %d failed\n", g_pass,
        g_fail);
    return g_fail == 0 ? 0 : 1;
}
