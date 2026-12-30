"""Variante K. Só instrumenta o diretório novo com código verificado de B."""
import importlib.util
from pathlib import Path
import sys

ANTERIOR = Path(__file__).resolve().parent.parent / "janela"
spec = importlib.util.spec_from_file_location("apoio", ANTERIOR / "laboratorio.py")
apoio = importlib.util.module_from_spec(spec)
spec.loader.exec_module(apoio)
troca = apoio.troca


def leitor(codigo):
    codigo = troca(codigo, "            private var ateFim = false", """            private var ateFim = false
            private var alinhar = false""")
    codigo = troca(codigo, "spec = dataSpec; lidos = 0L; ateFim = false",
                    "spec = dataSpec; lidos = 0L; ateFim = false; alinhar = false")
    codigo = troca(codigo, "                ateFim = disponivel <= length", """                ateFim = disponivel <= length
                alinhar = !ateFim && s.position == 0L && s.length == C.LENGTH_UNSET.toLong() &&
                    total > 2L * ParaleloDataSource.PEDACO""")
    return troca(codigo, """                    val restante = ParaleloDataSource.continuarPreparo(s, finalUri, lidos, antecipar)""",
                 """                    val base = ParaleloDataSource.continuarPreparo(s, finalUri, lidos, antecipar)
                    val restante = if (alinhar && lidos > 0 && base.customData == null &&
                        carga.redeDoPreparo == redeLivre) base.buildUpon()
                            .setCustomData(ParaleloDataSource.Alinhar).build() else base""")


def paralelo(codigo):
    codigo = troca(codigo, "    private var sondaAte = 0L", """    private var sondaAte = 0L
    internal object Alinhar
    private var alinharPrimeiro = false""")
    codigo = troca(codigo, "        val paralelo = !singleConnection", """        // Mesma primeira faixa de 1 MiB da referência. Só muda o fim do
        // primeiro pedido do pool, após a confirmação de um 206 íntegro.
        alinharPrimeiro = dataSpec.customData === Alinhar && code == 206 &&
            fimSonda - pos == PRIMEIRO.toLong() && pos in 1L until PRIMEIRO.toLong() &&
            conhecido == total && total > 0L
        val paralelo = !singleConnection""")
    return troca(codigo, "            val ult = minOf(fim, ini + pedacoAtual) - 1",
                 """            val limite = if (alinharPrimeiro && ini == sondaAte && ini < pedacoAtual)
                pedacoAtual.toLong() else ini + pedacoAtual
            val ult = minOf(fim, limite) - 1""")


def medir(codigo):
    codigo = apoio.medir(codigo)
    codigo = troca(codigo, "private const val FIM_LONGO = 10 * 1024 * 1024", """private const val FIM_LONGO = 10 * 1024 * 1024
private const val FIM_EXTRA = 12 * 1024 * 1024 + 512 * 1024""")
    codigo = troca(codigo, """        val fim = minOf(TOTAL - 1, faixa?.substringAfter('-')?.toLongOrNull() ?: TOTAL - 1)""",
                    """        val teto = if (condicao == "parcial" && inicio == 8L) inicio + PREFIXO - 1L else TOTAL - 1
        val fim = minOf(teto, faixa?.substringAfter('-')?.toLongOrNull() ?: TOTAL - 1)""")
    codigo = troca(codigo, "                aguardar(t + pedido.enviados * 1_000_000_000 / taxa)", """                val pausa = when {
                    condicao == "pausa_inicial" && solicitada == null && pedido.enviados >= PACOTE -> 750_000_000L
                    condicao == "pausa_faixa" && inicio == 8L && pedido.enviados >= 128 * 1024 -> 750_000_000L
                    else -> 0L
                }
                aguardar(t + pausa + pedido.enviados * 1_000_000_000 / taxa)""")
    codigo = troca(codigo, '        "continuo" -> FIM_LONGO', '        "continuo" -> FIM_EXTRA')
    codigo = troca(codigo, "    var bloco = 0L", """    var bloco = 0L
    var dez = 0L
    var getsDez = -1
    var bytesDez = -1L""")
    codigo = troca(codigo, "                lerAte(alvo)", """                if (modo == "continuo") {
                    lerAte(FIM_LONGO)
                    dez = System.nanoTime()
                    getsDez = servidor.pedidos.count { it.instante <= dez }
                    bytesDez = servidor.pedidos.sumOf { it.enviados }
                }
                lerAte(alvo)""")
    return troca(codigo, "        MediaHttpBudget.active(), erro.ifEmpty", """        desdeClique(dez), getsDez, bytesDez, MediaHttpBudget.active(), erro.ifEmpty""")


def rodadas():
    codigo = (ANTERIOR / "rodar.py").read_text()
    codigo = troca(codigo, '    for modo in ("salto", "cabecalho", "indice", "cancelar"):',
                    '''    for condicao in ("pausa_inicial", "pausa_faixa", "parcial"):
        yield "continuo", 200, "adocao", 16384, 16384, condicao
    for modo in ("salto", "cabecalho", "indice", "cancelar"):''')
    codigo = codigo.replace('in "BJ"', 'in "BK"').replace('"BJJB", "JBBJ"', '"BKKB", "KBBK"')
    codigo = troca(codigo, "{16}[A-Za-z0-9_]+", "{19}[A-Za-z0-9_]+")
    return troca(codigo, "bytes_bloco,ativos_final,estado", "bytes_bloco,dez_ns,gets_dez,bytes_dez,ativos_final,estado")


if __name__ == "__main__":
    d = Path(sys.argv[1]).resolve()
    if (d / "android").exists() or (d / "K").is_symlink():
        raise ValueError("Use o diretório temporário de preparação")
    for nome, funcao, sha in (
        ("K/OrigemPlayer.kt", leitor, "f10a6caff9b4ddd8acdaba9e39b56163d1dc04fb8a6fec9681ac7860fb957f7c"),
        ("K/ParaleloDataSource.kt", paralelo, "cdf8a2f4cfba3d25a4b629185ff4995b3cc19cdbcd864c5cbb9b32d1f8a37094"),
        ("Medir.kt", medir, "9225a7d672eec360ab182e7fe1660762d182af74002f2a16aa3c784d5841f3ce"),
    ):
        alvo = d / nome
        if alvo.is_symlink() or alvo.resolve().parent not in (d, d / "K"):
            raise ValueError("Arquivo fora do ensaio")
        alvo.write_text(funcao(apoio.origem(alvo, sha)))
    with (d / "rodar.py").open("x") as f:
        f.write(rodadas())
