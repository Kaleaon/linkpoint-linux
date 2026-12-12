/* Mirror cycle 465: PR #119 agentPosition StateFlow decouple.
 * Qt-free exact contract. Android origin: merge a6144439,
 * feature c3e6f7b5; HEAD form crediting bb4ca31e/052ce1a2+.
 * D-C465-1: position is its own channel (optional<Vec3>,
 * StateFlow analogue: equal values conflate, no emission),
 * RegionMetadata is static-only and carries NO position.
 * D-C465-2: null reset on connect and teardown.
 * D-C465-3: follow/walk updates throttled to 100 ms cadence
 * AND 0.01 m movement threshold; enterSimulator,
 * AgentMovementComplete and TeleportLocal are immediate
 * (they establish position, they are not walk ticks).
 * D-C465-4: readers below read the position channel, never
 * region metadata, for position. Walk emits position only.
 * Base candidate; base untouched (U-67). Qt wiring pending:
 * no session/minimap/map surface exists in src/ yet. */
#pragma once
#include <cmath>
#include <cstdint>
#include <optional>
#include <string>
#include "linkpoint_linux/Math.h"
namespace linkpoint::agentpos {
using Vec3 = math::Vec3;  /* canonical c459 Math.h type */
inline constexpr int64_t kCadenceMs = 100;
inline constexpr float kThresholdM = 0.01f;
inline constexpr int32_t kReaderCount = 10;
inline constexpr int32_t kSourceCount = 4;

/* Static region metadata only — deliberately no position. */
struct RegionMetadata {
  std::string name;
  uint64_t handle = 0;
  float sizeX = 256.f, sizeY = 256.f;
  static constexpr bool kHasPositionField = false;
};

enum class Source : int32_t {
  EnterSimulator = 0, AgentMovementComplete = 1,
  TeleportLocal = 2, FollowOwnAvatar = 3 };
inline bool isImmediate(Source s) {
  return s != Source::FollowOwnAvatar; }

enum class Reader : int32_t {
  Minimap = 0, Autopilot = 1, Map = 2, RadarPeople = 3,
  Mcp = 4, Sound = 5, Search = 6, Info = 7, Chat = 8,
  Renderer = 9 };
inline bool readerUsesPositionChannel(Reader) { return true; }
inline bool readerUsesMetadataForPosition(Reader) { return false; }
inline const char* readerName(Reader r) {
  static const char* n[] = {"minimap","autopilot","map",
    "radar-people","mcp","sound","search","info","chat",
    "renderer"};
  int32_t i = (int32_t)r;
  return (i >= 0 && i < kReaderCount) ? n[i] : ""; }

inline float distance(Vec3 a, Vec3 b) {
  Vec3 d = a - b; return std::sqrt(d.dot(d)); }

/* Pure emission decision (also the C ABI surface). */
inline bool shouldEmit(bool hasCurrent, float distM,
                       int64_t elapsedMs, Source s) {
  if (!hasCurrent) return true;          /* null -> value */
  if (distM == 0.f) return false;        /* StateFlow conflate */
  if (isImmediate(s)) return true;
  return elapsedMs >= kCadenceMs && distM >= kThresholdM;
}

struct AgentPositionChannel {
  std::optional<Vec3> current;           /* null until known */
  RegionMetadata region;                 /* static only */
  int64_t positionEmissions = 0;
  int64_t metadataEmissions = 0;
  int64_t lastEmitMs = -1;

  void setRegion(RegionMetadata m) {
    region = m; ++metadataEmissions; }
  /* Null reset: connect + teardown. Equal null conflates. */
  bool reset() {
    if (!current) return false;
    current.reset(); ++positionEmissions; lastEmitMs = -1;
    return true; }
  bool resetOnConnect() { return reset(); }
  bool resetOnTeardown() { return reset(); }

  bool update(Vec3 p, Source s, int64_t nowMs) {
    float d = current ? distance(*current, p) : 0.f;
    int64_t elapsed = lastEmitMs < 0 ? kCadenceMs
                                     : nowMs - lastEmitMs;
    if (!shouldEmit(current.has_value(), d, elapsed, s))
      return false;
    current = p; ++positionEmissions; lastEmitMs = nowMs;
    return true; }  /* never touches metadataEmissions */
};

inline bool planOk(int32_t separateChannel, int32_t staticRegion,
    int32_t nullReset, int32_t immediateSources,
    int32_t cadenceThreshold, int32_t scopedReaders,
    int32_t walkNoMetadata, int32_t qtPending) {
  return separateChannel && staticRegion && nullReset &&
         immediateSources && cadenceThreshold && scopedReaders &&
         walkNoMetadata && qtPending; }
}  // namespace linkpoint::agentpos
