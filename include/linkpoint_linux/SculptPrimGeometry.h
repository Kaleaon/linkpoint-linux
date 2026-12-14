/* SculptPrimGeometry.h -- mirror cycle 551 (Linux).
 * Target: Android PR #545 "Fix sculpt seams, invert
 * winding, and linear prim taper/shear math", merge
 * dbd057fcc2b5b342a0f377f776f83a4a4afe0e45, head
 * 5ff05d987112bc016d86a474d7ed2608d3ad3b1b, base
 * 417eaa31645f771b52fe28d6589319345179d56d, 4 files
 * +585/-111 (PrimVolume.kt +124/-42 blob 4bb6b1b1,
 * Sculpt.kt +107/-32 blob 07d8daba, PrimVolumeTest.kt
 * +136/-37 blob 0f9f5d99, SculptTest.kt +218/-0 blob
 * e01c8e0c), read exact via PAT gh.py pulls/545+files
 * and git blobs (GH_LIMIT=1000000, uppercase).
 * Identification: first-parent walk ac946d02..c37beb70
 * -- #548 (head) is CI-only, #545 is the newest
 * substantive app change. No prior Linux sculpt or
 * prim-volume contract (LookPrimitives credited,
 * distinct); camera-bookmark remains owed separately
 * and is not substituted by this slice.
 *
 * Android semantics (exact):
 * Sculpt.build(image, sculptType): baseType =
 * sculptType & 7 (1 sphere, 2 torus, 3 plane,
 * 4 cylinder), mirror = 0x80, invert = 0x40,
 * reverse = mirror xor invert. Grid capped at 32:
 * columns = clamp(w,2,32), rows = clamp(h,2,32),
 * nearest-sampled round(x*(w-1)/(columns-1)) with
 * rows flipped (image top-row-first, sculpt rows
 * bottom-up). Texel RGB -> xyz in -0.5..0.5
 * (byte/255 - 0.5), mirror negates X only, columns
 * always sampled forward. wrapsX = baseType != 3,
 * wrapsY = baseType == 2. A seam is pre-duplicated
 * when every first/last column (or row) vertex pair
 * is within SEAM_EPSILON 0.02; otherwise a duplicated
 * closing column/row copying column/row 0 is appended
 * (outCols/outRows +1). UVs span the expanded grid
 * monotonically 0..1 (u = x/(outCols-1),
 * v = y/(outRows-1)), no modulo wrap. Winding per
 * quad (a,b,c,d): normal (a,b,c)(b,d,c), reverse
 * (a,c,b)(b,c,d) -- invert turns the surface
 * inside-out without mirroring u; mirror alone also
 * reverses (X negation flips orientation), mirror+
 * invert restores normal winding. Smooth normals,
 * then seam pairs averaged only when coincident
 * (<= 0.02), X seam then Y seam; sphere poles: a
 * first/last row whose per-axis spread < 0.02 is
 * averaged whole, duplicated seam column included.
 * Android vectors (16x16 maps): open sphere/cylinder
 * 17x16 verts, pre-duplicated 16x16, plane 16x16,
 * open torus 17x17, closed torus 16x16; pole normals
 * uniform across the row, |nz| > 0.9 outward; torus
 * row0 == row16 positions+normals, adjacent ring
 * normal dot < 0.99; four mirror/invert combos keep
 * UVs, invert negates normals only, radial dot mean
 * > 0.8 outward / < -0.8 inverted.
 *
 * PrimVolume linear path (exact): taperScale(taper,t)
 * = taper >= 0 ? 1 - taper*t
 *              : (1+taper) - taper*t
 * (so taperScale(0,t)=1, taperScale(1,1)=0,
 * taperScale(-1,0)=0, taperScale(-1,1)=1). Linear
 * step at t: offset (shearX*(t-0.5), shearY*(t-0.5),
 * t-0.5) -- shear centred, not top-only -- and scale
 * taperScale(1-pathScaleX,t)*taperScale(taperX,t)
 * (likewise Y), so pathScale in (1,2] is negative
 * linear taper shrinking the BOTTOM (pathScale 1.5/
 * 1.25: bottom half-extents 0.25/0.375, top 0.5/0.5;
 * pathScale 2.0 collapses the bottom to a point,
 * finite normals; pathScale 0.5 halves the top).
 * shearX 0.5: bounds x -0.75..0.75, top centre +0.25,
 * bottom centre -0.25. Circular-path shear/taper
 * unchanged by the PR and out of this slice.
 *
 * Linux translation (Qt6 desktop parameters, never a
 * copy): geometry built on a worker thread from the
 * decoded sculpt image / prim params, handed to the
 * Filament Vulkan viewport of the owner window as
 * immutable buffers (positions/normals/uvs/indices);
 * mouse+keyboard resizable multi-window shell -- each
 * window uploads its own copy, no shared mutable
 * mesh; build failure is an AT-SPI-announced status
 * in the owner window, never a modal; no XDG
 * persistence (simulator-supplied geometry). Contract
 * only: Qt6 wiring, base linux .so and live grid
 * pending U-66. Shared geometry is a base commonMain
 * candidate (U-67 note only); base untouched.
 *
 * Defects in the origin NOT copied (8):
 *  1. No input validation: width/height 0 or
 *     components 0 indexes out of bounds / crashes
 *     (minOf(k, ch-1) with ch=0). Linux rejects
 *     non-positive dims, components < 3 and short
 *     data buffers, returning no mesh.
 *  2. Unknown baseType (0,5,6,7) silently wraps X
 *     like a sphere (wrapsX = type != 3). Linux
 *     rejects types outside 1..4.
 *  3. SEAM_EPSILON 0.02 in -0.5..0.5 space is ~5
 *     texel steps: distinct near-seam vertices are
 *     treated as pre-duplicated, the closing quad is
 *     omitted (a hole), and non-coincident normals
 *     are averaged. Linux uses 0.004 (~1 texel step)
 *     for seam detection, seam averaging and pole
 *     spread; exact pre-duplicated seams (the
 *     Android vectors) are unaffected.
 *  4. Components 1-2 silently reuse the last channel
 *     for missing axes (grey map -> diagonal sheet).
 *     Linux requires >= 3 components; alpha ignored.
 *  5. average() with opposing normals (sum < 1e-9)
 *     silently leaves the seam unaveraged. Linux
 *     falls back to the first non-degenerate normal
 *     in the group, so coincident vertices still
 *     share one normal.
 *  6. Linear inputs unclamped: pathScale > 2 or < 0,
 *     taper outside [-1,1] or t outside [0,1] give
 *     negative (flipped) scales; non-finite shear
 *     poisons every vertex. Linux clamps pathScale
 *     [0,2], taper [-1,1], t [0,1], shear [-0.5,0.5]
 *     and rejects non-finite inputs.
 *  7. Pole averaging triggers on any sphere-type row
 *     with spread < 0.02, pole or not. Linux keeps
 *     the rule but at the tighter epsilon (defect 3)
 *     and only for rows that also collapse toward a
 *     point in X and Y (spreadX and spreadY both
 *     under epsilon), not a flat disc row.
 *  8. GRID 32 nearest downsampling is silent: a
 *     256x256 sculpt loses detail and seam detection
 *     runs on the sampled grid, not the source.
 *     Linux keeps the 32 cap (perf contract) but
 *     reports sampled vs source dims in the result
 *     so the shell can label the reduction.
 */
#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <vector>

#include "linkpoint_linux/Math.h"

namespace linkpoint::sculptprim {

inline constexpr int kPrNumber = 545;
inline constexpr int kPrFiles = 4;
inline constexpr int kPrAdd = 585;
inline constexpr int kPrDel = 111;
inline constexpr int kDefectCount = 8;
inline constexpr const char* kMergeSha =
    "dbd057fcc2b5b342a0f377f776f83a4a4afe0e45";
inline constexpr const char* kHeadSha =
    "5ff05d987112bc016d86a474d7ed2608d3ad3b1b";
inline constexpr const char* kBaseSha =
    "417eaa31645f771b52fe28d6589319345179d56d";

inline constexpr int kGridCap = 32;
inline constexpr float kAndroidSeamEpsilon = 0.02f;
inline constexpr float kSeamEpsilon = 0.004f;
inline constexpr int kSculptSphere = 1;
inline constexpr int kSculptTorus = 2;
inline constexpr int kSculptPlane = 3;
inline constexpr int kSculptCylinder = 4;
inline constexpr int kFlagInvert = 0x40;
inline constexpr int kFlagMirror = 0x80;

struct Mesh {
  std::vector<float> positions;
  std::vector<float> normals;
  std::vector<float> uvs;
  std::vector<int> indices;
  int outCols = 0;
  int outRows = 0;
  int sampledCols = 0;
  int sampledRows = 0;
  int sourceWidth = 0;
  int sourceHeight = 0;
  bool ok = false;
  std::size_t vertexCount() const { return positions.size() / 3; }
};

inline bool sameVertex(const std::vector<float>& pos, int a, int b,
                       float eps = kSeamEpsilon) {
  float dx = pos[a * 3] - pos[b * 3];
  float dy = pos[a * 3 + 1] - pos[b * 3 + 1];
  float dz = pos[a * 3 + 2] - pos[b * 3 + 2];
  return std::sqrt(dx * dx + dy * dy + dz * dz) <= eps;
}

inline void averageNormals(std::vector<float>& normals,
                           const std::vector<int>& group) {
  float sum[3] = {0.f, 0.f, 0.f};
  for (int v : group)
    for (int k = 0; k < 3; k++) sum[k] += normals[v * 3 + k];
  float len = std::sqrt(sum[0] * sum[0] + sum[1] * sum[1] +
                        sum[2] * sum[2]);
  float out[3];
  if (len >= 1e-9f) {
    out[0] = sum[0] / len; out[1] = sum[1] / len;
    out[2] = sum[2] / len;
  } else {
    /* Defect 5: opposing normals -- share the first
     * non-degenerate normal instead of leaving a seam. */
    out[0] = 0.f; out[1] = 0.f; out[2] = 1.f;
    for (int v : group) {
      float x = normals[v * 3], y = normals[v * 3 + 1],
            z = normals[v * 3 + 2];
      float l = std::sqrt(x * x + y * y + z * z);
      if (l >= 1e-9f) {
        out[0] = x / l; out[1] = y / l; out[2] = z / l;
        break;
      }
    }
  }
  for (int v : group)
    for (int k = 0; k < 3; k++) normals[v * 3 + k] = out[k];
}

/* Sculpt map -> mesh. data is top-row-first, tightly
 * packed, components >= 3 (RGB[A]). Returns ok=false
 * with an empty mesh on invalid input (defects 1,2,4). */
inline Mesh buildSculpt(const std::uint8_t* data, std::size_t dataSize,
                        int width, int height, int components,
                        int sculptType) {
  Mesh mesh;
  mesh.sourceWidth = width;
  mesh.sourceHeight = height;
  int baseType = sculptType & 7;
  if (!data || width <= 0 || height <= 0 || components < 3)
    return mesh;
  if (baseType < 1 || baseType > 4) return mesh;
  std::size_t need = (std::size_t)width * (std::size_t)height *
                     (std::size_t)components;
  if (dataSize < need) return mesh;
  bool mirror = (sculptType & kFlagMirror) != 0;
  bool invert = (sculptType & kFlagInvert) != 0;
  bool reverse = mirror != invert;
  int columns = std::max(2, std::min(kGridCap, width));
  int rows = std::max(2, std::min(kGridCap, height));
  mesh.sampledCols = columns;
  mesh.sampledRows = rows;
  std::vector<float> sampled((std::size_t)columns * rows * 3);
  for (int y = 0; y < rows; y++) {
    int imageRow = height - 1 -
        (int)std::lround((double)y * (height - 1) / (rows - 1));
    for (int x = 0; x < columns; x++) {
      int col = (int)std::lround((double)x * (width - 1) /
                                 (columns - 1));
      std::size_t p = ((std::size_t)imageRow * width + col) *
                      (std::size_t)components;
      auto s = [&](int k) {
        return data[p + k] / 255.f - 0.5f;
      };
      std::size_t v = ((std::size_t)y * columns + x) * 3;
      sampled[v] = (mirror ? -1.f : 1.f) * s(0);
      sampled[v + 1] = s(1);
      sampled[v + 2] = s(2);
    }
  }
  bool wrapsX = baseType != kSculptPlane;
  bool wrapsY = baseType == kSculptTorus;
  bool seamX = wrapsX;
  if (wrapsX)
    for (int y = 0; y < rows; y++)
      if (!sameVertex(sampled, y * columns,
                      y * columns + columns - 1))
        seamX = false;
  bool seamY = wrapsY;
  if (wrapsY)
    for (int x = 0; x < columns; x++)
      if (!sameVertex(sampled, x, (rows - 1) * columns + x))
        seamY = false;
  int outCols = (wrapsX && !seamX) ? columns + 1 : columns;
  int outRows = (wrapsY && !seamY) ? rows + 1 : rows;
  mesh.outCols = outCols;
  mesh.outRows = outRows;
  mesh.positions.resize((std::size_t)outCols * outRows * 3);
  mesh.uvs.resize((std::size_t)outCols * outRows * 2);
  for (int y = 0; y < outRows; y++) {
    int srcY = (y == rows) ? 0 : y;
    for (int x = 0; x < outCols; x++) {
      int srcX = (x == columns) ? 0 : x;
      std::size_t src = ((std::size_t)srcY * columns + srcX) * 3;
      std::size_t dst = (std::size_t)y * outCols + x;
      mesh.positions[dst * 3] = sampled[src];
      mesh.positions[dst * 3 + 1] = sampled[src + 1];
      mesh.positions[dst * 3 + 2] = sampled[src + 2];
      mesh.uvs[dst * 2] = (float)x / (float)(outCols - 1);
      mesh.uvs[dst * 2 + 1] = (float)y / (float)(outRows - 1);
    }
  }
  mesh.indices.reserve((std::size_t)(outRows - 1) *
                       (outCols - 1) * 6);
  for (int y = 0; y < outRows - 1; y++) {
    for (int x = 0; x < outCols - 1; x++) {
      int a = y * outCols + x;
      int b = a + 1;
      int c = (y + 1) * outCols + x;
      int d = c + 1;
      if (reverse) {
        mesh.indices.insert(mesh.indices.end(),
                            {a, c, b, b, c, d});
      } else {
        mesh.indices.insert(mesh.indices.end(),
                            {a, b, c, b, d, c});
      }
    }
  }
  mesh.normals = math::computeSmoothNormals(
      mesh.positions.data(), mesh.positions.size(),
      mesh.indices.data(), mesh.indices.size());
  if (wrapsX) {
    for (int y = 0; y < outRows; y++) {
      int left = y * outCols;
      int right = left + outCols - 1;
      if (sameVertex(mesh.positions, left, right))
        averageNormals(mesh.normals, {left, right});
    }
  }
  if (wrapsY) {
    int lastRow = (outRows - 1) * outCols;
    for (int x = 0; x < outCols; x++) {
      if (sameVertex(mesh.positions, x, lastRow + x))
        averageNormals(mesh.normals, {x, lastRow + x});
    }
  }
  if (baseType == kSculptSphere) {
    for (int row : {0, outRows - 1}) {
      int first = row * outCols;
      float spread[3] = {0.f, 0.f, 0.f};
      for (int k = 0; k < 3; k++) {
        float lo = mesh.positions[first * 3 + k];
        float hi = lo;
        for (int x = 0; x < outCols; x++) {
          float v = mesh.positions[(first + x) * 3 + k];
          lo = std::min(lo, v);
          hi = std::max(hi, v);
        }
        spread[k] = hi - lo;
      }
      /* Defect 7: a pole collapses in X and Y, not
       * merely a flat row. */
      if (spread[0] < kSeamEpsilon &&
          spread[1] < kSeamEpsilon) {
        std::vector<int> group;
        for (int x = 0; x < outCols; x++) group.push_back(first + x);
        averageNormals(mesh.normals, group);
      }
    }
  }
  mesh.ok = true;
  return mesh;
}

/* ---- linear prim path (PR #545 half) ---- */

inline float taperScale(float taper, float t) {
  taper = std::clamp(taper, -1.f, 1.f);
  t = std::clamp(t, 0.f, 1.f);
  if (taper >= 0.f) return 1.f - taper * t;
  return (1.f + taper) - taper * t;
}

struct LinearParams {
  float pathScaleX = 1.f;
  float pathScaleY = 1.f;
  float taperX = 0.f;
  float taperY = 0.f;
  float shearX = 0.f;
  float shearY = 0.f;
};

struct LinearStep {
  float ox = 0.f, oy = 0.f, oz = 0.f;
  float sx = 1.f, sy = 1.f;
  float t = 0.f;
  bool ok = false;
};

/* One linear-path step. Non-finite input rejected
 * (ok=false); ranges clamped (defect 6). */
inline LinearStep linearStep(const LinearParams& p, float t) {
  LinearStep step;
  float vals[] = {p.pathScaleX, p.pathScaleY, p.taperX,
                  p.taperY, p.shearX, p.shearY, t};
  for (float v : vals)
    if (!std::isfinite(v)) return step;
  t = std::clamp(t, 0.f, 1.f);
  float psx = std::clamp(p.pathScaleX, 0.f, 2.f);
  float psy = std::clamp(p.pathScaleY, 0.f, 2.f);
  float shx = std::clamp(p.shearX, -0.5f, 0.5f);
  float shy = std::clamp(p.shearY, -0.5f, 0.5f);
  step.ox = shx * (t - 0.5f);
  step.oy = shy * (t - 0.5f);
  step.oz = t - 0.5f;
  step.sx = taperScale(1.f - psx, t) * taperScale(p.taperX, t);
  step.sy = taperScale(1.f - psy, t) * taperScale(p.taperY, t);
  step.t = t;
  step.ok = true;
  return step;
}

/* Place a unit cross-section point (+-0.5) at a step:
 * the box-corner vectors the Android tests assert. */
inline void placeLinear(const LinearStep& s, float x, float y,
                        float out[3]) {
  out[0] = s.ox + x * s.sx;
  out[1] = s.oy + y * s.sy;
  out[2] = s.oz;
}

inline bool planOk(bool a, bool b, bool c, bool d, bool e,
                   bool f, bool g, bool h, bool i, bool j) {
  return a && b && c && d && e && f && g && h && i && j;
}

}  // namespace linkpoint::sculptprim
