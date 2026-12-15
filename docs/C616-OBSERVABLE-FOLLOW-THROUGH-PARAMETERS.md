# C616 — @Observable follow-through (Linux parameters)

Mirror cycle 616. Follow-through on c615 (Apple PR #192
@Observable migration): live-wire the Q_PROPERTY contract
into real Qt entry points, audit for ignored-but-UI-read
stale equivalents and missing equality suppression, fix
real defects. Qt6/moc compile + base linux `.so` U-66
pending — contract + source wiring only, labelled.

## Audit findings (all real, all fixed)

1. **Declared but unbound NOTIFY.** Nothing connected to
   `loggedInChanged`/`displayNameChanged`; `main.cpp`
   read a coarse `loginSucceeded` snapshot for the title.
   Title went stale on logout (name retained), on any
   name change, and on language swap (retitle dropped
   the name). Now: title binds `displayNameChanged`,
   status bar + world-tools dock bind `loggedInChanged`,
   language retitle preserves the bound name.
2. **LoginDialog busy/error were ignored UI-read state**
   (plain widget mutation, no property/NOTIFY/guard).
   Worse: `busy` was never reset on success, so the
   dialog re-shown on logout could never log in again;
   the password was never cleared despite the comment;
   `clearError()` hid the label but left stale text.
   Now `busy`/`errorMessage` Q_PROPERTYs, equality-
   guarded; success/failure clear password; success and
   logout reset busy; `clearError` clears text + NOTIFY.
3. **WorldToolsPanel setters had no equality
   suppression** and its UI-read state (probe pending,
   capability count, result count) was unexposed.
   Now three Q_PROPERTYs (counts computed, payloads
   stay internal/ignored); `setCapabilities` compares
   all 12 caps, `setAreaEntries` compares every entry
   field — equal feeds neither rebuild nor notify.
4. **LanguageSettingsDialog `selectedTag`** was UI-read
   (checked row) but unexposed, and activation never
   updated it — a reopened dialog checked the stale row.
   Now a ReadWrite (Bindable-case) Q_PROPERTY, guarded;
   activation updates it before emitting.
5. **`SessionInfo::displayName()`** returned `" "` for
   empty names, defeating the empty check in the
   equality guard/title binding. Empty parts now yield
   an empty/single name.

## Contract (D-C616-1..3, ObservableMigration.h)

- A declared Q_PROPERTY with no live reader binding is
  the Qt spelling of `@ObservationIgnored` UI-read
  state; `bindingAuditOk` requires every observed
  property to name a reader.
- Actual inventory claimed == actual: 8 properties
  (2 SessionController, 2 LoginDialog, 3
  WorldToolsPanel, 1 LanguageSettingsDialog), all
  UI-read, NOTIFY, equality-guarded. Internal members
  (device id, platform version, raw SessionInfo, widget
  pointers, caps/entries payloads, systemTag) stay
  ignored with no property.
- Setter suppression: equal value = no write, no
  NOTIFY, no refresh/rebuild; changed = one NOTIFY.

## Catch-up

Qt6/moc compile proof and base `.so` link (U-66);
ViewportHost observable state when the Filament
surface lands; QML bindings if/when a QML surface
exists (widgets connect in C++ today).
