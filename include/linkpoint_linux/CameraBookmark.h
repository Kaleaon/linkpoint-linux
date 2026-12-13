/* Mirror cycle 525: camera-bookmark codec,
 * long-standing Linux catch-up. Spec: macOS
 * cycle 494 (MIRROR-CYCLE-494.md +
 * MacCameraBookmark494.swift) mirroring
 * Android PR #264 merge 8fe5468b unified
 * camera-bookmark persistence; Android
 * CameraRig.kt CameraBookmark/CameraMode
 * corroborates the model (ORBIT/MOUSELOOK/
 * FOCUS/FREE_PAN, distance [1.2,64]).
 * Qt-free contract, Linux desktop (C++ Qt6,
 * Filament Vulkan over base linux .so C ABI)
 * -- translation, never copy. No prior Linux
 * CameraBookmark/camera_bookmarks_v1 existed.
 *
 * D-C525-1: keys + precedence. Load reads
 * camera_bookmarks_v1 first; legacy
 * phototools_camera_bookmarks_json only when
 * v1 absent/blank. Save writes v1 only.
 * Linux: QSettings (XDG config) keys, same
 * names for wire compat; no file invented.
 * D-C525-2: caps + sanitize. Max 50, name
 * trimmed to 64, blank names dropped, id
 * trimmed to 64 (missing id -> name, dup ids
 * suffixed -2,-3...), yaw wrapped (-pi,pi],
 * pitch [-1.42,1.42], distance [1.2,64],
 * fovDegrees [10,150] default 60 (legacy
 * fov key accepted), rollDegrees [-180,180],
 * mode by wire name (unknown -> ORBIT),
 * focusTarget/freeOffset clamped +/-4096/axis.
 * Non-finite yaw/pitch/distance entries are
 * skipped; other non-finite fields fall back
 * to clamped defaults.
 * D-C525-3: codec. Encode sanitized JSON
 * array (sorted keys per object, focusTarget
 * omitted when absent). Decode accepts a
 * bare array or {"items":[...]} wrapper;
 * malformed/blank/non-finite payloads decode
 * empty, malformed entries skipped. Required
 * per entry: name string + finite yaw/pitch/
 * distance numbers.
 * D-C525-4: store plan. loadRaw(v1,legacy)
 * implements D-C525-1 precedence purely;
 * savePlan writes v1 AND clears legacy so
 * stale legacy cannot resurrect.
 * D-C525-5: Linux panel translation. Docked
 * Qt6 Photo Tools panel: QListWidget mouse
 * selection, context-menu + Delete-key
 * removal, count vs cap label, empty-state
 * text. Save-current/apply disabled honestly
 * -- live rig capture/apply waits on base
 * camera seam U-66; stored bookmarks load.
 * D-C525-6: labels. ORBIT Follow, MOUSELOOK
 * Mouselook, FOCUS Free Orbit, FREE_PAN
 * Camera Pan (mac 494 labels); row summary
 * mode/distance m/FOV/roll.
 * D-C525-7: hardening. Filter-then-cap,
 * encode sanitizes non-finite, duplicate-id
 * dedupe, JSON string escaping, bounded
 * parser depth/size (payload >1MiB or depth
 * >32 decodes empty).
 *
 * Defects in origin, NOT copied (mac 494):
 * (1) encode takes first 50 before dropping
 * blank names, wasting slots; filter first.
 * (2) encode writes non-finite verbatim;
 * sanitized on encode too.
 * (3) save never clears legacy key (stale
 * resurrection); savePlan clears it.
 * (4) missing id falls back to non-unique
 * name; kept for wire compat, deduped.
 * PR body claimed DEFAULT_FOV_DEGREES/
 * clampRollDegrees restored; absent at
 * 8fe5468b -- mirrored as actually present.
 */
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace linkpoint::camerabookmark {

inline constexpr int kPr = 264;
inline constexpr const char* kMergeShaShort = "8fe5468b";
inline constexpr int kMaxSavedBookmarks = 50;
inline constexpr std::size_t kMaxNameLength = 64;
inline constexpr std::size_t kMaxIdLength = 64;
inline constexpr float kMinDistance = 1.2f;
inline constexpr float kMaxDistance = 64.0f;
inline constexpr float kMinFovDegrees = 10.0f;
inline constexpr float kMaxFovDegrees = 150.0f;
inline constexpr float kDefaultFovDegrees = 60.0f;
inline constexpr float kMinRollDegrees = -180.0f;
inline constexpr float kMaxRollDegrees = 180.0f;
inline constexpr float kMaxPitch = 1.42f;
inline constexpr float kMaxCoord = 4096.0f;
inline constexpr const char* kV1Key = "camera_bookmarks_v1";
inline constexpr const char* kLegacyKey =
    "phototools_camera_bookmarks_json";
inline constexpr std::size_t kMaxPayloadBytes = 1024 * 1024;
inline constexpr int kMaxJsonDepth = 32;

enum class Mode { Orbit, Mouselook, Focus, FreePan };

inline const char* wireName(Mode m) {
  switch (m) {
    case Mode::Mouselook: return "MOUSELOOK";
    case Mode::Focus: return "FOCUS";
    case Mode::FreePan: return "FREE_PAN";
    case Mode::Orbit: return "ORBIT";
  }
  return "ORBIT";
}
inline Mode modeFromWire(const std::string& s) {
  if (s == "MOUSELOOK") return Mode::Mouselook;
  if (s == "FOCUS") return Mode::Focus;
  if (s == "FREE_PAN") return Mode::FreePan;
  return Mode::Orbit; /* ORBIT + unknown */
}
inline const char* label(Mode m) {
  switch (m) {
    case Mode::Mouselook: return "Mouselook";
    case Mode::Focus: return "Free Orbit";
    case Mode::FreePan: return "Camera Pan";
    case Mode::Orbit: return "Follow";
  }
  return "Follow";
}

struct Vec3 { float x = 0, y = 0, z = 0; };
struct Bookmark {
  std::string id;
  std::string name;
  float yaw = 0, pitch = 0, distance = kMinDistance;
  float fovDegrees = kDefaultFovDegrees;
  Mode mode = Mode::Orbit;
  std::optional<Vec3> focusTarget;
  Vec3 freeOffset{};
  float rollDegrees = 0;
};

inline float clampFovDegrees(float d) {
  return std::isfinite(d)
      ? std::min(std::max(d, kMinFovDegrees), kMaxFovDegrees)
      : kDefaultFovDegrees;
}
inline float clampRollDegrees(float d) {
  return std::isfinite(d)
      ? std::min(std::max(d, kMinRollDegrees), kMaxRollDegrees)
      : 0.0f;
}
inline float wrapAngle(float r) {
  if (!std::isfinite(r)) return 0.0f;
  const float pi = 3.14159265358979323846f;
  if (r > -pi && r <= pi) return r;
  const float twoPi = 2.0f * pi;
  float a = std::fmod(r + pi, twoPi);
  if (a < 0) a += twoPi;
  return a - pi;
}
inline float clampOr(float v, float lo, float hi, float fb) {
  return std::isfinite(v) ? std::min(std::max(v, lo), hi) : fb;
}
inline std::string trim(const std::string& s) {
  std::size_t b = 0, e = s.size();
  auto ws = [](char c) {
    return c == ' ' || c == '\t' || c == '\n' || c == '\r';
  };
  while (b < e && ws(s[b])) ++b;
  while (e > b && ws(s[e - 1])) --e;
  return s.substr(b, e - b);
}
inline Vec3 sanitizeVec(const Vec3& v) {
  return {clampOr(v.x, -kMaxCoord, kMaxCoord, 0),
          clampOr(v.y, -kMaxCoord, kMaxCoord, 0),
          clampOr(v.z, -kMaxCoord, kMaxCoord, 0)};
}

/* Filter blank/non-finite first, then cap (defect 1). */
inline std::vector<Bookmark> sanitize(
    const std::vector<Bookmark>& in) {
  std::vector<Bookmark> out;
  std::set<std::string> seen;
  for (const auto& b : in) {
    if ((int)out.size() >= kMaxSavedBookmarks) break;
    std::string name = trim(b.name).substr(0, kMaxNameLength);
    if (name.empty()) continue;
    if (!std::isfinite(b.yaw) || !std::isfinite(b.pitch) ||
        !std::isfinite(b.distance)) continue;
    std::string id = trim(b.id).substr(0, kMaxIdLength);
    if (id.empty()) id = name;
    if (seen.count(id)) {
      int n = 2;
      while (seen.count(id + "-" + std::to_string(n))) ++n;
      id = id + "-" + std::to_string(n);
    }
    seen.insert(id);
    Bookmark o;
    o.id = id; o.name = name;
    o.yaw = wrapAngle(b.yaw);
    o.pitch = clampOr(b.pitch, -kMaxPitch, kMaxPitch, 0);
    o.distance = clampOr(b.distance, kMinDistance,
                         kMaxDistance, kMinDistance);
    o.fovDegrees = clampFovDegrees(b.fovDegrees);
    o.mode = b.mode;
    if (b.focusTarget) o.focusTarget = sanitizeVec(*b.focusTarget);
    o.freeOffset = sanitizeVec(b.freeOffset);
    o.rollDegrees = clampRollDegrees(b.rollDegrees);
    out.push_back(std::move(o));
  }
  return out;
}

inline std::string jsonEscape(const std::string& s) {
  std::string o;
  for (unsigned char c : s) {
    switch (c) {
      case '"': o += "\\\""; break;
      case '\\': o += "\\\\"; break;
      case '\n': o += "\\n"; break;
      case '\r': o += "\\r"; break;
      case '\t': o += "\\t"; break;
      default:
        if (c < 0x20) {
          char buf[8];
          std::snprintf(buf, sizeof buf, "\\u%04x", c);
          o += buf;
        } else o += (char)c;
    }
  }
  return o;
}
inline std::string num(float v) {
  char buf[64];
  std::snprintf(buf, sizeof buf, "%.9g", (double)v);
  return buf;
}
inline std::string vecJson(const Vec3& v) {
  return "{\"x\":" + num(v.x) + ",\"y\":" + num(v.y) +
         ",\"z\":" + num(v.z) + "}";
}
inline std::string encode(const std::vector<Bookmark>& in) {
  auto clean = sanitize(in);
  std::string o = "[";
  for (std::size_t i = 0; i < clean.size(); ++i) {
    const auto& b = clean[i];
    if (i) o += ",";
    o += "{\"distance\":" + num(b.distance);
    if (b.focusTarget)
      o += ",\"focusTarget\":" + vecJson(*b.focusTarget);
    o += ",\"fovDegrees\":" + num(b.fovDegrees);
    o += ",\"freeOffset\":" + vecJson(b.freeOffset);
    o += ",\"id\":\"" + jsonEscape(b.id) + "\"";
    o += ",\"mode\":\"" + std::string(wireName(b.mode)) + "\"";
    o += ",\"name\":\"" + jsonEscape(b.name) + "\"";
    o += ",\"pitch\":" + num(b.pitch);
    o += ",\"rollDegrees\":" + num(b.rollDegrees);
    o += ",\"yaw\":" + num(b.yaw) + "}";
  }
  return o + "]";
}

/* Minimal bounded JSON parser (decode only). */
struct Json {
  enum Kind { Null, Bool, Num, Str, Arr, Obj } kind = Null;
  bool boolean = false;
  double number = 0;
  std::string str;
  std::vector<Json> arr;
  std::map<std::string, Json> obj;
};
struct Parser {
  const char* p; const char* end; bool ok = true;
  void ws() {
    while (p < end && (*p == ' ' || *p == '\t' ||
                       *p == '\n' || *p == '\r')) ++p;
  }
  Json value(int depth) {
    Json j;
    if (depth > kMaxJsonDepth) { ok = false; return j; }
    ws();
    if (p >= end) { ok = false; return j; }
    if (*p == '{') {
      ++p; j.kind = Json::Obj; ws();
      if (p < end && *p == '}') { ++p; return j; }
      while (ok) {
        ws();
        Json k = value(depth + 1);
        if (!ok || k.kind != Json::Str) { ok = false; return j; }
        ws();
        if (p >= end || *p != ':') { ok = false; return j; }
        ++p;
        j.obj[k.str] = value(depth + 1);
        ws();
        if (p < end && *p == ',') { ++p; continue; }
        if (p < end && *p == '}') { ++p; return j; }
        ok = false; return j;
      }
      return j;
    }
    if (*p == '[') {
      ++p; j.kind = Json::Arr; ws();
      if (p < end && *p == ']') { ++p; return j; }
      while (ok) {
        j.arr.push_back(value(depth + 1));
        ws();
        if (p < end && *p == ',') { ++p; continue; }
        if (p < end && *p == ']') { ++p; return j; }
        ok = false; return j;
      }
      return j;
    }
    if (*p == '"') {
      ++p; j.kind = Json::Str;
      while (p < end && *p != '"') {
        if (*p == '\\') {
          ++p;
          if (p >= end) { ok = false; return j; }
          switch (*p) {
            case 'n': j.str += '\n'; break;
            case 'r': j.str += '\r'; break;
            case 't': j.str += '\t'; break;
            case 'b': j.str += '\b'; break;
            case 'f': j.str += '\f'; break;
            case 'u': {
              if (end - p < 5) { ok = false; return j; }
              unsigned cp = 0;
              for (int i = 1; i <= 4; ++i) {
                char c = p[i]; cp <<= 4;
                if (c >= '0' && c <= '9') cp += c - '0';
                else if (c >= 'a' && c <= 'f') cp += c - 'a' + 10;
                else if (c >= 'A' && c <= 'F') cp += c - 'A' + 10;
                else { ok = false; return j; }
              }
              p += 4;
              if (cp < 0x80) j.str += (char)cp;
              else if (cp < 0x800) {
                j.str += (char)(0xC0 | (cp >> 6));
                j.str += (char)(0x80 | (cp & 0x3F));
              } else {
                j.str += (char)(0xE0 | (cp >> 12));
                j.str += (char)(0x80 | ((cp >> 6) & 0x3F));
                j.str += (char)(0x80 | (cp & 0x3F));
              }
              break;
            }
            default: j.str += *p; break;
          }
          ++p;
        } else j.str += *p++;
      }
      if (p >= end) { ok = false; return j; }
      ++p; return j;
    }
    if (end - p >= 4 && std::string(p, p + 4) == "true") {
      p += 4; j.kind = Json::Bool; j.boolean = true; return j;
    }
    if (end - p >= 5 && std::string(p, p + 5) == "false") {
      p += 5; j.kind = Json::Bool; return j;
    }
    if (end - p >= 4 && std::string(p, p + 4) == "null") {
      p += 4; return j;
    }
    char* e2 = nullptr;
    double d = std::strtod(p, &e2);
    if (e2 == p) { ok = false; return j; }
    p = e2; j.kind = Json::Num; j.number = d; return j;
  }
};

inline std::optional<float> finiteFloat(const Json* j) {
  if (!j || j->kind != Json::Num) return std::nullopt;
  float f = (float)j->number;
  if (!std::isfinite(f)) return std::nullopt;
  return f;
}
inline const Json* field(const Json& o, const char* k) {
  auto it = o.obj.find(k);
  return it == o.obj.end() ? nullptr : &it->second;
}
inline std::optional<Vec3> vecFromJson(const Json* j) {
  if (!j || j->kind != Json::Obj) return std::nullopt;
  auto x = finiteFloat(field(*j, "x"));
  auto y = finiteFloat(field(*j, "y"));
  auto z = finiteFloat(field(*j, "z"));
  if (!x || !y || !z) return std::nullopt;
  return Vec3{*x, *y, *z};
}

inline std::vector<Bookmark> decode(const std::string& rawIn) {
  std::string raw = trim(rawIn);
  if (raw.empty() || raw.size() > kMaxPayloadBytes) return {};
  Parser ps{raw.data(), raw.data() + raw.size(), true};
  Json root = ps.value(0);
  ps.ws();
  if (!ps.ok || ps.p != ps.end) return {};
  const std::vector<Json>* arr = nullptr;
  if (root.kind == Json::Arr) arr = &root.arr;
  else if (root.kind == Json::Obj) {
    const Json* items = field(root, "items");
    if (items && items->kind == Json::Arr) arr = &items->arr;
  }
  if (!arr) return {};
  std::vector<Bookmark> parsed;
  for (const auto& e : *arr) {
    if (e.kind != Json::Obj) continue;
    const Json* name = field(e, "name");
    auto yaw = finiteFloat(field(e, "yaw"));
    auto pitch = finiteFloat(field(e, "pitch"));
    auto dist = finiteFloat(field(e, "distance"));
    if (!name || name->kind != Json::Str || !yaw || !pitch ||
        !dist) continue;
    Bookmark b;
    const Json* id = field(e, "id");
    b.id = (id && id->kind == Json::Str) ? id->str : "";
    b.name = name->str; b.yaw = *yaw; b.pitch = *pitch;
    b.distance = *dist;
    auto fov = finiteFloat(field(e, "fovDegrees"));
    if (!fov) fov = finiteFloat(field(e, "fov"));
    b.fovDegrees = fov.value_or(kDefaultFovDegrees);
    const Json* mode = field(e, "mode");
    b.mode = modeFromWire(
        (mode && mode->kind == Json::Str) ? mode->str : "");
    b.focusTarget = vecFromJson(field(e, "focusTarget"));
    b.freeOffset = vecFromJson(field(e, "freeOffset"))
                       .value_or(Vec3{});
    b.rollDegrees =
        finiteFloat(field(e, "rollDegrees")).value_or(0.0f);
    parsed.push_back(std::move(b));
  }
  return sanitize(parsed);
}

/* D-C525-4 store precedence / save plan (pure). */
inline std::vector<Bookmark> loadRaw(
    const std::optional<std::string>& v1,
    const std::optional<std::string>& legacy) {
  if (v1 && !trim(*v1).empty()) return decode(*v1);
  return decode(legacy.value_or(""));
}
struct SavePlan {
  std::string writeKey, writeValue, clearKey;
};
inline SavePlan savePlan(const std::vector<Bookmark>& in) {
  return {kV1Key, encode(in), kLegacyKey};
}
inline std::string countLabel(std::size_t n) {
  return std::to_string(n) + "/" +
         std::to_string(kMaxSavedBookmarks);
}
inline std::string rowSummary(const Bookmark& b) {
  char buf[160];
  std::snprintf(buf, sizeof buf, "%s \xc2\xb7 %.1f m \xc2\xb7 "
                "FOV %.0f\xc2\xb0 \xc2\xb7 roll %.0f\xc2\xb0",
                label(b.mode), (double)b.distance,
                (double)b.fovDegrees, (double)b.rollDegrees);
  return buf;
}
/* Live rig capture/apply pending U-66: honest disabled. */
inline constexpr bool kSaveCurrentEnabled = false;
inline constexpr const char* kSaveCurrentHelp =
    "Waiting on the base camera seam (U-66)";
inline constexpr const char* kEmptyState =
    "No saved camera bookmarks yet.";
inline constexpr const char* kPanelTitle = "Camera Bookmarks";

inline bool planOk(bool v1First, bool legacyFallback,
                   bool filterThenCap, bool encodeSanitizes,
                   bool saveClearsLegacy, bool dedupeIds,
                   bool wrapperAccepted, bool qtPanel,
                   bool saveDisabledHonest, bool boundedParser) {
  return v1First && legacyFallback && filterThenCap &&
         encodeSanitizes && saveClearsLegacy && dedupeIds &&
         wrapperAccepted && qtPanel && saveDisabledHonest &&
         boundedParser;
}

}  // namespace linkpoint::camerabookmark
