"""Aplica a variante e os relógios apenas ao arquivo da pasta preparada."""
from hashlib import sha256
from pathlib import Path

assert Path("revisao.txt").read_text().strip() == "8bd42225dbc4e53d01d1d0a74184fb55a8c34c50"
arquivo = Path("R/ParaleloDataSource.kt")
assert not arquivo.is_symlink()
assert sha256(arquivo.read_bytes()).hexdigest() == "cdf8a2f4cfba3d25a4b629185ff4995b3cc19cdbcd864c5cbb9b32d1f8a37094"

dados = arquivo.read_text()


def trocar(antes, depois):
    global dados
    assert dados.count(antes) == 1, antes
    dados = dados.replace(antes, depois)


trocar("    private var sondaAte = 0L", """    private var sondaAte = 0L
    private var dividirPrimeiro = false
    private var fimComplemento = -1L""")
trocar("            sondaAte = fimSonda", """            sondaAte = fimSonda
            // Restrição experimental. Sonda curta, janela limitada ou cauda não participam.
            dividirPrimeiro = Observador.bloco && pedido < 0 && fimSonda - pos == PRIMEIRO.toLong() &&
                pedacoAtual == PEDACO && fim - fimSonda >= pedacoAtual.toLong()
            fimComplemento = -1L
            Observador.registrarSonda(pos, fimSonda, dividirPrimeiro)""")
trocar("            val ult = minOf(fim, ini + pedacoAtual) - 1", """            val ult = when {
                dividirPrimeiro && ini == sondaAte -> {
                    dividirPrimeiro = false
                    fimComplemento = ini + pedacoAtual
                    ini + 512L * 1024 - 1
                }
                fimComplemento > ini -> {
                    val ultimo = fimComplemento - 1
                    fimComplemento = -1L
                    ultimo
                }
                else -> minOf(fim, ini + pedacoAtual) - 1
            }""")
trocar("            b = try { f.get(60, TimeUnit.SECONDS) }", """            val espera = Observador.contato(pos, f.isDone)
            b = try { f.get(60, TimeUnit.SECONDS) }""")
trocar("            conferirCancelamento()\n            pedidos.remove(pos)",
       "                finally { espera.fim = System.nanoTime() }\n"
       "            conferirCancelamento()\n            pedidos.remove(pos)")
trocar("        sondaAte = 0L\n", """        sondaAte = 0L
        dividirPrimeiro = false
        fimComplemento = -1L
""")
arquivo.write_text(dados)
