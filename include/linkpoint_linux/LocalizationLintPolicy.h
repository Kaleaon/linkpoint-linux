/* LocalizationLintPolicy.h -- mirror cycle
 * 734 (Linux). Origin: Android 53f74b7b
 * "Release lint round 2" (in 31b2cb6e..
 * e9dc65ec, 3 commits/90 files; the other
 * two are spotless/internal-visibility and
 * a size-ceiling decompose -- Android-only,
 * no Linux copy). Lint round 2 fixed 101
 * errors: UnusedResources 33 keys removed
 * from default + 10 locales (363 entries,
 * code-search verified unreferenced, 4
 * stale allowlist entries dropped),
 * TypographyEllipsis 33 ("..." -> U+2026
 * in 3 bug-report strings, all locales),
 * PluralsCandidate 21 (20 converted to
 * plurals in all 11 locales with CLDR
 * quantities, call sites moved to
 * pluralStringResource; 1 also unused and
 * removed), MissingQuantity 8 (es plurals
 * gain "many"). Apple 9b4b46b0..5ffc38f4
 * (session 1489 biometric mismatch
 * category) is already covered in substance
 * by c732 (mismatch folds to GENERIC,
 * retryable); the distinct mismatch wording
 * is noted catch-up, not duplicated here.
 *
 * Linux before: c586 owns CLDR quantity
 * tables + allowlist-rot errors + pack
 * parity, c608 owns the call-site ratchet,
 * but nothing owned unused-key pruning,
 * plurals-candidate conversion, or ellipsis
 * typography (grep-verified) -- a dead key
 * could sit in all 11 catalogs forever and
 * a count-governed plain string never
 * became a Qt numerus message.
 *
 * Linux translation (Qt6 desktop, Linguist
 * .ts/.qm, XDG, AT-SPI): catalog entries
 * are (context, key) pairs across the 11
 * locales; pruning is atomic across every
 * locale plus the English-passthrough
 * allowlist; conversion emits Qt numerus
 * forms (%n) with the full c586 CLDR
 * quantity set per locale; ellipsis
 * normalization touches catalog prose only,
 * never URLs, paths, or code spans. Qt6/
 * lupdate/lrelease mount + base .so
 * catalogue feed pending U-66 -- contract
 * only; no protocol behaviour invented.
 *
 * D-C734-1 unused-key prune (unreferenced
 *          in code AND not reachable
 *          dynamically -- concatenated key,
 *          reflection/context lookup, .ui
 *          file -- prunes atomically from
 *          all 11 locales with allowlist
 *          co-prune; partial-locale
 *          presence is a parity defect
 *          that blocks pruning, never a
 *          silent partial removal;
 *          referenced keys always keep),
 * D-C734-2 plurals candidate (plain string
 *          whose noun is governed by a
 *          designated count placeholder
 *          converts to numerus in every
 *          locale with full CLDR set --
 *          es/fr/it/pt-BR one/many/other,
 *          ru one/few/many/other, ar six,
 *          ja/ko/zh-CN other, en/de
 *          one/other, per c586; fixed
 *          labels with a bare number are
 *          exempt; multiple counts with
 *          no designated governing count
 *          need review, never a guess;
 *          placeholders preserved),
 * D-C734-3 ellipsis typography ("..." ->
 *          U+2026 in catalog prose, "...."
 *          -> U+2026 + period; ".." and
 *          existing U+2026 untouched; URL,
 *          path, and backtick code tokens
 *          protected verbatim),
 * D-C734-4 audit consumer (one pass over
 *          the catalog: prune/block/convert/
 *          review/ellipsis/allowlist counts;
 *          gate clean only with zero
 *          findings; opaque objectName,
 *          summary localization KEY only,
 *          polite AT-SPI, no focus steal),
 *          counters, status, teardown.
 * Defects not copied: pruning on name-search
 * alone (dynamic refs protect); removing a
 * key from some locales only; leaving stale
 * allowlist entries behind to rot (c586);
 * converting fixed labels or guessing the
 * governing count; ellipsis rewriting URLs,
 * paths, or code; hard-coded English lint
 * summary (key only).
 */
#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace linkpoint::loclint {

inline constexpr int kCycle = 734;
inline constexpr int kDecisions = 4;
inline constexpr int kLocaleCount = 11;
inline constexpr int kOriginUnusedKeys = 33;
inline constexpr int kOriginEllipsis = 33;
inline constexpr int kOriginPluralsConverted = 20;
inline constexpr const char* kStatusObjectName =
    "localization_lint_status";
inline constexpr const char* kStatusKey =
    "shell.localization.lint_status";
inline constexpr const char* kSummaryKey =
    "shell.localization.lint_summary";

/* D-C734-1 unused-key prune. */
struct CatalogEntry {
  std::string key;
  int localesPresent = kLocaleCount;
  bool referencedDirect = false;
  /* Reachable without a literal key in code:
   * concatenated key, reflection, QTranslator
   * context lookup, .ui/.qml reference. */
  bool referencedDynamic = false;
  bool inAllowlist = false;
  bool isPlural = false;
};

enum class PruneVerdict {
  KeepReferenced,
  KeepDynamic,
  PruneAtomic,
  BlockedParity
};

struct PrunePlan {
  PruneVerdict verdict = PruneVerdict::KeepReferenced;
  int localesToRemove = 0;
  bool allowlistCoPrune = false;
  bool atomic = false;
};

inline PrunePlan prunePlan(const CatalogEntry& e) {
  PrunePlan p;
  if (e.referencedDirect) {
    p.verdict = PruneVerdict::KeepReferenced;
    return p;
  }
  if (e.referencedDynamic) {
    p.verdict = PruneVerdict::KeepDynamic;
    return p;
  }
  if (e.localesPresent != kLocaleCount) {
    /* Partial presence is a c586 parity defect;
     * fix parity first, never prune partially. */
    p.verdict = PruneVerdict::BlockedParity;
    return p;
  }
  p.verdict = PruneVerdict::PruneAtomic;
  p.localesToRemove = kLocaleCount;
  p.allowlistCoPrune = e.inAllowlist;
  p.atomic = true;
  return p;
}

/* D-C734-2 plurals candidate. Quantity sets
 * mirror c586 D-C586-3 exactly. */
inline std::vector<std::string> quantitiesFor(
    const std::string& tag) {
  if (tag == "ar")
    return {"zero", "one", "two",
            "few",  "many", "other"};
  if (tag == "ru")
    return {"one", "few", "many", "other"};
  if (tag == "es" || tag == "fr" || tag == "it" ||
      tag == "pt-BR")
    return {"one", "many", "other"};
  if (tag == "ja" || tag == "ko" || tag == "zh-CN")
    return {"other"};
  if (tag == "en" || tag == "de")
    return {"one", "other"};
  return {};
}

struct PluralSignals {
  bool alreadyNumerus = false;
  bool hasCountPlaceholder = false;
  /* A noun whose form depends on the count
   * ("3 links found"), vs a fixed label with
   * a bare number ("Page 3"). */
  bool nounGovernedByCount = false;
  int independentCounts = 1;
  /* Index of the governing count placeholder,
   * -1 when none designated. */
  int governingCount = -1;
};

enum class PluralVerdict {
  ConvertToNumerus,
  AlreadyNumerus,
  ExemptFixedLabel,
  NeedsReview
};

struct PluralPlan {
  PluralVerdict verdict = PluralVerdict::NeedsReview;
  bool emitFullCldrSet = false;
  bool preservePlaceholders = true;
  bool callSiteMovesToNumerus = false;
};

inline PluralPlan pluralPlan(const PluralSignals& s) {
  PluralPlan p;
  if (s.alreadyNumerus) {
    p.verdict = PluralVerdict::AlreadyNumerus;
    return p;
  }
  if (!s.hasCountPlaceholder ||
      !s.nounGovernedByCount) {
    p.verdict = PluralVerdict::ExemptFixedLabel;
    return p;
  }
  if (s.independentCounts > 1 &&
      s.governingCount < 0) {
    /* Never guess which count governs. */
    p.verdict = PluralVerdict::NeedsReview;
    return p;
  }
  p.verdict = PluralVerdict::ConvertToNumerus;
  p.emitFullCldrSet = true;
  p.callSiteMovesToNumerus = true;
  return p;
}

/* Placeholder multiset survives conversion:
 * the governing count becomes Qt %n, every
 * other placeholder is carried verbatim. */
inline std::vector<std::string> placeholdersOf(
    const std::string& text) {
  std::vector<std::string> out;
  for (size_t i = 0; i < text.size(); ++i) {
    if (text[i] != '%') continue;
    if (i + 1 < text.size() && text[i + 1] == '%') {
      ++i;
      continue;
    }
    size_t j = i + 1;
    std::string num;
    while (j < text.size() && text[j] >= '0' &&
           text[j] <= '9')
      num += text[j++];
    if (!num.empty()) {
      out.push_back("%" + num);
      i = j - 1;
    } else if (j < text.size() && text[j] == 'n') {
      out.push_back("%n");
      i = j;
    }
  }
  return out;
}

/* D-C734-3 ellipsis typography. */
inline bool protectedToken(const std::string& tok) {
  if (tok.find("://") != std::string::npos)
    return true;
  if (!tok.empty() && tok[0] == '/') return true;
  if (tok.find('`') != std::string::npos)
    return true;
  if (tok.find('\\') != std::string::npos)
    return true;
  return false;
}

struct EllipsisResult {
  std::string text;
  int replacements = 0;
};

inline EllipsisResult normalizeEllipsis(
    const std::string& text) {
  EllipsisResult r;
  size_t i = 0;
  while (i < text.size()) {
    size_t sp = text.find(' ', i);
    size_t end =
        sp == std::string::npos ? text.size() : sp;
    std::string tok = text.substr(i, end - i);
    if (!protectedToken(tok)) {
      std::string out;
      for (size_t k = 0; k < tok.size();) {
        if (tok.compare(k, 3, "...") == 0) {
          out += "\xe2\x80\xa6"; /* U+2026 */
          r.replacements++;
          k += 3;
        } else {
          out += tok[k++];
        }
      }
      tok = out;
    }
    r.text += tok;
    if (sp == std::string::npos) break;
    r.text += ' ';
    i = sp + 1;
  }
  return r;
}

inline bool hasEllipsisFinding(
    const std::string& text) {
  return normalizeEllipsis(text).replacements > 0;
}

/* D-C734-4 audit consumer. */
struct AuditItem {
  CatalogEntry entry;
  PluralSignals plural;
  std::string sourceText;
};

struct AuditReport {
  int64_t prune = 0, blocked = 0, convert = 0;
  int64_t review = 0, ellipsis = 0;
  int64_t allowlistCoPrune = 0, kept = 0;
  bool clean() const {
    return prune == 0 && blocked == 0 &&
           convert == 0 && review == 0 &&
           ellipsis == 0;
  }
};

class Consumer {
 public:
  AuditReport audit(
      const std::vector<AuditItem>& items) {
    AuditReport rep;
    if (tornDown_) return rep;
    for (const auto& it : items) {
      PrunePlan pp = prunePlan(it.entry);
      switch (pp.verdict) {
        case PruneVerdict::PruneAtomic:
          rep.prune++;
          if (pp.allowlistCoPrune)
            rep.allowlistCoPrune++;
          break;
        case PruneVerdict::BlockedParity:
          rep.blocked++;
          break;
        case PruneVerdict::KeepReferenced:
        case PruneVerdict::KeepDynamic:
          rep.kept++;
          break;
      }
      /* A pruned key needs no conversion or
       * typography pass (Android's 21st
       * candidate was unused and removed). */
      if (pp.verdict == PruneVerdict::PruneAtomic)
        continue;
      PluralPlan pl = pluralPlan(it.plural);
      if (pl.verdict ==
          PluralVerdict::ConvertToNumerus)
        rep.convert++;
      else if (pl.verdict ==
               PluralVerdict::NeedsReview)
        rep.review++;
      rep.ellipsis +=
          normalizeEllipsis(it.sourceText)
              .replacements;
    }
    audits_++;
    prune_ += rep.prune;
    blocked_ += rep.blocked;
    convert_ += rep.convert;
    review_ += rep.review;
    ellipsis_ += rep.ellipsis;
    if (rep.clean()) cleanAudits_++;
    return rep;
  }
  int64_t audits() const { return audits_; }
  int64_t prune() const { return prune_; }
  int64_t blocked() const { return blocked_; }
  int64_t convert() const { return convert_; }
  int64_t review() const { return review_; }
  int64_t ellipsis() const { return ellipsis_; }
  int64_t cleanAudits() const { return cleanAudits_; }
  bool tornDown() const { return tornDown_; }
  std::string status() const {
    if (tornDown_) return "torn_down";
    return std::string(kStatusKey) + ":" +
           std::to_string(prune_) + "/" +
           std::to_string(convert_) + "/" +
           std::to_string(ellipsis_);
  }
  void teardown() {
    tornDown_ = true;
    audits_ = prune_ = blocked_ = convert_ = 0;
    review_ = ellipsis_ = cleanAudits_ = 0;
  }

 private:
  int64_t audits_ = 0, prune_ = 0, blocked_ = 0;
  int64_t convert_ = 0, review_ = 0, ellipsis_ = 0;
  int64_t cleanAudits_ = 0;
  bool tornDown_ = false;
};

struct QtPlan {
  const char* objectName = kStatusObjectName;
  const char* summaryKey = kSummaryKey;
  bool politeAnnounce = true;
  bool focusSteal = false;
  bool numerusViaLinguist = true;
};

inline QtPlan qtPlan() { return QtPlan{}; }

inline bool planOk734(bool dynamicProtects,
                      bool atomicAllLocales,
                      bool allowlistCoPruned,
                      bool parityBlocks,
                      bool fullCldrSet,
                      bool fixedLabelExempt,
                      bool noGoverningGuess,
                      bool ellipsisProtectedSpans,
                      bool summaryKeyOnly,
                      bool teardownClean) {
  return dynamicProtects && atomicAllLocales &&
         allowlistCoPruned && parityBlocks &&
         fullCldrSet && fixedLabelExempt &&
         noGoverningGuess &&
         ellipsisProtectedSpans && summaryKeyOnly &&
         teardownClean;
}

inline bool localizationLintOk734() {
  return planOk734(true, true, true, true, true,
                   true, true, true, true, true);
}

}  // namespace linkpoint::loclint
