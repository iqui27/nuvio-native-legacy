# Code Review & Auto-Fix Guidelines (`integracao/2.1`)

## High-scrutiny areas
- Hot multi-feature files: `src/idioma.inc`, `src/app.c`, `src/home.c`, `src/ajustes.c`, `src/login.c`, `src/teclado.c`, `src/perfilsel.c`, `src/boot.c`
- Platform build gates: `#ifdef NV_TPK`, `NV_TPK40`, `NV_WEBOS`, `NV_TOUCH_UI` (Samsung Tizen targets native `.tpk` only — no `.wgt`)

## Flag / block (`P0` / `P1`)
- **Tokens & colors:** Once `src/nv_tokens.h` exists on the target branch, flag raw UI hex color literals or magic layout pixels introduced in modified `src/*.c` or `src/*.h` files (`NV_*` macros must be used instead), as well as any `peach*` token usage.
- **Accent & contrast:** Flag highlights or interactive focus styling that bypass `ajustes_acento`/`uAcento`, or accent/focus combinations violating adaptive ink contrast (`>= 4.5:1` for ink over accent; `>= 3:1` for focus rings).
- **29-language i18n:** Flag any new user-facing string missing `i18n()` or missing translations across the 29 language tables (`python3 -I tools/idiomas.py` must pass; differential `python3 -I tools/varredura-i18n.py` must have `0` findings in PR-touched `src/*.c` files and section `(3) == 0`).
- **Incomplete merges / dropped code:** In conflict-heavy files (`src/idioma.inc`, `src/app.c`, `src/home.c`, `src/ajustes.c`, `src/login.c`), flag any merge/rebase resolution that drops functionality or strings from previously merged PRs.
- **Platform linkage & isolation:** Block adding `-lcurl` to webOS ARM link flags (`rede.c` resolves `libcurl` via `dlopen`) or regressing `NV_TPK` / `NV_TPK40` / `NV_WEBOS` / `NV_TOUCH_UI` separation.
- **Repository hygiene & scope:** Block committing `.claude/agents/`, `local.properties`, keystores, temporary PNGs, build logs, or bundling backend/server changes into client PRs (server updates belong in a separate server PR).
- **Unverified visual merges:** Flag PRs touching UI layout, focus/Back rules, keyboard layouts, animations, or shaders if marked ready to merge without attached 1920x1080 visual captures + visual approval (and real-TV FPS proof for motion/boot shader changes).

## Do NOT flag / Auto-Fix boundaries
- **Do NOT** flag pre-existing `tools/varredura-i18n.py` findings in untouched legacy files outside the PR diff, and do NOT refactor unrelated legacy files inside a scoped PR.
- **Do NOT** flag the pre-existing link failure in `tests/login418.sh` (`src/sessao.c` missing stubs in `tests/login418.c` on base `84136d464`) unless the PR modifies `src/sessao.c` or `tests/login418.c`.
- **Do NOT** flag the documented brand logo gradient stops (`#079DFB`, `#1F62FE`, `#584DFD`, `#793CFF`, `#9717FF`, `#65BBFE`, `#4D88FCA2`, `#3B66FC00`).
- **Do NOT** flag Tizen WGT (`.wgt`, `tools/tizen-shell.html`, `tools/tizen3-lite-shell.html`) behavior, dismissals, or bridge gaps — Tizen WGT is permanently discontinued/unsupported; Samsung Tizen targets native `.tpk` (`NV_TPK` / `NV_TPK40`) only.
- **Auto-Fix boundary:** Fix objective lint/token/i18n/compiler findings directly, but NEVER let Auto-Fix invent UI layout, color values, or user-facing text changes when a design `[spec]` requirement is ambiguous — post a review comment requesting human confirmation instead.
