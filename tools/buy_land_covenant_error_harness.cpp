/* Mirror cycle 522 harness: PR #366 BuyLand errors. */
#include "linkpoint_linux/BuyLandCovenantError.h"
#include "linkpoint_base.h"
#include <cstdio>
#include <cstring>
using namespace linkpoint::buyland;
static int fails = 0;
static void ck(const char* n, bool ok) {
  printf("[%s] %s\n", ok ? "ok" : "FAIL", n);
  if (!ok) fails++;
}
int main() {
  ck("pr 366", kPr == 366);
  ck("merge sha", std::strcmp(kMergeSha,
     "1b188f0068d1c536332b76c0c0b6f2d30a7efe79") == 0);
  ck("head sha", std::strcmp(kHeadSha,
     "705bb7a5456b58ac93de466dc0c0b6f2d30a7efe79") == 0);
  ck("base sha len", std::strlen(kBaseSha) == 40);
  ck("constants", kFiles == 3 && kAdditions == 128 &&
     kDeletions == 29);
  ck("timeout 8000", kCovenantReplyTimeoutMs == 8000);
  ck("retry 48", kRetryMinHeightPx == 48);
  ck("banner geometry", kBannerBorderPx == 1 &&
     kBannerPadXPx == 12 && kBannerPadYPx == 10 &&
     kBannerSpacingPx == 8 && kBannerIconPx == 18);
  ck("strings exact",
     std::strcmp(kTimeoutString,
       "Timed out waiting for simulator reply.") == 0 &&
     std::strcmp(kRequestFailedString,
       "Unable to fetch covenant.") == 0 &&
     std::strcmp(kDisconnectedString,
       "Not connected to a simulator.") == 0);
  ck("object names",
     std::strcmp(kRetryObjectName,
       "buy_land_covenant_retry_btn") == 0 &&
     std::strcmp(kBannerObjectName,
       "buy_land_submission_error") == 0);
  /* sanitise */
  ck("sanitise blank", sanitiseMessage("   ").empty());
  ck("sanitise control", sanitiseMessage("a\nb\tc") == "abc");
  ck("sanitise trim", sanitiseMessage("  x y ") == "x y");
  ck("sanitise cap", (int)sanitiseMessage(
     std::string(500, 'x')).size() == kErrorMessageCap);
  /* D-1 open paths */
  { BuyLandErrorPolicy p; int g = p.open(true, 1000);
    ck("present ready no request",
       p.state() == CovenantState::Ready &&
       !p.requestIssued() && g == 1);
    ck("ready tick no timeout", !p.onTick(999999) &&
       p.state() == CovenantState::Ready);
    ck("ready retry refused", p.retry(2000) == 0); }
  { BuyLandErrorPolicy p; p.open(false, 1000);
    ck("absent loading request",
       p.state() == CovenantState::Loading &&
       p.requestIssued());
    ck("deadline +8000", p.deadlineMs() == 9000);
    ck("tick before deadline", !p.onTick(8999) &&
       p.state() == CovenantState::Loading);
    ck("loading retry refused", p.retry(2000) == 0 &&
       p.retryNonce() == 0);
    ck("null reply no-op", !p.onCovenantReply(false) &&
       p.state() == CovenantState::Loading);
    ck("reply cancels timeout", p.onCovenantReply(true) &&
       p.state() == CovenantState::Ready);
    ck("tick after reply no fail", !p.onTick(999999) &&
       p.state() == CovenantState::Ready); }
  /* D-2 timeout + late recovery + retry */
  { BuyLandErrorPolicy p; p.open(false, 0);
    ck("timeout at deadline", p.onTick(8000) &&
       p.state() == CovenantState::Failed);
    ck("timeout message",
       p.failureMessage() == kTimeoutString);
    ck("tick again no-op", !p.onTick(9000));
    ck("late reply recovers", p.onCovenantReply(true) &&
       p.state() == CovenantState::Ready &&
       p.failureMessage().empty()); }
  { BuyLandErrorPolicy p; int g = p.open(false, 0);
    p.onTick(8000);
    p.onDisconnected();
    int g2 = p.retry(10000);
    ck("retry new generation", g2 > g &&
       p.retryNonce() == 1);
    ck("retry loading re-request",
       p.state() == CovenantState::Loading &&
       p.requestIssued() && p.deadlineMs() == 18000);
    ck("retry clears banner", !p.bannerVisible());
    ck("stale throw ignored",
       !p.onRequestThrew(g, "old") &&
       p.state() == CovenantState::Loading);
    ck("throw fails immediately",
       p.onRequestThrew(g2, "grid said no") &&
       p.state() == CovenantState::Failed &&
       p.failureMessage() == "grid said no");
    ck("no timeout after throw", !p.onTick(999999)); }
  { BuyLandErrorPolicy p; int g = p.open(false, 0);
    ck("blank throw localized fallback",
       p.onRequestThrew(g, "  ") &&
       p.failureMessage() == kRequestFailedString); }
  { BuyLandErrorPolicy p; int g = p.open(false, 0);
    ck("control chars stripped",
       p.onRequestThrew(g, "bad\nnews") &&
       p.failureMessage() == "badnews"); }
  /* D-4 submission banner dual delivery */
  { BuyLandErrorPolicy p; p.open(true, 0);
    std::string m = p.onRejected("insufficient funds");
    ck("rejected message", m ==
       "Land purchase blocked: insufficient funds");
    ck("rejected banner", p.bannerVisible() &&
       p.submissionError() == m);
    std::string d = p.onDisconnected();
    ck("disconnected message", d ==
       "Land purchase blocked: Not connected to a "
       "simulator.");
    ck("disconnected banner replaces",
       p.submissionError() == d);
    p.onSent();
    ck("sent clears", !p.bannerVisible()); }
  /* D-5 clearing edits, each kind */
  for (EditKind e : {EditKind::OwnershipMode,
       EditKind::GroupPick, EditKind::CovenantAcceptance,
       EditKind::CovenantRetry, EditKind::SubmitStart,
       EditKind::SubmitSent, EditKind::ParcelChange,
       EditKind::DialogReopen}) {
    BuyLandErrorPolicy p; p.open(true, 0);
    p.onRejected("x"); p.onEdit(e);
    ck("edit clears banner", !p.bannerVisible());
  }
  { BuyLandErrorPolicy p; p.open(true, 0);
    p.onRejected("x"); p.open(true, 100);
    ck("reopen clears banner", !p.bannerVisible()); }
  /* covenant failure does not invent banner, and
   * banner does not change covenant state */
  { BuyLandErrorPolicy p; p.open(false, 0); p.onTick(8000);
    ck("covenant fail no banner", !p.bannerVisible());
    p.onRejected("x");
    ck("banner keeps covenant state",
       p.state() == CovenantState::Failed); }
  ck("plan ok", planOk(true,true,true,true,true,
                       true,true,true,true,true));
  for (int i = 0; i < 10; i++) {
    bool v[10] = {true,true,true,true,true,
                  true,true,true,true,true};
    v[i] = false;
    ck("plan each required", !planOk(v[0],v[1],v[2],v[3],v[4],
                                     v[5],v[6],v[7],v[8],v[9]));
  }
  /* C ABI */
  { int64_t v = 0;
    ck("abi const pr", lp_c522_buyland_constant(0, &v) ==
       LP_OK && v == 366);
    ck("abi const timeout", lp_c522_buyland_constant(1, &v) ==
       LP_OK && v == 8000);
    ck("abi const retry48", lp_c522_buyland_constant(2, &v) ==
       LP_OK && v == 48);
    ck("abi const bad", lp_c522_buyland_constant(99, &v) !=
       LP_OK);
    ck("abi const null", lp_c522_buyland_constant(0,
       nullptr) != LP_OK);
    const char* s = nullptr;
    ck("abi string", lp_c522_buyland_string(1, &s) == LP_OK &&
       std::strcmp(s, "buy_land_covenant_error_harness") == 0);
    ck("abi string bad", lp_c522_buyland_string(9, &s) !=
       LP_OK);
    int32_t out = -1;
    /* present, tick past, no throw -> Ready(2) */
    ck("abi decision present", lp_c522_buyland_decision(
       1, 1, 0, 0, &out) == LP_OK && out == 2);
    /* absent, tick past -> Failed(1) */
    ck("abi decision timeout", lp_c522_buyland_decision(
       0, 1, 0, 0, &out) == LP_OK && out == 1);
    /* absent, no tick, throw -> Failed(1) */
    ck("abi decision throw", lp_c522_buyland_decision(
       0, 0, 1, 0, &out) == LP_OK && out == 1);
    /* absent, reply -> Ready(2) */
    ck("abi decision reply", lp_c522_buyland_decision(
       0, 1, 0, 1, &out) == LP_OK && out == 2);
    /* absent, nothing -> Loading(0) */
    ck("abi decision loading", lp_c522_buyland_decision(
       0, 0, 0, 0, &out) == LP_OK && out == 0);
    ck("abi decision bad", lp_c522_buyland_decision(
       2, 0, 0, 0, &out) != LP_OK);
    ck("abi plan", lp_c522_buyland_plan(
       1,1,1,1,1,1,1,1,1,1,&out) == LP_OK && out == 1);
    ck("abi plan false", lp_c522_buyland_plan(
       1,1,1,1,1,1,1,1,1,0,&out) == LP_OK && out == 0);
  }
  printf(fails ? "FAILURES %d\n" : "ALL OK\n", fails);
  return fails ? 1 : 0;
}
