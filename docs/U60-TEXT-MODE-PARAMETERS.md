# U-60 Text-only client mode — Linux parameters

Mirror cycle 7, Nov 30, 2026. Design §14, base f6c88047 (local
608cccb). Contract: `include/linkpoint_base.h` (U-60 section).
Harness: `tools/u60_text_mode_harness.cpp` (29 stub checks, all
passing). This doc is the Linux shell's consumption spec — what
the Qt 6 text-mode UI does with the contract. The Qt 6 UI itself
is follow-up; this cycle lands the contract + harness only.

## What U-60 is (and is not)

Radegast 2.54 is the model: a full non-graphical client — chat,
IM, inventory, groups, teleports, search, all without 3D. It is
the only route to a screen-reader-usable Second Life, and the
closest thing to a viewer the flip-phone workflow could ever use.
Second use case: grid admin / script testing / bot accounts.

Linkpoint's core is already UI-independent, so a text shell is
genuinely feasible: the base already covers nearly the whole
surface in common code (chat/friends/nearby StateFlows,
sendChat/sendInstantMessage, full group-chat surface,
searchPeople/Places/Events/Area, inventory fetch + AIS,
teleport/teleportHome/offerTeleport, payResident/payGroup/
payObject, sitOnGround/standUp, PendingOffer accept/decline
incl. script dialogs, mute/profile/voice stores). U-60 closed
the three gaps as additive session verbs: touch/grab, landmark,
gesture/animation-start.

It is NOT a renderer mode: the text shell runs with NO renderer
(ViewerSession is UI-independent by construction; SceneStore
gives the text shell its world model with no Filament instance).
It is NOT an SMS/Telegram front end (design scope guard): the
flip-phone line means a lightweight client.

## The D60.4 rule — downloads only, nearby keeps flowing

`no_asset_fetch` gates DOWNLOADS ONLY. ObjectUpdate still flows
into the SceneStore and the `nearby` list, so the text shell
keeps its world model; nothing is replaced with a placeholder
asset. The gated fetchers: Animation, Material, Mesh, Gesture
(`enabled = { !_textModeSettings.value.noAssetFetch }` in
ViewerSession), AssetFetcher and SoundFetcher (same `enabled`
early-return — while it answers false no request is made at
all, no cache entry is written). Texture downloads flow through
the same AssetFetcher-backed pipeline.

Consequences for the shell:

- The "downloads gated" status-strip indicator reads
  `lp_text_mode_no_asset_fetch()` live, never a cached copy —
  the setting can change mid-session and the fetchers follow it
  at once.
- With the gate on, a gesture cannot play: the fetch refuses
  before any request is made and `lp_play_gesture` returns 0.
  The shell must SAY so in the text UI ("gestures need asset
  downloads — turn off text mode to play them"), not silently
  no-op.
- Baked-texture uploads (central bake) are appearance, not
  scene fetching, and are out of scope for the gate.
- A corrupt per-account settings file fails safe to
  `no_asset_fetch=false` in core (assets fetch) — a bad file
  can never silently blind the client. The shell writes the
  file the core serializes; it never invents its own format.

## Per-account settings file

`~/.config/linkpoint/text-mode-settings` (XDG, per account —
same pattern as the U-56 viewer-mode and U-59 macro files):

```
# linkpoint-text-mode-settings v1
no_asset_fetch=true
```

One field, one line. The shell persists it; the core owns the
shape and the defaults (`no_asset_fetch=false`).

## The text-mode UI (Qt 6, Linux parameters — follow-up, specified here)

Radegast's surface, translated to Linux parameters (resizable
desktop window, keyboard-first, XDG config, password never
stored — see `docs/LINUX-PARAMETERS.md`):

- **Tabs, in Radegast order:** Chat (default on login) /
  Friends / Groups / Inventory / Search / Map. One tab widget;
  every tab is a plain list + text input, no canvas anywhere.
- **Keyboard-first, screen-reader-first:** full Tab order
  through every control; Enter activates/submits; Esc closes a
  dialog or clears the input focus. All text is real Qt text
  (accessible via Qt Accessibility / AT-SPI on Linux) — never
  drawn pixels. This is the accessibility point of the whole
  mode: a screen reader must be able to drive the client.
- **Chat tab:** the nearby chat log as a read-only text view +
  a chat bar. The chat bar's `/lua ...` lines still route to
  `lp_macro_run_command` (U-59) — text mode does not disable
  macros.
- **World menu** (Radegast's World menu, mapped to base verbs
  that already exist or to the U-60 verbs in this contract):
  fly, always run, ground sit (`sitOnGround`), stand
  (`standUp`), stop animations (`lp_stop_all_animations`),
  busy/away, landmark (`lp_create_landmark` / `lp_landmarks_*`
  / `lp_teleport_to_landmark`), teleport home
  (`teleportHome`), display name, parcel/region info, sim
  restart if owner. Fly / always-run / busy / away / display
  name / parcel-region info / sim-restart are shell-side
  follow-up against the base verbs that already exist for
  them; this contract does not add symbols for them.
- **File menu:** upload, second session,
  disconnect/reconnect. Second session and reconnect are
  shell-side session management; no new base symbol.
- **Voice via the Audio window:** the voice gate (cycle 6)
  already decides availability; the Audio window is the
  voice UI, not part of this chunk. TTS/STT speech plug-in is
  shell-side (Qt 6, no base surface — deliberately no symbol
  in this contract).
- **No-asset-fetch toggle:** a Preferences checkbox ("Text
  mode: skip scene-asset downloads") bound to
  `lp_text_mode_set_settings`, plus the status-strip "downloads
  gated" indicator above. Default OFF — a fresh install fetches
  assets; text mode is an explicit opt-in.

## The verbs, and their traps

- **Touch** (`lp_touch_object`): ObjectGrab 117 + ObjectDeGrab
  119, 50 ms apart, one zeroed surface entry — libomv's
  `ClickObject(localID)` shape. A touch is grab + de-grab,
  never a bare grab. The 50 ms gap is base-internal; the shell
  never re-times it.
- **Grab / move / release** (`lp_grab_object` /
  `lp_move_grabbed_object` / `lp_release_grab`): the grab is
  held until release; drag updates go through the move verb.
  The move verb takes the object's FULL id (per the template —
  the shell resolves the local id via SceneStore), and the sim
  caps `time_since_last_ms` at 100. Release sends the SAME
  surface entry the grab sent.
- **Landmarks** (`lp_create_landmark` / `lp_landmarks_count` /
  `lp_landmark_at` / `lp_teleport_to_landmark`): create sends
  CreateInventoryItem 305 with Type/InvType 3 and a zero
  transaction id; the sim builds the landmark asset from where
  the agent stands, so no asset data and no position are sent.
  The created item's id is sim-assigned and arrives via
  UpdateCreateInventoryItem / the folder's next fetch — never
  invented by the shell. Create returns 0 (not sent) when the
  Landmarks folder is not known yet (fetch inventory first) or
  the name is blank. Teleport sends TeleportLandmarkRequest 65
  with the inventory item id.
- **Animations** (`lp_start_animation` / `lp_stop_animation` /
  `lp_stop_all_animations`): AgentAnimation High 5, one
  AnimationList entry per toggle. Stop-all is a PULSE, not an
  AO disable — the AO engine re-asserts its animations on the
  next motion signal. The shell must not present it as turning
  the AO off.
- **Gestures** (`lp_play_gesture` / `lp_play_gesture_asset`):
  by inventory item id (resolved to the asset id) or by asset
  id directly. The v2 asset is fetched through the ViewerAsset
  cap and played step by step (Animation / Sound / Chat /
  Wait); steps are sequential, never parallel. The for-animation
  wait is capped at 30_000 ms (F60.1) — a gesture animation the
  sim never re-signals as ended must not hang the gesture
  forever. Gesture.parse is base-internal and strict (bad
  version / truncated body / negative step count / unknown step
  type returns null, never a half-parsed gesture) — the shell
  has no parse symbol, deliberately.
- **Gesture asset type is 21** (InventoryItem assetType); a
  gesture item's asset id is what `lp_play_gesture_asset`
  takes.

## Must-not-copy / must-not-build

- Do NOT treat "no asset fetch" as "no scene": nearby, chat,
  friends, groups, inventory, search, map and teleports all
  keep working with the gate on. If the text UI goes empty with
  the gate on, the gate is being read as a scene kill — that is
  a bug, not the mode.
- Do NOT invent a landmark id, a gesture asset id, or a
  touch result: every id the shell shows comes from the grid
  or from inventory state.
- Do NOT add a gesture-parse, TTS/STT, tab/menu, or renderer
  symbol to this contract: the parse is base-internal, speech
  is shell-side, tabs/menus are Qt widgets, and the text shell
  has no renderer.
- Do NOT copy the Radegast .NET UI: the model is the surface
  (tabs, menus, verbs), not the toolkit. The Linux shell is
  Qt 6, keyboard-first, XDG config, resizable desktop window.

## Pending (honest, not faked)

- **Qt 6 build** (the text-mode tab UI, World/File menus,
  no-asset-fetch toggle, status-strip indicator): no Qt 6 on
  this VM.
- **Base `.so` link**: the base exports no C ABI yet (no
  @CName exports, no `.so`) — the header is a documented
  target contract the base-side export must satisfy.
- **Live U-60 leg** (settings round-trip + corrupt-file
  fail-safe, gate-on fetcher silence with nearby flowing,
  touch/grab/move/release against scripted objects, landmark
  create/list/teleport, animation toggles, gesture play with
  the gate on and off, 30 s wait cap): waits on the `.so` +
  a live session vs the local OpenSim.
- **The two named shells** (native SwiftUI text shell,
  Kotlin/JVM CLI shell) are shell-side follow-up in their own
  repos, not this one. The Kotlin/JVM CLI shell is the honest
  verification vehicle on this Linux VM — it is not built here.
