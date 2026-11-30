/*
 * macro_harness — non-Qt check of the linkpoint-base C ABI macro
 * surface (U-59, design §14).
 *
 * SPDX-License-Identifier: MIT
 *
 * Calls every lp_macro_* declaration in include/linkpoint_base.h
 * (settings get/set, run text, run command, callback count/clear,
 * LSL accepted, step budget, enforcement state) against the
 * labelled stub and reports what each returns. Against the stub
 * every call must report base_not_linked — that is the expected
 * result and proves the header, the settings/run-result shapes
 * and the link all work. The stub fills the viewer defaults
 * (automation.macro, /lua, LSL OFF, 1000 steps) alongside the
 * failure code, exactly as the core defaults them; the harness
 * checks those fills match the defaults while insisting the
 * return code is failure, so no caller may treat them as live
 * values.
 *
 * Against the real linkpoint-base.so (once the base exports the
 * ABI) the same binary shape exercises the real surface; run it
 * then after a login against the local OpenSim
 * (http://127.0.0.1:9000/), replaying the base's own live leg:
 * a say macro on the live circuit, a print macro with its log,
 * an on-chat callback answering scripted inbound chat, and an
 * LSL line refused while OFF / accepted after opt-in.
 *
 * No variables, conditionals or loops exist in v1 and none are
 * probed here — the harness must not invent grammar the core
 * does not have. No D-Bus transport exists and none is probed.
 */
#include <cstdio>
#include <cstring>

#include "linkpoint_base.h"

static int failures = 0;

static void check(const char* name, int condition) {
    std::printf("  [%s] %s\n", condition ? "ok" : "FAIL", name);
    if (!condition) failures++;
}

int main() {
    std::printf("lp_base_version: %s\n", lp_base_version());

    /* ---- settings: viewer defaults echoed, rc failure vs stub -- */
    LpMacroSettings settings{};
    int rc = lp_macro_get_settings(&settings);
    std::printf("lp_macro_get_settings: rc=%d (expect 1 vs stub)\n", rc);
    std::printf("  automation_script_name=\"%s\" (expect automation.macro)\n",
                settings.automation_script_name);
    std::printf("  command_prefix=\"%s\" lsl_command_prefix=\"%s\" "
                "(expect /lua / /lua)\n",
                settings.command_prefix, settings.lsl_command_prefix);
    std::printf("  accept_lsl_commands=%d max_steps_per_run=%d "
                "(expect 0 / 1000)\n",
                settings.accept_lsl_commands, settings.max_steps_per_run);
    check("settings rc is failure vs stub", rc != 0);
    check("stub fill: automation script is automation.macro",
          std::strcmp(settings.automation_script_name, "automation.macro") == 0);
    check("stub fill: command prefix is /lua",
          std::strcmp(settings.command_prefix, "/lua") == 0);
    check("stub fill: LSL channel OFF by default",
          settings.accept_lsl_commands == 0);
    check("stub fill: LSL prefix is /lua",
          std::strcmp(settings.lsl_command_prefix, "/lua") == 0);
    check("stub fill: step budget is 1000",
          settings.max_steps_per_run == 1000);

    /* A changed settings struct must still fail vs the stub — the
     * stub echoes the viewer defaults back, never the caller's
     * values, so no caller can mistake the stub for the core. */
    LpMacroSettings changed = settings;
    changed.accept_lsl_commands = 1;
    changed.max_steps_per_run = 500;
    std::strncpy(changed.automation_script_name, "startup.macro",
                 sizeof(changed.automation_script_name) - 1);
    rc = lp_macro_set_settings(&changed);
    std::printf("lp_macro_set_settings (LSL on, 500 steps): rc=%d "
                "(expect 1 vs stub)\n", rc);
    check("set settings rc is failure vs stub", rc != 0);
    LpMacroSettings back{};
    rc = lp_macro_get_settings(&back);
    check("get after set still fails vs stub", rc != 0);
    check("stub still echoes viewer defaults, not the set values",
          std::strcmp(back.automation_script_name, "automation.macro") == 0 &&
          back.accept_lsl_commands == 0 && back.max_steps_per_run == 1000);

    /* ---- run text: say + print, CONSOLE source ------------------ */
    LpMacroRunResult result{};
    rc = lp_macro_run_text("say \"hello from the harness\"\nprint \"done\"",
                           LP_MACRO_CONSOLE, &result);
    std::printf("lp_macro_run_text (say + print): rc=%d outcome=%d "
                "steps=%d error_kind=%d (expect rc 1, outcome FAILED)\n",
                rc, result.outcome, result.steps_used, result.error_kind);
    check("run text rc is failure vs stub", rc != 0);
    check("run result outcome is FAILED vs stub",
          result.outcome == LP_MACRO_FAILED);
    check("run result error kind is set vs stub",
          result.error_kind != LP_MACRO_NO_ERROR);

    /* ---- run command: one /lua line, CHAT_LINE source ----------- */
    LpMacroRunResult cmd{};
    rc = lp_macro_run_command("/lua say \"one line\"", LP_MACRO_CHAT_LINE, &cmd);
    std::printf("lp_macro_run_command (/lua say): rc=%d outcome=%d "
                "(expect rc 1, outcome FAILED)\n", rc, cmd.outcome);
    check("run command rc is failure vs stub", rc != 0);
    check("run command outcome is FAILED vs stub",
          cmd.outcome == LP_MACRO_FAILED);

    /* ---- run command: on-chat callback registration ------------- */
    LpMacroRunResult cb{};
    rc = lp_macro_run_command("/lua on chat say \"pong\"", LP_MACRO_CONSOLE, &cb);
    std::printf("lp_macro_run_command (on chat): rc=%d outcome=%d "
                "(expect rc 1, outcome FAILED)\n", rc, cb.outcome);
    check("callback registration rc is failure vs stub", rc != 0);

    /* ---- run text: LSL source while the channel is OFF ---------- */
    LpMacroRunResult lsl{};
    rc = lp_macro_run_text("say \"from an object\"", LP_MACRO_LSL, &lsl);
    std::printf("lp_macro_run_text (LSL source): rc=%d outcome=%d "
                "(expect rc 1, outcome FAILED — channel OFF / stub)\n",
                rc, lsl.outcome);
    check("LSL run rc is failure vs stub", rc != 0);
    check("LSL run outcome is FAILED vs stub",
          lsl.outcome == LP_MACRO_FAILED);

    /* ---- callbacks ---------------------------------------------- */
    int count = lp_macro_callback_count();
    std::printf("lp_macro_callback_count: %d (expect -1 vs stub)\n", count);
    check("callback count is -1 vs stub", count == -1);
    rc = lp_macro_clear_callbacks();
    std::printf("lp_macro_clear_callbacks: rc=%d (expect 1 vs stub)\n", rc);
    check("clear callbacks rc is failure vs stub", rc != 0);

    /* ---- LSL / budget / enforcement status ---------------------- */
    int accepted = lp_macro_lsl_accepted();
    std::printf("lp_macro_lsl_accepted: %d (expect -1 vs stub)\n", accepted);
    check("LSL accepted is -1 vs stub", accepted == -1);
    int budget = lp_macro_step_budget();
    std::printf("lp_macro_step_budget: %d (expect -1 vs stub)\n", budget);
    check("step budget is -1 vs stub", budget == -1);
    int enforcement = lp_macro_enforcement_state();
    std::printf("lp_macro_enforcement_state: %d (expect -1 vs stub; "
                "0 = AllowAll once linked)\n", enforcement);
    check("enforcement state is -1 vs stub", enforcement == -1);

    std::printf("U-59 surface: base_not_linked (stub) — "
                "header/settings/run shapes proven, no live macro claimed\n");
    if (failures != 0) {
        std::printf("macro_harness: %d check(s) FAILED\n", failures);
        return 1;
    }
    std::printf("macro_harness: all stub checks passed\n");
    return 0;
}
