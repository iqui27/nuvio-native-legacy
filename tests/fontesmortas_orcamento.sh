#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
dir=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-orcamento.XXXXXX")
trap 'rm -rf "$dir"' EXIT
# Executa o bloco de consumo de app_atualizar sem inicializar todas as telas.
python3 - "$dir/consumir-fonte.h" <<'PY'
from pathlib import Path
import sys
app = Path('src/app.c').read_text()
inicio = app.index('  validarEntregaVOD();', app.index('void app_atualizar(float dt, Uint32 agora)'))
fim = app.index('\n  // Fonte de canal que nao abre', inicio)
busca = app.index('  if (aguardandoFonte == 1 && !guiaTorrentRepetir', app.index('void app_atualizar(float dt, Uint32 agora)'))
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
cc "${flags[@]}" -DFONTESMORTAS_ORCAMENTO \
  -Dfa_concluir=teste_fa_concluir -Dfa_player_falhou_foi=teste_fa_player_falhou_foi \
  -Dstream_falha_verificar=teste_stream_falha_verificar \
  -c tests/fontesmortas.c -o "$dir/streams.o"
cc "${flags[@]}" tests/fontesmortas_orcamento.c src/fonteauto.c "$dir/streams.o" src/fontesmortas.c src/fonteantecipa.c \
  src/perfis.c src/fontefalha.c src/fontefiltro.c src/fontenota.c src/linguas.c src/naovideo.c \
  src/farolconserto.c src/farolanel.c src/faroltexto.c src/inicio.c src/fontesonda.c "${linker[@]}" -o "$dir/teste"
"$dir/teste"
"$dir/teste" sucesso
"$dir/teste" equivalente
"$dir/teste" inferior
"$dir/teste" substituida
"$dir/teste" normal
for prazo in curto normal; do
  "$dir/teste" "$prazo-resposta"
  "$dir/teste" "$prazo-entrega"
  "$dir/teste" "$prazo-marco"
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
