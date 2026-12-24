#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
fail=0
pass() { printf 'PASS: %s\n' "$1"; }
fail() { printf 'FAIL: %s\n' "$1"; exit 1; }

grep -Eq '^#define F05_DUR_VEU_MS[[:space:]]+160\.0' src/f05_mov.h \
  && pass 'normal hero fade is 160 ms' || fail 'normal hero fade token drifted'
grep -Eq '^#define F05_DUR_REDUZIDO_MS[[:space:]]+120\.0' src/f05_mov.h \
  && pass 'reduced motion fade is 120 ms' || fail 'reduced motion fade token drifted'
grep -Eq 'F05_DUR_REDUZIDO_MS / 1000\.0f' src/guiav5_esportes_hub.inc \
  && pass 'Hub uses the reduced motion fade token' || fail 'Hub reduced motion fade missing'
grep -Eq 'ms / \(float\)F05_DUR_VEU_MS' src/guiav5_esportes_hub.inc \
  && pass 'Hub uses the normal fade token' || fail 'Hub normal fade missing'
grep -Eq 'gs_hero_prev = gs_hero_idx;' src/guiav5_esportes_hub.inc \
  && pass 'hero keeps the displayed card as transition origin' || fail 'hero transition origin is discarded'
grep -Eq 'gv_reduzir_movimento\(\)[[:space:]]*\?' src/guiav5_esportes_hub.inc \
  && pass 'reduced motion removes the agenda spring' || fail 'reduced motion spring branch missing'
grep -Eq 'gs_mc_fase == GS_MC_T0B_R' src/guiav5_evento.inc \
  && pass 'Match Center keeps the reversal phase' || fail 'Match Center reversal phase missing'
