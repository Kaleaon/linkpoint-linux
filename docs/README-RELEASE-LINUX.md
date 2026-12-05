# README release line — Linux (mirror cycle 182)

Mirror of the Android README/workflow auto-update (Kaleaon/Linkpoint-Android
commits c48e8edd + 591704cf, remote head 591704cf): a live shields.io badge
plus a marker-wrapped `Current release` block, and an `update-readme` job in
the publish workflow that rewrites the marker block to the just-published
version after each release.

## What is real here — and what is not

- **Zero releases published.** Verified 2026-12-05 via the GitHub API
  (`GET /repos/Kaleaon/linkpoint-linux/releases` → `[]`). No version
  number is named anywhere in this repo's README, and none is invented
  here.
- **The README already carried an honest line.** Since mirror cycle 1 it
  read `**Current release:** none published yet · [Releases](...)`. That
  line was accurate, not stale — it is kept verbatim, now wrapped in the
  `<!-- LATEST-RELEASE:START -->` / `<!-- LATEST-RELEASE:END -->` markers
  so the future update-readme job has its anchor.
- **The badge is honest with zero releases.** Shields shows "no releases"
  for a repo with none; it flips to the real version the moment the first
  release is published. Nothing in the badge claims a release exists.

## Decision: markers now, job later

The marker block was added NOW (with the honest "none published yet"
placeholder inside the markers) rather than deferred until the first
release, because the anchor must exist before the first release workflow
runs — the updater replaces the whole marker block by regex, and adding
markers in the same commit as the first release would race the job that
needs them. The placeholder text is the pre-existing honest line, so
nothing new is asserted.

## The update-readme job — PENDING UNTIL FIRST RELEASE

This repo has **no `.github/workflows/` at all** — no CI workflow and no
publish/release workflow. No publish workflow was invented for this cycle:
a release workflow with no release to publish would be fake parity. The
job below is the Android pattern translated to this repo, to be added
when the first release workflow is created. It is a pattern, not a
live job — do not claim the README auto-updates until it lands in a
real workflow.

```yaml
  update-readme:
    name: Update README latest-release line
    needs: [build, release]
    runs-on: ubuntu-latest
    timeout-minutes: 10
    permissions:
      contents: write
    steps:
      - name: Check out main
        uses: actions/checkout@v5
        with:
          ref: main
          fetch-depth: 0

      - name: Write README release-line updater
        run: |
          cat > update_readme_release.py <<'PYEOF'
          import os, re, pathlib
          version = os.environ["VERSION_NAME"]
          tag = "v" + version
          line = ("**Current release: [" + tag + "](https://github.com/Kaleaon/linkpoint-linux/releases/tag/" + tag + ")**"
                  " \u00b7 [Download the latest release](https://github.com/Kaleaon/linkpoint-linux/releases/latest)"
                  " \u00b7 [All releases](https://github.com/Kaleaon/linkpoint-linux/releases)")
          p = pathlib.Path("README.md")
          text = p.read_text()
          block = "<!-- LATEST-RELEASE:START -->\n" + line + "\n<!-- LATEST-RELEASE:END -->"
          if "<!-- LATEST-RELEASE:START -->" in text:
              text = re.sub(r"<!-- LATEST-RELEASE:START -->.*?<!-- LATEST-RELEASE:END -->", block, text, flags=re.S)
          else:
              text = re.sub(r"\*\*Current release:.*", line, text, count=1)
          p.write_text(text)
          print("README current-release line set to " + tag)
          PYEOF

      - name: Commit and push README update
        env:
          VERSION_NAME: ${{ needs.build.outputs.version_name }}
        run: |
          git config user.name "github-actions[bot]"
          git config user.email "41898282+github-actions[bot]@users.noreply.github.com"
          for attempt in 1 2 3; do
            git fetch origin main
            git checkout -B main origin/main
            python3 update_readme_release.py
            if git diff --quiet -- README.md; then
              echo "README already shows v${VERSION_NAME}; nothing to commit."
              exit 0
            fi
            git add README.md
            git commit -m "docs: show latest release v${VERSION_NAME} in README [skip ci]"
            if git push origin main; then
              echo "README updated to v${VERSION_NAME}."
              exit 0
            fi
            echo "Push rejected (attempt ${attempt}); retrying on fresh main..."
            sleep $((attempt * 5))
          done
          echo "Could not push README update after 3 attempts." >&2
          exit 1
```

Differences from the Android original, all mechanical: `Kaleaon/Linkpoint-Android`
→ `Kaleaon/linkpoint-linux` in the three URLs, and the job's `needs` must
match whatever the Linux release workflow names its build/release jobs
(`build`/`release` above are the Android names — rename to fit). The
`[skip ci]` commit and the 3× retry on fresh main are kept verbatim.

When the first release workflow is created it must also carry the
loop guard the Android side has: README-only pushes are paths-ignored
by the publish workflow, so the `[skip ci]` README commit cannot
re-trigger a release.

## Verification (cycle 182)

- README badge line + marker lines grep-pinned (see below).
- Zero-releases fact from the live API, not assumed.
- No workflow YAML was edited — none exists — so no YAML parse check
  applies; the pattern above is a doc snippet, and it must be YAML-parsed
  when it lands in a real workflow file.
- Existing harness suite untouched: nothing under `tools/` changed, no
  re-run needed. No Qt 6 build here (no Qt 6 on VM) — Linux proof
  pending, as ever.
- No C ABI header symbols added and no new harness for this cycle —
  there is no contract surface here and inventing one would be fake
  parity.
