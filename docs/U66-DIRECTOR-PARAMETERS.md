# U-66 Director — Linux parameters (mirror cycle 33)

Qt 6 consumption spec for the Director (§14 U-66), the keyframed
machinima camera. Core side LANDED in linkpoint-base remote main
63b2ca34 (local base-seed de2298c, tree ea642a77; landing record
docs/WORK-QUEUE.md:2416-2488, read-only). This doc is the Linux
shell-side spec: how Qt 6 consumes the C ABI contract in
include/linkpoint_base.h (the "Director" section), in Linux
parameters — resizable desktop window, keyboard-first Tab/Enter/Esc,
XDG config ~/.config/linkpoint/.

The C ABI surface is PROPOSED-ONLY contract names per D66.19 (the
C-ABI reservation is proposed-only; freeze delta +14 session names,
164 -> 178 standalone / 174 -> 188 standing order, recorded in the
header, NOT decided here). No Qt 6 on this VM and no base .so yet —
both pending; the header is a documented target contract the
base-side export must satisfy (as in all prior cycles).

## 1. Core surface (read-only pins, base-seed de2298c)

| Core piece | File:line | C ABI |
|---|---|---|
| DirectorTrack / DirectorKeyframe / DirectorLockTarget, DirectorFormat, DirectorLens, DirectorFocusMode, DirectorIsolation | core/scene/Director.kt | LpDirectorTrack / LpDirectorKeyframe / LpDirectorLockTarget, LpDirectorFormat / LpDirectorJoint / LpDirectorFocusMode / LpDirectorIsolationMode / LpDirectorBackground / LpDirectorLockKind, LpDirectorLens / LpDirectorIsolation |
| Validation | Director.kt:277 | lp_director_validate |
| Pace: totalDuration :232, isStopSegment :236, segmentLength :240, meanSpeed :244, withSegmentDuration :312, withTotalDuration :330, withEvenSpeed :349, withKeyframeTime :380, addKeyframe :415, withoutKeyframe :426; FOV range :441-442; DEFAULT_SEGMENT_SECONDS 3.0 :174 | Director.kt | lp_director_total_duration / segment_count / segment_length / mean_speed / is_stop_segment / pace_total_duration / pace_even_speed / pace_move_keyframe / pace_segment_duration / pace_add_keyframe / pace_delete_keyframe |
| Sampler: sampleAt :38, segmentLength :81, catmullRom :110, nlerp :121, DEFAULT_FOCUS_DISTANCE 10 m :173 | core/scene/DirectorSampler.kt | lp_director_sample_at / catmull_rom / nlerp / segment_length; LpDirectorFrame (mode always Flycam, D66.21) |
| Playback machine: play :107, stop :129, endForTeleport :132, scrubTo :141, resume :154, setLiveLock :167, tick :184, frameIndexAt :283, reset :289; DEFAULT_START_DELAY_MS 2000 :354, END_HOLD_MS 1000 :356, LOCK_SMOOTHING_SECONDS 0.15 :358 | core/scene/DirectorPlayback.kt | lp_director_play / stop / end_for_teleport / scrub_to / resume / set_live_lock / tick / frame_index_at; lp_director_playback_state (echoes IDLE in stub), lp_director_track_time (echoes 0.0) |
| Lock resolver (session implements against the scene) + smoothing 1-exp(-dt/0.15), 1.0 when dancing | DirectorPlayback.kt:184-202, :324-347 | lp_director_resolve_lock (session), lp_director_lock_smoothing_factor (pure), lp_director_lock_well_formed, lp_director_lock_joint_offset, lp_director_joint_bone_name |
| Persistence: FORMAT "linkpoint-director" :35, VERSION 1 :36, saveTrack :38, loadTrack :87 | core/scene/DirectorPersistence.kt | lp_director_track_to_text / track_from_text (pure round-trip pair, D-DIR-L2); lp_director_get_track_text / set_track_text (session live path) |
| Orbit controller: orbit :33, dolly :42, pan :53, cameraState :61, MAX_ELEVATION 89 deg :79, MIN_DISTANCE 0.1 :81, fromCameraState :84 | core/scene/OrbitCamera.kt | LpOrbitState; lp_orbit_from_camera / camera_state / orbit / dolly / pan |
| Roll-aware lookAt :106/:147, withRoll :160, rollRadians :167, rollOf :178 | core/scene/Camera.kt | lp_camera_look_at / look_at_roll / roll_of / with_roll / forward |
| Frame clock: frameIndexAt :34, presentationTimeMs :40 | core/scene/DirectorClock.kt | lp_director_frame_index / frame_presentation_ms (pure); lp_director_frame_index_at (session) |
| Joint rest offsets (AvatarSkeleton chain sums, D-DIR-L5) | core/scene/AvatarSkeleton.kt (mHead :31, mNeck :30, mChest :29, mPelvis :23, mWristLeft :84, mWristRight :103; mTorso :26, mSpine1-4 :24-28, mCollar/Shoulder/Elbow :81-83/:100-102) | lp_director_lock_joint_offset: HEAD (-0.025, 0, 1.683), NECK (-0.025, 0, 1.607), CHEST (-0.015, 0, 1.356), PELVIS (0, 0, 1.067), HAND_LEFT (-0.036, 0.617, 1.521), HAND_RIGHT (-0.036, -0.617, 1.521) |

## 2. Decisions carried (D66.1-D66.24, landing record)

D66.1 positions GLOBAL (region coordinates never stored);
D66.2 per-keyframe lock targets; D66.3 DoF track-level (the
Director's own lens extends U-53 PhotoTools, null = shell default);
D66.4 lock steers rotation only; D66.5 persistence per
'linkpoint-pose' precedent (core owns format, shell owns file);
D66.6 recording shell-side (ffmpeg user-supplied, never shipped);
D66.7 no new event kind; D66.8 RLVa gate via
macroEnforcement.check("director-*") — allow-all until U-42,
checked at start AND per scrub/lock AND per playback tick (a
restriction appearing mid-play ends playback with return to the
pre-play view); D66.9 AgentUpdate camera centre follows the playback
camera during playback only; D66.10 script-camera precedence;
D66.11 uniform Catmull-Rom (tangent weighting by segment duration
unverified, G-U66-5); D66.12 pace (total = sum of traversal
durations); D66.13 focus (lock target when locked, else lens
distance, else 10 m shell default — the distance FIELD stays null
when free with no lens value, even though the focus POSITION sits
10 m ahead); D66.14 lock smoothing 0.15 s (0 for dance steps);
D66.15 roll (roll never changes forward); D66.16 capture shares the
U-65 CmdLine `pos|focus|roll` spec; D66.17 orbit pure core math;
D66.18 notices plain strings; D66.19 C-ABI reservation
PROPOSED-ONLY; D66.20 time edit moves only that keyframe (the
neighbours stay put; only a segment-duration edit moves the tail);
D66.21 playback frames mode Flycam; D66.22 publish stops playback;
D66.23 duration/time invariant (a segment's duration IS the time to
the next keyframe); D66.24 addKeyframe places at the keyframe's own
time.

Linux decisions this chunk: D-DIR-L1 header placement last, after
E-4 (physical order follows the dependency); D-DIR-L2 persistence
has a pure text round-trip pair so the format is checkable without
a session (the session get/set text pair remains the live path);
D-DIR-L3 the track struct carries keyframes as a caller-owned
pointer + count (no fixed cap — tracks are unbounded in core);
lp_director_track_from_text takes the caller's keyframe buffer and
its capacity and points the returned track at it; D-DIR-L4 all
quaternions are float [x, y, z, w], all positions GLOBAL in the
viewer's convention (x = forward, y = left, z = up); D-DIR-L5 the
joint rest offsets are the AvatarSkeleton chain sums (§1 table);
the live pose is not tracked — the rest offset is the honest v1
approximation, as in core; the session adds body yaw + avatar
position; D-DIR-L6 no encoder symbol, no transport symbol, no
grid-send symbol, no event-kind symbol, no RLVa symbol (denials
surface as the session calls returning LP_INVALID_ARGUMENT — the
shell reports the denial text, never the gate); D-DIR-L7 signatures
adapt to this header's session-global convention — no session
handle (cf. D-U65-L6): the base holds one Director track + one
playback machine per session.

## 3. Qt 6 consumption (Linux parameters)

Window: the Director is a dockable panel in the main window
(QDockWidget, resizable desktop window — never a fixed-size phone
sheet) plus the timeline strip as a bottom dock. Keyboard-first:
Tab moves between timeline / keyframe list / transport / format
controls, Enter applies, Esc stops playback (and closes the panel
only when idle — Esc during playback stops playback first, per the
core machine). All sliders step with arrow keys.

Timeline strip + window: QGraphicsView strip, one lane per track
(single track at v1 — the base holds one), keyframes as draggable
diamonds on the time axis, the playhead as a vertical rule, the
current segment highlighted. Dragging a keyframe calls
lp_director_pace_move_keyframe (D66.20 — the neighbours stay put;
the drag clamps to (previous time, next time)); Shift+drag calls
lp_director_pace_segment_duration (moves the tail). The window
shows time / position / rotation-with-roll / fov / duration / stop /
lock per selected keyframe; the time field edits through
lp_director_pace_move_keyframe, never by rewriting the track.

Keyframe capture/apply: "Capture" (Ctrl+Shift+K) builds a
DirectorKeyframe from the live camera state (position, full
rotation with roll, fov) at the playhead time via the shared U-65
CmdLine `pos|focus|roll` spec (D66.16) and inserts it with
lp_director_pace_add_keyframe at the keyframe's own time (D66.24).
"Apply" publishes the track with lp_director_set_track (which
stops playback first; the shell calls lp_director_stop first when
the pre-play view is needed) — publish returns LP_INVALID_ARGUMENT
on a malformed track, and the shell shows the first error string
from lp_director_validate, never a generic failure.

Playback controls: Play / Stop / Loop toggle / Go-to-start /
Go-to-time field / Resume (from a stop-keyframe hold). The shell
ticks lp_director_tick on a ~33 ms QTimer and publishes the
returned LpCameraState through the camera update; `changed == 0`
means idle with no live lock (publish nothing). Play starts from
the pre-play view with the 2 s delay (LP_DIRECTOR_DEFAULT_START_DELAY_MS);
the last view holds 1 s (LP_DIRECTOR_END_HOLD_MS); Loop restarts
with the delay on each loop; a stop keyframe holds until Resume;
teleport / region crossing calls lp_director_end_for_teleport;
Escape / Stop returns the pre-play view. The live lock
(lp_director_set_live_lock) turns the user's own camera with no
keyframe; NULL clears it.

Per-account file: the track text from lp_director_get_track_text is
written to ~/.config/linkpoint/director-<account>.json (XDG config,
per-account — the same precedent as the pose file; the file name
carries the account, never the avatar name in the clear beyond the
account key the shell already uses). Load reads the file and calls
lp_director_set_track_text; load is all-or-nothing — a malformed
record applies nothing and the shell keeps its own track and
reports the file as corrupt (never silently resets the timeline).
The pure lp_director_track_to_text / track_from_text pair is the
test seam for the format, not the live path.

Recorder UI seam: the panel shows the recorder frame clock
(lp_director_frame_index_at at the chosen fps — 24/30/60) and a
Record toggle. The shell captures frames on the playback clock
(the film keeps real time; a late frame is repeated — never skip
to catch up) and encodes with the user's ffmpeg (user-supplied,
never shipped; the shell never bundles an encoder and never
invents an encoder symbol). No recording state is sent to the grid.

Format bars + rule-of-thirds overlay: the 3D view draws the
picture-format bars from lp_director_format_aspect (16:9, 1.85:1,
2:1, 2.39:1, 4:3, 1:1, 9:16) and a rule-of-thirds grid overlay
while the Director panel is open; the bars are view-only geometry
(the aspect is the stored value; bar geometry is the shell's).
Green-screen key color: the isolation key color
(LP_DIRECTOR_KEY_COLOR_DEFAULT "#00FF00", editable per track) is
applied by the M3 renderer when isolation background is FLAT;
isolation application is the renderer's, not the core's — the core
carries it for round-trip only.

Free-camera + photo-window integration: the orbit controller
(lp_orbit_*) drives the free camera — left-drag orbits around the
focus, wheel dollies, right-drag pans; a keyframe captured from
orbit is an ordinary keyframe. The photo window (U-53 PhotoTools)
shares the lens: aperture is DepthOfFieldSettings.maxApertureDiameter,
focus distance is DepthOfFieldSettings.focusDistance, null = shell
default in both cases.

Undo/redo 100 steps: the timeline editor keeps a QUndoStack of
depth LP_DIRECTOR_UNDO_STEPS (100); every pace edit, add, delete,
capture, and lock change is one undo step. Turning even-speed OFF
leaves the durations as they are (the pre-even durations are a
shell undo step — the core does not keep them).

## 4. Test vectors (transliterated from DirectorTest + DirectorPlaybackTest)

Tolerances: vectors 1e-3, quaternions 1e-4, times/durations 1e-9,
fov 1e-5, segment lengths 1e-3. The standard track is (0,0,0) ->
(0,10,0) -> (10,10,0) -> (10,0,0), facing +X, 3 s apart.

- T1 validation: the standard track validates with 0 errors;
  segmentCount is 3.
- T2 first keyframe must stay at 0: [kf(1.0), kf(3.0)] yields 2
  errors (first-not-at-0 AND duration/gap mismatch).
- T3 times must strictly ascend: [0, 3, 3] is invalid.
- T4 non-last duration must be positive: duration 0.0 yields 2
  errors (the rule AND the duration/gap mismatch).
- T5 fov range: 0.1 rad and 3.0 rad invalid, 0.6 rad valid.
- T6 quaternion must be unit: (1,1,1,1) yields 1 error.
- T7 lock well-formed: avatar without joint malformed, avatar
  with head well-formed, object without joint well-formed,
  object with joint malformed.
- T8 blank name ("  ") is invalid.
- T9 total duration: 9.0; the last keyframe's duration (even 5.0)
  is ignored.
- T10 stop segment: stop on kf1 makes segment 1 hold; segments
  0 and 2 do not; total stays 9.0.
- T11 total stretch: 9 s -> 18 s gives times [0,6,12,18] and
  durations [6,6,6].
- T12 even speed: the uneven track (chords 30, ~22.36, 10 m) gets
  equal mean speeds (within 1e-6), total stays 9.0, and the first
  segment's duration exceeds the last's.
- T13 keyframe time: move kf1 to 5.0 s -> times [0,5,6,9],
  durations [5,1]; a move to 100.0 clamps inside (0,6) and leaves
  the tail [6,9]; kf0 never moves.
- T14 segment duration: kf0 3 -> 5 s moves the tail to
  [0,5,8,11], total 11.0.
- T15 add keyframe: insert at 4.5 s -> times [0,3,4.5,6,9], the
  split durations are 1.5 and 1.5; a colliding time or a negative
  time is rejected.
- T16 delete keyframe: deleting the first re-zeros times to
  [0,3,6]; deleting the middle merges to [0,6,9] with the merged
  duration 6.0.
- T17 sampler: Catmull-Rom P0(0,0,0) P1(0,10,0) P2(10,10,0)
  P3(10,0,0) at u=0.5 -> (5, 11.25, 0); sampleAt(4.5) is the
  same vector; straight lines give (5, 10, 0); clamps give
  (0,0,0) below and (10,0,0) above; fov lerps 1.0 -> 1.5 to 1.25
  at 1.5 s; segment length is exactly 10.0 straight and 10.2016
  Catmull-Rom; mean speed is length / 3.
- T18 focus: free at t=0 is (10,0,0) with the distance field
  UNSET (null); lens focus 5 m gives (5,0,0) with distance 5; a
  locked avatar-head target resolving to (100,100,100) makes the
  focus the target with the lock active; a gone target plays free
  at (10,5,0) with the lock inactive.
- T19 frame clock: index 0 at 0 ms and 33 ms, 1 at 34 ms, 3 at
  100 ms, 30 at 1000 ms (30 fps); presentation time of frame 1
  is 33 ms; fps 0 returns -1.
- T20 persistence: the round-trip track (stop on kf1, avatar-head
  lock on kf0, aperture 2.8, focus mode distance, focus 7.5 m,
  chosen isolation on a flat red key, 2.39:1, smooth start/end)
  serializes to 'linkpoint-director' v1 text and parses back
  field-for-field (times 1e-9, positions/quaternions/fov 1e-5);
  rejections: wrong format, wrong version, unknown curve,
  malformed keyframe, invalid track (first keyframe not at 0).
- T21 roll: lookAt with roll pi/4 reads back pi/4; roll 0
  reproduces plain lookAt; withRoll pi/3 reads pi/3, the base
  roll stays 0, and the forward stays (1,0,0); lookAt's forward
  is the normalized focus direction; eye == target returns
  identity; a captured keyframe keeps roll 0.25.
- T22 orbit: fromCameraState round-trips (position and focus
  match, mode Orbit); dolly +2 adds 2, dolly -100 clamps at 0.1;
  elevation clamps at +89 degrees (1.5533430 rad); pan moves the
  focus and keeps the distance.
- T23 joints: the six rest offsets (§1 table); the head offset's
  length and z both exceed 0.1; bone names mHead/mNeck/mChest/
  mPelvis/mWristLeft/mWristRight; the smoothing factor at 1/60 s
  is 0.1052, dancing is 1.0, negative dt is 0.0.
- T24 formats: aspects 16/9, 2.39, 9/16; all seven labels match.

Playback state machine (DirectorPlaybackTest — session functions,
so the harness probes only the constants + frame clock; the machine
itself is a live leg): play from the pre-play view enters DELAY
(2 s), then PLAYING; a stop keyframe holds (track time stays) until
resume; the end holds 1 s (END_HOLD) then returns to the pre-play
view and goes IDLE; Loop restarts with the delay per loop; scrub to
4.5 s publishes the sampled view (5, 11.25, 0); scrub to 7.0 s
continues from there; a gate denial at play leaves the machine
IDLE with the denial recorded ("RLVa restricts the camera" in the
trunk test); teleport ends playback.

## 5. Deliberately NOT declared

No encoder symbol (D66.6 — ffmpeg is user-supplied, never
shipped); no transport symbol; no grid-send symbol (the
track/playback state never leaves the machine — scope guard); no
event-kind symbol (D66.7); no RLVa symbol (the gate is
core-internal); no ObjectAnimation feed symbol (the feed is
base-internal); no per-word / mute / gesture symbol; no
session-handle parameter (D-DIR-L7 — session-global convention);
no fixed keyframe cap (tracks are unbounded in core); no
specular-lobe / V-flip / far-clip symbol (carried gaps, §6).

## 6. Gaps + live legs

Gaps carried: G-U66-5 Catmull-Rom tangent weighting by segment
duration unverified (uniform form is the pinned default, D66.11);
script-camera precedence is a core decision, not a viewer-pinned
fact; Director notices not yet in the U-63 i18n table; Apple
actuals UNVERIFIED-ON-APPLE; the recorder seam rests on unit tests
— no encoder exists in this sandbox; the dance-state signal does
not exist in core yet (isDancing is false at v1 — the lock always
smooths, never snaps per step).

Live legs (wait on the .so + Qt 6 + the Filament 3D view): L1
publish + scrub — publish the standard track, scrub to 4.5 s, the
sampled view is (5, 11.25, 0); capture appends a keyframe at 4.5 s;
play moves the camera along the track live; AgentUpdate camera
centre follows the playback camera on the wire; stop returns the
camera to its pre-play view; L2 lock — a lock on the self avatar's
head steers the camera at the avatar live; a teleport session ends
playback; L3 persistence — the track round-trips through the
per-account file under ~/.config/linkpoint/; L4 recorder — the
frame clock at 30 fps drives a user-supplied ffmpeg encode, late
frames repeat; L5 Qt 6 — the timeline dock panel, format bars +
rule-of-thirds overlay, and undo/redo 100 steps on a machine with
Qt 6.

## 7. Scope guards (core, carried)

A local camera tool — never moves the avatar, never sends the
track/playback state to the grid, never shows another avatar's
name; recording is local capture only. U-72 (replay) is separate —
do not build it; the playback clock is reusable by it, not
re-implemented there.
