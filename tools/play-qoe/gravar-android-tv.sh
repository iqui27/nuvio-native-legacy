#!/usr/bin/env bash
# TCL já na ficha do filme, com Assistir em foco e sem trailer. Grava a tela
# inteira por até 13 s e deixa o player aberto. Use um perfil autorizado.
# O modo atual depende da ficha em foco. O modo ficha sai e reabre o IMDb.
set -euo pipefail
umask 077

falhar() { printf '%s\n' "$1" >&2; exit 1; }
if [[ $# != 4 || ! $1 =~ [^[:space:]] || -z $2 || ! $3 =~ ^(atual|ficha)$ || ! $4 =~ ^tt[0-9]+$ ]]; then
    echo 'Uso: bash gravar-android-tv.sh SERIAL PASTA_NOVA atual|ficha tt1254207' >&2
    exit 2
fi
serial=$1
pasta=$2
modo=$3
imdb=$4
base=$(cd -- "$(dirname -- "$0")" && pwd -P)
for programa in adb python3 ffmpeg; do
    command -v "$programa" >/dev/null || falhar "Falta $programa no host."
done
[[ -r "$base/winscope.py" ]] || falhar 'Mantenha winscope.py ao lado deste script.'
mkdir -m 700 -- "$pasta" 2>/dev/null || falhar 'Informe uma pasta nova em um diretório existente.'

dispositivo() { adb -s "$serial" "$@" 2>/dev/null; }
remoto=$(dispositivo shell -T 'umask 077; mktemp -d /data/local/tmp/nuvio-ok.XXXXXX') ||
    falhar 'Não foi possível preparar a captura na TV.'
[[ $remoto =~ ^/data/local/tmp/nuvio-ok\.[a-zA-Z0-9]{6}$ ]] ||
    falhar 'O aparelho devolveu um caminho inesperado.'
recuperar() {
    # Nunca remova um vídeo antes de conferir a cópia e o CSV.
    if ! dispositivo shell -T "rmdir $remoto" >/dev/null; then
        printf 'Para recuperação, confira na TV a pasta privada %s\n' "$remoto" >&2
    fi
}
trap recuperar EXIT

# O roteiro segue no comando para não disputar a entrada com os processos da TV.
IFS= read -r -d '' roteiro <<'ANDROID' || :
set -u
umask 077
modo=$1
imdb=$2
video="$3/captura.mp4"
app=space.nuvio.nativelegacy
pid=$(pidof "$app") || exit 10
case "$pid" in ''|*[!0-9]*) exit 10 ;; esac

ativo() {
    [ "$(pidof "$app")" = "$pid" ] &&
    dumpsys window | grep -E 'mCurrentFocus=.*space\.nuvio\.nativelegacy/' >/dev/null &&
    dumpsys power | grep -F 'mWakefulness=Awake' >/dev/null
}
ficha() {
    ativo || exit 10
    dumpsys SurfaceFlinger --list | awk '
        /^SurfaceView\[space\.nuvio\.nativelegacy\/.*BLAST/ { n++ }
        END { exit n != 1 }' || exit 11
}
relogio() {
    dumpsys alarm | awk '
        !visto && match($0, /nowRTC=[0-9]+/) {
            rtc = substr($0,RSTART+7,RLENGTH-7)
            if (match($0,/nowELAPSED=[0-9]+/)) {
                print "SF clock",rtc,substr($0,RSTART+11,RLENGTH-11)
                visto = 1
            }
        }
        END { exit !visto }' || exit 12
}

ficha
if [ "$modo" = ficha ]; then
    input keyevent KEYCODE_BACK >/dev/null || exit 13
    sleep 1
    ativo || exit 10
    am start -a android.intent.action.VIEW -d "nuvio-legacy://meta/movie/$imdb" "$app" >/dev/null || exit 13
    sleep .55
    ficha
fi
relogio
screenrecord --size 960x540 --bit-rate 3500000 --time-limit 13 "$video" </dev/null >/dev/null 2>&1 &
gravador=$!
trap 'kill -2 "$gravador" 2>/dev/null || true; wait "$gravador" 2>/dev/null || true' EXIT
sleep .83
inicio=$(date +%s).000
sleep .24
ficha
kill -0 "$gravador" 2>/dev/null || exit 14
input keyevent KEYCODE_DPAD_CENTER >/dev/null || exit 13
wait "$gravador" || exit 14
trap - EXIT
relogio
ativo || exit 10
# Somente a marca da tecla pode deixar a TV. Nunca exporte o logcat.
logcat -d -b system -b main -v epoch -T "$inicio" WindowManager:D '*:S' | awk '
    /handleKeyBeforeQueueing/ && /ACTION_DOWN/ && /KEYCODE_(DPAD_CENTER|ENTER)([^A-Z_]|$)/ {
        n++
        if (length($1) == 14 && $1 ~ /^[0-9]+\.[0-9][0-9][0-9]$/ &&
            /KEYCODE_DPAD_CENTER/ && match($0,/eventTime=[0-9]+/))
            tecla = $1 " key DPAD_CENTER " substr($0,RSTART,RLENGTH)
    }
    END { if (n != 1 || !tecla) exit 15; print tecla }'
ANDROID
codigo=0
dispositivo shell -T "set -- $modo $imdb $remoto
$roteiro" </dev/null > "$pasta/captura.ab" || codigo=$?
case $codigo in
    0) ;;
    10) falhar 'A TV deve estar acordada, com o mesmo processo do Nuvio em foco.' ;;
    11) falhar 'Camada da ficha ambígua. Confira se existe um vídeo ou trailer aberto.' ;;
    12) falhar 'A TV não forneceu os dois relógios.' ;;
    13) falhar 'Falhou a navegação ou o envio da tecla.' ;;
    14) falhar 'O gravador da TV falhou.' ;;
    15) falhar 'Registro de OK ausente ou ambíguo.' ;;
    *) falhar 'Captura interrompida. Confira a conexão ADB.' ;;
esac

bytes=$(dispositivo shell -T "wc -c < $remoto/captura.mp4" | tr -d '[:space:]') ||
    falhar 'Falha ao ler o tamanho da captura.'
[[ $bytes =~ ^[1-9][0-9]*$ ]] || falhar 'Tamanho de vídeo inválido.'
dispositivo exec-out cat "$remoto/captura.mp4" > "$pasta/captura.mp4" ||
    falhar 'Falha ao transferir a captura.'
[[ $(wc -c < "$pasta/captura.mp4") -eq $bytes ]] || falhar 'Transferência incompleta.'
python3 -B "$base/winscope.py" "$pasta/captura.mp4" "$pasta/captura.ab" > "$pasta/captura.csv"
dispositivo shell -T "rm $remoto/captura.mp4 && rmdir $remoto" >/dev/null ||
    falhar 'CSV concluído. Falha ao remover a cópia na TV.'
trap - EXIT
echo 'Captura concluída. Mantenha o MP4 e o registro privados. O player ficou aberto.'
