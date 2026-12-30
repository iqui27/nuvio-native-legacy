#!/bin/bash
export TMPDIR="${TMPDIR:-/tmp}"
TMPDIR="${TMPDIR%/}"
# Binge group na abertura MANUAL de outro episodio (issue #310). Dois niveis:
#   1. contrato de app.c: os tres caminhos manuais terminam em
#      `aguardandoFonte = 1`, e o bloco unico que nasce dai chama
#      fontepref_escolher + stream_preferir;
#   2. comportamento: tests/fontepref_manual.c (fontepref_escolher por id manual).
#
#   bash tests/fontepref_manual.sh
set -euo pipefail
cd "$(dirname "$0")/.."

falha=0
confere() { if [ "$1" -ge "$2" ]; then echo "ok    $3"; else echo "FALHA $3"; falha=1; fi; }

# Regra antiga por bloco manual: a janela de 6 linhas depois do gatilho tinha de armar a espera.
# A janela fixa ficou obsoleta quando Próximo passou a delegar a abertura e
# a ficha ganhou etapas intermediárias. Exigir o início e o fim do próprio ramo.
confere_caminho() {
  local ok
  ok=$(awk -v inicio="$1" -v fim="$2" -v alvo="$3" '
    /^[[:space:]]*\/\// { next }
    index($0, inicio) { ativo = 1 }
    ativo && index($0, fim) { completo = 1; exit }
    ativo && $0 ~ alvo { achou = 1 }
    END { print (completo && achou) ? 1 : 0 }
  ' src/app.c)
  confere "$ok" 1 "$4"
}
espera='aguardandoFonte[[:space:]]*=[[:space:]]*1[[:space:]]*;'
confere_caminho 'episodios_escolheu(&t,&e)' 'semEscolhaEpisodio:;' "$espera" "lista de episodios arma a espera"
confere_caminho 'player_pediu_proximo(&t,&e)' 'episodios_atualizar(dt)' \
  'abrirProximoEpisodio[(]t,[[:space:]]*e,[[:space:]]*0[)]' "Proximo chama a abertura de episodio"
confere_caminho 'static void abrirProximoEpisodio(' 'static void proximoPreparoPasso(' "$espera" \
  "abertura de Proximo arma a espera"
confere_caminho 'detail_pediu_reproduzir() || doInicio' '} else if (farolPendExec && !doInicio' "$espera" \
  "Play da ficha arma a espera"
# O bloco central aplica a lembrada (binge incluso) ANTES de pedir a fonte.
n=$(grep -n 'lembrada = base\[0\] ? (ajustes_fonte_manual() ? fontepref_escolher_manual(base)' src/app.c | head -1 | cut -d: -f1)
confere "$(sed -n "${n},$((n + 3))p" src/app.c | grep -c 'fontepref_escolher(base)) : -1')" 1 "bloco central usa fontepref_escolher (com a automatica) fora do modo manual"
confere "$(sed -n "${n},$((n + 3))p" src/app.c | grep -c 'stream_preferir(lembrada)')" 1 "bloco central: fontepref_escolher -> stream_preferir"
# A lembrada so e gravada na escolha MANUAL da folha (decisao documentada).
confere "$(grep -c 'fontepref_guardar(base, s)' src/app.c)" 1 "fontepref_guardar so no escolheu da folha"
[ "$falha" = 0 ] || exit 1

NUVIO_DADOS=$(mktemp -d ${TMPDIR:-/tmp}/nuvio-fontepref-manual.XXXXXX)
export NUVIO_DADOS
trap 'rm -rf "$NUVIO_DADOS"' EXIT

sources=()
for source in src/*.c src/dts/*.c; do
  case "$source" in src/main.c|src/fontepref.c) continue;; esac
  sources+=("$source")
done

cc "${sources[@]}" tests/fontepref_manual.c -Isrc -o ${TMPDIR:-/tmp}/nuvio-fontepref-manual \
  -O1 -g -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 \
  -L/opt/homebrew/lib -lSDL2 -lSDL2_image -lSDL2_ttf -lz -framework OpenGL \
  -Wall -Wextra -Wno-deprecated-declarations -Wno-macro-redefined
${TMPDIR:-/tmp}/nuvio-fontepref-manual "$@"
