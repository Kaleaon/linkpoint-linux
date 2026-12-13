/* Mirror cycle 524 harness: PR #359 nanoClock. */
#include "linkpoint_linux/TextureUploadBudget.h"
#include "linkpoint_base.h"
#include <cstdio>
#include <cstring>
#include <limits>
using namespace linkpoint::texturebudget;
static int fails = 0;
static void ck(const char* n, bool ok) {
  printf("[%s] %s\n", ok ? "ok" : "FAIL", n);
  if (!ok) fails++;
}
int main() {
  ck("pr 359", kPr == 359);
  ck("merge sha", std::strcmp(kMergeSha,
     "0f22728e2e18968f51ffc98b3bbe05e2b630a98f") == 0);
  ck("head sha", std::strcmp(kHeadSha,
     "ed5033764d0f984c0a0815eb844c86f1c0acadc3") == 0);
  ck("base sha len", std::strlen(kBaseSha) == 40);
  ck("slice files 3", kSliceFiles == 3);
  ck("defaults", kDefaultMaxUploads == 8 &&
     kDefaultMaxPreloadUploads == 4 &&
     kDefaultMaxBytes == 4LL * 1024 * 1024 &&
     kDefaultMaxTimeBudgetNs == 4000000LL);
  ck("min bytes 64KiB", kMinMaxBytes == 65536);
  ck("next frame 16ms", kNextFrameAdvanceNs == 16000000);

  /* injected fake clock drives every default-now site */
  int64_t now = 1000000;
  TextureUploadBudget b(8, 4, kDefaultMaxBytes,
                        kDefaultMaxTimeBudgetNs,
                        [&] { return now; });
  b.beginFrame();
  ck("frame start from injected clock",
     b.frameStartNs() == 1000000);
  ck("counters reset", b.uploadsThisFrame() == 0 &&
     b.bytesUploadedThisFrame() == 0 &&
     !b.deferredThisFrame());
  ck("elapsed 0 at start", b.elapsedFrameNanos() == 0);
  now += 1500000;
  ck("elapsed via injected clock",
     b.elapsedFrameNanos() == 1500000);
  ck("first upload admitted", b.canUpload(1024));
  b.recordUpload(1024);
  ck("record counts", b.uploadsThisFrame() == 1 &&
     b.bytesUploadedThisFrame() == 1024);
  ck("second within budget", b.canUpload(1024));
  now += kDefaultMaxTimeBudgetNs; /* elapsed 5.5ms > 4ms */
  ck("time cap blocks second+", !b.canUpload(1024));
  ck("time cap blocks preload", !b.canPreload(1024));
  b.markDeferred();
  ck("deferred flag", b.deferredThisFrame());
  now += kNextFrameAdvanceNs;
  b.beginFrame();
  ck("next frame resets deferred/counters",
     !b.deferredThisFrame() &&
     b.uploadsThisFrame() == 0 &&
     b.bytesUploadedThisFrame() == 0);
  ck("next frame admits again", b.canUpload(1024));

  /* starvation guard: first upload over byte+time */
  int64_t now2 = 0;
  TextureUploadBudget big(8, 4, kMinMaxBytes, 1,
                          [&] { return now2; });
  big.beginFrame();
  now2 += 100000000;
  ck("first upload starvation guard byte+time",
     big.canUpload(64LL * 1024 * 1024));
  big.recordUpload(64LL * 1024 * 1024);
  ck("second blocked after huge first",
     !big.canUpload(1));

  /* count cap */
  TextureUploadBudget cnt(2, 1, kDefaultMaxBytes, 0,
                          [&] { return now2; });
  cnt.beginFrameAt(0);
  cnt.recordUpload(1); cnt.recordUpload(1);
  ck("count cap blocks third", !cnt.canUploadAt(1, 0));
  ck("preload cap 1 blocks", !cnt.canPreloadAt(1, 0));
  /* preload has no first-upload exemption */
  TextureUploadBudget pre(8, 0, kDefaultMaxBytes, 0,
                          [&] { return now2; });
  pre.beginFrameAt(0);
  ck("preload cap 0 blocks first preload",
     !pre.canPreloadAt(1, 0));
  ck("foreground first still admitted",
     pre.canUploadAt(1, 0));
  TextureUploadBudget pre2(8, 2, kDefaultMaxBytes, 0,
                           [&] { return now2; });
  pre2.beginFrameAt(0);
  ck("preload admitted under cap", pre2.canPreloadAt(1, 0));
  pre2.recordUpload(1); pre2.recordUpload(1);
  ck("preload blocked at cap", !pre2.canPreloadAt(1, 0));

  /* byte cap + negative estimate coercion */
  TextureUploadBudget byt(8, 4, kMinMaxBytes, 0,
                          [&] { return now2; });
  byt.beginFrameAt(0);
  byt.recordUpload(kMinMaxBytes - 10);
  ck("byte cap exact fit", byt.canUploadAt(10, 0));
  ck("byte cap over by one", !byt.canUploadAt(11, 0));
  ck("negative estimate coerced 0",
     byt.canUploadAt(-5000, 0));
  byt.recordUpload(-5000);
  ck("negative record coerced 0",
     byt.bytesUploadedThisFrame() == kMinMaxBytes - 10);

  /* time cap boundary: >= budget blocks, 0 disables */
  TextureUploadBudget tim(8, 4, kDefaultMaxBytes, 4000,
                          [&] { return now2; });
  tim.beginFrameAt(1000);
  tim.recordUpload(1);
  ck("elapsed budget-1 admits", tim.canUploadAt(1, 4999));
  ck("elapsed == budget blocks", !tim.canUploadAt(1, 5000));
  TextureUploadBudget noTime(8, 4, kDefaultMaxBytes, 0,
                             [&] { return now2; });
  noTime.beginFrameAt(0);
  noTime.recordUpload(1);
  ck("time budget 0 disables cap",
     noTime.canUploadAt(1, 100000000000LL));

  /* clamps */
  TextureUploadBudget cl(0, -3, 1, -5,
                         [&] { return now2; });
  cl.configure(0, -3, 1, -5);
  ck("clamp maxUploads >=1", cl.activeMaxUploads() == 1);
  ck("clamp preload >=0", cl.activeMaxPreload() == 0);
  ck("clamp bytes >=64KiB",
     cl.activeMaxBytes() == kMinMaxBytes);
  ck("clamp time >=0", cl.activeTimeBudgetNs() == 0);
  cl.beginFrame(2000, 3, 2, 128 * 1024, 777);
  ck("beginFrame snapshot params",
     cl.activeTimeBudgetNs() == 2000 &&
     cl.activeMaxUploads() == 3 &&
     cl.activeMaxPreload() == 2 &&
     cl.activeMaxBytes() == 128 * 1024 &&
     cl.frameStartNs() == 777);

  /* coordinator forwards one clock (D-C524-2) +
   * slow-upload vector (D-C524-5) */
  int64_t cnow = 1000000;
  CoordinatorClock coord{[&] { return cnow; }};
  auto budget = coord.makeBudget(8);
  budget.beginFrame();
  ck("coordinator clock = budget clock",
     budget.frameStartNs() == 1000000 &&
     budget.nowNs() == cnow);
  ck("canAccept initially",
     coord.canAcceptForegroundUpload(budget));
  budget.recordUpload(4096); /* slow upload: */
  cnow += kDefaultMaxTimeBudgetNs + 1;
  ck("slow upload exhausts time budget",
     !budget.canUpload(4096));
  ck("canAccept false after slow upload",
     !coord.canAcceptForegroundUpload(budget));
  budget.markDeferred();
  ck("canAccept false when deferred",
     !coord.canAcceptForegroundUpload(budget));
  cnow += kNextFrameAdvanceNs;
  budget.beginFrame();
  ck("canAccept true next frame",
     coord.canAcceptForegroundUpload(budget));
  ck("deferred texture admitted next frame",
     budget.canUpload(4096));

  /* hardening: backwards clock + saturation */
  TextureUploadBudget back(8, 4, kDefaultMaxBytes, 4000,
                           [&] { return now2; });
  back.beginFrameAt(10000);
  back.recordUpload(1);
  ck("backwards clock elapsed clamps 0",
     back.elapsedFrameNanosAt(5000) == 0);
  ck("backwards clock no time trip",
     back.canUploadAt(1, 5000));
  ck("satAdd overflow",
     satAdd(std::numeric_limits<int64_t>::max(), 1) ==
     std::numeric_limits<int64_t>::max());
  ck("satSub underflow",
     satSub(std::numeric_limits<int64_t>::min(), 1) ==
     std::numeric_limits<int64_t>::min());
  TextureUploadBudget huge(8, 4, kDefaultMaxBytes, 0,
                           [&] { return now2; });
  huge.beginFrameAt(0);
  huge.recordUpload(std::numeric_limits<int64_t>::max());
  ck("huge record saturates, second blocked",
     huge.bytesUploadedThisFrame() ==
         std::numeric_limits<int64_t>::max() &&
     !huge.canUploadAt(1, 0));

  /* default steady clock is monotonic-ish */
  TextureUploadBudget real;
  real.beginFrame();
  ck("default clock elapsed >=0",
     real.elapsedFrameNanos() >= 0);
  ck("default clock now positive", real.nowNs() > 0);
  TextureUploadBudget nullClock(8, 4, kDefaultMaxBytes,
                                4000000, nullptr);
  ck("null clock falls back to steady",
     nullClock.nowNs() > 0);

  ck("plan ok", planOk(true,true,true,true,true,
                       true,true,true,true,true));
  ck("plan rejects missing forwarding",
     !planOk(true,false,true,true,true,true,true,
             true,true,true));

  /* C ABI */
  int64_t v = 0; const char* s = nullptr; int32_t o = 0;
  ck("abi constant pr",
     lp_c524_texturebudget_constant(0, &v) == LP_OK &&
     v == 359);
  ck("abi constant time budget",
     lp_c524_texturebudget_constant(3, &v) == LP_OK &&
     v == 4000000);
  ck("abi constant bad index",
     lp_c524_texturebudget_constant(99, &v) ==
     LP_INVALID_ARGUMENT);
  ck("abi constant null out",
     lp_c524_texturebudget_constant(0, nullptr) ==
     LP_INVALID_ARGUMENT);
  ck("abi string harness",
     lp_c524_texturebudget_string(1, &s) == LP_OK &&
     std::strcmp(s, "texture_upload_budget_harness") == 0);
  ck("abi string bad index",
     lp_c524_texturebudget_string(9, &s) ==
     LP_INVALID_ARGUMENT);
  ck("abi decision slow upload blocks",
     lp_c524_texturebudget_decision(1, 1, &o) == LP_OK &&
     o == 0);
  ck("abi decision within budget admits",
     lp_c524_texturebudget_decision(1, 0, &o) == LP_OK &&
     o == 1);
  ck("abi decision first admitted",
     lp_c524_texturebudget_decision(0, 1, &o) == LP_OK &&
     o == 1);
  ck("abi decision bad arg",
     lp_c524_texturebudget_decision(1, 2, &o) ==
     LP_INVALID_ARGUMENT);
  ck("abi plan ok",
     lp_c524_texturebudget_plan(1,1,1,1,1,1,1,1,1,1,
                                &o) == LP_OK && o == 1);
  ck("abi plan rejects",
     lp_c524_texturebudget_plan(1,0,1,1,1,1,1,1,1,1,
                                &o) == LP_OK && o == 0);

  printf("%s texture_upload_budget_harness\n",
         fails ? "FAIL" : "PASS");
  return fails ? 1 : 0;
}
