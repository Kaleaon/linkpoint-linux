# C613 — Social / profile / contacts / llTextBox (Linux parameters)

Mirror cycle 613 (Dec 15, 2026). Apple PR #207 origin
`722483d7fde621ec9c90093aa392aa71e04b7cf3` (16 files; PR merged
`2c8cad21`, head `ec5e7604`). Linux head before: `1dce9119`.

## Contract (D-C613-1..9, in SocialProfileContacts.h)

- Gateway tri-state Live/Unsupported/Failed for 8 verbs
  (fetch/update profile, friend add/remove, offer teleport,
  mute list/mute/unmute); no session = Failed, pending base =
  Unsupported, never fabricated bio. AgentProfile cap absent =
  Unsupported vs invalid cap URL = Failed.
- Nil UUID is canonical unresolved; id verbs refused, refresh
  no-op, nil image/snapshot/insignia absent.
- Profile details (bio/FL bio/born/partner/URL/images/picks/
  groups/allowPublish), load states, late fetch only for the
  single canonical target, No-Asset-Fetch honoured.
- AgentProfile LLSD XML codec, exact escaping.
- Contacts merger: UUID match first, unambiguous name fallback,
  notes/SLurl preserved, friends>locals, online first, name/id
  sort, query over name/UUID/notes/SLurl.
- Action gating: invalid none; self Edit+Copy; other Message/
  Copy/Add-or-Remove/Pay (two-step)/Offer/Mute-or-Unmute.
- Social state mutates only on Live; mute sync replaces set.
- llTextBox: non-text-box/empty/>254 UTF-8 bytes refused and
  stays queued; valid Sent + dequeue (Low 191 wire already
  Linux parity since c37 — outcome mapping only).

## Linux translation

`SessionController::openResidentProfile` → `residentProfileNotice`
→ main status bar (plain text, focus never stolen). Desktop
profile is a resizable non-modal window, contacts a dockable
panel, keyboard-first, local contacts under XDG config — not a
phone sheet. C613 ABI + stub, harness, CMake.

## Defects not copied

Ambiguous name-only merge first-wins; nil-UUID gateway verbs;
pending reasons conflating session/base (kind carries truth);
codec control-char/length sanitisation left to caller (pinned);
duplicate friend rows not deduped (pinned); allowPublish
default-true (explicit here).

## Pending / catch-up

Qt6/AT-SPI compile + base linux .so (U-66) pending — contract
+ Qt entry only, no live verb claimed. Live profile/contacts/
mute feed, profile window + contacts panel widgets, XDG local
contacts store, and AgentProfile PUT transport remain follow-up.
