/*
 * Linkpoint Viewer for Linux — C ABI contract for linkpoint-base.
 *
 * SPDX-License-Identifier: MIT
 *
 * This header is the CONTRACT the Linux shell calls. It declares the
 * login/session surface the shell needs, in the exact terms of the
 * shared core's commonMain login model
 * (linkpoint-base src/commonMain/kotlin/app/linkpoint/core/login/Login.kt):
 *
 *   - Grid: AGNI / ADITI / OSGRID / KITELY (+ local OpenSim, see below)
 *   - LoginRequest: grid, username ("First Last"), password, start,
 *     deviceId, platform = "Linux", platformVersion = distro string
 *   - LoginClient.hashPassword: "$1$" + MD5 hex; truncated to 16 chars
 *     ONLY for Second Life login servers, never for OpenSim grids
 *     (a >16-char OpenSim password hashed truncated is rejected "key")
 *   - LoginClient.parseName: first/last split on space, dot or underscore;
 *     a lone name gets last name "Resident"
 *   - LoginFailure codes: mfa_required, bad_credentials,
 *     already_logged_in, terms, update_required, critical_message,
 *     account_disabled, mfa_failed, login_failed
 *   - LoginResult: agentId, sessionId, secureSessionId, circuitCode,
 *     simIp, simPort, seedCapability, first/last name, regionX/Y,
 *     message, mfaHash, firstLogin
 *
 * STATUS (Nov 30, 2026): the base does NOT yet export these symbols.
 * linkpoint-base declares the linuxX64() target and its shared sources
 * were compile-verified for linuxX64 on Nov 28, 2026 (a self-checking
 * tester ran green), but no @CName exports exist yet, so there is no
 * generated C header and no linkpoint-base.so to link against. The
 * functions below are therefore a TARGET CONTRACT: the base-side export
 * (WORK-QUEUE, owned by the base sessions — NOT this repo, per the
 * repo rule) must provide exactly these signatures, and this shell's
 * SessionController calls exactly these signatures. Until the export
 * lands, the shell builds against tools/linkpoint_base_stub.cpp, a
 * labelled stub that exists ONLY so the harness link-checks; it never
 * performs a login and must never ship.
 *
 * Nothing in this header invents protocol behaviour: every field and
 * rule above is copied from Login.kt / the official-viewer-governed
 * login flow it implements.
 */

#ifndef LINKPOINT_BASE_H
#define LINKPOINT_BASE_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stddef.h>
#include <stdint.h>

/* Version of the shared core this header was written against. */
#define LINKPOINT_BASE_ABI_VERSION "0.1.0"

/* ---- Grids ------------------------------------------------------- */
/* Keys match LoginClient.Grid.key. The local-OpenSim entry is the
 * development grid every platform uses for sandbox verification:
 * the local OpenSim ("Linkpoint Test") at http://127.0.0.1:9000/. */
#define LP_GRID_AGNI   "agni"    /* Second Life (Main Grid) */
#define LP_GRID_ADITI  "aditi"   /* Second Life Beta */
#define LP_GRID_OSGRID "osgrid"  /* OSgrid (OpenSim) */
#define LP_GRID_KITELY "kitely"  /* Kitely (OpenSim) */
#define LP_GRID_LOCAL  "local"   /* Local OpenSim, http://127.0.0.1:9000/ */

/* ---- Login -------------------------------------------------------- */

typedef struct LpLoginRequest {
    const char* grid_key;          /* one of LP_GRID_* above */
    const char* grid_login_url;    /* override; NULL = built-in URL for grid_key.
                                      Local OpenSim: "http://127.0.0.1:9000/" */
    const char* username;          /* "First Last", "first.last", or one name */
    const char* password;          /* plaintext; hashed inside the base */
    const char* start;             /* "last" (default), "home", or "uri:Region&x&y&z" */
    const char* mfa_token;         /* "" when none */
    const char* mfa_hash;          /* "" when none */
    const char* device_id;         /* random per-install id; hashed, never sent raw */
    const char* platform;          /* "Linux" on this shell */
    const char* platform_version;  /* distro string, e.g. "Ubuntu 24.04" */
} LpLoginRequest;

typedef struct LpLoginResult {
    char agent_id[64];
    char session_id[64];
    char secure_session_id[64];
    int32_t circuit_code;
    char sim_ip[64];
    int32_t sim_port;
    char seed_capability[512];
    char first_name[128];
    char last_name[128];
    int32_t region_x;
    int32_t region_y;
    char message[512];
    char mfa_hash[256];
    int32_t first_login; /* 1 / 0 / -1 when the grid does not send it */
    char inventory_root_id[64];
} LpLoginResult;

/*
 * lp_login — perform the XML-RPC login_to_simulator call and return the
 * parsed result. Blocks until the grid answers (call from a worker
 * thread; the Qt shell does). Returns 0 on success and fills `out`.
 * On failure returns non-zero, fills `error_buf` with a human-readable
 * message, and `error_code` (when non-NULL) with the LoginFailure code
 * ("bad_credentials", "mfa_required", ...). Never invents a result:
 * a transport failure is reported, not papered over.
 */
int lp_login(const LpLoginRequest* request, LpLoginResult* out,
             char* error_buf, size_t error_buf_len,
             char* error_code, size_t error_code_len);

/*
 * LpLoginFailure — what the grid refused a login for, as
 * LoginClient.describeFailure (Login.kt:224) reports it (D64.6,
 * pinned from base remote main 0f915818, tree 002f389d). The UI
 * uses `code` and `mfa_required` to respond. `grid_message` is
 * the grid's own words, verbatim, riding along for the UI;
 * `message` is the curated message for a KNOWN reason, or the
 * grid's message verbatim for an UNKNOWN reason (no
 * unverified-account reason is ever invented — an unknown
 * reason surfaces the grid's message word-for-word with code
 * "login_failed"). The eight known reasons, verbatim from
 * Login.kt REASONS: mfa_challenge -> mfa_required /
 * "This account uses multi-factor authentication. Enter the
 * code from your authenticator app."; key -> bad_credentials /
 * "The name or password is incorrect."; presence ->
 * already_logged_in / "This account is already logged in.
 * Wait a minute and try again, or log out of the other
 * session."; tos -> terms / "The grid requires you to accept
 * its Terms of Service before logging in."; update ->
 * update_required / "The grid requires a newer viewer
 * version."; critical -> critical_message / "The grid has a
 * critical message that must be read before logging in.";
 * disabled -> account_disabled / "This account has been
 * disabled."; mfa_failure -> mfa_failed / "The multi-factor
 * code was not accepted. Try the next code.". `mfa_required`
 * is 1 exactly for reasons mfa_challenge / mfa_failure.
 * Unknown reason + blank/missing grid message -> message
 * "Login failed". `reason` is echoed verbatim ("" when NULL).
 */
typedef struct LpLoginFailure {
    char reason[64];
    char code[32];
    int32_t mfa_required;
    char message[512];
    char grid_message[512];
} LpLoginFailure;

/*
 * lp_login_describe_failure — pure function: describe a grid
 * login refusal per LoginClient.describeFailure, no session,
 * no network. `reason` is the login reply's "reason" string
 * (NULL = ""), `grid_message` the reply's "message" string
 * (NULL = absent). Fills `out`; returns 0 on success,
 * non-zero when `out` is NULL (nothing is written then).
 */
int lp_login_describe_failure(const char* reason,
                              const char* grid_message,
                              LpLoginFailure* out);

/* lp_logout — end the session on the grid (best effort) and release
 * the session handle. Safe to call with NULL (no-op). */
void lp_logout(void);

/* lp_base_version — the shared core's version string ("0.1.0"). */
const char* lp_base_version(void);

/* ---- Session scope (linkpointMainScope, mirror cycle 42) -------- */
/*
 * Session scope — who owns the CoroutineScope a ViewerSession runs on.
 *
 * The C++ shell NEVER constructs a CoroutineScope and NEVER passes one
 * across the C ABI. The scope is owned by the base-side export, inside
 * the .so, and its lifecycle is tied to the session, not to any window:
 *
 *   - lp_login constructs the session: the export builds its
 *     ViewerSession with linkpointMainScope() as the 2nd positional
 *     argument (scope), one FRESH scope per login. The helper is
 *     linkpoint-base src/commonMain/kotlin/app/linkpoint/core/ShellScope.kt,
 *     landed in base remote main f251ca87 (Dec 1, 2026, 16:48 CST):
 *       fun linkpointMainScope(): CoroutineScope = MainScope()
 *     KDoc (verbatim): "The session scope for shells that cannot
 *     construct one themselves. The Apple shell (Swift) has no way to
 *     build a CoroutineScope: kotlinx.coroutines' MainScope() factory
 *     is not re-exported through this framework's generated header
 *     (only types the core's own public API references are), so the
 *     core hands shells a scope here. Android/Windows shells running
 *     Kotlin call MainScope() directly and do not need this."
 *     ViewerSession ctor (base ViewerSession.kt:97-105, read-only):
 *       class ViewerSession(private val http: Http,
 *                           private val scope: CoroutineScope, ...)
 *   - lp_logout destroys the session: the export cancels that scope.
 *     Session-scoped work (caps polling, circuit keep-alive, macro
 *     callbacks, animation clocks) stops with the session; nothing
 *     outlives lp_logout.
 *   - A second lp_login after lp_logout gets a FRESH scope, never a
 *     reused or already-cancelled one. Reusing a cancelled scope would
 *     silently drop every coroutine the new session launches.
 *   - Scope lifetime is session lifetime, NOT window lifetime: the Qt
 *     session window may open and close while a session lives, and the
 *     login window exists before any session exists. Never tie the
 *     scope to a QWidget's lifetime.
 *
 * NO dedicated lp_session_scope_* symbol is declared here, deliberately:
 * the scope is an internal detail of the export's session construction,
 * not a shell-callable operation, and this header already has the
 * session verbs (lp_login creates the session, lp_logout destroys it).
 * Adding lp_session_create / lp_session_destroy would invent a second,
 * parallel session-lifecycle API that no shell calls and no base code
 * implements. The rule above is the contract the export must satisfy;
 * the harness (tools/scope_harness.cpp) checks its observable shape
 * against the stub. No Kotlin/Native @CName spelling is invented here:
 * linkpointMainScope() is a plain commonMain Kotlin function, already
 * landed in base — the only spelling still to confirm on a real build
 * is the generated-header name the Apple shells see, which is a
 * TODO(first-Xcode-build) for iOS/macOS, not a Linux concern.
 * This section therefore adds ZERO counted names to the freeze
 * (214 standalone / 224 standing order, unchanged).
 */

/* ---- Animesh (U-58, design §14) ---------------------------------- */
/*
 * Contract for the base's U-58 animesh surface, landed in
 * linkpoint-base main 2fe32317 (local 9942442, tree 6799cbda).
 * Source of truth (read-only, do not modify base-seed):
 *   core/scene/Animesh.kt — AnimeshSettings, AnimeshObject,
 *     AnimeshStore (detection = linkset root's 0x70 extended-mesh
 *     flag, single LE U32, LLExtendedMeshParams, official viewer
 *     llprimitive.cpp @ cf586871 :2273-2285)
 *   net/Wire.kt + net/Messages.kt — ObjectAnimation = high(30),
 *     decode arm (Sender + AnimationList)
 *   scene/ObjectDecoder.kt — 0x70 branch in parseExtraAt (LE U32,
 *     Full + Compressed paths)
 *   scene/SceneStore.kt — linkRoot (walks the linkset, stops at an
 *     avatar parent)
 *   render/AvatarComplexityGatherer.kt — controlAvatarCost
 *   ViewerSession.kt — animesh store + settings flow, onMessage
 *     detection hook, ObjectAnimation arm, requestAnimeshRig,
 *     animeshPose, animeshBounds, renderDecisionInputs
 *     (isControlAvatar + complexity via complexityFor)
 *
 * Cost rule (goldens 2770): an attached animesh root costs as a
 * control avatar — ARC +1250 base term + 1000 surcharge — and joins
 * its owner's total, never the attachment list; in-world animeshes
 * carry their own control cost with no avatar total. The U-57
 * only-myself filter exempts animeshes.
 *
 * ObjectAnimation feed: the feed itself is BASE-INTERNAL. The base
 * consumes ObjectAnimation in ViewerSession.onMessage (subject-generic
 * AnimationPlayer keyed by the object id); the shell has no feed call
 * to make and must not re-implement one. The shell's observable end
 * of the feed is lp_animesh_pose below. No lp_* feed symbol is
 * declared here, deliberately — declaring one would invent a base
 * function that does not exist.
 *
 * STATUS (Nov 30, 2026): same as the login surface — the base does
 * NOT yet export these symbols. These declarations are the TARGET
 * CONTRACT the base-side export must satisfy.
 */

/* AnimeshSettings — mirrors core/scene/Animesh.kt exactly, including
 * viewer defaults: allowLeftClick=false, maxLegalOffset=3.0,
 * maxLegalSize=64.0, debug=false. */
typedef struct LpAnimeshSettings {
    int32_t allow_left_click;  /* 1 = left-click selects the animesh */
    float max_legal_offset;    /* metres; viewer default 3.0 */
    float max_legal_size;      /* metres; viewer default 64.0 */
    int32_t debug;             /* 1 = animesh debug output */
} LpAnimeshSettings;

/* Axis-aligned bounding box, animesh local space (animeshBounds). */
typedef struct LpAabb {
    float min_x, min_y, min_z;
    float max_x, max_y, max_z;
} LpAabb;

/*
 * lp_animesh_get_settings / lp_animesh_set_settings — read / replace
 * the animesh settings (ViewerSession.setAnimeshSettings; the shell
 * persists them, the core owns the shape and the defaults). Returns
 * 0 on success, non-zero with "base_not_linked" until the export
 * lands. Settings live in ~/.config/linkpoint/ on the Linux shell
 * (XDG), never beside the binary.
 */
int lp_animesh_get_settings(LpAnimeshSettings* out);
int lp_animesh_set_settings(const LpAnimeshSettings* settings);

/*
 * lp_animesh_is_animesh — 1 when object_id (UUID string) is a known
 * animesh root's full id (AnimeshStore.isAnimesh — the control
 * avatar's identity, U-57's isControlAvatar), 0 when known but not
 * an animesh, -1 when the id is unknown / base not linked.
 */
int lp_animesh_is_animesh(const char* object_id);

/*
 * lp_animesh_request_rig — resolve one animesh root's rig
 * (ViewerSession.requestAnimeshRig; localId may name the root or any
 * of its children — the linkset root is resolved first). Returns 1
 * when the fetch started, 0 when the object is unknown / not an
 * animesh / not a mesh / already resolved. The shell calls this only
 * while the record's rigResolved is false; a skinless mesh or a
 * failed fetch settles the record without a binding.
 */
int lp_animesh_request_rig(int64_t local_id);

/*
 * lp_animesh_pose_count / lp_animesh_pose_joint — the blended joint
 * pose of one animesh root (ViewerSession.animeshPose: the
 * subject-generic posedPose with the root's full id as subject).
 * pose_count returns the joint count, or -1 when the root is unknown
 * / base not linked. pose_joint fills name_buf (NUL-terminated),
 * pos_xyz (joint position) and rot_xyzw (joint rotation quaternion)
 * for joint `index`; returns 0 on success, non-zero otherwise.
 */
int lp_animesh_pose_count(const char* root_id);
int lp_animesh_pose_joint(const char* root_id, int32_t index,
                          char* name_buf, size_t name_buf_len,
                          float pos_xyz[3], float rot_xyzw[4]);

/*
 * lp_animesh_bounds — the exact pose-aware bound of an animesh
 * root's rigged mesh (ViewerSession.animeshBounds: root's decoded
 * mesh deformed by the current pose, animesh local space, U-31
 * riggedAttachmentBounds shape). Returns 0 and fills `out` on
 * success; 1 when the mesh has not arrived or the rig is unresolved
 * (the shell draws the animesh UNCULED until then); -1 when the root
 * is unknown / base not linked.
 */
int lp_animesh_bounds(const char* root_id, LpAabb* out);

/*
 * lp_animesh_control_cost — one animesh root's own ARC total
 * (ViewerSession.controlAvatarComplexityFor / gatherer
 * controlAvatarCost: accountRenderComplexityForObject on the root
 * volume; attached roots additionally join their owner's total).
 * Returns the cost (>= 0), or -1 when the root is unknown / not yet
 * computed / base not linked. The 2770 golden is the attached-root
 * case (+1250 base term + 1000 surcharge + mesh/child terms).
 */
int64_t lp_animesh_control_cost(const char* root_id);

/*
 * lp_animesh_complexity_for — this id's ARC total, or -1 when not
 * computed yet (ViewerSession.complexityFor: avatar map, falling
 * back to the control-avatar map — so a control avatar's own cap can
 * fire through renderDecisionInputs).
 */
int64_t lp_animesh_complexity_for(const char* object_id);
/* ---- Sun/moon light at night (E-1, design §6) ---------------------- */
/*
 * Contract for the base's E-1 sun/moon light surface, landed in
 * Kaleaon/Linkpoint-Android main 5ae59cff (sessions 225/226/227).
 * Source of truth (read-only, do not modify the Android trunk):
 *   core/.../env/Environment.kt — SkyState.lightDirection /
 *     lightDiffuse (Env.sample / skyState): the up body rules —
 *     sun diffuse when the sun is up, moon diffuse when the moon is
 *     up, BLACK (0,0,0) when neither is up; lightDirection is
 *     (0,0,-1) when neither is up (viewer getLightDirection
 *     else-branch, llsettingssky.cpp:1352-1367; getLightDiffuse
 *     :1369-1384; setupHWLights Light0 black, pipeline.cpp:5812-5819)
 *   app/.../world/EnvironmentRenderer.kt — feeds
 *     lighting.lightColor + water uLightColor from st.lightDiffuse,
 *     lighting.lightDir from st.lightDirection, water uLightDir
 *     from the same direction.
 *
 * Fixed 3.0f intensity is NOT a gap and is NOT a shell knob: it
 * matches the official viewer's non-classic ×3.0
 * (deferredUtil.glsl:615, sunlit * 3.0 * scol). Do not "fix" it.
 * sceneLightStrength (RenderSunDynamicRange: 3.5 sun overhead /
 * 1.5 night, llsettingsvo.cpp:674-676) divides ONLY the forward
 * backlight (sumLightsSpecularV:47) — it scales neither the sun
 * nor deferred punctual lights.
 *
 * Deliberately NOT declared:
 *   - No haze-on-objects call. E-2 is CLOSED: the deferred viewer
 *     applies NO haze to objects (pbrBaseLight never touches
 *     additive/atten; softenLightF never calls
 *     atmosFragLightingLinear). The shell must NOT add a haze term
 *     to lit objects, and must NOT copy the forward-path
 *     atmosLighting haze into the deferred path. The forward-path
 *     question (trunk's hand-rolled unlit model vs atmosLighting)
 *     is an open design question, not a symbol.
 *   - No SH-ambient call HERE — E-6 is CLOSED (session 259/260,
 *     design §6; see the "SH ambient / cloud shadow on objects
 *     (E-6)" section below): the viewer has NO SH irradiance
 *     builder, so there is no SH-ambient symbol to declare. The
 *     split is: EnvSample.ambientColor is the RAW sky ambient
 *     (scene ambient, feeds Lighting.ambient → IBL intensity),
 *     SkyState.sunAmbient keeps the C++ raise as the WATER-ambient
 *     input only, and the SH irradiance colours carry no ambient
 *     term. The analytic amblit term for lit materials is the
 *     E-6 remainder, DECIDED in session 260 (design §6) — its
 *     Linux uniform contract is the material-wiring follow-up,
 *     not a symbol in this section.
 *   - No setupHWLights fixed-function symbol: the trunk follows
 *     the SHADER-level rule (direction (0,0,-1), black) for its
 *     lightDirection/lightDiffuse, not the fixed-function
 *     (0,1,0,0) direction (pipeline.cpp:5812-5819); the colour is
 *     black in both paths so the direction difference is moot.
 *
 * STATUS (Nov 30, 2026): same as the login/animesh surfaces — the
 * base does NOT yet export these symbols. These declarations are
 * the TARGET CONTRACT the base-side export must satisfy.
 */

/* One environment light sample: the up-body rule, whole. */
typedef struct LpEnvLightState {
    int32_t sun_up;          /* 1 when the sun is above the horizon */
    int32_t moon_up;         /* 1 when the moon is above the horizon */
    float light_direction[3]; /* sun dir / moon dir / (0,0,-1) neither-up */
    float light_diffuse[3];   /* sun diffuse / moon diffuse / (0,0,0) neither-up */
    float sun_direction[3];   /* sun direction regardless of up state */
    float moon_direction[3];  /* moon direction regardless of up state */
    float sun_diffuse[3];     /* attenuated sunlight colour */
    float moon_diffuse[3];    /* attenuated sunlight × moonBrightness
                                 (moonBrightness 0.001 when the moon is down) */
    float scene_light_strength; /* RenderSunDynamicRange-derived:
                                 3.5 sun overhead / 1.5 night; divides
                                 ONLY the forward backlight */
    float sun_intensity;      /* 3.0f — the viewer's non-classic ×3.0
                                 (deferredUtil:615); a constant, not a knob */
} LpEnvLightState;

/*
 * lp_env_light_state — read the current environment light sample
 * (Env.sample → SkyState, as above). Returns 0 on success and
 * fills `out`; non-zero with "base_not_linked" until the export
 * lands. The shell reads this once per frame and feeds the
 * Filament directional light + the water material from it (see
 * docs/E1-SUN-MOON-LIGHT-PARAMETERS.md). The sample is a snapshot:
 * the shell must not cache it across environment changes.
 */
int lp_env_light_state(LpEnvLightState* out);

/*
 * lp_env_light_diffuse — the scene light colour alone
 * (SkyState.lightDiffuse): sun diffuse / moon diffuse / black.
 * Fills rgb[3]; returns 0 on success, non-zero until the export
 * lands. Equivalent to lp_env_light_state's light_diffuse field;
 * provided for the water-material path, which needs only the
 * colour (water uLightColor).
 */
int lp_env_light_diffuse(float rgb[3]);

/*
 * lp_env_light_direction — the scene light direction alone
 * (SkyState.lightDirection): sun / moon / (0,0,-1) neither-up.
 * Fills xyz[3]; returns 0 on success, non-zero until the export
 * lands. The Filament directional light's direction comes from
 * here (lighting.lightDir); the water material's uLightDir too.
 */
int lp_env_light_direction(float xyz[3]);

/*
 * lp_env_water_light_color — the water material's light colour
 * (EnvironmentRenderer water uLightColor). Identical in value to
 * lp_env_light_diffuse: the water is lit by the same up body, and
 * goes black when neither body is up. A separate symbol because
 * the water path is a separate material binding (uLightColor in
 * the water material, not the scene lighting.lightColor) — if a
 * future base revision ever diverges the two, this symbol is
 * where the divergence lands, not a shell-side copy of the
 * diffuse. Returns 0 on success, non-zero until the export lands.
 */
int lp_env_water_light_color(float rgb[3]);

/*
 * lp_env_scene_light_strength — the RenderSunDynamicRange-derived
 * divisor (3.5 sun overhead / 1.5 night). Fills `out`; returns 0
 * on success, non-zero until the export lands. The shell applies
 * it ONLY to the forward backlight (the avatar backlight, see
 * docs/E1-SUN-MOON-LIGHT-PARAMETERS.md) — never to the sun/moon
 * directional light and never to deferred punctual lights.
 */
int lp_env_scene_light_strength(float* out);

/* ---- SH ambient / cloud shadow on objects (E-6, design §6) -------- */
/*
 * Contract for the base's E-6 SH-ambient surface, landed in
 * Kaleaon/Linkpoint-Android main 7e3addba (session 259, local
 * 6db0651, tree ab5654f6; capture note
 * sh-ambient-e6-s259.md). Source of truth (read-only, do not
 * modify the Android trunk):
 *   core/.../env/Environment.kt — SkyState.sunAmbient /
 *     moonAmbient (Env.skyState :498/:501), EnvSample.ambientColor
 *     (RegionEnvironment.kt:42), Env.normalizeSky (sky.ambient,
 *     cloudShadow)
 *   core/.../env/Amblit.kt — the session-260 remainder decision
 *     (pure core; material wiring is the next chunk, NOT here)
 *   design §6 E-6 — CLOSED (session 259 spec-capture
 *     browser-task:e48cc3e0, pinned cf58687; water cites
 *     CORRECTED session 260, browser-task:b4e4cbd9).
 *
 * The s225 "SH ambient design decision" framing was WRONG — the
 * capture proved it, so there was no decision to make, only a
 * correction to apply:
 *
 *   - The viewer has NO spherical-harmonics irradiance builder
 *     at all. Irradiance is a cubemap:
 *     LLReflectionMapManager::updateProbeFace renders the default
 *     probe with sky/water/terrain/clouds only
 *     (llreflectionmapmanager.cpp:783), then gIrradianceGenProgram
 *     (class2/interface/irradianceGenF.glsl:185-214, 32-sample
 *     cosine-weighted hemisphere filter) writes the 16px
 *     mIrradianceMaps (:991-992). There is no SH-ambient symbol
 *     to declare, and none is declared here.
 *   - The C++ mSunAmbient raise EXISTS but is a dead end:
 *     LLSettingsSky::calculateLightSettings,
 *     llsettingssky.cpp:1733-1738:
 *       mSunAmbient = ambient + (1-ambient)*cloudShadow*0.5
 *     but getSunAmbient/getMoonAmbient have NO caller outside
 *     LLSettingsSky at cf58687 (code-search result; no C++ caller,
 *     no shader uniform receives them). Do NOT port it as a
 *     scene-ambient raise.
 *   - The operative raise is SHADER-side:
 *     calcAtmosphericVars / calcAtmosphericVarsLinear
 *     (class1/windlight/atmosphericsFuncs.glsl:110-125) recompute
 *     tmpAmbient = amb_color + (1-amb_color)*cloud_shadow*0.5,
 *     giving amblit = pow(tmpAmbient, 0.9)*0.57, which
 *     softenLightF.glsl:163,174 feeds as the PBR irradiance seed.
 *     The bound ambient_color uniform is the RAW ambient
 *     (getTotalAmbient() = raw ambient, llsettingssky.cpp:1758;
 *     llsettingsvo.cpp:725-747 applyToUniforms, :793 applySpecial)
 *     — the raise is re-applied in-shader, never bound.
 *   - The probe scale is unraised: refParams.x comes from the
 *     separate reflection_probe_ambiance setting
 *     (llsettingssky.cpp:1822-1830;
 *     llreflectionmapmanager.cpp:1094, 1131-1134, 1208-1212), NOT
 *     from ambient or mSunAmbient — no cloudShadow input. Second,
 *     weaker route: skyF/cloudsF bake the same raise into the
 *     sky/cloud colours (class1/deferred/skyF.glsl:188-196
 *     below-cloud only; cloudsF.glsl:153-154, 178-183) rendered
 *     into the probe cubemap — and during the irradiance pass the
 *     AMBIENT uniform is forced to 0 (llsettingsvo.cpp:825-827),
 *     so the baked-in raise there is only the
 *     (1-0)*cloud_shadow*0.5 residual.
 *   - Water (CORRECTED session 260 — the s259 waterF.glsl:387/:526
 *     cites are WRONG: waterF.glsl is 347 lines at cf58687):
 *     NO ambient_color uniform, NO cloud_shadow term — its
 *     ambient is amblit from calcAtmosphericVarsLinear (:213-217,
 *     with the wave normal; :293 irradiance = 0; :299
 *     sampleReflectionProbesWater, :301 sampleReflectionProbes;
 *     the filled irradiance is never consumed in main — the
 *     colour uses radiance). The raise reaches water through the
 *     analytic term, not through mSunAmbient.
 *
 * Trunk split (mirror this as the C ABI contract):
 *   - EnvSample.ambientColor is now the RAW sky ambient by day
 *     (moonAmbient by night, unchanged) and is what feeds
 *     Lighting.ambient → DynamicSH.iblIntensity + the reflections
 *     fingerprint — so the cloud-shadow raise NO LONGER reaches
 *     the IBL intensity, matching the viewer's unraised probe
 *     scale. (RegionEnvironment.kt:42: ambientColor =
 *     if (state.sunUp) sky.ambient else state.moonAmbient.)
 *   - The water ambient (uSurfaceAmbient, incl. the underwater
 *     variant) KEEPS the raised SkyState.sunAmbient — the trunk's
 *     flat analogue of the viewer's raised amblit for water; the
 *     exact pow/0.57 shaping is NOT reproduced (recorded
 *     deviation). Changing water to raw would have made it LESS
 *     viewer-faithful.
 *   - SkyState.sunAmbient keeps the C++ raise (fixture-pinned,
 *     env_ref.json) with a narrowed KDoc: it is the water-ambient
 *     input only. (Environment.kt:498: sunAmbient[i] =
 *     sky.ambient[i] + (1 - sky.ambient[i]) * sky.cloudShadow *
 *     0.5, per channel.)
 *   - The SH irradiance colours carry no ambient term (matching
 *     irradianceGenF, which has no ambient/cloud term of its own)
 *     and no SH ambient term is added — the "SH should carry an
 *     ambient term" decision is CLOSED as a non-question.
 *
 * Golden (trunk EnvTest.sceneAmbientIsRawAmbientUnderCloudShadow):
 * sky ambient (0.25, 0.25, 0.25), cloudShadow 0.5 →
 * sunAmbient (0.4375, 0.4375, 0.4375) raised,
 * ambientColor (0.25, 0.25, 0.25) raw.
 * (0.25 + 0.75 * 0.5 * 0.5 = 0.4375, per channel.)
 * moonAmbient is the viewer's FIXED mMoonAmbient,
 * LLColor3(0.66, 0.66, 1.2) * 0.0125 =
 * (0.00825, 0.00825, 0.015) — no raise, no sky input.
 *
 * E-6 REMAINDER — DECIDED (session 260, design §6; pure core
 * Amblit.kt landed in the trunk, material wiring is the next
 * chunk): the viewer does NOT feed objects amblit AND probe
 * additively — it MIXES them. softenLightF.glsl:157
 * calcAtmosphericVarsLinear; :163 amblit_linear = amblit; :174
 * irradiance = amblit_linear; :179 sampleReflectionProbes
 * (reflectionProbeF.glsl:774-779, tapIrradianceMap :569/:571:
 * col = probe * s; col = mix(amblit, col, min(s, 1.0))) — so
 * diffuse IBL = (1-s)·amblit + s²·probe, s = refParams[i].x
 * (irradiance scale; probe scale default 1.0 for legacy /
 * auto-adjust skies, the asset value for EEP skies that carry
 * the reflection_probe_ambiance key). amblit is PER-FRAGMENT:
 * ambientLighting(norm, light_dir)
 * (atmosphericsFuncs.glsl:137-144: min(|dot|,1)*0.5, squared,
 * 1-that — a scalar in [0.75, 1.0]) multiplies amblit in
 * calcAtmosphericVarsLinear :152; non-classic :154-159 decodes
 * amblit sRGB→linear, takes greyscale luminance
 * (0.2126, 0.7152, 0.0722), :164 multiplies by
 * sky_ambient_scale (RenderSkyAmbientScale 1.5). DECISION
 * (Filament expression): (a) the IndirectLight intensity
 * carries the s² probe weight, and (b) the amblit term enters
 * prim_lit.mat (+ masked sibling) as a postLightingColor
 * additive: amblitFrag · (1-s) · baseColor/π, where amblitFrag =
 * uAmblitGrey × ambientLightingFactor(material.normal,
 * uAmblitLightDir), from per-frame uniforms (uAmblitGrey,
 * uAmblitLightDir, uAmblitWeight — the PRECOMPUTED 1-s, NOT the
 * raw probe scale; there is no uAmblitProbeScale uniform, session
 * 262 corrected the design's naming). At s = 1 the additive
 * vanishes and the material is pure probe — exactly the viewer
 * at defaults. NOT emissive (must never trip bloom); NOT
 * ambientOcclusion. CONSEQUENCE: DynamicSH.iblIntensity
 * (ambient) — the Lumiya luminance×4 rule — is SUPERSEDED by
 * the probe-scale rule. The Linux amblit RESOLVER contract
 * (the pure functions below, mirror cycle 57) is declared in
 * the "Analytic amblit term (E-6 remainder)" section that
 * follows this one; the material-wiring contract (the three
 * uniforms + reamblit + iblIntensity(ambient, probeScale) +
 * probe-scale-aware fingerprint) is declared in the "Amblit
 * material wiring (E-6 remainder, session 262)" section after
 * it (mirror cycle 59).
 *
 * Deliberately NOT declared:
 *   - No amblit MATERIAL / RENDERER binding symbol in THIS
 *     section — no uniform-binding call, no prim_lit.mat /
 *     masked-sibling material symbol, no EnvironmentRenderer
 *     bind symbol. The pure resolver (tmpAmbient / amblitRaw /
 *     ambientLightingFactor / amblitGreyPerFrame /
 *     amblitClassicPerFrame / probeMixWeights /
 *     mixAmblitProbe / probeScaleForAsset / resolveBind) IS
 *     declared in the section below (mirror cycle 57); the
 *     binding that consumes it is declared in the "Amblit
 *     material wiring" section after it (mirror cycle 59:
 *     lp_materials_reamblit + lp_dynamic_sh_ibl_intensity +
 *     lp_env_indirect_light_update + lp_env_reflections_update
 *     + lp_env_sky_probe_scale).
 *   - No SH-ambient symbol — the viewer has no SH irradiance
 *     builder; the SH colours carry no ambient term.
 *   - No reflection_probe_ambiance / probe-scale symbol in THIS
 *     section — the probe scale is a Sky asset value read by
 *     the base; the shell reads the resolved scale through
 *     lp_env_sky_probe_scale (wiring section, mirror cycle 59)
 *     and feeds it to lp_amblit_resolve_bind /
 *     lp_dynamic_sh_ibl_intensity — it never parses the asset
 *     itself.
 *   - No irradiance-cubemap / probe-render symbol — the probe
 *     render + irradiance filter are base/renderer-internal.
 *   - No getSunAmbient / getMoonAmbient C++-port symbol — the
 *     C++ raise is a dead end outside LLSettingsSky.
 *   - No scene-ambient-raise symbol — the raise must NEVER be
 *     applied to the scene ambient; that was the s225 error.
 *
 * COUNTED NAMES (this section): +4, PROPOSED-ONLY — the freeze
 * moves 270 -> 274 standalone / 280 -> 284 standing order.
 * The one pure helper (lp_env_sun_ambient_raise) is computed
 * for real by the stub and is NOT a counted name, exactly as
 * the cycle-45/51 pure helpers.
 * They are PROPOSED-ONLY until the E-6 C-ABI claim freezes
 * them.
 *
 * STATUS (Dec 2, 2026): same as the login/animesh/E-1/macro
 * surfaces — the base does NOT yet export these symbols. These
 * declarations are the TARGET CONTRACT the base-side export
 * must satisfy.
 */

/* One environment ambient sample: the split, whole. */
typedef struct LpEnvAmbientState {
    float scene_ambient[3]; /* EnvSample.ambientColor — the RAW sky
                               ambient by day, moonAmbient by night.
                               Feeds Lighting.ambient → IBL
                               intensity + reflections fingerprint.
                               The cloud-shadow raise NEVER reaches
                               this value. */
    float sun_ambient[3];   /* SkyState.sunAmbient — the C++ raise,
                               per channel: ambient + (1-ambient) *
                               cloudShadow * 0.5. The WATER-ambient
                               input ONLY. */
    float moon_ambient[3];  /* SkyState.moonAmbient — the viewer's
                               FIXED mMoonAmbient (0.00825, 0.00825,
                               0.015). No raise, no sky input. */
    float cloud_shadow;     /* Sky cloud_shadow, 0..1 — the raise
                               driver. */
    int32_t sun_up;         /* 1 when the sun is the up body (scene
                               ambient is the raw sky ambient);
                               0 at night (scene ambient is
                               moonAmbient). */
} LpEnvAmbientState;

/*
 * lp_env_sun_ambient_raise — the C++ mSunAmbient raise, pure,
 * per channel (llsettingssky.cpp:1733-1738):
 *   raised = ambient + (1 - ambient) * cloudShadow * 0.5
 * Computed for real (not a counted name). The trunk's
 * SkyState.sunAmbient is this formula; the harness pins the
 * golden (0.25, 0.5 → 0.4375). The shell must NEVER apply
 * this to the scene ambient — it is the water-ambient input
 * only.
 */
float lp_env_sun_ambient_raise(float ambient, float cloud_shadow);

/*
 * lp_env_ambient_state — read the current environment ambient
 * sample (Env.sample → SkyState + EnvSample.ambientColor, as
 * above). Returns 0 on success and fills `out`; non-zero with
 * "base_not_linked" until the export lands. The shell reads
 * this once per frame alongside lp_env_light_state and feeds
 * the Filament IndirectLight intensity + the water material
 * from it (see docs/E6-SH-AMBIENT-PARAMETERS.md). The sample
 * is a snapshot: the shell must not cache it across
 * environment changes.
 */
int lp_env_ambient_state(LpEnvAmbientState* out);

/*
 * lp_env_scene_ambient — the scene ambient alone
 * (EnvSample.ambientColor): the RAW sky ambient by day,
 * moonAmbient by night. Fills rgb[3]; returns 0 on success,
 * non-zero until the export lands. Equivalent to
 * lp_env_ambient_state's scene_ambient field; provided for
 * the IBL path, which needs only the ambient (Lighting.ambient
 * → DynamicSH.iblIntensity + reflections fingerprint).
 */
int lp_env_scene_ambient(float rgb[3]);

/*
 * lp_env_water_ambient — the water material's ambient
 * (EnvironmentRenderer water uSurfaceAmbient, incl. the
 * underwater variant): the RAISED SkyState.sunAmbient. Fills
 * rgb[3]; returns 0 on success, non-zero until the export
 * lands. Identical in value to lp_env_sun_ambient: the water
 * is fed by the raised value, and the raise's exact pow/0.57
 * shaping is NOT reproduced (recorded deviation — the trunk's
 * flat analogue of the viewer's raised amblit for water). A
 * separate symbol because the water path is a separate material
 * binding (uSurfaceAmbient in the water material, not the
 * scene Lighting.ambient) — if a future base revision ever
 * diverges the two, this symbol is where the divergence lands,
 * not a shell-side copy of the raise.
 */
int lp_env_water_ambient(float rgb[3]);

/*
 * lp_env_sun_ambient — the raised SkyState.sunAmbient alone
 * (the C++ mSunAmbient raise, fixture-pinned). Fills rgb[3];
 * returns 0 on success, non-zero until the export lands. The
 * WATER-ambient input only — never the scene ambient, never
 * the IBL intensity. Equivalent to lp_env_water_ambient's
 * value today; kept as its own symbol because it names the
 * SkyState field, while lp_env_water_ambient names the water
 * material binding that consumes it.
 */
int lp_env_sun_ambient(float rgb[3]);

/* ---- Analytic amblit term (E-6 remainder, design §6) -------------- */
/*
 * Contract for the base's analytic amblit surface, landed in
 * Kaleaon/Linkpoint-Android main 36412dcf (session 260, local
 * 2fd1b7d, tree f84252ae; capture note amblit-term-s260.md).
 * Source of truth (read-only, do not modify the Android trunk):
 *   core/.../env/Amblit.kt — the pure resolver (this section's
 *     functions, one for one) + AmblitTest 13/13 (the harness
 *     below reproduces every vector)
 *   core/.../env/DynamicSH.kt:104 — srgbToLinear, the sRGB EOTF
 *     the grey path decodes with
 *   design §6 E-6 — CLOSED (session 259) with the remainder
 *     DECIDED here (session 260, spec-capture
 *     browser-task:b4e4cbd9, pinned cf58687).
 *
 * The viewer MIXES amblit and probe irradiance; it does not add
 * them. softenLightF.glsl:174 seeds irradiance = amblit_linear,
 * then sampleReflectionProbes (reflectionProbeF.glsl:774-779,
 * tapIrradianceMap :569/:571: col = probe * s; col = mix(amblit,
 * col, min(s, 1.0))) replaces it — so diffuse IBL =
 * (1-s)·amblit + s²·probe, s = refParams[i].x, the probe's
 * irradiance scale. s = 0 → pure amblit, s = 1 → pure probe.
 * adjustIrradiance (softenLightF.glsl:109-117) is a no-op
 * without HAS_SSAO. The legacy branch (:214/:219/:221/:224)
 * uses the same mix via sampleReflectionProbesLegacy (:842-864).
 *
 * amblit itself (calcAtmosphericVars /
 * calcAtmosphericVarsLinear, atmosphericsFuncs.glsl:110-125 /
 * :147-165): tmpAmbient = amb_color + (1 - amb_color) *
 * cloud_shadow * 0.5, amblit = pow(tmpAmbient, 0.9) * 0.57;
 * the non-classic branch (:154-159) decodes it sRGB→linear
 * and desaturates to greyscale luminance (dot with
 * (0.2126, 0.7152, 0.0722)); :164 amblit *= sky_ambient_scale
 * (RenderSkyAmbientScale, default 1.5). It is PER-FRAGMENT:
 * ambientLighting(norm, light_dir) (:137-144: min(|dot|, 1) *
 * 0.5, squared, 1 - that — a scalar in [0.75, 1.0]) scales it
 * by the surface normal in calcAtmosphericVarsLinear :152.
 *
 * Probe scale default (raw read of llsettingssky.cpp):
 * reflection_probe_ambiance (:253);
 * DEFAULT_AUTO_ADJUST_PROBE_AMBIANCE = 1.f (:259-261);
 * getReflectionProbeAmbiance(auto_adjust) (:3394-3409)
 * returns 1.0 when auto-adjusting, else the asset value — so
 * s = 1.0 for legacy/auto-adjust skies (the default, including
 * the built-in default sky) and the asset value for EEP skies
 * that carry the key. At s = 1 the viewer diffuse IBL is pure
 * probe and amblit contributes nothing. An absent key means
 * auto-adjust (loadValuesFromLLSD :2197-2213 sets
 * mReflectionProbeAmbiance = 0).
 *
 * FILAMENT EXPRESSION — the contract (session-260 decision;
 * the material wiring that consumes it is the NEXT chunk,
 * Android session 262, and is NOT declared here):
 *   (a) The IndirectLight intensity carries the s² probe
 *       weight: intensity = probeWeight × the SH-derived
 *       intensity, where probeWeight = wMix × s with wMix =
 *       clamp(s, 0, 1). The trunk's existing single-intensity
 *       structure is kept (the specular follows the diffuse
 *       scale, as today; the viewer's separate refParams.y
 *       radiance scale is a recorded deviation, NOT
 *       implemented). CONSEQUENCE: DynamicSH.iblIntensity
 *       (ambient) — the Lumiya luminance×4 rule — is
 *       SUPERSEDED by this probe-scale rule; the noon SH
 *       coefficients themselves are untouched, but the
 *       iblIntensity pins + IndirectLightManager +
 *       ReflectionsManager fingerprint change, and the noon
 *       brightness calibration must be re-checked on device
 *       after the wiring, never assumed.
 *   (b) The amblit term enters prim_lit.mat (+ masked
 *       sibling) as a postLightingColor ADDITIVE:
 *         postLightingColor += amblitFrag · (1-s) ·
 *           baseColor/π
 *       where amblitFrag = uAmblitGrey ×
 *       ambientLightingFactor(material.normal, uAmblitLightDir),
 *       computed in-shader from per-frame uniforms. The
 *       additive ACCUMULATES into postLightingColor — it must
 *       NEVER overwrite it: postLightingColor is write-once in
 *       the current projector code (plain `=` inside the
 *       uUseProjector block), and the amblit term must use
 *       `+=` into the same slot. At s = 1 the additive
 *       vanishes and the material is pure probe — exactly the
 *       viewer at defaults.
 *   (c) NOT emissive: emissive is the face's own emission and
 *       feeds the bloom-threshold path (session-258 uGlow) —
 *       amblit is dim irradiance, not emission, and must never
 *       trip bloom. NOT ambientOcclusion: it already carries
 *       the ORM occlusion and would scale the specular IBL
 *       too; the s² weight belongs on the global IndirectLight
 *       intensity. No emissive symbol and no ambientOcclusion
 *       symbol is declared anywhere in this section.
 *
 * Per-frame uniforms the shell binds once per frame from one
 * environment sample (see docs/AMBLIT-PARAMETERS.md) — exactly
 * THREE, the precomputed mix weight, NOT the raw probe scale
 * (session 262 corrected the design's uAmblitProbeScale naming;
 * there is no uAmblitProbeScale uniform anywhere — the shader
 * stays dumb, AmblitMaterialTest bothLitMaterialsDeclareThe-
 * AmblitUniforms asserts its absence):
 *   uAmblitGrey       — lp_amblit_grey_per_frame (the
 *                       non-classic grey scalar)
 *   uAmblitLightDir   — the sample's light direction
 *                       (lp_env_light_direction, E-1)
 *   uAmblitWeight     — amblitWeight from probeMixWeights
 *                       (1 at s = 0, 0 at s = 1; the shader
 *                       multiplies the additive by it)
 * The sky's resolved reflectionProbeAmbiance is an INPUT to
 * lp_amblit_resolve_bind / lp_dynamic_sh_ibl_intensity (read
 * per frame through lp_env_sky_probe_scale, wiring section),
 * never a uniform.
 * lp_amblit_resolve_bind resolves grey + both weights from one
 * sample so the shader additive and the IBL intensity can never
 * disagree about the mix.
 *
 * TYPES: every amblit value is double, not float — the trunk
 * resolver is Double and the AmblitTest pins are 1e-12, which
 * float cannot carry. All functions below are PURE (no session,
 * no state): the stub computes them for real, exactly like
 * lp_env_sun_ambient_raise, and they are NOT counted names —
 * the freeze stays 302 standalone / 312 standing order.
 * NULL array arguments are ignored silently (no crash, no
 * output); NULL is never a live value.
 *
 * Traps (do NOT copy): waterF.glsl :387/:526 cites are WRONG
 * (waterF.glsl is 347 lines at cf58687; the correct cites are
 * :213-217 / :293 / :299 / :301 — see the E-6 section above);
 * the TS reference generator still raises sunAmbient
 * (tools/env_ref.ts.txt:385) — that raise is the water-ambient
 * input only, never the amblit input; the classic RGB path is
 * kept for the record / mirror shells only — the trunk is
 * non-classic, and the Linux shell binds the grey scalar.
 *
 * Deliberately NOT declared:
 *   - No material / renderer implementation symbol in THIS
 *     section — no prim_lit.mat / masked-sibling symbol, no
 *     uniform-bind call, no EnvironmentRenderer bind symbol.
 *     The wiring chunk (Android session 262, mirror cycle 59)
 *     declares them in the "Amblit material wiring" section
 *     that follows this one (lp_materials_reamblit +
 *     lp_dynamic_sh_ibl_intensity + lp_env_indirect_light_-
 *     update + lp_env_reflections_update +
 *     lp_env_sky_probe_scale + the lp_amblit_fragment_term
 *     pure helper that pins the shader arithmetic).
 *   - No emissive symbol, no ambientOcclusion symbol (see
 *     (c) above).
 *   - No Sky-asset symbol — reflectionProbeAmbiance is a Sky
 *     asset value read by the base; the shell receives the
 *     resolved scale (lp_amblit_probe_scale_for_asset) and
 *     never parses the asset itself.
 *   - No cloud_shadow / sky_ambient_scale setter — both are
 *     environment inputs, read-only from the shell.
 *
 * STATUS (Dec 2, 2026): same as the login/animesh/E-1/macro
 * surfaces — the base does NOT yet export these symbols. These
 * declarations are the TARGET CONTRACT the base-side export
 * must satisfy.
 */

/* The amblit constants — Amblit.kt, pinned cf58687. */
#define LP_AMBLIT_EXPONENT 0.9
/* pow() exponent — atmosphericsFuncs.glsl:125. */
#define LP_AMBLIT_SCALE 0.57
/* `* 0.57` — atmosphericsFuncs.glsl:125. */
#define LP_AMBLIT_SKY_AMBIENT_SCALE 1.5
/* sky_ambient_scale — RenderSkyAmbientScale, default 1.5
   (llsettingsvo.cpp:806). */
#define LP_AMBLIT_SKY_SUNLIGHT_SCALE 1.5
/* Record only: sky_sunlight_scale (RenderSkySunlightScale,
   llsettingsvo.cpp:804) scales `sunlit`, not `amblit`. */
#define LP_AMBLIT_PROBE_AMBIANCE_AUTO_ADJUST 1.0
/* DEFAULT_AUTO_ADJUST_PROBE_AMBIANCE — llsettingssky.cpp:259-261.
   Also the probe-scale default: an absent
   reflection_probe_ambiance key resolves to 1.0. */
#define LP_AMBLIT_LUMINANCE_R 0.2126
#define LP_AMBLIT_LUMINANCE_G 0.7152
#define LP_AMBLIT_LUMINANCE_B 0.0722
/* Greyscale luminance weights — calcAtmosphericVarsLinear :156.
   They sum to exactly 1.0. */

/* The two weights of the viewer mix
 * diffuse = (1-s)·amblit + s²·probe. */
typedef struct LpProbeMixWeights {
    double amblit_weight; /* 1 - clamp(s, 0, 1): 1 at s = 0, 0 at s >= 1. */
    double probe_weight;  /* clamp(s, 0, 1) * s: s² at 0 <= s <= 1, the
                             raw scale above 1, 0 below 0. This is the
                             s² weight the IndirectLight intensity
                             carries (Filament expression (a)). */
} LpProbeMixWeights;

/* The per-frame amblit bind: the three values the lit materials
 * need, resolved from one environment sample. */
typedef struct LpAmblitBind {
    double grey;          /* amblitGreyPerFrame — the non-classic grey
                             scalar for uAmblitGrey. */
    double amblit_weight; /* Mix weight for uAmblitWeight (1 at s = 0,
                             0 at s = 1 — at the default scale the
                             additive vanishes and the material is
                             pure probe). */
    double probe_weight;  /* The same mix's probe weight, which the
                             IndirectLight intensity carries — one
                             resolver, so the shader additive and the
                             IBL intensity can never disagree. */
} LpAmblitBind;

/*
 * lp_amblit_srgb_to_linear — the sRGB EOTF (display → linear),
 * DynamicSH.srgbToLinear: c <= 0.04045 ? c / 12.92 :
 * ((c + 0.055) / 1.055)^2.4. Pure; the grey path decodes with
 * it. Declared because the decode is part of the grey formula's
 * contract, not an implementation detail.
 */
double lp_amblit_srgb_to_linear(double c);

/*
 * lp_amblit_tmp_ambient — tmpAmbient = amb_color + (1 -
 * amb_color) * cloud_shadow * 0.5, per channel
 * (atmosphericsFuncs.glsl:113). `ambient` is the RAW sky
 * ambient (the bound ambient_color uniform); `cloud_shadow`
 * is the sky's cloud_shadow (0..1). Pure; fills out[3].
 */
void lp_amblit_tmp_ambient(const double ambient[3],
                           double cloud_shadow, double out[3]);

/*
 * lp_amblit_raw — amblit = pow(tmpAmbient, 0.9) * 0.57, per
 * channel (atmosphericsFuncs.glsl:125) — still in display
 * space; the non-classic branch decodes it afterwards
 * (lp_amblit_grey_per_frame). Pure; fills out[3].
 */
void lp_amblit_raw(const double tmp_ambient[3], double out[3]);

/*
 * lp_amblit_ambient_lighting_factor — ambientLighting(norm,
 * light_dir) (atmosphericsFuncs.glsl:137-144): min(|dot|, 1) *
 * 0.5, squared, 1 - that — a scalar in [0.75, 1.0]: 1.0 when
 * the normal is perpendicular to the light direction, 0.75
 * when parallel or anti-parallel. Applied per fragment in the
 * material shader; kept here pure so the shells share it.
 * Pure; the inputs need not be unit length — only their dot
 * matters, clamped to [0, 1] in magnitude.
 */
double lp_amblit_ambient_lighting_factor(const double normal[3],
                                         const double light_dir[3]);

/*
 * lp_amblit_grey_per_frame — the non-classic per-frame
 * amblit: sRGB→linear decode of lp_amblit_raw, then greyscale
 * luminance, then × sky_ambient_scale
 * (calcAtmosphericVarsLinear :154-159 + :164). The normal
 * factor is NOT applied here — the material shader multiplies
 * it per fragment. Returns the single grey scalar the
 * uAmblitGrey uniform carries. Pure; `sky_ambient_scale` is
 * passed explicitly (LP_AMBLIT_SKY_AMBIENT_SCALE 1.5 is the
 * default, not a hidden constant inside the function).
 */
double lp_amblit_grey_per_frame(const double ambient[3],
                                double cloud_shadow,
                                double sky_ambient_scale);

/*
 * lp_amblit_classic_per_frame — the classic per-frame amblit:
 * the raw RGB value × sky_ambient_scale — no sRGB decode, no
 * greyscale (calcAtmosphericVarsLinear skips :154-159 in
 * classic mode; :164 still applies). The trunk is non-classic
 * only; kept for the record / mirror shells. Pure; fills
 * out[3].
 */
void lp_amblit_classic_per_frame(const double ambient[3],
                                 double cloud_shadow,
                                 double sky_ambient_scale,
                                 double out[3]);

/*
 * lp_amblit_probe_mix_weights — the mix weights for probe
 * scale `probe_scale` (tapIrradianceMap :569/:571: col = probe
 * * s; col = mix(amblit, col, min(s, 1.0))). The mix weight is
 * clamped to [0, 1]; the pre-scale is the raw value, so s > 1
 * keeps scaling the probe up (probe_weight = wMix * s) while
 * the amblit weight is already 0, and s < 0 clamps to pure
 * amblit. Pure.
 */
LpProbeMixWeights lp_amblit_probe_mix_weights(double probe_scale);

/*
 * lp_amblit_mix — the viewer mix itself, per channel:
 * (1-s)·amblit + s²·probe (tapIrradianceMap :569/:571, with
 * the lp_amblit_probe_mix_weights rule). Pure; fills out[3].
 */
void lp_amblit_mix(const double amblit[3], const double probe[3],
                   double probe_scale, double out[3]);

/*
 * lp_amblit_probe_scale_for_asset — the probe scale for a sky
 * asset: has_asset_value 0 (absent reflection_probe_ambiance
 * key — legacy / auto-adjust sky) → 1.0
 * (LP_AMBLIT_PROBE_AMBIANCE_AUTO_ADJUST); 1 → the asset value
 * (loadValuesFromLLSD :2197-2213). Pure. C has no nullable
 * double, so the key's presence rides as the flag — the caller
 * must pass 0 when the key is absent, never invent a value.
 */
double lp_amblit_probe_scale_for_asset(int has_asset_value,
                                      double asset_value);

/*
 * lp_amblit_resolve_bind — the per-frame amblit bind (the
 * wiring chunk's resolver): the three values the lit materials
 * need, resolved from one environment sample. `ambient` is the
 * sample's raw ambient (EnvSample.ambientColor — raw sky
 * ambient by day, moon ambient by night); `cloud_shadow` the
 * sky's cloud_shadow; `probe_scale` the sky's resolved
 * reflectionProbeAmbiance. grey is lp_amblit_grey_per_frame
 * at the default LP_AMBLIT_SKY_AMBIENT_SCALE; the weights are
 * lp_amblit_probe_mix_weights. Pure.
 */
LpAmblitBind lp_amblit_resolve_bind(const double ambient[3],
                                    double cloud_shadow,
                                    double probe_scale);

/* ---- Amblit material wiring (E-6 remainder, session 262) -------- */
/*
 * Contract for the base's amblit material-wiring surface, landed
 * in Kaleaon/Linkpoint-Android main f2016b31 (session 262, local
 * 4e0e4e8, tree 8af76829; capture note amblit-wiring-s262.md).
 * Source of truth (read-only, do not modify the Android trunk):
 *   core/.../env/Amblit.kt — AmblitBind / resolveBind (the
 *     resolver, mirror cycle 57) + AmblitTest 16/16 (13 resolver
 *     + 3 resolveBind)
 *   core/.../env/DynamicSH.kt — iblIntensity(ambient, probeScale
 *     = 1.0) + fingerprint + IBL_INTENSITY_* + SH/INTENSITY
 *     FINGERPRINT_QUANTUM + DynamicSHTest 15/15
 *   core/.../env/Environment.kt — Sky.reflectionProbeAmbiance
 *     (DEFAULT_SKY 1.0; normalizeSky reads both
 *     reflection_probe_ambiance and reflectionProbeAmbiance,
 *     absent/garbage key → 1.0 auto-adjust at parse, present
 *     value passes through incl. 0.0; blendSky lerps it) +
 *     EnvTest 12/12
 *   app/.../world/Materials.kt:438 — Materials.reamblit(grey,
 *     lightDir, weight) + AmblitMaterialTest 5/5
 *   app/.../world/WorldRenderer.kt:828 — syncEnvironment calls
 *     reamblit right after materials.relight(lighting), ~1/s
 *   app/.../world/IndirectLightManager.kt:66 — update gains
 *     probeScale (default 1.0)
 *   app/.../world/ReflectionsManager.kt:72 — update fingerprints
 *     with the probe-scale-aware intensity from
 *     sample.sky.reflectionProbeAmbiance
 *   materials/prim_lit.mat + prim_lit_mask.mat — the three
 *     uniforms + the accumulation block after the projector
 *     block (design §6, E-6 remainder; session 262)
 *
 * THE WIRING, in one paragraph: the per-frame bind is resolved
 * ONCE from one environment sample (lp_amblit_resolve_bind:
 * grey + amblitWeight + probeWeight) and the two halves of the
 * viewer mix travel together — the amblit half as the
 * postLightingColor additive in the two lit materials (pushed
 * by lp_materials_reamblit from syncEnvironment right after
 * relight, ~1/s cadence), the probe half as the IndirectLight
 * intensity (lp_dynamic_sh_ibl_intensity, the Lumiya
 * luminance×4 base × the s² probe weight, pushed by
 * lp_env_indirect_light_update). The reflections cubemap +
 * skybox rebuild on the same sync because
 * lp_env_reflections_update fingerprints with the SAME
 * probe-scale-aware intensity. One resolver, so the shader
 * additive and the IBL intensity can never disagree about the
 * mix.
 *
 * SKY PROBE SCALE — Sky.reflectionProbeAmbiance is the RESOLVED
 * scale (LLSettingsSky reflection_probe_ambiance; absent/garbage
 * key → 1.0 auto-adjust at parse, present value passes through
 * including 0.0, lerps in blendSky, 1.0 in DEFAULT_SKY + the
 * legacy WindLight presets). The shell never parses the asset:
 * it reads the current sample's resolved scale through
 * lp_env_sky_probe_scale (session verb) and feeds it to
 * lp_amblit_resolve_bind / lp_dynamic_sh_ibl_intensity.
 * lp_amblit_probe_scale_for_asset (cycle 57) stays the
 * asset-presence rule for offline/asset work.
 *
 * IBL INTENSITY — DynamicSH.iblIntensity(ambient, probeScale):
 * the Lumiya rule (luminance(ambient) × 4, Rec.709 weights
 * 0.2126/0.7152/0.0722, base clamped to [0.05, 4.0]) times the
 * probe weight (probeMixWeights — s² in [0, 1], the raw scale
 * above 1, 0 below 0), final result clamped to [0, 4.0]. At
 * s = 1 this is exactly the old Lumiya rule; at s = 0 the
 * intensity is 0.0 — the old 0.05 floor is GONE from the
 * RESULT (it survives only inside the base clamp: a 0.05
 * floor on the final value would leak probe light at s = 0).
 * Upper clamp stays 4.0. NOTE the −0.0 trap: probeMixWeights
 * at s < 0 yields probeWeight −0.0 (0.0 × a negative scale);
 * the intensity is then −0.0, which compares equal to 0.0
 * under == but is NOT identical under Kotlin data-class ==
 * / Double.equals — the harness compares field-wise with an
 * epsilon, never with == on the struct. C's == treats −0.0
 * as equal to 0.0; the trap is recorded here so no mirror
 * shell re-introduces a data-class comparison on the bind.
 *
 * INDIRECT LIGHT + REFLECTIONS — IndirectLightManager.update
 * gains probeScale (default 1.0): the intensity is
 * iblIntensity(ambient, probeScale) and the fingerprint is
 * DynamicSH.fingerprint(sh, intensity) — a probe-scale move
 * rebuilds the IndirectLight. ReflectionsManager.update
 * fingerprints with the probe-scale-aware intensity from
 * sample.sky.reflectionProbeAmbiance — a probe-scale move
 * rebuilds the IndirectLight AND the cubemap skybox on the
 * same sync. The fingerprint quanta (SH 0.002, intensity
 * 0.01, absolute — NOT Lumiya's relative step, which
 * collapsed to a constant 100 and could never move the
 * fingerprint) are pinned as constants below.
 *
 * REAMBLIT — Materials.reamblit(grey, lightDir, weight) pushes
 * uAmblitGrey / uAmblitLightDir / uAmblitWeight onto EVERY
 * cached lit + lit-masked instance, called from
 * WorldRenderer.syncEnvironment right after
 * materials.relight(lighting) (~1/s cadence; new instances
 * start with the material defaults — weight 0, no additive —
 * until the next sync). Unconditional on the dynamic-sky IBL
 * flag: amblit is the analytic ambient the viewer always
 * applies (softenLightF); at the default scale the weight is 0
 * and the additive vanishes. The C ABI verb is
 * lp_materials_reamblit (session verb, fails honestly until
 * the export lands). The uniforms are FLOAT in the material
 * (the bind is resolved in double, then narrowed — the trunk
 * passes .toFloat()); the C verb takes doubles and the base
 * narrows them, exactly like the trunk.
 *
 * THE MATERIALS — prim_lit.mat + prim_lit_mask.mat carry three
 * parameters (uAmblitGrey float, uAmblitLightDir float3,
 * uAmblitWeight float — the PRECOMPUTED 1−s, NOT the raw
 * scale) and the accumulation block AFTER the projector block:
 *   amblitFrag = grey × ambientLightingFactor(normal, lightDir)
 *   term = amblitFrag × weight × baseColor/π
 *   material.postLightingColor += vec4(term, 0.0)
 * The term ACCUMULATES (+=) — it must NEVER overwrite the
 * projector term (postLightingColor is write-once in the
 * projector code, plain `=` inside the uUseProjector block;
 * exactly one plain assignment exists in each material).
 * NOT emissive (never trips bloom), NOT ambientOcclusion
 * (already carries the ORM occlusion). Unlit materials
 * (prim.mat, prim_blend.mat) carry no amblit term — their
 * ambient is the hand-rolled uAmbientColor. The masked
 * sibling's fog-hook ordering vs postLightingColor is
 * UNPINNED (the s246 open flag; the amblit term rides the
 * same slot as the projector term, so no new question).
 * The Linux shell has no .mat files to edit in this repo —
 * the Filament materials live in the base/app tree — so the
 * material expression is pinned here as the
 * lp_amblit_fragment_term PURE helper (the shader arithmetic,
 * computed for real by the stub) and the harness proves the
 * accumulation rule on it: projector + term, never term
 * alone, and at weight 0 the term is exactly 0 and the
 * projector survives bit-for-bit.
 *
 * TYPES: the bind/resolver stays double (cycle 57, 1e-12
 * pins); the IBL intensity + fingerprint + fragment term
 * follow the trunk's types — intensity is FLOAT (the trunk's
 * Float, DynamicSHTest pins at 1e-3), the fingerprint is
 * int64 (the trunk's Long), the fragment term is double
 * (it composes the double bind). NULL array arguments are
 * ignored silently (no crash, no output); NULL is never a
 * live value.
 *
 * Deliberately NOT declared:
 *   - No Filament implementation symbol — no Engine/Scene/
 *     IndirectLight/Texture handle, no material-instance
 *     handle, no cubemap/skybox builder. The shell's Filament
 *     consumption (one IndirectLight rebuild on fingerprint
 *     move, one cubemap skybox rebuild on the same sync, the
 *     three uniforms per lit instance) is specified in
 *     docs/AMBLIT-PARAMETERS.md, not declared here.
 *   - No emissive symbol, no ambientOcclusion symbol (see
 *     above — grep the section if you doubt it).
 *   - No Sky-asset parsing symbol — the shell reads the
 *     resolved scale, never the asset (see above).
 *   - No syncEnvironment symbol — the ~1/s cadence + the
 *     relight-then-reamblit order are a shell render-loop
 *     contract (docs/AMBLIT-PARAMETERS.md §4), not a base
 *     call; the base exposes the verbs, the shell sequences
 *     them.
 *   - No uAmblitProbeScale uniform — the mix weight is
 *     precomputed on the CPU (resolveBind); the shader stays
 *     dumb. The name appears in this comment ONLY as the
 *     correction record.
 *
 * COUNTED NAMES (this section): +4 session verbs —
 * lp_env_sky_probe_scale, lp_materials_reamblit,
 * lp_env_indirect_light_update, lp_env_reflections_update.
 * PROPOSED-ONLY — the freeze moves 302 -> 306 standalone /
 * 312 -> 316 standing order. The three pure helpers
 * (lp_dynamic_sh_ibl_intensity, lp_dynamic_sh_fingerprint,
 * lp_amblit_fragment_term) are computed for real by the stub
 * and are NOT counted names, exactly as the cycle-57 pure
 * helpers.
 *
 * STATUS (Dec 2, 2026): same as the login/animesh/E-1/macro
 * surfaces — the base does NOT yet export these symbols. These
 * declarations are the TARGET CONTRACT the base-side export
 * must satisfy.
 */

/* The IBL intensity constants — DynamicSH.kt, pinned session 262. */
#define LP_DYNAMIC_SH_IBL_INTENSITY_FACTOR 4.0f
/* Lumiya luminance×4 base factor. */
#define LP_DYNAMIC_SH_IBL_INTENSITY_MIN 0.05f
/* Base-clamp floor — inside the base ONLY; the final result can
   still be 0.0 at s = 0 (the old floor on the RESULT is gone). */
#define LP_DYNAMIC_SH_IBL_INTENSITY_MAX 4.0f
/* Upper clamp on the final intensity, unchanged. */
#define LP_DYNAMIC_SH_FINGERPRINT_QUANTUM 0.002f
/* SH-coefficient change quantum (DynamicSH.fingerprint). */
#define LP_DYNAMIC_SH_INTENSITY_FINGERPRINT_QUANTUM 0.01f
/* Intensity change quantum — ABSOLUTE, not Lumiya's relative
   step (which collapsed to a constant 100 and could never move
   the fingerprint). */
#define LP_DYNAMIC_SH_COEFFS 27
/* SH coefficients: 9 basis functions x 3 channels (RGB), order
   L00 L1-1 L10 L11 L2-2 L2-1 L20 L21 L22 — the layout
   IndirectLight.Builder.irradiance(3, sh) expects. */

/* The three per-frame amblit uniform names — prim_lit.mat +
 * prim_lit_mask.mat, session 262. There is NO fourth uniform:
 * the probe scale is precomputed into uAmblitWeight on the CPU. */
#define LP_AMBLIT_UNIFORM_GREY "uAmblitGrey"
#define LP_AMBLIT_UNIFORM_LIGHT_DIR "uAmblitLightDir"
#define LP_AMBLIT_UNIFORM_WEIGHT "uAmblitWeight"

/*
 * lp_dynamic_sh_ibl_intensity — DynamicSH.iblIntensity(ambient,
 * probeScale = 1.0): the Lumiya luminance×4 base
 * (luminance = 0.2126·R + 0.7152·G + 0.0722·B, base clamped to
 * [0.05, 4.0]) times the probe weight (lp_amblit_probe_mix_-
 * weights — s² in [0, 1], the raw scale above 1, 0 below 0),
 * final result clamped to [0, 4.0]. `ambient` is the preset's
 * display-space RGB as FLOAT (the same values the
 * EnvironmentRenderer puts into Lighting.ambient); `probe_scale`
 * is the sky's resolved reflectionProbeAmbiance (1.0 by
 * default). Pure; computed for real by the stub. At s = 1 this
 * is exactly the old Lumiya rule; at s = 0 the result is 0.0
 * (or −0.0 for s < 0 — see the trap note above — which
 * compares equal to 0.0 under ==).
 */
float lp_dynamic_sh_ibl_intensity(const float ambient[3],
                                  double probe_scale);

/*
 * lp_dynamic_sh_fingerprint — DynamicSH.fingerprint(sh,
 * intensity): change detection for the IndirectLight /
 * reflections rebuilds. Quantized so a rebuild happens only
 * when something visible moved — SH coefficients at 0.002,
 * intensity at 0.01 (absolute). The quantize rule is Kotlin
 * Math.round(float) — floor(x + 0.5) — applied per value, then
 * fp = fp * 31 + q accumulated from 17 over all 27 SH
 * coefficients + the intensity. Pure; computed for real by
 * the stub. The caller passes the PROBE-SCALE-AWARE intensity
 * (lp_dynamic_sh_ibl_intensity with the sample sky's
 * reflectionProbeAmbiance) — a probe-scale move MUST move the
 * fingerprint, so the IndirectLight and the cubemap skybox
 * rebuild on the same sync.
 */
int64_t lp_dynamic_sh_fingerprint(const float sh[27],
                                  float intensity);

/*
 * lp_amblit_fragment_term — the shader arithmetic of the
 * amblit accumulation block (prim_lit.mat / prim_lit_mask.mat,
 * session 262), as a pure helper so the harness can pin it:
 *   term = grey × ambientLightingFactor(normal, lightDir)
 *          × weight × baseColor/π
 * `base_color` is the material baseColor.rgb (linear); `grey`
 * is the bind grey (uAmblitGrey); `normal` the (already
 * normal-mapped) material.normal; `light_dir` the sample's
 * light direction (uAmblitLightDir); `weight` the precomputed
 * mix weight (uAmblitWeight = 1−s). Pure; fills out[3];
 * computed for real by the stub. The SHADER adds this term
 * into postLightingColor (+=) after the projector block's
 * plain `=` — it never overwrites the projector term, and at
 * weight 0 the term is exactly 0.0. This helper computes the
 * term only; the accumulation is the shader's job, pinned by
 * the harness composition check.
 */
void lp_amblit_fragment_term(const double base_color[3],
                             double grey,
                             const double normal[3],
                             const double light_dir[3],
                             double weight,
                             double out[3]);

/*
 * lp_env_sky_probe_scale — the current environment sample's
 * resolved Sky.reflectionProbeAmbiance (the trunk's
 * sample.sky.reflectionProbeAmbiance). Returns 0 on success
 * and fills `out`; non-zero with "base_not_linked" until the
 * export lands. The shell reads this once per frame alongside
 * lp_env_ambient_state / lp_env_light_state and feeds it to
 * lp_amblit_resolve_bind / lp_dynamic_sh_ibl_intensity — one
 * sample, one scale, so the additive and the intensity can
 * never disagree. The value is the RESOLVED scale (absent key
 * → 1.0); the shell never parses the Sky asset itself.
 */
int lp_env_sky_probe_scale(double* out);

/*
 * lp_materials_reamblit — Materials.reamblit(grey, lightDir,
 * weight): push uAmblitGrey / uAmblitLightDir / uAmblitWeight
 * onto EVERY cached lit + lit-masked material instance. Called
 * from the shell's syncEnvironment equivalent right after the
 * relight step, on the ~1/s environment cadence; new instances
 * start with the material defaults (weight 0, no additive)
 * until the next sync. Unconditional on the dynamic-sky IBL
 * flag. Returns 0 on success, non-zero with
 * "base_not_linked" until the export lands. The arguments are
 * doubles (the bind is resolved in double); the base narrows
 * them to float for the material uniforms, exactly like the
 * trunk's .toFloat().
 */
int lp_materials_reamblit(double grey,
                          const double light_dir[3],
                          double weight);

/*
 * lp_env_indirect_light_update — IndirectLightManager.update
 * (engine, scene, sh, ambient, reflections, probeScale): rebuild
 * the scene's IndirectLight from the sample's SH only when the
 * fingerprint moved; the intensity is
 * lp_dynamic_sh_ibl_intensity(ambient, probe_scale) and the
 * fingerprint is lp_dynamic_sh_fingerprint(sh, intensity) — a
 * probe-scale move rebuilds the IndirectLight. `sh` is the
 * 27-coefficient pre-scaled irradiance SH (FloatArray(27) in
 * IndirectLight.Builder.irradiance(3, sh) order); `ambient`
 * is Lighting.ambient (display-space RGB, float);
 * `probe_scale` the sample sky's resolved
 * reflectionProbeAmbiance (1.0 by default). Returns 0 on
 * success, non-zero with "base_not_linked" until the export
 * lands; `rebuilt` (when non-NULL) is 1 when the IndirectLight
 * was rebuilt on this call, 0 when the fingerprint was
 * unchanged and nothing was rebuilt.
 */
int lp_env_indirect_light_update(const float sh[27],
                                 const float ambient[3],
                                 double probe_scale,
                                 int* rebuilt);

/*
 * lp_env_reflections_update — ReflectionsManager.update(engine,
 * scene, sample, ambient): regenerate the reflections cubemap +
 * skybox from the same sample, fingerprint-gated. The
 * fingerprint is lp_dynamic_sh_fingerprint(sh,
 * lp_dynamic_sh_ibl_intensity(ambient, probe_scale)) — the
 * PROBE-SCALE-AWARE intensity from the sample sky's
 * reflectionProbeAmbiance — so a probe-scale move rebuilds the
 * cubemap skybox on the same sync as the IndirectLight. `sh`
 * is the sample's 27-coefficient SH; `ambient` is
 * Lighting.ambient; `probe_scale` the sample sky's resolved
 * reflectionProbeAmbiance. Returns 0 on success, non-zero
 * with "base_not_linked" until the export lands; `rebuilt`
 * (when non-NULL) is 1 when the cubemap + skybox were rebuilt
 * on this call, 0 when the fingerprint was unchanged.
 */
int lp_env_reflections_update(const float sh[27],
                              const float ambient[3],
                              double probe_scale,
                              int* rebuilt);

/* ---- Live material editor (Phase 4, design §6) ---------------------- */
/*
 * Contract for the base's live material editor state model, landed
 * in Kaleaon/Linkpoint-Android main 80e6d7ed (sessions 263/264,
 * local 4fe3e38, tree fcead4e9; capture note
 * material-editor-s263.md). Source of truth (read-only, do not
 * modify the Android trunk):
 *   core/.../scene/MaterialEditor.kt (263 lines) —
 *     MaterialFaceState, BLANK_MATERIAL_ASSET_ID,
 *     resolveEditorState, EditorField dirty set mirroring the
 *     D_* bits, applyEdit, buildOverrideDocument with the dirty
 *     gate, transparency<->alpha helpers
 *   core/.../ViewerSession.kt:974 — commitFaceMaterialEdit
 *     (+32; queue the face's merged override document + flush
 *     immediately, mOverrideInProgress in-flight guard)
 *   core/.../scene/GltfMaterial.kt:56 — GltfMaterial (sDefault
 *     values: base colour (1,1,1,1), metallic/roughness 1.0,
 *     emissive (0,0,0), alpha cutoff 0.5, OPAQUE, single-sided)
 *     + MaterialOverride (per-face override, nullable fields)
 *     + ResolvedPbr.resolve (override -> base asset -> sDefault,
 *     factors clamped to [0,1]) + TextureSlot order
 *     (BASE_COLOR, NORMAL, METALLIC_ROUGHNESS, EMISSIVE)
 *   core/.../scene/MaterialWriter.kt — MaterialWriter
 *     (queueModify / queueApply / flush; MAX_MATERIAL_UPDATES
 *     = 255; queue cleared on flush either way, no retry)
 *   core/src/test/.../MaterialEditorTest.kt — 18/18 (the
 *     harness below reproduces its vectors)
 *   Spec-capture (browser-task:210ee9da, pinned cf58687):
 *     the editor is the separate single-instance
 *     "live_material_editor" floater (LLMaterialEditor), NOT a
 *     Build-floater tab; edits send on EVERY control commit
 *     (applyToSelection -> queueModify -> flushUpdates :3380),
 *     no Apply/OK; the payload IS a full merged override doc
 *     per face (asJSON), dirty-flag merged — NOT the compact
 *     getOverrideLLSD encoding; no-material/blank -> defaults
 *     shown + controls disabled; writes fan out to every
 *     selected face; the Object tab is MultipleObjectUpdate
 *     UDP (a later chunk).
 *
 * The editor has NO selection of its own and NO UI here: it
 * takes objectId + side as input. Selection/picking is a
 * separate prerequisite chunk — nothing below invents one.
 * Transforms are never edited (getGLTFMaterial :3411
 * excludes them); they are carried through the merged
 * document untouched.
 *
 * FREEZE DELTA (recorded, NOT decided here — the freeze is
 * the C-ABI claim's job): +1 counted name
 * (lp_commit_face_material_edit) -> freeze 306 -> 307
 * standalone / 316 -> 317 standing order. The pure helpers
 * below carry NO freeze count per this header's convention.
 * All names are PROPOSED-ONLY until the C-ABI claim freezes
 * them.
 *
 * Deliberately NOT declared:
 *   - No selection / picking symbol. The editor consumes
 *     objectId + side; the selection model does not exist
 *     yet on any platform, and inventing one here would
 *     invent base behaviour.
 *   - No floater / UI symbol. LLMaterialEditor is a shell
 *     window (Qt 6 on Linux); the base holds no widget.
 *   - No queue / flush decomposition symbols.
 *     queueFaceMaterialModify / queueFaceMaterialApply /
 *     flushMaterialUpdates are base-internal steps of the
 *     atomic commit verb below; the shell never sees the
 *     queue, its depth, or the 255-update trigger. The
 *     commit IS queue + flush-immediately, in one call.
 *   - No ModifyMaterialParams cap symbol, no asset-fetch
 *     symbol (the base fetches the base asset itself; the
 *     shell passes what it has, NULL base = not arrived yet),
 *     no material-instance / renderer symbol (the editor
 *     model is pure state; Filament application is the
 *     shell's render loop), no Object-tab
 *     MultipleObjectUpdate symbol (later chunk).
 *   - No presence-aware serializer symbol. Recorded
 *     deviation (design §6): the trunk emits the FULL
 *     merged display document, so an edit freezes the
 *     displayed base values for untouched fields into the
 *     override; whether the viewer's asJSON omits
 *     non-overridden fields was NOT pinned by the
 *     spec-capture, so a presence-aware serializer is a
 *     queued follow-up, not guessed here.
 *   - No server-echo confirmation symbol. The server
 *     echoes the change back through the inbound 0x4175 /
 *     0x80 paths; the echo is NOT consumed as confirmation
 *     by the commit verb (the trunk returns the flush
 *     result, not the echo).
 *
 * STATUS: same as the login/animesh/E-1 surfaces — the base
 * does NOT yet export these symbols, and has NO
 * material-editor half at all. These declarations are the
 * TARGET CONTRACT the base-side export must satisfy.
 */

/* The blank-material sentinel asset id (viewer
 * BLANK_MATERIAL_ASSET_ID, indra_constants.cpp:92). */
#define LP_BLANK_MATERIAL_ASSET_ID "968cbad0-4dad-d64e-71b5-72bf13ad051a"

/* The null UUID — a face whose render-material id is the null
 * UUID has no material, exactly like a NULL id. */
#define LP_MATERIAL_NIL_UUID "00000000-0000-0000-0000-000000000000"

/* Maximum outstanding material updates per POST
 * (LLGLTFMaterialList::MAX_TASK_UPDATES = 255). The shell
 * never observes the queue — the commit verb flushes
 * immediately — so this is a documented constant, not a
 * shell threshold. */
#define LP_MATERIAL_MAX_UPDATES 255

/* Number of editable fields (LpMaterialEditorField values
 * 0..10). The dirty mask is a uint32_t bit per field. */
#define LP_MATERIAL_EDITOR_FIELD_COUNT 11

/* Which material state a face is in, from the editor's point
 * of view (viewer Q4). */
typedef enum LpMaterialFaceState {
    LP_MATERIAL_FACE_NO_MATERIAL = 0, /* no material at all */
    LP_MATERIAL_FACE_BLANK = 1,       /* blank sentinel id */
    LP_MATERIAL_FACE_BASE_ONLY = 2,   /* base asset, no override */
    LP_MATERIAL_FACE_OVERRIDE = 3     /* base asset + override */
} LpMaterialFaceState;

/* Alpha mode — mirrors GltfMaterial.AlphaMode exactly
 * (OPAQUE / BLEND / MASK). */
typedef enum LpMaterialAlphaMode {
    LP_MATERIAL_ALPHA_OPAQUE = 0,
    LP_MATERIAL_ALPHA_BLEND = 1,
    LP_MATERIAL_ALPHA_MASK = 2
} LpMaterialAlphaMode;

/* Texture slots, in LLGLTFMaterial::TextureInfo order
 * (occlusion shares the metallic-roughness slot). */
typedef enum LpMaterialTextureSlot {
    LP_MATERIAL_TEX_BASE_COLOR = 0,
    LP_MATERIAL_TEX_NORMAL = 1,
    LP_MATERIAL_TEX_METALLIC_ROUGHNESS = 2,
    LP_MATERIAL_TEX_EMISSIVE = 3
} LpMaterialTextureSlot;

/* One editable field of the live material editor — mirrors
 * the viewer's D_* dirty bits
 * (llmaterialeditor.cpp, LLRenderMaterialOverrideFunctor::
 * apply). Transparency shares the BASE_COLOR bit: it is
 * baseColorFactor[3], not a separate field (the viewer has
 * no D_TRANSPARENCY bit). */
typedef enum LpMaterialEditorField {
    LP_MATERIAL_FIELD_BASE_COLOR = 0,
    LP_MATERIAL_FIELD_BASE_COLOR_TEXTURE = 1,
    LP_MATERIAL_FIELD_METALLIC_FACTOR = 2,
    LP_MATERIAL_FIELD_ROUGHNESS_FACTOR = 3,
    LP_MATERIAL_FIELD_METALLIC_ROUGHNESS_TEXTURE = 4,
    LP_MATERIAL_FIELD_EMISSIVE_COLOR = 5,
    LP_MATERIAL_FIELD_EMISSIVE_TEXTURE = 6,
    LP_MATERIAL_FIELD_NORMAL_TEXTURE = 7,
    LP_MATERIAL_FIELD_DOUBLE_SIDED = 8,
    LP_MATERIAL_FIELD_ALPHA_MODE = 9,
    LP_MATERIAL_FIELD_ALPHA_CUTOFF = 10
} LpMaterialEditorField;

/* UV transform for one texture slot (KHR_texture_transform;
 * identity when absent). */
typedef struct LpTextureTransform {
    float offset_u;
    float offset_v;
    float scale_u;
    float scale_v;
    float rotation;
} LpTextureTransform;

/* A parsed PBR material asset (LLGLTFMaterial) — mirrors
 * GltfMaterial exactly, including the sDefault values
 * (base colour (1,1,1,1), metallic/roughness 1.0, emissive
 * (0,0,0), alpha cutoff 0.5, OPAQUE, single-sided).
 * `textures` is indexed by LpMaterialTextureSlot; an empty
 * string in a slot means the slot has no texture (the
 * official viewer leaves it the null UUID). `transforms`
 * likewise, with has_transform marking a non-identity
 * transform carried through the merge. */
typedef struct LpGltfMaterial {
    float base_color[4];
    float metallic_factor;
    float roughness_factor;
    float emissive[3];
    LpMaterialAlphaMode alpha_mode;
    float alpha_cutoff;
    int double_sided;
    char textures[4][37];
    int has_texture[4];
    LpTextureTransform transforms[4];
    int has_transform[4];
} LpGltfMaterial;

/* One per-face override (an element of the 0x4175 `od`
 * array) — mirrors MaterialOverride. Every field is
 * nullable via its has_* flag: a field without has_* set
 * is untouched by the override. Texture entries are
 * indexed by LpMaterialTextureSlot; has_texture[i] = 0
 * means that slot is untouched (an override never clears
 * a texture slot — clearing is an edit, see below). */
typedef struct LpMaterialOverride {
    float base_color[4];
    int has_base_color;
    float emissive[3];
    int has_emissive;
    float metallic_factor;
    int has_metallic_factor;
    float roughness_factor;
    int has_roughness_factor;
    LpMaterialAlphaMode alpha_mode;
    int has_alpha_mode;
    float alpha_cutoff;
    int has_alpha_cutoff;
    int double_sided;
    int has_double_sided;
    char textures[4][37];
    int has_texture[4];
    LpTextureTransform transforms[4];
    int has_transform[4];
} LpMaterialOverride;

/* The editor's state for one face — mirrors
 * MaterialEditorState. `material` is the merged render
 * material (override ?: base, sDefault values when the
 * face has no material); `dirty_mask` is empty until the
 * user edits a field; `transparency` is the spinner value
 * 0..100 derived from baseColorFactor[3]. `editable` is
 * the viewer's setEnableEditing rule (BASE_ONLY or
 * OVERRIDE only); `has_unsaved_changes` is the viewer's
 * mUnsavedChanges gate (dirty_mask != 0). */
typedef struct LpMaterialEditorState {
    LpMaterialFaceState face_state;
    LpGltfMaterial material;
    char base_material_id[37];
    int has_override;
    uint32_t dirty_mask;
    int editable;
    int has_unsaved_changes;
    float transparency;
} LpMaterialEditorState;

/* One user edit to the live material editor — mirrors
 * MaterialEdit (one field plus its new value). Only the
 * member named for `field` is read:
 *   BASE_COLOR / EMISSIVE_COLOR — rgb[0..2] (alpha untouched)
 *   BASE_COLOR (transparency) — percent 0..100 with
 *     use_percent == 1, sets baseColorFactor[3] and the
 *     BASE_COLOR dirty bit (there is no separate field);
 *     use_percent == 0 means the RGB form, percent ignored
 *   *_TEXTURE — texture_id; has_texture_id == 0 clears the
 *     slot (NULL in the trunk)
 *   METALLIC_FACTOR / ROUGHNESS_FACTOR / ALPHA_CUTOFF — factor
 *   DOUBLE_SIDED — boolean_value
 *   ALPHA_MODE — alpha_mode
 * Factors, alpha and transparency are clamped to their
 * ranges by the apply helper. */
typedef struct LpMaterialEdit {
    LpMaterialEditorField field;
    float rgb[3];
    float percent;
    int use_percent;
    char texture_id[37];
    int has_texture_id;
    float factor;
    int boolean_value;
    LpMaterialAlphaMode alpha_mode;
} LpMaterialEdit;

/* lp_gltf_material_defaults — the PURE sDefault material
 * (GltfMaterial()): base colour (1,1,1,1), metallic /
 * roughness 1.0, emissive (0,0,0), alpha cutoff 0.5,
 * OPAQUE, single-sided, no textures, identity transforms.
 * No-op on a NULL out pointer. */
void lp_gltf_material_defaults(LpGltfMaterial* out);

/* lp_material_alpha_from_transparency — the PURE viewer
 * transparency rule (llmaterialeditor.cpp): alpha =
 * 1 - transparency/100, percent clamped to [0,100],
 * result clamped to [0,1]. */
float lp_material_alpha_from_transparency(float percent);

/* lp_material_transparency_from_alpha — the PURE inverse:
 * the spinner value for an alpha channel, alpha clamped
 * to [0,1], result in [0,100]. */
float lp_material_transparency_from_alpha(float alpha);

/* lp_material_editor_resolve — the PURE resolveEditorState
 * (viewer setFromSelection, llmaterialeditor.cpp:3477):
 * the merged render material for one face, or the blank
 * defaults with editing disabled when the face has no
 * material or the blank sentinel. `base` is the fetched
 * base asset (NULL when it has not arrived yet — the
 * editor shows defaults until the fetch lands, then the
 * shell re-resolves); `override` is the face's per-face
 * override from the 0x4175 path (NULL = none);
 * `material_id` is the face's render-material id from
 * the 0x80 block (NULL, "" or the nil UUID = no material).
 * Merge order per field: override -> base asset ->
 * sDefault; factors clamped to [0,1]; transforms are
 * carried through untouched. Returns 0 on success, 1
 * when `out` is NULL. */
int lp_material_editor_resolve(const LpGltfMaterial* base,
                               const LpMaterialOverride* override,
                               const char* material_id,
                               LpMaterialEditorState* out);

/* lp_material_editor_apply_edit — the PURE applyEdit (the
 * viewer's per-control commit, before the live apply):
 * the field changes in the display material and its dirty
 * bit is set. Returns the state unchanged when it is not
 * editable — the controls are disabled, so no edit can
 * land. Factors, alpha and transparency are clamped to
 * their ranges; a texture edit with has_texture_id == 0
 * clears the slot. Transforms are never touched. Returns
 * 0 on success, 1 when `state`, `edit` or `out` is NULL.
 * `out` may alias `state`. */
int lp_material_editor_apply_edit(const LpMaterialEditorState* state,
                                  const LpMaterialEdit* edit,
                                  LpMaterialEditorState* out);

/* lp_material_editor_build_override_document — the PURE
 * buildOverrideDocument (the viewer's merged override,
 * LLRenderMaterialOverrideFunctor::apply + asJSON): the
 * full merged display material, with the user's
 * dirty-flagged edits applied and the untouched fields at
 * their previous override/base values, transforms carried
 * through from the resolved material. Returns 1 and fills
 * `out` when a document is to be sent, 0 when nothing
 * changed (not editable, or dirty_mask == 0 — the
 * viewer's mUnsavedChanges != 0 gate, so a clean state
 * never sends), -1 when `state` or `out` is NULL. */
int lp_material_editor_build_override_document(
    const LpMaterialEditorState* state,
    LpGltfMaterial* out);

/* lp_material_editor_dirty_has — the PURE dirty-bit test:
 * 1 when `field`'s bit is set in `dirty_mask`, else 0.
 * Out-of-range fields return 0. */
int lp_material_editor_dirty_has(uint32_t dirty_mask,
                                 LpMaterialEditorField field);

/* lp_commit_face_material_edit — COUNTED session verb
 * (+1, PROPOSED-ONLY — freeze 306 -> 307 standalone /
 * 316 -> 317 standing order). Mirrors
 * ViewerSession.commitFaceMaterialEdit (ViewerSession.kt
 * :974): queue the face's merged override document and
 * flush it immediately — the viewer's live apply (every
 * control commit calls applyToSelection, which queues the
 * modify and flushes at llmaterialeditor.cpp:3380; there
 * is no Apply/OK in live mode). `object_id` is the
 * object's UUID text, `side` the face index
 * (non-negative), `material` the document from
 * lp_material_editor_build_override_document (NULL there
 * means nothing changed, so no commit is attempted —
 * callers MUST NOT call this with a clean state).
 * The mOverrideInProgress guard lives inside the verb:
 * a second commit while one is in flight is refused, and
 * selection updates are dropped during a commit (the
 * shell has no selection yet — the guard is still the
 * verb's, not the shell's). Returns 0 on success
 * (queued + flushed, server reply `success` true), 1
 * when refused (in flight / invalid update / flush
 * failed / cap absent) or until the base exports the
 * ABI (base_not_linked). The queue is cleared on flush
 * either way — no retry, no re-queue (the viewer's
 * rule). */
int lp_commit_face_material_edit(const char* object_id,
                                 int side,
                                 const LpGltfMaterial* material);

/* ---- Lua scripting / automation (U-59, design §14) ------------------ */
/*
 * Contract for the base's U-59 macro surface, landed in
 * linkpoint-base main e951b6f7 (local e33eb54, tree 8206d0a5;
 * landing record docs/WORK-QUEUE.md :2046). Source of truth
 * (read-only, do not modify base-seed):
 *   core/macro/MacroDsl.kt — MacroSource (LOCAL_FILE / CONSOLE /
 *     CHAT_LINE / UI_CALLBACK trusted; LSL / DBUS unsafe),
 *     MacroCommand — Say (chatType 0 whisper / 1 say / 2 shout) /
 *     Im / Teleport (region, x/y/z default 128/128/30) / Home /
 *     Sit / Stand / MoveItem / Wait (seconds > 0, costs 1 step) /
 *     Print / Stop — MacroCallbackKind (CHAT / IM only in v1),
 *     MacroCallback (kind, optional from filter, command, source),
 *     MacroScript, MacroError (ParseError / UnknownCommand with
 *     1-based line numbers, BudgetExceeded, Denied, ActionFailed),
 *     MacroOutcome (COMPLETED / STOPPED / FAILED), MacroRunResult,
 *     MacroParser (one command per line, `#` comments, blank lines
 *     ignored, double-quoted strings with \" and \\ escapes, `on
 *     chat` / `on im` with optional `from <uuid>` filter; collects
 *     every error, never stops at the first)
 *   core/macro/MacroEngine.kt — MacroSettings (automation script
 *     file name, default "automation.macro"; command prefix,
 *     default "/lua"; acceptLslCommands, default false/OFF;
 *     lslCommandPrefix, default "/lua"; maxStepsPerRun, default
 *     1000; serializes as `# linkpoint-macro-settings v1`,
 *     per-account, survives disconnect; parse is tolerant and
 *     fails safe — accept_lsl_commands fails to false, max_steps
 *     clamps to 1..100000), MacroEnforcement (checked before every
 *     viewer action, fail closed; AllowAll is the only gate that
 *     exists — no RLVa code exists in any tree yet, §15 R-07 NOT
 *     APPLICABLE), MacroEngine (executeText / execute / fire /
 *     clear; LSL run refused outright while the channel is OFF;
 *     unsafe sources may only print + outbound chat and may NOT
 *     register callbacks; callbacks fire only for inbound
 *     non-outgoing non-SYSTEM non-history entries, each as its own
 *     mini-run with a fresh budget; a failing callback is logged,
 *     never propagated)
 *   core/ViewerSession.kt — `macros` (MacroEngine), `macroSettings`
 *     flow + updateMacroSettings, `macroEnforcement` var +
 *     setMacroEnforcement, runMacro(text, source) /
 *     runMacroCommand(line, source) (strips the configured prefix
 *     when present; LSL uses the LSL prefix), the addChat hook
 *     firing callbacks, `macros.clear()` on connect.
 *
 * Design constraint (U-42 duty, §15 R-07): RLVa/no-bypass — every
 * macro action routes through the same enforcement points as the
 * equivalent manual action. These are USER-DRIVEN macros, NOT
 * unattended botting: no background threads, no unattended loops.
 *
 * Deliberately NOT declared:
 *   - No Lua interpreter symbol. D59.1 chose a Kotlin-native macro
 *     DSL in common code — Lua is C and cannot live in KMP common
 *     code. Scripts are NOT portable to/from Cool VL Lua; the
 *     macro API is engine-agnostic, so a future full-Lua actual
 *     can implement the same interface. Declaring an lp_lua_* call
 *     would invent a base function that does not exist.
 *   - No D-Bus transport symbol. MacroSource.DBUS exists in core,
 *     but no D-Bus input transport exists yet — there is nothing
 *     for the shell to call.
 *   - No variable / conditional / loop symbols. The v1 grammar has
 *     none; the shell must NOT add them (that would be a botting
 *     affordance, not a mirror).
 *   - No teleport / region callback symbol. Callbacks are chat and
 *     IM only in v1 (MacroCallbackKind CHAT / IM); there is no
 *     teleport/region callback to expose.
 *   - No enforcement-setter symbol. setMacroEnforcement is how
 *     the U-42 gate plugs in later, base-side; the shell has no
 *     gate of its own to install. lp_macro_enforcement_state below
 *     is a read-only status: 0 while AllowAll is the gate.
 *
 * STATUS (Nov 30, 2026): same as the login/animesh/E-1 surfaces —
 * the base does NOT yet export these symbols. These declarations
 * are the TARGET CONTRACT the base-side export must satisfy.
 */

/* Macro source — mirrors MacroSource exactly, including trust. */
typedef enum LpMacroSource {
    LP_MACRO_LOCAL_FILE = 0,  /* automation script file — trusted */
    LP_MACRO_CONSOLE = 1,     /* the `/lua` console — trusted */
    LP_MACRO_CHAT_LINE = 2,   /* own `/lua` chat-bar line — trusted */
    LP_MACRO_UI_CALLBACK = 3, /* shell UI button / menu — trusted */
    LP_MACRO_LSL = 4,         /* in-world object llOwnerSay — UNSAFE */
    LP_MACRO_DBUS = 5         /* D-Bus message — UNSAFE, no transport yet */
} LpMacroSource;

/* Macro run outcome — mirrors MacroOutcome. */
typedef enum LpMacroOutcome {
    LP_MACRO_COMPLETED = 0,
    LP_MACRO_STOPPED = 1,
    LP_MACRO_FAILED = 2
} LpMacroOutcome;

/* Macro error kind — mirrors MacroError, flattened for the C ABI. */
typedef enum LpMacroErrorKind {
    LP_MACRO_NO_ERROR = 0,
    LP_MACRO_PARSE_ERROR = 1,     /* line does not parse; error_line set */
    LP_MACRO_UNKNOWN_COMMAND = 2, /* unknown command word; error_line set */
    LP_MACRO_BUDGET_EXCEEDED = 3, /* deterministic step budget ran out */
    LP_MACRO_DENIED = 4,          /* unsafe source / LSL off / RLVa gate */
    LP_MACRO_ACTION_FAILED = 5    /* action threw while running */
} LpMacroErrorKind;

/* MacroSettings — mirrors core/macro/MacroEngine.kt exactly,
 * including the viewer defaults: automation script
 * "automation.macro", command prefix "/lua", LSL channel OFF,
 * LSL prefix "/lua", 1000 steps per run. */
typedef struct LpMacroSettings {
    char automation_script_name[256]; /* default "automation.macro" */
    char command_prefix[32];          /* default "/lua" */
    int32_t accept_lsl_commands;      /* 1 = LSL channel on; default 0/OFF */
    char lsl_command_prefix[32];      /* default "/lua" — the "password" */
    int32_t max_steps_per_run;        /* default 1000; core clamps 1..100000 */
} LpMacroSettings;

/* One macro run's result — mirrors MacroRunResult. `log` is the
 * run log (print lines + engine diagnostics); the shell shows it
 * in the `/lua` console. `error_line` is 1-based, or 0 when the
 * error has no line (budget / denial / action failure). */
typedef struct LpMacroRunResult {
    int32_t outcome;          /* LpMacroOutcome */
    int32_t steps_used;       /* steps spent, incl. the failing one */
    int32_t error_kind;       /* LpMacroErrorKind */
    int32_t error_line;       /* 1-based parse line, or 0 */
    char error_text[512];     /* human-readable; "" when no error */
    char log[2048];           /* run log lines, '\n'-separated; "" when empty */
} LpMacroRunResult;

/*
 * lp_macro_get_settings / lp_macro_set_settings — read / replace
 * the macro settings (ViewerSession.macroSettings /
 * updateMacroSettings; the shell persists them per account, the
 * core owns the shape and the defaults). Returns 0 on success,
 * non-zero with "base_not_linked" until the export lands.
 * Settings live in ~/.config/linkpoint/ on the Linux shell (XDG),
 * in the `# linkpoint-macro-settings v1` file format — never beside
 * the binary. The shell must write the file the core serializes
 * (see docs/U59-MACRO-PARAMETERS.md); a corrupt file fails safe
 * in core (LSL stays OFF, max steps clamps).
 */
int lp_macro_get_settings(LpMacroSettings* out);
int lp_macro_set_settings(const LpMacroSettings* settings);

/*
 * lp_macro_run_text — run macro `text` to completion from `source`
 * (ViewerSession.runMacro / MacroEngine.executeText). Parses and
 * executes; parse errors, budget exhaustion, denials and action
 * failures all come back in `out` — nothing throws. The automation
 * script file is run with LP_MACRO_LOCAL_FILE, the console with
 * LP_MACRO_CONSOLE. Returns 0 when the run finished with a result
 * (check out->outcome / error_kind for COMPLETED vs FAILED), and
 * non-zero only when the base is not linked (out is then filled
 * with the honest failure shape, see the stub). An LSL-sourced run
 * is refused outright while the channel is OFF.
 */
int lp_macro_run_text(const char* text, LpMacroSource source,
                      LpMacroRunResult* out);

/*
 * lp_macro_run_command — run one `/lua ...` line from `source`
 * (ViewerSession.runMacroCommand). The configured command prefix
 * is stripped when present; the rest is one command or one `on`
 * registration. LSL lines use the LSL prefix and are refused while
 * the channel is OFF. Same return contract as lp_macro_run_text.
 * The Qt shell routes the chat bar's `/lua ...` lines and the
 * console's single lines through this call.
 */
int lp_macro_run_command(const char* line, LpMacroSource source,
                         LpMacroRunResult* out);

/*
 * lp_macro_callback_count — how many callbacks are currently
 * registered (MacroEngine.registeredCallbacks size). Returns the
 * count (>= 0), or -1 when the base is not linked. The console
 * shows this count so the user can see what is listening.
 */
int lp_macro_callback_count(void);

/*
 * lp_macro_clear_callbacks — forget all registered callbacks
 * (MacroEngine.clear; the session calls this on connect, and the
 * shell offers it as a console "clear callbacks" action).
 * Returns 0 on success, non-zero until the export lands. Runs are
 * not cancelled here — the session scope owns them.
 */
int lp_macro_clear_callbacks(void);

/*
 * lp_macro_lsl_accepted — 1 when the LSL channel is ON
 * (settings.acceptLslCommands), 0 when OFF (the default), -1 when
 * the base is not linked. The shell's Preferences page shows this
 * as an explicit opt-in checkbox, OFF by default — another
 * resident's object must not drive the user's viewer without an
 * explicit opt-in.
 */
int lp_macro_lsl_accepted(void);

/*
 * lp_macro_step_budget — the watchdog step budget per run
 * (settings.maxStepsPerRun; default 1000, deterministic). Returns
 * the budget (> 0), or -1 when the base is not linked. `wait`
 * costs 1 step, not its seconds. The console shows steps used /
 * budget from LpMacroRunResult.steps_used against this value.
 */
int lp_macro_step_budget(void);

/*
 * lp_macro_enforcement_state — read-only status of the RLVa
 * enforcement gate (MacroEnforcement). Returns 0 while
 * AllowAllMacroEnforcement is the gate — the only gate that
 * exists today (no RLVa code exists in any tree yet, §15 R-07
 * NOT APPLICABLE) — or 1 when a real gate has been installed
 * base-side, or -1 when the base is not linked. There is NO
 * setter symbol here: the gate is installed base-side via
 * ViewerSession.setMacroEnforcement when U-42 lands it.
 */
int lp_macro_enforcement_state(void);

/* ---- Punctual (local) lights (E-3, design §6) ---------------------- */
/*
 * Contract for the base's E-3 punctual-light surface, landed in
 * Kaleaon/Linkpoint-Android main e6774594 (sessions 228/229/230).
 * Source of truth (read-only, do not modify the Android trunk):
 *   core/.../scene/LightParams.kt — LightParams / LightImageParams
 *     decode, LightCandidate / NearbyLight, lightDistance,
 *     selectNearbyLights, legacyDistanceAttenuation, lightSize
 *   core/.../scene/SimObject.kt + ObjectDecoder.kt — SimObject
 *     gains light: LightParams? + lightImage: LightImageParams?
 *     (+ isLight / isSpotlight); ObjectDecoder parses the 0x20 /
 *     0x40 ExtraParams branches
 *   Landing record (capture note):
 *     ~/workspace/goals/linkpoint-viewer-new-version-continual-development/
 *       hidden_files/punctual-lights-e3-s228.md
 *   Design §6 (NEW-VERSION-DESIGN.md): the corrected raw-read
 *     rules, pinned official viewer cf58687
 *     (llprimitive.h / llprimitive.cpp / pipeline.cpp,
 *     1-indexed raw lines).
 *
 * A light is an ExtraParams entry in ObjectUpdate, not a separate
 * field: PARAMS_LIGHT = 0x20 (16 bytes) and PARAMS_LIGHT_IMAGE =
 * 0x40 (28 bytes) — llprimitive.h:194,198; isValid requires
 * exactly those sizes (llprimitive.cpp:3180-3223).
 *
 * Wire layout of PARAMS_LIGHT (LLLightParams::pack,
 * llprimitive.cpp:3248-3263): colour as 4×U8 (LLColor4U — linear
 * colour, alpha = intensity; there is NO separate intensity
 * field), then radius, CUTOFF, falloff as little-endian F32 —
 * the order is radius, cutoff, falloff, NOT radius, falloff,
 * cutoff. unpack (:3267-3300) reads the same order and routes
 * every scalar through its setter, so wire values ARE clamped to
 * MIN/MAX on receipt (radius 0/20, falloff 0/2, cutoff 0/180);
 * the base's decode mirrors that clamping, and so must this
 * contract's lp_light_decode_params.
 *
 * Two default layers, do not conflate: the LLLightParams
 * constructor defaults (white, intensity 1, radius 10, falloff
 * 0.75, cutoff 0 — llprimitive.cpp:3230-3245) and the
 * LIGHT_DEFAULT_* constants (radius 5, falloff 1, cutoff 0 —
 * llprimitive.cpp:138-154), which are the Build-floater initial
 * values. The stub fills the CONSTRUCTOR defaults.
 *
 * PARAMS_LIGHT_IMAGE (LLLightImageParams::pack/unpack,
 * llprimitive.cpp:4119-4144): projection-texture UUID
 * (most-significant byte first) followed by (fov, focus,
 * ambiance) as little-endian F32. Constructor default mParams =
 * (pi/2, 0, 0) (:4108-4116). A light is a spot iff it has a
 * projection texture (isLightSpotlight = mLightTexture.notNull()).
 *
 * Nearby selection (calc_light_dist, pipeline.cpp:10280;
 * calcNearbyLights, :10327): intensity below 0.001 -> maxDist
 * (excluded); selected -> 0 (highest priority); otherwise
 * max(|renderPos - cam| - radius, 0), with a moving light
 * (ACTIVE drawable) getting a further radius*0.25 shaved off
 * that SURFACE distance. maxDist = RenderFarClip when deferred,
 * else min(RenderFarClip, LIGHT_MAX_RADIUS*4). The 6-cap
 * (MAX_LOCAL_LIGHTS) applies ONLY in non-deferred mode — in
 * deferred mode the viewer inserts EVERY in-range light into
 * mNearbyLights and additionally batches the rest of mLightSet
 * through the fullscreen multi-light passes (16 per draw,
 * LL_DEFERRED_MULTI_LIGHT_COUNT = 16). RenderLocalLightCount
 * below 1 -> no lights.
 *
 * Traps NOT copied from the first (wrong) capture:
 *   - The 6-cap is non-deferred-only; deferred is uncapped.
 *   - radius <= 0 does NOT exclude a light (no radius check
 *     exists; a radius-0 light is just far).
 *   - mCutoff is packed/stored but has NO renderer caller — the
 *     forward path hard-codes SpotCutoff 90; the rendered cone
 *     comes from the projection texture / FOV, not mCutoff.
 *
 * Deliberately NOT declared:
 *   - Fade hysteresis is declared in its own section below
 *     (LP_LIGHT_FADE_TIME, LpLightFadeSet, lp_light_fade_*):
 *     the UPDATE/FIND/INSERT + TICK frame state over this
 *     resolver's result. The pure resolver above stays pure.
 *   - No Filament light-entity / spot-projection / multi-light
 *     batching / spot-shadow-map symbol. E-3 decode + selection
 *     only — the renderer remainder is specified in
 *     docs/E3-PUNCTUAL-LIGHTS-PARAMETERS.md, not built.
 *   - No PARAMS_REFLECTION_PROBE (0x90) symbol — reflection
 *     probes are a separate future gap, not E-3.
 *   - No getLightColor-style symbol: the viewer has none
 *     (llvovolume accessors are getLightIntensity = colour
 *     alpha, getLightRadius, getLightFalloff(fudge) = falloff ×
 *     fudge, getLightCutoff).
 *
 * STATUS (Nov 30, 2026): same as the login/animesh/E-1/macro
 * surfaces — the base does NOT yet export these symbols. These
 * declarations are the TARGET CONTRACT the base-side export
 * must satisfy. E-3 decode lives in the Android trunk core, not
 * in base commonMain, so no base-side export exists for it yet
 * either — this contract is what the base export must provide
 * when it lands the E-3 surface.
 */

/* ExtraParams type codes (llprimitive.h:194,198). */
#define LP_LIGHT_PARAM_LIGHT       0x20  /* 16 bytes */
#define LP_LIGHT_PARAM_LIGHT_IMAGE 0x40  /* 28 bytes */

/* Clamp bounds (llprimitive.cpp:138-154; setters llprimitive.h:304-308). */
#define LP_LIGHT_MIN_RADIUS    0.0f
#define LP_LIGHT_DEFAULT_RADIUS 5.0f   /* Build-floater initial, NOT ctor */
#define LP_LIGHT_MAX_RADIUS    20.0f
#define LP_LIGHT_MIN_FALLOFF   0.0f
#define LP_LIGHT_DEFAULT_FALLOFF 1.0f  /* Build-floater initial, NOT ctor */
#define LP_LIGHT_MAX_FALLOFF   2.0f
#define LP_LIGHT_MIN_CUTOFF    0.0f
#define LP_LIGHT_DEFAULT_CUTOFF 0.0f
#define LP_LIGHT_MAX_CUTOFF    180.0f

/* Closest-lights cap, non-deferred mode only (pipeline.cpp:10356). */
#define LP_LIGHT_MAX_LOCAL_LIGHTS 6
/* Candidate gate (pipeline.cpp:10345, RenderLocalLightCount default). */
#define LP_LIGHT_LOCAL_COUNT_DEFAULT 256
/* Intensity below which calc_light_dist excludes the light (:10286). */
#define LP_LIGHT_MIN_INTENSITY 0.001f
/* Falloff multiplier passed to the shaders in deferred mode. */
#define LP_LIGHT_DEFERRED_FALLOFF 0.5f
/* Deferred light-size scale: size = radius × 1.5 (forward: × 1.0). */
#define LP_LIGHT_DEFERRED_SIZE_SCALE 1.5f
/* PBR punctual intensity (pbrCalcPointLightOrSpotLight, deferredUtil:1016). */
#define LP_LIGHT_PBR_INTENSITY 3.0f
/* Forward / legacy point-light intensity (pointLightF:197). */
#define LP_LIGHT_POINT_INTENSITY 3.25f

/* LpLightParams — mirrors LightParams exactly. Colour is LINEAR,
 * 0..1 (wire: U8 channel / 255); intensity IS the colour alpha —
 * there is no separate intensity field. radius / falloff / cutoff
 * are clamped to the MIN/MAX bounds above on receipt, as the
 * viewer's unpack does through the setters. */
typedef struct LpLightParams {
    float color_r;
    float color_g;
    float color_b;
    float intensity;  /* colour alpha */
    float radius;     /* clamped 0..20 */
    float falloff;    /* clamped 0..2 */
    float cutoff;     /* clamped 0..180; packed/stored, NO renderer caller */
} LpLightParams;

/* LpLightImageParams — mirrors LightImageParams exactly.
 * texture is the projection-texture UUID string ("" / all-zero =
 * no projection texture, i.e. NOT a spot). fov is the projection
 * field of view in radians (constructor default pi/2). */
typedef struct LpLightImageParams {
    char texture[64];  /* UUID string; "" when no projection texture */
    float fov;         /* radians; default pi/2 */
    float focus;
    float ambiance;
} LpLightImageParams;

/* One light the scene knows about, as lp_nearby_lights_select
 * sees it — mirrors LightCandidate. is_moving = the drawable is
 * ACTIVE (the light is moving); is_selected = the light's object
 * is selected in the build floater. */
typedef struct LpLightCandidate {
    int64_t local_id;
    float position[3];      /* object position (last decoded) */
    LpLightParams params;
    int32_t is_moving;      /* 1 = moving (ACTIVE drawable) */
    int32_t is_selected;    /* 1 = selected in the build floater */
} LpLightCandidate;

/* One selected nearby light — mirrors NearbyLight. distance is
 * the viewer distance: 0 when the camera is inside the volume
 * or the light is selected. */
typedef struct LpNearbyLight {
    int64_t local_id;
    float position[3];
    LpLightParams params;
    float distance;
} LpNearbyLight;

/*
 * lp_light_decode_params — parse a PARAMS_LIGHT (0x20) payload:
 * 4×U8 colour, then radius, cutoff, falloff as little-endian F32.
 * Returns 0 on success and fills `out` (scalars clamped to the
 * MIN/MAX bounds, as unpack does); non-zero when fewer than 16
 * bytes (the viewer's isValid requires size 16 — a malformed
 * block is dropped, never fatal to the object update) or until
 * the export lands. The shell feeds decoded params from the
 * ObjectUpdate ExtraParams branch into the scene store.
 */
int lp_light_decode_params(const uint8_t* data, size_t len,
                           LpLightParams* out);

/*
 * lp_light_image_decode_params — parse a PARAMS_LIGHT_IMAGE
 * (0x40) payload: texture UUID (most-significant byte first),
 * then fov, focus, ambiance as little-endian F32. Returns 0 on
 * success and fills `out`; non-zero when fewer than 28 bytes
 * (isValid requires size 28) or until the export lands.
 */
int lp_light_image_decode_params(const uint8_t* data, size_t len,
                                 LpLightImageParams* out);

/*
 * lp_light_is_light — 1 when object_id (UUID string) is a known
 * object carrying PARAMS_LIGHT (SimObject.isLight), 0 when known
 * but not a light, -1 when the id is unknown / base not linked.
 */
int lp_light_is_light(const char* object_id);

/*
 * lp_light_is_spotlight — 1 when object_id is a known light WITH
 * a projection texture (SimObject.isSpotlight =
 * mLightTexture.notNull()), 0 when a known light without one,
 * -1 when the id is unknown / not a light / base not linked.
 */
int lp_light_is_spotlight(const char* object_id);

/*
 * lp_nearby_lights_select — the pure nearby-light resolver
 * (calcNearbyLights, pipeline.cpp:10327): candidates are scored by
 * the viewer distance rule (intensity < 0.001 excluded, selected
 * -> 0, otherwise max(|pos - cam| - radius, 0) with the moving
 * bonus radius*0.25 shaved off the surface distance), kept when
 * distance < maxDist (RenderFarClip deferred, else
 * min(RenderFarClip, LIGHT_MAX_RADIUS*4)), closest first.
 * local_light_count below 1 -> no lights. Deferred mode inserts
 * EVERY in-range light (no cap); non-deferred keeps the closest
 * LP_LIGHT_MAX_LOCAL_LIGHTS (6). `out` holds at most
 * out_capacity entries; *out_count is the number written.
 * Returns 0 on success, non-zero when out_capacity is too small
 * for the uncapped deferred result (the caller grows the buffer
 * and retries — deferred selection is uncapped by design) or
 * until the export lands. Fade hysteresis lives in the section
 * below (lp_light_fade_*); the already-nearby preference and
 * the attachment/HUD/complex-avatar exclusions are likewise
 * not modelled in this pure resolver.
 */
int lp_nearby_lights_select(const LpLightCandidate* candidates,
                            int32_t count,
                            const float camera_xyz[3],
                            float far_clip,
                            int32_t deferred,
                            int32_t local_light_count,
                            LpNearbyLight* out,
                            int32_t out_capacity,
                            int32_t* out_count);

/* ---- Punctual-light fade hysteresis (E-3, LIGHT_FADE_TIME) -------- */
/*
 * Contract for the viewer's calcNearbyLights UPDATE/FIND/INSERT
 * phases + the setupHWLights per-frame fade tick, as a stateful
 * C ABI surface over lp_nearby_lights_select's pure resolver.
 * Source of truth (read-only; pinned Nov 30, 2026 from official
 * viewer main via the GitHub API):
 *   lllightconstants.h:32 — LIGHT_FADE_TIME = 0.2f
 *   pipeline.cpp blob 686638a0 — calcNearbyLights :5565,
 *     setupHWLights fade application :5876-5892
 *   pipeline.h blob c0513063 — Light struct :836-859
 *     (dist sort key, fade field; light_set_t sorted closest
 *     first, tie-break drawable pointer)
 * First shell implementation anywhere in Linkpoint: iOS
 * NearbyLightFader (Linkpoint/LightFade.swift, Apple cycle 6;
 * vectors V1-V6 in docs/E3-PUNCTUAL-LIGHTS-IOS.md, verified by
 * transliteration). This section is the Linux C ABI translation
 * of that same model — same constants, same phases, same
 * vectors — expressed for the Qt 6 / Filament shell.
 *
 * THE MODEL (verbatim from that source — do NOT "simplify" it):
 *   - `fade` is a TIME in seconds, not 0...1: >= 0 means fading
 *     IN (visibility rises 0 -> 1 as fade goes 0 -> 0.2);
 *     < 0 means fading OUT (visibility falls 1 -> 0 as fade
 *     goes -0 -> -0.2). New lights enter at fade 0: invisible
 *     on their first frame, fully visible 0.2 s later.
 *   - UPDATE (per frame, before FIND/INSERT): drop a light
 *     whose fade is <= -LIGHT_FADE_TIME (fully faded out); a
 *     light still in range (dist < maxDistance) with fade < 0
 *     reverses direction — fade += LIGHT_FADE_TIME, so a
 *     0.75-visible light stays 0.75 visible but fades back in;
 *     a light out of range with fade >= LIGHT_FADE_TIME (was
 *     fully visible) flips to -0.0001, else if fade >= 0 it
 *     flips by fade -= LIGHT_FADE_TIME.
 *   - FIND: new in-range lights enter at fade 0; non-deferred
 *     keeps the 6 closest new lights (tightening maxDistance
 *     to the 6th).
 *   - INSERT: deferred inserts every new light; non-deferred
 *     inserts while the set has < 6, else a new light closer
 *     than the farthest marks the farthest to fade out with
 *     the same reverse rule — and is NOT inserted that frame.
 *     It joins once the farthest has fully faded out and
 *     dropped, so a swap takes ~0.4 s end to end (0.2 out +
 *     0.2 in). This deferred swap IS the hysteresis; do not
 *     "fix" it into an instant replacement.
 *   - TICK (per frame, setupHWLights, after selection): fade <
 *     LIGHT_FADE_TIME advances by the frame interval
 *     (gFrameIntervalSeconds) — fade += dt fading in, fade -=
 *     dt fading out — and visibility is fade / LIGHT_FADE_TIME
 *     (in) or 1 + fade / LIGHT_FADE_TIME (out), clamped 0...1;
 *     fade >= LIGHT_FADE_TIME is fully visible with no tick.
 *     The rendered colour is multiplied by visibility (colour
 *     alpha = intensity, so intensity fades too).
 *   - The stored fade may overshoot 0.2 by one frame interval
 *     in floating point (12 x 1/60 = 0.199999... < 0.2, so one
 *     extra tick lands at ~0.2167) — no visible effect, since
 *     visibility is 1 once fade >= 0.2; the viewer (F32) has
 *     the same artifact.
 *
 * localLightCount BELOW 1 — DELIBERATE DEVIATION, recorded:
 * the viewer returns early from calcNearbyLights and leaves a
 * STALE set behind (its setupHWLights would still light
 * them). This contract CLEARS the fade set and returns no
 * lights instead — turning lights off must turn them off,
 * not freeze them. Same rule as the iOS shell; do NOT "fix"
 * it back to the viewer's stale set silently.
 *
 * NOT modelled here (same as the iOS shell — no such data
 * reaches the registry yet): avatar too complex / muted /
 * too slow; attachments when sRenderAttachedLights is false,
 * and HUD attachments; a drawable losing its LIGHT state is
 * the shell analogue lp_light_fade_forget (object killed, or
 * its update carried no PARAMS_LIGHT block) — that forgets
 * the fade entry outright, the same observable outcome one
 * frame earlier than the viewer's fade-out.
 *
 * Deliberately NOT declared:
 *   - No Filament light-entity / renderer symbol: the shell
 *     reads LpFadedNearbyLight per frame and applies visibility
 *     to the Filament light intensity itself (see the docs).
 *   - No live-feed symbol: the fade registry is EMPTY until
 *     the base E-3 port lands (the base's ObjectDecoder still
 *     SKIPS the 0x20/0x40 payloads — presence only). No symbol
 *     here may claim a light the base cannot supply yet.
 *   - No avatar / attachment feed symbol (see above).
 *
 * STATUS (Nov 30, 2026): same as the rest of the E-3 surface —
 * the base does NOT yet export these symbols. These
 * declarations are the TARGET CONTRACT the base-side export
 * must satisfy when it lands the E-3 fade state.
 */

/* Fade time (lllightconstants.h:32): a light takes this long
 * (seconds) to fade fully in or out. */
#define LP_LIGHT_FADE_TIME 0.2f
/* The fade value a fully-visible light flips to when it starts
 * fading out (pipeline.cpp calcNearbyLights UPDATE phase). */
#define LP_LIGHT_FADE_START_OUT -0.0001f

/* LpLightFadeSet — opaque per-frame fade state owned by the base
 * (one per region/session; create on login, reset on region
 * change, destroy on logout). The shell never reads its fields. */
typedef struct LpLightFadeSet LpLightFadeSet;

/* LpLightFadeEntry — one light's stored fade state inside the
 * set: the viewer's Light struct reduced to what the shell can
 * inspect (local id + fade time in seconds + the last computed
 * viewer distance, the set's sort key). fade >= 0 is fading in,
 * fade < 0 is fading out; visibility is derived from fade by
 * lp_light_fade_visibility (fade / 0.2 in, 1 + fade / 0.2 out,
 * clamped 0...1). Returned by lp_light_fade_for. */
typedef struct LpLightFadeEntry {
    int64_t local_id;
    float fade;       /* seconds; >= 0 in, < 0 out */
    float distance;   /* last computed viewer distance */
} LpLightFadeEntry;

/* One light the renderer shows this frame, with the viewer's
 * per-frame visibility applied — mirrors FadedNearbyLight. Colour
 * and intensity are ALREADY multiplied by visibility (the
 * viewer sends light_color * fade to the shader; colour alpha
 * is the intensity). has_image = 1 when the light carries a
 * PARAMS_LIGHT_IMAGE (0x40) block, i.e. it is a spot. Lights
 * with visibility 0 (new lights on their first frame) are kept
 * in fade state but OMITTED from the returned set — the viewer
 * uploads nothing for them that frame either. */
typedef struct LpFadedNearbyLight {
    int64_t local_id;
    float position[3];
    LpLightParams params;       /* colour/intensity x visibility */
    LpLightImageParams image;   /* valid when has_image == 1 */
    int32_t has_image;          /* 1 = spot (projection texture) */
    float distance;             /* viewer distance, closest first */
    float visibility;           /* 0...1 for this frame */
    /* rotation_xyzw — ADDED cycle 19 (E-3 renderer remainder):
     * the render rotation (quaternion x,y,z,w) from the scene
     * worldTransform, appended so lp_resolve_filament_lights
     * can compute the spot direction (rotation x (0,0,-1)).
     * The fade set does NOT track rotation — the shell fills
     * this from the scene snapshot each frame, the same way
     * the trunk maps faded lights to NearbyLight(rotation).
     * (0,0,0,1) = identity. Appended at the end so existing
     * zero-initialised uses still compile. */
    float rotation_xyzw[4];
} LpFadedNearbyLight;

/*
 * lp_light_fade_create / lp_light_fade_destroy — own one fade
 * set. create returns NULL until the export lands (base_not_
 * linked); destroy accepts NULL (no-op). One set per session.
 */
LpLightFadeSet* lp_light_fade_create(void);
void lp_light_fade_destroy(LpLightFadeSet* set);

/*
 * lp_light_fade_reset — clear all fade state (logout / region
 * change). No-op on a NULL set. This is also what the
 * localLightCount < 1 rule does — see lp_light_fade_nearby.
 */
void lp_light_fade_reset(LpLightFadeSet* set);

/*
 * lp_light_fade_forget — forget one light's fade state (its
 * object was killed, or its update carried no PARAMS_LIGHT
 * block — the shell analogue of the viewer's LIGHT-state drop).
 * No-op on a NULL set or an unknown id.
 */
void lp_light_fade_forget(LpLightFadeSet* set, int64_t local_id);

/*
 * lp_light_fade_count — number of entries currently in fade
 * state (including visibility-0 newcomers not yet shown);
 * -1 when the set is NULL / base not linked.
 */
int lp_light_fade_count(const LpLightFadeSet* set);

/*
 * lp_light_fade_for — the stored fade entry for one light (its
 * fade time in seconds — >= 0 fading in, < 0 fading out — and
 * its last computed viewer distance); fills *entry_out and
 * returns 0 when the light is in the set, non-zero when it is
 * not / base not linked. Exposed for inspection and the doc's
 * test vectors (V3 reversal, V4 swap timing).
 */
int lp_light_fade_for(const LpLightFadeSet* set, int64_t local_id,
                      LpLightFadeEntry* entry_out);

/*
 * lp_light_fade_visibility — the PURE visibility function
 * (setupHWLights :5876-5892): fade >= 0 -> fade /
 * LIGHT_FADE_TIME; fade < 0 -> 1 + fade / LIGHT_FADE_TIME;
 * clamped 0...1; fade >= LIGHT_FADE_TIME is 1. No base state
 * is needed, so the stub computes it — it is pure math, the
 * same way the camera presets are pinned contract constants.
 * V1: visibility(0) = 0, visibility(1/60) = 0.0833,
 * visibility(0.1833) = 0.9167, visibility(0.2) = 1.
 * V2: visibility(-0.0001) = 0.9995.
 * V3: visibility(0.15) = visibility(-0.05) = 0.75.
 */
float lp_light_fade_visibility(float fade);

/*
 * lp_light_fade_update — the UPDATE/FIND/INSERT phases of
 * calcNearbyLights for one frame, over the lp_nearby_lights_select
 * result shape (candidates scored by the viewer distance rule;
 * maxDistance = far_clip deferred, else min(far_clip,
 * LIGHT_MAX_RADIUS*4)). Mutates the fade set only: drops fully
 * faded-out lights (fade <= -0.2), reverses direction on
 * in-range / out-of-range flips, enters new in-range lights at
 * fade 0 (non-deferred: closest 6), and in non-deferred mode
 * marks the farthest to fade out instead of inserting a closer
 * newcomer (which joins once the farthest drops, ~0.4 s swap).
 * local_light_count below 1 CLEARS the set (deliberate
 * deviation from the viewer's stale set — see the section
 * header). No tick, no output — pair with lp_light_fade_tick.
 * Returns 0 on success, non-zero when the set is NULL / base
 * not linked.
 */
int lp_light_fade_update(LpLightFadeSet* set,
                         const LpLightCandidate* candidates,
                         int32_t count,
                         const float camera_xyz[3],
                         float far_clip,
                         int32_t deferred,
                         int32_t local_light_count);

/*
 * lp_light_fade_tick — the TICK phase of setupHWLights for one
 * frame, after lp_light_fade_update: fade < LIGHT_FADE_TIME
 * advances by frame_interval (gFrameIntervalSeconds — the
 * caller supplies it; there is no default, because a guessed
 * clock would silently mistime every fade), visibility is
 * fade / 0.2 (in) or 1 + fade / 0.2 (out), clamped 0...1.
 * Writes the shown lights, closest first, visibility-0 lights
 * omitted, into `out` (at most out_capacity entries);
 * *out_count is the number written. Returns 0 on success,
 * non-zero when the set is NULL / out_capacity is too small
 * for the shown set / base not linked.
 */
int lp_light_fade_tick(LpLightFadeSet* set,
                       float frame_interval,
                       LpFadedNearbyLight* out,
                       int32_t out_capacity,
                       int32_t* out_count);

/*
 * lp_light_fade_nearby — the one-call-per-frame entry point
 * the renderer calls: lp_light_fade_update followed by
 * lp_light_fade_tick, with the same inputs. local_light_count
 * below 1 clears the set and writes no lights (the deliberate
 * deviation — see the section header). Returns 0 on success,
 * non-zero when the set is NULL / out_capacity is too small /
 * base not linked.
 */
int lp_light_fade_nearby(LpLightFadeSet* set,
                         const LpLightCandidate* candidates,
                         int32_t count,
                         const float camera_xyz[3],
                         float far_clip,
                         int32_t deferred,
                         float frame_interval,
                         int32_t local_light_count,
                         LpFadedNearbyLight* out,
                         int32_t out_capacity,
                         int32_t* out_count);

/* ---- Voice gate (base 5569886f, design §14 / voice) ------------------- */
/*
 * Contract for the base's voice-gate surface, landed in
 * linkpoint-base main 5569886f (17:04 CST, "Voice gate: default to
 * WebRTC like official viewer 26.5.1"). Source of truth (read-only,
 * do not modify base-seed):
 *   core/voice/VoiceTypes.kt — VoiceAvailability.fromFeatures(features)
 *   core/voice/VoiceSignalingTest.kt —
 *     theGateDefaultsToWebRtcLikeTheViewer
 *
 * The rule (VoiceAvailability.fromFeatures):
 *   - features == null (the region never answered) -> Unknown
 *   - ANY non-null features map -> WebRtc — explicit "webrtc",
 *     empty/absent VoiceServerType, legacy "vivox", and the P2P
 *     voice-server mismatch alike. The official viewer 26.5.1
 *     removed Vivox entirely; there is no second voice stack to
 *     select, so the gate no longer selects one.
 *   Unavailable remains only for callers that force voice off, and
 *   for parcel-level refusals — the features gate itself no longer
 *   produces it.
 *
 * Strictness stays per-parcel at join (VoiceChannelSession.join
 * untouched): a parcel whose ParcelVoiceInfo reports a non-WebRTC
 * server type, or no channel at all, refuses the join there. The
 * gate decides whether voice is AVAILABLE; the join decides
 * whether this parcel may be joined. NOTE (lp_voice_join_strictness):
 * there is NO join symbol in this header — the shell never joins a
 * voice channel through this contract, and no symbol here may open
 * a parcel join the base would refuse. The join lives in the base
 * session (VoiceChannelSession.join) and stays per-parcel strict.
 *
 * Fixes Joe's Pailistia refusal: the parcel offered a channel but
 * the region advertised no VoiceServerType — the OLD strict gate
 * read the absent type as "not WebRTC" and refused at the features
 * step; the new gate returns WebRtc and the parcel join proceeds.
 *
 * Deliberately NOT declared:
 *   - No voice-engine / audio symbol. The gate is a policy rule,
 *     not a call: no voice engine exists in this chunk, no audio
 *     device is opened, no RTP/WebRTC session is started here.
 *     Voice engine work is a later chunk, not a symbol here.
 *   - No join symbol (see the strictness note above).
 *   - No "force voice off" symbol. Forcing voice off is a
 *     caller-side setting (the shell's own preference), not a
 *     base call; Unavailable for a forced-off caller is produced
 *     by the shell reading its own setting, not by the base.
 *
 * STATUS (Nov 30, 2026): same as the login/animesh/E-1/macro/E-3
 * surfaces — the base does NOT yet export these symbols. These
 * declarations are the TARGET CONTRACT the base-side export must
 * satisfy. NOTE: the local base-seed clone is STALE — its
 * VoiceTypes.kt still has the OLD strict gate. The contract below
 * is written from the 5569886f diff
 * (theGateDefaultsToWebRtcLikeTheViewer), not from the local
 * clone. Do NOT "correct" it back to the old gate.
 */

/* VoiceAvailability — mirrors core/voice/VoiceTypes.kt exactly. */
typedef enum LpVoiceAvailability {
    LP_VOICE_UNKNOWN = 0,     /* features never answered (null map) */
    LP_VOICE_WEBRTC = 1,      /* any non-null features map */
    LP_VOICE_UNAVAILABLE = 2  /* caller forced voice off / parcel refused */
} LpVoiceAvailability;

/*
 * lp_voice_availability_from_features — the gate, whole
 * (VoiceAvailability.fromFeatures). `features_present` is 1 when
 * the region answered the features fetch (the features map is
 * non-null), 0 when it never answered (null). `voice_server_type`
 * is the VoiceServerType string from the features map, or NULL
 * when the map carries none.
 *
 *   features_present == 0            -> LP_VOICE_UNKNOWN
 *   features_present != 0, any type  -> LP_VOICE_WEBRTC
 *     ("webrtc", "vivox", "", "p2p", NULL — all WebRtc)
 *
 * Returns LP_VOICE_UNAVAILABLE never: the features gate no longer
 * produces it. The shell maps a forced-off caller to Unavailable
 * itself, before calling here. Against the stub this returns
 * LP_VOICE_UNKNOWN (no data — the base is not linked), never a
 * caller value.
 */
LpVoiceAvailability lp_voice_availability_from_features(
    int32_t features_present, const char* voice_server_type);

/* ---- Text-only client mode (U-60, design §14) ------------------------ */
/*
 * Contract for the base's U-60 text-only client mode surface, landed
 * in linkpoint-base main f6c88047 (local 608cccb, tree cb4ae1e0 — the
 * landing record commit; suite 1161 -> 1189, +28; live leg
 * LIVE-LEG-OK vs the local OpenSim). Source of truth (read-only, do
 * not modify base-seed):
 *   core/mode/TextModeSettings.kt — TextModeSettings (one field),
 *     `# linkpoint-text-mode-settings v1` file format, fail-safe
 *     parse (no_asset_fetch fails safe to false)
 *   core/scene/Gesture.kt — Gesture (v2 line format, strict parse),
 *     GestureStep (Animation 0 / Sound 1 / Chat 2 / Wait 3 / EOF 4)
 *   core/scene/GestureFetcher.kt — ViewerAsset-cap fetch, results
 *     remembered, `enabled` gate (D60.4)
 *   core/scene/GesturePlayer.kt — sequential play, for-animation
 *     wait capped at 30_000 ms (F60.1), polls every 100 ms
 *   net/Messages.kt — objectGrab (Low 117) / objectGrabUpdate (Low
 *     118) / objectDeGrab (Low 119), GrabSurfaceInfo (one entry per
 *     grab, ZERO = libomv ClickObject default), teleportLandmark
 *     (Low 65), createInventoryItem (Low 305), agentAnimation
 *     (High 5, one AnimationList entry per toggle, 0-byte TypeData)
 *   core/ViewerSession.kt — updateTextModeSettings :2079,
 *     _textModeSettings :521, touchObject :2123 (grab + de-grab
 *     50 ms later), grabObject :2139, moveGrabbedObject :2150
 *     (takes the FULL id; sim caps timeSinceLastMs at 100),
 *     releaseGrab :2159, landmarksFolderId :2165,
 *     createLandmark :2179, landmarks() :2194,
 *     teleportToLandmark :2200, startAnimation :2211,
 *     stopAnimation :2218, stopAllAnimations :2232,
 *     playGesture :2248 (by inventory item id), playGestureAsset
 *     :2267 (by asset id), gestureFetcher :382
 *   The no-asset-fetch gates (D60.4): AnimationFetcher /
 *     MaterialFetcher / MeshFetcher / GestureFetcher take
 *     `enabled = { !_textModeSettings.value.noAssetFetch }`
 *     (ViewerSession.kt :371-383); AssetFetcher and SoundFetcher
 *     (audio/SoundFetcher.kt :27, :73) carry the same `enabled`
 *     early-return — while it answers false no request is made at
 *     all, no cache entry is written. Texture downloads flow
 *     through the same AssetFetcher-backed pipeline.
 *
 * The D60.4 rule, whole: the option gates DOWNLOADS ONLY.
 * ObjectUpdate still flows into the SceneStore and the `nearby`
 * list, so the text shell keeps its world model; nothing is
 * replaced with a placeholder asset. Baked-texture uploads
 * (central bake) are appearance, not scene fetching, and are out
 * of scope. The shell must never treat "no asset fetch" as "no
 * scene": nearby, chat, friends, groups, inventory, search, map
 * and teleports all keep working with the gate on.
 *
 * Design model: Radegast 2.54 (current, Nov 18 release notes;
 * Windows/macOS/Linux, LGPLv3, .NET 4.7.2, SL + OpenSim) — tabs
 * Chat (default on login) / Friends / Groups / Inventory /
 * Search / Map; File menu (upload, second session,
 * disconnect/reconnect); World menu (fly, always run, ground
 * sit, stand, stop animations, busy/away, landmark, teleport
 * home, display name, parcel/region info, sim restart if
 * owner); voice via the Audio window; TTS/STT speech plug-in +
 * standard screen-reader navigation. Second use case: grid
 * admin / script testing / bot accounts. The base already
 * covers nearly the whole surface in common code (chat/friends/
 * nearby StateFlows, sendChat/sendInstantMessage, full
 * group-chat surface, searchPeople/Places/Events/Area,
 * inventory fetch + AIS, teleport/teleportHome/offerTeleport,
 * payResident/payGroup/payObject, sitOnGround/standUp,
 * PendingOffer accept/decline incl. script dialogs,
 * mute/profile/voice stores); the three gaps U-60 closed were
 * the touch/grab, landmark and gesture/animation-start verbs
 * below. Scope guard from the design: the flip-phone line means
 * a lightweight client, NOT an SMS/Telegram front end.
 *
 * Deliberately NOT declared:
 *   - No gesture-parse symbol. Gesture.parse is base-internal
 *     (strict v2 parse, null on a bad version / truncated body /
 *     negative step count / unknown step type); the shell's
 *     observable end is lp_play_gesture / lp_play_gesture_asset.
 *     The v2 step-type constants below are declared so the shell
 *     can READ a gesture's shape (e.g. for the text UI's step
 *     list) — they are format facts, not a parse call.
 *   - No TTS/STT symbol. Speech input/output is shell-side (the
 *     Qt 6 text shell's plug-in, see
 *     docs/U60-TEXT-MODE-PARAMETERS.md); no base surface exists.
 *   - No Radegast tab/menu UI symbol. Tabs and menus are the
 *     shell's Qt 6 widgets; the base verbs they call are the
 *     session verbs already in this header (login, chat, teleport,
 *     sit/stand, stop-all-animations) plus the U-60 verbs below.
 *   - No renderer symbol. The text shell runs with NO renderer
 *     (ViewerSession is UI-independent by construction,
 *     ViewerSession.kt:64; SceneStore gives the text shell its
 *     world model with no Filament instance). Nothing here draws.
 *   - No "force downloads off for the whole session" symbol
 *     beyond the settings: the gate IS the setting. The shell
 *     flips it through lp_text_mode_set_settings and the fetchers
 *     read it live from _textModeSettings.
 *
 * STATUS (Nov 30, 2026): same as the login/animesh/E-1/macro/E-3/
 * voice surfaces — the base does NOT yet export these symbols.
 * These declarations are the TARGET CONTRACT the base-side export
 * must satisfy.
 */

/* Wire message numbers for the U-60 verbs (template Low/High). */
#define LP_MSG_OBJECT_GRAB            117  /* Low */
#define LP_MSG_OBJECT_GRAB_UPDATE     118  /* Low */
#define LP_MSG_OBJECT_DEGRAB          119  /* Low */
#define LP_MSG_TELEPORT_LANDMARK_REQUEST 65 /* Low */
#define LP_MSG_CREATE_INVENTORY_ITEM  305  /* Low */
#define LP_MSG_AGENT_ANIMATION          5  /* High */

/* Landmark asset/inventory types (CreateInventoryItem Type/InvType). */
#define LP_ASSET_TYPE_LANDMARK 3  /* AT_LANDMARK */
#define LP_INV_TYPE_LANDMARK   3  /* IT_LANDMARK */
#define LP_ASSET_TYPE_GESTURE  21 /* gesture asset type (InventoryItem) */

/* Gesture v2 format facts (core/scene/Gesture.kt): version line
 * must read 2; step types are Animation 0 / Sound 1 / Chat 2 /
 * Wait 3 / EOF 4. Wait flags: bit0 wait-for-time, bit1
 * wait-for-animation. The for-animation wait is capped at
 * 30_000 ms (F60.1) — a gesture animation the sim never
 * re-signals as ended must not hang the gesture forever. */
#define LP_GESTURE_FORMAT_VERSION 2
#define LP_GESTURE_STEP_ANIMATION 0
#define LP_GESTURE_STEP_SOUND     1
#define LP_GESTURE_STEP_CHAT      2
#define LP_GESTURE_STEP_WAIT      3
#define LP_GESTURE_STEP_EOF       4
#define LP_GESTURE_WAIT_FOR_TIME       0x01
#define LP_GESTURE_WAIT_FOR_ANIMATION  0x02
#define LP_GESTURE_WAIT_CAP_MS         30000L
#define LP_GESTURE_WAIT_POLL_MS        100L

/* TextModeSettings — mirrors core/mode/TextModeSettings.kt
 * exactly: ONE field. Viewer default no_asset_fetch=false
 * (assets fetch). The per-account file format is
 * `# linkpoint-text-mode-settings v1` + `no_asset_fetch=<bool>`;
 * parse is tolerant (blank lines, `#` comments and unknown keys
 * ignored; a missing or unparseable value fails safe to its
 * default — a corrupt file can never silently blind the client). */
typedef struct LpTextModeSettings {
    int32_t no_asset_fetch;  /* 1 = skip every scene-asset download */
} LpTextModeSettings;

/* LpGrabSurface — mirrors Messages.GrabSurfaceInfo exactly: one
 * entry per grab (UVCoord / STCoord / FaceIndex S32 / Position /
 * Normal / Binormal, all LLVector3 except the face), region-space.
 * The all-zero entry with face 0 is GrabSurfaceInfo.ZERO — the
 * no-pick click, exactly libomv's ClickObject(localID). A NULL
 * surface pointer sends zero entries, which the template's
 * Variable block also allows. */
typedef struct LpGrabSurface {
    float uv_coord[3];
    float st_coord[3];
    int32_t face_index;      /* prim face picked; 0 when no pick */
    float position[3];
    float normal[3];
    float binormal[3];
} LpGrabSurface;

/* One landmark, as the text shell lists it (ViewerSession.landmarks():
 * the Landmarks folder's items, from inventory state — empty until
 * the shell fetches inventory). id is the inventory item id;
 * asset_id is the landmark asset id ("" when the item carries none
 * yet — the created item's id is sim-assigned and arrives via
 * UpdateCreateInventoryItem / the folder's next fetch, never
 * invented by the shell). */
typedef struct LpLandmark {
    char id[64];
    char name[256];
    char description[512];
    char asset_id[64];
} LpLandmark;

/*
 * lp_text_mode_get_settings / lp_text_mode_set_settings — read /
 * replace the text-mode settings (ViewerSession.textModeSettings /
 * updateTextModeSettings; the shell persists them per account, the
 * core owns the shape and the defaults). Returns 0 on success,
 * non-zero with "base_not_linked" until the export lands.
 * Settings live in ~/.config/linkpoint/ on the Linux shell (XDG),
 * in the `# linkpoint-text-mode-settings v1` file format — never
 * beside the binary. The shell must write the file the core
 * serializes; a corrupt file fails safe in core (assets fetch).
 */
int lp_text_mode_get_settings(LpTextModeSettings* out);
int lp_text_mode_set_settings(const LpTextModeSettings* settings);

/*
 * lp_text_mode_no_asset_fetch — the gate state, read-only (the
 * fetchers' `enabled` lambdas read !_textModeSettings.value.
 * noAssetFetch live). Returns 1 while the gate is on (no scene-
 * asset download is made anywhere), 0 while assets fetch, -1
 * when the base is not linked. The shell's text-mode toggle and
 * its "downloads gated" status strip read this, never a cached
 * copy — the setting can change mid-session and the fetchers
 * follow it at once. D60.4: this gates DOWNLOADS only; nearby
 * keeps flowing.
 */
int lp_text_mode_no_asset_fetch(void);

/*
 * lp_touch_object — touch an object (ViewerSession.touchObject:
 * ObjectGrab + ObjectDeGrab, the libomv ClickObject shape — a
 * grab with the given surface, then the matching de-grab 50 ms
 * later, both on the live circuit; the default surface is one
 * zeroed entry). Fire-and-forget. `surface` may be NULL (zero
 * entries). Returns 0 when the touch was queued, non-zero until
 * the export lands. The 50 ms gap is base-internal — the shell
 * never re-times it.
 */
int lp_touch_object(int64_t local_id, const LpGrabSurface* surface);

/*
 * lp_grab_object — grab an object and hold it (ViewerSession.
 * grabObject, ObjectGrab Low 117). `grab_offset` is the
 * region-space offset from the object's position to the grab
 * point (NULL = zero — a plain grab). The grab is held until
 * lp_release_grab; drag updates go through
 * lp_move_grabbed_object. Returns 0 when sent, non-zero until
 * the export lands.
 */
int lp_grab_object(int64_t local_id, const float grab_offset[3],
                   const LpGrabSurface* surface);

/*
 * lp_move_grabbed_object — move a grabbed object (ViewerSession.
 * moveGrabbedObject, ObjectGrabUpdate Low 118). Takes the
 * object's FULL id (per the template — the shell resolves the
 * local id via SceneStore), the initial grab offset, the current
 * grab position, and milliseconds since the last update (the sim
 * caps it at 100). Returns 0 when sent, non-zero until the
 * export lands.
 */
int lp_move_grabbed_object(const char* object_id,
                           const float grab_offset_initial[3],
                           const float grab_position[3],
                           int64_t time_since_last_ms,
                           const LpGrabSurface* surface);

/*
 * lp_release_grab — release a grabbed object (ViewerSession.
 * releaseGrab, ObjectDeGrab Low 119). The same surface that went
 * out with the grab goes out here (libomv sends the identical
 * entry in both packets). Returns 0 when sent, non-zero until
 * the export lands.
 */
int lp_release_grab(int64_t local_id, const LpGrabSurface* surface);

/*
 * lp_landmarks_folder_id — the Landmarks system folder's id
 * (ViewerSession.landmarksFolderId: the folder whose typeDefault
 * is FT_LANDMARK = 3), or failure when inventory does not know
 * it yet. Fills `buf` (NUL-terminated UUID string); returns 0
 * on success, non-zero when the folder is unknown / base not
 * linked. The shell fetches inventory first.
 */
int lp_landmarks_folder_id(char* buf, size_t buf_len);

/*
 * lp_create_landmark — create a landmark at the agent's current
 * position (ViewerSession.createLandmark, CreateInventoryItem
 * Low 305 with Type = AT_LANDMARK 3, InvType = IT_LANDMARK 3,
 * into the Landmarks folder, TransactionID all-zero, next-owner
 * mask 0x7FFFFFFF). The simulator builds the landmark asset from
 * where the agent stands (Lumiya's DoCreateNewLandmark), so no
 * asset data and no position are sent. Returns 1 when sent, 0
 * when not sent (folder unknown — fetch inventory first — or
 * blank name), -1 when the base is not linked. The created
 * item's id is sim-assigned and arrives via
 * UpdateCreateInventoryItem / the folder's next fetch.
 */
int lp_create_landmark(const char* name, const char* description);

/*
 * lp_landmarks_count — how many landmarks the Landmarks folder
 * holds (ViewerSession.landmarks(): the folder's items, from
 * inventory state). Returns the count (>= 0), or -1 when the
 * folder is unknown / base not linked. Empty until the shell
 * fetches inventory.
 */
int lp_landmarks_count(void);

/*
 * lp_landmark_at — the landmark at `index` (0-based, in
 * landmarks() order). Fills `out`; returns 0 on success,
 * non-zero when the index is out of range / folder unknown /
 * base not linked.
 */
int lp_landmark_at(int32_t index, LpLandmark* out);

/*
 * lp_teleport_to_landmark — teleport to a landmark by its
 * inventory item id (ViewerSession.teleportToLandmark,
 * TeleportLandmarkRequest Low 65). Returns 0 when sent,
 * non-zero until the export lands.
 */
int lp_teleport_to_landmark(const char* landmark_id);

/*
 * lp_start_animation / lp_stop_animation — start / stop an
 * animation on our own avatar (ViewerSession.startAnimation /
 * stopAnimation, AgentAnimation High 5: one AnimationList entry
 * per (animation, start) toggle, 0-byte TypeData block). The
 * animation is remembered by the session so
 * lp_stop_all_animations can stop it later. Returns 0 when
 * sent, non-zero until the export lands.
 */
int lp_start_animation(const char* anim_id);
int lp_stop_animation(const char* anim_id);

/*
 * lp_stop_all_animations — stop every animation on our own
 * avatar (ViewerSession.stopAllAnimations, Radegast's "stop
 * all animations"): one batched AgentAnimation with an off
 * toggle for each animation the session started, each AO
 * animation currently playing, and each animation the sim last
 * signaled. A pulse, not an AO disable — the AO engine
 * re-asserts its animations on the next motion signal. Returns
 * 0 when sent, non-zero until the export lands; no-op (still 0)
 * when nothing is playing.
 */
int lp_stop_all_animations(void);

/*
 * lp_play_gesture — play a gesture by its inventory item id
 * (ViewerSession.playGesture): resolves the item to its asset
 * id, fetches the v2 asset through the ViewerAsset cap, and
 * plays it in the session scope. Returns 1 when playback
 * started, 0 when it did not (item not in the loaded inventory,
 * no asset id, fetch cannot start — no-asset-fetch is on, or no
 * ViewerAsset cap yet), -1 when the base is not linked. A fetch
 * failure is reported the same way (via the session notices);
 * the play itself runs asynchronously. With the gate on, a
 * gesture cannot play — the fetch is refused before any request
 * is made — and the shell must say so, not silently no-op.
 */
int lp_play_gesture(const char* item_id);

/*
 * lp_play_gesture_asset — play a gesture by its asset id
 * (ViewerSession.playGestureAsset): fetches the v2 asset and
 * plays it in the session scope. Same return contract as
 * lp_play_gesture. Returns 0 when the fetch cannot start
 * (no-asset-fetch is on, or no ViewerAsset cap yet).
 */
int lp_play_gesture_asset(const char* asset_id);

/*
 * ---- GPU texture memory eviction (design §6) ---------------------
 * Mirrors the Android trunk landing (Kaleaon/Linkpoint-Android
 * remote main 158606e0, sessions 231/232/233, COMPLETE ~20:35 CST
 * Nov 30, 2026): core image/TextureEviction.kt + the GpuTextures
 * integration in app/.../world/GpuTextures.kt, verified
 * field-for-field against the local Android tree (local 1186656)
 * by direct read, Nov 30, 2026. Design §6 treatment in
 * ~/workspace/linkpoint-design-work/NEW-VERSION-DESIGN.md
 * (spec-capture browser-task:e1b3487a, pinned cf58687).
 *
 * THE VIEWER MECHANISM, CORRECTLY STATED (do not re-derive it
 * wrong): the official viewer does NOT evict whole textures
 * under pressure. It raises discard levels — mip shedding via
 * LLImageGL::scaleDown(), driven by virtual size / on-screen
 * state / sDesiredDiscardBias (llviewertexture.cpp:3035,
 * llviewertexturelist.cpp:901 at cf58687). Whole-texture
 * deletion exists ONLY as a lazy flush (refs <= 3,
 * lastReferenced > 30 s). llviewertexturemanager.cpp does NOT
 * exist at cf58687 (header-only static interface in
 * llviewertexture.h:619); setCachedRawImage does not exist at
 * cf58687. Last-used timestamps exist (LLImageGL::mLastBindTime,
 * LLViewerTexture::mLastReferencedTimer) but NO code path sorts
 * by them to evict — discard is driven by virtual size, boost
 * level, on-screen state and the bias.
 *
 * TRUNK DEVIATION, DELIBERATE AND RECORDED: the trunk uploads
 * each texture as one immutable Filament texture with its full
 * RGBA8 mip chain, so it has NO re-upload-at-lower-discard path.
 * The trunk policy is therefore whole-texture eviction under a
 * byte budget: on upload, if the projected total exceeds the
 * budget, evict least-recently-used textures not used this frame
 * until under budget. This contract mirrors the TRUNK policy,
 * not the viewer mechanism — there is deliberately NO
 * discard-level / mip-shedding symbol in this header. Do not
 * add one as if it were the same thing.
 *
 * Budget: the trunk default is 256 MiB (a trunk choice, NOT a
 * viewer value). The viewer formula is
 * RenderMaxVRAMBudget 0 = autodetect,
 * budget = max(1024, VRAM / 2) MB,
 * target = max(min(budget - 512, budget * 0.8), 768 MB)
 * (llviewertexture.cpp:483; MIN_VRAM_BUDGET = 768). The two
 * *_for helpers below are the pure viewer formula, so the shell
 * can show the viewer budget/target once VRAM is known; the
 * eviction itself runs against the trunk default until a Prefs
 * key makes the budget tunable (Android records the same
 * follow-up). LOD thresholds {0.03, 0.06, 0.24, 3.0} and
 * RenderVolumeLODFactor 1.0 belong to the LOD-policy chunk
 * (next, NOT this one) — no LOD symbol is declared here.
 *
 * Byte accounting is exact: a texture's GPU bytes are the sum
 * of its RGBA8 mip-level byte sizes (the trunk's
 * TextureData.levels are RGBA8, so this IS the viewer's
 * getMipBytes sum, not the viewer's x2 estimate).
 *
 * Policy rules (TextureEviction.selectVictims, pinned by the
 * Android TextureEvictionTest 12/12): victims oldest
 * lastUsedFrame first; a texture used this frame is NEVER
 * evicted; equal lastUsedFrame keeps insertion order (stable
 * sort), so the choice is deterministic; an empty list when
 * the projected total is already within budget; a single
 * texture larger than the whole budget is still admitted after
 * evicting every eligible entry (the viewer likewise never
 * refuses a texture — it only sheds mips).
 *
 * Store (GpuTextures): a per-frame counter (beginFrame clears
 * the used-this-frame set and bumps the frame), lastUsed /
 * bytes accounting per texture, evictFor on upload, and the
 * textureCount / textureBytesUsed diagnostics. Uploads are
 * gated at MAX_UPLOADS_PER_FRAME = 2 per frame on Android;
 * the same gate is the shell's Filament upload budget here.
 * The lazy-flush shape (pressure-independent 30 s
 * unreferenced eviction) is recorded as a follow-up, not built
 * in this chunk — it would re-fetch on re-entry and needs its
 * own call. Fetch priority by virtual size is NOT built (the
 * trunk fetcher has no per-face pixel area; the 2-concurrent
 * FIFO gate stands).
 */

/* Trunk default budget, 256 MiB (TextureEviction.
 * DEFAULT_BUDGET_BYTES). NOT a viewer value — see above. */
#define LP_TEXTURE_EVICTION_DEFAULT_BUDGET_BYTES (256LL * 1024 * 1024)
/* Viewer budget floor, MB (MIN_VRAM_BUDGET, llviewertexture.cpp:483). */
#define LP_TEXTURE_EVICTION_VIEWER_MIN_BUDGET_MB 768
/* RenderMaxVRAMBudget value meaning "autodetect". */
#define LP_TEXTURE_EVICTION_VIEWER_AUTODETECT 0
/* Uploads per frame (GpuTextures.MAX_UPLOADS_PER_FRAME). */
#define LP_TEXTURE_EVICTION_MAX_UPLOADS_PER_FRAME 2

/* One uploaded texture as the eviction policy sees it
 * (TextureEviction.Entry). `id` is the texture UUID as a
 * 36-char string + NUL. `bytes` is the exact mip-chain sum
 * (lp_texture_eviction_gpu_bytes). `last_used_frame` is the
 * frame the texture was last bound / used. */
typedef struct LpTextureEntry {
    char id[37];
    int64_t bytes;
    int64_t last_used_frame;
} LpTextureEntry;

/*
 * lp_texture_eviction_gpu_bytes — exact GPU bytes of an
 * uploaded texture: the sum of its RGBA8 mip-level byte sizes
 * (TextureEviction.gpuBytes: data.levels.sumOf { size }).
 * `level_sizes` holds one byte count per mip level, base
 * level first. Returns the sum (>= 0), or -1 on bad arguments
 * (NULL sizes with a positive count, a negative level size, a
 * negative count). An empty level list sums to 0.
 */
int64_t lp_texture_eviction_gpu_bytes(const int64_t* level_sizes,
                                      int32_t level_count);

/*
 * lp_texture_eviction_budget_for — the viewer's budget formula
 * (LLViewerTexture::updateClass, llviewertexture.cpp:483):
 * budget = (max_vram_budget_mb == 0
 *             ? max(1024, vram_mb / 2)
 *             : max_vram_budget_mb), in MB. `vram_mb` is the
 * GPU's VRAM as reported by the driver (gGLManager.mVRAM);
 * `max_vram_budget_mb` is RenderMaxVRAMBudget (0 = autodetect).
 * Returns the budget in MB, or -1 on a negative argument.
 * The trunk eviction itself runs against
 * LP_TEXTURE_EVICTION_DEFAULT_BUDGET_BYTES until the budget is
 * made tunable; this helper exists so the shell can show the
 * viewer budget once VRAM is known.
 */
int64_t lp_texture_eviction_budget_for(int64_t vram_mb,
                                       int64_t max_vram_budget_mb);

/*
 * lp_texture_eviction_target_for — the viewer's eviction
 * target (llviewertexture.cpp:483):
 * target = max(min(budget_mb - 512, budget_mb * 0.8), 768),
 * in MB. Returns the target in MB, or -1 on a non-positive
 * budget.
 */
int64_t lp_texture_eviction_target_for(int64_t budget_mb);

/*
 * lp_texture_eviction_select_victims — the pure eviction
 * policy (TextureEviction.selectVictims): the texture ids to
 * evict, oldest lastUsedFrame first, so that admitting
 * `incoming_bytes` keeps the total at or under
 * `budget_bytes`. `entries` are the currently held textures;
 * `used_this_frame` is the set of texture ids used this frame
 * (UUID strings) — those are NEVER returned, even when the
 * incoming texture alone exceeds the budget. `victims_out`
 * receives up to `victims_capacity` ids (36-char + NUL each);
 * `*out_count` is the number of victims chosen. Returns 0 on
 * success, non-zero on bad arguments / base not linked.
 * Returns an empty victim list when the projected total
 * (sum of entry bytes + incoming) is already within budget.
 * When the incoming texture alone exceeds the budget, every
 * eligible entry is returned and the caller still admits the
 * incoming texture. Equal lastUsedFrame keeps insertion order.
 */
int32_t lp_texture_eviction_select_victims(
    const LpTextureEntry* entries, int32_t entry_count,
    int64_t incoming_bytes, int64_t budget_bytes,
    const char* const* used_this_frame, int32_t used_count,
    char (*victims_out)[37], int32_t victims_capacity,
    int32_t* out_count);

/*
 * lp_texture_eviction_begin_frame — the per-frame tick
 * (GpuTextures.beginFrame): clears the used-this-frame set
 * and bumps the frame counter. Returns the new frame number
 * (>= 1), or -1 when the base is not linked.
 */
int64_t lp_texture_eviction_begin_frame(void);

/*
 * lp_texture_eviction_note_upload — record an uploaded
 * texture in the store (GpuTextures.get, upload path):
 * lastUsed = current frame, marked used-this-frame, bytes
 * added to the store total. Call AFTER
 * lp_texture_eviction_evict_for_upload made room. Returns 0
 * on success, non-zero until the export lands.
 */
int lp_texture_eviction_note_upload(const char* texture_id,
                                    int64_t bytes);

/*
 * lp_texture_eviction_mark_used — record a texture hit
 * (GpuTextures.get, cache-hit path): lastUsed = current
 * frame, marked used-this-frame. Returns 0 on success,
 * non-zero until the export lands.
 */
int lp_texture_eviction_mark_used(const char* texture_id);

/*
 * lp_texture_eviction_evict_for_upload — evict
 * least-recently-used textures not used this frame until
 * admitting `incoming_bytes` fits within the trunk default
 * budget (GpuTextures.evictFor, which passes
 * DEFAULT_BUDGET_BYTES). Returns the number of textures
 * evicted (>= 0), or -1 when the base is not linked.
 */
int lp_texture_eviction_evict_for_upload(int64_t incoming_bytes);

/*
 * lp_texture_count — uploaded textures currently held, for
 * diagnostics (GpuTextures.textureCount). Returns the count
 * (>= 0), or -1 when unknown / base not linked.
 */
int lp_texture_count(void);

/*
 * lp_texture_bytes_used — exact GPU bytes currently held
 * (sum of the uploaded mip chains;
 * GpuTextures.textureBytesUsed). Returns the byte count
 * (>= 0), or -1 when unknown / base not linked.
 */
int64_t lp_texture_bytes_used(void);

/* Deliberately NOT declared in this section:
 * - no discard-level / mip-shedding symbol (LLImageGL::scaleDown
 *   equivalent): the trunk has no re-upload-at-lower-discard
 *   path; whole-texture eviction is the recorded deviation.
 * - no LOD symbol (selectMeshLod / getDetailFromTan thresholds):
 *   the LOD-policy chunk, next, not this one.
 * - no lazy-flush symbol (30 s unreferenced eviction): a
 *   follow-up with its own call; it re-fetches on re-entry.
 * - no fetch-priority-by-virtual-size symbol: the trunk
 *   fetcher has no per-face pixel area. */

/* ---- Camera presets + LEAP-style camera API (U-61, design §14) ---- */
/*
 * Contract for the base's U-61 camera surface, landed in
 * linkpoint-base main fe95aaba (Nov 30, 2026, 20:45 CST; local
 * c32d129, tree 9e63fb91; landing record
 * docs/WORK-QUEUE.md :2145-2190; suite 1189 -> 1218, +29:
 * CameraTest 20 + CameraSessionTest 9; konanc linux_x64 clean;
 * live leg LIVE-LEG-OK vs the local OpenSim). Source of truth
 * (read-only, do not modify base-seed — the local base-seed
 * clone is STALE at the a117d74 claim, so this contract was
 * pinned field-for-field against remote main fe95aaba via the
 * GitHub API + raw reads of Camera.kt, LeapCamera.kt,
 * ViewerSession.kt :2097-2210 and ViewerMode.kt):
 *   core/scene/Camera.kt — CameraMode (ThirdPerson / Mouselook /
 *     Flycam / Orbit), CameraState (position, rotation quaternion,
 *     focus, fovRadians, mode; lookAt maps +X onto the focus
 *     direction, up (0,0,1) unless near-vertical), CameraPreset
 *     (name, cameraOffset, focusOffset, fovRadians, offsetScale,
 *     zoomFraction; resolve = the viewer's third-person math),
 *     CameraPresetSettings (activeName, customs; serialize /
 *     parse the `# linkpoint-camera-presets v1` file format)
 *   core/scene/LeapCamera.kt — LeapCameraApi (API_NAME "LLAgent",
 *     OP_GET_CAMERA "getCamera", getCameraReply / dispatch)
 *   core/ViewerSession.kt — cameraPresetSettings / cameraState
 *     StateFlows, updateCameraPresetSettings,
 *     loadCameraPresetSettings, cameraPresetSettingsText,
 *     applyCameraPreset, saveCameraPreset, deleteCameraPreset,
 *     resetCameraPresets, updateCameraState, leapCameraReply,
 *     dispatchLeapCamera
 *   core/mode/ViewerMode.kt — CameraOffset (x = forward axis,
 *     negative = behind), first-person default D56.4 (mouselook
 *     is a mode; avatar visibility follows
 *     ViewerMode.firstPersonAvatarVisible)
 *
 * The six pinned presets (CameraPreset.BUILT_INS) — the values
 * are verbatim from the official viewer preset files at
 * cf586871 (Front/Rear/Side.xml) and Penny Patton's
 * over-the-shoulder table (Inara tutorial), and nothing else:
 *   Front View  cam ( 2.2, 0.0, 0.0)  focus (0.0, 0.0, 0.0)
 *   Rear View   cam (-3.0, 0.0, 0.75) focus (1.0, 0.0, 1.0)
 *   Side View   cam (-1.0, 0.7, 0.5)  focus (1.5, 0.7, 1.0)
 *   Over the Shoulder — Left   cam (-2.0,  0.4, -0.2) focus (0.9,  0.7, 0.2), scale 1.5
 *   Over the Shoulder — Centre cam (-2.0,  0.0, -0.2) focus (0.9,  0.0, 0.2), scale 1.5
 *   Over the Shoulder — Right  cam (-2.0, -0.4, -0.2) focus (0.9, -0.7, 0.2), scale 1.5
 *   (Penny Patton offsets are the stored values; the 1.5 scale
 *   lives in offsetScale, not baked into the offsets.)
 * All six share the defaults: fov 1.047197551 rad (60°, the
 * official CameraAngle), zoomFraction 0.90322577953338623 (the
 * preset-file value — the survey's 0.9 is the rounded settings
 * default, NOT the file value), offsetScale 1.0 except the three
 * Penny Patton presets at 1.5. Default active preset "Rear View"
 * (the file-level PresetCameraActive "Default" is a leftover).
 *
 * Resolve math (official viewer 26.5.1, llagentcamera.cpp,
 * calcCameraPositionTargetGlobal): focus = avatar root position
 * + rotated focus offset (UNSCALED — no scale key exists for the
 * focus offset); camera = focus + rotated camera offset x
 * zoomFraction x offsetScale; the camera looks at the focus
 * (CameraState.lookAt). CameraOffset x = forward axis, negative
 * = behind the avatar.
 *
 * Settings format (core owns the format, the SHELL owns the
 * file — D56.5/D60.4 pattern): per-account, lives in
 * ~/.config/linkpoint/ on the Linux shell, never beside the
 * binary:
 *   # linkpoint-camera-presets v1
 *   active=<name>
 *   [preset "<name>"]
 *   camera_offset=x,y,z
 *   focus_offset=x,y,z
 *   fov=<radians>
 *   offset_scale=<float>
 *   zoom_fraction=<float>
 * Parse is tolerant and fails safe: blank lines, `#` comments
 * and unknown keys ignored; a missing/unparseable value falls
 * back to its default; an unknown active name falls back to
 * "Rear View"; a custom block with a blank name is dropped.
 * A custom may share a built-in's name — that REPLACES the
 * built-in (the official Save floater permits it); reset
 * restores the built-ins and drops the customs. Built-ins
 * cannot be deleted, only replaced and reset.
 *
 * LEAP read-out (official viewer 26.5.1, llagentlistener.cpp):
 * LLAgent/getCamera requires a ["reply"] pump name and replies
 * with position [x,y,z], rotation [x,y,z,w], fov (radians),
 * focus_position [x,y,z] — all in agent coordinates. getCamera
 * exists at cf586871 too (3 hits in llagentlistener.cpp) — it
 * is NOT 26.5-new in code; 26.5's note announced it. The op
 * lives in LLAgentListener, not llleaplistener.cpp (zero camera
 * ops there at cf586871 and at 26.5.1).
 *
 * Known delta, do not "fix" it: the viewer's live camera adds
 * mThirdPersonHeadOffset on top of the frame centre; the core
 * does not model it (resolve starts from the avatar root
 * position) — the shell refines with head height.
 *
 * Deliberately NOT declared:
 *   - No LEAP transport symbol. The LEAP transport (child
 *     process, stdin/stdout LLSD pumps, the `reply` pump name
 *     from the request) does NOT exist in core — LeapCameraApi
 *     is the compatibility read-out surface only; the caller
 *     routes the reply to the request's `reply` pump. There is
 *     no transport for the shell to call.
 *   - No Kokua extra presets. Kokua's five extra presets
 *     (Left / Right / Top / FPS / Nearer) are UNPINNED — 6+
 *     failed pin attempts, no values exist in any tree the base
 *     session could reach. Their values are never invented and
 *     no symbol for them is declared here.
 *   - No orbit-controller symbol. Orbit is U-66's job
 *     (CameraMode.Orbit exists as a mode value only); the live
 *     camera drive below is the shell-owned mouselook / flycam /
 *     orbit / focus path, not a controller.
 *   - No follow-cam symbols. setCameraParams /
 *     removeCameraParams (follow-cam, permission-gated in LSL
 *     terms) are not in this chunk.
 *   - No CameraOffsetBuild / AvatarSitRotation / TrackFocusObject
 *     symbols. CameraOffsetBuild (-6, 0, 6) is a global
 *     build-mode offset identical in all three preset files,
 *     not a per-preset value; AvatarSitRotation is the identity
 *     quaternion in all three; TrackFocusObject is 1 in all
 *     three. None of those are in CameraPreset.
 *
 * STATUS (Nov 30, 2026): same as the login/animesh/E-1/macro/
 * E-3/voice/U-60/eviction surfaces — the base does NOT yet
 * export these symbols. These declarations are the TARGET
 * CONTRACT the base-side export must satisfy.
 */

/* The six pinned presets, in BUILT_INS order (3 official + 3
 * Penny Patton). */
#define LP_CAMERA_PRESET_COUNT 6
#define LP_CAMERA_PRESET_FRONT  0
#define LP_CAMERA_PRESET_REAR   1
#define LP_CAMERA_PRESET_SIDE   2
#define LP_CAMERA_PRESET_OVER_SHOULDER_LEFT   3
#define LP_CAMERA_PRESET_OVER_SHOULDER_CENTRE 4
#define LP_CAMERA_PRESET_OVER_SHOULDER_RIGHT  5

/* Official CameraAngle — 60 degrees in radians (F32 value from
 * the preset files). */
#define LP_CAMERA_DEFAULT_FOV_RADIANS 1.047197551f
/* Official CameraOffsetScale default. */
#define LP_CAMERA_DEFAULT_OFFSET_SCALE 1.0f
/* Official CameraZoomFraction from the preset files (NOT the
 * rounded 0.9 settings default). */
#define LP_CAMERA_DEFAULT_ZOOM_FRACTION 0.90322577953338623f
/* The default active preset (official PresetCameraActive
 * default; the files' "Default" is a leftover). */
#define LP_CAMERA_DEFAULT_ACTIVE_NAME "Rear View"
/* The per-account settings file format (core owns the format,
 * the shell owns the file). */
#define LP_CAMERA_PRESETS_FILE_FORMAT "# linkpoint-camera-presets v1"
/* The LEAP event-API name and op (llagentlistener.cpp). */
#define LP_CAMERA_LEAP_API_NAME "LLAgent"
#define LP_CAMERA_LEAP_OP_GET_CAMERA "getCamera"

/* Camera mode — mirrors CameraMode. Mouselook is a mode, not a
 * preset (D56.4); Orbit exists as a mode value only — its
 * controller is U-66's job. */
typedef enum LpCameraMode {
    LP_CAMERA_THIRD_PERSON = 0,
    LP_CAMERA_MOUSELOOK = 1,
    LP_CAMERA_FLYCAM = 2,
    LP_CAMERA_ORBIT = 3
} LpCameraMode;

/* One camera preset — mirrors CameraPreset exactly. Offsets are
 * in the avatar's frame: x = forward (negative = behind),
 * y = side (positive = left), z = up. focus_offset is
 * UNSCALED by offset_scale / zoom_fraction on resolve. */
typedef struct LpCameraPreset {
    char name[128];           /* e.g. "Rear View" */
    float camera_offset[3];   /* camera offset, avatar frame */
    float focus_offset[3];    /* focus offset, avatar frame, unscaled */
    float fov_radians;        /* default LP_CAMERA_DEFAULT_FOV_RADIANS */
    float offset_scale;       /* default 1.0; Penny Patton presets 1.5 */
    float zoom_fraction;      /* default LP_CAMERA_DEFAULT_ZOOM_FRACTION */
} LpCameraPreset;

/* The camera's state of record — mirrors CameraState. Position
 * and focus are in agent (region) coordinates; rotation maps
 * +X (the view forward axis) onto the focus direction. */
typedef struct LpCameraState {
    float position[3];
    float rotation[4];  /* quaternion [x, y, z, w] */
    float focus[3];
    float fov_radians;
    int32_t mode;       /* LpCameraMode */
} LpCameraState;

/* The LEAP getCamera reply — mirrors LeapCameraApi.getCameraReply
 * exactly: position, rotation [x,y,z,w], fov (radians),
 * focus_position — all in agent coordinates. */
typedef struct LpCameraGetCameraReply {
    float position[3];
    float rotation[4];  /* quaternion [x, y, z, w] */
    float fov_radians;
    float focus_position[3];
} LpCameraGetCameraReply;

/* Camera preset settings — mirrors CameraPresetSettings. The
 * active preset is stored by name; `custom_count` is the number
 * of custom presets in `customs` (0 = none). A custom may share
 * a built-in's name (it replaces it); reset drops all customs.
 * The settings are a per-account preference — NOT cleared on
 * connect/disconnect. */
typedef struct LpCameraPresetSettings {
    char active_name[128];    /* default "Rear View" */
    LpCameraPreset customs[64];
    int32_t custom_count;
} LpCameraPresetSettings;

/*
 * lp_camera_builtin_preset — one of the six pinned built-ins by
 * index (LP_CAMERA_PRESET_* above), in BUILT_INS order. Returns
 * 0 on success and fills `out`; non-zero on an out-of-range
 * index. The values are compile-time constants of this contract
 * (pinned from the viewer preset files / Penny Patton table),
 * so the stub answers them honestly — this is the ONE call in
 * this section that succeeds against the stub, because the
 * values live in the contract, not in the base. The harness
 * checks all six against the pinned values.
 */
int lp_camera_builtin_preset(int32_t index, LpCameraPreset* out);

/*
 * lp_camera_preset_resolve — resolve a preset into a camera
 * state for an avatar at avatar_xyz facing avatar_rotation
 * (quaternion [x,y,z,w]; the viewer's third-person math:
 * focus = avatar position + rotated focus offset, unscaled;
 * camera = focus + rotated camera offset x zoomFraction x
 * offsetScale; the camera looks at the focus). Returns 0 on
 * success and fills `out` (mode ThirdPerson); non-zero on a
 * bad argument / base not linked. The shell refines the result
 * with head height — the core does not model
 * mThirdPersonHeadOffset. Against the stub this returns 1
 * (the resolve math lives in core, not in the contract).
 */
int lp_camera_preset_resolve(const LpCameraPreset* preset,
                             const float avatar_xyz[3],
                             const float avatar_rotation[4],
                             LpCameraState* out);

/*
 * lp_camera_get_settings / lp_camera_set_settings — read /
 * replace the camera preset settings
 * (ViewerSession.cameraPresetSettings /
 * updateCameraPresetSettings; the shell persists them
 * per-account in ~/.config/linkpoint/ in the
 * `# linkpoint-camera-presets v1` format, the core owns the
 * shape and the defaults). Returns 0 on success, non-zero
 * with "base_not_linked" until the export lands.
 */
int lp_camera_get_settings(LpCameraPresetSettings* out);
int lp_camera_set_settings(const LpCameraPresetSettings* settings);

/*
 * lp_camera_settings_text — serialize the current settings for
 * the shell's per-account file (ViewerSession.
 * cameraPresetSettingsText). Fills `out` (NUL-terminated);
 * returns 0 on success, non-zero when the buffer is too small
 * or until the export lands.
 */
int lp_camera_settings_text(char* out, size_t out_len);

/*
 * lp_camera_load_settings_text — load settings from the
 * shell's per-account file text (ViewerSession.
 * loadCameraPresetSettings; NULL/blank text = defaults; the
 * tolerant fail-safe parse lives in core). Returns 0 on
 * success, non-zero until the export lands.
 */
int lp_camera_load_settings_text(const char* text);

/*
 * lp_camera_apply_preset — apply the preset named `name`
 * (ViewerSession.applyCameraPreset: custom override first,
 * then built-in, then Rear View; resolves the camera at the
 * avatar and makes the preset active). Returns 1 when applied,
 * 0 when no preset of that name exists (plus a ViewerNotice
 * in the session), -1 when the base is not linked.
 */
int lp_camera_apply_preset(const char* name);

/*
 * lp_camera_save_preset — store a custom preset
 * (ViewerSession.saveCameraPreset; a custom sharing a
 * built-in's name replaces it). Returns 1 when stored, 0
 * when the preset has a blank name (plus a ViewerNotice),
 * -1 when the base is not linked.
 */
int lp_camera_save_preset(const LpCameraPreset* preset);

/*
 * lp_camera_delete_preset — drop a custom preset by name
 * (ViewerSession.deleteCameraPreset; built-ins are
 * unaffected — returns 0 plus a notice for a built-in name;
 * deleting the active custom falls back to "Rear View").
 * Returns 1 when a custom was dropped, 0 when nothing was
 * dropped (unknown name, or a built-in), -1 when the base is
 * not linked.
 */
int lp_camera_delete_preset(const char* name);

/*
 * lp_camera_reset_presets — restore the defaults
 * (ViewerSession.resetCameraPresets: Rear View active, no
 * customs; re-resolves the camera at the avatar). Returns 0
 * on success, non-zero until the export lands.
 */
int lp_camera_reset_presets(void);

/*
 * lp_camera_get_state — the camera's state of record
 * (ViewerSession.cameraState; cleared to the default Rear
 * View state on disconnect). Returns 0 on success and fills
 * `out`; non-zero until the export lands.
 */
int lp_camera_get_state(LpCameraState* out);

/*
 * lp_camera_update_state — replace the live camera state
 * (ViewerSession.updateCameraState; the shell drives this for
 * mouselook / flycam / orbit / focus changes — the shell owns
 * the live camera, the core holds the state of record for LEAP
 * + consumers). Returns 0 on success, non-zero until the
 * export lands.
 */
int lp_camera_update_state(const LpCameraState* state);

/*
 * lp_camera_get_camera — the LEAP getCamera read-out for the
 * current camera state (ViewerSession.leapCameraReply /
 * LeapCameraApi.getCameraReply): position, rotation [x,y,z,w],
 * fov (radians), focus_position — agent coordinates. Returns
 * 0 on success and fills `out`; non-zero until the export
 * lands. There is NO transport behind this call: the LEAP
 * transport (child process, stdin/stdout LLSD pumps, the
 * `reply` pump name) does not exist in core, so the shell
 * routes the reply itself if it ever speaks LEAP.
 */
int lp_camera_get_camera(LpCameraGetCameraReply* out);

/*
 * lp_camera_dispatch_leap — dispatch a LEAP-style camera
 * request over the current state (ViewerSession.
 * dispatchLeapCamera / LeapCameraApi.dispatch): returns 1 and
 * fills `out` when api is "LLAgent" and op is "getCamera",
 * 0 for any other API or op (the caller routes unknown ops
 * elsewhere), -1 when the base is not linked.
 */
int lp_camera_dispatch_leap(const char* api, const char* op,
                            LpCameraGetCameraReply* out);

/* ---- Camera floater + FoV slider (U-61 shell follow-up, mirror cycle 11) ---- */
/*
 * Contract for the camera-presets floater the Qt 6 shell shows
 * (design §14 U-61 follow-up; the control map is a TRANSLATION
 * of the Windows session-160 UI spec,
 * ~/workspace/goals/linkpoint-viewer-for-windows-continual-
 * development/hidden_files/u61-camera-presets-ui-spec.md,
 * into Linux parameters — never a copy of WinUI 3 controls).
 * The floater is a Qt 6 child window (non-modal, owned by the
 * session window, one instance), titled `CAMERA · PRESETS`
 * (no LCARS screen code — floaters are not one of the 22
 * numbered screens; whether floaters get a code family is a
 * Joe/design question, G13). Entry point: a CAMERA button in
 * the session window's header action row, live on the live
 * session only (disabled on the login window — no session, no
 * camera state of record). Closing the floater never touches
 * the camera state; closing the session window closes the
 * floater with it.
 *
 * The floater is a preset manager + pose readout. It does NOT
 * render: until the Filament 3D view exists (M3/B8.11), no
 * preset choice has a render effect — the sliders edit the
 * SELECTED preset's saved values and persist on SAVE; the
 * values take effect in M3. APPLY stays contract-only until
 * the B8.11 claim lands the apply call (see below).
 *
 * Selection vs active (the floater's help line, carried from
 * the Windows spec): `SELECT TO EDIT · APPLY MAKES IT
 * ACTIVE`. Selecting a preset loads its saved values into the
 * sliders for editing; it does NOT make it active. The ACTIVE
 * badge marks the preset named in the file's `active=` line.
 *
 * Sliders + Esc (Catznip snap, kept as edit-cancel): moving a
 * slider edits the SELECTED preset's unsaved values (the
 * DRAFT) in memory only. SAVE persists them (commit). Esc
 * discards the unsaved slider edits and snaps both sliders
 * back to the selected preset's saved values. Selecting
 * another preset also discards unsaved edits (no silent save,
 * no dirty-check dialog — the floater is a preset editor, not
 * a document).
 *
 * FoV per preset: the FoV slider edits only the selected
 * preset's `fov` (serialised as `fov=` in its block). The
 * displayed degrees are fovRadians x 180/pi, 1 decimal; the
 * stored value is the exact radian float (no degree-round-trip
 * loss — the slider writes radians, the label renders
 * degrees).
 *
 * Slider ranges are OPEN (O-U61-UI-3 / G15): the official /
 * Catznip slider ranges are not in the pinned sources. The
 * range is a SINGLE named constant below
 * (LP_CAMERA_FLOATER_SLIDER_RANGE_UNPINNED) — the Qt sliders
 * bind to the preset's values and must NOT invent bounds; the
 * follow-up pins the range from Catznip R13 or
 * `llfloatercamerapresets.cpp`.
 *
 * Persistence timing: the per-account file is written on SAVE
 * / DELETE / RESET only — never on slider movement, never on
 * selection. The shell loads the file at login (before the
 * session window opens) and re-reads it after every write it
 * performs. File write failure -> the status line shows the
 * OS error, the list keeps the last good state, no partial
 * write (write to a temp file + rename, the same atomic
 * pattern as the text-mode settings file). Parse failure of a
 * hand-edited file -> tolerant parse (cycle 9 contract); a
 * file the core's parser rejects outright loads as defaults
 * with a one-line status note naming the file.
 *
 * The per-account file (D56.5/D60.4 pattern, shell owns the
 * file, core owns the format): ~/.config/linkpoint/ on Linux
 * (XDG config home — $XDG_CONFIG_HOME/linkpoint when set),
 * one file per account, `# linkpoint-camera-presets v1`
 * format (cycle 9 contract). Linux file name:
 *   ~/.config/linkpoint/<normalized-account>/linkpoint-camera-presets.txt
 *
 * Pose readout (the LEAP answer shape): position [x,y,z],
 * rotation [x,y,z,w], fov (radians), focus_position [x,y,z]
 * — agent coordinates. Before any pose is published the
 * getter returns the DEFINED EMPTY FORM (all nulls) — the
 * floater shows `—` and never invents a pose. The readout is
 * READ-ONLY: it renders the pose the layer holds; the LEAP
 * line reads `LEAP getCamera — READ-ONLY · NO TRANSPORT`
 * until a transport exists.
 *
 * Modes: the mode row shows the current CameraMode from the
 * pose readout. Mode SWITCHING is contract-only until M3 (no
 * render effect without the 3D view); the switcher is disabled
 * with the honest line (`MOUSELOOK NEEDS THE 3D VIEW`,
 * `ORBIT IS U-66`). First-person default: D56.4 resolves the
 * dependency (mouselook is a mode; avatar visibility follows
 * ViewerMode.firstPersonAvatarVisible) — the login-default-mode
 * SETTING is still open (G1 / O-U61-UI-4); the floater never
 * assumes Mouselook on login.
 *
 * Base surface this floater drives: the U-61 core at remote
 * fe95aaba (tree 9e63fb91), re-pinned this cycle field-for-
 * field via the GitHub API + contents reads of
 * src/commonMain/kotlin/app/linkpoint/core/scene/Camera.kt
 * (379 lines: DEFAULT_FOV_RADIANS 1.047197551f,
 * DEFAULT_ZOOM_FRACTION 0.90322577953338623f,
 * DEFAULT_ACTIVE_NAME "Rear View", all six BUILT_INS values
 * identical to the cycle-9 contract) and LeapCamera.kt
 * (API_NAME "LLAgent", OP_GET_CAMERA "getCamera") and
 * ViewerSession.kt camera verbs (:2111-2205, same lines as
 * cycle 9) — NOT from the stale local base-seed clone.
 *
 * Deliberately NOT declared (floater):
 *   - No LEAP transport symbol (see cycle 9).
 *   - No numbers-only apply call
 *     (`lp_apply_camera_preset_values`, D-U61-UI-5 /
 *     O-U61-UI-1). The B8.11 claim decides (a) shell-side
 *     resolve vs (b) the layer numbers-only call; the
 *     floater's APPLY stays contract-only until the claim
 *     lands. The floater's COMMIT below is SAVE (file-side),
 *     not apply — no preset name crosses the C-ABI, ever
 *     (D-U61-UI-6).
 *   - No Kokua extra presets (UNPINNED, never invented).
 *   - No orbit-controller symbol (U-66).
 *   - No follow-cam symbols (setCameraParams /
 *     removeCameraParams).
 *   - No Filament / renderer symbol — the floater is a
 *     preset manager + readout, not a 3D view.
 *   - No smoothing / transition symbols
 *     (CameraPositionSmoothing / CameraFocusTransitionTime
 *     have no core home — G4).
 *   - No near/far control (no near/far value exists).
 *
 * STATUS (Nov 30, 2026): same as the cycle-9 camera surface
 * — the base does NOT yet export these symbols. These
 * declarations are the TARGET CONTRACT the base-side export
 * must satisfy.
 */

/* The slider range is OPEN — one named constant, not invented
 * bounds (O-U61-UI-3 / G15). The Qt sliders bind to the
 * preset's values; the follow-up pins min/max/step from
 * Catznip R13 or `llfloatercamerapresets.cpp`. */
#define LP_CAMERA_FLOATER_SLIDER_RANGE_UNPINNED 1
/* The pose JSON's defined empty form: returned before any pose
 * is published; the floater renders every row as `—`. */
#define LP_CAMERA_FLOATER_POSE_JSON_EMPTY \
    "{\"position\":null,\"rotation\":null,\"fov\":null,\"focus\":null,\"mode\":null}"
/* Mode strings for the pose JSON `mode` field (the claim's O3
 * decision — PROPOSED schema until the B8.11 claim pins it). */
#define LP_CAMERA_MODE_STRING_THIRD_PERSON "third_person"
#define LP_CAMERA_MODE_STRING_MOUSELOOK    "mouselook"
#define LP_CAMERA_MODE_STRING_FLYCAM       "flycam"
#define LP_CAMERA_MODE_STRING_ORBIT        "orbit"

/* The floater's state of record — the shell's preset editor.
 * `selected` holds the SELECTED preset's SAVED values (from
 * the per-account file, or the built-in table); `draft`
 * holds the values the sliders are currently editing;
 * `dirty` is 1 exactly when the draft differs from the
 * selected saved values in any editable field (zoomFraction
 * / fovRadians); `active_name` is the active preset's name
 * (the last applied one — the file's `active=` line). */
typedef struct LpCameraFloaterState {
    LpCameraPreset selected;  /* saved values of the selection */
    LpCameraPreset draft;     /* unsaved slider edits */
    int32_t dirty;            /* 1 = draft differs from selected */
    char active_name[128];    /* default "Rear View" */
} LpCameraFloaterState;

/*
 * lp_camera_floater_get_state — read the floater's state
 * (selected saved values + draft + dirty flag + active
 * name). Returns 0 on success and fills `out`; non-zero
 * until the export lands. Against the stub this returns 1
 * and echoes the Rear View defaults (selected == draft ==
 * the pinned Rear View preset, dirty 0, active "Rear View").
 */
int lp_camera_floater_get_state(LpCameraFloaterState* out);

/*
 * lp_camera_floater_select_preset — select a preset to edit
 * by name (custom override first, then built-in, then
 * "Rear View" — the same lookup as applyCameraPreset).
 * Loads the preset's SAVED values into both `selected` and
 * `draft` and clears `dirty`. Returns 1 when selected, 0
 * when no preset of that name exists, -1 when the base is
 * not linked. Selecting another preset discards unsaved
 * draft edits (no silent save).
 */
int lp_camera_floater_select_preset(const char* name);

/*
 * lp_camera_floater_set_draft_zoom /
 * lp_camera_floater_set_draft_fov — edit the DRAFT preset's
 * zoomFraction / fovRadians (the zoom + FoV sliders). Memory
 * only: nothing is written to the file and no render changes
 * until commit. Sets `dirty` to 1 when the new value differs
 * from the selected saved value. Returns 0 on success,
 * non-zero until the export lands.
 */
int lp_camera_floater_set_draft_zoom(float zoom_fraction);
int lp_camera_floater_set_draft_fov(float fov_radians);

/*
 * lp_camera_floater_set_draft_preset — replace the whole
 * DRAFT preset (the single call a future editor uses; the
 * sliders drive the two setters above). The draft's name
 * must match the selected preset's name — a draft under a
 * different name is refused (returns 0, no change). Returns
 * 1 when stored, 0 when refused, -1 when the base is not
 * linked.
 */
int lp_camera_floater_set_draft_preset(const LpCameraPreset* draft);

/*
 * lp_camera_floater_commit_draft — SAVE: persist the draft
 * as a custom preset under the selected preset's name
 * (lp_camera_save_preset semantics — a custom sharing a
 * built-in's name replaces it; the file is rewritten and
 * re-read). After a successful commit the draft equals the
 * selected saved values and `dirty` is 0. Returns 1 when
 * saved, 0 when the preset has a blank name (plus a
 * ViewerNotice), -1 when the base is not linked. This is
 * SAVE, not apply — APPLY stays contract-only until the
 * B8.11 claim lands the apply call (O-U61-UI-1).
 */
int lp_camera_floater_commit_draft(void);

/*
 * lp_camera_floater_discard_draft — Esc-cancel: discard the
 * unsaved slider edits and snap the draft back to the
 * selected preset's SAVED values; `dirty` becomes 0.
 * Nothing is written to the file. Returns 0 on success,
 * non-zero until the export lands.
 */
int lp_camera_floater_discard_draft(void);

/*
 * lp_camera_floater_pose_json — the current-pose readout as
 * JSON (the LEAP answer shape + the mode field, the claim's
 * O3 decision — PROPOSED schema until the B8.11 claim pins
 * it):
 *   {"position":[x,y,z],"rotation":[x,y,z,w],"fov":radians,
 *    "focus":[x,y,z],"mode":"third_person"}
 * all in agent coordinates; `mode` is one of
 * "third_person" | "mouselook" | "flycam" | "orbit". Before
 * any pose is published the getter fills `out` with the
 * DEFINED EMPTY FORM (LP_CAMERA_FLOATER_POSE_JSON_EMPTY —
 * all nulls) and the floater shows `—` on every row; it
 * never invents a pose. Fills `out` (NUL-terminated);
 * returns 0 on success, non-zero when the buffer is too
 * small or until the export lands. Against the stub this
 * returns 1 and fills the empty form.
 */
int lp_camera_floater_pose_json(char* out, size_t out_len);

/*
 * lp_camera_floater_get_mode — the current CameraMode from
 * the camera's state of record (LpCameraMode). Returns 0 on
 * success and fills `out`; non-zero until the export lands.
 * Against the stub this returns 1 and echoes ThirdPerson
 * (the default state's mode). First-person default: D56.4
 * (mouselook is a mode) — the login-default-mode SETTING is
 * still open (G1 / O-U61-UI-4); the getter never assumes
 * Mouselook on login.
 *
 * The LEAP getCamera read-out the floater displays is the
 * cycle-9 `lp_camera_get_camera` (read-only display of the
 * same reply — no new symbol; there is NO transport behind
 * it). The floater's LEAP line reads `LEAP getCamera —
 * READ-ONLY · NO TRANSPORT`.
 */
int lp_camera_floater_get_mode(int32_t* out);

/* ================================================================== *
 * Mesh LOD policy (design §6, Android sessions 234/235 — CLOSED
 * session 235, landed Linkpoint-Android remote main 122e8a05).
 * TARGET CONTRACT — the base exports no C ABI yet (no @CName
 * exports, no generated header, no .so), so this section is a
 * documented target contract the base-side export must satisfy;
 * it is NOT a live link. Never claim a mesh switches LOD on
 * approach until the real .so leg runs (see the harness).
 *
 * Source of truth: core/scene/MeshLod.kt (pure resolver),
 * core/scene/AssetFetcher.kt MeshFetcher (download-once /
 * decode-per-LOD), app/.../world/WorldRenderer.kt (LOD in the
 * draw signature, meshCache keyed by (asset, LOD)); pinned
 * from the official viewer at cf58687 (browser-task:e1b3487a,
 * session 231): LLVOVolume::calcLOD() (llvovolume.cpp:~1525-
 * 1670) tan formula + ll_round(tan_angle, 0.01f);
 * LLVolumeLODGroup::getDetailFromTan()
 * (indra/llmath/llvolumemgr.cpp:328) thresholds {0.03, 0.06,
 * 0.24, 3.0}; RenderVolumeLODFactor default 1.0
 * (settings.xml:10285-10294), clamped >= 0.01
 * (llappviewer.cpp:570); MAX_LOD_FACTOR unpinned — NO upper
 * clamp anywhere in this contract.
 *
 * NO HYSTERESIS: the same thresholds + 0.01 rounding apply
 * both directions; a level change applies as soon as the
 * detail changes (viewer-faithful; the only hysteresis-like
 * thing in the viewer is the 0.9/1.1 octree-bin rebinning,
 * which is NOT modelled here).
 *
 * The Qt 6 / Filament mesh-LOD switch is follow-up,
 * specified in docs/MESH-LOD-PARAMETERS.md, not built here.
 * ================================================================== */

/* Viewer detail levels (LLVolumeLODGroup detail 0..3). */
#define LP_MESH_LOD_LOWEST   0  /* tan <= 0.03 */
#define LP_MESH_LOD_LOW      1  /* tan <= 0.06 */
#define LP_MESH_LOD_MEDIUM   2  /* tan <= 0.24 */
#define LP_MESH_LOD_HIGHEST  3  /* tan > 0.24 */

/* getDetailFromTan thresholds (llvolumemgr.cpp:328):
 * 0.03, 2x, 8x, 100x BASE_THRESHOLD. NOTE: the 3.0 threshold
 * never binds — detail 3 is the else branch (tan > 0.24);
 * it is named here only so the pinned table is complete. */
#define LP_MESH_LOD_THRESHOLD_LOWEST   0.03f
#define LP_MESH_LOD_THRESHOLD_LOW      0.06f
#define LP_MESH_LOD_THRESHOLD_MEDIUM   0.24f
#define LP_MESH_LOD_THRESHOLD_HIGHEST  3.0f

/* RenderVolumeLODFactor (settings.xml:10294): default 1.0,
 * clamped >= 0.01 (llappviewer.cpp:570). No upper clamp —
 * MAX_LOD_FACTOR is unpinned. */
#define LP_MESH_LOD_FACTOR_DEFAULT  1.0f
#define LP_MESH_LOD_FACTOR_MIN      0.01f

/* LlMesh header keys, indexed by viewer detail (0 = lowest).
 * These are the exact keys LlMesh.decode takes as
 * preferredLod; a mesh asset carries all four LOD blocks. */
#define LP_MESH_LOD_NAME_LOWEST   "lowest_lod"
#define LP_MESH_LOD_NAME_LOW      "low_lod"
#define LP_MESH_LOD_NAME_MEDIUM   "medium_lod"
#define LP_MESH_LOD_NAME_HIGHEST  "high_lod"

/*
 * lp_mesh_lod_select_detail — the pure resolver
 * (MeshLod.selectDetail): the viewer detail (0 = lowest,
 * 3 = highest) for an object `distance` metres from the
 * camera with bounding-sphere `radius` metres, at the
 * given RenderVolumeLODFactor. Pure math, no base state:
 * the stub computes it and the harness checks the pinned
 * vectors against it.
 *   tan = round(lod_factor * radius / distance * 100) / 100
 *   (ll_round(tan_angle, 0.01f); the rounding moves the
 *   effective boundaries — e.g. tan 0.0345 rounds to 0.03,
 *   so detail 0 holds a little past the raw 0.03 threshold)
 *   tan <= 0.03 -> 0; <= 0.06 -> 1; <= 0.24 -> 2; else 3.
 * lod_factor below 0.01 is clamped to 0.01. Degenerate
 * inputs are safe, viewer-faithful: distance <= 0 or NaN
 * (camera inside the object) -> 3; radius <= 0 or NaN
 * (subtends nothing) -> 0.
 * Rounding ties: HALF-UP — the viewer's ll_round is
 * floor(x + 0.5), half away from zero (cycle 15 settled
 * this; the cycle-13/14 half-to-even rintf form was the
 * Kotlin round() shape, not the viewer's). Pinned tie
 * vectors (float-exact under the stub's evaluation
 * order): tan 0.065 -> 0.07 (detail 2, not 1), tan
 * 0.245 -> 0.25 (detail 3, not 2); see the mesh_lod
 * harness T3b. A float tan rarely lands exactly on a
 * tie, so these two are the pinned proof, not a
 * general float-rounding claim.
 */
int lp_mesh_lod_select_detail(float distance, float radius,
                              float lod_factor);

/*
 * lp_mesh_lod_name — the LlMesh header key for a viewer
 * `detail` (MeshLod.lodName). Pure: the stub fills it.
 * `detail` is clamped to 0..3 (-1 -> lowest_lod,
 * 99 -> high_lod). Fills `out` (NUL-terminated); returns 0
 * on success, non-zero when the buffer is too small.
 */
int lp_mesh_lod_name(int32_t detail, char* out, size_t out_len);

/*
 * lp_mesh_lod_select_name — the one-call form
 * (MeshLod.selectLodName): selectDetail + lodName in one
 * call. Pure: the stub fills it. Fills `out`
 * (NUL-terminated); returns 0 on success, non-zero when
 * the buffer is too small.
 */
int lp_mesh_lod_select_name(float distance, float radius,
                            float lod_factor, char* out,
                            size_t out_len);

/*
 * lp_mesh_lod_radius — the bounding-sphere radius of an
 * object for LOD selection (WorldRenderer.meshRadius):
 * 0.5 * |scale|, the bounding sphere of the scaled unit
 * prim. Pure: the stub computes it. TRUNK CHOICE — the
 * viewer's radius is
 * getVolume()->mLODScaleBias.scaledVec(getScale()).length()
 * (llvovolume.cpp:calcLOD), whose mLODScaleBias the trunk
 * does not model; carry 0.5*|scale|, do not re-decide it.
 * Avatars never reach this (they draw as prims).
 */
float lp_mesh_lod_radius(float scale_x, float scale_y,
                         float scale_z);

/* Opaque mesh fetcher: one per session. Mirrors
 * MeshFetcher (AssetFetcher.kt): the raw asset downloads
 * ONCE per id (one asset carries all four LOD blocks) while
 * the decode is PER LOD, into a per-(id, LOD) cache. */
typedef struct LpMeshFetcher LpMeshFetcher;

/* Opaque decoded mesh at one LOD (LlMesh.Decoded). The
 * decoded face data stays base-side: the shell's observable
 * end is lp_mesh_decoded_face_count plus the peek/peek
 * null-ness. A face-data upload accessor for the Filament
 * renderer is follow-up, not this contract. */
typedef struct LpDecodedMesh LpDecodedMesh;

/*
 * lp_mesh_fetcher_create / destroy — create the fetcher
 * (NULL until the export lands) / destroy it (NULL-safe).
 * lp_mesh_fetcher_clear drops both the download cache and
 * the per-(id, LOD) decode cache (MeshFetcher.clear).
 */
LpMeshFetcher* lp_mesh_fetcher_create(void);
void lp_mesh_fetcher_destroy(LpMeshFetcher* fetcher);
void lp_mesh_fetcher_clear(LpMeshFetcher* fetcher);

/*
 * lp_mesh_fetcher_request — start (or join) the download
 * for `asset_id` (UUID string) and return the DEFAULT
 * (highest-first) decode job (MeshFetcher.request: the
 * decode key is (id, NULL) — highest available, so
 * existing callers are unchanged). Call every frame for
 * visible meshes; it is cheap once started. Returns 1 when
 * a job was started or joined, 0 when there is no GetMesh2
 * capability (no fetch route — NOT an error, the region
 * simply offers no mesh capability), -1 when the base is
 * not linked. The raw bytes are downloaded once per id no
 * matter how many LODs are later decoded from them.
 */
int lp_mesh_fetcher_request(LpMeshFetcher* fetcher,
                            const char* asset_id);

/*
 * lp_mesh_fetcher_peek — the decoded mesh at the requested
 * LOD if it has arrived, NULL while pending, failed or
 * unavailable (MeshFetcher.peek). `preferred_lod` is one of
 * the LP_MESH_LOD_NAME_* keys (the LOD the renderer
 * selected for this frame's distance); NULL means the
 * default highest-first decode. On first use with bytes
 * already landed, the requested LOD is decoded
 * synchronously (one-off per LOD) into the per-(id, LOD)
 * cache. A missing LOD falls back via LlMesh.decode's
 * preferred-first order — a peek for a LOD the asset does
 * not carry still returns a mesh, never NULL for that
 * reason alone. The returned handle is owned by the
 * fetcher; do not free it.
 */
LpDecodedMesh* lp_mesh_fetcher_peek(LpMeshFetcher* fetcher,
                                    const char* asset_id,
                                    const char* preferred_lod);

/*
 * lp_mesh_decoded_face_count — the number of faces in a
 * decoded mesh (the one observable the shell needs to size
 * the Filament upload). Returns -1 for a NULL mesh or
 * until the export lands.
 */
int lp_mesh_decoded_face_count(const LpDecodedMesh* mesh);

/*
 * lp_mesh_fetcher_failure — the failure recorded for
 * `asset_id`, if any (MeshFetcher.failure): a download
 * failure OR any per-LOD decode failure for that id (the
 * first completed failed entry wins, download first).
 * Fills `error_buf` (NUL-terminated) when a failure is
 * recorded; returns 1 when a failure is recorded, 0 when
 * the id has no failure (pending, decoded, or never
 * requested), -1 when the base is not linked.
 */
int lp_mesh_fetcher_failure(LpMeshFetcher* fetcher,
                            const char* asset_id,
                            char* error_buf, size_t error_buf_len);

/*
 * NOT modelled in this contract (recorded in
 * docs/MESH-LOD-PARAMETERS.md, not hidden): the viewer's
 * sDistanceFactor / rampDist squared-scale / F_PI/3
 * distance shaping (values unpinned, no trunk camera model
 * yet), the FOV factor (DEFAULT_FIELD_OF_VIEW /
 * getDefaultFOV() unless IgnoreFOVZoomForLODs), HUD
 * volumes forcing detail 3, rigged volumes' avatar distance
 * + dynamic-box radius; lodFactor Prefs wiring is a
 * follow-up (lodFactor is a WorldRenderer field, default
 * 1.0, in this chunk); frustum culling stays a later chunk
 * (the trunk culls by distance only — MAX_DISTANCE 192, no
 * AABB test). The draw signature carrying the selected LOD
 * (WorldRenderer.signature) and the (asset, LOD) meshCache
 * key are renderer-side and need no symbol here.
 */

/* ================================================================== *
 * LOD UI (design §6, Windows session-167 spec
 * `lod-ui-spec.md` — CLOSED as a spec ~23:45 CST Nov 30, 2026;
 * mirror cycle 14). The shell UI layer on top of the
 * cycle-13 LOD policy pieces above: the Settings LOD
 * section (SETTINGS · 4030) + the 3D-view LOD debug
 * overlay. TARGET CONTRACT — same standing as the LOD
 * policy section: the base exports no C ABI yet, so this
 * is a documented target contract the base-side export
 * must satisfy; it is NOT a live link. The overlay is an
 * M3 surface (the M2 viewport is a labelled M3
 * placeholder); in M2 the whole LOD section is visible
 * and DISABLED with "Needs the 3D renderer (M3)" and the
 * overlay toggle is hidden, not disabled.
 *
 * Source of truth: `lod-ui-spec.md` §6 (the C-ABI
 * surface), §5 (the resolver contract as the UI sees
 * it), §11 (test vectors T1–T11). Specified in
 * docs/LOD-UI-PARAMETERS.md; harness in
 * tools/lod_ui_harness.cpp.
 *
 * FREEZE DELTA (recorded, NOT decided here — the freeze
 * is the C-ABI claim's job): +2 getters (lp_lod_json,
 * lp_lod_capabilities_json) +2 actions
 * (lp_set_lod_factor, lp_set_draw_distance). Chain
 * 131 -> 152 -> (154 E-1) -> (158 LOD), in either order:
 * if E-1 lands first this proposal takes the firm max
 * 154 -> 158; if this lands first, 152 -> 156 and E-1
 * then takes 156 -> 158. The C-ABI claim's own 131 max
 * does NOT move.
 * ================================================================== */

/* LpStatus — the return type of the LOD UI action calls.
 * First use of a status enum in this header (earlier
 * sections return plain int, 0 = success); the values
 * are chosen so LP_OK == 0 keeps the old convention.
 * LP_NOT_LINKED is what the stub returns for every
 * session call until the export lands. LP_ILLEGAL_STATE is the C
 * form of Kotlin's IllegalStateException, added for the XR session
 * controller (cycle 71): a transition the legal-edges-only graph
 * does not contain returns it instead of throwing. */
typedef enum LpStatus {
    LP_OK = 0,
    LP_NOT_LINKED = 1,
    LP_INVALID_ARGUMENT = 2,
    LP_ILLEGAL_STATE = 3
} LpStatus;

/* LOD UI constants (lod-ui-spec §3). The upper clamp on
 * lodFactor is a LINKPOINT CHOICE until O-LOD-UI-1 pins
 * MAX_LOD_FACTOR from the official viewer — never
 * present 4.0 as the viewer's value. The draw-distance
 * range 16–512 m is likewise a Linkpoint choice until
 * the viewer's draw-distance pref is pinned (G-LOD-9).
 * The histogram poll rate is 1 Hz ASSUMED (G-LOD-11 —
 * the poll cost is unmeasured; the claim session
 * measures it and may move the poll to 2 s). */
#define LP_LOD_UI_FACTOR_MAX            4.0f
#define LP_LOD_UI_DRAW_DISTANCE_DEFAULT 192
#define LP_LOD_UI_DRAW_DISTANCE_MIN     16
#define LP_LOD_UI_DRAW_DISTANCE_MAX     512
#define LP_LOD_UI_HISTOGRAM_POLL_HZ     1

/*
 * lp_lod_json — the LOD snapshot getter (spec §6.1,
 * canonical getter signature per consolidation audit
 * C6; adapted to this header's session-global
 * convention — no session handle, like
 * lp_camera_floater_pose_json). Fills `out`
 * (NUL-terminated JSON); returns 0 on success,
 * non-zero when the buffer is too small or until the
 * export lands. Payload:
 *   { "lod_factor": <float>, "draw_distance": <int metres>,
 *     "show_lod_debug": <bool>,
 *     "histogram": { "lowest_lod": <int>, "low_lod": <int>,
 *                    "medium_lod": <int>, "high_lod": <int> },
 *     "selected": null |
 *       { "detail": <0-3>, "lod_name": "<string>",
 *         "distance": <float>, "radius": <float>,
 *         "tan": <float> } }
 * `selected` is null when nothing is selected (M3) or
 * when selection does not exist yet. `lod_name` is the
 * canonical lodName (MeshLod.kt:39 LOD_NAMES, pinned by
 * Windows session 168; cycle 15) — but the field is still
 * OMITTED from this snapshot until the base exports it, and
 * only `detail` is present. The shell maps detail -> display
 * name from its own pinned table; the header carries the
 * detail NUMBER only, never a guessed name. The histogram counts DRAWN objects
 * only; culled objects (beyond draw distance) are not
 * counted and are not a fifth row. Before the first
 * frame after the overlay is enabled the histogram is
 * not yet measured — the real implementation reports
 * that state (the shell shows "—", not zeros); the
 * snapshot shape above carries the counts once a frame
 * has been measured.
 */
int lp_lod_json(char* out, size_t out_len);

/*
 * lp_lod_capabilities_json — the LOD capability
 * flags (spec §6.1, flat snake_case booleans per
 * audit C7). Fills `out` (NUL-terminated JSON);
 * returns 0 on success, non-zero when the buffer is
 * too small or until the export lands. Payload:
 *   { "lod_factor_settable": <bool>,
 *     "draw_distance_settable": <bool>,
 *     "avatar_lod_factor_settable": false,
 *     "histogram_available": <bool>,
 *     "selected_lod_available": <bool>,
 *     "lod_names_pinned": <bool> }
 * `avatar_lod_factor_settable` is false until the
 * avatar-LOD resolver exists (spec §3.2) — the
 * honesty mechanism that keeps the disabled control
 * honest. `lod_names_pinned` is false until
 * O-LOD-UI-2 is decided.
 */
int lp_lod_capabilities_json(char* out, size_t out_len);

/*
 * lp_set_lod_factor — set RenderVolumeLODFactor
 * (spec §6.3): the multiplier on
 * (lod_factor * radius) / distance. Validates
 * factor >= 0.01 at the boundary (the viewer's lower
 * clamp, llappviewer.cpp:570); returns
 * LP_INVALID_ARGUMENT below 0.01 (and for NaN).
 * Upper clamp: the O-LOD-UI-1 value once pinned;
 * until then the boundary clamps at
 * LP_LOD_UI_FACTOR_MAX (4.0, a Linkpoint choice) —
 * a factor above 4.0 is clamped, NOT rejected.
 * Takes effect on the next frame; no relog, no
 * rebuild. The shell persists the value under the
 * XDG key `renderVolumeLodFactor` (float, default
 * 1.0) and calls this to apply it; the getter echoes
 * the live value. Returns LP_NOT_LINKED until the
 * export lands (the stub validates the range first,
 * so an out-of-range factor still returns
 * LP_INVALID_ARGUMENT against the stub).
 */
LpStatus lp_set_lod_factor(float factor);

/*
 * lp_set_draw_distance — set the trunk's distance
 * cull in metres (spec §6.3): objects beyond this
 * distance are not drawn. Validates
 * 16 <= metres <= 512 (the §3.3 range, a Linkpoint
 * choice until pinned — G-LOD-9); returns
 * LP_INVALID_ARGUMENT outside (and for NaN). Takes
 * effect on the next frame; persisted under the XDG
 * key `drawDistance` (int metres, default 192).
 * It is NOT lodFactor: draw distance REMOVES
 * objects, lodFactor DEGRADES them (K-LOD-2) — the
 * two sliders sit adjacent with that distinction in
 * their help lines. The viewer ALSO culls by frustum
 * (AABB test); the trunk does not yet (G-LOD-6) —
 * never label this control as frustum culling.
 * Returns LP_NOT_LINKED until the export lands (the
 * stub validates the range first).
 */
LpStatus lp_set_draw_distance(float metres);

/*
 * DELIBERATELY NOT DECLARED in this chunk (spec §6.3
 * / §3.4 / §4.4 — do not add them without the chunk
 * that owns them):
 *   - lp_set_avatar_lod_factor: no surface to set —
 *     RenderAvatarLODFactor 0.5 has NO trunk model
 *     (no avatar LOD resolver exists, §3.2). The
 *     call is added with the avatar-LOD resolver
 *     chunk; proposing it now would be a stub that
 *     reports success.
 *   - lp_set_lod_debug: showLodDebug is SHELL-side
 *     state (§4.1) — the overlay is a shell rendering
 *     choice over renderer data, not a renderer mode.
 *     The getter echoes it so the snapshot stays
 *     complete.
 *   - Any lodName string constant: PINNED since cycle 15
 *     — the canonical lodNames are
 *     "lowest_lod/low_lod/medium_lod/high_lod"
 *     (MeshLod.kt:39 LOD_NAMES, Windows session 168;
 *     K-LOD-4 resolved). The LP_MESH_LOD_NAME_* keys above
 *     are the same LlMesh header keys, and the overlay
 *     shows the canonical name from the shell's own table.
 *     The C-ABI snapshot still omits `lod_name` until the
 *     base exports it (see lp_lod_json above).
 *   - No Quality Preset symbol (the viewer has no
 *     single preset that sets lodFactor; presets are
 *     a shell fiction unless a preset table is
 *     specified and pinned).
 *   - No texture-discards symbol (texture LOD is the
 *     eviction chunk's domain, design §6 — the two
 *     must not share a slider).
 *   - No per-object LOD override symbol (the viewer
 *     resolves LOD per object from distance; there is
 *     no per-object LOD pref to expose).
 *   - No Filament / renderer symbol (the overlay is
 *     read-only: it displays the renderer's resolved
 *     detail + reported inputs and NEVER recomputes
 *     detail in the shell — K-LOD-3; an input the
 *     renderer cannot report shows "—").
 *   - No event kind (spec §6.2): the histogram is
 *     polled at 1 Hz, not pushed; lodFactor changes
 *     are shell-initiated and need no event back.
 * Traps pinned: no hysteresis in the display
 * (K-LOD-6 — the overlay shows boundary flicker,
 * never smooths it); telemetry verbosity does NOT
 * toggle the overlay (independent toggles); pref
 * scope per-machine vs per-account is UNDECIDED
 * (O-LOD-UI-4 — do not decide it here); the bridge
 * MeshLodFetcher is a shim that deletes when the
 * base lands its own (K-LOD-5 — build against this
 * C-ABI contract, not the shim).
 */

/* ==================================================================
 * Teleport-attempt epoch guard (design §5/§6, Android
 * sessions 236/237 — retryTeleport race hardening, landed
 * Linkpoint-Android remote main 37e6d3af).
 * TARGET CONTRACT — the base exports no C ABI yet (no @CName
 * exports, no generated header, no .so), so this section is a
 * documented target contract the base-side export must satisfy;
 * it is NOT a live link. Never claim a teleport ran until the
 * real .so leg runs (see the harness).
 *
 * Source of truth: core/ViewerSession.kt (teleportAttemptIds /
 * nextTeleportAttemptId / startTeleportSession /
 * failTeleportSession / retryTeleport / teleport) +
 * core/model/Models.kt (TeleportSessionState.attemptId,
 * TeleportPhase) + TeleportSessionLifecycleTest (5 tests).
 *
 * The guard in one sentence: every teleport attempt is
 * stamped with a monotonic epoch id, and a failure that
 * names an attempt applies ONLY while that attempt is still
 * the current one — a stale attempt's async failure can
 * neither clobber a newer retry's session nor resurrect a
 * session teardown already cleared. This is session-state
 * determinism only: it does not change what the grid sees,
 * and the async teleport path itself is unchanged.
 *
 * The s203 flake it fixes: retryTeleport() used to launch an
 * async attempt that threw at requireConnected() before doing
 * any work and failed the freshly-started INITIATING session
 * before the caller could observe it (once, under ~94% CPU
 * contention). The fix fails SYNCHRONOUSLY when disconnected:
 * no coroutine is launched on that path, so the post-call
 * state is deterministic (session observable as FAILED with
 * error "Not connected to Second Life", no exception thrown
 * into the UI caller). The home branch is covered by the
 * same path — teleportHome()'s own requireConnected() no
 * longer escapes into the UI caller.
 *
 * The Qt 6 consumption is specified in
 * docs/RETRY-TELEPORT-PARAMETERS.md, not built here.
 * ================================================================== */

/* Teleport phases (Models.kt TeleportPhase, in order). */
typedef enum LpTeleportPhase {
    LP_TELEPORT_INITIATING = 0,
    LP_TELEPORT_CONTACTING = 1,
    LP_TELEPORT_PREPARING = 2,
    LP_TELEPORT_ARRIVING = 3,
    LP_TELEPORT_COMPLETED = 4,
    LP_TELEPORT_FAILED = 5,
    LP_TELEPORT_CANCELLED = 6
} LpTeleportPhase;

/* Attempt id that means "unguarded" in lp_teleport_fail_session:
 * the legacy behaviour — message handlers and timeouts keep
 * failing the session without naming an attempt. A guarded
 * call names an attempt id >= 0. */
#define LP_TELEPORT_ATTEMPT_UNGUARDED ((int64_t)-1)

/* Teleport session state (Models.kt TeleportSessionState).
 * `attempt_id` is the monotonic id of the attempt this state
 * belongs to, stamped by startTeleportSession (session 236);
 * 0 = unstamped (legacy). `completed_at` is 0 while the
 * session has not completed. `error` is empty unless the
 * phase is FAILED. Strings are NUL-terminated; the caller
 * owns the struct, the base owns the session. */
typedef struct LpTeleportSessionState {
    int32_t active;
    char destination[256];
    char region_name[256];
    LpTeleportPhase phase;
    int32_t step_percent;
    char status_text[256];
    char error[256];
    int64_t attempt_id;
    int64_t started_at;
    int64_t completed_at;
} LpTeleportSessionState;

/*
 * lp_teleport_next_attempt_id — the next teleport-attempt
 * epoch id (ViewerSession.nextTeleportAttemptId, an
 * AtomicLong counter starting at 0 and incremented per
 * call: incrementAndGet). This MINTS an id — it advances
 * the counter, exactly as the trunk function does. The
 * shell must NOT call it to peek: ids need only be
 * monotonic and unique per attempt, never gapless, so a
 * minted-but-unused id is harmless, but a caller that
 * mints one and then starts an attempt will see the
 * attempt stamped with a HIGHER id. The normal path never
 * calls this: every startTeleportSession stamps its own
 * id, and the observable end for a caller is the
 * `attempt_id` field of LpTeleportSessionState. This call
 * exists so a test or a diagnostic can observe the
 * counter advancing. Returns the minted id (>= 1), or -1
 * when the base is not linked. (The base's counter is the
 * authority; the shell never invents an attempt id of its
 * own — minting goes through this call or not at all.)
 */
int64_t lp_teleport_next_attempt_id(void);

/*
 * lp_teleport_session — read the current teleport session
 * (ViewerSession.teleportSession). Fills `out`; returns 0
 * when a session exists, non-zero when there is no session
 * or the base is not linked. The session is cleared ~500 ms
 * after completion (completeTeleportSession) and immediately
 * by cancel — a non-zero return after a teardown is the
 * honest answer, not an error to paper over.
 */
int lp_teleport_session(LpTeleportSessionState* out);

/*
 * lp_teleport_attempt_id — the attempt id of the current
 * teleport session, or -1 when there is no session / the
 * base is not linked. 0 means the session is unstamped
 * (legacy, pre-epoch). A caller that wants to fail a
 * specific attempt reads this first and passes it to
 * lp_teleport_fail_session; a caller that reads -1 must
 * NOT guess an id.
 */
int64_t lp_teleport_attempt_id(void);

/*
 * lp_teleport_fail_session — mark the teleport session
 * FAILED (ViewerSession.failTeleportSession). `reason` is
 * the error text (the session's statusText becomes
 * "Teleport failed: <reason>"). `attempt_id` selects the
 * behaviour:
 *   - >= 0 (guarded): the failure applies ONLY while the
 *     current session's attempt id still matches. A stale
 *     attempt's failure is a no-op: it neither clobbers a
 *     newer retry's INITIATING session nor resurrects a
 *     session teardown already cleared (guard returns
 *     early on a null session instead of fabricating a
 *     FAILED state).
 *   - LP_TELEPORT_ATTEMPT_UNGUARDED (-1, legacy): the
 *     failure applies unconditionally, fabricating a
 *     FAILED state when no session exists. Message
 *     handlers and timeouts keep this behaviour.
 * Returns 0 when the call reached the base (a guarded
 * no-op still returns 0 — the guard was evaluated; read
 * the session to observe whether it applied), non-zero
 * when the base is not linked. NULL `reason` is treated
 * as an empty reason, not a crash.
 */
int lp_teleport_fail_session(const char* reason, int64_t attempt_id);

/*
 * lp_teleport_retry — retry the current teleport
 * (ViewerSession.retryTeleport). Returns 0 when the call
 * completed deterministically, non-zero when the base is
 * not linked. Deterministic means one of two outcomes,
 * both observable afterwards via lp_teleport_session with
 * NO exception thrown into the caller and NO coroutine
 * left running:
 *   - connected: a new attempt starts (fresh attempt id,
 *     phase INITIATING) and the previous request (or the
 *     home branch, or teleport(destination)) is re-issued.
 *     If teleport() throws before starting (e.g. a logout
 *     raced the retry), the catch fails the session under
 *     the NEW attempt's id — teleport() itself already
 *     fails under its own id, so the catch only fires on
 *     the pre-start path.
 *   - disconnected: the session is marked FAILED
 *     synchronously with error "Not connected to Second
 *     Life" and NO async attempt is launched — the
 *     post-call state does not move. This is the s203 fix.
 * A retry with no current session is a no-op returning 0
 * (there is no destination to retry to).
 */
int lp_teleport_retry(void);

/*
 * lp_teleport — teleport to a region by name
 * (ViewerSession.teleport). `x`/`y`/`z` default to
 * 128/128/30 in the base when the caller passes 0 for all
 * three (pass explicit values otherwise). Returns 0 when
 * the lookup + request started, non-zero when the base is
 * not linked or `region_name` is NULL/empty. The region
 * lookup is async (MapNameRequest, 15 s timeout): a lookup
 * failure fails the session GUARDED by the attempt id this
 * call's startTeleportSession stamped, so a failure from
 * this lookup cannot clobber a newer retry's session if
 * one started while the lookup was in flight. The caller
 * observes the outcome via lp_teleport_session (FAILED +
 * error), never via this return code. The grid-visible
 * traffic (MapNameRequest, then TeleportLocationRequest
 * with the region handle) is unchanged by the guard.
 */
int lp_teleport(const char* region_name, float x, float y, float z);

/* Deliberately NOT declared in this section:
 *   - lp_teleport_home: the retry home branch is internal
 *     to lp_teleport_retry; no separate home symbol this
 *     chunk (the shell retries; it does not start a home
 *     teleport directly).
 *   - lp_teleport_cancel: cancelTeleportSession exists in
 *     the trunk, but no shell surface needs it this chunk
 *     (the overlay's Cancel button is specified in
 *     docs/RETRY-TELEPORT-PARAMETERS.md as follow-up; the
 *     teardown rule — guarded failure must not resurrect
 *     a cleared session — is pinned by the harness
 *     reference model, not by a cancel call here).
 *   - No TeleportStart / TeleportProgress / TeleportFailed
 *     message-handler symbol: the base consumes those
 *     internally (ViewerSession.onMessage); the shell's
 *     observable end is lp_teleport_session.
 *   - No UI / renderer symbol: the guard is session-state
 *     determinism, not a view. The overlay that displays
 *     the session is Qt 6, specified in the parameters
 *     doc, not declared here.
 *   - No back-off / retry-count symbol: the failed-map
 *     retry has no back-off (trunk honest limit, carried).
 * Traps pinned: the epoch counter is base-internal and
 * monotonic — never reset it, never reuse an id, never
 * mint one shell-side; a guarded failure on a stale id
 * is a silent no-op by design (not an error); the
 * disconnected retry path launches NO coroutine, so a
 * caller must not wait for async work that will never
 * come; teleport() failing under its own attempt id means
 * the retry catch is pre-start-only — do not "fix" it
 * into a second failure path.
 */

/* ==================================================================
 * Teleport overlay (mirror cycle 17, Dec 1, 2026) — the shell UI
 * layer on top of the cycle-15 retryTeleport epoch-guard pieces
 * above. The overlay is a DISPLAY over lp_teleport_session: it
 * reads the session, derives the two display rules below from
 * it, and never recomputes session state in the shell. The Qt 6
 * overlay widget itself is specified, not built, in
 * docs/TELEPORT-UI-PARAMETERS.md (no Qt 6 on this VM).
 *
 * Display rules (derived from the session, never stored):
 *   - Retry is enabled ONLY while the session is FAILED.
 *     A retry while an attempt is still in flight (INITIATING
 *     / CONTACTING / PREPARING / ARRIVING) would start a
 *     second attempt — the epoch guard would contain the
 *     damage, but the overlay must not invite the race it
 *     exists to prevent. A FAILED session whose error is
 *     "Not connected to Second Life" still offers Retry:
 *     pressing it re-applies the synchronous disconnected
 *     fail deterministically (the session stays FAILED with
 *     the same error; the button must not spin waiting for
 *     async work, because the disconnected path launches
 *     none). This TIGHTENS the cycle-15 parameters doc §3,
 *     which also allowed Retry during INITIATING — that
 *     wording is superseded by this rule.
 *   - The gate covers the HOME branch too: retryTeleport's
 *     home branch re-issues the home request through the
 *     same call, so the overlay must not offer Retry (home
 *     or region) while an attempt is in flight. The Android
 *     cycle-17 spec found the retry/home control rendering
 *     always, including mid-flight — a real hardening gap;
 *     this FAILED-only rule closes it on the Linux side.
 *     (Phase list correction, Android cycle 17: the trunk
 *     enum is INITIATING, CONTACTING, PREPARING, ARRIVING,
 *     COMPLETED, FAILED, CANCELLED — Models.kt:105-113.
 *     There is NO LOOKING_UP phase (the map-name lookup
 *     runs inside teleport() while phase is INITIATING),
 *     NO REQUESTED phase (sendTeleportRequest is instant;
 *     the nearest observable is CONTACTING), and NO
 *     IN_PROGRESS phase (PREPARING then ARRIVING). The
 *     cycle-15 LpTeleportPhase above already mirrors the
 *     trunk enum exactly; no correction to it was needed,
 *     and this overlay section uses the same enum.)
 *   - Landmark retry is NOT covered: the trunk has no
 *     session-level landmark teleport verb (the wire
 *     message exists, but there is no ViewerSession.
 *     teleportToLandmark), so there is no landmark retry
 *     for the overlay to offer. Recorded as pending the
 *     core export — never faked. The session state also
 *     carries no origin flag, so the overlay cannot tell
 *     a landmark attempt from a region attempt; until the
 *     core exports the verb, Retry on a landmark session
 *     is unproven and the overlay must not claim it.
 *   - Lookup-failure surfacing is the session's error field,
 *     guarded by the attempt id this call's startTeleport-
 *     Session stamped (lp_teleport). A stale-attempt lookup
 *     failure is a no-op in the overlay: destination,
 *     phase, error, attempt id and retry_enabled are all
 *     unchanged. A current-attempt lookup failure flips
 *     the session to FAILED with the error text, and the
 *     overlay shows it and enables Retry. No separate
 *     lookup-failure symbol exists — the surfacing IS the
 *     session read.
 *   - Dismiss is shell-side and explicit: Esc (or the
 *     overlay's close control) HIDES the overlay only. It
 *     never cancels the teleport session, never clears
 *     session state, never fails the session, and is never
 *     persisted. Re-showing the overlay while the session
 *     is active re-reads lp_teleport_session and shows the
 *     live state. Dismiss is NOT cancel: no cancel symbol
 *     is declared this cycle either (see below).
 *   - No auto-clear symbol — and the COMPLETED clear is
 *     NOT undecided: the trunk clears a COMPLETED session
 *     after a literal delay(500) (ViewerSession.kt:371-376,
 *     unnamed literal — settled trunk behaviour). The OPEN
 *     decision is ONLY whether FAILED / CANCELLED sessions
 *     should also auto-clear and at what value, plus
 *     whether the overlay auto-hides on a timer of its own
 *     (see LP_TELEPORT_OVERLAY_AUTO_CLEAR_MS_OPEN below).
 *     The overlay must re-read after any teardown — a
 *     non-zero return is the honest "no session" answer
 *     and the overlay closes itself / shows "No teleport
 *     in progress". Do NOT present the 500 ms as undecided,
 *     and do NOT add an auto-clear symbol.
 * ================================================================== */

/* OPEN: whether FAILED / CANCELLED teleport sessions should
 * also auto-clear (and at what value) is UNDECIDED — that
 * is the only auto-clear decision open here. The COMPLETED
 * clear is settled trunk behaviour: a literal delay(500)
 * (ViewerSession.kt:371-376, unnamed literal), NOT undecided.
 * Whether the overlay hides itself on a timer of its own is
 * part of the same open decision. No numeric timeout is
 * declared here, and no lp_teleport_overlay_auto_clear
 * symbol exists. This single named constant marks the seam. */
#define LP_TELEPORT_OVERLAY_AUTO_CLEAR_MS_OPEN 1

/* Teleport overlay state — display values read off the
 * current session (LpTeleportSessionState above). `active`
 * is 1 while a session exists. `retry_enabled` is 1 only
 * while the session is FAILED (see the rule above);
 * `dismissable` is 1 while a session exists — the overlay
 * can always be dismissed, and dismiss never touches the
 * session. Strings are NUL-terminated; the caller owns
 * the struct, the base owns the session. */
typedef struct LpTeleportOverlayState {
    int32_t active;
    LpTeleportPhase phase;
    char destination[256];
    char region_name[256];
    int32_t step_percent;
    char status_text[256];
    char error[256];
    int64_t attempt_id;
    int32_t retry_enabled;
    int32_t dismissable;
} LpTeleportOverlayState;

/*
 * lp_teleport_overlay_state — read the overlay display
 * values for the current teleport session. Fills `out`
 * from lp_teleport_session and derives retry_enabled /
 * dismissable by the rules above; returns 0 when a
 * session exists, non-zero when there is no session or
 * the base is not linked. A non-zero return after a
 * teardown is the honest answer — the overlay must show
 * "No teleport in progress" (or close itself), never a
 * stale destination. NULL `out` returns non-zero without
 * crashing.
 */
int lp_teleport_overlay_state(LpTeleportOverlayState* out);

/*
 * lp_teleport_overlay_retry_enabled — the Retry-button
 * rule as a single call, for the widget's enablement.
 * Returns 1 when a retry is valid (a session exists and
 * its phase is FAILED), 0 when the base is linked but no
 * retry is valid (no session, or the session is not
 * FAILED — including while an attempt is in flight), and
 * -1 when the base is not linked. The widget must re-read
 * this after every session change; it must never cache
 * the value across a retry press (a retry flips the
 * session to INITIATING, which disables the button again
 * until the new attempt fails).
 */
int lp_teleport_overlay_retry_enabled(void);

/*
 * lp_teleport_overlay_json — the overlay snapshot as JSON
 * (session-global convention, like lp_lod_json). Fills
 * `out` (NUL-terminated) and returns 0 when a session
 * exists, non-zero when there is no session or the base
 * is not linked. Payload shape:
 *   {"active":true,"phase":"FAILED","destination":"...",
 *    "region_name":"...","step_percent":0,
 *    "status_text":"...","error":"...",
 *    "attempt_id":2,"retry_enabled":true,
 *    "dismissable":true}
 * `phase` is the LpTeleportPhase name without its prefix
 * (INITIATING / CONTACTING / PREPARING / ARRIVING /
 * COMPLETED / FAILED / CANCELLED). `attempt_id` is the
 * display value only — a diagnostic, never a user-facing
 * teleport code. NULL `out` or `out_len` 0 returns
 * non-zero without crashing; a buffer too small for the
 * payload returns non-zero and leaves `out` untouched.
 */
int lp_teleport_overlay_json(char* out, size_t out_len);

/* Deliberately NOT declared in this section:
 *   - No auto-clear symbol: the COMPLETED clear after the
 *     trunk's literal delay(500) is settled (observed,
 *     never driven, by the overlay); the OPEN decision is
 *     only whether FAILED / CANCELLED also auto-clear and
 *     at what value, plus the overlay's own hide timer
 *     (LP_TELEPORT_OVERLAY_AUTO_CLEAR_MS_OPEN above). A
 *     non-zero session read after teardown is the signal.
 *   - No landmark-retry symbol: the trunk has no
 *     session-level landmark teleport verb (no ViewerSession.
 *     teleportToLandmark; the wire message exists but no
 *     session verb) — landmark retry is pending the core
 *     export, never faked. The U-60 lp_teleport_to_landmark
 *     starts a landmark teleport; it is not a retry.
 *   - lp_teleport_overlay_cancel / lp_teleport_cancel:
 *     dismiss (hide the overlay) is NOT cancel (tear the
 *     session down). No cancel symbol this cycle — the
 *     overlay's Cancel action stays specified-not-built,
 *     and the teardown rule (a guarded failure must not
 *     resurrect a cleared session) is already pinned by
 *     the cycle-15 harness reference model.
 *   - No orbit / teleport-target symbol (U-66): camera
 *     orbit and teleport-target selection are a later
 *     chunk; the overlay displays a destination, it does
 *     not pick one.
 *   - No live-feed symbol: the overlay polls the session
 *     (lp_teleport_session / lp_teleport_overlay_state),
 *     it is not pushed updates; no event kind is added.
 *   - No renderer symbol: the overlay is a Qt 6 widget
 *     over the session state; it touches no Filament
 *     entity and no 3D view state. The region switch on
 *     arrival is the existing teleport path, unchanged.
 * Traps pinned: Retry is FAILED-only — never offer it
 * during INITIATING (the cycle-15 doc's looser wording
 * is superseded), and the home branch rides the same
 * gate (the Android-found always-rendered retry/home
 * control is the gap this closes); a stale-attempt
 * lookup failure changes NOTHING in the overlay (not
 * even the error line); dismiss never cancels, never
 * clears, never fails, and is never persisted; the
 * attempt id is a diagnostic, never shown to the user as
 * a number; the overlay never recomputes session state —
 * display only; COMPLETED clears after the trunk's
 * literal delay(500) — settled, never presented as
 * undecided; there is no LOOKING_UP / REQUESTED /
 * IN_PROGRESS phase in the trunk enum, so the overlay
 * must never display one; landmark retry does not exist
 * yet — never fake it.
 */

/* ---- U-62 parcel/group voice moderation + AI noise suppression ----- */
/*
 * Contract for the base's U-62 surface, landed in linkpoint-base
 * main 17c9be78 (Dec 1, 2026; record commit a2ebd045; landing
 * record docs/WORK-QUEUE.md:2191-2246; suite 1218 -> 1260, +42:
 * VoiceModerationTest 20 + VoiceProcessingSettingsTest 5 +
 * TrustRankTest 6 + VoiceSignalingTest 4 + VoiceSessionTest 7;
 * konanc linux_x64 clean on the final tree, 136 sources; live
 * leg LIVE-LEG-OK vs the local OpenSim). Source of truth
 * (read-only, do not modify base-seed — U-63 is in flight
 * there and the local clone is STALE at 1051e680, dirty with
 * U-63 i18n WIP): the remote files at 17c9be78, read via the
 * GitHub API + raw reads this cycle:
 *   core/voice/VoiceModeration.kt — the flag/power constants,
 *     ParcelView, Context, isNearbyChatModerator verbatim from
 *     llnearbyvoicemoderation.cpp:197-224 @ cf586871
 *   core/voice/VoiceProcessingSettings.kt — the three-setting
 *     model + `# linkpoint-voice-processing-settings v1`
 *     tolerant format + VoiceEngine.applyVoiceProcessing
 *     default no-op
 *   core/voice/TrustRank.kt — VRChat's ladder as a client-side
 *     display badge + local defaults; thresholds Linkpoint-
 *     chosen, labelled so
 *   core/voice/VoiceSession.kt — moderateMute / moderateUnmute
 *     / moderateMuteAll / moderateUnmuteAll (:316-325),
 *     moderate() fail-closed without the cap (:327-334),
 *     applyModeratorMute (:477-488), the "m"-before-join
 *     pending map (:119-120, :437-457)
 *   core/voice/VoiceSignaling.kt — moderate() POST
 *     {operand, agent_id?} (:112-135)
 *   core/voice/VoiceTypes.kt — VoiceEvent.SelfModeratorMuted
 *     (:146)
 *   core/ViewerSession.kt — voiceProcessingSettingsText()
 *     (:2157), moderationContext() (:2167-2184), trustRankFor()
 *     (:2193-2202)
 *   core/net/Caps.kt — WANTED 27 -> 28, SpatialVoiceModeration-
 *     Request included (:30)
 *
 * The rule (VoiceModeration.isNearbyChatModerator, the viewer's
 * predicate in core terms, llnearbyvoicemoderation.cpp:197-224):
 *   1. Region is WebRTC (SimulatorFeatures answered WebRTC).
 *      A Vivox region never shows the menu — the cap path
 *      does not exist there.
 *   2. Spatial channel (session id null — not a group /
 *      ad-hoc call; the viewer has NO moderator path for
 *      group calls, zero `Moderator` hits in llvoicechannel.h).
 *   3. Voice connected (the session must be CONNECTED, not
 *      merely joined).
 *   4. Parcel allows voice (PF_ALLOW_VOICE_CHAT 1<<29).
 *      With no parcel known yet the viewer falls through
 *      to the estate branch (isVoiceRestricted is false
 *      without a parcel) — this does the same.
 *   5a. Restricted parcel (PF_USE_ESTATE_VOICE_CHAN 1<<30
 *      clear — the parcel has its own voice channel) ->
 *      the parcel owner (isParcelOwnedByAgent,
 *      llviewerparcelmgr.cpp:2638-2669): godlike, then the
 *      parcel owner, then — for group-owned parcels, where
 *      the owner id IS the group id — the GP_SESSION_MODERATOR
 *      (1<<37) power in that group. Public land (no owner)
 *      is false for everyone but gods.
 *   5b. Unrestricted parcel -> the estate (canManageEstate,
 *      llviewerregion.cpp:942-947): godlike, estate manager
 *      (RegionHandshake IsEstateManager), or region owner
 *      (RegionHandshake SimOwner).
 * Godlike is always false in this core (O62.1 — the login
 * response carries no god level here); the predicate keeps
 * the shape and the session passes false.
 *
 * The wire (two paths, never conflated):
 *   (a) Moderation ACTIONS go over the SpatialVoiceModeration-
 *       Request capability: POST LLSD {operand: "mute" |
 *       "unmute" | "mute_all" | "unmute_all", agent_id?}
 *       — the `_all` forms omit agent_id; fire-and-forget,
 *       the viewer only logs success/failure. The cap URL
 *       comes from the TARGET avatar's region for individual
 *       mutes, from the moderator's own region for `_all`.
 *       moderate() returns false both when the local user
 *       is not a moderator AND when the region never granted
 *       the cap (fail-closed, no throw, no POST) — a probe
 *       cannot distinguish the two, so the shell must NEVER
 *       probe a verb for enablement; enablement reads the
 *       context only (Windows spec D-VMM-6: fresh at every
 *       menu open, never cached).
 *   (b) The SLData "m" / "ug" data-channel frames are the
 *       LOCAL user's personal mute/gain and the server's
 *       echo of moderator action. The result of a verb
 *       arrives back over SLData as "m" frames, folded into
 *       the participants map by applyModeratorMute. The
 *       "m"-before-join race is held in a pending map and
 *       applied on join — no phantom participant.
 *
 * The muted-self side: when a moderator mutes the LOCAL user
 * the core emits VoiceEvent.SelfModeratorMuted(muted) + cuts
 * the microphone on mute (setMutedInfo + setUserPTTState(false)).
 * The unmute half NEVER re-enables the microphone: the user
 * presses push-to-talk again, exactly as the viewer behaves.
 * The event fires on change only. The multiagent case never
 * cuts the mic (spatial-channel + local-user only).
 *
 * Voice processing (the "AI noise suppression" half): the
 * three-setting model only — echo cancellation / AGC / noise
 * suppression 0..4, viewer APM defaults (1/1/4 = VeryHigh,
 * llwebrtc.cpp:579-612). VoiceEngine.applyVoiceProcessing is
 * a default no-op; the settings are applied at join and on
 * update. The APM itself is the engine's (U-32's half) —
 * never faked here: no WebRTC AudioProcessing::Config
 * symbol, no Windows Voice Clarity toggle, no Apple
 * VoiceProcessingIO symbol exists in this contract.
 *
 * Trust ranks (the games extension): VRChat's ladder as a
 * client-side display badge + local defaults from account
 * age / friends / shared groups / locally muted. The
 * thresholds are Linkpoint-chosen heuristics, labelled so —
 * VRChat's inner workings are intentionally hidden, so no
 * threshold here is VRChat's. The rank gates nothing
 * server-side and confers no moderation power; the menu
 * header shows it display-only and no menu item is ever
 * gated or labelled by it. suggestLocalMute feeds the LOCAL
 * mute default (Nuisance always; a brand-new stranger only
 * in a crowded parcel, >= 10 participants) — it is not a
 * moderator action and appears nowhere in the menu.
 *
 * Deliberately NOT declared:
 *   - No engine-APM symbol (U-32's half): no WebRTC
 *     AudioProcessing::Config, no Windows Voice Clarity
 *     toggle, no Apple VoiceProcessingIO symbol. The
 *     settings travel to the engine; the DSP lives there.
 *   - No moderation-cap symbol that invents OpenSim
 *     support: no cap-URL getter — the cap comes from the
 *     session's own caps map, and OpenSim grants none
 *     (the honest limit: verbs return LP_NOT_LINKED there).
 *   - No server-side trust-rank gate: the rank is a
 *     display badge; no symbol gates any action on it.
 *   - No LP_EVENT_SELF_MODERATOR_MUTED number: the event
 *     number is decided at the W12b claim (Windows spec
 *     D-B8.12.5). The poll getter below stands in until
 *     then — never invent a number.
 *   - No participants-JSON getter (W12b owns
 *     lp_voice_participants_json), no group/ad-hoc-call
 *     moderation symbol (none exists in the viewer), no
 *     cross-region moderation symbol (the C6 gap stays
 *     O-B8.12-4), no moderator identity in the self-mute
 *     event (O-B8.12-7 — the core event carries only the
 *     bool), no mute-all state readback (O-B8.12-3 — the
 *     server-side sticky state has no readback, so both
 *     all-items are always offered), no ParcelProperties-
 *     request symbol (base follow-up O-VMM-4 — the base
 *     never requests parcel properties; a parcel owner
 *     may never see the menu on grids that do not
 *     volunteer parcel events, and that is the honest
 *     limit, not a shell workaround).
 *   - No personal-mute symbol inside this section:
 *     personal mute (SLData "m" frame, local only) and
 *     moderator mute (cap POST, server-side, affects
 *     everyone) are the two wire paths U-62 exists to
 *     keep apart. Personal mute keeps its own affordance
 *     (the row's speaker control, W12b), never a submenu
 *     item.
 *
 * STATUS (Dec 1, 2026): same as every surface before it —
 * the base does NOT yet export these symbols. These
 * declarations are the TARGET CONTRACT the base-side export
 * must satisfy.
 */

/* Parcel flags — indra/llinventory/llparcelflags.h @ cf586871. */
#define LP_PARCEL_FLAG_ALLOW_VOICE_CHAT (1 << 29)
#define LP_PARCEL_FLAG_USE_ESTATE_VOICE_CHAN (1 << 30)

/* Group powers — indra/newview/roles_constants.h:146 @ cf586871.
 * "Can mute people's session" (the 2008 'Moderate Group Chat'
 * ability); in GP_DEFAULT_OFFICER. */
#define LP_GROUP_POWER_SESSION_MODERATOR (1L << 37)

/* The moderation capability name (Caps.WANTED, 28 caps). */
#define LP_VOICE_MODERATION_CAP_NAME "SpatialVoiceModerationRequest"

/* Noise suppression levels — viewer VoiceNoiseSuppressionLevel,
 * llwebrtc.cpp:579-612 @ cf586871: None 0 / Low 1 / Moderate 2 /
 * High 3 / VeryHigh 4 (default). */
#define LP_VOICE_NS_NONE 0
#define LP_VOICE_NS_LOW 1
#define LP_VOICE_NS_MODERATE 2
#define LP_VOICE_NS_HIGH 3
#define LP_VOICE_NS_VERY_HIGH 4

/* Trust-rank thresholds — LINKPOINT-CHOSEN heuristics
 * (TrustRank.kt), labelled so; NOT VRChat's. */
#define LP_TRUST_NEW_USER_DAYS 7L
#define LP_TRUST_USER_DAYS 30L
#define LP_TRUST_KNOWN_USER_DAYS 180L
#define LP_TRUST_TRUSTED_USER_DAYS 365L
#define LP_TRUST_CROWD_THRESHOLD 10

/* The four moderation operands, exactly as the viewer POSTs
 * them (VoiceModeration.Operand.wire). */
typedef enum LpVoiceModerationOperand {
    LP_MODERATE_MUTE = 0,        /* "mute" + agent_id */
    LP_MODERATE_UNMUTE = 1,      /* "unmute" + agent_id */
    LP_MODERATE_MUTE_ALL = 2,    /* "mute_all", NO agent_id */
    LP_MODERATE_UNMUTE_ALL = 3   /* "unmute_all", NO agent_id */
} LpVoiceModerationOperand;

/* TrustRank — mirrors core/voice/TrustRank.kt exactly. The
 * label strings are the nameplate badge text. */
typedef enum LpTrustRank {
    LP_TRUST_VISITOR = 0,
    LP_TRUST_NEW_USER = 1,
    LP_TRUST_USER = 2,
    LP_TRUST_KNOWN_USER = 3,
    LP_TRUST_TRUSTED_USER = 4,
    LP_TRUST_NUISANCE = 5
} LpTrustRank;

/* LpVoiceProcessingSettings — mirrors
 * core/voice/VoiceProcessingSettings.kt exactly. Defaults are
 * the viewer APM defaults: echo cancellation on, AGC on,
 * noise suppression VeryHigh (4). */
typedef struct LpVoiceProcessingSettings {
    int32_t echo_cancellation;        /* viewer VoiceEchoCancellation, default 1 */
    int32_t automatic_gain_control;   /* viewer VoiceAutomaticGainControl, default 1 */
    int32_t noise_suppression_level;  /* 0..4, default LP_VOICE_NS_VERY_HIGH */
} LpVoiceProcessingSettings;

/* LpVoiceModerationParcelView — mirrors
 * VoiceModeration.ParcelView. Null when the parcel's flags
 * were never received: the shell passes parcel_present == 0
 * and the predicate falls through to the estate branch (the
 * viewer's own fall-through). owner_id / group_id are UUID
 * strings ("xxxxxxxx-xxxx-..."), empty when absent; the
 * group id is the parcel-owning group when is_group_owned.
 * voice_restricted is `!flags.has(PF_USE_ESTATE_VOICE_CHAN)`
 * — the parcel has its own voice channel; allows_voice is
 * `flags.has(PF_ALLOW_VOICE_CHAT)`. */
typedef struct LpVoiceModerationParcelView {
    int32_t local_id;
    char owner_id[37];
    int32_t owner_present;
    char group_id[37];
    int32_t group_present;
    int32_t is_group_owned;
    int32_t voice_restricted;
    int32_t allows_voice;
} LpVoiceModerationParcelView;

/* LpVoiceModerationContext — mirrors VoiceModeration.Context.
 * Everything isNearbyChatModerator reads, as values the
 * session supplies (ViewerSession.moderationContext()).
 * group_session_moderator_power is 1 when the local user
 * holds GP_SESSION_MODERATOR in the parcel-owning group
 * (the session reads it from its own group list) — the
 * ONLY group power the predicate queries, because
 * isParcelOwnedByAgent queries only the owner group.
 * region_owner_id is the RegionHandshake SimOwner, empty
 * when absent; is_godlike is always 0 in this core (O62.1)
 * and is carried only so the predicate keeps the viewer's
 * shape. */
typedef struct LpVoiceModerationContext {
    int32_t region_webrtc_enabled;
    int32_t is_spatial_channel;
    int32_t voice_connected;
    int32_t parcel_present;
    LpVoiceModerationParcelView parcel;
    int32_t is_godlike;
    int32_t is_estate_manager;
    char region_owner_id[37];
    int32_t region_owner_present;
    char local_agent_id[37];
    int32_t group_session_moderator_power;
} LpVoiceModerationContext;

/*
 * lp_voice_is_nearby_chat_moderator — the predicate, whole
 * (VoiceModeration.isNearbyChatModerator,
 * llnearbyvoicemoderation.cpp:197-224). Pure: the stub
 * computes it. Returns 1 when the local user may moderate
 * nearby (spatial) voice right now, 0 otherwise, -1 for a
 * NULL context. Gate order is the core's: WebRTC region,
 * spatial channel, voice connected, parcel allows voice
 * (null parcel falls through to the estate branch), then
 * restricted parcel -> parcel owner, else estate.
 * The shell calls this fresh at every menu open (D-VMM-6)
 * — never cached at login, never cached per session.
 */
int32_t lp_voice_is_nearby_chat_moderator(
    const LpVoiceModerationContext* ctx);

/*
 * lp_voice_can_manage_estate — canManageEstate
 * (llviewerregion.cpp:942-947): godlike, estate manager, or
 * the region owner. Pure: the stub computes it. Returns 1/0,
 * -1 for a NULL context.
 */
int32_t lp_voice_can_manage_estate(const LpVoiceModerationContext* ctx);

/*
 * lp_voice_is_parcel_owned_by_agent — isParcelOwnedByAgent
 * (llviewerparcelmgr.cpp:2638-2669): godlike, then the parcel
 * owner, then — for group-owned parcels, where the owner id
 * IS the group id — the GP_SESSION_MODERATOR power in that
 * group. Public land (no owner) is false for everyone but
 * gods. Pure: the stub computes it. Returns 1/0, -1 for a
 * NULL parcel or context. NOTE: for a group-owned parcel the
 * owner id is the group id, so the check reads
 * ctx->group_session_moderator_power against parcel->owner_id;
 * the shell must fill that field from its own group list for
 * the parcel-owning group.
 */
int32_t lp_voice_is_parcel_owned_by_agent(
    const LpVoiceModerationParcelView* parcel,
    const LpVoiceModerationContext* ctx);

/*
 * lp_voice_moderation_context — builds the moderation
 * eligibility context from the session's live state
 * (ViewerSession.moderationContext()), or LP_NOT_LINKED
 * when there is no session (no local id yet — the shell
 * treats that as "not a moderator": no menu, no error).
 * isSpatialChannel is tracked at join, never hardcoded.
 * Returns LP_OK on success.
 */
LpStatus lp_voice_moderation_context(LpVoiceModerationContext* out);

/*
 * The four moderation verbs — VoiceSession.moderateMute /
 * moderateUnmute / moderateMuteAll / moderateUnmuteAll.
 * Fire-and-forget: the POST carries no result; the effect
 * arrives back over SLData as "m" frames. agent_id is the
 * target avatar's UUID string; the `_all` forms take no id
 * (their POST omits agent_id — the signature enforces it).
 * Returns LP_OK when the POST was sent, LP_NOT_LINKED when
 * the region never granted the cap (fail-closed, no POST —
 * the honest case on OpenSim) or there is no session.
 * The base collapses "cap not granted" and "POST failed"
 * into the same false, so this contract does too: the
 * shell reports LP_NOT_LINKED as "Voice moderation is not
 * available in this region." and never invents a finer
 * distinction (open item O-U62-1 in the parameters doc).
 */
LpStatus lp_moderate_mute(const char* agent_id);
LpStatus lp_moderate_unmute(const char* agent_id);
LpStatus lp_moderate_mute_all(void);
LpStatus lp_moderate_unmute_all(void);

/*
 * lp_voice_self_moderator_muted — the last emitted
 * VoiceEvent.SelfModeratorMuted value, polled (the event
 * number itself is decided at the W12b claim — no number
 * is invented here). Writes 1 when a moderator muted the
 * local user, 0 when unmuted (or never muted). Returns
 * LP_OK on success, LP_NOT_LINKED when there is no
 * session to poll. The shell maps the value onto the
 * viewer's NearbyVoiceMutedByModerator notification + the
 * PTT cut display, and NEVER re-enables the microphone
 * on the unmute half — the user presses push-to-talk
 * again. The multiagent case never cuts the mic.
 */
LpStatus lp_voice_self_moderator_muted(int32_t* out_muted);

/*
 * lp_voice_processing_parse — parses the per-account file
 * format (`# linkpoint-voice-processing-settings v1`,
 * VoiceProcessingSettings.parse). Pure: the stub computes
 * it. Tolerant by design: blank lines, `#` comments and
 * unknown keys are ignored; a missing or unparseable value
 * fails safe to its default, and a noise level outside
 * 0..4 clamps into range — a bad file can never silently
 * disable processing. Returns LP_OK and always fills
 * `out` (defaults when the text is NULL/empty); returns
 * LP_INVALID_ARGUMENT only for a NULL `out`.
 */
LpStatus lp_voice_processing_parse(const char* text,
                                   LpVoiceProcessingSettings* out);

/*
 * lp_voice_processing_serialize — serializes the settings
 * to the per-account file format
 * (VoiceProcessingSettings.serialize). Pure: the stub
 * computes it. Exact bytes: the `# linkpoint-voice-
 * processing-settings v1` header line, then
 * echo_cancellation=<true|false>,
 * automatic_gain_control=<true|false>,
 * noise_suppression_level=<0..4>, one per line. Returns
 * LP_OK, LP_INVALID_ARGUMENT for a NULL settings/out, a
 * noise level outside 0..4, or an `out` buffer too small
 * for the text.
 */
LpStatus lp_voice_processing_serialize(
    const LpVoiceProcessingSettings* settings,
    char* out, size_t out_len);

/*
 * lp_voice_processing_get_settings — the session's current
 * voice-processing settings (ViewerSession.
 * voiceProcessingSettings StateFlow). Returns LP_OK on
 * success, LP_NOT_LINKED when there is no session.
 */
LpStatus lp_voice_processing_get_settings(
    LpVoiceProcessingSettings* out);

/*
 * lp_voice_processing_update_settings — hands new settings
 * to the session mid-session (ViewerSession.
 * updateVoiceProcessingSettings + VoiceSession.
 * applyVoiceProcessing, best-effort); the engine applies
 * them where its platform allows, and the session
 * serializes them to the per-account file. Returns LP_OK
 * on success, LP_INVALID_ARGUMENT for a NULL settings or
 * a noise level outside 0..4 (validated at the boundary
 * first, even against the stub), LP_NOT_LINKED when there
 * is no session. The APM itself is the engine's (U-32's
 * half): this call hands the settings over, it does not
 * run DSP.
 */
LpStatus lp_voice_processing_update_settings(
    const LpVoiceProcessingSettings* settings);

/*
 * lp_voice_processing_apply — hands settings to the voice
 * engine mid-session (VoiceSession.applyVoiceProcessing ->
 * VoiceEngine.applyVoiceProcessing, a default no-op until
 * the U-32 engine half lands). Returns LP_OK when the
 * engine accepted them, LP_NOT_LINKED when there is no
 * session/engine. Best-effort by design: the engine never
 * throws across this boundary.
 */
LpStatus lp_voice_processing_apply(
    const LpVoiceProcessingSettings* settings);

/*
 * lp_voice_trust_rank_for — the rank for one avatar, from
 * client-side inputs only (TrustRank.forAvatar). Pure: the
 * stub computes it. age_days is -1 when the account age is
 * unknown (no profile fetched yet) — unknown age never
 * promotes above Visitor on its own. A friend is at least
 * a User, whatever their age; Trusted User needs a year of
 * age AND a friend or a shared group. Locally blocked or
 * muted (our own mute list) is always Nuisance. The rank
 * is a display badge plus local defaults — never
 * moderation power.
 */
LpTrustRank lp_voice_trust_rank_for(int64_t age_days,
                                    int32_t is_friend,
                                    int32_t shared_group_count,
                                    int32_t locally_blocked_or_muted);

/*
 * lp_voice_trust_rank_label — the nameplate badge text for
 * a rank ("Visitor" / "New User" / "User" / "Known User" /
 * "Trusted User" / "Nuisance"). Pure: the stub computes it.
 * Returns LP_OK, LP_INVALID_ARGUMENT for an out-of-range
 * rank or a NULL/zero-length `out`.
 */
LpStatus lp_voice_trust_rank_label(LpTrustRank rank,
                                   char* out, size_t out_len);

/*
 * lp_voice_suggest_local_mute — whether the local client
 * should mute this participant by default (TrustRank.
 * suggestLocalMute): always for Nuisance; for a brand-new
 * stranger (Visitor) only in a crowded parcel (>=
 * LP_TRUST_CROWD_THRESHOLD participants). Pure: the stub
 * computes it. Returns 1/0, -1 for an out-of-range rank.
 * This is a LOCAL mute-list action (applied by the shell
 * via setPeerMuted) — not a moderator action, and it
 * appears nowhere in the moderation menu.
 */
int32_t lp_voice_suggest_local_mute(LpTrustRank rank,
                                    int32_t participant_count);

/* ---- E-3 renderer remainder: Filament point/spot lights -------- */
/*
 * Contract for the base's E-3 renderer-remainder surface:
 * the nearby punctual lights become Filament light entities.
 * Landed in Kaleaon/Linkpoint-Android main 022cacfc (local
 * feca2e9, tree e95b75c8; Android sessions 238/239 COMPLETE
 * ~01:40 CST Dec 1, 2026). Source of truth (read-only, do
 * not modify the Android trunk):
 *   core/scene/FilamentLights.kt — FilamentLightSpec,
 *     filamentIntensityCandela, spotConeAngles,
 *     resolveFilamentLights, LIGHT_FAR_CLIP,
 *     MAX_SYNCED_LIGHTS, SPOT_CONE_MIN_RAD/MAX_RAD,
 *     FILAMENT_INTENSITY_CALIBRATION
 *   core/scene/LightParams.kt — LightCandidate / NearbyLight
 *     (rotation + lightImage carried through
 *     selectNearbyLights), legacyDistanceAttenuation,
 *     lightSize, LIGHT_MIN_INTENSITY
 *   app/.../world/WorldRenderer.kt — syncLights (applied-
 *     spec tracking, point<->spot rebuild, castShadows
 *     false, teardown, WorldStats.lights), update() cadence
 *     (scene version change or 500 ms), createLightEntity /
 *     destroyLightEntity
 *   core/test/.../FilamentLightsTest.kt — 17/17 vectors,
 *     reproduced in tools/e3_remainder_harness.cpp
 *   Landing record (capture note):
 *     ~/workspace/goals/linkpoint-viewer-new-version-continual-development/
 *       hidden_files/e3-renderer-remainder-s238.md
 *   Design §6 (NEW-VERSION-DESIGN.md): the corrected raw-read
 *     rules, pinned official viewer cf58687
 *     (pipeline.cpp / llvovolume.cpp / deferredUtil.glsl /
 *     spotLightF / pointLightF / multiPointLightF).
 *
 * THE MAPPING (verbatim from FilamentLights.kt — the trunk
 * is a FORWARD renderer, Filament forward+ clustered
 * shading, so the viewer mapping is):
 *   - Selection: lp_nearby_lights_select in DEFERRED mode
 *     (farClip = LP_FILAMENT_LIGHT_FAR_CLIP 256f =
 *     RenderFarClip; featuretable high 256 / Scenegate 256),
 *     capped at LP_FILAMENT_MAX_SYNCED_LIGHTS = 256 =
 *     RenderLocalLightCount default, closest first. The
 *     viewer's 16-per-pass uniform-array batching
 *     (LL_DEFERRED_MULTI_LIGHT_COUNT,
 *     renderDeferredLighting :8833-8867) is a deferred-
 *     G-buffer artefact with NO forward analogue — Filament
 *     clusters all scene lights (Engine max 2048), so the
 *     trunk's batching IS the selection + 256 cap.
 *   - Position: the drawable agent position, NO offset
 *     (renderDeferredLighting :8718-8719/:8807/:8881;
 *     getPositionAgent lldrawable.cpp:1710-1730).
 *   - Spot direction: the prim -Z after the render rotation
 *     (setupHWLights pipeline.cpp:5940-5944, comment "this
 *     matches deferred rendering's object light
 *     direction"; setupSpotLight :9136-9144).
 *     direction = rotation x (0,0,-1), normalised.
 *   - Spot cone: outer = fov/2 (vertical half-angle; the
 *     viewer's cone is the projection frustum — fov shapes
 *     the projection matrix on the C++ side, setupSpotLight
 *     :9130-9194, and the shader only tests proj_tc.x/y in
 *     (0,1), spotLightF :162-163). Inner = outer: a hard
 *     edge, matching the viewer's binary cone test; the
 *     projection texture's soft edge is lost until the
 *     projector pass lands. Rectangular projector (aspect =
 *     prim width/height) -> circular Filament cone is a
 *     documented deviation (vertical angle kept).
 *     mCutoff stays unused, as in the viewer (no deferred
 *     caller).
 *   - Intensity: the viewer bakes intensity into RGB
 *     (getLightLinearColor() = linear RGB x alpha,
 *     llvovolume.cpp:3286-3297) and multiplies by x3.25 in
 *     the deferred PBR shaders (pointLightF :109,
 *     spotLightF :176/:183, multiPointLightF :118).
 *     Filament splits colour and intensity, so the trunk
 *     passes linear RGB as colour and the calibrated
 *     candela as intensityCandela (see
 *     lp_filament_intensity_candela).
 *   - Projection texture / focus / ambiance: NOT applied
 *     by the Filament entity — Filament 1.53.4 LightManager
 *     has no light-cookie / projection-texture API; a spot
 *     renders as a plain cone. The texture id rides in
 *     LpFilamentLightSpec.projection_texture for the
 *     projector pass, declared in its own section below
 *     (cycle 29): the resolver + texture-coordinate math
 *     live there; the material-side postLighting term that
 *     CONSUMES them is the next chunk (Android session 246,
 *     in flight), NOT this section.
 *   - Fade: LIGHT_FADE_TIME = 0.2f scales colour ONLY in
 *     the forward path (setupHWLights :5877-5895); the
 *     deferred passes use getLightLinearColor() with NO
 *     fade factor, so there fade gates membership only.
 *     The trunk is forward, so its syncLights ticks the
 *     fader every frame and multiplies intensityCandela by
 *     the frame visibility — but that per-frame entity-
 *     intensity scaling is the FUTURE fade chunk, NOT this
 *     one: lp_sync_lights below takes specs only and
 *     reconciles entities; the fade application extends
 *     this call (or adds a tick call) in that chunk, it is
 *     not smuggled in here. The cycle-12 fade set (which
 *     gates membership) is the input side of that chunk.
 *
 * Traps NOT copied from the first (wrong) capture:
 *   - mCutoff unused in the deferred spot path (forward
 *     hard-codes SpotCutoff 90 + SpotExponent 2); the cone
 *     comes from the projection fov, never from mCutoff.
 *   - Intensity baked into RGB (getLightLinearColor = RGB
 *     x alpha); the trunk un-bakes it into colour +
 *     candela — do not pass RGB x alpha as the colour.
 *   - x3.25 in all three deferred PBR shaders;
 *     pbrCalcPointLightOrSpotLight (x3.0) is NOT called by
 *     any deferred shader — do not calibrate to 3.0.
 *   - DEFERRED_LIGHT_FALLOFF = 0.5f at pipeline.cpp:240
 *     (not :228); size = radius x 1.5, falloff uniform =
 *     stored x 0.5.
 *   - 16-per-pass batching is a deferred-G-buffer artefact
 *     with no forward analogue — batching IS selection +
 *     256 cap.
 *
 * Deliberately NOT declared:
 *   - No Filament implementation symbol: no entity, no
 *     LightManager call, no scene graph call. The shell
 *     owns the Filament entities; this contract is the
 *     pure mapping (resolve) + the reconcile state (sync).
 *   - No symbol the base cannot supply yet: resolve takes
 *     the cycle-12 faded-light shape (which the shell
 *     builds from the scene snapshot + worldTransform);
 *     the base still decodes no 0x20/0x40 payloads (only
 *     hasLight) and exports no C ABI at all — see STATUS.
 *   - No projection-texture / focus / ambiance application,
 *     no fade-tick symbol (future chunk, see above). The
 *     spot-shadow symbol the viewer has (2 spot shadow maps
 *     gated by RenderShadowDetail > 1) is declared in its own
 *     section below (cycle 25) — this note used to say it was
 *     not modelled here.
 *
 * STATUS (Dec 1, 2026): same as every other surface — the
 * base does NOT yet export these symbols. These
 * declarations are the TARGET CONTRACT the base-side
 * export must satisfy. E-3 decode + the Filament mapping
 * live in the Android trunk core, not in base commonMain,
 * so no base-side export exists for them yet either.
 */

/* Far clip for the deferred-mode nearby selection
 * (RenderFarClip; featuretable high 256 / Scenegate 256). */
#define LP_FILAMENT_LIGHT_FAR_CLIP 256.0f
/* Synced-entity cap = RenderLocalLightCount default (viewer)
 * — the trunk's batching. Equals LP_LIGHT_LOCAL_COUNT_DEFAULT. */
#define LP_FILAMENT_MAX_SYNCED_LIGHTS 256
/* Filament's silent minimum spot-cone half-angle, 0.5 deg
 * (LightManager.h). */
#define LP_SPOT_CONE_MIN_RAD 0.00873f
/* Filament's maximum spot-cone half-angle, pi/2
 * (LightManager.h). */
#define LP_SPOT_CONE_MAX_RAD 1.57079632679f
/* Candela calibration constant (see lp_filament_intensity_candela). */
#define LP_FILAMENT_INTENSITY_CALIBRATION 0.64f
/* Filament Engine maximum scene lights (clusters all of them). */
#define LP_FILAMENT_ENGINE_MAX_LIGHTS 2048

/* LpFilamentLightSpec — mirrors FilamentLightSpec exactly:
 * one light as a Filament light entity (world space, linear
 * colour). Colour is linear RGB WITHOUT the intensity baked
 * in (the viewer bakes it; Filament takes colour and
 * candela separately). falloff is the discard radius =
 * radius x 1.5 (lightSize deferred). radius is the
 * LightParams radius (added in Android session 241 — the
 * spot-shadow priority uses it; the Linux mirror carried no
 * radius field before this section). Spot cone half-angles
 * are equal (hard edge) for spots, 0 for points.
 * direction is valid only when has_direction == 1 (spots);
 * points carry (0,0,0) there. projection_texture is the
 * projection-texture UUID string for the projector pass
 * (cycle 29); "" when none / for points. color_a (colour
 * alpha = intensity) and light_falloff (stored falloff x
 * 0.5, the deferred shader uniform) were added in Android
 * session 244 — see the projector section below. */
typedef struct LpFilamentLightSpec {
    int64_t local_id;
    int32_t is_spot;             /* 1 = spot (projection texture) */
    float position[3];           /* world space, NO offset */
    float direction[3];          /* unit, world space; spots only */
    int32_t has_direction;       /* 1 when is_spot == 1 */
    float color_r;               /* linear RGB, intensity NOT baked in */
    float color_g;
    float color_b;
    float intensity_candela;     /* Filament intensityCandela */
    float falloff;               /* discard radius = radius x 1.5 */
    float radius;                /* LightParams radius (s241; the
                                  * spot-shadow priority uses it) */
    float spot_inner;            /* radians; 0 for points */
    float spot_outer;            /* radians; 0 for points */
    char projection_texture[64]; /* UUID string; "" when none */
    float color_a;               /* colour alpha = intensity
                                  * (s244); the projector's linear
                                  * colour is color_rgb x color_a */
    float light_falloff;         /* stored falloff x 0.5 (s244;
                                  * DEFERRED_LIGHT_FALLOFF, the
                                  * deferred shader uniform;
                                  * distinct from falloff,
                                  * Filament's falloff distance) */
} LpFilamentLightSpec;

/*
 * lp_filament_intensity_candela — the PURE candela calibration
 * (filamentIntensityCandela): calibrated to the viewer at half
 * the influence size, i.e.
 *   3.25 x legacyDistanceAttenuation(0.5, falloff x 0.5)
 *        x 0.64 x radius^2 x alpha
 * where legacyDistanceAttenuation(d, f) = t^2 x 2 with
 * t = 1 - clamp((d + f) / (1 + f), 0, 1). The 0.64 is exact:
 * at d = size/2 the Filament window (1 - 0.5^4)^2 =
 * 0.87890625 and d^2 = (0.75 x radius)^2 = 0.5625 x radius^2,
 * and 0.5625 / 0.87890625 = 0.64. The two reference points
 * (half-size and full radius) agree within ~7%, so the
 * constant is robust; the SHAPES differ (Filament
 * inverse-square + quartic window vs the viewer's legacy
 * ramp), so brightness diverges near the light (Filament
 * hotter as d -> 0) and at the edge — documented deviation,
 * not a bug. Colour is NOT included — Filament takes it
 * separately via .color(). Pure: no base state is needed, so
 * the stub computes it. Returns 0.0f for a NULL params
 * pointer. Goldens (FilamentLightsTest): ctor defaults
 * (white/1/10/0.75/0) -> 55.008; falloff 0 -> 104.0;
 * falloff 2 -> 26.0; radius 5 + intensity 0.5 -> 6.876;
 * radius 0 -> 0.
 */
float lp_filament_intensity_candela(const LpLightParams* params);

/*
 * lp_spot_cone_angles — the PURE spot cone (spotConeAngles):
 * outer = fov/2 (vertical half-angle; default fov pi/2 ->
 * 45 deg), inner = outer (hard edge — the viewer's cone test
 * is binary). Both clamped to Filament's documented range
 * LP_SPOT_CONE_MIN_RAD..LP_SPOT_CONE_MAX_RAD. A NULL image
 * uses the ctor default fov pi/2 (defensive; a real spot
 * always carries an image block). Pure: no base state is
 * needed, so the stub computes it. Returns 0 on success and
 * fills *inner_out / *outer_out; non-zero when either out
 * pointer is NULL.
 */
int lp_spot_cone_angles(const LpLightImageParams* image,
                        float* inner_out, float* outer_out);

/*
 * lp_resolve_filament_lights — the PURE resolver
 * (resolveFilamentLights): map the (already closest-first)
 * faded nearby lights to Filament entity specs. Applies the
 * LP_FILAMENT_MAX_SYNCED_LIGHTS (256) cap FIRST — the viewer
 * caps mNearbyLights at RenderLocalLightCount before the
 * per-light render skips — then drops the lights the viewer
 * skips at render time: radius <= 0 (renderDeferredLighting
 * :8731 skips s <= 0.001) and effective linear colour x
 * intensity < 0.001 (the intensity gate, calc_light_dist,
 * plus the colour~0 skip, :8726), where effective colour =
 * max(color_r, color_g, color_b). A light is a spot iff it
 * carries an image block with a non-null, non-zero
 * projection texture (isLightSpotlight = mLightTexture.
 * notNull(); a zero-UUID image block is NOT a spot). Spot
 * direction = rotation x (0,0,-1), normalised, from the
 * input's rotation_xyzw (render rotation from the scene
 * worldTransform); points carry no direction and cone 0.
 * falloff = radius x 1.5 (lightSize deferred). Inputs are
 * the cycle-12 faded lights (LpFadedNearbyLight, visibility
 * already applied to params by the fade set — the resolver
 * itself does not fade; the per-frame entity-intensity
 * scaling is the future fade chunk). Pure: no base state is
 * needed, so the stub computes it. Returns 0 on success and
 * fills *out_count (<= out_capacity); non-zero when any
 * pointer is NULL or out_capacity is too small for the
 * produced specs (capacity 256 always suffices — the cap is
 * 256 — so the caller passes LP_FILAMENT_MAX_SYNCED_LIGHTS).
 */
int lp_resolve_filament_lights(const LpFadedNearbyLight* inputs,
                               int32_t count,
                               LpFilamentLightSpec* out,
                               int32_t out_capacity,
                               int32_t* out_count);

/* LpFilamentLightSync — opaque per-session sync state owned
 * by the base (one per region/session; create on login,
 * reset on region change, destroy on logout). Holds the
 * applied-spec map (localId -> spec) and the live entity
 * set; the shell never reads its fields. */
typedef struct LpFilamentLightSync LpFilamentLightSync;

/*
 * lp_sync_lights_create / lp_sync_lights_destroy — own one
 * sync state. create returns NULL until the export lands
 * (base_not_linked); destroy accepts NULL (no-op). Teardown
 * destroys every light entity (scene.removeEntity +
 * LightManager.destroy + engine.destroyEntity), the same
 * way the trunk's destroyLightEntity does.
 */
LpFilamentLightSync* lp_sync_lights_create(void);
void lp_sync_lights_destroy(LpFilamentLightSync* sync);

/*
 * lp_sync_lights — the reconcile (WorldRenderer.syncLights):
 * given the resolved specs for this frame, create entities
 * for new lights, re-issue only what moved (an unchanged
 * applied spec is left alone — no LightManager call), and
 * destroy entities for lights that left the set. A
 * point<->spot flip destroys + recreates the entity (there
 * is no LightManager.setType); a same-type spec change
 * re-issues position / colour / intensityCandela / falloff
 * and, for spots, direction + spot cone. Every entity is
 * built with castShadows(false). Returns 0 on success,
 * non-zero when sync is NULL / base not linked.
 *
 * CADENCE: the shell calls this on the same gate as
 * syncObjects — scene version change OR 500 ms since the
 * last sync — NOT every frame. (The trunk invokes its
 * syncLights every frame because the fade tick advances by
 * the frame interval; that per-frame tick is the future
 * fade chunk — when it lands, the tick rides inside this
 * call and the 500 ms gate still governs the
 * selection/reconcile. A cadence-gated fade tick would jump
 * 0 -> 1 in a single sync, which is why the two are kept
 * separate until then.) A region change resets the sync
 * state first (the trunk resets its fader on region-handle
 * change; the fade set reset is lp_light_fade_reset).
 */
int lp_sync_lights(LpFilamentLightSync* sync,
                   const LpFilamentLightSpec* specs,
                   int32_t count);

/*
 * lp_sync_lights_count — how many light entities are
 * currently live (WorldStats.lights). Returns the count
 * (>= 0), or -1 when sync is NULL / base not linked.
 */
int lp_sync_lights_count(const LpFilamentLightSync* sync);

/*
 * lp_sync_lights_applied — the applied spec for one light
 * (the last spec reconciled for local_id, or nothing when
 * the light is not tracked). Fills *out and returns 0 when
 * tracked, non-zero when not tracked / base not linked.
 * Exposed so the shell (and the harness) can prove the
 * "only re-issue what moved" rule: an unchanged spec must
 * come back identical after a second sync.
 */
int lp_sync_lights_applied(const LpFilamentLightSync* sync,
                           int64_t local_id,
                           LpFilamentLightSpec* out);

/* ---- Spot shadows (E-3 remainder, design §6) ---------------------- */
/*
 * Contract for the viewer's 2 spot shadow maps, landed in the
 * Android trunk in sessions 241/242 (local 22095e8, remote
 * 5c28af5b; capture note spot-shadows-s241.md; design §6
 * spot-shadows passage, local NEW-VERSION-DESIGN.md). Source of
 * truth (read-only, do not modify the Android tree):
 *   core/scene/SpotShadow.kt — MAX_SPOT_SHADOWS 2, gate ≥ 2,
 *     SHADOW_DETAIL_DEFAULT 2, spotShadowPriority +
 *     selectSpotShadowLights (doubly-offset eval point)
 *   core/test/.../SpotShadowTest.kt — 12/12 vectors, reproduced
 *     in tools/spot_shadow_harness.cpp
 *   app/.../world/WorldRenderer.kt — syncLights shadow-slot
 *     selection + createLightEntity(castsShadow) +
 *     appliedLightShadow rebuild-on-flip; prim Drawn
 *     castShadows(true)/receiveShadows(true); Terrain
 *     castShadows(true); sun castShadows(false)
 *   app/.../data/Prefs.kt — shadowDetail (RenderShadowDetail),
 *     default 2, coerceIn(0, 2)
 *   app/.../ui/MoreScreens.kt — radio rows 0/1/2, viewer labels
 *
 * The rule (pinned official viewer cf58687, spec-capture
 * browser-task:f45bf288 + raw-read follow-up):
 *   - Allocation: allocateShadowBuffer (pipeline.cpp:1004–1010)
 *     allocates exactly 2 spot maps when RenderShadowDetail > 1.
 *   - Selection is NOT nearest and NOT mNearbyLights order —
 *     projected screen pixel area: LLVOVolume::
 *     updateSpotLightPriority (llvovolume.cpp:3334–3352) scores
 *     mSpotLightPriority = gPipeline.calcPixelArea(pos,
 *     LLVector3(r,r,r), *camera), evaluated at a doubly-offset
 *     point (llvovolume.cpp:3342–3350): pos = light position +
 *     (spot direction × r) − (camera at-axis × r) — first pushed
 *     forward along the beam by the radius (:3345–3347), then
 *     pulled back along the camera's forward axis by the same
 *     radius (:3349–3350). getSpotLightPriority is :3329–3331;
 *     the update early-returns during cube snapshots (:3336–3339).
 *   - setupSpotLight (pipeline.cpp:9126, :9195–9245) insertion-
 *     sorts into the 2-slot mTargetShadowSpotLight by priority —
 *     the two largest projected pixel areas win; slot/fade via
 *     PROJECTOR_SHADOW_INDEX (:9205) / PROJECTOR_SHADOW_FADE
 *     (:9207–9213). Cross-fade in generateSunShadow
 *     (pipeline.cpp:9913, :10530–10553).
 *
 * The trunk is FORWARD and the viewer has NO forward-path spot
 * shadows (generateSunShadow returns if !sRenderDeferred,
 * pipeline.cpp:9915), so this is a deliberate forward analogue,
 * not viewer parity: Filament's native shadow-casting spot
 * lights (LightManager.Builder.castShadows) stand in for the
 * viewer's 2 deferred spot maps. The selection rule is ported
 * exactly; the sampling (5-tap pcfSpotShadow, shadowUtil.glsl
 * :73–95) and the PROJECTOR_SHADOW_FADE cross-fade have no
 * Filament analogue — Filament does its own PCF, and a slot
 * change SNAPS (see lp_sync_lights_set_shadow). LightFade still
 * fades the light's intensity; only the shadow snaps.
 *
 *   - Gate: spot shadows run iff shadow detail ≥ 2 (viewer
 *     > 1 ≡ ≥ 2). Level 0 = no shadows; level 1 = Sun/Moon
 *     only in the viewer, currently a NO-OP in the trunk (the
 *     sun stays castShadows(false) — the 4-split sun shadow
 *     chunk is separate and later). Level 3 (variance shadow
 *     mapping, pipeline.cpp:9555) is not a documented viewer
 *     level and is NOT modelled — detail is coerced to 0..2 by
 *     the UI and rejected outside 0..2 by the setter below.
 *   - Priority: the projected-area proxy (radius/distance)² at
 *     the doubly-offset point, with the constant screen factor
 *     divided out — ranking by this value is ranking by pixel
 *     area for a fixed frame. distance is clamped to
 *     LP_SPOT_SHADOW_MIN_DISTANCE (0.001) so a camera sitting
 *     on the evaluation point scores finite instead of infinite.
 *     A non-spot scores 0, a radius ≤ 0 scores 0. There is NO
 *     minimum-priority cutoff in selection: the top 2 spots win
 *     whatever they score (a radius-0 spec can only reach
 *     selection by direct construction — the resolver drops
 *     radius ≤ 0 lights before they become specs).
 *   - Spots only: point lights never win — the viewer's 2 maps
 *     are spot maps only (mShadowSpotLight[2]), and a point
 *     light has no projection frustum to shadow-map.
 *   - Ties keep input order (stable sort, matching the viewer's
 *     insertion sort in setupSpotLight).
 *   - camAt is the camera's forward axis (unit length), taken
 *     from the lookAt target: (target − camPos), normalised —
 *     in the trunk, (targetX, targetY, targetZ + 1) − cam.
 *   - Casters/receivers (Filament builder flags, shell-side —
 *     no symbol here, the shell sets them when it builds the
 *     entities): prim Drawn renderables castShadows(true) +
 *     receiveShadows(true); terrain castShadows(true)
 *     (receiveShadows stays the Filament default true); the
 *     environment dome (sky/water/clouds/stars) stays
 *     false/false; the sun stays castShadows(false).
 *   - Cost: only the ≤ 2 winning spot entities render shadow
 *     maps; the prim/terrain cast flip costs nothing while no
 *     light casts shadows.
 *
 * Deliberately NOT declared:
 *   - No projection-texture / focus / ambiance application
 *     (the projector pass is declared in its own section
 *     below, cycle 29), no sun-shadow
 *     symbol (4 splits, separate/later), no Filament
 *     implementation symbol (no entity, no LightManager call —
 *     the shell owns the Filament entities; this contract is
 *     the pure selection + the shadow-detail preference + the
 *     applied-shadow flag on the sync state).
 *   - No symbol the base cannot supply yet: the base still
 *     decodes no 0x20/0x40 payloads (only hasLight) and exports
 *     no C ABI at all — see STATUS.
 *   - No shadow-map resolution symbol (the viewer derives it
 *     from screen width × RenderShadowResolutionScale; there is
 *     no fixed 1024/2048 px resolution), no PROJECTOR_SHADOW_
 *     FADE cross-fade symbol (no Filament analogue — slot
 *     changes snap), no cube-snapshot rule symbol (the update
 *     early-return during cube snapshots is renderer-internal).
 *
 * STATUS (Dec 1, 2026): same as every other surface — the base
 * does NOT yet export these symbols. These declarations are the
 * TARGET CONTRACT the base-side export must satisfy.
 */

/* The viewer allocates exactly 2 spot shadow maps
 * (pipeline.cpp:1004–1010). */
#define LP_SPOT_SHADOW_MAX 2
/* Spot shadows turn on at RenderShadowDetail ≥ 2 (viewer > 1 ≡ ≥ 2). */
#define LP_SPOT_SHADOW_DETAIL_MIN 2
/* The viewer's RenderShadowDetail default (settings.xml:9461). */
#define LP_SHADOW_DETAIL_DEFAULT 2
/* Shadow-detail levels (viewer UI: 0 None / 1 Sun/Moon / 2 Sun/Moon +
 * Projectors). */
#define LP_SHADOW_DETAIL_NONE 0
#define LP_SHADOW_DETAIL_SUN_MOON 1
#define LP_SHADOW_DETAIL_SUN_MOON_PROJECTORS 2
/* Minimum evaluation distance in lp_spot_shadow_priority — a camera
 * sitting on the evaluation point scores finite instead of infinite. */
#define LP_SPOT_SHADOW_MIN_DISTANCE 0.001f

/*
 * lp_spot_shadow_priority — the PURE projected-area priority
 * (spotShadowPriority): (radius/distance)², where distance is
 * from the camera to the doubly-offset evaluation point
 *   position + direction × radius − cameraAt × radius
 * (llvovolume.cpp:3342–3350), clamped to at least
 * LP_SPOT_SHADOW_MIN_DISTANCE. direction is spec->direction
 * (spots only; a point light has no direction — pass a spec
 * with has_direction == 0 and it scores 0). A NULL spec /
 * camera / camera_at, a non-spot, or a radius ≤ 0 scores 0.
 * Pure: no base state is needed, so the stub computes it.
 * Goldens (SpotShadowTest): (0,0,5) r5 shining −Z, camera at
 * the origin looking −Z -> 1.0; (10,0,0) r2 shining −X -> 4/68,
 * shining −Z -> 0.04, shining +X -> 4/148; camera on the eval
 * point (spot at the origin, r5, shining −Z) -> 25,000,000
 * (finite, clamped distance).
 */
float lp_spot_shadow_priority(const LpFilamentLightSpec* spec,
                              const float camera_xyz[3],
                              const float camera_at_xyz[3]);

/*
 * lp_spot_shadow_select — the PURE slot selection
 * (selectSpotShadowLights): the localIds of the spot lights
 * that cast shadows this frame — spots only, the
 * LP_SPOT_SHADOW_MAX highest priorities, gated on
 * shadow_detail ≥ LP_SPOT_SHADOW_DETAIL_MIN. Ties keep input
 * order (stable sort, matching the viewer's insertion sort).
 * Writes at most LP_SPOT_SHADOW_MAX ids into out_local_ids
 * (at most out_capacity entries); *out_count is the number
 * written. With the gate off (detail 0/1) it writes nothing
 * and returns 0. Pure: no base state is needed, so the stub
 * computes it. Returns 0 on success; non-zero when any
 * pointer is NULL (specs may be NULL only when count == 0),
 * count < 0, out_capacity is negative or too small for the
 * winners, or base not linked.
 */
int lp_spot_shadow_select(const LpFilamentLightSpec* specs,
                          int32_t count,
                          const float camera_xyz[3],
                          const float camera_at_xyz[3],
                          int32_t shadow_detail,
                          int64_t* out_local_ids,
                          int32_t out_capacity,
                          int32_t* out_count);

/*
 * lp_shadow_detail_get / lp_shadow_detail_set — the shadow-detail
 * preference (Prefs.shadowDetail / RenderShadowDetail). get writes
 * the current level (0..2) into *out and returns LP_OK; the stub
 * echoes LP_SHADOW_DETAIL_DEFAULT (2) and returns LP_NOT_LINKED
 * (no session: no live preference). set stores the level; it
 * returns LP_INVALID_ARGUMENT when detail is outside 0..2 (the
 * Android Prefs setter coerces with coerceIn(0, 2) instead — the
 * C boundary validates, and the Qt shell only ever offers 0/1/2
 * through its radio rows, so the two never disagree in practice),
 * LP_NOT_LINKED when there is no session. Takes effect on the
 * next light sync, no restart.
 */
LpStatus lp_shadow_detail_get(int* out);
LpStatus lp_shadow_detail_set(int detail);

/*
 * lp_sync_lights_set_shadow / lp_sync_lights_shadow — the applied
 * shadow flag on the sync state (WorldRenderer.appliedLightShadow):
 * whether a tracked light's entity was built with
 * castShadows(true). set_shadow records the flag for local_id;
 * a flip of the flag (winning or losing one of the 2 slots)
 * rebuilds the entity on the next sync — Filament 1.53.4
 * LightManager has no setCastShadows (only Builder.castShadows,
 * LightManager.h:465), so the slot change SNAPS (recorded
 * deviation: the viewer's PROJECTOR_SHADOW_FADE cross-fade has
 * no trunk analogue; LightFade still fades the light's
 * intensity, only the shadow snaps). set_shadow returns 0 on
 * success, non-zero when sync is NULL, local_id is not tracked,
 * casts_shadow is outside 0/1, or base not linked. shadow
 * reads the flag into *casts_shadow_out (1 = castShadows(true),
 * 0 = false) and returns 0 when tracked, non-zero when not
 * tracked / base not linked (the out value is left untouched).
 * The shell calls set_shadow once per frame per spec, right
 * after lp_spot_shadow_select, before lp_sync_lights.
 */
int lp_sync_lights_set_shadow(LpFilamentLightSync* sync,
                              int64_t local_id,
                              int32_t casts_shadow);
int lp_sync_lights_shadow(const LpFilamentLightSync* sync,
                          int64_t local_id,
                          int* casts_shadow_out);

/* ---- U-64 in-viewer account creation ----------------------------- */
/* Contract for the U-64 surface (design §14 U-64; Windows
 * session 175 shell spec hidden_files/u64-account-creation-
 * spec.md §§0–14, read in full this cycle). The mechanism is
 * pinned from the official viewer's own source (main branch):
 * LLPanelLogin::onClickSignUp opens LLFloaterJoin, a modal
 * floater (1024x768, single instance, no title/close/
 * minimize/resize, centred, scroll-wrapped, trusted_content
 * off, screen darkened 0.8) whose LLMediaCtrl loads the
 * JoinURL; the join page talks back through a
 * secondlife:///app/floaterjoin/{ACTION} SLapp bridge
 * (handler marked sensitive — the join password must never
 * reach the log): close hides the floater; tos / tc /
 * privacy open separate web_modal floaters; join/<username>/
 * <password> fills the login panel's username + password
 * fields, sets remember-name + remember-password, and
 * enables login — the user then logs in normally (normal
 * login hashing; the viewer never stores the handoff
 * password beyond the form field).
 *
 * DECISION D-U64-L1 (this chunk decides the design U-64 open
 * question "core vs shell for the URL constants + parser"):
 * the four URL constants, the scheme/action parser and the
 * system-grid gate live in commonMain as PURE functions, so
 * every shell intercepts identically; the shell owns the web
 * frame, the modal, the sheets and the prefill application.
 * The Windows spec's §9 "zero new C-ABI names" is the
 * WinUI shell's claim scope (its flow is pure shell); this
 * Linux target contract PROPOSES these pure symbols for the
 * base export, and the C-ABI claim session decides the
 * freeze (they are pure string functions — no session, no
 * network, no storage — so they cost the claim nothing but
 * names). Until the export lands the stub computes them.
 *
 * LANDING ORDER (design §14 U-64): (1) Create-account entry
 * on the login screen, gated to system grids; (2) modal web
 * sheet + scheme interceptor (5 actions, no-log); (3) ToS /
 * Privacy sheets; (4) credential prefill into the login form;
 * then normal login -> U-56 onboarding (LoginResult.firstLogin
 * is the grid's first-login-ever flag, NOT the install
 * first-run flag).
 */

/* The five URLs, pinned from the official viewer's settings.xml
 * (survey §0; viewer-settings.md JoinURL default) and
 * panel_login.xml. The shell hardcodes these defaults — there
 * is no user-facing JoinURL setting in M2 and no settings.xml
 * on the shell to read them from. The forgot-password URL was
 * pinned by the core landing (JoinFlow.FORGOT_PASSWORD_URL,
 * base remote main 0f915818, tree 002f389d) — G-U64-1 is
 * CLOSED (cycle 26): it is `http` as shipped, carried
 * verbatim, never upgraded to https by the contract; a shell
 * that prefers https owns that decision. The button opens it
 * in the EXTERNAL browser, never in a floater. */
#define LP_JOIN_URL     "https://join.secondlife.com/"
#define LP_JOIN_TOS_URL "https://lindenlab.com/tos"
#define LP_JOIN_TC_URL  "https://lindenlab.com/legal/second-life-terms-and-conditions"
#define LP_JOIN_PRIVACY_URL "https://lindenlab.com/privacy"
#define LP_FORGOT_PASSWORD_URL "http://secondlife.com/account/request.php"

/* The SLapp bridge prefix, intercepted BEFORE the frame
 * navigates (spec §4.2): exactly
 * "secondlife:///app/floaterjoin/" — three slashes,
 * lowercase scheme and path. Anything else under
 * "secondlife:///" is NOT intercepted. */
#define LP_JOIN_BRIDGE_PREFIX "secondlife:///app/floaterjoin/"

/* Modal geometry (spec §3.1): the official floater_join.xml
 * reference size, and the official 0.8 screen-darkening
 * overlay behind it (pinned from the settings reference,
 * not a Linkpoint choice). The Linux shell caps the modal
 * at the login window's client size minus a 32 px margin
 * per side on smaller windows, keeping the aspect ratio
 * (D-U64-8, translated to Qt — see
 * docs/U64-ACCOUNT-CREATION-PARAMETERS.md). */
#define LP_JOIN_MODAL_WIDTH  1024
#define LP_JOIN_MODAL_HEIGHT 768
#define LP_JOIN_MODAL_DIM_OPACITY 0.8f

/* LpJoinAction — what lp_join_action_parse found in a URL.
 * NONE means "not intercepted" (a normal web URL, or a
 * secondlife:/// URL outside the floaterjoin prefix — the
 * frame loads it / leaves it alone, spec T10/T11/T12).
 * IGNORED means a floaterjoin action the shell does not
 * know (T9) — the modal stays open, no error line; unknown
 * actions are the page's future, not the shell's present.
 * REJECTED means a malformed join handoff (T7/T8/T15/T16)
 * — the modal shows "The account page sent a reply the
 * viewer couldn't use." and stays open; the rejection is
 * local and silent in the log (no URL, no content). */
typedef enum LpJoinAction {
    LP_JOIN_ACTION_NONE = 0,
    LP_JOIN_ACTION_CLOSE,
    LP_JOIN_ACTION_TOS,
    LP_JOIN_ACTION_TC,
    LP_JOIN_ACTION_PRIVACY,
    LP_JOIN_ACTION_JOIN,
    LP_JOIN_ACTION_IGNORED,
    LP_JOIN_ACTION_REJECTED
} LpJoinAction;

/* LpJoinPrefill — the credential handoff, form fields ONLY
 * (spec §6). lp_join_action_parse fills this on a valid
 * join/<username>/<password>; the shell copies it straight
 * into the login form's AVATAR NAME TextBox + PASSWORD
 * PasswordBox and NOWHERE else: never to the DPAPI store,
 * never to a profile, never to the log, never to a string
 * that could be formatted into an error message. If the
 * user closes the app without logging in, the password is
 * gone — that is the rule, not a bug. The 256-byte buffers
 * are shell-side storage, NOT a protocol limit (SL
 * usernames are far shorter; the password is whatever the
 * page sent). There is deliberately NO storage symbol and
 * NO log symbol for this struct anywhere in this header —
 * the handoff password has no other destination.
 * `remember_name` / `remember_password` are the
 * CredentialPrefill parity fields (core JoinFlow.kt):
 * setCredentialFields sets BOTH true, and
 * lp_join_action_parse fills both 1 on every JOIN
 * (cycle 26, D-U64-L6). They are CARRIED, not honoured:
 * remember-name maps onto the shell's existing saved-profile
 * store (§2.6.3 of the parameters doc); remember-password
 * still has no M2 effect (K-U64-4) — the shell has no
 * password store to set it on, so the flag is acknowledged
 * and dropped, and the password lives in the form field for
 * this login attempt only. A future opt-in for password
 * storage is a Joe/design decision (G-U64-11), not smuggled
 * in through this handoff. */
typedef struct LpJoinPrefill {
    char username[256];
    char password[256];
    int32_t remember_name;     /* 1 from parse (CredentialPrefill.rememberName) */
    int32_t remember_password; /* 1 from parse (CredentialPrefill.rememberPassword) */
} LpJoinPrefill;

/*
 * lp_is_second_life_login_server — the system-grid gate
 * (spec §7; design §14 U-64 isSystemGrid()). Returns 1
 * iff `login_url` has a host of lindenlab.com or
 * secondlife.com, or a subdomain of either — the oracle
 * is base Login.kt:139-143 isSecondLifeLoginServer, and
 * the evil-host vectors are LoginTest.kt:52-53. The host
 * match is case-insensitive; a port is stripped before
 * the match; a missing scheme is tolerated (the whole
 * string up to the first '/' is taken as the host). Agni
 * and Aditi pass; OSgrid, Kitely and every custom grid
 * fail; lindenlab.com.evil.example and notlindenlab.com
 * are false. The login panel's LINKS row (CREATE ACCOUNT
 * + FORGOT PASSWORD?) is visible iff this returns 1 for
 * the SELECTED grid — hidden, never greyed, when it
 * fails, and recomputed immediately on grid switch. The
 * gate never depends on network state. DRIFT WARNING
 * (G-U64-12): this duplicates the base's rule — if the
 * base's rule ever changes, this copy must follow in the
 * same session.
 */
int lp_is_second_life_login_server(const char* login_url);

/*
 * lp_is_forgot_password_available — whether the login
 * screen offers "Forgot password?" for this grid. The
 * SAME gate as account creation (core
 * JoinFlow.isForgotPasswordAvailable delegates to
 * isAccountCreationAvailable; the official viewer's
 * forgot_password_text visibility rides the same
 * isSystemGrid() check): Linden-hosted recovery only
 * makes sense on Linden grids. Returns 1 iff
 * lp_is_second_life_login_server(login_url) is 1.
 * (Cycle 26, D-U64-L4; G-U64-1 CLOSED.)
 */
int lp_is_forgot_password_available(const char* login_url);

/*
 * lp_forgot_password_url — the password-reset page:
 * LP_FORGOT_PASSWORD_URL verbatim ("http://
 * secondlife.com/account/request.php", http as shipped —
 * do NOT upgrade to https in this contract; a shell that
 * prefers https owns that decision). The shell opens it
 * in the EXTERNAL browser (QDesktopServices::openUrl),
 * NEVER in the JOIN modal and never in a WebEngine sheet
 * — there is no floater symbol for it, by design.
 * Returns the constant; never NULL.
 */
const char* lp_forgot_password_url(void);

/*
 * lp_join_action_parse — the SLapp bridge interceptor
 * (spec §4.2, D-U64-5). Parses `url` against the
 * LP_JOIN_BRIDGE_PREFIX and returns the action; on JOIN
 * it fills *prefill with the decoded username + password
 * (and remember_name = remember_password = 1).
 * Parse rules, core-faithful to JoinFlow.parse (base
 * remote main 0f915818, tree 002f389d; cycle 26, D-U64-L5
 * — the cycle-20 rules below are SUPERSEDED wherever they
 * differ; the cycle-20 record stands as history):
 *   - The SCHEME is case-insensitive (URI schemes are):
 *     "SECONDLIFE:///app/floaterjoin/close" parses to
 *     CLOSE. The PATH is case-sensitive: "app" /
 *     "floaterjoin" / the action word must match exactly,
 *     lowercase (T12: .../FloaterJoin/close is NOT
 *     intercepted; "Close" is an unknown action).
 *     G-U64-5 is CLOSED by this pin.
 *   - The form is three slashes (empty host): a URL
 *     shorter than 14 chars, or one whose 14th char is
 *     not '/', is NOT intercepted (two-slash
 *     "secondlife://app/..." has host "app").
 *   - A query ('?') or fragment ('#') suffix is stripped
 *     BEFORE matching: ".../close?x=1" parses to CLOSE.
 *   - SPLIT FIRST, THEN percent-decode each segment:
 *     the path is split on '/'; EMPTY segments are
 *     dropped; each remaining segment is then
 *     percent-decoded (%20 -> space, %2F -> '/',
 *     %40 -> '@'). A %2F inside a segment therefore
 *     stays INSIDE that segment — it cannot smuggle an
 *     extra segment. '+' is NOT a space in a path
 *     segment (only %20 is); a '%' not followed by two
 *     hex digits REJECTS the whole parse (malformed %
 *     escapes fail, they are never left literal).
 *   - `join` needs AT LEAST a username and a password
 *     segment (segments[3] and [4]); further segments
 *     are IGNORED, exactly as the official handler reads
 *     only params[1] and params[2] — "join/a/b/c" is a
 *     JOIN of ("a", "b") (T15, corrected cycle 26; the
 *     cycle-20 "exactly two segments" rule is superseded).
 *     One segment (T7) or zero segments (T8) are
 *     REJECTED. Trailing segments after a no-argument
 *     action are likewise ignored ("close/extra" is
 *     CLOSE — G-U64-L3, confirmed by the core).
 *   - Deliberate tightening (core D64.3): a BLANK
 *     username (empty, or whitespace-only after
 *     decoding — "join/%20/pass" is REJECTED) or an
 *     EMPTY password ("join/user/" is REJECTED) refuses
 *     the handoff. A whitespace-only password
 *     ("join/user/%20", password " ") is NOT empty and
 *     is accepted — the core checks password.isEmpty(),
 *     not isBlank(). The cycle-20 G-U64-L2 rule ("empty
 *     password accepted") is SUPERSEDED (cycle 26,
 *     D-U64-L3).
 *   - An unknown action (T9) is IGNORED, not an error.
 *   - A URL not starting with the prefix returns NONE
 *     (T10/T11) — normal web navigation is never
 *     intercepted. A bare prefix (no action word) is
 *     IGNORED.
 *   - The username is copied VERBATIM (T14: ruth.resident
 *     stays ruth.resident — no parseName normalisation
 *     at prefill time; the normal login path validates
 *     it when the user presses CONNECT TO GRID).
 *   - A username containing a literal '/' arrives via
 *     %2F (G-U64-6: join/user%2Fname/pass -> "user/name");
 *     SL usernames cannot contain '/', so the prefill
 *     carries an invalid name into the form and the
 *     normal login validation rejects it — harmless.
 * On REJECTED / IGNORED / NONE, *prefill (when non-NULL)
 * is left UNTOUCHED. When `prefill` is NULL and the
 * action is JOIN, REJECTED is returned (the handoff has
 * nowhere to go). When `url` is NULL, NONE is returned.
 * NO-LOG: this function never logs, and no caller may
 * log its inputs or the filled prefill — the password
 * travels in the URL in plaintext (spec §4.3).
 */
LpJoinAction lp_join_action_parse(const char* url,
                                  LpJoinPrefill* prefill);

/*
 * DELIBERATELY NOT DECLARED in this chunk (spec §§1/8/9,
 * K-U64-2, K-U64-4 — do not add them without the chunk
 * that owns them):
 *   - NO lp_grid_create_account reuse: the header-draft
 *     §8 reservation is the OFFLINE-GRID local-account
 *     feature (create an account on your own OpenSim
 *     grid), a different feature with a different
 *     meaning and no password parameter. It is NOT
 *     reused for the Linden web join, which takes a
 *     password through a URL and must never take one
 *     through the C ABI. The reservation stays the
 *     offline-grid spec's, untouched by this chunk.
 *   - NO Registration API symbols (check_name /
 *     create_user / get_last_names): the legacy SL wiki
 *     API (~2008) is NOT the viewer path and must not
 *     be built against. There is ONE endpoint, the
 *     JoinURL web page — no signup API client exists.
 *   - NO web-view / renderer symbols: the web frame
 *     (Qt WebEngine where available, else the system
 *     browser — see the parameters doc) is pure shell;
 *     the base has no web-view seam and gains none
 *     here.
 *   - NO stored-password symbols: the LpJoinPrefill
 *     remember_password flag is CARRIED (parity,
 *     D-U64-L6) but remember-password still has no M2
 *     effect (K-U64-4) — the shell has no password
 *     store to set it on, so the flag is acknowledged
 *     and dropped; the password lives in the form field
 *     for this login attempt only. A future DPAPI opt-in
 *     is a Joe/design decision (G-U64-11), not smuggled
 *     in through this handoff.
 *   - NO login-call symbol: the prefill logs in through
 *     the EXISTING lp_login_async / lp_login path with
 *     the existing LpLoginRequest — the prefill changes
 *     NOTHING about the login call.
 *   - NO onboarding symbol: after a successful first
 *     login (LoginResult.firstLogin == true) the U-56
 *     onboarding mode engages per its own rules (core
 *     landed; shell trim still to come, G-U64-10). The
 *     join flow hands off via firstLogin and builds no
 *     onboarding UI of its own.
 * ================================================================== */

/* ================================================================== *
 * U-67 recording-consent privacy flag (design §14 U-67;
 * Windows session-178 shell spec
 * `u67-recording-consent-spec.md` §§0–14, read in full
 * this cycle; design §14 U-67 survey passage
 * NEW-VERSION-DESIGN.md:3056–3110, re-read). TARGET
 * CONTRACT — same standing as every section above: the
 * base exports no C ABI yet, so this is a documented
 * target contract the base-side export must satisfy; it
 * is NOT a live link. Specified in
 * docs/U67-RECORDING-CONSENT-PARAMETERS.md; harness in
 * tools/u67_recording_consent_harness.cpp.
 *
 * What U-67 is. WolfViewer's "Don't include me in other
 * people's recordings" (7.2.5.113 "Space Dragon",
 * published 2026-11-25): a privacy preference; other
 * viewers that honour it show a grey shape instead of
 * the resident, name tag hidden; the recorder is told
 * how many nearby people opted out (a count, never
 * names); your own screen still shows everyone. The
 * design entry (design §14 :2276) reads: "Shell
 * preference + a presence flag on the session. Quick.
 * Fits the clean record (§15 R-11)." Games extension:
 * built-in video capture is U-73 and honours this flag
 * — opted-out avatars render as grey shapes in the
 * capture, the same rule as WolfViewer. Re-rate (spec
 * §0, Apple session 308 survey): Quick (local) +
 * blocked (interop) until a distribution channel
 * exists — the local half is what this contract ships;
 * cross-viewer honouring is out of v1 pending a
 * standard (O-U67-1, Joe's call — NOT decided here).
 *
 * C-ABI CONSUMPTION (spec §7 — 0 new names from this
 * spec; it consumes the B8.17 claim exactly as
 * `b8-17-claim-prestage.md` §5 pre-stages it):
 *   - `lp_set_recording_consent` — the action (bool in
 *     the spec; int 0/1 in this header, which uses int
 *     for booleans throughout). §2.2 — the shell
 *     preference carried into the session;
 *     last-write-wins; no wire traffic in v1.
 *   - `lp_nearby_json` — the nearby snapshot getter
 *     (session-window spec §9.2 shape); the consent
 *     field rides each avatar object (D-B8.17.1). The
 *     name is PRE-EXISTING in the base's session-window
 *     surface — this header's first declaration of it,
 *     not an invented name. Field name + polarity are
 *     pinned at the B8.17 claim (O4); this contract
 *     RECOMMENDS `recording_consent` with the §2.1
 *     polarity, matching the frozen action name, and the
 *     claim governs if it pins otherwise (O-U67-2).
 *   - `lp_get_recording_consent` — the session-flag
 *     read, added by THIS chunk at the task's direction
 *     (the brief's "recording-consent get"): core owns
 *     the in-memory session flag (the `transcriptConsent`
 *     shape — `ChatHistory.kt:907`, a plain var the shell
 *     sets, core enforces at the point of use); the shell
 *     reads it back through this getter. The freeze
 *     owns the name — if the B8.17 claim decides the get
 *     is shell-side state only, this header drops it.
 * FREEZE DELTA (recorded, NOT decided here — the
 * freeze is the C-ABI claim's job): +1 action
 * (lp_set_recording_consent — B8.17's 1 action, already
 * inside the scan's firm +14, freeze 152 stands) +1
 * getter (lp_get_recording_consent, this chunk) +1
 * getter declaration (lp_nearby_json — pre-existing
 * base name, first declaration in this header).
 *
 * POLARITY (spec §2.1, D-U67-4 — the table, never an
 * inline `!` at a call site):
 *   Toggle OFF (default) -> stored recording_consent
 *     true  -> lp_set_recording_consent(1) -> self row
 *     carries true (consents).
 *   Toggle ON (opted out) -> stored recording_consent
 *     false -> lp_set_recording_consent(0) -> self row
 *     carries false (opted out).
 * K-U67-3 (load-bearing): O16's "defaults off" is the
 * OPT-OUT, i.e. `recording_consent` defaults TRUE —
 * consent to be recorded is given by default. Any
 * reader that inverts this would grey every Linkpoint
 * user out of every other Linkpoint user's recordings
 * on first run. LP_RECORDING_CONSENT_DEFAULT is 1.
 *
 * WRITE ORDER + SESSION LIFECYCLE (spec §2.2):
 *   - Toggle flipped, live session exists: write the
 *     store key, then call lp_set_recording_consent
 *     immediately. Last-write-wins, never blocks on
 *     the network.
 *   - Toggle flipped, no session (pre-login Settings):
 *     write the store key only. There is no session
 *     flag to set — the action returns LP_NOT_LINKED
 *     with no session (see the LP_NOT_CONNECTED note
 *     below). The value is pushed at the next login.
 *   - Login: after the session exists, push the stored
 *     value once via lp_set_recording_consent — always,
 *     even when the stored value is the default true
 *     (explicit push, no "skip if default" cleverness).
 *   - Logout / disconnect: the session flag is cleared
 *     with the session (like every other session flag).
 *     The store key persists — the next login re-pushes
 *     it (T17).
 *   - Fresh install (no key): toggle OFF, consent
 *     true. No key is created until the first live flip
 *     (D-U67-6 — a disabled control must not write
 *     state that pretends to be live).
 * LP_NOT_CONNECTED NOTE: B8.17 names the no-session
 * return LP_NOT_CONNECTED; this header has no such
 * enumerator — LP_NOT_LINKED is the header's no-session
 * code (the LOD UI section's LpStatus, used by every
 * session call since cycle 14) and is what the action
 * returns here. The claim reconciles the name if it
 * pins LP_NOT_CONNECTED as a distinct code.
 *
 * PERSISTENCE (spec §2.1, D-U67-5): shell owns the
 * file, core owns the session flag. The value persists
 * per account in the shell settings store under key
 * `recording_consent`, scoped by the account slug —
 * the same scoping the login profiles use. If the store
 * cannot scope per-account, the claim session adds a
 * dedicated per-account file and records it; an
 * identity-bound preference is never silently shared
 * per-machine. Linux: `~/.config/linkpoint/` (XDG),
 * per-account file — see the parameters doc §2.
 *
 * THE FLAG NEVER TRAVELS TO THE GRID IN v1 (spec §2.1,
 * D-U67-7): no outbound send — not on toggle, not on
 * login, not on region crossing. The `AgentUpdate`
 * state-byte carrier hypothesis is REFUTED (`Messages.
 * kt:456` hardcodes the state byte to 0; no recording
 * bit is defined anywhere; a sim-side reader for a new
 * bit does not exist on Linden's closed sim).
 * `UpdateAgentInformation` carries only the maturity
 * preference and does not exist on OpenSim at all. The
 * shell never invents a wire form.
 *
 * NEARBY RIDE-HOME (spec §3): other residents' flags
 * ride `lp_nearby_json` as a per-avatar field (the
 * D-B8.7.2 pattern for U-57's complexity field). No
 * separate getter, no new event kind: the flag arrives
 * with the nearby snapshot (B8.17 D-B8.17.6).
 *   - D-U67-8 — Unknown is absent, never fabricated.
 *     A nearby avatar whose flag we have never seen
 *     renders as unknown ("—"), never as "consents" or
 *     "opted out". The field is present only when the
 *     base knows the value; absent/null = unknown. The
 *     shell's grey-shape rule treats unknown as
 *     "render normally" (B8.17 O8).
 *   - D-U67-9 — On SL/OpenSim the field is populated
 *     for the SELF ROW ONLY. The base knows our own
 *     preference and no other resident's — no
 *     distribution channel exists (B8.17 O7). Every
 *     other row stays absent/unknown until a channel
 *     exists. The count pill (§4) therefore counts only
 *     the flags the base knows; on SL today that is the
 *     self row (T6).
 *   - Refresh: the field arrives with the nearby
 *     snapshot (`LP_EVENT_NEARBY` + the `lp_nearby_json`
 *     re-read). No new event kind, no poll beyond the
 *     existing snapshot cadence; the recorder count
 *     re-reads on the same cadence plus the Director 1 s
 *     poll while its panel is open.
 *
 * RECORDER UI (spec §4): the count pill + the
 * honest-limit sentence. The pill shows
 * `N opted out nearby` — a SHELL-SIDE count over
 * `lp_nearby_json` (B8.17 O10, narrowed): rows with
 * `recording_consent === false`. Absent rows do not
 * count; `true` rows do not count. The pill shows a
 * count, never names (D-U67-1). The sentence is
 * verbatim, always:
 * `Other screen-recording programs can't be stopped.`
 * (WolfViewer release notes, via the session-339
 * survey — T20, byte-identical, no paraphrase, no
 * softening, no "most" or "usually"). D-U67-10: the
 * count is shown ONLY while a recorder is armed or
 * running — in M2 there is no recorder (Director
 * recording is M3), so there is no count pill anywhere
 * in M2. D-U67-11: on SL/OpenSim the count can only
 * ever be 0 or 1 today (the self row); the pill does
 * not apologise for this; the honest-limit sentence
 * beside it states the limit. Voice is a separate ask
 * (T9): a live U-10 call IS in a recording; the U-67
 * flag never covers voice, never mutes voice.
 *
 * GREY-SHAPE RULE (spec §5 — M3, render-time only):
 * a capture-mode override on `renderDecisionFor`
 * (`ViewerSession.kt:4999` — K-U67-1: the design survey
 * cites :4483; lines shifted). While a recording is
 * running, the shell asks the core for each nearby
 * avatar's render decision with a capture-mode flag: if
 * the avatar's `recording_consent === false` (and only
 * then — unknown renders normally, §3), the decision
 * is forced to `RenderDecision.SILHOUETTE`, whatever
 * the live decision would have been. The override is
 * ordered: mute-list HIDDEN first (a blocked avatar is
 * invisible, never a jelly — `decideRender` D57.1, the
 * mute list beats everything), then the capture-mode
 * opt-out → SILHOUETTE, then the rest of
 * `decideRender`. It does NOT beat HIDDEN and it does
 * NOT apply to self (T13). D-U67-13: self is never
 * greyed in our own recording — the flag governs
 * OTHERS' recordings of us, not our own recording.
 * D-U67-14: whole avatar, attachments included. The
 * render outcome already exists — no new outcome:
 * `RenderDecision.SILHOUETTE` (`RenderMode.kt:89`) is
 * the solid-colour jelly (billboard tinted by
 * `jellyColor`); `JellyReason` gains one reason,
 * `RECORDING_OPT_OUT` (the survey's example name —
 * the base half pins it), and `jellyColor` returns the
 * grey for it, the same 0.3f grey the
 * `DO_NOT_RENDER`/`MUTE_LIST` branches return today
 * (`RenderMode.kt:376`). The survey calls the colour
 * "official grey4" (K-U67-7 — the grey4↔0.3f mapping
 * is unverified, G-U67-1). D-U67-15: name tag
 * suppressed in the capture frame only; chat bubbles
 * stay (bubbles are chat content, not identity).
 * Live name tags are ALWAYS visible (B8.17 O10 /
 * O308.5 — abuse-report visibility). The live view is
 * untouched by every part of this section: your own
 * screen still shows everyone, exactly as WolfViewer
 * does. D-U67-16: render-time enforcement only — a
 * screen recorder records the composited screen, so
 * the grey-shape rule CANNOT be enforced at capture
 * time. The capture-mode override does NOT drive the
 * live render bar — a grey shape in a recording is not
 * a live reduction.
 *   - NO NEW C-ABI SYMBOL carries this rule in this
 *     chunk: the override hangs off core's
 *     `renderDecisionFor`, which has no Linux-header
 *     symbol yet (the U-57 render-mode surface is a
 *     separate claim — `lp_set_avatar_render_mode`
 *     (B8.7) is a per-avatar render mode, NOT a privacy
 *     flag, and must not be confused with U-67's).
 *     The harness checks the ordering against a
 *     harness-local reference model of the rule (T13),
 *     clearly labelled as such — a model of core's
 *     decision, not a C-ABI surface. Do not add a
 *     capture-decision symbol here without the B8.17
 *     claim's say-so (spec §7: 0 new names).
 *
 * SCOPE GUARDS (spec §6, survey, verbatim in effect):
 * (1) Never hides an avatar from the live view. (2)
 * Never blocks recording. (3) Never names who opted
 * out. (4) Never travels to the grid as anything but
 * the user's own choice (and in v1 it does not travel
 * at all). (5) Enforcement points: U-73 capture, U-66
 * Director recording, U-72 replay export. Replay
 * VIEWING is not a capture; EXPORTING a replay as
 * video is a capture and honours the flag (U-72
 * survey (10), the recorder stores each avatar's flag
 * state at record time). (6) The flag must never be
 * readable by scripts or objects — no LSL surface, no
 * chat/IM leak. (7) R-11 fit: the flag is a privacy
 * preference, not PII — but it is still per-avatar
 * state about a third party; nothing about it is
 * logged with identity beyond what the nearby snapshot
 * already carries (B8.17 O13). (8) Do not land
 * recording (U-66) without U-67's local half beside it.
 *
 * DELIBERATELY NOT DECLARED (spec §7 + §12 — do not
 * add them without the B8.17 claim / Joe):
 *   - NO distribution / wire symbol: no AgentUpdate
 *     bit, no UpdateAgentInformation symbol, no cap
 *     symbol, no profile-marker symbol (O-U67-1 —
 *     carrier standard is Joe's / standardisation's
 *     call; nothing here decides it).
 *   - NO settings-capabilities getter: the
 *     `lp_settings_capabilities_json` `"recording_
 *     consent"` key (spec §7 — `false` in M2, `true`
 *     with a live session at the U-67 milestone) rides
 *     a getter this header does not declare yet; the
 *     claim owns that getter, and the M2→milestone
 *     rule is recorded in the parameters doc, not
 *     faked here as a symbol.
 *   - NO capture / record symbol: U-66 Director
 *     recording and U-73 capture are separate chunks
 *     (platform ffmpeg / shell-side); this action is
 *     not a record switch (K-U67-10).
 *   - NO name-tag symbol, NO LSL surface, NO voice
 *     symbol (T9 — the flag never mutes voice), NO
 *     per-avatar render-mode symbol (B8.7 — not a
 *     privacy flag), NO transcriptConsent reuse
 *     (K-U67-9 — U-54 chat history is a different
 *     consent, different store, different default
 *     framing; never merge them into one "privacy"
 *     switch).
 *   - NO grey-value symbol beyond the 0.3f constant:
 *     the grey4↔0.3f mapping is unverified (G-U67-1);
 *     re-pin at the claim (O-U67-4).
 * ================================================================== */

/* U-67 constants (spec §2/§4/§5). */
#define LP_RECORDING_CONSENT_DEFAULT 1
/* The grey `jellyColor` returns for RECORDING_OPT_OUT —
 * the same 0.3f the DO_NOT_RENDER / MUTE_LIST branches
 * return today (RenderMode.kt:376). The survey's
 * "grey4" label ↔ 0.3f mapping is unverified (G-U67-1);
 * do not assert the value matches WolfViewer's exact
 * grey until the claim pins it (O-U67-4). */
#define LP_RECORDING_GREY 0.3f
/* Honest-limit sentence (spec §4, T20): verbatim from
 * the WolfViewer release notes via the session-339
 * survey. Byte-identical — no paraphrase, no
 * softening, no "most" or "usually". */
#define LP_RECORDING_HONEST_LIMIT_SENTENCE \
    "Other screen-recording programs can't be stopped."
/* Scope line under the Settings toggle (spec §2): the
 * second sentence is the WolfViewer honest limit,
 * carried verbatim. Shown with the toggle at every
 * milestone, disabled or live. */
#define LP_RECORDING_SCOPE_LINE \
    "Other Linkpoint viewers that honour this show a grey shape " \
    "instead of you in their recordings. Screen-recording " \
    "programs outside the viewer can't be stopped."

/*
 * lp_set_recording_consent — the U-67 action (spec
 * §2.2, B8.17). Carries the shell's own-preference
 * toggle into the core's in-memory session flag:
 * consent 1 = "include me in recordings" (the default,
 * LP_RECORDING_CONSENT_DEFAULT); consent 0 = opted
 * out ("Don't include me in other people's
 * recordings"). Last-write-wins; never blocks on the
 * network; no wire traffic in v1 (D-U67-7). The shell
 * calls it on every toggle flip with a live session,
 * and once at login with the stored value — always,
 * even when the stored value is the default true.
 * Returns LP_OK on success, LP_NOT_LINKED when there
 * is no session (the header's no-session code — see
 * the LP_NOT_CONNECTED note above), LP_INVALID_ARGUMENT
 * when consent is neither 0 nor 1.
 */
LpStatus lp_set_recording_consent(int consent);

/*
 * lp_get_recording_consent — the session-flag read
 * (this chunk, at the task's direction). Reads back
 * the core's in-memory flag the action sets (the
 * `transcriptConsent` shape — core owns the flag,
 * shell owns the file). Fills *consent_out with 1
 * (consents) or 0 (opted out). Returns LP_OK on
 * success, LP_NOT_LINKED when there is no session,
 * LP_INVALID_ARGUMENT when consent_out is NULL.
 * The stub echoes the default (1) and returns
 * LP_NOT_LINKED — the default is the value the shell
 * would have received, never a live flag.
 */
LpStatus lp_get_recording_consent(int* consent_out);

/*
 * lp_nearby_json — the nearby snapshot getter
 * (session-window spec §9.2 shape; pre-existing base
 * name, first declaration in this header). Fills `out`
 * (NUL-terminated JSON); returns 0 on success,
 * non-zero when the buffer is too small or until the
 * export lands. Payload:
 *   { "avatars": [ { "id": "<uuid>", "name": "… or null",
 *                    "x": <float>, "y": <float>, "z": <float>,
 *                    "distance": <float>,
 *                    "recording_consent": true|false }, … ] }
 * The `recording_consent` field extends each avatar
 * object the same way the complexity field does
 * (D-B8.17.1). It is present ONLY when the base knows
 * the value; absent/null = unknown (D-U67-8 — never
 * fabricated, never read as consents or opted out).
 * On SL/OpenSim the field is populated for the SELF
 * ROW ONLY (D-U67-9) — the base knows our own
 * preference and no other resident's until a
 * distribution channel exists. The base model it
 * extends is `NearbyAvatar` (`core/model/Models.kt:80`):
 * (id, name, x, y, z, distance) — no consent field
 * today (K-U67-8); the U-67 base half adds the
 * carrying field before the layer can emit it, so
 * until then every row is unknown and the shell must
 * not read a field that isn't there.
 */
int lp_nearby_json(char* out, size_t out_len);

/* ================================================================== *
 * U-68 movement prediction + remote interpolation (design §14
 * U-68; Windows session-179 shell spec
 * `u68-motion-interpolation-spec.md` §§0–14, read in full
 * this cycle; design §14 U-68 survey passage
 * NEW-VERSION-DESIGN.md:2284–2330, re-read). TARGET
 * CONTRACT — same standing as every section above: the
 * base exports no C ABI yet, so this is a documented
 * target contract the base-side export must satisfy; it
 * is NOT a live link. Specified in
 * docs/U68-MOTION-INTERPOLATION-PARAMETERS.md; harness in
 * tools/motion_interpolation_harness.cpp.
 *
 * What U-68 is. Forward extrapolation (dead reckoning)
 * from the last ObjectUpdate, with a phase-out (survey
 * F340.1, pinned from the official viewer's own source,
 * `indra/newview/llviewerobject.cpp`, main branch, read
 * Nov 30, 2026). Per frame, `idleUpdate` advances each
 * non-static, unselected object by
 *   pos += (vel + 0.5*(dt-1/45)*accel)*dt
 * with dt scaled by region time dilation; attachments
 * get angular velocity only. There is NO snapshot
 * buffer and NO render delay anywhere in this path
 * (D-U68-2): straight-line walking avatars get an
 * ObjectUpdate only once every 1–2 s, so a snapshot
 * buffer would add 1–2 s of visible lag to every remote
 * avatar. The §14 entry's shooter model (client-side
 * prediction of own movement with server reconciliation
 * + interpolation between snapshots with a render
 * delay) is WRONG for SL (K-U68-1) and is NOT
 * implemented here.
 *
 * The five settings ship identically in official viewer
 * 26.5 and Firestorm 7.2.5 `settings.xml` (survey
 * F340.2) and are presented under their viewer names —
 * never renamed, never paraphrased. Defaults are the
 * SHIPPED defaults, not Linkpoint's preference.
 *
 * THE SWAP (D-U68-1 — the load-bearing correction).
 * `LLViewerObjectList::update`
 * (`llviewerobjectlist.cpp:841-854`) reads the settings
 * and assigns them CROSSED: phase-out gets
 * InterpolationTime (3.0) and max gets
 * InterpolationPhaseOut (1.0), violating the code's own
 * invariant ("sMaxUpdateInterpolationTime must be
 * greater than sPhaseOutUpdateInterpolationTime",
 * `llviewerobject.cpp:129`). Net shipped behaviour:
 * full-strength extrapolation for 3 s after the last
 * update, then a hard stop; the gradual taper is dead
 * code under shipped defaults. LINKPOINT IMPLEMENTS
 * THE INTENDED MAPPING, not the swap: full-strength
 * extrapolation 0–1 s, tapering 1–3 s, hard stop > 3 s
 * (the phase table below is stated in terms of the
 * settings, not hardcoded constants). Whether Linden
 * intends the swap is unpinned (G-U68-8) — no commit
 * message or comment explains it; the evidence is the
 * code as it stands. The shell must never present the
 * shipped mapping as the behaviour (K-U68-8).
 *
 * Phase table (time since last update `t`, seconds;
 * InterpolationTime = 3, InterpolationPhaseOut = 1,
 * both user-settable):
 *   0 – 1   Full (1.0) — predict() below.
 *   1 – 3   Tapering (1.0 -> 0), strictly decreasing
 *           with `t`. The taper CURVE SHAPE is the core
 *           claim's pin (O-U68-4) — this contract
 *           asserts the BOUNDARIES ONLY, never a curve:
 *           the pure functions below are boundary
 *           predicates (full / tapering / stopped), and
 *           NO taper-curve symbol is declared here.
 *   > 3     0 — hard stop. No runaway. The 3-second
 *           runaway timer in the community write-up is
 *           the same 3 s as InterpolationTime (F340.6).
 *
 * Scope guards (survey F340.9 step 5 + F340.1; all
 * enforced in the core, restated here so the shell
 * never asks for an exception):
 *   - Never extrapolate past the 3 s cap; never
 *     extrapolate through a region crossing longer
 *     than RegionCrossingInterpolationTime (1 s).
 *   - Never move an object the user has selected;
 *     never extrapolate a static object. Attachments
 *     get angular velocity only.
 *   - Stop dead when the circuit is dead or blocked
 *     (the official phase-out gate,
 *     `llviewerobject.cpp:2576-2591`).
 *   - Z is clamped to land height for avatars and
 *     region max height otherwise; positions clip to
 *     visible regions (height source and the "visible
 *     regions" definition are G-U68-10 / O-U68-7 —
 *     NO Z-clamp symbol is declared here until the
 *     claim pins the height source).
 *   - Own-avatar prediction stays server-echo-only —
 *     no client-authoritative position, ever (D-U68-8,
 *     §6 of the spec). NO own-movement prediction
 *     symbol is declared here, ever.
 *
 * M2 ship shape (spec §4, D-U68-4): all five rows are
 * VISIBLE and DISABLED in Settings · 4030 GRAPHICS
 * (MOTION SMOOTHING sub-section), with one honest line
 * "Motion smoothing arrives with the 3D view (M3)".
 * NO file is written in M2; SAVE CHANGES never claims
 * them saved; one capabilities key
 * `motion_interpolation`, false in M2.
 *
 * M3 frame contract (spec §5): ONE lp_motion_tick()
 * per rendered frame, from the Filament render loop.
 * The tick takes NO `now` argument (D-U68-7) — the
 * core owns the clock (`animationNow()`, currently
 * private; the public-accessor follow-up is O-U68-3,
 * shared with U-58/U-61, NOT this cycle). A paused
 * tick loses nothing: the tick recomputes from
 * MotionState each frame. The renderer reads predicted
 * positions, never raw ones, while the tick is running.
 *
 * The VelocityInterpolate toggle drives BOTH ends
 * (survey F340.5): flipping it sends a reliable
 * VelocityInterpolateOn/Off message (AgentData:
 * AgentID + SessionID) to the simulator AND applies
 * to the client-side static every frame. THE SIM-SIDE
 * SEND IS GATED on packet-capture verification (§8,
 * D-U68-7, G-U68-5/O-U68-5): the local OpenSim
 * 0.9.3.0 implements the handlers
 * (`HandleVelocityInterpolateOn/Off`,
 * `m_VelocityInterpolate`), but what changes in the
 * updates the sim sends when the flag is off is
 * UNPINNED until packet capture against the local grid
 * verifies it. Until that verification lands the
 * toggle drives the client-side static ONLY — say so,
 * never pretend the message is proven. NO separate
 * sim-side send symbol is declared here (the gate is
 * part of the setter's contract, not a footnote).
 *
 * Ping interpolation is OFF by default and stays off
 * unless the user turns it on. It advances a freshly
 * received position by
 *   velocity x 0.5 x dilation x (ping + one frame)
 * at apply time (survey F340.4; goldens §10 T6–T8).
 *
 * Diagnostics TIME DILATION KPI card (spec §7) is a
 * POINTER ONLY — the card already exists in the
 * diagnostics spec and is NOT CONNECTED until the
 * SimStats chunk lands. NO Time Dilation KPI feed
 * symbol is declared here; that is the SimStats
 * chunk's job. The dilation value arrives on the
 * slower SimStats/heartbeat path, so a sudden sim
 * slowdown still outruns the correction (G-U68-6).
 *
 * FREEZE DELTA (recorded, NOT decided here — the
 * freeze is the C-ABI claim's job): the spec's §8
 * arithmetic, standalone: +2 getters
 * (lp_motion_settings_json,
 * lp_motion_capabilities_json) +6 actions
 * (lp_motion_set_velocity_interpolate,
 * lp_motion_set_ping_interpolate,
 * lp_motion_set_interpolation_time,
 * lp_motion_set_phase_out,
 * lp_motion_set_region_crossing_time, lp_motion_tick)
 * = +8 names -> freeze 152 -> 160 (PROPOSED-ONLY).
 * The pure functions below (phase predicates,
 * predict, ping advance, omega rotation, scope-guard
 * predicates) are pure helpers in the LOD-resolver
 * standing — they carry no freeze count, per this
 * header's convention (lp_mesh_lod_select_detail,
 * lp_light_fade_visibility,
 * lp_texture_eviction_gpu_bytes likewise carry none).
 * No event kinds are consumed. The U-68 base claim
 * pre-stage (a later chunk, same pattern as Sessions
 * 165/168/169) decides the claim order; this spec
 * proposes the names only.
 *
 * DELIBERATELY NOT DECLARED: no snapshot-buffer /
 * render-delay symbol (D-U68-2); no own-movement
 * prediction symbol (D-U68-8); no sim-side
 * VelocityInterpolateOn/Off send symbol until the
 * packet-capture verification lands (D-U68-7 /
 * G-U68-5); no taper-curve symbol (O-U68-4 — the
 * boundaries only); no engine/renderer symbol; no
 * Time Dilation KPI feed symbol (SimStats chunk's
 * job); no Z-clamp symbol (O-U68-7); no
 * extrapolation-state readout symbol (D-U68-9 — the
 * official viewer has none); no camera-smoothing
 * symbol (D-U68-10 / O-U68-8); no JSON-document
 * setter (D-U68-6 — five scalars with independent
 * validation + one toggle carrying a grid-message
 * side effect deserve distinct calls); no
 * per-setting capabilities keys (D-U68-5 — the
 * section lives or dies as one core chunk).
 * ================================================================== */

/* The five U-68 settings, shipped defaults (spec §2).
 * Presented under their viewer names — never renamed.
 * VelocityInterpolate 1 (ON), PingInterpolate 0 (OFF),
 * InterpolationTime 3 s, InterpolationPhaseOut 1 s,
 * RegionCrossingInterpolationTime 1 s. */
#define LP_MOTION_VELOCITY_INTERPOLATE_DEFAULT     1
#define LP_MOTION_PING_INTERPOLATE_DEFAULT         0
#define LP_MOTION_INTERPOLATION_TIME_DEFAULT       3.0f
#define LP_MOTION_PHASE_OUT_DEFAULT                1.0f
#define LP_MOTION_REGION_CROSSING_TIME_DEFAULT     1.0f

/* PHYSICS_TIMESTEP = 1/45 s (survey F340.1): the velocity
 * in an update is the AVERAGE velocity of the last physics
 * timestep, not the final velocity, so the half-step
 * correction in lp_motion_predict matters (spec §10 T2
 * is the discriminator: a naive vel*dt + 0.5*accel*dt^2
 * gives 2.5, not 2.488889). */
#define LP_MOTION_PHYSICS_TIMESTEP                 (1.0f / 45.0f)

/* LpMotionSettings — the five settings as a struct, with
 * the shipped defaults above. This is the JSON payload's
 * shape in C form (lp_motion_settings_json returns the
 * flat JSON below); the core's setting keys keep the
 * full viewer names. Field names are snake_case of the
 * viewer setting names; `phase_out` abbreviates
 * InterpolationPhaseOut (the JSON key is the shell's
 * name — the core's setting key keeps the full viewer
 * name; the mapping is this table, not a guess). */
typedef struct LpMotionSettings {
    int   velocity_interpolate;    /* 1 = ON (default) */
    int   ping_interpolate;        /* 0 = OFF (default) */
    float interpolation_time;      /* seconds, default 3.0 */
    float phase_out;               /* seconds, default 1.0 */
    float region_crossing_time;    /* seconds, default 1.0 */
} LpMotionSettings;

/*
 * lp_motion_phase_is_full — phase-boundary predicate
 * (spec §3 / §10 T11). Returns 1 when `t_seconds` is
 * at or before the taper start (`phase_out`, default
 * 1 s): extrapolation runs at full strength. Returns
 * 0 otherwise. The boundary is inclusive: strength is
 * 1.0 for t <= phase_out.
 */
int lp_motion_phase_is_full(float t_seconds, float phase_out);

/*
 * lp_motion_phase_is_tapering — phase-boundary predicate
 * (spec §3 / §10 T11). Returns 1 when `t_seconds` is
 * strictly between the taper start and the hard stop
 * (`phase_out` < t < `interpolation_time`, defaults
 * 1 s < t < 3 s): strength is strictly decreasing with
 * t. Returns 0 otherwise. This predicate asserts the
 * BAND only — it says NOTHING about the taper curve
 * shape inside the band (O-U68-4); never read a curve
 * out of it.
 */
int lp_motion_phase_is_tapering(float t_seconds,
                                float interpolation_time,
                                float phase_out);

/*
 * lp_motion_phase_is_stopped — phase-boundary predicate
 * (spec §3 / §10 T11, T14). Returns 1 when `t_seconds`
 * is at or past the hard stop (`interpolation_time`,
 * default 3 s): strength is 0, no runaway, no drift.
 * Returns 0 otherwise. The boundary is inclusive:
 * strength is 0.0 for t >= interpolation_time.
 */
int lp_motion_phase_is_stopped(float t_seconds,
                               float interpolation_time);

/*
 * lp_motion_predict — the pure forward-extrapolation
 * formula (survey F340.1; spec §3 / §10 T1–T5, T10):
 *   dt_eff = dt_seconds * time_dilation
 *   out_pos = pos + (vel + 0.5*(dt_eff - 1/45)*accel)
 *                   * dt_eff
 *   out_vel = vel + accel * dt_eff
 * `dt_seconds` is the real frame interval; the core
 * scales it by region time dilation (K-U68-3 — the
 * "viewer assumes dilation 1.0" forum lore is wrong;
 * the code scales the extrapolation dt by region time
 * dilation, `llviewerobject.cpp:2507-2509`). The
 * half-step term is the discriminator (T2). NULL
 * pointers are ignored (no output written for a NULL
 * out pointer); the function never reads past the
 * three components of each vector. Rotation is NOT
 * predicted here — see lp_motion_omega_rotation for
 * the angular half (T9/T16).
 */
void lp_motion_predict(const float pos[3], const float vel[3],
                       const float accel[3], float dt_seconds,
                       float time_dilation,
                       float out_pos[3], float out_vel[3]);

/*
 * lp_motion_ping_delay — the pure ping-advance delay
 * (survey F340.4; spec §10 T6–T8):
 *   delay = 0.5 * time_dilation * (ping_seconds
 *           + frame_seconds)
 * `frame_seconds` is one frame interval (1/60 s at
 * 60 fps). Dilation shrinks the advance even when the
 * ping is longer (T7).
 */
float lp_motion_ping_delay(float ping_seconds,
                           float time_dilation,
                           float frame_seconds);

/*
 * lp_motion_ping_advance — the pure ping-advance
 * distance (survey F340.4; spec §10 T6–T8):
 *   advance = velocity * lp_motion_ping_delay(...)
 * along the velocity vector, applied once to a freshly
 * received position at apply time. Ping interpolation
 * never moves a stationary object (T8: velocity 0 ->
 * advance 0). Only meaningful when PingInterpolate is
 * ON (default OFF).
 */
float lp_motion_ping_advance(float velocity,
                             float ping_seconds,
                             float time_dilation,
                             float frame_seconds);

/*
 * lp_motion_omega_rotation — the pure angular advance
 * (spec §10 T9/T16):
 *   rotation = omega_rad_s * dt_seconds
 * Rotation continues while translation stops — the
 * official code deliberately does not kill angular
 * velocity on phase-out (`llviewerobject.cpp:2598`
 * comment, survey F340.9). An llTargetOmega spinner
 * keeps rotating after its translation phase-out;
 * disabling VelocityInterpolate stops it (T16).
 * Attachments get angular velocity only (F340.9).
 */
float lp_motion_omega_rotation(float omega_rad_s,
                               float dt_seconds);

/*
 * lp_motion_may_extrapolate — the scope-guard predicate
 * (spec §3; survey F340.9 step 5). Returns 1 only when
 * NONE of the guards trips; returns 0 (never
 * extrapolate) when the object is selected, when it is
 * static, or when the circuit is dead or blocked (the
 * official phase-out gate, `llviewerobject.cpp:
 * 2576-2591`). Arguments are 0/1 flags. This is the
 * per-object gate — the time/region gates are
 * lp_motion_phase_is_stopped and
 * lp_motion_within_region_crossing.
 */
int lp_motion_may_extrapolate(int is_selected, int is_static,
                              int circuit_dead_or_blocked);

/*
 * lp_motion_within_region_crossing — the region-crossing
 * gate (spec §3 / §10 T15). Returns 1 while
 * `seconds_since_crossing` is at or under
 * `region_crossing_time` (default 1 s); returns 0
 * after that — an object crossing regions extrapolates
 * for at most RegionCrossingInterpolationTime, then
 * stops, even if InterpolationTime would allow 3 s.
 */
int lp_motion_within_region_crossing(float seconds_since_crossing,
                                     float region_crossing_time);

/*
 * lp_motion_settings_json — the canonical settings
 * getter (spec §8; canonical getter signature per
 * consolidation audit C6). Fills `out`
 * (NUL-terminated JSON); returns 0 on success,
 * non-zero when the buffer is too small or until the
 * export lands. Payload:
 *   { "velocity_interpolate": true,
 *     "ping_interpolate": false,
 *     "interpolation_time": 3.0, "phase_out": 1.0,
 *     "region_crossing_time": 1.0 }
 * Field names are snake_case of the viewer setting
 * names; `phase_out` abbreviates InterpolationPhaseOut.
 */
int lp_motion_settings_json(char* out, size_t out_len);

/*
 * lp_motion_capabilities_json — the honesty mechanism
 * (spec §8; audit C7: flat snake_case booleans).
 * Fills `out` (NUL-terminated JSON); returns 0 on
 * success, non-zero when the buffer is too small or
 * until the export lands. Payload:
 *   { "motion_interpolation": false }
 * `false` in M2, `true` at the U-68 milestone with a
 * live session. One key for the section (D-U68-5):
 * the five settings live or die together, because the
 * core's MotionState + tick land as one chunk.
 */
int lp_motion_capabilities_json(char* out, size_t out_len);

/*
 * lp_motion_set_velocity_interpolate — the toggle action
 * (spec §8). Sets VelocityInterpolate (0/1). The toggle
 * drives BOTH ends: it applies to the client-side static
 * every frame AND sends a reliable
 * VelocityInterpolateOn/Off message (AgentData: AgentID
 * + SessionID) to the simulator — BUT the sim-side send
 * is GATED on packet-capture verification (G-U68-5 /
 * O-U68-5, D-U68-7): until that verification lands
 * against the local OpenSim, this action drives the
 * client-side static ONLY. The gate is part of the
 * action's contract, not a footnote. Disabling the
 * toggle also stops llTargetOmega wheels and spinners
 * (the toggle's help line, verbatim: "Turning this off
 * also stops llTargetOmega wheels and spinners.").
 * Returns LP_OK on success, LP_NOT_LINKED when there
 * is no session, LP_INVALID_ARGUMENT when enabled is
 * neither 0 nor 1.
 */
LpStatus lp_motion_set_velocity_interpolate(int enabled);

/*
 * lp_motion_set_ping_interpolate — the toggle action
 * (spec §8). Sets PingInterpolate (0/1). Takes effect
 * at the next update-apply. OFF by default; the shell
 * never enables it silently "for smoothness". Returns
 * LP_OK on success, LP_NOT_LINKED when there is no
 * session, LP_INVALID_ARGUMENT when enabled is neither
 * 0 nor 1.
 */
LpStatus lp_motion_set_ping_interpolate(int enabled);

/*
 * lp_motion_set_interpolation_time — the NumberBox action
 * (spec §8). Sets InterpolationTime (seconds >= 0).
 * Returns LP_OK on success, LP_NOT_LINKED when there
 * is no session, LP_INVALID_ARGUMENT on negative / NaN /
 * infinite. The core enforces the intended mapping (§3)
 * regardless of the values — a phase_out larger than
 * interpolation_time does not resurrect the swap; the
 * core clamps the taper start to min(phase_out,
 * interpolation_time). The effective behaviour caps
 * live in the core (spec §2): a user-entered value of
 * 30 s still stops extrapolating at 3 s of silence,
 * because the core's phase table, not the setting, is
 * the authority on the stop. The shell never claims a
 * large number buys longer extrapolation.
 */
LpStatus lp_motion_set_interpolation_time(float seconds);

/*
 * lp_motion_set_phase_out — the NumberBox action
 * (spec §8). Sets InterpolationPhaseOut (seconds >= 0).
 * Returns LP_OK on success, LP_NOT_LINKED when there
 * is no session, LP_INVALID_ARGUMENT on negative / NaN /
 * infinite. The taper start is clamped to
 * min(phase_out, interpolation_time) by the core (see
 * lp_motion_set_interpolation_time).
 */
LpStatus lp_motion_set_phase_out(float seconds);

/*
 * lp_motion_set_region_crossing_time — the NumberBox
 * action (spec §8). Sets RegionCrossingInterpolationTime
 * (seconds >= 0). Returns LP_OK on success,
 * LP_NOT_LINKED when there is no session,
 * LP_INVALID_ARGUMENT on negative / NaN / infinite.
 */
LpStatus lp_motion_set_region_crossing_time(float seconds);

/*
 * lp_motion_tick — the per-frame motion tick (spec §5,
 * §8; D-U68-7). ONE call per rendered frame, from the
 * Filament render loop. Takes NO `now` argument — the
 * core owns the clock (`animationNow()`, currently
 * private; the public-accessor follow-up is O-U68-3,
 * NOT this cycle). The shell passing time across the
 * ABI would invite drift between the shell's frame
 * clock and the core's session clock. Returns LP_OK on
 * success, LP_NOT_LINKED when there is no session
 * (the spec names this return LP_NOT_CONNECTED; this
 * header has no such enumerator — LP_NOT_LINKED is
 * the header's no-session code and is what the tick
 * returns here; the claim reconciles the name if it
 * pins LP_NOT_CONNECTED as distinct — same note as
 * the U-67 action). A paused tick loses nothing: the
 * tick recomputes from MotionState each frame.
 */
LpStatus lp_motion_tick(void);

/* ================================================================== *
 * U-63 i18n — English / French / Japanese UI (design §14
 * U-63; core LANDED in linkpoint-base remote main
 * b72d1104, record 765ee1ff, local base-seed 821856c —
 * read-only reference, HEAD 704026e; this cycle is the
 * Linux shell-side contract only). TARGET CONTRACT —
 * same standing as every section above: the base
 * exports no C ABI yet, so this is a documented target
 * contract the base-side export must satisfy; it is NOT
 * a live link. Specified in
 * docs/U63-I18N-PARAMETERS.md; harness in
 * tools/i18n_harness.cpp.
 *
 * What U-63 is. The core owns a hand-rolled strings
 * table (D63.1 — zero new dependency: Lyricist would
 * pull KSP and is Compose-first, moko-resources 0.27.1
 * would add a third-party dependency):
 * `core/i18n/StringsTable.kt`, 346 keys over the 22
 * mockup screens (145 screen candidates + 268 shared,
 * hand-curated), en/fr/ja complete with variable
 * parity asserted by the generator. Lookup falls back
 * request -> English -> the key itself (Aurora's rule:
 * a missing message falls back to English, never
 * blank). Variables are `{name}` placeholders,
 * substituted from the caller's map; a message whose
 * variables differ between languages fails the core's
 * StringsTableTest parity check. 40 emission sites are
 * routed through `ViewerSession.t()` (all 27 inventoried
 * core-owned messages + teleport status texts + the
 * force-closed chat system message); en text is
 * word-for-word the old literals. fr/ja are hand-written
 * first-pass (D63.5 — NOT machine output); native-speaker
 * review is owed before release, and shells consume
 * them as shipped — never re-translate or "fix" them
 * here.
 *
 * The preference (LanguagePreference.kt,
 * `# linkpoint-language-preference v1`, ViewerMode
 * precedent D56.5 — the shell owns the per-account
 * file, core owns the format): the stored value is the
 * catalogue code, `"default"` means the system language
 * (Aurora's convention), never a display name. The
 * preference survives disconnect/relog — it is a
 * per-account preference, not per-login state.
 * `language_is_public` is what scripts read via
 * `llGetAgentLanguage` — a privacy-visible choice, not
 * just a UI one (F335.3). A change in the resolved
 * language sets `purge_cache_on_next_startup` (EXT-8308):
 * the shell purges the inventory-name cache on the next
 * startup so default item names retranslate, then clears
 * the flag (via `ViewerSession.markLanguageCachePurged`,
 * here via lp_language_set_preference with the flag
 * cleared — there is NO separate clear symbol).
 *
 * The resolver (LanguageResolver.kt — Aurora's selection
 * model, session 335 survey F335.1, pinned from Aurora's
 * own `aurora-i18n-lib.rs` resolve_language/select and
 * the official viewer's tier-one set). Ladder, for a
 * wanted code (the saved preference, or the system
 * language when the preference is `"default"`):
 *   1. the regional mapping below (scripts are never
 *      swapped);
 *   2. the exact catalogue;
 *   3. the parent (strip subtags one at a time:
 *      `zh-Hant-TW` -> `zh-Hant` -> `zh`);
 *   4. another region of the same language (`pt-PT`
 *      reads `pt-BR` when its own catalogue is missing);
 *   5. English.
 * The ladder takes the available set as a parameter and
 * never hardcodes three languages: a community catalogue
 * (German first — tier-one in the official viewer, next
 * in Aurora's queue) joins by being added to the
 * available set, with no code change in the core. The
 * shipped catalogues in this chunk are en/fr/ja — Aurora's
 * complete trio AND two of the official viewer's tier-one
 * languages (fr, ja) plus canonical en. The grid code
 * (F335.3) is the first subtag (`zh-Hans`/`zh-Hant` ->
 * `zh`, `pt-BR` -> `pt`) — the grid gets the Legacy
 * Viewer code, which scripts compare with
 * `llGetAgentLanguage`.
 *
 * The cap POST (ViewerSession.updateAgentLanguage(),
 * official viewer's `LLAgentLanguage::update`):
 * `UpdateAgentLanguage` is in Caps WANTED (28 -> 29);
 * the session POSTs `{language, language_is_public}`
 * where `language` is the grid code of the resolved
 * language — after login / region change (from
 * startCaps) and on preference change. Returns false
 * when the region does not offer the cap (OpenSim
 * 0.9.3.0 DOES offer it once requested — the live leg
 * proved the POST to the real cap URL answers true)
 * or the POST fails; a failed POST is silent by design.
 * The locale seam is `base/Locale.kt` expect + JVM /
 * Android / native / Apple actuals (Apple
 * UNVERIFIED-ON-APPLE). On Linux the system language
 * comes from the host locale (LANG / LC_* / Qt
 * QLocale::system()) — see the parameters doc.
 *
 * FREEZE DELTA (recorded, NOT decided here — the
 * freeze is the C-ABI claim's job): +2 preference
 * verbs (lp_language_get_preference,
 * lp_language_set_preference) +1 cap action
 * (lp_language_update_agent_language) +1 flag getter
 * (lp_language_purge_flag) = +4 names -> freeze 160
 * -> 164 (PROPOSED-ONLY). The pure functions below
 * (normalize, map_regional, resolve, grid_code,
 * string) are pure helpers in the LOD-resolver
 * standing — they carry no freeze count, per this
 * header's convention (lp_mesh_lod_select_detail,
 * lp_light_fade_visibility,
 * lp_texture_eviction_gpu_bytes likewise carry none).
 * No event kinds are consumed.
 *
 * DELIBERATELY NOT DECLARED: no re-translation symbol
 * (fr/ja are consumed as shipped, D63.5); no
 * appearance-parameter-name symbol, no EventQueue
 * error-string symbol, no German catalogue symbol
 * (all three are follow-ups, recorded in the core
 * landing); no native-name symbol (the picker's
 * "Français / 日本語" labels are Qt-side data, pinned
 * in the parameters doc, not a C-ABI surface); no
 * per-shell catalogue symbol (the Qt .ts file is a
 * shell asset, not a core call); no locale-seam symbol
 * (the shell reads the host locale itself and passes
 * the code in); no separate purge-clear symbol (the
 * flag clears through lp_language_set_preference).
 * The header is a documented target contract; the base
 * exports no C ABI yet.
 */

/* U-63 constants. */
#define LP_LANGUAGE_DEFAULT_CODE "default"
#define LP_LANGUAGE_KEY_COUNT 346
#define LP_LANGUAGE_CODE_MAX 32
#define LP_LANGUAGE_SUPPORTED_COUNT 3
#define LP_LANGUAGE_PREFERENCE_FORMAT "# linkpoint-language-preference v1"

/* LpLanguagePreference — the per-account language
 * preference (LanguagePreference.kt). `language` is the
 * stored catalogue code (`"default"` = the system
 * language); `language_is_public` is what scripts read
 * via llGetAgentLanguage; `purge_cache_on_next_startup`
 * is set when the resolved language changes (EXT-8308)
 * and cleared by the shell after purging the
 * inventory-name cache, via lp_language_set_preference
 * with the flag cleared. */
typedef struct LpLanguagePreference {
    char language[LP_LANGUAGE_CODE_MAX];
    int language_is_public;
    int purge_cache_on_next_startup;
} LpLanguagePreference;

/*
 * lp_language_normalize — the pure BCP 47 normalizer
 * (LanguageResolver.normalize). `_` -> `-`, language
 * subtag lowercase, 4-letter script Titlecase, 2-letter
 * region UPPERCASE (`en_US.UTF-8` -> `en-US`,
 * `zh_hans` -> `zh-Hans`); the `.UTF-8` / `@...` suffix
 * is stripped first. Junk (`""`, `"C"`, `"POSIX"`) ->
 * `"en"`. Returns 0 and writes the normalized code
 * (NUL-terminated) into `out`; returns non-zero on a
 * NULL code / NULL out / out_len == 0, writing nothing.
 */
int lp_language_normalize(const char* code, char* out, size_t out_len);

/*
 * lp_language_map_regional — the pure pinned regional
 * mapping (LanguageResolver.mapRegional, F335.1):
 * `zh-CN`/`zh-SG` -> `zh-Hans`, `zh-TW`/`zh-HK`/`zh-MO`
 * -> `zh-Hant` (scripts are never swapped);
 * `pt-AO`/`pt-MZ` -> `pt-PT`; `no`/`nn` -> `nb`
 * (Bokmål); `en-AU` -> `en-GB`; `en-NZ`/`en-IE`/`en-ZA`/
 * `en-IN`/`en-SG`/`en-HK`/`en-MY`/`en-MT` -> `en-GB`;
 * `en-CA` -> `en`. Anything else passes through
 * normalized. Returns 0 and writes the mapped code into
 * `out`; returns non-zero on a NULL code / NULL out /
 * out_len == 0, writing nothing.
 */
int lp_language_map_regional(const char* code, char* out, size_t out_len);

/*
 * lp_language_resolve — the pure resolve ladder
 * (LanguageResolver.resolve). `preference` is the saved
 * catalogue code (`"default"` follows `system_language`);
 * `system_language` is the host locale's BCP 47 code.
 * Resolves exact -> parent -> same-language region ->
 * English against the shipped available set {en, fr, ja}
 * (the available set is the core's SUPPORTED list in this
 * chunk — a community catalogue joins it with no code
 * change in the core, and this function takes no
 * available-set argument: the shell passes the resolved
 * code, never the set). Never returns a code outside
 * the available set except `"en"` when even that is
 * absent (it never is). Returns 0 and writes the
 * resolved catalogue code into `out`; returns non-zero
 * on a NULL preference / NULL system_language / NULL
 * out / out_len == 0, writing nothing.
 */
int lp_language_resolve(const char* preference, const char* system_language,
                        char* out, size_t out_len);

/*
 * lp_language_grid_code — the pure grid code
 * (LanguageResolver.gridCode, F335.3): the first subtag
 * of the resolved language (`zh-Hans` -> `zh`, `pt-BR`
 * -> `pt`, `en-GB` -> `en`), lowercased — the Legacy
 * Viewer code the cap POST carries and scripts compare
 * with llGetAgentLanguage. Returns 0 and writes the
 * grid code into `out`; returns non-zero on a NULL
 * resolved_language / NULL out / out_len == 0, writing
 * nothing.
 */
int lp_language_grid_code(const char* resolved_language, char* out, size_t out_len);

/*
 * lp_language_string — the core-table lookup
 * (StringsTable.text). Renders `key` in `language` (a
 * resolved catalogue code): the table's translation,
 * else the English text, else the key itself — never
 * blank. Variables are `{name}` placeholders, substituted
 * from the caller's map; this C surface takes NO vars
 * argument — a key whose text carries variables is
 * rendered with the placeholders INTACT, and the shell
 * substitutes them (Qt QString::arg / arg() chains, see
 * the parameters doc) — the core's variable-parity
 * assertion is what keeps the placeholder sets identical
 * across en/fr/ja. Returns 0 and writes the text
 * (NUL-terminated) into `out`; returns non-zero when
 * the base is not linked (no table), on a NULL key /
 * NULL language / NULL out / out_len == 0, or when the
 * text does not fit `out` (writing nothing — the shell
 * retries with a larger buffer; core strings are short,
 * the longest en literal is under 200 bytes).
 */
int lp_language_string(const char* key, const char* language,
                       char* out, size_t out_len);

/*
 * lp_language_get_preference — the preference getter
 * (ViewerSession._languagePreference). Writes the
 * current per-account preference into `out` (the
 * language is the STORED code — `"default"` means the
 * system language, NOT the resolved code; use
 * lp_language_resolve for the resolved code). Returns
 * LP_OK on success, LP_NOT_LINKED when there is no
 * session (the stub echoes the defaults — language
 * `"default"`, public 1, purge 0 — the way the animesh
 * getter echoes viewer defaults, an echo never a live
 * preference), LP_INVALID_ARGUMENT on a NULL out.
 */
LpStatus lp_language_get_preference(LpLanguagePreference* out);

/*
 * lp_language_set_preference — the preference setter
 * (ViewerSession.updateLanguagePreference). Replaces the
 * per-account preference; the shell persists it (the
 * `# linkpoint-language-preference v1` file — the shell
 * owns the file, core owns the format). When the
 * resolved language changes, the core sets
 * purge_cache_on_next_startup itself (EXT-8308) and
 * fires lp_language_update_agent_language; passing the
 * flag cleared after the shell has purged is how the
 * flag clears (markLanguageCachePurged). An unknown
 * `language` code is kept verbatim — the resolver fails
 * it to English, and keeping it preserves the choice
 * for when a catalogue for it arrives (Aurora: adding
 * a file adds the language). Returns LP_OK on success,
 * LP_NOT_LINKED when there is no session,
 * LP_INVALID_ARGUMENT on a NULL pref, an empty
 * `language`, or a `language_is_public` /
 * `purge_cache_on_next_startup` outside 0/1.
 */
LpStatus lp_language_set_preference(const LpLanguagePreference* pref);

/*
 * lp_language_update_agent_language — the cap POST
 * (ViewerSession.updateAgentLanguage, official viewer's
 * LLAgentLanguage::update). POSTs `{language,
 * language_is_public}` to the UpdateAgentLanguage
 * capability, where `language` is the grid code of the
 * resolved language. Called after login / region change
 * and on preference change (the core calls it itself on
 * a resolved-language change — the shell calls it only
 * to force a re-POST, e.g. after a failed first attempt).
 * Returns LP_OK when the POST answers 2xx,
 * LP_NOT_LINKED when there is no session or the region
 * does not offer the cap, LP_INVALID_ARGUMENT never
 * (no arguments). A failed POST is silent by design —
 * the grid keeps the last language either way.
 */
LpStatus lp_language_update_agent_language(void);

/*
 * lp_language_purge_flag — the purge-flag getter
 * (LanguagePreference.purgeCacheOnNextStartup,
 * EXT-8308). Reads whether the inventory-name cache
 * must be purged on the next startup (set when the
 * resolved language changed). Writes 1 into `*out` when
 * a purge is pending, 0 otherwise. Returns LP_OK on
 * success, LP_NOT_LINKED when there is no session (the
 * stub echoes 0), LP_INVALID_ARGUMENT on a NULL out.
 * Clearing is NOT a symbol here: after purging, the
 * shell calls lp_language_set_preference with
 * purge_cache_on_next_startup = 0.
 */
LpStatus lp_language_purge_flag(int* out);

/* ================================================================== *
 * U-65 OMNIFILTER + CMDLINE (design §14 U-65; CORE LANDED in
 * linkpoint-base remote main 679aebeb, local base-seed aeda00d,
 * tree d71b5b92; suite 1306 -> 1362, +56 @Test; LIVE-LEG-OK vs
 * the local OpenSim — read-only reference, HEAD 2b73cdf here;
 * the U-66 claim d865c2c2 is in flight there, base-seed NOT
 * touched this cycle). TARGET CONTRACT — same standing as
 * every section above: the base exports no C ABI yet, so this
 * is a documented target contract the base-side export must
 * satisfy; it is NOT a live link. The C-ABI claim itself is
 * NOT landed by this header — the claim is pre-staged in
 * ~/workspace/goals/linkpoint-viewer-for-windows-continual-development/
 * hidden_files/u65-cabi-claim-prestage.md (Windows loop
 * session 189); the WinUI 3 shell spec is
 * u65-omnifilter-spec.md §§0-12 (session 176, §9 amended
 * session 189). Specified in docs/U65-OMNIFILTER-PARAMETERS.md;
 * harness in tools/omnifilter_harness.cpp.
 *
 * PLACEMENT: this section sits after the U-63 C-ABI block
 * (lp_language_*), per the pre-stage §1 standing order
 * (… U-63 C-ABI -> U-65 C-ABI -> U-68 C-ABI -> streaming
 * C-ABI -> U-68 base -> B0-B8). The "before U-68 C-ABI" is
 * CLAIM standing order, not this file's physical order —
 * the U-68 motion section sits earlier in this header
 * (~line 5100); no section is moved to satisfy it.
 *
 * What U-65 is. Firestorm 7.2.5's client-side message rules
 * (Omnifilter — match incoming text, replace / drop /
 * auto-reply to script dialogs) and the chat bar as a
 * command line (CmdLine), reimplemented as a core model +
 * matcher, never a port. One rule = one "needle" in a
 * named rule set; first ENABLED rule in user order wins,
 * one match per message. The core owns the format, the
 * shell owns the file (D65.1, the U-63/U-64 precedent).
 *
 * The matcher (core/filter/MessageRule.kt, read live this
 * cycle): a needle matches sender (exact / substring /
 * regex — sender regex is a FULL match), content (same
 * three — content regex is a PARTIAL/search match; the
 * asymmetry is in Firestorm's code and is kept
 * deliberately), region (exact), owner UUID (exact), and
 * one of 13 source types. Empty content matches anything;
 * empty sender matches any sender; empty type set = ANY
 * type. Case-insensitive matching lowercases both sides
 * for Exact/Substring; for Regex it uses the icase flag
 * on the ORIGINALS. An invalid regex never matches.
 * New-rule defaults = Firestorm's newNeedle (enabled
 * false in the core struct — the editor creates rules
 * enabled; case-insensitive substring on both fields).
 * Dialog haystacks carry one "\nbutton_name=<label>"
 * line per button; offer haystacks parse the region out
 * of the SLURL (SL) or "located at <region> <" (OpenSim).
 * ScriptError is dropped (D65.2): the landed
 * MessageSourceType has 13 entries; ordinal 7 has NO
 * enum entry and "error" is NOT a valid source string.
 *
 * Actions, by hook (the landed three reply fields — there
 * is NO single `action` field, D-U65-C6): on chat/IM paths
 * only chatReplace acts — empty means DROP, non-empty
 * rewrites as "Omnifilter Replacement: [REPLACEMENT]";
 * on notification paths (dialogs/offers) only
 * buttonReply / textBoxReply act — chatReplace is ignored
 * there. A present textBoxReply (even "") submits a
 * textbox reply (blank submits blank, carried as boolean
 * true); absent means no textbox reply. A button label
 * that matches no button answers nothing and the offer
 * surfaces normally (D65.7). Reply delay 0..3 s in
 * 0.1 s steps; a delayed reply re-checks the offer is
 * still pending before sending.
 *
 * The hooks (core/ViewerSession.kt, pins re-read live this
 * cycle at base-seed HEAD 2b73cdf — line numbers WILL have
 * moved since aeda00d): filterInboundChat :5335 (replace-
 * or-drop, D65.3 — the caller must not deliver, note, or
 * history a dropped line); logFilter :5306 (200-row cap,
 * takeLast(200)); maybeAutoAnswerOffer / ScriptDialog /
 * LoadUrl / GroupNotice :~5380-5440; group notices are
 * attachment-only (D65.6 — the notice itself always lands
 * in the store); ScriptPermissions are NEVER auto-answered
 * (D65.5); TP Request dialog 26 has NO v1 hook (D65.4 —
 * a tp_request-only rule can never fire yet, though the
 * source string stays valid); the RLVa gate is
 * check("omnifilter-reply") beside the match (:5311-5320,
 * D65.8 — vacuous until U-42/W12d lands); mute first,
 * filter second (a muted line never fires a rule and never
 * appears in the log). sendChatLine :5547 is the CmdLine
 * interceptor (D65.15 — channel != 0 bypasses CmdLine
 * entirely; a consumed line reports via the local system()
 * line, D65.13; a malformed command is consumed with a
 * usage report, never sent as chat); runChatCommand :5574
 * dispatches the 20 v1 words. Ships OFF Omnifilter / ON
 * CmdLine. Deferred (D65.14): take/package family, /media,
 * /music, rezplat, /zoffset*, trkpos.
 *
 * The 20 v1 words (core/cmdline/CmdLine.kt, exact /
 * case-sensitive match — commandForWord is string equality):
 * gtp / gth / flr / tph / mapto / dd / key2name / offertp /
 * calc / cpcampos / pstcampos / rolld / bw / cao / clrchat /
 * tp2cam / tp2 / /touch / /siton / /standup. tp2 is live
 * in-core (findNearbyByPartialName + teleportHere) — the shell
 * never calls it directly (D-U65-C4). rolld defaults 1d6,
 * dice 1..100, faces 2..1000. calc is the small core
 * evaluator (numbers, + - * /, parens, unary minus; NO
 * functions, variables or % — that limit is recorded).
 * Camera spec is "pos|focus|roll" (roll recorded, never
 * applied — U-61 has no roll). dd clamps 16..1024 m
 * (AgentUpdate, D65.10); bw clamps 50..3000 KBPS
 * (AgentThrottle, D65.11). CmdLineSettings line format is
 * "# linkpoint-cmdline v1" + "enabled=" + one
 * "word.<COMMAND_NAME>=<word>" per command; an empty word
 * disables that command.
 *
 * The store (core/filter/OmnifilterSettings.kt): LLSD v4
 * text, header "linkpoint-omnifilter", version 1;
 * "Default" always exists, cannot be removed; tolerant
 * parse fails safe to OFF. The notecard
 * (core/filter/OmnifilterNotecard.kt): header
 * "omnifilter_rule_set", version 4 (v1-v3 parse; v4 adds
 * reply_delay); owner always read (D65.12 — Firestorm's
 * has("enabled") import quirk is NOT reproduced);
 * duplicate names rejected by the session's import verb.
 * The shell NEVER writes LLSD itself — one implementation,
 * the core's (D-U65-C8).
 *
 * COUNTED SURFACE — 8 names, 0 events (pre-stage §5).
 * 5 getters (lp_omnifilter_json, lp_omnifilter_log_json,
 * lp_omnifilter_capabilities_json, lp_omnifilter_settings_text,
 * lp_cmdline_json) + 3 actions (lp_omnifilter_set_rules,
 * lp_omnifilter_load_text, lp_cmdline_set_enabled).
 * Signatures are adapted to this header's session-global
 * convention — NO session handle, like lp_streaming_json /
 * lp_lod_json (the pre-stage's (session, out, capacity,
 * required) is the Windows claim's canonical form; the
 * same surface with the handle explicit). Getters return
 * int: 0 on success, non-zero when the buffer is too small
 * or until the export lands (the stub returns 1). Actions
 * return LpStatus. Pure helpers carry NO freeze count.
 * Freeze delta 152 -> 160 standalone / 166 -> 174 standing
 * order (B8.12 4-action form; 164 -> 172 if 2-action),
 * PROPOSED-ONLY — the claim itself is not landed (D-U65-C1:
 * the scan's RIDES verdict is OVERTURNED — the engine is
 * core-side and the C++ shell needs the boundary; home
 * STANDALONE).
 *
 * Capabilities (lp_omnifilter_capabilities_json, 11 flat
 * snake_case booleans, audit C7): rules_edit, rule_sets,
 * import_export, filter_log, auto_reply, cmdline,
 * cmdline_teleport, cmdline_camera, cmdline_bandwidth,
 * cmdline_ao, cmdline_take_package. Flip table (B5 owns
 * it; the claim runs the per-key flip proof, B8.12
 * precedent): rules_edit / rule_sets / filter_log /
 * auto_reply / cmdline flip when this claim lands;
 * cmdline_teleport waits on W6a teleportToCoords;
 * cmdline_camera waits on the U-61 shell surface (the
 * core arms are live); cmdline_bandwidth waits on W12a;
 * cmdline_ao waits on U-52; cmdline_take_package waits
 * on the Group B take/package family; import_export stays
 * FALSE in this claim (D-U65-C10 — import/export is a
 * follow-up claim; export rides lp_omnifilter_json, the
 * whole document already contains all sets).
 *
 * DELIBERATELY NOT DECLARED (this section): no
 * lp_teleport_to_person (D-U65-C4 — tp2 live in-core);
 * no import/export symbol (D-U65-C10); no word setter
 * (lp_cmdline_set_word is a follow-up, O-U65-C6 — the
 * rename UI rides it); no Lua symbol (U-59, core binding);
 * no per-word action symbol (words execute inside
 * sendChatLine — the shell never calls them); no mute
 * symbol (the mute hook precedes the filter hook);
 * no RLVa symbol (the gate is core-side, beside the
 * match); no notecard-asset symbol (the inventory write
 * is shell-side via AIS3; parse/serialize live in the
 * core); no gesture symbol (U-60 is playback, not
 * expansion); no event kind (0 events — the log is
 * polled on a 1 s timer while the floater is open; chat
 * effects ride the existing LP_EVENT_CHAT, kind 1).
 * Refusals narrowed (D-U65-C12): LP_INVALID_ARGUMENT only
 * on bad owner UUID / unknown source-type or match-kind
 * string / malformed JSON — "actionless" and "no source
 * type" are editor-side UX guards only, never C-ABI
 * refusals (the landed model has no actionless state and
 * empty types means any type).
 *
 * OPEN (pre-stage §6.2, carried): O-U65-C1 corrupt-vs-empty
 * for lp_omnifilter_load_text (parseStrict: header+version
 * only, or shell compares against the canonical empty
 * document); O-U65-C2 tp_request hook (D65.4); O-U65-C3
 * `error` source (never wired); O-U65-C4 import claim
 * shape; O-U65-C5 per-machine vs per-account file (spec
 * O-U65-6 — Linux stores per-machine under
 * ~/.config/linkpoint/ until Joe/design settles it,
 * D-U65-L1); O-U65-C9 cmdline_camera flip timing;
 * O-U65-C10 cmdline_teleport flip gated on W6a.
 */

/* U-65 constants (verbatim core values — pinned strings the
 * Qt shell renders, not core strings). */
#define LP_OMNIFILTER_HEADER "linkpoint-omnifilter"
#define LP_OMNIFILTER_VERSION 1
#define LP_OMNIFILTER_DEFAULT_SET_NAME "Default"
#define LP_OMNIFILTER_LOG_MAX_ROWS 200
#define LP_OMNIFILTER_REPLY_DELAY_MAX_S 3.0
#define LP_OMNIFILTER_NOTECARD_HEADER "omnifilter_rule_set"
#define LP_OMNIFILTER_NOTECARD_VERSION 4
#define LP_OMNIFILTER_NOTECARD_FILTER "[Omnifilter]"
#define LP_CMDLINE_SETTINGS_HEADER "# linkpoint-cmdline v1"
#define LP_CMDLINE_COMMAND_COUNT 20
#define LP_CMDLINE_DICE_DEFAULT 1
#define LP_CMDLINE_DICE_FACES_DEFAULT 6
#define LP_CMDLINE_DICE_MIN 1
#define LP_CMDLINE_DICE_MAX 100
#define LP_CMDLINE_DICE_FACES_MIN 2
#define LP_CMDLINE_DICE_FACES_MAX 1000
#define LP_CMDLINE_BANDWIDTH_MIN_KBPS 50
#define LP_CMDLINE_BANDWIDTH_MAX_KBPS 3000
#define LP_CMDLINE_DRAW_DISTANCE_MIN_M 16.0f
#define LP_CMDLINE_DRAW_DISTANCE_MAX_M 1024.0f

/* LpFieldMatchKind — the three field match kinds
 * (FieldMatchKind, Firestorm eMatchType ordinals:
 * Exact = 0, Substring = 1, Regex = 2). */
typedef enum LpFieldMatchKind {
    LP_MATCH_EXACT = 0,
    LP_MATCH_SUBSTRING = 1,
    LP_MATCH_REGEX = 2
} LpFieldMatchKind;

/* LpOmnifilterSourceType — the 13 source types
 * (MessageSourceType, Firestorm eType ordinals).
 * Ordinal 7 (ScriptError) is DROPPED (D65.2) — there is
 * no enum entry for it and "error" is not a valid source
 * string; debug chat arrives as LOCAL_CHAT / OBJECT_CHAT
 * by source type. */
typedef enum LpOmnifilterSourceType {
    LP_SOURCE_LOCAL_CHAT = 0,
    LP_SOURCE_GROUP_CHAT = 1,
    LP_SOURCE_NOTICE = 2,
    LP_SOURCE_INVITE = 3,
    LP_SOURCE_INSTANT_MESSAGE = 4,
    LP_SOURCE_OBJECT_CHAT = 5,
    LP_SOURCE_OBJECT_IM = 6,
    LP_SOURCE_DIALOG = 8,
    LP_SOURCE_FRIENDSHIP = 9,
    LP_SOURCE_OFFER = 10,
    LP_SOURCE_TP_LURE = 11,
    LP_SOURCE_TP_REQUEST = 12,
    LP_SOURCE_LOAD_URL = 13
} LpOmnifilterSourceType;

/* LpCmdLineCommand — the 20 v1 commands, in dispatch order
 * (first word-match wins on a word collision; CmdLine.Command
 * enum order). The index IS the command id returned by
 * lp_cmdline_command_for_word. */
typedef enum LpCmdLineCommand {
    LP_CMDLINE_TELEPORT_POSITION = 0,  /* gtp */
    LP_CMDLINE_TELEPORT_HEIGHT = 1,    /* gth */
    LP_CMDLINE_TELEPORT_GROUND = 2,    /* flr */
    LP_CMDLINE_TELEPORT_HOME = 3,      /* tph */
    LP_CMDLINE_TELEPORT_REGION = 4,    /* mapto */
    LP_CMDLINE_DRAW_DISTANCE = 5,      /* dd */
    LP_CMDLINE_UUID_TO_NAME = 6,       /* key2name */
    LP_CMDLINE_OFFER_TELEPORT = 7,     /* offertp */
    LP_CMDLINE_CALC = 8,               /* calc */
    LP_CMDLINE_CAMERA_COPY = 9,        /* cpcampos */
    LP_CMDLINE_CAMERA_PASTE = 10,      /* pstcampos */
    LP_CMDLINE_DICE = 11,              /* rolld */
    LP_CMDLINE_BANDWIDTH = 12,         /* bw */
    LP_CMDLINE_ANIMATION_OVERRIDE = 13, /* cao */
    LP_CMDLINE_CLEAR_CHAT = 14,        /* clrchat */
    LP_CMDLINE_TELEPORT_TO_CAMERA = 15, /* tp2cam */
    LP_CMDLINE_TELEPORT_TO_PERSON = 16, /* tp2 */
    LP_CMDLINE_TOUCH = 17,             /* /touch */
    LP_CMDLINE_SIT_ON = 18,            /* /siton */
    LP_CMDLINE_STAND_UP = 19           /* /standup */
} LpCmdLineCommand;

/* LpOmnifilterRule — one needle, the C carrier for a
 * MessageRule. Fixed capacities: the claim pins truncation
 * vs rejection for overlong fields (the stub truncates on
 * copy; the real export's rule is the claim's). `types`
 * is a bitmask, bit i = the i-th type in declaration order
 * (LOCAL_CHAT bit 0 … LOAD_URL bit 12); 0 = ANY type.
 * `has_text_box_reply` is 1 when the rule carries a textbox
 * reply AT ALL — even "" (blank submits blank, carried as
 * boolean true); 0 means no textbox reply. `reply_delay_ms`
 * is 0..3000 (Firestorm's 0-3 s in 0.1 s steps). */
typedef struct LpOmnifilterRule {
    char name[64];
    int enabled;
    char sender[128];
    int sender_match;           /* LpFieldMatchKind */
    int sender_case_insensitive;
    char content[256];
    int content_match;          /* LpFieldMatchKind */
    int content_case_insensitive;
    char region[64];
    char owner_id[37];          /* UUID text, "" = any owner */
    uint32_t types;             /* bitmask, 0 = any type */
    char chat_replace[256];     /* "" = DROP on chat/IM paths */
    char button_reply[64];      /* label to click, "" = none */
    char text_box_reply[256];
    int has_text_box_reply;
    int reply_delay_ms;         /* 0..3000 */
} LpOmnifilterRule;

/*
 * lp_omnifilter_source_from_ordinal — Firestorm eType ordinal
 * -> LpOmnifilterSourceType value, or -1 for 7 (ScriptError,
 * dropped, D65.2) and any unknown ordinal. Pure: no base
 * state is touched. The stub computes it for real.
 */
int lp_omnifilter_source_from_ordinal(int ordinal);

/*
 * lp_omnifilter_match_kind_from_ordinal — Firestorm eMatchType
 * ordinal -> LpFieldMatchKind value (0..2), or -1 for any
 * unknown ordinal. Pure: no base state is touched.
 */
int lp_omnifilter_match_kind_from_ordinal(int ordinal);

/*
 * lp_omnifilter_match_strings — the SENDER-side match
 * (MessageRuleEngine.matchStrings): regex is a FULL match.
 * Case-insensitive lowercases both sides for Exact/Substring;
 * for Regex it applies the icase flag to the ORIGINALS
 * (Firestorm builds the regex from the original needle and
 * matches the original haystack). An invalid regex never
 * matches (returns 0, never throws). Returns 1 on match,
 * 0 otherwise; NULL needle/haystack is treated as "".
 * Pure: no base state is touched. The stub computes it for
 * real (std::regex ECMAScript — the core uses Kotlin Regex;
 * vectors use only constructs valid in both; the dialect
 * difference is recorded, not hidden).
 */
int lp_omnifilter_match_strings(const char* needle,
                                const char* haystack,
                                int kind,
                                int case_insensitive);

/*
 * lp_omnifilter_search_strings — the CONTENT-side match
 * (MessageRuleEngine.searchStrings): regex is a PARTIAL /
 * search match. Same case and invalid-regex rules as
 * lp_omnifilter_match_strings. Returns 1 on match,
 * 0 otherwise; NULL needle/haystack is treated as "".
 * Pure: no base state is touched.
 */
int lp_omnifilter_search_strings(const char* needle,
                                 const char* haystack,
                                 int kind,
                                 int case_insensitive);

/*
 * lp_omnifilter_rule_matches — the whole-needle match
 * (MessageRuleEngine.matches), in the core's check order:
 * disabled rules never match; a non-empty sender must pass
 * (FULL regex); a set owner must equal exactly (a rule with
 * an owner set never matches a haystack whose owner is
 * unknown — NULL / "" owner_id); a non-empty region must
 * equal exactly (case-sensitive; a rule with a region set
 * never matches an unknown region — NULL / "" region); a
 * non-empty type set must contain the haystack's type
 * (empty set = ANY); a non-empty content must pass
 * (PARTIAL regex). Empty sender/content match anything.
 * `source_type` is an LpOmnifilterSourceType value.
 * Returns 1 on match, 0 otherwise; a NULL rule returns 0.
 * Pure: no base state is touched. First-enabled-rule-wins
 * is the CALLER's loop over rules in user order — the
 * matcher itself is one rule at a time, like the core's.
 */
int lp_omnifilter_rule_matches(const LpOmnifilterRule* rule,
                               const char* sender,
                               const char* content,
                               const char* region,
                               const char* owner_id,
                               int source_type);

/*
 * lp_omnifilter_reply_delay_ms — the delay clamp
 * (MessageRule.replyDelaySeconds / rulesFromLlsd): seconds
 * clamped to 0..3, converted to milliseconds (0..3000).
 * 3.0 is accepted, 3.1 clamps to 3000. Pure: no base state
 * is touched.
 */
int lp_omnifilter_reply_delay_ms(double seconds);

/*
 * lp_omnifilter_dialog_content — the dialog haystack builder
 * (MessageHaystack.forDialog): the dialog message plus one
 * "\nbutton_name=<label>" line per button, so a rule can
 * match on a button label. Writes the NUL-terminated
 * content into `out`; returns 1 on success, 0 when `out`
 * is NULL, `out_len` is 0, or the content does not fit
 * (the caller sizes the buffer; nothing is truncated
 * silently — a truncated haystack would match the wrong
 * rules). A NULL message is treated as ""; a NULL buttons
 * array with button_count 0 is the no-button (textbox)
 * shape. Pure: no base state is touched.
 */
int lp_omnifilter_dialog_content(const char* message,
                                 const char* const* buttons,
                                 int button_count,
                                 char* out, size_t out_len);

/*
 * lp_omnifilter_parse_offer_region — the offer-region parse
 * (MessageHaystack.parseOfferRegion): SL grids carry a URL —
 * split on "/", dropping empty tokens; 7 tokens, region is
 * token -4, %XX-unescaped (a wrong token count yields
 * "UnknownRegion", exactly as Firestorm sets it); OpenSim
 * carries "located at <region> <x, y, z>" — the region is
 * the text between "located at " and the following " <".
 * Returns 1 and fills `out` with the region (or
 * "UnknownRegion") when a region is determined; returns 0
 * and leaves `out` untouched when no region can be
 * determined (empty description, or neither shape — the
 * core returns null there, no region gate). Returns 0 on a
 * NULL description / out / out_len 0, or when the region
 * does not fit. Pure: no base state is touched.
 */
int lp_omnifilter_parse_offer_region(const char* description,
                                     char* out, size_t out_len);

/*
 * lp_cmdline_first_word — the first word of a trimmed line
 * (CmdLine.firstWord): "" for a blank line. Writes the word
 * into `out`; returns 1 when a word was found, 0 for a blank
 * line (out is set to "") or a NULL line / out / out_len 0.
 * Pure: no base state is touched.
 */
int lp_cmdline_first_word(const char* line, char* out, size_t out_len);

/*
 * lp_cmdline_args_after — everything after the first word,
 * trimmed (CmdLine.argsAfter). Writes the args into `out`;
 * returns 1 on success, 0 on a NULL line / out / out_len 0.
 * Pure: no base state is touched.
 */
int lp_cmdline_args_after(const char* line, char* out, size_t out_len);

/*
 * lp_cmdline_command_for_word — the word -> command lookup
 * (CmdLineSettings.commandForWord): EXACT, case-sensitive
 * string equality against the 20 shipped default words
 * ("GTP" is NOT "gtp"). Returns the LpCmdLineCommand index
 * (0..19), or -1 when no command uses that word (the line
 * is ordinary chat — D-U65-4, the composer never blocks an
 * unknown word). A NULL / empty word returns -1. Pure: no
 * base state is touched. NOTE: this is the DEFAULT-word
 * table — a renamed word (follow-up, O-U65-C6) is resolved
 * by the core's settings, not here.
 */
int lp_cmdline_command_for_word(const char* word);

/*
 * lp_cmdline_default_word — the shipped default word for a
 * command (CmdLine.Command.defaultWord, Firestorm 7.2.5's
 * settings.xml values). Returns the word, or NULL for an
 * out-of-range command index. Pure: no base state is touched.
 */
const char* lp_cmdline_default_word(int command);

/*
 * lp_cmdline_parse_position — parses "x y [z]" (CmdLine.
 * parsePosition, the `gtp` argument shape): 2 or 3 numeric
 * parts; with 2 parts z is unset (the core keeps the current
 * z — `has_z` is 0). Returns 1 on success (fills xyz and
 * *has_z), 0 on a wrong part count, a non-numeric part, or
 * a NULL args / xyz / has_z. Pure: no base state is touched.
 */
int lp_cmdline_parse_position(const char* args, float xyz[3],
                              int* has_z);

/*
 * lp_cmdline_parse_dice — parses "[dice] [faces]"
 * (CmdLine.parseDice): defaults 1d6 when args are empty;
 * dice 1..100, faces 2..1000. Returns 1 on success (fills
 * *dice_out / *faces_out), 0 on more than 2 parts, a
 * non-numeric part, an out-of-range value, or a NULL args /
 * dice_out / faces_out. Pure: no base state is touched.
 */
int lp_cmdline_parse_dice(const char* args, int* dice_out,
                          int* faces_out);

/*
 * lp_cmdline_evaluate_calc — evaluates an arithmetic
 * expression (CmdLine.evaluateCalc): numbers, + - * /,
 * parentheses, unary minus. Sets *ok to 1 and returns the
 * value on success; sets *ok to 0 and returns 0 on any
 * error (bad syntax, division by zero, empty, trailing
 * junk). Functions, variables and % are NOT supported —
 * that limit is the core's, recorded here. Returns 0 and
 * sets *ok to 0 on a NULL expression / ok. Pure: no base
 * state is touched.
 */
double lp_cmdline_evaluate_calc(const char* expression, int* ok);

/*
 * lp_cmdline_parse_camera_spec — parses a camera copy/paste
 * spec "x,y,z|x,y,z|roll" (CmdLine.parseCameraSpec,
 * Firestorm's "pos|focus|roll"). Returns 1 on success
 * (fills pos / focus / roll), 0 on a wrong part count, a
 * non-numeric component, or a NULL spec / pos / focus /
 * roll. Roll is recorded, never applied (U-61 has no roll).
 * Pure: no base state is touched.
 */
int lp_cmdline_parse_camera_spec(const char* spec,
                                 float pos[3], float focus[3],
                                 float* roll);

/*
 * lp_cmdline_format_camera_spec — formats a camera spec
 * (CmdLine.formatCameraSpec): "x,y,z|x,y,z|roll", integral
 * floats printed without a fraction ("128" not "128.0").
 * Writes the NUL-terminated spec into `out`; returns 1 on
 * success, 0 on a NULL pos / focus / out, out_len 0, or
 * when the spec does not fit. Pure: no base state is touched.
 */
int lp_cmdline_format_camera_spec(const float pos[3],
                                  const float focus[3],
                                  float roll,
                                  char* out, size_t out_len);

/*
 * lp_omnifilter_json — the live document (pre-stage §5.1):
 * {"enabled": bool, "selected_set": "<name>", "sets":
 * [{"name": "<name>", "rules": [<rule>]}]}, one rule object
 * per rule in user order:
 * {"name": ..., "enabled": bool, "sender": {"text": ...,
 * "match": "exact"|"substring"|"regex", "case_sensitive": bool},
 * "content": {...}, "region": "<exact or \"\">",
 * "owner_id": "<uuid or \"\">", "sources": ["local_chat", ...],
 * "chat_replace": "...", "button_reply": "...",
 * "text_box_reply": "...", "delay": 0.0}.
 * Rules carry no `order` key — array order is user order;
 * the claim assigns order = array index (the core sorts by
 * order). A present `text_box_reply` (even "") submits a
 * textbox reply; absent means no textbox reply. `delay` is
 * seconds, 0..3. Source strings are the 13 names in
 * snake_case (local_chat, group_chat, notice, invite, im,
 * obj_chat, object_im, dialog, friendship, offer, tp_lure,
 * tp_request, load_url). Fills `out` (NUL-terminated JSON);
 * returns 0 on success, non-zero when the buffer is too
 * small or until the export lands (the stub returns 1).
 */
int lp_omnifilter_json(char* out, size_t out_len);

/*
 * lp_omnifilter_log_json — the filter log (pre-stage §5.1,
 * spec §4): {"entries": [{"time": "HH:mm:ss", "rule": ...,
 * "type": ..., "action": "...", "detail": ...}]} (200 rows
 * max, newest last). `action` is the core's sentence
 * verbatim ("Dropped GROUP_CHAT from X", "Replaced ...",
 * "Reply blocked by enforcement: ...", "No button 'x' on
 * dialog from ...; dialog shown", "Suppressed LoadURL offer
 * from ..."); `type` and `detail` are added by the claim
 * (D-U65-C7 — the landed FilterLogEntry is only
 * (timestampMs, ruleName, action); the claim extends it).
 * `detail` never carries the full message body (spec §4).
 * Polled on a 1 s timer while the floater is open; never
 * pushed, no event kind. Fills `out` (NUL-terminated JSON);
 * returns 0 on success, non-zero when the buffer is too
 * small or until the export lands (the stub returns 1).
 */
int lp_omnifilter_log_json(char* out, size_t out_len);

/*
 * lp_omnifilter_capabilities_json — the 11 flat snake_case
 * booleans (pre-stage §5.3, audit C7): {"rules_edit": bool,
 * "rule_sets": bool, "import_export": bool, "filter_log": bool,
 * "auto_reply": bool, "cmdline": bool, "cmdline_teleport": bool,
 * "cmdline_camera": bool, "cmdline_bandwidth": bool,
 * "cmdline_ao": bool, "cmdline_take_package": bool}. A key is
 * true only when the capability is live in the running build,
 * never when it is specced (the Session 172 milestone-true
 * rule). `import_export` stays false in this claim
 * (D-U65-C10). Fills `out` (NUL-terminated JSON); returns 0
 * on success, non-zero when the buffer is too small or until
 * the export lands (the stub returns 1).
 */
int lp_omnifilter_capabilities_json(char* out, size_t out_len);

/*
 * lp_omnifilter_settings_text — the LLSD v4 text
 * (ViewerSession.omnifilterSettingsText() verbatim) for the
 * shell's ~/.config/linkpoint/omnifilter.xml write
 * (D-U65-C8). The shell never writes LLSD itself — one
 * implementation, the core's. Fills `out` (NUL-terminated);
 * returns 0 on success, non-zero when the buffer is too
 * small or until the export lands (the stub returns 1).
 */
int lp_omnifilter_settings_text(char* out, size_t out_len);

/*
 * lp_cmdline_json — {"enabled": bool, "words":
 * {"<COMMAND_NAME>": "<word>", ...}} (20 entries at the
 * shipped defaults; pre-stage §5.1). Read-only in M2 — no
 * word setter in this claim; the rename UI is a follow-up
 * (O-U65-C6). Fills `out` (NUL-terminated JSON); returns 0
 * on success, non-zero when the buffer is too small or until
 * the export lands (the stub returns 1).
 */
int lp_cmdline_json(char* out, size_t out_len);

/*
 * lp_omnifilter_set_rules — whole-document replace
 * (pre-stage §3 step 6): applies the lp_omnifilter_json
 * document (enabled flag + sets + selected set) to the
 * core's matcher. The core replaces its rule set wholesale;
 * the shell never sends deltas. Returns LP_OK;
 * LP_INVALID_ARGUMENT only on bad owner UUID / unknown
 * source-type or match-kind string / malformed JSON
 * (D-U65-C12); `delay` outside 0..3 is clamped (LLSD
 * precedent); LP_NOT_LINKED with no session (the stub's
 * answer for a well-formed document). The push rides the
 * file's 5 s dirty timer — one push per dirty window,
 * never per keystroke.
 */
LpStatus lp_omnifilter_set_rules(const char* json);

/*
 * lp_omnifilter_load_text — strict LLSD v4 parse
 * (pre-stage §3 step 6, parseStrict): loads the settings
 * text into the live document. Invalid text returns
 * LP_INVALID_ARGUMENT and the live document is untouched —
 * the shell shows the §8 "could not be read" line and
 * leaves the file on disk, never deleted, never silently
 * repaired. A NULL text returns LP_INVALID_ARGUMENT; a
 * valid text with no session returns LP_NOT_LINKED (the
 * stub's answer). Whether a legitimately empty document
 * parses to DEFAULT is the claim's pin (O-U65-C1).
 */
LpStatus lp_omnifilter_load_text(const char* text);

/*
 * lp_cmdline_set_enabled — the FSCmdLine master toggle only
 * (D-U65-C9). OFF means the composer skips the CmdLine step
 * entirely; the /lua check still runs (U-59 is independent).
 * Returns LP_OK on success, LP_NOT_LINKED with no session
 * (the stub's answer for 0/1), LP_INVALID_ARGUMENT for an
 * `enabled` outside 0/1.
 */
LpStatus lp_cmdline_set_enabled(int enabled);

/* ---- U-63 LANGUAGE section (Settings · LANGUAGE, the
 * WinUI 3 section spec mirrored to Linux parameters) ----
 *
 * Source: the WinUI 3 LANGUAGE section spec (Windows loop
 * session 184, hidden_files/language-section-spec.md,
 * §§0–12, COMPLETE ~05:45 CST Dec 1, 2026) — the native
 * shell layer on top of the landed U-63 core (base remote
 * b72d1104, record 765ee1ff) and the pre-staged C-ABI
 * claim (u63-cabi-claim-prestage.md, session 183).
 * Specified in docs/LANGUAGE-SECTION-PARAMETERS.md;
 * harness in tools/language_section_harness.cpp. This
 * block adds 0 new C-ABI names (spec §8) — it pins the
 * section contract the shell implements against the
 * four counted names + five pure helpers below, and
 * records the claim's freeze arithmetic.
 *
 * The section (D-LANG-1): LANGUAGE is an eighth
 * category pill in Settings — on Linux its own Settings
 * section (D-LANG-L1), not the cycle-24 GENERAL-row
 * placement. LIVE in M2 (D-LANG-2): the picker, the
 * public checkbox, Apply, and the file persist are live
 * pre-login and in-session; only the cap POST is
 * session-gated (LP_NOT_LINKED outside a session gates
 * the POST, not the section).
 *
 * Apply semantics (D-LANG-3, spec §5 — write-then-
 * update, the voice-processing / recording-consent
 * precedent): the section has its OWN Apply button,
 * never piggybacked on SAVE CHANGES. (1) Read the
 * picker row -> code and the checkbox ->
 * language_is_public. (2) Persist the per-account file
 * FIRST (the core's v1 format verbatim); a failed write
 * surfaces a status line ("Could not save the language
 * preference.") and stops — the session value is not
 * changed when the file did not persist. (3) Call
 * lp_language_set_preference; when the RESOLVED language
 * changes the core sets purge_cache_on_next_startup
 * itself and fires the cap POST (a different code that
 * resolves to the same catalogue sets no flag and fires
 * no POST). (4) Public-only flip (D-U63-C4, K-LANG-9):
 * after any set where language_is_public changed but
 * the resolved language did not, the shell calls
 * lp_language_update_agent_language to force the
 * re-POST — the core posts only on a resolved-language
 * change, so a public-only flip needs the shell push
 * (the Android bridge does NOT do this — O-U63-C6 —
 * and must not be copied here). (5) Re-render the shell
 * chrome from the catalogue in the new resolved language
 * immediately — live switch, no restart (D-LANG-4; the
 * official viewer applies on next run, K-LANG-2).
 * (6) Status line (below). The purge line appears while
 * the flag is set.
 *
 * Pre-login rule (D-LANG-5): before any account is
 * chosen the shell renders in the system language
 * (resolve("default") against systemLanguage()); once
 * an account is chosen, that account's stored
 * preference governs. The preference is per-account,
 * never per-machine. No language row on the login
 * screen itself (D-LANG-8) — the picker lives only in
 * Settings; the login screen renders in the resolved
 * language for the chosen account.
 *
 * Purge-flag behaviour (D-LANG-6): the flag is set by
 * lp_language_set_preference on a resolved-language
 * change and cleared through the same setter, exactly
 * per the core contract — and the section shows the
 * pending state honestly ("Names will re-translate on
 * next start." while lp_language_purge_flag reads 1)
 * without ever claiming a purge happened. The flag has
 * no consumer on any shell yet (O-U63-R8, K-LANG-8):
 * no inventory-name cache exists anywhere; the real
 * purge happens when the Linux inventory-name cache
 * lands. Until then the flag is set/cleared per
 * contract and the line is the honest pending state.
 *
 * Capabilities map (D-LANG-7): the settings
 * capabilities map (lp_settings_capabilities_json,
 * settings spec §8) gains "language": true — the
 * SHELL-side map key, saying only "this section's
 * controls are live". This is NOT a base getter:
 * D-U63-C3 forbids lp_language_capabilities_json
 * (availability is session-gated + per-region cap,
 * reported by LP_NOT_LINKED on the verbs; a static
 * capabilities getter would lie). NO such symbol is
 * declared here. One key for the whole section, not
 * per-control.
 *
 * {name} substitution is shell-side (D-LANG-9,
 * D-U63-C6): lp_language_string renders placeholders
 * INTACT; the shell substitutes them (Qt
 * QString::arg() chains at the call site). An unknown
 * variable stays literal (never blank, never dropped).
 * The shell NEVER re-translates or "fixes" fr/ja
 * (D-LANG-10, D63.5): the .ts catalogue is GENERATED
 * from the core inventory, never hand-edited;
 * native-speaker review is owed at the core before
 * release (O-U63-R4) — a release gate, not a landing
 * gate, and not this section's to perform.
 *
 * Status line (spec §3, after Apply): "Interface
 * language saved for this account — <native name>
 * (<resolved code>). <grid line>." The grid line is
 * "The grid is told now." with a live session,
 * "The grid is told when you connect." pre-login
 * (K-LANG-5: the bridge line is the pre-login case
 * only — do not copy it verbatim into the in-session
 * case). No-session behaviour (T11): steps 1–2 run,
 * the POST is deferred to the next login / region
 * change, and the status line says "told when you
 * connect" — never "told now" without a session. A
 * failed POST is silent by core design; the section
 * surfaces only what the shell itself failed to do
 * (a file write). A missing cap (LP_NOT_LINKED) is
 * not an error state in the UI.
 *
 * CLAIM PRE-STAGE §5 RECAP (recorded here, NOT
 * re-decided — the claim owns its home/scope): the
 * U-63 claim adds 4 counted names (2 getters + 2
 * actions) + 5 pure helpers (no freeze count):
 *   - lp_language_get_preference (getter, writes the
 *     STORED code — "default" means the system
 *     language, NOT the resolved code);
 *   - lp_language_set_preference (action; the flag
 *     clears through this setter, no separate clear
 *     symbol);
 *   - lp_language_update_agent_language (action;
 *     shell calls it only to force a re-POST, e.g.
 *     after a public-only flip, D-U63-C4);
 *   - lp_language_purge_flag (getter, read-only);
 *   - pure helpers lp_language_normalize,
 *     lp_language_map_regional, lp_language_resolve,
 *     lp_language_grid_code, lp_language_string.
 * Freeze arithmetic (standing order): 152 -> 156 /
 * 162 -> 166 (E-1 +2, LOD +4, B8.12 +4 in the landing
 * order); 160 -> 164 if B8.12 takes its 2-action form.
 * (Cycle 24 recorded the same +4 as 160 -> 164
 * PROPOSED-ONLY under the then-current freeze 160 —
 * same delta, different base; the claim session pins
 * the base.) NO lp_language_capabilities_json
 * (D-U63-C3). NO locale-seam symbol (D-U63-C8). NO
 * native-name symbol. The claim itself is NOT landed
 * by this header — this section is the TARGET CONTRACT
 * the claim's export must satisfy, like every prior
 * Linux cycle's contract.
 *
 * DELIBERATELY NOT DECLARED (this section): no new
 * C-ABI name of any kind (spec §8: 0 new names); no
 * picker-index symbol (the picker rows are Qt-side
 * data — the harness models the index mapping, it is
 * not a C-ABI surface); no purge-condition symbol
 * (the resolved-change rule is a harness-local model
 * over lp_language_resolve); no settings-capabilities
 * getter (D-U63-C3); no "Translate incoming chat" row
 * (that is U-50, K-LANG-1 — never share a control, a
 * pref key, or a capabilities key with `language`);
 * no German row (G-LANG-1, follow-up); no .ftl import
 * button (G-LANG-4); no new event kind, no new
 * session event (the language change is a shell-side
 * re-render, not an event the base fires).
 */

/* LANGUAGE-section constants (verbatim section copy,
 * the cycle-22 LP_RECORDING_* precedent — pinned
 * strings the Qt shell renders, not core strings). */
#define LP_LANGUAGE_SECTION_PICKER_ROW_COUNT 4
#define LP_LANGUAGE_SECTION_CAPABILITIES_KEY "language"
#define LP_LANGUAGE_SECTION_STATUS_GRID_NOW "The grid is told now."
#define LP_LANGUAGE_SECTION_STATUS_GRID_LATER "The grid is told when you connect."
#define LP_LANGUAGE_SECTION_PURGE_LINE "Names will re-translate on next start."

/*
 * U-69 SMOOTH ASSET STREAMING, PRIORITY — the STREAMING /
 * PRIORITY half only (mirror cycle 28, 2026-12-01).
 *
 * Sources (read this cycle, in full, before writing
 * anything): the Windows session-180 shell spec
 * (~/workspace/goals/linkpoint-viewer-for-windows-continual-development/hidden_files/u69-asset-streaming-spec.md,
 * 840 lines, §§0–14); the Apple session-342 survey
 * (~/workspace/goals/linkpoint-viewer-for-apple-platforms-continual-development/hidden_files/test-vectors/session342-u69-survey.md,
 * F342.1–F342.8); design NEW-VERSION-DESIGN.md §14 U-69
 * (:2346-2380). The LOD half is NOT this cycle — it is
 * already specced and mirrored (cycles 13/14: the
 * resolver, lp_lod_json / lp_lod_capabilities_json /
 * lp_set_lod_factor / lp_set_draw_distance, the LOD
 * Settings section + debug overlay). This section lands
 * only the streaming half and cross-references the LOD
 * half where the two touch (T7/T15 below).
 *
 * THE PRIORITY MODEL (§2 of the spec, F342.1/F342.2):
 * the official viewer orders the queue by ONE number —
 * on-screen pixel area (mMaxVirtualSize, "the largest
 * virtual size of the image, in pixels — how much data
 * do we need?"), which already folds distance + size
 * together; distance is never a separate priority. Only
 * the highest-priority request gets service time; the
 * rest wait near the queue "where they can be cheaply
 * reprioritized" as the camera moves. Creation calls
 * take a boost level (default BOOST_NONE); avatar/UI
 * textures are created boosted so they outrank world
 * textures at equal virtual size. The boost enum's
 * exact members are UNPINNED (llgltexture.h 404'd in
 * the survey — G-U69-1); until the landing pins the
 * official EBoostLevel, this header carries the
 * spec's four SHELL-SIDE ordering classes (D-U69-1):
 * ON_DEMAND > AVATAR > UI > WORLD. They are display
 * labels and ordering ranks, NOT wire values — the
 * base claim owns the enum pin, and if the official
 * enum has more members the table extends, it does
 * not re-derive. Boost breaks ties; it never
 * overrides virtual size (T3).
 *
 * DEMOTION IS DELAY, NEVER A DROP (design §14 (7)
 * scope guard, D-U69-8): a demoted request still
 * completes when its turn comes (T9); the only
 * cancellation the design allows is an object leaving
 * the region (T16). The shell never offers a "cancel
 * download" control — there is nothing honest for it
 * to cancel. The U-60 gate is the same seam: with
 * noAssetFetch on, priorities are suppressed (priority
 * zero) and the card shows the gate state, not zeros
 * pretending to be a quiet queue (T10, §3.2).
 *
 * ON-DEMAND FETCH (§4, Firestorm March 2021,
 * F342.5): a texture the user requests directly
 * (drag-drop from Inventory onto a prim, or
 * double-click in the 3D view) makes a direct call
 * instead of waiting in the normal queue — measured
 * 15–30 s → under 2 s in the article, a 2021
 * measurement on another viewer, NEVER a Linkpoint
 * promise and never UI copy. The code-level
 * mechanism (which boost/priority the direct call
 * sets) is UNPINNED (K-U69-7/G-U69-2) and must be
 * pinned from the Firestorm source at landing. What
 * IS pinned here: the call is one-shot and
 * idempotent (a second call for the same id while
 * on-demand in flight returns success with no second
 * request — the base's request-once shape); the cap
 * is 1 on-demand slot of the texture gate's 2, so the
 * scene queue always keeps ≥ 1 slot (D-U69-2, T6);
 * the cap value is revisable if the gate size
 * changes (G-U69-11) but the RULE (scene keeps a
 * slot) is not. M3 only — contract-only in M2
 * (no 3D view, no prim to drop onto). Textures
 * only in M3; a mesh/material id returns the
 * spec's LP_UNSUPPORTED until the follow-up lands
 * (O-U69-3, D-U69-7).
 *
 * DISCARD REFINEMENT (§5.2, F342.3): discard levels
 * are the texture LOD — a texture first arrives
 * coarse and refines as it grows on screen;
 * setDesiredDiscard re-targets the desired discard
 * as the needed resolution grows, and getLastFetchState
 * reports requested vs decoded discard separately
 * (T19 — the two numbers are never merged into one
 * "quality" figure). Discard is halving per level:
 * 1024 → 512 is 1 level, → 256 is 2, → 128 is 3;
 * 2048 → 512 is 2 (T4). Whether the GetTexture cap
 * serves a discard is UNVERIFIED (G-U69-3) — if it
 * cannot, refinement waits and today's behaviour
 * stands (whole-asset fetch + decode-time discard,
 * which saves decode, not bandwidth — K-U69-5).
 * The shell shows no "refining…" state until the
 * cap pin lands; a texture that arrives whole is
 * shown as arrived, never as "coarse, refining".
 *
 * THE FRAME-BUDGET PUMP (§5.1, F342.1): the official
 * update(F32 max_time_ms) is a main-thread pump with
 * an explicit time budget — "loading region never
 * freezes the frame". One tick, shared with U-68:
 * the renderer calls lp_streaming_tick() once per
 * rendered frame beside lp_motion_tick(), and the
 * pump drives the priority recompute (camera moved →
 * priorities changed → queue re-sorted). The budget
 * value itself is the base claim's number, not this
 * header's — the shell displays budget_ms from the
 * snapshot, never a hardcoded 8 (G-U69-10; T5's
 * 8 ms / 2 ms per request is illustrative arithmetic,
 * not a measurement). Overruns are counted, not
 * hidden (budget_overruns_session).
 *
 * CACHE + BANDWIDTH (§5.3) are follow-ups, honestly
 * labelled: NO persistent cache in M2 (a relogin
 * re-downloads; the card shows this-session bytes
 * only — D-U69-5, no rate, no ETA, no percentage
 * anywhere); NO bandwidth control in M2 (the
 * Settings Maximum Bandwidth row stays DISABLED, G8;
 * the card shows no rate — a shell-computed rate
 * would be an invention, not a measurement).
 * U-29's VRAM-bias guard rides this chain (F342.8)
 * but has no VRAM source in the base until the
 * Filament renderer exists (M3, G-U69-7) — the shell
 * shows no VRAM figure in M2.
 *
 * M2 SHIP SHAPE (§6): Diagnostics STREAMING detail
 * card (§3 of the spec, tag [NET-03-STRM], title
 * ASSET STREAMING, polled 1 s, no new event) is
 * LIVE for counts; the budget + on-demand rows are
 * NOT CONNECTED with their honest lines; Settings
 * NETWORK rows UNCHANGED; Cache screen rows
 * UNCHANGED; on-demand CONTRACT-ONLY
 * (lp_streaming_fetch_now exists in this header and
 * returns the spec's LP_UNSUPPORTED in M2 builds
 * until the M3 entry points land — see the
 * LP_UNSUPPORTED note below); NO file written in
 * M2; NO shell-side priority computation in M2
 * (D-U69-4 — the shell does not compute virtual
 * sizes, sort a queue, or simulate a pump; where
 * the base has no numbers, the card says so).
 *
 * M3 LIVE SHAPE (§7, specified, NOT built): the
 * streaming pill — "STREAMING n pending" over the
 * 3D viewport's bottom edge, shown only when n > 0
 * and the session is connected, tap navigates to
 * Diagnostics · 5020, counts only (no percentage,
 * rate, or ETA); the pump runs per frame; the
 * on-demand entry points live under the D-U69-2
 * cap; discard refinement live (the rendered mip
 * tracks the virtual size); mesh LOD fetch live
 * (the LOD half — header first, then only the byte
 * range of the LOD the camera needs; T7's 4,352 B
 * of a 512 KiB asset = 0.83% is illustrative).
 *
 * DIAGNOSTICS STREAMING CARD VALUES (§3.2, the
 * honesty core — the Qt 6 consumption shape):
 * "—" before the first real arrival, never a zero
 * that means "measured zero"; a count of 0 after a
 * successful poll IS a real zero (empty queue).
 * Staleness rule: a snapshot older than 10 s shows
 * "—" on every row with the card-level line
 * "streaming data stale — last update Xs ago"
 * (T17). No invented bandwidth: bytes downloaded
 * this session only. The U-60 gate line: when
 * no_asset_fetch is on, the header line reads
 * "Asset fetching off (text mode — U-60)" and the
 * pending rows show "—" (not 0 — the queue is
 * suppressed, not empty). Logged out: the probe
 * section only. No per-asset list (counts + the
 * single top-waiting asset only); no "PRIORITISE"
 * button (reprioritization is the camera's job);
 * no cache numbers on the card. COPY TELEMETRY
 * already covers this card (the snapshot file
 * includes the lp_streaming_json payload verbatim;
 * asset UUIDs are not credentials).
 *
 * §8 C-ABI PROPOSALS AS THE CONTRACT'S BASIS
 * (recorded here, NOT decided — the claim owns the
 * freeze; do not claim the U-69 C-ABI claim, which
 * is pre-staged only, Session 169, gated): +2
 * getters + 1 action + 0 events — proposed-only,
 * nothing frozen. On the Session 179 counting
 * (152 firm + 8 U-68 proposed = 160), this spec
 * takes the proposed max to 163. The LOD names
 * (lp_lod_json, lp_lod_capabilities_json,
 * lp_set_lod_factor, lp_set_draw_distance) are the
 * LOD C-ABI claim's (Session 168) and are NOT
 * re-proposed here. Home: B8, after U-68's names,
 * each gated on its entry's base half landing.
 * The base has NO exported C ABI yet at all, so
 * this header remains a documented TARGET CONTRACT
 * the base-side export must satisfy — labelled so,
 * never a fake link.
 *
 * LP_UNSUPPORTED / LP_BUSY NOTE (spec §8.3 names
 * them; this header does NOT add them — the
 * cycle-22 LP_NOT_CONNECTED precedent): the spec's
 * lp_streaming_fetch_now returns LP_UNSUPPORTED in
 * M2 builds and for non-texture ids, and LP_BUSY
 * when the on-demand cap is full. This header's
 * LpStatus has no LP_UNSUPPORTED / LP_BUSY
 * enumerators, so until the export lands the stub
 * returns LP_NOT_LINKED for every session call
 * (no session, no export), and LP_INVALID_ARGUMENT
 * for a malformed id. The claim session reconciles
 * the return-code names if it pins LP_UNSUPPORTED /
 * LP_BUSY as distinct; the shell must not invent
 * the enumerators itself. Likewise lp_streaming_tick
 * returns the spec's LP_UNSUPPORTED in M2 — here
 * LP_NOT_LINKED until the export lands.
 *
 * DELIBERATELY NOT DECLARED (this section): no
 * lp_streaming_set_priority action (reprioritization
 * is the camera's job, §2); no lp_streaming_cancel
 * action (demotion is delay, never a drop, §2);
 * no lp_set_bandwidth action (bandwidth row stays
 * disabled until the adaptation claim lands,
 * §5.3); no per-asset list getter (the card shows
 * counts + top-waiting only, G-U69-12); no rate /
 * ETA / percentage getter (D-U69-5); no persistent-
 * cache symbol (§5.3); no mesh/material on-demand
 * symbol (O-U69-3 — textures only); no VRAM /
 * U-29-bias symbol (G-U69-7); no Filament/renderer
 * symbol (the pill is a Qt 6 overlay, specified in
 * docs/U69-ASSET-STREAMING-PARAMETERS.md, not
 * built here); no event kind (0 events — the card
 * polls lp_streaming_json on the Diagnostics 1 s
 * timer, D-U69-3); no boost-enum wire values
 * (G-U69-1 — the LpStreamingBoost ranks below are
 * shell-side ordering labels only).
 */

/* U-69 streaming constants (spec §§2/4/5, D-U69-1/2). */
#define LP_STREAMING_TEXTURE_GATE_SLOTS 2
#define LP_STREAMING_MESH_GATE_SLOTS    4
#define LP_STREAMING_SCULPT_GATE_SLOTS  2
#define LP_STREAMING_ON_DEMAND_CAP      1
#define LP_STREAMING_STALE_SNAPSHOT_SECONDS 10
#define LP_STREAMING_ON_DEMAND_HONEST_LIMIT \
    "On-demand fetch jumps the queue; it cannot make the grid serve faster."

/* LpStreamingBoost — the spec's four SHELL-SIDE ordering
 * classes (D-U69-1), ranked ON_DEMAND > AVATAR > UI >
 * WORLD. These are display labels and ordering ranks,
 * NOT the official viewer's EBoostLevel wire values
 * (G-U69-1 — llgltexture.h lives under indra/llrender/
 * and its enum members are unpinned; the base claim
 * pins them). The numeric values ARE the ranks, so a
 * plain integer comparison orders two boosts. */
typedef enum LpStreamingBoost {
    LP_STREAMING_BOOST_WORLD     = 0,
    LP_STREAMING_BOOST_UI        = 1,
    LP_STREAMING_BOOST_AVATAR    = 2,
    LP_STREAMING_BOOST_ON_DEMAND = 3
} LpStreamingBoost;

/*
 * lp_streaming_virtual_size — the pure ordering key
 * (§2, F342.2, T1): a texture's virtual size is the
 * pixel area it occupies on screen,
 * screen_width_px * screen_height_px. A 1024x1024
 * texture drawn at 256x256 screen px has virtual
 * size 65,536 px; the same asset at twice the
 * distance occupies a quarter of the area (T2 —
 * area scales as 1/d^2), so distance is already
 * inside the number. Returns -1.0f for a negative,
 * NaN, or infinite input (a virtual size is never
 * negative); 0.0f is valid — an off-screen texture
 * has virtual size 0 and the LOWEST priority, never
 * a cancellation (T11).
 */
float lp_streaming_virtual_size(float screen_width_px,
                                float screen_height_px);

/*
 * lp_streaming_boost_rank — the pure D-U69-1 rank of
 * a boost class (0 WORLD .. 3 ON_DEMAND); -1 for a
 * value outside the enum. Boost breaks ties; it
 * never overrides virtual size (T3): a world
 * texture at 262,144 px outranks an avatar texture
 * at 65,536 px, while at equal virtual size the
 * avatar texture wins.
 */
int lp_streaming_boost_rank(LpStreamingBoost boost);

/*
 * lp_streaming_discard_levels — the pure discard
 * count (§5.2, T4): halving per level, from_px down
 * to to_px. 1024 -> 512 is 1, -> 256 is 2, -> 128
 * is 3; 2048 -> 512 is 2; 512 -> 512 is 0. Returns
 * -1 for a non-positive input or when to_px is
 * larger than from_px (a discard never grows the
 * texture). Discard is a level count, never a pixel
 * count.
 */
int lp_streaming_discard_levels(int from_px, int to_px);

/*
 * lp_streaming_pump_requests_per_frame — the pure
 * T5 budget arithmetic: budget_ms / ms_per_request
 * (integer division). At an 8 ms budget with 2 ms
 * per request the pump serves 4 requests per frame;
 * a 200-texture region-entry burst then needs >= 50
 * frames to drain (see lp_streaming_burst_frames).
 * Both figures are ILLUSTRATIVE — the budget value
 * is the base claim's number (G-U69-10) and the
 * shell displays budget_ms from the snapshot, never
 * a hardcoded 8. Returns -1 for a non-positive
 * input.
 */
int lp_streaming_pump_requests_per_frame(int budget_ms,
                                         int ms_per_request);

/*
 * lp_streaming_burst_frames — the pure T5 drain
 * count: ceil(total_requests / per_frame). Returns
 * -1 for a non-positive input.
 */
int lp_streaming_burst_frames(int total_requests,
                              int per_frame);

/*
 * lp_streaming_scene_slots_kept — the pure D-U69-2
 * cap arithmetic (T6): gate_slots - on_demand_cap.
 * With the texture gate at Semaphore(2) and the
 * on-demand cap at 1, the scene queue always keeps
 * >= 1 slot. Returns -1 for a negative input or
 * when the cap exceeds the gate (the cap can never
 * take the scene's last slot — the RULE is not
 * revisable even if the cap value is, G-U69-11).
 */
int lp_streaming_scene_slots_kept(int gate_slots,
                                  int on_demand_cap);

/*
 * lp_streaming_pill_total — the pure M3 pill count
 * (§7, T20): textures + meshes + materials +
 * sculpts pending. Returns -1 for a negative
 * input. The pill reads "STREAMING n pending"
 * where n is this total; it shows only when n > 0
 * and the session is connected, and hides at 0.
 */
int lp_streaming_pill_total(int textures_pending,
                            int meshes_pending,
                            int materials_pending,
                            int sculpts_pending);

/*
 * lp_streaming_json — the streaming snapshot getter
 * (spec §8.1, canonical getter signature per
 * consolidation audit C6, adapted to this header's
 * session-global convention — no session handle,
 * like lp_lod_json). Fills `out` (NUL-terminated
 * JSON); returns 0 on success, non-zero when the
 * buffer is too small or until the export lands.
 * Payload (flat snake_case keys, C7):
 *   { "textures_pending": int, "meshes_pending": int,
 *     "materials_pending": int, "sculpts_pending": int,
 *     "bytes_downloaded_session": int,
 *     "top_waiting": { "id": "short-uuid",
 *       "kind": "texture|mesh|material|sculpt",
 *       "virtual_size": int,
 *       "requested_discard": int|null,
 *       "decoded_discard": int|null } | null,
 *     "budget_ms": int|null,
 *     "budget_overruns_session": int,
 *     "on_demand_in_flight": int, "on_demand_cap": int,
 *     "no_asset_fetch": bool }
 * `budget_ms` is null until the pump lands; the
 * discard fields are null until refinement lands;
 * `top_waiting` is null when the queue is empty.
 * Counts are queue lengths, never estimates.
 * The card's honesty rules (§3.2) ride this
 * snapshot: "—" before the first real arrival,
 * never a zero that means "measured zero"; a
 * snapshot older than 10 s is stale (every row
 * "—" with the card-level stale line); when
 * no_asset_fetch is on the pending rows show "—"
 * (not 0 — the queue is suppressed, not empty).
 */
int lp_streaming_json(char* out, size_t out_len);

/*
 * lp_streaming_capabilities_json — the honesty
 * mechanism (spec §8.1, flat snake_case booleans,
 * C7). Fills `out` (NUL-terminated JSON); returns
 * 0 on success, non-zero when the buffer is too
 * small or until the export lands. Payload:
 *   { "priority_queue": false,
 *     "live_reprioritization": false,
 *     "on_demand": false, "discard_refinement": false,
 *     "frame_budget_pump": false,
 *     "persistent_cache": false,
 *     "bandwidth_adaptation": false,
 *     "mesh_lod_fetch": false }
 * Every key false until its base half lands;
 * `mesh_lod_fetch` flips with the Session 169 base
 * claim (the LOD half), not with this spec. The
 * milestone-true rule (Session 172 pattern): a key
 * is true only when the capability is live in the
 * running build, never when it is specced.
 */
int lp_streaming_capabilities_json(char* out, size_t out_len);

/*
 * lp_streaming_fetch_now — the on-demand fetch
 * action (spec §8.3, §4). One-shot and idempotent:
 * calling it twice for the same texture id while it
 * is already on-demand in flight returns success
 * with no second request (the base's request-once
 * shape). Textures only in M3 (D-U69-7); a
 * mesh/material id returns the spec's LP_UNSUPPORTED
 * until the follow-up lands (O-U69-3) — see the
 * LP_UNSUPPORTED note above: this header returns
 * LP_NOT_LINKED until the export lands, and the
 * claim reconciles the code names. Respects the
 * U-60 gate: with noAssetFetch on, the spec's
 * return is LP_UNSUPPORTED. The caller does NOT
 * retry on a full cap (the spec's LP_BUSY) — the
 * request stays a scene-queue request. Contract-
 * only in M2: no drag handle, no "fetch now"
 * button, no tooltip promises on-demand in M2.
 * Returns LP_INVALID_ARGUMENT for a NULL or empty
 * id (a malformed id in the spec's terms).
 */
LpStatus lp_streaming_fetch_now(const char* id);

/*
 * lp_streaming_tick — the per-frame pump call
 * (spec §8.3, §5.1), shell-side, once per rendered
 * frame, no `now` argument — the core owns the
 * clock (the U-68 lp_motion_tick() shape). M3 only;
 * calling it in M2 returns the spec's
 * LP_UNSUPPORTED — here LP_NOT_LINKED until the
 * export lands (see the LP_UNSUPPORTED note
 * above). No `maxTimeMs` argument from the shell —
 * the budget lives in the base claim, and the shell
 * reads `budget_ms` back from the snapshot. The
 * renderer calls this once per frame beside
 * lp_motion_tick(); it is not a second loop, not a
 * timer, not a background thread the shell starts.
 */
LpStatus lp_streaming_tick(void);

/* ---- Spot projector pass (E-3 remainder, design §6) ------------- */
/* Contract for the spot projector pass: the viewer's
 * `setupSpotLight` + `gDeferredSpotLightProgram` frustum in
 * trunk form. Landed in Kaleaon/Linkpoint-Android remote
 * main 5831c426 (local d4b2c77, tree 99e6ffba; Android
 * sessions 244/245 COMPLETE ~06:45 CST Dec 1, 2026).
 * Source of truth (read-only, do not modify the Android
 * trunk):
 *   core/scene/SpotProjector.kt — SpotProjector,
 *     projectorOrigin / projectorRange / projectToTc /
 *     insideCone / focusLodFor / diffuseEdgeFade /
 *     ambientRadialFalloff / projectorLod /
 *     resolveSpotProjector / selectBoundProjector
 *   core/scene/FilamentLights.kt — FilamentLightSpec
 *     gains colorA + lightFalloff (s244)
 *   app/.../world/WorldRenderer.kt — syncLights prefetches
 *     each textured spot's projection texture via
 *     gpuTextures.get (residency only)
 *   core/test/.../SpotProjectorTest.kt — 19/19 vectors,
 *     reproduced in tools/spot_projector_harness.cpp
 *   Landing record (capture note):
 *     ~/workspace/goals/linkpoint-viewer-new-version-continual-development/
 *       hidden_files/spot-projector-s244.md
 *   Design §6 (NEW-VERSION-DESIGN.md): the projector
 *     passage, with the s238/s241 pipeline.cpp /
 *     llvovolume.cpp line pins STRUCK pending a re-pinning
 *     pass — do NOT cite them; the shader pins
 *     (spotLightF, pointLightF, deferredUtil) and the
 *     llprimitive.cpp pins are raw-verified s244.
 *
 * THE MAPPING (verbatim from SpotProjector.kt): the viewer
 * builds a 4x4 projector matrix (`proj_mat`) from the prim's
 * rotation, scale and image-block FOV; the trunk keeps the
 * same frustum as an origin + orthonormal basis +
 * tan(fov/2) + aspect, which is what the material-side
 * `postLighting` term needs per fragment. `projectToTc`
 * mirrors `clipProjectedLightVars`
 * (deferredUtil.glsl:254-285) in world space; the focus
 * ramp, edge fade and radial falloff mirror
 * `getProjectedLightDiffuseColor` (:454-467),
 * `getTexture2DLodDiffuse` (:384-413) and
 * `getTexture2DLodAmbient` (:355-380).
 *   - `l_dist` for the focus ramp is
 *     dot(pos - center, axis) — the signed distance along
 *     the beam from the LIGHT CENTER, not the projector
 *     origin (`clipProjectedLightVars`:
 *     `l_dist = -dot(center - pos, proj_n)`).
 *   - The half-vector light direction uses the ORIGIN
 *     (spotLightF.glsl:245: `lv = proj_origin - pos`).
 *   - Distance attenuation uses the center-based distance,
 *     as in `clipProjectedLightVars`.
 *   - Origin: `at_axis` = (0,0,-scaleZ/2) rotated by the
 *     prim rotation; `np` = position + `at_axis`;
 *     `dist` = (scaleY/2)/tan(fov/2);
 *     origin = `np` - `at_axis`.normalized() x `dist`.
 *   - Range: far - near where near = dist and
 *     far = radius x 1.5 + dist - scaleZ, so `dist`
 *     cancels and the range is radius x 1.5 - scaleZ,
 *     clamped to >= 1e-3 (far <= near is degenerate in
 *     the viewer).
 *   - `projectToTc` clips when the center-based distance
 *     is >= size or the point lies before the near plane
 *     (depth < near — the viewer's
 *     `projected_point.z < 0`). There is deliberately NO
 *     far clip: the viewer never tests `z > 1`; the size
 *     clip bounds the region instead. The cone test
 *     (u/v in (0,1), strict) is separate — see
 *     lp_projector_inside_cone.
 *   - Focus ramp: lod 0 while lightDistance <= focus,
 *     ramping linearly to projLod at focus + range.
 *   - Diffuse edge fade: `ret *= clamp(d/edge, 0, 1)`
 *     with `dist = 0.5 - |tc-0.5|`,
 *     `det = min(lod/(projLod x 0.5), 1)`,
 *     `d = min(dist.x, dist.y)`, `edge = 0.25 x det`.
 *     lod 0 is the sharpest — no fade — so an edge of 0
 *     returns 1.0 (the viewer's d/0 limit for d > 0);
 *     projLod <= 0 likewise.
 *   - Ambient radial falloff:
 *     `ret *= min(clamp((0.25-d)/0.25, 0, 1), 1)` where
 *     `d = dot(tc-0.5, tc-0.5)`.
 *   - `PROJECTOR_LOD` = log2(texture width); 0 for
 *     widths <= 1 (no texture yet).
 *   - Resolve returns NULL when the light is not a spot,
 *     carries no projection texture, or the texture has
 *     not been fetched yet (textureWidth == null — projLod
 *     needs the fetched width, and the material pass can
 *     only bind a resident texture anyway).
 *   - Prefetch: syncLights calls gpuTextures.get for each
 *     textured spot's projection texture (residency only;
 *     null while downloading / decoding / failed, retries
 *     next sync — the same no-back-off policy as the other
 *     binds; a resident texture marks it used-this-frame,
 *     i.e. eviction protection).
 *
 * GUARDS (deliberate trunk deviations from the viewer):
 *   - fov/2 coerced into the Filament cone range
 *     (LP_SPOT_CONE_MIN_RAD..LP_PROJECTOR_HALF_FOV_MAX_RAD),
 *     the same clamp as lp_spot_cone_angles.
 *   - Half-angle capped just below pi/2
 *     (LP_PROJECTOR_HALF_FOV_MAX_RAD = LP_SPOT_CONE_MAX_RAD
 *     - 1e-3) so the float tan(pi/2) sign-flip cannot make
 *     `dist` negative.
 *   - Scale components coerced to >= 1e-6
 *     (LP_PROJECTOR_MIN_SCALE); a zero scale is degenerate
 *     in the viewer.
 *   - Range clamped to >= 1e-3 (LP_PROJECTOR_MIN_RANGE).
 *   - diffuseEdgeFade with projLod <= 0 / edge <= 0
 *     returns 1.0 (lod 0 = sharpest, no fade — the
 *     viewer's d/0 limit).
 *   - The trunk's Vec3.normalized() returns (0,0,1) for a
 *     near-zero vector (length <= 1e-12); the stub follows
 *     it, so a degenerate rotation never yields NaN.
 *
 * Deliberately NOT declared:
 *   - No selectBoundProjector symbol (the FIRST candidate
 *     in selection order whose texture is resident) and NO
 *     Filament spot-entity suppression symbol: both belong
 *     to the material-side postLighting term (Android
 *     session 246, IN FLIGHT) — keeping the entity AND
 *     adding the term would double-count; suppressing
 *     without the term would make textured spots dark.
 *     This cycle is the resolver + the texture-coordinate
 *     math + the prefetch/residency surface ONLY.
 *   - No postLighting / material symbol of any kind.
 *   - No texture-upload / fetch symbol: the fetcher is the
 *     eviction cycle's GpuTextures surface; prefetch here
 *     is a residency probe only.
 *   - No V-flip symbol: texture V orientation is
 *     unconfirmed on screen (same caveat as the moon
 *     texture, s214) — `v` increases with +up in the
 *     rotated prim frame, matching the viewer's GL
 *     convention, but the fetch path has not been proven
 *     against a real projected texture yet.
 *   - No symbol the base cannot supply yet: the base still
 *     decodes no 0x20/0x40 payloads (only hasLight) and
 *     exports no C ABI at all — see STATUS.
 *
 * OPEN FLAGS (carried from the Android landing):
 *   - G-SPOT-PROJ-1: projLod needs the fetched texture
 *     width remembered — GpuTextures must remember the
 *     width alongside the uploaded texture (the fetcher
 *     releases decoded pixels after upload).
 *     lp_projector_texture_width is the shell's read-back
 *     of that remembered width; until the base remembers
 *     it, the width is unknown and resolve returns NULL.
 *   - G-SPOT-PROJ-2: texture V orientation unconfirmed
 *     on screen.
 *   - G-SPOT-PROJ-3: on-screen look unverified (no
 *     device); live OpenSim proof unattempted.
 *
 * STATUS (Dec 1, 2026): same as every other surface — the
 * base does NOT yet export these symbols. These
 * declarations are the TARGET CONTRACT the base-side
 * export must satisfy. The projector pass lives in the
 * Android trunk core, not in base commonMain, so no
 * base-side export exists for it yet either.
 */

/* Half-angle cap just below pi/2 (SPOT_CONE_MAX_RAD - 1e-3):
 * the float tan(pi/2) sign-flip cannot make `dist`
 * negative. */
#define LP_PROJECTOR_HALF_FOV_MAX_RAD (LP_SPOT_CONE_MAX_RAD - 0.001f)
/* Scale components coerced to >= this (a zero scale is
 * degenerate in the viewer). */
#define LP_PROJECTOR_MIN_SCALE 1e-6f
/* Projector range clamped to >= this (far <= near is
 * degenerate in the viewer). */
#define LP_PROJECTOR_MIN_RANGE 1e-3f
/* The deferred shader's falloff uniform: stored falloff x
 * 0.5 (LightParams.kt DEFERRED_LIGHT_FALLOFF; the trunk's
 * FilamentLightSpec.lightFalloff). */
#define LP_DEFERRED_LIGHT_FALLOFF 0.5f

/* LpSpotProjector — mirrors SpotProjector exactly: a
 * resolved spot-light projector (basis form, NOT the
 * viewer's 4x4 proj_mat). origin is the projector apex
 * (the viewer's setupSpotLight origin); axis is the unit
 * beam direction (the rotated prim -Z, = the spec's
 * direction); right is the unit rotated prim +X; up is
 * the unit rotated prim +Y. tan_half_fov is tan(fov/2)
 * after the Filament cone-range clamp. aspect is
 * scale.x / scale.y of the prim. near is the distance
 * origin -> projector plane (= `dist` in setupSpotLight);
 * far is radius x 1.5 + dist - scaleZ; range is
 * far - near, clamped >= 1e-3. focus / ambiance are the
 * image-block values. proj_lod is log2(texture width);
 * 0 when the width is <= 1. color_r/g/b is the linear
 * colour x alpha (the viewer's getLightLinearColor).
 * falloff is the distance-attenuation falloff for
 * calcLegacyDistanceAttenuation (stored x 0.5 — the
 * spec's light_falloff). size is the influence size =
 * radius x 1.5. center is the light position (the prim
 * position = the viewer's light center). texture is the
 * projection-texture UUID string. */
typedef struct LpSpotProjector {
    int64_t local_id;
    char texture[64];          /* UUID string */
    float origin[3];           /* projector apex */
    float axis[3];             /* unit beam direction */
    float right[3];            /* unit rotated prim +X */
    float up[3];               /* unit rotated prim +Y */
    float tan_half_fov;        /* tan(fov/2), cone-clamped */
    float aspect;              /* scale.x / scale.y */
    float near;                /* origin -> projector plane */
    float far;                 /* radius x 1.5 + dist - scaleZ */
    float range;               /* far - near, clamped >= 1e-3 */
    float focus;
    float ambiance;
    float proj_lod;            /* log2(texture width) */
    float color_r;             /* linear colour x alpha */
    float color_g;
    float color_b;
    float falloff;             /* stored x 0.5 */
    float size;                /* radius x 1.5 */
    float center[3];           /* light position */
} LpSpotProjector;

/* LpProjectedTc — mirrors ProjectedTc: projected texture
 * coordinates; clipped when the viewer would discard the
 * fragment (center-based distance >= size, or the point
 * lies before the near plane). u/v are 0.5/0.5 when
 * clipped (the trunk's sentinel). */
typedef struct LpProjectedTc {
    float u;
    float v;
    int32_t clipped;           /* 1 = clipped */
} LpProjectedTc;

/*
 * lp_projector_origin — the PURE projector apex
 * (projectorOrigin): `at` = rotation x (0,0,-scaleZ/2);
 * `np` = position + `at`; `dist` = (scaleY/2)/tan(fov/2
 * clamped); origin = `np` - `at`.normalized() x `dist`.
 * rotation_xyzw is a quaternion [x, y, z, w] (the render
 * rotation). Scale components are coerced to
 * LP_PROJECTOR_MIN_SCALE; fov/2 is coerced into the
 * Filament cone range. Pure: no base state is needed, so
 * the stub computes it. Returns 0 on success and fills
 * *origin_out; non-zero when any pointer is NULL.
 * Goldens (SpotProjectorTest): identity
 * (pos 0, scale 2/4/6, fov pi/2) -> (0,0,-1); narrow
 * (scale 2/2/2, fov pi/3) -> z 0.7320508; rotated 90 deg
 * about Y -> (-1,0,0).
 */
int lp_projector_origin(const float position[3],
                        const float rotation_xyzw[4],
                        const float scale[3],
                        float fov,
                        float origin_out[3]);

/*
 * lp_projector_range — the PURE projector range
 * (projectorRange): radius x 1.5 - scaleZ, clamped to
 * >= LP_PROJECTOR_MIN_RANGE. Pure: no base state is
 * needed, so the stub computes it. Goldens
 * (SpotProjectorTest): (10, 6) -> 9; (10, 20) -> 1e-3;
 * (0, 6) -> 1e-3.
 */
float lp_projector_range(float radius, float scale_z);

/*
 * lp_projector_to_tc — the PURE texture-coordinate
 * projection (projectToTc): mirrors clipProjectedLightVars
 * in world space. Clipped (returns 0, fills 0.5/0.5 with
 * clipped = 1) when the center-based distance is >= size
 * or the point lies before the near plane (z < near).
 * There is deliberately NO far clip: the viewer never
 * tests `z > 1`; the size clip bounds the region instead.
 * u = 0.5 + 0.5 x (x / (z x tanHalfFov x aspect));
 * v = 0.5 + 0.5 x (y / (z x tanHalfFov)). Pure: no base
 * state is needed, so the stub computes it. Returns 0 on
 * success and fills *out; non-zero when any pointer is
 * NULL. Goldens (SpotProjectorTest): on-axis (0,0,-5)
 * -> (0.5, 0.5) unclipped; off-axis (2,0,-5) -> u 0.75;
 * aspect 0.5 -> u 1.0 (on the edge, outside the cone);
 * the light center itself (0,0,0) -> clipped;
 * (0,0,-16) and exactly (0,0,-15) at size 15 -> clipped.
 */
int lp_projector_to_tc(const LpSpotProjector* projector,
                       const float world_pos[3],
                       LpProjectedTc* out);

/*
 * lp_projector_inside_cone — the PURE shader cone test
 * (insideCone; spotLightF.glsl:295-297): proj_tc.x/y in
 * (0,1), STRICT, plus not clipped. Returns 1 when inside,
 * 0 otherwise (including a NULL tc pointer). Goldens
 * (SpotProjectorTest): (0, 0.5) / (1, 0.5) / (0.5, 0) /
 * (0.5, 1) -> 0; (0.999, 0.001) -> 1; clipped (0.5, 0.5)
 * -> 0.
 */
int lp_projector_inside_cone(const LpProjectedTc* tc);

/*
 * lp_projector_focus_lod — the PURE focus ramp
 * (focusLodFor; deferredUtil.glsl:454-467): lod 0 while
 * lightDistance <= focus, ramping linearly to projLod at
 * focus + range. A non-positive range is degenerate (the
 * viewer divides by it); the limit is 1 when past focus,
 * 0 when not. Pure: no base state is needed, so the stub
 * computes it. Goldens (SpotProjectorTest): (2, 2, 9, 8)
 * -> 0; (11, 2, 9, 8) -> 8; (6.5, 2, 9, 8) -> 4;
 * (0, 2, 9, 8) -> 0; (99, 2, 9, 8) -> 8; degenerate
 * (5, 2, 0, 8) -> 8; (1, 2, 0, 8) -> 0.
 */
float lp_projector_focus_lod(float light_distance,
                            float focus,
                            float range,
                            float proj_lod);

/*
 * lp_projector_diffuse_edge_fade — the PURE diffuse edge
 * fade (diffuseEdgeFade; deferredUtil.glsl:384-413):
 * `ret *= clamp(d/edge, 0, 1)` with `dist = 0.5 - |tc-0.5|`,
 * `det = min(lod/(projLod x 0.5), 1)`, `d = min(dist.x,
 * dist.y)`, `edge = 0.25 x det`. lod 0 is the sharpest —
 * no fade — so an edge of 0 returns 1.0 (the viewer's d/0
 * limit for d > 0); projLod <= 0 likewise. Pure: no base
 * state is needed, so the stub computes it. Goldens
 * (SpotProjectorTest): (0.5, 0.5, 8, 8) -> 1; (0.5, 0.5,
 * 0, 8) -> 1; (0.05, 0.5, 8, 8) -> 0.2; (0, 0.5, 8, 8)
 * -> 0; (0.05, 0.5, 8, 0) -> 1; (0.05, 0.5, 4, 8) ->
 * 0.2; (0.05, 0.5, 2, 8) -> 0.4.
 */
float lp_projector_diffuse_edge_fade(float u, float v,
                                     float lod, float proj_lod);

/*
 * lp_projector_ambient_radial_falloff — the PURE ambient
 * radial falloff (ambientRadialFalloff;
 * deferredUtil.glsl:355-380): `ret *=
 * min(clamp((0.25-d)/0.25, 0, 1), 1)` where
 * `d = dot(tc-0.5, tc-0.5)`. Pure: no base state is
 * needed, so the stub computes it. Goldens
 * (SpotProjectorTest): (0.5, 0.5) -> 1; (0.5, 1) -> 0;
 * (0, 0) -> 0; (0.75, 0.5) -> 0.75.
 */
float lp_projector_ambient_radial_falloff(float u, float v);

/*
 * lp_projector_lod — the PURE PROJECTOR_LOD
 * (projectorLod): log2(texture width); 0 for widths <= 1
 * (no texture yet). Pure: no base state is needed, so the
 * stub computes it. Goldens (SpotProjectorTest): 256 -> 8;
 * 1024 -> 10; 1 -> 0; 0 -> 0.
 */
float lp_projector_lod(int32_t texture_width);

/*
 * lp_spot_projector_resolve — the PURE resolver
 * (resolveSpotProjector): resolve a FilamentLightSpec +
 * its LightImageParams into a projector. Returns 0 on
 * success and fills *out; returns 1 (out untouched) when
 * the light is not a spot, carries no projection texture
 * (spec->projection_texture is ""), or the texture has
 * not been fetched yet (texture_width <= 0 — projLod
 * needs the fetched width, and the material pass can only
 * bind a resident texture anyway); non-zero when any
 * pointer is NULL. The basis is the rotated prim frame:
 * right = rotation x (1,0,0), up = rotation x (0,1,0),
 * axis = rotation x (0,0,-1), each normalised; aspect =
 * scale.x / scale.y (coerced scales); tan_half_fov =
 * tan(fov/2 clamped); near = (scaleY/2)/tan_half_fov;
 * far = size + near - scaleZ; size = radius x 1.5;
 * color = spec color_rgb x color_a; falloff =
 * spec->light_falloff; center = spec position. Pure: no
 * base state is needed, so the stub computes it. Goldens
 * (SpotProjectorTest): identity spot (localId 7, pos 0,
 * color 1, intensity 0.5, falloff 0.75, radius 10, fov
 * pi/2, focus 2, ambiance 0.25, scale 2/4/6, width 256)
 * -> origin (0,0,-1), axis (0,0,-1), right (1,0,0), up
 * (0,1,0), tan 1, aspect 0.5, near 2, far 11, range 9,
 * projLod 8, color 0.5, falloff 0.375, size 15, center 0;
 * rotated 90 deg about Y -> origin (-1,0,0), axis
 * (-1,0,0), right (0,0,-1), up (0,1,0).
 */
int lp_spot_projector_resolve(const LpFilamentLightSpec* spec,
                              const LpLightImageParams* image,
                              const float rotation_xyzw[4],
                              const float scale[3],
                              int32_t texture_width,
                              LpSpotProjector* out);

/*
 * lp_projector_prefetch_texture — the syncLights prefetch
 * (WorldRenderer.kt syncLights): ask the texture store
 * for the projection texture so the material-side
 * postLighting term can bind it when resident. Residency
 * only: the call returns LP_OK when the texture is
 * resident (a store hit that marks it used-this-frame —
 * eviction protection), LP_NOT_LINKED while the base is
 * not linked (the stub's answer for every texture), and
 * LP_INVALID_ARGUMENT for a NULL or empty UUID string.
 * Against the real base the texture may be downloading /
 * decoding / failed — the shell treats any non-OK as
 * "not resident yet" and retries on the next sync (the
 * same no-back-off policy as the other binds); a
 * resident texture is remembered by the shell so the
 * bound-projector resolve costs no second fetch. There
 * is no separate "downloading" status: the material pass
 * only ever needs resident-or-not.
 */
LpStatus lp_projector_prefetch_texture(const char* texture_uuid);

/*
 * lp_projector_texture_width — the remembered fetched
 * width (G-SPOT-PROJ-1): read back the width GpuTextures
 * remembered alongside the uploaded texture, which the
 * fetcher releases after upload. The shell needs it for
 * projLod (log2(width)) before calling
 * lp_spot_projector_resolve. Returns LP_OK and fills
 * *width_out (pixels; > 1 for a real texture) when the
 * texture is resident with a remembered width;
 * LP_NOT_LINKED when the base is not linked (the stub's
 * answer — width_out left untouched) or the texture is
 * not resident; LP_INVALID_ARGUMENT for a NULL UUID, an
 * empty UUID, or a NULL width_out. Until the base
 * remembers the width, the width is unknown and resolve
 * returns NULL — that is the recorded open flag, not a
 * bug in this contract.
 */
LpStatus lp_projector_texture_width(const char* texture_uuid,
                                    int32_t* width_out);

/* ---- Material pass: postLighting term + spot-entity suppression
 * (E-3 remainder, design §6) ---------------------------------- */
/* Contract for the material-side postLighting term: the viewer's
 * deferred spot pass (spotLightF.glsl + deferredUtil.glsl at
 * cf58687) in forward form. Landed in Kaleaon/Linkpoint-Android
 * remote main 1840ac32 (local 6175a1d, tree 6fe3c806; Android
 * session 246 COMPLETE ~07:12 CST Dec 1, 2026). Source of truth
 * (read-only, do not modify the Android trunk):
 *   materials/prim_lit.mat + materials/prim_lit_mask.mat — the
 *     postLighting term (identical in both; the mask discard
 *     only touches the base-colour alpha)
 *   app/.../world/Materials.kt — reproject (bind / unbind)
 *   app/.../world/WorldRenderer.kt — syncLights: bound-projector
 *     selection + entity suppression + shadow-slot exclusion
 *   app/.../world/GpuTextures.kt — GpuTexture remembers the
 *     fetched width (PROJECTOR_LOD — closes the s244 open flag
 *     G-SPOT-PROJ-1)
 *   core/scene/SpotProjector.kt — selectBoundProjector
 *   app/test/.../SpotProjectorMaterialTest.kt — 9/9 vectors
 *   core/test/.../ProjectorSelectTest.kt — 6/6 vectors
 *   Design §6 (NEW-VERSION-DESIGN.md): the material passage;
 *     the s238/s241 pipeline.cpp / llvovolume.cpp line pins are
 *     STRUCK pending a re-pinning pass — do NOT cite them; the
 *     shader pins (spotLightF, pointLightF, deferredUtil) and
 *     the llprimitive.cpp pins are raw-verified s244/s246.
 *
 * THE MAPPING (verbatim from prim_lit.mat): the viewer runs one
 * deferred pass per spot; the trunk is forward, so the single
 * bound projector's contribution is added as Filament's
 * postLightingColor — after the lit BRDF, before tone mapping —
 * the forward analogue of the viewer's additive light-buffer
 * pass. The term is diffuse + ambiance only. The diffuse lobe
 * is the Lambertian forward analogue (albedo/pi x NdotL); the
 * light direction for that NdotL is the projector ORIGIN
 * (spotLightF:245), while the distance attenuation and the
 * focus ramp use the light CENTER (clipProjectedLightVars:
 * l_dist = -dot(center - pos, proj_n)). There is deliberately
 * no far clip — the viewer never tests z > 1. The shadow
 * factor multiplies the diffuse only (spotLightF:319); the
 * ambiance is unshadowed (:330).
 *   - Clip (clipProjectedLightVars, deferredUtil:254-285):
 *     discard when the center-based distance is >= size or
 *     the point lies before the near plane.
 *   - Cone test (spotLightF:295-297): proj_tc.x/y in (0,1),
 *     strict.
 *   - Focus ramp (getProjectedLightDiffuseColor,
 *     deferredUtil:454-467): lod 0 while l_dist <= focus,
 *     ramping to projLod at focus + range.
 *   - Diffuse sample (getTexture2DLodDiffuse, :384-413):
 *     fetched at the ramped lod, decoded sRGB->linear
 *     in-shader; edge fade det = min(lod/(projLod x 0.5), 1),
 *     edge = 0.25 x det, fade = clamp(d/edge, 0, 1); lod 0 is
 *     the sharpest — no fade — so an edge of 0 returns 1.0
 *     (the viewer's d/0 limit); projLod <= 0 likewise.
 *   - Distance attenuation (calcLegacyDistanceAttenuation,
 *     deferredUtil:173-189): (1 - clamp((d+falloff)/
 *     (1+falloff)))^2 x 2.0, with d normalized by size.
 *   - Ambiance (getProjectedLightAmbiance, :423-442):
 *     sampled at FULL projLod, NO focus ramp; radial falloff
 *     (getTexture2DLodAmbient, :355-380); amb_da = ambiance x
 *     (1 + nl^2 x 0.5 + 0.5), attenuated, capped at 1 - lit.
 *     Noise is 1.0 (no dither texture in the trunk).
 *   - Selection (selectBoundProjector): the FIRST candidate
 *     in selection (closest-first) order whose projection
 *     texture is resident — textureWidth returns its fetched
 *     width, or null while downloading / decoding / failed.
 *     A forward material carries one projector, so only the
 *     nearest textured spot gets the texture-modulated term;
 *     the others keep their Filament spot entities (plain
 *     cone — a documented deviation, better than dark).
 *   - Suppression (syncLights): the bound projector's
 *     Filament entity is skipped — the light IS the material
 *     term — and it is left out of the stale sweep, so any
 *     entity it had is destroyed; it is also excluded from
 *     the spot shadow slots, so no shadow map exists for it
 *     (hence shadow is always 1.0 in this chunk).
 *
 * Decisions this chunk:
 *   D-MAT-L1 header placement: this section sits AFTER the
 *     spot-projector section (physical order follows the
 *     dependency: projector -> material term). The U-65
 *     "before U-68" note is claim standing order, not this
 *     file's physical order (D-U65-L7 precedent).
 *   D-MAT-L2 every function in this section is PURE — the
 *     stub computes them for real, no session, no network.
 *     There is NO session getter/action: the bound-projector
 *     state is shell-side material-instance state (the Qt
 *     shell owns the Filament instances); the base holds no
 *     material instance to get or set. The prefetch +
 *     texture-width session pair from cycle 29 is the only
 *     session surface this pass needs.
 *   D-MAT-L3 LpMaterialProjector mirrors the 19 material
 *     uniforms (use flag, origin, axis, right, up,
 *     tan_half_fov, aspect, near, range, focus, ambiance,
 *     proj_lod, colour, falloff, size, center, shadow) +
 *     the texture UUID — the C carrier for
 *     Materials.reproject's two paths (bind / unbind).
 *   D-MAT-L4 selection takes parallel arrays (candidates +
 *     widths, -1 = not resident) instead of a texture-width
 *     callback — C has no closures; the shell builds the
 *     widths array from lp_projector_texture_width calls.
 *     The function returns the INDEX of the bound candidate;
 *     the shell then resolves it with
 *     lp_spot_projector_resolve (one resolver, no duplicate).
 *   D-MAT-L5 the composed term takes the two texels as
 *     inputs — the C side cannot sample textures. The
 *     caller samples the diffuse texel at the ramped lod
 *     and the ambiance texel at full projLod (its own
 *     texture sampling); the function decodes both
 *     sRGB->linear itself, matching the shader, and derives
 *     the ramped lod from l_dist internally.
 *   D-MAT-L6 the sRGB EOTF is exposed per channel
 *     (lp_material_srgb_to_linear) — the texture-upload
 *     path stays linear-upload + in-shader decode (no
 *     SRGB8_ALPHA8 upload); there is no upload-format
 *     symbol in this contract.
 *   D-MAT-L7 no specular-lobe symbol (open gap G-MAT-L1:
 *     the viewer's pbrPunctual specular lobe has no
 *     forward analogue here yet); no V-flip symbol
 *     (G-SPOT-PROJ-2 still open); no far-clip symbol
 *     (deliberate: the viewer never tests z > 1); no
 *     per-spot shadow symbol (the bound projector is
 *     excluded from the shadow slots; shadow is always
 *     1.0 in this chunk).
 * FREEZE DELTA (recorded, NOT decided here — the freeze
 * is the C-ABI claim's job): +0 names — every function in
 * this section is pure (D-MAT-L2), and pure helpers carry
 * no freeze count per this header's convention
 * (lp_mesh_lod_select_detail, lp_light_fade_visibility,
 * lp_texture_eviction_gpu_bytes, lp_projector_* likewise
 * carry none). Freeze STANDS at 164 standalone / 174
 * standing order (latest recorded totals: language section
 * 160 -> 164, U-65 166 -> 174). Note the cycle-29 projector
 * session pair (+2) was never folded into a recorded
 * total — the B8 claim owns the running total (F-C28-1
 * precedent).
 * Gaps carried: G-MAT-L1 specular lobe (no forward
 * analogue yet); G-MAT-L2 texture V orientation
 * unconfirmed on screen (G-SPOT-PROJ-2); G-MAT-L3
 * on-screen look unverified (no device); G-MAT-L4 single
 * projector only (other textured spots keep plain-cone
 * entities). Open: O-MAT-1 shadow factor 1.0 until the
 * bound projector gets a shadow slot; O-MAT-2 the
 * per-spot shadow exclusion lives in the shell's sync —
 * the suppression rule below is the contract.
 */

/* Material-projector constants (verbatim shader values). */
#define LP_MATERIAL_PROJECTOR_INTENSITY 3.25f
#define LP_MATERIAL_PROJECTOR_SHADOW 1.0f
#define LP_MATERIAL_PROJECTOR_PI 3.14159265f
#define LP_MATERIAL_PROJECTOR_QUARTER 0.25f
#define LP_MATERIAL_SRGB_THRESHOLD 0.04045f

/* LpMaterialProjector — mirrors the 19 material uniforms of
 * prim_lit.mat / prim_lit_mask.mat (uUseProjector + the uProj*
 * block) plus the bound texture UUID: the C carrier for
 * Materials.reproject. use 1 = bound (the term applies);
 * use 0 = unbound (the term adds nothing — a new material
 * instance starts unbound until the next frame's reproject
 * call). shadow is always LP_MATERIAL_PROJECTOR_SHADOW in
 * this chunk: the bound projector is excluded from the spot
 * shadow slots, so no shadow map exists for it yet. */
typedef struct LpMaterialProjector {
    int32_t use;               /* 1 = bound, 0 = unbound */
    float origin[3];           /* projector apex */
    float axis[3];             /* unit beam direction */
    float right[3];            /* unit rotated prim +X */
    float up[3];               /* unit rotated prim +Y */
    float tan_half_fov;        /* tan(fov/2), cone-clamped */
    float aspect;              /* scale.x / scale.y */
    float near;                /* origin -> projector plane */
    float range;               /* far - near, clamped >= 1e-3 */
    float focus;
    float ambiance;
    float proj_lod;            /* log2(texture width) */
    float color_r;             /* linear colour x alpha */
    float color_g;
    float color_b;
    float falloff;             /* stored x 0.5 */
    float size;                /* radius x 1.5 */
    float center[3];           /* light position */
    float shadow;              /* always 1.0 this chunk */
    char texture[64];          /* projection-texture UUID string */
} LpMaterialProjector;

/* LpProjectorCandidate — mirrors ProjectorCandidate: one
 * textured spot as a projector candidate, in selection
 * (closest-first) order. The selection only reads
 * spec.is_spot and spec.projection_texture; image /
 * rotation / scale ride along so the shell can resolve the
 * selected candidate with lp_spot_projector_resolve. */
typedef struct LpProjectorCandidate {
    LpFilamentLightSpec spec;
    LpLightImageParams image;
    float rotation_xyzw[4];
    float scale[3];
} LpProjectorCandidate;

/*
 * lp_material_srgb_to_linear — the sRGB->linear EOTF
 * (srgbF.glsl:26-42, the standard sRGB curve: /12.92 below
 * LP_MATERIAL_SRGB_THRESHOLD, pow((c+0.055)/1.055, 2.4)
 * above), per channel. Applied to the base-colour, emissive
 * and projection samples only — the viewer decodes those in
 * shader (pbropaqueF.glsl:72-73, :103-104) and uploads every
 * PBR texture linear. Pure: no base state is needed, so the
 * stub computes it.
 */
float lp_material_srgb_to_linear(float c);

/*
 * lp_material_distance_attenuation — the PURE legacy
 * distance attenuation (calcLegacyDistanceAttenuation,
 * deferredUtil:173-189): (1 - clamp((d/size+falloff)/
 * (1+falloff)))^2 x 2.0, with d the center-based distance
 * normalized by size. Returns 0 when size <= 0 (a
 * degenerate projector attenuates nothing). Pure: no base
 * state is needed, so the stub computes it.
 */
float lp_material_distance_attenuation(float center_distance,
                                      float size, float falloff);

/*
 * lp_material_dlit — the PURE dlit composition
 * (getTexture2DLodDiffuse, deferredUtil:384-413):
 * dlit = colour x texel.rgb x texel.a x edge_fade. The
 * texel rgb must already be decoded sRGB->linear (the
 * caller decodes, or the composed term does it). Pure: no
 * base state is needed, so the stub computes it.
 */
void lp_material_dlit(const float color[3],
                      const float texel_rgb[3], float texel_a,
                      float edge_fade, float out[3]);

/*
 * lp_material_projector_diffuse — the PURE diffuse lobe
 * (spotLightF:319): intensity = dist_atten x dlit x 3.25 x
 * shadow; the forward BRDF is albedo/pi x NdotL, so the
 * lobe is dlit x LP_MATERIAL_PROJECTOR_INTENSITY x
 * dist_atten x shadow x (albedo/pi) x nl. Pure: no base
 * state is needed, so the stub computes it.
 */
void lp_material_projector_diffuse(const float dlit[3],
                                   float dist_atten, float shadow,
                                   const float albedo[3], float nl,
                                   float out[3]);

/*
 * lp_material_amb_rgb — the PURE ambiance texel
 * (getTexture2DLodAmbient, deferredUtil:355-380):
 * amb_rgb = texel.rgb x texel.a x radial(u, v). The texel
 * rgb must already be decoded sRGB->linear. Pure: no base
 * state is needed, so the stub computes it.
 */
void lp_material_amb_rgb(const float tex_rgb[3], float tex_a,
                         float u, float v, float out[3]);

/*
 * lp_material_amb_da — the PURE ambiance density
 * (getProjectedLightAmbiance, deferredUtil:423-442):
 * amb_da = ambiance x (1 + nl^2 x 0.5 + 0.5), attenuated
 * by dist_atten, capped at 1 - lit (nl is the trunk's lit
 * proxy — ambiance adds nothing where the diffuse term
 * already lights the fragment). nl must be in [0,1].
 * Pure: no base state is needed, so the stub computes it.
 */
float lp_material_amb_da(float ambiance, float nl,
                         float dist_atten);

/*
 * lp_material_projector_ambiance — the PURE ambiance lobe
 * (spotLightF:330): amb_rgb x 3.25, UNSHADOWED — the shadow
 * uniform must not appear here. amb = amb_da x colour x
 * amb_rgb x LP_MATERIAL_PROJECTOR_INTENSITY x (albedo/pi).
 * Pure: no base state is needed, so the stub computes it.
 */
void lp_material_projector_ambiance(float amb_da,
                                    const float color[3],
                                    const float amb_rgb[3],
                                    const float albedo[3],
                                    float out[3]);

/*
 * lp_material_projector_term — the PURE composed
 * postLighting term (prim_lit.mat, the whole uUseProjector
 * block): diffuse + ambiance for one fragment, or 0 when
 * the term does not apply. Steps, in shader order: clip
 * (center-based distance < size and z >= near — no far
 * clip) via lp_projector_to_tc; cone test via
 * lp_projector_inside_cone; focus ramp via
 * lp_projector_focus_lod (l_dist is center-based);
 * diffuse texel decoded sRGB->linear in here; edge fade
 * via lp_projector_diffuse_edge_fade; distance
 * attenuation; half-vector light direction from the
 * ORIGIN (spotLightF:245); diffuse via
 * lp_material_projector_diffuse; ambiance texel decoded
 * and sampled at FULL projLod (no focus ramp) via
 * lp_material_amb_rgb + lp_material_amb_da +
 * lp_material_projector_ambiance. The texels are the raw
 * (sRGB-encoded) samples — the function decodes them,
 * matching the shader; the caller samples the diffuse
 * texel at the ramped lod and the ambiance texel at full
 * projLod (its own texture sampling). Returns 1 and fills
 * out_rgb (diffuse + ambiance) when the term applies;
 * returns 0 and zeroes out_rgb when the fragment is
 * clipped, out of the cone, or any pointer is NULL.
 * Pure: no base state is needed, so the stub computes it.
 */
int lp_material_projector_term(const LpSpotProjector* projector,
                               float shadow,
                               const float world_pos[3],
                               const float normal[3],
                               const float albedo[3],
                               const float diffuse_texel[4],
                               const float amb_texel[4],
                               float out_rgb[3]);

/*
 * lp_material_projector_select — the PURE bound-projector
 * selection (selectBoundProjector): the FIRST candidate in
 * selection (closest-first) order whose projection texture
 * is resident. candidates is the shell's array in selection
 * order; widths is the parallel array of fetched widths
 * (-1 = not resident — the shell builds it from
 * lp_projector_texture_width calls; a width <= 0 means the
 * texture is downloading / decoding / failed). Returns 0
 * and fills *index_out with the bound candidate's index
 * when one is resident; returns 1 and sets *index_out to
 * -1 when no textured spot is resident yet (the shell
 * unbinds — reproject with NULL — and retries next sync)
 * or when any pointer is NULL or count < 0. The shell
 * then resolves the selected candidate with
 * lp_spot_projector_resolve. Pure: no base state is
 * needed, so the stub computes it.
 */
int lp_material_projector_select(const LpProjectorCandidate* candidates,
                                 int32_t count,
                                 const int32_t* widths,
                                 int32_t* index_out);

/*
 * lp_material_projector_suppressed — the PURE suppression
 * rule (syncLights): 1 when the light with local_id is the
 * bound projector and its Filament entity must be skipped
 * (the light IS the material term — keeping the entity
 * would double-count it); 0 otherwise. bound_local_id < 0
 * means no projector is bound — nothing is suppressed.
 * The suppressed light is also left out of the stale
 * sweep (any entity it had is destroyed) and excluded
 * from the spot shadow slots. Pure: no base state is
 * needed, so the stub computes it.
 */
int lp_material_projector_suppressed(int64_t local_id,
                                    int64_t bound_local_id);

/*
 * lp_material_projector_from_resolved — the PURE reproject
 * bind (Materials.reproject, projector non-NULL): build
 * the LpMaterialProjector uniform block from a resolved
 * LpSpotProjector — use 1, shadow
 * LP_MATERIAL_PROJECTOR_SHADOW, texture copied from the
 * resolved projector. Returns 0 on success; 1 when any
 * pointer is NULL (out untouched). Pure: no base state is
 * needed, so the stub computes it.
 */
int lp_material_projector_from_resolved(const LpSpotProjector* projector,
                                        LpMaterialProjector* out);

/*
 * lp_material_projector_clear — the PURE reproject unbind
 * (Materials.reproject, projector NULL): clear the use
 * flag — the term adds nothing — leaving the other
 * uniforms untouched (stale uniforms are never read while
 * use is 0). Returns 0 on success; 1 when out is NULL.
 * Pure: no base state is needed, so the stub computes it.
 */
int lp_material_projector_clear(LpMaterialProjector* out);

/* ---- Water fog (E-4): camera-under-water + water-fog pass on objects ----
 * (design section 6, underwater bullet; mirror cycle 32).
 * Pinned from the Android trunk at d137723 (sessions 247/248;
 * Linkpoint-Android remote main 06997212):
 *   core/.../env/WaterFog.kt — cameraUnderWater, modifiedWaterFogDensity,
 *     waterFogKS, waterFogViewNoClip, applyWaterFog
 *   materials/prim_blend.mat + materials/prim_lit_mask.mat — the fog term
 *   (NoClip core + plane gate + eye terms), via per-frame Materials.refog
 *   (EnvironmentRenderer sync + WorldRenderer.syncLights)
 *   core/.../WaterFogTest.kt — 14 tests, transliterated as T1-T14 in
 *     docs/E4-WATER-FOG-PARAMETERS.md and tools/e4_water_fog_harness.cpp
 *   app/.../WaterFogMaterialTest.kt — 6 material-presence tests
 *   app/.../UnlitSrgbTest.kt — narrowed (test-only): the unlit rule now
 *     pins exactly one srgbToLinear definition + one call on uWaterFogColor
 *     in prim_blend.mat (the viewer's own simple program contains
 *     srgb_to_linear inside atmosLighting on the atmospheric additive).
 * Pinned official viewer cf58687 (full cf5868712b8a6cad93f7bdca550206a318f6c7fa):
 *   waterFogF.glsl (144 lines), LLSettingsVOWater::applySpecial
 *   (llsettingsvo.cpp:1063+, :1123, :1130-1131), getModifiedWaterFogDensity
 *   (llsettingswater.cpp:378-401), cameraUnderWater
 *   (llviewercamera.cpp:700-721), DEFAULT_WATER_HEIGHT
 *   (indra_constants.h:158), WATER_FOG_LIGHT_CLAMP (llsettingsvo.h:149,
 *   defined llsettingsvo.cpp:916).
 *
 * WHERE THE TERM LANDS (viewer-faithful, do not widen it): the viewer's
 * applySkyAndWaterFog is called ONLY in the alpha/blend passes
 * (fullbrightF.glsl:92 IS_ALPHA, materialF.glsl:419 BLEND, alphaF.glsl:305,
 * pbralphaF.glsl:214, pbrmetallicroughnessF.glsl:318 ALPHA_BLEND) — never on
 * the opaque lit path, whose objects are fogged through the water surface's
 * framebuffer sample (waterF.glsl:282-283). So this section declares the fog
 * term ONLY for the two alpha-path materials (the trunk's prim_blend.mat,
 * transparent unlit, and prim_lit_mask.mat, masked lit). There is NO fog
 * symbol here for prim_lit (opaque lit), terrain, or prim (opaque unlit):
 * a caller that fogs an opaque object directly is wrong about every pixel.
 * Above-water fragments are unchanged (the viewer would run
 * atmosFragLighting there; the trunk has no such term — E-2 CLOSED).
 * Shoreline/depth fade is CLOSED as a non-gap (SHORELINE_FADE was never
 * defined; fade = 1) — no fade symbol is declared.
 *
 * The two fogged materials apply the term differently, and the difference
 * is carried in the docs, not in a second symbol: prim_blend.mat is
 * display-encoded end to end (the hand-rolled model gamma-encodes with
 * pow 1/2.2), so its fog linearises the colour with pow 2.2, applies the
 * viewer formula, and re-encodes — a trunk adaptation, not the viewer's
 * exact sRGB EOTF. prim_lit_mask.mat fogs in the postLighting hook on the
 * LINEAR pre-tone-mapping colour, so the viewer formula applies verbatim
 * (multiply by D, add the linear fog colour x L). lp_water_fog_apply is the
 * viewer formula (the trunk's WaterFog.applyWaterFog); the blend gamma
 * pair is shader-side and is NOT a second C function.
 *
 * OPEN FLAG (O-FOG-1, carried from the trunk): the postLighting hook's
 * order vs postLightingColor (the s246 projector term) inside Filament
 * 1.53.4 is not pinned — a textured spot shining on an underwater masked
 * face may escape the fog. No symbol is declared to settle it; the claim
 * pins the order when Filament 1.53.4's hook order is known.
 *
 * STILL OPEN AFTER THIS CHUNK: none from this section — the
 * gUnderWaterProgram surface variant + PBR glint (blurMultiplier ->
 * roughness, incl. the x2 bind) landed in the "PBR water glint +
 * underwater surface variant" section below (mirror cycle 37,
 * Android 95f6a0fc); the symbols live there, not here.
 *
 * D-FOG-L1 — this section is PURE-ONLY, like D-MAT-L2: the per-sync fog
 * parameters are resolved by lp_water_fog_resolve (mirroring the
 * EnvironmentRenderer sync) and the per-frame push into material
 * instances (the trunk's Materials.refog) is shell-side material-instance
 * state — the shell owns the instances, the base supplies the numbers.
 * There is NO session function in this section and NO refog symbol.
 * D-FOG-L2 — the fog functions are DOUBLE, mirroring WaterFog.kt's
 * Double, so the trunk's test goldens (delta 0.002) reproduce exactly;
 * the rest of this header is float. The fog colour is linearised with
 * the same EOTF as lp_material_srgb_to_linear (srgbF.glsl:26-42); no
 * second srgb symbol is declared — the stub linearises internally.
 * D-FOG-L3 — degenerate inputs are caller errors, returned as 1:
 * frag == eye (the eye->fragment ray is undefined) and, when the eye is
 * above the plane, a horizontal ray (view.z == 0, the ray never meets
 * the plane). The trunk's Kotlin divides by zero there (Double inf);
 * the .mat clamps the denominator (min(view.z, -1e-6)) because its mix
 * discards the t branch when the eye is below — the C form branches
 * explicitly, so the clamp is unnecessary and is NOT carried.
 */

/* The viewer's F constant (waterFogF.glsl:111, F = 0.98). */
#define LP_WATER_FOG_F 0.98
/* WATER_FOG_LIGHT_CLAMP (llsettingsvo.h:149, defined llsettingsvo.cpp:916). */
#define LP_WATER_FOG_LIGHT_CLAMP 0.3
/* DEFAULT_WATER_HEIGHT (indra_constants.h:158). */
#define LP_WATER_FOG_DEFAULT_HEIGHT 20.0
/* Env.DEFAULT_WATER.fogDensity (the default water settings asset). */
#define LP_WATER_FOG_DEFAULT_DENSITY 2.0
/* Env.DEFAULT_WATER.fogMod — the default fog modifier; only changes the
 * density underwater (llsettingswater.cpp:378-401). */
#define LP_WATER_FOG_DEFAULT_FOG_MOD 0.25
/* Env.DEFAULT_WATER.fogColor, parsed sRGB (0.0156, 0.149, 0.2509) — linear
 * (0.001207, 0.019419, 0.051265) once the EOTF runs over it. */
#define LP_WATER_FOG_DEFAULT_COLOR_R 0.0156
#define LP_WATER_FOG_DEFAULT_COLOR_G 0.149
#define LP_WATER_FOG_DEFAULT_COLOR_B 0.2509
/* The path-length floor (waterFogF.glsl: l = max(depth, 0.1)). */
#define LP_WATER_FOG_MIN_PATH_LENGTH 0.1
/* The light exponent (waterFogF.glsl: L = min(..., 1)^(1/1.7)). */
#define LP_WATER_FOG_LIGHT_EXPONENT 1.7

/* The per-sync fog parameters — the C carrier for the trunk's Lighting
 * fog fields (Materials.kt: fogColor / fogDensity / fogKS / waterHeight),
 * resolved by lp_water_fog_resolve from the raw water settings. fog_color
 * is the PARSED sRGB colour; the shaders / lp_water_fog_view_no_clip
 * linearise it, exactly as the viewer does (srgb_to_linear(kc.rgb),
 * waterFogF.glsl:73). density is the ALREADY MODIFIED density
 * (WaterFog.modifiedWaterFogDensity); ks is waterFogKS. */
typedef struct {
    double fog_color[3];
    double density;
    double ks;
    double water_height;
} LpWaterFog;

/*
 * lp_water_fog_camera_under_water — camera-below-water detection
 * (cameraUnderWater, llviewercamera.cpp:700-721): mirror pass or no region
 * returns false in the viewer; otherwise origin.z < region water height.
 * The trunk has no mirror pass, so this is just the height comparison,
 * STRICTLY below (eyeZ == waterHeight is NOT under water). NOT ported:
 * the viewer's updateCameraLocation keeps the camera 0.2 m
 * (MIN_DIST_TO_WATER) above/below the surface — the trunk camera may sit
 * exactly at the plane. Returns 1 when under water, 0 otherwise.
 * Pure: no base state is needed, so the stub computes it.
 */
int lp_water_fog_camera_under_water(double eye_z, double water_height);

/*
 * lp_water_fog_modified_density — getModifiedWaterFogDensity
 * (llsettingswater.cpp:378-401): above water the raw density is returned
 * unchanged; only when underwater AND fog_mod > 0 does it modify — the
 * modifier is clamped to [0,10] (:384), the density is set to 1.0 if it is
 * negative and the modifier is non-integer (:394, BUG-233797/233798), then
 * density = pow(density, fog_mod) (:398). underwater is 0/1.
 * Pure: no base state is needed, so the stub computes it.
 */
double lp_water_fog_modified_density(double density, double fog_mod,
                                     int underwater);

/*
 * lp_water_fog_ks — waterFogKS = 1 / max(light_dir.z, 0.3)
 * (llsettingsvo.cpp:1123). light_dir_z is the Z component of the
 * normalised sun/moon light direction (SkyState.lightDirection[2]).
 * Pure: no base state is needed, so the stub computes it.
 */
double lp_water_fog_ks(double light_dir_z);

/*
 * lp_water_fog_view_no_clip — getWaterFogViewNoClip, ported to world
 * space (waterFogF.glsl:40-73). frag_pos / eye_pos are world-space
 * positions (Z up); density is the (already modified) fog density; ks is
 * waterFogKS; fog_color is the parsed sRGB fog colour — it is linearised
 * here, exactly as the viewer does (srgb_to_linear(kc.rgb) at :73).
 * Returns the linear fog colour times L in out_rgb, and D in out_alpha —
 * the caller multiplies the fragment colour by D and adds the fog rgb
 * (applyWaterFogViewLinearNoClip :94-100).
 *
 * World-space reading of the eye-space original: view = normalize(pos) is
 * the eye->fragment ray; es = -view.z for the world up normal; e0 =
 * max(waterHeight - eyeZ, 0) is the eye depth below the surface; int_v is
 * the ray-plane intersection when the eye is above, the eye itself when
 * below; depth is the length from that entry point to the fragment and
 * l = max(depth, 0.1).
 *
 * Returns 0 on success; 1 when any pointer is NULL, when frag_pos == eye_pos
 * (the ray is undefined), or when the eye is above the plane and the ray is
 * horizontal (view.z == 0 — it never meets the plane). Pure: no base state
 * is needed, so the stub computes it.
 */
int lp_water_fog_view_no_clip(const double frag_pos[3],
                              const double eye_pos[3],
                              double water_height, double density,
                              double ks, const double fog_color[3],
                              double out_rgb[3], double* out_alpha);

/*
 * lp_water_fog_apply — applyWaterFogViewLinear (waterFogF.glsl:103-110):
 * a fragment above the water plane is returned unchanged; below it the
 * NoClip fog applies (color.rgb *= D; color.rgb += fogLinear * L). color
 * is the fragment colour in the caller's working space; the fog rgb is
 * linear, as the viewer computes it. A fragment exactly AT the plane
 * (frag_pos[2] == water_height) is NOT above it, so the fog applies
 * (depth 0 -> l 0.1). Returns 0 on success; 1 when any pointer is NULL
 * or the ray is degenerate (see lp_water_fog_view_no_clip).
 * Pure: no base state is needed, so the stub computes it.
 */
int lp_water_fog_apply(const double color[3], const double frag_pos[3],
                       const double eye_pos[3], double water_height,
                       double density, double ks,
                       const double fog_color[3], double out[3]);

/*
 * lp_water_fog_resolve — the per-sync fog-parameter resolver, mirroring
 * the EnvironmentRenderer sync (EnvironmentRenderer.kt, session 247):
 * density is modified for the underwater state here (the viewer's
 * getModifiedWaterFogDensity, applied in
 * LLSettingsVOWater::applySpecial, llsettingsvo.cpp:1130-1131) and ks is
 * 1 / max(lightDirection.z, 0.3) (llsettingsvo.cpp:1123); the fog colour
 * and water height pass through unchanged. underwater is 0/1 and is the
 * caller's lp_water_fog_camera_under_water result for the live camera.
 * The eye position itself is NOT part of this struct — the shell pushes it
 * per frame with the fog parameters (the trunk's Materials.refog), so the
 * fog tracks the live camera rather than the ~1/s sync cadence.
 * Returns 0 on success; 1 when fog_color or out is NULL.
 * Pure: no base state is needed, so the stub computes it.
 */
int lp_water_fog_resolve(double density, double fog_mod, int underwater,
                         double light_dir_z, const double fog_color[3],
                         double water_height, LpWaterFog* out);

/* ==================================================================
 * Director — keyframed machinima camera (design section 14, U-66)
 * ------------------------------------------------------------------
 * CORE LANDED in linkpoint-base remote main 63b2ca34 (local de2298c,
 * tree ea642a77; landing record docs/WORK-QUEUE.md:2416-2488, read
 * read-only; targeted 85/85, konanc linux_x64 clean, 153 sources;
 * LIVE-LEG-OK vs local OpenSim). Mirrored here in mirror cycle 33.
 *
 * Core surface (all read-only pins against local base-seed de2298c):
 *   core/scene/Director.kt — DirectorTrack / DirectorKeyframe /
 *     DirectorLockTarget, DirectorFormat, DirectorLens, DirectorFocusMode,
 *     DirectorIsolation, validation, pace model (D66.1-D66.24)
 *   core/scene/DirectorSampler.kt — Catmull-Rom on segment-local u +
 *     straight lines; canonical vector (5, 11.25, 0) verified by test
 *   core/scene/DirectorPlayback.kt — idle -> 2 s delay -> playing ->
 *     last view held 1 s -> idle; Escape/stop ends, Loop restarts with
 *     delay per loop, stop-keyframe hold + resume, teleport/region-
 *     crossing ends playback, return to pre-play view; lock resolver
 *     (centre-of-view, 0.15 s exponential smoothing, 0 for dance
 *     steps; missing target plays free); RLVa gate via
 *     macroEnforcement.check("director-*") (allow-all until U-42;
 *     checked at start AND per scrub/lock AND per playback tick)
 *   core/scene/DirectorPersistence.kt — 'linkpoint-director' v1 LLSD,
 *     core owns format, shell owns file
 *   core/scene/OrbitCamera.kt — pure orbit/dolly/pan controller
 *   core/scene/Camera.kt — roll-aware CameraState.lookAt(..., roll)
 *     + withRoll + rollRadians (F368.4)
 *   core/scene/DirectorClock.kt — DirectorFrameClock (recorder seam:
 *     real-time frame clock, late frame repeated)
 *
 * Decisions carried (D66.1-D66.24 in the landing record): positions
 * GLOBAL; per-keyframe lock targets; DoF track-level; lock steers
 * rotation only; persistence per 'linkpoint-pose' precedent;
 * recording shell-side; no new event kind; RLVa gate; AgentUpdate
 * camera centre follows the playback camera during playback only;
 * script-camera precedence; uniform Catmull-Rom; pace; focus; lock
 * smoothing; roll; capture shares the CmdLine 'pos|focus|roll' spec;
 * orbit pure core math; notices plain strings; C-ABI reservation
 * PROPOSED-ONLY (D66.19); time edit moves only that keyframe;
 * playback frames mode Flycam; publish stops playback; duration/time
 * invariant; addKeyframe places at the keyframe's own time.
 * Scope guards (core, carried): a local camera tool — never moves
 * the avatar, never sends the track/playback state to the grid,
 * never shows another avatar's name; recording is local capture
 * only. U-72 (replay) is separate — do not build it here.
 *
 * Shell-side remainder (this mirror's work, specified in
 * docs/U66-DIRECTOR-PARAMETERS.md): timeline strip + window,
 * in-world path drawing, format bars + rule-of-thirds overlay,
 * green-screen key color, free-camera + photo-window integration,
 * undo/redo 100 steps, recorder UI.
 *
 * D-DIR-L1 header placement: this section goes last, after the E-4
 * water-fog section — physical order follows the dependency (the
 * Director consumes the camera/floater surface, like D-MAT-L1).
 * D-DIR-L2 persistence has a PURE text round-trip pair
 * (lp_director_track_to_text / lp_director_track_from_text) so the
 * 'linkpoint-director' v1 format is checkable without a session;
 * the session get/set text pair remains the live path (the shell
 * writes the serialized text to the per-account file).
 * D-DIR-L3 the track struct carries keyframes as a caller-owned
 * pointer + count (no fixed cap — tracks are unbounded in core);
 * lp_director_track_from_text takes the caller's keyframe buffer
 * and its capacity and points the returned track at it.
 * D-DIR-L4 all quaternions are float [x, y, z, w]; all positions
 * are GLOBAL (D66.1) in the viewer's convention (x = forward,
 * y = left, z = up) — region coordinates are never stored.
 * D-DIR-L5 the joint rest offsets in lp_director_lock_joint_offset
 * are the AvatarSkeleton chain sums (parent-relative `pos` summed
 * from the joint to the root), pinned from base-seed AvatarSkeleton.kt
 * (@ cc3888cf avatar_skeleton.xml): HEAD (-0.025, 0, 1.683), NECK
 * (-0.025, 0, 1.607), CHEST (-0.015, 0, 1.356), PELVIS (0, 0, 1.067),
 * HAND_LEFT (-0.036, 0.617, 1.521), HAND_RIGHT (-0.036, -0.617, 1.521).
 * The live pose is not tracked — the rest offset is the honest v1
 * approximation, as in core; the session adds body yaw + avatar
 * position. The trunk test pins only head length > 0.1 and z > 0.1.
 * D-DIR-L6 no encoder symbol (recording is shell-side; ffmpeg is
 * user-supplied, never shipped — D66.6), no transport symbol, no
 * grid-send symbol (the track/playback state never leaves the
 * machine — scope guard), no event-kind symbol (D66.7), no RLVa
 * symbol (the gate is core-internal; denials surface as the
 * session calls returning LP_INVALID_ARGUMENT with the denial
 * recorded — the shell reports the denial text, never the gate).
 * D-DIR-L7 signatures adapt to this header's session-global
 * convention — no session handle (cf. D-U65-L6): the base holds
 * one Director track + one playback machine per session.
 * FREEZE DELTA (recorded, NOT decided here — the freeze is the
 * C-ABI claim's job, D66.19): +14 session names (set_track,
 * get_track_text, set_track_text, play, stop, end_for_teleport,
 * playback_state, track_time, scrub_to, resume, set_live_lock,
 * tick, frame_index_at, resolve_lock) -> freeze 164 -> 178
 * standalone / 174 -> 188 standing order, PROPOSED-ONLY. Pure
 * helpers carry no freeze count per this header's convention.
 * Gaps carried: G-U66-5 Catmull-Rom tangent weighting by segment
 * duration unverified (uniform form is the pinned default, D66.11);
 * script-camera precedence is a core decision, not a viewer-pinned
 * fact; Director notices not yet in the U-63 i18n table; Apple
 * actuals UNVERIFIED-ON-APPLE; the recorder seam rests on unit
 * tests — no encoder exists in this sandbox.
 * ================================================================== */

/* Director persistence format (DirectorPersistence.kt). */
#define LP_DIRECTOR_FORMAT               "linkpoint-director"
#define LP_DIRECTOR_VERSION              1
#define LP_DIRECTOR_NAME_MAX             256
#define LP_DIRECTOR_UUID_LEN             37  /* 36 chars + NUL */
/* Keyframes added in a row are 3 s apart (survey (1)). */
#define LP_DIRECTOR_DEFAULT_SEGMENT_SECONDS 3.0
/* Playback machine timings (DirectorPlayback.kt). */
#define LP_DIRECTOR_DEFAULT_START_DELAY_MS 2000L
#define LP_DIRECTOR_END_HOLD_MS          1000L
/* Lock smoothing time constant: 0.15 s (survey (3); per-frame
 * factor 0.1052 at 60 fps). */
#define LP_DIRECTOR_LOCK_SMOOTHING_SECONDS 0.15
/* Focus distance used when the track lens carries none. */
#define LP_DIRECTOR_DEFAULT_FOCUS_DISTANCE_METRES 10.0f
/* View-angle range: the window's 30-120 degree slider (spec 3.2). */
#define LP_DIRECTOR_MIN_FOV_RADIANS      0.5235987756f
#define LP_DIRECTOR_MAX_FOV_RADIANS      2.0943951024f
#define LP_DIRECTOR_DEFAULT_FOV_RADIANS  1.0471975512f
/* Isolation default key color (green first, survey (5)). */
#define LP_DIRECTOR_KEY_COLOR_DEFAULT    "#00FF00"
/* Shell-side undo/redo depth for the timeline editor. */
#define LP_DIRECTOR_UNDO_STEPS           100
/* Isolation target cap for the C carrier (core lists are unbounded;
 * the shell pages targets past this cap — never silently drops). */
#define LP_DIRECTOR_ISOLATION_MAX_TARGETS 16

/* Path interpolation between keyframes (survey (1)). */
typedef enum LpDirectorCurve {
    LP_DIRECTOR_CATMULL_ROM = 0,  /* default */
    LP_DIRECTOR_STRAIGHT = 1
} LpDirectorCurve;

/* Picture formats (survey (4)). The aspect ratio is the stored
 * value; bar geometry is the shell's. */
typedef enum LpDirectorFormat {
    LP_DIRECTOR_FORMAT_16_9 = 0,   /* "16:9", 16/9 */
    LP_DIRECTOR_FORMAT_1_85 = 1,   /* "1.85:1", 1.85 */
    LP_DIRECTOR_FORMAT_2_1 = 2,    /* "2:1", 2.0 */
    LP_DIRECTOR_FORMAT_2_39 = 3,   /* "2.39:1", 2.39 */
    LP_DIRECTOR_FORMAT_4_3 = 4,    /* "4:3", 4/3 */
    LP_DIRECTOR_FORMAT_1_1 = 5,    /* "1:1", 1.0 */
    LP_DIRECTOR_FORMAT_9_16 = 6    /* "9:16", 9/16 */
} LpDirectorFormat;

/* A lock target's joint (survey (3)); bone names pinned from
 * AvatarSkeleton. */
typedef enum LpDirectorJoint {
    LP_DIRECTOR_JOINT_HEAD = 0,        /* "head", "mHead" */
    LP_DIRECTOR_JOINT_NECK = 1,        /* "neck", "mNeck" */
    LP_DIRECTOR_JOINT_CHEST = 2,       /* "chest", "mChest" */
    LP_DIRECTOR_JOINT_PELVIS = 3,      /* "pelvis", "mPelvis" */
    LP_DIRECTOR_JOINT_HAND_LEFT = 4,   /* "hand_left", "mWristLeft" */
    LP_DIRECTOR_JOINT_HAND_RIGHT = 5   /* "hand_right", "mWristRight" */
} LpDirectorJoint;

/* Where the track's lens focuses (survey (12)). */
typedef enum LpDirectorFocusMode {
    LP_DIRECTOR_FOCUS_LOCK_TARGET = 0, /* default; falls back to
                                        * focusDistance with no lock */
    LP_DIRECTOR_FOCUS_DISTANCE = 1
} LpDirectorFocusMode;

/* Isolation mode (survey (5)); M3-gated — the core carries it for
 * round-trip, never applies it. */
typedef enum LpDirectorIsolationMode {
    LP_DIRECTOR_ISOLATION_EVERYTHING = 0,  /* default */
    LP_DIRECTOR_ISOLATION_SELF_ONLY = 1,
    LP_DIRECTOR_ISOLATION_CHOSEN = 2
} LpDirectorIsolationMode;

/* The isolation background (survey (5)). */
typedef enum LpDirectorBackground {
    LP_DIRECTOR_BACKGROUND_LIVE = 0,  /* default */
    LP_DIRECTOR_BACKGROUND_FLAT = 1
} LpDirectorBackground;

/* A lock target's kind (survey (3)). */
typedef enum LpDirectorLockKind {
    LP_DIRECTOR_LOCK_AVATAR = 0,
    LP_DIRECTOR_LOCK_OBJECT = 1
} LpDirectorLockKind;

/* Playback states (spec 9): idle -> delay -> playing -> hold -> idle,
 * plus the stop-keyframe hold. */
typedef enum LpDirectorPlaybackState {
    LP_DIRECTOR_IDLE = 0,
    LP_DIRECTOR_DELAY = 1,      /* holding the first view for the
                                 * start delay (default 2 s) */
    LP_DIRECTOR_PLAYING = 2,
    LP_DIRECTOR_STOP_HOLD = 3,  /* holding on a stop keyframe until
                                 * the user resumes */
    LP_DIRECTOR_END_HOLD = 4    /* the last view, held 1 s after the
                                 * track ends */
} LpDirectorPlaybackState;

/* A lock target (survey (3)): a joint of our avatar or another, or
 * an object, taken from the camera's focus. A worn body counts as
 * its wearer (resolved by the session, not by a name lookup). No
 * name is ever shown for the target (D-U66-10). `joint` is -1 for
 * objects (no joint); avatar targets must carry one. */
typedef struct LpDirectorLockTarget {
    int32_t kind;              /* LpDirectorLockKind */
    char id[LP_DIRECTOR_UUID_LEN];
    int32_t joint;             /* LpDirectorJoint, or -1 for objects */
} LpDirectorLockTarget;

/* One keyframe (survey (1)): the view at time_seconds — position
 * (GLOBAL), full rotation WITH roll, view angle. duration_seconds
 * is the time from this keyframe to the next (the LAST keyframe's
 * duration is ignored — no following segment); stop makes the
 * camera hold here until the user resumes; lock is the optional
 * per-keyframe lock target. `id` is a shell-assigned stable id. */
typedef struct LpDirectorKeyframe {
    char id[LP_DIRECTOR_UUID_LEN];
    double time_seconds;
    float position[3];
    float rotation[4];         /* quaternion [x, y, z, w] */
    float fov_radians;         /* default LP_DIRECTOR_DEFAULT_FOV_RADIANS */
    double duration_seconds;   /* default LP_DIRECTOR_DEFAULT_SEGMENT_SECONDS */
    int32_t stop;              /* 0/1 */
    int32_t has_lock;          /* 0/1 */
    LpDirectorLockTarget lock;
} LpDirectorKeyframe;

/* The track's lens (D66.3): the Director's own lens extends U-53's
 * PhotoTools, it does not duplicate it. Aperture is
 * DepthOfFieldSettings.maxApertureDiameter; focus distance is
 * DepthOfFieldSettings.focusDistance. has_* = 0 means null = shell
 * default in both cases (the PhotoTools convention) — no number is
 * invented here. */
typedef struct LpDirectorLens {
    int32_t has_aperture;      /* 0/1 */
    float aperture;
    int32_t focus_mode;        /* LpDirectorFocusMode */
    int32_t has_focus_distance; /* 0/1 */
    float focus_distance;
} LpDirectorLens;

/* Isolation, stored in the track for round-trip (spec 8):
 * everything, our avatar alone, or chosen avatars/objects, on a
 * live or flat background with a key color (green first). Targets
 * are UUIDs, never names (D-U66-10). Application is the M3
 * renderer's, not the core's. */
typedef struct LpDirectorIsolation {
    int32_t mode;              /* LpDirectorIsolationMode */
    char targets[LP_DIRECTOR_ISOLATION_MAX_TARGETS][LP_DIRECTOR_UUID_LEN];
    int32_t target_count;
    int32_t background;        /* LpDirectorBackground */
    char key_color[16];        /* default LP_DIRECTOR_KEY_COLOR_DEFAULT */
} LpDirectorIsolation;

/* A Director track: the saved sequence (survey (1)). Keyframes are
 * ordered by time_seconds ascending; the first is always at 0.
 * `keyframes` is caller-owned storage (NULL when count is 0); the
 * session copies it on lp_director_set_track. */
typedef struct LpDirectorTrack {
    char name[LP_DIRECTOR_NAME_MAX];
    const LpDirectorKeyframe* keyframes;
    int32_t keyframe_count;
    int32_t curve;             /* LpDirectorCurve */
    int32_t even_speed;        /* 0/1 */
    int32_t smooth_start_end;  /* 0/1, default OFF */
    int32_t format;            /* LpDirectorFormat */
    LpDirectorLens lens;
    LpDirectorIsolation isolation;
} LpDirectorTrack;

/* One sampled view: the camera state of record at a track time.
 * `camera_state.mode` is always LP_CAMERA_FLYCAM (D66.21). */
typedef struct LpDirectorFrame {
    float position[3];
    float rotation[4];         /* quaternion [x, y, z, w] */
    float focus[3];            /* lock target when locked, else
                                * position + forward x resolved focus
                                * distance */
    float fov_radians;
    int32_t has_focus_distance; /* 0/1; 0 when free with no lens value
                                * (focus still sits 10 m ahead) */
    float focus_distance;      /* lock-target distance when locked,
                                * else the lens value */
    int32_t has_lock;          /* 0/1; the lock active at this frame */
    LpDirectorLockTarget lock;
    LpCameraState camera_state;
} LpDirectorFrame;

/* The orbit controller state (OrbitCamera.kt): the focus, azimuth
 * around +Z from +X, elevation above the focus plane, distance from
 * the focus. Convention (Camera.kt): x = forward, y = left, z = up. */
typedef struct LpOrbitState {
    float focus[3];
    float azimuth_radians;
    float elevation_radians;   /* clamped to +/-89 degrees */
    float distance_meters;     /* clamped to >= 0.1 */
} LpOrbitState;

/* Lock resolver callback for lp_director_sample_at: fills out_pos
 * (GLOBAL) with the target's current position and returns 0, or
 * returns non-zero when the target is gone (the segment then plays
 * FREE, never aborts — spec 6.3). NULL resolver = no lock ever
 * resolves (free play). */
typedef int (*LpDirectorLockResolver)(const LpDirectorLockTarget* target,
                                     void* ctx, float out_pos[3]);

/*
 * lp_director_catmull_rom — the standard uniform Catmull-Rom point
 * at u in [0, 1] through P1 -> P2 with neighbours P0, P3:
 * 0.5 x [(2P1) + (-P0+P2)u + (2P0-5P1+4P2-P3)u^2 +
 * (-P0+3P1-3P2+P3)u^3] (DirectorSampler.kt). Returns 0 on success;
 * 1 when any pointer is NULL. Pure: no base state is needed, so the
 * stub computes it. Canonical golden (DirectorTest): P0(0,0,0)
 * P1(0,10,0) P2(10,10,0) P3(10,0,0) at u=0.5 -> (5, 11.25, 0).
 */
int lp_director_catmull_rom(const float p0[3], const float p1[3],
                            const float p2[3], const float p3[3],
                            float u, float out[3]);

/*
 * lp_director_nlerp — normalized lerp between unit quaternions
 * (antipodal-safe: the short way round). Returns 0 on success; 1
 * when any pointer is NULL. Pure: the stub computes it.
 */
int lp_director_nlerp(const float a[4], const float b[4], float t,
                      float out[4]);

/*
 * lp_director_sample_at — samples `track` at time_seconds (clamped
 * to [0, totalDuration]); NULL track or an empty track returns 1
 * and fills nothing. Segment-local u = (t - t0)/(t1 - t0) with the
 * uniform CR formula (D66.11); rotation is nlerp between the
 * segment's keyframe rotations at the same u; fov lerps; with
 * smooth_start_end the time parameter is eased (smoothstep) on the
 * first/last segment only. The frame's lock is the segment's
 * starting keyframe's lock, resolved through `resolver` (NULL =
 * free). A single-keyframe track samples that keyframe. Returns 0
 * on success; 1 on a NULL track/out or an empty track. Pure given
 * the resolver: the stub computes it.
 */
int lp_director_sample_at(const LpDirectorTrack* track, double time_seconds,
                          LpDirectorLockResolver resolver, void* resolver_ctx,
                          LpDirectorFrame* out);

/*
 * lp_director_segment_length — the path length of segment `index`
 * (sampled polyline, 16 steps; exact for straight lines — the
 * polyline collapses to the chord). Returns 0.0 for a NULL track
 * or an out-of-range index. Pure: the stub computes it.
 */
double lp_director_segment_length(const LpDirectorTrack* track, int32_t index);

/*
 * lp_director_total_duration — the sum of the traversal durations
 * of all segments (D66.12). The last keyframe's duration is
 * ignored (no following segment); an indefinite stop hold adds
 * nothing. Returns 0.0 for a NULL track. Pure: the stub computes it.
 */
double lp_director_total_duration(const LpDirectorTrack* track);

/*
 * lp_director_segment_count — number of segments (keyframe pairs);
 * 0 for a NULL track or an empty/single-keyframe track. Pure: the
 * stub computes it.
 */
int32_t lp_director_segment_count(const LpDirectorTrack* track);

/*
 * lp_director_mean_speed — the segment's mean speed: length /
 * duration (0 when the duration is 0 or the index is out of range).
 * Pure: the stub computes it.
 */
double lp_director_mean_speed(const LpDirectorTrack* track, int32_t index);

/*
 * lp_director_is_stop_segment — 1 when the segment starting at
 * keyframe `index` is held (the camera stops on its keyframe), else
 * 0 (including a NULL track or an out-of-range index). Pure: the
 * stub computes it.
 */
int lp_director_is_stop_segment(const LpDirectorTrack* track, int32_t index);

/*
 * lp_director_validate — the track validation the shell enforces at
 * publish (lp_director_set_track returns LP_INVALID_ARGUMENT on a
 * malformed track). Empty is legal (an empty track plays nothing).
 * Returns the number of errors found, in check order (blank name;
 * first keyframe not at 0; times not strictly ascending; non-last
 * duration <= 0; duration/time mismatch > 1e-6 (D66.23); fov
 * outside 30..120 degrees; non-finite position/rotation;
 * non-unit rotation; malformed lock); -1 for a NULL track.
 * err_out (when non-NULL) receives the FIRST error string, or an
 * empty string when the count is 0. Pure: the stub computes it.
 */
int lp_director_validate(const LpDirectorTrack* track, char* err_out,
                         size_t err_len);

/*
 * lp_director_pace_total_duration — stretches the total duration to
 * `total_seconds`, every segment alike (spec (2) / T3: 9 s -> 18 s
 * makes each 3 s segment 6 s), writing the re-derived times and
 * durations into out_times/out_durations (count entries each, count
 * must equal the track's keyframe_count). D66.23: the times move
 * with the durations. No-op (input values written back unchanged)
 * for total_seconds <= 0 or a zero total duration. Returns 0 on
 * success; 1 on a NULL track/pointer or a count mismatch. Pure:
 * the stub computes it.
 */
int lp_director_pace_total_duration(const LpDirectorTrack* in,
                                    double total_seconds,
                                    double* out_times, double* out_durations,
                                    int32_t count);

/*
 * lp_director_pace_even_speed — even speed (spec (2) / T5): the
 * whole path at one speed (total length / total duration),
 * rewriting every segment duration, writing the re-derived times
 * and durations into out_times/out_durations. Turning it OFF is a
 * shell undo step (the pre-even durations are not recoverable
 * here). Zero-length segments keep their duration. No-op (input
 * values written back unchanged) when there are no segments, the
 * total duration is 0, or the total length is 0. Returns 0 on
 * success; 1 on a NULL track/pointer or a count mismatch. Pure:
 * the stub computes it.
 */
int lp_director_pace_even_speed(const LpDirectorTrack* in,
                                double* out_times, double* out_durations,
                                int32_t count);

/*
 * lp_director_pace_move_keyframe — moves keyframe `index` to
 * `seconds` (D66.20): the keyframe moves ONLY; the two adjacent
 * segment durations adjust (preceding grows, following shrinks by
 * the same delta); later keyframes do NOT move. The first keyframe
 * stays at 0; a move is clamped to (previous time, next time).
 * Writes the resulting times and durations. No-op (input values
 * written back unchanged) for an out-of-range index, index 0, or a
 * clamped time equal to the current one. Returns 0 on success; 1
 * on a NULL track/pointer or a count mismatch. Pure: the stub
 * computes it.
 */
int lp_director_pace_move_keyframe(const LpDirectorTrack* in, int32_t index,
                                   double seconds, double* out_times,
                                   double* out_durations, int32_t count);

/*
 * lp_director_pace_segment_duration — sets segment `index`'s
 * duration to `seconds` and moves all LATER keyframes with it
 * (spec (2) / T4: times [0,3,6,9], kf2 duration 3 -> 5 s, later
 * keyframes become [0,3,8,11]). Writes the resulting times and
 * durations. No-op (input values written back unchanged) outside
 * 0..<segmentCount or for seconds <= 0. Returns 0 on success; 1
 * on a NULL track/pointer or a count mismatch. Pure: the stub
 * computes it.
 */
int lp_director_pace_segment_duration(const LpDirectorTrack* in, int32_t index,
                                      double seconds, double* out_times,
                                      double* out_durations, int32_t count);

/*
 * lp_director_pace_add_keyframe — inserts a keyframe at
 * `at_seconds` (D66.24 — the caller passes the keyframe's own time:
 * the playhead capture; silently re-timing a capture to the end
 * duplicated the last keyframe's time and failed validation) and
 * writes the resulting times and durations (out_count entries each,
 * out_count must equal the track's keyframe_count + 1). Inserting
 * between two keyframes splits their segment — the two adjacent
 * durations become the two new time gaps (D66.23). Returns 0 on
 * success; 1 on a NULL track/pointer, a wrong out_count, an
 * at_seconds < 0, or a time colliding with an existing keyframe
 * (within 1e-9). Pure: the stub computes it.
 */
int lp_director_pace_add_keyframe(const LpDirectorTrack* in, double at_seconds,
                                  double* out_times, double* out_durations,
                                  int32_t out_count);

/*
 * lp_director_pace_delete_keyframe — deletes keyframe `index` and
 * writes the resulting times and durations (out_count entries each,
 * out_count must equal the track's keyframe_count - 1). Deleting the
 * first moves time 0 to the next keyframe (later times shift by the
 * deleted first time); deleting a middle keyframe merges its two
 * segments (the predecessor's duration becomes the merged gap).
 * Returns 0 on success; 1 on a NULL track/pointer, a wrong
 * out_count, or an out-of-range index. Pure: the stub computes it.
 */
int lp_director_pace_delete_keyframe(const LpDirectorTrack* in, int32_t index,
                                     double* out_times, double* out_durations,
                                     int32_t out_count);

/*
 * lp_director_lock_well_formed — 1 when the lock target is
 * well-formed (an avatar target carries a joint, an object target
 * carries none), else 0 (including a NULL lock). Pure: the stub
 * computes it.
 */
int lp_director_lock_well_formed(const LpDirectorLockTarget* lock);

/*
 * lp_director_lock_joint_offset — the joint's rest offset from the
 * avatar root, in the avatar's frame (the chain sum of the skeleton
 * table's parent-relative positions — D-DIR-L5; zero for objects,
 * which have no joint). Returns 0 on success and fills out_offset;
 * 1 for a NULL out or a joint outside LP_DIRECTOR_JOINT_* (an
 * object lock has no joint — pass its target kind, not a joint, to
 * the session resolver instead). Pure: the stub computes it from
 * the pinned table.
 */
int lp_director_lock_joint_offset(int32_t joint, float out_offset[3]);

/*
 * lp_director_joint_bone_name — the skeleton bone name for a joint
 * ("mHead", "mNeck", "mChest", "mPelvis", "mWristLeft",
 * "mWristRight"). Returns 0 on success; 1 for a NULL out, a bad
 * joint, or a buffer too small for the name + NUL. Pure: the stub
 * computes it.
 */
int lp_director_joint_bone_name(int32_t joint, char* out, size_t out_len);

/*
 * lp_director_lock_smoothing_factor — the per-frame lock blend
 * factor (D66.14): 1 - exp(-dt / 0.15) for dt_seconds >= 0, 1.0
 * when dancing is non-zero (the lock snaps per step rather than
 * lagging — survey (3); false at v1: no dance-state signal exists
 * in core yet). Pure: the stub computes it.
 */
double lp_director_lock_smoothing_factor(double dt_seconds, int32_t dancing);

/*
 * lp_director_format_aspect — the stored aspect ratio for a picture
 * format, or -1.0 for a format outside LP_DIRECTOR_FORMAT_*.
 * Pure: the stub computes it.
 */
double lp_director_format_aspect(int32_t format);

/*
 * lp_director_format_label — the picture-format label ("16:9",
 * "1.85:1", "2:1", "2.39:1", "4:3", "1:1", "9:16"). Returns 0 on
 * success; 1 for a NULL out, a bad format, or a buffer too small.
 * Pure: the stub computes it.
 */
int lp_director_format_label(int32_t format, char* out, size_t out_len);

/*
 * lp_director_frame_index — the recorder seam's frame clock
 * (DirectorFrameClock): the frame index live at elapsed_ms after
 * playback started, at fps — the film keeps real time, a late
 * frame is repeated (frames are never skipped to catch up).
 * Returns -1 when fps <= 0. Pure: the stub computes it.
 */
int64_t lp_director_frame_index(int64_t elapsed_ms, int32_t fps);

/*
 * lp_director_frame_presentation_ms — the presentation time of
 * frame `frame_index` at fps (ms after playback start). Returns -1
 * when fps <= 0. Pure: the stub computes it.
 */
int64_t lp_director_frame_presentation_ms(int64_t frame_index, int32_t fps);

/*
 * lp_camera_look_at — the zero-roll look-at (CameraState.lookAt):
 * +Z is mapped onto the up component (up = (0,0,1) unless the view
 * is near-vertical, where (0,1,0) is used); degenerate (eye ==
 * target) returns identity. The convention is verified numerically
 * by the trunk tests: q.rotate(+X) must equal the normalized focus
 * direction. Returns 0 on success; 1 when any pointer is NULL.
 * Pure: the stub computes it.
 */
int lp_camera_look_at(const float eye[3], const float target[3],
                      float out_quat[4]);

/*
 * lp_camera_look_at_roll — the zero-roll look-at with roll_radians
 * composed onto it (U-66, F368.4): a roll quaternion about the view
 * forward axis, applied after the look-at. Roll 0 reproduces
 * lp_camera_look_at exactly. The roll never changes the forward
 * direction — it rotates the up around it. Returns 0 on success; 1
 * when any pointer is NULL. Pure: the stub computes it.
 */
int lp_camera_look_at_roll(const float eye[3], const float target[3],
                           float roll_radians, float out_quat[4]);

/*
 * lp_camera_roll_of — the roll of a camera rotation around its
 * view-forward axis, in radians (U-66, D66.15): the angle between
 * the world-up projected onto the plane perpendicular to the
 * forward direction and the rotation's own up projected the same
 * way. Positive = right-hand rotation about the forward axis.
 * Round-trips lp_camera_look_at_roll for non-vertical views.
 * Returns 0.0f for a NULL quat. Pure: the stub computes it.
 */
float lp_camera_roll_of(const float quat[4]);

/*
 * lp_camera_with_roll — the view with roll_radians composed onto
 * its rotation (CameraState.withRoll): the view turns around its
 * own forward axis; position, focus and fov are unchanged. Roll 0
 * returns the input rotation unchanged. Returns 0 on success; 1
 * when any pointer is NULL. Pure: the stub computes it.
 */
int lp_camera_with_roll(const float quat[4], float roll_radians,
                        float out_quat[4]);

/*
 * lp_camera_forward — the view-forward direction (+X through the
 * rotation). Returns 0 on success; 1 when any pointer is NULL.
 * Pure: the stub computes it.
 */
int lp_camera_forward(const float quat[4], float out_vec[3]);

/*
 * lp_orbit_from_camera — builds an orbit state from a camera state:
 * the focus is kept, the offset becomes azimuth/elevation/distance
 * (OrbitController.fromCameraState). Distance is clamped to >= 0.1.
 * Returns 0 on success; 1 when any pointer is NULL. Pure: the stub
 * computes it.
 */
int lp_orbit_from_camera(const LpCameraState* state, LpOrbitState* out);

/*
 * lp_orbit_camera_state — the camera state for the current orbit
 * state (mode Orbit, roll 0), at fov_radians
 * (OrbitController.cameraState). Returns 0 on success; 1 when any
 * pointer is NULL. Pure: the stub computes it.
 */
int lp_orbit_camera_state(const LpOrbitState* state, float fov_radians,
                          LpCameraState* out);

/*
 * lp_orbit_orbit — drag: orbit around the focus (azimuth +
 * elevation); elevation is clamped to +/-89 degrees (never exactly
 * vertical — lookAt's near-vertical fallback). In-place. Returns 0
 * on success; 1 for a NULL state. Pure: the stub computes it.
 */
int lp_orbit_orbit(LpOrbitState* state, float d_azimuth_radians,
                   float d_elevation_radians);

/*
 * lp_orbit_dolly — wheel: dolly along the view axis (positive =
 * farther); distance is clamped to >= 0.1. In-place. Returns 0 on
 * success; 1 for a NULL state. Pure: the stub computes it.
 */
int lp_orbit_dolly(LpOrbitState* state, float d_distance_meters);

/*
 * lp_orbit_pan — right-drag: pan the focus in the camera-right /
 * camera-up plane. Positive d_right moves the focus to the
 * camera's right (-Y, the convention's left is +Y); positive d_up
 * moves it up. In-place. Returns 0 on success; 1 for a NULL
 * state. Pure: the stub computes it.
 */
int lp_orbit_pan(LpOrbitState* state, float d_right, float d_up);

/*
 * lp_director_track_to_text — serializes a track to the
 * 'linkpoint-director' v1 record text (D-DIR-L2): the JSON form of
 * the DirectorPersistence map — { "format": "linkpoint-director",
 * "version": 1, "name": ..., "curve": "catmull_rom" | "straight",
 * "even_speed": bool, "smooth_start_end": bool, "picture_format":
 * "16:9" | ..., "dof": { "aperture": <num|null>, "focus_mode":
 * "lock_target" | "distance", "focus_distance": <num|null> },
 * "isolation": { "mode": "everything" | "self_only" | "chosen",
 * "targets": ["<uuid>"...], "background": "live" | "flat",
 * "key_color": "#00FF00" }, "keyframes": [ { "id": ..., "time": ...,
 * "position": [x, y, z], "rotation": [x, y, z, w], "fov": ...,
 * "duration": ..., "stop": bool, "lock": { "kind": "avatar" |
 * "object", "id": "<uuid>", "joint": "head" | ... } | null } ... ] }.
 * Positions are GLOBAL (D66.1). The shell writes this text to the
 * per-account file; the core owns the format. Returns 0 on success;
 * 1 on a NULL track/out or a buffer too small for the text + NUL.
 * Pure: the stub computes it.
 */
int lp_director_track_to_text(const LpDirectorTrack* track, char* out,
                              size_t out_len);

/*
 * lp_director_track_from_text — loads a track record (the inverse
 * of lp_director_track_to_text). Load is all-or-nothing: a
 * malformed record returns 1 and applies nothing — the caller keeps
 * its own track. Unknown keys are ignored; unknown enum values fail
 * the load; a record whose track fails lp_director_validate fails
 * the load. `out->keyframes` is set to kf_buf (capacity kf_cap);
 * the function returns 1 when the record holds more keyframes than
 * kf_cap. Returns 0 on success; 1 on a NULL text/out/kf_buf, a
 * malformed record, or a capacity overflow. Pure: the stub computes
 * it.
 */
int lp_director_track_from_text(const char* text, LpDirectorTrack* out,
                                LpDirectorKeyframe* kf_buf, int32_t kf_cap);

/*
 * lp_director_set_track — publishes `track` as the current track.
 * Stops playback first (returning the view is the caller's job —
 * call lp_director_stop first when the pre-play view is needed).
 * Returns LP_OK on success, LP_INVALID_ARGUMENT for a NULL track
 * or a malformed track (see lp_director_validate), LP_NOT_LINKED
 * until the export lands. Session: the stub returns LP_NOT_LINKED
 * (and echoes nothing — it never parrots caller values back).
 */
LpStatus lp_director_set_track(const LpDirectorTrack* track);

/*
 * lp_director_get_track_text — the current track as
 * 'linkpoint-director' v1 record text (the per-account file's
 * content). Returns LP_OK on success, LP_INVALID_ARGUMENT for a
 * NULL out or a buffer too small, LP_NOT_LINKED until the export
 * lands. Session: the stub returns LP_NOT_LINKED and writes an
 * empty string.
 */
LpStatus lp_director_get_track_text(char* out, size_t out_len);

/*
 * lp_director_set_track_text — replaces the current track from
 * 'linkpoint-director' v1 record text (the inverse of
 * lp_director_get_track_text; all-or-nothing — a malformed record
 * applies nothing). Returns LP_OK on success,
 * LP_INVALID_ARGUMENT for a NULL text or a malformed record,
 * LP_NOT_LINKED until the export lands. Session: the stub returns
 * LP_NOT_LINKED.
 */
LpStatus lp_director_set_track_text(const char* text);

/*
 * lp_director_play — starts playback of the current track from
 * `view` (the pre-play view, restored on any end). Returns
 * LP_INVALID_ARGUMENT when the RLVa gate refuses (the denial is
 * recorded — the shell reports it, never the gate), the track is
 * missing, empty, unnamed, or invalid; LP_NOT_LINKED until the
 * export lands; LP_OK when playback started (state DELAY).
 * `loop` restarts with the delay on each loop; start_delay_ms is
 * the start delay (default LP_DIRECTOR_DEFAULT_START_DELAY_MS).
 * Session: the stub returns LP_NOT_LINKED.
 */
LpStatus lp_director_play(const LpCameraState* view, int32_t loop,
                          int64_t start_delay_ms);

/*
 * lp_director_stop — ends playback (Escape/stop) and returns the
 * pre-play view in `out` (or LP_INVALID_ARGUMENT when idle / a
 * NULL out). Returns LP_NOT_LINKED until the export lands.
 * Session: the stub returns LP_NOT_LINKED.
 */
LpStatus lp_director_stop(LpCameraState* out);

/*
 * lp_director_end_for_teleport — ends playback for a teleport /
 * region crossing (D66.1): same as lp_director_stop, the reason is
 * recorded. Returns LP_NOT_LINKED until the export lands. Session:
 * the stub returns LP_NOT_LINKED.
 */
LpStatus lp_director_end_for_teleport(LpCameraState* out);

/*
 * lp_director_playback_state — the playback machine's state
 * (LpDirectorPlaybackState). Session: the stub echoes IDLE (the
 * viewer default — no playback exists without the base).
 */
int32_t lp_director_playback_state(void);

/*
 * lp_director_track_time — the playhead in track seconds. Session:
 * the stub echoes 0.0.
 */
double lp_director_track_time(void);

/*
 * lp_director_scrub_to — moves the playhead to time_seconds (GO TO
 * / hold-playhead / GO TO START). RLVa-gated ("director-scrub"),
 * clamped to [0, totalDuration]. While idle it publishes the
 * scrubbed view at once; while playing it continues from there.
 * Returns LP_OK and fills `out`; LP_INVALID_ARGUMENT on gate
 * denial / no track / a NULL argument; LP_NOT_LINKED until the
 * export lands. Session: the stub returns LP_NOT_LINKED.
 */
LpStatus lp_director_scrub_to(double time_seconds, const LpCameraState* current,
                              LpCameraState* out);

/*
 * lp_director_resume — resumes from a stop-keyframe hold. Returns
 * LP_OK when resumed, LP_INVALID_ARGUMENT when not holding (or on
 * gate denial), LP_NOT_LINKED until the export lands. Session: the
 * stub returns LP_NOT_LINKED.
 */
LpStatus lp_director_resume(void);

/*
 * lp_director_set_live_lock — sets the LIVE lock (survey (3)):
 * with no keyframe, the lock turns the user's own camera.
 * RLVa-gated ("director-lock"). NULL clears it. Returns LP_OK on
 * success, LP_INVALID_ARGUMENT on gate denial / a malformed lock,
 * LP_NOT_LINKED until the export lands. Session: the stub returns
 * LP_NOT_LINKED.
 */
LpStatus lp_director_set_live_lock(const LpDirectorLockTarget* target);

/*
 * lp_director_tick — advances the machine one step. The shell calls
 * this on a timer (~33 ms) and publishes the returned state through
 * the camera update. `changed` is set to 0 when nothing changes
 * (idle with no live lock — `out` is then untouched) and 1 when
 * `out` holds the view to publish (the pre-play view on any end).
 * The RLVa gate is checked on every tick (D66.8) — a restriction
 * appearing mid-play ends playback with return to the pre-play
 * view. Returns LP_OK on success, LP_INVALID_ARGUMENT for a NULL
 * argument, LP_NOT_LINKED until the export lands. Session: the stub
 * returns LP_NOT_LINKED.
 */
LpStatus lp_director_tick(const LpCameraState* current, LpCameraState* out,
                          int32_t* changed);

/*
 * lp_director_frame_index_at — the recorder seam's frame index live
 * at now_ms at fps, on the playback clock (wall time since play
 * started; the film keeps real time, a late frame is repeated).
 * Returns -1 when not playing (or fps <= 0). Session: the stub
 * returns -1 (the pure clock is lp_director_frame_index).
 */
int64_t lp_director_frame_index_at(int64_t now_ms, int32_t fps);

/*
 * lp_director_resolve_lock — resolves a lock target to its current
 * GLOBAL position (the session implements this against the scene:
 * avatar joints via the skeleton rest chain + body yaw, objects via
 * the scene store). A target that no longer exists resolves to
 * LP_INVALID_ARGUMENT (the segment plays FREE, never aborts).
 * Returns LP_OK on success, LP_INVALID_ARGUMENT for a NULL
 * argument / a malformed lock / a gone target, LP_NOT_LINKED until
 * the export lands. Session: the stub returns LP_NOT_LINKED.
 */
LpStatus lp_director_resolve_lock(const LpDirectorLockTarget* target,
                                  float out_pos[3]);

/* ==================================================================
 * AUTOMATED BUG / LOG REPORTING (mirror cycle 34, Joe's order
 * Dec 1, 2026: "for every format, make sure to add in automated
 * bug/log reporting that immediately gets sent to you").
 *
 * Core package LANDED in linkpoint-base remote main 1acf07fd
 * (local base-seed 9ab9dd4, tree == remote tree; the mirror
 * parent landed it as files Dec 1, 2026 — READ-ONLY reference
 * here, base-seed untouched; U-67 in flight there, Session 2
 * flag blocks base-seed ops). Pinned field-for-field from:
 *   core/.../diagnostics/LogBuffer.kt — LogBuffer (atomicfu
 *     lock, seam-#8 pattern), CAPACITY 300, TAIL_LINES 200;
 *     LpLog facade i/w/e(tag, msg) -> "I/<tag>: <msg>" lines.
 *   core/.../diagnostics/BugReport.kt — BugReport schema v1
 *     (SCHEMA = 1): id, epochMs, platform, appVersion, kind
 *     CRASH/ERROR/MANUAL, title, detail, logTail (last 200),
 *     context (small string map); BugReportJson encode/decode.
 *   core/.../diagnostics/ReportRedactor.kt — strips
 *     password/token/secret assignments, Authorization:
 *     headers, SL session-id / secure-session-id values
 *     (incl. the quoted-value form `api_key "..."`, fixed
 *     during core verification); deliberately narrow, so
 *     ordinary log text survives untouched.
 *   core/.../diagnostics/DiagnosticsReporter.kt —
 *     DiagnosticsReporter(http, endpoint, platform,
 *     appVersion, logBuffer): capture(kind, title,
 *     detail?, throwable?) is SYNCHRONOUS and
 *     non-suspending (safe on a crash path), builds the
 *     report, redacts every field, appends its JSON to
 *     the in-memory pending queue, returns the report id
 *     ("<epochMs>-<platform>-<counter>-<6 hex digits>");
 *     flush() POSTs each pending report as JSON and
 *     drops it only on a 2xx (failures stay queued);
 *     pendingJson() / restorePending(json) are the
 *     shell's persistence seam (restore dedupes by id,
 *     skips garbage silently); TITLE_MAX 300,
 *     DETAIL_MAX 24_000, FLUSH_TIMEOUT_MS 10_000.
 *     DEFAULT_ENDPOINT is the bare public URL
 *     https://linkpoint-reports.vercel.app/report — NO
 *     secret ships in the app; the receiving function
 *     holds the bot token server-side.
 *   core/.../diagnostics/DiagnosticsTest.kt — 9 @Test,
 *     all passing at landing (buffer wrap, LpLog levels,
 *     redactor strips assignments + auth headers,
 *     ordinary text untouched, capture carries buffer +
 *     context with session_id -> REDACTED, flush
 *     oldest-first drops on 2xx only, flush keeps queued
 *     on 5xx/throw, restore round-trips + dedupes,
 *     restore skips garbage). The harness below replays
 *     the redactor + buffer vectors against the stub's
 *     pure lp_diagnostics_redact and a harness-local
 *     ring model.
 *
 * TRANSPORT HONESTY (spec: bug-reporting-spec.md,
 * Transport status Dec 1, 2026): the Vercel ingest
 * function is WRITTEN (~/workspace/linkpoint-reports/
 * api/report.js) but NOT DEPLOYED — deploy is BLOCKED
 * on Vercel team-scope authorization (403 on
 * 'kaleaons-projects'; awaiting Joe's reconnect
 * decision). NO live leg can complete this cycle: the
 * Linux shell keeps reports QUEUED ON-DEVICE
 * (bug-reports/ files, flush retries at launch/login)
 * and this section records that state — it does NOT
 * fake a delivery. The local stub
 * ~/workspace/linkpoint-reports/collector.py is
 * loopback-only, for verification legs.
 *
 * Linux piece (this section): the C ABI contract +
 * parameters + harness, in Linux parameters
 * (resizable desktop window, keyboard-first
 * Tab/Enter/Esc, XDG config ~/.config/linkpoint/ —
 * docs/DIAGNOSTICS-PARAMETERS.md). The handler is
 * installed by the Qt 6 shell at startup: signal
 * handlers + std::set_terminate; the handler calls
 * capture(CRASH, ...) synchronously, persists the
 * queue (one <id>.json per report in bug-reports/
 * under ~/.local/share/linkpoint, written on capture
 * — crash-safe — reloaded at launch), then chains to
 * the previous handler / default behaviour. Flush
 * runs on a background thread after any capture, at
 * launch (a crashed run's queue goes out first), and
 * after login. The shell feeds the buffer via LpLog
 * (lp_diagnostics_log_add) and mirrors each line to
 * its platform log file. Settings: "Send bug reports
 * to Tinker automatically" (default ON — Joe's order)
 * + endpoint override; Help/About gains a "Send bug
 * report now" button (MANUAL kind, optional user
 * note — that button is capture(MANUAL, ...) with the
 * note as detail; no separate verb).
 *
 * DELIBERATELY NOT DECLARED: no transport symbol
 * beyond the endpoint URL — no bot token, no Telegram
 * symbol anywhere in this header or repo (the token
 * lives ONLY in the Vercel function's server-side env
 * and in ~/workspace/telegram-user/.private/bots/
 * linkpoint-reports.json, 600 — never printed, never
 * referenced by code); no signal-handler-install
 * symbol (installing handlers is Qt shell code, not a
 * core verb — the parameters doc specifies it); no
 * file-write symbol (the shell persists bug-reports/
 * itself); no context-setter verb (context travels
 * inside capture() as a JSON map — the core's
 * setContext is a core-side setter the shell calls
 * through the same capture, never a separate C-ABI
 * name); no chat/IM content ever enters a report
 * (the redactor is the second line of defence, the
 * shells never logging chat is the first).
 *
 * FREEZE DELTA (recorded, NOT decided here — the
 * freeze is the C-ABI claim's job): +13 counted names
 * (capture, pending_count, pending_json,
 * restore_pending, flush, flush_state, endpoint_get,
 * endpoint_set, auto_send_get, auto_send_set, log_add,
 * log_tail_count, log_tail_line) -> freeze 178 -> 191
 * standalone / 188 -> 201 standing order,
 * PROPOSED-ONLY. The pure helper lp_diagnostics_redact
 * carries NO freeze count per this header's convention
 * (lp_mesh_lod_select_detail, lp_light_fade_visibility,
 * lp_texture_eviction_gpu_bytes likewise carry none).
 * The Director section's +14 (cycle 33) is the base
 * this delta builds on.
 * ================================================================== */

/* Diagnostics constants (core DiagnosticsReporter.kt /
 * LogBuffer.kt / BugReport.kt). */
#define LP_DIAGNOSTICS_SCHEMA 1
#define LP_DIAGNOSTICS_PLATFORM "linux"
#define LP_DIAGNOSTICS_LOG_CAPACITY 300
#define LP_DIAGNOSTICS_LOG_TAIL_LINES 200
#define LP_DIAGNOSTICS_TITLE_MAX 300
#define LP_DIAGNOSTICS_DETAIL_MAX 24000
#define LP_DIAGNOSTICS_FLUSH_TIMEOUT_MS 10000
/* The public ingest endpoint — a bare URL, no secret.
 * Overridable per shell in settings. NOT YET DEPLOYED
 * (Vercel team-scope 403, awaiting Joe's decision) —
 * see the section header. */
#define LP_DIAGNOSTICS_DEFAULT_ENDPOINT \
    "https://linkpoint-reports.vercel.app/report"
/* Auto-send default ON (Joe's order). */
#define LP_DIAGNOSTICS_AUTO_SEND_DEFAULT 1
/* Per-user data dir for bug-reports/ (XDG_DATA_HOME
 * default; the shell resolves it, never hard-codes
 * the home path). */
#define LP_DIAGNOSTICS_DATA_SUBDIR "linkpoint"
#define LP_DIAGNOSTICS_BUG_REPORTS_DIR "bug-reports"

/* LpBugReportKind — BugReportKind in the core (CRASH /
 * ERROR / MANUAL). */
typedef enum LpBugReportKind {
    LP_BUG_REPORT_CRASH = 0,
    LP_BUG_REPORT_ERROR = 1,
    LP_BUG_REPORT_MANUAL = 2
} LpBugReportKind;

/* LpLogLevel — the LpLog facade levels (i / w / e). */
typedef enum LpLogLevel {
    LP_LOG_INFO = 0,
    LP_LOG_WARNING = 1,
    LP_LOG_ERROR = 2
} LpLogLevel;

/* LpBugReport — the BugReport schema v1 mirror
 * (BugReport.kt). `schema` is always
 * LP_DIAGNOSTICS_SCHEMA (1); `platform` is always
 * "linux"; `kind` is an LpBugReportKind; `title` is
 * capped at LP_DIAGNOSTICS_TITLE_MAX chars and
 * `detail` at LP_DIAGNOSTICS_DETAIL_MAX chars (the
 * core truncates with .take() at capture). `logTail`
 * is NOT a field here — 200 lines do not belong in a
 * stack struct; the tail travels inside the JSON from
 * lp_diagnostics_pending_json, or line by line through
 * lp_diagnostics_log_tail_line. `context` likewise
 * travels as JSON (in capture's context_json argument
 * and in the pending JSON) — a small string map of
 * grid / region / avatar name, NEVER credentials. */
typedef struct LpBugReport {
    int32_t schema;
    char id[128];
    int64_t epoch_ms;
    char platform[16];
    char app_version[64];
    LpBugReportKind kind;
    char title[LP_DIAGNOSTICS_TITLE_MAX + 1];
    char detail[LP_DIAGNOSTICS_DETAIL_MAX + 1];
} LpBugReport;

/*
 * lp_diagnostics_capture — the DiagnosticsReporter.capture
 * verb (core DiagnosticsReporter.kt). SYNCHRONOUS and
 * non-suspending: safe to call from a signal handler or
 * std::terminate handler on a dying thread. Builds the
 * report from the log buffer (last 200 lines, redacted),
 * redacts title / detail / context, appends its JSON to
 * the pending queue, and writes the report id (NUL-
 * terminated, "<epochMs>-linux-<counter>-<6 hex>")
 * into `id_out`. `context_json` is a flat JSON object
 * of string pairs ({"grid": "...", "region": "...",
 * "avatar": "..."}) or NULL for none — never
 * credentials, never chat. Returns LP_OK on success,
 * LP_NOT_LINKED until the export lands,
 * LP_INVALID_ARGUMENT when kind is out of range, title
 * is NULL, or id_out / id_out_len is NULL / 0. The
 * shell persists the queue (bug-reports/<id>.json)
 * immediately after this returns — on the crash path,
 * before chaining to the default handler.
 */
LpStatus lp_diagnostics_capture(LpBugReportKind kind, const char* title,
                                const char* detail,
                                const char* context_json,
                                char* id_out, size_t id_out_len);

/*
 * lp_diagnostics_pending_count — the pending-queue size
 * (DiagnosticsReporter.pendingCount). Fills *count_out.
 * Returns LP_OK on success, LP_NOT_LINKED until the
 * export lands, LP_INVALID_ARGUMENT when count_out is
 * NULL. The stub echoes 0 and returns LP_NOT_LINKED.
 */
LpStatus lp_diagnostics_pending_count(int* count_out);

/*
 * lp_diagnostics_pending_json — one queued report as
 * JSON text (DiagnosticsReporter.pendingJson), oldest
 * first (index 0 is the oldest). Fills `out`
 * (NUL-terminated JSON — the BugReport schema v1
 * encoding, logTail included). Returns 0 on success,
 * non-zero when the buffer is too small, the index is
 * out of range, or until the export lands (the stub
 * returns 1).
 */
int lp_diagnostics_pending_json(int index, char* out, size_t out_len);

/*
 * lp_diagnostics_restore_pending — restore one
 * persisted report into the queue
 * (DiagnosticsReporter.restorePending, one text at a
 * time over the C ABI). Duplicates by id are skipped;
 * garbage (not JSON / no id) is skipped silently —
 * the core's restorePending behaviour, NOT an error.
 * Returns LP_OK on success, LP_NOT_LINKED until the
 * export lands, LP_INVALID_ARGUMENT when json is NULL.
 * The shell calls this for each bug-reports/<id>.json
 * file at launch, oldest first.
 */
LpStatus lp_diagnostics_restore_pending(const char* json);

/*
 * lp_diagnostics_flush — the DiagnosticsReporter.flush
 * verb. POSTs each queued report as JSON to the
 * endpoint, oldest first, dropping a report only on a
 * 2xx; any failure (network, 5xx) keeps it queued and
 * stops the flush. Fills *sent_out with how many were
 * sent this call. Returns LP_OK when the flush ran
 * (even if 0 were sent — a 0 with pending > 0 means the
 * endpoint is unreachable, not a success to hide),
 * LP_NOT_LINKED until the export lands,
 * LP_INVALID_ARGUMENT when sent_out is NULL. The
 * shell calls this on a background thread after any
 * capture, at launch, and after login — never on the
 * crash path past the file write. Until the Vercel
 * endpoint deploys, every flush attempt fails honestly
 * and the queue stays on-device.
 */
LpStatus lp_diagnostics_flush(int* sent_out);

/*
 * lp_diagnostics_flush_state — the flush bookkeeping
 * read (no send): total reports sent this process
 * lifetime and reports still pending. Fills both
 * outs. Returns LP_OK on success, LP_NOT_LINKED until
 * the export lands, LP_INVALID_ARGUMENT when either
 * out is NULL. The stub echoes 0 / 0 and returns
 * LP_NOT_LINKED.
 */
LpStatus lp_diagnostics_flush_state(int* sent_total_out,
                                    int* pending_out);

/*
 * lp_diagnostics_endpoint_get — the endpoint read
 * (DiagnosticsReporter.endpoint). Fills `out` with the
 * NUL-terminated URL (the default until the user
 * overrides it in settings). Returns 0 on success,
 * non-zero when the buffer is too small or until the
 * export lands. The stub echoes
 * LP_DIAGNOSTICS_DEFAULT_ENDPOINT and returns 1.
 */
int lp_diagnostics_endpoint_get(char* out, size_t out_len);

/*
 * lp_diagnostics_endpoint_set — the endpoint override
 * (settings). Stores the URL the shell's settings hold
 * (empty means "use the default"). Returns LP_OK on
 * success, LP_NOT_LINKED until the export lands,
 * LP_INVALID_ARGUMENT when url is NULL or empty. The
 * stub validates only and returns LP_NOT_LINKED — it
 * never stores the caller's value.
 */
LpStatus lp_diagnostics_endpoint_set(const char* url);

/*
 * lp_diagnostics_auto_send_get — the "Send bug reports
 * to Tinker automatically" toggle read. Fills
 * *auto_send_out with 1 (on) or 0 (off). Returns LP_OK
 * on success, LP_NOT_LINKED until the export lands,
 * LP_INVALID_ARGUMENT when auto_send_out is NULL. The
 * stub echoes LP_DIAGNOSTICS_AUTO_SEND_DEFAULT (1) and
 * returns LP_NOT_LINKED — the default is the value the
 * shell would have received, never a live setting.
 */
LpStatus lp_diagnostics_auto_send_get(int* auto_send_out);

/*
 * lp_diagnostics_auto_send_set — the auto-send toggle
 * write (settings). Returns LP_OK on success,
 * LP_NOT_LINKED until the export lands,
 * LP_INVALID_ARGUMENT when value is neither 0 nor 1.
 * The shell persists the toggle in XDG config itself;
 * the core only holds the live value.
 */
LpStatus lp_diagnostics_auto_send_set(int value);

/*
 * lp_diagnostics_log_add — the LpLog feed verb. Writes
 * one levelled line ("I/<tag>: <msg>" etc.) into the
 * core's 300-line ring buffer, which capture() reads
 * as the report's log tail. The shell ALSO mirrors the
 * line to its platform log file — the buffer is the
 * report's source, not a replacement for the on-disk
 * log (the Nov 30 lesson: render errors must reach
 * the log, and the log must reach Tinker). Returns
 * LP_OK on success, LP_NOT_LINKED until the export
 * lands, LP_INVALID_ARGUMENT when level is out of
 * range or tag / message is NULL.
 */
LpStatus lp_diagnostics_log_add(LpLogLevel level, const char* tag,
                                const char* message);

/*
 * lp_diagnostics_log_tail_count — how many lines the
 * buffer currently holds (LogBuffer.size, at most
 * LP_DIAGNOSTICS_LOG_CAPACITY). Fills *count_out.
 * Returns LP_OK on success, LP_NOT_LINKED until the
 * export lands, LP_INVALID_ARGUMENT when count_out is
 * NULL. The stub echoes 0 and returns LP_NOT_LINKED.
 */
LpStatus lp_diagnostics_log_tail_count(int* count_out);

/*
 * lp_diagnostics_log_tail_line — one buffered line,
 * oldest first (index 0 is the oldest of the tail;
 * LogBuffer.tail). Fills `out` (NUL-terminated).
 * Returns 0 on success, non-zero when the buffer is
 * too small, the index is out of range, or until the
 * export lands (the stub returns 1).
 */
int lp_diagnostics_log_tail_line(int index, char* out, size_t out_len);

/*
 * lp_diagnostics_redact — the ReportRedactor verb
 * (ReportRedactor.kt), a PURE function: no session, no
 * network, no freeze count. Strips password/token/
 * secret assignments, Authorization: headers, and SL
 * session-id / secure-session-id values (incl. the
 * quoted-value form `api_key "..."`), replacing the
 * secret with REDACTED and leaving the key and the
 * separator in place. Deliberately narrow: ordinary
 * log text and stack traces survive untouched. The
 * stub computes it FOR REAL — it is the one diagnostics
 * verb that needs no base link. Returns 0 on success,
 * 1 when in / out is NULL, out_len is 0, or the
 * redacted text does not fit. NEVER pass chat/IM
 * content through here expecting it to be cleaned —
 * chat never enters the buffer in the first place.
 */
int lp_diagnostics_redact(const char* in, char* out, size_t out_len);


/* ==================================================================
 * Layout packs + theme support (mirror cycle 35, Dec 1, 2026).
 *
 * Mirror target: layout packs + theme support, LANDED in
 * Kaleaon/Linkpoint-Android remote main 4c7ea6f7 (11:56 CST,
 * +2988/-312, 19 files): new theme/LayoutPacks.kt (216),
 * theme/ColorContrast.kt (149), ui/AppearancePicker.kt (416),
 * Theme.kt rework, Root.kt theme application (+1059/-39),
 * restyles of LoginScreen, MapScreen, MoreScreens,
 * PeopleScreens, WorldScreen, ChatScreen,
 * ErrorRecoveryComponents, TeleportCrystalHero/ModalSheet,
 * Prefs keys, MainActivity/ViewerHost wiring,
 * ThemeAndLayoutTest.kt. Read in full via the GitHub API
 * route this cycle (commit sha
 * 4c7ea6f73a94d781532fb3c6ffbe5cf1c49133b4).
 *
 * Catalogue authority is linkpoint-design, design §7
 * ("Geometry ⊥ colour"): 9 selectable layout packs
 * (Ink Terminal, LCARS Console, Metro Tiles, Frutiger Aero,
 * Art Deco, Press, Modern Glass, Material3, Cyberpunk) pair
 * orthogonally with the Ktheme palettes at runtime, with no
 * per-screen hex overrides; WCAG enforcement is automatic
 * (every semantic foreground token passes ensureMinContrast
 * against both bg and surf: >= 4.5:1 text, >= 3.0:1 chrome,
 * hue-preserving). Canonical pack ids + geometry profiles
 * are pinned here from linkpoint-design
 * docs/layout-variations.json (9 entries, read this cycle:
 * metro TILES/SHARP/COMFORTABLE, lcars SWEEP/PILLED/
 * COMPACT, frutiger_aero TABS/ROUNDED/COMFORTABLE,
 * art_deco RAIL/SHARP/COMPACT, terminal TABS/SHARP/
 * COMPACT, modern_glass TABS/ROUNDED/STANDARD,
 * material3 TABS/ROUNDED/STANDARD, cyberpunk RAIL/SHARP/
 * COMPACT, press TABS/SHARP/COMFORTABLE).
 *
 * ANDROID PARITY GAP, recorded not faked: the Android
 * trunk implements only 6 of the 9 packs, under renamed
 * keys — polished (= modern_glass), terminal, lcars,
 * metro, rule_rail (= art_deco), press — and its
 * LayoutPacks.kt / ThemeAndLayoutTest.kt assert 6 packs
 * and 24 palettes (144 combinations). The three design
 * packs Android has NOT landed — frutiger_aero,
 * material3, cyberpunk — are in this contract with their
 * design-canonical identity (nav model, corner profile,
 * density, fonts) but with geometry_pinned == 0 and
 * LP_THEME_VALUE_UNPINNED in every geometry field the
 * design doc does not pin (frutiger_aero pins only its
 * corner endpoints, 12/18 dp, from "12-18px curved
 * corners"). No shell may present them as landed, and
 * no geometry value for them is invented here.
 *
 * PALETTE COUNT, corrected this cycle: the brief's "37
 * colour packs" is the Ktheme REGISTRY count (37 JSON
 * files under Ktheme/themes/examples/), but the Android
 * trunk ships 24 palettes (Palettes.kt, ported from
 * src/theme/palettes.js; ThemeAndLayoutTest asserts 24
 * with unique keys and 23 tokens each). This contract
 * pins the 24 trunk-shipped palettes and their token
 * values verbatim (mechanically transcribed from
 * Palettes.kt at 4c7ea6f7 — never hand-typed). The 13
 * registry packs the trunk has not ported arrive via the
 * Ktheme sync pipeline (design §7), never invented
 * here. Verified combinations are therefore 9 x 24 =
 * 216; 333 (= 9 x 37) is the registry-wide figure, not
 * the shipped figure.
 *
 * Android key mapping (for cross-platform readers):
 * polished -> modern_glass, rule_rail -> art_deco.
 * Defaults: layout modern_glass (Android Prefs default
 * "polished"), palette ink (Android Prefs default
 * "ink"). Prefs keys are "layout" / "palette" (Prefs.kt).
 *
 * Linux piece (this section): the C ABI contract +
 * parameters + harness, in Linux parameters (resizable
 * desktop window, keyboard-first Tab/Enter/Esc, XDG
 * config ~/.config/linkpoint/ —
 * docs/LAYOUT-THEME-PARAMETERS.md). The Qt 6 shell
 * applies the selected pack + palette to every screen
 * (login first — the login screen is the first surface
 * a new user sees — then chat, world, map, people,
 * settings), offers the picker in Settings/Appearance,
 * and persists the selection in a per-install
 * theme.json v1 file under ~/.config/linkpoint/
 * (keys "layout" / "palette", the same key names as
 * Android Prefs). No file-write C symbol: the shell
 * owns the file; the session verbs below are the
 * selection surface.
 *
 * DECISIONS (D-L-THEME-*):
 *   D-L-THEME-1: catalogue ids are design-canonical
 *     (layout-variations.json); Android's renamed keys
 *     map onto them and never leak into this header.
 *   D-L-THEME-2: unknown layout/palette key falls back
 *     at READ time (modern_glass / ink), exactly as
 *     Android LayoutPacks.byKey / Palettes.byKey;
 *     setters accept any non-empty key (forward-
 *     compatible with packs the base adds later) and
 *     reject NULL/empty with LP_INVALID_ARGUMENT.
 *   D-L-THEME-3: the contrast math (relative luminance,
 *     contrast ratio, blend, ensureMinContrast,
 *     ensureMinContrastAgainstBoth, bestOnColor) is
 *     PURE and the stub computes it FOR REAL, ported
 *     from ColorContrast.kt: WCAG 2.1 linearisation
 *     (threshold 0.04045, exponent 2.4), 16-step binary
 *     search toward white/black, prefer-light threshold
 *     0.35 on background luminance, fallback to the
 *     maximum-contrast extreme (white vs black).
 *     Luminance/ratio are double; lerp/blend are float,
 *     matching Kotlin Float/Double exactly.
 *   D-L-THEME-4: NO Material 3 ColorScheme builder
 *     symbol. Qt has no M3; the 32-slot mapping of
 *     Theme.kt buildLinkpointColorScheme /
 *     buildLinkpointExtraColors is specified for Qt in
 *     docs/LAYOUT-THEME-PARAMETERS.md (QPalette roles +
 *     extra tokens), its blend fractions pinned as
 *     constants below so the Qt shell reproduces it
 *     exactly, and the harness replays the builder as a
 *     labelled local model over all 216 combinations.
 *   D-L-THEME-5: palette token values are DATA the base
 *     supplies (23 tokens x 24 palettes); the stub
 *     carries the trunk table verbatim. Token keys are
 *     the test's required list (bg, surf, surf2, ink,
 *     ink2, pri, onpri, priC, onpriC, sec, onsec, sec2,
 *     bdg, onbdg, info, outv, ok, err, warn, sky1,
 *     sky2, gnd, gnd2).
 *   D-L-THEME-6: LCARS void is STRUCTURAL (design §7:
 *     "real split-frame geometry on a pure-black void —
 *     never as recoloured cards"): under a void pack the
 *     background is pure black (0xFF000000), surf
 *     0xFF0E0E14, surf2 0xFF1A1A24, a light palette's ink
 *     is overridden to 0xFFF4F6FA / ink2 to 0xFFC2C9D6,
 *     and isLight is forced false regardless of palette
 *     polarity (Theme.kt forceVoid rules).
 *   D-L-THEME-7: test thresholds 4.45 (text) / 2.95
 *     (chrome) are Android ThemeAndLayoutTest's float
 *     tolerance, NOT a weaker rule — enforcement stays
 *     4.5 / 3.0 and the harness asserts the matrix at
 *     the test thresholds, matching Android exactly.
 *   D-L-THEME-8: palette families partition the 24
 *     (PaletteDef.family(), LayoutPacks.kt): light ->
 *     DAYLIGHT; ink/metro/noir/aurora/slatec ->
 *     TERMINAL_NEON; lcars/amber/crimson/slateg ->
 *     CONSOLE_AMBER; the other 10 -> METAL_JEWEL.
 *
 * DELIBERATELY NOT DECLARED: no M3 ColorScheme builder
 * (D-L-THEME-4); no Shapes/Typography builder (Qt
 * shapes/typography are shell-side: corner radii map to
 * QSS border-radius, fonts to QFontDatabase — the
 * params doc specifies the mapping, the C side carries
 * the dp values only); no AppearancePicker UI symbol
 * (picker is Qt shell code); no per-screen restyle
 * symbol (screens consume the resolved tokens through
 * the shell's theme object); no Filament/sky token
 * symbol (sky1/sky2/gnd/gnd2 ride as palette tokens
 * for the renderer to read — no new symbol); no
 * debug-intent symbol (Android's debug intents are
 * Android-only); no community/registry palette symbol
 * (D-L-THEME-5).
 *
 * FREEZE DELTA (recorded, NOT decided here — the
 * freeze is the C-ABI claim's job): +6 counted names
 * (layout_get, layout_set, palette_get, palette_set,
 * selection_json, reset_defaults) -> freeze 191 -> 197
 * standalone / 201 -> 207 standing order,
 * PROPOSED-ONLY. The 16 pure helpers below
 * (relative_luminance, contrast_ratio, blend,
 * ensure_min_contrast, ensure_min_contrast_against_both,
 * best_on_color, layout_count, layout_by_index,
 * layout_by_key, palette_count, palette_by_index,
 * palette_by_key, palette_token, token_count,
 * token_key, palette_family) carry NO freeze count per
 * this header's convention (lp_mesh_lod_select_detail,
 * lp_light_fade_visibility, lp_texture_eviction_gpu_bytes,
 * lp_diagnostics_redact likewise carry none). The
 * diagnostics section's +13 (cycle 34) is the base
 * this delta builds on.
 * ================================================================== */

/* ---- Layout packs + theme support: constants -------------------- */

/* Catalogue sizes: 9 design packs x 24 trunk palettes = 216
 * verified combinations (D-L-THEME-5). */
#define LP_THEME_LAYOUT_PACK_COUNT 9
#define LP_THEME_PALETTE_COUNT     24
#define LP_THEME_COMBINATION_COUNT 216
#define LP_THEME_TOKEN_COUNT       23

/* WCAG 2.1 enforcement (design §7) and the Android test's
 * float tolerance (D-L-THEME-7). */
#define LP_THEME_WCAG_AA_TEXT    4.5
#define LP_THEME_WCAG_AA_CHROME  3.0
#define LP_THEME_TEST_TEXT_MIN   4.45
#define LP_THEME_TEST_CHROME_MIN 2.95

/* ColorContrast.kt search: 16 binary-search steps toward
 * white/black; prefer-light when background luminance < 0.35. */
#define LP_THEME_CONTRAST_SEARCH_STEPS 16
#define LP_THEME_PREFER_LIGHT_LUM_MAX  0.35

/* Defaults (Android Prefs defaults, mapped to design keys). */
#define LP_THEME_DEFAULT_LAYOUT  "modern_glass"
#define LP_THEME_DEFAULT_PALETTE "ink"

/* Persistence keys — the same key names Android Prefs uses
 * ("layout" / "palette"); the Linux file is theme.json v1
 * under ~/.config/linkpoint/ (D-L-THEME-6). */
#define LP_THEME_PREFS_LAYOUT_KEY  "layout"
#define LP_THEME_PREFS_PALETTE_KEY "palette"
#define LP_THEME_CONFIG_FILENAME   "theme.json"
#define LP_THEME_CONFIG_VERSION    1

/* LCARS void colours (Theme.kt forceVoid overrides,
 * D-L-THEME-6). */
#define LP_THEME_VOID_BG   0xFF000000u
#define LP_THEME_VOID_SURF 0xFF0E0E14u
#define LP_THEME_VOID_SURF2 0xFF1A1A24u
#define LP_THEME_VOID_INK  0xFFF4F6FAu
#define LP_THEME_VOID_INK2 0xFFC2C9D6u

/* buildLinkpointColorScheme blend fractions (Theme.kt),
 * pinned so the Qt shell reproduces the builder exactly
 * (D-L-THEME-4). */
#define LP_THEME_BLEND_PRIC_VOID         0.72f
#define LP_THEME_BLEND_SEC_CONT_LIGHT    0.76f
#define LP_THEME_BLEND_SEC_CONT_DARK     0.65f
#define LP_THEME_BLEND_TERT_CONT_LIGHT   0.78f
#define LP_THEME_BLEND_TERT_CONT_DARK    0.68f
#define LP_THEME_BLEND_ERR_CONT_LIGHT    0.84f
#define LP_THEME_BLEND_ERR_CONT_DARK     0.72f
#define LP_THEME_BLEND_OUTV_VOID         0.55f
#define LP_THEME_BLEND_SURF_LOW          0.55f
#define LP_THEME_BLEND_SURF_HIGHEST_LIGHT 0.08f
#define LP_THEME_BLEND_SURF_HIGHEST_DARK  0.10f
#define LP_THEME_BLEND_SURF_DIM_LIGHT    0.06f

/* Sentinel for an unpinned geometry value (D-L-THEME-1):
 * a pack with geometry_pinned == 0 carries this in every
 * geometry field the design doc does not pin. The shell
 * must never render a radius/spacing/tracking from it. */
#define LP_THEME_VALUE_UNPINNED (-1.0f)

/* ---- Layout packs + theme support: enums ----------------------- */

/* Design nav models (layout-variations.json navModel). */
typedef enum LpLayoutNavModel {
    LP_NAV_MODEL_TABS = 0,
    LP_NAV_MODEL_RAIL = 1,
    LP_NAV_MODEL_TILES = 2,
    LP_NAV_MODEL_SWEEP = 3
} LpLayoutNavModel;

/* Design corner profiles (layout-variations.json cornerProfile). */
typedef enum LpLayoutCornerProfile {
    LP_CORNER_SHARP = 0,
    LP_CORNER_ROUNDED = 1,
    LP_CORNER_PILLED = 2
} LpLayoutCornerProfile;

/* Design density profiles (layout-variations.json densityProfile). */
typedef enum LpLayoutDensity {
    LP_DENSITY_COMPACT = 0,
    LP_DENSITY_STANDARD = 1,
    LP_DENSITY_COMFORTABLE = 2
} LpLayoutDensity;

/* Android NavChrome (LayoutPacks.kt) — the navigation chrome
 * a landed pack expresses; NONE means no landed shell has
 * pinned chrome for this pack yet (the 3 unlanded packs). */
typedef enum LpLayoutNavChrome {
    LP_NAV_CHROME_NONE = 0,
    LP_NAV_CHROME_BOTTOM_DOCK = 1,
    LP_NAV_CHROME_BOTTOM_TERMINAL = 2,
    LP_NAV_CHROME_LCARS_SPLIT_FRAME = 3,
    LP_NAV_CHROME_TOP_PIVOT = 4,
    LP_NAV_CHROME_LEFT_RAIL = 5,
    LP_NAV_CHROME_BOTTOM_EDITORIAL = 6
} LpLayoutNavChrome;

/* Font class of a pack's display/body font (Android's
 * FontFamily.SansSerif / Serif / Monospace classes). */
typedef enum LpThemeFontClass {
    LP_FONT_SANS = 0,
    LP_FONT_SERIF = 1,
    LP_FONT_MONO = 2
} LpThemeFontClass;

/* Headline weight rule (LayoutPacks.typographyFor):
 * TOP_PIVOT -> LIGHT; LCARS_SPLIT_FRAME and
 * BOTTOM_TERMINAL -> BOLD; everything else -> SEMIBOLD. */
typedef enum LpThemeHeadlineWeight {
    LP_HEADLINE_LIGHT = 0,
    LP_HEADLINE_SEMIBOLD = 1,
    LP_HEADLINE_BOLD = 2
} LpThemeHeadlineWeight;

/* Palette families (PaletteDef.family(), LayoutPacks.kt;
 * D-L-THEME-8). */
typedef enum LpPaletteFamily {
    LP_PALETTE_FAMILY_ALL = 0,
    LP_PALETTE_FAMILY_TERMINAL_NEON = 1,
    LP_PALETTE_FAMILY_CONSOLE_AMBER = 2,
    LP_PALETTE_FAMILY_METAL_JEWEL = 3,
    LP_PALETTE_FAMILY_DAYLIGHT = 4
} LpPaletteFamily;

/* ---- Layout packs + theme support: structs --------------------- */

/* One layout pack: design-canonical identity + geometry.
 * `key` is the design id (layout-variations.json); `name`
 * the design name. `display_font` / `body_font` are the
 * design font stacks' first family (e.g. "Antonio",
 * "Nunito Sans", "Jost", "JetBrains Mono", "Segoe UI",
 * "SF Pro", "Roboto", "Source Serif 4"); the Qt shell
 * resolves them through QFontDatabase with the *_font_class
 * as fallback. Corner radii / border / spacing / tracking
 * are dp (Android values, LayoutPacks.kt) for the 6 landed
 * packs; for the 3 unlanded packs they are
 * LP_THEME_VALUE_UNPINNED and geometry_pinned == 0
 * (D-L-THEME-1). `uppercase_headers` and
 * `use_void_background` are structural, pinned for all 9
 * (void is LCARS-only, design §7). */
typedef struct LpLayoutPack {
    char key[32];
    char name[64];
    LpLayoutNavModel nav_model;
    LpLayoutCornerProfile corner_profile;
    LpLayoutDensity density;
    LpLayoutNavChrome nav_chrome;
    LpThemeFontClass display_font_class;
    LpThemeFontClass body_font_class;
    char display_font[64];
    char body_font[64];
    float corner_small_dp;
    float corner_medium_dp;
    float corner_large_dp;
    float border_width_dp;
    int32_t use_void_background;
    int32_t uppercase_headers;
    float spacing_unit_dp;
    float header_letter_spacing;
    LpThemeHeadlineWeight headline_weight;
    int32_t geometry_pinned;
} LpLayoutPack;

/* One colour palette: the trunk-shipped Ktheme pack
 * (Palettes.kt). `note` is the trunk's provenance note
 * (e.g. "ink-terminal-modern, phosphor green on
 * near-black"). Token values travel through
 * lp_theme_palette_token, not this struct. */
typedef struct LpPaletteDef {
    char key[32];
    char name[64];
    int32_t light;
    LpPaletteFamily family;
    char note[128];
} LpPaletteDef;

/* ---- Layout packs + theme support: pure contrast helpers ------- */
/* All PURE (D-L-THEME-3): no session, no freeze count. Colours
 * are 0xAARRGGBB; alpha is ignored (treated opaque), matching
 * ColorContrast.kt's copy(alpha = 1f). Return 0 on success,
 * 1 when an out pointer is NULL (or a ratio is out of range
 * for the blend fraction — blend clamps the fraction to
 * [0, 1] instead, per lerp's coerceIn). */

/*
 * lp_theme_relative_luminance — WCAG 2.1 relative luminance
 * (0.0 black .. 1.0 white), ColorContrast.relativeLuminance.
 */
int lp_theme_relative_luminance(uint32_t argb, double* luminance_out);

/*
 * lp_theme_contrast_ratio — WCAG contrast ratio in [1.0, 21.0]
 * between two opaque colours, ColorContrast.contrastRatio.
 */
int lp_theme_contrast_ratio(uint32_t a, uint32_t b, double* ratio_out);

/*
 * lp_theme_blend — blend `a` toward `b` by `fraction` in
 * [0, 1] (clamped), alpha forced opaque,
 * ColorContrast.blend.
 */
int lp_theme_blend(uint32_t a, uint32_t b, float fraction, uint32_t* out);

/*
 * lp_theme_ensure_min_contrast — adjust `fg` in lightness
 * (blending toward white or black to preserve hue) until
 * its contrast against `bg` is at least `min_ratio`
 * (default LP_THEME_WCAG_AA_TEXT). Returns `fg` untouched
 * when it already meets the ratio; when neither direction
 * reaches it (e.g. mid-grey bg), returns the
 * maximum-contrast extreme (white or black).
 * ColorContrast.ensureMinContrast.
 */
int lp_theme_ensure_min_contrast(uint32_t fg, uint32_t bg,
                                 double min_ratio, uint32_t* out);

/*
 * lp_theme_ensure_min_contrast_against_both — adjust `fg`
 * so it meets `min_ratio` against BOTH `bg1` and `bg2`
 * (screen `bg` and elevated `surf`), preserving hue where
 * possible. ColorContrast.ensureMinContrastAgainstBoth.
 */
int lp_theme_ensure_min_contrast_against_both(uint32_t fg, uint32_t bg1,
                                              uint32_t bg2, double min_ratio,
                                              uint32_t* out);

/*
 * lp_theme_best_on_color — pick the best legible foreground
 * on `container`: keep `preferred` when it meets
 * `min_ratio`, otherwise try `alternate` (when
 * `has_alternate` is non-zero), otherwise adjust
 * `preferred` via lp_theme_ensure_min_contrast.
 * ColorContrast.bestOnColor.
 */
int lp_theme_best_on_color(uint32_t container, uint32_t preferred,
                           uint32_t alternate, int has_alternate,
                           double min_ratio, uint32_t* out);

/* ---- Layout packs + theme support: pure catalogue lookups ------ */
/* All PURE (no session, no freeze count). The catalogue is
 * DATA the base supplies; the stub carries the trunk tables
 * verbatim (D-L-THEME-5). by_key falls back to the default
 * on an unknown key (D-L-THEME-2) and still returns 0;
 * NULL key / NULL out returns 1. */

/*
 * lp_theme_layout_count — number of layout packs
 * (LP_THEME_LAYOUT_PACK_COUNT, 9).
 */
int lp_theme_layout_count(int* count_out);

/*
 * lp_theme_layout_by_index — the pack at `index`
 * (0 .. LP_THEME_LAYOUT_PACK_COUNT - 1, design order:
 * metro, lcars, frutiger_aero, art_deco, terminal,
 * modern_glass, material3, cyberpunk, press). Out of
 * range returns 1.
 */
int lp_theme_layout_by_index(int index, LpLayoutPack* out);

/*
 * lp_theme_layout_by_key — the pack for `key`, or the
 * DEFAULT pack (modern_glass) when the key is unknown.
 */
int lp_theme_layout_by_key(const char* key, LpLayoutPack* out);

/*
 * lp_theme_palette_count — number of palettes
 * (LP_THEME_PALETTE_COUNT, 24).
 */
int lp_theme_palette_count(int* count_out);

/*
 * lp_theme_palette_by_index — the palette at `index`
 * (0 .. LP_THEME_PALETTE_COUNT - 1, trunk order: ink,
 * lcars, metro, aero, navy, paper, deco, noir, emerald,
 * amber, crimson, nouveau, aurora, burgundy, calm,
 * charcoal, deep, forest, rose, royalb, royals, slatec,
 * slateg, solarpunk). Out of range returns 1.
 */
int lp_theme_palette_by_index(int index, LpPaletteDef* out);

/*
 * lp_theme_palette_by_key — the palette for `key`, or the
 * FIRST palette (ink) when the key is unknown.
 */
int lp_theme_palette_by_key(const char* key, LpPaletteDef* out);

/*
 * lp_theme_palette_token — the ARGB value of `token_key`
 * in palette `palette_key` (23 token keys, D-L-THEME-5).
 * An unknown palette falls back to ink (D-L-THEME-2);
 * an unknown token key returns 1.
 */
int lp_theme_palette_token(const char* palette_key, const char* token_key,
                           uint32_t* argb_out);

/*
 * lp_theme_token_count — number of token keys
 * (LP_THEME_TOKEN_COUNT, 23).
 */
int lp_theme_token_count(int* count_out);

/*
 * lp_theme_token_key — the token key at `index`
 * (0 .. LP_THEME_TOKEN_COUNT - 1, in the test's
 * required-token order: bg, surf, surf2, ink, ink2,
 * pri, onpri, priC, onpriC, sec, onsec, sec2, bdg,
 * onbdg, info, outv, ok, err, warn, sky1, sky2, gnd,
 * gnd2). Out of range / short buffer returns 1.
 */
int lp_theme_token_key(int index, char* out, size_t out_len);

/*
 * lp_theme_palette_family — the family of `palette_key`
 * (D-L-THEME-8). An unknown key falls back to ink's
 * family (TERMINAL_NEON).
 */
int lp_theme_palette_family(const char* palette_key,
                            LpPaletteFamily* family_out);

/* ---- Layout packs + theme support: session selection ----------- */
/* COUNTED verbs (freeze +6, PROPOSED-ONLY). The getters echo
 * the viewer defaults and return LP_NOT_LINKED until the
 * export lands; the setters validate (NULL/empty key ->
 * LP_INVALID_ARGUMENT) and return LP_NOT_LINKED. The
 * selection is per-install (theme.json v1), not
 * per-account — it is the shell's look, and it applies
 * before login (the login screen is themed too). */

/*
 * lp_theme_layout_get — the selected layout key (echoes
 * LP_THEME_DEFAULT_LAYOUT, "modern_glass", until the
 * export lands). Returns LP_NOT_LINKED.
 */
LpStatus lp_theme_layout_get(char* out, size_t out_len);

/*
 * lp_theme_layout_set — select a layout pack by key
 * (D-L-THEME-2: any non-empty key is accepted; lookup
 * falls back at read time). Returns LP_NOT_LINKED until
 * the export lands.
 */
LpStatus lp_theme_layout_set(const char* key);

/*
 * lp_theme_palette_get — the selected palette key (echoes
 * LP_THEME_DEFAULT_PALETTE, "ink", until the export
 * lands). Returns LP_NOT_LINKED.
 */
LpStatus lp_theme_palette_get(char* out, size_t out_len);

/*
 * lp_theme_palette_set — select a palette by key
 * (D-L-THEME-2). Returns LP_NOT_LINKED until the export
 * lands.
 */
LpStatus lp_theme_palette_set(const char* key);

/*
 * lp_theme_selection_json — the combined selection as
 * JSON: {"layout": "<key>", "palette": "<key>"}
 * (canonical getter shape, per consolidation audit C6).
 * Echoes the defaults and returns 1 until the export
 * lands (the endpoint_get echo convention).
 */
int lp_theme_selection_json(char* out, size_t out_len);

/*
 * lp_theme_reset_defaults — reset the selection to
 * modern_glass + ink. Returns LP_NOT_LINKED until the
 * export lands.
 */
LpStatus lp_theme_reset_defaults(void);

/* ---- HUD attachments (HUD contract, Dec 1, 2026) ----------------- */
/*
 * Contract for the shared HUD surface, per the normative
 * cross-platform contract
 *   ~/workspace/goals/linkpoint-viewer-new-version-continual-
 *     development/hidden_files/HUD-CONTRACT.md
 * (Lumiya behaviour, modernized; where Lumiya and the desktop
 * viewer disagree, Lumiya wins — contract §8). Sources pinned
 * by that contract (read-only, do not modify base-seed):
 *   linkpoint-base core/scene/Attachments.kt — the 56-point
 *     AttachmentPoint table, isHud, hudAttachments() /
 *     worldAttachments() (shells consume the base table; no
 *     shell re-declares its own point table)
 *   linkpoint-base core/net/Messages.kt — ObjectGrab (Low 117)
 *     / ObjectGrabUpdate (Low 118) / ObjectDeGrab (Low 119)
 *     builders with SurfaceInfo
 *   Lumiya DrawableHUD / DrawableAvatar / handleHUDTouch, via
 *     the Android parity report Phase 1.
 *
 * THE MODEL (contract §§1-7, condensed — the contract wins on
 * any conflict):
 *   - HUD points are ids 31-38, joint mScreen, group 9:
 *     31 Center 2, 32 Top Right, 33 Top, 34 Top Left,
 *     35 Center, 36 Bottom Left, 37 Bottom, 38 Bottom Right.
 *     The point arrives per object in the ObjectUpdate State
 *     byte, NIBBLE-SWAPPED (lp_hud_decode_point). The point
 *     lives on the linkset ROOT only.
 *   - HUD joints exist ONLY for the local agent: other
 *     avatars' HUD attachments are never built, never
 *     rendered, never pickable. Every worn listing below is
 *     the OWN avatar's only.
 *   - Worn-HUD vs world separation happens at scene
 *     ingestion: HUD objects render ONLY in the overlay
 *     pass, world attachments only in the world pass. An
 *     unselected worn HUD renders NOWHERE.
 *   - ONE displayed HUD (contract §3): worn HUDs whose name
 *     starts with '#' are hidden from the selection list.
 *     Selecting a HUD RESETS pan offsets to 0 and scale to
 *     1.0. Zoom clamp [0.4, 1.9]. Detaching the displayed
 *     HUD clears the selection.
 *   - The attach point does NOT position the drawn HUD
 *     (contract §4, deliberate): the displayed HUD is fitted
 *     and centred (§5) regardless of its point. The point's
 *     roles are classification and touch conversion (§6).
 *   - "Show HUD Attachments" (contract §7): default ON;
 *     when OFF no overlay pass runs and no HUD hit-testing
 *     occurs — taps pass to the world untouched.
 *
 * FREEZE DELTA (recorded, NOT decided here — the freeze is
 * the C-ABI claim's job): +9 counted names (worn_count,
 * worn_at, displayed_get, displayed_select, display_state_get,
 * display_set_view, show_get, show_set, touch_send)
 * -> freeze 197 -> 206 standalone / 207 -> 216 standing
 * order, PROPOSED-ONLY. The pure helpers below carry NO
 * freeze count per this header's convention.
 *
 * Deliberately NOT declared:
 *   - No point-table symbol: the 56-point table is base
 *     Attachments.kt data; only the 8 HUD points' defaults
 *     (contract §1) are pinned here, as a pure helper.
 *   - No render / overlay-pass symbol: the overlay pass is
 *     shell-side Filament work (docs/HUD-PARAMETERS.md).
 *   - No per-face picking symbol: picking is shell-side ray
 *     work against the HUD linkset; its RESULT enters here
 *     through LpHudPick (lp_hud_touch_send).
 *   - No HUD particles / hover text / MOAP / edit-mode /
 *     RLVa-lock symbol (contract §9: not modelled).
 *
 * STATUS (Dec 1, 2026): same as every other surface — the
 * base does NOT yet export these symbols, and the base-side
 * Hud.kt home (contract §10) is OWED while base-seed carries
 * an in-flight U-67 claim. These declarations are the TARGET
 * CONTRACT; the shell implements §§5/6 math locally this
 * round via the pure helpers, pinned to the contract vectors.
 */

/* HUD attachment point ids (contract §1). */
#define LP_HUD_POINT_MIN 31
#define LP_HUD_POINT_MAX 38
#define LP_HUD_POINT_CENTER_2    31
#define LP_HUD_POINT_TOP_RIGHT   32
#define LP_HUD_POINT_TOP         33
#define LP_HUD_POINT_TOP_LEFT    34
#define LP_HUD_POINT_CENTER      35
#define LP_HUD_POINT_BOTTOM_LEFT 36
#define LP_HUD_POINT_BOTTOM      37
#define LP_HUD_POINT_BOTTOM_RIGHT 38

/* Zoom clamp for the displayed HUD (contract §3; borrowed
 * from React-Linkpoint hud.ts, the one constant Lumiya's
 * read paths do not pin). */
#define LP_HUD_SCALE_MIN 0.4f
#define LP_HUD_SCALE_MAX 1.9f
#define LP_HUD_SCALE_DEFAULT 1.0f

/* One worn HUD of the OWN avatar (lp_hud_worn_at).
 * name_hidden is 1 when the name starts with '#' — such
 * HUDs are worn and separable, but hidden from the
 * selection list (contract §3). */
typedef struct LpHudWornEntry {
    int64_t local_id;   /* linkset root local id */
    int32_t point;      /* decoded point, 31..38 */
    char name[128];     /* object name, verbatim */
    int32_t name_hidden; /* 1 = '#'-prefixed */
} LpHudWornEntry;

/* The displayed-HUD selection state (contract §3).
 * displayed_local_id is 0 when no HUD is displayed.
 * offset_x feeds local Y and offset_y feeds local Z in
 * the §5 fit translate (Lumiya's naming, kept verbatim). */
typedef struct LpHudDisplayState {
    int64_t displayed_local_id;
    float offset_x;
    float offset_y;
    float scale;        /* user scale, clamped [0.4, 1.9] */
} LpHudDisplayState;

/* The §5 fit result for one displayed linkset. `size` is
 * max(extentY, extentZ); `s` is userScale / size, applied
 * to y and z ONLY (x / depth is NOT scaled); translate is
 * (-minPos.x, -centreY + offsetX, -centreZ + offsetY),
 * applied after the scale. When size <= 0.001 the fit is
 * the identity (s = userScale, translate still centres). */
typedef struct LpHudFit {
    float size;
    float s;
    float centre_y;
    float centre_z;
    float translate[3];
} LpHudFit;

/* One per-face pick result against the HUD linkset, in HUD
 * space (contract §6): nearest hit wins. A touch without
 * face + ST is a contract violation, not a simplification. */
typedef struct LpHudPick {
    int64_t local_id;   /* picked prim's object local id */
    int32_t face_index;
    float uv[2];        /* UVCoord (u, v) */
    float st[2];        /* STCoord (s, t), TE-transformed */
} LpHudPick;

/* The ObjectGrab SurfaceInfo the touch produces (contract
 * §6; base Messages.kt SurfaceInfo): Position = (0, hx, hy),
 * UVCoord = (u, v, 0), STCoord = (s, t, 0), Normal and
 * Binormal zero, GrabOffset (0,0,0) on the message itself. */
typedef struct LpHudSurfaceInfo {
    int32_t face_index;
    float position[3];
    float uv_coord[3];
    float st_coord[3];
    float normal[3];
    float binormal[3];
} LpHudSurfaceInfo;

/* ---- HUD: pure helpers (no session, no freeze count) ----------- */
/* All PURE: computed by the stub for real. Return 0 on
 * success, 1 on a NULL out pointer / out-of-domain input,
 * except where the signature cannot fail. */

/*
 * lp_hud_decode_point — decode the attachment point from
 * the ObjectUpdate State byte, nibble-swapped (contract
 * §1): point = ((state & 0xF0) >> 4) | ((state & 0x0F) << 4).
 * Verified pairs: 31 <-> 0xF1, 35 <-> 0x32, 38 <-> 0x62,
 * 55 <-> 0x73. 0 stays 0. Pure arithmetic; cannot fail.
 */
int lp_hud_decode_point(uint8_t state);

/*
 * lp_hud_is_hud_point — 1 when `point` is a HUD point
 * (31..38), 0 otherwise. Pure; cannot fail.
 */
int lp_hud_is_hud_point(int32_t point);

/*
 * lp_hud_point_default — the contract §1 default position
 * (SL coords: x depth-out, y horizontal +y = left, z
 * vertical) and name of a HUD point: 31 (0,0,0) "Center 2",
 * 32 (0,-0.5,+0.5) "Top Right", 33 (0,0,+0.5) "Top",
 * 34 (0,+0.5,+0.5) "Top Left", 35 (0,0,0) "Center",
 * 36 (0,+0.5,-0.5) "Bottom Left", 37 (0,0,-0.5) "Bottom",
 * 38 (0,-0.5,-0.5) "Bottom Right". name_out may be NULL.
 * Returns 1 for a non-HUD point (the other 48 points'
 * defaults are base-table data, not pinned here).
 */
int lp_hud_point_default(int32_t point, float out_xyz[3],
                         char* name_out, size_t name_out_len);

/*
 * lp_hud_clamp_scale — clamp a user zoom factor to
 * [LP_HUD_SCALE_MIN, LP_HUD_SCALE_MAX] = [0.4, 1.9]
 * (contract §3). Pure; cannot fail.
 */
float lp_hud_clamp_scale(float scale);

/*
 * lp_hud_name_listed — 1 when a worn HUD with this name
 * appears in the selection list, 0 when it is hidden
 * ('#'-prefixed, contract §3) or the name is NULL / empty.
 * Pure; cannot fail.
 */
int lp_hud_name_listed(const char* name);

/*
 * lp_hud_fit — the §5 fit / normalization math (Lumiya
 * DrawableHUD) over a linkset's accumulated bounds
 * (LpAabb, SL coords): size = max(extentY, extentZ);
 * s = userScale / size on y/z only, x unscaled; translate
 * (-minPos.x, -centreY + offsetX, -centreZ + offsetY)
 * after the scale. userScale is clamped to [0.4, 1.9]
 * first. Contract vector: bounds y in [-0.25, +0.25],
 * z in [-0.5, +0.5] -> size 1.0, s = userScale; at
 * userScale 1.0 and zero offsets the centre lands at
 * screen (0, 0) under lp_hud_axis_map.
 */
int lp_hud_fit(const LpAabb* bounds, float user_scale,
               float offset_x, float offset_y, LpHudFit* out);

/*
 * lp_hud_axis_map — the §4 screen axis map, SL (x, y, z)
 * -> screen (-y, z, -x): screen-right = -SL y, screen-up
 * = +SL z, depth = -SL x. Proper rotation, determinant
 * +1, no mirror. Pure; cannot fail (NULL out is a no-op).
 */
void lp_hud_axis_map(float x, float y, float z, float out[3]);

/*
 * lp_hud_aspect — the §4 orthographic aspect, viewport
 * width / height. The projection is x in [-aspect,
 * +aspect], y in [-1, +1], depth in [-1, +1]. Returns
 * 0.0f for a non-positive height. Pure; cannot fail.
 */
float lp_hud_aspect(float viewport_w, float viewport_h);

/*
 * lp_hud_touch_convert — the §6 touch conversion (Lumiya
 * handleHUDTouch, quirk kept verbatim):
 *   hx = point_y + (viewportW/2 - touchX) / viewportW
 *   hy = point_z + (viewportW/2 - touchY) / viewportW
 * The viewport WIDTH normalizes BOTH axes, including the
 * vertical one — do not "fix" this to height. point_y /
 * point_z are the worn point's §1 default position
 * components. Worked examples (contract §6): point 35,
 * viewport 1080x1920, centre tap (540, 960) -> hx = 0,
 * hy = -0.3889; point 32, tap (0, 0) -> hx = 0.0, hy = 1.0.
 * Returns 1 when viewport_w <= 0 or an out is NULL.
 */
int lp_hud_touch_convert(float point_y, float point_z,
                         float viewport_w,
                         float touch_x, float touch_y,
                         float* hx_out, float* hy_out);

/*
 * lp_hud_surface_info — build the §6 SurfaceInfo from a
 * pick result and the converted (hx, hy): FaceIndex from
 * the pick, Position = (0, hx, hy), UVCoord = (u, v, 0),
 * STCoord = (s, t, 0), Normal = Binormal = (0, 0, 0).
 * Pure: builds the values; sending is lp_hud_touch_send.
 */
int lp_hud_surface_info(const LpHudPick* pick, float hx, float hy,
                        LpHudSurfaceInfo* out);

/* ---- HUD: counted session verbs (freeze +9, PROPOSED-ONLY) ----- */
/* Every verb fails LP_NOT_LINKED against the stub until
 * the base export lands; getters echo the contract
 * defaults alongside the failure code (the established
 * echo convention), so a caller that ignored the status
 * would still show nothing and gate nothing. */

/*
 * lp_hud_worn_count — how many HUD objects the OWN avatar
 * currently wears (decoded root point 31..38, contract
 * §2). Other avatars' HUDs are never counted. Echoes 0
 * and returns LP_NOT_LINKED until the export lands.
 */
LpStatus lp_hud_worn_count(int32_t* out_count);

/*
 * lp_hud_worn_at — the worn-HUD entry at `index`
 * (0 .. worn_count - 1), own avatar only, HUD/world
 * separated at ingestion. Returns LP_NOT_LINKED until
 * the export lands (LP_INVALID_ARGUMENT for a NULL out
 * or a negative index, validated first even against
 * the stub).
 */
LpStatus lp_hud_worn_at(int32_t index, LpHudWornEntry* out);

/*
 * lp_hud_displayed_get — the displayed HUD's linkset
 * root local id, or 0 when none is displayed (contract
 * §3). Echoes 0 and returns LP_NOT_LINKED until the
 * export lands.
 */
LpStatus lp_hud_displayed_get(int64_t* out_local_id);

/*
 * lp_hud_displayed_select — display the worn HUD whose
 * linkset root is `local_id`; selecting RESETS pan
 * offsets to 0 and scale to 1.0 (contract §3).
 * local_id 0 clears the selection (the detach rule:
 * detaching the displayed HUD clears it). Returns
 * LP_NOT_LINKED until the export lands.
 */
LpStatus lp_hud_displayed_select(int64_t local_id);

/*
 * lp_hud_display_state_get — the full selection state
 * (displayed id + offsets + scale). Echoes the defaults
 * (none, 0, 0, 1.0) and returns LP_NOT_LINKED until the
 * export lands.
 */
LpStatus lp_hud_display_state_get(LpHudDisplayState* out);

/*
 * lp_hud_display_set_view — pan / zoom the displayed
 * HUD: offsets are stored verbatim (they feed the §5
 * translate in local units), scale is clamped to
 * [0.4, 1.9] by the core. Returns LP_NOT_LINKED until
 * the export lands (LP_INVALID_ARGUMENT for a NaN
 * argument, validated first even against the stub).
 */
LpStatus lp_hud_display_set_view(float offset_x, float offset_y,
                                 float scale);

/*
 * lp_hud_show_get — the "Show HUD Attachments" master
 * switch (contract §7): 1 = ON (the default), 0 = OFF.
 * Echoes 1 (default ON) and returns LP_NOT_LINKED until
 * the export lands. The shell persists the switch with
 * its other viewer settings (XDG, see
 * docs/HUD-PARAMETERS.md).
 */
LpStatus lp_hud_show_get(int32_t* out_on);

/*
 * lp_hud_show_set — set the master switch. When OFF: no
 * overlay pass runs, no HUD hit-testing occurs, taps
 * pass to the world untouched. Returns LP_NOT_LINKED
 * until the export lands.
 */
LpStatus lp_hud_show_set(int32_t on);

/*
 * lp_hud_touch_send — the §6 HUD touch entry point: take
 * a per-face pick result (LpHudPick) + the worn `point`
 * + the viewport + the tap pixel, convert via
 * lp_hud_touch_convert, build the SurfaceInfo, and send
 * ObjectGrab (Low 117) then ObjectDeGrab (Low 119),
 * reliable, GrabOffset (0,0,0), via the base builders.
 * Hit-testing runs BEFORE any world interaction: a HUD
 * tap is consumed and never falls through. On success
 * the shell also surfaces the picked object in its
 * object/inspector UI (or records the selection in
 * session state — this shell has no inspector yet).
 * `out_surface` (may be NULL) receives the SurfaceInfo
 * values that were / would be sent: the stub FILLS it
 * via the pure helpers and returns LP_NOT_LINKED, so
 * the values are checkable while no send is claimed.
 * Returns LP_INVALID_ARGUMENT for a NULL pick, a
 * non-HUD point, or a non-positive viewport width
 * (validated first, even against the stub).
 */
LpStatus lp_hud_touch_send(const LpHudPick* pick, int32_t point,
                           float viewport_w, float viewport_h,
                           float touch_x, float touch_y,
                           LpHudSurfaceInfo* out_surface);



/* ==================================================================
 * Filament 1.81 upgrade (mirror cycle 36, Dec 1, 2026).
 *
 * Mirror target: Filament 1.81 upgrade, LANDED in
 * Kaleaon/Linkpoint-Android remote main: 2199047a1 (pin
 * 1.53.4 -> 1.81.0 in gradle/libs.versions.toml + all 13
 * .filamat recompiled with matc 1.81.0, ZERO .mat source
 * changes), 3a8a7df74 (Scene.removeEntity -> Scene.remove,
 * 9 call sites in 4 files), 75933f79c (ReflectionsManager
 * cubemap adapted: the FaceOffsets setImage overload does
 * NOT exist in 1.81's APIGEN bindings — back to per-face
 * uploads). Read in full via the GitHub API route this
 * cycle (commit trees + the libs.versions.toml patch read
 * back; run report
 * ~/workspace/linkpoint-android-review/filament-upgrade-run.md).
 * Toolchain fallout, same upgrade, Android-only:
 * Kotlin 2.1.21 -> 2.4.0 (Filament 1.81's POM drags
 * stdlib 2.4.0), AGP 8.6.0 -> 9.5.3, Gradle 8.14.3 ->
 * 9.9.3, compileSdk 35 -> 37 (follow-on commits
 * 9e62f13c -> ae773152). The Linux shell has no
 * Gradle / Kotlin build — nothing to bump here.
 *
 * Linux piece (this section): the C ABI contract +
 * parameters + harness, in Linux parameters
 * (docs/FILAMENT-PARAMETERS.md). The pin is a TARGET,
 * not a live renderer — there is still no Filament 3D
 * view on Linux (M3/B8.11); the Qt 6 shell consumes
 * the pin when the Vulkan view lands. The on-VM
 * Filament 1.81.0 install
 * (~/workspace/tools/filament/v1.81.0/, already on
 * disk — nothing downloaded this cycle) is the
 * candidate toolchain, and its C++ headers are the
 * authority for every C++ spelling below
 * (docs/LINUX-PARAMETERS.md already names it).
 *
 * DECISIONS (D-L-FILAMENT-*):
 *   D-L-FILAMENT-1: pinned renderer version is
 *     Filament 1.81.0 (LP_FILAMENT_VERSION_*); material
 *     version 81 (LP_FILAMENT_MATERIAL_VERSION).
 *     Material version 53 (1.53.4's matc output) is
 *     NOT loadable under a 1.81 runtime (matc and
 *     runtime versions must match — Android's 13
 *     .filamat are version-81 packages; a 1.53.4
 *     runtime rejects them at load). The 13 .mat
 *     SOURCES are shared in content with React-Linkpoint
 *     (sky / water / terrain cross the web/native
 *     boundary); the compiled .filamat binaries are
 *     version-locked to their matc and are NOT shared
 *     across versions. React-Linkpoint has since bumped
 *     too (main 0bb92e0b3, Dec 1) — single-source
 *     sharing is restored at the source level.
 *   D-L-FILAMENT-2: API-break list, CORRECTED — the
 *     scope report's "0 confirmed mandatory migrations"
 *     was wrong on Scene.remove, and its FaceOffsets
 *     assumption was wrong (filament-upgrade-run.md,
 *     "Two NEW breaks"):
 *     (a) Scene.removeEntity(int) -> Scene.remove(int)
 *     in the APIGEN Java bindings (Android 3a8a7df74:
 *     EnvironmentRenderer x3, WorldRenderer x3,
 *     Terrain x2, Particles x1). The C++ API never had
 *     the old spelling: the on-VM 1.81.0 headers spell
 *     it Scene::remove(utils::Entity) (Scene.h:137) with
 *     removeEntities alongside (:147) — the Linux C++
 *     backend calls remove, and there is nothing to
 *     migrate from in C++.
 *     (b) The FaceOffsets setImage overload does NOT
 *     exist in 1.81 (Java APIGEN or C++ — zero
 *     "FaceOffsets" hits in the 1.81.0 C++ headers).
 *     Per-face cubemap upload is the full
 *     Texture::setImage form with zoffset = face,
 *     depth 1 (Texture.h:433; the 2D convenience form
 *     :453 is zoffset 0, depth 1) — exactly what
 *     Android's 75933f79c does.
 *     (c) JNI double-shift bug: GONE at 1.79/1.81 —
 *     the bug lived in the Java/JNI bindings
 *     (nSetImage3D size math). The Linux native C++
 *     path never had it: this repo has NO texture-upload
 *     symbol at all (no setImage / glTexImage / JNI
 *     anywhere — the fetcher is core-side, uploads are
 *     shell-side Filament calls not yet written), and
 *     the C++ Texture::setImage takes the buffer size
 *     from the PixelBufferDescriptor the caller builds
 *     — no binding-side size math exists to double-shift.
 *     (d) destroySwapChain is a Java/APIGEN-only
 *     spelling (signature unchanged in 1.81; behaviour
 *     now releases the ANativeWindow and waits for the
 *     driver thread — Android-only, watch teardown
 *     latency on device). The C++ spelling is
 *     Engine::destroy(swapChain) (Engine.h:148, :753) —
 *     the Linux backend destroys the SwapChain through
 *     Engine::destroy and destroys the Engine last.
 *     (e) Engine.create is unchanged in 1.81 (Java
 *     create() / create(Backend) / create(Object)); the
 *     C++ spelling is Engine::create(Backend::VULKAN)
 *     (Engine.h:668).
 *     (f) The 3-arg Texture.PixelBufferDescriptor
 *     constructor is DEPRECATED in the 1.81 Java API
 *     (5 Android call sites, still compiling) — Java-only;
 *     no C++ deprecation is claimed here.
 *   D-L-FILAMENT-3: descriptive "1.53.4" references
 *     elsewhere in this header and the docs are
 *     PROVENANCE (what an API survey was captured
 *     against) — do NOT rewrite them. The pre-1.81
 *     spelling "scene.removeEntity" in an existing
 *     survey comment (this header, E-3 renderer
 *     remainder section) is left as-is for the same
 *     reason; the rename is recorded here and in the
 *     params doc.
 *   D-L-FILAMENT-4: no Filament 3D view yet — this
 *     section pins the version and the material rule
 *     only. Live renderer legs (engine creation,
 *     SwapChain teardown, cubemap upload, material
 *     load of a v81 .filamat) wait on the .so + Qt 6 +
 *     the Filament view (M3/B8.11).
 *
 * DELIBERATELY NOT DECLARED: no Engine / Scene /
 * Texture / SwapChain symbol (Filament objects live in
 * the Qt shell's C++ code, not the core ABI — the core
 * owns no renderer); no material-compile symbol (matc
 * runs offline at build time); no texture-upload symbol
 * (same standing as the eviction section — uploads are
 * shell-side); no Kotlin / Gradle toolchain symbol
 * (Android-only build system); no React/web symbol.
 *
 * FREEZE DELTA (recorded, NOT decided here — the
 * freeze is the C-ABI claim's job): +0 counted names —
 * this section adds constants + 3 pure helpers only, no
 * session verbs (the version pin is a compile-time
 * fact, not runtime state the ABI drives). Freeze
 * stands at 197 standalone / 207 standing order,
 * PROPOSED-ONLY (the theme section's +6 is the last
 * counted delta). The 3 pure helpers below
 * (version_string, material_version,
 * material_version_is_loadable) carry NO freeze count
 * per this header's convention (lp_mesh_lod_select_detail,
 * lp_light_fade_visibility, lp_texture_eviction_gpu_bytes,
 * lp_diagnostics_redact, lp_theme_relative_luminance
 * likewise carry none).
 * ================================================================== */

/* Filament version constants (D-L-FILAMENT-1). The
 * pinned renderer version the Qt 6 shell targets when
 * the Vulkan view lands; the material version is what
 * matc 1.81.0 stamps (matinfo Version 81). */
#define LP_FILAMENT_VERSION_MAJOR 1
#define LP_FILAMENT_VERSION_MINOR 81
#define LP_FILAMENT_VERSION_PATCH 0
#define LP_FILAMENT_VERSION_STRING "1.81.0"
#define LP_FILAMENT_MATERIAL_VERSION 81
/* Previous material version (1.53.4's matc output) —
 * NOT loadable under a 1.81 runtime. */
#define LP_FILAMENT_MATERIAL_VERSION_PREVIOUS 53

/*
 * lp_filament_version_string — the pinned Filament
 * version as "major.minor.patch" ("1.81.0"). Returns 0
 * and writes the NUL-terminated string; 1 when out /
 * out_len is NULL / 0, or the buffer is too short
 * (needs 7 bytes incl. NUL).
 */
int lp_filament_version_string(char* out, size_t out_len);

/*
 * lp_filament_material_version — the material version
 * a 1.81 runtime loads (81). Returns 0 and writes it;
 * 1 when version_out is NULL.
 */
int lp_filament_material_version(int* version_out);

/*
 * lp_filament_material_version_is_loadable — 1 when
 * `material_version` loads under a 1.81 runtime
 * (exactly LP_FILAMENT_MATERIAL_VERSION, 81), 0
 * otherwise — notably 53 (1.53.4's output) is NOT
 * loadable. A predicate, not a status: it never
 * returns an error code.
 */
int lp_filament_material_version_is_loadable(int material_version);

/* ==================================================================
 * Script dialogs (llDialog / llTextBox) — design section 14
 * ------------------------------------------------------------------
 * LANDED in Linkpoint-Android remote main da6e1b062 (Dec 1, 2026,
 * "feat: script dialogs + text boxes (llDialog/llTextBox) ported
 * from React-Linkpoint"). Mirrored here in mirror cycle 37.
 * F393.1 (mirror cycle 41, Dec 1, 2026): the wire numbers below
 * were WRONG at landing — da6e1b062 pinned 430/431, but the
 * official template says 190/191 (base Wire.kt:126-127 agrees).
 * The trunk fix landed at e4b7c70f; this contract now carries
 * 190/191, and 430/431 are reserved under their real names.
 *
 * Trunk surface (all read-only pins against local
 * ~/workspace/linkpoint-android commit da6e1b062 — read via
 * `git show`, never the dirty working tree):
 *   core/.../net/Wire.kt — Msg.ScriptDialog = low(190),
 *     Msg.ScriptDialogReply = low(191) [F393.1: cycle 37 pinned
 *     430/431 from the trunk's own error; the template and the
 *     corrected trunk (e4b7c70f) say 190/191]
 *   core/.../net/Messages.kt — Incoming.ScriptDialog decode
 *     (Data block, variable Buttons block, optional OwnerData
 *     block) + Messages.scriptDialogReply builder
 *   core/.../model/Models.kt — ScriptDialog model: TEXT_BOX_MARKER
 *     "!!llTextBox!!", MAX_REPLY_BYTES 254, textBoxIndex /
 *     isTextBox / visibleButtons
 *   core/.../ViewerSession.kt — dialogs StateFlow<List<ScriptDialog>>
 *     (cap MAX_PENDING_DIALOGS 25, oldest dropped, cleared on
 *     connect like offers), answerDialog / answerDialogText /
 *     dismissDialog
 *   core/.../ScriptDialogTest.kt — 9 tests (5 wire/model pass;
 *     the 4 fake-grid session tests fail at the connect handshake
 *     in this VM sandbox — environmental, the repo's own SessionTest
 *     fails 3/3 identically there)
 *   app/.../ui/InfoScreens.kt + Root.kt — ScriptDialogCard
 *     (AlertDialog beside OffersBanner; object name, owner,
 *     message, wire-order button grid, text field + Submit for
 *     text boxes, Ignore dismisses silently; one dialog at a time,
 *     in arrival order)
 *
 * Protocol (official message_template.msg — Linden Lab v2.0,
 * :4321 / :4347; the trunk misread it at da6e1b062 and was
 * corrected at e4b7c70f):
 * ScriptDialog is Low 190, Trusted, Zerocoded; ScriptDialogReply is
 * Low 191, NotTrusted, Zerocoded. The reply is the ONLY answer the
 * viewer sends: the simulator delivers the label to the script as a
 * listen event on the dialog channel — NO separate ChatFromViewer is
 * ever sent, so scripts hear exactly one answer. A reply to a
 * button dialog carries the chosen button's label; a reply to a
 * text box carries the typed text as the marker button's label, at
 * the marker button's index.
 *
 * Wire layout (WireWriter / WireReader, little-endian ints):
 *   ScriptDialog body — Data block: objectId uuid (16 raw bytes,
 *     most significant first), ownerFirstName str1, ownerLastName
 *     str1, objectName str1, message str2, channel s32, imageId
 *     uuid; Buttons block: u8 count, then one str1 label each, in
 *     wire order; optional OwnerData block (newer simulators):
 *     u8 n, then n uuids (in practice one; the first is kept).
 *     str1 = u8 length INCL. the NUL terminator + bytes; str2 =
 *     u16 LE length INCL. the NUL + bytes. A body that ends
 *     mid-field decodes as UNHANDLED on the trunk — here
 *     lp_script_dialog_decode returns 1 and writes nothing.
 *   ScriptDialogReply body — AgentData (agent uuid, session uuid),
 *     objectId uuid, channel s32, buttonIndex s32, buttonLabel
 *     str1; reliable. The label is a Variable 1 field, so with its
 *     NUL terminator it must fit 255 bytes: the trunk refuses any
 *     label over LP_SCRIPT_DIALOG_MAX_REPLY_BYTES (254) UTF-8 bytes.
 *
 * LSL limits (Second Life Wiki, LlDialog — the script side, not
 * the wire): at most 12 buttons, each button label at most 24
 * UTF-8 bytes, the message fewer than 512 bytes. The wire is
 * wider than the script (u8 button count, str2 message), so the
 * C carrier bounds follow the LSL limits and FLAG the overflow
 * instead of silently widening: the first 12 buttons are kept
 * (buttons_truncated = 1 when the wire carried more), the first
 * 511 message bytes are kept (message_truncated = 1 when the
 * wire message was longer). A button label is kept whole: str1
 * caps at 255 bytes incl. NUL, which is exactly the 256-byte
 * label buffer. The owner name is first + " " + last with blank
 * parts dropped (the trunk's join); 255 + 1 + 255 + NUL is
 * exactly the 512-byte owner buffer.
 *
 * Queue (ViewerSession): dialogs arrive into the queue in arrival
 * order, oldest first; the UI shows the first. Past
 * LP_SCRIPT_DIALOG_MAX_PENDING (25) the oldest drop off the front
 * (takeLast(25) — React-Linkpoint's rule). The queue is cleared on
 * connect, like offers. Answering or dismissing removes the dialog
 * from the queue; a refused answer leaves it queued.
 *
 * Answer rules (the trunk's, enforced by the real .so; the stub
 * can only check what it can see — see the stub):
 *   - answer a button dialog with lp_script_dialog_answer(queue
 *     index, button index): the button index names a button in
 *     wire order; a text-box dialog answered this way is refused;
 *     a label over 254 UTF-8 bytes is refused.
 *   - answer a text box with lp_script_dialog_answer_text(queue
 *     index, text): the text travels as the marker button's label
 *     at the marker button's index; empty text is NOT an answer
 *     (React-Linkpoint's rule, matching the official viewer); text
 *     over 254 UTF-8 bytes is refused; a non-text-box dialog
 *     answered this way is refused.
 *   - dismiss with lp_script_dialog_dismiss(queue index): nothing
 *     is sent; the script's listen times out on its own.
 *   - a queue index that names no dialog is refused. The index is
 *     the queue position at call time (arrival order, oldest
 *     first); the shell re-reads the queue after every answer or
 *     dismiss, because answering removes the dialog and the
 *     indices shift.
 *
 * D-DLG-L1 — pure + session split, like the fog section: decode,
 * reply_build, and the marker helpers are PURE (computed by the
 * stub); the queue verbs (count / at / answer / answer_text /
 * dismiss) are SESSION functions and return LP_NOT_LINKED from
 * the stub. Freeze delta: +5 counted names (the queue verbs).
 * D-DLG-L2 — the carrier bounds are the LSL limits (12 buttons,
 * 511 message bytes), flagged, never silently widened.
 * D-DLG-L3 — decode stamps received_at_ms = 0; the session stamps
 * the real arrival time on enqueue (the trunk's clock()).
 * D-DLG-L4 — the owner's agent id travels as a 36-char hyphenated
 * UUID string; "" when the sim sent no OwnerData block (or an
 * empty one). The first OwnerData uuid is kept; the rest are
 * skipped, never stored.
 * D-DLG-L5 — no ChatFromViewer symbol, ever: the reply builder is
 * the only answer path. No dialog-UI symbol (the Qt 6 card is
 * shell-side); no listen/channel symbol beyond the channel field
 * the dialog itself carries.
 * ================================================================== */

/* ScriptDialog / ScriptDialogReply message numbers (Wire.kt:126-127;
 * F393.1: 430/431 were the trunk's error — Low 430 is
 * LargeGenericMessage and Low 431 is ObjectBypassModUpdate, different
 * messages entirely; they are reserved below under THOSE names). */
#define LP_SCRIPT_DIALOG_MSG 190
#define LP_SCRIPT_DIALOG_REPLY_MSG 191

/* Low 430 / 431 are NOT script-dialog numbers: LargeGenericMessage
 * and ObjectBypassModUpdate (official message_template.msg). Reserved
 * here so no future edit re-assigns them to dialogs. */
#define LP_LARGE_GENERIC_MESSAGE_MSG 430
#define LP_OBJECT_BYPASS_MOD_UPDATE_MSG 431

/* Unanswered script dialogs kept in the queue; the oldest are
 * dropped past this (React-Linkpoint's cap, ViewerSession.kt). */
#define LP_SCRIPT_DIALOG_MAX_PENDING 25

/* Longest reply label in UTF-8 bytes: a ScriptDialogReply label is
 * a Variable 1 field, and the wire writer adds a NUL terminator
 * inside the same 255-byte budget (Models.kt). */
#define LP_SCRIPT_DIALOG_MAX_REPLY_BYTES 254

/* The button label a script uses (llTextBox) to ask for typed text
 * instead of a choice (Models.kt). */
#define LP_SCRIPT_DIALOG_TEXT_BOX_MARKER "!!llTextBox!!"

/* LSL limits (Second Life Wiki, LlDialog): at most 12 buttons per
 * dialog; the message fewer than 512 bytes. The carrier keeps the
 * first LP_SCRIPT_DIALOG_MAX_BUTTONS buttons / first 511 message
 * bytes and flags the overflow (D-DLG-L2). */
#define LP_SCRIPT_DIALOG_MAX_BUTTONS 12
#define LP_SCRIPT_DIALOG_MESSAGE_MAX 511

/* A script dialog an object is showing us (llDialog), or a text box
 * (llTextBox) when one of the button labels is
 * LP_SCRIPT_DIALOG_TEXT_BOX_MARKER. An instance exists only because
 * the simulator sent the ScriptDialog message. Buttons are in wire
 * order, INCLUDING the text-box marker when present. */
typedef struct LpScriptDialog {
    char object_id[37];
    char object_name[256];   /* str1: at most 255 bytes + NUL */
    char owner_name[512];    /* first + " " + last, blanks dropped */
    char message[LP_SCRIPT_DIALOG_MESSAGE_MAX + 1];
    int32_t channel;         /* the chat channel the script listens on */
    char image_id[37];
    char buttons[LP_SCRIPT_DIALOG_MAX_BUTTONS][256];
    int32_t button_count;    /* labels kept, wire order */
    int32_t buttons_truncated;  /* wire carried more than 12 buttons */
    int32_t message_truncated;  /* wire message longer than 511 bytes */
    char owner_id[37];       /* "" when no OwnerData block was sent */
    int64_t received_at_ms;  /* 0 from decode; stamped on enqueue */
} LpScriptDialog;

/*
 * lp_script_dialog_decode — decode one ScriptDialog body (the
 * message body WITHOUT the packet header) into `out`, field for
 * field in the trunk's parse order (Messages.kt): Data block,
 * Buttons block, optional OwnerData block. Returns 0 on success;
 * 1 when body / out is NULL, the body ends mid-field (the trunk's
 * Unhandled case — nothing is written), or a field overruns the
 * body. Pure: no base state is needed, so the stub computes it.
 * The wire strings are NUL-terminated on the wire; the terminator
 * is stripped into the C strings. A message longer than 511 bytes
 * is truncated with message_truncated = 1; buttons past the 12th
 * are dropped with buttons_truncated = 1 (the dropped labels are
 * still consumed from the body, so the OwnerData block still
 * parses). Only the first OwnerData uuid is kept.
 */
int lp_script_dialog_decode(const uint8_t* body, size_t len,
                            LpScriptDialog* out);

/*
 * lp_script_dialog_reply_build — build one ScriptDialogReply body
 * (AgentData + object + channel + button index + label, reliable),
 * the trunk's Messages.scriptDialogReply, byte for byte: agent and
 * session uuids (36-char hyphenated strings, 16 raw bytes MSB
 * first each), object uuid, channel s32 LE, button index s32 LE,
 * label str1 (u8 length incl. NUL + bytes). Writes at most
 * 58 + label UTF-8 bytes into `out` and the count into
 * `out_written`. Returns 0 on success; 1 when any id / label /
 * out / out_written is NULL, an id is not a 36-char hyphenated
 * UUID, the label is over LP_SCRIPT_DIALOG_MAX_REPLY_BYTES UTF-8
 * bytes, or `out` is too small. Pure: the stub computes it.
 * The caller sends the bytes as a reliable Low-191 message; the
 * label must already be the button's label (or the typed text for
 * a text box, at the marker button's index) — this builder does
 * not choose it.
 */
int lp_script_dialog_reply_build(const char* agent_id,
                                 const char* session_id,
                                 const char* object_id, int32_t channel,
                                 int32_t button_index, const char* label,
                                 uint8_t* out, size_t out_len,
                                 size_t* out_written);

/*
 * lp_script_dialog_text_box_index — index of the text-box marker
 * button, or -1 for an ordinary button dialog (and for a NULL
 * dialog). Pure.
 */
int lp_script_dialog_text_box_index(const LpScriptDialog* dialog);

/*
 * lp_script_dialog_is_text_box — 1 when one of the button labels
 * is LP_SCRIPT_DIALOG_TEXT_BOX_MARKER, 0 otherwise (and for a
 * NULL dialog). Pure.
 */
int lp_script_dialog_is_text_box(const LpScriptDialog* dialog);

/*
 * lp_script_dialog_visible_button_count — labels offered as
 * buttons; the text-box marker is a prompt for typed text, not a
 * choice, so it is excluded. Returns -1 for a NULL dialog. Pure.
 */
int lp_script_dialog_visible_button_count(const LpScriptDialog* dialog);

/*
 * lp_script_dialog_count / lp_script_dialog_at — read the session
 * queue: how many dialogs are waiting, and the dialog at a queue
 * position (arrival order, oldest first). count writes 0 and at
 * zeroes `out` while the stub stands in; both return
 * LP_NOT_LINKED until the export lands, LP_INVALID_ARGUMENT for
 * a NULL out / a negative index.
 */
LpStatus lp_script_dialog_count(int32_t* out_count);
LpStatus lp_script_dialog_at(int32_t index, LpScriptDialog* out);

/*
 * lp_script_dialog_answer — answer the queued dialog at `index`
 * by choosing the button at `button_index` (wire order). Sends
 * ScriptDialogReply with the chosen button's label and removes
 * the dialog from the queue. Returns LP_INVALID_ARGUMENT for a
 * negative index / button index (the stub cannot see the queue,
 * so the range, the label-size, and the text-box refusal are
 * real-.so checks, documented in the section header); LP_NOT_LINKED
 * from the stub.
 */
LpStatus lp_script_dialog_answer(int32_t index, int32_t button_index);

/*
 * lp_script_dialog_answer_text — answer the queued text-box dialog
 * at `index` with the typed `text`: it goes back as the label of
 * the marker button, at the marker button's index. Returns
 * LP_INVALID_ARGUMENT for a negative index, a NULL / empty text,
 * or text over LP_SCRIPT_DIALOG_MAX_REPLY_BYTES UTF-8 bytes (the
 * text-box-ness of the dialog at `index` is a real-.so check);
 * LP_NOT_LINKED from the stub.
 */
LpStatus lp_script_dialog_answer_text(int32_t index, const char* text);

/*
 * lp_script_dialog_dismiss — close the queued dialog at `index`
 * without answering it. Nothing is sent. Returns
 * LP_INVALID_ARGUMENT for a negative index; LP_NOT_LINKED from
 * the stub.
 */
LpStatus lp_script_dialog_dismiss(int32_t index);

/* ==================================================================
 * PBR water glint + underwater surface variant (design section 6,
 * water bullet; E-4 remainder)
 * ------------------------------------------------------------------
 * LANDED in Linkpoint-Android remote main 95f6a0fc (Dec 1, 2026,
 * sessions 249/250: "PBR glint (blurMultiplier -> roughness, incl.
 * the x2 bind) + gUnderWaterProgram surface variant (E-4 remainder,
 * all-effects audit, Phase 4 EEP polish)"). Mirrored here in
 * mirror cycle 37. This closes G-FOG-1 + G-FOG-2 from the cycle-32
 * water-fog chunk (docs/E4-WATER-FOG-PARAMETERS.md section 5).
 *
 * Trunk surface (all read-only pins against local
 * ~/workspace/linkpoint-android commit 95f6a0fc — read via
 * `git show`, never the dirty working tree):
 *   core/.../env/WaterGlint.kt — glintRoughness, probeLod,
 *     waterSpecular, punctualNormal, pbrPunctualSpec (CPU reference
 *     of GGX pbrPunctual), ROUGHNESS_FLOOR 8/255
 *   core/.../WaterGlintTest.kt — 11 tests, all passing at landing
 *   core/.../env/DynamicCubemap.kt — levelsFor(size) = log2(size)+1
 *     (7 for the 64px default); the probe-mip max level is levels-1
 *   materials/water.mat — GGX pbrPunctual in place of the old
 *     pow(..., 220) * 3.0 placeholder; uRoughness / uReflectionLod /
 *     uSpecular uniforms; textureLod env-map sample
 *   app/.../WaterGlintMaterialTest.kt — 5 tests (uniforms, no fixed
 *     exponent, GGX terms, distance-flattened normal, probe lod)
 *   materials/underwater.mat — the trunk port of the viewer's
 *     gUnderWaterProgram (class3/environment/underWaterF.glsl):
 *     stripped — no PBR, no atmospherics, no fresnel, no blur, no
 *     reflection probes, no depth/shoreline fade; refracted fog
 *     colour + the WaterFog fog term in-shader
 *   app/.../WaterUnderwaterMaterialTest.kt — 4 tests (unlit +
 *     transparent, fog uniforms, fog term, stripped: no sample)
 *   app/.../viewer/world/EnvironmentRenderer.kt — per-sync glint
 *     bind (uRoughness / uReflectionLod / uSpecular) + underwater
 *     uniforms ride every sync + the material-instance swap when
 *     the eye crosses the plane
 *   app/.../viewer/world/Materials.kt — underwater material loaded
 *     from materials/underwater.mat, destroyed with the rest
 *   app/.../WaterReflectionEnvTest.kt — textureLod sample + GGX
 *     punctual after the mix (the old glint * 3.0 line is gone)
 *
 * Viewer pins (official viewer cf58687, as the trunk cites them):
 * the sun term is GGX pbrPunctual (class1/deferred/
 * deferredUtil.glsl:457-517) called from class3/environment/
 * waterF.glsl:321, with metallic = 1.0 (so diffuseColor = 0 and
 * the term is purely specular), perceptualRoughness =
 * blurMultiplier (waterF.glsl:289-291), the C++ bind
 * fmaxf(0, blurMultiplier) * 2 (lldrawpoolwater.cpp:254 — the only
 * blurMultiplier occurrence in the pool), and the `specular`
 * uniform bound as WATER_SPECULAR <- light_diffuse in
 * renderPostDeferred (the sun/moon light colour, normalised then
 * scaled by 1.5 + 6 * ground_proj_sq). There is NO Blinn-Phong
 * exponent anywhere in the water path. The probe mip is the class3
 * formula (class3/deferred/reflectionProbeF.glsl:749-750,
 * doProbeSample: lod = (1.0-glossiness)*reflection_lods, consumed
 * via textureLod in tapRefMap; sampleReflectionProbesWater
 * :781-791, no automatic probes for water, void probe always
 * included). class2/deferred/reflectionProbeF.glsl (81 lines) has
 * NO lod at all — its water function samples
 * texture(environmentMap, env_vec) with no LOD (:47-52); that is
 * the probes-disabled form. The trunk applies the class3 lod
 * formula to its single cubemap anyway: the trunk's cubemap mip
 * chain IS the roughness chain, so textureLod(uEnvironmentMap,
 * reflectDir, roughness * (levels - 1)) with levels - 1 = 6 for
 * the 64px / 7-level cubemap; the analytic atmosphereColor
 * fallback takes no lod. The distance-flattened punctual normal
 * is waterF.glsl:321 (normalize(wavef + up * max(dist, 32.0) /
 * 32.0 * (1.0 - vdu)), vdu = clamp(-dot(viewVec, up) * 2, 0, 1)
 * (:398, :411)); the punctual term is clamped to 10 (waterF:323).
 * The underwater variant is the viewer's gUnderWaterProgram
 * (underWaterF.glsl, 87 lines; selected in
 * lldrawpoolwater.cpp renderPostDeferred when cameraUnderWater(),
 * sharing the waterV vertex shader with gWaterProgram).
 *
 * D-GLINT-L1 — pure-only, like D-FOG-L1: no session function, no
 * material-instance symbol; the per-sync values are resolved by
 * lp_water_glint_resolve / lp_water_underwater_resolve and the
 * per-frame push + the material swap are shell-side
 * material-instance state. The swap decision itself reuses the
 * cycle-32 lp_water_fog_camera_under_water — NO second
 * under-water predicate is declared. Freeze delta: +0 counted
 * names.
 * D-GLINT-L2 — the glint functions are DOUBLE, mirroring
 * WaterGlint.kt's Double, so the trunk's test goldens reproduce
 * exactly; the rest of this header is float.
 * D-GLINT-L3 — the effective roughness is clamped to [0, 1] (the
 * trunk's recorded deviation: the viewer bind has no upper clamp,
 * but a perceptual roughness is definitionally 0..1 and the
 * probe-lod computation needs a bounded value; a setting above
 * 0.5 saturates there — no stock water setting does).
 * D-GLINT-L4 — degenerate inputs are caller errors (return 1):
 * a zero l+v half vector into punctual_spec (the trunk's Kotlin
 * divides by zero there and produces NaN; the C form refuses
 * instead), and a zero-length normal into punctual_normal ONLY
 * when the flattening factor is 0 (overhead, vdu = 1) — at any
 * other angle the +z flattening term rescues a zero normal to
 * (0, 0, 1), so that case normalises instead of failing.
 * D-GLINT-L5 — probe_lod returns -1.0 and cubemap_levels returns
 * -1 for an unusable level count / size (levels < 1; size < 1 or
 * not a power of two) — sentinels, not errors, because both are
 * double/int value functions with no error channel.
 * ================================================================== */

/* pbrPunctual roughness floor (deferredUtil.glsl:468). */
#define LP_WATER_GLINT_ROUGHNESS_FLOOR (8.0 / 255.0)

/* The viewer's clamp on the punctual term (waterF.glsl:323). */
#define LP_WATER_GLINT_PUNCTUAL_CLAMP 10.0

/* The default water setting's blurMultiplier (Env.DEFAULT_WATER):
 * the effective roughness is 2 * 0.04 = 0.08. */
#define LP_WATER_GLINT_DEFAULT_BLUR 0.04

/* The trunk's reflection cubemap: 64px edge, 7 mip levels
 * (DynamicCubemap BASE_SIZE 64, levelsFor() = log2(size) + 1);
 * the probe-mip max level is LP_WATER_GLINT_CUBEMAP_LEVELS - 1. */
#define LP_WATER_GLINT_CUBEMAP_BASE_SIZE 64
#define LP_WATER_GLINT_CUBEMAP_LEVELS 7

/* The distance-flattening knee (waterF.glsl:321): the factor is
 * max(dist, 32.0) / 32.0 — closer than 32 m there is no flattening
 * beyond the vdu term. */
#define LP_WATER_GLINT_FLATTEN_DISTANCE 32.0

/* The per-sync glint values the shell pushes into the water
 * material instance (EnvironmentRenderer sync): the effective
 * roughness (uRoughness), the probe mip level (uReflectionLod),
 * and the WATER_SPECULAR colour (uSpecular, the scaled light
 * colour — linearised with the trunk's unlit 2.2-gamma pair by
 * the shader, not here). */
typedef struct LpWaterGlint {
    double roughness;
    double reflection_lod;
    double specular[3];
} LpWaterGlint;

/* The per-sync underwater-variant values the shell pushes into the
 * underwater material instance (EnvironmentRenderer sync): the
 * seven underwater.mat uniforms (uFogColor / uFogDensity / uFogKS /
 * uWaterHeight / uCameraPos / uSurfaceAmbient / uLightColor). The
 * fog colour is the PARSED sRGB colour; the density is already the
 * modified density (lp_water_fog_modified_density for the live
 * under-water state); ks is lp_water_fog_ks of the live light
 * direction; the camera position is the live camera. */
typedef struct LpWaterUnderwaterParams {
    double fog_color[3];
    double fog_density;
    double fog_ks;
    double water_height;
    double camera_pos[3];
    double surface_ambient[3];
    double light_color[3];
} LpWaterUnderwaterParams;

/*
 * lp_water_glint_roughness — the effective perceptual roughness:
 * the C++ bind (lldrawpoolwater.cpp:254) is 2 * max(0,
 * blurMultiplier), clamped to [0, 1] (D-GLINT-L3). The default
 * water setting (blurMultiplier 0.04) gives 0.08. Pure: the stub
 * computes it.
 */
double lp_water_glint_roughness(double blur_multiplier);

/*
 * lp_water_glint_probe_lod — the reflection-probe mip level
 * (reflectionProbeF.glsl:749): lod = (1 - gloss) *
 * reflection_lods with 1 - gloss = roughness and reflection_lods
 * the cubemap's max level, levels - 1. Returns -1.0 when levels
 * < 1 (D-GLINT-L5). Pure: the stub computes it.
 */
double lp_water_glint_probe_lod(double roughness, int levels);

/*
 * lp_water_glint_cubemap_levels — mip levels for a cubemap of edge
 * `size` (log2(size) + 1; 7 for the 64px default). Returns -1 when
 * size < 1 or not a power of two (D-GLINT-L5). Pure: the stub
 * computes it.
 */
int lp_water_glint_cubemap_levels(int size);

/*
 * lp_water_glint_specular — the viewer's WATER_SPECULAR
 * (lldrawpoolwater.cpp renderPostDeferred): light_diffuse
 * normalised (only when its length is > 0 — zero light stays
 * zero) and scaled by 1.5 + 6 * ground_proj_sq, where
 * ground_proj_sq is the squared horizontal length of the
 * NORMALISED light direction. So 1.5x overhead, 7.5x at the
 * horizon. Returns 0 on success; 1 when light_diffuse,
 * light_direction, or out is NULL. Pure: the stub computes it.
 */
int lp_water_glint_specular(const double light_diffuse[3],
                            const double light_direction[3],
                            double out_specular[3]);

/*
 * lp_water_glint_punctual_normal — the distance-flattened punctual
 * normal (waterF.glsl:321): normalize(wavef + up *
 * max(dist, 32.0) / 32.0 * (1.0 - vdu)) with vdu =
 * clamp(2 * view_dir_z, 0, 1) (the trunk's form: view_dir is
 * surface->camera, so -view_dir is the eye->surface vector and
 * up = (0, 0, 1)). Overhead (view_dir_z = 1) there is no
 * flattening; grazing (view_dir_z = 0) it grows with distance.
 * The viewer's dist = max(dist, 5.0) clamp (:426) does not affect
 * the factor (max(dist, 32.0) dominates), so it is not reproduced
 * here. Returns 0 on success; 1 when normal / out is NULL or the
 * flattened normal is zero-length — which happens only for a
 * zero-length input normal overhead (view_dir_z = 1, factor 0);
 * at any other angle the +z flattening term rescues it to
 * (0, 0, 1) (D-GLINT-L4). Pure: the stub computes it.
 */
int lp_water_glint_punctual_normal(const double normal[3],
                                   double distance, double view_dir_z,
                                   double out_normal[3]);

/*
 * lp_water_glint_punctual_spec — one GGX punctual evaluation: the
 * spec term and `nl` (pbrPunctual, deferredUtil.glsl:457-517) for
 * the water case (metallic = 1.0, so diffuseColor = 0 and the term
 * is purely specular): spec = F * G * D / (4 * NdotL * NdotV) and
 * nl = NdotL. `specular_color` is the LINEAR specular colour
 * (specular_linear), `roughness` the effective roughness
 * (floored at LP_WATER_GLINT_ROUGHNESS_FLOOR), `n` / `v` / `l`
 * the flattened normal, surface->camera and surface->light
 * directions. Returns 0 on success; 1 when any pointer is NULL
 * or the l+v half vector is zero (D-GLINT-L4). Pure: the stub
 * computes it. This is the CPU reference the shader formula is
 * pinned against numerically (WaterGlintTest) — the shader itself
 * is not built here.
 */
int lp_water_glint_punctual_spec(const double specular_color[3],
                                 double roughness,
                                 const double n[3], const double v[3],
                                 const double l[3],
                                 double out_spec[3], double* out_nl);

/*
 * lp_water_glint_resolve — the per-sync glint resolver (the
 * EnvironmentRenderer sync shape): the effective roughness from
 * the blurMultiplier setting, the probe mip level from that
 * roughness and the cubemap's level count, and the WATER_SPECULAR
 * colour from the live light diffuse + direction (the E-1
 * snapshot). Returns 0 on success; 1 when light_diffuse,
 * light_direction, or out is NULL, or cubemap_levels < 1. Pure:
 * the stub computes it.
 */
int lp_water_glint_resolve(double blur_multiplier,
                           const double light_diffuse[3],
                           const double light_direction[3],
                           int cubemap_levels, LpWaterGlint* out);

/*
 * lp_water_underwater_resolve — the per-sync underwater-variant
 * resolver (the EnvironmentRenderer sync shape): packs the seven
 * underwater.mat uniforms from the live water settings (fog colour
 * + already-modified density + ks + water height), the live camera
 * position, and the live surface ambient + light colour (the E-1
 * snapshot's ambient / diffuse). The shell pushes the result into
 * the underwater material instance EVERY sync — so the swap never
 * shows stale values — and swaps the water entity's material
 * instance to the underwater variant when
 * lp_water_fog_camera_under_water(eye_z, water_height) flips from
 * the previous sync's value (the viewer's pool selects
 * &gUnderWaterProgram vs &gWaterProgram per frame; the trunk swaps
 * at the ~1/s sync cadence). Returns 0 on success; 1 when any
 * pointer is NULL. Pure: the stub computes it.
 */
int lp_water_underwater_resolve(const double fog_color[3],
                                double fog_density, double fog_ks,
                                double water_height,
                                const double camera_pos[3],
                                const double surface_ambient[3],
                                const double light_color[3],
                                LpWaterUnderwaterParams* out);

/* ==================================================================
 * Sun shadows (design section 6, E-7 sun shadows)
 * ------------------------------------------------------------------
 * LANDED in Linkpoint-Android remote main 633acd27 (Dec 1, 2026,
 * sessions 251/252/253: "sun shadows (E-7) — resolveSunShadowSplits
 * + syncSunShadows + Filament 1.81 in-place setShadowOptions").
 * Mirrored here in mirror cycle 39. E-7 is CLOSED in the design
 * (design §6, NEW-VERSION-DESIGN.md:499, the all-effects audit
 * passage) and in the trunk.
 *
 * Trunk surface (all read-only pins against local
 * ~/workspace/linkpoint-android commit 633acd27 — read via direct
 * file read, never the dirty working tree):
 *   core/.../scene/SunShadow.kt — resolveSunShadowSplits (the
 *     viewer split formula verbatim), blurHappySize, the detail
 *     >= 1 gate, resolveSunShadowOptions (square map size = max
 *     dimension), sunSplitCount, SUN_SPLIT_APPLY_EPSILON 0.02
 *   core/.../SunShadowTest.kt — 9 tests, all passing at landing
 *     (hand-computed vectors)
 *   app/.../viewer/world/WorldRenderer.kt — syncSunShadows
 *     (:893-921) + CAMERA_NEAR 0.1f / CAMERA_FAR 1100f (:1065-1066),
 *     shadowDetail field (SHADOW_DETAIL_DEFAULT 2, Prefs key
 *     "shadow_detail"), the ~1/s environment cadence, the
 *     getInstance + 0-guard, setShadowOptions in place,
 *     setShadowCaster toggle
 *   core/.../scene/SpotShadow.kt:36 — SHADOW_DETAIL_DEFAULT 2
 *   core/.../scene/FilamentLights.kt:61 — LIGHT_FAR_CLIP 256f
 *
 * Viewer pins (official viewer cf58687, as the trunk + design
 * cite them; spec-capture browser-task:2ddade9a + the session's
 * own raw read of settings.xml at the same commit):
 *   Entry LLPipeline::generateSunShadow (pipeline.cpp:9913-10697,
 *   decl pipeline.h:345; called from llviewerdisplay.cpp:814 +
 *   :1209); guard :9915 returns unless deferred AND
 *   RenderShadowDetail > 0. Splits :10102-10134, computed inline
 *   (no helper): near_clip = clamp(-max.mV[2], 0.01, 4.0),
 *   far_clip = clamp(-min.mV[2]*2, 16, 512) then
 *   min(camera.getFar()), range = far - near; split_exp =
 *   RenderShadowSplitExponent (LLVector3); da = 1 - max(
 *   |lightDir.up|, |lightDir.camera.getLeftAxis()|), da =
 *   pow(da, split_exp.z), sxp = split_exp.y + (split_exp.x -
 *   split_exp.y) * da; for i = 0..3: x = (i+1)/4, x = pow(x,
 *   sxp), mSunClipPlanes[i] = near + range*x — a per-split power
 *   law whose exponent varies with the light direction, NOT a
 *   uniform/log blend. Post-adjust: mSunClipPlanes[0] *= 1.25
 *   (transition padding); cube snapshots collapse to 2 splits.
 *   dist[] = {near, mV[0..3]} :10136-10137; mSunDiffuse == black
 *   -> skipRenderingShadows() :10139; per-split loop :10144,
 *   split skipped when !getVisiblePointCloud(...) || j >
 *   RenderShadowSplits :10196-10197. mSunClipPlanes ->
 *   DEFERRED_SHADOW_CLIP uniform, mSunShadowMatrix[6] ->
 *   DEFERRED_SHADOW_MATRIX (:10494, trans*proj*view*inv_view).
 *   Resolution (pipeline.cpp:969-990): BlurHappySize(x, scale) =
 *   U32(x*scale + 16.0f) & ~0xF ("must be even to avoid a stripe
 *   in the horizontal shadow blur"); scale = gCubeSnapshot ? 1.0
 *   : max(0, RenderShadowResolutionScale); sun maps
 *   BlurHappySize(resX, scale) x BlurHappySize(resY, scale), 4
 *   when detail > 0; 2 square spot maps when detail > 1.
 *   Sampling (shadowUtil.glsl, class1/deferred only, 242 lines):
 *   pcfShadow :54 — 5 taps (centre x4 + 4 at +/-1.5/+/-0.5
 *   texels), clamp(shadow * 0.125, 0, 1); sampleDirectionalShadow
 *   :95 — direction picked by sun_up_factor (sun vs moon dir),
 *   position pushed along the light by offset * shadow_offset *
 *   2.0, split weights with near_split = shadow_clip * -0.75 /
 *   far_split = shadow_clip * -1.25 (the 0.75/1.25 padding
 *   matches the CPU frustum padding :10158-10187), beyond the
 *   far split returns 1.0 ("lit beyond the far split") + a
 *   far-fade term; sunLightF.glsl (class2, 57 lines) is the
 *   shadow-probe pass (R = sun/moon factor, B/A = the two spot
 *   factors), softenLightF.glsl (class3) reads the probe via
 *   lightMap and applies sun_contrib = min(da, scol) *
 *   sunlit_linear — probe-then-soften, no direct map sampling in
 *   the soften pass. Shadow camera :10023-10494: caster_dir =
 *   sunUp ? mSunDir : mMoonDir; universal near-clip plane at
 *   camera.origin + caster_dir * RenderFarClip * 2; basis at =
 *   lightDir, up = camera.getAtAxis() (or getUpAxis() when
 *   |up.lightDir| > 0.75); visible point cloud from AABB +
 *   frustum corners; per-split frustum slice with the 0.75x /
 *   1.25x padding; origin least-squares fit + mShadowError;
 *   ortho glm::ortho when mShadowError > RenderShadowErrorCutoff,
 *   else a fitted perspective projection with
 *   RenderShadowFOVCutoff cap, falling back to ortho. Rebuilt
 *   every frame from the viewer camera. Casters (renderShadow
 *   :9480-9682, cull mask :9939-10007): prims (volume
 *   silhouettes only, types[] :9507, texture=false via
 *   gDeferredShadowProgram), terrain, trees
 *   (setMinimumAlpha(0.5)), avatars (not impostored /
 *   jellydolled / invisible / dead / UI), grass
 *   (ALPHA_BLEND_CUTOFF 0.598), alpha-masked objects (dedicated
 *   mask passes, "Currently only used for shadows"). NOT casters:
 *   water, sky, particles, clouds, HUD, glow. Receivers: every
 *   deferred-lit surface via the soften pass — incl. water
 *   (waterF.glsl calls sampleDirectionalShadow under
 *   HAS_SUN_SHADOW). Moon (Q6): NO separate moon map — the same
 *   4 sun maps, switched by direction only (caster_dir = sunUp ?
 *   mSunDir : mMoonDir; shader picks by sun_up_factor;
 *   getIsSunUp = sunDir.z >= 0, llsettingssky.cpp:1323-1326).
 *   Settings defaults (settings.xml at cf58687, verified by raw
 *   read): RenderShadowDetail 2, RenderShadowSplits 3 (0-3; cap
 *   rule j > splits means all 4 render at default),
 *   RenderShadowSplitExponent (3.0, 3.0, 2.0) (x=perspective,
 *   y=ortho, z=transition rate — with x==y the direction term is
 *   inert at default), RenderShadowResolutionScale 1.0,
 *   RenderShadowBias -0.002, RenderShadowOffset 0.01,
 *   RenderShadowBiasError -0.007, RenderShadowOffsetError 0.0,
 *   RenderShadowNoise -0.0001, RenderShadowErrorCutoff 5.0,
 *   RenderShadowFOVCutoff 0.8, RenderShadowGaussian (3.0, 2.0,
 *   0.0), RenderShadowBlurSize 1.4, RenderShadowBlurSamples 4
 *   (actual 7), RenderShadowBlurDistFactor 0,
 *   RenderShadowProjOffset 0.0, RenderShadowProjExponent 0.5,
 *   RenderFarClip 256.0. NO RenderShadowMapSize, NO
 *   RenderShadowDarkness (the capture's structural corrections
 *   stand).
 *
 * Trunk mapping (Filament CSM route DECIDED): one directional
 * sun light, castShadows(true) + ShadowOptions(mapSize =
 * BlurHappySize(viewport, 1.0), shadowCascades = 4,
 * cascadeSplitPositions = viewer split fractions) when
 * shadowDetail >= 1; runtime on/off via LightManager
 * .setShadowCaster (Java exposes it); option changes apply in
 * place via Java setShadowOptions on the light instance
 * (Filament 1.81 exposes it — the 1.53.4 chunk rebuilt the sun
 * entity because that API was C++-only there; the rebuild is
 * gone in the 1.81 port, session 253, with a hysteresis epsilon
 * so orbiting does not churn the maps); the viewer split formula
 * is ported exactly in core SunShadow.kt (sunClipPlanes +
 * cascadeSplitFractions), with the trunk's near/far inputs 0.1 /
 * LIGHT_FAR_CLIP 256f (the viewer's visible-AABB-derived near/far
 * fit has no trunk analogue yet — the trunk uses the camera
 * planes, a deliberate simplification, recorded); the moon switch
 * is free — the sun entity direction already follows
 * Lighting.lightDir (sun/moon/black, E-1), so the same Filament
 * CSM serves the moon at night. Bias: Filament defaults
 * (constantBias 0.001, normalBias 1.0) — the viewer bias/offset
 * values are in the viewer's shadow-map units and are NOT
 * portable to Filament world units; on-device bias tuning is
 * owed, not faked. Caster/receiver audit (session 251): the
 * trunk already matches — prims + terrain cast and receive,
 * water receives (default) and does not cast (Filament
 * castShadows defaults false, receiveShadows defaults true,
 * RenderableManager.h:336-348), sky/clouds/stars/discs
 * explicitly false/false, particles cast false (unlit, so the
 * receive default is a no-op). Open: the viewer's per-split
 * ortho/perspective fit + visible-point-cloud culling + 5-tap
 * PCF + blur passes have no Filament analogue (Filament fits its
 * own atlas and does its own PCF); the RenderShadowSplits cap
 * below 4 is not surfaced in the UI (trunk always renders 4
 * cascades); on-screen look + bias tuning unverified (no
 * device).
 *
 * D-SUN-L1 — pure + session split, like D-GLINT-L1: the split
 * resolver, the map-size function, the gate, the split-count
 * cap, the per-sync options resolver, the hysteresis predicate,
 * and the defaults filler are PURE (the stub computes them for
 * real from the pinned formulas); the per-sync apply and the
 * detail setting are SESSION functions (LP_NOT_LINKED until the
 * export lands). The Filament shadow-map application itself —
 * LightManager.setShadowOptions / setShadowCaster on the light
 * instance, the sun entity, the 1.81 C++ ShadowOptions — is the
 * RENDERER REMAINDER: specified in
 * docs/E7-SUN-SHADOWS-PARAMETERS.md section 5, NOT declared
 * here, and never faked. Freeze delta: +3 counted names
 * (lp_sun_shadow_sync, lp_sun_shadow_set_detail,
 * lp_sun_shadow_get_detail) -> 214 standalone / 224 standing
 * order, PROPOSED-ONLY.
 * D-SUN-L2 — the functions are FLOAT, mirroring SunShadow.kt's
 * Float, so the trunk's test goldens reproduce at the trunk's
 * 1e-3 plane delta (0.1f and the 255.9f range are not exact in
 * float; the harness uses the trunk's deltas, not exact
 * equality). The settings struct is float too, except the
 * blur-sample count (an int in settings.xml).
 * D-SUN-L3 — the near/far inputs are the TRUNK's camera planes
 * (CAMERA_NEAR 0.1f, LIGHT_FAR_CLIP 256f as far_clip, CAMERA_FAR
 * 1100f), NOT the viewer's visible-AABB values — the trunk's
 * deliberate simplification, carried verbatim. The clamps inside
 * the resolver are the VIEWER's (near 0.01..4.0, far 16..512
 * then min(cameraFar)).
 * D-SUN-L4 — light_dir is the direction the light TRAVELS (the
 * negative of the "direction towards the light" the E-1
 * snapshot stores in Lighting.lightDir), exactly as
 * WorldRenderer passes -lighting.lightDir. up / left_axis are
 * the camera basis (camera.getUpVector / getLeftVector).
 * D-SUN-L5 — the fractions are the FIRST THREE planes as
 * fractions of (near..far), computed AFTER the x1.25 padding of
 * plane 0 — so fractions[0] is the padded value (0.019629 at
 * noon), matching the trunk's SunSplits.fractions.
 * D-SUN-L6 — bias is NOT ported: RenderShadowBias /
 * RenderShadowOffset / RenderShadowBiasError /
 * RenderShadowOffsetError / RenderShadowNoise are pinned in the
 * defaults struct for the record, but no function maps them onto
 * Filament's constantBias / normalBias — the units do not
 * transfer, and the trunk starts on the Filament defaults with
 * on-device tuning owed. No bias symbol is declared.
 * D-SUN-L7 — the RenderShadowSplits cap is NOT surfaced in the
 * UI and the trunk always renders 4 cascades; lp_sun_shadow_
 * split_count is kept for the record and for the mirror shells.
 * D-SUN-L8 — NO wire numbers anywhere in this section: E-7 has
 * no protocol traffic. (F393.1: the trunk's old ScriptDialog
 * 430/431 numbers were a BUG — template + base say 190/191 —
 * fixed in the trunk at e4b7c70f and mirrored on Linux in cycle
 * 41; do NOT repeat the error in new code.)
 * ================================================================== */

/* The viewer allocates exactly 4 sun shadow maps
 * (pipeline.cpp:981-990). */
#define LP_SUN_CASCADES 4

/* Sun shadows turn on at RenderShadowDetail >= 1 (viewer > 0,
 * pipeline.cpp:9915). */
#define LP_SUN_SHADOW_DETAIL_MIN 1

/* The viewer's RenderShadowDetail default (settings.xml). */
#define LP_SHADOW_DETAIL_DEFAULT 2

/* The viewer's RenderShadowSplits default (settings.xml). */
#define LP_SHADOW_SPLITS_DEFAULT 3

/* The viewer's RenderShadowResolutionScale default (settings.xml). */
#define LP_SHADOW_RESOLUTION_SCALE_DEFAULT 1.0f

/* The viewer's RenderShadowSplitExponent default (settings.xml):
 * x = perspective, y = ortho, z = transition rate. With x == y
 * the direction term is inert and every split exponent is 3.0. */
#define LP_SHADOW_SPLIT_EXPONENT_X 3.0f
#define LP_SHADOW_SPLIT_EXPONENT_Y 3.0f
#define LP_SHADOW_SPLIT_EXPONENT_Z 2.0f

/* First-split transition padding (pipeline.cpp:10135,
 * mV[0] *= 1.25f). */
#define LP_SUN_FIRST_SPLIT_PADDING 1.25f

/* Hysteresis for re-applying the sun shadow options (a trunk
 * tuning choice, not a viewer value): the viewer recomputes its
 * splits every frame because its 4 maps are separate targets,
 * but the trunk applies its Filament options in place (Java
 * setShadowOptions, 1.81), so every option change touches the
 * shadow maps. Fractions move continuously as the camera orbits,
 * so the app re-applies only when a fraction moved by more than
 * this. */
#define LP_SUN_SPLIT_APPLY_EPSILON 0.02f

/* The trunk's camera planes (WorldRenderer CAMERA_NEAR / CAMERA_FAR)
 * and the far-clip stand-in (LIGHT_FAR_CLIP): the near/far inputs
 * the resolver takes in place of the viewer's visible-AABB values
 * (D-SUN-L3). */
#define LP_SUN_CAMERA_NEAR 0.1f
#define LP_SUN_CAMERA_FAR 1100.0f
#define LP_SUN_FAR_CLIP 256.0f

/* The viewer's shadow settings defaults (settings.xml at cf58687),
 * pinned for the record in LpSunShadowSettings. No RenderShadowMapSize
 * and no RenderShadowDarkness exist — never invent them. */
#define LP_SHADOW_BIAS -0.002f
#define LP_SHADOW_OFFSET 0.01f
#define LP_SHADOW_BIAS_ERROR -0.007f
#define LP_SHADOW_OFFSET_ERROR 0.0f
#define LP_SHADOW_NOISE -0.0001f
#define LP_SHADOW_ERROR_CUTOFF 5.0f
#define LP_SHADOW_FOV_CUTOFF 0.8f
#define LP_SHADOW_GAUSSIAN_X 3.0f
#define LP_SHADOW_GAUSSIAN_Y 2.0f
#define LP_SHADOW_GAUSSIAN_Z 0.0f
#define LP_SHADOW_BLUR_SIZE 1.4f
#define LP_SHADOW_BLUR_SAMPLES 4
#define LP_SHADOW_BLUR_DIST_FACTOR 0.0f
#define LP_SHADOW_PROJ_OFFSET 0.0f
#define LP_SHADOW_PROJ_EXPONENT 0.5f
#define LP_SHADOW_FAR_CLIP 256.0f

/* The viewer's clip-plane result plus the Filament fractions:
 * clip_planes are the 4 absolute far distances (mSunClipPlanes,
 * pipeline.cpp:10102-10137, first plane already padded x1.25);
 * fractions are the first three planes as fractions of
 * (near..far) for ShadowOptions.cascadeSplitPositions;
 * near_plane / far_plane are the clamped inputs the fractions
 * were computed against. */
typedef struct LpSunShadowSplits {
    float clip_planes[LP_SUN_CASCADES];
    float fractions[LP_SUN_CASCADES - 1];
    float near_plane;
    float far_plane;
} LpSunShadowSplits;

/* The Filament-side sun shadow options for one sync: the square
 * shadow-map size and the 4-cascade split fractions. The viewer's
 * sun maps are rectangular (BlurHappySize(resX) x
 * BlurHappySize(resY)); Filament takes one square mapSize, so the
 * trunk uses the larger of the two (a deliberate mapping decision
 * — the wider dimension keeps its resolution, the narrower is
 * oversampled). */
typedef struct LpSunShadowOptions {
    int map_size;
    float split_fractions[LP_SUN_CASCADES - 1];
} LpSunShadowOptions;

/* The viewer's shadow settings defaults, all in one struct
 * (settings.xml at cf58687). bias / offset / bias_error /
 * offset_error / noise are pinned for the record only (D-SUN-L6:
 * no function maps them onto Filament). blur_samples is an int;
 * everything else is float (D-SUN-L2). */
typedef struct LpSunShadowSettings {
    int detail;
    int splits;
    float split_exponent[3];
    float resolution_scale;
    float bias;
    float offset;
    float bias_error;
    float offset_error;
    float noise;
    float error_cutoff;
    float fov_cutoff;
    float gaussian[3];
    float blur_size;
    int blur_samples;
    float blur_dist_factor;
    float proj_offset;
    float proj_exponent;
    float far_clip;
} LpSunShadowSettings;

/*
 * lp_sun_shadow_resolve_splits — the viewer's split formula
 * (pipeline.cpp:10102-10134) verbatim, with the trunk's camera
 * planes as the near/far inputs (D-SUN-L3): near = clamp(
 * near_clip, 0.01, 4.0), far = min(clamp(far_clip, 16, 512),
 * camera_far), range = far - near; da = 1 - max(|light_dir.up|,
 * |light_dir.left_axis|) raised to split_exponent.z, coerced to
 * [0, 1] (unit inputs already keep it there; the coerce only
 * guards a non-unit direction against a NaN pow); sxp =
 * split_exponent.y + (split_exponent.x - split_exponent.y) * da;
 * plane i is near + range * ((i+1)/4)^sxp, and plane 0 is then
 * padded x1.25. light_dir is the direction the light travels
 * (D-SUN-L4). Returns 0 on success; 1 when split_exponent,
 * light_dir, up, left_axis, or out is NULL. Pure: the stub
 * computes it.
 */
int lp_sun_shadow_resolve_splits(float near_clip, float far_clip,
                                 float camera_far,
                                 const float split_exponent[3],
                                 const float light_dir[3],
                                 const float up[3],
                                 const float left_axis[3],
                                 LpSunShadowSplits* out);

/*
 * lp_sun_shadow_blur_happy_size — the viewer's shadow-map size
 * (pipeline.cpp:969-979): BlurHappySize(x, scale) = U32(x * scale
 * + 16.0f) & ~0xF — "must be even to avoid a stripe in the
 * horizontal shadow blur". Returns -1 when x < 0 or scale < 0
 * (sentinel, not an error — a value function with no error
 * channel). Pure: the stub computes it.
 */
int lp_sun_shadow_blur_happy_size(int x, float scale);

/*
 * lp_sun_shadow_enabled — sun shadows run iff RenderShadowDetail
 * >= 1 (guard, pipeline.cpp:9915). Returns 1 when enabled, 0
 * otherwise. Pure: the stub computes it.
 */
int lp_sun_shadow_enabled(int shadow_detail);

/*
 * lp_sun_shadow_split_count — how many of the 4 splits the viewer
 * renders for a RenderShadowSplits value: split j is skipped when
 * j > shadowSplits (pipeline.cpp:10196-10197), so the count is
 * shadowSplits + 1 clamped to [1, 4] — at the default 3 all four
 * render. The trunk always renders 4 Filament cascades; this is
 * kept for the record and for the mirror shells (D-SUN-L7).
 * Pure: the stub computes it.
 */
int lp_sun_shadow_split_count(int shadow_splits);

/*
 * lp_sun_shadow_resolve_options — the app-side resolver: the
 * viewer split fractions for the current camera basis and light
 * direction, plus the map size for the current viewport (the
 * larger of BlurHappySize(width) / BlurHappySize(height)).
 * near_clip / far_clip are the trunk's camera-plane stand-ins
 * for the viewer's visible-AABB inputs (D-SUN-L3); camera_far is
 * the camera far plane. Pure: the stub computes it. Returns 0 on
 * success; 1 when split_exponent, light_dir, up, left_axis, or
 * out is NULL, or when either viewport dimension is < 0.
 */
int lp_sun_shadow_resolve_options(int viewport_width,
                                  int viewport_height,
                                  float near_clip, float far_clip,
                                  float camera_far,
                                  const float split_exponent[3],
                                  const float light_dir[3],
                                  const float up[3],
                                  const float left_axis[3],
                                  float resolution_scale,
                                  LpSunShadowOptions* out);

/*
 * lp_sun_shadow_needs_apply — the hysteresis predicate behind
 * WorldRenderer.syncSunShadows: re-apply the Filament options
 * only when the map size changed or a split fraction moved by
 * more than epsilon (LP_SUN_SPLIT_APPLY_EPSILON 0.02 at the
 * trunk). applied == NULL means nothing was ever applied, so it
 * returns 1. Returns 1 when an apply is needed, 0 when the
 * applied options are still good, -1 when options is NULL or
 * epsilon < 0. Pure: the stub computes it.
 */
int lp_sun_shadow_needs_apply(const LpSunShadowOptions* applied,
                              const LpSunShadowOptions* options,
                              float epsilon);

/*
 * lp_sun_shadow_default_settings — fills out with the viewer's
 * shadow settings defaults (settings.xml at cf58687; see the
 * LP_SHADOW_* constants). Returns 0 on success; 1 when out is
 * NULL. Pure: the stub computes it.
 */
int lp_sun_shadow_default_settings(LpSunShadowSettings* out);

/*
 * lp_sun_shadow_sync — the per-sync apply (WorldRenderer.
 * syncSunShadows): resolve the options for this sync, apply them
 * in place on the sun light instance when the hysteresis
 * predicate says so, and toggle the shadow caster with the
 * detail gate. The Filament application itself (LightManager.
 * setShadowOptions / setShadowCaster on the light instance from
 * getInstance, with the 0-guard) is the renderer remainder —
 * specified in docs/E7-SUN-SHADOWS-PARAMETERS.md section 5, not
 * implemented by this symbol. Returns LP_NOT_LINKED until the
 * export lands; LP_INVALID_ARGUMENT when split_exponent,
 * light_dir, up, or left_axis is NULL, when either viewport
 * dimension is < 0, or when resolution_scale < 0. out_applied is
 * left untouched (nothing was applied).
 */
LpStatus lp_sun_shadow_sync(int viewport_width, int viewport_height,
                            float near_clip, float far_clip,
                            float camera_far,
                            const float split_exponent[3],
                            const float light_dir[3],
                            const float up[3],
                            const float left_axis[3],
                            float resolution_scale, int shadow_detail,
                            LpSunShadowOptions* out_applied);

/*
 * lp_sun_shadow_set_detail — set the RenderShadowDetail level
 * (Prefs key "shadow_detail", default 2). The gate is detail
 * >= 1; detail 0 turns the CSM off via the setShadowCaster
 * toggle. Returns LP_NOT_LINKED until the export lands;
 * LP_INVALID_ARGUMENT when detail < 0.
 */
LpStatus lp_sun_shadow_set_detail(int shadow_detail);

/*
 * lp_sun_shadow_get_detail — read the current RenderShadowDetail
 * level. Returns LP_NOT_LINKED until the export lands (the stub
 * echoes LP_SHADOW_DETAIL_DEFAULT 2 into *out, never a live
 * value); LP_INVALID_ARGUMENT when out is NULL.
 */
LpStatus lp_sun_shadow_get_detail(int* out_detail);



/* ---- Accessibility pack (U-74, design §14) ------------------------ */
/*
 * Accessibility pack — design §14 (Tier 2, Medium — ABSENT):
 * "full input remapping (keyboard + controller, hold↔toggle), UI
 * text scaling, colourblind presets (protan/deutan/tritan) that
 * recolour cues rather than filtering the screen, high-contrast
 * outlines, live voice captions, reduced motion. Shell. Medium
 * as a whole; the individual settings are quick. No viewer has
 * this as a pack. U-60's text client is the screen-reader half;
 * this is the in-client half. Pairs with U-56 (onboarding)."
 *
 * Grounding (read-only, do not modify the sources):
 *   design §14 U-74 (NEW-VERSION-DESIGN.md :3761, pre-survey
 *     one-liner — the fold is owed, O-U74-S1)
 *   Apple session 347 survey (session347-u74-survey.md, 288
 *     lines, F347.1–F347.11, T1–T7, O347.1–O347.7) — verified:
 *     no viewer ships an accessibility pack; the official
 *     viewer surface is three levers only (UI Size slider, Chat
 *     Font Size Large, Small Avatar Names)
 *   Windows WinUI 3 shell spec (u74-accessibility-spec.md,
 *     Session 193, 936 lines, SPEC not a claim) — the M2 row
 *     shape this section mirrors: text size System/Large/
 *     Extra Large (LIVE), colourblind Off/Protan/Deutan/
 *     Tritan (LIVE for the M2 cues), high contrast DISABLED
 *     (no Ktheme variant minted), reduce motion LIVE (UI half),
 *     input remapping LIVE as editor, comfort FOV LIVE as
 *     editor (Standard only until the narrow value is pinned),
 *     live captions honest-unavailable (never a toggle),
 *     screen reader informational (no toggle)
 *   U-74 base-claim pre-stage (u74-base-claim-prestage.md,
 *     Session 194) — AccessibilitySettings, five fields,
 *     fail-safe parse; the base half is NOT landed (no queue
 *     item, zero U-74 hits in WORK-QUEUE.md)
 *   U-74 C-ABI claim pre-stage (u74-cabi-claim-prestage.md,
 *     Session 195) — proposes lp_accessibility_get_settings /
 *     lp_accessibility_set_settings (+2, freeze 152 -> 154
 *     standalone / 186 -> 188 standing in that pre-stage's
 *     own chain; the claim freezes the count)
 *
 * The per-account file format (spec §6.1, base pre-stage
 * D-U74-B2) — `# linkpoint-accessibility-settings v1` + five
 * lines, in this exact order:
 *   colourblind=off|protan|deutan|tritan (default off)
 *   high_contrast=true|false (default false)
 *   text_scale=system|large|extra_large (default system)
 *   reduce_motion=true|false (default false)
 *   captions_mode=unavailable (default unavailable; the ONLY
 *     v1 value — the field exists so a future captions claim
 *     has somewhere to put the mode)
 * Parse is fail-safe, TextModeSettings pattern: blank lines,
 * `#` comments and unknown keys ignored; a missing or
 * unparseable value fails safe to its default; an unknown
 * enum value fails safe to its default, NOT kept verbatim
 * (D-U74-B3 — deliberate divergence from LanguagePreference's
 * keep-verbatim rule; the enums are closed sets). A bad file
 * can never silently blind the client or silently enable a
 * preset. The remap table is NOT a field here (K-U74-1 /
 * D-U74-B6 — B8.5 O1: the core never reads or writes the
 * controller mappings file; the remap table lives in the
 * shell-owned file as `keyboard` + `hold_toggle` sections,
 * diffs only). A `largeType=true` line in the text is an
 * unknown key and is ignored — the migration to text_scale
 * is shell-side, once, at read (spec §2.1 T13).
 * Linux path (XDG, text-mode precedent):
 *   ~/.config/linkpoint/accessibility/<normalized-account>/
 *   accessibility-settings.txt
 *
 * Decisions (Linux contract — D-A11Y-L*):
 *   D-A11Y-L1 — TEXT SURFACE. The counted verbs carry the
 *     format TEXT, per spec §8: the getter writes the stored
 *     settings as the `# linkpoint-accessibility-settings v1`
 *     text (one serialisation for the file AND the C ABI — no
 *     JSON shadow); the setter takes the format text. The
 *     spec's canonical signature carries a session handle as
 *     first parameter; it is ELIDED here per this header's
 *     ambient-session convention (cf.
 *     lp_language_get_preference — no verb in this header
 *     takes a session handle; lp_login creates the session).
 *     The C-ABI claim decides the final spelling.
 *   D-A11Y-L2 — LP_NOT_CONNECTED NOTE (cycle-22 precedent):
 *     spec §8 names the setter's no-session return
 *     LP_NOT_CONNECTED; this header has no such enumerator —
 *     LP_NOT_LINKED is the header's no-session code (the LOD
 *     UI section's LpStatus, used by every session call
 *     since cycle 14) and is what the verbs return here. The
 *     claim reconciles the name if it pins LP_NOT_CONNECTED
 *     as a distinct code.
 *   D-A11Y-L3 — ONE Okabe-Ito mapping for all three presets
 *     in v1 (spec D-U74-3). The palette is colour-blind-safe
 *     by construction, so one mapping is applied by every
 *     preset; the preset records the user's type (stored
 *     per-user, so per-type tuning can land later without a
 *     migration). Per-type tuning is a follow-up, not v1.
 *   D-A11Y-L4 — DELIBERATE ABSENCES. No caption verb is
 *     declared: live captions are BLOCKED on the audio tap
 *     (survey F347.6 — VoiceSession has no audio callback;
 *     the row is honest-unavailable, never a toggle). No
 *     high-contrast enable verb is declared: no Ktheme
 *     variant is minted (G-U74-3) and the toggle stays
 *     disabled until the mint lands with measured contrast.
 *     Declaring either verb would present a feature with
 *     nothing behind it.
 *   D-A11Y-L5 — REMAP TABLE. The core format carries five
 *     fields, not six (K-U74-1). The pure helpers below cover
 *     only the shell-side remap rules: which actions are
 *     toggleable, hold↔toggle resolution, the default key per
 *     action, and the conflict predicate. The latch lives in
 *     the shell adapter; the core sees only the resulting
 *     control flags through the existing lp_set_movement
 *     call — no new core surface, no new C-ABI name.
 *   D-A11Y-L6 — DEFAULT KEYS. Walk forward -> KeyW is
 *     fixture-pinned (game-controller §9 fixture). The other
 *     five WASD+QE assignments are the canonical reading of
 *     spec §4.2 ("WASD + QE"): W/A/S/D = forward / strafe
 *     left / back / strafe right, Q/E = turn left / right.
 *     Re-verify against the session window's keyboard
 *     handler at Qt consumption (G-A11Y-L1); the harness
 *     asserts the six as written.
 *   D-A11Y-L7 — NARROW FOV UNPINNED (G-U74-6, O-U61-UI-3
 *     family). Standard is the official CameraAngle, 60°.
 *     Narrow has no degree number this contract can source,
 *     so lp_accessibility_fov_degrees returns -1.0f for it —
 *     the select offers Standard only until the pin lands.
 *   D-A11Y-L8 — Linux reduce-motion fresh install: default
 *     false. The Windows spec initialises from the Windows
 *     animation-effects system setting (D-U74-10); Linux has
 *     no system-wide setting to read, and the shell toggle
 *     is the mechanism (survey F347.11 Linux column). Once
 *     set, the toggle rules; nothing re-reads a system
 *     setting over a stored value.
 *   D-A11Y-L9 — Linux text-scale "system" means 1.0x: follow
 *     the Qt application font, no multiplier (survey O347.2
 *     recommends the shell multiplier on Linux, where no
 *     system equivalent exists).
 *   D-A11Y-L10 — Linux captions row text: "Live captions
 *     unavailable — the voice engine has no audio tap. Linux
 *     has no system live-captions fallback." (survey F347.11:
 *     Linux is the hardest platform here — no system live
 *     captions exist. Do NOT copy the Windows row's fallback
 *     sentence.) Linux screen-reader row: "Screen reader:
 *     Orca reads Qt controls (AT-SPI). For a text-only
 *     session, enable Text Mode — the text client is the
 *     screen-reader half (U-60)."
 *
 * Capability keys (spec §8, seven flat snake_case booleans
 * in lp_settings_capabilities_json; `large_type` is STRUCK,
 * replaced by the text-scale key): accessibility_text_scale
 * true, accessibility_colourblind true,
 * accessibility_high_contrast false, accessibility_reduce_
 * motion true, accessibility_remap true,
 * accessibility_comfort_fov true, accessibility_captions
 * false. `true` = the row is live in M2, `false` = disabled
 * or never-live in v1. lp_accessibility_capability answers
 * this table: 1 live, 0 disabled/never-live, -1 unknown.
 *
 * FREEZE DELTA (recorded, NOT decided here — the freeze is
 * the C-ABI claim's job): +2 names -> freeze 214 -> 216
 * standalone / 224 -> 226 standing order, PROPOSED-ONLY
 * (pre-stage chain: 152 -> 154 standalone / 186 -> 188
 * standing). The two counted names are
 * lp_accessibility_get_settings (getter) +
 * lp_accessibility_set_settings (action); 0 events; the
 * pure helpers below carry NO freeze count (D-U74-C8:
 * lp_accessibility_parse / lp_accessibility_serialize may be
 * added later and carry no count — U-63 / LOD-resolver
 * standing).
 *
 * STATUS (Dec 1, 2026): same as the login surface — the base
 * does NOT yet export these symbols. These declarations are
 * the TARGET CONTRACT the base-side export must satisfy.
 */

/* Format header line, byte-exact (spec §6.1). */
#define LP_ACCESSIBILITY_FORMAT_HEADER "# linkpoint-accessibility-settings v1"

/* Text scale (spec §2.1): system = follow the system / Qt font
 * (1.0x on Linux, D-A11Y-L9); large 1.25x; extra_large 1.50x. */
#define LP_ACCESSIBILITY_TEXT_SCALE_SYSTEM 0
#define LP_ACCESSIBILITY_TEXT_SCALE_LARGE 1
#define LP_ACCESSIBILITY_TEXT_SCALE_EXTRA_LARGE 2
#define LP_ACCESSIBILITY_TEXT_SCALE_LARGE_FACTOR 1.25f
#define LP_ACCESSIBILITY_TEXT_SCALE_EXTRA_LARGE_FACTOR 1.50f

/* Colourblind preset (spec §2.2): off default; one Okabe-Ito
 * mapping is applied by all three presets in v1 (D-A11Y-L3). */
#define LP_ACCESSIBILITY_COLOURBLIND_OFF 0
#define LP_ACCESSIBILITY_COLOURBLIND_PROTAN 1
#define LP_ACCESSIBILITY_COLOURBLIND_DEUTAN 2
#define LP_ACCESSIBILITY_COLOURBLIND_TRITAN 3

/* Captions mode: unavailable is the ONLY v1 value (D-A11Y-L4). */
#define LP_ACCESSIBILITY_CAPTIONS_UNAVAILABLE 0

/* Hold↔toggle (spec §4.3): HOLD is the default for every action. */
#define LP_ACCESSIBILITY_HOLD 0
#define LP_ACCESSIBILITY_TOGGLE 1

/* Comfort field of view (spec §2.5): Standard is the official
 * CameraAngle, 60 degrees. Narrow is unpinned (D-A11Y-L7). */
#define LP_ACCESSIBILITY_FOV_STANDARD 0
#define LP_ACCESSIBILITY_FOV_NARROW 1
#define LP_ACCESSIBILITY_FOV_STANDARD_DEGREES 60.0f

/* Okabe-Ito palette (Wong 2011, spec §2.2) — the eight colours
 * §3 assigns the cue roles from, and nothing else. */
#define LP_ACCESSIBILITY_OKABE_BLACK "#000000"
#define LP_ACCESSIBILITY_OKABE_ORANGE "#E69F00"
#define LP_ACCESSIBILITY_OKABE_SKY_BLUE "#56B4E9"
#define LP_ACCESSIBILITY_OKABE_BLUISH_GREEN "#009E73"
#define LP_ACCESSIBILITY_OKABE_YELLOW "#F0E442"
#define LP_ACCESSIBILITY_OKABE_BLUE "#0072B2"
#define LP_ACCESSIBILITY_OKABE_VERMILLION "#D55E00"
#define LP_ACCESSIBILITY_OKABE_REDDISH_PURPLE "#CC79A7"

/* Cue roles (spec §3). CHAT_SYSTEM is listed for completeness:
 * it is NEVER recoloured — the cue is the italic type style,
 * so lp_accessibility_cue_colour returns 0 for it. MINIMAP has
 * no host until U-79 lands, so it also returns 0 for now. */
#define LP_ACCESSIBILITY_CUE_CHAT_OTHER 0
#define LP_ACCESSIBILITY_CUE_CHAT_SELF 1
#define LP_ACCESSIBILITY_CUE_CHAT_OBJECT 2
#define LP_ACCESSIBILITY_CUE_CHAT_SYSTEM 3
#define LP_ACCESSIBILITY_CUE_RADAR_FRIEND 4
#define LP_ACCESSIBILITY_CUE_RADAR_STRANGER 5
#define LP_ACCESSIBILITY_CUE_SPEAKING 6
#define LP_ACCESSIBILITY_CUE_VOICE_METER 7
#define LP_ACCESSIBILITY_CUE_NAME_TAG 8
#define LP_ACCESSIBILITY_CUE_CAMERA_PRESET 9
#define LP_ACCESSIBILITY_CUE_MINIMAP 10

/* Remap actions (spec §4.2). Labels are the viewer's exact
 * strings (GameControl.kt KDoc) — do not rename them. */
#define LP_ACCESSIBILITY_ACTION_WALK_FORWARD 0
#define LP_ACCESSIBILITY_ACTION_WALK_BACK 1
#define LP_ACCESSIBILITY_ACTION_STRAFE_LEFT 2
#define LP_ACCESSIBILITY_ACTION_STRAFE_RIGHT 3
#define LP_ACCESSIBILITY_ACTION_TURN_LEFT 4
#define LP_ACCESSIBILITY_ACTION_TURN_RIGHT 5
#define LP_ACCESSIBILITY_ACTION_JUMP 6
#define LP_ACCESSIBILITY_ACTION_FLY_UP 7
#define LP_ACCESSIBILITY_ACTION_FLY_DOWN 8
#define LP_ACCESSIBILITY_ACTION_RUN 9
#define LP_ACCESSIBILITY_ACTION_MOUSELOOK 10
#define LP_ACCESSIBILITY_ACTION_CAMERA_ORBIT 11
#define LP_ACCESSIBILITY_ACTION_PUSH_TO_TALK 12
#define LP_ACCESSIBILITY_ACTION_SIT_STAND 13

/* LpAccessibilitySettings — mirrors the base claim's
 * AccessibilitySettings (five fields, D-U74-B2) exactly. The
 * per-account file format is `# linkpoint-accessibility-settings
 * v1` + five `key=value` lines, in struct order; parse is
 * fail-safe (unknown keys ignored, bad values fall back to
 * their defaults — a corrupt file can never silently blind
 * the client or silently enable a preset). */
typedef struct LpAccessibilitySettings {
    int32_t colourblind;    /* LpAccessibilityColourblindPreset */
    int32_t high_contrast;  /* 0/1; the toggle is DISABLED in M2 */
    int32_t text_scale;     /* LpAccessibilityTextScale */
    int32_t reduce_motion;  /* 0/1; UI motion only, never light fades */
    int32_t captions_mode;  /* LpAccessibilityCaptionsMode: unavailable in v1 */
} LpAccessibilitySettings;

/*
 * lp_accessibility_default_settings — fill `out` with the fresh
 * install defaults: colourblind off, high_contrast false,
 * text_scale system, reduce_motion false, captions_mode
 * unavailable. Returns 0 on success, 1 when out is NULL.
 */
int lp_accessibility_default_settings(LpAccessibilitySettings* out);

/*
 * lp_accessibility_settings_valid — 1 when every field is in
 * range (colourblind 0..3, text_scale 0..2, captions_mode is
 * unavailable, both booleans 0/1), 0 otherwise (NULL included).
 * NOTE: high_contrast=true is VALID here even though the M2
 * toggle is disabled — the field exists and the core format
 * accepts it; the shell simply never writes true while the
 * toggle is disabled (no file is written while disabled).
 */
int lp_accessibility_settings_valid(const LpAccessibilitySettings* settings);

/*
 * lp_accessibility_text_scale_factor — the multiplier for a text
 * scale value: system 1.0, large 1.25, extra_large 1.50 (spec
 * §2.1). An out-of-range value fails safe to 1.0 (system).
 */
float lp_accessibility_text_scale_factor(int32_t text_scale);

/*
 * lp_accessibility_scaled_pt — base_pt scaled by the text-scale
 * factor (spec §10 T2/T3 goldens: 16 pt -> 20.0 / 24.0; chat
 * 14 pt -> 17.5 / 21.0; caption 12 pt -> 15.0 / 18.0). A
 * negative base_pt returns -1.0f.
 */
float lp_accessibility_scaled_pt(float base_pt, int32_t text_scale);

/*
 * lp_accessibility_cue_colour — the Okabe-Ito colour for a cue
 * under a colourblind preset (spec §3; one mapping for all
 * three presets in v1, D-A11Y-L3). Writes "#RRGGBB" into
 * out_hex (8 bytes incl. the NUL) and returns 1. Returns 0
 * and writes nothing when the preset is off (no remap — the
 * shell keeps its default token role), when the cue is
 * CHAT_SYSTEM (the cue is italic type, never colour) or
 * MINIMAP (no host until U-79), or when the preset / cue is
 * out of range / out_hex is NULL.
 */
int lp_accessibility_cue_colour(int32_t colourblind, int32_t cue,
                                char out_hex[8]);

/*
 * lp_accessibility_parse — parse format text into `out`
 * (fail-safe, spec §6.1 / base pre-stage D-U74-B2). Blank
 * lines, `#` comments and unknown keys are ignored; a missing
 * or unparseable value fails safe to its default; an unknown
 * enum value fails safe to its default, NOT kept verbatim. A
 * header-only text or an empty text parses to the defaults.
 * Returns 1 on success (the parse itself never fails — even
 * garbage yields the defaults), 0 when text or out is NULL.
 */
int lp_accessibility_parse(const char* text,
                           LpAccessibilitySettings* out);

/*
 * lp_accessibility_serialize — write `settings` as format text:
 * the header line, then the five `key=value` lines in struct
 * order, each terminated by '\n' (including the last). Returns
 * 1 on success, 0 when settings or out is NULL or capacity is
 * too small. serialize -> parse -> serialize is byte-identical
 * (spec T14).
 */
int lp_accessibility_serialize(const LpAccessibilitySettings* settings,
                               char* out, size_t capacity);

/*
 * lp_accessibility_action_toggleable — 1 when the action has a
 * meaningful toggle (spec §4.3): walk forward/back, fly up/down,
 * run (sprint), mouselook, camera orbit, push-to-talk. 0 for the
 * hold-only actions (strafe, turn, jump, sit/stand — a toggle on
 * Jump would latch the avatar into the air) and for unknown
 * actions.
 */
int lp_accessibility_action_toggleable(int32_t action);

/*
 * lp_accessibility_resolve_hold_toggle — the hold↔toggle choice
 * that takes effect: the requested value when the action is
 * toggleable, HOLD otherwise (spec §4.3). An unknown action
 * resolves to HOLD. `requested` must be HOLD or TOGGLE;
 * anything else resolves to HOLD.
 */
int lp_accessibility_resolve_hold_toggle(int32_t action,
                                         int32_t requested);

/*
 * lp_accessibility_default_key — the default VirtualKey name
 * for an action (spec §4.2, "WASD + QE"): Walk forward KeyW,
 * Walk back KeyS, Strafe left KeyA, Strafe right KeyD, Turn
 * left KeyQ, Turn right KeyE. Returns "" for the other actions
 * (jump / fly / run / mouselook / camera orbit / push-to-talk /
 * sit-stand have no default pinned in this contract — the
 * shell's keyboard handler keeps its existing key) and for
 * unknown actions. Only Walk forward -> KeyW is fixture-pinned
 * (game-controller §9 fixture); the other five are the
 * canonical WASD+QE reading of §4.2 (D-A11Y-L6).
 */
const char* lp_accessibility_default_key(int32_t action);

/*
 * lp_accessibility_binding_conflicts — the §4.4 predicate: 1
 * when two DIFFERENT actions are bound to the SAME non-empty
 * key (one key bound to two actions — the capture must show
 * the banner with Swap / Replace / Cancel, never silently
 * steal), 0 otherwise (same action, different keys, an empty
 * key, or a NULL key). The banner UI is Qt-side; this is the
 * predicate it applies.
 */
int lp_accessibility_binding_conflicts(int32_t action_a,
                                       const char* key_a,
                                       int32_t action_b,
                                       const char* key_b);

/*
 * lp_accessibility_capability — the spec §8 capability table:
 * 1 when the row is live in M2, 0 when it is disabled or
 * never-live in v1, -1 for an unknown key (NULL included).
 * Keys: "accessibility_text_scale" 1, "accessibility_
 * colourblind" 1, "accessibility_high_contrast" 0,
 * "accessibility_reduce_motion" 1, "accessibility_remap" 1,
 * "accessibility_comfort_fov" 1, "accessibility_captions" 0.
 * "large_type" returns -1: it is STRUCK, replaced by the
 * text-scale key (spec §8).
 */
int lp_accessibility_capability(const char* key);

/*
 * lp_accessibility_fov_degrees — the comfort-FOV angle in
 * degrees (spec §2.5): Standard is the official CameraAngle,
 * 60.0. Narrow returns -1.0f — the value is unpinned
 * (D-A11Y-L7); the select offers Standard only until the pin
 * lands. Unknown values return -1.0f.
 */
float lp_accessibility_fov_degrees(int32_t fov);

/*
 * lp_accessibility_director_smoothing_factor — the U-66
 * Director lock-smoothing per-frame factor for a frame delta
 * `frame_dt_seconds` (spec §5 / T10): with reduce_motion ON
 * the factor is 0.0 — the lock snaps per step; with it OFF
 * the factor is 1 - exp(-dt / 0.15) (0.15 s smoothing;
 * 0.1052 at 60 fps). A frame delta <= 0 returns 0.0. The
 * E-3 0.2 s light fade is NEVER gated by this factor (it is
 * a light, not UI motion) and replay playback speed is never
 * gated (content, not motion).
 */
float lp_accessibility_director_smoothing_factor(int32_t reduce_motion,
                                                 float frame_dt_seconds);

/*
 * lp_accessibility_get_settings — read the session's stored
 * accessibility settings as format text (spec §8, D-A11Y-L1).
 * Writes the `# linkpoint-accessibility-settings v1` text into
 * `out` (at most capacity bytes) and `*required` to the full
 * text length; returns LP_NOT_LINKED until the export lands
 * (the stub echoes the DEFAULT serialisation, never a live
 * value), LP_INVALID_ARGUMENT for a NULL out / NULL required
 * or a capacity too small to hold the text (*required is still
 * set to the needed length in that case).
 */
LpStatus lp_accessibility_get_settings(char* out, size_t capacity,
                                       size_t* required);

/*
 * lp_accessibility_set_settings — replace the session's
 * accessibility settings with the format `text` (spec §8,
 * D-A11Y-L1). The core fail-safe-parses the text and applies
 * reduce_motion to the Director gate + holds the rest in
 * session state; last-write-wins; never blocks on the
 * network. The setter never refuses on content (fail-safe
 * parse IS the validation — D-U74-C4). Returns LP_NOT_LINKED
 * until the export lands (D-A11Y-L2: the spec names the
 * no-session return LP_NOT_CONNECTED; this header has no
 * such enumerator), LP_INVALID_ARGUMENT for a NULL text.
 */
LpStatus lp_accessibility_set_settings(const char* text);

/* ---- Live minimap + waypoints (U-79, design §14) ------------------- */
/*
 * Live minimap + one waypoint slot — design §14 U-79, grounded in
 * the Windows WinUI 3 shell spec (Session 222,
 * `u79-shell-spec.md` §§0–17, 790 lines) and translated to Linux
 * parameters here. The full Linux consumption (M2 strip in the MAP
 * tab, M3 overlay as specified-not-built, marker-kind table,
 * waypoint set paths, persistence, text-mode MARKERS section,
 * test vectors T1–T16, live legs L1–L6) is in
 * docs/U79-MINIMAP-WAYPOINTS-PARAMETERS.md.
 *
 * What U-79 is: the layer on top of the minimap SL already ships —
 * a persistent waypoint, a party marker distinct from a friend dot,
 * a ping pin (U-75), a route/bearing line, off-region dots on the
 * minimap itself. The official viewer's Mini-Map floater shape is
 * the reference (yellow self dot + cone of light, zoom
 * Close/Medium/Far, Rotate preference, green dots for other
 * residents with altitude shape `^`/`v`, double-click to teleport);
 * this contract takes the shape and the M2/M3 split, never the
 * WinUI 3 controls.
 *
 * Base pins (read-only, local base-seed HEAD 9ab9dd4 — the same
 * pins the Windows spec re-verified live at that HEAD):
 *   - net/Messages.kt:1667 CoarseLocationUpdate decode arm,
 *     :1713 MapBlockReply, :411 MapBlockInfo (x, y, name, access,
 *     regionFlags, waterHeight, agents, mapImageId).
 *   - tools/MapTiles.kt:8 around(), :20 tileUrl()
 *     ("https://map.secondlife.com/map-1-$x-$y-objects.jpg"),
 *     :22 WATER_COLOR 0xFF1B3A5C.
 *   - ViewerSession.kt:113–114 _nearby / nearby StateFlow,
 *     :2654 avatarRootPosition(id) (private; the U-66 helper —
 *     the minimap consumes it, never re-derives it),
 *     :3109 applyCoarse (CoarseLocations → _nearby, sorted by
 *     distance), :5058 teleport(regionName, x, y, z) (NAME-based
 *     — MapNameRequest round trip, see below), :5075 handle
 *     math ((block.x * 256L) shl 32) or (block.y * 256L),
 *     :5132 bodyYawRadians (0 faces east — compass convention
 *     UNVERIFIED, see ROTATE below).
 *   - model/Models.kt:60 SEE_ON_MAP = 2, :69 givenSeeOnMap,
 *     :75 hasSeeOnMap, :80 NearbyAvatar (id, name, x, y, z,
 *     distance) — x/y/z ints, z already ×4 to metres.
 * Zero waypoint / marker / ping / beacon types exist in
 * commonMain (re-grepped this cycle) — the marker layer, not
 * the data, is what is missing.
 *
 * COUNTED NAMES (this section): +4, PROPOSED-ONLY — the freeze
 * moves 216 -> 220 standalone / 226 -> 230 standing order.
 * The four names are the pre-stage shape the Windows spec §12
 * records (0 new events + 1 capabilities getter + 3 actions,
 * provisionally +4 → 177 / 243 in the Windows freeze chain):
 *   lp_minimap_capabilities_json,
 *   lp_minimap_waypoint_set, lp_minimap_waypoint_clear,
 *   lp_minimap_waypoint_teleport.
 * They are PROPOSED-ONLY until the U-79 C-ABI claim freezes
 * them (D-U79-S3 gate: base half first, then the C-ABI claim).
 * The claim may fold the capabilities keys into
 * lp_map_capabilities_json instead of a standalone getter
 * (spec §12 alternative) — one owner per key either way
 * (audit C10). The spellings here are this shell's provisional
 * proposal, following this header's lp_<surface>_<verb>
 * convention and the spec's model verbs (setWaypoint /
 * clearWaypoint / teleportToWaypoint); the pre-stage assigns
 * the final names.
 *
 * DELIBERATELY NOT DECLARED (recorded, not faked):
 *   - NO lp_minimap_waypoint_get. The waypoint is read from
 *     lp_ping_json's `waypoint` field (U-75 §8) — one owner per
 *     key (audit C10), never duplicated into a minimap getter
 *     (K-U79-6: the U-75 WAYPOINT row IS the own-waypoint row).
 *     Linux has NO lp_ping_json yet (no U-75 surface in this
 *     header) — the read path is a U-75 dependency, recorded
 *     here and in the parameters doc, not minted as a second
 *     getter. Until U-75 lands, the shell holds the waypoint
 *     in its own session-local slot (the M2 fallback, spec
 *     §6.6) and the file format below is the per-account store.
 *   - NO lp_region_json / lp_map_snapshot_json / lp_map_lookup.
 *     Self position + region name/handle come from RegionInfo
 *     and MapBlockInfo comes from the MAP · 1030 surface
 *     (spec §3) — those getters are owned by the map/teleport
 *     surfaces, not minted here. This header already has
 *     lp_nearby_json (the nearby snapshot, the marker feed)
 *     and lp_teleport (name-based); the minimap consumes
 *     those, it does not re-declare them.
 *   - NO lp_party_* getter. The party snapshot is U-78's
 *     surface (§8 gating: SEE_ON_MAP bit 2 needs the online
 *     bit with it — rightsHas 3 → located, 1/2/0 → hidden;
 *     off-region members show no dot, ever).
 *   - NO lp_minimap_rotate_* and NO heading symbol. ROTATE is
 *     M3-gated (spec §4.3, D-U79-4): bodyYawRadians exists at
 *     ViewerSession.kt:5132 but the compass convention is
 *     unverified (G-U79-12, map spec §7). The M2 minimap is
 *     north-up only; the ROTATE toggle is shown disabled with
 *     the honest line `Rotate arrives with the 3D view — no
 *     heading source yet.` The shell never rotates by a
 *     guessed heading, and never shows a north indicator
 *     pointing anywhere but north in M2. The self marker is a
 *     plain dot in M2 — no arrow, no FOV wedge (D-U79-5).
 *   - NO teleport synthesis. lp_teleport(region_name, …) is
 *     name-based and pays a MapNameRequest round trip
 *     (ViewerSession.kt:5058–5075). The waypoint verb takes
 *     the region handle directly (D-U79-S6) — the handle is
 *     already known, the round trip would re-resolve a name
 *     the waypoint already resolved. TELEPORT TO WAYPOINT is
 *     claim-gated (D-U79-8): until the claim lands the
 *     direct-handle verb the row never offers TELEPORT (the
 *     map spec's U-75 M2 rule stands — K-U79-3) and a
 *     double-click sets the waypoint only (§6.4).
 *   - NO new event kind. Refresh rides LP_EVENT_NEARBY
 *     (kind 3) + LP_EVENT_REGION (kind 7) + LP_EVENT_PING
 *     (U-75 — "the waypoint changed" is one of its triggers)
 *     + the 1 s poll (spec §4.7): ping expiry from
 *     expires_at_ms, waypoint arrival from the live distance,
 *     edge-clamp labels from the live positions.
 *   - NO minimap object blocks (cyan/fuchsia/grey SL legend)
 *     — no feed (G-U79-11, out of v1). NO region-offline red
 *     — the minimap shows the honest `Not connected` state
 *     when disconnected. NO second self marker for the camera
 *     (spectator centring is D-U79-9, this spec's own call —
 *     the minimap centres on the spectated subject while
 *     spectating, §5.7).
 *   - NO beacon symbol. The beacon column is M3 (§6.7) —
 *     no 3D view in M2, so there is no beacon in M2.
 *   - NO lp_minimap_tile_fetch / tile-cache symbol. The tile
 *     image comes from MapTiles.tileUrl(x, y), fetched
 *     shell-side with the map spec §6.3 rules (disk cache,
 *     cached tile shown while its refresh is in flight, a
 *     failed fetch shows the vector fallback — never a
 *     broken-image icon). On OpenSim the vector fallback is
 *     the NORMAL rendering, not an error state: water colour
 *     + border + name label, status line `vector grid — no
 *     map tiles on this grid`. The mapImageId route is out
 *     of M2 (map spec §6.4 — needs the texture pipeline).
 *
 * Pure helpers in this section (lp_minimap_project,
 * lp_minimap_bearing_degrees, lp_minimap_distance_m,
 * lp_minimap_direction_word, lp_minimap_edge_clamp,
 * lp_minimap_region_handle, lp_minimap_arrival,
 * lp_minimap_altitude_mark, lp_minimap_zoom_span_m,
 * lp_minimap_waypoint_serialize / parse) are computed FOR
 * REAL by the stub — they are shell-side math pinned by the
 * spec's survey vectors T1–T7, not base state. The four
 * counted session verbs fail honestly (LP_NOT_LINKED) until
 * the export lands; the capabilities getter echoes the
 * all-false JSON (never a live value).
 */

/* Zoom steps (spec §4.2, D-U79-3): fixed spans as the shell's
 * constants, default MEDIUM. The exact SL Close/Medium/Far
 * metre spans are UNPINNED (O353.2, G-U79-1) — the shell never
 * presents its steps as the SL values. If the claim pins
 * different values, the three steps change to the SL values
 * and this section is corrected then. Zoom is a span change
 * only — it never re-fetches tiles (the minimap shows one
 * tile, stretched to the span). */
typedef enum LpMinimapZoom {
    LP_MINIMAP_ZOOM_CLOSE = 0,
    LP_MINIMAP_ZOOM_MEDIUM = 1,
    LP_MINIMAP_ZOOM_FAR = 2
} LpMinimapZoom;

#define LP_MINIMAP_ZOOM_CLOSE_SPAN_M  64.0f
#define LP_MINIMAP_ZOOM_MEDIUM_SPAN_M 128.0f
#define LP_MINIMAP_ZOOM_FAR_SPAN_M    256.0f
#define LP_MINIMAP_ZOOM_DEFAULT       LP_MINIMAP_ZOOM_MEDIUM

/* Arrival radius (spec §6.1): PROPOSED 4 m — SL's world-map
 * beacon clears "within a few meters", unpinned (O353.4,
 * G-U79-3). When the live distance from RegionInfo.position
 * drops below 4 m the waypoint clears (survey T7: 3.61 m →
 * clear, 5 m → keep). Setting a new waypoint replaces the
 * old one (FFXIV Flag rule — one at a time, no queue, no
 * history). */
#define LP_MINIMAP_ARRIVAL_RADIUS_M 4.0f

/* Altitude-mark threshold (spec §4.5): PROPOSED 10 m
 * (O353.3, G-U79-2): dz >= +10 m → `^`, dz <= -10 m → `v`,
 * inside ±10 m → plain dot (survey T7). The mark rides the
 * marker shape, never colour alone. The claim pins it. */
#define LP_MINIMAP_ALTITUDE_THRESHOLD_M 10.0f

/* Ping-pin lifetime (spec §9, U-75 survey): the pin lives
 * while the ping is live (8 s) and dies with it — expiry is
 * derived from expires_at_ms on the 1 s poll, no expiry
 * event. A person-ping is a position snapshot, never a live
 * track — the pin stays where the ping was sent even if the
 * sender moves. */
#define LP_MINIMAP_PING_TTL_MS 8000

/* Waypoint set path (spec §6.2). A waypoint is NOT a
 * landmark (TELEPORT · 1040): landmarks are inventory items
 * (assetType 3) that teleport; waypoints are session-local
 * pins that do not teleport — until the claim lands the
 * direct-handle verb (§6.5). */
typedef enum LpMinimapWaypointSource {
    LP_MINIMAP_WAYPOINT_MAP_TAP = 0,      /* tap the minimap canvas — same-region only */
    LP_MINIMAP_WAYPOINT_CHAT_LINK = 1,    /* secondlife://<region>/<x>/<y>/<z> — any region */
    LP_MINIMAP_WAYPOINT_PROMOTED_PING = 2 /* PROMOTE TO WAYPOINT (U-75 §5.3/§6.1) */
} LpMinimapWaypointSource;

/* LpMinimapWaypoint — one slot, shared by U-75 and U-79
 * (D-U79-S5 / F-U79-S8). Region handle + x/y/z + source +
 * created time (spec §6.1, F353.7). `sender`/`type` are
 * meaningful only for a promoted ping (the promoted
 * waypoint keeps its sender + type in the row:
 * `WAYPOINT · <sender> <TYPE> <x, y, z> · <N> m`); they are
 * empty strings otherwise. Persists until cleared,
 * replaced, or arrival. A cross-region waypoint carries a
 * region name + a bearing line, never a dot (§6.3) — the
 * bearing is a REGION bearing (from the two regions' grid
 * positions), not a position bearing, and the row says so;
 * the shell never shows a distance more precise than the
 * region-to-region distance for it. */
typedef struct LpMinimapWaypoint {
    int64_t region_handle;
    char region_name[256];
    float x;
    float y;
    float z;
    int32_t source; /* LpMinimapWaypointSource */
    int64_t created_ms;
    char sender[256];
    char type[32];
} LpMinimapWaypoint;

/* Marker kinds (spec §5). Markers are never colour-only
 * (U-74 F347.5 — shape + label per marker; the U-74 cue
 * table's radar rows are the same two shapes, applied here):
 * self = filled circle + white ring + `YOU`; friend =
 * filled circle + name on hover/select; other resident =
 * hollow diamond + name; party = filled circle with a
 * double ring + name, leader carries the `LEADER` word tag;
 * ping pin = pin glyph + type word; waypoint flag = flag
 * glyph + bearing line + distance; edge arrow = triangle at
 * the edge circle + `<N> m` label. A party member who is
 * also a friend shows the party shape, not the friend
 * shape — one marker per avatar, the party kind wins. */
typedef enum LpMinimapMarkerKind {
    LP_MINIMAP_MARKER_SELF = 0,
    LP_MINIMAP_MARKER_FRIEND = 1,
    LP_MINIMAP_MARKER_OTHER = 2,
    LP_MINIMAP_MARKER_PARTY = 3,
    LP_MINIMAP_MARKER_PING_PIN = 4,
    LP_MINIMAP_MARKER_WAYPOINT_FLAG = 5,
    LP_MINIMAP_MARKER_EDGE_ARROW = 6
} LpMinimapMarkerKind;

/* LpMinimapMarker — one marker on the minimap. Positions are
 * region-local metres (floats; CoarseLocation axes are u8
 * 0–255 at 1 m steps, z ×4 to metres — spec §4.1). `px`/`py`
 * are canvas coordinates from lp_minimap_project (unclamped
 * when the marker is off-map; lp_minimap_edge_clamp gives
 * the edge-circle position). `altitude_mark` is '^' (0x5E),
 * 'v' (0x76), or 0. `edge_clamped` is 1 when the marker
 * renders as an edge arrow, 0 when it renders in-map.
 * `leader` is 1 only for a party leader (the LEADER word
 * tag — a word, never colour alone). The shell never draws
 * a marker from invented data: every avatar in the region
 * is visible by design (the official viewer's green dots —
 * F353.9), SEE_ON_MAP does NOT gate the in-region minimap
 * (it governs the world-map friend lookup across regions);
 * off-region party members show no dot, ever (§8). */
typedef struct LpMinimapMarker {
    int32_t kind; /* LpMinimapMarkerKind */
    char id[64];
    char name[256];
    float x;
    float y;
    float z;
    float distance_m;
    float bearing_deg;
    int32_t altitude_mark;
    int32_t edge_clamped;
    int32_t leader;
    float px;
    float py;
} LpMinimapMarker;

/*
 * lp_minimap_zoom_span_m — the span in metres for a zoom
 * step (spec §4.2): CLOSE 64, MEDIUM 128, FAR 256.
 * Returns the span, or -1.0f for an unknown zoom value.
 * Pure helper: computed for real by the stub.
 */
float lp_minimap_zoom_span_m(int32_t zoom);

/*
 * lp_minimap_bearing_degrees — bearing from north,
 * clockwise (spec §4.1, survey T4): atan2(dx, dy),
 * normalised to [0, 360). (128,128)->(200,200) = 45° (NE);
 * due-west = 270°. Pure helper: computed for real by the
 * stub. Returns -1.0f for NaN inputs.
 */
float lp_minimap_bearing_degrees(float dx, float dy);

/*
 * lp_minimap_distance_m — straight-line distance in metres
 * (spec §4.1, survey T4): hypot(dx, dy). (128,128)->(200,200)
 * = 101.82 m. Pure helper: computed for real by the stub.
 * Returns -1.0f for NaN inputs.
 */
float lp_minimap_distance_m(float dx, float dy);

/*
 * lp_minimap_direction_word — the 8-way direction word from
 * a bearing (spec §10): N/NE/E/SE/S/SW/W/NW, 22.5° sectors
 * with N centred on 0°. Returns a pointer to a static
 * string ("N", "NE", "E", "SE", "S", "SW", "W", "NW"), or
 * "?" for a NaN/out-of-range bearing. Pure helper:
 * computed for real by the stub.
 */
const char* lp_minimap_direction_word(float bearing_deg);

/*
 * lp_minimap_project — north-up mapping (spec §4.1, survey
 * T1): px = centre + dx*scale, py = centre − dy*scale
 * (north is +y, screen y flips), centre = canvas_px / 2,
 * scale = canvas_px / span_m. Fills the px/py outputs (which may lie
 * outside the canvas when the marker is off-map — the
 * caller clamps with lp_minimap_edge_clamp). Returns 1
 * when the point lies inside the edge circle (distance <=
 * span_m / 2), 0 when it is outside, -1 for invalid
 * arguments (NULL out, span_m <= 0, canvas_px <= 0, NaN).
 * Pure helper: computed for real by the stub.
 */
int lp_minimap_project(float dx, float dy, float span_m,
                       float canvas_px, float* px, float* py);

/*
 * lp_minimap_edge_clamp — clamp an off-map marker to the
 * edge circle (spec §5.5, survey T3): the edge circle has
 * radius canvas_px / 2 around the canvas centre. Fills
 * the cx/cy outputs with the clamped position. Returns 1 when the
 * point was moved (it renders as a triangle pointing
 * outward + a `<N> m` label), 0 when it was already inside
 * (copied unchanged), -1 for invalid arguments. Pure
 * helper: computed for real by the stub.
 */
int lp_minimap_edge_clamp(float px, float py, float canvas_px,
                          float* cx, float* cy);

/*
 * lp_minimap_region_handle — region handle from a MapBlock
 * (spec §4.1, ViewerSession.kt:5075):
 * ((blockX * 256L) << 32) | (blockY * 256L).
 * Survey T6: block (1000,1000) → 1099511628032000;
 * block (0,0) → 0. The shell computes a handle from a
 * MapBlockInfo with this pinned math — no new lookup verb
 * is needed for chat-link waypoints; the shell resolves the
 * name with the existing lp_map_lookup first (spec §12).
 * Pure helper: computed for real by the stub.
 */
int64_t lp_minimap_region_handle(int32_t block_x, int32_t block_y);

/*
 * lp_minimap_arrival — has the avatar arrived at the
 * waypoint (spec §6.1, survey T7)? Returns 1 when
 * distance_m < LP_MINIMAP_ARRIVAL_RADIUS_M (4 m), 0 when
 * it has not, -1 for a negative/NaN distance. Pure helper:
 * computed for real by the stub.
 */
int lp_minimap_arrival(float distance_m);

/*
 * lp_minimap_altitude_mark — the altitude mark for a
 * marker (spec §4.5, survey T7): dz >= +10 m → '^' (94),
 * dz <= -10 m → 'v' (118), inside ±10 m → 0 (plain dot).
 * The threshold is the survey's proposal (O353.3, G-U79-2);
 * the claim pins it. Pure helper: computed for real by the
 * stub.
 */
int32_t lp_minimap_altitude_mark(float dz);

/*
 * lp_minimap_waypoint_serialize — write a waypoint as the
 * per-account file text (spec §6.6, proposed, claim
 * decides — D-U79-11 / O353.5 / G-U79-4):
 *   # linkpoint-waypoint v1
 *   region_handle=<int64>
 *   region_name=<name>
 *   x=<float>
 *   y=<float>
 *   z=<float>
 *   source=map-tap|chat-link|promoted-ping
 *   sender=<name or empty>
 *   type=<type or empty>
 *   created_ms=<int64>
 * One waypoint per account, written on set/clear. Until the
 * claim decides, the waypoint is session-local and clears on
 * logout — the file is the PROPOSED store, not a landed one.
 * The shell never persists a waypoint to a shared or
 * grid-visible store (spec §11). Writes at most capacity
 * bytes into `out` and `*required` to the full text length;
 * returns 0 on success, 1 when the buffer is too small
 * (*required is still set), -1 for invalid arguments.
 * Pure helper: computed for real by the stub.
 */
int lp_minimap_waypoint_serialize(const LpMinimapWaypoint* wp,
                                  char* out, size_t capacity,
                                  size_t* required);

/*
 * lp_minimap_waypoint_parse — fail-safe-parse the
 * per-account waypoint file text into `out`. A corrupt or
 * empty file means NO waypoint (out is zeroed, return 1) —
 * never a guessed position, never a crash. Unknown fields
 * are ignored; a missing region_handle or an unparsable
 * number fails the whole parse (return 1, out zeroed).
 * Returns 0 on success, 1 when there is no waypoint to
 * load, -1 for invalid arguments (NULL text / NULL out).
 * Pure helper: computed for real by the stub.
 */
int lp_minimap_waypoint_parse(const char* text,
                              LpMinimapWaypoint* wp);

/*
 * lp_minimap_capabilities_json — the minimap capabilities
 * getter (spec §12, PROPOSED-ONLY, counted name 1 of 4).
 * Flat snake_case booleans per audit C7:
 *   { "minimap": bool, "waypoint_set": bool,
 *     "waypoint_teleport": bool, "rotate": bool,
 *     "edge_indicator": bool, "markers": bool,
 *     "party_markers": bool, "ping_pins": bool }
 * The `minimap_pin` key in lp_ping_capabilities_json flips
 * with U-79 (U-75 §8) — until the claim lands it reads
 * false and the pins are not drawn. The alternative the
 * pre-stage may take is folding these keys into
 * lp_map_capabilities_json (the minimap lives in MAP ·
 * 1030) instead of a standalone getter — one owner per key
 * either way. Fills `out` (NUL-terminated JSON); returns
 * LP_NOT_LINKED until the export lands (the stub echoes the
 * all-false JSON, never a live value), LP_INVALID_ARGUMENT
 * for a NULL out or a too-small buffer. M2 honest values
 * once landed: minimap/waypoint_set/edge_indicator/markers/
 * party_markers/ping_pins true, waypoint_teleport false
 * (claim-gated), rotate false (M3-gated).
 */
LpStatus lp_minimap_capabilities_json(char* out, size_t out_len);

/*
 * lp_minimap_waypoint_set — set the one waypoint slot
 * (spec §6.2, PROPOSED-ONLY, counted name 2 of 4). The
 * set paths: map tap (same-region only — the tapped point
 * becomes region-local (x, y) at the avatar's z; the
 * minimap shows only the current region, so a tap can
 * never set a cross-region waypoint), full-map tap (only
 * when the tapped tile IS the current region — otherwise
 * the tap selects the region, it does not set a waypoint),
 * chat coordinate link (any region — the SLURL carries
 * region + coords; the shell reuses the teleport spec's §4
 * resolver, it does not re-implement SLURL parsing),
 * promoted ping (U-75 §5.3/§6.1 — a ping becomes a
 * waypoint only when the receiver promotes it; a ping on
 * its own stays transient, 8 s). Setting a new waypoint
 * replaces the old one. Returns LP_NOT_LINKED until the
 * export lands, LP_INVALID_ARGUMENT for a NULL/empty
 * region_name, an out-of-range source, or a NaN
 * coordinate. This is the map-tap / chat-link set path —
 * NOT a second store: the stored waypoint stays owned by
 * lp_ping_json (U-75 §8, audit C10) once that surface
 * lands on Linux.
 */
LpStatus lp_minimap_waypoint_set(int64_t region_handle,
                                 const char* region_name,
                                 float x, float y, float z,
                                 int32_t source);

/*
 * lp_minimap_waypoint_clear — clear the one waypoint slot
 * (spec §6.1, PROPOSED-ONLY, counted name 3 of 4). Also
 * fires on arrival (< 4 m) and on replace. Returns
 * LP_NOT_LINKED until the export lands. The WAYPOINT row
 * returns to its empty state (`No waypoint — promote a
 * ping from chat to set one.`).
 */
LpStatus lp_minimap_waypoint_clear(void);

/*
 * lp_minimap_waypoint_teleport — teleport to the waypoint
 * using its region handle directly (spec §6.5, PROPOSED-ONLY,
 * counted name 4 of 4). CLAIM-GATED (D-U79-8): the verb name
 * is the claim's (O-U79-S4, G-U79-9) — this spelling is the
 * provisional proposal, the claim assigns the final name.
 * Until the claim lands it, the WAYPOINT row never offers
 * TELEPORT and a double-click sets the waypoint only. The
 * verb takes the waypoint's region handle directly — no
 * MapNameRequest round trip (D-U79-S6); the shell NEVER
 * synthesises it from lp_teleport(region_name, …). Uses the
 * standard teleport progress overlay and the CANCEL rule
 * (CANCEL is local-only, it never sends TeleportCancel).
 * Returns LP_NOT_LINKED until the export lands (and while
 * the claim has not landed the verb), LP_INVALID_ARGUMENT
 * when no waypoint is set.
 */
LpStatus lp_minimap_waypoint_teleport(void);
/* ---- Glow / bloom (E-5, design §6) --------------------------------- */
/*
 * Glow / bloom — design §6 E-5, CLOSED in the Android trunk
 * (session 256) and mirrored here as the Linux C ABI contract.
 * Pinned official viewer cf58687
 * (cf5868712b8a6cad93f7bdca550206a318f6c7fa); Filament 1.81
 * BloomOptions semantics from `filament/include/filament/
 * Options.h` at v1.81.0 (raw read 19:36 CST, Dec 1, 2026).
 * Trunk reference (READ-ONLY — the Android tree is dirty with
 * that loop's unverified session-256 work; nothing here was
 * copied from it, and no GlowTest result is cited): core
 * `Glow.kt` (`resolveGlowBloom`, `GlowSettings` at the twelve
 * viewer defaults) + `WorldRenderer.syncGlow`
 * (applied-options-gated, ~1/s environment cadence) +
 * `Prefs.glowOn` / `ViewerHost.glowOn` / Settings → Graphics
 * toggle. Design §6 is the authority; Glow.kt was checked
 * against it field-for-field this cycle and does NOT diverge
 * (same twelve defaults, same 512 / 4 / ADD / threshold-true
 * resolution, same delta formula, same inert-minLuminance
 * note) — no divergence to flag.
 *
 * Viewer chain (`indra/newview/pipeline.cpp`, 11,561 lines —
 * there is no `llpipeline.cpp` at this commit):
 * `renderFinalize` (`:8027`) runs `generateLuminance`
 * (`:8054`), `generateExposure` (`:8055`), `tonemap`
 * (`:8061`), then `generateGlow(&mPostPingMap)` (`:8076`)
 * and `combineGlow(source, target)` (`:8081`)
 * unconditionally every frame; the gate is inside
 * `generateGlow` (`:7370`, `if (sRenderGlow)` — else it just
 * clears `mGlow[1]`, so the combine adds black, a no-op).
 * `sRenderGlow` is set in
 * `LLViewerShaderMgr::setShaders()`
 * (`llviewershadermgr.cpp:579`) from the `RenderGlow`
 * setting, and forced false if the glow shaders fail to
 * load.
 *
 * `generateGlow` (`:7367–7475`): the extract reads the
 * TONEMAPPED final image (`mPostPingMap`, bound as
 * `DIFFUSE_MAP`, `:7405–7408`) — NOT the deferred emissive
 * buffer directly — and writes `mGlow[2]`; the blur
 * ping-pongs `mGlow[0]`/`mGlow[1]` with `gGlowProgram`,
 * first pass reading `mGlow[2]`, horizontal delta on even
 * passes, vertical on odd, ending in `mGlow[1]`;
 * `combineGlow` (`:7812–7831`) binds `DEFERRED_DIFFUSE` =
 * the tonemapped image and `DEFERRED_EMISSIVE` = `mGlow[1]`
 * and draws a screen triangle through
 * `gGlowCombineProgram`. The combine shader is
 * `class1/interface/glowcombineF.glsl` (38 lines, all
 * lowercase — the `class1/effects/glowCombineF.glsl` path
 * 404s at cf58687) and is a pure per-pixel addition:
 * `frag_color = texture(diffuseRect, tc) +
 * texture(emissiveRect, tc)` — no strength, clamping or
 * tonemapping.
 *
 * Extract (`class1/effects/glowExtractF.glsl`, 63 lines):
 * `lum = smoothstep(minLuminance, minLuminance + 1,
 * dot(col.rgb, lumWeights))`, `warmth` the same shape over
 * the max weighted channel; `frag_color.a = max(col.a,
 * mix(lum, warmth, warmthAmount) * maxExtractAlpha)`. The
 * `minLuminance` uniform is HARDCODED to 9999
 * (`pipeline.cpp:7381`) — the `RenderGlowMinLuminance`
 * setting (default 9999, `settings.xml:9018`) is never read
 * and is effectively inert — so at the defaults lum and
 * warmth are 0 and the extract alpha is just the image
 * alpha. The brightness auto-glow path never triggers at
 * the defaults; the glow that reaches the blur is the image
 * alpha, which the separate PASS_GLOW pass sets from the
 * per-face TE glow (see below). The noise/dither path binds
 * `mTrueNoiseMap` — a PROCEDURAL 128×128 texture
 * (`ll_frand()*2-1`, `GL_RGB16F`, `TFO_POINT`), created in
 * `createGLBuffers` — not an asset and not IMG_BLOOM1, so
 * there is no default UUID for it; it is on by default
 * (`RenderGlowNoise` = 1).
 *
 * Object side: a face registers into PASS_GLOW (or
 * PASS_GLTF_GLOW) when `!is_alpha && sRenderGlow &&
 * te->getGlow() > 0.f` (`llvovolume.cpp:6941–6948`) — glow
 * does NOT need fullbright. The TE glow becomes the alpha
 * of the per-vertex emissive attribute
 * (`LLColor4U(0, 0, 0, glow)`, `llface.cpp:2133–2151`, glow
 * scaled 0–255), and `rebuildGeom`
 * (`llvovolume.cpp:5917–5920`) adds MAP_EMISSIVE to every
 * vertex mask when any TE glows, to preserve batching. The
 * PBR opaque path does NOT consume TE glow:
 * `pbropaqueV.glsl` has no emissive vertex input and
 * `pbropaqueF.glsl:103–104/:119–120` emissive is material
 * `emissiveColor * emissiveMap` only (alpha 0) — TE glow's
 * rendering path is the separate glow pass, not the PBR
 * emissive output. The TYPE_EMISSIVE-alpha → image-alpha
 * formula IS now pinned — session 258 spec-capture, see
 * the remainder subsection below (legacy
 * `gDeferredEmissiveProgram`: `a = diffuse texture alpha
 * × vertex alpha`, additive alpha-only blend; PBR
 * `gPBRGlowProgram`: `frag alpha = max-channel of
 * emissiveColor × srgb(emissiveMap) × vertex alpha`;
 * alpha faces second-drawn by the alpha pool; tonemap
 * passes alpha through).
 *
 * Trunk mapping (Filament route DECIDED — the open design
 * question is closed): Filament 1.81's built-in bloom
 * (`View.setBloomOptions`, `Options.h:271–383` at v1.81.0),
 * NOT a custom extract/blur/combine chain. Mapping, all
 * from the viewer defaults below:
 *   - `RenderGlow` → `BloomOptions.enabled` (+ the
 *     post-processing gate — bloom only runs with
 *     post-processing on, so the view is post-processed
 *     iff glow is on, exactly like the viewer's
 *     `sRenderGlow` gate inside `generateGlow`).
 *   - `RenderGlowStrength` 0.325 → `strength` (Filament
 *     range 0–1).
 *   - `RenderGlowResolutionPow` 9 → `resolution` =
 *     `glowBufferResolution` = 512 (Filament: minor-axis
 *     resolution, silently clamped to `[2^levels,
 *     min(original, 4096)]`).
 *   - `RenderGlowIterations` 2 → `levels` = kernel passes
 *     = 4 (Filament: "number of successive blurs", 3–12;
 *     the trunk clamps into that range).
 *   - Combine is pure addition → `blendMode` ADD
 *     (Filament: "modulated by the strength parameter and
 *     added to the scene").
 *   - `threshold` = true: Filament applies "a threshold at
 *     1.0 on the source image" (`Options.h:251–253`). That
 *     is what makes the mapping work: the trunk's unlit
 *     materials already add `uGlow` to the fragment colour
 *     (`prim.mat:54`, `prim_blend.mat:113`), and since the
 *     cycle-51 remainder the lit opaque material does too
 *     (`prim_lit.mat`, `emissive += c.rgb * uGlow`), so a
 *     glowing face exceeds 1.0 and the threshold picks it
 *     up — the analogue of the viewer's alpha-driven
 *     extract, which has no Filament counterpart. Tone mapping is LINEAR
 *     while post-processing is on, so the display-ready
 *     in-shader colour is not tone-mapped twice.
 *   - `RenderGlowWidth` 1.3 has NO Filament analogue —
 *     Filament's blur spread comes from `resolution` +
 *     `levels`, not a sample width; the viewer `delta =
 *     width / glow_res` (halved when `pow < 9`) is kept
 *     here for the record and for the mirror shells.
 *   - `RenderGlowHDR` 0 → the viewer glow buffers are
 *     `GL_RGBA`; Filament bloom works on its own HDR
 *     buffer — no trunk action.
 *   - The noise/dither path has no Filament analogue (no
 *     noise input on `BloomOptions`) and is dropped.
 *   - `RenderGlowMinLuminance` is inert in the viewer
 *     (hardcoded 9999) and is carried here only as the
 *     default, so a future settings UI cannot "fix" it
 *     into doing something the viewer does not do.
 *
 * HONEST MISMATCH, recorded (design §6 + Glow.kt KDoc):
 * Filament blooms ANY pixel over 1.0, not only glow
 * faces, while the viewer blooms only the glow alpha
 * (auto-glow inert at the defaults). The trunk's materials
 * stay ≤ 1.0 without the `uGlow` additive, so in practice
 * the threshold fires on glowing faces; on-device tuning
 * is owed, not faked.
 *
 * COUNTED NAMES (this section): +2 — the session verbs
 * lp_glow_get_settings / lp_glow_set_settings. The freeze
 * moves 220 -> 222 standalone / 230 -> 232 standing order.
 * The seven pure helpers (lp_glow_buffer_resolution,
 * lp_glow_blur_pass_count, lp_glow_blur_delta,
 * lp_glow_extract_luminance, lp_glow_extract_warmth,
 * lp_glow_extract_alpha, lp_glow_resolve_bloom) and the
 * defaults filler (lp_glow_defaults) are shell-side math
 * pinned by the viewer formulas, not counted names — the
 * stub computes them for real, exactly as the minimap
 * section's pure helpers are not counted.
 *
 * DELIBERATELY NOT DECLARED (recorded, not faked):
 *   - NO custom extract/blur/combine chain symbols. The
 *     Filament route is decided; there is no shell-side
 *     generateGlow / combineGlow to call. The viewer
 *     extract/blur/combine formulas live here only as the
 *     pure helpers above (the record + the mirror-shell
 *     formulas), never as a render chain.
 *   - NO noise/dither symbol. `RenderGlowNoise` is
 *     carried in LpGlowSettings as the default (on) only;
 *     there is no noise input on Filament `BloomOptions`
 *     and no `mTrueNoiseMap` analogue in the shell.
 *   - NO width-knob symbol. `RenderGlowWidth` 1.3 has no
 *     Filament analogue; it is carried in LpGlowSettings
 *     as the default only, and the viewer delta formula is
 *     recorded in lp_glow_blur_delta — the shell never
 *     turns the width into a Filament call.
 *   - NO minLuminance setter that pretends to work. The
 *     default 9999 is carried in LpGlowSettings and marked
 *     INERT; lp_glow_set_settings stores the value but the
 *     resolver never feeds it to Filament (there is no
 *     such BloomOptions field) and the extract helpers
 *     take it as an explicit parameter so a caller can see
 *     it does nothing at 9999. Do NOT "fix" it.
 *   - NO emissive-alpha / PASS_GLOW registration symbol.
 *     LANDED in the remainder subsection below (mirror
 *     cycle 51, trunk session 258): the pure core
 *     resolver `isGlowFace` / `glowAlphaByte` / the
 *     `canRenderAsMask` glow leg, the lit-variant routing
 *     (glowing OPAQUE stays lit with the `uGlow`
 *     emissive additive; glowing MASK goes UNLIT to the
 *     alpha path; BLEND unchanged), the lit-instance key
 *     gains glow, and the TYPE_EMISSIVE-alpha →
 *     image-alpha formula is pinned for both paths.
 *     The one corner the trunk does not guess — whether
 *     a registered glTF MASK PASS_GLTF_GLOW is ever
 *     drawn — stays OPEN / PROPOSED-ONLY here too: no
 *     symbol for it, ever, until the viewer proves a
 *     draw consumer.
 *   - NO tone-mapping symbol beyond the recorded rule.
 *     LINEAR-while-post-processing is a view constant in
 *     the parameters doc, not a per-call knob.
 *
 * Traps NOT to copy (pinned here, in the parameters doc,
 * and in the harness): do NOT "fix" minLuminance (inert
 * in the viewer — hardcoded 9999 at pipeline.cpp:7381);
 * do NOT treat TE glow as a PBR emissive term
 * (`pbropaqueF.glsl` emissive is material-only, alpha 0);
 * do NOT wire threshold=false (the 1.0 threshold IS the
 * selection mechanism — it is what picks glowing faces
 * out of the frame); do NOT read `RenderGlowHDR` as a
 * buffer-format choice (viewer buffers are GL_RGBA,
 * Filament owns its HDR buffer); do NOT treat the 1024
 * clamp in `generateGlow` (`:7421–7422`) as the buffer
 * size — the buffers are allocated at the 512-clamped
 * size, the 1024 clamp feeds only the blur delta.
 *
 * Pure helpers in this section (lp_glow_defaults,
 * lp_glow_buffer_resolution, lp_glow_blur_pass_count,
 * lp_glow_blur_delta, lp_glow_extract_luminance,
 * lp_glow_extract_warmth, lp_glow_extract_alpha,
 * lp_glow_resolve_bloom) are computed FOR REAL by the
 * stub — they are the viewer formulas pinned by Glow.kt,
 * not base state. The two counted session verbs fail
 * honestly (LP_NOT_LINKED) until the export lands; the
 * getter echoes the twelve viewer defaults, never a live
 * value.
 */

/* The twelve `RenderGlow*` viewer defaults
 * (`settings.xml` at cf58687 — line numbers from the
 * trunk's raw read, 12:37 CST Dec 1, 2026):
 *   RenderGlow            :8970  true
 *   RenderGlowIterations  :8981  2
 *   RenderGlowLumWeights  :8992  (1, 0, 0)
 *   RenderGlowMaxExtractAlpha :9007  0.25
 *   RenderGlowMinLuminance    :9018  9999 (INERT — see above)
 *   RenderGlowResolutionPow   :9029  9
 *   RenderGlowHDR         :9040  false
 *   RenderGlowStrength    :9051  0.325
 *   RenderGlowWarmthAmount    :9062  0
 *   RenderGlowWarmthWeights   :9073  (1, 0.5, 0.7)
 *   RenderGlowWidth       :9088  1.3
 *   RenderGlowNoise       :9099  true */
#define LP_GLOW_ENABLED_DEFAULT          1
#define LP_GLOW_ITERATIONS_DEFAULT       2
#define LP_GLOW_LUM_WEIGHT_R_DEFAULT     1.0f
#define LP_GLOW_LUM_WEIGHT_G_DEFAULT     0.0f
#define LP_GLOW_LUM_WEIGHT_B_DEFAULT     0.0f
#define LP_GLOW_MAX_EXTRACT_ALPHA_DEFAULT 0.25f
/* INERT: `generateGlow` hardcodes 9999 (`pipeline.cpp:7381`)
 * and never reads the setting — carried as the default
 * only, so a future settings UI cannot "fix" it into doing
 * something the viewer does not do. */
#define LP_GLOW_MIN_LUMINANCE_DEFAULT    9999.0f
#define LP_GLOW_RESOLUTION_POW_DEFAULT   9
#define LP_GLOW_HDR_DEFAULT              0
#define LP_GLOW_STRENGTH_DEFAULT         0.325f
#define LP_GLOW_WARMTH_AMOUNT_DEFAULT    0.0f
#define LP_GLOW_WARMTH_WEIGHT_R_DEFAULT  1.0f
#define LP_GLOW_WARMTH_WEIGHT_G_DEFAULT  0.5f
#define LP_GLOW_WARMTH_WEIGHT_B_DEFAULT  0.7f
#define LP_GLOW_WIDTH_DEFAULT            1.3f
#define LP_GLOW_NOISE_DEFAULT            1

/* Filament `BloomOptions.levels` range (`Options.h:219–225`,
 * v1.81.0). The trunk clamps the viewer kernel pass count
 * (iterations × 2) into this range. */
#define LP_GLOW_FILAMENT_LEVELS_MIN 3
#define LP_GLOW_FILAMENT_LEVELS_MAX 12

/* LpGlowSettings — the twelve `RenderGlow*` settings, all
 * at their viewer defaults. `min_luminance` is INERT (see
 * above); `width` and `noise` have no Filament analogue and
 * are carried as defaults only; `hdr` records the viewer
 * buffer format (GL_RGBA) and takes no Filament action. */
typedef struct LpGlowSettings {
    int32_t enabled;          /* RenderGlow */
    int32_t iterations;       /* RenderGlowIterations */
    float lum_weights[3];     /* RenderGlowLumWeights */
    float max_extract_alpha;  /* RenderGlowMaxExtractAlpha */
    float min_luminance;      /* RenderGlowMinLuminance — INERT */
    int32_t resolution_pow;   /* RenderGlowResolutionPow */
    int32_t hdr;              /* RenderGlowHDR */
    float strength;           /* RenderGlowStrength */
    float warmth_amount;      /* RenderGlowWarmthAmount */
    float warmth_weights[3];  /* RenderGlowWarmthWeights */
    float width;              /* RenderGlowWidth — no Filament analogue */
    int32_t noise;            /* RenderGlowNoise — no Filament analogue */
} LpGlowSettings;

/* LpGlowBloomOptions — the Filament-side bloom options for
 * one sync, as resolved by lp_glow_resolve_bloom.
 * `levels` is the viewer kernel pass count clamped into
 * Filament's 3–12 range; `threshold` is always 1 (the 1.0
 * threshold is the mechanism that selects glowing faces);
 * `blend_additive` is always 1 (the viewer's combine is a
 * pure addition). */
typedef struct LpGlowBloomOptions {
    int32_t enabled;
    float strength;      /* clamped to [0, 1] */
    int32_t resolution;  /* glow buffer resolution, px */
    int32_t levels;      /* successive blurs, 3–12 */
    int32_t threshold;   /* always 1 */
    int32_t blend_additive; /* always 1 */
} LpGlowBloomOptions;

/*
 * lp_glow_defaults — fill `out` with the twelve viewer
 * defaults above. Pure helper: computed for real by the
 * stub. Returns 0 on success, -1 for a NULL out.
 */
int lp_glow_defaults(LpGlowSettings* out);

/*
 * lp_glow_buffer_resolution — the viewer's glow-buffer
 * resolution (`createGLBuffers`, `pipeline.cpp`):
 * `glow_res = llmax(1, llmin(512, 1 <<
 * RenderGlowResolutionPow))`. At the default pow 9 this
 * is 512. Pure helper: computed for real by the stub.
 * Returns the resolution in px (1–512); -1 for a
 * resolution_pow outside [0, 30].
 */
int lp_glow_buffer_resolution(int32_t resolution_pow);

/*
 * lp_glow_blur_pass_count — the viewer's blur kernel pass
 * count (`generateGlow`, `pipeline.cpp:7424`):
 * `kernel = RenderGlowIterations * 2` — 4 passes at the
 * default. Pure helper: computed for real by the stub.
 * Returns the pass count; -1 for a negative iteration
 * count.
 */
int lp_glow_blur_pass_count(int32_t iterations);

/*
 * lp_glow_blur_delta — the viewer's blur sample delta
 * (`generateGlow`, `pipeline.cpp:7425–7431`):
 * `delta = RenderGlowWidth / glow_res`, halved when
 * `glowResPow < 9`. `glow_res` here uses the `generateGlow`
 * clamp (1024), not the buffer clamp (512) — at the
 * default pow 9 both are 512, so the delta is `1.3 / 512`.
 * Recorded for the mirror shells; there is no Filament
 * analogue (spread comes from `resolution` + `levels`).
 * Pure helper: computed for real by the stub. Returns the
 * delta; -1.0f for a resolution_pow outside [0, 30] or a
 * non-positive width.
 */
float lp_glow_blur_delta(float width, int32_t resolution_pow);

/*
 * lp_glow_extract_luminance — the extract's luminance term
 * (`glowExtractF.glsl:48`): `lum = smoothstep(
 * minLuminance, minLuminance + 1, dot(col.rgb,
 * lumWeights))`. At the default `minLuminance` 9999 this
 * is 0 for any real colour — the auto-glow path never
 * triggers. Pure helper: computed for real by the stub.
 * Returns the luminance term in [0, 1]; -1.0f for NULL
 * inputs or NaN.
 */
float lp_glow_extract_luminance(const float colour[3],
                                const float lum_weights[3],
                                float min_luminance);

/*
 * lp_glow_extract_warmth — the extract's warmth term
 * (`glowExtractF.glsl:49`): `warmth = smoothstep(
 * minLuminance, minLuminance + 1, max(col.r *
 * warmthWeights.r, max(col.g * warmthWeights.g, col.b *
 * warmthWeights.b)))`. Also 0 at the default
 * `minLuminance`. Pure helper: computed for real by the
 * stub. Returns the warmth term in [0, 1]; -1.0f for NULL
 * inputs or NaN.
 */
float lp_glow_extract_warmth(const float colour[3],
                             const float warmth_weights[3],
                             float min_luminance);

/*
 * lp_glow_extract_alpha — the extract's output alpha
 * (`glowExtractF.glsl:61`): `frag_color.a = max(col.a,
 * mix(lum, warmth, warmthAmount) * maxExtractAlpha)`. At
 * the defaults (`minLuminance` 9999 → lum = warmth = 0)
 * this is just the image alpha — the glow that reaches
 * the blur is the PASS_GLOW alpha. Pure helper: computed
 * for real by the stub. Returns the output alpha; -1.0f
 * for NaN inputs.
 */
float lp_glow_extract_alpha(float image_alpha,
                            float luminance, float warmth,
                            float max_extract_alpha,
                            float warmth_amount);

/*
 * lp_glow_resolve_bloom — the app-side resolver: viewer
 * `RenderGlow*` settings → the Filament bloom options the
 * view applies (see the section KDoc for the mapping and
 * its honest mismatch). Pure — the app decides whether
 * the result is worth re-applying. `enabled` is the
 * caller's glow-on flag (the `Prefs.glowOn` /
 * `ViewerHost.glowOn` value); `strength` is clamped to
 * [0, 1]; `resolution` is lp_glow_buffer_resolution(
 * settings->resolution_pow); `levels` is
 * lp_glow_blur_pass_count(settings->iterations) clamped
 * into [3, 12]; `threshold` and `blend_additive` are
 * always 1. Pure helper: computed for real by the stub.
 * Returns 0 on success, -1 for NULL settings / NULL out.
 */
int lp_glow_resolve_bloom(const LpGlowSettings* settings,
                          int32_t enabled,
                          LpGlowBloomOptions* out);

/*
 * lp_glow_get_settings — read the current glow settings
 * (counted name 1 of 2, PROPOSED-ONLY until the C-ABI
 * claim freezes it). Fills `out`; the stub echoes the
 * twelve viewer defaults, never a live value. Returns
 * LP_NOT_LINKED until the export lands,
 * LP_INVALID_ARGUMENT for a NULL out.
 */
LpStatus lp_glow_get_settings(LpGlowSettings* out);

/*
 * lp_glow_set_settings — write the glow settings
 * (counted name 2 of 2, PROPOSED-ONLY until the C-ABI
 * claim freezes it). The stored `min_luminance` is
 * inert by design (see above) — setting it changes
 * nothing in the render, and the shell must never
 * present it as a working control. Returns
 * LP_NOT_LINKED until the export lands,
 * LP_INVALID_ARGUMENT for a NULL settings pointer, a
 * NaN float, a negative iteration count, or a
 * resolution_pow outside [0, 30].
 */
LpStatus lp_glow_set_settings(const LpGlowSettings* settings);

/* ---- Emissive-alpha + PASS_GLOW (E-5 remainder, design §6) -------- */
/*
 * Emissive-alpha + PASS_GLOW — design §6 E-5 remainder,
 * CLOSED in the Android trunk (session 258, COMPLETE
 * ~22:25 CST Dec 1, 2026; remote main 8a01681ab, tree
 * f87607bb, verified via the GitHub API; local reference
 * b86dac8 is the same commit content) and mirrored here
 * as the Linux C ABI contract. It EXTENDS the cycle-45
 * glow/bloom base piece above — it does not redo it.
 * Design §6 E-5 already pins the remainder (session 258
 * spec-capture, browser-task:a4cc2a35; pinned official
 * viewer cf58687 = cf5868712b8a6cad93f7bdca550206a318f6c7fa).
 *
 * THE VIEWER SHAPE (llvovolume.cpp:6940–6950, in
 * `LLVolumeGeometryManager::genDrawInfo`): a glowing
 * opaque face renders in BOTH passes — the normal pool
 * is registered first in the same loop iteration, then
 * the glow pass — so lit shading is preserved and the
 * glow only adds. `PASS_GLTF_GLOW` at :6944 when
 * `gltf_mat`, `PASS_GLOW` at :6948 otherwise.
 * `is_alpha` is the viewer's `is_alpha` — the face's
 * pool type is `POOL_ALPHA` (:6626), extended for
 * Blinn-Phong transparency (:6650–6652) and set for
 * glTF `ALPHA_MODE_BLEND` (:6663–6664). A glTF MASK face
 * is NOT `is_alpha`, so it registers too — but whether
 * that registration is ever drawn is UNVERIFIED (the PBR
 * pool draws glow only for the non-alpha-masked
 * implementation, `lldrawpoolpbropaque.cpp:83`; no other
 * consumer was found), so the trunk does not route a
 * glowing mask through the lit path on this rule alone
 * — and neither does this contract. See OPEN CORNER
 * below: it stays PROPOSED-ONLY / open, never a settled
 * symbol.
 *
 * THE TRUNK SHAPE (the forward analogue, Filament):
 * glowing OPAQUE faces stay LIT — `LitMaterial` no
 * longer forces glow faces UNLIT — with the TE glow as
 * an emissive additive in `prim_lit.mat` (`emissive +=
 * c.rgb * uGlow`, the unlit `prim.mat:54` shape moved
 * into `material.emissive`), so the fragment exceeds
 * 1.0 and the Filament bloom threshold fires. Glowing
 * MASK faces take UNLIT — the viewer routes them to the
 * alpha list (`canRenderAsMask` fails on glow, see
 * below) and the trunk's `prim_blend` already carries
 * `uGlow`, so their glow survives via the alpha path,
 * the trunk analogue of the alpha pool's second draw.
 * BLEND is unchanged (UNLIT, `uGlow` already there).
 * Fullbright still wins over glow (UNLIT). The
 * `faceLit` instance key gains `app.glow` — the
 * MAP_EMISSIVE batching analogue
 * (`llvovolume.cpp:6127–6137` carries the emissive
 * attribute on every vertex buffer when any face glows,
 * so glowing and non-glowing faces stay in one batch):
 * a glowing face must never share a lit instance with a
 * non-glowing one, or the glow would leak. The masked
 * sibling (`prim_lit_mask.mat`) declares NO `uGlow` —
 * glowing masks never reach it, so a setParameter call
 * for it would have nowhere to land.
 *
 * THE TYPE_EMISSIVE-ALPHA → IMAGE-ALPHA FORMULA
 * (pinned, session 258 spec-capture):
 *   - Legacy `gDeferredEmissiveProgram` writes `a =
 *     diffuse texture alpha × vertex alpha` with an
 *     additive, alpha-only blend
 *     (`lldrawpoolsimple.cpp:45–71`).
 *   - PBR `gPBRGlowProgram` writes `frag alpha =
 *     max-channel of emissiveColor × srgb(emissiveMap) ×
 *     vertex alpha` (`pbrglowF.glsl:57–61, :65–66`),
 *     drawn only for the non-alpha-masked PBR pool
 *     (`lldrawpoolpbropaque.cpp:76–92`).
 *   - Alpha faces are second-drawn into the alpha
 *     channel by the alpha pool
 *     (`lldrawpoolalpha.cpp:832–846`).
 *   - Tonemap passes alpha through and the extract
 *     reads it (`glowExtractF.glsl:60–61`).
 * The two formula helpers below pin the legacy and PBR
 * shapes as pure functions. The `srgb()` in the PBR
 * formula is the sRGB decode of the emissive map sample
 * — the caller supplies the already-decoded sample; this
 * contract does not re-implement the EOTF (the E-4
 * section pins the exact sRGB EOTF where it is needed).
 *
 * COUNTED NAMES (this subsection): +0 — the freeze stays
 * 234 standalone / 244 standing order. All eight new
 * symbols are pure helpers (the viewer formulas / the
 * trunk routing rule, pinned by Glow.kt + LitMaterial +
 * prim_lit.mat), computed for real by the stub — not
 * counted names, exactly as the cycle-45 pure helpers
 * are not counted. No new session verb: the glow
 * settings verbs above already exist, and the lit
 * routing + the instance key are shell-side (the
 * Filament material + the shell's instance cache), not
 * base state.
 *
 * DELIBERATELY NOT DECLARED (recorded, not faked):
 *   - OPEN CORNER — NO glTF MASK PASS_GLTF_GLOW draw
 *     symbol. A glTF MASK face registers into
 *     PASS_GLTF_GLOW (`llvovolume.cpp:6944`) because it
 *     is not `is_alpha`, but no draw consumer for that
 *     registration was found at cf58687
 *     (`lldrawpoolpbropaque.cpp:83` draws glow only for
 *     the non-alpha-masked implementation). Whether a
 *     registered glTF MASK PASS_GLTF_GLOW is ever drawn
 *     is UNVERIFIED — the trunk does not guess it, and
 *     this contract does not either. There is no
 *     `lp_glow_gltf_mask_draws` or any equivalent: the
 *     question is PROPOSED-ONLY / open until the viewer
 *     proves a draw consumer. The Linux shell routes a
 *     glowing glTF MASK face UNLIT (the
 *     `lp_glow_lit_variant` MASK leg), never through
 *     the masked lit variant, on the `canRenderAsMask`
 *     glow leg alone.
 *   - NO `uGlow` parameter symbol for the masked lit
 *     variant. `prim_lit_mask.mat` declares no `uGlow`
 *     and glowing masks never reach it — the shell must
 *     never call setParameter("uGlow") on a masked lit
 *     instance.
 *   - NO glow-pass / second-draw symbol. The viewer's
 *     glow pass and the alpha pool's second draw are
 *     the Filament bloom threshold + the alpha path in
 *     the trunk; there is no shell-side pass to call.
 *   - NO `is_alpha` / pool-type symbol. `is_alpha`
 *     (POOL_ALPHA + the Blinn-Phong and glTF-BLEND
 *     extensions) is the caller's face classification —
 *     the shell passes it in, it does not ask the base
 *     for it.
 *   - NO full `canRenderAsMask` symbol. Only the glow
 *     leg is pinned here (`glow == 0`); the other two
 *     conjuncts — face alpha `== 1.0` and the texture
 *     being an alpha mask — are caller-side, exactly as
 *     in the trunk.
 *   - NO Filament/renderer symbol. The `uGlow`
 *     parameter, the `emissive += c.rgb * uGlow` line,
 *     the lit-instance cache key, and the
 *     `View.setBloomOptions` call site all live in the
 *     Filament 3D view / the shell's material layer,
 *     which does not exist yet on Linux. This chunk is
 *     the contract + parameters + harness, labelled so.
 *
 * Traps NOT to copy (pinned here, in the parameters
 * doc, and in the harness): do NOT force glowing
 * opaque faces UNLIT (the pre-remainder trunk rule —
 * glow is an emissive term now, not an exclusion);
 * do NOT route a glowing mask through the masked lit
 * variant ("glowing masks are hard to implement -
 * don't mask", `llface.cpp:1192–1194`); do NOT put
 * `uGlow` on the masked sibling; do NOT let a glowing
 * face share a lit instance with a non-glowing one
 * (the key gains glow — the MAP_EMISSIVE batching
 * analogue); do NOT round the alpha byte (the (S32)
 * cast truncates toward zero — 0.5 encodes as 127,
 * not 128); do NOT treat TE glow as a PBR emissive
 * term (`pbropaqueF.glsl` emissive is material-only,
 * alpha 0 — the glow path is the separate glow pass);
 * do NOT guess the glTF MASK glow draw (open corner
 * above); do NOT read `is_alpha` as "has an alpha
 * texture" (it is the pool type + the two extensions).
 *
 * Pure helpers in this subsection are computed FOR REAL
 * by the stub — they are the viewer formulas / the trunk
 * routing rule pinned by Glow.kt + LitMaterial +
 * prim_lit.mat, not base state.
 */

/* LpGlowAlphaMode — the face alpha mode the lit-variant
 * rule takes, mirroring the trunk's `AlphaMode`
 * (OPAQUE / MASK / BLEND). This is the shell's face
 * classification, passed in by the caller. */
typedef enum LpGlowAlphaMode {
    LP_GLOW_ALPHA_OPAQUE = 0,
    LP_GLOW_ALPHA_MASK = 1,
    LP_GLOW_ALPHA_BLEND = 2
} LpGlowAlphaMode;

/* LpGlowLitVariant — which material serves a face,
 * mirroring the trunk's `LitMaterial.LitVariant`
 * (UNLIT / OPAQUE / MASKED): the unlit hand-rolled
 * model, the opaque lit material, or the masked lit
 * variant. */
typedef enum LpGlowLitVariant {
    LP_GLOW_LIT_UNLIT = 0,
    LP_GLOW_LIT_OPAQUE = 1,
    LP_GLOW_LIT_MASKED = 2
} LpGlowLitVariant;

/*
 * lp_glow_is_glow_face — the PASS_GLOW / PASS_GLTF_GLOW
 * registration rule (core `Glow.kt` `isGlowFace`,
 * pinned `llvovolume.cpp:6940–6950` in `genDrawInfo`):
 * `!is_alpha && glow_on && glow > 0`. `is_alpha` is
 * the viewer's `is_alpha` (POOL_ALPHA + the
 * Blinn-Phong / glTF-BLEND extensions); `glow_on` is
 * the `sRenderGlow` gate. Pure helper: computed for
 * real by the stub. Returns 1 when the face registers
 * into the glow pass, 0 otherwise. A glTF MASK face
 * registers (it is not `is_alpha`) — registration is
 * not a draw; see the OPEN CORNER note above.
 */
int lp_glow_is_glow_face(int32_t is_alpha, int32_t glow_on,
                         float glow);

/*
 * lp_glow_alpha_byte — the TE glow as the
 * `TYPE_EMISSIVE` vertex-attribute alpha (core
 * `Glow.kt` `glowAlphaByte`, pinned
 * `llface.cpp:2133–2171`, `rebuild_emissive`):
 * `glow = (U8)llclamp((S32)(tep->getGlow() * 255), 0,
 * 255)`. The (S32) cast truncates toward zero, so 0.5
 * encodes as 127, not 128. The attribute's RGB is
 * (0, 0, 0); only the alpha carries glow. Pure helper:
 * computed for real by the stub. Returns the byte in
 * [0, 255]; out-of-range glows clamp (above 1.0 → 255,
 * below 0 → 0); NaN → 0.
 */
int lp_glow_alpha_byte(float glow);

/*
 * lp_glow_can_render_as_mask — the glow leg of
 * `LLFace::canRenderAsMask` (core `Glow.kt`
 * `canRenderAsMask`, pinned `llface.cpp:1162`, glow
 * test `:1192–1194`): "glowing masks are hard to
 * implement - don't mask". Only the glow leg is pinned
 * here — face alpha `== 1.0` and texture-is-alpha-mask
 * are caller-side. Pure helper: computed for real by
 * the stub. Returns 1 when the glow leg passes
 * (`glow == 0`), 0 otherwise. A face that fails it is
 * routed to the alpha list instead
 * (`llvovolume.cpp:5972–5994`).
 */
int lp_glow_can_render_as_mask(float glow);

/*
 * lp_glow_lit_variant — which material serves a face
 * (trunk `LitMaterial.litVariant`, design §6 step 6):
 * fullbright → UNLIT (lighting must not touch it);
 * MASK → UNLIT when glowing (the `canRenderAsMask`
 * glow leg), MASKED otherwise; BLEND → UNLIT always
 * (no lit blend variant); OPAQUE → OPAQUE when not
 * `blend` and the face colour alpha is >= 0.99,
 * UNLIT otherwise. `blend` is the caller's blend flag
 * (the same flag `shouldUseLit` takes); `color_alpha`
 * is `app.color[3]`. Pure helper: computed for real
 * by the stub. Returns UNLIT for an out-of-range
 * `alpha_mode`. NaN glow counts as no glow
 * (`glow > 0` is false for NaN), exactly as in the
 * trunk (`app.glow > 0f`).
 */
LpGlowLitVariant lp_glow_lit_variant(int32_t fullbright,
                                    float glow,
                                    LpGlowAlphaMode alpha_mode,
                                    int32_t blend,
                                    float color_alpha);

/*
 * lp_glow_emissive_additive — the TE glow as an
 * emissive additive in the lit material
 * (`prim_lit.mat`, `emissive += c.rgb * uGlow` — the
 * unlit `prim.mat:54` shape moved into
 * `material.emissive`): `out[i] = face_rgb[i] * glow`
 * per channel. Zero glow adds nothing. Pure helper:
 * computed for real by the stub. Returns 0 on success,
 * -1 for a NULL `face_rgb` / NULL `out`. NaN inputs
 * propagate as NaN in the output (the caller never
 * feeds NaN — a NaN glow is a decoded-face bug, not a
 * value to clamp here).
 */
int lp_glow_emissive_additive(const float face_rgb[3],
                              float glow, float out[3]);

/*
 * lp_glow_lit_key_shares — the lit-instance key rule
 * (trunk `Materials`, `faceLit` key gains `app.glow`):
 * two faces share a lit material instance only when
 * their TE glows are the same value. The trunk key is
 * a string (`"lit|${app.glow}|..."`), so the
 * comparison is BITWISE on the float — 0.0 and -0.0 do
 * NOT share (they stringify "0.0" / "-0.0"), and the
 * same NaN bits do share. Pure helper: computed for
 * real by the stub. Returns 1 when the two glows
 * would share one lit instance, 0 otherwise.
 */
int lp_glow_lit_key_shares(float glow_a, float glow_b);

/*
 * lp_glow_legacy_emissive_alpha — the legacy
 * TYPE_EMISSIVE-alpha → image-alpha formula
 * (`gDeferredEmissiveProgram`,
 * `lldrawpoolsimple.cpp:45–71`): `a = diffuse texture
 * alpha × vertex alpha`, with an additive, alpha-only
 * blend. Pure helper: computed for real by the stub.
 * Returns the product; -1.0f for NaN inputs.
 */
float lp_glow_legacy_emissive_alpha(float diffuse_alpha,
                                    float vertex_alpha);

/*
 * lp_glow_pbr_glow_alpha — the PBR TYPE_EMISSIVE-alpha
 * → image-alpha formula (`gPBRGlowProgram`,
 * `pbrglowF.glsl:57–61, :65–66`): `frag alpha =
 * max-channel of emissiveColor × srgb(emissiveMap) ×
 * vertex alpha`, drawn only for the non-alpha-masked
 * PBR pool (`lldrawpoolpbropaque.cpp:76–92`).
 * `emissive_map_srgb` is the emissive-map sample AFTER
 * the sRGB decode — the caller supplies the decoded
 * sample; this contract does not re-implement the
 * EOTF. Pure helper: computed for real by the stub.
 * Returns the alpha; -1.0f for NULL inputs or NaN.
 */
float lp_glow_pbr_glow_alpha(const float emissive_color[3],
                             const float emissive_map_srgb[3],
                             float vertex_alpha);

/* ---- Area Search + permanent derender (U-51, design §14) ---------- */
/*
 * Contract for the base's U-51 Area Search + permanent derender
 * surface, CORE LANDED in linkpoint-base remote main cdd5a778
 * (local 57b2364, tree 03b9858d, claim 9fb20cbf; suite 880 -> 905,
 * +25; konanc linux_x64 clean, 113 sources; live legs A+C green
 * against the local OpenSim). Design §14 U-51 (:1936-1976).
 * Source of truth (read-only, local base-seed HEAD 9ab9dd4 —
 * verified field-for-field against the brief's remote pins,
 * which match this tree line for line):
 *   scene/ObjectProperties.kt — ObjectProperties (the
 *     ObjectPropertiesFamily reply, field for field; NO
 *     creator field — the reply has no CreatorID, so a creator
 *     column is out of scope for the core) + ObjectPropertiesStore
 *     (SynchronizedMap-backed; a missing entry means "not asked
 *     yet, or asked and never answered")
 *   scene/AreaSearch.kt — AreaQuery, AreaHit, isAreaCandidate,
 *     pure searchArea, DerenderStore, AssetBlacklist (tolerant
 *     serialize()/deserialize()), candidateAssets
 *   net/Wire.kt:55-60 — Msg.RequestObjectPropertiesFamily =
 *     medium(5), Msg.ObjectPropertiesFamily = medium(10),
 *     both zerocoded
 *   net/Messages.kt:340-367 — Incoming.ObjectPropertiesFamily
 *     (requestFlags, objectId, ownerId, groupId, five masks,
 *     ownershipCost, saleType, salePrice, category, lastOwnerId,
 *     name, description); :589-608 —
 *     requestObjectPropertiesFamily builder (AgentData + u32
 *     flags + objectId, reliable, uncompressed); :1653-1667 —
 *     ObjectPropertiesFamily decode arm (template field order:
 *     RequestFlags, ObjectID, OwnerID, GroupID, five masks,
 *     OwnershipCost, SaleType U8, SalePrice, Category,
 *     LastOwnerID, Name, Description)
 *   ViewerSession.kt — propertiesStore (:673),
 *     propertiesWaits (:676), requestedProperties (:679),
 *     derenderStore (:686), assetBlacklist (:696);
 *     connect() clears the properties store + the requested set
 *     + the derender store — NEVER the blacklist (the shell
 *     loads it from its per-account file after login);
 *     dispatch arm (:1381) puts replies in the store and
 *     completes the wait; PROPERTIES_TIMEOUT_MS 15 s (:84),
 *     MAX_PROPERTIES_IN_FLIGHT 762 (:91); verbs
 *     requestObjectProperties (:2085), searchArea (:2128),
 *     derender / underender / isDerendered (:2149-2155),
 *     blacklistAsset / unblacklistAsset / isBlacklisted
 *     (:2163-2169), isHidden (:2179), loadAssetBlacklist
 *     (:2183), assetBlacklistText (:2188), blacklistedAssets
 *     (:2191)
 *
 * COUNTED NAMES (this section): +12, PROPOSED-ONLY — the freeze
 * moves 222 -> 234 standalone / 232 -> 244 standing order.
 * The twelve names are the session verbs, mirroring the base
 * verbs field-for-field:
 *   lp_properties_request, lp_area_search,
 *   lp_derender, lp_underender, lp_is_derendered,
 *   lp_blacklist_asset, lp_unblacklist_asset, lp_is_blacklisted,
 *   lp_is_hidden, lp_blacklist_load, lp_blacklist_text,
 *   lp_blacklist_list.
 * They are PROPOSED-ONLY until the U-51 C-ABI claim freezes
 * them. Pure helpers in this section (lp_area_query_defaults,
 * lp_blacklist_serialize / lp_blacklist_deserialize) are NOT
 * counted — they are shell-side math / file-format helpers
 * computed for real by the stub, as in the earlier sections.
 *
 * THE MODEL (do not "simplify" it):
 *   - Properties come from RequestObjectPropertiesFamily
 *     (Medium 5) / ObjectPropertiesFamily (Medium 10), one
 *     object per request — DELIBERATE DIVERGENCE from
 *     Firestorm, which uses ObjectSelect: the core never
 *     disturbs the user's selection to learn an object's name.
 *     The template has no bulk query; the session dedupes
 *     (an id asked once is not asked again while in flight or
 *     answered) and bounds the burst (762 in flight; ids past
 *     the cap stay unasked and come back missing — the caller
 *     re-requests them on its next pass). An id whose answer
 *     never arrives IS retriable: after the 15 s timeout the
 *     in-flight marks of the unanswered ids are dropped, so
 *     the next search re-asks them instead of losing them for
 *     the session. A late reply still lands in the store
 *     through the dispatch arm.
 *   - searchArea takes structural candidates first
 *     (isAreaCandidate over the SceneStore snapshot): avatars
 *     out unless includeAvatars, children out unless rootOnly
 *     is false, attachments out unless includeAttachments
 *     (and only reachable with rootOnly false). A search with
 *     a property filter (name / owner / description) fetches
 *     properties for the candidates first and warms owner
 *     names; a search with NO property filter does NOT fetch
 *     properties for the whole region — that would be a burst
 *     of hundreds of requests for a list the user may never
 *     scroll — so its hits carry has_properties = 0, and a
 *     shell showing names for such a search calls
 *     lp_properties_request on the visible rows itself, as
 *     Firestorm fetches on demand.
 *   - Query defaults: rootOnly = true, includeAvatars =
 *     includeAttachments = false. Name / owner-name /
 *     description are case-insensitive substrings (the core
 *     trims and lowercases); ownerId is exact. min/max
 *     distance are metres from the self position (the
 *     session's region position, kept current by
 *     followOwnAvatar); an object whose world position is
 *     unknown is dropped ONLY when a distance bound is set,
 *     and kept with has_distance = 0 otherwise. Results come
 *     back in snapshot order; the SHELL sorts (by name,
 *     owner, distance) for display.
 *   - Hiding is TWO mechanisms (F289.1), never one: the
 *     session-only temporary derender, keyed by OBJECT
 *     instance UUID and held in memory (cleared on login,
 *     survives teleports and region crossings within the
 *     session; a re-rezzed copy gets a new object UUID and
 *     is NOT derendered by this set), plus the permanent
 *     Asset Blacklist, keyed by ASSET UUID (persisted
 *     per-account file, so a re-rezzed copy of a blacklisted
 *     asset stays hidden). NEVER SWAP THE KEYS: derender
 *     takes an object UUID, blacklist takes an asset UUID.
 *   - isHidden(obj) is the Pass-1 draw-loop predicate: the
 *     object is derendered this session OR any of its
 *     candidate assets is blacklisted. Enforcement lives in
 *     the shell's Pass-1 draw list, which skips listed ids;
 *     this is the core's answer to "draw this object?".
 *     The C ABI cannot take a SimObject, so lp_is_hidden
 *     takes the object id plus the shell's candidate-asset
 *     list (the shell computes it from the scene store, in
 *     the order below) — same predicate, shell-supplied
 *     inputs.
 *   - candidateAssets order is the shell's default pick
 *     order when the user blacklists from an Area Search hit:
 *     the sculpt/mesh asset first (the thing the object
 *     visibly is), then the texture assets (hasTexture-
 *     filtered, default face then explicit faces), then the
 *     PBR material assets; deduped; the null id and the
 *     viewer's blank white texture never appear
 *     (blacklisting the blank texture would hide everything).
 *     An object's SOUND asset is NOT a candidate:
 *     blacklisting hides, it does not mute — object sounds
 *     are the mute store's business.
 *   - The blacklist file is the SHELL's, per account:
 *     `# linkpoint-asset-blacklist v1` header, then one asset
 *     UUID per line, sorted so the file is stable across
 *     saves. Names, types and dates are NOT in the core's
 *     file — the core has no source for an arbitrary asset's
 *     name or type; the shell keeps its own labels when it
 *     adds an asset and reads them back from its own side.
 *     The core owns the in-memory set + the line format; the
 *     shell loads the file after login (lp_blacklist_load)
 *     and saves lp_blacklist_text whenever the set changes.
 *     Deserialize is tolerant: blank lines, `#` comments
 *     and malformed lines are skipped, and a foreign header
 *     (a Firestorm file dropped in by mistake, whose lines
 *     are not bare UUIDs) yields an empty set rather than an
 *     error — the shell, not the core, owns telling the user
 *     their file was not a Linkpoint list.
 *   - Shell scope is the search floater + the Asset
 *     Blacklist manager + teleport-to / derender / blacklist
 *     actions ONLY. The full Firestorm Area Search menu is
 *     NOT this chunk. Teleport-to reuses the existing
 *     lp_teleport (name-based); no new teleport symbol is
 *     declared here.
 *
 * TRAPS (do not copy them, do not "fix" them silently):
 *   - Avatars are NOT searchable: the simulator sends no
 *     ObjectPropertiesFamily for them, so an avatar hit
 *     would carry null properties and only its resolved name
 *     (fsareasearch.cpp isSearchableObject: "Avatars are
 *     spechiel objects that don't have normal properties").
 *   - Terrain: Firestorm's isSearchableObject excludes
 *     VO_SURFACE_PATCH; the core's isAreaCandidate models
 *     avatar / root / attachment only and carries no terrain
 *     check — a terrain entry, if one ever appeared in the
 *     snapshot, is the shell's to drop, not a core filter.
 *   - Roots default: a search lists whole objects; children
 *     are reachable through their root's parentId.
 *   - requestFlags is 0 for a plain request; non-zero is the
 *     bug-report echo (LibreMetaverse reads it as a
 *     ReportType). The reply echoes the flags the request
 *     carried.
 *   - Firestorm numbers for context, not core rules: 255
 *     objects/packet, 762 per-region outstanding. The core's
 *     own cap is MAX_PROPERTIES_IN_FLIGHT = 762.
 *
 * DELIBERATELY NOT DECLARED (recorded, not faked):
 *   - No ObjectSelect symbol. Properties come from
 *     RequestObjectPropertiesFamily, NOT Firestorm's
 *     ObjectSelect — the divergence is deliberate (see
 *     above); declaring a select-based fetch would invent
 *     a base function that does not exist and disturb the
 *     user's selection.
 *   - No SimObject / SceneStore accessor symbol. The shell
 *     never sees a SimObject across the C ABI: the search
 *     verb returns LpAreaHit rows, and isHidden takes the
 *     object id + candidate assets the shell already holds
 *     from its own scene feed.
 *   - No creator symbol. The reply has no CreatorID; a
 *     creator column is out of scope for the core (the shell
 *     shows it only if some other source provides it).
 *   - No Firestorm wide-filter symbols (locked / physical /
 *     temporary / phantom flags, sale-price range, click
 *     action, permissions). The core carries the fields Area
 *     Search is actually used for — name, owner,
 *     description, distance — and the flags that change
 *     which objects are even candidates. A shell that needs
 *     the wider set filters the hit's fields itself.
 *   - No blacklist-file I/O symbol. The core's seams are
 *     read-only; the file is the shell's per-account file
 *     under ~/.config/linkpoint/ on Linux, and the shell
 *     already knows how to write it. lp_blacklist_load /
 *     lp_blacklist_text move the TEXT across the ABI; the
 *     file itself never crosses it.
 *   - No Filament / renderer symbol. Derender enforcement
 *     is the shell's Pass-1 draw list skipping listed ids
 *     (isHidden is the predicate), not the U-27/U-28
 *     particle/grass paths.
 *
 * STATUS (Dec 1, 2026): same as the login/animesh/E-1/macro
 * surfaces — the base does NOT yet export these symbols.
 * These declarations are the TARGET CONTRACT the base-side
 * export must satisfy.
 */

/* Properties-request timeout (ViewerSession.kt:84): an
 * unanswered id becomes retriable after this long. */
#define LP_PROPERTIES_TIMEOUT_MS 15000
/* Max properties requests outstanding at once
 * (ViewerSession.kt:91). */
#define LP_MAX_PROPERTIES_IN_FLIGHT 762
/* The blacklist file header (AssetBlacklist.serialize). */
#define LP_AREA_SEARCH_BLACKLIST_HEADER "# linkpoint-asset-blacklist v1"

/* LpObjectProperties — mirrors
 * core/scene/ObjectProperties.kt exactly, field for field as
 * Incoming.ObjectPropertiesFamily decodes it (net/Messages.kt
 * :340-367). Masks are the permission-mask U32s widened to
 * Long unsigned; saleType is the template's SaleType U8
 * (0 = not for sale); requestFlags is the value the request
 * carried, echoed back by the simulator. There is NO creator
 * field: the reply has no CreatorID. Name/description are
 * capped at the ABI buffers (255 / 511 chars + NUL) — the
 * core's strings are unbounded, so a longer name is
 * truncated at the boundary, never silently split. */
typedef struct LpObjectProperties {
    char full_id[64];        /* object UUID string */
    char owner_id[64];       /* owner UUID string */
    char group_id[64];       /* group UUID string */
    uint64_t base_mask;      /* U32 widened unsigned */
    uint64_t owner_mask;
    uint64_t group_mask;
    uint64_t everyone_mask;
    uint64_t next_owner_mask;
    int32_t ownership_cost;
    int32_t sale_type;       /* 0 = not for sale */
    int32_t sale_price;
    uint64_t category;       /* U32 widened unsigned */
    char last_owner_id[64];  /* UUID string */
    char name[256];
    char description[512];
    int64_t request_flags;   /* echoed from the request */
} LpObjectProperties;

/* LpAreaQuery — mirrors core/scene/AreaSearch.kt AreaQuery
 * exactly, including the defaults (rootOnly = true,
 * includeAvatars = includeAttachments = false). Empty-string
 * / NULL name, owner_name and description mean "no filter"
 * (the core trims and lowercases non-empty needles);
 * empty-string / NULL owner_id means "any owner". A distance
 * bound applies only when its has_* flag is 1 — a 0.0 bound
 * with the flag clear is no bound, not "at the self
 * position". */
typedef struct LpAreaQuery {
    char name[256];          /* case-insensitive substring, "" = any */
    char owner_id[64];       /* exact owner UUID, "" = any owner */
    char owner_name[128];    /* case-insensitive substring, "" = any */
    char description[256];   /* case-insensitive substring, "" = any */
    int32_t has_min_distance; /* 1 = min_distance applies */
    float min_distance;      /* closest distance, metres */
    int32_t has_max_distance; /* 1 = max_distance applies */
    float max_distance;      /* farthest distance, metres */
    int32_t include_avatars;     /* default 0 — avatars not searchable */
    int32_t include_attachments; /* default 0; only with root_only == 0 */
    int32_t root_only;           /* default 1 — whole objects only */
} LpAreaQuery;

/* LpAreaHit — one Area Search hit: the scene object (by id —
 * the shell never sees a SimObject across the ABI), its
 * properties if they arrived, and its distance from the self
 * position. has_properties is 0 when the properties never
 * arrived (an avatar hit, or an object the sim did not answer
 * for — and ALWAYS 0 for a no-property-filter search, which
 * fetches nothing); has_distance is 0 when the self position
 * or the object's world position is unknown (the hit is kept
 * then, unless a distance bound is set). owner_name is the
 * resolved name, or "" when the name cache does not know the
 * owner yet. Results come back in snapshot order; the shell
 * sorts for display. */
typedef struct LpAreaHit {
    char object_id[64];      /* object UUID string */
    char name[256];          /* "" when has_properties == 0 */
    char description[512];   /* "" when has_properties == 0 */
    char owner_id[64];       /* "" when has_properties == 0 */
    char owner_name[128];    /* "" when unresolved */
    float distance;          /* metres; valid only when has_distance */
    int32_t has_distance;    /* 1 = distance is known */
    int32_t has_properties;  /* 1 = name/description/owner arrived */
} LpAreaHit;

/*
 * lp_area_query_defaults — fill `out` with the query
 * defaults (rootOnly = 1, includeAvatars =
 * includeAttachments = 0, no distance bounds, no filters).
 * Pure helper: computed for real by the stub. Returns 0 on
 * success, -1 for a NULL out.
 */
int lp_area_query_defaults(LpAreaQuery* out);

/*
 * lp_blacklist_serialize — the persisted form of a blacklist
 * (AssetBlacklist.serialize): the `# linkpoint-asset-blacklist
 * v1` header, then one asset UUID per line, sorted so the
 * file is stable across saves. Pure helper: computed for
 * real by the stub (the stub sorts a copy of the ids —
 * lexicographic, byte order — and writes the header plus
 * one line per id). Returns 0 on success; -1 for a NULL
 * asset_ids / out, a negative count, or a NULL/empty id;
 * -2 when out_len is too small (nothing is written then —
 * the caller grows the buffer and retries). The caller
 * passes the ids in any order; the output is always sorted.
 */
int lp_blacklist_serialize(const char* const* asset_ids,
                           int32_t count, char* out, size_t out_len);

/*
 * lp_blacklist_deserialize — read the serialize() form back
 * (AssetBlacklist.deserialize, companion): tolerant — blank
 * lines, `#` comments and malformed lines are skipped, and
 * a foreign header (a Firestorm file dropped in by mistake)
 * yields an empty set rather than an error. Pure helper:
 * computed for real by the stub. A line is a bare UUID
 * (36 chars, 8-4-4-4-12 hex with hyphens); anything else is
 * skipped. `asset_ids` holds at most `capacity` UUID strings
 * (64 chars each, NUL-terminated); *out_count is the number
 * written. Returns 0 on success; -1 for a NULL text /
 * asset_ids / out_count or a negative capacity; -2 when
 * more valid ids exist than capacity holds (*out_count is
 * then the TOTAL valid count, so the caller knows how much
 * room it needs — the first `capacity` ids are still
 * written). Duplicates in the text are kept as written —
 * the core's set dedupes on load, the helper does not.
 */
int lp_blacklist_deserialize(const char* text,
                             char (*asset_ids)[64], int32_t capacity,
                             int32_t* out_count);

/*
 * lp_properties_request — the properties of `object_ids`
 * (ViewerSession.requestObjectProperties, :2085): store hits
 * come back at once; the rest are asked for over UDP, one
 * RequestObjectPropertiesFamily per object (requestFlags 0
 * for a plain request), deduped and bounded to
 * LP_MAX_PROPERTIES_IN_FLIGHT outstanding, waiting up to
 * LP_PROPERTIES_TIMEOUT_MS for the answers. `out` holds at
 * most out_capacity entries, in the order the ids were
 * asked; *out_count is the number written — ids that never
 * answered are simply absent, never invented. Returns
 * LP_OK on success (even when some ids never answered —
 * check *out_count), LP_NOT_LINKED until the export lands,
 * LP_INVALID_ARGUMENT for a NULL ids / out / out_count, a
 * negative count, or an out_capacity smaller than the number
 * of ids that answered (the caller grows the buffer and
 * retries — the answered set is not truncated silently).
 */
LpStatus lp_properties_request(const char* const* object_ids,
                               int32_t count, int64_t request_flags,
                               LpObjectProperties* out,
                               int32_t out_capacity,
                               int32_t* out_count);

/*
 * lp_area_search — run an Area Search over the current region
 * (ViewerSession.searchArea, :2128): the SceneStore snapshot
 * joined to the properties store, structural candidates first,
 * properties fetched for the candidates only when the query
 * has a property filter (see the section KDoc — a
 * no-property-filter search fetches nothing and its hits
 * carry has_properties = 0). `out` holds at most
 * out_capacity hits in snapshot order; *out_count is the
 * number written. Returns LP_OK on success, LP_NOT_LINKED
 * until the export lands, LP_INVALID_ARGUMENT for a NULL
 * query / out / out_count, or an out_capacity smaller than
 * the hit count (the caller grows the buffer and retries —
 * the hit list is not truncated silently).
 */
LpStatus lp_area_search(const LpAreaQuery* query, LpAreaHit* out,
                        int32_t out_capacity, int32_t* out_count);

/*
 * lp_derender — hide this object instance for the rest of the
 * session (ViewerSession.derender, :2149; DerenderStore).
 * `object_id` is the OBJECT instance UUID — never an asset
 * UUID. Returns LP_OK on success, LP_NOT_LINKED until the
 * export lands, LP_INVALID_ARGUMENT for a NULL / empty id.
 * Idempotent: derendering an already-derendered object is a
 * no-op success.
 */
LpStatus lp_derender(const char* object_id);

/*
 * lp_underender — show a temporarily derendered object again
 * (ViewerSession.underender, :2152). Returns LP_OK on
 * success, LP_NOT_LINKED until the export lands,
 * LP_INVALID_ARGUMENT for a NULL / empty id. Idempotent:
 * underendering an object that is not derendered is a no-op
 * success.
 */
LpStatus lp_underender(const char* object_id);

/*
 * lp_is_derendered — 1 when this object instance is
 * temporarily derendered this session (ViewerSession.
 * isDerendered, :2155), 0 when known but not derendered,
 * -1 when the id is unknown / the base is not linked.
 */
int lp_is_derendered(const char* object_id);

/*
 * lp_blacklist_asset — blacklist one of an object's assets
 * permanently (ViewerSession.blacklistAsset, :2163): the
 * asset stays hidden everywhere it appears, across relogs,
 * until lp_unblacklist_asset. `asset_id` is the ASSET UUID —
 * never an object UUID. The shell persists the list
 * (lp_blacklist_text) to its per-account file after this
 * call. Returns LP_OK on success, LP_NOT_LINKED until the
 * export lands, LP_INVALID_ARGUMENT for a NULL / empty id.
 * Idempotent: blacklisting an already-blacklisted asset is
 * a no-op success.
 */
LpStatus lp_blacklist_asset(const char* asset_id);

/*
 * lp_unblacklist_asset — remove an asset from the permanent
 * blacklist (ViewerSession.unblacklistAsset, :2166). The
 * shell persists the list after this call. Returns LP_OK on
 * success, LP_NOT_LINKED until the export lands,
 * LP_INVALID_ARGUMENT for a NULL / empty id. Idempotent:
 * unblacklisting an asset that is not blacklisted is a no-op
 * success.
 */
LpStatus lp_unblacklist_asset(const char* asset_id);

/*
 * lp_is_blacklisted — 1 when this asset is on the permanent
 * blacklist (ViewerSession.isBlacklisted, :2169), 0 when
 * known but not blacklisted, -1 when the id is unknown /
 * the base is not linked.
 */
int lp_is_blacklisted(const char* asset_id);

/*
 * lp_is_hidden — the draw-loop predicate (ViewerSession.
 * isHidden, :2179): 1 when the shell's Pass-1 draw list must
 * skip this object — its instance is derendered this session,
 * or any asset it is made of is blacklisted — 0 when it must
 * draw, -1 when the object id is unknown / the base is not
 * linked. `candidate_asset_ids` is the shell's candidate list
 * for the object (candidateAssets order: sculpt/mesh first,
 * then hasTexture-filtered textures, then PBR materials,
 * deduped; sound is NOT a candidate) — the C ABI cannot take
 * a SimObject, so the shell supplies the assets it already
 * holds from its own scene feed. A NULL list with
 * asset_count 0 means "no candidate assets" (the derender
 * half of the predicate still applies); a NULL list with a
 * non-zero count is -1.
 */
int lp_is_hidden(const char* object_id,
                 const char* const* candidate_asset_ids,
                 int32_t asset_count);

/*
 * lp_blacklist_load — load the permanent blacklist the shell
 * read from its per-account file (ViewerSession.
 * loadAssetBlacklist, :2183): replaces the set whole, through
 * the tolerant deserialize (blank lines, `#` comments and
 * malformed lines skipped). The shell calls this after login.
 * Returns LP_OK on success, LP_NOT_LINKED until the export
 * lands, LP_INVALID_ARGUMENT for a NULL text.
 */
LpStatus lp_blacklist_load(const char* text);

/*
 * lp_blacklist_text — the permanent blacklist in its
 * persisted form (ViewerSession.assetBlacklistText, :2188),
 * for the shell to save to its per-account file whenever the
 * set changes. Fills `out` (NUL-terminated) with the
 * serialize() form. Returns LP_OK on success, LP_NOT_LINKED
 * until the export lands (the stub echoes the EMPTY form —
 * header only, never a live value), LP_INVALID_ARGUMENT for
 * a NULL out or a zero out_len, and LP_INVALID_ARGUMENT
 * when out_len is too small (nothing is written then).
 */
LpStatus lp_blacklist_text(char* out, size_t out_len);

/*
 * lp_blacklist_list — the blacklisted asset ids, for the
 * Asset Blacklist manager (ViewerSession.blacklistedAssets,
 * :2191). `asset_ids` holds at most `capacity` UUID strings
 * (64 chars each, NUL-terminated); *out_count is the number
 * written. Returns LP_OK on success, LP_NOT_LINKED until
 * the export lands, LP_INVALID_ARGUMENT for a NULL
 * asset_ids / out_count, a negative capacity, or a capacity
 * smaller than the set size (*out_count is then the TOTAL
 * size, so the caller knows how much room it needs — the
 * first `capacity` ids are still written).
 */
LpStatus lp_blacklist_list(char (*asset_ids)[64], int32_t capacity,
                           int32_t* out_count);

/* ---- Animation Override (U-52, design §14) ------------------------ */
/*
 * Contract for the base's U-52 built-in multi-track Animation
 * Override, CORE LANDED in linkpoint-base remote main 33a45459
 * (Nov 30, 2026; suite 905 -> 955, +50: 44
 * AnimationOverrideTest + 6 AnimationOverrideSessionTest;
 * live legs A+C green against the local OpenSim).
 * Verified present on current remote base main f251ca87:
 *   src/commonMain/kotlin/app/linkpoint/core/scene/
 *     AnimationOverride.kt (66,013 bytes, blob d2fe9000) —
 *     AoSet model, AoEngine state machine, built-in UUID
 *     table pinned from the official viewer
 *     llanimationstates.cpp @ cf586871, AoSetSerial LLSD-XML
 *     form, AoInventoryLayout folder-name encodings
 *   src/commonMain/kotlin/app/linkpoint/core/ViewerSession.kt
 *     (:424-431 animationOverride field + 100 ms tick loop;
 *     :1497 applyOwnAnimations for self; :2198-2244 the
 *     session verbs aoCurrentState / aoPlaying /
 *     setAnimationOverrideEnabled / selectAoSet /
 *     updateAoState / cycleAoStateNext / cycleAoStatePrevious
 *     / reassertAlwaysAnimations / sendOwnAnimations;
 *     :2872-2880 applyOwnAnimations; :2906 tick loop)
 *   src/commonTest/.../scene/AnimationOverrideTest.kt (44
 *     tests) + src/jvmTest/.../AnimationOverrideSessionTest.kt
 *     (6 tests) — the vectors this harness ports where they
 *     apply (see tools/ao_harness.cpp).
 * Design §14 U-52. Pinned against remote f251ca87 via the
 * GitHub API + raw reads — NOT from the local base-seed
 * clone (stale/dirty: U-67 + U-52 AO overhaul in flight
 * there; Session 2 flag blocks base-seed ops).
 *
 * COUNTED NAMES (this section): +10, PROPOSED-ONLY — the
 * freeze moves 234 -> 244 standalone / 244 -> 254 standing
 * order. The ten names are the session verbs, mirroring
 * the base verbs field-for-field:
 *   lp_ao_enable, lp_ao_disable, lp_ao_select_set,
 *   lp_ao_update_state, lp_ao_cycle_next,
 *   lp_ao_cycle_previous, lp_ao_reassert_always,
 *   lp_ao_effective_playlist, lp_ao_set_text,
 *   lp_ao_load_set_text.
 * They are PROPOSED-ONLY until the U-52 C-ABI claim freezes
 * them. Pure helpers in this section (lp_ao_builtin_uuid,
 * lp_ao_state_by_remap_id, lp_ao_state_by_name,
 * lp_ao_is_transient, lp_ao_is_cleanup_state,
 * lp_ao_set_folder_name, lp_ao_state_folder_name,
 * lp_ao_track_folder_name, lp_ao_group_folder_name,
 * lp_ao_format_two_decimals) are NOT counted — they are
 * shell-side math / table lookups computed for real by
 * the stub, as in the earlier sections.
 *
 * THE MODEL (do not "simplify" it):
 *   - 26 states, STANDING = 0 ... ALWAYS = 25
 *     (AOSTATES_MAX = 26); the Always state's remap id is
 *     null and it is never picked up by motion mapping.
 *     Shared remap ids: FLOATING shares HOVER with
 *     HOVERING, SWIMMING_FORWARD shares FLY with FLYING,
 *     SWIMMING_UP shares HOVER_UP with FLYING_UP,
 *     SWIMMING_DOWN shares HOVER_DOWN with FLYING_DOWN;
 *     byRemapId returns the FIRST state in enum order with
 *     that remap id (getStateByRemapID), and the swim
 *     states are reached only through the engine's
 *     underwater mapping, never through the remap lookup.
 *     SIT_GROUND normalises to SIT_GROUND_CONSTRAINED
 *     before the lookup; a zero id never maps.
 *   - An AO set maps each state to its steps (one
 *     animation, or a GROUP playing several
 *     simultaneously) + its named parallel tracks (each
 *     with its own list, cycle, random and cycle time).
 *     The runtime cursors (current step / track indices,
 *     which animations are playing) live in the ENGINE,
 *     not the set — a set is pure persisted data, so it
 *     can be copied, serialised and reloaded without
 *     losing its place. Set-level options come from the
 *     set folder-name encoding: :SO sit override, :SM
 *     smart sit, :DM mouselook-stand-disable.
 *   - The engine is list-based: ViewerSession feeds
 *     AoEngine.onSignaled for every AvatarAnimation for
 *     SELF, sends the returned toggles as ONE batched
 *     AgentAnimation message (the Slipstream "one
 *     message" rule), and feeds effectivePlaylist to the
 *     AnimationPlayer. The per-motion hook of Firestorm
 *     (LLVOAvatar::startMotion / stopMotion calling
 *     AOEngine::override(id, start) per motion) becomes a
 *     DIFF here: stops before starts (a state change is
 *     an old stop plus a new start, and the stop must
 *     land first so the cleanup loop does not kill the
 *     new state's step). Other avatars pass through raw.
 *   - A built-in re-appearing after absence is a fresh
 *     start (the step cycle advances); a built-in
 *     persisting across lists is a no-op; a built-in
 *     disappearing stops the override — except when the
 *     engine itself system-stopped it
 *     (ignoreMotionStopOnce).
 *   - TYPE is an overlay, never a posture state for
 *     cleanup / last-motion purposes: it never stops the
 *     posture state's tracks and never becomes the set
 *     motion; on a TYPE stop the front animation is
 *     returned and the previous state's timer is reset.
 *   - Transient motions (SIT_GROUND,
 *     SIT_GROUND_CONSTRAINED, PRE_JUMP, STANDUP, LAND,
 *     MEDIUM_LAND): ALL replacement animations start AND
 *     the built-in also starts locally (the viewer needs
 *     the Linden animation to know the agent's state);
 *     on stop the replacements stop and the built-in
 *     passes through. They are excluded from the cleanup
 *     list. The ground-sit built-in is never stopped
 *     (removing it stands the avatar up); ANIM_AGENT_WALK
 *     is never stopped (walking-backwards facing depends
 *     on it).
 *   - SIT start sends START(SIT_GENERIC) as cycle-point
 *     cover-up plus the smart-sit one-shot timer (0.1 s
 *     x 10 ticks, ~1 s, calling checkSitCancel); SIT stop
 *     stops SIT_GENERIC.
 *   - Cycle off-by-one, Firestorm-faithful:
 *     getAnimationsForState / getAnimationForTrack
 *     increment BEFORE returning when cycle is on, so a
 *     cycling track's first play is index 1, not 0
 *     (mCurrentAnimation starts 0); with cycle off the
 *     first animation always plays. Random is a uniform
 *     pick, repeats allowed (Slipstream deliberately
 *     avoids repeats; this engine does not).
 *   - Always (corrected against the survey's F292.4):
 *     startAlwaysAnimations starts ONE step's animations
 *     — the current step — plus each track's current
 *     animation; the step CYCLES via cycleAlwaysStep on
 *     its timer. Always is a cycling single step plus
 *     parallel tracks, exactly like a posture state for
 *     steps. The Always missing-reassert runs every 2 s
 *     (tick) and on every signal (onlyIfMissing = true);
 *     the full re-assert (onlyIfMissing = false) runs on
 *     teleport / region change.
 *   - Stop-system-animations (narrower than the survey's
 *     F292.5 wording): Firestorm does NOT send STOP for
 *     the overridden built-in in the normal override()
 *     start path. The built-in is stopped (a) on ENABLE —
 *     sendAnimationRequest(mLastOverriddenMotion, STOP)
 *     (enable():796), the one place the overridden
 *     built-in itself is stopped — unless it is a sit
 *     (stopping a sit built-in stands the avatar up);
 *     (b) the VARIANTS on enable, because the viewer
 *     itself started them locally while the AO was off
 *     (sex-based remap + stand-variant cycling). The
 *     cleanup loop stops leftover REPLACEMENT animations
 *     in other states, not built-ins. The Slipstream "6
 *     times per 10 s" re-stop cap is Slipstream-doc only,
 *     not a line in aoengine.cpp.
 *   - The core performs NO sex-based remap and never
 *     starts the stand/walk/run/sit variants locally
 *     (U-13 plays the signaled list verbatim). The
 *     variant UUID lists are exposed as data
 *     (LP_AO_BUILTIN_STAND_1..4 / WALK_NEW /
 *     FEMALE_WALK / FEMALE_WALK_NEW / RUN_NEW /
 *     FEMALE_RUN_NEW / SIT_FEMALE / SIT_GENERIC /
 *     SIT_GROUND / SIT_GROUND_CONSTRAINED) for a
 *     remapping shell, which must stop the variants IT
 *     started. The core DOES send Firestorm's enable-time
 *     variant STOPs (no-ops on the sim unless a sim
 *     signals a variant, in which case they correctly
 *     clear it).
 *   - Finding (pinned by the echo-interleaved
 *     state-change test, U-52 leg A): CLEANUP_STATES was
 *     built eagerly and read nulls from the circular
 *     AoState <-> BuiltInAnimations init — fixed lazy.
 *     The 20 cleanup states are listed in
 *     lp_ao_is_cleanup_state's KDoc below.
 *   - The LLSD-XML serial form (AoSetSerial, version 1)
 *     is the set's persisted form: shells own the
 *     per-account file, the core holds the model + its
 *     serial form — the same settlement as U-51's
 *     blacklist. Unknown keys are ignored on parse,
 *     missing keys default.
 *   - Honest limits (core-side, inherited here): the
 *     scripted session test proves wire + engine state,
 *     not the player's loaded-playing set; the sim
 *     AvatarAnimation echo is unproven live in this
 *     sandbox; AO richness proof is Joe on a real grid +
 *     a second viewer. Underwater transitions
 *     (mTransitionId) need a below-water signal the core
 *     does not have yet — swim states are reachable only
 *     when AoEngine.underWater is set by a caller that
 *     can compute it (region water height vs agent
 *     position).
 *
 * DELIBERATELY NOT DECLARED (no symbol, ever, in this
 * chunk):
 *   - NO ZHAO-II notecard import symbol (no notecard
 *     reader in the base — shell-side follow-up).
 *   - NO Firestorm-set-reading symbol (reading sets in
 *     place from inventory needs inventory traversal +
 *     link resolution — follow-up; the folder layout is
 *     pinned as constants / folder-name helpers only).
 *   - NO editor / floater / set-picker symbol (the shell
 *     floater/editor/set picker are shell-side follow-up).
 *   - NO sex-based remap symbol (the core does none;
 *     a remapping shell owns its own variant stops).
 *   - NO per-motion hook symbol (startMotion/stopMotion
 *     is Firestorm-internal; the C ABI surface is the
 *     list diff: lp_ao_effective_playlist over the
 *     signaled list).
 *   - NO underwater-transition symbol (no below-water
 *     signal in the core yet).
 *   - NO "stop built-in on override start" symbol (the
 *     normal start path does not stop it — see above).
 *   - NO no-repeat random symbol (uniform with repeats
 *     is the pinned rule; Slipstream's no-repeat is NOT
 *     copied).
 *   - NO mAnimationChangedSignal symbol (the session
 *     surface exposes the current state + playing set
 *     instead; the shell reads them from the playlist /
 *     set text — no separate getters in this chunk).
 *
 * TRAPS (pinned, do not "fix"):
 *   - 26 states, NOT 27 (survey F292.4 correction).
 *   - Always steps cycle ONE step at a time via
 *     cycleAlwaysStep — NOT all steps together.
 *   - The built-in is stopped ONLY on enable — never on
 *     the normal override start path.
 *   - Cycle off-by-one: a cycling track's first play is
 *     step 1, not step 0.
 *   - Random is uniform WITH repeats.
 *   - Hook at motion start/stop for the SELF avatar
 *     only — other avatars pass through raw.
 *   - SIT_GROUND normalises to SIT_GROUND_CONSTRAINED
 *     in the remap lookup; a zero id never maps; the
 *     first state in enum order wins a shared remap id.
 *   - The ground-sit built-in is never stopped; WALK is
 *     never stopped; TYPE never becomes the set motion.
 *   - A group step is a step whose members play
 *     simultaneously (folder `<name>:OR<sortOrder>`); a
 *     single-member step is not a group.
 *   - The set text is OPAQUE to the shell: the shell
 *     passes the LLSD-XML through to its per-account
 *     file and back, never hand-edits it.
 */

/* C-ABI transport caps for the AO shapes below. These are
 * the shell-side buffer limits, NOT core limits — the core's
 * lists are unbounded. A set larger than a cap is truncated
 * at the boundary when loaded (lp_ao_load_set_text reports
 * -2 with the total count, like the U-51 blacklist), never
 * silently split. */
#define LP_AO_MAX_STEPS 16
#define LP_AO_MAX_STEP_MEMBERS 8
#define LP_AO_MAX_TRACKS 4
#define LP_AO_MAX_TRACK_ANIMATIONS 16
#define LP_AO_STATE_COUNT 26

/* The built-in animation UUID table, value-for-value
 * against the official viewer's llanimationstates.cpp @
 * cf586871 (the survey's pinned table matches the source
 * on every entry; the core's AnimationOverrideTest
 * builtInUuidTableMatchesOfficialViewer asserts all 37). */
#define LP_AO_BUILTIN_STAND "2408fe9e-df1d-1d7d-f4ff-1384fa7b350f"
#define LP_AO_BUILTIN_STAND_1 "15468e00-3400-bb66-cecc-646d7c14458e"
#define LP_AO_BUILTIN_STAND_2 "370f3a20-6ca6-9971-848c-9a01bc42ae3c"
#define LP_AO_BUILTIN_STAND_3 "42b46214-4b44-79ae-deb8-0df61424ff4b"
#define LP_AO_BUILTIN_STAND_4 "f22fed8b-a5ed-2c93-64d5-bdd8b93c889f"
#define LP_AO_BUILTIN_WALK "6ed24bd8-91aa-4b12-ccc7-c97c857ab4e0"
#define LP_AO_BUILTIN_WALK_NEW "33339176-7ddc-9397-94a4-bf3403cbc8f5"
#define LP_AO_BUILTIN_FEMALE_WALK "f5fc7433-043d-e819-8298-f519a119b688"
#define LP_AO_BUILTIN_FEMALE_WALK_NEW "d60c41d2-7c24-7074-d3fa-6101cea22a51"
#define LP_AO_BUILTIN_RUN "05ddbff8-aaa9-92a1-2b74-8fe77a29b445"
#define LP_AO_BUILTIN_RUN_NEW "1ab1b236-cd08-21e6-0cbc-0d923fc6eca2"
#define LP_AO_BUILTIN_FEMALE_RUN_NEW "85995026-eade-5d78-d364-94a64512cb66"
#define LP_AO_BUILTIN_SIT "1a5fe8ac-a804-8a5d-7cbd-56bd83184568"
#define LP_AO_BUILTIN_SIT_FEMALE "b1709c8d-ecd3-54a1-4f28-d55ac0840782"
#define LP_AO_BUILTIN_SIT_GENERIC "245f3c54-f1c0-bf2e-811f-46d8eeb386e7"
#define LP_AO_BUILTIN_SIT_GROUND "1c7600d6-661f-b87b-efe2-d7421eb93c86"
#define LP_AO_BUILTIN_SIT_GROUND_CONSTRAINED "1a2bd58e-87ff-0df8-0b4c-53e047b0bb6e"
#define LP_AO_BUILTIN_SIT_TO_STAND "a8dee56f-2eae-9e7a-05a2-6fb92b97e21e"
#define LP_AO_BUILTIN_CROUCH "201f3fdf-cb1f-dbec-201f-7333e328ae7c"
#define LP_AO_BUILTIN_CROUCHWALK "47f5f6fb-22e5-ae44-f871-73aaaf4a6022"
#define LP_AO_BUILTIN_LAND "7a17b059-12b2-41b1-570a-186368b6aa6f"
#define LP_AO_BUILTIN_MEDIUM_LAND "f4f00d6e-b9fe-9292-f4cb-0ae06ea58d57"
#define LP_AO_BUILTIN_STANDUP "3da1d753-028a-5446-24f3-9c9b856d9422"
#define LP_AO_BUILTIN_FALLDOWN "666307d9-a860-572d-6fd4-c3ab8865c094"
#define LP_AO_BUILTIN_FLY "aec4610c-757f-bc4e-c092-c6e9caf18daf"
#define LP_AO_BUILTIN_FLYSLOW "2b5a38b2-5e00-3a97-a495-4c826bc443e6"
#define LP_AO_BUILTIN_HOVER "4ae8016b-31b9-03bb-c401-b1ea941db41d"
#define LP_AO_BUILTIN_HOVER_DOWN "20f063ea-8306-2562-0b07-5c853b37b31e"
#define LP_AO_BUILTIN_HOVER_UP "62c5de58-cb33-5743-3d07-9e4cd4352864"
#define LP_AO_BUILTIN_JUMP "2305bd75-1ca9-b03b-1faa-b176b8a8c49e"
#define LP_AO_BUILTIN_PRE_JUMP "7a4e87fe-de39-6fcb-6223-024b00893244"
#define LP_AO_BUILTIN_TURNLEFT "56e0ba0d-4a9f-7f27-6117-32f2ebbf6135"
#define LP_AO_BUILTIN_TURNRIGHT "2d6daa51-3192-6794-8e2e-a15f8338ec30"
#define LP_AO_BUILTIN_TYPE "c541c47f-e0c0-058b-ad1a-d6ae3a4584d9"
#define LP_AO_BUILTIN_AWAY "fd037134-85d4-f241-72c6-4f42164fedee"
#define LP_AO_BUILTIN_DO_NOT_DISTURB "efcf670c-2d18-8128-973a-034ebc806b67"
#define LP_AO_BUILTIN_SNAPSHOT "eae8905b-271a-99e2-4c0e-31106afd100c"

/* The Firestorm inventory-folder layout for AO sets
 * (aoengine.cpp), as constants for a shell that reads or
 * writes sets in place. Layout: `#Firestorm` (at the
 * inventory root) -> `#AO` -> `<set>` -> `<state>` folders,
 * steps as animation links inside the state folder, groups
 * as `<name>:OR<sortOrder>` subfolders and tracks as
 * `<name>:TR[:CT<time>][:CY][:RN]` subfolders. */
#define LP_AO_FOLDER_ROOT "#Firestorm"
#define LP_AO_FOLDER_AO "#AO"
#define LP_AO_SET_SIT_OVERRIDE_SUFFIX ":SO"
#define LP_AO_SET_SMART_SUFFIX ":SM"
#define LP_AO_SET_MOUSELOOK_STAND_DISABLE_SUFFIX ":DM"
#define LP_AO_SET_DEFAULT_SUFFIX ":**"
#define LP_AO_TRACK_SUFFIX ":TR"
#define LP_AO_GROUP_SUFFIX ":OR"

/* LpAoState — the 26 AO states, in Firestorm's enum order
 * (AOSet in fs-aoset.h:33-60). The ordinal IS the state
 * index: LpAoSet.states[i] is the configuration for state
 * i, and LpAoState is the index type for
 * lp_ao_update_state. ALWAYS = 25 has a null remap id and
 * is never picked up by motion mapping. */
typedef enum LpAoState {
    LP_AO_STATE_STANDING = 0,
    LP_AO_STATE_WALKING = 1,
    LP_AO_STATE_RUNNING = 2,
    LP_AO_STATE_SITTING = 3,
    LP_AO_STATE_SITTING_ON_GROUND = 4,
    LP_AO_STATE_CROUCHING = 5,
    LP_AO_STATE_CROUCH_WALKING = 6,
    LP_AO_STATE_LANDING = 7,
    LP_AO_STATE_SOFT_LANDING = 8,
    LP_AO_STATE_STANDING_UP = 9,
    LP_AO_STATE_FALLING = 10,
    LP_AO_STATE_FLYING_DOWN = 11,
    LP_AO_STATE_FLYING_UP = 12,
    LP_AO_STATE_FLYING = 13,
    LP_AO_STATE_FLYING_SLOW = 14,
    LP_AO_STATE_HOVERING = 15,
    LP_AO_STATE_JUMPING = 16,
    LP_AO_STATE_PRE_JUMPING = 17,
    LP_AO_STATE_TURNING_RIGHT = 18,
    LP_AO_STATE_TURNING_LEFT = 19,
    LP_AO_STATE_TYPING = 20,
    LP_AO_STATE_FLOATING = 21,
    LP_AO_STATE_SWIMMING_FORWARD = 22,
    LP_AO_STATE_SWIMMING_UP = 23,
    LP_AO_STATE_SWIMMING_DOWN = 24,
    LP_AO_STATE_ALWAYS = 25
} LpAoState;

/* LpAoAnimation — one animation in an AO set (Firestorm's
 * AOAnimation): the asset to play, the inventory item it
 * came from (for "find original in inventory"), and the
 * sort order the set folder carries. The asset id is the
 * one the engine plays; a zero asset id means the shell
 * has not resolved the inventory item to an asset yet,
 * and the engine skips it. */
typedef struct LpAoAnimation {
    char name[64];
    char asset_id[64];      /* UUID string; "" / zero = unresolved */
    char inventory_id[64];  /* UUID string; zero = none */
    int32_t sort_order;     /* -1 = unset */
} LpAoAnimation;

/* LpAoStep — one step of a state (Firestorm's
 * AOAnimationStep): one animation, or a group playing
 * several simultaneously. A step with two or more members
 * IS a group step (folder `<name>:OR<sortOrder>`); a
 * step with zero or one member is a single. Members play
 * simultaneously, in listed order. */
typedef struct LpAoStep {
    char name[64];
    char inventory_id[64];  /* UUID string; zero = none */
    int32_t sort_order;     /* -1 = unset */
    LpAoAnimation members[LP_AO_MAX_STEP_MEMBERS];
    int32_t member_count;   /* 0..LP_AO_MAX_STEP_MEMBERS */
} LpAoStep;

/* LpAoGroup — the named group-step form: a step whose
 * members play simultaneously, as the folder layout
 * carries it (`<name>:OR<sortOrder>`). Same shape as a
 * multi-member LpAoStep; the shell uses this struct when
 * it builds or names a group, and LpAoStep when it holds
 * the step in a state configuration. */
typedef struct LpAoGroup {
    char name[64];
    int32_t sort_order;     /* -1 = unset */
    LpAoAnimation members[LP_AO_MAX_STEP_MEMBERS];
    int32_t member_count;   /* 0..LP_AO_MAX_STEP_MEMBERS */
} LpAoGroup;

/* LpAoTrack — one named parallel track of a state
 * (Firestorm's AOTrack): its own list, cycle, random and
 * cycle time. A track's timer fires only when the track
 * cycles, has a cycle time, and has more than one
 * animation. */
typedef struct LpAoTrack {
    char name[64];
    char inventory_id[64];  /* UUID string; zero = none */
    int32_t cycle;          /* 1 = cycle through animations */
    int32_t random;         /* 1 = uniform pick, repeats allowed */
    float cycle_time;       /* seconds; 0 = no timer */
    LpAoAnimation animations[LP_AO_MAX_TRACK_ANIMATIONS];
    int32_t animation_count; /* 0..LP_AO_MAX_TRACK_ANIMATIONS */
} LpAoTrack;

/* LpAoStateConfig — the configuration of one state in a
 * set: its steps, its tracks, and its cycle behaviour.
 * `state` must equal the index this config sits at in
 * LpAoSet.states (the shell fills it in when it builds
 * the set; the core ignores a mismatched value and uses
 * the index). */
typedef struct LpAoStateConfig {
    int32_t state;          /* LpAoState ordinal */
    int32_t cycle;          /* 1 = cycle through steps */
    int32_t random;         /* 1 = uniform pick, repeats allowed */
    float cycle_time;       /* seconds; 0 = no timer */
    LpAoStep steps[LP_AO_MAX_STEPS];
    int32_t step_count;     /* 0..LP_AO_MAX_STEPS */
    LpAoTrack tracks[LP_AO_MAX_TRACKS];
    int32_t track_count;    /* 0..LP_AO_MAX_TRACKS */
} LpAoStateConfig;

/* LpAoSet — an AO set (Firestorm's AOSet): a named set of
 * state configurations plus the set-level options. The
 * runtime cursors live in the engine, not here — this is
 * pure, persisted data. `states[i]` is the configuration
 * for LpAoState i; `states_present` is the bitmask of
 * configured states (bit i set = state i has a config).
 * Set-level options come from the folder-name encoding:
 * sit_override (`:SO`), smart (`:SM`),
 * mouselook_stand_disable (`:DM`). A copy under a new name
 * drops the inventory id (Firestorm's set cloning). */
typedef struct LpAoSet {
    char name[128];
    char inventory_id[64];  /* UUID string; zero = no folder yet */
    int32_t sit_override;   /* 1 = override sits */
    int32_t smart;          /* 1 = smart sit (back off on seat scripts) */
    int32_t mouselook_stand_disable; /* 1 = no stand override in mouselook */
    LpAoStateConfig states[LP_AO_STATE_COUNT];
    uint32_t states_present; /* bit i = state i configured */
} LpAoSet;

/* LpAoToggle — one AgentAnimation toggle: start or stop
 * one animation on our own avatar. The session sends the
 * engine's toggles as ONE batched AgentAnimation message. */
typedef struct LpAoToggle {
    char animation_id[64];  /* UUID string */
    int32_t start;          /* 1 = start, 0 = stop */
} LpAoToggle;

/* LpAoSignaled — one signaled animation for the self
 * avatar: the animation id, its sequence id (for restart
 * detection in the player), and the source object id from
 * the AvatarAnimation message's parallel
 * AnimationSourceList (`has_source` 0 when the message
 * carried no source for this entry). */
typedef struct LpAoSignaled {
    char animation_id[64];  /* UUID string */
    int32_t sequence_id;
    char source_id[64];     /* UUID string; "" when has_source == 0 */
    int32_t has_source;     /* 1 = source_id is meaningful */
} LpAoSignaled;

/* LpAoPlaylistEntry — one entry of the effective playlist
 * the player runs for the self avatar: the animation id
 * and the sequence id it plays under (the sim's sequence
 * id for signaled animations; a synthetic id the engine
 * assigns when a replacement (re)starts, so the player
 * restarts it when its step cycles). */
typedef struct LpAoPlaylistEntry {
    char animation_id[64];  /* UUID string */
    int32_t sequence_id;
} LpAoPlaylistEntry;

/*
 * lp_ao_builtin_uuid — the built-in UUID for a name
 * ("STAND", "WALK_NEW", "SIT_GENERIC", ... — the 37 names
 * of the AnimationOverrideTest table, case-insensitive).
 * Pure helper: computed for real by the stub. Fills `out`
 * (NUL-terminated) with the canonical 8-4-4-4-12 lowercase
 * form. Returns 0 on success; -1 for a NULL name / out, a
 * zero out_len, an unknown name, or an out_len too small
 * (nothing is written then).
 */
int lp_ao_builtin_uuid(const char* name, char* out, size_t out_len);

/*
 * lp_ao_state_by_remap_id — the state a built-in motion
 * maps to (AoState.byRemapId / getStateByRemapID,
 * aoset.cpp:155-177): a null/zero id never maps (-1);
 * SIT_GROUND is normalised to SIT_GROUND_CONSTRAINED
 * first (so it returns SITTING_ON_GROUND = 4); then the
 * FIRST state in enum order with that remap id wins
 * (HOVER -> HOVERING, not FLOATING; FLY -> FLYING, not
 * SWIMMING_FORWARD). Pure helper: computed for real by
 * the stub. Returns the LpAoState ordinal, or -1 for a
 * NULL / empty / zero / unknown id.
 */
int lp_ao_state_by_remap_id(const char* uuid);

/*
 * lp_ao_state_by_name — a state by its display name or any
 * ZHAO-II alternate name, case-insensitive (AoState.byName):
 * "Standing", "Stand.1".."Stand.3" -> STANDING;
 * "Walk.N" -> WALKING; "Sit.G" -> SITTING_ON_GROUND;
 * "Hover.D"/"Hover.U" -> FLYING_DOWN/FLYING_UP;
 * "Swim.H"/"Swim.N"/"Swim.U"/"Swim.D" -> FLOATING /
 * SWIMMING_FORWARD / SWIMMING_UP / SWIMMING_DOWN;
 * "Always" -> ALWAYS. Pure helper: computed for real by
 * the stub. Returns the LpAoState ordinal, or -1 for a
 * NULL / empty / unknown name.
 */
int lp_ao_state_by_name(const char* name);

/*
 * lp_ao_is_transient — whether a built-in motion is
 * transient (BuiltInAnimations.TRANSIENT): SIT_GROUND,
 * SIT_GROUND_CONSTRAINED, PRE_JUMP, STANDUP, LAND,
 * MEDIUM_LAND. Transient motions start all their
 * replacements AND the built-in locally; on stop the
 * replacements stop and the built-in passes through.
 * Pure helper: computed for real by the stub. Returns 1
 * for a transient id, 0 for a known non-transient id, -1
 * for a NULL / empty / unknown id.
 */
int lp_ao_is_transient(const char* uuid);

/*
 * lp_ao_is_cleanup_state — whether a state is covered by
 * the cleanup loop (BuiltInAnimations.CLEANUP_STATES, the
 * stopCurrentAnimations sweep, aoengine.cpp:989-1040):
 * the 20 posture states STANDING, WALKING, RUNNING,
 * SITTING, SITTING_ON_GROUND, CROUCHING, CROUCH_WALKING,
 * FALLING, FLYING_DOWN, FLYING_UP, FLYING, FLYING_SLOW,
 * HOVERING, JUMPING, TURNING_RIGHT, TURNING_LEFT,
 * FLOATING, SWIMMING_FORWARD, SWIMMING_UP, SWIMMING_DOWN.
 * NOT covered: LANDING, SOFT_LANDING, STANDING_UP,
 * PRE_JUMPING (transient states) and TYPING + ALWAYS
 * (TYPE is an overlay; Always is not a posture state).
 * Pure helper: computed for real by the stub. Returns 1
 * when the state is in the cleanup set, 0 when it is a
 * known state outside it, -1 for an out-of-range state.
 */
int lp_ao_is_cleanup_state(int32_t state);

/*
 * lp_ao_format_two_decimals — the `:CT%.2f` formatting
 * (AoInventoryLayout.formatTwoDecimals, llformat in the
 * source) without String.format: rounds half away from
 * zero at the second decimal (2.5 -> "2.50", 0.1 ->
 * "0.10", 10 -> "10.00"). Pure helper: computed for
 * real by the stub. Returns 0 on success; -1 for a NULL
 * out, a zero out_len, or an out_len too small (nothing
 * is written then). Negative values are formatted with
 * a leading '-' (the core never emits one — cycle times
 * are non-negative — but the helper does not hide it).
 */
int lp_ao_format_two_decimals(float value, char* out, size_t out_len);

/*
 * lp_ao_set_folder_name — the folder name a set
 * serialises to (AoInventoryLayout.setFolderName, without
 * the default-set `:**` suffix): `<name>[:SO][:SM][:DM]`
 * in that fixed order. Pure helper: computed for real by
 * the stub. Returns 0 on success; -1 for a NULL set /
 * out, a zero out_len, or an out_len too small (nothing
 * is written then).
 */
int lp_ao_set_folder_name(const LpAoSet* set, char* out, size_t out_len);

/*
 * lp_ao_state_folder_name — the folder name a state
 * configuration serialises to
 * (AoInventoryLayout.stateFolderName): `<name>[:CT<time>]
 * [:CY][:RN]` — the cycle time first (two decimals,
 * only when > 0), then :CY when cycling, then :RN when
 * random. Pure helper: computed for real by the stub.
 * Returns 0 on success; -1 for a NULL config / out, a
 * zero out_len, an out-of-range state, or an out_len too
 * small (nothing is written then).
 */
int lp_ao_state_folder_name(const LpAoStateConfig* config, char* out, size_t out_len);

/*
 * lp_ao_track_folder_name — the folder name a track
 * serialises to (AoInventoryLayout.trackFolderName):
 * `<name>:TR[:CT<time>][:CY][:RN]` — the :TR marker is
 * always present, then the same suffixes as a state.
 * Pure helper: computed for real by the stub. Returns 0
 * on success; -1 for a NULL track / out, a zero out_len,
 * or an out_len too small (nothing is written then).
 */
int lp_ao_track_folder_name(const LpAoTrack* track, char* out, size_t out_len);

/*
 * lp_ao_group_folder_name — the folder name a group step
 * serialises to (AoInventoryLayout.groupFolderName):
 * `<name>:OR<sortOrder>`. Pure helper: computed for
 * real by the stub. Returns 0 on success; -1 for a NULL
 * group / out, a zero out_len, or an out_len too small
 * (nothing is written then).
 */
int lp_ao_group_folder_name(const LpAoGroup* group, char* out, size_t out_len);

/*
 * lp_ao_enable — enable the animation override
 * (ViewerSession.setAnimationOverrideEnabled(true),
 * :2210; AoEngine.enable()): start the Always
 * animations, stop the overridden built-in on the sim
 * (unless it is a sit — stopping a sit built-in stands
 * the avatar up), re-apply the override for the last
 * signaled motion, and stop the variants for that motion
 * (stand / walk / run / sit). The transition toggles go
 * out as one batched AgentAnimation message. Enabling
 * when already enabled is a no-op (no toggles). Returns
 * LP_OK on success, LP_NOT_LINKED until the export
 * lands. NOTE: the built-in stop happens ONLY here —
 * never on the normal override start path.
 */
LpStatus lp_ao_enable(void);

/*
 * lp_ao_disable — disable the animation override
 * (ViewerSession.setAnimationOverrideEnabled(false),
 * :2210; AoEngine.disable()): stop the sit cover-up, the
 * tracks and the Always animations, stop every leftover
 * state animation, and restore the Linden animation —
 * unless the last overridden motion was a sit and foreign
 * (seat-scripted) animations are playing (then the seat
 * keeps the pose). Disabling when already disabled is a
 * no-op. Returns LP_OK on success, LP_NOT_LINKED until
 * the export lands.
 */
LpStatus lp_ao_disable(void);

/*
 * lp_ao_select_set — select the active AO set
 * (ViewerSession.selectAoSet, :2215; AoEngine.selectSet):
 * stop everything the old set was playing, then — if
 * enabled — start the Always animations and re-apply the
 * override for the last signaled motion under the new
 * set. A NULL set deselects (stops everything, selects
 * nothing). The shell passes the set it loaded from its
 * per-account file (lp_ao_load_set_text) or built in its
 * editor. Returns LP_OK on success, LP_NOT_LINKED until
 * the export lands.
 */
LpStatus lp_ao_select_set(const LpAoSet* set);

/*
 * lp_ao_update_state — replace one state's configuration
 * in the active set (ViewerSession.updateAoState, :2221;
 * AoEngine.updateAoState — the "set state mapping" verb):
 * if that state is currently playing, its step and tracks
 * are stopped and re-started from the current step index
 * (clamped to the new step list), like Firestorm's
 * syncPlayingStep; the Always state restarts wholesale.
 * `state` is the LpAoState ordinal; `config->state` must
 * match it. Returns LP_OK on success, LP_NOT_LINKED
 * until the export lands, LP_INVALID_ARGUMENT for a NULL
 * config or an out-of-range state.
 */
LpStatus lp_ao_update_state(int32_t state, const LpAoStateConfig* config);

/*
 * lp_ao_cycle_next — cycle the active state's step
 * forward (ViewerSession.cycleAoStateNext, :2226; the
 * shell's next-stand; AoEngine.cycle(NEXT)). Manual
 * cycling adjusts the index directly and works even
 * with cycling switched off; it wraps at the last step.
 * Skipped when sitting with sit-override off, or
 * standing in mouselook with mouselook-stand-disable; a
 * no-op when the animation did not change; shared
 * animations are not restarted. Returns LP_OK on
 * success, LP_NOT_LINKED until the export lands.
 */
LpStatus lp_ao_cycle_next(void);

/*
 * lp_ao_cycle_previous — cycle the active state's step
 * backward (ViewerSession.cycleAoStatePrevious, :2231;
 * the shell's previous-stand; AoEngine.cycle(PREVIOUS)).
 * Same gating and no-op rules as lp_ao_cycle_next, in
 * the other direction; wraps from step 0 to the last
 * step. Returns LP_OK on success, LP_NOT_LINKED until
 * the export lands.
 */
LpStatus lp_ao_cycle_previous(void);

/*
 * lp_ao_reassert_always — re-assert the Always
 * animations in full (ViewerSession.reassertAlwaysAnimations,
 * :2236; AoEngine.reassertAlways(onlyIfMissing = false)):
 * every Always animation is re-sent, whether or not the
 * sim is signaling it. The shell calls this on teleport
 * / region change (llagent.cpp:5719); the per-signal and
 * 2 s tick re-asserts (onlyIfMissing = true) are
 * engine-internal and need no symbol. Returns LP_OK on
 * success, LP_NOT_LINKED until the export lands.
 */
LpStatus lp_ao_reassert_always(void);

/*
 * lp_ao_effective_playlist — the playlist the player runs
 * for the self avatar, from the signaled list the session
 * just processed (AoEngine.effectivePlaylist): every
 * signaled animation passes through, except a built-in
 * whose state currently has a replacement playing (the
 * replacement plays instead), and except a replacement
 * the sim has already echoed (it is included once, with
 * the sim's sequence id). Replacements the sim has not
 * echoed yet are appended with synthetic sequence ids.
 * Transient built-ins always pass through — Firestorm
 * returns null for them, so the built-in starts locally
 * alongside the replacements. `signaled` is the session's
 * AvatarAnimation list for self (may be empty, never
 * NULL with a non-zero count); `out` holds at most
 * out_capacity entries in playlist order; *out_count is
 * the number written. Returns LP_OK on success,
 * LP_NOT_LINKED until the export lands (the stub writes
 * 0 entries), LP_INVALID_ARGUMENT for a NULL signaled
 * (with a non-zero count) / out / out_count, a negative
 * count or capacity, or an out_capacity smaller than the
 * playlist (*out_count is then the TOTAL size, so the
 * caller knows how much room it needs — the first
 * `capacity` entries are still written).
 */
LpStatus lp_ao_effective_playlist(const LpAoSignaled* signaled,
                                  int32_t count,
                                  LpAoPlaylistEntry* out,
                                  int32_t out_capacity,
                                  int32_t* out_count);

/*
 * lp_ao_set_text — the active set in its persisted form
 * (AoSet.toLlsdXml / AoSetSerial.toXml, version 1) for
 * the shell to save to its per-account file whenever the
 * set changes. The text is OPAQUE to the shell: it is
 * passed through to the file and back, never hand-edited.
 * Fills `out` (NUL-terminated) with the LLSD-XML form.
 * Returns LP_OK on success, LP_NOT_LINKED until the
 * export lands (the stub echoes the EMPTY form — the
 * LLSD-XML of AoSet(name = "") — header only, never a
 * live value), LP_INVALID_ARGUMENT for a NULL out or a
 * zero out_len, and LP_INVALID_ARGUMENT when out_len is
 * too small (nothing is written then). The empty form
 * (pinned from Llsd.toXml + Uuid.ZERO's canonical form)
 * is:
 *   <?xml version="1.0" encoding="UTF-8"?><llsd><map>
 *   <key>version</key><integer>1</integer><key>name</key>
 *   <string></string><key>inventory_id</key><uuid>
 *   00000000-0000-0000-0000-000000000000</uuid>
 *   <key>sit_override</key><boolean>0</boolean>
 *   <key>smart</key><boolean>0</boolean>
 *   <key>mouselook_stand_disable</key><boolean>0</boolean>
 *   <key>states</key><map></map></map></llsd>
 */
LpStatus lp_ao_set_text(char* out, size_t out_len);

/*
 * lp_ao_load_set_text — load the set the shell read from
 * its per-account file (AoSet.fromLlsdXml / AoSetSerial.
 * fromXml): replaces the active set whole, through the
 * tolerant parse (unknown keys ignored, missing keys
 * default, an unparseable root yields an empty-named set
 * — the core never errors on a corrupt file). The shell
 * calls this after login, before lp_ao_select_set.
 * Returns LP_OK on success, LP_NOT_LINKED until the
 * export lands, LP_INVALID_ARGUMENT for a NULL text.
 */
LpStatus lp_ao_load_set_text(const char* text);

/* ---- Photo studio / poser (U-53, design §14) ---------------------- */
/*
 * Contract for the base's U-53 photo studio: the poser (Firestorm's
 * Poser) + the photo-tools settings model, CORE LANDED in
 * linkpoint-base remote main 64bf57bc (Nov 30, 2026; suite 955 ->
 * 986, +31: 20 PoserTest + 6 PhotoToolsTest + 5 PoserSessionTest;
 * live legs A+C green against the local OpenSim).
 * Verified present on current remote base main f251ca87 (blob
 * SHAs match the local base-seed files exactly — pinned
 * field-for-field, NOT from the stale local clone alone):
 *   src/commonMain/kotlin/app/linkpoint/core/scene/Poser.kt
 *     (blob e5fb34e0, 29,130 bytes) — Poser / PoserSession /
 *     JointOverride / MotionState, INTERPOLATION_TIME 0.25,
 *     CLOSE_ENOUGH 1e-6, MAX_UNDO 64, POSE_FORMAT
 *     "linkpoint-pose", POSE_VERSION 1, savePose / loadPose
 *     LLSD record form, posedPose interpolation
 *   src/commonMain/kotlin/app/linkpoint/core/scene/PhotoTools.kt
 *     (blob e441724b, 7,599 bytes) — DepthOfFieldSettings /
 *     LensFlareSettings / VignetteSettings /
 *     BlackAndWhiteSettings / MotionBlurSettings /
 *     ShadowDistanceSettings / PhotoSettings (+ DEFAULT)
 *   src/commonMain/kotlin/app/linkpoint/core/ViewerSession.kt
 *     (blob 1188ea69) :442 poser field, :445-446 photoSettings
 *     StateFlow, :658 poserPresets store, :726 poser.clear()
 *     on disconnect, :2913-3069 the poser + photo-tools
 *     session verbs (posedPose / startPosing / stopPosing /
 *     isPosing / setPoserJointRotation|Position|Scale /
 *     clearPoserJoint|Joints / mirror|clone|swapPoserJointTo /
 *     undo|redoPoserChange / poserToRest /
 *     capturePoseMotionStates / poseMotionStates / savePose /
 *     loadPose / startPoseAnimations / setLegacyPoseAnimation /
 *     legacyPoseAnimation / save|load|deletePoserPreset /
 *     poserPresets / set|updatePhotoSettings)
 *   src/commonMain/kotlin/app/linkpoint/core/scene/Math.kt
 *     (blob 6648392c) :31 Quat.conjugated(), :39 inversed()
 *   src/commonMain/kotlin/app/linkpoint/core/scene/
 *     AnimationPlayer.kt (blob e681c7c2) :322 playingStartedAt()
 *   src/commonMain/kotlin/app/linkpoint/core/scene/
 *     AvatarSkeleton.kt (blob ca94e799) — BONE_TABLE, 134
 *     Bone() entries incl. the 30 finger bones
 *     (mHand<Index|Middle|Ring|Pinky|Thumb><1|2|3><Left|Right>),
 *     isKnown() = BONE_NAMES + COLLISION_VOLUME_NAMES
 *   src/commonTest/.../scene/PoserTest.kt (blob aa0d6653) +
 *     PhotoToolsTest.kt (blob 5d8b0e96) — the vectors this
 *     harness ports where they apply (see
 *     tools/photo_studio_harness.cpp).
 * Design §14 U-53. Survey: Apple loop session 293 (full
 * Firestorm poser read — six files, 2,094 lines @ 4c731f55).
 *
 * COUNTED NAMES (this section): +26, PROPOSED-ONLY — the
 * freeze moves 244 -> 270 standalone / 254 -> 280 standing
 * order. The 26 names are the session verbs + getters,
 * mirroring the base verbs field-for-field:
 *   lp_poser_start_posing, lp_poser_stop_posing,
 *   lp_poser_is_posing, lp_poser_set_bone_override,
 *   lp_poser_clear_bone_override,
 *   lp_poser_clear_all_bone_overrides, lp_poser_mirror,
 *   lp_poser_clone, lp_poser_swap, lp_poser_undo,
 *   lp_poser_redo, lp_poser_t_pose,
 *   lp_poser_capture_motion_states,
 *   lp_poser_motion_states_json, lp_poser_save_pose_text,
 *   lp_poser_load_pose_text, lp_poser_start_pose_animations,
 *   lp_poser_set_legacy_animation, lp_poser_legacy_animation,
 *   lp_poser_save_preset, lp_poser_load_preset,
 *   lp_poser_delete_preset, lp_poser_presets, lp_poser_pose,
 *   lp_photo_tools_get, lp_photo_tools_set.
 * They are PROPOSED-ONLY until the U-53 C-ABI claim freezes
 * them. Pure helpers in this section
 * (lp_poser_bone_is_identity, lp_poser_interpolation_factor,
 * lp_poser_is_snapped, lp_poser_mirror_rotation,
 * lp_poser_rotation_delta_for, lp_poser_target_rotation,
 * lp_photo_tools_defaults, lp_photo_tools_validate) are NOT
 * counted — they are shell-side math / table lookups
 * computed for real by the stub, as in the earlier sections.
 *
 * THE MODEL (do not "simplify" it):
 *   - The poser is an OVERRIDE MAP over the AnimationPlayer
 *     pose-map level (survey F293.1): each joint keeps a base
 *     (the live joint's blended rotation/position, falling
 *     back to the skeleton rest pose) and a delta the user
 *     edits. Target rotation = delta * base, target position
 *     = delta + base, target scale = delta + baseScale
 *     (Firestorm's FSJointPose shape). It is NOT an
 *     additive-motion blender extension — the base has no
 *     additive concept — and NOT a motion fed to the player.
 *     The override map is applied by Poser.posedPose, which
 *     the session's bounds verbs (U-31 avatarSpatialExtents
 *     / riggedAttachmentBounds) read, so a posed avatar
 *     culls by its posed bounds and rigged-attachment
 *     skinning flows through SkinningBounds with no further
 *     plumbing. posedPose returns the SAME base map —
 *     byte-identical — while the subject is not being posed.
 *   - Interpolation is exponential (Firestorm's
 *     FSPosingMotion: mInterpolationTime = 0.25 s,
 *     closeEnough = 1e-6): each posedPose call moves the
 *     current pose toward its target by 1 - exp(-dt/0.25)
 *     and snaps when the residual is below 1e-6. A first
 *     call (or a clock jump) applies the target outright.
 *     A 300 ms wait is only ~70% converged — live probes
 *     must settle ~4 s. There is NO tick symbol: posedPose
 *     is computed on sample.
 *   - An identity delta clears the joint's rotation entry
 *     (the override itself stays only when it still carries
 *     a position/scale delta or a zero-base flag). Unknown
 *     joint names are REFUSED (false), never stored — a typo
 *     must not create a phantom joint that never renders.
 *     isKnown = the 134-entry BONE_TABLE + collision
 *     volumes; the table lives in the core, so there is NO
 *     bone-table symbol here — the shell's bone picker
 *     lists names from docs/U53-PHOTO-STUDIO-PARAMETERS.md.
 *   - Mirror reflects the source's target rotation (x and z
 *     quaternion components negated, exactly
 *     FSJointState::reflectRotation) and stores the delta
 *     that reproduces it against the target's base. Clone
 *     copies the target rotation; swap exchanges two
 *     joints' target rotations. The target keeps its own
 *     position/scale deltas.
 *   - zero-base is ROTATION-ONLY (Firestorm's
 *     FSJointPose::setPublicRotation): the delta is an
 *     absolute rotation, not one on top of the base
 *     (BVH mode — the joint is free in a BVH export).
 *     Position/scale are unaffected.
 *   - Undo is a WHOLE-MAP snapshot, not Firestorm's
 *     per-joint deque: simpler, and the shell's undo button
 *     does not need per-joint granularity. Bounded to 64
 *     entries (oldest drop). T-pose CLEARS the undo queue
 *     (Firestorm: a T-pose is a fresh start, not an edit).
 *     T-pose poses every bone at its rest rotation
 *     (rotations only, collision volumes untouched); the
 *     delta per bone is rest * inverse(base), so the posed
 *     result equals the rest pose whatever animation is
 *     playing underneath. Bones already at rest get no
 *     entry.
 *   - Scale overrides are SAVED but NOT rendered
 *     (stated, not hidden): JointPose carries rotation
 *     plus an optional position — no scale channel. A
 *     scale override is stored and saved (dropping it
 *     would corrupt a round-trip) but does not change the
 *     rendered pose until a scale channel lands in the
 *     pose map. There is NO scale-render symbol.
 *   - Pose save is an LLSD record (survey F293.2), always
 *     a DELTA save — the overrides ARE deltas, so the
 *     record holds only the user's novel work. Form
 *     (Poser.savePose, versioned):
 *       { "format": "linkpoint-pose", "version": 1,
 *         "delta_save": true,
 *         "joints": [ { "name": ...,
 *           "rotation": [x, y, z, w],
 *           "position": [x, y, z], "scale": [x, y, z],
 *           "zero_base": false } ... ],
 *         "motion_states": [ { "motion": "<uuid>",
 *           "last_update_time": ...,
 *           "capture_order": 0, "in_layer_order": 0,
 *           "joint_numbers": [] } ... ] }
 *     Joints with no override are absent; rotation /
 *     position / scale are optional when absent (a joint
 *     entry may carry only one channel); `motion_states`
 *     is whatever the last capture recorded (empty when
 *     never captured). Only the LLSD-XML TEXT crosses
 *     the ABI — there is NO pose-file I/O symbol; the
 *     shell persists the string per account under
 *     ~/.config/linkpoint/poses/.
 *     Load: a record without a `version` is read as a
 *     LEGACY ABSOLUTE pose (Firestorm's pre-format-
 *     version-4 rule: absolutes); version 1 is read as
 *     deltas; any other version, a wrong format, or a
 *     malformed joint/motion entry fails the WHOLE load
 *     and applies nothing; unknown joint names are
 *     SKIPPED, not failed. The load is one undoable
 *     change.
 *   - Motion-state capture (Firestorm's
 *     FSPoseState::captureMotionStates): one MotionState
 *     per playing animation, lastUpdateTime = how long it
 *     had played (from AnimationPlayer.playingStartedAt),
 *     captureOrder 0, inLayerOrder = play order; an empty
 *     jointNumbersAnimated means all joints. The capture
 *     replaces any earlier one; it is what savePose writes.
 *     startPoseAnimations starts the loaded pose's
 *     captured animations on SELF ONLY, as one batched
 *     AgentAnimation message; no-op when no motion states
 *     are captured, or when not connected.
 *   - Presets are NAMED SAVED POSES in-session (no
 *     invented joint angles): save/load/delete by name,
 *     blank names refused. The core holds no files — the
 *     shell persists presets per account (same store as
 *     the pose files).
 *   - The legacy pose-as-animation path (Firestorm's
 *     FSPose::setPose): setLegacyPoseAnimation stops the
 *     old pose animation, then starts the new one, as ONE
 *     batched AgentAnimation message; null clears the pose
 *     (stops it, FSPose::stopPose). No-op when the
 *     requested pose is already the current one. Wire:
 *     NONE for the poser itself — it sends only ordinary
 *     AgentAnimation START/STOP.
 *   - Photo tools are a TYPED SETTINGS MODEL the shell's
 *     Filament post-processing consumes (no rendering in
 *     core). Every field is nullable: null means "not
 *     overridden — the shell leaves its own default
 *     alone". Nothing here invents a Filament default
 *     value; the defaults live in the shell's Filament
 *     options. DoF = DepthOfFieldOptions + Camera focus
 *     distance; lens flare = BloomOptions.lensFlare;
 *     vignette = VignetteOptions; B&W = color-grading
 *     saturation 0.0 in linear space; shadow distance =
 *     LightManager ShadowOptions.shadowFar + the three
 *     cascadeSplitPositions as fractions of shadowFar,
 *     INDEPENDENT of the camera far plane / draw distance
 *     (survey F293.4). Motion blur has NO Filament
 *     1.81.0 built-in (survey F293.3): the setting is
 *     carried so a shell can implement it with a custom
 *     post-process material (velocity buffer); a shell
 *     with no such material ignores it. Default off.
 *     There is NO motion-blur implementation symbol and
 *     NO Filament/renderer symbol in this section.
 *
 * DELIBERATELY NOT DECLARED: no bone-table symbol (the
 * 134-entry table lives in the core); no BVH export symbol
 * (survey O293.5 — follow-up; the per-joint zeroBase flag
 * is carried so the BVH zero-base intent round-trips); no
 * orbit-camera symbol (survey O293.3 — overlaps U-61/U-66);
 * no snapshot/readback symbol (the seam for taking the
 * photo itself is shell-side, no core contract yet); no
 * scale-render symbol (scale is saved, not rendered); no
 * additive-motion/blender symbol (F293.1); no `.anim`
 * encoder symbol (Firestorm saves LLSD, not `.anim`); no
 * pose-file I/O symbol (only the LLSD-XML text crosses
 * the ABI); no interpolation-tick symbol (posedPose is
 * computed on sample); no per-joint undo symbol (whole-map
 * snapshots only); no motion-blur implementation symbol;
 * no Filament/renderer symbol.
 *
 * TRAPS PINNED (do not re-derive them): scale is saved,
 * never rendered; 300 ms is ~70% converged, settle ~4 s
 * for live probes; undo is whole-map, bounded 64, T-pose
 * clears it; identity delta clears the entry; unknown
 * joint names are refused, never stored; mirror negates
 * the x/z quaternion components; zero-base is
 * rotation-only; absent `version` loads as absolutes,
 * version 1 as deltas, anything else fails the whole
 * load; unknown joints on load are skipped, not failed;
 * a present-but-malformed channel fails the whole load;
 * presets are in-session only in the core; the legacy
 * pose path is stop-old-then-start-new in ONE batched
 * AgentAnimation; startPoseAnimations is self-only and
 * no-ops when disconnected or empty; motion blur has no
 * Filament built-in (custom material, default off);
 * shadowFar is decoupled from draw distance; cascade
 * splits are ascending fractions in (0, 1); B&W is
 * saturation 0.0 in LINEAR space; posedPose returns the
 * same base map while not posing.
 */

/* The pose save format marker (Poser.POSE_FORMAT). */
#define LP_POSE_FORMAT "linkpoint-pose"
/* The save format version written by savePose (Poser.POSE_VERSION). */
#define LP_POSE_VERSION 1
/* Firestorm's interpolation time constant, seconds
 * (Poser.INTERPOLATION_TIME; fsposingmotion.h:235). */
#define LP_POSER_INTERPOLATION_TIME 0.25
/* Firestorm's closeEnough snap residual (Poser.CLOSE_ENOUGH;
 * fsposingmotion.h:206). */
#define LP_POSER_CLOSE_ENOUGH 1e-6
/* Undone changes kept per session (Poser.MAX_UNDO). */
#define LP_POSER_MAX_UNDO 64
/* Longest bone / collision-volume name the ABI carries
 * (the longest BONE_TABLE name is 19 chars; 64 leaves room). */
#define LP_POSER_BONE_NAME_MAX 64

/* One joint's poser delta — mirrors JointOverride
 * (Firestorm's FSJointPose current state). `rotation_delta`
 * is multiplied on the left of the base rotation (identity
 * = no change); `position_delta` is added to the base
 * position when has_position is 1 (0 = no change);
 * `scale_delta` is added to the base scale when has_scale
 * is 1 (0 = no change) — SAVED but NOT rendered (JointPose
 * has no scale channel); `zero_base` makes the delta an
 * absolute rotation, not one on top of the base (BVH mode,
 * rotation-only). */
typedef struct LpPoserBone {
    char name[LP_POSER_BONE_NAME_MAX];
    float rotation_delta[4];  /* quaternion [x, y, z, w] */
    int32_t has_position;     /* 0/1 */
    float position_delta[3];
    int32_t has_scale;        /* 0/1 — saved, not rendered */
    float scale_delta[3];
    int32_t zero_base;        /* 0/1, rotation-only */
} LpPoserBone;

/* One joint's posed pose — mirrors JointPose (rotation plus
 * an optional position; NO scale channel, by design). */
typedef struct LpJointPose {
    float rotation[4];        /* quaternion [x, y, z, w] */
    int32_t has_position;     /* 0/1 */
    float position[3];
} LpJointPose;

/* The whole photo setup — mirrors PhotoSettings. Every
 * nullable core field is a has_* flag + a value: 0 means
 * "not overridden — the shell leaves its own default
 * alone". Nothing here invents a Filament default value. */
typedef struct LpPhotoTools {
    /* Depth of field (DepthOfFieldSettings). */
    int32_t dof_enabled;              /* 0/1 */
    int32_t has_focus_distance;       /* 0/1 */
    float focus_distance;             /* metres, >= 0 */
    int32_t has_coc_scale;            /* 0/1 */
    float coc_scale;                  /* >= 0 */
    int32_t has_max_aperture_diameter; /* 0/1 */
    float max_aperture_diameter;      /* > 0 */
    int32_t has_ring_count;           /* 0/1 */
    int32_t ring_count;               /* > 0 */
    int32_t has_max_coc;              /* 0/1 */
    float max_coc;                    /* >= 0 */
    /* Lens flare (LensFlareSettings — BloomOptions.lensFlare). */
    int32_t flare_enabled;            /* 0/1 */
    int32_t has_starburst;            /* 0/1 */
    int32_t starburst;                /* 0/1 */
    int32_t has_ghost_count;          /* 0/1 */
    int32_t ghost_count;              /* >= 0 */
    int32_t has_ghost_spacing;        /* 0/1 */
    float ghost_spacing;              /* >= 0 */
    int32_t has_halo_thickness;       /* 0/1 */
    float halo_thickness;             /* >= 0 */
    int32_t has_halo_radius;          /* 0/1 */
    float halo_radius;                /* >= 0 */
    int32_t has_halo_threshold;       /* 0/1 */
    float halo_threshold;             /* [0, 1] */
    int32_t has_chromatic_aberration; /* 0/1 */
    float chromatic_aberration;       /* >= 0 */
    /* Vignette (VignetteSettings). */
    int32_t vignette_enabled;         /* 0/1 */
    int32_t has_mid_point;            /* 0/1 */
    float mid_point;                  /* [0, 1] */
    int32_t has_roundness;            /* 0/1 */
    float roundness;                  /* [-1, 1] */
    int32_t has_feather;              /* 0/1 */
    float feather;                    /* [0, 1] */
    int32_t has_vignette_color;       /* 0/1 */
    float vignette_color[3];          /* linear RGB */
    /* Black & white (BlackAndWhiteSettings — saturation 0.0). */
    int32_t bw_enabled;               /* 0/1 */
    /* Motion blur (MotionBlurSettings) — NO Filament built-in;
     * the shell implements it with a custom post-process
     * material, or ignores it. Default off. */
    int32_t motion_blur_enabled;      /* 0/1 */
    int32_t has_motion_blur_strength; /* 0/1 */
    float motion_blur_strength;       /* [0, 1] */
    /* Shadow distance (ShadowDistanceSettings) — decoupled
     * from draw distance. */
    int32_t has_shadow_far;           /* 0/1 */
    float shadow_far;                 /* metres, > 0 */
    int32_t has_cascade_splits;       /* 0/1 */
    float cascade_splits[3];          /* ascending fractions in (0, 1) */
} LpPhotoTools;

/*
 * lp_poser_bone_is_identity — 1 when this override changes
 * nothing (identity rotation delta, no position/scale delta
 * — the JointOverride.isIdentity rule; zero_base is NOT
 * part of it). Pure helper, computed for real by the stub;
 * NOT counted. Returns 0 for a NULL bone.
 */
int lp_poser_bone_is_identity(const LpPoserBone* bone);

/*
 * lp_poser_interpolation_factor — the exponential approach
 * factor for a frame interval: 1 - exp(-dt / 0.25). dt <= 0
 * yields 0 (no time passed, no movement); a first call
 * (infinite dt) yields 1 (the target applies outright).
 * Pure helper, computed for real by the stub; NOT counted.
 */
float lp_poser_interpolation_factor(double dt_seconds);

/*
 * lp_poser_is_snapped — 1 when the residual after this
 * interval is below CLOSE_ENOUGH (1 - factor < 1e-6), i.e.
 * the posed joint snaps to its target instead of stepping
 * toward it. Pure helper, computed for real by the stub;
 * NOT counted.
 */
int lp_poser_is_snapped(double dt_seconds);

/*
 * lp_poser_mirror_rotation — reflect a rotation the way
 * Firestorm's FSJointState::reflectRotation does: negate
 * the x and z quaternion components, keep y and w. Pure
 * helper, computed for real by the stub; NOT counted.
 * No-op (out untouched) for NULL in/out.
 */
void lp_poser_mirror_rotation(const float quat_xyzw[4],
                              float out_xyzw[4]);

/*
 * lp_poser_rotation_delta_for — the delta that turns
 * `base` into `target`: target * inverse(base)
 * (Poser.rotationDeltaFor). Pure helper, computed for real
 * by the stub; NOT counted. No-op (out untouched) for NULL
 * in/out.
 */
void lp_poser_rotation_delta_for(const float target_xyzw[4],
                                 const float base_xyzw[4],
                                 float out_xyzw[4]);

/*
 * lp_poser_target_rotation — the target rotation for a
 * delta on top of a base: zero_base ? delta : delta * base
 * (Poser.targetJoint). Pure helper, computed for real by
 * the stub; NOT counted. No-op (out untouched) for NULL
 * in/out.
 */
void lp_poser_target_rotation(const float delta_xyzw[4],
                              const float base_xyzw[4],
                              int32_t zero_base,
                              float out_xyzw[4]);

/*
 * lp_photo_tools_defaults — fill `out` with PhotoSettings.
 * DEFAULT: everything off / unset (the shell renders exactly
 * as it would with no photo setup). Pure helper, computed
 * for real by the stub; NOT counted. Returns LP_OK on
 * success, LP_INVALID_ARGUMENT for a NULL out.
 */
LpStatus lp_photo_tools_defaults(LpPhotoTools* out);

/*
 * lp_photo_tools_validate — check a settings struct against
 * the core's init-block rules (PhotoTools.kt): focusDistance
 * >= 0, cocScale >= 0, maxApertureDiameter > 0, ringCount >
 * 0, maxCoc >= 0, ghostCount >= 0, ghostSpacing >= 0,
 * haloThickness >= 0, haloRadius >= 0, haloThreshold in
 * [0, 1], chromaticAberration >= 0, midPoint in [0, 1],
 * roundness in [-1, 1], feather in [0, 1],
 * motionBlur strength in [0, 1], shadowFar > 0, cascade
 * splits exactly 3, ascending, each in (0, 1). Only the
 * PRESENT (has_* = 1) fields are checked; absent fields
 * are never validated. Pure helper, computed for real by
 * the stub; NOT counted. Returns LP_OK when valid,
 * LP_INVALID_ARGUMENT for a NULL struct or any rule
 * broken (the FIRST broken rule decides nothing — any
 * failure is LP_INVALID_ARGUMENT).
 */
LpStatus lp_photo_tools_validate(const LpPhotoTools* settings);

/*
 * lp_poser_start_posing — begin posing `subject_id`
 * (ViewerSession.startPosing): creates its live posing
 * session. `subject_id` is the subject UUID text; NULL
 * means self. No wire traffic. Returns LP_OK on success,
 * LP_NOT_LINKED until the export lands, LP_INVALID_ARGUMENT
 * for an empty (non-NULL) id.
 */
LpStatus lp_poser_start_posing(const char* subject_id);

/*
 * lp_poser_stop_posing — stop posing `subject_id`
 * (ViewerSession.stopPosing): drops its overrides and
 * interpolation state. NULL means self. No wire traffic.
 * Returns LP_OK on success, LP_NOT_LINKED until the export
 * lands, LP_INVALID_ARGUMENT for an empty (non-NULL) id.
 * Idempotent: stopping a subject that is not posing is a
 * no-op success.
 */
LpStatus lp_poser_stop_posing(const char* subject_id);

/*
 * lp_poser_is_posing — 1 while `subject_id` has a live
 * posing session (ViewerSession.isPosing), 0 when it does
 * not, -1 when the id is empty / the base is not linked.
 * NULL means self.
 */
int lp_poser_is_posing(const char* subject_id);

/*
 * lp_poser_set_bone_override — set one joint's override on
 * `subject_id` (ViewerSession.setPoserJointRotation /
 * setPoserJointPosition / setPoserJointScale, in one call):
 * the rotation delta, the position delta when has_position
 * is 1, the scale delta when has_scale is 1 (saved, not
 * rendered), the zero-base flag. NULL means self. Returns
 * LP_OK on success, LP_NOT_LINKED until the export lands,
 * LP_INVALID_ARGUMENT for a NULL bone, an empty joint name,
 * or an unknown joint name (the core refuses unknown names
 * rather than storing them). One undoable change.
 */
LpStatus lp_poser_set_bone_override(const char* subject_id,
                                    const LpPoserBone* bone);

/*
 * lp_poser_clear_bone_override — drop one joint's override
 * entirely on `subject_id` (ViewerSession.clearPoserJoint).
 * NULL means self. Returns LP_OK on success, LP_NOT_LINKED
 * until the export lands, LP_INVALID_ARGUMENT for an empty
 * joint name or a joint with no override. One undoable
 * change.
 */
LpStatus lp_poser_clear_bone_override(const char* subject_id,
                                      const char* joint_name);

/*
 * lp_poser_clear_all_bone_overrides — drop every override
 * on `subject_id` (ViewerSession.clearPoserJoints; keeps the
 * session itself). NULL means self. Returns LP_OK on
 * success, LP_NOT_LINKED until the export lands,
 * LP_INVALID_ARGUMENT for an empty (non-NULL) id. One
 * undoable change; a no-op (no overrides) is still a
 * success.
 */
LpStatus lp_poser_clear_all_bone_overrides(const char* subject_id);

/*
 * lp_poser_mirror — mirror `from_joint`'s current posed
 * rotation onto `to_joint` (ViewerSession.
 * mirrorPoserJointTo; Firestorm's mirrorRotationFrom): the
 * source's target rotation is reflected (x and z quaternion
 * components negated) and stored on the target as the delta
 * that reproduces it against the target's base. The target
 * keeps its own position/scale deltas. NULL subject means
 * self. Returns LP_OK on success, LP_NOT_LINKED until the
 * export lands, LP_INVALID_ARGUMENT for an empty joint name
 * or an unknown joint name. One undoable change.
 */
LpStatus lp_poser_mirror(const char* subject_id,
                         const char* from_joint,
                         const char* to_joint);

/*
 * lp_poser_clone — copy `from_joint`'s current posed
 * rotation onto `to_joint` (ViewerSession.clonePoserJointTo;
 * Firestorm's cloneRotationFrom). Same return contract as
 * lp_poser_mirror. One undoable change.
 */
LpStatus lp_poser_clone(const char* subject_id,
                        const char* from_joint,
                        const char* to_joint);

/*
 * lp_poser_swap — exchange two joints' current posed
 * rotations (ViewerSession.swapPoserJoints; Firestorm's
 * swapRotationWith). Same return contract as
 * lp_poser_mirror. One undoable change.
 */
LpStatus lp_poser_swap(const char* subject_id,
                       const char* a_joint,
                       const char* b_joint);

/*
 * lp_poser_undo — undo the last poser change on
 * `subject_id` (ViewerSession.undoPoserChange); false when
 * there is nothing to undo. NULL means self. Returns LP_OK
 * on success, LP_NOT_LINKED until the export lands,
 * LP_INVALID_ARGUMENT for an empty (non-NULL) id. Note: a
 * failed undo (nothing to undo) is LP_OK with no change in
 * the CORE (it returns a boolean) — the C ABI reports it
 * the same way lp_poser_is_posing reports state: this call
 * returns LP_OK and the caller distinguishes "undid" from
 * "nothing to undo" only through a following
 * lp_poser_pose read; the claim may split this into a
 * boolean form. Until then the honest stub behaviour is
 * LP_NOT_LINKED with no session.
 */
LpStatus lp_poser_undo(const char* subject_id);

/*
 * lp_poser_redo — redo the last undone poser change on
 * `subject_id` (ViewerSession.redoPoserChange). Same return
 * contract and the same boolean-form note as lp_poser_undo.
 */
LpStatus lp_poser_redo(const char* subject_id);

/*
 * lp_poser_t_pose — pose every bone at its rest rotation
 * (ViewerSession.poserToRest; Firestorm's T-pose,
 * setAllRotationsToZeroAndClearUndo): rotations only,
 * collision volumes untouched; the delta per bone is rest *
 * inverse(base), so the posed result equals the rest pose
 * whatever animation is playing underneath. THE UNDO QUEUE
 * IS CLEARED — a T-pose is a fresh start, not an edit.
 * NULL subject means self. Returns LP_OK on success,
 * LP_NOT_LINKED until the export lands, LP_INVALID_ARGUMENT
 * for an empty (non-NULL) id.
 */
LpStatus lp_poser_t_pose(const char* subject_id);

/*
 * lp_poser_capture_motion_states — capture the animations
 * currently posing `subject_id` for the next save
 * (ViewerSession.capturePoseMotionStates; Firestorm's
 * FSPoseState::captureMotionStates): one MotionState per
 * playing animation, lastUpdateTime = how long it had
 * played. The capture replaces any earlier one. NULL
 * subject means self. Returns LP_OK on success,
 * LP_NOT_LINKED until the export lands, LP_INVALID_ARGUMENT
 * for an empty (non-NULL) id.
 */
LpStatus lp_poser_capture_motion_states(const char* subject_id);

/*
 * lp_poser_motion_states_json — the animations captured
 * posing `subject_id` (ViewerSession.poseMotionStates), as
 * a JSON array of { "motion": "<uuid>",
 * "last_update_time": <seconds>, "capture_order": 0,
 * "in_layer_order": <n>, "joint_numbers": [] }. Fills
 * `out`; the stub echoes the defined empty form "[]".
 * NULL subject means self. Returns LP_OK on success,
 * LP_NOT_LINKED until the export lands, LP_INVALID_ARGUMENT
 * for a NULL out / zero out_len / a buffer too small for
 * the form.
 */
LpStatus lp_poser_motion_states_json(const char* subject_id,
                                     char* out, size_t out_len);

/*
 * lp_poser_save_pose_text — save `subject_id`'s pose as an
 * LLSD-XML string (ViewerSession.savePose; Firestorm's
 * savePosingState): the `linkpoint-pose` v1 record (see the
 * section KDoc — format / version / delta_save / joints /
 * motion_states). Fills `out`; the stub echoes the exact
 * EMPTY form (no joints, no motion states) and returns
 * LP_NOT_LINKED, exactly like lp_ao_set_text. NULL subject
 * means self. Returns LP_OK on success, LP_NOT_LINKED until
 * the export lands, LP_INVALID_ARGUMENT for a NULL out /
 * zero out_len / a buffer too small for the form.
 *
 * The EMPTY form, byte-for-byte (Llsd.toXml over
 * Poser.savePose with no overrides and no motion states):
 *   <?xml version="1.0" encoding="UTF-8"?><llsd><map>
 *   <key>format</key><string>linkpoint-pose</string>
 *   <key>version</key><integer>1</integer>
 *   <key>delta_save</key><boolean>1</boolean>
 *   <key>joints</key><array></array>
 *   <key>motion_states</key><array></array>
 *   </map></llsd>
 */
LpStatus lp_poser_save_pose_text(const char* subject_id,
                                 char* out, size_t out_len);

/*
 * lp_poser_load_pose_text — load a pose from an LLSD-XML
 * string onto `subject_id` (ViewerSession.loadPose;
 * Firestorm's loadPosingState). False (LP_INVALID_ARGUMENT)
 * when the string is not a pose record — wrong format,
 * unknown version, malformed joint/motion entries — and
 * then NOTHING is applied. A record without a `version`
 * loads as a LEGACY ABSOLUTE pose; version 1 loads as
 * deltas. Unknown joint names are skipped, not failed.
 * The load is one undoable change. NULL subject means
 * self. Returns LP_OK on success, LP_NOT_LINKED until the
 * export lands, LP_INVALID_ARGUMENT for a NULL text or a
 * record that is not a pose.
 */
LpStatus lp_poser_load_pose_text(const char* subject_id,
                                 const char* text);

/*
 * lp_poser_start_pose_animations — start the loaded pose's
 * captured animations on SELF, as one batched AgentAnimation
 * message (ViewerSession.startPoseAnimations; Firestorm's
 * applyMotionStatesToPosingMotion). No-op when no motion
 * states are captured, or when not connected — and a
 * no-op is still LP_OK. Only self can ask the sim to start
 * animations: a non-self subject_id is LP_INVALID_ARGUMENT.
 * NULL means self. Returns LP_OK on success, LP_NOT_LINKED
 * until the export lands.
 */
LpStatus lp_poser_start_pose_animations(const char* subject_id);

/*
 * lp_poser_set_legacy_animation — set the legacy pose
 * animation on self (ViewerSession.setLegacyPoseAnimation;
 * Firestorm's FSPose::setPose): a pose that IS an animation
 * asset. The previous pose animation is stopped, then the
 * new one starts, as ONE batched AgentAnimation message;
 * `id` NULL clears the pose (stops it, FSPose::stopPose).
 * No-op when the requested pose is already the current one.
 * `id` is the animation UUID text (empty = clear, same as
 * NULL). Returns LP_OK on success, LP_NOT_LINKED until the
 * export lands.
 */
LpStatus lp_poser_set_legacy_animation(const char* id);

/*
 * lp_poser_legacy_animation — the legacy pose animation
 * currently started on self, if any (ViewerSession.
 * legacyPoseAnimation), as UUID text in `out`; the empty
 * string when none is started. Fills `out`; the stub echoes
 * the empty form. Returns LP_OK on success, LP_NOT_LINKED
 * until the export lands, LP_INVALID_ARGUMENT for a NULL out
 * / zero out_len / a buffer too small.
 */
LpStatus lp_poser_legacy_animation(char* out, size_t out_len);

/*
 * lp_poser_save_preset — save `subject_id`'s current pose
 * under `name` in this session's preset store
 * (ViewerSession.savePoserPreset). Presets are named saved
 * poses in-session (no invented joint angles); the core
 * holds no files — the shell persists them per account.
 * NULL subject means self. Returns LP_OK on success,
 * LP_NOT_LINKED until the export lands, LP_INVALID_ARGUMENT
 * for a NULL / blank name.
 */
LpStatus lp_poser_save_preset(const char* name,
                              const char* subject_id);

/*
 * lp_poser_load_preset — load the named preset onto
 * `subject_id` (ViewerSession.loadPoserPreset); false when
 * no preset of that name exists or the record is not a
 * pose. NULL subject means self. Returns LP_OK on success,
 * LP_NOT_LINKED until the export lands, LP_INVALID_ARGUMENT
 * for a NULL / blank name or a missing / malformed preset.
 */
LpStatus lp_poser_load_preset(const char* name,
                              const char* subject_id);

/*
 * lp_poser_delete_preset — delete the named preset
 * (ViewerSession.deletePoserPreset); false when there was
 * none. Returns LP_OK on success, LP_NOT_LINKED until the
 * export lands, LP_INVALID_ARGUMENT for a NULL / blank name
 * or a preset that does not exist.
 */
LpStatus lp_poser_delete_preset(const char* name);

/*
 * lp_poser_presets — the preset names saved in this session
 * (ViewerSession.poserPresets), as a JSON array of strings
 * in `out`. Fills `out`; the stub echoes the defined empty
 * form "[]". Returns LP_OK on success, LP_NOT_LINKED until
 * the export lands, LP_INVALID_ARGUMENT for a NULL out /
 * zero out_len / a buffer too small for the form.
 */
LpStatus lp_poser_presets(char* out, size_t out_len);

/*
 * lp_poser_pose — the posed map for `subject_id`
 * (ViewerSession.posedPose): the player's blended pose with
 * this subject's poser overrides applied, as JSON in `out`:
 *   { "<joint>": { "rotation": [x, y, z, w],
 *                  "position": [x, y, z] }, ... }
 * (position omitted when the joint has none). `now` is the
 * player-clock time in seconds; the interpolation factor is
 * computed from the previous sample time, so the caller
 * samples once per frame. While the subject is not being
 * posed the core returns the player's map unchanged — the
 * stub echoes the defined empty form "{}". Fills `out`;
 * NULL subject means self. Returns LP_OK on success,
 * LP_NOT_LINKED until the export lands, LP_INVALID_ARGUMENT
 * for a NULL out / zero out_len / a buffer too small.
 */
LpStatus lp_poser_pose(const char* subject_id, double now,
                       char* out, size_t out_len);

/*
 * lp_photo_tools_get — read the current photo-studio
 * settings (ViewerSession.photoSettings). Fills `out`; the
 * stub echoes PhotoSettings.DEFAULT (everything off /
 * unset). Returns LP_OK on success, LP_NOT_LINKED until the
 * export lands, LP_INVALID_ARGUMENT for a NULL out.
 */
LpStatus lp_photo_tools_get(LpPhotoTools* out);

/*
 * lp_photo_tools_set — replace the photo-studio settings
 * (ViewerSession.setPhotoSettings). The shell's Filament
 * post-processing reads the new values; a field left unset
 * (has_* = 0) leaves the shell's own default alone.
 * Returns LP_OK on success, LP_NOT_LINKED until the export
 * lands, LP_INVALID_ARGUMENT for a NULL settings struct or
 * any field breaking the core's init-block rules (see
 * lp_photo_tools_validate).
 */
LpStatus lp_photo_tools_set(const LpPhotoTools* settings);

/* ---- Cross-device chat history (U-54, design §14) ------------------- */
/*
 * Contract for the base's U-54 chat-history surface, landed in
 * linkpoint-base main e014f7cc (local c11e560, tree 750c1fd5;
 * landing record docs/WORK-QUEUE.md :1728; suite 986 -> 1004,
 * +18: 15 ChatHistoryTest + 3 ChatHistorySessionTest; live leg
 * green vs the local OpenSim). Source of truth (read-only —
 * the local base-seed clone is STALE at HEAD 9ab9dd4, so the
 * surface below was pinned from remote base main f251ca87 via
 * the GitHub API, never from the local clone):
 *   core/im/ChatHistory.kt — TimeUuidKey parse/format/order,
 *     directConversationId, created_at normalization,
 *     ChatHistoryProtocol (list/page LLSD validation),
 *     ChatHistoryCsv (archive format + incremental reader),
 *     sameOccurrence / filterDuplicates / mergeHistoryRows /
 *     interleaveHistory, ChatHistoryStore
 *   core/im/ChatHistoryClient.kt — fetchList / fetchPage,
 *     2.1 s pacing, one retry after 5 s, 429 gate
 *   core/ViewerSession.kt — chatHistoryStore /
 *     chatHistoryClient, syncChatHistoryAtLogin /
 *     syncChatHistoryResident / requestChatHistory /
 *     chatHistoryEntries / recordChatHistoryLive, live
 *     recording in the dialog-0 1:1 arm and in
 *     sendInstantMessage
 *   core/model/Models.kt — ChatEntry.history
 *   core/net/Caps.kt — both history caps
 *   design §14 U-54 — CORE LANDED 2026-11-30.
 * Official viewer 26.5.1 (llchatservicehistory +
 * llchatservicehistorycore @ cf58687) governs; never invent
 * protocol behaviour.
 *
 * The mechanism, whole (the viewer's 26.5 ChatService):
 *   - Caps PersistentChatConversationsRequest (GET, no body)
 *     and PersistentChatHistoryRequest (POST) carry it; there
 *     is no UDP path for history. The list is an LLSD array
 *     (<= 10000) of maps; a history page is one POST of
 *     {conversation_id, limit: 100, before_msg_id?} answered
 *     by a map with the conversation id echoed exactly,
 *     `limit` == 100 (an LLSD integer — a real or a string
 *     "100" invalidates the page), and a `messages` array of
 *     <= 100 rows, strictly descending by TimeUuidKey.
 *     Group/adhoc rows validate and are ignored — scope is
 *     1:1 direct messages only, as it is for Linden.
 *   - A row is {conversation_id, msg_id, from_id, from_name,
 *     message, dialog, created_at}. `msg_id` is a UUIDv1
 *     whose 60-bit timestamp is the sort key (TimeUuidKey:
 *     ticks first, then the final 8 UUID bytes compared as
 *     signed bytes — a signed big-endian Long comparison).
 *     `dialog` is one of {0, 3, 4, 20, 22, 26, 38}
 *     (MessageFromAgent, GroupInvitation, InventoryOffered,
 *     BusyAutoResponse, RequestTeleport, RequestLure,
 *     FriendshipOffered); dialog 21 (ConsoleAndChatHistory)
 *     is NOT persisted. `created_at` is ISO 8601, offset-less
 *     meaning UTC, normalized to YYYY-MM-DDTHH:MM:SSZ
 *     (second precision, fractions dropped).
 *   - The conversation id for a 1:1 direct conversation is
 *     the lexicographically smaller canonical UUID, an
 *     underscore, then the larger one — the viewer's
 *     directConversationId. Comparing the canonical
 *     lowercase strings is the same order as comparing the
 *     underlying bytes.
 *   - Whole-page invalidation: ANY bad row invalidates the
 *     whole page (not just the row); a wrong conversation_id
 *     echo or `limit` invalidates the page; continuation
 *     pages must carry the requested cursor back (the head
 *     page must omit before_msg_id). Rows at or below the
 *     deletion cutoff are SUPPRESSED from the page, not
 *     merely flagged, and end the pass (terminal).
 *   - The viewer persists history per resident as
 *     chat_service_<uuid>.csv (header
 *     conversation_id,msg_id,from_id,from_name,message,
 *     dialog,created_at), with chat_service_index.csv and a
 *     chat_service_state.xml holding the deletion cutoff.
 *     The core holds the model, the wire codec and the CSV
 *     format; the SHELL OWNS THE FILES — the same split as
 *     the U-51 asset blacklist. Only archive TEXT crosses
 *     this ABI, never a file handle or a path.
 *   - Transport: 2.1 s between requests (shared across list
 *     and page fetches), 30 s HTTP timeout, one retry after
 *     5 s for retryable statuses (no status at all, 408,
 *     >= 500); a 429 gates the client for 120 s; the list
 *     refreshes hourly; a pass is bounded at 50000 rows /
 *     64 MB. A quiet refresh re-arms 15 s after the last
 *     direct-message activity with a resident.
 *   - Gates mirror servicePresentationAllowed(): rollout
 *     (always true in this core) && transcript consent
 *     (KeepConversationLogTranscripts > 1 — the shell's
 *     saveChatHistory setting, default true; see
 *     lp_chat_history_set_consent) && !historySuppressed
 *     (the shell sets it while a deletion or unsafe state
 *     is in flight). Muted residents never sync — the
 *     session checks the mute list before fetching, and an
 *     unloaded mute list fails closed (the pass does not
 *     run until the list is known).
 *   - Dedup/merge mirror llchatservicehistorycore.cpp:
 *     sameOccurrence (receipt/sent/local clock windows),
 *     the priority-ordered one-for-one filterDuplicates
 *     (SENT first, then RECEIPT, then LOCAL, newest first
 *     within a priority; a service row is consumed at most
 *     once), the service-id union mergeHistoryRows (loaded
 *     rows win identity; newest-first by key), and the
 *     timestamp-ordered interleaveHistory (service rows
 *     first on a tie — they are the older record of the
 *     same moment). Clock windows: receipt delay in
 *     [-5 s, +60 s], local skew within +/-59 s with the
 *     after-key exclusion (service rows at or below the
 *     after-key cannot be a local echo), sent exact to the
 *     second. The shell NEVER re-implements these — it reads
 *     the already-stitched view via lp_chat_history_entries.
 *   - The stitched view (chatHistoryEntries): service rows
 *     the live flow does not already cover, interleaved
 *     with this login's live 1:1 messages by timestamp,
 *     oldest first. Service rows arrive as ChatEntry lines
 *     with history set — they are not unread and never
 *     notify. Returns the newest `limit` lines (default
 *     200 in the core).
 *   - Live leg vs the local OpenSim (base live-run.log):
 *     production login as Linkpoint Tester, 13 caps fetched
 *     — the grid offers NEITHER history cap — session
 *     connected, caps settled; after 25 s the store is
 *     empty, the stitched view is empty, an explicit
 *     requestChatHistory is a no-op, and 0 PersistentChat
 *     URLs were requested. The server half rests on the
 *     protocol tests + the scripted-socket session test; a
 *     live fetch against a grid that offers the caps is
 *     unproven here, and the shell-side archive file +
 *     history UI are the shell's remainder.
 *
 * Deliberately NOT declared:
 *   - No TimeUuidKey parse/format symbol — the UUIDv1 key
 *     math is core-internal; the shell passes msg_id
 *     STRINGS as cursors and reads the latest key as a
 *     string (the zero key formats as the empty string).
 *   - No sameOccurrence / filterDuplicates / mergeHistoryRows
 *     / interleaveHistory symbol — dedup, merge and
 *     interleave are core-internal; the shell reads the
 *     already-stitched entries, never the raw pieces.
 *   - No fetchList / fetchPage symbol — the client is
 *     transport-only inside the core; the shell triggers
 *     passes via lp_chat_history_request, never by fetching
 *     pages itself.
 *   - No CSV-record parser symbol (rowFromFields) — the
 *     shell hands whole archive TEXT to
 *     lp_chat_history_apply_csv; parsing + validation are
 *     core-side (a torn tail is dropped, a bad record is
 *     dropped, the rest still load).
 *   - No plaintext-log reconciliation symbol — the core has
 *     no plaintext log (a deliberate divergence from the
 *     viewer, out of scope by design); the legacy
 *     minute-window match has nowhere to plug in here.
 *   - No group/adhoc symbol — group chats are not yet
 *     included even by Linden; group rows validate and are
 *     ignored, and no shell code may treat them as history.
 *   - No per-message send symbol — sends go through the
 *     existing IM path; the after-key for a send is read
 *     via lp_chat_history_latest_key.
 *   - No chat_service_index.csv / chat_service_state.xml
 *     I/O symbol — only archive TEXT crosses the ABI (the
 *     U-51 split); the shell owns the index and state files
 *     and hands the cutoff to the core as ticks.
 *   - No history-UI symbol — the Qt 6 history view is
 *     specified in docs/U54-CHAT-HISTORY-PARAMETERS.md,
 *     not built here.
 *
 * Traps (pinned, not copied):
 *   - Do NOT treat a stub fill as live — every session call
 *     returns LP_NOT_LINKED until the export lands, and the
 *     fills below are defaults/echoes, never live values.
 *   - Do NOT sync a muted resident, and do NOT sync before
 *     the mute list loads — the pass fails closed.
 *   - Do NOT present history when consent is off or the
 *     store is suppressed — the gates are the presentation
 *     rule, not a hint.
 *   - Do NOT invent a group history — group/adhoc rows are
 *     validated and ignored by the core; a shell that
 *     displays them is displaying non-history.
 *   - Do NOT page past the deletion cutoff — rows at or
 *     below it end the pass and are suppressed, not shown
 *     with a marker.
 *   - Do NOT re-sort by created_at — the order key is the
 *     UUIDv1 TimeUuidKey, not the wall-clock timestamp
 *     (created_at is second precision; two rows can share
 *     it, and the key still orders them).
 *   - Do NOT round-trip created_at with fractions — the
 *     normalized form is second precision, and dedup
 *     compares whole seconds.
 *   - Do NOT treat dialog 21 as persisted — it is
 *     ConsoleAndChatHistory, never stored.
 *   - Do NOT assume the list's last_msg_id is a row the
 *     store holds — it is the advertised token; the pass
 *     proves coverage down to the cutoff or the beginning.
 *   - Do NOT merge the U-54 toggle with the U-67 recording
 *     toggle (K-U67-9): saveChatHistory drives
 *     transcriptConsent (default true, syncs history); the
 *     U-67 toggle drives recording_consent (governs
 *     recordings). Different consent, different store.
 *
 * COUNTED NAMES (this section): +11, PROPOSED-ONLY — the
 * freeze moves 274 -> 285 standalone / 284 -> 295 standing
 * order. The six pure helpers below are computed for real
 * by the stub and are NOT counted names, exactly as the
 * cycle-45/51/52/53 pure helpers.
 * They are PROPOSED-ONLY until the U-54 C-ABI claim freezes
 * them.
 *
 * STATUS (Dec 2, 2026): same as the login/animesh/E-1/macro
 * surfaces — the base does NOT yet export these symbols.
 * These declarations are the TARGET CONTRACT the base-side
 * export must satisfy.
 */

/* Chat-history constants (ChatHistory.kt, verbatim). */
#define LP_CHAT_HISTORY_PAGE_LIMIT 100
#define LP_CHAT_HISTORY_LIST_LIMIT 10000
#define LP_CHAT_HISTORY_MAX_PASS_ROWS 50000
#define LP_CHAT_HISTORY_MAX_PASS_BYTES (64L * 1024L * 1024L)
#define LP_CHAT_HISTORY_REQUEST_SPACING_MS 2100L
#define LP_CHAT_HISTORY_HTTP_TIMEOUT_MS 30000L
#define LP_CHAT_HISTORY_RETRY_DELAY_MS 5000L
#define LP_CHAT_HISTORY_RATE_LIMIT_DELAY_MS 120000L
#define LP_CHAT_HISTORY_LIST_INTERVAL_MS 3600000L
#define LP_CHAT_HISTORY_ACTIVITY_REFRESH_DELAY_MS 15000L
#define LP_CHAT_HISTORY_MAX_LOCAL_CLOCK_SKEW_SEC 59L
#define LP_CHAT_HISTORY_MAX_DELIVERY_DELAY_SEC 60L
#define LP_CHAT_HISTORY_MAX_SERVICE_LEAD_SEC 5L
#define LP_CHAT_HISTORY_MAX_LIVE_OCCURRENCES 500

/* The dialogs the chat service persists for direct
 * conversations (PERSISTED_DIRECT_DIALOGS): MessageFromAgent
 * (0), GroupInvitation (3), InventoryOffered (4),
 * BusyAutoResponse (20), RequestTeleport (22), RequestLure
 * (26), FriendshipOffered (38). Dialog 21 is NOT persisted. */
#define LP_CHAT_HISTORY_DIALOG_MESSAGE_FROM_AGENT 0
#define LP_CHAT_HISTORY_DIALOG_GROUP_INVITATION 3
#define LP_CHAT_HISTORY_DIALOG_INVENTORY_OFFERED 4
#define LP_CHAT_HISTORY_DIALOG_BUSY_AUTO_RESPONSE 20
#define LP_CHAT_HISTORY_DIALOG_REQUEST_TELEPORT 22
#define LP_CHAT_HISTORY_DIALOG_REQUEST_LURE 26
#define LP_CHAT_HISTORY_DIALOG_FRIENDSHIP_OFFERED 38

/* The header line of every archive file (ChatHistoryCsv.HEADER)
 * and of the archive index (INDEX_HEADER). */
#define LP_CHAT_HISTORY_CSV_HEADER \
    "conversation_id,msg_id,from_id,from_name,message,dialog,created_at"
#define LP_CHAT_HISTORY_CSV_INDEX_HEADER \
    "filename,agent_id,agent_name,display_name"

/* One persisted direct-message row, as the chat service stores
 * it (ServiceChatRow). `msg_id` is the raw UUIDv1 string (the
 * service identity, kept for cursors and CSV round-trips);
 * `created_at` is the normalized form YYYY-MM-DDTHH:MM:SSZ
 * (second precision, UTC). The sort key is the UUIDv1
 * TimeUuidKey, NOT created_at — the shell must never re-sort
 * rows by this field. */
typedef struct LpChatHistoryRow {
    char conversation_id[80]; /* min-UUID + "_" + max-UUID (73 + NUL) */
    char msg_id[37];          /* UUIDv1 string */
    char from_id[37];         /* canonical UUID string */
    char from_name[257];      /* <= 256 bytes, NUL-free */
    char message[1025];       /* <= 1024 bytes, NUL-free */
    int32_t dialog;           /* one of the persisted dialogs above */
    char created_at[32];      /* normalized YYYY-MM-DDTHH:MM:SSZ */
} LpChatHistoryRow;

/*
 * lp_chat_history_conversation_id — the conversation id for a
 * 1:1 direct conversation (directConversationId), pure: the
 * lexicographically smaller canonical UUID, an underscore,
 * then the larger one. Both arguments are canonical lowercase
 * UUID strings; the result is order-independent (swapping the
 * arguments gives the same id). Fills `out` (needs 74 bytes:
 * 36 + 1 + 36 + NUL). Returns LP_OK on success,
 * LP_INVALID_ARGUMENT for a NULL/empty/non-canonical id or a
 * buffer too small. Computed for real (not a counted name).
 */
LpStatus lp_chat_history_conversation_id(const char* agent_id,
                                         const char* resident_id,
                                         char* out, size_t out_len);

/*
 * lp_chat_history_is_persisted_dialog — 1 when `dialog` is one
 * of the seven persisted direct dialogs {0, 3, 4, 20, 22, 26,
 * 38}, 0 otherwise (including dialog 21). Pure, computed for
 * real (not a counted name).
 */
int lp_chat_history_is_persisted_dialog(int32_t dialog);

/*
 * lp_chat_history_csv_quote — the viewer's quoteCsv, pure:
 * the value unchanged unless it contains `,` `"` CR or LF,
 * in which case it is wrapped in double quotes with embedded
 * quotes doubled. Fills `out`; returns LP_OK on success,
 * LP_INVALID_ARGUMENT for a NULL value/out, a zero out_len,
 * or a buffer too small. Computed for real (not a counted
 * name).
 */
LpStatus lp_chat_history_csv_quote(const char* value,
                                   char* out, size_t out_len);

/*
 * lp_chat_history_archive_name — the per-resident archive file
 * name, pure: "chat_service_<uuid>.csv" for the resident id
 * (the shell owns the file under ~/.config/linkpoint/; only
 * the NAME is a core rule, never a path). Fills `out` (needs
 * 54 bytes: 13 + 36 + 4 + NUL). Returns LP_OK on success,
 * LP_INVALID_ARGUMENT for a NULL/empty/non-canonical id or a
 * buffer too small. Computed for real (not a counted name).
 */
LpStatus lp_chat_history_archive_name(const char* resident_id,
                                      char* out, size_t out_len);

/*
 * lp_chat_history_csv_header — the archive header line
 * (ChatHistoryCsv.HEADER), pure: fills `out` with
 * LP_CHAT_HISTORY_CSV_HEADER. Returns LP_OK on success,
 * LP_INVALID_ARGUMENT for a NULL out, a zero out_len, or a
 * buffer too small. Computed for real (not a counted name).
 * The stub's text getters echo this same header-only form.
 */
LpStatus lp_chat_history_csv_header(char* out, size_t out_len);

/*
 * lp_chat_history_row_to_csv — one row as a CSV record line
 * (ChatHistoryCsv.rowToCsv), pure: the seven fields joined by
 * commas, each passed through quoteCsv, no trailing newline.
 * Fills `out`; returns LP_OK on success,
 * LP_INVALID_ARGUMENT for a NULL row/out, a zero out_len, a
 * buffer too small, a conversation_id that is not the
 * min-UUID + "_" + max-UUID shape (73 chars, underscore at
 * 36, both halves canonical UUIDs — the helper checks the
 * shape, it does not re-derive which pair the row belongs
 * to), a non-canonical msg_id/from_id, a from_name over 256
 * bytes, a message over 1024 bytes, a dialog outside the
 * persisted set, or a created_at that is not the normalized
 * YYYY-MM-DDTHH:MM:SSZ form. Computed
 * for real (not a counted name). The harness pins the
 * ChatHistoryTest tricky row (a comma in the name, a comma +
 * quotes + newline in the message) byte-for-byte.
 */
LpStatus lp_chat_history_row_to_csv(const LpChatHistoryRow* row,
                                    char* out, size_t out_len);

/*
 * lp_chat_history_request — prioritized history sync for one
 * resident (ViewerSession.requestChatHistory): the shell calls
 * this when a conversation is opened, so the newest rows
 * arrive without waiting for the hourly list refresh. No-op
 * when the caps are absent or history is gated off; the pass
 * itself is still subject to the mute-list and consent gates.
 * `resident_id` is the canonical UUID string. Returns LP_OK
 * on success, LP_NOT_LINKED until the export lands,
 * LP_INVALID_ARGUMENT for a NULL/empty/non-canonical id.
 * (counted name 1 of 11, PROPOSED-ONLY until the C-ABI
 * claim freezes it.)
 */
LpStatus lp_chat_history_request(const char* resident_id);

/*
 * lp_chat_history_entries — the stitched conversation with a
 * resident (ViewerSession.chatHistoryEntries): service rows
 * the live flow does not already cover, interleaved with this
 * login's live 1:1 messages by timestamp, oldest first, as
 * CSV text — the archive header line, then one record per
 * stitched line in display order (oldest first). A live
 * (non-history) line carries an empty msg_id and dialog 0
 * with its created_at from the live timestamp; a service
 * line carries its msg_id and dialog. `limit` is the newest
 * N lines (the core default is 200; 0 means the default).
 * Fills `out`; the stub echoes the header-only form (no rows
 * held, no live lines). Returns LP_OK on success,
 * LP_NOT_LINKED until the export lands, LP_INVALID_ARGUMENT
 * for a NULL/empty/non-canonical resident id, a NULL out, a
 * zero out_len, a buffer too small, or a negative limit.
 * (counted name 2 of 11, PROPOSED-ONLY until the C-ABI
 * claim freezes it.)
 */
LpStatus lp_chat_history_entries(const char* resident_id, int32_t limit,
                                 char* out, size_t out_len);

/*
 * lp_chat_history_rows — the service rows held for a resident
 * (ChatHistoryStore.rowsFor), newest-first, as CSV text: the
 * archive header line, then one record per row, newest first.
 * This is the store's own order — the archive WRITE form
 * (lp_chat_history_archive_text) is oldest-first instead.
 * Fills `out`; the stub echoes the header-only form (no rows
 * held). Returns LP_OK on success, LP_NOT_LINKED until the
 * export lands, LP_INVALID_ARGUMENT for a NULL/empty/
 * non-canonical resident id, a NULL out, a zero out_len, or
 * a buffer too small. (counted name 3 of 11, PROPOSED-ONLY
 * until the C-ABI claim freezes it.)
 */
LpStatus lp_chat_history_rows(const char* resident_id,
                              char* out, size_t out_len);

/*
 * lp_chat_history_needs_sync — 1 when a resident's history
 * needs a sync pass (ChatHistoryStore.needsSync: their
 * advertised token moved past what is held — past both the
 * newest row and the covered token), 0 when it does not,
 * -1 when the resident id is empty / non-canonical, or the
 * base is not linked. `resident_id` is the canonical UUID
 * string. (counted name 4 of 11, PROPOSED-ONLY until the
 * C-ABI claim freezes it.)
 */
int lp_chat_history_needs_sync(const char* resident_id);

/*
 * lp_chat_history_latest_key — the latest service key known
 * for a resident (ChatHistoryStore.latestServiceKey) as a
 * UUIDv1 string — the after-key for our next send (the
 * newest row and the covered token, whichever is later).
 * Fills `out`; the stub echoes the empty string (the zero
 * key formats as "" — the viewer's "no key" wire value, used
 * for the after-key of a send made before any service row was
 * known). Returns LP_OK on success, LP_NOT_LINKED until the
 * export lands, LP_INVALID_ARGUMENT for a NULL/empty/
 * non-canonical resident id, a NULL out, a zero out_len, or
 * a buffer too small. (counted name 5 of 11, PROPOSED-ONLY
 * until the C-ABI claim freezes it.)
 */
LpStatus lp_chat_history_latest_key(const char* resident_id,
                                    char* out, size_t out_len);

/*
 * lp_chat_history_set_consent — set the transcript-consent
 * gate (ChatHistoryStore.transcriptConsent, the
 * KeepConversationLogTranscripts > 1 setting; the shell's
 * saveChatHistory preference, default true). `consent` is 1
 * (sync + present history) or 0 (gate history off). This is
 * NOT the U-67 recording toggle (K-U67-9): different
 * consent, different store — never merge them into one
 * "privacy" switch. Returns LP_OK on success,
 * LP_NOT_LINKED until the export lands, LP_INVALID_ARGUMENT
 * for anything but 0/1. (counted name 6 of 11,
 * PROPOSED-ONLY until the C-ABI claim freezes it.)
 */
LpStatus lp_chat_history_set_consent(int32_t consent);

/*
 * lp_chat_history_consent — 1 while transcript consent is on
 * (ChatHistoryStore.transcriptConsent), 0 when it is off, -1
 * when the base is not linked. The stub returns -1 (the
 * default is 1 in the core, but the stub has no live flag to
 * read — -1 is the honest answer, never a live value).
 * (counted name 7 of 11, PROPOSED-ONLY until the C-ABI
 * claim freezes it.)
 */
int lp_chat_history_consent(void);

/*
 * lp_chat_history_set_suppressed — set the suppression gate
 * (ChatHistoryStore.historySuppressed) while a deletion or
 * unsafe state is in flight. `suppressed` is 1 (suppress
 * history presentation) or 0 (clear). Returns LP_OK on
 * success, LP_NOT_LINKED until the export lands,
 * LP_INVALID_ARGUMENT for anything but 0/1. (counted name
 * 8 of 11, PROPOSED-ONLY until the C-ABI claim freezes it.)
 */
LpStatus lp_chat_history_set_suppressed(int32_t suppressed);

/*
 * lp_chat_history_set_cutoff — set the account-wide deletion
 * cutoff (ChatHistoryStore.deletedBeforeTicks) in TimeUuid
 * ticks (0 = no cutoff). Rows at or below the cutoff are
 * suppressed from every page and end the pass; the cutoff
 * comes from the shell's chat_service_state.xml. `ticks` is
 * the 60-bit UUIDv1 timestamp (100 ns ticks since
 * 1582-10-15). Returns LP_OK on success, LP_NOT_LINKED
 * until the export lands. (counted name 9 of 11,
 * PROPOSED-ONLY until the C-ABI claim freezes it.)
 */
LpStatus lp_chat_history_set_cutoff(uint64_t ticks);

/*
 * lp_chat_history_apply_csv — load the shell's per-resident
 * CSV archive text into the store (ChatHistoryStore.applyPage
 * with terminal = true: loading the archive after login marks
 * the newest row held as covered, exactly as a complete pass
 * would). The text is the archive file's whole content
 * (header line + records, oldest-first as the viewer writes
 * them); the core parses it with the incremental CSV reader,
 * drops a torn tail and any record that fails validation, and
 * applies the rest — a bad record never fails the whole load.
 * `resident_id` is the canonical UUID string; `csv_text` is
 * NUL-terminated. Returns LP_OK on success, LP_NOT_LINKED
 * until the export lands, LP_INVALID_ARGUMENT for a
 * NULL/empty/non-canonical resident id or NULL csv_text.
 * (counted name 10 of 11, PROPOSED-ONLY until the C-ABI
 * claim freezes it.)
 */
LpStatus lp_chat_history_apply_csv(const char* resident_id,
                                   const char* csv_text);

/*
 * lp_chat_history_archive_text — serialize the rows held for
 * a resident as the archive WRITE form: the header line, then
 * one CSV record per row, OLDEST FIRST, as the viewer
 * publishes them (ChatHistoryCsv: rows are written
 * oldest-first; a reader reverses into newest-first order
 * for the store). The shell writes this text to
 * chat_service_<uuid>.csv under ~/.config/linkpoint/ and
 * owns the file; the core owns the format. Fills `out`; the
 * stub echoes the header-only form (no rows held). Returns
 * LP_OK on success, LP_NOT_LINKED until the export lands,
 * LP_INVALID_ARGUMENT for a NULL/empty/non-canonical
 * resident id, a NULL out, a zero out_len, or a buffer too
 * small. (counted name 11 of 11, PROPOSED-ONLY until the
 * C-ABI claim freezes it.)
 */
LpStatus lp_chat_history_archive_text(const char* resident_id,
                                      char* out, size_t out_len);

/* ---- Game controller / joystick support (U-55, design §14) ---------- */
/*
 * Contract for the base's U-55 game-control surface, landed in
 * linkpoint-base main a87bd38f (local ba1d2bc8, tree 867fd246;
 * landing record docs/WORK-QUEUE.md U-55; suite 1004 -> 1028,
 * +24: 19 GameControlTest + 5 GameControlSessionTest; konanc
 * linux_x64 clean on the final tree, 119 sources; live leg vs
 * the local OpenSim: login ok, 13 caps, gate false — the seed
 * answers a SimulatorFeatures cap URL whose map lacks the key
 * — controller feed stick-up + SOUTH -> AgentUpdate 0x411
 * (AT_POS | UP_POS) with 0 GameControlData, keyboard W+run ->
 * 0x411 with FAST_AT and no NUDGE_AT_POS, sit/stand one
 * AgentUpdate each). Source of truth (read-only — the local
 * base-seed clone is STALE at HEAD 9ab9dd4, so the surface
 * below was pinned from remote base main f251ca87 via the
 * GitHub API, never from the local clone):
 *   core/input/GameControl.kt — modes, canonical axes/buttons,
 *     semantic slots, calibration, trigger fan-out/merge,
 *     default mode mappings verbatim, keyboard translation,
 *     computeServerState / computeActions, run hysteresis,
 *     GameControlEngine, region gate
 *   core/net/Wire.kt — the full 32-bit AgentControl table
 *     (ALWAYS_RUN deleted — it is NUDGE_AT_POS, bit 19),
 *     Msg.GameControlData High 33 (send-only), Msg.AgentRequestSit
 *     High 6, Msg.GameControlInput High 32 (deprecated, never sent)
 *   core/net/Messages.kt — gameControlData + agentRequestSit
 *     builders (trailing-zero axis truncation, U32 button blocks,
 *     unreliable GameControlData, reliable AgentRequestSit)
 *   core/ViewerSession.kt — gameControl engine +
 *     gameControlEnabled / gameControlActions flows,
 *     feedGameControlInput, setGameControlMode, cursor
 *     position/buttons, sitOnGround/standUp one-pulse verbs,
 *     requestSitOnObject, maybeSendGameControlData, setMovement
 *     rewritten onto the engine (FAST_AT only, never the
 *     deleted bit)
 *   core/input/GameControlTest.kt (19 tests) +
 *     jvmTest GameControlSessionTest.kt (5 tests) — the
 *     vectors the harness below re-pins
 *   design §14 U-55 — CORE LANDED 2026-11-30.
 * Official viewer 26.5 @ cf586871 (llgamecontrol.h/.cpp,
 * message_template-26.5.msg, indra_constants.h,
 * llappviewer.cpp sendGameControlData, llviewerregion.cpp
 * gameControlEnabled) governs; never invent protocol
 * behaviour.
 *
 * The mechanism, whole (the viewer's, SDL-neutral so every
 * shell can feed it):
 *   - A device normalises hardware to the six canonical axes
 *     + 32 canonical buttons. Canonical axis values are S16
 *     in SDL convention: stick up/left is NEGATIVE, stick
 *     down/right is POSITIVE; triggers are one-sided
 *     [0, 32767]. A deflection is positive-half minus
 *     negative-half, so stick-up LEFTY has deflection
 *     -32767 and the default per-action invert (true for
 *     Strafe / Advance / Turn) flips it to +32767 -> AT_POS.
 *     Stick up = forward, end to end (F55.1).
 *   - A "Fly up/down" action bound to the trigger pair means
 *     the left trigger feeds the action's negative side and
 *     the right trigger its positive side.
 *   - Per-mode mappings bind canonical inputs to logical
 *     actions; action labels are the viewer's exact strings
 *     (the keys of the ModeMappings tables) — a shell that
 *     persists mappings must keep them verbatim. The
 *     built-in defaults are verbatim from
 *     LLGameControllerManager::buildDefaultModeMappings
 *     (llgamecontrol.cpp:713-885); Captive reuses Avatar's
 *     mapping (the viewer's own makeMode call).
 *   - One canonical input state feeds BOTH the local avatar
 *     control (AgentUpdate control flags, via computeActions)
 *     AND the scripted-object wire state (GameControlData,
 *     via computeServerState) — the two must never diverge
 *     (survey F295.4), so both translate from the same state.
 *   - Calibration (computeModifiedValue): clamp((raw +
 *     offset) * multiplier), then zero inside the dead zone.
 *     Defaults: multiplier 1, dead zone 2048 of 32767 (max
 *     16384), offset 0 (max +/-16384).
 *   - Trigger fan-out: a bidirectional axis value fans
 *     across the trigger pair (negative part -> left
 *     trigger, positive part -> right trigger). The merge
 *     is the device-routing inverse (right minus left) —
 *     it is NOT how the semantic slots combine the pair:
 *     in computeServerState the two halves are separate
 *     bindings and the slot takes the strongest (max-wins),
 *     so LT 10000 + RT 25000 gives RISE +25000, not +15000
 *     (F55.6).
 *   - Run hysteresis (llgamecontrol.cpp:2383): engage past
 *     90% of full stick magnitude, release below 70%.
 *     Analog->digital threshold in computeAgentActions:
 *     4096 (32768/8).
 *   - Keyboard translation (setExternalInput): the
 *     AGENT_CONTROL_* bits that map directly onto a
 *     canonical axis, at half (walk, 16383) / full (run,
 *     32767) magnitude, plus the buttons reverse-looked-up
 *     through the live mapping. Example the survey pins:
 *     keyboard C (crouch = UP_NEG) yields LEFT_TRIGGER
 *     -16383 plus BUTTON_EAST pressed (Crouch's default
 *     binding). F55.1: the keyboard translation writes
 *     control-flag polarity directly, so keyboard W is
 *     +16383 on the canonical LEFTY while stick-up is
 *     -32767; the semantic fold-in agrees (+16383 ADVANCE
 *     either way).
 *   - ModeButtons: every pressed button (controller OR
 *     keyboard-simulated) sets the bit for whichever action
 *     is CURRENTLY bound to it, looked up against the mode's
 *     DEFAULT mapping — not the bit matching the button's
 *     own canonical index. In Cursor mode the hardware mouse
 *     buttons also count as "Mouse click left/right".
 *   - GameControlData (High 33, NotTrusted, Zerocoded,
 *     unreliable, send-only — no parse arm): AgentData
 *     (AgentID, SessionID, Packet U8 sequence wrapping
 *     255 -> 0, ActionMode 0 Avatar / 1 Mouselook /
 *     2 Flycam / 3 Captive / 4 Cursor) + canonical Axes
 *     (S16, <= 6, trailing zeros truncated) + Buttons (U32
 *     mask, count 0 when empty) + ModeAxes (S16, per-mode
 *     slot count: Avatar/Mouselook/Captive 5, Flycam 7,
 *     Cursor 6, trailing zeros truncated) + ModeButtons
 *     (U32, bit = the canonical index the action is mapped
 *     to BY DEFAULT). Zerocoded in the template, but like
 *     every other zerocoded-template builder it goes out
 *     through Circuit.send's plain encode — the base never
 *     zero-encodes outbound packets (F55.3). Body size for
 *     the empty state is 38 bytes (2 UUIDs + packet + mode +
 *     3 count bytes).
 *   - AgentRequestSit (High 6, reliable): AgentData +
 *     TargetObject (TargetID + Offset vec3). Sitting on the
 *     ground and standing up are AgentUpdate control flags
 *     (SIT_ON_GROUND / STAND_UP), not messages: each rides
 *     exactly ONE AgentUpdate (one-pulse — a lost
 *     unreliable packet means the sit did not happen and
 *     the shell retries).
 *   - The 32-bit AgentControl table is verbatim from
 *     indra_constants.h:290-357. The base used to carry
 *     only 9 of them — and its tenth, ALWAYS_RUN = 0x80000,
 *     was not a viewer flag at all: bit 19 is
 *     AGENT_CONTROL_NUDGE_AT_POS, and there is no
 *     ALWAYS_RUN anywhere in the viewer (F295.1). "Always
 *     run" is a client-side setting; run on the wire is
 *     just FAST_AT, driven by the 0.9/0.7 stick-magnitude
 *     hysteresis. ALWAYS_RUN is DELETED here, not
 *     deprecated: every fast AgentUpdate the base sent
 *     before this carried a spurious nudge impulse bit
 *     alongside FAST_AT. There is deliberately NO
 *     LP_AGENT_CONTROL_ALWAYS_RUN in this header.
 *   - Send scheduling (the viewer's, in milliseconds): a
 *     state change pulls the next-send deadline up to at
 *     most now + the minimum send period (never earlier
 *     than the already-pending deadline); after a send the
 *     deadline moves to now + max(resend period, minimum
 *     period), with the resend period starting at 100 ms
 *     and x4 per resend. The minimum send period is
 *     max(1/serverFrameRate, 1/45 Hz); the server frame
 *     rate defaults to 45 Hz and clamps to [1, 45]; <= 0
 *     restores the 45 Hz default. The packet sequence
 *     keeps running across regions.
 *   - The region gate (llviewerregion.cpp): resolve the
 *     SimulatorFeatures *capability URL* from the seed,
 *     then GET that URL — the returned map IS the feature
 *     map. A seed POST alone does NOT return the features;
 *     it returns the cap URL. The first draft of the gate
 *     made the one-step mistake and would have read false
 *     forever on a grid that offers the feature; the live
 *     leg caught it before landing. The gate fails closed
 *     (false) when the region does not answer, does not
 *     carry the key, or the fetch fails. The session checks
 *     the gate BEFORE the engine's send poll, so while
 *     unsupported the resend deadline is left untouched
 *     and the first frame after the feature appears sends
 *     immediately. The local OpenSim answers the cap URL
 *     but its feature map lacks the key, so the gate is
 *     false there and no GameControlData is ever sent.
 *   - The LSL half (`game_control` event,
 *     PERMISSION_GAME_CONTROL, llGetGameControlMode/Axes/
 *     Buttons) is server-side: no viewer code exists for
 *     it. The core's half is the GameControlData send +
 *     mode state that drives the event.
 *   - No camera model in core (F55.4): turn/look amplitudes
 *     + flycam channels are EXPOSED on GameControlActions
 *     for shells to consume; bodyYaw is NOT integrated from
 *     yaw amplitude (no pinned turn-rate constant — a U-61
 *     follow-up). The mode is shell-set; the core never
 *     auto-derives CAPTIVE from the avatar's parent
 *     (sitting) (F55.5). F55.2 doc/code drift: the template
 *     doc names Flycam ModeButtons bit 4 "Toggle AltZoom"
 *     and bit 10 "Roll CW", but the code binds SELECT ->
 *     "Toggle mouse cursor" and R_SHOULDER -> "Orbit"
 *     (Roll CCW/CW are unbound by default); the slot INDEX
 *     is what scripts see, and this contract follows the
 *     code.
 *   - Games extension (design §14, Nov 30, 2026): haptics /
 *     controller rumble — rumble on teleport, on IM
 *     arrival, on collision, per-action toggles — is the
 *     feel half of this entry, a shell adapter over the
 *     core input surface. There is NO core rumble surface:
 *     a code search of remote base main f251ca87 finds
 *     zero hits for "rumble" or "haptic" anywhere in the
 *     tree. The rumble trigger + per-action toggles below
 *     are therefore SHELL-LOCAL symbols, implemented by
 *     the Linux shell's gamepad adapter (Qt/evdev layer),
 *     NOT part of the base export, and NOT counted in the
 *     freeze. The base export must NOT provide them.
 *
 * COUNTED NAMES (this section): +17, PROPOSED-ONLY — the
 * freeze moves 285 -> 302 standalone / 295 -> 312 standing
 * order. The nine pure helpers below are computed for real
 * by the stub and are NOT counted names, exactly as the
 * cycle-45/51/52/53/54/55 pure helpers. The three
 * SHELL-LOCAL rumble functions are NOT counted either —
 * they are not base symbols.
 * They are PROPOSED-ONLY until the U-55 C-ABI claim freezes
 * them.
 *
 * STATUS (Dec 2, 2026): same as the login/animesh/E-1/macro
 * surfaces — the base does NOT yet export these symbols.
 * These declarations are the TARGET CONTRACT the base-side
 * export must satisfy.
 */

/* Game-control constants (GameControl.kt, verbatim). */
#define LP_GAME_CONTROL_AXIS_COUNT 6
#define LP_GAME_CONTROL_BUTTON_COUNT 32
#define LP_GAME_CONTROL_MAX_AXIS_VALUE 32767
#define LP_GAME_CONTROL_MIN_AXIS_VALUE (-32768)
#define LP_GAME_CONTROL_AXIS_THRESHOLD 4096
#define LP_GAME_CONTROL_DEFAULT_DEAD_ZONE 2048
#define LP_GAME_CONTROL_MAX_DEAD_ZONE 16384
#define LP_GAME_CONTROL_MAX_AXIS_OFFSET 16384
#define LP_GAME_CONTROL_RUN_ENGAGE_FRACTION 0.9f
#define LP_GAME_CONTROL_RUN_RELEASE_FRACTION 0.7f
#define LP_GAME_CONTROL_DEFAULT_SERVER_FRAME_RATE_HZ 45.0f
#define LP_GAME_CONTROL_MIN_SERVER_FRAME_RATE_HZ 1.0f
#define LP_GAME_CONTROL_FIRST_RESEND_PERIOD_MS 100L
#define LP_GAME_CONTROL_RESEND_EXPANSION_RATE 4L
/* Wire numbers (Wire.kt Msg table, verbatim). */
#define LP_MSG_GAME_CONTROL_DATA_HIGH 33
#define LP_MSG_AGENT_REQUEST_SIT_HIGH 6
#define LP_MSG_GAME_CONTROL_INPUT_HIGH 32 /* deprecated predecessor
    * ("remove once all simulators support GameControlData").
    * Never sent — kept so the wire table is complete. */

/* The 32 AGENT_CONTROL_* bits, verbatim from the official
 * viewer's indra_constants.h:290-357 (@ cf586871).
 * Bit 19 is NUDGE_AT_POS — there is deliberately NO
 * LP_AGENT_CONTROL_ALWAYS_RUN in this header (F295.1). */
#define LP_AGENT_CONTROL_AT_POS         0x1L
#define LP_AGENT_CONTROL_AT_NEG         0x2L
#define LP_AGENT_CONTROL_LEFT_POS       0x4L
#define LP_AGENT_CONTROL_LEFT_NEG       0x8L
#define LP_AGENT_CONTROL_UP_POS         0x10L
#define LP_AGENT_CONTROL_UP_NEG         0x20L
#define LP_AGENT_CONTROL_PITCH_POS      0x40L
#define LP_AGENT_CONTROL_PITCH_NEG      0x80L
#define LP_AGENT_CONTROL_YAW_POS        0x100L
#define LP_AGENT_CONTROL_YAW_NEG        0x200L
#define LP_AGENT_CONTROL_FAST_AT        0x400L
#define LP_AGENT_CONTROL_FAST_LEFT      0x800L
#define LP_AGENT_CONTROL_FAST_UP        0x1000L
#define LP_AGENT_CONTROL_FLY            0x2000L
#define LP_AGENT_CONTROL_STOP           0x4000L
#define LP_AGENT_CONTROL_FINISH_ANIM    0x8000L
#define LP_AGENT_CONTROL_STAND_UP       0x10000L
#define LP_AGENT_CONTROL_SIT_ON_GROUND  0x20000L
#define LP_AGENT_CONTROL_MOUSELOOK      0x40000L
#define LP_AGENT_CONTROL_NUDGE_AT_POS   0x80000L
#define LP_AGENT_CONTROL_NUDGE_AT_NEG   0x100000L
#define LP_AGENT_CONTROL_NUDGE_LEFT_POS 0x200000L
#define LP_AGENT_CONTROL_NUDGE_LEFT_NEG 0x400000L
#define LP_AGENT_CONTROL_NUDGE_UP_POS   0x800000L
#define LP_AGENT_CONTROL_NUDGE_UP_NEG   0x1000000L
#define LP_AGENT_CONTROL_TURN_LEFT      0x2000000L
#define LP_AGENT_CONTROL_TURN_RIGHT     0x4000000L
#define LP_AGENT_CONTROL_AWAY           0x8000000L
#define LP_AGENT_CONTROL_LBUTTON_DOWN   0x10000000L
#define LP_AGENT_CONTROL_LBUTTON_UP     0x20000000L
#define LP_AGENT_CONTROL_ML_LBUTTON_DOWN 0x40000000L
#define LP_AGENT_CONTROL_ML_LBUTTON_UP  0x80000000L

/* The viewer's game-control mode (GameControlMode.wire).
 * NONE has no wire value and is never sent. */
typedef enum LpGameControlMode {
    LP_GAME_CONTROL_MODE_AVATAR = 0,
    LP_GAME_CONTROL_MODE_MOUSELOOK = 1,
    LP_GAME_CONTROL_MODE_FLYCAM = 2,
    LP_GAME_CONTROL_MODE_CAPTIVE = 3,
    LP_GAME_CONTROL_MODE_CURSOR = 4,
    LP_GAME_CONTROL_MODE_NONE = -1
} LpGameControlMode;

/* The six canonical axes (GameControlAxis.index). */
typedef enum LpGameControlAxis {
    LP_GAME_CONTROL_AXIS_LEFT_X = 0,
    LP_GAME_CONTROL_AXIS_LEFT_Y = 1,
    LP_GAME_CONTROL_AXIS_RIGHT_X = 2,
    LP_GAME_CONTROL_AXIS_RIGHT_Y = 3,
    LP_GAME_CONTROL_AXIS_LEFT_TRIGGER = 4,
    LP_GAME_CONTROL_AXIS_RIGHT_TRIGGER = 5
} LpGameControlAxis;

/* The 32 canonical buttons, SDL naming
 * (GameControlButton.bit). */
typedef enum LpGameControlButton {
    LP_GAME_CONTROL_BUTTON_SOUTH = 0,
    LP_GAME_CONTROL_BUTTON_EAST = 1,
    LP_GAME_CONTROL_BUTTON_WEST = 2,
    LP_GAME_CONTROL_BUTTON_NORTH = 3,
    LP_GAME_CONTROL_BUTTON_SELECT = 4,
    LP_GAME_CONTROL_BUTTON_HOME = 5,
    LP_GAME_CONTROL_BUTTON_START = 6,
    LP_GAME_CONTROL_BUTTON_LEFT_STICK = 7,
    LP_GAME_CONTROL_BUTTON_RIGHT_STICK = 8,
    LP_GAME_CONTROL_BUTTON_LEFT_SHOULDER = 9,
    LP_GAME_CONTROL_BUTTON_RIGHT_SHOULDER = 10,
    LP_GAME_CONTROL_BUTTON_DPAD_UP = 11,
    LP_GAME_CONTROL_BUTTON_DPAD_DOWN = 12,
    LP_GAME_CONTROL_BUTTON_DPAD_LEFT = 13,
    LP_GAME_CONTROL_BUTTON_DPAD_RIGHT = 14,
    LP_GAME_CONTROL_BUTTON_MISC1 = 15,
    LP_GAME_CONTROL_BUTTON_PADDLE1 = 16,
    LP_GAME_CONTROL_BUTTON_PADDLE2 = 17,
    LP_GAME_CONTROL_BUTTON_PADDLE3 = 18,
    LP_GAME_CONTROL_BUTTON_PADDLE4 = 19,
    LP_GAME_CONTROL_BUTTON_TOUCHPAD = 20,
    LP_GAME_CONTROL_BUTTON_21 = 21,
    LP_GAME_CONTROL_BUTTON_22 = 22,
    LP_GAME_CONTROL_BUTTON_23 = 23,
    LP_GAME_CONTROL_BUTTON_24 = 24,
    LP_GAME_CONTROL_BUTTON_25 = 25,
    LP_GAME_CONTROL_BUTTON_26 = 26,
    LP_GAME_CONTROL_BUTTON_27 = 27,
    LP_GAME_CONTROL_BUTTON_28 = 28,
    LP_GAME_CONTROL_BUTTON_29 = 29,
    LP_GAME_CONTROL_BUTTON_30 = 30,
    LP_GAME_CONTROL_BUTTON_31 = 31
} LpGameControlButton;

/* Semantic axis slot indices, per mode
 * (GameControlSemantic). Avatar / Mouselook / Captive. */
#define LP_GAME_CONTROL_SEMANTIC_STRAFE 0
#define LP_GAME_CONTROL_SEMANTIC_ADVANCE 1
#define LP_GAME_CONTROL_SEMANTIC_TURN 2
#define LP_GAME_CONTROL_SEMANTIC_LOOK 3
#define LP_GAME_CONTROL_SEMANTIC_RISE 4
/* Flycam. */
#define LP_GAME_CONTROL_SEMANTIC_TRUCK 0
#define LP_GAME_CONTROL_SEMANTIC_DOLLY 1
#define LP_GAME_CONTROL_SEMANTIC_PAN 2
#define LP_GAME_CONTROL_SEMANTIC_TILT 3
#define LP_GAME_CONTROL_SEMANTIC_BOOM 4
#define LP_GAME_CONTROL_SEMANTIC_ROLL 5
#define LP_GAME_CONTROL_SEMANTIC_ZOOM 6
/* Cursor. */
#define LP_GAME_CONTROL_SEMANTIC_CURSOR_DX 0
#define LP_GAME_CONTROL_SEMANTIC_CURSOR_DY 1
#define LP_GAME_CONTROL_SEMANTIC_CURSOR_PX 2
#define LP_GAME_CONTROL_SEMANTIC_CURSOR_PY 3
#define LP_GAME_CONTROL_SEMANTIC_CURSOR_NX 4
#define LP_GAME_CONTROL_SEMANTIC_CURSOR_NY 5

/* One-shot button action bits (GameControlMiscAction,
 * avatarMiscButtonBridge, edge-triggered). */
#define LP_GAME_CONTROL_MISC_TOGGLE_FLY 1
#define LP_GAME_CONTROL_MISC_TOGGLE_SIT 2
#define LP_GAME_CONTROL_MISC_TOGGLE_SPEAK 4
#define LP_GAME_CONTROL_MISC_TOGGLE_FLYCAM 8
#define LP_GAME_CONTROL_MISC_TOGGLE_MOUSELOOK 16
#define LP_GAME_CONTROL_MISC_TOGGLE_MOUSE_CURSOR 32
#define LP_GAME_CONTROL_MISC_ESCAPE 64
/* Mouse-button action bits (GameControlMouseButton,
 * level-triggered). */
#define LP_GAME_CONTROL_MOUSE_BUTTON_LEFT 1
#define LP_GAME_CONTROL_MOUSE_BUTTON_RIGHT 2
/* Flycam one-shot bits (GameControlFlycamMiscAction,
 * edge-triggered) and level-triggered modifier. */
#define LP_GAME_CONTROL_FLYCAM_MISC_UNROLL 1
#define LP_GAME_CONTROL_FLYCAM_MISC_ESCAPE 2
#define LP_GAME_CONTROL_FLYCAM_MODIFIER_ORBIT 1

/* Per-axis device options (GameControlAxisOptions):
 * multiplier (default 1; -1 inverts), dead zone (default
 * 2048 of 32767, max 16384), offset (default 0, max
 * +/-16384). */
typedef struct LpGameControlAxisOptions {
    int32_t multiplier; /* default 1 */
    int32_t dead_zone;  /* default 2048, range 0..16384 */
    int32_t offset;     /* default 0, range -16384..16384 */
} LpGameControlAxisOptions;

/* One snapshot of canonical controller input, after device
 * calibration (GameControlInputState): the six S16 axes in
 * SDL convention (stick up/left negative, triggers one-sided
 * [0, 32767]), the pressed canonical buttons as a U32 mask
 * (bit = LpGameControlButton), and the Cursor-mode extras —
 * the shell-fed on-screen cursor position in pixels from the
 * upper-left of the cursor_rect_width x cursor_rect_height
 * rect, and the hardware mouse buttons. */
typedef struct LpGameControlInputState {
    int32_t axes[LP_GAME_CONTROL_AXIS_COUNT];
    uint32_t buttons;
    int32_t cursor_x;
    int32_t cursor_y;
    int32_t cursor_rect_width;
    int32_t cursor_rect_height;
    int32_t cursor_left_down;  /* 0/1 */
    int32_t cursor_right_down; /* 0/1 */
} LpGameControlInputState;

/* The GameControlData wire state for one frame
 * (GameControlServerState): the mode, the canonical
 * axes/buttons (controller + keyboard summed, clamped),
 * and the semantic axes/buttons in the mode's slot order.
 * semantic_axes is sized for the largest mode (Flycam, 7);
 * only the first numSemanticAxesForMode(mode) entries are
 * meaningful. */
typedef struct LpGameControlServerState {
    int32_t mode; /* LpGameControlMode */
    int32_t axes[LP_GAME_CONTROL_AXIS_COUNT];
    uint32_t buttons;
    int32_t semantic_axes[7];
    uint32_t semantic_buttons;
} LpGameControlServerState;

/* The local-avatar translation of controller input
 * (GameControlActions): the AGENT_CONTROL_* flags for the
 * next AgentUpdate, the analog run state, the turn/look
 * amplitudes in [-1, 1] (which modulate turn speeds — the
 * shell's camera owns the application, there is no camera
 * model in core), the cursor/zoom/scroll amplitudes, the
 * one-shot toggle bits, the held mouse-button bits, and —
 * Flycam mode only — the seven flycam channels in [-1, 1]
 * plus its one-shot misc bits and the level-triggered orbit
 * modifier. FAST_AT is NOT set here: the session adds it
 * when is_running (run on the wire is just FAST_AT; there
 * is no ALWAYS_RUN flag). */
typedef struct LpGameControlActions {
    uint64_t control_flags;
    int32_t is_running; /* 0/1 */
    float yaw_amplitude;
    float pitch_amplitude;
    float mouse_dx;
    float mouse_dy;
    float zoom_amplitude;
    float scroll_amplitude;
    int32_t misc_bits;
    int32_t mouse_button_bits;
    float flycam_channels[7];
    int32_t flycam_misc_bits;
    int32_t flycam_orbit; /* 0/1 */
} LpGameControlActions;

/* Rumble triggers (Games extension, SHELL-LOCAL — see the
 * section banner: no core surface exists for these). */
typedef enum LpGameControlRumbleAction {
    LP_GAME_CONTROL_RUMBLE_TELEPORT = 0,
    LP_GAME_CONTROL_RUMBLE_IM_ARRIVAL = 1,
    LP_GAME_CONTROL_RUMBLE_COLLISION = 2
} LpGameControlRumbleAction;

/* Per-action rumble toggles (Games extension, SHELL-LOCAL).
 * Shell default: all OFF (0) — rumble is opt-in; the user
 * enables each action in the Qt 6 settings. No strength or
 * duration is pinned: the adapter rumbles once, briefly,
 * per trigger; a strength/duration surface is a follow-up
 * if a device ever needs it. */
typedef struct LpGameControlRumbleSettings {
    int32_t teleport;   /* 0/1 */
    int32_t im_arrival; /* 0/1 */
    int32_t collision;  /* 0/1 */
} LpGameControlRumbleSettings;

/* ---- Pure helpers (NOT counted names — computed for real
 * by the stub, exactly as the cycle-45/51/52/53/54/55 pure
 * helpers). ---- */

/*
 * lp_game_control_calibrate — GameControlAxisOptions.calibrate
 * (computeModifiedValue): clamp((raw + offset) * multiplier),
 * then zero inside the dead zone. Returns the calibrated S16
 * value. options must be non-NULL and valid (dead_zone in
 * 0..16384, offset in -16384..16384); returns 0 and sets
 * nothing on a NULL options pointer (there is no error
 * channel on this pure helper — callers validate first).
 * (pure helper 1 of 9, PROPOSED-ONLY.)
 */
int32_t lp_game_control_calibrate(
    const LpGameControlAxisOptions* options, int32_t raw);

/*
 * lp_game_control_fan_out_trigger_pair — fanOutTriggerPair:
 * fans one bidirectional axis value across the canonical
 * trigger pair (negative part -> left trigger, positive
 * part -> right trigger). Writes each in [0, 32767] to
 * *left_trigger / *right_trigger. Returns LP_OK, or
 * LP_INVALID_ARGUMENT for a NULL out pointer.
 * (pure helper 2 of 9, PROPOSED-ONLY.)
 */
LpStatus lp_game_control_fan_out_trigger_pair(
    int32_t value, int32_t* left_trigger, int32_t* right_trigger);

/*
 * lp_game_control_merge_triggers — mergeTriggers: the
 * device-routing inverse of the fan-out (right minus left,
 * clamped to [-32768, 32767]). This is NOT how the semantic
 * slots combine the pair (there the two halves are separate
 * bindings and the slot takes the strongest, F55.6).
 * (pure helper 3 of 9, PROPOSED-ONLY.)
 */
int32_t lp_game_control_merge_triggers(int32_t left_trigger,
                                       int32_t right_trigger);

/*
 * lp_game_control_num_semantic_axes — numSemanticAxesForMode:
 * Avatar / Mouselook / Captive 5, Flycam 7, Cursor 6, NONE 0.
 * Returns -1 for an out-of-range mode.
 * (pure helper 4 of 9, PROPOSED-ONLY.)
 */
int32_t lp_game_control_num_semantic_axes(int32_t mode);

/*
 * lp_game_control_mode_wire — GameControlMode.wire: the
 * GameControlData ActionMode for a mode (Avatar 0,
 * Mouselook 1, Flycam 2, Captive 3, Cursor 4). NONE has no
 * wire value: returns -1 for NONE and for an out-of-range
 * mode.
 * (pure helper 5 of 9, PROPOSED-ONLY.)
 */
int32_t lp_game_control_mode_wire(int32_t mode);

/*
 * lp_game_control_run_update — RunState.update: the analog
 * run hysteresis as a pure step. `running` is the current
 * state (0/1); `movement_magnitude` is the largest
 * |Strafe/Advance| deflection this frame (0..32767).
 * Returns 1 when running after the update, 0 when walking:
 * engage past 90% of full deflection, release below 70%.
 * (pure helper 6 of 9, PROPOSED-ONLY.)
 */
int32_t lp_game_control_run_update(int32_t running,
                                   int32_t movement_magnitude);

/*
 * lp_game_control_default_axis — the built-in default mode
 * mapping's axis binding for one action label
 * (defaultGameControlMappings, verbatim from the viewer):
 * returns 0 for a None binding, 1..6 for a canonical axis
 * (axis index + 1, so LEFT_X = 1 ... RIGHT_TRIGGER = 6),
 * 7 for a Triggers binding, and -1 for an unknown mode or
 * an action label the mode does not bind. `label` is the
 * viewer's exact action string, e.g. "Strafe left/right".
 * Captive reuses Avatar's mapping.
 * (pure helper 7 of 9, PROPOSED-ONLY.)
 */
int32_t lp_game_control_default_axis(int32_t mode,
                                     const char* label);

/*
 * lp_game_control_default_button — the built-in default mode
 * mapping's button binding for one action label: returns the
 * canonical button bit (0..31) the default mapping assigns
 * the action, or -1 when the action is unbound by default
 * (e.g. "Scroll +" in Avatar, "Roll CCW" in Flycam) or the
 * mode/label is unknown. This is the ModeButtons slot rule:
 * the bit a pressed button sets is the DEFAULT mapping's
 * bit for its current action, not the button's own index.
 * (pure helper 8 of 9, PROPOSED-ONLY.)
 */
int32_t lp_game_control_default_button(int32_t mode,
                                       const char* label);

/*
 * lp_game_control_default_invert — whether the built-in
 * default mode mapping inverts one action label (Avatar /
 * Mouselook / Cursor: Strafe, Advance, Turn; Flycam:
 * Truck, Dolly, Pan). Returns 1 when inverted, 0 when
 * bound but not inverted, -1 for an unknown mode or an
 * action label the mode does not bind.
 * (pure helper 9 of 9, PROPOSED-ONLY.)
 */
int32_t lp_game_control_default_invert(int32_t mode,
                                       const char* label);

/* ---- Session verbs (COUNTED NAMES — 17 of 17, PROPOSED-ONLY).
 * Every one of these needs a live session and the real .so;
 * the stub returns LP_NOT_LINKED for each (getters return
 * -1) and never performs input, movement, or a send. ---- */

/*
 * lp_game_control_feed_input — ViewerSession.feedGameControlInput:
 * feeds normalised canonical axes in [-1, 1] (SDL convention:
 * stick up/left negative, triggers one-sided [0, 1]), in
 * LEFTX/LEFTY/RIGHTX/RIGHTY/L_TRIG/R_TRIG order, plus the
 * pressed canonical buttons as a U32 mask (bit =
 * LpGameControlButton). The engine calibrates (multiplier /
 * dead zone / offset), translates the input into AgentUpdate
 * flags (merged with the keyboard flags) and GameControlData
 * for scripts, and publishes the amplitudes for shells.
 * Sends an AgentUpdate immediately when connected, plus a
 * GameControlData when one is due and the region gate is
 * open. Out-of-range axis values are clamped by the core,
 * never rejected. Returns LP_OK on success,
 * LP_NOT_LINKED until the export lands, LP_INVALID_ARGUMENT
 * for a NULL axes pointer.
 * (counted name 1 of 17, PROPOSED-ONLY until the C-ABI
 * claim freezes it.)
 */
LpStatus lp_game_control_feed_input(const float* axes,
                                    uint32_t buttons);

/*
 * lp_game_control_feed_keyboard — GameControlEngine.feedKeyboard
 * (setExternalInput): feeds keyboard control flags (the
 * AGENT_CONTROL_* bits from setMovement) so keyboard
 * movement is mirrored into outgoing GameControlData exactly
 * as the viewer's setExternalInput does — a keyboard-only
 * user still produces meaningful ModeAxes for scripts.
 * `is_running` is the keyboard's run state (0/1). Returns
 * LP_OK on success, LP_NOT_LINKED until the export lands,
 * LP_INVALID_ARGUMENT for an is_running outside 0/1.
 * (counted name 2 of 17, PROPOSED-ONLY until the C-ABI
 * claim freezes it.)
 */
LpStatus lp_game_control_feed_keyboard(uint64_t action_flags,
                                       int32_t is_running);

/*
 * lp_game_control_set_mode — ViewerSession.setGameControlMode:
 * sets the game-control mode (shell-set; the core never
 * auto-derives CAPTIVE from sitting, F55.5). Sends a
 * GameControlData when one is due and the region gate is
 * open. Returns LP_OK on success, LP_NOT_LINKED until the
 * export lands, LP_INVALID_ARGUMENT for a mode outside
 * -1..4.
 * (counted name 3 of 17, PROPOSED-ONLY until the C-ABI
 * claim freezes it.)
 */
LpStatus lp_game_control_set_mode(int32_t mode);

/*
 * lp_game_control_mode — the engine's current mode as an
 * LpGameControlMode value, or -1 when the base is not
 * linked (no live mode to read). The stub always returns -1.
 * (counted name 4 of 17, PROPOSED-ONLY until the C-ABI
 * claim freezes it.)
 */
int32_t lp_game_control_mode(void);

/*
 * lp_game_control_enabled — ViewerSession.gameControlEnabled:
 * whether the current region advertises SimulatorFeatures
 * GameControlEnabled (the two-step gate — seed resolves the
 * cap URL, GET that URL, read the key; fails closed).
 * Returns 1 when the gate is open, 0 when closed, -1 when
 * the base is not linked (no live gate to read). The stub
 * always returns -1.
 * (counted name 5 of 17, PROPOSED-ONLY until the C-ABI
 * claim freezes it.)
 */
int32_t lp_game_control_enabled(void);

/*
 * lp_game_control_set_cursor_position —
 * ViewerSession.setGameControlCursorPosition: feeds the
 * shell's on-screen cursor position for Cursor mode
 * (pixels from the upper-left of the rect_width x
 * rect_height rect; the module has no notion of window
 * geometry, so the shell feeds it). Sends a GameControlData
 * when one is due and the region gate is open. Returns
 * LP_OK on success, LP_NOT_LINKED until the export lands,
 * LP_INVALID_ARGUMENT for a negative rect dimension.
 * (counted name 6 of 17, PROPOSED-ONLY until the C-ABI
 * claim freezes it.)
 */
LpStatus lp_game_control_set_cursor_position(
    int32_t pixel_x, int32_t pixel_y, int32_t rect_width,
    int32_t rect_height);

/*
 * lp_game_control_set_cursor_buttons —
 * ViewerSession.setGameControlCursorButtons: feeds the
 * hardware mouse buttons for Cursor mode (they count as
 * "Mouse click left/right"). Sends a GameControlData when
 * one is due and the region gate is open. Returns LP_OK on
 * success, LP_NOT_LINKED until the export lands,
 * LP_INVALID_ARGUMENT for a button value outside 0/1.
 * (counted name 7 of 17, PROPOSED-ONLY until the C-ABI
 * claim freezes it.)
 */
LpStatus lp_game_control_set_cursor_buttons(int32_t left_down,
                                            int32_t right_down);

/*
 * lp_game_control_sit_on_ground — ViewerSession.sitOnGround:
 * sits the avatar on the ground: one AgentUpdate carrying
 * SIT_ON_GROUND. The simulator latches the state transition
 * on receipt; the bit rides exactly one AgentUpdate (a lost
 * unreliable packet means the sit did not happen — the shell
 * retries). Returns LP_OK on success, LP_NOT_LINKED until
 * the export lands.
 * (counted name 8 of 17, PROPOSED-ONLY until the C-ABI
 * claim freezes it.)
 */
LpStatus lp_game_control_sit_on_ground(void);

/*
 * lp_game_control_stand_up — ViewerSession.standUp: stands
 * the avatar up: one AgentUpdate carrying STAND_UP — same
 * one-pulse rule as lp_game_control_sit_on_ground. Returns
 * LP_OK on success, LP_NOT_LINKED until the export lands.
 * (counted name 9 of 17, PROPOSED-ONLY until the C-ABI
 * claim freezes it.)
 */
LpStatus lp_game_control_stand_up(void);

/*
 * lp_game_control_request_sit_on_object —
 * ViewerSession.requestSitOnObject: asks to sit on a
 * specific object (AgentRequestSit, High 6, reliable):
 * AgentData + TargetObject (TargetID + Offset vec3).
 * `target_id` is the object's canonical UUID string;
 * `offset_xyz` is the sit offset from the object's position
 * (3 floats; NULL = 0, 0, 0). Returns LP_OK on success,
 * LP_NOT_LINKED until the export lands,
 * LP_INVALID_ARGUMENT for a NULL / non-canonical target id.
 * (counted name 10 of 17, PROPOSED-ONLY until the C-ABI
 * claim freezes it.)
 */
LpStatus lp_game_control_request_sit_on_object(
    const char* target_id, const float* offset_xyz);

/*
 * lp_game_control_server_state — the engine's latest wire
 * state (GameControlEngine.serverState): the mode, the
 * canonical axes/buttons (controller + keyboard summed,
 * clamped), and the semantic axes/buttons in the mode's
 * slot order. Fills `out` (mode AVATAR, all zeros, against
 * the stub) and returns LP_NOT_LINKED until the export
 * lands; LP_INVALID_ARGUMENT for a NULL out.
 * (counted name 11 of 17, PROPOSED-ONLY until the C-ABI
 * claim freezes it.)
 */
LpStatus lp_game_control_server_state(
    LpGameControlServerState* out);

/*
 * lp_game_control_actions — the engine's latest local-avatar
 * actions (GameControlEngine.lastActions): the
 * AGENT_CONTROL_* flags, the analog run state, the
 * turn/look amplitudes in [-1, 1], the cursor/zoom/scroll
 * amplitudes, the one-shot toggle bits, the held
 * mouse-button bits, and — Flycam mode only — the seven
 * flycam channels plus misc bits and the orbit modifier.
 * Fills `out` (all zeros against the stub) and returns
 * LP_NOT_LINKED until the export lands; LP_INVALID_ARGUMENT
 * for a NULL out.
 * (counted name 12 of 17, PROPOSED-ONLY until the C-ABI
 * claim freezes it.)
 */
LpStatus lp_game_control_actions(LpGameControlActions* out);

/*
 * lp_game_control_set_server_frame_rate —
 * GameControlEngine.setServerFrameRate: the server frame
 * rate the GameControlData send is throttled to. Clamps to
 * [1, 45] Hz; <= 0 restores the 45 Hz default. Returns
 * LP_OK on success, LP_NOT_LINKED until the export lands,
 * LP_INVALID_ARGUMENT for a NaN rate.
 * (counted name 13 of 17, PROPOSED-ONLY until the C-ABI
 * claim freezes it.)
 */
LpStatus lp_game_control_set_server_frame_rate(float fps);

/*
 * lp_game_control_set_send_to_server —
 * GameControlEngine.sendToServer: the "Send GameControl Data
 * to Server" preference (default true). When off, no
 * GameControlData is ever due (the deadline is left
 * untouched). Returns LP_OK on success, LP_NOT_LINKED until
 * the export lands, LP_INVALID_ARGUMENT for a value
 * outside 0/1.
 * (counted name 14 of 17, PROPOSED-ONLY until the C-ABI
 * claim freezes it.)
 */
LpStatus lp_game_control_set_send_to_server(int32_t enabled);

/*
 * lp_game_control_send_to_server — the current sendToServer
 * preference (1 on, 0 off), or -1 when the base is not
 * linked (no live flag to read). The stub always returns -1.
 * (counted name 15 of 17, PROPOSED-ONLY until the C-ABI
 * claim freezes it.)
 */
int32_t lp_game_control_send_to_server(void);

/*
 * lp_game_control_clear — GameControlEngine.clear: resets
 * the input state (disconnect) — input, keyboard, run
 * hysteresis, last actions, send schedule. The packet
 * sequence keeps running across regions, as in the viewer.
 * Returns LP_NOT_LINKED until the export lands (the stub
 * holds no engine state to clear).
 * (counted name 16 of 17, PROPOSED-ONLY until the C-ABI
 * claim freezes it.)
 */
LpStatus lp_game_control_clear(void);

/*
 * lp_game_control_next_packet — GameControlEngine.nextPacket:
 * the next GameControlData packet sequence number (U8,
 * wrapping after 255). Returns the number, or -1 when the
 * base is not linked (no engine sequence to read). The stub
 * always returns -1.
 * (counted name 17 of 17, PROPOSED-ONLY until the C-ABI
 * claim freezes it.)
 */
int32_t lp_game_control_next_packet(void);

/* ---- Rumble (Games extension, SHELL-LOCAL — NOT counted
 * names, NOT part of the base export. The Linux shell's
 * gamepad adapter implements these against the device
 * (evdev FF / SDL haptics — the Qt layer owns the choice);
 * the stub below implements them only so the harness
 * link-checks, returning LP_NOT_LINKED (no gamepad device
 * in this VM). The base export must NOT provide them. ---- */

/*
 * lp_game_control_rumble_trigger — fires one rumble pulse
 * for a game event (teleport, IM arrival, collision), when
 * that action's toggle is on. SHELL-LOCAL. Returns LP_OK
 * when the pulse was queued, LP_NOT_LINKED when no gamepad
 * device is present, LP_INVALID_ARGUMENT for an action
 * outside 0..2.
 */
LpStatus lp_game_control_rumble_trigger(int32_t action);

/*
 * lp_game_control_rumble_set_toggles — sets the per-action
 * rumble toggles (Games extension). SHELL-LOCAL. Returns
 * LP_OK on success, LP_NOT_LINKED when no gamepad device
 * is present (the shell keeps the toggles in its own XDG
 * settings regardless), LP_INVALID_ARGUMENT for a NULL
 * settings pointer or a toggle outside 0/1.
 */
LpStatus lp_game_control_rumble_set_toggles(
    const LpGameControlRumbleSettings* settings);

/*
 * lp_game_control_rumble_toggles — reads the per-action
 * rumble toggles. SHELL-LOCAL. Fills `out` (all OFF against
 * the stub — the shell default is opt-in) and returns
 * LP_NOT_LINKED when no gamepad device is present;
 * LP_INVALID_ARGUMENT for a NULL out.
 */
LpStatus lp_game_control_rumble_toggles(
    LpGameControlRumbleSettings* out);

/* Deliberately NOT declared: no GameControlData send
 * symbol (the session's maybeSendGameControlData is
 * private — the shell drives sends through feed/mode/
 * cursor verbs and the engine's resend schedule); no
 * poll-send symbol (same reason — the deadline is the
 * engine's, checked by the session before the gate); no
 * LEAP/camera symbol (turn/look amplitudes and flycam
 * channels ride on LpGameControlActions; bodyYaw is not
 * integrated from yaw amplitude, F55.4 — a U-61
 * follow-up); no mode auto-derive symbol (mode is
 * shell-set, F55.5); no LSL game_control event symbol
 * (server-side, no viewer code exists for it); no
 * GameControlInput High 32 send symbol (deprecated,
 * never sent); no per-axis-options setter symbol (the
 * shell passes calibrated axes through feed_input — the
 * options live in the engine, fed by the shell's own
 * settings file); no rumble strength/duration symbol
 * (unpinned — one brief pulse per trigger until a device
 * needs more). */


/* ---- Simplified / onboarding mode (U-56, design §14) ------------ */
/*
 * The CORE half of U-56, landed in linkpoint-base remote main
 * 116c08f4f (2026-11-30; claim 6490445d, record 5b37b2754; suite
 * 1028 -> 1043), pinned field-for-field against remote main
 * f251ca87 (ViewerMode.kt, 182 lines; Login.kt firstLogin;
 * ViewerSession.kt viewerMode verbs) — NOT from the stale local
 * base-seed clone. Scenegate precedent (survey session 297):
 * one `Mode` setting (simplified / extended) selecting a whole
 * alternate XUI tree at startup (llappviewer.cpp:832-836);
 * measured trim ~37% fewer menu calls (131 vs 208) with Build
 * and Communicate dropped entirely, though Advanced/Develop/
 * Admin remain. The XUI selection itself is shell-side; the
 * core contribution is this section: the mode enum, the
 * per-mode defaults bundle the shell consumes, and the
 * first-run flag with its clear-on-first-login transition.
 * The one core-side wire behaviour is the mode's draw
 * distance, which flows through the `agentUpdate` far value
 * (F297.6) — a flip re-sends an AgentUpdate at once (D56.6).
 *
 * Landing choices pinned in ~/workspace/linkpoint-u56/DESIGN.md:
 *   D56.1 Simplified draw distance = 64 m (CHOSEN, not a
 *         Scenegate fact: RenderFarClip is 256.0 in Scenegate
 *         AND the official viewer @ cf586871 — half the base's
 *         agentUpdate far default 128f, double the official
 *         auto-tune floor 32.0). Extended keeps 128f.
 *   D56.2 Mode parse fails OPEN to Extended: parse("simplified")
 *         -> Simplified, anything else (null/empty/unknown,
 *         case-insensitive, trimmed) -> Extended. The
 *         FRESH-INSTALL default is separate: no stored
 *         preference at all -> Simplified (Scenegate's default).
 *         Parse != default; both are pinned here.
 *   D56.3 First-run flag mirrors FirstLoginThisInstall: firstRun
 *         starts true on a fresh store; the session clears it
 *         after the first successful login (connect() completing).
 *         The mode stays Simplified until the user flips it —
 *         clearing first-run never changes the mode. Login
 *         first_login is a DIFFERENT flag (the grid's "first
 *         login ever for this account"); core reads it into
 *         LoginResult.firstLogin (nullable — absent when the grid
 *         doesn't send it; OpenSim does NOT send it) and
 *         surfaces it, but never conflates it with install
 *         first-run. first_login is per-login (reset on
 *         disconnect); mode + first-run survive disconnect/relog
 *         (per-account preference, like the U-51 blacklist).
 *   D56.4 Camera tuning is DATA, not a model: the defaults
 *         bundle carries Scenegate-faithful values (Simplified:
 *         FirstPersonAvatarVisible 1, CameraOffsetRearView
 *         (-2.0, 0, -0.4), CameraOffsetScale 1.3; Extended: 0,
 *         (-3.0, 0, 0.75), 1.0 — the official-viewer values).
 *         No camera model in core: the first-person DEFAULT
 *         camera mode itself is U-61's work (F297.4).
 *   D56.5 Persistence is shell-owned, core holds the format
 *         (U-51 blacklist precedent). Line format,
 *         `linkpoint-viewer-mode v1`: `mode=simplified`,
 *         `first_run=false`, `#` comments, unknown lines
 *         ignored. Parse of a corrupt file fails open (D56.2);
 *         an unparseable first_run value fails safe to true
 *         (show onboarding once, never skip it forever).
 *   D56.6 Mode change re-sends AgentUpdate immediately so the
 *         sim re-streams at the new distance at once (the 1 s
 *         loop would do it anyway, but immediate is correct
 *         and testable). Applies only when connected and the
 *         mode actually changed (applyViewerMode).
 *
 * Counted session verbs in this section: 7 — get, set, load,
 * text, far, clear_first_run, login_first_login (the freeze
 * moves 307 -> 314 standalone / 317 -> 324 standing order,
 * PROPOSED-ONLY until the C-ABI claim freezes it). The pure
 * helpers (parse, name, defaults, fresh, serialize, parse_state)
 * are NOT counted names.
 */

/* Simplified draw distance, metres (D56.1 — this chunk's
 * choice, not a Scenegate fact). */
#define LP_VIEWER_MODE_SIMPLIFIED_FAR_METERS 64.0f

/* Extended draw distance, metres — today's agentUpdate far
 * default, unchanged. */
#define LP_VIEWER_MODE_EXTENDED_FAR_METERS 128.0f

/* The per-account file's format header line. */
#define LP_VIEWER_MODE_FILE_HEADER "# linkpoint-viewer-mode v1"

/* The shell's per-account mode file, under the per-account
 * XDG directory (~/.config/linkpoint/<account>/). The shell
 * owns the file; core owns the format (D56.5). */
#define LP_VIEWER_MODE_FILE_NAME "viewer-mode"

/*
 * LpViewerMode — ViewerMode (ViewerMode.kt). Stored names are
 * the lowercase Scenegate values: "simplified" / "extended".
 */
typedef enum LpViewerMode {
    LP_VIEWER_MODE_SIMPLIFIED = 0,
    LP_VIEWER_MODE_EXTENDED = 1
} LpViewerMode;

/*
 * LpModeDefaults — ModeDefaults (ViewerMode.kt): the per-mode
 * defaults bundle the shell consumes.
 */
typedef struct LpModeDefaults {
    float draw_distance_meters; /* interest-list distance the
                                   sim streams against — flows
                                   through the agentUpdate far
                                   value (F297.6) */
    int first_person_avatar_visible; /* FirstPersonAvatarVisible:
                                        1 in Scenegate, 0 in the
                                        official viewer @ cf586871 */
    float camera_offset_rear_view[3]; /* CameraOffsetRearView:
                                         Scenegate (-2.0, 0, -0.4)
                                         vs official (-3.0, 0, 0.75) */
    float camera_offset_scale; /* CameraOffsetScale: 1.3 in
                                  Scenegate vs 1.0 official */
} LpModeDefaults;

/*
 * LpViewerModeState — ViewerModeState (ViewerMode.kt): the mode
 * store's state, the active mode plus the first-run flag.
 * Fresh default: Simplified, first_run true.
 */
typedef struct LpViewerModeState {
    LpViewerMode mode;
    int first_run; /* 1 until the first successful login clears
                      it (D56.3); clearing never changes mode */
} LpViewerModeState;

/*
 * lp_viewer_mode_parse — PURE (ViewerMode.parse). Fails OPEN
 * to Extended (D56.2): "simplified" (case-insensitive,
 * trimmed) is the only value that selects Simplified; anything
 * else — NULL, empty, unknown — is Extended, so a corrupt
 * stored value never silently strips features from a user who
 * had the full UI. This is the parse rule, NOT the
 * fresh-install default (see lp_viewer_mode_state_fresh).
 */
LpViewerMode lp_viewer_mode_parse(const char* value);

/*
 * lp_viewer_mode_name — PURE (ViewerMode.storedName). The
 * stored name: "simplified" / "extended" (Scenegate's values).
 * Returns a pointer to a static string; never NULL.
 */
const char* lp_viewer_mode_name(LpViewerMode mode);

/*
 * lp_viewer_mode_defaults — PURE (ViewerMode.defaults). Fills
 * `out` with the mode's defaults bundle (D56.1 + D56.4).
 * Returns 0 on success, 1 for a NULL out or an unknown mode
 * (out left untouched).
 */
int lp_viewer_mode_defaults(LpViewerMode mode, LpModeDefaults* out);

/*
 * lp_viewer_mode_state_fresh — PURE (ViewerModeState.fresh).
 * A fresh store: Simplified mode, first run pending. Fills
 * `out`; returns 0 on success, 1 for a NULL out.
 */
int lp_viewer_mode_state_fresh(LpViewerModeState* out);

/*
 * lp_viewer_mode_serialize — PURE (ViewerModeState.serialize).
 * Serializes the state to the shell's per-account file format
 * (D56.5):
 *   # linkpoint-viewer-mode v1
 *   mode=simplified
 *   first_run=false
 * Returns 0 on success, 1 for a NULL state/out, 2 if `out_len`
 * is too small to hold the text (out left untouched).
 */
int lp_viewer_mode_serialize(const LpViewerModeState* state,
                             char* out, size_t out_len);

/*
 * lp_viewer_mode_parse_state — PURE (ViewerModeState.parse).
 * Parses the per-account file format. Tolerant by design:
 * blank lines, `#` comments and unknown keys are ignored; an
 * unknown or MISSING `mode` line parses per
 * lp_viewer_mode_parse (fail-open to Extended); an
 * unparseable `first_run` value fails safe to true. A NULL
 * text parses as the fresh default (Simplified, first run
 * pending) — the shell passes NULL when no file exists.
 * Returns 0 on success, 1 for a NULL out.
 */
int lp_viewer_mode_parse_state(const char* text,
                               LpViewerModeState* out);

/*
 * lp_viewer_mode_get — session getter (ViewerSession.viewerMode).
 * Reads the session's current mode state. Fills `out` and
 * returns LP_OK on success; LP_NOT_LINKED when no session
 * exists (out filled with the fresh default — Simplified,
 * first run pending — so the shell can still show onboarding);
 * LP_INVALID_ARGUMENT for a NULL out.
 */
LpStatus lp_viewer_mode_get(LpViewerModeState* out);

/*
 * lp_viewer_mode_set — session verb (ViewerSession.setViewerMode).
 * Flips the mode. When connected and the mode actually
 * changed, an AgentUpdate goes out immediately at the new
 * mode's draw distance (D56.6); the shell persists the new
 * state with lp_viewer_mode_text. Changing mode never
 * touches the first-run flag. Returns LP_OK on success;
 * LP_NOT_LINKED when no session exists (the mode is still
 * recorded for the next login — the shell persists it);
 * LP_INVALID_ARGUMENT for an unknown mode value.
 */
LpStatus lp_viewer_mode_set(LpViewerMode mode);

/*
 * lp_viewer_mode_load — session verb (ViewerSession.loadViewerMode).
 * Loads the mode state from the shell's per-account file text
 * (D56.5). NULL means no stored preference (fresh install) —
 * the fresh default, Simplified with first run pending. A
 * stored text parses per lp_viewer_mode_parse_state (fail-open
 * to Extended on a corrupt file). Call before login; safe to
 * call while connected (the far update goes out, as in
 * lp_viewer_mode_set). Returns LP_OK on success;
 * LP_NOT_LINKED when no session exists (the state is still
 * recorded for the next login).
 */
LpStatus lp_viewer_mode_load(const char* text);

/*
 * lp_viewer_mode_text — session getter
 * (ViewerSession.viewerModeText). Serializes the current mode
 * state for the shell's per-account file. Returns LP_OK on
 * success; LP_NOT_LINKED when no session exists (out filled
 * with the fresh-default text so the shell can still write a
 * first-run file); LP_INVALID_ARGUMENT for a NULL out;
 * LP_INVALID_ARGUMENT also when `out_len` is too small.
 */
LpStatus lp_viewer_mode_text(char* out, size_t out_len);

/*
 * lp_viewer_mode_far — session getter (ViewerSession
 * drawDistanceMeters, the agentUpdate far flow, F297.6).
 * Returns, in `out`, the draw distance the active mode
 * streams at (64.0f Simplified / 128.0f Extended) — the far
 * value the next AgentUpdate carries. Returns LP_OK on
 * success; LP_NOT_LINKED when no session exists (out filled
 * with 64.0f, the fresh-install Simplified far);
 * LP_INVALID_ARGUMENT for a NULL out.
 * CAVEAT: ViewerSession.drawDistanceMeters() is
 * drawDistanceOverrideMeters ?: mode far — an active U-57
 * draw-distance override supersedes the mode's far in the
 * AgentUpdate. This verb reports the MODE's far; the shell
 * reads the override through the U-57 surface, not here.
 */
LpStatus lp_viewer_mode_far(float* out);

/*
 * lp_viewer_mode_clear_first_run — session verb (the
 * connect() transition, D56.3). Clears the install first-run
 * flag after the first successful login (mirrors
 * FirstLoginThisInstall semantics). The mode itself is
 * untouched — a new user stays Simplified until they flip
 * the preference. The shell persists the transition with
 * lp_viewer_mode_text. Idempotent: clearing an already-clear
 * flag is a no-op success. Returns LP_OK on success;
 * LP_NOT_LINKED when no session exists (nothing to clear —
 * the shell's file still says first_run=true and the next
 * login clears it); LP_INVALID_ARGUMENT is never returned.
 * NOTE: in the real session this transition happens inside
 * connect() itself; this verb exists for the shell's
 * first-login flow to drive explicitly (e.g. after the U-64
 * join flow completes a first login) and for the harness to
 * probe the transition without a live login.
 */
LpStatus lp_viewer_mode_clear_first_run(void);

/*
 * lp_login_first_login — session getter
 * (LoginResult.firstLogin via ViewerSession.loginFirstLogin).
 * The grid's `first_login` flag for the CURRENT login: 1 =
 * the grid says this is the account's first login ever,
 * 0 = the grid says it is not, -1 = unknown (the grid did
 * not send first_login — OpenSim does NOT send it, so the
 * flag surfaces as -1 there, exactly as designed; the parse
 * half rests on the base's LoginTest unit test, Boolean /
 * int / string forms). Per-login: reset to -1 on disconnect.
 * NEVER conflated with the install first-run flag
 * (LpViewerModeState.first_run): first_login is the grid's
 * account flag, first_run is the install's onboarding flag.
 * Returns 1 / 0 / -1; never an error code.
 */
int lp_login_first_login(void);

/* Deliberately NOT declared: no camera-model symbol (no camera
 * model in core — D56.4; the first-person DEFAULT camera mode
 * is U-61's work, F297.4; the shell applies the bundle's
 * camera tuning through its own U-61 camera surface); no
 * menu-trim / XUI symbol (the shell-side menu trim is Qt 6
 * consumption in docs/U56-SIMPLIFIED-MODE-PARAMETERS.md —
 * Scenegate's mechanism selects a whole alternate XUI tree at
 * startup, and there is no `setMenuMode` body to call,
 * O297.5); no restart symbol (whether a mode change needs a
 * restart is a shell decision — Scenegate: yes, at startup;
 * carried as the default in the parameters doc, not a base
 * verb); no settings-store symbol (the base has no settings
 * store — the per-account file is shell-owned, D56.5); no
 * draw-distance-override symbol here (the override lives on
 * the U-57 surface — this section reports the mode's far
 * only); no first-run setter symbol (the flag is cleared by
 * connect(), and only cleared, never set, by the session);
 * no mode auto-derive symbol (mode is shell-set, never
 * derived from sitting or any other state). */

/* ---- Render-others-as / avatar complexity (U-57, design §14) ------ */
/*
 * Contract for the base's U-57 render-others-as surface, CORE LANDED
 * in linkpoint-base remote main 484ee96d (Nov 30, 2026; verified an
 * ancestor of remote main f251ca87 — compare API: ahead 54, behind 0).
 * Source of truth (read-only; pinned field-for-field against remote
 * f251ca87 via the GitHub API + raw reads, NOT the stale local
 * base-seed clone):
 *   core/render/RenderMode.kt (521 lines) — RenderComplexityMode
 *     0/1/2, VisualMuteSettings 0/1/2, the FIVE Catznip
 *     RenderOthersModes, RenderDecision, JellyReason, RenderSettings
 *     + official defaults, isTooComplex / isTooSlow /
 *     isVisuallyMuted / computeTooSlow / shouldImpostor /
 *     updateImpostorRendering / decideRender / jellyColor /
 *     computeUpdatePeriod, RenderExceptions (`linkpoint-render-
 *     exceptions v1`), shouldNotifyRegion
 *   core/render/AvatarComplexity.kt (454 lines) — BODY_PART_COST 200,
 *     DEFAULT_MAX_ATTACHMENT_COMPLEXITY 1.0e6, animated-object
 *     15.0 / 1.5 per ktri, LlMesh.costData (header-only, LOD sizes
 *     -> estTris: max(size-384,16)/16, missing LOD inherits the
 *     next-higher), radiusWeightedTris, estTrisForStreamingCost,
 *     textureCost (alpha-grad 320), volumeRenderCost (weighted-mesh
 *     x1.2, light +500, media face +1500, particle partMaxAge term),
 *     attachmentCost (clamp [0, maxAttachmentComplexity]),
 *     bodyPartsCost, avatarComplexity
 *   core/render/AvatarComplexityGatherer.kt (233 lines) — gather /
 *     gatherAll / controlAvatarCost (already mirrored on Linux by
 *     lp_animesh_control_cost, cycle 2; see below)
 *   core/render/AvatarRenderInfo.kt (208 lines) — AvatarRenderInfo
 *     cap client + loop: GET every 15 s (SECS_BETWEEN_REGION_REQUEST,
 *     timeout 15 s, retries 0), POST every 60 s + 2 s per avatar
 *     (SECS_BETWEEN_REGION_REPORTS, timeout 30 s, retries 1); loop
 *     starts only when the cap is offered
 *   core/net/Caps.kt — WANTED += "AvatarRenderInfo" (27 names)
 *   core/scene/TextureEntry.kt — bump / shiny / hasMedia / texGen
 *     retained (material + media bytes feed the ARC face loop)
 *   core/scene/ObjectDecoder.kt + Objects.kt — 0x20 light extra
 *     param -> SimObject.hasLight (the volume light term)
 *   core/scene/ViewerSession.kt — renderSettings / renderExceptions /
 *     avatarComplexity / renderInfoRegion flows, setRenderSettings /
 *     setAvatarRenderSetting / clearAvatarRenderSetting /
 *     loadRenderExceptions / renderExceptionsText /
 *     setAvatarRenderTime / complexityFor /
 *     controlAvatarComplexityFor / reportedComplexityFor /
 *     recomputeAvatarComplexity / renderDecisionFor /
 *     renderInfoEntries; recompute on appearance/attachment change
 *     (D57.5 — the core has no frame clock, so no 200-frame rule)
 *   ~/workspace/linkpoint-u57/DESIGN.md — gaps F57.1-F57.10,
 *     decisions D57.1-D57.10 (read it; never decide an OPEN item)
 *   ~/workspace/linkpoint-design-work/NEW-VERSION-DESIGN.md §14 U-57
 *     (:3026-3104) — targeted 68/68; suite 1111, 28 known-flake
 *     failures (zero U-57); konanc linux_x64 clean; JVM live leg
 *     LIVE-LEG-OK (13 caps, no AvatarRenderInfo, zero render-info
 *     requests in 20 s)
 *
 * The five Catznip modes, pinned from RenderMode.kt — do NOT guess
 * a fifth, do NOT rename one: EVERYONE (default), IMPOSTERS,
 * SILHOUETTES, SELF_AND_EXCEPTIONS, ONLY_SELF.
 *
 * Already-declared session verbs this section REUSES (do NOT
 * redeclare): lp_animesh_complexity_for (cycle 2) IS
 * ViewerSession.complexityFor — the avatar-map getter with the
 * control-avatar-map fallback; lp_animesh_control_cost (cycle 2)
 * IS ViewerSession.controlAvatarComplexityFor. The U-57 getters
 * below are the NEW surface only.
 *
 * FREEZE DELTA (recorded, NOT decided here): +15 counted session
 * verbs (PROPOSED-ONLY — freeze 314 -> 329 standalone /
 * 324 -> 339 standing order). The pure helpers below carry NO
 * freeze count per this header's convention. All names are
 * PROPOSED-ONLY until the C-ABI claim freezes them.
 *
 * STATUS (Dec 2, 2026): same as every other surface — the base does
 * NOT yet export these symbols. These declarations are the TARGET
 * CONTRACT the base-side export must satisfy.
 */

/* Official defaults (official-settings-26.5.xml @ cf586871, via
 * RenderSettings.DEFAULT). RenderAvatarMaxComplexity 0 = DISABLED
 * (unlimited); over-limit avatars render as a solid-colour outline
 * (jelly). */
#define LP_RENDER_MAX_COMPLEXITY_DISABLED 0
#define LP_RENDER_MAX_NON_IMPOSTORS_DEFAULT 12
/* The # Non-impostors slider's maximum: at max the budget is
 * unlimited (sMaxNonImpostors = 0, sLimitNonImpostors = false). */
#define LP_RENDER_NON_IMPOSTORS_MAX_SLIDER 66
#define LP_RENDER_MAX_ART_MS 4.699f
#define LP_RENDER_AUTO_TUNE_IMPOSTOR_FAR_AWAY_DISTANCE 64.0f
#define LP_RENDER_LOD_FACTOR_DEFAULT 0.5f
#define LP_RENDER_PHYSICS_LOD_FACTOR_DEFAULT 1.0f
/* Per-attachment clamp ceiling default (MaxAttachmentComplexity). */
#define LP_RENDER_MAX_ATTACHMENT_COMPLEXITY_DEFAULT 1.0e6f
/* Attachment-surface-area mute gate; 0 disables the gate. */
#define LP_RENDER_AUTO_MUTE_SURFACE_AREA_LIMIT 1000.0f
/* Seconds to show own-complexity notices (0 = off; the viewer code
 * default is 20). */
#define LP_RENDER_SHOW_MY_COMPLEXITY_CHANGES 0
/* Seconds between over-limit pop-ups (complexityChangesPopUpDelay). */
#define LP_RENDER_COMPLEXITY_POPUP_DELAY 300
/* Chat range, the Catznip "nearby" distance. */
#define LP_RENDER_NEARBY_RANGE_METERS 20.0f
/* Region-notification change threshold (RENDER_ALLOWED_CHANGE_PCT). */
#define LP_RENDER_NOTIFY_CHANGE_PCT 0.1f

/* ARC calculator constants (AvatarComplexity.kt, official viewer
 * llvoavatar.cpp / llvovolume.cpp @ cf586871, verbatim). */
#define LP_RENDER_BODY_PART_COST 200
#define LP_RENDER_MIN_ATTACHMENT_COMPLEXITY 0.0f
#define LP_RENDER_LIGHT_COST 500
#define LP_RENDER_MEDIA_FACE_COST 1500
#define LP_RENDER_ANIMATED_OBJECT_BASE_COST 15.0f
#define LP_RENDER_ANIMATED_OBJECT_COST_PER_KTRI 1.5f
/* MeshCostData.fromLodSizes: MeshMetaDataDiscount 384,
 * MeshMinimumByteSize 16, MeshBytesPerTriangle 16. */
#define LP_RENDER_MESH_META_DATA_DISCOUNT 384
#define LP_RENDER_MESH_MINIMUM_BYTE_SIZE 16
#define LP_RENDER_MESH_BYTES_PER_TRIANGLE 16
/* getEstTrisForStreamingCost floor. */
#define LP_RENDER_STREAMING_TRI_FLOOR 64.0f
/* getTextureCost: the two alpha-gradient textures hardcode 320. */
#define LP_RENDER_ALPHA_GRAD_TEXTURE_COST 320
/* textureCost for an unknown (0x0) texture. */
#define LP_RENDER_TEXTURE_COST_UNKNOWN 256
/* Jelly grey (grey4 = 0.3) and the simple-imposter white. */
#define LP_RENDER_JELLY_GREY 0.3f
#define LP_RENDER_JELLY_WHITE 1.0f
/* Colourised jelly alpha scale (COLORIZE_JELLYDOLLS path). */
#define LP_RENDER_JELLY_COLORIZE_ALPHA 0.28f
/* Particle term cap (getRenderCost: min(raw, 2048)). */
#define LP_RENDER_PARTICLE_COUNT_MAX 2048

/* AvatarRenderInfo loop constants (AvatarRenderInfoClient). */
#define LP_RENDER_INFO_GET_INTERVAL_SECS 15L
#define LP_RENDER_INFO_POST_INTERVAL_SECS 60L
#define LP_RENDER_INFO_POST_PER_AVATAR_SECS 2L
#define LP_RENDER_INFO_GET_TIMEOUT_MS 15000
#define LP_RENDER_INFO_POST_TIMEOUT_MS 30000
/* LLSD stores signed integers only; POST weights clamp here. */
#define LP_RENDER_INFO_WEIGHT_MAX 2147483647L
/* The exceptions file header (RenderExceptions.serialize). */
#define LP_RENDER_EXCEPTIONS_FILE_HEADER "# linkpoint-render-exceptions v1"
/* The two alpha-gradient texture ids (indra_constants.cpp). */
#define LP_IMG_ALPHA_GRAD_ID "e97cf410-8e61-7005-ec06-629eba4cd1fb"
#define LP_IMG_ALPHA_GRAD_2D_ID "38b86f85-2575-52a9-a531-23108d8da837"
#define LP_IMG_INVISIBLE_ID "3a367d1c-bef1-6d43-7595-e88c1e3aadb3"

/* RenderAvatarComplexityMode (llvoavatar.h:509). */
typedef enum LpRenderComplexityMode {
    LP_RENDER_COMPLEXITY_LIMIT_BY_COMPLEXITY = 0,
    LP_RENDER_COMPLEXITY_ALWAYS_SHOW_FRIENDS = 1,
    LP_RENDER_COMPLEXITY_ONLY_SHOW_FRIENDS = 2
} LpRenderComplexityMode;

/* Per-avatar VisualMuteSettings (llvoavatar.h:521). */
typedef enum LpVisualMuteSetting {
    LP_VISUAL_MUTE_NORMALLY = 0,
    LP_VISUAL_MUTE_DO_NOT_RENDER = 1,
    LP_VISUAL_MUTE_ALWAYS_RENDER = 2
} LpVisualMuteSetting;

/* Catznip R12.1's Render-Others-As modes (Quick Preferences
 * "Render" dropdown). ALL FIVE, in the base's order. */
typedef enum LpRenderOthersMode {
    LP_RENDER_OTHERS_EVERYONE = 0,
    LP_RENDER_OTHERS_IMPOSTERS = 1,
    LP_RENDER_OTHERS_SILHOUETTES = 2,
    LP_RENDER_OTHERS_SELF_AND_EXCEPTIONS = 3,
    LP_RENDER_OTHERS_ONLY_SELF = 4
} LpRenderOthersMode;

/* The four outcomes the shell draws. */
typedef enum LpRenderDecision {
    LP_RENDER_DECISION_FULL = 0,
    LP_RENDER_DECISION_IMPOSTER = 1,
    LP_RENDER_DECISION_SILHOUETTE = 2,
    LP_RENDER_DECISION_HIDDEN = 3
} LpRenderDecision;

/* The reason a jellydoll is tinted jellyColor's colour. */
typedef enum LpJellyReason {
    LP_JELLY_DO_NOT_RENDER = 0,
    LP_JELLY_MUTE_LIST = 1,
    LP_JELLY_TOO_COMPLEX = 2,
    LP_JELLY_TOO_SLOW = 3,
    LP_JELLY_SIMPLE_IMPOSTER = 4
} LpJellyReason;

/* The outcome of one AvatarRenderInfo POST attempt. */
typedef enum LpRenderInfoPostResult {
    LP_RENDER_INFO_POST_SENT = 0,
    LP_RENDER_INFO_POST_NOTHING_TO_REPORT = 1,
    LP_RENDER_INFO_POST_FAILED = 2
} LpRenderInfoPostResult;

/* RenderSettings — mirrors core/render/RenderMode.kt exactly,
 * including the official defaults. The session holds the bundle
 * in a flow; the shell persists it (D57.9 — there is no settings
 * store in the base yet). */
typedef struct LpRenderSettings {
    int32_t complexity_mode;      /* LpRenderComplexityMode; 0 */
    int32_t max_complexity;       /* 0 = disabled (unlimited) */
    int32_t max_non_impostors;    /* 12 */
    float max_art_ms;             /* 4.699 */
    int32_t friends_only;         /* RenderAvatarFriendsOnly */
    float lod_factor;             /* 0.5 (shell LOD; carried as data) */
    float physics_lod_factor;     /* 1.0 (shell LOD; carried as data) */
    int32_t auto_tune_impostor_by_dist; /* 0 (opt-in in the viewer) */
    float auto_tune_impostor_far_away_distance; /* 64.0 */
    int32_t allow_self_impostor;  /* 0 */
    float max_attachment_complexity; /* 1.0e6 */
    float auto_mute_surface_area_limit; /* 1000.0; 0 disables */
    int32_t show_my_complexity_changes; /* 0 = off */
    int32_t complexity_changes_pop_up_delay; /* 300 */
    int32_t colorize_jellydolls;  /* 0 — official build behaviour */
    int32_t friends_always_full;  /* 1 — D57.4, core default ON */
    int32_t nearby_exceptions;    /* 0 — opt-in in Catznip's UI */
    float nearby_range_meters;    /* 20.0 (chat range) */
    int32_t others_mode;          /* LpRenderOthersMode; EVERYONE */
} LpRenderSettings;

/* Everything decideRender needs about one avatar. */
typedef struct LpRenderDecisionInputs {
    int32_t is_self;
    int32_t setting;              /* LpVisualMuteSetting */
    int32_t is_muted;             /* on the mute list (blocked) */
    int32_t is_friend;
    int32_t is_exception;         /* friend / nearby / individual */
    int32_t is_control_avatar;    /* animesh control avatar (U-58) */
    int64_t complexity;           /* the avatar's ARC total */
    float attachment_surface_area; /* 0 until the core computes it */
    int32_t too_slow;             /* the mTooSlow flag from the ART feed */
} LpRenderDecisionInputs;

/* The region's reporting-limit / over-limit counts from one GET. */
typedef struct LpRenderInfoRegionReport {
    int32_t reporting_limit;
    int32_t overlimit;
} LpRenderInfoRegionReport;

/* One avatar's entry in the AvatarRenderInfo POST body. */
typedef struct LpRenderInfoEntry {
    char agent_id[37];            /* canonical UUID string */
    int64_t weight;               /* clamped to S32_MAX on the wire */
    int32_t too_complex;          /* 1 = over the limit */
} LpRenderInfoEntry;

/* One per-avatar render-setting exception (file line:
 * "<uuid> <setting-value>"). */
typedef struct LpRenderExceptionEntry {
    char agent_id[37];            /* canonical UUID string */
    int32_t setting;              /* LpVisualMuteSetting (never 0 here) */
} LpRenderExceptionEntry;

/*
 * lp_render_settings_defaults — PURE (RenderSettings.DEFAULT).
 * Fills `out` with the official viewer defaults above. Returns 0
 * on success, non-zero (LP_INVALID_ARGUMENT) on a NULL out.
 */
int lp_render_settings_defaults(LpRenderSettings* out);

/*
 * lp_render_is_too_complex — PURE (LLVOAvatar::isTooComplex,
 * verbatim): self, friends when the mode is > 0, and always-render
 * avatars are never too complex; mode 2 mutes every non-friend
 * outright (control avatars excepted); otherwise the limit is the
 * complexity cap or the attachment-area gate — and when the cap is
 * unlimited (0) the area gate is disregarded too. Returns 1 / 0.
 */
int lp_render_is_too_complex(const LpRenderDecisionInputs* inputs,
                             const LpRenderSettings* settings);

/*
 * lp_render_is_too_slow — PURE (LLVOAvatar::isTooSlow, verbatim,
 * over the mTooSlow flag): control avatars read the flag directly;
 * friends when the mode is > 0 and always-render avatars are never
 * too slow; mode 2 and RenderAvatarFriendsOnly make every non-friend
 * too slow. Returns 1 / 0.
 */
int lp_render_is_too_slow(const LpRenderDecisionInputs* inputs,
                          const LpRenderSettings* settings);

/*
 * lp_render_is_visually_muted — PURE (LLVOAvatar::isVisuallyMuted,
 * verbatim): self (unless allowSelfImpostor) and always-render are
 * never muted; do-not-render and the mute list always are; control
 * avatars read only the too-slow rule, everyone else too-complex
 * or too-slow. Returns 1 / 0.
 */
int lp_render_is_visually_muted(const LpRenderDecisionInputs* inputs,
                                const LpRenderSettings* settings);

/*
 * lp_render_compute_too_slow — PURE (LLVOAvatar::updateTooSlow,
 * verbatim, from the shell's per-avatar GPU render-time feed in ms
 * — O298.4, only the shell's renderer can supply it): fills
 * `too_slow` and `too_slow_without_shadows` (the shadow flag
 * assumes shadow rendering doubles render time). D57.7: the
 * viewer's shadow flag is sticky within a slow episode; the core
 * recomputes it from the current render time — the two agree
 * whenever the avatar is slow. `ignore_tune` is the autotune
 * bookkeeping (default 0). Returns 0 on success, non-zero on a
 * NULL argument.
 */
int lp_render_compute_too_slow(float gpu_render_time_ms,
                               const LpRenderSettings* settings,
                               const LpRenderDecisionInputs* inputs,
                               int32_t ignore_tune,
                               int32_t* too_slow,
                               int32_t* too_slow_without_shadows);

/*
 * lp_render_should_impostor — PURE (LLVOAvatar::shouldImpostor
 * (rank_factor), verbatim): self never; visually muted always;
 * otherwise the visibility rank against the non-impostor budget
 * scaled by rank_factor. Returns 1 / 0.
 */
int lp_render_should_impostor(const LpRenderDecisionInputs* inputs,
                              const LpRenderSettings* settings,
                              int32_t visibility_rank,
                              float rank_factor);

/*
 * lp_render_update_impostor_rendering — PURE
 * (LLVOAvatar::updateImpostorRendering): the slider value becomes
 * the non-impostor budget; the slider at max (66) means unlimited.
 * Fills `budget` and `limited` (1 = limited, 0 = unlimited).
 * Returns 0 on success, non-zero on a NULL argument.
 */
int lp_render_update_impostor_rendering(int32_t max_non_impostors,
                                        int32_t* budget,
                                        int32_t* limited);

/*
 * lp_render_decide — PURE (decideRender: getOverallAppearance's
 * priority layered with the Catznip mode switch and the
 * imposter-count rule). D57.1: a per-avatar setting beats the mode
 * switch (DO_NOT_RENDER still yields a silhouette in IMPOSTERS
 * mode, ALWAYS_RENDER still yields full in SILHOUETTES mode); the
 * mute list beats everything (a blocked avatar is never
 * resurrected as an imposter). D57.2: ONLY_SELF is absolute for
 * non-self avatars, but control avatars are exempt from both
 * hiding modes (SELF_AND_EXCEPTIONS, ONLY_SELF) — RenderAvatar-
 * FriendsOnly does not affect animeshes, nor self. visibility_rank
 * is shell-supplied (self = 1; visible avatars 2, 3, 4... in
 * instance order; invisible avatars maxNonImpostors x 5 — F57.8,
 * the core's camera model carries no visibility rank).
 * Returns the LpRenderDecision value, or -1 on a NULL argument.
 */
int lp_render_decide(const LpRenderDecisionInputs* inputs,
                     const LpRenderSettings* settings,
                     int32_t visibility_rank);

/*
 * lp_render_jelly_color — PURE (LLVOAvatar::calcMutedAVColor,
 * verbatim): fills rgb[3] with 0..1 floats. DO_NOT_RENDER and
 * MUTE_LIST are grey4 (0.3); SIMPLE_IMPOSTER is white (1.0);
 * TOO_COMPLEX / TOO_SLOW are grey4 unless `colorize` is set, in
 * which case the UUID's first byte picks a spectrum colour
 * (COLORIZE_JELLYDOLLS — off in the official build; D57.8, the
 * core defaults colorizeJellydolls false). The shell's jelly
 * material owns the alpha (1, except the colourised path's 0.28
 * scale, which is already folded into the returned RGB).
 * Returns 0 on success, non-zero on a NULL argument / bad UUID.
 */
int lp_render_jelly_color(const char* avatar_id,
                          LpJellyReason reason,
                          int32_t colorize,
                          float rgb[3]);

/*
 * lp_render_compute_update_period — PURE
 * (LLVOAvatar::computeUpdatePeriod, verbatim): the imposter
 * refresh period in frames. half_extents_diagonal is half the
 * diagonal of the avatar's spatial extents; distance_to_camera is
 * the drawable's distance to the camera; rezzed_status <= 0 is a
 * cloud avatar. The viewer notes (Oct 2020) these rates may never
 * have had effect (mNeedsImpostorUpdate was not set in
 * updateCharacter) — the core implements the function as written
 * and leaves the scheduling to the shell. Returns the period
 * (1 / 32 / 48 / 64), or -1 on a NULL argument.
 */
int lp_render_compute_update_period(const LpRenderDecisionInputs* inputs,
                                    const LpRenderSettings* settings,
                                    int32_t visibility_rank,
                                    float distance_to_camera,
                                    float half_extents_diagonal,
                                    int32_t rezzed_status,
                                    int32_t is_visible,
                                    int32_t is_ui_avatar,
                                    int32_t needs_anim_update);

/*
 * lp_render_should_notify_region — PURE
 * (LLAvatarRenderNotifier::updateNotificationRegion, the "did it
 * change enough" half): the "N% of avatars can't see you fully"
 * notice shows on a significant change (> 10% in reporting or
 * over-limit counts) or a drop to/from zero. The 300 s pop-up
 * delay itself is shell-side timing (D57.10 — the shell keeps its
 * own last-shown values). Returns 1 / 0.
 */
int lp_render_should_notify_region(int32_t reporting,
                                   int32_t overlimit,
                                   int32_t previous_reporting,
                                   int32_t previous_overlimit);

/*
 * lp_render_exceptions_parse — PURE (RenderExceptions.parse):
 * fail-open parse of the `linkpoint-render-exceptions v1` text
 * form. Unknown lines, bad UUIDs and bad setting values are
 * dropped, never fatal; a NORMALLY (0) line removes the entry.
 * Fills `out` (capacity entries) and `count_out`; returns 0 on
 * success, non-zero on a NULL argument. NULL text parses as empty.
 */
int lp_render_exceptions_parse(const char* text,
                               LpRenderExceptionEntry* out,
                               size_t capacity,
                               size_t* count_out);

/*
 * lp_render_exceptions_serialize — PURE
 * (RenderExceptions.serialize): writes the header line plus one
 * "<uuid> <setting>" line per entry, entries sorted by UUID
 * string. Returns 0 on success, non-zero when the buffer is too
 * small or an argument is NULL.
 */
int lp_render_exceptions_serialize(const LpRenderExceptionEntry* entries,
                                   size_t count,
                                   char* out,
                                   size_t out_len);

/*
 * lp_render_exceptions_setting_for — PURE
 * (RenderExceptions.settingFor): the setting for one avatar id in
 * an in-memory exception list, or LP_VISUAL_MUTE_NORMALLY when
 * absent. Returns the LpVisualMuteSetting value, or NORMALLY on a
 * NULL argument.
 */
int lp_render_exceptions_setting_for(const LpRenderExceptionEntry* entries,
                                     size_t count,
                                     const char* avatar_id);

/*
 * lp_render_texture_cost — PURE (LLVOVolume::getTextureCost,
 * verbatim): the ARC cost of one texture. The two alpha-gradient
 * textures hardcode 320; otherwise 256 + 16 * (height/128 +
 * width/128) with the base's float truncation. Unknown dimensions
 * are passed as 0, which prices at 256. Returns the cost, or -1
 * on a NULL id.
 */
int lp_render_texture_cost(const char* texture_id,
                           int32_t width,
                           int32_t height);

/*
 * lp_render_body_parts_cost — PURE
 * (LLVOAvatar::calculateBodyPartsComplexity, verbatim): 200 per
 * defined baked slot (the eleven BAKED_NUM_INDICES channels). The
 * caller passes its filtered set: `defined_slots` counts defined
 * baked slots EXCLUDING the skirt channel, `skirt_defined` is 1
 * when the skirt baked texture is defined, `wearing_skirt` is 1
 * when a skirt wearable is worn (D57.6 — proxied by the skirt
 * local texture being defined). The skirt slot counts only when
 * both are set. Returns the cost (>= 0), or -1 on a negative
 * argument.
 */
int lp_render_body_parts_cost(int32_t defined_slots,
                              int32_t skirt_defined,
                              int32_t wearing_skirt);

/*
 * lp_render_avatar_complexity — PURE (avatarComplexity): the avatar
 * total — body parts + each attachment's clamped cost + the
 * control-avatar component (0 until U-58 animesh lands in the
 * session's gather; the gatherer supplies it). `attachments`
 * holds the per-attachment clamped costs; NULL with count 0 is
 * the no-attachment case. Returns the total (>= 0), or -1 on a
 * NULL attachments pointer with a non-zero count.
 */
int64_t lp_render_avatar_complexity(int32_t body_parts,
                                    const int32_t* attachments,
                                    size_t attachment_count,
                                    int32_t control_avatar);

/*
 * lp_render_mesh_cost_tris — PURE (MeshCostData.fromLodSizes):
 * the mesh's estimated triangle counts per LOD from its LLSD
 * header byte sizes, index order [lowest, low, mid, high]. A
 * missing LOD inherits the next-higher LOD's size; each count is
 * max(size - 384, 16) / 16. Fills `tris_out[4]`; returns 1 when
 * cost data exists, 0 when the header has no usable high LOD
 * (size 0 — the caller's "no cost data" case: the volume formula
 * prices at the 4-triangle fallback, or at 0 for a mesh sculpt
 * with no mesh size), -1 on a NULL argument.
 */
int lp_render_mesh_cost_tris(const int32_t lod_sizes[4],
                             float tris_out[4]);

/*
 * lp_render_mesh_radius_weighted_tris — PURE
 * (MeshCostData.radiusWeightedTris, verbatim): the
 * radius-weighted triangle count for a mesh at `radius`
 * (0.5 * |scale|). `tris` is the [lowest, low, mid, high] array
 * from lp_render_mesh_cost_tris. Returns the count, or -1.0f on
 * a NULL argument.
 */
float lp_render_mesh_radius_weighted_tris(const float tris[4],
                                          float radius);

/*
 * lp_render_mesh_est_tris_streaming — PURE
 * (MeshCostData.getEstTrisForStreamingCost, verbatim): the
 * streaming-cost triangle estimate — the high LOD plus the
 * excess of each lower LOD over half the next-higher (floored
 * at 64). Returns the count, or -1.0f on a NULL argument.
 */
float lp_render_mesh_est_tris_streaming(const float tris[4]);

/*
 * lp_render_get_settings — session getter
 * (ViewerSession.renderSettings). Returns LP_OK and fills `out`;
 * LP_NOT_LINKED when no session exists (the stub echoes the
 * viewer defaults); LP_INVALID_ARGUMENT on a NULL out.
 */
LpStatus lp_render_get_settings(LpRenderSettings* out);

/*
 * lp_render_set_settings — session verb
 * (ViewerSession.setRenderSettings). Replaces the render settings
 * (the shell persists them; the core owns the shape and the
 * defaults). Returns LP_OK on success; LP_NOT_LINKED when no
 * session exists; LP_INVALID_ARGUMENT on a NULL settings.
 */
LpStatus lp_render_set_settings(const LpRenderSettings* settings);

/*
 * lp_render_set_avatar_setting — session verb
 * (ViewerSession.setAvatarRenderSetting). Sets one avatar's
 * per-avatar render setting (DO_NOT_RENDER / ALWAYS_RENDER;
 * NORMALLY clears it — same as lp_render_clear_avatar_setting).
 * Returns LP_OK on success; LP_NOT_LINKED when no session
 * exists; LP_INVALID_ARGUMENT on a NULL id.
 */
LpStatus lp_render_set_avatar_setting(const char* avatar_id,
                                      LpVisualMuteSetting setting);

/*
 * lp_render_clear_avatar_setting — session verb
 * (ViewerSession.clearAvatarRenderSetting). Clears one avatar's
 * per-avatar render setting. Returns LP_OK on success;
 * LP_NOT_LINKED when no session exists; LP_INVALID_ARGUMENT on
 * a NULL id.
 */
LpStatus lp_render_clear_avatar_setting(const char* avatar_id);

/*
 * lp_render_load_exceptions — session verb
 * (ViewerSession.loadRenderExceptions). Loads the per-avatar
 * render settings from the shell's per-account file text (NULL /
 * blank = none). The shell owns the file; the core owns the
 * format. Returns LP_OK on success; LP_NOT_LINKED when no
 * session exists; LP_INVALID_ARGUMENT is never returned (NULL
 * text is a valid empty load).
 */
LpStatus lp_render_load_exceptions(const char* text);

/*
 * lp_render_exceptions_text — session getter
 * (ViewerSession.renderExceptionsText). Serializes the current
 * per-avatar render settings as the shell's per-account file
 * text. Returns LP_OK on success; LP_NOT_LINKED when no session
 * exists (the stub echoes the empty form — header line only);
 * LP_INVALID_ARGUMENT on a NULL out / too-small buffer.
 */
LpStatus lp_render_exceptions_text(char* out, size_t out_len);

/*
 * lp_render_set_avatar_render_time — session verb
 * (ViewerSession.setAvatarRenderTime). Feeds one avatar's GPU
 * render time in ms from the shell's renderer (O298.4 — the ART
 * feed; F57.9 — shell-side profiling only). The feed drives the
 * too-slow half of the render decision. Negative `ms` clears
 * the feed for that avatar (the base takes null). Returns LP_OK
 * on success; LP_NOT_LINKED when no session exists;
 * LP_INVALID_ARGUMENT on a NULL id.
 */
LpStatus lp_render_set_avatar_render_time(const char* avatar_id,
                                          float ms);

/*
 * lp_render_recompute_avatar_complexity — session verb
 * (ViewerSession.recomputeAvatarComplexity). Recomputes every
 * avatar's ARC total from the scene + appearance stores.
 * Triggered on appearance/attachment change (D57.5 — the core
 * has no frame clock, so the viewer's 200-frame rule is
 * event-driven here instead). Returns LP_OK on success;
 * LP_NOT_LINKED when no session exists.
 */
LpStatus lp_render_recompute_avatar_complexity(void);

/*
 * lp_render_decision_for — session getter
 * (ViewerSession.renderDecisionFor). The pure render decision
 * for one avatar at a shell-supplied visibility rank (self = 1;
 * visible avatars 2, 3, 4... in instance order; invisible
 * avatars maxNonImpostors x 5). Returns the LpRenderDecision
 * value, or -1 when the avatar is unknown / base not linked.
 * The per-avatar ARC total behind it reads through
 * lp_animesh_complexity_for (cycle 2 — ViewerSession.
 * complexityFor, avatar map falling back to the control-avatar
 * map); the reported complexity behind the region notification
 * reads through lp_render_reported_complexity_for below.
 */
int lp_render_decision_for(const char* avatar_id,
                           int32_t visibility_rank);

/*
 * lp_render_reported_complexity_for — session getter
 * (ViewerSession.reportedComplexityFor). The region's reported
 * complexity for this avatar (AvatarRenderInfo GET), or -1 when
 * the region has not reported it / base not linked.
 */
int lp_render_reported_complexity_for(const char* avatar_id);

/*
 * lp_render_info_region_report — session getter
 * (ViewerSession.renderInfoRegion). The region's reporting-limit
 * / over-limit counts from the latest AvatarRenderInfo GET, when
 * the region reports them. Returns 0 and fills `out` on success;
 * 1 when no report has arrived yet / base not linked (out is
 * zeroed); -1 on a NULL out.
 */
int lp_render_info_region_report(LpRenderInfoRegionReport* out);

/*
 * lp_render_info_entries_count — session getter
 * (ViewerSession.renderInfoEntries). The number of POST-eligible
 * avatars for this region (D57.3 — presence in the complexity
 * map is the eligibility proxy: not dead, not a control avatar,
 * rezzed status >= 2, same region, weight > 0). Returns the
 * count (>= 0), or -1 when base not linked. Nothing is posted
 * when the count is 0 (the viewer's early return).
 */
int lp_render_info_entries_count(void);

/*
 * lp_render_info_entry_at — session getter
 * (ViewerSession.renderInfoEntries, indexed). Fills `out` with
 * the POST entry at `index` (agent id, weight, tooComplex flag;
 * weights clamp to S32_MAX on the wire). Returns 0 on success,
 * non-zero when the index is out of range / base not linked.
 */
int lp_render_info_entry_at(int32_t index, LpRenderInfoEntry* out);

/*
 * lp_render_info_loop_running — session getter (the
 * AvatarRenderInfoLoop's state). 1 when the GET/POST loop is
 * running — i.e. the region offered the AvatarRenderInfo cap
 * (Caps.WANTED entry 27) and the session started the loop;
 * 0 when the cap was not offered / the loop is stopped / base
 * not linked. OpenSim 0.9.3.0 has no AvatarRenderInfo string in
 * its binaries (survey F298.4), so the loop cannot be proven on
 * the local grid; live proof needs a real SL region.
 */
int lp_render_info_loop_running(void);

/*
 * lp_render_draw_distance_meters — session getter
 * (ViewerSession.drawDistanceMeters). The effective draw distance
 * in metres: the `dd` override, else the viewer-mode default
 * (U-56's far: 64 m Simplified / 128 m Extended). The override
 * is set by U-65's `dd` (ViewerSession.setDrawDistance, clamped
 * 16..1024 m) and supersedes the mode far in the AgentUpdate;
 * this verb only READS the effective value. Returns the metres
 * (>= 0), or -1.0f when base not linked (the stub echoes the
 * fresh-install Simplified far, 64.0f — the same echo rule as
 * lp_viewer_mode_far).
 */
float lp_render_draw_distance_meters(void);

/* Deliberately NOT declared: no imposter-billboard draw symbol
 * (the shell owns the billboard; the core only decides), no jelly
 * tint symbol (the shell's jelly material owns its tint from
 * lp_render_jelly_color), no texture-download-suppression symbol
 * (Catznip silhouettes prevent avatar texture downloads — shell
 * render-loop policy, no base call), no warning-bar symbol (the
 * "Not Everyone Is Rendered Fully" bar is Qt 6 consumption in
 * docs/U57-RENDER-OTHERS-PARAMETERS.md), no exceptions-floater
 * symbol (Qt 6 consumption), no ART-feed reader beyond
 * lp_render_set_avatar_render_time (the feed is shell-side
 * profiling only, F57.9), no visibility-rank symbol (the rank is
 * shell-supplied to lp_render_decide — F57.8, the core's camera
 * model carries no rank), no region-notification pop-up symbol
 * (the 300 s delay and the "did it change enough" call are
 * shell-side via lp_render_should_notify_region — D57.10), no
 * own-complexity-notice symbol (shell-side), no volumeRenderCost /
 * attachmentCost / hudAttachmentCost symbol (the gatherer computes
 * them base-internally; the shell's observable ends are
 * lp_animesh_complexity_for and lp_render_decision_for), no
 * LlMesh.costData symbol (header-only cost data stays base-side;
 * the shell's observable end is lp_render_mesh_cost_tris), no
 * gatherer symbol (gather / gatherAll / controlAvatarCost are
 * base-internal; the session verbs above are the shell's ends),
 * no AvatarRenderInfo transport symbol (the GET/POST loop is
 * base-internal once the cap is offered; the shell's observable
 * ends are lp_render_info_* above), no draw-distance SETTER
 * (U-65's `dd` — ViewerSession.setDrawDistance — owns it), no
 * Filament / renderer implementation symbol, no interpreter. */


/* ---- Per-face media / ObjectMedia (Phase 5, design §6) --------------- */
/*
 * Contract for the base's Phase 5 ObjectMedia producer surface, LANDED
 * on Linkpoint-Android remote main c36b5ac6 (sessions 265/266,
 * COMPLETE ~05:20 CST Dec 2, 2026; local a7c818b, tree 373eb9e0).
 * Source of truth (pinned field-for-field against the landed commit,
 * local ~/workspace/linkpoint-android @ a7c818b — NOT the stale local
 * base-seed clone):
 *   core/scene/ObjectMedia.kt — MediaEntry, MediaVersion,
 *     ObjectMedia (parseMediaVersion / isNewerVersion / parseEntry /
 *     parseResponse / mediaTextureIdsFor / requestPayload)
 *   core/scene/Objects.kt:99 — SimObject.mediaVersion (the
 *     ObjectUpdate MediaURL `x-mv:` version string) and
 *     SimObject.mediaTextureIds (per-face media texture ids)
 *   core/scene/ObjectDecoder.kt:88,149-150,180 — full + compressed
 *     capture of the MediaURL string (0x200 flag); empty -> null
 *   core/net/Caps.kt:12 — WANTED += "ObjectMedia"
 *   core/scene/SceneStore.kt:52,90 — applyObjectMedia +
 *     applyMediaTo + pending cache (applied on Full arrival only
 *     when the version matches)
 *   core/ViewerSession.kt:54,57,203-247 — checkObjectMedia /
 *     fetchObjectMedia (cap 8/batch, 30 s failure cooldown,
 *     cleared on region change), lastFetchedMediaVersion
 *   core/src/test/.../ObjectMediaTest.kt — 13/13 (the s265 plan
 *     said 14; 13 landed, no missing coverage identified)
 *
 * THE SPEC FACT (pinned cf58687, design §6): there is NO ObjectMedia
 * UDP message. ObjectMedia is an HTTP capability
 * (`LLObjectMediaDataClient`): the simulator announces a new media
 * version in the ObjectUpdate MediaURL field — the string
 * `x-mv:<10-digit version>/<update uuid>` — and the viewer pulls
 * the cap, POSTing `{object_id, media_version}` (LLSD-XML) and
 * receiving `{object_media_data: [LLMediaEntry, ...],
 * media_version}`. One entry per face, in texture-index order; a
 * null entry means that face has no media. OpenSim's MoapModule
 * serves the same cap.
 *
 * A MediaEntry mirrors LLMediaEntry (llmediaentry.cpp:36-54 keys).
 * There is NO MediaType field on it (that exists only in parcel
 * media), and the media texture id is NOT server-supplied:
 * LLMediaEntry::getMediaID lazily generates a viewer-local random
 * UUID, used as the key for the media texture the plugin writes
 * frames into. The trunk generates that id once per (object, face)
 * and keeps it stable across re-fetches
 * (ObjectMedia.mediaTextureIdsFor).
 *
 * The viewer's application rule (LLVOVolume::updateObjectMediaData):
 * apply a fetched version only when it is strictly newer than the
 * last one fetched. An equal version is a re-delivery, not an
 * update. A cap response that arrives before its object is known
 * is cached as pending and applied when the Full update arrives
 * ONLY when its version matches the one the Full update carries;
 * a newer (or absent) version on arrival drops the pending entry.
 *
 * FREEZE DELTA (recorded, NOT decided here): +12 counted session
 * verbs (PROPOSED-ONLY — freeze 329 -> 341 standalone /
 * 339 -> 351 standing order). The pure helpers below carry NO
 * freeze count per this header's convention. All names are
 * PROPOSED-ONLY until the C-ABI claim freezes them.
 *
 * STATUS (Dec 2, 2026): same as every other surface — the base does
 * NOT yet export these symbols. These declarations are the TARGET
 * CONTRACT the base-side export must satisfy.
 *
 * Deliberately NOT declared: no playback symbol (video frame
 * updates into the media texture are session 267's in-flight
 * Android chunk — do NOT mirror them here), no LLSD-map parse
 * symbol (parseEntry / parseResponse take LLSD maps; the map
 * parse stays base-internal — the shell's observable ends are
 * lp_media_entry_at / lp_media_whitelist_* below), no
 * request-payload builder symbol (the `{object_id,
 * media_version}` POST body is built base-internally by
 * lp_media_fetch), no media-texture draw / Filament symbol (the
 * renderer owns the texture; the shell's observable end is the
 * per-face media texture id list from lp_media_texture_ids_for),
 * no whitelist-store symbol (the whitelist is read-only data on
 * the entry), no ObjectMedia UDP symbol (none exists — see the
 * spec fact above), no interpreter. */

/* The ObjectMedia version-string prefix: `x-mv:<version>/<uuid>`. */
#define LP_MEDIA_VERSION_PREFIX "x-mv:"
/* The ObjectMedia capability name, as offered in the seed caps. */
#define LP_MEDIA_CAP_NAME "ObjectMedia"
/* The null media texture id — a face with no media. Same value as
 * LP_MATERIAL_NIL_UUID (the nil UUID); named here so the media
 * surface does not borrow a material symbol. */
#define LP_MEDIA_NULL_UUID "00000000-0000-0000-0000-000000000000"
/* LLMediaEntry controls: 0 STANDARD, 1 MINI. */
#define LP_MEDIA_CONTROLS_STANDARD 0
#define LP_MEDIA_CONTROLS_MINI 1
/* checkObjectMedia bounds: at most 8 cap fetches per object batch
 * (MAX_MEDIA_FETCHES_PER_SYNC). */
#define LP_MEDIA_MAX_FETCHES_PER_SYNC 8
/* A failed ObjectMedia cap fetch cools down for 30 s
 * (MEDIA_FETCH_COOLDOWN_MS) before that object is retried. */
#define LP_MEDIA_FETCH_COOLDOWN_MS 30000

/* The `x-mv:` version string, parsed. `version` is the version
 * counter (10 digits in practice); `update_id` is the update UUID
 * text (36 chars + NUL). */
typedef struct LpMediaVersion {
    int64_t version;
    char update_id[37];
} LpMediaVersion;

/* One LLMediaEntry, per face. `whitelist` is NOT in this struct:
 * it is read through lp_media_whitelist_count /
 * lp_media_whitelist_at, so no shell-side truncation cap is baked
 * into the entry. Missing keys in the cap response are the
 * viewer's defaults (empty strings, false, 0 — the MediaEntry()
 * defaults) — EXCEPT perms_interact / perms_control, which
 * default to LP_MEDIA_PERM_ALL (0x7): the viewer's
 * LLMediaEntry ctor sets mPermsInteract/mPermsControl to
 * PERM_ALL, and the trunk's parseEntry reads them with
 * intOr(..., PERM_ALL), so a fresh entry allows everyone
 * until the sim says otherwise. A missing perms key is NEVER
 * 0 (PERM_NONE); a 0 there would wrongly lock everyone out.
 * A `media_type` key, if present, is ignored. */
typedef struct LpMediaEntry {
    char home_url[1024];
    char current_url[1024];
    int auto_loop;
    int auto_play;
    int auto_scale;
    int auto_zoom;
    /* LP_MEDIA_CONTROLS_STANDARD (0) or LP_MEDIA_CONTROLS_MINI (1). */
    int controls;
    int width_px;
    int height_px;
    int alt_image_enable;
    int first_click_interact;
    int whitelist_enable;
    int perms_interact;
    int perms_control;
} LpMediaEntry;

/*
 * lp_media_parse_version — ObjectMedia.parseMediaVersion: parse
 * `x-mv:<version>/<update uuid>`. Returns 1 and fills `out` on a
 * well-formed string; 0 otherwise (NULL, empty, wrong prefix,
 * missing slash, non-numeric version, malformed UUID — the exact
 * reject set of ObjectMediaTest's parseMediaVersionRejectsGarbage:
 * a bare URL, `x-mv:` with no slash, `x-mv:abc/<uuid>`,
 * `x-mv:<version>/not-a-uuid`, `x-mv:/<uuid>`).
 */
int lp_media_parse_version(const char* raw, LpMediaVersion* out);

/*
 * lp_media_is_newer_version — ObjectMedia.isNewerVersion: 1 when
 * `fetched` is present and (no version was fetched before, or
 * fetched->version is strictly greater than last_fetched->version);
 * 0 otherwise — an equal version is a re-delivery, not an update,
 * and a null fetched version is never newer.
 */
int lp_media_is_newer_version(const LpMediaVersion* fetched, int fetched_present,
                              const LpMediaVersion* last_fetched, int last_present);

/*
 * lp_media_is_null_id — 1 when `uuid` is exactly the nil UUID
 * (LP_MEDIA_NULL_UUID); 0 otherwise, including NULL input. A face
 * whose media texture id is the null id has no media.
 */
int lp_media_is_null_id(const char* uuid);

/*
 * lp_media_next_texture_ids — ObjectMedia.mediaTextureIdsFor: the
 * per-face media texture id rule, with the fresh ids supplied by
 * the caller (the base generates them — UUID.randomUUID() — so
 * this helper only applies the keep-or-replace rule and stays
 * deterministic): for each face i, has_media[i] == 0 -> the null
 * id; has_media[i] != 0 and previous[i] is a non-null id -> that
 * id is kept (stable across re-fetches, no texture churn);
 * has_media[i] != 0 and previous[i] is null or absent (i >=
 * previous_count) -> fresh[i] is used. Returns 1 on success, 0
 * on bad arguments (NULL has_media / fresh / out, or
 * out_capacity < face_count). `previous` may be shorter than
 * face_count; it may be NULL when previous_count is 0.
 */
int lp_media_next_texture_ids(const int* has_media, size_t face_count,
                              const char (*previous)[37], size_t previous_count,
                              const char (*fresh)[37],
                              char (*out)[37], size_t out_capacity);

/*
 * lp_media_apply — SceneStore.applyObjectMedia: apply one fetched
 * ObjectMedia cap response to `object_id` (UUID string): the
 * per-face entries (has_media[i] == 0 is a null entry — that face
 * has no media) plus the `x-mv:` version string they were fetched
 * under. The base refreshes the object's per-face media texture
 * ids (keeping stable ids, minting fresh ones for faces gaining
 * media) and records the version. When the object is not yet
 * known the response is cached as pending and applied when its
 * Full update arrives, only if the version matches. Returns
 * LP_NOT_LINKED until the export lands (the stub reports the
 * session verbs below as not linked).
 */
LpStatus lp_media_apply(const char* object_id,
                        const LpMediaEntry* entries,
                        const int* has_media, size_t face_count,
                        const char* version_string);

/*
 * lp_media_version_for — SimObject.mediaVersion: the object's
 * current `x-mv:` version string (the MediaURL from its last
 * ObjectUpdate, full or compressed), or "" when the object has
 * no media version. Returns LP_NOT_LINKED until the export lands.
 */
LpStatus lp_media_version_for(const char* object_id, char* out, size_t out_len);

/*
 * lp_media_texture_ids_for — SimObject.mediaTextureIds: the
 * object's per-face media texture ids, in face order (the null
 * id where a face has no media). `count_out` receives the face
 * count even when the buffer is too small. Returns LP_NOT_LINKED
 * until the export lands.
 */
LpStatus lp_media_texture_ids_for(const char* object_id,
                                  char (*out)[37], size_t capacity,
                                  size_t* count_out);

/*
 * lp_media_faces_count — the number of per-face media entries the
 * base holds for `object_id` (0 when the object has no media).
 * Returns -1 when unknown (no session / base not linked).
 */
int lp_media_faces_count(const char* object_id);

/*
 * lp_media_entry_at — the per-face LLMediaEntry for `object_id`,
 * face `face` (0-based, texture-index order). Returns
 * LP_NOT_LINKED until the export lands.
 */
LpStatus lp_media_entry_at(const char* object_id, int32_t face, LpMediaEntry* out);

/*
 * lp_media_whitelist_count — the whitelist length on the per-face
 * entry for `object_id`, face `face`. Returns -1 when unknown
 * (no session / base not linked).
 */
int lp_media_whitelist_count(const char* object_id, int32_t face);

/*
 * lp_media_whitelist_at — one whitelist URL from the per-face
 * entry for `object_id`, face `face`, index `index` (0-based).
 * Returns LP_NOT_LINKED until the export lands.
 */
LpStatus lp_media_whitelist_at(const char* object_id, int32_t face, int32_t index,
                               char* out, size_t out_len);

/*
 * lp_media_last_fetched — ViewerSession.lastFetchedMediaVersion:
 * the last ObjectMedia version actually fetched for `object_id`
 * (the version the strictly-newer rule compares against).
 * Returns LP_NOT_LINKED until the export lands.
 */
LpStatus lp_media_last_fetched(const char* object_id, LpMediaVersion* out);

/*
 * lp_media_has_pending — 1 when a cap response is cached as
 * pending for `object_id` (the object is not yet known); 0
 * otherwise, including no session / base not linked.
 */
int lp_media_has_pending(const char* object_id);

/*
 * lp_media_check — ViewerSession.checkObjectMedia: after an
 * object batch lands, fetch the ObjectMedia cap for every object
 * whose media version is newer than the last one fetched —
 * at most LP_MEDIA_MAX_FETCHES_PER_SYNC per batch, skipping
 * objects already fetching or inside their
 * LP_MEDIA_FETCH_COOLDOWN_MS failure cooldown. The viewer pulls
 * the cap; the simulator never pushes media data. Returns
 * LP_NOT_LINKED until the export lands.
 */
LpStatus lp_media_check(void);

/*
 * lp_media_fetch — ViewerSession.fetchObjectMedia for one object:
 * POST `{object_id, media_version}` (LLSD-XML) to the
 * ObjectMedia cap and apply the per-face entries through
 * lp_media_apply; a non-OK cap answer starts the 30 s failure
 * cooldown for that object. Returns LP_NOT_LINKED until the
 * export lands.
 */
LpStatus lp_media_fetch(const char* object_id);

/*
 * lp_media_clear_on_region_change — the ObjectMedia fetch state
 * (last-fetched versions, failure cooldowns, in-flight jobs,
 * pending cache) is cleared when the region changes, so no stale
 * version or cooldown survives into the new region. Returns
 * LP_NOT_LINKED until the export lands.
 */
LpStatus lp_media_clear_on_region_change(void);

/* ---- ObjectMedia playback (Phase 5, design §6) ---------------------- */
/*
 * Contract for the base's Phase 5 ObjectMedia PLAYBACK surface,
 * LANDED on Linkpoint-Android remote main 5c7f4e60 (sessions
 * 267/268/269, COMPLETE ~07:40 CST Dec 2, 2026; local 36ff396,
 * tree 62bbec66). The producer surface above (cycle 63) is the
 * fetch; this section is what happens AFTER the entries land:
 * frame updates into the media texture + play/stop/pause/navigate.
 * Source of truth (pinned field-for-field against the landed
 * commit, local ~/workspace/linkpoint-android @ 36ff396 — NOT the
 * stale local base-seed clone):
 *   core/scene/MediaPlayback.kt — ObjectMediaPlayback pure
 *     resolver + MediaImplState machine + MediaFrame /
 *     MediaFrameEvent; MediaPlaybackTest 27/27
 *   core/scene/Objects.kt:99 — SimObject.mediaEntries parallel
 *     to mediaTextureIds (SceneStore stores them)
 *   core/net/Caps.kt:12 — WANTED += "ObjectMediaNavigate"
 *   core/ViewerSession.kt:255,304-417 — impl registry + frame
 *     queue + play/pause/stop/seek/navigate +
 *     onMediaLocationChanged + postMediaNavigate +
 *     startObjectMedia on fetch + prune on batch + clear on
 *     connect/region-switch
 *   app/.../world/GpuTextures.kt:45-59,66,80-140,171-172 — media
 *     registry: register on first frame filled with background
 *     colour, dirty-rect setImage, 30 s prune, get() checks
 *     media first
 *   app/.../world/WorldRenderer.kt:346 — drains frames per
 *     frame after beginFrame
 *   app/.../viewer/data/Prefs.kt:74-81 — mediaAutoPlayEnable +
 *     mediaTentativeAutoPlay, BOTH default true, wired in
 *     ViewerHost.kt:48-49
 *
 * THE SPEC FACTS (pinned cf58687, design §6; session-269
 * spec-capture browser-task:6349cc67):
 *   - PERM_NONE 0x0 / OWNER 0x1 / GROUP 0x2 / ANYONE 0x4 / ALL
 *     0x7 (llmediaentry.h:326-336).
 *   - ParcelMediaAutoPlayEnable S32 default 1, MediaTentative-
 *     AutoPlay Boolean default 1 (settings.xml). Auto-play is a
 *     three-way AND: the entry's auto_play AND the parcel
 *     setting AND the tentative flag (llviewermedia.cpp:4091-
 *     4096, isAutoPlayable). The entry's flag alone never
 *     starts playback.
 *   - Width/height max 2048 is a REJECTION bound, not a clamp
 *     (llmediaentry.h:187-188; setWidthPixels :570-576 returns
 *     LSL_STATUS_BOUNDS_ERROR and the entry keeps its previous
 *     value). The GL texture is always power-of-two
 *     (getTextureWidth/Height return nextPowerOf2,
 *     llpluginclassmedia.cpp:297/:302); LOW/SLIDESHOW priority
 *     halves until <= 256; the texture is re-created only when
 *     mNeedsNewTexture is set or the plugin's used size changed
 *     (updateMediaImage :3150).
 *   - alt_image_enable has NO playback fallback: the face keeps
 *     its diffuse texture until setPlaying (switchTexture,
 *     llviewertexture.cpp:3571) — before the first frame the
 *     face shows its own diffuse texture, because get() returns
 *     null until the texture is registered.
 *   - Plugin idle is per-frame with priority throttling
 *     (onIdle :634 -> updateMedia :640 -> every impl's
 *     update() :2925); uploads are DIRTY-RECT only
 *     (preMediaTexUpdate :3057 -> doMediaTexUpdate :3107,
 *     plugin shared memory, no copy). The texture is created
 *     empty, then cleared to the background colour on the first
 *     valid update (updateMediaImage :3150).
 *   - The viewer recreates the texture per update (a
 *     Windows/Nvidia quirk) — the trunk does NOT copy that.
 *     The Linux shell must NOT recreate per update either:
 *     register once, dirty-rect upload after.
 *   - Navigate reuses the impl and keeps the old frame
 *     (LLViewerMedia::newMediaImpl :274, addMediaImpl
 *     llvovolume.cpp:3008; navigateTo does NOT clear the
 *     texture). A plugin change needs a new texture (the old
 *     frame is cleared to the background colour on the next
 *     update, updateMediaImage :3150).
 *   - The ObjectMediaNavigate cap posts exactly
 *     {object_id, current_url, texture_index} — NO verb field
 *     (llmediadataclient.cpp:1049). It is posted when the
 *     plugin reports a location change (mediaNavigated,
 *     llvovolume.cpp:2835), blocked when the URL fails the
 *     whitelist or the actor lacks MEDIA_PERM_INTERACT; a
 *     blocked navigation bounces back to the current URL, else
 *     the home URL, else fails + unloads.
 *   - One plugin API for everything: LLPluginClassMedia;
 *     text/html -> media_plugin_cef, video/audio (glob) ->
 *     media_plugin_libvlc (mime_types.xml). There is NO
 *     separate video-only path.
 *   - play (:2058) inits the source if null, loads the URI and
 *     starts; stop (:2078) stops the plugin only (the source
 *     is kept); pause/start/seek (:2088/:2101/:2114) save the
 *     previous state/time when there is no source yet, and
 *     loadURI resumes it.
 *   - First-click delivery (LLToolPie::shouldAllowFirstMedia-
 *     Interaction, lltoolpie.cpp:1505, via handleMediaClick
 *     :1675): a focused face gets the mouseDown straight
 *     through; an unfocused face's first click only focuses
 *     it, and delivers the mouseDown only when the entry's
 *     first-click flag AND the shell's setting/relationship
 *     verdict both allow it.
 *
 * FREEZE DELTA (recorded, NOT decided here): +17 counted
 * session verbs (PROPOSED-ONLY — freeze 341 -> 358 standalone
 * / 351 -> 368 standing order). The pure helpers below carry
 * NO freeze count per this header's convention. All names are
 * PROPOSED-ONLY until the C-ABI claim freezes them.
 *
 * STATUS (Dec 2, 2026): same as every other surface — the base
 * does NOT yet export these symbols, and the base has NO
 * ObjectMedia producer either (no mediaVersion / applyObject-
 * Media / fetch verbs, no ObjectMedia in Caps.WANTED at base
 * f251ca87) and NO exported C ABI at all (no @CName exports,
 * no .so). These declarations are the TARGET CONTRACT the
 * base-side export must satisfy — playback lives in the
 * Android trunk core, not base commonMain, so there is no
 * base work to claim for it (NO WORK-QUEUE claim).
 *
 * Deliberately NOT declared: NO video-decoder symbol (no
 * CEF/libvlc plugin exists yet — the resolver + registry +
 * controls below are the seam a decoder plugs into; frames
 * arrive at lp_media_submit_frame as RGBA + dirty rect, and
 * the future decoder polls lp_media_impl_for); no LLSD-map
 * parse symbol (parseEntry / parseResponse stay base-internal
 * — the shell's observable ends are lp_media_entry_at /
 * lp_media_whitelist_* above); no navigate-payload builder
 * symbol (the {object_id, current_url, texture_index} POST
 * body is built base-internally by lp_media_post_navigate);
 * no texture-recreate-per-update symbol (the trunk does not
 * copy the Windows/Nvidia quirk — see the spec facts above);
 * no alt_image_enable fallback symbol (the face keeps its
 * diffuse texture until the first frame — there is nothing to
 * call); no Filament / renderer implementation symbol (the
 * renderer owns the texture; the shell's observable ends are
 * lp_media_register_frame / lp_media_prune /
 * lp_media_get_texture below); no plugin-idle / priority-
 * throttle symbol (per-frame drain is the shell's loop, in
 * docs/MEDIA-PLAYBACK-PARAMETERS.md, not a base call); no
 * first-click setting symbol beyond the pure helper (the
 * setting/relationship verdict is shell-side); no failed-map
 * retry back-off symbol (the trunk has none — a failed
 * navigate keeps the current entry, postMediaNavigate
 * swallows the failure); no interpreter. */

/* Entry w/h ceiling, LLMediaEntry::MAX_WIDTH_PIXELS /
 * MAX_HEIGHT_PIXELS. A value over this is REJECTED, never
 * clamped (is_valid_entry_size below). */
#define LP_MEDIA_PLAYBACK_MAX_TEXTURE_SIZE 2048
/* LOW/SLIDESHOW priority halves the texture until it fits
 * this size. */
#define LP_MEDIA_PLAYBACK_LOW_PRIORITY_MAX_SIZE 256
/* Media textures idle this long are dropped (MAX_INACTIVE_TIME
 * = 30 s, the viewer's rule). */
#define LP_MEDIA_PLAYBACK_MAX_INACTIVE_MS 30000
/* Trunk default texture size when neither the entry nor the
 * decoder reports a natural size. The viewer's default size
 * value is NOT pinned at cf58687 (setSizeInternal: "if no size
 * was requested it uses the natural size, else the default" —
 * the default itself was not captured); 1024 is the trunk's
 * choice, flagged here rather than presented as the viewer's. */
#define LP_MEDIA_PLAYBACK_DEFAULT_TEXTURE_SIZE 1024
/* Decoded media frames waiting for the render thread: bounded,
 * drop-oldest like soundEvents (MAX_MEDIA_FRAMES_QUEUED). */
#define LP_MEDIA_MAX_FRAMES_QUEUED 256
/* LLMediaEntry permission bits (llmediaentry.h:326-336). */
#define LP_MEDIA_PERM_NONE 0x0
#define LP_MEDIA_PERM_OWNER 0x1
#define LP_MEDIA_PERM_GROUP 0x2
#define LP_MEDIA_PERM_ANYONE 0x4
#define LP_MEDIA_PERM_ALL 0x7
/* The ObjectMediaNavigate capability name, as offered in the
 * seed caps (Caps.WANTED, 13th/last). */
#define LP_MEDIA_NAVIGATE_CAP_NAME "ObjectMediaNavigate"
/* Autoplay defaults (settings.xml): ParcelMediaAutoPlayEnable
 * S32 default 1, MediaTentativeAutoPlay Boolean default 1.
 * BOTH default true — the trunk reads the parcel setting as a
 * boolean, on for 1 and 2. */
#define LP_MEDIA_AUTOPLAY_PARCEL_DEFAULT 1
#define LP_MEDIA_AUTOPLAY_TENTATIVE_DEFAULT 1

/* Playback state of one media impl (the viewer's MEDIA_*
 * states). */
typedef enum LpMediaPlaybackState {
    LP_MEDIA_STATE_IDLE = 0,
    LP_MEDIA_STATE_LOADING = 1,
    LP_MEDIA_STATE_PLAYING = 2,
    LP_MEDIA_STATE_PAUSED = 3,
    LP_MEDIA_STATE_STOPPED = 4
} LpMediaPlaybackState;

/* Which plugin binary plays this media (the mime_types.xml
 * mapping). */
typedef enum LpMediaPlugin {
    LP_MEDIA_PLUGIN_WEB = 0,     /* text/html -> media_plugin_cef */
    LP_MEDIA_PLUGIN_VIDEO = 1,   /* video/audio (glob) -> libvlc */
    LP_MEDIA_PLUGIN_UNKNOWN = 2  /* undiscovered / unmapped type */
} LpMediaPlugin;

/* The outcome of a plugin-reported navigation (design §6,
 * Phase 5; the viewer's mediaNavigated). */
typedef enum LpMediaNavigateResult {
    LP_MEDIA_NAV_ALLOWED = 0,     /* whitelist + perms pass; the
                                     cap POST is made */
    LP_MEDIA_NAV_BOUNCE_BACK = 1, /* blocked; the bounce-back URL
                                     is in the out buffer */
    LP_MEDIA_NAV_FAILED = 2      /* blocked with nothing to bounce
                                     to; the impl failed + unloaded
                                     (or no impl / no entry / base
                                     not linked) */
} LpMediaNavigateResult;

/* One media impl: the playback state of one (object, face).
 * Mirrors ObjectMediaPlayback.MediaImplState field for field. */
typedef struct LpMediaImplState {
    char object_id[37];
    int32_t face_index;
    /* The viewer-local media texture id
     * (LLMediaEntry::getMediaID). */
    char media_texture_id[37];
    char home_url[1024];
    /* The URL the impl is on (empty before the first navigate). */
    char current_url[1024];
    LpMediaPlaybackState state;
    /* Saved by pause/start/seek while there is no source yet;
     * resumed by loadURI. has_previous_state is 1 when the
     * saved state is meaningful. */
    LpMediaPlaybackState previous_state;
    int32_t has_previous_state;
    float previous_time;
    int32_t auto_loop;
    int32_t width_px;
    int32_t height_px;
    /* Resolved power-of-two GL texture size. */
    int32_t texture_width;
    int32_t texture_height;
    LpMediaPlugin plugin;
    /* True while a decoder source exists for this impl. */
    int32_t has_source;
    /* The texture must be (re)created, cleared to the
     * background colour, on the next frame. */
    int32_t needs_new_texture;
    /* First-click focus: set by the first click on this face. */
    int32_t focused;
    /* Set when a navigation failed outright and there was
     * nothing to bounce back to. */
    int32_t failed;
    /* Background colour (ARGB) the texture is cleared to; the
     * viewer's default is white (0xFFFFFFFF). */
    uint32_t background_color_argb;
} LpMediaImplState;

/* A decoded frame for one media face: RGBA8 pixels for the
 * dirty rect only. `rgba` points at dirty_width *
 * dirty_height * 4 bytes, row-major RGBA8, top-left origin.
 * The V orientation of the rect (whether dirty_y counts from
 * the top, as the plugin reports it, or the bottom) is NOT
 * pinned at cf58687 and stays flagged: the trunk passes the
 * rect through unchanged and a device run must confirm which
 * edge is up. */
typedef struct LpMediaFrame {
    /* Full GL texture size the rect sits in. */
    int32_t texture_width;
    int32_t texture_height;
    int32_t dirty_x;
    int32_t dirty_y;
    int32_t dirty_width;
    int32_t dirty_height;
    const uint8_t* rgba;
    size_t rgba_len;
} LpMediaFrame;

/* One frame event, queued for the render thread to upload. */
typedef struct LpMediaFrameEvent {
    char object_id[37];
    int32_t face_index;
    LpMediaFrame frame;
} LpMediaFrameEvent;

/* One registered media texture (the GpuTextures media
 * registry entry). `handle` is the renderer's opaque texture
 * handle (0 = none / not registered); the shell never
 * interprets it, it only passes it back to the material bind. */
typedef struct LpMediaTexture {
    int64_t handle;
    int32_t width;
    int32_t height;
} LpMediaTexture;

/* The two autoplay settings, together (Prefs.mediaAutoPlay-
 * Enable + mediaTentativeAutoPlay, both default true). */
typedef struct LpMediaAutoplaySettings {
    int32_t parcel_auto_play_enable;
    int32_t tentative_auto_play;
} LpMediaAutoplaySettings;

/*
 * lp_media_playback_next_power_of_two — smallest power of two
 * >= n (n <= 1 gives 1). Pure; the GL texture size resolver
 * uses it (the viewer's GL texture is PoT per
 * getTextureWidth/Height).
 */
int lp_media_playback_next_power_of_two(int n);

/*
 * lp_media_playback_is_valid_entry_size — the entry's w/h are
 * valid to ingest: 0 means unset, anything over 2048 is
 * REJECTED by the viewer (setWidthPixels returns
 * LSL_STATUS_BOUNDS_ERROR and the entry keeps its previous
 * value) — the trunk keeps the previous entry on such a
 * value, it never clamps. 1 when both are in 0..2048, else 0.
 * Pure.
 */
int lp_media_playback_is_valid_entry_size(int32_t width_px,
                                          int32_t height_px);

/*
 * lp_media_playback_resolve_texture_size — the GL texture size
 * for an impl. Entry size wins when set, else the decoder's
 * natural size, else LP_MEDIA_PLAYBACK_DEFAULT_TEXTURE_SIZE;
 * LOW/SLIDESHOW priority halves both dimensions together
 * until the larger fits
 * LP_MEDIA_PLAYBACK_LOW_PRIORITY_MAX_SIZE; the result is
 * always power-of-two and clamped to
 * LP_MEDIA_PLAYBACK_MAX_TEXTURE_SIZE. Note auto_scale does
 * NOT appear here: it rounds the *plugin's* requested size,
 * while the trunk's GL texture is PoT regardless — the
 * decoder reads the entry's autoScale itself. Pure; NULL
 * out pointers are ignored silently. (A 3000x3000 entry
 * resolves to 2048x2048 — the clamp is on the resolved
 * texture size, NOT a clamp of the entry value, which stays
 * rejected by is_valid_entry_size.)
 */
void lp_media_playback_resolve_texture_size(
    int32_t entry_width, int32_t entry_height,
    int32_t natural_width, int32_t natural_height,
    int32_t low_priority, int32_t* out_width, int32_t* out_height);

/*
 * lp_media_playback_is_auto_playable — the viewer's
 * isAutoPlayable (llviewermedia.cpp:4091-4096): the entry's
 * auto_play AND the parcel auto-play setting AND the
 * tentative auto-play flag. The entry's flag alone never
 * starts playback. 1 when all three are on, else 0. Pure.
 */
int lp_media_playback_is_auto_playable(int32_t entry_auto_play,
                                       int32_t parcel_auto_play,
                                       int32_t tentative_auto_play);

/*
 * lp_media_playback_effective_url — the URL an impl navigates
 * to: the current URL, else the home URL. Writes the chosen
 * URL (NUL-terminated) into `out`; returns 1 when a non-empty
 * URL was written, 0 when both are empty (or NULL) — the
 * impl unloads on that branch. Pure.
 */
int lp_media_playback_effective_url(const char* current_url,
                                    const char* home_url,
                                    char* out, size_t out_len);

/*
 * lp_media_playback_should_navigate — the updateMediaImpl
 * rule (llviewermedia.cpp:300): on entry arrival the impl
 * navigates when the URL is set and (it is a new impl and
 * auto-playable, or it was already loaded and the URL
 * changed) — never when the update came from this viewer
 * itself (update_from_self). An empty URL unloads instead;
 * that is the caller's branch, not this one (returns 0).
 * `previous_url` is the impl's current URL before arrival
 * ("" for a new impl). Pure.
 */
int lp_media_playback_should_navigate(
    int32_t entry_auto_play, const char* current_url,
    const char* home_url, const char* previous_url,
    int32_t was_loaded, int32_t update_from_self,
    int32_t parcel_auto_play, int32_t tentative_auto_play);

/*
 * lp_media_playback_resolve_plugin — which plugin plays `url`,
 * given the Content-Type when the HEAD probe has already run
 * (NULL while undiscovered). http/https with no type is
 * UNKNOWN — the decoder must HEAD-probe first
 * (navigateInternal); data:/file:/about: are text/html; any
 * other scheme is its own MIME type, and only the "libvlc"
 * scheme maps to video here. The "image" widgetset's impl is
 * NOT pinned at cf58687, so image (glob) is UNKNOWN, not
 * guessed. The content type is matched case-insensitively
 * and before any ';' parameter (e.g. "text/html;
 * charset=utf-8" is WEB). Pure; NULL url is UNKNOWN.
 */
LpMediaPlugin lp_media_playback_resolve_plugin(
    const char* url, const char* content_type);

/*
 * lp_media_playback_permits_interact — the PERM_INTERACT
 * check: the actor may interact when any bit matches their
 * relation to the object (ANYONE always; OWNER when the
 * actor is the owner; GROUP when a group member). 1 when
 * permitted, else 0. Pure.
 */
int lp_media_playback_permits_interact(int32_t perms_interact,
                                       int32_t is_owner,
                                       int32_t is_group_member);

/*
 * lp_media_playback_first_click_interact — first-click
 * delivery (LLToolPie::shouldAllowFirstMediaInteraction,
 * lltoolpie.cpp:1505): a focused face gets the mouseDown
 * straight through; an unfocused face's first click only
 * focuses it, and delivers the mouseDown only when the
 * entry's first-click flag AND the shell's setting/
 * relationship verdict both allow it. 1 when the click
 * interacts, else 0. Pure; the shell supplies
 * setting_allows (its own setting + relationship verdict,
 * which already excludes the moap flag).
 */
int lp_media_playback_first_click_interact(
    int32_t focused, int32_t first_click_interact,
    int32_t setting_allows);

/*
 * lp_media_frame_is_valid — a MediaFrame is valid when the
 * rect sits inside the texture and the byte count matches
 * it: texture dims > 0, dirty dims > 0, dirty origin >= 0,
 * dirty_x + dirty_width <= texture_width, dirty_y +
 * dirty_height <= texture_height, and rgba_len ==
 * dirty_width * dirty_height * 4. 1 when valid, else 0
 * (NULL frame is 0). Pure; the V-orientation flag in
 * LpMediaFrame applies — validity does not pin it.
 */
int lp_media_frame_is_valid(const LpMediaFrame* frame);

/*
 * lp_media_impl_for — the playback impl for one media face
 * (ViewerSession.mediaImplFor), or LP_NOT_LINKED with a
 * zeroed struct when that face has no media / no session /
 * the base is not linked. The shell polls this once per
 * frame for the faces it is about to draw, and once per
 * decoder tick for the faces the decoder serves. Returns
 * LP_OK on success.
 */
LpStatus lp_media_impl_for(const char* object_id, int32_t face,
                           LpMediaImplState* out);

/*
 * lp_media_play / lp_media_pause / lp_media_stop —
 * play/pause/stop on one media face (ViewerSession.play/
 * pause/stopObjectMedia — the LLViewerMediaImpl controls).
 * play inits the source if null, loads the URI and starts;
 * stop stops the plugin only (the source is kept); pause
 * with no source only remembers to pause (previous_state).
 * No-ops (LP_OK) when the face has no impl; LP_NOT_LINKED
 * until the export lands.
 */
LpStatus lp_media_play(const char* object_id, int32_t face);
LpStatus lp_media_pause(const char* object_id, int32_t face);
LpStatus lp_media_stop(const char* object_id, int32_t face);

/*
 * lp_media_seek — seek one media face to `time` seconds
 * (ViewerSession.seekObjectMedia, :2114): the time is
 * remembered whether or not a source exists yet. No-op
 * (LP_OK) when the face has no impl; LP_NOT_LINKED until
 * the export lands.
 */
LpStatus lp_media_seek(const char* object_id, int32_t face,
                       float time_seconds);

/*
 * lp_media_navigate — navigate one media face to `url`
 * (ViewerSession.navigateObjectMedia): the impl loads the
 * URL; the plugin is resolved from `content_type` when the
 * HEAD probe has already run (NULL while undiscovered). The
 * ObjectMediaNavigate cap is NOT posted here — it is posted
 * when the plugin reports a location change
 * (lp_media_on_location_changed), which is when the viewer
 * posts it. Navigate reuses the impl and keeps the old frame;
 * a plugin change flags needs_new_texture. No-op (LP_OK)
 * when the face has no impl; LP_NOT_LINKED until the export
 * lands.
 */
LpStatus lp_media_navigate(const char* object_id, int32_t face,
                           const char* url,
                           const char* content_type);

/*
 * lp_media_submit_frame — hand a decoded frame to the render
 * thread (ViewerSession.submitMediaFrame): the decoder calls
 * this on any thread; the world drains the queue once per
 * frame and uploads the dirty rect into the media texture.
 * Returns 1 when the frame was queued, 0 when it was dropped
 * (no impl for the face, the frame is invalid, or the impl
 * is not loading or playing), and -1 when the base is not
 * linked. The queue is bounded at LP_MEDIA_MAX_FRAMES_QUEUED
 * and drops the oldest when full.
 */
int lp_media_submit_frame(const char* object_id, int32_t face,
                          const LpMediaFrame* frame);

/*
 * lp_media_drain_frames — drain the queued media frames
 * (ViewerSession.drainMediaFrames; render thread, once per
 * frame, after beginFrame). Fills up to `capacity` events
 * into `out` (in queue order) and writes the drained count
 * into `count_out` (0 when the queue is empty). The `rgba`
 * pointers inside the drained frames are base-owned and
 * valid only until the next drain call — the shell must
 * upload (or copy) them before draining again. Returns
 * LP_OK on success, LP_NOT_LINKED until the export lands
 * (count_out set to 0 then).
 */
LpStatus lp_media_drain_frames(LpMediaFrameEvent* out,
                               size_t capacity, size_t* count_out);

/*
 * lp_media_mark_texture_created — the world reports a media
 * texture (re)created, so the impl stops asking for one
 * (ViewerSession.markMediaTextureCreated /
 * ObjectMediaPlayback.onTextureCreated: needs_new_texture =
 * false). The shell calls this after lp_media_register_frame
 * reports the texture (re)created. No-op (LP_OK) when the
 * face has no impl; LP_NOT_LINKED until the export lands.
 */
LpStatus lp_media_mark_texture_created(const char* object_id,
                                      int32_t face);

/*
 * lp_media_on_location_changed — the plugin reports the media
 * navigated to `new_url` (ViewerSession.onMediaLocation-
 * Changed; the viewer's mediaNavigated, llvovolume.cpp:2835).
 * A blocked navigation (whitelist or perms) bounces back:
 * returns LP_MEDIA_NAV_BOUNCE_BACK and writes the URL to
 * navigate back to (the current URL, else the home URL) into
 * `bounce_url_buf`; returns LP_MEDIA_NAV_FAILED (empty out
 * buffer) when there is nothing to bounce to — the impl
 * failed and unloaded. An allowed navigation returns
 * LP_MEDIA_NAV_ALLOWED (empty out buffer) and posts to the
 * ObjectMediaNavigate cap; the server is expected to reply
 * with the (possibly changed) entry, applied via the normal
 * ObjectMedia path. `is_owner` / `is_group_member` describe
 * the viewer user's relation to the object; the picking UI
 * supplies them (SimObject carries no owner id yet). Returns
 * LP_MEDIA_NAV_FAILED with an empty out buffer when there is
 * no impl, no entry, or the base is not linked.
 */
LpMediaNavigateResult lp_media_on_location_changed(
    const char* object_id, int32_t face, const char* new_url,
    int32_t is_owner, int32_t is_group_member,
    char* bounce_url_buf, size_t bounce_url_len);

/*
 * lp_media_post_navigate — one ObjectMediaNavigate cap POST
 * (ViewerSession.postMediaNavigate, private in the trunk):
 * POST `{object_id, current_url, texture_index}` (LLSD-XML,
 * NO verb field) and apply the returned entry like a fetch
 * (strictly-newer rule, then startObjectMedia). The normal
 * path is lp_media_on_location_changed, which posts from
 * within when the navigation is allowed — the shell calls
 * this verb directly ONLY when it drives the cap itself
 * without going through on_location_changed. A failed POST
 * keeps the current entry (no retry, no back-off — the trunk
 * has none). Returns LP_NOT_LINKED until the export lands.
 */
LpStatus lp_media_post_navigate(const char* object_id, int32_t face,
                                const char* new_url);

/*
 * lp_media_start_on_fetch — start the impls for one object's
 * freshly applied entries (ViewerSession.startObjectMedia,
 * private in the trunk; the viewer's updateMediaImpl sync):
 * faces with media get or keep an impl and navigate when the
 * arrival rule says so; faces whose entry went empty lose
 * their impl; impls for objects that left the region are
 * pruned. The normal path is lp_media_apply / lp_media_fetch,
 * which start impls from within — the shell calls this verb
 * directly ONLY when it applied entries through another path
 * and the impls still need starting. Returns LP_NOT_LINKED
 * until the export lands.
 */
LpStatus lp_media_start_on_fetch(const char* object_id);

/*
 * lp_media_register_frame — upload one decoded media frame
 * into its texture (GpuTextures.updateMediaFrame; the
 * viewer's doMediaTexUpdate, llviewermedia.cpp:3107). On the
 * first frame for a media texture id (or when
 * needs_new_texture is set) the texture is registered and
 * filled with `background_argb` first, then the dirty rect
 * is uploaded; later frames upload the dirty rect only —
 * the texture is NOT recreated per update (the trunk does
 * not copy the viewer's Windows/Nvidia per-update recreate).
 * Returns 1 when the frame was uploaded, 0 when it was
 * rejected (invalid frame, or no texture could be created),
 * and -1 when the base is not linked. The shell calls
 * lp_media_mark_texture_created after a (re)creation.
 */
int lp_media_register_frame(const char* media_texture_id,
                            const LpMediaFrame* frame,
                            uint32_t background_argb,
                            int32_t needs_new_texture);

/*
 * lp_media_prune — drop media textures idle longer than
 * LP_MEDIA_PLAYBACK_MAX_INACTIVE_MS (GpuTextures.pruneMedia-
 * Textures; the viewer's 30 s rule, MAX_INACTIVE_TIME).
 * `now_ms` is the shell's monotonic clock in milliseconds.
 * Returns the number of textures pruned (>= 0), or -1 when
 * the base is not linked. The shell calls this once per
 * frame, before draining (WorldRenderer order: prune, then
 * drain).
 */
int lp_media_prune(int64_t now_ms);

/*
 * lp_media_get_texture — the media texture for one viewer-
 * local media id (GpuTextures.get, media-first): returns 1
 * and fills `out` when a media texture is registered for
 * `media_texture_id`; returns 0 (out untouched) when none
 * is registered — the face shows its diffuse texture until
 * its first frame lands (the viewer's setPlaying gate);
 * returns -1 when the base is not linked. The material bind
 * calls this before falling back to the diffuse texture.
 */
int lp_media_get_texture(const char* media_texture_id,
                         LpMediaTexture* out);

/*
 * lp_media_autoplay_get / lp_media_autoplay_set — read /
 * replace the two autoplay settings (Prefs.mediaAutoPlay-
 * Enable + mediaTentativeAutoPlay). Both default true
 * (LP_MEDIA_AUTOPLAY_PARCEL_DEFAULT /
 * LP_MEDIA_AUTOPLAY_TENTATIVE_DEFAULT); the shell persists
 * them, the core owns the shape and the defaults. The stub
 * echoes both defaults (1) and returns LP_NOT_LINKED until
 * the export lands. Settings live in ~/.config/linkpoint/
 * on the Linux shell (XDG), never beside the binary.
 */
LpStatus lp_media_autoplay_get(LpMediaAutoplaySettings* out);
LpStatus lp_media_autoplay_set(
    const LpMediaAutoplaySettings* settings);

/* ---- U-10 voice signaling (WebRTC) + U-62 moderation/processing -- */
/*
 * Contract for the base's Phase 5 voice surface, ported from
 * linkpoint-base U-10 + U-62 into the Android trunk in sessions
 * 270/271 (local b17335c, pushed to Kaleaon/Linkpoint-Android
 * main as af0f1b4a, tree 187dbdc7; capture note
 * hidden_files/voice-signaling-s270.md in the Android goal).
 * Design treatment: NEW-VERSION-DESIGN.md §6 U-10/U-62
 * (U-10 lines ~1955-2030, U-62 lines ~2577-2641). Source of
 * truth (read-only, do not modify base-seed — its HEAD is
 * 9ab9dd4, remote base main f251ca87; the 13 voice/doc/test
 * blob SHAs were verified identical in session 271):
 *   core/voice/VoiceSignaling.kt — HTTPS LLSD POSTs to the
 *     per-region caps; the ONLY voice file that touches the
 *     wire (provision / parcelVoiceInfo / trickle / logout /
 *     moderate / simulatorFeatures)
 *   core/voice/VoiceSession.kt — VoiceChannelSession: the
 *     mandatory order + 100 ms spatial ticker + leave
 *   core/voice/VoiceController.kt — the app-facing surface
 *     on ViewerSession.voice
 *   core/voice/VoiceEngine.kt — the platform boundary; no
 *     WebRTC native code in the core (U-32)
 *   core/voice/VoiceTypes.kt — VoiceAvailability gate,
 *     VoiceSessionState, VoiceParticipant, VoiceEvent,
 *     IceServerConfig, ParcelVoiceInfo, ProvisionAnswer,
 *     VoiceCandidate, VoiceChannelSpec
 *   core/voice/SdpMunger.kt — Opus 48 kHz stereo,
 *     SL_OPUS_FMTP
 *   core/voice/SlData.kt — join/leave/spatial/mute/gain
 *     frames, mixer-level curve, inbound parse
 *   core/voice/VoiceProcessingSettings.kt + VoiceModeration.kt
 *     — ALREADY DECLARED in this header by mirror cycle 18
 *     (the U-62 section above); NOT re-declared here. The
 *     four moderation verbs (lp_moderate_*) landed there
 *     too; the signaling-level moderate() POST is consumed
 *     through them, so no second moderate symbol exists.
 *   core/ViewerSession.kt — voice field (:218-223),
 *     voice.localAgentId + voice.voiceProcessingSettings
 *     set at connect() (:736-740), voice.onRegionEntered
 *     (seed) per region entry (:1073-1074), voice.
 *     onDisconnected() in teardown(); updateVoice-
 *     ProcessingSettings() (:2296-2300) — already declared
 *     as lp_voice_processing_update_settings by cycle 18
 *   core/net/Caps.kt — WANTED gains VoiceSignalingRequest
 *     + SpatialVoiceModerationRequest (the latter already
 *     LP_VOICE_MODERATION_CAP_NAME above)
 * Tests pinned (Android VoiceSignalingTest 17/17,
 * VoiceSessionTest 22/22, VoiceModerationTest 11/11,
 * all green in session 270): the vectors reproduced in
 * tools/voice_signaling_harness.cpp are those tests'
 * vectors, transcribed, not invented.
 *
 * The mandatory order (VoiceChannelSession.join,
 * llvoicewebrtc.cpp) — the shell never reorders it:
 *   1. Parcel check (ParcelVoiceInfoRequest): a parcel
 *      whose voice_server_type is non-empty and not
 *      "webrtc", or whose channel_uri is empty, vetoes
 *      the join BEFORE any engine work.
 *   2. Peer connection created (engine; grid STUN
 *      defaults — agni 3 hosts, every other grid 2).
 *   3. "SLData" data channel created BEFORE createOffer()
 *      (or the offer has no SCTP m-line and the voice
 *      server rejects spatial control).
 *   4. Microphone track attached; munged offer (Opus
 *      48 kHz stereo) set as the local description.
 *   5. Provision POST (ProvisionVoiceAccountRequest):
 *      voice_server_type "webrtc" + jsep offer; the
 *      answer's viewer_session + answer SDP + ice_servers
 *      (the servers configure RECONNECTS, not the peer
 *      connection that made the offer — they arrive too
 *      late for it).
 *   6. Answer applied verbatim; session CONNECTED; join
 *      frame sent when the SLData channel opens.
 *   7. ICE trickle ONLY after the answer: candidates
 *      gathered earlier are queued, never sent early
 *      (premature trickle without a viewer_session is a
 *      known HTTP 400/500 cause); batches every 150 ms,
 *      then the completed sentinel. The two trickle keys
 *      ("candidates" vs "candidate":{"completed":true})
 *      NEVER appear in the same request.
 *   8. Spatial ticker every 100 ms (SlData.
 *      POSITION_UPDATE_INTERVAL_MS), skipped when
 *      unchanged; positions are global centimetres,
 *      headings unit quaternions scaled by 100.
 *   9. Leave sends the SLData leave frame + the logout
 *      POST; HTTP 404 on logout is benign (the server
 *      already reaped the session).
 *
 * The gate (viewer 26.5.1, Vivox fully removed — cycle 6
 * landed lp_voice_availability_from_features): any fetched
 * features map selects WebRTC; only a region that never
 * answers stays Unknown (join proceeds, the parcel check
 * decides). The Pailistia case — parcel offers a channel,
 * region advertises no VoiceServerType — OPENS voice: the
 * gate returns WebRtc and the parcel check (type empty,
 * channel present) allows the join.
 *
 * Deliberately NOT declared:
 *   - No WebRTC engine / audio symbol (U-32 is a later
 *     chunk — the gate/signaling is a policy + protocol
 *     surface, not a call). Joins fail cleanly with "No
 *     voice engine installed" until a platform engine is
 *     installed on ViewerSession.voice.
 *   - No D-Bus transport symbol (no transport exists).
 *   - No TrustRank symbol HERE (cycle 18 already declared
 *     LpTrustRank + lp_voice_trust_rank_for/label/
 *     suggest_local_mute above — not re-declared).
 *   - No ParcelFlags decode symbol (the trunk's
 *     ParcelView.fromFlags follow-up: the trunk carries
 *     no ParcelFlags decode at all, so the session builds
 *     the view from raw flags once that decode lands).
 *   - No participants-JSON getter (W12b owns
 *     lp_voice_participants_json — the cycle-18 note
 *     stands; participants stay base-side until then).
 *   - No lp_voice_moderate_post symbol: the signaling
 *     moderate() POST is consumed through the four
 *     lp_moderate_* verbs cycle 18 declared.
 *   - No ChatSessionRequest / group-call moderation
 *     symbol (the viewer has no moderator path for
 *     group/ad-hoc calls; ChatSessionRequest is app work
 *     above this layer).
 *   - No voice UI symbol (no Voice tab / PTT button in
 *     this chunk — the Qt 6 consumption is specified in
 *     docs/VOICE-SIGNALING-PARAMETERS.md, not built).
 *
 * STATUS (Dec 2, 2026): same as every surface before it —
 * the base does NOT yet export these symbols. These
 * declarations are the TARGET CONTRACT the base-side export
 * must satisfy.
 */

/* The only voice server type the core will ever initialise
 * (VoiceTypes.kt WEBRTC_VOICE_SERVER_TYPE). */
#define LP_VOICE_SERVER_TYPE_WEBRTC "webrtc"

/* The voice capability names (Caps.WANTED). The moderation
 * cap name is LP_VOICE_MODERATION_CAP_NAME above (cycle 18).
 * SimulatorFeatures is NOT a cap: the gate POSTs the list
 * ["SimulatorFeatures"] to the region seed URL directly. */
#define LP_VOICE_CAP_PROVISION "ProvisionVoiceAccountRequest"
#define LP_VOICE_CAP_PARCEL_INFO "ParcelVoiceInfoRequest"
#define LP_VOICE_CAP_SIGNALING "VoiceSignalingRequest"
#define LP_VOICE_SEED_FEATURES_NAME "SimulatorFeatures"

/* The ordered data channel label (VoiceSession.kt: the
 * channel MUST be created before createOffer()). */
#define LP_VOICE_SLDATA_CHANNEL_LABEL "SLData"

/* Canonical Opus fmtp for SL voice (SdpMunger.SL_OPUS_FMTP,
 * llvoicewebrtc.cpp). */
#define LP_SL_OPUS_FMTP \
    "minptime=10;useinbandfec=1;stereo=1;sprop-stereo=1;" \
    "maxplaybackrate=48000;sprop-maxplaybackrate=48000;" \
    "sprop-maxcapturerate=48000"

/* SLData wire constants (SlData.kt). MAX_AUDIO_DIST is the
 * voice falloff distance in metres; the spatial ticker runs
 * every 100 ms; the level curve is the viewer's meter
 * mapping (0.18 + power * 0.005, clamped to [0,1]);
 * speaking at level >= 0.3 or VAD; per-peer gains are
 * integers with the viewer's quirk: volume * 200 when a
 * participant first joins, volume * 220 from a slider
 * change — preserved deliberately. */
#define LP_SLDATA_MAX_AUDIO_DIST 50.0f
#define LP_SLDATA_POSITION_UPDATE_INTERVAL_MS 100L
#define LP_SLDATA_LEVEL_SCALE 0.005f
#define LP_SLDATA_LEVEL_START_POINT 0.18f
#define LP_SLDATA_SPEAKING_AUDIO_LEVEL 0.3f
#define LP_SLDATA_JOIN_GAIN_SCALE 200
#define LP_SLDATA_SET_GAIN_SCALE 220

/* ICE trickle batching window (VoiceSession.kt companion):
 * candidates trickle in small batches every 150 ms. */
#define LP_VOICE_TRICKLE_FLUSH_INTERVAL_MS 150L

/* VoiceChannelSession lifecycle (VoiceTypes.kt
 * VoiceSessionState), in declaration order. */
typedef enum LpVoiceSessionState {
    LP_VOICE_SESSION_IDLE = 0,
    LP_VOICE_SESSION_CONNECTING = 1,
    LP_VOICE_SESSION_CONNECTED = 2,
    LP_VOICE_SESSION_CLOSING = 3,
    LP_VOICE_SESSION_CLOSED = 4,
    LP_VOICE_SESSION_FAILED = 5
} LpVoiceSessionState;

/* Inbound SLData event kinds (SlData.Inbound), in the
 * parse order the core emits them: join, then leave, then
 * level for one peer entry; "m" / "ug" map entries in key
 * order. */
typedef enum LpSlDataInboundKind {
    LP_SLDATA_PEER_JOINED = 0,
    LP_SLDATA_PEER_LEFT = 1,
    LP_SLDATA_PEER_LEVEL = 2,
    LP_SLDATA_MODERATOR_MUTE = 3,
    LP_SLDATA_MODERATOR_GAIN = 4
} LpSlDataInboundKind;

/* LpParcelVoiceInfo — mirrors core/voice/VoiceTypes.kt
 * ParcelVoiceInfo: the result of ParcelVoiceInfoRequest.
 * channel_uri empty means parcel voice is disabled —
 * spatial local voice must not join. voice_server_type is
 * the parcel's own report of its voice server type and may
 * be empty (the parcel check then does not veto on type). */
typedef struct LpParcelVoiceInfo {
    int32_t parcel_local_id;
    char region_name[256];
    char channel_uri[512];
    char channel_credentials[512];
    char voice_server_type[64];
} LpParcelVoiceInfo;

/* LpIceServerConfig — mirrors VoiceTypes.kt IceServerConfig:
 * one ICE server as parsed from a provision answer's
 * ice_servers. At most 4 URLs per server on this ABI
 * (the provision test's servers carry 1-2); url_count is
 * the filled count. has_username / has_credential are 0
 * when the answer omitted them. */
typedef struct LpIceServerConfig {
    char urls[4][256];
    int32_t url_count;
    char username[128];
    int32_t has_username;
    char credential[128];
    int32_t has_credential;
} LpIceServerConfig;

/* LpVoiceCandidate — mirrors VoiceTypes.kt VoiceCandidate:
 * one local ICE candidate, in VoiceSignalingRequest wire
 * shape. sdp_mid is "" when the candidate has none. */
typedef struct LpVoiceCandidate {
    char candidate[512];
    char sdp_mid[64];
    int32_t sdp_mline_index;
} LpVoiceCandidate;

/* LpProvisionAnswer — mirrors VoiceTypes.kt
 * ProvisionAnswer: the result of a successful provision
 * POST. answer_sdp is the server's answer SDP, verbatim.
 * ice_servers arrive with the answer, so they configure
 * RECONNECTS, not the peer connection that made the offer.
 * At most 8 servers on this ABI; ice_server_count is the
 * filled count. SDP longer than the buffer is a contract
 * violation the real .so reports as LP_INVALID_ARGUMENT —
 * the stub never sees one (LP_NOT_LINKED first). */
typedef struct LpProvisionAnswer {
    char viewer_session[128];
    char answer_sdp[16384];
    LpIceServerConfig ice_servers[8];
    int32_t ice_server_count;
} LpProvisionAnswer;

/* LpSlDataInboundEvent — one parsed inbound SLData event
 * (SlData.Inbound). Only the fields of the event's kind
 * are filled: PEER_JOINED reads agent_id + primary;
 * PEER_LEFT reads agent_id; PEER_LEVEL reads agent_id +
 * level + speaking; MODERATOR_MUTE reads agent_id +
 * muted; MODERATOR_GAIN reads agent_id + gain. agent_id
 * is the canonical UUID string; a non-canonical key is
 * skipped by the parser like any malformed entry — the
 * only behavioural delta from a lenient parser, and real
 * mixer keys are canonical. */
typedef struct LpSlDataInboundEvent {
    int32_t kind;
    char agent_id[37];
    int32_t primary;
    float level;
    int32_t speaking;
    int32_t muted;
    int32_t gain;
} LpSlDataInboundEvent;

/*
 * lp_voice_fetch_features — fetch the region's
 * SimulatorFeatures from its seed capability
 * (VoiceSignaling.simulatorFeatures). POSTs the LLSD list
 * ["SimulatorFeatures"] to seed_url; the reply's features
 * map is nested under "SimulatorFeatures" on most grids
 * and flat at the top level on some. Writes the
 * VoiceServerType string ("" when the map has none) and
 * returns LP_OK. Returns LP_NOT_LINKED when the region
 * does not answer (the gate then stays Unknown),
 * LP_INVALID_ARGUMENT for a NULL/empty seed_url or a
 * NULL/zero-length out. The gate itself is cycle 6's
 * lp_voice_availability_from_features — this call only
 * fetches; it never decides.
 */
LpStatus lp_voice_fetch_features(const char* seed_url,
                                 char* voice_server_type,
                                 size_t out_len);

/*
 * lp_voice_parcel_voice_info — POST an empty LLSD map to
 * ParcelVoiceInfoRequest and parse the reply
 * (VoiceSignaling.parcelVoiceInfo). Returns LP_OK and
 * fills `out`; LP_NOT_LINKED on any failure (HTTP error,
 * unparseable reply — the parcel info is then unknown
 * and the join's parcel check is skipped, exactly as
 * the core does when the cap is absent). The shell
 * passes the cap URL from the session's caps map.
 */
LpStatus lp_voice_parcel_voice_info(const char* cap_url,
                                    LpParcelVoiceInfo* out);

/*
 * lp_voice_provision — POST a provision request to
 * ProvisionVoiceAccountRequest and parse the answer
 * (VoiceSignaling.provision). channel_type is "local"
 * or "multiagent"; parcel_local_id is -1 when the
 * local join has no parcel id (the parcel check may
 * still supply one); channel/credentials are the
 * multiagent channel + credentials (NULL/"" for a
 * local join); offer_sdp is the munged offer. The POST
 * adds voice_server_type "webrtc" + jsep {type:"offer",
 * sdp}. Returns LP_OK and fills `out` (viewer_session,
 * answer SDP, ice_servers); LP_NOT_LINKED on any
 * failure (HTTP error, unparseable reply, missing jsep
 * or viewer_session); LP_INVALID_ARGUMENT for a NULL
 * cap_url / channel_type / offer_sdp, an unknown
 * channel_type, or an offer/answer SDP that does not
 * fit the buffers.
 */
LpStatus lp_voice_provision(const char* cap_url,
                            const char* channel_type,
                            int32_t parcel_local_id,
                            const char* channel,
                            const char* credentials,
                            const char* offer_sdp,
                            LpProvisionAnswer* out);

/*
 * lp_voice_trickle — POST one trickle batch to
 * VoiceSignalingRequest (VoiceSignaling.trickle, batch
 * form). candidates is the batch (NULL with count 0
 * sends nothing and returns LP_INVALID_ARGUMENT —
 * neither form requested is not a legal send). The
 * body carries viewer_session + voice_server_type
 * "webrtc" + the candidates array; the "candidate"
 * completed key NEVER appears in this form. Returns
 * LP_OK when the POST succeeded (2xx),
 * LP_NOT_LINKED when it did not (the session stays up;
 * the core reports VoiceEvent.TrickleFailed and the
 * viewer retries the whole session from its own policy
 * layer), LP_INVALID_ARGUMENT for a NULL cap_url /
 * viewer_session or a NULL/empty candidate list.
 */
LpStatus lp_voice_trickle(const char* cap_url,
                          const char* viewer_session,
                          const LpVoiceCandidate* candidates,
                          int32_t candidate_count);

/*
 * lp_voice_trickle_complete — POST the trickle
 * completion sentinel (VoiceSignaling.trickle, sentinel
 * form): the body carries viewer_session +
 * voice_server_type "webrtc" + "candidate":
 * {"completed":true}; the "candidates" key NEVER
 * appears in this form. Returns LP_OK when the POST
 * succeeded (2xx), LP_NOT_LINKED when it did not,
 * LP_INVALID_ARGUMENT for a NULL cap_url /
 * viewer_session. The session sends this once, when
 * ICE gathering completes and the batch queue is
 * drained.
 */
LpStatus lp_voice_trickle_complete(const char* cap_url,
                                   const char* viewer_session);

/*
 * lp_voice_logout — POST the session logout
 * (VoiceSignaling.logout): {logout:true, viewer_session,
 * voice_server_type:"webrtc"} to the provision cap URL.
 * HTTP 404 is benign (the server already reaped the
 * session) and counts as success. Returns LP_OK when
 * the logout succeeded or 404'd, LP_NOT_LINKED
 * otherwise, LP_INVALID_ARGUMENT for a NULL cap_url /
 * viewer_session.
 */
LpStatus lp_voice_logout(const char* cap_url,
                         const char* viewer_session);

/*
 * lp_voice_state — the active session's state
 * (VoiceController.state; IDLE when there is none).
 * Returns LP_OK on success, LP_NOT_LINKED when there
 * is no session to read (the shell treats that as
 * IDLE only when it also knows no join was attempted).
 */
LpStatus lp_voice_state(LpVoiceSessionState* out);

/*
 * lp_voice_failure — why the last session reached
 * FAILED (VoiceController.failure), when it did.
 * Returns LP_OK and writes the message ("" when no
 * failure is recorded), LP_NOT_LINKED when there is
 * no session, LP_INVALID_ARGUMENT for a NULL /
 * zero-length out.
 */
LpStatus lp_voice_failure(char* out, size_t out_len);

/*
 * lp_voice_join_local — join spatial (region/parcel)
 * voice (VoiceController.joinLocal). parcel_local_id
 * is -1 for "region-wide" (the parcel is still asked
 * first; it can veto and may supply the id). primary
 * marks this the rendered channel. The mandatory
 * order runs inside the core (parcel check -> peer
 * connection -> SLData -> munged offer -> provision
 * -> answer -> trickle). Returns LP_OK when the
 * session reaches CONNECTED, LP_NOT_LINKED when no
 * voice engine is installed ("No voice engine
 * installed" — the U-32 honest limit) or the region
 * granted no provision cap, LP_INVALID_ARGUMENT for
 * a parcel_local_id below -1. A parcel veto (non-
 * WebRTC voice_server_type or empty channel_uri) is
 * reported through lp_voice_failure, not as a
 * distinct status — the core throws VoiceException
 * there and the session reaches FAILED.
 */
LpStatus lp_voice_join_local(int32_t parcel_local_id,
                             int32_t primary);

/*
 * lp_voice_join_multiagent — join a group / conference /
 * P2P call whose channel + credentials came from
 * ChatSessionRequest (VoiceController.joinMultiagent).
 * The parcel check does not run for multiagent joins.
 * Returns LP_OK / LP_NOT_LINKED / LP_INVALID_ARGUMENT
 * on the same terms as lp_voice_join_local (NULL/empty
 * channel or credentials are LP_INVALID_ARGUMENT).
 */
LpStatus lp_voice_join_multiagent(const char* channel,
                                  const char* credentials);

/*
 * lp_voice_leave — leave the active channel, if any
 * (VoiceController.leave / VoiceChannelSession.leave).
 * Idempotent: sends the SLData leave frame + the logout
 * POST (404 benign), frees the peer, resets the state
 * to IDLE and clears the participants. Returns LP_OK
 * when a session was left, LP_NOT_LINKED when there
 * was no session to leave.
 */
LpStatus lp_voice_leave(void);

/*
 * lp_voice_set_primary — region-crossing primary swap
 * (VoiceChannelSession.setPrimary): a frame, not a
 * renegotiation. No-op when the value is unchanged.
 * Returns LP_OK, LP_NOT_LINKED when there is no
 * session.
 */
LpStatus lp_voice_set_primary(int32_t primary);

/*
 * lp_voice_set_microphone_muted — mute/unmute the local
 * microphone (VoiceController.setMicrophoneMuted). The
 * controller stores the flag even with no session; the
 * engine cut applies when a session exists. Returns
 * LP_OK, LP_NOT_LINKED when there is no session to
 * forward to (the flag itself is shell state — the
 * shell keeps its own copy for the UI). The moderator-
 * mute unmute half NEVER re-enables the microphone
 * through this call: the user presses push-to-talk
 * again, exactly as the viewer behaves.
 */
LpStatus lp_voice_set_microphone_muted(int32_t muted);

/*
 * lp_voice_set_peer_muted — personal (local-only) mute
 * of one participant (VoiceChannelSession.setPeerMuted):
 * sends the SLData "m" frame. This is the LOCAL user's
 * personal mute — NOT a moderator action (the cap POST
 * is lp_moderate_*). Returns LP_OK, LP_NOT_LINKED
 * when there is no session, LP_INVALID_ARGUMENT for a
 * NULL/empty agent_id.
 */
LpStatus lp_voice_set_peer_muted(const char* agent_id,
                                 int32_t muted);

/*
 * lp_voice_set_peer_volume — per-peer gain
 * (VoiceChannelSession.setPeerVolume): sends the SLData
 * "ug" frame. initial_join selects the viewer's x200
 * join scale vs the x220 slider scale — the shell
 * passes 1 when the participant first joins, 0 for a
 * slider change. Returns LP_OK, LP_NOT_LINKED when
 * there is no session, LP_INVALID_ARGUMENT for a NULL/
 * empty agent_id or a non-finite volume.
 */
LpStatus lp_voice_set_peer_volume(const char* agent_id,
                                  float volume,
                                  int32_t initial_join);

/*
 * lp_voice_update_spatial — offer the latest spatial
 * state (VoiceController.updateSpatial): speaker
 * position/heading + listener position/heading, in
 * global centimetres (integers) and unit quaternions
 * scaled by 100 (integers) — use lp_sldata_global_pos /
 * lp_sldata_heading to convert. Cheap to call at
 * render cadence: one slot, latest wins; the 100 ms
 * ticker does the sending and drops intermediate
 * values by design (the viewer does the same).
 * Returns LP_OK, LP_NOT_LINKED when there is no
 * session.
 */
LpStatus lp_voice_update_spatial(const int32_t sp[3],
                                 const int32_t sh[4],
                                 const int32_t lp[3],
                                 const int32_t lh[4]);

/*
 * lp_voice_refresh_parcel_voice — ask the current parcel
 * about its voice channel without joining
 * (VoiceController.refreshParcelVoice). Returns LP_OK
 * and fills `out`; LP_NOT_LINKED when the region never
 * granted ParcelVoiceInfoRequest or it does not answer.
 * The shell calls this to fill the Voice tab's parcel
 * row before any join.
 */
LpStatus lp_voice_refresh_parcel_voice(LpParcelVoiceInfo* out);

/*
 * lp_voice_parcel_voice — the current parcel's voice
 * info, once asked (VoiceController.parcelVoice). The
 * last info a join or a refresh negotiated from.
 * Returns LP_OK on success, LP_NOT_LINKED when no
 * parcel voice info was ever fetched.
 */
LpStatus lp_voice_parcel_voice(LpParcelVoiceInfo* out);

/*
 * lp_voice_is_spatial_channel — whether the active
 * channel is the spatial (proximal) one
 * (VoiceController.isSpatialChannel; set at join —
 * moderation is spatial-only by construction).
 * Returns LP_OK on success, LP_NOT_LINKED when there
 * is no session.
 */
LpStatus lp_voice_is_spatial_channel(int32_t* out);

/*
 * lp_voice_engine_installed — whether a platform WebRTC
 * engine is installed on ViewerSession.voice
 * (VoiceController.engine != null). Returns LP_OK and
 * writes 1 when an engine is installed, 0 when none
 * is — the stub always writes 0 (no engine exists
 * here; U-32 is a later chunk). The shell shows "Voice
 * is not available in this build" from the 0, and
 * never offers a join button from it.
 */
LpStatus lp_voice_engine_installed(int32_t* out);

/*
 * lp_voice_on_region_entered — region lifecycle
 * (VoiceController.onRegionEntered): entering a region
 * first LEAVES the previous region's session, resets
 * the gate to Unknown and clears the parcel voice,
 * then fetches SimulatorFeatures from the seed URL.
 * The shell calls this on every region entry with the
 * region's seed cap URL ("" when the session has no
 * seed — the fetch is then skipped). Returns LP_OK,
 * LP_NOT_LINKED when there is no session to drive,
 * LP_INVALID_ARGUMENT for a NULL seed_url.
 */
LpStatus lp_voice_on_region_entered(const char* seed_url);

/*
 * lp_voice_on_disconnected — the session is going away
 * entirely (VoiceController.onDisconnected, called from
 * ViewerSession.teardown()): fire-and-forget leave,
 * gate reset to Unknown, parcel voice cleared.
 * Returns LP_OK, LP_NOT_LINKED when there is no
 * session to tear down.
 */
LpStatus lp_voice_on_disconnected(void);

/*
 * lp_voice_set_local_agent_id — the local user's id
 * (VoiceController.localAgentId, set by ViewerSession
 * at connect()): the session needs it to recognise a
 * moderator-mute aimed at us (self-mute event + mic
 * cut). NULL/empty clears it (self-mute handling then
 * stays disabled; "m" frames only fold into the
 * participants map). Returns LP_OK, LP_NOT_LINKED
 * when there is no session to set it on.
 */
LpStatus lp_voice_set_local_agent_id(const char* agent_id);

/*
 * lp_voice_set_grid_key — the grid's x-grid-info name
 * ("agni", "aditi", ...) for STUN defaults
 * (VoiceController.gridKey). The app sets it from its
 * login grid key — LoginResult carries no grid, so the
 * shell sets it from prefs. Returns LP_OK,
 * LP_NOT_LINKED when there is no session to set it on,
 * LP_INVALID_ARGUMENT for a NULL grid_key.
 */
LpStatus lp_voice_set_grid_key(const char* grid_key);

/*
 * lp_voice_parcel_join_allowed — the parcel veto, pure
 * (VoiceChannelSession.join, local branch): 1 when the
 * parcel may be joined, 0 when it vetoes, -1 for a NULL
 * voice_server_type. A parcel vetoes when its
 * voice_server_type is non-empty and not "webrtc", or
 * when its channel_uri is empty (channel_uri_present
 * == 0). An empty/absent type does NOT veto — the
 * Pailistia case (parcel offers a channel, region
 * advertises no type) is allowed. The stub computes
 * it for real.
 */
int32_t lp_voice_parcel_join_allowed(const char* voice_server_type,
                                     int32_t channel_uri_present);

/*
 * lp_voice_munge_sdp — Opus 48 kHz stereo SDP munging
 * (SdpMunger.mungeSecondLifeOpusSdp), pure: the stub
 * computes it. Rewrites the offer's Opus rtpmap line to
 * opus/48000/2 and its fmtp line to LP_SL_OPUS_FMTP,
 * appending the fmtp line when the offer omits it;
 * non-audio m-lines (the SLData SCTP line) survive
 * untouched. Runs once per session establishment on
 * the signaling path — never on an audio path. Returns
 * LP_OK, LP_INVALID_ARGUMENT for a NULL sdp/out, a
 * zero-length out, or an SDP that does not fit `out`.
 */
LpStatus lp_voice_munge_sdp(const char* sdp, char* out,
                            size_t out_len);

/*
 * lp_sldata_join_frame — the SLData join frame
 * (SlData.joinFrame), pure: "{\"j\":{\"p\":true}}" for a
 * primary channel, "{\"j\":{\"p\":false}}" otherwise.
 * Returns LP_OK, LP_INVALID_ARGUMENT for a NULL /
 * zero-length out or a buffer too small.
 */
LpStatus lp_sldata_join_frame(int32_t primary, char* out,
                              size_t out_len);

/*
 * lp_sldata_leave_frame — the SLData leave frame
 * (SlData.leaveFrame), pure: "{\"l\":true}". Returns
 * LP_OK, LP_INVALID_ARGUMENT for a NULL / zero-length
 * out or a buffer too small.
 */
LpStatus lp_sldata_leave_frame(char* out, size_t out_len);

/*
 * lp_sldata_ping_frame — the SLData ping frame
 * (SlData.pingFrame), pure: "{\"ping\":true}". Returns
 * LP_OK, LP_INVALID_ARGUMENT for a NULL / zero-length
 * out or a buffer too small.
 */
LpStatus lp_sldata_ping_frame(char* out, size_t out_len);

/*
 * lp_sldata_spatial_frame — the spatial frame
 * (SlData.spatialFrame), pure: speaker pos/heading +
 * listener pos/heading, global centimetres + scaled
 * quaternions. Exact shape:
 * {"sp":{"x":..,"y":..,"z":..},"sh":{"x":..,"y":..,
 * "z":..,"w":..},"lp":{...},"lh":{...}}.
 * Returns LP_OK, LP_INVALID_ARGUMENT for a NULL
 * array/out, a zero-length out, or a buffer too small.
 */
LpStatus lp_sldata_spatial_frame(const int32_t sp[3],
                                 const int32_t sh[4],
                                 const int32_t lp[3],
                                 const int32_t lh[4],
                                 char* out, size_t out_len);

/*
 * lp_sldata_mute_frame — the per-peer mute frame
 * (SlData.muteFrame), pure: {"m":{"<uuid>":true/false}}.
 * This is the LOCAL user's personal mute — the wire
 * half of lp_voice_set_peer_muted. Returns LP_OK,
 * LP_INVALID_ARGUMENT for a NULL/empty agent_id, a
 * NULL / zero-length out, or a buffer too small.
 */
LpStatus lp_sldata_mute_frame(const char* agent_id,
                              int32_t muted, char* out,
                              size_t out_len);

/*
 * lp_sldata_gain_frame — the per-peer gain frame
 * (SlData.gainFrame), pure: {"ug":{"<uuid>":<int>}}.
 * initial_join selects the viewer's x200 join scale
 * vs the x220 slider scale (0.5 -> 100 on join,
 * 110 from the slider — the viewer's quirk,
 * preserved deliberately). Returns LP_OK,
 * LP_INVALID_ARGUMENT for a NULL/empty agent_id, a
 * NULL / zero-length out, a non-finite volume, or a
 * buffer too small.
 */
LpStatus lp_sldata_gain_frame(const char* agent_id,
                              float volume, int32_t initial_join,
                              char* out, size_t out_len);

/*
 * lp_sldata_global_pos — region-local metres to global
 * centimetres (SlData.GlobalPos.fromLocal), pure.
 * Computed in double: region origins reach ~256 000 m,
 * where float's 24-bit mantissa can no longer resolve
 * a centimetre. Returns LP_OK, LP_INVALID_ARGUMENT
 * for a NULL out_xyz or a non-finite origin/local.
 */
LpStatus lp_sldata_global_pos(double region_origin_x_m,
                              double region_origin_y_m,
                              float local_x, float local_y,
                              float local_z, int32_t out_xyz[3]);

/*
 * lp_sldata_heading — a unit quaternion scaled by 100
 * (SlData.Heading.fromQuaternion), pure: (q * 100)
 * rounded to integers. Returns LP_OK,
 * LP_INVALID_ARGUMENT for a NULL q/out_xyzw or a
 * non-finite component.
 */
LpStatus lp_sldata_heading(const float q[4],
                           int32_t out_xyzw[4]);

/*
 * lp_sldata_compute_level — mixer power to UI level in
 * [0,1], the viewer's curve (SlData.computeLevel),
 * pure: 0 when !vad and power <= 0, else
 * (0.18 + power * 0.005) clamped to [0,1]. The stub
 * computes it. Returns the level; NaN power reads as
 * 0 (the curve never produces a NaN on the wire).
 */
float lp_sldata_compute_level(float power_raw, int32_t vad);

/*
 * lp_sldata_is_speaking — the speaking flag for a level
 * (SlData.isSpeaking), pure: vad, or level >= 0.3.
 * Returns 1/0.
 */
int32_t lp_sldata_is_speaking(float level, int32_t vad);

/*
 * lp_sldata_parse_inbound — parse one inbound SLData
 * message into events (SlData.parseInbound), pure: the
 * stub computes it. Unknown keys and malformed entries
 * are skipped, never thrown — the channel must survive
 * a server frame this client predates. A non-canonical
 * agent-id key is skipped like any malformed entry.
 * Events are emitted in parse order: for one peer entry,
 * join, then leave, then level; "m" / "ug" map entries
 * in key order. Returns LP_OK and writes the event
 * count (0 for garbage / non-JSON input — never an
 * error); LP_INVALID_ARGUMENT for a NULL text/out, a
 * NULL out_count, or a capacity too small for the
 * events parsed.
 */
LpStatus lp_sldata_parse_inbound(const char* text,
                                 LpSlDataInboundEvent* out,
                                 size_t capacity,
                                 size_t* out_count);

/*
 * lp_voice_default_stun_count — how many grid-default
 * STUN servers IceServerConfig.defaultStunServers
 * returns for a grid key, pure: agni 3, every other
 * non-blank grid 2, NULL/blank 0 (the platform
 * engine's own defaults, if any, then apply). The
 * stub computes it.
 */
int32_t lp_voice_default_stun_count(const char* grid_key);

/*
 * lp_voice_default_stun_server — the i-th grid-default
 * STUN URL (IceServerConfig.defaultStunServers), pure:
 * "stun:stun<N>.<grid>.secondlife.io:3478", N = index
 * + 1, grid lowercased and trimmed. Returns LP_OK,
 * LP_INVALID_ARGUMENT for a NULL/blank grid_key, an
 * index outside [0, count), or a NULL / zero-length /
 * too-small out. The stub computes it.
 */
LpStatus lp_voice_default_stun_server(const char* grid_key,
                                      int32_t index, char* out,
                                      size_t out_len);


/* ------------------------------------------------------------------ */
/* U-32 voice media engine (design §6 / §14) — mirror cycle 70.       */
/*                                                                      */
/* The trunk landed the Android engine SPEC + the pure APM resolver    */
/* (VoiceApmConfig.kt + VoiceApmConfigTest.kt 8/8, session 272,        */
/* Linkpoint-Android remote main aee881cb); the AndroidVoiceEngine     */
/* adapter itself is NOT written yet (no WebRTC AAR on disk) — this    */
/* section mirrors the spec + resolver now, the adapter when it        */
/* lands. The same standing holds here: no WebRTC engine exists in    */
/* this repo, no native lib is linked, and the header remains a        */
/* documented target contract the base-side export must satisfy       */
/* (the base has NO APM plan / no engine half and NO exported C ABI   */
/* yet — no @CName exports, no generated header, no .so).             */
/*                                                                      */
/* THE PLAN. VoiceApmConfig is the pure settings-to-native-APM-Config  */
/* mapping: what an engine feeds its libwebrtc                         */
/* `webrtc::AudioProcessing::Config`, derived purely from the U-62     */
/* LpVoiceProcessingSettings by the viewer mapping — the official      */
/* viewer's `LLWebRTCImpl::setAudioConfig` (indra/llwebrtc/           */
/* llwebrtc.cpp:579-612 @ cf586871, re-captured @ a0d172be4421666b613   */
/* 56b1694b04ea036d59f91, Dec 1, 2026, session 272 spec-capture).      */
/* No DSP lives here and no `org.webrtc` type is referenced: the      */
/* Java SDK has NO `AudioProcessingConfig` class (verified absent     */
/* from WebRTC main, session 272 — do not spec it), so each engine    */
/* applies this plan through its own factory (Android: a custom       */
/* `AudioProcessingFactory` feeding the native Config; Linux: the     */
/* engine's own factory feeding the native Config the same way).      */
/* The plan is the shared contract so every platform's engine         */
/* applies the same viewer-faithful values.                           */
/*                                                                      */
/* THE MAPPING (verbatim from the trunk, field for field):             */
/*  - `mEchoCancellation` -> `echo_canceller.enabled`;                */
/*    `mobile_mode` stays false — the viewer never enables it.        */
/*  - `mAGC` -> `gain_controller2.enabled`; `gain_controller1` is     */
/*    ALWAYS false (AGC2 replaces AGC1) and `adaptive_digital` is     */
/*    ALWAYS true when AGC2 is on.                                    */
/*  - NS level NONE / 1..4 -> disabled / kLow / kModerate / kHigh /   */
/*    kVeryHigh; NONE disables `noise_suppression` and no level       */
/*    applies.                                                         */
/*  - `high_pass_filter` + `transient_suppression` are ALWAYS true.   */
/*  - The pipeline is ALWAYS multi-channel render + capture, and      */
/*    the ProcessingConfig is ALWAYS 48,000 Hz, 2 channels (input /   */
/*    output / reverse) — the 48 kHz stereo Opus path.                */
/*  - The viewer also disables built-in (hardware) NS/AGC/AEC         */
/*    entirely (`workerDisableBuiltInAudioProcessing`) and runs        */
/*    software APM only, with a custom capture post-processor         */
/*    (gain ramping, mic energy) — the trunk follows that line;       */
/*    this plan carries the software-APM values only.                 */
/*                                                                      */
/* THE BOUNDARY (VoiceEngine.kt, session 270/272 — the core relies    */
/* on every point; the Linux engine honours the same contract):       */
/*  1. WHICH CALL APPLIES THE PLAN — `lp_voice_processing_apply`     */
/*     (cycle 18) is the call: the core hands the U-62 settings to    */
/*     the engine, and the engine applies the resolved plan when the   */
/*     peer connection is created and again whenever the settings      */
/*     change. There is NO second apply symbol here. Until an engine   */
/*     is installed the call fails LP_NOT_LINKED (cycle 18 stub).     */
/*  2. FACTORY / ADM / APM CONSTRUCTION — the engine constructs its   */
/*     peer-connection factory once, selects its audio device module  */
/*     (ADM) at factory construction, and installs its audio-         */
/*     processing factory feeding the native Config from this plan.   */
/*     No factory symbol, no ADM symbol and no APM-construction       */
/*     symbol is declared here: the factory, the ADM and the APM      */
/*     factory are engine-internal. The Linux engine selects its ADM  */
/*     the same way (its own audio backend at factory construction);  */
/*     the ADM is never a core call and never a C-ABI symbol.         */
/*  3. INSTALL POINT — the app installs the engine on                 */
/*     `ViewerSession.voice.engine` at startup, after the native      */
/*     library loads (Android: `System.loadLibrary                   */
/*     ("jingle_peerconnection_so")` probe; Linux: the platform       */
/*     engine library probe at the same point). Absent -> no engine:  */
/*     `lp_voice_engine_installed` (cycle 69) writes 0 with LP_OK    */
/*     and joins fail cleanly with "No voice engine installed",      */
/*     exactly as U-10 specifies — `lp_voice_join_local` /            */
/*     `lp_voice_join_multiagent` return LP_NOT_LINKED.               */
/*  4. MANDATORY ORDER (the core's, VoiceChannelSession) — the        */
/*     engine is only ever driven in this order: parcel check ->      */
/*     peer connection -> `SLData` data channel BEFORE `createOffer`  */
/*     -> mic track -> munged offer -> provision POST -> answer ->    */
/*     ICE trickle only after the answer. The order is a REAL-.so    */
/*     check (the stub has no engine to order); see the cycle-69     */
/*     harness note.                                                  */
/*  5. BUNDLING — the engine MUST set max-bundle-equivalent bundling  */
/*     explicitly at peer-connection creation, with Unified Plan SDP  */
/*     and RTCP mux required; it must NEVER rely on a platform        */
/*     default. This is stated in platform-neutral terms on purpose:  */
/*     the bundle-policy trap is JAVA-SDK-specific (`RTCConfiguration`*/
/*     defaults are already `rtcpMuxPolicy=REQUIRE` and               */
/*     `sdpSemantics=UNIFIED_PLAN`, but `bundlePolicy` defaults to    */
/*     `BALANCED` — the trunk sets `BundlePolicy.MAXBUNDLE`           */
/*     explicitly; the viewer relies on the native defaults and sets  */
/*     neither) and does NOT transfer to Linux: no Java default is    */
/*     claimed for the Linux engine, only the obligation itself.      */
/*     `lp_voice_engine_requires_max_bundle` pins it (always 1).     */
/*  6. HARDWARE PROCESSING OFF — the viewer disables built-in         */
/*     hardware NS/AGC/AEC entirely and runs software APM only; the   */
/*     Linux engine does the same. `lp_voice_apm_hardware_           */
/*     processing_off` pins it (always 1). The custom capture         */
/*     post-processor (gain ramping, mic energy) is engine-side; its  */
/*     stop delay is LP_VOICE_MIC_CAPTURE_STOP_DELAY_MS (40 ms,      */
/*     viewer `MIC_CAPTURE_STOP_DELAY_MS`).                           */
/*  7. PER-PARTICIPANT VOLUME — rides `lp_voice_set_peer_volume`     */
/*     (cycle 69, the x220 slider) on the viewer-model topology       */
/*     (one peer connection / audio track per participant); if        */
/*     several participants arrive in one mixed track they cannot be  */
/*     separated locally and per-participant gain stays server-side   */
/*     (the mixer's `"ug"` gain maps, U-10). Spatial falloff rides   */
/*     the engine's per-track volume on that topology, with the       */
/*     SLData position ticker (100 ms) and the `"ug"` maps as the     */
/*     fallback; occlusion stays U-10/U-32 future work (no           */
/*     engine-side occlusion API exists). No volume symbol is added   */
/*     here — the cycle-69 symbol is the surface.                     */
/*                                                                      */
/* DELIBERATELY NOT DECLARED: no WebRTC engine / audio symbol (no     */
/* peer-connection, createOffer, setLocalDescription, setRemote-       */
/* Description, data-channel or mic-track symbol — those live behind  */
/* the engine boundary, driven only through the cycle-69 lp_voice_*   */
/* signaling surface); no decoder symbol; no D-Bus transport symbol;  */
/* no TrustRank symbol here (cycle 18 already declared it); no ADM /  */
/* factory / AudioProcessingConfig symbol (see 2 above — the Java SDK */
/* has no AudioProcessingConfig class, do not spec it); no capture    */
/* post-processor symbol (engine-side); no lip-sync symbol (U-71).    */
/*                                                                      */
/* FREEZE DELTA (PROPOSED-ONLY, the claim owns the freeze): +4         */
/* counted names — lp_voice_apm_from_settings,                        */
/* lp_voice_apm_defaults, lp_voice_engine_requires_max_bundle,        */
/* lp_voice_apm_hardware_processing_off. The SunShadowOptions         */
/* FloatArray equals() KDoc note in the trunk commit (aee881cb) is    */
/* trunk-only, NOT a mirror item — no symbol, no change here.         */
/*                                                                      */
/* TRAPS PINNED (do not "fix" them): AGC1 is ALWAYS false even when   */
/* AGC2 is off — the viewer never enables it; adaptive_digital is     */
/* ALWAYS true (the trunk sets it unconditionally, not only when      */
/* AGC2 is on — the native default is headroom 5 dB, max_gain 50 dB,  */
/* initial_gain 15 dB); NS NONE disables the component and carries    */
/* NO level (null in the trunk, LP_APM_NS_NONE here); the out-of-     */
/* range level coerce is defensive only — the U-62 parse already      */
/* clamps on parse and the constructor default is in range; the       */
/* 48 kHz / 2-channel ProcessingConfig is a constant, never a knob;   */
/* the Java bundlePolicy BALANCED default is NOT a Linux fact.        */
/* ------------------------------------------------------------------ */

/* The viewer's ProcessingConfig: 48,000 Hz, 2 channels (the 48 kHz
 * stereo Opus path). Constants, never knobs. */
#define LP_VOICE_APM_SAMPLE_RATE_HZ 48000
#define LP_VOICE_APM_CHANNELS 2

/* The viewer's custom capture post-processor stop delay
 * (MIC_CAPTURE_STOP_DELAY_MS, llwebrtc.cpp): the engine honours
 * it; it is not a shell setting. */
#define LP_VOICE_MIC_CAPTURE_STOP_DELAY_MS 40

/* LpVoiceApmNsLevel — `webrtc::AudioProcessing::Config::
 * NoiseSuppression::Level` (kLow / kModerate / kHigh / kVeryHigh).
 * Values are identical to the LP_VOICE_NS_* levels (cycle 18);
 * LP_APM_NS_NONE (0) means NO level applies because the component
 * is disabled — it is not a native level. */
typedef enum LpVoiceApmNsLevel {
    LP_APM_NS_NONE = 0,       /* noise_suppression disabled */
    LP_APM_NS_LOW = 1,        /* kLow */
    LP_APM_NS_MODERATE = 2,   /* kModerate */
    LP_APM_NS_HIGH = 3,       /* kHigh */
    LP_APM_NS_VERY_HIGH = 4   /* kVeryHigh */
} LpVoiceApmNsLevel;

/* LpVoiceApmConfig — mirrors core/voice/VoiceApmConfig.kt
 * exactly (session 272): the platform-neutral voice APM plan an
 * engine feeds its libwebrtc `webrtc::AudioProcessing::Config`.
 * The viewer initial Config is echo on, AGC1 off, AGC2 on with
 * adaptive_digital, high-pass on, NS on at kVeryHigh, transient
 * on, pipeline multi-channel render+capture, 48 kHz 2-channel. */
typedef struct LpVoiceApmConfig {
    int32_t echo_canceller_enabled;         /* echo_canceller.enabled */
    int32_t echo_canceller_mobile_mode;     /* always 0 */
    int32_t gain_controller1_enabled;       /* always 0 */
    int32_t gain_controller2_enabled;       /* gain_controller2.enabled */
    int32_t gain_controller2_adaptive_digital; /* always 1 */
    int32_t high_pass_filter_enabled;       /* always 1 */
    int32_t transient_suppression_enabled;  /* always 1 */
    int32_t noise_suppression_enabled;      /* 0 only at level None */
    LpVoiceApmNsLevel noise_suppression_level; /* kLow..kVeryHigh; NONE at 0 */
    int32_t pipeline_multi_channel_render;  /* always 1 */
    int32_t pipeline_multi_channel_capture; /* always 1 */
    int32_t sample_rate_hz;                 /* always 48000 */
    int32_t channels;                       /* always 2 */
} LpVoiceApmConfig;

/*
 * lp_voice_apm_from_settings — builds the APM plan from the U-62
 * settings by the viewer mapping above (VoiceApmConfig.fromSettings),
 * pure: the stub computes it. An out-of-range noise level is coerced
 * into 0..4 (below -> NONE, above -> VERY_HIGH) instead of failing —
 * the U-62 parse already clamps, so this is defensive only. Returns
 * LP_OK; LP_INVALID_ARGUMENT for a NULL settings or a NULL out.
 */
LpStatus lp_voice_apm_from_settings(
        const LpVoiceProcessingSettings* settings,
        LpVoiceApmConfig* out);

/*
 * lp_voice_apm_defaults — the viewer initial Config (VoiceApmConfig
 * from VoiceProcessingSettings.DEFAULT: echo on, AGC on, NS VeryHigh),
 * pure: the stub computes it. Returns LP_OK; LP_INVALID_ARGUMENT
 * for a NULL out.
 */
LpStatus lp_voice_apm_defaults(LpVoiceApmConfig* out);

/*
 * lp_voice_engine_requires_max_bundle — the bundling obligation in
 * platform-neutral terms (boundary point 5): the engine MUST set
 * max-bundle-equivalent bundling explicitly at peer-connection
 * creation, with Unified Plan SDP and RTCP mux required, and must
 * NEVER rely on a platform default. Pure, always 1. The Java-SDK
 * bundlePolicy BALANCED default is Java-SDK-specific and is NOT
 * claimed for the Linux engine.
 */
int32_t lp_voice_engine_requires_max_bundle(void);

/*
 * lp_voice_apm_hardware_processing_off — the hardware-processing
 * line (boundary point 6): the viewer disables built-in hardware
 * NS/AGC/AEC entirely and runs software APM only, with a custom
 * capture post-processor. Pure, always 1.
 */
int32_t lp_voice_apm_hardware_processing_off(void);

/* ================================================================== */
/* Phase 6 XR spike, step 1 — the XR seam (design §9 / §14 U-33,      */
/* mirror cycle 71). The design-first spec IS complete (NEW-VERSION-  */
/* DESIGN.md §9, session 274, Dec 2, 2026); the Android trunk seam   */
/* code was still in flight/uncommitted when this contract was        */
/* written, so this section mirrors the DESIGN spec, not the trunk    */
/* files — cycle 72 re-verifies against the landed trunk. The trunk   */
/* xr/ files were read read-only as a reference for exact constants   */
/* and test vectors only.                                             */
/*                                                                     */
/* What this section IS: the pure seam — per-eye view/projection      */
/* math (XrCameraRig), the session state machine (XrSessionController) */
/* and the runtime-probe surface (XrRuntimeProbe + the honest          */
/* no-runtime stub). Pure C, no OpenXR SDK, no native OpenXR calls,   */
/* no loader: the stub computes the pure resolvers and the state       */
/* machine for real, and the probe answers Absent honestly on this    */
/* machine.                                                            */
/*                                                                     */
/* What is DELIBERATELY NOT declared here: no native session /        */
/* swapchain symbol (bridge step 2, device-gated), no controller-      */
/* profile symbol, no loader symbol, no swapchain-images-as-           */
/* Filament-targets symbol, no in-headset UI symbol, no Cardboard /   */
/* GVR symbol anywhere (design §9: OpenXR is the only VR path).       */
/*                                                                     */
/* Standing fact (unchanged): the base has NO exported C ABI yet —    */
/* no @CName exports, no generated header, no .so. This header        */
/* remains a documented target contract the base-side export must     */
/* satisfy; label it so, never fake a link.                           */
/*                                                                     */
/* Conventions (design §9, pinned — do not re-derive them):           */
/* - SL world, z-up, metres. Identity head orientation looks along    */
/*   +X with up +Z — the trunk orbit camera's convention               */
/*   (WorldRenderer yaw 0 = +X, lookAt up (0,0,1)).                   */
/* - Orientation is a quaternion [x, y, z, w], the same convention    */
/*   as Environment.directionFrom, which rotates +X.                  */
/* - forward = q·(1,0,0), up = q·(0,0,1), right = q·(0,1,0);          */
/*   (forward, right, up) is right-handed (forward × right = up).     */
/* - Left eye is head − (IPD/2)·right, right eye head +               */
/*   (IPD/2)·right; eye target = eye position + forward — the exact   */
/*   triple Filament's Camera.lookAt(eye, target, up) takes.          */
/* - Default IPD 0.064 m is the trunk FALLBACK ONLY — the live path   */
/*   uses the per-eye poses from xrLocateViews verbatim (the runtime  */
/*   already applies the wearer's IPD); the IPD split exists for the  */
/*   flat fallback and procedural poses only.                         */
/* - Projection is the standard asymmetric frustum in OpenGL clip     */
/*   convention (near → NDC z −1, far → +1), row-major double[16].    */
/* - Flat mode (no session): both eyes take the orbit camera's        */
/*   eye/target/up, so XR is a second presentation of the one world,  */
/*   never a second world pipeline — and the rig NEVER re-derives     */
/*   the flat projection (the symmetric helper is the per-eye          */
/*   symmetric fallback only).                                         */
/* - Loader is Khronos 1.1.65, staged at                              */
/*   ~/workspace/tools/openxr/v1.1.65/                                 */
/*   (openxr_loader_for_android-1.1.65.aar); trunk minSdk 26 >        */
/*   loader AAR 24. Graphics binding is Vulkan                        */
/*   (XrGraphicsBindingVulkanKHR); reference space is LOCAL.          */
/* - The controller owns no native handle — the native session        */
/*   (bridge step 2) attaches behind it on a device.                  */
/* ================================================================== */

/* XR seam constants. */
#define LP_XR_DEFAULT_IPD_METERS 0.064
#define LP_XR_LOADER_VERSION "1.1.65"
#define LP_XR_FLAT_VERTICAL_FOV_DEGREES 60.0
#define LP_XR_NO_RUNTIME_REASON "No XR runtime found on this device"

/* LpXrEye — which eye a view is for. */
typedef enum LpXrEye {
    LP_XR_EYE_LEFT = 0,
    LP_XR_EYE_RIGHT = 1
} LpXrEye;

/* LpXrGraphicsBinding — the pinned graphics binding (design §9:
 * Vulkan, XrGraphicsBindingVulkanKHR — Filament on Vulkan). The
 * enum has one value by design: the binding is DECIDED, not a knob. */
typedef enum LpXrGraphicsBinding {
    LP_XR_GRAPHICS_BINDING_VULKAN = 0
} LpXrGraphicsBinding;

/* LpXrReferenceSpace — the pinned reference space (design §9:
 * LOCAL). One value by design. */
typedef enum LpXrReferenceSpace {
    LP_XR_REFERENCE_SPACE_LOCAL = 0
} LpXrReferenceSpace;

/* LpXrFov — a runtime per-eye XrFovf: angles in radians; left/down
 * are negative (XrFovf convention). */
typedef struct LpXrFov {
    double angle_left;
    double angle_right;
    double angle_up;
    double angle_down;
} LpXrFov;

/* LpXrEyeView — one eye's lookAt triple, ready for a Filament
 * camera: eye, target = eye + forward, up. */
typedef struct LpXrEyeView {
    double eye[3];
    double target[3];
    double up[3];
} LpXrEyeView;

/* LpXrSessionState — the session lifecycle states. Only the edges
 * in the controller functions below exist. */
typedef enum LpXrSessionState {
    LP_XR_STATE_IDLE = 0,
    LP_XR_STATE_PROBING = 1,
    LP_XR_STATE_NO_RUNTIME = 2,
    LP_XR_STATE_READY = 3,
    LP_XR_STATE_SESSION_RUNNING = 4,
    LP_XR_STATE_SESSION_STOPPED = 5,
    LP_XR_STATE_ERROR = 6
} LpXrSessionState;

/* LpXrProbeKind — the probe result kinds (XrProbeResult). */
typedef enum LpXrProbeKind {
    LP_XR_PROBE_PRESENT = 0,
    LP_XR_PROBE_ABSENT = 1,
    LP_XR_PROBE_LOADER_MISSING = 2,
    LP_XR_PROBE_ERROR = 3
} LpXrProbeKind;

/* LpXrProbeResult — one probe outcome. runtime_name is set only
 * for PRESENT; reason carries the Absent / LoaderMissing / Error
 * text; xr_result is the native probe's XrResult code when one ran,
 * and has_xr_result is 0 when no native probe ran — 0 means "no
 * code reported", never an invented one (the shipped stub probe
 * returns Absent with has_xr_result == 0). kind ERROR is the C
 * form of the Kotlin "probe throws" rule: a probe that cannot run
 * reports ERROR with the failure in reason, and the controller
 * latches ERROR with last_error set instead of propagating. */
typedef struct LpXrProbeResult {
    LpXrProbeKind kind;
    char runtime_name[256];
    char reason[512];
    int32_t has_xr_result;
    int32_t xr_result;
} LpXrProbeResult;

/* LpXrProbeFn — the probe surface the native bridge implements
 * (nativeProbeRuntime). The controller calls it with probe_ctx and
 * takes the returned result by value; it must not return an
 * uninitialised struct. A probe that fails to run returns kind
 * LP_XR_PROBE_ERROR (never a crash, never an invented code). */
typedef LpXrProbeResult (*LpXrProbeFn)(void* probe_ctx);

/* LpXrSessionController — opaque. The controller owns no native
 * handle; the native session (bridge step 2) attaches behind it
 * on a device. Created by lp_xr_controller_create, freed by
 * lp_xr_controller_destroy. */
typedef struct LpXrSessionController LpXrSessionController;

/* lp_xr_graphics_binding — the pinned binding, pure, always
 * LP_XR_GRAPHICS_BINDING_VULKAN. */
LpXrGraphicsBinding lp_xr_graphics_binding(void);

/* lp_xr_reference_space — the pinned reference space, pure, always
 * LP_XR_REFERENCE_SPACE_LOCAL. */
LpXrReferenceSpace lp_xr_reference_space(void);

/*
 * lp_xr_rotate_vector — rotates v by quaternion q ([x, y, z, w]).
 * q is normalised first, so a non-unit quaternion still rotates
 * correctly, and a zero-norm quaternion is the identity (XrCameraRig.
 * rotateVector). Returns LP_OK; LP_INVALID_ARGUMENT for a NULL
 * pointer or a non-finite component.
 */
LpStatus lp_xr_rotate_vector(const double q[4], const double v[3],
                             double out[3]);

/*
 * lp_xr_eye_view — one eye's view from a head pose (XrCameraRig.
 * eyeView). head_position is metres in SL world, head_orientation
 * a [x, y, z, w] quaternion; ipd_meters must be >= 0 (default
 * LP_XR_DEFAULT_IPD_METERS when the runtime supplies no per-eye
 * poses — fallback only, see the section header). Pure: the stub
 * computes it. Returns LP_OK; LP_INVALID_ARGUMENT for a NULL
 * pointer, a non-finite pose component, or a negative / non-finite
 * IPD.
 */
LpStatus lp_xr_eye_view(const double head_position[3],
                        const double head_orientation[4],
                        LpXrEye eye, double ipd_meters,
                        LpXrEyeView* out);

/*
 * lp_xr_flat_eye_views — flat mode (XrCameraRig.flatEyeViews):
 * both eyes take the orbit camera's eye/target/up, so XR is a
 * second presentation of the one world. Pure: the stub computes
 * it. Returns LP_OK; LP_INVALID_ARGUMENT for a NULL pointer or a
 * non-finite component.
 */
LpStatus lp_xr_flat_eye_views(const double eye[3],
                              const double target[3],
                              const double up[3],
                              LpXrEyeView* out_left,
                              LpXrEyeView* out_right);

/*
 * lp_xr_fov_to_projection — the asymmetric-frustum 4x4 from a
 * runtime per-eye FOV plus near/far (both > 0, far > near),
 * row-major double[16], OpenGL clip convention (XrCameraRig.
 * fovToProjection). Pure: the stub computes it. Returns LP_OK;
 * LP_INVALID_ARGUMENT for a NULL pointer, a non-finite FOV,
 * 0 < near < far violated, or a frustum that does not span
 * (right <= left or top <= bottom).
 */
LpStatus lp_xr_fov_to_projection(const LpXrFov* fov, double near,
                                 double far, double out[16]);

/*
 * lp_xr_symmetric_projection — the symmetric projection from a
 * vertical FOV (radians) + aspect (XrCameraRig.symmetricProjection).
 * The flat world's shape is 60 degrees vertical (WorldRenderer
 * setProjection(60.0, aspect, ...)); this is the per-eye symmetric
 * fallback only — the rig never re-derives the flat camera's
 * projection. Pure: the stub computes it. Returns LP_OK;
 * LP_INVALID_ARGUMENT for a NULL pointer, a vertical FOV outside
 * (0, PI), a non-positive / non-finite aspect, or 0 < near < far
 * violated.
 */
LpStatus lp_xr_symmetric_projection(double vertical_fov_radians,
                                    double aspect, double near,
                                    double far, double out[16]);

/*
 * lp_xr_project — projects a view-space point through a row-major
 * 4x4 to NDC, dividing by w (XrCameraRig.project). Pure: the stub
 * computes it. Returns LP_OK; LP_INVALID_ARGUMENT for a NULL
 * pointer or a projection w of 0 / non-finite.
 */
LpStatus lp_xr_project(const double m[16], double x, double y,
                       double z, double out_ndc[3]);

/*
 * lp_xr_probe_no_runtime — the shipped stub probe (NoRuntimeXrProbe):
 * returns Absent(LP_XR_NO_RUNTIME_REASON, no XrResult code) — the
 * Kotlin form of the oracle's probe behaviour (XR-NOTES.md: on
 * non-XR devices the probe returns a non-zero XrResult and the
 * activity shows "No XR runtime found" with a Back button, never a
 * crash). No loader, no runtime, no native probe ran on this
 * machine, so has_xr_result is 0 — no code is invented. Pure: the
 * stub computes it. Returns LP_OK; LP_INVALID_ARGUMENT for a NULL
 * out.
 */
LpStatus lp_xr_probe_no_runtime(LpXrProbeResult* out);

/*
 * lp_xr_controller_create — creates the session state machine
 * (XrSessionController) bound to a probe function. The probe is
 * called only from lp_xr_controller_probe_runtime, never at
 * create time. Returns LP_OK; LP_INVALID_ARGUMENT for a NULL
 * probe or a NULL out; LP_NOT_LINKED only if the controller
 * allocation itself fails (no fitting status exists yet). The
 * controller starts in IDLE with no runtime name and no last error.
 */
LpStatus lp_xr_controller_create(LpXrProbeFn probe, void* probe_ctx,
                                 LpXrSessionController** out);

/* lp_xr_controller_destroy — frees a controller. A NULL handle is
 * a no-op returning LP_OK. */
LpStatus lp_xr_controller_destroy(LpXrSessionController* controller);

/*
 * lp_xr_controller_probe_runtime — IDLE --probeRuntime--> PROBING
 * --> READY | NO_RUNTIME | ERROR. A Present probe sets the runtime
 * name and lands READY; Absent / LoaderMissing clear the name and
 * land NO_RUNTIME; an ERROR probe latches ERROR with last_error set
 * (the failure is state, never thrown). Returns LP_OK on a legal
 * transition; LP_ILLEGAL_STATE when the controller is not IDLE;
 * LP_INVALID_ARGUMENT for a NULL handle.
 */
LpStatus lp_xr_controller_probe_runtime(LpXrSessionController* controller);

/*
 * lp_xr_controller_begin_session — READY --beginSession-->
 * SESSION_RUNNING. Returns LP_OK; LP_ILLEGAL_STATE when not READY;
 * LP_INVALID_ARGUMENT for a NULL handle.
 */
LpStatus lp_xr_controller_begin_session(LpXrSessionController* controller);

/*
 * lp_xr_controller_end_session — SESSION_RUNNING --endSession-->
 * SESSION_STOPPED. Returns LP_OK; LP_ILLEGAL_STATE when not
 * SESSION_RUNNING; LP_INVALID_ARGUMENT for a NULL handle.
 */
LpStatus lp_xr_controller_end_session(LpXrSessionController* controller);

/*
 * lp_xr_controller_reset — NO_RUNTIME | SESSION_STOPPED | ERROR
 * --reset--> IDLE, clearing the runtime name and the last error.
 * Returns LP_OK; LP_ILLEGAL_STATE from any other state;
 * LP_INVALID_ARGUMENT for a NULL handle.
 */
LpStatus lp_xr_controller_reset(LpXrSessionController* controller);

/* lp_xr_controller_state — reads the current state. Returns LP_OK;
 * LP_INVALID_ARGUMENT for a NULL handle or a NULL out. */
LpStatus lp_xr_controller_state(const LpXrSessionController* controller,
                                LpXrSessionState* out);

/*
 * lp_xr_controller_runtime_name — copies the runtime name from the
 * last successful probe into buf (NUL-terminated, truncated to
 * buf_len - 1); empty before any probe, after a reset, and after an
 * Absent / LoaderMissing probe. Returns LP_OK; LP_INVALID_ARGUMENT
 * for a NULL handle, a NULL buf, or a buf_len of 0.
 */
LpStatus lp_xr_controller_runtime_name(
        const LpXrSessionController* controller,
        char* buf, size_t buf_len);

/*
 * lp_xr_controller_last_error — copies the probe failure that put
 * the controller in ERROR into buf (NUL-terminated, truncated);
 * empty unless the state is ERROR. Returns LP_OK;
 * LP_INVALID_ARGUMENT for a NULL handle, a NULL buf, or a buf_len
 * of 0.
 */
LpStatus lp_xr_controller_last_error(
        const LpXrSessionController* controller,
        char* buf, size_t buf_len);


#ifdef __cplusplus
}
#endif

#endif /* LINKPOINT_BASE_H */
