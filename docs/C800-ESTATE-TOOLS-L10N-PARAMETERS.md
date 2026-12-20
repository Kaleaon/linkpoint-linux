# C800 — Estate tools l10n (Linux parameters)

Mirror cycle 800. Origin: Android `7344d743`
"i18n(estate): localize estate-tools dialogs,
fallbacks, and notices" (exact via PAT commit
read, 12 files), newest genuine landing in
Android `45c3ab7d..d6b0eda3` (213 commits /
283 files exact via PAT compare; the rest
queued for audit). Apple `1da8d1a7..750e4b5a`
is one SwiftLint `spaceAroundOperators`
format-only commit — no Linux contract.

## What Android did

`EstateToolsSection` still hardcoded English
in the deed-group chooser fallback, the
estate-manager sender fallback, the parcel
name fallback (abandon dialog, buy-pass body,
reclaim/deed bodies), the reclaim/deed/
restart confirm dialogs (bodies carry the
parcel name as `%1$s`), the not-connected
buy-pass error argument, and six success
notices (covenant requested, broadcast sent,
restart cancel requested, restart scheduled,
reclaim sent, deed sent). They now resolve
through sixteen new `settings_estate_tools_*`
keys in all 11 locales (en, ar, de, es, fr,
it, ja, ko, pt-rBR, ru, zh-rCN; sorted,
strings_settings).

## Linux translation (Qt6 desktop parameters)

- Resizable multi-window desktop shell
  (mouse + keyboard-first): estate-tools
  panel, modal confirm dialogs the user
  opened, AT-SPI polite announcements for
  notices, XDG config. Filament/Vulkan and
  the base linuxX64/linuxArm64 C ABI are
  untouched — a shell label contract.
- D-C800-1 catalogue: exactly 16 keys,
  KEY-only, 11 locales, unique; only
  `reclaim_body` and `deed_body` take one
  `%1$s` argument; stable objectNames
  `estate_tools_*` never localize.
- D-C800-2 selection: each surface maps to
  exactly its own key; the parcel fallback
  is the one shared fallback (abandon,
  buy-pass, reclaim, deed — Android's single
  `parcelFallback` value); reclaim vs deed
  vs restart never borrow title/body; an
  unknown dialog action is invalid.
- D-C800-3 formatting: non-blank parcel /
  group / manager names preserved verbatim;
  blank or absent names resolve through
  their fallback key; caller-resolved text
  trimmed; missing locale shows the KEY
  itself, never silently English; body
  templates must carry `%1$s` exactly once,
  substituted with the resolved parcel
  label. The manager fallback is a wire
  sender argument (`simulatormessage`),
  localized exactly as Android sends it.
- D-C800-4 consumer: objectName + KEY only,
  reasons ok/invalid, per-reason counters,
  teardown clears counters and refuses until
  re-created.

## Defects not copied

Hardcoded English; English fallback masking
a missing locale; Android's else-branch
showing the restart dialog for any unknown
action; a present-but-blank group/manager
name shown in the chooser or sent on the
wire; parcel name dropped or duplicated by
a body template without/with repeated
`%1$s`; localized objectNames; reclaim /
deed / restart key borrowing.

## Pending (honest)

Qt6/moc estate-tools mount and base .so feed
are U-66 contract-only on this VM (no Qt6);
arm64 full-suite CI pending; #776 untouched.
Disk below the 55 GB floor this cycle: light
verification only, manifest checks and count
bump deferred (c798 + c799 + c800 catch-up
queued). Remaining Android delta (212
commits) queued for audit in later cycles.
