# C625 — Session modal coordinator + profile load state + SLurl alert (Linux parameters)

Mirror cycle 625. Origin: Apple `3d3e1211..87da9e78` = 1 commit
`87da9e7840b4` (1 file +3/-4, exact via PAT compare), test-only:
`SessionModalCoordinatorTests` — `openMyProfile` targets carry
`loadState .loading` (uncached initial state) not the target
default `.pendingBaseVerb`, and the SLurl alert title needle is
the localized `teleportToSlurlTitle` key.

Linux audit: the underlying contract was absent — no modal
coordinator, no resident-profile target/load-state, no pending
transition, no teleport-to-SLurl i18n key; SLurl confirm existed
only as a chat `LinkAction` enum. Landed
`include/linkpoint_linux/SessionModalCoordinator.h`.

## Decisions

- **D-C625-1 — target default vs opened state.** A bare
  `ResidentProfileTarget` defaults to `PendingBaseVerb`; opening
  an uncached profile is `Loading` immediately, cached is
  `Loaded`. Equality includes load state, so a default target
  never equals an opened one. Empty id refused, no modal change.
- **D-C625-2 — dismiss-then-present transition.** From the
  account hub, opening My Profile dismisses the hub first
  (active = None, profile in `pendingTransition`); only
  `completeDismissal()` presents it. From no modal / More hub it
  presents directly, pending empty. Latest open wins while
  pending; `sessionEnded()` drops active/pending/target/SLurl
  so nothing resurrects after logout or account switch.
- **D-C625-3 — SLurl alert separate + localized.** The alert
  never replaces the active modal, never attaches to header
  actions, and its title is the key
  `shell.app_shell.teleport_to_slurl_title`, never hardcoded
  English (key enters the i18n catalogue before Qt wiring).
  Request shows it; only explicit confirm yields the teleport
  destination; dismiss yields none; latest link wins.
- **D-C625-4 — Qt parameters.** Hub/profile are main-window
  `QDialog`s (c582 modal), Esc dismisses/cancels pending, focus
  returns to invoker, AT-SPI dialog role. SLurl alert is a
  separate dialog with Cancel as default button — a chat click
  plus Enter must not teleport. No XDG persistence of modal state.
- **D-C625-5 — defects not copied.** No source-substring needles;
  semantics pinned instead. No teleport verb from request/dismiss.

## Pending (honest)

Qt build pending (no Qt 6 on this VM): QDialog/QMessageBox wiring
and the i18n catalogue entry are contract-only. Base linux `.so`
(U-66) pending: `lp_c625_sessionmodal_*` is a labelled stub
contract, not a linked base export. No protocol behaviour invented.
