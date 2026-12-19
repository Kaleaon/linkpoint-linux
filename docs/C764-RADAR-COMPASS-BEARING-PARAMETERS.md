# C764 — Radar compass bearing localisation (Linux parameters)

Mirror cycle 764. Origin: Android `8abded91` "Localize radar compass
bearings in accessibility summaries" (audit `6ebf0530..3911418d` =
6c/17f; the MockGrid multi-region teleport test-infra and CI
slowest-tests commits are not mirrored — socket tests stay excluded;
Apple `8120cfab..95f17191` Swift compile fixes are platform-trivial).
Linux gap: `lp_radar_compass_bearing` returns a hardcoded English
word, which a localised Qt summary would interpolate verbatim — the
exact Android defect (a German summary ending in "North-East").

## Decisions

- **D-C764-1 KEY, never a word.** Sector math unchanged:
  `deg = atan2(dx, dy)` in degrees (0° North +Y, 90° East +X,
  180° South, 270° West), normalised to [0,360),
  `sector = floor((deg + 22.5) / 45) % 8`. The result is one of the
  eight exact catalogue KEYs `social_radar_compass_north`,
  `_north_east`, `_east`, `_south_east`, `_south`, `_south_west`,
  `_west`, `_north_west` in sector order. Catalogue values are the
  shell's U-63 `.ts` business (Android added them in all 11 locales);
  the policy carries keys only, no English literal.
- **D-C764-2 unknown stays unknown.** Non-finite `dx`/`dy` (NaN,
  ±infinity) yields no bearing — never North invented from
  `atan2(NaN, ..)`. The summary uses the bearing-free
  `social_radar_summary_nearest` KEY with no bearing argument.
- **D-C764-3 nested-key argument, three sites.** At
  `social_radar_summary_nearest_bearing` and
  `social_radar_summary_nearest_bearing_roles` (and the
  bearing-free nearest site) a known bearing rides as a nested
  catalogue KEY argument — Android's `UiText.StringResource(bearing)`
  — resolved in the summary's own locale, never a pre-rendered
  string. A same-position nearest takes no bearing argument even
  though `atan2(0,0)` sector-maps to North; "at current position"
  is the caller's summary, not a bearing.
- **D-C764-4 Qt consumer.** Resizable desktop radar pane,
  mouse+keyboard, keyboard-first traversal; the one-line summary is
  a polite AT-SPI announce under objectName `radar_compass_status`,
  KEY-only, no focus steal. Counters known/unknown/same-position;
  teardown clears counters and refuses further bearings.

## Defects not copied

English bearing word inside a localised summary; NaN silently
reporting North; dummy bearing argument when unknown or
same-position; raw string argument instead of a nested KEY;
unifying the minimap's abbreviated direction words with the radar's
full compass names (different surfaces, same sector math).

## Pending (honest)

Qt6/moc radar-pane mount + base `.so` nearby-avatar feed are U-66
contract-only; catalogue values for the eight keys land with the
U-63 `.ts` regeneration; arm64 full suite is CI-pending. #776
untouched.
