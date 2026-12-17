/* CameraBookmarkBoolDecodePolicy.h -- mirror
 * cycle 721 (Linux). Android d7ca4d1f is a
 * Gradle cache/parallel merge (build-internal,
 * no user contract). Apple 4ff20a39 (session
 * 1466): CameraBookmarkPolicy.finiteFloat
 * treated JSON booleans as absent, not 1.0 --
 * NSNumber bridging made true yaw/pitch/
 * distance keep a malformed bookmark alive,
 * true fovDegrees clamp to 10 instead of the
 * legacy fov/default fallback, false
 * rollDegrees read as genuine 0, and a
 * boolean vector component invent a 1 m
 * offset. Genuine 0/1 numbers still count.
 *
 * Linux translation (Qt6 desktop): the c525
 * codec parser already separates Bool from
 * Num, but the Qt mount must not lose that
 * through QJsonValue/QVariant coercion
 * (toDouble/toVariant on a bool). This policy
 * is the explicit consumer contract: check
 * the JSON value TYPE first (QJsonValue::
 * isBool/isDouble at mount, U-66), booleans
 * are absent in every numeric field, with
 * counted audit so corrupt QSettings payloads
 * are diagnosable from the status object
 * instead of silently inventing poses.
 *
 * Defects not copied: D1 silent absence
 * (Linux counts boolean-absent by field role);
 * D2 type check buried in one parser helper
 * (Linux: role decision table the Qt mount
 * and harness share); D3 no genuine-value
 * guard distinction (Linux: 0/1 numbers are
 * audited as genuine, never conflated).
 *
 * D-C721-1 value-kind classification (Qt
 *          QJsonValue type order; only a
 *          finite Number yields a float),
 * D-C721-2 field-role decision (required
 *          skip, fov legacy/default fallback,
 *          roll zero, vector drop),
 * D-C721-3 payload audit over the c525 codec
 *          (kept/skipped/bool-by-role/genuine
 *          0-1 counts; Apple vectors exact),
 * D-C721-4 consumer (counters, status,
 *          teardown; torn-down refuses).
 */
#pragma once
#include <cmath>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "linkpoint_linux/CameraBookmark.h"

namespace linkpoint::camerabookmarkbool {

inline constexpr int kCycle = 721;
inline constexpr int kDecisions = 4;
inline constexpr int kNumericFields = 9;
inline constexpr const char* kStatusObjectName =
    "camera_bookmark_bool_decode_status";
inline constexpr const char* kStatusKey =
    "shell.camera.camera_bookmark_bool_decode_status";

/* D-C721-1. */
enum class ValueKind {
  Absent, Boolean, Number, String, Null, Other
};
/* QJsonValue::Type order at the Qt mount. */
inline ValueKind fromQtJsonType(int t) {
  switch (t) {
    case 0: return ValueKind::Null;
    case 1: return ValueKind::Boolean;
    case 2: return ValueKind::Number;
    case 3: return ValueKind::String;
    default: return ValueKind::Other;
  }
}
inline std::optional<float> finiteFloat(
    ValueKind kind, double value) {
  if (kind != ValueKind::Number) return std::nullopt;
  const float f = static_cast<float>(value);
  if (!std::isfinite(f)) return std::nullopt;
  return f;
}
inline bool isBooleanAbsent(ValueKind kind) {
  return kind == ValueKind::Boolean;
}

/* D-C721-2. */
enum class FieldRole {
  Required, OptionalFov, OptionalRoll, VectorComponent
};
enum class Outcome {
  Accept, SkipBookmark, FallbackLegacyOrDefault,
  FallbackZero, DropVector
};
inline Outcome decide(FieldRole role, ValueKind kind,
                      double value) {
  if (finiteFloat(kind, value)) return Outcome::Accept;
  switch (role) {
    case FieldRole::Required:
      return Outcome::SkipBookmark;
    case FieldRole::OptionalFov:
      return Outcome::FallbackLegacyOrDefault;
    case FieldRole::OptionalRoll:
      return Outcome::FallbackZero;
    case FieldRole::VectorComponent:
      return Outcome::DropVector;
  }
  return Outcome::SkipBookmark;
}

/* D-C721-3. Audit via the c525 bounded parser. */
struct Audit {
  int entries = 0;
  int kept = 0;
  int boolRequired = 0;
  int boolOptional = 0;
  int boolVector = 0;
  int genuineZeroOne = 0;
  int boolTotal() const {
    return boolRequired + boolOptional + boolVector;
  }
};
inline Audit auditPayload(const std::string& rawIn) {
  namespace cb = linkpoint::camerabookmark;
  Audit a;
  a.kept = static_cast<int>(cb::decode(rawIn).size());
  const std::string raw = cb::trim(rawIn);
  if (raw.empty() || raw.size() > cb::kMaxPayloadBytes)
    return a;
  cb::Parser ps{raw.data(), raw.data() + raw.size(), true};
  cb::Json root = ps.value(0);
  ps.ws();
  if (!ps.ok || ps.p != ps.end) return a;
  const std::vector<cb::Json>* arr = nullptr;
  if (root.kind == cb::Json::Arr) arr = &root.arr;
  else if (root.kind == cb::Json::Obj) {
    const cb::Json* items = cb::field(root, "items");
    if (items && items->kind == cb::Json::Arr)
      arr = &items->arr;
  }
  if (!arr) return a;
  auto scan = [&a](const cb::Json* j, int& boolBucket) {
    if (!j) return;
    if (j->kind == cb::Json::Bool) ++boolBucket;
    else if (j->kind == cb::Json::Num &&
             (j->number == 0.0 || j->number == 1.0))
      ++a.genuineZeroOne;
  };
  for (const auto& e : *arr) {
    if (e.kind != cb::Json::Obj) continue;
    ++a.entries;
    for (const char* k : {"yaw", "pitch", "distance"})
      scan(cb::field(e, k), a.boolRequired);
    for (const char* k : {"fovDegrees", "fov",
                          "rollDegrees"})
      scan(cb::field(e, k), a.boolOptional);
    for (const char* v : {"focusTarget", "freeOffset"}) {
      const cb::Json* vec = cb::field(e, v);
      if (!vec || vec->kind != cb::Json::Obj) continue;
      for (const char* k : {"x", "y", "z"})
        scan(cb::field(*vec, k), a.boolVector);
    }
  }
  return a;
}

inline const char* appleVectorPayload() {
  return "[{\"name\":\"BoolYaw\",\"yaw\":true,"
         "\"pitch\":0.1,\"distance\":8},"
         "{\"name\":\"BoolOptionals\",\"yaw\":0.5,"
         "\"pitch\":0.1,\"distance\":8,"
         "\"fovDegrees\":true,\"fov\":45,"
         "\"rollDegrees\":false,"
         "\"focusTarget\":{\"x\":true,\"y\":2,\"z\":3},"
         "\"freeOffset\":{\"x\":1,\"y\":true,\"z\":3}},"
         "{\"name\":\"Genuine\",\"yaw\":1,\"pitch\":0,"
         "\"distance\":1,\"fovDegrees\":1,"
         "\"rollDegrees\":1,"
         "\"focusTarget\":{\"x\":1,\"y\":0,\"z\":1}}]";
}
inline bool cameraBookmarkBoolOk721() {
  namespace cb = linkpoint::camerabookmark;
  const auto out = cb::decode(appleVectorPayload());
  if (out.size() != 2) return false;
  if (out[0].name != "BoolOptionals" ||
      out[1].name != "Genuine") return false;
  if (out[0].fovDegrees != 45.0f ||
      out[0].rollDegrees != 0.0f) return false;
  if (out[0].focusTarget.has_value()) return false;
  if (out[0].freeOffset.x != 0.0f ||
      out[0].freeOffset.y != 0.0f ||
      out[0].freeOffset.z != 0.0f) return false;
  if (out[1].yaw != 1.0f || out[1].pitch != 0.0f)
    return false;
  if (out[1].distance != cb::kMinDistance) return false;
  if (out[1].fovDegrees != cb::kMinFovDegrees)
    return false;
  if (out[1].rollDegrees != 1.0f) return false;
  if (!out[1].focusTarget ||
      out[1].focusTarget->x != 1.0f ||
      out[1].focusTarget->y != 0.0f ||
      out[1].focusTarget->z != 1.0f) return false;
  const Audit a = auditPayload(appleVectorPayload());
  return a.entries == 3 && a.kept == 2 &&
         a.boolRequired == 1 && a.boolOptional == 2 &&
         a.boolVector == 2 && a.genuineZeroOne == 9;
}

/* D-C721-4. */
class CameraBookmarkBoolConsumer {
 public:
  std::vector<camerabookmark::Bookmark> decode(
      const std::string& raw) {
    if (tornDown_) return {};
    const Audit a = auditPayload(raw);
    ++decodes_;
    boolAbsent_ += a.boolTotal();
    skipped_ += a.entries - a.kept > 0
                    ? a.entries - a.kept : 0;
    fallbacks_ += a.boolOptional + a.boolVector;
    return camerabookmark::decode(raw);
  }
  int decodes() const { return decodes_; }
  int boolAbsent() const { return boolAbsent_; }
  int skipped() const { return skipped_; }
  int fallbacks() const { return fallbacks_; }
  bool tornDown() const { return tornDown_; }
  const char* status() const {
    return tornDown_ ? "torn_down" : "ready";
  }
  void teardown() {
    tornDown_ = true;
    decodes_ = boolAbsent_ = skipped_ = fallbacks_ = 0;
  }
 private:
  bool tornDown_ = false;
  int decodes_ = 0, boolAbsent_ = 0;
  int skipped_ = 0, fallbacks_ = 0;
};

inline bool planOk721(bool typeFirst, bool boolAbsent,
                      bool requiredSkip, bool fovFallback,
                      bool rollZero, bool vectorDrop,
                      bool genuineKept, bool auditCounted,
                      bool qtMount, bool teardownRefuses) {
  return typeFirst && boolAbsent && requiredSkip &&
         fovFallback && rollZero && vectorDrop &&
         genuineKept && auditCounted && qtMount &&
         teardownRefuses;
}

}  // namespace linkpoint::camerabookmarkbool
