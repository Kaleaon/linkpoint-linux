/*
 * mesh_sculpt_supply_harness — non-Qt check of the linkpoint-base
 * C ABI mesh/sculpt prim supply surface (mirror cycle 104,
 * Dec 3, 2026: Android remote main
 * 3b0b7c706451fd1a4f6adb450299e729b40ef4f4, parent 1e778827 —
 * "feat(app): Killer Frost water prims — mesh/sculpt prim
 * supply (LlMesh→PrimMesh)").
 *
 * The PURE verbs (lp_prim_mesh_face_triangle_count /
 * lp_prim_mesh_triangulate_face / lp_prim_mesh_triangulate /
 * lp_prim_mesh_bounds / lp_prim_mesh_supply_kind /
 * lp_water_prim_supply_decision /
 * lp_water_prim_is_finite_box_for_supply) are computed by
 * the stub FOR REAL and are checked against the trunk's
 * PrimMesh.triangulated() (PrimVolume.kt at 3b0b7c70),
 * WaterPrimRender.planFor / surfaceFaceIndices / waterLevel
 * (WaterPrimRender.kt at 3b0b7c70) and WorldRenderer.
 * syncWaterPrims (WorldRenderer.kt :591-613/:917-928 at
 * 3b0b7c70) verbatim. The session verb
 * (lp_water_prim_supply_mesh, the cpuFacesForPick end)
 * fails honestly (LP_NOT_LINKED) with the usual echoes —
 * an echo, never a live fetcher, cache, or PrimMesh.
 *
 * FIXTURE (the harness's analogue of the trunk test's
 * singleFaceBoxMesh): one MeshFace holding a unit box —
 * 24 vertices (6 faces x 4 corners, each vertex carrying
 * its own face's normal, exactly as the trunk's merge
 * keeps each source face's normals), 36 indices (12
 * triangles). Face order: top (z=+0.5, normal (0,0,1))
 * first, then bottom, then the four sides. The trunk's
 * `topTriangles` is face 0 of PrimVolume.build — its exact
 * count depends on the build detail and is NOT pinned
 * here; this fixture pins the same INVARIANTS with known
 * counts: the top quad is 2 triangles, the whole box is
 * 12, the bounds are (-0.5,-0.5,-0.5, 0.5,0.5,0.5).
 * The trunk boxObj scale (2,4,1) at (10,20,30) is reused
 * for the level / displacer vectors, so the expected
 * numbers (30.5, rect (9,18,11,22), z (29.5,30.5)) are
 * the trunk's numbers verbatim.
 *
 * HARNESS-LOCAL MODELS (labelled, not live calls):
 * planFor itself is a session verb and fails honestly, so
 * the plan vectors (T3/T4/T5) are checked through the
 * pure pieces that compose them: the triangulated mesh
 * (pure), the per-triangle surface test (the trunk's
 * surfaceFaceIndices: MEAN normal per face, scaled by
 * the inverse-transpose of the scale, then
 * isSurfaceFace(scaled.z) — reproduced here per
 * triangulated triangle), the finite-box gate (pure),
 * and the water level (max world z over the surface
 * triangles — planFor's waterLevel rule — computed here
 * from the triangulated output). The displacer vector
 * (T6) goes through the existing pure
 * lp_displacer_cut_from_bounds, fed with the
 * triangulated mesh's bounds — the new bit this cycle
 * is that the bounds come from the triangulated supply.
 *
 * Traps this harness pins (do not "fix" them): the
 * triangulated ids are triangle ids, NOT SL face numbers
 * (the harness checks the ids are 0..N-1 sequential even
 * when the source face carried SL face number 7); the
 * finite-box rule is parametric-only by an explicit
 * sculpt == null gate (default params + sculpt still
 * give 0); a pending asset is a SKIP for this sync, never
 * a NotWater plan (the decision verb returns PENDING);
 * the fetchers request each asset once (no re-request
 * symbol exists); degenerate triangles are KEPT (the
 * collinear triple still counts and triangulates);
 * out-of-range triples are dropped and a trailing 1-2
 * indices are dropped; empty indices mean identity;
 * skin data is never transported (LpMeshFace has no skin
 * fields at all); the sculpt cache key is "assetId:type"
 * (the kind verb distinguishes type 1 from type 5, and
 * any other type takes the sculpt-map path).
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

static int nearf(float got, float want, float tol) {
    return std::fabs(got - want) <= tol;
}

/* ---- fixture: one-face unit box (see header) ---- */

/* 24 vertices: top, bottom, +x, -x, +y, -y — 4 corners each. */
static const float kBoxPos[24 * 3] = {
    /* top z=+0.5 */
    -0.5f, -0.5f, 0.5f,  0.5f, -0.5f, 0.5f,  0.5f, 0.5f, 0.5f,  -0.5f, 0.5f, 0.5f,
    /* bottom z=-0.5 */
    -0.5f, -0.5f, -0.5f,  0.5f, -0.5f, -0.5f,  0.5f, 0.5f, -0.5f,  -0.5f, 0.5f, -0.5f,
    /* +x */
    0.5f, -0.5f, -0.5f,  0.5f, 0.5f, -0.5f,  0.5f, 0.5f, 0.5f,  0.5f, -0.5f, 0.5f,
    /* -x */
    -0.5f, -0.5f, -0.5f,  -0.5f, -0.5f, 0.5f,  -0.5f, 0.5f, 0.5f,  -0.5f, 0.5f, -0.5f,
    /* +y */
    -0.5f, 0.5f, -0.5f,  0.5f, 0.5f, -0.5f,  0.5f, 0.5f, 0.5f,  -0.5f, 0.5f, 0.5f,
    /* -y */
    -0.5f, -0.5f, -0.5f,  -0.5f, -0.5f, 0.5f,  0.5f, -0.5f, 0.5f,  0.5f, -0.5f, -0.5f,
};

static const float kBoxNor[24 * 3] = {
    /* top (0,0,1) x4 */
    0.0f, 0.0f, 1.0f,  0.0f, 0.0f, 1.0f,  0.0f, 0.0f, 1.0f,  0.0f, 0.0f, 1.0f,
    /* bottom (0,0,-1) x4 */
    0.0f, 0.0f, -1.0f,  0.0f, 0.0f, -1.0f,  0.0f, 0.0f, -1.0f,  0.0f, 0.0f, -1.0f,
    /* +x (1,0,0) x4 */
    1.0f, 0.0f, 0.0f,  1.0f, 0.0f, 0.0f,  1.0f, 0.0f, 0.0f,  1.0f, 0.0f, 0.0f,
    /* -x (-1,0,0) x4 */
    -1.0f, 0.0f, 0.0f,  -1.0f, 0.0f, 0.0f,  -1.0f, 0.0f, 0.0f,  -1.0f, 0.0f, 0.0f,
    /* +y (0,1,0) x4 */
    0.0f, 1.0f, 0.0f,  0.0f, 1.0f, 0.0f,  0.0f, 1.0f, 0.0f,  0.0f, 1.0f, 0.0f,
    /* -y (0,-1,0) x4 */
    0.0f, -1.0f, 0.0f,  0.0f, -1.0f, 0.0f,  0.0f, -1.0f, 0.0f,  0.0f, -1.0f, 0.0f,
};

static const float kBoxUv[24 * 2] = {
    0.0f, 0.0f, 1.0f, 0.0f, 1.0f, 1.0f, 0.0f, 1.0f,
    0.0f, 0.0f, 1.0f, 0.0f, 1.0f, 1.0f, 0.0f, 1.0f,
    0.0f, 0.0f, 1.0f, 0.0f, 1.0f, 1.0f, 0.0f, 1.0f,
    0.0f, 0.0f, 1.0f, 0.0f, 1.0f, 1.0f, 0.0f, 1.0f,
    0.0f, 0.0f, 1.0f, 0.0f, 1.0f, 1.0f, 0.0f, 1.0f,
    0.0f, 0.0f, 1.0f, 0.0f, 1.0f, 1.0f, 0.0f, 1.0f,
};

static const int kBoxIdx[36] = {
    0, 1, 2, 0, 2, 3,        /* top */
    4, 6, 5, 4, 7, 6,        /* bottom */
    8, 9, 10, 8, 10, 11,     /* +x */
    12, 13, 14, 12, 14, 15,  /* -x */
    16, 17, 18, 16, 18, 19,  /* +y */
    20, 21, 22, 20, 22, 23,  /* -y */
};

static LpMeshFace box_face(void) {
    LpMeshFace f;
    f.face_index = 0;
    f.vertex_count = 24;
    f.positions = kBoxPos;
    f.normals = kBoxNor;
    f.uvs = kBoxUv;
    f.index_count = 36;
    f.indices = kBoxIdx;
    return f;
}

/* Trunk T5 fixture verbatim: a single vertical quad, normals
 * (0,-1,0), indices (0,1,2, 0,2,3). */
static const float kQuadPos[12] = {
    0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f,
    1.0f, 0.0f, 1.0f, 0.0f, 0.0f, 1.0f,
};
static const float kQuadNor[12] = {
    0.0f, -1.0f, 0.0f, 0.0f, -1.0f, 0.0f,
    0.0f, -1.0f, 0.0f, 0.0f, -1.0f, 0.0f,
};
static const float kQuadUv[8] = {
    0.0f, 0.0f, 1.0f, 0.0f, 1.0f, 1.0f, 0.0f, 1.0f,
};
static const int kQuadIdx[6] = {0, 1, 2, 0, 2, 3};

/* Trunk T2 fixture verbatim: 3 vertices, indices
 * (0,1,7, 0,1,2) — the (0,1,7) triple is out of range. */
static const float kBadPos[9] = {
    0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f,
};
static const float kBadNor[9] = {
    0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 1.0f,
};
static const float kBadUv[6] = {0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 1.0f};
static const int kBadIdx[6] = {0, 1, 7, 0, 1, 2};

/* Model of the trunk's surfaceFaceIndices per triangulated
 * triangle: MEAN normal of the triangle's three vertices,
 * scaled by the inverse-transpose of the scale, normalised,
 * then isSurfaceFace(scaled.z). For the axis-aligned
 * fixture normals the inverse-transpose keeps the axis, so
 * the scale (2,4,1) does not move any triangle across the
 * 0.5 boundary — but the scale IS applied, as the trunk
 * applies it. */
static int tri_is_surface(const LpPrimTriangle* t, const float scale[3]) {
    float mx = 0.0f, my = 0.0f, mz = 0.0f;
    for (int v = 0; v < 3; v++) {
        mx += t->normals[v * 3];
        my += t->normals[v * 3 + 1];
        mz += t->normals[v * 3 + 2];
    }
    mx /= 3.0f;
    my /= 3.0f;
    mz /= 3.0f;
    /* Inverse-transpose scale, then normalise. */
    const float sx = mx / scale[0];
    const float sy = my / scale[1];
    const float sz = mz / scale[2];
    const float len = std::sqrt(sx * sx + sy * sy + sz * sz);
    if (len < 1e-12f) return 0;
    return lp_water_prim_is_surface_face(sz / len);
}

/* Model of planFor's waterLevel rule: the world z of the top
 * of the surface triangles (identity rotation here, so world
 * z = position.z + local z * scale.z). */
static float tri_water_level(const LpPrimTriangle* tris, int count,
                             const float scale[3],
                             const float world_position[3]) {
    float top = -1e30f;
    for (int t = 0; t < count; t++) {
        if (!tri_is_surface(&tris[t], scale)) continue;
        for (int v = 0; v < 3; v++) {
            const float wz = world_position[2] +
                             tris[t].positions[v * 3 + 2] * scale[2];
            if (wz > top) top = wz;
        }
    }
    return top;
}

int main(void) {
    std::printf("mesh_sculpt_supply harness — LlMesh->PrimMesh supply vs stub\n");

    /* S1 — sculpt-kind constants. */
    check("S1: LP_SCULPT_TYPE_SCULPT is 1", LP_SCULPT_TYPE_SCULPT == 1);
    check("S1: LP_SCULPT_TYPE_MESH is 5", LP_SCULPT_TYPE_MESH == 5);
    check("S1: supply kind enum values",
          LP_MESH_SUPPLY_PARAMETRIC == 0 && LP_MESH_SUPPLY_MESH == 1 &&
              LP_MESH_SUPPLY_SCULPT == 2 && LP_MESH_SUPPLY_PENDING == 3);

    /* S2 — face_triangle_count (trunk: triangulated() count). */
    const LpMeshFace box = box_face();
    check("S2: single-face box counts 12 triangles",
          lp_prim_mesh_face_triangle_count(&box) == 12);
    LpMeshFace bad;
    bad.face_index = 0;
    bad.vertex_count = 3;
    bad.positions = kBadPos;
    bad.normals = kBadNor;
    bad.uvs = kBadUv;
    bad.index_count = 6;
    bad.indices = kBadIdx;
    check("S2: out-of-range triple dropped, count is 1 (T2)",
          lp_prim_mesh_face_triangle_count(&bad) == 1);
    LpMeshFace empty_idx;
    empty_idx.face_index = 0;
    empty_idx.vertex_count = 4;
    empty_idx.positions = kQuadPos;
    empty_idx.normals = kQuadNor;
    empty_idx.uvs = kQuadUv;
    empty_idx.index_count = 0;
    empty_idx.indices = nullptr;
    check("S2: empty indices mean identity, 4 verts -> 1 triangle",
          lp_prim_mesh_face_triangle_count(&empty_idx) == 1);
    static const int kTrailIdx[5] = {0, 1, 2, 0, 1};
    LpMeshFace trail = empty_idx;
    trail.index_count = 5;
    trail.indices = kTrailIdx;
    check("S2: trailing 1-2 indices dropped, 5 indices -> 1",
          lp_prim_mesh_face_triangle_count(&trail) == 1);
    check("S2: NULL face counts -1",
          lp_prim_mesh_face_triangle_count(nullptr) == -1);
    LpMeshFace neg = box;
    neg.vertex_count = -1;
    check("S2: negative vertex_count counts -1",
          lp_prim_mesh_face_triangle_count(&neg) == -1);
    LpMeshFace null_idx = bad;
    null_idx.indices = nullptr;
    check("S2: non-empty indices with NULL array counts -1",
          lp_prim_mesh_face_triangle_count(&null_idx) == -1);

    /* S3 — triangulate_face (trunk: triangulatedSplits...). */
    LpPrimTriangle tris[12];
    int n = -1;
    check("S3: triangulate_face returns LP_OK",
          lp_prim_mesh_triangulate_face(&box, 0, tris, 12, &n) == LP_OK);
    check("S3: 12 triangles written", n == 12);
    int ids_ok = 1;
    for (int i = 0; i < 12; i++) {
        if (tris[i].triangle_id != i) ids_ok = 0;
    }
    check("S3: ids are fresh sequential 0..11 (triangle ids, not SL faces)",
          ids_ok);
    check("S3: triangle 0 is the top quad first triangle",
          nearf(tris[0].positions[0], -0.5f, 1e-6f) &&
              nearf(tris[0].positions[1], -0.5f, 1e-6f) &&
              nearf(tris[0].positions[2], 0.5f, 1e-6f) &&
              nearf(tris[0].positions[3], 0.5f, 1e-6f) &&
              nearf(tris[0].positions[4], -0.5f, 1e-6f) &&
              nearf(tris[0].positions[5], 0.5f, 1e-6f) &&
              nearf(tris[0].positions[6], 0.5f, 1e-6f) &&
              nearf(tris[0].positions[7], 0.5f, 1e-6f) &&
              nearf(tris[0].positions[8], 0.5f, 1e-6f));
    check("S3: triangle 0 normals are the top face normal (0,0,1)",
          nearf(tris[0].normals[2], 1.0f, 1e-6f) &&
              nearf(tris[0].normals[5], 1.0f, 1e-6f) &&
              nearf(tris[0].normals[8], 1.0f, 1e-6f));
    check("S3: triangle 0 uvs copied (0,0)(1,0)(1,1)",
          nearf(tris[0].uvs[0], 0.0f, 1e-6f) &&
              nearf(tris[0].uvs[1], 0.0f, 1e-6f) &&
              nearf(tris[0].uvs[2], 1.0f, 1e-6f) &&
              nearf(tris[0].uvs[3], 0.0f, 1e-6f) &&
              nearf(tris[0].uvs[4], 1.0f, 1e-6f) &&
              nearf(tris[0].uvs[5], 1.0f, 1e-6f));
    LpPrimTriangle one[1];
    int n1 = -1;
    check("S3: out-of-range face triangulates to exactly 1 (T2)",
          lp_prim_mesh_triangulate_face(&bad, 0, one, 1, &n1) == LP_OK &&
              n1 == 1);
    check("S3: kept triangle is the (0,1,2) triple",
          nearf(one[0].positions[0], 0.0f, 1e-6f) &&
              nearf(one[0].positions[3], 1.0f, 1e-6f) &&
              nearf(one[0].positions[7], 1.0f, 1e-6f));
    LpPrimTriangle small[2];
    small[0].triangle_id = 99;
    int need = -1;
    check("S3: capacity too small is LP_INVALID_ARGUMENT and reports need",
          lp_prim_mesh_triangulate_face(&box, 0, small, 2, &need) ==
                  LP_INVALID_ARGUMENT &&
              need == 12);
    check("S3: capacity too small writes nothing (sentinel kept)",
          small[0].triangle_id == 99);
    check("S3: NULL face is LP_INVALID_ARGUMENT",
          lp_prim_mesh_triangulate_face(nullptr, 0, tris, 12, &n) ==
              LP_INVALID_ARGUMENT);
    check("S3: NULL out is LP_INVALID_ARGUMENT",
          lp_prim_mesh_triangulate_face(&box, 0, nullptr, 12, &n) ==
              LP_INVALID_ARGUMENT);
    check("S3: NULL out_count is LP_INVALID_ARGUMENT",
          lp_prim_mesh_triangulate_face(&box, 0, tris, 12, nullptr) ==
              LP_INVALID_ARGUMENT);
    check("S3: negative first_id is LP_INVALID_ARGUMENT",
          lp_prim_mesh_triangulate_face(&box, -1, tris, 12, &n) ==
              LP_INVALID_ARGUMENT);
    LpPrimTriangle off[2];
    int n2 = -1;
    check("S3: first_id offsets the ids (5,6)",
          lp_prim_mesh_triangulate_face(&bad, 5, off, 1, &n2) == LP_OK &&
              n2 == 1 && off[0].triangle_id == 5);
    /* Degenerate triangle: kept (trunk rule). */
    static const float kDegPos[9] = {
        0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 2.0f, 0.0f, 0.0f,
    };
    static const float kDegNor[9] = {
        0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 1.0f,
    };
    static const float kDegUv[6] = {0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 1.0f};
    static const int kDegIdx[3] = {0, 1, 2};
    LpMeshFace deg;
    deg.face_index = 0;
    deg.vertex_count = 3;
    deg.positions = kDegPos;
    deg.normals = kDegNor;
    deg.uvs = kDegUv;
    deg.index_count = 3;
    deg.indices = kDegIdx;
    check("S3: degenerate (collinear) triangle is KEPT, count 1",
          lp_prim_mesh_face_triangle_count(&deg) == 1);
    LpPrimTriangle deg_out[1];
    int n3 = -1;
    check("S3: degenerate triangle triangulates, id 0",
          lp_prim_mesh_triangulate_face(&deg, 0, deg_out, 1, &n3) ==
                  LP_OK &&
              n3 == 1 && deg_out[0].triangle_id == 0);

    /* S4 — triangulate whole mesh + bounds. */
    LpMeshFace two[2];
    two[0] = box_face();
    two[0].face_index = 7; /* SL face number 7: must NOT survive */
    two[0].index_count = 6;
    two[0].indices = kBoxIdx; /* top quad only: 2 triangles */
    two[1] = box_face();
    two[1].face_index = 3;
    two[1].vertex_count = 24;
    two[1].index_count = 6;
    static const int kSideIdx[6] = {8, 9, 10, 8, 10, 11};
    two[1].indices = kSideIdx; /* +x quad only: 2 triangles */
    LpPrimTriangle all[4];
    int na = -1;
    check("S4: triangulate returns LP_OK",
          lp_prim_mesh_triangulate(two, 2, all, 4, &na) == LP_OK);
    check("S4: 4 triangles across two faces", na == 4);
    int all_ids_ok = 1;
    for (int i = 0; i < 4; i++) {
        if (all[i].triangle_id != i) all_ids_ok = 0;
    }
    check("S4: ids sequential across faces 0..3 (source SL numbers gone)",
          all_ids_ok);
    float b[6];
    check("S4: bounds of the triangulated box are the unit box",
          lp_prim_mesh_bounds(tris, 12, b) == LP_OK &&
              nearf(b[0], -0.5f, 1e-6f) && nearf(b[1], -0.5f, 1e-6f) &&
              nearf(b[2], -0.5f, 1e-6f) && nearf(b[3], 0.5f, 1e-6f) &&
              nearf(b[4], 0.5f, 1e-6f) && nearf(b[5], 0.5f, 1e-6f));
    check("S4: bounds of 0 triangles is LP_INVALID_ARGUMENT",
          lp_prim_mesh_bounds(tris, 0, b) == LP_INVALID_ARGUMENT);
    check("S4: bounds NULL triangles is LP_INVALID_ARGUMENT",
          lp_prim_mesh_bounds(nullptr, 1, b) == LP_INVALID_ARGUMENT);
    LpPrimTriangle dummy[1];
    int ne = -1;
    check("S4: 0 faces triangulates to 0, LP_OK",
          lp_prim_mesh_triangulate(two, 0, dummy, 0, &ne) == LP_OK &&
              ne == 0);
    int need_all = -1;
    check("S4: whole-mesh capacity too small reports need",
          lp_prim_mesh_triangulate(two, 2, dummy, 1, &need_all) ==
                  LP_INVALID_ARGUMENT &&
              need_all == 4);
    check("S4: NULL faces is LP_INVALID_ARGUMENT",
          lp_prim_mesh_triangulate(nullptr, 1, dummy, 1, &ne) ==
              LP_INVALID_ARGUMENT);

    /* S5 — supply kind / decision (syncWaterPrims branch). */
    check("S5: no sculpt -> PARAMETRIC kind",
          lp_prim_mesh_supply_kind(0, 0) == LP_MESH_SUPPLY_PARAMETRIC);
    check("S5: sculpt type 5 -> MESH kind",
          lp_prim_mesh_supply_kind(1, 5) == LP_MESH_SUPPLY_MESH);
    check("S5: sculpt type 1 -> SCULPT kind",
          lp_prim_mesh_supply_kind(1, 1) == LP_MESH_SUPPLY_SCULPT);
    check("S5: sculpt type 2 -> SCULPT kind (only 5 is MESH)",
          lp_prim_mesh_supply_kind(1, 2) == LP_MESH_SUPPLY_SCULPT);
    check("S5: no sculpt, asset absent -> PARAMETRIC (no wait)",
          lp_water_prim_supply_decision(0, 0, 0) ==
              LP_MESH_SUPPLY_PARAMETRIC);
    check("S5: sculpt type 1, asset downloading -> PENDING (later sync)",
          lp_water_prim_supply_decision(1, 1, 0) ==
              LP_MESH_SUPPLY_PENDING);
    check("S5: sculpt type 5, asset downloading -> PENDING (later sync)",
          lp_water_prim_supply_decision(1, 5, 0) ==
              LP_MESH_SUPPLY_PENDING);
    check("S5: sculpt type 1, asset arrived -> SCULPT",
          lp_water_prim_supply_decision(1, 1, 1) ==
              LP_MESH_SUPPLY_SCULPT);
    check("S5: sculpt type 5, asset arrived -> MESH",
          lp_water_prim_supply_decision(1, 5, 1) ==
              LP_MESH_SUPPLY_MESH);

    /* S6 — finite-box rule stays parametric (3b0b7c70). */
    LpPrimParams def_params;
    check("S6: default params fill",
          lp_water_prim_default_prim_params(&def_params) == LP_OK);
    const float ident[4] = {0.0f, 0.0f, 0.0f, 1.0f};
    check("S6: parametric untortured box IS a finite box",
          lp_water_prim_is_finite_box_for_supply(0, &def_params, ident) ==
              1);
    check("S6: sculpt type 1 with default params is NOT a finite box",
          lp_water_prim_is_finite_box_for_supply(1, &def_params, ident) ==
              0);
    check("S6: sculpt type 5 with default params is NOT a finite box",
          lp_water_prim_is_finite_box_for_supply(1, &def_params, ident) ==
              0);
    LpPrimParams twisted = def_params;
    twisted.twist = 0.5f;
    check("S6: tortured parametric box is NOT a finite box",
          lp_water_prim_is_finite_box_for_supply(0, &twisted, ident) ==
              0);
    const float yaw90[4] = {0.0f, 0.0f, 0.70710678f, 0.70710678f};
    check("S6: yaw-only rotation keeps the finite box",
          lp_water_prim_is_finite_box_for_supply(0, &def_params, yaw90) ==
              1);
    const float tilt[4] = {0.70710678f, 0.0f, 0.0f, 0.70710678f};
    check("S6: tilted rotation loses the finite box",
          lp_water_prim_is_finite_box_for_supply(0, &def_params, tilt) ==
              0);
    check("S6: NULL params is 0",
          lp_water_prim_is_finite_box_for_supply(0, nullptr, ident) == 0);
    check("S6: NULL quat is 0",
          lp_water_prim_is_finite_box_for_supply(0, &def_params,
                                                 nullptr) == 0);

    /* S7 — sculpt water from the triangulated mesh (trunk T3,
     * model of planFor: surface test + level + finite-box). */
    const float box_scale[3] = {2.0f, 4.0f, 1.0f};
    const float box_pos[3] = {10.0f, 20.0f, 30.0f};
    int surface = 0;
    for (int i = 0; i < 12; i++) {
        if (tri_is_surface(&tris[i], box_scale)) surface++;
    }
    check("S7: 2 surface triangles (the top quad) of 12",
          surface == 2);
    check("S7: surface triangles are ids 0 and 1 (the top quad)",
          tri_is_surface(&tris[0], box_scale) &&
              tri_is_surface(&tris[1], box_scale));
    check("S7: water level is the box top, 30.5 (trunk T3)",
          nearf(tri_water_level(tris, 12, box_scale, box_pos), 30.5f,
                1e-4f));
    check("S7: footprint indexCount is topTriangles * 3 = 6 (trunk T3)",
          surface * 3 == 6);
    check("S7: sculpt is never a finite box (trunk T3/T4)",
          lp_water_prim_is_finite_box_for_supply(1, &def_params,
                                                 ident) == 0);

    /* S8 — no-surface sculpt is still NotWater (trunk T5). */
    LpMeshFace quad;
    quad.face_index = 0;
    quad.vertex_count = 4;
    quad.positions = kQuadPos;
    quad.normals = kQuadNor;
    quad.uvs = kQuadUv;
    quad.index_count = 6;
    quad.indices = kQuadIdx;
    LpPrimTriangle qtri[2];
    int nq = -1;
    check("S8: vertical quad triangulates to 2",
          lp_prim_mesh_triangulate_face(&quad, 0, qtri, 2, &nq) == LP_OK &&
              nq == 2);
    int qsurf = 0;
    for (int i = 0; i < 2; i++) {
        if (tri_is_surface(&qtri[i], box_scale)) qsurf++;
    }
    check("S8: 0 surface triangles -> NotWater (trunk T5)", qsurf == 0);

    /* S9 — sculpt displacer cut from the triangulated mesh
     * (trunk T6): bounds of the triangulated box feed the
     * existing pure displacer-cut verb. */
    float tb[6];
    check("S9: triangulated box bounds for the cut",
          lp_prim_mesh_bounds(tris, 12, tb) == LP_OK);
    LpDisplacerCut cut;
    check("S9: cut from triangulated bounds returns LP_OK",
          lp_displacer_cut_from_bounds(tb, box_scale, box_pos, ident,
                                       LP_WATER_PRIM_CUT_PRIMS, 2.0f,
                                       &cut) == LP_OK);
    check("S9: cut rect is (9,18,11,22) (trunk T6)",
          nearf(cut.rect[0], 9.0f, 1e-4f) &&
              nearf(cut.rect[1], 18.0f, 1e-4f) &&
              nearf(cut.rect[2], 11.0f, 1e-4f) &&
              nearf(cut.rect[3], 22.0f, 1e-4f));
    check("S9: cut z is (29.5,30.5) (trunk T6)",
          nearf(cut.z_min, 29.5f, 1e-4f) &&
              nearf(cut.z_max, 30.5f, 1e-4f));
    check("S9: cut kind is PRIMS, wake is 2 (trunk T6)",
          cut.cut == LP_WATER_PRIM_CUT_PRIMS &&
              nearf(cut.wake_strength, 2.0f, 1e-4f));

    /* S10 — session verb fails honestly. */
    const LpWaterPrimMesh* mesh_out = nullptr;
    check("S10: supply_mesh fails honestly as LP_NOT_LINKED",
          lp_water_prim_supply_mesh(
              "22222222-3333-4444-5555-666666666666", 5, 10.0f,
              &mesh_out) == LP_NOT_LINKED);
    check("S10: supply_mesh leaves out untouched (still NULL)",
          mesh_out == nullptr);
    check("S10: supply_mesh with NULL asset is still LP_NOT_LINKED",
          lp_water_prim_supply_mesh(nullptr, 1, 10.0f, &mesh_out) ==
              LP_NOT_LINKED);

    std::printf("mesh_sculpt_supply harness: %d failure(s)\n", failures);
    return failures == 0 ? 0 : 1;
}
