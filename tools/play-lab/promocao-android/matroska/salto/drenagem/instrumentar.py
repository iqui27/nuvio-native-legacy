"""Instrumentação exclusiva de D, aplicada às cópias descartáveis de V."""
from hashlib import sha256
from pathlib import Path


def editar(nome, digest, mudancas):
    path = Path(nome)
    assert not path.is_symlink() and sha256(path.read_bytes()).hexdigest() == digest
    dados = path.read_text()
    for antes, depois in mudancas:
        assert dados.count(antes) == 1, (nome, antes)
        dados = dados.replace(antes, depois)
    path.write_text(dados)


assert Path("revisao.txt").read_text().strip() == "8bd42225dbc4e53d01d1d0a74184fb55a8c34c50"
editar("R/ParaleloDataSource.kt", "53c4b40d49eb4e5011045b90de0a77814c6acc0a5521935ca775b5b9d923dce1", [
    ("controle.iniciar(corpo, (sondaAte - cursor).toInt())", """controle.iniciar(corpo, (sondaAte - cursor).toInt()) { dados ->
            check(!fechado && unicaIn === corpo && pos == cursor)
            check(dados.size.toLong() == sondaAte - cursor)
            // A troca é exclusiva do leitor, depois de o auxiliar publicar os bytes completos.
            unicaIn = object : java.io.ByteArrayInputStream(dados) {
                override fun close() { try { corpo.close() } finally { super.close() } }
            }
        }""")])
editar("ExtracaoSalto.java", "5efdc55593ebc6ae6ffe362b7aca1c41deef30348c1a7171bbcf6edb73007abc", [
    ("public int noIndice = -1;", "public int noIndice = -1;\n        public long pedidoIndice, retorno, retomada;"),
    ("atual.cursor = ativo.entrada.getPosition();", "atual.pedidoIndice = System.nanoTime();\n"
     "                    atual.cursor = ativo.entrada.getPosition();"),
    ("boolean voltar = guardado", "if (atual.saltos.size() == 2) atual.retorno = System.nanoTime();\n"
     "                boolean voltar = guardado"),
    ("                    guardado.close();\n                    guardado = null;\n                }",
     "                    controle.descartar();\n                    guardado.close();\n"
     "                    guardado = null;\n                }\n"
     "                if (atual.saltos.size() == 2) atual.retomada = System.nanoTime();")])
editar("MedirSalto.kt", "a22a8a2f0d95dea6eac5d7318501bdd236dec84c7c1290ebe4f01ddd4ae89002", [
    ("eventos.encerrados, sonda.csv()", """eventos.encerrados, sonda.csv(),
                if (indice != null) indice.instante - fase.pedidoIndice else -1L,
                if (fase.retomada > 0L) fase.retomada - fase.retorno else -1L""")])
editar("ServidorSalto.kt", "cdaf62bc9a6776c42ed17d635e954b31a6066dca8fac95f7ff02e0e1c6ea3633", [
    ('"pausa96" -> 98304L', '"pausa96" -> 98304L\n            "pausa512" -> 524288L'),
    ("val origem = System.nanoTime()", """val origem = System.nanoTime()
        val taxa = if (inicio == 0L && perfil == "lenta") 1L else 16L"""),
    ("(16L * 1024 * 1024)", "(taxa * 1024 * 1024)")])
editar("executar.sh", "fca211ed7e6a8c1df4b20f122988ee914a4ab7c662c0005c68aaecee2dc37f37", [
    ("serie_criterio.py", "serie_drenagem.py"), ("analise_criterio.py", "analise_drenagem.py")])
