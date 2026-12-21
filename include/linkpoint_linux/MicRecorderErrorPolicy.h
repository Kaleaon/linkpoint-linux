/* MicRecorderErrorPolicy - c845.
 * Origin: Android 6049d9a1 (in
 * a708fd60..1436e802) "fix(i18n):
 * stop raw mic recorder exception
 * messages reaching the UI".
 * capture/playback loops threw plain
 * IllegalStateException carrying
 * already-localized messages, and
 * recovery sites surfaced err.message
 * for ANY error, so raw platform
 * exception text (unlocalized,
 * possibly path/device detail) could
 * reach the dialog. Now loop failures
 * are MicRecorderLocalizedException,
 * recovery preserves only that typed
 * localizedReason, everything else
 * falls back to upload_mic_unavailable
 * (record/playback) and the encode
 * failure always renders
 * upload_mic_encode_failed.
 * Linux gap grep-verified: no
 * upload_mic_* key and no typed mic
 * error contract in tree (c820
 * MicProgressPost is progress only).
 * Translated to Linux parameters:
 * Qt6 desktop mic-recorder QDialog
 * (mouse+keyboard, resizable), stable
 * unlocalized objectName, assertive
 * AT-SPI error announcement, base
 * linuxX64/linuxArm64 C ABI. No
 * Compose/AudioRecord surface copied;
 * device plumbing is the Qt
 * Multimedia mount's concern (U-66).
 *
 * D-C845-1 typed production: the four
 *   loop failure sites (capture read
 *   error, empty capture, playback
 *   not-initialized, playback write
 *   error) produce a typed localized
 *   error carrying the caller-resolved
 *   reason verbatim; a blank or
 *   '%'-bearing reason is refused
 *   whole (no conversion in these
 *   messages), never a raw fallback.
 * D-C845-2 recovery suppression: at
 *   record/playback recovery, a typed
 *   localized error renders its reason
 *   unchanged; any raw error renders
 *   ONLY the caller-resolved
 *   upload_mic_unavailable label --
 *   its message is never consulted,
 *   trimmed, or concatenated.
 *   Cancellation is never converted
 *   or rendered (refused whole).
 * D-C845-3 encode site: encode/save
 *   failure always renders the
 *   caller-resolved
 *   upload_mic_encode_failed label,
 *   whatever the error type/message.
 *   Blank label or unknown locale at
 *   either fallback shows the KEY
 *   itself, never English, never raw.
 * D-C845-4 consumer: recorder dialog
 *   error text, stable objectName
 *   mic_recorder_error, assertive
 *   AT-SPI announcement; counters
 *   produced/preserved/suppressed/
 *   encode/key-shown/refusals;
 *   teardown refuses further work.
 *   0 new keys: both upload_mic_* keys
 *   already exist x11 on Android.
 * Defects not copied: err.message
 * surfaced for arbitrary exceptions,
 * localized text in an untyped
 * exception indistinguishable from raw.
 */
#pragma once
#include <array>
#include <cstdint>
#include <cstring>
#include <optional>
#include <string>

namespace linkpoint::micrecordererror {

inline constexpr int kCycle = 845;
inline constexpr int kDecisions = 4;
inline constexpr int kKeyCount = 2;
inline constexpr int kLocaleCount = 11;
inline constexpr const char* kObjectName =
    "mic_recorder_error";
inline constexpr const char* kUnavailableKey =
    "upload_mic_unavailable";
inline constexpr const char* kEncodeFailedKey =
    "upload_mic_encode_failed";
inline constexpr std::array<const char*, 11> kLocales = {
    "en", "ar", "de", "es", "fr", "it",
    "ja", "ko", "pt-rBR", "ru", "zh-rCN"};
inline constexpr std::array<const char*, 2> kKeys = {
    kEncodeFailedKey, kUnavailableKey};

enum class LoopSite : int {
  CaptureRead = 0,
  EmptyCapture = 1,
  PlaybackInit = 2,
  PlaybackWrite = 3,
};
enum class ErrorKind : int {
  Localized = 0,
  Raw = 1,
  Cancelled = 2,
};

struct TypedError {
  ErrorKind kind;
  std::string text;  // localized reason iff Localized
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

class Policy {
 public:
  // D-C845-1: loop sites produce typed localized errors.
  std::optional<TypedError> produce(
      LoopSite, const std::string& localizedReason) {
    if (tornDown_ || blank(localizedReason) ||
        localizedReason.find('%') != std::string::npos) {
      ++refusals_;
      return std::nullopt;
    }
    ++produced_;
    return TypedError{ErrorKind::Localized, localizedReason};
  }

  // D-C845-2: recovery renders localized reason or the
  // unavailable fallback; raw text never surfaces.
  std::optional<std::string> recover(
      const std::string& locale, const TypedError& err,
      const std::string& unavailableLabel) {
    if (tornDown_ || err.kind == ErrorKind::Cancelled) {
      ++refusals_;
      return std::nullopt;
    }
    if (err.kind == ErrorKind::Localized &&
        !blank(err.text) &&
        err.text.find('%') == std::string::npos) {
      ++preserved_;
      return err.text;
    }
    ++suppressed_;
    return fallback(locale, unavailableLabel,
                    kUnavailableKey);
  }

  // D-C845-3: encode failure always the encode key label.
  std::optional<std::string> encodeFailure(
      const std::string& locale, const TypedError& err,
      const std::string& encodeLabel) {
    if (tornDown_ || err.kind == ErrorKind::Cancelled) {
      ++refusals_;
      return std::nullopt;
    }
    ++encodeRenders_;
    if (err.kind == ErrorKind::Raw) ++suppressed_;
    return fallback(locale, encodeLabel, kEncodeFailedKey);
  }

  void teardown() { tornDown_ = true; }
  int produced() const { return produced_; }
  int preserved() const { return preserved_; }
  int suppressed() const { return suppressed_; }
  int encodeRenders() const { return encodeRenders_; }
  int keyShown() const { return keyShown_; }
  int refusals() const { return refusals_; }

 private:
  std::string fallback(const std::string& locale,
                       const std::string& label,
                       const char* key) {
    if (!knownLocale(locale) || blank(label) ||
        label.find('%') != std::string::npos) {
      ++keyShown_;
      return key;
    }
    return label;
  }
  bool tornDown_ = false;
  int produced_ = 0, preserved_ = 0, suppressed_ = 0;
  int encodeRenders_ = 0, keyShown_ = 0, refusals_ = 0;
};

inline bool micRecorderErrorOk845() {
  Policy p;
  const std::string de = "Mikrofon nicht verfuegbar";
  auto e1 = p.produce(LoopSite::CaptureRead, de);
  auto e2 = p.produce(LoopSite::EmptyCapture, de);
  auto e3 = p.produce(LoopSite::PlaybackInit, de);
  auto e4 = p.produce(LoopSite::PlaybackWrite, de);
  auto badBlank = p.produce(LoopSite::CaptureRead, "  ");
  auto badPct = p.produce(LoopSite::CaptureRead, "x %1$s");
  auto kept = e1 ? p.recover("de", *e1, "unused")
                 : std::nullopt;
  TypedError raw{ErrorKind::Raw,
                 "AudioRecord /dev/snd raw boom"};
  auto suppressed = p.recover("de", raw, de);
  auto blankLabel = p.recover("de", raw, " ");
  auto unknown = p.recover("xx", raw, de);
  TypedError cancelled{ErrorKind::Cancelled, ""};
  auto canc = p.recover("de", cancelled, de);
  auto encRaw = p.encodeFailure("de", raw, "Kodierung fehlgeschlagen");
  auto encLoc = e2 ? p.encodeFailure("de", *e2, "Kodierung fehlgeschlagen")
                   : std::nullopt;
  const int pr = p.produced(), pv = p.preserved(),
            sp = p.suppressed(), en = p.encodeRenders(),
            ks = p.keyShown(), rf = p.refusals();
  p.teardown();
  auto after = p.recover("de", raw, de);
  return kCycle == 845 && kDecisions == 4 &&
         kKeyCount == 2 && kLocaleCount == 11 &&
         std::strcmp(kKeys[0], kEncodeFailedKey) == 0 &&
         std::strcmp(kKeys[1], kUnavailableKey) == 0 &&
         e1 && e2 && e3 && e4 && !badBlank && !badPct &&
         kept && *kept == de && suppressed &&
         *suppressed == de &&
         suppressed->find("raw boom") == std::string::npos &&
         blankLabel && *blankLabel == kUnavailableKey &&
         unknown && *unknown == kUnavailableKey && !canc &&
         encRaw && *encRaw == "Kodierung fehlgeschlagen" &&
         encLoc && *encLoc == "Kodierung fehlgeschlagen" &&
         pr == 4 && pv == 1 && sp == 4 && en == 2 &&
         ks == 2 && rf == 3 && !after;
}

}  // namespace linkpoint::micrecordererror
