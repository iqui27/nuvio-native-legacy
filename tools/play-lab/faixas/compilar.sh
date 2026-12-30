#!/bin/bash
set -euo pipefail
umask 077
alvo=politica
opcoes=()
if [[ ${1-} == --android ]]; then
    alvo=rotulo_android
    opcoes=(-DTESTE_ROTULO_ANDROID)
    shift
fi
if [[ $# == 0 ]]; then set -- base nova; fi
for versao in "$@"; do
    [[ $versao =~ ^(base|nova|r[0-9a-f]{9})$ ]] || exit 2
    p="$versao/src"
    nice -n 19 cc "${opcoes[@]}" -std=gnu11 -O1 -ffunction-sections -fdata-sections -Wl,--gc-sections \
        -I"$versao" -I"$p" $(pkg-config --cflags sdl2) \
        bancada.c "$p"/{mkv,faixasmkv,audioinfo,audioescolha,audiomemoria,modonoite}.c \
        -o "$versao/$alvo" -lm -pthread
    nm -u "$versao/$alvo" >"$versao/$alvo.importacoes"
    if grep -Eq ' (socket|connect|getaddrinfo|curl_|sendto)' "$versao/$alvo.importacoes"; then
        echo "Importação de rede inesperada." >&2
        exit 1
    fi
done
