/* BarGatingPolicy - c841.
 * Origin: queued Android 256256ab
 * "fix(ui) gate parcel music + chat
 * voice bars on actual state (#2444,
 * declutter slices 1+2a)", extracted
 * in the c840 Android spec. Newest
 * Android 190ba614..e38cb9ee and
 * Apple fb2d1445..b7a66020 could not
 * be read this leg (GitHub API 403
 * rate limit on first compare), so
 * this queued genuine delta advances
 * instead; the newest ranges remain
 * owed enumeration, not claimed.
 * Linux gap grep-verified: no
 * ParcelAudioBar / ChatVoiceBar /
 * hasConfiguredStream / BarGating
 * contract in this tree.
 * Translated to Linux parameters:
 * Qt6 desktop shell (mouse+keyboard,
 * multi-window), stable unlocalized
 * objectNames, Filament Vulkan over
 * base linuxX64/linuxArm64 C ABI.
 * No Compose surface copied. The
 * Android IME height constant is not
 * in the extracted spec, so the
 * minimum height is a caller-supplied
 * Linux shell parameter, never an
 * invented Android value.
 *
 * D-C841-1 parcel music bar: no
 *   permanent "no stream configured"
 *   row duplicating shell sound
 *   controls. Shown only when a
 *   stream is configured: active
 *   music URL non-blank OR parcel
 *   music URL non-blank OR custom
 *   music URL non-blank OR music
 *   stream in ERROR OR metered-
 *   paused OR any stream active.
 *   Error and metered-held states
 *   deliberately keep the bar
 *   visible: recoverable states must
 *   not be hidden by declutter.
 * D-C841-2 input-method gate: even
 *   when configured, the parcel bar
 *   shows only when the input method
 *   is hidden OR the window height
 *   is at least the caller-supplied
 *   minimum. A non-positive minimum
 *   or negative height is refused
 *   whole (no guess, no half-gate).
 * D-C841-3 chat voice bar: no
 *   permanent row. Shown iff
 *   push-to-talk is active OR voice
 *   state is CONNECTING, CONNECTED
 *   or FAILED. IDLE and CLOSED hide
 *   it. Thread-open no longer forces
 *   the bar (the old term is dropped
 *   and explicitly ignored); voice
 *   join stays discoverable via the
 *   shell header voice pill, which
 *   this policy never gates.
 * D-C841-4 consumer: stable
 *   objectNames parcel_audio_bar /
 *   chat_voice_bar / shell_voice_
 *   pill; every decision carries a
 *   typed reason; counters
 *   decisions/shown/hidden/refusals;
 *   teardown refuses.
 * Defects not copied: permanent
 * no-stream row, permanent voice
 * row, thread-open forcing chrome,
 * hiding error/metered-held states.
 */
#pragma once
#include <cstdint>
#include <optional>
#include <string>

namespace linkpoint::bargating {

inline constexpr int kCycle = 841;
inline constexpr int kDecisions = 4;
inline constexpr int kParcelDisjuncts = 6;
inline constexpr int kVoiceShownStates = 3;
inline constexpr const char* kParcelObjectName =
    "parcel_audio_bar";
inline constexpr const char* kVoiceObjectName =
    "chat_voice_bar";
inline constexpr const char* kVoicePillObjectName =
    "shell_voice_pill";

enum class VoiceState {
  Idle,
  Closed,
  Connecting,
  Connected,
  Failed
};

enum class Reason {
  ShownConfigured,
  ShownError,
  ShownMeteredPaused,
  ShownStreamActive,
  HiddenNoStream,
  HiddenInputMethod,
  ShownPtt,
  ShownVoiceState,
  HiddenVoiceIdle
};

struct ParcelInput {
  std::string activeMusicUrl;
  std::string musicUrl;
  std::string customMusicUrl;
  bool musicError = false;
  bool meteredPaused = false;
  bool anyStreamActive = false;
  bool inputMethodVisible = false;
  int windowHeight = 0;
  int inputMethodMinHeight = 0;
};

struct VoiceInput {
  bool pttActive = false;
  VoiceState state = VoiceState::Idle;
  bool threadOpen = false;  // ignored, D-C841-3
};

struct Decision {
  bool visible = false;
  Reason reason = Reason::HiddenNoStream;
};

inline bool nonBlank(const std::string& s) {
  for (char c : s) {
    if (c != ' ' && c != '\t' && c != '\n' &&
        c != '\r' && c != '\f' && c != '\v')
      return true;
  }
  return false;
}

inline bool hasConfiguredStream(const ParcelInput& in) {
  return nonBlank(in.activeMusicUrl) ||
         nonBlank(in.musicUrl) ||
         nonBlank(in.customMusicUrl) ||
         in.musicError || in.meteredPaused ||
         in.anyStreamActive;
}

inline std::optional<Decision> parcelBar(
    const ParcelInput& in) {
  if (in.inputMethodMinHeight <= 0 ||
      in.windowHeight < 0)
    return std::nullopt;
  if (!hasConfiguredStream(in))
    return Decision{false, Reason::HiddenNoStream};
  if (in.inputMethodVisible &&
      in.windowHeight < in.inputMethodMinHeight)
    return Decision{false,
                    Reason::HiddenInputMethod};
  if (in.musicError)
    return Decision{true, Reason::ShownError};
  if (in.meteredPaused)
    return Decision{true,
                    Reason::ShownMeteredPaused};
  if (in.anyStreamActive &&
      !nonBlank(in.activeMusicUrl) &&
      !nonBlank(in.musicUrl) &&
      !nonBlank(in.customMusicUrl))
    return Decision{true, Reason::ShownStreamActive};
  return Decision{true, Reason::ShownConfigured};
}

inline Decision voiceBar(const VoiceInput& in) {
  if (in.pttActive)
    return Decision{true, Reason::ShownPtt};
  switch (in.state) {
    case VoiceState::Connecting:
    case VoiceState::Connected:
    case VoiceState::Failed:
      return Decision{true, Reason::ShownVoiceState};
    case VoiceState::Idle:
    case VoiceState::Closed:
      return Decision{false, Reason::HiddenVoiceIdle};
  }
  return Decision{false, Reason::HiddenVoiceIdle};
}

inline bool barGatingOk841() {
  ParcelInput base;
  base.windowHeight = 800;
  base.inputMethodMinHeight = 480;
  auto none = parcelBar(base);
  ParcelInput err = base;
  err.musicError = true;
  auto errD = parcelBar(err);
  ParcelInput ime = err;
  ime.inputMethodVisible = true;
  ime.windowHeight = 200;
  auto imeD = parcelBar(ime);
  VoiceInput idle;
  idle.threadOpen = true;
  VoiceInput conn;
  conn.state = VoiceState::Connected;
  return none && !none->visible &&
         errD && errD->visible &&
         imeD && !imeD->visible &&
         !voiceBar(idle).visible &&
         voiceBar(conn).visible;
}

class Policy {
 public:
  std::optional<Decision> parcel(
      const ParcelInput& in) {
    if (tornDown_) {
      ++refusals_;
      return std::nullopt;
    }
    auto d = parcelBar(in);
    if (!d) {
      ++refusals_;
      return std::nullopt;
    }
    record(*d);
    return d;
  }
  std::optional<Decision> voice(
      const VoiceInput& in) {
    if (tornDown_) {
      ++refusals_;
      return std::nullopt;
    }
    Decision d = voiceBar(in);
    record(d);
    return d;
  }
  void teardown() { tornDown_ = true; }
  int decisions() const { return decisions_; }
  int shown() const { return shown_; }
  int hidden() const { return hidden_; }
  int refusals() const { return refusals_; }

 private:
  void record(const Decision& d) {
    ++decisions_;
    if (d.visible)
      ++shown_;
    else
      ++hidden_;
  }
  bool tornDown_ = false;
  int decisions_ = 0;
  int shown_ = 0;
  int hidden_ = 0;
  int refusals_ = 0;
};

}  // namespace linkpoint::bargating
