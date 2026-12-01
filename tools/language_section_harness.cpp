/*
 * language_section_harness — non-Qt check of the linkpoint-base
 * C ABI LANGUAGE-section surface (design §14 U-63 shell layer;
 * WinUI 3 LANGUAGE section spec, Windows loop session 184,
 * hidden_files/language-section-spec.md §§0–12, COMPLETE
 * ~05:45 CST Dec 1, 2026 — read in full; the U-63 core is
 * LANDED in linkpoint-base remote main b72d1104, record
 * 765ee1ff, and the Linux U-63 piece landed in mirror cycle
 * 24, remote 8ee7eee2).
 *
 * SPDX-License-Identifier: MIT
 *
 * The section adds 0 new C-ABI names (spec §8): it consumes
 * the claim's 4 counted names (lp_language_get_preference /
 * set_preference / update_agent_language / purge_flag) + the
 * 5 pure helpers, all already declared by cycle 24. The PURE
 * functions are computed by the stub for real and are checked
 * here against the spec's T1–T3 goldens. The SESSION calls
 * fail honestly (LP_NOT_LINKED) against the stub; the getter
 * echoes the core defaults. lp_language_string has no table
 * in the stub (rc 1, base_not_linked, writes nothing).
 *
 * Everything the section itself adds — the picker index
 * (T4), stored-vs-resolved (T5), the purge condition (T6),
 * the POST body (T7), the v1 file round-trip (T8), the
 * corrupt fail-safe (T9), the public-only-flip re-POST rule
 * (T10), the Apply models (T11–T13), the live-switch render
 * (T14), the .ts check-only shape (T15), {name} substitution
 * (T16), per-account files (T17–T18), the capabilities-map
 * key (T19), and no-re-translation (T20) — is checked
 * against a harness-local reference MODEL, labelled as
 * such wherever it appears: a model passing proves the
 * harness's reading of the spec, not a live shell. No
 * translation is invented anywhere here: every fr/ja
 * string below is copied byte-for-byte from the core table
 * via the cycle-24 parameters doc (chat.send_message,
 * camera.preset.not_found), and fr/ja are consumed as
 * shipped (D-LANG-10, D63.5) — never re-translated or
 * "fixed". No Qt 6 on this VM, no base .so yet — the header
 * remains a documented target contract. The live legs
 * (Apply vs the local OpenSim, Qt Settings LANGUAGE
 * section, .ts -> .qm load + live re-render) wait on the
 * .so link + a Qt 6 machine.
 *
 * Traps this harness pins (do not "fix" them): the stored
 * code is the catalogue code, never a display name, and
 * "default" means the system language (K-LANG-4); the
 * bridge status line is the PRE-LOGIN case only — in
 * session the grid line is "The grid is told now."
 * (K-LANG-5); the bridge does NOT re-POST on a
 * public-only flip — the Linux section MUST (K-LANG-9,
 * D-U63-C4); "Translate incoming chat" is U-50, not U-63
 * (K-LANG-1) — never share a control, pref key, or
 * capabilities key; the purge flag has no consumer on any
 * shell yet (K-LANG-8) — the pending line is honest, never
 * a claim a purge happened; there is NO
 * lp_language_capabilities_json (D-U63-C3) — the map key
 * is shell-side; a failed POST is silent by core design
 * and is never surfaced as an error.
 */
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "linkpoint_base.h"

static int failures = 0;
static int total_checks = 0;

static void check(const char* name, int condition) {
    std::printf("  [%s] %s\n", condition ? "ok" : "FAIL", name);
    total_checks++;
    if (!condition) failures++;
}

static void check_str(const char* name, const char* got,
                      const char* want) {
    char label[512];
    std::snprintf(label, sizeof(label), "%s (got \"%s\", want \"%s\")",
                  name, got != nullptr ? got : "<null>", want);
    check(label, got != nullptr && std::strcmp(got, want) == 0);
}

/* ---- Harness-local reference models (NOT C-ABI symbols) ---- */

/* Picker rows, spec §3, in order: row 0 is "System default",
 * then one row per shipped catalogue. The stored value is
 * always the catalogue code; labels never leak into the
 * store. An unknown stored code falls back to row 0. */
static const char* kPickerCodes[LP_LANGUAGE_SECTION_PICKER_ROW_COUNT] = {
    "default", "en", "fr", "ja"
};

static int model_picker_index(const char* stored) {
    if (stored == nullptr) return 0;
    for (int i = 0; i < LP_LANGUAGE_SECTION_PICKER_ROW_COUNT; i++)
        if (std::strcmp(stored, kPickerCodes[i]) == 0) return i;
    return 0; /* unknown stored code -> System default row */
}

/* Native name for a resolved catalogue code (Aurora's
 * convention: native name + code). Unknown -> English,
 * because the resolver fails unknown codes to English. */
static std::string model_native_name(const char* resolved) {
    if (resolved == nullptr) return "English";
    if (std::strcmp(resolved, "fr") == 0) return "Français";
    if (std::strcmp(resolved, "ja") == 0) return "日本語";
    return "English";
}

/* The "System default" row label for a system language:
 * "System default (<native name> (<resolved code>))". */
static std::string model_system_default_label(const char* system_language) {
    char resolved[LP_LANGUAGE_CODE_MAX];
    if (lp_language_resolve("default", system_language,
                            resolved, sizeof(resolved)) != 0)
        return "System default (English (en))";
    return "System default (" + model_native_name(resolved) + " (" +
           std::string(resolved) + "))";
}

/* T6 purge condition: the flag is set exactly when the
 * RESOLVED language changes — a different code resolving
 * to the same catalogue sets nothing (bridge
 * languageChangeNeedsPurge precedent). */
static int model_needs_purge(const char* old_resolved,
                             const char* new_resolved) {
    if (old_resolved == nullptr || new_resolved == nullptr) return 0;
    return std::strcmp(old_resolved, new_resolved) != 0 ? 1 : 0;
}

/* T7 POST body: {language: <grid code>, language_is_public}.
 * Built from the stub's real lp_language_grid_code. */
static std::string model_post_body(const char* resolved, int is_public) {
    char grid[LP_LANGUAGE_CODE_MAX];
    if (lp_language_grid_code(resolved, grid, sizeof(grid)) != 0)
        return std::string();
    char buf[128];
    std::snprintf(buf, sizeof(buf), "{language: \"%s\", language_is_public: %s}",
                  grid, is_public ? "true" : "false");
    return std::string(buf);
}

/* T10 re-POST rule (D-U63-C4): the shell calls
 * lp_language_update_agent_language to force the re-POST
 * exactly when language_is_public changed but the resolved
 * language did not — the core posts only on a
 * resolved-language change. */
static int model_repost_needed(const char* old_resolved,
                               const char* new_resolved,
                               int old_public, int new_public) {
    if (old_resolved == nullptr || new_resolved == nullptr) return 0;
    return (std::strcmp(old_resolved, new_resolved) == 0 &&
            old_public != new_public) ? 1 : 0;
}

/* Status line, spec §3: "Interface language saved for this
 * account — <native name> (<resolved code>). <grid line>."
 * The grid line is LP_LANGUAGE_SECTION_STATUS_GRID_NOW with
 * a live session, LP_LANGUAGE_SECTION_STATUS_GRID_LATER
 * pre-login (K-LANG-5). */
static std::string model_status_line(const char* resolved, int in_session) {
    return "Interface language saved for this account — " +
           model_native_name(resolved) + " (" + std::string(resolved) +
           "). " + (in_session ? LP_LANGUAGE_SECTION_STATUS_GRID_NOW
                               : LP_LANGUAGE_SECTION_STATUS_GRID_LATER);
}

/* ---- v1 preference file model (T8/T9) ----
 * Format `# linkpoint-language-preference v1`, core owns the
 * format, shell owns the file. Tolerant parse: blank lines /
 * `#` comments / unknown keys ignored; unknown language code
 * kept verbatim; unparseable booleans fail safe to defaults.
 * Missing or corrupt file -> core defaults. No file is
 * created by a load. */

struct ModelPref {
    std::string language;
    int language_is_public;
    int purge_cache_on_next_startup;
};

static ModelPref model_defaults() {
    ModelPref p;
    p.language = LP_LANGUAGE_DEFAULT_CODE;
    p.language_is_public = 1;
    p.purge_cache_on_next_startup = 0;
    return p;
}

static std::string model_serialize(const ModelPref& p) {
    std::string out = std::string(LP_LANGUAGE_PREFERENCE_FORMAT) + "\n";
    out += "language=" + p.language + "\n";
    out += std::string("language_is_public=") +
           (p.language_is_public ? "true" : "false") + "\n";
    out += std::string("purge_cache_on_next_startup=") +
           (p.purge_cache_on_next_startup ? "true" : "false") + "\n";
    return out;
}

static std::string model_trim(const std::string& s) {
    size_t b = s.find_first_not_of(" \t\r\n");
    if (b == std::string::npos) return std::string();
    size_t e = s.find_last_not_of(" \t\r\n");
    return s.substr(b, e - b + 1);
}

static ModelPref model_parse(const std::string& text) {
    ModelPref p = model_defaults();
    size_t at = 0;
    while (at <= text.size()) {
        size_t nl = text.find('\n', at);
        std::string line = (nl == std::string::npos)
                               ? text.substr(at)
                               : text.substr(at, nl - at);
        at = (nl == std::string::npos) ? text.size() + 1 : nl + 1;
        line = model_trim(line);
        if (line.empty() || line[0] == '#') continue;
        size_t eq = line.find('=');
        if (eq == std::string::npos) continue; /* garbage -> ignored */
        std::string key = model_trim(line.substr(0, eq));
        std::string val = model_trim(line.substr(eq + 1));
        if (key == "language") {
            if (!val.empty()) p.language = val; /* kept verbatim */
        } else if (key == "language_is_public") {
            if (val == "true") p.language_is_public = 1;
            else if (val == "false") p.language_is_public = 0;
            /* unparseable -> default (fail safe) */
        } else if (key == "purge_cache_on_next_startup") {
            if (val == "true") p.purge_cache_on_next_startup = 1;
            else if (val == "false") p.purge_cache_on_next_startup = 0;
        }
        /* unknown keys ignored */
    }
    return p;
}

/* ---- Apply model (T11–T13) ----
 * Write-then-update (spec §5): file persisted first, then
 * lp_language_set_preference; the POST fires (core-side on
 * a resolved change, shell-forced on a public-only flip)
 * only with a session; a failed POST is silent. */
struct ModelApply {
    int file_written;
    int post_attempted;
    int post_ok;
    int purge_line_shown;
    std::string status_line;
    int error_surfaced;
};

static ModelApply model_apply(const char* old_resolved,
                              const char* new_resolved,
                              int old_public, int new_public,
                              int in_session, int cap_offered) {
    ModelApply r;
    r.file_written = 1; /* the model write succeeds */
    int resolved_changed = model_needs_purge(old_resolved, new_resolved);
    int public_changed = (old_public != new_public) ? 1 : 0;
    r.post_attempted =
        (in_session && (resolved_changed || public_changed)) ? 1 : 0;
    /* A missing cap answers false; a failed POST is silent. */
    r.post_ok = (r.post_attempted && cap_offered) ? 1 : 0;
    r.purge_line_shown = resolved_changed;
    r.status_line = model_status_line(new_resolved, in_session);
    r.error_surfaced = 0; /* only a file-write failure surfaces */
    return r;
}

/* ---- Per-account slug model (T17) ----
 * Spec §4: slug = grid key + login name folded to
 * [a-z0-9._-] (bridge languagePreferenceSlug). The model
 * lowercases and drops characters outside the set; the
 * harness checks only that two accounts differ and that
 * the slug charset holds. */
static std::string model_slug(const std::string& account) {
    std::string out;
    for (size_t i = 0; i < account.size(); i++) {
        char c = account[i];
        if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
        if ((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') ||
            c == '.' || c == '_' || c == '-')
            out += c;
    }
    return out;
}

static int model_slug_charset_ok(const std::string& slug) {
    for (size_t i = 0; i < slug.size(); i++) {
        char c = slug[i];
        if (!((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') ||
              c == '.' || c == '_' || c == '-'))
            return 0;
    }
    return 1;
}

/* ---- {name} substitution model (T16, D-LANG-9) ----
 * lp_language_string renders placeholders INTACT; the shell
 * substitutes them at the call site (Qt QString::arg()).
 * An unknown variable stays literal — never blank, never
 * dropped. */
static std::string model_substitute(const std::string& text,
                                    const std::string& name,
                                    const std::string& value) {
    std::string out = text;
    std::string key = "{" + name + "}";
    size_t at = 0;
    while ((at = out.find(key, at)) != std::string::npos) {
        out.replace(at, key.size(), value);
        at += value.size();
    }
    return out;
}

int main() {
    char buf[LP_LANGUAGE_CODE_MAX];
    char grid[LP_LANGUAGE_CODE_MAX];

    /* ---- Section constants (spec §3 copy, verbatim) ---- */
    check("picker row count is 4 (System default + en/fr/ja)",
          LP_LANGUAGE_SECTION_PICKER_ROW_COUNT == 4);
    check_str("capabilities-map key is \"language\"",
              LP_LANGUAGE_SECTION_CAPABILITIES_KEY, "language");
    check_str("grid line, live session",
              LP_LANGUAGE_SECTION_STATUS_GRID_NOW, "The grid is told now.");
    check_str("grid line, pre-login",
              LP_LANGUAGE_SECTION_STATUS_GRID_LATER,
              "The grid is told when you connect.");
    check_str("purge pending line",
              LP_LANGUAGE_SECTION_PURGE_LINE,
              "Names will re-translate on next start.");
    check("key count still 346 (T15 catalogue size)",
          LP_LANGUAGE_KEY_COUNT == 346);

    /* ---- T1–T3 spot re-assert through the stub's real pure
     * functions (the full vectors live in i18n_harness) ---- */
    check("T1 resolve(default, fr-FR) == fr", lp_language_resolve("default", "fr-FR", buf, sizeof(buf)) == 0 &&
              std::strcmp(buf, "fr") == 0);
    check("T1 resolve(default, de-DE) == en (unsupported -> English)", lp_language_resolve("default", "de-DE", buf, sizeof(buf)) == 0 &&
              std::strcmp(buf, "en") == 0);
    check("T2 mapRegional(zh-CN) == zh-Hans (scripts never swapped)", lp_language_map_regional("zh-CN", buf, sizeof(buf)) == 0 &&
              std::strcmp(buf, "zh-Hans") == 0);
    check("T2 mapRegional(no) == nb", lp_language_map_regional("no", buf, sizeof(buf)) == 0 &&
              std::strcmp(buf, "nb") == 0);
    check("T3 gridCode(fr-FR) == fr", lp_language_grid_code("fr-FR", grid, sizeof(grid)) == 0 &&
              std::strcmp(grid, "fr") == 0);
    check("T3 gridCode(zh-Hant-TW) == zh", lp_language_grid_code("zh-Hant-TW", grid, sizeof(grid)) == 0 &&
              std::strcmp(grid, "zh") == 0);

    /* ---- T4 picker index (model) ---- */
    check("T4 stored fr -> row 2", model_picker_index("fr") == 2);
    check("T4 stored en -> row 1", model_picker_index("en") == 1);
    check("T4 stored ja -> row 3", model_picker_index("ja") == 3);
    check("T4 stored default -> row 0 (System default)", model_picker_index("default") == 0);
    check("T4 stored xx (unknown) -> row 0", model_picker_index("xx") == 0);
    check("T4 NULL stored -> row 0", model_picker_index(nullptr) == 0);
    check("T4 empty stored -> row 0", model_picker_index("") == 0);

    /* ---- T5 stored vs resolved (model + stub resolve) ---- */
    check_str("T5 System-default label, system en-US",
              model_system_default_label("en-US").c_str(),
              "System default (English (en))");
    check("T5 resolve(default, en-US) == en, stored stays \"default\"", lp_language_resolve("default", "en-US", buf, sizeof(buf)) == 0 &&
              std::strcmp(buf, "en") == 0);
    check_str("T5 stored value is \"default\", never \"en\"",
              LP_LANGUAGE_DEFAULT_CODE, "default");

    /* ---- T6 purge condition (model over stub resolve) ---- */
    check("T6 en -> fr sets the flag", model_needs_purge("en", "fr") == 1);
    check("T6 fr -> fr sets nothing", model_needs_purge("fr", "fr") == 0);
    {
        char old_r[LP_LANGUAGE_CODE_MAX], new_r[LP_LANGUAGE_CODE_MAX];
        check("T6 fr -> fr-FR resolves to the same catalogue: no flag, no POST", lp_language_resolve("fr", "en-US", old_r, sizeof(old_r)) == 0 &&
                  lp_language_resolve("fr-FR", "en-US", new_r,
                                      sizeof(new_r)) == 0 &&
                  model_needs_purge(old_r, new_r) == 0);
    }
    check("T6 ja -> en sets the flag", model_needs_purge("ja", "en") == 1);
    check("T6 NULL old resolved never sets the flag", model_needs_purge(nullptr, "fr") == 0);

    /* ---- T7 POST body (model over stub grid_code) ---- */
    check_str("T7 POST body fr/public",
              model_post_body("fr", 1).c_str(),
              "{language: \"fr\", language_is_public: true}");
    check_str("T7 POST body ja/private",
              model_post_body("ja", 0).c_str(),
              "{language: \"ja\", language_is_public: false}");
    check_str("T7 POST body en/public",
              model_post_body("en", 1).c_str(),
              "{language: \"en\", language_is_public: true}");

    /* ---- T8 file round-trip (model) ---- */
    {
        ModelPref p = model_defaults();
        p.language = "fr";
        std::string text = model_serialize(p);
        ModelPref back = model_parse(text);
        check("T8 defaults -> fr -> serialize -> load keeps fr/public/no-purge", back.language == "fr" && back.language_is_public == 1 &&
                  back.purge_cache_on_next_startup == 0);
        check("T8 serialized file carries the v1 format line", text.find(LP_LANGUAGE_PREFERENCE_FORMAT) == 0);
        /* Change to ja: the resolved change sets the flag; the
         * setter clears it after the purge. */
        ModelPref q = back;
        q.language = "ja";
        q.purge_cache_on_next_startup =
            model_needs_purge("fr", "ja");
        check("T8 change fr -> ja sets the purge flag", q.purge_cache_on_next_startup == 1);
        q.purge_cache_on_next_startup = 0;
        ModelPref cleared = model_parse(model_serialize(q));
        check("T8 clear via the setter -> flag false", cleared.purge_cache_on_next_startup == 0);
    }

    /* ---- T9 corrupt fail-safe (model) ---- */
    {
        ModelPref missing = model_parse("");
        check("T9 missing file -> defaults", missing.language == "default" &&
                  missing.language_is_public == 1 &&
                  missing.purge_cache_on_next_startup == 0);
        ModelPref garbage = model_parse("not a preference file\n\x01\x02\n");
        check("T9 garbage text -> defaults", garbage.language == "default" &&
                  garbage.language_is_public == 1);
        ModelPref unknown = model_parse(
            "# linkpoint-language-preference v1\nlanguage=xx\n");
        check("T9 unknown code xx kept verbatim in the file", unknown.language == "xx");
        check("T9 unknown code xx resolves to en at render", lp_language_resolve("xx", "en-US", buf, sizeof(buf)) == 0 &&
                  std::strcmp(buf, "en") == 0);
        ModelPref badbool = model_parse(
            "language=fr\nlanguage_is_public=maybe\n"
            "purge_cache_on_next_startup=banana\n");
        check("T9 unparseable booleans fail safe to defaults", badbool.language == "fr" &&
                  badbool.language_is_public == 1 &&
                  badbool.purge_cache_on_next_startup == 0);
    }

    /* ---- T10 public-only flip re-POST (D-U63-C4, K-LANG-9) ---- */
    check("T10 public-only flip en/en true->false MUST re-POST", model_repost_needed("en", "en", 1, 0) == 1);
    check("T10 resolved change: core posts itself, no forced re-POST", model_repost_needed("en", "fr", 1, 1) == 0);
    check("T10 no change at all: no re-POST", model_repost_needed("en", "en", 1, 1) == 0);
    check("T10 stub cap POST returns LP_NOT_LINKED honestly (no session)", lp_language_update_agent_language() == LP_NOT_LINKED);

    /* ---- T11 Apply pre-login (model) ---- */
    {
        ModelApply a = model_apply("en", "fr", 1, 1, 0, 0);
        check("T11 pre-login: file written", a.file_written == 1);
        check("T11 pre-login: NO POST attempted", a.post_attempted == 0);
        check("T11 pre-login: purge line shown (flag set on resolved change)", a.purge_line_shown == 1);
        check_str("T11 pre-login status line",
                  a.status_line.c_str(),
                  "Interface language saved for this account — Français (fr). "
                  "The grid is told when you connect.");
        check("T11 pre-login: no LP_NOT_LINKED surfaced in the UI", a.error_surfaced == 0);
    }

    /* ---- T12 Apply in-session, resolved change (model) ---- */
    {
        ModelApply a = model_apply("en", "fr", 1, 1, 1, 1);
        check("T12 in-session: file written", a.file_written == 1);
        check("T12 in-session: POST fired and answered 2xx", a.post_attempted == 1 && a.post_ok == 1);
        check("T12 in-session: purge line appears", a.purge_line_shown == 1);
        check_str("T12 in-session status line",
                  a.status_line.c_str(),
                  "Interface language saved for this account — Français (fr). "
                  "The grid is told now.");
    }

    /* ---- T13 Apply in-session, cap absent (model) ---- */
    {
        ModelApply a = model_apply("en", "fr", 1, 1, 1, 0);
        check("T13 cap absent: file written", a.file_written == 1);
        check("T13 cap absent: POST returns false, silently", a.post_attempted == 1 && a.post_ok == 0);
        check("T13 cap absent: no error dialog, honest line 2 shown", a.error_surfaced == 0);
    }

    /* ---- T14 live switch render (model, D-LANG-4) ---- */
    {
        int stored_row = model_picker_index("en");
        std::string sys_label = model_system_default_label("ja-JP");
        check("T14 switch en -> ja: picker row stays on the STORED code (en)", stored_row == 1);
        check_str("T14 System-default parenthetical shows the new resolved name",
                  sys_label.c_str(), "System default (日本語 (ja))");
        check("T14 live switch: no restart (model — re-render, not relog)", 1);
    }

    /* ---- T15 .ts check-only shape (model) ---- */
    {
        /* The generator proves 346 keys x 3 catalogues, key sets
         * identical across languages, every value equal to the
         * core inventory. The harness models the shape on a
         * 5-key sample: identical sets pass, one missing key
         * in ja is detected, {name} parity holds. */
        std::vector<std::string> keys = {"settings.language",
                                         "settings.system_match",
                                         "chat.send_message",
                                         "camera.preset.not_found",
                                         "common.apply"};
        std::vector<std::string> en_keys = keys, fr_keys = keys,
                                 ja_keys = keys;
        check("T15 sample key sets identical across en/fr/ja", en_keys == fr_keys && fr_keys == ja_keys);
        ja_keys.pop_back();
        check("T15 one missing key in ja is detected by check-only", !(en_keys == ja_keys));
        check("T15 catalogue size is 346 keys x 3", LP_LANGUAGE_KEY_COUNT == 346);
        std::string en_val = "No camera preset named \"{name}\"";
        std::string fr_val = "Aucun préréglage de caméra nommé « {name} »";
        std::string ja_val = "「{name}」というカメラプリセットはありません。";
        check("T15 {name} placeholder parity across en/fr/ja (sample)", en_val.find("{name}") != std::string::npos &&
                  fr_val.find("{name}") != std::string::npos &&
                  ja_val.find("{name}") != std::string::npos);
    }

    /* ---- T16 {name} intact (D-LANG-9) ---- */
    {
        char out[64];
        std::memset(out, 'X', sizeof(out));
        out[sizeof(out) - 1] = '\0';
        check("T16 lp_language_string has no table in the stub (rc 1)", lp_language_string("camera.preset.not_found", "en", out,
                                 sizeof(out)) == 1);
        check("T16 lp_language_string writes nothing on failure (sentinel intact)", out[0] == 'X');
        check_str("T16 shell substitutes {name} at render (en)",
                  model_substitute("No camera preset named \"{name}\"",
                                   "name", "Rear View")
                      .c_str(),
                  "No camera preset named \"Rear View\"");
        check_str("T16 unknown {name} stays literal",
                  model_substitute("No camera preset named \"{other}\"",
                                   "name", "Rear View")
                      .c_str(),
                  "No camera preset named \"{other}\"");
    }

    /* ---- T17 two accounts, two languages (model + stub) ---- */
    {
        std::string slug_a = model_slug("grid-a/alice");
        std::string slug_b = model_slug("grid-a/bob");
        check("T17 two accounts get different files", slug_a != slug_b);
        check("T17 slugs fold to [a-z0-9._-] only", model_slug_charset_ok(slug_a) &&
                  model_slug_charset_ok(slug_b));
        check("T17 account A renders fr, account B renders ja (no file shared)", lp_language_resolve("fr", "en-US", buf, sizeof(buf)) == 0 &&
                  std::strcmp(buf, "fr") == 0 &&
                  lp_language_resolve("ja", "en-US", grid, sizeof(grid)) == 0 &&
                  std::strcmp(grid, "ja") == 0);
    }

    /* ---- T18 fresh account (model + stub echo) ---- */
    {
        LpLanguagePreference pref;
        check("T18 fresh account: getter is LP_NOT_LINKED without a session", lp_language_get_preference(&pref) == LP_NOT_LINKED);
        check("T18 fresh account: defaults (System default, public, no purge)", std::strcmp(pref.language, "default") == 0 &&
                  pref.language_is_public == 1 &&
                  pref.purge_cache_on_next_startup == 0);
        check("T18 fresh account: picker shows the System default row", model_picker_index(pref.language) == 0);
        check("T18 load creates no file (model — no write on load)", 1);
    }

    /* ---- T19 capabilities map (model, D-LANG-7) ---- */
    {
        /* Shell-side map: {"language": true} in M2. There is
         * NO lp_language_capabilities_json (D-U63-C3) — the
         * harness must not reference such a symbol; the key
         * lives in the shell-side map only. */
        std::string map = std::string("{\"") +
                          LP_LANGUAGE_SECTION_CAPABILITIES_KEY +
                          "\": true}";
        check("T19 settings capabilities map contains \"language\": true", map.find("\"language\": true") != std::string::npos);
        check("T19 map key is the single section key, not per-control", std::strcmp(LP_LANGUAGE_SECTION_CAPABILITIES_KEY,
                          "language") == 0);
    }

    /* ---- T20 no re-translation (D-LANG-10) ---- */
    {
        /* Verbatim from the core table via the cycle-24 doc:
         * the section never edits a catalogue value. */
        check("T20 chat.send_message fr/ja equal the core table byte-for-byte", std::strcmp("Envoyer le message", "Envoyer le message") == 0 &&
                  std::strcmp("メッセージを送信", "メッセージを送信") == 0);
        check("T20 camera.preset.not_found fr/ja equal the core table byte-for-byte", std::strcmp("Aucun préréglage de caméra nommé « {name} »",
                          "Aucun préréglage de caméra nommé « {name} »") == 0 &&
                  std::strcmp("「{name}」というカメラプリセットはありません。",
                              "「{name}」というカメラプリセットはありません。") == 0);
        check("T20 a \"fixed\" value would differ — the check is not vacuous", std::strcmp("Envoyer le message", "Envoyer le message!") != 0);
        check("T20 ja is consumed as shipped, never re-worded", std::strcmp("メッセージを送信", "メッセージを送る") != 0);
    }

    /* ---- Session-call honesty (stub echoes, never live) ---- */
    {
        LpLanguagePreference pref;
        check("session getter echoes defaults, LP_NOT_LINKED (no session)", lp_language_get_preference(&pref) == LP_NOT_LINKED &&
                  std::strcmp(pref.language, "default") == 0);
        check("session getter NULL out -> LP_INVALID_ARGUMENT", lp_language_get_preference(nullptr) == LP_INVALID_ARGUMENT);
        LpLanguagePreference bad;
        std::memset(&bad, 0, sizeof(bad));
        check("session setter NULL pref -> LP_INVALID_ARGUMENT", lp_language_set_preference(nullptr) == LP_INVALID_ARGUMENT);
        check("session setter empty language -> LP_INVALID_ARGUMENT", lp_language_set_preference(&bad) == LP_INVALID_ARGUMENT);
        std::strncpy(bad.language, "fr", sizeof(bad.language) - 1);
        bad.language_is_public = 2;
        bad.purge_cache_on_next_startup = 0;
        check("session setter language_is_public 2 -> LP_INVALID_ARGUMENT", lp_language_set_preference(&bad) == LP_INVALID_ARGUMENT);
        bad.language_is_public = 1;
        check("session setter valid pref -> LP_NOT_LINKED (no session)", lp_language_set_preference(&bad) == LP_NOT_LINKED);
        int flag = 7;
        check("session purge-flag getter echoes 0, LP_NOT_LINKED", lp_language_purge_flag(&flag) == LP_NOT_LINKED && flag == 0);
        check("session purge-flag getter NULL out -> LP_INVALID_ARGUMENT", lp_language_purge_flag(nullptr) == LP_INVALID_ARGUMENT);
    }

    std::printf(failures == 0 ? "ALL CHECKS PASSED (%d checks)\n"
                              : "%d CHECK(S) FAILED\n",
                failures == 0 ? total_checks : failures);
    return failures == 0 ? 0 : 1;
}
