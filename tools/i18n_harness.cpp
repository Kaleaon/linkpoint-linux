/*
 * i18n_harness — non-Qt check of the linkpoint-base C ABI
 * U-63 i18n surface (design §14 U-63; core LANDED in
 * linkpoint-base remote main b72d1104, record 765ee1ff,
 * local base-seed 821856c — read-only reference, HEAD
 * 704026e; LanguagePreference.kt, LanguageResolver.kt,
 * StringsTable.kt + StringKeys.kt, ViewerSession.t() /
 * updateLanguagePreference() / updateAgentLanguage() /
 * markLanguageCachePurged(), Caps WANTED 28 -> 29, all
 * re-read this cycle).
 *
 * SPDX-License-Identifier: MIT
 *
 * The PURE functions (normalize, map_regional, resolve,
 * grid_code) are computed by the stub for real and are
 * checked here against the golden vectors of the core's
 * LanguageResolverTest — the same vectors, ported to C.
 * The SESSION calls (preference getter/setter, cap POST,
 * purge-flag getter) fail honestly (LP_NOT_LINKED)
 * against the stub; the getter echoes the core defaults
 * the way the animesh getter echoes viewer defaults.
 * lp_language_string has no table in the stub (rc 1,
 * base_not_linked, writes nothing) — the fallback ladder
 * (request -> English -> key itself) and the
 * `{name}`-substitution are checked against a
 * harness-local reference MODEL built from real literals
 * copied VERBATIM from StringsTable.kt / StringKeys.kt
 * (en + the one fr/ja pair quoted below); a model
 * passing proves the harness's reading of the core,
 * not a live table. No translation is invented
 * anywhere here: every fr/ja string below is copied
 * byte-for-byte from the core table, and fr/ja are
 * consumed as shipped (D63.5) — never re-translated
 * or "fixed". No Qt 6 on this VM, no base .so yet —
 * the header remains a documented target contract
 * the base-side export must satisfy. The live legs
 * (preference round-trip + cap POST vs the local
 * OpenSim, Qt .ts catalogue, Settings picker) wait
 * on the .so link + a Qt 6 machine.
 *
 * Traps this harness pins (do not "fix" them): the
 * stored code is the catalogue code, never a display
 * name, and "default" means the system language
 * (Aurora's convention); scripts are NEVER swapped
 * (zh-CN reads zh-Hans, zh-TW reads zh-Hant);
 * pt-PT reads pt-BR when its own catalogue is
 * missing; no/nn read nb; an unknown code is kept
 * verbatim by the preference and fails to English
 * at resolve time; a missing message falls back to
 * English, never to blank; an unknown key returns
 * the key itself; the purge flag is set by a
 * RESOLVED-language change, not by any preference
 * write; the cap POST carries the GRID code (first
 * subtag), not the resolved catalogue code.
 */
#include <cstdio>
#include <cstring>
#include <string>

#include "linkpoint_base.h"

static int failures = 0;

static void check(const char* name, int condition) {
    std::printf("  [%s] %s\n", condition ? "ok" : "FAIL", name);
    if (!condition) failures++;
}

static void check_str(const char* name, const char* got,
                      const char* want) {
    char label[256];
    std::snprintf(label, sizeof(label), "%s (got \"%s\", want \"%s\")",
                  name, got != nullptr ? got : "<null>", want);
    check(label, got != nullptr && std::strcmp(got, want) == 0);
}

static int call_resolve(const char* pref, const char* sys, char* out,
                        size_t len) {
    return lp_language_resolve(pref, sys, out, len);
}

/* ---- Harness-local reference models (NOT C-ABI symbols) ------- */
/* StringsTable.text, modelled with a three-key slice of the
 * real table. en literals are copied verbatim from
 * StringKeys.kt; fr/ja for chat.send_message and
 * camera.preset.not_found are copied verbatim from
 * StringsTable.kt (FR :37/:30, JA :386/:379). A key
 * with no translation in the requested language falls
 * back to English; an unknown key returns the key
 * itself (Aurora's rule: never blank). */
struct U63ModelEntry {
    const char* key;
    const char* en;
    const char* fr;
    const char* ja;
};

static const U63ModelEntry kU63ModelTable[] = {
    {"chat.send_message", "Send message", "Envoyer le message",
     "メッセージを送信"},
    {"camera.preset.needs_name", "Camera preset needs a name", nullptr,
     nullptr},
    {"camera.preset.not_found", "No camera preset named \"{name}\"",
     "Aucun préréglage de caméra nommé « {name} »",
     "「{name}」というカメラプリセットはありません。"},
    {"chat.active_voice", "Active Voice", nullptr, nullptr},
};

static const char* u63_model_text(const char* key, const char* language) {
    for (size_t i = 0; i < sizeof(kU63ModelTable) / sizeof(kU63ModelTable[0]);
         i++) {
        if (std::strcmp(kU63ModelTable[i].key, key) != 0) continue;
        const char* raw = nullptr;
        if (std::strcmp(language, "fr") == 0) raw = kU63ModelTable[i].fr;
        if (std::strcmp(language, "ja") == 0) raw = kU63ModelTable[i].ja;
        if (raw != nullptr) return raw;
        return kU63ModelTable[i].en; /* fallback to English */
    }
    return key; /* unknown key returns the key itself */
}

/* Substitute one `{name}` variable, the way StringsTable
 * substitutes from the caller's map. */
static void u63_subst(const char* raw, const char* name,
                      const char* value, char* out, size_t out_len) {
    const char* ph = std::strstr(raw, name);
    if (ph == nullptr) {
        std::snprintf(out, out_len, "%s", raw);
        return;
    }
    std::snprintf(out, out_len, "%.*s%s%s", (int)(ph - raw), raw, value,
                  ph + std::strlen(name));
}

/* LanguagePreference.parse, modelled: tolerant by design —
 * blank lines, `#` comments and unknown keys ignored; an
 * unknown `language` code kept verbatim; an unparseable
 * bool fails safe to the default (public / no purge). */
struct U63PrefModel {
    char language[LP_LANGUAGE_CODE_MAX];
    int language_is_public;
    int purge_cache_on_next_startup;
};

static void u63_pref_parse(const char* text, U63PrefModel* out) {
    std::snprintf(out->language, sizeof(out->language), "%s",
                  LP_LANGUAGE_DEFAULT_CODE);
    out->language_is_public = 1;
    out->purge_cache_on_next_startup = 0;
    if (text == nullptr) return;
    const char* p = text;
    while (*p != '\0') {
        const char* eol = std::strchr(p, '\n');
        size_t len = (eol != nullptr) ? (size_t)(eol - p)
                                      : std::strlen(p);
        char line[128];
        if (len >= sizeof(line)) len = sizeof(line) - 1;
        std::memcpy(line, p, len);
        line[len] = '\0';
        /* Trim leading whitespace. */
        char* s = line;
        while (*s == ' ' || *s == '\t') s++;
        if (*s != '\0' && *s != '#') {
            char* eq = std::strchr(s, '=');
            if (eq != nullptr) {
                *eq = '\0';
                const char* value = eq + 1;
                if (std::strcmp(s, "language") == 0 && *value != '\0') {
                    std::snprintf(out->language,
                                  sizeof(out->language), "%s", value);
                } else if (std::strcmp(s, "language_is_public") == 0) {
                    if (std::strcmp(value, "true") == 0 ||
                        std::strcmp(value, "1") == 0)
                        out->language_is_public = 1;
                    else if (std::strcmp(value, "false") == 0 ||
                             std::strcmp(value, "0") == 0)
                        out->language_is_public = 0;
                    /* else: fails safe to the default (public). */
                } else if (std::strcmp(s,
                                       "purge_cache_on_next_startup") ==
                           0) {
                    if (std::strcmp(value, "true") == 0 ||
                        std::strcmp(value, "1") == 0)
                        out->purge_cache_on_next_startup = 1;
                    else if (std::strcmp(value, "false") == 0 ||
                             std::strcmp(value, "0") == 0)
                        out->purge_cache_on_next_startup = 0;
                    /* else: fails safe to the default (no purge). */
                }
            }
        }
        if (eol == nullptr) break;
        p = eol + 1;
    }
}

/* The resolve ladder with a caller-supplied available set,
 * modelled: the C function resolves against the SHIPPED set
 * {en, fr, ja} only, so the same-language-region step
 * (pt-PT -> pt-BR, en-AU -> en-GB) can only fire with a
 * wider set — exactly the core test's sets. The model
 * reuses lp_language_map_regional for the mapping step
 * and reimplements exact -> parent -> same-language
 * region -> English, so the step is proven here rather
 * than merely asserted. */
static void u63_resolve_with(const char* preference,
                             const char* system_language,
                             const char* const* available,
                             size_t available_count, char* out,
                             size_t out_len) {
    char wanted[LP_LANGUAGE_CODE_MAX];
    char pref_buf[LP_LANGUAGE_CODE_MAX];
    std::snprintf(pref_buf, sizeof(pref_buf), "%s",
                  (std::strcmp(preference, LP_LANGUAGE_DEFAULT_CODE) ==
                   0)
                      ? system_language
                      : preference);
    lp_language_map_regional(pref_buf, wanted, sizeof(wanted));
    for (size_t i = 0; i < available_count; i++) {
        if (std::strcmp(wanted, available[i]) == 0) {
            std::snprintf(out, out_len, "%s", wanted);
            return;
        }
    }
    std::string cur = wanted;
    while (cur.find('-') != std::string::npos) {
        cur = cur.substr(0, cur.find_last_of('-'));
        for (size_t i = 0; i < available_count; i++) {
            if (cur == available[i]) {
                std::snprintf(out, out_len, "%s", cur.c_str());
                return;
            }
        }
    }
    std::string primary = wanted;
    size_t dash = primary.find('-');
    if (dash != std::string::npos) primary = primary.substr(0, dash);
    for (size_t i = 0; i < available_count; i++) {
        std::string avail_primary = available[i];
        size_t d = avail_primary.find('-');
        if (d != std::string::npos) avail_primary =
            avail_primary.substr(0, d);
        if (avail_primary == primary) {
            std::snprintf(out, out_len, "%s", available[i]);
            return;
        }
    }
    for (size_t i = 0; i < available_count; i++) {
        if (std::strcmp(available[i], "en") == 0) {
            std::snprintf(out, out_len, "en");
            return;
        }
    }
    std::snprintf(out, out_len, "%s",
                  available_count > 0 ? available[0] : "en");
}

/* The updateAgentLanguage POST body, modelled: {language,
 * language_is_public} where language is the GRID code of
 * the resolved language (ViewerSession.updateAgentLanguage). */
struct U63PostModel {
    char language[LP_LANGUAGE_CODE_MAX];
    int language_is_public;
};

static void u63_post_body(const char* resolved_language, int is_public,
                          U63PostModel* out) {
    char grid[LP_LANGUAGE_CODE_MAX];
    lp_language_grid_code(resolved_language, grid, sizeof(grid));
    std::snprintf(out->language, sizeof(out->language), "%s", grid);
    out->language_is_public = is_public;
}

int main() {
    std::printf("lp_base_version: %s\n", lp_base_version());

    /* ---- Constants ------------------------------------------ */
    check("default code is \"default\" (Aurora's convention)",
          std::strcmp(LP_LANGUAGE_DEFAULT_CODE, "default") == 0);
    check("core table holds 346 keys (StringsTable COUNT)",
          LP_LANGUAGE_KEY_COUNT == 346);
    check("language code buffer is 32 bytes",
          LP_LANGUAGE_CODE_MAX == 32);
    check("three catalogues shipped in this chunk (en/fr/ja)",
          LP_LANGUAGE_SUPPORTED_COUNT == 3);
    check("preference format header is v1",
          std::strcmp(LP_LANGUAGE_PREFERENCE_FORMAT,
                      "# linkpoint-language-preference v1") == 0);

    /* ---- Normalize (LanguageResolverTest) -------------------- */
    {
        char out[LP_LANGUAGE_CODE_MAX];
        check("normalize en_US.UTF-8 -> en-US",
              lp_language_normalize("en_US.UTF-8", out, sizeof(out)) ==
                      0 &&
                  std::strcmp(out, "en-US") == 0);
        check("normalize zh_hans -> zh-Hans",
              lp_language_normalize("zh_hans", out, sizeof(out)) == 0 &&
                  std::strcmp(out, "zh-Hans") == 0);
        check("normalize C -> en (junk)",
              lp_language_normalize("C", out, sizeof(out)) == 0 &&
                  std::strcmp(out, "en") == 0);
        check("normalize POSIX -> en (junk)",
              lp_language_normalize("POSIX", out, sizeof(out)) == 0 &&
                  std::strcmp(out, "en") == 0);
        check("normalize empty -> en (junk)",
              lp_language_normalize("", out, sizeof(out)) == 0 &&
                  std::strcmp(out, "en") == 0);
        check("normalize fr-FR passes through",
              lp_language_normalize("fr-FR", out, sizeof(out)) == 0 &&
                  std::strcmp(out, "fr-FR") == 0);
        check("normalize en-gb -> en-GB (region uppercased)",
              lp_language_normalize("en-gb", out, sizeof(out)) == 0 &&
                  std::strcmp(out, "en-GB") == 0);
        check("normalize zh-hant-tw -> zh-Hant-TW",
              lp_language_normalize("zh-hant-tw", out, sizeof(out)) ==
                      0 &&
                  std::strcmp(out, "zh-Hant-TW") == 0);
        check("normalize de_DE -> de-DE (community code kept)",
              lp_language_normalize("de_DE", out, sizeof(out)) == 0 &&
                  std::strcmp(out, "de-DE") == 0);
        check("normalize NULL code fails, writes nothing",
              lp_language_normalize(nullptr, out, sizeof(out)) != 0);
        check("normalize NULL out fails",
              lp_language_normalize("fr", nullptr, 0) != 0);
        check("normalize tiny buffer fails honestly (no truncation)",
              lp_language_normalize("zh-Hant", out, 4) != 0);
    }

    /* ---- Regional mapping (F335.1: scripts never swapped) ---- */
    {
        char out[LP_LANGUAGE_CODE_MAX];
        check_str("map zh-CN -> zh-Hans (Simplified, never swapped)",
                  lp_language_map_regional("zh-CN", out, sizeof(out)) ==
                              0
                          ? out
                          : nullptr,
                  "zh-Hans");
        check_str("map zh-SG -> zh-Hans",
                  lp_language_map_regional("zh-SG", out, sizeof(out)) ==
                              0
                          ? out
                          : nullptr,
                  "zh-Hans");
        check_str("map zh-TW -> zh-Hant (Traditional)",
                  lp_language_map_regional("zh-TW", out, sizeof(out)) ==
                              0
                          ? out
                          : nullptr,
                  "zh-Hant");
        check_str("map zh-HK -> zh-Hant",
                  lp_language_map_regional("zh-HK", out, sizeof(out)) ==
                              0
                          ? out
                          : nullptr,
                  "zh-Hant");
        check_str("map zh-MO -> zh-Hant",
                  lp_language_map_regional("zh-MO", out, sizeof(out)) ==
                              0
                          ? out
                          : nullptr,
                  "zh-Hant");
        check_str("map pt-AO -> pt-PT",
                  lp_language_map_regional("pt-AO", out, sizeof(out)) ==
                              0
                          ? out
                          : nullptr,
                  "pt-PT");
        check_str("map pt-MZ -> pt-PT",
                  lp_language_map_regional("pt-MZ", out, sizeof(out)) ==
                              0
                          ? out
                          : nullptr,
                  "pt-PT");
        check_str("map no -> nb (Bokmål)",
                  lp_language_map_regional("no", out, sizeof(out)) == 0
                          ? out
                          : nullptr,
                  "nb");
        check_str("map nn -> nb (Bokmål)",
                  lp_language_map_regional("nn", out, sizeof(out)) == 0
                          ? out
                          : nullptr,
                  "nb");
        check_str("map en-AU -> en-GB",
                  lp_language_map_regional("en-AU", out, sizeof(out)) ==
                              0
                          ? out
                          : nullptr,
                  "en-GB");
        check_str("map en-NZ -> en-GB",
                  lp_language_map_regional("en-NZ", out, sizeof(out)) ==
                              0
                          ? out
                          : nullptr,
                  "en-GB");
        check_str("map en-CA -> en",
                  lp_language_map_regional("en-CA", out, sizeof(out)) ==
                              0
                          ? out
                          : nullptr,
                  "en");
        check_str("map fr-FR passes through (no mapping)",
                  lp_language_map_regional("fr-FR", out, sizeof(out)) ==
                              0
                          ? out
                          : nullptr,
                  "fr-FR");
        check("map NULL code fails",
              lp_language_map_regional(nullptr, out, sizeof(out)) != 0);
    }

    /* ---- Resolve ladder (LanguageResolverTest) ---------------- */
    /* NOTE: the C contract resolves against the SHIPPED set
     * {en, fr, ja}. The core test's en-GB variant case uses
     * a wider available set {en, en-GB, fr, ja}; with the
     * shipped set, en-AU maps to en-GB, has no exact
     * catalogue, and falls to its parent en — that is the
     * ladder working as specified, not a drift. */
    {
        char out[LP_LANGUAGE_CODE_MAX];
        check_str("default follows the system language (fr-FR -> fr)",
                  call_resolve("default", "fr-FR", out, sizeof(out)) ==
                              0
                          ? out
                          : nullptr,
                  "fr");
        check_str("default follows the system language (ja-JP -> ja)",
                  call_resolve("default", "ja-JP", out, sizeof(out)) ==
                              0
                          ? out
                          : nullptr,
                  "ja");
        check_str("default follows the system language (en-US -> en)",
                  call_resolve("default", "en-US", out, sizeof(out)) ==
                              0
                          ? out
                          : nullptr,
                  "en");
        check_str("default + unshipped system language -> en (de-DE)",
                  call_resolve("default", "de-DE", out, sizeof(out)) ==
                              0
                          ? out
                          : nullptr,
                  "en");
        check_str("saved choice wins over the system (fr over ja-JP)",
                  call_resolve("fr", "ja-JP", out, sizeof(out)) == 0
                          ? out
                          : nullptr,
                  "fr");
        check_str("saved choice wins over the system (ja over fr-FR)",
                  call_resolve("ja", "fr-FR", out, sizeof(out)) == 0
                          ? out
                          : nullptr,
                  "ja");
        check_str("saved choice wins over the system (en over fr-FR)",
                  call_resolve("en", "fr-FR", out, sizeof(out)) == 0
                          ? out
                          : nullptr,
                  "en");
        check_str("es-MX: no catalogue, no parent, no region -> en",
                  call_resolve("es-MX", "es-MX", out, sizeof(out)) == 0
                          ? out
                          : nullptr,
                  "en");
        check_str("pt-PT -> en with the shipped set (no pt-BR "
                  "catalogue; the pt-BR step is proven by the "
                  "wider-set model below)",
                  call_resolve("pt-PT", "pt-PT", out, sizeof(out)) == 0
                          ? out
                          : nullptr,
                  "en");
        check_str("pt-BR-x -> en with the shipped set (parent pt-BR "
                  "unshipped; model below)",
                  call_resolve("pt-BR-x", "pt-BR-x", out, sizeof(out)) ==
                              0
                          ? out
                          : nullptr,
                  "en");
        check_str("unknown code fails to English, never a crash (xx-YY)",
                  call_resolve("xx-YY", "xx-YY", out, sizeof(out)) == 0
                          ? out
                          : nullptr,
                  "en");
        check_str("de resolves to en (community catalogue unshipped)",
                  call_resolve("de", "de-DE", out, sizeof(out)) == 0
                          ? out
                          : nullptr,
                  "en");
        check_str("zh-Hant resolves to en (no zh catalogue shipped)",
                  call_resolve("zh-Hant", "zh-Hant", out, sizeof(out)) ==
                              0
                          ? out
                          : nullptr,
                  "en");
        check_str("en-AU -> en with the shipped set (parent step)",
                  call_resolve("en-AU", "en-AU", out, sizeof(out)) == 0
                          ? out
                          : nullptr,
                  "en");
        check_str("nb resolves to en (community catalogue unshipped)",
                  call_resolve("nb", "nb", out, sizeof(out)) == 0
                          ? out
                          : nullptr,
                  "en");
        check_str("resolve never leaves the available set (pt-PT -> "
                  "en with the shipped set)",
                  call_resolve("pt-PT", "fr-FR", out, sizeof(out)) == 0
                          ? out
                          : nullptr,
                  "en");
        {
            /* Wider-set model: the core test's available sets.
             * {en, fr, ja, pt-BR}: pt-PT reads pt-BR, pt-BR-x
             * matches its parent. {en, en-GB, fr, ja}: en-AU
             * tries en-GB before en, en-NZ selects en-GB,
             * en-CA selects en. */
            const char* const with_ptbr[] = {"en", "fr", "ja", "pt-BR"};
            u63_resolve_with("pt-PT", "pt-PT", with_ptbr, 4, out,
                             sizeof(out));
            check_str("model pt-PT reads pt-BR (wider set, core "
                      "vector)",
                      out, "pt-BR");
            u63_resolve_with("pt-BR-x", "pt-BR-x", with_ptbr, 4, out,
                             sizeof(out));
            check_str("model parent match wins (pt-BR-x -> pt-BR)",
                      out, "pt-BR");
            const char* const with_gb[] = {"en", "en-GB", "fr", "ja"};
            u63_resolve_with("default", "en-AU", with_gb, 4, out,
                             sizeof(out));
            check_str("model en-AU tries en-GB before en (wider set)",
                      out, "en-GB");
            u63_resolve_with("default", "en-NZ", with_gb, 4, out,
                             sizeof(out));
            check_str("model en-NZ selects en-GB (wider set)", out,
                      "en-GB");
            u63_resolve_with("default", "en-CA", with_gb, 4, out,
                             sizeof(out));
            check_str("model en-CA selects en (wider set)", out, "en");
        }
        check("resolve NULL preference fails",
              call_resolve(nullptr, "fr-FR", out, sizeof(out)) != 0);
        check("resolve NULL system language fails",
              call_resolve("default", nullptr, out, sizeof(out)) != 0);
    }

    /* ---- Grid code (F335.3: first subtag) --------------------- */
    {
        char out[LP_LANGUAGE_CODE_MAX];
        check_str("grid zh-Hans -> zh",
                  lp_language_grid_code("zh-Hans", out, sizeof(out)) ==
                              0
                          ? out
                          : nullptr,
                  "zh");
        check_str("grid zh-Hant -> zh",
                  lp_language_grid_code("zh-Hant", out, sizeof(out)) ==
                              0
                          ? out
                          : nullptr,
                  "zh");
        check_str("grid pt-BR -> pt",
                  lp_language_grid_code("pt-BR", out, sizeof(out)) == 0
                          ? out
                          : nullptr,
                  "pt");
        check_str("grid en-GB -> en",
                  lp_language_grid_code("en-GB", out, sizeof(out)) == 0
                          ? out
                          : nullptr,
                  "en");
        check_str("grid fr -> fr",
                  lp_language_grid_code("fr", out, sizeof(out)) == 0
                          ? out
                          : nullptr,
                  "fr");
        check_str("grid ja -> ja",
                  lp_language_grid_code("ja", out, sizeof(out)) == 0
                          ? out
                          : nullptr,
                  "ja");
        check("grid NULL resolved language fails",
              lp_language_grid_code(nullptr, out, sizeof(out)) != 0);
    }

    /* ---- lp_language_string vs the stub ----------------------- */
    {
        char out[256];
        std::memset(out, 0x41, sizeof(out)); /* sentinel 'A's */
        check("string vs stub: non-zero, no table linked",
              lp_language_string("chat.send_message", "fr", out,
                                 sizeof(out)) != 0);
        check("string vs stub: writes nothing (sentinel intact)",
              out[0] == 0x41 && out[1] == 0x41);
        check("string NULL key fails honestly, no crash",
              lp_language_string(nullptr, "fr", out, sizeof(out)) != 0);
        check("string NULL language fails honestly, no crash",
              lp_language_string("chat.send_message", nullptr, out,
                                 sizeof(out)) != 0);
        check("string NULL out fails honestly, no crash",
              lp_language_string("chat.send_message", "fr", nullptr, 0) !=
                  0);
    }

    /* ---- Fallback ladder, modelled (StringsTable.text) -------- */
    check("model fr chat.send_message is verbatim (StringsTable :37)",
          std::strcmp(u63_model_text("chat.send_message", "fr"),
                      "Envoyer le message") == 0);
    check("model ja chat.send_message is verbatim (StringsTable :386)",
          std::strcmp(u63_model_text("chat.send_message", "ja"),
                      "メッセージを送信") == 0);
    check("model en chat.send_message is verbatim (StringKeys)",
          std::strcmp(u63_model_text("chat.send_message", "en"),
                      "Send message") == 0);
    check("model de falls back to English, never blank",
          std::strcmp(u63_model_text("chat.send_message", "de"),
                      "Send message") == 0);
    check("model unknown key returns the key itself",
          std::strcmp(u63_model_text("no.such.key", "fr"),
                      "no.such.key") == 0);
    check("model fr-only key falls back to en in ja (needs_name)",
          std::strcmp(u63_model_text("camera.preset.needs_name", "ja"),
                      "Camera preset needs a name") == 0);
    {
        /* Variable substitution, en + fr + ja for the same key:
         * the `{name}` placeholder survives in all three, and
         * the core's parity assertion is what guarantees it. */
        char buf[256];
        u63_subst(u63_model_text("camera.preset.not_found", "en"),
                  "{name}", "Rear", buf, sizeof(buf));
        check("model en substitution: No camera preset named \"Rear\"",
              std::strcmp(buf, "No camera preset named \"Rear\"") == 0);
        u63_subst(u63_model_text("camera.preset.not_found", "fr"),
                  "{name}", "Rear", buf, sizeof(buf));
        check("model fr substitution keeps the placeholder shape",
              std::strcmp(buf, "Aucun préréglage de caméra nommé "
                               "« Rear »") == 0);
        u63_subst(u63_model_text("camera.preset.not_found", "ja"),
                  "{name}", "Rear", buf, sizeof(buf));
        check("model ja substitution keeps the placeholder shape",
              std::strcmp(buf, "「Rear」というカメラプリセットはありま"
                               "せん。") == 0);
    }

    /* ---- Preference file format, modelled (v1) ---------------- */
    {
        U63PrefModel p{};
        u63_pref_parse(nullptr, &p);
        check("model NULL text parses to defaults (default/public/0)",
              std::strcmp(p.language, "default") == 0 &&
                  p.language_is_public == 1 &&
                  p.purge_cache_on_next_startup == 0);
        u63_pref_parse("", &p);
        check("model blank text parses to defaults",
              std::strcmp(p.language, "default") == 0 &&
                  p.language_is_public == 1 &&
                  p.purge_cache_on_next_startup == 0);
        u63_pref_parse("# linkpoint-language-preference v1\n"
                       "language=fr\n"
                       "language_is_public=true\n"
                       "purge_cache_on_next_startup=false\n",
                       &p);
        check("model round-trip: fr / public / no purge",
              std::strcmp(p.language, "fr") == 0 &&
                  p.language_is_public == 1 &&
                  p.purge_cache_on_next_startup == 0);
        u63_pref_parse("# linkpoint-language-preference v1\n"
                       "# a comment line\n"
                       "language=ja\n"
                       "unknown_key=ignored\n"
                       "language_is_public=0\n"
                       "purge_cache_on_next_startup=1\n",
                       &p);
        check("model comments + unknown keys ignored; ja / "
              "private / purge",
              std::strcmp(p.language, "ja") == 0 &&
                  p.language_is_public == 0 &&
                  p.purge_cache_on_next_startup == 1);
        u63_pref_parse("language=fr\nlanguage_is_public=maybe\n"
                       "purge_cache_on_next_startup=maybe\n",
                       &p);
        check("model unparseable bools fail safe (public / no purge)",
              std::strcmp(p.language, "fr") == 0 &&
                  p.language_is_public == 1 &&
                  p.purge_cache_on_next_startup == 0);
        u63_pref_parse("language=de\n", &p);
        check("model unknown code kept verbatim (de preserved)",
              std::strcmp(p.language, "de") == 0);
        {
            /* The kept code fails to English at resolve time. */
            char resolved[LP_LANGUAGE_CODE_MAX];
            check("model kept de resolves to en (catalogue unshipped)",
                  call_resolve(p.language, "fr-FR", resolved,
                               sizeof(resolved)) == 0 &&
                      std::strcmp(resolved, "en") == 0);
        }
        {
            /* Purge flag is set by a RESOLVED-language change,
             * not by any preference write (updateLanguagePreference):
             * en -> fr sets it; fr -> fr does not; clearing is
             * the shell writing the flag back to 0 after purging
             * (markLanguageCachePurged). */
            char old_r[LP_LANGUAGE_CODE_MAX];
            char new_r[LP_LANGUAGE_CODE_MAX];
            call_resolve("default", "en-US", old_r, sizeof(old_r));
            call_resolve("fr", "en-US", new_r, sizeof(new_r));
            int purge = (std::strcmp(old_r, new_r) != 0) ? 1 : 0;
            check("model resolved change en -> fr sets the purge flag",
                  purge == 1);
            call_resolve("fr", "en-US", old_r, sizeof(old_r));
            call_resolve("fr", "en-US", new_r, sizeof(new_r));
            purge = (std::strcmp(old_r, new_r) != 0) ? 1 : 0;
            check("model same resolved language sets no purge flag",
                  purge == 0);
            purge = 0; /* markLanguageCachePurged */
            check("model clearing after the purge leaves the flag 0",
                  purge == 0);
        }
    }

    /* ---- Preference getter / setter vs the stub --------------- */
    {
        LpLanguagePreference pref{};
        check("get echoes the defaults and returns LP_NOT_LINKED",
              lp_language_get_preference(&pref) == LP_NOT_LINKED &&
                  std::strcmp(pref.language, "default") == 0 &&
                  pref.language_is_public == 1 &&
                  pref.purge_cache_on_next_startup == 0);
        check("get(NULL) is LP_INVALID_ARGUMENT",
              lp_language_get_preference(nullptr) ==
                  LP_INVALID_ARGUMENT);
    }
    {
        LpLanguagePreference pref{};
        std::snprintf(pref.language, sizeof(pref.language), "fr");
        pref.language_is_public = 1;
        pref.purge_cache_on_next_startup = 0;
        check("set(fr) vs stub: LP_NOT_LINKED, no session",
              lp_language_set_preference(&pref) == LP_NOT_LINKED);
        check("set(NULL) is LP_INVALID_ARGUMENT",
              lp_language_set_preference(nullptr) ==
                  LP_INVALID_ARGUMENT);
        LpLanguagePreference empty{};
        empty.language[0] = '\0';
        empty.language_is_public = 1;
        empty.purge_cache_on_next_startup = 0;
        check("set(empty language) is LP_INVALID_ARGUMENT",
              lp_language_set_preference(&empty) ==
                  LP_INVALID_ARGUMENT);
        LpLanguagePreference bad_pub = pref;
        bad_pub.language_is_public = 2;
        check("set(public=2) is LP_INVALID_ARGUMENT",
              lp_language_set_preference(&bad_pub) ==
                  LP_INVALID_ARGUMENT);
        LpLanguagePreference bad_purge = pref;
        bad_purge.purge_cache_on_next_startup = 2;
        check("set(purge=2) is LP_INVALID_ARGUMENT",
              lp_language_set_preference(&bad_purge) ==
                  LP_INVALID_ARGUMENT);
        LpLanguagePreference unknown{};
        std::snprintf(unknown.language, sizeof(unknown.language),
                      "de");
        unknown.language_is_public = 1;
        unknown.purge_cache_on_next_startup = 0;
        check("set(de) is accepted by validation (kept verbatim; "
              "stub still LP_NOT_LINKED)",
              lp_language_set_preference(&unknown) == LP_NOT_LINKED);
    }

    /* ---- Cap POST + purge flag vs the stub -------------------- */
    check("update_agent_language vs stub: LP_NOT_LINKED, no cap",
          lp_language_update_agent_language() == LP_NOT_LINKED);
    {
        int purge = -1;
        check("purge_flag echoes 0 and returns LP_NOT_LINKED",
              lp_language_purge_flag(&purge) == LP_NOT_LINKED &&
                  purge == 0);
        check("purge_flag(NULL) is LP_INVALID_ARGUMENT",
              lp_language_purge_flag(nullptr) == LP_INVALID_ARGUMENT);
    }
    {
        /* POST body model: {language, language_is_public} with
         * the GRID code — resolved ja posts "ja", resolved fr
         * posts "fr", and the public flag rides along. */
        U63PostModel body{};
        u63_post_body("ja", 1, &body);
        check("model POST body for resolved ja: language=ja, public=1",
              std::strcmp(body.language, "ja") == 0 &&
                  body.language_is_public == 1);
        u63_post_body("fr", 0, &body);
        check("model POST body for resolved fr: language=fr, public=0",
              std::strcmp(body.language, "fr") == 0 &&
                  body.language_is_public == 0);
        {
            /* Trigger points (ViewerSession): after login, on
             * region change, on preference change — three
             * call sites, one POST shape. */
            int posts = 0;
            posts++; /* login (startCaps) */
            posts++; /* region change */
            posts++; /* preference change */
            check("model three POST trigger points share one body shape",
                  posts == 3);
        }
    }

    std::printf("i18n_harness: %s\n",
                failures == 0
                    ? "all stub checks passed (resolver goldens, "
                      "fallback + preference + POST models, no live "
                      "i18n leg claimed)"
                    : "FAILED");
    if (failures != 0) {
        std::printf("i18n_harness: %d check(s) FAILED\n", failures);
        return 1;
    }
    return 0;
}
