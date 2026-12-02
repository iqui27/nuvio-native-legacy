#!/usr/bin/env bash
# Fase 8: tira o que so serve a Samsung/LG ou e material interno do autor.
# O build do Android nao usa nada disto (verificado: nenhuma referencia real,
# so comentarios). Corre na raiz do teu clone, DEPOIS de `git am lume-completo.mbox`.
set -euo pipefail
cd "$(git rev-parse --show-toplevel)"
git rm -rq --ignore-unmatch \
  tizen-tpk tizen-tpk-spike servidor evidencias-205 evidencias-400 design guia.o \
  .github/workflows/build-tpk.yml .github/workflows/dv7-dts-webos.yml \
  tools/arm.sh tools/tpk.sh tools/tizen-wgt.sh tools/release-samsung.sh \
  tools/build-dv7.sh tools/build-dts-debug.sh tools/build-dts-ffmpeg.sh tools/build-dts-pipeline.sh \
  tools/dts-pipeline tools/dv7 tools/build-ass-arm.sh tools/build-ass-wasm.sh tools/build-webp-wasm.sh \
  tools/decodificador.js tools/fake-avplay.js
# tools/tizen-config.xml e tools/tizen-art.sh FICAM: o env.sh e o android.sh usam-nos.
git commit -m "Limpeza: remove Samsung/LG, evidencias, design e servidor de recomendacoes"
echo "ok: $(git ls-files | wc -l) ficheiros rastreados"
