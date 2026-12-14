/* Mirror cycle 551 harness: PR #545 sculpt seam/invert
 * + linear prim taper/shear. Behavioural, no sockets. */
#include "linkpoint_linux/SculptPrimGeometry.h"
#include "linkpoint_base.h"
#include <cmath>
#include <cstdio>
#include <cstring>
#include <functional>
#include <string>
#include <vector>
using namespace linkpoint::sculptprim;
static int fails = 0;
static void ck(const char* n, bool ok) {
  printf("[%s] %s\n", ok ? "ok" : "FAIL", n);
  if (!ok) fails++;
}
static bool near(double a, double b, double e = 1e-4) {
  return std::fabs(a - b) <= e;
}
static const double kPi = 3.14159265358979323846;
using Sample = std::function<void(int, int, float&, float&, float&)>;
static std::vector<std::uint8_t> encode(int w, int h, Sample fn) {
  std::vector<std::uint8_t> d((std::size_t)w * h * 3);
  for (int imageRow = 0; imageRow < h; imageRow++) {
    int row = h - 1 - imageRow;
    for (int col = 0; col < w; col++) {
      float x, y, z;
      fn(col, row, x, y, z);
      std::size_t o = ((std::size_t)imageRow * w + col) * 3;
      float v[3] = {x, y, z};
      for (int k = 0; k < 3; k++) {
        float c = std::clamp(v[k] + 0.5f, 0.f, 1.f);
        d[o + k] = (std::uint8_t)std::lround(c * 255.f);
      }
    }
  }
  return d;
}
static std::vector<std::uint8_t> sphereMap(int n, bool dup) {
  return encode(n, n, [&](int col, int row, float& x, float& y,
                          float& z) {
    double v = (double)row / (n - 1);
    double u = dup ? (double)col / (n - 1) : (double)col / n;
    double phi = v * kPi, th = u * 2 * kPi;
    x = (float)(0.5 * std::sin(phi) * std::cos(th));
    y = (float)(0.5 * std::sin(phi) * std::sin(th));
    z = (float)(-0.5 * std::cos(phi));
  });
}
static std::vector<std::uint8_t> cylinderMap(int n, bool dup) {
  return encode(n, n, [&](int col, int row, float& x, float& y,
                          float& z) {
    double v = (double)row / (n - 1);
    double u = dup ? (double)col / (n - 1) : (double)col / n;
    double th = u * 2 * kPi;
    x = (float)(0.5 * std::cos(th));
    y = (float)(0.5 * std::sin(th));
    z = (float)(v - 0.5);
  });
}
static std::vector<std::uint8_t> torusMap(int n, bool dx, bool dy) {
  return encode(n, n, [&](int col, int row, float& x, float& y,
                          float& z) {
    double u = dx ? (double)col / (n - 1) : (double)col / n;
    double v = dy ? (double)row / (n - 1) : (double)row / n;
    double th = u * 2 * kPi, phi = v * 2 * kPi;
    double ring = 0.34 + 0.14 * std::cos(phi);
    x = (float)(ring * std::cos(th));
    y = (float)(ring * std::sin(th));
    z = (float)(0.14 * std::sin(phi));
  });
}
static Mesh build(const std::vector<std::uint8_t>& d, int n,
                  int type) {
  return buildSculpt(d.data(), d.size(), n, n, 3, type);
}
static bool monoUvs(const Mesh& m, double maxU, double maxV) {
  for (std::size_t i = 0; i + 2 < m.indices.size(); i += 3) {
    double us[3], vs[3];
    for (int k = 0; k < 3; k++) {
      us[k] = m.uvs[m.indices[i + k] * 2];
      vs[k] = m.uvs[m.indices[i + k] * 2 + 1];
    }
    double uSpan = std::max({us[0], us[1], us[2]}) -
                   std::min({us[0], us[1], us[2]});
    double vSpan = std::max({vs[0], vs[1], vs[2]}) -
                   std::min({vs[0], vs[1], vs[2]});
    if (uSpan > maxU || vSpan > maxV) return false;
  }
  return !m.indices.empty();
}
static bool finiteMesh(const Mesh& m) {
  for (float v : m.positions) if (!std::isfinite(v)) return false;
  for (float v : m.normals) if (!std::isfinite(v)) return false;
  for (int i : m.indices)
    if (i < 0 || (std::size_t)i >= m.vertexCount()) return false;
  return true;
}
int main() {
  ck("pr shape", kPrNumber == 545 && kPrFiles == 4 &&
                     kPrAdd == 585 && kPrDel == 111);
  ck("merge sha", std::strcmp(kMergeSha,
      "dbd057fcc2b5b342a0f377f776f83a4a4afe0e45") == 0);
  ck("head sha", std::strcmp(kHeadSha,
      "5ff05d987112bc016d86a474d7ed2608d3ad3b1b") == 0);
  ck("base sha", std::strcmp(kBaseSha,
      "417eaa31645f771b52fe28d6589319345179d56d") == 0);
  ck("defects 8 grid 32", kDefectCount == 8 && kGridCap == 32);
  ck("epsilons", near(kAndroidSeamEpsilon, 0.02) &&
                     near(kSeamEpsilon, 0.004));
  ck("type flags", kSculptSphere == 1 && kSculptTorus == 2 &&
                       kSculptPlane == 3 && kSculptCylinder == 4 &&
                       kFlagInvert == 0x40 && kFlagMirror == 0x80);

  /* Sphere open / pre-duplicated (Android vectors). */
  Mesh open = build(sphereMap(16, false), 16, 1);
  ck("sphere open ok", open.ok && open.outCols == 17 &&
                            open.outRows == 16);
  ck("sphere open verts", open.vertexCount() == 17u * 16u);
  ck("sphere open indices", open.indices.size() == 16u * 15u * 6u);
  ck("sphere open mono uv",
     monoUvs(open, 1.0 / 16 + 1e-4, 1.0 / 15 + 1e-4));
  bool poleUniform = true, poleOut = true;
  for (int row : {0, 15}) {
    int first = row * 17;
    for (int x = 0; x < 17; x++)
      for (int k = 0; k < 3; k++)
        if (!near(open.normals[first * 3 + k],
                  open.normals[(first + x) * 3 + k]))
          poleUniform = false;
    float nz = open.normals[first * 3 + 2];
    if (nz * (row == 0 ? -1.f : 1.f) <= 0.9f) poleOut = false;
  }
  ck("sphere pole normals uniform", poleUniform);
  ck("sphere pole normals outward", poleOut);
  ck("sphere finite", finiteMesh(open));
  Mesh closed = build(sphereMap(16, true), 16, 1);
  ck("sphere closed verts", closed.vertexCount() == 16u * 16u &&
                                closed.indices.size() ==
                                    15u * 15u * 6u);
  ck("sphere closed mono uv",
     monoUvs(closed, 1.0 / 15 + 1e-4, 1.0 / 15 + 1e-4));

  /* Cylinder / plane. */
  Mesh cyl = build(cylinderMap(16, false), 16, 4);
  ck("cylinder open verts", cyl.vertexCount() == 17u * 16u);
  ck("cylinder mono uv",
     monoUvs(cyl, 1.0 / 16 + 1e-4, 1.0 / 15 + 1e-4));
  bool seamEq = true;
  for (int y = 0; y < 16; y++) {
    int l = y * 17, r = l + 16;
    if (!near(cyl.uvs[l * 2], 0, 1e-6) ||
        !near(cyl.uvs[r * 2], 1, 1e-6))
      seamEq = false;
    for (int k = 0; k < 3; k++) {
      if (!near(cyl.positions[l * 3 + k],
                cyl.positions[r * 3 + k], 1e-6))
        seamEq = false;
      if (!near(cyl.normals[l * 3 + k], cyl.normals[r * 3 + k]))
        seamEq = false;
    }
  }
  ck("cylinder seam pos/uv/normal equal", seamEq);
  ck("cylinder closed verts",
     build(cylinderMap(16, true), 16, 4).vertexCount() ==
         16u * 16u);
  auto planeData = encode(16, 16, [](int c, int r, float& x,
                                     float& y, float& z) {
    x = c / 15.f - 0.5f; y = r / 15.f - 0.5f; z = 0.f;
  });
  Mesh plane = build(planeData, 16, 3);
  ck("plane no wrap", plane.vertexCount() == 16u * 16u &&
                          plane.indices.size() == 15u * 15u * 6u);
  ck("plane mono uv",
     monoUvs(plane, 1.0 / 15 + 1e-4, 1.0 / 15 + 1e-4));

  /* Torus both seams. */
  Mesh tor = build(torusMap(16, false, false), 16, 2);
  ck("torus open verts", tor.vertexCount() == 17u * 17u &&
                             tor.indices.size() == 16u * 16u * 6u);
  ck("torus mono uv",
     monoUvs(tor, 1.0 / 16 + 1e-4, 1.0 / 16 + 1e-4));
  bool torEq = true, ringDistinct = true;
  for (int x = 0; x < 17; x++) {
    int bot = x, top = 16 * 17 + x, prev = 15 * 17 + x;
    for (int k = 0; k < 3; k++) {
      if (!near(tor.positions[bot * 3 + k],
                tor.positions[top * 3 + k], 1e-6))
        torEq = false;
      if (!near(tor.normals[bot * 3 + k],
                tor.normals[top * 3 + k]))
        torEq = false;
    }
    double dot = 0;
    for (int k = 0; k < 3; k++)
      dot += (double)tor.normals[bot * 3 + k] *
             tor.normals[prev * 3 + k];
    if (dot >= 0.99) ringDistinct = false;
  }
  ck("torus seam rows equal", torEq);
  ck("torus adjacent ring distinct", ringDistinct);
  ck("torus closed verts",
     build(torusMap(16, true, true), 16, 2).vertexCount() ==
         16u * 16u);

  /* Mirror / invert four combos. */
  auto asym = encode(16, 16, [](int c, int r, float& x, float& y,
                                float& z) {
    double u = c / 16.0, th = u * 2 * kPi;
    double rad = 0.35 + 0.1 * std::cos(th);
    x = (float)(rad * std::cos(th));
    y = (float)(rad * std::sin(th));
    z = r / 15.f - 0.5f;
  });
  Mesh norm = build(asym, 16, 4);
  Mesh inv = build(asym, 16, 4 | 0x40);
  Mesh mir = build(asym, 16, 4 | 0x80);
  Mesh mirInv = build(asym, 16, 4 | 0x80 | 0x40);
  ck("flag verts equal",
     norm.vertexCount() == inv.vertexCount() &&
         norm.vertexCount() == mir.vertexCount() &&
         norm.vertexCount() == mirInv.vertexCount());
  bool invEq = true, mirEq = true, mirInvEq = true;
  for (std::size_t i = 0; i < norm.vertexCount(); i++) {
    for (int k = 0; k < 2; k++)
      if (!near(norm.uvs[i * 2 + k], inv.uvs[i * 2 + k], 1e-6) ||
          !near(norm.uvs[i * 2 + k], mir.uvs[i * 2 + k], 1e-6))
        invEq = false;
    for (int k = 0; k < 3; k++) {
      if (!near(norm.positions[i * 3 + k],
                inv.positions[i * 3 + k], 1e-6))
        invEq = false;
      if (!near(norm.normals[i * 3 + k],
                -inv.normals[i * 3 + k]))
        invEq = false;
      if (!near(mir.positions[i * 3 + k],
                mirInv.positions[i * 3 + k], 1e-6))
        mirInvEq = false;
      if (!near(mir.normals[i * 3 + k],
                -mirInv.normals[i * 3 + k]))
        mirInvEq = false;
    }
    if (!near(norm.positions[i * 3], -mir.positions[i * 3], 1e-6) ||
        !near(norm.positions[i * 3 + 1],
              mir.positions[i * 3 + 1], 1e-6) ||
        !near(norm.positions[i * 3 + 2],
              mir.positions[i * 3 + 2], 1e-6))
      mirEq = false;
  }
  ck("invert pos/uv same normals negated", invEq);
  ck("mirror negates x only uv forward", mirEq);
  ck("mirror+invert pos same normals negated", mirInvEq);
  auto radial = [](const Mesh& m) {
    double sum = 0;
    for (std::size_t i = 0; i < m.vertexCount(); i++) {
      double x = m.positions[i * 3], y = m.positions[i * 3 + 1];
      double r = std::sqrt(x * x + y * y);
      sum += (x * m.normals[i * 3] + y * m.normals[i * 3 + 1]) / r;
    }
    return sum / (double)m.vertexCount();
  };
  ck("radial normal outward", radial(norm) > 0.8);
  ck("radial invert inward", radial(inv) < -0.8);
  ck("radial mirror outward", radial(mir) > 0.8);
  ck("radial mirror+invert inward", radial(mirInv) < -0.8);
  ck("winding normal first tri",
     norm.indices[0] == 0 && norm.indices[1] == 1 &&
         norm.indices[2] == norm.outCols);
  ck("winding invert first tri",
     inv.indices[0] == 0 && inv.indices[1] == inv.outCols &&
         inv.indices[2] == 1);

  /* Hardening defects 1,2,4,8. */
  ck("reject zero width",
     !buildSculpt(asym.data(), asym.size(), 0, 16, 3, 4).ok);
  ck("reject components 0",
     !buildSculpt(asym.data(), asym.size(), 16, 16, 0, 4).ok);
  ck("reject components 2",
     !buildSculpt(asym.data(), asym.size(), 16, 16, 2, 4).ok);
  ck("reject short data",
     !buildSculpt(asym.data(), 10, 16, 16, 3, 4).ok);
  ck("reject type 0", !build(asym, 16, 0).ok);
  ck("reject type 5", !build(asym, 16, 5).ok);
  ck("reject null data",
     !buildSculpt(nullptr, 0, 16, 16, 3, 4).ok);
  auto big = sphereMap(64, false);
  Mesh bigMesh = buildSculpt(big.data(), big.size(), 64, 64, 3, 1);
  ck("grid cap reported", bigMesh.ok && bigMesh.sampledCols == 32 &&
                              bigMesh.sourceWidth == 64 &&
                              bigMesh.outCols == 33);
  /* Near-seam distinct vertices (0.01 apart, inside
   * Android 0.02) must still get a closing column. */
  auto nearSeam = encode(4, 4, [](int c, int r, float& x, float& y,
                                  float& z) {
    x = c == 3 ? -0.49f : -0.5f + c * 0.3f;
    y = r / 3.f - 0.5f; z = 0.f;
  });
  ck("near seam not pre-duplicated",
     build(nearSeam, 4, 4).outCols == 5);

  /* taperScale exact table. */
  ck("taperScale 0", near(taperScale(0, 0), 1) &&
                         near(taperScale(0, 1), 1));
  ck("taperScale +1", near(taperScale(1, 0), 1) &&
                          near(taperScale(1, 0.5f), 0.5) &&
                          near(taperScale(1, 1), 0));
  ck("taperScale -1", near(taperScale(-1, 0), 0) &&
                          near(taperScale(-1, 0.5f), 0.5) &&
                          near(taperScale(-1, 1), 1));
  ck("taperScale half", near(taperScale(0.5f, 1), 0.5) &&
                            near(taperScale(-0.5f, 0), 0.5));
  ck("taperScale clamps", near(taperScale(2, 1), 0) &&
                              near(taperScale(-2, 0), 0) &&
                              near(taperScale(1, 2), 0) &&
                              near(taperScale(1, -1), 1));

  /* Linear step: negative taper, collapse, top size. */
  LinearParams half;
  half.pathScaleX = 1.5f; half.pathScaleY = 1.25f;
  LinearStep bot = linearStep(half, 0), top = linearStep(half, 1);
  float out[3];
  placeLinear(bot, 0.5f, 0.5f, out);
  ck("neg taper bottom extents", near(out[0], 0.25, 1e-3) &&
                                     near(out[1], 0.375, 1e-3));
  placeLinear(top, 0.5f, 0.5f, out);
  ck("neg taper top extents", near(out[0], 0.5, 1e-3) &&
                                  near(out[1], 0.5, 1e-3));
  ck("neg taper z", near(bot.oz, -0.5) && near(top.oz, 0.5));
  LinearParams collapse;
  collapse.pathScaleX = 2.f; collapse.pathScaleY = 2.f;
  LinearStep cb = linearStep(collapse, 0);
  placeLinear(cb, 0.5f, -0.5f, out);
  ck("full neg taper collapses bottom",
     near(out[0], 0, 1e-3) && near(out[1], 0, 1e-3));
  ck("collapse top intact",
     near(linearStep(collapse, 1).sx, 1, 1e-3));
  LinearParams topSize;
  topSize.pathScaleX = 0.5f; topSize.pathScaleY = 0.5f;
  ck("pathScale 0.5 halves top",
     near(linearStep(topSize, 1).sx, 0.5, 1e-3) &&
         near(linearStep(topSize, 0).sx, 1, 1e-3));
  LinearParams tapered;
  tapered.taperX = 1.f; tapered.taperY = 1.f;
  ck("taper 1 collapses top",
     near(linearStep(tapered, 1).sx, 0, 1e-3) &&
         near(linearStep(tapered, 0).sx, 1, 1e-3));

  /* Centred shear. */
  LinearParams shear;
  shear.shearX = 0.5f;
  LinearStep sb = linearStep(shear, 0), st = linearStep(shear, 1);
  ck("shear centres", near(sb.ox, -0.25, 1e-3) &&
                          near(st.ox, 0.25, 1e-3) &&
                          near(linearStep(shear, 0.5f).ox, 0, 1e-3));
  placeLinear(sb, -0.5f, 0, out);
  double minX = out[0];
  placeLinear(st, 0.5f, 0, out);
  ck("shear bounds", near(minX, -0.75, 1e-3) &&
                         near(out[0], 0.75, 1e-3));
  LinearParams shearY;
  shearY.shearY = -0.5f;
  ck("shearY centres", near(linearStep(shearY, 0).oy, 0.25, 1e-3) &&
                           near(linearStep(shearY, 1).oy, -0.25, 1e-3));
  /* Hardening defect 6. */
  LinearParams wild;
  wild.pathScaleX = 3.f; wild.shearX = 2.f;
  ck("wild inputs clamped",
     near(linearStep(wild, 0).sx, 0, 1e-3) &&
         near(linearStep(wild, 1).ox, 0.25, 1e-3));
  LinearParams nanP;
  nanP.shearX = std::nan("");
  ck("non-finite rejected", !linearStep(nanP, 0).ok &&
                                !linearStep(shear, std::nan("")).ok);
  ck("planOk", planOk(true, true, true, true, true, true, true,
                      true, true, true) &&
                   !planOk(true, true, true, true, true, true, true,
                           true, true, false));

  /* ABI stub. */
  int64_t c0 = 0;
  ck("abi constant", lp_c551_sculptprim_constant(0, &c0) == LP_OK &&
                         c0 == 545);
  const char* s0 = nullptr;
  ck("abi string", lp_c551_sculptprim_string(0, &s0) == LP_OK &&
                       std::string(s0).find("SculptPrimGeometry") !=
                           std::string::npos);
  int32_t dec = 0;
  ck("abi decision seam",
     lp_c551_sculptprim_decision(0, &dec) == LP_OK && dec == 1);
  ck("abi decision taper",
     lp_c551_sculptprim_decision(1, &dec) == LP_OK && dec == 1);
  ck("abi decision shear",
     lp_c551_sculptprim_decision(2, &dec) == LP_OK && dec == 1);
  ck("abi decision reject",
     lp_c551_sculptprim_decision(3, &dec) == LP_OK && dec == 1);
  int32_t plan = 0;
  ck("abi plan", lp_c551_sculptprim_plan(1, 1, 1, 1, 1, 1, 1, 1, 1,
                                         1, &plan) == LP_OK &&
                     plan == 1);
  ck("abi invalid", lp_c551_sculptprim_constant(99, &c0) != LP_OK &&
                        lp_c551_sculptprim_decision(99, &dec) != LP_OK);

  printf(fails ? "FAILURES %d\n" : "ALL OK\n", fails);
  return fails ? 1 : 0;
}
