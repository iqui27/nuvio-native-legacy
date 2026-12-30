"""Variações para janelas explícitas em uma única origem local conhecida."""
from hashlib import sha256
from pathlib import Path

assert Path("revisao.txt").read_text().strip() == "8bd42225dbc4e53d01d1d0a74184fb55a8c34c50"


def adaptar(nome, digest, trocas):
    p = Path(nome)
    assert not p.is_symlink() and sha256(p.read_bytes()).hexdigest() == digest, nome
    dados = p.read_text()
    for antes, depois in trocas:
        if isinstance(antes, tuple):
            ini, fim = antes
            antes = dados[dados.index(ini):dados.index(fim, dados.index(ini))]
        assert dados.count(antes) == 1, (nome, antes)
        dados = dados.replace(antes, depois)
    p.write_text(dados)


adaptar("R/ParaleloDataSource.kt", "e6b95a223d176b04ddb48bd2f2296c87a8e9dac2eb3109d6856bb941337197e6", [
    ("ParaleloDataSource(ua, props, pedaco = Observador.pedaco, medidor = medidor,",
     "ParaleloDataSource(ua, props, medidor = medidor,"),
    ("        val tamanhoPrimeiro = if (singleConnection) pedido",
     """        // Exclusivo desta JVM serial e do recurso imutável da bancada.
        val restrita = !singleConnection && pedaco == PEDACO && conhecido > 0L && pedido > 0L && pos > 0L &&
            pedido <= conhecido - pos && consulta?.destino == null && Caso.atestado &&
            dataSpec.httpMethod == DataSpec.HTTP_METHOD_GET && dataSpec.httpBody == null &&
            dataSpec.httpRequestHeaders == mapOf("Icy-MetaData" to "1") &&
            dataSpec.customData == null && dataSpec.key == null && Caso.imutavel
        val ampliar = Caso.modo == "H2" && restrita && pos + pedido < conhecido &&
            pedido > PRIMEIRO && pedido <= 2L * PRIMEIRO
        if (ampliar) Caso.ampliou = true
        val tamanhoPrimeiro = if (singleConnection || ampliar) pedido"""),
    ("        val cauda = !singleConnection && !paralelo && code == 206 && total > 0 &&",
     """        val cobertaH1 = restrita && Caso.modo == "H1" && pos + pedido == conhecido &&
            pedido > 2L * PEDACO_CAUDA_MIN && pedido <= PRIMEIRO
        val candidato = cobertaH1 || ampliar
        if (candidato || pos == 0L) {
            val integra = code == 206 && c.url.toExternalForm() == chave &&
                c.getHeaderField("ETag") == Caso.etag && total == Midia.total &&
                fimSonda > pos && c.contentLengthLong == fimSonda - pos
            if (candidato && !integra) throw IOException("identidade ou faixa nao confirmada no ensaio")
            if (pos == 0L) Caso.atestado = integra && (pedido < 0L || fimSonda == pedido)
            if (candidato && fimSonda == pos + pedido) Caso.usou = true
        }
        val cauda = !(cobertaH1 && Caso.usou) && !singleConnection && !paralelo && code == 206 && total > 0 &&"""),
    ("        val conhecido = consulta?.tamanho ?: -1L", """        val conhecido = consulta?.tamanho ?: -1L
        Caso.comprimentos.add(pedido)
        Caso.conhecidos.add(conhecido)"""),
])

adaptar("MedirBloco.kt", "2c2597b4a04190d4d52c55ca933cc1a0adbf653efc8cc0c6babea4d6efea9ea1", [
    ("check(dataSpec.flags == 6 && dataSpec.key == null)",
     "check(dataSpec.flags == 6 && dataSpec.key == Caso.chaveSessao)"),
])

adaptar("ExtracaoBloco.java", "66a10abde0b8e1004a56fd5e642affa6de7b3df3249bd800de7eb4a0f102d926", [
    (("    private static final long[] ALVOS =", "    private static final class Referencia"),
     "    private static final long[] ALVOS = {0, 1_500_000};\n"),
])

adaptar("ServidorBloco.kt", "4be39abd07b4c97d958bf4ae115ad92329e58cee9b7fb6319d8f1716a935581c", [
    (("        val fim = faixa.substringAfter", "        val p = Pedido(inicio, fim, servir"),
     """        val total = Caso.total()
        val fim = faixa.substringAfter('-').toLongOrNull() ?: total - 1
        check(inicio in 0L..fim && inicio < total)
        val erro = if (inicio == 0L && fim == 0L) "" else Caso.tipo
        val inicial = pedidos.none { it.inicio == inicio }
        val servir = when {
            erro == "curta" && inicial && inicio == Caso.posicao -> minOf(fim, inicio + 77_464L)
            erro == "curtas" -> minOf(fim - 1, inicio + 77_464L)
            erro == "sem_range" -> total - 1
            else -> minOf(fim, total - 1)
        }
"""),
    (("        val n = servir - inicio + 1", "        while (p.enviados < n"),
     r'''        val origem = if (erro == "sem_range") 0L else inicio
        val comprimento = servir - origem + 1
        val n = if (erro == "truncada") minOf(comprimento, 77_465L) else comprimento
        val de = if (erro == "offset") inicio + 1 else inicio
        val informado = if (erro == "tamanho") total - 1 else total
        val etag = if (erro == "versao") "\"novo\"" else Caso.etag
        val status = if (erro == "sem_range") "HTTP/1.1 200 OK\r\n" else
            "HTTP/1.1 206 Partial Content\r\nContent-Range: bytes $de-$servir/$informado\r\n"
        s.getOutputStream().write((status + "Content-Length: $comprimento\r\nETag: $etag\r\n" +
            "Content-Type: video/x-matroska\r\nAccept-Ranges: bytes\r\nConnection: close\r\n\r\n").toByteArray())
'''),
    ("Midia.escrever(s, inicio + p.enviados, tamanho)",
     "Midia.escrever(s, origem + p.enviados - (total - Midia.total), tamanho)"),
])
