#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
dir=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-orcamento.XXXXXX")
trap 'rm -rf "$dir"' EXIT
# Executa o bloco de consumo de app_atualizar sem inicializar todas as telas.
python3 - "$dir/consumir-fonte.h" "${1:-}" <<'PY'
from pathlib import Path
import sys
app = Path('src/app.c').read_text()
inicio = app.index('  validarEntregaVOD();', app.index('void app_atualizar(float dt, Uint32 agora)'))
if sys.argv[2] == '--troca-app':
    # Falhar se a ordem dos passos isolados no teste sair de sincronia com a UI.
    pos = app.index('void app_atualizar(')
    for passo in ('observarOrigemCurta();', 'processarFonteJob();', 'validarEntregaVOD();'):
        pos = app.index(passo, pos, inicio + 40)
fim = app.index('\n  // Fonte de canal que nao abre', inicio)
busca = app.index('  FonteFalhaSessao *previaFonte = NULL;', app.index('void app_atualizar(float dt, Uint32 agora)'))
Path(sys.argv[1]).write_text('static void consumirFonte(void) {\n' + app[inicio:fim] +
                             '\n}\nstatic void processarBusca(void) {\n' + app[busca:inicio] + '\n}\n')
PY
flags=(-std=gnu11 -O1 -g -DNV_PERFIL_SESSAO_FORTE -Isrc -I"$dir" -pthread
       -Wall -Wextra -Wno-deprecated-declarations -ffunction-sections -fdata-sections)
if [ "$(uname -s)" = Darwin ]; then
  flags+=(-I/opt/homebrew/include -I/opt/homebrew/include/SDL2)
  linker=(-Wl,-dead_strip)
else
  flags+=(-DNV_LINUX_DESKTOP)
  linker=(-Wl,--gc-sections -lm)
  if pkg-config --exists sdl2; then
    read -r -a sdk <<< "$(pkg-config --cflags sdl2)"
    flags+=("${sdk[@]}")
  fi
fi
if [ -n "${CFLAGS:-}" ]; then read -r -a extra <<< "$CFLAGS"; flags+=("${extra[@]}"); fi
if [ "${SANITIZE:-0}" = 1 ]; then
  flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer -fno-sanitize-recover=undefined)
fi
if [ "${1:-}" = --troca-app ]; then
  # A matriz precisa da fila e de ambas as políticas de seleção reais.
  flags+=(-DTROCA_FONTE_APP)
  cc "${flags[@]}" -DFONTESMORTAS_ORCAMENTO \
    -Dfa_concluir=teste_fa_concluir -Dfa_player_falhou_foi=teste_fa_player_falhou_foi \
    -c tests/fontesmortas.c -o "$dir/streams.o"
  cc "${flags[@]}" tests/troca_fonte_app.c "$dir/streams.o" src/fontesmortas.c src/fonteantecipa.c \
    src/fontefalha.c src/fontefiltro.c src/fontenota.c src/linguas.c src/naovideo.c src/aquecer.c \
    src/farolconserto.c src/farolanel.c src/faroltexto.c src/fonteauto.c src/inicio.c \
    src/fontesonda.c src/memlog.c src/stream_parse.c src/dobra.c src/cachemarca.c src/js.c src/perfis.c \
    "${linker[@]}" -o "$dir/teste"
  for rota in vod addons; do
    for caso in esgotada imagem resposta confirmacao cancelar segunda falha hls_valida hls_imagem corte_auto corte_manual corte_voltar; do
      "$dir/teste" "$rota" "$caso"
    done
  done
  "$dir/teste" vod corte_guardada
  for caso in corte_parcial_fim corte_parcial_mesmo corte_parcial_cache corte_parcial_primeira corte_parcial_cota; do "$dir/teste" vod "$caso"; done
  exit 0
fi
cc "${flags[@]}" -DFONTESMORTAS_ORCAMENTO \
  -Dfa_concluir=teste_fa_concluir -Dfa_player_falhou_foi=teste_fa_player_falhou_foi \
  -Dstream_falha_verificar=teste_stream_falha_verificar \
  -Dstream_falha_verificar_pedido=teste_stream_falha_verificar_pedido \
  -c tests/fontesmortas.c -o "$dir/streams.o"
cc "${flags[@]}" tests/fontesmortas_orcamento.c src/fonteauto.c "$dir/streams.o" src/fontesmortas.c src/fonteantecipa.c \
  src/perfis.c src/fontefalha.c src/fontefiltro.c src/fontenota.c src/linguas.c src/naovideo.c src/aquecer.c \
  src/farolconserto.c src/farolanel.c src/faroltexto.c src/inicio.c src/fontesonda.c "${linker[@]}" -o "$dir/teste"
"$dir/teste"
"$dir/teste" sucesso
"$dir/teste" qualidade
"$dir/teste" equivalente
"$dir/teste" inferior
"$dir/teste" substituida
"$dir/teste" normal
for prazo in curto normal; do
  "$dir/teste" "$prazo-resposta"
  "$dir/teste" "$prazo-entrega"
  "$dir/teste" "$prazo-marco"
  for quando in resposta entrega marco; do "$dir/teste" "$prazo-$quando-token"; done
done
for motivo in token perfil abrindo; do
  "$dir/teste" "antecipada-$motivo"
done
for motivo in mesma perfil marco; do
  "$dir/teste" "next-lista-$motivo"
done
for motivo in valida primeira republicada fim politica novo-pedido token perfil voltar marco; do
  NUVIO_DADOS="$dir" "$dir/teste" "parcial-$motivo"
done
