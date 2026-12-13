/* Mirror cycle 520: Android PR #387 "Centralize app
 * audio focus coordination and voice recovery".
 * Qt-free exact contract, Linux desktop (C++ Qt6,
 * keyboard-first, XDG config, Filament Vulkan over
 * linkpoint-base linuxX64/linuxArm64 .so C ABI) --
 * translation, never copy. Android origin: PR #387
 * merge aaf71c4159af414b2926d3260ed380963ca9763c,
 * head e4a6e3d568ec9cf22bc9b48d1e98ef17d247ebc0,
 * base c4e8460f4aa1da2d3ee6bfca51ba1e86a6159d8c,
 * 12 files +1189/-66 (exact via PAT gh.py
 * pulls/387+files). Credits c482 VoiceIncomingCall
 * (mic capture as PipeWire stream, incoming-call
 * guards), c512 background notifications, c518
 * presence voiceMuted -- distinct, no duplicate.
 * Camera-bookmark Linux leg still owed; noted, it
 * does not displace this target.
 *
 * D-C520-1: coordinator arbitration. One app-level
 * owner arbitrates voice (Android
 * AUDIOFOCUS_GAIN_TRANSIENT_EXCLUSIVE, usage
 * voice-communication / content speech, no delayed
 * gain) against parcel media (AUDIOFOCUS_GAIN,
 * usage media / content music, no delayed gain,
 * willPauseWhenDucked=false). Media state is
 * exactly GAINED (scale 1.0) / DUCKED (scale 0.2,
 * playback continues) / PAUSED (no output). Voice
 * has priority: requesting voice abandons any held
 * media grant first (no self-inflicted loss) and
 * ducks wanted parcel streams; while voice holds,
 * media NEVER requests its own grant. Parcel music
 * and parcel audio media share ONE media grant --
 * both playing together never pause each other.
 * Normal voice release restores media if still
 * wanted; external permanent loss does not (D-2).
 * Hardened: owner token + generation on every
 * request/callback; a non-owner abandon is a no-op
 * (Android: any caller abandons while voiceFocus-
 * Active, so a second peer connection can kill the
 * first's focus); a failed voice request restores
 * the media grant it pre-empted (Android leaves
 * media ducked/abandoned with no voice holding);
 * a superseded grant abandons only its own token
 * (Android abandons whatever request the bridge
 * currently stores -- possibly the newer one).
 * D-C520-2: external events. Media: GAIN ->
 * GAINED+held, LOSS_TRANSIENT_CAN_DUCK -> DUCKED,
 * LOSS_TRANSIENT -> PAUSED (grant kept, resume on
 * GAIN), LOSS -> PAUSED + permanent latch + grant
 * abandoned. Voice: LOSS_TRANSIENT -> media PAUSED
 * and mic suspended; CAN_DUCK/GAIN -> media
 * DUCKED (voice still holds); LOSS -> voice
 * released as external, media PAUSED + permanent
 * latch, mic suspended. The latch means: no
 * automatic re-request, no stealing focus back
 * from the external app. It clears ONLY on an
 * explicit user recovery (Play/reconnect toggle,
 * D-4) while media is wanted and voice idle (or
 * ducked under voice). Hardened: aggregate
 * wanted false->true (parcel change), cache-reset
 * release, and typing a custom URL do NOT clear
 * the latch (Android clears it on all three, so
 * entering a parcel or resetting cache steals
 * focus back after a permanent loss); recovery
 * with nothing wanted is a no-op that keeps the
 * latch. Stale-generation callbacks are dropped.
 * D-C520-3: voice acquire/reacquire. acquire()
 * returns held-or-not: already acquired returns
 * !focusMuted; a denied request leaves the
 * controller unacquired + focus-muted and does not
 * enter communication mode or routing. Permanent
 * loss releases with externalLoss=true (mode/route
 * restored, media latch set, suspended callback).
 * reacquire(): unacquired -> full acquire;
 * acquired+not muted -> true; acquired+muted ->
 * re-request, and on grant clear suspension,
 * restore communication mode + routing. Unmuting
 * or PTT-on while suspended/not acquired triggers
 * reacquire; grant re-enables the mic track,
 * denial keeps it suspended. Closed peer: no-op.
 * Hardened: reacquire abandons its own stale
 * request token first (Android overwrites the
 * bridge request, leaking the old listener);
 * external-loss release does not restore global
 * mode/speaker over the external owner (Android
 * restores previous mode/speakerphone even when
 * another app took focus); a duplicate suspended
 * notification is not re-emitted on reacquire
 * denial (Android notifies twice on that path).
 * D-C520-4: parcel integration. The player
 * observes media state in its apply snapshot;
 * wanted = musicWanted || mediaWanted (custom URL
 * counts as music even off-parcel; parcel streams
 * need connection). PAUSED -> play=false, URL
 * retained; DUCKED -> both streams' configured
 * volumes x0.2; GAINED -> x1.0. The stream
 * player's own automatic focus handling is OFF
 * (coordinator is sole arbiter) while
 * audio-becoming-noisy (headphones unplugged ->
 * pause) stays ON. Explicit recovery triggers:
 * media toggle to non-FORCE_STOP, music reconnect.
 * Hardened: reconnectActiveStreams also recovers
 * (Android omits it there -- inconsistent with
 * reconnectMusic); local UI sounds go through the
 * same duck/pause gate (Android leaves them
 * uncoordinated, full volume over voice/external).
 * D-C520-5: core mute sync. Platform suspension
 * is a pure callback into core (no platform types
 * in core): audioFocusSuspended state on session
 * and controller; a listener attaching while
 * suspended is replayed true immediately. Suspend:
 * pttActive=false, microphoneMuted=true. Restore:
 * muted = listenOnly || moderatorMuted ||
 * (connected && no mic capture) || (pttEnabled ?
 * !pttActive : openMicMuted) -- manual mute,
 * moderator mute and listen-only are NEVER undone
 * by focus restore; a held PTT does not resume
 * (pttActive was cleared; re-press required,
 * pinned exact). Unmute/PTT-on that fails to
 * reacquire leaves muted=true / pttActive=false
 * but records open-mic intent, so a later restore
 * honours it. Detach resets suspended=false.
 * D-C520-6: routing fallback. Modern path: pick
 * preferred communication device by priority; if
 * none available, CLEAR the explicit device (fall
 * back to system default) and record none --
 * never force a stale target. Legacy path:
 * Bluetooth SCO disconnect resets scoRequested
 * (so the next refresh can restart SCO), speaker
 * off, fallback type recorded. Hardened: the
 * recorded fallback is actually applied as the
 * route target (Android records it only); route
 * refresh after reacquire re-registers the noisy
 * receiver if a permanent-loss release removed it
 * (transient path keeps it; Android reacquire
 * after transient never re-registers -- correct
 * only because it was never removed).
 * D-C520-7: Linux translation. There is no
 * Android-style focus arbiter to request from:
 * PipeWire/WirePlumber and PulseAudio mix by
 * stream role/priority and MAY duck (WirePlumber
 * policy, Pulse module-role-ducking) but neither
 * is guaranteed -- the shell therefore applies
 * D-1 gain/cork itself and never assumes server
 * ducking. Voice stream tagged media.role=
 * Communication, parcel streams media.role=Music
 * (one shared group, D-1); duck = shell gain x0.2
 * on the parcel nodes, pause = cork/suspend the
 * parcel nodes (PipeWire node suspend, Pulse
 * cork), external loss = another Communication
 * stream / route removal / server suspend event.
 * ALSA-direct has no mixing arbitration: voice
 * open failure is the denied-grant path (D-3),
 * media stays paused, no retry loop. Route
 * targets are PipeWire/Pulse device ids; clearing
 * the explicit target returns to server default
 * (D-6); Bluetooth HFP/HSP profile switch is the
 * SCO analogue -- disconnect clears the requested
 * flag so refresh re-proposes it. Config (XDG):
 * audio/duck_volume (default 0.2, sanitized
 * finite clamp 0..1), audio/duck_during_voice
 * (default true; false = pause parcel instead of
 * duck -- a desktop choice Android does not
 * offer, recorded as translation, not parity).
 * Qt6 wiring (QAudioSink/QMediaPlayer gain+cork,
 * device-change signals), PipeWire/Pulse client
 * code and base .so are pending -- contract-only.
 *
 * Defects not copied: (a) non-owner voice abandon
 * kills the owner's focus; (b) failed voice
 * request leaves media ducked/abandoned; (c)
 * superseded-grant abandon can drop the newer
 * request; (d) permanent-loss latch cleared by
 * parcel change / cache reset / custom-URL entry;
 * (e) reacquire leaks the stale request listener;
 * (f) external-loss release restores mode/speaker
 * over the external owner; (g) duplicate suspended
 * notification on reacquire denial; (h)
 * reconnectActiveStreams missing recovery; (i) UI
 * sounds uncoordinated; (j) legacy fallback route
 * recorded but never applied; (k) initial media
 * state GAINED before any grant (Linux: Gained is
 * only reported once held or nothing wanted --
 * see state()); (l) bundled VoiceController
 * detach/join refactor is not audio-focus
 * semantics and is not mirrored here.
 */
#pragma once
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

namespace linkpoint::audiofocus {

inline constexpr int kPr = 387;
inline constexpr const char* kMergeSha =
    "aaf71c4159af414b2926d3260ed380963ca9763c";
inline constexpr const char* kHeadSha =
    "e4a6e3d568ec9cf22bc9b48d1e98ef17d247ebc0";
inline constexpr const char* kBaseSha =
    "c4e8460f4aa1da2d3ee6bfca51ba1e86a6159d8c";
inline constexpr int kFiles = 12;
inline constexpr int kAdditions = 1189;
inline constexpr int kDeletions = 66;
inline constexpr float kDuckVolumeMultiplier = 0.2f;
inline constexpr float kFullVolume = 1.0f;

enum class MediaState { Gained = 0, Ducked = 1, Paused = 2 };
enum class ExternalEvent {
  Gain = 0, LossTransientCanDuck = 1,
  LossTransient = 2, Loss = 3 };
enum class Backend { PipeWire = 0, PulseAudio = 1,
                     AlsaDirect = 2, Unknown = 3 };

inline const char* mediaStateKey(MediaState s) {
  switch (s) {
    case MediaState::Ducked: return "DUCKED";
    case MediaState::Paused: return "PAUSED";
    default: return "GAINED";
  }
}

/* D-C520-7 config sanitize. */
inline float sanitizeDuckVolume(float v) {
  if (!std::isfinite(v)) return kDuckVolumeMultiplier;
  if (v < 0.0f) return 0.0f;
  if (v > 1.0f) return 1.0f;
  return v;
}
inline std::vector<std::string> configKeys() {
  return {"audio/duck_volume", "audio/duck_during_voice"};
}

/* D-C520-1/2 coordinator state machine. Bridge
 * actions are returned as flags for the shell to
 * execute against PipeWire/Pulse (D-7); grant
 * results are fed back by the caller. */
struct Decision {
  MediaState media = MediaState::Gained;
  bool requestMedia = false;
  bool abandonMedia = false;
  bool requestVoice = false;
  bool abandonVoice = false;
  bool applied = true;
};

struct Coordinator {
  bool voiceActive = false;
  bool voiceSuspended = false;
  bool mediaWanted = false;
  bool mediaHeld = false;
  bool mediaLostPermanently = false;
  bool duckDuringVoice = true;
  float duckVolume = kDuckVolumeMultiplier;
  uint64_t voiceOwner = 0;
  uint64_t voiceGeneration = 0;
  uint64_t mediaGeneration = 0;
  MediaState media = MediaState::Gained;

  MediaState state() const {
    if (!mediaWanted) return MediaState::Gained;
    return media;
  }
  bool playAllowed() const {
    return state() != MediaState::Paused;
  }
  float volumeScale() const {
    return state() == MediaState::Ducked
        ? sanitizeDuckVolume(duckVolume) : kFullVolume;
  }
  MediaState voiceMediaState() const {
    return duckDuringVoice ? MediaState::Ducked
                           : MediaState::Paused;
  }

  /* Parcel apply (D-4). explicitRecovery only from
   * a user Play/reconnect action (D-2 hardened). */
  Decision setMediaWanted(bool wanted,
                          bool explicitRecovery = false) {
    Decision d;
    bool wasWanted = mediaWanted;
    mediaWanted = wanted;
    if (!wanted) {
      /* Latch survives wanted toggling (hardened). */
      d.abandonMedia = mediaHeld;
      if (mediaHeld) { mediaHeld = false; mediaGeneration++; }
      media = MediaState::Gained;
    } else if (voiceActive) {
      if (explicitRecovery) mediaLostPermanently = false;
      media = mediaLostPermanently ? MediaState::Paused
                                   : voiceMediaState();
    } else if (mediaHeld) {
      /* keep current Gained/Ducked/Paused-transient */
    } else if (mediaLostPermanently && !explicitRecovery) {
      media = MediaState::Paused;
    } else {
      mediaLostPermanently = false;
      d.requestMedia = true;
      mediaGeneration++;
      /* Optimistic only on grant callback; until
       * then report Paused, never Gained (k). */
      media = MediaState::Paused;
    }
    (void)wasWanted;
    d.media = state();
    return d;
  }

  /* Grant result for a media request (D-1). */
  Decision onMediaGrant(uint64_t generation, bool granted) {
    Decision d;
    if (generation != mediaGeneration) {
      d.applied = false;
      d.abandonMedia = granted; /* own token only (c) */
      d.media = state();
      return d;
    }
    if (voiceActive) {
      d.abandonMedia = granted;
      mediaHeld = false;
      media = mediaLostPermanently ? MediaState::Paused
                                   : voiceMediaState();
    } else if (granted) {
      mediaHeld = true;
      mediaLostPermanently = false;
      media = MediaState::Gained;
    } else {
      mediaHeld = false;
      media = MediaState::Paused;
    }
    d.media = state();
    return d;
  }

  Decision requestVoice(uint64_t owner, bool granted) {
    Decision d;
    d.requestVoice = true;
    d.abandonMedia = mediaHeld;
    if (mediaHeld) { mediaHeld = false; mediaGeneration++; }
    if (mediaWanted) media = voiceMediaState();
    voiceGeneration++;
    if (granted) {
      voiceActive = true;
      voiceSuspended = false;
      voiceOwner = owner;
      if (mediaWanted)
        media = mediaLostPermanently ? MediaState::Paused
                                     : voiceMediaState();
    } else {
      voiceActive = false;
      voiceOwner = 0;
      /* Restore pre-empted media (hardened b). */
      if (mediaWanted && !mediaLostPermanently) {
        d.requestMedia = true;
        mediaGeneration++;
        media = MediaState::Paused;
      } else if (mediaWanted) {
        media = MediaState::Paused;
      }
    }
    d.media = state();
    return d;
  }

  Decision abandonVoice(uint64_t owner,
                        bool externalLoss = false) {
    Decision d;
    if (owner != voiceOwner || !voiceActive) {
      d.applied = false; /* non-owner no-op (a) */
      d.media = state();
      return d;
    }
    d.abandonVoice = true;
    voiceActive = false;
    voiceOwner = 0;
    voiceGeneration++;
    if (externalLoss) {
      if (mediaWanted) {
        mediaLostPermanently = true;
        media = MediaState::Paused;
      }
    } else if (mediaWanted && !mediaLostPermanently) {
      d.requestMedia = true;
      mediaGeneration++;
      media = MediaState::Paused;
    } else if (mediaWanted) {
      media = MediaState::Paused;
    }
    d.media = state();
    return d;
  }

  Decision onVoiceExternal(uint64_t generation,
                           ExternalEvent e) {
    Decision d;
    if (generation != voiceGeneration || !voiceActive) {
      d.applied = false; d.media = state(); return d;
    }
    switch (e) {
      case ExternalEvent::Loss:
        voiceSuspended = true;
        return abandonVoice(voiceOwner, true);
      case ExternalEvent::LossTransient:
        voiceSuspended = true;
        if (mediaWanted) media = MediaState::Paused;
        break;
      case ExternalEvent::LossTransientCanDuck:
      case ExternalEvent::Gain:
        voiceSuspended = e == ExternalEvent::LossTransientCanDuck;
        if (mediaWanted)
          media = mediaLostPermanently ? MediaState::Paused
                                       : voiceMediaState();
        break;
    }
    d.media = state();
    return d;
  }

  Decision onMediaExternal(uint64_t generation,
                           ExternalEvent e) {
    Decision d;
    if (generation != mediaGeneration || voiceActive) {
      d.applied = false; d.media = state(); return d;
    }
    switch (e) {
      case ExternalEvent::Gain:
        mediaHeld = true;
        mediaLostPermanently = false;
        media = MediaState::Gained;
        break;
      case ExternalEvent::LossTransientCanDuck:
        media = MediaState::Ducked;
        break;
      case ExternalEvent::LossTransient:
        media = MediaState::Paused;
        break;
      case ExternalEvent::Loss:
        mediaHeld = false;
        mediaLostPermanently = true;
        mediaGeneration++;
        media = MediaState::Paused;
        d.abandonMedia = true;
        break;
    }
    d.media = state();
    return d;
  }

  /* Explicit user recovery (D-2/4). */
  Decision requestMediaRecovery(bool explicitUserAction) {
    if (!explicitUserAction || !mediaWanted) {
      Decision d; d.applied = false; d.media = state();
      return d;
    }
    return setMediaWanted(true, true);
  }

  Decision release() {
    Decision d;
    d.abandonVoice = voiceActive;
    d.abandonMedia = mediaHeld;
    voiceActive = false; voiceSuspended = false;
    voiceOwner = 0; voiceGeneration++;
    mediaWanted = false; mediaHeld = false;
    mediaLostPermanently = false; mediaGeneration++;
    media = MediaState::Gained;
    d.media = state();
    return d;
  }
};

/* D-C520-3 voice acquire/reacquire decisions. */
enum class VoiceAction { Noop = 0, Acquire = 1,
                         Reacquire = 2, AlreadyHeld = 3 };
inline VoiceAction voiceAction(bool closed, bool acquired,
                               bool focusMuted,
                               bool userWantsMic) {
  if (closed || !userWantsMic) return VoiceAction::Noop;
  if (!acquired) return VoiceAction::Acquire;
  if (focusMuted) return VoiceAction::Reacquire;
  return VoiceAction::AlreadyHeld;
}
struct ReacquireResult {
  bool suspended = true;
  bool restoreModeAndRoute = false;
  bool trackEnabled = false;
  bool notifySuspendedChanged = false;
};
inline ReacquireResult applyReacquire(bool granted,
                                      bool wasSuspended,
                                      bool userWantsMic) {
  ReacquireResult r;
  if (granted) {
    r.suspended = false;
    r.restoreModeAndRoute = true;
    r.trackEnabled = userWantsMic;
    r.notifySuspendedChanged = wasSuspended;
  } else {
    r.suspended = true;
    r.notifySuspendedChanged = !wasSuspended; /* (g) */
  }
  return r;
}

/* D-C520-5 mute reconciliation. */
struct MuteInputs {
  bool listenOnly = false;
  bool moderatorMuted = false;
  bool connected = false;
  bool hasMicCapture = false;
  bool pttEnabled = false;
  bool pttActive = false;
  bool openMicMuted = false;
};
inline bool effectiveMuted(const MuteInputs& in,
                           bool focusSuspended) {
  if (focusSuspended) return true;
  if (in.listenOnly || in.moderatorMuted) return true;
  if (in.connected && !in.hasMicCapture) return true;
  return in.pttEnabled ? !in.pttActive : in.openMicMuted;
}

/* D-C520-6 routing fallback. */
enum class RouteKind { None = 0, BluetoothHeadset = 1,
                       WiredHeadset = 2, UsbHeadset = 3,
                       BuiltinSpeaker = 4,
                       ServerDefault = 5 };
struct RouteDecision {
  RouteKind target = RouteKind::ServerDefault;
  bool clearExplicitTarget = false;
  bool applied = true;
};
inline RouteDecision selectRoute(bool bluetooth,
                                 bool wired, bool usb,
                                 bool builtin) {
  RouteDecision r;
  if (bluetooth) r.target = RouteKind::BluetoothHeadset;
  else if (wired) r.target = RouteKind::WiredHeadset;
  else if (usb) r.target = RouteKind::UsbHeadset;
  else if (builtin) r.target = RouteKind::BuiltinSpeaker;
  else {
    r.target = RouteKind::ServerDefault;
    r.clearExplicitTarget = true;
  }
  return r;
}
struct ScoState {
  bool scoRequested = false;
  bool speakerOn = false;
  RouteKind fallback = RouteKind::None;
  /* Returns the fallback actually applied (j). */
  RouteKind onDisconnected(RouteKind fb) {
    scoRequested = false;
    speakerOn = false;
    fallback = fb;
    return fb;
  }
  bool refreshMayRestartSco(bool bluetoothAvailable) const {
    return bluetoothAvailable && !scoRequested;
  }
};

/* D-C520-7 backend plan: shell-applied, never
 * assumed from the server. */
struct BackendPlan {
  bool serverDuckingAssumed = false;
  bool shellGainApplied = true;
  bool corkOnPaused = true;
  bool roleTagging = true;
  bool clearTargetToDefault = true;
  bool retryLoopOnDenied = false;
};
inline BackendPlan backendPlan(Backend b) {
  BackendPlan p;
  if (b == Backend::AlsaDirect) {
    p.roleTagging = false;
    p.clearTargetToDefault = false;
    p.corkOnPaused = false; /* close/reopen instead */
  }
  if (b == Backend::Unknown) p.roleTagging = false;
  return p;
}
inline const char* voiceRoleTag() { return "Communication"; }
inline const char* mediaRoleTag() { return "Music"; }

inline bool planOk(bool voicePriority, bool sharedMediaGrant,
                   bool permanentLatch, bool explicitRecoveryOnly,
                   bool ownerTokenGuard, bool failedVoiceRestores,
                   bool muteNeverAutoUndone, bool routeClearToDefault,
                   bool shellDuckNotAssumed, bool uiSoundsGated) {
  return voicePriority && sharedMediaGrant && permanentLatch &&
         explicitRecoveryOnly && ownerTokenGuard &&
         failedVoiceRestores && muteNeverAutoUndone &&
         routeClearToDefault && shellDuckNotAssumed &&
         uiSoundsGated;
}

}  // namespace linkpoint::audiofocus
