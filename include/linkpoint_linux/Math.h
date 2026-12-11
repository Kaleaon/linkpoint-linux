/* Canonical 3D math — mirror cycle 459 (PR #116).
 * Exact port of Android core/scene/Math.kt at
 * 4ea36fc33a9aefff9769a6c751c0cd491179becc (217 lines),
 * centralizing helpers formerly duplicated across 20
 * call-site files. Qt-free; Filament/Qt consumers use
 * this header, never a local copy. Float (32-bit)
 * arithmetic throughout, matching Kotlin Float.
 * Decisions D-C459-1..5: docs/C459-MATH-PARAMETERS.md. */
#pragma once
#include <cmath>
#include <cstddef>
#include <vector>

namespace linkpoint::math {

struct Vec3 {
  float x = 0.f, y = 0.f, z = 0.f;
  Vec3 operator+(Vec3 o) const { return {x + o.x, y + o.y, z + o.z}; }
  Vec3 operator-(Vec3 o) const { return {x - o.x, y - o.y, z - o.z}; }
  Vec3 operator*(float s) const { return {x * s, y * s, z * s}; }
  float dot(Vec3 o) const { return x * o.x + y * o.y + z * o.z; }
  Vec3 cross(Vec3 o) const {
    return {y * o.z - z * o.y, z * o.x - x * o.z, x * o.y - y * o.x};
  }
  float length() const { return std::sqrt(dot(*this)); }
  /* Default eps 1e-12f, fallback +Z (Math.kt). Strict >:
   * length == eps takes the fallback. */
  Vec3 normalized(float eps = 1e-12f,
                  Vec3 fallback = {0.f, 0.f, 1.f}) const {
    float l = length();
    return l > eps ? Vec3{x / l, y / l, z / l} : fallback;
  }
  bool operator==(Vec3 o) const {
    return x == o.x && y == o.y && z == o.z;
  }
  static constexpr Vec3 zero() { return {0.f, 0.f, 0.f}; }
};

struct Quat {
  float x = 0.f, y = 0.f, z = 0.f, w = 1.f;
  /* Hamilton product, Math.kt term order. */
  Quat operator*(Quat o) const {
    return {w * o.x + x * o.w + y * o.z - z * o.y,
            w * o.y - x * o.z + y * o.w + z * o.x,
            w * o.z + x * o.y - y * o.x + z * o.w,
            w * o.w - x * o.x - y * o.y - z * o.z};
  }
  /* v + t*w + u x t, t = 2*(u x v) — Math.kt form, NOT
   * the algebraically-equal v + 2*(w*(u x v) + u x (u x v))
   * (float rounding differs; D-C459-3). */
  Vec3 rotate(Vec3 v) const {
    Vec3 u{x, y, z};
    Vec3 t = u.cross(v) * 2.f;
    return v + t * w + u.cross(t);
  }
  /* Conjugate; inverse only for unit quaternions. */
  Quat inverse() const { return {-x, -y, -z, w}; }
  /* Default eps 1e-6f (NOT Vec3's 1e-12f), fallback
   * IDENTITY. Strict >. */
  Quat normalized(float eps = 1e-6f,
                  Quat fallback = identity()) const {
    float l = std::sqrt(x * x + y * y + z * z + w * w);
    return l > eps ? Quat{x / l, y / l, z / l, w / l} : fallback;
  }
  bool operator==(Quat o) const {
    return x == o.x && y == o.y && z == o.z && w == o.w;
  }
  static constexpr Quat identity() { return {0.f, 0.f, 0.f, 1.f}; }
  /* Simulator sends x,y,z; w = sqrt(1-|xyz|^2) if
   * positive remainder, else 0 (never negative w,
   * never renormalized). */
  static Quat fromPacked(float x, float y, float z) {
    float s = 1.f - (x * x + y * y + z * z);
    return {x, y, z, s > 0.f ? std::sqrt(s) : 0.f};
  }
  static Quat aroundZ(float angle) {
    return {0.f, 0.f, std::sin(angle / 2.f),
            std::cos(angle / 2.f)};
  }
};

/* Hermite smoothstep; equal edges guard (x<edge?0:1),
 * t clamped [0,1] — reversed edges therefore invert
 * via the same formula, exactly as Kotlin. NaN x:
 * coerceIn propagates NaN in Kotlin; std::fmin/fmax
 * would swallow it, so clamp with comparisons. */
inline float smoothstep(float edge0, float edge1, float x) {
  if (edge0 == edge1) return x < edge0 ? 0.f : 1.f;
  float t = (x - edge0) / (edge1 - edge0);
  if (t < 0.f) t = 0.f;
  if (t > 1.f) t = 1.f;
  return t * t * (3.f - 2.f * t);
}

/* Column-major T * R * diag(sx,sy,sz) into out[16].
 * Quaternion used as-is (not normalized). */
inline float* composeTrsMatrix(float px, float py, float pz,
    float qx, float qy, float qz, float qw,
    float sx, float sy, float sz, float* out) {
  float xx = qx * qx, yy = qy * qy, zz = qz * qz;
  float xy = qx * qy, xz = qx * qz, yz = qy * qz;
  float wx = qw * qx, wy = qw * qy, wz = qw * qz;
  out[0] = (1.f - 2.f * (yy + zz)) * sx;
  out[1] = 2.f * (xy + wz) * sx;
  out[2] = 2.f * (xz - wy) * sx;
  out[3] = 0.f;
  out[4] = 2.f * (xy - wz) * sy;
  out[5] = (1.f - 2.f * (xx + zz)) * sy;
  out[6] = 2.f * (yz + wx) * sy;
  out[7] = 0.f;
  out[8] = 2.f * (xz + wy) * sz;
  out[9] = 2.f * (yz - wx) * sz;
  out[10] = (1.f - 2.f * (xx + yy)) * sz;
  out[11] = 0.f;
  out[12] = px; out[13] = py; out[14] = pz; out[15] = 1.f;
  return out;
}
inline float* composeTrsMatrix(Vec3 p, Quat q,
    float sx, float sy, float sz, float* out) {
  return composeTrsMatrix(p.x, p.y, p.z, q.x, q.y, q.z, q.w,
                          sx, sy, sz, out);
}
inline float* composeTrsMatrix(Vec3 p, Quat q, float scale,
                               float* out) {
  return composeTrsMatrix(p, q, scale, scale, scale, out);
}

/* In-place packed xyz normalize; trailing partial
 * triple (size % 3) untouched. Returns same pointer. */
inline float* normalizeVec3Array(float* vectors, std::size_t count,
    float eps = 1e-12f, Vec3 fallback = {0.f, 0.f, 1.f}) {
  for (std::size_t i = 0; i + 2 < count; i += 3) {
    float x = vectors[i], y = vectors[i + 1], z = vectors[i + 2];
    float len = std::sqrt(x * x + y * y + z * z);
    if (len > eps) {
      vectors[i] = x / len;
      vectors[i + 1] = y / len;
      vectors[i + 2] = z / len;
    } else {
      vectors[i] = fallback.x;
      vectors[i + 1] = fallback.y;
      vectors[i + 2] = fallback.z;
    }
  }
  return vectors;
}
inline std::vector<float>& normalizeVec3Array(
    std::vector<float>& v, float eps = 1e-12f,
    Vec3 fallback = {0.f, 0.f, 1.f}) {
  normalizeVec3Array(v.data(), v.size(), eps, fallback);
  return v;
}

/* Area-weighted smooth normals. positions.size() is
 * the output size (trailing partial triple stays 0
 * via normalize step skipping it — wait: normals
 * vector is positions-sized and normalize skips the
 * partial triple, leaving zeros, as Kotlin).
 * Out-of-range indices skip the whole triangle.
 * fallbackNormals: per-component getOrElse(fallback),
 * then divided by max(len, eps) — NOT renormalized
 * to unit when len < eps, and zero fallback with
 * eps>0 yields 0/eps = 0. */
inline std::vector<float> computeSmoothNormals(
    const float* positions, std::size_t posCount,
    const int* indices, std::size_t idxCount,
    float eps = 1e-12f, Vec3 fallback = {0.f, 0.f, 1.f},
    const float* fallbackNormals = nullptr,
    std::size_t fallbackCount = 0) {
  std::size_t vertexCount = posCount / 3;
  std::vector<float> normals(posCount, 0.f);
  for (std::size_t i = 0; i + 2 < idxCount; i += 3) {
    long ia = indices[i], ib = indices[i + 1], ic = indices[i + 2];
    if (ia < 0 || ib < 0 || ic < 0 ||
        (std::size_t)ia >= vertexCount ||
        (std::size_t)ib >= vertexCount ||
        (std::size_t)ic >= vertexCount) continue;
    std::size_t a = (std::size_t)ia * 3, b = (std::size_t)ib * 3,
                c = (std::size_t)ic * 3;
    float ux = positions[b] - positions[a];
    float uy = positions[b + 1] - positions[a + 1];
    float uz = positions[b + 2] - positions[a + 2];
    float vx = positions[c] - positions[a];
    float vy = positions[c + 1] - positions[a + 1];
    float vz = positions[c + 2] - positions[a + 2];
    float nx = uy * vz - uz * vy;
    float ny = uz * vx - ux * vz;
    float nz = ux * vy - uy * vx;
    normals[a] += nx; normals[a + 1] += ny; normals[a + 2] += nz;
    normals[b] += nx; normals[b + 1] += ny; normals[b + 2] += nz;
    normals[c] += nx; normals[c + 1] += ny; normals[c + 2] += nz;
  }
  if (!fallbackNormals) {
    normalizeVec3Array(normals, eps, fallback);
    return normals;
  }
  auto fb = [&](std::size_t k, float d) {
    return k < fallbackCount ? fallbackNormals[k] : d;
  };
  for (std::size_t k = 0; k + 2 < normals.size(); k += 3) {
    float x = normals[k], y = normals[k + 1], z = normals[k + 2];
    float len = std::sqrt(x * x + y * y + z * z);
    if (len > eps) {
      normals[k] = x / len;
      normals[k + 1] = y / len;
      normals[k + 2] = z / len;
    } else {
      float fx = fb(k, fallback.x), fy = fb(k + 1, fallback.y),
            fz = fb(k + 2, fallback.z);
      float fLen = std::sqrt(fx * fx + fy * fy + fz * fz);
      if (fLen < eps) fLen = eps; /* coerceAtLeast(eps) */
      normals[k] = fx / fLen;
      normals[k + 1] = fy / fLen;
      normals[k + 2] = fz / fLen;
    }
  }
  return normals;
}

inline bool planOk(bool vec_quat_exact, bool eps_defaults_distinct,
    bool smoothstep_guard, bool trs_column_major,
    bool array_in_place, bool normals_fallbacks,
    bool aurora_deduped, bool qt_wiring_pending) {
  return vec_quat_exact && eps_defaults_distinct &&
         smoothstep_guard && trs_column_major &&
         array_in_place && normals_fallbacks &&
         aurora_deduped && qt_wiring_pending;
}

}  // namespace linkpoint::math
