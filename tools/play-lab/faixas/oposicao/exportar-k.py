"""Preparar na cópia autorizada do repositório. Saída binária em tar para o host do ensaio."""
from pathlib import Path
import subprocess
import sys
import tarfile

K = "4dfdf63fb9905c58faaaee0507b4934dda975091"

if len(sys.argv) != 2 or sys.stdout.isatty():
    raise SystemExit("Uso: python3 -B exportar-k.py /repositorio >fontes.tar")
raiz = Path(sys.argv[1]).resolve(strict=True)
sys.path.insert(0, str(raiz / "tools/play-lab/faixas"))
import preparar

def ler(caminho):
    return subprocess.check_output(["git", "show", K + ":" + caminho], cwd=raiz)


if Path(preparar.__file__).read_bytes() != ler("tools/play-lab/faixas/preparar.py"):
    raise SystemExit("O exportador local deve corresponder à versão K.")
with tarfile.open(fileobj=sys.stdout.buffer, mode="w|") as tar:
    preparar.exportar(tar, "ref", K)
    preparar.incluir(tar, "ref/revisao", (K + "\n").encode())
    for nome in ["legmem_ordem.c", "legmem_ordem.sh"]:
        preparar.incluir(tar, "ref/tests/" + nome, ler("tests/" + nome))
    for nome in "bancada.c rotulo_android.h compilar.sh gerar.py verificar.py comparar.py test_verificar.py".split():
        preparar.incluir(tar, nome, ler("tools/play-lab/faixas/" + nome))
