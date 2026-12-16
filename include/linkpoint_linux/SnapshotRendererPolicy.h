/* SnapshotRendererPolicy.h — mirror cycle 662.
 * Origin: Apple a017cc5b..df17c43f (s1376, macOS
 * SnapshotImageRenderer for asset upload): the shared
 * asset-upload image path decodes via the platform
 * image type, pixel dimensions come from the bitmap
 * representation (not logical size), J2K encode uses
 * the same capture-logic dimensions/validation, and
 * framing placement rects are top-left. The snapshot
 * sheet / Photos saver stay iOS-only there.
 * Linux gap: c492 SnapshotPreview has geometry + J2K
 * upload dimensions only — no pixel-vs-logical rule
 * (HiDPI QImage/QPixmap: logical size is pixels /
 * devicePixelRatio, so sizing an upload from logical
 * size silently halves a 2x capture), no JP2 codestream
 * extraction (an existing .jp2 would be re-encoded and
 * lose quality, or rejected), no SIZ validation that
 * the encoded payload really carries the planned
 * dimensions, and no distinction between "Qt jpeg2000
 * plugin absent" and "payload invalid".
 * Linux parameters (TRANSLATE, never copy AppKit):
 * QImage/QImageReader decode, QPainter top-left
 * coordinates are native (no flipped CTM needed),
 * black letterbox fill, worker-thread encode (c492).
 * Pure header, no Qt/socket. Qt6/moc compile + base
 * .so U-66 pending, labelled; arm64 CI pending.
 * Never invent protocol behaviour: JP2 box layout and
 * the J2K SIZ segment are ISO 15444-1 structure. */
#pragma once
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "linkpoint_linux/SnapshotPreview.h"

namespace linkpoint::snapshotrenderer {

namespace snap = linkpoint::snap;

inline constexpr int kCycle = 662;
inline constexpr int kDecisions = 4;
/* Apple ImageIO lossy quality 0.88; Qt QImageWriter
 * quality is 0..100, so the same value is 88. */
inline constexpr int kJ2kQualityPercent = 88;
inline constexpr int kMaxUploadDimension =
    snap::kSlMaxDimension;  // 1024
inline constexpr const char* kInvalidImageKey =
    "snapshot.renderer.invalid_image";
inline constexpr const char* kEncoderUnavailableKey =
    "snapshot.renderer.encoder_unavailable";
inline constexpr const char* kInvalidJ2kKey =
    "snapshot.renderer.invalid_j2k";

/* D-C662-1 pixel dimensions. A bitmap representation's
 * pixel size wins over logical size (Apple exact).
 * Defects NOT copied: (a) Apple takes the FIRST bitmap
 * rep — a multi-rep image whose first rep is a small
 * preview would size the upload from the preview;
 * Linux takes the largest valid bitmap rep. (b) Apple
 * falls back to max(rounded logical, 1), inventing a
 * 1x1 image from an empty source; Linux returns
 * nullopt for a source with no valid bitmap rep and
 * no positive logical size — an empty capture is an
 * error, never a 1x1 upload. */
struct Representation {
  int pixelsWide = 0;
  int pixelsHigh = 0;
  double logicalWidth = 0.0;
  double logicalHeight = 0.0;
};
inline std::optional<snap::Dims> pixelDimensions(
    const std::vector<Representation>& reps) {
  std::optional<snap::Dims> best;
  long long bestArea = 0;
  for (const Representation& r : reps) {
    if (r.pixelsWide > 0 && r.pixelsHigh > 0) {
      long long area =
          (long long)r.pixelsWide * r.pixelsHigh;
      if (!best || area > bestArea) {
        best = snap::Dims{r.pixelsWide, r.pixelsHigh};
        bestArea = area;
      }
    }
  }
  if (best) return best;
  for (const Representation& r : reps) {
    if (r.logicalWidth > 0.0 && r.logicalHeight > 0.0 &&
        std::isfinite(r.logicalWidth) &&
        std::isfinite(r.logicalHeight)) {
      return snap::Dims{
          std::max((int)std::lround(r.logicalWidth), 1),
          std::max((int)std::lround(r.logicalHeight), 1)};
    }
  }
  return std::nullopt;
}

/* D-C662-2 existing-codestream extraction. Asset
 * upload first tries to lift the J2K codestream out
 * of a JP2 container unchanged (Apple exact: no
 * re-encode, no quality loss); only if there is no
 * codestream does the platform decoder run, and a
 * payload neither path accepts is invalid. JP2 boxes
 * are length(4 BE)+type(4); length 1 means a 64-bit
 * XLBox follows, length 0 means the box runs to EOF.
 * The contiguous codestream box type is "jp2c". A raw
 * codestream (SOC+SIZ) is already what upload wants
 * and passes through. Malformed box walks (truncated
 * header, length smaller than its header, length past
 * EOF) extract nothing rather than guessing. */
inline uint32_t readBe32(const uint8_t* p) {
  return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) |
         ((uint32_t)p[2] << 8) | (uint32_t)p[3];
}
inline std::optional<std::vector<uint8_t>>
extractJ2kCodestream(const uint8_t* b, std::size_t n) {
  if (!b || n < 4) return std::nullopt;
  if (snap::isJ2cCodestream(b, n))
    return std::vector<uint8_t>(b, b + n);
  std::size_t off = 0;
  while (off + 8 <= n) {
    uint32_t len32 = readBe32(b + off);
    const uint8_t* type = b + off + 4;
    std::size_t header = 8;
    uint64_t boxLen = len32;
    if (len32 == 1) {
      if (off + 16 > n) return std::nullopt;
      boxLen = ((uint64_t)readBe32(b + off + 8) << 32) |
               readBe32(b + off + 12);
      header = 16;
    } else if (len32 == 0) {
      boxLen = n - off;
    }
    if (boxLen < header || boxLen > n - off)
      return std::nullopt;
    bool isJp2c = type[0] == 'j' && type[1] == 'p' &&
                  type[2] == '2' && type[3] == 'c';
    if (isJp2c) {
      const uint8_t* payload = b + off + header;
      std::size_t payloadLen = (std::size_t)boxLen - header;
      if (!snap::isJ2cCodestream(payload, payloadLen))
        return std::nullopt;
      return std::vector<uint8_t>(payload,
                                  payload + payloadLen);
    }
    off += (std::size_t)boxLen;
  }
  return std::nullopt;
}
inline std::optional<std::vector<uint8_t>>
extractJ2kCodestream(const std::vector<uint8_t>& bytes) {
  return extractJ2kCodestream(bytes.data(), bytes.size());
}

/* SIZ segment dimensions: SOC(FF4F) SIZ(FF51)
 * Lsiz(2) Rsiz(2) Xsiz(4) Ysiz(4) XOsiz(4) YOsiz(4)
 * ... Image width is Xsiz-XOsiz, height Ysiz-YOsiz.
 * Lsiz counts itself and the segment body but not
 * the marker; a segment claiming bytes past the
 * buffer, or offsets at/past the far edge, is
 * invalid rather than clamped. */
inline std::optional<snap::Dims> sizDimensions(
    const uint8_t* b, std::size_t n) {
  if (!snap::isJ2cCodestream(b, n) || n < 4 + 2 + 36)
    return std::nullopt;
  uint32_t lsiz = ((uint32_t)b[4] << 8) | b[5];
  if (lsiz < 38 || 4 + lsiz > n) return std::nullopt;
  uint32_t xsiz = readBe32(b + 8);
  uint32_t ysiz = readBe32(b + 12);
  uint32_t xosiz = readBe32(b + 16);
  uint32_t yosiz = readBe32(b + 20);
  if (xosiz >= xsiz || yosiz >= ysiz) return std::nullopt;
  uint32_t w = xsiz - xosiz, h = ysiz - yosiz;
  if (w > 0x7fffffffu || h > 0x7fffffffu)
    return std::nullopt;
  return snap::Dims{(int)w, (int)h};
}
/* Encoded-payload validation (Apple
 * isValidJ2kPayload): codestream markers, SIZ dims
 * exactly the planned upload dims, each axis a power
 * of two within the SL ceiling. A payload at other
 * dimensions is rejected, never uploaded hoping the
 * grid rescales it. */
inline bool isValidJ2kPayload(const uint8_t* b,
                              std::size_t n, int width,
                              int height) {
  auto dims = sizDimensions(b, n);
  return dims && dims->w == width && dims->h == height &&
         snap::isPot(width) && snap::isPot(height) &&
         width <= kMaxUploadDimension &&
         height <= kMaxUploadDimension;
}

enum class DecodeVerdict {
  UseExistingCodestream,
  DecodePlatformImage,
  InvalidImagePayload
};
/* Decode order (Apple exact): existing codestream
 * first — but an extracted codestream whose SIZ does
 * not parse is invalid, not silently handed to the
 * platform decoder; then platform decode (QImageReader
 * on Linux) when it claims the format; else invalid. */
inline DecodeVerdict decodePlan(
    const std::vector<uint8_t>& bytes,
    bool platformCanDecode) {
  auto existing = extractJ2kCodestream(bytes);
  if (existing) {
    return sizDimensions(existing->data(),
                         existing->size())
               ? DecodeVerdict::UseExistingCodestream
               : DecodeVerdict::InvalidImagePayload;
  }
  return platformCanDecode
             ? DecodeVerdict::DecodePlatformImage
             : DecodeVerdict::InvalidImagePayload;
}

/* D-C662-3 encode plan. Upload dims are c492's
 * j2kDimensions (POT, <=1024) from PIXEL dims.
 * Framing rects are top-left (QPainter native; the
 * flipped CTM is an AppKit-only need): Crop takes the
 * centred source rect into the full target, Fit
 * places the whole source centred on a black fill.
 * Encoder absence is its own verdict: Qt's jpeg2000
 * plugin is optional, and "no encoder installed" must
 * never be reported as "your image is invalid", nor
 * faked by uploading JPEG/PNG bytes as .j2c. */
enum class EncodeVerdict {
  Ready,
  InvalidSource,
  EncoderUnavailable
};
struct EncodePlan {
  EncodeVerdict verdict = EncodeVerdict::InvalidSource;
  snap::Dims upload{0, 0};
  snap::Rect sourceRect{0, 0, 0, 0};
  snap::Rect destRect{0, 0, 0, 0};
  bool blackFill = false;
  int qualityPercent = kJ2kQualityPercent;
  const char* errorKey = kInvalidImageKey;
};
inline EncodePlan encodePlan(snap::Dims source,
                             snap::Resolution resolution,
                             snap::Framing framing,
                             bool encoderAvailable) {
  EncodePlan plan;
  if (source.w <= 0 || source.h <= 0) return plan;
  if (!encoderAvailable) {
    plan.verdict = EncodeVerdict::EncoderUnavailable;
    plan.errorKey = kEncoderUnavailableKey;
    return plan;
  }
  plan.upload = snap::j2kDimensions(source.w, source.h,
                                    resolution);
  if (framing == snap::Framing::Crop) {
    auto crop = snap::centerCrop(source.w, source.h,
                                 plan.upload.w,
                                 plan.upload.h);
    plan.sourceRect =
        crop ? *crop
             : snap::Rect{0, 0, source.w, source.h};
    plan.destRect = {0, 0, plan.upload.w, plan.upload.h};
    plan.blackFill = false;
  } else {
    auto fit = snap::fitPlacement(source.w, source.h,
                                  plan.upload.w,
                                  plan.upload.h);
    plan.sourceRect = {0, 0, source.w, source.h};
    plan.destRect =
        fit ? *fit
            : snap::Rect{0, 0, plan.upload.w,
                         plan.upload.h};
    plan.blackFill = true;
  }
  plan.verdict = EncodeVerdict::Ready;
  plan.errorKey = "";
  return plan;
}
/* Post-encode gate: only a Ready plan whose bytes
 * validate at the planned dims may proceed to the
 * c492 quote/confirm flow. */
inline bool encodedPayloadAccepted(
    const EncodePlan& plan, const uint8_t* b,
    std::size_t n) {
  return plan.verdict == EncodeVerdict::Ready &&
         isValidJ2kPayload(b, n, plan.upload.w,
                           plan.upload.h);
}

/* D-C662-4 catalogue + no-fake boundary. Error keys
 * carry source text; unknown keys are empty, never
 * the key echoed as prose. The iOS snapshot sheet /
 * Photos saver are not faked on Linux: the desktop
 * surface is c492's non-modal dialog + XDG Pictures,
 * and this renderer policy serves the asset-upload
 * path whether or not that dialog exists. */
inline const char* errorSourceText(const std::string& key) {
  if (key == kInvalidImageKey)
    return "That image could not be read.";
  if (key == kEncoderUnavailableKey)
    return "JPEG 2000 encoding is not available on "
           "this system.";
  if (key == kInvalidJ2kKey)
    return "The encoded image was not valid JPEG 2000.";
  return "";
}
inline bool snapshotRendererOk662() {
  std::vector<Representation> reps = {
      {512, 512, 1024.0, 1024.0},
      {2048, 1024, 1024.0, 512.0}};
  auto dims = pixelDimensions(reps);
  if (!dims || dims->w != 2048 || dims->h != 1024)
    return false;
  if (pixelDimensions({})) return false;
  auto plan = encodePlan(*dims, snap::Resolution::Native,
                         snap::Framing::Crop, true);
  if (plan.verdict != EncodeVerdict::Ready ||
      plan.upload.w != 1024 || plan.upload.h != 512)
    return false;
  auto noEncoder = encodePlan(
      *dims, snap::Resolution::Native,
      snap::Framing::Crop, false);
  return noEncoder.verdict ==
             EncodeVerdict::EncoderUnavailable &&
         std::string(noEncoder.errorKey) ==
             kEncoderUnavailableKey;
}

}  // namespace linkpoint::snapshotrenderer
