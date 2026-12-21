/* WorldChatChannelL10nPolicy - c853.
 * Origin: Apple 37661d65 s1683 "world-
 * chat channel label + input description
 * i18n" (Android 45070505 origin): 2
 * world_chat_* keys x11 verbatim,
 * WorldChatChannelLabels localized(in:)
 * per-field English degradation,
 * WorldChatChannelLabelPolicy active-
 * channel/effective-range resolution;
 * bar shows channel label (a11y-hidden),
 * input a11y carries localized
 * description; range short labels stay
 * English. Linux gap grep-verified:
 * world_chat_channel_label existed only
 * as the c528 HudLayoutSlots object tag,
 * no world_chat_input_description_cd or
 * channel-label policy in this tree.
 * Newest Android 96b394e3 / Apple
 * a3ca81e0 deltas are the origin legs'
 * to extract, not guessed here.
 * Translated to Linux parameters: Qt6
 * desktop chat bar (mouse+keyboard) --
 * QLabel beside the range toggle with
 * objectName world_chat_channel_label
 * (c528 tag) and no AT-SPI name of its
 * own, QLineEdit objectName
 * world_chat_input whose accessibleName
 * is the localized description; base
 * linuxX64/linuxArm64 C ABI. No SwiftUI
 * surface copied; widget mount is the
 * Qt shell's (U-66). Range state/labels
 * stay with HudLayoutSlots (c528).
 *
 * D-C853-1 catalog: 2 keys x11, sorted
 *   KEY-only in kKeys. English seams
 *   byte-identical to Android defaults
 *   in Linux placeholder spelling:
 *   "Ch %1$d" and "Local chat message
 *   on channel %1$d (%2$s)" (Apple
 *   spells %1$lld / %2$@).
 * D-C853-2 per-field degradation: a
 *   caller-resolved template is trimmed;
 *   blank, raw KEY, control-bearing,
 *   missing/duplicated required
 *   placeholder, or stray '%' falls
 *   back to that field's English seam
 *   ONLY. Unknown locale degrades both
 *   fields to English.
 * D-C853-3 resolution (origin verbatim):
 *   activeChannel parses "/<int>" after
 *   leading whitespace (token to first
 *   space), else 0 ("/-42" -> -42,
 *   "/shout", "/", plain text -> 0).
 *   effectiveRange: on channel 0 only,
 *   /shout /whisper /say (case-folded)
 *   override the selected range; a
 *   nonzero channel keeps it. Range
 *   short labels stay English
 *   Say/Shout/Whisper.
 * D-C853-4 consumer: channelLabel /
 *   inputDescription substitute
 *   placeholders in one pass (inserted
 *   text never re-scanned); counters
 *   resolves/degraded/unknown-locale/
 *   renders; teardown refuses.
 * Defects not copied: none in origin.
 */
#pragma once
#include <array>
#include <cctype>
#include <cstdint>
#include <cstring>
#include <initializer_list>
#include <optional>
#include <string>

namespace linkpoint::worldchatchannel {

inline constexpr int kCycle = 853;
inline constexpr int kDecisions = 4;
inline constexpr int kKeyCount = 2;
inline constexpr int kLocaleCount = 11;
inline constexpr std::array<const char*, 11> kLocales = {
    "en", "ar", "de", "es", "fr", "it",
    "ja", "ko", "pt-rBR", "ru", "zh-rCN"};
inline constexpr std::array<const char*, 2> kKeys = {
    "world_chat_channel_label",
    "world_chat_input_description_cd"};
inline constexpr const char* kChannelKey = kKeys[0];
inline constexpr const char* kInputDescriptionKey =
    kKeys[1];
inline constexpr const char* kEnglishChannel = "Ch %1$d";
inline constexpr const char* kEnglishInputDescription =
    "Local chat message on channel %1$d (%2$s)";
inline constexpr const char* kChannelObjectName =
    "world_chat_channel_label";
inline constexpr const char* kInputObjectName =
    "world_chat_input";

enum class Range { Say, Shout, Whisper };
inline const char* rangeShortLabel(Range r) {
  switch (r) {
    case Range::Say: return "Say";
    case Range::Shout: return "Shout";
    case Range::Whisper: return "Whisper";
  }
  return "Say";
}

struct Labels {
  std::string channelTemplate = kEnglishChannel;
  std::string inputDescriptionTemplate =
      kEnglishInputDescription;
};

inline bool knownLocale(const std::string& locale) {
  for (const char* l : kLocales)
    if (locale == l) return true;
  return false;
}
inline std::string trim(const std::string& s) {
  const char* ws = " \t\r\n\f\v";
  auto b = s.find_first_not_of(ws);
  if (b == std::string::npos) return "";
  auto e = s.find_last_not_of(ws);
  return s.substr(b, e - b + 1);
}
// D-C853-3: origin activeChannel.
inline int activeChannel(const std::string& raw) {
  std::size_t i = 0;
  while (i < raw.size() &&
         std::isspace((unsigned char)raw[i]))
    ++i;
  if (i >= raw.size() || raw[i] != '/') return 0;
  std::size_t j = raw.find(' ', i + 1);
  std::string tok = raw.substr(
      i + 1, j == std::string::npos
                 ? std::string::npos
                 : j - i - 1);
  if (tok.empty()) return 0;
  try {
    std::size_t used = 0;
    long long v = std::stoll(tok, &used);
    if (used != tok.size() || v < INT32_MIN ||
        v > INT32_MAX)
      return 0;
    return (int)v;
  } catch (...) {
    return 0;
  }
}
// D-C853-3: origin effectiveRange.
inline Range effectiveRange(const std::string& raw,
                            Range range) {
  if (activeChannel(raw) != 0) return range;
  std::size_t i = 0;
  while (i < raw.size() &&
         std::isspace((unsigned char)raw[i]))
    ++i;
  if (i >= raw.size() || raw[i] != '/') return range;
  std::size_t j = raw.find(' ', i + 1);
  std::string cmd = raw.substr(
      i + 1, j == std::string::npos
                 ? std::string::npos
                 : j - i - 1);
  for (char& c : cmd)
    c = (char)std::tolower((unsigned char)c);
  if (cmd == "shout") return Range::Shout;
  if (cmd == "whisper") return Range::Whisper;
  if (cmd == "say") return Range::Say;
  return range;
}

class Policy {
 public:
  // D-C853-2: per-field degradation.
  std::optional<Labels> resolve(
      const std::string& locale,
      const std::string& channelValue,
      const std::string& inputValue) {
    if (tornDown_) {
      ++refusals_;
      return std::nullopt;
    }
    ++resolves_;
    const bool known = knownLocale(locale);
    if (!known) ++unknownLocale_;
    Labels out;
    out.channelTemplate = field(
        known ? channelValue : "", kChannelKey,
        {"%1$d"}, kEnglishChannel);
    out.inputDescriptionTemplate = field(
        known ? inputValue : "",
        kInputDescriptionKey, {"%1$d", "%2$s"},
        kEnglishInputDescription);
    return out;
  }
  // D-C853-4: one-pass substitution.
  std::optional<std::string> channelLabel(
      const std::string& raw, const Labels& labels) {
    if (tornDown_) {
      ++refusals_;
      return std::nullopt;
    }
    ++renders_;
    return render(labels.channelTemplate,
                  activeChannel(raw), "");
  }
  std::optional<std::string> inputDescription(
      const std::string& raw, Range range,
      const Labels& labels) {
    if (tornDown_) {
      ++refusals_;
      return std::nullopt;
    }
    ++renders_;
    return render(
        labels.inputDescriptionTemplate,
        activeChannel(raw),
        rangeShortLabel(effectiveRange(raw, range)));
  }
  void teardown() { tornDown_ = true; }
  int resolves() const { return resolves_; }
  int degraded() const { return degraded_; }
  int unknownLocale() const { return unknownLocale_; }
  int renders() const { return renders_; }
  int refusals() const { return refusals_; }

 private:
  std::string field(
      const std::string& value, const char* key,
      std::initializer_list<const char*> required,
      const char* english) {
    std::string v = trim(value);
    bool bad = v.empty() || v == key;
    for (unsigned char c : v)
      if (c < 0x20 || c == 0x7f) bad = true;
    std::string rest = v;
    for (const char* ph : required) {
      std::size_t first = rest.find(ph);
      if (first == std::string::npos ||
          rest.find(ph, first + 1) !=
              std::string::npos)
        bad = true;
      else
        rest.erase(first, std::strlen(ph));
    }
    if (rest.find('%') != std::string::npos)
      bad = true;
    if (bad) {
      ++degraded_;
      return english;
    }
    return v;
  }
  static std::string render(const std::string& tpl,
                            int channel,
                            const std::string& range) {
    std::string out;
    for (std::size_t i = 0; i < tpl.size();) {
      if (tpl.compare(i, 4, "%1$d") == 0) {
        out += std::to_string(channel);
        i += 4;
      } else if (tpl.compare(i, 4, "%2$s") == 0) {
        out += range;
        i += 4;
      } else {
        out += tpl[i++];
      }
    }
    return out;
  }
  bool tornDown_ = false;
  int resolves_ = 0, degraded_ = 0;
  int unknownLocale_ = 0, renders_ = 0;
  int refusals_ = 0;
};

inline bool worldChatChannelOk853() {
  Policy p;
  auto de = p.resolve("de", "Kanal %1$d",
                      "broken %3$s");
  auto raw = p.resolve("de", kChannelKey,
                       kInputDescriptionKey);
  auto xx = p.resolve("xx", "Kanal %1$d",
                      "Kanal %1$d (%2$s)");
  Labels en;
  auto l1 = p.channelLabel("/1 dance", en);
  auto l2 = p.channelLabel("  /-42 reset", en);
  auto l3 = p.channelLabel("hello", en);
  auto d1 = p.inputDescription("/7 hi", Range::Say,
                               en);
  auto d2 = p.inputDescription("/shout hi",
                               Range::Say, en);
  auto d3 = p.inputDescription("/7 hi",
                               Range::Whisper, en);
  auto d4 = p.inputDescription("/SAY hi",
                               Range::Shout, en);
  const int rs = p.resolves(), dg = p.degraded(),
            un = p.unknownLocale(),
            rn = p.renders();
  p.teardown();
  auto after = p.channelLabel("/1 hi", en);
  return kCycle == 853 && kDecisions == 4 &&
         kKeyCount == 2 && kLocaleCount == 11 &&
         std::strcmp(kKeys[0], kKeys[1]) < 0 &&
         de && de->channelTemplate == "Kanal %1$d" &&
         de->inputDescriptionTemplate ==
             kEnglishInputDescription &&
         raw &&
         raw->channelTemplate == kEnglishChannel &&
         xx &&
         xx->channelTemplate == kEnglishChannel &&
         l1 && *l1 == "Ch 1" && l2 &&
         *l2 == "Ch -42" && l3 && *l3 == "Ch 0" &&
         d1 &&
         *d1 == "Local chat message on channel 7 "
                "(Say)" &&
         d2 &&
         *d2 == "Local chat message on channel 0 "
                "(Shout)" &&
         d3 &&
         *d3 == "Local chat message on channel 7 "
                "(Whisper)" &&
         d4 &&
         *d4 == "Local chat message on channel 0 "
                "(Say)" &&
         rs == 3 && dg == 1 + 2 + 2 && un == 1 &&
         rn == 7 && !after && p.refusals() == 1;
}

}  // namespace linkpoint::worldchatchannel
