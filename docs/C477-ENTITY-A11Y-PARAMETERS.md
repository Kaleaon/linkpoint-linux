# C477 — Entity-qualified controls, status badges, radar markers (PR #182)

Android merge `97ce9b903bce4328a74f01fa5f96c7215f3e6da1` (parents
`e8b0e8345c960059c8ef5822f6d5e376d58d603c` +
`9709e37b1b4a511098914343d2b4bfbc29ad86e9`), 19 files +1342/-376,
read exact via PAT (`gh.py` GET, `GH_LIMIT=10000000`; the
`e8b0e834...d92d55df` compare truncated at 1000000 and was re-read).
Bounded chunk of that delta: PR #292 BoM/ARC cache, PR #235
design-token codegen, PR #304 SSA shape save/bake and PR #259
AISv3 batch/COF are queued for later cycles.

Qt-free contract: `include/linkpoint_linux/EntityA11y.h`
(D-C477-1..6), C477 C ABI + labelled stub,
`tools/entity_a11y_harness.cpp`. Credits c43/U-74 accessibility
pack, c337/c370/c468 theme/WCAG, c472 contrast + min-target,
c464 search actions, c473/c475 row actions.

Key semantics: accessible name always starts with the exact visible
action, then `, <entity>` (blank/em-dash entity falls back, dedupe
when action already ends with entity); status name only when label
non-blank, state always published; badge tones
neutral/primary/positive/warning/error, blend 0.35/0.16, border
≥3.0 against surface and effective background, icon ≥3.0, text
≥4.5; entity icon/action/chip controls ≥48 with merged semantics
and cleared visible text, selected chip check icon; radar kind
blocked > friend > resident with diamond/square-cross/circle
geometry (halo/inner/stroke pinned), shape legend, summary with
friend/blocked counts and nearest distance/bearing. Call sites:
23 icon, 13 action, 1 chip, 8 badge, 23 direct label formats.

Linux translation: QMainWindow docks (People/Search/Build/
Diagnostics), QToolButton/QPushButton/chip ≥48 logical px,
QLabel/QFrame badge pills (non-interactive), QPainter radar with
legend + keyboard list mirror, AT-SPI accessible name/state,
mouse + keyboard, resizable/HiDPI. Defects not copied: dedupe
without word boundary (Linux requires boundary), empty-action /
blank-state publication flagged, chip min-width 48, full 4.5/3.0
contrast asserted (Android test tolerates 4.45/2.95), avatar-row
marker kind via resolveMarkerKind not always-friend.

PENDING (honest): Qt6 build absent, no entity-control Qt surface
in `src/`, base .so link (U-67), live AT-SPI/radar leg.
Contract-only.
