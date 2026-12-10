# C417 — CinematicLook core contract (Linux parameters)

Mirror cycle 417 (Dec 10, 2026). Target: Android
`087c87c7828c103804ec9d6898d4cdfacf542079` CinematicLook
core contract (the parent of cycle 416's `b3e3f113`),
contract values as briefed by the mirror coordinator.
Linux translation only — C++/Qt 6 desktop parameters,
Filament on Vulkan. Contract in
`include/linkpoint_base.h` (cycle-417 section), pure
resolvers computed for real by
`tools/linkpoint_base_stub.cpp`, checked by
`tools/cinematic_look_harness.cpp` (161 checks).

## The contract

### PhotoLookFilter presets

Exposure and temperature are offsets; contrast and
saturation are multipliers (D-C417-2). NEUTRAL is the
identity preset.

| Filter | Label | Exposure | Contrast | Saturation | Temperature |
|---|---|---|---|---|---|
| NEUTRAL | Neutral | 0 | 1 | 1 | 0 |
| GOLDEN_FILM | Golden Film | 0.12 | 1.08 | 1.14 | 0.26 |
| NOIR | Noir B&W | 0.05 | 1.32 | 0.04 | −0.05 |
| CYBER_NEON | Cyber Neon | 0.08 | 1.20 | 1.38 | −0.18 |
| PASTEL_DREAM | Pastel Dream | 0.22 | 0.90 | 0.86 | 0.10 |
| ARCTIC_FROST | Arctic Frost | 0.06 | 1.06 | 0.88 | −0.34 |

### ToneMapperCurve

NEUTRAL / ACES / FILMIC / LINEAR, in that ordinal order.
No display strings were part of this contract; the name
resolver returns the trunk enum names (D-C417-5).

### StudioBackdropMode

| Mode | Enabled | RGB |
|---|---|---|
| WORLD | false | 0, 0, 0 |
| STUDIO_BLACK | true | 0.02, 0.02, 0.03 |
| STUDIO_WHITE | true | 0.96, 0.96, 0.98 |
| CHROMA_GREEN | true | 0.02, 0.78, 0.14 |
| SOFT_SLATE | true | 0.14, 0.17, 0.22 |

The backdrop takes effect only when the subject is
isolated: `backdrop_active = isolate_subject &&
backdrop.enabled` (D-C417-3). Isolating onto WORLD
resolves inactive; the resolved colour is always
reported so the panel can preview it.

### Defaults

Neutral filter, Neutral curve, exposure 0, contrast 1,
saturation 1, temperature 0, depth of field off, focus
4.0 m, f/2.8, isolate off, WORLD backdrop — the identity
look, nothing active.

### Resolve

`lp_cinematic_look_resolve` folds preset + manual
values (offsets add, multipliers multiply), then clamps:

- exposure ±2.5, contrast 0.4–2, saturation 0–2,
  temperature ±1
- focus distance 0.5–120 m, f-stop 1.4–16
- CoC scale = `clamp(2.8 / f_stop, 0.18, 2.2)` — 1.0 at
  f/2.8, 2.0 at f/1.4, floored at 0.18 from about f/15.6.
  Always resolved; the shell applies it only when depth
  of field is active (D-C417-4).
- `grade_active`: any effective delta strictly greater
  than 0.02 (`|exposure|`, `|contrast−1|`,
  `|saturation−1|`, `|temperature|`). Exactly 0.02 is
  not active.
- `look_active`: grade active, or a non-NEUTRAL curve,
  or depth of field on, or an active backdrop.
- Out-of-range filter/curve/backdrop and NULL pointers
  are `LP_INVALID_ARGUMENT`; label/name resolvers return
  NULL out of range. NaN manual values resolve as that
  field's default (D-C417-5).

Pure resolvers only — no session or persistence verb
(D-C417-1); the shell owns the persisted look and the
renderer feed.

## Qt 6 consumption (Linux parameters)

- The photo-studio panel is Qt widgets in a resizable
  desktop window: combo boxes for filter (verbatim
  labels above), curve, and backdrop; sliders or spin
  boxes for exposure/contrast/saturation/temperature,
  focus distance, and f-stop, bounded by the clamp
  constants; check boxes for depth of field and isolate
  subject. All mouse- and keyboard-operable. No keyboard
  shortcut is pinned — none is in the contract; shell
  chrome is design-gated (D-C417-6).
- The resolved grade feeds Filament post-processing on
  Vulkan (tone mapping curve, colour grade, depth of
  field with the resolved focus/CoC); an active backdrop
  replaces the world behind the isolated subject with
  the resolved RGB. None of that renderer wiring is
  declared here — this cycle is the contract, not the
  Filament call sites.
- Persistence: XDG config (`~/.config/linkpoint/`),
  seeded from `lp_cinematic_look_default` on first run.

## Deliberately not mirrored

- Any Filament material/post-processing symbol or
  renderer call site (D-C417-1).
- Curve/backdrop display strings (not in the contract;
  enum names only, D-C417-5).
- A keyboard shortcut or menu entry (none in the
  contract, D-C417-6).
- Photo capture/export behaviour — this is the look
  contract only.

## Verification

`tools/cinematic_look_harness.cpp` transcribes the
preset/backdrop tables, defaults, composition, clamps,
CoC scale, strict 0.02 thresholds, backdrop isolation
rule, NaN and invalid-argument handling; see
`docs/VERIFICATION.md` cycle-417 record. No Qt 6 build,
no Filament compile, no live leg on this VM.
