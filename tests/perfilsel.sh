#!/bin/bash
export TMPDIR="${TMPDIR:-/tmp}"
TMPDIR="${TMPDIR%/}"
# Regra da tela de escolha de perfil. NAO precisa de rede nem de SDL: o teste
# alimenta perfis.c com as respostas que o servidor manda, transcritas do
# contrato (PLANO-CONTA-SYNC, secao 1.5).
#
# Duas ETAPAS em dois processos: "o segundo arranque" e um estado que so o
# disco atravessa, e fabrica-lo dentro do primeiro processo provaria outra
# coisa.
#
#   bash tests/perfilsel.sh              regra (entra na suite)
#   bash tests/perfilsel.sh --capturas       variante A (216x324)
#   bash tests/perfilsel.sh --capturas-b     variante B (240x360)
#   bash tests/perfilsel.sh --capturas-compacto  fallback de pressão 20+18
set -eu
cd "$(dirname "$0")/.."

# AS CAPTURAS SAO OUTRO TESTE, e nao entram na suite: precisam de janela GL e de
# olho humano para julgar. Mesma regra de tests/episodios_shot.sh.
if [ "${1:-}" = --capturas ] || [ "${1:-}" = --capturas-b ] ||
   [ "${1:-}" = --capturas-compacto ]; then
  variante=${NUVIO_PERFILSEL_VARIANTE:-A}
  efeitos=${NUVIO_PERFILSEL_EFEITOS:-normal}
  [ "${1:-}" = --capturas-b ] && variante=B
  [ "${1:-}" = --capturas-compacto ] && efeitos=compacto
  fontes=()
  for f in src/*.c src/dts/*.c; do [ "$f" != src/main.c ] && fontes+=("$f"); done
  cc "${fontes[@]}" tests/perfilsel_visual.c -DNV_PERFILSEL_TEST -DNV_TOUCH_UI -DAJUSTES_TESTE -Isrc -o "${NUVIO_PERFILSEL_BIN:-${TMPDIR:-/tmp}/nuvio-perfilsel-shot}" \
    -O1 -g -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 \
    -L/opt/homebrew/lib -lSDL2 -lSDL2_image -lSDL2_ttf -lz -framework OpenGL \
    -Wno-deprecated-declarations -Wno-macro-redefined
  D=$(mktemp -d); trap 'rm -rf "$D"' EXIT
  # NUVIO_DADOS, e NAO uma variavel inventada: e a unica que dados_iniciar()
  # respeita. O argumento de dados_iniciar e a pasta de ARTE, ultimo candidato
  # da fila — passar a pasta temporaria por ali nao desvia nada, e a escrita
  # cai em ~/.nuvio, os dados REAIS de quem roda o teste. Aconteceu.
  NUVIO_DADOS="$D" NUVIO_TESTE_DIR="$D" \
    NUVIO_PERFILSEL_VARIANTE="$variante" NUVIO_PERFILSEL_EFEITOS="$efeitos" \
    "${NUVIO_PERFILSEL_BIN:-${TMPDIR:-/tmp}/nuvio-perfilsel-shot}"
  exit 0
fi
flags=()
if [ "${SANITIZE:-0}" = 1 ]; then flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer); fi
# So perfis.c, js.c, jsw.c e a maquina de estado de ilhaacao.c: a regra nao
# abre janela, textura ou rede, e linkar o app inteiro tornaria o teste frágil.
cc ${flags[@]+"${flags[@]}"} src/perfis.c src/admin.c src/js.c src/jsw.c src/ilhaacao.c tests/perfilsel.c \
  -Isrc -o ${TMPDIR:-/tmp}/nuvio-perfilsel-tests -O1 -g \
  -Wall -Wno-deprecated-declarations -Wno-macro-redefined

DIR=$(mktemp -d); trap 'rm -rf "$DIR"' EXIT
NUVIO_TESTE_DIR="$DIR" ${TMPDIR:-/tmp}/nuvio-perfilsel-tests
NUVIO_TESTE_DIR="$DIR" ${TMPDIR:-/tmp}/nuvio-perfilsel-tests dois
python3 - <<'PY'
from pathlib import Path
src = Path('src/perfilsel.c').read_text()
arranque = src.index('int arranquePronto = arranqueAutomatico && perfis_arranque_automatico_pronto();')
ramo_p8 = src.index('if (p8Ativo) {', arranque)
assert arranque < ramo_p8
cond_arranque = src[arranque:ramo_p8]
assert 'perfis_arranque_automatico_manter();' in cond_arranque
pos = src.index('if (!perfisedit_aberto() && estadoSync() == SYNC_PRONTO', ramo_p8)
cond = src[pos:src.index('concluido = 1;', pos)]
assert 'perfis_sem_escolha' in cond
ed = Path('src/perfisedit.c').read_text()
novo = ed.index('if (!remover && alvo < 0)')
atribuicao = ed.index('t->lista[slot].indice = pexNovoIndice;', novo)
assert ed.index('avatar_store_apagar_perfil(pexNovoIndice)', novo) < atribuicao
app = Path('src/app.c').read_text()
troca = app[app.index('if (menu_pediu_trocar()'):]
troca = troca[:troca.index('return;', troca.index('perfilsel_iniciar();'))]
assert 'perfilsel_iniciar();' in troca and 'perfilsel_iniciar_arranque' not in troca
# Arranque, perfis descobertos pela rede e volta do filme da 2.1. Quem acabou
# de entrar na conta volta do filme pelo seletor comum.
assert app.count('perfilsel_iniciar_arranque()') == 3
filme = app[app.index('if (estreia21_filme_fim()'):][:260]
assert 'if (loginNovo) perfilsel_iniciar();' in filme and 'else perfilsel_iniciar_arranque();' in filme
print('perfilsel arranque automatico: condicao ligada')
PY
echo "perfilsel: tudo ok"
