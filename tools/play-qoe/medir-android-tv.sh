#!/system/bin/sh
# Envie pelo adb para a TCL com o app aberto e o botão Assistir em foco.
# Cada lote mede cinco aberturas. Nenhuma instalação ou limpeza de dados.
# Consulte README.md antes de usar em perfis com histórico sincronizado.
set -u
[ "$#" = 3 ] || exit 1
case "$1" in [A-Z]) grupo=$1 ;; *) exit 1 ;; esac
case "$2" in [1-9]|[1-4][0-9]) lote=$2 ;; *) exit 1 ;; esac
case "$3" in tt[0-9]*) id=$3 ;; *) exit 1 ;; esac
case "${id#tt}" in *[!0-9]*) exit 1 ;; esac
nome_app=space.nuvio.nativelegacy
pid=$(pidof "$nome_app") || exit 2

layers() { dumpsys SurfaceFlinger --list | grep -E '^SurfaceView\[space\.nuvio\.nativelegacy/.*BLAST' ; }
ativo() { [ "$(pidof "$nome_app")" = "$pid" ] && dumpsys window | grep mCurrentFocus= | grep -q "$nome_app" && dumpsys power | grep 'mWakefulness=Awake' >/dev/null ; }
registro() { log -t NuvioAB "$trial"_"$1" ; }
amostra() {
  echo "SF start $trial"
  echo "SF ui $ui_id"
  layers | while read -r layer; do
    vid_id=$(echo "$layer" |cut -d'#' -f2)
    [ "$vid_id" = "$ui_id" ] && continue
    echo "SF layer $vid_id"
    dumpsys SurfaceFlinger --latency "$layer" | awk 'NF==3&&$2>0&&$2<9e18{n++;if(n<=14)print "SF f",$1,$2,$3;p=$2}END{print "SF frames",n+0,p}'
  done
}
prova() {
  trial=$1
  espera=$2
  ativo || { echo "SF abort foco"; return 3; }
  [ "$(layers | wc -l)" = 1 ] || { echo "SF abort layers"; return 4; }
  if [ "$espera" = atual_5 ]; then
    sleep 5
  elif [ "$espera" != igual ]; then
    input keyevent KEYCODE_BACK
    sleep 1.0
    ativo || { echo "SF abort saiu"; return 5; }
    registro meta
    am start -a android.intent.action.VIEW -d "nuvio-legacy://meta/movie/$id" space.nuvio.nativelegacy >/dev/null 2>&1 || return 6
    sleep "$espera"
  fi
  ativo || { echo "SF abort foco"; return 3; }
  ui_id=$(layers |cut -d'#' -f2)
  [ "$(echo "$ui_id"|wc -l)" = 1 ] && [ -n "$ui_id" ] || { echo "SF abort semui"; return 7; }
  registro arm
  log -t NuvioAB "$selo"_"$trial"
  sleep .24
  [ "$(cat "$pasta/toque" 2>/dev/null)" = "$trial" ] || { echo "SF abort armado"; return 12; }
  registro begin
  input keyevent KEYCODE_DPAD_CENTER || return 13
  registro sent
  inicioProva=$(date +%s)
  limite=$((inicioProva + 20))
  while [ "$(date +%s)" -lt "$limite" ]; do
    # Uma pergunta pode gravar uma preferência ao pressionar Voltar.
    if grep -q "^$trial dialogo$" "$pasta/tela" 2>/dev/null; then
      registro intervencao
      echo "SF abort intervencao"
      return 10
    fi
    if grep -q "^$trial " "$pasta/quadro" 2>/dev/null; then
      registro callback
      awk -v t="$trial" '$1==t {print "SF render",$2}' "$pasta/quadro"
      sleep 1.21
      amostra
      registro surface
      while ! grep -q "^$trial " "$pasta/tela" 2>/dev/null && [ "$(date +%s)" -lt "$limite" ]; do
        sleep .16
      done
      if ! grep -q "^$trial video$" "$pasta/tela" 2>/dev/null ||
         grep -q "^$trial dialogo$" "$pasta/tela" 2>/dev/null; then
        registro intervencao
        echo "SF abort intervencao"
        return 10
      fi
      ativo || { echo "SF abort trocou"; return 8; }
      input keyevent KEYCODE_BACK
      registro back
      sleep 1.25
      return 0
    fi
    sleep .12
  done
  registro timeout
  echo "SF abort semquadro"
  return 9
}
# A leitura retroativa de 16 MiB pode demorar mais que a janela do
# compositor. Uma única conexão observa todos os cliques do lote.
umask 077
pasta=$(mktemp -d /data/local/tmp/nuvio-sf.XXXXXX) || exit 12
selo="nv$$"
leitor=
encerrar() {
  if [ -s "$pasta/pid" ]; then
    read -r alvo < "$pasta/pid"
    case "$alvo" in ''|*[!0-9]*) : ;;
      *) if tr '\000' ' ' <"/proc/$alvo/cmdline" 2>/dev/null | grep -F "logcat -b main -T 1 -v threadtime -v monotonic -e $selo|" >/dev/null; then kill "$alvo" 2>/dev/null || :; fi ;;
    esac
  fi
  if [ -n "$leitor" ]; then kill "$leitor" 2>/dev/null || :; wait "$leitor" 2>/dev/null || :; fi
  rm -f "$pasta/pid" "$pasta/pronto" "$pasta/quadro" "$pasta/toque" "$pasta/tela"
  rmdir "$pasta"
}
trap encerrar EXIT
trap 'exit 12' HUP INT TERM
(
  logcat -b main -T 1 -v threadtime -v monotonic -e "$selo|onRenderedFirstFrame renderer=video|\[player\] tocando em |evento=(pergunta|dialogo_duracao) " NuvioAB:I NvPlayer:I nuvio:I '*:S' 2>/dev/null &
  escritor=$!
  echo "$escritor" > "$pasta/pid"
  wait "$escritor"
) | (
  chave=
  while read -r tempo processo tid nivel tag resto; do
    case "$tag" in
      NuvioAB*)
        case "$resto" in
          *"$selo"_inicio) echo ok > "$pasta/pronto";;
          *"$selo"_P*) chave=$(echo "$resto" | sed "s/^.*${selo}_//"); echo "$chave" > "$pasta/toque";;
        esac
        continue ;;
    esac
    [ "$processo" = "$pid" ] && [ -n "$chave" ] || continue
    case "$resto" in
      *"onRenderedFirstFrame renderer=video"*)
        echo "$chave $tempo" >> "$pasta/quadro" ;;
      *"evento=pergunta "*|*"evento=dialogo_duracao "*)
        echo "$chave dialogo" >> "$pasta/tela" ;;
      *"[player] tocando em "*)
        echo "$chave video" >> "$pasta/tela" ;;
    esac
  done
) &
leitor=$!
limite=$(( $(date +%s) + 18 ))
while [ ! -s "$pasta/pronto" ]; do
  [ "$(date +%s)" -lt "$limite" ] && kill -0 "$leitor" || { echo "SF abort escuta"; exit 12; }
  log -t NuvioAB "$selo"_inicio
  sleep .27
done
inicio=$(date +%s).000
medir() {
  prova "$(printf 'P%s%s%02d' "$grupo" "$1" "$2")" "$3"
}
par() {
  if [ $((lote % 2)) -eq 1 ]; then
    medir Q "$1" igual && medir W "$1" atual_5
  else
    medir W "$1" atual_5 && medir Q "$1" igual
  fi
}
codigo=0
medir E "$lote" 0.55 && par "$((lote * 2 - 1))" && par "$((lote * 2))" || codigo=$?
logcat -d -b main -b system -v epoch -T "$inicio" NuvioAB:I WindowManager:D nuvio:I NvPlayer:I '*:S'
exit "$codigo"
