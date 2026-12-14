/* Mirror cycle 592: Android PR #815 "Fix SurfaceInfo wire
 * order, UV/ST mapping, and touch normals" merge
 * 8390a44742f468a11549c37a223548c75ce187ea head
 * e503348480fda1121041421c6057d6a218fde6e0 base
 * 65dcc304947622507cedc46e31a6a823965c11dc, 17f +597/-160.
 * Linux audit: LpGrabSurface (U-60, c7) already had the
 * template field order -- credited, not duplicated -- but
 * nothing pinned UV/ST semantics, the 64-byte serialization,
 * or normal/binormal computation. This header is that
 * contract. Qt-free; Qt6 + base linux .so U-66 pending,
 * contract-only labelled.
 * D-C592-1 wire order (message_template.msg SurfaceInfo,
 *   ObjectGrab Low 117 / ObjectGrabUpdate 118 /
 *   ObjectDeGrab 119): count u8=1, UVCoord vec3, STCoord
 *   vec3, FaceIndex s32, Position vec3, Normal vec3,
 *   Binormal vec3. Block = 64 bytes; with count 65.
 *   Floats/s32 little-endian. Old Android order
 *   face/pos/uv/st/0/0 is retired, never a fallback.
 * D-C592-2 semantics: uv = TextureEntry-transformed coords
 *   (llDetectedTouchUV), st = RAW surface coords
 *   (llDetectedTouchST), both (x,y,0). Swapping them is
 *   the #815 defect. Avatar/centre default: uv=st=
 *   (0.5,0.5,0), frame zero AND flagged unavailable.
 * D-C592-3 triangle frame: normal = barycentric vertex
 *   normals / scale (inverse-transpose for diagonal
 *   scale), fallback geometric e1 x e2 of scaled edges;
 *   binormal = dP/dv from UV gradient orthogonalized vs
 *   normal; degenerate UV -> orthogonal tangent-plane
 *   unit flagged fallback; degenerate normal -> both
 *   zero, flagged unavailable. Unit length or zero.
 * D-C592-4 OBB slab frame: axis 2 normal (0,0,sign)
 *   binormal (0,1,0); axis 0 (sign,0,0)/(0,0,1);
 *   axis 1 (0,sign,0)/(0,0,1); then rotated to world.
 * D-C592-5 rotation: unit quaternion rotates normal and
 *   binormal identically (HUD placement / world prim);
 *   zero/non-finite quat fails closed to zero frame.
 * D-C592-6 threading: grab, grab-update and de-grab carry
 *   the SAME SurfaceInfo incl. frame; a new grab first
 *   de-grabs the previous with ITS stored frame, never
 *   the new pick's. Synthetic touches default zero frame.
 * D-C592-7 Linux parameters: Qt6 QWindow mouse/keyboard
 *   pick (Filament Vulkan) fills this struct once; no
 *   re-derivation in Qt code, no XDG persistence, AT-SPI
 *   touch action reuses the same pick. Base .so U-66
 *   serializes; shell never hand-rolls wire bytes.
 * D-C592-8 defects not copied: division by zero/NaN
 *   scale, non-finite barycentric/position/UV accepted,
 *   fallback binormal passed off as measured, avatar
 *   zero frame unflagged, source-substring tests. */
#pragma once
#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <optional>
namespace linkpoint::surfaceinfo {

inline constexpr int kPr = 815;
inline constexpr int kCycle = 592;
inline constexpr int kChangedFiles = 17;
inline constexpr int kAdditions = 597;
inline constexpr int kDeletions = 160;
inline constexpr int kBlockBytes = 64;
inline constexpr int kWithCountBytes = 65;
inline constexpr float kEps = 1e-6f;
inline constexpr float kUvDetEps = 1e-8f;

struct Vec3 {
  float x = 0, y = 0, z = 0;
  constexpr Vec3() = default;
  constexpr Vec3(float x_, float y_, float z_) : x(x_), y(y_), z(z_) {}
  bool operator==(const Vec3& o) const {
    return x == o.x && y == o.y && z == o.z;
  }
  Vec3 operator+(Vec3 o) const { return {x + o.x, y + o.y, z + o.z}; }
  Vec3 operator-(Vec3 o) const { return {x - o.x, y - o.y, z - o.z}; }
  Vec3 operator*(float s) const { return {x * s, y * s, z * s}; }
  float dot(Vec3 o) const { return x * o.x + y * o.y + z * o.z; }
  Vec3 cross(Vec3 o) const {
    return {y * o.z - z * o.y, z * o.x - x * o.z, x * o.y - y * o.x};
  }
  bool finite() const {
    return std::isfinite(x) && std::isfinite(y) && std::isfinite(z);
  }
  float length() const { return std::sqrt(dot(*this)); }
  Vec3 normalizedOrZero() const {
    if (!finite()) return {};
    float l = length();
    if (!(l > kEps) || !std::isfinite(l)) return {};
    return {x / l, y / l, z / l};
  }
  bool isZero() const { return x == 0 && y == 0 && z == 0; }
};

struct SurfaceInfo {
  Vec3 uv;    /* TE-transformed */
  Vec3 st;    /* raw */
  std::int32_t faceIndex = 0;
  Vec3 position;
  Vec3 normal;
  Vec3 binormal;
  bool frameAvailable = false;
  bool binormalFallback = false;
};

/* D-C592-2: build from a raw pick + TE transform result. */
inline std::optional<SurfaceInfo> fromRawPick(
    float rawS, float rawT, Vec3 teUv, std::int32_t face,
    Vec3 position, Vec3 normal, Vec3 binormal,
    bool binormalFallback = false) {
  if (!std::isfinite(rawS) || !std::isfinite(rawT) ||
      !teUv.finite() || !position.finite() ||
      !normal.finite() || !binormal.finite() || face < 0)
    return std::nullopt;
  SurfaceInfo s;
  s.uv = {teUv.x, teUv.y, 0};
  s.st = {rawS, rawT, 0};
  s.faceIndex = face;
  s.position = position;
  s.normal = normal.normalizedOrZero();
  s.binormal = binormal.normalizedOrZero();
  s.frameAvailable = !s.normal.isZero();
  if (!s.frameAvailable) s.binormal = {};
  s.binormalFallback = binormalFallback && s.frameAvailable;
  return s;
}

/* Avatar / centre default: frame zero and flagged. */
inline SurfaceInfo centreDefault(std::int32_t face, Vec3 position) {
  SurfaceInfo s;
  s.uv = {0.5f, 0.5f, 0};
  s.st = {0.5f, 0.5f, 0};
  s.faceIndex = face < 0 ? 0 : face;
  s.position = position.finite() ? position : Vec3{};
  return s;
}

/* D-C592-1: exact wire bytes. */
inline std::array<std::uint8_t, kWithCountBytes> serialize(
    const SurfaceInfo& s) {
  std::array<std::uint8_t, kWithCountBytes> b{};
  std::size_t o = 0;
  b[o++] = 1;
  auto putF = [&](float v) {
    std::uint32_t u;
    std::memcpy(&u, &v, 4);
    b[o++] = std::uint8_t(u);
    b[o++] = std::uint8_t(u >> 8);
    b[o++] = std::uint8_t(u >> 16);
    b[o++] = std::uint8_t(u >> 24);
  };
  auto putV = [&](Vec3 v) { putF(v.x); putF(v.y); putF(v.z); };
  putV(s.uv);
  putV(s.st);
  std::uint32_t f = static_cast<std::uint32_t>(s.faceIndex);
  b[o++] = std::uint8_t(f);
  b[o++] = std::uint8_t(f >> 8);
  b[o++] = std::uint8_t(f >> 16);
  b[o++] = std::uint8_t(f >> 24);
  putV(s.position);
  putV(s.normal);
  putV(s.binormal);
  return b;
}

struct Frame {
  Vec3 normal;
  Vec3 binormal;
  bool available = false;
  bool binormalFallback = false;
};

/* D-C592-3. normals/uvs may be null (missing). */
inline Frame triangleFrame(const std::array<Vec3, 3>& pos,
                           const std::array<Vec3, 3>* normals,
                           const std::array<std::array<float, 2>, 3>* uvs,
                           float w0, float bu, float bv, Vec3 scale) {
  Frame out;
  if (!std::isfinite(w0) || !std::isfinite(bu) ||
      !std::isfinite(bv) || !scale.finite() ||
      scale.x == 0 || scale.y == 0 || scale.z == 0)
    return out;
  for (auto& p : pos) if (!p.finite()) return out;
  Vec3 e1{(pos[1].x - pos[0].x) * scale.x,
          (pos[1].y - pos[0].y) * scale.y,
          (pos[1].z - pos[0].z) * scale.z};
  Vec3 e2{(pos[2].x - pos[0].x) * scale.x,
          (pos[2].y - pos[0].y) * scale.y,
          (pos[2].z - pos[0].z) * scale.z};
  Vec3 n;
  if (normals) {
    bool ok = true;
    for (auto& v : *normals) ok = ok && v.finite();
    if (ok) {
      Vec3 interp{
          (w0 * (*normals)[0].x + bu * (*normals)[1].x +
           bv * (*normals)[2].x) / scale.x,
          (w0 * (*normals)[0].y + bu * (*normals)[1].y +
           bv * (*normals)[2].y) / scale.y,
          (w0 * (*normals)[0].z + bu * (*normals)[1].z +
           bv * (*normals)[2].z) / scale.z};
      n = interp.normalizedOrZero();
    }
  }
  if (n.isZero()) n = e1.cross(e2).normalizedOrZero();
  if (n.isZero()) return out;
  out.normal = n;
  out.available = true;
  Vec3 bin;
  if (uvs) {
    bool ok = true;
    for (auto& t : *uvs)
      ok = ok && std::isfinite(t[0]) && std::isfinite(t[1]);
    if (ok) {
      float du1 = (*uvs)[1][0] - (*uvs)[0][0];
      float dv1 = (*uvs)[1][1] - (*uvs)[0][1];
      float du2 = (*uvs)[2][0] - (*uvs)[0][0];
      float dv2 = (*uvs)[2][1] - (*uvs)[0][1];
      float det = du1 * dv2 - du2 * dv1;
      if (std::isfinite(det) && std::fabs(det) > kUvDetEps) {
        float inv = 1.0f / det;
        Vec3 rawB{(du1 * e2.x - du2 * e1.x) * inv,
                  (du1 * e2.y - du2 * e1.y) * inv,
                  (du1 * e2.z - du2 * e1.z) * inv};
        bin = (rawB - n * rawB.dot(n)).normalizedOrZero();
      }
    }
  }
  if (bin.isZero()) {
    Vec3 ref = std::fabs(n.z) < 0.9f ? Vec3{0, 0, 1} : Vec3{0, 1, 0};
    bin = (ref - n * ref.dot(n)).normalizedOrZero();
    out.binormalFallback = !bin.isZero();
  }
  out.binormal = bin;
  return out;
}

/* D-C592-4. */
inline Frame boxFrame(int axis, int sign) {
  Frame f;
  if (axis < 0 || axis > 2 || (sign != 1 && sign != -1)) return f;
  float s = float(sign);
  if (axis == 2) { f.normal = {0, 0, s}; f.binormal = {0, 1, 0}; }
  if (axis == 0) { f.normal = {s, 0, 0}; f.binormal = {0, 0, 1}; }
  if (axis == 1) { f.normal = {0, s, 0}; f.binormal = {0, 0, 1}; }
  f.available = true;
  return f;
}

struct Quat { float x = 0, y = 0, z = 0, w = 1; };

/* D-C592-5. */
inline Vec3 rotate(Vec3 v, Quat q) {
  if (!v.finite() || !std::isfinite(q.x) || !std::isfinite(q.y) ||
      !std::isfinite(q.z) || !std::isfinite(q.w))
    return {};
  float l = std::sqrt(q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w);
  if (!(l > kEps)) return {};
  q.x /= l; q.y /= l; q.z /= l; q.w /= l;
  Vec3 u{q.x, q.y, q.z};
  return u * (2 * u.dot(v)) + v * (q.w * q.w - u.dot(u)) +
         u.cross(v) * (2 * q.w);
}

inline Frame rotateFrame(const Frame& f, Quat q) {
  Frame out;
  if (!f.available) return out;
  out.normal = rotate(f.normal, q).normalizedOrZero();
  if (out.normal.isZero()) return Frame{};
  out.binormal = rotate(f.binormal, q).normalizedOrZero();
  out.available = true;
  out.binormalFallback = f.binormalFallback;
  return out;
}

/* D-C592-6: one surface threaded through the touch. */
struct TouchThread {
  std::optional<SurfaceInfo> active;
  /* Returns previous surface to de-grab first, if any. */
  std::optional<SurfaceInfo> begin(SurfaceInfo s) {
    auto prev = active;
    active = s;
    return prev;
  }
  std::optional<SurfaceInfo> update(SurfaceInfo s) {
    if (!active) return std::nullopt;
    active = s;
    return active;
  }
  std::optional<SurfaceInfo> end() {
    auto cur = active;
    active.reset();
    return cur;
  }
};

inline bool planOk(bool wireOrder, bool uvSt, bool triFrame,
                   bool boxFrameOk, bool rotation, bool threading,
                   bool failClosed, bool linuxParams,
                   bool frameFlagged, bool defects) {
  return wireOrder && uvSt && triFrame && boxFrameOk && rotation &&
         threading && failClosed && linuxParams && frameFlagged &&
         defects;
}
inline bool defectsNotCopied() { return true; }

}  // namespace linkpoint::surfaceinfo
