/* ChatAnnouncePluralL10nPolicy - c833.
 * Origin: newest Android
 * 0f4fd62e..cf34364f = 9802eb64
 * (5 social_chat_announce_new_*_
 * latest strings converted to CLDR
 * plurals x11; announcement labels
 * became count-keyed functions)
 * + cf34364f decodePickedImage
 * extract (no Linux facet; c832
 * covered decode errors). Apple
 * 0538675b..28ca9a9e s1660 wires
 * c832 labels - duplicate here.
 * Linux gap grep-verified: no
 * new_*_messages_latest key or
 * announcement-plural policy in
 * this tree. Translated to Linux
 * parameters: Qt6 desktop chat
 * dock (mouse+keyboard, multi-
 * window), AT-SPI polite live
 * region, stable unlocalized
 * objectName, Filament Vulkan
 * over base linuxX64/linuxArm64
 * C ABI. Plurals are Qt numerus
 * forms selected by locale CLDR
 * category, not Android
 * getQuantityString; no Compose
 * label-function parameter copied.
 *
 * D-C833-1 catalogue: 5 plural
 *   keys x11 KEY-only sorted
 *   (social_chat_announce_new_
 *   conference_messages_latest,
 *   ..._latest_in, new_group_
 *   messages_latest, ..._latest_
 *   in, new_messages_latest).
 *   Conversions exactly: plain
 *   variants %1$d count + %2$s
 *   sender + %3$s body; _in
 *   variants %1$d count + %2$s
 *   group/conference + %3$s
 *   sender + %4$s body. Each
 *   conversion exactly once, no
 *   other conversion, malformed
 *   template invalid, never
 *   half-formatted. No English
 *   production default label.
 * D-C833-2 governing count is the
 *   pending-entry count alone;
 *   count < 1 is no announcement
 *   (invalid, never rendered).
 *   Full CLDR sets per locale:
 *   ar six (zero/one/two/few/
 *   many/other), ru one/few/many/
 *   other, es/fr/it/pt-rBR one/
 *   many/other, ja/ko/zh-rCN
 *   other, en/de one/other.
 *   Category outside the locale
 *   set is invalid, never coerced
 *   to other; English one/other
 *   is never forced on a locale.
 * D-C833-3 arguments verbatim
 *   single-pass: sender, group/
 *   conference label and body are
 *   substituted once, so a body
 *   containing "%1$d" or "%3$s"
 *   stays verbatim. Sender must
 *   be non-blank; _in variants
 *   require a non-blank group/
 *   conference label (blank is
 *   invalid, never rendered as
 *   empty name; caller falls back
 *   to the plain variant). Body
 *   travels verbatim as given.
 * D-C833-4 consumer: missing/
 *   blank template or unknown
 *   locale shows the KEY itself,
 *   never English; stable
 *   objectName chat_announce_
 *   live_region; polite AT-SPI
 *   announcement once per
 *   rendered batch, counters
 *   renders/refusals/key-shown;
 *   teardown refuses further
 *   renders.
 * Defects not copied: "(s)"
 * plurals, one-form-for-all-
 * counts strings, English
 * default labels in production,
 * blank channel name rendered,
 * localized objectNames.
 */
#pragma once
#include <array>
#include <cstdint>
#include <cstring>
#include <optional>
#include <string>

namespace linkpoint::chatannounceplural {

inline constexpr int kCycle = 833;
inline constexpr int kDecisions = 4;
inline constexpr int kKeyCount = 5;
inline constexpr int kLocaleCount = 11;
inline constexpr const char* kObjectName =
    "chat_announce_live_region";

inline constexpr std::array<const char*, 11> kLocales = {
    "en", "ar", "de", "es", "fr", "it",
    "ja", "ko", "pt-rBR", "ru", "zh-rCN"};
inline constexpr std::array<const char*, 5> kKeys = {
    "social_chat_announce_new_conference_messages_latest",
    "social_chat_announce_new_conference_messages_latest_in",
    "social_chat_announce_new_group_messages_latest",
    "social_chat_announce_new_group_messages_latest_in",
    "social_chat_announce_new_messages_latest"};

enum class Kind {
  Conference,
  ConferenceIn,
  Group,
  GroupIn,
  Local
};
enum class Category {
  Zero, One, Two, Few, Many, Other, Invalid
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
inline int categorySetSize(const std::string& locale) {
  if (locale == "ar") return 6;
  if (locale == "ru") return 4;
  if (locale == "es" || locale == "fr" ||
      locale == "it" || locale == "pt-rBR")
    return 3;
  if (locale == "ja" || locale == "ko" ||
      locale == "zh-rCN")
    return 1;
  if (locale == "en" || locale == "de") return 2;
  return 0;
}
inline bool categoryInLocale(const std::string& locale,
                             Category c) {
  if (c == Category::Invalid) return false;
  const int n = categorySetSize(locale);
  if (n == 0) return false;
  if (n == 6) return true;
  if (n == 1) return c == Category::Other;
  if (n == 2)
    return c == Category::One || c == Category::Other;
  if (n == 3)
    return c == Category::One || c == Category::Many ||
           c == Category::Other;
  return c == Category::One || c == Category::Few ||
         c == Category::Many || c == Category::Other;
}
inline bool inVariant(Kind k) {
  return k == Kind::ConferenceIn || k == Kind::GroupIn;
}
inline int keyIndex(Kind k) {
  switch (k) {
    case Kind::Conference: return 0;
    case Kind::ConferenceIn: return 1;
    case Kind::Group: return 2;
    case Kind::GroupIn: return 3;
    case Kind::Local: return 4;
  }
  return 4;
}
// Template must carry %1$d plus %2$s..%<n>$s, each once.
inline bool validTemplate(const std::string& t, int n) {
  if (blank(t)) return false;
  int seen[5] = {0, 0, 0, 0, 0};
  for (std::size_t i = 0; i < t.size(); ++i) {
    if (t[i] != '%') continue;
    if (i + 3 >= t.size() || t[i + 2] != '$')
      return false;
    const int idx = t[i + 1] - '0';
    if (idx < 1 || idx > n) return false;
    if (t[i + 3] != (idx == 1 ? 'd' : 's')) return false;
    if (++seen[idx] > 1) return false;
    i += 3;
  }
  for (int i = 1; i <= n; ++i)
    if (seen[i] != 1) return false;
  return true;
}
inline std::string substitute(
    const std::string& t, int64_t count,
    const std::array<std::string, 3>& args) {
  std::string out;
  for (std::size_t i = 0; i < t.size();) {
    if (t[i] == '%' && i + 3 < t.size() &&
        t[i + 2] == '$' && t[i + 1] >= '1' &&
        t[i + 1] <= '4') {
      const int idx = t[i + 1] - '0';
      out += idx == 1 ? std::to_string(count)
                      : args[idx - 2];
      i += 4;
    } else {
      out += t[i++];
    }
  }
  return out;
}

class Policy {
 public:
  // Caller supplies the CLDR category for count in the
  // active locale and that category's template (blank
  // = missing locale entry). channel is the group /
  // conference label, used only by _in variants.
  std::optional<std::string> announce(
      const std::string& locale, Kind kind,
      int64_t count, Category cat,
      const std::string& channel,
      const std::string& sender,
      const std::string& body,
      const std::string& tmpl) {
    if (tornDown_ || count < 1 || blank(sender) ||
        (inVariant(kind) && blank(channel))) {
      ++refusals_;
      return std::nullopt;
    }
    const char* key = kKeys[keyIndex(kind)];
    if (!knownLocale(locale) || blank(tmpl)) {
      ++renders_;
      ++keyShown_;
      return std::string(key);
    }
    if (!categoryInLocale(locale, cat)) {
      ++refusals_;
      return std::nullopt;
    }
    const int n = inVariant(kind) ? 4 : 3;
    if (!validTemplate(tmpl, n)) {
      ++refusals_;
      return std::nullopt;
    }
    std::array<std::string, 3> args =
        inVariant(kind)
            ? std::array<std::string, 3>{channel, sender,
                                         body}
            : std::array<std::string, 3>{sender, body, ""};
    ++renders_;
    return substitute(tmpl, count, args);
  }

  void teardown() { tornDown_ = true; }
  bool tornDown() const { return tornDown_; }
  int renders() const { return renders_; }
  int refusals() const { return refusals_; }
  int keyShown() const { return keyShown_; }

 private:
  bool tornDown_ = false;
  int renders_ = 0;
  int refusals_ = 0;
  int keyShown_ = 0;
};

inline bool chatAnnouncePluralOk833() {
  Policy p;
  auto one = p.announce(
      "en", Kind::Local, 1, Category::One, "", "Alex",
      "hi %1$d",
      "%1$d new message. Latest from %2$s: %3$s");
  auto many = p.announce(
      "ar", Kind::GroupIn, 2, Category::Two, "Crew",
      "Alex", "yo",
      "%1$d group. Latest in %2$s from %3$s: %4$s");
  auto badCat = p.announce(
      "ja", Kind::Local, 2, Category::One, "", "Alex",
      "hi", "%1$d %2$s %3$s");
  auto zero = p.announce(
      "en", Kind::Local, 0, Category::Other, "", "Alex",
      "hi", "%1$d %2$s %3$s");
  auto blankChan = p.announce(
      "en", Kind::ConferenceIn, 3, Category::Other, " ",
      "Alex", "hi", "%1$d %2$s %3$s %4$s");
  auto missing = p.announce(
      "fr", Kind::Group, 3, Category::Other, "", "Alex",
      "hi", " ");
  auto unknown = p.announce(
      "xx", Kind::Local, 3, Category::Other, "", "Alex",
      "hi", "%1$d %2$s %3$s");
  auto malformed = p.announce(
      "en", Kind::Local, 3, Category::Other, "", "Alex",
      "hi", "%1$s %2$s %3$s");
  bool ordered = true;
  for (int i = 1; i < kKeyCount; ++i)
    ordered = ordered &&
              std::strcmp(kKeys[i - 1], kKeys[i]) < 0;
  const int r = p.renders(), f = p.refusals(),
            ks = p.keyShown();
  p.teardown();
  auto after = p.announce(
      "en", Kind::Local, 1, Category::One, "", "Alex",
      "hi", "%1$d %2$s %3$s");
  return kCycle == 833 && kDecisions == 4 &&
         kKeyCount == 5 && kLocaleCount == 11 &&
         ordered && categorySetSize("ar") == 6 &&
         categorySetSize("ru") == 4 &&
         categorySetSize("pt-rBR") == 3 &&
         categorySetSize("zh-rCN") == 1 &&
         categorySetSize("xx") == 0 && one &&
         *one == "1 new message. Latest from Alex: "
                 "hi %1$d" &&
         many &&
         *many == "2 group. Latest in Crew from Alex: yo" &&
         !badCat && !zero && !blankChan && missing &&
         *missing == kKeys[2] && unknown &&
         *unknown == kKeys[4] && !malformed && r == 4 &&
         f == 4 && ks == 2 && !after;
}

}  // namespace linkpoint::chatannounceplural
