# C470 — SystemDialog sheet host / CSUB registry (PR #236)

Mirror cycle 470 (Dec 11, 2026). Android PR #236 merge
`5fd69719fed396514aae5faebf14b782e68410cf` (head
`083a8e6f91df8ed906036fd533dda643af3e9c52`, parent
`12da24078d287e784c330c917ec89c7eb607b2d7`), 13 files
+1957/-153, read exact via PAT route (gh.py GET,
GH_LIMIT=1000000, uppercase): ViewerHost +104/-1,
BuildStudioSheet +36/-26, ChatScreen +60/-58,
NotificationCenterUi +40/-1, OutfitsAppearanceScreen
+24/-21, PeopleScreens +62/-19, Root +102/-25,
SystemDialogSheetHost +1031 (new), WorldScreen +15,
ThemedSegmentedSubViewBar +213 (new), strings_social
+13, SystemDialogAndCsubTest +254 (new),
AccessibleControlsTest +3/-2.

## Android contract (exact)

- `RegionRestartAlertDetector`: SIMULATOR_ALERT only;
  lowercase `title + " " + body` contains any of 12
  patterns (region restart / region is restarting /
  region will restart / simulator is restarting /
  simulator will restart / will restart in /
  restarting in / restart for maintenance / shutting
  down / shut down in / going down for / rolling
  restart).
- `SystemDialogMoment` priorities 0..7: caution script
  permission, region restart, teleport offer, payment,
  inventory/social offer, script permission, simulator
  alert, script dialog. `SystemDialogQueueBuilder`:
  caution + restart (UNREAD simulator alerts matching
  detector) + payment always surface, bypassing DND and
  zen; teleport lures/requests, other offers, standard
  permissions, general alerts, dialogs only when
  `!doNotDisturb && !isZen`; stable sort by priority.
  Host renders first only; caution -> existing
  ScriptCautionModal, payment -> LindenPaymentModal
  seam, rest -> sheet. Root mounts host BottomCenter
  (isZen passed), AutoPilot chip TopCenter when
  `!isZen && tab != PEOPLE`; inline OffersBanner /
  ScriptPermissionBanner / ScriptDialogCard removed;
  movableContentOf viewport kept (sheet never shrinks
  the Filament viewport).
- Sheet container: max 560x420dp, scroll, pad 16/14,
  spacing 10, top corners `max(16, cornerLarge)`,
  1.5dp accent border (primary urgent / secondary),
  tonal 8 / shadow 12, category uppercase 0.8sp Bold,
  queue badge `1 OF %1$d` when queueSize > 1, CLOSE
  min-height 48. Tags system_dialog_sheet_host /
  system_dialog_queue_badge / system_dialog_close.
- Restart sheet: ESTATE MESSAGE / Warning / urgent /
  assertive announcement `Estate message: <headline>.
  <body>`, headline fallback "Region restart warning",
  TELEPORT HOME (teleportHome + dismiss) / STAY /
  DISMISS (dismiss only); notification-center card
  mirrors with notif_region_restart_* tags.
- Simulator sheet: OBJECT ALERT vs SIMULATOR ALERT by
  senderIsObject, urgent = modal, polite live region,
  subtitle + body + dismiss.
- Offer sheet: category/icon per kind (TELEPORT LURE /
  TELEPORT REQUEST urgent Place, FRIENDSHIP OFFER /
  GROUP INVITATION Groups, OBJECT/INVENTORY OFFER
  Inventory2), polite, close = decline. Sender hidden
  as "A resident" under RLVa hide-names except
  inventory offers; blank sender em dash. Lure blocked
  by RLVa @tplure disables accept with exact string.
  Block button only for non-group, non-zero, non-self
  sender (decline + mute, isObject = task offer).
  Accept labels Teleport / Send Teleport / Accept /
  Join Group / Pay L$<fee> & Join; fee badge exact;
  group text maxLines 3.
- Script permission sheet: SCRIPT PERMISSION / Security,
  fallbacks "Scripted Object" / "Unknown", assertive
  announcement, close = deny, Deny/Grant with content
  descriptions.
- Script dialog sheet: SCRIPT DIALOG / SCRIPT TEXT BOX,
  Terminal, close = dismiss; textbox single-line, IME
  Send + Submit enabled only when non-empty, typed text
  clears only on successful answer; visible buttons;
  Block/Unblock object (id or BY_NAME mute) and owner
  (non-zero, non-self) + Ignore.
- AutoPilotFloatingChip: hidden Idle; "Following <name>
  · <d.1f> m" / "Walking to <label> · <d.1f> m";
  pad 12/8, max 420, circle, alpha 0.94, border primary
  0.55, tonal/shadow 6, icon 18, stop tonal min-height
  48; tags autopilot_status_banner / autopilot_stop_button.
- CSUB registry (ViewerHost): SubViewEntry(id, label,
  shortLabel = label, code = ""); 7 screens / 20 entries
  exact in SystemDialog.h (CHAT local/im/group, PEOPLE
  all/online/offline, RADAR nearby/friends, MAP
  region/landmarks, WORLD cam/gfx, OUTFITS
  outfits/shape, BUILD create/object/permissions/shape/
  texture/contents, with shortLabels and 01.. codes).
  Keys uppercased; unknown screen entries empty;
  unknown id for known screen ignored; unknown screen
  select stored; same-value no-op; active falls back
  to first entry / empty; reset = first-entry defaults.
  Host owns `subViews`, reset at 3 teardown sites.
- ThemedSegmentedSubViewBar: empty hidden; hidden on
  LCARS_SPLIT_FRAME by default (LCARS spine segments
  instead); scrollable default entries > 3; container /
  segment shape, container color, border and active-bg
  tables per all 17 NavChrome (exact in header; segment
  RoundedSmall where container RoundedMedium); selected
  extra 1dp primary border only TOP_PIVOT /
  BOTTOM_EDITORIAL; inactive fg WCAG-AA ensured; pad
  8/4, row pad 4 spacing 4, item pad 10/6 spacing 6,
  min-height 48, scroll min-width 64 else equal weight,
  badge when count > 0, uppercase + 0.8sp when
  uppercaseHeaders, Bold selected / Medium otherwise,
  1-line ellipsis, Role.Tab, default tag
  subview_tab_<id>, bar tag themed_segmented_subview_bar.
- LCARS spine: key OUTFITS (MORE+OUTFITS) / BUILD
  (WORLD+BUILD_STUDIO) / else tab name; indent 10,
  spacing 3, min 48x48, corners 2/2/14/14, pad 6/4,
  shortLabel uppercase 9sp Black + code; tags
  lcars_subview_group_<key> / lcars_subview_<key>_<id>.
- Wiring: Chat (labels/badges/tags chat_tab_*, target
  -> im, groupTarget -> group, requestedMode coerced
  0..2, local select marks read), People (people_tab_*,
  online/offline filter + exact empty texts), Radar
  (radar_tab_*, friends filter), Outfits
  (outfits_tab_outfits/shape), Build (entries rebuilt
  from availableTabs, scrollable = true, build_tab_*,
  initialTab fallback first), World (gfx <->
  QUICK_PREFS tool sync). 13 new strings exact.

## Linux desktop translation (never Android copy)

- D-C470-1 Queue/detector/moments land Qt-free in
  `include/linkpoint_linux/SystemDialog.h` as value
  logic over ids; the future Qt host is a non-modal
  bottom dock panel (QDockWidget) in the main window
  that never resizes the Filament viewport, with
  multi-window detach allowed; only the queue head
  shows, queue counter preserved.
- D-C470-2 Close semantics per moment are preserved
  exactly (decline / deny / dismiss); desktop Esc and
  the CLOSE button both route to that same action,
  never a silent dismiss where Android declines/denies.
  Focus order header -> content -> actions, keyboard
  reachable, AT-SPI live regions polite/assertive as
  pinned.
- D-C470-3 CSUB registry is a plain value object owned
  by the session controller; reset on disconnect /
  logout / session reset. Segmented bar translates to
  a QTabBar-style exclusive QToolButton group (mouse +
  arrow keys, Role.Tab -> accessible tab role), shape /
  color / border tables consumed as QPalette roles +
  stylesheet radii, LCARS spine as indented tree rows.
- D-C470-4 AutoPilot chip is a floating status pill
  overlay (top-center, hidden in zen / People), stop
  action keyboard reachable; never compresses viewport.
- D-C470-5 No Qt dialog/tab/shell surface exists in
  src/ yet (main / LoginDialog / SessionController
  only) and no Qt6 on this VM — contract-only,
  labelled honestly; C470 pure C ABI + stub delegation
  proves signatures only.
- D-C470-6 Credits cycle-468 ShellChrome Chrome ids
  (1..17) and the notification_center / script_dialogs
  record models — not duplicated. Base untouched
  (U-67 in flight); registry/queue are base candidates.

## Verification

tools/system_dialog_harness.cpp; see
docs/VERIFICATION.md cycle 470 for counts.
