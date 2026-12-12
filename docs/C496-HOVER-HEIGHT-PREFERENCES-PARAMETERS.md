# C496 — Hover height via AgentPreferences (PR #232)

Mirror cycle 496 (Linux). Android PR #232 merge
`cc6ee392aafa783547a319293287aef23583a353` (head `0ea57787`,
base `5bdff57c`, 15 files +346/-241). Genuine feature; no
fall-through to #268 or camera-bookmark taken.

Credits: c488 AppearanceWire (249-byte wire, Height idx25/id33,
AppearanceHover, AgentSetAppearance, default size), c486
ShapeEditor, c479 SsaShapeSave, WorldHudSlots/QuickPrefs hover
clamp. Only the #232 delta lands here.

- D-C496-1: byte 50 is Hair Sides (id 134), never hover; hover
  param id 11001/idx 248 is identity only. Pelvis responds
  solely to AppearanceHover hoverZ (finite, ±2 m rig clamp).
- D-C496-2: session clamp ±0.50 m, snap |v|<0.015 to 0, reset
  enabled iff |v|>0.004; non-finite input is invalid.
- D-C496-3: `AgentPreferences` cap, POST LLSD XML
  `{hover_height: <real>}`, 15 s timeout, only when sync +
  connected + cap present; local offset retained otherwise.
  Never mutates VisualParam bytes, never sends
  AgentSetAppearance for hover.
- D-C496-4: generation-token supersede, stale completions
  ignored, failure retains local, teardown cancels + clears.
- D-C496-5: actual bounding size (scene > computed > default
  0.45/0.6/1.75), finite and 0.01 < axis ≤ 20.
- D-C496-6: server-params latch (authoritative non-empty only)
  actually gates grid sync; clean-editor adoption only;
  normalize to exactly 249 bytes.

Defects not copied: PR-body 254-param/gating claims vs actual
249/dead flag, mutable transmitted table, per-tick POST with
swallowed failures, unguarded NaN/huge scale, adoption
clobbering unsaved edits, >249 payloads preserved.

Contract-only: Qt6 appearance-dock wiring, base linux .so,
and live AgentPreferences leg are pending, not claimed.
