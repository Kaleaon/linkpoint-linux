# C544 — Semantic look primitives + canonical layout token sync (Linux)

Mirror cycle 544, Android PR #345 "Wire semantic look primitives
and sync canonical layout tokens" (merge c13261d7, head 03a2ce76,
base 391adaa4, 2 commits, 15 files +698/-414). Contract:
`include/linkpoint_linux/LookPrimitives.h`, harness
`tools/look_primitives_harness.cpp`, C544 ABI in
`include/linkpoint_base.h` + labelled stub. Credits c478
DesignTokens (13 canonical + 8 extension catalogue, superseded
here to 14 + 7), c468 ShellChrome, c472/c477 WCAG contrast.

## Decisions

- D-C544-1 Canonical sync: `retro_os` is canonical with key
  `win95` (alias retro_os→win95, WIN95 leaves the Android
  extensions, RETRO_OS is the same pack, ALL lists it once;
  14 canonical + 7 extension = 21). WIN95 fields exact (Windows
  95 / Retro OS, WIN95_CLASSIC, corners 0, border 1.5, spacing 8,
  head SWEEP, card BOX, seg FILL, chips false, gap 8). SWISS head
  STACK gap 16; BRUTALIST seg TEXT chips false gap 4; CYBERPUNK
  gap 4 (CHAMFER/FILL/chips); METRO useVoidBackground true.
- D-C544-2 ThemedCard: explicit overrides win over look defaults
  (shape/container/content/border/tonal/shadow/accent colour);
  border falls back only with useDefaultBorder; accent bar +
  top/bottom hairline rules from the look; clickable ⇒ ≥48
  logical px, button role, keyboard-focusable (desktop).
- D-C544-3 ThemedContentColumn: look.measure is a centred max
  width when present; spacing override else listSpacing.
- D-C544-4 Segmented bar dispatches on seg style, never nav
  chrome: FILL (filled container+border, outer 8/4, inner 4,
  spacing 4), PIVOT (transparent, outer 12/2, spacing 16, forced
  scroll, 3px selected underline, headline text, lowercase
  labels, −0.25 letter spacing), TEXT (transparent, outer 8/0,
  spacing 8, 2px underline, 1px container bottom rule at 0.45
  alpha). Empty entries and LCARS (when hideOnLcars) hide it;
  ≥48 height, tab role, selectable group preserved.
- D-C544-5 Chip strips (IM threads, groups) show iff look.chips
  and non-empty; conversation/back handling stay live either way.
- D-C544-6 Hub adoption: chat, chat rich content, people,
  outfits/appearance, more, info, non-HUD world cards. HUD cards
  are not adopted; existing accessibility roles/test tags survive.
- D-C544-7 Linux translation: Qt-free value structs now; QFrame
  card, QVBoxLayout column, QTabBar/QButtonGroup segmented bar,
  mouse + keyboard (Tab focus, Enter/Space on clickable cards),
  AT-SPI roles/names, one app-wide look across multi-window
  desktop, logical px scaled by devicePixelRatio, pack key
  persisted alias-normalised (retro_os stored as win95) in XDG
  config. No new XDG state beyond the existing pack key.
- D-C544-8 Defects in the Android original, NOT copied: RTL
  accent bar drawn at the end while content inset stays at the
  start; transparent accent still reserving inset; negative/NaN
  measure/spacing/elevation unclamped; locale-sensitive label
  casing; source-string contract test (`chat.contains`);
  chips-off removing the only thread switcher (desktop keeps a
  menu/keyboard switcher); clickable card with no keyboard
  focus/pressed state; RETRO_OS/WIN95 double-listing risk.

## Pending (honest)

Qt6 wiring of card/column/segmented/chip-strip surfaces, base
linux .so, and live proof are pending U-66 — contract-only,
labelled. Token catalogue is a base candidate post-U-67 (note
only; base untouched).
