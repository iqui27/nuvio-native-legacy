"""Usa o parâmetro pedaco do leitor original, sem priorização ou divisão de primeira faixa."""
from hashlib import sha256
from pathlib import Path

assert Path("revisao.txt").read_text().strip() == "8bd42225dbc4e53d01d1d0a74184fb55a8c34c50"


def adaptar(nome, digest, trocas, destino=None):
    p = Path(nome)
    assert not p.is_symlink() and sha256(p.read_bytes()).hexdigest() == digest, nome
    dados = p.read_text()
    for antes, depois in trocas:
        assert dados.count(antes) == 1, (nome, antes)
        dados = dados.replace(antes, depois)
    Path(destino or nome).write_text(dados)


adaptar("R/ParaleloDataSource.kt", "cdf8a2f4cfba3d25a4b629185ff4995b3cc19cdbcd864c5cbb9b32d1f8a37094", [
    ("ParaleloDataSource(ua, props, medidor = medidor,",
     "ParaleloDataSource(ua, props, pedaco = Observador.pedaco, medidor = medidor,"),
    ("            sondaAte = fimSonda", """            sondaAte = fimSonda
            Observador.registrarSonda(pos, fimSonda)"""),
    ("            pos += n\n            if (sonda) {", """            pos += n
            if (Observador.retorno && Observador.ate128Ns == 0L) Observador.recebeu(n)
            if (sonda) {"""),
    ("            b = try { f.get(60, TimeUnit.SECONDS) }",
     """            val espera = Observador.contato(pos, f.isDone)
            b = try { f.get(60, TimeUnit.SECONDS) }"""),
    ("            conferirCancelamento()\n            pedidos.remove(pos)",
     """                finally { espera.fim = System.nanoTime() }
            conferirCancelamento()
            pedidos.remove(pos)"""),
])

adaptar("ExtracaoBloco.java", "3021451f7a61ca931a1fd55a4e523eecc2bcef3ee35f65a62b4f83ec629a1e96", [
    ("8_000_000};", "8_000_000, 10_000_000, 12_000_000, 14_000_000, 16_000_000};"),
    ('new FileInputStream("ordem.bin")', 'new FileInputStream(new File(System.getProperty("midia", "."), "ordem.bin"))'),
])
adaptar("referencia.py", "7ad3af5e757931a554e2d6e0e60d542323182fc9585b00107783ad56c33187f9", [
    ("len(faixas[1]) > 216", "len(faixas[1]) > 408"),
    ("ordem[-1] > 9_000_000", "ordem[-1] > 17_000_000"),
    ("ordem[:420]", "ordem[:800]"),
    ("1/1,5/2,5/5/8s", "1/1,5/2,5/5/8/10/12/14/16s"),
    ("8_000_000)])", "8_000_000, 10_000_000, 12_000_000, 14_000_000, 16_000_000)])"),
])
adaptar("ServidorBloco.kt", "50b547d82e9912bf011748eb13de541276809878fa6bf548a68531e19ca9d2ce", [
    ('File("final.mkv")', 'File(System.getProperty("midia", "."), "final.mkv")'),
    ('File("final.layout")', 'File(System.getProperty("midia", "."), "final.layout")'),
    ("    fun escrever(s: Socket,", """    fun conferir(inicio: Int, recebido: ByteArray) {
        check(recebido.contentEquals(dados.copyOfRange(inicio, inicio + recebido.size)))
    }
    fun escrever(s: Socket,"""),
    ('perfil == "sonda_curta" && fim - inicio + 1 == 1_048_576L',
     'perfil == "sonda_curta" && pedidos.size < 3 && fim - inicio + 1 == 1_048_576L'),
])
adaptar("MedirBloco.kt", "08ad982a7c7bf42fd6475c846a729d0b3fe2ca98c7eb42645bd7ff0df73b96f8", [
    ('    var modo = "N"\n    var liberou = 0L', "    var pedaco = 4 shl 20"),
    ("    var prioridade = false\n", ""),
    ('        check(b in listOf("N", "P", "U"))\n        modo = b\n        liberou = 0L',
     '        check(b in listOf("4", "2", "1"))\n        pedaco = b.toInt() shl 20'),
    ("        prioridade = false\n", ""),
    ("fim: Long, ativa: Boolean", "fim: Long"),
    ("        prioridade = ativa\n", ""),
    ("private class Eventos", "internal class Eventos"),
    ("private fun conferirOrcamento", "internal fun conferirOrcamento"),
    ("tarefa.join(45_000)", "tarefa.join(90_000)"),
    ('if (b != "U") check(Observador.inicioSonda == ex.cursor)', 'check(Observador.inicioSonda == ex.cursor)'),
    ('check((esperas.isEmpty() == (b == "U")) && ex.marcos.isNotEmpty())',
     'check(esperas.isNotEmpty() && ex.marcos.isNotEmpty())'),
    ('if (Observador.prioridade) 1 else 0', 'Observador.pedaco'),
    ('esperas.ifEmpty { "nenhum" }, lista,',
     'if (m.alvo == 0L) esperas else "idem", if (m.alvo == 0L) lista else "idem",'),
    ('if (Observador.liberou == 0L) 0L else Observador.liberou - ex.inicio, link.individual,',
     'link.individual,'),
])

# A receita de alta taxa usa os mesmos geradores, GOP, resolução e faixa AAC.
# Um Cluster nessa taxa pode superar o limite automático de tamanho do muxer.
adaptar("gerar.sh", "7fef4fbdf6ecb61f6ad87329621ca3deed92cc4ebfc81a0afe09612738d26957", [
    ("# 48 s at a maximum 12 Mbit/s gives ample space under 90 MiB.", "# 48 s, controlador de 54 Mbit/s para medir perto de 51."),
    ("-crf 22", "-b:v 54M"),
    ("-maxrate 12M -bufsize 12M", "-maxrate 54M -bufsize 54M"),
    ("-write_crc32 0", "-cluster_size_limit 16777216 -write_crc32 0"),
    ("-lt 94371840", "-lt 402653184"),
], "gerar_alta.sh")
adaptar("remux.py", "71c19bb85a8bc1def173e3bed6725077d98469f2b2d94d62a1f6693c0d17b06f", [
    ('for frente in (0, 1):', 'for frente in (0,):'),
    ('"-cues_to_front", str(frente)', '"-cluster_size_limit", "16777216", "-cues_to_front", str(frente)'),
], "remux_alta.py")
