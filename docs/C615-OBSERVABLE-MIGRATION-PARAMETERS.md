# C615 — @Observable migration (Linux parameters)

Mirror cycle 615. Origin: Apple PR #192 "Complete
single-pass migration to @Observable", merge `82939aea`,
head `c1d36f9c`, base `a0cf949e`, 31 files +189/-173
(PAT `gh.py` pulls/192+files, GH_LIMIT=1000000).

## Contract translated (not Swift copied)

| Apple | Linux Qt6 |
|---|---|
| `@Observable` store | `QObject` + `Q_PROPERTY(READ/NOTIFY)` |
| `@Published` | observed property, `private(set)` = no WRITE |
| `@ObservationIgnored` | plain member, no property/signal |
| fine-grained tracking | per-property NOTIFY; only readers of the changed property invalidate |
| `@State` store | QObject-parent-owned, identity stable across view recreation |
| `@Environment(Type.self)` | explicit single-instance injection; missing provider = hard error |
| `@Bindable` `$x` | two-way binding only for ReadWrite properties a control writes |
| plain `var store` | borrowed pointer/reference, QPointer-guarded, never outlives owner |
| `@MainActor` store | GUI-thread mutation + NOTIFY; worker results queued |

Rules D-C615-1..8 in `ObservableMigration.h`: property
validity, fine-grained invalidation + equality guard +
batch coalescing (net no-op emits nothing), ignored
classification, identity/lifetime, threading/reentrancy/
destruction, migration audit, Linux store registry, plan
gate.

## Real Qt entry

`SessionController` gains `loggedIn` and `displayName`
Q_PROPERTYs with `loggedInChanged`/`displayNameChanged`,
equality-guarded in `setSession`/`logout` (GUI thread via
the existing QFutureWatcher continuation). Device id,
platform version and raw `SessionInfo` stay unexposed.
First Q_PROPERTYs in the shell (was: coarse event signals
only). Qt6/moc compile pending — no Qt6 on this VM;
labelled, not claimed. Base linux `.so` U-66 pending.

## Defects not copied

- `@ObservationIgnored` on UI-read state
  (`isSnapshotPreviewPresented`, `floatingStack`,
  `legacyStripIds`, `account`, `touchJoystickState`,
  `lastLocomotion`): views reading those silently stop
  updating. Here ignored + uiRead is invalid.
- Same-value assignment notifies under `@Observable`;
  Qt setters guard with `==` before emit.
- Claimed vs actual: body claims 17 stores incl.
  `NavigationCoordinator` (absent from the 31 files) and
  3 `@Bindable` sites; patch adds 15 `@Observable` and
  2 `@Bindable`. Audit requires claimed == actual.
- Source-substring test (`range(of: "final class
  CrtEffectsPreference {")`): token scan here strips
  comments/strings and counts code tokens only.
- Shared singleton as plain `var crtEffects =
  .shared` with no identity rule: shared stores must
  not be recreated per view.

## Catch-up

Migrate remaining Linux stores (LoginDialog form state,
WorldToolsPanel, LanguageSettingsDialog, ViewportHost)
to Q_PROPERTYs; bind status bar to `loggedInChanged`;
Qt6 build proof; base `.so` link.
