# Fluxo 11 Player UI UX Motion Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Documentar e deixar verificável o comportamento visual, de foco e de animação do player VOD do Fluxo 11, mantendo a PR alinhada aos estados aprovados e aplicando apenas as correções comprovadas no código atual.

**Architecture:** Preservar os módulos nativos existentes. O contrato fica na spec, a implementação continua distribuída entre `faixas.c`, `streams.c`, `legendasui.c`, `posplay.c` e `reacao.c`, e os testes headless exercitam os mesmos entry points usados pelo player. A evidência visual será registrada separadamente das provas de lógica.

**Tech Stack:** C nativo, SDL2, testes host shell/C, Python para gates, documentação Markdown.

**Spec:** `docs/superpowers/specs/2026-12-18-fluxo11-player-ui-ux-motion-design.md`

## Global Constraints

- Trabalhar na branch `fix/fluxo11-paridade-tv`.
- Não criar tokens ou dependências novas.
- Preservar a ilha e o relógio nativos.
- Não misturar Fluxo 05 nesta PR.
- Movimento reduzido fixa geometria e preserva alfa curto quando o componente já possui saída animada.
- Captura visual de aceite usa 1920×1080. Testes headless não substituem prova de TV real.

## Review Focus

- Cancelamento da lista de fontes deve conservar áudio e foco na linha de origem. Teste em Task 1.
- Confirmação de fonte externa deve devolver foco à chave e não fechar em estado inconsistente. Teste em Task 1.
- Atualização tardia de legendas deve preservar a linha por identidade. Teste em Task 2.
- Avaliação aberta deve congelar o temporizador durante Salvo e Desfazer e retomar ao fechar. Teste em Task 3.
- Movimento reduzido não deve deixar a chave ou a folha em estado intermediário. Teste em Task 1 e Task 3.

---

### Task 1: Consolidate audio-source sheet contract

**Files:**
- Modify: `src/faixas.c`
- Modify: `src/streams.c`
- Test: `tests/faixas_audioext_tv.c`
- Test: `tests/f10_lote1_core.sh` and `tests/f10_lote1_streams_core.c`

**Interfaces:**
- Consumes: existing audio source page state, focus callbacks, `audioext_*` state and sheet geometry.
- Produces: stable Back/OK behavior and one geometry source for the visible audio rows.

- [ ] **Step 1: Add or tighten the failing regression assertion**

  Cover the exact sequence of opening the external-source row, pressing Back, confirming a source and checking the resulting focus and sheet state. Cover reduced motion finishing the key transition in one update.

- [ ] **Step 2: Run the focused test before implementation**

  Run `bash tests/faixas_audioext_tv.sh` and `bash tests/f10_lote1_core.sh`. Expected result is a failure only when the requested invariant is missing.

- [ ] **Step 3: Implement the smallest correction**

  Keep the existing state machine. Ensure cancellation restores the source row and confirmation routes focus to the external-audio key. Reuse the existing `GradeAudio` geometry for rendering and pointer targets. Do not change copy or global tokens.

- [ ] **Step 4: Run the focused tests**

  Run `bash tests/faixas_audioext_tv.sh` and `bash tests/f10_lote1_core.sh`. Expected result is PASS for all variants emitted by the scripts.

- [ ] **Step 5: Commit**

  Commit message `fix(player): document and verify Fluxo 11 audio sheet contract`.

### Task 2: Verify subtitle UX and async identity behavior

**Files:**
- Modify: `src/legendasui.c` only if a failing assertion identifies a gap.
- Test: `tests/legendasui.c`
- Documentation: `docs/superpowers/specs/2026-12-18-fluxo11-player-ui-ux-motion-design.md`

**Interfaces:**
- Consumes: existing subtitle candidate identity, focus restoration and online search providers.
- Produces: test evidence for recommended, full, delayed-result, second-slot and Back states.

- [ ] **Step 1: Add a focused failing assertion for the documented state**

  Exercise a late online result after focus has moved and assert that the sheet stays open and the focused row remains identified by key.

- [ ] **Step 2: Run `bash tests/legendasui.sh` and observe the failure**

- [ ] **Step 3: Apply the minimal implementation fix if the invariant fails**

- [ ] **Step 4: Run `bash tests/legendasui.sh` and record the output**

- [ ] **Step 5: Commit**

  Commit message `test(player): cover Fluxo 11 subtitle state contract`.

### Task 3: Verify evaluation pause and resume timing

**Files:**
- Modify: `src/posplay.c` only if a failing assertion identifies a gap.
- Modify: `src/reacao.c` only if a failing assertion identifies a gap.
- Test: `tests/f11_lote2_core.c`

**Interfaces:**
- Consumes: `posplay_pausar_por_avaliacao`, rating state transitions and next-episode countdown.
- Produces: a deterministic pause/resume contract with cleanup when leaving end-of-video.

- [ ] **Step 1: Add a failing timing assertion**

  Open the rating overlay, advance the fake clock across the countdown, save and undo while it remains open, and assert that the remaining time does not change. Close the overlay and assert that the countdown resumes. Leave end-of-video and assert that the pause flag is cleared.

- [ ] **Step 2: Run `bash tests/f11_lote2_core.sh` and observe the failure**

- [ ] **Step 3: Implement the smallest state transition correction**

  Keep the pause ownership in `posplay`. Make every rating exit path release the pause and make end-of-video cleanup clear stale pause state. Do not alter the rating network workflow.

- [ ] **Step 4: Run `bash tests/f11_lote2_core.sh`**

  Expected result is PASS, including source, pause and no-next-episode cases.

- [ ] **Step 5: Commit**

  Commit message `fix(player): pause next episode countdown during rating`.

### Task 4: Add PR evidence and run gates

**Files:**
- Create: `docs/superpowers/specs/2026-12-18-fluxo11-player-ui-ux-motion-evidence.md`
- Modify: `Fluxo11-PR-atualizado.md` only if the branch handoff needs current results.

**Interfaces:**
- Consumes: focused test logs, `git diff --check`, portable gate output and available screenshot results.
- Produces: reviewer-facing evidence with exact commands, results and explicit hardware gaps.

- [ ] **Step 1: Run the focused suite and save logs**

  Run `bash tests/faixas_audioext_tv.sh`, `bash tests/f10_lote1_core.sh`, `bash tests/legendasui.sh` and `bash tests/f11_lote2_core.sh` with full logs saved under `docs/superpowers/evidence/`.

- [ ] **Step 2: Run repository checks**

  Run `git diff --check` and `TMPDIR=/tmp python3 -I tools/run-gates.py --repo . --layer portable --base origin/integracao/2.1`. Record blocked prerequisites as blocked, never as pass.

- [ ] **Step 3: Run available visual shot scripts**

  Run the relevant Fluxo 11 shot script if its local fixture is available. Record resolution and whether it is fixture or real-device evidence.

- [ ] **Step 4: Write the evidence report**

  Include changed files, UI/UX states, motion contract, command results, screenshot paths, and pending physical validation.

- [ ] **Step 5: Final review**

  Re-read the spec against the diff, inspect all changed tests, and verify no Fluxo 05 or unrelated behavior entered the PR.

## Completion checklist

- [ ] Spec and plan are committed with the implementation.
- [ ] Focused tests pass with fresh output.
- [ ] `git diff --check` passes.
- [ ] Portable gate result is recorded with blockers if any.
- [ ] Visual evidence states its source, resolution and limitations.
- [ ] Final diff is limited to Fluxo 11 player behavior and its documentation.
