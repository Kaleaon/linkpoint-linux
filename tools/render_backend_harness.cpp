/*
 * render_backend_harness — non-Qt check of the 3D RENDERING
 * BACKEND SELECTOR (mirror cycle 177, Dec 5, 2026): Android
 * 24c0ee3d15400dcffae0caa6d9c50744781fa69e "feat: implement
 * 3D rendering backend selector" (parent 6d1e7a7f; 32 files,
 * +7869/-783).
 *
 * SPDX-License-Identifier: MIT
 *
 * THE TRUNK CHANGE (verified from the source at 24c0ee3,
 * not from the brief alone). The world viewport had one
 * engine (Filament WorldRenderer, built unconditionally);
 * it now constructs through RenderBackendProbe.
 * createEngineWithFallback(): the device's declared GLES
 * version is probed BEFORE touching Filament (Engine.
 * create needs GLES 3.0+) and Filament init is wrapped
 * in a fail-safe guard, so an old GPU, an ES 2.0 driver,
 * or a fatal EGL/material init error falls back to the
 * new Lumiya-inspired GlesWorldRenderer instead of
 * crashing the viewport. Both engines implement the new
 * WorldRenderEngine interface, so the UI talks to the
 * interface, not to WorldRenderer. The backend is a
 * persisted preference (Prefs key "render_engine_backend",
 * default "filament"), shown in GraphicsSettingsPanel as
 * a "3D Render Engine" section (one radio row per
 * backend + a status card "Detected GPU: <label> ·
 * Active: <label>") with a dismissible in-viewport
 * fallback banner ("Switched to OpenGL ES"). Switching
 * re-initializes the engine: Root.kt keys the movable
 * WorldScreen content on renderEngineBackend, tearing
 * down the old engine + SurfaceView and mounting the
 * new one.
 *
 * THE SHARED CORE (same commit). The split forced three
 * Filament-only pieces into backend-agnostic shared code
 * used identically by both engines: SharedSceneCuller
 * (2-pass visibility culler + streaming-priority
 * sorter), LocalLightBudgeter (per-backend light caps:
 * 24 Filament / 8 GLES), SharedAvatarPoseCoordinator
 * (.anim blending, VisualParams morphs, joint overrides,
 * ARC JellyDoll, Animesh stepping), and
 * SharedSceneDiagnostics (snapshot builder, ray-target
 * collector, TalkBack projector). The GLES engine itself
 * (gles/, ~5000 lines) is Android/OpenGL-specific and is
 * NOT mirrored: Linux is Filament on Vulkan.
 *
 * WHAT THIS HARNESS CHECKS. The pure helpers are
 * computed by the stub FOR REAL (backend key/label/
 * summary lookups, GLES version decode, detected/engine
 * labels, GPU-skinning rule, banner predicate, pre-
 * flight evaluation, init-failure status builder, and
 * the local-light budgeter including the select). The
 * light-budgeter select replays the trunk's
 * FilamentSharedCoreTest vectors exactly (40 lights +
 * 3 edge cases -> Filament keeps ids 1..24, GLES keeps
 * ids 1..8). The Linux settings model pins the XDG
 * preference default and the status-card/status-line
 * formats. The session verbs (get/set/status/dismiss/
 * create/re-init) fail honestly LP_NOT_LINKED vs the
 * stub — the base has NO exported C ABI yet, so no
 * live engine leg is claimed.
 *
 * LINUX TRANSLATIONS pinned here (do not "fix" them
 * back to the trunk):
 * - The probe input is the Vulkan API version, not a
 *   GLES version: the detected label reads "Vulkan
 *   M.m" / "Unknown Vulkan", never "OpenGL ES M.m".
 * - Pre-flight NEVER gates FILAMENT on the detected
 *   version (no Vulkan minimum is pinned) and an
 *   unknown version (0, 0) proceeds — the trunk's
 *   `major in 1..<3 -> fall back to GLES` rule has no
 *   Linux analogue, because there is no GLES engine
 *   to fall back TO. A FILAMENT request on a GLES 2.0
 *   device therefore stays FILAMENT here (the trunk
 *   would switch to OPENGL_ES).
 * - The only Linux pre-flight fallback is a REQUESTED
 *   backend that does not exist here: OPENGL_ES
 *   requested -> FILAMENT active, fallbackOccurred = 1.
 * - An init failure does NOT switch engines on Linux
 *   (no second engine): active stays FILAMENT,
 *   fallbackOccurred stays 0, and the reason records
 *   the detail. The shell surfaces that as a fatal
 *   error, not as the fallback banner.
 * - Invariant: fallbackOccurred == 1 exactly when
 *   active != requested.
 *
 * TRAPS this harness pins:
 * - byKey is case-insensitive and NULL/unknown/empty
 *   all resolve to the FILAMENT default — never to an
 *   error, never to OPENGL_ES.
 * - The decode packs the version as high-word major /
 *   low-word minor (0x00030002 -> 3.2); a non-positive
 *   packed value decodes to (0, 0), never negative.
 * - The init-failure detail is trimmed and truncated
 *   to 120 chars, like the trunk's .take(120).
 * - The light score divides by max(intensity, 0.1),
 *   never by the raw intensity: a 0.05-intensity light
 *   scores with a 0.1 denominator, not with 0.05.
 * - Eligibility is STRICT: radius must be > 0.05 and
 *   intensity > 0.001 — a light AT either boundary is
 *   out.
 * - The culler sort is tier first, then distance
 *   squared; this contract declares the culler
 *   constants but no tier numbers (they come from
 *   WorldRenderOptimization, not from this commit).
 */
#include <cstdio>
#include <cstring>

#include "linkpoint_base.h"

static int failures = 0;

static void check(const char* name, int condition) {
    std::printf("  [%s] %s\n", condition ? "ok" : "FAIL", name);
    if (!condition) failures++;
}

static int str_contains(const char* haystack, const char* needle) {
    if (haystack == nullptr || needle == nullptr) return 0;
    return std::strstr(haystack, needle) != nullptr;
}

/* ---- Linux settings model (NOT C-ABI symbols) ----------------- */
/* The backend preference persists in XDG config
 * ~/.config/linkpoint/ under the trunk's key
 * "render_engine_backend", default "filament". The Qt 6
 * settings page lists ONLY Filament on Linux (the
 * OpenGL ES entry is omitted — no engine behind it);
 * the status card reads "Detected GPU: <label> ·
 * Active: <label>"; the world status line prefixes the
 * engine label in brackets. */
struct RenderLinuxSettingsModel {
    char pref_key[64];
    char backend_key[32];
    int available_backends; /* Linux lists Filament only */
};

static void linux_settings_default(RenderLinuxSettingsModel* s) {
    std::strncpy(s->pref_key, LP_RENDER_BACKEND_PREF_KEY,
                 sizeof(s->pref_key) - 1);
    s->pref_key[sizeof(s->pref_key) - 1] = '\0';
    std::strncpy(s->backend_key,
                 LP_RENDER_BACKEND_KEY_FILAMENT,
                 sizeof(s->backend_key) - 1);
    s->backend_key[sizeof(s->backend_key) - 1] = '\0';
    s->available_backends = 1;
}

static void linux_status_card(char* out, size_t out_len,
                              int major, int minor,
                              LpRenderBackend active) {
    char detected[LP_RENDER_BACKEND_LABEL_MAX];
    char label[LP_RENDER_BACKEND_LABEL_MAX];
    lp_render_backend_detected_label(major, minor, detected,
                                     sizeof(detected));
    lp_render_backend_label(active, label, sizeof(label));
    std::snprintf(out, out_len, "Detected GPU: %s · Active: %s",
                  detected, label);
}

static void linux_status_line(char* out, size_t out_len,
                              LpRenderBackend active, int drawn,
                              int objects, int fps, int vram_mb) {
    char label[LP_RENDER_BACKEND_LABEL_MAX];
    lp_render_backend_engine_label(active, 3, label,
                                   sizeof(label));
    std::snprintf(out, out_len, "[%s] %d/%d objs · %d fps · %dMB",
                  label, drawn, objects, fps, vram_mb);
}

int main() {
    std::printf("lp_base_version: %s\n", lp_base_version());

    /* ---- Constants (trunk 24c0ee3) ---------------------------- */
    check("backend count is 2 (Filament + OpenGL ES)",
          LP_RENDER_BACKEND_COUNT == 2);
    check("default backend is FILAMENT",
          LP_RENDER_BACKEND_DEFAULT ==
              LP_RENDER_BACKEND_FILAMENT);
    check("Filament requires GLES 3.0+ (MIN_GLES_MAJOR 3)",
          LP_RENDER_FILAMENT_MIN_GLES_MAJOR == 3);
    check("backend keys are filament / opengl_es",
          std::strcmp(LP_RENDER_BACKEND_KEY_FILAMENT,
                      "filament") == 0 &&
              std::strcmp(LP_RENDER_BACKEND_KEY_OPENGL_ES,
                          "opengl_es") == 0);
    check("backend labels are Filament (PBR) / "
          "OpenGL ES (Lumiya)",
          std::strcmp(LP_RENDER_BACKEND_LABEL_FILAMENT,
                      "Filament (PBR)") == 0 &&
              std::strcmp(LP_RENDER_BACKEND_LABEL_OPENGL_ES,
                          "OpenGL ES (Lumiya)") == 0);
    check("backend short labels are Filament / OpenGL ES",
          std::strcmp(LP_RENDER_BACKEND_SHORT_LABEL_FILAMENT,
                      "Filament") == 0 &&
              std::strcmp(LP_RENDER_BACKEND_SHORT_LABEL_OPENGL_ES,
                          "OpenGL ES") == 0);
    check("Filament summary names PBR, sky IBL, cascaded "
          "sun shadows, bloom",
          std::strcmp(LP_RENDER_BACKEND_SUMMARY_FILAMENT,
                      "Physically based PBR materials, sky "
                      "IBL, cascaded sun shadows, and bloom") ==
              0);
    check("OpenGL ES summary names GLES 3.0 with ES 2.0 "
          "fallback, Lumiya model",
          std::strcmp(LP_RENDER_BACKEND_SUMMARY_OPENGL_ES,
                      "Lightweight GLES 3.0 (with ES 2.0 "
                      "fallback) shader & draw-list engine "
                      "modeled on Lumiya") == 0);
    check("persisted preference key is render_engine_backend",
          std::strcmp(LP_RENDER_BACKEND_PREF_KEY,
                      "render_engine_backend") == 0);
    check("culler: near-guard 64.0 (8 m squared), avatar "
          "frustum radius 2.5, max candidates 2048",
          LP_SCENE_CULL_NEAR_GUARD_DIST_SQ == 64.0f &&
              LP_SCENE_CULL_AVATAR_FRUSTUM_RADIUS == 2.5f &&
              LP_SCENE_CULL_MAX_CANDIDATES == 2048);
    check("light caps are 24 Filament / 8 GLES",
          LP_LOCAL_LIGHT_MAX_FILAMENT == 24 &&
              LP_LOCAL_LIGHT_MAX_GLES == 8);
    check("light gates: radius > 0.05, intensity > 0.001, "
          "score denominator floor 0.1",
          LP_LOCAL_LIGHT_MIN_RADIUS == 0.05f &&
              LP_LOCAL_LIGHT_MIN_INTENSITY == 0.001f &&
              LP_LOCAL_LIGHT_MIN_INTENSITY_DENOM == 0.1f);

    /* ---- byKey (trunk GlesEngineTest vectors) ----------------- */
    check("byKey: NULL -> FILAMENT (default)",
          lp_render_backend_by_key(nullptr) ==
              LP_RENDER_BACKEND_FILAMENT);
    check("byKey: filament -> FILAMENT",
          lp_render_backend_by_key("filament") ==
              LP_RENDER_BACKEND_FILAMENT);
    check("byKey: FILAMENT (upper) -> FILAMENT",
          lp_render_backend_by_key("FILAMENT") ==
              LP_RENDER_BACKEND_FILAMENT);
    check("byKey: Filament (mixed) -> FILAMENT",
          lp_render_backend_by_key("Filament") ==
              LP_RENDER_BACKEND_FILAMENT);
    check("byKey: opengl_es -> OPENGL_ES",
          lp_render_backend_by_key("opengl_es") ==
              LP_RENDER_BACKEND_OPENGL_ES);
    check("byKey: OPENGL_ES (upper) -> OPENGL_ES",
          lp_render_backend_by_key("OPENGL_ES") ==
              LP_RENDER_BACKEND_OPENGL_ES);
    check("byKey: Opengl_Es (mixed) -> OPENGL_ES",
          lp_render_backend_by_key("Opengl_Es") ==
              LP_RENDER_BACKEND_OPENGL_ES);
    check("byKey: unknown -> FILAMENT (default, never error)",
          lp_render_backend_by_key("unknown") ==
              LP_RENDER_BACKEND_FILAMENT);
    check("byKey: empty string -> FILAMENT",
          lp_render_backend_by_key("") ==
              LP_RENDER_BACKEND_FILAMENT);
    check("byKey: gles (not a key) -> FILAMENT",
          lp_render_backend_by_key("gles") ==
              LP_RENDER_BACKEND_FILAMENT);

    /* ---- key / label / short label / summary accessors -------- */
    {
        char buf[128];
        check("key(FILAMENT) is filament",
              lp_render_backend_key(LP_RENDER_BACKEND_FILAMENT,
                                    buf, sizeof(buf)) == 1 &&
                  std::strcmp(buf, "filament") == 0);
        check("key(OPENGL_ES) is opengl_es",
              lp_render_backend_key(LP_RENDER_BACKEND_OPENGL_ES,
                                    buf, sizeof(buf)) == 1 &&
                  std::strcmp(buf, "opengl_es") == 0);
        check("label(FILAMENT) is Filament (PBR)",
              lp_render_backend_label(
                  LP_RENDER_BACKEND_FILAMENT, buf,
                  sizeof(buf)) == 1 &&
                  std::strcmp(buf, "Filament (PBR)") == 0);
        check("label(OPENGL_ES) is OpenGL ES (Lumiya)",
              lp_render_backend_label(
                  LP_RENDER_BACKEND_OPENGL_ES, buf,
                  sizeof(buf)) == 1 &&
                  std::strcmp(buf, "OpenGL ES (Lumiya)") == 0);
        check("short_label(FILAMENT) is Filament",
              lp_render_backend_short_label(
                  LP_RENDER_BACKEND_FILAMENT, buf,
                  sizeof(buf)) == 1 &&
                  std::strcmp(buf, "Filament") == 0);
        check("short_label(OPENGL_ES) is OpenGL ES",
              lp_render_backend_short_label(
                  LP_RENDER_BACKEND_OPENGL_ES, buf,
                  sizeof(buf)) == 1 &&
                  std::strcmp(buf, "OpenGL ES") == 0);
        check("summary(FILAMENT) matches the trunk string",
              lp_render_backend_summary(
                  LP_RENDER_BACKEND_FILAMENT, buf,
                  sizeof(buf)) == 1 &&
                  std::strcmp(buf,
                              LP_RENDER_BACKEND_SUMMARY_FILAMENT) ==
                      0);
        check("summary(OPENGL_ES) matches the trunk string",
              lp_render_backend_summary(
                  LP_RENDER_BACKEND_OPENGL_ES, buf,
                  sizeof(buf)) == 1 &&
                  std::strcmp(buf,
                              LP_RENDER_BACKEND_SUMMARY_OPENGL_ES) ==
                      0);
        check("accessors: NULL out -> 0",
              lp_render_backend_key(LP_RENDER_BACKEND_FILAMENT,
                                    nullptr, 128) == 0 &&
                  lp_render_backend_label(
                      LP_RENDER_BACKEND_FILAMENT, nullptr,
                      128) == 0);
        check("accessors: buffer too small -> 0 (len 4 "
              "cannot hold filament)",
              lp_render_backend_key(LP_RENDER_BACKEND_FILAMENT,
                                    buf, 4) == 0);
        check("accessors: unknown backend -> 0",
              lp_render_backend_key((LpRenderBackend)2, buf,
                                    sizeof(buf)) == 0 &&
                  lp_render_backend_label((LpRenderBackend)2,
                                          buf, sizeof(buf)) ==
                      0);
    }

    /* ---- GLES version decode (trunk
     * FilamentSharedCoreTest vectors) --------------------------- */
    {
        int major = -1, minor = -1;
        check("decode: 0x00030002 -> (3, 2)",
              lp_render_backend_decode_gles_version(0x00030002,
                                                    &major,
                                                    &minor) ==
                      1 &&
                  major == 3 && minor == 2);
        check("decode: 0x00030000 -> (3, 0)",
              lp_render_backend_decode_gles_version(0x00030000,
                                                    &major,
                                                    &minor) ==
                      1 &&
                  major == 3 && minor == 0);
        check("decode: 0x00020000 -> (2, 0)",
              lp_render_backend_decode_gles_version(0x00020000,
                                                    &major,
                                                    &minor) ==
                      1 &&
                  major == 2 && minor == 0);
        check("decode: 0 -> (0, 0)",
              lp_render_backend_decode_gles_version(0, &major,
                                                    &minor) ==
                      1 &&
                  major == 0 && minor == 0);
        check("decode: -1 -> (0, 0), never negative",
              lp_render_backend_decode_gles_version(-1, &major,
                                                    &minor) ==
                      1 &&
                  major == 0 && minor == 0);
        check("decode: NULL out -> 0",
              lp_render_backend_decode_gles_version(0x00030002,
                                                    nullptr,
                                                    &minor) ==
                      0 &&
                  lp_render_backend_decode_gles_version(
                      0x00030002, &major, nullptr) == 0);
    }

    /* ---- Detected-capability label (Linux: Vulkan) ------------ */
    {
        char buf[LP_RENDER_BACKEND_LABEL_MAX];
        check("detected label: Vulkan 3.2 for (3, 2)",
              lp_render_backend_detected_label(3, 2, buf,
                                               sizeof(buf)) ==
                      1 &&
                  std::strcmp(buf, "Vulkan 3.2") == 0);
        check("detected label: Vulkan 1.3 for (1, 3)",
              lp_render_backend_detected_label(1, 3, buf,
                                               sizeof(buf)) ==
                      1 &&
                  std::strcmp(buf, "Vulkan 1.3") == 0);
        check("detected label: Unknown Vulkan for (0, 0)",
              lp_render_backend_detected_label(0, 0, buf,
                                               sizeof(buf)) ==
                      1 &&
                  std::strcmp(buf, "Unknown Vulkan") == 0);
        check("detected label: Unknown Vulkan for (0, 5) "
              "(major 0 wins)",
              lp_render_backend_detected_label(0, 5, buf,
                                               sizeof(buf)) ==
                      1 &&
                  std::strcmp(buf, "Unknown Vulkan") == 0);
        check("detected label is NOT the trunk GLES string "
              "(Linux divergence, pinned)",
              lp_render_backend_detected_label(3, 2, buf,
                                               sizeof(buf)) ==
                      1 &&
                  std::strcmp(buf, "OpenGL ES 3.2") != 0);
    }

    /* ---- Engine label (WorldStats.engineLabel /
     * GlesVersionPolicy.engineLabel) ---------------------------- */
    {
        char buf[LP_RENDER_BACKEND_LABEL_MAX];
        check("engine label: FILAMENT -> Filament (any "
              "version)",
              lp_render_backend_engine_label(
                  LP_RENDER_BACKEND_FILAMENT, 2, buf,
                  sizeof(buf)) == 1 &&
                  std::strcmp(buf, "Filament") == 0);
        check("engine label: OPENGL_ES major 3 -> GLES 3.0",
              lp_render_backend_engine_label(
                  LP_RENDER_BACKEND_OPENGL_ES, 3, buf,
                  sizeof(buf)) == 1 &&
                  std::strcmp(buf, "GLES 3.0") == 0);
        check("engine label: OPENGL_ES major 2 -> GLES 2.0",
              lp_render_backend_engine_label(
                  LP_RENDER_BACKEND_OPENGL_ES, 2, buf,
                  sizeof(buf)) == 1 &&
                  std::strcmp(buf, "GLES 2.0") == 0);
        check("engine label: OPENGL_ES major 4 -> GLES 3.0 "
              "(>= 3)",
              lp_render_backend_engine_label(
                  LP_RENDER_BACKEND_OPENGL_ES, 4, buf,
                  sizeof(buf)) == 1 &&
                  std::strcmp(buf, "GLES 3.0") == 0);
        check("engine label: OPENGL_ES major 0 -> GLES 2.0",
              lp_render_backend_engine_label(
                  LP_RENDER_BACKEND_OPENGL_ES, 0, buf,
                  sizeof(buf)) == 1 &&
                  std::strcmp(buf, "GLES 2.0") == 0);
    }

    /* ---- GPU skinning rule (GlesVersionPolicy) ---------------- */
    check("gpu skinning: (3, 256) -> 1 (at the floor)",
          lp_render_backend_supports_gpu_skinning(3, 256) == 1);
    check("gpu skinning: (3, 255) -> 0 (one vector short)",
          lp_render_backend_supports_gpu_skinning(3, 255) == 0);
    check("gpu skinning: (2, 512) -> 0 (ES 2.0 never)",
          lp_render_backend_supports_gpu_skinning(2, 512) == 0);
    check("gpu skinning: (3, 128) -> 0",
          lp_render_backend_supports_gpu_skinning(3, 128) == 0);
    check("gpu skinning: (4, 256) -> 1",
          lp_render_backend_supports_gpu_skinning(4, 256) == 1);

    /* ---- Pre-flight (trunk evaluatePreFlight, Linux rules) ---- */
    {
        LpRenderBackendStatus st{};
        check("pre-flight: FILAMENT + GLES 2.0 stays "
              "FILAMENT on Linux (trunk would fall back; "
              "no GLES engine here)",
              lp_render_backend_evaluate_pre_flight(
                  LP_RENDER_BACKEND_FILAMENT, 2, 0, &st) == 1 &&
                  st.requested_backend ==
                      LP_RENDER_BACKEND_FILAMENT &&
                  st.active_backend ==
                      LP_RENDER_BACKEND_FILAMENT &&
                  st.fallback_occurred == 0 &&
                  st.fallback_reason[0] == '\0' &&
                  lp_render_backend_show_fallback_banner(&st) ==
                      0);
        check("pre-flight: FILAMENT + (3, 2) proceeds, no "
              "fallback",
              lp_render_backend_evaluate_pre_flight(
                  LP_RENDER_BACKEND_FILAMENT, 3, 2, &st) == 1 &&
                  st.active_backend ==
                      LP_RENDER_BACKEND_FILAMENT &&
                  st.fallback_occurred == 0 &&
                  st.fallback_reason[0] == '\0' &&
                  st.detected_major == 3 &&
                  st.detected_minor == 2);
        check("pre-flight: FILAMENT + unknown (0, 0) "
              "proceeds (trunk proceeds on unknown too)",
              lp_render_backend_evaluate_pre_flight(
                  LP_RENDER_BACKEND_FILAMENT, 0, 0, &st) == 1 &&
                  st.active_backend ==
                      LP_RENDER_BACKEND_FILAMENT &&
                  st.fallback_occurred == 0);
        check("pre-flight: OPENGL_ES requested -> FILAMENT "
              "active, fallback 1, reason names Linux",
              lp_render_backend_evaluate_pre_flight(
                  LP_RENDER_BACKEND_OPENGL_ES, 3, 2, &st) == 1 &&
                  st.requested_backend ==
                      LP_RENDER_BACKEND_OPENGL_ES &&
                  st.active_backend ==
                      LP_RENDER_BACKEND_FILAMENT &&
                  st.fallback_occurred == 1 &&
                  str_contains(st.fallback_reason,
                               "not available on Linux") &&
                  lp_render_backend_show_fallback_banner(&st) ==
                      1);
        check("pre-flight: OPENGL_ES requested + unknown "
              "version still falls back (engine missing, "
              "not a probe result)",
              lp_render_backend_evaluate_pre_flight(
                  LP_RENDER_BACKEND_OPENGL_ES, 0, 0, &st) == 1 &&
                  st.active_backend ==
                      LP_RENDER_BACKEND_FILAMENT &&
                  st.fallback_occurred == 1);
        check("pre-flight: dismissing the notice hides the "
              "banner but keeps fallbackOccurred",
              lp_render_backend_evaluate_pre_flight(
                  LP_RENDER_BACKEND_OPENGL_ES, 3, 2, &st) == 1 &&
                  [&]() {
                      st.notice_dismissed = 1;
                      return lp_render_backend_show_fallback_banner(
                                 &st) == 0 &&
                             st.fallback_occurred == 1;
                  }());
        check("pre-flight: NULL out -> 0",
              lp_render_backend_evaluate_pre_flight(
                  LP_RENDER_BACKEND_FILAMENT, 3, 2,
                  nullptr) == 0);
        check("pre-flight: unknown backend -> 0",
              lp_render_backend_evaluate_pre_flight(
                  (LpRenderBackend)2, 3, 2, &st) == 0);
        check("banner: NULL status -> 0",
              lp_render_backend_show_fallback_banner(nullptr) ==
                  0);
    }

    /* ---- Init-failure status (trunk
     * buildInitFailureFallback, Linux rule) --------------------- */
    {
        LpRenderBackendStatus st{};
        check("init failure: FILAMENT + EGL_BAD_CONFIG -> "
              "active stays FILAMENT, fallback 0, reason "
              "carries the detail",
              lp_render_backend_build_init_failure_status(
                  LP_RENDER_BACKEND_FILAMENT, 3, 0,
                  "EGL_BAD_CONFIG", &st) == 1 &&
                  st.requested_backend ==
                      LP_RENDER_BACKEND_FILAMENT &&
                  st.active_backend ==
                      LP_RENDER_BACKEND_FILAMENT &&
                  st.fallback_occurred == 0 &&
                  str_contains(st.fallback_reason,
                               "EGL_BAD_CONFIG") &&
                  str_contains(st.fallback_reason,
                               "No fallback engine") &&
                  lp_render_backend_show_fallback_banner(&st) ==
                      0);
        check("init failure: NULL detail -> "
              "\"initialization failure\"",
              lp_render_backend_build_init_failure_status(
                  LP_RENDER_BACKEND_FILAMENT, 3, 0, nullptr,
                  &st) == 1 &&
                  str_contains(st.fallback_reason,
                               "initialization failure"));
        check("init failure: empty detail -> "
              "\"initialization failure\"",
              lp_render_backend_build_init_failure_status(
                  LP_RENDER_BACKEND_FILAMENT, 3, 0, "", &st) ==
                      1 &&
                  str_contains(st.fallback_reason,
                               "initialization failure"));
        check("init failure: surrounding whitespace is "
              "trimmed (trunk .trim())",
              lp_render_backend_build_init_failure_status(
                  LP_RENDER_BACKEND_FILAMENT, 3, 0,
                  "  EGL_BAD_CONFIG  ", &st) == 1 &&
                  str_contains(st.fallback_reason,
                               "(EGL_BAD_CONFIG)"));
        {
            /* 200-char detail: the reason must carry the
             * first 120 chars and NOT the 121st-200th. */
            char detail[201];
            char first120[121];
            char first130[131];
            std::memset(detail, 'A', 200);
            detail[200] = '\0';
            std::memset(first120, 'A', 120);
            first120[120] = '\0';
            std::memset(first130, 'A', 130);
            first130[130] = '\0';
            check("init failure: detail truncated to 120 "
                  "chars (trunk .take(120))",
                  lp_render_backend_build_init_failure_status(
                      LP_RENDER_BACKEND_FILAMENT, 3, 0, detail,
                      &st) == 1 &&
                      str_contains(st.fallback_reason,
                                   first120) &&
                      !str_contains(st.fallback_reason,
                                    first130));
        }
        check("init failure: OPENGL_ES requested -> active "
              "FILAMENT, fallback 1 (pre-flight fallback "
              "already happened)",
              lp_render_backend_build_init_failure_status(
                  LP_RENDER_BACKEND_OPENGL_ES, 3, 0,
                  "EGL_BAD_CONFIG", &st) == 1 &&
                  st.active_backend ==
                      LP_RENDER_BACKEND_FILAMENT &&
                  st.fallback_occurred == 1);
        check("init failure: NULL out -> 0",
              lp_render_backend_build_init_failure_status(
                  LP_RENDER_BACKEND_FILAMENT, 3, 0,
                  "EGL_BAD_CONFIG", nullptr) == 0);
        check("init failure: unknown backend -> 0",
              lp_render_backend_build_init_failure_status(
                  (LpRenderBackend)2, 3, 0, "EGL_BAD_CONFIG",
                  &st) == 0);
    }

    /* ---- Session verbs vs the stub (base_not_linked) ---------- */
    {
        LpRenderBackend got = LP_RENDER_BACKEND_OPENGL_ES;
        LpRenderBackendStatus st{};
        check("transport: get vs stub still LP_NOT_LINKED, "
              "echoes the FILAMENT default",
              lp_render_backend_get(&got) == LP_NOT_LINKED &&
                  got == LP_RENDER_BACKEND_FILAMENT);
        check("transport: get with NULL out -> "
              "LP_INVALID_ARGUMENT",
              lp_render_backend_get(nullptr) ==
                  LP_INVALID_ARGUMENT);
        check("transport: set(FILAMENT) vs stub still "
              "LP_NOT_LINKED",
              lp_render_backend_set(
                  LP_RENDER_BACKEND_FILAMENT) == LP_NOT_LINKED);
        check("transport: set(OPENGL_ES) vs stub still "
              "LP_NOT_LINKED",
              lp_render_backend_set(
                  LP_RENDER_BACKEND_OPENGL_ES) == LP_NOT_LINKED);
        check("transport: set(unknown) -> "
              "LP_INVALID_ARGUMENT (validation, no session)",
              lp_render_backend_set((LpRenderBackend)2) ==
                  LP_INVALID_ARGUMENT);
        check("transport: get_status vs stub still "
              "LP_NOT_LINKED",
              lp_render_backend_get_status(&st) == LP_NOT_LINKED);
        check("transport: get_status with NULL out -> "
              "LP_INVALID_ARGUMENT",
              lp_render_backend_get_status(nullptr) ==
                  LP_INVALID_ARGUMENT);
        check("transport: dismiss notice vs stub still "
              "LP_NOT_LINKED",
              lp_render_backend_dismiss_fallback_notice() ==
                  LP_NOT_LINKED);
        check("transport: create_engine vs stub still "
              "LP_NOT_LINKED",
              lp_render_backend_create_engine(
                  LP_RENDER_BACKEND_FILAMENT, &st) ==
                  LP_NOT_LINKED);
        check("transport: create_engine with NULL status -> "
              "LP_INVALID_ARGUMENT",
              lp_render_backend_create_engine(
                  LP_RENDER_BACKEND_FILAMENT, nullptr) ==
                  LP_INVALID_ARGUMENT);
        check("transport: reinit_engine vs stub still "
              "LP_NOT_LINKED",
              lp_render_backend_reinit_engine(
                  LP_RENDER_BACKEND_FILAMENT, &st) ==
                  LP_NOT_LINKED);
        check("transport: reinit_engine(unknown) -> "
              "LP_INVALID_ARGUMENT",
              lp_render_backend_reinit_engine(
                  (LpRenderBackend)2, &st) ==
                  LP_INVALID_ARGUMENT);
    }

    /* ---- Local light budgeter: pure helpers ------------------- */
    check("light score: distSq 100, r 10, i 1 -> 50 "
          "((100 - 50) / 1)",
          lp_local_light_score(100.0f, 10.0f, 1.0f) == 50.0f);
    check("light score: distSq 4, r 10, i 1 -> 0 (clamped, "
          "never negative)",
          lp_local_light_score(4.0f, 10.0f, 1.0f) == 0.0f);
    check("light score: intensity 0.05 divides by the 0.1 "
          "floor -> 500",
          lp_local_light_score(100.0f, 10.0f, 0.05f) == 500.0f);
    check("light eligibility: radius exactly 0.05 is OUT "
          "(strict >)",
          lp_local_light_is_eligible(0.05f, 1.0f) == 0);
    check("light eligibility: radius 0.06 is IN",
          lp_local_light_is_eligible(0.06f, 1.0f) == 1);
    check("light eligibility: intensity exactly 0.001 is "
          "OUT (strict >)",
          lp_local_light_is_eligible(10.0f, 0.001f) == 0);
    check("light eligibility: intensity 0.002 is IN",
          lp_local_light_is_eligible(10.0f, 0.002f) == 1);
    check("light reach: (96 + 10)^2 = 11236",
          lp_local_light_reach_sq(96.0f, 10.0f) == 11236.0f);
    check("light reach: (96 + 5)^2 = 10201",
          lp_local_light_reach_sq(96.0f, 5.0f) == 10201.0f);

    /* ---- Local light budgeter: select-top replay (trunk
     * FilamentSharedCoreTest vectors) --------------------------- */
    {
        /* 40 lights at increasing distance from the camera
         * plus the trunk's three edge cases: radius 0,
         * intensity 0, out of range. */
        LpLocalLightCandidate lights[43];
        for (int i = 1; i <= 40; i++) {
            lights[i - 1].id = i;
            lights[i - 1].pos.x = 100.0f + (float)i * 2.0f;
            lights[i - 1].pos.y = 100.0f;
            lights[i - 1].pos.z = 25.0f;
            lights[i - 1].radius = 10.0f;
            lights[i - 1].intensity = 1.0f;
        }
        lights[40].id = 100;
        lights[40].pos = {101.0f, 100.0f, 25.0f};
        lights[40].radius = 0.0f;
        lights[40].intensity = 1.0f;
        lights[41].id = 101;
        lights[41].pos = {101.0f, 100.0f, 25.0f};
        lights[41].radius = 10.0f;
        lights[41].intensity = 0.0f;
        lights[42].id = 102;
        lights[42].pos = {400.0f, 100.0f, 25.0f};
        lights[42].radius = 5.0f;
        lights[42].intensity = 2.0f;
        LpVec3 cam{100.0f, 100.0f, 25.0f};
        int64_t ids[40];
        int32_t count = -1;
        check("select-top: Filament cap 24 keeps 24 lights",
              lp_local_lights_select_top(
                  lights, 43, cam, LP_LOCAL_LIGHT_MAX_FILAMENT,
                  96.0f, ids, 40, &count) == LP_OK &&
                  count == 24);
        check("select-top: Filament first is id 1 "
              "(nearest)",
              count == 24 && ids[0] == 1);
        check("select-top: Filament last is id 24",
              count == 24 && ids[23] == 24);
        count = -1;
        check("select-top: GLES cap 8 keeps 8 lights",
              lp_local_lights_select_top(
                  lights, 43, cam, LP_LOCAL_LIGHT_MAX_GLES,
                  96.0f, ids, 40, &count) == LP_OK &&
                  count == 8);
        check("select-top: GLES first is id 1, last is id 8",
              count == 8 && ids[0] == 1 && ids[7] == 8);
        check("select-top: edge cases (radius 0, intensity "
              "0, out of range) never win a slot",
              [&]() {
                  for (int i = 0; i < count; i++) {
                      if (ids[i] >= 100) return 0;
                  }
                  return 1;
              }());
        {
            /* Tie-break: two lights with identical scores
             * order by ascending id. */
            LpLocalLightCandidate tied[2] = {
                {7, {110.0f, 100.0f, 25.0f}, 10.0f, 1.0f},
                {5, {110.0f, 100.0f, 25.0f}, 10.0f, 1.0f},
            };
            int32_t n = -1;
            check("select-top: equal scores break by "
                  "ascending id (5 before 7)",
                  lp_local_lights_select_top(
                      tied, 2, cam, 2, 96.0f, ids, 40, &n) ==
                          LP_OK &&
                      n == 2 && ids[0] == 5 && ids[1] == 7);
        }
        check("select-top: empty candidates -> 0, LP_OK",
              lp_local_lights_select_top(
                  nullptr, 0, cam, 24, 96.0f, ids, 40,
                  &count) == LP_OK &&
                  count == 0);
        check("select-top: max_lights 0 -> 0, LP_OK",
              lp_local_lights_select_top(
                  lights, 43, cam, 0, 96.0f, ids, 40,
                  &count) == LP_OK &&
                  count == 0);
        check("select-top: NULL candidates with count > 0 "
              "-> LP_INVALID_ARGUMENT",
              lp_local_lights_select_top(
                  nullptr, 43, cam, 24, 96.0f, ids, 40,
                  &count) == LP_INVALID_ARGUMENT);
        check("select-top: NULL out_ids -> "
              "LP_INVALID_ARGUMENT",
              lp_local_lights_select_top(
                  lights, 43, cam, 24, 96.0f, nullptr, 40,
                  &count) == LP_INVALID_ARGUMENT);
        check("select-top: NULL out_count -> "
              "LP_INVALID_ARGUMENT",
              lp_local_lights_select_top(
                  lights, 43, cam, 24, 96.0f, ids, 40,
                  nullptr) == LP_INVALID_ARGUMENT);
        check("select-top: out_capacity below max_lights -> "
              "LP_INVALID_ARGUMENT",
              lp_local_lights_select_top(
                  lights, 43, cam, 24, 96.0f, ids, 8,
                  &count) == LP_INVALID_ARGUMENT);
    }

    /* ---- Linux settings model (XDG preference + UI) ----------- */
    {
        RenderLinuxSettingsModel s{};
        linux_settings_default(&s);
        check("linux settings: preference key is "
              "render_engine_backend",
              std::strcmp(s.pref_key, "render_engine_backend") ==
                  0);
        check("linux settings: backend defaults to "
              "filament",
              std::strcmp(s.backend_key, "filament") == 0);
        check("linux settings: the Qt 6 page lists ONE "
              "backend (Filament only — no GLES entry)",
              s.available_backends == 1);
        char card[256];
        linux_status_card(card, sizeof(card), 1, 3,
                          LP_RENDER_BACKEND_FILAMENT);
        check("linux status card: Detected GPU: Vulkan 1.3 "
              "· Active: Filament (PBR)",
              std::strcmp(card,
                          "Detected GPU: Vulkan 1.3 · Active: "
                          "Filament (PBR)") == 0);
        char line[256];
        linux_status_line(line, sizeof(line),
                          LP_RENDER_BACKEND_FILAMENT, 12, 345,
                          60, 128);
        check("linux status line: [Filament] 12/345 objs · "
              "60 fps · 128MB",
              std::strcmp(line,
                          "[Filament] 12/345 objs · 60 fps · "
                          "128MB") == 0);
    }

    std::printf("render_backend_harness: %s\n",
                failures == 0
                    ? "all stub checks passed (backend "
                      "selector, probe, pre-flight, "
                      "init-failure, light budgeter select "
                      "replay, Linux settings model)"
                    : "FAILED");
    if (failures != 0) {
        std::printf("render_backend_harness: %d check(s) "
                    "FAILED\n",
                    failures);
        return 1;
    }
    return 0;
}
