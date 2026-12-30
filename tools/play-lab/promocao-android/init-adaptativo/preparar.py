#!/usr/bin/env python3
"""Materializa apenas os fontes necessários ao ensaio K, sem histórico, SDK ou assinatura."""
from hashlib import sha256
from pathlib import Path
import argparse
import json
import os
import subprocess

K = "4dfdf63fb9905c58faaaee0507b4934dda975091"
PK = "android/app/src/main/java/space/nuvio/nativelegacy/"
LAB = "tools/play-lab/mkv-4k/ab/"
HERE = Path(__file__).resolve().parent


def gerar(repo, dest):
    os.umask(0o077)
    dest.mkdir(mode=0o700)
    (dest / "common").mkdir(mode=0o700)
    entradas = {}

    def obter(nome):
        blob = subprocess.check_output(["git", "-C", str(repo), "show", K + ":" + nome])
        entradas[nome] = sha256(blob).hexdigest()
        return blob.decode("utf-8")

    for nome in ("PassivoMedidor", "MediaHttpBudget", "ThumbnailTimeline",
                 "ProgressiveBodyReader", "ParaleloDataSource", "HttpPreparo",
                 "LivePlaylistDataSource"):
        texto = obter(PK + nome + ".kt")
        (dest / "common" / (nome + ".kt")).write_text(texto)

    nv = obter(PK + "NvPlayer.kt")

    def trecho(inicio, fim):
        de = nv.index(inicio)
        return nv[de:nv.index(fim, de)]

    leitor = trecho("    private class OrigemPlayer(", "\n    private class SeletorAudioPreparo(")
    validar = trecho("        fun validarRede() {", "\n        // At most 1/16")
    publicar = trecho("                val fichaAtiva =", "\n                r.promover(medidorToken)")
    promover = trecho("            origem.fabrica = rede(token)", "\n        }\n    }")
    assert "r.origem.continuarFicha" in publicar and "adotada = true" in promover
    assert "r.carga.cancelada = true" in nv and "r.origem.fichaDoInicio = s.inicioMs == 0 && s.fracao == 0 && s.cacheMb == 0" in nv
    # O leitor não muda. O contêiner substitui o alocador de vídeo, sem teto
    # atingido, e expõe a sequência de promoção para o teste de transporte.
    codigo = """package space.nuvio.nativelegacy

import android.net.Uri
import androidx.media3.common.C
import androidx.media3.common.Player
import androidx.media3.datasource.*
import java.io.*

@Volatile internal var redeLivre = 1L
internal class CargaPlayer {
    var redeDoPreparo = redeLivre
    @Volatile var adotada = false
    @Volatile var cancelada = false
""" + validar + """
    fun esperarCapacidade() = validarRede()
}

""" + leitor.replace("private class OrigemPlayer(", "internal class OrigemPlayer(", 1) + """
internal class RecursosProva(val origem: OrigemPlayer, val carga: CargaPlayer,
                            val rede: (Long) -> DataSource.Factory) {
    @Volatile var adotado = false
    fun promover(token: Long) {
""" + promover + """
    }
}

internal fun publicar(alvo: OrigemPlayer, episodio: Boolean, bufferMs: Long) {
    val preparada = object { val proximo = episodio }
    val r = object {
        val origem = alvo
        val p = object { val playbackState = Player.STATE_BUFFERING }
    }
    val pausaPedida = false
    val limitedSession = false
""" + publicar + """
}
"""
    (dest / "common/OrigemPlayer.kt").write_text(codigo)
    deps = obter(LAB + "core.sh").split("\nfor mode in before ", 1)[0]
    assert "K2=(" in deps and "for mode in before" not in deps and 'media3-' in deps
    (dest / "dependencias.sh").write_text(deps.replace("ActiveProcessorCount=2", "ActiveProcessorCount=1") + "\n")
    (dest / "stubs.sh").write_text(obter(LAB + "stubs.sh"))
    for nome in ("executar.sh", "conferir.py", "InitAdaptativo.kt", "executar-extrator.sh",
                 "gerar.py", "ExtratorInit.java", "Fragmentos.kt"):
        (dest / nome).write_bytes((HERE / nome).read_bytes())
    assinatura = {str(p.relative_to(dest)): sha256(p.read_bytes()).hexdigest()
                  for p in sorted(dest.rglob("*")) if p.is_file()}
    metadados = dict(revisao=K, entradas=entradas, bancada=assinatura,
                     leitor=sha256(leitor.encode()).hexdigest(), promovido=sha256(promover.encode()).hexdigest())
    (dest / "origem.json").write_text(json.dumps(metadados, sort_keys=True, indent=2) + "\n")
    print("K", K, "arquivos", len(assinatura) + 1, "leitor", metadados["leitor"])


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("repositorio", type=Path)
    parser.add_argument("destino", type=Path)
    args = parser.parse_args()
    gerar(args.repositorio.resolve(), args.destino.absolute())
