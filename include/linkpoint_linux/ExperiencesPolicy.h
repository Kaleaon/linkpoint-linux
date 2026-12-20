/* ExperiencesPolicy - c835.
 * Origin: newest Android
 * 54183e81..7a707b94 = CI
 * reliability only; newest
 * Apple e04c31d4..dd0998e0 =
 * s1663 plural-specifier test +
 * Picker baseline. Neither delta
 * carries a product contract.
 * Fallback queued Experiences:
 * Android ExperienceProtocol.kt
 * (verified at 7a707b94) parses
 * ExperiencePermissionRequest /
 * ExperienceMessage events and
 * Agent/RegionExperiences caps.
 * Linux had no Experiences
 * policy. Translated to Linux
 * parameters: Qt6 desktop
 * dialog (mouse+keyboard,
 * multi-window), stable
 * unlocalized objectName,
 * AT-SPI, Filament Vulkan over
 * base linuxX64/linuxArm64 C
 * ABI. No Compose/SwiftUI
 * surface copied; no protocol
 * behaviour invented - every
 * rule below is the Android
 * parser's.
 *
 * D-C835-1 prompt gate: a
 *   permission prompt exists
 *   only with a valid non-nil
 *   experience UUID (trimmed,
 *   canonical 8-4-4-4-12 hex;
 *   nil/malformed/blank -> no
 *   prompt, never a default).
 *   Display fields are the
 *   first non-blank trimmed
 *   alias, else empty.
 * D-C835-2 notice gate: an
 *   ExperienceMessage with a
 *   blank message is dropped;
 *   modal is true only for
 *   boolean true or a nonzero
 *   number, anything else
 *   false (never guessed).
 * D-C835-3 lists + decisions:
 *   UUID lists dedupe in
 *   first-seen order, nil and
 *   malformed filtered.
 *   Decision payload keys:
 *   ALLOW->allowed,
 *   BLOCK->blocked,
 *   IGNORE->no server write;
 *   management FORGET->forget.
 *   Region payload keys are
 *   trusted/allowed/blocked.
 * D-C835-4 capability queries:
 *   GetExperienceInfo repeats
 *   experience_id for unique
 *   non-nil ids (? or &
 *   separator; empty set leaves
 *   the cap URL unchanged).
 *   FindExperienceByName clamps
 *   page>=1, page_size 1..100,
 *   trims and URL-encodes the
 *   query (URLEncoder rules).
 *   Counters + teardown refuse.
 */
#pragma once

#include <cctype>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace linkpoint::experiences {

inline constexpr const char* kObjectName =
    "experiences_dialog";
inline constexpr int kFindDefaultPage = 1;
inline constexpr int kFindDefaultPageSize = 20;
inline constexpr int kFindMaxPageSize = 100;

inline std::string trim(const std::string& s) {
  size_t b = 0, e = s.size();
  while (b < e && std::isspace(
             static_cast<unsigned char>(s[b])))
    ++b;
  while (e > b && std::isspace(
             static_cast<unsigned char>(s[e - 1])))
    --e;
  return s.substr(b, e - b);
}

inline bool isNilUuid(const std::string& s) {
  return trim(s) ==
      "00000000-0000-0000-0000-000000000000";
}

// Canonical UUID text only; nil is not valid here
// (Android parseUuid rejects nil everywhere).
inline std::optional<std::string> validUuid(
    const std::string& raw) {
  const std::string s = trim(raw);
  if (s.size() != 36 || isNilUuid(s))
    return std::nullopt;
  for (size_t i = 0; i < s.size(); ++i) {
    const bool dash = i == 8 || i == 13 ||
                      i == 18 || i == 23;
    if (dash) {
      if (s[i] != '-') return std::nullopt;
    } else if (!std::isxdigit(
                   static_cast<unsigned char>(s[i]))) {
      return std::nullopt;
    }
  }
  std::string out = s;
  for (char& c : out)
    c = static_cast<char>(std::tolower(
        static_cast<unsigned char>(c)));
  return out;
}

inline std::string firstNonBlank(
    const std::vector<std::string>& values) {
  for (const auto& v : values) {
    const std::string t = trim(v);
    if (!t.empty()) return t;
  }
  return "";
}

struct Prompt {
  std::string experienceId;
  std::string experienceName;
  std::string objectName;
  std::string ownerName;
  std::string permissionMessage;
};

inline std::optional<Prompt> makePrompt(
    const std::string& experienceId,
    const std::vector<std::string>& names,
    const std::vector<std::string>& objects,
    const std::vector<std::string>& owners,
    const std::vector<std::string>& messages) {
  auto id = validUuid(experienceId);
  if (!id) return std::nullopt;
  return Prompt{*id, firstNonBlank(names),
                firstNonBlank(objects),
                firstNonBlank(owners),
                firstNonBlank(messages)};
}

enum class ModalRaw { BoolTrue, BoolFalse,
                      Number, Other };

inline bool modalValue(ModalRaw kind, int64_t n) {
  if (kind == ModalRaw::BoolTrue) return true;
  if (kind == ModalRaw::Number) return n != 0;
  return false;
}

struct Notice {
  std::string message;
  bool modal = false;
};

inline std::optional<Notice> makeNotice(
    const std::vector<std::string>& messages,
    ModalRaw kind, int64_t n) {
  const std::string m = firstNonBlank(messages);
  if (m.empty()) return std::nullopt;
  return Notice{m, modalValue(kind, n)};
}

inline std::vector<std::string> sanitize(
    const std::vector<std::string>& ids) {
  std::vector<std::string> out;
  for (const auto& raw : ids) {
    auto id = validUuid(raw);
    if (!id) continue;
    bool seen = false;
    for (const auto& o : out)
      if (o == *id) seen = true;
    if (!seen) out.push_back(*id);
  }
  return out;
}

enum class Decision { Allow, Block, Ignore };
enum class Action { Allow, Block, Forget };

// IGNORE is a local dismiss: no payload key, no
// server write (Android returns null payload).
inline std::optional<std::string> decisionKey(
    Decision d) {
  switch (d) {
    case Decision::Allow: return "allowed";
    case Decision::Block: return "blocked";
    case Decision::Ignore: return std::nullopt;
  }
  return std::nullopt;
}

inline std::string actionKey(Action a) {
  switch (a) {
    case Action::Allow: return "allowed";
    case Action::Block: return "blocked";
    case Action::Forget: return "forget";
  }
  return "";
}

inline std::vector<std::string> regionKeys() {
  return {"trusted", "allowed", "blocked"};
}

// java.net.URLEncoder UTF-8 form encoding.
inline std::string urlEncode(const std::string& s) {
  static const char* hex = "0123456789ABCDEF";
  std::string out;
  for (unsigned char c : s) {
    if (std::isalnum(c) || c == '.' || c == '-' ||
        c == '*' || c == '_') {
      out += static_cast<char>(c);
    } else if (c == ' ') {
      out += '+';
    } else {
      out += '%';
      out += hex[c >> 4];
      out += hex[c & 15];
    }
  }
  return out;
}

inline std::string getInfoUrl(
    const std::string& capUrl,
    const std::vector<std::string>& ids) {
  const auto unique = sanitize(ids);
  if (unique.empty()) return capUrl;
  std::string out = capUrl;
  out += capUrl.find('?') == std::string::npos
             ? '?'
             : '&';
  for (size_t i = 0; i < unique.size(); ++i) {
    if (i) out += '&';
    out += "experience_id=" + urlEncode(unique[i]);
  }
  return out;
}

inline std::string findByNameUrl(
    const std::string& capUrl,
    const std::string& query, int page,
    int pageSize) {
  if (page < 1) page = 1;
  if (pageSize < 1) pageSize = 1;
  if (pageSize > kFindMaxPageSize)
    pageSize = kFindMaxPageSize;
  return capUrl + "?page=" + std::to_string(page) +
         "&page_size=" + std::to_string(pageSize) +
         "&query=" + urlEncode(trim(query));
}

class Policy {
 public:
  std::optional<Prompt> prompt(
      const std::string& id,
      const std::vector<std::string>& names,
      const std::vector<std::string>& objects,
      const std::vector<std::string>& owners,
      const std::vector<std::string>& messages) {
    if (tornDown_) { ++refusals_; return std::nullopt; }
    auto p = makePrompt(id, names, objects, owners,
                        messages);
    if (p) ++prompts_; else ++refusals_;
    return p;
  }
  std::optional<Notice> notice(
      const std::vector<std::string>& messages,
      ModalRaw kind, int64_t n) {
    if (tornDown_) { ++refusals_; return std::nullopt; }
    auto v = makeNotice(messages, kind, n);
    if (v) ++notices_; else ++refusals_;
    return v;
  }
  void teardown() { tornDown_ = true; }
  int prompts() const { return prompts_; }
  int notices() const { return notices_; }
  int refusals() const { return refusals_; }

 private:
  bool tornDown_ = false;
  int prompts_ = 0;
  int notices_ = 0;
  int refusals_ = 0;
};

inline bool experiencesOk835() {
  const std::string id =
      "123e4567-e89b-12d3-a456-426614174000";
  auto p = makePrompt(" " + id + " ", {"", " Quest "},
                      {}, {}, {" Allow? "});
  auto bad = makePrompt(
      "00000000-0000-0000-0000-000000000000",
      {"X"}, {}, {}, {});
  auto n = makeNotice({"", " hi "}, ModalRaw::Number, 2);
  auto blank = makeNotice({"  "}, ModalRaw::BoolTrue, 0);
  const auto list = sanitize(
      {id, id, "junk",
       "00000000-0000-0000-0000-000000000000"});
  return p && p->experienceId == id &&
         p->experienceName == "Quest" && !bad && n &&
         n->modal && !blank && list.size() == 1 &&
         decisionKey(Decision::Allow) == "allowed" &&
         !decisionKey(Decision::Ignore) &&
         actionKey(Action::Forget) == "forget" &&
         getInfoUrl("https://cap/x", {}) ==
             "https://cap/x" &&
         findByNameUrl("https://cap/f", " a b ", 0, 999) ==
             "https://cap/f?page=1&page_size=100&query=a+b";
}

}  // namespace linkpoint::experiences
