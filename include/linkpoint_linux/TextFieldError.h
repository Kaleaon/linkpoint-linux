/* Mirror cycle 523: Android PR #359 "Add
 * errorMessage to ThemedTextField and enforce
 * error semantics". Qt-free contract, Linux
 * desktop (C++ Qt6, resizable, keyboard-first,
 * XDG, Filament Vulkan over base linux .so C
 * ABI) -- translation, never copy. Origin:
 * merge 0f22728e2e18968f51ffc98b3bbe05e2b630a98f,
 * head ed5033764d0f984c0a0815eb844c86f1c0acadc3,
 * base fea8865c9b9f31272fa3ee10196a6c05cac631ca,
 * 13 files +272/-32 (exact PAT gh.py
 * pulls/359+files GH_LIMIT=1000000). Slice
 * mirrored: ThemedTextField errorMessage +
 * 11 validated call sites in 7 UI files +
 * AccessibleControlsTest guardrail. Remainder
 * recorded unmirrored: bundled NativeBufferPool
 * nanoClock injection + SharedTextureCache
 * Coordinator clock forwarding/test (distinct
 * texture-budget surface, not this chunk).
 * No prior Linux themed-field error contract;
 * credits c510 focus ring, c512/c522 polite
 * live regions, PR12 form controls, U63 i18n.
 * Camera-bookmark Linux leg still owed, noted,
 * not displacing this target.
 *
 * D-C523-1: optional error message, backward
 * compatible. ThemedTextField gains
 * errorMessage: String? = null beside the
 * existing isError: Boolean = false.
 * effectiveIsError = isError ||
 * !errorMessage.isNullOrBlank() (blank = empty
 * or whitespace-only). A non-blank message
 * alone therefore turns the field to its error
 * presentation even if the caller forgot
 * isError; isError alone still works visually
 * (see defect 1 -- it carries no copy).
 * D-C523-2: error semantics only when
 * non-blank. Modifier.linkpointFieldError(
 * errorMessage) attaches SemanticsProperties
 * .Error = message for TalkBack; null/blank
 * attaches nothing and returns the identity
 * modifier (buildFieldErrorSemantics +
 * linkpointFieldError unit vectors: "Enter a
 * valid UUID." / "Invalid endpoint URL." set,
 * null and "   " unset). Linux: AT-SPI error
 * state + accessible description on the
 * QLineEdit, set only for a non-blank
 * sanitised message, cleared with it.
 * D-C523-3: visible copy, exactly once.
 * supportingText resolution: caller-supplied
 * supportingText wins; else a non-blank
 * errorMessage renders default supporting
 * Text(message) with polite live-region
 * semantics (linkpointPoliteStatus); else no
 * supporting line. Error is never colour-only
 * (WCAG 2.2 SC 3.3.1 identification, SC 1.4.1
 * use of colour, SC 4.1.2 name/role/value).
 * Linux: one QLabel under the field, buddy-
 * linked, theme error token + text; polite
 * QAccessible announcement on appear/change,
 * never steals keyboard focus, no repeat
 * announcement for an unchanged message while
 * typing (announcer dedupe below).
 * D-C523-4: 11 migrated call sites, 7 files.
 * BugReportUi bug_endpoint_input (invalid =
 * non-blank draft && !isValidEndpoint, single
 * isInvalidEndpoint val feeds isError +
 * localized errorMessage + custom polite
 * supporting); BuildStudioSheet
 * build_legacy_tex_uuid, build_pbr_base_uuid
 * and PbrTextureSlotRow ${testTagPrefix}_input
 * (supportingText replaced by errorMessage,
 * default polite line); McpControlCenter
 * mcp_public_url_input + mcp_relay_url_input
 * (errorMessage = (validation as? Invalid)
 * ?.reason?.takeIf { isError } -- reason
 * suppressed unless the field is in error);
 * MoreScreens contact editor (errorMessage =
 * error, custom polite supporting kept) and
 * settings_rlva_trusted_owner_input (localized
 * errorMessage when invalid, detached error
 * Text block deleted -- copy now lives with
 * the field); ProfileInventoryTexturePicker
 * profile_display_name_input (errorMessage =
 * serverError ?: validationError -- server
 * wins; supporting msg = server ?: validation
 * ?: cooldownHint); SoundScreen
 * sound_custom_stream_input (non-blank &&
 * !isPlayableHttpUrl, localized message,
 * custom polite supporting); CacheSettings
 * limit input (errorMessage + supporting from
 * one limitErrorMessage val; new localized
 * settings_cache_limit_error_gb "Enter 0.25
 * to 100 GB" / _mb "Enter 256 to 102400 MB";
 * valid state keeps range hint "Range: 256 MB
 * (0.25 GB) - 100 GB (102,400 MB)" with en
 * dash in the source). Empty/blank draft is
 * NOT an error at the endpoint/stream sites
 * (optional fields). Qt objectNames keep the
 * same identifiers; strings via U63 .ts keys.
 * D-C523-5: source guardrail. Accessible
 * ControlsTest scans every .kt under ui/:
 * balance parentheses (string-aware) per
 * ThemedTextField( call, skip the fun
 * declaration, a call whose isError expr is
 * present and != "false" is validated and
 * must contain errorMessage = or
 * .linkpointFieldError(; at least 27 validated
 * calls expected. Scanner samples pinned:
 * isError=hasError alone violates, isError=
 * true alone violates, +errorMessage passes,
 * +linkpointFieldError modifier passes.
 * Linux equivalent: scanSource() here, run
 * over Qt sources in CI; same samples.
 * D-C523-6: Linux parameters. Resizable Qt6
 * dialogs, keyboard-first (Tab order field ->
 * supporting text is not focusable -> next
 * control; error never moves focus), XDG
 * config untouched (error state session-only,
 * never persisted), Filament/Vulkan surface
 * unaffected. Message sanitised for AT-SPI:
 * control chars stripped, trimmed, capped.
 * Defects not copied: (1) isError=true with
 * null/blank errorMessage remains legal --
 * red border, no semantics, no copy (the
 * exact WCAG gap the PR closes elsewhere);
 * resolve() flags it as a violation and
 * planOk requires a message for every
 * effective error. (2) Guardrail counts
 * errorMessage = null (or a dynamically blank
 * value) as compliant -- scanner here flags a
 * literal null; runtime blank is defect 1.
 * (3) Guardrail regexes: isError expr capture
 * [^,\n)] truncates at commas/parens, string
 * scan ignores raw/triple strings, char
 * literals and comments, "fun " prefix window
 * is 12 chars -- recorded; scanner here is
 * behavioural for the pinned samples, not a
 * Kotlin parser. (4) Several call sites pass
 * both errorMessage and a custom supporting
 * Text repeating it, some without polite
 * semantics (Cache, MCP, Profile) -- visible
 * once but announcement inconsistent; Linux
 * plan requires polite announcement regardless
 * of custom supporting and exactly one
 * visible error line. (5) No announcement
 * dedupe on Android: recomposition with the
 * same message can re-announce; announcer
 * here dedupes until cleared/changed.
 * (6) Bundled nanoClock texture-budget change
 * rides an a11y PR -- recorded as remainder,
 * not silently mirrored here.
 * Pending honestly: Qt6 QLineEdit/QLabel/
 * AT-SPI wiring in src/, base linux .so (no
 * field surface there), live Orca leg.
 * Contract + harness proof only. */
#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace linkpoint::textfielderror {

inline constexpr int kPr = 359;
inline constexpr const char* kMergeSha =
    "0f22728e2e18968f51ffc98b3bbe05e2b630a98f";
inline constexpr const char* kHeadSha =
    "ed5033764d0f984c0a0815eb844c86f1c0acadc3";
inline constexpr const char* kBaseSha =
    "fea8865c9b9f31272fa3ee10196a6c05cac631ca";
inline constexpr int kFiles = 13;
inline constexpr int kAdditions = 272;
inline constexpr int kDeletions = 32;
inline constexpr int kMigratedCallSites = 11;
inline constexpr int kMigratedFiles = 7;
inline constexpr int kMinValidatedCalls = 27;
inline constexpr int kMessageCap = 200;

inline constexpr const char* kCacheErrorGb =
    "Enter 0.25 to 100 GB";
inline constexpr const char* kCacheErrorMb =
    "Enter 256 to 102400 MB";
inline constexpr const char* kCacheRangeHint =
    "Range: 256 MB (0.25 GB) \xe2\x80\x93 100 GB "
    "(102,400 MB)";

/* D-4 inventory: objectNames of the 11 sites
 * (contact + cache inputs carry no testTag in
 * the patch; named by surface here). */
inline constexpr const char* kCallSites[] = {
    "bug_endpoint_input", "build_legacy_tex_uuid",
    "build_pbr_base_uuid", "pbr_slot_input",
    "mcp_public_url_input", "mcp_relay_url_input",
    "contact_link_input",
    "settings_rlva_trusted_owner_input",
    "profile_display_name_input",
    "sound_custom_stream_input", "cache_limit_input"};

inline bool isBlank(const std::string& s) {
  for (char c : s)
    if (c != ' ' && c != '\t' && c != '\n' &&
        c != '\r')
      return false;
  return true;
}

/* Sanitise for display/AT-SPI: strip controls,
 * trim, cap. Blank -> "". */
inline std::string sanitise(const std::string& in) {
  std::string out;
  for (char c : in) {
    unsigned char u = static_cast<unsigned char>(c);
    if (u < 0x20 || u == 0x7f) continue;
    out += c;
    if ((int)out.size() >= kMessageCap) break;
  }
  size_t b = out.find_first_not_of(' ');
  if (b == std::string::npos) return "";
  size_t e = out.find_last_not_of(' ');
  return out.substr(b, e - b + 1);
}

enum class Supporting : int {
  None = 0,        /* no supporting line */
  Custom = 1,      /* caller supporting wins */
  DefaultError = 2 /* polite error line */
};

struct Resolution {
  bool effectiveIsError = false;
  bool semanticsError = false; /* AT-SPI Error set */
  std::string semanticsText;   /* sanitised message */
  Supporting supporting = Supporting::None;
  bool politeAnnounce = false;
  bool violation = false; /* defect 1: error, no copy */
};

/* D-1..D-3 resolution. hasCustomSupporting =
 * caller supplied supportingText. Hardened:
 * politeAnnounce whenever a non-blank message
 * is present, custom supporting or not. */
inline Resolution resolve(bool isError,
                          const std::string& errorMessage,
                          bool hasCustomSupporting) {
  Resolution r;
  std::string msg = sanitise(errorMessage);
  bool hasMsg = !msg.empty();
  r.effectiveIsError = isError || hasMsg;
  r.semanticsError = hasMsg;
  r.semanticsText = hasMsg ? msg : "";
  r.supporting = hasCustomSupporting
      ? Supporting::Custom
      : (hasMsg ? Supporting::DefaultError
                : Supporting::None);
  r.politeAnnounce = hasMsg;
  r.violation = r.effectiveIsError && !hasMsg;
  return r;
}

/* D-4 precedence helpers. */
inline std::string profileError(
    const std::string& serverError,
    const std::string& validationError) {
  return !serverError.empty() ? serverError
                               : validationError;
}
inline std::string mcpError(bool isError,
                            bool invalid,
                            const std::string& reason) {
  return (isError && invalid) ? reason : "";
}
inline std::string cacheError(bool inputInvalid,
                              bool inputInGb) {
  if (!inputInvalid) return "";
  return inputInGb ? kCacheErrorGb : kCacheErrorMb;
}
/* Optional URL fields: blank draft is valid. */
inline bool optionalUrlInvalid(
    const std::string& draft, bool playableOrValid) {
  return !isBlank(draft) && !playableOrValid;
}

/* D-3/D-6 announcer: announce on appear or
 * change, dedupe repeats, re-announce after a
 * clear. Returns true when Qt should post the
 * polite accessible announcement. */
class ErrorAnnouncer {
 public:
  bool update(const std::string& errorMessage) {
    std::string msg = sanitise(errorMessage);
    if (msg.empty()) {
      announced_.clear();
      return false;
    }
    if (msg == announced_) return false;
    announced_ = msg;
    return true;
  }
  const std::string& announced() const {
    return announced_;
  }

 private:
  std::string announced_;
};

/* D-5 guardrail scanner (behavioural port).
 * Counts validated ThemedTextField calls and
 * lists violations. Hardened vs Android:
 * errorMessage = null is a violation. */
struct ScanResult {
  int validated = 0;
  std::vector<std::string> violations;
};

inline ScanResult scanSource(const std::string& src) {
  ScanResult res;
  const std::string needle = "ThemedTextField";
  size_t pos = 0;
  while (true) {
    size_t at = src.find(needle, pos);
    if (at == std::string::npos) break;
    pos = at + needle.size();
    /* skip fun declaration (12-char window) */
    size_t pre = at > 12 ? at - 12 : 0;
    if (src.substr(pre, at - pre).find("fun ") !=
        std::string::npos)
      continue;
    size_t open = src.find('(', at);
    if (open == std::string::npos) break;
    /* balance parens, string-aware */
    int depth = 0;
    size_t i = open;
    bool inStr = false, esc = false;
    for (; i < src.size(); i++) {
      char ch = src[i];
      if (inStr) {
        if (esc) esc = false;
        else if (ch == '\\') esc = true;
        else if (ch == '"') inStr = false;
      } else if (ch == '"') inStr = true;
      else if (ch == '(') depth++;
      else if (ch == ')') {
        if (--depth == 0) break;
      }
    }
    std::string call =
        src.substr(at, (i + 1 <= src.size()
                            ? i + 1 - at
                            : src.size() - at));
    size_t ie = call.find("isError");
    if (ie == std::string::npos) continue;
    size_t eq = call.find('=', ie);
    if (eq == std::string::npos) continue;
    size_t e0 = call.find_first_not_of(" \t\n", eq + 1);
    if (e0 == std::string::npos) continue;
    size_t e1 = call.find_first_of(",\n)", e0);
    std::string expr = call.substr(
        e0, (e1 == std::string::npos ? call.size()
                                     : e1) - e0);
    while (!expr.empty() && expr.back() == ' ')
      expr.pop_back();
    if (expr == "false") continue;
    res.validated++;
    bool hasMsg = false;
    size_t em = call.find("errorMessage");
    if (em != std::string::npos) {
      size_t eeq = call.find('=', em);
      size_t v0 = eeq == std::string::npos
          ? std::string::npos
          : call.find_first_not_of(" \t\n", eeq + 1);
      /* literal null does not comply (hardened) */
      hasMsg = v0 != std::string::npos &&
               call.compare(v0, 4, "null") != 0;
    }
    bool hasMod =
        call.find(".linkpointFieldError(") !=
        std::string::npos;
    if (!hasMsg && !hasMod) {
      int line = 1;
      for (size_t k = 0; k < at && k < src.size(); k++)
        if (src[k] == '\n') line++;
      res.violations.push_back(
          "line " + std::to_string(line) +
          " isError=" + expr +
          " without errorMessage");
    }
  }
  return res;
}

inline bool planOk(bool optionalMessageCompat,
                   bool effectiveFromMessage,
                   bool semanticsOnlyNonBlank,
                   bool visibleCopyOncePolite,
                   bool elevenSitesMigrated,
                   bool precedenceRules,
                   bool guardrailScanner,
                   bool messageForEveryError,
                   bool announceDedupeNoFocusSteal,
                   bool localizedQtTranslation) {
  return optionalMessageCompat &&
         effectiveFromMessage &&
         semanticsOnlyNonBlank &&
         visibleCopyOncePolite &&
         elevenSitesMigrated && precedenceRules &&
         guardrailScanner && messageForEveryError &&
         announceDedupeNoFocusSteal &&
         localizedQtTranslation;
}

}  // namespace linkpoint::textfielderror
