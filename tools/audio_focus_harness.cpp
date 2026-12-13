/* Mirror cycle 520 harness: PR #387 audio focus. */
#include "linkpoint_linux/AudioFocus.h"
#include "linkpoint_base.h"
#include <cmath>
#include <cstdio>
#include <cstring>
using namespace linkpoint::audiofocus;
static int fails = 0;
static void ck(const char* n, bool ok) {
  printf("[%s] %s\n", ok ? "ok" : "FAIL", n);
  if (!ok) fails++;
}
static Coordinator mediaPlaying() {
  Coordinator c;
  auto d = c.setMediaWanted(true);
  c.onMediaGrant(c.mediaGeneration, true);
  (void)d;
  return c;
}
int main() {
  ck("pr 387", kPr == 387);
  ck("merge sha len", std::strlen(kMergeSha) == 40);
  ck("head sha len", std::strlen(kHeadSha) == 40);
  ck("base is c519 merge", std::strcmp(kBaseSha,
     "c4e8460f4aa1da2d3ee6bfca51ba1e86a6159d8c") == 0);
  ck("constants exact", kFiles == 12 && kAdditions == 1189 &&
     kDeletions == 66 && kDuckVolumeMultiplier == 0.2f &&
     kFullVolume == 1.0f);
  ck("state keys", std::strcmp(mediaStateKey(MediaState::Gained),
     "GAINED") == 0 && std::strcmp(
     mediaStateKey(MediaState::Ducked), "DUCKED") == 0 &&
     std::strcmp(mediaStateKey(MediaState::Paused),
     "PAUSED") == 0);
  ck("config keys", configKeys().size() == 2 &&
     configKeys()[0] == "audio/duck_volume" &&
     configKeys()[1] == "audio/duck_during_voice");
  ck("duck sanitize nan", sanitizeDuckVolume(NAN) == 0.2f);
  ck("duck sanitize inf", sanitizeDuckVolume(INFINITY) == 0.2f);
  ck("duck sanitize clamp", sanitizeDuckVolume(-1.0f) == 0.0f &&
     sanitizeDuckVolume(2.0f) == 1.0f &&
     sanitizeDuckVolume(0.5f) == 0.5f);
  /* D-C520-1 arbitration */
  { Coordinator c;
    ck("idle gained no output claim",
       c.state() == MediaState::Gained && !c.mediaHeld);
    auto d = c.setMediaWanted(true);
    ck("media request issued", d.requestMedia);
    ck("pending grant not gained",
       c.state() == MediaState::Paused && !c.playAllowed());
    d = c.onMediaGrant(c.mediaGeneration, true);
    ck("grant gained held", d.media == MediaState::Gained &&
       c.mediaHeld && c.playAllowed() &&
       c.volumeScale() == 1.0f);
    d = c.setMediaWanted(true);
    ck("shared grant no re-request", !d.requestMedia &&
       c.state() == MediaState::Gained); }
  { Coordinator c;
    c.setMediaWanted(true);
    auto d = c.onMediaGrant(c.mediaGeneration, false);
    ck("media denied paused", d.media == MediaState::Paused &&
       !c.mediaHeld && !c.playAllowed()); }
  { Coordinator c = mediaPlaying();
    auto d = c.requestVoice(7, true);
    ck("voice abandons media grant", d.abandonMedia &&
       d.requestVoice && !c.mediaHeld);
    ck("voice ducks parcel 0.2",
       c.state() == MediaState::Ducked &&
       c.volumeScale() == 0.2f && c.playAllowed());
    d = c.setMediaWanted(true);
    ck("no media request under voice", !d.requestMedia &&
       c.state() == MediaState::Ducked);
    d = c.abandonVoice(7, false);
    ck("normal release restores media", d.abandonVoice &&
       d.requestMedia && !c.voiceActive);
    d = c.onMediaGrant(c.mediaGeneration, true);
    ck("restored gained", d.media == MediaState::Gained); }
  { Coordinator c = mediaPlaying();
    c.duckDuringVoice = false;
    c.requestVoice(7, true);
    ck("duck off pauses parcel",
       c.state() == MediaState::Paused && !c.playAllowed()); }
  { Coordinator c = mediaPlaying();
    auto d = c.requestVoice(7, false);
    ck("failed voice restores media request",
       d.requestMedia && !c.voiceActive && c.voiceOwner == 0);
    d = c.onMediaGrant(c.mediaGeneration, true);
    ck("failed voice media back gained",
       d.media == MediaState::Gained); }
  { Coordinator c = mediaPlaying();
    c.requestVoice(7, true);
    auto d = c.abandonVoice(9, false);
    ck("non-owner abandon no-op", !d.applied &&
       !d.abandonVoice && c.voiceActive &&
       c.state() == MediaState::Ducked);
    d = c.abandonVoice(7, false);
    ck("owner abandon works", d.applied && !c.voiceActive); }
  { Coordinator c;
    c.setMediaWanted(true);
    uint64_t stale = c.mediaGeneration;
    c.setMediaWanted(false);
    c.setMediaWanted(true);
    auto d = c.onMediaGrant(stale, true);
    ck("superseded grant dropped own token",
       !d.applied && d.abandonMedia && !c.mediaHeld); }
  { Coordinator c = mediaPlaying();
    auto d = c.setMediaWanted(false);
    ck("unwanted abandons grant", d.abandonMedia &&
       !c.mediaHeld && c.state() == MediaState::Gained); }
  /* D-C520-2 external events + latch */
  { Coordinator c = mediaPlaying();
    auto d = c.onMediaExternal(c.mediaGeneration,
        ExternalEvent::LossTransientCanDuck);
    ck("media can-duck ducks", d.media == MediaState::Ducked &&
       c.volumeScale() == 0.2f);
    d = c.onMediaExternal(c.mediaGeneration,
        ExternalEvent::Gain);
    ck("media gain restores", d.media == MediaState::Gained);
    d = c.onMediaExternal(c.mediaGeneration,
        ExternalEvent::LossTransient);
    ck("media transient pauses keeps grant",
       d.media == MediaState::Paused && c.mediaHeld);
    c.onMediaExternal(c.mediaGeneration, ExternalEvent::Gain);
    d = c.onMediaExternal(c.mediaGeneration,
        ExternalEvent::Loss);
    ck("media loss latch abandons", d.abandonMedia &&
       c.mediaLostPermanently && !c.mediaHeld &&
       c.state() == MediaState::Paused);
    d = c.setMediaWanted(true);
    ck("apply does not steal back", !d.requestMedia &&
       c.state() == MediaState::Paused);
    c.setMediaWanted(false);
    d = c.setMediaWanted(true);
    ck("parcel change does not clear latch",
       !d.requestMedia && c.mediaLostPermanently);
    d = c.requestMediaRecovery(false);
    ck("non-explicit recovery no-op", !d.applied &&
       c.mediaLostPermanently);
    d = c.requestMediaRecovery(true);
    ck("explicit recovery requests", d.requestMedia &&
       !c.mediaLostPermanently);
    d = c.onMediaGrant(c.mediaGeneration, true);
    ck("recovery gained", d.media == MediaState::Gained); }
  { Coordinator c;
    auto d = c.requestMediaRecovery(true);
    ck("recovery nothing wanted no-op", !d.applied &&
       !d.requestMedia); }
  { Coordinator c = mediaPlaying();
    c.requestVoice(7, true);
    auto d = c.onVoiceExternal(c.voiceGeneration,
        ExternalEvent::LossTransient);
    ck("voice transient pauses media suspends",
       d.media == MediaState::Paused && c.voiceSuspended &&
       c.voiceActive);
    d = c.onVoiceExternal(c.voiceGeneration,
        ExternalEvent::Gain);
    ck("voice gain re-ducks", d.media == MediaState::Ducked &&
       !c.voiceSuspended);
    d = c.onVoiceExternal(c.voiceGeneration,
        ExternalEvent::LossTransientCanDuck);
    ck("voice can-duck ducks suspends mic",
       d.media == MediaState::Ducked && c.voiceSuspended);
    d = c.onVoiceExternal(c.voiceGeneration + 99,
        ExternalEvent::Loss);
    ck("stale voice callback dropped", !d.applied &&
       c.voiceActive);
    d = c.onVoiceExternal(c.voiceGeneration,
        ExternalEvent::Loss);
    ck("voice loss external latch", !c.voiceActive &&
       c.mediaLostPermanently &&
       c.state() == MediaState::Paused && d.abandonVoice);
    d = c.setMediaWanted(true);
    ck("no steal after voice loss", !d.requestMedia); }
  { Coordinator c = mediaPlaying();
    c.requestVoice(7, true);
    auto d = c.abandonVoice(7, true);
    ck("external abandon no media restore",
       !d.requestMedia && c.mediaLostPermanently &&
       c.state() == MediaState::Paused); }
  { Coordinator c = mediaPlaying();
    auto d = c.release();
    ck("release abandons both", d.abandonMedia &&
       !c.mediaWanted && !c.mediaHeld);
    c.requestVoice(7, true);
    d = c.release();
    ck("release voice", d.abandonVoice && !c.voiceActive &&
       c.voiceOwner == 0); }
  /* D-C520-3 voice actions */
  ck("action closed noop",
     voiceAction(true, false, true, true) == VoiceAction::Noop);
  ck("action unwanted noop",
     voiceAction(false, false, true, false) == VoiceAction::Noop);
  ck("action unacquired acquire",
     voiceAction(false, false, true, true) ==
     VoiceAction::Acquire);
  ck("action suspended reacquire",
     voiceAction(false, true, true, true) ==
     VoiceAction::Reacquire);
  ck("action held already",
     voiceAction(false, true, false, true) ==
     VoiceAction::AlreadyHeld);
  { auto r = applyReacquire(true, true, true);
    ck("reacquire grant restores", !r.suspended &&
       r.restoreModeAndRoute && r.trackEnabled &&
       r.notifySuspendedChanged); }
  { auto r = applyReacquire(true, true, false);
    ck("reacquire grant muted user track off",
       !r.suspended && !r.trackEnabled); }
  { auto r = applyReacquire(false, true, true);
    ck("reacquire denial stays no dup notify",
       r.suspended && !r.trackEnabled &&
       !r.notifySuspendedChanged &&
       !r.restoreModeAndRoute); }
  { auto r = applyReacquire(false, false, true);
    ck("denial fresh suspend notifies",
       r.suspended && r.notifySuspendedChanged); }
  /* D-C520-5 mute sync */
  { MuteInputs in; in.connected = true; in.hasMicCapture = true;
    ck("open mic unmuted", !effectiveMuted(in, false));
    ck("suspended always muted", effectiveMuted(in, true));
    in.openMicMuted = true;
    ck("manual mute survives restore",
       effectiveMuted(in, false));
    in.openMicMuted = false; in.moderatorMuted = true;
    ck("moderator mute survives", effectiveMuted(in, false));
    in.moderatorMuted = false; in.listenOnly = true;
    ck("listen only muted", effectiveMuted(in, false));
    in.listenOnly = false; in.hasMicCapture = false;
    ck("connected no capture muted", effectiveMuted(in, false));
    in.hasMicCapture = true; in.pttEnabled = true;
    ck("ptt idle muted", effectiveMuted(in, false));
    in.pttActive = true;
    ck("ptt active unmuted", !effectiveMuted(in, false));
    ck("ptt suspended muted", effectiveMuted(in, true));
    in.pttActive = false;
    ck("ptt cleared no auto resume", effectiveMuted(in, false)); }
  /* D-C520-6 routing */
  ck("route bluetooth first",
     selectRoute(true, true, true, true).target ==
     RouteKind::BluetoothHeadset);
  ck("route wired next",
     selectRoute(false, true, true, true).target ==
     RouteKind::WiredHeadset);
  ck("route usb next",
     selectRoute(false, false, true, true).target ==
     RouteKind::UsbHeadset);
  ck("route builtin next",
     selectRoute(false, false, false, true).target ==
     RouteKind::BuiltinSpeaker);
  { auto r = selectRoute(false, false, false, false);
    ck("route none clears to default",
       r.target == RouteKind::ServerDefault &&
       r.clearExplicitTarget); }
  { ScoState s; s.scoRequested = true; s.speakerOn = true;
    RouteKind applied = s.onDisconnected(
        RouteKind::WiredHeadset);
    ck("sco disconnect resets applies fallback",
       !s.scoRequested && !s.speakerOn &&
       applied == RouteKind::WiredHeadset &&
       s.fallback == RouteKind::WiredHeadset);
    ck("sco refresh may restart",
       s.refreshMayRestartSco(true) &&
       !s.refreshMayRestartSco(false));
    s.scoRequested = true;
    ck("sco requested no restart",
       !s.refreshMayRestartSco(true)); }
  /* D-C520-7 backend plan */
  { auto p = backendPlan(Backend::PipeWire);
    ck("pipewire shell duck role cork",
       !p.serverDuckingAssumed && p.shellGainApplied &&
       p.corkOnPaused && p.roleTagging &&
       p.clearTargetToDefault && !p.retryLoopOnDenied); }
  { auto p = backendPlan(Backend::PulseAudio);
    ck("pulse same contract", p.shellGainApplied &&
       p.roleTagging && !p.serverDuckingAssumed); }
  { auto p = backendPlan(Backend::AlsaDirect);
    ck("alsa no role no cork no retry", !p.roleTagging &&
       !p.corkOnPaused && !p.retryLoopOnDenied &&
       p.shellGainApplied); }
  ck("role tags", std::strcmp(voiceRoleTag(),
     "Communication") == 0 && std::strcmp(mediaRoleTag(),
     "Music") == 0);
  ck("plan ok", planOk(1,1,1,1,1,1,1,1,1,1));
  ck("plan rejects latch steal",
     !planOk(1,1,1,0,1,1,1,1,1,1));
  ck("plan rejects assumed server duck",
     !planOk(1,1,1,1,1,1,1,1,0,1));
  ck("plan rejects ungated ui sounds",
     !planOk(1,1,1,1,1,1,1,1,1,0));
  /* C ABI */
  { int64_t v = -1;
    ck("abi constant pr",
       lp_c520_audiofocus_constant(0, &v) == LP_OK && v == 387);
    ck("abi constant duck milli",
       lp_c520_audiofocus_constant(1, &v) == LP_OK && v == 200);
    ck("abi constant files",
       lp_c520_audiofocus_constant(2, &v) == LP_OK && v == 12);
    ck("abi constant bad",
       lp_c520_audiofocus_constant(99, &v) != LP_OK);
    ck("abi constant null",
       lp_c520_audiofocus_constant(0, nullptr) != LP_OK); }
  { const char* s = nullptr;
    ck("abi string header", lp_c520_audiofocus_string(0, &s) ==
       LP_OK && std::strstr(s, "AudioFocus.h"));
    ck("abi string role", lp_c520_audiofocus_string(3, &s) ==
       LP_OK && std::strcmp(s, "Communication") == 0);
    ck("abi string bad", lp_c520_audiofocus_string(99, &s) !=
       LP_OK); }
  { int32_t out = -1;
    /* packed mediaState*10 + voiceAction */
    ck("abi decision voice ducks reacquire",
       lp_c520_audiofocus_decision(1,1,1,1,&out) == LP_OK &&
       out == 12);
    ck("abi decision media gained held",
       lp_c520_audiofocus_decision(0,1,0,1,&out) == LP_OK &&
       out == 3);
    ck("abi decision bad",
       lp_c520_audiofocus_decision(9,1,1,1,&out) != LP_OK); }
  { int32_t out = -1;
    ck("abi plan", lp_c520_audiofocus_plan(1,1,1,1,1,1,1,1,1,1,
       &out) == LP_OK && out == 1);
    ck("abi plan reject",
       lp_c520_audiofocus_plan(1,1,1,0,1,1,1,1,1,1,&out) ==
       LP_OK && out == 0); }
  printf("%s audio_focus_harness\n", fails ? "FAIL" : "PASS");
  return fails ? 1 : 0;
}
