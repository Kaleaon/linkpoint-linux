# C571 — Shared async state & feedback (Android PR #523)

Mirror cycle 571. Origin: Android PR #523, merge
`cdd4c49b827b36de0bc9eb12e39d4ef19d948291`, head
`3612085783249fe6111411d1478d9dca66598659`, base
`b82e115fe5a11106490effda0662b927f4b1ba24` (25 files, +1705/−515).
Contract: `include/linkpoint_linux/AsyncState.h` (D-C571-1..8),
harness `tools/async_state_harness.cpp`, C571 ABI + stub.
Qt6/base linux .so wiring is U-66 pending — contract-only, labelled.
Credits: c567 SharedStateParity, c555/c556 polite announcer,
c433 search waiter, c473/c499 inventory guards, c562 give path.

## What mirrors

- **D1 state families.** `AsyncLoadState` Idle/Loading/Loaded/
  Empty/TimedOut/Error and `AsyncActionFeedback`
  Idle/Running/Success/Error. Failure/timeout never read as Empty;
  failed actions never read as Success or silence. Message
  resolution: trimmed primary → trimmed override → fallback.
- **D2 grid search.** `hasSearched`/`timedOut` explicit (default
  false); 8000 ms timeout marks `timedOut` only while still
  searching the same query; Dir* replies clear it; all six tabs
  resolve through the container with Retry re-running the search.
- **D3 profile tabs.** About/Picks/Classifieds/Notes each own a
  load state; failed loads never cache as Empty (re-entry retries);
  cancellation rethrown, never Error; Retry in-container.
- **D4 voice.** Mute-all/unmute-all and IM voice-call start (both
  permission-callback and click paths): empty catches replaced by
  Error banner + Dismiss.
- **D5 inventory.** Properties save failure keeps the sheet open
  with inline Error; attach (3 call sites) and take-off check
  their boolean — false is a named-item Error.
- **D6 Build Studio Copy & Wear.** Running/Success/Error tracked
  per stage: folder create, folder refresh, wear.
- **D7 AO pickers.** Animation/notecard folder fetches: Error +
  Retry instead of silent catches; cancellation → Idle.
- **D8 presentation + i18n.** Container (idle/loading/content/
  empty/failure-card) and inline banner (hidden/running/card),
  polite live-region announcements, ≥48 px Retry/Dismiss targets,
  schedule/error/check icons, 19 new strings × 9 locales.

## Linux parameters (translation, not copy)

Qt6 widgets in resizable windows/dialogs, not Compose sheets:
failure card = `QFrame` with error palette roles, actions are real
`QPushButton`s (Tab-reachable, Enter activates, Esc dismisses),
spinner = `QProgressBar` busy mode + label. TalkBack polite live
region → pre-existing AT-SPI live region (polite, atomic; never a
fresh region per state — c555/c556 rule). Compose `testTag` →
`objectName` (`<prefix>_<state>`, `<prefix>_retry`). Strings go to
the U-63 `.ts` catalogue under the same keys. Cancellation maps to
`QFuture`/worker-thread cancel: no state change, never Error.

## Defects in origin, not copied

- Grid resolver let non-empty (stale) items mask a timeout, and
  could surface another tab's items as Loaded; here tab mismatch
  is Idle and timeout wins with a `staleItems` flag.
- Inventory-picker resolver collapsed Idle to Empty before any
  fetch ran; Idle stays Idle here.
- Message fallback was returned untrimmed and could render a blank
  banner; fallback is trimmed and all-blank resolves to the
  catalogue default key.
- PR text says "all 5 Dir*Reply handlers"; the diff clears
  `timedOut` in six (places/land/people/events/groups/classifieds)
  — six is the contract.

## Pending

Qt6 container/banner widgets + AT-SPI proof, base linux .so live
grid/profile/voice legs (U-66), `.ts` catalogue entries for the 19
keys. Camera-bookmark and Linux #549 (c557) still owed separately.
