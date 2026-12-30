#!/bin/bash
# Prepara somente os arquivos do ensaio em um diretório novo.
# O host de execução não precisa de Git nem do restante do aplicativo.
set -euo pipefail
umask 077
if [ "$#" -ne 3 ]; then
    echo 'Uso: bash preparar.sh REPOSITORIO PASTA_NOVA REVISAO_CORRIGIDA' >&2
    exit 2
fi
repo=$(cd "$1" && pwd -P)
root=$(cd "$(dirname "$0")" && pwd -P)
mkdir -m 700 -- "$2"
work=$(cd "$2" && pwd -P)
source_dir=android/app/src/main/java/space/nuvio/nativelegacy
old=$(git -C "$repo" rev-parse --verify "2a9862df6^{commit}")
mid=$(git -C "$repo" rev-parse --verify "792cadd57^{commit}")
new=$(git -C "$repo" rev-parse --verify --end-of-options "$3^{commit}")
mkdir -m 700 "$work"/{before,after,fixed,common,stubs,jars,jvm,results}
for item in before:"$old" after:"$mid" fixed:"$new"; do
    name=${item%%:*}
    rev=${item#*:}
    printf '%s %s\n' "$name" "$rev" >>"$work/revisions.txt"
    git -C "$repo" show "$rev:$source_dir/ParaleloDataSource.kt" >"$work/$name/ParaleloDataSource.kt"
done
for name in PassivoMedidor MediaHttpBudget ThumbnailTimeline ProgressiveBodyReader ExtratoresSemRange; do
    file="$source_dir/$name.kt"
    git -C "$repo" diff --quiet "$old" "$mid" -- "$file"
    git -C "$repo" diff --quiet "$old" "$new" -- "$file"
    git -C "$repo" show "$new:$file" >"$work/common/$name.kt"
done
for name in generate.sh fixture.py server.py verify.py; do
    cp "$root/../$name" "$work/"
done
cp "$root"/{core.sh,stubs.sh,jbuild.sh,run.py,summary.py,validar.sh} "$work/"
cp "$root"/jvm/{Reader,Matroska,Invalid}.java "$work/jvm/"
echo "Material de teste pronto em $work"
