# C765 — 16-point radar detail bearing + role localisation (Linux)

Mirror cycle 765. Origin: Android `261c7255` "Localize 16-point radar
bearings and avatar role labels" (audit `3911418d..8cc982d4` = 4c;
the two Compose-viewport test commits are test-only, Publish #639
guardrail `42e385c5` is queued separately; Apple `8190bf9e..94444976`
SwiftPM-visibility fix is platform-trivial). Linux gap: c764 landed
the 8-point summary KEYs, but radar object/avatar *detail* lines had
no 16-point bearing contract and no role-label KEYs — the exact
Android defect (English `NNE` / `Blocked` inside localised lines).

## Decisions

- **D-C765-1 16-point KEY, never abbreviation.** Sector math unchanged
  from Android `RadarElevationLogic.computeCompassBearing`:
  `deg = atan2(dx, dy)` (0° North +Y, 90° East +X), normalised
  [0,360), `sector = floor((deg + 11.25) / 22.5) % 16`. Result is one
  of sixteen exact `social_radar_compass_*` KEYs in sector order
  (north, north_north_east, north_east, east_north_east, east,
  east_south_east, south_east, south_south_east, south,
  south_south_west, south_west, west_south_west, west,
  west_north_west, north_west, north_north_west). Eight intermediate
  keys are new (Android added them in all 11 locales); catalogue
  values are the shell's U-63 `.ts` business, policy carries keys.
- **D-C765-2 zero is North, unknown is unknown.** Exact zero offset
  yields the north KEY (Android detail rule — distinct from c764
  summary same-position, which takes no bearing argument).
  Non-finite `dx`/`dy` yields no bearing, never fabricated North.
- **D-C765-3 two detail sites + role KEY.** Object and avatar detail
  lines both resolve the bearing KEY at the site. Avatar role reuses
  existing legend KEYs `social_people_radar_legend_blocked/_friend/
  _resident`, blocked wins over friend. Avatar base detail is
  bearing + separator + role only when location is shown and bearing
  known; `hideLocation` or unknown bearing → role alone, no dangling
  separator or bearing argument.
- **D-C765-4 Qt consumer.** Resizable desktop radar pane,
  mouse+keyboard, keyboard-first; detail line is a polite AT-SPI
  announce under objectName `radar_detail_status`, KEY-only, no
  focus steal. Counters known/unknown/role-only; teardown clears
  and refuses further bearings.

## Defects not copied

English abbreviation in a localised detail line; hardcoded role
word; NaN reporting North; zero offset treated as unknown; bearing
shown despite hideLocation; separator with no bearing; duplicate new
role strings instead of legend reuse; forcing 8-point summary keys
onto 16-point detail or vice versa.

## Pending (honest)

Qt6/moc radar-pane mount + base `.so` nearby feed are U-66
contract-only; catalogue values for the eight new keys land with
U-63 `.ts` regeneration; arm64 full suite CI-pending. #776 untouched.
Queued: settings-search/@fartouch, Publish guardrail 42e385c5.
