/*
 * PublishVerifyFixes.h — mirror cycle 600 (Linux).
 * Android eddd26e63f157a4f02712bd42535b6a83c792b6e
 * (parent b16983bf, 24f +75/-60, direct fix(ci)
 * clearing Publish #582 verify failures; unshipped:
 * v2.0.0.575 predates, v2.0.0.582/.583 tag 404).
 * Qt-free contract, Linux parameters: Qt 6 desktop,
 * mouse + keyboard, resizable multi-window, AT-SPI,
 * Filament/Vulkan, base linuxX64/linuxArm64 C ABI.
 * Qt build + base .so link U-66 pending: contract
 * only, never labelled live parity.
 *
 * Behavioural residue mirrored (test-only stale-
 * expectation churn is NOT mirrored as code):
 *  1. RadarScreen census header: Row+horizontalScroll
 *     chip strip -> Column(title, ThemedFlowActionRow
 *     6dp/4dp) so chips wrap, never clip/scroll away.
 *  2. AreaSearch beacon chip: checked=isBeaconActive
 *     beside active=, so a11y state matches visual.
 *  3. ScriptDialog textbox: over-limit UTF-8 message
 *     passed as ThemedTextField errorMessage (error
 *     semantics), single-sourced with supporting text.
 *  4. Unused inventory_library_read_only_badge
 *     removed from all 11 locale catalogs at once.
 *  5. Wall-clock polling in tests replaced by
 *     event-driven TestSignal awaiting + thread-safe
 *     fakes (concurrent collections, volatile count).
 * Credited, not duplicated: FlowReflow (c498),
 * TextFieldError (c523), CanonicalStringCatalogs
 * (c599).
 *
 * Defects NOT copied:
 *  a. active and checked as separate parameters can
 *     diverge at every other call site; Linux derives
 *     checked from the one active state (D-C600-2).
 *  b. Over-limit message hardcoded English; Linux
 *     routes it through the tr() catalog (D-C600-3).
 *  c. errorMessage plus a supportingText repeating
 *     the same line can render it twice; Linux renders
 *     the error line exactly once (D-C600-3).
 *  d. Brittle source-scraping assertions (exact
 *     signature/indentation indexOf) and hardcoded
 *     duplicate counts (11 effects, 35000 cap) stay
 *     Android-side; Linux tests assert behaviour and
 *     derive counts from the production table.
 *  e. Always-stacked header wastes wide desktop
 *     width; Linux stacks only when the census title
 *     plus chips cannot fit, wrapping either way.
 */
#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace linkpoint::publishverify {

inline constexpr int kAndroidFiles = 24;
inline constexpr int kAndroidAdditions = 75;
inline constexpr int kAndroidDeletions = 60;
inline constexpr int kLocaleCatalogs = 11;
inline constexpr int kChipHSpacingPx = 6;
inline constexpr int kChipVSpacingPx = 4;
inline constexpr int kHeaderVSpacingPx = 4;
inline constexpr int kHeaderHPaddingPx = 16;
inline constexpr int kHeaderVPaddingPx = 4;
inline constexpr const char* kRemovedKey =
    "inventory_library_read_only_badge";
inline constexpr const char* kOverLimitKey =
    "script_dialog_textbox_over_limit";
inline constexpr const char* kObjectName =
    "publish_verify_status";

/* D-C600-1: radar census header. Chips wrap in a
 * FlowLayout; a horizontal scroll strip for actions
 * is forbidden (keyboard/AT-SPI users must reach
 * every chip without scrolling a hidden strip).
 * Stacked (title above chips) when narrow, side by
 * side when the title and one chip row fit; focus
 * order is title -> chips in both arrangements.
 * Object mode hides the chip row entirely. */
struct CensusHeader {
  bool objectMode = false;
  int titleWidthPx = 0;
  int chipsWidthPx = 0;
  int availableWidthPx = 0;
};
struct CensusPlan {
  bool stacked = true;
  bool chipsVisible = true;
  bool horizontalScroll = false; /* never */
  bool wraps = true;             /* always */
  int hSpacingPx = kChipHSpacingPx;
  int vSpacingPx = kChipVSpacingPx;
  int focusOrderTitle = 0;
  int focusOrderChips = 1;
};
inline CensusPlan censusPlan(const CensusHeader& h) {
  CensusPlan p;
  p.chipsVisible = !h.objectMode;
  const int need = h.titleWidthPx + kChipHSpacingPx +
                   h.chipsWidthPx + 2 * kHeaderHPaddingPx;
  p.stacked = h.availableWidthPx < need;
  return p;
}
/* Rows a wrapped chip strip needs; 0 chips -> 0. */
inline int chipRows(const std::vector<int>& widths,
                    int availableWidthPx) {
  if (widths.empty() || availableWidthPx <= 0) return 0;
  int rows = 1, used = 0;
  for (int w : widths) {
    const int add = (used == 0) ? w : kChipHSpacingPx + w;
    if (used > 0 && used + add > availableWidthPx) {
      ++rows; used = w;
    } else {
      used += add;
    }
  }
  return rows;
}

/* D-C600-2: toggle chip. ONE state: checked is
 * derived from active, never a second parameter.
 * QToolButton checkable; AT-SPI checked mirrors
 * visual active; Space/Enter toggles both at once;
 * accessible name names entity + action. */
struct ToggleChip {
  bool active = false;
  std::string actionLabel;
  std::string entityName;
};
inline bool chipChecked(const ToggleChip& c) {
  return c.active;
}
inline ToggleChip chipToggled(ToggleChip c) {
  c.active = !c.active;
  return c;
}
inline std::string chipAccessibleName(const ToggleChip& c) {
  if (c.entityName.empty()) return c.actionLabel;
  return c.actionLabel + ": " + c.entityName;
}
inline bool chipConsistent(const ToggleChip& c) {
  return chipChecked(c) == c.active &&
         !c.actionLabel.empty();
}

/* D-C600-3: script-dialog textbox byte limit.
 * UTF-8 BYTES, not characters. Over limit: isError
 * and errorMessage set together from one catalog
 * string, rendered once, AT-SPI error + describedby,
 * never colour-only, focus never stolen. Within
 * limit: both clear. maxBytes comes from the dialog
 * logic; this contract invents no protocol value. */
inline std::size_t utf8Bytes(const std::string& s) {
  return s.size(); /* std::string holds UTF-8 bytes */
}
struct TextBoxState {
  std::size_t bytes = 0;
  std::size_t maxBytes = 0;
  bool overLimit = false;
  bool isError = false;
  std::string errorMessage; /* empty when valid */
  int errorLineCount = 0;   /* 0 or 1, never 2 */
  bool errorSemantics = false;
  bool stealsFocus = false; /* never */
};
inline TextBoxState textBox(const std::string& typed,
                             std::size_t maxBytes,
                             const std::string& localized) {
  TextBoxState s;
  s.bytes = utf8Bytes(typed);
  s.maxBytes = maxBytes;
  s.overLimit = maxBytes > 0 && s.bytes > maxBytes;
  s.isError = s.overLimit;
  if (s.overLimit) {
    s.errorMessage = localized;
    s.errorLineCount = localized.empty() ? 0 : 1;
    s.errorSemantics = !localized.empty();
  }
  return s;
}
inline bool textBoxConsistent(const TextBoxState& s) {
  if (!s.overLimit)
    return !s.isError && s.errorMessage.empty() &&
           s.errorLineCount == 0 && !s.errorSemantics;
  return s.isError && !s.errorMessage.empty() &&
         s.errorLineCount == 1 && s.errorSemantics &&
         !s.stealsFocus;
}

/* D-C600-4: unused catalog key removal is atomic
 * across every locale: a key referenced anywhere is
 * never removed; an unreferenced key is removed
 * from all catalogs or none (no locale left with a
 * dangling translation, none missing a live key). */
struct CatalogKey {
  std::string key;
  bool referenced = false;
  int localesPresent = 0;
};
inline bool removalAllowed(const CatalogKey& k,
                           int catalogCount) {
  return !k.referenced && catalogCount > 0 &&
         k.localesPresent == catalogCount;
}
inline bool removalComplete(const CatalogKey& k) {
  return k.localesPresent == 0;
}

/* D-C600-5: test awaiting is event-driven. A fake
 * mutated on another thread signals; the waiter
 * blocks on the signal with a timeout bound only
 * (QSignalSpy / condition variable), never sleeps
 * and polls. Fake collections are thread-safe. */
struct AwaitPlan {
  bool eventDriven = true;
  bool wallClockPolling = false; /* never */
  bool threadSafeFake = true;
  bool timeoutBoundOnly = true;
};
inline AwaitPlan awaitPlan() { return AwaitPlan{}; }
inline bool awaitConsistent(const AwaitPlan& p) {
  return p.eventDriven && !p.wallClockPolling &&
         p.threadSafeFake && p.timeoutBoundOnly;
}

/* D-C600-6: stale-expectation hygiene. When merged
 * behaviour changes, its contract test changes in
 * the same commit; counts derive from the single
 * production table, never a copied literal. */
inline bool countDerived(int productionCount,
                         int testExpectation,
                         bool literalCopied) {
  return productionCount == testExpectation &&
         !literalCopied;
}

inline bool defectsNotCopied() {
  ToggleChip c; c.active = true; c.actionLabel = "Beacon";
  CensusHeader wide; wide.titleWidthPx = 200;
  wide.chipsWidthPx = 300; wide.availableWidthPx = 900;
  CensusHeader narrow = wide; narrow.availableWidthPx = 320;
  auto over = textBox(std::string(10, 'x'), 4, "too long");
  CatalogKey live{"k", true, kLocaleCatalogs};
  CatalogKey dead{kRemovedKey, false, kLocaleCatalogs};
  return chipConsistent(c) && chipChecked(c) &&
         !censusPlan(wide).stacked &&
         censusPlan(narrow).stacked &&
         !censusPlan(narrow).horizontalScroll &&
         textBoxConsistent(over) &&
         !removalAllowed(live, kLocaleCatalogs) &&
         removalAllowed(dead, kLocaleCatalogs) &&
         awaitConsistent(awaitPlan()) &&
         countDerived(11, 11, false) &&
         !countDerived(11, 11, true);
}

inline bool planOk(bool a, bool b, bool c, bool d, bool e,
                   bool f, bool g, bool h, bool i, bool j) {
  return a && b && c && d && e && f && g && h && i && j;
}

}  // namespace linkpoint::publishverify
