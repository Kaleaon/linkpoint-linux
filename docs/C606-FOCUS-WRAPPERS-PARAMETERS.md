# C606 — Shared focus wrappers (Apple PR #195)

Newest Apple landing 887d1fcf..5ffabfca was a trivial
dual-import header fix in 3 policy tests (one is the
#776 SourceScrapingRatchet test — flag-blocked, not
touched), so fallback PR #195 was mirrored: merge
9506d7cf (head cccd6ce9, base b027cb3a, 34f +892/-259).
Shared focus wrappers + CI guardrail: sanitizedWidths
(non-finite→default, floored 2/1, capped 8/4),
totalStrokeWidth = ring+2·halo, defaultCornerRadius 8,
resolvedHeaderFocus = keyboard OR accessibility focus,
F78 suppress-system-effect only with custom ring,
button-style/surface/header wrappers, check-focus-rings
audit. WCAG 2.2 SC 2.4.7/1.4.11/2.4.13, C40/G195.
FocusRing pair/geometry credited to c510, not re-landed.

Linux translation (C++ Qt6 desktop, keyboard/mouse,
AT-SPI, X11+Wayland, Filament Vulkan): custom button /
StrongFocus surface (radar/minimap/preview) / panel
header wrappers with inset zero-shift ring, focus-visible
reasons only, Qt native focus rect suppressed per-widget
only when the ring painter is installed+enabled+visible
(never app-wide), header focus provenance preserved
(keyboard vs AT-SPI vs both), surface requires accessible
name + Enter/Space activation, guardrail audit pairs bare
focusable/suppression with a ring in the same widget scope
on stripped source. Defects not copied: 12-line window
pairing crediting unrelated neighbours, string stripper
missing multiline/raw strings, focusable surface without
name/activation, OR conflating focus provenance.
Contract: include/linkpoint_linux/FocusWrappers.h
(D-C606-1..6), harness tools/focus_wrappers_harness.cpp.
Qt6/AT-SPI/base .so proof pending U-66 — contract-only.
