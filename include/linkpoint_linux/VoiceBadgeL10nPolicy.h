/* VoiceBadgeL10nPolicy — c802.
 * Origin: Android 9d549ec1 "i18n(voice):
 * localize participant mixer state for
 * TalkBack" (exact read via gh.py, 12f;
 * queued at c801, advanced this cycle while
 * Android 9d549ec1..4473c384 is a 451-commit
 * merge wave). Android exact:
 * ParticipantMixerRow merged-semantics state
 * was hardcoded English Muted/Speaking/
 * Silent while the visible badges already
 * resolved social_voice_badge_muted and
 * social_voice_badge_speaking; the state now
 * reuses those two keys plus a new
 * social_voice_badge_silent key in 11
 * locales, so announced state matches badge
 * language. Precedence in the when-chain:
 * muted first, then speaking, else silent.
 * Linux gap grep-verified: no
 * social_voice_badge_* key existed in the
 * tree at all.
 * Translated to Linux parameters: Qt6
 * desktop, mouse+keyboard, multi-window,
 * Filament Vulkan over base linuxX64/
 * linuxArm64 C ABI; the participant mixer is
 * a Qt list with AT-SPI accessible state,
 * the KEY + precedence contract is shared.
 *
 * D-C802-1 catalogue: exactly 3 keys,
 *   social_voice_badge_muted (reused),
 *   social_voice_badge_silent (new, x11),
 *   social_voice_badge_speaking (reused);
 *   KEY-only, zero format args, sorted
 *   muted < silent < speaking; no English
 *   Muted/Speaking/Silent literal in shell.
 * D-C802-2 precedence: muted wins over
 *   speaking (a muted participant whose
 *   speaking flag is still set announces
 *   muted), speaking next, silent is the
 *   else; exactly one state per row, never
 *   a combination.
 * D-C802-3 one key, two surfaces: visible
 *   badge and AT-SPI announced state resolve
 *   the SAME key for a state — they can
 *   never diverge in language; caller-
 *   resolved text is used verbatim when
 *   non-blank, an empty/blank resolution
 *   (missing locale) shows the KEY itself,
 *   never silently English.
 * D-C802-4 consumer: stable Qt objectNames
 *   per state (never localized), polite
 *   AT-SPI, no focus steal on state change,
 *   counters per state plus unknown-key;
 *   teardown clears counters and refuses
 *   until re-created.
 * Defects not copied: hardcoded English
 * announced state; badge/announcement
 * language divergence; speaking overriding
 * muted; English masking a missing locale;
 * localized objectNames; focus steal on a
 * speaking toggle.
 */
#pragma once
#include <cstdint>
#include <cstring>
#include <string>

namespace linkpoint::voicebadge {

inline constexpr int kCycle = 802;
inline constexpr int kDecisions = 4;
inline constexpr int kKeyCount = 3;
inline constexpr int kNewKeyCount = 1;
inline constexpr int kLocaleCount = 11;
inline constexpr const char* kMutedKey =
    "social_voice_badge_muted";
inline constexpr const char* kSilentKey =
    "social_voice_badge_silent";
inline constexpr const char* kSpeakingKey =
    "social_voice_badge_speaking";
inline constexpr const char* kStatusObjectName =
    "voice_badge_l10n_status";
inline constexpr const char* kStatusKey =
    "shell.voice_badge.l10n_status";
inline constexpr const char* kUnknownKey =
    "voice_badge_l10n_unknown_key";

enum class State : int {
  kMuted = 0, kSilent = 1, kSpeaking = 2
};

inline bool isKnownKey(const char* key) {
  return key &&
         (std::strcmp(key, kMutedKey) == 0 ||
          std::strcmp(key, kSilentKey) == 0 ||
          std::strcmp(key, kSpeakingKey) == 0);
}
inline const char* keyFor(State s) {
  switch (s) {
    case State::kMuted: return kMutedKey;
    case State::kSilent: return kSilentKey;
    case State::kSpeaking: return kSpeakingKey;
  }
  return kSilentKey;
}
/* D-C802-4: stable, never localized. */
inline const char* objectNameFor(State s) {
  switch (s) {
    case State::kMuted: return "voice_badge_muted";
    case State::kSilent: return "voice_badge_silent";
    case State::kSpeaking:
      return "voice_badge_speaking";
  }
  return "voice_badge_silent";
}

/* D-C802-2: muted > speaking > silent. */
inline State stateFor(bool muted, bool speaking) {
  if (muted) return State::kMuted;
  if (speaking) return State::kSpeaking;
  return State::kSilent;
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
  const char* key = kSilentKey;
  State state = State::kSilent;
  bool keyShown = false; /* locale missing */
};

/* D-C802-3: badge and announcement share
 * this one resolution. */
inline Label resolve(State s,
                     const std::string& resolved) {
  Label out;
  out.state = s;
  out.key = keyFor(s);
  if (!blank(resolved)) {
    out.text = resolved;
    return out;
  }
  out.text = out.key;
  out.keyShown = true;
  return out;
}
inline Label resolveParticipant(
    bool muted, bool speaking,
    const std::string& resolved) {
  return resolve(stateFor(muted, speaking),
                 resolved);
}

class Policy {
 public:
  Label participant(bool muted, bool speaking,
                    const std::string& resolved) {
    if (tornDown_) {
      Label out;
      out.text = kUnknownKey;
      out.key = kUnknownKey;
      out.keyShown = true;
      return out;
    }
    Label out = resolveParticipant(muted, speaking,
                                   resolved);
    if (out.state == State::kMuted) ++muted_;
    else if (out.state == State::kSpeaking)
      ++speaking_;
    else ++silent_;
    return out;
  }
  const char* resolveKey(const char* key) {
    if (tornDown_ || !isKnownKey(key)) {
      if (!tornDown_) ++unknown_;
      return key ? key : kUnknownKey;
    }
    return key;
  }
  int64_t muted() const { return muted_; }
  int64_t silent() const { return silent_; }
  int64_t speaking() const { return speaking_; }
  int64_t unknown() const { return unknown_; }
  bool tornDown() const { return tornDown_; }
  std::string status() const {
    return tornDown_ ? "torn_down" : kStatusKey;
  }
  void teardown() {
    muted_ = silent_ = speaking_ = unknown_ = 0;
    tornDown_ = true;
  }

 private:
  bool tornDown_ = false;
  int64_t muted_ = 0, silent_ = 0;
  int64_t speaking_ = 0, unknown_ = 0;
};

inline bool voiceBadgeOk802() {
  Policy p;
  auto m = p.participant(true, true, "Stumm");
  auto sp = p.participant(false, true, "Spricht");
  auto si = p.participant(false, false, "Still");
  auto missing = resolve(State::kSilent, "  ");
  return kCycle == 802 && kDecisions == 4 &&
         kKeyCount == 3 && kNewKeyCount == 1 &&
         kLocaleCount == 11 &&
         isKnownKey(kMutedKey) &&
         isKnownKey(kSilentKey) &&
         isKnownKey(kSpeakingKey) &&
         !isKnownKey("social_voice_badge_nope") &&
         std::strcmp(kMutedKey, kSilentKey) < 0 &&
         std::strcmp(kSilentKey, kSpeakingKey) < 0 &&
         m.state == State::kMuted &&
         m.text == "Stumm" && !m.keyShown &&
         sp.state == State::kSpeaking &&
         si.state == State::kSilent &&
         std::strcmp(m.key, kMutedKey) == 0 &&
         std::strcmp(si.key, kSilentKey) == 0 &&
         missing.keyShown &&
         missing.text == kSilentKey &&
         p.muted() == 1 && p.speaking() == 1 &&
         p.silent() == 1 && p.unknown() == 0;
}

}  // namespace linkpoint::voicebadge
