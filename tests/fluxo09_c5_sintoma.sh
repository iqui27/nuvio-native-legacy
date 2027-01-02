#!/usr/bin/env bash
# Uso: tests/fluxo09_c5_sintoma.sh [antes|sn01|diagnostico|r2|auto] [pasta privada] [nome do checkpoint]
set -euo pipefail
umask 077
repo=$(cd -- "$(dirname -- "$0")/.." && pwd)
base=cb5a6136
modo=${1:-auto}
raiz=${2:-/home/ubuntu/nuvio-capturas-privado/f09-lote-c5}
raiz=$(realpath -- "$raiz")
script=tests/fluxo09_c5_sintoma

case "$modo" in antes|sn01|diagnostico|r2|auto) ;; *) echo "Modo inválido: $modo" >&2; exit 2;; esac

tem_hook() {
  rg -q "^[[:space:]]*void[[:space:]]+$1[[:space:]]*\\(" "$repo/src/resolver.c"
}

executar() (
  local alvo=$1 nome=${2:-$1} temporario='' preparo=''
  [[ $nome =~ ^[[:alnum:]][[:alnum:]._-]*$ ]] || { echo "Nome de checkpoint inválido: $nome" >&2; exit 2; }
  local destino="$raiz/$nome"
  trap '[[ -z $temporario ]] || rm -rf -- "$temporario"' EXIT
  if [[ -e $destino || -L $destino ]]; then
    echo "Já existe: $destino" >&2
    exit 3
  fi
  temporario=$(mktemp -d /tmp/nuvio-f09-c5-sintoma.XXXXXXXX)
  preparo="$temporario/saida"
  local arvore="$temporario/arvore" insumos="$temporario/insumos" apos_sn01=
  local defs='' fundo='' md5=''
  local cflags='-O0 -g0 -w'
  mkdir -p -- "$arvore/tests" "$insumos" "$preparo"
  local arte="$raiz/refs/assets/BPG9N-limpo.png"
  if [[ -s $arte ]]; then
    cp -- "$arte" "$insumos/BPG9N-limpo.png"
    fundo=/inputs/BPG9N-limpo.png
  fi
  if [[ $alvo == antes ]]; then
    git -C "$repo" archive "$base" src deploy/app tests/{farol_shot.sh,fluxo00_shot_common.h} | tar -x -C "$arvore"
    git -C "$repo" rev-parse "$base" > "$preparo/revisao.txt"
  else
    tem_hook resolver_shot_contexto || { echo 'resolver_shot_contexto ainda ausente em src/resolver.c' >&2; exit 4; }
    [[ -n $fundo ]] || { echo "Fundo limpo pendente: $arte" >&2; exit 4; }
    local refs="$raiz/refs/sense-r2" movimento="$raiz/refs/movimento-e4-lote2"
    if [[ $alvo == checkpoint-sn02-04-t6 || $alvo == r2 ]]; then
      for hook in resolver_shot_rede resolver_shot_fonte; do
        tem_hook "$hook" || { echo "$hook ainda ausente em src/resolver.c" >&2; exit 4; }
      done
      defs='-DNV_SHOT_HOOKS -DF09_C5_DIAGNOSTICO'
      cflags+=' -Wl,--wrap=farolsonda_iniciar -Wl,--wrap=farolsonda_estado -Wl,--wrap=player_aberto'
      cp -- "$raiz/refs/assets/dune-part-two-hero.jpg" "$insumos/"
      cp -- "$refs"/{HtxQP,W1ovH5,ym76c,cHmvu,pKHob,VaSjt}.png "$insumos/"
      cp -- "$movimento"/{t23Eo,IAmaK,u9Vdac,LXy8c,ofKhg,hWwyK,nmxqL,bHDLs}.png "$insumos/"
      [[ -s $raiz/refs/md5.txt ]] || { echo "Manifesto MD5 oficial pendente em $raiz/refs/md5.txt" >&2; exit 4; }
      md5=$raiz/refs/md5.txt
      if [[ $alvo == r2 ]]; then
        apos_sn01=1
        cp -- "$refs/gwWWR.png" "$refs/ukgsK.png" "$insumos/"
      fi
    else
      defs=-DNV_SHOT_HOOKS
      cp -- "$refs/gwWWR.png" "$refs/ukgsK.png" "$insumos/"
      for candidato in "${F09_C5_MD5:-$refs/md5.txt}" "$refs/_md5.txt" "$raiz/refs/md5.txt"; do
        if [[ -s $candidato ]]; then md5=$candidato; break; fi
      done
    fi
    [[ -n $md5 ]] || { echo "Manifesto MD5 oficial pendente em $refs/md5.txt" >&2; exit 4; }
    cp -- "$md5" "$insumos/md5.txt"
    cp -a -- "$repo/src" "$arvore/"
    mkdir -- "$arvore/deploy"
    cp -a -- "$repo/deploy/app" "$arvore/deploy/"
    cp -- "$repo"/tests/{farol_shot.sh,fluxo00_shot_common.h} "$arvore/tests/"
    git -C "$repo" rev-parse HEAD > "$preparo/revisao.txt"
    (cd "$arvore" && sha256sum src/resolver.c src/sensepalco.h src/app.c) >> "$preparo/revisao.txt"
  fi
  cp -- "$repo/$script.c" "$repo/$script.py" "$arvore/tests/"
  (cd "$arvore" && sha256sum "$script.c" "$script.py") >> "$preparo/revisao.txt"
  if [[ -n $fundo ]]; then
    (cd "$insumos" && sha256sum BPG9N-limpo.png) >> "$preparo/revisao.txt"
  else
    echo 'fundo=fixture geométrica do Farol' >> "$preparo/revisao.txt"
  fi

  local log="$temporario/build.log"
  if ! docker run --rm --network none --user "$(id -u):$(id -g)" \
      --tmpfs /tmp:rw,exec,mode=1777 \
      -e CCACHE_DISABLE=1 -e LIBGL_ALWAYS_SOFTWARE=1 -e SDL_VIDEODRIVER=x11 \
      -e SDL_AUDIODRIVER=dummy -e LC_ALL=C.UTF-8 -e TMPDIR=/tmp \
      -e FAROL_SHOT_FONTE="$script.c" -e FAROL_SHOT_DEFS="$defs" -e F09_C5_COM_SN01="$apos_sn01" \
      -e FAROL_SHOT_JOBS="${FAROL_SHOT_JOBS:-8}" -e FAROL_SHOT_CFLAGS="$cflags" -e F09_C5_FUNDO="$fundo" \
      -v "$arvore:/work:ro" -v "$insumos:/inputs:ro" -v "$preparo:/out" -w /work \
      nuvio-build:2.1 bash -ec '
        mkdir /tmp/clang-shim
        ln -s /usr/bin/clang /tmp/clang-shim/cc
        export PATH="/tmp/clang-shim:/usr/bin:/bin" CC=cc
        export HOME=/tmp XDG_CACHE_HOME=/tmp/mesa-cache
        compilador=$(cc --version)
        printf "%s\n" "$compilador"
        [[ $compilador == *"clang version 18.1.3"* ]]
        [[ $(readlink "$(command -v cc)") == /usr/bin/clang && $(stat -fc %T /tmp) == tmpfs ]]
        bash tests/farol_shot.sh /out
      ' > "$log" 2>&1; then
    tail -100 "$log" >&2
    exit 1
  fi
  head -4 "$log" >> "$preparo/revisao.txt"
  python3 "$arvore/$script.py" "$alvo" "$insumos" "$preparo" "$destino"
)

if [[ $modo == antes || ($modo == auto && ! -e $raiz/antes) ]]; then
  executar antes
fi
if [[ $modo == r2 ]]; then
  executar r2 "${3:-checkpoint-sn01-04-t6-r2}"
elif [[ $modo == diagnostico ]]; then
  executar checkpoint-sn02-04-t6 "${3:-}"
elif [[ $modo == sn01 ]]; then
  executar checkpoint-sn01 "${3:-}"
elif [[ $modo == auto && ! -e $raiz/checkpoint-sn01 ]]; then
  if tem_hook resolver_shot_contexto; then
    executar checkpoint-sn01
  else
    echo 'Baseline pronto. O hook resolver_shot_contexto ainda está pendente.'
  fi
fi
