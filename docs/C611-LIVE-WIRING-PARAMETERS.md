# C611 — Live wiring: #167 world tools + #187 localization

Real Qt6 entry points for the c607/c608 contracts, which
previously existed only as Qt-free headers + harnesses:
main.cpp showed login + an empty window, and its translator
loaded QLocale::system() only, silently ignoring a saved
app_language_tag preference.

Landed:
- src/WorldToolsPanel.cpp: dockable panel (world_tools_panel,
  AT-SPI names via lpTr kWorld), area search kind/for-sale/
  query over worldtools::areaMatches with sale labels only
  for saleType 1..3, destructive verbs (delete / return
  parcel objects / unpack) enabled only in VerbState
  NeedsConfirmation/Enabled for their OWN cap, confirmation
  dialog first, destructiveVerbAllowed re-checked at emit.
  Capabilities start none + probe-pending in main.cpp —
  never allLive() hardcoded; the session layer feeds
  setCapabilities() once the base .so dlsym probe exists.
- src/LanguageSettingsDialog.cpp: shared picker
  (language_picker_sheet), search resets on open, System
  default row first with native subtitle, catalog autonyms
  unlocalized, checked row by normalized tag, Esc = no
  change, empty state names the query.
- src/main.cpp: system locale captured pre-override; saved
  app_language_tag (legacy app_locale_tags fallback) via
  initialTag/resolveActive/translatorFile at startup;
  Settings -> Language writes BOTH keys, swaps QTranslator,
  QLocale::setDefault, RTL layout direction, live
  retranslate (LanguageChange in panel + dialog, window/dock
  titles refreshed) — no restart. View -> World tools
  toggles the dock.
- Entry defect fixed: main.cpp used unqualified lpTr/Strings
  outside namespace linkpoint (latent since the login
  scaffold; never Qt-compiled here, U-66) — now qualified.

Gaps, honest: Qt6 compile + AT-SPI + base linux .so proof
pending U-66 (no Qt on VM, disk below floor, no downloads);
panel emits requests only — no protocol verb until caps
probe live; LoginDialog strings still set at construction
(pre-login language comes from the saved preference at
startup; live switch retranslates main-window surfaces);
only en/fr/ja .qm ship today, other catalog tags fall back
to English literals. #776 flag-blocked, untouched.
