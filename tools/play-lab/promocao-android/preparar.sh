#!/usr/bin/env bash
# Extrai o leitor exato sem compilar a Activity, a UI ou os codecs.
set -euo pipefail
umask 077
if [[ $# != 1 && $# != 2 ]]; then
    echo "Uso: bash $0 DIRETORIO_NOVO [REVISAO_ANDROID]" >&2
    exit 2
fi
mkdir -m 700 -- "$1"
destino=$(cd "$1" && pwd -P)
base=$(cd "$(dirname "$0")" && pwd -P)
cd "$base/../../.."
fonte=android/app/src/main/java/space/nuvio/nativelegacy
testes=android/app/src/test/java/space/nuvio/nativelegacy
rev=""
if [[ $# == 2 ]]; then rev=$(git rev-parse --verify --end-of-options "${2}^{commit}"); fi
mkdir -m 700 "$destino"/{jars,stubs,jvm,common,controle}
for nome in PassivoMedidor MediaHttpBudget ThumbnailTimeline ProgressiveBodyReader ParaleloDataSource HttpPreparo; do
    if [[ -z "$rev" ]]; then
        cp "$fonte/$nome.kt" "$destino/common/"
    else
        git show "$rev:$fonte/$nome.kt" > "$destino/common/$nome.kt"
    fi
done
cp "$testes"/{HttpPreparo,ContinuacaoPreparo,ParaleloCauda,ParaleloDataSource,MediaHttpBudget,MediaHttpBudgetBorrow}Test.kt "$destino/controle/"
# Os ensaios antigos fixam o leitor e precisam dos controles correspondentes.
# A revisão A da série de latência é anterior à criação de PromocaoTest.
teste=tools/play-lab/promocao-android/PromocaoTest.kt
if [[ -n "$rev" ]] && git cat-file -e "$rev:$teste" 2>/dev/null; then
    git show "$rev:$teste" > "$destino/PromocaoTest.kt"
else
    cp "$base/PromocaoTest.kt" "$destino/"
fi
cp "$base/validar.sh" "$destino/"
cp "$base/../mkv-4k/ab/stubs.sh" "$destino/"
# Compartilha exatamente os artefatos fixados no ensaio do MKV.
sed '/^for mode in before /,$d' "$base/../mkv-4k/ab/core.sh" > "$destino/dependencias.sh"
grep -q '^K2=(' "$destino/dependencias.sh"
! grep -q '^for mode ' "$destino/dependencias.sh" || exit 1
python3 -B - "$fonte/NvPlayer.kt" "$destino/common/OrigemPlayer.kt" "$rev" <<'PY'
from pathlib import Path
import subprocess
import sys
fonte, destino, revisao = sys.argv[1:]
codigo = (subprocess.check_output(["git", "show", f"{revisao}:{fonte}"], text=True)
          if revisao else Path(fonte).read_text())
inicio = codigo.index("    private class OrigemPlayer(")
fim = codigo.index("\n    private class SeletorAudioPreparo(", inicio)
leitor = codigo[inicio:fim].replace("private class OrigemPlayer(", "internal class OrigemPlayer(", 1)
fim = codigo.index("\n                r.promover(medidorToken)")
inicio = codigo.rindex("\n", 0, codigo.rindex("medidorToken = medidor.sessao(geracao)", 0, fim))
publicacao = "\n".join(codigo[inicio:fim].splitlines()[2:])
assert "r.origem.continuarFicha" in publicacao and "medidorToken" not in publicacao
Path(destino).write_text("""package space.nuvio.nativelegacy

import android.net.Uri
import androidx.media3.common.C
import androidx.media3.common.Player
import androidx.media3.datasource.*
import java.io.*

internal var redeLivre = 1L
internal class CargaPlayer {
    var redeDoPreparo = redeLivre
    var cancelada = false
    fun validarRede() { if (cancelada) throw InterruptedIOException() }
    fun esperarCapacidade() = validarRede()
}

""" + leitor + """
internal fun publicar(alvo: OrigemPlayer, pronto: Boolean, bufferMs: Long,
                      episodio: Boolean, pausaPedida: Boolean, limitedSession: Boolean) {
    val preparada = object { val proximo = episodio }
    val r = object {
        val origem = alvo
        val p = object { val playbackState = if (pronto) Player.STATE_READY else Player.STATE_BUFFERING }
    }
""" + publicacao + "\n}\n")
PY
printf 'Preparado em %s\n' "$destino"
