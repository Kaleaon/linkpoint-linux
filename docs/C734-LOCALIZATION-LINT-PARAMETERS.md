# C734 — localization lint guardrails (Linux parameters)

Mirror cycle 734. Origin: Android `53f74b7b`
"Release lint round 2" inside
`31b2cb6e..e9dc65ec` (3 commits/90 files;
`8fa68a49` spotless/internal-visibility and
`e9dc65ec` size-ceiling decompose are
Android-only, no Linux copy). Apple
`9b4b46b0..5ffc38f4` (session 1489 biometric
mismatch category) is covered in substance
by c732 — mismatch folds to GENERIC and stays
retryable; the distinct mismatch wording is
catch-up, not duplicated. Linux before: c586
owns CLDR quantity tables, allowlist-rot
errors and pack parity; c608 owns the
call-site ratchet; nothing owned unused-key
pruning, plurals-candidate conversion, or
ellipsis typography (grep-verified).

## Contract mirrored

- **D-C734-1 unused-key prune.** A key
  unreferenced in code and not reachable
  dynamically (concatenated key, reflection,
  QTranslator context lookup, .ui/.qml
  reference) prunes atomically from all 11
  locales, with its English-passthrough
  allowlist entries co-pruned in the same
  change (Android removed 33 keys × 11
  locales and dropped 4 stale allowlist
  entries). Partial-locale presence is a
  c586 parity defect that blocks pruning —
  never a silent partial removal. Referenced
  keys, direct or dynamic, always keep.
- **D-C734-2 plurals candidate.** A plain
  string whose noun is governed by a
  designated count placeholder converts to a
  Qt numerus message in every locale with
  the full c586 CLDR set (es/fr/it/pt-BR
  one/many/other — Android's MissingQuantity
  fix added es "many"; ru one/few/many/other;
  ar six; ja/ko/zh-CN other; en/de
  one/other), call site moves to the numerus
  API, placeholders preserved (governing
  count becomes `%n`). Fixed labels with a
  bare number ("Page 3") are exempt.
  Multiple independent counts with no
  designated governing count need review —
  the governing count is never guessed.
  A candidate that is also unused prunes
  instead of converting (Android's 21st).
- **D-C734-3 ellipsis typography.** `...`
  becomes U+2026 in catalog prose (`....`
  becomes U+2026 + period); `..` and an
  existing U+2026 are untouched; URL, path,
  backtick-code and backslash tokens are
  protected verbatim.
- **D-C734-4 audit consumer.** One pass over
  the catalog reports prune / blocked /
  convert / review / ellipsis /
  allowlist-co-prune / kept counts; the gate
  is clean only with zero findings. Opaque
  objectName `localization_lint_status`,
  summary is a localization KEY only, polite
  AT-SPI announce, no focus steal, counters,
  status, teardown.

## Defects not copied

Pruning on name-search alone (dynamic
references protect); removing a key from
some locales only; leaving stale allowlist
entries behind to rot; converting fixed
labels or guessing the governing count;
ellipsis rewriting URLs, paths or code;
hard-coded English lint summary.

## Pending

Qt6/lupdate/lrelease mount, .ts numerus
emission against the real catalogs, and the
base .so catalogue feed remain U-66
contract-only; arm64 full-suite CI pending;
#776 untouched. Catch-up: biometric mismatch
wording split (Apple session 1489),
server-DM/DM-merge, bounded-stores audit.
