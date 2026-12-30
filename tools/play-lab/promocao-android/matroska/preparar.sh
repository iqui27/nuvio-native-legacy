#!/usr/bin/env bash
# Só separa os fontes. A geração de mídia e a JVM ficam no host de ensaio.
set -euo pipefail
umask 077
[[ $# == 1 ]] || { echo "Uso: bash $0 DIRETORIO_NOVO" >&2; exit 2; }
base=$(cd "$(dirname "$0")" && pwd -P)
bash "$base/../latencia/preparar.sh" "$1"
cd "$1"
lab="$base/../../mkv-4k"
cp "$lab"/{fixture,verify,server}.py .
sed -e 's/-filter_threads 2/-filter_threads 1/' -e 's/-threads:v 3/-threads:v 1/' \
    -e 's/ffmpeg -hide_banner/ffmpeg -cpucount 1 -hide_banner/' "$lab/generate.sh" > gerar.sh
grep -q 'threads:v 1' gerar.sh
grep -q 'filter_threads 1' gerar.sh
cp "$base"/{Extracao.java,MedirMkv.kt,executar.sh,rodadas.py,midia.py,resumir.py} .
# Compartilha o HTTP da série anterior. O servidor muda o corpo, a barreira
# do clique e a coleta de bytes. Recuse um recorte ambíguo.
python3 -B - <<'PY'
from pathlib import Path
p = Path("Medir.kt")
fonte = p.read_text().split("private fun ensaio(", 1)[0]
fonte = fonte[:fonte.index("private const val PREFIXO")] + fonte[fonte.index("private const val PACOTE"):]
fonte = fonte[:fonte.index("private val dados =")] + fonte[fonte.index("private fun aguardar"):]
for a, b in [
    ("private fun aguardar", "internal fun aguardar"),
    ("private class Servidor", "internal class Servidor"),
    ("private class Pedido", "internal class Pedido"),
    ("adotar: Boolean", "janela: Int"),
    ("if (adotar) 1 else 0", "if (janela > 0) 1 else 0"),
    ("janela: Int", "val janela: Int"),
    ("chegou.countDown()\n        check(promotora.await(5, TimeUnit.SECONDS))",
     "if (pedidos.size == janela) {\n            chegou.countDown()\n"
     "            check(promotora.await(5, TimeUnit.SECONDS))\n        }"),
    ("var interrompido = false", "var interrompido = false\n    val escritas = ArrayList<Pair<Long, Long>>()"),
    ("val offset = ((inicio + pedido.enviados) % 251).toInt()",
     "val pacote = Midia.pacote(inicio + pedido.enviados, n)"),
    ("saida.write(dados, offset, n)", "saida.write(pacote)"),
    ("pedido.enviados += n", "pedido.enviados += n\n                "
     "pedido.escritas.add(System.nanoTime() to pedido.enviados)"),
]:
    if fonte.count(a) != 1:
        raise RuntimeError("Servidor de referência mudou")
    fonte = fonte.replace(a, b)
p.write_text(fonte)
PY
