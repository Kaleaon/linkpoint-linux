# C494 — Merge Queue guardrails (mirror cycle 494, Linux)

Target: Android PR #264 "fix(ci): restore broken build,
re-enforce guardrails, and enable Merge Queue" (merge
`8fe5468bfb05e6544f3dbd8a1b9c92ca761fdc7d`, head `b796baa7`,
base `f1e2af0f`, 223 files +20584/−21431), read exact via PAT
`gh.py` (`GH_LIMIT=10000000`, pulls/264 + files, 3 pages).

## Split: restore/tooling vs substantive

The bulk of PR #264 is restore + ktlint reformat and is **not**
re-landed: blank-line/import reordering across ~119 src + 95
test files, `gradle/verification-keyring.keys` 2939/2938,
ViewerSession/ViewerHost/WorldScreen reformats,
localization/lint restore, `.editorconfig` rule disables, the
SDK 37.2 bump, and the dependabot ignore removal. That
territory is already mirrored (c450 build manifest, c451,
c452 version metadata, c457/c458/c487 localization, c466
exec-bit pin).

The one bounded substantive slice not mirrored in cycles
≤493 is **Merge Queue support**. Before this cycle Linux had
no `.github/` directory and no `merge_group` anywhere, so no
required check could ever report inside a queue.

## Decisions

- **D-C494-1 events.** Required-check workflows trigger on
  `pull_request` **and** `merge_group` (`ci.yml`,
  `opensim-live.yml`); ci also keeps `workflow_dispatch`,
  opensim-live also push-to-main + schedule. Change-detection
  checkout (`fetch-depth: 0`) runs for pull_request,
  merge_group and push only.
- **D-C494-2 ratchet base** (`reusable-verify.yml` exact
  order): PR with merge-commit shape (`HEAD^2` == PR head)
  → PR base, fetched if absent; else `merge_group` with
  `base_sha` → that base, fetched if absent; else push with
  non-zero, locally-present `before` → `before`; else
  `HEAD~1`; else none. The merge_group arm precedes the push
  arm so queue runs never diff against a stale baseline.
- **D-C494-3 diff base** (`opensim-live.yml` exact): PR diffs
  `pr.base..HEAD`, queue diffs `merge_group.base_sha..HEAD`,
  everything else `before..HEAD_SHA`.
- **D-C494-4 always-reporting gate.** The gate job runs
  `if: always()` and passes when the gated job passed **or**
  was intentionally skipped (docs/app-only), so branch
  protection and the queue can require it without stalling.
  Failure never passes; cancelled fails closed here.
- **D-C494-5 ruleset** (`docs/AUTO-PUBLISH.md` exact):
  `refs/heads/main`, no direct/force pushes or deletion,
  `bypass_actors: []`, PRs required, strict up-to-date
  checks, four required checks (`verify / Core & MockGrid
  JVM Tests`, `verify / Android App Unit Tests & Lint`,
  `verify / Android App Debug & Release APKs`,
  `OpenSim Live Gate`) each triggered on both events, plus
  the `merge_queue` rule: grouping `ALLGREEN`, method
  `SQUASH`, check-response timeout 60 minutes.
- **D-C494-6 pinned actions.** Every external action ref is
  `owner/repo@<40-hex sha>` (e.g. the checkout pin in the
  header); tags, branches and short shas are rejected. Queue
  runs use the same pinned refs as PR runs.

## Linux translation (contract-only, labelled)

`include/linkpoint_linux/MergeQueueGuardrails.h` is a Qt-free
contract. The Linux shape it pins: one `ci.yml`
(pull_request + merge_group + workflow_dispatch) running the
g++ ASan/UBSan harness suite as the required check, a Qt6/
Filament job labelled pending until the distro toolchain
exists, `fetch-depth: 0`, pinned action SHAs, no secrets on
queue runs, an always-reporting gate, exec-bit guardrails,
and a docs-only fast path. **No workflow file is claimed
live and no ruleset is claimed applied server-side** — that
wiring is the catch-up. Qt6 build and base `.so` link remain
pending, as before.

## Defects not copied

1. Dependabot compose-bom/coil ignores dropped in the same
   PR that bumps compileSdk — re-red risk carried silently.
2. `AGENTS.md` states targetSdk 37 in one line, 35 in
   another.
3. `.editorconfig` disables seven ktlint rules plus
   `max_line_length` while the PR claims guardrails
   re-enforced.
4. `merge_queue` is documented only — no ruleset file
   changes among the 223, so nothing server-side is proven
   applied.
5. PR ratchet requires `HEAD^2` == PR head, else silently
   falls through to `HEAD~1`.
6. OpenSim else-arm diffs schedule/dispatch as if push
   (empty `before`).
7. Gate cancelled outcome unspecified upstream.
8. PR body lists three required checks; AGENTS/AUTO-PUBLISH
   list four (the four govern here).
