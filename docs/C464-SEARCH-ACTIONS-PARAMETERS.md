# C464 — Parcel/event/group search actions + group modal (PR #118)

Target: Android PR #118 feature
`2c0aea4cd85c9b740b06e7dcfaaa337c1ebf2e4c` (5 files
+262/-38: ViewerHost +29, GridSearchScreen +121/-38,
ViewerSession +37, ProfileIntegrationTest +15,
SplashGestureSearchParcelTest +60), read exact via PAT
route (gh.py GET, GH_LIMIT=1000000, uppercase).

Credited, not duplicated: cycle-433 map/search/teleport
contract (`docs/C433-*`) — ParcelInfo/EventInfo/JoinGroup
wire (Low 54/179/343), directory models and coordinate
derivation, 8 s awaited parcel/event/join/group-profile
waiters, group-profile cache, search inspectors. No
grid-search Qt surface exists in `src/` (LoginDialog,
SessionController, main only), so this is a Qt-free exact
policy header; wiring is honestly pending.

## Landed

`include/linkpoint_linux/SearchActions.h`:

- Host-scope teleports (ViewerHost, new):
  `teleportByRegionHandle(handle,x,y,z,label="Map
  Destination")` early-returns on handle 0, else launches
  on the host scope; `teleportToParcel(parcelId)` launches
  on the host scope with no pre-check. Both survive the
  search dialog closing; failures are swallowed by
  `runCatching` (no status line).
- Place/event teleport rewired: dialog closes first, then
  handle → host by-handle, else non-blank simName → host
  by-name, else nothing. The pre-PR inline path set an
  error status on failure; that is gone, mirrored as-is
  (D-C464-5).
- `ViewerSession.teleportToParcel`: requireConnected
  precondition, RLVa `canTeleportLocation` gate BEFORE
  any ParcelInfoRequest (notice "Teleporting by location
  is restricted by RLVa"), 8 s ParcelInfo resolve (null →
  "Parcel details unavailable for teleport"), label
  `<name|simName> (<int x>, <int y>, <int z>)`, handle →
  by-handle, else simName → by-name true, else "Destination
  coordinates unavailable for <name>".
- `awaitGroupProfile` = pure alias of c433
  `requestGroupProfileAsync`.
- Group modal: subtitle drops role count ("N members ·
  Open enrollment|Invite only · Fee: L$X|Free"); header
  card (56 insignia + "<name> insignia" description,
  "Member title: <title|—>", "N roles · enrollment");
  CHARTER heading + charter/"No group charter provided.";
  scroll cap 320→360, spacing 8→12; fee banner only for
  non-member + open + fee>0, confirm/plain exact text,
  tertiary/primary icon tone, 18 icon, 12/8 padding,
  border alpha 0.7; Founder Profile button (hidden while
  fee confirmation pends or founder is null UUID; known
  name or "Founder"; closes dialog, clears confirmation,
  opens founder profile); join label "Join Group (L$X)" /
  "Join Group"; action row wraps (FlowRow, 8/8 spacing).
- Search result card action buttons 40→48 dp minimum;
  no 40 dp minimum remains (PR #118 source assertion).
- testTag/objectName contract (11 tags) + source-call
  contract (`requestParcelInfo(`, `requestEventInfo(`,
  `requestGroupProfileAsync(`); C464 pure C ABI + stub.

## Linux parameters (D-C464-1..6)

- D-C464-1: desktop translation — resizable QDialog /
  docked search panel, mouse + keyboard (Enter =
  Teleport/Join default, Esc = close); no touch sheet.
- D-C464-2: 48 dp minima become 48 logical px minimum
  button height in Qt; insignia 56, scroll cap 360 as
  initial geometry, user-resizable; action row wraps via
  a flow layout at narrow widths.
- D-C464-3: host-scope survival maps to launching the
  teleport on the session/controller object, never on
  the dialog — closing the QDialog must not cancel it.
- D-C464-4: palette roles for surface/border/tertiary/
  primary tones, no hardcoded hex colours; fee banner
  icon is a themed info icon with accessible text.
- D-C464-5: Android quirks mirrored as-is: swallowed
  host teleport failures (no error status), "1 members"
  subtitle grammar, label coordinate truncation.
- D-C464-6: RLVa gate ordering is contractual — no
  ParcelInfoRequest may be sent for a restricted
  location teleport.

Qt build pending; Qt search-dialog/teleport/group-modal
wiring pending; base .so link pending. Base untouched
(U-67).
