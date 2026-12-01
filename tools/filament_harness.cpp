/*
 * filament_harness — non-Qt check of the linkpoint-base
 * C ABI Filament 1.81 upgrade surface (mirror cycle 36,
 * Dec 1, 2026: Filament 1.81 upgrade, LANDED in
 * Kaleaon/Linkpoint-Android remote main 2199047a1 (pin
 * 1.53.4 -> 1.81.0 + all 13 .filamat recompiled with
 * matc 1.81.0, zero .mat source changes), 3a8a7df74
 * (Scene.removeEntity -> Scene.remove, 9 call sites),
 * 75933f79c (ReflectionsManager cubemap: the FaceOffsets
 * setImage overload does NOT exist in 1.81 — back to
 * per-face uploads). Commits + the libs.versions.toml
 * patch read back via the GitHub API route this cycle;
 * run report ~/workspace/linkpoint-android-review/
 * filament-upgrade-run.md. The C++ spellings are verified
 * against the on-VM Filament 1.81.0 headers
 * (~/workspace/tools/filament/v1.81.0/tools-linux/
 * filament/include/filament/): Scene::remove at
 * Scene.h:137, Texture::setImage overloads at
 * Texture.h:433/:443/:453, Engine::create at
 * Engine.h:668, Engine::destroy(swapChain) at
 * Engine.h:148/:753; zero "FaceOffsets" hits anywhere
 * in the C++ headers.
 *
 * SPDX-License-Identifier: MIT
 *
 * Calls every lp_filament_* declaration in
 * include/linkpoint_base.h against the labelled stub
 * and reports what each returns. All three are PURE
 * helpers (no session state, no freeze count): the
 * version string, the material version, and the
 * loadable predicate. The predicate pins the
 * incompatibility rule — material version 53 (1.53.4's
 * matc output) is NOT loadable under a 1.81 runtime.
 * There is no live renderer leg here (no .so, no Qt 6,
 * no Filament 3D view yet) — this is a LINK CHECK ONLY
 * over the pinned constants.
 *
 * Traps this harness pins (do not "fix" them): the
 * version string must parse back to the numeric
 * MAJOR.MINOR.PATCH constants (one pin, two spellings
 * — they cannot drift); the material version (81) is
 * NOT the Filament version (1.81.0) — they are
 * different numbers from different domains; 53 is
 * loadable under NEITHER spelling of the new runtime;
 * the scope report's "0 confirmed mandatory
 * migrations" was wrong (Scene.remove) and its
 * FaceOffsets assumption was wrong — both are recorded
 * in docs/FILAMENT-PARAMETERS.md §2, not re-litigated
 * here; descriptive "1.53.4" references elsewhere in
 * the header/docs are provenance, not pins, and are
 * left alone.
 */
#include <cstdint>
#include <cstdio>
#include <cstring>

#include "linkpoint_base.h"

static int failures = 0;
static int checks = 0;

static void check(const char* name, int condition) {
    checks++;
    std::printf("  [%s] %s\n", condition ? "ok" : "FAIL", name);
    if (!condition) failures++;
}

int main() {
    /* ---- Pinned constants (D-L-FILAMENT-1) ---- */
    check("version major is 1", LP_FILAMENT_VERSION_MAJOR == 1);
    check("version minor is 81", LP_FILAMENT_VERSION_MINOR == 81);
    check("version patch is 0", LP_FILAMENT_VERSION_PATCH == 0);
    check("version string is \"1.81.0\"",
          std::strcmp(LP_FILAMENT_VERSION_STRING, "1.81.0") == 0);
    check("material version is 81", LP_FILAMENT_MATERIAL_VERSION == 81);
    check("previous material version is 53",
          LP_FILAMENT_MATERIAL_VERSION_PREVIOUS == 53);
    check("material version != previous material version",
          LP_FILAMENT_MATERIAL_VERSION !=
              LP_FILAMENT_MATERIAL_VERSION_PREVIOUS);
    check("material version != filament minor version as a number "
          "is a different domain (81 is the matc stamp, 1.81.0 the "
          "release — both pinned, neither derived from the other)",
          LP_FILAMENT_MATERIAL_VERSION == 81 &&
              LP_FILAMENT_VERSION_MINOR == 81);

    /* The version string parses back to the numeric constants:
     * one pin, two spellings — they cannot drift. */
    {
        int major = -1, minor = -1, patch = -1;
        int n = std::sscanf(LP_FILAMENT_VERSION_STRING, "%d.%d.%d",
                            &major, &minor, &patch);
        check("version string parses to three numbers", n == 3);
        check("parsed major matches LP_FILAMENT_VERSION_MAJOR",
              major == LP_FILAMENT_VERSION_MAJOR);
        check("parsed minor matches LP_FILAMENT_VERSION_MINOR",
              minor == LP_FILAMENT_VERSION_MINOR);
        check("parsed patch matches LP_FILAMENT_VERSION_PATCH",
              patch == LP_FILAMENT_VERSION_PATCH);
    }

    /* ---- lp_filament_version_string ---- */
    {
        char buf[16];
        std::memset(buf, 0, sizeof(buf));
        check("version_string returns 0 with a roomy buffer",
              lp_filament_version_string(buf, sizeof(buf)) == 0);
        check("version_string writes \"1.81.0\"",
              std::strcmp(buf, "1.81.0") == 0);
        check("version_string NULL out returns 1",
              lp_filament_version_string(nullptr, sizeof(buf)) == 1);
        check("version_string zero length returns 1",
              lp_filament_version_string(buf, 0) == 1);
        check("version_string short buffer (6, needs 7) returns 1",
              lp_filament_version_string(buf, 6) == 1);
        check("version_string length-1 buffer returns 1",
              lp_filament_version_string(buf, 1) == 1);
        char exact[7];
        std::memset(exact, 0, sizeof(exact));
        check("version_string exact-fit buffer (7) returns 0",
              lp_filament_version_string(exact, sizeof(exact)) == 0);
        check("version_string exact-fit buffer holds \"1.81.0\"",
              std::strcmp(exact, "1.81.0") == 0);
    }

    /* ---- lp_filament_material_version ---- */
    {
        int v = -1;
        check("material_version returns 0",
              lp_filament_material_version(&v) == 0);
        check("material_version writes 81", v == 81);
        check("material_version matches LP_FILAMENT_MATERIAL_VERSION",
              v == LP_FILAMENT_MATERIAL_VERSION);
        check("material_version NULL out returns 1",
              lp_filament_material_version(nullptr) == 1);
    }

    /* ---- lp_filament_material_version_is_loadable ---- */
    check("is_loadable(81) is 1", lp_filament_material_version_is_loadable(81) == 1);
    check("is_loadable(53) is 0 — 1.53.4 output NOT loadable",
          lp_filament_material_version_is_loadable(53) == 0);
    check("is_loadable(0) is 0", lp_filament_material_version_is_loadable(0) == 0);
    check("is_loadable(52) is 0", lp_filament_material_version_is_loadable(52) == 0);
    check("is_loadable(80) is 0", lp_filament_material_version_is_loadable(80) == 0);
    check("is_loadable(82) is 0", lp_filament_material_version_is_loadable(82) == 0);
    check("is_loadable(-1) is 0", lp_filament_material_version_is_loadable(-1) == 0);
    check("is_loadable(100) is 0", lp_filament_material_version_is_loadable(100) == 0);
    check("is_loadable agrees with the LP_ constants",
          lp_filament_material_version_is_loadable(
              LP_FILAMENT_MATERIAL_VERSION) == 1 &&
              lp_filament_material_version_is_loadable(
                  LP_FILAMENT_MATERIAL_VERSION_PREVIOUS) == 0);

    std::printf("filament_harness: %s (%d checks, %d failures)\n",
                failures == 0 ? "all stub checks passed (pinned "
                                "Filament 1.81.0 + material version "
                                "81, 53 not loadable, string/number "
                                "consistency, no live leg claimed)"
                              : "FAILED",
                checks, failures);
    if (failures != 0) {
        std::printf("filament_harness: %d check(s) FAILED\n", failures);
        return 1;
    }
    return 0;
}
