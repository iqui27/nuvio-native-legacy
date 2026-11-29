---
name: integracao-pr
description: Rebase, resolve conflicts, verify portable/macOS C gates, and prepare PRs targeting integracao/2.1 for merge without dropping merged features or bypassing visual/TV checks.
triggers:
  - user
  - model
---

# `integracao-pr` — Queue Integration & Gate Checklist (`integracao/2.1`)

Read `.devin/rules/integracao-21.md` and `REVIEW.md` before modifying any PR branch.

## Procedure per PR

1. **Sync & inspect scope**
   - `git fetch --no-tags origin +refs/heads/integracao/2.1:refs/remotes/origin/integracao/2.1`
   - Inspect target files (`git diff --stat origin/integracao/2.1...HEAD`), base commit, and whether the PR modifies UI/focus/motion/shaders or hot shared files (`src/idioma.inc`, `src/app.c`, `src/home.c`, `src/ajustes.c`, `src/login.c`).

2. **Rebase & semantic conflict resolution**
   - Rebase or merge onto latest `origin/integracao/2.1` sequentially (`1 PR at a time`).
   - Resolve conflicts semantically (never use blind `--ours` or `--theirs`), keeping all 29 i18n language tables aligned (`tools/idiomas.py`) and preserving platform `#ifdef` guards.
   - **No Tizen WGT & shared i18n discipline:** Tizen WGT (`.wgt`, `tools/tizen-shell.html`, `tools/tizen3-lite-shell.html`) is permanently discontinued and unsupported — never maintain, fix, flag, or require tests for WGT (Samsung Tizen targets native `.tpk` `NV_TPK` / `NV_TPK40` only). Defer standalone/global translation sweeps in `src/idioma_*.h` while active Pencil UI stacks (`lote/fluxo*`) are open, while still keeping all 29 tables complete via `tools/idiomas.py` on any non-colliding PR that adds user-facing strings.

3. **Run `tools/run-gates.py`**
   - Always set `TMPDIR=/tmp`.
   - On **macOS**:
     ```bash
     TMPDIR=/tmp python3 -I tools/run-gates.py --repo . --layer all --base origin/integracao/2.1
     ```
   - On **Linux**:
     ```bash
     TMPDIR=/tmp python3 -I tools/run-gates.py --repo . --layer portable --base origin/integracao/2.1
     ```
   - Add `--lote-tests tests/<relevant>.sh` for the modules touched by the PR (skipping interactive GUI `*_shot.sh` scripts on headless machines).
   - Add `--strict-hex` when validating token-compliant UI PRs after `src/nv_tokens.h` lands.

4. **Update PR & respect merge gate**
   - Summarize: base `integracao/2.1` SHA, conflicts resolved, exact `tools/run-gates.py` pass/warn/skip summary, and any remaining external visual capture / real-TV FPS checks.
   - If the PR alters UI, focus, Back/input mapping, keyboard, animation, or shaders, do **not** merge until external visual review (`VEREDITO PARIDADE PENCIL OK`, or `VEREDITO REGRESSÃO OK` only for internal non-redesign lots) — and real-TV FPS proof where required — is confirmed. Static PNG visual review may inherit a previously approved `VEREDITO PARIDADE PENCIL OK` **only** when the C-only follow-up touches **zero** render, layout, token, asset, shader, input/key-mapping (e.g. `src/tpkteclas.c`, `src/tpk.c`, `src/okgesto.h`), focus, Back, keyboard/IME, or motion/timing files **and** the rebuilt harness reproduces byte-identical PNG SHA-256 hashes for every mapped state; this never waives cross-provider C diff review, functional gates, or independent real-TV FPS proof.
