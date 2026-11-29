---
name: triagem-21
description: "Inspect current state of integracao/2.1, open PRs, and GitHub issues using an opt-out autonomy model (free to pick any safe non-colliding work without waiting for devin: ready)."
triggers:
  - user
  - model
---

# `triagem-21` — State Sync & Opt-Out Triage (`integracao/2.1`)

Run this procedure whenever asked what has been done, what the current release status is, or what task to pick up next in `iqui27/nuvio-native-legacy`.

**Default rule (opt-out autonomy):** Devin is free by default to pick up and execute any eligible PR or issue targeting `integracao/2.1` **without waiting for `devin: ready`**. Use `devin: ready` only as an optional high-priority boost when present — never block work solely because `devin: ready` is absent.

## 1. Sync live repository & GitHub state (30-second audit)
1. Fetch latest shared integration state:
   ```bash
   export TMPDIR=/tmp
   git fetch --no-tags origin master integracao/2.1
   git log -n 20 --oneline origin/integracao/2.1
   ```
2. Query every page before filtering by base, labels, or priority:
   ```bash
   gh api --paginate 'repos/iqui27/nuvio-native-legacy/pulls?state=open&per_page=100' \
     --jq '.[] | {number, title, base: .base.ref, head: .head.ref, draft, labels: [.labels[].name], updated_at, mergeable_state}'
   gh api --paginate 'repos/iqui27/nuvio-native-legacy/issues?state=open&per_page=100' \
     --jq '.[] | select(has("pull_request") | not) | {number, title, labels: [.labels[].name], updated_at}'
   ```
   Linked issue–PR relationships are not included in those payloads. Before applying skip/blocked labels, perform a separate lookup of the counterpart in both directions (PR → linked/closing issues via `closingIssuesReferences`; issue → cross-referenced PRs via the issue timeline) and carry labels from both sides into the exclusion decision; never infer the counterpart's labels from the candidate alone.
3. Before ranking any PR, use Devin's `git_pr_checks` tool to inspect actual check runs; `mergeStateStatus` alone is not enough. Also inspect unresolved review threads for every candidate PR using that candidate's number from step 2 — never a fixed PR number. Treat a failed lookup as unknown rather than as zero unresolved threads, and keep the candidate number with the results:
   ```bash
   for PR in $(gh api --paginate 'repos/iqui27/nuvio-native-legacy/pulls?state=open&per_page=100' \
     --jq '.[] | select(.base.ref == "integracao/2.1") | .number'); do
     echo "PR #$PR unresolved review threads:"
     gh api graphql --paginate \
       -F owner=iqui27 -F name=nuvio-native-legacy -F number="$PR" \
       -f query='query($owner:String!, $name:String!, $number:Int!, $endCursor:String) { repository(owner:$owner, name:$name) { pullRequest(number:$number) { reviewThreads(first:100, after:$endCursor) { nodes { isResolved path comments(last:1) { nodes { author { login } body } } } pageInfo { hasNextPage endCursor } } } } }' \
       --jq '.data.repository.pullRequest.reviewThreads.nodes[] | select(.isResolved == false)'
   done
   ```

## 2. Opt-out exclusions (skip only to avoid collisions or hardware limits)
Skip only items falling into these explicit exclusions (report them under **In progress / Skipped**), unless the user explicitly asks otherwise:
- **Explicit skip/blocked labels:** `devin: skip`, `status: in progress`, `status: blocked`, `status: needs TV test`, or `status: fix in next release`. Apply these exclusions across a linked issue/PR pair: a blocking label on either item blocks both; do not route around `devin: skip` by taking its linked issue.
- **Active external workflows & locked files:** external Draft PRs, active multi-host UI/Pencil implementation branches (`lote/fluxo*`, `ux21/*` unless marked `devin: ready`), or any PR/issue touching files actively locked by local agents (check open PR file overlaps and latest Poke log entries — e.g., if `lote/fluxo00-*` locks `src/text.c`, defer other PRs modifying `src/text.c`).
- **Hardware-only / capture-only tasks:** work requiring physical LG C9, Samsung Tizen TV, or external 1920x1080 screenshot capture rigs unavailable in the cloud VM.
- **Visual merge guardrail:** you may review or fix compilation/lint/gate checks on non-colliding PRs, but **never auto-merge** PRs changing UI layout, focus/Back behavior, keyboards, animations, or shaders without attached 1920x1080 captures and visual approval; motion and boot shader changes also require real-TV FPS proof.

## 3. Rank candidate next actions
Evaluate all non-excluded candidates in strict priority order:
1. **Priority boost (`devin: ready`):** any PR or issue explicitly labeled `devin: ready` (optional boost, never required).
2. **Collision-free open PRs on `integracao/2.1`:** infra, `tools/run-gates.py`, config/docs, or isolated non-UI C bugfixes/backports that need rebase/conflict resolution, gate fixes, or objective review follow-up; use step 3's details rather than `mergeStateStatus` alone, and treat passing checks plus resolved threads as readiness evidence after repair rather than eligibility gates.
3. **Collision-free open issues targeting `integracao/2.1`:** scoped C bugfixes, backports, or tests fully verifiable on Linux/macOS (`tools/run-gates.py`) without physical TV hardware.

## 4. Output & execution handoff
- Summarize concisely in 3 blocks: **Recently landed on `integracao/2.1`**, **In progress / Skipped (avoided collisions)**, and **Recommended / Active next step**.
- Proceed directly according to authorization using `.devin/rules/integracao-21.md`, `REVIEW.md`, and `.agents/skills/integracao-pr/SKILL.md`. Verify on Linux with `TMPDIR=/tmp python3 -I tools/run-gates.py --repo . --layer portable --base origin/integracao/2.1`; on macOS use `TMPDIR=/tmp python3 -I tools/run-gates.py --repo . --layer all --base origin/integracao/2.1`.
