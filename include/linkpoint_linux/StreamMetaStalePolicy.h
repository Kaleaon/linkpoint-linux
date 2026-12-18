/* StreamMetaStalePolicy — mirror
 * cycle 756. Origin: Android 0e41149a
 * "Clear stale stream metadata on
 * fallback candidate and empty ICY
 * title": openCurrentCandidate kept
 * the previous endpoint's nowPlaying,
 * station and bitrate when playback
 * fell through to a fallback URL, so
 * the parcel audio banner could show
 * another station's track until (or
 * unless) the new endpoint sent ICY
 * metadata; a same-endpoint reconnect
 * kept the pre-outage track; an empty
 * ICY StreamTitle was ignored, leaving
 * the last track up. Linux had no
 * stream-metadata policy (grep: no
 * StreamMeta/forCandidate/ICY).
 * Translated, not copied: Qt6 desktop
 * mouse+keyboard, multi-window banner
 * panes over base linuxX64/linuxArm64
 * C ABI. Track/station are station
 * data, never shell literals. No
 * protocol behaviour invented.
 *
 * D-C756-1 candidate transition:
 *   forCandidate(meta, url, reopening)
 *   — a different candidate URL is a
 *   different endpoint: fresh meta
 *   carrying only resolvedUrl=url,
 *   nowPlaying/station/bitrate cleared.
 *   Same URL + reopening (a player
 *   existed): drop nowPlaying only,
 *   keep station/bitrate. Same URL,
 *   not reopening (first candidate):
 *   identity — the probe-discovered
 *   station resolvedUrl already names
 *   is kept. URL compare is exact
 *   text (a trailing-slash variant is
 *   a different endpoint, as Android).
 * D-C756-2 ICY title: withIcyTitle
 *   trims the raw StreamTitle; empty,
 *   whitespace-only or absent title is
 *   the explicit nothing-playing
 *   update and clears nowPlaying only
 *   (station/bitrate/url untouched).
 *   A non-empty title sets the trimmed
 *   track, everything else untouched.
 * D-C756-3 no-change identity +
 *   classify: every transition reports
 *   outcome + changed, so the Qt
 *   banner model resets only on a real
 *   change (first candidate, re-setting
 *   the same trimmed title, clearing
 *   an already-clear track are
 *   changed=false). A blank candidate
 *   URL is refused unchanged (the
 *   Android caller guarantees a
 *   candidate; the desktop shell never
 *   blanks a live banner on a bad
 *   feed value).
 * D-C756-4 consumer: Qt objectName +
 *   localization KEY only, polite
 *   AT-SPI, no focus steal; counters
 *   fallbackCleared/reopenDropped/
 *   firstKept/icySet/icyCleared/
 *   invalid/unchanged; teardown
 *   clears and refuses more.
 * Defects not copied: previous
 * endpoint's track/station/bitrate
 * surviving a fallback, pre-outage
 * track surviving a reconnect, empty
 * StreamTitle ignored, spurious
 * banner reset on no-change, blank
 * candidate blanking the banner,
 * English literal labels.
 */
#pragma once
#include <cstdint>
#include <optional>
#include <string>

namespace linkpoint::streammeta {

inline constexpr int kCycle = 756;
inline constexpr int kDecisions = 4;
inline constexpr const char* kStatusObjectName =
    "stream_meta_status";
inline constexpr const char* kStatusKey =
    "shell.stream.meta_status";

struct Meta {
  std::optional<std::string> nowPlaying;
  std::optional<std::string> station;
  std::string resolvedUrl;
  std::optional<int> bitrateKbps;
  bool operator==(const Meta& o) const {
    return nowPlaying == o.nowPlaying &&
           station == o.station &&
           resolvedUrl == o.resolvedUrl &&
           bitrateKbps == o.bitrateKbps;
  }
  bool operator!=(const Meta& o) const {
    return !(*this == o);
  }
};

/* Trim ASCII whitespace plus the UTF-8
 * NBSP (C2 A0) and ideographic space
 * (E3 80 80) a station may pad with;
 * interior bytes are never touched. */
inline std::string trimTitle(const std::string& raw) {
  std::size_t b = 0, e = raw.size();
  auto lead = [&](std::size_t& n) {
    if (b >= e) return false;
    char c = raw[b];
    if (c == ' ' || c == '\t' || c == '\r' ||
        c == '\n' || c == '\f' || c == '\v') {
      n = 1;
      return true;
    }
    if (e - b >= 2 &&
        (unsigned char)raw[b] == 0xC2 &&
        (unsigned char)raw[b + 1] == 0xA0) {
      n = 2;
      return true;
    }
    if (e - b >= 3 &&
        (unsigned char)raw[b] == 0xE3 &&
        (unsigned char)raw[b + 1] == 0x80 &&
        (unsigned char)raw[b + 2] == 0x80) {
      n = 3;
      return true;
    }
    return false;
  };
  std::size_t n = 0;
  while (lead(n)) b += n;
  while (e > b) {
    char c = raw[e - 1];
    if (c == ' ' || c == '\t' || c == '\r' ||
        c == '\n' || c == '\f' || c == '\v') {
      --e;
      continue;
    }
    if (e - b >= 2 &&
        (unsigned char)raw[e - 2] == 0xC2 &&
        (unsigned char)raw[e - 1] == 0xA0) {
      e -= 2;
      continue;
    }
    if (e - b >= 3 &&
        (unsigned char)raw[e - 3] == 0xE3 &&
        (unsigned char)raw[e - 2] == 0x80 &&
        (unsigned char)raw[e - 1] == 0x80) {
      e -= 3;
      continue;
    }
    break;
  }
  return raw.substr(b, e - b);
}

enum class Outcome {
  kFirstKept,
  kFallbackCleared,
  kReopenTrackDropped,
  kIcyTitleSet,
  kIcyTitleCleared,
  kInvalidUrl,
};

struct Result {
  Meta meta;
  Outcome outcome = Outcome::kFirstKept;
  bool changed = false;
};

/* D-C756-1/3: metadata to carry into
 * opening url as the current candidate. */
inline Result forCandidate(const Meta& meta,
                           const std::string& url,
                           bool reopening) {
  Result r;
  r.meta = meta;
  if (trimTitle(url).empty()) {
    r.outcome = Outcome::kInvalidUrl;
    return r;
  }
  if (url != meta.resolvedUrl) {
    r.meta = Meta{};
    r.meta.resolvedUrl = url;
    r.outcome = Outcome::kFallbackCleared;
  } else if (reopening) {
    r.meta.nowPlaying.reset();
    r.outcome = Outcome::kReopenTrackDropped;
  } else {
    r.outcome = Outcome::kFirstKept;
  }
  r.changed = r.meta != meta;
  return r;
}

/* D-C756-2/3: apply one ICY StreamTitle
 * update; absent (nullopt) clears too. */
inline Result withIcyTitle(
    const Meta& meta,
    const std::optional<std::string>& rawTitle) {
  Result r;
  r.meta = meta;
  std::string title =
      rawTitle ? trimTitle(*rawTitle) : std::string();
  if (title.empty()) {
    r.meta.nowPlaying.reset();
    r.outcome = Outcome::kIcyTitleCleared;
  } else {
    r.meta.nowPlaying = title;
    r.outcome = Outcome::kIcyTitleSet;
  }
  r.changed = r.meta != meta;
  return r;
}

inline bool streamMetaOk756() {
  return kCycle == 756 && kDecisions == 4;
}

class Policy {
 public:
  bool onCandidate(const Meta& meta,
                   const std::string& url,
                   bool reopening, Result* out) {
    if (tornDown_ || !out) return false;
    *out = forCandidate(meta, url, reopening);
    return count(*out);
  }
  bool onIcyTitle(
      const Meta& meta,
      const std::optional<std::string>& rawTitle,
      Result* out) {
    if (tornDown_ || !out) return false;
    *out = withIcyTitle(meta, rawTitle);
    return count(*out);
  }
  int64_t fallbackCleared() const {
    return fallbackCleared_;
  }
  int64_t reopenDropped() const {
    return reopenDropped_;
  }
  int64_t firstKept() const { return firstKept_; }
  int64_t icySet() const { return icySet_; }
  int64_t icyCleared() const { return icyCleared_; }
  int64_t invalid() const { return invalid_; }
  int64_t unchanged() const { return unchanged_; }
  bool tornDown() const { return tornDown_; }
  std::string status() const {
    return tornDown_ ? "torn_down" : kStatusKey;
  }
  void teardown() {
    fallbackCleared_ = reopenDropped_ = firstKept_ =
        icySet_ = icyCleared_ = invalid_ =
            unchanged_ = 0;
    tornDown_ = true;
  }

 private:
  bool count(const Result& r) {
    switch (r.outcome) {
      case Outcome::kFirstKept: ++firstKept_; break;
      case Outcome::kFallbackCleared:
        ++fallbackCleared_;
        break;
      case Outcome::kReopenTrackDropped:
        ++reopenDropped_;
        break;
      case Outcome::kIcyTitleSet: ++icySet_; break;
      case Outcome::kIcyTitleCleared:
        ++icyCleared_;
        break;
      case Outcome::kInvalidUrl: ++invalid_; break;
    }
    if (!r.changed) ++unchanged_;
    return true;
  }
  bool tornDown_ = false;
  int64_t fallbackCleared_ = 0, reopenDropped_ = 0;
  int64_t firstKept_ = 0, icySet_ = 0;
  int64_t icyCleared_ = 0, invalid_ = 0;
  int64_t unchanged_ = 0;
};

}  // namespace linkpoint::streammeta
