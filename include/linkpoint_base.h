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

/* lp_logout — end the session on the grid (best effort) and release
 * the session handle. Safe to call with NULL (no-op). */
void lp_logout(void);

/* lp_base_version — the shared core's version string ("0.1.0"). */
const char* lp_base_version(void);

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
 *   - No SH-ambient call. E-6 is half-wired by design decision
 *     pending: sunAmbient carries the cloudShadow raise into water
 *     ambient + IBL intensity, but NOT into the SH irradiance
 *     colours (DynamicSH.evalSample takes no ambient input).
 *     Closing E-6 needs a design decision on SH ambient, not a
 *     symbol — do not invent one here.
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

#ifdef __cplusplus
}
#endif

#endif /* LINKPOINT_BASE_H */
