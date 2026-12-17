#!/bin/bash
# PR #1102 R2: o «Tentar novamente» da escolha de perfil, feito com o primeiro
# fio ainda no ar e a lista vazia, dispara uma unica busca nova ao fim desse fio
# (e nenhuma se os perfis ja chegaram). Roda o sync.c de verdade.
set -euo pipefail
cd "$(dirname "$0")/.."
SYNC_PRIORIDADE_CENARIOS="perfis-retry perfis-chegaram" bash tests/sync_prioridade.sh
