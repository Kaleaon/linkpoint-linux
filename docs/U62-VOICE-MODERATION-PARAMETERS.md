# U-62 voice moderation + AI noise suppression — Linux parameters

## §0 — Status, sources, and what this is

**Status: CONTRACT + PARAMETERS, design-only.** Written 2026-12-01
~01:30 CST (mirror cycle 18). This doc defines the Linux (Qt 6)
consumption of the U-62 core surface: the Conversations-floater
moderation menu, the trust-rank badge, and the voice-processing
settings section. The C ABI contract lives in
`include/linkpoint_base.h` (U-62 section); the harness is
`tools/u62_voice_moderation_harness.cpp`.

**Sources read this cycle (read-only).** The base files at remote
main `17c9be78`, read via the GitHub API + raw reads — NOT from
the local base-seed clone (STALE at `1051e680`, dirty with U-63
i18n WIP): `VoiceModeration.kt` (165 lines), `VoiceProcessing-
Settings.kt` (96), `TrustRank.kt` (98), `VoiceSession.kt` verbs
:316-335 + `applyModeratorMute` :477-488 + pending map :119-120 /
:437-457, `VoiceSignaling.moderate` :112-135, `VoiceTypes.kt`
`SelfModeratorMuted` :146, `ViewerSession.kt`
`voiceProcessingSettingsText` :2157 + `moderationContext`
:2167-2184 + `trustRankFor` :2193-2202, `Caps.kt` WANTED 28.
Landing record: local base-seed `docs/WORK-QUEUE.md:2191-2246`
(remote main `17c9be78`, record commit `a2ebd045`, suite 1218 →
1260). Control map: Windows session 172
`voice-moderation-menu-spec.md` (read-only) — translated here
into Linux/Qt 6 parameters; where the Windows spec and this doc
differ, the difference is a platform parameter, not a rule
change. Design §14 U-62.

**What this doc is not.** It is not the C-ABI claim (B8.12 —
the four actions + one event); it consumes that surface and
adds 0 new names. It is not the voice panel (W12b — join/leave,
mic, devices, participant rows); it defines the menu that hangs
off the participant list. It is not a live leg: OpenSim has no
moderation cap, so no live moderation is claimed anywhere here.

## §1 — Scope decisions (translated from the Windows spec)

- **D-U62-1 — Single host: CHAT · 2010 LOCAL mode.** The menu
  hangs off a Nearby-voice participant list added to CHAT · 2010
  LOCAL mode (the Conversations-floater shape). The Voice tab's
  participant rows (W12b item 10) stay a read-only voice-state
  display with personal mute/volume controls and carry NO
  moderation menu — one menu, one enablement rule. RADAR · 1020
  carries no menu: its list is the simulator's coarse location
  list with no voice state.
- **D-U62-2 — Voice-milestone scope, NOT M2.** Voice is out of
  M2 entirely. The participant list and this menu arrive with
  the voice milestone (M4 Phase B / M5). CHAT · 2010 itself
  ships in M2 without the list and without the menu — no dead
  controls, no greyed submenu waiting for a milestone.
- **D-U62-3 — Hidden when not a moderator, never disabled.**
  The "Moderation options" submenu is present only when the
  local user IS a moderator right now (§4). Otherwise it is
  absent from the context menu entirely — not greyed out.
- **D-U62-4 — No toggle: all four items always offered.** When
  the submenu is shown it contains all four moderator actions
  (§3), never a Mute/Unmute toggle. `participants[].muted`
  conflates moderator mute with the personal-mute echo (K3),
  and sticky mute-all has no readback (O-B8.12-3).
- **D-U62-5 — Moderator actions ONLY in the submenu.** No
  personal-mute item inside "Moderation options". Personal mute
  (SLData `"m"` frame, local only) and moderator mute (cap
  POST, server-side, affects everyone) are the two wire paths
  U-62 exists to keep apart.
- **D-U62-6 — Enablement is evaluated fresh at every menu
  open.** The shell calls `lp_voice_moderation_context` +
  `lp_voice_is_nearby_chat_moderator` when the context menu is
  built — never cached at login, never cached per session.
  Group powers may populate after login; a cached "not a
  moderator" would hide the menu from a group moderator for
  the whole session.
- **D-U62-7 — Every action reports, never silently.** Each
  invoked verb posts a status line (success or the failure
  reason, §5.3). A false return is never swallowed.
- **D-U62-8 — Same-region only.** The participant list shows
  current-region voice participants only. The C6 target-region
  cap gap (cross-region individual mutes) cannot trigger from
  this menu — it stays O-B8.12-4 for mutes issued from
  elsewhere.
- **D-U62-9 — Linux parameters.** The menu is a Qt 6
  `QMenu` on a `QListWidget` row (right-click, or the keyboard
  context-menu key — the shell must offer a keyboard path, not
  mouse-only). The host window is resizable; the list pane is
  ~280 px wide (the same width as the IM conversation list).
  Keyboard-first: Tab/Enter/Esc throughout; Esc closes the
  menu without invoking anything. Settings live under XDG
  config, `~/.config/linkpoint/` (per-account file, §6).
  No Qt 6 widgets are built in this cycle — specified, not
  built (no Qt 6 on this VM).

## §2 — Where the UI lives

### §2.1 The host list (new control, voice-milestone scope)

CHAT · 2010 LOCAL mode gains a **Nearby-voice participant list**,
a `QListWidget` beside the local transcript (right-hand pane,
~280 px), showing the voice participants of the spatial channel:

| Row element | Source | Notes |
|---|---|---|
| Display name | Existing names cache; short-UUID fallback | Same resolution as the Voice tab rows. |
| Speaking indicator | `VoiceParticipant.speaking` | Same as the bridge `participantLine` "— speaking". |
| Level meter | `VoiceParticipant.level` (0–1) | Read-only; the shell never recomputes a level. |
| "muted" tag | `VoiceParticipant.muted` | Shown WITHOUT attribution — see §2.3. |
| Trust-rank badge | §7 (header only — the row itself shows no badge) | The nameplate badge is the §8 follow-up. |

The list reads `lp_voice_participants_json` (W12b getter) on the
diagnostics-spec poll cadence, or on `LP_EVENT_VOICE_PARTICIPANTS`
if W12b takes the event form. Empty state: `No one is in voice
range.` The list is NOT the radar: it shows voice participants
only, never the coarse location list, and it never presents itself
as a position feed (no distances).

### §2.2 The context menu (right-click on a participant row)

Right-click (or the keyboard context-menu key) on a participant
row opens a `QMenu` with the items in §3. The menu is built fresh
on every open (D-U62-6): the shell reads
`lp_voice_moderation_context` + `lp_voice_is_nearby_chat_moderator`
at build time and includes the "Moderation options" submenu only
when true (D-U62-3). The menu is per-row: the target is the row's
avatar id, and the header line names that avatar (§3.1).
Right-click with no row under the pointer opens no menu at all
(mute-all needs a participant context — it is not offered from
empty space).

### §2.3 The "muted" tag — what it does and does not mean

The row shows "muted" when `VoiceParticipant.muted` is true.
That flag is set by `applyModeratorMute` on inbound `ModeratorMute`
frames — and the same frame carries the local user's own personal
mute (our `muteFrame` is echoed back over the same wire). The tag
therefore means **"this participant is muted by someone — a
moderator, or me"** and the shell must never label it "muted by a
moderator" or "muted by you". In particular the tag NEVER picks
the Mute/Unmute toggle label (D-U62-4).

### §2.4 Personal mute stays a separate affordance

The row carries its own personal-mute control (speaker icon /
"Mute them" toggle), wired to `lp_voice_set_peer_muted` (W12b
action) → `setPeerMuted` → SLData `muteFrame`. It is NOT in the
Moderation options submenu (D-U62-5) and it does not share a
label with any moderator item. Its tooltip/status text says
"Mute for me only", never just "Mute".

## §3 — The menu

### §3.1 Items (exact labels — Linkpoint's, in the viewer's words where pinned)

The submenu name `'Moderation options'` is pinned by the
session-334 survey. The item labels below are Linkpoint's; the
viewer's exact XUI strings are a G1 implementation pin (check
`llfloaterconversation.cpp` / the floater's XUI at
implementation time — do not assume these four strings are the
viewer's).

| Item | Verb (core) | C-ABI action | Notes |
|---|---|---|---|
| Header: `<display name> — <trust rank>` | — | — | §7 badge; not clickable. Shows the selected avatar's rank, display-only. |
| `Mute voice` | `moderateMute(agentId)` | `lp_moderate_mute` | POST `{operand: "mute", agent_id}`. |
| `Unmute voice` | `moderateUnmute(agentId)` | `lp_moderate_unmute` | POST `{operand: "unmute", agent_id}`. |
| — separator — | — | — | |
| `Mute all voices` | `moderateMuteAll()` | `lp_moderate_mute_all` | POST `{operand: "mute_all"}` (no `agent_id`). Sticky, server-side — late joiners arrive muted. |
| `Unmute all voices` | `moderateUnmuteAll()` | `lp_moderate_unmute_all` | POST `{operand: "unmute_all"}` (no `agent_id`). |

No item is disabled inside the submenu when it is shown: all
four verbs are offered (D-U62-4). No item shows a toggle state:
there is no readback for sticky mute-all (O-B8.12-3) and no
moderator-only muted flag (K3). The header is the only
non-action row.

### §3.2 What the menu never contains

- No personal-mute item (D-U62-5).
- No "Mute all" toggle with a checkmark (no readback — §3.1).
- No per-participant gain/volume item (gain is personal,
  `lp_voice_set_peer_volume`, and lives on the Voice tab /
  row controls — not moderation).
- No group-call / ad-hoc-call item: `isNearbyChatModerator` gates
  on the spatial channel only; there is no moderator path for
  group calls.
- No "moderate this avatar from their profile" entry: the menu
  is row-bound (same-region participants only, D-U62-8).

## §4 — Enablement (D-B8.12.6, in full)

The submenu is shown iff `lp_voice_is_nearby_chat_moderator(ctx)`
is true for the context built at menu-open time. The context
comes from `lp_voice_moderation_context` — which returns
`LP_NOT_LINKED` when there is no session self id, and the shell
treats that as "not a moderator" (no menu, no error). The
decision tree, in the order the core evaluates it
(`VoiceModeration.kt:132–143`):

| # | Gate | Fails → | Notes |
|---|---|---|---|
| 1 | Region is WebRTC (`regionWebRtcEnabled`) | No menu | SimulatorFeatures answered WebRTC. A Vivox region never shows the menu. |
| 2 | Spatial channel (`isSpatialChannel`) | No menu | Session id null — not a group / ad-hoc call. |
| 3 | Voice connected (`voiceConnected`) | No menu | The session must be CONNECTED, not merely joined. |
| 4 | Parcel allows voice (`parcel.allowsVoice`) | No menu | `PF_ALLOW_VOICE_CHAT` 1<<29. When no ParcelProperties has arrived yet, `parcel` is null and the check falls through to the estate branch — see §4.1. |
| 5a | Restricted parcel → parcel owner | No menu unless owner | `voiceRestricted` = `PF_USE_ESTATE_VOICE_CHAN` 1<<30 is clear; the owner is the parcel owner, or the `GP_SESSION_MODERATOR` holder in the owning group for group-owned parcels. |
| 5b | Unrestricted parcel → estate | No menu unless estate manager / region owner | `canManageEstate`: godlike (always false — O62.1), estate manager (`IsEstateManager` from the RegionHandshake), or region owner (`SimOwner`). |

**The shell must NEVER probe a verb.** `moderate()` returns
false both when the local user is not a moderator AND when the
region never granted the cap (fail-closed, no throw, no POST).
A probe cannot distinguish the two, so the menu's enablement
reads the context only. A verb returning `LP_NOT_LINKED` at
invocation time (§5.3) is a failure report, never an enablement
signal.

### §4.1 The no-parcel-yet case (honest limitation)

The base never requests parcel properties (U-62 follow-up:
send `ParcelPropertiesRequest` on region entry — the landing
record's own note: no `ParcelProperties` event arrived in 10 s
live). Until a parcel event arrives, `moderationContext()`'s
parcel is null and the predicate falls through to the estate
branch. Consequences the shell must live with, not paper over:

- An estate manager / region owner sees the menu immediately
  (the fall-through is the viewer's own behaviour).
- A parcel owner does NOT see the menu until the parcel data
  arrives — the predicate cannot know they are the owner yet.
  The menu appears late; that is correct, not a bug to fix by
  guessing.
- On a grid that never volunteers parcel events, a parcel owner
  may never see the menu. That is the honest limit of the
  current core (G5) — the fix is the base follow-up, not a
  shell workaround.

### §4.2 Group powers timing (O-B8.12-9)

`hasGroupPower` reads the session's own group list's powers.
If the group list has not populated when the menu is opened
(early in the session), a group-owned-parcel moderator sees no
menu on that open. D-U62-6 (fresh evaluation per open) is the
mitigation: the next right-click re-reads the list, and the
menu appears once the powers land. The shell must not cache a
"not a moderator" verdict across opens, and must not show a
stale "you are not a moderator" message for this case — the
menu is simply absent until the data arrives.

### §4.3 The C translation of the group-power query

`VoiceModeration.Context.hasGroupPower` is a lambda over any
group id. The C ABI carries a single field instead:
`LpVoiceModerationContext.group_session_moderator_power` — 1
when the local user holds `GP_SESSION_MODERATOR` in the
parcel-owning group. This is exact, not a simplification:
`isParcelOwnedByAgent` queries the power only for the owner
group (for group-owned parcels the owner id IS the group id;
for a person-owned parcel the owner UUID is never a group id,
so the answer is false by construction and the shell passes
0). The session fills the field from its own group list when
it builds the context; the shell never computes group powers
itself.

## §5 — Action mapping

### §5.1 Verbs → actions → POSTs

| Menu item | Core verb | C-ABI action | Wire POST (via `VoiceSignaling.moderate`) |
|---|---|---|---|
| `Mute voice` | `moderateMute(agentId)` | `lp_moderate_mute(session, agent_id)` | `{operand: "mute", agent_id}` |
| `Unmute voice` | `moderateUnmute(agentId)` | `lp_moderate_unmute(session, agent_id)` | `{operand: "unmute", agent_id}` |
| `Mute all voices` | `moderateMuteAll()` | `lp_moderate_mute_all(session)` | `{operand: "mute_all"}` — `agent_id` omitted |
| `Unmute all voices` | `moderateUnmuteAll()` | `lp_moderate_unmute_all(session)` | `{operand: "unmute_all"}` — `agent_id` omitted |

Fire-and-forget by design: the POST carries no result. The
effect arrives back over SLData as `"m"` frames, which fold
into the participants map (`applyModeratorMute`) and update the
row's "muted" tag. The shell never polls for the effect and
never invents a confirmation from the POST itself.

### §5.2 Mute-all stickiness (server-side)

`mute_all` is sticky on the server: late joiners arrive muted.
The shell shows NO state for it (no checkmark, no "mute-all is
ON" indicator — O-B8.12-3) and must not infer it from the
participants list (a fully-muted room and a mute-all room look
identical from the client). The only observable is the `"m"`
frame each late joiner arrives with. Unmute-all clears the
sticky state for everyone present and for late joiners.

### §5.3 Feedback and failure paths (D-U62-7)

- **Success (verb returns `LP_OK`):** status line
  `Muted <name>'s voice.` / `Unmuted <name>'s voice.` /
  `Muted all voices on this parcel.` /
  `Unmuted all voices on this parcel.` The row tag updates
  when the `"m"` echo arrives — not before.
- **Cap not granted (verb returns `LP_NOT_LINKED`, no POST):**
  status line `Voice moderation is not available in this
  region.` — the honest case on OpenSim (no moderation cap,
  no voice service) and on any grid that withholds the cap.
  The menu stays shown (the predicate does not read the cap)
  and the action reports its failure; the shell never hides
  the menu in response to a failed verb.
- **POST failure:** the base collapses "cap not granted" and
  "POST failed" into the same false, so this contract does
  too — the shell reports `LP_NOT_LINKED` as "not available
  in this region" and never invents a finer distinction
  (open item O-U62-1, §9).
- **No throw across the boundary:** the layer returns
  `LP_NOT_LINKED`, never throws, so the shell's failure
  handling is a status line, not an exception dialog. A
  failed verb never closes the menu's host window and never
  disconnects voice.

## §6 — Voice-processing settings (the "AI noise suppression" half)

The three-setting model only — echo cancellation / AGC / noise
suppression 0..4, viewer APM defaults (1/1/4 = VeryHigh,
`llwebrtc.cpp:579-612`):

| Setting | Viewer name | Default | C field |
|---|---|---|---|
| Echo cancellation | `VoiceEchoCancellation` | 1 (on) | `echo_cancellation` |
| Automatic gain control | `VoiceAutomaticGainControl` | 1 (on) | `automatic_gain_control` |
| Noise suppression level | `VoiceNoiseSuppressionLevel` | 4 (VeryHigh) | `noise_suppression_level` |

Scale: None 0 / Low 1 / Moderate 2 / High 3 / VeryHigh 4.

**File format** (`# linkpoint-voice-processing-settings v1`,
tolerant by design — blank lines, `#` comments and unknown
keys ignored; a missing or unparseable value fails safe to its
default; a noise level outside 0..4 clamps into range; a bad
file can never silently disable processing):

```
# linkpoint-voice-processing-settings v1
echo_cancellation=true
automatic_gain_control=true
noise_suppression_level=4
```

**Linux consumption.** The shell stores the per-account file
under XDG config, `~/.config/linkpoint/` (the per-account
layout follows the existing U-59/U-60 settings files — the
file name itself is the shell's choice, not a base pin).
Settings UI lives in Settings · 4030 (a separate spec, the
O-VMM-5 follow-up — this menu carries no settings item): three
controls, echo-cancellation checkbox, AGC checkbox, noise
suppression combo (None/Low/Moderate/High/VeryHigh). The shell
loads at login via `lp_voice_processing_parse`, hands changes
to the session via `lp_voice_processing_update_settings`
(validated at the boundary: `LP_INVALID_ARGUMENT` for a noise
level outside 0..4), and applies mid-session via
`lp_voice_processing_apply` (best-effort — the engine is a
default no-op until the U-32 engine half lands).

**The APM itself is the engine's (U-32's half), never faked.**
No WebRTC `AudioProcessing::Config` symbol, no Windows Voice
Clarity toggle, no Apple `VoiceProcessingIO` symbol exists in
this contract. The settings travel to the engine; the DSP
lives there. The three surfaces the survey names are NOT one
feature: WebRTC software APM (what these settings drive),
Windows Voice Clarity (an OS effect, 26.3), Apple
VoiceProcessingIO (output-subtraction black box, no knobs).

## §7 — Trust-rank badge in the menu header

The menu header shows the selected avatar's trust rank as a
badge line (`<display name> — <rank>`, e.g. `Nyx Vaher —
Trusted User`). The rank is computed shell-side from existing
getters (0 new names):

| Input | Source | When missing |
|---|---|---|
| `agentId` | The row's avatar id | — |
| `ageDays` | `lp_profile_json` → `member_since` (`bornOn`) | Null when the profile was never fetched → `forAvatar` base is VISITOR. Never guessed from anything else. |
| `isFriend` | `lp_friends_json` (buddy list) | False when unknown. |
| `avatarGroupIds` | `lp_profile_json`'s groups block when present | `emptyList()` when the profile carries no groups — the shared-groups contribution is 0, never guessed. |
| `locallyBlockedOrMuted` | `lp_mute_list_json` | False when unknown. |

`forAvatar` rules (`TrustRank.kt:66–85`): locally blocked/muted
→ NUISANCE; age null or < 7 days → VISITOR; < 30 → NEW_USER;
< 180 → USER; < 365 → KNOWN_USER; ≥ 365 with a friend or a
shared group → TRUSTED_USER, else KNOWN_USER; a friend is at
least USER whatever their age. The thresholds are
LINKPOINT-CHOSEN heuristics, labelled so — VRChat's inner
workings are intentionally hidden, so no threshold here is
VRChat's.

The badge is a **display badge plus local defaults — never
moderation power**: the menu must never present a rank as
authority (no "Trusted — can moderate" implication, no
rank-gated menu item). `suggestLocalMute` (NUISANCE always;
brand-new stranger only in a crowded parcel, ≥ 10
participants) feeds the LOCAL mute default — it is not a
moderator action and appears nowhere in this menu.

The nameplate trust-rank badge (the same rank shown next to a
name in the 3D view / radar) is a separate follow-up (§8) —
this spec covers the menu header only.

## §8 — The muted-self side

When a moderator mutes the LOCAL user, the core emits
`VoiceEvent.SelfModeratorMuted(muted)` (C-ABI: poll getter
`lp_voice_self_moderator_muted` — the event number itself is
decided at the W12b claim, D-B8.12.5; no number is invented
here) and cuts the microphone on mute. The shell maps the
value onto the viewer's two halves:

1. **Notification** — the viewer's `NearbyVoiceMutedByModerator`
   notification (proximal channel only). The exact display
   string comes from the viewer's `notifications.xml` at
   implementation time (G2 — do not invent the string here).
   The notification carries NO moderator name until O-B8.12-7
   is answered (the core event carries only the bool; whether
   the SLData `"m"` frame carries a moderator id is a claim-time
   check against `llvoicewebrtc.cpp`). Until then the
   notification shows without a name — never a guessed one.
2. **PTT cut display** — the mic-mute control shows muted and
   the status line notes the cut. On the unmute poll the
   notification shows the unmute half — but the microphone is
   NEVER re-enabled by the shell: the user presses push-to-talk
   again, exactly as the viewer behaves (`setMutedInfo` +
   `setUserPTTState(false)`). A shell that re-enables the mic
   on unmute would speak for a user who never agreed to speak.

The pending-mute buffer (`pendingModeratorMute`) means the
event can arrive for a participant who has not joined yet and
is applied at join — the shell's notification path must handle
an event for the local user arriving at join time, not only
mid-session. The multiagent case never cuts the mic
(`moderatorMuteOnMultiagentDoesNotCutMic`) — the cut is
spatial-channel + local-user only.

## §9 — Test vectors

T1–T10 are shell-level vectors for the voice-milestone
verification pass (M4B/M5), translated from the Windows spec
§10. Each names the setup, the action, and the expected
observation. None requires a live grid except where marked;
the OpenSim leg proves the fail-closed half (T6).

- **T1 — Enablement matrix.** Ten contexts, each built from
  a fixture `moderationContext()`: (a) estate manager, WebRTC
  region, spatial, CONNECTED, parcel allows voice → menu
  shown; (b) region owner (SimOwner == self), same → shown;
  (c) parcel owner on a restricted parcel
  (`PF_USE_ESTATE_VOICE_CHAN` clear), same → shown; (d)
  group member with `GP_SESSION_MODERATOR` in the
  parcel-owning group → shown; (e) ordinary resident, same
  → hidden; (f) voice not CONNECTED (still joining) → hidden;
  (g) group call (`isSpatialChannel` false) → hidden; (h)
  parcel disallows voice (`PF_ALLOW_VOICE_CHAT` clear) →
  hidden; (i) no parcel yet (null) + estate manager → shown
  (fall-through, §4.1); (j) no parcel yet (null) + parcel
  owner → hidden (correct — ownership unknowable yet).
  Godlike is false in all ten (O62.1). All ten pass in the
  harness against the stub's predicate.
- **T2 — Mute one.** Moderator (T1a) right-clicks a
  participant, `Mute voice` → POST `{operand: "mute",
  agent_id: <target>}` exactly once; the row's "muted" tag
  appears when the `"m"` echo arrives (not before); status
  line `Muted <name>'s voice.` (Stub leg: verb returns
  `LP_NOT_LINKED`; the POST shape is the signature.)
- **T3 — Unmute one.** Same setup, `Unmute voice` → POST
  `{operand: "unmute", agent_id: <target>}`; tag clears on the
  echo; status line `Unmuted <name>'s voice.`
- **T4 — Mute all (sticky).** `Mute all voices` → POST
  `{operand: "mute_all"}` with NO `agent_id` field; a late
  joiner arrives with the `"m"` frame set (server-side
  stickiness — asserted from the fixture's join path, not from
  any menu state); no checkmark or "mute-all ON" indicator
  appears anywhere.
- **T5 — Unmute all.** `Unmute all voices` → POST
  `{operand: "unmute_all"}` with NO `agent_id`; late joiners
  after it arrive unmuted.
- **T6 — Fail-closed on OpenSim.** Local OpenSim grid (no
  moderation cap, no voice service): the predicate still
  shows the menu for an estate manager (T1a shape — the
  predicate does not read the cap); invoking any of the four
  verbs returns `LP_NOT_LINKED` with NO POST; status line
  `Voice moderation is not available in this region.` The menu
  stays shown. (Live leg, Joe-gated for the Agni half — the
  cap grant itself is O-B8.12-5.)
- **T7 — Self-mute.** Fixture emits `SelfModeratorMuted(true)`
  → `NearbyVoiceMutedByModerator` notification shown
  (proximal channel only), mic-mute control shows muted,
  status line notes the cut. Then `SelfModeratorMuted(false)`
  → unmute notification shown, mic stays muted (no re-enable).
  Multiagent-channel emission of the same event → no mic cut
  (core rule, asserted here at the shell). All pass in the
  harness reference model.
- **T8 — Trust-rank header.** Four fixture profiles: (a)
  friend, old account, shared group → `Trusted User`; (b)
  stranger, 3 days old, no profile groups → `Visitor`; (c)
  locally muted avatar → `Nuisance`; (d) no profile fetched
  (ageDays null) → `Visitor` base, no guessed age. The header
  shows the rank; no menu item is gated or labelled by it.
  Plus the threshold boundaries (6/7, 29/30, 179/180, 364/365,
  friend floor). All pass in the harness.
- **T9 — Separation.** The "Moderation options" submenu
  contains exactly the four items in §3.1 (+ header) — no
  personal-mute item, no gain item, no settings item. The
  personal-mute control is a separate row affordance (§2.4)
  and its status text says "for me only". (Asserted by
  construction — there is no personal-mute symbol in this
  section of the header.)
- **T10 — Same-region only.** The participant list contains
  current-region voice participants only; a participant who
  teleports away leaves the list (via the participants flow),
  and their row's menu disappears with them. No menu item can
  address an avatar in another region (D-U62-8) — assert by
  construction (the menu takes the row's id, and rows exist
  only for current-region participants).

**Settings vectors P1–P12** (harness): exact v1 serialize
bytes; parse round-trip; custom values; comments/blank/unknown
keys ignored with spaces trimmed; ns=9 clamps to 4; ns=-1
clamps to 0; ns=abc keeps the default; bool=maybe keeps the
default; missing keys fail safe; empty/NULL text parses to
defaults; NULL out → `LP_INVALID_ARGUMENT`.

**Race vectors R1–R4** (harness reference model): mute before
join held with no phantom participant; join applies the held
mute; mute after join folds straight into the row; leave
clears the held mute.

**Flag vectors F1–F4** (harness reference model): the
`PF_ALLOW_VOICE_CHAT` / `PF_USE_ESTATE_VOICE_CHAN` bits into
`allowsVoice` / `voiceRestricted` for all four combinations.

## §10 — Corrections, gaps, open items

### Corrections (K-U62-1–K-U62-5)

- **K-U62-1 — The predicate never reads the cap.** An earlier
  reading of the verbs as an enablement probe is wrong: a verb
  returning false cannot distinguish "not a moderator" from
  "no cap granted". Enablement reads the context only (§4).
- **K-U62-2 — The "muted" tag is unattributed.** The flag
  conflates moderator mute with the personal-mute echo (K3) —
  the tag must never say who muted, and it must never pick a
  toggle label.
- **K-U62-3 — Mute-all has no readback.** Both all-items are
  always offered; no checkmark, no "mute-all ON" indicator,
  no inference from a fully-muted room.
- **K-U62-4 — The unmute half never re-enables the mic.**
  A shell that re-enables the microphone on unmute would speak
  for a user who never agreed to speak.
- **K-U62-5 — The group-power query is one field, not a
  lambda.** The C ABI carries `group_session_moderator_power`
  for the parcel-owning group only (§4.3) — exact, because
  `isParcelOwnedByAgent` queries only the owner group.

### Gaps (G1–G10, carried from the Windows spec)

- **G1 — Viewer submenu exact labels.** Whether the official
  viewer's "Moderation options" submenu labels match §3.1's
  four strings — check `llfloaterconversation.cpp` + the
  floater's XUI at implementation time.
- **G2 — Viewer notification exact text.** The display string
  for `NearbyVoiceMutedByModerator` — read the viewer's
  `notifications.xml` at implementation time; do not invent it.
- **G3 — Mute-all state readback.** O-B8.12-3 (B8.12
  claim-time pin).
- **G4 — Moderator-mute vs personal-mute split.** Whether
  `lp_voice_participants_json` carries separate flags — a
  W12b-claim question (O-VMM-2).
- **G5 — Parcel-properties request on region entry.** The base
  never requests parcel properties (U-62 landing record);
  parcel owners may never see the menu on grids that do not
  volunteer parcel events (§4.1).
- **G6 — Group-powers timing.** O-B8.12-9 — the group list
  may populate after login; mitigated by D-U62-6, not solved.
- **G7 — Moderator identity in the self-mute event.**
  O-B8.12-7 — whether the SLData `"m"` frame carries a
  moderator id (`llvoicewebrtc.cpp` check at claim time).
- **G8 — Live-grid cap grant.** O-B8.12-5 — whether Agni
  grants `SpatialVoiceModerationRequest`; OpenSim cannot prove
  it. Stage G, Joe-gated.
- **G9 — Participant-list refresh cadence.** Poll vs
  `LP_EVENT_VOICE_PARTICIPANTS` — W12b's decision.
- **G10 — Row personal-mute control (Qt 6).** The exact Qt 6
  control for the row's personal mute is owed by the
  voice-milestone UI pass (§2.4).

### Open items (O-U62-1–O-U62-6)

- **O-U62-1 — Cap-vs-POST failure distinction.** The base's
  `moderate()` collapses "cap not granted" and "POST failed"
  into the same false, and this contract collapses them into
  `LP_NOT_LINKED` too. If a finer distinction is ever wanted
  (the Windows spec §5.3's two status lines), it needs a
  base-side error channel — a claim-time question, not a
  shell invention.
- **O-U62-2 — Self-mute event number.** `LP_EVENT_SELF_MODERATOR_MUTED`
  is decided at the W12b claim (49–51, 55, or 56; D-B8.12.5).
  Until then the poll getter `lp_voice_self_moderator_muted`
  stands in — never invent a number.
- **O-U62-3 — Mute-all readback (G3).** B8.12 claim-time pin
  (O-B8.12-3): ride an existing getter or add one (+1 freeze).
- **O-U62-4 — Parcel-properties request (G5).** Base
  follow-up: send `ParcelPropertiesRequest` on region entry so
  parcel owners see the menu promptly. Owned by the base loop,
  not this spec.
- **O-U62-5 — Voice-processing settings UI.** The Settings ·
  4030 voice-processing section is a separate spec; this menu
  carries no settings item.
- **O-U62-6 — Nameplate trust-rank badge.** The badge next to
  a name in the 3D view / radar is a separate follow-up; this
  spec covers the menu header only (§7).

## §11 — Follow-ups, pointers, verification

**Follow-ups (not this cycle):** Qt 6 moderation menu widget
+ Nearby-voice participant list (`QMenu`/`QListWidget`,
§2); Settings · 4030 voice-processing section (O-U62-5);
nameplate trust-rank badge (O-U62-6); the W12b claim's
participants-getter and event-form decisions (G9, O-U62-2);
the base ParcelProperties-request follow-up (O-U62-4); the
Agni live leg (G8, Joe-gated); the U-32 engine APM half
(WebRTC AudioProcessing::Config, Windows Voice Clarity,
Apple VoiceProcessingIO).

**Verification (this cycle):** harness compiles clean
(`g++ -std=c++17 -Wall -Wextra`, zero warnings) + runs, all
105 stub checks pass (T1a–T1j + extras, T2–T6 fail-closed,
T7 reference model, R1–R4 pending map, F1–F4 flag
derivation, T8 + 12 boundary checks + 6 labels + header
format, suggestLocalMute 7 checks, P1–P12 + serialize guards
+ stateful settings calls). All fourteen prior harnesses
re-run after the stub change, still `base_not_linked` as
expected. Local OpenSim answers on `http://127.0.0.1:9000/`
(HTTP 404 = grid listening). Nothing downloaded; /tmp
harness binaries removed.
