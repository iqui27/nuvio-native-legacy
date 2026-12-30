"""Acopla o observador somente às cópias extraídas para a bancada privada."""
from hashlib import sha256
from pathlib import Path


def editar(nome, digest, mudancas):
    path = Path(nome)
    assert (not path.is_symlink() and sha256(path.read_bytes()).hexdigest() == digest)
    dados = path.read_text()
    for antes, depois in mudancas:
        assert dados.count(antes) == 1, (nome, antes)
        dados = dados.replace(antes, depois)
    path.write_text(dados)


assert Path("revisao.txt").read_text().strip() == "8bd42225dbc4e53d01d1d0a74184fb55a8c34c50"
editar("R/ParaleloDataSource.kt", "cdf8a2f4cfba3d25a4b629185ff4995b3cc19cdbcd864c5cbb9b32d1f8a37094", [
    ("    override fun getUri(): Uri? = uri\n", """
    internal fun observarSonda(cursor: Long, controle: SondaPronta) {
        val corpo = unicaIn ?: return
        if (fechado || pos != cursor || sondaAte != PRIMEIRO.toLong() ||
            cursor !in 1L until DISPARO.toLong() || unicaCon?.responseCode != 206) return
        controle.iniciar(corpo, (sondaAte - cursor).toInt())
    }

    override fun getUri(): Uri? = uri
""")])
editar("ExtracaoSalto.java", "5571f027744801e2b01ba0b10e83c46185d2ac2d7d6e35bff6d4babafd4a1613", [
    ("void indiceAberto()", "void suspender(long cursor);\n        boolean pronta();\n"
     "        void descartar();\n        void indiceAberto()"),
    ("atual.guardou = true;", "atual.guardou = true;\n                        controle.suspender(atual.cursor);"),
    ("&& ativo.alinhado(total);", "&& ativo.alinhado(total) && controle.pronta();"),
    ("if (ativo != null) ativo.close();", "controle.descartar();\n                if (ativo != null) ativo.close();")])
editar("MedirSalto.kt", "377f4d4fbae5dce0378be5910f42ec1b392a40a0797bbd52676d8e724e7c7a80", [
    ("var abertos = 0", "var inicial: ParaleloDataSource? = null\n    var abertos = 0"),
    ("{ abertos++ }", "{\n        if (dataSpec.position == 0L && abertos == 0) inicial = source as ParaleloDataSource\n"
     "        abertos++\n    }"),
    ("manter: Boolean", "lado: String"),
    ("val eventos = Eventos()", "val eventos = Eventos()\n    val sonda = SondaPronta(lado)"),
    ("override fun indiceAberto()", "override fun suspender(cursor: Long) = eventos.inicial!!.observarSonda(cursor, sonda)\n"
     "        override fun pronta() = sonda.pronta()\n        override fun descartar() = sonda.descartar()\n"
     "        override fun indiceAberto()"),
    ("Midia.total, manter, controle", 'Midia.total, lado != "N", controle'),
    ("val erro = falha.get()", "sonda.verificar()\n    val erro = falha.get()"),
    ("eventos.abertos, eventos.encerrados", "eventos.abertos, eventos.encerrados, sonda.csv()"),
    ('lado == "S"', "lado")])
editar("executar.sh", "a06e470f7a9fef0fbfd86e33f51854a31cc4c6009653c92a07fac52a4a316b5b", [
    ("ServidorSalto.kt MedirSalto.kt", "ServidorSalto.kt MedirSalto.kt SondaPronta.kt"),
    ("python3 -B serie.py", "python3 -B serie_criterio.py"),
    ("python3 -B analise.py", "python3 -B analise_criterio.py")])
