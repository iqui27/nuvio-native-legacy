---
name: triagem-21
description: Inspect current state of integracao/2.1, open PRs, and GitHub issues so Devin knows what has already landed, what external agents own, and what safe next task to propose or execute.
triggers:
  - user
  - model
---

# `triagem-21` — State Sync & Next-Step Triage (`integracao/2.1`)

Run this procedure whenever asked what has been done, what the current release status is, or what task to pick up next in `iqui27/nuvio-native-legacy`.

## 1. Sync live repository & GitHub state (30-second audit)
1. Fetch latest shared integration state (always keep `TMPDIR=/tmp`):
   ```bash
   git fetch --no-tags origin master integracao/2.1
   git log -n 20 --oneline origin/integracao/2.1
   ```
2. Query live PRs and open issues via `gh`:
   ```bash
   gh pr list --repo iqui27/nuvio-native-legacy --state open --limit 30 --json number,title,baseRefName,headRefName,isDraft,labels,updatedAt,mergeStateStatus
   gh issue list --repo iqui27/nuvio-native-legacy --state open --limit 30 --json number,title,labels,updatedAt
   ```

## 2. Respect ownership boundaries (never duplicate external work)
Skip automatically (report under **In progress / Skipped** instead of modifying) unless the user explicitly overrides:
- Any PR or issue labeled `devin: skip`, `status: in progress`, `status: blocked`, `status: needs TV test`, or `status: fix in next release`.
- Active multi-host UI/Pencil visual implementation branches (`lote/fluxo*`, `ux21/*`) unless explicitly labeled `devin: ready`.
- Hardware-only or capture-only tasks requiring physical LG C9, Samsung Tizen TV, or external 1920x1080 screenshot capture rigs unavailable in the cloud VM.

## 3. Rank candidate next actions
Evaluate remaining candidates in strict order:
1. **Unblock Devin-eligible open PRs on `integracao/2.1`:** PRs labeled `devin: ready` or non-visual C/tooling/bugfix PRs with merge conflicts, failing `tools/run-gates.py` checks, or unaddressed objective review comments.
2. **Scoped `devin: ready` issues:** C bugfixes, backports, or test/gate improvements targeting `integracao/2.1` that are fully verifiable on Linux/macOS (`tools/run-gates.py`) without physical TV hardware.
3. **Read-only backlog triage:** if nothing actionable has `devin: ready`, propose the top 2–3 safest candidates from open PRs/issues, citing blockers or verification gaps.

## 4. Output & execution handoff
- Summarize concisely in 3 blocks: **Recently landed on `integracao/2.1`**, **In progress / Skipped (avoided collisions)**, and **Recommended next step**.
- If authorized to implement the chosen step, follow `.devin/rules/integracao-21.md`, `REVIEW.md`, and `.agents/skills/integracao-pr/SKILL.md`, and verify with `TMPDIR=/tmp python3 -I tools/run-gates.py --repo . --layer portable --base origin/integracao/2.1`.
