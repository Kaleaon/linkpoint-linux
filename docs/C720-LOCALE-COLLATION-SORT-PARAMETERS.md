# C720 — Locale collation list sorting (Linux parameters)

Mirror cycle 720. Android `ffd685ee..8cabf528` (38 commits/105 files,
exact via PAT compare; several already mirrored, e.g. active-grid
c715). Mirrored chunk: `2801f421` "Migrate all 19 UI and store list
sorters to locale collation with guardrail". Apple
`04a2492f..03b81d29` (Destination Guide feed hardening) queued next.

## What changed upstream

Every UI/store name sorter that ordered by raw UTF-16 code units or
`lowercase()` now uses `LocaleFormatters.stringComparator`
(`java.text.Collator`, SECONDARY strength): base letters first,
accents second, case does not order. Sorters key on the active
locale, so a locale change re-sorts; equal names fall back to a
stable id tie-break. A guardrail test forbids raw sorters returning
in `viewer/ui` or `viewer/data`. Bounded top-N selections (e.g.
attachable-item caps) evict by the same collator, so an accented
name whose base letters rank early is not evicted by code units.

## Linux translation (Qt 6 desktop parameters)

- Mount comparator: `QCollator(QLocale)` with case sensitivity off
  (Qt collation is SECONDARY-like). Locale tailoring (German
  phonebook, Swedish å/ä/ö placement, …) is QCollator/ICU's job at
  mount — U-66 pending, contract only, not claimed here.
- Reference model in `LocaleCollationSortPolicy.h`: primary
  base-letter key (Latin-1/Latin Extended folding, ligatures
  expanded), secondary accent ranks, no tertiary case level. This
  is the deterministic harness model, not a replacement collator.
- Ordering: group ascending, collated name, stable id tie-break.
  Descending inverts the name comparison only — group and id tie
  stay ascending (never reverse the whole list).
- Locale session: changing the locale tag bumps a generation;
  sorts requested under a stale generation are refused and counted,
  so a dock never paints an order computed for the old locale.
- AT-SPI: traversal and type-ahead order follow the same sorted
  model as the visual list; the status object
  `locale_collation_sort_status`
  (`shell.i18n.locale_collation_sort_status`) exposes sort/refusal/
  violation counters to diagnostics.
- Audit guardrail: `auditSorter` classifies a sorter site as
  Collated / RawLowercase / RawCodeUnit / Unknown; raw kinds count
  as violations (upstream's source-regex test, as a policy).

## Decisions

- D-C720-1 collation key + comparator (SECONDARY; 19 sites).
- D-C720-2 entry ordering (group, name, id; descending name-only;
  bounded top-N by the same comparator).
- D-C720-3 locale session generation + sorter audit guardrail.
- D-C720-4 consumer counters/status/teardown; torn-down refuses.

## Pending

Qt6/moc QCollator mount in the list docks + base .so name feed
U-66 contract-only; arm64 full suite CI pending; #776 untouched.
