/* ChatAssistCollapsePolicy - c849.
 * Origin: Apple 543ba699 s1679
 * "collapse idle chat assist strip,
 * inline recall trigger (Android
 * 86f23a98)"; Android d609245e..
 * 382c0ad3 itself is spotless-format
 * only, no product contract. iOS
 * showed the history row whenever
 * recall was possible (any sent
 * history); now the assist strip
 * renders only while @mention
 * suggestions or active sent-message
 * recall are present, collapsing to
 * zero height when idle, and the
 * recall entry point moves inline
 * into the composer row (history,
 * not recalling, empty draft).
 * Mention selection commits
 * immediately (no IME composing-span
 * deferral); hardware Up/Down recall
 * unchanged. Linux gap grep-verified:
 * c798 ChatComposerAssistPolicy has
 * history/mention but no idle
 * collapse, inline trigger, or
 * hasHistory. This policy sits
 * alongside c798; its buffer, store,
 * matcher and key handling are
 * untouched.
 * Translated to Linux parameters:
 * Qt6 desktop composer (mouse+
 * keyboard, resizable multi-window),
 * inline keyboard-focusable recall
 * button beside Send, stable
 * unlocalized objectName, AT-SPI
 * label from the reused c798 key,
 * base linuxX64/linuxArm64 C ABI.
 * No SwiftUI/Compose surface, 44pt
 * target, or chevron glyph copied;
 * layout is the Qt mount's (U-66).
 *
 * D-C849-1 strip collapse: history
 *   strip shows iff actively
 *   recalling; assist strip shows
 *   iff mention suggestions present
 *   or actively recalling; idle =
 *   collapsed to zero height, never
 *   a reserved empty row. Mere
 *   recall-possibility (history
 *   exists) never shows the strip.
 * D-C849-2 inline recall trigger:
 *   hasHistory = entry count > 0
 *   (negative refused); trigger
 *   shows iff hasHistory and not
 *   recalling and draft exactly
 *   empty (whitespace draft is
 *   non-empty, matching text.isEmpty
 *   upstream); objectName
 *   chat_composer_history_recall;
 *   label reuses c798
 *   social_chat_history_prev_cd,
 *   0 new keys.
 * D-C849-3 mention commit: a valid
 *   mention selection commits in the
 *   same event; an active input-
 *   method composing/preedit span
 *   never defers it. No selection =
 *   no commit. Hardware Up/Down
 *   recall stays c798's rule.
 * D-C849-4 label/counters: caller-
 *   resolved label blank/%-bearing
 *   or unknown locale shows the
 *   KEY, never English; counters
 *   strip-shown/collapsed/triggers/
 *   commits/key-shown/refusals;
 *   teardown refuses further work.
 * Defects not copied: idle strip
 * reserving composer height, recall
 * entry buried in an always-on row,
 * mention commit deferred past the
 * composing span.
 */
#pragma once
#include <array>
#include <cstdint>
#include <cstring>
#include <optional>
#include <string>

namespace linkpoint::chatassistcollapse {

inline constexpr int kCycle = 849;
inline constexpr int kDecisions = 4;
inline constexpr int kNewKeyCount = 0;
inline constexpr int kKeyCount = 1;
inline constexpr int kLocaleCount = 11;
inline constexpr const char* kRecallLabelKey =
    "social_chat_history_prev_cd";
inline constexpr std::array<const char*, 11> kLocales = {
    "en", "ar", "de", "es", "fr", "it",
    "ja", "ko", "pt-rBR", "ru", "zh-rCN"};
inline constexpr std::array<const char*, 2> kObjectNames = {
    "chat_composer_assist_strip",
    "chat_composer_history_recall"};

inline bool blank(const std::string& s) {
  return s.find_first_not_of(" \t\r\n\f\v") ==
         std::string::npos;
}
inline bool knownLocale(const std::string& locale) {
  for (const char* l : kLocales)
    if (locale == l) return true;
  return false;
}

class Policy {
 public:
  // D-C849-2: hasHistory from the c798 buffer size.
  std::optional<bool> hasHistory(int entryCount) {
    if (tornDown_ || entryCount < 0) {
      ++refusals_;
      return std::nullopt;
    }
    return entryCount > 0;
  }

  // D-C849-1: history strip iff actively recalling.
  std::optional<bool> showsHistoryStrip(bool isRecalling) {
    if (tornDown_) {
      ++refusals_;
      return std::nullopt;
    }
    if (isRecalling) ++stripShown_; else ++collapsed_;
    return isRecalling;
  }

  // D-C849-1: assist strip iff mentions or recall;
  // idle collapses to zero height.
  std::optional<bool> showsAssistStrip(
      int mentionSuggestions, bool isRecalling) {
    if (tornDown_ || mentionSuggestions < 0) {
      ++refusals_;
      return std::nullopt;
    }
    const bool show = mentionSuggestions > 0 || isRecalling;
    if (show) ++stripShown_; else ++collapsed_;
    return show;
  }

  // D-C849-2: inline trigger gating, exact-empty draft.
  std::optional<bool> showsInlineRecallTrigger(
      bool hasHistory, bool isRecalling,
      const std::string& draft) {
    if (tornDown_) {
      ++refusals_;
      return std::nullopt;
    }
    const bool show =
        hasHistory && !isRecalling && draft.empty();
    if (show) ++triggers_;
    return show;
  }

  // D-C849-3: mention selection commits immediately;
  // composing/preedit never defers it.
  std::optional<bool> commitMentionNow(
      bool hasSelection, bool composing) {
    (void)composing;  // never a deferral reason
    if (tornDown_ || !hasSelection) {
      ++refusals_;
      return std::nullopt;
    }
    ++commits_;
    return true;
  }

  // D-C849-4: reused label key, KEY on invalid.
  std::optional<std::string> recallLabel(
      const std::string& locale,
      const std::string& resolved) {
    if (tornDown_) {
      ++refusals_;
      return std::nullopt;
    }
    if (!knownLocale(locale) || blank(resolved) ||
        resolved.find('%') != std::string::npos) {
      ++keyShown_;
      return std::string(kRecallLabelKey);
    }
    return resolved;
  }

  void teardown() { tornDown_ = true; }
  int stripShown() const { return stripShown_; }
  int collapsed() const { return collapsed_; }
  int triggers() const { return triggers_; }
  int commits() const { return commits_; }
  int keyShown() const { return keyShown_; }
  int refusals() const { return refusals_; }

 private:
  bool tornDown_ = false;
  int stripShown_ = 0, collapsed_ = 0, triggers_ = 0;
  int commits_ = 0, keyShown_ = 0, refusals_ = 0;
};

inline bool chatAssistCollapseOk849() {
  Policy p;
  auto noHist = p.hasHistory(0);
  auto hist = p.hasHistory(3);
  auto negHist = p.hasHistory(-1);
  auto idleStrip = p.showsHistoryStrip(false);
  auto recallStrip = p.showsHistoryStrip(true);
  auto idleAssist = p.showsAssistStrip(0, false);
  auto mentionAssist = p.showsAssistStrip(2, false);
  auto trig = p.showsInlineRecallTrigger(true, false, "");
  auto trigNoHist =
      p.showsInlineRecallTrigger(false, false, "");
  auto trigRecalling =
      p.showsInlineRecallTrigger(true, true, "");
  auto trigDraft =
      p.showsInlineRecallTrigger(true, false, "hi");
  auto trigSpace =
      p.showsInlineRecallTrigger(true, false, " ");
  auto commit = p.commitMentionNow(true, true);
  auto noCommit = p.commitMentionNow(false, false);
  auto label = p.recallLabel("de", "Vorherige Nachricht");
  auto badLabel = p.recallLabel("xx", "x");
  const int ss = p.stripShown(), co = p.collapsed(),
            tr = p.triggers(), cm = p.commits(),
            ks = p.keyShown(), rf = p.refusals();
  p.teardown();
  auto after = p.showsHistoryStrip(true);
  return kCycle == 849 && kDecisions == 4 &&
         kNewKeyCount == 0 && kKeyCount == 1 &&
         kLocaleCount == 11 &&
         std::strcmp(kObjectNames[1],
                     "chat_composer_history_recall") == 0 &&
         noHist && !*noHist && hist && *hist && !negHist &&
         idleStrip && !*idleStrip && recallStrip &&
         *recallStrip && idleAssist && !*idleAssist &&
         mentionAssist && *mentionAssist && trig && *trig &&
         trigNoHist && !*trigNoHist && trigRecalling &&
         !*trigRecalling && trigDraft && !*trigDraft &&
         trigSpace && !*trigSpace && commit && *commit &&
         !noCommit && label &&
         *label == "Vorherige Nachricht" && badLabel &&
         *badLabel == kRecallLabelKey && ss == 2 &&
         co == 2 && tr == 1 && cm == 1 && ks == 1 &&
         rf == 2 && !after;
}

}  // namespace linkpoint::chatassistcollapse
