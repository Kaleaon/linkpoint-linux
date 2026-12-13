# C510 — Focus-ring look tokens (Android PR #368)

Mirror cycle 510. Android origin: PR #368 merge
`5486102b2ab66db7e2cfcf6103d881f7788db06b`, head `13bc4bb0`,
base `3b4a2710`, 17 files +341/-75 (exact via PAT gh.py).

## Contract (`include/linkpoint_linux/FocusRing.h`)

- D-C510-1 tokens: `focusRingColor`/`focusRingHaloColor` resolved
  from primary against card/panel/header surfaces; WCAG chrome
  3.0:1, text 4.5:1 (SC 2.4.7, SC 1.4.11, G195/C40).
- D-C510-2 ColorContrast math exact (0.04045 linearize threshold;
  DesignTokens.h c478 uses 0.03928 — divergence noted, Android
  mirrored). NaN channels hardened to 0.
- D-C510-3 ensureMinContrast / AgainstAll / bestOnColor exact:
  16-step sRGB search toward white/black, prefer-light below
  luminance 0.35, max-contrast fallback.
- D-C510-4 resolveFocusRingPair: all-surfaces 3.0 ring if one
  colour satisfies card+panel+header, else ring anchored on card
  at 4.5; halo = ensure(card, ring, 9.0). Guarantees ring/card,
  halo/ring, and max(ring,halo)/each surface all >= 3.0
  (Android verified 62 palettes x 21 packs = 1302; harness sweeps
  a 15625-combo colour grid).
- D-C510-5 geometry: 2-unit ring + 1-unit halo each side, painted
  inside widget bounds (band 4, inset 2), DPR-scaled, 2px floor —
  parent clip can never cut the halo.
- D-C510-6 policy: ring for Tab/Backtab/Shortcut/Programmatic
  focus, not mouse; headers focusable + heading + ring on landing;
  slider thumbs (>=16 branches), 3 canvases, 4 headers migrated.
- D-C510-7 guardrail classifier rejects any bare `.focusable(`.

## Linux / Qt translation (pending wiring, contract-only)

QSlider/custom QWidget `Qt::StrongFocus`; paint ring in
`paintEvent` after content using the resolved pair from the active
palette pack; `focusInEvent` reason drives visibility; headers
take `setFocus()` on panel open with AT-SPI heading role; palette
switch re-resolves tokens and repaints all windows. Qt6 build,
base linux .so link, and live keyboard walk remain pending —
labelled, not faked. Camera-bookmark Linux leg still owed.

## Defects not copied

(a) halo 9.0 silently unattainable vs mid ring; (b) centred
strokes extend halo outside bounds (clip risk); (c) no
focus-visible — click/drag rings too; (d) guardrail regex only
empty-arg `.focusable()`; (e) shared interactionSource rings all
sliders; (f) tileShape default can mismatch control; (g)
translucent colours forced opaque silently; (j) pair guarantee
is palette-dependent, not universal (609/15625 grid combos fail
unrepaired) — Linux repairs with the black/white extreme pair;
(h) stale 56x17 test
name, hardcoded 62/21; (i) fixed 2dp/1dp ignores user scaling.
Shared-core candidate: pair resolver + ColorContrast for
linkpoint-base commonMain (base untouched, U-67 in flight).
