# C692 — Teleport recovery (Linux parameters)

Mirror cycle 692. Teleport region-health pre-check + error
recovery sheet (design 819fb6ad; Windows c691 spec
T953–T962). Linux had c612 failure classification but no
pre-check verdict, sheet model, or retry/home/dismiss
routing. Android burst remainder stays queued.

## Honesty guard

Design `REGION_META` is mock data. Verdicts come only from
real held grid data (map/region-info, agent count vs
capacity, simulator presence) fed via base. Missing/stale
data = UNKNOWN, no badge, teleport proceeds to the real
transfer; genuine TeleportFailed raises the sheet with the
simulator reason verbatim. Never fabricate offline/full,
never block on a guess, no new protocol behaviour.

## Decisions

- D-C692-1 health verdict: client-offline / unspecified
  destination / coordinate-only (stays in-sim, Online) /
  missing-or-stale (>120 s) presence = Unknown (proceeds) /
  fresh offline / fresh agentCount ≥ known capacity = Full /
  else Online. Badges ONLINE/FULL/OFFLINE/UNKNOWN icon+text,
  never colour alone; Unknown shows no badge.
- D-C692-2 sheet taxonomy: REGION_OFFLINE, REGION_FULL,
  TRANSFER_TIMEOUT, REGION_UNREACHABLE, CLIENT_OFFLINE →
  catalogue title/reason keys + icon + severity; attempt
  shown from #2; target region + coords as dispatched,
  coords optional and never silently defaulted; simulator
  reason verbatim plain text.
- D-C692-3 action routing: retry re-runs pre-check, same
  target, attempt+1, exactly once per click, in-flight
  clicks never stack, no auto-retry timer; teleport home
  clears then dispatches named home once, unset home =
  action absent/refused; dismiss X / Escape shell-local,
  no base call; client-offline offers reconnect, never
  dispatches into a dead session; window close dismisses
  nothing; newer attempt supersedes the sheet.
- D-C692-4 consumer: one error state per session across
  windows, assertive announcement once per sheet, Retry
  focus only on direct-action sheets (no composer theft),
  counters, teardown.

## Linux parameters

Qt 6 non-modal docked panel `teleport_recovery_dock`,
never covering the chat composer; Alt+R retry, Alt+H home,
Esc dismiss (this sheet only); AT-SPI assertive live
region; status key `shell.teleport.recovery_status`;
high-contrast/text scaling follow the desktop. No new
XDG keys.

## Pending (labelled, not claimed)

Qt6/moc panel mount + base .so region-health feed: U-66
contract-only. arm64 full-suite CI pending. #776 untouched.
