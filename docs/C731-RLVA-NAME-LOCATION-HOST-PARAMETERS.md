# C731 — RLVa @shownames/@shownametags/@showloc host (Linux parameters)

Mirror cycle 731. Origin: Apple `4add998d`
(@shownames/@showloc radar + docked teleport) +
`3b349bf6` (@shownames nearby chat), contract
extracted in the c730 Windows spec
(`mirror-c730-windows.md`, vectors T2053–T2062);
the Android nearby-chat sender gap is the same
contract. Linux gap before this cycle: engine
predicates `canShowNames()`/`canShowLocation()`
(c456) only — no host projection anonymising
names/region at the source (grep-verified).

## Contract mirrored

- **D-C731-1 gate snapshot.** Names hide only
  while RLVa is enabled AND (`@shownames=n` OR
  `@shownametags=n`) — `@shownametags` alone
  keeps names hidden. Location hides only while
  enabled AND `@showloc=n`. RLVa disabled shows
  everything. The snapshot is immutable and
  tagged with the account generation; a
  stale-generation projection fails closed
  (anonymised), and an account switch
  re-evaluates wholesale — a prior account's
  gate never carries over.
- **D-C731-2 projection at source.** Resident
  name is `nullopt` while hidden (host renders
  the localized fallback key); blank is
  `nullopt` either way. Chat sender: other
  residents anonymised, own lines and object
  senders exempt, empty name fallback either
  way. Location is trimmed, or `nullopt` while
  hidden/blank. Resident ids, message text and
  the stored transcript are never touched —
  lifting the lock restores display on the next
  render with no retroactive rewrite, and
  pay/follow/profile by id keep working.
  Search/mention-completion by real name is
  suppressed while hidden (fallback-label match
  only); radar name-sort falls back to
  distance-then-id so ordering cannot leak the
  hidden name (distance sort preserved,
  anonymise after sort).
- **D-C731-3 surfaces + copy.** Every display
  surface reads the one gated projection:
  radar/minimap labels, resident list, context
  header, profile title, chat sender header,
  mention banner, inline-link sender, AT-SPI
  accessible name, announcements (anonymised at
  ingest), window title/taskbar text, toast,
  teleport region row. Copy-name/copy-SLURL
  while hidden are disabled with a help key;
  transcript export stays enabled with gated
  sender labels. Never the real value; storage
  is not a display surface and is never
  rewritten.
- **D-C731-4 consumer / Qt plan, counters,
  status, teardown.**

## Linux parameters

Qt 6 desktop, resizable multi-window,
mouse+keyboard first, AT-SPI, XDG. One snapshot
per account generation shared by every window;
a lock toggle re-projects all windows
atomically — no window may keep rendering,
announcing or copying a real name/region from a
stale generation (fail-closed above). The
accessible `objectName` is a stable opaque row
key, never the resident UUID or name; selection
and focus are keyed by id and never move on
toggle. One polite AT-SPI announcement on
toggle (never assertive, never per-row). Strings
are localization keys only (`shell.rlva.*`); the
base catalogue must gain them before the Qt
mount ships — no English literals.

## Defects not copied

Per-surface anonymisation (leak through the one
forgotten surface); real name in accessible
name, window title or clipboard while the
visible label is gated; name-order/search-match
leak; English fallback literals; retroactive
transcript rewrite on lock toggle.

## Pending (honest)

Qt6/moc radar/chat/teleport mount, base `.so`
RLVa snapshot feed, base catalogue keys — U-66
contract only. arm64 full-suite CI pending;
#776 untouched. Queued: biometric
announce-once/localized reason, localization
guardrails, server-DM merge; IM/group
transcript, overhead nametags, ((OOC)) audit,
telemetry coordinates remainder.
