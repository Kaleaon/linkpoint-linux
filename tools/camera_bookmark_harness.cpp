/* Mirror cycle 525 harness: camera-bookmark codec. */
#include "linkpoint_linux/CameraBookmark.h"
#include "linkpoint_base.h"
#include <cmath>
#include <cstdio>
#include <cstring>
#include <limits>
using namespace linkpoint::camerabookmark;
static int fails = 0;
static void ck(const char* n, bool ok) {
  printf("[%s] %s\n", ok ? "ok" : "FAIL", n);
  if (!ok) fails++;
}
static bool near(float a, float b) { return std::fabs(a - b) < 1e-5f; }
static Bookmark mk(const char* id, const char* name) {
  Bookmark b; b.id = id; b.name = name;
  b.yaw = 0.5f; b.pitch = 0.2f; b.distance = 7.5f;
  return b;
}
int main() {
  ck("pr 264", kPr == 264);
  ck("merge short", std::strcmp(kMergeShaShort, "8fe5468b") == 0);
  ck("cap 50", kMaxSavedBookmarks == 50);
  ck("name/id 64", kMaxNameLength == 64 && kMaxIdLength == 64);
  ck("distance range", near(kMinDistance, 1.2f) && near(kMaxDistance, 64));
  ck("fov range/default", near(kMinFovDegrees, 10) &&
     near(kMaxFovDegrees, 150) && near(kDefaultFovDegrees, 60));
  ck("roll range", near(kMinRollDegrees, -180) && near(kMaxRollDegrees, 180));
  ck("pitch/coords", near(kMaxPitch, 1.42f) && near(kMaxCoord, 4096));
  ck("keys", std::strcmp(kV1Key, "camera_bookmarks_v1") == 0 &&
     std::strcmp(kLegacyKey, "phototools_camera_bookmarks_json") == 0);
  ck("wire names", std::strcmp(wireName(Mode::Orbit), "ORBIT") == 0 &&
     std::strcmp(wireName(Mode::Mouselook), "MOUSELOOK") == 0 &&
     std::strcmp(wireName(Mode::Focus), "FOCUS") == 0 &&
     std::strcmp(wireName(Mode::FreePan), "FREE_PAN") == 0);
  ck("mode parse unknown orbit", modeFromWire("BOGUS") == Mode::Orbit &&
     modeFromWire("") == Mode::Orbit &&
     modeFromWire("FREE_PAN") == Mode::FreePan);
  ck("labels", std::strcmp(label(Mode::Orbit), "Follow") == 0 &&
     std::strcmp(label(Mode::Focus), "Free Orbit") == 0 &&
     std::strcmp(label(Mode::FreePan), "Camera Pan") == 0 &&
     std::strcmp(label(Mode::Mouselook), "Mouselook") == 0);
  ck("clamp fov", near(clampFovDegrees(5), 10) &&
     near(clampFovDegrees(200), 150) && near(clampFovDegrees(60), 60));
  ck("clamp fov nonfinite", near(clampFovDegrees(
     std::numeric_limits<float>::quiet_NaN()), 60));
  ck("clamp roll", near(clampRollDegrees(-999), -180) &&
     near(clampRollDegrees(999), 180) &&
     near(clampRollDegrees(std::numeric_limits<float>::infinity()), 0));
  const float pi = 3.14159265358979323846f;
  ck("wrap identity", near(wrapAngle(0.5f), 0.5f) && near(wrapAngle(pi), pi));
  ck("wrap over", near(wrapAngle(pi + 0.5f), -pi + 0.5f));
  ck("wrap under", near(wrapAngle(-pi - 0.5f), pi - 0.5f));
  ck("wrap nonfinite", near(wrapAngle(
     std::numeric_limits<float>::quiet_NaN()), 0));

  /* sanitize */
  {
    auto out = sanitize({mk("a", "  Alpha  "), mk("b", "   "),
                         mk("c", "Beta")});
    ck("blank dropped trim", out.size() == 2 && out[0].name == "Alpha");
  }
  {
    std::vector<Bookmark> many;
    many.push_back(mk("blank", " "));
    for (int i = 0; i < 55; ++i)
      many.push_back(mk(("id" + std::to_string(i)).c_str(),
                        ("N" + std::to_string(i)).c_str()));
    auto out = sanitize(many);
    ck("filter then cap 50", out.size() == 50 && out[0].name == "N0");
  }
  {
    Bookmark b = mk("", "Same");
    Bookmark c = mk("", "Same");
    Bookmark d = mk("Same", "Other");
    auto out = sanitize({b, c, d});
    ck("missing id name + dedupe", out.size() == 3 &&
       out[0].id == "Same" && out[1].id == "Same-2" &&
       out[2].id == "Same-3");
  }
  {
    Bookmark b = mk("x", std::string(80, 'n').c_str());
    b.id = std::string(80, 'i');
    auto out = sanitize({b});
    ck("name/id truncated 64", out[0].name.size() == 64 &&
       out[0].id.size() == 64);
  }
  {
    Bookmark b = mk("x", "X");
    b.yaw = pi + 1; b.pitch = 9; b.distance = 999;
    b.fovDegrees = 999; b.rollDegrees = -999;
    b.focusTarget = Vec3{99999, -99999, 1};
    b.freeOffset = Vec3{-99999, 2, 99999};
    auto o = sanitize({b})[0];
    ck("clamps all", near(o.yaw, -pi + 1) && near(o.pitch, 1.42f) &&
       near(o.distance, 64) && near(o.fovDegrees, 150) &&
       near(o.rollDegrees, -180));
    ck("vec clamps", o.focusTarget && near(o.focusTarget->x, 4096) &&
       near(o.focusTarget->y, -4096) && near(o.freeOffset.x, -4096) &&
       near(o.freeOffset.z, 4096));
  }
  {
    Bookmark b = mk("x", "X");
    b.distance = 0.1f; b.pitch = -9;
    auto o = sanitize({b})[0];
    ck("low clamps", near(o.distance, 1.2f) && near(o.pitch, -1.42f));
  }
  {
    Bookmark b = mk("x", "X");
    b.yaw = std::numeric_limits<float>::quiet_NaN();
    ck("nonfinite yaw skipped", sanitize({b}).empty());
    b = mk("x", "X");
    b.fovDegrees = std::numeric_limits<float>::infinity();
    b.rollDegrees = std::numeric_limits<float>::quiet_NaN();
    auto o = sanitize({b})[0];
    ck("nonfinite fov/roll fallback", near(o.fovDegrees, 60) &&
       near(o.rollDegrees, 0));
  }

  /* encode/decode round trip */
  {
    Bookmark b = mk("a1", "Alpha \"quoted\"");
    b.mode = Mode::Focus; b.fovDegrees = 45; b.rollDegrees = 12;
    b.focusTarget = Vec3{1, 2, 3}; b.freeOffset = Vec3{4, 5, 6};
    std::string enc = encode({b});
    auto dec = decode(enc);
    ck("roundtrip size", dec.size() == 1);
    ck("roundtrip fields", dec[0].id == "a1" &&
       dec[0].name == "Alpha \"quoted\"" && dec[0].mode == Mode::Focus &&
       near(dec[0].fovDegrees, 45) && near(dec[0].rollDegrees, 12));
    ck("roundtrip vecs", dec[0].focusTarget &&
       near(dec[0].focusTarget->z, 3) && near(dec[0].freeOffset.y, 5));
    ck("encode sorted keys", enc.find("\"distance\"") <
       enc.find("\"focusTarget\"") &&
       enc.find("\"id\"") < enc.find("\"mode\""));
  }
  {
    Bookmark b = mk("a", "A");
    std::string enc = encode({b});
    ck("focusTarget omitted absent",
       enc.find("focusTarget") == std::string::npos);
    ck("freeOffset always", enc.find("freeOffset") != std::string::npos);
  }
  ck("encode empty", encode({}) == "[]");
  {
    Bookmark b = mk("a", "A");
    b.fovDegrees = std::numeric_limits<float>::quiet_NaN();
    std::string enc = encode({b});
    ck("encode sanitizes nonfinite",
       enc.find("nan") == std::string::npos &&
       enc.find("NaN") == std::string::npos &&
       decode(enc).size() == 1);
  }

  /* decode forms */
  ck("decode blank", decode("").empty() && decode("  ").empty());
  ck("decode malformed", decode("not json").empty() &&
     decode("[{").empty() && decode("42").empty() &&
     decode("{}").empty());
  {
    auto d = decode("{\"items\":[{\"name\":\"W\",\"yaw\":0,"
                    "\"pitch\":0,\"distance\":5}]}");
    ck("wrapper items", d.size() == 1 && d[0].name == "W" &&
       d[0].id == "W");
  }
  {
    auto d = decode("[{\"name\":\"L\",\"yaw\":0,\"pitch\":0,"
                    "\"distance\":5,\"fov\":33}]");
    ck("legacy fov key", d.size() == 1 && near(d[0].fovDegrees, 33));
  }
  {
    auto d = decode("[{\"name\":\"L\",\"yaw\":0,\"pitch\":0,"
                    "\"distance\":5,\"fov\":33,\"fovDegrees\":44}]");
    ck("fovDegrees wins", near(d[0].fovDegrees, 44));
  }
  {
    auto d = decode("[{\"name\":\"L\",\"yaw\":0,\"pitch\":0,"
                    "\"distance\":5}]");
    ck("defaults fov/mode/roll/offset", near(d[0].fovDegrees, 60) &&
       d[0].mode == Mode::Orbit && near(d[0].rollDegrees, 0) &&
       !d[0].focusTarget && near(d[0].freeOffset.x, 0));
  }
  {
    auto d = decode("[{\"name\":\"Bad\"},"
                    "{\"name\":\"Good\",\"yaw\":0,\"pitch\":0,"
                    "\"distance\":5},42,\"x\"]");
    ck("malformed entries skipped", d.size() == 1 &&
       d[0].name == "Good");
  }
  {
    auto d = decode("[{\"name\":\"M\",\"yaw\":0,\"pitch\":0,"
                    "\"distance\":5,\"mode\":\"NOPE\"}]");
    ck("unknown mode orbit decode", d[0].mode == Mode::Orbit);
  }
  {
    auto d = decode("[{\"name\":\"M\",\"yaw\":1e999,\"pitch\":0,"
                    "\"distance\":5}]");
    ck("nonfinite number skipped", d.empty());
  }
  {
    std::string deep(40, '[');
    ck("bounded depth", decode(deep).empty());
    ck("bounded size", decode(std::string(kMaxPayloadBytes + 1, ' '))
       .empty());
  }
  {
    auto d = decode("[{\"id\":\"i\",\"name\":\"A\\nB\",\"yaw\":0,"
                    "\"pitch\":0,\"distance\":5}]");
    ck("escape decode", d.size() == 1 && d[0].name == "A\nB");
  }

  /* store precedence + save plan */
  {
    std::string v1 = encode({mk("v", "V1")});
    std::string legacy = encode({mk("l", "Legacy")});
    auto a = loadRaw(v1, legacy);
    ck("v1 first", a.size() == 1 && a[0].name == "V1");
    auto b = loadRaw(std::string("  "), legacy);
    ck("legacy fallback blank v1", b.size() == 1 &&
       b[0].name == "Legacy");
    auto c = loadRaw(std::nullopt, legacy);
    ck("legacy fallback absent v1", c.size() == 1);
    auto d = loadRaw(std::nullopt, std::nullopt);
    ck("both absent empty", d.empty());
    auto e = loadRaw(std::string("[]"), legacy);
    ck("v1 empty array wins", e.empty());
  }
  {
    auto plan = savePlan({mk("a", "A")});
    ck("save writes v1 clears legacy",
       plan.writeKey == kV1Key && plan.clearKey == kLegacyKey &&
       decode(plan.writeValue).size() == 1);
  }
  ck("count label", countLabel(3) == "3/50" && countLabel(0) == "0/50");
  {
    Bookmark b = mk("a", "A"); b.distance = 7.54f;
    b.fovDegrees = 60; b.rollDegrees = 0;
    std::string row = rowSummary(b);
    ck("row summary", row.find("Follow") == 0 &&
       row.find("7.5 m") != std::string::npos &&
       row.find("FOV 60") != std::string::npos);
  }
  ck("save current disabled honest", !kSaveCurrentEnabled &&
     std::strstr(kSaveCurrentHelp, "U-66") != nullptr);
  ck("panel strings", std::strcmp(kPanelTitle, "Camera Bookmarks") == 0 &&
     std::strcmp(kEmptyState, "No saved camera bookmarks yet.") == 0);
  ck("plan ok", planOk(true, true, true, true, true, true, true,
                       true, true, true));
  ck("plan rejects", !planOk(false, true, true, true, true, true,
                             true, true, true, true) &&
     !planOk(true, true, true, true, false, true, true, true,
             true, true));

  /* C ABI */
  {
    int64_t v = 0;
    ck("abi constant pr", lp_c525_camerabookmark_constant(0, &v) == LP_OK && v == 264);
    ck("abi constant cap", lp_c525_camerabookmark_constant(1, &v) == LP_OK && v == 50);
    ck("abi constant bad", lp_c525_camerabookmark_constant(99, &v) != LP_OK);
    ck("abi constant null", lp_c525_camerabookmark_constant(0, nullptr) != LP_OK);
    const char* s = nullptr;
    ck("abi string key", lp_c525_camerabookmark_string(3, &s) == LP_OK &&
       std::strcmp(s, "camera_bookmarks_v1") == 0);
    ck("abi string bad", lp_c525_camerabookmark_string(99, &s) != LP_OK);
    int32_t out = -1;
    /* decision: count in, sanitized count out (blank dropped) */
    ck("abi decision", lp_c525_camerabookmark_decision(3, 1, &out) == LP_OK && out == 2);
    ck("abi decision no blank", lp_c525_camerabookmark_decision(3, 0, &out) == LP_OK && out == 3);
    ck("abi decision cap", lp_c525_camerabookmark_decision(60, 0, &out) == LP_OK && out == 50);
    ck("abi decision bad", lp_c525_camerabookmark_decision(-1, 0, &out) != LP_OK);
    ck("abi plan", lp_c525_camerabookmark_plan(1,1,1,1,1,1,1,1,1,1,&out) == LP_OK && out == 1);
    ck("abi plan reject", lp_c525_camerabookmark_plan(0,1,1,1,1,1,1,1,1,1,&out) == LP_OK && out == 0);
  }
  printf("%s camera_bookmark_harness fails=%d\n",
         fails ? "FAIL" : "PASS", fails);
  return fails ? 1 : 0;
}
