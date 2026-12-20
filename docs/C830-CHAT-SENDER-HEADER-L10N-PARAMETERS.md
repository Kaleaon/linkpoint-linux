# C830 — Transcript sender-header l10n (Linux parameters)

Origin: Android `61634d78` in `8940b465..89689b88` (localize transcript
sender headers and row announcements). Auto-Pilot, graphics-backend and
receipt/local-grid facets from the same range stay queued. Linux gap:
`lp_a11y_format_chat_sender_header` hardcodes English "You"/"Incoming".

Linux translation: Qt 6 desktop chat transcript (QListView rows,
mouse + keyboard, resizable multi-window), AT-SPI
accessibleName/accessibleDescription under stable unlocalized
objectNames (`chat_transcript_row`, `chat_sender_header_status`),
Filament/Vulkan over the base linuxX64/linuxArm64 C ABI. No TalkBack or
Compose parameter is copied.

- D-C830-1: authorship prefix from localized labels (you/incoming),
  never literal English in production; identity never by colour alone.
  Blank or `%`-bearing prefix labels are invalid.
- D-C830-2: sender trimmed; empty or equal to the localized prefix
  (case-insensitive) yields the prefix alone; otherwise the header
  template (`%1$s` prefix, `%2$s` sender, each exactly once) with
  single-pass substitution — a sender containing `%1$s` stays verbatim.
  Malformed templates are invalid, never half-formatted.
- D-C830-3: row template (`%1$s` header, `%2$s` time, `%3$s` body, each
  exactly once), single-pass; blank time/body invalid. The row text is
  the AT-SPI accessibleDescription, not a live region.
- D-C830-4: 4 `social_chat_announce_*` keys × 11 locales, KEY-only,
  sorted; prefix keys carry no conversion. Missing locale shows the
  KEY, never English. Counters headers/rows/refusals; teardown refuses
  further renders.

Defects not copied: literal English prefix in production, comparing the
sender only against English "You"/"Incoming", repeated substitution of
sender text, half-formatted malformed templates, localized objectNames,
live-region rows.

Pending (honest): Qt 6/moc transcript mount + base `.so` feed (U-66
contract-only), arm64 CI, c798–c830 manifest/full-suite catch-up.
