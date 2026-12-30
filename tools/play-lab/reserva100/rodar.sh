#!/usr/bin/env bash
# A partir da raiz da cópia Linux de teste K, com os fontes e os testes já revistos.
set -euo pipefail
umask 077
ulimit -c 0
if [[ ${1:-} != --isolado ]]; then
  [[ ${LAB_RESERVA:-} == 1 && -d src && -e tests/play_volta_qualidade.c ]]
  own=$(cd "$(dirname "$0")" && pwd)
  ref=tools/play-lab/retomada-qualidade
  dest=$(mktemp -d "${TMPDIR:-/tmp}/reserva-resultado.XXXXXXXX")
  printf 'Saída da bancada em %s\n' "$dest" >&2
  bind=()
  [[ -z $(find src ! -type d \( ! -type f -o ! \( -name '*.h' -o -name '*.c' -o -name '*.inc' \) \) -print -quit) ]]
  for f in rodar.sh gerar.py janela.inc medir.c comparar.py verificar.py \
           gerar404.py janela404.inc medir404.c comparar404.py verificar404.py \
           conflitos404.c conflitos404.py refinar404.py auditar.py;do
    bind+=(--ro-bind "$own/$f" "/entrada/tools/play-lab/reserva100/$f")
  done
  for f in simular.py temporaria/procedencia.patch temporaria/roteador.c \
           temporaria/espera150/{espera.inc,espera.patch,reserva.c,reserva.py,comparar.py};do
    bind+=(--ro-bind "$PWD/$ref/$f" "/entrada/$ref/$f")
  done
  for f in ajustes_celular_falso.inc ajustes_lugares_falso.inc fontepref_auto.c \
           play_volta_qualidade.c tecladocel_falso.inc;do
    bind+=(--ro-bind "$PWD/tests/$f" "/entrada/tests/$f")
  done
  exec nice -n 19 taskset -c "${CPU:-0}" timeout --kill-after=20 1700 \
    bwrap --die-with-parent --unshare-net --unshare-pid --unshare-ipc \
      --ro-bind /usr /usr --ro-bind /lib /lib --ro-bind /bin /bin \
      --ro-bind-try /lib64 /lib64 --ro-bind-try /etc/alternatives /etc/alternatives \
      --ro-bind-try /etc/ld.so.cache /etc/ld.so.cache --ro-bind-try /etc/fonts /etc/fonts \
      --ro-bind-try /etc/ssl/openssl.cnf /etc/ssl/openssl.cnf \
      --dev /dev --proc /proc --tmpfs /tmp --tmpfs /lab \
      --ro-bind "$PWD/src" /entrada/src \
      "${bind[@]}" --bind "$dest" /saida --chdir /lab --clearenv \
      --setenv PATH /usr/local/bin:/usr/bin:/usr/sbin:/bin --setenv LANG C.UTF-8 \
      -- /bin/bash /entrada/tools/play-lab/reserva100/rodar.sh --isolado
fi
[[ $PWD == /lab && ! -e /lab/kbase && -f /entrada/src/app.c && -d /saida ]]
python3 -B -c 'import socket;assert {nome for _,nome in socket.if_nameindex()} == {"lo"}'
export HOME=/tmp/home TMPDIR=/tmp NUVIO_DADOS=/tmp/nuvio-data XDG_RUNTIME_DIR=/tmp/runtime PYTHONDONTWRITEBYTECODE=1
mkdir -m700 "$HOME" "$NUVIO_DADOS" "$XDG_RUNTIME_DIR"
cp -R /entrada /lab/kbase
cd /lab/kbase
v=tools/play-lab/retomada-qualidade/temporaria
p=$v/espera150
deps=(sdl2 SDL2_image SDL2_ttf glesv2 egl zlib)
pkg-config --print-errors --exists "${deps[@]}"
read -r -a sdk <<< "$(pkg-config --cflags "${deps[@]}")"
read -r -a libs <<< "$(pkg-config --libs "${deps[@]}")"
libs+=(-ldl -pthread -lm -Wl,--gc-sections)
flags=(-std=gnu11 -O0 -g0 -Isrc -ffunction-sections -fdata-sections -DNV_LINUX_DESKTOP -DNV_LAB_VOLTA -Wno-deprecated-declarations "${sdk[@]}")
sumario(){ grep -Ea ':[0-9]+:[0-9]+: (fatal )?error:|undefined reference|Assertion |^TRACE |^ERROR |^LAB |^Falha |^RESULTADO |^SMOKE |^CONTROLE |^RESERVA |^metrica,|^prioridade,|^(maxima|equilibrio),' "$1"|grep -Eiv 'https?://|token|auth|secret|key|password|cookie|[[:xdigit:]]{24}' |cut -c1-240 |head -2200 || true; }
compilar(){ local b=$1;shift; if ! cc "${flags[@]}" "$@" >"$b.log" 2>&1;then sumario "$b.log";echo "erro de compilacao $b";exit 7;fi; }
mkdir -m700 obj
patch --batch --fuzz=0 -p1 < "$v/procedencia.patch"
patch --batch --dry-run --fuzz=0 -p1 < "$p/espera.patch"
for f in src/*.c src/dts/*.c;do
  case "$f" in src/app.c|src/player.c|src/main.c)continue;;esac
  of="obj/${f//\//_}.o"
  compilar atual -c "$f" -o "$of"
done
printf 'Objetos %d\n' "$(find obj -name '*.o'|wc -l)"
du -sm .
compilar player -DVOLTA_PLAYER -c tests/play_volta_qualidade.c -o player.o
compilar filme "$v/roteador.c" player.o obj/*.o -o filme "${libs[@]}"
patch --batch --fuzz=0 -p1 < "$p/espera.patch"
compilar reserva -I"$p" -I"$v" -DNV_LAB_150 "$p/reserva.c" player.o obj/*.o -o reserva "${libs[@]}"
codigo=0;python3 -B "$p/reserva.py" ./filme ./reserva >reserva-150.log 2>&1 || codigo=$?
sumario reserva-150.log
printf 'Encerrado %s\n' "$codigo"
du -sm .
[[ $codigo == 0 ]]
cp reserva-150.log /saida/antiga.csv
rm -- ./filme ./reserva
x=tools/play-lab/reserva100
python3 -B "$x/gerar.py"
compilar semente -DNV_LAB_100 -I"$x" "$x/roteador.c" player.o obj/*.o -o semente "${libs[@]}"
compilar medir -DNV_LAB_100 -I"$x" "$x/medir.c" player.o obj/*.o -o medir "${libs[@]}"
du -sm .
for serie in controles:1 pares:6 sensivel:3;do
  python3 -B "$x/comparar.py" "${serie%:*}" "${serie#*:}" >"/saida/${serie%:*}.csv"
done
python3 -B "$x/verificar.py" /saida/{controles,pares,sensivel}.csv
cp -- resumo.csv amostras.csv /saida/
rm -- ./medir
x=tools/play-lab/reserva100
bash -n "$x/rodar.sh"
python3 -B "$x/gerar404.py"
compilar medir404 -DNV_LAB_404 -I"$x" "$x/medir404.c" player.o obj/*.o -Wl,--wrap=rede_url_final_tipo -o medir404 "${libs[@]}"
du -sm .
for serie in controles:1 pares:4;do
  python3 -B "$x/comparar404.py" "${serie%:*}" "${serie#*:}" >"/saida/${serie%:*}404.csv"
done
python3 -B "$x/verificar404.py" /saida/{controles,pares}404.csv
cp -- resumo404.csv amostras404.csv /saida/
rm -- ./medir404
x=tools/play-lab/reserva100
compilar conflitos404 -DNV_LAB_404 -I"$x" "$x/conflitos404.c" player.o obj/*.o -Wl,--wrap=rede_url_final_tipo -o conflitos404 "${libs[@]}"
du -sm .
python3 -B "$x/conflitos404.py" >/saida/conflitos404.csv
rm -- ./conflitos404
x=tools/play-lab/reserva100
python3 -B "$x/refinar404.py"
compilar conflitos404rev -DNV_LAB_404 -I"$x" "$x/conflitos404rev.c" player.o obj/*.o -Wl,--wrap=rede_url_final_tipo -o conflitos404rev "${libs[@]}"
du -sm .
python3 -B "$x/conflitos404rev.py" >/saida/conflitos404rev.csv
rm -- ./conflitos404rev
x=tools/play-lab/reserva100
compilar medir404r -DNV_LAB_404 -I"$x" "$x/medir404rev.c" player.o obj/*.o -Wl,--wrap=rede_url_final_tipo -o medir404 "${libs[@]}"
du -sm .
for serie in controles:1 pares:4;do
  python3 -B "$x/comparar404.py" "${serie%:*}" "${serie#*:}" >"/saida/${serie%:*}404rev.csv"
done
python3 -B "$x/verificar404.py" /saida/{controles,pares}404rev.csv
for f in resumo404 amostras404;do cp -- "$f.csv" "/saida/${f}rev.csv";done
python3 -B "$x/auditar.py" /saida
