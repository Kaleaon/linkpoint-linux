/*
 * Linkpoint Viewer for Linux — localization call-site migration
 * contract (mirror cycle 458, Android PR #115 sub-chunk B / 457B).
 *
 * SPDX-License-Identifier: MIT
 *
 * Credits 457A (LocalizationCatalog.h, landed 8d3af766, record
 * 772bb748, harness 261): five domain catalogs, HEAD 738 strings
 * + 8 plurals, >=95% coverage guardrail, 79 exempt tokens /
 * 16 exempt units. This header is the Linux call-site half:
 *
 *  - Coverage-scan analogue: Android counts stringResource( /
 *    pluralStringResource( vs hardcoded Text("..."). Linux counts
 *    lpTr( / tr( / QCoreApplication::translate( / QT_TR_NOOP /
 *    QT_TRANSLATE_NOOP (localized) vs user-visible Qt sinks fed a
 *    non-exempt literal (hardcoded): setText, setWindowTitle,
 *    setPlaceholderText, setToolTip, setAccessibleName/Description,
 *    addRow, addItem, addAction, addMenu, setTitle, setTabText and
 *    QPushButton/QLabel/QAction/QMenu constructors. Same 95%
 *    floor, same exempt tables (457A), same literal judgement.
 *    A sink fed a variable (error message, grid proper name) is
 *    neutral — the scanner never invents a literal. Linux has
 *    only main/LoginDialog/SessionController today, so the
 *    Android >=55-UI-files floor is a growth target, NOT claimed
 *    met; the ratio floor applies to the surfaces that exist.
 *  - tr() contract: domain strings use lpTr("<domain>", source)
 *    (= QCoreApplication::translate with the domain as context),
 *    never bare QObject::tr() whose context is the widget class
 *    name and would scatter one domain across classes. Numerus:
 *    lpTr(context, source, disambiguation, n) with %n in source.
 *    Format args are Qt %1/%2 + .arg() (457A toQtFormat), never
 *    printf %s/%d, never string concatenation around a variable
 *    (word order belongs to the translation).
 *  - .ts import manifest: i18n/IMPORT-MANIFEST.md pins, per
 *    domain, Android strings_<domain>.xml -> i18n/domains/
 *    linkpoint_<domain>_<lang>.ts -> linkpoint_<domain>_<lang>.qm
 *    (lrelease). <context> is the domain, <source> is the Qt-form
 *    English, <comment> carries "tag:name" (457A duplicate
 *    identity), plurals become numerus messages. Non-English
 *    entries import as type="unfinished" with NO invented text —
 *    Android has no translations yet; English fallback renders.
 *    Generated files are never hand-edited; regenerate on import.
 *    The U-63 346-key en/fr/ja catalog stays separate (457A).
 *  - XDG: compiled .qm search order is per-user data
 *    ($XDG_DATA_HOME/linkpoint/i18n, QStandardPaths
 *    AppDataLocation), then system data (GenericDataLocation
 *    linkpoint/i18n, e.g. /usr/share/linkpoint/i18n), then the
 *    application directory (existing U-63 behaviour, dev/portable
 *    builds). Catalogs never live in XDG config — config holds
 *    only the locale preference key. Missing .qm at every level
 *    falls back to English source, never startup failure.
 *  - Keyboard desktop: menu/button mnemonics are part of the
 *    translated string ("&File", single &, && = literal &,
 *    mnemonic letter must exist in the label) and must be unique
 *    within one menu/dialog scope — a translation that collides
 *    is a defect, checked by mnemonicCollisions(). QKeySequence
 *    shortcuts (Ctrl+Q) are NOT translated and never embedded in
 *    a tr() string; they bind via QAction::setShortcut. Tab
 *    order / Enter / Esc behaviour is locale-independent.
 *
 * Qt-free so the scan runs in the harness without Qt 6; the Qt
 * wiring itself (QTranslator install for the five domain
 * contexts, lupdate/lrelease run) stays labelled pending.
 */
#ifndef LINKPOINT_LINUX_LOCALIZATION_CALL_SITES_H
#define LINKPOINT_LINUX_LOCALIZATION_CALL_SITES_H

#include <algorithm>
#include <cctype>
#include <set>
#include <string>
#include <vector>

#include "linkpoint_linux/LocalizationCatalog.h"

namespace linkpoint {
namespace l10n {

// ---- .ts import manifest (per domain; sums = 457A HEAD form) ----
struct TsImport { const char* context; const char* androidFile;
  const char* tsFile; const char* qmFile;
  int strings; int plurals; };
inline const std::vector<TsImport>& tsImports() {
  static const std::vector<TsImport> v = {
    {"shell",    "strings_shell.xml",
     "i18n/domains/linkpoint_shell_en.ts",
     "linkpoint_shell_en.qm",    223, 0},
    {"world",    "strings_world.xml",
     "i18n/domains/linkpoint_world_en.ts",
     "linkpoint_world_en.qm",    153, 4},
    {"settings", "strings_settings.xml",
     "i18n/domains/linkpoint_settings_en.ts",
     "linkpoint_settings_en.qm", 156, 0},
    {"social",   "strings_social.xml",
     "i18n/domains/linkpoint_social_en.ts",
     "linkpoint_social_en.qm",   148, 3},
    {"commerce", "strings_commerce.xml",
     "i18n/domains/linkpoint_commerce_en.ts",
     "linkpoint_commerce_en.qm",  58, 1},
  };
  return v;
}
inline bool tsManifestValid() {
  int s = 0, p = 0;
  if (tsImports().size() != domains().size()) return false;
  for (size_t i = 0; i < tsImports().size(); ++i) {
    const auto& t = tsImports()[i];
    const auto& d = domains()[i];
    if (std::string(t.context) != d.context) return false;
    if (std::string(t.androidFile) != d.file) return false;
    if (t.strings != d.headStrings || t.plurals != d.headPlurals)
      return false;
    std::string ts = t.tsFile, qm = t.qmFile;
    if (ts.rfind("i18n/domains/linkpoint_", 0) != 0) return false;
    if (ts.size() < 3 || ts.substr(ts.size() - 3) != ".ts")
      return false;
    if (qm.size() < 3 || qm.substr(qm.size() - 3) != ".qm")
      return false;
    s += t.strings; p += t.plurals;
  }
  return s == kHeadStrings && p == kHeadPlurals;
}
// Import entry rules (D-C458-1..3): comment identity, unfinished
// non-English, numerus plurals, Qt-form source.
inline std::string importComment(const std::string& tag,
                                 const std::string& name) {
  return tag + ":" + name;
}
inline bool importTranslationUnfinished(const std::string& lang,
                                        const std::string& text) {
  // English source entry is finished; every other language
  // imports empty+unfinished until a real translation exists.
  if (lang == "en") return false;
  return text.empty();
}
inline bool numerusSourceOk(const std::string& qtSource) {
  return qtSource.find("%n") != std::string::npos &&
         !hasUnnumberedFormat(qtSource);
}

// ---- XDG .qm search order ----
inline const std::vector<std::string>& qmSearchOrder() {
  static const std::vector<std::string> v = {
    "$XDG_DATA_HOME/linkpoint/i18n",        // AppDataLocation
    "<GenericDataLocation>/linkpoint/i18n", // /usr/share/...
    "<applicationDirPath>",                 // U-63 dev fallback
  };
  return v;
}
inline constexpr const char* kLocalePreferenceKey = "ui/locale";
inline bool catalogInConfigAllowed() { return false; }

// ---- Coverage-scan analogue ----
inline const std::vector<std::string>& localizedMarkers() {
  static const std::vector<std::string> v = {
    "lpTr(", "QCoreApplication::translate(", "QT_TR_NOOP(",
    "QT_TRANSLATE_NOOP(", "::tr(", " tr(", "\ttr(", "(tr(",
  };
  return v;
}
inline const std::vector<std::string>& uiSinks() {
  static const std::vector<std::string> v = {
    "setText(", "setWindowTitle(", "setPlaceholderText(",
    "setToolTip(", "setAccessibleName(",
    "setAccessibleDescription(", "addRow(", "addItem(",
    "addAction(", "addMenu(", "setTitle(", "setTabText(",
    "QPushButton(", "QLabel(", "QAction(", "QMenu(",
  };
  return v;
}
inline int countOccurrences(const std::string& hay,
                            const std::string& needle) {
  int n = 0; size_t pos = 0;
  while ((pos = hay.find(needle, pos)) != std::string::npos) {
    ++n; pos += needle.size();
  }
  return n;
}
// String literals on a line, escapes resolved minimally (\"
 // and \\ keep the escaped char; other escapes drop, mirroring
// the 457A literal extraction).
inline std::vector<std::string> stringLiterals(
    const std::string& line) {
  std::vector<std::string> out;
  for (size_t i = 0; i < line.size(); ++i) {
    if (line[i] != '"') continue;
    std::string cur; ++i;
    for (; i < line.size() && line[i] != '"'; ++i) {
      if (line[i] == '\\' && i + 1 < line.size()) {
        char e = line[++i];
        if (e == '"' || e == '\\') cur += e;
        continue;
      }
      cur += line[i];
    }
    out.push_back(cur);
  }
  return out;
}
struct LineScan { int localized; int hardcoded; };
inline LineScan scanLine(const std::string& raw) {
  // Drop // comments (a literal in a comment is not a call site).
  std::string line = raw;
  bool inStr = false;
  for (size_t i = 0; i + 1 < line.size(); ++i) {
    if (line[i] == '"' && (i == 0 || line[i - 1] != '\\'))
      inStr = !inStr;
    if (!inStr && line[i] == '/' && line[i + 1] == '/') {
      line = line.substr(0, i); break;
    }
  }
  int localized = 0;
  for (auto& m : localizedMarkers())
    localized += countOccurrences(line, m);
  int hardcoded = 0;
  if (localized == 0) {
    // Judge only a literal in direct argument position: right
    // after the sink's '(' (addItem(label, data) — data never
    // judged) or as a ternary branch (setText(busy ? "..." : x)).
    // A literal nested in an argument expression (a settings
    // key, a style sheet) is not user-visible text.
    for (auto& s : uiSinks()) {
      size_t pos = 0;
      while ((pos = line.find(s, pos)) != std::string::npos) {
        size_t i = pos + s.size();
        while (i < line.size() &&
               std::isspace((unsigned char)line[i])) ++i;
        std::string rest = line.substr(i);
        if (!rest.empty() && rest[0] == '"') {
          auto lits = stringLiterals(rest);
          if (!lits.empty() &&
              isNonExemptEnglishLiteral(lits[0]))
            hardcoded = 1;
        }
        size_t q = rest.find("? \"");
        if (q != std::string::npos) {
          auto lits = stringLiterals(rest.substr(q + 2));
          if (!lits.empty() &&
              isNonExemptEnglishLiteral(lits[0]))
            hardcoded = 1;
        }
        pos += s.size();
      }
    }
  }
  return {localized, hardcoded};
}
struct SourceScan { int localized; int hardcoded; int uiLines;
  Coverage coverage; };
inline SourceScan scanSource(const std::string& text) {
  int loc = 0, hard = 0, ui = 0;
  size_t start = 0;
  while (start <= text.size()) {
    size_t nl = text.find('\n', start);
    std::string line = text.substr(
        start, nl == std::string::npos ? std::string::npos
                                       : nl - start);
    auto s = scanLine(line);
    loc += s.localized; hard += s.hardcoded;
    if (s.localized + s.hardcoded > 0) ++ui;
    if (nl == std::string::npos) break;
    start = nl + 1;
  }
  return {loc, hard, ui, coverage(loc, hard)};
}

// ---- Migrated shell-owned call sites (this cycle) ----
// Previously literal C++ in main/LoginDialog (no U-63 core key);
// now lpTr("shell", ...) so the domain .ts import carries them.
// English source renders until a translation exists (457A
// fallback). Grid proper names stay literal (brand/grid names,
// like 457A shortLabels) and are NOT in this list.
struct MigratedSite { const char* context; const char* source;
  const char* file; };
inline const std::vector<MigratedSite>& migratedSites() {
  static const std::vector<MigratedSite> v = {
    {"shell", "Linkpoint Viewer", "src/main.cpp"},
    {"shell", "Linkpoint Viewer \xE2\x80\x94 %1", "src/main.cpp"},
    {"shell", "Linkpoint \xE2\x80\x94 Log in", "src/LoginDialog.cpp"},
    {"shell", "Grid:", "src/LoginDialog.cpp"},
    {"shell", "First Last", "src/LoginDialog.cpp"},
    {"shell", "Your avatar name \xE2\x80\x94 \"First Last\", or one "
              "name (the last name becomes \"Resident\")",
     "src/LoginDialog.cpp"},
    {"shell", "Start at:", "src/LoginDialog.cpp"},
    {"shell", "Last location", "src/LoginDialog.cpp"},
    {"shell", "Home", "src/LoginDialog.cpp"},
    {"shell", "Logging in\xE2\x80\xA6", "src/LoginDialog.cpp"},
  };
  return v;
}

// ---- Keyboard-desktop mnemonics / shortcuts ----
inline char mnemonicOf(const std::string& label) {
  for (size_t i = 0; i + 1 < label.size(); ++i) {
    if (label[i] != '&') continue;
    if (label[i + 1] == '&') { ++i; continue; }
    if (std::isalnum((unsigned char)label[i + 1]))
      return (char)std::tolower((unsigned char)label[i + 1]);
    return 0;  // & before punctuation/space is not a mnemonic
  }
  return 0;
}
inline bool mnemonicValid(const std::string& label) {
  int count = 0;
  for (size_t i = 0; i < label.size(); ++i) {
    if (label[i] != '&') continue;
    if (i + 1 < label.size() && label[i + 1] == '&') { ++i; continue; }
    if (i + 1 >= label.size()) return false;  // trailing &
    ++count;
  }
  return count <= 1;
}
inline int mnemonicCollisions(
    const std::vector<std::string>& labels) {
  std::set<char> seen; int collisions = 0;
  for (auto& l : labels) {
    char m = mnemonicOf(l);
    if (m && !seen.insert(m).second) ++collisions;
  }
  return collisions;
}
inline bool shortcutEmbeddedInSource(const std::string& source) {
  // "Ctrl+Q" & friends belong to QKeySequence, never tr() text.
  for (const char* p : {"Ctrl+", "Alt+", "Shift+", "Meta+"})
    if (source.find(p) != std::string::npos) return true;
  return false;
}

// 458 plan: scan analogue exact, manifest sums to HEAD form,
// tr() context = domain, XDG order pinned, mnemonics checked,
// shortcuts untranslated, migrated sites enumerated, Qt wiring
// honestly pending (not claimed by this plan).
inline bool callSitePlanOk(bool scanAnalogue, bool manifestValid,
    bool domainContext, bool xdgOrder, bool mnemonicsChecked,
    bool shortcutsUntranslated, bool migratedEnumerated,
    bool qtWiringPending) {
  return scanAnalogue && manifestValid && domainContext &&
    xdgOrder && mnemonicsChecked && shortcutsUntranslated &&
    migratedEnumerated && qtWiringPending;
}

}  // namespace l10n
}  // namespace linkpoint
#endif
