#!/bin/bash
# Somente sinais de teste locais. Nunca sobrescreve material preexistente.
set -euo pipefail
umask 077
export OMP_NUM_THREADS=1 OPENBLAS_NUM_THREADS=1
destino=${1:?Uso: bash gerar.sh DIRETORIO_NOVO}
mkdir -m 700 -- "$destino"
cd "$destino"
ffmpeg -version | sed -n '1p' >versoes.txt
ffprobe -version | sed -n '1p' >>versoes.txt

# A faixa ciano da primeira cena termina no limite exato de 120 quadros.
# O padrão animado fica visível durante toda a sequência.
input='testsrc2=size=3840x2160:rate=24:duration=32'
filtro="drawbox=x=0:y=ih/3:w=iw:h=ih/3:color=cyan:t=fill:enable='lt(n,120)'"
gerar() {
    local nome=$1
    shift
    nice -n 19 ffmpeg -hide_banner -loglevel error -nostdin -n -filter_threads 1 \
        -filter_complex_threads 1 -threads 1 -f lavfi -i "$input" -vf "$filtro" \
        -map 0:v:0 -an -sn -dn -c:v libx264 -threads:v 1 -preset ultrafast \
        -pix_fmt yuv420p -g 24 -keyint_min 24 -sc_threshold 0 -bf 3 -b_strategy 0 \
        -color_range tv -color_primaries bt709 -color_trc bt709 -colorspace bt709 \
        -frames:v 768 -video_track_timescale 24000 -movflags +faststart \
        -map_metadata -1 "$@" "$nome.mp4"
    nice -n 19 ffprobe -v error -threads 1 -show_packets \
        -show_entries 'stream=codec_type,codec_name,width,height,time_base,r_frame_rate,pix_fmt,color_space,has_b_frames:packet=pts,dts,duration,pos,size,flags:format=size' \
        -of json "$nome.mp4" >"$nome.json"
    sha256sum "$nome.mp4" >>somas.txt
}

gerar vbr -b:v 49460000 -maxrate 80000000 -bufsize 80000000
gerar vbv52 -b:v 52000000 -minrate 52000000 -maxrate 52000000 -bufsize 52000000 \
    -x264-params 'nal-hrd=cbr:force-cfr=1'
