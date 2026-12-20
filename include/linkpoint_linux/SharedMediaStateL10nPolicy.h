/* SharedMediaStateL10nPolicy — c803.
 * Origin: Android 994c3802 "i18n(media):
 * localize shared-media playback state and
 * detail rows" (exact read via gh.py, 14f).
 * Android exact: media badge and
 * ObjectDetailsSummary showed hardcoded
 * English playback states via
 * formatPlaybackState plus Media Face /
 * Media URL / Home URL / Media State detail
 * labels; a playbackStateLabelRes seam now
 * maps LOADING/PLAYING/PAUSED/STOPPED and
 * IDLE-or-null to five new
 * world_shared_media_state_* keys, three
 * new detail_* keys join them (8 new keys
 * x11 locales, sorted), reusing existing
 * world_shared_media_url_label for the
 * Media URL row and world_shared_media_
 * face_chip (%1$d) for the face value;
 * blank current/home URLs show an em dash.
 * Linux gap grep-verified: none of the 8
 * new keys, nor the 2 reused keys, existed
 * in the tree.
 * Translated to Linux parameters: Qt6
 * desktop, mouse+keyboard, multi-window,
 * Filament Vulkan over base linuxX64/
 * linuxArm64 C ABI; shared-media banner and
 * object-details panel are Qt widgets with
 * AT-SPI state, KEY contract is shared.
 *
 * D-C803-1 catalogue: exactly 10 keys,
 *   8 new x11 (detail_face, detail_home_
 *   url, detail_state, state_idle/loading/
 *   paused/playing/stopped) plus reused
 *   face_chip and url_label; KEY-only,
 *   sorted; zero format args except
 *   face_chip with %1$d exactly once; no
 *   English state/detail literal in shell.
 * D-C803-2 state seam: loading/playing/
 *   paused/stopped/idle each map to their
 *   own key; absent state (null impl) maps
 *   to idle exactly as Android; an unknown
 *   state code is invalid, never silently
 *   idle. Banner badge and detail-row
 *   state resolve the SAME key.
 * D-C803-3 detail rows in Android order:
 *   face (detail_face label, face_chip
 *   value, face index >= 0), media URL
 *   (url_label, current URL verbatim or
 *   em dash when blank), home URL
 *   (detail_home_url, verbatim or em
 *   dash), state (detail_state, state
 *   key). URLs are values only: never
 *   localized, never in the AT-SPI
 *   announcement. Caller-resolved text
 *   verbatim when non-blank; missing
 *   locale shows the KEY itself.
 * D-C803-4 consumer: stable Qt objectNames
 *   per row/state (never localized),
 *   polite AT-SPI, no focus steal on a
 *   state change; counters per state plus
 *   rows/unknown/invalid; teardown clears
 *   counters and refuses until re-created.
 * Defects not copied: hardcoded English
 * state/labels; English formatter as the
 * displayed label; banner/detail state
 * divergence; English masking a missing
 * locale; unknown state as idle; negative
 * face index; placeholder drop/dup in
 * face_chip; URL in announcement;
 * localized objectNames; focus steal.
 */
#pragma once
#include <cstdint>
#include <cstring>
#include <string>

namespace linkpoint::sharedmediastate {

inline constexpr int kCycle = 803;
inline constexpr int kDecisions = 4;
inline constexpr int kKeyCount = 10;
inline constexpr int kNewKeyCount = 8;
inline constexpr int kLocaleCount = 11;
inline constexpr const char* kDetailFaceKey =
    "world_shared_media_detail_face";
inline constexpr const char* kDetailHomeUrlKey =
    "world_shared_media_detail_home_url";
inline constexpr const char* kDetailStateKey =
    "world_shared_media_detail_state";
inline constexpr const char* kFaceChipKey =
    "world_shared_media_face_chip";
inline constexpr const char* kStateIdleKey =
    "world_shared_media_state_idle";
inline constexpr const char* kStateLoadingKey =
    "world_shared_media_state_loading";
inline constexpr const char* kStatePausedKey =
    "world_shared_media_state_paused";
inline constexpr const char* kStatePlayingKey =
    "world_shared_media_state_playing";
inline constexpr const char* kStateStoppedKey =
    "world_shared_media_state_stopped";
inline constexpr const char* kUrlLabelKey =
    "world_shared_media_url_label";
inline constexpr const char* kStatusObjectName =
    "shared_media_state_l10n_status";
inline constexpr const char* kStatusKey =
    "shell.shared_media_state.l10n_status";
inline constexpr const char* kUnknownKey =
    "shared_media_state_l10n_unknown_key";
inline constexpr const char* kBlankUrlValue =
    "\xE2\x80\x94"; /* em dash, Android exact */

enum class State : int {
  kIdle = 0, kLoading = 1, kPaused = 2,
  kPlaying = 3, kStopped = 4
};
enum class Row : int {
  kFace = 0, kMediaUrl = 1, kHomeUrl = 2,
  kState = 3
};

inline bool isKnownKey(const char* key) {
  if (!key) return false;
  const char* keys[] = {
      kDetailFaceKey, kDetailHomeUrlKey,
      kDetailStateKey, kFaceChipKey,
      kStateIdleKey, kStateLoadingKey,
      kStatePausedKey, kStatePlayingKey,
      kStateStoppedKey, kUrlLabelKey};
  for (const char* k : keys)
    if (std::strcmp(key, k) == 0) return true;
  return false;
}
inline const char* keyFor(State s) {
  switch (s) {
    case State::kIdle: return kStateIdleKey;
    case State::kLoading: return kStateLoadingKey;
    case State::kPaused: return kStatePausedKey;
    case State::kPlaying: return kStatePlayingKey;
    case State::kStopped: return kStateStoppedKey;
  }
  return kUnknownKey;
}
inline const char* labelKeyFor(Row r) {
  switch (r) {
    case Row::kFace: return kDetailFaceKey;
    case Row::kMediaUrl: return kUrlLabelKey;
    case Row::kHomeUrl: return kDetailHomeUrlKey;
    case Row::kState: return kDetailStateKey;
  }
  return kUnknownKey;
}
/* D-C803-4: stable, never localized. */
inline const char* objectNameFor(Row r) {
  switch (r) {
    case Row::kFace: return "shared_media_detail_face";
    case Row::kMediaUrl:
      return "shared_media_detail_media_url";
    case Row::kHomeUrl:
      return "shared_media_detail_home_url";
    case Row::kState:
      return "shared_media_detail_state";
  }
  return "shared_media_detail_unknown";
}

inline bool blank(const std::string& s) {
  for (char c : s)
    if (c != ' ' && c != '\t' && c != '\r' &&
        c != '\n' && c != '\f' && c != '\v')
      return false;
  return true;
}

struct Label {
  std::string text;
  const char* key = kStateIdleKey;
  State state = State::kIdle;
  bool valid = true;
  bool keyShown = false; /* locale missing */
};

/* D-C803-2/3: one resolution shared by the
 * banner badge and the detail state row. */
inline Label resolveState(State s,
                          const std::string& resolved) {
  Label out;
  out.state = s;
  out.key = keyFor(s);
  if (std::strcmp(out.key, kUnknownKey) == 0) {
    out.valid = false;
    out.text = kUnknownKey;
    out.keyShown = true;
    return out;
  }
  if (!blank(resolved) &&
      resolved.find('%') == std::string::npos) {
    out.text = resolved;
    return out;
  }
  if (!blank(resolved)) out.valid = false;
  out.text = out.key;
  out.keyShown = true;
  return out;
}
/* Absent impl/state is idle (Android null);
 * a present but unknown code is invalid. */
inline Label resolveStateCode(
    bool hasState, int code,
    const std::string& resolved) {
  if (!hasState)
    return resolveState(State::kIdle, resolved);
  if (code < 0 || code > 4) {
    Label out;
    out.valid = false;
    out.key = kUnknownKey;
    out.text = kUnknownKey;
    out.keyShown = true;
    return out;
  }
  return resolveState(static_cast<State>(code),
                      resolved);
}

struct DetailRow {
  Row row = Row::kFace;
  const char* labelKey = kDetailFaceKey;
  std::string labelText;
  const char* valueKey = nullptr;
  std::string valueText;
  bool valid = true;
  bool keyShown = false;
};

inline DetailRow resolveLabel(
    Row r, const std::string& resolvedLabel) {
  DetailRow out;
  out.row = r;
  out.labelKey = labelKeyFor(r);
  if (!blank(resolvedLabel) &&
      resolvedLabel.find('%') ==
          std::string::npos) {
    out.labelText = resolvedLabel;
  } else {
    if (!blank(resolvedLabel)) out.valid = false;
    out.labelText = out.labelKey;
    out.keyShown = true;
  }
  return out;
}
/* Face row: face_chip template must carry
 * %1$d exactly once and no other %. */
inline DetailRow faceRow(
    const std::string& resolvedLabel,
    const std::string& resolvedChip,
    int64_t faceIndex) {
  DetailRow out = resolveLabel(Row::kFace,
                               resolvedLabel);
  out.valueKey = kFaceChipKey;
  if (faceIndex < 0) {
    out.valid = false;
    out.valueText = kFaceChipKey;
    out.keyShown = true;
    return out;
  }
  if (blank(resolvedChip)) {
    out.valueText = kFaceChipKey;
    out.keyShown = true;
    return out;
  }
  const std::string ph = "%1$d";
  std::size_t at = resolvedChip.find(ph);
  if (at == std::string::npos ||
      resolvedChip.find(ph, at + ph.size()) !=
          std::string::npos ||
      resolvedChip.find('%') != at ||
      resolvedChip.find('%', at + ph.size()) !=
          std::string::npos) {
    out.valid = false;
    out.valueText = kFaceChipKey;
    out.keyShown = true;
    return out;
  }
  out.valueText = resolvedChip.substr(0, at) +
                  std::to_string(faceIndex) +
                  resolvedChip.substr(at + ph.size());
  return out;
}
/* URL rows: value verbatim, blank is the
 * em dash; never localized or announced. */
inline DetailRow urlRow(
    Row r, const std::string& resolvedLabel,
    const std::string& url) {
  DetailRow out = resolveLabel(r, resolvedLabel);
  if (r != Row::kMediaUrl && r != Row::kHomeUrl)
    out.valid = false;
  out.valueText = blank(url) ? kBlankUrlValue : url;
  return out;
}
inline DetailRow stateRow(
    const std::string& resolvedLabel,
    bool hasState, int code,
    const std::string& resolvedState) {
  DetailRow out = resolveLabel(Row::kState,
                               resolvedLabel);
  Label s = resolveStateCode(hasState, code,
                             resolvedState);
  out.valueKey = s.key;
  out.valueText = s.text;
  out.valid = out.valid && s.valid;
  out.keyShown = out.keyShown || s.keyShown;
  return out;
}

class Policy {
 public:
  Label bannerState(bool hasState, int code,
                    const std::string& resolved) {
    if (tornDown_) {
      Label out;
      out.valid = false;
      out.key = kUnknownKey;
      out.text = kUnknownKey;
      out.keyShown = true;
      return out;
    }
    Label out = resolveStateCode(hasState, code,
                                 resolved);
    if (out.valid)
      ++states_[static_cast<int>(out.state)];
    else
      ++invalid_;
    return out;
  }
  DetailRow row(const DetailRow& built) {
    if (tornDown_) {
      DetailRow out = built;
      out.valid = false;
      out.labelText = kUnknownKey;
      out.valueText = kUnknownKey;
      out.keyShown = true;
      return out;
    }
    ++rows_;
    if (!built.valid) ++invalid_;
    return built;
  }
  const char* resolveKey(const char* key) {
    if (tornDown_ || !isKnownKey(key)) {
      if (!tornDown_) ++unknown_;
      return key ? key : kUnknownKey;
    }
    return key;
  }
  int64_t stateCount(State s) const {
    return states_[static_cast<int>(s)];
  }
  int64_t rows() const { return rows_; }
  int64_t unknown() const { return unknown_; }
  int64_t invalid() const { return invalid_; }
  bool tornDown() const { return tornDown_; }
  std::string status() const {
    return tornDown_ ? "torn_down" : kStatusKey;
  }
  void teardown() {
    for (int64_t& n : states_) n = 0;
    rows_ = unknown_ = invalid_ = 0;
    tornDown_ = true;
  }

 private:
  bool tornDown_ = false;
  int64_t states_[5] = {0, 0, 0, 0, 0};
  int64_t rows_ = 0, unknown_ = 0, invalid_ = 0;
};

inline bool sharedMediaStateOk803() {
  Policy p;
  auto playing = p.bannerState(true, 3, "Playing-x");
  auto absent = p.bannerState(false, 99, "Idle-x");
  auto bad = resolveStateCode(true, 99, "Idle-x");
  auto missing = resolveState(State::kPaused, "  ");
  auto face = faceRow("Face-x", "F%1$d", 2);
  auto faceBad = faceRow("Face-x", "F%1$d %1$d", 2);
  auto faceNeg = faceRow("Face-x", "F%1$d", -1);
  auto url = urlRow(Row::kMediaUrl, "URL-x",
                    "https://example.invalid/m");
  auto home = urlRow(Row::kHomeUrl, "Home-x", " ");
  auto st = stateRow("State-x", true, 3, "Playing-x");
  const char* sorted[] = {
      kDetailFaceKey, kDetailHomeUrlKey,
      kDetailStateKey, kFaceChipKey,
      kStateIdleKey, kStateLoadingKey,
      kStatePausedKey, kStatePlayingKey,
      kStateStoppedKey, kUrlLabelKey};
  bool ordered = true;
  for (int i = 1; i < kKeyCount; ++i)
    ordered = ordered &&
              std::strcmp(sorted[i - 1], sorted[i]) < 0 &&
              isKnownKey(sorted[i]);
  return kCycle == 803 && kDecisions == 4 &&
         kKeyCount == 10 && kNewKeyCount == 8 &&
         kLocaleCount == 11 && ordered &&
         !isKnownKey("world_shared_media_state_nope") &&
         playing.valid && playing.text == "Playing-x" &&
         std::strcmp(playing.key, kStatePlayingKey) == 0 &&
         absent.valid && absent.state == State::kIdle &&
         !bad.valid && missing.keyShown &&
         missing.text == kStatePausedKey &&
         face.valid && face.valueText == "F2" &&
         !faceBad.valid && !faceNeg.valid &&
         url.valid &&
         url.valueText == "https://example.invalid/m" &&
         std::strcmp(url.labelKey, kUrlLabelKey) == 0 &&
         home.valid && home.valueText == kBlankUrlValue &&
         st.valid && st.valueText == playing.text &&
         std::strcmp(st.valueKey, playing.key) == 0 &&
         p.stateCount(State::kPlaying) == 1 &&
         p.stateCount(State::kIdle) == 1;
}

}  // namespace linkpoint::sharedmediastate
