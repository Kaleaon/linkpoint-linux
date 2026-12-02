# U-51 Area Search + permanent derender — Linux parameters

Mirror cycle 50. Design §14 U-51, CORE LANDED in linkpoint-base
remote main `cdd5a778` (local `57b2364`, tree `03b9858d`, claim
`9fb20cbf`; suite 880 → 905, +25; live legs A+C green against the
local OpenSim). C ABI contract: `include/linkpoint_base.h`,
"Area Search + permanent derender" section (+12 counted names,
PROPOSED-ONLY — the C-ABI claim freezes them). Harness:
`tools/u51_area_search_harness.cpp` (84 checks, 0 failures vs the
stub). This doc is the Qt 6 consumption: the search floater, the
Asset Blacklist manager, and the teleport-to / derender / blacklist
actions, in Linux parameters. Nothing here is built yet — the
widgets are specified, not probed (no Qt 6 on this VM, no base
`.so`).

## 1. What U-51 is

Firestorm's Area Search, ranked #1 in the Nov 29, 2026
viewer-landscape research (Joe, DM msg 2452) and called its
most-cited "could never go back" feature: a region object query
over the existing SceneStore — find by name / owner /
description / distance, act on results from the list. Name /
owner / description come from RequestObjectPropertiesFamily
(Medium 5) / ObjectPropertiesFamily (Medium 10), one object per
request with a deduped, 762-in-flight session queue (15 s
timeout, timed-out ids retriable), since SimObject carries no
name/owner fields today.

Hiding is TWO Firestorm mechanisms, not one (Apple session 289,
F289.1 — decided 2026-11-29, Firestorm-faithful):

- **Session-only temporary derender**, keyed by object instance
  UUID, held in memory, cleared on login, surviving teleports and
  region crossings within the session. A re-rezzed copy gets a
  new object UUID and is NOT derendered by this set.
- **Permanent Asset Blacklist**, keyed by asset UUID, persisted
  per-account, so a re-rezzed copy of a blacklisted asset stays
  hidden.

The shell remainder is the search floater + the Asset Blacklist
manager + teleport-to / derender / blacklist actions. The full
Firestorm Area Search menu is NOT this chunk.

## 2. The search floater (Qt 6)

A resizable `QDialog` (Linux parameters: resizable desktop
window, keyboard-first Tab / Enter / Esc, `~/.config/linkpoint/`
for config, password never stored, per-install device id hashed
by base — see `docs/LINUX-PARAMETERS.md`).

### 2.1 Controls

| Control | Behaviour |
|---|---|
| Name field | Case-insensitive substring. Empty = no filter. |
| Owner name field | Case-insensitive substring of the resolved owner name. Empty = no filter. |
| Owner UUID field | Exact owner id. Empty = any owner. |
| Description field | Case-insensitive substring. Empty = no filter. |
| Min distance (m) | Closest distance. Unchecked = no near bound. |
| Max distance (m) | Farthest distance. Unchecked = no far bound. |
| Include avatars | Checkbox, default OFF. Avatars are NOT searchable (the sim sends no ObjectPropertiesFamily for them — an avatar hit would carry null properties and only its resolved name). |
| Include attachments | Checkbox, default OFF. Only reachable with "Roots only" off. |
| Roots only | Checkbox, default ON (Firestorm's "exclude child prims" default). Children are reachable through their root's parentId. |
| Search button (Enter) | Runs `lp_area_search` with the query. Default button. |
| Esc | Closes the floater. Never clears the derender store or the blacklist — closing a window is not a reset. |

### 2.2 Result list

One row per `LpAreaHit`, in the order the core returns them
(snapshot order). The shell sorts for display — by name, owner,
or distance — with a clickable column header; the sort is the
shell's, never the core's. Columns:

| Column | Source |
|---|---|
| Name | `hit.name` ("" when `has_properties == 0`) |
| Description | `hit.description` ("" when `has_properties == 0`) |
| Owner | `hit.owner_name` ("" when unresolved) |
| Distance | `hit.distance` in metres ("—" when `has_distance == 0`) |
| Hidden | `lp_is_hidden` for the row (derendered or blacklisted) |

A row with `has_properties == 0` shows the object id in the
Name column (never a guessed name) and offers "Fetch
properties" — the shell calls `lp_properties_request` on the
visible rows itself, as Firestorm fetches on demand. A search
with no property filter does NOT fetch properties for the whole
region: that would be a burst of hundreds of requests for a list
the user may never scroll.

### 2.3 Row actions (context menu + buttons)

| Action | Call |
|---|---|
| Teleport to | Existing `lp_teleport` (name-based) to the object's position. No new teleport symbol. |
| Derender | `lp_derender(object_id)` — hides this object instance for the rest of the session. |
| Underender | `lp_underender(object_id)` — shows it again. |
| Blacklist asset… | Opens the asset picker (§3): the user picks ONE asset from the object's candidate list. `lp_blacklist_asset(asset_id)`, then save the file (§4). |
| Copy UUID | Copies the object id to the clipboard. |

Derender and blacklist are DIFFERENT keys and the UI must never
conflate them: the Derender menu item says "Derender (this
object, this session)"; the Blacklist menu item says "Blacklist
asset… (everywhere, permanent)". A row that is hidden by EITHER
mechanism shows the Hidden mark; the tooltip says which one
("Derendered this session" / "Blacklisted asset <uuid>").

## 3. The candidate-asset picker

When the user blacklists from an Area Search hit, the core
cannot choose the asset for them — Firestorm blacklists the
asset the user selects from the object's assets. The shell
computes the candidate list from its own scene feed, in the
core's order (`candidateAssets`):

1. The sculpt/mesh asset first (the thing the object visibly is).
2. Then the texture assets — default face first, then explicit
   faces, `hasTexture`-filtered.
3. Then the PBR material assets.
4. Deduped. The null id and the viewer's blank white texture
   never appear (blacklisting the blank texture would hide
   everything). An object's SOUND asset is NOT a candidate:
   blacklisting hides, it does not mute — object sounds are the
   mute store's business.

The picker is a small modal list: one row per candidate asset
(UUID + the shell's own label for it, when the shell knows one
— the core's file carries no names). The default selection is
the FIRST candidate (the sculpt/mesh asset). Enter confirms,
Esc cancels. The shell keeps its own labels when it adds an
asset and reads them back from its own side — the core's file
format has no place for them.

## 4. The Asset Blacklist manager + persistence

### 4.1 The file

Per-account, under `~/.config/linkpoint/` (XDG), next to the
other per-account files (`# linkpoint-macro-settings v1`,
`# linkpoint-camera-presets v1`, `# linkpoint-waypoint v1`).
The file name is the shell's choice; the FORMAT is the core's:

```
# linkpoint-asset-blacklist v1
00000000-1111-2222-3333-444444444444
aaaaaaaa-bbbb-cccc-dddd-eeeeeeeeeeee
```

One asset UUID per line, sorted so the file is stable across
saves. Names, types and dates are NOT in the file. The shell
loads it after login with `lp_blacklist_load(text)` and saves
`lp_blacklist_text()` whenever the set changes (add, remove,
load). A corrupt file fails safe in core (tolerant deserialize:
blank lines, `#` comments and malformed lines skipped); a
Firestorm file dropped in by mistake yields an EMPTY set, and
the shell — not the core — owns telling the user their file
was not a Linkpoint list (show the honest line, never silently
adopt an empty set as "the user has no blacklist" without
saying the file did not parse).

### 4.2 The manager

A Preferences-page list (or a standalone dialog from the search
floater's "Blacklist manager…" button — the shell's call; the
contract is the same either way):

- One row per blacklisted asset (`lp_blacklist_list`): UUID +
  the shell's own label when it has one.
- "Remove" per row (`lp_unblacklist_asset` + save the file).
- "Clear all" with a confirmation dialog (the blacklist is
  permanent by design — clearing it is a deliberate act, never
  a stray click).
- The manager shows the file path it reads/writes, so the user
  can back it up or move it between installs.

### 4.3 Lifecycle

- `connect()` clears the properties store + the requested set +
  the derender store — NEVER the blacklist. The shell loads the
  blacklist from its per-account file AFTER login, every login.
- The derender store is session-only by design: relog starts
  with nothing derendered. The shell must NOT persist it.
- The blacklist survives relogs, teleports and region crossings.
  It is per-account: a different account logs in, a different
  file loads.

## 5. The draw-loop predicate

`lp_is_hidden(object_id, candidate_asset_ids, asset_count)` is
the Pass-1 draw-loop predicate: 1 when the shell's Pass-1 draw
list must skip the object — its instance is derendered this
session, or any asset it is made of is blacklisted — 0 when it
must draw, -1 when unknown / the base is not linked. The shell
passes the candidate assets it already holds from its own scene
feed (same order as §3); a NULL list with count 0 means "no
candidate assets" and the derender half of the predicate still
applies. Enforcement lives in the shell's Pass-1 draw list,
which skips listed ids — NOT the U-27/U-28 particle/grass paths.
The predicate is evaluated per frame from the live sets; the
shell never caches a hidden verdict across a blacklist change.

## 6. Test vectors (adapted from the base's own tests)

The base's U-51 suite (+25: properties store, AreaQuery
filters, DerenderStore, AssetBlacklist serialize/deserialize,
candidateAssets, session verbs) is the authority; these vectors
are the shell-side replay through the C ABI, once the `.so`
links. `T` = the harness vectors (already passing vs the stub
where they are pure); `L` = live legs, not claimed here.

| # | Vector | Expectation |
|---|---|---|
| T1 | `lp_area_query_defaults` | rootOnly 1, includeAvatars 0, includeAttachments 0, no distance bounds, no filters. |
| T2 | Serialize `[c, a, b]` | Sorted `b, a, c` under the v1 header. |
| T3 | Deserialize the T2 output | The same three ids, sorted order preserved. |
| T4 | Deserialize blanks + `#` comments + `not-a-uuid` + a valid id + a last line with no newline | 2 ids, malformed lines skipped, no error. |
| T5 | Deserialize a Firestorm LLSD file | Empty set, rc 0 — never an error. |
| T6 | Deserialize over capacity (3 ids, capacity 1) | rc -2, total 3 reported, first id kept. |
| T7 | Deserialize duplicate ids | Both kept (the core's set dedupes on load). |
| T8 | Every session verb vs the stub | `LP_NOT_LINKED` (getters echo the empty form); invalid args are `LP_INVALID_ARGUMENT` / -1. |
| T9 | `lp_blacklist_text` vs the stub | The empty form — header only, never a live value. |
| L1 | Login to the local OpenSim, load the blacklist file, search with no property filter | Hits arrive with `has_properties == 0`; no properties burst on the wire. |
| L2 | Search by name substring | Only objects whose properties carry the substring; properties fetched for the candidates first. |
| L3 | Search by owner name | Owner names warmed through the name cache; the filter matches the resolved name. |
| L4 | Search with a max-distance bound | Objects past the bound absent; an object with unknown position dropped ONLY because the bound is set. |
| L5 | Derender a hit, re-run the search | The row shows Hidden ("Derendered this session"); relog clears it. |
| L6 | Blacklist the hit's mesh asset, re-rez the object | The new copy stays hidden (new object UUID, same asset UUID). |
| L7 | Corrupt the blacklist file (one bad line) | The good ids load; the bad line is skipped; the shell reports the file did not fully parse. |
| L8 | Drop a Firestorm `asset_blacklist.xml` in place of the file | Empty set loaded; the shell tells the user the file was not a Linkpoint list. |
| L9 | `lp_properties_request` for 800 ids | At most 762 in flight; the rest come back missing and are re-requested on the next pass. |
| L10 | Kill the reply path mid-burst (15 s timeout) | Timed-out ids are retriable on the next search, not lost for the session. |

## 7. Traps (pinned, not copied)

- **Derender ≠ blacklist, and the keys never swap.** Derender
  takes an OBJECT instance UUID; blacklist takes an ASSET UUID.
  The UI labels say which is which (§2.3).
- **Avatars are NOT searchable.** The sim sends no
  ObjectPropertiesFamily for them (fsareasearch.cpp
  isSearchableObject). The "Include avatars" checkbox is
  default OFF and, when on, its hits carry null properties.
- **Terrain:** Firestorm's isSearchableObject excludes
  VO_SURFACE_PATCH; the core's `isAreaCandidate` models avatar
  / root / attachment only and carries no terrain check — a
  terrain entry, if one ever appeared in the snapshot, is the
  shell's to drop, not a core filter.
- **Roots default.** A search lists whole objects; children are
  reachable through their root's parentId.
- **No-property-filter searches fetch nothing.** A shell that
  shows names for such a search calls `lp_properties_request`
  on the visible rows itself.
- **Unknown distance drops a hit ONLY when a distance bound is
  set.** Without a bound the hit is kept with
  `has_distance == 0`.
- **requestFlags is 0 for a plain request.** Non-zero is the
  bug-report echo; the reply echoes the flags the request
  carried.
- **No creator column.** The reply has no CreatorID; the shell
  shows a creator only if some other source provides it.
- **The blacklist file carries no names/types/dates.** The shell
  keeps its own labels (§3); a Firestorm file is not a
  Linkpoint list (§4.1).
- **Properties come from RequestObjectPropertiesFamily, NOT
  Firestorm's ObjectSelect.** The divergence is deliberate: the
  core never disturbs the user's selection to learn a name.
- **Firestorm numbers for context, not core rules:** 255
  objects/packet, 762 per-region outstanding. The core's own cap
  is `LP_MAX_PROPERTIES_IN_FLIGHT` = 762.

## 8. Deliberately NOT in this chunk

- No ObjectSelect symbol (see §7 — the divergence is
  deliberate).
- No SimObject / SceneStore accessor symbol: the search verb
  returns `LpAreaHit` rows; `lp_is_hidden` takes the object id
  + candidate assets the shell already holds.
- No creator symbol; no Firestorm wide-filter symbols (locked /
  physical / temporary / phantom flags, sale-price range, click
  action, permissions) — the core carries name, owner,
  description, distance, and the candidate flags. A shell that
  needs the wider set filters the hit's fields itself.
- No blacklist-file I/O symbol: the file is the shell's
  per-account file; only its TEXT crosses the ABI.
- No Filament / renderer symbol: derender enforcement is the
  shell's Pass-1 draw list.
- No full Firestorm Area Search menu: search floater + Asset
  Blacklist manager + teleport-to / derender / blacklist
  actions only.
- No live leg: the base has NO exported C ABI yet (no @CName
  exports, no `.so`), there is no Qt 6 on this VM. The header
  remains a documented target contract the base-side export
  must satisfy.

## 9. Status

- Contract: landed this cycle (mirror cycle 50), +12 counted
  names → 234 standalone / 244 standing order, PROPOSED-ONLY
  until the C-ABI claim freezes them.
- Harness: 84 checks, 0 failures vs the stub (pure helpers
  computed for real; session verbs fail honestly).
- Pending (honest, not faked): Qt 6 build (no Qt 6 on VM);
  base `.so` link (no C ABI export yet); live legs L1–L10
  wait on the `.so` + a live session on the local OpenSim;
  the search floater + blacklist manager widgets are
  specified here, not built.
