# Fluxo 08 Ajustes UX Paridade Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:executing-plans or superpowers:subagent-driven-development to implement this plan task-by-task.

**Goal:** Implement and verify the Fluxo 08 Ajustes contracts for safe layout bounds, usable controls, deterministic reduced motion, and parity evidence.

**Architecture:** Keep the existing three-island and Palco renderer. Centralize the minimum control height and scene transition duration in the existing settings renderer and token header, then pin the contracts with local C tests and a repository gate script. Documentation records the Pencil states, behavior contracts, and evidence limits.

**Tech Stack:** C, SDL2/OpenGL test harnesses, shell tests, Python gate runner, Pencil exports.

**Spec:** `docs/fluxo08/spec-ajustes-ux-paridade.md`

## Global Constraints

- Preserve `AJ_*`, `CHAVE[]`, persisted file ordering, profile scope, sync, and platform filters.
- The island base stays above the 80 px bottom safe area on 1920×1080.
- Interactive controls use at least 56 px visual height.
- Normal inspector scene transitions use 220 ms smoothstep.
- Reduced motion removes geometric travel and uses the 120 ms fade contract.
- Do not claim Pencil parity without paired 1920×1080 captures and hashes.

## Review Focus

- Long localized labels must keep focus targets visible after reflow.
- Reduced motion must keep state order while removing travel.
- Interrupting a scene change must continue from the visible pose.
- Pressing arrows must not persist a value before OK.
- Portrait and Palco layouts must respect their own safe bounds.

---

### Task 1: Document Fluxo 08 contracts

**Files:**
- Create: `docs/fluxo08/spec-ajustes-ux-paridade.md`
- Create: `docs/plans/fluxo08-ajustes-ux-paridade.md`

- [x] Record source, invariants, test matrix, and evidence limits.

### Task 2: Centralize control and motion constants

**Files:**
- Modify: `src/nv_tokens.h`
- Modify: `src/ajustes_ux_v2.inc`
- Modify: `src/ajustes_tri.inc`

**Interfaces:**
- `NV_MOTION_SETTINGS_SCENE_MS` defines the normal inspector scene duration.
- `AJ2_CONTROL_MIN_H` defines the minimum compact interactive control height.

- [ ] Add the constants without changing persisted settings.
- [ ] Use the minimum height in compact menu measurement.
- [ ] Replace the scene duration literal with the token and preserve reduced motion behavior.

### Task 3: Add a deterministic Fluxo 08 contract gate

**Files:**
- Create: `tests/fluxo08_ajustes_contract.sh`

- [ ] Assert the named constants and their exact values.
- [ ] Assert the bottom safe-area calculation and reduced-motion branch remain present.
- [ ] Exit nonzero on contract drift and print PASS/FAIL lines.

### Task 4: Run local proof

- [ ] Run `bash tests/fluxo08_ajustes_contract.sh`.
- [ ] Run the existing Ajustes catalog, navigation, interaction, dependency, scope, sync, profile, and review tests.
- [ ] Run `python3 tools/run-gates.py --repo . --layer portable --strict-hex`.
- [ ] Record failures as regressions or environment blockers.

### Task 5: Prepare PR evidence

- [ ] Compare current branch against `origin/integracao/2.1`.
- [ ] Record the test commands and outputs in the PR body.
- [ ] Include the explicit pending TV/Pencil captures and avoid declaring visual parity without them.
- [ ] Commit the implementation and documentation, push the branch, and open the PR if GitHub credentials and remote access are available.
