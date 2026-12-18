# C729 — Region-restart countdown + landmark evacuation (Linux parameters)

Mirror cycle 729. Android #1762 origin (c728 audit,
`mirror-c728-android.md` in the new-version goal): simulator
AlertMessage (UDP + EventQueue, AlertInfo extraParams)
classified Restarting / Cancelled / None; one active state
with a live 1-second countdown; follow-up warnings for the
same region update the same notification in place; a
different region supersedes; cancellation, handshake to a
different region, and disconnect clear; unknown duration
stays unknown (no invented countdown); landmark picker
(favorites first, deduped, NULL asset skipped) with
Teleport to Landmark / Teleport Home / Stay / Dismiss.
Linux before this cycle had only the static SystemDialog
detector + sheet — no countdown state, no evacuation
policy (grep-verified).

## Linux translation

Qt6 desktop, resizable multi-window, mouse+keyboard-first,
AT-SPI, XDG. A non-modal QDialog and a freedesktop
notification (`org.freedesktop.Notifications`, `replaces_id`
updates in place) share one state. The countdown ticks at
1 s with tabular numerals and no assertive live region per
tick; polite AT-SPI announcements only at 300/60/30/10 s
thresholds. The landmark list is arrow-key navigable,
Enter teleports to the selected landmark, Esc dismisses
the dialog only (never cancels the countdown), and
teleport actions are connected-gated. Dialog teleport/stay
mark read but keep the card for evacuation; notification
card actions dismiss the card. Landmarks lazy-load when
empty.

Strings are localization keys only (`region_restart_*`).
`i18n/linkpoint_{en,fr,ja}.ts` are generated from the base
inventory and must gain these keys there before the Qt
mount ships; no English literals are baked into the shell.

## Decisions

- D-C729-1 alert classification + duration parse (explicit
  restart keys first, generic `time`/`remaining`/`countdown`
  last resort; negative/non-finite/over-cap rejected to
  unknown; fractional seconds ceil; H:MM:SS, M:SS and
  h/m/s text composites, overflow-checked, cap 86400 s).
- D-C729-2 countdown state machine (same-region update in
  place with modal OR-ed, supersede, matched-or-unnamed
  cancel only, handshake-away/disconnect clear, ceil
  remaining, strict notificationId binding).
- D-C729-3 evacuation plan (landmark dedupe by asset then
  item with explicit favorite label priority, NULL asset
  skipped, connected-gated teleports, dialog vs card
  semantics, keyboard/XDG plan).
- D-C729-4 consumer/counters/status/teardown.

## Defects not copied (c728 audit 1–6)

- Region attribution: param/text name wins over the
  current region; a named cancellation for another region
  never clears this region's countdown.
- Duration hardening: negatives are unknown, never
  "restarting now"; doubles ceil instead of truncating;
  minutes/seconds/text sums are cap-checked, no overflow
  into the past.
- Generic structured keys are a last resort after
  explicit restart keys and text duration.
- Broad patterns ("shutting down", "going down for", bare
  "restarting in") excluded; UI binds to notificationId
  strictly, no stale-card fallback.
- No English-only strings: keys only, catalogue entries
  owed in the base inventory.
- Landmark dedupe keeps the favorite label explicitly
  instead of first-seen.

## Pending (not claimed)

Qt6/moc dialog + notification mount, base .so
AlertMessage/session feed and landmark inventory feed
(U-66), base catalogue keys, arm64 CI. #776 untouched.
No protocol behaviour invented; base owns the wire.
