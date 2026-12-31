#!/bin/bash
# #221: a folha enche a cada addon e o automatico nao espera o mais lento.
# app.c/addons.c/rede.c/streams.c reais contra addons falsos com latencias
# diferentes num servidor HTTP local. Ver tests/fontes_parcial.c.
#
#   bash tests/fontes_parcial.sh            # so a logica
#   bash tests/fontes_parcial.sh /tmp/dir   # e grava capturas BMP da folha
#   REPETICOES=3 bash tests/fontes_parcial.sh
#   REPETICOES=3 bash tests/fontes_parcial.sh --quadro   # FFmpeg e ffprobe
#   bash tests/fontes_parcial.sh --compilar /tmp/binario
#   bash tests/fontes_parcial.sh --rodar /tmp/binario
#   bash tests/fontes_parcial.sh --rodar /tmp/binario --quadro
set -euo pipefail
cd "$(dirname "$0")/.."
dir=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-fontes-parcial.XXXXXX")
srv=
limpar() {
  if [ -n "$srv" ]; then kill "$srv" 2>/dev/null || true; wait "$srv" 2>/dev/null || true; fi
  rm -rf "$dir"
}
trap limpar EXIT
teste="$dir/teste"
modo=
quadro=0
while [ $# -gt 0 ]; do
  case "$1" in
    --rodar|--compilar) modo=$1; teste=${2:?informe o caminho do binario}; shift 2 ;;
    --quadro) quadro=1; shift ;;
    *) break ;;
  esac
done
[[ "$teste" = /* ]] || teste="$PWD/$teste"
if [ "$modo" != --rodar ]; then
  flags=(-O1 -g -std=gnu11 -Isrc -Wno-deprecated-declarations -Wno-macro-redefined -w)
  if [ "$(uname -s)" = Darwin ]; then
    flags+=(-I/opt/homebrew/include -I/opt/homebrew/include/SDL2)
    libs=(-L/opt/homebrew/lib -lSDL2 -lSDL2_image -lSDL2_ttf -lz -framework OpenGL)
  else
    read -r -a dep_inc <<< "$(pkg-config --cflags sdl2 SDL2_image SDL2_ttf glesv2 egl zlib)"
    read -r -a dep_libs <<< "$(pkg-config --libs sdl2 SDL2_image SDL2_ttf glesv2 egl zlib)"
    flags+=("${dep_inc[@]}" -DNV_LINUX_DESKTOP)
    libs=("${dep_libs[@]}" -ldl -pthread -lm)
  fi
  if [ "${SANITIZE:-0}" = 1 ]; then
    flags+=(-fsanitize=address,undefined -fno-sanitize-recover=undefined -fno-omit-frame-pointer)
  fi
  # app.c entra pela fixture para exercitar a decisao usada pelo laco da UI.
  mkdir -p "$dir/objs"
  printf '%s\0' "${flags[@]}" > "$dir/flags"
  printf "%s\n" src/*.c src/dts/*.c | grep -vE "^src/(main|app)\.c$" | \
    xargs -P "${NJOBS:-2}" -n 1 bash -c '
      f=(); while IFS= read -r -d "" x; do f+=("$x"); done < "$1/flags"
      src="$2"
      cc "${f[@]}" -c "$src" -o "$1/objs/${src//\//_}.o"
    ' _ "$dir"
  cc "${flags[@]}" "$dir/objs"/*.o tests/fontes_parcial.c -o "$teste" "${libs[@]}"
  if [ "$modo" = --compilar ]; then exit 0; fi
fi
[ -x "$teste" ] || { echo "binario de teste indisponivel" >&2; exit 1; }
export ASAN_OPTIONS="${ASAN_OPTIONS:-detect_leaks=0:abort_on_error=1}"
unset http_proxy https_proxy all_proxy HTTP_PROXY HTTPS_PROXY ALL_PROXY FFREPORT NV_QUADRO_YUV
export NO_PROXY=127.0.0.1 no_proxy=127.0.0.1
if [ "$quadro" = 1 ]; then
  command -v ffmpeg >/dev/null && command -v ffprobe >/dev/null || {
    echo "--quadro precisa de ffmpeg e ffprobe" >&2; exit 1;
  }
  # Geracao e referencia ficam fora da medicao. A rota usa sempre o mesmo
  # MP4 na memoria do servidor. Nao baixa midia nem carrega audio.
  codec=(-c:v mpeg4 -q:v 5)
  if ffmpeg -hide_banner -encoders 2>/dev/null | grep ' libx264 ' >/dev/null; then
    codec=(-c:v libx264 -preset ultrafast -crf 22)
  fi
  ffmpeg -nostdin -v error -f lavfi -i testsrc2=size=3840x2160:rate=24:duration=1 \
    -an -threads 1 "${codec[@]}" -pix_fmt yuv420p -g 24 -movflags +faststart "$dir/filme.mp4"
  export NV_QUADRO_YUV="$dir/quadro.yuv"
  ffmpeg -nostdin -v error -threads 1 -i "$dir/filme.mp4" -map 0:v:0 -an -frames:v 1 \
    -pix_fmt yuv420p -threads 1 -f rawvideo "$NV_QUADRO_YUV"
  echo "Busca ate o quadro YUV completo inclui subprocesso FFmpeg, HTTP, decode e pipe. Sem exibicao."
fi
cat > "$dir/addons.py" <<'PY'
import http.server, json, os, re, subprocess, sys, time
from pathlib import Path
clip = None
if "NV_QUADRO_YUV" in os.environ:
    path = Path(__file__).with_name("filme.mp4")
    clip = path.read_bytes()
    streams = json.loads(subprocess.check_output(
        ["ffprobe", "-v", "error", "-show_streams", "-of", "json", str(path)]))["streams"]
    if (len(streams) != 1 or streams[0]["codec_type"] != "video" or
            (streams[0]["width"], streams[0]["height"], streams[0]["r_frame_rate"]) != (3840, 2160, "24/1")
            or clip.index(b"moov") >= clip.index(b"mdat")):
        raise RuntimeError("esperado MP4 silencioso 2160p24 com indice inicial")
    print("MP4 3840x2160p24 faststart", streams[0]["codec_name"], len(clip), "bytes", file=sys.stderr)
LAT = {"Lento": (1.5, ["Lento 4K 2160p WEB-DL"]),
       "Rapido": (0.4, ["Rapido 1080p WEB-DL", "Rapido 1080p BluRay"]),
       "Tardio": (3.0, ["Tardio 720p HDTV"])}
class H(http.server.BaseHTTPRequestHandler):
    def log_message(self, *a): pass
    def do_HEAD(self): self.do_GET()
    def midia(self):
        mp4 = self.path == "/midia/Lento/0.mp4" and clip is not None
        data = clip if mp4 else bytes(4096)
        start, end = 0, len(data) - 1
        pedido = self.headers.get("Range")
        if pedido:
            match = re.fullmatch(r"bytes=(\d+)-(\d*)", pedido)
            if match:
                start, end = int(match[1]), min(end, int(match[2] or end))
            if not match or start > end:
                self.send_response(416)
                self.send_header("Content-Range", f"bytes */{len(data)}")
                self.end_headers()
                return
        self.send_response(206 if pedido else 200)
        self.send_header("Accept-Ranges", "bytes")
        if pedido:
            self.send_header("Content-Range", f"bytes {start}-{end}/{len(data)}")
        self.send_header("Content-Type", "video/mp4" if mp4 else "video/x-matroska")
        self.send_header("Content-Length", str(end - start + 1))
        self.end_headers()
        if self.command == "HEAD": return
        if mp4 and start == 0 and end > 63:
            with Path(__file__).with_name("ranges").open("a") as log:
                print(206 if pedido else 200, file=log)
        try:
            self.wfile.write(memoryview(data)[start:end+1])
        except (BrokenPipeError, ConnectionResetError):
            pass  # FFmpeg para quando ja tem dados para o quadro.
    def do_GET(self):
        nome = self.path.strip("/").split("/")[0]
        if nome == "midia": return self.midia()
        if nome == "Quebrado" or "/stream/" not in self.path:
            self.send_response(500); self.end_headers(); return
        espera, rot = LAT.get(nome, (0, []))
        time.sleep(espera)
        ext = "mp4" if nome == "Lento" and clip is not None else "mkv"
        corpo = json.dumps({"streams": [
            {"name": r, "title": r + "\nfilme." + ext,
             "url": "http://127.0.0.1:%d/midia/%s/%d.%s" %
                    (self.server.server_port, nome, k, ext)} for k, r in enumerate(rot)]}).encode()
        self.send_response(200)
        self.send_header("Content-Type", "application/json")
        self.send_header("Content-Length", str(len(corpo)))
        self.end_headers(); self.wfile.write(corpo)
s = http.server.ThreadingHTTPServer(("127.0.0.1", 0), H)
print(s.server_address[1], flush=True)
s.serve_forever()
PY
python3 "$dir/addons.py" > "$dir/porta" &
srv=$!
for _ in {1..50}; do [ -s "$dir/porta" ] && break; kill -0 "$srv"; sleep 0.1; done
[ -s "$dir/porta" ] || { echo "servidor HTTP local nao iniciou" >&2; exit 1; }
NV_PORTA=$(cat "$dir/porta"); export NV_PORTA
repeticoes=${REPETICOES:-1}
[[ "$repeticoes" =~ ^[1-9][0-9]*$ ]] || { echo "REPETICOES invalido" >&2; exit 1; }
for ((i=1; i<=repeticoes; i++)); do
  export NUVIO_DADOS="$dir/dados-$i"
  mkdir -p "$NUVIO_DADOS"
  echo "fontes_parcial $i/$repeticoes"
  if [ "$quadro" = 1 ]; then : > "$dir/ranges"; fi
  if [ $# -gt 0 ]; then mkdir -p "$1"; "$teste" "$(cd "$1" && pwd)"; else "$teste"; fi
  if [ "$quadro" = 1 ]; then
    # As sondas de 64 bytes do aplicativo nao entram nesta contagem.
    awk '$1 != 206 { bad=1 } END { exit (bad || NR < 2) }' "$dir/ranges" || {
      echo "falha nas leituras Range 206 dos quadros" >&2; exit 1;
    }
    echo "ok  leituras HTTP 206 do MP4"
  fi
done
