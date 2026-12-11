# C456 — RLVa #RLV shared folders, gates, camera clamp, vision sphere (Linux parameters)

Mirror cycle 456 (Dec 11, 2026). Target: Android PR #114 RLVa,
merge `ed89d920`, feature commit
`ec4793eb2e0bc27dc6c1676d71b1fb5962c3d902` on `abbdd3dd`,
17 files +1417/-74, HEAD form at Android `5cec0993`
(RlvaEngine.kt re-read at HEAD: same gates/effects/sphere
semantics), read exact via the PAT route (`gh.py GET`,
`GH_LIMIT=1000000`, uppercase verbs). Core: RlvaEngine +470,
ViewerSession +185, CameraRig +44, tests +331/+97; app UI
gates across Info/Map/Notification/People/Phototools/Root/
SocialAndRlva/WorldActionSheet/WorldScreen + both renderers.

## Android semantics, exact

- **Effects**: `@findfolder:<criteria>=<channel>`,
  `@attach|attachover|attachall|attachallover:<path>=force`
  (recursive = attachall*, replaceExisting = attach/attachall),
  `@detach|detachall:<path>=force`. Non-force forms become
  restrictions, with attachover/attachall/attachallover mapped
  to `attach` and detachall mapped to `detach`. `force` is now
  case-insensitive for sit/unsit/tpto/setrot too.
- **Option normalization**: restriction keys use
  `normalizeOption` = trim, strip leading/trailing `/`,
  lowercase — so `@detach:/Outfits/=n` locks `outfits/formal`.
  `isRestricted` matches the bare behaviour or the exact
  `behaviour:option` key.
- **Exceptions**: `hasException(behaviour, option)` requires an
  explicit `@behaviour:option=add` key. `canAcceptTeleportLure`,
  `canSendIm`, `canReceiveIm` changed from "not restricted for
  this sender" to "globally free OR explicit exception" — a
  per-sender `=n` alone no longer implies everyone else passes
  when the global restriction is set, and vice versa.
- **New gates**: `canSetEnvironment` (`@setenv`);
  `canAttachSharedFolder`/`canDetachSharedFolder` walk every
  ancestor prefix of the folder path against exact
  `attach`/`sharedwear` resp. `detach`/`sharedunwear` keys,
  plus the global `sharedwear`/`sharedunwear` restriction;
  `isFolderLocked` is either. Disabled engine allows all.
- **Camera limits**: `minCameraDistanceMeters` from
  `@camdistmin:`/`@camzoommin:` (maximum of floors, `>= 0`);
  `maxCameraDistanceMeters` (`@camdistmax:`/`@camzoommax:`,
  minimum of caps) floor relaxed 0.25 → 0. CameraRig gains
  `min/maxDistanceLimit`, `effectiveMin/MaxDistance`
  (MIN 1.2, MAX 64, min clamped to max),
  `applyDistanceLimits`/`clampDistance` invoked from zoom,
  focus, preset, snap, reset, bookmark, `resolveMono`, and
  both renderers each frame (Filament + GLES). Zoom into
  mouselook is blocked while `minLimit > MIN`; zoom out of
  mouselook needs `hi > 0.05` and lands at 2.5 clamped.
  `copyFrom` carries the limits.
- **Vision sphere**: `RlvaVisionSphereState` (distMin 0,
  distMax 10, valueMin 0, valueMax 1, tint RGB, mode 0..2);
  `computeOverlayAlpha` lerps valueMin→valueMax over
  [distMin, distMax] (distMax at least distMin+0.01), clamped
  [0, 0.94], 0 when inactive. `@setsphere[:min/max|max]=n|add`
  activates (single value = distMax, floor 0.1), `=y|rem`
  releases that object; `setsphere_distmin/distmax/valuemin/
  valuemax/tint/mode` params apply on `force|n|add` only.
  Aggregation across objects: min distMin/distMax, max
  valueMin/valueMax, last tint/mode (map order — see D-C456-5).
  `@clear` and `@clear:<...sphere...>` drop sphere params;
  `releaseObject`/`clearAll` too. UI draws a radial-gradient
  vignette (center alpha 0.45×, edge max(alpha,0.25) capped
  0.94, radius 0.75×max dimension) beneath HUD/emergency
  controls, tag `rlva_vision_sphere_overlay`.
- **#RLV tree**: root is the `#RLV` folder (case-insensitive)
  directly under inventory root. Resolution is
  case-insensitive per segment and rejects dot-segments and
  dot-folders anywhere. Visible subfolders are non-blank,
  non-dot, alphabetical. `@getinv` replies comma-joined child
  names; `@getinvworn` replies `|<self>,<child>|<mask>,...`
  with a 2-digit mask (direct items, descendant items;
  0 none / 1 none worn / 2 some / 3 all) over wearable/
  attachable effective types 5/13/6/49, worn by item id or
  link target. `@findfolder` is BFS over visible folders,
  `&&`-separated lowercase keyword substrings of the relative
  path, dot subtrees excluded, `""` on no match.
  `collectSharedFolderItems` BFS-collects wearable items with
  their lowercase relative folder path, recursive on request.
- **Session**: `rlvaVisionSphere` StateFlow synced on enable/
  clear/command/logout; worn snapshot = worn wearables +
  session-attached ids + COF items and their link targets.
  Shared attach: per-folder lock check, linked-item resolve,
  wearable slots gated by add/remove-outfit layer rules,
  objects (types 6/49) rez with attachmentPt 0 (replace) or
  0x80 (over) gated by `canAddOutfit`; shared detach skips
  body parts, gates outfit removal / `canDetach`. `acceptOffer`
  refuses non-exempt lures ("Teleport lures are restricted by
  RLVa"); `touchObject` returns Boolean and refuses beyond
  `@fartouch` (+1e-3 tolerance; HUD points 31..38 and
  self-attached exempt; bare `@fartouch` = 1.5 m, minimum
  across objects); `teleportHome` needs both `@tploc` and
  `@tplm` free; set/clear fixed environment refused under
  `@setenv` ("Environment changes are restricted by RLVa").
  Attached ids tracked on attach/detach, cleared on logout.
- **UI gates**: inventory (`@showinv`) and world map
  (`@showworldmap`) show a locked placeholder that always
  keeps "Emergency Clear All Restrictions" and "Disable RLVa"
  reachable; `@shownames` renders "A resident" in offers,
  radar, action sheet; `@showloc` hides region name/coords
  ("Location hidden (RLVa)", "(—, —, —)"); `@tplure` disables
  offer accept ("Locked by RLVa" / "Blocked by RLVa
  (@tplure=n)"); `@fartouch` touch feedback ("Too far to
  touch (RLVa limit: %.1f m)" / "Touch blocked by RLVa");
  `@setenv` locks phototools EEP entry, presets and sun
  sliders; audit sheet lists the new flags. Every gate also
  requires the host `rlvaEnabled` toggle (opt-in).

## Linux translation (desktop mouse+keyboard parameters)

No Qt/session/inventory/renderer surface exists in `src/`
(main/LoginDialog/SessionController only), so this cycle lands
the exact logic Qt-free in `include/linkpoint_linux/
RlvaEngine.h` plus the C456 C ABI contract — **contract only,
Qt wiring not claimed**.

- **D-C456-1**: When the Qt shell grows inventory/map/radar/
  phototools dialogs, each checks the matching gate before
  rendering content and shows a locked panel whose Emergency
  Clear / Disable RLVa actions are never gated; offer banner
  accept is disabled (not hidden) under `@tplure`.
- **D-C456-2**: Mouse-pick touch and the object dialog check
  `touchAllowed` with the `@fartouch` limit before sending
  ObjectGrab; HUD/self-attached exemption identical.
- **D-C456-3**: The Filament/Vulkan camera applies
  `cameraLimits().clampDistance` every frame and on wheel
  zoom, preset and bookmark recall; mouselook entry/exit
  rules as Android. Vision sphere is a post-3D, pre-HUD
  vignette quad; emergency controls render above it.
- **D-C456-4**: Shared-folder attach/detach dispatch (rez/
  detach packets, COF/worn snapshot) is session/base work;
  the engine's collect + lock predicates are the contract it
  must call per item, in BFS order.
- **D-C456-5**: Android aggregates sphere tint/mode by
  ConcurrentHashMap iteration order (nondeterministic with
  multiple issuers); the Linux header uses ordered-map
  (object-id) order for determinism and flags the divergence
  rather than copying nondeterminism. Min/max aggregation is
  identical.
- **D-C456-6**: Base untouched (U-67) — the engine is a
  linkpoint-base commonMain candidate; the C456 ABI is the
  seam note. No protocol behaviour invented: command forms
  mirror Android/Firestorm RLVa exactly.

## Verification

`tools/rlva_engine_harness.cpp` replays Android's
RlvaSharedFolderAndVisionTest + RlvaUiGatesTest vectors
(sample #RLV tree, exact getinv/getinvworn strings, locks,
opt-in, exceptions, camera clamp, sphere alpha, clear
restore) plus C456 contract checks. Full-suite counts in
`docs/VERIFICATION.md` cycle 456 entry.

PENDING (honest, not faked): Qt6 build + dialog/offer/
phototools wiring, session shared attach/detach dispatch,
Filament camera/vignette wiring, live RLVa leg, base .so
link (contract only).
