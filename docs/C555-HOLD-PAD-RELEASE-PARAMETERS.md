# C555 — Planet hold pads: total release + polite live region (design D625)

Mirror cycle 555 (Linux). Design→app follow-up D625:
linkpoint-design commit `95bfa0a3`, DESIGN_LANGUAGE
Appendix C.7, ledger entry in the design-check state.
The design panel improved over Android PR #574 (landed
Linux c553, `ThemedGuardrails.h`); this cycle extends
that hold-pad part — no duplication of kPads/PadHold/
resolveMove/kActions. The parked eighteen-commit design
chain (live D309) was not touched or mirrored from.

## Contract (D625, exact)

- Values unchanged from #574: yaw ±0.03, pitch ±0.02,
  strafe/forward ±1, released axis exactly 0, 180 ms
  assistive pulse, Leave/Fly outlined, Jump filled.
- **Total release** — no pad sticks held. Per-pad:
  pointer up, pointer leave, pointer cancel, key up
  (key repeat ignored on both edges), pulse expiry.
  Global (all eight pads): window blur, focus loss,
  minimise, panel close, LEAVE, FLY, JUMP, dispose.
  A per-pad trigger clears **all** sources of that pad:
  pointer-leave while a key is down releases fully —
  the no-stick side wins over source independence on
  the release edge. Release invalidates the pulse
  generation, so a late timer expiry is a no-op and
  can never resurrect or re-release a pad (the #574
  finally-cancel race, not copied).
- **Polite atomic live region**: the status region is
  created with the panel, empty at birth, never created
  on first change. Each real transition replaces the
  whole status string (atomic) with `Held: <pad>` /
  `Released: <pad>`. Routine state is never assertive.
  Non-transitions (key repeat, redundant release, stale
  pulse expiry) never announce. Panel close/dispose
  release silently — the region is being torn down —
  but state is still released.
- **Every pad named + visible HELD sublabel**: accessible
  name from the label table (validated non-blank — the
  #574 blank-name defect is gated), pressed/checked
  state mirrors held, HELD sublabel shown iff held,
  never colour/glyph alone.
- **Labels in ONE table** (`kLabels`, 17 rows): pad
  names, Leave/Jump/Fly, Held/Released, HELD sublabel,
  announcement templates, panel title. Keys + English
  source strings only; no scattered hardcoded English.
  Pad rows must agree with c553 `kPads` (checked).

## Linux translation (Qt 6, mouse+keyboard desktop)

Pads are checkable `QPushButton`/`QToolButton` in the
owner window (Tab order = table order), AT-SPI name =
localised table label, checked state = held, HELD as a
second text line. Status region is a pre-created
`QLabel` plus a polite Qt accessible announcement
(`QAccessibleAnnouncementEvent` where available, else
the label's accessible-description update). Trigger
wiring: `mouseReleaseEvent` (up), `leaveEvent`,
grab loss / `QEvent::UngrabMouse` (cancel),
`keyReleaseEvent` (repeat ignored),
`QApplication::applicationStateChanged` + `focusOutEvent`
(blur/focus loss), `QEvent::WindowStateChange`
(minimised), `closeEvent`/hide (close), and the
LEAVE/FLY/JUMP handlers. No new XDG keys.

## Landed

`ThemedGuardrails.h` D-C555-1..8 section (label table +
gate, release-reason classification, announcer policy +
composition, `HoldPanel` state machine, presentation,
action-row and values re-pins, plan gate),
`tools/hold_pad_release_harness.cpp`, C555 ABI + stub,
CMake target, manifest/version/README pins.

## Pending (honest, not faked)

Qt 6 widget wiring and base linux `.so` link pending
U-66 — contract only, labelled as such. Live in-app
announcement behaviour (AT-SPI reader actually speaking
Held/Released) is unverified until the Qt shell runs.
Camera-bookmark still owed separately; not swallowed
by this chunk.
