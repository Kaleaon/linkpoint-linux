/* PipAnnouncementL10nPolicy - c816.
 * Origin: Android e2a1a1ba "a11y(pip):
 * announce picture-in-picture enter/exit to
 * TalkBack" (fda2e712..e2a1a1ba 2c/38f;
 * 744f3da9 ellipsis/plurals queued). Root
 * swaps whole chrome for chrome-free PiP
 * viewport (or back) with no visible text
 * change; fix tracks isInPictureInPicture-
 * Mode transition, initial composition
 * silent, polite live region
 * pip_mode_live_region carrying localized
 * pip_announcement_entered/exited x11.
 * Linux gap grep-verified: neither key nor
 * live-region name existed (PictureIn-
 * Picture.h c513 has mode, no announce).
 * Translated to Linux parameters: Qt6
 * desktop, mouse+keyboard, multi-window,
 * Filament Vulkan over base linuxX64/
 * linuxArm64 C ABI; PiP = compact always-
 * on-top mini-window, announcement is a
 * polite AT-SPI status (WCAG 2.2 SC
 * 4.1.3), no TalkBack/Compose parameter
 * copied. Missing locale = KEY.
 *
 * D-C816-1 catalogue: 2 keys sorted,
 *   KEY-only, x11 locales; neither takes a
 *   conversion; a template carrying any
 *   conversion is invalid. Enter/exit keys
 *   distinct so consecutive transitions
 *   always change announcement text.
 * D-C816-2 transition-only: first
 *   observation (app start / window
 *   restore already in mode) is silent;
 *   same-state re-observation silent;
 *   out->in announces entered, in->out
 *   announces exited, exactly once each.
 * D-C816-3 announcement surface: polite
 *   status text alone under stable
 *   unlocalized objectName
 *   pip_mode_live_region; takes no focus,
 *   alters no layout/chrome, and does not
 *   itself toggle the mode. Resolved text
 *   is read fresh at each transition (no
 *   frozen-locale pending text); consumer
 *   may clear after speaking.
 * D-C816-4 consumer: missing locale shows
 *   the KEY itself, never English; stable
 *   Qt objectNames never localized;
 *   counters entered/exited/unknown;
 *   teardown clears state/counters and
 *   refuses (post-teardown observation
 *   announces nothing).
 * Defects not copied: hardcoded English,
 * English masking, announce-on-initial,
 * same-state re-announce, enter/exit swap,
 * assertive interruption, focus steal,
 * stale never-cleared text as contract,
 * frozen-locale capture, arg invention,
 * localized objectNames.
 */
#pragma once
#include <cstdint>
#include <cstring>
#include <string>

namespace linkpoint::pipannounce {

inline constexpr int kCycle = 816;
inline constexpr int kDecisions = 4;
inline constexpr int kKeyCount = 2;
inline constexpr int kNewKeyCount = 2;
inline constexpr int kLocaleCount = 11;
inline constexpr const char* kEnteredKey =
    "pip_announcement_entered";
inline constexpr const char* kExitedKey =
    "pip_announcement_exited";
inline constexpr const char* kLiveRegionObjectName =
    "pip_mode_live_region";
inline constexpr const char* kStatusObjectName =
    "pip_announcement_l10n_status";
inline constexpr const char* kStatusKey =
    "shell.pip_announcement.l10n_status";
inline constexpr const char* kUnknownKey =
    "pip_announcement_l10n_unknown_key";

inline const char* const* catalogue() {
  static const char* keys[] = {kEnteredKey, kExitedKey};
  return keys;
}
inline bool isKnownKey(const char* key) {
  if (!key) return false;
  for (int i = 0; i < kKeyCount; ++i)
    if (std::strcmp(key, catalogue()[i]) == 0)
      return true;
  return false;
}
inline bool blank(const std::string& s) {
  for (char c : s)
    if (c != ' ' && c != '\t' && c != '\r' &&
        c != '\n' && c != '\f' && c != '\v')
      return false;
  return true;
}

struct Message {
  std::string text;
  const char* key = kUnknownKey;
  const char* objectName = kLiveRegionObjectName;
  bool valid = false;
  bool keyShown = false;
  bool announced = false;
  bool polite = true;
  std::string announcement() const {
    return announced ? text : std::string();
  }
};

inline Message finish(const char* key,
                      const std::string& resolved) {
  Message out;
  out.key = key;
  if (blank(resolved)) {
    out.text = key;
    out.keyShown = true;
    out.valid = true;
    out.announced = true;
    return out;
  }
  if (resolved.find('%') != std::string::npos)
    return out;
  out.text = resolved;
  out.valid = true;
  out.announced = true;
  return out;
}

inline Message silent() {
  Message out;
  out.valid = true;
  return out;
}

class Policy {
 public:
  // Observe current mode with freshly resolved
  // enter/exit texts; announces only on a flip.
  Message observe(bool inPip,
                  const std::string& resolvedEntered,
                  const std::string& resolvedExited) {
    if (tornDown_) return refused();
    if (!havePrevious_) {
      havePrevious_ = true;
      previous_ = inPip;
      return silent();
    }
    if (previous_ == inPip) return silent();
    previous_ = inPip;
    if (inPip) {
      ++entered_;
      return finish(kEnteredKey, resolvedEntered);
    }
    ++exited_;
    return finish(kExitedKey, resolvedExited);
  }
  Message label(const char* key,
                const std::string& resolved) {
    if (tornDown_) return refused();
    if (!isKnownKey(key)) {
      ++unknown_;
      Message out;
      out.text = key ? key : kUnknownKey;
      out.keyShown = true;
      return out;
    }
    Message out = finish(key, resolved);
    out.announced = false;
    return out;
  }
  const char* resolveKey(const char* key) {
    if (tornDown_ || !isKnownKey(key)) {
      if (!tornDown_) ++unknown_;
      return key ? key : kUnknownKey;
    }
    return key;
  }
  int64_t enteredCount() const { return entered_; }
  int64_t exitedCount() const { return exited_; }
  int64_t unknown() const { return unknown_; }
  bool tornDown() const { return tornDown_; }
  std::string status() const {
    return tornDown_ ? "torn_down" : kStatusKey;
  }
  void teardown() {
    entered_ = exited_ = unknown_ = 0;
    havePrevious_ = false;
    previous_ = false;
    tornDown_ = true;
  }

 private:
  Message refused() {
    Message out;
    out.text = kUnknownKey;
    out.keyShown = true;
    return out;
  }
  bool tornDown_ = false;
  bool havePrevious_ = false;
  bool previous_ = false;
  int64_t entered_ = 0, exited_ = 0, unknown_ = 0;
};

inline bool pipAnnouncementOk816() {
  Policy p;
  auto initialIn = p.observe(true, "IN-x", "OUT-x");
  auto sameIn = p.observe(true, "IN-x", "OUT-x");
  auto exit = p.observe(false, "IN-x", "OUT-x");
  auto enter = p.observe(true, "IN-x", "OUT-x");
  Policy q;
  auto initialOut = q.observe(false, "IN-x", "OUT-x");
  auto missing = q.observe(true, " ", "OUT-x");
  auto stray = q.observe(false, "IN-x", "OUT %1$s");
  bool ordered = true;
  for (int i = 1; i < kKeyCount; ++i)
    ordered = ordered &&
              std::strcmp(catalogue()[i - 1],
                          catalogue()[i]) < 0 &&
              isKnownKey(catalogue()[i]);
  p.teardown();
  auto after = p.observe(false, "IN-x", "OUT-x");
  return kCycle == 816 && kDecisions == 4 &&
         kKeyCount == 2 && kNewKeyCount == 2 &&
         kLocaleCount == 11 && ordered &&
         std::strcmp(kEnteredKey, kExitedKey) != 0 &&
         !isKnownKey("pip_announcement_unknown") &&
         !initialIn.announced && !sameIn.announced &&
         !initialOut.announced &&
         exit.announced && exit.text == "OUT-x" &&
         exit.key == kExitedKey && exit.polite &&
         std::strcmp(exit.objectName,
                     "pip_mode_live_region") == 0 &&
         enter.announced && enter.text == "IN-x" &&
         enter.key == kEnteredKey &&
         missing.announced && missing.keyShown &&
         missing.text == kEnteredKey &&
         !stray.valid && !stray.announced &&
         q.enteredCount() == 1 &&
         q.exitedCount() == 1 && q.unknown() == 0 &&
         !after.announced && p.enteredCount() == 0;
}

}  // namespace linkpoint::pipannounce
