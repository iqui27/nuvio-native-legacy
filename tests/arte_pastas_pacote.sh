#!/bin/bash
# Toda pasta de arte que o src/ pede tem de existir no pacote.
#
# D9 do plano 2.1: aiostreams/ ficou fora da lista de tools/tizen-art.sh:45 e o
# painel do AIOStreams nasceu sem backdrop e sem logo nos tres alvos — APK
# (tools/android.sh), .wgt (tools/tizen.sh -> index.data) e .tpk (tools/tpk.sh),
# que OS TRES herdam o mesmo estagio daquele script.
#
# A conferencia e pela origem: os caminhos montados em src/*.c e src/*.inc
#   "%s/<pasta>/..."  (snprintf com dirArte)  e  "<pasta>/..." (tabelas)
# dizem qual pasta o app vai procurar. O que esta em deploy/app/art e nao e
# referenciado fica de fora por decisao (cinematic/ e opt-in, 24 MB).
#
#   bash tests/arte_pastas_pacote.sh
set -eu
cd "$(dirname "$0")/.."
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
stage="$work/arte web"
NUVIO_AVATAR_WEBP=0 NUVIO_ARTE_ESTAGIO="$stage" bash tools/tizen-art.sh >/dev/null

# Pastas referenciadas no codigo, filtradas pelas que existem em deploy/app/art
# (para nao catar "api/", "v1/", "find/" — URL de rede, nao pasta de arte).
pedidas=$({ grep -rhoE '"%s/[a-z0-9_-]+' src/*.c src/*.inc | tr -d '"' | sed 's|^%s/||;s|/.*||';
             grep -rhoE '"[a-z0-9_-]+/' src/*.c src/*.inc | tr -d '"' | cut -d/ -f1; } \
          | sort -u | grep -x -F -f <(find deploy/app/art -mindepth 1 -maxdepth 1 -type d -exec basename {} \;))
[ -n "$pedidas" ] || { echo "arte pacote: nenhuma pasta derivada de src FAIL"; exit 1; }

falta=""
for d in $pedidas; do [ -d "$stage/$d" ] || falta="$falta $d"; done
[ -z "$falta" ] || { echo "arte pacote: pasta de arte referenciada em src ausente do pacote:$falta FAIL"; exit 1; }

# Os dois arquivos que src/aiostreamsui.c monta (aioui_arte): sem eles a pasta
# entra vazia e o painel continua sem cara.
# O Guia 2.0 usa as capas em V01, o destaque de Interstellar em V03 e as cenas
# dos capítulos (V02), que as dicas do controle também desenham; as prévias dos
# Ajustes (ajustes_tri_previa.inc) usam os destaques das pranchas do Fluxo 08.
for f in aiostreams/backdrop.jpg aiostreams/logo.png \
         conquistas/{director-n,saga,award}-gold.png \
         estreia21/telas/{veu-azul.png,veu-ambar.png,martian-hero.jpg} \
         estreia21/novidades/{seda.png,ponto.png,saga.png} \
         guia20/{past-lives,andor,interstellar,dune-part-two,severance,blade-runner-2049,the-batman,arrival}-hero.jpg \
         guia20/{past-lives,andor,dune-part-two,severance}-logo.png \
         guia20/{oppenheimer,pulp-fiction,the-batman,dune-part-two,interstellar,past-lives,arrival,reservoir-dogs,talk-to-me,smile,andor,severance,blade-runner-2049,the-bear}-poster.jpg; do
  [ -s "$stage/$f" ] || { echo "arte pacote: $f ausente do pacote FAIL"; exit 1; }
done

# No WGT, os atlas mantêm as dimensões e usam o leitor PNG. Nos alvos
# nativos o pacote leva o WebP original, inclusive na simulação x64 do TPK.
for alvo in tools/android.sh tools/tpk.sh tools/tpk/x64.sh; do
  grep -q 'NUVIO_AVATAR_WEBP=1 .*tools/tizen-art.sh' "$alvo" || {
    echo "arte pacote: $alvo sem WebP nativo para o Studio FAIL"; exit 1; }
done
nativo="$work/arte nativa"
NUVIO_AVATAR_WEBP=1 NUVIO_ARTE_ESTAGIO="$nativo" bash tools/tizen-art.sh >/dev/null
# O guia usa imagens com nomes numerados e um WAV IMA. A extensão da
# trilha não pode ser filtrada nem recodificada pelo empacotamento.
# Os cartazes e logotipos são compartilhados com o resto do app. Teste
# também cada imagem estática que as cenas apontam em outras pastas.
grep -hoE '"[a-zA-Z0-9_./-]+\.(png|jpg|webp)"' src/ritmo21_*.inc |
  tr -d '"' | sort -u > "$work/imagens"
[ -s "$work/imagens" ] || { echo "arte pacote: nenhuma imagem do guia FAIL"; exit 1; }
printf '%s\n' ritmo21/{amanhecer.wav,aurora.wav,marca.png,edicao-0.png,edicao-1.png,fluxo-5.png} \
  ritmo21/{vinheta-{0..7}.jpg,lente-{0..7}.png,studio-{3,5,11}.png} >> "$work/imagens"
# Os ícones dos destaques são montados pelo nome, sem a extensão no mural.
sed -nE 's/.*return \(rtmPeca\)\{[[:space:]]*"([a-zA-Z0-9_-]+)".*/icones\/aj_\1.png/p' \
  src/ritmo21_mural.inc > "$work/icones-mural"
[ -s "$work/icones-mural" ] || { echo "arte pacote: nenhum ícone do mural FAIL"; exit 1; }
cat "$work/icones-mural" >> "$work/imagens"
sort -u "$work/imagens" > "$work/todas-imagens"
while IFS= read -r f; do
  [ -s "$stage/$f" ] && cmp -s "deploy/app/art/$f" "$stage/$f" && cmp -s "$stage/$f" "$nativo/$f" ||
    { echo "arte pacote: $f ausente ou modificado no guia FAIL"; exit 1; }
done < "$work/todas-imagens"
for f in deploy/app/art/avatares-v2/*.webp; do
  base=$(basename "$f" .webp)
  png="avatares-v2/$base.png"
  webp="avatares-v2/$base.webp"
  [ -s "$stage/$png" ] && [ ! -e "$stage/$webp" ] && [ ! -e "$nativo/$png" ] &&
    cmp -s "$f" "$nativo/$webp" || { echo "arte pacote: atlas $base FAIL"; exit 1; }
done

# Prova do EMPACOTAMENTO: APK e .tpk so podem estar certos se os dois
# empacotadores estagiarem por tools/tizen-art.sh, que e o que se conferiu acima.
grep -q 'tools/tizen-art.sh' tools/android.sh || { echo "arte pacote: android.sh nao estagia a arte FAIL"; exit 1; }
grep -q 'tools/tizen-art.sh' tools/tpk.sh    || { echo "arte pacote: tpk.sh nao estagia a arte FAIL"; exit 1; }
grep -q 'tools/tizen-art.sh' tools/tpk/x64.sh || { echo "arte pacote: tpk/x64.sh nao estagia a arte FAIL"; exit 1; }

echo "arte pacote: $(printf '%s\n' $pedidas | wc -l | tr -d ' ') pastas referenciadas em src no APK e no TPK PASS"
