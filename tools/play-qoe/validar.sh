#!/usr/bin/env bash
# Roda a mesma seleção em macOS e Linux, inclusive sem .git ou credenciais.
set -euo pipefail
cd "$(dirname "$0")/../.."
integracao=0
android=0
quadro=()
while [ "$#" -gt 0 ]; do
  case "$1" in
    --android) android=1 ;;
    --integracao) integracao=1 ;;
    --quadro) integracao=1; quadro=(--quadro) ;;
    *) echo "Uso: $0 [--android] [--integracao | --quadro]" >&2; exit 2 ;;
  esac
  shift
done
umask 077
pasta=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-play-validar.XXXXXX")
trap 'rm -rf "$pasta"' EXIT
pasta=$(cd "$pasta" && pwd)
export NJOBS="${NJOBS:-2}" PYTHONDONTWRITEBYTECODE=1
export NO_PROXY=127.0.0.1 no_proxy=127.0.0.1
if [[ $(uname -s) = Darwin ]]; then
  export CPATH="/opt/homebrew/include:/opt/homebrew/include/SDL2${CPATH:+:$CPATH}"
elif command -v pkg-config >/dev/null && pkg-config --exists sdl2; then
  export CPATH="$(pkg-config --variable=includedir sdl2)/SDL2${CPATH:+:$CPATH}"
fi
ok=0
falhas=0
rodar() {
  local nome="$1"
  shift
  local base="$pasta/$nome"
  mkdir -p "$base/home" "$base/dados" "$base/tmp"
  printf '%-28s ' "$nome"
  if HOME="$base/home" NUVIO_DADOS="$base/dados" TMPDIR="$base/tmp" "$@" >"$base/saida" 2>&1; then
    echo OK
    ok=$((ok+1))
    if [[ "$nome" = amostra_pareada ]]; then
      cat "$base/saida"
    elif [[ "$nome" = fontes_parcial ]]; then
      grep -E 'decisao_ms=|quadro_ms=|quadro_.*ms=|decodificado' "$base/saida" || true
    fi
  else
    echo FALHA
    grep -Ei 'error:|assertion|undefined reference|undefined symbols' "$base/saida" | head -6 || true
    tail -12 "$base/saida"
    falhas=$((falhas+1))
  fi
}
rodar relatorio python3 -B tools/play-qoe/test_qoe.py
rodar medicao_android_tv python3 -B tools/play-qoe/test_android_tv.py
rodar relogio_visual python3 -B tools/play-qoe/test_winscope.py
rodar roteiro_android_tv sh -n tools/play-qoe/medir-android-tv.sh
rodar gravacao_android_tv bash -n tools/play-qoe/gravar-android-tv.sh
rodar trava_playback python3 -B tests/trava_playback.py
for nome in playinicio play_pedido tpk_furo creditotoca trailer-preparo retomamorna \
            proximopreparo proxepisodioid proxprefetch preparo_rede fonteauto fonte_ordem_addon fonte_decisao_parcial \
            play_disponibilidade fontefalha fontefalha_worker fontefalha_playback \
            fontesmortas_orcamento fontevolta fontecache fontecache_vod guia_vizinhos \
            playhistorico fonteia fonteia_qualidade fonteparalela farol_acao_fonte farol_autoheal; do
  rodar "$nome" bash "tests/$nome.sh"
done
if (( android )); then
  rodar video_android_partida bash tests/video_android_partida.sh
fi
if (( integracao )); then
  for nome in rede_sonda rede_lifetime rede_parada; do
    rodar "$nome" bash "tests/$nome.sh"
  done
  rodar player_android_p8 bash tests/player_android_p8.sh
  rodar fontes_parcial bash tests/fontes_parcial.sh ${quadro[@]+"${quadro[@]}"}
fi
if (( ${#quadro[@]} )); then
  rodar analise_pares python3 -B tools/play-lab/test_pares.py
  # Não contabilizar ganho sem os dois braços, nem omitir regressões.
  rodar amostra_pareada python3 -B tools/play-lab/pares.py "$pasta/fontes_parcial/saida"
fi
printf 'Play    %d passaram, %d falharam\n' "$ok" "$falhas"
(( ! falhas ))
