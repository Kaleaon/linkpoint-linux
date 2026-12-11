/*
 * background_session_harness — non-Qt check of mirror
 * cycle-426 sub-chunk A (Android e2584fd5 background
 * session / notifications / auto-relogin). Pure resolvers
 * computed FOR REAL by the stub; no tray/session/socket
 * verb (D-C426-1). Linux translation: tray + freedesktop
 * notifications + logind inhibitor, never Android service.
 */
#include <cstdio>
#include <cstring>
#include <string>
#include "linkpoint_base.h"
static int failures = 0, checks = 0;
static void ck(const char* n, long long got, long long want) {
    checks++; const int ok = got == want;
    std::printf("  [%s] %s\n", ok ? "ok" : "FAIL", n);
    if (!ok) { std::printf("      got %lld want %lld\n", got, want); failures++; }
}
static void cks(const char* n, const char* got, const char* want) {
    checks++; const int ok = got && std::strcmp(got, want) == 0;
    std::printf("  [%s] %s\n", ok ? "ok" : "FAIL", n);
    if (!ok) { std::printf("      got [%s] want [%s]\n", got ? got : "(null)", want); failures++; }
}
int main() {
    /* Defaults / keys (pins) */
    LpBgPrefs p{};
    ck("prefs st", lp_bg_prefs_default(&p), LP_OK);
    ck("auto default ON", p.auto_reconnect, 1);
    ck("im default ON", p.notify_im_group, 1);
    ck("local default OFF", p.notify_local_chat, 0);
    ck("keep default ON", p.keep_connection, 1);
    ck("prefs null", lp_bg_prefs_default(nullptr), LP_INVALID_ARGUMENT);
    cks("key auto", LP_BG_PREF_AUTO_RECONNECT_KEY, "auto_reconnect");
    cks("key im", LP_BG_PREF_NOTIFY_IM_GROUP_KEY, "notify_im_group");
    cks("key local", LP_BG_PREF_NOTIFY_LOCAL_CHAT_KEY, "notify_local_chat");
    cks("key keep", LP_BG_PREF_KEEP_CONNECTION_KEY, "keep_wifi_on");
    ck("keep no toggle", LP_BG_KEEP_CONNECTION_HAS_TOGGLE, 0);
    ck("toggle count", LP_BG_TOGGLE_COUNT, 3);
    ck("max attempts", LP_BG_MAX_ATTEMPTS, 10);
    ck("delay", LP_BG_ATTEMPT_DELAY_MS, 3000);
    ck("poll", LP_BG_ATTEMPT_POLL_MS, 500);
    ck("wait cap", LP_BG_ATTEMPT_WAIT_CAP_MS, 45000);
    cks("start last", LP_BG_START_LOCATION, "last");
    cks("reconnecting", LP_BG_STATUS_RECONNECTING, "Reconnecting…");
    ck("fgs no counterpart", LP_BG_ANDROID_FGS_HAS_LINUX_COUNTERPART, 0);

    /* Toggles: verbatim titles/summaries/tags, persist->state */
    LpBgTogglePlan t{};
    ck("tog auto st", lp_bg_toggle_plan(0, 1, &t), LP_OK);
    cks("tog auto key", t.pref_key, "auto_reconnect");
    cks("tog auto title", t.title, "Auto-Reconnect After Network Change");
    cks("tog auto on", t.summary, LP_BG_TOGGLE_AUTO_ON);
    cks("tog auto tag", t.test_tag, "settings_auto_reconnect_toggle");
    ck("tog persist", t.persist, 1); ck("tog state", t.update_state, 1);
    lp_bg_toggle_plan(0, 0, &t); cks("tog auto off", t.summary, LP_BG_TOGGLE_AUTO_OFF);
    lp_bg_toggle_plan(1, 1, &t);
    cks("tog im title", t.title, "IM & Group Notifications in Background");
    cks("tog im on", t.summary, LP_BG_TOGGLE_IM_ON);
    cks("tog im tag", t.test_tag, "settings_notify_im_group_toggle");
    lp_bg_toggle_plan(1, 0, &t); cks("tog im off", t.summary, LP_BG_TOGGLE_IM_OFF);
    lp_bg_toggle_plan(2, 1, &t);
    cks("tog local title", t.title, "Local Chat Notifications in Background");
    cks("tog local on", t.summary, LP_BG_TOGGLE_LOCAL_ON);
    cks("tog local tag", t.test_tag, "settings_notify_local_chat_toggle");
    lp_bg_toggle_plan(2, 0, &t); cks("tog local off", t.summary, LP_BG_TOGGLE_LOCAL_OFF);
    ck("tog unknown", lp_bg_toggle_plan(3, 1, &t), LP_INVALID_ARGUMENT);
    ck("tog null", lp_bg_toggle_plan(0, 1, nullptr), LP_INVALID_ARGUMENT);

    /* Schedule gate */
    ck("sched ok", lp_bg_should_schedule(1,1,1,0,1,0,0,1), 1);
    ck("sched saved fallback", lp_bg_should_schedule(1,1,1,0,1,0,1,0), 1);
    ck("sched no secret", lp_bg_should_schedule(1,1,1,0,1,0,1,1), 0);
    ck("sched not was", lp_bg_should_schedule(0,1,1,0,1,0,0,0), 0);
    ck("sched not wants", lp_bg_should_schedule(1,0,1,0,1,0,0,0), 0);
    ck("sched pref off", lp_bg_should_schedule(1,1,0,0,1,0,0,0), 0);
    ck("sched job active", lp_bg_should_schedule(1,1,1,1,1,0,0,0), 0);
    ck("sched no grid", lp_bg_should_schedule(1,1,1,0,0,0,0,0), 0);
    ck("sched blank name", lp_bg_should_schedule(1,1,1,0,1,1,0,0), 0);

    /* Attempt plan */
    LpBgAttemptPlan a{};
    ck("attempt st", lp_bg_attempt_plan(0,1,1,LP_CONN_DISCONNECTED,1,&a), LP_OK);
    ck("attempt proceed", a.action, LP_BG_ATTEMPT_PROCEED);
    ck("attempt number 1", a.attempt_number, 1);
    ck("attempt delay", a.delay_ms, 3000);
    cks("attempt status", a.status_text, "Reconnecting…");
    cks("attempt start", a.start_location, "last");
    ck("attempt remember", a.remember, 1);
    cks("attempt mfa empty", a.mfa_token, "");
    ck("attempt tos", a.tos_accepted, 1);
    ck("attempt save passthrough 1", a.save_password, 1);
    lp_bg_attempt_plan(9,1,1,LP_CONN_DISCONNECTED,0,&a);
    ck("attempt 10 proceed", a.action, LP_BG_ATTEMPT_PROCEED);
    ck("attempt number 10", a.attempt_number, 10);
    ck("attempt save passthrough 0", a.save_password, 0);
    lp_bg_attempt_plan(10,1,1,LP_CONN_DISCONNECTED,0,&a);
    ck("attempt 11 stops", a.action, LP_BG_ATTEMPT_STOP);
    lp_bg_attempt_plan(-1,1,1,LP_CONN_DISCONNECTED,0,&a);
    ck("attempt -1 stops", a.action, LP_BG_ATTEMPT_STOP);
    lp_bg_attempt_plan(0,0,1,LP_CONN_DISCONNECTED,0,&a);
    ck("attempt unwanted stops", a.action, LP_BG_ATTEMPT_STOP);
    lp_bg_attempt_plan(0,1,0,LP_CONN_DISCONNECTED,0,&a);
    ck("attempt pref off stops", a.action, LP_BG_ATTEMPT_STOP);
    lp_bg_attempt_plan(0,1,1,LP_CONN_CONNECTED,0,&a);
    ck("attempt connected stops", a.action, LP_BG_ATTEMPT_STOP);
    lp_bg_attempt_plan(0,1,1,LP_CONN_RECONNECTING,0,&a);
    ck("attempt reconnecting proceeds", a.action, LP_BG_ATTEMPT_PROCEED);
    ck("attempt null", lp_bg_attempt_plan(0,1,1,0,0,nullptr), LP_INVALID_ARGUMENT);
    ck("fire disconnected", lp_bg_attempt_fire(1, LP_CONN_DISCONNECTED), 1);
    ck("fire connected no", lp_bg_attempt_fire(1, LP_CONN_CONNECTED), 0);
    ck("fire reconnecting no", lp_bg_attempt_fire(1, LP_CONN_RECONNECTING), 0);
    ck("fire unwanted no", lp_bg_attempt_fire(0, LP_CONN_DISCONNECTED), 0);

    /* Wait loop */
    ck("wait continue", lp_bg_attempt_wait(LP_CONN_CONNECTING, LP_BG_UI_WORKING, 0, 1), LP_BG_WAIT_CONTINUE);
    ck("wait success", lp_bg_attempt_wait(LP_CONN_CONNECTED, LP_BG_UI_WORKING, 0, 1), LP_BG_WAIT_SUCCESS);
    ck("wait mfa stops", lp_bg_attempt_wait(LP_CONN_DISCONNECTED, LP_BG_UI_NEEDS_MFA, 0, 1), LP_BG_WAIT_STOP_MFA);
    ck("wait failed break", lp_bg_attempt_wait(LP_CONN_DISCONNECTED, LP_BG_UI_FAILED, 0, 1), LP_BG_WAIT_BREAK_FAILED);
    ck("wait failed connecting cont", lp_bg_attempt_wait(LP_CONN_CONNECTING, LP_BG_UI_FAILED, 0, 1), LP_BG_WAIT_CONTINUE);
    ck("wait cap next", lp_bg_attempt_wait(LP_CONN_CONNECTING, LP_BG_UI_WORKING, 45000, 1), LP_BG_WAIT_NEXT_ATTEMPT);
    ck("wait just under cap", lp_bg_attempt_wait(LP_CONN_CONNECTING, LP_BG_UI_WORKING, 44500, 1), LP_BG_WAIT_CONTINUE);
    ck("wait unwanted next", lp_bg_attempt_wait(LP_CONN_CONNECTING, LP_BG_UI_WORKING, 0, 0), LP_BG_WAIT_NEXT_ATTEMPT);
    ck("wait cap connected success", lp_bg_attempt_wait(LP_CONN_CONNECTED, LP_BG_UI_WORKING, 45000, 1), LP_BG_WAIT_SUCCESS);
    cks("gave up", LP_BG_GAVE_UP_BREADCRUMB, "Auto-reconnect gave up after 10 attempts");

    /* Retained secret lifecycle */
    LpBgRetainedPlan r{};
    lp_bg_retained_plan(LP_BG_EVENT_LOGIN_SUBMIT, &r);
    ck("retain wants", r.user_wants_connected, 1);
    ck("retain secret", r.retain_secret, 1);
    ck("retain no clear", r.clear_secret, 0);
    ck("retain no cancel", r.cancel_job, 0);
    ck("retain memory only", r.persisted, 0);
    lp_bg_retained_plan(LP_BG_EVENT_LOGOUT, &r);
    ck("logout wants 0", r.user_wants_connected, 0);
    ck("logout clears secret", r.clear_secret, 1);
    ck("logout cancels", r.cancel_job, 1);
    ck("logout keeps grid/name", r.clear_grid_name, 0);
    lp_bg_retained_plan(LP_BG_EVENT_ALT_SWITCH, &r);
    ck("alt wants 0", r.user_wants_connected, 0);
    ck("alt clears secret", r.clear_secret, 1);
    ck("alt cancels", r.cancel_job, 1);
    lp_bg_retained_plan(LP_BG_EVENT_DISCONNECT, &r);
    ck("disconnect retains", r.retain_secret, 1);
    ck("disconnect no clear", r.clear_secret, 0);
    ck("retained unknown", lp_bg_retained_plan(9, &r), LP_INVALID_ARGUMENT);
    ck("retained null", lp_bg_retained_plan(0, nullptr), LP_INVALID_ARGUMENT);

    /* Notification decision matrix */
    ck("im bg on", lp_bg_notify_decision(LP_A11Y_CHAT_IM,0,0,1,0), 1);
    ck("im bg pref off", lp_bg_notify_decision(LP_A11Y_CHAT_IM,0,0,0,1), 0);
    ck("object im bg", lp_bg_notify_decision(LP_A11Y_CHAT_OBJECT_IM,0,0,1,0), 1);
    ck("local default off", lp_bg_notify_decision(LP_A11Y_CHAT_LOCAL,0,0,1,0), 0);
    ck("local on", lp_bg_notify_decision(LP_A11Y_CHAT_LOCAL,0,0,0,1), 1);
    ck("system never", lp_bg_notify_decision(LP_A11Y_CHAT_SYSTEM,0,0,1,1), 0);
    ck("outgoing never", lp_bg_notify_decision(LP_A11Y_CHAT_IM,1,0,1,1), 0);
    ck("foreground never", lp_bg_notify_decision(LP_A11Y_CHAT_IM,0,1,1,1), 0);
    ck("unknown kind never", lp_bg_notify_decision(99,0,0,1,1), 0);
    ck("group fresh", lp_bg_group_notify_decision(0,0,1,1), 1);
    ck("group history", lp_bg_group_notify_decision(0,0,1,0), 0);
    ck("group outgoing", lp_bg_group_notify_decision(1,0,1,1), 0);
    ck("group foreground", lp_bg_group_notify_decision(0,1,1,1), 0);
    ck("group pref off", lp_bg_group_notify_decision(0,0,0,1), 0);

    /* Freshness / last id */
    ck("first emission history", lp_bg_chat_is_fresh(1, 50, -1), 0);
    ck("fresh newer", lp_bg_chat_is_fresh(0, 51, 50), 1);
    ck("not fresh equal", lp_bg_chat_is_fresh(0, 50, 50), 0);
    ck("not fresh older", lp_bg_chat_is_fresh(0, 49, 50), 0);
    ck("last seed first", (long long)lp_bg_chat_last_id(1,-1,50,1), 50);
    ck("last empty first", (long long)lp_bg_chat_last_id(1,-1,0,0), -1);
    ck("last advances", (long long)lp_bg_chat_last_id(0,50,60,1), 60);
    ck("last never regresses", (long long)lp_bg_chat_last_id(0,60,50,1), 60);
    ck("last empty keeps", (long long)lp_bg_chat_last_id(0,60,0,0), 60);

    /* Notification shaping */
    cks("channel id", LP_BG_NOTIFY_CHANNEL_ID, "messages");
    cks("channel name", LP_BG_NOTIFY_CHANNEL_NAME, "Messages");
    ck("id fallback hash", lp_bg_notification_id(100), 2100);
    ck("id mask", lp_bg_notification_id(0x3FF), 3023);
    ck("id wraps mask", lp_bg_notification_id(0x400), 2000);
    ck("id negative hash", lp_bg_notification_id(-1), 3023);
    ck("content short", lp_bg_notify_content_len(10), 10);
    ck("content cap", lp_bg_notify_content_len(999), 240);
    ck("content exact", lp_bg_notify_content_len(240), 240);
    ck("big cap", lp_bg_notify_big_len(9999), 1000);
    ck("big short", lp_bg_notify_big_len(10), 10);
    ck("len negative", lp_bg_notify_content_len(-5), 0);
    cks("fallback title", LP_BG_NOTIFY_FALLBACK_TITLE, "Linkpoint");
    cks("group fallback", LP_BG_NOTIFY_GROUP_FALLBACK, "Group");
    cks("group separator", LP_BG_NOTIFY_GROUP_SEPARATOR, " · ");

    /* Status parts */
    const char* primary = nullptr; const char* media = nullptr;
    ck("status st", lp_bg_status_parts(nullptr,0,0,nullptr,&primary,&media), LP_OK);
    cks("status connected", primary, "Connected");
    ck("status no media", media == nullptr, 1);
    lp_bg_status_parts("Reconnecting…",0,0,nullptr,&primary,&media);
    cks("status override", primary, "Reconnecting…");
    lp_bg_status_parts("   ",0,0,nullptr,&primary,&media);
    cks("status blank falls back", primary, "Connected");
    lp_bg_status_parts("",0,1,"Song",&primary,&media);
    cks("media now playing", media, "Song");
    lp_bg_status_parts("",0,1,"  ",&primary,&media);
    cks("media fallback", media, "Music playing");
    lp_bg_status_parts("",1,0,nullptr,&primary,&media);
    cks("voice part", LP_BG_STATUS_VOICE_ACTIVE, "Voice active");
    ck("status null out", lp_bg_status_parts("",0,0,nullptr,nullptr,&media), LP_INVALID_ARGUMENT);

    /* Keep-connection + close-to-tray (Linux translation) */
    ck("keep acquire", lp_bg_keep_connection_plan(1,0), LP_BG_KEEP_ACQUIRE);
    ck("keep held none", lp_bg_keep_connection_plan(1,1), LP_BG_KEEP_NONE);
    ck("keep release", lp_bg_keep_connection_plan(0,1), LP_BG_KEEP_RELEASE);
    ck("keep off none", lp_bg_keep_connection_plan(0,0), LP_BG_KEEP_NONE);
    ck("close to tray", lp_bg_window_close_plan(1,1), LP_BG_CLOSE_TO_TRAY);
    ck("close quit unwanted", lp_bg_window_close_plan(0,1), LP_BG_CLOSE_QUIT);
    ck("close quit disconnected", lp_bg_window_close_plan(1,0), LP_BG_CLOSE_QUIT);

    std::printf("background_session_harness: %d checks, %d failures\n", checks, failures);
    return failures ? 1 : 0;
}
