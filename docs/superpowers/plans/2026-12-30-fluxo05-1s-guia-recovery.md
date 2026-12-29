# Fluxo 05 · 1S Guia Recovery Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Implement the approved Fluxo 05 1S states for channel recovery actions, Guide→Ajustes entry, source-import recovery, and Guide error preservation without changing Fluxo 08.

**Architecture:** Keep the Guide as the owner of live-TV channel actions and error context. Extend the existing `guiav5ui.c`/`guiav5_doca.inc` state machine with stable action IDs and small state flags, reusing the existing source wizard, PIN worker, and Guide recovery APIs rather than adding a parallel flow. Add a focused harness for state/interaction contracts and a supplemental capture map for the approved J-24–J-37 screens.

**Tech Stack:** C, SDL2, existing Nuvio Guide v5 UI, shell test harnesses, JSON capture-map metadata.

**Spec:** `C:/Users/henri/Nuvio/fluxo05.pen` frames J-24–J-37; `C:/Users/henri/Nuvio/docs/fluxos/fluxo05/LOTES.md`; `C:/Users/henri/Nuvio/docs/fluxos/fluxo05/analise-fluxo05.md`.

## Global Constraints

- Base branch is `origin/integracao/2.1`; implementation stays on `lote/fluxo05-1s-guia-recovery`.
- White focus styling remains the default; no new accent-only focus treatment.
- Fluxo 08 is unchanged.
- The Guide keeps the selected live-TV context during recovery and exposes a direct recovery action.
- Visible Back is not added for non-Samsung TV flows; remote Back remains the platform fallback.
- PIN-protected channel changes require the profile PIN; failed PIN keeps the protected channel context.
- Do not log real source URLs, credentials, or account data.

## Review Focus

- Long-OK on a channel must expose source switching and channel PIN actions without losing the focused channel. Test: Task 1.
- Turning channel protection off must go through the existing PIN worker and preserve the channel on failure. Test: Task 1.
- A failed source/import must keep the last usable Guide state and expose retry/edit/remove actions. Test: Task 2.
- A channel with no EPG must show live loading context without inventing a program. Test: Task 3.
- Guide→Ajustes→TV ao vivo must return to the same Guide context on Back. Test: Task 4.

---

### Task 1: Channel recovery actions and per-channel PIN

**Status:** Implemented source-variant picker and PIN-gated channel protection toggle; compiled IBM verification remains pending.

**Files:**
- Modify: `src/guiav5ui.c`
- Modify: `src/guiav5_doca.inc`
- Create: `tests/f05_1s_guia_recovery.c`
- Create: `tests/f05_1s_guia_recovery.sh`

**Interfaces:**
- Consumes: existing `GVCh` focus resolution, `guia_fonte_saude`, `guia_fonte_alternar`, `want_pin`, `rules`, and `save_rules`.
- Produces: stable channel-option action IDs for source switching and channel PIN; source picker returns to `canal-opcoes`; disabling protection opens `parental-pin` with the existing worker path.

- [x] **Step 1: Write the failing harness assertions**
  - Seed one focused channel with two sources and no PIN rule.
  - Assert `canal-opcoes` registers a source-switch action and a channel-PIN action.
  - Activate source switching; assert the picker lists the same channel’s enabled/disabled sources and selecting one returns to the Guide with the same channel id.
  - Activate channel PIN; assert the rule is enabled without changing another channel.
  - With the rule enabled, activate the same action; assert `parental-pin` opens and a failed PIN leaves the rule enabled.

- [x] **Step 2: Run the focused harness and verify it fails for the missing actions**

  Run: `bash tests/f05_1s_guia_recovery.sh`

  Expected: FAIL because the new source-switch and channel-PIN action IDs/screens are absent.

- [x] **Step 3: Implement the minimal channel-action state**
  - Add stable action IDs after the existing channel-option IDs; preserve all existing IDs.
  - Add a `canal-fontes` Guide overlay that renders only sources for the focused channel, marks the active source, and keeps the channel identity in the return path.
  - Add channel protection toggle behavior: enabling writes the channel rule immediately; disabling routes through `want_pin(0)` and only removes the rule after the existing PIN worker succeeds.
  - Keep all new focus surfaces white and register no background hitboxes while a sheet is open.

- [x] **Step 4: Run the focused harness and verify it passes**

  Run: `bash tests/f05_1s_guia_recovery.sh`

  Expected: PASS with all channel-action assertions green.

- [ ] **Step 5: Commit**

  ```bash
  git add src/guiav5ui.c src/guiav5_doca.inc tests/f05_1s_guia_recovery.c tests/f05_1s_guia_recovery.sh
  git commit -m "feat(fluxo05): add live-tv channel recovery actions"
  ```

### Task 2: Source setup recovery states

**Files:**
- Modify: `src/guiav5ui.c`
- Modify: `src/guiasetup.inc`
- Modify: `src/celular.c` or `src/celular.h` only if the existing state API cannot represent stopped import
- Modify: `tests/f05_1s_guia_recovery.c`

**Interfaces:**
- Consumes: `setup-arquivo`, `setup-importar`, `setup-teste`, `setup-pronto`, `phone_stage`, `celular_estado`, and the existing source rollback snapshot.
- Produces: visible recovery states for J-28 (file choice), J-29 (stopped import with preserved file), and J-30 (invalid M3U with choose/retry/remove actions).

- [ ] **Step 1: Add failing state assertions**
  - Assert setup-arquivo exposes a TV-local file action and a URL fallback.
  - Simulate stopped phone import and assert the page says the file remains on this TV and offers retry/continue without deleting the saved file.
  - Feed invalid M3U and assert the source setup exposes explicit invalid-format copy plus choose-again/retry/remove actions.

- [ ] **Step 2: Run the focused harness and verify it fails**

  Run: `bash tests/f05_1s_guia_recovery.sh`

  Expected: FAIL on the missing recovery copy/actions or incorrect state transition.

- [ ] **Step 3: Implement the minimal recovery states**
  - Use explicit setup recovery state flags, not string matching on translated copy.
  - Preserve the existing source snapshot until the user confirms removal or successful replacement.
  - Route retry to the current setup step, choose-again to the file selector state, and remove to the existing source rollback/removal path.
  - Keep `Fluxo 08` source setup behavior unchanged.

- [ ] **Step 4: Run the focused harness and verify it passes**

  Run: `bash tests/f05_1s_guia_recovery.sh`

  Expected: PASS.

- [ ] **Step 5: Commit**

  ```bash
  git add src/guiav5ui.c src/guiasetup.inc src/celular.c src/celular.h tests/f05_1s_guia_recovery.c
  git commit -m "feat(fluxo05): recover failed live-tv imports"
  ```

### Task 3: Guide saved-grade and no-program states

**Files:**
- Modify: `src/guiav5ui.c`
- Modify: `src/guiav5_doca.inc`
- Modify: `tests/f05_1s_guia_recovery.c`

**Interfaces:**
- Consumes: `gv_fonte_falha`, `gd_faixa`, `guia_programa_agora`, `guia_programa_proximo`, and existing retry/diagnostic actions.
- Produces: J-32 saved-grade recovery copy/actions and J-33 no-program loading state, with the selected channel and Guide page preserved.

- [ ] **Step 1: Add failing assertions**
  - Simulate a failed source with cached Guide data; assert the Guide still renders the saved grid and exposes retry plus diagnostics.
  - Simulate a focused channel without EPG; assert no fake title is generated, the channel remains focused, and the state exposes a live-loading message.

- [ ] **Step 2: Run the focused harness and verify it fails**

  Run: `bash tests/f05_1s_guia_recovery.sh`

  Expected: FAIL on the missing saved-grade/no-program state contract.

- [ ] **Step 3: Implement the minimal Guide states**
  - Keep the existing saved grid data visible while the source is unavailable.
  - Make retry call the existing Guide reload path; make diagnostics use the existing `livetv_diag_pedida` bridge.
  - Render the no-program state from channel identity and current time only; do not create a synthetic EPG program.
  - Preserve the current channel/focus through all recovery actions.

- [ ] **Step 4: Run the focused harness and verify it passes**

  Run: `bash tests/f05_1s_guia_recovery.sh`

  Expected: PASS.

- [ ] **Step 5: Commit**

  ```bash
  git add src/guiav5ui.c src/guiav5_doca.inc tests/f05_1s_guia_recovery.c
  git commit -m "feat(fluxo05): preserve guide context during live-tv errors"
  ```

### Task 4: Guide→Ajustes route and capture metadata

**Files:**
- Modify: `src/guiav5ui.c`
- Create: `docs/fluxos/fluxo05/capture-map/CAPTURE-MAP.lote-1s-guia-recovery.json`
- Create: `docs/fluxos/fluxo05/atlas-fluxo05-1s.json`
- Modify: `tests/f05_1s_guia_recovery.c`

**Interfaces:**
- Consumes: existing `ajustes` sheet, `fontes-gerenciar`, `sources_options`, and approved Pencil IDs from J-24–J-37.
- Produces: Back-safe Guide→Ajustes→TV ao vivo navigation and machine-readable capture entries for the 14 approved states.

- [ ] **Step 1: Add failing navigation and metadata assertions**
  - Assert entering `ajustes` from the Guide preserves the focused channel and returning through `fontes-gerenciar` returns to the same Guide page/focus.
  - Assert the supplemental capture map contains J-24 through J-37 with `pencilRef`, `expectedFocusKey`, `captureSource`, `materialRequested`, and `checkRegion` fields.

- [ ] **Step 2: Run the focused harness and verify it fails**

  Run: `bash tests/f05_1s_guia_recovery.sh`

  Expected: FAIL until the route and metadata are present.

- [ ] **Step 3: Implement the route and metadata**
  - Keep the existing `sources_options` return path and repair only the missing Guide focus restoration.
  - Add the supplemental atlas/capture-map entries without changing the 45-entry official Fluxo 05 map.
  - Use `materialRequested: "vidro"`, `solidPose` from the lot contract, and stable focus keys for every entry.

- [ ] **Step 4: Run the focused harness and verify it passes**

  Run: `bash tests/f05_1s_guia_recovery.sh`

  Expected: PASS.

- [ ] **Step 5: Run the existing Fluxo 05 Guide regression harnesses**

  Run: `bash tests/f05_1a_guia.sh` and `bash tests/f05_1b_liveplayer.sh`

  Expected: the scripts reach their compiler/test steps; any environment-only prerequisite failure is recorded separately and not masked.

- [ ] **Step 6: Commit**

  ```bash
  git add src/guiav5ui.c tests/f05_1s_guia_recovery.c docs/fluxos/fluxo05
  git commit -m "docs(fluxo05): register 1s guide recovery states"
  ```
