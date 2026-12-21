# Fluxo 08 Ajustes Entrega Completa Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:executing-plans or superpowers:subagent-driven-development to implement this plan task-by-task.

**Goal:** Implement all 167 Fluxo 08 states from the Pencil atlas, with UX, motion, component quality, platform behavior, documentation, and auditable Pencil-to-app parity.

**Architecture:** Preserve the native Ajustes catalog and persistence model. Deliver the atlas in independently testable batches by route family, reusing shared components for islands, sheets, editors, QR flows, keyboards, Sense overlays, and motion contracts. Each batch produces code, tests, docs, captures, and a separate verdict.

**Tech Stack:** C, SDL2/OpenGL, shared native test harnesses, shell and Python gates, Pencil `.pen` exports, platform capture sessions.

**Source:** `docs/fluxo08/spec-ajustes-ux-paridade.md` and `docs/fluxo08/README.md`

## Global Constraints

- Preserve `AJ_*`, `CHAVE[]`, persisted file ordering, profile scope, sync and platform filters.
- Use the shared components and current Pencil library. Do not duplicate master components.
- Every state declares locale, material, focus, entry route and expected outcome.
- Every motion contract covers normal, reduced, interrupt and Back.
- `PARIDADE_PENCIL` and `REGRESSAO` are separate verdicts.
- No visual state is marked complete without paired evidence or an explicit blocker.

## Batches

### Batch 0 · Inventory and tokens

**States:** all 167

- [x] Export `spec-nodes.json` (capture map pending) from `l7BJA`.
- [ ] Reconcile Pencil variables with `src/nv_tokens.h`.
- [ ] Map every spec to its source files and entry route.
- [x] Add a machine-readable status ledger with `pending`, `implemented`, `captured`, `measured`, `approved`.

### Batch 1 · Root and navigation

**States:** N-01–N-24, P-01–P-03

- [ ] Implement root rail, levels, search, advanced, presets, differences and section navigation.
- [ ] Verify focus, OK-only persistence, Back and long labels.
- [ ] Capture Solid and Glass states.

### Batch 2 · Settings pages and editors

**States:** P-04–P-27

- [ ] Implement pages, file-row ordering, PIN, colors and glass, legal notice, and editor states.
- [ ] Verify modal family, 56 px actions, dependency messaging and cancellation.
- [ ] Capture all required variants.

### Batch 3 · Integrations and keyboard

**States:** I-01–I-84

- [ ] Implement add-ons, Debrid, servers, Live TV, Trakt, Simkl, QR, Companion and keyboard states.
- [ ] Verify expiration, retry, cancellation, stale async response rejection and platform-specific omissions.
- [ ] Capture all locales and platform variants.

### Batch 4 · Sense, pause, Guide and Registry

**States:** S-01–S-32

- [ ] Implement Sense setup, diagnostics, speed test, report, pause entry, Guide search and Registry.
- [ ] Integrate the r2 Sense overlay and shared component masters.
- [ ] Verify empty, loading, error, success and return states.

### Batch 5 · Motion M1–M4

**States:** cross-cutting

- [ ] Implement deterministic frame sampling.
- [ ] Verify scene changes, focus transfer, Back interruption, reduced motion and delayed textures.
- [ ] Add motion tests for each route family.
- [ ] Measure normal and reduced motion on the C9 where required.

### Batch 6 · Platform matrix and parity

- [ ] Run portable and macOS gates.
- [ ] Run captures for Tizen, webOS, Android TV, Windows Preview, macOS Preview, iOS and Android Mobile where the state applies.
- [ ] Compare Pencil × App by region with stamped manifests.
- [ ] Classify every difference as `real`, `noise`, `fixture`, `state`, `accent`, `owner` or `unclassified`.

### Batch 7 · Integration PR

- [ ] Merge batch PRs into `integracao/2.1`.
- [ ] Run whole-branch regression and parity review.
- [ ] Publish the final state ledger, evidence index, motion report and platform matrix.
- [ ] Open the final integration PR with explicit verdicts and remaining TV proof.
