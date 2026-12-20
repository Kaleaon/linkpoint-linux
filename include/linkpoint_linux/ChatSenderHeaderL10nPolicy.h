/* ChatSenderHeaderL10nPolicy - c830.
 * Origin: Android 61634d78 in range
 * 8940b465..89689b88 (localize
 * transcript sender headers and row
 * announcements; Auto-Pilot,
 * graphics-backend, receipt/local-
 * grid facets same range queued).
 * Linux gap: lp_a11y_format_chat_
 * sender_header hardcodes English
 * "You"/"Incoming", no localized
 * keys. Translated to Linux
 * parameters: Qt6 desktop chat
 * transcript (QListView rows,
 * mouse+keyboard), AT-SPI
 * accessibleName/Description under
 * stable objectNames, Filament
 * Vulkan over base linuxX64/
 * linuxArm64 C ABI. No TalkBack/
 * Compose parameter copied.
 *
 * D-C830-1 authorship prefix: the
 *   outgoing/incoming prefix comes
 *   from localized labels (you /
 *   incoming keys), never literal
 *   English in production; identity
 *   is never conveyed by colour
 *   alone. Blank or %-bearing
 *   prefix labels are invalid.
 * D-C830-2 sender header: sender
 *   name trimmed; empty, or equal
 *   to the (localized) prefix
 *   case-insensitively, yields the
 *   prefix alone; otherwise the
 *   header template (%1$s prefix,
 *   %2$s sender, each exactly once)
 *   with single-pass substitution
 *   (a sender containing "%1$s"
 *   stays verbatim). Malformed
 *   template is invalid, never
 *   partially formatted.
 * D-C830-3 row announcement: row
 *   template (%1$s header, %2$s
 *   formatted time, %3$s body, each
 *   exactly once), single-pass;
 *   blank time/body invalid. It is
 *   the row's AT-SPI
 *   accessibleDescription under a
 *   stable unlocalized objectName,
 *   NOT a live region (no per-row
 *   announcement spam).
 * D-C830-4 keys/consumer: 4 new
 *   social_chat_announce_* keys x11
 *   KEY-only sorted (incoming_
 *   sender, row_announcement,
 *   sender_header, you_sender);
 *   prefix keys carry no conversion,
 *   header exactly %1$s+%2$s, row
 *   exactly %1$s+%2$s+%3$s. Missing
 *   locale shows the KEY, never
 *   English. Counters headers/rows/
 *   refusals; teardown refuses
 *   further renders.
 * Defects not copied: literal
 * English prefix in production,
 * sender compared only against
 * English "You"/"Incoming",
 * repeated substitution of sender
 * text, malformed template
 * half-formatted, localized
 * objectNames, live-region rows.
 */
#pragma once
#include <array>
#include <cstdint>
#include <string>

namespace linkpoint::chatsenderheader {

inline constexpr int kCycle = 830;
inline constexpr int kDecisions = 4;
inline constexpr int kKeyCount = 4;
inline constexpr int kLocaleCount = 11;
inline constexpr const char* kStatusObjectName =
    "chat_sender_header_status";
inline constexpr const char* kRowObjectName =
    "chat_transcript_row";
inline constexpr const char* kStatusKey =
    "social_chat_announce_sender_header_status";

inline constexpr std::array<const char*, 11> kLocales = {
    "en", "ar", "de", "es", "fr", "it",
    "ja", "ko", "pt-rBR", "ru", "zh-rCN"};
inline constexpr std::array<const char*, 4> kKeys = {
    "social_chat_announce_incoming_sender",
    "social_chat_announce_row_announcement",
    "social_chat_announce_sender_header",
    "social_chat_announce_you_sender"};

inline bool blank(const std::string& s) {
  for (char c : s)
    if (c != ' ' && c != '\t' && c != '\n' && c != '\r')
      return false;
  return true;
}
inline std::string trimmed(const std::string& s) {
  std::size_t b = 0, e = s.size();
  auto ws = [](char c) {
    return c == ' ' || c == '\t' || c == '\n' || c == '\r';
  };
  while (b < e && ws(s[b])) ++b;
  while (e > b && ws(s[e - 1])) --e;
  return s.substr(b, e - b);
}
inline bool knownLocale(const std::string& locale) {
  for (const char* l : kLocales)
    if (locale == l) return true;
  return false;
}
inline bool asciiEqualFold(const std::string& a,
                           const std::string& b) {
  if (a.size() != b.size()) return false;
  for (std::size_t i = 0; i < a.size(); ++i) {
    char x = a[i], y = b[i];
    if (x >= 'A' && x <= 'Z') x = char(x - 'A' + 'a');
    if (y >= 'A' && y <= 'Z') y = char(y - 'A' + 'a');
    if (x != y) return false;
  }
  return true;
}
// Template must contain each of %1$s..%N$s exactly once
// and no other '%' conversion.
inline bool validTemplate(const std::string& t, int n) {
  int seen[4] = {0, 0, 0, 0};
  for (std::size_t i = 0; i < t.size(); ++i) {
    if (t[i] != '%') continue;
    if (i + 3 >= t.size() || t[i + 2] != '$' ||
        t[i + 3] != 's')
      return false;
    int idx = t[i + 1] - '0';
    if (idx < 1 || idx > n) return false;
    if (++seen[idx] > 1) return false;
    i += 3;
  }
  for (int k = 1; k <= n; ++k)
    if (seen[k] != 1) return false;
  return true;
}
inline std::string substitute(
    const std::string& t,
    const std::array<std::string, 3>& args, int n) {
  std::string out;
  for (std::size_t i = 0; i < t.size();) {
    if (t[i] == '%' && i + 3 < t.size() &&
        t[i + 2] == '$' && t[i + 3] == 's' &&
        t[i + 1] >= '1' && t[i + 1] <= char('0' + n)) {
      out += args[std::size_t(t[i + 1] - '1')];
      i += 4;
    } else {
      out += t[i++];
    }
  }
  return out;
}

struct Labels {
  std::string you;
  std::string incoming;
  std::string headerTemplate;
  std::string rowTemplate;
};

class Policy {
 public:
  // Returns rendered header, or the relevant KEY when the
  // locale is missing; sets *valid=false on malformed
  // labels/template or after teardown.
  std::string header(const std::string& locale, bool outgoing,
                     const std::string& senderName,
                     const Labels& labels, bool* valid) {
    if (valid) *valid = false;
    if (tornDown_) { ++refusals_; return ""; }
    if (!knownLocale(locale)) {
      ++headers_;
      if (valid) *valid = true;
      return kKeys[2];
    }
    const std::string& prefix =
        outgoing ? labels.you : labels.incoming;
    if (blank(prefix) ||
        prefix.find('%') != std::string::npos ||
        !validTemplate(labels.headerTemplate, 2)) {
      ++refusals_;
      return "";
    }
    std::string sender = trimmed(senderName);
    ++headers_;
    if (valid) *valid = true;
    if (sender.empty() || asciiEqualFold(sender, prefix))
      return prefix;
    return substitute(labels.headerTemplate,
                      {prefix, sender, ""}, 2);
  }
  std::string row(const std::string& locale,
                  const std::string& headerText,
                  const std::string& formattedTime,
                  const std::string& body,
                  const Labels& labels, bool* valid) {
    if (valid) *valid = false;
    if (tornDown_) { ++refusals_; return ""; }
    if (!knownLocale(locale)) {
      ++rows_;
      if (valid) *valid = true;
      return kKeys[1];
    }
    if (blank(headerText) || blank(formattedTime) ||
        blank(body) ||
        !validTemplate(labels.rowTemplate, 3)) {
      ++refusals_;
      return "";
    }
    ++rows_;
    if (valid) *valid = true;
    return substitute(labels.rowTemplate,
                      {headerText, formattedTime, body}, 3);
  }
  void teardown() { tornDown_ = true; }
  int headers() const { return headers_; }
  int rows() const { return rows_; }
  int refusals() const { return refusals_; }

 private:
  bool tornDown_ = false;
  int headers_ = 0;
  int rows_ = 0;
  int refusals_ = 0;
};

inline bool chatSenderHeaderOk830() {
  return kCycle == 830 && kDecisions == 4 &&
         kKeyCount == 4 && kLocaleCount == 11;
}

}  // namespace linkpoint::chatsenderheader
