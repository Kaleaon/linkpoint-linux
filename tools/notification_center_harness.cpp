/* notification_center_harness — mirror cycle 434
 * (Android PR76 f8a07de4: persistent notification
 * center drawer, LoadURL, script debit caution modal).
 * Pure resolvers computed FOR REAL by the stub; no
 * Qt/session/HTTP/socket/browser verb (D-C434-1). */
#include <cstdio>
#include <cstring>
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
    const int wid[3] = {134, 135, 194};
    const int wzc[3] = {0, 0, 1};
    const int wfc[3] = {2, 3, 6};
    for (int k = 0; k < 3; k++) {
        LpNotifWireStep w{}; char b[64];
        ck("wire rc", lp_notif_wire(k, &w), LP_OK);
        std::snprintf(b, sizeof b, "wire%d id", k); ck(b, w.low_id, wid[k]);
        std::snprintf(b, sizeof b, "wire%d zc", k); ck(b, w.zerocoded, wzc[k]);
        std::snprintf(b, sizeof b, "wire%d fc", k); ck(b, w.field_count, wfc[k]);
    }
    LpNotifWireStep w{};
    ck("wire bad", lp_notif_wire(3, &w), LP_INVALID_ARGUMENT);
    ck("wire null", lp_notif_wire(0, nullptr), LP_INVALID_ARGUMENT);
    const int im[3] = {1, 28, 31};
    for (int k = 0; k < 3; k++) { int32_t c = -1;
        ck("im rc", lp_notif_im_dialog(k, &c), LP_OK); ck("im code", c, im[k]); }
    int32_t iv = 0;
    ck("im bad", lp_notif_im_dialog(3, &iv), LP_INVALID_ARGUMENT);
    ck("im null", lp_notif_im_dialog(0, nullptr), LP_INVALID_ARGUMENT);
    const int cat[5] = {0, 1, 0, 0, 2};
    for (int k = 0; k < 5; k++) { int32_t c = -1;
        lp_notif_category_of_kind(k, &c); ck("category", c, cat[k]); }
    ck("cat bad", lp_notif_category_of_kind(5, &iv), LP_INVALID_ARGUMENT);
    /* status transitions: all status x action */
    const int want_st[5][7] = {
        {1,1,3,2,4,4,2},{1,1,3,2,4,4,2},{2,2,2,2,2,2,2},
        {3,3,3,2,3,3,3},{4,4,4,2,4,4,4}};
    for (int s = 0; s < 5; s++) for (int a = 0; a < 7; a++) {
        LpNotifStatusStep st{};
        ck("status rc", lp_notif_status_step(s, a, 1, 0, &st), LP_OK);
        ck("status next", st.status, want_st[s][a]);
        ck("status active", st.is_active,
            (want_st[s][a] == 0 || want_st[s][a] == 1) ? 1 : 0);
        ck("clear-read keep", st.kept_by_clear_read,
            want_st[s][a] == 0 ? 1 : 0);
    }
    LpNotifStatusStep st{};
    lp_notif_status_step(0, 2, 0, 0, &st); ck("dismiss summary", st.summary_kind, 1);
    lp_notif_status_step(0, 2, 0, 1, &st); ck("dismiss keep summary", st.summary_kind, 0);
    lp_notif_status_step(1, 3, 0, 1, &st); ck("opened summary", st.summary_kind, 2);
    lp_notif_status_step(0, 4, 1, 0, &st); ck("restore expiry summary", st.summary_kind, 3);
    lp_notif_status_step(0, 5, 1, 0, &st); ck("logout expiry summary", st.summary_kind, 4);
    lp_notif_status_step(0, 4, 0, 0, &st); ck("non-session no expiry", st.status, 0);
    lp_notif_status_step(2, 4, 1, 0, &st); ck("history no expiry", st.status, 2);
    ck("status bad", lp_notif_status_step(5, 0, 0, 0, &st), LP_INVALID_ARGUMENT);
    ck("action bad", lp_notif_status_step(0, 7, 0, 0, &st), LP_INVALID_ARGUMENT);
    ck("status null", lp_notif_status_step(0, 0, 0, 0, nullptr), LP_INVALID_ARGUMENT);
    for (int t = 0; t < 4; t++) for (int c = 0; c < 3; c++) {
        int32_t m = -1; lp_notif_filter_match(t, c, &m);
        ck("filter", m, (t == 0 || t - 1 == c) ? 1 : 0);
    }
    ck("filter bad", lp_notif_filter_match(4, 0, &iv), LP_INVALID_ARGUMENT);
    const int badge_in[5] = {0, 1, 99, 100, 250};
    const int badge_out[5] = {0, 1, 1, 2, 2};
    for (int k = 0; k < 5; k++) { LpNotifBadgeStep b{};
        lp_notif_badge(badge_in[k], k % 2, k == 2, &b);
        ck("badge label", b.label_kind, badge_out[k]);
        ck("badge dnd icon", b.dnd_icon, k % 2);
        ck("badge caution", b.caution_tint, k == 2 ? 1 : 0); }
    ck("badge null", lp_notif_badge(1, 0, 0, nullptr), LP_INVALID_ARGUMENT);
    /* permissions: Android vectors + all single bits */
    struct PV { int q, caution, debit, count, fb; };
    const PV pv[] = {{0x80,0,0,1,0},{0x8000,0,0,1,0},
        {0x10000,0,0,1,0},{0x2,1,1,1,0},{0x80000,1,0,1,0},
        {0,0,0,0,1},{0x1,0,0,0,1},{0x80002,1,1,2,0},
        {0xFFFFE,1,1,19,0},{0x10|0x20,0,0,2,0}};
    for (auto& v : pv) { LpNotifPermissionStep p{};
        lp_notif_permission_step(v.q, &p);
        ck("perm caution", p.caution, v.caution);
        ck("perm debit", p.debit, v.debit);
        ck("perm count", p.label_count, v.count);
        ck("perm fallback", p.fallback, v.fb); }
    for (int i = 0; i < 19; i++) { int32_t bit = 0, si = -1;
        ck("label rc", lp_notif_permission_label(i, &bit, &si), LP_OK);
        ck("label bit", bit, 1 << (i + 1));
        ck("label string idx", si, 8 + i); }
    ck("label bad", lp_notif_permission_label(19, &iv, &iv), LP_INVALID_ARGUMENT);
    ck("perm null", lp_notif_permission_step(2, nullptr), LP_INVALID_ARGUMENT);
    /* LoadURL validator order */
    struct UV { int e, ws, mf, sc, hb, valid, reason; };
    const UV uv[] = {{1,0,0,0,1,0,28},{0,1,0,1,0,0,29},
        {0,0,1,1,0,0,30},{0,0,0,0,0,0,31},{0,0,0,3,0,0,32},
        {0,0,0,1,1,0,33},{0,0,0,2,1,0,33},{0,0,0,1,0,1,-1},
        {0,0,0,2,0,1,-1},{1,1,1,3,1,0,28},{0,1,1,3,1,0,29}};
    for (auto& v : uv) { LpNotifUrlStep u{};
        lp_notif_loadurl_validate(v.e, v.ws, v.mf, v.sc, v.hb, &u);
        ck("url valid", u.valid, v.valid);
        ck("url reason", u.reason_string_index, v.reason); }
    LpNotifUrlStep u{};
    ck("url bad scheme", lp_notif_loadurl_validate(0,0,0,4,0,&u), LP_INVALID_ARGUMENT);
    ck("url null", lp_notif_loadurl_validate(0,0,0,1,0,nullptr), LP_INVALID_ARGUMENT);
    const int goto_want[4] = {2, 1, 0, 0}; /* (b,m): 00,01,10,11 */
    for (int b = 0; b < 2; b++) for (int m = 0; m < 2; m++) {
        int32_t s = -1; lp_notif_goto_url_step(b, m, &s);
        ck("goto source", s, goto_want[b * 2 + m]); }
    /* records */
    for (int k = 0; k < 5; k++) { LpNotifRecordStep r{};
        lp_notif_record_step(k, 2, 0, 0, 0, 0, 0, &r);
        ck("record category", r.category, cat[k]);
        ck("record session-bound", r.session_bound,
            (k == 0 || k == 3) ? 1 : 0);
        ck("record not suppressed", r.suppressed, 0); }
    for (int o = 0; o < 5; o++) { LpNotifRecordStep r{};
        lp_notif_record_step(2, o, 1, 0, 0, 0, 0, &r);
        ck("offer session-bound", r.session_bound, o < 2 ? 1 : 0);
        ck("offer object sender", r.sender_is_object, o == 3 ? 1 : 0); }
    { LpNotifRecordStep r{};
      lp_notif_record_step(2, 3, 0, 0, 0, 0, 0, &r);
      ck("resident inventory sender", r.sender_is_object, 0);
      lp_notif_record_step(1, 2, 0, 1, 0, 0, 0, &r);
      ck("muted object suppresses", r.suppressed, 1);
      lp_notif_record_step(1, 2, 0, 0, 1, 0, 0, &r);
      ck("muted owner suppresses", r.suppressed, 1);
      lp_notif_record_step(1, 2, 0, 0, 1, 1, 0, &r);
      ck("group owner mute ignored", r.suppressed, 0);
      lp_notif_record_step(1, 2, 0, 0, 1, 0, 1, &r);
      ck("null owner mute ignored", r.suppressed, 0);
      ck("record bad kind", lp_notif_record_step(5,0,0,0,0,0,0,&r), LP_INVALID_ARGUMENT); }
    const int add_in[5][2] = {{0,0},{199,0},{200,0},{250,0},{200,1}};
    const int add_out[5] = {1, 200, 200, 200, 200};
    for (int k = 0; k < 5; k++) { LpNotifMutateStep m{};
        lp_notif_add_step(add_in[k][0], add_in[k][1], &m);
        ck("add cap 200", m.new_count, add_out[k]);
        ck("add recount", m.recount_unread, 1);
        ck("add persist", m.persist, 1); }
    LpNotifMutateStep mm{};
    ck("add negative", lp_notif_add_step(-1, 0, &mm), LP_INVALID_ARGUMENT);
    /* restore / logout */
    { LpNotifRestoreStep r{};
      lp_notif_restore_step(0, 1, 1, 0, &r);
      ck("restore expires", r.expired, 1); ck("restore persists", r.persist, 1);
      ck("restore dnd", r.dnd_restored, 1); ck("restore feed kept", r.feed_cleared, 0);
      lp_notif_restore_step(0, 0, 1, 0, &r);
      ck("restore non-session kept", r.expired, 0); ck("restore no persist", r.persist, 0);
      lp_notif_restore_step(0, 1, 1, 1, &r);
      ck("restore null empty", r.feed_cleared, 1); ck("restore null dnd off", r.dnd_restored, 0);
      lp_notif_restore_step(1, 1, 1, 0, &r);
      ck("logout expires", r.expired, 1); ck("logout persists", r.persist, 1);
      ck("logout clears feed", r.feed_cleared, 1);
      lp_notif_restore_step(1, 1, 1, 1, &r);
      ck("logout no agent noop", r.persist, 0); ck("logout no agent kept", r.feed_cleared, 0);
      ck("restore bad phase", lp_notif_restore_step(2,0,0,0,&r), LP_INVALID_ARGUMENT); }
    for (int d = 0; d < 2; d++) for (int c = 0; c < 2; c++) {
        LpNotifBannerStep b{}; lp_notif_banner_step(d, c, &b);
        ck("caution modal always", b.show_caution_modal, c);
        ck("banner dnd gate", b.show_banner, (!c && !d) ? 1 : 0);
        ck("always queued", b.queued, 1); }
    for (int g = 0; g < 2; g++) for (int c = 0; c < 2; c++) {
        LpNotifAnswerStep a{}; lp_notif_answer_step(g, c, &a);
        ck("answer bits", a.answer_is_questions, g);
        ck("audit prefix", a.audit_caution_prefix, c);
        ck("answer summary", a.summary_granted, g); }
    for (int d = 0; d < 3; d++) for (int n = 0; n < 2; n++) {
        LpNotifTypingStep t{}; lp_notif_typing_step(d, n, &t);
        ck("typing add", t.add_peer, (d == 0 && !n) ? 1 : 0);
        ck("typing remove", t.remove_peer, (d == 1 && !n) ? 1 : 0);
        ck("typing never friend offer", t.creates_friend_offer, 0); }
    LpNotifTypingStep tt{};
    ck("typing bad", lp_notif_typing_step(3, 0, &tt), LP_INVALID_ARGUMENT);
    const long long consts[9] = {200,99,440,48,0x80002,0x2,0x80000,4,19};
    for (int i = 0; i < 9; i++) { int64_t v = -1;
        ck("const rc", lp_notif_constant(i, &v), LP_OK);
        ck("const value", (long long)v, consts[i]); }
    int64_t lv = 0;
    ck("const bad", lp_notif_constant(9, &lv), LP_INVALID_ARGUMENT);
    const char* s = nullptr;
    const struct { int i; const char* t; } strs[] = {
        {0,"All"},{1,"Actionable"},{2,"Links"},{3,"Alerts"},
        {4,"Notifications"},{5,"Clear Read"},{6,"Do Not Disturb"},
        {8,"Debit L$"},{14,"Change Links"},{22,"Override Animations"},
        {23,"Return Objects"},{26,"Transfer L$ (Elevated)"},
        {28,"Empty URL"},{34,"Open External Web Link?"},
        {38,"Cancel"},{39,"Open Link"},
        {40,"L$ Debit Permission Warning"},
        {41,"Elevated Script Permission Warning"},
        {43,"Granting Debit L$ lets this script take L$ from your account. Deny unless you trust the owner."},
        {46,"Grant"},{47,"Deny"},{48,"Scripted Object"},
        {50,"Web Link Request"},{53,"Simulator Alert"},
        {54,"Object Alert"},{65,"Expired (previous session)"},
        {66,"Expired (logged out)"},{76,"99+"}};
    for (auto& e : strs) { lp_notif_string(e.i, &s); cks("string", s, e.t); }
    ck("string bad", lp_notif_string(1000, &s), LP_INVALID_ARGUMENT);
    ck("string null", lp_notif_string(0, nullptr), LP_INVALID_ARGUMENT);
    std::printf("notification_center_harness: %d checks, %d failures\n", checks, failures);
    return failures ? 1 : 0;
}
