# PR #18 payment group-owner resolution — Linux parameters (mirror cycle 86, Dec 2, 2026)

Source: Linkpoint-Android remote main, Merge PR #18
`15ea10ce3bf7` (parents `6f17fea9` + `663ab92c`;
2026-12-03T03:27:27Z = 21:27:27 CST Dec 2),
"fix(payments): resolve PR #3 post-merge regressions cleanly
against latest main". Merge diff verified via the GitHub API
(compare `6f17fea9...15ea10ce`: ahead 9, behind 0, 3 files,
+75/-5; the FULL diff was read, saved in
`hidden_files/scratch-c86/pr18.diff`). Files:

- `app/.../ui/WorldActionSheet.kt`
  `6d20780b35513f5f4380aacfb16366509ee206fa` (+1/-1)
- `core/.../ViewerSession.kt`
  `70819b6b305b5adb93a691b3861a1226d0b8de28` (+9/-4)
- `core/.../LindenPaymentTest.kt`
  `d05dd6ad90f8c865ef9aaf2353329c161667ff28` (+65/-0)

`ViewerSession.kt` at the merge (236,593 bytes) and
`Messages.kt` at the merge (`net/Messages.kt`
`089b730a083c6c2ba34d8400d969e66d304333ef`) were fetched via
the API and saved in `scratch-c86`; all pinning below is from
those files, NOT from remote head. This doc mirrors ONLY the
PR #18 DELTA on top of the cycle-77 payment contract
(`docs/PAYMENT-PARAMETERS.md`, `LpPayment*`) and the cycle-82
PR #5 group contract (`docs/PR5-GROUP-CHAT-PARAMETERS.md`,
`lp_group_request_names` / `lp_group_resolve_name`).

## 1. The delta

Five changes, one incidental:

1. **Pay-target owner fallback** (`WorldActionSheet.kt :419`):
   `ownerId = ownerId?.takeIf { it != UUID(0, 0) } ?: obj.ownerId`.
   A zero-UUID resolved owner falls back to the object's own
   ownerId when building the pay target. C ABI:
   `lp_payment_pay_target_owner_id`.
2. **ObjectProperties arm** (`ViewerSession.kt :1368-1431`): a
   `missingGroups` list joins `missingAgents`. Per merged item:
   valid (non-nil) owner → object removed from
   `_groupOwnedObjects`, agent name requested; nil owner +
   valid groupId → object added to `_groupOwnedObjects`,
   group collected. After the store update,
   `requestGroupNames(missingGroups.distinct())` runs BEFORE
   `requestNames(missingAgents.distinct())`. C ABI:
   `lp_payment_owner_group_decision` (the branch) + the
   existing `lp_group_request_names` (the send).
3. **ObjectUpdate arm** (`ViewerSession.kt :1501-1506`): the
   group-owned path (owner nil, `groupId != nilId`) now calls
   `requestGroupNames(listOf(m.groupId))` alongside the
   `_groupOwnedObjects += objectId` bookkeeping. Same decision
   helper, same existing send verb.
4. **Doc correction** (`ViewerSession.kt :2808-2811`):
   `requestObjectPayPrice` requests `ObjectPropertiesFamily`
   (Medium 5 -> Medium 10), not Medium 9 as PR #3 wrote. The
   cycle-77 header doc line and `PAYMENT-PARAMETERS.md` §1
   carried the 9; both are corrected in place this cycle.
   Pinned as `LP_PAYMENT_MSG_REQUEST_OBJECT_PROPERTIES_FAMILY`
   (5) / `LP_PAYMENT_MSG_OBJECT_PROPERTIES_FAMILY` (10). The
   U-51 section already had Medium 10 right.
5. **Group-owned owner resolution in payment confirmation**
   (`ViewerSession.kt :2852-2860`, `knownObjectOwnerName`):
   (a) the group-owned test keys on the OBJECT id now
   (`objectId in _groupOwnedObjects`), not the owner id;
   (b) the name resolves through `resolveGroupNameOrNull`
   (cache first, then the `_groups` list) formatted as
   `"<name> (Group)"`, falling back to the literal
   `"Group-owned"` while unknown. C ABI:
   `lp_payment_known_object_owner_name` (session verb) +
   `lp_payment_group_owner_label` (pure formatting) +
   `lp_payment_object_is_group_owned` (the objectId-keyed
   set membership, mirroring the trunk's exposed
   `groupOwnedObjects` StateFlow).

Incidental, NO surface: `_knownNames.value = HashMap(names)`
→ `names.toMap()` (:2985, the ObjectUpdate name path). Same
contents, same observable behaviour.

## 2. Trunk pinning

- `requestGroupNames(wanted)` (:1876-1879): filters out the
  nil UUID, ids already in `groupNames`, and ids already in
  `requestedGroupNames` (the dedup set — a repeat call sends
  nothing new); sends in chunks of 50 via
  `Messages.uuidGroupNameRequest(chunk)`.
- `Messages.uuidGroupNameRequest(ids)` (`Messages.kt :925-929`):
  `require(ids.size in 1..255)`; body = u8 count + big-endian
  UUIDs; `UUIDGroupNameRequest` (Low 237, reliable). The 1..255
  bound is the WIRE builder; the 50 is the SESSION chunking.
  Do not confuse them.
- `resolveGroupNameOrNull(groupId)` (:1881-1884): `groupNames`
  cache first (fed by `UUIDGroupNameReply` via
  `applyGroupNames` and by the agent group list), then the
  `_groups` list; blank or `"—"` rejected from both. It is
  ALREADY contracted as `lp_group_resolve_name` (cycle 82);
  PR #18 only widens where it is used.
- `Incoming.UuidGroupNames` (:1432-1435): names filtered to
  non-nil id + non-blank name, then `applyGroupNames`.
- Owner chain in `knownObjectOwnerName`: `_objectOwners[objectId]`,
  else `fallbackOwnerId` (non-nil), else the scene object's
  `ownerId` (non-nil), else null (unknown). The group-owned
  branch applies ONLY when the object id is in the set.
- Trunk test
  `groupOwnedObjectResolvesGroupOwnerNameForPaymentConfirmation`
  (`LindenPaymentTest.kt` +65): `ObjectPropertiesFamily` with
  OwnerID nil + GroupID set, name "Guild Donation Box" →
  `knownObjectOwnerName` is `"Group-owned"`; after
  `UUIDGroupNameReply` ("Creators Guild") it is
  `"Creators Guild (Group)"`; `knownNames[vendorId]` is
  `"Guild Donation Box"`. The family wire layout in the test:
  u32(0), uuid(vendor), uuid(nil owner), uuid(group),
  5× u32(0x7FFFFFFF), s32(0), u8(0), s32(0), u32(0),
  uuid(group), str1(name), str1(description). The reply:
  u8(1), uuid(group), str1("Creators Guild"). The harness
  reproduces the label transition + decision as pure-helper
  vectors (R5); the family/reply wire decode is session-side
  (real-.so check L-PR18-2).

## 3. Linux parameters

- **Window**: the pay dialog is the cycle-77 resizable Qt 6
  `QDialog` (child of the main window, modal to it). The
  owner line on the CONFIRM step shows the
  `lp_payment_known_object_owner_name` result: `"<name>
  (Group)"` for a group-owned object, `"Group-owned"` while
  the name is unknown (the dialog stays on CONFIRM — it never
  invents a name), the agent name otherwise, and the loading
  state while the owner is unknown entirely.
- **Keyboard-first**: `Tab` / `Shift+Tab` move through preset
  buttons → custom amount → note → Review/Confirm; `Enter`
  activates the focused default button; `Esc` cancels the
  modal (cycle 77, unchanged). No new keys for the group
  label — it is a read-only line.
- **Config**: nothing new is persisted. The group-name cache
  and the group-owned set are session state, rebuilt from
  `ObjectProperties` / `ObjectUpdate` traffic on every login.
  No per-account file, no XDG entry.
- **Pay-target construction**: the WorldActionSheet
  equivalent on Linux is the 3D-view context menu ("Pay…"
  on an object). It calls `lp_payment_pay_target_owner_id`
  with the resolved owner (which may be nil when properties
  have not arrived) and the scene object's ownerId, and
  passes the result as the pay target's owner. A nil result
  (both absent) means "owner unknown" — the dialog shows its
  loading state, never a guessed owner.

## 4. Traps

- The group-owned test keys on the OBJECT id. The PR #3 code
  tested `ownerId in _groupOwnedObjects` — wrong question:
  the owner id of a group-owned object IS the group id.
- A valid owner REMOVES the object from the group-owned set
  (ObjectProperties arm). An object can stop being
  group-owned when its owner is reported; the set is not
  append-only.
- `requestGroupNames` runs AFTER the store update and BEFORE
  `requestNames`, on the DISTINCT missing groups. The order
  matters: the group-name request must not wait behind agent
  name requests for the same batch.
- The label helper does NOT trim: `"Creators Guild "` (a
  trailing space, non-blank) labels as
  `"Creators Guild  (Group)"` — `resolveGroupNameOrNull`
  rejects blank names, it does not clean them.
- The pay-target fallback writes `obj.ownerId` VERBATIM,
  even when it is itself nil. A nil pay-target owner is
  "unknown", never an invented id.
- Medium is 10, not 9. The cycle-77 doc was wrong; the U-51
  section and the trunk at 15ea10ce agree on 10.
- The chunk is 50, the wire bound is 1..255. A
  `requestGroupNames` call with 60 fresh ids sends TWO
  requests (50 + 10), never one 60-id request.
- `"—"` is a placeholder, never a name. Both the resolver
  and the label helper reject it.

## 5. Base follow-ups (base-side, NOT decided here)

- **BF-PR18-1 — UUIDGroupNameRequest/Reply (Low 237/238) still
  missing from base.** CORRECTION: the cycle-86 brief's
  premise that base "already has UUIDGroupNameRequest Low
  237/238 per cycle 82 B82-4" is WRONG. Cycle 82's BF-1 said
  the opposite, and a read-only check of local base-seed
  `9ab9dd4` this cycle confirms it: base `Wire.kt` has no
  237/238, no `uuidGroupNameRequest` builder, no
  `UuidGroupNames` incoming; base resolves group names from
  `AgentGroupDataUpdate` / `GroupProfileReply` only. The
  trunk's `requestGroupNames` call therefore does NOT match
  any base spelling — there is no base spelling to match.
  Until base lands 237/238 + the `UuidGroupNames` decode,
  the PR #18 call sites have no base equivalent. Base-seed
  untouched this cycle (U-67 in flight; Session 2 flag).
- **BF-PR18-2 — Group-owned bookkeeping + `knownObjectOwnerName`
  group branch.** Base has no `_groupOwnedObjects` set, no
  `groupOwnedObjects` flow, and no group-owned branch in its
  owner-name resolution. The payment-confirmation label for
  group-owned objects (`"Group-owned"` → `"<name> (Group)"`)
  is trunk-only until base lands it.
- **BF-PR18-3 — Payment model still base-side (cycle 77 §9
  stands).** Base still has no `Incoming.PayPriceReply`
  decode, no `requestPayPrice` builder, and none of the
  payment model types. The Medium 5 → Medium 10 correction
  is trunk-side; when base lands its own
  `ObjectPropertiesFamily` request spelling it must use
  reply Medium 10, not 9.

## 6. Verification (harness)

`tools/pr18_payment_group_harness.cpp` (51 checks, R1–R6):
R1 pay-target owner fallback (10); R2 group-owner label (10);
R3 owner/group decision (8); R4 Medium numbers + chunk (4);
R5 trunk test reproduction (11); R6 session verbs fail
honestly (8). Pure helpers computed for real by the stub;
session verbs return `LP_NOT_LINKED` (`LP_INVALID_ARGUMENT`
on NULL args). Full suite re-run: see `docs/VERIFICATION.md`
cycle-86 record and `hidden_files/scratch-c86/run_all.log`.

## 7. Deliberately NOT declared

No new `requestGroupNames` verb (`lp_group_request_names`,
cycle 82, already IS `ViewerSession.requestGroupNames` —
PR #18 adds call sites, not a verb); no
`UUIDGroupNameReply` decode helper shell-side (the reply
lands in `applyGroupNames`, base-side); no
`_groupOwnedObjects` setter symbol (session-maintained by
the two arms — the shell reads it via
`lp_payment_object_is_group_owned` only); no `knownNames` /
`_objectOwners` reader (the properties-name path is the
U-51 contract); no HashMap/toMap symbol (the :2985 change
is internal, no surface); no single-tap payObject symbol
(unchanged from cycle 77); no live-transfer test symbol
(real L$ is Joe-gated); no Qt symbol.

## 8. Live legs (all wait on the `.so` + Qt 6)

- L-PR18-1: group-owned vendor in-world → pay dialog shows
  `"Group-owned"` before the reply, `"<name> (Group)"`
  after; the pay target carries the group id as owner.
- L-PR18-2: scripted `ObjectPropertiesFamily` (nil owner +
  group) + `UUIDGroupNameReply` traffic vs the local OpenSim
  → the harness vectors run against the real `.so`
  (family/reply wire decode, dedup set, chunking at 50).
- L-PR18-3: an object whose owner later becomes valid →
  the object leaves the group-owned set; the confirmation
  label switches to the agent name.
- L-PR18-4: `ObjectUpdate` group-owned path → a
  `UUIDGroupNameRequest` (Low 237) is emitted for the group.
