# C626 — Profile load state unavailable when disconnected (Linux parameters)

Mirror cycle 626. Origin: Apple `a3f3a2ff..5afa436e` = 1 commit
`5afa436e777e21e2a74fd3a9386b850f806eac71` (1 file +2/-2, exact
via PAT compare), test-only: `openMyProfile` loadState pinned to
`.unavailable("Not connected to Second Life.")` when disconnected,
correcting the c625 `.loading` pin (which holds only with an
active session). Production `SocialChatStore.openProfile` at
`5afa436e` verified as the source of truth.

Linux audit: c625's coordinator always opened `Loading`/`Loaded`
with no connection input, no `Unavailable` state, no fetch gate,
and empty-id kept the account hub (Apple dismisses it). Extended
`include/linkpoint_linux/SessionModalCoordinator.h`; c625 contract
otherwise credited, not duplicated.

## Decisions

- **D-C626-1 — explicit connected input, reason as key.**
  `openMyProfile(id, name, cached, connected)` has no defaults: a
  caller that forgets session state must not silently get
  `Loading`. `Unavailable` carries reason key
  `profile.load_state.not_connected` (catalogue text "Not
  connected to Second Life."), never hardcoded English in the
  target. Equality includes state, reason key, cached flag.
- **D-C626-2 — precedence + fetch gate.** Disconnected
  `Unavailable` beats cached `Loaded` (cached details retained,
  flagged `hasCachedDetails`); connected is cached `Loaded` /
  uncached `Loading`. `lastProfileFetchIssued()` is true only
  when connected and opened — no profile fetch while offline.
  Each open attempt bumps `fetchGeneration()` (prior fetch
  cancelled, mirroring Apple's task cancellation).
- **D-C626-3 — empty id.** No target; the account hub is
  dismissed, other modals untouched (Apple-exact); stored target
  and pending transition are cleared. Defect not copied: Apple
  leaves a stale `profileTarget` its coordinator would present;
  Linux fails closed. Empty display name falls back to
  "Resident" (Apple-exact).
- **D-C626-4 — Qt parameters.** The profile `QDialog` shows the
  reason via `lpTr(reasonKey)` with AT-SPI alert role and no
  spinner — never `Loading` while offline; retry affordance only
  after reconnect. No XDG persistence of modal/load state.
- **D-C626-5 — defects not copied.** Apple's hardcoded English
  reason/fallback (key here; fallback enters the catalogue before
  Qt wiring); the `.loading`→`.unavailable` pin flip within one
  cycle — both branches are pinned permanently here.

## Pending (honest)

Qt build pending (no Qt 6 on this VM): `QDialog` wiring and the
i18n catalogue entry are contract-only. Base linux `.so` (U-66)
pending: `lp_c626_sessionmodal_*` is a labelled stub contract,
not a linked base export. No protocol behaviour invented;
camera-bookmark and Linux #549 remain owed separately.
