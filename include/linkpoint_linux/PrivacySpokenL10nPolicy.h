/* PrivacySpokenL10nPolicy - c818.
 * Origin: Android 0ec2935b "i18n(privacy):
 * localize Privacy Shield redacted spoken
 * readout" (e2a1a1ba..badab971; ktlint
 * 087d4c53 style-only, badab971 quote-escape
 * has no Linux surface; Apple
 * 19c8f7c8..6d3efa33 already c816/c817).
 * Toast/background redaction already
 * resolved privacy_shield_redacted_* via
 * LocalizedContextProvider, but spoken
 * readout spoke English DEFAULT_REDACTED_
 * SPOKEN_* constants regardless of locale.
 * Fix: PrivacyShieldRedactedSpokenStrings
 * (English defaults = policy seams,
 * fromContext resolving four new
 * privacy_shield_redacted_spoken_* keys
 * x11 in catalog order), threaded through
 * SpokenReadoutCoordinator as
 * redactedSpokenStringsProvider mirroring
 * radarStringsProvider, wired in ViewerHost.
 * Linux gap grep-verified: no
 * privacy_shield_redacted_* key in tree.
 * Translated to Linux parameters: Qt6
 * desktop, mouse+keyboard, multi-window,
 * Filament Vulkan over base linuxX64/
 * linuxArm64 C ABI; spoken readout is the
 * desktop TTS/AT-SPI announcement path, no
 * TalkBack/Compose parameter copied.
 * Missing locale = KEY.
 *
 * D-C818-1 catalogue: 4 keys sorted,
 *   KEY-only, x11 locales; none takes a
 *   conversion (sender name / message text
 *   are never interpolated -- that is the
 *   point of redaction); a template
 *   carrying any conversion is invalid.
 *   The four channel notices are distinct.
 * D-C818-2 redaction mapping (Android
 *   redactSpokenReadout verbatim): shield
 *   inactive -> no redaction (caller speaks
 *   the real text); suppressed alert sound
 *   -> silence; PRIVATE_IM -> silence;
 *   LOCAL_CHAT / GROUP_CHAT / RADAR_ALERTS
 *   / SCRIPT_DIALOGS -> their own notice.
 *   Resolved strings are read fresh per
 *   alert (provider), never frozen-locale.
 * D-C818-3 spoken surface: notice text
 *   alone under stable unlocalized
 *   objectName privacy_spoken_live_region,
 *   polite; takes no focus, alters no
 *   layout, reveals no sender/text/count.
 *   Consumer may clear after speaking.
 * D-C818-4 consumer: missing locale shows
 *   the KEY itself, never the English
 *   DEFAULT_REDACTED_SPOKEN_* constant;
 *   stable Qt objectNames never localized;
 *   counters spoken/silent/unknown;
 *   teardown clears state/counters and
 *   refuses (post-teardown speaks nothing).
 * Defects not copied: hardcoded English,
 * English masking, sender/text leak into
 * the notice, channel swap, private-IM
 * notice (must stay silent), speaking
 * while shield inactive as if redacted,
 * assertive interruption, focus steal,
 * frozen-locale capture, localized
 * objectNames.
 */
#pragma once
#include <cstdint>
#include <cstring>
#include <string>

namespace linkpoint::privacyspoken {

inline constexpr int kCycle = 818;
inline constexpr int kDecisions = 4;
inline constexpr int kKeyCount = 4;
inline constexpr int kNewKeyCount = 4;
inline constexpr int kLocaleCount = 11;
inline constexpr const char* kGroupKey =
    "privacy_shield_redacted_spoken_group_chat";
inline constexpr const char* kLocalKey =
    "privacy_shield_redacted_spoken_local_chat";
inline constexpr const char* kRadarKey =
    "privacy_shield_redacted_spoken_radar_alert";
inline constexpr const char* kDialogKey =
    "privacy_shield_redacted_spoken_script_dialog";
inline constexpr const char* kLiveRegionObjectName =
    "privacy_spoken_live_region";
inline constexpr const char* kStatusObjectName =
    "privacy_spoken_l10n_status";
inline constexpr const char* kStatusKey =
    "shell.privacy_spoken.l10n_status";
inline constexpr const char* kUnknownKey =
    "privacy_spoken_l10n_unknown_key";

enum class Channel {
  PrivateIm,
  LocalChat,
  GroupChat,
  RadarAlerts,
  ScriptDialogs,
  Unknown,
};

inline const char* const* catalogue() {
  static const char* keys[] = {kGroupKey, kLocalKey,
                               kRadarKey, kDialogKey};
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

struct Strings {
  std::string localMessage;
  std::string groupMessage;
  std::string radarMessage;
  std::string dialogMessage;
};

struct Message {
  std::string text;
  const char* key = kUnknownKey;
  const char* objectName = kLiveRegionObjectName;
  bool valid = false;
  bool keyShown = false;
  bool spoken = false;
  bool redacted = false;
  bool polite = true;
  std::string announcement() const {
    return spoken ? text : std::string();
  }
};

inline Message finish(const char* key,
                      const std::string& resolved) {
  Message out;
  out.key = key;
  out.redacted = true;
  if (blank(resolved)) {
    out.text = key;
    out.keyShown = true;
    out.valid = true;
    out.spoken = true;
    return out;
  }
  if (resolved.find('%') != std::string::npos)
    return out;
  out.text = resolved;
  out.valid = true;
  out.spoken = true;
  return out;
}

class Policy {
 public:
  // Freshly resolved strings per alert, as
  // Android's redactedSpokenStringsProvider.
  Message redact(Channel channel, bool shieldActive,
                 bool soundSuppressed,
                 const Strings& resolved) {
    if (tornDown_) return refused();
    if (!shieldActive) {
      Message out;
      out.valid = true;
      return out;
    }
    if (soundSuppressed ||
        channel == Channel::PrivateIm) {
      ++silent_;
      Message out;
      out.valid = true;
      out.redacted = true;
      return out;
    }
    Message out;
    switch (channel) {
      case Channel::LocalChat:
        out = finish(kLocalKey, resolved.localMessage);
        break;
      case Channel::GroupChat:
        out = finish(kGroupKey, resolved.groupMessage);
        break;
      case Channel::RadarAlerts:
        out = finish(kRadarKey, resolved.radarMessage);
        break;
      case Channel::ScriptDialogs:
        out = finish(kDialogKey, resolved.dialogMessage);
        break;
      default:
        ++unknown_;
        out.text = kUnknownKey;
        out.keyShown = true;
        return out;
    }
    if (out.spoken) ++spoken_;
    return out;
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
    out.spoken = false;
    return out;
  }
  const char* resolveKey(const char* key) {
    if (tornDown_ || !isKnownKey(key)) {
      if (!tornDown_) ++unknown_;
      return key ? key : kUnknownKey;
    }
    return key;
  }
  int64_t spokenCount() const { return spoken_; }
  int64_t silentCount() const { return silent_; }
  int64_t unknown() const { return unknown_; }
  bool tornDown() const { return tornDown_; }
  std::string status() const {
    return tornDown_ ? "torn_down" : kStatusKey;
  }
  void teardown() {
    spoken_ = silent_ = unknown_ = 0;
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
  int64_t spoken_ = 0, silent_ = 0, unknown_ = 0;
};

inline bool privacySpokenOk818() {
  Strings es{"Mensaje local nuevo", "Grupo-x",
             "Radar-x", "Dialogo-x"};
  Policy p;
  auto local = p.redact(Channel::LocalChat, true,
                        false, es);
  auto group = p.redact(Channel::GroupChat, true,
                        false, es);
  auto radar = p.redact(Channel::RadarAlerts, true,
                        false, es);
  auto dialog = p.redact(Channel::ScriptDialogs,
                         true, false, es);
  auto priv = p.redact(Channel::PrivateIm, true,
                       false, es);
  auto supp = p.redact(Channel::LocalChat, true,
                       true, es);
  auto off = p.redact(Channel::LocalChat, false,
                      false, es);
  Strings blankStrings{" ", "G", "R", "D"};
  auto missing = p.redact(Channel::LocalChat, true,
                          false, blankStrings);
  Strings stray{"Hola %1$s", "G", "R", "D"};
  auto bad = p.redact(Channel::LocalChat, true,
                      false, stray);
  auto unk = p.redact(Channel::Unknown, true,
                      false, es);
  bool ordered = true;
  for (int i = 1; i < kKeyCount; ++i)
    ordered = ordered &&
              std::strcmp(catalogue()[i - 1],
                          catalogue()[i]) < 0 &&
              isKnownKey(catalogue()[i]);
  int64_t spoken = p.spokenCount();
  int64_t silent = p.silentCount();
  p.teardown();
  auto after = p.redact(Channel::LocalChat, true,
                        false, es);
  return kCycle == 818 && kDecisions == 4 &&
         kKeyCount == 4 && kNewKeyCount == 4 &&
         kLocaleCount == 11 && ordered &&
         !isKnownKey("privacy_shield_redacted_"
                     "spoken_unknown") &&
         local.spoken && local.redacted &&
         local.text == "Mensaje local nuevo" &&
         local.key == kLocalKey && local.polite &&
         std::strcmp(local.objectName,
                     "privacy_spoken_live_region") == 0 &&
         group.text == "Grupo-x" &&
         group.key == kGroupKey &&
         radar.text == "Radar-x" &&
         radar.key == kRadarKey &&
         dialog.text == "Dialogo-x" &&
         dialog.key == kDialogKey &&
         priv.valid && !priv.spoken && priv.redacted &&
         supp.valid && !supp.spoken &&
         off.valid && !off.spoken && !off.redacted &&
         missing.spoken && missing.keyShown &&
         missing.text == kLocalKey &&
         !bad.valid && !bad.spoken &&
         !unk.valid && !unk.spoken &&
         spoken == 5 && silent == 2 &&
         p.spokenCount() == 0 && !after.spoken;
}

}  // namespace linkpoint::privacyspoken
