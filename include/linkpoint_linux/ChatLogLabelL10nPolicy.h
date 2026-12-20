/* ChatLogLabelL10nPolicy - c806.
 * Origin: queued Android b6765983
 * "i18n(social): localize chat log channel
 * and author labels" (12f exact via gh.py;
 * newest Android c7305484 is a CI compile
 * fix + Spotless collapse, no user-facing
 * contract). Android exact:
 * ChatLogHistorySheet hardcoded All /
 * All Channels / All (count), export
 * open-error, share subject + chooser
 * title, You/Incoming/Outgoing; all now
 * resolve through 9 social_logs_* keys
 * x11 locales. Chooser title defaults to
 * localized string, explicit caller title
 * still wins. Linux gap grep-verified:
 * none of the 9 keys existed. Translated
 * to Linux parameters: Qt6 desktop,
 * mouse+keyboard, multi-window, Filament
 * Vulkan over base linuxX64/linuxArm64
 * C ABI; chat-log sheet is a Qt dialog,
 * export via QFileDialog/XDG, share via
 * desktop handler; KEY + label contract
 * is shared, no Compose parameter copied.
 *
 * D-C806-1 catalogue: exactly 9 keys, all
 *   new x11, KEY-only, sorted:
 *   social_logs_author_incoming,
 *   social_logs_author_outgoing,
 *   social_logs_author_you,
 *   social_logs_channel_all,
 *   social_logs_channel_all_channels,
 *   social_logs_channel_all_count (%1$d),
 *   social_logs_export_open_failed,
 *   social_logs_share_chooser_title,
 *   social_logs_share_subject (%1$s);
 *   other social_logs_* keys (clear,
 *   search, record, status) NOT duplicated.
 * D-C806-2 channel labels: placeholder
 *   channel list uses channel_all; selected
 *   All uses channel_all_channels (distinct
 *   keys, never swapped); All chip (inline
 *   and overflow alike) formats
 *   channel_all_count with totalStoredCount
 *   exactly once, count >= 0; a specific
 *   channel label is verbatim, absent label
 *   falls back to the channel id verbatim.
 * D-C806-3 authorship: visible prefix is
 *   author_you iff outgoing else
 *   author_incoming; AT-SPI state is
 *   author_outgoing iff outgoing else
 *   author_incoming (asymmetry preserved);
 *   sender name verbatim, never localized.
 * D-C806-4 export/share + consumer: export
 *   open failure resolves
 *   export_open_failed alone; share subject
 *   formats share_subject with the account
 *   label verbatim exactly once; chooser
 *   title is the explicit caller title
 *   verbatim when present (even blank, as
 *   Android null-coalescing), else resolved
 *   share_chooser_title; missing locale
 *   shows the KEY itself; stable Qt
 *   objectNames never localized; polite
 *   AT-SPI announcement is the label/state
 *   alone; counters per surface plus
 *   unknown-key; teardown clears counters
 *   and refuses until re-created.
 * Defects not copied: hardcoded English
 * All/You/Incoming/Outgoing/share
 * literals; English masking a missing
 * locale; All vs All Channels key swap;
 * count dropped/duplicated/negative;
 * channel id or sender localized;
 * explicit chooser title overridden;
 * localized objectNames.
 */
#pragma once
#include <cstdint>
#include <cstring>
#include <string>

namespace linkpoint::chatloglabel {

inline constexpr int kCycle = 806;
inline constexpr int kDecisions = 4;
inline constexpr int kKeyCount = 9;
inline constexpr int kNewKeyCount = 9;
inline constexpr int kLocaleCount = 11;
inline constexpr const char* kAuthorIncomingKey =
    "social_logs_author_incoming";
inline constexpr const char* kAuthorOutgoingKey =
    "social_logs_author_outgoing";
inline constexpr const char* kAuthorYouKey =
    "social_logs_author_you";
inline constexpr const char* kChannelAllKey =
    "social_logs_channel_all";
inline constexpr const char* kChannelAllChannelsKey =
    "social_logs_channel_all_channels";
inline constexpr const char* kChannelAllCountKey =
    "social_logs_channel_all_count";
inline constexpr const char* kExportOpenFailedKey =
    "social_logs_export_open_failed";
inline constexpr const char* kShareChooserTitleKey =
    "social_logs_share_chooser_title";
inline constexpr const char* kShareSubjectKey =
    "social_logs_share_subject";
inline constexpr const char* kStatusObjectName =
    "chat_log_label_l10n_status";
inline constexpr const char* kStatusKey =
    "social.chat_log_label.l10n_status";
inline constexpr const char* kUnknownKey =
    "chat_log_label_l10n_unknown_key";

inline bool isKnownKey(const char* key) {
  if (!key) return false;
  const char* keys[] = {
      kAuthorIncomingKey, kAuthorOutgoingKey,
      kAuthorYouKey, kChannelAllKey,
      kChannelAllChannelsKey, kChannelAllCountKey,
      kExportOpenFailedKey, kShareChooserTitleKey,
      kShareSubjectKey};
  for (const char* k : keys)
    if (std::strcmp(key, k) == 0) return true;
  return false;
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
  const char* key = kUnknownKey;
  const char* objectName = kStatusObjectName;
  bool valid = false;
  bool keyShown = false;
  std::string announcement() const { return text; }
};

inline Label plain(const char* key,
                   const char* objectName,
                   const std::string& resolved) {
  Label out;
  out.key = key;
  out.objectName = objectName;
  out.valid = true;
  if (!blank(resolved)) {
    out.text = resolved;
  } else {
    out.text = key;
    out.keyShown = true;
  }
  return out;
}

/* Exactly one placeholder of the given kind. */
inline bool formatOnce(const std::string& fmt,
                       const char* placeholder,
                       const std::string& arg,
                       std::string* out) {
  std::size_t pos = fmt.find(placeholder);
  if (pos == std::string::npos) return false;
  if (fmt.find(placeholder, pos + 1) !=
      std::string::npos)
    return false;
  /* No other conversion may ride along. */
  for (std::size_t i = 0; i < fmt.size(); ++i) {
    if (fmt[i] == '%' && i != pos &&
        !(i + 1 < fmt.size() && fmt[i + 1] == '%'))
      return false;
    if (fmt[i] == '%' && i + 1 < fmt.size() &&
        fmt[i + 1] == '%')
      ++i;
  }
  *out = fmt.substr(0, pos) + arg +
         fmt.substr(pos + std::strlen(placeholder));
  return true;
}

inline Label channelAll(const std::string& resolved) {
  return plain(kChannelAllKey, "chat_logs_channel_all",
               resolved);
}
inline Label selectedAll(const std::string& resolved) {
  return plain(kChannelAllChannelsKey,
               "chat_logs_selected_channel", resolved);
}
inline Label allChip(const std::string& resolvedFmt,
                     int64_t totalStoredCount) {
  Label out;
  out.key = kChannelAllCountKey;
  out.objectName = "chat_logs_filter_all";
  if (totalStoredCount < 0) return out;
  if (blank(resolvedFmt)) {
    out.text = kChannelAllCountKey;
    out.keyShown = true;
    out.valid = true;
    return out;
  }
  out.valid = formatOnce(
      resolvedFmt, "%1$d",
      std::to_string(totalStoredCount), &out.text);
  return out;
}
inline Label specificChannel(
    const std::string& channelId,
    const std::string& label, bool hasLabel) {
  Label out;
  out.objectName = "chat_logs_filter_channel";
  out.valid = !channelId.empty();
  if (out.valid)
    out.text = hasLabel ? label : channelId;
  return out;
}
inline Label authorPrefix(bool outgoing,
                          const std::string& you,
                          const std::string& incoming) {
  return outgoing
             ? plain(kAuthorYouKey,
                     "chat_logs_author_prefix", you)
             : plain(kAuthorIncomingKey,
                     "chat_logs_author_prefix", incoming);
}
inline Label authorState(bool outgoing,
                         const std::string& outgoingLabel,
                         const std::string& incoming) {
  return outgoing
             ? plain(kAuthorOutgoingKey,
                     "chat_logs_author_state",
                     outgoingLabel)
             : plain(kAuthorIncomingKey,
                     "chat_logs_author_state", incoming);
}
inline Label exportOpenFailed(
    const std::string& resolved) {
  return plain(kExportOpenFailedKey,
               "chat_logs_export_status", resolved);
}
inline Label shareSubject(const std::string& resolvedFmt,
                          const std::string& account) {
  Label out;
  out.key = kShareSubjectKey;
  out.objectName = "chat_logs_share_subject";
  if (blank(resolvedFmt)) {
    out.text = kShareSubjectKey;
    out.keyShown = true;
    out.valid = true;
    return out;
  }
  out.valid =
      formatOnce(resolvedFmt, "%1$s", account, &out.text);
  return out;
}
inline Label chooserTitle(bool hasExplicit,
                          const std::string& explicitTitle,
                          const std::string& resolved) {
  if (hasExplicit) {
    Label out;
    out.key = kShareChooserTitleKey;
    out.objectName = "chat_logs_share_chooser";
    out.text = explicitTitle;
    out.valid = true;
    return out;
  }
  return plain(kShareChooserTitleKey,
               "chat_logs_share_chooser", resolved);
}

class Policy {
 public:
  Label channel(const std::string& resolved) {
    if (tornDown_) return refused();
    ++channel_;
    return channelAll(resolved);
  }
  Label chip(const std::string& fmt, int64_t count) {
    if (tornDown_) return refused();
    ++channel_;
    return allChip(fmt, count);
  }
  Label author(bool outgoing, const std::string& a,
               const std::string& b) {
    if (tornDown_) return refused();
    ++author_;
    return authorPrefix(outgoing, a, b);
  }
  Label share(const std::string& fmt,
              const std::string& account) {
    if (tornDown_) return refused();
    ++share_;
    return shareSubject(fmt, account);
  }
  const char* resolveKey(const char* key) {
    if (tornDown_ || !isKnownKey(key)) {
      if (!tornDown_) ++unknown_;
      return key ? key : kUnknownKey;
    }
    return key;
  }
  int64_t channelCount() const { return channel_; }
  int64_t authorCount() const { return author_; }
  int64_t shareCount() const { return share_; }
  int64_t unknown() const { return unknown_; }
  bool tornDown() const { return tornDown_; }
  std::string status() const {
    return tornDown_ ? "torn_down" : kStatusKey;
  }
  void teardown() {
    channel_ = author_ = share_ = unknown_ = 0;
    tornDown_ = true;
  }

 private:
  Label refused() {
    Label out;
    out.text = kUnknownKey;
    out.keyShown = true;
    return out;
  }
  bool tornDown_ = false;
  int64_t channel_ = 0, author_ = 0;
  int64_t share_ = 0, unknown_ = 0;
};

inline bool chatLogLabelOk806() {
  Policy p;
  auto all = p.channel("Alle");
  auto sel = selectedAll("Alle Kanaele");
  auto chip = p.chip("Alle (%1$d)", 42);
  auto chipBad = allChip("Alle (%1$d) (%1$d)", 1);
  auto chipNeg = allChip("Alle (%1$d)", -1);
  auto spec = specificChannel("grp-1", "Gruppe", true);
  auto specFallback =
      specificChannel("grp-1", "", false);
  auto you = p.author(true, "Du", "Eingehend");
  auto inc = authorPrefix(false, "Du", "Eingehend");
  auto stateOut =
      authorState(true, "Ausgehend", "Eingehend");
  auto stateIn =
      authorState(false, "Ausgehend", "Eingehend");
  auto exp = exportOpenFailed("Oeffnen-x");
  auto subj = p.share("Chatlog - %1$s", "Kal");
  auto subjBad = shareSubject("Chatlog", "Kal");
  auto chooser = chooserTitle(false, "", "Teilen-x");
  auto chooserExplicit =
      chooserTitle(true, "", "Teilen-x");
  auto missing = channelAll(" ");
  const char* sorted[] = {
      kAuthorIncomingKey, kAuthorOutgoingKey,
      kAuthorYouKey, kChannelAllKey,
      kChannelAllChannelsKey, kChannelAllCountKey,
      kExportOpenFailedKey, kShareChooserTitleKey,
      kShareSubjectKey};
  bool ordered = true;
  for (int i = 1; i < kKeyCount; ++i)
    ordered = ordered &&
              std::strcmp(sorted[i - 1], sorted[i]) < 0 &&
              isKnownKey(sorted[i]);
  return kCycle == 806 && kDecisions == 4 &&
         kKeyCount == 9 && kNewKeyCount == 9 &&
         kLocaleCount == 11 && ordered &&
         !isKnownKey("social_logs_clear_cd") &&
         all.text == "Alle" && sel.text == "Alle Kanaele" &&
         std::strcmp(all.key, sel.key) != 0 &&
         chip.valid && chip.text == "Alle (42)" &&
         !chipBad.valid && !chipNeg.valid &&
         spec.text == "Gruppe" &&
         specFallback.text == "grp-1" &&
         you.text == "Du" && inc.text == "Eingehend" &&
         stateOut.text == "Ausgehend" &&
         stateIn.text == "Eingehend" &&
         exp.text == "Oeffnen-x" &&
         subj.valid && subj.text == "Chatlog - Kal" &&
         !subjBad.valid && chooser.text == "Teilen-x" &&
         chooserExplicit.valid &&
         chooserExplicit.text.empty() &&
         missing.keyShown &&
         missing.text == kChannelAllKey &&
         p.channelCount() == 2 &&
         p.authorCount() == 1 && p.shareCount() == 1 &&
         p.unknown() == 0;
}

}  // namespace linkpoint::chatloglabel
