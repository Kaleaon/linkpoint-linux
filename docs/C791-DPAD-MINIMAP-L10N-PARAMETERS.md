# C791 — D-pad forward/back + minimap waypoint l10n (Linux parameters)

Origin: Android `2a53c48f` "i18n(world): localize D-pad
forward/back and minimap waypoint label"
(`037a55b8..2a53c48f`, 1c/12f exact via PAT compare).
Apple `7fac71a8..a1bd2816` is 1c/2f Torso es/it cognate
allowlist — already mirrored in c790, nothing new.

Android exact: the movement D-pad's Forward/Back buttons
hardcoded English contentDescriptions while left/right
already used localized keys; they now reuse
`world_touch_joystick_action_forward`/`_backward` (no new
keys), step signs +1/−1 and testTags `world_move_forward`/
`world_move_back` unchanged. The minimap tap-to-walk
waypoint label "Mini-Map" gets the one new key
`world_minimap_waypoint_label` in all 11 locales (sorted),
hoisted once in `WorldMinimapHud` composable scope and
passed to `startWalkToWaypoint(x, y, z=null, label)` only
while CONNECTED; long-press teleport stays a distinct
gesture, never a waypoint walk. The forward/backward keys
already exist in the Linux c511 press-hold joystick
catalogue; the gap was the D-pad button binding and the
waypoint key (grep-verified absent).

Linux translation (Qt6 desktop, mouse+keyboard,
multi-window, Filament Vulkan over base linuxX64/
linuxArm64 C ABI; desktop has no touch D-pad by default —
the contract binds the keyboard/mouse movement-pad
buttons and the minimap dock's click-to-walk):

- D-C791-1: exactly 3 KEYs — forward/backward REUSED (not
  re-minted) plus the one new
  `world_minimap_waypoint_label`; KEY-only, no English
  Forward/Back/Mini-Map literal in the shell; 11 locales
  for the new key; stable objectNames `world_move_forward`
  / `world_move_back` and step signs +1/−1 never localize.
- D-C791-2: caller-resolved text, trimmed; an empty
  resolution (missing locale) shows the KEY itself, never
  silently English; out-of-range action invalid; the
  waypoint action is not a D-pad button and vice versa
  (no cross-binding).
- D-C791-3: D-pad button plan {label, stable objectName,
  step sign} for forward/backward only. Minimap
  click-to-walk: waypoint label hoisted/captured ONCE per
  minimap dock (not re-resolved per click); a click walks
  only while connected, z stays null (altitude never
  invented); long-press/right-click teleport is distinct
  and never walks; disconnected clicks never walk.
- D-C791-4: Qt `objectName` + KEY only, polite AT-SPI, no
  focus steal, arrow-key pad; counters per reason
  (ok/invalid/disconnected); teardown clears and refuses.

Defects not copied: hardcoded English Forward/Back/
Mini-Map, minting duplicate forward/backward keys,
localizing testTags/objectNames/step signs, English
fallback masking a missing locale, per-click label
re-resolution, walking while disconnected, long-press
teleport labelled as a waypoint walk, inventing a z
altitude.

Pending (honest): Qt6/moc movement-pad + minimap dock
mount and base .so movement/minimap feed U-66
contract-only; arm64 full suite CI pending; #776
untouched. Queued: NoCapability cache-eviction, cubemap
GGX 526f6474, MCP clipboard l10n, Apple MCP modal
95451d90, AccessibleTextField 35e24c51, Notecard CRLF
db9c8a25, stale-swimming 11fbea72, PiP l10n 6313d525,
shape-persisted 325a6ca6.
