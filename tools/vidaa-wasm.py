import hashlib
import re
import shutil
import sys
from pathlib import Path


LIMITE = 25 * 1024 * 1024
PARTE = 24 * 1024 * 1024
MARCADOR = "@NV_WASM_FILES@"


def preparar(origem, destino=None):
    modulo = origem / "index.wasm"
    pagina = (origem / "index.html").read_text()
    glue = (origem / "index.js").read_text()
    if pagina.count(MARCADOR) != 1 or "instantiateWasm" not in glue:
        sys.exit(f"{origem}: recompile com tools/vidaa-build.sh")
    if origem.name in ("mt", "st") and not re.search(
        rf"""\bNV_MODO\s*=\s*["']{origem.name}["']""", pagina
    ):
        sys.exit(f"{origem}: modo do HTML incompatível com a pasta")
    arquivos = {"index.js", "index.data", "fontes.js", "fontes.data",
                "decodificador.js", "hls.min.js", "marca.png"}
    for pacote, script in (("index", glue), ("fontes", (origem / "fontes.js").read_text())):
        arquivos.update(re.findall(rf"{pacote}_\d+\.data", script))
    for nome in sorted(arquivos):
        arquivo = origem / nome
        if not arquivo.is_file() or not 0 < arquivo.stat().st_size <= LIMITE:
            sys.exit(f"{arquivo}: ausente, vazio ou acima de 25 MiB")
    partes = []
    soma = hashlib.sha256()
    with modulo.open("rb") as entrada:
        while bloco := entrada.read(PARTE):
            nome = f"index_{len(partes)}.wasm" if partes else "index.wasm"
            partes.append(nome)
            soma.update(bloco)
    selo = (origem / ".nuvio-build-stamp").read_text().splitlines()
    if not partes or f"wasm-sha256={soma.hexdigest()}" not in selo:
        sys.exit(f"{modulo}: conteúdo não confere com o selo de compilação")
    pagina = pagina.replace(MARCADOR, ",".join(partes))
    if len(pagina.encode()) > LIMITE:
        sys.exit(f"{origem}/index.html: acima de 25 MiB")
    if destino:
        with modulo.open("rb") as entrada:
            for nome in partes:
                (destino / nome).write_bytes(entrada.read(PARTE))
        for nome in arquivos:
            shutil.copyfile(origem / nome, destino / nome)
        (destino / "index.html").write_text(pagina)
    print(f"vidaa-build.sh: {origem} verificado, WASM em {len(partes)} partes")


if __name__ == "__main__":
    preparar(*map(Path, sys.argv[1:]))
