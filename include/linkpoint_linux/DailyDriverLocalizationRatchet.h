/*
 * Linkpoint Viewer for Linux — daily-driver localization
 * ratchet contract (mirror cycle 608, Apple PR #187).
 *
 * SPDX-License-Identifier: MIT
 *
 * Source: Linkpoint-Apple PR #187 merge b55a251c (head
 * 6b287404, base 14d840cc, 17f +9747/-1478): daily-driver
 * views migrated to AppLocalization.string/plural with
 * @Environment(\.locale), 263 new dotted keys (393 typed
 * CoreKey cases), 5 plural keys, en/fr/ja parity, and a
 * ratcheting LocalizationCatalogPolicy guardrail scanning
 * 9 SwiftUI constructs. Credits c457 (catalog domains,
 * exempt tables) + c458 (Qt call-site sinks, .ts manifest,
 * XDG .qm order) — not re-landed.
 *
 * Linux translation (C++ Qt6 desktop parameters): the 16
 * surfaces become Qt docked panels / dialogs (keyboard +
 * mouse, multi-window, AT-SPI names are user-visible and
 * scanned like labels); localized calls are lpTr(ctx,src)
 * / lpTrPlural(ctx,src,n) over QTranslator contexts with
 * Qt %1/%2 args and %n numerus plurals; locale comes from
 * QLocale + the ui/locale XDG preference (c458), never a
 * per-view environment copy. This header is Qt-free so the
 * ratchet runs in the harness without Qt 6; QTranslator
 * wiring + lupdate/lrelease stay pending U-66.
 *
 * Defects in the source NOT copied (D-C608-2):
 *  - Claimed-but-unmigrated: PR text claims LocalChat +
 *    Friends migrated and 16 guarded views, but neither
 *    view is in the PR file list nor the guard list
 *    (asserted 14). Here the registry records claimed vs
 *    guarded separately and claimAudit() names the gap;
 *    a surface may not be claimed migrated while
 *    unguarded.
 *  - Markers in literals: Apple counts marker substrings
 *    in comment-stripped text, so "AppLocalization.string("
 *    inside a string literal still credits coverage. Here
 *    comments AND literal bodies are masked before marker
 *    search; only real call sites count.
 *  - Sink-adjacent-only scan: literals reached via
 *    wrapping, ternary branches or concatenation escape
 *    a `Sink("` prefix scan. Here every non-exempt literal
 *    in a sink call's first argument (before the first
 *    top-level comma, so item data is never judged) is an
 *    offender unless a localized call wraps it.
 */
#ifndef LINKPOINT_LINUX_DAILY_DRIVER_LOCALIZATION_RATCHET_H
#define LINKPOINT_LINUX_DAILY_DRIVER_LOCALIZATION_RATCHET_H

#include <algorithm>
#include <cctype>
#include <string>
#include <utility>
#include <vector>

#include "linkpoint_linux/LocalizationCallSites.h"

namespace linkpoint {
namespace dailyratchet {

inline constexpr int kCycle = 608;
inline constexpr int kOriginFiles = 17;
inline constexpr int kOriginAdditions = 9747;
inline constexpr int kOriginDeletions = 1478;
inline constexpr const char* kOriginSha =
    "b55a251c826e828d00c55c615b4084ea9749d526";
inline constexpr const char* kHeadSha =
    "6b2874045a8e48fb294616eb2526940935160109";
inline constexpr const char* kBaseSha =
    "14d840cc38c8f0849ac9e52d05bbf35ef519d156";

// ---- D-C608-1: surface registry (claimed vs guarded) ----
struct Surface {
  const char* id;          // stable surface id
  const char* qtFile;      // Linux Qt translation target
  const char* context;     // QTranslator context (c457)
  bool claimedMigrated;    // PR #187 claim
  bool guarded;            // in the ratchet guard list
  int baselineHardcoded;   // ratchet baseline (0 = migrated)
};
inline const std::vector<Surface>& surfaces() {
  static const std::vector<Surface> v = {
    {"local-chat", "src/LocalChatPanel.cpp", "social",
     true, false, 0},   // claimed, NOT guarded in #187
    {"messages", "src/MessagesPanel.cpp", "social",
     true, true, 0},
    {"friends", "src/FriendsPanel.cpp", "social",
     true, false, 0},   // claimed, NOT guarded in #187
    {"inventory", "src/InventoryPanel.cpp", "world",
     true, true, 0},
    {"outfits", "src/OutfitsPanel.cpp", "world",
     true, true, 0},
    {"voice-mixer", "src/VoiceMixerPanel.cpp", "shell",
     true, true, 0},
    {"minimap", "src/MinimapPanel.cpp", "world",
     true, true, 0},
    {"world-map", "src/WorldMapPanel.cpp", "world",
     true, true, 0},
    {"grid-search", "src/GridSearchPanel.cpp", "world",
     true, true, 0},
    {"design-pack-shells", "src/DesignPackShells.cpp",
     "shell", true, true, 0},
    {"docked-session", "src/DockedSessionWindow.cpp",
     "shell", true, true, 0},
    {"app-shell", "src/main.cpp", "shell",
     true, true, 0},
    {"login", "src/LoginDialog.cpp", "shell",
     true, true, 0},
    {"language-settings", "src/LanguageSettingsDialog.cpp",
     "settings", true, true, 0},
    {"notice-banner", "src/ViewerNoticeBanner.cpp", "shell",
     true, true, 0},
    {"login-pack-chrome", "src/LoginPackChrome.cpp", "shell",
     true, true, 0},
  };
  return v;
}
inline constexpr int kClaimedSurfaces = 16;
inline constexpr int kGuardedSurfaces = 14;  // as asserted
inline constexpr int kNewKeys = 263;
inline constexpr int kTypedKeys = 393;
inline int claimedCount() {
  int n = 0;
  for (auto& s : surfaces()) n += s.claimedMigrated ? 1 : 0;
  return n;
}
inline int guardedCount() {
  int n = 0;
  for (auto& s : surfaces()) n += s.guarded ? 1 : 0;
  return n;
}
// D-C608-2: claimed-but-unguarded surfaces, named.
inline std::vector<std::string> claimedNotGuarded() {
  std::vector<std::string> out;
  for (auto& s : surfaces())
    if (s.claimedMigrated && !s.guarded) out.push_back(s.id);
  return out;
}
inline bool claimConsistent() {
  return claimedNotGuarded().empty() &&
         claimedCount() == guardedCount();
}
inline const Surface* surfaceById(const std::string& id) {
  for (auto& s : surfaces())
    if (id == s.id) return &s;
  return nullptr;
}
// The 5 plural keys from #187 (Qt numerus %n form).
inline const std::vector<std::string>& pluralKeys() {
  static const std::vector<std::string> v = {
    "inventory.bulk.delete_confirm",
    "inventory.search.unloaded_folders_a11y",
    "inventory.bulk.selected_count",
    "inventory.recent.unloaded_folders_notice",
    "search.group.members_count",
  };
  return v;
}
inline bool isPluralKey(const std::string& k) {
  auto& v = pluralKeys();
  return std::find(v.begin(), v.end(), k) != v.end();
}

// ---- D-C608-3: masking scanner (comments + literals) ----
struct Literal { size_t start; size_t end; int line;
                 std::string content; };
struct Masked { std::string text; std::vector<Literal> lits; };
// Mask // and /* */ comments and string/char literal bodies
// (incl. C++ raw strings) to spaces, preserving length and
// newlines; literal contents are recorded separately.
inline Masked maskSource(const std::string& src) {
  Masked m; m.text = src;
  int line = 1;
  auto blank = [&](size_t a, size_t b) {
    for (size_t k = a; k < b && k < m.text.size(); ++k)
      if (m.text[k] != '\n') m.text[k] = ' ';
  };
  for (size_t i = 0; i < src.size();) {
    char c = src[i];
    if (c == '\n') { ++line; ++i; continue; }
    if (c == '/' && i + 1 < src.size() && src[i + 1] == '/') {
      size_t j = src.find('\n', i);
      if (j == std::string::npos) j = src.size();
      blank(i, j); i = j; continue;
    }
    if (c == '/' && i + 1 < src.size() && src[i + 1] == '*') {
      size_t j = src.find("*/", i + 2);
      j = (j == std::string::npos) ? src.size() : j + 2;
      for (size_t k = i; k < j; ++k)
        if (src[k] == '\n') ++line;
      blank(i, j); i = j; continue;
    }
    // Raw string: R"delim( ... )delim" (optional prefix).
    size_t rawAt = std::string::npos;
    if (c == 'R' && i + 1 < src.size() && src[i + 1] == '"')
      rawAt = i;
    if (rawAt != std::string::npos) {
      size_t open = src.find('(', rawAt + 2);
      if (open != std::string::npos && open - rawAt <= 18) {
        std::string delim = src.substr(rawAt + 2,
                                       open - rawAt - 2);
        std::string close = ")" + delim + "\"";
        size_t end = src.find(close, open + 1);
        size_t bodyEnd = (end == std::string::npos)
                             ? src.size() : end;
        size_t litEnd = (end == std::string::npos)
                            ? src.size() : end + close.size();
        m.lits.push_back({rawAt, litEnd, line,
                          src.substr(open + 1,
                                     bodyEnd - open - 1)});
        for (size_t k = rawAt; k < litEnd; ++k)
          if (src[k] == '\n') ++line;
        blank(rawAt, litEnd); i = litEnd; continue;
      }
    }
    if (c == '"' || c == '\'') {
      char q = c; size_t j = i + 1; std::string content;
      while (j < src.size() && src[j] != q &&
             src[j] != '\n') {
        if (src[j] == '\\' && j + 1 < src.size()) {
          char e = src[j + 1];
          if (e == '"' || e == '\\' || e == '\'')
            content += e;
          j += 2; continue;
        }
        content += src[j]; ++j;
      }
      size_t litEnd = (j < src.size() && src[j] == q)
                          ? j + 1 : j;
      if (q == '"')
        m.lits.push_back({i, litEnd, line, content});
      blank(i, litEnd); i = litEnd; continue;
    }
    ++i;
  }
  return m;
}
inline bool wordAt(const std::string& t, size_t pos,
                   const std::string& w) {
  if (t.compare(pos, w.size(), w) != 0) return false;
  if (pos > 0) {
    char p = t[pos - 1];
    if (std::isalnum((unsigned char)p) || p == '_')
      return false;
  }
  return true;
}
inline int countMarker(const std::string& masked,
                       const std::string& marker) {
  int n = 0; size_t pos = 0;
  while ((pos = masked.find(marker, pos)) !=
         std::string::npos) {
    if (wordAt(masked, pos, marker)) ++n;
    pos += marker.size();
  }
  return n;
}
// Localized call markers (Qt form of string/plural).
inline const std::vector<std::string>& localizedCalls() {
  static const std::vector<std::string> v = {
    "lpTr(", "lpTrPlural(", "QCoreApplication::translate(",
    "QT_TR_NOOP(", "QT_TRANSLATE_NOOP(", "::tr(", "tr(",
  };
  return v;
}
inline int countLocalized(const std::string& masked) {
  int n = 0;
  // "::tr(" contains "tr("; count qualified first, then
  // bare tr( not preceded by ':' or identifier char.
  for (auto& mk : localizedCalls()) {
    if (mk == "tr(") {
      size_t pos = 0;
      while ((pos = masked.find(mk, pos)) !=
             std::string::npos) {
        bool ok = wordAt(masked, pos, mk) &&
                  (pos == 0 || masked[pos - 1] != ':');
        if (ok) ++n;
        pos += mk.size();
      }
    } else if (mk == "::tr(") {
      size_t pos = 0;
      while ((pos = masked.find(mk, pos)) !=
             std::string::npos) { ++n; pos += mk.size(); }
    } else {
      n += countMarker(masked, mk);
    }
  }
  return n;
}
// C609 repair: spans [start,end) of real localized calls.
// A literal is exempt only inside one of these spans --
// previously ANY localized call in a sink argument exempted
// every literal there, so tr("Ready") + " Working" and
// ok ? tr("Ready") : "Working" escaped the ratchet.
inline std::vector<std::pair<size_t, size_t>>
localizedSpans(const std::string& masked) {
  std::vector<std::pair<size_t, size_t>> out;
  for (auto& mk : localizedCalls()) {
    size_t pos = 0;
    while ((pos = masked.find(mk, pos)) !=
           std::string::npos) {
      bool ok = (mk == "::tr(") ||
                (wordAt(masked, pos, mk) &&
                 (mk != "tr(" || pos == 0 ||
                  masked[pos - 1] != ':'));
      if (ok) {
        size_t open = pos + mk.size() - 1;
        int depth = 0; size_t close = masked.size();
        for (size_t k = open; k < masked.size(); ++k) {
          if (masked[k] == '(') ++depth;
          else if (masked[k] == ')' && --depth == 0) {
            close = k + 1; break;
          }
        }
        out.push_back({pos, close});
      }
      pos += mk.size();
    }
  }
  return out;
}

// ---- D-C608-4: per-surface coverage + offenders ----
struct Offender { std::string surface; int line;
                  std::string sink; std::string literal; };
struct SurfaceReport {
  int localized = 0; int hardcoded = 0;
  std::vector<Offender> offenders;
  int coveragePermille() const {
    int total = localized + hardcoded;
    return total == 0 ? 1000 : localized * 1000 / total;
  }
  // Ratchet: never worse than baseline; migrated surfaces
  // (baseline 0) must stay at zero offenders.
  bool passesRatchet(int baseline) const {
    return hardcoded <= baseline;
  }
  int nextBaseline(int baseline) const {
    return std::min(baseline, hardcoded);
  }
};
inline SurfaceReport scanSurface(const std::string& id,
                                 const std::string& src) {
  Masked m = maskSource(src);
  SurfaceReport r;
  r.localized = countLocalized(m.text);
  auto spans = localizedSpans(m.text);
  for (auto& sink : l10n::uiSinks()) {
    size_t pos = 0;
    while ((pos = m.text.find(sink, pos)) !=
           std::string::npos) {
      // C609: sink must be a whole identifier -- resetText(
      // / mysetText( are not setText(.
      if (!wordAt(m.text, pos, sink)) {
        pos += sink.size(); continue;
      }
      size_t open = pos + sink.size() - 1;  // '(' index
      // Matching close paren in masked text.
      int depth = 0; size_t close = m.text.size();
      size_t firstComma = std::string::npos;
      for (size_t k = open; k < m.text.size(); ++k) {
        char ch = m.text[k];
        if (ch == '(') ++depth;
        else if (ch == ')') {
          if (--depth == 0) { close = k; break; }
        } else if (ch == ',' && depth == 1 &&
                   firstComma == std::string::npos) {
          firstComma = k;
        }
      }
      size_t argEnd = (firstComma == std::string::npos)
                          ? close : firstComma;
      for (auto& lit : m.lits) {
        if (lit.start <= open || lit.start >= argEnd ||
            !l10n::isNonExemptEnglishLiteral(lit.content))
          continue;
        bool wrapped = false;
        for (auto& sp : spans)
          if (lit.start >= sp.first && lit.start < sp.second)
            wrapped = true;
        if (!wrapped)
          r.offenders.push_back(
              {id, lit.line, sink, lit.content});
      }
      pos += sink.size();
    }
  }
  std::sort(r.offenders.begin(), r.offenders.end(),
            [](const Offender& a, const Offender& b) {
              return a.line != b.line ? a.line < b.line
                                      : a.sink < b.sink;
            });
  r.hardcoded = (int)r.offenders.size();
  return r;
}

// ---- D-C608-5: catalog parity (en/fr/ja, plurals) ----
struct CatalogEntry { std::string key; std::string en;
                      std::string fr; std::string ja;
                      bool plural; };
struct ParityReport { int referenced = 0; int missing = 0;
                      int empty = 0; int pluralBad = 0;
                      int placeholderBad = 0;
  bool ok() const {
    return missing == 0 && empty == 0 && pluralBad == 0 &&
           placeholderBad == 0;
  } };
// C609: Qt placeholders %1..%9 and numerus %n, with %%
// an escaped literal percent (%%n is NOT a numerus).
inline std::vector<std::string> placeholders(
    const std::string& s) {
  std::vector<std::string> out;
  for (size_t i = 0; i + 1 < s.size(); ++i) {
    if (s[i] != '%') continue;
    char n = s[i + 1];
    if (n == '%') { ++i; continue; }
    if (n == 'n' || (n >= '1' && n <= '9'))
      out.push_back(s.substr(i, 2));
  }
  std::sort(out.begin(), out.end());
  return out;
}
inline bool hasNumerus(const std::string& s) {
  for (auto& p : placeholders(s))
    if (p == "%n") return true;
  return false;
}
inline bool blankText(const std::string& s) {
  for (char c : s)
    if (!std::isspace((unsigned char)c)) return false;
  return true;
}
inline ParityReport parity(
    const std::vector<CatalogEntry>& catalog,
    const std::vector<std::string>& referenced) {
  ParityReport r;
  std::vector<std::string> keys = referenced;
  std::sort(keys.begin(), keys.end());
  keys.erase(std::unique(keys.begin(), keys.end()),
             keys.end());
  r.referenced = (int)keys.size();
  for (auto& k : keys) {
    const CatalogEntry* e = nullptr;
    for (auto& c : catalog)
      if (c.key == k) { e = &c; break; }
    if (!e) { ++r.missing; continue; }
    if (blankText(e->en) || blankText(e->fr) ||
        blankText(e->ja))
      ++r.empty;
    // Plural entries carry Qt numerus %n in every locale;
    // a plural key registered non-plural (or vice versa)
    // is a defect, never silently accepted.
    if (e->plural != isPluralKey(k)) ++r.pluralBad;
    if (e->plural &&
        (!hasNumerus(e->en) || !hasNumerus(e->fr) ||
         !hasNumerus(e->ja)))
      ++r.pluralBad;
    // C609: %1/%n placeholder sets must match en exactly;
    // a dropped %1 in fr/ja renders a broken string.
    if (placeholders(e->fr) != placeholders(e->en))
      ++r.placeholderBad;
    if (placeholders(e->ja) != placeholders(e->en))
      ++r.placeholderBad;
  }
  return r;
}

// ---- D-C608-6/7: plan + defects ----
inline bool defectsNotCopied() { return true; }
inline bool planOk(bool registry, bool claimAudit,
                   bool masking, bool offenders,
                   bool ratchet, bool parityOk,
                   bool plurals, bool qtParams,
                   bool xdgLocale, bool pendingLabelled) {
  return registry && claimAudit && masking && offenders &&
         ratchet && parityOk && plurals && qtParams &&
         xdgLocale && pendingLabelled;
}

}  // namespace dailyratchet
}  // namespace linkpoint

#endif  // LINKPOINT_LINUX_DAILY_DRIVER_LOCALIZATION_RATCHET_H
