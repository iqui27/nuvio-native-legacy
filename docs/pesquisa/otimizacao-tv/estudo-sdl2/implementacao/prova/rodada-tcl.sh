#!/bin/bash
# Rodada do APK de prova na TCL G08, com devolução sempre executada.
export PATH=/opt/homebrew/bin:$PATH ANDROID_ADB_SERVER_PORT=5047
# Uso, na pasta com armv7.apk, referencia.apk e coleta8.py: ALVO=<ip:porta> REFSHA=<sha256> rodada-tcl.sh g08-NN
: "${ALVO:?}" "${REFSHA:?}" "${1:?}"; export ALVO; PASTA=$1
PKG=space.nuvio.nativelegacy.provasdl; MAIN=space.nuvio.nativelegacy
REF=referencia.apk
trap '' HUP; exec </dev/null
lim(){ local t=$1; shift; perl -e 'alarm shift; exec @ARGV' "$t" "$@"; }
sh_(){ lim 25 adb -s $ALVO shell "$@"; }
hashde(){ sh_ "sha256sum \$(pm path $1 | sed s/package://)" | cut -d' ' -f1; }
topo(){ sh_ dumpsys activity activities | grep -m1 ResumedActivity | grep -oE 'u0 [^ ]+' | cut -c4-; }
acordo(){ sh_ dumpsys power | grep -m1 -oE 'mWakefulness=[A-Za-z]+'; }
log(){ echo "$(date +%T) $*"; }
# O servidor fica preso a esta sessão: solto, o macOS nega a rede local a ele.
# ADB_ABERTO=1: usa o servidor que outra frente mantem na porta padrao, sem subir, parar nem desconectar nada.
if [ "${ADB_ABERTO:-0}" = 1 ]; then
  unset ANDROID_ADB_SERVER_PORT SRV; [ "$(lim 10 adb -s $ALVO get-state)" = device ] || exit 2
else
  adb -P 5047 nodaemon server >/tmp/nv-adb5047.log 2>&1 & SRV=$!
  sleep 2; adb connect $ALVO; sleep 1
fi
[ "$(shasum -a 256 "$REF" | cut -d" " -f1)" = "$REFSHA" ] || { echo "ABORTA: arquivo de referencia ausente ou diferente"; [ -z "${SRV:-}" ] || kill $SRV; exit 6; }
fim(){ [ -z "${SRV:-}" ] || { adb disconnect $ALVO; kill $SRV; }; }
[ "$(acordo)" = mWakefulness=Asleep ] || { log "ABORTA: tela nao esta em repouso ($(acordo))"; fim; exit 3; }
[ "$(hashde $PKG)" = $REFSHA ] || { log "ABORTA: referencia instalada diferente"; fim; exit 4; }
[ -z "$(sh_ pidof $PKG)" ] || { log "ABORTA: prova ja rodando"; fim; exit 5; }
M0=$(hashde $MAIN); log "principal antes $M0"
cp armv7.apk candidato.apk
sh_ input keyevent KEYCODE_HOME; log "HOME; instalando candidato"
lim 150 adb -s $ALVO install -r candidato.apk; RI=$?; log "install rc=$RI"
sh_ input keyevent KEYCODE_WAKEUP; sleep 1; sh_ input keyevent KEYCODE_HOME; sleep 2
LANC=$(topo); log "lancador $LANC $(acordo)"
RC=99
if [ $RI = 0 ]; then python3 -B coleta8.py "$PASTA"; RC=$?; log "coleta rc=$RC"; fi
sleep 1; T=$(topo); log "topo apos coleta: $T"
sh_ am force-stop $PKG
OK=nao
for i in 1 2 3; do lim 150 adb -s $ALVO install -r "$REF"; H=$(hashde $PKG); [ "$H" = $REFSHA ] && { OK=sim; break; }; adb connect $ALVO; sleep 2; done
log "referencia restaurada=$OK $H"
log "principal depois $(hashde $MAIN) (igual=$([ "$(hashde $MAIN)" = "$M0" ] && echo sim || echo nao))"
T=$(topo)
case "$T" in
 "$LANC"|$PKG/*|$MAIN/*|"") sh_ input keyevent KEYCODE_HOME; sleep 1; sh_ input keyevent KEYCODE_SLEEP; sleep 4; log "repouso: $(acordo)";;
 *) log "ATENCAO: outra tela em uso ($T); nao mexi na energia";;
esac
log "prova pid=[$(sh_ pidof $PKG)]"
fim; log "FIM coleta=$RC restaurada=$OK"
[ $RC = 0 ] && [ $OK = sim ]
