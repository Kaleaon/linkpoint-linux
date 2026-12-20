/* HostLabelL10nPolicy - c815.
 * Origin: Android ae0ffcbd "i18n(shell):
 * localize web-link chat title and Traveller
 * fallback name" (11bfb72d..52625c64 19c,
 * mostly merges; capture/mic/local-texture
 * hardening keys queued separately; Apple
 * 0d9381e8..3de8f8e0 login-failure/bug-report
 * i18n + dependabot). ViewerHost hardcoded
 * "Web link in chat" as the WEB_LINK
 * notification title and "Traveller" as the
 * empty-display-name fallback for a local
 * world session; fix adds
 * notification_web_link_in_chat and
 * world_traveller_fallback_name x11 via a
 * localizedHostString helper. Linux gap
 * grep-verified: neither key existed.
 * Translated to Linux parameters: Qt6
 * desktop, mouse+keyboard, multi-window,
 * Filament Vulkan over base linuxX64/
 * linuxArm64 C ABI; notification is a Qt
 * desktop notification / in-window banner,
 * KEY contract shared, no Compose/Android
 * notification-channel parameter copied.
 * Missing locale = KEY.
 *
 * D-C815-1 catalogue: 2 keys sorted,
 *   KEY-only, x11 locales; neither takes a
 *   conversion; a template carrying any
 *   conversion is invalid.
 * D-C815-2 web-link notification: title is
 *   the resolved notification_web_link_in_
 *   chat key alone; category LINKS, kind
 *   WEB_LINK, id prefix chat_link_ stay
 *   distinct and unlocalized; subtitle is
 *   the cleaned sender verbatim and body
 *   verbatim — sender/body are user content,
 *   never localized, masked, or swapped
 *   into the title.
 * D-C815-3 Traveller fallback: display name
 *   is trimmed first; a non-empty trimmed
 *   name is used verbatim and never replaced
 *   by the fallback; empty or whitespace-
 *   only falls back to the resolved
 *   world_traveller_fallback_name key.
 * D-C815-4 consumer: missing locale shows
 *   the KEY itself, never English; stable
 *   Qt objectNames never localized; polite
 *   AT-SPI announcement is the title /
 *   fallback text alone; counters per
 *   surface plus unknown-key; teardown
 *   clears/refuses.
 * Defects not copied: hardcoded English,
 * English masking, title/subtitle/body
 * swap, sender or body localized, fallback
 * overriding a real name, untrimmed name
 * kept, category/kind/id localized or
 * collapsed, arg invention, localized
 * objectNames.
 */
#pragma once
#include <cstdint>
#include <cstring>
#include <string>

namespace linkpoint::hostlabel {

inline constexpr int kCycle = 815;
inline constexpr int kDecisions = 4;
inline constexpr int kKeyCount = 2;
inline constexpr int kNewKeyCount = 2;
inline constexpr int kLocaleCount = 11;
inline constexpr const char* kWebLinkTitleKey =
    "notification_web_link_in_chat";
inline constexpr const char* kTravellerFallbackKey =
    "world_traveller_fallback_name";
inline constexpr const char* kStatusObjectName =
    "host_label_l10n_status";
inline constexpr const char* kStatusKey =
    "shell.host_label.l10n_status";
inline constexpr const char* kUnknownKey =
    "host_label_l10n_unknown_key";
inline constexpr const char* kWebLinkIdPrefix =
    "chat_link_";

inline const char* const* catalogue() {
  static const char* keys[] = {kWebLinkTitleKey,
                               kTravellerFallbackKey};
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
inline std::string trimmed(const std::string& s) {
  std::size_t b = 0, e = s.size();
  auto ws = [](char c) {
    return c == ' ' || c == '\t' || c == '\r' ||
           c == '\n' || c == '\f' || c == '\v';
  };
  while (b < e && ws(s[b])) ++b;
  while (e > b && ws(s[e - 1])) --e;
  return s.substr(b, e - b);
}

struct Message {
  std::string text;
  const char* key = kUnknownKey;
  const char* objectName = kStatusObjectName;
  bool valid = false;
  bool keyShown = false;
  bool fallbackUsed = false;
  std::string announcement() const { return text; }
};

inline Message finish(const char* key,
                      const char* objectName,
                      const std::string& resolved) {
  Message out;
  out.key = key;
  out.objectName = objectName;
  if (blank(resolved)) {
    out.text = key;
    out.keyShown = true;
    out.valid = true;
    return out;
  }
  if (resolved.find('%') != std::string::npos)
    return out;
  out.text = resolved;
  out.valid = true;
  return out;
}

enum class Category { Links, Other };
enum class Kind { WebLink, Other };
struct WebLinkNotification {
  Message title;
  std::string subtitle;
  std::string body;
  Category category = Category::Links;
  Kind kind = Kind::WebLink;
  const char* idPrefix = kWebLinkIdPrefix;
};
inline WebLinkNotification webLinkNotification(
    const std::string& resolvedTitle,
    const std::string& cleanSender,
    const std::string& body) {
  WebLinkNotification out;
  out.title = finish(kWebLinkTitleKey,
                     "notification_web_link_title",
                     resolvedTitle);
  out.subtitle = cleanSender;
  out.body = body;
  return out;
}

inline Message travellerDisplayName(
    const std::string& displayName,
    const std::string& resolvedFallback) {
  std::string name = trimmed(displayName);
  if (!name.empty()) {
    Message out;
    out.key = kTravellerFallbackKey;
    out.objectName = "world_traveller_display_name";
    out.text = name;
    out.valid = true;
    return out;
  }
  Message out = finish(kTravellerFallbackKey,
                       "world_traveller_display_name",
                       resolvedFallback);
  out.fallbackUsed = out.valid;
  return out;
}

class Policy {
 public:
  WebLinkNotification webLink(
      const std::string& resolvedTitle,
      const std::string& cleanSender,
      const std::string& body) {
    if (tornDown_) {
      WebLinkNotification out;
      out.title.text = kUnknownKey;
      out.title.keyShown = true;
      return out;
    }
    ++webLink_;
    return webLinkNotification(resolvedTitle,
                               cleanSender, body);
  }
  Message traveller(const std::string& displayName,
                    const std::string& resolvedFallback) {
    if (tornDown_) return refused();
    ++traveller_;
    return travellerDisplayName(displayName,
                                resolvedFallback);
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
    ++label_;
    return finish(key, kStatusObjectName, resolved);
  }
  const char* resolveKey(const char* key) {
    if (tornDown_ || !isKnownKey(key)) {
      if (!tornDown_) ++unknown_;
      return key ? key : kUnknownKey;
    }
    return key;
  }
  int64_t webLinkCount() const { return webLink_; }
  int64_t travellerCount() const { return traveller_; }
  int64_t labelCount() const { return label_; }
  int64_t unknown() const { return unknown_; }
  bool tornDown() const { return tornDown_; }
  std::string status() const {
    return tornDown_ ? "torn_down" : kStatusKey;
  }
  void teardown() {
    webLink_ = traveller_ = label_ = unknown_ = 0;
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
  int64_t webLink_ = 0, traveller_ = 0, label_ = 0,
          unknown_ = 0;
};

inline bool hostLabelOk815() {
  Policy p;
  auto note = p.webLink("WEBLINK-x", "Alice Resident",
                        "see https://example.invalid/x");
  auto named = p.traveller("  Kal  ", "TRAVELLER-x");
  auto empty = travellerDisplayName("", "TRAVELLER-x");
  auto spaces =
      travellerDisplayName(" \t\n ", "TRAVELLER-x");
  auto missing = webLinkNotification(" ", "Bob", "hi");
  auto stray = travellerDisplayName("", "T %1$s");
  bool ordered = true;
  for (int i = 1; i < kKeyCount; ++i)
    ordered = ordered &&
              std::strcmp(catalogue()[i - 1],
                          catalogue()[i]) < 0 &&
              isKnownKey(catalogue()[i]);
  return kCycle == 815 && kDecisions == 4 &&
         kKeyCount == 2 && kNewKeyCount == 2 &&
         kLocaleCount == 11 && ordered &&
         !isKnownKey("notification_web_link_unknown") &&
         note.title.key == kWebLinkTitleKey &&
         note.title.text == "WEBLINK-x" &&
         note.subtitle == "Alice Resident" &&
         note.body == "see https://example.invalid/x" &&
         note.category == Category::Links &&
         note.kind == Kind::WebLink &&
         std::strcmp(note.idPrefix, "chat_link_") == 0 &&
         named.text == "Kal" && !named.fallbackUsed &&
         empty.text == "TRAVELLER-x" &&
         empty.fallbackUsed &&
         empty.key == kTravellerFallbackKey &&
         spaces.text == "TRAVELLER-x" &&
         spaces.fallbackUsed && missing.title.keyShown &&
         missing.title.text == kWebLinkTitleKey &&
         missing.subtitle == "Bob" && !stray.valid &&
         p.webLinkCount() == 1 &&
         p.travellerCount() == 1 && p.unknown() == 0;
}

}  // namespace linkpoint::hostlabel
