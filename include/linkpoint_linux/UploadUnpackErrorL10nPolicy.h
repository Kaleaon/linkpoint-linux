/* UploadUnpackErrorL10nPolicy - c832.
 * Origin: newest Android
 * b5e0d8df..20c62856 = 2 commits:
 * 7f9ab7a9 localize image upload
 * decode errors (3 commerce_
 * upload_error_* keys x11, picked-
 * URI + captured-image ingestion)
 * and 20c62856 localize task-item
 * copy result reasons (4 unpack_
 * copy_* keys x11, BoxUnpack
 * Coordinator reasons become
 * UiText resolved by the sheet).
 * Linux gap grep-verified: neither
 * key set exists in this tree; no
 * upload-decode or unpack-copy
 * error policy.
 * Translated to Linux parameters:
 * Qt6 desktop upload dialog parse-
 * error notice + build-studio
 * status line (mouse+keyboard,
 * multi-window), stable unlocal-
 * ized objectNames, AT-SPI polite
 * status announcement, Filament
 * Vulkan over base linuxX64/
 * linuxArm64 C ABI. No Compose/
 * UiText parameter copied.
 *
 * D-C832-1 upload decode: empty/
 *   unreadable selected file ->
 *   plain selected_file_empty
 *   label (no conversion); open
 *   failure -> open_image_file
 *   template, decode failure
 *   (bad bounds or null bitmap,
 *   either ingestion path) ->
 *   decode_image_file template;
 *   each template exactly one
 *   %1$s = file name verbatim,
 *   single-pass (a name containing
 *   "%1$s" stays verbatim). Blank
 *   file name is invalid, never
 *   rendered as empty quotes.
 *   Production callers must pass
 *   localized labels; there is no
 *   English default label.
 * D-C832-2 unpack copy: NOT_OWNER
 *   -> PermissionDenied/no_
 *   permission; NO_COPY_PERMISSION
 *   -> PermissionDenied/no_copy_
 *   permission; delivery fetch
 *   failed -> Error/delivery_
 *   unverified; not arrived before
 *   timeout -> Unconfirmed/not_
 *   arrived_timeout. Each reason
 *   template exactly one %1$s =
 *   item name verbatim single-pass;
 *   blank item name invalid. The
 *   outcome kind travels with the
 *   reason; a reason is never
 *   flattened to a bare string at
 *   the coordinator seam.
 * D-C832-3 keys: 7 keys x11 KEY-
 *   only sorted (commerce_upload_
 *   error_decode_image_file,
 *   _open_image_file, _selected_
 *   file_empty, unpack_copy_
 *   delivery_unverified, _no_copy_
 *   permission, _no_permission,
 *   _not_arrived_timeout). Plain
 *   label carries no conversion;
 *   malformed template (missing/
 *   duplicate/other conversion) is
 *   invalid, never half-formatted.
 *   Missing/unknown locale shows
 *   the KEY, never English.
 * D-C832-4 consumer: upload notice
 *   objectName upload_error_notice,
 *   unpack status objectName
 *   unpack_copy_status; polite
 *   AT-SPI announcement once per
 *   rendered result, never per
 *   retry tick. Counters renders/
 *   refusals; teardown refuses
 *   further renders.
 * Defects not copied: English
 * test-seam default labels reach-
 * ing production callers, blank
 * file/item name rendering empty
 * quotes, malformed template
 * throwing at format time,
 * localized objectNames.
 */
#pragma once
#include <array>
#include <optional>
#include <string>

namespace linkpoint::uploadunpackerror {

inline constexpr int kCycle = 832;
inline constexpr int kDecisions = 4;
inline constexpr int kKeyCount = 7;
inline constexpr int kLocaleCount = 11;
inline constexpr const char* kUploadObjectName =
    "upload_error_notice";
inline constexpr const char* kUnpackObjectName =
    "unpack_copy_status";

inline constexpr std::array<const char*, 11> kLocales = {
    "en", "ar", "de", "es", "fr", "it",
    "ja", "ko", "pt-rBR", "ru", "zh-rCN"};
inline constexpr std::array<const char*, 7> kKeys = {
    "commerce_upload_error_decode_image_file",
    "commerce_upload_error_open_image_file",
    "commerce_upload_error_selected_file_empty",
    "unpack_copy_delivery_unverified",
    "unpack_copy_no_copy_permission",
    "unpack_copy_no_permission",
    "unpack_copy_not_arrived_timeout"};

inline bool blank(const std::string& s) {
  for (char c : s)
    if (c != ' ' && c != '\t' && c != '\n' && c != '\r')
      return false;
  return true;
}
inline bool knownLocale(const std::string& locale) {
  for (const char* l : kLocales)
    if (locale == l) return true;
  return false;
}
inline bool validTemplate1(const std::string& t) {
  if (blank(t)) return false;
  int seen = 0;
  for (std::size_t i = 0; i < t.size(); ++i) {
    if (t[i] != '%') continue;
    if (i + 3 >= t.size() || t[i + 1] != '1' ||
        t[i + 2] != '$' || t[i + 3] != 's')
      return false;
    if (++seen > 1) return false;
    i += 3;
  }
  return seen == 1;
}
inline bool validPlain(const std::string& t) {
  return !blank(t) && t.find('%') == std::string::npos;
}
inline std::string substitute1(const std::string& t,
                               const std::string& arg) {
  std::string out;
  for (std::size_t i = 0; i < t.size();) {
    if (t[i] == '%' && i + 3 < t.size() &&
        t[i + 1] == '1' && t[i + 2] == '$' &&
        t[i + 3] == 's') {
      out += arg;
      i += 4;
    } else {
      out += t[i++];
    }
  }
  return out;
}

struct Labels {
  std::string decodeImageFile;
  std::string openImageFile;
  std::string selectedFileEmpty;
  std::string deliveryUnverified;
  std::string noCopyPermission;
  std::string noPermission;
  std::string notArrivedTimeout;
};

enum class UploadError { EmptyFile, OpenImage, DecodeImage };
enum class CopyOutcome {
  PermissionDenied,
  Error,
  Unconfirmed
};
enum class CopyReason {
  NotOwner,
  NoCopyPermission,
  DeliveryUnverified,
  NotArrivedTimeout
};

struct CopyResult {
  CopyOutcome outcome = CopyOutcome::Error;
  std::string text;
  bool valid = false;
};

class Policy {
 public:
  std::optional<std::string> uploadError(
      const std::string& locale, UploadError kind,
      const std::string& fileName, const Labels& labels) {
    if (tornDown_) { ++refusals_; return std::nullopt; }
    const int keyIdx = kind == UploadError::DecodeImage ? 0
                       : kind == UploadError::OpenImage ? 1
                                                        : 2;
    if (kind != UploadError::EmptyFile && blank(fileName)) {
      ++refusals_; return std::nullopt;
    }
    if (!knownLocale(locale)) {
      ++renders_; return std::string(kKeys[keyIdx]);
    }
    std::string out;
    switch (kind) {
      case UploadError::EmptyFile:
        if (!validPlain(labels.selectedFileEmpty)) {
          ++refusals_; return std::nullopt;
        }
        out = labels.selectedFileEmpty;
        break;
      case UploadError::OpenImage:
        if (!validTemplate1(labels.openImageFile)) {
          ++refusals_; return std::nullopt;
        }
        out = substitute1(labels.openImageFile, fileName);
        break;
      case UploadError::DecodeImage:
        if (!validTemplate1(labels.decodeImageFile)) {
          ++refusals_; return std::nullopt;
        }
        out = substitute1(labels.decodeImageFile, fileName);
        break;
    }
    ++renders_;
    return out;
  }

  CopyResult copyResult(const std::string& locale,
                        CopyReason reason,
                        const std::string& itemName,
                        const Labels& labels) {
    if (tornDown_ || blank(itemName)) {
      ++refusals_; return {};
    }
    CopyResult r;
    int keyIdx = 3;
    const std::string* tmpl = &labels.deliveryUnverified;
    switch (reason) {
      case CopyReason::NotOwner:
        r.outcome = CopyOutcome::PermissionDenied;
        keyIdx = 5; tmpl = &labels.noPermission;
        break;
      case CopyReason::NoCopyPermission:
        r.outcome = CopyOutcome::PermissionDenied;
        keyIdx = 4; tmpl = &labels.noCopyPermission;
        break;
      case CopyReason::DeliveryUnverified:
        r.outcome = CopyOutcome::Error;
        keyIdx = 3; tmpl = &labels.deliveryUnverified;
        break;
      case CopyReason::NotArrivedTimeout:
        r.outcome = CopyOutcome::Unconfirmed;
        keyIdx = 6; tmpl = &labels.notArrivedTimeout;
        break;
    }
    if (!knownLocale(locale)) {
      r.text = kKeys[keyIdx];
      r.valid = true; ++renders_; return r;
    }
    if (!validTemplate1(*tmpl)) {
      ++refusals_; return {};
    }
    r.text = substitute1(*tmpl, itemName);
    r.valid = true;
    ++renders_;
    return r;
  }

  void teardown() { tornDown_ = true; }
  bool tornDown() const { return tornDown_; }
  int renders() const { return renders_; }
  int refusals() const { return refusals_; }

 private:
  bool tornDown_ = false;
  int renders_ = 0;
  int refusals_ = 0;
};

inline bool uploadUnpackErrorOk832() {
  return kCycle == 832 && kDecisions == 4 &&
         kKeyCount == 7 && kLocaleCount == 11;
}

}  // namespace linkpoint::uploadunpackerror
