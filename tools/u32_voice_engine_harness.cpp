/*
 * u32_voice_engine_harness — non-Qt check of the linkpoint-base C ABI
 * U-32 voice media engine surface (design §6 / §14), mirror cycle 70.
 *
 * SPDX-License-Identifier: MIT
 *
 * Calls the lp_voice_apm_* pure resolver against the labelled stub
 * and reports what it returns. The vectors are transcribed from the
 * Android trunk's VoiceApmConfigTest (8/8, session 272, remote
 * aee881cb) — defaultsMapToViewerInitialConfig, echoOffDisables-
 * EchoCancellerOnly, agcOffDisablesGainController2Only, noiseNone-
 * DisablesSuppressionWithNoLevel, noiseLevelsMapToNativeLevels,
 * allOffStillKeepsViewerInvariants, outOfRangeLevelCoercesInstead-
 * OfCrashing, fileRoundTripPreservesThePlan — plus the engine-
 * boundary contract pins (max-bundle obligation, hardware
 * processing off, install point / no-engine joins).
 *
 * The stub computes the pure resolver for real (it is pure math
 * over the U-62 settings); every engine call fails honestly as
 * LP_NOT_LINKED because no engine exists here. Against the real
 * linkpoint-base.so (once the base exports the ABI) the same
 * binary shape exercises the real surface; the live legs are
 * specified in docs/U32-VOICE-ENGINE-PARAMETERS.md.
 *
 * Traps this harness pins (do not "fix" them): AGC1 is ALWAYS
 * false even when AGC2 is off — the viewer never enables it;
 * adaptive_digital is ALWAYS true; NS NONE disables the component
 * and carries NO level (LP_APM_NS_NONE, not a native level); the
 * out-of-range coerce is defensive only (the U-62 parse already
 * clamps); 48 kHz / 2 channels is a constant, never a knob; the
 * Java bundlePolicy BALANCED default is Java-SDK-specific and is
 * NOT a Linux fact — only the max-bundle obligation transfers.
 * The SunShadowOptions FloatArray equals() KDoc note in the trunk
 * commit is trunk-only, NOT a mirror item — nothing about it here.
 */

#include <cstdint>
#include <cstdio>
#include <cstring>

#include "linkpoint_base.h"

static int failures = 0;

static void check(const char* name, int condition) {
    std::printf("  [%s] %s\n", condition ? "ok" : "FAIL", name);
    if (!condition) failures++;
}

static LpVoiceProcessingSettings u32_settings(int32_t echo, int32_t agc,
                                              int32_t ns) {
    LpVoiceProcessingSettings s;
    s.echo_cancellation = echo;
    s.automatic_gain_control = agc;
    s.noise_suppression_level = ns;
    return s;
}

static void u32_check_invariants(const char* tag,
                                 const LpVoiceApmConfig* plan) {
    char name[96];
    std::snprintf(name, sizeof(name), "%s: mobile_mode false", tag);
    check(name, plan->echo_canceller_mobile_mode == 0);
    std::snprintf(name, sizeof(name), "%s: AGC1 false", tag);
    check(name, plan->gain_controller1_enabled == 0);
    std::snprintf(name, sizeof(name), "%s: adaptive_digital true", tag);
    check(name, plan->gain_controller2_adaptive_digital == 1);
    std::snprintf(name, sizeof(name), "%s: high_pass_filter true", tag);
    check(name, plan->high_pass_filter_enabled == 1);
    std::snprintf(name, sizeof(name), "%s: transient_suppression true", tag);
    check(name, plan->transient_suppression_enabled == 1);
    std::snprintf(name, sizeof(name), "%s: multi-channel render", tag);
    check(name, plan->pipeline_multi_channel_render == 1);
    std::snprintf(name, sizeof(name), "%s: multi-channel capture", tag);
    check(name, plan->pipeline_multi_channel_capture == 1);
    std::snprintf(name, sizeof(name), "%s: 48000 Hz", tag);
    check(name, plan->sample_rate_hz == 48000);
    std::snprintf(name, sizeof(name), "%s: 2 channels", tag);
    check(name, plan->channels == 2);
}

int main() {
    LpVoiceApmConfig plan;
    LpStatus rc;

    /* --- T1: defaultsMapToViewerInitialConfig (viewer defaults
     * echo on, AGC on, NS VeryHigh). --- */
    LpVoiceProcessingSettings def = u32_settings(1, 1, LP_VOICE_NS_VERY_HIGH);
    rc = lp_voice_apm_from_settings(&def, &plan);
    check("T1: defaults rc LP_OK", rc == LP_OK);
    check("T1: echo on", plan.echo_canceller_enabled == 1);
    check("T1: AGC2 on", plan.gain_controller2_enabled == 1);
    check("T1: NS enabled", plan.noise_suppression_enabled == 1);
    check("T1: NS level VERY_HIGH",
          plan.noise_suppression_level == LP_APM_NS_VERY_HIGH);
    u32_check_invariants("T1", &plan);

    /* --- T2: echoOffDisablesEchoCancellerOnly. --- */
    LpVoiceProcessingSettings no_echo = u32_settings(0, 1, LP_VOICE_NS_VERY_HIGH);
    rc = lp_voice_apm_from_settings(&no_echo, &plan);
    check("T2: echo-off rc LP_OK", rc == LP_OK);
    check("T2: echo off", plan.echo_canceller_enabled == 0);
    check("T2: AGC2 still on", plan.gain_controller2_enabled == 1);
    check("T2: NS still enabled", plan.noise_suppression_enabled == 1);
    check("T2: NS level still VERY_HIGH",
          plan.noise_suppression_level == LP_APM_NS_VERY_HIGH);

    /* --- T3: agcOffDisablesGainController2Only. --- */
    LpVoiceProcessingSettings no_agc = u32_settings(1, 0, LP_VOICE_NS_VERY_HIGH);
    rc = lp_voice_apm_from_settings(&no_agc, &plan);
    check("T3: agc-off rc LP_OK", rc == LP_OK);
    check("T3: AGC2 off", plan.gain_controller2_enabled == 0);
    check("T3: echo still on", plan.echo_canceller_enabled == 1);
    check("T3: NS still enabled", plan.noise_suppression_enabled == 1);
    /* AGC1 stays off even when AGC2 is off — the viewer never
     * enables it. */
    check("T3: AGC1 still off", plan.gain_controller1_enabled == 0);

    /* --- T4: noiseNoneDisablesSuppressionWithNoLevel. --- */
    LpVoiceProcessingSettings no_ns = u32_settings(1, 1, LP_VOICE_NS_NONE);
    rc = lp_voice_apm_from_settings(&no_ns, &plan);
    check("T4: ns-none rc LP_OK", rc == LP_OK);
    check("T4: NS disabled", plan.noise_suppression_enabled == 0);
    check("T4: NS level NONE (no level applies)",
          plan.noise_suppression_level == LP_APM_NS_NONE);
    check("T4: echo still on", plan.echo_canceller_enabled == 1);
    check("T4: AGC2 still on", plan.gain_controller2_enabled == 1);

    /* --- T5: noiseLevelsMapToNativeLevels (1..4). --- */
    const int32_t levels[4] = {LP_VOICE_NS_LOW, LP_VOICE_NS_MODERATE,
                               LP_VOICE_NS_HIGH, LP_VOICE_NS_VERY_HIGH};
    const LpVoiceApmNsLevel native_levels[4] = {
        LP_APM_NS_LOW, LP_APM_NS_MODERATE, LP_APM_NS_HIGH,
        LP_APM_NS_VERY_HIGH};
    for (int i = 0; i < 4; i++) {
        LpVoiceProcessingSettings s = u32_settings(1, 1, levels[i]);
        rc = lp_voice_apm_from_settings(&s, &plan);
        char name[96];
        std::snprintf(name, sizeof(name), "T5: level %d enabled",
                      static_cast<int>(levels[i]));
        check(name, rc == LP_OK && plan.noise_suppression_enabled == 1);
        std::snprintf(name, sizeof(name), "T5: level %d native mapping",
                      static_cast<int>(levels[i]));
        check(name, plan.noise_suppression_level == native_levels[i]);
    }

    /* --- T6: allOffStillKeepsViewerInvariants. --- */
    LpVoiceProcessingSettings all_off = u32_settings(0, 0, LP_VOICE_NS_NONE);
    rc = lp_voice_apm_from_settings(&all_off, &plan);
    check("T6: all-off rc LP_OK", rc == LP_OK);
    check("T6: echo off", plan.echo_canceller_enabled == 0);
    check("T6: AGC2 off", plan.gain_controller2_enabled == 0);
    check("T6: NS disabled", plan.noise_suppression_enabled == 0);
    check("T6: NS level NONE",
          plan.noise_suppression_level == LP_APM_NS_NONE);
    u32_check_invariants("T6", &plan);

    /* --- T7: outOfRangeLevelCoercesInsteadOfCrashing. --- */
    LpVoiceProcessingSettings too_high = u32_settings(1, 1, 99);
    rc = lp_voice_apm_from_settings(&too_high, &plan);
    check("T7: level 99 rc LP_OK", rc == LP_OK);
    check("T7: level 99 enabled", plan.noise_suppression_enabled == 1);
    check("T7: level 99 coerces to VERY_HIGH",
          plan.noise_suppression_level == LP_APM_NS_VERY_HIGH);
    LpVoiceProcessingSettings too_low = u32_settings(1, 1, -3);
    rc = lp_voice_apm_from_settings(&too_low, &plan);
    check("T7: level -3 rc LP_OK", rc == LP_OK);
    check("T7: level -3 disabled", plan.noise_suppression_enabled == 0);
    check("T7: level -3 coerces to NONE",
          plan.noise_suppression_level == LP_APM_NS_NONE);

    /* --- T8: fileRoundTripPreservesThePlan (echo off, AGC on,
     * NS HIGH -> serialize -> parse -> plan). --- */
    LpVoiceProcessingSettings rt = u32_settings(0, 1, LP_VOICE_NS_HIGH);
    char text[256];
    rc = lp_voice_processing_serialize(&rt, text, sizeof(text));
    check("T8: serialize rc LP_OK", rc == LP_OK);
    LpVoiceProcessingSettings parsed;
    rc = lp_voice_processing_parse(text, &parsed);
    check("T8: parse rc LP_OK", rc == LP_OK);
    rc = lp_voice_apm_from_settings(&parsed, &plan);
    check("T8: plan rc LP_OK", rc == LP_OK);
    check("T8: echo off after round-trip",
          plan.echo_canceller_enabled == 0);
    check("T8: AGC2 on after round-trip",
          plan.gain_controller2_enabled == 1);
    check("T8: NS enabled after round-trip",
          plan.noise_suppression_enabled == 1);
    check("T8: NS level HIGH after round-trip",
          plan.noise_suppression_level == LP_APM_NS_HIGH);

    /* --- Constants: the plan's fixed values + level parity. --- */
    check("C1: sample rate 48000",
          LP_VOICE_APM_SAMPLE_RATE_HZ == 48000);
    check("C2: 2 channels", LP_VOICE_APM_CHANNELS == 2);
    check("C3: mic capture stop delay 40 ms",
          LP_VOICE_MIC_CAPTURE_STOP_DELAY_MS == 40);
    check("C4: APM NS levels match U-62 NS levels",
          LP_APM_NS_NONE == LP_VOICE_NS_NONE &&
              LP_APM_NS_LOW == LP_VOICE_NS_LOW &&
              LP_APM_NS_MODERATE == LP_VOICE_NS_MODERATE &&
              LP_APM_NS_HIGH == LP_VOICE_NS_HIGH &&
              LP_APM_NS_VERY_HIGH == LP_VOICE_NS_VERY_HIGH);

    /* --- lp_voice_apm_defaults: the viewer initial Config. --- */
    rc = lp_voice_apm_defaults(&plan);
    check("D1: defaults rc LP_OK", rc == LP_OK);
    check("D2: defaults echo on", plan.echo_canceller_enabled == 1);
    check("D3: defaults AGC2 on", plan.gain_controller2_enabled == 1);
    check("D4: defaults NS enabled", plan.noise_suppression_enabled == 1);
    check("D5: defaults NS VERY_HIGH",
          plan.noise_suppression_level == LP_APM_NS_VERY_HIGH);
    check("D6: defaults 48000 Hz", plan.sample_rate_hz == 48000);
    check("D7: defaults 2 channels", plan.channels == 2);

    /* --- NULL-argument validation. --- */
    rc = lp_voice_apm_from_settings(nullptr, &plan);
    check("V1: NULL settings -> LP_INVALID_ARGUMENT",
          rc == LP_INVALID_ARGUMENT);
    rc = lp_voice_apm_from_settings(&def, nullptr);
    check("V2: NULL out -> LP_INVALID_ARGUMENT",
          rc == LP_INVALID_ARGUMENT);
    rc = lp_voice_apm_defaults(nullptr);
    check("V3: defaults NULL out -> LP_INVALID_ARGUMENT",
          rc == LP_INVALID_ARGUMENT);

    /* --- Engine-boundary pins: the obligation, the hardware line,
     * and the no-engine install point. --- */
    check("B1: engine requires max-bundle (obligation, always 1)",
          lp_voice_engine_requires_max_bundle() == 1);
    check("B2: hardware processing off (software APM only)",
          lp_voice_apm_hardware_processing_off() == 1);
    int32_t installed = -1;
    rc = lp_voice_engine_installed(&installed);
    check("B3: engine_installed LP_OK, no engine (0)",
          rc == LP_OK && installed == 0);
    rc = lp_voice_processing_apply(&def);
    check("B4: processing_apply LP_NOT_LINKED (no engine)",
          rc == LP_NOT_LINKED);
    rc = lp_voice_join_local(-1, 0);
    check("B5: join_local LP_NOT_LINKED (\"No voice engine installed\")",
          rc == LP_NOT_LINKED);

    std::printf("u32_voice_engine_harness: %s (%d failures)\n",
                failures == 0 ? "PASS" : "FAIL", failures);
    return failures == 0 ? 0 : 1;
}
