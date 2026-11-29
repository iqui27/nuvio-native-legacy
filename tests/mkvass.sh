#!/bin/bash
export TMPDIR="${TMPDIR:-/tmp}"
TMPDIR="${TMPDIR%/}"
# Legenda ASS embutida colhida por Range (#92, fase 3). Ver tests/mkvass.c.
#
# Gera o MKV AQUI (ffmpeg do Homebrew: 2 min de testsrc2 + sine + um .ass com
# 40 Dialogue, com \an8 e \pos), serve por tests/servidor_range.py e roda o
# teste contra src/mkvass.c src/pgs_mkv_restore.c + src/legenda.c + src/rede.c + src/dados.c —
# sem SDL. Nada de rede externa.
#   bash tests/mkvass.sh
set -eu
cd "$(dirname "$0")/.."
awk '
 /^static char  urlAtual\[/ || /^const char \*video_url_atual\(void\)/ ||
 /^static VideoSimulacao SIM;/ ||
 /^int  video_tocar\(const char \*u\) \{ snprintf\(urlAtual/ {
     printf "#line %d \"src/video.c\"\n%s\n", NR, $0
 }
 ' src/video.c > tests/video_url.inc
trap 'rm -f tests/video_url.inc' EXIT
cc -I/opt/homebrew/include -Itests tests/video_url.c -o ${TMPDIR:-/tmp}/nuvio-video-url-test
${TMPDIR:-/tmp}/nuvio-video-url-test
FFMPEG=${FFMPEG:-/opt/homebrew/bin/ffmpeg}
[ -x "$FFMPEG" ] || { echo "mkvass.sh: ffmpeg nao encontrado em $FFMPEG"; exit 1; }

DIR=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-mkvass.XXXXXX")
trap 'kill $SRV 2>/dev/null || true; if [ "${NUVIO_MKVASS_KEEP:-0}" = "1" ]; then echo "mkvass.sh: arquivos de teste mantidos em $DIR"; else rm -rf "$DIR"; fi' EXIT

# O .ass de referencia: 40 eventos, um a cada 2,9 s, dois estilos (o "Topo"
# com Alignment 8), letreiros com \an8 e um \pos com virgula no texto — que e
# o caso que quebra quem recorta o campo Text pela virgula.
python3 - "$DIR/ref.ass" <<'EOF'
import sys
L=["[Script Info]","Title: mkvass teste","ScriptType: v4.00+","PlayResX: 1280","PlayResY: 720","",
   "[V4+ Styles]",
   "Format: Name, Fontname, Fontsize, PrimaryColour, SecondaryColour, OutlineColour, BackColour, Bold, Italic, Underline, StrikeOut, ScaleX, ScaleY, Spacing, Angle, BorderStyle, Outline, Shadow, Alignment, MarginL, MarginR, MarginV, Encoding",
   "Style: Default,Arial,48,&H00FFFFFF,&H000000FF,&H00000000,&H00000000,0,0,0,0,100,100,0,0,1,2,0,2,10,10,10,1",
   "Style: Topo,Arial,40,&H0000FFFF,&H000000FF,&H00000000,&H00000000,0,1,0,0,100,100,0,0,1,2,0,8,10,10,10,1",
   "","[Events]","Format: Layer, Start, End, Style, Name, MarginL, MarginR, MarginV, Effect, Text"]
def t(s): return "%d:%02d:%05.2f"%(int(s//3600),int(s%3600//60),s%60)
for i in range(40):
    a=1.0+i*2.9; b=a+1.75
    if i%5==0: txt="{\\an8}Letreiro %d no topo"%i; st="Topo"
    elif i%7==0: txt="{\\pos(640,100)}Posicionado %d, com virgula"%i; st="Default"
    else: txt="Fala numero %d\\Nsegunda linha"%i; st="Default"
    L.append("Dialogue: 0,%s,%s,%s,,0,0,0,,%s"%(t(a),t(b),st,txt))
long_text = "Evento longo preservado acima de 1 KiB: " + ("texto ASS 0123456789 abcdefghijklmnopqrstuvwxyz " * 32)
L.append("Dialogue: 0,%s,%s,Default,,0,0,0,,%s"%(t(118.0),t(119.75),long_text))
open(sys.argv[1],"w").write("\n".join(L)+"\n")
EOF

# Fixture font: a small stable TTF. InterDisplay grew to 1 MB with legacy
# kerning (ee3f17266) and alone broke the "< 2 %" byte budget.
# 1500 kbps para o arquivo ter tamanho de verdade (uns 20 MB): a asserção de
# "< 2 % dos bytes" nao faz sentido num MKV de 200 KB.
"$FFMPEG" -v error -y \
  -f lavfi -i "testsrc2=size=640x360:rate=24:duration=120" \
  -f lavfi -i "sine=frequency=440:duration=120" \
  -i "$DIR/ref.ass" -map 0:v -map 1:a -map 2:s \
  -attach deploy/app/fonts/JetBrainsSans-Regular.ttf \
  -metadata:s:t:0 mimetype=font/ttf -metadata:s:t:0 filename=JetBrainsSans-Regular.ttf \
  -c:v libx264 -preset ultrafast -b:v 1500k -c:a aac -c:s ass "$DIR/t.mkv"
# O no-go de codec: a mesma legenda como S_TEXT/UTF8 (SRT).
"$FFMPEG" -v error -y \
  -f lavfi -i "testsrc2=size=320x180:rate=24:duration=10" \
  -i "$DIR/ref.ass" -map 0:v -map 1:s -c:v libx264 -preset ultrafast -c:s srt "$DIR/srt.mkv"
# #92 (webOS 25): o MESMO arquivo sem CuePoint da faixa de legenda (mkvmerge
# --cues none — o caso que era no-go e devolvia a faixa ao renderizador da TV)
# e sem Cues nenhum. mkvmerge renumera as faixas na ordem (video 1, audio 2,
# legenda 3), a mesma da fixture do ffmpeg, entao a faixa 3 continua sendo a
# legenda. Sem mkvmerge os dois casos sao pulados, com aviso.
MKVMERGE=${MKVMERGE:-/opt/homebrew/bin/mkvmerge}
SEMCUES=""; NOCUES=""; SEMREL=""
if [ -x "$MKVMERGE" ]; then
  "$MKVMERGE" -q -o "$DIR/semcues.mkv" --cues 2:none "$DIR/t.mkv" >/dev/null 2>&1 || true
  "$MKVMERGE" -q -o "$DIR/nocues.mkv" --no-cues "$DIR/t.mkv" >/dev/null 2>&1 || true
  # CuePoint da faixa SEM CueRelativePosition (mkvmerge --engage
  # no_cue_relative_position): o indice diz o Cluster, nao o bloco.
  "$MKVMERGE" -q -o "$DIR/semrel.mkv" --engage no_cue_relative_position "$DIR/t.mkv" >/dev/null 2>&1 || true
  [ -s "$DIR/semcues.mkv" ] && SEMCUES=semcues.mkv
  [ -s "$DIR/nocues.mkv" ] && NOCUES=nocues.mkv
  [ -s "$DIR/semrel.mkv" ] && SEMREL=semrel.mkv
else
  echo "mkvass.sh: mkvmerge nao encontrado em $MKVMERGE; casos de varredura pulados"
fi
# CueRelativePosition presente mas INVALIDO (aponta para o meio do Timestamp
# do Cluster): o bloco nao esta onde o indice diz. Ver tests/mkv_rel_ruim.py.
python3 tests/mkv_rel_ruim.py "$DIR/t.mkv" "$DIR/relruim.mkv" 3
# Uma SEGUNDA faixa ASS, com outro texto, para a troca de faixa com colheita
# em voo: nada da primeira pode aparecer depois da troca.
python3 - "$DIR/ref2.ass" "$DIR/ref.ass" <<'EOF'
import sys
cab=open(sys.argv[2]).read().split("[Events]")[0]
L=[cab+"[Events]","Format: Layer, Start, End, Style, Name, MarginL, MarginR, MarginV, Effect, Text"]
def t(s): return "%d:%02d:%05.2f"%(int(s//3600),int(s%3600//60),s%60)
for i in range(10):
    a=1.0+i*2.9
    L.append("Dialogue: 0,%s,%s,Default,,0,0,0,,Outra faixa %d"%(t(a),t(a+1.75),i))
open(sys.argv[1],"w").write("\n".join(L)+"\n")
EOF
"$FFMPEG" -v error -y \
  -f lavfi -i "testsrc2=size=320x180:rate=24:duration=30" \
  -f lavfi -i "sine=frequency=440:duration=30" \
  -i "$DIR/ref2.ass" -map 0:v -map 1:a -map 2:s \
  -c:v libx264 -preset ultrafast -c:a aac -c:s ass "$DIR/b.mkv"
ls -la "$DIR"/*.mkv

python3 tests/servidor_range.py "$DIR" > "$DIR/porta.txt" &
SRV=$!
for _ in $(seq 1 50); do grep -q porta "$DIR/porta.txt" 2>/dev/null && break; sleep 0.1; done
PORTA=$(awk '/porta/{print $2}' "$DIR/porta.txt")
[ -n "$PORTA" ] || { echo "mkvass.sh: servidor nao subiu"; exit 1; }

# Velocidade: o teto de producao e 3 Ranges/s (#308) e a suite inteira, com
# casos em tempo real, passava de 7 min e escondia falhas. Compilar com
# RPS maior acelera so o teste; o teto conferido e o compilado. O padrao de
# producao e guardado aqui para ninguem mudar o default sem ver.
grep -q '^#define MKVASS_RANGES_POR_SEG 3$' src/mkvass.c src/pgs_mkv_restore.c || { echo "mkvass.sh: default de MKVASS_RANGES_POR_SEG mudou; reveja o teto"; exit 1; }
RPS=${MKVASS_TESTE_RPS:-12}
# Pausas e recuos do CDN encurtados (-D): na TV sao 10-60 s e 0,5-8 s; aqui a
# pausa e o retorno da leitura ainda acontecem, so que em milissegundos.
# Janela da VARREDURA em 30 s (padrao 120) para a fixture de 120 s poder
# provar que os bytes lidos sao proporcionais a janela, nao ao arquivo.
. tests/mkvcore_flag.sh
cc ${MKVCORE_CC[@]+"${MKVCORE_CC[@]}"} -Isrc -DMKVASS_VARRE_JANELA_SEG=30.0 -DMKVASS_RANGES_POR_SEG=$RPS -DMKVASS_TESTE_ESCALA=${MKVASS_TESTE_ESCALA:-3}.0 \
  -DMKVASS_PAUSA_CDN_INI_MS=150L -DMKVASS_PAUSA_CDN_MAX_MS=600L \
  -DMKVASS_RECUO_INI_MS=20L -DMKVASS_RECUO_MAX_MS=160L tests/mkvass.c src/mkvass.c src/fontefamilias.c src/imgsub.c src/pgs.c src/assrender.c src/legenda.c src/asssinais.c src/rede.c src/redeurl.c src/dados.c src/mkv.c src/pgs_mkv_restore.c src/assperf.c src/asspeso.c src/assfios.c \
  -o ${TMPDIR:-/tmp}/nuvio-mkvass-tests -lz -O1 -g -Wall -I/opt/homebrew/include \
  -Wno-deprecated-declarations
mkdir -p "$DIR/dados"
if [ "${NUVIO_MKVASS_LLDB:-0}" = "1" ]; then
  NUVIO_DADOS="$DIR/dados" MKV_DIR="$DIR" lldb --batch -k 'bt all' \
    -o "run http://127.0.0.1:$PORTA t.mkv $DIR/ref.ass srt.mkv ref.ass $SEMCUES $NOCUES $SEMREL relruim.mkv b.mkv" \
    -- ${TMPDIR:-/tmp}/nuvio-mkvass-tests
else
  NUVIO_DADOS="$DIR/dados" MKV_DIR="$DIR" ${TMPDIR:-/tmp}/nuvio-mkvass-tests \
    "http://127.0.0.1:$PORTA" t.mkv "$DIR/ref.ass" srt.mkv ref.ass "$SEMCUES" "$NOCUES" \
    "$SEMREL" relruim.mkv b.mkv
fi

# Os mesmos tempos, agora pelo LIBASS (o que a TV desenha). Ver tests/ass_tempos.c.
if command -v pkg-config >/dev/null 2>&1 && pkg-config --exists libass; then
  cc tests/ass_tempos.c -o ${TMPDIR:-/tmp}/nuvio-ass-tempos-test $(pkg-config --cflags --libs libass)
  # Select the sidecar for t.mkv, rather than an arbitrary completed track.
  SC=$(python3 - "$DIR/dados" "http://127.0.0.1:$PORTA/t.mkv" <<'PYHASH'
import os, sys
h = 1469598103934665603
for b in sys.argv[2].encode():
    h = ((h ^ b) * 1099511628211) & ((1 << 64) - 1)
print(os.path.join(sys.argv[1], f"mkvass-{h:016x}-3.ass"))
PYHASH
  )
  [ -n "$SC" ] || { echo "mkvass.sh: nenhum sidecar completo para conferir no libass"; exit 1; }
  ${TMPDIR:-/tmp}/nuvio-ass-tempos-test "$DIR/ref.ass" "$SC"
fi

# #483: Tracks alem da janela da sonda (remux remontado).
bash tests/mkv_tracks_relayout.sh
