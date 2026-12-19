# C767 — Settings panel subtitle + category search (Linux)

Origin: queued Android 5874d684. c767 deltas carry no genuine
user-facing change: Android c719f72a..3662b97d = 6c/29f
(Publish/test-viewport/Compose-decompose), Apple
a1c87a55..d6b62811 = 1c/2f (test rename).

- D-C767-1: all 19 panels' displayed subtitle vocabulary
  searchable, all state variants, same catalogue KEYs the
  headers show (35 subtitle KEYs), blank format args where
  only template words matter; 6 dynamic subtitles
  (brand/appearance/graphics/Lovense/advanced/diagnostics)
  caller-resolved, appearance toggle vocabulary likewise.
- D-C767-2: 10 categories, exact settings_panel_category_*
  KEYs, distinct titles; English enum name retained beside
  localized category ("stockage"+"storage" both find backup).
- D-C767-3: trimmed tokenised all-tokens substring match over
  normalized (lowercase + diacritic-folded) title+subtitle+
  keywords+category; empty query returns all in order;
  "connectivite" matches "Connectivité".
- D-C767-4: Qt KEY-only, polite AT-SPI, Ctrl+F/Esc keyboard,
  counters/teardown.

Pending: Qt6/moc preferences mount + base .so settings feed +
catalogue values U-66; arm64 CI; #776 untouched.
