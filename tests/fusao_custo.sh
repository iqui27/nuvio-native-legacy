#!/bin/bash
# MacBook, na raiz: TMPDIR=/tmp bash tests/fusao_custo.sh >custo.csv 2>custo.log
# Repeticao independente: acrescente --inverter e escolha novos arquivos.
#
# A = produto, B = laboratorio. Cada processo alterna passadas separadas
# e fundidas na mesma cena. A via separada em A e B controla a variabilidade
# da bancada. Compare, POR BLOCO, a mediana das duas B com a das duas A para
# cada via, cor (muda=0/1) e desenho. Depois resuma os cinco efeitos pareados.
# Tempos em ms por quadro: envio ate o retorno da API, parede ate a conclusao
# do lote, CPU do processo. As caudas sao de envio, sem troca da janela.
# RSS amostrado = maior leitura apos lote. RSS maximo inclui todo o processo.
# Laboratorio curto. Nao mede apresentacao, memoria isolada da GPU nem
# latencia da tecla. A ficha de TV de 60 segundos por janela e outra prova.
set -euo pipefail
export TMPDIR=/tmp LC_ALL=C
cd "$(dirname "$0")/.."
inverter=0
if [[ $# -eq 1 && $1 == --inverter ]]; then
  inverter=1
elif [[ $# -ne 0 ]]; then
  echo 'Uso: bash tests/fusao_custo.sh [--inverter]' >&2
  exit 2
fi
work=$(mktemp -d "$TMPDIR/nv-fusao-custo.XXXXXX")
trap 'rm -rf "$work"' EXIT
src=()
for f in src/*.c src/dts/*.c; do
  case "$f" in src/main.c|src/gfx.c) continue;; esac
  src+=("$f")
done
flags='-O2 -Isrc -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 -Wno-deprecated-declarations -Wno-macro-redefined'
make -s -f tools/native-objects.mk -j "${JOBS:-4}" CC=cc OBJDIR="$work" \
  SOURCES="${src[*]}" NATIVE_FLAGS="$flags" >&2
objetos=("${src[@]/%.c/.o}")
for programa in A B; do
  opcao=0
  if [[ $programa == B ]]; then opcao=1; fi
  cc $flags -DNV_LAB_FUSAO_HOME="$opcao" tests/fusao_custo.c "${objetos[@]/#/$work/}" \
    -o "$work/$programa" -L/opt/homebrew/lib -lSDL2 -lSDL2_image -lSDL2_ttf -lz -framework OpenGL
done
echo "$flags A=0 B=1 NV_LAB_FUSAO_HOME inverter=$inverter" >&2
shasum -a 256 src/gfx.c tests/fusao_custo.c tests/fusao_custo.sh "$work/A" "$work/B" >&2
csv=$work/custo.csv
echo 'bloco,ordem,pos,programa,cena,via,muda,desenho,lotes,quadros_lote,telas,envio_ms,parede_ms,cpu_ms,envio_p95_ms,envio_p99_ms,lote_mediana_ms,lote_max_ms,rss_amostrado_bytes,rss_max_processo_bytes' >"$csv"
for bloco in 1 2 3 4 5; do
  ordem=ABBA
  if (( (bloco + inverter) % 2 == 0 )); then ordem=BAAB; fi
  for pos in 1 2 3 4; do
    programa=${ordem:$((pos - 1)):1}
    dados=$work/dados-$bloco-$pos
    mkdir "$dados"
    NUVIO_DADOS="$dados" NUVIO_TESTE_DIR="$dados" NUVIO_OPT_OFF="" \
      "$work/$programa" "$bloco" "$ordem" "$pos" "$csv" >&2
  done
done
# Uma coleta incompleta nao gera o CSV de sucesso.
[[ $(wc -l <"$csv") -eq 241 ]]
cat "$csv"
