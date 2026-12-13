# C523 — ThemedTextField errorMessage / error semantics (Linux)

Mirror cycle 523. Android PR #359, merge
`0f22728e2e18968f51ffc98b3bbe05e2b630a98f`, head
`ed5033764d0f984c0a0815eb844c86f1c0acadc3`, base
`fea8865c9b9f31272fa3ee10196a6c05cac631ca`, 13 files +272/-32
(exact via PAT `gh.py` pulls/359+files, GH_LIMIT=1000000,
uppercase). Slice mirrored: `ThemedTextField` errorMessage,
11 validated call sites across 7 UI files, and the
`AccessibleControlsTest` source guardrail. Remainder recorded
unmirrored: bundled `NativeBufferPool` nanoClock injection +
`SharedTextureCacheCoordinator` clock forwarding/test — a
distinct texture-budget surface riding an a11y PR.

Contract: `include/linkpoint_linux/TextFieldError.h`
(D-C523-1..6), harness `tools/text_field_error_harness.cpp`,
C ABI `lp_c523_textfield_*` in `include/linkpoint_base.h` +
stub. No prior Linux themed-field error contract existed;
credits c510 focus ring, c512/c522 polite live regions, PR12
form controls, U63 i18n. Camera-bookmark Linux leg still
owed — noted, not displacing this target.

## Semantics mirrored

- `errorMessage: String? = null` beside `isError = false`
  (backward compatible);
  `effectiveIsError = isError || !errorMessage.isNullOrBlank()`.
  A non-blank message alone turns on error presentation.
- `Modifier.linkpointFieldError(errorMessage)` attaches
  TalkBack `SemanticsProperties.Error` only when non-blank;
  null/blank attaches nothing (identity modifier). Unit
  vectors: "Enter a valid UUID." and "Invalid endpoint URL."
  set the error; null and `"   "` do not.
- Visible copy exactly once: caller `supportingText` wins,
  else a non-blank message renders default polite live-region
  supporting text (`linkpointPoliteStatus`), else none.
  Never colour-only (WCAG 2.2 SC 3.3.1, SC 1.4.1, SC 4.1.2).
- 11 migrated sites: `bug_endpoint_input` (non-blank draft +
  invalid endpoint, one val feeds isError/message/supporting);
  `build_legacy_tex_uuid`, `build_pbr_base_uuid`,
  PBR slot `${testTagPrefix}_input` (supporting replaced by
  errorMessage); `mcp_public_url_input`, `mcp_relay_url_input`
  (Invalid reason only `takeIf { isError }`); contact editor
  (`errorMessage = error`); `settings_rlva_trusted_owner_input`
  (localized message, detached error Text deleted);
  `profile_display_name_input` (`serverError ?:
  validationError`, server wins); `sound_custom_stream_input`
  (non-blank + not playable http(s)); cache limit input (one
  `limitErrorMessage` val, new localized
  `settings_cache_limit_error_gb` "Enter 0.25 to 100 GB" /
  `_mb` "Enter 256 to 102400 MB", range hint retained when
  valid). Blank draft is not an error at optional URL fields.
- Guardrail: scan all UI `.kt`, balance parentheses
  string-aware per `ThemedTextField(` call, skip the `fun`
  declaration, validated calls (`isError` present, not
  `false`) must contain `errorMessage =` or
  `.linkpointFieldError(`; at least 27 validated calls.
  Pinned samples: bare `isError=hasError` and `isError=true`
  violate; `+errorMessage` and `+linkpointFieldError` pass.

## Linux translation

Qt6 desktop, resizable dialogs, keyboard-first: QLineEdit
with the same objectNames, one buddy-linked QLabel supporting
line (theme error token + text, never colour alone), AT-SPI
error state + accessible description only for a non-blank
sanitised message, polite `QAccessible` announcement on
appear/change with dedupe (no re-announce while typing, no
focus steal, supporting text not in Tab order). Strings via
U63 `.ts` catalogue keys. No persisted state — XDG config
untouched; Filament/Vulkan surface unaffected.

## Defects not copied

1. `isError=true` with null/blank `errorMessage` stays legal
   on Android — red border, no semantics, no copy.
   `resolve()` flags it as a violation; plan requires a
   message for every effective error.
2. Guardrail counts `errorMessage = null` (or a dynamically
   blank value) as compliant — the scanner here flags a
   literal null; runtime blank is defect 1.
3. Guardrail regex limits recorded: `isError` expr capture
   truncates at commas/parens, string scan ignores raw
   strings/char literals/comments, 12-char `fun ` window.
   The scanner here is behavioural for the pinned samples,
   not a Kotlin parser.
4. Several sites pass both `errorMessage` and a custom
   supporting Text repeating it, some without polite
   semantics (Cache, MCP, Profile) — visible once but
   announcement inconsistent. Linux plan: polite
   announcement regardless of custom supporting, exactly
   one visible error line.
5. No announcement dedupe on Android — recomposition can
   re-announce the same message; the announcer here dedupes
   until cleared or changed.
6. Bundled nanoClock texture-budget change in an a11y PR —
   recorded as remainder above, not silently mirrored.

## Pending (honest)

Qt6 QLineEdit/QLabel/AT-SPI wiring in `src/`, base linux
`.so` (no field surface there), live Orca leg. Contract +
harness proof only; nothing here claims a live accessible
field yet.
