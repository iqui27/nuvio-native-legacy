# Repository Rules — `integracao/2.1`

## 1. Target branch & integration cadence
- Target `integracao/2.1` for all integration work. Never modify `master` and never force-push shared `integracao/2.1`.
- Merge/rebase **one PR at a time** in dependency order: foundations and tokens (`src/nv_tokens.h`, `tools/tokens/*`, base backports) first, followed by dependent screen/flow PRs.
- Parallel child sessions may be used only for logically independent, non-overlapping slices; serialize merges touching shared hot files (`src/idioma.inc`, `src/app.c`, `src/home.c`, `src/ajustes.c`, `src/login.c`).

## 2. Semantic conflict resolution
- Never blindly resolve conflicts with `git checkout --ours` or `--theirs` in `src/idioma.inc`, `src/app.c`, `src/home.c`, `src/ajustes.c`, or `src/login.c`.
- Merge both sides semantically, verify existing i18n keys and handlers remain intact, and review the full diff before pushing.

## 3. UI, tokens & i18n discipline
- Do not invent layout, spacing, color values, or copy outside approved `[spec]` boards. If a spec conflict needs a design choice, pause and ask instead of guessing.
- Once `src/nv_tokens.h` exists on the branch, use `NV_*` tokens (`nv_tokens.h`), `ajustes_acento`/`uAcento` highlights, and `i18n()` across all 29 languages. Keep backend/server changes in separate PRs.
- Preserve `#ifdef NV_TPK`, `NV_TPK40`, `NV_WEBOS`, and `NV_TOUCH_UI` isolation; never link `-lcurl` in webOS ARM builds.
- **No Tizen WGT support:** Tizen WGT (`.wgt`, `tools/tizen-shell.html`, `tools/tizen3-lite-shell.html`) is permanently discontinued and unsupported. Do not maintain, fix, flag, or require tests for WGT paths; Samsung Tizen targets native `.tpk` (`NV_TPK` / `NV_TPK40`) only.
- Never commit `.claude/agents/`, `local.properties`, signing keystores, PNG screenshots, or temporary logs.

## 4. Environment & gates (`tools/run-gates.py`)
- Always run commands with `export TMPDIR=/tmp` (never assume local external mount paths exist).
- On macOS environments (once SDL2 formulas are installed via Homebrew in `/opt/homebrew`):
  `TMPDIR=/tmp python3 -I tools/run-gates.py --repo . --layer all --base origin/integracao/2.1`
- On Linux environments:
  `TMPDIR=/tmp python3 -I tools/run-gates.py --repo . --layer portable --base origin/integracao/2.1`
- Pass module-specific test scripts via `--lote-tests tests/<mod>.sh ...` when relevant. Skip `*_shot.sh` interactive GUI captures on headless VMs (visual captures run outside the cloud workspace).

## 5. Merge policy
- Never auto-merge PRs with UI, focus, keyboard, motion, or shader changes before external 1920x1080 captures + visual review approval (plus real-TV FPS proof on motion/boot shaders) are posted.
- Leave every prepared PR cleanly rebased onto `origin/integracao/2.1` with gate results and a concise summary (`base SHA`, resolved conflicts, gate pass/skip table, and remaining visual/TV checks).
