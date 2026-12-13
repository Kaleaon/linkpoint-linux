/* Mirror cycle 523 harness: PR #359 field errors. */
#include "linkpoint_linux/TextFieldError.h"
#include "linkpoint_base.h"
#include <cstdio>
#include <cstring>
using namespace linkpoint::textfielderror;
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
  ck("constants", kFiles == 13 && kAdditions == 272 &&
     kDeletions == 32);
  ck("sites 11/7", kMigratedCallSites == 11 &&
     kMigratedFiles == 7);
  ck("min validated 27", kMinValidatedCalls == 27);
  ck("cache strings", std::strcmp(kCacheErrorGb,
       "Enter 0.25 to 100 GB") == 0 &&
     std::strcmp(kCacheErrorMb,
       "Enter 256 to 102400 MB") == 0);
  ck("cache hint", std::strstr(kCacheRangeHint,
     "Range: 256 MB") != nullptr &&
     std::strstr(kCacheRangeHint, "102,400 MB") !=
       nullptr);
  ck("site names", std::strcmp(kCallSites[0],
       "bug_endpoint_input") == 0 &&
     std::strcmp(kCallSites[7],
       "settings_rlva_trusted_owner_input") == 0 &&
     std::strcmp(kCallSites[10],
       "cache_limit_input") == 0);
  /* blank / sanitise */
  ck("blank empty", isBlank(""));
  ck("blank spaces", isBlank("   "));
  ck("blank tabs", isBlank("\t\n"));
  ck("not blank", !isBlank(" x "));
  ck("sanitise blank", sanitise("   ").empty());
  ck("sanitise control", sanitise("a\nb\tc") == "abc");
  ck("sanitise trim", sanitise("  x y ") == "x y");
  ck("sanitise cap", (int)sanitise(
     std::string(500, 'x')).size() == kMessageCap);
  /* D-1/D-2/D-3 resolution matrix */
  { auto r = resolve(false, "", false);
    ck("clean field", !r.effectiveIsError &&
       !r.semanticsError &&
       r.supporting == Supporting::None &&
       !r.politeAnnounce && !r.violation); }
  { auto r = resolve(false, "   ", false);
    ck("blank message clean", !r.effectiveIsError &&
       !r.semanticsError && !r.violation); }
  { auto r = resolve(true, "", false);
    ck("isError alone violation (defect 1)",
       r.effectiveIsError && !r.semanticsError &&
       r.supporting == Supporting::None &&
       r.violation); }
  { auto r = resolve(true, "  ", true);
    ck("isError blank msg violation",
       r.effectiveIsError && r.violation &&
       r.supporting == Supporting::Custom); }
  { auto r = resolve(false, "Enter a valid UUID.",
                      false);
    ck("message alone effective", r.effectiveIsError &&
       r.semanticsError &&
       r.semanticsText == "Enter a valid UUID." &&
       r.supporting == Supporting::DefaultError &&
       r.politeAnnounce && !r.violation); }
  { auto r = resolve(true, "Invalid endpoint URL.",
                      false);
    ck("both set default supporting",
       r.effectiveIsError && r.semanticsError &&
       r.supporting == Supporting::DefaultError); }
  { auto r = resolve(true, "Invalid endpoint URL.",
                      true);
    ck("custom supporting wins, still polite",
       r.supporting == Supporting::Custom &&
       r.politeAnnounce && r.semanticsError &&
       !r.violation); }
  { auto r = resolve(false, "", true);
    ck("custom hint no error",
       !r.effectiveIsError &&
       r.supporting == Supporting::Custom &&
       !r.politeAnnounce); }
  { auto r = resolve(true, "  padded msg  ", false);
    ck("semantics trimmed",
       r.semanticsText == "padded msg"); }
  /* D-4 precedence */
  ck("profile server wins",
     profileError("srv", "val") == "srv");
  ck("profile validation fallback",
     profileError("", "val") == "val");
  ck("profile none", profileError("", "").empty());
  ck("mcp invalid+error", mcpError(true, true,
     "bad url") == "bad url");
  ck("mcp suppressed not error",
     mcpError(false, true, "bad url").empty());
  ck("mcp valid no reason",
     mcpError(true, false, "bad url").empty());
  ck("cache gb", cacheError(true, true) ==
     kCacheErrorGb);
  ck("cache mb", cacheError(true, false) ==
     kCacheErrorMb);
  ck("cache valid none", cacheError(false, true)
     .empty());
  ck("optional blank valid",
     !optionalUrlInvalid("", false) &&
     !optionalUrlInvalid("  ", false));
  ck("optional bad invalid",
     optionalUrlInvalid("htp://x", false));
  ck("optional good valid",
     !optionalUrlInvalid("https://x", true));
  /* announcer dedupe */
  { ErrorAnnouncer a;
    ck("announce first", a.update("bad"));
    ck("announce dedupe", !a.update("bad"));
    ck("announce change", a.update("worse"));
    ck("announce clear silent", !a.update(""));
    ck("announce reappear", a.update("worse"));
    ck("announced text", a.announced() == "worse");
    ck("announce blank clears", !a.update("  ") &&
       a.announced().empty()); }
  /* D-5 scanner: Android pinned samples */
  { auto s = scanSource(
      "ThemedTextField(value=v, isError=hasError)");
    ck("scan bad dynamic", s.validated == 1 &&
       s.violations.size() == 1); }
  { auto s = scanSource(
      "ThemedTextField(value=v, isError=true)");
    ck("scan bad true", s.validated == 1 &&
       s.violations.size() == 1); }
  { auto s = scanSource(
      "ThemedTextField(value=v, isError=err!=null,"
      " errorMessage=err)");
    ck("scan ok message", s.validated == 1 &&
       s.violations.empty()); }
  { auto s = scanSource(
      "ThemedTextField(value=v, isError=err!=null,"
      " modifier=Modifier.linkpointFieldError(err))");
    ck("scan ok modifier", s.validated == 1 &&
       s.violations.empty()); }
  { auto s = scanSource(
      "ThemedTextField(value=v, isError=false)");
    ck("scan false skipped", s.validated == 0 &&
       s.violations.empty()); }
  { auto s = scanSource("ThemedTextField(value=v)");
    ck("scan no isError skipped", s.validated == 0); }
  { auto s = scanSource(
      "fun ThemedTextField(isError: Boolean) {}");
    ck("scan decl skipped", s.validated == 0); }
  { auto s = scanSource(
      "ThemedTextField(isError=true,"
      " errorMessage=null)");
    ck("scan null message violates (hardened)",
       s.validated == 1 && s.violations.size() == 1); }
  { auto s = scanSource(
      "ThemedTextField(isError=a, errorMessage=e)\n"
      "ThemedTextField(isError=b)\n"
      "ThemedTextField(isError=false)");
    ck("scan mixed counts", s.validated == 2 &&
       s.violations.size() == 1); }
  { auto s = scanSource(
      "ThemedTextField(label={Text(\")\")},"
      " isError=x, errorMessage=e)");
    ck("scan string paren safe", s.validated == 1 &&
       s.violations.empty()); }
  { auto s = scanSource("");
    ck("scan empty", s.validated == 0 &&
       s.violations.empty()); }
  /* plan */
  ck("plan ok", planOk(1,1,1,1,1,1,1,1,1,1));
  ck("plan needs message", !planOk(
     1,1,1,1,1,1,1,0,1,1));
  ck("plan needs guardrail", !planOk(
     1,1,1,1,1,1,0,1,1,1));
  /* C ABI */
  { int64_t v = -1;
    ck("abi constant pr", lp_c523_textfield_constant(
       0, &v) == LP_OK && v == 359);
    ck("abi constant sites", lp_c523_textfield_constant(
       1, &v) == LP_OK && v == 11);
    ck("abi constant min27", lp_c523_textfield_constant(
       2, &v) == LP_OK && v == 27);
    ck("abi constant bad", lp_c523_textfield_constant(
       9, &v) != LP_OK);
    const char* s = nullptr;
    ck("abi string", lp_c523_textfield_string(1, &s) ==
       LP_OK && std::strcmp(s,
       "text_field_error_harness") == 0);
    ck("abi string bad", lp_c523_textfield_string(
       9, &s) != LP_OK);
    int32_t out = -1;
    /* isError, hasMsg, custom -> effective|semantics|
     * polite packed by stub: see stub encoding */
    ck("abi decision clean", lp_c523_textfield_decision(
       0, 0, 0, &out) == LP_OK && out == 0);
    ck("abi decision msg", lp_c523_textfield_decision(
       0, 1, 0, &out) == LP_OK && out == 7);
    ck("abi decision violation",
       lp_c523_textfield_decision(1, 0, 0, &out) ==
       LP_OK && out == 9);
    ck("abi decision custom",
       lp_c523_textfield_decision(1, 1, 1, &out) ==
       LP_OK && out == 23);
    ck("abi decision bad", lp_c523_textfield_decision(
       2, 0, 0, &out) != LP_OK);
    ck("abi plan", lp_c523_textfield_plan(
       1,1,1,1,1,1,1,1,1,1,&out) == LP_OK && out == 1);
    ck("abi plan false", lp_c523_textfield_plan(
       1,1,1,1,1,1,1,1,1,0,&out) == LP_OK && out == 0);
  }
  printf(fails ? "FAILURES %d\n" : "ALL OK\n", fails);
  return fails ? 1 : 0;
}
