#!/usr/bin/env python3
"""Gera A e B da reprodução privada a partir de K, inclusive o teste comum."""
from pathlib import Path
from hashlib import sha256
from tempfile import TemporaryDirectory
import argparse
import json
import os
import subprocess
import sys

K = "4dfdf63fb9905c58faaaee0507b4934dda975091"
PK = "android/app/src/main/java/space/nuvio/nativelegacy/"
LAB = "tools/play-lab/promocao-android/"
HERE = Path(__file__).resolve().parent


def substituir(p, a, b):
    conteudo = p.read_text()
    assert conteudo.count(a) == 1, (p.name, a)
    p.write_text(conteudo.replace(a, b))


def preparar(repo, dest, corrigido):
    os.umask(0o077)
    executar = subprocess.run
    executar([sys.executable, "-B", str(HERE.parent / "preparar.py"), repo, dest], check=True)
    meta = json.loads((dest / "origem.json").read_text())
    assert meta["revisao"] == K
    def ler(nome):
        b = subprocess.check_output(["git", "-C", str(repo), "show", K + ":" + nome])
        meta["entradas"][nome] = sha256(b).hexdigest()
        return b

    padrao = dest / "padrao"
    # A rotina comum lê controles locais. Materialize só os seus arquivos em K.
    arquivos = [LAB + x for x in ("validar.sh", "preparar.sh", "PromocaoTest.kt")]
    arquivos += ["tools/play-lab/mkv-4k/ab/" + x for x in ("stubs.sh", "core.sh")]
    for n in ("HttpPreparo", "ContinuacaoPreparo", "ParaleloCauda", "ParaleloDataSource",
              "MediaHttpBudget", "MediaHttpBudgetBorrow"):
        arquivos.append("android/app/src/test/java/space/nuvio/nativelegacy/" + n + "Test.kt")
    arquivos.extend(PK + n + ".kt" for n in ("PassivoMedidor", "MediaHttpBudget", "ThumbnailTimeline",
                                             "ProgressiveBodyReader", "ParaleloDataSource",
                                             "HttpPreparo", "NvPlayer"))
    with TemporaryDirectory(dir=dest) as td:
        copia = Path(td)
        for nome in arquivos:
            (copia / nome).parent.mkdir(parents=True, exist_ok=True)
            (copia / nome).write_bytes(ler(nome))
        executar(["bash", str(copia / LAB / "preparar.sh"), str(padrao)], check=True)
    for p in [padrao / "validar.sh", padrao / "dependencias.sh"]:
        substituir(p, "ActiveProcessorCount=2", "ActiveProcessorCount=1")

    with TemporaryDirectory(dir=dest) as td:
        t = Path(td)
        nomes = (PK + "NvPlayer.kt", PK + "HttpPreparo.kt", LAB + "PromocaoTest.kt")
        for nome in nomes:
            (t / nome).parent.mkdir(parents=True, exist_ok=True)
            (t / nome).write_bytes(ler(nome))
        nv = (t / nomes[0]).read_text()
        testes = ["teste.patch"] + (["fim.patch"] if corrigido else [])
        meta["deltas"] = {}
        for nome in testes:
            patch = HERE / nome
            meta["deltas"][nome] = sha256(patch.read_bytes()).hexdigest()
            executar(["git", "apply", "--no-index", str(patch)], cwd=t, check=True)
        atualizado = (t / nomes[0]).read_text()
        def leitor(texto):
            i = texto.index("    private class OrigemPlayer(")
            j = texto.index("\n    private class SeletorAudioPreparo(", i)
            return texto[i:j].replace("private class OrigemPlayer(", "internal class OrigemPlayer(", 1)
        for d in (dest, padrao):
            substituir(d / "common/OrigemPlayer.kt", leitor(nv), leitor(atualizado))
            (d / "common/HttpPreparo.kt").write_bytes((t / nomes[1]).read_bytes())
        (padrao / "PromocaoTest.kt").write_bytes((t / nomes[2]).read_bytes())
        meta["ensaiado"] = {n:sha256((t / n).read_bytes()).hexdigest() for n in nomes}

    # Os dois lados servem a trilha de áudio com o tipo HTTP real.
    substituir(dest / "InitAdaptativo.kt", "val real: ByteArray? = null)",
               "val real: ByteArray? = null, val audio: Boolean = false)")
    substituir(dest / "InitAdaptativo.kt", 'else -> "video/mp4"',
               'else -> if (audio) "audio/mp4" else "video/mp4"')
    substituir(dest / "Fragmentos.kt", "real = corpo)", 'real = corpo, audio = trilha == "audio")')
    (dest / "Limites.kt").write_bytes((HERE / "Limites.kt").read_bytes())
    substituir(dest / "executar.sh", "common/*.kt InitAdaptativo.kt", "common/*.kt InitAdaptativo.kt Limites.kt")
    substituir(dest / "executar.sh", "cp origem.json resultados/", '''java -Djava.net.preferIPv4Stack=true -XX:ActiveProcessorCount=1 -XX:+UseSerialGC -Xmx240m \\
     -cp "jvm/framework:jvm/produto:$basecp" space.nuvio.nativelegacy.LimitesKt resultados
cp origem.json resultados/''')
    substituir(dest / "executar.sh", 'print("Cópia K conferida"', 'print("Cópia da bancada conferida"')
    if corrigido:
        c = dest / "conferir.py"
        substituir(c, 'etapa != "sem" and (not faixa or etapa != "completo")', 'etapa not in ("sem", "completo")')
        substituir(c, '''(etapa in ("aberto", "primeira") or
                 (etapa == "completo" and not faixa and num("apos_ultimo") > 0))''',
                   'etapa in ("aberto", "primeira")')
        substituir(c, 'print("K", K,', 'print("K corrigido", K,')
    meta["variante"] = "B" if corrigido else "A"
    meta["bancada"] = {str(p.relative_to(dest)): sha256(p.read_bytes()).hexdigest()
                        for p in sorted(dest.rglob("*")) if p.is_file() and p.name != "origem.json"}
    (dest / "origem.json").write_text(json.dumps(meta, sort_keys=True, indent=2) + "\n")
    print(meta["variante"], len(meta["bancada"]), meta["ensaiado"])


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("repositorio", type=Path)
    parser.add_argument("destino", type=Path)
    parser.add_argument("variante", choices=["A", "B"])
    args = parser.parse_args()
    preparar(args.repositorio.resolve(), args.destino.absolute(), args.variante == "B")
