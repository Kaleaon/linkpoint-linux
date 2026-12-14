/* Mirror cycle 554 harness: PR #546 lit-shader normal
 * ordering + exposure-independent emissive. Behavioural,
 * no sockets. Reads the real Linux .mat source. */
#include "linkpoint_linux/LitShaderContract.h"
#include "linkpoint_base.h"
#include <cmath>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <limits>
#include <sstream>
#include <string>
using namespace linkpoint::litshader;
static int fails = 0;
static void ck(const char* n, bool ok) {
  printf("[%s] %s\n", ok ? "ok" : "FAIL", n);
  if (!ok) fails++;
}
static bool near(double a, double b) { return std::fabs(a - b) < 1e-6; }
static std::string slurp(const char* p) {
  std::ifstream in(p);
  if (!in) return "";
  std::stringstream ss; ss << in.rdbuf(); return ss.str();
}
static std::string goodSource(const Spec& s) {
  std::string src = "void material(inout MaterialInputs material) {\n";
  src += " vec2 uv = getUV0();\n if ("; src += s.gate; src += ") {\n";
  src += "  material.normal = normalize(texture(";
  src += s.sampler; src += ", uv).rgb * 2.0 - 1.0); }\n";
  src += " prepareMaterial(material);\n vec3 emissive = vec3(0.0);\n ";
  src += s.glow;
  src += "\n material.emissive = vec4(emissive, 0.0);\n}\n";
  return src;
}
int main() {
  ck("pr 546", kPr == 546);
  ck("cycle 554", kCycle == 554);
  ck("six shaders", kShaderCount == 6);
  ck("one linux present", kLinuxPresentCount == 1);
  ck("gate threshold", near(kGateThreshold, 0.5));
  ck("emissive weight zero", kEmissiveExposureWeight == 0.0f);
  ck("old weight one", kOldEmissiveWeight == 1.0f);
  ck("bloom threshold", near(kBloomThreshold, 1.0));
  const char* files[6] = {"prim_lit.mat", "prim_lit_mask.mat",
    "prim_lit_blend.mat", "prim_lit_skinned.mat",
    "prim_lit_skinned_mask.mat", "prim_lit_skinned_blend.mat"};
  for (int i = 0; i < 6; i++) {
    ck("spec file order", std::strcmp(kSpecs[i].file, files[i]) == 0);
    ck("spec lookup", specByFile(files[i]) == &kSpecs[i]);
    ck("spec skinned half", kSpecs[i].skinned == (i >= 3));
    ck("spec glow alpha blend only",
       kSpecs[i].glowAlpha == (kSpecs[i].blend == Blend::Blended));
    ck("good source validates", validateSource(goodSource(kSpecs[i]),
                                               kSpecs[i]) == kOk);
  }
  ck("lookup null", specByFile(nullptr) == nullptr);
  ck("lookup unknown", specByFile("prim_unlit.mat") == nullptr);
  ck("static gate exact", std::strcmp(kSpecs[0].gate,
     "materialParams.uUseNormalMap > 0.5") == 0);
  ck("skinned gate exact", std::strcmp(kSpecs[3].gate,
     "materialParams.useNormalMap > 0.5") == 0);
  ck("static sampler exact", std::strcmp(kSpecs[0].sampler,
     "materialParams_uNormalMap") == 0);
  ck("skinned sampler exact", std::strcmp(kSpecs[3].sampler,
     "materialParams_normalMap") == 0);
  ck("linux present is skinned mask",
     kSpecs[4].linuxPresent && !kSpecs[0].linuxPresent);
  /* gate rule */
  ck("gate on above", normalMapOn(1.0f));
  ck("gate off at threshold", !normalMapOn(0.5f));
  ck("gate off below", !normalMapOn(0.0f));
  ck("gate nan off", !normalMapOn(
     std::numeric_limits<float>::quiet_NaN()));
  ck("gate inf off", !normalMapOn(
     std::numeric_limits<float>::infinity()));
  /* decode */
  auto d1 = decodeNormal({0.5f, 0.5f, 1.0f});
  ck("decode flat valid", d1.valid && near(d1.n.x, 0) &&
     near(d1.n.y, 0) && near(d1.n.z, 1));
  auto d2 = decodeNormal({1.0f, 0.5f, 0.5f});
  ck("decode x axis", d2.valid && near(d2.n.x, 1) && near(d2.n.z, 0));
  auto d3 = decodeNormal({0.5f, 0.5f, 0.5f});
  ck("decode degenerate fallback", !d3.valid && near(d3.n.z, 1));
  auto d4 = decodeNormal({std::numeric_limits<float>::quiet_NaN(),
                          0.5f, 1.0f});
  ck("decode nan fallback", !d4.valid && near(d4.n.z, 1));
  auto d5 = decodeNormal({1.0f, 1.0f, 1.0f});
  ck("decode normalized", d5.valid &&
     near(std::sqrt(d5.n.x*d5.n.x + d5.n.y*d5.n.y + d5.n.z*d5.n.z), 1));
  /* emissive compose */
  auto e1 = composeEmissive({0.2f, 0.4f, 0.6f}, false, {0,0,0},
                            {1, 1, 1}, 1.0f, 0.0f, false);
  ck("emissive factor only", near(e1.rgb.x, 0.2) && near(e1.rgb.z, 0.6) &&
     e1.weight == 0.0f && !e1.sanitized);
  auto e2 = composeEmissive({1, 1, 1}, true, {0.5f, 0.25f, 0.0f},
                            {0, 0, 0}, 1.0f, 0.0f, false);
  ck("emissive map multiply", near(e2.rgb.x, 0.5) &&
     near(e2.rgb.y, 0.25) && near(e2.rgb.z, 0));
  auto e3 = composeEmissive({0, 0, 0}, false, {0,0,0},
                            {0.5f, 0.5f, 0.5f}, 0.25f, 2.0f, false);
  ck("glow opaque ignores alpha", near(e3.rgb.x, 1.0));
  auto e4 = composeEmissive({0, 0, 0}, false, {0,0,0},
                            {0.5f, 0.5f, 0.5f}, 0.25f, 2.0f, true);
  ck("glow blend uses alpha", near(e4.rgb.x, 0.25));
  auto e5 = composeEmissive(
      {std::numeric_limits<float>::quiet_NaN(), 0, 0}, false, {0,0,0},
      {1, 1, 1}, 1.0f, 0.5f, false);
  ck("emissive nan sanitized", e5.sanitized && near(e5.rgb.x, 0.5));
  ck("emissive reaches bloom", e3.rgb.x >= kBloomThreshold);
  /* source gate defects */
  const Spec& s = kSpecs[4];
  std::string good = goodSource(s);
  ck("no material fn", validateSource("void x() {}", s) ==
     kNoMaterialFn);
  std::string late = good;
  /* move normal after prepare: rebuild manually */
  late = "void material(inout MaterialInputs material) {\n"
         " prepareMaterial(material);\n"
         " if (materialParams.useNormalMap > 0.5) {\n"
         "  material.normal = normalize(texture("
         "materialParams_normalMap, uv).rgb * 2.0 - 1.0); }\n"
         " emissive += c.rgb * materialParams.glowStrength;\n"
         " material.emissive = vec4(emissive, 0.0); }\n";
  ck("normal after prepare flagged",
     (validateSource(late, s) & kNormalAfterPrepare) != 0);
  std::string commentFake =
      "void material(inout MaterialInputs material) {\n"
      " // material.normal = vec3(0.0);\n"
      " // material.emissive = vec4(emissive, 0.0);\n"
      " prepareMaterial(material);\n"
      " emissive += c.rgb * materialParams.glowStrength;\n"
      " material.emissive = vec4(emissive, 1.0); }\n";
  uint32_t cf = validateSource(commentFake, s);
  ck("comment fake normal not counted", (cf & kNoNormalAssign) != 0);
  ck("comment fake emissive weight flagged",
     (cf & kEmissiveWeight) != 0);
  std::string dup = good + "";
  dup.insert(dup.find("prepareMaterial"),
             "material.normal = vec3(0.0, 0.0, 1.0);\n ");
  ck("duplicate normal flagged",
     (validateSource(dup, s) & kMultipleNormalAssign) != 0);
  std::string srgb = good;
  srgb.replace(srgb.find("texture(materialParams_normalMap"),
               std::strlen("texture(materialParams_normalMap"),
               "srgbToLinear(texture(materialParams_normalMap");
  ck("srgb normal flagged",
     (validateSource(srgb, s) & kNormalSrgb) != 0);
  std::string glowLate =
      "void material(inout MaterialInputs material) {\n"
      " if (materialParams.useNormalMap > 0.5) {\n"
      "  material.normal = normalize(texture("
      "materialParams_normalMap, uv).rgb * 2.0 - 1.0); }\n"
      " prepareMaterial(material);\n"
      " material.emissive = vec4(emissive, 0.0);\n"
      " emissive += c.rgb * materialParams.glowStrength; }\n";
  ck("glow after assign flagged",
     (validateSource(glowLate, s) & kGlowAfterAssign) != 0);
  std::string noGate = good;
  noGate.replace(noGate.find("if (materialParams.useNormalMap > 0.5)"),
                 std::strlen("if (materialParams.useNormalMap > 0.5)"),
                 "if (true)");
  ck("missing gate flagged",
     (validateSource(noGate, s) & kNoGate) != 0);
  /* real Linux source */
  std::string mat = slurp("materials/prim_lit_skinned_mask.mat");
  if (mat.empty()) mat = slurp("../materials/prim_lit_skinned_mask.mat");
  ck("linux mat readable", !mat.empty());
  ck("linux mat validates clean", validateSource(mat, s) == kOk);
  ck("linux mat no old weight",
     mat.find("vec4(emissive, 1.0)") == std::string::npos);
  ck("plan ok", planOk(true, true, true, true, true, true, true,
                        true, true, true));
  ck("plan rejects gap", !planOk(true, true, false, true, true,
                                 true, true, true, true, true));
  int64_t v = 0; const char* str = nullptr; int32_t d = 0;
  ck("abi constant", lp_c554_litshader_constant(0, &v) == LP_OK &&
     v == 546);
  ck("abi constant shaders",
     lp_c554_litshader_constant(2, &v) == LP_OK && v == 6);
  ck("abi constant rejects",
     lp_c554_litshader_constant(99, &v) != LP_OK);
  ck("abi string", lp_c554_litshader_string(1, &str) == LP_OK &&
     std::strcmp(str, "lit_shader_contract_harness") == 0);
  ck("abi decision order",
     lp_c554_litshader_decision(0, &d) == LP_OK && d == 1);
  ck("abi decision emissive",
     lp_c554_litshader_decision(1, &d) == LP_OK && d == 1);
  ck("abi decision gate",
     lp_c554_litshader_decision(2, &d) == LP_OK && d == 1);
  ck("abi decision decode",
     lp_c554_litshader_decision(3, &d) == LP_OK && d == 1);
  ck("abi plan", lp_c554_litshader_plan(1, 1, 1, 1, 1, 1, 1, 1,
                                        1, 1, &d) == LP_OK && d == 1);
  ck("abi plan rejects", lp_c554_litshader_plan(
       1, 1, 0, 1, 1, 1, 1, 1, 1, 1, &d) == LP_OK && d == 0);
  printf("%s lit_shader_contract: %d [FAIL]\n",
         fails ? "FAIL" : "PASS", fails);
  return fails ? 1 : 0;
}
