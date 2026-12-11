# C457 — Localization catalog + guardrail (PR #115, sub-chunk A)

Mirror cycle 457A (Dec 11, 2026). Target: Android PR #115
feature `188999315f0a0a76770556d2035a2c4719290bd8` on
`abbdd3dd77388387cfc8e0e6d4cbae73919d3254`, merge `e3216501`,
66 files +2168/-873, read exact via PAT route (gh.py GET,
GH_LIMIT=1000000). **Sub-chunk A only**: catalog + coverage
guardrail + plurals/format/fallback policy + model labels.
The ~55 UI call-site files are **457B**, not claimed here.

## Android contract (exact)

- Five domain catalogs `strings_{shell,world,settings,social,
  commerce}.xml`. Feature form: 754 `<string>` + 8 `<plurals>`
  (shell 226/0, world 154/4, settings 159/0, social 157/3,
  commerce 58/1). HEAD form at Android `6030ffad` (later
  consolidation): **738 + 8** (223/0, 153/4, 156/0, 148/3,
  58/1) — 20 removed, 4 added, 4 changed. Linux pins HEAD,
  records feature.
- `UiLocalizationCoverageTest` (+271), four tests:
  1. Coverage: localized calls (`stringResource(` /
     `pluralStringResource(`) / (localized + non-exempt
     hardcoded `Text("...")` literals) **>= 0.95**, >= 55 UI
     files, total > 0. Exempt: 79 exact tokens (L$, FPS, HUD,
     GLES, …, Start, Select) and, for interpolated literals,
     16 units (m, s, ms, px, dp, KB, MB, GB, FPS, Hz, dB, x,
     X, Y, Z, L). Literal extraction drops escapes and
     `$name`/`${...}` interpolation before judging.
  2. Model layer: `RenderEngineBackend` carries
     `@StringRes displayNameRes/subtitleRes` (keys
     filament/opengl_es, shortLabels Filament/OpenGL ES stay
     untranslated); `RenderFallbackReason` sealed
     (`GlesVersionTooLow(major,minor)`,
     `FilamentInitFailed(detail)`) — no English prose in model.
  3. Core surfaces resolve via string/plural resources;
     debug `isPseudoLocalesEnabled = true` (en-rXA).
  4. Catalog validity: well-formed, name non-blank, duplicate
     identity `tag:name` across all files incl. `strings.xml`,
     no unnumbered format (`(?<!%)%(?!%|\d+\$)[sdfoxegac]`;
     `formatted="false"` exempts a string — exactly one in
     HEAD — never a plurals item), every plurals defines
     `one` + `other`, floors >= 400 strings / >= 5 plurals.
- Format args are numbered positional `%1$s`…`%7$s`, `%1$d`,
  `%2$d`; `%%` is a literal percent. The 8 plurals are pinned
  verbatim in `LocalizationCatalog.h` (upload_cost_linden,
  chat_group_notice_count, chat_group_notices_button,
  radar_nearby_count_header, world_gestures_active_subtitle,
  world_gestures_active_section, world_gestures_inventory_
  section, world_gesture_step_count); English `one` iff n==1.

## Linux translation (Qt parameters)

- Domains become QTranslator contexts `shell/world/settings/
  social/commerce`. Existing U-63 catalog (346 keys, en/fr/ja
  `.ts`, `lpTr()` dotted-key contexts, missing `.qm` → English)
  is credited and stays separate — PR #115 strings are
  English-source only on Android; no translations invented.
- `%1$s/%1$d` → Qt `%1` + `.arg()` (reorderable); plurals →
  Qt numerus `%n` + `<numerusform>`, locale plural rule with
  `other` fallback (D-C457-1: target locales may need more
  forms than en one/other; catalog must not hard-cap at two).
- D-C457-2: Android's blanket `strings.xml` format exemption
  is not copied; every Linux domain string is checked.
- D-C457-3: pseudo-locale `en-XA` is debug-build only
  (generated accented/expanded catalog), never shipped.
- D-C457-4: fallback ladder is translation → English source;
  never blank, never the key, never startup failure (matches
  existing `Strings.h` behaviour).
- D-C457-5: coverage guardrail applies to Qt call sites in
  457B as `lpTr(` / `tr(` / numerus calls vs hardcoded
  `setText("...")`-style literals, same 95% floor and exempt
  tables; the exact literal algorithm is landed now.
- D-C457-6: model labels travel by catalog key
  (`render_engine_*`, `render_fallback_*`); shortLabels and
  exempt tokens stay literal.

## Landed

`include/linkpoint_linux/LocalizationCatalog.h` (Qt-free exact
policy), C457 C ABI (`lp_c457_*`) + stub,
`tools/localization_catalog_harness.cpp` (261 checks), CMake
target + app source, build_manifest pins 185/371/184,
version_metadata pin 184, README 184/40170.

## Pending (honest)

Qt 6 build (absent on VM) + QTranslator wiring for the five
new contexts; 457B call-site migration + `.ts` generation for
the 738 strings; translations; pseudo-locale generation;
base .so link (contract only). Base untouched (U-67);
catalog/guardrail policy is a base candidate.
