/* CameraDecodeFailureL10nPolicy - c844.
 * Origin: Android
 * cd66523e3bd0f933a42d287827df21178713ed9b
 * "feat(i18n): localized camera
 * capture decode-failure message".
 * decodeAndCropCapturedJpeg threw a
 * hardcoded English "Failed to decode
 * captured frame"; both capture paths
 * surface err.message directly in the
 * dialog, so non-English users saw
 * English. The helper now takes a
 * decodeFailureMessage parameter
 * (English default kept as the test
 * seam) and both in-dialog call sites
 * pass the new
 * upload_camera_decode_failed key,
 * all 11 locales, sorted, English
 * byte-identical to the old message.
 * Linux gap grep-verified: no
 * upload_camera_* key, no captured-
 * frame message, no camera-capture
 * decode surface in include/src/docs/
 * tools. Distinct from the c832 file-
 * decode error
 * commerce_upload_error_decode_image_
 * file (%1$s filename template): a
 * camera frame has no filename and
 * the two messages never substitute
 * for each other.
 * Translated to Linux parameters:
 * Qt6 desktop camera-capture QDialog
 * (mouse+keyboard, resizable multi-
 * window), stable unlocalized
 * objectName, assertive AT-SPI error
 * announcement, Filament Vulkan over
 * base linuxX64/linuxArm64 C ABI. No
 * Compose/CameraX surface copied;
 * capture device plumbing is the Qt
 * Multimedia mount's concern (U-66).
 *
 * D-C844-1 catalogue: 1 key x11
 *   KEY-only (upload_camera_decode_
 *   failed, sorted among the existing
 *   upload_camera_* keys between
 *   upload_camera_capturing and
 *   upload_camera_dialog_title). No
 *   conversion in the message; a
 *   resolved label carrying '%' is
 *   malformed and refused whole,
 *   never half-formatted. No English
 *   production default.
 * D-C844-2 failure semantics: the
 *   message renders ONLY when the
 *   bounded decoder returns no image
 *   for the captured frame (Android:
 *   decodeByteArray null -> error).
 *   Decode success, crop/scale
 *   failure, and capture/encode
 *   failure are different outcomes
 *   and never render this message.
 *   Both Android call sites (session-
 *   binder path and in-dialog path)
 *   pass the same key; the path is
 *   recorded for counters, never
 *   changes the text.
 * D-C844-3 label injection + seam:
 *   the caller supplies the resolved
 *   label; a blank label or unknown
 *   locale shows the KEY itself
 *   (never an empty error, never an
 *   English fallback). A non-blank
 *   label renders verbatim,
 *   untrimmed. englishSeam reproduces
 *   the historical English for
 *   tests/logs only, byte-identical
 *   to the pre-c844 hardcoded throw,
 *   never as the consumer default.
 * D-C844-4 consumer: capture dialog
 *   error text, stable objectName
 *   upload_camera_decode_error,
 *   assertive AT-SPI announcement
 *   (the dialog surfaces the message
 *   directly, as Android does);
 *   counters renders/refusals/key-
 *   shown per path; teardown refuses.
 * Defects not copied: hardcoded
 * English throw surfaced verbatim in
 * a localized dialog, blank resolved
 * label rendered as an empty error,
 * file-decode template reused for a
 * nameless camera frame.
 */
#pragma once
#include <array>
#include <cstdint>
#include <cstring>
#include <optional>
#include <string>

namespace linkpoint::cameradecodefailure {

inline constexpr int kCycle = 844;
inline constexpr int kDecisions = 4;
inline constexpr int kKeyCount = 1;
inline constexpr int kLocaleCount = 11;
inline constexpr const char* kObjectName =
    "upload_camera_decode_error";
inline constexpr const char* kKey =
    "upload_camera_decode_failed";
// The c832 file-decode key this message must never
// substitute for (and vice versa).
inline constexpr const char* kFileDecodeKey =
    "commerce_upload_error_decode_image_file";

inline constexpr std::array<const char*, 11> kLocales = {
    "en", "ar", "de", "es", "fr", "it",
    "ja", "ko", "pt-rBR", "ru", "zh-rCN"};
inline constexpr std::array<const char*, 1> kKeys = {kKey};

// The two Android call sites that pass the key.
enum class CapturePath : int {
  SessionBinder = 0,
  InDialog = 1,
};
// Only DecodeFailed renders the message.
enum class Outcome : int {
  DecodeFailed = 0,
  DecodeSucceeded = 1,
  CropScaleFailed = 2,
  CaptureOrEncodeFailed = 3,
};

inline bool blank(const std::string& s) {
  return s.find_first_not_of(" \t\r\n\f\v") ==
         std::string::npos;
}
inline bool knownLocale(const std::string& locale) {
  for (const char* l : kLocales)
    if (locale == l) return true;
  return false;
}
// Historical English, test/log seam only; byte-identical
// to the pre-c844 hardcoded throw.
inline const char* englishSeam() {
  return "Failed to decode captured frame";
}

class Policy {
 public:
  // label is the caller-resolved kKey value. Renders
  // only for Outcome::DecodeFailed; any other outcome
  // is refused so this message can never mask a crop,
  // capture, or encode failure.
  std::optional<std::string> render(
      const std::string& locale, CapturePath path,
      Outcome outcome, const std::string& label) {
    if (tornDown_ || outcome != Outcome::DecodeFailed) {
      ++refusals_;
      return std::nullopt;
    }
    std::string out;
    if (!knownLocale(locale) || blank(label)) {
      out = kKey;
      ++keyShown_;
    } else if (label.find('%') != std::string::npos) {
      ++refusals_;
      return std::nullopt;
    } else {
      out = label;
    }
    ++renders_;
    if (path == CapturePath::SessionBinder)
      ++sessionBinderRenders_;
    else
      ++inDialogRenders_;
    return out;
  }

  void teardown() { tornDown_ = true; }
  bool tornDown() const { return tornDown_; }
  int renders() const { return renders_; }
  int refusals() const { return refusals_; }
  int keyShown() const { return keyShown_; }
  int sessionBinderRenders() const {
    return sessionBinderRenders_;
  }
  int inDialogRenders() const { return inDialogRenders_; }

 private:
  bool tornDown_ = false;
  int renders_ = 0;
  int refusals_ = 0;
  int keyShown_ = 0;
  int sessionBinderRenders_ = 0;
  int inDialogRenders_ = 0;
};

inline bool cameraDecodeFailureOk844() {
  Policy p;
  const std::string de =
      "Aufgenommenes Bild konnte nicht dekodiert werden";
  auto binder = p.render("de", CapturePath::SessionBinder,
                         Outcome::DecodeFailed, de);
  auto dialog = p.render("de", CapturePath::InDialog,
                         Outcome::DecodeFailed, de);
  // Verbatim, untrimmed.
  auto verbatim = p.render("en", CapturePath::InDialog,
                           Outcome::DecodeFailed,
                           " Failed to decode captured frame ");
  // Other outcomes never render this message.
  auto success = p.render("de", CapturePath::InDialog,
                          Outcome::DecodeSucceeded, de);
  auto crop = p.render("de", CapturePath::InDialog,
                       Outcome::CropScaleFailed, de);
  auto capture = p.render("de", CapturePath::SessionBinder,
                          Outcome::CaptureOrEncodeFailed, de);
  // Blank label / unknown locale show the KEY.
  auto blankLabel = p.render("de", CapturePath::InDialog,
                             Outcome::DecodeFailed, "  ");
  auto unknown = p.render("xx", CapturePath::InDialog,
                          Outcome::DecodeFailed, de);
  // A label carrying a conversion is malformed whole;
  // in particular the c832 file-decode template shape.
  auto malformed = p.render(
      "en", CapturePath::InDialog, Outcome::DecodeFailed,
      "Failed to decode %1$s");
  const int r = p.renders(), f = p.refusals(),
            ks = p.keyShown();
  const int sb = p.sessionBinderRenders(),
            id = p.inDialogRenders();
  p.teardown();
  auto after = p.render("de", CapturePath::InDialog,
                        Outcome::DecodeFailed, de);
  return kCycle == 844 && kDecisions == 4 &&
         kKeyCount == 1 && kLocaleCount == 11 &&
         std::strcmp(kKeys[0], kKey) == 0 &&
         std::strcmp(kKey, kFileDecodeKey) != 0 &&
         std::strcmp(englishSeam(),
                     "Failed to decode captured frame") == 0 &&
         binder && *binder == de && dialog &&
         *dialog == de && verbatim &&
         *verbatim == " Failed to decode captured frame " &&
         !success && !crop && !capture && blankLabel &&
         *blankLabel == kKey && unknown &&
         *unknown == kKey && !malformed && r == 5 &&
         f == 4 && ks == 2 && sb == 1 && id == 4 && !after;
}

}  // namespace linkpoint::cameradecodefailure
