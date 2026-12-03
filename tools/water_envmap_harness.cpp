/*
 * water_envmap_harness — non-Qt check of the linkpoint-base C ABI
 * Killer Frost water-prims REFLECTIONS CUBEMAP BIND surface
 * (mirror cycle 91, Dec 3, 2026: Android remote main
 * 0985e44181ffa59894e4de7d9f45f49b35a7c6dd, parent dedb0723;
 * the draw half was cycle 87, the displacer cuts cycle 89 —
 * the full diff was read via the GitHub API this cycle, see
 * docs/WATER-PRIMS-ENVMAP-PARAMETERS.md and the header comment
 * in include/linkpoint_base.h).
 *
 * SPDX-License-Identifier: MIT
 *
 * The PURE resolver (lp_env_map_bind_resolve) is computed by
 * the stub FOR REAL and is checked against the trunk's 7
 * EnvironmentMapBindTest vectors verbatim. Textures are
 * stand-in handles here — distinct addresses of two dummy
 * objects, the C ABI form of the trunk's generic stand-in
 * strings ("cubemap-A" / "cubemap-B"): identity is pointer
 * equality, exactly like the trunk's `===`. The session verb
 * (lp_water_prim_bind_environment_map) fails honestly
 * (LP_NOT_LINKED) — an echo, never a live prim-water
 * instance or Filament material instance.
 *
 * Traps this harness pins (do not "fix" them): same identity
 * (including null-to-null) is a NO-CHANGE — the flag is never
 * re-set and nothing is written; a null bind after a real
 * texture restores the WHITE PLACEHOLDER and flips the flag
 * to 0 (the analytic path resumes), it does not leave the old
 * texture bound; a fresh instance resolves against "nothing
 * applied" (applied = NULL) and takes an already-bound
 * cubemap at once — it never sits on the analytic path until
 * a rebind that may never come; the resolver returns the
 * NO-CHANGE form (texture NULL, flag 0) when changed is
 * false, and both fields are meaningless then; the region
 * water's bind is the SAME resolver applied to the region
 * instance — there is no separate region verb, so no check
 * invents one; the underwater variant is NOT in this commit
 * and no check invents it either.
 */
#include <cstdio>

#include "linkpoint_base.h"

static int failures = 0;

static void check(const char* name, int condition) {
    std::printf("  [%s] %s\n", condition ? "ok" : "FAIL", name);
    if (!condition) failures++;
}

/* Two distinct stand-in cubemap textures: their ADDRESSES are
 * the identities, the C ABI form of the trunk test's
 * "cubemap-A" / "cubemap-B" strings. Never dereferenced. */
static int cubemap_a_storage = 0;
static int cubemap_b_storage = 0;

int main() {
    LpEnvironmentMapBind bind;
    const LpTextureHandle cubemap_a = &cubemap_a_storage;
    const LpTextureHandle cubemap_b = &cubemap_b_storage;

    /* T1 — sameTextureIsNoChange: same identity must not rebind. */
    check("T1: resolve returns LP_OK",
          lp_env_map_bind_resolve(cubemap_a, cubemap_a, &bind) == LP_OK);
    check("T1: same identity is no change",
          bind.changed == 0);
    check("T1: no-change form carries NULL texture",
          bind.texture == nullptr);
    check("T1: no-change form carries flag 0",
          bind.use_environment_map == 0);

    /* T2 — nullToNullIsNoChange: null-to-null must not rebind. */
    check("T2: resolve returns LP_OK",
          lp_env_map_bind_resolve(nullptr, nullptr, &bind) == LP_OK);
    check("T2: null-to-null is no change",
          bind.changed == 0);
    check("T2: no-change form carries NULL texture",
          bind.texture == nullptr);
    check("T2: no-change form carries flag 0",
          bind.use_environment_map == 0);

    /* T3 — nullToTextureBindsAndEnables: first cubemap must bind. */
    check("T3: resolve returns LP_OK",
          lp_env_map_bind_resolve(cubemap_a, nullptr, &bind) == LP_OK);
    check("T3: first cubemap binds",
          bind.changed == 1);
    check("T3: bound texture is the incoming cubemap",
          bind.texture == cubemap_a);
    check("T3: flag flips to 1",
          bind.use_environment_map == 1);

    /* T4 — textureToOtherTextureRebinds: rebuilt cubemap rebinds.
     * (A rebuild is a FRESH Texture object, so the identity
     * moves — that move IS the rebind trigger.) */
    check("T4: resolve returns LP_OK",
          lp_env_map_bind_resolve(cubemap_b, cubemap_a, &bind) == LP_OK);
    check("T4: rebuilt cubemap rebinds",
          bind.changed == 1);
    check("T4: bound texture is the new cubemap",
          bind.texture == cubemap_b);
    check("T4: flag stays 1",
          bind.use_environment_map == 1);

    /* T5 — textureToNullUnbindsToPlaceholder: teardown unbinds. */
    check("T5: resolve returns LP_OK",
          lp_env_map_bind_resolve(nullptr, cubemap_a, &bind) == LP_OK);
    check("T5: teardown unbinds",
          bind.changed == 1);
    check("T5: unbind binds no texture (white placeholder)",
          bind.texture == nullptr);
    check("T5: flag flips back to 0",
          bind.use_environment_map == 0);

    /* T6 — freshInstanceTakesAlreadyBoundCubemap: a prim that
     * appears after the cubemap landed resolves against
     * "nothing applied" and takes the cubemap at once — it must
     * not sit on the analytic path until a rebind that may
     * never come. (Same resolve call as T3; the case is the
     * create path, not a different formula.) */
    check("T6: resolve returns LP_OK",
          lp_env_map_bind_resolve(cubemap_a, nullptr, &bind) == LP_OK);
    check("T6: fresh instance takes the already-bound cubemap",
          bind.changed == 1);
    check("T6: bound texture is the cubemap",
          bind.texture == cubemap_a);
    check("T6: flag is 1 on the fresh instance",
          bind.use_environment_map == 1);

    /* T7 — freshInstanceWithNoCubemapStaysAnalytic: no cubemap
     * anywhere means nothing to write; the white + 0 defaults
     * stand. */
    check("T7: resolve returns LP_OK",
          lp_env_map_bind_resolve(nullptr, nullptr, &bind) == LP_OK);
    check("T7: no cubemap anywhere is no change",
          bind.changed == 0);
    check("T7: no-change form carries NULL texture",
          bind.texture == nullptr);
    check("T7: no-change form carries flag 0",
          bind.use_environment_map == 0);

    /* E1 — NULL out is LP_INVALID_ARGUMENT, never a crash. */
    check("E1: NULL out returns LP_INVALID_ARGUMENT",
          lp_env_map_bind_resolve(cubemap_a, nullptr, nullptr) ==
              LP_INVALID_ARGUMENT);
    check("E1: NULL out with NULL texture returns LP_INVALID_ARGUMENT",
          lp_env_map_bind_resolve(nullptr, nullptr, nullptr) ==
              LP_INVALID_ARGUMENT);

    /* S1 — session verb: the bind fails honestly vs the stub.
     * Both branches of the syncEnvironment call site are
     * exercised: a live texture (rebuild branch) and NULL
     * (teardown branch — the cubemap is gone, the water falls
     * back to the analytic path). */
    check("S1: bind with a live texture returns LP_NOT_LINKED",
          lp_water_prim_bind_environment_map(cubemap_a) == LP_NOT_LINKED);
    check("S1: bind with NULL (teardown) returns LP_NOT_LINKED",
          lp_water_prim_bind_environment_map(nullptr) == LP_NOT_LINKED);
    check("S1: bind with the rebuilt texture returns LP_NOT_LINKED",
          lp_water_prim_bind_environment_map(cubemap_b) == LP_NOT_LINKED);

    if (failures == 0) {
        std::printf("water_envmap_harness: all checks passed\n");
    } else {
        std::printf("water_envmap_harness: %d check(s) FAILED\n", failures);
    }
    return failures == 0 ? 0 : 1;
}
