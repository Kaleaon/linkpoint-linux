/* ClipboardPasteRootL10nPolicy - c809.
 * Origin: Android fc103711 "i18n(inventory):
 * localize clipboard paste root-folder
 * fallback" (a9d51b36..6d03a6f5 5c/80f;
 * Apple ba46bc63..eb5b93b8 Experiences UI
 * queued, not this chunk). Both clipboard
 * paste notices fell back to hardcoded
 * English "My Inventory" for a blank target
 * folder name while the surrounding
 * pasted/pasted-link strings were localized;
 * fix reuses the existing
 * inventory_picker_root_my_inventory key
 * (already x11 locales): copy-paste resolves
 * it directly, formatPasteLinkNotice passes
 * it as a nested localized arg. Linux gap
 * grep-verified: none of the six keys below
 * existed. Translated to Linux parameters:
 * Qt6 desktop, mouse+keyboard, multi-window,
 * Filament Vulkan over base linuxX64/
 * linuxArm64 C ABI; inventory clipboard bar
 * is a Qt widget, KEY contract shared, no
 * Compose parameter copied.
 *
 * D-C809-1 catalogue: 6 keys sorted,
 *   KEY-only, zero new keys: five
 *   pre-existing inventory_clipboard_pasted*
 *   notice keys + reused
 *   inventory_picker_root_my_inventory
 *   (zero args); pasted/pasted_link take
 *   %1$s item + %2$s folder exactly once,
 *   pasted_many/pasted_link_many take
 *   %1$d count + %2$s folder exactly once,
 *   pasted_link_partial takes %1$d
 *   succeeded + %2$d failed + %3$s folder
 *   exactly once.
 * D-C809-2 folder label: a non-blank folder
 *   name is inserted verbatim (padded
 *   preserved, never localized); a blank
 *   (empty/whitespace) folder name resolves
 *   through the root key in BOTH notices
 *   (copy and link alike) -- never the
 *   hardcoded English fallback; a missing
 *   root locale shows the root KEY itself
 *   as the folder arg.
 * D-C809-3 notice selection: zero successes
 *   produce no notice at all (callers
 *   surface failures separately), negative
 *   counts are invalid; copy: one success
 *   singular, many plural; link: one success
 *   without failures singular, many without
 *   failures plural, any failure selects
 *   partial (even one success); item name
 *   verbatim; a template missing,
 *   duplicating, or adding a conversion is
 *   invalid.
 * D-C809-4 consumer: missing notice locale
 *   shows the KEY itself; stable Qt
 *   objectNames never localized; polite
 *   AT-SPI announcement is the notice alone
 *   (empty when no notice); counters per
 *   surface plus unknown-key; teardown
 *   clears and refuses.
 * Defects not copied: hardcoded English
 * root fallback, English masking a missing
 * locale, root key used for a named folder,
 * named folder localized/trimmed, singular/
 * plural/partial swap, notice on zero
 * successes, arg drop/dup/localized,
 * localized objectNames.
 */
#pragma once
#include <cstdint>
#include <cstring>
#include <string>
#include <utility>
#include <vector>

namespace linkpoint::clipboardpasteroot {

inline constexpr int kCycle = 809;
inline constexpr int kDecisions = 4;
inline constexpr int kKeyCount = 6;
inline constexpr int kNewKeyCount = 0;
inline constexpr int kLocaleCount = 11;
inline constexpr const char* kPastedKey =
    "inventory_clipboard_pasted";
inline constexpr const char* kPastedLinkKey =
    "inventory_clipboard_pasted_link";
inline constexpr const char* kPastedLinkManyKey =
    "inventory_clipboard_pasted_link_many";
inline constexpr const char* kPastedLinkPartialKey =
    "inventory_clipboard_pasted_link_partial";
inline constexpr const char* kPastedManyKey =
    "inventory_clipboard_pasted_many";
inline constexpr const char* kRootKey =
    "inventory_picker_root_my_inventory";
inline constexpr const char* kStatusObjectName =
    "clipboard_paste_root_l10n_status";
inline constexpr const char* kStatusKey =
    "inventory.clipboard_paste_root.l10n_status";
inline constexpr const char* kUnknownKey =
    "clipboard_paste_root_l10n_unknown_key";

inline const char* const* catalogue() {
  static const char* keys[] = {
      kPastedKey, kPastedLinkKey, kPastedLinkManyKey,
      kPastedLinkPartialKey, kPastedManyKey, kRootKey};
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

struct Label {
  std::string text;
  bool usedRootKey = false;
  bool keyShown = false;
};

/* Blank folder name -> resolved root label
 * (or the root KEY when locale missing);
 * named folder verbatim. */
inline Label folderLabel(const std::string& folderName,
                         const std::string& resolvedRoot) {
  Label out;
  if (!blank(folderName)) {
    out.text = folderName;
    return out;
  }
  out.usedRootKey = true;
  if (blank(resolvedRoot)) {
    out.text = kRootKey;
    out.keyShown = true;
  } else {
    out.text = resolvedRoot;
  }
  return out;
}

enum class Kind : int { Copy = 0, Link = 1 };

struct Message {
  std::string text;
  const char* key = kUnknownKey;
  const char* objectName = kStatusObjectName;
  bool valid = false;
  bool hasNotice = false;
  bool keyShown = false;
  bool rootKeyUsed = false;
  bool rootKeyShown = false;
  std::string announcement() const {
    return hasNotice ? text : std::string();
  }
};

/* Substitute each token exactly once; reject
 * missing, duplicated, or stray conversions. */
inline bool substitute(
    const std::string& tmpl,
    const std::vector<std::pair<std::string, std::string>>&
        args,
    std::string* out) {
  /* Validate the template itself first, so a
   * verbatim arg containing '%' stays legal. */
  std::string probe = tmpl;
  for (const auto& [token, value] : args) {
    (void)value;
    std::size_t pos = probe.find(token);
    if (pos == std::string::npos) return false;
    if (probe.find(token, pos + token.size()) !=
        std::string::npos)
      return false;
    probe.erase(pos, token.size());
  }
  if (probe.find('%') != std::string::npos)
    return false;
  std::string result = tmpl;
  for (const auto& [token, value] : args)
    result.replace(result.find(token), token.size(),
                   value);
  *out = result;
  return true;
}

inline Message pasteNotice(Kind kind, int succeeded,
                           int failed,
                           const std::string& itemName,
                           const std::string& folderName,
                           const std::string& resolvedTemplate,
                           const std::string& resolvedRoot) {
  Message out;
  out.objectName = "inventory_clipboard_paste_notice";
  if (succeeded < 0 || failed < 0) return out;
  if (succeeded == 0) {
    out.key = nullptr;
    out.valid = true;  // no notice, by contract
    return out;
  }
  Label folder = folderLabel(folderName, resolvedRoot);
  out.rootKeyUsed = folder.usedRootKey;
  out.rootKeyShown = folder.keyShown;
  out.hasNotice = true;
  std::vector<std::pair<std::string, std::string>> args;
  if (kind == Kind::Copy && succeeded == 1) {
    out.key = kPastedKey;
    args = {{"%1$s", itemName}, {"%2$s", folder.text}};
  } else if (kind == Kind::Copy) {
    out.key = kPastedManyKey;
    args = {{"%1$d", std::to_string(succeeded)},
            {"%2$s", folder.text}};
  } else if (failed > 0) {
    out.key = kPastedLinkPartialKey;
    args = {{"%1$d", std::to_string(succeeded)},
            {"%2$d", std::to_string(failed)},
            {"%3$s", folder.text}};
  } else if (succeeded == 1) {
    out.key = kPastedLinkKey;
    args = {{"%1$s", itemName}, {"%2$s", folder.text}};
  } else {
    out.key = kPastedLinkManyKey;
    args = {{"%1$d", std::to_string(succeeded)},
            {"%2$s", folder.text}};
  }
  if (blank(resolvedTemplate)) {
    out.text = out.key;
    out.keyShown = true;
    out.valid = true;
    return out;
  }
  out.valid = substitute(resolvedTemplate, args, &out.text);
  if (!out.valid) out.text.clear();
  return out;
}
inline Message pasteNoticeCode(
    int code, int succeeded, int failed,
    const std::string& itemName,
    const std::string& folderName,
    const std::string& resolvedTemplate,
    const std::string& resolvedRoot) {
  if (code < 0 || code > 1) {
    Message out;
    out.objectName = "inventory_clipboard_paste_notice";
    return out;
  }
  return pasteNotice(static_cast<Kind>(code), succeeded,
                     failed, itemName, folderName,
                     resolvedTemplate, resolvedRoot);
}

class Policy {
 public:
  Message copy(int succeeded, const std::string& itemName,
               const std::string& folderName,
               const std::string& resolvedTemplate,
               const std::string& resolvedRoot) {
    if (tornDown_) return refused();
    ++copy_;
    return pasteNotice(Kind::Copy, succeeded, 0, itemName,
                       folderName, resolvedTemplate,
                       resolvedRoot);
  }
  Message link(int succeeded, int failed,
               const std::string& itemName,
               const std::string& folderName,
               const std::string& resolvedTemplate,
               const std::string& resolvedRoot) {
    if (tornDown_) return refused();
    ++link_;
    return pasteNotice(Kind::Link, succeeded, failed,
                       itemName, folderName,
                       resolvedTemplate, resolvedRoot);
  }
  const char* resolveKey(const char* key) {
    if (tornDown_ || !isKnownKey(key)) {
      if (!tornDown_) ++unknown_;
      return key ? key : kUnknownKey;
    }
    return key;
  }
  int64_t copyCount() const { return copy_; }
  int64_t linkCount() const { return link_; }
  int64_t unknown() const { return unknown_; }
  bool tornDown() const { return tornDown_; }
  std::string status() const {
    return tornDown_ ? "torn_down" : kStatusKey;
  }
  void teardown() {
    copy_ = link_ = unknown_ = 0;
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
  int64_t copy_ = 0, link_ = 0, unknown_ = 0;
};

inline bool clipboardPasteRootOk809() {
  Policy p;
  auto named = folderLabel("  Builds ", "ROOT-x");
  auto root = folderLabel("  ", "ROOT-x");
  auto rootMissing = folderLabel("", " ");
  auto copyOne = p.copy(1, "Widget", "",
                        "Pasted %1$s into %2$s.", "ROOT-x");
  auto copyMany = pasteNotice(Kind::Copy, 3, 0, "Widget",
                              "Builds",
                              "Pasted %1$d into %2$s.",
                              "ROOT-x");
  auto linkOne = p.link(1, 0, "Widget", " ",
                        "Link %1$s into %2$s.", "ROOT-x");
  auto linkMany = pasteNotice(Kind::Link, 2, 0, "Widget",
                              "",
                              "Links %1$d into %2$s.",
                              "ROOT-x");
  auto partial = pasteNotice(
      Kind::Link, 1, 2, "Widget", "",
      "Pasted %1$d into %3$s (%2$d failed).", "ROOT-x");
  auto none = pasteNotice(Kind::Link, 0, 2, "Widget", "",
                          "x %1$d %2$d %3$s", "ROOT-x");
  auto negative = pasteNotice(Kind::Copy, -1, 0, "W", "",
                              "%1$s %2$s", "ROOT-x");
  auto dup = pasteNotice(Kind::Copy, 1, 0, "W", "B",
                         "%1$s %1$s %2$s", "ROOT-x");
  auto stray = pasteNotice(Kind::Copy, 2, 0, "W", "B",
                           "%1$d %2$s %3$s", "ROOT-x");
  auto missing = pasteNotice(Kind::Copy, 1, 0, "W", "",
                             " ", " ");
  auto unknown = pasteNoticeCode(9, 1, 0, "W", "",
                                 "%1$s %2$s", "ROOT-x");
  bool ordered = true;
  for (int i = 1; i < kKeyCount; ++i)
    ordered = ordered &&
              std::strcmp(catalogue()[i - 1],
                          catalogue()[i]) < 0 &&
              isKnownKey(catalogue()[i]);
  return kCycle == 809 && kDecisions == 4 &&
         kKeyCount == 6 && kNewKeyCount == 0 &&
         kLocaleCount == 11 && ordered &&
         !isKnownKey("inventory_clipboard_pasted_unknown") &&
         named.text == "  Builds " && !named.usedRootKey &&
         root.text == "ROOT-x" && root.usedRootKey &&
         rootMissing.text == kRootKey &&
         rootMissing.keyShown && copyOne.valid &&
         copyOne.text == "Pasted Widget into ROOT-x." &&
         copyOne.key == kPastedKey && copyOne.rootKeyUsed &&
         copyMany.text == "Pasted 3 into Builds." &&
         copyMany.key == kPastedManyKey &&
         !copyMany.rootKeyUsed &&
         linkOne.text == "Link Widget into ROOT-x." &&
         linkOne.key == kPastedLinkKey &&
         linkMany.text == "Links 2 into ROOT-x." &&
         linkMany.key == kPastedLinkManyKey &&
         partial.text ==
             "Pasted 1 into ROOT-x (2 failed)." &&
         partial.key == kPastedLinkPartialKey &&
         none.valid && !none.hasNotice &&
         none.announcement().empty() && !negative.valid &&
         !dup.valid && !stray.valid && missing.keyShown &&
         missing.text == kPastedKey && missing.rootKeyShown &&
         !unknown.valid && p.copyCount() == 1 &&
         p.linkCount() == 1 && p.unknown() == 0;
}

}  // namespace linkpoint::clipboardpasteroot
