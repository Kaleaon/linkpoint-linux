/* J2kSizGuardPolicy — mirror cycle 679 (Linux).
 *
 * Origin: Linkpoint-Android 9319d16e..124577fc (3 commits /
 * 7 files, exact via PAT compare), genuine delta 76d88170
 * "Harden native OpenJPEG J2K decoder, fix cap-increase
 * re-decode, and wire CI tests" (PR #1196): validate the
 * main-header SIZ marker BEFORE opj_read_header() so hostile
 * headers cannot trigger large tile/component allocations,
 * plus the TextureData cap-increase re-decode fix (a retained
 * completed entry below the raised cap must re-decode from
 * cached raw bytes, not short-circuit as already-served).
 * Apple 75a77924..b85db659 (47 commits / 300 files) is a
 * burst queued for later cycles; Find Original (#1086),
 * calendar reminders and data saver stay queued too.
 *
 * Linux gap was real: snapshot payloads re-gate SIZ (c664),
 * but no generic texture J2K SIZ guard or cap re-decode
 * decision existed in the shell.
 *
 * D-C679-1  validateSiz(): Android semantics verbatim —
 *           SOC required, marker walk skips TEM/reserved,
 *           SOT/EOC before SIZ is invalid, segment lengths
 *           bounds-checked, Csiz 1..4, per-component
 *           precision 1..16 and dx=dy=1, tile size non-zero,
 *           origin geometry, overflow-safe 64-bit pixel
 *           limit, tile grid capped at 4096 total.
 * D-C679-2  cap re-decode decision: completed failure
 *           short-circuits; a completed non-preview entry
 *           serves only when its target >= clamped target;
 *           below-cap entries re-decode from cached raw
 *           bytes when present, else fetch. Requested-target
 *           bookkeeping is keyed by texture id, never by
 *           usage key (the Android bug), and records only
 *           on increase / first record.
 * D-C679-3  guarded decode plan: SIZ validation runs before
 *           any decoder invocation; a rejected header never
 *           reaches the decoder; discard levels clamp at 0;
 *           decoder exceptions map to DecodeError with the
 *           meta triple zeroed (JNI boundary semantics).
 * D-C679-4  consumer aggregate: per-status counters,
 *           diagnostics status line, teardown.
 *
 * Qt parameters: texture decode runs on the existing worker
 * pool off the GUI thread; rejection surfaces only as the
 * diagnostics status key below (no modal per texture),
 * keyboard-first panels unaffected, XDG cache layout
 * unchanged. Qt-free header; Qt6/moc + base .so texture
 * feed + real OpenJPEG link are U-66 pending, labelled. */
#pragma once
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace linkpoint::j2ksiz {

inline constexpr int kCycle = 679;
inline constexpr int kDecisions = 4;
inline constexpr int kMaxComponents = 4;
inline constexpr int kMaxPrecision = 16;
inline constexpr uint64_t kMaxTiles = 4096;
inline constexpr int64_t kDefaultMaxPixels = 16LL * 1024 * 1024;
inline const char* kStatusKey = "shell.texture.j2k_status";
inline const char* kDiagnosticsObjectName = "texture_diagnostics";

/* ---- D-C679-1: SIZ validation (Android verbatim) ---- */
enum class Status { Ok, InvalidInput, Unsupported, ImageTooLarge, DecodeError };

inline const char* statusKey(Status s) {
  switch (s) {
    case Status::Ok: return "ok";
    case Status::InvalidInput: return "invalid_input";
    case Status::Unsupported: return "unsupported";
    case Status::ImageTooLarge: return "image_too_large";
    case Status::DecodeError: return "decode_error";
  }
  return "decode_error";
}

struct SizDescriptor {
  uint64_t width = 0;       /* Xsiz - XOsiz */
  uint64_t height = 0;      /* Ysiz - YOsiz */
  uint64_t tilesX = 0;
  uint64_t tilesY = 0;
  int components = 0;
  int maxPrecision = 0;
};

inline uint16_t readBe16(const uint8_t* p) {
  return static_cast<uint16_t>((static_cast<uint16_t>(p[0]) << 8) | p[1]);
}
inline uint32_t readBe32(const uint8_t* p) {
  return (static_cast<uint32_t>(p[0]) << 24) |
         (static_cast<uint32_t>(p[1]) << 16) |
         (static_cast<uint32_t>(p[2]) << 8) |
         static_cast<uint32_t>(p[3]);
}

/* pixelLimit <= 0 collapses to 1, exactly as Android's
 * decode entry computes it before validating. */
inline Status validateSiz(const uint8_t* data, size_t size,
                          int64_t maxSourcePixels,
                          SizDescriptor* out = nullptr) {
  const uint64_t pixelLimit =
      maxSourcePixels > 0 ? static_cast<uint64_t>(maxSourcePixels) : 1ULL;
  if (data == nullptr || size < 4 || readBe16(data) != 0xFF4F)
    return Status::InvalidInput;
  size_t pos = 2;
  while (pos + 2 <= size) {
    const uint16_t marker = readBe16(data + pos);
    pos += 2;
    if (marker == 0xFF90 || marker == 0xFFD9) break; /* SOT/EOC before SIZ */
    if (marker == 0xFF01 || (marker >= 0xFF30 && marker <= 0xFF3F))
      continue; /* TEM / reserved: no segment */
    if (pos + 2 > size) return Status::InvalidInput;
    const uint16_t segLen = readBe16(data + pos);
    if (segLen < 2 || segLen > size - pos) return Status::InvalidInput;
    if (marker == 0xFF51) { /* SIZ */
      if (segLen < 38) return Status::InvalidInput;
      const uint16_t csiz = readBe16(data + pos + 36);
      if (csiz == 0 || csiz > static_cast<uint16_t>(kMaxComponents))
        return Status::Unsupported;
      if (segLen < 38u + static_cast<uint32_t>(csiz) * 3u)
        return Status::InvalidInput;
      int maxPrec = 0;
      for (uint16_t i = 0; i < csiz; ++i) {
        const size_t q = pos + 38u + static_cast<size_t>(i) * 3u;
        const uint32_t prec = static_cast<uint32_t>(data[q] & 0x7Fu) + 1u;
        if (data[q + 1] != 1 || data[q + 2] != 1 || prec == 0 ||
            prec > static_cast<uint32_t>(kMaxPrecision))
          return Status::Unsupported;
        if (static_cast<int>(prec) > maxPrec) maxPrec = static_cast<int>(prec);
      }
      const uint64_t xsiz = readBe32(data + pos + 4);
      const uint64_t ysiz = readBe32(data + pos + 8);
      const uint64_t xosiz = readBe32(data + pos + 12);
      const uint64_t yosiz = readBe32(data + pos + 16);
      const uint64_t xtsiz = readBe32(data + pos + 20);
      const uint64_t ytsiz = readBe32(data + pos + 24);
      const uint64_t xtosiz = readBe32(data + pos + 28);
      const uint64_t ytosiz = readBe32(data + pos + 32);
      if (xtsiz == 0 || ytsiz == 0) return Status::InvalidInput;
      if (xtosiz > xosiz || xosiz >= xsiz || ytosiz > yosiz || yosiz >= ysiz)
        return Status::InvalidInput;
      if (xosiz >= xtosiz + xtsiz || yosiz >= ytosiz + ytsiz)
        return Status::InvalidInput;
      const uint64_t srcW = xsiz - xosiz;
      const uint64_t srcH = ysiz - yosiz;
      if (srcW == 0 || srcH == 0) return Status::InvalidInput;
      if (srcW > pixelLimit || srcH > pixelLimit ||
          srcW > pixelLimit / srcH)
        return Status::ImageTooLarge;
      const uint64_t nx = (xsiz - xtosiz - 1ULL) / xtsiz + 1ULL;
      const uint64_t ny = (ysiz - ytosiz - 1ULL) / ytsiz + 1ULL;
      if (nx == 0 || ny == 0 || nx > kMaxTiles || ny > kMaxTiles ||
          nx > kMaxTiles / ny)
        return Status::Unsupported;
      if (out) {
        out->width = srcW; out->height = srcH;
        out->tilesX = nx; out->tilesY = ny;
        out->components = csiz; out->maxPrecision = maxPrec;
      }
      return Status::Ok;
    }
    pos += segLen;
  }
  return Status::InvalidInput;
}

inline Status validateSiz(const std::vector<uint8_t>& bytes,
                          int64_t maxSourcePixels,
                          SizDescriptor* out = nullptr) {
  return validateSiz(bytes.data(), bytes.size(), maxSourcePixels, out);
}

/* ---- D-C679-2: cap-increase re-decode decision ---- */
struct CacheEntry {
  bool present = false;
  bool completedFailure = false;
  bool isPreviewMip = false;
  int targetMaxDimension = 0;
  bool hasRawBytes = false; /* disk-cached J2K codestream */
};

enum class RequestAction {
  ServeExisting,      /* completed entry already at/above target */
  ServeFailure,       /* completed failure short-circuits */
  RedecodeFromRaw,    /* below cap, raw bytes cached: no fetch */
  Fetch,              /* nothing usable cached */
};

struct RequestDecision {
  RequestAction action = RequestAction::Fetch;
  bool recordRequestedTarget = false; /* keyed by texture id */
};

inline RequestDecision decideRequest(const CacheEntry& e, int clampedTarget,
                                     std::optional<int> prevTarget) {
  if (e.present && e.completedFailure)
    return {RequestAction::ServeFailure, false};
  if (e.present && !e.isPreviewMip &&
      e.targetMaxDimension >= clampedTarget) {
    const bool record = !prevTarget.has_value() || clampedTarget > *prevTarget;
    return {RequestAction::ServeExisting, record};
  }
  if (e.present && e.hasRawBytes)
    return {RequestAction::RedecodeFromRaw, true};
  return {RequestAction::Fetch, true};
}

/* ---- D-C679-3: guarded decode plan ---- */
struct DecodePlan {
  Status sizStatus = Status::InvalidInput;
  bool decoderMayRun = false; /* only on SIZ Ok */
  int effectiveDiscardLevels = 0;
  SizDescriptor descriptor;
};

inline DecodePlan planDecode(const std::vector<uint8_t>& bytes,
                             int discardLevels, int64_t maxSourcePixels) {
  DecodePlan p;
  p.effectiveDiscardLevels = discardLevels > 0 ? discardLevels : 0;
  p.sizStatus = validateSiz(bytes, maxSourcePixels, &p.descriptor);
  p.decoderMayRun = p.sizStatus == Status::Ok;
  return p;
}

struct DecodeMeta { int width = 0; int height = 0; int components = 0; };

/* Boundary semantics: any decoder exception / failure maps
 * to DecodeError with meta zeroed; success keeps meta. */
inline Status finishDecode(bool decoderThrew, bool decoderOk,
                           DecodeMeta* meta) {
  if (decoderThrew || !decoderOk) {
    if (meta) *meta = DecodeMeta{};
    return Status::DecodeError;
  }
  return Status::Ok;
}

/* ---- D-C679-4: consumer aggregate ---- */
struct J2kGuardConsumer {
  long long validatedOk = 0;
  long long rejectedInvalid = 0;
  long long rejectedUnsupported = 0;
  long long rejectedTooLarge = 0;
  long long decodeErrors = 0;
  long long redecodeFromRaw = 0;
  long long fetches = 0;
  bool tornDown = false;

  Status guard(const std::vector<uint8_t>& bytes, int64_t maxPixels) {
    if (tornDown) return Status::DecodeError;
    const Status s = validateSiz(bytes, maxPixels);
    switch (s) {
      case Status::Ok: ++validatedOk; break;
      case Status::InvalidInput: ++rejectedInvalid; break;
      case Status::Unsupported: ++rejectedUnsupported; break;
      case Status::ImageTooLarge: ++rejectedTooLarge; break;
      case Status::DecodeError: ++decodeErrors; break;
    }
    return s;
  }
  RequestDecision request(const CacheEntry& e, int clampedTarget,
                          std::optional<int> prevTarget) {
    auto d = decideRequest(e, clampedTarget, prevTarget);
    if (d.action == RequestAction::RedecodeFromRaw) ++redecodeFromRaw;
    if (d.action == RequestAction::Fetch) ++fetches;
    return d;
  }
  std::string statusLine() const {
    return std::string(kStatusKey) + " ok=" + std::to_string(validatedOk) +
           " invalid=" + std::to_string(rejectedInvalid) +
           " unsupported=" + std::to_string(rejectedUnsupported) +
           " too_large=" + std::to_string(rejectedTooLarge) +
           " redecode=" + std::to_string(redecodeFromRaw);
  }
  void teardown() { tornDown = true; }
};

inline bool j2kSizOk679() {
  return kCycle == 679 && kDecisions == 4 && kMaxComponents == 4 &&
         kMaxPrecision == 16 && kMaxTiles == 4096 &&
         kDefaultMaxPixels == 16LL * 1024 * 1024;
}

}  // namespace linkpoint::j2ksiz
